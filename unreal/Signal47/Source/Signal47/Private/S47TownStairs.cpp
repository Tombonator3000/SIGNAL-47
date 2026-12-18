#include "S47TownStairs.h"

#include "S47GroundEdits.h"
#include "S47Legs.h"
#include "S47Props.h"
#include "S47TownLots.h"
#include "S47TownMap.h"
#include "S47TownSites.h"
#include "S47Web.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownStairs, Log, All);

namespace S47TownStairsLocal
{
	constexpr uint32 Concrete = 0x9b978d, RailMetal = 0x3d3934;
	constexpr double RailFrom = 0.5;      // both sides railed when the stair rises this much or more
	constexpr double RailHigh = 0.92;     // the handrail over the walking line

	FVector2D Perp(const FVector2D& U) { return FVector2D(-U.Y, U.X); }

	/** One stair, solved and placed: from its low end Low along Dir. */
	struct FLaid
	{
		FString Id;
		S47TownStairs::FSolve S;
		FVector2D Low = FVector2D::ZeroVector, Dir = FVector2D(1, 0);
		double LowY = 0;
		uint32 Hex = Concrete;
		bool bRails = false;
		double Y(double T) const { return LowY + S47TownStairs::HeightAt(S, T); }
		FVector2D At(double T, double Side = 0) const { return Low + Dir * T + Perp(Dir) * Side; }
	};

	void DrawStair(S47TownLots::Draw::FKit& K, const FS47TownPlan& Plan, const FLaid& L)
	{
		using namespace S47TownLots;
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(L.Dir.Y, L.Dir.X));
		const double W = L.S.Width, Half = W * 0.5;
		const auto Foot = [&](double T0, double T1)
		{
			double G = TNumericLimits<double>::Max();
			for (const double T : { T0, T1 }) for (const double Sd : { -Half, 0.0, Half }) { const FVector2D P = L.At(T, Sd); G = FMath::Min(G, Plan.GroundY(P.X, P.Y)); }
			return G - 0.15;
		};
		const auto Solid = [&](double T0, double T1, double Top)
		{
			const double Bottom = FMath::Min(Foot(T0, T1), Top - 0.12);
			const FVector2D M = L.At((T0 + T1) * 0.5);
			Draw::Box(K, L.Hex, FVector(M.X, (Top + Bottom) * 0.5, M.Y), FVector(T1 - T0 + 0.005, W, Top - Bottom), Yaw);
		};
		if (L.S.Risers == 0)
		{
			// a sloped walk: one slab from end to end
			const double Pitch = FMath::RadiansToDegrees(FMath::Atan2(L.S.Rise, L.S.Run));
			const FVector2D M = L.At(L.S.Run * 0.5);
			Draw::Box(K, L.Hex, FVector(M.X, L.LowY + L.S.Rise * 0.5 - 0.1, M.Y), FVector(FMath::Sqrt(L.S.Run * L.S.Run + L.S.Rise * L.S.Rise), W, 0.2), Yaw, Pitch);
		}
		else
		{
			double T = 0;
			int32 Done = 0;
			for (int32 F = 0; F < L.S.Flights(); ++F)
			{
				const int32 N = L.S.FlightRisers(F);
				for (int32 J = 0; J < N; ++J, ++Done) { Solid(T, T + L.S.Going, L.LowY + (Done + 1) * L.S.Riser); T += L.S.Going; }
				if (F < L.S.Landings) { Solid(T, T + L.S.LandingLen, L.LowY + Done * L.S.Riser); T += L.S.LandingLen; }
			}
		}
		if (!L.bRails) return;
		TArray<double> Ts;
		S47TownStairs::Breaks(L.S, Ts);
		TArray<double> Posts;
		for (int32 I = 0; I + 1 < Ts.Num(); ++I)
		{
			const int32 Div = FMath::Max(1, FMath::CeilToInt((Ts[I + 1] - Ts[I]) / S47TownMap::STRIP));
			for (int32 J = 0; J < Div; ++J) Posts.Add(FMath::Lerp(Ts[I], Ts[I + 1], double(J) / Div));
		}
		Posts.Add(L.S.Run);
		for (const double Side : { -1.0, 1.0 })
		{
			const double Off = Side * (Half - 0.05);
			for (int32 I = 0; I < Posts.Num(); ++I)
			{
				const FVector2D P = L.At(Posts[I], Off);
				const double Y = L.Y(Posts[I]);
				Draw::Box(K, RailMetal, FVector(P.X, Y + RailHigh * 0.5, P.Y), FVector(0.05, 0.05, RailHigh + 0.04), 0);
				if (I + 1 < Posts.Num())
				{
					const FVector2D Q = L.At(Posts[I + 1], Off);
					const double Yq = L.Y(Posts[I + 1]);
					Draw::Bar(K, RailMetal, FVector(P.X, Y + RailHigh, P.Y), FVector(Q.X, Yq + RailHigh, Q.Y), 0.045);
					Draw::Bar(K, RailMetal, FVector(P.X, Y + RailHigh * 0.5, P.Y), FVector(Q.X, Yq + RailHigh * 0.5, Q.Y), 0.03);
				}
			}
		}
	}
}

