#include "S47AlienAIRisk.h"
#include "S47RoswellBrain.h"
#include "S47AlienAI.h"
#include "S47FieldChase.h"
#include "S47Noise.h"
#include "S47Sneak.h"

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

	// ---------------- 1: a hidden player (a wall, the player behind it, a can landing on the near side) ----------------
	struct FRiskHide
	{
		FVector Feet = FVector(1.5, 0, 7), Eye = FVector(1.5, 1.62, 7), Forward = FVector(1, 0, 0);
		double Quiet = 0;
		bool bCanContact = true;
	};
	struct FRiskWallRun { TArray<FRiskRow> Rows; bool bKnew = false, bBlind = true, bHeardCan = false; };
	// One second in plain view on the near side of the wall, then gone behind it (H), still and silent; at two seconds a can lands on
	// the near side, a metre and a half from where the hidden player may stand. bLeak (the control): the wall is glass and a sound
	// comes from where the player is.
	FRiskWallRun RiskWallRun(ERiskMode Mode, int32 Seed, const FRiskHide& H, bool bLeak)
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
			B.Tick(RiskDt, In, W);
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
		bool bBlind = true, bBegan = false, bHidAcross = false;
		double Nearest = 1e9, CrossX = 1e9;
		int32 Crossings = 0, GaveUps = 0;
	};
	FVector RiskMirror(const FVector& P, bool bBack) { return bBack ? FVector(P.X, P.Y, 10. - P.Z) : P; }

	// A hunt: the player stands in the other room, seen through the open main door, for a second. The door shuts, and the player goes
	// off low and quiet (1.2 m/s, crouched: heard to 3.6 m) to the west (Side -1) or the east (1), ending behind that side's wall.
	// Defer over 1: the route search is granted only every Defer-th tick (a shared budget), which is not a shut way.
	FRiskRouteRun RiskHuntRun(bool bBack, int32 Seed, double Side, int32 Defer, bool bLeak)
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
			B.Tick(RiskDt, In, W);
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

	// ---------------- the shared brain (S47AlienAI), as its owner feeds it ----------------
	struct FRiskAiRow { S47AlienAI::EState State = S47AlienAI::EState::Lurk; double Heading = 0, Pace = 0, Low = 0, Shown = 1; bool bRun = false; FVector2D At = FVector2D::ZeroVector; };
	// Four seconds in plain view twelve metres off (lamp on, not stared at), then sixteen with nothing between them to see by: the
	// player at Hidden, looking along Gaze (radians). bLeak (the control): it can see the player all along.
	TArray<FRiskAiRow> RiskAiRun(S47AlienAI::EKind K, int32 Night, const FVector2D& Hidden, double Gaze, S47AlienAI::EUse Use, bool bLeak)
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
			const FIntent I = Think(B, K, Observed(Mem, K, S, At, Player, Yaw, Use), Use, Dt);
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
	FRiskChase RiskChaseRun(int32 Who, const FVector& HiddenEnd)
	{
		FS47FieldChase C; C.Reset(Who, FVector(0, 0, 10));
		C.Spot(FVector(0, 0, 10), true);
		FVector Body = FVector::ZeroVector;
		FRiskChase Out;
		bool bSearched = false, bLost = false;
		for (int32 T = 0; T < 2400; ++T)
		{
			const FVector Feet = FMath::Lerp(FVector(0, 0, 10), HiddenEnd, FMath::Min(1., T / 400.));
			const FS47FieldChase::ECue Cue = C.Step(RiskDt, false, TOptional<FVector>(), FS47FieldChase::EBy::Sound, Feet, Body);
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
	return bOk;
}
