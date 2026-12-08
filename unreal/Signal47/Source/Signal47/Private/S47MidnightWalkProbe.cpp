#include "S47MidnightShift.h"
#include "S47CaseFieldTest.h"
#include "S47Flow.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47MidnightCounter.h"
#include "S47MidnightStation.h"
#include "S47MidnightFuelCard.h"
#include "HAL/IConsoleManager.h"
#include "UnrealClient.h"
#include "Framework/Application/SlateApplication.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"

void S47MidnightTest::Walk(US47Main* M,double Dt)
{
#if !UE_BUILD_SHIPPING
	enum class EPass { Title, Clock, Reader, Swipe, AfterEscape, Terminal, SearchPaper, PickName, CloseFile, Interview, Head, Hands, Leave, Bag, Pay, Receipt };
	static EPass Phase=EPass::Title;
	static bool TestedEscape=false;
	static const bool Pixels=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCardPixelTest"));
	static const bool Paper=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPaperTest"));
	static double Start=FPlatformTime::Seconds(), Since=Start, NextKey=0., Metres=0.;
	static FVector2D Previous; static bool HavePosition=false, Finished=false;
	static FKey Pressed;
	if(Finished) return;
	const double Now=FPlatformTime::Seconds();
	auto* Walker=M->Player.Get();
	auto* PC=Walker ? Cast<APlayerController>(Walker->GetController()) : nullptr;
	auto SetPhase=[&](EPass New) {Phase=New; Since=Now; UE_LOG(LogTemp,Display,TEXT("S47 Midnight walk: stage %d after %.1fs, %.2fm"),int(Phase),Now-Start,Metres);};
	auto Finish=[&](bool OK,const FString& Why)
	{
		Finished=true; if(Walker) Walker->TestMove.Reset();
		if(OK) { UE_LOG(LogTemp,Display,TEXT("S47 Midnight walk PASS: %s (%.2f m, %.1f seconds)"),*Why,Metres,Now-Start); }
		else { UE_LOG(LogTemp,Error,TEXT("S47 Midnight walk FAIL: stage %d %s (%.2f m)"),int(Phase),*Why,Metres); }
		FPlatformMisc::RequestExitWithStatus(false, OK ? 0 : 1);
	};
	if(PC && Pressed.IsValid()) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(Pressed,IE_Released,0)); Pressed=FKey(); }
	if(Now-Since>40. || Now-Start>220.) { Finish(false,M->Midnight ? M->Midnight->Prompt() : FString(TEXT("no shift"))); return; }
	if(Phase==EPass::Title)
	{
		if(!M->Flow || M->Mode!=US47Main::EMode::Title) return;
		if(!FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir).StartsWith(TEXT("/tmp/"))) {Finish(false,TEXT("requires isolated profile")); return;}
		// s47.caliche.WholeShop: the walk probe keeps the d312 shop of three grocery rows; set before the shift is built.
		if(IConsoleVariable* Whole=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.caliche.WholeShop"))) Whole->Set(0);
		// S1 TrueForm, S2 GORE, S4 TRAFFIC, S5 Restless, S6 Glimpses and S3 Odd: written before them; all held at 0 (the walk-out, the pavement
		// hunter, no blood or charge, customers on foot who wait, no figures and the hunt's own start; LOCALS40: D319's eight locals).
		// D320: DEATHANIM (a shot figure vanishes as in D319) and PLAY-1208's eight (doors, prompts, island, mop, eyes, cars, bodies) too.
		for(const TCHAR* Off:{TEXT("s47.caliche.TrueForm"),TEXT("s47.caliche.Gore"),TEXT("s47.caliche.Traffic"),TEXT("s47.caliche.Restless"),TEXT("s47.caliche.Glimpses"),TEXT("s47.caliche.OddVisitors"),TEXT("s47.caliche.Locals40"),
			TEXT("s47.caliche.DeathAnims"),TEXT("s47.caliche.EasyUse"),TEXT("s47.caliche.IslandWalk"),TEXT("s47.caliche.MopWater"),TEXT("s47.caliche.EyesOnHead"),TEXT("s47.caliche.CleanFirstNight"),
			TEXT("s47.caliche.TowFee"),TEXT("s47.caliche.CarryBodies"),TEXT("s47.caliche.RealCarSounds")}) if(IConsoleVariable* Switch=IConsoleManager::Get().FindConsoleVariable(Off)) Switch->Set(0);
		if(M->Flow->SelectMidnightFromTitleForTest()) SetPhase(EPass::Clock);
		return;
	}
	auto S=M->Midnight;
	if(!S || !PC) return;
	const FVector2D Pos(Walker->Pos.X,Walker->Pos.Z);
	if(HavePosition) Metres+=FVector2D::Distance(Previous,Pos);
	Previous=Pos; HavePosition=true;
	auto Click=[&](const TCHAR* Label,EPass New){if(M->UI->Modal() && FS47CaseFieldTest::ClickVisibleButton(M,Label)) SetPhase(New);};
	auto UseAt=[&](FName Mark,const FString& Prompt)
	{
		FVector Stand,Aim; if(!FS47MidnightStation::Anchor(Mark,Stand,Aim)) {Finish(false,TEXT("unknown anchor"));return;}
		if(M->UI->Modal()) return;
		const FVector2D ToStand(Stand.X-Pos.X,Stand.Z-Pos.Y);
		if(ToStand.Size()>.07)
		{
			Walker->Yaw=FMath::Atan2(-ToStand.X,-ToStand.Y);
			Walker->TestMove=FVector2D(0,-FMath::Clamp(ToStand.Size()/(FMath::Max(Dt,.012)*1.9),.15,1.));
			return;
		}
		Walker->TestMove.Reset();
		const FVector D=Aim-FVector(Pos.X,Walker->FloorY+Walker->Eye,Pos.Y);
		Walker->Yaw=FMath::Atan2(-D.X,-D.Z); Walker->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
		if(Now<NextKey || !S->Prompt().Contains(Prompt)) return;
		for(const auto& Key:S47Keys::KeysOf(TEXT("use")))
			if(!Key.IsGamepadKey())
			{
				Pressed=Key; PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1.)); NextKey=Now+.45; break;
			}
	};
	switch(Phase)
	{
		case EPass::Title: break;
		case EPass::Clock: Click(TEXT("Clock in"),EPass::Reader); break;
		case EPass::Reader:
			if(M->UI->Modal()) SetPhase(EPass::Swipe);
			else if(S->Station->AtCounter() && S->FuelCard->OnReader())
			{
				UseAt(TEXT("CardReader"),Paper ? TEXT("permit") : TEXT("card"));
				static bool bShot=false;
				FString Folder;
				if(!bShot && !M->UI->Modal() && S->Prompt().Contains(TEXT("fuel card")) &&
					FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && Folder.StartsWith(TEXT("/tmp/")))
				{
					bShot=true; FScreenshotRequest::RequestScreenshot(Folder/TEXT("paper-fuel-card.png"),true,false);
				}
			}
			break;
		case EPass::Swipe:
			if(S->FuelCard->CanExamine() && !S->FuelCard->Examining()) {Finish(false,TEXT("Printed card did not come up in the clerk's hand"));return;}
			if(Paper!=S->Counter->PaperPermit()) {Finish(false,TEXT("Unexpected document presented"));return;}
			if (Pixels && !TestedEscape)
			{
				if (!S->FuelCard->Examining() || S->FuelCard->OnReader()) { Finish(false,TEXT("Document did not leave the reader")); return; }
				const FKeyEvent Escape(EKeys::Escape,FSlateApplication::Get().GetModifierKeys(),0,false,0,0);
				FSlateApplication::Get().ProcessKeyDownEvent(Escape);
				FSlateApplication::Get().ProcessKeyUpEvent(Escape);
				TestedEscape=true; SetPhase(EPass::AfterEscape); break;
			}
			if (Pixels && Paper)
			{
				static bool Captured=false;
				if (!S->FuelCard->Examining() || S->FuelCard->OnReader()) { Finish(false,TEXT("Paper permit was not lifted from the reader")); return; }
				if (!Captured)
				{
					if (Now-Since<.55) break;
					FString Folder;
					if (!FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) || !Folder.StartsWith(TEXT("/tmp/")))
					{ Finish(false,TEXT("isolated screenshot folder required")); return; }
					FString Head, Tail, Birth;
					const FString Printed=S->Counter->PresentedCard(true);
					if (!Printed.Split(TEXT("Date of birth   "),&Head,&Tail) || !Tail.Split(TEXT("\n"),&Birth,&Head))
					{ Finish(false,TEXT("Paper permit missing printed date")); return; }
					UE_LOG(LogTemp,Display,TEXT("S47 held ID pixels|held-permit.png|%s|%s|%s"),*S->Counter->CustomerName(),*Birth,*S->Counter->CountyDate());
					FScreenshotRequest::RequestScreenshot(Folder/TEXT("held-permit.png"),true,false);
					Captured=true; break;
				}
				if (FScreenshotRequest::IsScreenshotRequested()) break;
			}
			if(Paper && FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Slide card through reader"))) {Finish(false,TEXT("Paper was accepted by the reader"));return;}
			Click(Paper ? TEXT("Set permit down") : TEXT("Slide card through reader"),EPass::Terminal);
			break;
		case EPass::AfterEscape:
			if (M->UI->Modal() || S->FuelCard->Examining() || !S->FuelCard->OnReader()) { Finish(false,TEXT("Escape did not return this card to its reader")); return; }
			SetPhase(EPass::Reader); break;
		case EPass::Terminal: if(M->UI->Modal()) SetPhase(Paper ? EPass::SearchPaper : EPass::CloseFile); else UseAt(TEXT("Terminal"),TEXT("terminal")); break;
		case EPass::SearchPaper:
			if(S->TerminalAccount!=INDEX_NONE || !S->Counter->HasReadCard()) {Finish(false,TEXT("Paper auto-selected an account"));return;}
			Click(TEXT("Search county index"),EPass::PickName); break;
		case EPass::PickName:
			Click(*FS47MidnightCounter::AccountLabel(S->Counter->Appearance()),EPass::CloseFile); break;
		case EPass::CloseFile:
			if (Pixels)
			{
				bool Fresh=true;
				const bool Scannable=S->ScanPresentedCard(&Fresh);
				if (Scannable==Paper || Fresh) {Finish(false,TEXT("Previously read laminate repeated its swipe or paper was scanned"));return;}
			}
			if(Paper && (!S->bViewedRecord || S->TerminalAccount!=S->Counter->Appearance())) {Finish(false,TEXT("Manually selected county file was not shown"));return;}
			Click(TEXT("Close"),EPass::Interview); break;
		case EPass::Interview: if(M->UI->Modal()) SetPhase(EPass::Head); else UseAt(TEXT("CustomerTarget"),TEXT("Talk to driver")); break;
		case EPass::Head: Click(TEXT("Head"),EPass::Hands); break;
		case EPass::Hands: Click(TEXT("Hands / arms"),EPass::Leave); break;
		case EPass::Leave: Click(TEXT("Step away"),EPass::Bag); break;
		case EPass::Bag:
		{
			int32 Slot=S->Counter->BaggedCount();
			if(Slot>=S->Counter->BasketSize()) {SetPhase(EPass::Pay);break;}
			const TCHAR* Goods[]={TEXT("Merchandise"),TEXT("Merchandise2"),TEXT("Merchandise3")};
			UseAt(Goods[Slot],TEXT("Scan and bag ")+S->Counter->ProductNameAtSlot(Slot)); break;
		}
		case EPass::Pay: if(S->Counter->Completed()) SetPhase(EPass::Receipt); else UseAt(TEXT("CashRegister"),TEXT("Ring up sale")); break;
		case EPass::Receipt: Finish(S->Counter->Completed()==1 && S->Counter->SalesCents()>0 && S->Station->ShopperHasBag() && Metres>1.0,
			FString::Printf(TEXT("one first-shift sale, %d cents, normal walking, use key and visible buttons"),S->Counter->SalesCents())); break;
	}
#endif
}
