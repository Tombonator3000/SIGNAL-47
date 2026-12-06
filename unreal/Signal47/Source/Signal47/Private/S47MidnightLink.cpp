#include "S47MidnightLink.h"

#include "S47Flow.h"
#include "S47Json.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Walker.h"
#include "S47Three.h"
#include "Misc/DefaultValueHelper.h"
#include "S47MidnightCounter.h"
#include "S47MidnightFuelCard.h"
#include "S47MidnightPortrait.h"
#include "S47MidnightShift.h"
#include "S47MidnightStation.h"
#include "S47UI.h"
#include "IPAddress.h"
#include "Misc/CommandLine.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "Widgets/Input/SEditableTextBox.h"

namespace
{
	const TCHAR* Notes[] = {TEXT("County file agrees with the card."), TEXT("Check the birth date on the card."),
		TEXT("Ask the driver to confirm the route."), TEXT("Compare the brass tag with the county file.")};
	constexpr int32 MaxLine=4096;
	enum class EDeskState { Idle, Listening, Greeting, Approval, Hosting, Connecting, Joining, Guest };
	bool LocalRange(uint32 Ip)
	{
		return (Ip>>24)==127 || (Ip>>24)==10 || (Ip>>16)==0xc0a8 || (Ip>>20)==0xac1 || (Ip>>16)==0xa9fe;
	}
	void ReleaseSocket(FSocket*& Socket)
	{
		if(Socket)
		{
			Socket->Close();
			ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Socket);
			Socket=nullptr;
		}
	}
	int32 DeskPort()
	{
		int32 Port=4747;
		FParse::Value(FCommandLine::Get(),TEXT("S47CountyPairPort="),Port);
		return FMath::Clamp(Port,1024,65535);
	}
	TSharedPtr<FS47MidnightLink> GetDesk(US47Main* Main)
	{
		if(!Main->CountyLink) Main->CountyLink=MakeShared<FS47MidnightLink>(Main);
		return Main->CountyLink;
	}
}

struct FS47MidnightLink::FDesk
{
	explicit FDesk(US47Main* Main):M(Main) {}
	~FDesk() { ReleaseSocket(Peer); ReleaseSocket(Listener); }
	US47Main* M;
	EDeskState State=EDeskState::Idle;
	bool ChangingPage=false, RestoreTitle=false, RefreshGuest=false, ShowingIndex=false, ConfirmingHold=false;
	bool Floor=false, LeaveFloor=false, FloorDeskOpen=false;
	FString SharedCard, FloorReply, MirroredCard;
	int32 FloorReplyNumber=0, LastFloorReply=0;
	FVector2D GuestPos=FVector2D::ZeroVector;
	double GuestYaw=0., GuestPitch=0., GuestEye=1.62, LastPoseAt=0., NextPose=0.;
	int32 Corrections=0, LastFloorSales=INDEX_NONE, LastFloorClosed=0;

	int32 FileIndex=INDEX_NONE;
	FSocket* Listener=nullptr;
	FSocket* Peer=nullptr;
	FString Address=TEXT("127.0.0.1"), Endpoint, PeerAddress, Status, Generation;
	FString LastSnapshot, NoteTicket, Note, OpenFileTicket, OpenFile, LastReceipt;
	S47J::FObj View;
	TArray<uint8> Input, Output;
	double ConnectedAt=0., LastReceived=0., LastPing=0., NextPublish=0.;
	void Drop(const FString& Message)
	{
		if(Floor)
		{
			if(M->Midnight) M->Midnight->Station->ClearPartner();
			if(!Listener) LeaveFloor=true;
			Floor=false;
		}
		if(!Listener && State!=EDeskState::Idle) RefreshGuest=true;
		ReleaseSocket(Peer);
		Input.Reset(); Output.Reset(); LastSnapshot.Reset(); OpenFile.Reset(); OpenFileTicket.Reset();
		View.Reset(); PeerAddress.Reset();
		State=Listener ? EDeskState::Listening : EDeskState::Idle;
		Status=Message;
	}
	bool Queue(const FString& Line)
	{
		if(!Peer) return false;
		const FTCHARToUTF8 Bytes(*Line);
		if(Bytes.Length()>MaxLine || Output.Num()+Bytes.Length()+1>32768) { Drop(TEXT("County connection lost. Reconnect to resume.")); return false; }
		Output.Append(reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length()); Output.Add('\n');
		return true;
	}
	void SetPeer(FSocket* Socket, EDeskState NewState)
	{
		Peer=Socket; Peer->SetNonBlocking(true); Peer->SetNoDelay(true);
		State=NewState; ConnectedAt=LastReceived=LastPing=FPlatformTime::Seconds();
	}
	void Listen(bool LAN)
	{
		if(Listener || Peer) return;
		auto* Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
		auto Addr=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
		if(LAN) Addr->SetAnyAddress(); else Addr->SetLoopbackAddress();
		Addr->SetPort(DeskPort());
		Listener=Net->CreateSocket(NAME_Stream,TEXT("Caliche county desk"),FNetworkProtocolTypes::IPv4);
		if(!Listener || !Listener->SetNonBlocking(true) || !Listener->Bind(*Addr) || !Listener->Listen(1))
		{
			ReleaseSocket(Listener); Status=TEXT("Could not open this port. The solo shift is available."); return;
		}
		bool CanBind=false;
		Endpoint=LAN ? Net->GetLocalHostAddr(*GLog,CanBind)->ToString(false) : TEXT("127.0.0.1");
		State=EDeskState::Listening;
		Status=FString::Printf(TEXT("County line open at %s, port %d. Waiting for a clerk."),*Endpoint,DeskPort());
	}
	void Connect()
	{
		if(Peer || Listener) return;
		auto* Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
		auto Addr=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
		bool Valid=false; Addr->SetIp(*Address,Valid); uint32 Ip=0; Addr->GetIp(Ip);
		if(!Valid || !LocalRange(Ip)) { Status=TEXT("Enter the host's local IPv4 address."); return; }
		Addr->SetPort(DeskPort());
		auto* Socket=Net->CreateSocket(NAME_Stream,TEXT("Caliche remote clerk"),FNetworkProtocolTypes::IPv4);
		if(!Socket) { Status=TEXT("County line unavailable."); return; }
		SetPeer(Socket,EDeskState::Connecting);
		if(!Peer->Connect(*Addr))
		{
			const auto Error=Net->GetLastErrorCode();
			if(Error!=SE_EWOULDBLOCK && Error!=SE_EINPROGRESS && Error!=SE_EALREADY)
			{ Drop(TEXT("Could not reach the host.")); return; }
		}
		Status=TEXT("Calling the station...");
	}
};

FS47MidnightLink::FS47MidnightLink(US47Main* M):Desk(MakeUnique<FDesk>(M)) {}
FS47MidnightLink::~FS47MidnightLink()=default;

