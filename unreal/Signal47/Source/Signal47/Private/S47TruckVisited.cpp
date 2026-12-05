// TRUCK-VISITED-20261205 (N-20): the truck has had a visit (see the header).
#include "S47TruckVisited.h"
#include "HAL/IConsoleManager.h"
#include "S47Abduction.h"
#include "S47Away.h"
#include "S47DoorLoop.h"
#include "S47Dread30.h"
#include "S47Drive.h"
#include "S47FarmSite.h"
#include "S47FarmWorld.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Gaze.h"
#include "S47Happenings.h"
#include "S47Hive.h"
#include "S47HiveAuthor.h"
#include "S47Main.h"
#include "S47NightTally.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Radio.h"
#include "S47Script.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47Trouble.h"
#include "S47Truck.h"
#include "S47TruckOnB.h"
#include "S47TruckTaken.h"
#include "S47Walker.h"
#include "S47World.h"

// (no file-scope using: the unity build puts other files' locals beside these)
namespace S47TruckVisitedLocal
{
	TAutoConsoleVariable<int32> CvTruckVisited(TEXT("s47.dread.TruckVisited"), 1, TEXT("TRUCK-VISITED-20261205 (N-20): 1 from night 15 after 22:00, at most once a week and twice a game, the parked truck left out of sight for 8 game minutes with the player over 80 m off is found with its headlights on, the radio up on an empty carrier and, where there is clear room to turn it in place, its nose toward tonight's Hive act; the first turn of the key does not catch (catches on the second). Never on nights 25 and 27, big nights or week-case nights, in a hunt, chase, taking or abduction, or with the player in the truck. A line in the notes when they get in. 0: nothing, as before."));

	enum class EStage : uint8 { Idle, Staged, InCab, Done };
	struct FState
	{
		int32 Seed = 0;
		TSet<int32> Nights;          // nights staged this session (for the seed)
		EStage Stage = EStage::Idle;
		int32 Night = 0;             // the visit's night
		double Unseen = 0, LastClock = -1;
		FS47Truck* Truck = nullptr;
		bool bArmed = false, bFound = false, bTurned = false, bCaughtSet = false, bForced = false;
		int32 Bearing = -1;
		double CabT = 0, LastReal = 0;
		int32 BigNight = 0; bool bBigTonight = false; // (cached once a night)
		FString Status;
	};
	FState& St() { static FState S; return S; }

	FString Key(int32 Night) { return FString::Printf(TEXT("dread_truck_visited_n%d"), Night); } // (dread_: kept quietly, S47Dread30::QuietTrace)

