#include "S47TownFacade.h"
#include "S47TownWalls.h"
#include "S47TownRemodel.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownFacade, Log, All);

// PCG-CALICHE-20261123: see S47TownFacade.h. Build time only: nothing here ticks, nothing is saved, no standing building is touched.

namespace S47TownFacadeLocal
{
	using namespace S47TownFacade;
	using S47TownKit::FKitBox;

	constexpr double DoorFrame = .12;      // each side of a door's opening, in its slot
	constexpr double Cell = 1.0;           // the inside floor and the roof in cells of a metre, in the frame of edge 0

	bool NameToModule(const FString& N, EModule& Out)
	{
		const FString L = N.TrimStartAndEnd().ToLower();
		if (L == TEXT("corner")) Out = EModule::Corner;
		else if (L == TEXT("wall")) Out = EModule::Wall;
		else if (L == TEXT("win") || L == TEXT("window")) Out = EModule::Win;
		else if (L == TEXT("door")) Out = EModule::Door;
		else if (L == TEXT("buttress")) Out = EModule::Buttress;
		else return false;
		return true;
	}

	uint32 Mix(uint32 A, uint32 B) { return HashCombine(A * 2654435761u, B + 0x9e3779b9u); }

	EModule Pick(const FTerm& T, const FEdgeIn& In, uint32 Key)
	{
		if (T.Choices.Num() == 1) return T.Choices[0];
		const double U = double(Mix(In.Seed, Key) % 10007) / 10007.0;
		if (T.Choices.Contains(EModule::Win) && T.Choices.Num() == 2)
		{
			const EModule Other = T.Choices[0] == EModule::Win ? T.Choices[1] : T.Choices[0];
			return U < In.WinShare ? EModule::Win : Other;
		}
		return T.Choices[FMath::Min(int32(U * T.Choices.Num()), T.Choices.Num() - 1)];
	}

	double ButtressW(const FEdgeIn& In) { return In.ButtressW > 0 ? In.ButtressW : In.CornerW; }
	double WidthOf(EModule M, const FEdgeIn& In) { return M == EModule::Corner ? In.CornerW : M == EModule::Buttress ? ButtressW(In) : In.ModuleW; }

	// One bay [A, B] between corners or doors: the fixed terms at their width, the repeating ones as many as fit, stretched to whole.
	void FillBay(const TArray<FTerm>& Terms, double A, double B, int32 Bay, const FEdgeIn& In, TArray<FSlot>& Out)
	{
		const double Span = B - A;
		if (Span <= 1e-9) return;
		TArray<EModule> FixedPick; FixedPick.SetNum(Terms.Num());
		double F = 0; int32 G = 0;
		for (int32 I = 0; I < Terms.Num(); ++I)
		{
			if (Terms[I].bRepeat) { ++G; continue; }
			FixedPick[I] = Pick(Terms[I], In, uint32(Bay * 1000 + I));
			F += WidthOf(FixedPick[I], In);
		}
		double FixedK = 1; int32 Count = 0; double Each = 0;
		const double R = Span - F;
		if (R < 0) FixedK = F > 0 ? Span / F : 1;
		else if (G > 0)
		{
			const double Per = R / G;
			Count = FMath::RoundToInt(Per / FMath::Max(In.ModuleW, .1));
			if (Count == 0 && Per > .35 * In.ModuleW) Count = 1;
			if (Count == 0) { if (F > 0) FixedK = Span / F; else Count = 1; }
			Each = Count ? Per / Count : 0;
		}
		else if (F > 0) FixedK = Span / F;
		if (Terms.IsEmpty() || (F <= 0 && Count == 0)) { FSlot S; S.Kind = EModule::Wall; S.S0 = A; S.S1 = B; Out.Add(S); return; }
		double At = A;
		const int32 First = Out.Num();
		for (int32 I = 0; I < Terms.Num(); ++I)
		{
			if (!Terms[I].bRepeat)
			{
				FSlot S; S.Kind = FixedPick[I]; S.S0 = At; At += WidthOf(FixedPick[I], In) * FixedK; S.S1 = At; Out.Add(S);
				continue;
			}
			for (int32 K = 0; K < Count; ++K)
			{
				FSlot S; S.Kind = Pick(Terms[I], In, uint32(Bay * 1000 + I) * 131u + uint32(K)); S.S0 = At; At += Each; S.S1 = At; Out.Add(S);
			}
		}
		if (Out.Num() > First) Out.Last().S1 = B;   // no rounding gap
	}

	// the polygon's frame along edge 0: cells of a metre inside it, merged along each row; in (u, v) of that frame
	struct FPlanFrame { FVector2D O, U, V; double U0 = 0, U1 = 0, V0 = 0, V1 = 0; FVector2D At(double Uu, double Vv) const { return O + U * Uu + V * Vv; } };
	FPlanFrame FrameOf(const TArray<FVector2D>& P)
	{
		FPlanFrame F; F.O = P[0]; F.U = (P[1] - P[0]).GetSafeNormal(); if (F.U.IsNearlyZero()) F.U = FVector2D(1, 0); F.V = FVector2D(-F.U.Y, F.U.X);
		F.U0 = F.V0 = TNumericLimits<double>::Max(); F.U1 = F.V1 = -TNumericLimits<double>::Max();
		for (const FVector2D& Q : P) { const double Uu = FVector2D::DotProduct(Q - F.O, F.U), Vv = FVector2D::DotProduct(Q - F.O, F.V); F.U0 = FMath::Min(F.U0, Uu); F.U1 = FMath::Max(F.U1, Uu); F.V0 = FMath::Min(F.V0, Vv); F.V1 = FMath::Max(F.V1, Vv); }
		return F;
	}
	struct FRun { double U0, U1, V0, V1; };
	TArray<FRun> InsideRuns(const TArray<FVector2D>& P, const FPlanFrame& F)
	{
		TArray<FRun> Out;
		const int32 NU = FMath::Max(1, FMath::RoundToInt((F.U1 - F.U0) / Cell)), NV = FMath::Max(1, FMath::RoundToInt((F.V1 - F.V0) / Cell));
		const double DU = (F.U1 - F.U0) / NU, DV = (F.V1 - F.V0) / NV;
		for (int32 J = 0; J < NV; ++J)
		{
			int32 Start = -1;
			for (int32 I = 0; I <= NU; ++I)
			{
				bool bIn = false;
				if (I < NU) { const FVector2D C = F.At(F.U0 + (I + .5) * DU, F.V0 + (J + .5) * DV); bIn = S47TownMap::PointInPolygon(P, C.X, C.Y); }
				if (bIn && Start < 0) Start = I;
				if (!bIn && Start >= 0) { Out.Add({ F.U0 + Start * DU, F.U0 + I * DU, F.V0 + J * DV, F.V0 + (J + 1) * DV }); Start = -1; }
			}
		}
		return Out;
	}

	// A box along an edge: from S0 to S1 along it, between heights Y0 and Y1, Thick across, its middle Off metres out of the face (inward < 0).
	FKitBox EdgeBox(const FVector2D& P0, const FVector2D& D, const FVector2D& N, double S0, double S1, double Y0, double Y1, double Off, double Thick, uint32 Colour, const TCHAR* Module)
	{
		FKitBox K;
		const FVector2D M = P0 + D * ((S0 + S1) * .5) + N * Off;
		K.Mid = FVector(M.X, (Y0 + Y1) * .5, M.Y); K.Dir = D;
		K.Size = FVector(FMath::Max(S1 - S0, .01), FMath::Max(Y1 - Y0, .01), FMath::Max(Thick, .005));
		K.Colour = Colour; K.Module = Module;
		return K;
	}
}

namespace S47TownFacade
{
	const TCHAR* ModuleName(EModule M)
	{
		switch (M) { case EModule::Corner: return TEXT("Corner"); case EModule::Wall: return TEXT("Wall"); case EModule::Win: return TEXT("Win"); case EModule::Buttress: return TEXT("Buttress"); default: return TEXT("Door"); }
	}

	const TCHAR* DefaultGrammar() { return TEXT("[Corner][Wall|Win]*[Door][Wall|Win]*[Corner]"); }

