#include "S47AlienAIRisk.h"
#include "S47RoswellBrain.h"
#include "S47AlienAI.h"
#include "S47FieldChase.h"
#include "S47Noise.h"
#include "S47Sneak.h"
#include "S47Observe.h"
#include "S47TallOne.h"

namespace
{
	using FRiskBrain = FS47RoswellBrain;
	using FRiskIn = FS47RoswellBrain::FInput;
	using FRiskSound = FS47RoswellBrain::FNoise;
	using ERiskMode = FS47RoswellBrain::EMode;
	using ERiskState = FS47RoswellBrain::EState;

	double RiskFlat(const FVector& A, const FVector& B) { return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z)); }
	double RiskCross(const FVector2D& O, const FVector2D& A, const FVector2D& B) { return (A.X - O.X) * (B.Y - O.Y) - (A.Y - O.Y) * (B.X - O.X); }
	// Two stretches on the ground cross (touching at an end is not crossing).
	bool RiskCrosses(const FVector2D& P1, const FVector2D& P2, const FVector2D& Q1, const FVector2D& Q2)
	{
		const double D1 = RiskCross(Q1, Q2, P1), D2 = RiskCross(Q1, Q2, P2), D3 = RiskCross(P1, P2, Q1), D4 = RiskCross(P1, P2, Q2);
		return ((D1 > 0 && D2 < 0) || (D1 < 0 && D2 > 0)) && ((D3 > 0 && D4 < 0) || (D3 < 0 && D4 > 0));
	}

	// A small place of walls on the ground plane (three-space x and z), for the brain's world callbacks. A wall with a door number is
	// a doorway: walked through while that door is open; seen through only if it is open and not hung with something (bCurtain).
	// bGlass (the controls): every wall is seen and heard through, none walked through.
	struct FRiskWall { FVector2D A = FVector2D::ZeroVector, B = FVector2D::ZeroVector; int32 Door = -1; bool bCurtain = false; };
	struct FRiskMap
	{
		TArray<FRiskWall> Walls;
		TArray<bool> Open;
		TArray<FVector> Nodes; // a step before and after each doorway, for the routes
		TArray<FS47RoswellBrain::FPoint> Points;
		bool bGlass = false;

		bool Blocked(const FVector& From, const FVector& To, bool bSightLine) const
		{
			if (bSightLine && bGlass) return false;
			const FVector2D P1(From.X, From.Z), P2(To.X, To.Z);
			for (const FRiskWall& W : Walls)
			{
				const bool bOpenNow = W.Door >= 0 && Open.IsValidIndex(W.Door) && Open[W.Door];
				if (bOpenNow && !(bSightLine && W.bCurtain)) continue;
				if (RiskCrosses(P1, P2, W.A, W.B)) return true;
			}
			return false;
		}
		// The shortest way over the doorways' steps; empty: none.
		TArray<FVector> Path(const FVector& From, const FVector& To) const
		{
			TArray<FVector> N; N.Add(From); N.Append(Nodes); N.Add(To);
			const int32 Num = N.Num();
			TArray<double> Cost; Cost.Init(1e18, Num);
			TArray<int32> Prev; Prev.Init(-1, Num);
			TArray<bool> Done; Done.Init(false, Num);
			Cost[0] = 0;
			for (;;)
			{
				int32 U = -1;
				for (int32 I = 0; I < Num; ++I) if (!Done[I] && Cost[I] < 1e17 && (U < 0 || Cost[I] < Cost[U])) U = I;
				if (U < 0 || U == Num - 1) break;
				Done[U] = true;
				for (int32 V = 1; V < Num; ++V)
				{
					if (Done[V] || Blocked(N[U], N[V], false)) continue;
					const double C = Cost[U] + RiskFlat(N[U], N[V]);
					if (C < Cost[V] - 1e-9) { Cost[V] = C; Prev[V] = U; }
				}
			}
			TArray<FVector> Out;
			if (Prev[Num - 1] < 0) return Out;
			for (int32 I = Num - 1; I > 0; I = Prev[I]) Out.Insert(N[I], 0);
			return Out;
		}
		// The callbacks hold this map by address: keep it where it is while the world is in use.
		FS47RoswellBrain::FWorld World() const
		{
			FS47RoswellBrain::FWorld W;
			W.Points = Points;
			W.CanStand = [](const FVector& P) { return !P.ContainsNaN(); };
			W.CanMove = [this](const FVector& From, const FVector& To) { return !Blocked(From, To, false); };
			W.Sight = [this](const FVector& From, const FVector& To) { return !Blocked(From, To, true); };
			W.FindPath = [this](const FVector& From, const FVector& To) { return Path(From, To); };
			return W;
		}
	};

	// What it decided and did this tick (not what it perceived: the tests hold that apart, as their precondition).
	struct FRiskRow
	{
		ERiskState State = ERiskState::Idle;
		FString Target;
		FVector Pos = FVector::ZeroVector, Known = FVector::ZeroVector, Look = FVector::ZeroVector;
		double Yaw = 0, Head = 0, Crouch = 0;
		bool bMemory = false, bContact = false;
		int32 Route = 0;
	};
	FRiskRow RiskRowOf(const FRiskBrain& B)
	{
		FRiskRow R;
		R.State = B.State; R.Target = B.TargetId; R.Pos = B.Pos; R.Known = B.LastKnownPlayer; R.Look = B.LookTarget;
		R.Yaw = B.Yaw; R.Head = B.HeadYaw; R.Crouch = B.Crouch; R.bMemory = B.bHasPlayerMemory; R.bContact = B.bContact; R.Route = B.Route().Num();
		return R;
	}
	// Empty: the two runs are the same, tick for tick, to the last bit. Else the first tick they part at, and in what.
	FString RiskFirstDiff(const TArray<FRiskRow>& A, const TArray<FRiskRow>& B)
	{
		if (A.Num() != B.Num()) return FString::Printf(TEXT("the runs are %d and %d ticks long"), A.Num(), B.Num());
		for (int32 T = 0; T < A.Num(); ++T)
		{
			const FRiskRow& X = A[T]; const FRiskRow& Y = B[T];
			FString D;
			if (X.State != Y.State) D += FString::Printf(TEXT(" State %s/%s"), FRiskBrain::StateName(X.State), FRiskBrain::StateName(Y.State));
			if (X.Target != Y.Target) D += FString::Printf(TEXT(" TargetId '%s'/'%s'"), *X.Target, *Y.Target);
			if (X.bMemory != Y.bMemory) D += FString::Printf(TEXT(" bHasPlayerMemory %d/%d"), X.bMemory ? 1 : 0, Y.bMemory ? 1 : 0);
			if (X.Known != Y.Known) D += FString::Printf(TEXT(" LastKnownPlayer (%.2f %.2f)/(%.2f %.2f)"), X.Known.X, X.Known.Z, Y.Known.X, Y.Known.Z);
			if (X.Route != Y.Route) D += FString::Printf(TEXT(" route points %d/%d"), X.Route, Y.Route);
			if (X.Pos != Y.Pos) D += FString::Printf(TEXT(" Pos (%.2f %.2f)/(%.2f %.2f)"), X.Pos.X, X.Pos.Z, Y.Pos.X, Y.Pos.Z);
			if (X.Look != Y.Look) D += TEXT(" LookTarget");
			if (X.Yaw != Y.Yaw || X.Head != Y.Head) D += TEXT(" Yaw/HeadYaw");
			if (X.Crouch != Y.Crouch) D += TEXT(" Crouch");
			if (X.bContact != Y.bContact) D += TEXT(" bContact");
			if (!D.IsEmpty()) return FString::Printf(TEXT("tick %d (%.2f s):%s"), T, (T + 1) * .05, *D);
		}
		return FString();
	}

	constexpr double RiskDt = .05; // one of the brain's own steps a tick

	// ALIEN-AI-CONTRACT-20261122: what the brain knew each tick (its Sense, as Tick calls it: one step a tick at RiskDt) and what it was
	// allowed. Replayed through FS47RoswellBrain::Decide alone, with no FInput, the same seed must do the same, tick for tick.
	struct FRiskKnew { TArray<FS47Observed> Obs; TArray<FS47RoswellBrain::FRules> Rules; };
	bool RiskSameKnew(const FRiskKnew& A, const FRiskKnew& B)
	{
		if (A.Obs.Num() != B.Obs.Num()) return false;
		for (int32 T = 0; T < A.Obs.Num(); ++T)
		{
			const FS47RoswellBrain::FRules &X = A.Rules[T], &Y = B.Rules[T];
			if (!S47Observe::Same(A.Obs[T], B.Obs[T]) || X.bHeld != Y.bHeld || X.bCanContact != Y.bCanContact || X.bStareFreeze != Y.bStareFreeze || X.HoldBack != Y.HoldBack) return false;
		}
		return true;
	}
	// Feeds the brain one tick: through its senses (recording what it knew), or, replaying, from what another run knew at that tick.
	void RiskFeed(FRiskBrain& B, int32 T, const FRiskIn& In, const FS47RoswellBrain::FWorld& W, FRiskKnew& Knew, const FRiskKnew* Replay)
	{
		if (Replay) { B.Decide(RiskDt, Replay->Obs[T], Replay->Rules[T], W); return; }
		Knew.Obs.Add(B.Sense(In, W)); Knew.Rules.Add(FS47RoswellBrain::RulesOf(In));
		B.Tick(RiskDt, In, W);
	}

	// ---------------- 1: a hidden player (a wall, the player behind it, a can landing on the near side) ----------------
	struct FRiskHide
	{
		FVector Feet = FVector(1.5, 0, 7), Eye = FVector(1.5, 1.62, 7), Forward = FVector(1, 0, 0);
		double Quiet = 0;
		bool bCanContact = true;
	};
	struct FRiskWallRun { TArray<FRiskRow> Rows; FRiskKnew Knew; bool bKnew = false, bBlind = true, bHeardCan = false; };
	// One second in plain view on the near side of the wall, then gone behind it (H), still and silent; at two seconds a can lands on
	// the near side, a metre and a half from where the hidden player may stand. bLeak (the control): the wall is glass and a sound
	// comes from where the player is.
	// Replay: decide from that run's knowing alone (ALIEN-AI-CONTRACT), the player's inputs still made but never handed to the brain.
	FRiskWallRun RiskWallRun(ERiskMode Mode, int32 Seed, const FRiskHide& H, bool bLeak, const FRiskKnew* Replay = nullptr)
	{
		FRiskMap Map;
		Map.Walls.Add({ FVector2D(-40, 6), FVector2D(40, 6), -1, false });
		Map.Points = { { TEXT("crate-west"), FVector(-5, 0, 2), true, false, false }, { TEXT("crate-east"), FVector(5, 0, 3), true, false, false },
			{ TEXT("open-south"), FVector(0, 0, -6), false, false, false }, { TEXT("window"), FVector(-2, 0, 4.5), true, false, true } };
		Map.bGlass = bLeak;
		const FS47RoswellBrain::FWorld W = Map.World();
		FRiskBrain B; B.Start(Mode, FVector::ZeroVector, 0, Seed);
		if (Mode == ERiskMode::Hunt) { B.SearchFor = 12; B.SearchRadius = 3.5; }
		const FVector Seen(1.5, 0, 5), Can(1.5, 0, 5.5);
		FRiskWallRun Out;
		for (int32 T = 0; T < 600; ++T)
		{
			FRiskIn In;
			if (T < 20) { In.PlayerFeet = Seen; In.PlayerEye = Seen + FVector(0, 1.62, 0); In.PlayerForward = FVector(0, 0, 1); }
			else { In.PlayerFeet = H.Feet; In.PlayerEye = H.Eye; In.PlayerForward = H.Forward; In.PlayerQuiet = H.Quiet; In.bCanContact = H.bCanContact; }
			TArray<FRiskSound, TInlineAllocator<4>> Sounds;
			if (T >= 40 && T < 46) Sounds.Add(FRiskSound{ Can, .8 });
			if (bLeak && T >= 20) Sounds.Add(FRiskSound{ In.PlayerFeet, 2. });
			B.Offer(In, Sounds);
			RiskFeed(B, T, In, W, Out.Knew, Replay);
			Out.Rows.Add(RiskRowOf(B));
			if (T == 19) Out.bKnew = B.bSeesPlayer && B.bHasPlayerMemory && B.LastKnownPlayer.Equals(Seen);
			if (T >= 20) Out.bBlind &= !B.bSeesPlayer && !B.bPlayerSeesMe;
			if (T == 41) Out.bHeardCan = B.bHasPlayerMemory && B.LastKnownPlayer.Equals(Can);
		}
		return Out;
	}

	// ---------------- 3: two rooms, a main door and a way round ----------------
	// A wall along z = 5 with the main door at x = 0 (door 0) and a second doorway at x = 2 (door 1, hung with strips: walked through,
	// never seen through); side walls at x = -6 and 6, which the player's two hidden ways end behind. The same place seen from the
	// other room is its mirror in z = 5 (the test's «both ways»). Small on purpose: a hunt forgets a place it has not reached in 16 s.
	FRiskMap RiskTwoRooms()
	{
		FRiskMap Map;
		Map.Walls.Add({ FVector2D(-40, 5), FVector2D(-.6, 5), -1, false });
		Map.Walls.Add({ FVector2D(-.6, 5), FVector2D(.6, 5), 0, false });
		Map.Walls.Add({ FVector2D(.6, 5), FVector2D(1.4, 5), -1, false });
		Map.Walls.Add({ FVector2D(1.4, 5), FVector2D(2.6, 5), 1, true });
		Map.Walls.Add({ FVector2D(2.6, 5), FVector2D(40, 5), -1, false });
		Map.Walls.Add({ FVector2D(-6, -30), FVector2D(-6, 40), -1, false });
		Map.Walls.Add({ FVector2D(6, -30), FVector2D(6, 40), -1, false });
		Map.Open = { true, true };
		Map.Nodes = { FVector(0, 0, 4.3), FVector(0, 0, 5.7), FVector(2, 0, 4.3), FVector(2, 0, 5.7) };
		Map.Points = { { TEXT("near-crate"), FVector(-4.5, 0, 0), true, false, false }, { TEXT("near-shelf"), FVector(4, 0, -3), true, false, false },
			{ TEXT("far-desk"), FVector(-4, 0, 10), true, false, false }, { TEXT("far-locker"), FVector(3, 0, 13), true, false, false } };
		return Map;
	}
	struct FRiskRouteRun
	{
		TArray<FRiskRow> Rows;
		FRiskKnew Knew;
		bool bBlind = true, bBegan = false, bHidAcross = false;
		double Nearest = 1e9, CrossX = 1e9;
		int32 Crossings = 0, GaveUps = 0;
	};
	FVector RiskMirror(const FVector& P, bool bBack) { return bBack ? FVector(P.X, P.Y, 10. - P.Z) : P; }

	// A hunt: the player stands in the other room, seen through the open main door, for a second. The door shuts, and the player goes
	// off low and quiet (1.2 m/s, crouched: heard to 3.6 m) to the west (Side -1) or the east (1), ending behind that side's wall.
	// Defer over 1: the route search is granted only every Defer-th tick (a shared budget), which is not a shut way.
	FRiskRouteRun RiskHuntRun(bool bBack, int32 Seed, double Side, int32 Defer, bool bLeak, const FRiskKnew* Replay = nullptr)
	{
		FRiskMap Map = RiskTwoRooms();
		for (FS47RoswellBrain::FPoint& P : Map.Points) P.Pos = RiskMirror(P.Pos, bBack);
		Map.bGlass = bLeak;
		FS47RoswellBrain::FWorld W = Map.World();
		int32 Tick = 0;
		if (Defer > 1) W.PlanningReady = [&Tick, Defer] { return Tick % Defer == 0; };
		const FVector Start = RiskMirror(FVector(0, 0, 1.5), bBack), Last = RiskMirror(FVector(0, 0, 8), bBack), End = RiskMirror(FVector(9. * Side, 0, 11), bBack);
		const FVector Way = (End - Last).GetSafeNormal();
		const double Length = FVector::Dist(Last, End);
		FRiskBrain B; B.Start(ERiskMode::Hunt, Start, bBack ? UE_DOUBLE_PI : 0., Seed);
		B.SearchFor = 12; B.SearchRadius = 3.5;
		FRiskRouteRun Out;
		for (Tick = 0; Tick < 1200; ++Tick)
		{
			FRiskIn In;
			if (Tick < 20) { In.PlayerFeet = Last; In.PlayerEye = Last + FVector(0, 1.62, 0); In.PlayerForward = (Start - Last).GetSafeNormal(); }
			else
			{
				Map.Open[0] = false;
				const double Gone = FMath::Min(1.2 * (Tick - 20) * RiskDt, Length);
				In.PlayerFeet = Last + Way * Gone; In.PlayerEye = In.PlayerFeet + FVector(0, 1., 0); In.PlayerForward = Way;
				In.PlayerSpeed = Gone < Length ? 1.2 : 0.; In.PlayerQuiet = 1;
				Out.bBegan = true;
			}
			TArray<FRiskSound, TInlineAllocator<4>> Sounds;
			if (bLeak && Tick >= 20) Sounds.Add(FRiskSound{ In.PlayerFeet, 2. });
			B.Offer(In, Sounds);
			const FVector Before = B.Pos;
			RiskFeed(B, Tick, In, W, Out.Knew, Replay);
			Out.Rows.Add(RiskRowOf(B));
			if (Tick >= 20) Out.bBlind &= !B.bSeesPlayer && !B.bPlayerSeesMe && FVector::Dist(B.Eye(), In.PlayerFeet) > S47Sneak::StepReach(In.PlayerSpeed, In.PlayerQuiet);
			Out.Nearest = FMath::Min(Out.Nearest, RiskFlat(B.Pos, Last));
			if ((Before.Z - 5.) * (B.Pos.Z - 5.) < 0) { ++Out.Crossings; Out.CrossX = B.Pos.X; }
		}
		Out.GaveUps = B.GaveUps;
		return Out;
	}

	// A flight: a curious one with the player come close up to it, the main door behind it shut all along. As it bolts, the player is
	// gone, behind the west wall (Side -1) or the east (1), still. Its best cover is in the other room, round by the second doorway.
	FRiskRouteRun RiskFleeRun(bool bBack, int32 Seed, double Side, bool bLeak)
	{
		FRiskMap Map = RiskTwoRooms();
		for (FS47RoswellBrain::FPoint& P : Map.Points) P.Pos = RiskMirror(P.Pos, bBack);
		Map.Open[0] = false;
		Map.bGlass = bLeak;
		const FS47RoswellBrain::FWorld W = Map.World();
		const FVector Start = RiskMirror(FVector(0, 0, 3), bBack), Near = RiskMirror(FVector(0, 0, .6), bBack), Hidden = RiskMirror(FVector(9. * Side, 0, -2), bBack);
		FRiskBrain B; B.Start(ERiskMode::Curious, Start, bBack ? 0. : UE_DOUBLE_PI, Seed);
		FRiskRouteRun Out;
		for (int32 Tick = 0; Tick < 1200; ++Tick)
		{
			FRiskIn In;
			const bool bGone = Out.bBegan;
			if (!bGone) { In.PlayerFeet = Near; In.PlayerEye = Near + FVector(0, 1.62, 0); In.PlayerForward = (Start - Near).GetSafeNormal(); }
			else { In.PlayerFeet = Hidden; In.PlayerEye = Hidden + FVector(0, 1.62, 0); In.PlayerForward = FVector(Side, 0, 0); }
			TArray<FRiskSound, TInlineAllocator<4>> Sounds;
			if (bLeak && bGone) Sounds.Add(FRiskSound{ In.PlayerFeet, 2. });
			B.Offer(In, Sounds);
			const FVector Before = B.Pos;
			B.Tick(RiskDt, In, W);
			Out.Rows.Add(RiskRowOf(B));
			if (bGone) Out.bBlind &= !B.bSeesPlayer && !B.bPlayerSeesMe;
			if (!bGone && B.State == ERiskState::Flee) Out.bBegan = true;
			if ((Before.Z - 5.) * (B.Pos.Z - 5.) < 0) { ++Out.Crossings; Out.CrossX = B.Pos.X; }
			if (B.State == ERiskState::Hide && (B.Pos.Z - 5.) * (Start.Z - 5.) < 0) Out.bHidAcross = true;
		}
		return Out;
	}

	// ---------------- ALIEN-AI-CONTRACT-20261122: a small one leaving, the player hidden west or east ----------------
	// A yard between two long walls (x = -8 and 8), its cover round it; the player behind the west wall (Side -1) or the east (1),
	// still and silent. bSeenFirst: first a second in plain view six metres in front of it, looking away, then gone behind that wall.
	// At two seconds it is told to go (its time up, as FS47RoswellGroup does it): Leave() on the contract, Leave(the true feet) before.
	struct FRiskLeaveRun { TArray<FRiskRow> Rows; bool bBlind = true, bLeft = false, bKnewSeen = false; double Went = 0, FromSeenAt = 0, FromSeenEnd = 0; };
	FRiskLeaveRun RiskLeaveRun(int32 Seed, double Side, bool bSeenFirst, bool bContract)
	{
		FRiskMap Map;
		Map.Walls.Add({ FVector2D(-8, -40), FVector2D(-8, 40), -1, false });
		Map.Walls.Add({ FVector2D(8, -40), FVector2D(8, 40), -1, false });
		Map.Points = { { TEXT("north-west"), FVector(-5, 0, 6), true, false, false }, { TEXT("north-east"), FVector(5, 0, 6), true, false, false },
			{ TEXT("south-west"), FVector(-5, 0, -6), true, false, false }, { TEXT("south-east"), FVector(5, 0, -6), true, false, false },
			{ TEXT("west"), FVector(-6, 0, 0), false, false, false }, { TEXT("east"), FVector(6, 0, 0), false, false, false }, { TEXT("south"), FVector(0, 0, -7), true, false, false } };
		const FS47RoswellBrain::FWorld W = Map.World();
		FRiskBrain B; B.Start(ERiskMode::Curious, FVector::ZeroVector, 0, Seed);
		const FVector Seen(0, 0, 6), Hidden(12. * Side, 0, 2);
		FRiskLeaveRun Out;
		for (int32 T = 0; T < 800; ++T)
		{
			FRiskIn In;
			const bool bShown = bSeenFirst && T < 20;
			In.PlayerFeet = bShown ? Seen : Hidden; In.PlayerEye = In.PlayerFeet + FVector(0, 1.62, 0); In.PlayerForward = bShown ? FVector(0, 0, 1) : FVector(Side, 0, 0);
			if (T == 40)
			{
				Out.bKnewSeen = B.bHasPlayerMemory && B.LastKnownPlayer.Equals(Seen) && B.KnownBy == ES47From::Sight;
				Out.FromSeenAt = RiskFlat(B.Pos, Seen);
				if (bContract) B.Leave(); else B.Leave(In.PlayerFeet);
			}
			const double Was = B.DistanceTravelled;
			B.Tick(RiskDt, In, W);
			if (T >= 40) Out.Went += B.DistanceTravelled - Was;
			Out.Rows.Add(RiskRowOf(B));
			if (!bShown) Out.bBlind &= !B.bSeesPlayer && !B.bPlayerSeesMe && !(B.bHasPlayerMemory && B.LastKnownPlayer.Equals(Hidden));
		}
		Out.bLeft = B.Leaving();
		Out.FromSeenEnd = RiskFlat(B.Pos, Seen);
		return Out;
	}

	// ---------------- the shared brain (S47AlienAI), as its owner feeds it ----------------
	struct FRiskAiRow { S47AlienAI::EState State = S47AlienAI::EState::Lurk; double Heading = 0, Pace = 0, Low = 0, Shown = 1; bool bRun = false; FVector2D At = FVector2D::ZeroVector; };
	// Four seconds in plain view twelve metres off (lamp on, not stared at), then sixteen with nothing between them to see by: the
	// player at Hidden, looking along Gaze (radians). bLeak (the control): it can see the player all along.
	// bOwner (ALIEN-OWNER-20261123): the Tall One through its one decision owner (FS47TallOne::Think), as FS47DevWaves calls it now.
	TArray<FRiskAiRow> RiskAiRun(S47AlienAI::EKind K, int32 Night, const FVector2D& Hidden, double Gaze, S47AlienAI::EUse Use, bool bLeak, bool bOwner = false)
	{
		using namespace S47AlienAI;
		FBrain B; Begin(B, K, 3, Use);
		FKnown Mem;
		FVector2D At(0, 0);
		double Yaw = 0;
		const double Dt = 1. / 60.;
		TArray<FRiskAiRow> Rows;
		for (int32 T = 0; T < 1200; ++T)
		{
			const bool bPlain = T < 240;
			const FVector2D Player = bPlain ? FVector2D(12, 0) : Hidden;
			const FVector2D To = Player - At;
			FSense S;
			S.Dist = To.Size(); S.Face = FMath::Atan2(To.Y, To.X);
			const FVector2D Ahead = bPlain ? FVector2D(0, 1) : FVector2D(FMath::Cos(Gaze), FMath::Sin(Gaze));
			S.PlayerLook = S.Dist > .01 ? FMath::Clamp(FVector2D::DotProduct(Ahead, (-To) / S.Dist), 0., 1.) : 0.;
			S.PlayerLit = bPlain || bLeak ? 1. : .35;
			S.bCanSee = bPlain || bLeak;
			S.Night = Night;
			const FIntent I = bOwner && K == EKind::Tall ? FS47TallOne::Think(B, Mem, S, At, Player, Yaw, Use, Dt) : Think(B, K, Observed(Mem, K, S, At, Player, Yaw, Use), Use, Dt);
			Yaw = I.Heading;
			At += FVector2D(FMath::Cos(I.Heading), FMath::Sin(I.Heading)) * I.Pace * Profile(K).Pace * 2. * Dt;
			Rows.Add({ B.State, I.Heading, I.Pace, I.Low, I.Shown, I.bRun, At });
		}
		return Rows;
	}
	FString RiskAiFirstDiff(const TArray<FRiskAiRow>& A, const TArray<FRiskAiRow>& B)
	{
		for (int32 T = 0; T < A.Num() && T < B.Num(); ++T)
		{
			const FRiskAiRow& X = A[T]; const FRiskAiRow& Y = B[T];
			FString D;
			if (X.State != Y.State) D += FString::Printf(TEXT(" state %s/%s"), S47AlienAI::StateName(X.State), S47AlienAI::StateName(Y.State));
			if (X.Heading != Y.Heading) D += FString::Printf(TEXT(" FIntent::Heading %.2f/%.2f"), X.Heading, Y.Heading);
			if (X.Pace != Y.Pace || X.bRun != Y.bRun) D += FString::Printf(TEXT(" FIntent::Pace %.2f/%.2f"), X.Pace, Y.Pace);
			if (X.Low != Y.Low || X.Shown != Y.Shown) D += TEXT(" Low/Shown");
			if (X.At != Y.At) D += TEXT(" its place");
			if (!D.IsEmpty()) return FString::Printf(TEXT("frame %d (%.2f s):%s"), T, (T + 1) / 60., *D);
		}
		return FString();
	}

	// ---------------- a visit's chase in the field (FS47FieldChase), unseen and unheard throughout ----------------
	struct FRiskChase { TArray<double> Trace; bool bLive = false; };
	// bContract (ALIEN-AI-CONTRACT): the chase is given its clues (FS47FieldChase::Observe: nothing seen, nothing heard), not the feet.
	FRiskChase RiskChaseRun(int32 Who, const FVector& HiddenEnd, bool bContract = false)
	{
		FS47FieldChase C; C.Reset(Who, FVector(0, 0, 10));
		C.Spot(FVector(0, 0, 10), true);
		FVector Body = FVector::ZeroVector;
		FRiskChase Out;
		bool bSearched = false, bLost = false;
		for (int32 T = 0; T < 2400; ++T)
		{
			const FVector Feet = FMath::Lerp(FVector(0, 0, 10), HiddenEnd, FMath::Min(1., T / 400.));
			const FS47FieldChase::ECue Cue = bContract ? C.Step(RiskDt, FS47FieldChase::Observe(false, Feet, TOptional<FVector>(), FS47FieldChase::EBy::Sound), Body)
				: C.Step(RiskDt, false, TOptional<FVector>(), FS47FieldChase::EBy::Sound, Feet, Body);
			const FVector Goal = C.Goal();
			const double Speed = C.Speed(FVector::Dist(Body, Feet));
			FVector Step = Goal - Body; Step.Y = 0;
			if (Step.Size() > 1e-6) Body += Step.GetSafeNormal() * FMath::Min(Step.Size(), Speed * RiskDt);
			bSearched |= C.Phase() == FS47FieldChase::EPhase::Search; bLost |= C.Phase() == FS47FieldChase::EPhase::Lost;
			Out.Trace.Append({ double(int32(C.Phase())), double(int32(Cue)), Goal.X, Goal.Z, Speed, Body.X, Body.Z, C.SearchLeft() });
		}
		Out.bLive = bSearched && bLost;
		return Out;
	}
}