// ---------------------------------------------------------------- the maths

int32 S47TownStairs::FSolve::FlightRisers(int32 K) const
{
	if (Risers <= 0) return 0;
	const int32 Per = S47TownMap::STEPS_PER_FLIGHT;
	return K < Landings ? Per : Risers - Per * Landings;
}

S47TownStairs::FSolve S47TownStairs::Solve(double YFrom, double YTo, double Run, double Width)
{
	FSolve S;
	S.Rise = FMath::Abs(YTo - YFrom); S.Run = Run; S.Width = Width;
	S.LandingLen = FMath::Max(1.2, Width);
	if (!(Run > 0.3)) { S.PitchDeg = 90; S.Why = FString::Printf(TEXT("the ends are %.2f m apart (at least 0.3 m)"), Run); return S; }
	if (S.Rise < S47TownMap::STEP_RISE * 0.5)
	{
		S.PitchDeg = FMath::RadiansToDegrees(FMath::Atan2(S.Rise, Run));
		S.bOk = S.PitchDeg <= S47TownMap::MAX_STAIR_DEG + 1e-9;
		return S;
	}
	S.Risers = FMath::CeilToInt(S.Rise / S47TownMap::STEP_RISE - 1e-9);
	S.Riser = S.Rise / S.Risers;
	S.Landings = (S.Risers - 1) / S47TownMap::STEPS_PER_FLIGHT;
	S.Going = (Run - S.Landings * S.LandingLen) / S.Risers;
	S.PitchDeg = S.Going > 1e-6 ? FMath::RadiansToDegrees(FMath::Atan2(S.Riser, S.Going)) : 90.0;
	S.bOk = S.PitchDeg <= S47TownMap::MAX_STAIR_DEG + 1e-9;
	if (!S.bOk)
		S.Why = FString::Printf(TEXT("pitch %.1f deg is over %.0f: %.2f m of rise over %.2f m, %d risers of %.0f mm, going %.0f mm, %d landing(s) of %.2f m; needs at least %.2f m of run"),
			S.PitchDeg, S47TownMap::MAX_STAIR_DEG, S.Rise, Run, S.Risers, S.Riser * 1000, S.Going * 1000, S.Landings, S.LandingLen,
			S.Landings * S.LandingLen + S.Risers * S.Riser / FMath::Tan(FMath::DegreesToRadians(S47TownMap::MAX_STAIR_DEG)));
	return S;
}

double S47TownStairs::HeightAt(const FSolve& S, double T)
{
	if (S.Run <= 0) return 0;
	T = FMath::Clamp(T, 0.0, S.Run);
	if (S.Risers <= 0 || S.Going <= 1e-9) return S.Rise * T / S.Run;
	double Pos = 0, H = 0;
	for (int32 F = 0; F < S.Flights(); ++F)
	{
		const int32 N = S.FlightRisers(F);
		const double Len = N * S.Going;
		if (T <= Pos + Len) return H + (T - Pos) * S.Riser / S.Going;
		Pos += Len; H += N * S.Riser;
		if (F < S.Landings)
		{
			if (T <= Pos + S.LandingLen) return H;
			Pos += S.LandingLen;
		}
	}
	return S.Rise;
}