	// The truck the player has parked, and the area its position is in (SARO's on its land; else the one standing here).
	FS47Truck* ParkedTruck(US47World* W, FString& Frame)
	{
		if (!W || W->bDriving) return nullptr;
		if (W->TruckAt == TEXT("saro") || W->TruckAt == TEXT("motel")) { Frame = TEXT("saro"); return W->SaroTruck(); }
		Frame = W->Area;
		return W->TruckHere();
	}
	// Road-local metres between the player and the truck (1e9 when they cannot be compared).
	double DistTo(US47Main* M, const FS47Truck* T, const FString& Frame)
	{
		if (!M || !M->Player || !M->World || !T) return 1e9;
		const FVector P = M->Player->Pos;
		if (Frame == M->World->Area) return FVector2D::Distance(FVector2D(P.X, P.Z), FVector2D(T->Position.X, T->Position.Z));
		double Px = 0, Pz = 0, Tx = 0, Tz = 0;
		if (!S47OpenLand::RoadOf(M->World->Area, P.X, P.Z, Px, Pz) || !S47OpenLand::RoadOf(Frame, T->Position.X, T->Position.Z, Tx, Tz)) return 1e9;
		return FVector2D::Distance(FVector2D(Px, Pz), FVector2D(Tx, Tz));
	}
	bool InView(US47Main* M, const FS47Truck* T, const FString& Frame, double Dist)
	{
		if (!M || !M->Player || !M->World || !T || Frame != M->World->Area || Dist > S47TruckVisited::SeenWithinM) return false;
		const double Off = S47Gaze::OffDeg(M->Player->EyeUE(), M->Player->ForwardUE(), S47Three::ToUE(T->Position + FVector(0, 1, 0)));
		return Off >= 0 && Off <= S47TruckVisited::SeenDeg;
	}
	bool Busy(US47Main* M)
	{
		if (!M || !M->Freeform) return true;
		const FS47FreeformSession& F = *M->Freeform;
		const bool bHunt = (F.FarmSite && (F.FarmSite->VisitWantsGround() || F.FarmSite->BodyOut())) || (M->FieldRadio && M->FieldRadio->PresenceHunting())
			|| (F.DoorLoop && F.DoorLoop->Chasing());
		const bool bTaken = (F.Taken && F.Taken->Busy()) || (M->Away && M->Away->Abduction && M->Away->Abduction->Busy());
		const bool bTruck = M->Away && ((M->Away->TruckTaken && M->Away->TruckTaken->Busy()) || (M->Away->TruckB && M->Away->TruckB->Busy()));
		return bHunt || bTaken || bTruck || S47NightTally::Busy();
	}
	int32 UsedIn(US47Main* M, int32 FromN, int32 ToN)
	{
		FState& S = St();
		int32 N = 0;
		for (int32 I = FromN; I <= ToN; ++I) N += (S.Nights.Contains(I) || (M && M->Freeform && M->Freeform->HasFinding(Key(I)))) ? 1 : 0;
		return N;
	}
	void WeekSpan(int32 Night, int32& From, int32& To)
	{
		const int32 Wk = S47Dread30::Week(Night);
		From = (Wk - 1) * 7 + 1; To = Wk >= 4 ? 30 : Wk * 7;
	}
	// Tonight's Hive place in road-local metres: the hook act's first, else the next act still to come.
	bool HivePlace(US47Main* M, int32 Night, FVector2D& Out, FString& OutWhat)
	{
		if (!M || !M->Freeform) return false;
		const FS47FreeformSession& F = *M->Freeform;
		const FName Hook = S47HiveAuthor::HookActName(Night);
		const double Now = F.Clock();
		bool bHave = false; double BestAt = 1e18;
		for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
		{
			if (E.Night != Night || E.bAtSaro || !E.bBearing || E.bNoPlace) continue;
			FVector2D To; FString Target;
			if (!F.CrosstalkTarget(E, To, Target)) continue;
			if (!Hook.IsNone() && E.ActId == Hook) { Out = To; OutWhat = E.ActId.ToString(); return true; }
			const double At = E.ActClock >= Now ? E.ActClock - Now : 1e12 + (Now - E.ActClock);
			if (At < BestAt) { BestAt = At; Out = To; OutWhat = E.ActId.IsNone() ? Target : E.ActId.ToString(); bHave = true; }
		}
		return bHave;
	}
	FString SafePlayerClock(double Clock)
	{
		FString W = S47Script::PlayerClock(Clock);
		for (int32 I = 0; I < 3 && W.Contains(TEXT("47")); ++I) { Clock += 60.; W = S47Script::PlayerClock(Clock); }
		return W;
	}
	void Undo(US47Main* M, const TCHAR* Why)
	{
		FState& S = St();
		US47World* W = M ? M->World : nullptr;
		if (S.Stage == EStage::Staged && W && S.Truck && !W->bDriving)
		{
			FString Frame;
			if (ParkedTruck(W, Frame) == S.Truck) { S.Truck->SetLightLevel(1.); S.Truck->SetHeadlights(false); } // (as it was: the level the truck keeps, dark)
		}
		if (S.bArmed && W && W->bKeyStall) W->bKeyStall = false; // (ours and not yet taken by a trip: disarmed, driving or not)
		if (M && M->CarRadio.IsValid() && S.Stage == EStage::Staged) M->CarRadio->Carrier(0);
		if (S.Stage == EStage::Staged || S.Stage == EStage::InCab) UE_LOG(LogTemp, Display, TEXT("S47: truck visited: put back (%s)"), Why);
		S.Stage = EStage::Done; S.Truck = nullptr; S.bArmed = false; S.Status = FString::Printf(TEXT("put back (%s)"), Why);
	}

