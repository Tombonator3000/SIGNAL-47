#include "S47MidnightShift.h"
#include "S47CaseFieldTest.h"
#include "S47Flow.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47MidnightCounter.h"
#include "S47MidnightStation.h"
#include "S47MidnightFuelCard.h"
#include "UnrealClient.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"

void S47MidnightTest::Walk(US47Main* M,double Dt)
{
#if !UE_BUILD_SHIPPING
	enum class EPass { Title, Clock, Reader, Swipe, Terminal, CloseFile, Interview, Head, Hands, Leave, Bag, Pay, Receipt };
	static EPass Phase=EPass::Title;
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
				UseAt(TEXT("CardReader"),TEXT("card"));
				static bool bShot=false;
				FString Folder;
				if(!bShot && !M->UI->Modal() && S->Prompt().Contains(TEXT("fuel card")) &&
					FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && Folder.StartsWith(TEXT("/tmp/")))
				{
					bShot=true; FScreenshotRequest::RequestScreenshot(Folder/TEXT("paper-fuel-card.png"),true,false);
				}
			}
			break;
		case EPass::Swipe: Click(TEXT("Slide card through reader"),EPass::Terminal); break;
		case EPass::Terminal: if(M->UI->Modal()) SetPhase(EPass::CloseFile); else UseAt(TEXT("Terminal"),TEXT("terminal")); break;
		case EPass::CloseFile: Click(TEXT("Close"),EPass::Interview); break;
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
