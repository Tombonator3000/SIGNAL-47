#include "S47AlienAIRisk.h"
#include "S47RoswellBrain.h"
#include "S47AlienAI.h"
#include "S47FieldChase.h"
#include "S47Noise.h"
#include "S47Sneak.h"
#include "S47Observe.h"
#include "S47TallOne.h"
#include "S47PaleOne.h"
#include "S47SmallOne.h"
#include "S47TownPeek.h"
#include "S47IndoorDread.h"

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
	// bOwner (ALIEN-OWNER-20261123): the step through the small one's one decision owner (FS47SmallOne::Tick), as FS47RoswellGroup asks it.
	void RiskFeed(FRiskBrain& B, int32 T, const FRiskIn& In, const FS47RoswellBrain::FWorld& W, FRiskKnew& Knew, const FRiskKnew* Replay, bool bOwner = false)
	{
		if (Replay) { B.Decide(RiskDt, Replay->Obs[T], Replay->Rules[T], W); return; }
		Knew.Obs.Add(B.Sense(In, W)); Knew.Rules.Add(FS47RoswellBrain::RulesOf(In));
		if (bOwner) FS47SmallOne::Tick(B, RiskDt, In, W); else B.Tick(RiskDt, In, W);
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
	FRiskWallRun RiskWallRun(ERiskMode Mode, int32 Seed, const FRiskHide& H, bool bLeak, const FRiskKnew* Replay = nullptr, bool bOwner = false)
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
			RiskFeed(B, T, In, W, Out.Knew, Replay, bOwner);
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
	// bOwner (ALIEN-OWNER-20261123): the Tall One through its one decision owner (FS47TallOne::Think), the Pale One and the small one
	// through theirs (FS47PaleOne::Think, FS47SmallOne::Think), as FS47DevWaves calls them now.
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
			const FIntent I = bOwner && K == EKind::Tall ? FS47TallOne::Think(B, Mem, S, At, Player, Yaw, Use, Dt)
				: bOwner && FS47PaleOne::Owns(K) ? FS47PaleOne::Think(B, Mem, S, At, Player, Yaw, Use, Dt)
				: bOwner && FS47SmallOne::Owns(K) ? FS47SmallOne::Think(B, Mem, S, At, Player, Yaw, Use, Dt) : Think(B, K, Observed(Mem, K, S, At, Player, Yaw, Use), Use, Dt);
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

namespace
{
	// ---------------- ALIEN-OWNER-20261123: the Pale One's owner at a visit (FS47PaleOne), its legs a real chase (FS47FieldChase) ----------------
	// What it did each tick: its chase's phase, its pace (and the legs' own, before its holds), its head off its body, its listen, its light
	// over a roof (granted the moment it may: only the knowing decides), its reach, its place.
	struct FRiskPaleRow { FS47FieldChase::EPhase Phase = FS47FieldChase::EPhase::Unaware; double Pace = 0, Legs = 0, Head = 0; bool bListen = false, bRoof = false, bTake = false; FVector At = FVector::ZeroVector; };
	FString RiskPaleFirstDiff(const TArray<FRiskPaleRow>& A, const TArray<FRiskPaleRow>& B)
	{
		if (A.Num() != B.Num()) return FString::Printf(TEXT("the runs are %d and %d ticks long"), A.Num(), B.Num());
		for (int32 Tick = 0; Tick < A.Num(); ++Tick)
		{
			const FRiskPaleRow& X = A[Tick]; const FRiskPaleRow& Y = B[Tick];
			FString D;
			if (X.Phase != Y.Phase) D += FString::Printf(TEXT(" phase %s/%s"), FS47FieldChase::PhaseName(X.Phase), FS47FieldChase::PhaseName(Y.Phase));
			if (X.Pace != Y.Pace) D += FString::Printf(TEXT(" pace %.2f/%.2f"), X.Pace, Y.Pace);
			if (X.bListen != Y.bListen || X.Head != Y.Head) D += FString::Printf(TEXT(" listen %d/%d"), X.bListen ? 1 : 0, Y.bListen ? 1 : 0);
			if (X.bRoof != Y.bRoof) D += FString::Printf(TEXT(" light over a roof %d/%d"), X.bRoof ? 1 : 0, Y.bRoof ? 1 : 0);
			if (X.bTake != Y.bTake) D += FString::Printf(TEXT(" reach %d/%d"), X.bTake ? 1 : 0, Y.bTake ? 1 : 0);
			if (X.At != Y.At) D += TEXT(" its place");
			if (!D.IsEmpty()) return FString::Printf(TEXT("tick %d (%.2f s):%s"), Tick, (Tick + 1) * RiskDt, *D);
		}
		return FString();
	}
	const FVector RiskPaleDrawn(0, 0, 9); // where the visit drew it (where the player stood as the visit began), 9 m from where it is out

	// One tick of a visit's Pale One, as FS47FarmSite steps it: its chase on Obs, its owner on K, its holds last, then its legs.
	FRiskPaleRow RiskPaleTick(FS47PaleOne& Pale, FS47FieldChase& Chase, FVector& Body, double Clock, const FS47Observed& Obs, const FS47PaleOne::FKnow& K, bool bListen, FS47FieldChase::ECue& Cue)
	{
		Cue = Chase.Step(RiskDt, Obs, Body);
		FS47PaleOne::FBodyIn In; In.bArrived = Cue == FS47FieldChase::ECue::Searching; In.bSearching = Chase.Phase() == FS47FieldChase::EPhase::Search; In.bListenOn = bListen;
		const FS47PaleOne::FBodyDo Do = Pale.StepBody(RiskDt, K, In);
		const FVector Goal = Chase.Goal();
		FRiskPaleRow Row;
		Row.Legs = Clock < FS47PaleOne::GatherSeconds || RiskFlat(Body, Goal) < .5 ? 0. : Chase.Speed(FS47PaleOne::RushFrom(K));
		Row.Pace = Pale.Pace(Row.Legs);
		FVector Way = Goal - Body; Way.Y = 0;
		if (Row.Pace > 0 && !Way.IsNearlyZero()) Body += Way.GetSafeNormal() * FMath::Min(Way.Size(), Row.Pace * RiskDt);
		Row.Phase = Chase.Phase(); Row.Head = Do.HeadOff; Row.bListen = Do.bListening;
		Row.bRoof = Clock >= FS47PaleOne::GatherSeconds && FS47PaleOne::RoofNear(K); Row.bTake = Pale.Takes(K, true); Row.At = Body;
		return Row;
	}

	// A visit's Pale One for 40 s, out at the origin and drawn to RiskPaleDrawn; the player at Player, unseen and unheard throughout, no
	// lamp: its chase is given nothing (the contract), and its owner knows nothing (bTrue false) or has the site's old read of the true
	// distance (bTrue: the control). bListen: s47.alien.PaleListen. The scene grants its light over a roof and its reach whenever it may.
	struct FRiskPaleRun { TArray<FRiskPaleRow> Rows; int32 Listens = 0, ListenTicks = 0; bool bRoof = false, bTook = false, bSearched = false, bGaveUp = false, bListenAtDrawn = true; double HeadMin = 0, HeadMax = 0; };
	FRiskPaleRun RiskPaleRun(const FVector& Player, bool bTrue, bool bListen)
	{
		FS47PaleOne Pale; Pale.BeginVisit();
		FS47FieldChase Chase; Chase.Reset(1, RiskPaleDrawn);
		FVector Body = FVector::ZeroVector;
		FRiskPaleRun Out;
		const FS47Observed Nothing;
		for (int32 Tick = 0; Tick < 800; ++Tick)
		{
			const double Clock = (Tick + 1) * RiskDt;
			const FS47PaleOne::FKnow K = bTrue ? FS47PaleOne::TrueReading(Player, Body) : FS47PaleOne::Know(Nothing, Body);
			FS47FieldChase::ECue Cue = FS47FieldChase::ECue::None;
			const FRiskPaleRow Row = RiskPaleTick(Pale, Chase, Body, Clock, Nothing, K, bListen, Cue);
			Out.Rows.Add(Row);
			Out.bRoof |= Row.bRoof; Out.bTook |= Row.bTake;
			Out.bSearched |= Cue == FS47FieldChase::ECue::Searching; Out.bGaveUp |= Cue == FS47FieldChase::ECue::GaveUp;
			if (Row.bListen) { ++Out.ListenTicks; Out.bListenAtDrawn &= RiskFlat(Body, RiskPaleDrawn) < 1.31 && Row.Pace == 0; Out.HeadMin = FMath::Min(Out.HeadMin, Row.Head); Out.HeadMax = FMath::Max(Out.HeadMax, Row.Head); }
		}
		Out.Listens = Pale.Listens();
		return Out;
	}

	// The site's old reads of the low one (FS47FarmSite with s47.alien.PaleOwner 0), transcribed, against the owner fed the true reading:
	// the player walking in from 40 m at 1.2 m/s to half a metre, seen all along (its chase hunts them), the light and the reach granted.
	TArray<FRiskPaleRow> RiskPaleWalk(bool bOwner, bool bListen)
	{
		FS47PaleOne Pale; Pale.BeginVisit();
		FS47FieldChase Chase; Chase.Reset(1, FVector(0, 0, 40));
		FVector Body = FVector::ZeroVector;
		TArray<FRiskPaleRow> Rows;
		for (int32 Tick = 0; Tick < 800; ++Tick)
		{
			const double Clock = (Tick + 1) * RiskDt;
			const FVector Player(0, 0, FMath::Max(Body.Z + .5, 40. - 1.2 * Clock));
			const FS47Observed Seen = FS47FieldChase::Observe(true, Player, {}, FS47FieldChase::EBy::Sight);
			FS47FieldChase::ECue Cue = FS47FieldChase::ECue::None;
			if (bOwner) { Rows.Add(RiskPaleTick(Pale, Chase, Body, Clock, Seen, FS47PaleOne::TrueReading(Player, Body), bListen, Cue)); continue; }
			// (StepVisit's kind 1, as it read before: the chase's pace by the true distance, the light over a roof within 14 m once it has
			// gathered itself, its reach within 1.9 m)
			Cue = Chase.Step(RiskDt, Seen, Body);
			const double Dist = FVector::Dist(Body, Player);
			const FVector Goal = Chase.Goal();
			FRiskPaleRow Row;
			Row.Legs = Row.Pace = Clock < 1.6 || RiskFlat(Body, Goal) < .5 ? 0. : Chase.Speed(Dist);
			FVector Way = Goal - Body; Way.Y = 0;
			if (Row.Pace > 0 && !Way.IsNearlyZero()) Body += Way.GetSafeNormal() * FMath::Min(Way.Size(), Row.Pace * RiskDt);
			Row.Phase = Chase.Phase(); Row.bRoof = Clock >= 1.6 && Dist < 14.; Row.bTake = Dist < 1.9; Row.At = Body;
			Rows.Add(Row);
		}
		return Rows;
	}
}

namespace
{
	// ---------------- ALIEN-GOALS-20261124: each figure's owner picks its next intent from its card's goals ----------------
	// A visit scripted for the goals: the player in plain view, walking east along z 14 (Pale: 0 to 4 s from x -3 at 1.5 m/s; Tall: 12 to
	// 18 s from x -4 at 1.2 m/s, after its stand), then gone: unseen and unheard, wherever Hidden is. bTrue (the control): the hidden place
	// fed in as if seen (glass), and its owner the true reading. bPursue: its owner's Pursue is asked each tick as FS47FarmSite asks it
	// (false: the old path, as it was before the goals); s47.alien.Goals is the caller's (FGoalsHold).
	struct FRiskGoalRow { FS47FieldChase::EPhase Phase = FS47FieldChase::EPhase::Unaware; double Pace = 0; bool bHolds = false; FVector At = FVector::ZeroVector, Goal = FVector::ZeroVector, Centre = FVector::ZeroVector; };
	FString RiskGoalFirstDiff(const TArray<FRiskGoalRow>& A, const TArray<FRiskGoalRow>& B)
	{
		if (A.Num() != B.Num()) return FString::Printf(TEXT("the runs are %d and %d ticks long"), A.Num(), B.Num());
		for (int32 Tick = 0; Tick < A.Num(); ++Tick)
		{
			const FRiskGoalRow& X = A[Tick]; const FRiskGoalRow& Y = B[Tick];
			FString D;
			if (X.Phase != Y.Phase) D += FString::Printf(TEXT(" phase %s/%s"), FS47FieldChase::PhaseName(X.Phase), FS47FieldChase::PhaseName(Y.Phase));
			if (X.Pace != Y.Pace) D += FString::Printf(TEXT(" pace %.2f/%.2f"), X.Pace, Y.Pace);
			if (X.bHolds != Y.bHolds) D += FString::Printf(TEXT(" holds %d/%d"), X.bHolds ? 1 : 0, Y.bHolds ? 1 : 0);
			if (X.Goal != Y.Goal) D += TEXT(" its goal");
			if (X.Centre != Y.Centre) D += TEXT(" its search's centre");
			if (X.At != Y.At) D += TEXT(" its place");
			if (!D.IsEmpty()) return FString::Printf(TEXT("tick %d (%.2f s):%s"), Tick, (Tick + 1) * RiskDt, *D);
		}
		return FString();
	}
	struct FRiskGoalRun
	{
		TArray<FRiskGoalRow> Rows;
		S47AlienProfile::FGoalDo First;   // its first choice (Goal Num: none)
		FVector LastSeen = FVector::ZeroVector, CentreAtSearch = FVector::ZeroVector, HoldAt = FVector::ZeroVector;
		bool bSearched = false, bGaveUp = false, bHeldStill = false, bEverHolds = false, bGoalIsChase = true;
	};
	void RiskGoalMove(FVector& Body, const FVector& Goal, double Pace)
	{
		FVector Way = Goal - Body; Way.Y = 0;
		if (Pace > 0 && !Way.IsNearlyZero()) Body += Way.GetSafeNormal() * FMath::Min(Way.Size(), Pace * RiskDt);
	}
	FRiskGoalRun RiskGoalPale(const FVector& Hidden, bool bTrue, bool bPursue)
	{
		FS47PaleOne Pale; Pale.BeginVisit();
		FS47FieldChase Chase; Chase.Reset(1, RiskPaleDrawn);
		FVector Body = FVector::ZeroVector;
		FRiskGoalRun Out;
		for (int32 Tick = 0; Tick < 800; ++Tick)
		{
			const double Clock = (Tick + 1) * RiskDt;
			const bool bInView = Tick < 80;
			const FVector Player = bInView ? FVector(-3 + 1.5 * Clock, 0, 14) : Hidden;
			const FS47Observed Obs = bInView || bTrue ? FS47FieldChase::Observe(true, Player, {}, FS47FieldChase::EBy::Sight) : FS47Observed();
			if (bInView) Out.LastSeen = Player;
			const FS47PaleOne::FKnow K = bTrue ? FS47PaleOne::TrueReading(Player, Body) : FS47PaleOne::Know(Obs, Body);
			const FS47FieldChase::ECue Cue = Chase.Step(RiskDt, Obs, Body);
			FS47PaleOne::FBodyIn In; In.bArrived = Cue == FS47FieldChase::ECue::Searching; In.bSearching = Chase.Phase() == FS47FieldChase::EPhase::Search;
			Pale.StepBody(RiskDt, K, In);
			if (bPursue)
			{
				const S47AlienProfile::FGoalDo Do = Pale.Pursue(RiskDt, K, Chase, Cue, Body, true);
				if (Out.First.Goal == S47AlienProfile::EGoal::Num) Out.First = Do;
			}
			if (Cue == FS47FieldChase::ECue::Searching && !Out.bSearched) { Out.bSearched = true; Out.CentreAtSearch = Chase.SearchCentre(); }
			Out.bGaveUp |= Cue == FS47FieldChase::ECue::GaveUp;
			FRiskGoalRow Row;
			Row.Goal = Chase.Goal(); Row.Centre = Chase.SearchCentre();
			const double Legs = Clock < FS47PaleOne::Numbers().WaitSeconds || RiskFlat(Body, Row.Goal) < .5 ? 0. : Chase.Speed(FS47PaleOne::RushFrom(K));
			Row.Pace = Pale.Pace(Legs);
			RiskGoalMove(Body, Row.Goal, Row.Pace);
			Row.Phase = Chase.Phase(); Row.At = Body;
			Out.Rows.Add(Row);
		}
		return Out;
	}
	FRiskGoalRun RiskGoalTall(const FVector& Hidden, bool bTrue, bool bPursue, const S47AlienProfile::FAnchor* Anchor)
	{
		FS47TallOne Tall; Tall.BeginVisit(false);
		FS47FieldChase Chase; Chase.Reset(2, FVector(0, 0, 9));
		FVector Body = FVector::ZeroVector;
		FRiskGoalRun Out;
		const double Wait = FS47TallOne::Numbers().WaitSeconds;
		for (int32 Tick = 0; Tick < 1000; ++Tick)
		{
			const double Clock = (Tick + 1) * RiskDt;
			const bool bInView = Tick >= 240 && Tick < 360;
			const FVector Player = bInView ? FVector(-4 + 1.2 * (Clock - 12), 0, 14) : Hidden;
			const FS47Observed Obs = bInView || (bTrue && Tick >= 360) ? FS47FieldChase::Observe(true, Player, {}, FS47FieldChase::EBy::Sight) : FS47Observed();
			if (bInView) Out.LastSeen = Player;
			const FS47TallOne::FKnow K = bTrue && Tick >= 240 ? FS47TallOne::TrueReading(Player, Body) : FS47TallOne::Know(Obs, Body);
			const FS47FieldChase::ECue Cue = Chase.Step(RiskDt, Obs, Body);
			if (Cue == FS47FieldChase::ECue::Searching && !Out.bSearched) { Out.bSearched = true; Out.CentreAtSearch = Chase.SearchCentre(); }
			Out.bGaveUp |= Cue == FS47FieldChase::ECue::GaveUp;
			FRiskGoalRow Row;
			Row.Goal = Chase.Goal(); Row.Centre = Chase.SearchCentre();
			Row.Pace = Clock < Wait || RiskFlat(Body, Row.Goal) < .5 ? 0. : Chase.Speed(K.Near);
			if (bPursue)
			{
				const FS47TallOne::FLegs L = Tall.Pursue(RiskDt, K, Chase, Body, Anchor, Row.Pace, true);
				Out.bGoalIsChase &= L.Goal == Chase.Goal() && L.Pace == Row.Pace && !L.bHolds;
				if (Out.First.Goal == S47AlienProfile::EGoal::Num && L.Do.Goal != S47AlienProfile::EGoal::Num && !bInView) Out.First = L.Do;
				if (L.bHolds)
				{
					if (!Out.bEverHolds) Out.HoldAt = L.Goal;
					Out.bEverHolds = true; Row.bHolds = true; Row.Goal = L.Goal; Row.Pace = Clock < Wait ? 0. : L.Pace;
				}
			}
			RiskGoalMove(Body, Row.Goal, Row.Pace);
			Out.bHeldStill |= Row.bHolds && Row.Pace == 0 && RiskFlat(Body, Out.HoldAt) < .5 && Chase.Phase() == FS47FieldChase::EPhase::Search;
			Row.Phase = Chase.Phase(); Row.At = Body;
			Out.Rows.Add(Row);
		}
		return Out;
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
		// November) the named exceptions, and no other (INVASION in four rows since ALIEN-OWNER-20261123: the Tall One's, the Pale One's and
		// the small ones', each through its owner, and the other kinds'); the rest listed.
		const TConstArrayView<S47Observe::FOwner> Rows = S47Observe::Owners();
		bool bOnce = true, bOwned = true, bNamedInvasion = false, bNamedStill = false, bNamedOther = false;
		int32 Named = 0, Behind = 0, Old = 0, FieldNamed = 0, Field = 0;
		FString OldList;
		for (int32 I = 0; I < Rows.Num(); ++I)
		{
			for (int32 J = I + 1; J < Rows.Num(); ++J) bOnce &= FCString::Strcmp(Rows[I].Figure, Rows[J].Figure) != 0;
			bOwned &= Rows[I].Owner && *Rows[I].Owner && Rows[I].Note && *Rows[I].Note;
			// The site visit's figures (the Pale One and the Tall One, each its owner's) sit behind the contract with the site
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
		Check(bOnce && bOwned && Named == 5 && bNamedInvasion && bNamedStill && !bNamedOther && Behind >= 7 && Field == 2 && FieldNamed == Field,
			FString::Printf(TEXT("C owners: one decision owner per row (%d rows, each once): %d behind the contract, INVASION (its four rows) and the stillness rule's break (A17) the two named exceptions, %d on the old path: %s; the site visit's %d figures name the visit's reads round them as old, lenient or visual only (%d)"), Rows.Num(), Behind, Old, *OldList, Field, FieldNamed));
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

	// ================= ALIEN-OWNER-20261123: the Pale One's one decision owner (FS47PaleOne) =================
	{
		// P1 a hidden player at a visit: unseen, unheard, no lamp, standing 60 m off, 10 or 3 m from where it listens, or within its reach of
		// where it comes out (beyond anywhere it goes, searching and going, from the one 60 m off). On its clues alone (nothing) the owner and its chase do the same, tick for tick, wherever they stand, granted its
		// light and its reach: it walks to where it was drawn (where the player stood as the visit began), stops there and listens, its head
		// turning one way and the other, searches, gives up; no light over a roof, no reach. The control, the site's old read of the true
		// distance, parts: the light over a roof for the near ones, the reach for the one within 1.9 m.
		const FVector Places[] = { FVector(0, 0, 60), FVector(0, 0, 19), FVector(3, 0, 9), FVector(.5, 0, 1) };
		const FRiskPaleRun Base = RiskPaleRun(Places[0], false, true);
		FString Bad;
		for (int32 P = 1; P < UE_ARRAY_COUNT(Places); ++P)
		{
			const FString D = RiskPaleFirstDiff(Base.Rows, RiskPaleRun(Places[P], false, true).Rows);
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("%.0f m: %s"), Places[P].Size(), *D);
		}
		const int32 WantTicks = FMath::RoundToInt(FS47PaleOne::ListenSeconds / RiskDt);
		const bool bListened = Base.Listens == 1 && FMath::Abs(Base.ListenTicks - WantTicks) <= 1 && Base.bListenAtDrawn && Base.HeadMax > .5 && Base.HeadMin < -.5;
		const bool bWent = Base.bSearched && Base.bGaveUp && !Base.bRoof && !Base.bTook;
		Check(Bad.IsEmpty() && bListened && bWent, Bad.IsEmpty()
			? FString::Printf(TEXT("P1 hidden player, the Pale One's owner at a visit: unseen, unheard, no lamp, 1 to 60 m off, it does the same tick for tick on its clues alone (to where it was drawn, a listen there of %d ticks, still, its head %.2f to %.2f %d; searched and gave up, no light over a roof, no reach though granted %d)"), Base.ListenTicks, Base.HeadMin, Base.HeadMax, bListened ? 1 : 0, bWent ? 1 : 0)
			: FString::Printf(TEXT("P1 hidden player, the Pale One's owner at a visit: where the unseen player stands changes what it does: %s"), *Bad));
		const FRiskPaleRun Far = RiskPaleRun(Places[0], true, true), Near = RiskPaleRun(Places[2], true, true), Reach = RiskPaleRun(Places[3], true, true);
		Check(!RiskPaleFirstDiff(Far.Rows, Near.Rows).IsEmpty() && !Far.bRoof && !Far.bTook && Near.bRoof && Reach.bTook && Far.Listens == 0,
			TEXT("P1 hidden player, the Pale One's owner, control: on the site's old read of the true distance the runs part (the light over a roof for the player 3 m from where it listens, not for the one 60 m off; the one within reach is taken; never a listen, as it always knows)"));
		// s47.alien.PaleListen 0: no listen, the legs' own pace every tick (the old search at once), and the runs part from the listening one.
		const FRiskPaleRun Off = RiskPaleRun(Places[0], false, false);
		bool bLegs = true;
		for (const FRiskPaleRow& R : Off.Rows) bLegs &= !R.bListen && R.Pace == R.Legs && R.Head == 0;
		Check(Off.Listens == 0 && bLegs && Off.bSearched && Off.bGaveUp && !RiskPaleFirstDiff(Base.Rows, Off.Rows).IsEmpty(),
			TEXT("P1 the Pale One's listen off (s47.alien.PaleListen 0): it searches at once at the legs' own pace, as before, and the run parts from the listening one"));
	}
	{
		// P2 what it perceives decides. Seen 10 m off its light may come over a roof, 20 m off not; the lamp held on it 5 m off is where the
		// player is; a step heard 1 m off gives it no place to light or take by; seen 1.5 m off it takes, only when the scene lets it.
		const FVector Body = FVector::ZeroVector;
		const auto Seen = [](const FVector& At) { FS47Observed O; O.Seen = S47Observe::Clue(ES47From::Sight, At); return O; };
		FS47Observed Lamp; Lamp.Held = S47Observe::Clue(ES47From::Lamp, FVector(0, 0, 5)); Lamp.bLampOnMe = true;
		FS47Observed Step; Step.Heard = S47Observe::Clue(ES47From::Feet, FVector(1, 0, 0));
		const FS47PaleOne::FKnow At10 = FS47PaleOne::Know(Seen(FVector(0, 0, 10)), Body), At20 = FS47PaleOne::Know(Seen(FVector(0, 0, 20)), Body);
		const FS47PaleOne::FKnow LampK = FS47PaleOne::Know(Lamp, Body), StepK = FS47PaleOne::Know(Step, Body);
		const FS47PaleOne::FKnow Close = FS47PaleOne::Know(Seen(FVector(1.5, 0, 0)), Body), Two = FS47PaleOne::Know(Seen(FVector(2.5, 0, 0)), Body);
		FS47PaleOne Pale; Pale.BeginVisit();
		Check(FS47PaleOne::RoofNear(At10) && !FS47PaleOne::RoofNear(At20) && LampK.bHas && LampK.From == ES47From::Lamp && FS47PaleOne::RoofNear(LampK)
			&& !StepK.bHas && StepK.bHeard && !FS47PaleOne::RoofNear(StepK) && !Pale.Takes(StepK, true) && FS47PaleOne::RushFrom(StepK) >= FS47PaleOne::Nowhere
			&& Pale.Takes(Close, true) && !Pale.Takes(Close, false) && !Pale.Takes(Two, true) && FS47PaleOne::RushFrom(At10) == 10.,
			TEXT("P2 the Pale One's owner: seen 10 m off its light may come over a roof, 20 m off not; the lamp held on it is the player's place; a step heard 1 m off is no place to light, take or rush by; seen 1.5 m off it takes only when the scene lets it, 2.5 m off not"));
		// Its listen: on coming to the place and finding nobody; not when it sees the player there, nor in the stillness rule's break or the
		// lure (the scene's), nor with s47.alien.PaleListen 0; seen, heard or its chase gone on, it stops at once; else ListenSeconds; twice
		// a visit at most; a new visit begins again.
		const FS47PaleOne::FKnow Nobody = FS47PaleOne::Know(FS47Observed(), Body);
		FS47PaleOne::FBodyIn Arrive; Arrive.bArrived = true; Arrive.bSearching = true;
		FS47PaleOne::FBodyIn Search; Search.bSearching = true;
		const auto Begins = [&](const FS47PaleOne::FKnow& K, const FS47PaleOne::FBodyIn& In) { FS47PaleOne P; P.BeginVisit(); return P.StepBody(RiskDt, K, In).bBegan; };
		FS47PaleOne::FBodyIn Barred = Arrive; Barred.bMay = false;
		FS47PaleOne::FBodyIn Off = Arrive; Off.bListenOn = false;
		const bool bWhen = Begins(Nobody, Arrive) && !Begins(At10, Arrive) && !Begins(StepK, Arrive) && !Begins(Nobody, Barred) && !Begins(Nobody, Off) && !Begins(Nobody, Search);
		const auto EndsBy = [&](const FS47PaleOne::FKnow& K, const FS47PaleOne::FBodyIn& In, bool& bKnowing)
		{
			FS47PaleOne P; P.BeginVisit(); P.StepBody(RiskDt, Nobody, Arrive);
			for (int32 Tick = 0; Tick < 10; ++Tick) P.StepBody(RiskDt, Nobody, Search);
			const FS47PaleOne::FBodyDo Do = P.StepBody(RiskDt, K, In);
			bKnowing = Do.bEndedKnowing;
			return Do.bEnded && !Do.bListening && !P.Listening() && P.Pace(1.) == 1.;
		};
		FS47PaleOne::FBodyIn Gone; Gone.bSearching = false;
		FS47PaleOne::FBodyIn Held = Search; Held.bMay = false;
		bool bK1 = false, bK2 = false, bK3 = true, bK4 = true;
		const bool bEnds = EndsBy(At10, Search, bK1) && EndsBy(StepK, Search, bK2) && EndsBy(Nobody, Gone, bK3) && EndsBy(Nobody, Held, bK4) && bK1 && bK2 && !bK3 && !bK4;
		FS47PaleOne Full; Full.BeginVisit();
		int32 Ticks = 0; bool bStillAll = true;
		if (Full.StepBody(RiskDt, Nobody, Arrive).bBegan) { Ticks = 1; for (int32 Tick = 0; Tick < 200 && Full.Listening(); ++Tick) { bStillAll &= Full.Pace(1.) == 0; if (Full.StepBody(RiskDt, Nobody, Search).bListening) ++Ticks; } }
		FS47PaleOne Twice; Twice.BeginVisit();
		for (int32 Visit = 0; Visit < 3; ++Visit) { Twice.StepBody(RiskDt, Nobody, Arrive); for (int32 Tick = 0; Tick < 100; ++Tick) Twice.StepBody(RiskDt, Nobody, Search); }
		const int32 Capped = Twice.Listens();
		Twice.BeginVisit();
		const bool bAgain = Twice.StepBody(RiskDt, Nobody, Arrive).bBegan;
		Check(bWhen && bEnds && bStillAll && FMath::Abs(Ticks - FMath::RoundToInt(FS47PaleOne::ListenSeconds / RiskDt)) <= 1 && Capped == FS47PaleOne::ListensPerVisit && bAgain,
			FString::Printf(TEXT("P2 the Pale One's listen: on coming to the place with nobody there (not seeing or hearing the player, not barred by the scene, not off); seen or heard it ends at once, knowing, and with its chase gone on or the scene holding it, not; else %d ticks, still throughout; %d a visit at most, again the next visit"), Ticks, Capped));
		// The camera flash holds it: still for that long, then on; nothing held by a bad hold; no listen begins while it is held.
		FS47PaleOne Flash; Flash.BeginVisit(); Flash.Hold(1.5); Flash.Hold(NAN); Flash.Hold(-3);
		int32 HeldTicks = 0;
		while (Flash.Pace(1.) == 0 && HeldTicks < 100) { Flash.StepBody(RiskDt, At10, Search); ++HeldTicks; }
		FS47PaleOne Busy; Busy.BeginVisit(); Busy.Hold(1);
		Check(FMath::Abs(HeldTicks - 30) <= 1 && Flash.HeldSecondsLeft() == 0 && !Busy.StepBody(RiskDt, Nobody, Arrive).bBegan,
			FString::Printf(TEXT("P2 the Pale One's owner: a camera flash holds it %d ticks (1.5 s), then lets it go (the site's own hold never ran out for the low one); no listen while held"), HeldTicks));
	}
	{
		// P3 the old path's answers: the owner fed the true reading (s47.alien.Contract 0, FS47PaleOne::TrueReading) decides as the site's
		// old reads did (s47.alien.PaleOwner 0, transcribed), tick for tick, on a walk in from 40 m, seen all along: its chase's pace and
		// rush, the light over a roof within 14 m, the reach within 1.9 m; with its listen on or off (it sees the player: no listen).
		FString Bad;
		const TArray<FRiskPaleRow> Before = RiskPaleWalk(false, true);
		for (const bool bListen : { true, false })
		{
			const FString D = RiskPaleFirstDiff(RiskPaleWalk(true, bListen), Before);
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("listen %d: %s"), bListen ? 1 : 0, *D);
		}
		bool bRoof = false, bTook = false, bRush = false;
		for (const FRiskPaleRow& R : Before) { bRoof |= R.bRoof; bTook |= R.bTake; bRush |= R.Pace == FS47FieldChase::Temper(1).NearSpeed; }
		Check(Bad.IsEmpty() && bRoof && bTook && bRush, Bad.IsEmpty()
			? FString::Printf(TEXT("P3 the Pale One's owner on the true reading decides as the site's old reads did, tick for tick (a walk in from 40 m, seen; live: its rush %d, the light over a roof %d, the reach %d)"), bRush ? 1 : 0, bRoof ? 1 : 0, bTook ? 1 : 0)
			: FString::Printf(TEXT("P3 the Pale One's owner on the true reading parts from the site's old reads: %s"), *Bad));
	}
	{
		// P4 the Pale One's other roles go through the same owner: as Freeform's watcher (nights 3 and 6) and in INVASION, FS47PaleOne::Think
		// is S47AlienAI::Think on S47AlienAI::Observed, tick for tick; through it the watcher still cannot tell where the unseen player is,
		// and INVASION's figure still can (the named exception, the true reading: west and east part).
		using namespace S47AlienAI;
		const FVector2D WestAt(-6, 10), EastAt(15, -9);
		FString Bad;
		for (const int32 Night : { 3, 6 }) for (const FVector2D& At : { WestAt, EastAt })
		{
			const FString D = RiskAiFirstDiff(RiskAiRun(EKind::Pale, Night, At, 1., EUse::Freeform, false, false), RiskAiRun(EKind::Pale, Night, At, 1., EUse::Freeform, false, true));
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("watcher, night %d: %s"), Night, *D);
		}
		for (const FVector2D& At : { WestAt, EastAt })
		{
			const FString D = RiskAiFirstDiff(RiskAiRun(EKind::Pale, 0, At, 1., EUse::Invasion, false, false), RiskAiRun(EKind::Pale, 0, At, 1., EUse::Invasion, false, true));
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("INVASION: %s"), *D);
		}
		const bool bWatcherBlind = RiskAiFirstDiff(RiskAiRun(EKind::Pale, 6, WestAt, 1., EUse::Freeform, false, true), RiskAiRun(EKind::Pale, 6, EastAt, 1., EUse::Freeform, false, true)).IsEmpty();
		const bool bInvasionKnows = !RiskAiFirstDiff(RiskAiRun(EKind::Pale, 0, WestAt, 1., EUse::Invasion, false, true), RiskAiRun(EKind::Pale, 0, EastAt, 1., EUse::Invasion, false, true)).IsEmpty();
		Check(Bad.IsEmpty() && bWatcherBlind && bInvasionKnows && FS47PaleOne::Owns(EKind::Pale) && !FS47PaleOne::Owns(EKind::Crab) && !FS47PaleOne::Owns(EKind::Tall)
			&& FS47PaleOne::RoleOf(EUse::Invasion) == FS47PaleOne::ERole::Invasion && FS47PaleOne::RoleOf(EUse::Freeform) == FS47PaleOne::ERole::Watch,
			Bad.IsEmpty() ? FString::Printf(TEXT("P4 the Pale One's watcher and INVASION roles through its owner: the same answers tick for tick; the watcher blind to the unseen player %d, INVASION's named exception still knows %d"), bWatcherBlind ? 1 : 0, bInvasionKnows ? 1 : 0)
				: FString::Printf(TEXT("P4 the Pale One's owner parts from the shared brain's own call: %s"), *Bad));
	}
	{
		// P owners: every row for the Pale One where it decides for itself is FS47PaleOne's, one for each of its roles (a visit and the
		// watcher behind the contract, INVASION the named exception); its mission's figure (the feed store) on the old path, not its owner's;
		// no other row names FS47PaleOne; the stillness rule's break still its own named row (FS47RuleBreak, A17).
		const TConstArrayView<S47Observe::FOwner> Rows = S47Observe::Owners();
		bool bOne = true, bVisit = false, bWatch = false, bInvasion = false, bStagedOld = true, bStill = false;
		int32 Roles = 0, Staged = 0;
		for (const S47Observe::FOwner& R : Rows)
		{
			const FString Figure(R.Figure), Owner(R.Owner);
			bStill |= R.Path == S47Observe::EPath::Named && Owner.StartsWith(TEXT("FS47RuleBreak")) && FString(R.Note).Contains(TEXT("A17"));
			const bool bPale = Figure.StartsWith(TEXT("the Pale One")), bPaleOwner = Owner.StartsWith(TEXT("FS47PaleOne"));
			if (!bPale) { bOne &= !bPaleOwner; continue; }
			if (R.Path == S47Observe::EPath::Old) { ++Staged; bStagedOld &= !bPaleOwner; continue; }
			++Roles; bOne &= bPaleOwner;
			if (Figure.Contains(TEXT("site or field visit"))) bVisit = R.Path == S47Observe::EPath::Contract;
			else if (Figure.Contains(TEXT("watcher"))) bWatch = R.Path == S47Observe::EPath::Contract;
			else if (Figure.Contains(TEXT("INVASION"))) bInvasion = R.Path == S47Observe::EPath::Named;
		}
		Check(bOne && Roles == 3 && bVisit && bWatch && bInvasion && Staged >= 1 && bStagedOld && bStill,
			FString::Printf(TEXT("P owners: the Pale One has one decision owner (FS47PaleOne) in its %d roles (a visit %d and the watcher %d behind the contract, INVASION %d the named exception); its %d mission figure on the old path; the stillness rule's break still named %d"), Roles, bVisit ? 1 : 0, bWatch ? 1 : 0, bInvasion ? 1 : 0, Staged, bStill ? 1 : 0));
	}

	// ================= ALIEN-OWNER-20261123: the small one's one decision owner (FS47SmallOne) =================
	{
		// S1 its Roswell role through its owner: FS47SmallOne::Tick is the brain's own step, tick for tick (test 1's wall run: curious and
		// hunting, three seeds, the player hidden behind the wall and in plain view, and the glass control).
		// (ALIEN-GOALS-20261124: with s47.alien.Goals 0, as its owner was before the goals; G3 holds the same)
		const S47AlienProfile::FGoalsHold GoalsOff(false);
		FString Bad;
		for (const ERiskMode Mode : Modes) for (const int32 Seed : Seeds) for (const bool bLeak : { false, true })
		{
			const FString D = RiskFirstDiff(RiskWallRun(Mode, Seed, FRiskHide(), bLeak).Rows, RiskWallRun(Mode, Seed, FRiskHide(), bLeak, nullptr, true).Rows);
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("%s, seed %d, glass %d: %s"), FRiskBrain::ModeName(Mode), Seed, bLeak ? 1 : 0, *D);
		}
		Check(Bad.IsEmpty(), Bad.IsEmpty() ? FString(TEXT("S1 the small one's Roswell role through its owner (FS47SmallOne::Tick): the same answers as the brain's own step, tick for tick (curious and hunting, 3 seeds, wall and glass)"))
			: FString::Printf(TEXT("S1 the small one's owner parts from its Roswell brain's own step: %s"), *Bad));
	}
	{
		// S2 its watcher and INVASION roles through the same owner: FS47SmallOne::Think is S47AlienAI::Think on S47AlienAI::Observed, tick for
		// tick; the watcher still cannot tell where the unseen player is, and INVASION's figure still can (the named exception).
		using namespace S47AlienAI;
		const FVector2D WestAt(-6, 10), EastAt(15, -9);
		FString Bad;
		for (const int32 Night : { 3, 6 }) for (const FVector2D& At : { WestAt, EastAt })
		{
			const FString D = RiskAiFirstDiff(RiskAiRun(EKind::Small, Night, At, 1., EUse::Freeform, false, false), RiskAiRun(EKind::Small, Night, At, 1., EUse::Freeform, false, true));
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("watcher, night %d: %s"), Night, *D);
		}
		for (const FVector2D& At : { WestAt, EastAt })
		{
			const FString D = RiskAiFirstDiff(RiskAiRun(EKind::Small, 0, At, 1., EUse::Invasion, false, false), RiskAiRun(EKind::Small, 0, At, 1., EUse::Invasion, false, true));
			if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("INVASION: %s"), *D);
		}
		const bool bWatcherBlind = RiskAiFirstDiff(RiskAiRun(EKind::Small, 6, WestAt, 1., EUse::Freeform, false, true), RiskAiRun(EKind::Small, 6, EastAt, 1., EUse::Freeform, false, true)).IsEmpty();
		const bool bInvasionKnows = !RiskAiFirstDiff(RiskAiRun(EKind::Small, 0, WestAt, 1., EUse::Invasion, false, true), RiskAiRun(EKind::Small, 0, EastAt, 1., EUse::Invasion, false, true)).IsEmpty();
		Check(Bad.IsEmpty() && bWatcherBlind && bInvasionKnows && FS47SmallOne::Owns(EKind::Small) && !FS47SmallOne::Owns(EKind::Pale)
			&& FS47SmallOne::RoleOf(EUse::Invasion) == FS47SmallOne::ERole::Invasion && FS47SmallOne::RoleOf(EUse::Freeform) == FS47SmallOne::ERole::Watch,
			Bad.IsEmpty() ? FString::Printf(TEXT("S2 the small one's watcher and INVASION roles through its owner: the same answers tick for tick; the watcher blind to the unseen player %d, INVASION's named exception still knows %d"), bWatcherBlind ? 1 : 0, bInvasionKnows ? 1 : 0)
				: FString::Printf(TEXT("S2 the small one's owner parts from the shared brain's own call: %s"), *Bad));
	}
	{
		// S3 the lesson at a small ones' visit: the player's stillness passes them only while someone is out and none of them sees the player
		// (one looking straight at them: not taught); the old read was someone out, whatever they saw.
		Check(FS47SmallOne::PassesStill(2, 0) && FS47SmallOne::PassesStill(1, 0) && !FS47SmallOne::PassesStill(2, 1) && !FS47SmallOne::PassesStill(1, 1) && !FS47SmallOne::PassesStill(0, 0),
			TEXT("S3 the small ones' lesson (lamp off and still, they pass) is taught only while one is out and none of them sees the player with its own eyes"));
	}
	{
		// S owners: every row for the small ones where they decide for themselves is FS47SmallOne's, one for each of its roles (its Roswell
		// role and the watcher behind the contract, INVASION the named exception); its staged scenes on the old path, not its owner's; no
		// other row names FS47SmallOne.
		const TConstArrayView<S47Observe::FOwner> Rows = S47Observe::Owners();
		bool bOne = true, bRoswell = false, bWatch = false, bInvasion = false, bStagedOld = true;
		int32 Roles = 0, Staged = 0;
		for (const S47Observe::FOwner& R : Rows)
		{
			const FString Figure(R.Figure), Owner(R.Owner);
			const bool bSmall = Figure.StartsWith(TEXT("the small one")), bSmallOwner = Owner.StartsWith(TEXT("FS47SmallOne"));
			if (!bSmall) { bOne &= !bSmallOwner; continue; }
			if (R.Path == S47Observe::EPath::Old) { ++Staged; bStagedOld &= !bSmallOwner; continue; }
			++Roles; bOne &= bSmallOwner;
			if (Figure.Contains(TEXT("(Roswell)"))) bRoswell = R.Path == S47Observe::EPath::Contract;
			else if (Figure.Contains(TEXT("watcher"))) bWatch = R.Path == S47Observe::EPath::Contract;
			else if (Figure.Contains(TEXT("INVASION"))) bInvasion = R.Path == S47Observe::EPath::Named;
		}
		Check(bOne && Roles == 3 && bRoswell && bWatch && bInvasion && Staged >= 3 && bStagedOld,
			FString::Printf(TEXT("S owners: the small ones have one decision owner (FS47SmallOne) in their %d roles (Roswell %d and the watcher %d behind the contract, INVASION %d the named exception); their %d staged scenes on the old path"), Roles, bRoswell ? 1 : 0, bWatch ? 1 : 0, bInvasion ? 1 : 0, Staged));
	}
	// ================= ALIEN-GOALS-20261124: each figure's owner picks its next intent from its card's goals =================
	{
		// G1 the same clues, each figure its own choice: lost from sight 2 s ago at (3, 14), going east, nothing heard, unwatched, at its
		// cover, the truck idling 3.6 m off. The small ones show themselves, the Pale One searches past where it lost the player, the Tall One
		// holds beside the truck. A sound newer than the sighting: the Pale One investigates it, the Tall One still holds. In sight: the Tall
		// One presses on, the Pale One has no goal (its chase hunts, as before). Looked at, the small one does not show, it draws back.
		using namespace S47AlienProfile;
		FGoalIn Lost;
		Lost.SeenAge = 2; Lost.SeenAt = FVector(3, 0, 14); Lost.bHasBefore = true; Lost.SeenBefore = FVector(1.5, 0, 14);
		Lost.bAtCover = true; Lost.bHasAnchor = true; Lost.Anchor = FVector(6, 0, 16);
		const FCard &Small = Card(S47AlienAI::EKind::Small), &PaleC = Card(S47AlienAI::EKind::Pale), &TallC = Card(S47AlienAI::EKind::Tall);
		const FGoalDo S = NextGoal(Small, Lost), P = NextGoal(PaleC, Lost), T = NextGoal(TallC, Lost);
		const FGoalDo S2 = NextGoal(Small, Lost), P2 = NextGoal(PaleC, Lost), T2 = NextGoal(TallC, Lost);
		const bool bSame = S.Goal == S2.Goal && S.Act == S2.Act && S.Where == S2.Where && P.Goal == P2.Goal && P.Where == P2.Where && T.Goal == T2.Goal && T.Where == T2.Where;
		const double TallOff = RiskFlat(T.Where, Lost.Anchor);
		const bool bLost = S.Goal == EGoal::Show && S.Act == EAct::Peek && S.bShow
			&& P.Goal == EGoal::Refind && P.Act == EAct::Search && RiskFlat(P.Where, FVector(3 + PaleC.Pursuit.RefindAheadM, 0, 14)) < 1e-6
			&& T.Goal == EGoal::Hold && T.Act == EAct::Hold && FMath::Abs(TallOff - TallC.Pursuit.HoldShortM) < 1e-6 && RiskFlat(T.Where, Lost.SeenAt) < RiskFlat(Lost.Anchor, Lost.SeenAt);
		FGoalIn Heard = Lost; Heard.SeenAge = 5; Heard.HeardAge = 1; Heard.HeardAt = FVector(-6, 0, 8);
		const FGoalDo PH = NextGoal(PaleC, Heard), TH = NextGoal(TallC, Heard);
		const bool bHeard = PH.Goal == EGoal::Investigate && PH.Act == EAct::Approach && PH.Where.Equals(Heard.HeardAt) && TH.Goal == EGoal::Hold;
		FGoalIn Sight = Lost; Sight.bSeen = true; Sight.SeenAge = 0;
		const FGoalDo TS = NextGoal(TallC, Sight), PS = NextGoal(PaleC, Sight);
		const bool bSight = TS.Goal == EGoal::Press && TS.Act == EAct::Approach && TS.Where.Equals(Sight.SeenAt) && PS.Goal == EGoal::Num && PS.Act == EAct::None;
		FGoalIn Looked = Lost; Looked.bWatched = true;
		const FGoalDo SL = NextGoal(Small, Looked);
		FGoalIn Shown = Lost; Shown.SinceShow = 3;
		const FGoalDo SS = NextGoal(Small, Shown);
		const bool bSmall = SL.Goal == EGoal::Observe && SL.Act == EAct::Withdraw && !SL.bShow && SS.Goal == EGoal::Observe && SS.Act == EAct::Peek && !SS.bShow;
		const bool bApart = S.Goal != P.Goal && P.Goal != T.Goal && S.Goal != T.Goal && S.Act != P.Act && P.Act != T.Act && S.Act != T.Act;
		Check(bSame && bLost && bHeard && bSight && bSmall && bApart, FString::Printf(TEXT("G1 the same clues, each figure its own choice (S47AlienProfile::NextGoal, pure): lost from sight, the small ones %s (%s), the Pale One %s (%s, %.1f m past the sighting), the Tall One %s (%s, %.1f m off the idling truck); a newer sound: the Pale One %s, the Tall One %s; in sight: the Tall One %s, the Pale One %s; looked at, the small one %s; shown 3 s ago, %s"),
			GoalName(S.Goal), ActName(S.Act), GoalName(P.Goal), ActName(P.Act), RiskFlat(P.Where, Lost.SeenAt), GoalName(T.Goal), ActName(T.Act), TallOff,
			GoalName(PH.Goal), GoalName(TH.Goal), GoalName(TS.Goal), GoalName(PS.Goal), ActName(SL.Act), ActName(SS.Act)));
	}
	{
		// G2 no goal reads the hidden player. The Pale One and the Tall One at a visit with their goals on: seen walking east, then gone, the
		// player hidden west or east: the same tick for tick (the Tall One with and without the truck idling near); the Pale One's search goes
		// past its sighting the way the player went, the Tall One holds there (or beside the truck) and stands still, and both give up in
		// their time. The control: fed the hidden place (glass, the true reading), west and east part. The small ones through their owner
		// with their goals on: test 1's hidden fields change nothing (curious and hunt, 3 seeds); the glass control parts; curious they
		// choose by their goals, hunting they have none (their hunt is explicit).
		const S47AlienProfile::FGoalsHold GoalsOn(true);
		const FVector West(-10, 0, 20), East(15, 0, 22), Truck(6, 0, 16);
		S47AlienProfile::FAnchor TruckAt; TruckAt.At = Truck; // (a point, no hull: G5 holds the hull)
		const FRiskGoalRun PW = RiskGoalPale(West, false, true), PE = RiskGoalPale(East, false, true);
		const FString PD = RiskGoalFirstDiff(PW.Rows, PE.Rows);
		const bool bPaleLive = PW.bSearched && PW.bGaveUp && PW.First.Goal == S47AlienProfile::EGoal::Refind
			&& RiskFlat(PW.CentreAtSearch, PW.LastSeen + FVector(S47AlienProfile::Card(S47AlienAI::EKind::Pale).Pursuit.RefindAheadM, 0, 0)) < .01;
		const bool bPaleLeak = !RiskGoalFirstDiff(RiskGoalPale(West, true, true).Rows, RiskGoalPale(East, true, true).Rows).IsEmpty();
		Check(PD.IsEmpty() && bPaleLive && bPaleLeak, PD.IsEmpty()
			? FString::Printf(TEXT("G2 the Pale One's goals read no hidden player: west or east the same, tick for tick; it chose %s and searched round (%.1f %.1f), %.1f m past where it last saw the player, then gave up %d; control (the hidden place fed in) parts %d"),
				S47AlienProfile::GoalName(PW.First.Goal), PW.CentreAtSearch.X, PW.CentreAtSearch.Z, RiskFlat(PW.CentreAtSearch, PW.LastSeen), PW.bGaveUp ? 1 : 0, bPaleLeak ? 1 : 0)
			: FString::Printf(TEXT("G2 the Pale One's goals part with where the hidden player is: %s"), *PD));
		FString TD; bool bTallLive = true, bTallLeak = true;
		FRiskGoalRun TallBare, TallTruck;
		for (const bool bTruck : { false, true })
		{
			const S47AlienProfile::FAnchor* A = bTruck ? &TruckAt : nullptr;
			const FRiskGoalRun W = RiskGoalTall(West, false, true, A), E = RiskGoalTall(East, false, true, A);
			const FString D = RiskGoalFirstDiff(W.Rows, E.Rows);
			if (!D.IsEmpty() && TD.IsEmpty()) TD = FString::Printf(TEXT("%s: %s"), bTruck ? TEXT("the truck idling") : TEXT("no truck"), *D);
			const bool bAt = bTruck ? FMath::Abs(RiskFlat(W.HoldAt, Truck) - S47AlienProfile::Card(S47AlienAI::EKind::Tall).Pursuit.HoldShortM) < .01 : RiskFlat(W.HoldAt, W.LastSeen) < .01;
			bTallLive &= W.bSearched && W.bGaveUp && W.bEverHolds && W.bHeldStill && W.First.Goal == S47AlienProfile::EGoal::Hold && bAt;
			bTallLeak &= !RiskGoalFirstDiff(RiskGoalTall(West, true, true, A).Rows, RiskGoalTall(East, true, true, A).Rows).IsEmpty();
			(bTruck ? TallTruck : TallBare) = W;
		}
		Check(TD.IsEmpty() && bTallLive && bTallLeak, TD.IsEmpty()
			? FString::Printf(TEXT("G2 the Tall One's goals read no hidden player: west or east the same, tick for tick; lost, it %s where it last saw the player (%.1f m off it) and stood still there, or beside the idling truck (%.1f m off the truck), then gave up %d %d; live %d; control (the hidden place fed in) parts %d"),
				S47AlienProfile::GoalName(TallBare.First.Goal), RiskFlat(TallBare.HoldAt, TallBare.LastSeen), RiskFlat(TallTruck.HoldAt, Truck), TallBare.bGaveUp ? 1 : 0, TallTruck.bGaveUp ? 1 : 0, bTallLive ? 1 : 0, bTallLeak ? 1 : 0)
			: FString::Printf(TEXT("G2 the Tall One's goals part with where the hidden player is: %s"), *TD));
		// The small ones through their owner, their goals on (test 1's fields, all of the hidden player at once).
		FRiskHide Moved; Moved.Feet = FVector(-14, 0, 11); Moved.Eye = FVector(-14, 1.1, 11); Moved.Forward = FVector(0, 0, -1); Moved.Quiet = 1;
		FRiskHide NoContact; NoContact.bCanContact = false;
		FString SD; bool bSmallLeak = true;
		for (const ERiskMode Mode : Modes) for (const int32 Seed : Seeds)
		{
			const FRiskWallRun Base = RiskWallRun(Mode, Seed, FRiskHide(), false, nullptr, true);
			for (const FRiskHide* H : { &Moved, &NoContact })
			{
				const FString D = RiskFirstDiff(Base.Rows, RiskWallRun(Mode, Seed, *H, false, nullptr, true).Rows);
				if (!D.IsEmpty() && SD.IsEmpty()) SD = FString::Printf(TEXT("%s, seed %d: %s"), FRiskBrain::ModeName(Mode), Seed, *D);
			}
			bSmallLeak &= !RiskFirstDiff(RiskWallRun(Mode, Seed, FRiskHide(), true, nullptr, true).Rows, RiskWallRun(Mode, Seed, Moved, true, nullptr, true).Rows).IsEmpty();
		}
		// Curious, it chooses by its goals; hunting, it has none. (The brain's own memory only: FS47RoswellBrain::GoalIn.)
		bool bCuriousChose = false, bHuntNone = true;
		int32 SmallShows = 0;
		{
			FRiskMap Map;
			Map.Walls.Add({ FVector2D(-40, 6), FVector2D(40, 6), -1, false });
			Map.Points = { { TEXT("crate-west"), FVector(-5, 0, 2), true, false, false }, { TEXT("crate-east"), FVector(5, 0, 3), true, false, false },
				{ TEXT("open-south"), FVector(0, 0, -6), false, false, false }, { TEXT("window"), FVector(-2, 0, 4.5), true, false, true } };
			const FS47RoswellBrain::FWorld W = Map.World();
			for (const ERiskMode Mode : Modes) for (const int32 Seed : Seeds)
			{
				FRiskBrain B; B.Start(Mode, FVector::ZeroVector, 0, Seed);
				if (Mode == ERiskMode::Hunt) { B.SearchFor = 12; B.SearchRadius = 3.5; }
				for (int32 Tick = 0; Tick < 600; ++Tick)
				{
					FRiskIn In; const FVector At = Tick < 20 ? FVector(1.5, 0, 5) : FVector(1.5, 0, 7);
					In.PlayerFeet = At; In.PlayerEye = At + FVector(0, 1.62, 0); In.PlayerForward = FVector(0, 0, 1);
					FS47SmallOne::Tick(B, RiskDt, In, W);
					if (Mode == ERiskMode::Curious) bCuriousChose |= B.GoalNow != S47AlienProfile::EGoal::Num;
					else bHuntNone &= B.GoalNow == S47AlienProfile::EGoal::Num && !B.Showing();
				}
				if (Mode == ERiskMode::Curious) SmallShows += B.Shows;
			}
		}
		Check(SD.IsEmpty() && bSmallLeak && bCuriousChose && bHuntNone, SD.IsEmpty()
			? FString::Printf(TEXT("G2 the small ones' goals read no hidden player: through their owner with their goals on, where the unseen player stands, looks and keeps low, and whether it may be reached, change nothing (curious and hunt, 3 seeds, 600 ticks); control (glass) parts %d; curious they choose by their goals %d (shown %d times in 3 runs), hunting they have none %d"),
				bSmallLeak ? 1 : 0, bCuriousChose ? 1 : 0, SmallShows, bHuntNone ? 1 : 0)
			: FString::Printf(TEXT("G2 the small ones' goals part with where the hidden player is: %s"), *SD));
	}
	{
		// G3 s47.alien.Goals 0 is the old choice: the owners asked with the goals off do exactly what the old path did, tick for tick (the
		// Pale One's search where its chase put it, the Tall One's ring; the small ones' owner is its brain's own step, S1); NextGoal is
		// never asked. With the goals on, the same visits part from that (the goals do something).
		FString Bad;
		bool bOnParts = true, bOffGoalIsChase = true;
		{
			const S47AlienProfile::FGoalsHold GoalsOff(false);
			const FVector West(-10, 0, 20);
			S47AlienProfile::FAnchor Truck; Truck.At = FVector(6, 0, 16);
			const FRiskGoalRun POff = RiskGoalPale(West, false, true), POld = RiskGoalPale(West, false, false);
			FString D = RiskGoalFirstDiff(POff.Rows, POld.Rows);
			if (!D.IsEmpty()) Bad = FString::Printf(TEXT("the Pale One: %s"), *D);
			if (POff.First.Goal != S47AlienProfile::EGoal::Num && Bad.IsEmpty()) Bad = TEXT("the Pale One chose a goal with the goals off");
			for (const bool bTruck : { false, true })
			{
				const FRiskGoalRun TOff = RiskGoalTall(West, false, true, bTruck ? &Truck : nullptr), TOld = RiskGoalTall(West, false, false, bTruck ? &Truck : nullptr);
				D = RiskGoalFirstDiff(TOff.Rows, TOld.Rows);
				if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("the Tall One: %s"), *D);
				bOffGoalIsChase &= TOff.bGoalIsChase && !TOff.bEverHolds;
			}
			for (const ERiskMode Mode : Modes) for (const int32 Seed : Seeds)
			{
				D = RiskFirstDiff(RiskWallRun(Mode, Seed, FRiskHide(), false).Rows, RiskWallRun(Mode, Seed, FRiskHide(), false, nullptr, true).Rows);
				if (!D.IsEmpty() && Bad.IsEmpty()) Bad = FString::Printf(TEXT("the small ones, %s, seed %d: %s"), FRiskBrain::ModeName(Mode), Seed, *D);
			}
			bOffGoalIsChase &= !S47AlienProfile::GoalsOn();
		}
		{
			const S47AlienProfile::FGoalsHold GoalsOn(true);
			const FVector West(-10, 0, 20);
			bOnParts &= !RiskGoalFirstDiff(RiskGoalPale(West, false, true).Rows, RiskGoalPale(West, false, false).Rows).IsEmpty();
			bOnParts &= !RiskGoalFirstDiff(RiskGoalTall(West, false, true, nullptr).Rows, RiskGoalTall(West, false, false, nullptr).Rows).IsEmpty();
		}
		Check(Bad.IsEmpty() && bOffGoalIsChase && bOnParts, Bad.IsEmpty()
			? FString::Printf(TEXT("G3 s47.alien.Goals 0 is the old choice: the Pale One's and the Tall One's owners, and the small ones', do what the old path did, tick for tick (the Tall One's legs its chase's own %d); with the goals on the same visits part %d"), bOffGoalIsChase ? 1 : 0, bOnParts ? 1 : 0)
			: FString::Printf(TEXT("G3 with s47.alien.Goals 0 an owner parts from the old path: %s"), *Bad));
	}
	{
		// G4 a small one's Show is a glimpse (FS47SmallOne::MayShow): only in the town peek's glimpse hours where the player is (its very rule,
		// S47TownPeek::GlimpseHour: the town peek's gate says Tier exactly where it says no, every quarter hour, three nights, in and out of
		// the county), in a live night; once a night at a place, shared both ways with the town peek (a show takes the town's night through
		// FS47IndoorDread::NoteTownGlimpse and its gate then says Shown; a town peek tonight keeps them from showing). Not granted, a small one
		// through its owner never stands up, its goals on; it observes.
		bool bSameRule = true;
		for (const int32 Night : { 2, 6, 25 }) for (const bool bAway : { false, true }) for (int32 Q = 0; Q < 96; ++Q)
		{
			S47TownPeek::FGate G; G.Seed = 47; G.Night = Night; G.Hour = Q * .25; G.bAtPlace = true; G.bAwayOutdoors = bAway; G.NearFor = 60;
			const bool bTier = S47TownPeek::Gate(G, true) == S47TownPeek::EWhy::Tier;
			bSameRule &= bTier == !S47TownPeek::GlimpseHour(G.Hour, Night, bAway) && FS47SmallOne::MayShow(true, G.Hour, Night, bAway, 0) == !bTier;
		}
		// (one of the town peek's own nights, as its self-test finds one: 00:30 in town is its glimpse there)
		int32 N = S47TownPeek::FromNight; while (!S47TownPeek::Tonight(47, N, S47TownPeek::TonightShare) && N < 400) ++N;
		const bool bHours = N < 400 && !FS47SmallOne::MayShow(true, 12., N, false, 0) && !FS47SmallOne::MayShow(true, 18., N, true, 0) && FS47SmallOne::MayShow(true, 19.5, N, true, 0)
			&& FS47SmallOne::MayShow(true, .5, N, false, 0) && !FS47SmallOne::MayShow(false, .5, N, false, 0);
		const bool bOnce = !FS47SmallOne::MayShow(true, .5, N, false, N) && FS47SmallOne::MayShow(true, .5, N, false, N - 1);
		// Shared with the town peek, both ways.
		FS47IndoorDread Dread(nullptr);
		S47TownPeek::FGate After; After.Seed = 47; After.Night = N; After.Hour = .5; After.bAtPlace = true; After.NearFor = 60;
		After.ShownNight = Dread.TownPeekNightOf();
		const bool bFresh = Dread.TownPeekNightOf() == 0 && FS47SmallOne::MayShow(true, .5, N, false, Dread.TownPeekNightOf()) && S47TownPeek::Gate(After, true) == S47TownPeek::EWhy::Go;
		Dread.NoteTownGlimpse(N);
		After.ShownNight = Dread.TownPeekNightOf();
		const bool bShowTakes = bFresh && Dread.TownPeekNightOf() == N && S47TownPeek::Gate(After, true) == S47TownPeek::EWhy::Shown;
		Dread.NoteTownGlimpse(N - 1); // (an older night never takes it back)
		const bool bPeekTakes = Dread.TownPeekNightOf() == N && !FS47SmallOne::MayShow(true, .5, N, false, Dread.TownPeekNightOf()) && FS47SmallOne::MayShow(true, .5, N + 1, false, Dread.TownPeekNightOf());
		// Not granted: through its owner, its goals on, it never shows (three seeds, 600 ticks).
		int32 NotGranted = 0;
		{
			const S47AlienProfile::FGoalsHold GoalsOn(true);
			FRiskMap Map;
			Map.Walls.Add({ FVector2D(-40, 6), FVector2D(40, 6), -1, false });
			Map.Points = { { TEXT("crate-west"), FVector(-5, 0, 2), true, false, false }, { TEXT("crate-east"), FVector(5, 0, 3), true, false, false },
				{ TEXT("open-south"), FVector(0, 0, -6), false, false, false }, { TEXT("window"), FVector(-2, 0, 4.5), true, false, true } };
			const FS47RoswellBrain::FWorld W = Map.World();
			for (const int32 Seed : Seeds)
			{
				FRiskBrain B; B.Start(ERiskMode::Curious, FVector::ZeroVector, 0, Seed); B.bMayShow = false;
				for (int32 Tick = 0; Tick < 600; ++Tick)
				{
					FRiskIn In; const FVector At = Tick < 20 ? FVector(1.5, 0, 5) : FVector(1.5, 0, 7);
					In.PlayerFeet = At; In.PlayerEye = At + FVector(0, 1.62, 0); In.PlayerForward = FVector(0, 0, 1);
					FS47SmallOne::Tick(B, RiskDt, In, W);
					NotGranted += B.Showing() ? 1 : 0;
				}
				NotGranted += B.Shows;
			}
		}
		Check(bSameRule && bHours && bOnce && bShowTakes && bPeekTakes && NotGranted == 0,
			FString::Printf(TEXT("G4 a small one's Show is a glimpse: the town peek's glimpse hours exactly %d (not at noon, not at 18 out in the county, yes at 19:30 there and at 00:30 in town %d), a live night; once a night at a place %d, shared with the town peek both ways (a show takes the town's night and its gate says shown %d; a town peek tonight keeps them from showing, tomorrow not %d); not granted, it never stands up (%d)"),
				bSameRule ? 1 : 0, bHours ? 1 : 0, bOnce ? 1 : 0, bShowTakes ? 1 : 0, bPeekTakes ? 1 : 0, NotGranted));
	}
	{
		// G5 the review's fixes. (a) The Tall One holds outside the truck's hull, off the face nearest where it lost the player, along the
		// truck's own axes (a pickup and the Jeep, two headings, lost behind, beside and ahead), never inside it. (b) Held by a lamp or the
		// lure as it holds, it lets the hold go and, let go, chooses again and holds. (c) A small one's show spends the night only when seen:
		// a reused or restored body carries no show over (Start clears it), and granted, drawn and never looked at, its shows spend nothing.
		using namespace S47AlienProfile;
		const FCard& TallC = Card(S47AlienAI::EKind::Tall);
		bool bOutside = true, bNearFace = true;
		FString HullNote;
		for (const double Half : { 2.75, 2.12 }) for (const FVector& Fwd : { FVector(0, 0, 1), FVector(1, 0, 0) }) for (const FVector& Off : { FVector(0, 0, -6), FVector(-3, 0, .5), FVector(.4, 0, 5) })
		{
			FGoalIn In; In.SeenAge = 2; In.bHasAnchor = true; In.Anchor = FVector(6, 0, 16); In.AnchorFwd = Fwd; In.AnchorHalfLength = Half; In.AnchorHalfWidth = Half > 2.5 ? 1.05 : 1.02;
			// (Off in the truck's own frame: along it, then across)
			const FVector Side(Fwd.Z, 0, -Fwd.X);
			In.SeenAt = In.Anchor + Fwd * Off.Z + Side * Off.X;
			const FGoalDo D = NextGoal(TallC, In);
			const FVector Rel = D.Where - In.Anchor;
			const double L = FVector::DotProduct(Rel, Fwd), W = FVector::DotProduct(Rel, Side);
			const bool bOut = FMath::Abs(L) >= In.AnchorHalfLength + TallC.Pursuit.HoldClearM - 1e-6 || FMath::Abs(W) >= In.AnchorHalfWidth + TallC.Pursuit.HoldClearM - 1e-6;
			const bool bEnd = FMath::Abs(Off.Z) - In.AnchorHalfLength >= FMath::Abs(Off.X) - In.AnchorHalfWidth;
			const bool bFace = D.Goal == EGoal::Hold && (bEnd ? FMath::Sign(L) == FMath::Sign(Off.Z) && FMath::Abs(L) > In.AnchorHalfLength : FMath::Sign(W) == FMath::Sign(Off.X) && FMath::Abs(W) > In.AnchorHalfWidth);
			bOutside &= bOut; bNearFace &= bFace;
			if ((!bOut || !bFace) && HullNote.IsEmpty()) HullNote = FString::Printf(TEXT(" (half length %.2f, lost at %.1f %.1f in its frame: held at %.2f %.2f)"), Half, Off.X, Off.Z, W, L);
		}
		// (b) the hold, let go by a lamp, taken up again
		bool bResume = false;
		{
			const FGoalsHold GoalsOn(true);
			FS47TallOne T; T.BeginVisit(false);
			FS47FieldChase C; C.Reset(2, FVector(0, 0, 9));
			const FVector Lost(3, 0, 14);
			C.Spot(Lost, true);
			const FS47TallOne::FKnow Saw = FS47TallOne::Know(FS47FieldChase::Observe(true, Lost, {}, FS47FieldChase::EBy::Sight), FVector::ZeroVector);
			T.Pursue(RiskDt, Saw, C, FVector::ZeroVector, nullptr, 0, true);   // seen: it presses (and keeps the sighting)
			C.Step(RiskDt, FS47Observed(), Lost);                               // at the place, nobody: its search
			const FS47TallOne::FKnow None;
			const FVector Body(1, 0, 12);
			const bool bHeld0 = T.Pursue(RiskDt, None, C, Body, nullptr, .6, true).bHolds;
			const bool bLamp = !T.Pursue(RiskDt, None, C, Body, nullptr, .6, false).bHolds;
			const FS47TallOne::FLegs Again = T.Pursue(RiskDt, None, C, Body, nullptr, .6, true);
			bResume = C.Phase() == FS47FieldChase::EPhase::Search && bHeld0 && bLamp && Again.bHolds && RiskFlat(Again.Goal, Lost) < .01;
		}
		// (c) the show and the slot
		bool bReuse = true, bUnseen = true;
		int32 Shown = 0;
		{
			FRiskBrain Used; Used.bShowSeen = true; Used.SeenShows = 1; Used.Shows = 2;
			Used.Start(ERiskMode::Curious, FVector::ZeroVector, 0, 47);
			bReuse &= !Used.TakeSeenShow() && Used.SeenShows == 0 && Used.Shows == 0;
			FRiskBrain Taken; Taken.bShowSeen = true;
			bReuse &= Taken.TakeSeenShow() && !Taken.TakeSeenShow();
			const FGoalsHold GoalsOn(true);
			FRiskMap Map;
			Map.Walls.Add({ FVector2D(-40, 6), FVector2D(40, 6), -1, false });
			Map.Points = { { TEXT("crate-west"), FVector(-5, 0, 2), true, false, false }, { TEXT("crate-east"), FVector(5, 0, 3), true, false, false },
				{ TEXT("open-south"), FVector(0, 0, -6), false, false, false }, { TEXT("window"), FVector(-2, 0, 4.5), true, false, true } };
			const FS47RoswellBrain::FWorld W = Map.World();
			for (const int32 Seed : Seeds)
			{
				// Granted and drawn, the player behind the wall with their back to it: never looked at, so nothing is spent.
				FRiskBrain B; B.Start(ERiskMode::Curious, FVector::ZeroVector, 0, Seed);
				for (int32 Tick = 0; Tick < 600; ++Tick)
				{
					FRiskIn In; const FVector At = Tick < 20 ? FVector(1.5, 0, 5) : FVector(1.5, 0, 7);
					In.PlayerFeet = At; In.PlayerEye = At + FVector(0, 1.62, 0); In.PlayerForward = FVector(0, 0, 1);
					B.bMayShow = true; B.bDrawn = true;
					FS47SmallOne::Tick(B, RiskDt, In, W);
					bUnseen &= !B.TakeSeenShow() && !B.bPlayerSeesMe;
				}
				Shown += B.Shows; bUnseen &= B.SeenShows == 0;
				// The same slot, reused for the next body: nothing of the last one's show.
				B.Start(ERiskMode::Curious, FVector(2, 0, 0), 0, Seed + 1);
				bReuse &= !B.TakeSeenShow() && B.Shows == 0 && B.SeenShows == 0;
			}
		}
		Check(bOutside && bNearFace && bResume && bReuse && bUnseen, FString::Printf(TEXT("G5 the Tall One holds outside the truck's hull %d, off the face nearest where it lost the player %d%s; let go by a lamp, it holds again %d; a small one's show spends the night only when seen: a reused body carries none %d, unseen shows spend nothing %d (%d shown, never looked at)"),
			bOutside ? 1 : 0, bNearFace ? 1 : 0, *HullNote, bResume ? 1 : 0, bReuse ? 1 : 0, bUnseen ? 1 : 0, Shown));
	}
	return bOk;
}
