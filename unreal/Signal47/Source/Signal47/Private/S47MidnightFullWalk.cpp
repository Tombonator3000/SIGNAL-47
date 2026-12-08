#include "S47MidnightShift.h"

#if !UE_BUILD_SHIPPING
#include "S47CaseFieldTest.h"
#include "S47Flow.h"
#include "S47HUD.h"
#include "S47Json.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47MidnightStation.h"
#include "S47MidnightPackaging.h"
#include "HAL/IConsoleManager.h"
#include "Components/StaticMeshComponent.h"
#include "S47ThreatNavigation.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "SS47ScreenView.h"
#include "UnrealClient.h"
#include "Camera/CameraComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	void AddShownText(const TSharedRef<SWidget>& Widget, TArray<FString>& Lines)
	{
		if (!Widget->GetVisibility().IsVisible()) return;
		if (Widget->GetTypeAsString()==TEXT("STextBlock"))
			Lines.Add(StaticCastSharedRef<STextBlock>(Widget)->GetText().ToString());
		else if (auto* Children = Widget->GetChildren())
			for (int32 I=0; I<Children->Num(); ++I) AddShownText(Children->GetChildAt(I), Lines);
	}

	// Parse only words the physical card, county screen and customer actually showed to the clerk.
	FString Field(const FString& Visible, const TCHAR* Label, const TCHAR* End=TEXT("\n"))
	{
		const int32 At = Visible.Find(Label);
		if (At==INDEX_NONE) return {};
		const FString Following = Visible.Mid(At+FCString::Strlen(Label));
		const int32 Until = Following.Find(End);
		return (Until==INDEX_NONE ? Following : Following.Left(Until)).TrimStartAndEnd();
	}

	struct FVisitNotes
	{
		FString Birth, Account, ExpectedBirth, Tag, Route, Order;
		TArray<FString> Differences;

		void Compare(const TCHAR* Label, const FString& Expected, const FString& Observed)
		{
			if (Expected!=Observed)
				Differences.Add(FString::Printf(TEXT("%s: file '%s', observed '%s'"), Label, *Expected, *Observed));
		}
	};

	struct FFootRoute
	{
		FName Mark;
		TArray<FVector2D> Nodes;
		FVector2D Progress;
		double LastMotion=0., NextPlan=0.;
		bool bAimed=false;

		bool Face(US47Main* M, FName NextMark, double Now, double Dt, FString& Detail)
		{
			auto* Walker=M->Player.Get();
			const FVector2D Here(Walker->Pos.X, Walker->Pos.Z);
			FVector Stand, Aim;
			if(!FS47MidnightStation::Anchor(NextMark,Stand,Aim)) return false;
			if(Mark!=NextMark)
			{
				Mark=NextMark; Nodes.Reset(); Progress=Here; LastMotion=Now; NextPlan=0.; bAimed=false;
			}
			const FVector2D Goal(Stand.X,Stand.Z);
			Detail=FString::Printf(TEXT("%s at (%.2f,%.2f), remaining %.2f m"),*Mark.ToString(), Here.X, Here.Y, FVector2D::Distance(Here,Goal));
			if(FVector2D::Distance(Here,Goal)>.055)
			{
				bAimed=false;
				if(FVector2D::Distance(Here,Progress)>.09) { Progress=Here; LastMotion=Now; }
				if(Now-LastMotion>1.3) { Nodes.Reset(); LastMotion=Now; }
				if(Nodes.IsEmpty() && Now>=NextPlan)
				{
					TArray<FS47Rect> Blocks;
					for(const auto& R:M->Web->Colliders())
						if(R.bEnabled && R.MaxX>7968 && R.MinX<8002 && R.MaxZ>2044 && R.MinZ<2091) Blocks.Add(R);
					const TArray<FVector2D> Aisles={{7984.8,2067.20},{7982.35,2067.20},{7977.96,2067.55},
						{7978.53,2072.},{7975.45,2077.4},{7980.,2076.95},{7981.15,2071.55},
						{7987.4,2063.65},{7986.75,2057.25},{7990.0,2052.8},{7989.7,2048.4}};
					Nodes=FS47ThreatNavigation::FindPath(Here,Goal,Aisles,Blocks,Walker->Radius+.002,
						[Walker](const FVector2D& A,const FVector2D& B)
						{
							const int32 Steps=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(A,B)/.18));
							for(int32 I=0; I<=Steps; ++I)
							{
								const FVector2D Point=FMath::Lerp(A,B,double(I)/Steps);
								if(!Walker->Walkable(Point.X,Point.Y)) return false;
							}
							return true;
						});
					NextPlan=Now+.65;
				}
				while(Nodes.Num()>1 && FVector2D::Distance(Here,Nodes[0])<.026) Nodes.RemoveAt(0,1,EAllowShrinking::No);
				if(Nodes.IsEmpty()) { Walker->TestMove.Reset(); Detail+=TEXT(", no traversable path"); return false; }
				const FVector2D D=Nodes[0]-Here;
				Walker->Yaw=FMath::Atan2(-D.X,-D.Y); Walker->Pitch=-.08;
				Walker->TestMove=FVector2D(0,-FMath::Clamp(D.Size()/(FMath::Max(Dt,.012)*Walker->Speed),.12,1.));
				return false;
			}
			Nodes.Reset();
			Walker->TestMove.Reset();
			if(Mark==FName(TEXT("Spill"))) Aim.Y=Walker->GroundAt(Aim.X,Aim.Z,Stand.Y)+.04;
			if(Mark==FName(TEXT("MorningRide"))) Aim.Y=Walker->GroundAt(Aim.X,Aim.Z,4.5)+1.35;
			if(Mark==FName(TEXT("PumpService")) || Mark==FName(TEXT("PumpService2"))) Aim.Y=Walker->GroundAt(Aim.X,Aim.Z,4.7)+.99;
			const FVector D=Aim-FVector(Here.X,Walker->FloorY+Walker->Eye,Here.Y);
			Walker->Yaw=FMath::Atan2(-D.X,-D.Z); Walker->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
			const bool AlreadyAimed=bAimed; bAimed=true; return AlreadyAimed;
		}
	};

	enum class ETask
	{
		Title, Timecard, ObserveShelf, ObserveCarry, NextCustomer, Reader, Printed, Terminal, CountyFile, Driver, RunSheet, InspectTag,
		CheckTag, CheckRoute, CheckOrder, Decision, Till, Scan, Receipt, Pump, Nozzle, LeftPump,
		Phone, Dispatch, Carton, OpenCarton, Stock, Cups, Bin, Spill, DryFloor, Ride, Report, BackAtTitle
	};
}