	// The change itself: lamps, carrier, the turn when it is safe, the key stall armed.
	bool Stage(US47Main* M, int32 Night, bool bForced, FString& OutLine)
	{
		FState& S = St();
		US47World* W = M ? M->World : nullptr;
		FString Frame;
		FS47Truck* T = ParkedTruck(W, Frame);
		if (!T) { OutLine = TEXT("no parked truck"); return false; }
		T->SetLightLevel(1.); T->SetHeadlights(true);
		if (M->CarRadio.IsValid()) M->CarRadio->Carrier(S47TruckVisited::CarrierHoldS);
		S.bArmed = false;
		if (!W->bKeyStall) { W->bKeyStall = true; S.bArmed = true; }
		// the turn
		FString Turn;
		S.bTurned = false; S.Bearing = -1;
		FVector2D To; FString What;
		IS47DriveArea* Area = W->LegArea(TEXT("saro"));
		const TCHAR* Why = nullptr;
		if (Frame != TEXT("saro") || T != W->SaroTruck()) Why = TEXT("not on SARO's land");
		else if (W->TruckAt != TEXT("saro")) Why = TEXT("parked at the motel (MoveParked would call it SARO's)");
		else if (!Area) Why = TEXT("no drive area");
		else if (FMath::Abs(T->Rotation.X) > S47TruckVisited::LevelRad || FMath::Abs(T->Rotation.Z) > S47TruckVisited::LevelRad) Why = TEXT("parked on a slope");
		else if (!HivePlace(M, Night, To, What)) Why = TEXT("no Hive place tonight");
		if (!Why)
		{
			const FVector ToArea = S47OpenLand::FromRoad(TEXT("saro"), To.X, To.Y);
			const double Dx = ToArea.X - T->Position.X, Dz = ToArea.Z - T->Position.Z;
			if (Dx * Dx + Dz * Dz < 900.) Why = TEXT("the Hive place is here");
			else
			{
				const double New = S47TruckVisited::HeadingAlong(Dx, Dz);
				TFunction<double(double, double)> Height;
				if (Area->HasHeight()) Height = [Area](double X, double Z) { return Area->Height(X, Z); };
				const double Clear = S47TruckVisited::TurnClear(Area->Obstacles, T->Position.X, T->Position.Z, T->Rotation.Y, New, T->HalfWidth(), T->HalfLength(),
					[Area](double X, double Z) { return Area->Blocked(X, Z) || Area->TooSteep(X, Z); }, Height, Why);
				if (Clear >= 0 && W->MoveParked(T->Position.X, T->Position.Z, New, T->Position.Y))
				{
					S.bTurned = true;
					S.Bearing = S47TruckVisited::SaidBearing(S47TruckVisited::AzimuthOfHeading(New));
					Turn = FString::Printf(TEXT("turned to %03d (cleared %.1f m; toward %s)"), S.Bearing, Clear, *What);
				}
				else if (Clear >= 0) Why = TEXT("the world would not move it");
			}
		}
		if (!S.bTurned) Turn = FString::Printf(TEXT("not turned (%s)"), Why ? Why : TEXT("?"));
		S.Stage = EStage::Staged; S.Night = Night; S.Truck = T; S.bFound = false; S.bCaughtSet = false; S.bForced = bForced; S.CabT = 0;
		S.Nights.Add(Night);
		S.Status = FString::Printf(TEXT("staged night %d, %s%s"), Night, *Turn, bForced ? TEXT(", FORCED") : TEXT(""));
		OutLine = FString::Printf(TEXT("lights on, radio on a carrier, %s"), *Turn);
		UE_LOG(LogTemp, Display, TEXT("S47: truck visited: %s%s"), *OutLine, bForced ? TEXT(" (FORCED, F10)") : TEXT(""));
		return true;
	}
}

bool S47TruckVisited::On() { return S47TruckVisitedLocal::CvTruckVisited.GetValueOnGameThread() != 0; }

