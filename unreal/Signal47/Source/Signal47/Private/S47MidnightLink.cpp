#include "S47MidnightLink.h"
#include "S47MidnightStaffRoom.h" // STAFF ROOM
#include "S47CalicheLift.h" // MODELS5
#include "S47MidnightBackrooms.h"

#include "S47Flow.h"
#include "S47Json.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Engine/World.h"
#include "S47Keys.h"
#include "GameFramework/PlayerController.h"
#include "S47Three.h"
#include "Misc/DefaultValueHelper.h"
#include "S47MidnightCounter.h"
#include "S47MidnightFuelCard.h"
#include "S47MidnightPortrait.h"
#include "S47MidnightShift.h"
#include "S47MidnightStation.h"
#include "HAL/IConsoleManager.h"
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
	struct FInterviewField { const TCHAR* Label; ES47MidnightAction Action; };
	const FInterviewField InterviewFields[] = {
		{TEXT("Ask driver about birth date"), ES47MidnightAction::AskBirth},
		{TEXT("Ask driver about dispatch"), ES47MidnightAction::AskRoute}
	};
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
	S47J::FObj CrewPacket(const FS47MidnightCrewView& View)
	{
		const auto& Crew=View.Status;
		auto Out=S47J::New();
		S47J::Set(Out,TEXT("key"),Crew.SlipId); S47J::Set(Out,TEXT("live"),Crew.Active); S47J::Set(Out,TEXT("done"),Crew.Closed);
		S47J::Set(Out,TEXT("ax"),View.Tracker.X); S47J::Set(Out,TEXT("az"),View.Tracker.Y); S47J::Set(Out,TEXT("ay"),View.Heading);
		S47J::Set(Out,TEXT("seenGuest"),View.TargetGuest); S47J::Set(Out,TEXT("visible"),View.TrackerVisible);
		S47J::Set(Out,TEXT("help"),Crew.Helping); S47J::Set(Out,TEXT("elapsed"),Crew.HelpTime);
		S47J::Set(Out,TEXT("stopped"),Crew.Interrupted); S47J::Set(Out,TEXT("slips"),Crew.Reports); S47J::Set(Out,TEXT("slip"),Crew.Outcome);
		for(int32 I=0;I<2;++I)
		{
			const auto& C=Crew.Clerk[I]; auto O=S47J::New();
			S47J::Set(O,TEXT("state"),int32(C.Condition)); S47J::Set(O,TEXT("hp"),C.Health);
			S47J::Set(O,TEXT("time"),C.TimeLeft); S47J::Set(O,TEXT("hits"),C.Hits); S47J::Set(O,TEXT("falls"),C.Falls); S47J::Set(O,TEXT("up"),C.Revivals);
			S47J::Set(Out,I==0 ? TEXT("station") : TEXT("relief"),O);
		}
		return Out;
	}
	FS47MidnightCrewView ReadCrew(const S47J::FObj& In)
	{
		FS47MidnightCrewView View;
		auto& Crew=View.Status;
		Crew.SlipId=S47J::Str(In,TEXT("key")).Left(16); Crew.Active=S47J::Bool(In,TEXT("live")); Crew.Closed=S47J::Bool(In,TEXT("done"));
		View.Tracker={S47J::Num(In,TEXT("ax")),S47J::Num(In,TEXT("az"))}; View.Heading=S47J::Num(In,TEXT("ay"));
		View.TargetGuest=S47J::Bool(In,TEXT("seenGuest")); View.TrackerVisible=S47J::Bool(In,TEXT("visible"));
		Crew.Helping=FMath::Clamp(S47J::Int(In,TEXT("help"),INDEX_NONE),INDEX_NONE,1); Crew.HelpTime=FMath::Clamp(S47J::Num(In,TEXT("elapsed")),0.,Crew.AidSeconds);
		Crew.Interrupted=S47J::Int(In,TEXT("stopped")); Crew.Reports=S47J::Int(In,TEXT("slips")); Crew.Outcome=S47J::Str(In,TEXT("slip")).Left(320);
		for(int32 I=0;I<2;++I)
		{
			auto& C=Crew.Clerk[I]; const auto O=S47J::Obj(In,I==0 ? TEXT("station") : TEXT("relief"));
			C.Condition=ES47ClerkCondition(FMath::Clamp(S47J::Int(O,TEXT("state")),0,3)); C.Health=FMath::Clamp(S47J::Int(O,TEXT("hp"),100),0,100);
			C.TimeLeft=FMath::Clamp(S47J::Num(O,TEXT("time")),0.,Crew.RescueWindow); C.Hits=S47J::Int(O,TEXT("hits")); C.Falls=S47J::Int(O,TEXT("falls")); C.Revivals=S47J::Int(O,TEXT("up"));
		}
		return View;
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
	FString AnswerTicket, Answer, HeardTicket, PendingInterview;
	int32 AnswerNumber=0, HeardAnswer=0;
	bool CountyAsked=false;
	int32 FloorReplyNumber=0, LastFloorReply=0, DoorSequence=0;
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
		View.Reset(); PeerAddress.Reset(); PendingInterview.Reset(); HeardTicket.Reset(); HeardAnswer=0;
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
bool FS47MidnightLink::SharesShopFloor() const { return Desk->Floor; }

bool FS47MidnightLink::IsCurrentAnswer(const FString& Id,int32 Number) const
{
	const auto& D=*Desk;
	if(!D.Floor || Id.IsEmpty() || Number<=0) return false;
	if(D.State==EDeskState::Hosting) return D.AnswerNumber==Number && D.AnswerTicket==Id && Ticket()==Id;
	return D.State==EDeskState::Guest && D.View && D.HeardAnswer==Number && D.HeardTicket==Id
		&& S47J::Str(D.View,TEXT("id"))==Id && S47J::Num(D.View,TEXT("speechLeft"))>0.;
}

bool FS47MidnightLink::InterviewBusy() const
{
	const auto& D=*Desk;
	return D.State==EDeskState::Hosting && D.Floor && !D.AnswerTicket.IsEmpty()
		&& D.AnswerTicket==Ticket() && D.M->Midnight->Station->DriverReplyLeft()>0.;
}
void FS47MidnightLink::PublishAnswer(const FString& Line,bool CountyAsked)
{
	auto& D=*Desk;
	if (D.State!=EDeskState::Hosting || !D.Floor) return;
	const FString Id=Ticket();
	if (Id.IsEmpty()) return;
	if (Id!=D.AnswerTicket) D.AnswerNumber=0;
	D.AnswerTicket=Id; D.Answer=Line; D.CountyAsked=CountyAsked; ++D.AnswerNumber; D.NextPublish=0.;
	FString Name,Words;
	if(!D.M->Midnight->bTalking && Line.Split(TEXT("   "),&Name,&Words))
		D.M->Midnight->ShowCountyCaption(Id,D.AnswerNumber,Name,Words);
}
void FS47MidnightLink::EnterFloor()
{
	auto& D=*Desk;
	if(D.State!=EDeskState::Guest || D.Floor) return;
	D.ChangingPage=true;
	D.M->Flow->StartMidnight(true);
	D.ChangingPage=false;
	if(!InGuestShop()) return;
	D.Floor=true; D.DoorSequence=0; D.MirroredCard.Reset(); D.LastFloorReply=0; D.FloorDeskOpen=false; D.LastFloorClosed=0; D.LastFloorSales=INDEX_NONE; D.Corrections=0; D.NextPose=0.;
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
	const auto* PC=P->GetWorld()->GetFirstPlayerController();
	const bool Help=!Desk->M->UI->Modal() && PC && S47Keys::Down(PC,TEXT("use"));
	Desk->Queue(FString::Printf(TEXT("MOVE\t%.3f\t%.3f\t%.4f\t%.4f\t%.2f\t%d"),P->Pos.X,P->Pos.Z,Yaw,Pitch,Eye.Y-P->FloorY,int32(Help)));
}
void FS47MidnightLink::ApplyFloorSnapshot()
{
	auto& D=*Desk;
	const auto G=D.M->Midnight;
	if(!G || !D.View->HasField(TEXT("hx"))) return;
	const auto Crew=ReadCrew(S47J::Obj(D.View,TEXT("hunt")));
	G->Station->MirrorCrew(Crew);
	const bool Powered=S47J::Bool(D.View,TEXT("power"),true);
	if(!Powered && D.FloorDeskOpen && D.M->UI->Modal()) D.M->UI->Close();
	G->Station->MirrorPower(Powered);
	// TAKE-FX (s47.caliche.TakeFx): the host's last take moment, played here (in full when it was this relief's)
	if(const auto Take=S47J::Obj(D.View,TEXT("takeFx")); Take.IsValid())
		G->Station->MirrorTakeFx(S47J::Int(Take,TEXT("n")),S47J::Int(Take,TEXT("k")),{S47J::Num(Take,TEXT("x")),S47J::Num(Take,TEXT("z"))},
			S47J::Num(Take,TEXT("y")),S47J::Int(Take,TEXT("who")),S47J::Int(Take,TEXT("door"),INDEX_NONE));
	else G->Station->MirrorTakeFx(0,0,FVector2D::ZeroVector,0.,0,INDEX_NONE); // (none yet tonight: the first one the host sends is played)
	const auto Y=S47J::Obj(D.View,TEXT("yardBin"));
	G->Station->MirrorYardBin({S47J::Int(Y,TEXT("phase")),Y.IsValid(),S47J::Bool(Y,TEXT("taken")),S47J::Bool(Y,TEXT("figure")),S47J::Bool(Y,TEXT("answered")),
		S47J::Num(Y,TEXT("lid")),S47J::Num(Y,TEXT("yaw")),S47J::Num(Y,TEXT("lift")),{S47J::Num(Y,TEXT("x")),S47J::Num(Y,TEXT("z"))},false,S47J::Bool(Y,TEXT("camOnly")),
		FMath::Clamp(S47J::Int(Y,TEXT("pile")),0,1000),S47J::Str(Y,TEXT("pileKinds")).Left(16)}); // BINPILE
	G->Station->MirrorWashroomDoors(S47J::Int(D.View,TEXT("washroomDoors")));
	G->Station->MirrorWashFixtures(S47J::Int(D.View,TEXT("waterRunning")));
	S47CalicheLift::SetHostNight(S47J::Int(D.View,TEXT("night"))); // MODELS5 review: the host's night, so the car on the lift is the host's
	G->Station->MirrorTallClerk(S47J::Bool(D.View,TEXT("tall")), {S47J::Num(D.View,TEXT("tallX")),S47J::Num(D.View,TEXT("tallZ"))},
		S47J::Num(D.View,TEXT("tallYaw")),S47J::Bool(D.View,TEXT("tallMoving")));
	G->Station->MirrorExtraClerk(S47J::Bool(D.View,TEXT("payroll")), {S47J::Num(D.View,TEXT("px")),S47J::Num(D.View,TEXT("pz"))},
		S47J::Num(D.View,TEXT("pyaw")),S47J::Bool(D.View,TEXT("pslip")),S47J::Int(D.View,TEXT("punch")),S47J::Bool(D.View,TEXT("pheld")));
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
	const TArray<FString> Slots=S47J::Strs(D.View,TEXT("slots"));
	const TArray<FString> Inventory=S47J::Strs(D.View,TEXT("inventory"));
	TArray<FS47CheckoutLine> Lines;
	for (int32 I=0; I<FMath::Min3(Slots.Num(),Inventory.Num(),FS47MidnightCounter::MaxBasketSize); ++I)
	{
		int32 ProductId, SlotId;
		if (!FDefaultValueHelper::ParseInt(Inventory[I],ProductId) || !FDefaultValueHelper::ParseInt(Slots[I],SlotId)) break;
		const ES47Product Product=S47Products::Decode(ProductId);
		if (Product==ES47Product::None || (SlotId!=INDEX_NONE && SlotId!=ProductId)) break;
		Lines.Add({Product,SlotId==INDEX_NONE});
	}
	const FString Id=S47J::Str(D.View,TEXT("id"));
	FS47MidnightStation::FShopperView Shopper={S47J::Int(D.View,TEXT("shopper")),S47J::Int(D.View,TEXT("rig")),S47J::Int(D.View,TEXT("phase")),
		{S47J::Num(D.View,TEXT("sx")),S47J::Num(D.View,TEXT("sz"))},S47J::Num(D.View,TEXT("syaw")),false,{}};
	Shopper.Carrying=S47J::Bool(D.View,TEXT("carrying"));
	Shopper.Look=S47J::Int(D.View,TEXT("look"),INDEX_NONE); // LOCALS40: missing (an older host) = the body only
	for (const FString& Sku:S47J::Strs(D.View,TEXT("carryBag")))
	{
		int32 ProductId;
		if (Shopper.Bag.Num()==FS47MidnightCounter::MaxBasketSize || !FDefaultValueHelper::ParseInt(Sku,ProductId)) break;
		const ES47Product Product=S47Products::Decode(ProductId);
		if (Product!=ES47Product::None) Shopper.Bag.Add(Product);
	}
	G->Station->MirrorShopper(Shopper);
	if (D.HeardTicket!=Id) { D.HeardTicket=Id; D.HeardAnswer=0; D.PendingInterview.Reset(); }
	const int32 AnswerNumber=S47J::Int(D.View,TEXT("answerNumber"));
	if (AnswerNumber>D.HeardAnswer)
	{
		D.HeardAnswer=AnswerNumber;
		const FString Line=S47J::Str(D.View,TEXT("answer"));
		const double Left=S47J::Num(D.View,TEXT("speechLeft"));
		if (Left>0. && !Line.IsEmpty())
		{
			const bool AskedHere=D.PendingInterview==Id && S47J::Bool(D.View,TEXT("countyAsked"));
			if (AskedHere && D.FloorDeskOpen && !D.ShowingIndex && !D.ConfirmingHold && D.M->UI->Modal())
			{
				D.M->UI->Close();
				FVector Stand,Aim;
				if (FS47MidnightStation::Anchor(TEXT("CustomerTarget"),Stand,Aim))
				{
					const FVector Look=S47Three::ToUE(Aim)-D.M->Player->EyeUE();
					D.M->Player->Yaw=FMath::Atan2(-Look.X,-Look.Y);
					D.M->Player->Pitch=FMath::Atan2(Look.Z,FVector2D(Look.X,Look.Y).Size());
				}
			}
			FString Name,Words;
			if (Line.Split(TEXT("   "),&Name,&Words))
			{
				G->Station->SpeakDriver(Words);
				G->Station->StepDriverSpeech(FMath::Max(0.,G->Station->DriverReplyLeft()-Left));
				G->ShowCountyCaption(Id,AnswerNumber,Name,Words);
			}
		}
		D.PendingInterview.Reset();
	}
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
	G->Station->MirrorBasket(Id,Lines,S47J::Str(D.View,TEXT("total")));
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
	if(Crew.Status.Active || Crew.Status.Closed) Goal=Crew.Status.Readout(1);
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
		if(S->Stage==FS47MidnightShift::EStage::Hunt || S->Stage==FS47MidnightShift::EStage::Report)
		{
			auto Notice=S47J::New(); S47J::Set(Notice,TEXT("id"),TEXT("")); S47J::Set(Notice,TEXT("closedFloor"),true); D.Queue(S47J::Write(Notice)); return true;
		}
		D.Floor=true; D.GuestPos=FS47MidnightStation::GuestCounterSpot(); D.GuestYaw=0.; D.GuestPitch=0.; D.GuestEye=1.62;
		D.LastPoseAt=Now; D.DoorSequence=0; D.FloorReplyNumber=0; D.FloorReply.Reset(); D.Corrections=0; D.NextPublish=0.;
		S->Station->ShowPartner(D.GuestPos,D.GuestYaw,D.GuestPitch,true);
		D.M->UI->Toast(TEXT("The county clerk joined you at the counter."));
		return true;
	}
	if(Parts[0]==TEXT("MOVE"))
	{
		if(!D.Floor || (Parts.Num()!=6 && Parts.Num()!=7)) return true;
		if(Parts.Num()==7 && Parts[6]!=TEXT("0") && Parts[6]!=TEXT("1")) return true;
		double P[5];
		for(int32 I=0;I<5;++I)
			if(Parts[I+1].Len()>16 || !FDefaultValueHelper::ParseDouble(Parts[I+1],P[I]) || !FMath::IsFinite(P[I])) return true;
		if(FMath::Abs(P[2])>UE_PI+.001 || FMath::Abs(P[3])>UE_HALF_PI+.001 || P[4]<.55 || P[4]>1.98) return true;
		const FVector2D To(P[0],P[1]);
		const double Reach=(S->Station->GuestDown() ? .85 : 7.)*FMath::Clamp(Now-D.LastPoseAt,0.,.6)+.04;
		if(!To.Equals(D.GuestPos,.005) && (FVector2D::Distance(D.GuestPos,To)>Reach || !S->Station->CanWalkPartner(D.GuestPos,To)))
		{ ++D.Corrections; D.NextPublish=0.; return true; }
		D.LastPoseAt=Now; D.GuestPos=To; D.GuestYaw=P[2]; D.GuestPitch=P[3]; D.GuestEye=P[4];
		S->Station->ShowPartner(To,D.GuestYaw,D.GuestPitch,true);
		S->Station->ReliefInput(D.GuestEye,D.GuestYaw,D.GuestPitch,Parts.Num()==7 && Parts[6]==TEXT("1"));
		return true;
	}
	const bool Door=Parts[0]==TEXT("WASHDOOR");
	const bool Yard=Parts[0]==TEXT("YARD");
	const bool Water=Parts[0]==TEXT("WATER");
	if(!Door && !Water && !Yard && Parts[0]!=TEXT("SCAN") && Parts[0]!=TEXT("PAY")) return false;
	if(!D.Floor || Now-D.LastPoseAt>.9) return true;
	if(Door)
	{
		int32 Sequence=0;
		if(Parts.Num()!=5 || Parts[1]!=D.Generation || Parts[1].IsEmpty() || Parts[2].Len()>9
			|| !FDefaultValueHelper::ParseInt(Parts[2],Sequence) || Sequence<=D.DoorSequence
			|| (Parts[3].Len()!=1 || Parts[3][0]<'0' || Parts[3][0]>='0'+FS47MidnightBackrooms::DoorCount) || (Parts[4]!=TEXT("0") && Parts[4]!=TEXT("1"))) return true;
		D.DoorSequence=Sequence;
	}
	else if(Water)
	{
		int32 Sequence=0;
		if(Parts.Num()!=4 || Parts[1].IsEmpty() || Parts[1]!=D.Generation || Parts[2].Len()>9 ||
			!FDefaultValueHelper::ParseInt(Parts[2],Sequence) || Sequence<=D.DoorSequence ||
			Parts[3].Len()!=1 || Parts[3][0]<'0' || Parts[3][0]>'3') return true;
		D.DoorSequence=Sequence;
	}
	else if(Yard)
	{
		if(Parts.Num()!=3 || Parts[1].IsEmpty() || Parts[1]!=D.Generation || Parts[2].Len()!=1 ||
			Parts[2][0]<'1' || Parts[2][0]>'3' || S->Stage==FS47MidnightShift::EStage::Timecard ||
			S->Stage==FS47MidnightShift::EStage::Report || S->Stage==FS47MidnightShift::EStage::Prepare || S->Stage==FS47MidnightShift::EStage::Hunt) return true;
	}
	else if(Parts.Num()!=3 || Parts[1].IsEmpty() || Parts[1]!=Ticket()) return true;
	if(S->Station->TeamHunt() && (!Door || !S->Station->CrewPrompt(1).IsEmpty())) return true;
	const double Floor=D.M->Player->GroundAt(D.GuestPos.X,D.GuestPos.Y,5.446);
	const FVector Eye=S47Three::ToUE(D.GuestPos.X,Floor+D.GuestEye,D.GuestPos.Y);
	const double Cos=FMath::Cos(D.GuestPitch);
	const FVector Forward(-FMath::Sin(D.GuestYaw)*Cos,-FMath::Cos(D.GuestYaw)*Cos,FMath::Sin(D.GuestPitch));
	if(Door)
	{
		S->Station->SetPartnerWashroomDoor(Parts[3][0]-'0',Parts[4]==TEXT("1"),Eye,Forward);
		D.NextPublish=0.; return true;
	}
	if(Water)
	{
		S->Station->UseWashFixture(Parts[3][0]-'0',Eye,Forward);
		D.NextPublish=0.; return true;
	}
	if(Yard)
	{
		const FString Seen=S->Station->UsePartnerYardBin(FCString::Atoi(*Parts[2]),Eye,Forward);
		D.FloorReply=Seen.IsEmpty() ? TEXT("Out of reach or already handled.") : Seen;
		++D.FloorReplyNumber; D.NextPublish=0.;
		return true;
	}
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
	const int32 Door=S->Station->WashroomDoorAtView(D.M->Player->EyeUE(),D.M->Player->ForwardUE());
	if(Door!=INDEX_NONE) return FS47MidnightBackrooms::DoorAction(Door,(S->Station->WashroomDoors()&(1<<Door))!=0);
	if(S->Station->TeamHunt()) return {};
	const int32 Fixture=S->Station->WashFixtureAt(D.M->Player->EyeUE(),D.M->Player->ForwardUE());
	if(Fixture!=INDEX_NONE) return S->Station->WashFixturePrompt(Fixture);
	if(const int32 Yard=S->Station->YardActionAt(D.M->Player->EyeUE(),D.M->Player->ForwardUE())) return FS47MidnightStation::YardActionName(Yard);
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
	const int32 Door=S->Station->WashroomDoorAtView(D.M->Player->EyeUE(),D.M->Player->ForwardUE());
	const FString ShiftKey=S47J::Str(D.View,TEXT("floorShift"));
	if(Door!=INDEX_NONE && !ShiftKey.IsEmpty())
	{
		SendPose();
		const bool Open=(S->Station->WashroomDoors()&(1<<Door))==0;
		D.Queue(FString::Printf(TEXT("WASHDOOR\t%s\t%d\t%d\t%d"),*ShiftKey,++D.DoorSequence,Door,Open?1:0));
		return;
	}
	if(S->Station->TeamHunt()) return;
	const int32 Fixture=S->Station->WashFixtureAt(D.M->Player->EyeUE(),D.M->Player->ForwardUE());
	if(Fixture>=S47CalicheLift::IceFixtureBase) { S47CalicheLift::UseIceDoor(Fixture-S47CalicheLift::IceFixtureBase); return; } // MODELS5: the ice box's doors are a look on each screen
	if(Fixture>=S47MidnightStaffRoom::SpotBase) { S47MidnightStaffRoom::OpenSpot(D.M,Fixture); return; } // STAFF ROOM: the guest reads the staff room's notes on its own screen
	if(Fixture!=INDEX_NONE && !ShiftKey.IsEmpty())
	{
		SendPose();
		D.Queue(FString::Printf(TEXT("WATER\t%s\t%d\t%d"),*ShiftKey,++D.DoorSequence,Fixture));
		return;
	}
	if(const int32 Yard=S->Station->YardActionAt(D.M->Player->EyeUE(),D.M->Player->ForwardUE()); Yard && !ShiftKey.IsEmpty())
	{
		SendPose(); D.Queue(FString::Printf(TEXT("YARD\t%s\t%d"),*ShiftKey,Yard)); return;
	}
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
	S47J::Set(O,TEXT("shopOpen"),S->Stage!=FS47MidnightShift::EStage::Hunt && S->Stage!=FS47MidnightShift::EStage::Report);
	S47J::Set(O,TEXT("closed"),S->Counter->Completed());
	S47J::Set(O,TEXT("sales"),S->Counter->SalesCents());
		const auto Crew=S->Station->CrewView();
		if((Desk->Floor && Crew.Status.Active) || Crew.Status.Closed) S47J::Set(O,TEXT("hunt"),CrewPacket(Crew));
	if(Desk->Floor)
	{
		{ // TAKE-FX: the last take moment (a serial, so the guest plays each once)
			int32 TakeN=0, TakeKind=0, TakeWho=0, TakeDoor=INDEX_NONE; FVector2D TakeAt=FVector2D::ZeroVector; double TakeFloor=0.;
			if(S->Station->TakeFxView(TakeN,TakeKind,TakeAt,TakeFloor,TakeWho,TakeDoor))
			{
				auto Take=S47J::New(); S47J::Set(Take,TEXT("n"),TakeN); S47J::Set(Take,TEXT("k"),TakeKind); S47J::Set(Take,TEXT("x"),TakeAt.X); S47J::Set(Take,TEXT("z"),TakeAt.Y);
				S47J::Set(Take,TEXT("y"),TakeFloor); S47J::Set(Take,TEXT("who"),TakeWho); S47J::Set(Take,TEXT("door"),TakeDoor);
				S47J::Set(O,TEXT("takeFx"),Take);
			}
		}
		const auto Bin=S->Station->YardBinView();
		if(Bin.Present)
		{
			auto Y=S47J::New(); S47J::Set(Y,TEXT("phase"),Bin.Phase); S47J::Set(Y,TEXT("taken"),Bin.Taken); S47J::Set(Y,TEXT("lid"),Bin.Lid);
			S47J::Set(Y,TEXT("answered"),Bin.Answered); S47J::Set(Y,TEXT("wallet"),S->Station->TokenBalance()); S47J::Set(Y,TEXT("figure"),Bin.Figure); S47J::Set(Y,TEXT("x"),Bin.At.X); S47J::Set(Y,TEXT("z"),Bin.At.Y);
			S47J::Set(Y,TEXT("yaw"),Bin.Heading); S47J::Set(Y,TEXT("lift"),Bin.Lift); S47J::Set(Y,TEXT("camOnly"),Bin.CameraOnly);
			if(Bin.Pile>0) { S47J::Set(Y,TEXT("pile"),Bin.Pile); S47J::Set(Y,TEXT("pileKinds"),Bin.PileKinds); } // BINPILE: only with a heap
			S47J::Set(O,TEXT("yardBin"),Y);
		}
		FVector2D OtherClerk; double ClerkYaw=0.; bool HasSlip=false;
		S47J::Set(O,TEXT("punch"),S->Station->PayrollPunch()); S47J::Set(O,TEXT("pheld"),S->Station->HeldSlipOnBoard());
		bool TallMoving=false;
		if(S->Station->TallClerkView(OtherClerk,ClerkYaw,TallMoving))
		{
			S47J::Set(O,TEXT("tall"),true); S47J::Set(O,TEXT("tallX"),OtherClerk.X); S47J::Set(O,TEXT("tallZ"),OtherClerk.Y);
			S47J::Set(O,TEXT("tallYaw"),ClerkYaw); S47J::Set(O,TEXT("tallMoving"),TallMoving);
		}
		if(S->Station->ExtraClerkView(OtherClerk,ClerkYaw,HasSlip))
		{
			S47J::Set(O,TEXT("payroll"),true); S47J::Set(O,TEXT("px"),OtherClerk.X); S47J::Set(O,TEXT("pz"),OtherClerk.Y);
			S47J::Set(O,TEXT("pyaw"),ClerkYaw); S47J::Set(O,TEXT("pslip"),HasSlip);
		}
		const auto Shopper=S->Station->ShopperView();
		S47J::Set(O,TEXT("shopper"),Shopper.Serial);
		S47J::Set(O,TEXT("carrying"),Shopper.Carrying);
		if(Shopper.Carrying)
		{
			TArray<FString> Bag;
			for (ES47Product Product:Shopper.Bag) Bag.Add(FString::FromInt(S47Products::Encode(Product)));
			S47J::Set(O,TEXT("carryBag"),Bag);
		} S47J::Set(O,TEXT("rig"),Shopper.Role); S47J::Set(O,TEXT("phase"),Shopper.Phase);
		S47J::Set(O,TEXT("look"),Shopper.Look); // LOCALS40
		S47J::Set(O,TEXT("sx"),Shopper.Position.X); S47J::Set(O,TEXT("sz"),Shopper.Position.Y); S47J::Set(O,TEXT("syaw"),Shopper.Heading);
		S47J::Set(O,TEXT("power"),!S->Station->ShopPowerOut());
		S47J::Set(O,TEXT("washroomDoors"),S->Station->WashroomDoors());
		S47J::Set(O,TEXT("waterRunning"),S->Station->RunningWashFixtures());
		S47J::Set(O,TEXT("floorShift"),Desk->Generation);
		S47J::Set(O,TEXT("washroomAck"),Desk->DoorSequence);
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
			if (Desk->AnswerTicket==Id)
			{
				S47J::Set(O,TEXT("answerNumber"),Desk->AnswerNumber);
				S47J::Set(O,TEXT("answer"),Desk->Answer);
				S47J::Set(O,TEXT("countyAsked"),Desk->CountyAsked);
				// Round the countdown to desk refresh intervals; the authority checks the live animation.
				S47J::Set(O,TEXT("speechLeft"),FMath::CeilToDouble(S->Station->DriverReplyLeft()*10.)/10.);
			}
			S47J::Set(O,TEXT("total"),S->Counter->RegisterDisplay());
			TArray<FString> Slots,Names,Inventory;
			for (const FS47CheckoutLine& Line:S->Counter->Basket())
			{
				const FString IdText=FString::FromInt(S47Products::Encode(Line.Product));
				Slots.Add(Line.bBagged ? TEXT("-1") : IdText);
				Inventory.Add(IdText);
				Names.Add(Line.bBagged ? TEXT("") : S47Products::Get(Line.Product).Name);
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
		if(InGuestShop() && S47J::Bool(D.View,TEXT("closedFloor"))) { D.LeaveFloor=true; return; }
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
	if (Parts[0]==TEXT("ASK"))
	{
		if (!D.Floor || D.OpenFileTicket!=Active || D.OpenFile.IsEmpty() || InterviewBusy()) return;
		if (FPlatformTime::Seconds()-D.LastPoseAt>.9) return;
		const double Floor=D.M->Player->GroundAt(D.GuestPos.X,D.GuestPos.Y,5.446);
		const FVector Eye=S47Three::ToUE(D.GuestPos.X,Floor+D.GuestEye,D.GuestPos.Y);
		const double Cos=FMath::Cos(D.GuestPitch);
		const FVector Forward(-FMath::Sin(D.GuestYaw)*Cos,-FMath::Cos(D.GuestYaw)*Cos,FMath::Sin(D.GuestPitch));
		if (!S->Station->TerminalAtView(Eye,Forward)) return;
		const int32 Seen=D.AnswerTicket==Active ? D.AnswerNumber : 0;
		for (int32 I=0; I<UE_ARRAY_COUNT(InterviewFields); ++I)
		{
			// Bind the request to the open file and the last answer the clerk actually received.
			if (Parts[2]!=FString::Printf(TEXT("%d:%d:%d"),D.FileIndex,Seen,I)) continue;
			S->AskCountyFile(D.FileIndex,InterviewFields[I].Action,true);
			break;
		}
		return;
	}
	// LOCALS40: an index of up to forty accounts (two digits), checked against tonight's county index.
	int32 Index=INDEX_NONE;
	if(Parts[2].Len()<1 || Parts[2].Len()>2 || !FDefaultValueHelper::ParseInt(Parts[2],Index) || Index<0) return;
	if(Parts[0]==TEXT("FILE"))
	{
		if(Index>=FS47MidnightCounter::FindAccounts(FString()).Num()) return;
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
			if(S->Stage==FS47MidnightShift::EStage::Timecard) S->OpenTimecard();
			else if(S->Stage==FS47MidnightShift::EStage::Report) S->OpenReport(); else S->OpenTerminal();
		}
	}));
	D.M->UI->Open(Shell(D.M->UI,TEXT("CALICHE  /  COUNTY LINE"),Col(Rows),760));
}