void FS47MidnightLink::BeginShift()
{
	Desk->SharedCard.Reset();
	Desk->Generation=FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12);
	Desk->Note.Reset(); Desk->OpenFile.Reset(); Desk->LastReceipt.Reset(); Desk->LastSnapshot.Reset();
}
bool FS47MidnightLink::InGuestShop() const { return Desk->M->Midnight && Desk->M->Midnight->IsCountyFloor(); }
void FS47MidnightLink::ShareCheckedDocument()
{
	const FString Active=Ticket();
	if (Desk->SharedCard!=Active) { Desk->SharedCard=Active; Desk->NextPublish=0.; }
}
void FS47MidnightLink::EnterFloor()
{
	auto& D=*Desk;
	if(D.State!=EDeskState::Guest || D.Floor) return;
	D.ChangingPage=true;
	D.M->Flow->StartMidnight(true);
	D.ChangingPage=false;
	if(!InGuestShop()) return;
	D.Floor=true; D.MirroredCard.Reset(); D.LastFloorReply=0; D.FloorDeskOpen=false; D.LastFloorClosed=0; D.LastFloorSales=INDEX_NONE; D.Corrections=0; D.NextPose=0.;
	D.Queue(TEXT("FLOOR"));
}
void FS47MidnightLink::SendPose()
{
	const auto* P=Desk->M->Player.Get();
	if(!P) return;
	const auto Eye=S47Three::ToThree(P->EyeUE());
	const auto Look=P->ForwardUE();
	const double Yaw=FMath::Atan2(-Look.X,-Look.Y);
	const double Pitch=FMath::Asin(FMath::Clamp(Look.Z,-1.,1.));
	Desk->Queue(FString::Printf(TEXT("MOVE\t%.3f\t%.3f\t%.4f\t%.4f\t%.2f"),P->Pos.X,P->Pos.Z,Yaw,Pitch,Eye.Y-P->FloorY));
}
void FS47MidnightLink::ApplyFloorSnapshot()
{
	auto& D=*Desk;
	const auto G=D.M->Midnight;
	if(!G || !D.View->HasField(TEXT("hx"))) return;
	const bool Powered=S47J::Bool(D.View,TEXT("power"),true);
	if(!Powered && D.FloorDeskOpen && D.M->UI->Modal()) D.M->UI->Close();
	G->Station->MirrorPower(Powered);
	G->Station->MirrorWashroomDoors(S47J::Int(D.View,TEXT("washroomDoors")));
	G->Station->MirrorSidearm(S47J::Bool(D.View,TEXT("tray"),true));
	const int32 Reply=S47J::Int(D.View,TEXT("replyNumber"));
	if(Reply>D.LastFloorReply)
	{
		D.M->UI->Toast(S47J::Str(D.View,TEXT("reply")),3.f); D.LastFloorReply=Reply;
	}
	G->Station->ShowPartner({S47J::Num(D.View,TEXT("hx")),S47J::Num(D.View,TEXT("hz"))},S47J::Num(D.View,TEXT("heading")),S47J::Num(D.View,TEXT("pitch")),false);
	const int32 Correction=S47J::Int(D.View,TEXT("correction"));
	if(Correction!=D.Corrections)
	{
		D.Corrections=Correction;
		D.M->Player->Place(S47J::Num(D.View,TEXT("gx")),S47J::Num(D.View,TEXT("gz")),D.M->Player->Yaw);
	}
	TArray<int32> Slots,Inventory;
	for(const FString& Index:S47J::Strs(D.View,TEXT("inventory"))) { if(Inventory.Num()>=3) break; Inventory.Add(FCString::Atoi(*Index)); }
	for(const FString& Index:S47J::Strs(D.View,TEXT("slots"))) { if(Slots.Num()>=3) break; Slots.Add(FCString::Atoi(*Index)); }
	const FString Id=S47J::Str(D.View,TEXT("id"));
	FS47MidnightStation::FShopperView Shopper={S47J::Int(D.View,TEXT("shopper")),S47J::Int(D.View,TEXT("rig")),S47J::Int(D.View,TEXT("phase")),
		{S47J::Num(D.View,TEXT("sx")),S47J::Num(D.View,TEXT("sz"))},S47J::Num(D.View,TEXT("syaw")),false,{}};
	Shopper.Carrying=S47J::Bool(D.View,TEXT("carrying"));
	for(const FString& Sku:S47J::Strs(D.View,TEXT("carryBag"))) { if(Shopper.Bag.Num()>=3) break; Shopper.Bag.Add(FCString::Atoi(*Sku)); }
	G->Station->MirrorShopper(Shopper);
	const FString Print=S47J::Str(D.View,TEXT("print"));
	const FString CardKey=Id+(Print.IsEmpty() ? FString() : TEXT("/county"));
	if(CardKey!=D.MirroredCard)
	{
		const bool Swiped=!S47J::Bool(D.View,TEXT("permit")) && !D.MirroredCard.IsEmpty() && D.MirroredCard==Id && !Print.IsEmpty();
		D.MirroredCard=CardKey;
		G->FuelCard->Clear();
		if(!Id.IsEmpty())
		{
			G->FuelCard->PresentFace(S47J::Int(D.View,TEXT("photo"),INDEX_NONE),Print.IsEmpty() ? TEXT("County document. Waiting for a checked ticket.") : Print,true);
			if(Swiped) G->FuelCard->Swipe();
		}
	}
	G->Station->MirrorBasket(Id,Slots,Inventory,S47J::Int(D.View,TEXT("bagged")),S47J::Str(D.View,TEXT("total")));
	const int32 VisitsDone=S47J::Int(D.View,TEXT("closed")), Sales=S47J::Int(D.View,TEXT("sales"));
	FString Goal;
	if(Id.IsEmpty())
	{
		Goal=VisitsDone==0 ? TEXT("Wait for the next driver at the counter.") : S47J::Str(D.View,TEXT("receipt"));
	}
	else
	{
		Goal=FString::Printf(TEXT("County relief clerk   /   Bagged %d of %d   /   %s"),S47J::Int(D.View,TEXT("bagged")),Slots.Num(),*S47J::Str(D.View,TEXT("total")));
	}
	if(G->LastObjective!=Goal) { D.M->UI->Objective(Goal); G->LastObjective=Goal; }
	if(D.LastFloorSales!=INDEX_NONE && VisitsDone>D.LastFloorClosed && Sales>D.LastFloorSales) G->Station->SaleSound();
	D.LastFloorClosed=VisitsDone; D.LastFloorSales=Sales;
}
bool FS47MidnightLink::ProcessFloor(const TArray<FString>& Parts)
{
	auto& D=*Desk;
	const auto S=D.M->Midnight;
	if(!S || Parts.IsEmpty()) return false;
	const double Now=FPlatformTime::Seconds();
	if(Parts[0]==TEXT("FLOOR"))
	{
		if(Parts.Num()!=1 || D.Floor) return true;
		D.Floor=true; D.GuestPos=FS47MidnightStation::GuestCounterSpot(); D.GuestYaw=0.; D.GuestPitch=0.; D.GuestEye=1.62;
		D.LastPoseAt=Now; D.FloorReplyNumber=0; D.FloorReply.Reset(); D.Corrections=0; D.NextPublish=0.;
		S->Station->ShowPartner(D.GuestPos,D.GuestYaw,D.GuestPitch,true);
		D.M->UI->Toast(TEXT("The county clerk joined you at the counter."));
		return true;
	}
	if(Parts[0]==TEXT("MOVE"))
	{
		if(!D.Floor || Parts.Num()!=6) return true;
		double P[5];
		for(int32 I=0;I<5;++I)
			if(Parts[I+1].Len()>16 || !FDefaultValueHelper::ParseDouble(Parts[I+1],P[I]) || !FMath::IsFinite(P[I])) return true;
		if(FMath::Abs(P[2])>UE_PI+.001 || FMath::Abs(P[3])>UE_HALF_PI+.001 || P[4]<.55 || P[4]>1.98) return true;
		const FVector2D To(P[0],P[1]);
		const double Reach=7.*FMath::Clamp(Now-D.LastPoseAt,0.,.6)+.04;
		if(!To.Equals(D.GuestPos,.005) && (FVector2D::Distance(D.GuestPos,To)>Reach || !S->Station->CanWalkPartner(D.GuestPos,To)))
		{ ++D.Corrections; D.NextPublish=0.; return true; }
		D.LastPoseAt=Now; D.GuestPos=To; D.GuestYaw=P[2]; D.GuestPitch=P[3]; D.GuestEye=P[4];
		S->Station->ShowPartner(To,D.GuestYaw,D.GuestPitch,true); return true;
	}
	if(Parts[0]!=TEXT("SCAN") && Parts[0]!=TEXT("PAY")) return false;
	if(!D.Floor || Parts.Num()!=3 || Parts[1].IsEmpty() || Parts[1]!=Ticket() || Now-D.LastPoseAt>.9) return true;
	const double Floor=D.M->Player->GroundAt(D.GuestPos.X,D.GuestPos.Y,5.446);
	const FVector Eye=S47Three::ToUE(D.GuestPos.X,Floor+D.GuestEye,D.GuestPos.Y);
	const double Cos=FMath::Cos(D.GuestPitch);
	const FVector Forward(-FMath::Sin(D.GuestYaw)*Cos,-FMath::Cos(D.GuestYaw)*Cos,FMath::Sin(D.GuestPitch));
	if(Parts[0]==TEXT("PAY"))
	{
		if(Parts[2]!=TEXT("-") || !S->Station->RegisterAtView(Eye,Forward)) return true;
		if(S->Counter->BaggedCount()!=S->Counter->BasketSize()) D.FloorReply=TEXT("Bag every item before taking payment.");
		else { S->ResolveVisit(ES47MidnightAction::Serve,true,INDEX_NONE,true); D.FloorReply=S->Counter->Summary(); }
		++D.FloorReplyNumber;
	}
	else
	{
		const int32 Slot=S->Station->SlotAtView(Eye,Forward);
		if(Slot!=INDEX_NONE && Parts[2]==FString::FromInt(Slot))
		{
			S->ResolveVisit(ES47MidnightAction::Scan,true,Slot,true);
			D.FloorReply=S->Counter->LatestDetail(); ++D.FloorReplyNumber;
		}
	}
	D.NextPublish=0.; return true;
}
FString FS47MidnightLink::FloorPrompt(UPrimitiveComponent** Target) const
{
	auto& D=*Desk;
	const auto S=D.M->Midnight;
	if(!S || !D.View) return {};
	if(S->Station->TerminalInReach()) return S->Station->ShopPowerOut() ? TEXT("County terminal / no power") : TEXT("Use county clerk terminal");
	const int32 Slot=S->Station->ProductSlotInReach();
	const auto Names=S47J::Strs(D.View,TEXT("products"));
	if(Names.IsValidIndex(Slot))
	{
		if(Target) *Target=S->Station->ProductMesh(Slot);
		return TEXT("Scan and bag ")+Names[Slot];
	}
	if(S->Station->RegisterInReach()) return TEXT("Ring up sale   ")+S47J::Str(D.View,TEXT("total"));
	return {};
}
void FS47MidnightLink::FloorUse()
{
	auto& D=*Desk;
	const auto S=D.M->Midnight;
	if(!S || !D.View) return;
	if(S->Station->TerminalInReach()) { if(!S->Station->ShopPowerOut()) ShowGuest(); else D.M->UI->Toast(TEXT("County terminal / no power")); return; }
	const int32 Slot=S->Station->ProductSlotInReach();
	SendPose();
	if(Slot!=INDEX_NONE) SendRequest(TEXT("SCAN"),FString::FromInt(Slot));
	else if(S->Station->RegisterInReach()) SendRequest(TEXT("PAY"),TEXT("-"));
}