void S47TownStairs::Breaks(const FSolve& S, TArray<double>& Out)
{
	Out.Reset();
	Out.Add(0);
	if (S.Risers > 0 && S.Going > 1e-9)
	{
		double Pos = 0;
		for (int32 F = 0; F < S.Landings; ++F)
		{
			Pos += S.FlightRisers(F) * S.Going; Out.Add(Pos);
			Pos += S.LandingLen; Out.Add(Pos);
		}
	}
	if (S.Run - Out.Last() > 1e-6) Out.Add(S.Run);
}

double S47TownStairs::EndY(const FS47TownPlan& Plan, const FString& On, const FVector2D& At, bool& bKnown)
{
	bKnown = true;
	if (On.IsEmpty()) return Plan.GroundY(At.X, At.Y);
	if (Plan.HasLevel(On)) return Plan.LevelY(On);
	if (Plan.FindRoad(On))
	{
		const FS47TownPlan::FNear N = Plan.RoadNearest(On, At.X, At.Y);
		const double Y = Plan.RoadY(On, N.S);
		if (!FMath::IsNaN(Y)) return Y;
	}
	bKnown = false;
	return Plan.GroundY(At.X, At.Y);
}

void S47TownStairs::RampCells(const FVector2D& Low, const FVector2D& Dir, double Width, double Length, TFunctionRef<double(double)> Height, const TArray<double>& BreakTs, TArray<FCell>& Out)
{
	using namespace S47TownStairsLocal;
	if (Length <= 1e-6 || Width <= 1e-6) return;
	const FVector2D P = Perp(Dir) * (Width * 0.5);
	const bool bZ = FMath::Abs(Dir.Y) > FMath::Abs(Dir.X);
	const double Minor = FMath::Min(FMath::Abs(Dir.X), FMath::Abs(Dir.Y));
	if (Minor < 0.02)
	{
		// square to x or z: a cell for each piece between the breaks, exact
		TArray<double> Ts = BreakTs;
		Ts.Add(0); Ts.Add(Length);
		Ts.Sort();
		const double Comp = bZ ? Dir.Y : Dir.X;
		for (int32 I = 0; I + 1 < Ts.Num(); ++I)
		{
			const double Ta = FMath::Clamp(Ts[I], 0.0, Length), Tb = FMath::Clamp(Ts[I + 1], 0.0, Length);
			if (Tb - Ta < 1e-6) continue;
			FCell C;
			C.Box = FBox2D(ForceInit);
			for (const FVector2D& Q : { Low + Dir * Ta + P, Low + Dir * Ta - P, Low + Dir * Tb + P, Low + Dir * Tb - P }) C.Box += Q;
			const double Ya = Height(Ta), Yb = Height(Tb);
			C.Y0 = Comp > 0 ? Ya : Yb; C.Y1 = Comp > 0 ? Yb : Ya; C.bAxisZ = bZ;
			Out.Add(C);
		}
		return;
	}
	// turned: a grid of small cells over it, each sloped along the main axis with the true heights at its two ends
	FBox2D Bd(ForceInit);
	for (const FVector2D& Q : { Low + P, Low - P, Low + Dir * Length + P, Low + Dir * Length - P }) Bd += Q;
	const FVector2D Ext = Bd.GetSize();
	double Dom = 0.5, Min = 0.3;
	const double ExtDom = bZ ? Ext.Y : Ext.X, ExtMin = bZ ? Ext.X : Ext.Y;
	while (FMath::CeilToDouble(ExtDom / Dom) * FMath::CeilToDouble(ExtMin / Min) > 600) { Dom *= 1.5; Min *= 1.5; }
	const int32 Nd = FMath::Max(1, FMath::CeilToInt(ExtDom / Dom)), Nm = FMath::Max(1, FMath::CeilToInt(ExtMin / Min));
	const FVector2D AxD = bZ ? FVector2D(0, 1) : FVector2D(1, 0), AxM = bZ ? FVector2D(1, 0) : FVector2D(0, 1);
	const FVector2D Origin = Bd.Min;
	const FVector2D PerpU = Perp(Dir);
	for (int32 I = 0; I < Nd; ++I) for (int32 J = 0; J < Nm; ++J)
	{
		const FVector2D C = Origin + AxD * ((I + 0.5) * Dom) + AxM * ((J + 0.5) * Min);
		const double T = FVector2D::DotProduct(C - Low, Dir), S = FVector2D::DotProduct(C - Low, PerpU);
		if (T < 0 || T > Length || FMath::Abs(S) > Width * 0.5) continue;
		const FVector2D Lo = C - AxD * (Dom * 0.5), Hi = C + AxD * (Dom * 0.5);
		FCell Cell;
		Cell.Box = FBox2D(Lo - AxM * (Min * 0.5), Hi + AxM * (Min * 0.5));
		Cell.Y0 = Height(FMath::Clamp(FVector2D::DotProduct(Lo - Low, Dir), 0.0, Length));
		Cell.Y1 = Height(FMath::Clamp(FVector2D::DotProduct(Hi - Low, Dir), 0.0, Length));
		Cell.bAxisZ = bZ;
		Out.Add(Cell);
	}
}