void FS47MidnightLink::GuestClosed()
{
	if(Desk->ChangingPage) return;
	Desk->FloorDeskOpen=false; Desk->PendingInterview.Reset();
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
	if (Index) D.PendingInterview.Reset();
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
			auto Admitted=TAttribute<bool>::CreateLambda([Weak]{auto L=Weak.Pin(); return L && L->Desk->State==EDeskState::Guest && S47J::Bool(L->Desk->View,TEXT("shopOpen"));});
			Rows.Add(Button(TEXT("Work the Caliche counter"),[Weak]{if(auto L=Weak.Pin()) L->EnterFloor();},true,Admitted));
		}
		if(Index)
		{
			TArray<FW> Left,Right;
			const TArray<int32> Found=FS47MidnightCounter::FindAccounts(TEXT(""));
			int32 Slot=0;
			for(int32 Account:S47MidnightLocals40::Page(Found,S47MidnightLocals40::GuestPage())) // LOCALS40: ten a page past ten
			{
				(Slot++%2 ? Right : Left).Add(Button(FS47MidnightCounter::AccountLabel(Account),[Weak,Account]{
					if(auto L=Weak.Pin()) { L->SendRequest(TEXT("FILE"),FString::FromInt(Account)); L->ShowGuest(); }
				},false,Active));
			}
			Rows.Add(Two(Col(Left),Col(Right)));
			if(Found.Num()>S47MidnightLocals40::PageSize) // LOCALS40
			{
				const int32 Pages=(Found.Num()+S47MidnightLocals40::PageSize-1)/S47MidnightLocals40::PageSize;
				Rows.Add(Two(Button(FString::Printf(TEXT("Previous page   (%d of %d)"),S47MidnightLocals40::GuestPage()+1,Pages),[Weak]{
					if(auto L=Weak.Pin()) { S47MidnightLocals40::GuestPage()=FMath::Max(0,S47MidnightLocals40::GuestPage()-1); L->ShowGuest(true); } },false,Active),
					Button(TEXT("Next page"),[Weak,Pages]{
					if(auto L=Weak.Pin()) { S47MidnightLocals40::GuestPage()=FMath::Min(Pages-1,S47MidnightLocals40::GuestPage()+1); L->ShowGuest(true); } },false,Active)));
			}
			Rows.Add(Button(TEXT("Back to driver"),[Weak]{ if(auto L=Weak.Pin()) L->ShowGuest(); }));
		}
		else
		{
			Rows.Add(Button(TEXT("Browse county index"),[Weak]{ if(auto L=Weak.Pin()) L->ShowGuest(true); },false,Active));
			const auto FileText=Text(Live([](const FDesk& State){ return S47J::Str(State.View,TEXT("file")); }),0);
			const int32 Account=S47J::Int(D.View,TEXT("fileIndex"),INDEX_NONE);
			if(auto* Portrait=S47MidnightPortrait::CountyPhoto(Account)) Rows.Add(Two(Image(Portrait,94.f),FileText,.18f,.82f));
			else Rows.Add(FileText);
			if (InGuestShop() && Account!=INDEX_NONE)
			{
				const auto CanAsk=TAttribute<bool>::CreateLambda([Weak,Account]{
					auto L=Weak.Pin();
					return L && S47J::Int(L->Desk->View,TEXT("fileIndex"),INDEX_NONE)==Account &&
						!S47J::Str(L->Desk->View,TEXT("card")).IsEmpty() && S47J::Num(L->Desk->View,TEXT("speechLeft"))<=0.;
				});
				for (int32 I=0; I<UE_ARRAY_COUNT(InterviewFields); ++I)
					Rows.Add(Button(InterviewFields[I].Label,[Weak,Account,I]{
						if(auto L=Weak.Pin())
						{
							const auto& View=L->Desk->View;
							const FString Args=FString::Printf(TEXT("%d:%d:%d"),Account,S47J::Int(View,TEXT("answerNumber")),I);
							if(L->SendRequest(TEXT("ASK"),Args)) L->Desk->PendingInterview=S47J::Str(View,TEXT("id"));
						}
					},false,CanAsk,TEXT("Wait for the driver to finish answering.")));
				Rows.Add(Text(Live([](const FDesk& State){return S47J::Str(State.View,TEXT("answer"));}),0));
			}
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
			Rows.Add(Text(Live([](const FDesk& State){ return S47J::Str(S47J::Obj(State.View,TEXT("hunt")),TEXT("slip")); }),0));
		}
	}
	if(InGuestShop()) Rows.Add(Button(TEXT("Return to shop floor"),[Weak]{if(auto L=Weak.Pin()) L->Desk->M->UI->Close();}));
	else
	Rows.Add(Button(TEXT("Leave county desk"),[Weak] { if(auto L=Weak.Pin()) { L->Stop(); L->Desk->M->UI->Close(); } }));
	D.ChangingPage=true;
	D.M->UI->Open(Shell(D.M->UI,TEXT("SOCORRO COUNTY  /  REMOTE DESK"),Col(Rows,4.f),790,true),
		[Weak]{ if(auto L=Weak.Pin()) L->GuestClosed(); });
	D.ChangingPage=false;
}