namespace
{
	// ---------------- ALIEN-OWNER-20261123: the Tall One's owner at a visit (FS47TallOne), its body still at the origin ----------------
	// What it decided each tick: its clip and act, its pace, its seat, its light (granted the moment it may: Rounds counts them), its reach.
	struct FRiskTallRow { ES47Clip Stand = ES47Clip::Num, Act = ES47Clip::Num; double Pace = 0; bool bSits = false, bLight = false, bTake = false; int32 Rounds = 0; };
	FString RiskTallFirstDiff(const TArray<FRiskTallRow>& A, const TArray<FRiskTallRow>& B)
	{
		if (A.Num() != B.Num()) return FString::Printf(TEXT("the runs are %d and %d ticks long"), A.Num(), B.Num());
		for (int32 Tick = 0; Tick < A.Num(); ++Tick)
		{
			const FRiskTallRow& X = A[Tick]; const FRiskTallRow& Y = B[Tick];
			FString D;
			if (X.Stand != Y.Stand || X.Act != Y.Act) D += FString::Printf(TEXT(" clip %d/%d act %d/%d"), int32(X.Stand), int32(Y.Stand), int32(X.Act), int32(Y.Act));
			if (X.Pace != Y.Pace) D += FString::Printf(TEXT(" pace %.2f/%.2f"), X.Pace, Y.Pace);
			if (X.bSits != Y.bSits) D += FString::Printf(TEXT(" seat %d/%d"), X.bSits ? 1 : 0, Y.bSits ? 1 : 0);
			if (X.bLight != Y.bLight || X.Rounds != Y.Rounds) D += FString::Printf(TEXT(" light %d/%d"), X.Rounds, Y.Rounds);
			if (X.bTake != Y.bTake) D += FString::Printf(TEXT(" reach %d/%d"), X.bTake ? 1 : 0, Y.bTake ? 1 : 0);
			if (!D.IsEmpty()) return FString::Printf(TEXT("tick %d (%.2f s):%s"), Tick, (Tick + 1) * RiskDt, *D);
		}
		return FString();
	}
	constexpr double RiskTallRise = 17; // a planned sitter's (SCEN-WATERTANK's RiseM)