	bool Parse(const FString& Grammar, TArray<FTerm>& Out, FString& Err)
	{
		Out.Reset();
		int32 I = 0; const int32 N = Grammar.Len();
		while (I < N)
		{
			const TCHAR C = Grammar[I];
			if (FChar::IsWhitespace(C)) { ++I; continue; }
			if (C != TEXT('[')) { Err = FString::Printf(TEXT("grammar: '%c' at %d (a term starts with '[')"), C, I); return false; }
			const int32 Close = Grammar.Find(TEXT("]"), ESearchCase::CaseSensitive, ESearchDir::FromStart, I + 1);
			if (Close < 0) { Err = FString::Printf(TEXT("grammar: the '[' at %d is not closed"), I); return false; }
			const FString Body = Grammar.Mid(I + 1, Close - I - 1);
			if (Body.Contains(TEXT("["))) { Err = FString::Printf(TEXT("grammar: '[' inside the term at %d"), I); return false; }
			TArray<FString> Names; Body.ParseIntoArray(Names, TEXT("|"), false);
			FTerm T;
			for (const FString& Nm : Names)
			{
				EModule M;
				if (Nm.TrimStartAndEnd().IsEmpty()) { Err = FString::Printf(TEXT("grammar: an empty choice in the term at %d"), I); return false; }
				if (!S47TownFacadeLocal::NameToModule(Nm, M)) { Err = FString::Printf(TEXT("grammar: unknown module '%s' (Corner, Wall, Win, Door, Buttress)"), *Nm.TrimStartAndEnd()); return false; }
				T.Choices.AddUnique(M);
			}
			if (T.Choices.IsEmpty()) { Err = FString::Printf(TEXT("grammar: an empty term at %d"), I); return false; }
			I = Close + 1;
			while (I < N && FChar::IsWhitespace(Grammar[I])) ++I;
			if (I < N && Grammar[I] == TEXT('*')) { T.bRepeat = true; ++I; }
			if (T.bRepeat && T.HasDoor()) { Err = TEXT("grammar: a door cannot repeat ([Door]* ): doors come from the map"); return false; }
			Out.Add(T);
		}
		if (Out.IsEmpty()) { Err = TEXT("grammar: empty"); return false; }
		return true;
	}

	bool Expand(const TArray<FTerm>& TermsIn, const FEdgeIn& In, TArray<FSlot>& Out, FString& Err)
	{
		using namespace S47TownFacadeLocal;
		Out.Reset();
		bool bOk = true;
		const auto Say = [&Err, &bOk](const FString& S) { Err += (Err.IsEmpty() ? TEXT("") : TEXT("; ")) + S; bOk = false; };
		const double L = In.Length;
		if (L <= 1e-6) return true;
		// the map's doors, in order along the edge, kept clear of the corners and of each other
		struct FD { double A, B; int32 I; };
		TArray<int32> Order; for (int32 I = 0; I < In.DoorAt.Num(); ++I) Order.Add(I);
		Order.StableSort([&In](int32 X, int32 Y) { return In.DoorAt[X] < In.DoorAt[Y]; });
		TArray<FD> Ds;
		// (the end modules' width: a grammar with a [Buttress] keeps its doors clear of the wider one)
		const bool bButtress = TermsIn.ContainsByPredicate([](const FTerm& T) { return T.Choices.Contains(EModule::Buttress); });
		const double Lo = FMath::Min(bButtress ? FMath::Max(In.CornerW, ButtressW(In)) : In.CornerW, L * .25), Hi = L - Lo;
		for (const int32 I : Order)
		{
			const double W = In.DoorW.IsValidIndex(I) ? In.DoorW[I] : In.ModuleW;
			const double At = In.DoorAt[I];
			if (At < 0 || At > L) { Say(FString::Printf(TEXT("door %d at %.2f m is off the %.2f m edge: left out"), I, At, L)); continue; }
			if (W > Hi - Lo) { Say(FString::Printf(TEXT("door %d (%.2f m) does not fit the %.2f m edge between its corners: left out"), I, W, L)); continue; }
			double A = FMath::Clamp(At - W * .5, Lo, Hi - W);
			if (Ds.Num() && A < Ds.Last().B - 1e-6) { Say(FString::Printf(TEXT("door %d at %.2f m overlaps door %d: left out"), I, At, Ds.Last().I)); continue; }
			Ds.Add({ A, A + W, I });
		}
		// the terms in segments between the door terms (a grammar without one gets a door after its first repeating term)
		TArray<FTerm> Terms = TermsIn;
		int32 DTerms = 0; for (const FTerm& T : Terms) DTerms += T.HasDoor();
		if (Ds.Num() && DTerms == 0)
		{
			const int32 R = Terms.IndexOfByPredicate([](const FTerm& T) { return T.bRepeat; });
			if (R < 0) { Say(TEXT("the grammar has no door and nothing repeating to put one in: the doors are left out")); Ds.Reset(); }
			else { FTerm Dt; Dt.Choices.Add(EModule::Door); const FTerm Copy = Terms[R]; Terms.Insert(Dt, R + 1); Terms.Insert(Copy, R + 2); DTerms = 1; }
		}
		TArray<TArray<FTerm>> Seg; Seg.AddDefaulted();
		for (const FTerm& T : Terms) { if (T.HasDoor()) Seg.AddDefaulted(); else Seg.Last().Add(T); }
		const int32 K = Ds.Num(), D = Seg.Num() - 1;
		TArray<FTerm> Filler;
		for (const FTerm& T : Seg.Last()) if (T.bRepeat) Filler.Add(T);
		if (Filler.IsEmpty()) for (const TArray<FTerm>& Sg : Seg) for (const FTerm& T : Sg) if (T.bRepeat) Filler.Add(T);
		if (Filler.IsEmpty()) { FTerm W; W.Choices.Add(EModule::Wall); W.bRepeat = true; Filler.Add(W); }
		TArray<TArray<FTerm>> Bays;
		if (K == 0) { Bays.AddDefaulted(); for (const TArray<FTerm>& Sg : Seg) Bays[0].Append(Sg); }
		else
		{
			Bays.Add(Seg[0]);
			for (int32 J = 1; J < K; ++J) Bays.Add(J < D ? Seg[J] : Filler);
			TArray<FTerm> Last;
			for (int32 J = FMath::Min(K, D); J <= D; ++J) Last.Append(Seg[J]);
			Bays.Add(Last);
		}
		for (int32 J = 0; J <= K; ++J)
		{
			const double A = J == 0 ? 0 : Ds[J - 1].B, B = J == K ? L : Ds[J].A;
			FillBay(Bays[J], A, B, J, In, Out);
			if (J < K) { FSlot S; S.Kind = In.bDoorsAsWindows ? EModule::Win : EModule::Door; S.S0 = Ds[J].A; S.S1 = Ds[J].B; S.Door = Ds[J].I; Out.Add(S); }
		}
		// tidy: exact contiguity (no slot under a millimetre)
		for (int32 I = Out.Num() - 1; I >= 0; --I) if (Out[I].S1 - Out[I].S0 < 1e-3 && Out[I].Door < 0) { if (I > 0) Out[I - 1].S1 = Out[I].S1; else if (Out.Num() > 1) Out[1].S0 = Out[I].S0; Out.RemoveAt(I); }
		for (int32 I = 1; I < Out.Num(); ++I) Out[I].S0 = Out[I - 1].S1;
		if (Out.Num()) { Out[0].S0 = 0; Out.Last().S1 = L; }
		return bOk;
	}