#if !UE_BUILD_SHIPPING
#include "S47CaseFieldTest.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "S47MidnightBackrooms.h"
#include "S47ThreatNavigation.h"
#include "S47Web.h"
#include "S47HUD.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// Read the mounted game window. The wire packet, the case file and UMG assets
	// cannot substitute for the words the clerk is actually being shown.
	int32 InterviewWordsOnScreen(const FString& Words)
	{
		const auto Window=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		if(!Window || Words.IsEmpty()) return INDEX_NONE;
		const FSlateRect Screen=Window->GetWindowGeometryInWindow().GetRenderBoundingRect();
		int32 Count=0;
		TFunction<void(const TSharedRef<SWidget>&)> Visit=[&](const TSharedRef<SWidget>& W) {
			if(!W->GetVisibility().IsVisible() || W->GetRenderOpacity()<=0.f) return;
			if(W->GetTypeAsString()==TEXT("STextBlock"))
			{
				const auto& Geometry=W->GetPaintSpaceGeometry();
				const auto Size=Geometry.GetLocalSize();
				if(Size.X>0 && Size.Y>0 && FSlateRect::DoRectanglesIntersect(Screen,Geometry.GetRenderBoundingRect())
					&& StaticCastSharedRef<STextBlock>(W)->GetText().ToString().Contains(Words)) ++Count;
			}
			if(auto* Children=W->GetChildren())
				for(int32 I=0;I<Children->Num();++I) Visit(Children->GetChildAt(I));
		};
		Visit(Window.ToSharedRef());
		return Count;
	}
}
#endif
void FS47MidnightLink::ResetLegacySwitchesForTest()
{
#if !UE_BUILD_SHIPPING
	// s47.caliche.WholeShop: legacy test routes keep the d312 shop of three grocery rows; set before the shift is built.
	// S1 TrueForm, S2 GORE, S4 TRAFFIC, S5 Restless, S6 Glimpses and S3 Odd: written before them; all held at 0 (the walk-out, the pavement
	// hunter, no blood or charge, customers on foot who wait, no figures and the hunt's own start; LOCALS40: D319's eight locals).
	// D320: DEATHANIM (a shot figure vanishes as in D319) and PLAY-1208's eight (doors, prompts, island, mop, eyes, cars, bodies) too.
	for(const TCHAR* Off:{TEXT("s47.caliche.WholeShop"),TEXT("s47.caliche.TrueForm"),TEXT("s47.caliche.Gore"),TEXT("s47.caliche.Traffic"),TEXT("s47.caliche.Restless"),
		TEXT("s47.caliche.Glimpses"),TEXT("s47.caliche.OddVisitors"),TEXT("s47.caliche.Locals40"),TEXT("s47.caliche.DeathAnims"),TEXT("s47.caliche.EasyUse"),
		TEXT("s47.caliche.IslandWalk"),TEXT("s47.caliche.MopWater"),TEXT("s47.caliche.EyesOnHead"),TEXT("s47.caliche.CleanFirstNight"),TEXT("s47.caliche.TowFee"),
		TEXT("s47.caliche.CarryBodies"),TEXT("s47.caliche.RealCarSounds")})
	{
		if(IConsoleVariable* Switch=IConsoleManager::Get().FindConsoleVariable(Off)) Switch->Set(0);
	}
#endif
}