bool S47TruckVisited::Gate(const FIn& In, const TCHAR*& Why)
{
	Why = TEXT("");
	if (!In.bOn) { Why = TEXT("off"); return false; }
	if (In.Night < FromNight) { Why = TEXT("before night 15"); return false; }
	if (In.Night == BarredA || In.Night == BarredB) { Why = TEXT("an authored night"); return false; }
	if (In.Hour < FromHour || In.Hour >= UntilHour) { Why = TEXT("not the hours"); return false; }
	if (In.bBig) { Why = TEXT("a big night"); return false; }
	if (In.GameUsed >= PerGame) { Why = TEXT("twice already this game"); return false; }
	if (In.bWeekUsed) { Why = TEXT("already this week"); return false; }
	if (!(In.Tonight < ChanceTonight)) { Why = TEXT("not tonight's draw"); return false; }
	if (In.bBusy) { Why = TEXT("something else is on"); return false; }
	if (In.bDriving) { Why = TEXT("in the truck"); return false; }
	if (!In.bTruck) { Why = TEXT("no parked truck"); return false; }
	if (In.bIdle || In.bLit) { Why = TEXT("the truck idles or is lit"); return false; }
	if (In.bKeyBusy) { Why = TEXT("another key stall waits"); return false; }
	return true;
}

double S47TruckVisited::StepUnseen(double Unseen, double DtGame, double Dist, bool bSeen)
{
	if (bSeen || !(Dist > AwayM)) return 0;
	return Unseen + FMath::Clamp(DtGame, 0., 60.);
}

double S47TruckVisited::HeadingAlong(double Dx, double Dz) { return FMath::Atan2(-Dx, -Dz); }

double S47TruckVisited::AzimuthOfHeading(double Heading)
{
	// the nose along (-sin h, -cos h); road-local z runs south, so north is -z (FS47Places::AzimuthOf)
	return FS47Places::AzimuthOf(0, 0, -FMath::Sin(Heading), -FMath::Cos(Heading));
}

int32 S47TruckVisited::SaidBearing(double Az)
{
	int32 D = FMath::IsFinite(Az) ? int32(FMath::RoundToDouble(FMath::Fmod(FMath::Fmod(Az, 360.) + 360., 360.))) % 360 : 0;
	// (written %03d: never with 47 in it, 047, 147, 247, 347)
	for (int32 I = 0; I < 3 && FString::Printf(TEXT("%03d"), D).Contains(TEXT("47")); ++I) D = (D + 1) % 360;
	return D;
}

double S47TruckVisited::TurnClear(const TArray<FS47Obstacle>& Obstacles, double X, double Z, double Old, double New, double HalfW, double HalfL,
	TFunctionRef<bool(double, double)> Blocked, const TFunction<double(double, double)>& Height, const TCHAR*& Why)
{
	Why = TEXT("");
	if (!FMath::IsFinite(X) || !FMath::IsFinite(Z) || !FMath::IsFinite(Old) || !FMath::IsFinite(New)) { Why = TEXT("no pose"); return -1; }
	// the sweep, old heading to new, the short way round
	const double Turn = FMath::Atan2(FMath::Sin(New - Old), FMath::Cos(New - Old));
	const int32 Steps = FMath::Max(1, FMath::CeilToInt(FMath::Abs(Turn) / SweepStepRad));
	for (int32 I = 0; I <= Steps; ++I)
		if (S47FarmWorld::TruckHits(Obstacles, X, Z, Old + Turn * double(I) / double(Steps), HalfW, HalfL, 0)) { Why = TEXT("something in the sweep"); return -1; }
	// the new footprint, grown: its edge points off blocked or too steep ground and near the ground under its middle
	const double C = FMath::Cos(New), Sn = FMath::Sin(New), Hw = HalfW + FootGrowM, Hl = HalfL + FootGrowM;
	const double Mid = Height ? Height(X, Z) : 0;
	for (int32 Ix = -2; Ix <= 2; ++Ix) for (int32 Iz = -2; Iz <= 2; ++Iz)
	{
		if (FMath::Abs(Ix) != 2 && FMath::Abs(Iz) != 2 && !(Ix == 0 && Iz == 0)) continue;
		const double Lx = Hw * Ix / 2., Lz = Hl * Iz / 2.;
		// (local x across, z along, as TruckHits turns them)
		const double Px = X + Lx * C + Lz * Sn, Pz = Z - Lx * Sn + Lz * C;
		if (Blocked(Px, Pz)) { Why = TEXT("blocked or steep ground"); return -1; }
		if (Height && FMath::Abs(Height(Px, Pz) - Mid) > MaxStepM) { Why = TEXT("uneven ground"); return -1; }
	}
	double Clear = 0;
	for (double G = .1; G <= MostClearM + 1e-6; G += .1) { if (S47FarmWorld::TruckHits(Obstacles, X, Z, New, HalfW, HalfL, -G)) break; Clear = G; }
	if (Clear < MinClearM) { Why = TEXT("too tight"); return -1; }
	return Clear;
}