	// A visit's Tall One for 30 s, sitting first; the scene grants its light and its reach whenever it may (the knowing alone decides).
	// The player stands still at Player, unseen and unheard, no lamp: given nothing (bTrue false: the contract) or the site's old read
	// of the true distance (bTrue: the control). bPlanned: a planned sitter (RiseM 17, its seat kept by the site's hold); else a visit's
	// own (its legs go after its first wait).
	struct FRiskTallRun { TArray<FRiskTallRow> Rows; bool bSatThrough = true, bRose = false, bRoseKnowing = false, bLit = false, bTook = false; };
	FRiskTallRun RiskTallRun(const FVector& Player, bool bTrue, bool bPlanned)
	{
		FS47TallOne Tall; Tall.BeginVisit(true);
		const FVector Body = FVector::ZeroVector;
		FRiskTallRun Out;
		int32 Rounds = 0;
		for (int32 Tick = 0; Tick < 600; ++Tick)
		{
			const double Clock = (Tick + 1) * RiskDt;
			const FS47TallOne::FKnow K = bTrue ? FS47TallOne::TrueReading(Player, Body) : FS47TallOne::Know(FS47Observed(), Body);
			double Legs = Clock < FS47TallOne::StandsSeconds ? 0. : .75;
			if (bPlanned && Tall.KeepsSeat(K, RiskTallRise)) Legs = 0;
			FS47TallOne::FBodyIn In; In.Clock = Clock; In.Pace = Legs; In.bPlannedSit = bPlanned; In.RiseM = RiskTallRise; In.ShhRoll = .1f;
			In.bFreezeClip = In.bShhClip = true; In.FreezeSeconds = 1.2; In.ShhSeconds = 2; // (no lamp on it here: never played)
			const FS47TallOne::FBodyDo Do = Tall.StepBody(RiskDt, K, In);
			FS47TallOne::FReachIn R; R.Clock = Clock; R.Rounds = Rounds; R.bMayLight = true;
			FRiskTallRow Row; Row.Stand = Do.Stand; Row.Act = Do.Act; Row.Pace = Do.Pace; Row.bSits = Do.bSits;
			Row.bLight = Tall.Lights(K, R); if (Row.bLight) ++Rounds;
			Row.Rounds = Rounds; Row.bTake = Tall.Takes(K, true);
			Out.Rows.Add(Row);
			Out.bSatThrough &= Do.bSits; Out.bRose |= Do.bRose; Out.bRoseKnowing |= Do.bRoseKnowing; Out.bLit |= Row.bLight; Out.bTook |= Row.bTake;
		}
		return Out;
	}

	// The site's old reads (FS47FarmSite with s47.alien.TallOwner 0), transcribed, against the owner fed the true reading: a walk in from
	// 40 m at 1.2 m/s to half a metre, the lamp on it while it is 8 to 20 m off, drawn throughout, the light and the reach granted.
	struct FRiskOldTall { bool bSits = true, bFreezeTried = false, bShhTried = false; double FreezeLeft = 0, ShhLeft = 0; };
	TArray<FRiskTallRow> RiskTallWalk(bool bOwner, bool bPlanned)
	{
		FS47TallOne Tall; Tall.BeginVisit(true);
		FRiskOldTall Old;
		const FVector Body = FVector::ZeroVector;
		const float Roll = .1f, OldShh = .4f;
		int32 Rounds = 0;
		TArray<FRiskTallRow> Rows;
		for (int32 Tick = 0; Tick < 800; ++Tick)
		{
			const double Clock = (Tick + 1) * RiskDt;
			const FVector Player(0, 0, FMath::Max(.5, 40. - 1.2 * Clock));
			const double Dist = FVector::Dist(Body, Player);
			const bool bLamp = Dist > 8 && Dist < 20;
			double Legs = Clock < 12 ? 0. : .75;
			FRiskTallRow Row;
			if (bOwner)
			{
				const FS47TallOne::FKnow K = FS47TallOne::TrueReading(Player, Body);
				if (bPlanned && Tall.KeepsSeat(K, RiskTallRise)) Legs = 0;
				FS47TallOne::FBodyIn In; In.Clock = Clock; In.Pace = Legs; In.bLampOnIt = bLamp; In.bDrawn = true; In.bFreezeClip = In.bShhClip = true;
				In.FreezeSeconds = 1.2; In.ShhSeconds = 2; In.bPlannedSit = bPlanned; In.RiseM = RiskTallRise; In.ShhRoll = Roll;
				const FS47TallOne::FBodyDo Do = Tall.StepBody(RiskDt, K, In);
				Row.Stand = Do.Stand; Row.Act = Do.Act; Row.Pace = Do.Pace; Row.bSits = Do.bSits;
				FS47TallOne::FReachIn R; R.Clock = Clock; R.Rounds = Rounds; R.bMayLight = true; R.bLampOn = bLamp;
				Row.bLight = Tall.Lights(K, R); Row.bTake = Tall.Takes(K, true);
			}
			else
			{
				// (StepVisit's hold, then StepBody's tall block, then the light and the reach, as they read before)
				if (bPlanned && Old.bSits && Dist > RiskTallRise) Legs = 0;
				const double Turn = FMath::Fmod(Clock, 34.);
				Row.Stand = Turn < 13 ? ES47Clip::Observe : Turn < 26 ? ES47Clip::LookAround : ES47Clip::Idle;
				Old.bSits = Old.bSits && Legs <= 0 && Dist >= (bPlanned ? RiskTallRise : 26.);
				if (Old.bSits) Row.Stand = ES47Clip::Sit;
				Old.FreezeLeft = FMath::Max(0., Old.FreezeLeft - RiskDt);
				if (!Old.bFreezeTried && !Old.bSits && Old.ShhLeft <= 0 && bLamp) { Old.bFreezeTried = true; Old.FreezeLeft = 1.2; }
				Old.ShhLeft = FMath::Max(0., Old.ShhLeft - RiskDt);
				if (!Old.bShhTried && Old.FreezeLeft <= 0 && bLamp && Dist < 12) { Old.bShhTried = true; if (Roll < OldShh) Old.ShhLeft = 2; }
				if (Old.ShhLeft > 0 || Old.FreezeLeft > 0) Legs = 0;
				Row.Act = Old.ShhLeft > 0 ? ES47Clip::Shh : Old.FreezeLeft > 0 ? ES47Clip::Freeze : ES47Clip::Num;
				Row.Pace = Legs; Row.bSits = Old.bSits;
				const bool bLampFirst = !Old.bFreezeTried && bLamp;
				Row.bLight = Clock >= 12 && Rounds < 2 && Old.FreezeLeft <= 0 && Dist < (Rounds == 0 ? (bLampFirst ? 14. : 26.) : 10.);
				Row.bTake = Dist < 1.5;
			}
			if (Row.bLight) ++Rounds;
			Row.Rounds = Rounds;
			Rows.Add(Row);
		}
		return Rows;
	}
}