void FS47MidnightLink::TestTick(US47Main* M)
{
#if !UE_BUILD_SHIPPING
	static const bool Host=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairHost"));
	static const bool Guest=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairGuest"));
	static const bool PaperPair=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairPaper"));
	static const bool YardPair=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairYard"));
	static const bool FloorPair=YardPair || FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairFloor"));
	static const bool RescuePair=FloorPair && FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairRescue"));
	static const bool DisconnectRescue=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairRescueDisconnect"));
	static FString CrewHostCard; static TArray<uint8> SavedHostCard;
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
	// The host is already listening while the second editor loads its map and shaders.
	const double PhaseTimeout = Host && Phase == 3 ? 150. : 65.;
	if(Now-Started>240. || Now-LastProgress>PhaseTimeout) { End(false,M->CountyLink ? M->CountyLink->Desk->Status : TEXT("No desk")); return; }
	static FString TitleReceipt;
	if(Guest && Phase==90)
	{
		if(M->Midnight || M->Mode!=US47Main::EMode::Title || InterviewWordsOnScreen(TEXT("My birthday?"))!=0
			|| InterviewWordsOnScreen(TEXT("They sent me to"))!=0) { End(false,TEXT("Driver answer still visible on guest title")); return; }
		if(Now-LastProgress<1. || InterviewWordsOnScreen(TEXT("CALICHE NIGHT SHIFT"))<1) return;
		if (InterviewWordsOnScreen(TEXT("Bag every item")) || InterviewWordsOnScreen(TEXT("of 2 bagged")))
			{ End(false,TEXT("Checkout messages remained over the title screen")); return; }
		FString Folder;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder))
			FScreenshotRequest::RequestScreenshot(Folder/TEXT("interview-title-guest.png"),true,false);
		++Phase; Next=Now+.5; return;
	}
	if(Guest && Phase==91)
	{
		UE_LOG(LogTemp,Display,TEXT("S47 interview caption PASS: guest title clear after leaving floor"));
		End(true,TitleReceipt); return;
	}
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
			ResetLegacySwitchesForTest();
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
	if(YardPair && (Host ? Phase>=6 : Phase>=2))
	{
		const auto S=M->Midnight;
		if(Guest && Phase==2)
		{
			if(D.State==EDeskState::Idle) { L->ShowGuest(); Phase=1; Next=Now+1.; return; }
			if(!S47J::Str(D.View,TEXT("id")).IsEmpty() && Click(TEXT("Work the Caliche counter"))) ++Phase;
			return;
		}
		if(!S) { End(false,TEXT("Clerk left the yard shift")); return; }
		auto* W=M->Player.Get();
		const FVector2D Here(W->Pos.X,W->Pos.Z), HostSpot(7986.12,2081.12), GuestSpot(7986.83,2079.22);
		static int32 Wallet=0, Till=0;
		static FString Driver;
		Next=Now+.025;
		auto Walk=[&](const FVector2D& Goal) {
			static TArray<FVector2D> Path;
			static double NextTrace=0.;
			if (Now>=NextTrace)
			{
				UE_LOG(LogTemp,Display,TEXT("Caliche yard walk %s phase %d at %s, next %s, target %s"),Host?TEXT("host"):TEXT("guest"),Phase,*Here.ToString(),Path.IsEmpty()?TEXT("planning"):*Path[0].ToString(),*Goal.ToString());
				NextTrace=Now+3.;
			}
			const auto Stop=[&]{ W->TestMove.Reset(); };
			if(FVector2D::Distance(Here,Goal)<.045) { Stop(); return true; }
			if(Path.IsEmpty())
			{
				TArray<FS47Rect> Walls;
				for(const auto& R:M->Web->Colliders())
					if(R.bEnabled && R.MaxX>7970. && R.MinX<7995. && R.MaxZ>2060. && R.MinZ<2090.) Walls.Add(R);
				const TArray<FVector2D> Waypoints={{7979.75,2072.30},{7978.53,2072.0},{7977.96,2067.55},{7982.35,2067.20},
					{7984.8,2067.20},{7986.97,2067.45},{7986.97,2069.5},{7986.97,2075.0},{7986.97,2079.25}};
				// MOVE sends millimetres. A clerk flush with the counter still needs a first step.
				const double Footprint=W->Radius-.0005-UE_DOUBLE_SMALL_NUMBER;
				Path=FS47ThreatNavigation::FindPath(Here,Goal,Waypoints,Walls,Footprint,[&](const FVector2D& A,const FVector2D& B) {
					const int32 Steps=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(A,B)/.10));
					for(int32 I=0;I<=Steps;++I) { const auto At=FMath::Lerp(A,B,double(I)/Steps);
						if(!W->Walkable(At.X,At.Y) || (Guest && !FS47MidnightBackrooms::InWorkArea(At))) return false; }
					return true;
				});
				if(Path.IsEmpty()) { Stop(); return false; }
			}
			while(Path.Num()>1 && FVector2D::Distance(Here,Path[0])<.015) Path.RemoveAt(0,1,EAllowShrinking::No);
			const auto Step=Path[0]-Here;
			W->Yaw=FMath::Atan2(-Step.X,-Step.Y); W->Pitch=-.06; W->bTestRun=false;
			// Input is held between probe callbacks, often for several render frames.
			const double FrameTravel=FMath::Max(double(W->GetWorld()->GetDeltaSeconds()),.10)*W->Speed;
			W->TestMove=FVector2D(0.,-FMath::Clamp(Step.Size()/FrameTravel,.02,1.));
			return false;
		};
		auto Face=[&](const FVector& At) {
			const FVector D=S47Three::ToUE(At)-W->EyeUE();
			W->Yaw=FMath::Atan2(-D.X,-D.Y); W->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
			return D.GetSafeNormal().Dot(W->ForwardUE())>.997;
		};
		auto Act=[&](int32 Number,bool Use) {
			FVector Stand,Aim;
			if(!S->Station->YardMarkForTest(Number,Stand,Aim) || !Face(Aim) ||
				S->Prompt()!=FS47MidnightStation::YardActionName(Number) || !W->OnUse) return false;
			if(Use)
			{
				W->OnUse(TEXT("midnight:station"));
				Next=Now+S47Keys::UseDebounce()+.05;
			}
			return true;
		};
		auto Picture=[&](const TCHAR* File) {
			FString Folder;
			if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder))
			{ IFileManager::Get().MakeDirectory(*Folder,true); FScreenshotRequest::RequestScreenshot(Folder/File,true,false); }
			Next=Now+.50;
		};
		auto QuitToTitle=[&] {
			M->Flow->OpenPause();
			const auto Menu=M->Hud->ModalWidget();
			if(!Menu || Menu->GetTypeAsString()!=TEXT("SS47Pause")) return false;
			// From Resume, Up selects the last visible entry, Quit to title.
			for(const FKey& Key:{EKeys::Up,EKeys::Enter}) Menu->OnKeyDown(Menu->GetCachedGeometry(),FKeyEvent(Key,FModifierKeysState(),0,false,0,0));
			return M->Mode==US47Main::EMode::Title && !M->Midnight;
		};
		const auto View=S->Station->YardBinView();
		if(Host)
		{
			switch(Phase)
			{
			case 6:
				if(!D.Floor || L->Ticket().IsEmpty()) break;
				if(S->Night!=3 || S->Seed!=47 || !View.Present || View.Phase!=2) { End(false,TEXT("Missing third-shift yard occurrence")); return; }
				Wallet=S->Station->TokenBalance(); Till=S->NetTill(); Driver=S->Counter->CustomerName(); FirstId=L->Ticket();
				if(!FFileHelper::LoadFileToArray(SavedHostCard,*S->ProfileFile())) { End(false,TEXT("Missing home timecard")); return; }
				++Phase; break;
			case 7:
				if(D.FloorReplyNumber<1) break;
				if(View.Phase!=2 || View.Taken || S->Station->TokenBalance()!=Wallet || !D.FloorReply.StartsWith(TEXT("Out of reach")))
				{ End(false,TEXT("Guest opened the lid from the register")); return; }
				++Phase; break;
			case 8:
				if(Walk(HostSpot)) ++Phase;
				break;
			case 9:
			{
				FVector Stand,Aim; S->Station->YardMarkForTest(2,Stand,Aim);
				Face(Aim+FVector(.82,-.12,.15));
				if(View.Phase==3 && View.Figure && View.Lid>60.) ++Phase;
				break;
			}
			case 10:
				if(!View.Taken) break;
				if(S->Station->TokenBalance()!=Wallet+1 || S->NetTill()!=Till || L->Ticket()!=FirstId || S->Counter->CustomerName()!=Driver ||
					!S->Station->EventsReport().Contains(TEXT("Occupant answered"))) { End(false,TEXT("Host wallet, ticket or conversation disagreed with guest")); return; }
				Picture(TEXT("yard-bin-pair-host.png")); ++Phase; break;
			case 11:
				if(D.FloorReplyNumber<5) break;
				if(S->Station->TokenBalance()!=Wallet+1 || !D.FloorReply.StartsWith(TEXT("Out of reach")))
				{ End(false,TEXT("Two claims credited the same yard token")); return; }
				++Phase; break;
			case 12:
				if(D.State!=EDeskState::Listening) break;
				if(S->Station->PartnerVisibleForTest() || S->Station->TokenBalance()!=Wallet+1 || S->NetTill()!=Till ||
					!QuitToTitle() || !M->Flow->SelectMidnightFromTitleForTest()) { End(false,TEXT("Owner could not return through the ordinary title menu")); return; }
				{
					const auto Back=M->Midnight; TArray<uint8> Current;
					if(!Back || Back->Stage!=FS47MidnightShift::EStage::Timecard || Back->Night!=3 || Back->Station->TokenBalance()!=Wallet ||
						!FFileHelper::LoadFileToArray(Current,*Back->ProfileFile()) || Current!=SavedHostCard) { End(false,TEXT("Unsigned yard incident changed the host timecard")); return; }
				}
				End(true,TEXT("county yard: guest lifted lid, spoke and recovered one token; distant and repeated requests rejected, same ticket, unchanged till, host returned to timecard"));
				break;
			}
			return;
		}
		const FString ShiftKey=S47J::Str(D.View,TEXT("floorShift"));
		if(!S->IsCountyFloor() || S->bCanWrite || S->ProfileFile()!=GuestCardPath) { End(false,TEXT("Guest acquired writable host shift")); return; }
		if(ShiftKey.IsEmpty() || !View.Present) return;
		const int32 ReplyNo=S47J::Int(D.View,TEXT("replyNumber"));
		auto SendClaim=[&](int32 Action) {
			L->SendPose(); D.Queue(FString::Printf(TEXT("YARD\t%s\t%d"),*ShiftKey,Action));
		};
		const auto Packet=S47J::Obj(D.View,TEXT("yardBin"));
		switch(Phase)
		{
		case 3:
			if(View.Phase!=2) break;
			Wallet=S47J::Int(Packet,TEXT("wallet")); FirstId=S47J::Str(D.View,TEXT("id")); FirstSales=S47J::Int(D.View,TEXT("sales"));
			SendClaim(1); ++Phase; break;
		case 4:
			if(ReplyNo<1) break;
			if(View.Phase!=2 || View.Taken || !S47J::Str(D.View,TEXT("reply")).StartsWith(TEXT("Out of reach")))
			{ End(false,TEXT("Remote range rejection missing at register")); return; }
			if(FVector2D::Distance(HostSpot,{S47J::Num(D.View,TEXT("hx")),S47J::Num(D.View,TEXT("hz"))})<.12) ++Phase;
			break;
		case 5: if(Walk(GuestSpot)) ++Phase; break;
		case 6: if(Act(1,true)) ++Phase; break;
		case 7:
			if(View.Phase==3 && View.Figure && View.Lid>95. && Act(2,false))
			{ Picture(TEXT("yard-bin-pair-guest.png")); ++Phase; }
			break;
		case 8: if(Act(2,true)) ++Phase; break;
		case 9:
			if(ReplyNo>=3 && View.Answered && S47J::Str(D.View,TEXT("reply")).Contains(TEXT("day shift")) && Act(3,true)) ++Phase;
			break;
		case 10:
			if(!View.Taken || ReplyNo<4) break;
			if(S47J::Int(Packet,TEXT("wallet"))!=Wallet+1 || S47J::Int(D.View,TEXT("sales"))!=FirstSales || S47J::Str(D.View,TEXT("id"))!=FirstId)
			{ End(false,TEXT("Guest saw a different credit, till or ticket")); return; }
			SendClaim(3); ++Phase; break;
		case 11:
			if(ReplyNo<5) break;
			if(S47J::Int(Packet,TEXT("wallet"))!=Wallet+1 || !S47J::Str(D.View,TEXT("reply")).StartsWith(TEXT("Out of reach")))
			{ End(false,TEXT("Repeat pickup on the floor changed the balance")); return; }
			++Phase; Next=Now+1.25; break;
		case 12:
		{
			TArray<uint8> Current;
			if(!QuitToTitle() || D.Peer || !FFileHelper::LoadFileToArray(Current,*GuestCardPath) || Current!=SavedGuestCard)
			{ End(false,TEXT("Guest return to title changed their timecard")); return; }
			End(true,TEXT("county yard: walked outside, saw the lid and occupant, one host token, repeated claim rejected, returned to title with original guest card"));
			break;
		}
		}
		return;
	}
	if(RescuePair && Phase>=20)
	{
		static FString AgreedHuntId, ReconnectedSlip; static int32 ReconnectedSale=0;
		if(!Host && Phase>=30)
		{
			if(Phase==30)
			{
				if(!M->UI->Modal() && !M->Flow->SelectCountyDeskFromTitleForTest()) return;
				if(Click(TEXT("Call station"))) ++Phase;
			}
			else if(Phase==31 && D.State==EDeskState::Guest)
			{
				const auto Packet=ReadCrew(S47J::Obj(D.View,TEXT("hunt")));
				if(!Packet.Status.Closed) return;
				if(Packet.Status.SlipId!=AgreedHuntId || Packet.Status.Reports!=1 || !Packet.Status.Outcome.Contains(TEXT("no clerk standing")) || S47J::Int(D.View,TEXT("closed"))!=1)
				{ End(false,TEXT("Reconnected county desk lost or double-posted the incident slip")); return; }
				ReconnectedSlip=Packet.Status.Outcome; ReconnectedSale=S47J::Int(D.View,TEXT("sales"));
				if(Click(TEXT("Leave county desk"))) ++Phase;
			}
			else if(Phase==32 && !M->UI->Modal())
			{
				TArray<uint8> After;
				if(!FFileHelper::LoadFileToArray(After,*GuestCardPath) || After!=SavedGuestCard || D.Peer) { End(false,TEXT("Reopened guest profile changed")); return; }
				End(true,FString::Printf(TEXT("crew hunt guest: one retail receipt %d cents; one hunt slip after reconnect | %s"),ReconnectedSale,*ReconnectedSlip));
			}
			return;
		}
		auto S=M->Midnight;
		if(!S) { End(false,TEXT("Missing clerk in field")); return; }
		const auto View=S->Station->CrewView();
		const auto& Crew=View.Status;
		const auto& Lead=Crew.Clerk[0]; const auto& Relief=Crew.Clerk[1];
		static bool SawTracker=false, KeyDown=false; static double PausedAt=-1.;
		if(Crew.Active && AgreedHuntId.IsEmpty()) AgreedHuntId=Crew.SlipId;
		SawTracker|=S->Station->VisibleTrackerForCrewTest();
		auto Key=[&](bool Down)
		{
			if(KeyDown==Down) return;
			const auto Bindings=S47Keys::KeysOf(TEXT("use"));
			auto* PC=M->Player->GetWorld()->GetFirstPlayerController();
			if(PC && !Bindings.IsEmpty()) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(Bindings[0],Down ? IE_Pressed : IE_Released,Down?1.:0.)); KeyDown=Down; }
		};
		auto Help=[&]
		{
			S->Station->FacePartnerForCrewTest();
			if(S->Prompt().Contains(TEXT("help your colleague")) || S->Prompt().Contains(TEXT("Helping colleague"))) Key(true);
		};
		auto ExitGuest=[&](const FString& Message)
		{
			Key(false); M->Flow->ToTitle(); TArray<uint8> After;
			if(D.Peer || !FFileHelper::LoadFileToArray(After,*GuestCardPath) || After!=SavedGuestCard) { End(false,TEXT("Guest profile changed or socket survived leaving")); return; }
			End(true,Message);
		};
		if(Host)
		{
			if(Phase==20 && Crew.Active)
			{
				S->Station->PlaceTrackerForCrewTest(1); ++Phase;
			}
			else if(Phase==21 && Relief.Condition==ES47ClerkCondition::Down)
			{
				if(Relief.Hits!=4 || Lead.Hits!=0) { End(false,TEXT("Tracker failed to choose the visible relief clerk")); return; }
				S->Station->PlaceTrackerForCrewTest(INDEX_NONE); ++Phase;
			}
			else if(Phase==22)
			{
				Help();
				if(Crew.Helping==1 && PausedAt<0.) PausedAt=Relief.TimeLeft;
				if(Crew.Helping==1 && Crew.HelpTime>.45)
				{
					if(FMath::Abs(PausedAt-Relief.TimeLeft)>.05) { End(false,TEXT("Aid did not pause the rescue window")); return; }
					Key(false); ++Phase;
				}
			}
			else if(Phase==23 && Crew.Interrupted==1 && Crew.Helping==INDEX_NONE)
			{
				if(Relief.Health!=0 || Relief.Revivals!=0) { End(false,TEXT("Interrupted aid revived someone")); return; }
				++Phase;
			}
			else if(Phase==24)
			{
				if(Relief.Revivals==1)
				{
					Key(false);
					if(Relief.Health!=10) { End(false,TEXT("Wrong recovery health")); return; }
					S->Station->PlaceTrackerForCrewTest(0); ++Phase;
				}
				else Help();
			}
			else if(Phase==25 && Lead.Condition==ES47ClerkCondition::Down)
			{
				if(Lead.Hits<4) { End(false,TEXT("Station clerk fell without actual tracker strikes")); return; }
				S->Station->PlaceTrackerForCrewTest(INDEX_NONE); ++Phase;
			}
			else if(Phase==26 && Crew.Closed)
			{
				const bool Verdict=DisconnectRescue ? (S->bCaught && Relief.Condition==ES47ClerkCondition::Disconnected && Lead.Revivals==0 && Crew.Interrupted>=2)
					: (!S->bCaught && Lead.Revivals==1 && Relief.Revivals==1);
				if(!Verdict || !SawTracker || Crew.SlipId!=AgreedHuntId || Crew.Reports!=1 || S->Counter->Completed()!=1 || S->Counter->SalesCents()!=FirstSales)
				{ End(false,FString::Printf(TEXT("Unexpected hunt result: %s; caught %d; saved %d/%d; receipts %d; till %d, expected %d"), *Crew.Outcome, S->bCaught, Lead.Revivals, Relief.Revivals, S->Counter->Completed(), S->Counter->SalesCents(), FirstSales)); return; }
				if(!DisconnectRescue && D.State!=EDeskState::Listening) return;
				TArray<uint8> After;
				if(!FFileHelper::LoadFileToArray(After,*CrewHostCard) || After!=SavedHostCard) { End(false,TEXT("Host timecard changed during encounter")); return; }
				if(DisconnectRescue)
				{
					if(Click(TEXT("County incident desk"))) ++Phase;
					return;
				}
				End(true,FString::Printf(TEXT("crew hunt host: one retail receipt %d cents; one hunt slip | %s"),FirstSales,*Crew.Outcome));
			}
			else if(Phase==27 && D.State==EDeskState::Approval && Click(TEXT("Accept county clerk"))) ++Phase;
			else if(Phase==28 && D.State==EDeskState::Listening)
			{
				if(Crew.Reports!=1 || S->Counter->SalesCents()!=FirstSales) { End(false,TEXT("Reconnect posted a second slip or payment")); return; }
				End(true,FString::Printf(TEXT("crew hunt host: one retail receipt %d cents; one hunt slip | %s"),FirstSales,*Crew.Outcome));
			}
			return;
		}
		if(Phase==20 && Relief.Condition==ES47ClerkCondition::Down)
		{
			if(!SawTracker || !S->Station->GuestDown() || !S->Prompt().Contains(TEXT("Down"))) { End(false,TEXT("Guest never saw tracker and actual downed state")); return; }
			++Phase;
		}
		else if(Phase==21 && Relief.Revivals==1)
		{
			if(Crew.Interrupted!=1 || Relief.Health!=10) { End(false,TEXT("Guest recovered before interrupted aid was completed")); return; }
			++Phase;
		}
		else if(Phase==22 && Lead.Condition==ES47ClerkCondition::Down)
		{
			Help();
			if(DisconnectRescue && Crew.Helping==0 && Crew.HelpTime>.45)
			{
				Key(false); M->Flow->ToTitle(); Phase=30; Next=Now+1.5; return;
			}
		}
		if(Phase==22 && Lead.Revivals==1) { Key(false); ++Phase; }
		if(Phase==23 && Crew.Closed)
		{
			if(Crew.SlipId!=AgreedHuntId || Crew.Reports!=1 || S47J::Int(D.View,TEXT("closed"))!=1 || !Crew.Outcome.Contains(TEXT("shift survived"))) { End(false,TEXT("Guest hunt slip disagrees with host")); return; }
			ExitGuest(FString::Printf(TEXT("crew hunt guest: one retail receipt %d cents; one hunt slip | %s"),S47J::Int(D.View,TEXT("sales")),*Crew.Outcome));
		}
		return;
	}
	// Both copies enter through the real title/timecard admission. The guest then chooses
	// a read-only shop, scans the next item and signs the single host-owned payment.
	if(FloorPair && FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairRooms")) && (Host ? Phase>=6 : Phase>=2))
	{
		const auto S=M->Midnight;
		if(Host)
		{
			if(!S) { End(false,TEXT("Missing host station on county washroom trip")); return; }
			const int32 Bits=S->Station->WashroomDoors();
			const bool EastInside=D.GuestPos.X<7969.60 && D.GuestPos.X>7968.55 && FMath::Abs(D.GuestPos.Y-2072.00)<.55;
			const bool WestInside=D.GuestPos.X<7969.60 && D.GuestPos.X>7968.55 && FMath::Abs(D.GuestPos.Y-2069.65)<.55;
			if(Phase==6 && D.Floor && D.DoorSequence>=1)
			{
				if(Bits || FVector2D::Distance(D.GuestPos,FS47MidnightStation::GuestCounterSpot())>1.)
					{ End(false,TEXT("Out-of-reach request changed a physical door")); return; }
				FirstSales=S->Counter->SalesCents(); ++Phase;
			}
			else if(Phase==7 && Bits==9 && EastInside) ++Phase;
			else if(Phase==8 && Bits==8 && EastInside)
			{
				// Start the shared hunt after the guest has physically shut the door behind them.
				S->SetStage(FS47MidnightShift::EStage::Hunt,5*60+47);
				S->Station->StartHunt(1,1,0);
				if(!S->Station->TeamHunt()) { End(false,TEXT("Shared hunt did not start with the guest inside")); return; }
				++Phase;
			}
			else if(Phase==9 && Bits==11 && WestInside) ++Phase;
			else if(Phase==10 && Bits==9 && WestInside)
			{
				if(!S->Station->TeamHunt()) { End(false,TEXT("West door checked after shared hunt ended")); return; }
				++Phase;
			}
			else if(Phase==11 && Bits==11 && D.GuestPos.Y<2064.0 && FMath::Abs(D.GuestPos.X-7971.30)<.65) ++Phase;
			else if(Phase==12 && D.State==EDeskState::Listening)
			{
				if(S->Counter->SalesCents()!=FirstSales || S->Station->PartnerVisibleForTest())
					{ End(false,TEXT("Washroom trip mutated host till or left a phantom partner")); return; }
				End(true,TEXT("county washroom: rejected remote reach; observed clerk enter both rooms, close independent doors and cross the public ramp"));
			}
			return;
		}
		if(Phase==2)
		{
			if(D.State==EDeskState::Idle) { L->ShowGuest(); Phase=1; Next=Now+1.; return; }
			if(Click(TEXT("Work the Caliche counter"))) ++Phase;
			return;
		}
		if(!S || !S->IsCountyFloor() || S->bCanWrite) { End(false,TEXT("Guest lost floor or acquired a writable shift")); return; }
		auto* W=M->Player.Get();
		const FString ShiftKey=S47J::Str(D.View,TEXT("floorShift"));
		if(!W || ShiftKey.IsEmpty()) return;
		Next=Now+.025;
		const FVector2D Here(W->Pos.X,W->Pos.Z);
		static int32 Leg=0;
		static const FVector2D Inbound[]={{7980.65,2072.10},{7980.65,2076.73},{7978.53,2076.73},{7978.53,2072.0},
			{7977.96,2067.55},{7981.10,2067.20},{7982.35,2067.20},{7985.90,2067.20},
			{7985.90,2063.25},{7971.30,2063.25},{7971.30,2066.44},{7971.30,2068.36},{7971.36,2072.0},{7970.78,2072.0}};
		static const FVector2D Across[]={{7970.78,2072.0},{7971.36,2072.0},{7971.36,2069.65},{7970.78,2069.65}};
		static const FVector2D Outbound[]={{7970.78,2069.65},{7971.30,2069.65},{7971.30,2068.36},{7971.30,2063.25}};
		auto Walk=[&](FVector2D Target)
		{
			const FVector2D Delta=Target-Here;
			if(Delta.Size()<.075) { W->TestMove.Reset(); return true; }
			static FVector2D LastTarget, LastPosition;
			static double MovedAt=0.;
			if(Target!=LastTarget || FVector2D::Distance(Here,LastPosition)>.08)
			{
				LastTarget=Target; LastPosition=Here; MovedAt=Now; LastProgress=Now;
			}
			if(Now-MovedAt>7.)
			{
				const FS47Rect* Closest=nullptr;
				double Nearest=TNumericLimits<double>::Max();
				for(const auto& Box:M->Web->Colliders())
				{
					if(!Box.bEnabled || W->FloorY<Box.MinY || W->FloorY>Box.MaxY) continue;
					const FVector2D Edge(FMath::Clamp(Here.X,Box.MinX,Box.MaxX),FMath::Clamp(Here.Y,Box.MinZ,Box.MaxZ));
					const double Distance=FVector2D::Distance(Here,Edge);
					if(Distance<Nearest) { Nearest=Distance; Closest=&Box; }
				}
				W->TestMove.Reset();
				End(false,FString::Printf(TEXT("Washroom leg %d at %.2f/%.2f toward %.2f/%.2f; host saw %.2f/%.2f; corrections %d; closest %s at %.2f m"),
					Leg,Here.X,Here.Y,Target.X,Target.Y,S47J::Num(D.View,TEXT("gx")),S47J::Num(D.View,TEXT("gz")),D.Corrections,
					Closest ? *Closest->Id : TEXT("none"),Nearest));
				return false;
			}
			W->Yaw=FMath::Atan2(-Delta.X,-Delta.Y); W->Pitch=-.06;
			const double Dt=FMath::Max(double(W->GetWorld()->GetDeltaSeconds()),.012);
			W->bTestRun=false; W->TestMove=FVector2D(0.,-FMath::Clamp(Delta.Size()/(Dt*W->Speed),.10,1.));
			return false;
		};
		auto Touch=[&](const TCHAR* Expected,int32 Door=0)
		{
			FVector Stand,Aim;
			if(!FS47MidnightStation::Anchor(Door==0 ? TEXT("BackDoor1") : Door==1 ? TEXT("BackDoor2") : TEXT("BackCustomerEntry"),Stand,Aim)) return false;
			const FVector Toward=S47Three::ToUE(Aim)-W->EyeUE();
			W->Yaw=FMath::Atan2(-Toward.X,-Toward.Y); W->Pitch=FMath::Atan2(Toward.Z,FVector2D(Toward.X,Toward.Y).Size());
			if(Toward.GetSafeNormal().Dot(W->ForwardUE())<.995 || S->Prompt()!=Expected || !W->OnUse) return false;
			W->OnUse(TEXT("midnight:station")); return true;
		};
		const int32 Bits=S->Station->WashroomDoors();
		const int32 Ack=S47J::Int(D.View,TEXT("washroomAck"));
		if(Phase==3)
		{
			L->SendPose();
			D.Queue(FString::Printf(TEXT("WASHDOOR\t%s\t%d\t0\t1"),*ShiftKey,++D.DoorSequence)); ++Phase;
		}
		else if(Phase==4 && Ack==D.DoorSequence)
		{
			if(Bits) { End(false,TEXT("Door opened from guest register")); return; }
			++Phase;
		}
		else if(Phase==5 && Leg==11 && !(Bits & (1<<3)))
		{
			static double LastPublicUse=0.;
			if(Now-LastPublicUse>.5 && Touch(TEXT("Open customer entrance"),3)) LastPublicUse=Now;
		}
		else if(Phase==5 && Walk(Inbound[Leg]))
		{
			LastProgress=Now;
			if(++Leg==UE_ARRAY_COUNT(Inbound)) { Leg=0; ++Phase; }
		}
		else if(Phase==6 && Touch(TEXT("Open washroom door"))) ++Phase;
		else if(Phase==7 && Bits==9 && Walk({7969.13,2072.00})) ++Phase;
		else if(Phase==8 && Touch(TEXT("Close washroom door"))) ++Phase;
		else if(Phase==9 && Bits==8)
		{
			// Move against the shut leaf with ordinary walker axes. Both peers must keep the clerk inside.
			W->Yaw=-UE_HALF_PI; W->Pitch=0.; W->TestMove=FVector2D(0.,-1.);
			if(Here.X>7969.72) { End(false,TEXT("Closed county washroom allowed passage")); return; }
			if(Now-LastProgress>.85) { W->TestMove.Reset(); ++Phase; }
		}
		else if(Phase==10 && Walk({7969.13,2072.00})) ++Phase;
		else if(Phase==11 && S->Station->TeamHunt() && Touch(TEXT("Open washroom door"))) ++Phase;
		else if(Phase==12 && Bits==9 && Walk(Across[Leg]))
		{
			LastProgress=Now;
			if(++Leg==UE_ARRAY_COUNT(Across)) { Leg=0; ++Phase; }
		}
		else if(Phase==13 && Touch(TEXT("Open washroom door"),1)) ++Phase;
		else if(Phase==14 && Bits==11 && Walk({7969.13,2069.65})) ++Phase;
		else if(Phase==15 && Touch(TEXT("Close washroom door"),1)) ++Phase;
		else if(Phase==16 && Bits==9 && Now-LastProgress>.4 && S->Station->TeamHunt() && Touch(TEXT("Open washroom door"),1)) ++Phase;
		else if(Phase==17 && Bits==11 && Walk(Outbound[Leg]))
		{
			LastProgress=Now;
			if(++Leg==UE_ARRAY_COUNT(Outbound)) ++Phase;
		}
		else if(Phase==18 && S47J::Num(D.View,TEXT("gz"))<2064.0 && Now-LastProgress>.5)
		{
			const FString Card=GuestCardPath; M->Flow->ToTitle();
			TArray<uint8> After;
			if(!FFileHelper::LoadFileToArray(After,*Card) || After!=SavedGuestCard || M->Mode!=US47Main::EMode::Title)
				{ End(false,TEXT("Washroom return changed the guest timecard")); return; }
			End(true,TEXT("county washroom: guest crossed forecourt and public ramp, operated both WC doors independently, met shut door and returned outside"));
		}
		return;
	}

	if(FloorPair && (Host ? Phase>=6 : Phase>=2))
	{
		auto S=M->Midnight;
		const FString Id=Host ? L->Ticket() : S47J::Str(D.View,TEXT("id"));
		static bool GotFloorPhoto=false;
		static int32 PaperStep=0, InterviewStep=0;
		auto CaptureReply=[&](const TCHAR* Name) {
			FString Folder;
			if (FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder))
				FScreenshotRequest::RequestScreenshot(Folder/Name,true,false);
		};
		auto SpeakingCaption=[&](int32 Number) {
			const FString Line=Host ? D.Answer : S47J::Str(D.View,TEXT("answer"));
			FString Speaker,Words;
			if(!Line.Split(TEXT("   "),&Speaker,&Words) || Speaker!=TEXT("Leon Perea") || !L->IsCurrentAnswer(Id,Number)) return false;
			const bool OnScreen=InterviewWordsOnScreen(Words)==1 && InterviewWordsOnScreen(Number==1 ? TEXT("They sent me to") : TEXT("My birthday?"))==0;
			if(OnScreen && S->Station->DriverMouthForTest()>.35f)
			{
				UE_LOG(LogTemp,Display,TEXT("S47 interview live caption: %s reply %d / %s / %s"),Host ? TEXT("host") : TEXT("guest"),Number,*Id,*Words);
				return true;
			}
			if(S->Station->DriverReplyLeft()<=0.) End(false,TEXT("Answer ended before matching words and moving mouth were visible together"));
			return false;
		};
		static const bool Interview=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairInterview"));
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
						case 11:
							if (Interview && InterviewStep<5)
							{
								switch (InterviewStep)
								{
									case 0:
										if (UseAt(TEXT("Terminal"),TEXT("terminal"))) ++InterviewStep;
										break;
									case 1:
										if (D.AnswerNumber==0 || !SpeakingCaption(1)) break;
										CaptureReply(TEXT("interview-birthday-host.png"));
										{
											const bool Busy = L->InterviewBusy();
											const int32 ReplyBefore = D.AnswerNumber;
											Click(TEXT("Ask about dispatch"));
											if (!Busy || D.AnswerNumber != ReplyBefore || !D.CountyAsked ||
												!D.Answer.Contains(TEXT("Leon Perea   My birthday?")) || S->Counter->DistinctDriverChecks() != 1)
											{
												End(false, FString::Printf(TEXT("County interview conflict: reply %d -> %d, busy %d, county %d, checks %d, line '%s'"),
													ReplyBefore, D.AnswerNumber, Busy, D.CountyAsked, S->Counter->DistinctDriverChecks(), *D.Answer));
												return;
											}
										}
										++InterviewStep; break;
									case 2:
										if (L->InterviewBusy()) break;
										if (!Click(TEXT("Ask about dispatch")) || D.AnswerNumber!=2 || D.CountyAsked ||
											!D.Answer.Contains(TEXT("They sent me to")) || S->Counter->DistinctDriverChecks()!=2)
										{ End(false,TEXT("Next file question did not open as the first reply finished")); return; }
										++InterviewStep; break;
									case 3:
										if (SpeakingCaption(2))
										{
											CaptureReply(TEXT("interview-dispatch-host.png"));
											++InterviewStep;
										}
										break;
									case 4:
										if (M->UI->Modal()) { Click(TEXT("Step away")); break; }
										if (L->HostNote().Contains(TEXT("confirm the route")))
										{
											UE_LOG(LogTemp,Display,TEXT("S47 shared interview PASS: host reserved one birthday, asked dispatch after reply, stepped away"));
											++InterviewStep;
										}
										break;
								}
							}
							else if(L->HostNote().Contains(TEXT("confirm the route"))) ++PaperStep;
							break;
					}
					return;
				}
				if(S->Counter->Completed()==1) { ++Phase; return; }
				if(S->Counter->BaggedCount()<2) return;
				for(int32 Slot=2;Slot<S->Counter->BasketSize();++Slot)
					if(S->Counter->ProductAtSlot(Slot)!=ES47Product::None) { Use(Slot); return; }
				if(S->Counter->BaggedCount()==S->Counter->BasketSize()) ++Phase;
			}
			else if(RescuePair && Phase==8 && S->Counter->Completed()==1 && D.Floor)
			{
				FS47MidnightCrew Window; Window.Begin(100); Window.Hit(1,100); Window.Step(4.,false);
				const double Left=Window.Clerk[1].TimeLeft;
				Window.Step(1.,true);
				if(Left!=26. || Window.Clerk[1].TimeLeft!=Left) { End(false,TEXT("Down timer did not pause for aid")); return; }
				Window.Step(25.9,false); Window.Step(.11,false); Window.Hit(0,100);
				if(Window.Clerk[1].Condition!=ES47ClerkCondition::Lost || !Window.BothUnable()) { End(false,TEXT("Expired rescue window did not remove a helper")); return; }
				Window.Close(TEXT("both unable")); Window.Close(TEXT("duplicate"));
				if(Window.Reports!=1) { End(false,TEXT("A closed encounter posted twice")); return; }
				FirstSales=S->Counter->SalesCents(); CrewHostCard=S->ProfileFile();
				if(!FFileHelper::LoadFileToArray(SavedHostCard,*CrewHostCard)) { End(false,TEXT("Missing host timecard")); return; }
				S->SetStage(FS47MidnightShift::EStage::Hunt,5*60+47);
				S->Station->StartHunt(1,1,0);
				if(!S->Station->TeamHunt()) { End(false,TEXT("Shared single-tracker hunt did not start")); return; }
				Phase=20;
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
				case 3:
					if (Interview && InterviewStep<5)
					{
						switch (InterviewStep)
						{
							case 0:
								if (S47J::Str(D.View,TEXT("file")).Contains(TEXT("County file: Leon Perea")) && Click(TEXT("Ask driver about birth date")))
								{
									// A repeated gesture before acknowledgement can deliver the same request twice.
									Click(TEXT("Ask driver about birth date"));
									++InterviewStep;
								}
								break;
							case 1:
								if (D.HeardAnswer==0) break;
								if (M->UI->Modal() || !S47J::Str(D.View,TEXT("answer")).Contains(TEXT("Leon Perea   My birthday?")))
								{ End(false,TEXT("Guest stayed at the screen or saw the wrong customer")); return; }
								if (SpeakingCaption(1))
								{
									CaptureReply(TEXT("interview-birthday-guest.png")); ++InterviewStep;
								}
								break;
							case 2:
								if (!S47J::Str(D.View,TEXT("answer")).Contains(TEXT("They sent me to"))) break;
								if (D.HeardAnswer!=2 || M->UI->Modal())
								{ End(false,TEXT("Host's follow-up did not reach the guest on the floor exactly once")); return; }
								if (SpeakingCaption(2))
								{
									CaptureReply(TEXT("interview-dispatch-guest.png")); ++InterviewStep;
								}
								break;
							case 3: if (UseAt(TEXT("Terminal"),TEXT("county clerk terminal"))) ++InterviewStep; break;
							case 4:
								if (Click(TEXT("Ask the driver to confirm the route.")))
								{
									UE_LOG(LogTemp,Display,TEXT("S47 shared interview PASS: guest asked from matched file and saw two distinct answers on physical driver"));
									++InterviewStep; ++PaperStep;
								}
								break;
						}
					}
					else if(S47J::Str(D.View,TEXT("file")).Contains(TEXT("County file: Leon Perea")) && Click(TEXT("Ask the driver to confirm the route."))) ++PaperStep;
					break;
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
			if(RescuePair) { Phase=20; return; }
			const int32 Paid=S47J::Int(D.View,TEXT("sales"));
			const FString Receipt=S47J::Str(D.View,TEXT("receipt"));
			if(Paid<=0 || !S47J::Str(D.View,TEXT("receipt")).Contains(FirstId)) { End(false,TEXT("Incorrect shared sale receipt")); return; }
			M->Flow->ToTitle();
			TArray<uint8> CardAfter;
			if(!FFileHelper::LoadFileToArray(CardAfter,*GuestCardPath) || CardAfter!=SavedGuestCard) { End(false,TEXT("Guest timecard changed during co-op")); return; }
			if(M->Midnight || D.Peer || M->Mode!=US47Main::EMode::Title) { End(false,TEXT("Guest failed to leave shop")); return; }
			const FString Detail=FString::Printf(TEXT("shared floor guest: 1 closed, %d cents | %s"),Paid,*Receipt);
			if(Interview) { TitleReceipt=Detail; Phase=90; return; }
			End(true,Detail);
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