double S47TownStairs::CellY(const FCell& C, double X, double Z)
{
	const double K = C.bAxisZ ? (Z - C.Box.Min.Y) / FMath::Max(C.Box.Max.Y - C.Box.Min.Y, 1e-6) : (X - C.Box.Min.X) / FMath::Max(C.Box.Max.X - C.Box.Min.X, 1e-6);
	return C.Y0 + (C.Y1 - C.Y0) * K;
}

// ---------------------------------------------------------------- the tool

bool S47TownStairs::Run(FS47TownPlan& Plan, AS47Web* Web)
{
	using namespace S47TownStairsLocal;
	bool bOk = true;
	const FString& Place = Plan.Map.Place;
	TArray<FLaid> Laid;
	TArray<FS47PlanFloor> Floors;
	for (const FS47MapStair& M : Plan.Map.Stairs)
	{
		double W = M.Width;
		if (W < S47TownMap::MIN_STAIR_W - 1e-9 || W > S47TownMap::MAX_STAIR_W + 1e-9)
		{
			Plan.Fail(M.Id, FString::Printf(TEXT("width %.2f m is outside %.1f..%.1f m; laid at the nearest"), W, S47TownMap::MIN_STAIR_W, S47TownMap::MAX_STAIR_W));
			bOk = false;
			W = FMath::Clamp(W, S47TownMap::MIN_STAIR_W, S47TownMap::MAX_STAIR_W);
		}
		bool bFrom = true, bTo = true;
		const double Y0 = EndY(Plan, M.FromOn, M.From, bFrom), Y1 = EndY(Plan, M.ToOn, M.To, bTo);
		if (!bFrom) { Plan.Fail(M.Id, FString::Printf(TEXT("from_on \"%s\" is no road, lot or terrace of the map; the ground taken"), *M.FromOn)); bOk = false; }
		if (!bTo) { Plan.Fail(M.Id, FString::Printf(TEXT("to_on \"%s\" is no road, lot or terrace of the map; the ground taken"), *M.ToOn)); bOk = false; }
		const double Run = FVector2D::Distance(M.From, M.To);
		const FSolve S = Solve(Y0, Y1, Run, W);
		if (!S.bOk)
		{
			Plan.Fail(M.Id, S.Why);   // "S47 TOWNMAP FAIL: <place> <id> pitch ... deg is over 40 ..."
			bOk = false;
			if (S.Run <= 0.3 || (S.Risers > 0 && S.Going < 0.05)) continue;   // nothing that can be laid
		}
		FLaid L; L.Id = M.Id; L.S = S;
		const bool bUp = Y1 >= Y0;
		L.Low = bUp ? M.From : M.To; L.LowY = FMath::Min(Y0, Y1);
		L.Dir = ((bUp ? M.To : M.From) - L.Low) / Run;
		L.bRails = S.Rise >= RailFrom;
		const FString& Level = Plan.Map.Terraces.ContainsByPredicate([&M](const FS47MapTerrace& T) { return T.Id == M.ToOn; }) ? M.ToOn : M.FromOn;
		const FS47MapTerrace* Tr = Plan.FindTerrace(Level);
		L.Hex = Tr ? S47TownLots::Draw::StyleColour(Plan, TEXT("walls"), Tr->Wall, TEXT("colour"), 0xa47e5c) : Concrete;

		// walk data: the flights and landings as floors
		TArray<double> Br;
		Breaks(S, Br);
		TArray<FCell> Cells;
		RampCells(L.Low, L.Dir, W, Run, [&L](double T) { return L.Y(T); }, Br, Cells);
		for (const FCell& C : Cells)
		{
			FS47PlanFloor F; F.Id = Plan.WalkId(M.Id); F.Owner = M.Id; F.Axis = C.bAxisZ ? TEXT("z") : TEXT("x");
			F.MinX = C.Box.Min.X; F.MaxX = C.Box.Max.X; F.MinZ = C.Box.Min.Y; F.MaxZ = C.Box.Max.Y; F.Y0 = C.Y0; F.Y1 = C.Y1;
			Plan.AddFloor(F); Floors.Add(F);
		}
		// one zone round it
		{
			FBox2D Z(ForceInit);
			for (const double T : { 0.0, Run }) for (const double Sd : { -W * 0.5, W * 0.5 }) Z += L.At(T, Sd);
			Z = Z.ExpandBy(0.6);
			FS47PlanBox B; B.Id = Plan.WalkId(M.Id); B.Owner = M.Id; B.MinX = Z.Min.X; B.MaxX = Z.Max.X; B.MinZ = Z.Min.Y; B.MaxZ = Z.Max.Y;
			Plan.AddZone(B);
		}
		// the rails hold every height along both sides; the ends stay open
		if (L.bRails)
			for (const double Side : { -1.0, 1.0 })
			{
				TArray<FBox2D> Pieces;
				const double Off = Side * (W * 0.5 + 0.12);
				S47TownLots::EdgeStrips(L.At(0, Off), L.At(Run, Off), 0.24, Pieces);
				for (const FBox2D& Pc : Pieces)
				{
					FS47PlanBox B; B.Id = Plan.WalkId(M.Id); B.Owner = M.Id; B.MinX = Pc.Min.X; B.MaxX = Pc.Max.X; B.MinZ = Pc.Min.Y; B.MaxZ = Pc.Max.Y;
					Plan.AddCollider(B);
				}
			}
		// where it stands high over the ground, a place to crouch beside it, in its shadow (the building rule's hiding places)
		{
			double Best = 0, BestT = 0;
			for (double T = 0; T <= Run + 1e-9; T += 0.5) { const FVector2D P = L.At(T); const double Over = L.Y(T) - Plan.GroundY(P.X, P.Y); if (Over > Best) { Best = Over; BestT = T; } }
			if (Best >= 1.3)
			{
				const FVector2D P = L.At(BestT, -(W * 0.5 + 0.6));
				FS47PlanHide H; H.Id = Plan.WalkId(M.Id); H.Owner = M.Id; H.Kind = TEXT("under_stair"); H.Pos = FVector(P.X, Plan.GroundY(P.X, P.Y), P.Y);
				Plan.AddHide(H);
			}
		}
		Plan.AddLink({ M.FromOn.IsEmpty() ? FString(TEXT("ground")) : M.FromOn, M.ToOn.IsEmpty() ? FString(TEXT("ground")) : M.ToOn, M.Id });
		Laid.Add(L);
	}

	const FString Tag = FString::Printf(TEXT("tm:%s:stairs"), *Place);
	if (Web)
	{
		const FVector O = S47Legs::ORIGINS(Plan.Map.Area);
		AS47Props::RemoveFloors(Tag);
		for (const FS47PlanFloor& F : Floors) AS47Props::AddFloor(O.X + F.MinX, O.X + F.MaxX, O.Z + F.MinZ, O.Z + F.MaxZ, O.Y + F.Y0, O.Y + F.Y1, F.Axis, true, Tag);
		// Bare ground under and a metre round each stair, rails included (no desert plant through a flight)
		{
			TArray<S47GroundEdits::FRect> Bare;
			for (const FLaid& L : Laid)
			{
				const double Run = L.S.Run;
				const FVector2D M = L.At(Run * 0.5);
				S47GroundEdits::FRect R;
				R.X = M.X; R.Z = M.Y; R.HalfX = Run * 0.5 + 1.0; R.HalfZ = L.S.Width * 0.5 + 1.0;
				R.Yaw = FMath::RadiansToDegrees(FMath::Atan2(L.Dir.Y, L.Dir.X));
				Bare.Add(R);
			}
			S47GroundEdits::SetBare(FString::Printf(TEXT("tm:%s:stairs:bare"), *Place), Bare);   // (a place built again replaces its own)
			S47TownSites::PlantsStale();
		}
		S47TownLots::Draw::FKit K;
		if (S47TownLots::Draw::Begin(Web, Plan.Map.Area, TEXT("stairs:") + Place, K))
		{
			for (const FLaid& L : Laid) DrawStair(K, Plan, L);
			S47TownLots::Draw::Finish(K);
		}
		else Plan.Note(FString::Printf(TEXT("stairs: %s: nothing drawn (no area group, cube or lit material); the walk data stands"), *Place));
	}
	UE_LOG(LogS47TownStairs, Display, TEXT("S47 townmap stairs: %s: %d of %d stairs laid, %d floors%s"), *Place, Laid.Num(), Plan.Map.Stairs.Num(), Floors.Num(), bOk ? TEXT("") : TEXT(" (FAIL, see S47 TOWNMAP FAIL)"));
	return bOk;
}

