#include "S47Startup.h"
#include "S47MidnightStaffRoom.h" // STAFF ROOM
#include "S47MidnightShift.h"
#include "S47Audio.h"
#include "S47ThreatNavigation.h"
#include "S47MidnightPoster.h"
#include "S47MidnightPests.h"
#include "S47CaseFieldTest.h"
#include "S47Flow.h"
#include "S47Main.h"
#include "S47Keys.h"
#include "S47Props.h"
#include "S47MidnightCounter.h"
#include "S47Json.h"
#include "S47MidnightPackaging.h"
#include "Components/StaticMeshComponent.h"
#include "S47MidnightReview.h"
#include "S47MidnightTerminal.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "S47MidnightStation.h"
#include "S47MidnightTraffic.h" // PLAY-1208
#include "S47MidnightIsland.h"
#include "S47MidnightCloserLook.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Three.h"
#include "S47ThreatNavigation.h"
#include "S47GasBayDoor.h"
#include "S47Web.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"
#include "S47MidnightLocals40.h" // LOCALS40
#include "UnrealClient.h"
#include "S47GasBayDoor.h"
#include "S47ThreatNavigation.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"

namespace
{
	// Navigation corners in the original shop, through the rear rooms and the forecourt.
	const TArray<FVector2D>& ServiceWaypoints()
	{
		static const TArray<FVector2D> Corners={
			{7984.80,2067.20},{7984.75,2063.38},{7980.44,2063.00},{7982.35,2067.20},{7980.07,2067.20},{7977.96,2067.55},
			{7978.53,2072.0},{7978.1,2073.7},{7977.4,2075.9},{7975.6,2077.5},
			{7975.45,2078.8},{7978.1,2080.6},{7980.0,2076.95},{7980.70,2076.80},{7981.15,2071.55},
			{7981.6,2084.15},{7984.95,2084.15},{7986.6,2080.5},{7986.50,2088.65},
			{7974.44,2084.48},{7972.22,2084.48},{7971.42,2083.93},{7967.82,2083.93},
			{7967.82,2079.08},{7967.82,2077.26},{7967.82,2076.0},{7963.42,2076.00},
			{7971.00,2086.27},{7968.70,2086.27},{7968.70,2080.05}, // STAFF ROOM: round the locker row's north end (s47.look.StaffRoom)
			{7974.30,2067.48},{7971.73,2067.48},{7971.65,2070.57},{7971.65,2067.72},
			{7969.80,2067.72},{7969.80,2070.57},{7974.20,2075.81},{7972.19,2075.81},
			{7970.35,2075.81},{7969.0,2074.20},{7968.15,2074.3},{7966.63,2074.17},
			{7966.55,2076.0},{7963.61,2075.28},{7962.98,2076.28},{7985.9,2067.20}
		};
		return Corners;
	}