void FS47MidnightLink::Stop()
{
	if(Desk->Listener && Desk->Floor && Desk->M->Midnight) Desk->M->Midnight->Station->ClearPartner();
	Desk->Floor=false; Desk->LeaveFloor=false;
	ReleaseSocket(Desk->Listener);
	Desk->Drop(TEXT("County line closed."));
	Desk->RefreshGuest=false;
}
FString FS47MidnightLink::Ticket() const
{
	const auto S=Desk->M->Midnight;
	if(!S || S->Stage!=FS47MidnightShift::EStage::Serving || !S->Counter->HasCustomer() || !S->Station->AtCounter()) return {};
	return FString::Printf(TEXT("%s-%d-%d"),*Desk->Generation,S->Night,S->Counter->Completed()+1);
}
FString FS47MidnightLink::HostNote() const
{
	return !Desk->Note.IsEmpty() && Desk->NoteTicket==Ticket() ? TEXT("County clerk: ")+Desk->Note : FString();
}
void FS47MidnightLink::CloseTicket(int32 Completed,const FString& Result,int32 SalesCents)
{
	if(!Desk->Listener || !Desk->M->Midnight) return;
	const int32 Night=Desk->M->Midnight->Night;
	Desk->LastReceipt=FString::Printf(TEXT("%s-%d-%d   %s   /   Till $%d.%02d"),*Desk->Generation,Night,Completed,*Result,SalesCents/100,SalesCents%100);
	Desk->LastSnapshot.Reset(); Desk->NextPublish=0.;
}
FString FS47MidnightLink::Snapshot() const
{
	const auto S=Desk->M->Midnight;
	if(!S) return {};
	const FString Id=Ticket();
	auto O=S47J::New();
	S47J::Set(O,TEXT("id"),Id);
	S47J::Set(O,TEXT("night"),S->Night);
	S47J::Set(O,TEXT("closed"),S->Counter->Completed());
	S47J::Set(O,TEXT("sales"),S->Counter->SalesCents());
	if(Desk->Floor)
	{
		const auto Shopper=S->Station->ShopperView();
		S47J::Set(O,TEXT("shopper"),Shopper.Serial);
		S47J::Set(O,TEXT("carrying"),Shopper.Carrying);
		if(Shopper.Carrying)
		{
			TArray<FString> Bag;
			for(int32 Product:Shopper.Bag) Bag.Add(FString::FromInt(Product));
			S47J::Set(O,TEXT("carryBag"),Bag);
		} S47J::Set(O,TEXT("rig"),Shopper.Role); S47J::Set(O,TEXT("phase"),Shopper.Phase);
		S47J::Set(O,TEXT("sx"),Shopper.Position.X); S47J::Set(O,TEXT("sz"),Shopper.Position.Y); S47J::Set(O,TEXT("syaw"),Shopper.Heading);
		S47J::Set(O,TEXT("power"),!S->Station->ShopPowerOut());
		S47J::Set(O,TEXT("washroomDoors"),S->Station->WashroomDoors());
		S47J::Set(O,TEXT("tray"),!S->Station->HasSidearm());
		S47J::Set(O,TEXT("replyNumber"),Desk->FloorReplyNumber);
		S47J::Set(O,TEXT("reply"),Desk->FloorReply);
		const auto* Clerk=Desk->M->Player.Get();
		S47J::Set(O,TEXT("hx"),Clerk->Pos.X); S47J::Set(O,TEXT("hz"),Clerk->Pos.Z); S47J::Set(O,TEXT("heading"),Clerk->Yaw); S47J::Set(O,TEXT("pitch"),Clerk->Pitch);
		S47J::Set(O,TEXT("gx"),Desk->GuestPos.X); S47J::Set(O,TEXT("gz"),Desk->GuestPos.Y); S47J::Set(O,TEXT("correction"),Desk->Corrections);
	}
	S47J::Set(O,TEXT("receipt"),Desk->LastReceipt.Left(500));
	if(!Id.IsEmpty())
	{
		if(Desk->SharedCard==Id) S47J::Set(O,TEXT("card"),S->Counter->PresentedCard());
		if(Desk->Floor && Desk->SharedCard==Id)
		{
			S47J::Set(O,TEXT("permit"),S->Counter->PaperPermit());
			S47J::Set(O,TEXT("print"),S->Counter->PresentedCard(true)); S47J::Set(O,TEXT("photo"),S->Counter->PaperPermit() ? INDEX_NONE : S->Counter->Appearance());
		}
		if(Desk->Floor)
		{
			S47J::Set(O,TEXT("total"),S->Counter->RegisterDisplay());
			TArray<FString> Slots,Names,Inventory;
			for(int32 I=0;I<S->Counter->BasketSize();++I)
			{
				Slots.Add(FString::FromInt(S->Counter->ProductAtSlot(I)));
				Inventory.Add(FString::FromInt(S->Counter->ProductOnTicket(I)));
				Names.Add(S->Counter->ProductNameAtSlot(I));
			}
			S47J::Set(O,TEXT("slots"),Slots); S47J::Set(O,TEXT("inventory"),Inventory); S47J::Set(O,TEXT("products"),Names);
		}
		S47J::Set(O,TEXT("note"),HostNote());
		S47J::Set(O,TEXT("file"),Desk->OpenFileTicket==Id ? Desk->OpenFile : FString());
		S47J::Set(O,TEXT("fileIndex"),Desk->OpenFileTicket==Id ? Desk->FileIndex : INDEX_NONE);
		S47J::Set(O,TEXT("bagged"),S->Counter->BaggedCount());
		S47J::Set(O,TEXT("count"),S->Counter->BasketSize());
	}
	return S47J::Write(O);
}

