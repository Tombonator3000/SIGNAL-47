#include "S47MidnightShift.h"
#include "S47CaseFieldTest.h"
#include "S47Flow.h"
#include "S47Main.h"
#include "S47Keys.h"
#include "S47MidnightCounter.h"
#include "S47MidnightStation.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
	bool StandAt(US47Main* M, FName Mark)
	{
		FVector Stand, Aim;
		if (!FS47MidnightStation::Anchor(Mark, Stand, Aim)) return false;
		M->Player->Place(Stand.X, Stand.Z, 0.);
		if (Mark == FName(TEXT("Spill"))) Aim.Y = M->Player->GroundAt(Aim.X, Aim.Z, Stand.Y) + .04;
		const FVector D = Aim - FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z);
		M->Player->Yaw = FMath::Atan2(-D.X, -D.Z);
		M->Player->Pitch = FMath::Atan2(D.Y, FVector2D(D.X, D.Z).Size());
		return true;
	}
	FString Part(const FString& S, const TCHAR* After, const TCHAR* Before)
	{
		FString Text, Result;
		if (!S.Split(After, nullptr, &Text)) return {};
		if (!Text.Split(Before, &Result, nullptr)) return Text.TrimStartAndEnd();
		return Result.TrimStartAndEnd();
	}
}