void S47TruckVisited::Step(US47Main* M)
{
	using namespace S47TruckVisitedLocal;
	FState& S = St();
	if (!M || !M->IsFreeform() || !M->Freeform || !M->Freeform->Active() || !M->World || !M->Player) return;
	FS47FreeformSession& F = *M->Freeform;
	US47World* W = M->World;
	if (S.Seed != F.Seed()) { const int32 Sd = F.Seed(); S = FState(); S.Seed = Sd; }
	if (!On()) { if (S.Stage == EStage::Staged || S.Stage == EStage::InCab) Undo(M, TEXT("switched off")); return; }
	const double Clock = F.Clock();
	const double DtGame = S.LastClock < 0 ? 0 : Clock - S.LastClock;
	S.LastClock = Clock;
	const int32 Night = FS47FreeformSession::NightOf(Clock);

	if (S.Stage == EStage::Done && S.Night != Night) S.Stage = EStage::Idle;
	if (S.Stage == EStage::Staged)
	{
		if (W->bDriving && W->CabTruck() == S.Truck)
		{
			S.Stage = EStage::InCab; S.CabT = 0;
			// the lamps ran the battery down: the first turn does not catch
			if (W->Trouble.Kind() != ES47Trouble::Stall)
			{
				FS47TroubleOpts K; K.bKey = true; K.bDead = true;
				W->Trouble.Start(ES47Trouble::Stall, K);
			}
			if (W->Trouble.Kind() == ES47Trouble::Stall && W->Trouble.Turns == 0) { W->Trouble.CatchOn(2); S.bCaughtSet = true; }
			if (S.bArmed && W->bKeyStall) W->bKeyStall = false; // (not taken by the trip: ours, not left for another)
			S.bArmed = false;
			const FString Id = Key(S.Night);
			if (!F.HasFinding(Id))
				F.RecordEvidence(Id, S.bTurned
					? FString::Printf(TEXT("%s. Back at the truck: the headlights on, the radio up on a dead carrier, and it stood turned to %03d. I left it dark and quiet."), *SafePlayerClock(Clock), S.Bearing)
					: FString::Printf(TEXT("%s. Back at the truck: the headlights on and the radio up on a dead carrier. I left it dark and quiet."), *SafePlayerClock(Clock)));
			S.Status = FString::Printf(TEXT("night %d: in the cab%s"), S.Night, S.bCaughtSet ? TEXT(", catches on the second turn") : TEXT(", no stall to set"));
			UE_LOG(LogTemp, Display, TEXT("S47: truck visited: in the cab, %s"), S.bCaughtSet ? TEXT("the stall catches on the second turn") : TEXT("no stall could be set"));
			return;
		}
		// the night is over: the lamps do not burn on into the day (a forced one only at the night's change)
		if (Night != S.Night || (!S.bForced && FS47Happenings::NightHour(Clock) >= UntilHour)) { Undo(M, TEXT("the night ended unfound")); return; }
		FString Frame;
		if (ParkedTruck(W, Frame) != S.Truck) { Undo(M, TEXT("the truck moved")); return; }
		if (S.Truck->Beam() <= 0 && !S.Truck->Blinking()) { Undo(M, TEXT("its lamps were put out (a load, or another system)")); return; }
		const double Dist = DistTo(M, S.Truck, Frame);
		if (!S.bFound && Dist <= FoundM) { S.bFound = true; S.Status += TEXT(", found"); UE_LOG(LogTemp, Display, TEXT("S47: truck visited: found at %.0f m"), Dist); }
		if (M->CarRadio.IsValid()) M->CarRadio->Carrier(CarrierHoldS);
		return;
	}
	if (S.Stage == EStage::InCab)
	{
		const double Now = FPlatformTime::Seconds();
		const double Dt = S.LastReal > 0 ? FMath::Clamp(Now - S.LastReal, 0., .25) : 0.;
		S.LastReal = Now; S.CabT += Dt;
		if (S.CabT < CarrierAfterS && M->CarRadio.IsValid()) M->CarRadio->Carrier(CarrierHoldS);
		if (W->Trouble.Kind() == ES47Trouble::Stall && W->Trouble.Turns >= 1 && W->Trouble.Stage() == TEXT("pause"))
		{
			UE_LOG(LogTemp, Display, TEXT("S47: truck visited: the first turn did not catch"));
			S.Stage = EStage::Done; S.Status = FString::Printf(TEXT("night %d: done, the first turn did not catch"), S.Night);
			return;
		}
		if (!W->bDriving || W->Trouble.Kind() != ES47Trouble::Stall)
		{
			S.Stage = EStage::Done; S.Status = FString::Printf(TEXT("night %d: done (the stall %s)"), S.Night, W->bDriving ? TEXT("ended") : TEXT("left"));
		}
		return;
	}
	S.LastReal = FPlatformTime::Seconds();
	if (S.Stage != EStage::Idle) return;

	FString Frame;
	FS47Truck* T = ParkedTruck(W, Frame);
	const double Dist = DistTo(M, T, Frame);
	S.Unseen = StepUnseen(S.Unseen, DtGame, Dist, InView(M, T, Frame, Dist));
	if (Night < FromNight) return; // (cheap out: nothing below asked before night 15)
	if (S.BigNight != Night) { S.BigNight = Night; S.bBigTonight = S47Dread30::BigNightsOf(F).Contains(Night); }
	int32 WFrom = 1, WTo = 7; WeekSpan(Night, WFrom, WTo);
	FIn In;
	In.bOn = true; In.Night = Night; In.Hour = FS47Happenings::NightHour(Clock); In.bBig = S.bBigTonight;
	In.bWeekUsed = UsedIn(M, WFrom, WTo) > 0; In.GameUsed = UsedIn(M, FromNight, 30);
	In.Tonight = S47NightTally::Draw(Night, SaltTonight, F.Seed());
	In.bDriving = W->bDriving || W->CabTruck() != nullptr; In.bTruck = T != nullptr;
	In.bIdle = W->EngineIdling(); In.bLit = T && T->Beam() > 0; In.bKeyBusy = W->bKeyStall || W->Trouble.WantsKey();
	const TCHAR* Why = nullptr;
	if (S.Unseen < UnseenS || M->ModalOpen()) return;
	In.bBusy = Busy(M);
	if (!Gate(In, Why)) return;
	FString Line;
	Stage(M, Night, false, Line);
}