	FStyle Style(const FS47TownPlan& Plan, const FString& StyleId)
	{
		FStyle S; S.Id = StyleId.IsEmpty() ? FString(TEXT("adobe_flat")) : StyleId;
		const FS47MapStyle* M = Plan.Style(TEXT("buildings"), S.Id);
		S.Kind = M ? M->T(TEXT("kind")) : FString();
		if (S.Kind.IsEmpty()) S.Kind = S.Id.StartsWith(TEXT("stucco")) ? TEXT("stucco") : TEXT("adobe");
		S.Kind = S.Kind.ToLower();
		if (S.Kind == TEXT("stucco"))
		{
			S.FloorH = 3.2; S.WallT = .25; S.ModuleW = 1.5; S.CornerW = .4; S.WinW = 1.0; S.WinH = 1.3; S.Sill = .85; S.Parapet = .35; S.Plinth = .3; S.WinShare = .6;
			S.Wall = 0xd4c8b0; S.Trim = 0x6a5d4c; S.Plinth_ = 0x8f8778; S.Roof = 0x6f675c; S.Door = 0x4f4438;
		}
		if (M)
		{
			S.Grammar = M->T(TEXT("grammar"));
			S.FloorH = FMath::Max(M->N(TEXT("floor_h"), S.FloorH), 2.4); S.WallT = FMath::Clamp(M->N(TEXT("wall_t"), S.WallT), .08, 1.2);
			S.ModuleW = FMath::Max(M->N(TEXT("module"), S.ModuleW), .6); S.CornerW = FMath::Clamp(M->N(TEXT("corner"), S.CornerW), 0., 2.);
			S.WinW = M->N(TEXT("win_w"), S.WinW); S.WinH = M->N(TEXT("win_h"), S.WinH); S.Sill = M->N(TEXT("sill"), S.Sill);
			S.DoorH = FMath::Clamp(M->N(TEXT("door_h"), S.DoorH), 1.9, S.FloorH - .2); S.Parapet = FMath::Max(M->N(TEXT("parapet"), S.Parapet), 0.);
			S.Plinth = FMath::Max(M->N(TEXT("plinth"), S.Plinth), 0.); S.WinShare = FMath::Clamp(M->N(TEXT("win_share"), S.WinShare), 0., 1.);
			S.VigaStep = FMath::Max(M->N(TEXT("viga_step"), S.VigaStep), .4);
			S.ButtressW = FMath::Clamp(M->N(TEXT("buttress_w"), S.ButtressW), .3, 3.); S.ButtressOut = FMath::Clamp(M->N(TEXT("buttress_out"), S.ButtressOut), .1, 3.);
			S.BellGable = FMath::Max(M->N(TEXT("bell_gable"), 0.), 0.);
			S.Wall = S47TownKit::StyleColour(M, TEXT("colour"), S.Wall); S.Trim = S47TownKit::StyleColour(M, TEXT("trim_colour"), S.Trim);
			S.Plinth_ = S47TownKit::StyleColour(M, TEXT("plinth_colour"), S.Plinth_); S.Roof = S47TownKit::StyleColour(M, TEXT("roof_colour"), S.Roof);
			S.Door = S47TownKit::StyleColour(M, TEXT("door_colour"), S.Door); S.Glass = S47TownKit::StyleColour(M, TEXT("glass_colour"), S.Glass);
		}
		return S;
	}