	bool StandAt(US47Main* M, FName Mark)
	{
		FVector Stand, Aim;
		if ((!FS47MidnightStation::Anchor(Mark, Stand, Aim) && !FS47MidnightPoster::Anchor(Mark, Stand, Aim))) return false;
		M->Player->Place(Stand.X, Stand.Z, 0.);
		if (Mark.ToString().StartsWith(TEXT("Token"))) Aim.Y = M->Player->GroundAt(Aim.X,Aim.Z,Aim.Y)+.025;
		if (Mark.ToString().StartsWith(TEXT("Order"))) Aim.Y=M->Player->GroundAt(Aim.X,Aim.Z,Stand.Y)+.065;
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
	// STAFF ROOM: -S47MidnightStaffRoomTest (route staff-room); other routes see s47.caliche.StaffRoom at 0 (the room is there to walk round)
	if(S47MidnightStaffRoom::RouteStep(M,Dt,[M](bool bForce) {
		if(!M->Midnight) return false;
		if(bForce && M->Midnight->Stage!=FS47MidnightShift::EStage::Close) M->Midnight->SetStage(FS47MidnightShift::EStage::Close,6*60);
		return M->Midnight->Stage==FS47MidnightShift::EStage::Close; })) return;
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
	static const bool Speech=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightSpeechTest"));
	static int32 SpeechStep=0;
	static const bool Pests=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPestTest"));
	static const bool ShortSweep=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPestTimeout"));
	static const bool DinerNight = FParse::Param(FCommandLine::Get(),TEXT("S47MidnightDinerTest"));
	static int32 DinerStep = 0, DinerTicket = INDEX_NONE;
	static const bool AisleVisitor=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightAisleVisitorTest"));
	static const bool LetPass=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightAisleLetPass"));
	static const bool CopyTest=AisleVisitor || FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCopyTest"));
	static const bool PayCopy=(AisleVisitor && LetPass) || FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCopyPay"));
	static int32 CopyStep=0, CopyTickets=0, CopyNet=0;
	static FString CopyCarbon;
	static const bool Rating=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightShopReviewTest"));
	static int32 ShopAction=0;
	static FString LocalStatement, AlienStatement, DisputedField, ExpectedField;
	static int32 StockReceipts=0, PaidAtRegister=0, WheelStep=0, TokenSpot=0, SavedWallet=0, SavedPins=0, Cleanup=0;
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
	static const bool YardRound=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightYardBinTest"));
	static int32 YardStep=0, YardWallet=0, YardTill=0, YardTicket=0;
	static double YardMetres=0.;
	static FString YardName;
	static const bool OrderFunds=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightOrderFundsTest"));
	static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightOrderLegacyTest"));
	static int LegacyStep=0,LegacySignedFloat=0;
	static bool LegacyOpeningCartonShelved=false;
	static const bool Wholesale=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightOrderWholesaleTest"));
	static const bool OrderCarry=Wholesale || FParse::Param(FCommandLine::Get(),TEXT("S47MidnightOrderCarryTest"));
	static FS47MidnightStockTake ExpectedStock;
	static int WholesaleSales=0,WholesaleUnits=0,WholesaleReturned=0,WholesaleTill=0;
	static int UnsignedTransfer=0;
	static int32 CarryStep=0, ExpectedFloat=0;
	static const bool OrderDelivery=OrderCarry || FParse::Param(FCommandLine::Get(),TEXT("S47MidnightOrderDeliveryTest"));
	static bool EarnForOrder=false;
	static const bool StockCount=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightStockCountTest"));
	static const bool PayrollStock=StockCount && CopyTest;
	static bool StockTripDone=false;
	static const bool Injury = FParse::Param(FCommandLine::Get(),TEXT("S47MidnightInjuryTest"));
	static const bool Listen=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightFootstepTest"));
	static bool LostTracker=false;
	static const bool Brace = FParse::Param(FCommandLine::Get(),TEXT("S47MidnightBraceTest"));
	static const bool Caught = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightCaughtTest"));
	static const bool BuyAlarm = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightHuntTest"));
	static const bool Duo = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightDuoTest"));
	static const bool BackroomHunt=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightBackroomHuntTest"));
	// Loop audit routes (7 Dec): one check per change, each ending on its own PASS line.
	static const bool CopyDepart=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCopyDepartTest")); // G-01, night 1: serves everyone like a hunt route
	static const bool ReturnHunt=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightReturnTest"));     // G-03, night 6 with CopyTest
	static const bool ReliefHunt=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightReliefCopyTest")); // G-07, night 6 with CopyTest
	static const bool RampProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCopyRampTest"));    // G-04, night 9
	static const bool PatienceProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPatienceTest")); // G-08, night 1
	static const bool EchoProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightEchoTest"));        // G-10, night 7
	static const bool MirrorProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightMirrorTest"));    // G-11, night 13
	// Timecard chain routes (7 Dec): each signs, then works or reloads the next card and reads what it carried.
	static const bool ClaimProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightClaimTest"));       // G-02, night 1
	static const bool WatcherProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightWatcherTest"));   // G-05, night 5, card at watcher step 2
	static const bool WatcherAway=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightWatcherAway"));    // G-05 variant: never look at the eyes
	static const bool CarryProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCarryInjuryTest")); // G-06, night 1
	static const bool RetryProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightRetryTest"));       // G-12, night 1
	static const bool EndingProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightEndingTest"));     // G-13, night 15
	static const bool EndingTaken=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightEndingTaken"));   // G-13 variant: a card with too many marks
	// Whole shop (s47.caliche.WholeShop), night 1: snack carton from the stockroom rack, wrong shelf refused, section case, timecard.
	static const bool WholeShopProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightWholeShopTest"));
	// s47.caliche.HideRooms (8 Dec), night 1 hunt: hide in washroom 1, latched (S47MidnightHideLatch) or only shut.
	static const bool HideProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightHideTest"));
	static const bool HideLatch=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightHideLatch"));
	// S5 Restless (s47.caliche.Restless, 8 Dec), night 2: customers left waiting while the clerk stands in the receiving area.
	static const bool RestlessProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightRestlessTest"));
	// Review 8 Dec: the game runs with HideRooms at 1, the older hunt routes hold it at 0. This flag keeps it at 1 for any route,
	// so the hunt routes can also be run against the default hunter (backroom-hunt-hide-on, footsteps-hide-on, brace-hide-on).
	static const bool HideOn=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightHideOn"));
	// S2 GORE (s47.caliche.Gore, round 3): night 1 hunt, blood at the till, two strikes, the trail, half mopped, the closing line.
	static const bool GoreProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightGoreTest"));
	// D319: keeps s47.caliche.Gore at 1 for any route (transform-gore: the skin moment sprays through S2).
	static const bool GoreOn=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightGoreOn"));
	// DEATHANIM (s47.caliche.DeathAnims), night 1 seed 47: the first driver at the till is shot, falls and lies; the tall clerk flinches.
	static const bool DeathAnimProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightDeathAnimTest"));
	// BINPILE (s47.caliche.BinPile), with the gore route and CarryBodies: five bodies thrown into the yard bin pile up, then the card, the
	// next night and the truck morning (S47MidnightBinPile::ProbeForTest).
	static const bool BinPileProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightBinPileTest"));
	// S4 TRAFFIC (s47.caliche.Traffic, round 3), night 1 seed 47: the clean route with the customers arriving by car.
	static const bool TrafficProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTrafficTest"));
	// D320 night-all (night 5, seed 47): TrueForm, Gore, Traffic, Restless, Glimpses, Odd, PLAY-1208's eight, DeathAnims and Locals40 all
	// at 1 (and the whole shop), the ordinary clean-night driver to the closing sheet. Proves a normal night as it ships completes without a stall.
	static const bool NightAllProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightNightAllTest"));
	// LOCALS40 (s47.caliche.Locals40), night 1 seed 47: the clean night with forty locals, dressed figures and county photos taken in the game.
	static const bool Locals40Proof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightLocals40Test"));
	// PLAY-1208 (Tom after d319), night 1 seed 47: back doors from both sides and a section carton set down and picked up at every
	// section (s47.caliche.EasyUse and s47.caliche.WholeShop at 1).
	static const bool EasyUseProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightEasyUseTest"));
	// PLAY-1208 (s47.caliche.IslandWalk), night 1 seed 47: the clerk walks over the pump island between the pumps, a pump still
	// blocks, and stopping the night gives the town its island block back.
	static const bool IslandProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightIslandTest"));
	static const bool D330Proof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightD330Test"));
	static int32 ChainStep=0;
	static double ChainSince=0.;
	static TArray<FString> ChainClaims;
	static int32 ChainServed=0;
	static const bool Hunt = BackroomHunt || HideProof || GoreProof || Listen || Brace || Injury || Caught || Mind || Duo || CopyDepart || FParse::Param(FCommandLine::Get(), TEXT("S47MidnightHuntTest"));
	auto Fail = [&](const FString& Detail) {
		UE_LOG(LogTemp, Error, TEXT("S47 Midnight FAIL: %s (stage %d, work %d, checkout step %d)"), *Detail, LastStage, WorkStep, ActionStep);
		Finished = true; FPlatformMisc::RequestExitWithStatus(false, 1);
	};
	if (Finished || !M || !M->Flow || !M->UI) return;
	const double Now = FPlatformTime::Seconds();
	// S4 TRAFFIC: the cars take their time (review 8 Dec: the comment had swallowed this check's body, so no route could time out)
	if (Now - Started > (NightAllProof ? 900. : TrafficProof ? 600. : (OrderDelivery || Legacy) ? 420. : 360.) || Now - LastProgress > 90.) { Fail(TEXT("Timed out awaiting next playable interaction")); return; }
	// Included inside S47MidnightTest::Step. The normal title action supplies the session.
	// Drive the walker's usual movement axes and the controller's bound Use and Fire inputs.
	// S1 TrueForm (-S47MidnightTransformTest, night 5): from the first driver waiting at the till the station's probe plays the turn.
	static const bool TransformProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTransformTest"));
	static bool bTurnProbe=false;
	if(TransformProof && Entered && M->Midnight && M->Midnight->Station)
	{
		if(!bTurnProbe && M->Midnight->Station->AtCounter()) bTurnProbe=true;
		if(bTurnProbe)
		{
			if(M->UI->Modal()) M->UI->Close();
			M->Midnight->Station->ProbeTurnForTest();
			return;
		}
	}
	// DEATHANIM (-S47MidnightDeathAnimTest, night 1): from the first driver at the till after the first ticket closed (the pistol's seal)
	// the station's probe shoots, watches the fall and the flinch.
	static bool bDeathProbe=false;
	if(DeathAnimProof && Entered && M->Midnight && M->Midnight->Station)
	{
		// D320 run 1: the probe took the first driver and pressed at the tray, but on night 1 the pistol stays sealed until the first
		// ticket closes (FS47MidnightShift::Use, "The first customer's receipt releases the station pistol."); the harness serves the
		// first customer as a clerk would, and the probe takes the next driver at the till.
		if(!bDeathProbe && M->Midnight->Station->AtCounter() && M->Midnight->Counter && M->Midnight->Counter->Completed()>0) bDeathProbe=true;
		if(bDeathProbe)
		{
			LastProgress=Now;
			if(M->UI->Modal()) M->UI->Close();
			M->Midnight->Station->ProbeDeathAnimForTest();
			return;
		}
	}
	// S6 Glimpses (-S47MidnightGlimpseTest, nights 1, 4, 6, 9; -S47MidnightGlimpseKind=<id>): from the first driver at the till the probe
	// forces the night's glimpse, looks at it as the clerk would, and starts the hunt where it was seen.
	static const bool GlimpseProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightGlimpseTest"));
	static bool bGlimpseProbe=false;
	if(GlimpseProof && Entered && M->Midnight && M->Midnight->Station)
	{
		if(!bGlimpseProbe && M->Midnight->Station->AtCounter()) bGlimpseProbe=true;
		if(bGlimpseProbe)
		{
			LastProgress=Now;
			if(M->UI->Modal()) M->UI->Close();
			M->Midnight->Station->ProbeGlimpseForTest();
			return;
		}
	}
	// S3 Odd (-S47MidnightOddTest, seed 47; night 3 the small one in the shirt, 5 the singer, 9 the hairy one): from the first driver at
	// the till the probe forces the night's guest, meets it as the clerk would and reads back the consequence.
	static const bool OddProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightOddTest"));
	static bool bOddProbe=false;
	if(OddProof && Entered && M->Midnight && M->Midnight->Station)
	{
		if(!bOddProbe && M->Midnight->Station->AtCounter()) bOddProbe=true;
		if(bOddProbe)
		{
			LastProgress=Now;
			if(M->UI->Modal()) M->UI->Close();
			M->Midnight->Station->ProbeOddForTest();
			return;
		}
	}
	if(Entered && M->Midnight && M->Midnight->Counter->Completed()>0 && FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTallClerkTest")))
	{
		const auto Shift=M->Midnight;
		if(!Shift || !Shift->Station) { Fail(TEXT("No station for generator visit")); return; }
		static const int32 OpeningTill=Shift->NetTill(), Sales=Shift->Counter->SalesCents(), OpeningDuty=Shift->Station->ExtraDutyCents();
		// G-13 night 14 (S47MidnightStaffMarkTest): the same visit behind the counter, where provoking it is the audit's staff mark.
		const int32 TallNight=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightStaffMarkTest")) ? 14 : 3;
		// From roster night 7 the breaker reset the probe performs posts $1.25 extra duty (ExtraDutyCents), so the till
		// rises by exactly that on night 14. It is not a receipt: hold everything else in the till unchanged.
		const int32 Duty=Shift->Station->ExtraDutyCents()-OpeningDuty;
		const bool DutyOk=Duty==0 || (Duty==125 && TallNight>=7 && !Shift->Station->ShopPowerOut());
		if(Shift->Night!=TallNight || Shift->Seed!=47 || Shift->Counter->Completed()!=1 || Shift->Counter->SalesCents()!=Sales
			|| !DutyOk || Shift->NetTill()-Duty!=OpeningTill)
			{ Fail(FString::Printf(TEXT("Tall-clerk fixture needs shift %d, seed 47 and an unchanged single receipt"),TallNight)); return; }
		if(M->UI->Modal()) M->UI->Close();
		Shift->Station->ProbeTallClerkForTest(FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTallProvoke")));
		return;
	}
	if(Entered && FParse::Param(FCommandLine::Get(),TEXT("S47MidnightRoomLightsTest")))
	{
		auto S=M->Midnight;
		if(!S || !M->Player) { Fail(TEXT("Room-light proof requires the player")); return; }
		if(S->Stage==Stage::Timecard) { FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Clock in")); return; }
		static const TCHAR* Rooms[]={TEXT("LightShop"),TEXT("LightWorkshop"),TEXT("LightHall"),TEXT("LightStock"),
			TEXT("LightParts"),TEXT("LightJanitor"),TEXT("LightWC1"),TEXT("LightWC2")};
		static int32 Room=0, Action=0, Misses=0;
		static double Retry=0.;
		if(Now<Retry) return;
		Retry=Now+FMath::Max(.45,S47Keys::UseDebounce()+.18);
		const auto AdvanceRoom=[&] {
			Action=0;
			if(++Room!=UE_ARRAY_COUNT(Rooms)) return;
			if(Misses>0) { Fail(FString::Printf(TEXT("%d room light checks failed"),Misses)); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: eight physical light switches operated from a fresh timecard"));
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
		};
		const auto Face=[&](int32 I,bool On)
		{
			const FName Mark(Rooms[I]);
			if(LastMark!=Mark)
			{
				if(!StandAt(M,Mark)) Fail(FString::Printf(TEXT("Missing switch anchor %s"),Rooms[I]));
				LastMark=Mark;
				return false; // The walker's camera applies yaw and pitch on the next frame.
			}
			const FString Focus=S->Prompt();
			if(Focus.Contains(On?TEXT("Switch room lights off"):TEXT("Switch room lights on"))) return true;
			const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
			FHitResult Hit;
			FS47MidnightStation::VisibleSurface(M,Eye,Eye+Forward*175.,Hit,true);
			UE_LOG(LogTemp,Error,TEXT("Caliche light check: %s expected switch %s, focus '%s', visible '%s' at %.0f cm"),Rooms[I],On?TEXT("on"):TEXT("off"),*Focus,*GetNameSafe(Hit.GetComponent()),Hit.Distance);
			++Misses;
			AdvanceRoom();
			return false;
		};
		if(Action==0)
		{
			if(!Face(Room,true)) return;
			S->Use(); ++Action;
		}
		else if(Action==1)
		{
			if(!Face((Room+1)%UE_ARRAY_COUNT(Rooms),true)) return;
			++Action;
		}
		else if(Action==2)
		{
			if(!Face(Room,false)) return;
			S->Station->MirrorPower(false);
			if(!S->Station->ShopPowerOut() || !Face(Room,false)) { Fail(TEXT("Room switch lost its position at the breaker")); return; }
			S->Station->MirrorPower(true);
			if(S->Station->ShopPowerOut() || !Face(Room,false)) { Fail(TEXT("Room switch lost its position when power returned")); return; }
			S->Use(); ++Action;
		}
		else if(Face(Room,true))
		{
			UE_LOG(LogTemp,Display,TEXT("Caliche lights: %s switches independently and survives breaker cycle"),Rooms[Room]);
			AdvanceRoom();
		}
		return;
	}
	if(Entered && D330Proof && !BackAtTitle)
	{
		auto S=M->Midnight;
		if(!S || !S->Station || !M->Player) { Fail(TEXT("D330 proof requires the station and player")); return; }
		if(S->Stage==Stage::Timecard) { LastProgress=Now; FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Clock in")); return; }
		static int32 Phase=0;
		static int32 BeforeCash=0;
		if(Phase==0)
		{
			if(!S->Station->DeskRadioOn() || !S->Station->UpgradesOn() || !S->Station->UvTellsOn()) { Fail(TEXT("D330 CVars must be active")); return; }
			if(!S->Station->RadioLitForTest() || S->Station->RadioStationForTest()!=TEXT("caliche"))
			{ Fail(FString::Printf(TEXT("Desk radio did not start on 1420 AM caliche (on=%d st=%s)"),S->Station->RadioLitForTest(),*S->Station->RadioStationForTest())); return; }
			if(!StandAt(M,TEXT("DeskRadio"))) { Fail(TEXT("Missing DeskRadio anchor")); return; }
			Phase=1; LastProgress=Now; return;
		}
		if(Phase==1)
		{
			if(!S->Prompt().Contains(TEXT("Tune counter AM radio")))
			{ Fail(FString::Printf(TEXT("Expected DeskRadio focus prompt, got '%s'"),*S->Prompt())); return; }
			if(!S->Station->CycleRadioForTest() || S->Station->RadioStationForTest()!=TEXT("roswell") || !S->Station->RadioLitForTest())
			{ Fail(TEXT("DeskRadio did not cycle to 1230 AM roswell")); return; }
			if(!S->Station->CycleRadioForTest() || S->Station->RadioStationForTest()!=TEXT("far") || !S->Station->RadioLitForTest())
			{ Fail(TEXT("DeskRadio did not cycle to 1090 AM far")); return; }
			if(!S->Station->CycleRadioForTest() || S->Station->RadioLitForTest())
			{ Fail(TEXT("DeskRadio did not cycle off after 1090 AM")); return; }
			if(!S->Station->CycleRadioForTest() || S->Station->RadioStationForTest()!=TEXT("caliche") || !S->Station->RadioLitForTest())
			{ Fail(TEXT("DeskRadio did not cycle back to 1420 AM caliche")); return; }
			if(!FS47MidnightStation::RadioDuckedForState(true,false) || !FS47MidnightStation::RadioDuckedForState(false,true) || FS47MidnightStation::RadioDuckedForState(false,false))
			{ Fail(TEXT("DeskRadio ducking state check failed")); return; }
			if(!S->Station->InspectUvClueForTest(0) || S->Station->UvCluesFoundCount()!=1 || S->Station->UvBonusForTest()!=50)
			{ Fail(TEXT("UV phosphor clue inspection or bonus credit failed")); return; }
			const FString UvLine=S->Station->UvReport();
			if(!UvLine.Contains(TEXT("1/3")) || !UvLine.Contains(TEXT("+50 cents")))
			{ Fail(FString::Printf(TEXT("Expected UV report to contain 1/3 and +50 cents, got '%s'"),*UvLine)); return; }
			S->Station->SetPatronIsCopy(true);
			BeforeCash=S->BuyingCash();
			if(BeforeCash<400) { Fail(FString::Printf(TEXT("D330 route expects >= $4.00 buying cash, got %d"),BeforeCash)); return; }
			if(S->BuyShopUpgrade(-1) || S->BuyShopUpgrade(4))
			{ Fail(TEXT("Out-of-range BuyShopUpgrade bit unexpectedly succeeded")); return; }
			if(!S->BuyShopUpgrade(0)) { Fail(TEXT("BuyShopUpgrade(0) failed")); return; }
			if(S->BuyShopUpgrade(0)) { Fail(TEXT("Duplicate BuyShopUpgrade(0) unexpectedly succeeded")); return; }
			if(S->BuyingCash()!=BeforeCash-400 || S->Station->ShopUpgrades()!=1 || S->Station->MaxRounds()!=8 || FS47MidnightStation::BraceBlowLimit(true)!=3)
			{ Fail(TEXT("ShopUpgrade effect or cash deduction mismatch")); return; }
			if(!S->WriteProgress(S->Night+1)) { Fail(TEXT("Failed to sign D330 timecard")); return; }
			FString CardJson;
			if(!FFileHelper::LoadFileToString(CardJson,*S->ProfileFile()) || !CardJson.Contains(TEXT("\"shopUpgrades\":1")))
			{ Fail(TEXT("Signed timecard did not persist shopUpgrades bitmask")); return; }
			Phase=2; LastProgress=Now; BackAtTitle=true; M->Flow->ToTitle();
			return;
		}
	}
	if (Entered && FParse::Param(FCommandLine::Get(),TEXT("S47MidnightRoomsTest")))
	{
		auto Shift = M->Midnight;
		auto* W = M->Player.Get();
		if (!Shift || !W) { Fail(TEXT("Lost the clerk during the service-room trip")); return; }
		auto* PC = Cast<APlayerController>(W->GetController());
		if (!PC) { Fail(TEXT("No player controller")); return; }

		enum class EStop { Clock, CounterView, Bay, PartsDoor, RearStairs, StockToShop, PublicDoor, Hall, Blocked, EastDoor, EastRoom, Lift, Throw, Recover, LiftAgain, Drop,
			LeaveEast, ShutEast, WestDoor, WestRoom, WestRoll, LeaveWest, StaffDoor, GoodsDoor, GoodsExit, Outside, Front, Home, Bag, Pay, Receipt };
		static EStop Stop=EStop::Clock;
		static int32 Leg=0, Slot=0, FirstBag=0, Total=0, OpeningRounds=0, OpeningTokens=0;
		static bool HadSidearm=false;
		static bool Pressed=false, TriedBlocked=false;
		static FKey Down;
		static double PauseUntil=0., PressAt=0., PressWall=0., ProgressAt=Now, LastTrace=0.;
		static FVector2D LastHere, PlannedFor;
		static TArray<FVector2D> Nodes;
		static TWeakObjectPtr<UPrimitiveComponent> First, Other;
		static FVector ThrownFrom, DroppedFrom, OtherAt;
		const FVector2D Here(W->Pos.X,W->Pos.Z);
		if (Down.IsValid()) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(Down,IE_Released,0.)); Down=FKey(); }
		if (Now < PauseUntil) return;
		if (Now-LastTrace>5.) {
			LastTrace=Now;
			UE_LOG(LogTemp,Display,TEXT("Caliche rooms probe: stop %d leg %d at %.2f/%.2f floor %.3f, focus '%s'"),int32(Stop),Leg,Here.X,Here.Y,W->FloorY,*Shift->Prompt());
		}
		const auto Halt=[&] { W->TestMove.Reset(); W->bTestRun=false; };
		if (Now-ProgressAt>14.) {
			Halt(); Fail(FString::Printf(TEXT("Room route stalled at %d.%d, %.2f/%.2f, focus '%s'"),int32(Stop),Leg,Here.X,Here.Y,*Shift->Prompt())); return;
		}
		const auto NextStop=[&](EStop To) { Halt(); Stop=To; Leg=0; Pressed=false; Nodes.Reset(); PlannedFor=FVector2D::ZeroVector; LastHere=Here; ProgressAt=Now; LastProgress=Now; };
		const auto AimUE=[&](FVector At) {
			const FVector D=S47Three::ToThree(At)-FVector(Here.X,W->FloorY+W->Eye,Here.Y);
			W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
			return FVector::DotProduct((At-W->EyeUE()).GetSafeNormal(),W->ForwardUE())>.9995;
		};
		const auto Snap=[&](const TCHAR* Name) {
			if (ShotDir.StartsWith(TEXT("/tmp/")) || ShotDir.StartsWith(FPlatformProcess::UserDir()))
				FScreenshotRequest::RequestScreenshot(ShotDir / (FString(Name)+TEXT(".png")),true,false);
			PauseUntil=Now+.35;
		};
		const auto Key=[&](FKey K) {
			const double Wall=FPlatformTime::Seconds();
			if (!K.IsValid() || Now-PressAt < FMath::Max(.4,S47Keys::UseDebounce()+.09)
				|| Wall-PressWall < FMath::Max(.4,S47Keys::UseDebounce()+.09)) return false;
			Down=K; PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.)); PressAt=Now; PressWall=Wall;
			return true;
		};
		const auto Use=[&]() {
			for (const auto& K:S47Keys::KeysOf(TEXT("use"))) if (!K.IsGamepadKey()) return Key(K);
			Fail(TEXT("No bound Use key")); return false;
		};
		const auto Walk=[&](const FVector2D& Goal,bool Plan=false) {
			if (FVector2D::Distance(Here,Goal)<.075) { Halt(); Nodes.Reset(); return true; }
			if (FVector2D::Distance(Here,LastHere)>.08) { LastHere=Here; ProgressAt=Now; LastProgress=Now; }
			if (Now-ProgressAt>6.) {
				const FVector2D Ahead=Here+(Goal-Here).GetSafeNormal()*.10;
				const auto Near=[&](const FS47Rect& R,const FVector2D& P) {
					return R.MinX<=P.X+W->Radius && R.MaxX>=P.X-W->Radius && R.MinZ<=P.Y+W->Radius && R.MaxZ>=P.Y-W->Radius;
				};
				for(const auto& R:M->Web->Colliders())
					if(R.bEnabled && (Near(R,Ahead) || Near(R,Goal)))
						UE_LOG(LogTemp,Display,TEXT("Caliche room contact %s at x %.3f..%.3f z %.3f..%.3f"),*R.Id,R.MinX,R.MaxX,R.MinZ,R.MaxZ);
				Halt(); Fail(FString::Printf(TEXT("Walker blocked on service route %d.%d: %.2f/%.2f toward %.2f/%.2f"),int32(Stop),Leg,Here.X,Here.Y,Goal.X,Goal.Y));
				return false;
			}
			if (!Goal.Equals(PlannedFor,.02)) { Nodes.Reset(); PlannedFor=Goal; }
			if (Plan && Nodes.IsEmpty()) {
				TArray<FS47Rect> Walls;
				for (const auto& B:M->Web->Colliders())
					if (B.bEnabled && B.MaxX>7957. && B.MinX<8002. && B.MaxZ>2050. && B.MinZ<2101.) Walls.Add(B);
				const auto& Seeds=ServiceWaypoints();
				Nodes=FS47ThreatNavigation::FindPath(Here,Goal,Seeds,Walls,W->Radius+.002,[&](const FVector2D& A,const FVector2D& B){
					const int N=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(A,B)/.18));
					for (int I=0;I<=N;++I) {const FVector2D P=FMath::Lerp(A,B,double(I)/N); if(!W->Walkable(P.X,P.Y)) return false;}
					return true;
				});
				if(Nodes.IsEmpty()) { Halt(); return false; }
			}
			while(Nodes.Num()>1 && FVector2D::Distance(Here,Nodes[0])<.07) Nodes.RemoveAt(0,1,EAllowShrinking::No);
			const FVector2D D=(Nodes.IsEmpty()?Goal:Nodes[0])-Here;
			W->Yaw=FMath::Atan2(-D.X,-D.Y); W->Pitch=-.08; W->bTestRun=false;
			W->TestMove=FVector2D(0.,-FMath::Clamp(D.Size()/(FMath::Max(Dt,.012)*W->Speed),.10,1.));
			return false;
		};
		const auto Anchor=[&](const TCHAR* Name,FVector& Stand,FVector& Aim) {
			if(FS47MidnightStation::Anchor(FName(Name),Stand,Aim)) return true;
			Fail(FString(TEXT("Missing service-room anchor "))+Name); return false;
		};
		const auto AtMark=[&](const TCHAR* Name) {
			FVector Stand,Aim; if(!Anchor(Name,Stand,Aim)) return false;
			return Walk({Stand.X,Stand.Z},true) && AimUE(S47Three::ToUE(Aim));
		};
		const auto Wait=[&](const TCHAR* Why) {
			if(Now-ProgressAt>10.) { Halt(); Fail(FString::Printf(TEXT("Room route %d: %s; focus '%s'"),int32(Stop),Why,*Shift->Prompt())); }
		};
		const auto Door=[&](const TCHAR* Mark,bool Open,EStop After) {
			if(!AtMark(Mark)) return;
			const FString Prompt=Shift->Prompt();
			if(Prompt.Contains(Open?TEXT("close"):TEXT("open"))) { NextStop(After); PauseUntil=Now+.8; return; }
			if((!Pressed || Now-PressAt>1.5) && Prompt.Contains(Open?TEXT("open"):TEXT("close")) && Use()) Pressed=true;
			Wait(TEXT("WC latch failed to change its actual prompt"));
		};
		const auto FaceRoll=[&](int32 Index) {
			const auto* Part=Shift->Station->PaperForTest(Index);
			if(!IsValid(Part)) { Fail(TEXT("Washroom paper mesh not registered")); return false; }
			return AimUE(Part->GetComponentLocation());
		};
		UPrimitiveComponent* Target=nullptr;
		switch(Stop) {
		case EStop::Clock:
			if(Shift->Stage!=Stage::Timecard) {
				if(Shift->Night!=1 || Shift->Counter->Completed()!=0) { Fail(TEXT("Rooms route requires fresh shift one")); return; }
				First=Shift->Station->PaperForTest(0); Other=Shift->Station->PaperForTest(1);
				if(!First.IsValid() || !Other.IsValid() || First==Other || !First->IsRegistered() || !Other->IsRegistered()) { Fail(TEXT("Two distinct rendered rolls needed")); return; }
				OtherAt=Other->GetComponentLocation();
				OpeningRounds=Shift->Station->Rounds(); OpeningTokens=Shift->Station->TokenBalance(); HadSidearm=Shift->Station->HasSidearm();
				NextStop(EStop::CounterView); break;
			}
			FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Clock in")); break;
		case EStop::CounterView:
			if(!Walk({7980.38,2071.25},true) || !AimUE(S47Three::ToUE(7982.15,6.50,2069.13))) break;
			Snap(TEXT("rooms-original-counter")); NextStop(EStop::Bay); break;
		case EStop::Bay:
			if(!Walk({7978.60,2083.90},true)) break;
			if(!AimUE(S47Three::ToUE(7976.5,6.85,2082.0))) break;
			Snap(TEXT("rooms-workshop")); NextStop(EStop::PartsDoor); break;
		case EStop::PartsDoor:
			Door(TEXT("BackPartsDoor"),true,EStop::RearStairs); break;
		case EStop::RearStairs: {
			// STAFF ROOM: round the north end of the locker row (s47.look.StaffRoom) to the stair head; with the look off the same legs are clear.
			const FVector2D Path[]={{7971.40,2084.48},{7971.00,2086.27},{7968.70,2086.27},{7968.70,2080.05},{7967.82,2079.08},{7967.82,2077.20},{7971.40,2075.81}};
			if(Leg<UE_ARRAY_COUNT(Path)) {
				if(Walk(Path[Leg],true)) {
					if(Leg==4 && FMath::Abs(W->FloorY-6.158)>.21) { Fail(TEXT("Parts room is not at workshop level")); return; }
					if(Leg==5 && FMath::Abs(W->FloorY-5.446)>.21) { Fail(TEXT("The rear stairs do not reach the stockroom floor")); return; }
					++Leg;
				}
				break;
			}
			Snap(TEXT("rooms-backstock-from-workshop")); NextStop(EStop::StockToShop); break; }
		case EStop::StockToShop: {
			if(Shift->Station->WashroomDoors() & (1<<2)) {
				if(Walk({7974.34,2075.81})) NextStop(EStop::PublicDoor);
				break;
			}
			if(!AimUE(S47Three::ToUE(7973.01,6.516,2075.81))) break;
			if((!Pressed || Now-PressAt>1.5) && Shift->Prompt().Contains(TEXT("Open stockroom door")) && Use()) Pressed=true;
			Wait(TEXT("Stockroom door did not open from the rear")); break; }
		case EStop::PublicDoor: {
			const FVector2D Aisle[]={{7974.64,2075.81},{7974.64,2067.48}};
			if(Leg<UE_ARRAY_COUNT(Aisle)) { if(Walk(Aisle[Leg])) ++Leg; break; }
			if(Shift->Station->WashroomDoors() & (1<<3)) {
				if(Walk({7971.70,2067.48})) NextStop(EStop::Hall);
				break;
			}
			if(!Walk({7974.04,2067.48})) break;
			if(!AimUE(S47Three::ToUE(7973.01,6.516,2067.48))) break;
			if((!Pressed || Now-PressAt>1.5) && Shift->Prompt().Contains(TEXT("Open restroom hall door")) && Use()) Pressed=true;
			Wait(TEXT("Could not open the interior WC hall")); break; }

		case EStop::Hall:
			if(!Walk({7971.70,2069.08},true) || !AimUE(S47Three::ToUE(7970.61,6.62,2069.08))) break;
			if(FMath::Abs(W->FloorY-5.446)>.25) { Fail(TEXT("Missed washroom corridor at sales-floor height")); return; }
			Snap(TEXT("rooms-public-hall")); NextStop(EStop::Blocked); break;
		case EStop::Blocked: {
			const FVector R=S47Three::ToThree(First->GetComponentLocation());
			// Observe the first roll across the cubicle wall from the adjacent ground.
			if(!Walk({7970.98,R.Z},true) || !FaceRoll(0)) break;
			const FVector Eye=W->EyeUE(), End=First->GetComponentLocation();
			FHitResult Hit;
			if(FVector::Distance(Eye,End)>230. || !FS47MidnightStation::VisibleSurface(M,Eye,End,Hit,true) || Hit.Distance+5.>=FVector::Distance(Eye,End)) {
				Fail(TEXT("Obstruction control did not aim through a real surface within normal pickup range")); return;
			}
			if(Shift->Prompt(&Target).Contains(TEXT("Pick up paper")) || Target==First.Get() || !Shift->Station->HandsFreeForCarrier()) {
				Fail(TEXT("Paper was reachable through a closed wall")); return;
			}
			if (!TriedBlocked) { if(Use()) { TriedBlocked=true; PauseUntil=Now+.45; } break; }
			if(!Shift->Station->HandsFreeForCarrier() || M->UI->Modal()) { Fail(TEXT("Through-wall Use triggered an interaction")); return; }
			UE_LOG(LogTemp,Display,TEXT("Caliche rooms: wall %s stops roll at %.0f cm of %.0f cm"),*GetNameSafe(Hit.GetComponent()),Hit.Distance,FVector::Distance(Eye,End));
			NextStop(EStop::EastDoor); break; }
		case EStop::EastDoor:
			Door(TEXT("BackDoor1"),true,EStop::EastRoom); break;
		case EStop::EastRoom:
			if(Walk({7969.80,2067.72},true)) NextStop(EStop::Lift);
			break;
		case EStop::Lift:
			if(!AtMark(TEXT("BackPaper1")) || !FaceRoll(0)) break;
			if(Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) && Target==First.Get() && Use()) {
				NextStop(EStop::Throw); PauseUntil=Now+.5; }
			else Wait(TEXT("East roll could not be picked up")); break;
		case EStop::Throw:
			if(Shift->Station->HandsFreeForCarrier() || !Shift->Prompt().StartsWith(TEXT("Set down paper"))) { Fail(TEXT("Paper did not enter the clerk's hands")); return; }
			if(!AimUE(S47Three::ToUE(W->Pos.X,W->FloorY+.10,W->Pos.Z+.55))) break;
			if(!Leg) { Snap(TEXT("rooms-east-holding")); ++Leg; break; }
			if(Key(EKeys::LeftMouseButton)) { ThrownFrom=First->GetComponentLocation(); NextStop(EStop::Recover); PauseUntil=Now+.85; }
			break;
		case EStop::Recover:
			if(!Shift->Station->HandsFreeForCarrier() || FVector::Dist(ThrownFrom,First->GetComponentLocation())<35. || !Other->GetComponentLocation().Equals(OtherAt,.2)) {
				Fail(TEXT("Primary fire failed to throw just the held roll")); return;
			}
			if(!FaceRoll(0)) break;
			if(Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) && Target==First.Get()) {
				Snap(TEXT("rooms-east-thrown")); NextStop(EStop::LiftAgain);
			} else Wait(TEXT("Thrown roll never became reachable")); break;
		case EStop::LiftAgain:
			if(!FaceRoll(0)) break;
			if(Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) && Target==First.Get() && Use()) { NextStop(EStop::Drop); PauseUntil=Now+.3; }
			else Wait(TEXT("Could not recover the same thrown object")); break;
		case EStop::Drop:
			if(!Leg) {
				if(!Shift->Prompt().StartsWith(TEXT("Set down paper")) || Shift->Station->HandsFreeForCarrier()) { Fail(TEXT("Recovered roll did not enter the hand")); return; }
				DroppedFrom=First->GetComponentLocation();
				if(Use()) { ++Leg; PauseUntil=Now+1.; } break;
			}
			if(!First.IsValid()) { Fail(TEXT("Recovered roll disappeared after set-down")); return; }
			if(!Shift->Station->HandsFreeForCarrier() && Shift->Prompt().StartsWith(TEXT("Set down paper"))) {
				if(Now-PressAt>1.5 && Use()) PauseUntil=Now+1.;
				break;
			}
			{
				const FVector OnGround=First->GetComponentLocation();
				AimUE(OnGround); // The normal camera can reach the roll at our feet without centering its pivot exactly.
				if(!Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) || Target!=First.Get()) break;
				const FVector P=S47Three::ToThree(OnGround);
				const double Floor=W->GroundAt(P.X,P.Z,W->FloorY);
				if(!Shift->Station->HandsFreeForCarrier() || OnGround.Z>=DroppedFrom.Z-5. || FMath::Abs(P.Y-Floor-.06)>.035) {
					Fail(TEXT("Set-down roll did not fall and settle on the WC floor")); return;
				}
			}
			NextStop(EStop::LeaveEast); break;
		case EStop::LeaveEast:
			if(!Leg) { if(Walk({7969.80,2067.72},true)) ++Leg; break; }
			if(Walk({7971.65,2067.72},true)) NextStop(EStop::ShutEast);
			break;
		case EStop::ShutEast:
			Door(TEXT("BackDoor1"),false,EStop::WestDoor); break;
		case EStop::WestDoor:
			Door(TEXT("BackDoor2"),true,EStop::WestRoom); break;
		case EStop::WestRoom:
			if(Walk({7969.80,2070.57},true)) NextStop(EStop::WestRoll);
			break;
		case EStop::WestRoll:
			if(!AtMark(TEXT("BackPaper2")) || !FaceRoll(1)) break;
			if(Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) && Target==Other.Get() && Other->GetComponentLocation().Equals(OtherAt,.2)) {
				Snap(TEXT("rooms-west-roll")); NextStop(EStop::LeaveWest);
			} else Wait(TEXT("West WC has no separately targetable roll"));
			break;
		case EStop::LeaveWest:
			if(!Leg) { if(Walk({7969.80,2070.57},true)) ++Leg; break; }
			if(Walk({7971.65,2070.57},true)) NextStop(EStop::StaffDoor);
			break;
		case EStop::StaffDoor:
			Door(TEXT("BackStaffDoor"),true,EStop::GoodsDoor); break;
		case EStop::GoodsDoor:
			if(!Leg)
			{
				if(!AtMark(TEXT("BackStockCola"))) break;
				Snap(TEXT("rooms-stockroom")); ++Leg; break;
			}
			if(Leg==1)
			{
				if(!Walk({7968.80,2076.00},true) || !AimUE(S47Three::ToUE(7965.67,7.73,2076.00))) break;
				Snap(TEXT("rooms-inside-receiving-exit")); ++Leg; break;
			}
			Door(TEXT("BackGoodsDoor"),true,EStop::GoodsExit); break;
		case EStop::GoodsExit: {
			const FVector2D Path[]={{7966.65,2076.0},{7963.42,2076.0}};
			if(Leg<UE_ARRAY_COUNT(Path)) { if(Walk(Path[Leg])) ++Leg; break; }
			if(!AimUE(S47Three::ToUE(7965.67,6.516,2076.0))) break;
			Snap(TEXT("rooms-goods-exit")); NextStop(EStop::Outside); break; }
		case EStop::Outside: {
			// Return through receiving and the new interior door with no outdoor detour.
			const FVector2D Path[]={{7966.65,2076.0},{7972.17,2075.81},{7974.34,2075.81}};
			if(Walk(Path[Leg],true) && ++Leg==UE_ARRAY_COUNT(Path)) NextStop(EStop::Home);
			break; }
		case EStop::Front: NextStop(EStop::Home); break;
		case EStop::Home:
			if(AtMark(TEXT("Merchandise")) && Shift->Station->AtCounter()) NextStop(EStop::Bag);
			break;
		case EStop::Bag: {
			const TCHAR* Marks[]={TEXT("Merchandise"),TEXT("Merchandise2"),TEXT("Merchandise3")};
			if(Pressed) {
				if(Shift->Counter->BaggedCount()!=FirstBag+1) { Wait(TEXT("Belt item not bagged")); break; }
				if(++Slot>=Shift->Counter->BasketSize()) { Total=Shift->Counter->Subtotal(); NextStop(EStop::Pay); break; }
				Pressed=false;
			}
			if(!AtMark(Marks[Slot])) break;
			if(Shift->Prompt().StartsWith(TEXT("Scan and bag")) && Use()) { FirstBag=Shift->Counter->BaggedCount(); Pressed=true; PauseUntil=Now+.3; }
			else Wait(TEXT("Could not scan physical belt item"));
			break; }
		case EStop::Pay:
			if(!AtMark(TEXT("CashRegister"))) break;
			if(Shift->Prompt().StartsWith(TEXT("Ring up sale")) && Use()) { NextStop(EStop::Receipt); PauseUntil=Now+.4; }
			else Wait(TEXT("No payment at actual till")); break;
		case EStop::Receipt:
			if(Shift->Station->Rounds()!=OpeningRounds || Shift->Station->TokenBalance()!=OpeningTokens || Shift->Station->HasSidearm()!=HadSidearm ||
				Total<=0 || Shift->Counter->Completed()!=1 || Shift->Counter->SalesCents()!=Total || !Shift->Station->HandsFreeForCarrier() ||
				M->Flow->Saves.Active()!=PriorActive || M->Flow->Saves.List().Num()!=PriorCases) {
				Fail(TEXT("Return sale, free hand or isolated case selection did not balance")); return;
			}
			Snap(TEXT("rooms-return-sale"));
			if(++Leg==1) break;
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: walked from till through workshop, parts room, internal stairs, two WC doors and independent receiving exit; solid wall blocked use; same roll thrown, recovered and dropped; other roll kept; one till receipt %d cents"),Total);
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); break;
		}
		return;
	}
	if(Pests && Entered && M->Midnight && M->Midnight->Pests->WalkProbe(ShortSweep,Dt,M->Midnight->NetTill()))
	{
		LastProgress=Now;
		return;
	}
	if (AisleVisitor && Entered && M->Midnight && M->Midnight->Counter->Completed()==3 && M->Midnight->Stage==Stage::Serving)
	{
		M->Midnight->Station->ProbeAisleVisitor(LetPass,Dt,M->Midnight->NetTill());
		if (!M->Midnight->Station->EventsReport().Contains(TEXT("Door check:"))) return;
	}
	const bool WalkingStock=(StockCount || OrderFunds || OrderDelivery) && (!StockTripDone || (OrderCarry && CarryStep==8));
	if ((WalkingStock || (YardRound && YardStep<8)) && Entered && M->Midnight && M->Midnight->Stage==Stage::Serving &&
		(!EarnForOrder || (M->Midnight->BuyingCash()>=M->Midnight->GroceryPrice() && M->Midnight->Counter->Completed()>0)))
	{
		auto S=M->Midnight;
		if (!S->Station->AtCounter()) return;
		auto* W=M->Player.Get();
		const FVector2D Here(W->Pos.X,W->Pos.Z);
		enum class EStockStop { PublicDoor, OrderPC, OrdersPage, OrderQuote, FundsDone, Litter, Bin, Spill, TillWait, ToGate, Gate, Groceries, DeliverRow, ViewPartial, ViewBattery, BackBin, PickPaid, WrongRow, ShopShelf, ReopenCase, VerifyOrder, StaffDoor, ReceivingDoor, Slip, Lift, DropCrate, RepickCrate, Receive, Open, Under, Correct, Pick, Return, Reopen, Repick, Retrace, Wrong, Shelf, Counter };
		static EStockStop Stop=(OrderFunds || OrderDelivery) ? EStockStop::OrderPC : EStockStop::PublicDoor;
		static int32 ParcelRow=0, BeforeCash=0, ShelfBefore=0;
		static TWeakObjectPtr<UStaticMeshComponent> SameCrate;
		static bool LowVerified=false, WrongParcel=false, WrongShelf=false, ReceivingClosed=false;
		static int32 Leg=0, FeeBefore=0;
		static TArray<FVector2D> Nodes;
		static FVector2D Planned, LastHere=Here;
		static double Changed=Now, Wait=0., InputAt=0.;
		static bool RetryWalkStarted=false;
		if(OrderCarry && CarryStep==8 && !RetryWalkStarted)
		{
			Stop=EStockStop::StaffDoor; Changed=LastProgress=Now; Wait=0.; LastHere=Here; Nodes.Reset(); Planned={}; RetryWalkStarted=true;
		}
		if (EarnForOrder) { Changed=LastProgress=Now; EarnForOrder=false; LastHere=Here; }
		if (Now<Wait) return;
		auto Halt=[&]{ W->TestMove.Reset(); W->bTestRun=false; };
		auto Advance=[&](EStockStop To) { Halt(); Stop=To; Leg=0; Nodes.Reset(); Planned={}; Changed=LastProgress=Now; Wait=Now+.12; };
		if (FVector2D::Distance(Here,LastHere)>.08) { LastHere=Here; Changed=LastProgress=Now; }
		if(Now-Changed>14.) { Halt(); Fail(FString::Printf(TEXT("Stock trip blocked at %d.%d, %.2f/%.2f; focus %s"),int32(Stop),Leg,Here.X,Here.Y,*S->Prompt())); return; }
		auto Walk=[&](const FVector2D& Goal,bool Plan=false) {
			if (FVector2D::Distance(Here,Goal)<.07) { Halt(); Nodes.Reset(); return true; }
			if (!Goal.Equals(Planned,.02)) { Planned=Goal; Nodes.Reset(); }
			if (Plan && Nodes.IsEmpty())
			{
				TArray<FS47Rect> Walls;
				for(const auto& B:M->Web->Colliders())
					if(B.bEnabled && B.MaxX>7957. && B.MinX<8002. && B.MaxZ>2050. && B.MinZ<2101.) Walls.Add(B);
				const auto& Seeds=ServiceWaypoints();
				Nodes=FS47ThreatNavigation::FindPath(Here,Goal,Seeds,Walls,W->Radius+.002,[&](const FVector2D& A,const FVector2D& B) {
					const int N=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(A,B)/.18));
					for(int I=0;I<=N;++I) {const auto P=FMath::Lerp(A,B,double(I)/N); if(!W->Walkable(P.X,P.Y)) return false;}
					return true;
				});
				if(Nodes.IsEmpty()) { Halt(); return false; }
			}
			while(Nodes.Num()>1 && FVector2D::Distance(Here,Nodes[0])<.07) Nodes.RemoveAt(0,1,EAllowShrinking::No);
			const FVector2D D=(Nodes.IsEmpty()?Goal:Nodes[0])-Here;
			W->Yaw=FMath::Atan2(-D.X,-D.Y); W->Pitch=-.08; W->bTestRun=false;
			W->TestMove=FVector2D(0.,-FMath::Clamp(D.Size()/(FMath::Max(Dt,.012)*W->Speed),.1,1.));
			return false;
		};
		auto At=[&](FName Name) {
			FVector Stand,Aim;
			if(!FS47MidnightStation::Anchor(Name,Stand,Aim)) { Fail(TEXT("Missing stock fixture ")+Name.ToString()); return false; }
			if(!Walk({Stand.X,Stand.Z},true)) return false;
			if(Name==TEXT("DeliverySlip")) Aim.Y=W->GroundAt(Aim.X,Aim.Z,Stand.Y)+.54;
			if(Name.ToString().StartsWith(TEXT("Order"))) Aim.Y=W->GroundAt(Aim.X,Aim.Z,Stand.Y)+.065;
			if(Name==TEXT("Spill")) Aim.Y=W->GroundAt(Aim.X,Aim.Z,Stand.Y)+.04;
			const FVector D=Aim-FVector(Here.X,W->FloorY+W->Eye,Here.Y);
			W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
			return FVector::DotProduct((S47Three::ToUE(Aim)-W->EyeUE()).GetSafeNormal(),W->ForwardUE())>.9995;
		};
		auto Touch=[&](const TCHAR* Expected) {
			if(Now-InputAt<S47Keys::UseDebounce()+.06 || !W->OnUse || !S->Prompt().Contains(Expected)) return false;
			InputAt=Now; W->OnUse(TEXT("midnight:station")); return true;
		};
		auto ClickStock=[&](const TCHAR* Label) { return FS47CaseFieldTest::ClickVisibleButton(M,Label); };
		auto Snap=[&](const TCHAR* Name) {
			if(ShotDir.StartsWith(TEXT("/tmp/")) || ShotDir.StartsWith(FPlatformProcess::UserDir()))
				FScreenshotRequest::RequestScreenshot(ShotDir/(FString(Name)+TEXT(".png")),true,false);
			Wait=Now+.4;
		};
		if(OrderCarry && CarryStep==8)
		{
			// Night 6 retry starts a fresh shift with backroom doors shut again; open the stockroom and receiving doors as on night 5 before walking out to the apron.
			if(!(S->Station->WashroomDoors() & (1<<2)))
			{
				Stop=EStockStop::StaffDoor;
				if(At(TEXT("BackStaffDoor")) && Touch(TEXT("Open stockroom door")))
				{
					Halt(); Nodes.Reset(); Planned={}; Changed=LastProgress=Now; Wait=Now+.12;
				}
				return;
			}
			if(!(S->Station->WashroomDoors() & (1<<4)))
			{
				Stop=EStockStop::ReceivingDoor;
				if(At(TEXT("BackGoodsDoor")) && Touch(TEXT("Open receiving door")))
				{
					Halt(); Nodes.Reset(); Planned={}; Changed=LastProgress=Now; Wait=Now+.12;
				}
				return;
			}
			Stop=EStockStop::Gate;
			// Walk back out from the till using the same walkable route as the original delivery.
			if(!At(TEXT("OrderCrackers"))) return;
			FVector Stand,Aim;
			FS47MidnightStation::Anchor(TEXT("OrderCrackers"),Stand,Aim);
			Aim.Z+=.195;
			Aim.Y=W->GroundAt(Aim.X,Aim.Z,Stand.Y)+.065;
			const FVector D=Aim-FVector(Here.X,W->FloorY+W->Eye,Here.Y);
			W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
			Halt(); ++CarryStep; Next=Now+.45; return;
		}
		if(YardRound)
		{
			static FVector2D Previous=Here;
			YardMetres+=FVector2D::Distance(Here,Previous); Previous=Here;
			auto YardAim=[&](int32 Action) {
				FVector Stand,Aim;
				if(!S->Station->YardMarkForTest(Action,Stand,Aim)) { Fail(TEXT("Missing refuse hopper at the service yard")); return false; }
				if(!Walk({Stand.X,Stand.Z},true)) return false;
				const FVector D=Aim-FVector(Here.X,W->FloorY+W->Eye,Here.Y);
				W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
				return (S47Three::ToUE(Aim)-W->EyeUE()).GetSafeNormal().Dot(W->ForwardUE())>.9995;
			};
			switch(YardStep)
			{
			case 0:
				if(!At(TEXT("NoticeBoard")) || !Touch(TEXT("Read shift notices"))) break;
				if(!M->UI->Modal() || !S->Station->NoticeText().Contains(TEXT("blue refuse hopper"))) { Fail(TEXT("No playable dispatch to the yard")); return; }
				YardWallet=S->Station->TokenBalance(); YardTill=S->NetTill(); YardTicket=S->Counter->Completed(); YardName=S->Counter->CustomerName();
				M->UI->Close(); ++YardStep; break;
			case 1:
				if(!YardAim(1) || !S->Prompt().Contains(TEXT("Lift the rattling"))) break;
				Snap(TEXT("yard-bin-closed")); ++YardStep; break;
			case 2:
				if(YardAim(1) && Touch(TEXT("Lift the rattling"))) ++YardStep;
				break;
			case 3:
				if(S->Station->YardBinView().Lid<95. || !YardAim(2)) break;
				if(!S->Station->YardBinView().Figure || !S->Prompt().Contains(TEXT("Ask who"))) { Fail(TEXT("Lid opened without the visible, approachable occupant")); return; }
				Snap(TEXT("yard-bin-occupant")); ++YardStep; break;
			case 4:
				if(!YardAim(2) || !Touch(TEXT("Ask who"))) break;
				if(!S->Station->EventsReport().Contains(TEXT("Occupant answered")) || S->Station->TokenBalance()!=YardWallet)
				{ Fail(TEXT("Conversation unexpectedly paid or did not reach the report")); return; }
				++YardStep; break;
			case 5:
				if(!YardAim(3) || !Touch(TEXT("Pick up the brass"))) break;
				if(S->Station->TokenBalance()!=YardWallet+1 || S->NetTill()!=YardTill || !S->Station->YardBinView().Taken)
				{ Fail(TEXT("Physical yard token did not credit exactly one club token and zero till cash")); return; }
				Snap(TEXT("yard-bin-token")); ++YardStep; break;
			case 6:
				if(!YardAim(3) || Now-InputAt<S47Keys::UseDebounce()+.08) break;
				W->OnUse(TEXT("midnight:station"));
				if(S->Station->TokenBalance()!=YardWallet+1 || S->Station->YardActionAt(W->EyeUE(),W->ForwardUE()) ||
					S->Counter->Completed()!=YardTicket || S->Counter->CustomerName()!=YardName)
				{ Fail(TEXT("Repeated yard pickup duplicated the prize or displaced the waiting customer")); return; }
				++YardStep; break;
			case 7:
				if (!At(TEXT("Counter"))) break;
				if(YardMetres<22. || S->Station->YardBinView().Figure) { Fail(TEXT("Yard round did not return on foot after the visitor left")); return; }
				Halt(); ++YardStep; LastMark=NAME_None; LastProgress=Now; break;
			}
			return;
		}
		const TCHAR* Parcels[]={TEXT("OrderCola"),TEXT("OrderCrackers"),TEXT("OrderBatteries")};
		const TCHAR* Bins[]={TEXT("BackStockCola"),TEXT("BackStockCrackers"),TEXT("BackStockBatteries")};
		const TCHAR* Shelves[]={TEXT("ShelfCola"),TEXT("ShelfCrackers"),TEXT("ShelfBatteries")};
		switch(Stop)
		{
		case EStockStop::OrderPC:
			if(At(TEXT("Terminal")) && Touch(TEXT("Use county records terminal"))) Advance(EStockStop::OrdersPage);
			break;
		case EStockStop::OrdersPage:
			if(ClickStock(TEXT("Station orders and shop condition"))) Advance(EStockStop::OrderQuote);
			break;
		case EStockStop::OrderQuote:
			if(!LowVerified)
			{
				if(S->BuyingCash()!=300 || S->BuyingCash()>=S->GroceryPrice() || ClickStock(TEXT("Buy three cases / 45 units")) ||
				   S->Station->GroceryOrderCost() || !S->Station->GroceryOrderSlip().IsEmpty())
				{ Fail(TEXT("Insufficient funds charged the shop or dispatched a delivery")); return; }
				LowVerified=true; Advance(EStockStop::FundsDone); Snap(TEXT("order-no-funds")); break;
			}
			BeforeCash=S->BuyingCash();
			if(S->Counter->SalesCents()<=0 || BeforeCash<S->GroceryPrice() || !ClickStock(TEXT("Buy three cases / 45 units")) ||
			   S->Station->GroceryOrderCost()!=S->GroceryPrice() || S->BuyingCash()!=BeforeCash-S->GroceryPrice() ||
			   !S->Station->GroceryOrderSlip().Contains(TEXT("Truck dispatched")) || ClickStock(TEXT("Buy three cases / 45 units")))
			{ Fail(TEXT("Paid invoice and one posted debit did not agree")); return; }
			Advance(EStockStop::ToGate); Snap(TEXT("order-terminal")); break;
		case EStockStop::FundsDone:
			if(OrderFunds)
			{
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight order funds PASS: opening $3 below quote %d cents, no debit, receipt or purchased boxes"),S->GroceryPrice());
				Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
			}
			M->UI->Close(); Advance(EStockStop::PublicDoor); break;
		case EStockStop::Litter:
			if (S->Station->ExtraDutyCents()!=FeeBefore+150 || S->Station->BinVisibleForTest(0)!=4) { Fail(TEXT("Prepaid delivery must still add one pack and its own fee")); return; }
			if(At(TEXT("Litter")) && Touch(TEXT("cups"))) Advance(EStockStop::Bin);
			break;
		case EStockStop::Bin:
			if(At(TEXT("Bin")) && Touch(TEXT("bin"))) Advance(EStockStop::Spill); break;
		case EStockStop::Spill:
			if(S->Station->WorkDone()>=2) { Advance(EStockStop::TillWait); break; }
			if(At(TEXT("Spill"))) Touch(TEXT("oil")); break;
		case EStockStop::TillWait:
			if (!ReceivingClosed)
			{
				if(!At(TEXT("BackGoodsDoor"))) break;
				if(S->Station->WashroomDoors() & (1<<4)) { Touch(TEXT("Close receiving door")); break; }
				ReceivingClosed=true;
			}
			if(At(TEXT("Counter"))) { Advance(EStockStop::OrderPC); EarnForOrder=true; LastMark=NAME_None; }
			break;
		case EStockStop::ToGate:
			if(M->UI->Modal()) M->UI->Close();
			if(!At(TEXT("BackGoodsDoor"))) break;
			if(!S->Station->GroceryOrderSlip().Contains(TEXT("Awaiting open receiving door"))) break;
			if(S->Station->GroceryBoxesForTest()!=0 || !Touch(TEXT("Open receiving door"))) break;
			Advance(EStockStop::Gate); Wait=Now+2.6; break;
		case EStockStop::Gate:
			if(!At(Parcels[1])) break;
			if(S->Station->GroceryBoxesForTest()!=3 || !S->Station->GroceryContentsForTest(7) || !S->Station->GroceryOrderSlip().Contains(TEXT("At west receiving")))
			{ Fail(TEXT("Open receiving door must unload exactly three independently visible cartons")); return; }
			Advance(EStockStop::Groceries); Snap(TEXT("order-three-boxes")); break;
		case EStockStop::Groceries:
			if(!At(Parcels[ParcelRow]) || !Touch(TEXT("Lift paid"))) break;
			if(!S->Station->GroceryContentsForTest(7,ParcelRow))
			{ Fail(TEXT("Paid pack lost its print, tray or camera attachment when lifted")); return; }
			Advance(EStockStop::DeliverRow);
			if(ParcelRow==1)
			{
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight order held: Chile crackers on a single labelled tray attached to the camera"));
				Snap(TEXT("order-carrying-crackers"));
			}
			break;
		case EStockStop::DeliverRow:
			if(!WrongParcel)
			{
				if(!At(Bins[1]) || !Touch(TEXT("Receive purchased"))) break;
				if(S->Station->BinVisibleForTest(1)!=4 || !S->Station->GroceryOrderSlip().Contains(TEXT("Cola: in hand")))
				{ Fail(TEXT("Wrong bin consumed a paid carton")); return; }
				WrongParcel=true; break;
			}
			if(!At(Bins[ParcelRow]) || !Touch(TEXT("Receive purchased"))) break;
			if(S->Station->BinVisibleForTest(ParcelRow)!=5)
			{ Fail(TEXT("Matching bin did not gain exactly one paid pack")); return; }
			if(S->Station->ClosingStock().CaseLeft[ParcelRow]!=14) { Fail(TEXT("One free bin slot must leave 14 units in the same case")); return; }
			if(Wholesale && ParcelRow==0) Advance(EStockStop::ViewPartial);
			else if(ParcelRow==2) Advance(EStockStop::ViewBattery);
			else Advance(EStockStop::BackBin);
			break;
		case EStockStop::ViewBattery:
			if(!At(TEXT("ParkedBatteries")) || !S->Prompt().Contains(TEXT("Unpack 0 of 14 AA batteries"))) break;
			if(S->Station->PrepaidCaseClearanceForTest()<10.) { Fail(TEXT("Parked battery case/rendered label overlaps prepaid driver's case")); return; }
			Advance(EStockStop::BackBin); Snap(TEXT("wholesale-aa-clearance")); break;
		case EStockStop::ViewPartial:
			if (!At(TEXT("ParkedCola")) || !S->Prompt().Contains(TEXT("Unpack 0 of 14"))) break;
			if (!Touch(TEXT("Unpack 0 of 14"))) break;
			if (S->Station->ClosingStock().CaseLeft[0]!=14) { Fail(TEXT("Full-bin repeat changed remaining units")); return; }
			Advance(EStockStop::BackBin); Snap(TEXT("wholesale-partial")); break;
		case EStockStop::BackBin:
			if (At(Bins[ParcelRow]) && Touch(TEXT("Count "))) Advance(EStockStop::PickPaid); break;
		case EStockStop::PickPaid:
			if(!ClickStock(TEXT("Count 5")) || !ClickStock(TEXT("Pick one pack for the shop"))) break;
			if(!S->Station->CarryingStockForTest(ParcelRow) || S->Station->BinVisibleForTest(ParcelRow)!=4)
			{ Fail(TEXT("Counted paid pack failed to leave the physical bin")); return; }
			ShelfBefore=S->Station->ShelfVisibleForTest(ParcelRow);
			Advance(WrongShelf?EStockStop::ShopShelf:EStockStop::WrongRow); break;
		case EStockStop::WrongRow:
			if(!At(Shelves[1]) || !Touch(TEXT("with carried"))) break;
			if(!S->Station->CarryingStockForTest(ParcelRow)) { Fail(TEXT("Incorrect facing consumed a paid pack")); return; }
			WrongShelf=true; Advance(EStockStop::ShopShelf); break;
		case EStockStop::ShopShelf:
			if(!At(Shelves[ParcelRow]) || !Touch(TEXT("with carried"))) break;
			if (S->Station->CarryingStockForTest(ParcelRow) || S->Station->ShelfVisibleForTest(ParcelRow)!=ShelfBefore+1)
			{ Fail(TEXT("Physical display did not receive the purchased grocery pack")); return; }
			if (OrderCarry) Advance(EStockStop::Counter);
			else if (++ParcelRow<3) Advance(EStockStop::Groceries);
			else { Advance(EStockStop::ReopenCase); Snap(TEXT("order-shelved")); }
			break;
		case EStockStop::ReopenCase:
			if(!At(TEXT("ParkedCola")) || !Touch(TEXT("Unpack 1 of 14"))) break;
			if(S->Station->BinVisibleForTest(0)!=5 || S->Station->ClosingStock().CaseLeft[0]!=13 ||
				!S->Station->GroceryContentsForTest(7)) { Fail(TEXT("Reopening the parked case did not transfer exactly one unit")); return; }
			Advance(EStockStop::VerifyOrder); Snap(TEXT("order-reopen-case")); break;
		case EStockStop::VerifyOrder:
			if (S->Station->PrepaidCaseClearanceForTest()<10.) { Fail(TEXT("Parked battery case or label overlaps the prepaid crate")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight receiving rack: prepaid and battery cases simultaneously present, %.1f cm clear"),S->Station->PrepaidCaseClearanceForTest());
			if(S->Station->GroceryBoxesForTest()!=3 || S->Station->ClosingStock().CaseLeft!=std::array<int,3>{13,14,14} || S->Station->ClosingStock().ParkedMask!=7 || S->BuyingCash()!=S->OpeningFloat+S->NetTill()-S->GroceryPrice() ||
			   S->Station->ExtraDutyCents()!=FeeBefore+150 || !S->Station->GroceryOrderSlip().Contains(TEXT("41 units, shelf value $52.41")) ||
			   !S->Station->StockCountReport().Contains(TEXT("Packs shelved by hand: 3.")) || !S->Station->RetailVisibleForTest())
			{ Fail(TEXT("Invoice, stock, prepaid handling and cash must reconcile")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight order delivery PASS: from $3 opening, earned funds %d, single debit %d, 45 invoiced, three units shelved, one more received from the parked case, 13/14/14 outstanding; prepaid fee %d"),BeforeCash,S->GroceryPrice(),S->Station->ExtraDutyCents()-FeeBefore);
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;

		case EStockStop::PublicDoor: Advance(EStockStop::StaffDoor); break;
		case EStockStop::StaffDoor:
			if(!At(TEXT("BackStaffDoor"))) break;
			if(S->Station->WashroomDoors() & (1<<2)) Advance(EStockStop::ReceivingDoor);
			else Touch(TEXT("Open stockroom door"));
			break;
		case EStockStop::ReceivingDoor:
			if(!At(TEXT("BackGoodsDoor"))) break;
			if(S->Station->WashroomDoors() & (1<<4)) { FeeBefore=S->Station->ExtraDutyCents(); Advance(EStockStop::Slip); }
			else Touch(TEXT("Open receiving door"));
			break;
		case EStockStop::Slip:
			if(At(TEXT("DeliverySlip")) && Touch(TEXT("Sign the prepaid"))) Advance(EStockStop::Lift);
			break;
		case EStockStop::Lift:
			if(At(TEXT("DeliverySlip")) && Touch(TEXT("Lift signed")))
			{
				if (!StockCount) { Advance(EStockStop::Receive); break; }
				SameCrate=S->Station->SupplyCrateForTest();
				if (!SameCrate.IsValid() || !SameCrate->GetAttachParent())
				{ Fail(TEXT("The signed crate was never attached to the player")); return; }
				Advance(EStockStop::DropCrate);
			}
			break;
		case EStockStop::DropCrate:
		{
			if (!Walk({7963.42,2076.00},true)) break;
			W->Yaw=UE_PI/2.; W->Pitch=-.9;
			if (W->ForwardUE().X>-.55 || !Touch(TEXT("Set the box down"))) break;
			if (!SameCrate.IsValid() || SameCrate->GetAttachParent() || !SameCrate->IsVisible() ||
				S->Station->ExtraDutyCents()!=FeeBefore || S->Station->BinVisibleForTest(0)!=3)
			{ Fail(TEXT("Putting the signed crate down lost the box or mutated the delivery ledger")); return; }
			Advance(EStockStop::RepickCrate);
			Snap(TEXT("stock-crate-set-down"));
			break;
		}
		case EStockStop::RepickCrate:
		{
			if (!SameCrate.IsValid()) { Fail(TEXT("The dropped crate disappeared")); return; }
			const FVector Delta=SameCrate->Bounds.Origin-W->EyeUE();
			W->Yaw=FMath::Atan2(-Delta.X,-Delta.Y);
			W->Pitch=FMath::Atan2(Delta.Z,FVector2D(Delta.X,Delta.Y).Size());
			if (!Touch(TEXT("Lift signed"))) break;
			if (SameCrate.Get()!=S->Station->SupplyCrateForTest() || !SameCrate->GetAttachParent() ||
				S->Station->ExtraDutyCents()!=FeeBefore || S->Station->BinVisibleForTest(0)!=3)
			{ Fail(TEXT("Picking the crate back up replaced the box or mutated the delivery ledger")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: signed supply crate set down and picked up again without posting delivery or changing stock"));
			Advance(EStockStop::Receive);
			break;
		}
		case EStockStop::Receive:
			if(!At(TEXT("BackStockCola"))) break;
			if(FMath::Abs(W->FloorY-5.446)>.20 || S->Station->BinVisibleForTest(0)!=3) { Fail(TEXT("Wrong backroom floor or opening pack display")); return; }
			if(Touch(TEXT("Receive signed crate into backstock"))) Advance(OrderDelivery?EStockStop::Litter:EStockStop::Open);
			break;
		case EStockStop::Open:
			if(S->Station->ExtraDutyCents()!=FeeBefore+150 || S->Station->BinVisibleForTest(0)!=4) { Fail(TEXT("Receiving did not place the fourth visible pack and pay one handling fee")); return; }
			if(At(TEXT("BackStockCola")) && Touch(TEXT("Count Cola bin"))) { Advance(EStockStop::Under); Snap(TEXT("stock-four-packs")); }
			break;
		case EStockStop::Under:
			if(!ClickStock(TEXT("Count 3"))) break;
			if(!S->Station->StockCountReport().Contains(TEXT("recount outstanding")) || S->Station->CanLiftStock(0) || ClickStock(TEXT("Pick one pack for the shop"))) { Fail(TEXT("A false count left picking enabled")); return; }
			if (S->Station->WorkHint() != TEXT("Backroom: recount the Cola bin.")) { Fail(TEXT("The outstanding cola recount was hidden behind routine shelf work")); return; }
			Advance(EStockStop::Correct); break;
		case EStockStop::Correct:
			if(ClickStock(TEXT("Count 4")) && S->Station->StockCountReport().Contains(TEXT("Corrected discrepancies: 1."))) Advance(EStockStop::Pick);
			break;
		case EStockStop::Pick:
			if(ClickStock(TEXT("Pick one pack for the shop"))) Advance(EStockStop::Return);
			break;
		case EStockStop::Return:
			if(S->Station->BinVisibleForTest(0)!=3 || !S->Station->CarryingStockForTest(0)) { Fail(TEXT("Picked pack absent from hands, or still present in backroom bin")); return; }
			if(At(TEXT("BackStockCola")) && Touch(TEXT("Return pack to Cola bin"))) Advance(EStockStop::Reopen);
			break;
		case EStockStop::Reopen:
			if(S->Station->BinVisibleForTest(0)!=4 || S->Station->CarryingStockForTest(0)) { Fail(TEXT("Returning pack did not restore the physical bin")); return; }
			if(At(TEXT("BackStockCola")) && Touch(TEXT("Count Cola bin"))) Advance(EStockStop::Repick);
			break;
		case EStockStop::Repick:
			if(ClickStock(TEXT("Pick one pack for the shop"))) { Advance(EStockStop::Retrace); Snap(TEXT("stock-carried")); }
			break;
		case EStockStop::Retrace:
			if(!S->Station->CarryingStockForTest(0)) { Fail(TEXT("Carried grocery lost in passage")); return; }
			if(At(TEXT("ShelfCrackers"))) Advance(EStockStop::Wrong);
			break;
		case EStockStop::Wrong:
			if(At(TEXT("ShelfCrackers")) && Touch(TEXT("Stock Chile crackers shelf with carried Cola"))) Advance(EStockStop::Shelf);
			break;
		case EStockStop::Shelf:
			if(!S->Station->CarryingStockForTest(0)) { Fail(TEXT("Wrong facing accepted the cola")); return; }
			if(At(TEXT("ShelfCola")) && Touch(TEXT("Stock Cola shelf with carried Cola"))) { Advance(EStockStop::Counter); Snap(TEXT("stock-shop-facing")); }
			break;
		case EStockStop::Counter:
			if(!S->Station->RetailVisibleForTest() || !S->Station->StockCountReport().Contains(TEXT("Packs shelved by hand: 1."))) { Fail(TEXT("Front shelf and pick sheet disagree")); return; }
			if(At(TEXT("Counter"))) { Halt(); StockTripDone=true; LastProgress=Now; LastMark=NAME_None; }
			break;
		}
		return;
	}

	// s47.caliche.CloserLook (8 Dec), night 1, seed 47: at the first free moment on the floor the lens comes in while the key is held,
	// returns exactly to the settings' field on release, and does nothing with the switch at 0. The shift waits meanwhile.
	static const bool CloserLookProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCloserLookTest"));
	if(CloserLookProof && Entered && M->Midnight && M->Player && !M->UI->Modal()
		&& (M->Midnight->Stage==Stage::Serving || M->Midnight->Stage==Stage::BetweenVisits))
	{
		static int32 LensStep=0;
		static double LensAt=0.;
		static float Narrowed=0.f;
		const float Base=M->Flow->BaseFov;
		static IConsoleVariable* const Lens=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.caliche.CloserLook"));
		if(!Lens) { Fail(TEXT("s47.caliche.CloserLook is not registered")); return; }
		if(LensStep<4)
		{
			LastProgress=Now;
			if(LensStep==0) { Lens->Set(1); S47MidnightCloserLook::bHeldForTest=true; LensAt=Now; LensStep=1; return; }
			if(Now-LensAt<.8) return;
			if(LensStep==1)
			{
				Narrowed=M->Player->Fov;
				if(M->ZoomK<S47MidnightCloserLook::ReadK || Narrowed>Base*.6f || M->Player->LookFine>.7)
				{ Fail(FString::Printf(TEXT("Closer look held: zoom %.2f, field %.1f of %.1f, aim %.2f"),M->ZoomK,Narrowed,Base,M->Player->LookFine)); return; }
				if(ShotDir.StartsWith(TEXT("/tmp/"))) FScreenshotRequest::RequestScreenshot(ShotDir/TEXT("closer-look-held.png"),true,false);
				S47MidnightCloserLook::bHeldForTest=false; LensAt=Now; LensStep=2; return;
			}
			if(LensStep==2)
			{
				if(M->ZoomK!=0. || M->Player->Fov!=Base || M->Player->LookFine!=1.)
				{ Fail(FString::Printf(TEXT("Closer look released: zoom %.3f, field %.2f of %.1f"),M->ZoomK,M->Player->Fov,Base)); return; }
				Lens->Set(0); S47MidnightCloserLook::bHeldForTest=true; LensAt=Now; LensStep=3; return;
			}
			S47MidnightCloserLook::bHeldForTest=false; Lens->Set(1);
			if(M->ZoomK!=0. || M->Player->Fov!=Base) { Fail(TEXT("Closer look moved the lens with the switch at 0")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight closer look PASS: field %.1f to %.1f while held, back to %.1f on release, no zoom with the switch at 0"),Base,Narrowed,Base);
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
		}
	}
	// PLAY-1208: the easy-use route runs every frame once the shift serves (customers keep coming; the probe holds the clerk).
	if(EasyUseProof && Entered && M->Midnight && M->Midnight->Station && (M->Midnight->Stage==Stage::Serving || M->Midnight->Stage==Stage::BetweenVisits))
	{
		LastProgress=Now;
		if(M->UI->Modal()) M->UI->Close();
		M->Midnight->Station->ProbeEasyUseForTest(Dt);
		return;
	}
	// PLAY-1208 (island-walk): with real moves (AS47Walker::MoveBy, the walk's own collision), east across the island at z 2055
	// between the pumps, the floor on top the curb's; then into pump 1 from the west, held off by its block; then the night stopped.
	if(IslandProof && Entered && M->Midnight && M->Midnight->Station && (M->Midnight->Stage==Stage::Serving || M->Midnight->Stage==Stage::BetweenVisits))
	{
		LastProgress=Now;
		if(M->UI->Modal()) M->UI->Close();
		static int32 IslandStep=0, IslandMoves=0, OnTop=0;
		static double TopWorst=0.;
		auto* P=M->Player.Get();
		const auto Curb=[](double Z)
		{
			const FVector2D* Points=nullptr; const int32 N=S47MidnightIsland::Curb(Points);
			for(int32 I=0;I+1<N;++I) if(Z>=Points[I].X && Z<=Points[I+1].X) return FMath::Lerp(Points[I].Y,Points[I+1].Y,(Z-Points[I].X)/(Points[I+1].X-Points[I].X));
			return Points[0].Y;
		};
		// on a hold: every enabled walk box within the walker's reach of the next step, and whether the step is in a zone
		const auto HeldBy=[&]()
		{
			const double R=P->Radius;
			for(const FS47Rect& C:M->Web->Colliders())
				if(C.bEnabled && P->Pos.Z>C.MinZ-R && P->Pos.Z<C.MaxZ+R && P->Pos.X>C.MinX-R-.1 && P->Pos.X<C.MaxX+R+.1)
					UE_LOG(LogTemp,Display,TEXT("S47 Midnight island: held by walk box '%s' x %.3f..%.3f z %.3f..%.3f (feet %.2f..%.2f)"),*C.Id,C.MinX,C.MaxX,C.MinZ,C.MaxZ,C.MinY,C.MaxY);
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight island: walkable ahead east %d west %d, floor %.3f, curb %.3f"),
				P->Walkable(P->Pos.X+.04,P->Pos.Z),P->Walkable(P->Pos.X-.04,P->Pos.Z),P->FloorY,Curb(P->Pos.Z));
		};
		if(IslandStep==0) { P->Place(7988.20,2055.0,-UE_HALF_PI); IslandStep=1; IslandMoves=0; return; }
		if(IslandStep==1)
		{
			P->MoveBy(.04,0.); P->SettleOnFloor(); ++IslandMoves;
			if(P->Pos.X>S47MidnightIsland::IslandMinX+.3 && P->Pos.X<S47MidnightIsland::IslandMaxX-.3)
			{ ++OnTop; TopWorst=FMath::Max(TopWorst,FMath::Abs(P->FloorY-Curb(P->Pos.Z))); }
			if(P->Pos.X>S47MidnightIsland::IslandMaxX+.35)
			{
				if(OnTop<5 || TopWorst>.06) { Fail(FString::Printf(TEXT("Island walk: %d steps on top, floor off the curb by %.3f m"),OnTop,TopWorst)); return; }
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight island: crossed in %d moves, %d on top, floor within %.3f m of the curb"),IslandMoves,OnTop,TopWorst);
				P->Place(7991.30,2055.0,UE_HALF_PI); IslandStep=3; IslandMoves=0; return;
			}
			if(IslandMoves>200) { HeldBy(); Fail(FString::Printf(TEXT("Island walk: held at x %.2f z %.2f (the island still blocks between the pumps)"),P->Pos.X,P->Pos.Z)); return; }
			return;
		}
		if(IslandStep==3)
		{
			// and back from the pump-lane side, west over the curb and down onto the forecourt
			P->MoveBy(-.04,0.); P->SettleOnFloor(); ++IslandMoves;
			if(P->Pos.X>S47MidnightIsland::IslandMinX+.3 && P->Pos.X<S47MidnightIsland::IslandMaxX-.3)
			{ ++OnTop; TopWorst=FMath::Max(TopWorst,FMath::Abs(P->FloorY-Curb(P->Pos.Z))); }
			if(P->Pos.X<S47MidnightIsland::IslandMinX-.35)
			{
				if(TopWorst>.06) { Fail(FString::Printf(TEXT("Island walk back: floor off the curb by %.3f m"),TopWorst)); return; }
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight island: crossed back west in %d moves, %d on top both ways, floor %.2f off the island"),IslandMoves,OnTop,P->FloorY);
				P->Place(7988.20,2052.4,-UE_HALF_PI); IslandStep=2; IslandMoves=0; return;
			}
			if(IslandMoves>200) { HeldBy(); Fail(FString::Printf(TEXT("Island walk back: held at x %.2f z %.2f (the island still blocks from the pump-lane side)"),P->Pos.X,P->Pos.Z)); return; }
			return;
		}
		if(IslandStep==2)
		{
			P->MoveBy(.04,0.); ++IslandMoves;
			if(P->Pos.X>7989.37-P->Radius+.03) { Fail(FString::Printf(TEXT("Island walk: walked into pump 1 to x %.2f"),P->Pos.X)); return; }
			if(IslandMoves<80) return;
			const double Held=P->Pos.X;
			M->Midnight->Station->Stop();
			bool bBack=false, bLeft=false, bExportOff=false;
			for(const FS47Rect& R:M->Web->CollidersMutable(TEXT("road")))
			{
				bBack|=R.bEnabled && R.Id.StartsWith(TEXT("prop:gasStation:")) && FMath::Abs(R.MinX-S47MidnightIsland::IslandMinX)<.08 && FMath::Abs(R.MinZ-S47MidnightIsland::IslandMinZ)<.08;
				bExportOff|=!R.bEnabled && R.Id.IsEmpty() && FMath::Abs(R.MinX-S47MidnightIsland::ExportMinX)<.08 && FMath::Abs(R.MinZ-S47MidnightIsland::ExportMinZ)<.08;
				bLeft|=R.Id.StartsWith(TEXT("midnight:island:"));
			}
			if(!bBack || bLeft || bExportOff || AS47Props::FloorCount(TEXT("midnight-island"))!=0) { Fail(FString::Printf(TEXT("Island walk: after the night the island block back %d, island blocks left %d, export island box still off %d, curb floors %d"),bBack,bLeft,bExportOff,AS47Props::FloorCount(TEXT("midnight-island")))); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight island walk PASS: crossed between the pumps both ways on the curb (within %.3f m), pump 1 held the clerk at x %.2f, the town's island block back after the night"),TopWorst,Held);
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
			return;
		}
		return;
	}
	// s47.caliche.HideRooms: the hide routes watch every frame from the hunt's start until the latch is lifted after it.
	if(HideProof && Entered && M->Midnight)
	{
		if(M->Midnight->Stage==Stage::Hunt || M->Midnight->Stage==Stage::Close) { LastProgress=Now; M->Midnight->Station->ProbeHideForTest(Dt,HideLatch); return; }
		if(M->Midnight->Stage==Stage::Report) { Fail(TEXT("The hide route reached the report before its check")); return; }
	}
	// S5 Restless: every frame while customers come. Copies left alone roam (the route then refuses them); the first local rings,
	// takes a unit off a section and walks out, and the shift closes that ticket as a lost sale, not a refusal.
	if(RestlessProof && Entered && M->Midnight && M->Player && (M->Midnight->Stage==Stage::Serving || M->Midnight->Stage==Stage::BetweenVisits))
	{
		static FString RestlessLine;
		static double RestlessLast=0.;
		auto* Shop=M->Midnight.Get();
		LastProgress=Now;
		if(M->UI->Modal()) M->UI->Close();
		const double StepDt=RestlessLast>0. ? FMath::Min(Now-RestlessLast,.25) : 0.;
		RestlessLast=Now;
		if(RestlessLine.IsEmpty())
		{
			const int32 Result=Shop->Station->ProbeRestlessForTest(StepDt,RestlessLine);
			if(Result<0) { Fail(RestlessLine); return; }
			if(Result==2) { RestlessLine.Reset(); Shop->ResolveVisit(ES47MidnightAction::Refuse); return; }
			if(Result!=1) { RestlessLine.Reset(); return; }
		}
		// The shift closes the walked-out ticket in its own step; wait for it, then read the counter.
		if(!Shop->Counter->LatestDetail().Contains(TEXT("walked out"))) return;
		if(Shop->Counter->WrongRefusals()!=0)
		{ Fail(FString::Printf(TEXT("Restless walkout closed as %s (refusals %d)"),*Shop->Counter->LatestDetail(),Shop->Counter->WrongRefusals())); return; }
		UE_LOG(LogTemp,Display,TEXT("%s; ticket %d closed without a sale, refusals 0"),*RestlessLine,Shop->Counter->Completed());
		Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
	}
	// Walking and sight need a position sample on every player frame, including while turning at a jamb.
	if(BackroomHunt && Entered && M->Midnight)
	{
		if(M->Midnight->Stage==Stage::Hunt) { M->Midnight->Station->ProbeBackroomHuntForTest(Dt); return; }
		if(M->Midnight->Stage==Stage::Report) { Fail(TEXT("The tracker caught the clerk before the rear exit was clear")); return; }
	}
	// The physical hearing test reacts to the same live movement frame as the hunter.
	// Discrete checkout actions retain their usual inter-press delay.
	const bool HearingOnFloor=Entered && Listen && M->Midnight && M->Midnight->Stage==Stage::Hunt;
	if (Now < Next && !HearingOnFloor) return;
	Next = Now + .12;
	if (!Entered)
	{
		FString Dir;
		FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Dir);
		if (!Dir.StartsWith(TEXT("/tmp/")) || !FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir).StartsWith(TEXT("/tmp/"))) { Fail(TEXT("Requires an isolated /tmp/ profile")); return; }
		if (M->Mode != US47Main::EMode::Title) return;
		PriorActive = M->Flow->Saves.Active();
		PriorCases = M->Flow->Saves.List().Num();
		const auto SetSwitch = [](const TCHAR* Name, int32 Value)
		{
			if (IConsoleVariable* Switch = IConsoleManager::Get().FindConsoleVariable(Name)) Switch->Set(Value);
		};
		// s47.caliche.WholeShop stocks the other sections, adds stockroom prompts and a timecard field. Every route written before it
		// keeps the d312 shop of three grocery rows; only its own route turns it on. Set before the shift is built.
		SetSwitch(TEXT("s47.caliche.WholeShop"), WholeShopProof || EasyUseProof ? 1 : 0);
		// PLAY-1208 (Tom after d319): the forgiving doors and boxes, the walkable pump island, the mop water, the eyes on the head, the
		// clean first night for cars, the tow fee, the carried bodies and the recorded car sounds change what the routes
		// written before them measured (door stands, prompts, paths, mop time, the till); they hold them at 0, their own routes and
		// night-all (as the game ships) at 1.
		FString On1208; FParse::Value(FCommandLine::Get(), TEXT("S47MidnightPlay1208="), On1208, false);
		TArray<FString> Named; On1208.ParseIntoArray(Named, TEXT(","));
		for(const TCHAR* Play1208:{TEXT("s47.caliche.EasyUse"),TEXT("s47.caliche.IslandWalk"),TEXT("s47.caliche.MopWater"),TEXT("s47.caliche.EyesOnHead"),
			TEXT("s47.caliche.CleanFirstNight"),TEXT("s47.caliche.TowFee"),TEXT("s47.caliche.CarryBodies"),TEXT("s47.caliche.RealCarSounds")})
		{
			// -S47MidnightPlay1208=CarryBodies,TowFee,...: an older route run again with those switches on (gore-carry, traffic-1208)
			const FString Short=FString(Play1208).RightChop(12); // after "s47.caliche."
			SetSwitch(Play1208, NightAllProof || Named.Contains(Short) || (EasyUseProof && Short==TEXT("EasyUse")) || (IslandProof && Short==TEXT("IslandWalk")) ? 1 : 0);
		}
		// S2 GORE: blood changes the till (cleaning charge), the review and the clerk's view; the routes written before it hold it at 0.
		SetSwitch(TEXT("s47.caliche.Gore"), GoreProof || GoreOn || DeathAnimProof ? 1 : 0);
		// DEATHANIM: a shot customer falls and stays (the gore body moves under it); the routes written before it hold it at 0.
		SetSwitch(TEXT("s47.caliche.DeathAnims"), DeathAnimProof ? 1 : 0);
		// BINPILE: a thrown body stays in the yard bin (its lid, the review, the closing sheet); the routes written before it hold it at 0,
		// its own route and night-all (as the game ships) at 1.
		SetSwitch(TEXT("s47.caliche.BinPile"), BinPileProof || NightAllProof ? 1 : 0);
		// TAKE-FX (s47.caliche.TakeFx): the taking's light holds the closing sheet up to 5.1 s and the clerk still while it runs; the routes
		// written before it hold it at 0, its own route and night-all (as the game ships) at 1.
		{
			static const bool TakeFxProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTakeFxTest"));
			SetSwitch(TEXT("s47.caliche.TakeFx"), TakeFxProof || NightAllProof ? 1 : 0);
		}
		// S1 TrueForm (s47.caliche.TrueForm) turns refused copies from night 5 and walks the hunt in at the door; the routes written before
		// it were measured on D317's walk-out and pavement hunter, so only its own route keeps it on. Set before the shift is built.
		// S6 Glimpses' routes also keep TrueForm on (the glimpse names the hunter).
		SetSwitch(TEXT("s47.caliche.TrueForm"), TransformProof || GlimpseProof ? 1 : 0);
		// S4 TRAFFIC (s47.caliche.Traffic): customers arriving by car change every route's timing; only its own route keeps it on.
		SetSwitch(TEXT("s47.caliche.Traffic"), TrafficProof ? 1 : 0);
		// LOCALS40: forty locals change who comes and how they look; the routes written before it hold it at 0, its own route at 1.
		SetSwitch(TEXT("s47.caliche.Locals40"), Locals40Proof ? 1 : 0);
		// S5 Restless (s47.caliche.Restless) lets waiting customers act; every route written before it expects them to wait, so only its
		// own route keeps it on, and that route also stocks the whole shop so a take leaves a hole on a section.
		SetSwitch(TEXT("s47.caliche.Restless"), RestlessProof ? 1 : 0);
		if(RestlessProof) SetSwitch(TEXT("s47.caliche.WholeShop"), 1);
		// S6 Glimpses (s47.caliche.Glimpses) moves the hunt's start and puts figures on CAM 01 and outside; the routes written before it
		// hold it at 0, its own routes (with TrueForm on, so the glimpse names the hunter) at 1.
		SetSwitch(TEXT("s47.caliche.Glimpses"), GlimpseProof ? 1 : 0);
		// S3 Odd (s47.caliche.OddVisitors) puts guests at the till, holds the queue and the hunt's warning, and takes the clerk's pistol
		// shot; the routes written before it hold it at 0, its own routes at 1 (with S4's cars, which bring the singer).
		SetSwitch(TEXT("s47.caliche.OddVisitors"), OddProof ? 1 : 0);
		if(OddProof) SetSwitch(TEXT("s47.caliche.Traffic"), 1);
		// D320 night-all: everything on, as the game ships it (PLAY-1208's eight are set on above; D320 adds the death clips and the forty locals).
		if(NightAllProof)
			for(const TCHAR* On:{TEXT("s47.caliche.TrueForm"),TEXT("s47.caliche.Gore"),TEXT("s47.caliche.Traffic"),TEXT("s47.caliche.Restless"),TEXT("s47.caliche.WholeShop"),TEXT("s47.caliche.Glimpses"),
				TEXT("s47.caliche.OddVisitors"), // S3 Odd
				TEXT("s47.caliche.DeathAnims"),TEXT("s47.caliche.Locals40")}) // D320: DEATHANIM, LOCALS40
				SetSwitch(On, 1);
		if (D330Proof || NightAllProof)
		{
			SetSwitch(TEXT("s47.caliche.DeskRadio"), 1);
			SetSwitch(TEXT("s47.caliche.ShopUpgrades"), 1);
			SetSwitch(TEXT("s47.caliche.UvTells"), 1);
		}
		if (!M->Flow->SelectMidnightFromTitleForTest()) return;
		if(YardRound && (M->Midnight->Night!=3 || M->Midnight->Seed!=47)) { Fail(TEXT("Refuse round requires night three, seed 47")); return; }
		if(AisleVisitor && (M->Midnight->Night!=6 || M->Midnight->Seed!=47)) { Fail(TEXT("Door check fixture requires shift six, seed 47")); return; }
		if ((OrderFunds || OrderDelivery) && (M->Midnight->Night!=5 || M->Midnight->Seed!=54 || M->Midnight->OpeningFloat!=300))
		{ Fail(TEXT("Supply routes require an isolated fifth-shift card, seed 54, opening float $3.")); return; }
		if(StockCount && (M->Midnight->Night!=5 || M->Midnight->Seed!=(PayrollStock ? 54 : 61) || (PayrollStock && !PayCopy))) { Fail(TEXT("Wrong night-five stock timecard")); return; }
		if(CopyTest && !PayrollStock && (M->Midnight->Night!=6 || M->Midnight->Seed!=47)) { Fail(TEXT("Payroll fixture requires seed 47 and shift six")); return; }
		if(Pests && M->Midnight->Night!=4) { Fail(TEXT("Packrat sweep requires a shift-four timecard")); return; }
		// G-09 (s47.caliche.PestPayScale, default 1) pays 25 cents and $1.25. This route and S47MidnightPestWalk check the d312 $5 and $25,
		// so they hold the switch at 0 for their part; the scaled amounts are checked by FS47MidnightPests::PayScaleSelfTest.
		if(Pests) SetSwitch(TEXT("s47.caliche.PestPayScale"), 0);
		// G-03 (s47.caliche.TurnedAwayReturn) and G-07 (s47.caliche.ReliefCopyHunts) raise a hunt after correct refusals. The routes written
		// before them expect a safe close after correct identifications, so every route except each switch's own holds it at 0.
		if(!ReturnHunt) SetSwitch(TEXT("s47.caliche.TurnedAwayReturn"), 0);
		if(!ReliefHunt) SetSwitch(TEXT("s47.caliche.ReliefCopyHunts"), 0);
		// G-01 (s47.caliche.CopyLeavesWrong) sends served copies to the refuse hopper instead of the road; only its own route keeps it on.
		if(!CopyDepart) SetSwitch(TEXT("s47.caliche.CopyLeavesWrong"), 0);
		if((CopyDepart || PatienceProof) && (M->Midnight->Night!=1 || M->Midnight->Seed!=47)) { Fail(TEXT("Copy-depart and patience routes require night one, seed 47")); return; }
		if((ReturnHunt || ReliefHunt) && (!CopyTest || M->Midnight->Night!=6 || M->Midnight->Seed!=47)) { Fail(TEXT("Return and relief-copy routes require the CopyTest flow on night six, seed 47")); return; }
		if(RampProof && M->Midnight->Night!=9) { Fail(TEXT("Copy-ramp route requires night nine")); return; }
		if(EchoProof && (M->Midnight->Night!=7 || M->Midnight->Seed!=47)) { Fail(TEXT("Echo route requires night seven, seed 47")); return; }
		if(MirrorProof && M->Midnight->Night!=13) { Fail(TEXT("Mirror route requires night 13")); return; }
		if((ClaimProof || CarryProof || WholeShopProof || EasyUseProof || IslandProof) && (M->Midnight->Night!=1 || M->Midnight->Seed!=47)) { Fail(TEXT("Claim, carried-injury, whole-shop, easy-use and island routes require night one, seed 47")); return; }
		if(RetryProof && (M->Midnight->Night!=1 || M->Midnight->Seed!=47 || M->Midnight->Attempt!=0)) { Fail(TEXT("Retry route requires a fresh night one, seed 47, attempt 0")); return; }
		// G-12 (s47.caliche.RetryReshuffle): the routes written before it that retry a night (county wire, order carry, caught, wrong customer)
		// were built on a retry with the same customers, so every route except its own holds it at 0.
		SetSwitch(TEXT("s47.caliche.RetryReshuffle"), RetryProof ? 1 : 0);
		// s47.caliche.HideRooms lets the hunter open back doors and search the washrooms; the hunt routes written before it
		// (backroom pursuit, footsteps, brace, injury, caught, duo) were measured on d316's hunter, so only the hide routes keep it on.
		SetSwitch(TEXT("s47.caliche.HideRooms"), HideProof || HideOn ? 1 : 0);
		if(HideProof && (M->Midnight->Night!=1 || M->Midnight->Seed!=47)) { Fail(TEXT("Hide routes require night one, seed 47")); return; }
		if(TransformProof && (M->Midnight->Night!=5 || M->Midnight->Seed!=47)) { Fail(TEXT("Transform route requires night five, seed 47")); return; }
		if(DeathAnimProof && (M->Midnight->Night!=1 || M->Midnight->Seed!=47)) { Fail(TEXT("Death-anims route requires night one, seed 47")); return; } // DEATHANIM
		if(BinPileProof && (!GoreProof || M->Midnight->Night!=1 || M->Midnight->Seed!=47)) { Fail(TEXT("Bin-pile route requires the gore route on night one, seed 47")); return; } // BINPILE
		if(RestlessProof && (M->Midnight->Night!=2 || M->Midnight->Seed!=47)) { Fail(TEXT("Restless route requires night two, seed 47")); return; }
		if(NightAllProof && (M->Midnight->Night!=5 || M->Midnight->Seed!=47)) { Fail(TEXT("Night-all route requires night five, seed 47")); return; } // D320
		if(NightAllProof && (!M->Midnight->Station || !M->Midnight->Station->DeskRadioOn() || !M->Midnight->Station->UpgradesOn() || !M->Midnight->Station->UvTellsOn() || !S47MidnightLocals40::On() || !M->Midnight->Counter || !M->Midnight->Counter->FortyTonight()))
		{ Fail(TEXT("Night-all route requires D330 and Locals40 switches active")); return; }
		if(GlimpseProof && M->Midnight->Seed!=47) { Fail(TEXT("Glimpse routes require seed 47")); return; }
		if(OddProof && (M->Midnight->Seed!=47 || M->Midnight->Night<3)) { Fail(TEXT("Odd visitor routes require seed 47, night 3 or later")); return; } // S3 Odd
		// G-13 (s47.caliche.ContractEnding): the roster route signs night 13 and expects overtime after it, so it holds the ending at 0.
		// The ending routes run with the ending and the parts of the record it reads switched on.
		if(Roster) SetSwitch(TEXT("s47.caliche.ContractEnding"), 0);
		if(EndingProof)
		{
			for(const TCHAR* Name:{TEXT("s47.caliche.ContractEnding"),TEXT("s47.caliche.WatcherNights"),TEXT("s47.caliche.CopyClaimsAccount")})
				SetSwitch(Name, 1);
			const bool bFixture=M->Midnight->Night==15 && M->Midnight->Seed==47 && M->Midnight->ContractEnd==FS47MidnightShift::EContractEnd::None
				&& (EndingTaken ? (M->Midnight->WatcherStep==3 && M->Midnight->ClosedAtClockIn.Num()==2) : (M->Midnight->WatcherStep==0 && M->Midnight->ClosedAtClockIn.IsEmpty()));
			if(!bFixture) { Fail(TEXT("Ending routes require night 15, seed 47, an open contract; the taken variant two closed accounts and watcher step 3")); return; }
		}
		if(WatcherProof && (M->Midnight->Night!=5 || M->Midnight->Seed!=47 || M->Midnight->WatcherStep!=2))
		{ Fail(TEXT("Watcher route requires night five, seed 47 and a card at watcher step 2")); return; }
		// Each timecard-chain route runs with its own switch on (the default), whatever the profile says.
		for(const auto& [bOwn,Name]:{TPair<bool,const TCHAR*>(ClaimProof,TEXT("s47.caliche.CopyClaimsAccount")),
			TPair<bool,const TCHAR*>(WatcherProof,TEXT("s47.caliche.WatcherNights")),TPair<bool,const TCHAR*>(CarryProof,TEXT("s47.caliche.CarryInjury"))})
			if(bOwn) SetSwitch(Name, 1);
		if((DinerNight || Rating) && M->Midnight->Night!=2) { Fail(TEXT("Diner closure fixture requires shift two")); return; }
		if(TrafficProof && (M->Midnight->Night!=1 || M->Midnight->Seed!=47)) { Fail(TEXT("Traffic route requires night one, seed 47")); return; } // S4 TRAFFIC
		if(Locals40Proof && (M->Midnight->Night!=1 || M->Midnight->Seed!=47)) { Fail(TEXT("Locals40 route requires night one, seed 47")); return; } // LOCALS40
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
		if(D330Proof)
		{
			if(!M->Midnight || !M->Midnight->Station) { Fail(TEXT("D330 Night 2 restore missing Midnight or Station")); return; }
			if(M->Midnight->Night!=2 || M->Midnight->ShopUpgrades!=1 || M->Midnight->Station->ShopUpgrades()!=1 ||
				M->Midnight->Station->MaxRounds()!=8 || M->Midnight->Station->Rounds()!=8 || M->Midnight->BuyShopUpgrade(0))
			{
				Fail(FString::Printf(TEXT("D330 Night 2 restore mismatch (night=%d shiftMask=%d stationMask=%d maxRounds=%d rounds=%d)"),
					M->Midnight->Night,M->Midnight->ShopUpgrades,M->Midnight->Station->ShopUpgrades(),
					M->Midnight->Station->MaxRounds(),M->Midnight->Station->Rounds()));
				return;
			}
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight D330 PASS: desk radio 1420/1230/1090 cycle, UV phosphor note ($0.50), shop upgrade 8-round persist across title to night %d (%d/%d)"),
				M->Midnight->Night,M->Midnight->Station->Rounds(),M->Midnight->Station->MaxRounds());
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
		}
		if(YardRound)
		{
			if(YardStep!=9 || M->Midnight->Night!=4 || M->Midnight->Station->TokenBalance()!=YardWallet+1 ||
				M->Midnight->Station->YardBinView().Figure || M->Midnight->Station->YardBinView().Phase!=0 ||
				!M->Midnight->Station->YardBinView().Present) { Fail(TEXT("Expected the signed token and an ordinary refuse container after the yard visit")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight yard bin PASS: %.1f m on foot to the refuse hopper and back; lid raised, occupant answered, one token, zero till cash; six ordinary customers and signed wallet retained after title"),YardMetres);
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
		}
		if(Legacy)
		{
			if(LegacyStep!=4) { Fail(TEXT("Legacy shop returned to title without signing")); return; }
			BackAtTitle=false; LastMark=NAME_None; ++LegacyStep; Next=Now+.5; return;
		}
		if(OrderCarry)
		{
			BackAtTitle=false; LastMark=NAME_None;
			CarryStep=1;
			return;
		}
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
		if(CopyTest && (CopyStep!=7 || CopyCarbon.IsEmpty() || M->Midnight->SignedPayroll!=CopyCarbon || M->Midnight->Station->PayrollCost()))
		{ Fail(TEXT("Signed payroll carbon did not survive title or was debited on the next shift")); return; }
		if (BuyAlarm && !M->Midnight->bOwnAlarm) { Fail(TEXT("Purchased approach bell missing after title return")); return; }
		if (M->Midnight->HuntsSurvived != (Hunt ? 1 : 0)) { Fail(TEXT("Hunt history did not match the timecard")); return; }
		if (M->Midnight->Night != (Roster ? 14 : StockCount ? 6 : CopyTest ? 7 : Pests ? 5 : (DinerNight || Rating) ? 3 : 2)) { Fail(TEXT("Next shift did not survive a return to title")); return; }
		if(CopyTest)
		{
			const TCHAR* Receipt=PayCopy ? TEXT("second opening claim signed; $1.00 removed from drawer.")
				: TEXT("duplicate punch held against the original; $0.00 paid.");
			if(!CopyCarbon.EndsWith(Receipt)) { Fail(TEXT("Wrong signed payroll disposition on next timecard")); return; }
			if(PayrollStock) UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified night-five ledgers: $1.50 receiving, one hand-stocked pack taken, $1.00 duplicate payroll paid once; signed carbon retained"));
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: signed payroll %s after title, same receipt: %s"),
				PayCopy ? TEXT("paid $1.00") : TEXT("held $0.00"),*M->Midnight->SignedPayroll);
		}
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
		if (Listen && LastStage == int32(Stage::Hunt))
		{
			M->Player->TestMove.Reset();
			M->Player->bTestRun = false;
			M->Player->SetCrouch(false);
		}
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
		const bool PaidPacket=S->Counter->LatestDetail().Contains(TEXT("PAID AT PUMP"));
		if (StockCount && LastPacket!=(PaidPacket ? 1 : (PayrollStock ? 2 : 4)))
		{ Fail(FString::Printf(TEXT("Wrong map receipt on customer %d, paid %d"),LastPacket+1,PaidPacket)); return true; }
		if (!PaidPacket)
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
	const auto Pass=[&](const FString& Line) {
		UE_LOG(LogTemp,Display,TEXT("%s"),*Line);
		Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
	};
	// ---- Loop audit routes (7 Dec) ----
	if(RampProof)
	{
		// G-04 s47.caliche.CopyRamp: night nine has three or four copies and none shows clothes or a wrong turn.
		int32 Copies=0, Tells=0;
		S->Counter->RosterForTest(Copies,Tells);
		if(Copies<3 || Copies>4 || Tells!=0) { Fail(FString::Printf(TEXT("Night-nine roster: %d copies, %d visible tells"),Copies,Tells)); return; }
		Pass(FString::Printf(TEXT("S47 Midnight copy ramp PASS: night %d, %d copies, no visible tells"),S->Night,Copies));
		return;
	}
	if(MirrorProof)
	{
		// G-11 s47.caliche.Night13Mirror: the closing ride on the last contract night wears the clerk's own DESK punch.
		S->Station->CallMorningRide();
		const FString Expected=FString::Printf(TEXT("DESK %03d"),S->Station->PayrollPunch());
		if(S->Station->MorningBadgeForTest()!=Expected || !FS47MidnightStation::RosterResult(13,true).Contains(TEXT("under your own punch")))
		{ Fail(FString::Printf(TEXT("Night-13 driver badge '%s', expected '%s'"),*S->Station->MorningBadgeForTest(),*Expected)); return; }
		Pass(FString::Printf(TEXT("S47 Midnight mirror PASS: night 13 day driver in station coveralls, badge %s"),*Expected));
		return;
	}
	if(EchoProof && S->Stage==Stage::Serving)
	{
		// G-10 s47.caliche.EchoNights: the night-three knock comes back on night seven, with a notice and the clerk's own punch in the answer.
		const auto Bin=S->Station->YardBinView();
		const FString Answer=FS47MidnightStation::BinAnswer(7,S->Station->PayrollPunch(),true);
		if(!Bin.Present || Bin.Phase!=2 || !S->Station->NoticeText().Contains(TEXT("knocking in the blue refuse hopper again"))
			|| !Answer.Contains(FString::Printf(TEXT("DESK %03d"),S->Station->PayrollPunch())))
		{ Fail(FString::Printf(TEXT("Night-seven refuse hopper: present %d, phase %d"),Bin.Present,Bin.Phase)); return; }
		Pass(FString::Printf(TEXT("S47 Midnight echo PASS: night 7 knock in the refuse hopper, notice posted, answer carries DESK %03d"),S->Station->PayrollPunch()));
		return;
	}
	if(PatienceProof && S->Stage==Stage::Serving && S->Counter->HasCustomer() && S->Counter->Completed()==0)
	{
		// G-08 s47.caliche.LocalPatience: the first customer of night one is a local; a fifth different question tries their patience.
		if(M->UI->Modal()) M->UI->Close();
		for(A Question:{A::Inspect,A::AskRoute,A::AskAccount,A::CheckHands,A::CheckFace,A::CheckClothes})
			if(!S->Counter->Choose(Question)) { Fail(TEXT("Counter refused a driver question")); return; }
		if(S->Counter->DistinctDriverChecks()<5 || !S->Counter->LocalOutOfPatience() || !S->Counter->LatestDetail().Contains(TEXT("drum their fingers")))
		{ Fail(FString::Printf(TEXT("Local kept patience after %d questions: %s"),S->Counter->DistinctDriverChecks(),*S->Counter->LatestDetail())); return; }
		Pass(FString::Printf(TEXT("S47 Midnight patience PASS: first local lost patience after %d different questions"),S->Counter->DistinctDriverChecks()));
		return;
	}
	static int32 ShopStep=0, ShopCarton=0;
	if(WholeShopProof && S->Stage==Stage::Serving)
	{
		// s47.caliche.WholeShop: night one leaves day-shift gaps in the snacks only. One carton from the stockroom rack fills them,
		// the motor shelf refuses it, a section case is paid from the shop funds and the sections are carried on the timecard.
		// The first customer may reach the till meanwhile; any snack units in that basket are held at the till and stay a gap.
		if(M->UI->Modal()) M->UI->Close();
		const FS47MidnightShelves& Shop=S->Station->ShelvesForTest();
		LastProgress=Now;
		auto SnacksAtTill=[&]() {
			int32 Held=0;
			if(S->Station->AtCounter()) for(const FS47CheckoutLine& Line:S->Counter->Basket()) Held+=FS47MidnightShelves::SectionOf(Line.Product)==1;
			return Held;
		};
		const int32 Nuts=FS47MidnightShelves::FacingOf(ES47Product::Peanuts), Gum=FS47MidnightShelves::FacingOf(ES47Product::MintGum);
		switch(ShopStep)
		{
		case 0:
			if(!FS47MidnightShelves::Enabled() || Shop.DayTaken()!=3 || Shop.Gaps(1)<=0 || Shop.CartonSection()>=0 ||
				!S->Station->SectionTagForTest(Nuts).Contains(TEXT("PEANUTS")) || !S->Station->SectionTagForTest(Gum).Contains(TEXT("/ 6")))
			{ Fail(FString::Printf(TEXT("Night-one whole shop: day shift %d, snack gaps %d, tag '%s'"),Shop.DayTaken(),Shop.Gaps(1),*S->Station->SectionTagForTest(Nuts))); return; }
			Shot(TEXT("whole-shop-before"));
			++ShopStep; return;
		case 1:
			if(Use(TEXT("SectionCartonSnacks"),TEXT("Fill SNACKS carton"))) ++ShopStep;
			return;
		case 2:
			ShopCarton=Shop.CartonLeft();
			if(S->Station->HeldSectionForTest()!=1 || Shop.CartonSection()!=1 || ShopCarton<=0 || ShopCarton>FS47MidnightShelves::CartonCapacity)
			{ Fail(FString::Printf(TEXT("Snack carton not in hand: held %d, carton %d, %d units"),S->Station->HeldSectionForTest(),Shop.CartonSection(),ShopCarton)); return; }
			++ShopStep; return;
		case 3:
			if(Use(TEXT("SectionMotor"),TEXT("Wrong shelf"))) ++ShopStep;
			return;
		case 4:
			if(S->Station->HeldSectionForTest()!=1 || Shop.CartonLeft()!=ShopCarton || Shop.CartonsShelved())
			{ Fail(TEXT("The motor shelf took units from the snack carton")); return; }
			++ShopStep; return;
		case 5:
			if(Shop.CartonSection()>=0) { Use(TEXT("SectionSnacks"),TEXT("Stock SNACKS shelf")); return; }
			if(S->Station->HeldSectionForTest()!=INDEX_NONE || Shop.CartonsShelved()!=1 || Shop.Gaps(1)!=SnacksAtTill() ||
				(!SnacksAtTill() && (!S->Station->SectionTagForTest(Nuts).Contains(TEXT("4 / 4")) || !S->Station->SectionTagForTest(Gum).Contains(TEXT("6 / 6")))))
			{ Fail(FString::Printf(TEXT("Snack shelf after the carton: %d gaps, %d at the till, tag '%s'"),Shop.Gaps(1),SnacksAtTill(),*S->Station->SectionTagForTest(Nuts))); return; }
			Shot(TEXT("whole-shop-stocked"));
			++ShopStep; return;
		case 6:
		{
			const int32 Debit=S->Station->GroceryOrderCost(), Funds=S->BuyingCash(), Case=FS47MidnightShelves::Sections[2].CaseCents;
			if(!S->Station->OrderSection(2) || S->Station->OrderSection(2) || !S->Station->SectionOrdered(2) ||
				S->Station->GroceryOrderCost()!=Debit+Case || S->BuyingCash()!=Funds-Case)
			{ Fail(TEXT("Motor case was not paid from the shop funds once")); return; }
			const FS47MidnightStockTake Close=S->Station->ClosingStock();
			auto Handover=S47J::New();
			S47MidnightShelfSave::Write(Handover,Close.Sections);
			FS47MidnightShelfTake Carried;
			S47MidnightShelfSave::Read(Handover,Carried);
			FS47MidnightShelves NextNight;
			int32 Expected=0;
			for(int32 F=FS47MidnightShelves::Sections[2].First;F<FS47MidnightShelves::Sections[2].First+FS47MidnightShelves::Sections[2].Count;++F)
				Expected+=FMath::Min(int32(FS47MidnightShelves::BackCapacity),Carried.Back[F]+FS47MidnightShelves::Sections[2].CaseUnits);
			if(!Carried.Recorded || Carried.Shelf!=Close.Sections.Shelf || Carried.OrderMask!=(1<<2) || !NextNight.Open(Carried)) { Fail(TEXT("Sections did not survive the timecard")); return; }
			NextNight.DayShift(47,2);
			if(NextNight.BackIn(2)!=Expected || NextNight.OrderedMask()) { Fail(FString::Printf(TEXT("Motor case on the next van: %d in the stockroom, expected %d"),NextNight.BackIn(2),Expected)); return; }
			Pass(FString::Printf(TEXT("S47 Midnight whole shop PASS: night 1 day shift left %d snack gaps; one %d-unit carton from the stockroom rack, refused at the motor shelf, shelved; %d held at the till; motor case $%d.%02d from shop funds; sections carried on the timecard"),
				ShopCarton+SnacksAtTill(),ShopCarton,SnacksAtTill(),Case/100,Case%100));
			return;
		}
		default: return;
		}
	}
	if(CopyDepart && S->Stage==Stage::Prepare)
	{
		// G-01 s47.caliche.CopyLeavesWrong: every served copy stands by the refuse hopper with two red eyes; every local left by the road.
		int32 Road=0, Bin=0, Watchers=0, Eyes=0;
		double Farthest=0.;
		S->Station->CopyDepartForTest(Road,Bin,Watchers,Eyes,Farthest);
		if(M->UI->Modal()) M->UI->Close();
		if(Road+Bin<S->Counter->Completed()) return; // the last shopper is still walking
		const int32 Admitted=S->Counter->EscapedAliens();
		if(Admitted<1 || Bin!=Admitted || Watchers!=Admitted || Eyes!=2*Admitted || Road!=S->Counter->Completed()-Admitted || Farthest>3.5)
		{ Fail(FString::Printf(TEXT("Copy departures: admitted %d, road %d, hopper %d, watchers %d, eyes %d, farthest %.2f m"),Admitted,Road,Bin,Watchers,Eyes,Farthest)); return; }
		Shot(TEXT("copy-depart-eyes"));
		Pass(FString::Printf(TEXT("S47 Midnight copy depart PASS: %d served copies stand by the refuse hopper with %d red eyes, farthest %.2f m, %d locals left by the road"),Admitted,Eyes,Farthest,Road));
		return;
	}
	// LOCALS40: each customer's look at the counter, in order; at the closing sheet it must match what the station dressed, with a
	// county photo taken in the game for every face that came.
	static TArray<int32> Locals40Looks;
	static bool Locals40LocalShot=false, Locals40CopyShot=false, Locals40CopySeen=false, Locals40LocalSeen=false;
	if(Locals40Proof && S->Counter->HasCustomer() && Locals40Looks.Num()==S->Counter->Completed()) Locals40Looks.Add(S->Counter->ObservedAppearance());
	// A close picture at the till: the first new local, dressed, and the first copy with its one wrong part (the station's own light).
	if(Locals40Proof && S->Counter->HasCustomer() && S->Station->AtCounter())
	{
		const int32 Look=S->Counter->ObservedAppearance();
		const bool bShots=ShotDir.StartsWith(TEXT("/tmp/"));
		if(Look>=S47MidnightLocals40::Count && !Locals40CopySeen)
		{
			Locals40CopySeen=true;
			Locals40CopyShot=!bShots || S47MidnightLocals40::CloseShotForTest(ShotDir/FString::Printf(TEXT("locals40-close-copy-%s.png"),S47MidnightLocals40::WrongName(S47MidnightLocals40::LookWrong(Look))).Replace(TEXT(" "),TEXT("-")));
		}
		else if(Look>=S47MidnightLocals40::OldCount && Look<S47MidnightLocals40::Count && !Locals40LocalSeen)
		{
			Locals40LocalSeen=true;
			Locals40LocalShot=!bShots || S47MidnightLocals40::CloseShotForTest(ShotDir/TEXT("locals40-close-local.png"));
		}
	}
	if(Locals40Proof && S->Stage==Stage::Report)
	{
		const auto& Dressed=S47MidnightLocals40::RouteStats();
		int32 New=0, Photos=0;
		TArray<FString> Faces;
		for(int32 Look:Locals40Looks)
		{
			const int32 Account=S47MidnightLocals40::LookAccount(Look);
			New+=Account>=S47MidnightLocals40::OldCount; Photos+=S47MidnightLocals40::HasTakenPhoto(Account);
			Faces.Add(FS47MidnightCounter::AccountLabel(Account)+(Look>=S47MidnightLocals40::Count ? FString(TEXT(" (wrong ")) + S47MidnightLocals40::WrongName(S47MidnightLocals40::LookWrong(Look)) + TEXT(")") : FString()));
		}
		bool bWorn=Dressed.PartsMade.Num()==Dressed.Dressed.Num();
		for(int32 I=0;bWorn && I<Dressed.Dressed.Num();++I)
			if(S47MidnightLocals40::LookAccount(Dressed.Dressed[I])>=S47MidnightLocals40::OldCount || Dressed.Dressed[I]>=S47MidnightLocals40::Count) bWorn&=Dressed.PartsMade[I]>0;
		if(!S->Counter->FortyTonight() || Locals40Looks.Num()!=S->Counter->Completed() || Dressed.Dressed!=Locals40Looks || New<1 || Photos!=Locals40Looks.Num()
			|| !bWorn || !Locals40CopySeen || !Locals40CopyShot || (Locals40LocalSeen && !Locals40LocalShot))
		{ Fail(FString::Printf(TEXT("Locals40: forty %d, looks %d of %d tickets, dressed %d, parts on every new local and copy %d, new locals %d, photos taken %d (refused %d), copy seen %d, close shots local %d copy %d: %s"),
			S->Counter->FortyTonight(),Locals40Looks.Num(),S->Counter->Completed(),Dressed.Dressed.Num(),bWorn,New,Photos,Dressed.PhotoFails,Locals40CopySeen,Locals40LocalShot,Locals40CopyShot,
			*FString::Join(Faces,TEXT(", ")))); return; }
		Shot(TEXT("locals40-sheet"));
		Pass(FString::Printf(TEXT("S47 Midnight locals40 PASS: night %d, %d customers (%d new locals), %d parts worn, %d county photos taken in the game (%d this night's faces); %s"),
			S->Night,Locals40Looks.Num(),New,Dressed.Parts,Dressed.Photos,Photos,*FString::Join(Faces,TEXT(", "))));
		return;
	}
	if(NightAllProof && S->Stage==Stage::Report)
	{
		// D320 night-all: the night reached the closing sheet with all round-3 and D330 switches on. The driver stays at the till between
		// its own counter steps (it only acts with a customer AtCounter), so the restless clocks rarely run; the counts show what happened.
		int32 Parked=0, Bells=0, Takes=0, Turns=0, Patches=0, Glimpses=0;
		S->Station->NightAllForTest(Parked,Bells,Takes,Turns,Patches,Glimpses);
		// D320/Bolke 21C: require a signed closing sheet, full 6-ticket roster, >= 3 chores, >= 1 parked car, D330 CVars, and Locals40 active.
		if(!S->bPassed || S->bCaught || S->bAbandoned
			|| S->Counter->Completed()!=FS47MidnightCounter::CustomersPerShift
			|| S->Station->WorkDone()<3
			|| Parked<1
			|| !S->Station->DeskRadioOn() || !S->Station->UpgradesOn() || !S->Station->UvTellsOn()
			|| !S47MidnightLocals40::On() || !S->Counter->FortyTonight())
		{
			Fail(FString::Printf(TEXT("Night-all: passed %d caught %d abandoned %d tickets %d/%d work %d parked %d net %d quota %d radio %d upgrades %d uv %d locals40 %d forty %d"),
				int32(S->bPassed),int32(S->bCaught),int32(S->bAbandoned),S->Counter->Completed(),FS47MidnightCounter::CustomersPerShift,S->Station->WorkDone(),Parked,
				S->NetTill(),S->Counter->QuotaCents(),int32(S->Station->DeskRadioOn()),int32(S->Station->UpgradesOn()),int32(S->Station->UvTellsOn()),
				int32(S47MidnightLocals40::On()),int32(S->Counter->FortyTonight())));
			return;
		}
		Shot(TEXT("night-all-sheet"));
		Pass(FString::Printf(TEXT("S47 Midnight night-all PASS: night %d to the closing sheet (signed), %d tickets, %d cars parked, %d desk bells, %d shelf takes, %d turns, %d blood patches left, %d glimpses, forty locals, hunt %s"),
			S->Night,S->Counter->Completed(),Parked,Bells,Takes,Turns,Patches,Glimpses,
			S->Station->HuntActive() ? TEXT("running") : TEXT("over or none")));
		return;
	}
	if(TrafficProof && S->Stage==Stage::Close)
	{
		// S4 TRAFFIC: every customer came by car; the beams crossed the shop windows; the locals drove off, the copies' cars stand and the
		// morning's audit note names them. Waits on the closing stage until the last car is gone.
		int32 Parked=0, DroveOff=0, Standing=0, Sweeps=0, Dark=0, Passed=0, LotFull=0;
		bool bQuiet=false;
		S->Station->TrafficForTest(Parked,DroveOff,Standing,Sweeps,Dark,Passed,LotFull,bQuiet);
		if(!bQuiet) return;
		const FString Note=S->Station->TrafficAuditNote();
		// D320: a copy's empty car keeps its bay all night (three bays, the last customer never at pump 1), so with two copies the
		// next customers walk up from the road; they count with the cars, and a full lot needs a car left standing.
		if(Parked+LotFull<FS47MidnightCounter::CustomersPerShift-1 || (LotFull>0 && Standing<1) || Sweeps+Dark<Parked-1 || DroveOff+Standing!=Parked || Standing<1 || Dark+Sweeps<1
			|| Note.Contains(TEXT("Audit note"))!=(Standing>0) || Note.Contains(TEXT("47")))
		{ Fail(FString::Printf(TEXT("Traffic: parked %d, walked up to a full lot %d, drove off %d, left %d, sweeps %d, dark %d, note '%s'"),Parked,LotFull,DroveOff,Standing,Sweeps,Dark,*Note)); return; }
		// PLAY-1208 (traffic-1208): night 1 clean, no car came in dark; every car left standing towed, the fee in the note and off the till
		const bool bClean=S47MidnightTraffic::CleanFirstNightOn(), bTow=S47MidnightTraffic::TowFeeOn();
		const int32 Towed=S->Station->TrafficTowedCars();
		if((bClean && Dark!=0) || (bTow && (Towed<1 || Towed>Standing || S->Station->TrafficTowCents()!=Towed*S47MidnightTraffic::TowFeeCents || !Note.Contains(TEXT("Towed:")) || Note.Contains(TEXT("$"))))
			|| (!bTow && S->Station->TrafficTowCents()!=0))
		{ Fail(FString::Printf(TEXT("Traffic PLAY-1208: clean %d dark %d, tow %d fee %d cents for %d copies' cars towed of %d standing, note '%s'"),bClean,Dark,bTow,S->Station->TrafficTowCents(),Towed,Standing,*Note)); return; }
		Shot(TEXT("traffic-morning"));
		Pass(FString::Printf(TEXT("S47 Midnight traffic PASS: night %d, %d cars parked, %d swept the shop windows, %d came in dark, %d drove off, %d left standing for the morning, %d walked up to a full lot, %d passed by; %s"),
			S->Night,Parked,Sweeps,Dark,DroveOff,Standing,LotFull,Passed,*Note.Replace(TEXT("\n"),TEXT(" / "))));
		return;
	}
	static bool ReliefSheetOpen=false;
	if(ReliefHunt && S->Station->ReliefWaitingForTest() && ((S->Stage==Stage::BetweenVisits && !M->UI->Modal()) || ReliefSheetOpen))
	{
		// G-07: sign in the relief whatever its badge says. Seed 47 on night six shows the wrong badge.
		// Only between visits, so the counter's own sheets are never taken over.
		if(!ReliefSheetOpen) { ReliefSheetOpen=Use(TEXT("Relief"),TEXT("relief worker")); return; }
		if(!M->UI->Modal()) { ReliefSheetOpen=false; return; }
		if(!Click(TEXT("Sign the visitor into the service bay"))) return;
		ReliefSheetOpen=false;
		if(!S->Station->EventsReport().Contains(TEXT("an alien in station uniform gained access"))) { Fail(TEXT("Relief-copy fixture needs a wrong badge")); return; }
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight relief copy: wrong badge signed into the service bay"));
		return;
	}
	if((ReturnHunt || ReliefHunt) && (S->Stage==Stage::Prepare || S->Stage==Stage::Hunt))
	{
		// G-03 / G-07: every copy at the till was turned away, yet the closing gate raises a hunt with one body.
		if(M->UI->Modal()) M->UI->Close();
		if(S->Counter->EscapedAliens()!=0 || S->Counter->AliensStopped()!=0) { Fail(TEXT("Hunt-chain route admitted or shot a copy at the till")); return; }
		if(ReturnHunt && S->Counter->ReturningCopies()<2) { Fail(TEXT("Fewer than two copies turned away")); return; }
		if(ReliefHunt && !S->Station->ReliefCopyInside() && S->Stage==Stage::Prepare) { Fail(TEXT("Relief copy is not standing in the service bay")); return; }
		if(S->Stage==Stage::Prepare) return;
		const double FromBay=FVector2D::Distance(S->Station->HunterAtForTest(),FS47MidnightStation::ServiceBayInsideForTest());
		if(S->Station->HuntThreatsForTest()!=1 || S->Station->HuntExtraThreats()!=1 || (ReliefHunt && FromBay>1.2))
		{ Fail(FString::Printf(TEXT("Hunt chain: %d threats, %d extra, hunter %.2f m from the bay"),S->Station->HuntThreatsForTest(),S->Station->HuntExtraThreats(),FromBay)); return; }
		Shot(ReliefHunt ? TEXT("relief-copy-hunt") : TEXT("returning-copy-hunt"));
		if(ReturnHunt) Pass(FString::Printf(TEXT("S47 Midnight return PASS: %d copies turned away on night %d, one came back after closing, hunt with one body"),S->Counter->ReturningCopies(),S->Night));
		else Pass(FString::Printf(TEXT("S47 Midnight relief copy PASS: every till copy stopped, hunt starts with one body %.2f m from the service bay"),FromBay));
		return;
	}
	// ---- Timecard chain routes (7 Dec): G-02, G-05, G-06 ----
	const auto CardOnDisk=[&]() { FString Text; FFileHelper::LoadFileToString(Text,*S->ProfileFile()); return S47J::Read(Text); };
	// Ring up every remaining visit through the counter's own choices (copies included), keep unreceipted maps, then sign.
	const auto SignByLedger=[&]() {
		if(M->UI->Modal()) M->UI->Close();
		while(S->Counter->Completed()<FS47MidnightCounter::CustomersPerShift)
		{
			if(!S->Counter->HasCustomer() && !S->Counter->BeginCustomer()) return false;
			if(S->Counter->MapPacket()==ES47MapPacket::WithoutReceipt && !S->Counter->Choose(A::HoldPacket)) return false;
			while(S->Counter->Choose(A::Scan)) {}
			if(!S->Counter->Choose(A::Serve)) return false;
		}
		S->Finish(false);
		return S->bPassed && S->Stage==Stage::Report;
	};
	const auto ChainLine=[&](const FString& Text,bool bInk) {
		return S->TimecardChainLines().ContainsByPredicate([&](const TPair<FString,bool>& Row) { return Row.Key.Contains(Text) && Row.Value==bInk; });
	};
	const bool OnFloor=S->Stage==Stage::BetweenVisits || S->Stage==Stage::Serving;
	const int32 AccountCount=FS47MidnightCounter::FindAccounts(FString()).Num();
	if(ClaimProof)
	{
		// G-02 s47.caliche.CopyClaimsAccount: night one signed with every copy served; the night-two card closes those faces.
		if(ChainStep==0 && OnFloor)
		{
			if(!SignByLedger()) { Fail(TEXT("Ledger sign-off did not pass night one")); return; }
			ChainClaims=S->DeathNotices;
			// Read tonight's counts now: "Work the next shift" starts a new roster and clears them.
			ChainServed=S->Counter->EscapedAliens();
			const int32 Faces=S->Counter->ServedCopyFacesForTest();
			const int32 Room=FMath::Max(0,S->Counter->LivingAccounts()-FS47MidnightCounter::MinLivingAccounts);
			const auto Saved=CardOnDisk();
			const TArray<FString> SavedClosed=S47J::Strs(Saved,TEXT("closedAccounts"));
			// One claim per distinct face a served copy wore, bounded by the accounts that must stay open; never more, never fewer.
			bool Closed=!ChainClaims.IsEmpty() && ChainClaims.Num()==FMath::Min(Faces,Room) && Faces<=ChainServed && S47J::Strs(Saved,TEXT("deathNotices"))==ChainClaims
				&& AccountCount-SavedClosed.Num()>=FS47MidnightCounter::MinLivingAccounts;
			for(const FString& Account:ChainClaims) Closed&=SavedClosed.Contains(Account) && S->ClosedAtClockIn.Contains(Account);
			if(!Closed) { Fail(FString::Printf(TEXT("Signed card: %d copies served, %d distinct faces, room %d, claimed [%s], closed on card [%s]"),ChainServed,Faces,Room,
				*FString::Join(ChainClaims,TEXT(",")),*FString::Join(SavedClosed,TEXT(",")))); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight copy claims: night one signed, %d copies served, claimed %s"),S->Counter->EscapedAliens(),*FString::Join(ChainClaims,TEXT(",")));
			++ChainStep; return;
		}
		if(ChainStep==1 && S->Stage==Stage::Report) { if(Click(TEXT("Work the next shift"))) ++ChainStep; return; }
		if(ChainStep==2 && S->Stage==Stage::Timecard && S->Night==2)
		{
			const auto Carried=[&](const TCHAR* When) {
				bool Ok=S->DeathNotices==ChainClaims && S->Counter->LivingAccounts()==AccountCount-S->ClosedAtClockIn.Num()
					&& S->Counter->LivingAccounts()>=FS47MidnightCounter::MinLivingAccounts;
				for(const FString& Account:ChainClaims)
				{
					const TArray<int32> File=FS47MidnightCounter::FindAccounts(Account);
					Ok&=File.Num()==1 && S->Counter->IsDeceased(File[0]) && S->Counter->AccountFile(File[0]).Contains(TEXT("DECEASED"))
						&& ChainLine(FS47MidnightCounter::DeathNotice(Account),true);
				}
				if(!Ok) Fail(FString::Printf(TEXT("Night-two card %s: notices [%s], living %d"),When,*FString::Join(S->DeathNotices,TEXT(",")),S->Counter->LivingAccounts()));
				return Ok;
			};
			if(!Carried(TEXT("after signing"))) return;
			S->Begin(); // what Continue does: read the card from disk
			if(S->Night!=2 || !Carried(TEXT("after reload"))) { if(S->Night!=2) Fail(TEXT("Reload did not return to night two")); return; }
			Shot(TEXT("copy-claims-timecard"));
			Pass(FString::Printf(TEXT("S47 Midnight copy claims PASS: night 1 signed with %d served copies, %s closed with the signature, death notice on the night-2 timecard and after reload, %d of %d accounts still open"),
				ChainServed,*FString::Join(ChainClaims,TEXT(",")),S->Counter->LivingAccounts(),AccountCount));
			return;
		}
		if(ChainStep>0) return;
	}
	static FString EndingBadge;
	static int32 EndingThreats=0, EndingExtra=0, EndingMarks=-1;
	if(EndingProof)
	{
		// G-13 s47.caliche.ContractEnding: work the final night through the ledger (the clean card turns every copy away, the taken card
		// rings them all up), let the real closing gate take the audit, start the finale hunt, call the morning ride and sign.
		using EEnd=FS47MidnightShift::EContractEnd;
		const EEnd Want=EndingTaken ? EEnd::Taken : EEnd::Clean;
		const TCHAR* WantName=EndingTaken ? TEXT("taken") : TEXT("clean");
		if(ChainStep==0 && OnFloor)
		{
			if(M->UI->Modal()) M->UI->Close();
			while(S->Counter->Completed()<FS47MidnightCounter::CustomersPerShift)
			{
				if(!S->Counter->HasCustomer() && !S->Counter->BeginCustomer()) { Fail(TEXT("Final night ran out of customers")); return; }
				if(S->Counter->MapPacket()==ES47MapPacket::WithoutReceipt && !S->Counter->Choose(A::HoldPacket)) { Fail(TEXT("Could not hold a map packet")); return; }
				if(!EndingTaken && S->Counter->CurrentCopyForTest()) { if(!S->Counter->Choose(A::Refuse)) { Fail(TEXT("Could not turn a copy away")); return; } continue; }
				while(S->Counter->Choose(A::Scan)) {}
				if(!S->Counter->Choose(A::Serve)) { Fail(TEXT("Could not ring up a visit")); return; }
			}
			S->OpenClosingGate();
			EndingMarks=S->FinaleMarks;
			if(S->Stage!=Stage::Prepare || EndingMarks<0 || FS47MidnightStation::HandedOverClean(EndingMarks)==EndingTaken)
			{ Fail(FString::Printf(TEXT("Closing gate on the final night: stage %d, audit %d marks, expected %s"),int32(S->Stage),EndingMarks,WantName)); return; }
			// The audit's parts are frozen with the count, and the sheet lists only what counts.
			const auto& Frozen=S->FinaleRecord;
			if(!Frozen.bSet || FS47MidnightStation::DeskMarks(Frozen.Closed,Frozen.Step,Frozen.Reliefs,Frozen.Shots,Frozen.Struck)!=EndingMarks
				|| S->AuditLines(EndingMarks).Last().Contains(TEXT("Hunts survived")) || Frozen.Shots>FS47MidnightStation::MaxPistolCredit)
			{ Fail(FString::Printf(TEXT("Frozen audit record disagrees with %d marks: %s"),EndingMarks,*S->AuditLines(EndingMarks).Last())); return; }
			S->BeginHunt();
			EndingThreats=S->Station->HuntThreatsForTest(); EndingExtra=S->Station->HuntExtraThreats();
			const FVector2D Start=FS47MidnightStation::WatcherHuntStart(S->WatcherStep,FS47MidnightStation::WatcherCameraOnly(15));
			if(EndingExtra!=FS47MidnightStation::FinaleThreats(EndingMarks) || EndingThreats!=S->Counter->EscapedAliens()+EndingExtra
				|| !S->Station->HunterAtForTest().Equals(Start,.05))
			{ Fail(FString::Printf(TEXT("Finale hunt: %d threats, %d from the audit, hunter at %.2f,%.2f, expected %.2f,%.2f"),EndingThreats,EndingExtra,
				S->Station->HunterAtForTest().X,S->Station->HunterAtForTest().Y,Start.X,Start.Y)); return; }
			Shot(EndingTaken ? TEXT("ending-taken-hunt") : TEXT("ending-clean-hunt"));
			// The hunt itself is proved by the hunt routes; here it is cut short so the route reaches the morning ride.
			S->SetStage(Stage::Close,6*60);
			EndingBadge=S->Station->MorningBadgeForTest();
			const FString Punch=FString::Printf(TEXT("DESK %03d"),S->Station->PayrollPunch());
			if(EndingTaken ? EndingBadge!=Punch : !EndingBadge.IsEmpty()) { Fail(FString::Printf(TEXT("Morning driver badge '%s', punch %s"),*EndingBadge,*Punch)); return; }
			S->Finish(false);
			const auto Saved=CardOnDisk();
			if(!S->bPassed || S->ContractEnd!=Want || S47J::Int(Saved,TEXT("night"))!=15 || S47J::Str(Saved,TEXT("contractEnd"))!=WantName || S47J::Int(Saved,TEXT("auditMarks"),-1)!=EndingMarks
				|| S47J::Nums(Saved,TEXT("auditRecord")).Num()!=5)
			{ Fail(FString::Printf(TEXT("Signed final night: passed %d, card night %d, contractEnd '%s', auditMarks %d"),S->bPassed,S47J::Int(Saved,TEXT("night")),*S47J::Str(Saved,TEXT("contractEnd")),S47J::Int(Saved,TEXT("auditMarks"),-1))); return; }
			Shot(EndingTaken ? TEXT("ending-taken-sheet") : TEXT("ending-clean-sheet"));
			++ChainStep; Next=Now+.6; return;
		}
		if(ChainStep==1 && S->Stage==Stage::Report)
		{
			S->Begin(); // what Continue does: read the card from disk
			const auto& Reread=S->FinaleRecord;
			if(S->Stage!=Stage::Report || S->Night!=15 || S->ContractEnd!=Want || S->FinaleMarks!=EndingMarks || !M->UI->Modal() || !Reread.bSet
				|| FS47MidnightStation::DeskMarks(Reread.Closed,Reread.Step,Reread.Reliefs,Reread.Shots,Reread.Struck)!=EndingMarks)
			{ Fail(FString::Printf(TEXT("Continue on a closed contract: stage %d, night %d, marks %d"),int32(S->Stage),S->Night,S->FinaleMarks)); return; }
			++ChainStep; Next=Now+.6; return;
		}
		if(ChainStep==2 && S->Stage==Stage::Report) { if(Click(TEXT("Start a new contract"))) ++ChainStep; return; }
		if(ChainStep==3 && S->Stage==Stage::Timecard)
		{
			const auto Saved=CardOnDisk();
			if(S->Night!=1 || S->ContractEnd!=EEnd::None || S->WatcherStep!=0 || !S->ClosedAtClockIn.IsEmpty() || S47J::Int(Saved,TEXT("night"))!=1
				|| S47J::Has(Saved,TEXT("contractEnd")) || S47J::Has(Saved,TEXT("watcherStep")) || !S47J::Strs(Saved,TEXT("closedAccounts")).IsEmpty())
			{ Fail(FString::Printf(TEXT("New contract: night %d, card night %d"),S->Night,S47J::Int(Saved,TEXT("night")))); return; }
			Pass(FString::Printf(TEXT("S47 Midnight contract ending PASS: %s, night 15 audit %d marks, finale hunt %d threats (%d from the audit), day driver badge '%s', card contractEnd=%s, Continue reopened the closed contract, new contract on night 1"),
				WantName,EndingMarks,EndingThreats,EndingExtra,*EndingBadge,WantName));
			return;
		}
		if(ChainStep>0) return;
	}
	static FString RetryKeys[2];
	if(RetryProof)
	{
		// G-12 s47.caliche.RetryReshuffle: lose night one, retry it and read a new roster; Continue on the same attempt draws it again.
		if(ChainStep==0 && OnFloor)
		{
			RetryKeys[0]=S->Counter->RosterKey();
			if(M->UI->Modal()) M->UI->Close();
			S->Finish(true);
			if(S->Stage!=Stage::Report || S->bPassed || S->Attempt!=1 || S47J::Int(CardOnDisk(),TEXT("attempt"))!=1 || S47J::Int(CardOnDisk(),TEXT("night"))!=1)
			{ Fail(FString::Printf(TEXT("Lost night one: attempt %d, card attempt %d, card night %d"),S->Attempt,S47J::Int(CardOnDisk(),TEXT("attempt")),S47J::Int(CardOnDisk(),TEXT("night")))); return; }
			++ChainStep; return;
		}
		if(ChainStep==1 && S->Stage==Stage::Report) { if(Click(TEXT("Retry this shift"))) ++ChainStep; return; }
		if(ChainStep==2 && S->Stage==Stage::Timecard && S->Night==1)
		{
			RetryKeys[1]=S->Counter->RosterKey();
			if(RetryKeys[1]==RetryKeys[0] || !ChainLine(TEXT("Attempt 2 at this shift"),true))
			{ Fail(FString::Printf(TEXT("Retried roster [%s] against attempt 0 [%s]"),*RetryKeys[1],*RetryKeys[0])); return; }
			S->Begin(); // what Continue does: read the card from disk
			if(S->Night!=1 || S->Attempt!=1 || S->Counter->RosterKey()!=RetryKeys[1] || !ChainLine(TEXT("Attempt 2 at this shift"),true))
			{ Fail(FString::Printf(TEXT("Reload of attempt 1: night %d, attempt %d, roster [%s]"),S->Night,S->Attempt,*S->Counter->RosterKey())); return; }
			Shot(TEXT("retry-reshuffle-timecard"));
			Pass(FString::Printf(TEXT("S47 Midnight retry reshuffle PASS: night 1 lost, card attempt 1, retry roster [%s] differs from attempt 0 [%s], reload of attempt 1 draws the same roster"),
				*RetryKeys[1],*RetryKeys[0]));
			return;
		}
		if(ChainStep>0) return;
	}
	if(WatcherProof)
	{
		// G-05 s47.caliche.WatcherNights: a card at step 2 puts the eyes outside the till window; a look brings them to the door.
		const int32 Want=WatcherAway ? 2 : 3;
		const auto Bin=S->Station->YardBinView();
		const bool Watching=Bin.Present && Bin.Figure && Bin.EyesOnly && Bin.Phase==1;
		if(ChainStep==0 && OnFloor)
		{
			if(!Watching) return; // the eyes come with the first visit
			const FVector2D Window=FS47MidnightStation::WatcherSpot(2,false);
			if(!Bin.At.Equals(Window,.05)) { Fail(FString::Printf(TEXT("Step-2 eyes at %.2f,%.2f, expected the till window %.2f,%.2f"),Bin.At.X,Bin.At.Y,Window.X,Window.Y)); return; }
			if(!WatcherAway)
			{
				if(ChainSince==0.)
				{
					// Step out on the forecourt 4.2 m east of the eyes and look straight at them.
					if(M->UI->Modal()) M->UI->Close();
					auto* W=M->Player.Get();
					W->Place(Window.X+4.2,Window.Y,0.);
					const double Floor=W->GroundAt(Window.X,Window.Y,5.3);
					const FVector D=FVector(Window.X,Floor+.9,Window.Y)-FVector(W->Pos.X,W->FloorY+W->Eye,W->Pos.Z);
					W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
					ChainSince=Now; return;
				}
				if(!S->Station->WatcherSeenTonight())
				{
					if(Now-ChainSince>4.) Fail(TEXT("Looked at the eyes outside the till window for four seconds without it counting"));
					return;
				}
				Shot(TEXT("watcher-seen-step-2"));
			}
			if(!WatcherAway==!S->Station->WatcherSeenTonight()) { Fail(TEXT("Unseen route counted a look")); return; }
			if(!SignByLedger()) { Fail(TEXT("Ledger sign-off did not pass night five")); return; }
			if(S->WatcherStep!=Want || S47J::Int(CardOnDisk(),TEXT("watcherStep"))!=Want)
			{ Fail(FString::Printf(TEXT("Signed watcher step %d, card %d, expected %d"),S->WatcherStep,S47J::Int(CardOnDisk(),TEXT("watcherStep")),Want)); return; }
			ChainSince=0.; ++ChainStep; return;
		}
		if(ChainStep==1 && S->Stage==Stage::Report) { if(Click(TEXT("Work the next shift"))) ++ChainStep; return; }
		if(ChainStep==2 && S->Stage==Stage::Timecard && S->Night==6)
		{
			S->Begin(); // what Continue does: read the card from disk
			if(S->Night!=6 || S->WatcherStep!=Want || !ChainLine(FS47MidnightStation::WatcherNotice(Want,false),false))
			{ Fail(FString::Printf(TEXT("Night-six card after reload: night %d, step %d"),S->Night,S->WatcherStep)); return; }
			++ChainStep; return;
		}
		if(ChainStep==3 && S->Stage==Stage::Timecard) { Click(TEXT("Clock in")); return; }
		if(ChainStep==3 && OnFloor)
		{
			if(!Watching) return;
			const FVector2D Spot=FS47MidnightStation::WatcherSpot(Want,false);
			if(!Bin.At.Equals(Spot,.05)) { Fail(FString::Printf(TEXT("Night-six eyes at %.2f,%.2f, expected step %d at %.2f,%.2f"),Bin.At.X,Bin.At.Y,Want,Spot.X,Spot.Y)); return; }
			Shot(WatcherAway ? TEXT("watcher-unseen-night-6") : TEXT("watcher-door-night-6"));
			Pass(FString::Printf(TEXT("S47 Midnight watcher PASS: night 5 eyes %s, %s; signed card step %d; night 6 after reload they stand %s"),
				*FS47MidnightStation::WatcherPlace(2,false),WatcherAway ? TEXT("never looked at") : TEXT("looked at"),Want,*FS47MidnightStation::WatcherPlace(Want,false)));
			return;
		}
		if(ChainStep>0) return;
	}
	if(CarryProof)
	{
		// G-06 s47.caliche.CarryInjury: a 40-point hit on night one leaves a limit of 80 on the signed card; the tin lifts it on night two.
		if(ChainStep==0 && OnFloor)
		{
			if(S->Station->Health()!=100 || S->Station->HealthCap()!=100) { Fail(TEXT("A card without healthCap did not start at full health")); return; }
			S->Station->StrikeForTest(40);
			if(S->Station->LowestHealthTonight()!=60) { Fail(TEXT("Hit did not lower tonight's lowest health to 60")); return; }
			if(!SignByLedger()) { Fail(TEXT("Ledger sign-off did not pass night one")); return; }
			if(S->HealthCapAtClockIn!=80 || S47J::Int(CardOnDisk(),TEXT("healthCap"),100)!=80)
			{ Fail(FString::Printf(TEXT("Signed limit %d, card %d, expected 80"),S->HealthCapAtClockIn,S47J::Int(CardOnDisk(),TEXT("healthCap"),100))); return; }
			++ChainStep; return;
		}
		if(ChainStep==1 && S->Stage==Stage::Report) { if(Click(TEXT("Work the next shift"))) ++ChainStep; return; }
		if(ChainStep==2 && S->Stage==Stage::Timecard && S->Night==2)
		{
			S->Begin(); // what Continue does: read the card from disk
			if(S->Night!=2 || S->Station->Health()!=80 || S->Station->HealthCap()!=80 || !ChainLine(TEXT("Health holds at 80/100"),true)
				|| !S->Station->HuntCondition().Contains(TEXT("limit 80")))
			{ Fail(FString::Printf(TEXT("Night-two start after reload: night %d, health %d, limit %d"),S->Night,S->Station->Health(),S->Station->HealthCap())); return; }
			++ChainStep; return;
		}
		if(ChainStep==3 && S->Stage==Stage::Timecard) { Click(TEXT("Clock in")); return; }
		if(ChainStep==3 && OnFloor)
		{
			if(S->Station->Health()>80) { Fail(TEXT("Health rose above the carried limit")); return; }
			if(ChainSince==0.) { if(M->UI->Modal()) M->UI->Close(); StandAt(M,TEXT("FirstAid")); ChainSince=Now; return; }
			if(Now-ChainSince<.5 || S->Station->Prompt()!=TEXT("Use first-aid dressing") || !M->Player->OnUse) { if(Now-ChainSince>6.) Fail(TEXT("First-aid tin offered no dressing for the stiff shoulder")); return; }
			M->Player->OnUse(TEXT("midnight:station"));
			ChainSince=Now; ++ChainStep; return;
		}
		if(ChainStep==4)
		{
			if(S->Station->HealthCap()<100 || S->Station->Health()<100) { if(Now-ChainSince>8.) Fail(FString::Printf(TEXT("Dressing left health %d, limit %d"),S->Station->Health(),S->Station->HealthCap())); return; }
			Shot(TEXT("carried-injury-dressed"));
			Pass(TEXT("S47 Midnight carried injury PASS: night 1 hit to 60 and signed with limit 80; night 2 after reload opens at 80/100 with a stiff shoulder; the first-aid tin restored 100/100"));
			return;
		}
		if(ChainStep>0) return;
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("S47MidnightWestSignTest")) && S->Stage!=Stage::Timecard && !M->UI->Modal())
	{
		// Fixed photographic fixtures at ordinary approach distance on either side of the building.
		static int32 SignFrame=0;
		auto* W=M->Player.Get();
		if(SignFrame==0 || SignFrame==2)
		{
			const bool Goods=SignFrame==2;
			W->Place(Goods?7962.80:7975.15,Goods?2076.00:2067.48,0.);
			const FVector D=FVector(Goods?7965.60:7973.01,7.78,Goods?2076.00:2067.48)-FVector(W->Pos.X,W->FloorY+W->Eye,W->Pos.Z);
			W->Yaw=FMath::Atan2(-D.X,-D.Z);
			W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
		}
		else if(SignFrame==1) Shot(TEXT("west-sign-customer"));
		else if(SignFrame==3) Shot(TEXT("west-sign-goods"));
		else
		{
			UE_LOG(LogTemp,Display,TEXT("S47 west sign frames saved from the sales aisle and receiving ramp"));
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
		}
		++SignFrame; Next=Now+.8; return;
	}
	// Observe the ticket-triggered visitor, then approach using the walker's ordinary movement.
	static const bool YardSight=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightYardSightTest"));
	if(YardSight && S->Night==1 && S->Stage==Stage::Serving && !M->UI->Modal())
	{
		const auto Yard=S->Station->YardBinView();
		if(S->Counter->Completed()<2 && Yard.Figure) { Fail(TEXT("Yard observer visible before its first ticket trigger")); return; }
		if(S->Counter->Completed()==2)
		{
			static int32 PhotoStep=0;
			static FVector2D Start;
			static double Began=Now;
			auto* Walker=M->Player.Get();
			const FVector2D Here(Walker->Pos.X,Walker->Pos.Z);
			auto Look=[&] {
				const double Ground=Walker->GroundAt(Start.X,Start.Y,Walker->FloorY);
				const FVector D(Start.X-Walker->Pos.X,Ground+1.58-Walker->FloorY-Walker->Eye,Start.Y-Walker->Pos.Z);
				Walker->Yaw=FMath::Atan2(-D.X,-D.Z);
				Walker->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
			};
			if(Now-Began>16.) { Walker->TestMove.Reset(); Fail(TEXT("Across-road observer did not react to approach")); return; }
			if(!PhotoStep && Yard.Figure && Yard.Phase==1)
			{
				Start=Yard.At;
				if(!Yard.EyesOnly || Start.X<8010.) { Fail(TEXT("Observer showed a body or stood on the shop side of the road")); return; }
				Walker->Place(7989.,Start.Y-1.8,0.);
				Look(); PhotoStep=1; Next=Now+.8;
			}
			else if(PhotoStep==1)
			{
				Shot(TEXT("first-shift-eyes-across-road"));
				Walker->Place(Start.X+2.6,Start.Y+3.4,0.);
				Look(); PhotoStep=2; Next=Now+.8;
			}
			else if(PhotoStep==2)
			{
				if(Yard.Phase==1) { Look(); Walker->bTestRun=false; Walker->TestMove=FVector2D(0.,-.48); }
				else
				{
					Walker->TestMove.Reset();
					const double Approach=FVector2D::Distance(Here,Start);
					if(Yard.Phase!=4 || Yard.Figure || Approach>3.55 || Approach<2.5) { Fail(TEXT("Eyes did not go dark on near approach")); return; }
					UE_LOG(LogTemp,Display,TEXT("S47 Midnight yard sight PASS: two closed tickets, eyes only at %.2f %.2f, went dark at %.2f m"),Start.X,Start.Y,Approach);
					Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
				}
			}
			return;
		}
	}
	if(Legacy && LegacyStep<3)
	{
		if (!LegacyStep)
		{
			const auto At=S->Station->ClosingStock();
			if (S->Stage!=Stage::Timecard || S->Night!=6 || S->Seed!=54 || S->OpeningFloat!=0 ||
				!At.Recorded || At.InvoiceNight!=5 || At.InvoiceCents!=1100 || S->Station->GroceryOrderCost() ||
				At.CaseSize!=1 || At.ParkedMask || At.CaseLeft!=std::array<int,3>{0,1,1} ||
				At.ReceivedMask!=1 || !At.Unloaded || !S->Station->GroceryContentsForTest(6) ||
				At.Shelf!=std::array<int,3>{1,1,0} || At.Reserve!=std::array<int,3>{1,2,2} || At.Bins!=std::array<int,3>{1,2,1} ||
				At.Remaining!=7 || At.Carton!=std::array<int,9>{1,2,0,1,2,0,2})
			{ Fail(TEXT("Title did not restore the actual signed v1 G-05 inventory")); return; }
			if (S47Startup::Blocking()) return;
			Shot(TEXT("wholesale-v1-arrival")); ++LegacyStep; Next=Now+.45; return;
		}
		if(S->Stage==Stage::Timecard) { Click(TEXT("Clock in")); return; }
		if(LegacyStep==1 && Use(TEXT("OrderCrackers"),TEXT("Lift paid")))
		{
			if(!S->Station->GroceryContentsForTest(6,1)) { Fail(TEXT("Migrated one-pack crate missing in hand")); return; }
			++LegacyStep; return;
		}
		if(LegacyStep==2 && Use(TEXT("BackStockCrackers"),TEXT("Receive purchased")))
		{
			const auto At=S->Station->ClosingStock();
			if (At.CaseLeft!=std::array<int,3>{0,0,1} || At.Bins[1]!=3 || At.ReceivedMask!=3 ||
				S->Station->GroceryOrderCost() || !S->Station->GroceryContentsForTest(4))
			{ Fail(TEXT("Legacy single pack did not add exactly one unit")); return; }
			++LegacyStep; return;
		}
		return;
	}
	if(Legacy && LegacyStep==3 && !LegacyOpeningCartonShelved)
	{
		if(S->Station->RetailRemainingForTest()>0)
		{
			const auto Facing=S->Station->RetailShelfForTest();
			if(!Facing.IsNone() && Use(*Facing.ToString(),TEXT("Place"))) LastProgress=Now;
		}
		else LegacyOpeningCartonShelved=true;
		return;
	}
	if(Legacy && LegacyStep>=5)
	{
		const auto At=S->Station->ClosingStock();
		if (S->Stage!=Stage::Timecard || S->Night!=7 || S->OpeningFloat!=LegacySignedFloat || S->Station->GroceryOrderCost() ||
			At.CaseSize!=1 || At.InvoiceCents!=1100 || At.CaseLeft!=std::array<int,3>{0,0,1} || At.ReceivedMask!=3 ||
			!S->Station->GroceryContentsForTest(4)) { Fail(TEXT("Reopening the signed v2 duplicated a legacy unit or debit")); return; }
		if (LegacyStep==5) { Shot(TEXT("wholesale-v2-reopened")); ++LegacyStep; Next=Now+.45; return; }
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight wholesale v1 PASS: G-05 paid 1100, two single cases, one cracker received; signed night 7 v2, 0/0/1 pending, new debit 0"));
		Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
	}
	if (OrderCarry && CarryStep)
	{
		auto VerifyHandover=[&] {
			const auto At=S->Station->ClosingStock();
			for(int32 Row=0;Row<FS47MidnightRetail::RowCount;++Row)
				if(S->Station->BinVisibleForTest(Row)!=ExpectedStock.Bins[Row]) return false;
			return At.Recorded && S->Night==6 && S->OpeningFloat==ExpectedFloat && S->Station->GroceryOrderCost()==0 &&
				At.InvoiceNight==5 && At.InvoiceCents==1100 && At.InvoiceCents==ExpectedStock.InvoiceCents && At.ReceivedMask==0 && At.ParkedMask==1 && At.CaseSize==15 && At.CaseLeft==std::array<int,3>{14,15,15} && At.Unloaded &&
				At.Shelf==ExpectedStock.Shelf && At.Reserve==ExpectedStock.Reserve && At.Bins==ExpectedStock.Bins &&
				At.Remaining==ExpectedStock.Remaining && At.Carton==ExpectedStock.Carton &&
				S->Station->GroceryBoxesForTest()==3 && S->Station->GroceryContentsForTest(7) && !S->Station->GroceryOrderAllowed() &&
				S->Station->RetailVisibleForTest() && S->Station->GroceryOrderSlip().Contains(TEXT("invoice G-05"));
		};
		switch(CarryStep)
		{
		case 1:
			if(S->Stage!=Stage::Timecard || !VerifyHandover()) { Fail(TEXT("Paid stock, partial carton, cash or sealed cartons changed after title")); return; }
			++CarryStep; Next=Now+.35; break;
		case 2: Shot(TEXT("order-carry-title")); ++CarryStep; Next=Now+.4; break;
		case 3:
			if(Click(TEXT("Clock in"))) ++CarryStep;
			break;
		case 4:
			if(Use(TEXT("OrderCrackers"),TEXT("Lift paid")))
			{
				if(!S->Station->GroceryContentsForTest(7,1)) { Fail(TEXT("Restored crackers lost their print or tray in hand")); return; }
				++CarryStep;
			}
			break;
		case 5:
			if(Use(TEXT("BackStockCrackers"),TEXT("Receive purchased")))
			{
				const auto Unsigned=S->Station->ClosingStock();
				UnsignedTransfer=FS47MidnightRetail::BinCapacity-ExpectedStock.Bins[1];
				if (UnsignedTransfer<=0 || Unsigned.ReceivedMask!=0 || Unsigned.ParkedMask!=3 ||
					Unsigned.CaseLeft!=std::array<int,3>{14,15-UnsignedTransfer,15} || Unsigned.Bins[1]!=FS47MidnightRetail::BinCapacity ||
					S->Station->GroceryBoxesForTest()!=3 || !S->Station->GroceryContentsForTest(7))
				{ Fail(TEXT("Receiving the second box did not change exactly one bin and one invoice line")); return; }
				// Use the same public-road abandonment fixture as the county-wire retry test.
				M->Player->Place(8040.,2071.,0.); ++CarryStep;
			}
			break;
		case 6:
			if(S->Stage!=Stage::Report) break;
			if(!S->bAbandoned || S->bPassed || !Click(TEXT("Retry this shift"))) { Fail(TEXT("Unsigned delivery did not lead to a playable retry")); return; }
			++CarryStep; Next=Now+.4; break;
		case 7:
			if(S->Stage!=Stage::Timecard || !VerifyHandover()) { Fail(TEXT("Retry lost or duplicated banked stock/cash")); return; }
			if(Click(TEXT("Clock in"))) { ++CarryStep; LastProgress=Now; }
			break;
		case 8: break; // Wait for the shopper, then walk to the actual outstanding boxes above.
		case 9:
			if(S->Station->GroceryBoxesForTest()!=3 || !S->Station->GroceryContentsForTest(7) || S->Station->GroceryOrderCost()) { Fail(TEXT("Retry cartons changed before reaching the service shutter")); return; }
			Shot(TEXT("order-carry-retry")); ++CarryStep; Next=Now+.4; break;
		case 10:
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight order carry PASS: v2 G-05 paid %d cents, cash %d, next debit 0, 14/15/15 pending, 1 on lower rack, 2 at shutter, unsigned crackers %d reset to 15"),
				ExpectedStock.InvoiceCents,ExpectedFloat,15-UnsignedTransfer);
			if (Wholesale)
			{
				if (!FS47MidnightShift::StockHandoverForTest() || !WholesaleUnits || !WholesaleReturned || WholesaleSales>WholesaleTill)
				{ Fail(TEXT("Missing v1 preservation, settled grocery receipt or clean refusal")); return; }
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight wholesale PASS: cash at opening 300, paid 1100, 45 ordered (retail 5685), 14/15/15 pending, retry debit 0, sold %d grocery units for %d cents within %d cents of till receipts, refused and physically returned %d, v1 0/1/1"),
					WholesaleUnits,WholesaleSales,WholesaleTill,WholesaleReturned);
			}
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); break;
		}
		return;
	}
	static const bool CountySupplyTest=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCountySupplyTest"));
	if (CountySupplyTest && S->CountySupplySalesOpen())
	{
		enum class ESupplyStep { Terminal, Book, Reserve, Aim, Collect, Receipt };
		static ESupplyStep Step=ESupplyStep::Terminal;
		static const int32 Funds=S->BuyingCash();
		static const int32 Sales=S->Counter->SalesCents();
		constexpr ES47Product Foil=ES47Product::SaroFoil;
		const int32 Price=S47Products::Get(Foil).Cents;
		switch (Step)
		{
		case ESupplyStep::Terminal:
			if (Use(TEXT("Terminal"),TEXT("terminal"))) Step=ESupplyStep::Book;
			break;
		case ESupplyStep::Book:
			if (Click(TEXT("Station orders and shop condition"))) Step=ESupplyStep::Reserve;
			break;
		case ESupplyStep::Reserve:
			if (Click(TEXT("Reserve Aluminium foil roll / $3.00")))
			{
				if (S->Station->CountySupplyWaiting()!=Foil || S->BuyingCash()!=Funds || S->CountySupplyDebit)
				{ Fail(TEXT("Reserving foil must stage exactly one parcel without debiting the till")); return; }
				if (!StandAt(M,TEXT("CountySupply"))) { Fail(TEXT("Missing county supply counter anchor")); return; }
				Step=ESupplyStep::Aim;
			}
			break;
		case ESupplyStep::Aim:
			if (auto* Pack=Cast<UStaticMeshComponent>(S->Station->CountySupplyInReach()))
			{
				if (!S47MidnightPackaging::HasPrint(Pack,Foil)) { Fail(TEXT("Wrong printed SKU on the county pickup ledge")); return; }
				Shot(TEXT("county-supply-pickup"));
				Step=ESupplyStep::Collect;
				Next=Now+.4;
			}
			break;
		case ESupplyStep::Collect:
			if (Use(TEXT("CountySupply"),TEXT("Pay and collect Aluminium foil roll"))) Step=ESupplyStep::Receipt;
			break;
		case ESupplyStep::Receipt:
			if (S->Station->CountySupplyWaiting()!=ES47Product::None || S->BuyingCash()!=Funds-Price ||
				S->CountySupplyDebit!=Price || S->Counter->SalesCents()!=Sales || S->CountySupplyReceipts.Num()!=1 ||
				!S->CountySupplyReceipts[0].Contains(TEXT("$3.00 paid")) || S->Station->CollectCountySupply()!=ES47Product::None)
			{ Fail(TEXT("County pickup did not charge the right amount exactly once and post its separate receipt")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight county supply PASS: foil reserved from shop ledger, physical pack collected, $3.00 debited once, customer sales untouched"));
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); break;
		}
		return;
	}
	static const bool PackageTest=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightPackageTest"));
	static int32 PackageStep=0;
	static TWeakObjectPtr<UStaticMeshComponent> AAPack;
	if (PackageTest && (PackageStep>0 || (S->Stage==Stage::Serving && S->Station->AtCounter())))
	{
		auto AimShot=[&](const TCHAR* Mark) {
			if (!StandAt(M,Mark)) { Fail(TEXT("Missing grocery camera anchor")); return; }
			Next=Now+.45; ++PackageStep;
		};
		auto Capture=[&](const TCHAR* Name) { Shot(Name); Next=Now+.5; ++PackageStep; };
		switch (PackageStep)
		{
			case 0:
				if (S->Night!=1 || S->Seed!=47 || S->Counter->BasketSize()!=3 ||
					S->Counter->ProductOnTicket(0)!=ES47Product::Batteries || S->Counter->ProductOnTicket(1)!=ES47Product::Coffee || S->Counter->ProductOnTicket(2)!=ES47Product::Crackers)
				{ Fail(TEXT("Expected AA cells, coffee and chile crackers on the opening ticket")); return; }
				AAPack=Cast<UStaticMeshComponent>(S->Station->ProductMesh(0));
				if (!S47MidnightPackaging::HasPrint(AAPack.Get(),ES47Product::Batteries) ||
					!S47MidnightPackaging::HasPrint(Cast<UStaticMeshComponent>(S->Station->ProductMesh(2)),ES47Product::Crackers) || !S->Station->StockPrintsForTest())
				{ Fail(TEXT("Physical shelf or checkout uses a missing or foreign wrapper")); return; }
				S->bSuppressFocusForTest=true; AimShot(TEXT("CustomerTarget")); break;
			case 1: Capture(TEXT("packages-driver")); break;
			case 2: AimShot(TEXT("Merchandise")); break;
			case 3: Capture(TEXT("packages-counter")); break;
			case 4: AimShot(TEXT("ShelfCrackers")); break;
			case 5: Capture(TEXT("packages-shelf")); S->bSuppressFocusForTest=false; break;
			case 6: if (Use(TEXT("Merchandise3"),TEXT("Scan and bag Chile crackers"))) ++PackageStep; break;
			case 7: if (Use(TEXT("Merchandise"),TEXT("Scan and bag AA batteries"))) { ++PackageStep; Next=Now+.5; } break;
			case 8:
				if (!S->Station->PackedItemForTest(0) || S->Counter->BaggedCount()!=2 || !S47MidnightPackaging::HasPrint(AAPack.Get(),ES47Product::Batteries))
				{ Fail(TEXT("Bagged cells no longer have the same physical printed pack")); return; }
				Capture(TEXT("packages-in-bag")); break;
			case 9: if (Use(TEXT("Merchandise2"),TEXT("Scan and bag Coffee"))) ++PackageStep; break;
			case 10: if (Use(TEXT("CashRegister"),TEXT("Ring up sale"))) ++PackageStep; break;
			case 11:
			{
				FVector Bag, Customer; bool ClearView=false;
				if (S->Counter->Completed()!=1 || S->Counter->SalesCents()!=369 || !S->Station->CarriedPrintForTest(AAPack.Get(),Bag,Customer,ClearView)
					|| !S47MidnightPackaging::HasPrint(AAPack.Get(),ES47Product::Batteries))
				{ Fail(TEXT("Pack or the $3.69 receipt was lost during handover")); return; }
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: printed shelf, individually selected products and same bag carried away on a $3.69 receipt"));
				Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); break;
			}
		}
		return;
	}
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
	static const bool WatchMonitor=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightWatchMonitorTest"));
	if(WatchMonitor && S->Stage==Stage::Timecard)
	{
		if(S47Startup::Blocking()) return;
		static bool CapturedCard=false;
		if(!CapturedCard) { Shot(TEXT("monitor-timecard")); CapturedCard=true; Next=Now+.45; return; }
	}
	if(WatchMonitor && S->Stage==Stage::Serving && S->Station->AtCounter())
	{
		static int32 Step=0;
		static bool Photographed=false;
		struct FVisit { const TCHAR* Photo; const TCHAR* Button; };
		static const FVisit Visits[]={
			{TEXT("monitor-county-index"),TEXT("Till journal")},
			{TEXT("monitor-cash-register"),TEXT("Return to county desk")},
			{nullptr,TEXT("Station orders and shop condition")},
			{TEXT("monitor-service-manual"),TEXT("Shelf log")},
			{TEXT("monitor-shelf-log"),TEXT("Return to county desk")},
			{nullptr,TEXT("Station watch")},
			{TEXT("monitor-sales-floor"),TEXT("Rear door")},
			{TEXT("monitor-rear-door"),TEXT("Pumps")},
			{TEXT("monitor-pumps"),TEXT("Return to county terminal")}
		};
		if(Step==0)
		{
			if(Use(TEXT("Terminal"),TEXT("Use county records terminal"))) { ++Step; Next=Now+1.; }
			return;
		}
		if(Step<=UE_ARRAY_COUNT(Visits))
		{
			const FVisit& Visit=Visits[Step-1];
			if(Visit.Photo && !Photographed) { Shot(Visit.Photo); Photographed=true; Next=Now+.4; return; }
			if(Click(Visit.Button)) { ++Step; Photographed=false; Next=Now+1.6; }
			return;
		}
		auto Glass=S->CountyScreen.Pin();
		if(!Glass || !Glass->OnGlass() || !Glass->RenderedFrames() || !S->CountySearchEntry.IsValid())
		{ Fail(TEXT("Camera selector did not return to the county index on the physical screen")); return; }
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight watch PASS: five shift menus, three live channels and return to county index on the mounted CRT"));
		Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
	}
	static const bool CountyPc=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCountyPCTest"));
	static int32 DeskStep=0;
	static FString PreservedCarbon;
	if(CountyPc && DeskStep<12 && S->Stage==Stage::Serving && S->Station->AtCounter() && S->Counter->Completed()==0)
	{
		const int32 Driver=S->Counter->Appearance();
		const int32 Other=Driver==0 ? 1 : 0;
		const FString OtherLabel=FS47MidnightCounter::AccountLabel(Other);
		auto SearchFor=[&](const FString& Name) {
			auto Input=S->CountySearchEntry.Pin();
			if(!Input) return false;
			Input->SetText(FText::FromString(Name));
			return S->TerminalQuery==Name && Click(TEXT("Search county index"));
		};
		switch(DeskStep)
		{
		case 0:
			if(Use(TEXT("Terminal"),TEXT("Use county records terminal"))) { ++DeskStep; Next=Now+1.; }
			return;
		case 1:
			{
				auto Glass=S->CountyScreen.Pin();
				if(!Glass || !Glass->OnGlass() || !Glass->RenderedFrames())
				{ Fail(TEXT("County record was not drawn on the physical 3278 display")); return; }
				const auto Input=S->CountySearchEntry.Pin();
				const FString Missing=TEXT("never filed");
				if(!Input || !Glass->TypeAtForTest(*Input,Missing) || S->TerminalQuery!=Missing
					|| !Click(TEXT("Search county index")) || S->TerminalAccount!=INDEX_NONE || !S->bSearchResults
					|| Click(OtherLabel)) { Fail(TEXT("Unmatched typed name loaded a driver's record")); return; }
			}
			break;
		case 2:
			if(!SearchFor(OtherLabel.Left(5)) || !Click(OtherLabel) || S->TerminalAccount!=Other || S->bViewedRecord)
			{ Fail(TEXT("Opening a different county account credited this driver")); return; }
			break;
		case 3:
			if(!Click(TEXT("Back to index")) || S->TerminalAccount!=INDEX_NONE || !S->bSearchResults
				|| S->TerminalQuery!=OtherLabel.Left(5) || !Click(OtherLabel) || !Click(TEXT("Show archive photograph"))
				|| !S->bTalking || S->Counter->InterviewPhoto()!=Other || Click(TEXT("Keep statement")))
			{ Fail(TEXT("Returning to the search or showing someone else's photo changed this case")); return; }
			break;
		case 4:
			if(!Click(TEXT("Return to county file")) || !SearchFor(S->Counter->CustomerName())
				|| !Click(FS47MidnightCounter::AccountLabel(Driver)) || !S->bViewedRecord)
			{ Fail(TEXT("Correct live county record could not be retrieved by name")); return; }
			break;
		case 5:
			Shot(TEXT("county-pc-live-file"));
			break;
		case 6:
			if(!Click(TEXT("Ask about birth date")) || !S->bTalking || !Click(TEXT("Keep statement")))
			{ Fail(TEXT("Could not turn from a matching file to the customer and sign the carbon")); return; }
			PreservedCarbon=S->Counter->RetainedStatement();
			break;
		case 7:
			if(PreservedCarbon.IsEmpty() || !Click(TEXT("Return to county file")) || !Click(TEXT("Customer reviews")))
			{ Fail(TEXT("Could not consult review slips with an open case")); return; }
			break;
		case 8:
			Shot(TEXT("county-pc-live-reviews"));
			break;
		case 9:
			if(!Click(TEXT("Motor pool index")) || S->TerminalAccount!=Driver
				|| S->Counter->RetainedStatement()!=PreservedCarbon || !Click(TEXT("Close")) || M->UI->Modal())
			{ Fail(TEXT("Closing the 3278 lost the current case or kept the keyboard")); return; }
			LastMark=NAME_None; // The interview turned the walker toward the driver. Aim back at the physical terminal.
			break;
		case 10:
			if(!Use(TEXT("Terminal"),TEXT("Use county records terminal"))) return;
			if(S->TerminalAccount!=Driver || !Click(TEXT("Talk to driver")) || !S->bTalking)
			{ Fail(TEXT("Revisiting the desk did not retain the file and turn to the actual driver")); return; }
			break;
		case 11:
			if(!Click(TEXT("Step away")) || M->UI->Modal() || S->Counter->RetainedStatement()!=PreservedCarbon)
			{ Fail(TEXT("Backing away from the driver lost the signed carbon")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: physical county CRT, typed missing and incorrect names, file back, live photo response, reviews and retained carbon after returning"));
			break;
		}
		++DeskStep; Next=Now+.50; return;
	}
	// Improve the shop while the first customer waits, before the next basket is planned.
	if (Rating && S->Stage==Stage::Serving && !S->Counter->Completed() && ShopAction<11)
	{
		switch(ShopAction)
		{
		case 0:
			if(S->StoreReview().StarsInTenths()>=40 || !S->Counter->ExtraFromDisplay().IsEmpty())
			{ Fail(TEXT("Untended opening shop already awarded an extra item")); return; }
			if(Use(TEXT("CustomerSigns"),TEXT("Make a poster"))) ++ShopAction;
			break;
		case 1: if(Click(TEXT("Print / Night radio"))) ++ShopAction; break;
		case 2: if(Use(TEXT("CustomerSigns"),TEXT("Pin poster here"))) ++ShopAction; break;
		case 3: if(Use(TEXT("Litter"),TEXT("cups"))) ++ShopAction; break;
		case 4: if(Use(TEXT("Bin"),TEXT("bin"))) ++ShopAction; break;
		case 5: if(Use(TEXT("Spill"),TEXT("oil"))) ++ShopAction; break;
		case 6:
			if(S->StoreReview().bApronClean && Use(TEXT("Carton"),TEXT("carton"))) ++ShopAction;
			break;
		case 7: if(Use(TEXT("Shelf"),TEXT("Open carton"))) ++ShopAction; break;
		case 8:
			if (const FName Row=S->Station->RetailShelfForTest(); !Row.IsNone()) Use(*Row.ToString(),TEXT("Place"));
			else ++ShopAction;
			break;
		case 9:
			if (S->StoreReview().StarsInTenths()<40 || !S->Counter->ExtraFromDisplay().IsEmpty())
			{ Fail(TEXT("Shop work failed to improve display, or rewrote the first basket retroactively")); return; }
			if (Use(TEXT("Terminal"),TEXT("county records terminal"))) ++ShopAction;
			break;
		case 10:
			if (Click(TEXT("Station orders and shop condition")))
			{
				Shot(TEXT("shop-rating-after-restock")); ++ShopAction; Next=Now+.35;
			}
			break;
		}
		return;
	}
	if (Rating && ShopAction==11) { M->UI->Close(); ++ShopAction; return; }
	static const bool VoiceProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightVoiceTest"));
	static int32 VowelsHeard=0, GreetingVowels=0, SilentAt=0;
	static bool CapturingVoice=false, BadVoice=false;
	if(Speech && VoiceProof && !CapturingVoice && M->Audio)
	{
		CapturingVoice=true;
		const TWeakObjectPtr<US47Audio> Audio=M->Audio;
		auto Previous=M->Audio->Tap;
		M->Audio->Tap=[Previous,Audio](const FString& Key,const FS47Sound& Options)
		{
			if(Previous) Previous(Key,Options);
			if(!Key.StartsWith(TEXT("calicheCustomerVowel"))) return;
			FVector Stand,Head; FS47MidnightStation::Anchor(TEXT("CustomerTarget"),Stand,Head);
			auto Clip=Audio.IsValid()?Audio->Buf.FindRef(Key):nullptr;
			double Power=0.;
			if(Clip.IsValid()) for(int32 I=0;I<Clip->Length();++I) Power+=FMath::Square(Clip->GetChannelData(0)[I]);
			BadVoice |= !Options.At.IsSet() || FVector::Dist(Options.At.Get(FVector::ZeroVector),Head)>.8 ||
				!Clip.IsValid() || Clip->Length()<=0 || Power/Clip->Length()<.0005 || Options.Gain<=0.;
			++VowelsHeard;
		};
	}
	if (Speech && SpeechStep<10)
	{
		if(SpeechStep==0 && S->Stage==Stage::BetweenVisits)
		{
			StandAt(M,TEXT("Spill")); LastMark=TEXT("Spill"); ++SpeechStep; return;
		}
		if(S->Stage==Stage::Serving && S->Station->AtCounter())
		{
			if(SpeechStep==1)
			{
				if((VoiceProof && VowelsHeard) || S->bGreeted || S->Station->DriverMouthForTest()>0.f) { Fail(TEXT("Driver called to a clerk outside the shop")); return; }
				StandAt(M,TEXT("CustomerTarget")); LastMark=TEXT("CustomerTarget"); ++SpeechStep; return;
			}
			if(SpeechStep==2)
			{
				if(S->bGreeted && S->Station->DriverMouthForTest()>.42f) { Shot(TEXT("driver-calls-to-clerk")); ++SpeechStep; Next=Now+.25; }
				return;
			}
			if(SpeechStep==3 && Use(TEXT("CustomerTarget"),TEXT("Talk to driver"))) { ++SpeechStep; return; }
			if(SpeechStep==4 && ClickChoice(A::CheckFace))
			{
				GreetingVowels=VowelsHeard;
				if(VoiceProof && (GreetingVowels==0 || BadVoice)) { Fail(TEXT("Local greeting had no voiced audio at the customer")); return; }
				++SpeechStep; return;
			}
			if(SpeechStep==5)
			{
				const float Open=S->Station->DriverMouthForTest();
				if(Open>.43f) { Shot(TEXT("driver-reply-mouth-open")); ++SpeechStep; Next=Now+.25; }
				return;
			}
			if(SpeechStep==6)
			{
				if(S->Station->DriverFinishedSpeakingForTest())
				{
					if (S->Station->DriverMouthForTest()!=0.f) { Fail(TEXT("Driver's lips remained open after replying")); return; }
					SilentAt=VowelsHeard;
					if(VoiceProof && (SilentAt<=GreetingVowels || BadVoice)) { Fail(TEXT("Reply had no audible syllables at the customer")); return; }
					Shot(TEXT("driver-reply-at-rest")); ++SpeechStep; Next=Now+.25;
				}
				return;
			}
			if(SpeechStep==7 && Click(TEXT("Step away"))) { StandAt(M,TEXT("Spill")); ++SpeechStep; Next=Now+.4; return; }
			if(SpeechStep==8) { StandAt(M,TEXT("CustomerTarget")); ++SpeechStep; Next=Now+.6; return; }
			if(SpeechStep==9)
			{
				if(!S->Station->DriverFinishedSpeakingForTest() || !S->bGreeted || S->Station->DriverMouthForTest()!=0.f)
				{ Fail(TEXT("Greeting restarted when returning to the same waiting customer")); return; }
				if(VoiceProof)
				{
					if(VowelsHeard!=SilentAt) { Fail(TEXT("A finished greeting or reply sounded again")); return; }
					UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: %d voiced syllables at the customer, greeting and reply sounded once, silence after returning"),VowelsHeard);
				}
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: guarded greeting on entering the counter, living reply changed the face material, lips settled and greeting did not repeat"));
				Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
			}
		}
	}
	if(CopyTest && S->Stage!=Stage::Timecard && CopyStep<7)
	{
		FVector2D Visitor; double Yaw=0.; bool HasSlip=false;
		if(S->Station->ExtraClerkView(Visitor,Yaw,HasSlip))
		{
			const auto Speak=[&]()
			{
				// Pick a real unblocked standing point beside the visible actor, using the live movement geometry.
				auto* Player=M->Player.Get();
				for(const FVector2D& Offset : {FVector2D(0.,1.15),FVector2D(1.15,0.),FVector2D(0.,-1.15),FVector2D(-1.15,0.)})
				{
					const FVector2D Stand=Visitor+Offset;
					if(!Player->Walkable(Stand.X,Stand.Y) || !FS47ThreatNavigation::SegmentClear(Visitor,Stand,M->Web->Colliders(),.18)) continue;
					Player->Place(Stand.X,Stand.Y,0.);
					const FVector D(Visitor.X-Stand.X,Player->GroundAt(Visitor.X,Visitor.Y,5.446)+1.15-Player->FloorY-Player->Eye,Visitor.Y-Stand.Y);
					Player->Yaw=FMath::Atan2(-D.X,-D.Z);
					Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
					break;
				}
				if(!S->Prompt().Contains(TEXT("Ask the other clerk")) || Now-LastUse<S47Keys::UseDebounce()+.05 || !Player->OnUse) return false;
				LastUse=Now; Player->OnUse(TEXT("midnight:station")); return M->UI->Modal();
			};
			switch(CopyStep)
			{
				case 0:
					if(!HasSlip) { Fail(TEXT("Uniformed claimant appeared without a paper slip")); return; }
					if(!Speak()) return;
					CopyNet=S->NetTill(); CopyTickets=S->Counter->Completed();
					if(PayrollStock && (!StockTripDone || S->Station->ExtraDutyCents()!=150
						|| !S->Station->StockCountReport().Contains(TEXT("Taken by shoppers: 1."))))
					{ Fail(TEXT("Payroll claimant arrived before the signed delivery and the customer's hand-stocked sale")); return; }
					if(Click(TEXT("Hold duplicate slip against drawer sheet"))) { Fail(TEXT("Uncompared filing was accepted")); return; }
					Shot(TEXT("clerk-with-duplicate-punch")); ++CopyStep; return;
				case 1: if(Click(TEXT("Leave the slip unsigned"))) ++CopyStep; return;
				case 2: if(Use(TEXT("NoticeBoard"),TEXT("Read shift notices"))) ++CopyStep; return;
				case 3: if(!S->Station->CanHoldPayroll()) { Fail(TEXT("Original punch unavailable from board")); return; }
					M->UI->Close(); ++CopyStep; return;
				case 4: if(Speak()) ++CopyStep; return;
				case 5:
					if(!Click(PayCopy ? TEXT("Pay the extra opening claim  /  $1.00") : TEXT("Hold duplicate slip against drawer sheet"))) return;
					if(S->NetTill()!=CopyNet-(PayCopy?100:0) || S->Station->PayrollCost()!=(PayCopy?100:0)
						|| S->Counter->Completed()!=CopyTickets || S->Station->HeldSlipOnBoard()==PayCopy)
					{ Fail(TEXT("Duplicate payroll changed the wrong ledger, changed a customer or settled twice")); return; }
					CopyCarbon=S->Station->PayrollReport(); ++CopyStep; return;
				case 6:
					if(HasSlip!=PayCopy) { Fail(TEXT("Departing clerk carried the wrong pay slip")); return; }
					if(S->Station->PayrollInReach() || S->NetTill()!=CopyNet-(PayCopy?100:0)) { Fail(TEXT("Settled visitor still accepts payroll")); return; }
					++CopyStep; return;
			}
		}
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
	if ((Roster || YardRound) && S->Station->ShopPowerOut())
	{
		if (Use(TEXT("ShopBreaker"), TEXT("Reset shop power")) && S->Station->ExtraDutyCents() != (YardRound ? 0 : 125)) { Fail(TEXT("Incorrect electrical standby pay")); return; }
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
		static TArray<FVector2D> Path;
		static FVector BreakerAim;
		static double WalkStarted=0.;
		auto& Walker=*M->Player;
		const FVector2D Here(Walker.Pos.X,Walker.Pos.Z);
		const auto Look=[&](const FVector& At) {
			const FVector Delta=At-FVector(Walker.Pos.X,Walker.FloorY+Walker.Eye,Walker.Pos.Z);
			Walker.Yaw=FMath::Atan2(-Delta.X,-Delta.Z);
			Walker.Pitch=FMath::Atan2(Delta.Y,FVector2D(Delta.X,Delta.Z).Size());
		};
		if(S->Night!=3 || (S->Stage!=Stage::BetweenVisits && (PowerStep<=4 || S->Stage!=Stage::Serving)))
			{ Fail(TEXT("Outage skipped or next customer entered during repair")); return; }
		if(PowerStep==0 && Use(TEXT("Terminal"),TEXT("no power")))
		{
			if(M->UI->Modal() || !S->Station->CircuitMatchesForTest(false)) { Fail(TEXT("Terminal, mains or emergency lights are in the wrong state")); return; }
			Shot(TEXT("shop-power-out"));
			FVector BreakerStand;
			if(!FS47MidnightStation::Anchor(TEXT("ShopBreaker"),BreakerStand,BreakerAim)) { Fail(TEXT("Missing breaker anchor")); return; }
			// The same ramp and aisle used by the physical service-room walk.
			Path={{7980.38,2071.50},{7980.34,2075.90},{7980.32,2076.35},{7976.19,2076.64},
				{7975.61,2077.50},{7975.61,2078.46},{7976.40,2080.27},{7978.23,2080.32},
				{BreakerStand.X,BreakerStand.Z}};
			Look({7980.38,7.12,2074.98}); Next=Now+.55;
			++PowerStep;
		}
		else if(PowerStep==1)
		{
			Shot(TEXT("shop-emergency-route")); Next=Now+.45; WalkStarted=Now;
			++PowerStep;
		}
		else if(PowerStep==2)
		{
			while(!Path.IsEmpty() && FVector2D::Distance(Here,Path[0])<.07) Path.RemoveAt(0);
			if(!Path.IsEmpty())
			{
				if(Now-WalkStarted>23.) { Walker.TestMove.Reset(); Fail(FString::Printf(TEXT("Blocked on battery-light route at %s toward %s"),*Here.ToString(),*Path[0].ToString())); return; }
				const FVector2D Delta=Path[0]-Here;
				Walker.Yaw=FMath::Atan2(-Delta.X,-Delta.Y); Walker.Pitch=-.08; Walker.bTestRun=false;
				Walker.TestMove=FVector2D(0.,-FMath::Clamp(Delta.Size()/(FMath::Max(Dt,.012)*Walker.Speed),.10,1.));
				Next=Now;
				return;
			}
			Walker.TestMove.Reset();
			Look(BreakerAim); Next=Now+.45;
			++PowerStep;
		}
		else if(PowerStep==3)
		{
			if(!S->Prompt().Contains(TEXT("Reset shop power")) || !Walker.OnUse) { Fail(TEXT("Walk reached the bay but the breaker was not usable")); return; }
			Shot(TEXT("shop-breaker-emergency-light")); Next=Now+.45;
			++PowerStep;
		}
		else if(PowerStep==4)
		{
			Walker.OnUse(TEXT("midnight:station"));
			if(!S->Station->CircuitMatchesForTest(true)) { Fail(TEXT("Mains failed to recover or a battery lamp stayed on")); return; }
			LastMark=NAME_None;
			++PowerStep;
		}
		else if(PowerStep==5 && Use(TEXT("Terminal"),TEXT("Use county records terminal")))
		{
			if(!M->UI->Modal() || !Click(TEXT("Search county index"))) { Fail(TEXT("Restored PC could not search county records")); return; }
			Shot(TEXT("shop-power-restored"));
			M->UI->Close();
			++PowerStep;
		}
		else if(PowerStep==6)
		{
			for(int32 I=0;I<70 && S->Stage==Stage::BetweenVisits;++I) S->Step(.1);
			if(S->Stage!=Stage::Serving || S->Station->ShopPowerOut()) { Fail(TEXT("Customer queue did not resume after restoring power")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: followed battery lights on foot from counter to breaker; power, records and customer queue restored"));
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
		}
		return;
	}
	switch (S->Stage)
	{
	case Stage::Timecard:
		// STAFF ROOM (night-all keeps s47.caliche.StaffRoom on): the night opens at the time clock; punch in there, then the same card.
		if (const FS47MidnightStaffRoom* Room=FS47MidnightStaffRoom::Current(); Room && !Room->PunchedIn() && !M->UI->Modal()) { Use(TEXT("StaffTimeClock"),TEXT("Punch in")); break; }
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
			if (Use(TEXT("CashRegister"),TEXT("Open cash register")))
			{
				if (S->Counter->Completed()!=0 || S->Counter->SalesCents()!=0 || S->Counter->BaggedCount()!=0 || !M->UI->Modal() || FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Take payment")) || !Click(TEXT("Return to counter")) || M->UI->Modal())
				{ Fail(TEXT("Premature register use mutated the unpaid ticket")); return; }
				EarlyPaymentBlocked=true;
			}
			break;
		}
		if (ActionStep==27)
		{
			static const TCHAR* Slots[]={TEXT("Merchandise"),TEXT("Merchandise2"),TEXT("Merchandise3")};
			int32 Slot=S->Counter->BasketSize()-1;
			while(Slot>=0 && S->Counter->ProductAtSlot(Slot)==ES47Product::None) --Slot;
			if (Slot>=0)
			{
				const int32 Count=S->Counter->BaggedCount(), Subtotal=S->Counter->Subtotal();
				const ES47Product Product=S->Counter->ProductAtSlot(Slot);
				if (Product>=ES47Product::SparkPlug)
				{
					auto* Pack=Cast<UStaticMeshComponent>(S->Station->ProductMesh(Slot));
					if (!Pack || !S47MidnightPackaging::HasPrint(Pack,Product))
					{ Fail(TEXT("New Caliche product is missing its checkout mesh or wrapper")); return; }
					if (LastMark==FName(Slots[Slot])) Shot(*FString::Printf(TEXT("sale-special-%d"),S47Products::Encode(Product)));
				}
				if (Use(Slots[Slot],TEXT("Scan and bag")))
				{
					if (S->Counter->ProductAtSlot(Slot)!=ES47Product::None || S->Counter->BaggedCount()!=Count+1 || S->Counter->Subtotal()<=Subtotal)
					{ Fail(TEXT("Wrong physical item scanned or quantity/amount not posted once")); return; }
					if(Till && !PaidAtRegister && !Count) { Shot(TEXT("belt")); Next=Now+.4; }
				}
			}
			else
			{
				const int32 Sales=S->Counter->SalesCents(), Total=S->Counter->Subtotal(), Tickets=S->Counter->Completed();
				int ExpectedRows=0, ExpectedReceipt=0;
				for (const FS47CheckoutLine& Line:S->Counter->Basket())
				{
					const int Row=S47Products::StockRow(Line.Product);
					if (Row>=0) ExpectedRows|=1<<Row;
					ExpectedReceipt+=S47Products::Get(Line.Product).Cents;
				}
				const auto PaidBefore=S->Station->PaidGroceries();
				if (Use(TEXT("CashRegister"),TEXT("Ring up sale")))
				{
					if(Total!=ExpectedReceipt || S->Counter->SalesCents()!=Sales+ExpectedReceipt || S->Counter->Completed()!=Tickets+1)
					{ Fail(TEXT("Register did not settle the complete basket exactly once")); return; }
					if(Wholesale)
					{
						for(int Row=0;Row<3;++Row)
						{
							const int Sold=S->Station->PaidGroceries()[Row]-PaidBefore[Row];
							if (Sold!=((ExpectedRows>>Row)&1)) { Fail(TEXT("Sold grocery count disagrees with actual receipt lines")); return; }
							WholesaleUnits+=Sold; WholesaleSales+=Sold*S47Products::Get(S47Products::Backstock[Row]).Cents;
						}
						WholesaleTill+=Total;
					}
					if (StockCount) StockReceipts+=ExpectedReceipt;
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
			else if (NightAllProof && S->Counter->Completed() == 4 && ActionStep == 0 && [&] {
				static int32 NightAllWatch = 0;
				if (NightAllWatch >= 25) return false;
				FVector FrontStand, FrontAim, TravelStand, TravelAim;
				if (!FS47MidnightStation::Anchor(TEXT("Front"), FrontStand, FrontAim) || !FS47MidnightStation::Anchor(TEXT("SectionTravel"), TravelStand, TravelAim)) return false;
				if (LastMark != FName(TEXT("NightAllWatch")))
				{
					M->Player->Place(FrontStand.X, FrontStand.Z, 0.);
					LastMark = FName(TEXT("NightAllWatch"));
				}
				const FVector AimAt(TravelStand.X, M->Player->FloorY + 1.29, TravelStand.Z);
				const FVector D = AimAt - FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z);
				M->Player->Yaw = FMath::Atan2(-D.X, -D.Z);
				M->Player->Pitch = FMath::Atan2(D.Y, FVector2D(D.X, D.Z).Size());
				++NightAllWatch;
				if (NightAllWatch >= 25) LastMark = NAME_None;
				LastProgress = Now;
				return true;
			}())
			{
				break;
			}
			else Use(TEXT("CustomerTarget"),TEXT("Talk to driver"));
			break;
		}
		switch (ActionStep)
		{
		case 0:

			if (ClickChoice(A::ReadID))
			{
				const FString Document=S->Counter->PresentedCard();
				Card=S->Counter->PaperPermit() ? Part(Document,TEXT("Date of birth   "),TEXT("\n")) : Part(Document,TEXT("DOB "),TEXT("   Expires "));
				M->UI->Close(); ++ActionStep;
			}
			break;
		case 1:
			if (Click(TEXT("Scan presented fuel card")))
			{
				File = Part(S->Counter->Summary(), TEXT("County file: "), TEXT("\n\n"));
				Tag = Part(File, TEXT("key tag "), TEXT("\n"));
				Route = Part(File, TEXT("Tonight: "), TEXT("   /"));
				Order = Part(File, TEXT("collection: "), TEXT("\n"));
				const FString FiledBirth=Part(File,TEXT("DOB "),TEXT("   key tag "));
				if (Card.IsEmpty() || FiledBirth.IsEmpty() || Tag.IsEmpty() || Route.IsEmpty() || Order.IsEmpty()) { Fail(TEXT("Incomplete account and carbon evidence")); return; }
				Mismatch = Card!=FiledBirth; ++ActionStep;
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
			if ((NightAllProof || Mind || Wire || DinerNight || Pests || Rating || StockCount || CopyTest || OrderDelivery || YardRound || Legacy) && CheckMapPacket()) break;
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
			else if (!Hunt && Mismatch)
			{
				const int Rows=S->Counter->ShelfRequest(),Sales=S->Counter->SalesCents();
				const auto Before=S->Station->ClosingStock();
				if (!ClickChoice(A::Refuse)) break;
				ActionStep=0;
				if(Wholesale)
				{
					const auto After=S->Station->ClosingStock();
					if(Sales!=S->Counter->SalesCents()) { Fail(TEXT("Refused basket posted a sale")); return; }
					for(int Row=0;Row<3;++Row)
					{
						const int Returned=After.Shelf[Row]+After.Reserve[Row]-Before.Shelf[Row]-Before.Reserve[Row];
						if(Returned!=((Rows>>Row)&1)) { Fail(TEXT("Refused grocery disappeared or returned twice")); return; }
						WholesaleReturned+=Returned;
					}
				}
			}
			else { M->UI->Close(); ActionStep=27; }
			break;
		}
		break;
	case Stage::Pump:
		if ((Intervention || WrongCustomer || Wire || DinerNight || Pests || Rating || StockCount || CopyTest || OrderCarry || YardRound || Legacy) && PlateStep < 5)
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
		if (!M->UI->Modal())
		{
			static bool PhonePictured=false;
			if (!PhonePictured)
			{
				if(LastMark!=TEXT("DispatchPhone")) { StandAt(M,TEXT("DispatchPhone")); LastMark=TEXT("DispatchPhone"); break; }
				Shot(TEXT("shop-dispatch-phone")); PhonePictured=true; Next=Now+.35; break;
			}
			Use(TEXT("DispatchPhone"),TEXT("Answer dispatch on the phone"));
		}
		else Click(S->FuelTicket(true) == S->FuelTicket() ? TEXT("Confirm driver's figures") : TEXT("Dispute figures and send the carbon copy"));
		break;
	case Stage::Prepare:
		if(BackroomHunt || HideProof) break;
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
		if(Listen)
		{
			// Both passages stay usable. Take the ordinary front-door bar before the hunt begins.
			if(!Secured)
			{
				if (AS47Props::IsDoorOpen(TEXT("gasDoor"))) Use(TEXT("Front"),TEXT("Drop the bar"));
				if (AS47Props::IsDoorOpen(TEXT("gasDoor"))) return;
				Secured=true;
				UE_LOG(LogTemp,Display,TEXT("Caliche hearing: front shop door shut before the hunt"));
			}
			StandAt(M,TEXT("Litter")); break;
		}
		if(Brace)
		{
			const bool Bay=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightBraceBay"));
			if(!StandAt(M,Bay ? TEXT("Bay") : TEXT("Front"))) { Fail(TEXT("Missing door")); return; }
			if(S->Prompt().Contains(Bay ? TEXT("Lower the service shutter") : TEXT("Drop the bar")) && M->Player->OnUse) M->Player->OnUse(TEXT("midnight:station"));
			break;
		}
		if (Caught || Injury || GoreProof) { if (!StandAt(M, TEXT("ForecourtWatch"))) { Fail(TEXT("Missing forecourt approach")); return; } break; } // S2 GORE stands with them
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
		if (Listen)
		{
			SawHunt=true;
			LostTracker=S->Station->ProbeFootstepsForTest() || LostTracker;
			return;
		}
		if (Brace) { S->Station->ProbeBraceForTest(); return; }
		if (Injury) { S->Station->ProbeInjuryForTest(); return; }
		if (GoreProof) { S->Station->ProbeGoreForTest(); return; } // S2 GORE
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
		if (FS47MidnightStaffRoom::HoldsRide()) { Use(TEXT("StaffTimeClock"),TEXT("Punch out")); break; } // STAFF ROOM: the day driver waits for the punch out
		if(Intervention && Cleanup<5)
		{
			const TCHAR* Sites[]={TEXT("IncidentParcel"),TEXT("Bin"),TEXT("IncidentMop"),TEXT("IncidentSpill"),TEXT("IncidentMop")};
			const TCHAR* Tasks[]={TEXT("Bag the broken stock"),TEXT("Dispose of incident sack"),TEXT("Take the mop"),TEXT("Mop checkout spill"),TEXT("Hang up the mop")};
			if(Use(Sites[Cleanup],Tasks[Cleanup])) ++Cleanup;
			if(Cleanup==4)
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
		if (Hunt && !Listen && (!S->Station->SensorStoppedContact() || !S->Station->SensorReport().Contains(TEXT("front pad. One contact"))))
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
		if(Legacy)
		{
			if (S->Station->RetailRemainingForTest()>0)
			{
				const auto Facing=S->Station->RetailShelfForTest();
				if (!Facing.IsNone() && Use(*Facing.ToString(),TEXT("Place"))) LastProgress=Now;
				break;
			}
			if (S->NetTill()>=S->Counter->QuotaCents())
			{
				LegacySignedFloat=FMath::Clamp(S->BuyingCash()-S->Counter->QuotaCents(),0,1000000);
				Use(TEXT("MorningRide"),TEXT("Hand over closing sheet")); break;
			}
			// Stock is complete. Only the outside/oil and refuse jobs can raise this sheet further.
			if(WorkStep==0) WorkStep=2;
		}
		if(OrderCarry)
		{
			// The open mixed carton and the paid case on the lower rack are independent inventories.
			if(WorkStep==0 && Use(TEXT("Carton"),TEXT("carton"))) ++WorkStep;
			else if(WorkStep==1 && Use(TEXT("Shelf"),TEXT("shelf"))) ++WorkStep;
			else if(WorkStep==2)
			{
				const FName Facing=S->Station->RetailShelfForTest();
				if(!Facing.IsNone() && Use(*Facing.ToString(),TEXT("Place")))
				{
					if(S->Station->RetailRemainingForTest()<=0) { Fail(TEXT("Test needs a partly filled physical carton at sign-off")); return; }
					++WorkStep;
				}
			}
			else if(WorkStep==3)
			{
				ExpectedStock=S->Station->ClosingStock();
				ExpectedFloat=FMath::Clamp(S->BuyingCash()-S->Counter->QuotaCents(),0,1000000);
				if(Use(TEXT("MorningRide"),TEXT("Hand over closing sheet"))) ++WorkStep;
			}
			break;
		}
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
					{
						// D320: say which half failed (night-all reached here for the first time with round 3 and the whole shop on)
						Fail(FString::Printf(TEXT("Wrong row changed stock or visible shelf disagrees with carton (%s on %s for row %s: carton %d before, %d after, %d expected; shelf %s; prompt now '%s')"),
							bCheck ? TEXT("wrong-row press") : TEXT("right-row press"),*Target.ToString(),*Row.ToString(),Before,S->Station->RetailRemainingForTest(),Expected,
							S->Station->RetailVisibleForTest() ? TEXT("agrees") : *S->Station->RetailVisibleWhyForTest(),*S->Prompt()));
						return;
					}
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
		else if (NightAllProof && DeliveryStep < 3)
		{
			const TCHAR* Places[] = {TEXT("DeliverySlip"),TEXT("DeliverySlip"),TEXT("Shelf")};
			const TCHAR* Expected[] = {TEXT("Sign the prepaid"),TEXT("Lift signed"),TEXT("Shelve signed")};
			if (Use(Places[DeliveryStep], Expected[DeliveryStep])) { ++DeliveryStep; LastProgress = Now; }
			break;
		}
		else if (NightAllProof && [&] {
			static int32 NightAllUvStep = 0;
			static bool NightAllUvLit = false;
			if (NightAllUvStep >= 3) return false;
			if (!NightAllUvLit) NightAllUvLit = S->ToggleUvFilter();
			const int32 Have = S->Station->UvCluesFoundCount();
			if (Have > NightAllUvStep)
			{
				NightAllUvStep = Have; LastMark = NAME_None; LastProgress = Now;
				if (NightAllUvStep >= 3 && NightAllUvLit) { S->ToggleUvFilter(); NightAllUvLit = false; }
				return true;
			}
			FVector Stand = FVector::ZeroVector, Aim = FVector::ZeroVector;
			if (NightAllUvStep == 0)
			{
				if (!FS47MidnightStation::Anchor(TEXT("ShopBreaker"), Stand, Aim)) { Fail(TEXT("Missing ShopBreaker anchor for UV clue")); return true; }
				Aim += FVector(-.14, -.28, .10);
			}
			else if (NightAllUvStep == 1)
			{
				Stand = {7974.18, 5.446, 2075.95};
				Aim = {7973.85, 5.446 + 1.26, 2075.10};
			}
			else
			{
				const double YardY = M->Player->GroundAt(7980.45, 2064.87, 5.3);
				Stand = {7980.23, YardY, 2063.00};
				Aim = {7980.23, YardY + .72, 2064.39};
			}
			const FName UvMark(*FString::Printf(TEXT("NightAllUv%d"), NightAllUvStep));
			if (LastMark != UvMark)
			{
				M->Player->Place(Stand.X, Stand.Z, 0.);
				const FVector D = Aim - FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z);
				M->Player->Yaw = FMath::Atan2(-D.X, -D.Z);
				M->Player->Pitch = FMath::Atan2(D.Y, FVector2D(D.X, D.Z).Size());
				LastMark = UvMark; LastProgress = Now;
				return true;
			}
			if (Now - LastUse >= S47Keys::UseDebounce() + .03 && M->Player->OnUse && S->Prompt().Contains(TEXT("Inspect UV phosphor marking")))
			{
				LastUse = Now;
				M->Player->OnUse(TEXT("midnight:station"));
				LastProgress = Now;
			}
			return true;
		}())
		{
			break;
		}
		else if (Use(TEXT("MorningRide"),TEXT("Hand over closing sheet")) && Roster) Shot(TEXT("roster-complete"));
		break;
	case Stage::Report:
		if(YardRound && YardStep==8)
		{
			if(!S->bPassed || S->Counter->Completed()!=6 || !S->Station->EventsReport().Contains(TEXT("One service token recovered")) ||
				S->Station->TokenBalance()!=YardWallet+1 || S->SignedTokens!=YardWallet+1 || PaidAtRegister<1)
			{ Fail(TEXT("Signed six-customer sheet did not reconcile the yard token")); return; }
			Shot(TEXT("yard-bin-signed")); ++YardStep; Next=Now+.5; break;
		}
		if(Legacy)
		{
			if (LegacyStep!=3 || !S->bPassed || S->Counter->Completed()!=6 || S->SignedStock.CaseLeft!=std::array<int,3>{0,0,1})
			{ Fail(TEXT("Legacy shift did not bank a real next-night handover")); return; }
			if(Click(TEXT("Return to title"))) { ++LegacyStep; BackAtTitle=true; }
			break;
		}
		if(OrderCarry)
		{
			if(!S->bPassed || !StockTripDone || S->Counter->Completed()!=6 || ExpectedStock.ReceivedMask!=0 || ExpectedStock.ParkedMask!=1 || ExpectedStock.CaseLeft!=std::array<int,3>{14,15,15} ||
				ExpectedStock.InvoiceNight!=5 || ExpectedStock.InvoiceCents!=S->GroceryPrice() || ExpectedStock.Remaining<=0 ||
				S->Station->GroceryBoxesForTest()!=3 || S->OpeningFloat!=ExpectedFloat)
			{ Fail(TEXT("Relief did not sign the partly received cola case and two unopened cases")); return; }
			if(Wholesale && WholesaleTill!=S->Counter->SalesCents()) { Fail(TEXT("Logged receipts do not reconcile with the signed till")); return; }
			if(WorkStep==4) { Shot(TEXT("order-carry-signed")); ++WorkStep; Next=Now+.4; }
			else if(Click(TEXT("Return to title"))) BackAtTitle=true;
			break;
		}
		if(CopyTest && (CopyStep!=7 || S->Station->PayrollReport()!=CopyCarbon || CopyCarbon.IsEmpty() || S->Station->PayrollCost()!=(PayCopy?100:0)))
		{ Fail(TEXT("Two-clerk encounter missing from closing sheet or pay changed again")); return; }
		if (Rating)
		{
			const FString Feedback=FString::Join(S->Reviews,TEXT("\n"));
			if(ShopAction!=12 || !Feedback.Contains(TEXT("paid at the register")) || !Feedback.Contains(TEXT("Cold soda after dark"))
				|| !Feedback.Contains(TEXT("Sale declined")))
			{ Fail(TEXT("Paid shelf extra, refused extra and sign observation expected on closing survey")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: two-item basket expanded after physical cleanup and shop sign, paid extra posted and refused extra left uncharged"));
		}
		if (AisleVisitor)
		{
			const FString Detail=S->Station->EventsReport();
			if (S->Counter->Completed()!=6 || S->Station->AisleLossCents()!=(LetPass ? S47Products::Get(ES47Product::Cola).Cents : 0) ||
				!Detail.Contains(LetPass ? TEXT("one cola left unpaid") : TEXT("one cola returned to stock")) ||
				S->Station->AisleLossCents()+S->Station->PayrollCost()!=(LetPass?S47Products::Get(ES47Product::Cola).Cents:0)+(PayCopy?100:0))
			{ Fail(TEXT("Door check missing or charged incorrectly: ")+Detail); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified exit shopper: %s, six normal tickets, stock %d and payroll %d cents"),LetPass?TEXT("left unpaid"):TEXT("returned cola"),S->Station->AisleLossCents(),S->Station->PayrollCost());
		}
		if (StockCount)
		{
			const FString Sheet=S->Station->StockCountReport();
			// Seed 61's cola baskets are both declined. Seed 54 pays for the hand-shelved cola.
			const FString PaidFacing=FString::Printf(TEXT("Corrected discrepancies: 1. Packs shelved by hand: 1. Taken by shoppers: %d."),PayrollStock ? 1 : 0);
			if (!StockTripDone || !Sheet.Contains(PaidFacing) ||
				S->Station->ExtraDutyCents()!=150 || !S->Station->RetailVisibleForTest())
			{ Fail(TEXT("Closing stock sheet, visible stock or receiving fee did not reconcile: ")+Sheet); return; }
			// Both shifts earn $3 in duties plus $1.50 for receiving. Only seed 54 pays a $1 duplicate payroll claim.
			const int32 ExpectedNet=StockReceipts+450-(PayrollStock ? 100 : 0);
			if (PaidAtRegister!=(PayrollStock ? 3 : 2) || S->Counter->SalesCents()!=StockReceipts ||
				PacketsChecked!=2 || PacketsHeld!=1 || S->Counter->StockLossCents()!=0 || S->Counter->WrongRefusals()!=0 ||
				!S->bFleetPosted || S->bFleetApproved!=PayrollStock || S->Station->NotedPlate()!=(PayrollStock ? TEXT("KLV 816") : TEXT("TRC 552")) ||
				S->DispatchLoss!=0 || S->PlateLoss!=0 || S->Station->PayrollCost()!=(PayrollStock ? 100 : 0) || S->NetTill()!=ExpectedNet)
			{ Fail(FString::Printf(TEXT("Backroom close: sales %d, paid tickets %d, checked/held packets %d/%d, fleet loss %d, stock loss %d, net %d"),
				S->Counter->SalesCents(),PaidAtRegister,PacketsChecked,PacketsHeld,S->PlateLoss,S->Counter->StockLossCents(),S->NetTill())); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified backroom: four counted, discrepancy corrected, wrong SKU rejected, %d hand-placed packs sold, receiving $1.50."),PayrollStock ? 1 : 0);
		}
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
		if (Listen)
		{
			if (!LostTracker || S->bCaught || !S->bPassed || S->Counter->Completed()!=6 || S->Counter->EscapedAliens()<2)
			{ Fail(TEXT("No completed hearing escape on the signed shift report")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: brief noise faded, tracker followed last heard footsteps, crouched clerk escaped and reported the shift"));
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
			if ((BackroomHunt || HideProof || GoreProof || Listen || Brace || Injury || Mind || Duo) && S->Stage==Stage::Hunt) break; // S2 GORE: real frames in the hunt
			S->Step(.10);
		}
#endif
}