void FS47MidnightLink::ProcessCommand(const FString& Line)
{
	auto& D=*Desk;
	if(Line==TEXT("PING")) return;
	if(D.State==EDeskState::Greeting)
	{
		if(Line!=TEXT("CALICHE-DESK/1")) { D.Drop(TEXT("Incompatible county desk. Line remains open.")); return; }
		D.State=EDeskState::Approval;
		D.Status=TEXT("Incoming county clerk at ")+D.PeerAddress+TEXT(". Accept the clerk on the county line.");
		D.M->UI->Toast(D.Status,5.f);
		return;
	}
	if(D.State==EDeskState::Joining && Line==TEXT("ADMITTED"))
	{
		D.State=EDeskState::Guest; D.Status=TEXT("Connected to the Caliche night desk."); return;
	}
	if(D.State==EDeskState::Guest)
	{
		auto View=S47J::Read(Line);
		if(!View || !View->HasTypedField<EJson::String>(TEXT("id"))) { D.Drop(TEXT("County desk sent an invalid record.")); return; }
		const bool PortraitChanged=S47J::Int(D.View,TEXT("fileIndex"),INDEX_NONE)!=S47J::Int(View,TEXT("fileIndex"),INDEX_NONE);
		D.View=MoveTemp(View);
		if(InGuestShop()) ApplyFloorSnapshot();
		if(PortraitChanged && !D.ShowingIndex && !D.ConfirmingHold) D.RefreshGuest=true;
		return;
	}
	if(D.State!=EDeskState::Hosting) { D.Drop(TEXT("County request arrived before admission.")); return; }
	TArray<FString> Parts;
	Line.ParseIntoArray(Parts,TEXT("\t"),false);
	if(ProcessFloor(Parts)) return;
	const FString Active=Ticket();
	if(Parts.Num()!=3 || Active.IsEmpty() || Parts[1]!=Active) return;
	if(D.SharedCard!=Active) return;
	if(D.Floor && D.M->Midnight->Station->ShopPowerOut()) return;
	auto S=D.M->Midnight;
	if(Parts[0]==TEXT("HOLD") && Parts[2]==TEXT("-") && D.OpenFileTicket==Active && !D.OpenFile.IsEmpty())
	{
		S->EndConversation();
		S->ResolveVisit(ES47MidnightAction::Refuse,true);
		return;
	}
	if(Parts[2].Len()!=1 || Parts[2][0]<'0' || Parts[2][0]>'9') return;
	const int32 Index=Parts[2][0]-'0';
	if(Parts[0]==TEXT("FILE"))
	{
		D.OpenFile=S->Counter->AccountFile(Index); D.OpenFileTicket=Active; D.FileIndex=Index;
	}
	else if(Parts[0]==TEXT("NOTE") && Index<UE_ARRAY_COUNT(Notes) && D.OpenFileTicket==Active && !D.OpenFile.IsEmpty())
	{
		if(D.NoteTicket==Active && D.Note==Notes[Index]) return;
		D.NoteTicket=Active; D.Note=Notes[Index];
		D.M->UI->Toast(HostNote(),3.f);
	}
}
void FS47MidnightLink::Tick()
{
	auto& D=*Desk;
	if(D.LeaveFloor)
	{
		D.LeaveFloor=false;
		if(InGuestShop()) { D.M->Flow->ToTitle(); return; }
	}
	if(D.RestoreTitle)
	{
		D.RestoreTitle=false;
		if(D.M->Mode==US47Main::EMode::Title && !D.M->UI->Modal()) D.M->Flow->ShowTitleAgain();
	}
	if(D.RefreshGuest)
	{
		D.RefreshGuest=false;
		if((D.M->Mode==US47Main::EMode::Title || D.FloorDeskOpen) && D.M->UI->Modal()) ShowGuest();
	}
	if(!D.Peer && !D.Listener) return;
	if((D.Listener && !D.M->Midnight) || (!D.Listener && D.M->Mode!=US47Main::EMode::Title && !InGuestShop())) { Stop(); return; }
	const double Now=FPlatformTime::Seconds();
	if(D.Listener && !D.Peer)
	{
		bool Pending=false;
		if(!D.Listener->HasPendingConnection(Pending) || !Pending) return;
		auto Addr=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
		auto* Client=D.Listener->Accept(*Addr,TEXT("County desk guest"));
		if(!Client) return;
		uint32 Ip=0; Addr->GetIp(Ip);
		if(!LocalRange(Ip)) { ReleaseSocket(Client); return; }
		D.SetPeer(Client,EDeskState::Greeting); D.PeerAddress=Addr->ToString(false);
	}
	if(!D.Peer) return;
	if(D.State==EDeskState::Connecting)
	{
		const auto State=D.Peer->GetConnectionState();
		if(State==SCS_ConnectionError || Now-D.ConnectedAt>7.) { D.Drop(TEXT("No reply from the station.")); return; }
		if(State!=SCS_Connected) return;
		D.State=EDeskState::Joining;
		D.Status=TEXT("Waiting for the host to admit the county clerk.");
		D.Queue(TEXT("CALICHE-DESK/1"));
	}
	if(!D.Peer) return;
	if((D.State==EDeskState::Greeting && Now-D.ConnectedAt>5.) || ((D.State==EDeskState::Joining || D.State==EDeskState::Approval) && Now-D.ConnectedAt>90.) || Now-D.LastReceived>15.)
	{ D.Drop(TEXT("County line timed out. Reconnect to resume.")); return; }
	if(Now-D.LastPing>=3.) { D.LastPing=Now; if(!D.Queue(TEXT("PING"))) return; }
	if(D.State==EDeskState::Guest && InGuestShop() && Now>=D.NextPose)
	{
		D.NextPose=Now+.1; SendPose();
		if(!D.Peer) return;
	}
	uint8 Bytes[4096];
	if(D.Peer->Wait(ESocketWaitConditions::WaitForRead,FTimespan::Zero()))
	{
		int32 Count=0;
		if(!D.Peer->Recv(Bytes,UE_ARRAY_COUNT(Bytes),Count) || Count<=0) { D.Drop(D.Listener ? TEXT("County clerk disconnected. The line is open.") : TEXT("Station disconnected. Call again to resume.")); return; }
		D.Input.Append(Bytes,Count); D.LastReceived=Now;
	}
	int32 End=0;
	for(int32 I=0;I<8 && D.Peer && D.Input.Find(uint8('\n'),End);++I)
	{
		int32 Nul=INDEX_NONE;
		if(End<=0 || End>MaxLine || (D.Input.Find(uint8(0),Nul) && Nul<End)) { D.Drop(TEXT("Invalid county frame.")); return; }
		FUTF8ToTCHAR Text(reinterpret_cast<const UTF8CHAR*>(D.Input.GetData()),End);
		const FString Line(Text.Length(),Text.Get());
		D.Input.RemoveAt(0,End+1,EAllowShrinking::No);
		ProcessCommand(Line);
	}
	if(!D.Peer) return;
	if(D.Input.Num()>MaxLine*2 || (D.Input.Num()>MaxLine && !D.Input.Contains(uint8('\n')))) { D.Drop(TEXT("County message exceeded the limit.")); return; }
	if(D.State==EDeskState::Hosting && Now>=D.NextPublish)
	{
		D.NextPublish=Now+.12;
		const FString NewState=Snapshot();
		if(NewState!=D.LastSnapshot)
		{
			if(!D.Queue(NewState)) return;
			D.LastSnapshot=NewState;
		}
	}
	if(!D.Output.IsEmpty() && D.Peer->Wait(ESocketWaitConditions::WaitForWrite,FTimespan::Zero()))
	{
		int32 Sent=0;
		if(!D.Peer->Send(D.Output.GetData(),D.Output.Num(),Sent) || Sent<0) { D.Drop(TEXT("Connection to the county desk was lost.")); return; }
		D.Output.RemoveAt(0,Sent,EAllowShrinking::No);
	}
}
bool FS47MidnightLink::SendRequest(const FString& Command,const FString& Argument)
{
	const FString Id=S47J::Str(Desk->View,TEXT("id"));
	return Desk->State==EDeskState::Guest && !Id.IsEmpty() && Desk->Queue(Command+TEXT("\t")+Id+TEXT("\t")+Argument);
}
void FS47MidnightLink::OpenHost(US47Main* M)
{
	if(!M || !M->Midnight || !M->UI) return;
	auto Link=GetDesk(M);
	if(Link->Desk->Generation.IsEmpty()) Link->BeginShift();
	Link->ShowHost();
}
void FS47MidnightLink::OpenJoin(US47Main* M)
{
	if(M && M->UI && M->Mode==US47Main::EMode::Title) GetDesk(M)->ShowGuest();
}
void FS47MidnightLink::ShowHost()
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightLink> Weak=AsShared();
	auto& D=*Desk;
	TArray<FW> Rows{Text(TEXT("A second clerk can check county files, leave a finding or stop a sale. Admit one clerk at a time.")),
		Text(TAttribute<FString>::CreateLambda([Weak]{ auto L=Weak.Pin(); return L ? L->Desk->Status : FString(); }),0)};
	if(!D.Listener)
	{
		const auto Listen=[Weak](bool LAN){ if(auto L=Weak.Pin()) { L->Desk->Listen(LAN); L->ShowHost(); } };
		Rows.Add(Button(TEXT("Open local county line"),[Listen]{ Listen(false); }));
		Rows.Add(Button(TEXT("Open county line on LAN"),[Listen]{ Listen(true); }));
	}
	else
	{
		auto Waiting=TAttribute<bool>::CreateLambda([Weak]{ auto L=Weak.Pin(); return L && L->Desk->State==EDeskState::Approval; });
		Rows.Add(Button(TEXT("Accept county clerk"),[Weak]{
			if(auto L=Weak.Pin(); L && L->Desk->State==EDeskState::Approval)
			{
				L->Desk->State=EDeskState::Hosting; L->Desk->Status=TEXT("County clerk admitted from ")+L->Desk->PeerAddress;
				L->Desk->Queue(TEXT("ADMITTED")); L->Desk->LastSnapshot.Reset(); L->Desk->NextPublish=0.;
			}
		},true,Waiting));
		Rows.Add(Button(TEXT("Decline county clerk"),[Weak]{ if(auto L=Weak.Pin(); L && L->Desk->State==EDeskState::Approval) L->Desk->Drop(TEXT("Call declined. Line open.")); },false,Waiting));
		Rows.Add(Button(TEXT("Close county line"),[Weak]{ if(auto L=Weak.Pin()) { L->Stop(); L->ShowHost(); } }));
	}
	Rows.Add(Button(TEXT("Return to station"),[Weak]{
		if(auto L=Weak.Pin(); L && L->Desk->M->Midnight)
		{
			auto S=L->Desk->M->Midnight;
			if(S->Stage==FS47MidnightShift::EStage::Timecard) S->OpenTimecard(); else S->OpenTerminal();
		}
	}));
	D.M->UI->Open(Shell(D.M->UI,TEXT("CALICHE  /  COUNTY LINE"),Col(Rows),760));
}