void S47MidnightTest::Step(US47Main* M, double Dt)
{
#if !UE_BUILD_SHIPPING
	using Stage = FS47MidnightShift::EStage;
	using A = ES47MidnightAction;
	static bool Finished = false, Entered = false, BackAtTitle = false, Mismatch = false, Secured = false, SawHunt = false;
	static int32 ActionStep = 0, WorkStep = 0, LastStage = -1, PriorActive = 0, PriorCases = 0;
	static FString Card, File, Tag, Route, Order, ShotDir;
	static FName LastMark;
	static double LastUse = -10.;
	static bool TookShopper = false;
	static double Started = FPlatformTime::Seconds(), Next = 0., LastProgress = Started;
	static const bool Caught = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightCaughtTest"));
	static const bool Hunt = Caught || FParse::Param(FCommandLine::Get(), TEXT("S47MidnightHuntTest"));
	auto Fail = [&](const FString& Detail) {
		UE_LOG(LogTemp, Error, TEXT("S47 Midnight FAIL: %s (stage %d, work %d, checkout step %d)"), *Detail, LastStage, WorkStep, ActionStep);
		Finished = true; FPlatformMisc::RequestExitWithStatus(false, 1);
	};
	if (Finished || !M || !M->Flow || !M->UI) return;
	const double Now = FPlatformTime::Seconds();
	if (Now - Started > 360. || Now - LastProgress > 90.) { Fail(TEXT("Timed out awaiting next playable interaction")); return; }
	if (Now < Next) return;
	Next = Now + .12;
	if (!Entered)
	{
		FString Dir;
		FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Dir);
		if (!Dir.StartsWith(TEXT("/tmp/")) || !FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir).StartsWith(TEXT("/tmp/"))) { Fail(TEXT("Requires an isolated /tmp/ profile")); return; }
		if (M->Mode != US47Main::EMode::Title) return;
		PriorActive = M->Flow->Saves.Active();
		PriorCases = M->Flow->Saves.List().Num();
		if (!M->Flow->SelectMidnightFromTitleForTest()) return;
		Entered = true;
		FParse::Value(FCommandLine::Get(), TEXT("S47MidnightShots="), ShotDir);
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight test entered from title, route=%s"), Hunt ? TEXT("hunt") : TEXT("clean"));
	}
	if (BackAtTitle)
	{
		if (M->Mode != US47Main::EMode::Title || M->Midnight) return;
		if (M->Flow->Saves.Active() != PriorActive || M->Flow->Saves.List().Num() != PriorCases) { Fail(TEXT("Case selection or slots changed")); return; }
		if (!M->Flow->SelectMidnightFromTitleForTest()) return;
		if (M->Midnight->Night != 2) { Fail(TEXT("Next shift did not survive a return to title")); return; }
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight PASS: %s, six tickets, fleet carbon, paid shop work, closing sheet, case isolation and next shift from title"), Hunt ? TEXT("delayed hunt survived") : TEXT("evidence read, safe close"));
		Finished = true; FPlatformMisc::RequestExitWithStatus(false, 0); return;
	}
	auto S = M->Midnight;
	if (!S) { Fail(TEXT("Session left unexpectedly")); return; }
	static double LastTrace = 0.;
	if (Now - LastTrace > 12.)
	{
		LastTrace = Now;
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight test watch: stage=%d action=%d mark=%s position=%s atTill=%d modal=%d prompt=%s"),
			int32(S->Stage), ActionStep, *LastMark.ToString(), *M->Player->Pos.ToCompactString(), S->Station->AtCounter(), M->UI->Modal(), *S->Prompt());
	}
	if (LastStage != int32(S->Stage))
	{
		LastProgress = Now; LastStage = int32(S->Stage);
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight test stage %d, %d tickets, %d jobs"), LastStage, S->Counter->Completed(), S->Station->WorkDone());
	}
	auto Click = [&](const FString& Label) { return FS47CaseFieldTest::ClickVisibleButton(M, Label); };
	auto ClickChoice = [&](A Action) {
		for (const auto& Choice : S->Counter->Choices()) if (Choice.Action == Action) return Click(Choice.Label);
		return false;
	};
	auto Use = [&](const TCHAR* Mark, const TCHAR* Expected = TEXT("")) {
		if (LastMark != FName(Mark))
		{
			if (!StandAt(M, FName(Mark))) { Fail(TEXT("Unknown physical fixture point")); return false; }
			LastMark = FName(Mark);
			return false; // wait for the walker's real camera to settle before using it
		}
		if (Now - LastUse < S47Keys::UseDebounce() + .03 || !M->Player->OnUse) return false;
		const FString Prompt = S->Prompt();
		if (Prompt.IsEmpty() || (*Expected && !Prompt.Contains(Expected))) return false;
		LastUse = Now;
		M->Player->OnUse(TEXT("midnight:station")); return true;
	};
	auto Shot = [&](const TCHAR* Name) {
		if (ShotDir.StartsWith(TEXT("/tmp/")) || ShotDir.StartsWith(FPlatformProcess::UserDir()))
			FScreenshotRequest::RequestScreenshot(ShotDir / (FString(Name) + TEXT(".png")), true, false);
	};
	switch (S->Stage)
	{
	case Stage::Timecard:
		Click(TEXT("Clock in")); break;
	case Stage::Serving:
		if (!S->Station->AtCounter()) break;
		if (!M->UI->Modal())
		{
			if (S->Counter->Completed() == 0 && !TookShopper)
			{
				if (ActionStep == 0)
				{
					StandAt(M, TEXT("Counter"));
					M->Player->Pitch = -.03;
					ActionStep = -1; Next = Now + 4.5; return;
				}
				Shot(TEXT("shopper")); TookShopper = true; ActionStep = 0; Next = Now + .30; return;
			}
			Use(TEXT("Counter")); break;
		}
		switch (ActionStep)
		{
		case 0:
			if (ClickChoice(A::ReadID)) { Card = Part(S->Counter->Summary(), TEXT("DOB "), TEXT("\n")); ++ActionStep; }
			break;
		case 1:
			if (ClickChoice(A::Lookup))
			{
				File = Part(S->Counter->Summary(), TEXT("County file: "), TEXT("\n\n"));
				Tag = Part(File, TEXT("key tag "), TEXT("\n"));
				Route = Part(File, TEXT("Tonight: "), TEXT("   /"));
				Order = Part(File, TEXT("collection: "), TEXT("\n"));
				if (Card.IsEmpty() || Tag.IsEmpty() || Route.IsEmpty() || Order.IsEmpty()) { Fail(TEXT("Incomplete account and carbon evidence")); return; }
				Mismatch = !File.Contains(Card); ++ActionStep;
				if (S->Counter->Completed() == 0) Shot(TEXT("accounts"));
			}
			break;
		case 2: case 3: case 4:
		{
			const A Checks[] = {A::Inspect, A::AskRoute, A::AskAccount};
			const FString& Expected = ActionStep == 2 ? Tag : (ActionStep == 3 ? Route : Order);
			if (ClickChoice(Checks[ActionStep-2]))
			{
				FString Detail;
				S->Counter->Summary().Split(TEXT("\n\n"), nullptr, &Detail, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
				Mismatch |= !Detail.Contains(Expected); ++ActionStep;
			}
			break;
		}
		default:
			if (!Hunt && Mismatch) { if (ClickChoice(A::Refuse)) ActionStep = 0; }
			else if (!ClickChoice(A::Scan) && ClickChoice(A::Serve)) ActionStep = 0;
			break;
		}
		break;
	case Stage::Pump:
		Use(S->PumpNumber == 1 ? TEXT("PumpService") : TEXT("PumpService2")); break;
	case Stage::Dispatch:
		if (!M->UI->Modal()) Use(TEXT("Counter"));
		else Click(S->FuelTicket(true) == S->FuelTicket() ? TEXT("Confirm driver's figures") : TEXT("Dispute figures and send the carbon copy"));
		break;
	case Stage::Prepare:
		if (!Hunt) { Fail(TEXT("Correct identifications triggered a hunt")); return; }
		if (Caught) { if (!StandAt(M, TEXT("ForecourtWatch"))) { Fail(TEXT("Missing forecourt approach")); return; } break; }
		if (!Secured)
		{
			if (WorkStep == 0 && Use(TEXT("Front"),TEXT("bar on"))) WorkStep = 1;
			if (WorkStep == 1 && Use(TEXT("Bay"),TEXT("Lower"))) { WorkStep = 0; Secured = true; StandAt(M, TEXT("Cover")); M->Player->SetCrouch(true); }
		}
		break;
	case Stage::Hunt:
		if (!SawHunt) { SawHunt = true; Shot(TEXT("night-watch")); }
		break;
	case Stage::Close:
		if (!S->bFuelPaid || S->DispatchLoss || (Hunt && (!SawHunt || !Secured))) { Fail(TEXT("Missing fleet receipt, clearance or delayed hunt")); return; }
		if (S->Station->WorkDone() < 3)
		{
			const TCHAR* Tasks[] = {TEXT("Carton"),TEXT("Shelf"),TEXT("Litter"),TEXT("Bin"),TEXT("Spill")};
			const TCHAR* Labels[] = {TEXT("carton"),TEXT("shelf"),TEXT("cups"),TEXT("bin"),TEXT("oil")};
			if (WorkStep < 5 && Use(Tasks[WorkStep], Labels[WorkStep])) { ++WorkStep; LastProgress = Now; }
		}
		else Use(TEXT("Counter"));
		break;
	case Stage::Report:
		if (Caught)
		{
			if (!S->bCaught || S->bAbandoned || S->bPassed || S->Counter->EscapedAliens() < 2) { Fail(TEXT("The exposed clerk was not caught")); return; }
			const int32 OldSeed = S->Seed;
			if (!Click(TEXT("Retry this shift"))) break;
			if (S->Stage != Stage::Timecard || S->Night != 1 || S->Seed != OldSeed || S->Counter->Completed() != 0 || S->Station->WasCaught())
			{ Fail(TEXT("Retry did not reset the shift on its original timecard")); return; }
			UE_LOG(LogTemp, Display, TEXT("S47 Midnight PASS: exposed clerk caught, same shift available on retry"));
			Finished = true; FPlatformMisc::RequestExitWithStatus(false, 0); return;
		}
		if (!S->bPassed || S->Counter->Completed() != 6 || S->Station->WorkDone() != 3 ||
			(Hunt ? S->Counter->EscapedAliens() < 2 : S->Counter->EscapedAliens() || S->Counter->WrongRefusals())) { Fail(TEXT("Incorrect outcome on closing sheet")); return; }
		if (Click(TEXT("Return to title"))) BackAtTitle = true;
		break;
	default: break;
	}
	// Shorten travel and warning time only in this opt-in unattended fixture. Input and transactions use the normal world and UI.
	if (!M->UI->Modal() && M->Midnight == S && !BackAtTitle)
		for (int32 I = 0; I < 12 && !M->UI->Modal(); ++I) S->Step(.10);
#endif
}