bool S47AlienAIRisk::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool bGood, const FString& What)
	{ Lines.Add(FString::Printf(TEXT("%s alien-ai-risk: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
	const ERiskMode Modes[] = { ERiskMode::Curious, ERiskMode::Hunt };
	const int32 Seeds[] = { 47, 61, 7 };

	// ================= 1: a hidden player =================
	{
		// The small ones (FS47RoswellBrain). One hidden input at a time, against the same run with the player just behind the wall.
		struct FField { const TCHAR* Name; FRiskHide Hide; };
		TArray<FField> Fields;
		{ FRiskHide H; H.Feet = FVector(-14, 0, 11); Fields.Add({ TEXT("FInput::PlayerFeet"), H }); }
		{ FRiskHide H; H.Eye = FVector(-14, 1.1, 11); Fields.Add({ TEXT("FInput::PlayerEye"), H }); }
		{ FRiskHide H; H.Forward = FVector(0, 0, -1); Fields.Add({ TEXT("FInput::PlayerForward"), H }); }
		{ FRiskHide H; H.Quiet = 1; Fields.Add({ TEXT("FInput::PlayerQuiet"), H }); }
		{ FRiskHide H; H.bCanContact = false; Fields.Add({ TEXT("FInput::bCanContact"), H }); }
		{ FRiskHide H; H.Feet = FVector(-14, 0, 11); H.Eye = FVector(-14, 1.1, 11); H.Forward = FVector(0, 0, -1); H.Quiet = 1; Fields.Add({ TEXT("all of the hidden player at once"), H }); }
		bool bLive = true, bLeakTold = true;
		TArray<FString> Bad; Bad.SetNum(Fields.Num());
		for (const ERiskMode Mode : Modes) for (const int32 Seed : Seeds)
		{
			const FRiskWallRun Base = RiskWallRun(Mode, Seed, FRiskHide(), false);
			bLive &= Base.bKnew && Base.bBlind && Base.bHeardCan;
			for (int32 F = 0; F < Fields.Num(); ++F)
			{
				const FRiskWallRun Other = RiskWallRun(Mode, Seed, Fields[F].Hide, false);
				bLive &= Other.bKnew && Other.bBlind && Other.bHeardCan;
				const FString D = RiskFirstDiff(Base.Rows, Other.Rows);
				if (!D.IsEmpty() && Bad[F].IsEmpty()) Bad[F] = FString::Printf(TEXT("%s, seed %d, %s"), FRiskBrain::ModeName(Mode), Seed, *D);
			}
			// The control: the same two places with the wall of glass and a sound from where the player is.
			bLeakTold &= !RiskFirstDiff(RiskWallRun(Mode, Seed, FRiskHide(), true).Rows, RiskWallRun(Mode, Seed, Fields.Last().Hide, true).Rows).IsEmpty();
		}
		Check(bLive, TEXT("1 hidden player, small ones: the scene is live (seen for a second, then neither seen nor seeing behind the wall, the can heard) in every run"));
		for (int32 F = 0; F < Fields.Num(); ++F)
			Check(Bad[F].IsEmpty(), Bad[F].IsEmpty()
				? FString::Printf(TEXT("1 hidden player, small ones: %s changes no decision (curious and hunt, 3 seeds, 600 ticks each)"), Fields[F].Name)
				: FString::Printf(TEXT("1 hidden player, small ones: %s changes what it does, though it sees and hears the same: %s"), Fields[F].Name, *Bad[F]));
		Check(bLeakTold, TEXT("1 hidden player, small ones, control: with the wall of glass and a sound from the player's feet the runs part (the test sees a leak)"));
	}
	{
		// Pinned, kept on purpose: it knows when it is looked at, though it does not see the player (bPlayerSeesMe; «they run when they
		// are seen», S47Stare). In hiding, 28 m from a player it cannot see (its sight is 24 m), their look alone holds it or sends it on.
		FRiskMap Map;
		Map.Points = { { TEXT("cover-a"), FVector(-6, 0, -5), true, false, false }, { TEXT("cover-b"), FVector(7, 0, -4), true, false, false }, { TEXT("open-c"), FVector(0, 0, -9), false, false, false } };
		const FS47RoswellBrain::FWorld W = Map.World();
		FRiskBrain B; B.Start(ERiskMode::Curious, FVector::ZeroVector, 0, 28);
		FRiskIn Near; Near.PlayerFeet = FVector(0, 0, 5); Near.PlayerEye = FVector(0, 1.62, 5); Near.PlayerForward = FVector(0, 0, -1);
		for (int32 T = 0; T < 800 && B.State != ERiskState::Hide; ++T) B.Tick(RiskDt, Near, W);
		const bool bHid = B.State == ERiskState::Hide;
		FRiskIn Far; Far.PlayerFeet = B.Pos + FVector(0, 0, 28); Far.PlayerEye = Far.PlayerFeet + FVector(0, 1.62, 0);
		FRiskIn Looking = Far; Looking.PlayerForward = (B.Eye() - Far.PlayerEye).GetSafeNormal();
		FRiskIn Away = Far; Away.PlayerForward = -Looking.PlayerForward;
		FRiskBrain Watched = B, Alone = B;
		TArray<FRiskRow> RowsWatched, RowsAlone;
		bool bUnseen = true;
		for (int32 T = 0; T < 100; ++T)
		{
			Watched.Tick(RiskDt, Looking, W); Alone.Tick(RiskDt, Away, W);
			RowsWatched.Add(RiskRowOf(Watched)); RowsAlone.Add(RiskRowOf(Alone));
			bUnseen &= !Watched.bSeesPlayer && !Alone.bSeesPlayer;
		}
		const FString D = RiskFirstDiff(RowsWatched, RowsAlone);
		Check(bHid && bUnseen && !D.IsEmpty(), FString::Printf(TEXT("1 hidden player, small ones, kept on purpose: unseen 28 m off, the player's look alone (FInput::PlayerForward -> bPlayerSeesMe) decides hide or run: %s"),
			D.IsEmpty() ? (bHid ? TEXT("no difference (the rule is gone: decide that on purpose)") : TEXT("it never hid (scene broken)")) : *D));
	}
	{
		// The shared brain in Freeform (-S47AlienAI), through S47AlienAI::Observed as FS47DevWaves feeds it. Where the hidden player
		// is (FSense::Dist and Face), and where they look (FSense::PlayerLook), each on its own.
		using namespace S47AlienAI;
		const FVector2D WestAt(-6, 10), EastAt(15, -9);
		FString BadPlace, BadLook;
		bool bLeakTold = true;
		for (int32 Ki = 0; Ki < int32(EKind::Num); ++Ki) for (const int32 Night : { 3, 6 })
		{
			const EKind K = EKind(Ki);
			const FString Place = RiskAiFirstDiff(RiskAiRun(K, Night, WestAt, 1., EUse::Freeform, false), RiskAiRun(K, Night, EastAt, 1., EUse::Freeform, false));
			if (!Place.IsEmpty() && BadPlace.IsEmpty()) BadPlace = FString::Printf(TEXT("%s, night %d, %s"), KindName(K), Night, *Place);
			// (looking straight at where it stood at the start, and straight away from it)
			const double At = FMath::Atan2(-WestAt.Y, -WestAt.X);
			const FString Look = RiskAiFirstDiff(RiskAiRun(K, Night, WestAt, At, EUse::Freeform, false), RiskAiRun(K, Night, WestAt, At + UE_DOUBLE_PI, EUse::Freeform, false));
			if (!Look.IsEmpty() && BadLook.IsEmpty()) BadLook = FString::Printf(TEXT("%s, night %d, %s"), KindName(K), Night, *Look);
			bLeakTold &= !RiskAiFirstDiff(RiskAiRun(K, Night, WestAt, 1., EUse::Freeform, true), RiskAiRun(K, Night, EastAt, 1., EUse::Freeform, true)).IsEmpty();
		}
		Check(BadPlace.IsEmpty(), BadPlace.IsEmpty() ? FString(TEXT("1 hidden player, shared brain in Freeform: where the unseen player is (FSense::Dist, FSense::Face) changes nothing (6 kinds, nights 3 and 6)"))
			: FString::Printf(TEXT("1 hidden player, shared brain in Freeform: FSense::Dist/FSense::Face carry the unseen player's true place into what it does: %s"), *BadPlace));
		Check(BadLook.IsEmpty(), BadLook.IsEmpty() ? FString(TEXT("1 hidden player, shared brain in Freeform: where the unseen player looks (FSense::PlayerLook) changes nothing (6 kinds, nights 3 and 6)"))
			: FString::Printf(TEXT("1 hidden player, shared brain in Freeform: FSense::PlayerLook carries the unseen player's look into what it does: %s"), *BadLook));
		Check(bLeakTold, TEXT("1 hidden player, shared brain, control: able to see the player, the two places give two runs (the test sees a leak)"));
		// Kept on purpose: INVASION's figures came for the player and know where he is (S47AlienAI::Begin).
		FKnown Mem; FSense Real; Real.Dist = 31; Real.Face = .7; Real.PlayerLook = .4; Real.bCanSee = false;
		const FSense Got = Observed(Mem, EKind::Pale, Real, FVector2D(0, 0), FVector2D(20, 20), 0, EUse::Invasion);
		Check(Got.Dist == Real.Dist && Got.Face == Real.Face && Got.PlayerLook == Real.PlayerLook && !Got.bCanSee,
			TEXT("1 hidden player, shared brain, kept on purpose: in INVASION it is given the player's true place, seen or not (they came for him)"));
	}
	{
		// A visit's chase in the field: begun, then never seen or heard again; the player's feet go one way or the other.
		bool bSame = true, bLive = true;
		for (int32 Who = 0; Who < 3; ++Who)
		{
			const FRiskChase West = RiskChaseRun(Who, FVector(-25, 0, 14)), East = RiskChaseRun(Who, FVector(30, 0, -6));
			bSame &= West.Trace == East.Trace; bLive &= West.bLive && East.bLive;
		}
		Check(bSame && bLive, TEXT("1 hidden player, field chase: unseen and unheard, where the player's feet are changes nothing; it goes to the last place, searches and gives up (3 tempers, 120 s)"));
	}

	// ================= 2: two sounds at once =================
	{
		// A wall at x = 3. On its own side a can, weak (heard to 6 m), four metres off; behind the wall a crate, loud (to 16 m), eight
		// metres off: too far to come through the wall. The player is nowhere near, still.
		const FRiskSound Can{ FVector(-4, 0, 0), .6 }, Crate{ FVector(8, 0, 0), 1.6 };
		struct FHeard { bool bMemory = false; FVector Known = FVector::ZeroVector; bool bWent = false; double Nearer = 0; };
		// How: 0 through Offer (as the group does), 1 the old rule in the control (the loudest at its source, less the distance, first).
		const auto Run = [](ERiskMode Mode, bool bWall, TConstArrayView<FRiskSound> Sounds, double HearScale, int32 How, const FVector& Toward)
		{
			FRiskMap Map;
			if (bWall) Map.Walls.Add({ FVector2D(3, -40), FVector2D(3, 40), -1, false });
			const FS47RoswellBrain::FWorld W = Map.World();
			FRiskBrain B; B.Start(Mode, FVector::ZeroVector, 0, 47);
			if (Mode == ERiskMode::Hunt) { B.SearchFor = 12; B.SearchRadius = 3.5; }
			FHeard Out;
			const double Was = RiskFlat(B.Pos, Toward);
			double Least = Was;
			for (int32 T = 0; T < 120; ++T)
			{
				FRiskIn In; In.PlayerFeet = FVector(40, 0, 30); In.PlayerEye = In.PlayerFeet + FVector(0, 1.62, 0); In.HearScale = HearScale;
				if (T < 6)
				{
					if (How == 0) B.Offer(In, Sounds);
					else
					{
						double Best = 0;
						for (const FRiskSound& N : Sounds) { const double Margin = FMath::Clamp(N.Loudness, 0., 2.) * 10. - FVector::Dist(B.Eye(), N.At); if (!In.Noise || Margin > Best) { In.Noise = N; Best = Margin; } }
					}
				}
				B.Tick(RiskDt, In, W);
				if (T == 5) { Out.bMemory = B.bHasPlayerMemory; Out.Known = B.LastKnownPlayer; }
				Out.bWent |= B.TargetId == TEXT("heard-sound");
				Least = FMath::Min(Least, RiskFlat(B.Pos, Toward));
			}
			Out.Nearer = Was - Least;
			return Out;
		};
		const FRiskSound Both[] = { Crate, Can }, BothOther[] = { Can, Crate };
		const FHeard Curious = Run(ERiskMode::Curious, true, Both, 1., 0, Can.At), CuriousOther = Run(ERiskMode::Curious, true, BothOther, 1., 0, Can.At);
		const FHeard Hunt = Run(ERiskMode::Hunt, true, Both, 1., 0, Can.At);
		Check(Curious.bMemory && Curious.Known.Equals(Can.At) && Curious.bWent && Curious.Nearer > .5 && CuriousOther.bMemory && CuriousOther.Known.Equals(Can.At) && CuriousOther.bWent,
			FString::Printf(TEXT("2 two sounds: a weak can it can hear and a loud crate behind a wall: a curious one turns to the can and goes to look there (knows %d at %.1f %.1f, went %d, %.1f m nearer)"),
				Curious.bMemory ? 1 : 0, Curious.Known.X, Curious.Known.Z, Curious.bWent ? 1 : 0, Curious.Nearer));
		Check(Hunt.bMemory && Hunt.Known.Equals(Can.At) && Hunt.Nearer > .5,
			FString::Printf(TEXT("2 two sounds: the same two for a hunting one: it hunts where the can fell (knows %d at %.1f %.1f, %.1f m nearer)"), Hunt.bMemory ? 1 : 0, Hunt.Known.X, Hunt.Known.Z, Hunt.Nearer));
		const FHeard NoWall = Run(ERiskMode::Curious, false, Both, 1., 0, Crate.At);
		Check(NoWall.bMemory && NoWall.Known.Equals(Crate.At), TEXT("2 two sounds: with no wall between, the crate is the one heard best, and it goes by that (the wall is what decided)"));
		const FHeard Old = Run(ERiskMode::Curious, true, Both, 1., 1, Can.At);
		Check(!Old.bMemory && !Old.bWent, TEXT("2 two sounds, control: given only the loudest at its source (the old rule), it hears nothing at all (the test tells the rules apart)"));
		// Shielded differently by the wind: a thump just behind the wall (heard to 10 m, 3.8 m off: through the wall on a still night),
		// a tick on its own side (to 5 m, 1.5 m off). Still, the thump is heard best; in a wind that halves it all, only the tick.
		const FRiskSound Tick{ FVector(-1.5, 0, 0), .5 }, Thump{ FVector(3.8, 0, 0), 1. };
		const FRiskSound Pair[] = { Thump, Tick };
		const FHeard Still = Run(ERiskMode::Hunt, true, Pair, 1., 0, Thump.At), Windy = Run(ERiskMode::Hunt, true, Pair, .5, 0, Tick.At);
		Check(Still.bMemory && Still.Known.Equals(Thump.At) && Windy.bMemory && Windy.Known.Equals(Tick.At),
			FString::Printf(TEXT("2 two sounds: a thump through the wall and a tick beside it: still, it goes by the thump; in a strong wind, by the tick (still %d at %.1f, windy %d at %.1f)"),
				Still.bMemory ? 1 : 0, Still.Known.X, Windy.bMemory ? 1 : 0, Windy.Known.X));
		// As the group now reads the world's noises (S47Noise::Fresh): both posted, each brain's ears choose. The loudest alone
		// (S47Noise::Latest, as it was read) is the crate.
		{
			S47Noise::Clear();
			S47Noise::Make(Can.At, Can.Loudness, TEXT("a can (risk test)"));
			S47Noise::Make(Crate.At, Crate.Loudness, TEXT("a crate behind the wall (risk test)"));
			TArray<FRiskSound, TInlineAllocator<4>> Posted;
			for (const S47Noise::FNoise& N : S47Noise::Fresh(.35)) Posted.Add(FRiskSound{ N.At, N.Loudness, N.bOwn });
			const TOptional<S47Noise::FNoise> Loudest = S47Noise::Latest(.35);
			S47Noise::Clear();
			const FHeard World = Run(ERiskMode::Curious, true, Posted, 1., 0, Can.At);
			Check(Posted.Num() == 2 && Loudest && Loudest->At.Equals(Crate.At) && World.bMemory && World.Known.Equals(Can.At) && World.bWent,
				TEXT("2 two sounds: posted as world noises, both reach the ears (S47Noise::Fresh) and it goes to the can; the loudest alone would have been the crate"));
		}
		// What a sound is decides whether it is a lure, not where the player stands: the player's own walkie, heard through the wall
		// with the player (as the test has it) far from it, is where it takes the player to be, and nothing to go and look at.
		{
			const FRiskSound Walkie[] = { FRiskSound{ FVector(3.8, 1., 0), 1.2, true } };
			const FHeard Own = Run(ERiskMode::Curious, true, Walkie, 1., 0, Walkie[0].At);
			Check(Own.bMemory && Own.Known.Equals(Walkie[0].At) && !Own.bWent,
				TEXT("2 two sounds: the player's own sound (FNoise::bOwn) is where the player is taken to be and not a thing to go and look at, however far off the player is"));
		}
		// The feet are a sound of their own and are not lost under the crate: the player walking behind it, on its side of the wall.
		{
			FRiskMap Map; Map.Walls.Add({ FVector2D(3, -40), FVector2D(3, 40), -1, false });
			const FS47RoswellBrain::FWorld W = Map.World();
			FRiskBrain B; B.Start(ERiskMode::Curious, FVector::ZeroVector, 0, 47);
			FRiskIn In; In.PlayerFeet = FVector(-5, 0, -3); In.PlayerEye = In.PlayerFeet + FVector(0, 1.62, 0); In.PlayerForward = FVector(-1, 0, 0); In.PlayerSpeed = 1.3;
			const FRiskSound One[] = { Crate };
			B.Offer(In, One);
			B.Tick(RiskDt, In, W);
			Check(!B.bSeesPlayer && B.bHasPlayerMemory && B.LastKnownPlayer.Equals(In.PlayerFeet), TEXT("2 two sounds: footsteps behind its back are still heard while a crate falls behind the wall"));
		}
	}

	// The same two sounds for a visit's chase in the field (FS47FieldChase::Hears, as FS47FarmSite feeds it from S47Noise::Fresh).
	{
		const FVector Can(-4, 0, 0), Crate(8, 0, 0);
		FRiskMap Walled; Walled.Walls.Add({ FVector2D(3, -40), FVector2D(3, 40), -1, false });
		FRiskMap Bare;
		// The player far off and still: no feet, no lamp. How: 0 every fresh noise (as the site reads them), 1 the loudest alone (the old rule).
		const auto Listen = [&](const FRiskMap& Map, int32 How)
		{
			S47Noise::Clear();
			S47Noise::Make(Can, .6, TEXT("a can (risk test)"));
			S47Noise::Make(Crate, 1.6, TEXT("a crate behind the wall (risk test)"));
			FS47FieldChase::FSense S; S.BodyEye = FVector(0, 1., 0); S.PlayerFeet = FVector(-60, 0, 40); S.PlayerEye = S.PlayerFeet + FVector(0, 1.62, 0);
			if (How == 0) { for (const S47Noise::FNoise& N : S47Noise::Fresh(.4)) S.Noises.Add({ N.At, N.Loudness }); }
			else if (const TOptional<S47Noise::FNoise> N = S47Noise::Latest(.4)) S.Noises.Add({ N->At, N->Loudness });
			S47Noise::Clear();
			FS47FieldChase::EBy By = FS47FieldChase::EBy::Sight;
			return FS47FieldChase::Hears(0, S, [&Map](const FVector& A, const FVector& B) { return !Map.Blocked(A, B, true); }, By);
		};
		const TOptional<FVector> Got = Listen(Walled, 0), NoWall = Listen(Bare, 0), Old = Listen(Walled, 1);
		Check(Got && Got->Equals(Can), TEXT("2 two sounds, field chase: a weak can it can hear and a loud crate behind a wall: the visit's body hears the can and has that place"));
		Check(NoWall && NoWall->Equals(Crate), TEXT("2 two sounds, field chase: with no wall between, the crate is the one heard best (the wall is what decided)"));
		Check(!Old, TEXT("2 two sounds, field chase, control: given only the loudest at its source (the old rule), it hears nothing at all"));
		// And the chase goes by it: unaware, unseen, it hunts the place where the can fell.
		FS47FieldChase C; C.Reset(0, FVector(0, 0, 10));
		if (Got) C.Step(.1, false, Got, FS47FieldChase::EBy::Sound, FVector(-60, 0, 40), FVector::ZeroVector);
		Check(C.Phase() == FS47FieldChase::EPhase::Hunt && C.HasLast() && C.LastKnown().Equals(Can), TEXT("2 two sounds, field chase: unseen, the chase begins at where the can fell, not at the crate and not at the player"));
	}

	// ================= 3: two hidden routes =================
	{
		const int32 HuntSeeds[] = { 11, 47 };
		FString BadHunt, BadDeferred, BadFlee;
		bool bHuntLive = true, bFleeLive = true, bLeakTold = true;
		FString HuntNote, FleeNote;
		for (const bool bBack : { false, true })
		{
			for (const int32 Seed : HuntSeeds) for (const int32 Defer : { 1, 4 })
			{
				const FRiskRouteRun West = RiskHuntRun(bBack, Seed, -1., Defer, false), East = RiskHuntRun(bBack, Seed, 1., Defer, false);
				const FString D = RiskFirstDiff(West.Rows, East.Rows);
				FString& Bad = Defer > 1 ? BadDeferred : BadHunt;
				if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("%s, seed %d, %s"), bBack ? TEXT("back") : TEXT("there"), Seed, *D);
				// Live: never perceiving the player once the door shut; round by the second doorway to the last place; a ring; given up.
				const bool bLive = West.bBlind && East.bBlind && West.bBegan && West.Nearest < .3 && West.Crossings >= 1 && FMath::Abs(West.CrossX - 2.) < .7 && West.GaveUps >= 1;
				bHuntLive &= bLive;
				if (!bLive && HuntNote.IsEmpty()) HuntNote = FString::Printf(TEXT(" (%s, seed %d, every %d: blind %d/%d, nearest %.2f m, crossed %d at x %.2f, gave up %d)"),
					bBack ? TEXT("back") : TEXT("there"), Seed, Defer, West.bBlind ? 1 : 0, East.bBlind ? 1 : 0, West.Nearest, West.Crossings, West.CrossX, West.GaveUps);
			}
			for (const int32 Seed : { 28, 47 })
			{
				const FRiskRouteRun West = RiskFleeRun(bBack, Seed, -1., false), East = RiskFleeRun(bBack, Seed, 1., false);
				const FString D = RiskFirstDiff(West.Rows, East.Rows);
				if (!D.IsEmpty() && BadFlee.IsEmpty()) BadFlee = FString::Printf(TEXT("%s, seed %d, %s"), bBack ? TEXT("back") : TEXT("there"), Seed, *D);
				const bool bLive = West.bBlind && East.bBlind && West.bBegan && West.Crossings >= 1 && FMath::Abs(West.CrossX - 2.) < .7 && West.bHidAcross;
				bFleeLive &= bLive;
				if (!bLive && FleeNote.IsEmpty()) FleeNote = FString::Printf(TEXT(" (%s, seed %d: blind %d/%d, bolted %d, crossed %d at x %.2f, hid across %d)"),
					bBack ? TEXT("back") : TEXT("there"), Seed, West.bBlind ? 1 : 0, East.bBlind ? 1 : 0, West.bBegan ? 1 : 0, West.Crossings, West.CrossX, West.bHidAcross ? 1 : 0);
			}
			bLeakTold &= !RiskFirstDiff(RiskHuntRun(bBack, 11, -1., 1, true).Rows, RiskHuntRun(bBack, 11, 1., 1, true).Rows).IsEmpty();
			bLeakTold &= !RiskFirstDiff(RiskFleeRun(bBack, 28, -1., true).Rows, RiskFleeRun(bBack, 28, 1., true).Rows).IsEmpty();
		}
		Check(bHuntLive, FString::Printf(TEXT("3 two hidden routes, hunt: the scene is live both ways: the main door shut, it goes round by the second doorway to where it last saw the player, rings the place and gives up, never perceiving them%s"), *HuntNote));
		Check(BadHunt.IsEmpty(), BadHunt.IsEmpty() ? FString(TEXT("3 two hidden routes, hunt: west or east, the hidden player's way changes nothing (there and back, 2 seeds, 60 s)"))
			: FString::Printf(TEXT("3 two hidden routes, hunt: what it does depends on the way the hidden player took: %s"), *BadHunt));
		Check(BadDeferred.IsEmpty(), BadDeferred.IsEmpty() ? FString(TEXT("3 two hidden routes, hunt: the same with the route search granted only every fourth tick: put off is not shut, and still nothing changes"))
			: FString::Printf(TEXT("3 two hidden routes, hunt, route search every fourth tick: what it does depends on the way the hidden player took: %s"), *BadDeferred));
		Check(bFleeLive, FString::Printf(TEXT("3 two hidden routes, flight: the scene is live both ways: come close to, it bolts round by the second doorway to cover in the other room (the main door shut), never perceiving the player again%s"), *FleeNote));
		Check(BadFlee.IsEmpty(), BadFlee.IsEmpty() ? FString(TEXT("3 two hidden routes, flight: behind the west wall or the east, where the hidden player went changes nothing (there and back, 2 seeds, 60 s)"))
			: FString::Printf(TEXT("3 two hidden routes, flight: where it runs depends on where the hidden player went: %s"), *BadFlee));
		Check(bLeakTold, TEXT("3 two hidden routes, control: with the walls of glass and a sound from the player's feet, west and east give two runs (the test sees a leak)"));
	}

	// ================= ALIEN-AI-CONTRACT-20261122: the same three, through the observation contract (S47Observe.h) =================
	// The brain decides on clues only (seen, heard, held, told: a place, an age, a source). Each test holds that the senses give the same
	// clues whatever is hidden, that the clues alone (FS47RoswellBrain::Decide, no FInput) give the same decisions, and a control that
	// the comparison sees a difference when there is one.
	{
		// C1: a hidden player. The wall run of test 1, the player behind the wall here or fourteen metres off, looking and keeping low.
		FRiskHide Far; Far.Feet = FVector(-14, 0, 11); Far.Eye = FVector(-14, 1.1, 11); Far.Forward = FVector(0, 0, -1); Far.Quiet = 1; Far.bCanContact = false;
		bool bSameKnew = true, bReplay = true, bReplayOther = true, bLeakParts = true, bLive = true;
		FString Note;
		for (const ERiskMode Mode : Modes) for (const int32 Seed : Seeds)
		{
			const FRiskWallRun Base = RiskWallRun(Mode, Seed, FRiskHide(), false), Hidden = RiskWallRun(Mode, Seed, Far, false);
			bLive &= Base.bKnew && Base.bHeardCan && Base.Knew.Obs.Num() == Base.Rows.Num();
			// the rules (FInput::bCanContact) are what the owner allows, not what it knows: compare the clues; the rule is replayed as given
			FRiskKnew HiddenClues = Hidden.Knew;
			for (int32 T = 0; T < HiddenClues.Rules.Num() && T < Base.Knew.Rules.Num(); ++T) HiddenClues.Rules[T].bCanContact = Base.Knew.Rules[T].bCanContact;
			bSameKnew &= RiskSameKnew(Base.Knew, HiddenClues);
			const FRiskWallRun Again = RiskWallRun(Mode, Seed, FRiskHide(), false, &Base.Knew);
			const FString D = RiskFirstDiff(Base.Rows, Again.Rows);
			bReplay &= D.IsEmpty();
			if (!D.IsEmpty() && Note.IsEmpty()) Note = FString::Printf(TEXT(" (%s, seed %d, replayed: %s)"), FRiskBrain::ModeName(Mode), Seed, *D);
			// the hidden run's decisions are what its clues give, whatever its true inputs were
			bReplayOther &= RiskFirstDiff(Hidden.Rows, RiskWallRun(Mode, Seed, FRiskHide(), false, &Hidden.Knew).Rows).IsEmpty();
			bLeakParts &= !RiskSameKnew(RiskWallRun(Mode, Seed, FRiskHide(), true).Knew, RiskWallRun(Mode, Seed, Far, true).Knew);
		}
		Check(bLive && bSameKnew, TEXT("C1 hidden player, contract: wherever the unseen, silent player stands and looks, the senses give the same clues (seen, heard, held, told, the look), curious and hunt, 3 seeds"));
		Check(bReplay && bReplayOther, FString::Printf(TEXT("C1 hidden player, contract: given those clues alone (FS47RoswellBrain::Decide, no FInput), the same seed does the same, tick for tick, 600 ticks%s"), *Note));
		Check(bLeakParts, TEXT("C1 hidden player, contract, control: through glass, with a sound at the player's feet, the clues part (the comparison sees a leak)"));
	}
	{
		// C1, leaving: never seen, its time up, it goes; the player hidden behind the west wall or the east.
		bool bSame = true, bOldParts = true, bLive = true;
		for (const int32 Seed : { 47, 61, 7 })
		{
			const FRiskLeaveRun West = RiskLeaveRun(Seed, -1., false, true), East = RiskLeaveRun(Seed, 1., false, true);
			bLive &= West.bBlind && East.bBlind && West.bLeft && West.Went > 1.5;
			bSame &= RiskFirstDiff(West.Rows, East.Rows).IsEmpty();
			bOldParts &= !RiskFirstDiff(RiskLeaveRun(Seed, -1., false, false).Rows, RiskLeaveRun(Seed, 1., false, false).Rows).IsEmpty();
		}
		Check(bLive && bSame, TEXT("C1 hidden player, contract, leaving: never seen, its time up, it goes the same way wherever the player hides (FS47RoswellBrain::Leave from what it faced), 3 seeds"));
		Check(bOldParts, TEXT("C1 hidden player, leaving, control: the old read (Leave from the true feet, s47.alien.Contract 0) goes away from the hidden player: west and east part"));
	}
	{
		// C1, the field chase: unseen and unheard, the chase on its clues (no feet handed in) does what the old read did, and the same both ways.
		bool bSame = true, bAsBefore = true;
		for (int32 Who = 0; Who < 3; ++Who)
		{
			const FRiskChase West = RiskChaseRun(Who, FVector(-25, 0, 14), true), East = RiskChaseRun(Who, FVector(30, 0, -6), true);
			bSame &= West.Trace == East.Trace && West.bLive;
			bAsBefore &= West.Trace == RiskChaseRun(Who, FVector(-25, 0, 14), false).Trace;
		}
		// and a sighting is the one place the feet are read: handed nonsense feet unseen, it goes on as it went
		FS47FieldChase C; C.Reset(1, FVector(0, 0, 10)); C.Spot(FVector(0, 0, 10), true);
		const FVector Nowhere(NAN, NAN, NAN);
		for (int32 T = 0; T < 40; ++T) C.Step(RiskDt, FS47FieldChase::Observe(false, Nowhere, TOptional<FVector>(), FS47FieldChase::EBy::Sound), FVector::ZeroVector);
		const FVector G = C.Goal();
		Check(bSame && bAsBefore && FMath::IsFinite(G.X) && FMath::IsFinite(G.Z) && C.LastKnown().Equals(FVector(0, 0, 10)),
			TEXT("C1 hidden player, contract, field chase: on its clues (FS47FieldChase::Step on FS47Observed) it never needs the player's feet: the same west or east, the same as the old read, 3 tempers"));
	}
	{
		// C1, INVASION, the named exception: Observed in INVASION is S47AlienAI::InvasionTrueReading of the owner's reading, and in Freeform
		// a player it does not perceive is not where the reading says.
		using namespace S47AlienAI;
		FKnown Mem; FSense Real; Real.Dist = 31; Real.Face = .7; Real.PlayerLook = .4; Real.bCanSee = false;
		const FSense Named = InvasionTrueReading(Real), Got = Observed(Mem, EKind::Tall, Real, FVector2D(0, 0), FVector2D(20, 20), 0, EUse::Invasion);
		FKnown Mem2; const FSense Free = Observed(Mem2, EKind::Tall, Real, FVector2D(0, 0), FVector2D(20, 20), 0, EUse::Freeform);
		Check(Got.Dist == Named.Dist && Got.Face == Named.Face && Got.PlayerLook == Named.PlayerLook && Named.Dist == Real.Dist && Free.Dist != Real.Dist && Free.PlayerLook == 0,
			TEXT("C1 hidden player, contract: INVASION is the named exception (S47AlienAI::InvasionTrueReading gives the true reading); unperceived in Freeform, it has neither the place nor the look"));
	}
	{
		// C2: two sounds at once, shielded differently. A wall at x = 3; a loud crate behind it (heard to 16 m, 8 m off: too far to come
		// through), a weak can in the open (to 6 m, 4 m off) and a louder tin in the open (to 10 m, 5 m off). The player nowhere near, still.
		const FRiskSound Crate{ FVector(8, 0, 0), 1.6 }, Can{ FVector(-4, 0, 0), .6 }, Tin{ FVector(0, 0, -5), 1. };
		const auto Hear = [](TConstArrayView<FRiskSound> Sounds, bool bWall, FRiskBrain* Into)
		{
			FRiskMap Map;
			if (bWall) Map.Walls.Add({ FVector2D(3, -40), FVector2D(3, 40), -1, false });
			const FS47RoswellBrain::FWorld W = Map.World();
			FRiskBrain B; B.Start(ERiskMode::Curious, FVector::ZeroVector, 0, 47);
			FRiskIn In; In.PlayerFeet = FVector(40, 0, 30); In.PlayerEye = In.PlayerFeet + FVector(0, 1.62, 0);
			B.Offer(In, Sounds);
			const FS47Observed O = B.Sense(In, W);
			if (Into)
			{
				*Into = B;
				const FS47RoswellBrain::FRules Rules = FS47RoswellBrain::RulesOf(In);
				for (int32 T = 0; T < 120; ++T) Into->Decide(RiskDt, T < 6 ? O : FS47Observed(), Rules, W);
			}
			return O;
		};
		const FRiskSound Three[] = { Crate, Can, Tin }, ThreeOther[] = { Tin, Crate, Can }, Two[] = { Crate, Can };
		FRiskBrain Went;
		const FS47Observed All = Hear(Three, true, &Went), AllOther = Hear(ThreeOther, true, nullptr), NoTin = Hear(Two, true, nullptr), Bare = Hear(Three, false, nullptr);
		const bool bTin = All.Heard && All.Heard->At.Equals(Tin.At) && All.Heard->From == ES47From::Thing && All.Heard->Lure() && All.Heard->Age == 0 && All.Heard->Knew() == ES47Knew::Heard && !All.Seen;
		Check(bTin && S47Observe::Same(All, AllOther) && NoTin.Heard && NoTin.Heard->At.Equals(Can.At) && Bare.Heard && Bare.Heard->At.Equals(Crate.At),
			TEXT("C2 two sounds, contract: a loud crate behind the wall, a weak can and a louder tin in the open: the clue is the tin (heard, a thing, now), whatever the order; the can with no tin; with no wall, the crate"));
		Check(Went.bHasPlayerMemory && Went.LastKnownPlayer.Equals(Tin.At) && Went.KnownBy == ES47From::Thing && FVector::Dist(Went.Pos, Tin.At) < FVector::Dist(FVector::ZeroVector, Tin.At) - .5,
			TEXT("C2 two sounds, contract: on that clue alone (Decide) a curious one takes the tin for where to look and goes there"));
		// The field chase's ears, the same three: Hears gives the tin, Observe makes it a sound heard (not a sighting), the chase hunts it.
		FRiskMap Walled; Walled.Walls.Add({ FVector2D(3, -40), FVector2D(3, 40), -1, false });
		FS47FieldChase::FSense S; S.BodyEye = FVector(0, 1., 0); S.PlayerFeet = FVector(-60, 0, 40); S.PlayerEye = S.PlayerFeet + FVector(0, 1.62, 0);
		for (const FRiskSound& N : Three) S.Noises.Add({ N.At, N.Loudness });
		FS47FieldChase::EBy By = FS47FieldChase::EBy::Sight;
		const TOptional<FVector> Got = FS47FieldChase::Hears(0, S, [&Walled](const FVector& A, const FVector& B) { return !Walled.Blocked(A, B, true); }, By);
		const FS47Observed O = FS47FieldChase::Observe(false, S.PlayerFeet, Got, By);
		FS47FieldChase C; C.Reset(0, FVector(0, 0, 10));
		C.Step(.1, O, FVector::ZeroVector);
		Check(Got && Got->Equals(Tin.At) && O.Heard && O.Heard->From == ES47From::Sound && !O.Seen && C.Phase() == FS47FieldChase::EPhase::Hunt && C.LastKnown().Equals(Tin.At),
			TEXT("C2 two sounds, contract, field chase: its ears take the tin, the clue is a sound heard there (no sighting, no feet), and the chase hunts the tin"));
	}
	{
		// C3: two hidden routes with the same clues. The hunt of test 3, west or east: the clues are the same, and the clues alone do it.
		bool bSameKnew = true, bReplay = true, bLeakParts = true;
		for (const bool bBack : { false, true }) for (const int32 Seed : { 11, 47 }) for (const int32 Defer : { 1, 4 })
		{
			const FRiskRouteRun West = RiskHuntRun(bBack, Seed, -1., Defer, false), East = RiskHuntRun(bBack, Seed, 1., Defer, false);
			bSameKnew &= RiskSameKnew(West.Knew, East.Knew);
			bReplay &= RiskFirstDiff(East.Rows, RiskHuntRun(bBack, Seed, -1., Defer, false, &West.Knew).Rows).IsEmpty();
			if (Defer == 1 && Seed == 11) bLeakParts &= !RiskSameKnew(RiskHuntRun(bBack, Seed, -1., 1, true).Knew, RiskHuntRun(bBack, Seed, 1., 1, true).Knew);
		}
		Check(bSameKnew && bReplay, TEXT("C3 two hidden routes, contract, hunt: west or east the clues are the same, and the west run's clues alone (Decide) give the east run's every decision (there and back, 2 seeds, the route search put off or not)"));
		Check(bLeakParts, TEXT("C3 two hidden routes, contract, control: through glass with a sound at the player's feet, the two routes' clues part"));
		// Leaving after a sighting: seen in front, then gone behind the west wall or the east. It leaves away from where it saw them, the
		// same way both times; the old read (the true feet) sends it away from the hidden player instead, a different way each time.
		bool bSame = true, bAway = true, bOldParts = true, bLive = true;
		FString Note;
		for (const int32 Seed : { 47, 61, 7 })
		{
			const FRiskLeaveRun West = RiskLeaveRun(Seed, -1., true, true), East = RiskLeaveRun(Seed, 1., true, true);
			bLive &= West.bBlind && East.bBlind && West.bKnewSeen && West.bLeft && West.Went > 1.5;
			const FString D = RiskFirstDiff(West.Rows, East.Rows);
			bSame &= D.IsEmpty();
			if (!D.IsEmpty() && Note.IsEmpty()) Note = FString::Printf(TEXT(" (seed %d: %s)"), Seed, *D);
			bAway &= West.FromSeenEnd > West.FromSeenAt + 1.;
			bOldParts &= !RiskFirstDiff(RiskLeaveRun(Seed, -1., true, false).Rows, RiskLeaveRun(Seed, 1., true, false).Rows).IsEmpty();
		}
		Check(bLive && bSame && bAway, FString::Printf(TEXT("C3 two hidden routes, contract, leaving: seen, then hidden west or east, it leaves the same way both times, away from where it saw the player, 3 seeds%s"), *Note));
		Check(bOldParts, TEXT("C3 two hidden routes, leaving, control: the old read (Leave from the true feet) prefers the way away from where the player truly hid: west and east part"));
	}
	{
		// Told: a rumour with a place, an age and a source (no owner tells one yet; the channel is ready). A hunting one that sees and hears
		// nothing takes it, as old as it was told; one that saw the player more lately keeps what it saw.
		FRiskMap Open; const FS47RoswellBrain::FWorld W = Open.World();
		FRiskBrain B; B.Start(ERiskMode::Hunt, FVector::ZeroVector, 0, 5);
		FRiskIn In; In.PlayerFeet = FVector(40, 0, -30); In.PlayerEye = In.PlayerFeet + FVector(0, 1.62, 0);
		In.Told = S47Observe::Clue(ES47From::Radio, FVector(6, 0, 8), 2.);
		B.Tick(RiskDt, In, W);
		const bool bTook = B.bHasPlayerMemory && B.LastKnownPlayer.Equals(FVector(6, 0, 8)) && B.KnownBy == ES47From::Radio && FMath::Abs(B.MemoryAge - 2.) < 1e-9 && !B.bSeesPlayer;
		for (int32 T = 0; T < 100; ++T) B.Tick(RiskDt, In, W);
		const bool bWent = RiskFlat(B.Pos, FVector(6, 0, 8)) < 10. - 1.;
		FRiskBrain Saw; Saw.Start(ERiskMode::Hunt, FVector::ZeroVector, 0, 6);
		FRiskIn See; See.PlayerFeet = FVector(0, 0, 5); See.PlayerEye = See.PlayerFeet + FVector(0, 1.62, 0);
		for (int32 T = 0; T < 4; ++T) Saw.Tick(RiskDt, See, W);
		FRiskIn Gone = In; Gone.Told = S47Observe::Clue(ES47From::Scanner, FVector(-6, 0, 8), 5.);
		for (int32 T = 0; T < 4; ++T) Saw.Tick(RiskDt, Gone, W);
		Check(bTook && bWent && Saw.LastKnownPlayer.Equals(FVector(0, 0, 5)) && Saw.KnownBy == ES47From::Sight && S47Observe::KnewOf(ES47From::Radio) == ES47Knew::Told,
			TEXT("C told: a radio rumour two seconds old is where a hunting one that perceives nothing takes the player to be, as old as told, and it goes there; an older scanner rumour does not overwrite a fresher sighting"));
	}
	{
		// One decision owner per figure: each figure listed once, one owner each; INVASION and the stillness rule's break (A17, Tom 22
		// November) the named exceptions, and no other (INVASION in two rows since ALIEN-OWNER-20261123: the Tall One's, through its owner,
		// and the other kinds'); the rest listed.
		const TConstArrayView<S47Observe::FOwner> Rows = S47Observe::Owners();
		bool bOnce = true, bOwned = true, bNamedInvasion = false, bNamedStill = false, bNamedOther = false;
		int32 Named = 0, Behind = 0, Old = 0, FieldNamed = 0, Field = 0;
		FString OldList;
		for (int32 I = 0; I < Rows.Num(); ++I)
		{
			for (int32 J = I + 1; J < Rows.Num(); ++J) bOnce &= FCString::Strcmp(Rows[I].Figure, Rows[J].Figure) != 0;
			bOwned &= Rows[I].Owner && *Rows[I].Owner && Rows[I].Note && *Rows[I].Note;
			// The site visit's figures (the low one the field chase's, the Tall One its owner's) sit behind the contract with the site
			// visit's own true-place reads round them: those are named in the row, each as old, lenient or visual only (none of them takes).
			if (FCString::Strfind(Rows[I].Figure, TEXT("site or field visit")) != nullptr)
			{
				++Field;
				FieldNamed += Rows[I].Note && FCString::Strfind(Rows[I].Note, TEXT("Old, lenient or visual only")) != nullptr ? 1 : 0;
			}
			switch (Rows[I].Path)
			{
			case S47Observe::EPath::Named:
			{
				++Named;
				const bool bInv = FCString::Strfind(Rows[I].Figure, TEXT("INVASION")) != nullptr;
				const bool bStill = FCString::Strfind(Rows[I].Owner, TEXT("FS47RuleBreak")) != nullptr && FCString::Strfind(Rows[I].Note, TEXT("A17")) != nullptr;
				bNamedInvasion |= bInv; bNamedStill |= bStill; bNamedOther |= !bInv && !bStill;
				break;
			}
			case S47Observe::EPath::Contract: ++Behind; break;
			default: ++Old; OldList += (OldList.IsEmpty() ? TEXT("") : TEXT("; ")) + FString(Rows[I].Figure); break;
			}
		}
		Check(bOnce && bOwned && Named == 3 && bNamedInvasion && bNamedStill && !bNamedOther && Behind >= 5 && Field == 2 && FieldNamed == Field,
			FString::Printf(TEXT("C owners: one decision owner per row (%d rows, each once): %d behind the contract, INVASION (its two rows) and the stillness rule's break (A17) the two named exceptions, %d on the old path: %s; the site visit's %d figures name the visit's reads round them as old, lenient or visual only (%d)"), Rows.Num(), Behind, Old, *OldList, Field, FieldNamed));
	}

	// ================= ALIEN-OWNER-20261123: one decision owner per figure, the Tall One first (FS47TallOne) =================
	{
		// O1 a hidden player at a visit: unseen, unheard, no lamp, standing 40, 14, 5 or 1 m off. On its clues alone (nothing) the owner does
		// the same, tick for tick, wherever they stand, granted its light and its reach: a planned sitter stays down (no light, no reach), a
		// visit's own gets up when its wait is over, not because of the player. The control, the site's old read of the true distance,
		// parts: it rises for the near one, lights, and takes the one within reach.
		const FVector Places[] = { FVector(0, 0, 40), FVector(0, 0, 14), FVector(-5, 0, 0), FVector(1, 0, 0) };
		FString Bad;
		bool bPlannedStill = true, bOwnRose = true, bNothing = true;
		for (const bool bPlanned : { true, false })
		{
			const FRiskTallRun Base = RiskTallRun(Places[0], false, bPlanned);
			bNothing &= !Base.bLit && !Base.bTook;
			if (bPlanned) bPlannedStill &= Base.bSatThrough && !Base.bRose;
			else bOwnRose &= Base.bRose && !Base.bRoseKnowing;
			for (int32 P = 1; P < UE_ARRAY_COUNT(Places); ++P)
			{
				const FString D = RiskTallFirstDiff(Base.Rows, RiskTallRun(Places[P], false, bPlanned).Rows);
				if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("%s, %.0f m: %s"), bPlanned ? TEXT("planned") : TEXT("its own"), Places[P].Size(), *D);
			}
		}
		Check(Bad.IsEmpty() && bPlannedStill && bOwnRose && bNothing, Bad.IsEmpty()
			? FString::Printf(TEXT("O1 hidden player, the Tall One's owner at a visit: unseen, unheard, no lamp, 1 to 40 m off, it does the same tick for tick on its clues alone (a planned sitter stays down %d, a visit's own gets up when its wait is over %d; no light, no reach though granted %d)"), bPlannedStill ? 1 : 0, bOwnRose ? 1 : 0, bNothing ? 1 : 0)
			: FString::Printf(TEXT("O1 hidden player, the Tall One's owner at a visit: where the unseen player stands changes what it does: %s"), *Bad));
		const FRiskTallRun Far = RiskTallRun(Places[0], true, true), Near = RiskTallRun(Places[1], true, true), Reach = RiskTallRun(Places[3], true, true);
		Check(!RiskTallFirstDiff(Far.Rows, Near.Rows).IsEmpty() && Far.bSatThrough && Near.bRoseKnowing && Near.bLit && !Near.bTook && Reach.bTook,
			TEXT("O1 hidden player, the Tall One's owner, control: on the site's old read of the true distance the runs part (the sitter rises for the player 14 m off and lights; the one within reach is taken)"));
	}
	{
		// O2 what it perceives decides. A planned sitter (RiseM 17): seen 15 m off it gets up, knowing; seen 22 m off it stays down. A visit's
		// own sitter that hears a step 10 m off gets up, knowing, but a sound gives it no place to light or reach by (heard 1 m off: no reach).
		const FVector Body = FVector::ZeroVector;
		const auto Seen = [](const FVector& At) { FS47Observed O; O.Seen = S47Observe::Clue(ES47From::Sight, At); return O; };
		const auto SitStep = [&Body](FS47TallOne& T, const FS47Observed& O, bool bPlanned, double Clock)
		{
			const FS47TallOne::FKnow K = FS47TallOne::Know(O, Body);
			FS47TallOne::FBodyIn In; In.Clock = Clock; In.bPlannedSit = bPlanned; In.RiseM = RiskTallRise;
			In.Pace = bPlanned && T.KeepsSeat(K, RiskTallRise) ? 0. : Clock < FS47TallOne::StandsSeconds ? 0. : .75;
			return T.StepBody(RiskDt, K, In);
		};
		FS47TallOne A; A.BeginVisit(true);
		const FS47TallOne::FBodyDo Up = SitStep(A, Seen(FVector(0, 0, 15)), true, RiskDt);
		FS47TallOne B; B.BeginVisit(true);
		bool bStays = true;
		for (int32 Tick = 0; Tick < 600; ++Tick) bStays &= SitStep(B, Seen(FVector(0, 0, 22)), true, (Tick + 1) * RiskDt).bSits;
		FS47Observed Step; Step.Heard = S47Observe::Clue(ES47From::Sound, FVector(0, 0, 10));
		FS47TallOne C; C.BeginVisit(true);
		const FS47TallOne::FBodyDo Stirred = SitStep(C, Step, false, RiskDt);
		const FS47TallOne::FKnow HeardK = FS47TallOne::Know(Step, Body);
		FS47TallOne::FReachIn Granted; Granted.Clock = 20; Granted.bMayLight = true;
		FS47Observed Close; Close.Heard = S47Observe::Clue(ES47From::Sound, FVector(1, 0, 0));
		Check(Up.bRose && Up.bRoseKnowing && !Up.bSits && bStays && Stirred.bRose && Stirred.bRoseKnowing && !HeardK.bHas && HeardK.Stir < 10.01
			&& !C.Lights(HeardK, Granted) && !C.Takes(FS47TallOne::Know(Close, Body), true),
			TEXT("O2 the Tall One's owner: seen 15 m off a planned sitter gets up knowing, seen 22 m off it stays down 30 s; a step heard 10 m off gets a visit's own sitter up, but a sound is no place to light or take by"));
		// The lamp held on it, 10 m off, drawn (not sitting): first it stops dead (its freeze, 1.2 s), then once the finger (2 s), still both
		// times, then it goes on; not drawn, the lamp alone does neither. Its light by the sighting: 20 m off it lights (its first, the
		// lamp off); with the lamp on and no freeze yet it waits to 14 m (so it freezes before the light comes); the second only within 10 m.
		// Its reach by the sighting, 1 m off, only when the scene lets it.
		FS47Observed Lamp; Lamp.Held = S47Observe::Clue(ES47From::Lamp, FVector(0, 0, 10)); Lamp.bLampOnMe = true;
		const FS47TallOne::FKnow LampK = FS47TallOne::Know(Lamp, Body);
		const auto LampRun = [&LampK](bool bDrawn, int32& FrozeAt, int32& ShhAt, bool& bStill, bool& bWalksAfter)
		{
			FS47TallOne T; T.BeginVisit(false);
			FrozeAt = ShhAt = -1; bStill = true; bWalksAfter = false;
			for (int32 Tick = 0; Tick < 120; ++Tick)
			{
				FS47TallOne::FBodyIn In; In.Clock = 20 + Tick * RiskDt; In.Pace = .75; In.bLampOnIt = true; In.bDrawn = bDrawn;
				In.bFreezeClip = In.bShhClip = true; In.FreezeSeconds = 1.2; In.ShhSeconds = 2; In.ShhRoll = .1f;
				const FS47TallOne::FBodyDo Do = T.StepBody(RiskDt, LampK, In);
				if (Do.bFroze && FrozeAt < 0) FrozeAt = Tick;
				if (Do.bShh && ShhAt < 0) ShhAt = Tick;
				if (Do.Act != ES47Clip::Num) bStill &= Do.Pace == 0;
				if (Tick == 119) bWalksAfter = Do.Act == ES47Clip::Num && Do.Pace == .75;
			}
		};
		int32 FrozeAt = -1, ShhAt = -1, NoFroze = -1, NoShh = -1;
		bool bStill = false, bWalks = false, bNoStill = false, bNoWalks = false;
		LampRun(true, FrozeAt, ShhAt, bStill, bWalks);
		LampRun(false, NoFroze, NoShh, bNoStill, bNoWalks);
		FS47TallOne L; L.BeginVisit(false);
		FS47TallOne::FReachIn First; First.Clock = 13; First.bMayLight = true;
		FS47TallOne::FReachIn LampOn = First; LampOn.bLampOn = true;
		FS47TallOne::FReachIn Second = First; Second.Rounds = 1;
		FS47TallOne::FReachIn Barred = First; Barred.bMayLight = false;
		const FS47TallOne::FKnow At20 = FS47TallOne::Know(Seen(FVector(0, 0, 20)), Body), At12 = FS47TallOne::Know(Seen(FVector(0, 0, 12)), Body), At1 = FS47TallOne::Know(Seen(FVector(1, 0, 0)), Body);
		const bool bLights = L.Lights(At20, First) && !L.Lights(At20, LampOn) && L.Lights(At12, LampOn) && !L.Lights(At12, Second) && L.Lights(At1, Second) && !L.Lights(At20, Barred);
		Check(LampK.bHas && LampK.From == ES47From::Lamp && FrozeAt == 0 && ShhAt > FrozeAt + 20 && bStill && bWalks && NoFroze < 0 && NoShh < 0 && bNoWalks && bLights && L.Takes(At1, true) && !L.Takes(At1, false) && !L.Takes(At12, true),
			FString::Printf(TEXT("O2 the Tall One's owner: in the lamp 10 m off it freezes first (tick %d), then the finger (tick %d), still both times, then walks on; not drawn, neither; its light by the sighting (20 m, 14 m with the lamp on before its freeze, 10 m the second) and its reach within 1.5 m only when the scene lets it"), FrozeAt, ShhAt));
	}
	{
		// O3 the old path's answers: the owner fed the true reading (s47.alien.Contract 0, FS47TallOne::TrueReading) decides as the site's
		// old reads did (s47.alien.TallOwner 0, transcribed), tick for tick, on a walk in from 40 m: the seat, the rise, the freeze, the
		// finger, two lights and the reach, a visit's own sitter and a planned one. The only change on the contract is what it knows.
		FString Bad;
		bool bLive = true;
		for (const bool bPlanned : { false, true })
		{
			const TArray<FRiskTallRow> Owned = RiskTallWalk(true, bPlanned), Before = RiskTallWalk(false, bPlanned);
			const FString D = RiskTallFirstDiff(Owned, Before);
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("%s: %s"), bPlanned ? TEXT("planned") : TEXT("its own"), *D);
			bool bSat = false, bRose = false, bFroze = false, bShh = false, bTook = false;
			for (const FRiskTallRow& R : Owned) { bSat |= R.bSits; bRose |= bSat && !R.bSits; bFroze |= R.Act == ES47Clip::Freeze; bShh |= R.Act == ES47Clip::Shh; bTook |= R.bTake; }
			bLive &= bSat && bRose && bFroze && bShh && bTook && Owned.Num() > 0 && Owned.Last().Rounds == 2;
		}
		Check(Bad.IsEmpty() && bLive, Bad.IsEmpty()
			? FString::Printf(TEXT("O3 the Tall One's owner on the true reading decides as the site's old reads did, tick for tick (a walk in from 40 m, its own sitter and a planned one; live: seat, rise, freeze, finger, two lights, reach %d)"), bLive ? 1 : 0)
			: FString::Printf(TEXT("O3 the Tall One's owner on the true reading parts from the site's old reads: %s"), *Bad));
	}
	{
		// O4 the Tall One's other roles go through the same owner: as Freeform's watcher (nights 3 and 6) and in INVASION, FS47TallOne::Think
		// is S47AlienAI::Think on S47AlienAI::Observed, tick for tick; through it the watcher still cannot tell where the unseen player is,
		// and INVASION's figure still can (the named exception, the true reading: west and east part).
		using namespace S47AlienAI;
		const FVector2D WestAt(-6, 10), EastAt(15, -9);
		FString Bad;
		for (const int32 Night : { 3, 6 }) for (const FVector2D& At : { WestAt, EastAt })
		{
			const FString D = RiskAiFirstDiff(RiskAiRun(EKind::Tall, Night, At, 1., EUse::Freeform, false, false), RiskAiRun(EKind::Tall, Night, At, 1., EUse::Freeform, false, true));
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("watcher, night %d: %s"), Night, *D);
		}
		for (const FVector2D& At : { WestAt, EastAt })
		{
			const FString D = RiskAiFirstDiff(RiskAiRun(EKind::Tall, 0, At, 1., EUse::Invasion, false, false), RiskAiRun(EKind::Tall, 0, At, 1., EUse::Invasion, false, true));
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("INVASION: %s"), *D);
		}
		const bool bWatcherBlind = RiskAiFirstDiff(RiskAiRun(EKind::Tall, 6, WestAt, 1., EUse::Freeform, false, true), RiskAiRun(EKind::Tall, 6, EastAt, 1., EUse::Freeform, false, true)).IsEmpty();
		const bool bInvasionKnows = !RiskAiFirstDiff(RiskAiRun(EKind::Tall, 0, WestAt, 1., EUse::Invasion, false, true), RiskAiRun(EKind::Tall, 0, EastAt, 1., EUse::Invasion, false, true)).IsEmpty();
		Check(Bad.IsEmpty() && bWatcherBlind && bInvasionKnows && FS47TallOne::RoleOf(EUse::Invasion) == FS47TallOne::ERole::Invasion && FS47TallOne::RoleOf(EUse::Freeform) == FS47TallOne::ERole::Watch,
			Bad.IsEmpty() ? FString::Printf(TEXT("O4 the Tall One's watcher and INVASION roles through its owner: the same answers tick for tick; the watcher blind to the unseen player %d, INVASION's named exception still knows %d"), bWatcherBlind ? 1 : 0, bInvasionKnows ? 1 : 0)
				: FString::Printf(TEXT("O4 the Tall One's owner parts from the shared brain's own call: %s"), *Bad));
	}
	{
		// O owners: one decision owner per figure: every row for the Tall One where it decides for itself is FS47TallOne's, one for each of
		// its roles (a visit and the watcher behind the contract, INVASION the named exception); its staged scenes on the old path, none of
		// them its owner's; no other row names FS47TallOne.
		const TConstArrayView<S47Observe::FOwner> Rows = S47Observe::Owners();
		bool bOne = true, bVisit = false, bWatch = false, bInvasion = false, bStagedOld = true;
		int32 Roles = 0, Staged = 0;
		for (const S47Observe::FOwner& R : Rows)
		{
			const FString Figure(R.Figure), Owner(R.Owner);
			const bool bTall = Figure.StartsWith(TEXT("the Tall One")), bTallOwner = Owner.StartsWith(TEXT("FS47TallOne"));
			if (!bTall) { bOne &= !bTallOwner; continue; }
			if (R.Path == S47Observe::EPath::Old) { ++Staged; bStagedOld &= !bTallOwner; continue; }
			++Roles; bOne &= bTallOwner;
			if (Figure.Contains(TEXT("site or field visit"))) bVisit = R.Path == S47Observe::EPath::Contract;
			else if (Figure.Contains(TEXT("watcher"))) bWatch = R.Path == S47Observe::EPath::Contract;
			else if (Figure.Contains(TEXT("INVASION"))) bInvasion = R.Path == S47Observe::EPath::Named;
		}
		Check(bOne && Roles == 3 && bVisit && bWatch && bInvasion && Staged >= 2 && bStagedOld,
			FString::Printf(TEXT("O owners: the Tall One has one decision owner (FS47TallOne) in its %d roles (a visit %d and the watcher %d behind the contract, INVASION %d the named exception); its %d staged scenes on the old path"), Roles, bVisit ? 1 : 0, bWatch ? 1 : 0, bInvasion ? 1 : 0, Staged));
	}
	return bOk;
}