void FS47MidnightLink::GuestClosed()
{
	if(Desk->ChangingPage) return;
	Desk->FloorDeskOpen=false;
	if(InGuestShop()) return;
	Stop();
	Desk->RestoreTitle=true;
}
void FS47MidnightLink::ShowGuest(bool Index)
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightLink> Weak=AsShared();
	auto& D=*Desk;
	D.ShowingIndex=Index; D.ConfirmingHold=false;
	D.FloorDeskOpen=InGuestShop();
	auto Live=[Weak](auto Get) { return TAttribute<FString>::CreateLambda([Weak,Get]{ auto L=Weak.Pin(); return L ? Get(*L->Desk) : FString(); }); };
	auto Active=TAttribute<bool>::CreateLambda([Weak]{ auto L=Weak.Pin(); return L && !S47J::Str(L->Desk->View,TEXT("card")).IsEmpty(); });
	auto CanSign=TAttribute<bool>::CreateLambda([Weak]{ auto L=Weak.Pin(); return L && !S47J::Str(L->Desk->View,TEXT("file")).IsEmpty(); });
	TArray<FW> Rows;
	Rows.Add(Text(Live([](const FDesk& State){ return State.Status; }),0));
	if(D.State==EDeskState::Idle)
	{
		Rows.Add(Text(TEXT("Join a station on this computer or your local network. Ask the host to open the county line and admit you.")));
		Rows.Add(SNew(SEditableTextBox).Text(FText::FromString(D.Address)).OnTextChanged_Lambda([Weak](const FText& Value){
			if(auto L=Weak.Pin()) L->Desk->Address=Value.ToString().TrimStartAndEnd().Left(15);
		}));
		Rows.Add(Button(TEXT("Call station"),[Weak]{ if(auto L=Weak.Pin()) { L->Desk->Connect(); L->ShowGuest(); } }));
	}
	else
	{
		Rows.Add(Text(Live([](const FDesk& State) {
			const FString Id=S47J::Str(State.View,TEXT("id"));
			return Id.IsEmpty() ? FString(TEXT("No driver at the till.")) : FString::Printf(TEXT("Ticket %s   /   %d of %d bagged\n%s"),
				*Id,S47J::Int(State.View,TEXT("bagged")),S47J::Int(State.View,TEXT("count")),*S47J::Str(State.View,TEXT("card"),TEXT("Waiting for the station to check the document.")));
		}),0));
		if(!InGuestShop())
		{
			auto Admitted=TAttribute<bool>::CreateLambda([Weak]{auto L=Weak.Pin(); return L && L->Desk->State==EDeskState::Guest;});
			Rows.Add(Button(TEXT("Work the Caliche counter"),[Weak]{if(auto L=Weak.Pin()) L->EnterFloor();},true,Admitted));
		}
		if(Index)
		{
			TArray<FW> Left,Right;
			for(int32 Account:FS47MidnightCounter::FindAccounts(TEXT("")))
			{
				(Account%2 ? Right : Left).Add(Button(FS47MidnightCounter::AccountLabel(Account),[Weak,Account]{
					if(auto L=Weak.Pin()) { L->SendRequest(TEXT("FILE"),FString::FromInt(Account)); L->ShowGuest(); }
				},false,Active));
			}
			Rows.Add(Two(Col(Left),Col(Right)));
			Rows.Add(Button(TEXT("Back to driver"),[Weak]{ if(auto L=Weak.Pin()) L->ShowGuest(); }));
		}
		else
		{
			Rows.Add(Button(TEXT("Browse county index"),[Weak]{ if(auto L=Weak.Pin()) L->ShowGuest(true); },false,Active));
			const auto FileText=Text(Live([](const FDesk& State){ return S47J::Str(State.View,TEXT("file")); }),0);
			const int32 Account=S47J::Int(D.View,TEXT("fileIndex"),INDEX_NONE);
			if(auto* Portrait=S47MidnightPortrait::CountyPhoto(Account)) Rows.Add(Two(Image(Portrait,94.f),FileText,.18f,.82f));
			else Rows.Add(FileText);
			for(int32 I=0;I<UE_ARRAY_COUNT(Notes);++I)
				Rows.Add(Button(Notes[I],[Weak,I]{ if(auto L=Weak.Pin()) L->SendRequest(TEXT("NOTE"),FString::FromInt(I)); },false,CanSign));
			Rows.Add(Text(Live([](const FDesk& State){ return S47J::Str(State.View,TEXT("note")); }),0));
			Rows.Add(Button(TEXT("Issue a county hold"),[Weak]{
				if(auto L=Weak.Pin())
				{
					const FString TicketId=S47J::Str(L->Desk->View,TEXT("id"));
					const FString Card=S47J::Str(L->Desk->View,TEXT("card"));
					L->Desk->ConfirmingHold=true; L->Desk->ChangingPage=true;
					L->Desk->M->UI->Open(Shell(L->Desk->M->UI,TEXT("COUNTY HOLD"),Col({
						Text(TEXT("Refuse service to the driver on this ticket?\n")+TicketId+TEXT("\n")+Card),
						Action(TEXT("Confirm hold on this ticket"),[Weak,TicketId]{ if(auto Link=Weak.Pin()) {
							Link->Desk->Queue(TEXT("HOLD\t")+TicketId+TEXT("\t-")); Link->ShowGuest();
						} }),
						Button(TEXT("Return to driver"),[Weak]{ if(auto Link=Weak.Pin()) Link->ShowGuest(); })
					}),640),[Weak]{ if(auto Link=Weak.Pin()) Link->GuestClosed(); });
					L->Desk->ChangingPage=false;
				}
			},false,CanSign));
			Rows.Add(Text(Live([](const FDesk& State){ return S47J::Str(State.View,TEXT("receipt")); }),0));
		}
	}
	if(InGuestShop()) Rows.Add(Button(TEXT("Return to shop floor"),[Weak]{if(auto L=Weak.Pin()) L->Desk->M->UI->Close();}));
	else
	Rows.Add(Button(TEXT("Leave county desk"),[Weak] { if(auto L=Weak.Pin()) { L->Stop(); L->Desk->M->UI->Close(); } }));
	D.ChangingPage=true;
	D.M->UI->Open(Shell(D.M->UI,TEXT("CALICHE COUNTY  /  REMOTE DESK"),Col(Rows,4.f),790,true),
		[Weak]{ if(auto L=Weak.Pin()) L->GuestClosed(); });
	D.ChangingPage=false;
}