	bool BuildBuilding(FS47TownPlan& Plan, const FS47MapBuilding& B, S47TownKit::FKitDraw* Draw)
	{
		using namespace S47TownFacadeLocal;
		const TArray<FVector2D>& P = B.Footprint;
		const int32 NP = P.Num();
		if (NP < 3) { Plan.Fail(B.Id, TEXT("facade: a footprint of fewer than three points")); return false; }
		if (!S47TownMap::IsSimplePolygon(P)) { Plan.Fail(B.Id, TEXT("facade: the footprint crosses itself")); return false; }
		const FString FrontId = !B.Front.IsEmpty() ? B.Front : !B.On.IsEmpty() ? B.On : FString(TEXT("ground"));

		// ---- remodel: the inside (and its shell) is an existing TownRemodel contract's; nothing is drawn here (the fixed rule)
		if (!B.Remodel.IsEmpty())
		{
			const bool bKnown = S47TownRemodel::Ids().Contains(B.Remodel);
			const bool bFile = FPaths::FileExists(FPaths::ProjectConfigDir() / TEXT("TownRemodel") / (B.Remodel + TEXT(".json")));
			if (!bKnown || !bFile) { Plan.Fail(B.Id, FString::Printf(TEXT("facade: remodel '%s' is not a TownRemodel contract here (%s)"), *B.Remodel, !bKnown ? TEXT("not one of its ids") : TEXT("no Config/TownRemodel file"))); return false; }
			FS47PlanLink Lk; Lk.From = B.Id; Lk.To = FrontId; Lk.Via = TEXT("remodel:") + B.Remodel; Plan.AddLink(Lk);
			Plan.Note(FString::Printf(TEXT("facade: %s hands its inside to the TownRemodel contract %s (it stands at its own root; nothing drawn)"), *B.Id, *B.Remodel));
			return true;
		}

		const FStyle St = Style(Plan, B.Style);
		const FString Grammar = !B.Grammar.IsEmpty() ? B.Grammar : !St.Grammar.IsEmpty() ? St.Grammar : FString(DefaultGrammar());
		TArray<FTerm> Terms; FString PErr;
		if (!Parse(Grammar, Terms, PErr)) { Plan.Fail(B.Id, TEXT("facade: ") + PErr); return false; }
		const int32 Floors = FMath::Clamp(B.Floors, 1, 6);
		const double T = St.WallT, FH = St.FloorH;

		// ---- the level: the level it stands on, else the highest ground under it (the slope never comes through the floor), a plinth over that
		FVector2D C(0, 0); for (const FVector2D& Q : P) C += Q; C /= NP;
		double GLo = Plan.GroundY(C.X, C.Y), GHi = GLo;
		for (const FVector2D& Q : P) { const double G = Plan.GroundY(Q.X, Q.Y); GLo = FMath::Min(GLo, G); GHi = FMath::Max(GHi, G); }
		double Base = GHi;
		if (!B.On.IsEmpty()) { const double Y = Plan.OnY(B.On, C.X, C.Y); if (FMath::IsFinite(Y)) { Base = Y; GLo = FMath::Min(GLo, Y); } }
		const double FloorY = Base + St.Plinth, RoofY = FloorY + Floors * FH;

		// ---- the edges: direction, outward normal, length, the map's doors on each
		struct FEdge { FVector2D A, D, N; double L = 0; TArray<double> DoorAt, DoorW; TArray<int32> DoorIx; };
		TArray<FEdge> E; E.SetNum(NP);
		for (int32 I = 0; I < NP; ++I)
		{
			FEdge& Ed = E[I]; Ed.A = P[I]; const FVector2D AB = P[(I + 1) % NP] - P[I]; Ed.L = AB.Size();
			Ed.D = Ed.L > 1e-6 ? AB / Ed.L : FVector2D(1, 0);
			Ed.N = FVector2D(Ed.D.Y, -Ed.D.X);
			const FVector2D Mid = Ed.A + Ed.D * (Ed.L * .5) + Ed.N * .05;
			if (S47TownMap::PointInPolygon(P, Mid.X, Mid.Y)) Ed.N = -Ed.N;
		}
		for (int32 Di = 0; Di < B.Doors.Num(); ++Di)
		{
			const FS47MapDoor& Dm = B.Doors[Di];
			if (!E.IsValidIndex(Dm.Edge)) { Plan.Fail(B.Id, FString::Printf(TEXT("facade: door %d on edge %d of %d"), Di, Dm.Edge, NP)); continue; }
			FEdge& Ed = E[Dm.Edge];
			Ed.DoorAt.Add(FMath::Clamp(Dm.At, 0., 1.) * Ed.L); Ed.DoorW.Add(FMath::Max(Dm.Width, S47TownMap::MIN_DOOR_W) + 2 * DoorFrame); Ed.DoorIx.Add(Di);
		}
		// the front: the edge of the first door (else edge 0); vigas show on it and on the edges parallel to it
		int32 FrontEdge = 0;
		if (B.Doors.Num() && E.IsValidIndex(B.Doors[0].Edge)) FrontEdge = B.Doors[0].Edge;
		const uint32 BSeed = S47TownKit::Seed(B.Id);
		const double ColLo = FMath::Min(GLo, FloorY) - 1.0, ColHi = RoofY + (St.Adobe() ? St.Parapet : 0) - .1;
		const auto Col = [&](const FVector2D& A, const FVector2D& Bp, double Thick, const FString& Id, bool bEnabled, bool bZone)
		{
			for (const FBox2D& Bx : S47TownKit::Strips(A, Bp, Thick))
			{
				FS47PlanBox Cb; Cb.Id = Id.IsEmpty() ? Plan.WalkId(B.Id) : Id; Cb.Owner = B.Id;
				Cb.MinX = Bx.Min.X; Cb.MaxX = Bx.Max.X; Cb.MinZ = Bx.Min.Y; Cb.MaxZ = Bx.Max.Y; Cb.MinY = ColLo; Cb.MaxY = ColHi; Cb.bEnabled = bEnabled;
				if (bZone) { Cb.MinY = FloorY - 2; Cb.MaxY = FloorY + 3; Plan.AddZone(Cb); } else Plan.AddCollider(Cb);
			}
		};
		int32 Modules = 0, DoorsMade = 0, Windows = 0;
		TArray<FS47PlanDoor> MyDoors;
		for (int32 F = 0; F < Floors; ++F)
		{
			const double Y0 = FloorY + F * FH, Y1 = Y0 + FH;
			for (int32 I = 0; I < NP; ++I)
			{
				const FEdge& Ed = E[I];
				if (Ed.L < .05) continue;
				FEdgeIn In; In.Length = Ed.L; In.ModuleW = St.ModuleW; In.CornerW = St.CornerW; In.ButtressW = St.ButtressW; In.DoorAt = Ed.DoorAt; In.DoorW = Ed.DoorW;
				In.bDoorsAsWindows = F > 0; In.WinShare = St.WinShare; In.Seed = Mix(BSeed, uint32(F * 97 + I));
				TArray<FSlot> Slots; FString XErr;
				if (!Expand(Terms, In, Slots, XErr) && F == 0) Plan.Fail(B.Id, FString::Printf(TEXT("facade: edge %d: %s"), I, *XErr));
				const double In0 = -T * .5;   // the wall's middle, inside the footprint's line (the footprint is the outer face)
				// ground floor: the walker is held by the walls, the doorways open
				if (F == 0)
				{
					// the edge (past each corner by half a wall, so the corners close) less each doorway's opening
					double From = -T * .5;
					for (const FSlot& Sl : Slots)
					{
						if (Sl.Kind != EModule::Door) continue;
						const double O0 = Sl.S0 + DoorFrame, O1 = Sl.S1 - DoorFrame;
						if (O0 - From > .01) Col(Ed.A + Ed.D * From + Ed.N * In0, Ed.A + Ed.D * O0 + Ed.N * In0, T, FString(), true, false);
						From = O1;
					}
					if (Ed.L + T * .5 - From > .01) Col(Ed.A + Ed.D * From + Ed.N * In0, Ed.A + Ed.D * (Ed.L + T * .5) + Ed.N * In0, T, FString(), true, false);
				}
				for (int32 Si = 0; Si < Slots.Num(); ++Si, ++Modules)
				{
					const FSlot& Sl = Slots[Si];
					const double W = Sl.S1 - Sl.S0;
					const uint32 Sd = Mix(In.Seed, uint32(Si));
					const uint32 WallC = S47TownKit::Shade(St.Wall, Sd);
					const TCHAR* WallM = St.Adobe() ? TEXT("AdobeFacadeWall") : TEXT("StuccoFacadeWall");
					if (Sl.Kind == EModule::Door && F == 0)
					{
						++DoorsMade;
						const double Open = FMath::Max(W - 2 * DoorFrame, .5), DH = FMath::Min(St.DoorH, FH - .15);
						const int32 Di = Ed.DoorIx.IsValidIndex(Sl.Door) ? Ed.DoorIx[Sl.Door] : -1;
						const FS47MapDoor* Dm = B.Doors.IsValidIndex(Di) ? &B.Doors[Di] : nullptr;
						// the plan door: its collider across the doorway, open (an exit) until something shuts it (S47TownKit::SetOpen)
						FS47PlanDoor Dr; Dr.Id = Plan.WalkId(B.Id); Dr.Owner = B.Id; Dr.Kind = Dm ? Dm->Kind : FString(TEXT("door"));
						Dr.At = Ed.A + Ed.D * ((Sl.S0 + Sl.S1) * .5); Dr.Out = Ed.N; Dr.Y = FloorY; Dr.Width = Open; Dr.bExterior = true;
						Dr.ColliderId = Plan.WalkId(B.Id);
						Col(Ed.A + Ed.D * (Sl.S0 + DoorFrame) + Ed.N * In0, Ed.A + Ed.D * (Sl.S1 - DoorFrame) + Ed.N * In0, T, Dr.ColliderId, false, false);
						Col(Ed.A + Ed.D * (Sl.S0 + DoorFrame) + Ed.N * In0, Ed.A + Ed.D * (Sl.S1 - DoorFrame) + Ed.N * In0, T + 2.0, FString(), true, true);
						Plan.AddDoor(Dr); MyDoors.Add(Dr);
						FS47PlanLink Lk; Lk.From = B.Id; Lk.To = FrontId; Lk.Via = Dr.Id; Plan.AddLink(Lk);
						// a stoop down to the ground in front of it (a floor for the walker, square to the land)
						const double GOut = Plan.GroundY(Dr.At.X + Ed.N.X * .6, Dr.At.Y + Ed.N.Y * .6);
						{
							const FVector2D S0p = Ed.A + Ed.D * (Sl.S0 - .1), S1p = Ed.A + Ed.D * (Sl.S1 + .1);
							FBox2D Fb(ForceInit); for (const FVector2D& Q : { S0p, S1p, S0p + Ed.N * .6, S1p + Ed.N * .6 }) Fb += Q;
							FS47PlanFloor Fl; Fl.Id = Plan.WalkId(B.Id); Fl.Owner = B.Id; Fl.MinX = Fb.Min.X; Fl.MaxX = Fb.Max.X; Fl.MinZ = Fb.Min.Y; Fl.MaxZ = Fb.Max.Y; Fl.Y0 = Fl.Y1 = FloorY;
							Plan.AddFloor(Fl);
						}
						if (Draw)
						{
							Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, Sl.S1, Y0 + DH, Y1, In0, T, WallC, WallM));
							Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, Sl.S0 + DoorFrame, Y0, Y0 + DH, In0, T, WallC, WallM));
							Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S1 - DoorFrame, Sl.S1, Y0, Y0 + DH, In0, T, WallC, WallM));
							Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0 - (St.Adobe() ? .15 : 0), Sl.S1 + (St.Adobe() ? .15 : 0), Y0 + DH, Y0 + DH + .16, .02 - T * .25, T * .5, St.Trim, TEXT("Lintel")));
							Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0 - .1, Sl.S1 + .1, FMath::Min(GOut, FloorY) - .1, FloorY - .01, .3, .6, St.Plinth_, TEXT("Step")));
							S47TownKit::FKitLeaf Lf; Lf.DoorId = Dr.Id;
							Lf.Box = EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0 + DoorFrame + .01, Sl.S1 - DoorFrame - .01, Y0 + .01, Y0 + DH - .02, -T * .5, .05, S47TownKit::Shade(St.Door, Sd), TEXT("DoorLeaf"));
							const FVector2D Hg = Ed.A + Ed.D * (Sl.S0 + DoorFrame + .01) - Ed.N * (T * .5);
							Lf.Hinge = FVector(Hg.X, Y0, Hg.Y); Lf.OpenDir = -Ed.N;   // swings in
							Draw->Leaves.Add(Lf);
						}
						continue;
					}
					if (Sl.Kind == EModule::Buttress)
					{
						// the wall in its slot, as a corner's, and on the ground floor its battered mass out of the face, up to most of the wall
						const double Out = St.ButtressOut;
						if (F == 0) Col(Ed.A + Ed.D * Sl.S0 + Ed.N * (Out * .5), Ed.A + Ed.D * Sl.S1 + Ed.N * (Out * .5), Out, FString(), true, false);
						if (!Draw) continue;
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, Sl.S1, Y0, Y1, In0 + .04, T + .08, S47TownKit::Shade(St.Wall, Sd + 1), St.Adobe() ? TEXT("AdobeCorner") : TEXT("StuccoCorner")));
						if (F == 0)
						{
							const double H = RoofY - FloorY, Inset = FMath::Min(.12, W * .1);
							Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, Sl.S1, GLo - .2, FloorY + H * .5, Out * .5, Out, S47TownKit::Shade(St.Wall, Sd + 2), TEXT("Buttress")));
							Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0 + Inset, Sl.S1 - Inset, FloorY + H * .5, FloorY + H * (.78 + ((Sd >> 4) % 4) * .03), Out * .3, Out * .6, S47TownKit::Shade(St.Wall, Sd + 3), TEXT("Buttress")));
						}
						continue;
					}
					if (!Draw) { Windows += Sl.Kind == EModule::Win; continue; }
					if (Sl.Kind == EModule::Corner)
					{
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, Sl.S1, Y0, Y1, In0 + .04, T + .08, S47TownKit::Shade(St.Wall, Sd + 1), St.Adobe() ? TEXT("AdobeCorner") : TEXT("StuccoCorner")));
						if (St.Adobe() && F == 0) Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, Sl.S1, Y0 - St.Plinth, Y0 + .9 + ((Sd >> 4) % 4) * .08, In0 + .1, T + .2, S47TownKit::Shade(St.Wall, Sd + 2), TEXT("Buttress")));
						continue;
					}
					const double WW = FMath::Min(St.WinW, W - .3), Sill = FMath::Clamp(St.Sill, .3, FH - 1.0), WH = FMath::Clamp(St.WinH, .4, FH - Sill - .25);
					if (Sl.Kind == EModule::Win && WW >= .4)
					{
						++Windows;
						const double M0 = (Sl.S0 + Sl.S1) * .5 - WW * .5, M1 = M0 + WW;
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, Sl.S1, Y0, Y0 + Sill, In0, T, WallC, WallM));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, Sl.S1, Y0 + Sill + WH, Y1, In0, T, WallC, WallM));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, M0, Y0 + Sill, Y0 + Sill + WH, In0, T, WallC, WallM));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, M1, Sl.S1, Y0 + Sill, Y0 + Sill + WH, In0, T, WallC, WallM));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, M0, M1, Y0 + Sill, Y0 + Sill + WH, -T * .6, .03, St.Glass, TEXT("Glass")));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, M0 - .05, M1 + .05, Y0 + Sill - .06, Y0 + Sill, .03 - T * .25, T * .5 + .06, St.Trim, TEXT("Sill")));
						const double Lx = St.Adobe() ? .2 : .06;
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, M0 - Lx, M1 + Lx, Y0 + Sill + WH, Y0 + Sill + WH + (St.Adobe() ? .18 : .08), .02 - T * .25, T * .5, St.Trim, TEXT("Lintel")));
						// a few windows of an old house are boarded (the seed: wear, and a place one cannot look in)
						if (((Sd >> 11) % 9) == 0) Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, M0, M1, Y0 + Sill, Y0 + Sill + WH, .015, .025, S47TownKit::Shade(0x7a6a55, Sd), TEXT("Boards")));
					}
					else Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0, Sl.S1, Y0, Y1, In0, T, WallC, WallM));
					// stucco: a plaster panel a shade apart on the wall's face (wear by the seed)
					if (!St.Adobe() && Sl.Kind == EModule::Wall && W > .5)
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Sl.S0 + .1, Sl.S1 - .1, Y0 + (F == 0 ? .5 : .15), Y1 - .2, .01, .02, S47TownKit::Shade(St.Wall + 0x060606, Sd >> 3), TEXT("Plaster")));
				}
			}
		}
		// ---- the plinth, the top (parapet, vigas, canales; cornice), the roof
		if (Draw)
			for (int32 I = 0; I < NP; ++I)
			{
				const FEdge& Ed = E[I];
				if (Ed.L < .05) continue;
				const uint32 Sd = Mix(BSeed, 5000u + uint32(I));
				Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, -T * .5, Ed.L + T * .5, GLo - .2, FloorY, .03 - T * .5, T + .06, St.Plinth_, TEXT("Plinth")));
				if (St.Adobe())
				{
					// a parapet stepped a little at the front (the seed), rounded by wear
					const double Step = I == FrontEdge ? ((Sd >> 3) % 3) * .12 : 0;
					Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, -T * .5, Ed.L + T * .5, RoofY, RoofY + St.Parapet, -T * .5, T, S47TownKit::Shade(St.Wall, Sd), TEXT("Parapet")));
					if (Step > 0 && Ed.L > 3) Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Ed.L * .3, Ed.L * .7, RoofY + St.Parapet, RoofY + St.Parapet + Step, -T * .5, T, S47TownKit::Shade(St.Wall, Sd + 1), TEXT("Parapet")));
					// PCG-LOOK2-20261124: a church's bell gable (espadana) in the middle of the front, so it reads as the church from the road: a
					// solid base, two piers about the bell's opening, a lintel, a narrower stepped cap and a wooden cross; the walls' own surface
					if (I == FrontEdge && St.BellGable > 0 && Ed.L > 4)
					{
						const double Mid = Ed.L * .5, Wg = FMath::Min(3.6, Ed.L * .4), Op = FMath::Min(1.1, Wg * .36), Oh = 1.3;
						const double Gt = FMath::Max(T * .7, .35), Off = -T * .5, Y0 = RoofY + St.Parapet + Step;
						const double Y1 = Y0 + .5, Y2 = Y1 + Oh, Y3 = Y2 + .45, Y4 = Y3 + .5;
						const uint32 Gc = S47TownKit::Shade(St.Wall, Sd + 4);
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Mid - Wg * .5, Mid + Wg * .5, Y0 - .05, Y1, Off, Gt, Gc, TEXT("Parapet")));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Mid - Wg * .5, Mid - Op * .5, Y1, Y2, Off, Gt, Gc, TEXT("Parapet")));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Mid + Op * .5, Mid + Wg * .5, Y1, Y2, Off, Gt, Gc, TEXT("Parapet")));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Mid - Wg * .5 - .05, Mid + Wg * .5 + .05, Y2, Y3, Off, Gt + .06, Gc, TEXT("Parapet")));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Mid - Wg * .28, Mid + Wg * .28, Y3, Y4, Off, Gt, Gc, TEXT("Parapet")));
						// the bell (dark bronze) and its beam, the cross on the cap
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Mid - .06, Mid + .06, Y2 - .12, Y2, Off, Gt + .1, St.Trim, TEXT("Viga")));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Mid - .24, Mid + .24, Y2 - .68, Y2 - .12, Off, .42, 0x4a3b2a, TEXT("Bell")));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Mid - .06, Mid + .06, Y4, Y4 + 1.0, Off, .12, St.Trim, TEXT("Viga")));
						Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, Mid - .3, Mid + .3, Y4 + .58, Y4 + .7, Off, .12, St.Trim, TEXT("Viga")));
					}
					// vigas: beam ends under the roof on the front and the edges parallel to it
					if (FMath::Abs(FVector2D::DotProduct(Ed.N, E[FrontEdge].N)) > .7 && Ed.L >= 3)
						for (double S = St.CornerW + .45; S <= Ed.L - St.CornerW - .45 + 1e-6; S += St.VigaStep)
						{
							const uint32 Vs = Mix(Sd, uint32(S * 100));
							const double Out = .35 + (Vs % 5) * .05;
							Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, S - .1, S + .1, RoofY - .4, RoofY - .2, Out * .5 - .05, Out + .1, S47TownKit::Shade(St.Trim, Vs), TEXT("Viga")));
						}
					// canales: a spout through the parapet every 6 m, clear of the doors
					if (Ed.L > 4)
					{
						const int32 Nc = FMath::Max(1, FMath::FloorToInt(Ed.L / 6));
						for (int32 K = 0; K < Nc; ++K)
						{
							double S = Ed.L * (K + .5) / Nc + ((double((Sd >> (K + 2)) % 7) - 3) * .15);
							bool bClear = true; for (const double Da : Ed.DoorAt) bClear &= FMath::Abs(Da - S) > 1.2;
							if (!bClear) S += 1.5;
							S = FMath::Clamp(S, St.CornerW + .3, Ed.L - St.CornerW - .3);
							Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, S - .13, S + .13, RoofY + .02, RoofY + .2, .3, .8, St.Trim, TEXT("Canale")));
						}
					}
				}
				else
				{
					Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, -T * .5 - .06, Ed.L + T * .5 + .06, RoofY - .1, RoofY + .18, .04 - T * .5, T + .12, St.Trim, TEXT("Cornice")));
					if (St.Parapet > 0) Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, -T * .5, Ed.L + T * .5, RoofY + .18, RoofY + .18 + St.Parapet, -T * .5, T, S47TownKit::Shade(St.Wall, Sd), TEXT("Parapet")));
					Draw->Add(EdgeBox(Ed.A, Ed.D, Ed.N, -T * .5, Ed.L + T * .5, FloorY - .1, FloorY + .45, .015, .03, S47TownKit::Shade(St.Plinth_, Sd), TEXT("BaseBand")));
				}
			}
		// ---- the inside floor (the walker's floors and zones) and the roof, in metre cells of edge 0's frame inside the footprint
		{
			const FPlanFrame Fr = FrameOf(P);
			for (const FRun& R : InsideRuns(P, Fr))
			{
				FBox2D Bx(ForceInit); for (const FVector2D& Q : { Fr.At(R.U0, R.V0), Fr.At(R.U1, R.V0), Fr.At(R.U0, R.V1), Fr.At(R.U1, R.V1) }) Bx += Q;
				FS47PlanFloor Fl; Fl.Id = Plan.WalkId(B.Id); Fl.Owner = B.Id; Fl.MinX = Bx.Min.X; Fl.MaxX = Bx.Max.X; Fl.MinZ = Bx.Min.Y; Fl.MaxZ = Bx.Max.Y; Fl.Y0 = Fl.Y1 = FloorY;
				Plan.AddFloor(Fl);
				FS47PlanBox Z; Z.Id = Plan.WalkId(B.Id); Z.Owner = B.Id; Z.MinX = Bx.Min.X; Z.MaxX = Bx.Max.X; Z.MinZ = Bx.Min.Y; Z.MaxZ = Bx.Max.Y; Z.MinY = FloorY - 1; Z.MaxY = FloorY + FH;
				Plan.AddZone(Z);
				if (Draw)
				{
					const FVector2D M = Fr.At((R.U0 + R.U1) * .5, (R.V0 + R.V1) * .5);
					FKitBox Rf; Rf.Dir = Fr.U; Rf.Mid = FVector(M.X, RoofY - .12, M.Y); Rf.Size = FVector(R.U1 - R.U0, .24, R.V1 - R.V0); Rf.Colour = St.Roof; Rf.Module = TEXT("Roof"); Draw->Add(Rf);
					FKitBox Fo = Rf; Fo.Mid.Y = FloorY - .05; Fo.Size.Y = .1; Fo.Colour = S47TownKit::Shade(St.Plinth_, BSeed); Fo.Module = TEXT("Floor"); Draw->Add(Fo);
					for (int32 Fl2 = 1; Fl2 < Floors; ++Fl2) { FKitBox Up = Fo; Up.Mid.Y = FloorY + Fl2 * FH - .1; Up.Size.Y = .2; Draw->Add(Up); }
				}
			}
		}
		// ---- hides from the map: inside_back (away from the front door), inside_corner (the corner farthest from it), behind (outside the far wall)
		{
			const FVector2D Door = MyDoors.Num() ? MyDoors[0].At : E[0].A + E[0].D * (E[0].L * .5);
			for (const FString& Hn : B.Hides)
			{
				FS47PlanHide H; H.Id = Plan.WalkId(B.Id); H.Owner = B.Id; H.Kind = TEXT("map");
				FVector2D Q = C; double Y = FloorY;
				const FString N = Hn.ToLower();
				if (N == TEXT("inside_back")) { Q = C + (C - Door) * .6; if (!S47TownMap::PointInPolygon(P, Q.X, Q.Y)) Q = C; }
				else if (N == TEXT("inside_corner"))
				{
					int32 Far = 0; for (int32 I = 1; I < NP; ++I) if (FVector2D::Distance(P[I], Door) > FVector2D::Distance(P[Far], Door)) Far = I;
					Q = P[Far] + (C - P[Far]).GetSafeNormal() * (T + .7); if (!S47TownMap::PointInPolygon(P, Q.X, Q.Y)) Q = C;
				}
				else if (N == TEXT("behind"))
				{
					int32 Far = 0; for (int32 I = 1; I < NP; ++I) if (FVector2D::Distance(E[I].A + E[I].D * E[I].L * .5, Door) > FVector2D::Distance(E[Far].A + E[Far].D * E[Far].L * .5, Door)) Far = I;
					Q = E[Far].A + E[Far].D * (E[Far].L * .5) + E[Far].N * .8; Y = Plan.GroundY(Q.X, Q.Y);
				}
				H.Pos = FVector(Q.X, Y, Q.Y);
				Plan.AddHide(H);
			}
		}
		Plan.Note(FString::Printf(TEXT("facade: %s (%s, %d floors) %d modules, %d doors, %d windows; floor %.2f, roof %.2f"), *B.Id, *St.Kind, Floors, Modules, DoorsMade, Windows, FloorY, RoofY));
		return true;
	}

	int32 DressBuilding(const FS47TownPlan& Plan, const FS47MapBuilding& B, S47TownKit::FKitDraw& Draw, int32 From, int32 LeafFrom)
	{
		using namespace S47TownKit;
		if (!B.Remodel.IsEmpty() || B.Footprint.Num() < 3) return 0;
		const FS47MapStyle* M = Plan.Style(TEXT("buildings"), B.Style.IsEmpty() ? FString(TEXT("adobe_flat")) : B.Style);
		const FKitSurface Body = SurfaceOf(M, TEXT("surface"));
		const FKitSurface Trim = SurfaceOf(M, TEXT("trim_surface"));
		FKitSurface Roof = SurfaceOf(M, TEXT("roof_surface"));
		if (!Roof.IsSet()) Roof = Body;
		if (!Body.IsSet() && !Trim.IsSet()) return 0;
		const FStyle St = Style(Plan, B.Style);
		// the splash band from where it stands: its level, else the lowest ground under it (the plinth stands down to there)
		FVector2D C(0, 0); for (const FVector2D& Q : B.Footprint) C += Q; C /= B.Footprint.Num();
		double Foot = Plan.GroundY(C.X, C.Y);
		for (const FVector2D& Q : B.Footprint) Foot = FMath::Min(Foot, Plan.GroundY(Q.X, Q.Y));
		if (!B.On.IsEmpty()) { const double Y = Plan.OnY(B.On, C.X, C.Y); if (FMath::IsFinite(Y)) Foot = Y; }
		int32 N = 0;
		// the walls, corners, buttresses and parapets in one tint per building (a little apart per id); the stucco's panels keep their shade
		N += Dress(Draw.Boxes, From, { TEXT("AdobeFacadeWall"), TEXT("StuccoFacadeWall"), TEXT("AdobeCorner"), TEXT("StuccoCorner"), TEXT("Buttress"), TEXT("Parapet") },
			Body, Foot, IdTint(St.Wall, B.Id), true);
		N += Dress(Draw.Boxes, From, { TEXT("Plaster") }, Body, Foot);
		N += Dress(Draw.Boxes, From, { TEXT("Plinth"), TEXT("Step"), TEXT("BaseBand") }, Body, Foot, IdTint(St.Plinth_, B.Id), true);
		N += Dress(Draw.Boxes, From, { TEXT("Roof") }, Roof, Foot);
		N += Dress(Draw.Boxes, From, { TEXT("Lintel"), TEXT("Sill"), TEXT("Viga"), TEXT("Canale"), TEXT("Cornice"), TEXT("Boards") }, Trim, Foot);
		if (Trim.IsSet())
			for (int32 I = FMath::Max(LeafFrom, 0); I < Draw.Leaves.Num(); ++I)
			{
				FKitBox& L = Draw.Leaves[I].Box;
				if (L.Module != FName(TEXT("DoorLeaf"))) continue;
				L.Surface = Trim.Path; L.SurfaceMean = Trim.Mean; L.FootY = Foot; ++N;
			}
		return N;
	}

	bool Run(FS47TownPlan& Plan, AS47Web* Web)
	{
		S47TownKit::FKitDraw Draw;
		bool bOk = true;
		int32 Dressed = 0;
		for (const FS47MapBuilding& B : Plan.Map.Buildings)
		{
			const int32 From = Draw.Boxes.Num(), LeafFrom = Draw.Leaves.Num();
			bOk &= BuildBuilding(Plan, B, &Draw);
			Dressed += DressBuilding(Plan, B, Draw, From, LeafFrom);
		}
		const int32 N = S47TownKit::Draw(Web, Plan, TEXT("facade"), Draw);
		if (Dressed) UE_LOG(LogS47TownFacade, Display, TEXT("S47 TOWNMAP: %s facade: %d parts wear their style's surfaces"), *Plan.Map.Place, Dressed);
		UE_LOG(LogS47TownFacade, Display, TEXT("S47 TOWNMAP: %s facade: %d buildings, %d parts and %d leaves planned, %d drawn%s"), *Plan.Map.Place, Plan.Map.Buildings.Num(),
			Draw.Boxes.Num(), Draw.Leaves.Num(), N, bOk ? TEXT("") : TEXT(" (FAIL: see above)"));
		return bOk;
	}

	bool SelfTest(TArray<FString>& Lines)
	{
		bool bOk = true;
		const auto Check = [&Lines, &bOk](bool bPass, const FString& What) { Lines.Add(FString::Printf(TEXT("%s townfacade: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bPass; };
		const auto Contiguous = [](const TArray<FSlot>& S, double L)
		{
			if (S.IsEmpty() || FMath::Abs(S[0].S0) > 1e-9 || FMath::Abs(S.Last().S1 - L) > 1e-9) return false;
			for (int32 I = 0; I < S.Num(); ++I) { if (S[I].S1 < S[I].S0 - 1e-12) return false; if (I && FMath::Abs(S[I].S0 - S[I - 1].S1) > 1e-9) return false; }
			return true;
		};
		const auto Count = [](const TArray<FSlot>& S, EModule M) { int32 N = 0; for (const FSlot& X : S) N += X.Kind == M; return N; };
		TArray<FTerm> Def; FString Err;
		Check(Parse(DefaultGrammar(), Def, Err) && Def.Num() == 5 && !Def[0].bRepeat && Def[0].Choices[0] == EModule::Corner && Def[1].bRepeat && Def[1].Choices.Num() == 2
			&& Def[2].HasDoor() && !Def[2].bRepeat && Def[3].bRepeat && Def[4].Choices[0] == EModule::Corner, TEXT("the default grammar parses into [Corner] [Wall|Win]* [Door] [Wall|Win]* [Corner]"));
		{
			TArray<FTerm> T; FString E1, E2, E3, E4, E5;
			const bool b1 = Parse(TEXT("[Corner][Wal]"), T, E1), b2 = Parse(TEXT("[Corner"), T, E2), b3 = Parse(TEXT("[]"), T, E3), b4 = Parse(TEXT("x[Wall]"), T, E4), b5 = Parse(TEXT("[Door]*"), T, E5);
			TArray<FTerm> Sp; FString E6;
			const bool b6 = Parse(TEXT(" [ corner ] [ wall | window ] * "), Sp, E6);
			Check(!b1 && !b2 && !b3 && !b4 && !b5 && !E1.IsEmpty() && b6 && Sp.Num() == 2 && Sp[1].bRepeat && Sp[1].Choices.Contains(EModule::Win),
				TEXT("bad grammars are refused with a reason (unknown name, unclosed, empty, stray character, repeating door); spaces and any case are fine"));
		}
		FEdgeIn In; In.Length = 10; In.ModuleW = 1.6; In.CornerW = .6; In.Seed = 47;
		{
			FEdgeIn A = In; A.DoorAt = { 5 }; A.DoorW = { 1.24 };
			TArray<FSlot> S; FString E;
			const bool bX = Expand(Def, A, S, E);
			const FSlot* Dr = S.FindByPredicate([](const FSlot& X) { return X.Kind == EModule::Door; });
			Check(bX && Contiguous(S, 10) && Count(S, EModule::Door) == 1 && Dr && FMath::IsNearlyEqual(Dr->S0, 4.38) && FMath::IsNearlyEqual(Dr->S1, 5.62) && Dr->Door == 0
				&& S[0].Kind == EModule::Corner && FMath::IsNearlyEqual(S[0].S1, .6) && S.Last().Kind == EModule::Corner && S.Num() == 7,
				FString::Printf(TEXT("a 10 m edge with a door at 5 m: corner, 2 fill, the door at [4.38, 5.62], 2 fill, corner, contiguous (%d slots)"), S.Num()));
		}
		{
			TArray<FSlot> S; FString E;
			Check(Expand(Def, In, S, E) && Contiguous(S, 10) && Count(S, EModule::Door) == 0 && Count(S, EModule::Corner) == 2, TEXT("no door on the edge: the door term is dropped, the fill closes up"));
		}
		{
			FEdgeIn A = In; A.Length = 16; A.DoorAt = { 12, 4 }; A.DoorW = { 1.2, 1.2 };
			TArray<FSlot> S; FString E;
			const bool bX = Expand(Def, A, S, E);
			int32 Order = -1; bool bAt = true;
			for (const FSlot& X : S) if (X.Kind == EModule::Door) { bAt &= FMath::IsNearlyEqual((X.S0 + X.S1) * .5, A.DoorAt[X.Door]); bAt &= X.Door != Order; Order = X.Door; }
			Check(bX && Contiguous(S, 16) && Count(S, EModule::Door) == 2 && bAt, TEXT("two doors and one door term: both at their places (4 m and 12 m), the fill repeated between them"));
		}
		{
			FEdgeIn A = In; A.DoorAt = { 5 }; A.DoorW = { 1.24 }; A.bDoorsAsWindows = true;
			TArray<FSlot> S; FString E;
			const bool bX = Expand(Def, A, S, E);
			const FSlot* Over = S.FindByPredicate([](const FSlot& X) { return X.Door == 0; });
			Check(bX && Contiguous(S, 10) && Count(S, EModule::Door) == 0 && Over && Over->Kind == EModule::Win, TEXT("an upper floor: a window over the door"));
		}
		{
			FEdgeIn A = In; A.Length = 20; A.WinShare = 1; FEdgeIn Bw = A; Bw.WinShare = 0;
			TArray<FSlot> S1, S2, S3; FString E;
			Expand(Def, A, S1, E); Expand(Def, Bw, S2, E); Expand(Def, A, S3, E);
			bool bSame = S1.Num() == S3.Num(); for (int32 I = 0; bSame && I < S1.Num(); ++I) bSame &= S1[I].Kind == S3[I].Kind && S1[I].S0 == S3[I].S0;
			Check(Count(S1, EModule::Wall) == 0 && Count(S1, EModule::Win) > 0 && Count(S2, EModule::Win) == 0 && bSame,
				TEXT("the choice follows the window share (1: all windows, 0: all walls) and the same seed gives the same edge"));
		}
		{
			FEdgeIn A = In; A.Length = 1.0;
			TArray<FSlot> S; FString E;
			bool bPos = true;
			const bool bX = Expand(Def, A, S, E);
			for (const FSlot& X : S) bPos &= X.S1 >= X.S0;
			Check(bX && Contiguous(S, 1.0) && bPos && Count(S, EModule::Corner) == 2, TEXT("a 1 m edge: the corners shrink to fit, nothing negative"));
		}
		{
			FEdgeIn A = In; A.DoorAt = { 12, 5, 5.3 }; A.DoorW = { 1.2, 1.2, 1.2 };
			TArray<FSlot> S; FString E;
			const bool bX = Expand(Def, A, S, E);
			Check(!bX && !E.IsEmpty() && Contiguous(S, 10) && Count(S, EModule::Door) == 1, TEXT("a door off the edge and a door on another are left out and named; the edge still fills"));
		}
		{
			TArray<FTerm> NoDoor; FString E;
			Parse(TEXT("[Corner][Win|Wall]*[Corner]"), NoDoor, E);
			FEdgeIn A = In; A.DoorAt = { 3 }; A.DoorW = { 1.2 };
			TArray<FSlot> S;
			const bool bX = Expand(NoDoor, A, S, E);
			const FSlot* Dr = S.FindByPredicate([](const FSlot& X) { return X.Kind == EModule::Door; });
			Check(bX && Contiguous(S, 10) && Dr && FMath::IsNearlyEqual((Dr->S0 + Dr->S1) * .5, 3.), TEXT("a grammar without a door term still takes the map's door at its place"));
		}
		{
			// the adobe church's grammar: a buttress at each end, ButtressW wide, the door at its place between them
			TArray<FTerm> Ch; FString E;
			const bool bP = Parse(TEXT("[Buttress][Wall]*[Door][Wall]*[Buttress]"), Ch, E);
			FEdgeIn A = In; A.Length = 12; A.ButtressW = 1.1; A.DoorAt = { 6 }; A.DoorW = { 2.04 };
			TArray<FSlot> S;
			const bool bX = bP && Expand(Ch, A, S, E);
			const FSlot* Dr = S.FindByPredicate([](const FSlot& X) { return X.Kind == EModule::Door; });
			Check(bX && Contiguous(S, 12) && S.Num() > 2 && S[0].Kind == EModule::Buttress && S.Last().Kind == EModule::Buttress && FMath::IsNearlyEqual(S[0].S1, 1.1)
				&& Dr && FMath::IsNearlyEqual((Dr->S0 + Dr->S1) * .5, 6.) && FString(ModuleName(EModule::Buttress)) == TEXT("Buttress"),
				TEXT("[Buttress][Wall]*[Door][Wall]*[Buttress] parses; a 12 m edge: a 1.1 m buttress at each end, the door at 6 m"));
		}
		// a building on a slope (test ground y = 0.1 x): 10 by 8 m, two floors of adobe, the front door on edge 0, a back door on edge 2
		const auto House = [](const TCHAR* Style)
		{
			FS47MapBuilding B; B.Id = TEXT("b_test"); B.Style = Style; B.Floors = 2;
			B.Footprint = { FVector2D(0, 0), FVector2D(10, 0), FVector2D(10, 8), FVector2D(0, 8) };
			FS47MapDoor D0; D0.Edge = 0; D0.At = .5; FS47MapDoor D1; D1.Edge = 2; D1.At = .3; D1.Kind = TEXT("back");
			B.Doors = { D0, D1 }; B.Hides = { TEXT("inside_back"), TEXT("behind") };
			return B;
		};
		{
			FS47TownPlan Plan; Plan.Map.Place = TEXT("selftest"); Plan.TestGround = [](double X, double) { return .1 * X; };
			const FS47MapBuilding B = House(TEXT("adobe_flat"));
			S47TownKit::FKitDraw D;
			const bool bBuilt = BuildBuilding(Plan, B, &D);
			const FStyle St = Style(Plan, B.Style);
			const double FloorY = 1.0 + St.Plinth;
			bool bFloor = Plan.Floors.Num() > 0; for (const FS47PlanFloor& F : Plan.Floors) bFloor &= FMath::IsNearlyEqual(F.Y0, FloorY) && F.Y0 == F.Y1;
			Check(bBuilt && Plan.Fails.IsEmpty() && bFloor, FString::Printf(TEXT("the house stands on the highest ground under it plus its plinth (floor %.2f), %d floors laid, no fails (%d)"), FloorY, Plan.Floors.Num(), Plan.Fails.Num()));
			bool bDoors = Plan.Doors.Num() == 2;
			for (const FS47PlanDoor& Dr : Plan.Doors) bDoors &= !Dr.ColliderId.IsEmpty() && S47TownKit::IsOpen(Plan, Dr.Id) && Dr.bExterior;
			Check(bDoors && Plan.Links.Num() == 2 && FMath::IsNearlyEqual(Plan.Doors[0].At.X, 5.) && FMath::IsNearlyEqual(Plan.Doors[0].Out.Y, -1.),
				TEXT("two exterior doors in the walk data, open by default (two ways out), each linked to the front; the front door at (5, 0) facing out (-z)"));
			const auto Held = [&Plan](double X, double Z) { for (const FS47PlanBox& C : Plan.Colliders) if (C.bEnabled && X >= C.MinX && X <= C.MaxX && Z >= C.MinZ && Z <= C.MaxZ) return true; return false; };
			Check(Held(2, .2) && Held(10 - .2, 4) && Held(.2, 7.9) && !Held(5, .2) && !Held(5, 4),
				TEXT("the ground floor's walls hold the walker, the doorway and the room do not"));
			const bool bShut = S47TownKit::SetOpen(Plan, nullptr, Plan.Doors[0].Id, false) && Held(5, .2);
			S47TownKit::SetOpen(Plan, nullptr, Plan.Doors[0].Id, true);
			Check(bShut && !Held(5, .2), TEXT("the front door shuts and opens by its door state"));
			TSet<FName> Mods; for (const S47TownKit::FKitBox& K : D.Boxes) Mods.Add(K.Module);
			Check(Mods.Contains(TEXT("Viga")) && Mods.Contains(TEXT("Canale")) && Mods.Contains(TEXT("Parapet")) && Mods.Contains(TEXT("Glass")) && !Mods.Contains(TEXT("Plaster")) && D.Leaves.Num() == 2,
				FString::Printf(TEXT("adobe: vigas, canales, a parapet and windows, no plaster panels; two door leaves (%d parts)"), D.Boxes.Num()));
			int32 InHides = 0; for (const FS47PlanHide& H : Plan.Hides) InHides += S47TownMap::PointInPolygon(B.Footprint, H.Pos.X, H.Pos.Z);
			Check(Plan.Hides.Num() == 2 && InHides == 1, TEXT("the map's hides: inside_back inside the house, behind outside it"));
			FS47TownPlan Again; Again.Map.Place = TEXT("selftest"); Again.TestGround = Plan.TestGround;
			S47TownKit::FKitDraw D2; BuildBuilding(Again, B, &D2);
			bool bSame = D2.Boxes.Num() == D.Boxes.Num(); for (int32 I = 0; bSame && I < D.Boxes.Num(); ++I) bSame &= D.Boxes[I].Colour == D2.Boxes[I].Colour && D.Boxes[I].Module == D2.Boxes[I].Module;
			Check(bSame, TEXT("the same id builds the same facade again (fixed seed: windows and wear)"));
		}
		{
			FS47TownPlan Plan; Plan.Map.Place = TEXT("selftest"); Plan.TestGround = [](double, double) { return 0.; };
			S47TownKit::FKitDraw D;
			const bool bBuilt = BuildBuilding(Plan, House(TEXT("stucco_flat")), &D);
			TSet<FName> Mods; for (const S47TownKit::FKitBox& K : D.Boxes) Mods.Add(K.Module);
			Check(bBuilt && Mods.Contains(TEXT("Plaster")) && Mods.Contains(TEXT("Cornice")) && !Mods.Contains(TEXT("Viga")), TEXT("stucco: plaster panels and a cornice, no vigas"));
		}
		{
			// a church: buttresses drawn and holding the walker just outside each end of each wall, its doors still open
			FS47TownPlan Plan; Plan.Map.Place = TEXT("selftest"); Plan.TestGround = [](double, double) { return 0.; };
			FS47MapBuilding B = House(TEXT("adobe_flat")); B.Floors = 1; B.Grammar = TEXT("[Buttress][Wall]*[Door][Wall]*[Buttress]");
			S47TownKit::FKitDraw D;
			const bool bBuilt = BuildBuilding(Plan, B, &D);
			int32 Buttresses = 0; for (const S47TownKit::FKitBox& K : D.Boxes) Buttresses += K.Module == FName(TEXT("Buttress"));
			const auto Held = [&Plan](double X, double Z) { for (const FS47PlanBox& C : Plan.Colliders) if (C.bEnabled && X >= C.MinX && X <= C.MaxX && Z >= C.MinZ && Z <= C.MaxZ) return true; return false; };
			Check(bBuilt && Plan.Fails.IsEmpty() && Plan.Doors.Num() == 2 && Buttresses == 16 && Held(.5, -.4) && !Held(5, -.4),
				FString::Printf(TEXT("a buttressed building: two doors, 8 buttresses of two parts each (%d), their feet hold the walker out of the face, the doorway does not"), Buttresses));
		}
		{
			FS47TownPlan Plan; Plan.Map.Place = TEXT("selftest"); Plan.TestGround = [](double, double) { return 0.; };
			FS47MapBuilding R = House(TEXT("adobe_flat")); R.Remodel = TEXT("no_such_contract");
			FS47MapBuilding Bad = House(TEXT("adobe_flat")); Bad.Footprint.SetNum(2);
			FS47MapBuilding BadG = House(TEXT("adobe_flat")); BadG.Grammar = TEXT("[Corner][Tower]*");
			S47TownKit::FKitDraw D;
			const bool bR = BuildBuilding(Plan, R, &D), bB = BuildBuilding(Plan, Bad, &D), bG = BuildBuilding(Plan, BadG, &D);
			Check(!bR && !bB && !bG && Plan.Fails.Num() == 3 && D.Boxes.IsEmpty() && Plan.Doors.IsEmpty(),
				TEXT("an unknown remodel contract, a two-point footprint and a bad grammar fail by name and draw nothing"));
		}
		return bOk;
	}
}

namespace
{
	const S47TownMap::FRegistrar GFacadeTool(S47TownMap::Facade, TEXT("facade"), [](FS47TownPlan& Plan, AS47Web* Web) { return S47TownFacade::Run(Plan, Web); });

	FAutoConsoleCommand GFacadeSelfTest(TEXT("s47.townmap.SelfTestFacade"), TEXT("PCG-CALICHE-20261123: the facade tool's self-test (grammar, expansion, a house on a slope)."),
		FConsoleCommandDelegate::CreateLambda([]
		{
			TArray<FString> Lines;
			const bool bOk = S47TownFacade::SelfTest(Lines);
			for (const FString& L : Lines) UE_LOG(LogS47TownFacade, Display, TEXT("S47 TOWNMAP SELFTEST %s"), *L);
			UE_LOG(LogS47TownFacade, Display, TEXT("S47 TOWNMAP SELFTEST townfacade: %s (%d lines)"), bOk ? TEXT("ALL PASS") : TEXT("FAILED"), Lines.Num());
		}));
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47TownFacadeTest, "S47.TownMap.Facade", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FS47TownFacadeTest::RunTest(const FString&)
{
	TArray<FString> Lines;
	const bool bOk = S47TownFacade::SelfTest(Lines);
	for (const FString& L : Lines) { if (L.StartsWith(TEXT("FAIL"))) AddError(L); else AddInfo(L); }
	return bOk;
}
#endif