bool S47TruckVisited::Force(US47Main* M, FString& Out)
{
	using namespace S47TruckVisitedLocal;
	FState& S = St();
	if (!On()) { Out = TEXT("s47.dread.TruckVisited is 0"); return false; }
	if (!M || !M->IsFreeform() || !M->Freeform || !M->World) { Out = TEXT("no Freeform game"); return false; }
	if (S.Stage == EStage::Staged || S.Stage == EStage::InCab) { Out = TEXT("a visit is already under way"); return false; }
	if (S.Seed != M->Freeform->Seed()) { const int32 Sd = M->Freeform->Seed(); S = FState(); S.Seed = Sd; }
	US47World* W = M->World;
	FString Frame;
	FS47Truck* T = ParkedTruck(W, Frame);
	if (W->bDriving || !T) { Out = TEXT("the truck is not parked here (get out of it first)"); return false; }
	if (Busy(M)) { Out = TEXT("something else is on (a hunt, a taking, a loud act)"); return false; }
	if (W->EngineIdling() || T->Beam() > 0) { Out = TEXT("the truck idles or is lit"); return false; }
	const int32 Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
	return Stage(M, Night, true, Out);
}

FString S47TruckVisited::StatusLine()
{
	using namespace S47TruckVisitedLocal;
	const FState& S = St();
	if (!On()) return TEXT("truck visited: off");
	return FString::Printf(TEXT("truck visited: %s; unseen %.0f s; nights %d"), S.Status.IsEmpty() ? TEXT("none yet") : *S.Status, S.Unseen, S.Nights.Num());
}