#if !UE_BUILD_SHIPPING
#include "S47CaseFieldTest.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#endif
void FS47MidnightLink::TestTick(US47Main* M)
{
#if !UE_BUILD_SHIPPING
	static const bool Host=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairHost"));
	static const bool Guest=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairGuest"));
	static const bool PaperPair=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairPaper"));
	static const bool FloorPair=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairFloor"));
	if(Host==Guest || !M || !M->Flow || !M->UI) return;
	static int32 Phase=0, FirstSales=0;
	static FString FirstId, GuestCardPath;
	static TArray<uint8> SavedGuestCard;
	static double Started=FPlatformTime::Seconds(), Next=0., LastProgress=Started;
	static int32 LastPhase=-1;
	const double Now=FPlatformTime::Seconds();
	if(Phase<0 || Now<Next) return;
	Next=Now+.12;
	auto End=[&](bool Pass,const FString& Detail){
		if(Pass) { UE_LOG(LogTemp,Display,TEXT("S47 County paired PASS: %s %s"),Host ? TEXT("host") : TEXT("guest"),*Detail); }
		else { UE_LOG(LogTemp,Error,TEXT("S47 County paired FAIL: %s phase %d %s"),Host ? TEXT("host") : TEXT("guest"),Phase,*Detail); }
		Phase=-1; FPlatformMisc::RequestExitWithStatus(false,Pass ? 0 : 1);
	};
	if(Phase!=LastPhase)
	{
		LastProgress=Now; LastPhase=Phase;
		UE_LOG(LogTemp,Display,TEXT("S47 county pair %s phase %d"),Host ? TEXT("host") : TEXT("guest"),Phase);
	}
	if(Now-Started>240. || Now-LastProgress>65.) { End(false,M->CountyLink ? M->CountyLink->Desk->Status : TEXT("No desk")); return; }
	if(Phase==0)
	{
		FString Dir;
		FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir);
		if(!Dir.StartsWith(TEXT("/tmp/")) || !FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir).StartsWith(TEXT("/tmp/")))
		{ End(false,TEXT("Both clerks require separate temporary profiles.")); return; }
		if(Guest && FloorPair && GuestCardPath.IsEmpty())
		{
			GuestCardPath=M->Flow->Saves.Dir / TEXT("caliche-night-shift.json");
			if(!IFileManager::Get().FileExists(*GuestCardPath))
			{
				IFileManager::Get().MakeDirectory(*M->Flow->Saves.Dir,true);
				if(!FFileHelper::SaveStringToFile(TEXT("{\"format\":1,\"seed\":11047,\"night\":7,\"huntsSurvived\":1}"),*GuestCardPath)) { End(false,TEXT("Could not seed guest timecard")); return; }
			}
			if(!FFileHelper::LoadFileToArray(SavedGuestCard,*GuestCardPath)) { End(false,TEXT("Could not read guest timecard")); return; }
		}
		if(M->Mode!=US47Main::EMode::Title) return;
		if(Host)
		{
			if(!M->Flow->SelectMidnightFromTitleForTest()) return;
		}
		else if(!M->Flow->SelectCountyDeskFromTitleForTest()) return;
		++Phase; return;
	}
	auto Click=[M](const FString& Label){return FS47CaseFieldTest::ClickVisibleButton(M,Label);};
	if(Host && Phase==1)
	{
		if(Click(TEXT("County desk support"))) ++Phase;
		return;
	}
	auto L=M->CountyLink;
	if(!L) return;
	auto& D=*L->Desk;
	// Both copies enter through the real title/timecard admission. The guest then chooses
	// a read-only shop, scans the next item and signs the single host-owned payment.
	if(FloorPair && (Host ? Phase>=6 : Phase>=2))
	{
		auto S=M->Midnight;
		const FString Id=Host ? L->Ticket() : S47J::Str(D.View,TEXT("id"));
		static bool GotFloorPhoto=false;
		static int32 PaperStep=0;
		FString ShotDir;
		if(!GotFloorPhoto && S && D.Floor && S->Station->PartnerVisibleForTest() && FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),ShotDir))
		{
			const FVector2D Other=Host ? D.GuestPos : FVector2D(S47J::Num(D.View,TEXT("hx")),S47J::Num(D.View,TEXT("hz")));
			const FVector Target=S47Three::ToUE(Other.X,M->Player->GroundAt(Other.X,Other.Y,M->Player->FloorY)+1.42,Other.Y);
			const FVector Look=Target-M->Player->EyeUE();
			M->Player->Yaw=FMath::Atan2(-Look.X,-Look.Y); M->Player->Pitch=FMath::Atan2(Look.Z,FVector2D(Look.X,Look.Y).Size());
			if(FVector::DotProduct(Look.GetSafeNormal(),M->Player->ForwardUE())>.98)
			{
				IFileManager::Get().MakeDirectory(*ShotDir,true);
				FScreenshotRequest::RequestScreenshot(ShotDir / (Host ? TEXT("shop-partner-at-counter-host.png") : TEXT("shop-partner-at-counter-guest.png")),true,false);
				GotFloorPhoto=true;
			}
			return;
		}
		auto Use=[&](int32 Slot)
		{
			if(!S->Station->AimForCountyPair(Slot) || M->UI->Modal() || !M->Player->OnUse) return false;
			if(Slot==INDEX_NONE ? !S->Prompt().StartsWith(TEXT("Ring up sale")) : S->Station->ProductSlotInReach()!=Slot || !S->Prompt().StartsWith(TEXT("Scan and bag"))) return false;
			M->Player->OnUse(TEXT("midnight:station")); return true;
		};
		auto UseAt=[&](FName Mark,const TCHAR* Prompt)
		{
			if (!S || M->UI->Modal() || !M->Player->OnUse) return false;
			FVector Stand,Aim;
			if (!FS47MidnightStation::Anchor(Mark,Stand,Aim)) return false;
			auto* Player=M->Player.Get();
			const FVector Look=S47Three::ToUE(Aim)-Player->EyeUE();
			Player->Yaw=FMath::Atan2(-Look.X,-Look.Y);
			Player->Pitch=FMath::Atan2(Look.Z,FVector2D(Look.X,Look.Y).Size());
			if (!S->Prompt().Contains(Prompt))
			{
				const FVector2D Towards(Stand.X-Player->Pos.X,Stand.Z-Player->Pos.Z);
				const FVector2D Step=Towards.GetClampedToMaxSize(.11);
				Player->MoveBy(Step.X,Step.Y);
				return false;
			}
			Player->OnUse(TEXT("midnight:station"));
			return M->UI->Modal();
		};
		if(Host)
		{
			if(!S) { End(false,TEXT("Missing station owner")); return; }
			if(Phase==6)
			{
				if(Id.IsEmpty())
				{
					for(int32 I=0;I<8 && !M->UI->Modal() && L->Ticket().IsEmpty();++I) S->Step(.1);
				}
				else if(Use(0))
				{
					if(!D.SharedCard.IsEmpty() || S->Counter->BasketSize()<2) { End(false,TEXT("ID was exposed before a physical scan, or basket too small")); return; }
					FirstId=Id; ++Phase;
				}
			}
			else if(Phase==7)
			{
				if(!D.Floor || !S->Station->PartnerVisibleForTest() || D.Corrections==0) return;
				if (PaperPair && PaperStep<12)
				{
					if (S->Night!=4 || S->Seed!=47 || !S->Counter->PaperPermit() || S->Counter->CustomerName()!=TEXT("Leon Perea"))
					{ End(false,TEXT("Wrong signed paper fixture")); return; }
					if (PaperStep<10 && D.SharedCard==Id) {End(false,TEXT("Permit shared before the correct file was explicitly compared"));return;}
					if (S->FuelCard->WasSwipedForTest()) {End(false,TEXT("Paper moved through the reader"));return;}
					switch(PaperStep)
					{
						case 0: if(UseAt(TEXT("CardReader"),TEXT("permit"))) ++PaperStep; break;
						case 1:
							if (!S->FuelCard->Examining() || S->ScanPresentedCard()) { End(false,TEXT("Paper not held, or stripe read succeeded")); return; }
							if (Click(TEXT("Set permit down"))) ++PaperStep;
							break;
						case 2: if(UseAt(TEXT("Terminal"),TEXT("terminal"))) ++PaperStep; break;
						case 3: if(Click(TEXT("Search county index"))) ++PaperStep; break;
						case 4: if(Click(TEXT("C-118   Ben Aragon"))) ++PaperStep; break;
						case 5: if(Click(TEXT("Compare printed permit"))) ++PaperStep; break;
						case 6: if(Click(TEXT("Back to index"))) ++PaperStep; break;
						case 7: if(Click(TEXT("C-263   Leon Perea"))) ++PaperStep; break;
						case 8: if(S->TerminalAccount==1 && S->bViewedRecord) ++PaperStep; break;
						case 9: if(Click(TEXT("Compare printed permit"))) ++PaperStep; break;
						case 10:
							if(D.SharedCard!=Id || S->FuelCard->WasSwipedForTest()) { End(false,TEXT("Matched permit did not reach the county line cleanly")); return; }
							if(Click(TEXT("Close"))) ++PaperStep;
							break;
						case 11: if(L->HostNote().Contains(TEXT("confirm the route"))) ++PaperStep; break;
					}
					return;
				}
				if(S->Counter->Completed()==1) { ++Phase; return; }
				if(S->Counter->BaggedCount()<2) return;
				for(int32 Slot=2;Slot<S->Counter->BasketSize();++Slot)
					if(S->Counter->ProductAtSlot(Slot)!=INDEX_NONE) { Use(Slot); return; }
				if(S->Counter->BaggedCount()==S->Counter->BasketSize()) ++Phase;
			}
			else if(Phase==8 && S->Counter->Completed()==1 && D.State==EDeskState::Listening)
			{
				const FString Expected=FirstId+(PaperPair ? TEXT("   Receipt 01. Leon Perea paid $2.30 and took the bag.   /   Till $2.30")
					: TEXT("   Receipt 01. Walt Maddox paid $2.90 and took the bag.   /   Till $2.90"));
				const bool WrongSeededSale=S->Seed==47 && S->Night==(PaperPair?4:3) && (S->Counter->SalesCents()!=(PaperPair?230:290) || D.LastReceipt!=Expected);
				if(WrongSeededSale || S->Counter->SalesCents()<=0 || !D.LastReceipt.Contains(FirstId) || S->Station->PartnerVisibleForTest()) { End(false,TEXT("Wrong till or colleague stayed after leaving")); return; }
				End(true,FString::Printf(TEXT("shared floor host: %d closed, %d cents | %s"),S->Counter->Completed(),S->Counter->SalesCents(),*D.LastReceipt));
			}
			return;
		}
		if(Phase==2)
		{
			if(D.State==EDeskState::Idle) { L->ShowGuest(); Phase=1; Next=Now+1.; return; }
			if(!Id.IsEmpty() && S47J::Int(D.View,TEXT("bagged"))==1 && Click(TEXT("Work the Caliche counter"))) ++Phase;
			return;
		}
		if(!S || !S->IsCountyFloor() || S->bCanWrite || S->ProfileFile()!=GuestCardPath) { End(false,TEXT("Guest acquired a local station timecard")); return; }
		if(Phase==3 && S->Station->PartnerVisibleForTest() && S->Station->AtCounter())
		{
			if(!S->Station->PackedItemForTest(0)) { End(false,TEXT("Joined mid-sale without the first item in the bag")); return; }
			if(D.View->HasField(TEXT("card"))) { End(false,TEXT("Unscanned card visible on guest")); return; }
			FirstId=Id; ++Phase;
		}
		else if(Phase==4)
		{
			if(FMath::Abs(S47J::Num(D.View,TEXT("gx"))-FS47MidnightStation::GuestCounterSpot().X)>.04)
			{
				D.Queue(TEXT("MOVE\t7999\t2110\t0\t0\t1.62")); ++Phase;
			}
			else if(FMath::Abs(M->Player->Pos.X-FS47MidnightStation::GuestCounterSpot().X)<.04) M->Player->MoveBy(-.10,.03);
		}
		else if(PaperPair && Phase==5 && D.Corrections>0 && PaperStep<6)
		{
			if (!S47J::Bool(D.View,TEXT("permit"))) return;
			const FString Printed=S47J::Str(D.View,TEXT("print"));
			if (!Printed.Contains(TEXT("Issued to Leon Perea")) || !Printed.Contains(TEXT("SHIFT DATE   1986-04-12"))
				|| S47J::Int(D.View,TEXT("photo"),INDEX_NONE)!=INDEX_NONE || S->FuelCard->WasSwipedForTest())
			{ End(false,TEXT("Shared permit had a foreign name, date, photo or magnetic swipe")); return; }
			switch(PaperStep)
			{
				case 0: if(UseAt(TEXT("Terminal"),TEXT("county clerk terminal"))) ++PaperStep; break;
				case 1: if(Click(TEXT("Browse county index"))) ++PaperStep; break;
				case 2: if(Click(TEXT("C-263   Leon Perea"))) ++PaperStep; break;
				case 3: if(S47J::Str(D.View,TEXT("file")).Contains(TEXT("County file: Leon Perea")) && Click(TEXT("Ask the driver to confirm the route."))) ++PaperStep; break;
				case 4: if(S47J::Str(D.View,TEXT("note")).Contains(TEXT("confirm the route")) && Click(TEXT("Return to shop floor"))) ++PaperStep; break;
				case 5:
				{
					const FVector2D Spot=FS47MidnightStation::GuestCounterSpot(), Pos(M->Player->Pos.X,M->Player->Pos.Z);
					if (FVector2D::Distance(Spot,Pos)<.06) { ++PaperStep; break; }
					const FVector2D Step=(Spot-Pos).GetClampedToMaxSize(.11); M->Player->MoveBy(Step.X,Step.Y);
					break;
				}
			}
		}
		else if(Phase==5 && D.Corrections>0 && Use(INDEX_NONE)) ++Phase;
		else if(Phase==6 && S47J::Str(D.View,TEXT("reply")).Contains(TEXT("Bag every item")) && S47J::Int(D.View,TEXT("closed"))==0 && Use(1))
		{
			L->SendRequest(TEXT("SCAN"),TEXT("1")); ++Phase;
		}
		else if(Phase==7 && S47J::Int(D.View,TEXT("bagged"))>=2 && S47J::Int(D.View,TEXT("bagged"))==S47J::Int(D.View,TEXT("count")) && Use(INDEX_NONE))
		{
			L->SendRequest(TEXT("PAY"),TEXT("-")); ++Phase;
		}
		else if(Phase==8 && S47J::Int(D.View,TEXT("closed"))==1)
		{
			if(FS47MidnightStation::BreakerDue(S47J::Int(D.View,TEXT("night"))) && !S->Station->ShopPowerOut()) { End(false,TEXT("Shop power did not follow the host")); return; }
			if(S47J::Bool(D.View,TEXT("carrying")) && !S->Station->ShopperHasBag()) { End(false,TEXT("Customer left the guest counter without the paid bag")); return; }
			const int32 Paid=S47J::Int(D.View,TEXT("sales"));
			const FString Receipt=S47J::Str(D.View,TEXT("receipt"));
			if(Paid<=0 || !S47J::Str(D.View,TEXT("receipt")).Contains(FirstId)) { End(false,TEXT("Incorrect shared sale receipt")); return; }
			M->Flow->ToTitle();
			TArray<uint8> CardAfter;
			if(!FFileHelper::LoadFileToArray(CardAfter,*GuestCardPath) || CardAfter!=SavedGuestCard) { End(false,TEXT("Guest timecard changed during co-op")); return; }
			if(M->Midnight || D.Peer || M->Mode!=US47Main::EMode::Title) { End(false,TEXT("Guest failed to leave shop")); return; }
			End(true,FString::Printf(TEXT("shared floor guest: 1 closed, %d cents | %s"),Paid,*Receipt));
		}
		return;
	}
	if(Host)
	{
		auto S=M->Midnight;
		if(!S) { End(false,TEXT("Lost station owner")); return; }
		switch(Phase)
		{
			case 2: if(Click(TEXT("Open local county line"))) ++Phase; break;
			case 3: if(D.State==EDeskState::Approval && Click(TEXT("Accept county clerk"))) ++Phase; break;
			case 4: if(Click(TEXT("Return to station"))) ++Phase; break;
			case 5: if(Click(TEXT("Clock in"))) ++Phase; break;
			case 6:
				if(!L->Ticket().IsEmpty() && D.SharedCard!=L->Ticket()) S->ScanPresentedCard();
				if(!L->HostNote().IsEmpty())
				{
					FirstId=L->Ticket();
					for(int32 Slot=0;Slot<S->Counter->BasketSize();++Slot) S->ResolveVisit(ES47MidnightAction::Scan,true,Slot);
					S->ResolveVisit(ES47MidnightAction::Serve,true);
					FirstSales=S->Counter->SalesCents();
					if(FirstSales<=0 || S->Counter->Completed()!=1) { End(false,TEXT("First sale did not post exactly once")); return; }
					++Phase;
				}
				break;
			case 7:
				if(!L->Ticket().IsEmpty() && D.SharedCard!=L->Ticket()) S->ScanPresentedCard();
				if(S->Counter->Completed()==2)
				{
					if(S->Counter->SalesCents()!=FirstSales || !D.LastReceipt.Contains(TEXT("Sale blocked"))) { End(false,TEXT("Remote hold charged or wrong receipt")); return; }
					++Phase;
				}
				break;
			case 8: if(D.State==EDeskState::Listening || D.State==EDeskState::Approval) { OpenHost(M); ++Phase; } break;
			case 9: if(D.State==EDeskState::Approval && Click(TEXT("Accept county clerk"))) ++Phase; break;
			case 10:
				if(D.State==EDeskState::Listening)
				{
					if(S->Counter->Completed()!=2 || S->Counter->SalesCents()!=FirstSales) { End(false,TEXT("Duplicate posted during reconnect")); return; }
					End(true,FString::Printf(TEXT("two tickets, one payment %d cents, remote hold, reconnect; first %s"),FirstSales,*FirstId));
				}
				break;
		}
		if(Phase==6 || Phase==7)
			for(int32 I=0;I<8 && !M->UI->Modal();++I) S->Step(.1);
		return;
	}
	if(M->Midnight) { End(false,TEXT("Guest created a local shift")); return; }
	const FString Id=S47J::Str(D.View,TEXT("id"));
	auto Browse=[&] { return Click(TEXT("Browse county index")); };
	auto ChooseAccount=[&] {
		const FString Card=S47J::Str(D.View,TEXT("card"));
		for(int32 I:FS47MidnightCounter::FindAccounts(TEXT("")))
		{
			const FString Label=FS47MidnightCounter::AccountLabel(I);
			FString Number,Name;
			if(Label.Split(TEXT("   "),&Number,&Name) && Card.Contains(Number)) return Click(Label);
		}
		return false;
	};
	switch(Phase)
	{
		case 1: case 9:
			if(Phase==9 && !M->UI->Modal())
			{
				if(!M->Flow->SelectCountyDeskFromTitleForTest()) { End(false,TEXT("Title selection did not recover after leaving")); return; }
			}
			if(Click(TEXT("Call station"))) ++Phase;
			break;
		case 2:
			if(D.State==EDeskState::Idle) { L->ShowGuest(); Phase=1; Next=Now+1.; break; }
			if(!Id.IsEmpty() && Browse()) { FirstId=Id; ++Phase; }
			break;
		case 3: case 5: if(ChooseAccount()) ++Phase; break;
		case 4:
			if(Id==FirstId) { if(!S47J::Str(D.View,TEXT("file")).IsEmpty()) Click(Notes[0]); }
			else if(!Id.IsEmpty() && S47J::Int(D.View,TEXT("closed"))==1 && Browse())
			{
				FirstSales=S47J::Int(D.View,TEXT("sales"));
				if(FirstSales<=0 || !S47J::Str(D.View,TEXT("receipt")).Contains(FirstId)) { End(false,TEXT("Host's saved receipt missing")); return; }
				L->Desk->Queue(TEXT("HOLD\t")+FirstId+TEXT("\t-"));
				++Phase;
			}
			break;
		case 6:
			if(!S47J::Str(D.View,TEXT("file")).IsEmpty() && Click(TEXT("Issue a county hold"))) ++Phase;
			break;
		case 7:
			if(Click(TEXT("Confirm hold on this ticket"))) { L->Desk->Queue(TEXT("HOLD\t")+Id+TEXT("\t-")); ++Phase; }
			break;
		case 8:
			if(S47J::Int(D.View,TEXT("closed"))==2)
			{
				if(S47J::Int(D.View,TEXT("sales"))!=FirstSales || !S47J::Str(D.View,TEXT("receipt")).Contains(TEXT("Sale blocked"))) { End(false,TEXT("Guest receipt disagrees with the till")); return; }
				if(Click(TEXT("Leave county desk"))) ++Phase;
			}
			break;
		case 10:
			if(S47J::Int(D.View,TEXT("closed"))==2 && S47J::Int(D.View,TEXT("sales"))==FirstSales && S47J::Str(D.View,TEXT("receipt")).Contains(TEXT("Sale blocked")))
			{
				L->Stop(); End(true,FString::Printf(TEXT("county file and finding, shared paid receipt %d cents, remote hold, reconnect snapshot"),FirstSales));
			}
			break;
	}
#endif
}
