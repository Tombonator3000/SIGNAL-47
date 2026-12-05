#include "S47MidnightShift.h"
#include "S47MidnightPoster.h"
#include "S47MidnightPests.h"
#include "S47CaseFieldTest.h"
#include "S47Flow.h"
#include "S47Main.h"
#include "S47Keys.h"
#include "S47MidnightCounter.h"
#include "S47MidnightStation.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Three.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
	bool StandAt(US47Main* M, FName Mark)
	{
		FVector Stand, Aim;
		if ((!FS47MidnightStation::Anchor(Mark, Stand, Aim) && !FS47MidnightPoster::Anchor(Mark, Stand, Aim))) return false;
		M->Player->Place(Stand.X, Stand.Z, 0.);
		if (Mark.ToString().StartsWith(TEXT("Token"))) Aim.Y = M->Player->GroundAt(Aim.X,Aim.Z,Aim.Y)+.025;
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
	static bool TookShopper = false, ScannedGoods = false, GotCase = false, ShotCustomer = false;
	static int32 OrderStep = 0, PlateStep = 0, LastPacket = INDEX_NONE, PacketsChecked = 0, PacketsHeld = 0;
	static const bool Signs=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPosterTest"));
	static int32 PrintStep=0;
	static const bool Till = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightTillTest"));
	static bool EarlyPaymentBlocked=false, SawConversation=false;
	static const bool CountyInterview = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightInterviewTest"));
	static bool WrongFileChecked = false;
	static const bool Pests=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPestTest"));
	static const bool ShortSweep=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPestTimeout"));
	static const bool DinerNight = FParse::Param(FCommandLine::Get(),TEXT("S47MidnightDinerTest"));
	static int32 DinerStep = 0, DinerTicket = INDEX_NONE;
	static FString LocalStatement, AlienStatement, DisputedField, ExpectedField;
	static int32 PaidAtRegister=0, WheelStep=0, TokenSpot=0, SavedWallet=0, SavedPins=0, Cleanup=0;
	static bool TokenCamera=false;
	static const bool Roster = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightRosterTest"));
	static const bool Wire = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightDispatchStoryTest"));
	static const bool Watch = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightQuietWatch"));
	static int32 WireStep=0;
	static bool bWireReplyPictured=false, bVisitorPictured=false;
	static int32 BoardStep = 0, UVStep = 0, DeliveryStep = 0;
	static int32 ReadSeals = 0, SplitSeals = 0;
	static bool bSawMorningRide = false;
	static const bool Mind = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightMindTest"));
	static const bool Intervention = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightDefenseTest"));
	static const bool WrongCustomer = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightWrongCustomerTest"));
	static double Started = FPlatformTime::Seconds(), Next = 0., LastProgress = Started;
	static const bool Injury = FParse::Param(FCommandLine::Get(),TEXT("S47MidnightInjuryTest"));
	static const bool Caught = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightCaughtTest"));
	static const bool BuyAlarm = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightHuntTest"));
	static const bool Duo = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightDuoTest"));
	static const bool Hunt = Injury || Caught || Mind || Duo || FParse::Param(FCommandLine::Get(), TEXT("S47MidnightHuntTest"));
	auto Fail = [&](const FString& Detail) {
		UE_LOG(LogTemp, Error, TEXT("S47 Midnight FAIL: %s (stage %d, work %d, checkout step %d)"), *Detail, LastStage, WorkStep, ActionStep);
		Finished = true; FPlatformMisc::RequestExitWithStatus(false, 1);
	};
	if (Finished || !M || !M->Flow || !M->UI) return;
	const double Now = FPlatformTime::Seconds();
	if (Now - Started > 360. || Now - LastProgress > 90.) { Fail(TEXT("Timed out awaiting next playable interaction")); return; }
	if(Pests && Entered && M->Midnight && M->Midnight->Pests->WalkProbe(ShortSweep,Dt,M->Midnight->NetTill()))
	{
		LastProgress=Now;
		return;
	}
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
		if(Pests && M->Midnight->Night!=4) { Fail(TEXT("Packrat sweep requires a shift-four timecard")); return; }
		if(DinerNight && M->Midnight->Night!=2) { Fail(TEXT("Diner closure fixture requires shift two")); return; }
		if(Wire && M->Midnight->Night!=12) { Fail(TEXT("County wire fixture requires a shift-12 timecard")); return; }
		Entered = true;
		FParse::Value(FCommandLine::Get(), TEXT("S47MidnightShots="), ShotDir);
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight test entered from title, route=%s"), Hunt ? TEXT("hunt") : TEXT("clean"));
	}
	if (BackAtTitle)
	{
		if (M->Mode != US47Main::EMode::Title || M->Midnight) return;
		if (M->Flow->Saves.Active() != PriorActive || M->Flow->Saves.List().Num() != PriorCases) { Fail(TEXT("Case selection or slots changed")); return; }
		if (!M->Flow->SelectMidnightFromTitleForTest()) return;
		if(Wire)
		{
			const auto Expected=Watch ? ES47CountyReply::Watch : ES47CountyReply::Pickup;
			if(M->Midnight->Night!=13 || M->Midnight->CountyReply!=Expected) { Fail(TEXT("Signed wire reply missing after title return")); return; }
			BackAtTitle=false; LastMark=NAME_None;
			return;
		}
		if(Signs)
		{
			const auto& Saved=M->Midnight->Poster->Mounted();
			if(PrintStep!=5 || Saved.Board!=0 || Saved.Style!=2 || Saved.Message!=TEXT("Cold soda after dark")) { Fail(TEXT("Rehung print did not survive signed night")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: letterpress to crew rail, move to customer counter, signed poster survives title"));
		}
		if (BuyAlarm && !M->Midnight->bOwnAlarm) { Fail(TEXT("Purchased approach bell missing after title return")); return; }
		if (M->Midnight->HuntsSurvived != (Hunt ? 1 : 0)) { Fail(TEXT("Hunt history did not match the timecard")); return; }
		if (M->Midnight->Night != (Roster ? 14 : Pests ? 5 : DinerNight ? 3 : 2)) { Fail(TEXT("Next shift did not survive a return to title")); return; }
		if (Till)
		{
			if (!EarlyPaymentBlocked || !SawConversation || !PaidAtRegister || WheelStep!=4 ||
				M->Midnight->Station->TokenBalance()!=SavedWallet || M->Midnight->Station->PrizePins()!=SavedPins)
			{ Fail(TEXT("Physical checkout, rotating wheel or signed wallet missing on return")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: physical checkout, %d sales from a full belt, live interview, blocked early payment, five collected tokens and signed wheel outcome"),PaidAtRegister);
		}
		if (Roster)
		{
			if (ReadSeals != 6 || SplitSeals < 1 || SplitSeals >= 6 || !M->Midnight->Station->RosterHeading(14).Contains(TEXT("OVERTIME SHIFT 1"))) { Fail(TEXT("Missing seal variation or overtime timecard")); return; }
			UE_LOG(LogTemp, Display, TEXT("S47 Midnight PASS: roster completed, six physical card reads, %d broken seals, $2.75 extra duties, closing ride and overtime from title"),SplitSeals);
		}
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
		if(Action==A::CheckFace) return Click(TEXT("Head"));
		if(Action==A::CheckClothes) return Click(TEXT("Clothes"));
		if(Action==A::CheckHands) return Click(TEXT("Hands / arms"));
		if(Action==A::CheckTurn) return Click(TEXT("Movement"));
		for (const auto& Choice : S->Counter->Choices()) if (Choice.Action == Action)
		{
			if(Click(Choice.Label)) return true;
			return Click(TEXT("Run sheet")) && Click(Choice.Label);
		}
		return false;
	};
	auto CheckMapPacket = [&]() {
		if (LastPacket == S->Counter->Completed() || !ClickChoice(A::InspectPacket)) return false;
		LastPacket=S->Counter->Completed(); ++PacketsChecked;
		if (!S->Counter->LatestDetail().Contains(TEXT("PAID AT PUMP")))
		{
			if (!ClickChoice(A::HoldPacket)) Fail(TEXT("The unreceipted packet could not be held"));
			else ++PacketsHeld;
		}
		return true;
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
	static const bool FocusRun=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightFocusTest"));
	static int32 FocusStep=0;
	if (FocusRun && FocusStep<10 && S->Stage==Stage::Serving && S->Station->AtCounter() && !S->Counter->Completed())
	{
		const bool Product=FocusStep>=4 && FocusStep<8;
		const int32 Phase=FocusStep%4;
		if(FocusStep==8)
		{
			StandAt(M,TEXT("CustomerTarget"));
			M->Player->Yaw+=UE_PI;
			++FocusStep; Next=Now+.5; return;
		}
		if(FocusStep==9)
		{
			if(!S->Station->FocusIsOnForTest(nullptr)) { Fail(TEXT("Turning away left the driver highlighted")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: real driver and single loose item, pixel pairs on/off and focus cleared on turn"));
			++FocusStep; return;
		}
		if(Phase==0)
		{
			StandAt(M,Product ? TEXT("Merchandise") : TEXT("CustomerTarget"));
			S->bSuppressFocusForTest=true;
		}
		else
		{
			UPrimitiveComponent* Target=nullptr;
			const FString Prompt=S->Prompt(&Target);
			const auto* Expected=Product ? S->Station->ProductMesh(0) : S->Station->DriverMesh();
			if(!Target || Target!=Expected || !Prompt.StartsWith(Product ? TEXT("Scan and bag") : TEXT("Talk to driver")))
			{ Fail(TEXT("Wrong world object under cashier's reticle")); return; }
			if(Phase==1)
			{
				if(!S->Station->FocusIsOnForTest(nullptr)) { Fail(TEXT("Unexpected object lit in baseline")); return; }
				Shot(Product ? TEXT("focus-item-before") : TEXT("focus-driver-before"));
			}
			else if(Phase==2) S->bSuppressFocusForTest=false;
			else
			{
				if(!S->Station->FocusIsOnForTest(Expected)) { Fail(TEXT("Real focused object failed to enter the depth pass")); return; }
				Shot(Product ? TEXT("focus-item-after") : TEXT("focus-driver-after"));
			}
		}
		++FocusStep; Next=Now+.4; return;
	}
	if (DinerNight && S->Stage != Stage::Timecard && DinerStep < 2)
	{
		if (DinerStep == 0 && Use(TEXT("NoticeBoard"),TEXT("Read shift notices"))) ++DinerStep;
		else if (DinerStep == 1)
		{
			if (!M->UI->Modal() || S->Counter->HasDinerEdition()) { Fail(TEXT("Shift orders alone credited the unread newspaper")); return; }
			M->UI->Close(); ++DinerStep;
		}
		return;
	}
	if (DinerNight && S->Stage == Stage::Serving && S->Station->AtCounter() && S->Counter->DinerVisitor() && DinerStep < 11)
	{
		switch (DinerStep)
		{
		case 2:
			if (Use(TEXT("CustomerTarget"),TEXT("Talk to driver"))) ++DinerStep;
			break;
		case 3:
			DinerTicket = S->Counter->Completed();
			if (CheckMapPacket())
			{
				if (!Click(TEXT("Back to driver"))) Fail(TEXT("Could not return from the packet receipt to the diner interview"));
				return;
			}
			if (DinerTicket < 2 || DinerTicket > 4 || !Click(TEXT("Ask about the Mesa Diner shift"))
				|| !S->Counter->LatestDetail().Contains(TEXT("April tenth")) || Click(TEXT("Show the April 10 clipping"))
				|| Click(TEXT("File the grill claim and refuse sale")) || !Click(TEXT("Step away")))
			{ Fail(TEXT("A customer or clerk referred to a clipping the player had not read")); return; }
			++DinerStep;
			break;
		case 4:
			if (Use(TEXT("DinerEdition"),TEXT("Caliche Record")))
			{
				if (!M->UI->Modal() || !S->Counter->HasDinerEdition()) { Fail(TEXT("Physical evening edition failed to open")); return; }
				Shot(TEXT("april-evening-edition")); Next = Now+.35; ++DinerStep;
			}
			break;
		case 5:
			if (Click(TEXT("Fold newspaper"))) ++DinerStep;
			break;
		case 6:
			if (Use(TEXT("CustomerTarget"),TEXT("Talk to driver"))) ++DinerStep;
			break;
		case 7:
			if (!Click(TEXT("Show the April 10 clipping")) || !S->Counter->LatestDetail().Contains(TEXT("I lit it myself")))
			{ Fail(TEXT("The claimant did not respond when shown the notice")); return; }
			Next = Now+.35; ++DinerStep;
			break;
		case 8:
			Shot(TEXT("mesa-grill-claim")); Next=Now+.35; ++DinerStep;
			break;
		case 9:
			if (!Click(TEXT("File the grill claim and refuse sale")) || S->Counter->Completed() != DinerTicket+1
				|| !S->Counter->LatestDetail().Contains(TEXT("utility notice")) || S->Counter->WrongRefusals() != 0)
			{ Fail(TEXT("The grounded diner refusal did not attach its evidence to a single visit")); return; }
			DinerStep = 11; ActionStep = 0;
			break;
		}
		return;
	}
	static const bool Power=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPowerTest"));
	if(Wire && S->Night==12 && S->Stage!=Stage::Timecard && WireStep<3)
	{
		if(WireStep==0 && Use(TEXT("Terminal"),TEXT("county records"))) ++WireStep;
		else if(WireStep==1 && Click(TEXT("County wire / missing driver"))) ++WireStep;
		else if(WireStep==2 && Click(Watch ? TEXT("Keep a quiet watch") : TEXT("Request county pickup")))
		{
			FString Saved;
			if(!FFileHelper::LoadFileToString(Saved,*S->ProfileFile()) || Saved.Contains(TEXT("countyReply"))) { Fail(TEXT("Unsigned wire reply written before shift passed")); return; }
			static bool ProvedUnsignedRetry = false;
			if (!ProvedUnsignedRetry)
			{
				M->UI->Close();
				M->Player->Place(8040.,2071.,0.);
				for (int32 I=0; I<125 && S->Stage!=Stage::Report; ++I) S->Step(.1);
				if (!S->bAbandoned || !Click(TEXT("Retry this shift")) || S->Stage!=Stage::Timecard || S->CountyReply!=ES47CountyReply::Unanswered)
				{ Fail(TEXT("Unsigned county reply survived an abandoned shift")); return; }
				ProvedUnsignedRetry = true;
				WireStep = 0;
				LastMark = NAME_None;
				return;
			}
			++WireStep; Shot(TEXT("county-wire-reply")); Next=Now+.4;
		}
		return;
	}
	if(Wire && S->Night==12 && WireStep==3 && !bWireReplyPictured)
	{
		M->UI->Close(); bWireReplyPictured=true; return;
	}
	if(Wire && S->Night==13 && S->Stage!=Stage::Timecard)
	{
		if(WireStep==3 && !bVisitorPictured)
		{
			if(LastMark!=FName(TEXT("Relief"))) { StandAt(M,TEXT("Relief")); LastMark=TEXT("Relief"); Next=Now+.5; return; }
			Shot(TEXT("county-service-visitor")); bVisitorPictured=true; Next=Now+.3; return;
		}
		if(WireStep==3 && Use(TEXT("Relief"),Watch ? TEXT("Speak quietly") : TEXT("county pickup"))) ++WireStep;
		else if(WireStep==4 && Click(Watch ? TEXT("Take Elena's route carbon") : TEXT("Hand over the pickup directions")))
		{
			if(!S->Station->CountyContactMade() || S->Station->ExtraDutyCents()!=0) { Fail(TEXT("County handoff missing or charged as relief payroll")); return; }
			++WireStep;
		}
		else if(Watch && WireStep==5 && Use(TEXT("Terminal"),TEXT("county records"))) ++WireStep;
		else if(Watch && WireStep==6 && Click(TEXT("County wire / missing driver"))) ++WireStep;
		else if(Watch && WireStep==7 && Click(TEXT("File the route carbon under seal"))) ++WireStep;
		if((!Watch && WireStep==5) || (Watch && WireStep==8))
		{
			if(!S->CountyCaseStatus().Contains(Watch ? TEXT("on file under seal") : TEXT("left to meet Elena"))) { Fail(TEXT("County case outcome disagrees with the physical handoff")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: county wire persisted after signed shift and title return, physical %s completed"),Watch ? TEXT("quiet carbon handoff and filing") : TEXT("deputy pickup"));
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
		}
		return;
	}
	if (Roster && S->Night != 13) { Fail(TEXT("Roster fixture needs night 13")); return; }
	if (Roster && S->Stage == Stage::BetweenVisits && BoardStep < 2)
	{
		if (BoardStep == 0 && Use(TEXT("NoticeBoard"), TEXT("shift notices")))
		{
			const FString Notes = S->Station->NoticeText();
			if (!M->UI->Modal() || !Notes.Contains(TEXT("$1.50")) || !Notes.Contains(TEXT("UV"))) { Fail(TEXT("Shift notices disagree with the roster")); return; }
			Shot(TEXT("night-13-notices")); ++BoardStep; Next = Now + .35;
		}
		else if (BoardStep == 1) { M->UI->Close(); ++BoardStep; }
		return;
	}
	if (Roster && S->Station->ShopPowerOut())
	{
		if (Use(TEXT("ShopBreaker"), TEXT("Reset shop power")) && S->Station->ExtraDutyCents() != 125) { Fail(TEXT("Incorrect electrical standby pay")); return; }
		return;
	}
	if (Roster && S->Stage == Stage::Serving && S->Station->AtCounter() && ReadSeals == S->Counter->Completed())
	{
		if (UVStep==0 && Use(TEXT("CardReader"),TEXT("fuel card"))) ++UVStep;
		else if (UVStep==1 && Click(TEXT("Hold card under UV lamp")))
		{
			const FString Seal = S->Counter->SealUnderLamp();
			if (Seal.Contains(TEXT("gap in the blue stripe"))) ++SplitSeals;
			else if (!Seal.Contains(TEXT("continuous blue"))) { Fail(TEXT("Unreadable security seal")); return; }
			if (ReadSeals==0) { Shot(TEXT("fuel-card")); Next=Now+.4; }
			++UVStep;
		}
		else if (UVStep==2 && Click(TEXT("Slide card through reader")))
		{
			if (S->TerminalAccount != S->Counter->Appearance() || M->UI->Modal()) { Fail(TEXT("Reader did not load this driver's file")); return; }
			++ReadSeals; UVStep=0;
		}
		return;
	}
	if(Power && S->Counter->Completed()==1)
	{
		static int32 PowerStep=0;
		if(S->Night!=3 || S->Stage!=Stage::BetweenVisits) { Fail(TEXT("Outage skipped or next customer entered during repair")); return; }
		if(PowerStep==0 && Use(TEXT("Terminal"),TEXT("no power")))
		{
			if(M->UI->Modal() || !S->Station->CircuitMatchesForTest(false)) { Fail(TEXT("Terminal or shop lighting remained powered")); return; }
			Shot(TEXT("shop-power-out"));
			for(int32 I=0;I<80;++I) S->Step(.1);
			++PowerStep;
		}
		else if(PowerStep==1 && Use(TEXT("ShopBreaker"),TEXT("Reset shop power")))
		{
			if(!S->Station->CircuitMatchesForTest(true)) { Fail(TEXT("Shop lighting or CRT material failed to recover")); return; }
			++PowerStep;
		}
		else if(PowerStep==2 && Use(TEXT("Terminal"),TEXT("Use county records terminal")))
		{
			if(!M->UI->Modal() || !Click(TEXT("Search county index"))) { Fail(TEXT("Restored PC could not search county records")); return; }
			Shot(TEXT("shop-power-restored"));
			M->UI->Close();
			++PowerStep;
		}
		else if(PowerStep==3)
		{
			for(int32 I=0;I<70 && S->Stage==Stage::BetweenVisits;++I) S->Step(.1);
			if(S->Stage!=Stage::Serving || S->Station->ShopPowerOut()) { Fail(TEXT("Customer queue did not resume after restoring power")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: night three outage cut tubes and terminal, breaker restored records and customer queue"));
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
		}
		return;
	}
	switch (S->Stage)
	{
	case Stage::Timecard:
		Click(TEXT("Clock in")); break;
	case Stage::BetweenVisits:
		if ((!Intervention && !BuyAlarm) || OrderStep == 3) break;
		if (OrderStep == 0 && !M->UI->Modal())
		{
			if (Use(TEXT("Terminal"), TEXT("terminal"))) OrderStep = 1;
		}
		else if (OrderStep == 1 && Click(TEXT("Station orders and shop condition"))) OrderStep = 2;
		else if (OrderStep == 2 && Click(BuyAlarm ? TEXT("Install early warning bell for $2.50") : TEXT("Reserve fleet case for $1.50")))
		{
			if (BuyAlarm ? !S->bBoughtAlarm : (!S->bOrdered || S->WholesaleNet() != -150)) { Fail(TEXT("Station supplies did not post the selected purchase")); return; }
			M->UI->Close(); OrderStep = 3;
		}
		if (OrderStep < 3) return;
		break;
	case Stage::Serving:
		if(Signs && PrintStep<5)
		{
			if(PrintStep==0 && Use(TEXT("CrewSigns"),TEXT("Make a poster"))) ++PrintStep;
			else if(PrintStep==1 && Click(TEXT("Print / County fair"))) ++PrintStep;
			else if(PrintStep==2 && Use(TEXT("CrewSigns"),TEXT("Pin poster here")))
			{
				if(S->Poster->Mounted().Board!=1 || S->Poster->Mounted().Style!=1) { Fail(TEXT("Print missing from crew rail")); return; }
				++PrintStep;
			}
			else if(PrintStep==3 && Use(TEXT("CrewSigns"),TEXT("Edit or move"))) ++PrintStep;
			else if(PrintStep==4)
			{
				if(M->UI->Modal()) Click(TEXT("Print / Night radio"));
				else if(Use(TEXT("CustomerSigns"),TEXT("Pin poster here")))
				{
					if(S->Poster->Mounted().Board!=0 || !S->Poster->Survey().Contains(TEXT("Cold soda"))) { Fail(TEXT("Sign did not change customer survey")); return; }
					Shot(TEXT("customer-notice-rail")); ++PrintStep;
				}
			}
			break;
		}

		if (!S->Station->AtCounter()) break;
		if (CountyInterview && ActionStep >= 70 && ActionStep <= 78)
		{
			switch (ActionStep)
			{
			case 70:
			{
				const auto Accounts = FS47MidnightCounter::FindAccounts(TEXT(""));
				const int32 Other = Accounts[0] == S->Counter->Appearance() ? Accounts[1] : Accounts[0];
				if (!Click(TEXT("Search county index")) || !Click(FS47MidnightCounter::AccountLabel(Other))
					|| !Click(TEXT("Show archive photograph")) || !S->bTalking || S->Counter->InterviewPhoto() != Other
					|| !S->Counter->LatestDetail().Contains(S->Counter->CustomerName()) || Click(TEXT("Keep statement")))
				{ Fail(TEXT("Selecting a different photograph failed to elicit a correction without filing a statement")); return; }
				ActionStep = 77; Next = Now+.4;
				break;
			}
			case 71:
				if (!Click(TEXT("Return to county file")) || !Click(TEXT("Scan presented fuel card"))
					|| !Click(TEXT("Ask about birth date")) || !S->bTalking || !S->Counter->LatestDetail().Contains(Card)
					|| !Click(TEXT("Keep statement")))
				{ Fail(TEXT("Matching local could not answer the printed birth date and retain it on their visit")); return; }
				LocalStatement = S->Counter->RetainedStatement();
				if (!LocalStatement.Contains(Card) || Click(TEXT("Keep statement")) || !Click(TEXT("Return to county file")))
				{ Fail(TEXT("Confirmed carbon disappeared, duplicated or blocked record navigation")); return; }
				WrongFileChecked = true; ActionStep = 2;
				break;
			case 74:
				if (Use(TEXT("Terminal"),TEXT("terminal"))) ++ActionStep;
				break;
			case 75:
				if (!Click(DisputedField) || !S->bTalking || !S->Counter->FileQuestion().Contains(ExpectedField)
					|| S->Counter->LatestDetail().Contains(ExpectedField) || !Click(TEXT("Keep statement")))
				{ Fail(TEXT("Disputed field did not yield two different, attributable values")); return; }
				AlienStatement = S->Counter->RetainedStatement();
				if (!AlienStatement.Contains(ExpectedField) || !AlienStatement.Contains(S->Counter->LatestDetail()))
				{ Fail(TEXT("Wrong statement retained for the disputed visit")); return; }
				ActionStep = 78; Next = Now+.4;
				break;
			case 77: case 78:
			{
				FVector Stand, Aim;
				S->Station->Anchor(TEXT("CustomerTarget"),Stand,Aim);
				const FVector TowardDriver = (S47Three::ToUE(Aim)-M->Player->EyeUE()).GetSafeNormal();
				if (!S->bTalking || FVector::DotProduct(TowardDriver,M->Player->ForwardUE()) < .994)
				{ Fail(TEXT("The rendered camera is not facing the responding customer after leaving the CRT")); return; }
				const bool Wrong = ActionStep == 77;
				Shot(Wrong ? TEXT("interview-different-person") : TEXT("interview-file-and-statement"));
				ActionStep = Wrong ? 71 : 76; Next = Now+.4;
				break;
			}
			case 76:
				if (!Click(TEXT("Refuse sale with retained carbon")) || !S->Counter->LatestDetail().Contains(TEXT("retained statement")))
				{ Fail(TEXT("Dispatch did not receive the clerk's refusal with its carbon")); return; }
				ActionStep = 0;
				break;
			}
			break;
		}
		if (Till && !EarlyPaymentBlocked)
		{
			if (Use(TEXT("CashRegister"),TEXT("Ring up sale")))
			{
				if (S->Counter->Completed()!=0 || S->Counter->SalesCents()!=0 || S->Counter->BaggedCount()!=0 || M->UI->Modal())
				{ Fail(TEXT("Premature register use mutated the unpaid ticket")); return; }
				EarlyPaymentBlocked=true;
			}
			break;
		}
		if (ActionStep==27)
		{
			static const TCHAR* Slots[]={TEXT("Merchandise"),TEXT("Merchandise2"),TEXT("Merchandise3")};
			int32 Slot=S->Counter->BasketSize()-1;
			while(Slot>=0 && S->Counter->ProductAtSlot(Slot)==INDEX_NONE) --Slot;
			if (Slot>=0)
			{
				const int32 Count=S->Counter->BaggedCount(), Subtotal=S->Counter->Subtotal();
				if (Use(Slots[Slot],TEXT("Scan and bag")))
				{
					if (S->Counter->ProductAtSlot(Slot)!=INDEX_NONE || S->Counter->BaggedCount()!=Count+1 || S->Counter->Subtotal()<=Subtotal)
					{ Fail(TEXT("Wrong physical item scanned or quantity/amount not posted once")); return; }
					if(Till && !PaidAtRegister && !Count) { Shot(TEXT("belt")); Next=Now+.4; }
				}
			}
			else
			{
				const int32 Sales=S->Counter->SalesCents(), Total=S->Counter->Subtotal(), Tickets=S->Counter->Completed();
				if (Use(TEXT("CashRegister"),TEXT("Ring up sale")))
				{
					if(S->Counter->SalesCents()!=Sales+Total || S->Counter->Completed()!=Tickets+1)
					{ Fail(TEXT("Register did not settle the complete basket exactly once")); return; }
					++PaidAtRegister; ActionStep=0;
				}
			}
			break;
		}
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
			if (ActionStep == 1) Use(TEXT("Terminal"), TEXT("terminal"));
			else if (ActionStep == 7)
			{
				if (Use(TEXT("Merchandise"), TEXT("Scan and bag"))) { ScannedGoods = true; ActionStep = 6; }
			}
			else if (ActionStep == 8)
			{
				if (!S->Station->Armed())
				{
					Use(TEXT("Sidearm"), TEXT("")); break;
				}
				if (LastMark != FName(TEXT("CustomerTarget")))
				{
					StandAt(M, TEXT("CustomerTarget")); LastMark = TEXT("CustomerTarget"); Next = Now + .55; break;
				}
				static bool HeldPhoto = false;
				if (!HeldPhoto)
				{
					const int32 Loaded=S->Station->Rounds();
					if(!S->SelectBelt(false) || S->Fire() || !S->Station->HasSidearm() || S->Station->Rounds()!=Loaded ||
						!S->SelectBelt(true) || !S->Station->Armed() || S->Station->Rounds()!=Loaded) { Fail(TEXT("Belt change lost the sidearm, ammo or fired while stowed")); return; }
					Shot(TEXT("armed-clerk")); HeldPhoto = true; Next = Now + .4; break; }
				const int32 Before = S->Counter->Completed(), Rounds = S->Station->Rounds();
				if (!S->Fire() || S->Counter->Completed() != Before + 1 || S->Station->Rounds() != Rounds - 1)
				{ Fail(TEXT("The equipped sidearm did not resolve exactly one physical customer")); return; }
				if (!S->Reload() || S->Station->Rounds() != Rounds - 1) { Fail(TEXT("Reload was instantaneous or unavailable")); return; }
				ShotCustomer = true; ActionStep = 0;
			}
			else Use(TEXT("CustomerTarget"),TEXT("Talk to driver"));
			break;
		}
		switch (ActionStep)
		{
		case 0:

			if (ClickChoice(A::ReadID)) { Card = Part(S->Counter->Summary(), TEXT("DOB "), TEXT("\n")); M->UI->Close(); ++ActionStep; }
			break;
		case 1:
			if (Click(TEXT("Scan presented fuel card")))
			{
				File = Part(S->Counter->Summary(), TEXT("County file: "), TEXT("\n\n"));
				Tag = Part(File, TEXT("key tag "), TEXT("\n"));
				Route = Part(File, TEXT("Tonight: "), TEXT("   /"));
				Order = Part(File, TEXT("collection: "), TEXT("\n"));
				if (Card.IsEmpty() || Tag.IsEmpty() || Route.IsEmpty() || Order.IsEmpty()) { Fail(TEXT("Incomplete account and carbon evidence")); return; }
				Mismatch = !File.Contains(Card); ++ActionStep;
				if (S->Counter->Completed() == 0) { Shot(TEXT("accounts")); Next = Now + .4; }
			}
			break;
		case 2:
			if (CountyInterview && !WrongFileChecked) { ActionStep = 70; break; }
			M->UI->Close();
			ActionStep = (Till && !SawConversation) ? 25 : (Roster ? 20 : 3);
			break;
		case 25:
			if (!ClickChoice(A::CheckFace) || !ClickChoice(A::CheckFace) || S->Counter->DistinctDriverChecks()!=1 ||
				!ClickChoice(A::CheckHands) || S->Counter->DistinctDriverChecks()!=2)
			{ Fail(TEXT("Two distinct face-to-face checks required; repeat must not advance instruction")); return; }
			Shot(TEXT("speaking-to-driver")); SawConversation=true; ActionStep=3; Next=Now+.5;
			break;
		case 20:
		{
			if (!ClickChoice(A::CheckFace)) { Fail(TEXT("No face check at the counter")); return; }
			const FString FiledFace = Part(File, TEXT("Photo ID: "), TEXT("\n"));
			const bool bDifferent = !S->Counter->LatestDetail().Contains(FiledFace);
			if (FiledFace.IsEmpty() || bDifferent != (S->Counter->ObservedAppearance() != S->Counter->Appearance()))
			{ Fail(TEXT("Model features disagree with the photo identification record")); return; }
			Mismatch |= bDifferent;
			ActionStep = 22;
			break;
		}
		case 22:
		{
			if (!ClickChoice(A::CheckClothes)) { Fail(TEXT("No clothing check on the counter")); return; }
			const FString FiledClothes = Part(File, TEXT("Work clothes: "), TEXT("\n"));
			const bool bDifferent = !S->Counter->LatestDetail().Contains(FiledClothes);
			if (FiledClothes.IsEmpty() || bDifferent != (S->Counter->ObservedAppearance() != S->Counter->Appearance()))
			{ Fail(TEXT("Driver and county clothing reference disagree with the displayed rig")); return; }
			Mismatch |= bDifferent;
			ActionStep = 21;
			break;
		}
		case 21:
		{
			if (!ClickChoice(A::CheckTurn) || M->UI->Modal()) { Fail(TEXT("Driver turn did not return the clerk to the shop floor")); return; }
			for (int32 I = 0; I < 12; ++I) S->Step(.1);
			const bool bWrongWay = S->Counter->TurnsAwayFromDoor();
			if (!S->Station->DriverFacingForTest(bWrongWay)) { Fail(TEXT("Displayed driver did not turn in the expected direction")); return; }
			if (bWrongWay) Shot(TEXT("driver-turn"));
			Mismatch |= bWrongWay;
			UE_LOG(LogTemp, Display, TEXT("Caliche driver check: visit %d, changed clothes %d, mirrored turn %d"),
				S->Counter->Completed() + 1, S->Counter->ObservedAppearance() != S->Counter->Appearance(), bWrongWay);
			ActionStep = 3;
			return;
		}
		case 3: case 4: case 5:
		{
			const A Checks[] = {A::Inspect, A::AskRoute, A::AskAccount};
			const FString& Expected = ActionStep == 3 ? Tag : (ActionStep == 4 ? Route : Order);
			if (ClickChoice(Checks[ActionStep-3]))
			{
				FString Detail;
				S->Counter->Summary().Split(TEXT("\n\n"), nullptr, &Detail, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
				Mismatch |= !Detail.Contains(Expected); ++ActionStep;
			}
			break;
		}
		default:
			if ((Mind || Wire || DinerNight || Pests) && CheckMapPacket()) break;
			if (Intervention && !ScannedGoods && S->Counter->Completed() == 0)
			{
				M->UI->Close(); ActionStep = 7;
			}
			else if (!ShotCustomer && S->Counter->Completed() > 0 && ((Intervention && Mismatch) || (WrongCustomer && !Mismatch)))
			{
				M->UI->Close(); ActionStep = 8;
			}
			else if (CountyInterview && Mismatch && AlienStatement.IsEmpty())
			{
				if (!File.Contains(Card)) { DisputedField = TEXT("Ask about birth date"); ExpectedField = Part(File,TEXT("DOB "),TEXT("   key tag")); }
				else if (!S->Counter->LatestDetail().Contains(Order)) { DisputedField = TEXT("Ask about collection order"); ExpectedField = Order; }
				else { DisputedField = TEXT("Ask about dispatch"); ExpectedField = Route; }
				M->UI->Close(); ActionStep = 74;
			}
			else if (!Hunt && Mismatch) { if (ClickChoice(A::Refuse)) ActionStep = 0; }
			else { M->UI->Close(); ActionStep=27; }
			break;
		}
		break;
	case Stage::Pump:
		if ((Intervention || WrongCustomer || Wire || DinerNight || Pests) && PlateStep < 5)
		{
			if (PlateStep == 0)
			{
				const FName Pump = S->PumpNumber == 1 ? FName(TEXT("PumpService")) : FName(TEXT("PumpService2"));
				if (LastMark != Pump) { StandAt(M, Pump); LastMark = Pump; }
				else if (S->Prompt().Contains(TEXT("Connect pump"))) ++PlateStep;
			}
			else if (PlateStep == 1 && Use(S->PumpNumber == 1 ? TEXT("Plate1") : TEXT("Plate2"), TEXT("license plate"))) ++PlateStep;
			else if (PlateStep == 2 && Use(TEXT("Terminal"), TEXT("terminal"))) ++PlateStep;
			else if (PlateStep == 3 && Click(TEXT("Look up noted license plate"))) ++PlateStep;
			else if (PlateStep == 4 && Click((S->FleetAuthorized() != WrongCustomer) ? TEXT("Authorize fleet charge") : TEXT("Flag fleet charge")))
			{
				if (!S->bFleetPosted || S->Station->NotedPlate().IsEmpty() || S->PlateLoss != (WrongCustomer ? 150 : 0))
				{ Fail(TEXT("Incorrect registration response or fleet deduction")); return; }
				Shot(TEXT("fleet-record")); ++PlateStep; Next = Now + .4;
			}
			break;
		}
		if (PlateStep == 5 && M->UI->Modal()) { M->UI->Close(); ++PlateStep; break; }
		if (Intervention && !GotCase)
		{
			if (Use(TEXT("FleetCase"), TEXT("Pick up the wholesale case"))) GotCase = true;
			break;
		}
		Use(S->PumpNumber == 1 ? TEXT("PumpService") : TEXT("PumpService2")); break;
	case Stage::Dispatch:
		if (!M->UI->Modal()) Use(TEXT("Counter"));
		else Click(S->FuelTicket(true) == S->FuelTicket() ? TEXT("Confirm driver's figures") : TEXT("Dispute figures and send the carbon copy"));
		break;
	case Stage::Prepare:
		if (Duo) { StandAt(M, TEXT("JumpWatch")); break; }
		if (!Hunt) { Fail(TEXT("Correct identifications triggered a hunt")); return; }
		if (Mind)
		{
			static bool ReliefChecked=false;
			if(!ReliefChecked)
			{
				if(!M->UI->Modal()) { Use(TEXT("Relief"),TEXT("relief worker")); return; }
				const FString Listed=Part(S->Station->ReliefCall(),TEXT("badge C-"),TEXT(" to"));
				const FString Shown=Part(S->Station->ReliefBadge(),TEXT("C-"),TEXT("."));
				if(Listed.IsEmpty() || Shown.IsEmpty()) { Fail(TEXT("Relief badge or dispatch number not readable")); return; }
				const bool Match=Listed==Shown;
				if(!Click(Match ? TEXT("Sign the visitor into the service bay") : TEXT("Decline access and report the badge"))) return;
				const FString Verdict=S->Station->EventsReport();
				if(!Verdict.Contains(Match ? TEXT("authorized clerk signed in") : TEXT("alien copy identified")))
				{ Fail(TEXT("Relief decision disagrees with physical badge and dispatch call")); return; }
				ReliefChecked=true;
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: relief phone %s, badge %s, %s"),*Listed,*Shown,*Verdict);
			}
			StandAt(M, TEXT("WatchPumps")); break;
		}
		if (Caught || Injury) { if (!StandAt(M, TEXT("ForecourtWatch"))) { Fail(TEXT("Missing forecourt approach")); return; } break; }
		if (!Secured)
		{
			static int32 SensorStep=0;
			const TCHAR* Places[]={TEXT("AlarmKit"),TEXT("BayAlarmPad"),TEXT("BayAlarmPad"),TEXT("FrontAlarmPad")};
			const TCHAR* Labels[]={TEXT("Take the portable"),TEXT("Arm alarm on bay"),TEXT("Lift the alarm"),TEXT("Arm alarm on front")};
			if(SensorStep<4)
			{
				if(Use(Places[SensorStep],Labels[SensorStep]))
				{
					++SensorStep;
					if(SensorStep==4 && !S->Station->SensorReport().Contains(TEXT("front pad. No contact")))
					{ Fail(TEXT("Portable alarm did not move from bay to front before contact")); return; }
				}
				return;
			}
			if (WorkStep == 0 && Use(TEXT("Front"),TEXT("bar on"))) WorkStep = 1;
			if (WorkStep == 1 && Use(TEXT("Bay"),TEXT("Lower"))) { WorkStep = 0; Secured = true; StandAt(M, TEXT("Cover")); M->Player->SetCrouch(true); }
		}
		break;
	case Stage::Hunt:
		if (Injury) { S->Station->ProbeInjuryForTest(); return; }
		if (Duo)
		{
			static bool HasLeaperPicture=false;
			if(!HasLeaperPicture) { Shot(TEXT("service-bay-leaper")); HasLeaperPicture=true; return; }
			S->Station->ProbeDuoForTest(); return;
		}
		if (Mind)
		{
			if (PacketsChecked != 2 || PacketsHeld != 1 || S->Counter->StockLossCents()) { Fail(TEXT("Map receipt control disagreed with stock loss")); return; }
			S->Station->ProbeMindForTest(); return;
		}
		if (!SawHunt) { SawHunt = true; Shot(TEXT("night-watch")); }
		break;
	case Stage::Close:
		if(Intervention && Cleanup<3)
		{
			const TCHAR* Sites[]={TEXT("IncidentParcel"),TEXT("Bin"),TEXT("IncidentSpill")};
			const TCHAR* Tasks[]={TEXT("Bag the broken stock"),TEXT("Dispose of incident sack"),TEXT("Wipe checkout spill")};
			if(Use(Sites[Cleanup],Tasks[Cleanup])) ++Cleanup;
			if(Cleanup==3)
			{
				for(int32 I=0; I<25; ++I) S->Step(.1);
				if(!S->Station->EventsReport().Contains(TEXT("1/1 cleared to waste; checkout tiles dry.")))
				{ Fail(TEXT("Physical checkout cleanup did not reach the waste and floor report")); return; }
			}
			break;
		}
		if(Till && WheelStep<4)
		{
			const TCHAR* Sites[]={TEXT("TokenShelf"),TEXT("TokenCarton"),TEXT("TokenShop"),TEXT("TokenBin"),TEXT("TokenBay"),TEXT("TokenPump"),TEXT("TokenApron")};
			if(WheelStep==0 && Use(TEXT("PrizeWheel"),TEXT("Spin prize wheel")))
			{
				if(S->Station->WheelTurning() || S->Station->TokenBalance()!=0) { Fail(TEXT("Empty wallet could start the wheel")); return; }
				++WheelStep;
			}
			else if(WheelStep==1)
			{
				if (TokenSpot>=UE_ARRAY_COUNT(Sites))
				{
					if(S->Station->TokenBalance()!=5) { Fail(TEXT("Five brass tokens could not be collected in the shop")); return; }
					++WheelStep; break;
				}
				const TCHAR* Mark=Sites[TokenSpot];
				if(!TokenCamera)
				{
					StandAt(M,Mark); LastMark=Mark; TokenCamera=true; Next=Now+.35; return;
				}
				if(S->Prompt().Contains(TEXT("Pick up brass service token")))
				{
					const int32 Before=S->Station->TokenBalance();
					if(!Use(Mark,TEXT("Pick up brass service token"))) return;
					if(S->Station->TokenBalance()!=Before+1 || S->Station->ClubPrompt().Contains(TEXT("Pick up brass service token")))
					{ Fail(TEXT("Token pickup credited twice or remained on the floor")); return; }
				}
				++TokenSpot; TokenCamera=false; return;
			}
			else if(WheelStep==2 && Use(TEXT("PrizeWheel"),TEXT("Spin prize wheel")))
			{
				if(!S->Station->WheelTurning() || S->Station->TokenBalance()!=0) { Fail(TEXT("Wheel did not debit five tokens")); return; }
				S->Use();
				Shot(TEXT("service-club-wheel")); ++WheelStep; Next=Now+.4;
			}
			else if(WheelStep==3 && !S->Station->WheelTurning())
			{
				const FString Result=S->Station->ClubReport();
				if(!Result.Contains(TEXT("spins 1,")) || Result.EndsWith(TEXT(". "))) { Fail(TEXT("Prize was not settled exactly once")); return; }
				SavedWallet=S->Station->TokenBalance(); SavedPins=S->Station->PrizePins();
				const bool bRightAward =
					(Result.EndsWith(TEXT("Ten brass tokens.")) && SavedWallet==10) ||
					(Result.EndsWith(TEXT("Two brass tokens.")) && SavedWallet==2) ||
					(Result.EndsWith(TEXT("No prize this spin.")) && !SavedWallet && !SavedPins && !S->Station->WheelCashCents()) ||
					(Result.EndsWith(TEXT("Roadrunner service pin.")) && SavedPins==1) ||
					(Result.EndsWith(TEXT("Ten dollars credited to the shift till.")) && S->Station->WheelCashCents()==1000);
				if (!bRightAward) { Fail(TEXT("Wheel award disagrees with the wallet, pins or till")); return; }
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified wheel: %s"),*Result);
				++WheelStep;
			}
			break;
		}
		if (Roster && DeliveryStep < 3)
		{
			const TCHAR* Places[] = {TEXT("DeliverySlip"),TEXT("DeliverySlip"),TEXT("Shelf")};
			const TCHAR* Expected[] = {TEXT("Sign the prepaid"),TEXT("Lift signed"),TEXT("Shelve signed")};
			if (Use(Places[DeliveryStep], Expected[DeliveryStep])) ++DeliveryStep;
			if (DeliveryStep == 3 && S->Station->ExtraDutyCents() != 275) { Fail(TEXT("Incorrect crate handling and electrical fees")); return; }
			break;
		}
		if (Hunt && (!S->Station->SensorStoppedContact() || !S->Station->SensorReport().Contains(TEXT("front pad. One contact"))))
		{ Fail(TEXT("Portable alarm did not hold a real approaching hunter on the chosen pad")); return; }
		if (Intervention && !S->Station->EventsReport().Contains(TEXT("clerk signed for")))
		{
			if(Use(TEXT("DeliverySlip"),TEXT("prepaid delivery slip")))
			{
				if(!S->Station->EventsReport().Contains(TEXT("clerk signed for"))) { Fail(TEXT("Could not file the supply manifest")); return; }
				Shot(TEXT("supply-delivery"));
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: physical supply delivery recorded without a till charge"));
			}
			break;
		}
		if (!S->bFuelPaid || S->DispatchLoss || (Hunt && (!SawHunt || !Secured))) { Fail(TEXT("Missing fleet receipt, clearance or delayed hunt")); return; }
		if (S->Station->WorkDone() < 3)
		{
			const TCHAR* Tasks[] = {TEXT("Carton"),TEXT("Shelf"),TEXT("Litter"),TEXT("Bin"),TEXT("Spill")};
			const TCHAR* Labels[] = {TEXT("carton"),TEXT("shelf"),TEXT("cups"),TEXT("bin"),TEXT("oil")};
			if (WorkStep==2 && !S->Station->RetailShelfForTest().IsNone())
			{
				const FName Row=S->Station->RetailShelfForTest();
				static bool CheckedWrongRow=false;
				const int32 Before=S->Station->RetailRemainingForTest();
				const bool bCheck= !CheckedWrongRow;
				const FName Target=bCheck ? (Row==TEXT("ShelfCola") ? FName(TEXT("ShelfBatteries")) : FName(TEXT("ShelfCola"))) : Row;
				if (Use(*Target.ToString(),TEXT("Place")))
				{
					const int32 Expected=bCheck ? Before : Before-1;
					if (S->Station->RetailRemainingForTest()!=Expected || !S->Station->RetailVisibleForTest())
					{ Fail(TEXT("Wrong row changed stock or visible shelf disagrees with carton")); return; }
					CheckedWrongRow=true; LastProgress=Now;
				}
			}
			else if (WorkStep < 5 && Use(Tasks[WorkStep], Labels[WorkStep])) { ++WorkStep; LastProgress = Now; }
		}
		else if (Roster && !bSawMorningRide)
		{
			static double ViewSince = 0.;
			if (ViewSince == 0.)
			{
				StandAt(M, TEXT("MorningRideView"));
				LastMark = TEXT("MorningRideView");
				ViewSince = Now;
				Next = Now + .6;
				return;
			}
			if (S->Station->MorningRideRenderedForTest())
			{
				Shot(TEXT("morning-ride"));
				bSawMorningRide = true;
				Next = Now + .4;
			}
			else if (Now - ViewSince > 5.) Fail(TEXT("Morning driver and sedan did not render together at the road-side pump"));
			return;
		}
		else if (Use(TEXT("MorningRide"),TEXT("Hand over closing sheet")) && Roster) Shot(TEXT("roster-complete"));
		break;
	case Stage::Report:
		if(Pests)
		{
			const FString Receipt=S->Pests->Report();
			if(!Receipt.Contains(ShortSweep ? TEXT("Total $20.00") : TEXT("$25 bonus posted"))
				|| S->Pests->PayCents() < (ShortSweep ? 2000 : 11000))
			{ Fail(TEXT("County receipt missing from the closing shift")); return; }
		}
		if ((Till || Signs || CountyInterview) && S->Station->RetailSalesForTest()==0)
		{ Fail(TEXT("No shopper picked up merchandise from an actual display")); return; }
		if (Till)
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight shop stock: %d items picked up. %s"), S->Station->RetailSalesForTest(),*S->Station->EventsReport());
		if (DinerNight)
		{
			if (PacketsChecked!=2 || PacketsHeld!=1 || !S->bFleetPosted || S->PlateLoss || S->Counter->StockLossCents())
			{ Fail(TEXT("Signed diner shift left an unaudited fleet charge, unpaid map or wrongful service credit")); return; }
			if (DinerStep != 11 || !S->Counter->EndReport().Contains(TEXT("April 10 incident filed")) || S->Counter->EscapedAliens())
			{ Fail(TEXT("Diner refusal failed to reach the closing sheet or admitted the visitor")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: shift two clipping read in person, Mesa grill claim challenged, dated refusal filed"));
		}
		if (CountyInterview)
		{
			const FString Report = S->Counter->EndReport();
			if (!WrongFileChecked || LocalStatement.IsEmpty() || AlienStatement.IsEmpty() || LocalStatement == AlienStatement
				|| !Report.Contains(LocalStatement) || !Report.Contains(AlienStatement) || S->Counter->WrongRefusals() != 0)
			{ Fail(TEXT("Closing sheet lost a local or alien statement, or penalized the wrong-file check")); return; }
			UE_LOG(LogTemp, Display, TEXT("S47 Midnight verified: wrong county file corrected, local served and disputed customer refused with individual statements on closing sheet"));
		}
		if (Duo) { Fail(TEXT("Two-creature probe ended the shift before the clerk escaped the intake")); return; }
		if (WrongCustomer)
		{
			if (!ShotCustomer || S->Counter->IncidentLossCents() != 1500 || S->Counter->AliensStopped() != 0 || S->bPassed || S->bCaught)
			{ Fail(TEXT("Local casualty did not post on a surviving, failed shift")); return; }
			const int32 PreviousSeed = S->Seed;
			if (!Click(TEXT("Retry this shift"))) break;
			if (S->Seed != PreviousSeed || S->Counter->IncidentLossCents() || S->Station->Armed()) { Fail(TEXT("Retry retained the incident or equipment")); return; }
			UE_LOG(LogTemp, Display, TEXT("S47 Midnight PASS: local casualty charged once, failed till and clean retry"));
			Finished = true; FPlatformMisc::RequestExitWithStatus(false, 0); return;
		}
		if (Intervention && (S->Station->Rounds() != 6 || !ScannedGoods || !ShotCustomer || S->Counter->AliensStopped() != 1 || S->Counter->IncidentLossCents() || !S->Station->FleetCaseDelivered() || S->WholesaleNet() != 150))
		{ Fail(TEXT("Alien intervention or wholesale ledger failed")); return; }
		if (Intervention) UE_LOG(LogTemp, Display, TEXT("S47 Midnight verified: physical alien intervention and signed wholesale delivery"));
		if (BuyAlarm && Secured && S->bPassed && S->Station->SensorStoppedContact()) UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: portable floor alarm moved, tripped once and stopped the hunter; clerk survived behind cover"));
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
		for (int32 I = 0; I < 12 && !M->UI->Modal(); ++I)
		{
			if (Pests && S->Pests->OccupiesQueue()) break;
			if ((Injury || Mind || Duo) && S->Stage==Stage::Hunt) break;
			S->Step(.10);
		}
#endif
}