void S47MidnightTest::FullWalk(US47Main* M,double Dt)
{
	using E=ETask;
	using Stage=FS47MidnightShift::EStage;
	static E Task=E::Title;
	static bool Finished=false, HavePosition=false, FuelPrinted=false, CalledDispatch=false;
	static int32 Visits=0, Refused=0, Sales=0, Items=0, Pump=0, Bagged=0, Total=0, Placed=0;
	static int32 LastScanned=-1, Gallons=0, CounterCents=0; static bool bRefusing=false;
	static double Start=FPlatformTime::Seconds(), Since=Start, GameSeconds=0., Metres=0., NextUse=0.;
	static FVector2D Previous;
	static FKey Down;
	static FString LastInput, Where, Profile, LastFuel, Closing, LastShelf, NextFacing;
	static FFootRoute Feet;
	static FVisitNotes Notes;
	static const bool WatchPackage=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPackageTest"));
	static bool ShelfSeen=false, PackSeen=false, CarrySeen=false, HandoverSeen=false;
	static TWeakObjectPtr<UStaticMeshComponent> BoughtPack;
	static FVector OldBag, OldCustomer;
	static FString PackageFolder;
	static const bool CheckPixels=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCardPixelTest"));
	static int32 CapturedVisit=INDEX_NONE;
	if(Finished) return;
	const double Now=FPlatformTime::Seconds();
	auto* Walker=M->Player.Get();
	auto* PC=Walker ? Cast<APlayerController>(Walker->GetController()) : nullptr;
	auto S=M->Midnight;
	auto Fail=[&](const FString& Why)
	{
		Finished=true; if(Walker) Walker->TestMove.Reset();
		UE_LOG(LogTemp,Error,TEXT("S47 Midnight full walk FAIL: task %d, visit %d, %s. Last input '%s'; target %s; prompt '%s'; %.2f metres, %.2f gameplay seconds / %.2f real seconds"),
			int32(Task),Visits+1,*Why,*LastInput,*Where,S ? *S->Prompt() : TEXT("no shift"),Metres,GameSeconds,Now-Start);
		FPlatformMisc::RequestExitWithStatus(false,1);
	};
	auto Move=[&](E Next) { Task=Next; Since=Now; };
	if(PC && Down.IsValid()) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(Down,IE_Released,0.)); Down=FKey(); }
	if(Now-Since>100. || Now-Start>1500.) { Fail(TEXT("timed out waiting for ordinary game progression")); return; }
	if(Task==E::Title)
	{
		if(!M->Flow || M->Mode!=US47Main::EMode::Title) return;
		Profile=FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir);
		if(!Profile.StartsWith(TEXT("/tmp/"))) { Fail(TEXT("isolated /tmp game profile required")); return; }
		if (WatchPackage && (!FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),PackageFolder) || !PackageFolder.StartsWith(TEXT("/tmp/"))))
		{ Fail(TEXT("isolated package screenshot directory required")); return; }
		LastInput=TEXT("CALICHE NIGHT SHIFT");
		// s47.caliche.WholeShop: the full walk was written for the d312 shop of three grocery rows; set before the shift is built.
		if(IConsoleVariable* Whole=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.caliche.WholeShop"))) Whole->Set(0);
		// S1 TrueForm, S2 GORE, S4 TRAFFIC, S5 Restless, S6 Glimpses and S3 Odd: written before them; all held at 0 (the walk-out, the pavement
		// hunter, no blood or charge, customers on foot who wait, no figures and the hunt's own start; LOCALS40: D319's eight locals).
		// D320: DEATHANIM (a shot figure vanishes as in D319) and PLAY-1208's eight (doors, prompts, island, mop, eyes, cars, bodies) too.
		for(const TCHAR* Off:{TEXT("s47.caliche.TrueForm"),TEXT("s47.caliche.Gore"),TEXT("s47.caliche.Traffic"),TEXT("s47.caliche.Restless"),TEXT("s47.caliche.Glimpses"),TEXT("s47.caliche.OddVisitors"),TEXT("s47.caliche.Locals40"),
			TEXT("s47.caliche.DeathAnims"),TEXT("s47.caliche.EasyUse"),TEXT("s47.caliche.IslandWalk"),TEXT("s47.caliche.MopWater"),TEXT("s47.caliche.EyesOnHead"),TEXT("s47.caliche.CleanFirstNight"),
			TEXT("s47.caliche.TowFee"),TEXT("s47.caliche.CarryBodies"),TEXT("s47.caliche.RealCarSounds")}) if(IConsoleVariable* Switch=IConsoleManager::Get().FindConsoleVariable(Off)) Switch->Set(0);
		if(M->Flow->SelectMidnightFromTitleForTest()) Move(E::Timecard);
		return;
	}
	if(Task==E::BackAtTitle)
	{
		if(M->Mode!=US47Main::EMode::Title || S) return;
		FString Card;
		if(!FFileHelper::LoadFileToString(Card,*(Profile/TEXT("caliche-night-shift.json"))) || S47J::Int(S47J::Read(Card),TEXT("night"))!=2)
		{ Fail(TEXT("signed shift 2 timecard missing on return to title")); return; }
		Finished=true;
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight full walk PASS: title to signed shift 2 and back; %d visits, %d evidence-based refusals, %d sales, %d items bagged, %d units shelved, three shop jobs, printed and reconciled pump ticket; %.2f metres, %.2f gameplay seconds / %.2f real seconds. %s"),
			Visits,Refused,Sales,Items,Placed,Metres,GameSeconds,Now-Start,*Closing);
		FPlatformMisc::RequestExitWithStatus(false,0); return;
	}
	if(!S || !PC) return;
	const FVector2D Here(Walker->Pos.X, Walker->Pos.Z);
	if(HavePosition)
	{
		const double Dist=FVector2D::Distance(Here,Previous);
		if(Dist>FMath::Max(1.,Dt*Walker->Speed*1.6+.20)) { Fail(TEXT("discontinuous player movement")); return; }
		Metres+=Dist;
	}
	Previous=Here; HavePosition=true;
	GameSeconds+=Dt;
	auto Click=[&](const TCHAR* Label)
	{
		LastInput=FString(TEXT("button: "))+Label;
		return M->UI->Modal() && FS47CaseFieldTest::ClickVisibleButton(M,Label);
	};
	auto Look=[&](const TCHAR* Mark)
	{
		if(M->UI->Modal() || !Feet.Face(M,FName(Mark),Now,Dt,Where)) return FString();
		return S->Prompt();
	};
	auto Press=[&](const FString& Prompt)
	{
		if(Prompt.IsEmpty() || Now<NextUse) return false;
		for(const auto& Key:S47Keys::KeysOf(TEXT("use"))) if(!Key.IsGamepadKey())
		{
			LastInput=FString(TEXT("use: "))+Prompt;
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1.)); Down=Key;
			NextUse=Now+FMath::Max(.45,S47Keys::UseDebounce()+.04); return true;
		}
		return false;
	};
	auto Use=[&](const TCHAR* Mark,const TCHAR* Label)
	{
		const FString Prompt=Look(Mark);
		return Prompt.StartsWith(Label) && Press(Prompt);
	};
	auto Visible=[&]()
	{
		TArray<FString> Lines;
		if(M->Hud)
		{
			const auto Modal=M->Hud->ModalWidget();
			if(Modal.IsValid() && Modal->GetTypeAsString()==TEXT("SS47ScreenView"))
			{
				const auto Page=StaticCastSharedPtr<SS47ScreenView>(Modal)->KeyTarget();
				if(Page.IsValid()) AddShownText(Page.ToSharedRef(),Lines);
			}
			else if(Modal.IsValid()) AddShownText(Modal.ToSharedRef(),Lines);
		}
		return FString::Join(Lines,TEXT("\n"));
	};
	auto NewVisit=[&]()
	{
		Notes={}; bRefusing=false; LastScanned=-1; Bagged=Total=0; Move(E::Reader);
	};
	if(S->Stage==Stage::Hunt || S->Stage==Stage::Prepare) { Fail(TEXT("a clerk decision admitted an impostor")); return; }
	switch(Task)
	{
		case E::Timecard:
			if(M->UI->Modal() && !Visible().Contains(TEXT("Shift 1   /   Till target"))) { Fail(TEXT("requires first shift")); return; }
			if(Click(TEXT("Clock in"))) Move(WatchPackage?E::ObserveShelf:E::NextCustomer);
			break;
		case E::ObserveShelf:
			if (!Feet.Face(M,TEXT("ShelfCrackers"),Now,Dt,Where)) break;
			if (!S->Station->StockPrintsForTest()) { Fail(TEXT("Actual shelf and reserve lack matching print")); return; }
			if (!ShelfSeen)
			{
				ShelfSeen=true;
				FScreenshotRequest::RequestScreenshot(PackageFolder/TEXT("walk-printed-shelf.png"),true,false);
				UE_LOG(LogTemp,Display,TEXT("S47 package observation: stocked shelf on foot, %.2f metres travelled"),Metres);
				break;
			}
			if (!FScreenshotRequest::IsScreenshotRequested()) Move(E::NextCustomer);
			break;
		case E::ObserveCarry:
		{
			FVector Bag, Customer; bool ClearView=false;
			if (!HandoverSeen && S->Stage==Stage::Serving && Now-Since<1.) break;
			if (!S->Station->CarriedPrintForTest(BoughtPack.Get(),Bag,Customer,ClearView)
				|| !S47MidnightPackaging::HasPrint(BoughtPack.Get(),ES47Product::Batteries))
			{ Fail(TEXT("The AA package did not stay attached to the leaving customer's bag")); return; }
			if (!HandoverSeen) { OldBag=Bag; OldCustomer=Customer; HandoverSeen=true; }
			const FVector Target=(Customer+Bag)*.5-Walker->EyeUE();
			const float Yaw=FMath::Atan2(-Target.X,-Target.Y);
			const float Pitch=FMath::Atan2(Target.Z,FVector2D(Target.X,Target.Y).Size());
			// Turn the walking camera towards hand and torso. The player stays on the floor behind the register.
			Walker->Yaw+=FMath::Clamp(FMath::FindDeltaAngleRadians(float(Walker->Yaw),Yaw),float(-2.8*Dt),float(2.8*Dt));
			Walker->Pitch+=FMath::Clamp(Pitch-float(Walker->Pitch),float(-2.3*Dt),float(2.3*Dt));
			if (CarrySeen) { if (!FScreenshotRequest::IsScreenshotRequested()) Move(E::Receipt); break; }
			FVector2D BagPx, PersonPx;
			int32 Width=0,Height=0; PC->GetViewportSize(Width,Height);
			auto Framed=[&](FVector2D Pos) { return Pos.X>Width*.12 && Pos.X<Width*.88 && Pos.Y>Height*.14 && Pos.Y<Height*.77; };
			if (!ClearView || FVector::Dist2D(Customer,OldCustomer)<45. || FVector::Dist(Bag,OldBag)<30. ||
				!PC->ProjectWorldLocationToScreen(Bag,BagPx) || !PC->ProjectWorldLocationToScreen(Customer,PersonPx) ||
				!Framed(BagPx) || !Framed(PersonPx)) break;
			FScreenshotRequest::RequestScreenshot(PackageFolder/TEXT("walk-customer-carrying-pack.png"),true,false);
			UE_LOG(LogTemp,Display,TEXT("S47 package observation: same AA pack in moving customer's bag, body %.0f,%.0f bag %.0f,%.0f, walked %.0f cm after payment"),
				PersonPx.X,PersonPx.Y,BagPx.X,BagPx.Y,FVector::Dist2D(Customer,OldCustomer));
			CarrySeen=true; break;
		}
		case E::NextCustomer:
			if(S->Stage==Stage::Pump) Move(E::Pump);
			else if(S->Stage==Stage::Dispatch) Move(E::Phone);
			else if(S->Stage==Stage::Close) Move(E::Carton);
			else if(S->Stage==Stage::Serving && S->Station->AtCounter()) NewVisit();
			break;
		case E::Reader: if(Use(TEXT("CardReader"),TEXT("Inspect driver's fuel card"))) Move(E::Printed); break;
		case E::Printed:
		{
			if(!M->UI->Modal()) break;
			FString Text=Visible();
			bool bInHand=false;
			// The physical version prints the fields on the card held in the clerk's hand.
			// Older cabinets display those same fields in the reader panel.
			if(const auto* Camera=Walker->FindComponentByClass<UCameraComponent>())
			{
				for(const auto& Child:Camera->GetAttachChildren())
				{
					auto* Card=Cast<UWidgetComponent>(Child.Get());
					if(!Card || !Card->IsVisible() || !Card->GetSlateWidget().IsValid()) continue;
					TArray<FString> Printed; AddShownText(Card->GetSlateWidget().ToSharedRef(),Printed);
					const FString Face=FString::Join(Printed,TEXT("\n"));
					if(Face.Contains(TEXT("NEW MEXICO   /   MOTOR POOL"))) { Text=Face; bInHand=true; break; }
				}
			}
			Notes.Birth=Field(Text,TEXT("BORN ")); Notes.Account=Field(Text,TEXT("ACCOUNT "));
			if(Notes.Birth.IsEmpty() || Notes.Account.IsEmpty()) { Fail(TEXT("physical fuel card missing date or account")); return; }
			if (CheckPixels && Visits<2)
			{
				if (!bInHand) { Fail(TEXT("No printed fuel card on camera")); return; }
				const FString Expires=Field(Text,TEXT("EXPIRES "));
				if (Expires.IsEmpty()) { Fail(TEXT("No expiry on held laminate")); return; }
				if (CapturedVisit!=Visits)
				{
					if (Now-Since<.55) break;
					FString Folder;
					if (!FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) || !Folder.StartsWith(TEXT("/tmp/")))
					{ Fail(TEXT("isolated screenshot folder required")); return; }
					const FString Shot=FString::Printf(TEXT("held-id-%d.png"),Visits+1);
					UE_LOG(LogTemp,Display,TEXT("S47 held ID pixels|%s|%s|%s|%s"),*Shot,*Notes.Account,*Notes.Birth,*Expires);
					FScreenshotRequest::RequestScreenshot(Folder/Shot,true,false);
					CapturedVisit=Visits;
					break;
				}
				if (FScreenshotRequest::IsScreenshotRequested()) break;
			}
			if(Click(TEXT("Slide card through reader"))) Move(E::Terminal);
			break;
		}
		case E::Terminal: if(Use(TEXT("Terminal"),TEXT("Use county records terminal"))) Move(E::CountyFile); break;
		case E::CountyFile:
		{
			if(!M->UI->Modal()) break;
			const FString File=Visible(), Identity=Field(File,TEXT("County file: "));
			Notes.ExpectedBirth=Field(Identity,TEXT(" DOB "),TEXT("   key tag"));
			Notes.Tag=Field(Identity,TEXT("key tag "));
			Notes.Route=Field(File,TEXT("Tonight: "),TEXT("   /   collection:"));
			Notes.Order=Field(File,TEXT("collection: "));
			if(!Identity.Contains(Notes.Account) || Notes.ExpectedBirth.IsEmpty() || Notes.Tag.IsEmpty() || Notes.Route.IsEmpty() || Notes.Order.IsEmpty())
			{ Fail(TEXT("scanned account did not open its readable county file")); return; }
			Notes.Compare(TEXT("birth date"),Notes.ExpectedBirth,Notes.Birth);
			if(Click(TEXT("Close"))) Move(E::Driver);
			break;
		}
		case E::Driver: if(Use(TEXT("CustomerTarget"),TEXT("Talk to driver"))) Move(E::RunSheet); break;
		case E::RunSheet: if(Click(TEXT("Run sheet"))) Move(E::InspectTag); break;
		case E::InspectTag: if(Click(TEXT("Inspect the brass key tag"))) Move(E::CheckTag); break;
		case E::CheckTag:
		{
			const FString Seen=Field(Visible(),TEXT("The brass tag on the counter is "),TEXT("."));
			if(Seen.IsEmpty()) { Fail(TEXT("key tag observation was not displayed")); return; }
			Notes.Compare(TEXT("brass tag"),Notes.Tag,Seen);
			if(Click(TEXT("Ask where dispatch sent them"))) Move(E::CheckRoute);
			break;
		}
		case E::CheckRoute:
		{
			const FString Answer=Field(Visible(),TEXT("Dispatch sent me to "),TEXT(" tonight."));
			if(Answer.IsEmpty()) { Fail(TEXT("dispatch answer was not displayed")); return; }
			Notes.Compare(TEXT("destination"),Notes.Route,Answer);
			if(Click(TEXT("Ask what they were sent to collect"))) Move(E::CheckOrder);
			break;
		}
		case E::CheckOrder:
		{
			const FString Answer=Field(Visible(),TEXT("I'm down to collect "),TEXT(". Same order"));
			if(Answer.IsEmpty()) { Fail(TEXT("collection answer was not displayed")); return; }
			Notes.Compare(TEXT("collection"),Notes.Order,Answer);
			bRefusing=!Notes.Differences.IsEmpty();
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight full walk customer %d, fuel card %s: %s"),Visits+1,*Notes.Account,
				bRefusing ? *FString::Join(Notes.Differences,TEXT(" | ")) : TEXT("card, brass tag, dispatch and collection match county file"));
			Move(E::Decision); break;
		}
		case E::Decision:
			if(Click(bRefusing ? TEXT("Block sale and flag suspected impersonation") : TEXT("Step away"))) Move(bRefusing?E::Receipt:E::Till);
			break;
		case E::Till:
		{
			const FString Prompt=Look(TEXT("CashRegister"));
			// Since 6e0c56fec the register reads "Open cash register" while items wait on the belt and
			// "Ring up sale" once the basket is bagged; both carry the same "$amount   bagged/total" display.
			const bool bRing=Prompt.StartsWith(TEXT("Ring up sale")), bOpen=Prompt.StartsWith(TEXT("Open cash register"));
			if(!bRing && !bOpen) break;
			FString Left, Right;
			if(!Prompt.Split(TEXT("/"),&Left,&Right,ESearchCase::CaseSensitive,ESearchDir::FromEnd)) { Fail(TEXT("register missing bag count")); return; }
			const FString Count=Left.RightChop(Left.Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromEnd)+1);
			if(!Count.IsNumeric() || !Right.IsNumeric()) { Fail(TEXT("register count unreadable")); return; }
			Bagged=FCString::Atoi(*Count); Total=FCString::Atoi(*Right);
			if(Bagged!=LastScanned+1 || Bagged>Total || Total<1 || Total>3) { Fail(TEXT("physical bag count disagrees with displayed receipt")); return; }
			if(bRing==(Bagged<Total)) { Fail(TEXT("register prompt disagrees with the bagged count")); return; }
			if(Bagged<Total) Move(E::Scan);
			else if(Press(Prompt))
			{
				const FString Amount=Field(Prompt,TEXT("$"),TEXT(" "));
				if(Amount.IsEmpty()) { Fail(TEXT("register missing sale amount")); return; }
				CounterCents+=FMath::RoundToInt(100.*FCString::Atod(*Amount));
				if (WatchPackage && !Visits)
				Move(E::ObserveCarry);
				else Move(E::Receipt);
			}
			break;
		}
		case E::Scan:
		{
			const TCHAR* Marks[]={TEXT("Merchandise"),TEXT("Merchandise2"),TEXT("Merchandise3")};
			if (WatchPackage && !Visits && !Bagged && !PackSeen)
			{
				const FString Prompt=Look(Marks[0]);
				if (Prompt!=TEXT("Scan and bag AA batteries")) break;
				BoughtPack=Cast<UStaticMeshComponent>(S->Station->ProductMesh(0));
				if (!BoughtPack.IsValid() || !S47MidnightPackaging::HasPrint(BoughtPack.Get(),ES47Product::Batteries))
				{ Fail(TEXT("Targeted AA cells lack their printed wrapper")); return; }
				if (!S->Station->FocusIsOnForTest(BoughtPack.Get())) break;
				FScreenshotRequest::RequestScreenshot(PackageFolder/TEXT("walk-targeted-aa-pack.png"),true,false);
				UE_LOG(LogTemp,Display,TEXT("S47 package observation: AA pack on belt, focus on physical mesh, prompt '%s', %.2f metres"),*Prompt,Metres);
				PackSeen=true; break;
			}
			if (WatchPackage && !Visits && !Bagged && FScreenshotRequest::IsScreenshotRequested()) break;
			if(Use(Marks[Bagged],TEXT("Scan and bag "))) { LastScanned=Bagged; ++Items; Move(E::Till); }
			break;
		}
		case E::Receipt:
			if(S->Stage==Stage::Serving) break;
			if(bRefusing) ++Refused; else ++Sales;
			++Visits; Move(E::NextCustomer);
			break;
		case E::Pump:
		{
			// Start with the actual driver's window call. If the clerk missed it, inspect both pump prompts.
			const FString Window=M->UI->LastDescription();
			if(Window.Contains(TEXT("rolls down the window. Pump 1"))) Pump=1;
			else if(Window.Contains(TEXT("rolls down the window. Pump 2"))) Pump=2;
			if(!Pump) Pump=1;
			const TCHAR* Mark=Pump==1?TEXT("PumpService"):TEXT("PumpService2");
			const FString Prompt=Look(Mark);
			if(Prompt.StartsWith(TEXT("Connect pump ")) && Press(Prompt))
			{
				Gallons=FCString::Atoi(*Field(Prompt,TEXT(" / "),TEXT(" gallons")));
				if(Gallons<1) { Fail(TEXT("no quantity on connected pump")); return; }
				Move(E::Nozzle);
			}
			else if(Feet.bAimed && Now-Since>4. && !Window.Contains(TEXT("rolls down the window."))) { Pump=3-Pump; Move(E::Pump); }
			break;
		}
		case E::Nozzle:
			if(Use(Pump==1?TEXT("PumpService"):TEXT("PumpService2"),TEXT("Return nozzle and print"))) { FuelPrinted=true; Move(E::LeftPump); } break;
		case E::LeftPump:
			if(S->Stage!=Stage::Pump) Move(E::NextCustomer);
			break;
		case E::Phone: if(Use(TEXT("DispatchPhone"),TEXT("Answer dispatch on the phone"))) Move(E::Dispatch); break;
		case E::Dispatch:
		{
			if(!M->UI->Modal()) break;
			const FString Text=Visible();
			const FString Claim=Field(Text,TEXT("DRIVER'S CLAIM ")), Carbon=Field(Text,TEXT("YOUR CARBON COPY "));
			if(Claim.IsEmpty() || !Carbon.StartsWith(FString::Printf(TEXT("Pump %d   /   %d gal   /   $"),Pump,Gallons)))
			{ Fail(TEXT("dispatch slips missing or carbon disagrees with the actual pump and quantity")); return; }
			LastFuel=Carbon;
			if(Click(Claim==Carbon ? TEXT("Confirm driver's figures") : TEXT("Dispute figures and send the carbon copy")))
			{ CalledDispatch=true; Move(E::NextCustomer); }
			break;
		}
		case E::Carton: if(Use(TEXT("Carton"),TEXT("Pick up the delivery carton"))) Move(E::OpenCarton); break;
		case E::OpenCarton: if(Use(TEXT("Shelf"),TEXT("Open carton at grocery shelf"))) Move(E::Stock); break;
		case E::Stock:
		{
			if(S->Station->WorkDone()==1)
			{
				if(!Placed) { Fail(TEXT("carton signed before placing any grocery packs")); return; }
				Move(E::Cups); break;
			}
			// Read the carried product from the literal shelf prompt. Aim at its matching price label.
			const TCHAR* Mark=NextFacing.IsEmpty()?TEXT("ShelfCola"):*NextFacing;
			const FString Shelf=Look(Mark);
			if(!Shelf.StartsWith(TEXT("Place "))) break;
			const FString Product=Field(Shelf,TEXT("Place "),TEXT("   /   shelf: "));
			const FString Label=Field(Shelf,TEXT("shelf: "),TEXT("   /   "));
			if(Product!=Label)
			{
				if(Product==TEXT("Cola")) NextFacing=TEXT("ShelfCola");
				else if(Product==TEXT("Chile crackers")) NextFacing=TEXT("ShelfCrackers");
				else if(Product==TEXT("AA batteries")) NextFacing=TEXT("ShelfBatteries");
				else { Fail(TEXT("unreadable carton label: ")+Shelf); return; }
				break;
			}
			if(Shelf!=LastShelf && Press(Shelf)) { LastShelf=Shelf; ++Placed; Since=Now; }
			break;
		}
		case E::Cups: if(Use(TEXT("Litter"),TEXT("Gather discarded cups"))) Move(E::Bin); break;
		case E::Bin: if(Use(TEXT("Bin"),TEXT("Put cups in the waste bin"))) Move(E::Spill); break;
		case E::Spill: if(Use(TEXT("Spill"),TEXT("Blot the oil"))) Move(E::DryFloor); break;
		case E::DryFloor: if(S->Station->WorkDone()==3) Move(E::Ride); break;
		case E::Ride: if(Use(TEXT("MorningRide"),TEXT("Hand over closing sheet"))) Move(E::Report); break;
		case E::Report:
		{
			if(!M->UI->Modal()) break;
			const FString Sheet=Visible();
			Closing=Field(Sheet,TEXT("Net till "));
			const FString Paid=Field(Sheet,TEXT("Counter sales $"),TEXT(".\nAliens admitted"));
			int32 ReportSales=0, ReportRefusals=0;
			TArray<FString> SheetLines; Sheet.ParseIntoArrayLines(SheetLines);
			for(const FString& Row:SheetLines)
			{
				if(Row.Contains(TEXT(": local served"))) ++ReportSales;
				if(Row.Contains(TEXT(": alien turned away"))) ++ReportRefusals;
			}
			if((WatchPackage && (!ShelfSeen || !PackSeen || !CarrySeen)) || Visits!=6 || Refused<2 || Sales<1 || Sales+Refused!=Visits || Items<Sales || Placed<1 || Metres<25.
				|| ReportSales!=Sales || ReportRefusals!=Refused || Paid.IsEmpty() || FMath::RoundToInt(FCString::Atod(*Paid)*100.)!=CounterCents
				|| !FuelPrinted || !CalledDispatch || !Sheet.Contains(TEXT("Pump carbon: ")+LastFuel)
				|| !Sheet.Contains(TEXT("Clocked out. The relief driver signed for the till."))
				|| !Sheet.Contains(TEXT("Aliens admitted: 0. Local customers turned away: 0."))
				|| !Sheet.Contains(TEXT("Shop work +$3.00   /   Dispatch deductions $0.00")) || Closing.IsEmpty())
			{ Fail(TEXT("closing sheet or completed player interactions disagree: ")+Sheet); return; }
			if(Click(TEXT("Return to title"))) Move(E::BackAtTitle);
			break;
		}
		default: break;
	}
}
#endif