namespace
{
	S47TownMap::FRegistrar GS47TownStairsTool(S47TownMap::Stairs, TEXT("stairs"), [](FS47TownPlan& Plan, AS47Web* Web) { return S47TownStairs::Run(Plan, Web); });
}

// ---------------------------------------------------------------- self-tests

bool S47TownStairs::SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS") : TEXT("FAIL")) + TEXT(" townmap stairs: ") + What); };
	const auto Near = [](double A, double B, double E = 1e-6) { return FMath::Abs(A - B) <= E; };
	{
		const FSolve S = Solve(0, 1.8, 3.0, 1.4);
		Check(S.bOk && S.Risers == 10 && Near(S.Riser, 0.18) && S.Landings == 0 && Near(S.Going, 0.3) && Near(S.PitchDeg, 30.9637565, 1e-5), TEXT("1.8 m over 3 m: 10 risers of 180 mm, going 300 mm, 31 deg, no landing"));
		Check(Near(HeightAt(S, 0), 0) && Near(HeightAt(S, 1.5), 0.9) && Near(HeightAt(S, 3.0), 1.8) && Near(HeightAt(S, 9), 1.8), TEXT("its walking height rises evenly from 0 to 1.8 m and stays there past the top"));
	}
	{
		const FSolve S = Solve(0, 3.6, 6.0, 1.4);
		TArray<double> Br;
		Breaks(S, Br);
		const double LandA = 12 * S.Going, LandB = LandA + S.LandingLen;
		Check(S.bOk && S.Risers == 20 && S.Landings == 1 && Near(S.LandingLen, 1.4) && S.FlightRisers(0) == 12 && S.FlightRisers(1) == 8 && S.PitchDeg < 40, TEXT("3.6 m over 6 m: 20 risers, a landing after the 12th, flights of 12 and 8"));
		Check(Near(HeightAt(S, LandA), 12 * 0.18) && Near(HeightAt(S, (LandA + LandB) * 0.5), 12 * 0.18) && Near(HeightAt(S, LandB), 12 * 0.18) && Near(HeightAt(S, 6.0), 3.6), TEXT("the landing is flat at the 12th riser's height (2.16 m)"));
		Check(Br.Num() == 4 && Near(Br[1], LandA) && Near(Br[2], LandB) && Near(Br[3], 6.0), TEXT("breaks at 0, the landing's two ends and the top"));
	}
	{
		const FSolve S = Solve(0, 4.5, 12, 1.4);
		Check(S.bOk && S.Risers == 25 && S.Landings == 2 && S.FlightRisers(2) == 1, TEXT("25 risers: two landings (after the 12th and the 24th)"));
		const FSolve T = Solve(0, 0.18 * 24, 12, 1.4);
		Check(T.Risers == 24 && T.Landings == 1, TEXT("exactly 24 risers: one landing, none at the top"));
	}
	{
		bool bMax = true;
		for (double R = 0.1; R < 6.0; R += 0.07) { const FSolve S = Solve(0, R, 20, 1.4); bMax &= S.Risers > 0 && S.Riser <= S47TownMap::STEP_RISE + 1e-9 && Near(S.Riser * S.Risers, R, 1e-9); }
		Check(bMax, TEXT("no riser is ever over 180 mm, and the risers add up to the rise"));
	}
	{
		const FSolve Down = Solve(2.0, 0.0, 2.0, 1.4);
		Check(!Down.bOk && Down.Risers == 12 && Near(Down.PitchDeg, 45, 1e-6) && Down.Why.Contains(TEXT("over 40")), TEXT("2 m down over 2 m is 45 deg: refused with the reason (the tool's loud S47 TOWNMAP FAIL)"));
		const double G40 = 0.18 / FMath::Tan(FMath::DegreesToRadians(40.0));
		Check(Solve(0, 1.8, 10 * G40 + 1e-9, 1.4).bOk && !Solve(0, 1.8, 10 * G40 - 0.01, 1.4).bOk, TEXT("40 deg exactly passes, a centimetre steeper fails"));
		Check(!Solve(0, 3.0, 2.0, 1.4).bOk && !Solve(0, 1.0, 0.2, 1.4).bOk, TEXT("3 m over 2 m (landing longer than the room) and ends 0.2 m apart fail"));
		const FSolve Flat = Solve(0, 0.05, 4, 1.4);
		Check(Flat.bOk && Flat.Risers == 0 && Near(HeightAt(Flat, 2), 0.025), TEXT("under 9 cm of rise: a sloped walk, no steps"));
	}
	{
		// the floors: square to x, and turned 30 deg, against the profile the way AS47Props::FloorAt reads them
		const FSolve S = Solve(0, 3.6, 6.0, 1.4);
		TArray<double> Br;
		Breaks(S, Br);
		const auto H = [&S](double T) { return HeightAt(S, T); };
		TArray<FCell> Cells;
		RampCells(FVector2D(10, 5), FVector2D(1, 0), 1.4, 6.0, H, Br, Cells);
		bool bExact = Cells.Num() == 3;
		for (double T = 0.05; T < 6.0; T += 0.1)
		{
			const double X = 10 + T;
			const FCell* Hit = Cells.FindByPredicate([X](const FCell& C) { return X >= C.Box.Min.X && X <= C.Box.Max.X; });
			bExact &= Hit && Near(CellY(*Hit, X, 5), H(T), 1e-6);
		}
		Check(bExact, TEXT("a stair square to x: one floor per flight and landing, exactly its profile"));
		Cells.Reset();
		RampCells(FVector2D(10, 5), FVector2D(-1, 0), 1.4, 6.0, H, Br, Cells);
		bool bBack = Cells.Num() == 3;
		for (const FCell& C : Cells) bBack &= C.Y0 >= C.Y1;   // going up towards -x: the box's low-x end is the high one
		Check(bBack, TEXT("a stair climbing towards -x has each floor's Y0 (its low-x end) the higher"));
		Cells.Reset();
		const FVector2D Dir(FMath::Cos(FMath::DegreesToRadians(30.0)), FMath::Sin(FMath::DegreesToRadians(30.0)));
		const FVector2D Low(3, -2), Pp(-Dir.Y, Dir.X);
		RampCells(Low, Dir, 1.4, 6.0, H, Br, Cells);
		double Worst = 0; bool bCovered = Cells.Num() > 0 && Cells.Num() <= 600;
		for (double T = 0.35; T < 6.0 - 0.35; T += 0.1) for (const double Sd : { -0.35, 0.0, 0.35 })
		{
			const FVector2D P = Low + Dir * T + Pp * Sd;
			const FCell* Hit = Cells.FindByPredicate([P](const FCell& C) { return P.X >= C.Box.Min.X && P.X <= C.Box.Max.X && P.Y >= C.Box.Min.Y && P.Y <= C.Box.Max.Y; });
			if (!Hit) { bCovered = false; continue; }
			Worst = FMath::Max(Worst, FMath::Abs(CellY(*Hit, P.X, P.Y) - H(T)));
		}
		Check(bCovered && Worst <= 0.12, FString::Printf(TEXT("a stair turned 30 deg: small cells cover its walk, within %.0f mm of its profile (at most 120)"), Worst * 1000));
	}
	return bAll;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47TownStairsTest, "S47.TownMap.Stairs", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FS47TownStairsTest::RunTest(const FString&)
{
	TArray<FString> Lines;
	const bool bOk = S47TownStairs::SelfTest(Lines);
	for (const FString& L : Lines) if (L.StartsWith(TEXT("FAIL"))) AddError(L); else AddInfo(L);
	return bOk;
}
#endif