bool S47TruckVisited::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s truck visited: %s"), b ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= b; };
	const TCHAR* Why = nullptr;
	// the gates
	{
		FIn In; In.Night = 16; In.Hour = 23; In.Tonight = .1f;
		const bool bYes = Gate(In, Why);
		FIn X = In; X.Night = 14; const bool bEarlyNight = !Gate(X, Why);
		X = In; X.Hour = 21.9; const bool bEarlyHour = !Gate(X, Why);
		X = In; X.Hour = 29.5; const bool bDawn = !Gate(X, Why);
		X = In; X.Night = 25; const bool b25 = !Gate(X, Why);
		X = In; X.Night = 27; const bool b27 = !Gate(X, Why);
		X = In; X.bBig = true; const bool bBig = !Gate(X, Why);
		X = In; X.bWeekUsed = true; const bool bWeek = !Gate(X, Why);
		X = In; X.GameUsed = 2; const bool bGame = !Gate(X, Why);
		X = In; X.bBusy = true; const bool bBusy = !Gate(X, Why);
		X = In; X.bDriving = true; const bool bCab = !Gate(X, Why);
		X = In; X.bLit = true; const bool bLit = !Gate(X, Why);
		X = In; X.bKeyBusy = true; const bool bKey = !Gate(X, Why);
		X = In; X.Tonight = .9f; const bool bDraw = !Gate(X, Why);
		X = In; X.bOn = false; const bool bOff = !Gate(X, Why);
		Check(bYes && bEarlyNight && bEarlyHour && bDawn && b25 && b27 && bBig && bWeek && bGame && bBusy && bCab && bLit && bKey && bDraw && bOff,
			FString::Printf(TEXT("gates: night 16 23:00 yes (%d); never before night 15 (%d) or 22:00 (%d), from 05:00 (%d), nights 25/27 (%d/%d), big nights (%d), more than once a week (%d) or twice a game (%d), in a hunt or taking (%d), in the truck (%d), lit (%d), another stall (%d), off the draw (%d), off (%d)"),
				bYes, bEarlyNight, bEarlyHour, bDawn, b25, b27, bBig, bWeek, bGame, bBusy, bCab, bLit, bKey, bDraw, bOff));
	}
	// the unseen time: only away and out of view
	{
		double U = 0;
		for (int32 I = 0; I < 9; ++I) U = StepUnseen(U, 60, 120, false);
		const bool bAway = U >= UnseenS;
		const bool bSeenReset = StepUnseen(U, 60, 120, true) == 0;
		const bool bNearReset = StepUnseen(U, 60, AwayM, false) == 0;
		const bool bJump = StepUnseen(0, 3600, 120, false) <= 60;
		Check(bAway && bSeenReset && bNearReset && bJump, FString::Printf(TEXT("unseen: 9 game minutes away and unseen pass %.0f s (%d); in view resets (%d); within %.0f m resets (%d); a skip counts at most a minute (%d)"),
			UnseenS, bAway, bSeenReset, AwayM, bNearReset, bJump));
	}
	// the heading: the nose along a direction, and its azimuth
	{
		const bool bNorth = FMath::IsNearlyEqual(AzimuthOfHeading(HeadingAlong(0, -1)), 0., .01) || FMath::IsNearlyEqual(AzimuthOfHeading(HeadingAlong(0, -1)), 360., .01);
		const bool bEast = FMath::IsNearlyEqual(AzimuthOfHeading(HeadingAlong(1, 0)), 90., .01);
		const bool bSouth = FMath::IsNearlyEqual(AzimuthOfHeading(HeadingAlong(0, 1)), 180., .01);
		const bool bZero = FMath::IsNearlyEqual(HeadingAlong(0, -1), 0., 1e-9);
		const bool b47 = SaidBearing(47.2) == 48 && SaidBearing(147) == 148 && SaidBearing(246.6) == 248 && SaidBearing(347.4) == 348 && SaidBearing(-148) == 212 && SaidBearing(359.7) == 0;
		Check(bNorth && bEast && bSouth && bZero && b47, FString::Printf(TEXT("heading: north %d, east %d, south %d, heading 0 faces -z %d, the written bearing never has 47 in it: 47, 147, 247, 347 written one on (%d)"), bNorth, bEast, bSouth, bZero, b47));
	}
	// the turn's clearance
	{
		const auto Free = [](double, double) { return false; };
		const TFunction<double(double, double)> Flat;
		TArray<FS47Obstacle> None;
		const double Open = TurnClear(None, 0, 0, 0, 1.4, 1.05, 2.75, Free, Flat, Why);
		TArray<FS47Obstacle> Rock; Rock.Add(FS47Obstacle::Circle(2.6, 0, .6)); // beside the cab: the sweep hits it
		const double Swept = TurnClear(Rock, 0, 0, 0, UE_DOUBLE_PI / 2, 1.05, 2.75, Free, Flat, Why);
		TArray<FS47Obstacle> Fence; Fence.Add(FS47Obstacle::Box(1.4, 1.6, -10, 10)); // a fence along the side: no room to turn
		const double Tight = TurnClear(Fence, 0, 0, 0, UE_DOUBLE_PI / 2, 1.05, 2.75, Free, Flat, Why);
		const double Steep = TurnClear(None, 0, 0, 0, 1.0, 1.05, 2.75, [](double X, double) { return X > 2.5; }, Flat, Why);
		const TFunction<double(double, double)> Bank = [](double X, double) { return X > 1.5 ? .6 : 0.; };
		const double Uneven = TurnClear(None, 0, 0, 0, UE_DOUBLE_PI / 2, 1.05, 2.75, Free, Bank, Why);
		TArray<FS47Obstacle> Far; Far.Add(FS47Obstacle::Box(8, 9, -2, 2));
		const double Room = TurnClear(Far, 0, 0, 0, .3, 1.05, 2.75, Free, Flat, Why);
		Check(Open >= MostClearM - .05 && Swept < 0 && Tight < 0 && Steep < 0 && Uneven < 0 && Room >= MinClearM && Room < MostClearM,
			FString::Printf(TEXT("the turn: open ground clears %.1f m; a rock in the sweep %.1f, a fence alongside %.1f, steep ground %.1f, a bank %.1f all refuse; a wall 8 m off clears %.1f m"),
				Open, Swept, Tight, Steep, Uneven, Room));
	}
	// the key: a stall found dead with CatchOn(2) does not catch on the first turn, and catches on the second
	{
		struct FFlat : IS47DriveArea { virtual FS47Surface Surface(double, double) const override { return { ES47SurfaceKind::Gravel, 1, 30, .8 }; } } Area;
		FS47Truck Truck; // (unbound: no scene)
		FS47DriveController D(nullptr, &Area); D.Place(FVector::ZeroVector, 0);
		FS47TruckTrouble Tr;
		FS47TroubleOpts K; K.bKey = true; K.bDead = true;
		Tr.Start(ES47Trouble::Stall, K); Tr.CatchOn(2);
		const auto Run = [&](double Secs) { for (double T = 0; T < Secs; T += .05) Tr.Step(.05, D, Truck, nullptr, false); };
		Run(.2);
		const bool bWants = Tr.WantsKey() && !D.bEngine;
		const bool bTurn1 = Tr.TurnKey(); Run(1.4);
		const bool bFirstFailed = Tr.Stage() == TEXT("pause") && !D.bEngine && Tr.WantsKey();
		const bool bTurn2 = Tr.TurnKey(); Run(1.4);
		const bool bCaught = D.bEngine && Tr.Turns == 2;
		Run(1.2);
		const bool bClear = Tr.Kind() == ES47Trouble::None;
		Check(bWants && bTurn1 && bFirstFailed && bTurn2 && bCaught && bClear, FString::Printf(TEXT("the key: dead and waiting (%d); the first turn does not catch (%d, %d); the second catches (%d, %d), and it runs clear (%d)"),
			bWants, bTurn1, bFirstFailed, bTurn2, bCaught, bClear));
	}
	return bOk;
}
