#include "S47TownMapDev.h"
#include "S47DevEvents.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Json.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Three.h"
#include "S47TownWalk.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Containers/Ticker.h"
#include "DrawDebugHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownMapDev, Log, All);

namespace S47TownMapDevLocal
{
	using namespace S47TownMapDev;

	const TCHAR* const Group = TEXT("Town map (M4)");
	const TCHAR* const DefaultPlace = TEXT("mesa_hamlet");   // Ladera; its map file is Config/TownMap/mesa_hamlet.json
	constexpr double FarCm = 15000.0;     // markers farther than this from the eye are not drawn
	constexpr int32 MaxDrawn = 250;

	struct FDraw { FVector At = FVector::ZeroVector; FString Label; bool bSel = false; };

	struct FState
	{
		TWeakObjectPtr<US47Main> Main;
		FString Place;
		bool bMarkers = false, bHaveSel = false, bStale = true;
		TSet<FString> Dirty;   // places with edits not yet written: kept per place, so walking to another place does not drop them
		bool IsDirty(const FString& P) const { return Dirty.Contains(P); }
		FPoint Sel;
		TSet<FString> BackedUp;
		TArray<FDraw> Cache;
		FString CacheArea;
		double AreaCheck = 0;
		FTSTicker::FDelegateHandle Tick;
		bool bMarkersBack = false;   // PCG-LOOK-20261123: a shot hid the markers; they come back after its picture
		int32 ShotGen = 0;           // the shot now (a later shot's picture is not spoiled by an earlier one's restore)
	};
	FState& St() { static FState S; return S; }

	bool Dev(const US47Main* M) { return M && M->Flow && M->Flow->bDevRun; }

	void Tell(US47Main* M, bool bOk, const FString& Text, float Seconds = 7.f)
	{
		if (M && M->UI) M->UI->Toast((bOk ? FString() : FString(TEXT("Not done: "))) + Text, Seconds);
		UE_LOG(LogS47TownMapDev, Display, TEXT("S47: F10 town map %s: %s"), bOk ? TEXT("ok") : TEXT("refused"), *Text);
	}

	bool PlayerRoad(const US47Main* M, double& X, double& Z)
	{
		if (!M || !M->Web || !M->Player) return false;
		return S47OpenLand::RoadOf(M->Web->Area(), M->Player->Pos.X, M->Player->Pos.Z, X, Z);
	}

	// The place the player is nearest, else the first built.
	FString ChoosePlace(const US47Main* M)
	{
		const TArray<FString> Built = S47TownMap::BuiltPlaces();
		if (Built.IsEmpty()) return FString();
		double Px = 0, Pz = 0;
		if (Built.Num() == 1 || !PlayerRoad(M, Px, Pz)) return Built[0];
		FString Best = Built[0];
		double BestD = TNumericLimits<double>::Max();
		for (const FString& Place : Built)
		{
			const FS47TownPlan* P = S47TownMap::Plan(Place);
			if (!P) continue;
			TArray<FPoint> Pts;
			ListPoints(P->Map, Pts);
			const int32 N = Nearest(Pts, Px, Pz);
			if (N < 0) continue;
			const double D = FVector2D::DistSquared(FVector2D(Pts[N].X, Pts[N].Z), FVector2D(Px, Pz));
			if (D < BestD) { BestD = D; Best = Place; }
		}
		return Best;
	}

	FS47TownPlan* Current(US47Main* M, FString& Why)
	{
		St().Main = M;
		if (!M || !M->Web) { Why = TEXT("no game"); return nullptr; }
		if (!S47TownMap::Enabled()) { Why = TEXT("s47.townmap.Enable is 0: the town is as in 0.9.193 (\"Build Ladera now\" switches it on in a developer run)"); return nullptr; }
		const FString Place = ChoosePlace(M);
		FS47TownPlan* P = Place.IsEmpty() ? nullptr : S47TownMap::Plan(Place);
		if (!P) { Why = TEXT("no place is built (s47.townmap.Place.<id> 0, or its map did not load: see the S47 TOWNMAP lines)"); return nullptr; }
		if (St().Place != Place) { St().Place = Place; St().bHaveSel = false; St().bStale = true; }
		return P;
	}

	// ---- the markers
	void Rebuild(US47Main* M)
	{
		FState& S = St();
		S.bStale = false;
		S.Cache.Reset();
		S.CacheArea = M && M->Web ? M->Web->Area() : FString();
		const FS47TownPlan* P = S47TownMap::Plan(S.Place);
		if (!P || !M || !M->Web) return;
		TArray<FPoint> Pts;
		ListPoints(P->Map, Pts);
		S.Cache.Reserve(Pts.Num());
		for (const FPoint& Pt : Pts)
		{
			FDraw& D = S.Cache.AddDefaulted_GetRef();
			const FVector Area = S47OpenLand::FromRoad(S.CacheArea, Pt.X, Pt.Z);
			const double Y = Pt.bHasY ? Pt.Y : P->OnY(Pt.Id, Pt.X, Pt.Z);
			D.At = S47Three::ToUE(Area.X, (FMath::IsFinite(Y) ? Y : 0.0) + 0.2, Area.Z);
			D.Label = Pt.Label;
			D.bSel = S.bHaveSel && S.Sel.Kind == Pt.Kind && S.Sel.Id == Pt.Id && S.Sel.Index == Pt.Index;
		}
	}

	bool TickMarkers(float Dt)
	{
		FState& S = St();
		US47Main* M = S.Main.Get();
		if (!S.bMarkers || !M || !M->Web || !M->Player) { S.bMarkers = false; S.Tick.Reset(); return false; }
		UWorld* World = M->Web->GetWorld();
		if (!World) return true;
		S.AreaCheck -= Dt;
		if (S.AreaCheck <= 0) { S.AreaCheck = 1.0; if (S.CacheArea != M->Web->Area()) S.bStale = true; }
		if (S.bStale) Rebuild(M);
		const FVector Cam = S47Three::ToUE(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z);
		constexpr float Arm = 30.f;
		int32 Drawn = 0;
		for (const FDraw& D : S.Cache)
		{
			if (Drawn >= MaxDrawn) break;
			if (FVector::DistSquared(D.At, Cam) > FarCm * FarCm) continue;
			++Drawn;
			const FColor Colour = D.bSel ? FColor::Yellow : FColor::Magenta;
			const float A = D.bSel ? Arm * 2.f : Arm;
			DrawDebugLine(World, D.At - FVector(A, 0, 0), D.At + FVector(A, 0, 0), Colour, false, -1.f, 0, 3.f);
			DrawDebugLine(World, D.At - FVector(0, A, 0), D.At + FVector(0, A, 0), Colour, false, -1.f, 0, 3.f);
			DrawDebugLine(World, D.At - FVector(0, 0, A), D.At + FVector(0, 0, A), Colour, false, -1.f, 0, 3.f);
			DrawDebugString(World, D.At + FVector(0, 0, 45), D.Label, nullptr, Colour, 0.f, true, 1.1f);
		}
		return true;
	}

	void SetMarkers(US47Main* M, bool bOn)
	{
		FState& S = St();
		S.Main = M;
		S.bMarkers = bOn;
		S.bStale = true;
		if (bOn && !S.Tick.IsValid()) S.Tick = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&TickMarkers), 0.f);
	}

	// ---- editing
	bool Editable(US47Main* M, FS47TownPlan*& P)
	{
		FString Why;
		P = Current(M, Why);
		if (!P) { Tell(M, false, Why); return false; }
		if (!Dev(M)) { Tell(M, false, TEXT("editing the map needs a developer run, where nothing is saved. F10, Run the night, Go to a test run.")); return false; }
		return true;
	}

	bool Selected(US47Main* M, const FS47TownPlan* P)
	{
		if (!St().bHaveSel) { Tell(M, false, FString::Printf(TEXT("%s: no point picked: \"Pick nearest point\" first"), *P->Map.Place)); return false; }
		return true;
	}

	void MoveBy(US47Main* M, double Forward, double Right)
	{
		FS47TownPlan* P = nullptr;
		if (!Editable(M, P) || !Selected(M, P) || !M->Player) return;
		const double Yaw = M->Player->Yaw;
		const FVector2D F(-FMath::Sin(Yaw), -FMath::Cos(Yaw)), R(FMath::Cos(Yaw), -FMath::Sin(Yaw));   // north is -z; the walker's yaw 0 faces north
		const FVector2D D = F * Forward + R * Right;
		if (!MovePoint(P->Map, St().Sel, D.X, D.Y)) { Tell(M, false, FString::Printf(TEXT("%s is no longer in the map"), *St().Sel.Label)); St().bHaveSel = false; return; }
		TArray<FPoint> Pts;
		ListPoints(P->Map, Pts);
		for (const FPoint& Pt : Pts) if (Pt.Kind == St().Sel.Kind && Pt.Id == St().Sel.Id && Pt.Index == St().Sel.Index) { St().Sel = Pt; break; }
		St().Dirty.Add(St().Place);
		St().bStale = true;
		Tell(M, true, FString::Printf(TEXT("%s moved to x %.2f z %.2f. \"Regenerate place\" builds it."), *St().Sel.Label, St().Sel.X, St().Sel.Z), 5.f);
	}

	void RaiseBy(US47Main* M, double DY)
	{
		FS47TownPlan* P = nullptr;
		if (!Editable(M, P) || !Selected(M, P)) return;
		FString Said;
		if (!RaiseLevel(P->Map, St().Sel, DY, Said)) { Tell(M, false, Said); return; }
		St().Dirty.Add(St().Place);
		St().bStale = true;
		Tell(M, true, Said + TEXT(". \"Regenerate place\" builds it."), 5.f);
	}

	void Pick(US47Main* M)
	{
		FString Why;
		FS47TownPlan* P = Current(M, Why);
		if (!P) { Tell(M, false, Why); return; }
		double Px = 0, Pz = 0;
		if (!PlayerRoad(M, Px, Pz)) { Tell(M, false, TEXT("stand in the road's area (or SARO's): the map's points are road-local")); return; }
		TArray<FPoint> Pts;
		ListPoints(P->Map, Pts);
		const int32 N = Nearest(Pts, Px, Pz);
		if (N < 0) { Tell(M, false, FString::Printf(TEXT("%s has no points"), *P->Map.Place)); return; }
		St().Sel = Pts[N];
		St().bHaveSel = true;
		St().bStale = true;
		Tell(M, true, FString::Printf(TEXT("picked %s at x %.2f z %.2f, %.1f m away"), *Pts[N].Label, Pts[N].X, Pts[N].Z, FVector2D::Distance(FVector2D(Pts[N].X, Pts[N].Z), FVector2D(Px, Pz))), 6.f);
	}

	void CheckPlace(US47Main* M)
	{
		FString Why;
		FS47TownPlan* P = Current(M, Why);
		if (!P) { Tell(M, false, Why); return; }
		const TArray<S47TownWalk::FRuleResult> Rs = S47TownWalk::Check(*P);
		int32 Pass = 0, Fail = 0;
		FString First;
		for (const S47TownWalk::FRuleResult& R : Rs)
		{
			if (R.Ok()) { ++Pass; UE_LOG(LogS47TownMapDev, Display, TEXT("S47 TOWNMAP CHECK: %s PASS %s (%d checked)"), *P->Map.Place, *R.Rule, R.Checked); continue; }
			++Fail;
			UE_LOG(LogS47TownMapDev, Display, TEXT("S47 TOWNMAP CHECK: %s FAIL %s (%d of %d broken)"), *P->Map.Place, *R.Rule, R.Ids.Num(), R.Checked);
			for (int32 I = 0; I < R.Ids.Num(); ++I)
			{
				UE_LOG(LogS47TownMapDev, Display, TEXT("S47 TOWNMAP FAIL: %s %s walk/%s: %s"), *P->Map.Place, *R.Ids[I], *R.Rule, *R.Whys[I]);
				if (First.Len() < 220) First += FString::Printf(TEXT("%s%s %s"), First.IsEmpty() ? TEXT("") : TEXT("; "), *R.Rule, *R.Ids[I]);
			}
		}
		Tell(M, Fail == 0, FString::Printf(TEXT("Check %s: %d rules PASS, %d FAIL%s"), *P->Map.Place, Pass, Fail, Fail ? *(TEXT(" (") + First + TEXT(")")) : TEXT("")), 10.f);
	}

	// ---- the shot list
	// A hour of day, as the dev lines do it: the clock goes forward to it, never back.
	void ToHour(US47Main* M, double Hour)
	{
		if (!M || !M->IsFreeform() || !M->Freeform || !M->Freeform->Active()) return;
		FS47FreeformSession* F = M->Freeform.Get();
		const double Now = FMath::Fmod(F->Clock(), 86400.0);
		const double Here = Now / 3600.0;
		if (FMath::Abs(Here - Hour) < 0.5) return;
		F->TestAdvance(FMath::Fmod(Hour * 3600.0 - Now + 86400.0, 86400.0));
	}

	struct FShotSpot { FVector2D Eye = FVector2D::ZeroVector, Look = FVector2D::ZeroVector; bool bOk = false; FString Name; double Pitch = -0.04; };

	// PCG-LOOK-20261123: where one may stand for a picture: not in or within a metre of a building, not on a wall's line, and on the
	// map's land one walks (a road, a lot, a terrace) or on ground that is not steeper than one climbs (a rise of 0.6 in a metre).
	bool Walkable(const FS47TownPlan& P, const FVector2D& E)
	{
		for (const FS47MapBuilding& B : P.Map.Buildings)
			if (B.Footprint.Num() >= 3 && (S47TownMap::PointInPolygon(B.Footprint, E.X, E.Y) || S47TownMap::DistToPolygonEdge(B.Footprint, E.X, E.Y) < 1.0)) return false;
		for (const FS47MapWall& W : P.Map.Walls)
			for (int32 I = 0; I + 1 < W.Points.Num() + (W.bClosed ? 1 : 0); ++I)
			{
				const FVector2D A = W.Points[I].XZ(), B = W.Points[(I + 1) % W.Points.Num()].XZ(), AB = B - A;
				const double T = AB.SizeSquared() > 0 ? FMath::Clamp(FVector2D::DotProduct(E - A, AB) / AB.SizeSquared(), 0., 1.) : 0.;
				if (FVector2D::Distance(E, A + AB * T) < 0.8) return false;
			}
		for (const FS47MapTerrace& T : P.Map.Terraces) if (S47TownMap::PointInPolygon(T.Polygon, E.X, E.Y)) return S47TownMap::DistToPolygonEdge(T.Polygon, E.X, E.Y) > 0.5;
		for (const FS47MapLot& L : P.Map.Lots) if (S47TownMap::PointInPolygon(L.Polygon, E.X, E.Y)) return true;
		for (const FS47MapRoad& R : P.Map.Roads) if (P.RoadNearest(R.Id, E.X, E.Y).Dist <= P.RoadHalf(R.Id)) return true;
		const double G = P.GroundY(E.X, E.Y);
		for (const FVector2D& D : { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) })
			if (FMath::Abs(P.GroundY(E.X + D.X, E.Y + D.Y) - G) > 0.6) return false;
		return FMath::IsFinite(G);
	}
	// The height one stands at there: a terrace's or a lot's level, a road's, else the ground.
	double StandY(const FS47TownPlan& P, const FVector2D& E)
	{
		for (const FS47MapTerrace& T : P.Map.Terraces) if (S47TownMap::PointInPolygon(T.Polygon, E.X, E.Y)) return P.OnY(T.Id, E.X, E.Y);
		for (const FS47MapLot& L : P.Map.Lots) if (S47TownMap::PointInPolygon(L.Polygon, E.X, E.Y)) return P.OnY(L.Id, E.X, E.Y);
		for (const FS47MapRoad& R : P.Map.Roads) if (P.RoadNearest(R.Id, E.X, E.Y).Dist <= P.RoadHalf(R.Id)) return P.OnY(R.Id, E.X, E.Y);
		return P.GroundY(E.X, E.Y);
	}
	// The eye that sees a whole element: its plan points Pts and its heights YLo..YHi fitted into a 60 degree view with 15 % margin,
	// standing back from it toward Toward (the road side). The direction to the road first, then turned up to 60 degrees either way,
	// then a little nearer, until the spot is walkable (Walkable). The pitch looks at the element's middle height. False: none found.
	bool FitView(const FS47TownPlan& P, const TArray<FVector2D>& Pts, double YLo, double YHi, const FVector2D& Toward, FShotSpot& S)
	{
		if (Pts.IsEmpty()) return false;
		const FBox2D Bx = S47TownMap::Bounds(Pts);
		const FVector2D C = Bx.GetCenter();
		const FVector2D T0 = Toward.IsNearlyZero() ? FVector2D(-1, 0) : Toward.GetSafeNormal();
		constexpr double TanHalf = 0.5773502691896258, Margin = 1.15, EyeH = 1.62;   // tan(30 degrees)
		for (const double Near : { 1.0, 0.85, 0.7 })
			for (const double Deg : { 0., 20., -20., 40., -40., 60., -60. })
			{
				const double R = FMath::DegreesToRadians(Deg);
				const FVector2D Dir(T0.X * FMath::Cos(R) - T0.Y * FMath::Sin(R), T0.X * FMath::Sin(R) + T0.Y * FMath::Cos(R)), Side(-Dir.Y, Dir.X);
				double Across = 0, Depth = 0;
				for (const FVector2D& Q : Pts) { Across = FMath::Max(Across, FMath::Abs(FVector2D::DotProduct(Q - C, Side))); Depth = FMath::Max(Depth, FVector2D::DotProduct(Q - C, Dir)); }
				const double HalfH = FMath::Max(YHi - YLo, 0.) * .5;
				const double D = FMath::Clamp((Depth + FMath::Max(Across, HalfH) * Margin / TanHalf) * Near, 6.0, 70.0);
				const FVector2D E = C + Dir * D;
				if (!Walkable(P, E)) continue;
				const double Ey = StandY(P, E) + EyeH;
				S.Eye = E; S.Look = C;
				S.Pitch = FMath::Clamp(FMath::Atan2((YLo + YHi) * .5 - Ey, D), -0.35, 0.35);
				return true;
			}
		return false;
	}

	FShotSpot ShotSpot(const FS47TownPlan& P, int32 Which)
	{
		FShotSpot S;
		const auto NearRoad = [&P](const FVector2D& To, FVector2D& OutAt)
		{
			double BestD = TNumericLimits<double>::Max();
			bool bAny = false;
			for (const FS47MapRoad& R : P.Map.Roads)
			{
				const FS47TownPlan::FNear N = P.RoadNearest(R.Id, To.X, To.Y);
				if (N.Dist < BestD) { BestD = N.Dist; OutAt = P.RoadAt(R.Id, N.S); bAny = true; }
			}
			return bAny;
		};
		const auto Middle = [](const TArray<FVector2D>& Pts) { FVector2D Sum = FVector2D::ZeroVector; for (const FVector2D& V : Pts) Sum += V; return Pts.Num() ? Sum / double(Pts.Num()) : FVector2D::ZeroVector; };
		switch (Which)
		{
		case 0: case 1:
			if (P.Map.Roads.IsEmpty()) break;
			{
				const FS47MapRoad& R = P.Map.Roads[0];
				const bool bUp = Which == 0;
				S.Eye = P.RoadAt(R.Id, bUp ? 3.0 : R.Length - 3.0);
				S.Look = P.RoadAt(R.Id, bUp ? FMath::Min(R.Length, 45.0) : FMath::Max(0.0, R.Length - 45.0));
				S.Name = bUp ? TEXT("road-up") : TEXT("road-down");
				S.bOk = true;
			}
			break;
		case 2:
			if (P.Map.Terraces.IsEmpty()) break;
			{
				const FVector2D C = Middle(P.Map.Terraces[0].Polygon);
				if (NearRoad(C, S.Eye)) { S.Look = C; S.Name = TEXT("terrace"); S.bOk = true; }
			}
			break;
		case 3:
			if (P.Map.Stairs.IsEmpty()) break;
			{
				const FS47MapStair& St0 = P.Map.Stairs[0];
				const FVector2D Dir = (St0.To - St0.From).GetSafeNormal();
				S.Eye = St0.From - Dir * 4.0; S.Look = St0.To; S.Name = TEXT("stair"); S.bOk = true;
			}
			break;
		case 4:
			if (P.Map.Buildings.IsEmpty()) break;
			{
				// PCG-LOOK-20261123: back far enough to see the whole building (it stood 14 m from the middle: one flat wall filled the frame)
				const FS47MapBuilding& B = P.Map.Buildings[0];
				const FVector2D C = Middle(B.Footprint);
				FVector2D Road;
				if (!NearRoad(C, Road)) break;
				const FS47MapStyle* St0 = P.Style(TEXT("buildings"), B.Style);
				double Lo = P.GroundY(C.X, C.Y);
				if (!B.On.IsEmpty()) { const double Y = P.OnY(B.On, C.X, C.Y); if (FMath::IsFinite(Y)) Lo = Y; }
				const double Hi = Lo + (St0 ? St0->N(TEXT("plinth"), .25) : .25) + FMath::Clamp(B.Floors, 1, 6) * (St0 ? St0->N(TEXT("floor_h"), 3.0) : 3.0)
					+ (St0 ? St0->N(TEXT("parapet"), .6) : .6);
				S.Name = TEXT("building");
				S.bOk = FitView(P, B.Footprint, Lo, Hi, Road - C, S);
				if (!S.bOk) { S.Eye = FVector2D::Distance(Road, C) > 14.0 ? C + (Road - C).GetSafeNormal() * 14.0 : Road; S.Look = C; S.bOk = true; }
			}
			break;
		default:
			if (P.Map.Walls.IsEmpty() || P.Map.Walls[0].Points.Num() < 2) break;
			{
				// PCG-LOOK-20261123: the whole wall (a yard wall's whole ring) in view, from the road side (it stood 6 m off its middle)
				const FS47MapWall& W = P.Map.Walls[0];
				TArray<FVector2D> Pts; for (const FS47MapPt& Q : W.Points) Pts.Add(Q.XZ());
				const FVector2D C = S47TownMap::Bounds(Pts).GetCenter();
				double Lo = TNumericLimits<double>::Max();
				for (const FS47MapPt& Q : W.Points)
				{
					double Y = !W.On.IsEmpty() ? P.OnY(W.On, Q.X, Q.Z) : (Q.bHasY ? Q.Y : P.GroundY(Q.X, Q.Z));
					if (!FMath::IsFinite(Y)) Y = P.GroundY(Q.X, Q.Z);
					Lo = FMath::Min(Lo, Y);
				}
				FVector2D Road;
				const FVector2D Toward = NearRoad(C, Road) ? Road - C : FVector2D(-1, 0);
				S.Name = TEXT("wall");
				S.bOk = FitView(P, Pts, Lo, Lo + FMath::Max(W.Height, .3), Toward, S);
				if (!S.bOk)
				{
					const FVector2D A = Pts[0], B = Pts.Last(), Mid = (A + B) * 0.5;
					const FVector2D Dir = (B - A).GetSafeNormal(), Side(-Dir.Y, Dir.X);
					S.Eye = Mid + Side * 6.0; S.Look = Mid; S.bOk = true;
				}
			}
			break;
		}
		return S;
	}

	S47TownMapDev::FStager& Stager() { static S47TownMapDev::FStager S; return S; }

	void Shot(US47Main* M, int32 Which, bool bNight, bool bStaged = false)
	{
		FString Why;
		FS47TownPlan* P = Current(M, Why);
		if (!P) { Tell(M, false, Why); return; }
		// PCG-LOOK-20261123: the magenta markers out of the picture (back after it, if they were on)
		const int32 Gen = ++St().ShotGen;
		if (St().bMarkers) { St().bMarkersBack = true; SetMarkers(M, false); }
		// Not on the place's land yet: walk there first (the F10 sweep starts at SARO), then shoot.
		if (!bStaged && Stager() && M->Web && M->Web->Area() != TEXT("diner") && P->Map.Area == TEXT("road"))
		{
			const FShotSpot S0 = ShotSpot(*P, Which);
			if (S0.bOk) { Stager()(S0.Eye, S0.Look, [M, Which, bNight] { Shot(M, Which, bNight, true); }); return; }
		}
		if (!M->Player || !M->World) { Tell(M, false, TEXT("no player")); return; }
		const FShotSpot S = ShotSpot(*P, Which);
		if (!S.bOk) { Tell(M, false, FString::Printf(TEXT("%s has nothing for this shot (no such element in its map)"), *P->Map.Place)); return; }
		const FString AreaNow = M->Web->Area();
		double Rx = 0, Rz = 0;
		if (AreaNow != P->Map.Area && !(AreaNow == TEXT("diner") && P->Map.Area == TEXT("road"))) { Tell(M, false, FString::Printf(TEXT("%s's walk area is %s: be in it first (you are in %s)"), *P->Map.Place, *P->Map.Area, *AreaNow)); return; }
		if (!S47OpenLand::RoadOf(AreaNow, 0, 0, Rx, Rz)) { Tell(M, false, TEXT("this area is not on the road's land")); return; }
		if (M->World->bDriving) M->World->StopDriving();
		ToHour(M, bNight ? 23.0 : 15.5);
		const FVector Eye = S47OpenLand::FromRoad(AreaNow, S.Eye.X, S.Eye.Y), Look = S47OpenLand::FromRoad(AreaNow, S.Look.X, S.Look.Y);
		const FVector2D D(Look.X - Eye.X, Look.Z - Eye.Z);
		M->Player->Place(Eye.X, Eye.Z, FMath::Atan2(-D.X, -D.Y));
		M->Player->Pitch = S.Pitch;
		const FString Name = FString::Printf(TEXT("townmap-%s-%s-%s"), *P->Map.Place, *S.Name, bNight ? TEXT("night") : TEXT("day"));
		FString SweepDir;
		const bool bSweep = FParse::Value(FCommandLine::Get(), TEXT("-S47DevSweep="), SweepDir) && !SweepDir.IsEmpty();
		if (bSweep)
		{
			const FString Path = SweepDir / (Name + TEXT(".png"));
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Path](float) { FScreenshotRequest::RequestScreenshot(Path, true, false); return false; }), 2.5f);
		}
		// the markers back after the picture (a second after it is taken; 8 s when no sweep takes one), unless another shot came since
		if (St().bMarkersBack)
		{
			const TWeakObjectPtr<US47Main> Wm(M);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Wm, Gen](float)
			{
				FState& S = St();
				if (S.ShotGen != Gen || !S.bMarkersBack) return false;
				S.bMarkersBack = false;
				if (US47Main* Mm = Wm.Get()) SetMarkers(Mm, true);
				return false;
			}), bSweep ? 3.5f : 8.f);
		}
		Tell(M, true, FString::Printf(TEXT("%s: %s, %s, from x %.1f z %.1f toward x %.1f z %.1f"), *P->Map.Place, *S.Name, bNight ? TEXT("23:00") : TEXT("15:30"), S.Eye.X, S.Eye.Y, S.Look.X, S.Look.Y), 8.f);
	}

	// ---- JSON patch helpers
	struct FIn { double X = 0, Z = 0, Y = 0; bool bHasY = false; };

	double R3(double V) { return FMath::RoundToDouble(V * 1000.0) / 1000.0; }
	bool Near(double A, double B) { return FMath::Abs(A - B) <= 0.0006; }

	bool ReadPt(const TSharedPtr<FJsonValue>& V, double& X, double& Z, double& Y, bool& bY)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!V.IsValid() || !V->TryGetArray(A) || A->Num() < 2) return false;
		X = (*A)[0]->AsNumber(); Z = (*A)[1]->AsNumber();
		bY = A->Num() >= 3;
		Y = bY ? (*A)[2]->AsNumber() : 0.0;
		return true;
	}

	TSharedPtr<FJsonValue> MakePt(double X, double Z, double Y, bool bY)
	{
		TArray<TSharedPtr<FJsonValue>> A;
		A.Add(MakeShared<FJsonValueNumber>(R3(X)));
		A.Add(MakeShared<FJsonValueNumber>(R3(Z)));
		if (bY) A.Add(MakeShared<FJsonValueNumber>(R3(Y)));
		return MakeShared<FJsonValueArray>(A);
	}

	// A list of points [[x, z] or [x, z, y]] in the element: the entries that did not move keep the file's own text; bKeepY: a point of a
	// polygon (the map holds no y for it) keeps the y the file gave it.
	void PatchList(const S47J::FObj& El, const TCHAR* Key, const TArray<FIn>& In, bool bKeepY)
	{
		const TArray<TSharedPtr<FJsonValue>> Old = S47J::Arr(El, Key);
		TArray<TSharedPtr<FJsonValue>> New;
		bool bChanged = Old.Num() != In.Num();
		for (int32 I = 0; I < In.Num(); ++I)
		{
			double Ox = 0, Oz = 0, Oy = 0;
			bool bOy = false;
			const bool bHave = I < Old.Num() && ReadPt(Old[I], Ox, Oz, Oy, bOy);
			const bool bY = In[I].bHasY || (bKeepY && bHave && bOy);
			const double Y = In[I].bHasY ? In[I].Y : (bKeepY && bHave ? Oy : 0.0);
			if (bHave && Near(Ox, In[I].X) && Near(Oz, In[I].Z) && bOy == bY && (!bY || Near(Oy, Y))) New.Add(Old[I]);
			else { New.Add(MakePt(In[I].X, In[I].Z, Y, bY)); bChanged = true; }
		}
		if (bChanged) El->SetArrayField(Key, New);
	}

	void PatchFlat(const S47J::FObj& El, const TCHAR* Key, double X, double Z)
	{
		const TArray<double> Old = S47J::Nums(El, Key);
		if (Old.Num() >= 2 && Near(Old[0], X) && Near(Old[1], Z)) return;
		TArray<TSharedPtr<FJsonValue>> A;
		A.Add(MakeShared<FJsonValueNumber>(R3(X)));
		A.Add(MakeShared<FJsonValueNumber>(R3(Z)));
		El->SetArrayField(Key, A);
	}

	TArray<FIn> InOf(const TArray<FS47MapPt>& Pts) { TArray<FIn> Out; for (const FS47MapPt& P : Pts) { FIn I; I.X = P.X; I.Z = P.Z; I.Y = P.Y; I.bHasY = P.bHasY; Out.Add(I); } return Out; }
	TArray<FIn> InOf(const TArray<FVector2D>& Pts) { TArray<FIn> Out; for (const FVector2D& P : Pts) { FIn I; I.X = P.X; I.Z = P.Y; Out.Add(I); } return Out; }
}

namespace S47TownMapDev
{
using namespace S47TownMapDevLocal;

void ListPoints(const FS47TownMapData& Map, TArray<FPoint>& Out)
{
	Out.Reset();
	const auto Put = [&Out](EKind K, const TCHAR* Tag, const FString& Id, int32 I, double X, double Z, double Y, bool bHasY)
	{
		FPoint& P = Out.AddDefaulted_GetRef();
		P.Kind = K; P.Id = Id; P.Index = I; P.X = X; P.Z = Z; P.Y = Y; P.bHasY = bHasY;
		P.Label = FString::Printf(TEXT("%s:%s#%d"), Tag, *Id, I);
	};
	for (const FS47MapRoad& R : Map.Roads) for (int32 I = 0; I < R.Points.Num(); ++I) Put(EKind::Road, TEXT("road"), R.Id, I, R.Points[I].X, R.Points[I].Z, R.Points[I].Y, R.Points[I].bHasY);
	for (const FS47MapLot& L : Map.Lots) for (int32 I = 0; I < L.Polygon.Num(); ++I) Put(EKind::Lot, TEXT("lot"), L.Id, I, L.Polygon[I].X, L.Polygon[I].Y, 0, false);
	for (const FS47MapTerrace& T : Map.Terraces) for (int32 I = 0; I < T.Polygon.Num(); ++I) Put(EKind::Terrace, TEXT("terrace"), T.Id, I, T.Polygon[I].X, T.Polygon[I].Y, T.Top, true);
	for (const FS47MapStair& S : Map.Stairs)
	{
		Put(EKind::StairFrom, TEXT("stair_from"), S.Id, 0, S.From.X, S.From.Y, 0, false);
		Put(EKind::StairTo, TEXT("stair_to"), S.Id, 0, S.To.X, S.To.Y, 0, false);
	}
	for (const FS47MapWall& W : Map.Walls) for (int32 I = 0; I < W.Points.Num(); ++I) Put(EKind::Wall, TEXT("wall"), W.Id, I, W.Points[I].X, W.Points[I].Z, W.Points[I].Y, W.Points[I].bHasY);
	for (const FS47MapBuilding& B : Map.Buildings) for (int32 I = 0; I < B.Footprint.Num(); ++I) Put(EKind::Building, TEXT("building"), B.Id, I, B.Footprint[I].X, B.Footprint[I].Y, 0, false);
}

int32 Nearest(const TArray<FPoint>& Points, double X, double Z, double MaxDist)
{
	int32 Best = -1;
	double BestD = MaxDist * MaxDist;
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		const double D = FVector2D::DistSquared(FVector2D(Points[I].X, Points[I].Z), FVector2D(X, Z));
		if (D <= BestD) { BestD = D; Best = I; }
	}
	return Best;
}

namespace
{
	// The point's two coordinates in the map (and its FS47MapPt when it has one).
	bool Access(FS47TownMapData& Map, const FPoint& P, double*& X, double*& Z, FS47MapPt*& Pt)
	{
		Pt = nullptr;
		const auto Poly = [&](TArray<FVector2D>& A) { if (!A.IsValidIndex(P.Index)) return false; X = &A[P.Index].X; Z = &A[P.Index].Y; return true; };
		const auto Pts = [&](TArray<FS47MapPt>& A) { if (!A.IsValidIndex(P.Index)) return false; Pt = &A[P.Index]; X = &Pt->X; Z = &Pt->Z; return true; };
		switch (P.Kind)
		{
		case EKind::Road: for (FS47MapRoad& R : Map.Roads) if (R.Id == P.Id) return Pts(R.Points); break;
		case EKind::Wall: for (FS47MapWall& W : Map.Walls) if (W.Id == P.Id) return Pts(W.Points); break;
		case EKind::Lot: for (FS47MapLot& L : Map.Lots) if (L.Id == P.Id) return Poly(L.Polygon); break;
		case EKind::Terrace: for (FS47MapTerrace& T : Map.Terraces) if (T.Id == P.Id) return Poly(T.Polygon); break;
		case EKind::Building: for (FS47MapBuilding& B : Map.Buildings) if (B.Id == P.Id) return Poly(B.Footprint); break;
		case EKind::StairFrom: for (FS47MapStair& S : Map.Stairs) if (S.Id == P.Id) { X = &S.From.X; Z = &S.From.Y; return true; } break;
		case EKind::StairTo: for (FS47MapStair& S : Map.Stairs) if (S.Id == P.Id) { X = &S.To.X; Z = &S.To.Y; return true; } break;
		}
		return false;
	}
}

bool MovePoint(FS47TownMapData& Map, const FPoint& P, double DX, double DZ)
{
	double* X = nullptr; double* Z = nullptr; FS47MapPt* Pt = nullptr;
	if (!FMath::IsFinite(DX) || !FMath::IsFinite(DZ) || !Access(Map, P, X, Z, Pt)) return false;
	*X += DX;
	*Z += DZ;
	return true;
}

bool RaiseLevel(FS47TownMapData& Map, const FPoint& P, double DY, FString& Said)
{
	if (!FMath::IsFinite(DY)) { Said = TEXT("not a number"); return false; }
	if (P.Kind == EKind::Terrace)
	{
		for (FS47MapTerrace& T : Map.Terraces)
			if (T.Id == P.Id)
			{
				T.bTopAuto = false;
				T.Top += DY;
				Said = FString::Printf(TEXT("terrace %s top %.2f m (%+.2f)"), *T.Id, T.Top, DY);
				return true;
			}
		Said = FString::Printf(TEXT("terrace %s is no longer in the map"), *P.Id);
		return false;
	}
	double* X = nullptr; double* Z = nullptr; FS47MapPt* Pt = nullptr;
	if ((P.Kind == EKind::Road || P.Kind == EKind::Wall) && Access(Map, P, X, Z, Pt) && Pt)
	{
		Pt->Y += DY;
		Pt->bHasY = true;
		Said = FString::Printf(TEXT("%s height %.2f m (%+.2f)"), *P.Label, Pt->Y, DY);
		return true;
	}
	Said = FString::Printf(TEXT("%s has no level: pick a terrace, road or wall point"), *P.Label);
	return false;
}

bool PatchJson(const FString& Text, const FS47TownMapData& Map, FString& OutText, FString& Err)
{
	const S47J::FObj Root = S47J::Read(Text);
	if (!Root.IsValid()) { Err = TEXT("the map file is not JSON"); return false; }
	const auto Each = [&Root](const TCHAR* Cat, const FString& Id, TFunctionRef<void(const S47J::FObj&)> Fn)
	{
		for (const TSharedPtr<FJsonValue>& V : S47J::Arr(Root, Cat))
		{
			const TSharedPtr<FJsonObject>* O = nullptr;
			if (V.IsValid() && V->TryGetObject(O) && O && S47J::Str(*O, TEXT("id")) == Id) { Fn(*O); return; }
		}
	};
	for (const FS47MapRoad& R : Map.Roads) Each(TEXT("roads"), R.Id, [&R](const S47J::FObj& O) { PatchList(O, TEXT("points"), InOf(R.Points), false); });
	for (const FS47MapLot& L : Map.Lots) Each(TEXT("lots"), L.Id, [&L](const S47J::FObj& O) { PatchList(O, TEXT("polygon"), InOf(L.Polygon), true); });
	for (const FS47MapTerrace& T : Map.Terraces)
		Each(TEXT("terraces"), T.Id, [&T](const S47J::FObj& O)
		{
			PatchList(O, TEXT("polygon"), InOf(T.Polygon), true);
			if (!T.bTopAuto && !(O->HasTypedField<EJson::Number>(TEXT("top")) && Near(S47J::Num(O, TEXT("top")), T.Top))) O->SetNumberField(TEXT("top"), R3(T.Top));
		});
	for (const FS47MapStair& S : Map.Stairs) Each(TEXT("stairs"), S.Id, [&S](const S47J::FObj& O) { PatchFlat(O, TEXT("from"), S.From.X, S.From.Y); PatchFlat(O, TEXT("to"), S.To.X, S.To.Y); });
	for (const FS47MapWall& W : Map.Walls) Each(TEXT("walls"), W.Id, [&W](const S47J::FObj& O) { PatchList(O, TEXT("points"), InOf(W.Points), false); });
	for (const FS47MapBuilding& B : Map.Buildings) Each(TEXT("buildings"), B.Id, [&B](const S47J::FObj& O) { PatchList(O, TEXT("footprint"), InOf(B.Footprint), true); });
	OutText = S47J::Write(Root, true);
	return true;
}

bool WriteMap(US47Main* M, const FString& Place, FString& Said)
{
	if (!Dev(M)) { Said = TEXT("writing the map needs a developer run (F10, Run the night, Go to a test run)"); return false; }
	// An F10 sweep presses every line in turn: it must never write the map file over (23 Nov: a sweep rewrote mesa_hamlet.json).
	if (FCString::Strifind(FCommandLine::Get(), TEXT("-S47DevSweep="))) { Said = TEXT("not written: an F10 sweep is running (the map file stays as it is)"); return false; }
	const FS47TownPlan* P = Place.IsEmpty() ? nullptr : S47TownMap::Plan(Place);
	if (!P) { Said = FString::Printf(TEXT("no place %s is built"), *Place); return false; }
	const FString File = S47TownMap::ConfigPath(Place + TEXT(".json"));
	FString Text, Out, Err;
	if (!FFileHelper::LoadFileToString(Text, *File)) { Said = FString::Printf(TEXT("cannot read %s"), *File); return false; }
	if (!PatchJson(Text, P->Map, Out, Err)) { Said = FString::Printf(TEXT("%s: %s"), *File, *Err); return false; }
	FState& S = St();
	if (!S.BackedUp.Contains(Place))
	{
		const FString Backup = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("TownMap") / TEXT("backup") / FString::Printf(TEXT("%s-%s.json"), *Place, *FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))));
		if (!FFileHelper::SaveStringToFile(Text, *Backup, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) { Said = FString::Printf(TEXT("cannot keep a backup at %s: the map is not written"), *Backup); return false; }
		S.BackedUp.Add(Place);
		UE_LOG(LogS47TownMapDev, Display, TEXT("S47 TOWNMAP: %s backed up to %s"), *Place, *Backup);
	}
	const FString Tmp = File + TEXT(".tmp");
	if (!FFileHelper::SaveStringToFile(Out, *Tmp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) { Said = FString::Printf(TEXT("cannot write %s"), *Tmp); return false; }
	if (!IFileManager::Get().Move(*File, *Tmp, true, true)) { Said = FString::Printf(TEXT("cannot replace %s"), *File); return false; }
	S.Dirty.Remove(Place);
	Said = FString::Printf(TEXT("%s written to %s"), *Place, *File);
	UE_LOG(LogS47TownMapDev, Display, TEXT("S47 TOWNMAP: %s"), *Said);
	return true;
}

bool Regen(US47Main* M, const FString& PlaceIn, FString& Said)
{
	if (!M || !M->Web) { Said = TEXT("no game"); return false; }
	FState& S = St();
	S.Main = M;
	const FString Place = !PlaceIn.IsEmpty() ? PlaceIn : (!S.Place.IsEmpty() ? S.Place : ChoosePlace(M));
	if (Place.IsEmpty()) { Said = TEXT("which place? s47.townmap.Regen <place>"); return false; }
	if (!S47TownMap::Enabled()) { Said = TEXT("s47.townmap.Enable is 0: the town is as in 0.9.193"); return false; }
	if (!S47TownMap::PlaceEnabled(Place)) { Said = FString::Printf(TEXT("s47.townmap.Place.%s is 0"), *Place); return false; }
	FString Wrote;
	const bool bSweep = FCString::Strifind(FCommandLine::Get(), TEXT("-S47DevSweep=")) != nullptr;   // a sweep builds from the file as it is
	if (!bSweep && S.IsDirty(Place) && Dev(M) && !WriteMap(M, Place, Wrote)) { Said = FString::Printf(TEXT("the edits could not be written first (%s): not built"), *Wrote); return false; }
	FS47TownPlan* P = S47TownMap::BuildPlace(M->Web, Place);
	if (!P) { Said = FString::Printf(TEXT("%s did not build: see the S47 TOWNMAP lines"), *Place); return false; }
	if (M->Player) M->Player->SettleOnFloor();   // she stays where she stands; only the floor under her is read again
	S.Place = Place;
	S.bStale = true;
	Said = FString::Printf(TEXT("%s built again%s: %d boxes, %d floors, %d hides, %d fails"), *Place, S.IsDirty(Place) ? TEXT("") : (Wrote.IsEmpty() ? TEXT("") : TEXT(" from the edited map")), P->Zones.Num() + P->Colliders.Num(), P->Floors.Num(), P->Hides.Num(), P->Fails.Num());
	UE_LOG(LogS47TownMapDev, Display, TEXT("S47 TOWNMAP: regen %s"), *Said);
	return true;
}

void SetStager(FStager In) { S47TownMapDevLocal::Stager() = MoveTemp(In); }

void Add(FS47DevEvents& E, US47Main* M)
{
	St().Main = M;
	const auto Line = [&E](const TCHAR* Label, const TCHAR* Note, TFunction<void()> Fn) { E.AddFreeform(Group, Label, Note, MoveTemp(Fn)); };
	Line(TEXT("Town map: state"), TEXT("which place, the switches, the picked point, whether there are edits not yet written"), [M]
	{
		FString Why;
		FS47TownPlan* P = Current(M, Why);
		if (!P) { Tell(M, false, Why); return; }
		const FState& S = St();
		Tell(M, true, FString::Printf(TEXT("%s: %d roads, %d lots, %d terraces, %d stairs, %d walls, %d buildings; %d boxes, %d floors, %d hides, %d fails. Picked: %s. Edits not written: %s. Markers %s."),
			*P->Map.Place, P->Map.Roads.Num(), P->Map.Lots.Num(), P->Map.Terraces.Num(), P->Map.Stairs.Num(), P->Map.Walls.Num(), P->Map.Buildings.Num(),
			P->Zones.Num() + P->Colliders.Num(), P->Floors.Num(), P->Hides.Num(), P->Fails.Num(), S.bHaveSel ? *S.Sel.Label : TEXT("none"), S.IsDirty(S.Place) ? TEXT("yes") : TEXT("no"), S.bMarkers ? TEXT("on") : TEXT("off")), 12.f);
	});
	Line(TEXT("Build Ladera now"), TEXT("developer run: s47.townmap.Enable 1 and s47.townmap.Place.mesa_hamlet 1, then the place built where it stands"), [M]
	{
		if (!Dev(M) || !M->Web) { Tell(M, false, TEXT("a developer run only (F10, Run the night, Go to a test run)")); return; }
		IConsoleVariable* En = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.townmap.Enable"));
		IConsoleVariable* Pl = IConsoleManager::Get().FindConsoleVariable(*FString::Printf(TEXT("s47.townmap.Place.%s"), DefaultPlace));
		if (!En) { Tell(M, false, TEXT("no s47.townmap.Enable in this build")); return; }
		En->Set(1, ECVF_SetByConsole);
		if (Pl) Pl->Set(1, ECVF_SetByConsole);
		FString Said;
		Tell(M, Regen(M, DefaultPlace, Said), Said, 9.f);
	});
	Line(TEXT("Markers on / off"), TEXT("the map's points as magenta crosses with ids, the picked one yellow"), [M]
	{
		FString Why;
		if (!St().bMarkers && !Current(M, Why)) { Tell(M, false, Why); return; }
		St().bMarkersBack = false;
		SetMarkers(M, !St().bMarkers);
		Tell(M, true, FString::Printf(TEXT("markers %s"), St().bMarkers ? TEXT("on") : TEXT("off")), 3.f);
	});
	Line(TEXT("Pick nearest point"), TEXT("the map point nearest where you stand (yellow when markers are on)"), [M] { Pick(M); });
	struct FStep { const TCHAR* Name; double Fwd, Right; };
	static const FStep Steps[] = { { TEXT("forward"), 1, 0 }, { TEXT("back"), -1, 0 }, { TEXT("left"), 0, -1 }, { TEXT("right"), 0, 1 } };
	for (const double Metres : { 0.5, 0.1 })
		for (const FStep& St0 : Steps)
		{
			const FString Label = FString::Printf(TEXT("Point %s %.1f m"), St0.Name, Metres);
			const double Fwd = St0.Fwd * Metres, Right = St0.Right * Metres;
			E.AddFreeform(Group, Label, TEXT("the picked point, in the way you look now (map axes: x east, z south); nothing is built until Regenerate"), [M, Fwd, Right] { MoveBy(M, Fwd, Right); });
		}
	for (const double Metres : { 0.5, 0.1 })
	{
		E.AddFreeform(Group, FString::Printf(TEXT("Raise level %.1f m"), Metres), TEXT("a terrace point: its terrace's top; a road or wall point: its own height"), [M, Metres] { RaiseBy(M, Metres); });
		E.AddFreeform(Group, FString::Printf(TEXT("Lower level %.1f m"), Metres), TEXT("a terrace point: its terrace's top; a road or wall point: its own height"), [M, Metres] { RaiseBy(M, -Metres); });
	}
	Line(TEXT("Regenerate place"), TEXT("s47.townmap.Regen: the place built again (a developer run writes the edits first, with a backup); you stay where you stand"), [M]
	{
		FString Said;
		const bool bOk = Regen(M, FString(), Said);
		Tell(M, bOk, Said, 9.f);
	});
	Line(TEXT("Write map"), TEXT("developer run: the edits into Config/TownMap/<place>.json (a backup of the first write in Saved/TownMap/backup)"), [M]
	{
		FString Why, Said;
		FS47TownPlan* P = Current(M, Why);
		if (!P) { Tell(M, false, Why); return; }
		Tell(M, WriteMap(M, P->Map.Place, Said), Said, 9.f);
	});
	Line(TEXT("Check place (M4)"), TEXT("the building rule over the whole map: PASS or FAIL for each rule, the ids in the log"), [M] { CheckPlace(M); });
	static const TCHAR* const ShotNames[] = { TEXT("road up"), TEXT("road down"), TEXT("terrace"), TEXT("stair"), TEXT("building"), TEXT("wall") };
	for (int32 Which = 0; Which < 6; ++Which)
		for (int32 Night = 0; Night < 2; ++Night)
			E.AddFreeform(Group, FString::Printf(TEXT("Shot: %s, %s"), ShotNames[Which], Night ? TEXT("night") : TEXT("day")), TEXT("stand and look at the place's first such element, 15:30 or 23:00 (-S47DevSweep=<dir> takes the picture)"), [M, Which, Night] { Shot(M, Which, Night != 0); });
}

// ---------------------------------------------------------------- self-test
bool SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString::Printf(TEXT("%s TOWNMAPDEV: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); };

	FS47TownMapData Map;
	FS47MapRoad Road;
	Road.Id = TEXT("main");
	Road.Points.SetNum(2);
	Road.Points[0].X = 0; Road.Points[0].Z = 0;
	Road.Points[1].X = 0; Road.Points[1].Z = 100; Road.Points[1].Y = 2.5; Road.Points[1].bHasY = true;
	Map.Roads.Add(Road);
	FS47MapTerrace Terr;
	Terr.Id = TEXT("t1"); Terr.Top = 3.0; Terr.bTopAuto = true;
	Terr.Polygon = { FVector2D(10, 10), FVector2D(20, 10), FVector2D(20, 20) };
	Map.Terraces.Add(Terr);
	FS47MapStair Stair;
	Stair.Id = TEXT("st1"); Stair.From = FVector2D(5, 5); Stair.To = FVector2D(9, 9);
	Map.Stairs.Add(Stair);

	TArray<FPoint> Pts;
	ListPoints(Map, Pts);
	Check(Pts.Num() == 2 + 3 + 2 && Pts[0].Label == TEXT("road:main#0") && Pts[6].Kind == EKind::StairTo, TEXT("ListPoints: a road's 2 points, a terrace's 3 and a stair's 2 ends, in a fixed order"));
	const int32 N = Nearest(Pts, 19, 11);
	Check(N >= 0 && Pts[N].Id == TEXT("t1") && Pts[N].Index == 1, TEXT("Nearest picks the terrace's second corner for a player at 19, 11"));
	Check(Nearest(Pts, 500, 500, 10.0) == -1 && Nearest(TArray<FPoint>(), 0, 0) == -1, TEXT("Nearest: -1 when nothing is within reach, or nothing is there"));
	Check(MovePoint(Map, Pts[N], 0.5, -0.1) && FMath::IsNearlyEqual(Map.Terraces[0].Polygon[1].X, 20.5) && FMath::IsNearlyEqual(Map.Terraces[0].Polygon[1].Y, 9.9), TEXT("MovePoint 0.5 and -0.1 moves that corner and nothing else"));
	Check(FMath::IsNearlyEqual(Map.Terraces[0].Polygon[0].X, 10.0) && !MovePoint(Map, FPoint(), 0, 0), TEXT("a move leaves the other corners; a point with no id is not found"));
	FString Said;
	Check(RaiseLevel(Map, Pts[N], 0.5, Said) && !Map.Terraces[0].bTopAuto && FMath::IsNearlyEqual(Map.Terraces[0].Top, 3.5), TEXT("RaiseLevel on a terrace point: the top 3.5 m, no longer auto"));
	Check(RaiseLevel(Map, Pts[1], -0.1, Said) && FMath::IsNearlyEqual(Map.Roads[0].Points[1].Y, 2.4), TEXT("RaiseLevel on a road point with a height lowers it 0.1 m"));
	Check(RaiseLevel(Map, Pts[0], 0.5, Said) && Map.Roads[0].Points[0].bHasY, TEXT("RaiseLevel on a road point without one gives it a height"));
	Check(!RaiseLevel(Map, Pts[5], 0.5, Said) && !Said.IsEmpty(), TEXT("RaiseLevel on a stair end refuses and says why"));

	// the file patch keeps what it does not know
	const FString Json = TEXT("{\"version\":1,\"place\":\"t\",\"roads\":[{\"id\":\"main\",\"kind\":\"gravel\",\"smooth\":true,\"points\":[[0,0],[0,100,2.5]]}],")
		TEXT("\"terraces\":[{\"id\":\"t1\",\"wall\":\"adobe\",\"top\":\"auto\",\"polygon\":[[10,10],[20,10,1.5],[20,20]]}],")
		TEXT("\"stairs\":[{\"id\":\"st1\",\"from\":[5,5],\"to\":[9,9],\"width\":1.4}],\"buildings\":[{\"id\":\"b\",\"grammar\":\"g\",\"footprint\":[[1,1],[2,1],[2,2]]}]}");
	FS47TownMapData Edited;
	{
		FS47MapRoad R;
		R.Id = TEXT("main"); R.Points.SetNum(2);
		R.Points[1].X = 0.5; R.Points[1].Z = 100; R.Points[1].Y = 2.5; R.Points[1].bHasY = true;
		Edited.Roads.Add(R);
		FS47MapTerrace T;
		T.Id = TEXT("t1"); T.bTopAuto = false; T.Top = 4.0;
		T.Polygon = { FVector2D(10, 10), FVector2D(20.5, 10), FVector2D(20, 20) };
		Edited.Terraces.Add(T);
		FS47MapStair S;
		S.Id = TEXT("st1"); S.From = FVector2D(5, 5); S.To = FVector2D(9.1, 9);
		Edited.Stairs.Add(S);
		FS47MapBuilding B;
		B.Id = TEXT("b"); B.Footprint = { FVector2D(1, 1), FVector2D(2, 1), FVector2D(2, 2) };
		Edited.Buildings.Add(B);
	}
	FString Out, Err;
	const bool bPatched = PatchJson(Json, Edited, Out, Err);
	const S47J::FObj Back = S47J::Read(Out);
	bool bGood = bPatched && Back.IsValid();
	if (bGood)
	{
		const S47J::FObj Road0 = S47J::Arr(Back, TEXT("roads"))[0]->AsObject();
		const S47J::FObj Terr0 = S47J::Arr(Back, TEXT("terraces"))[0]->AsObject();
		const S47J::FObj Stair0 = S47J::Arr(Back, TEXT("stairs"))[0]->AsObject();
		const S47J::FObj Build0 = S47J::Arr(Back, TEXT("buildings"))[0]->AsObject();
		double X = 0, Z = 0, Y = 0; bool bY = false;
		bGood = S47J::Str(Road0, TEXT("kind")) == TEXT("gravel") && S47J::Bool(Road0, TEXT("smooth")) && S47J::Str(Build0, TEXT("grammar")) == TEXT("g") && S47J::Num(Stair0, TEXT("width")) == 1.4
			&& ReadPt(S47J::Arr(Road0, TEXT("points"))[1], X, Z, Y, bY) && Near(X, 0.5) && Near(Z, 100) && bY && Near(Y, 2.5)
			&& ReadPt(S47J::Arr(Terr0, TEXT("polygon"))[1], X, Z, Y, bY) && Near(X, 20.5) && bY && Near(Y, 1.5)
			&& Near(S47J::Num(Terr0, TEXT("top")), 4.0) && S47J::Str(Terr0, TEXT("wall")) == TEXT("adobe")
			&& S47J::Nums(Stair0, TEXT("to")).Num() == 2 && Near(S47J::Nums(Stair0, TEXT("to"))[0], 9.1)
			&& S47J::Arr(Build0, TEXT("footprint")).Num() == 3;
	}
	Check(bGood, TEXT("PatchJson moves the road end, a terrace corner (keeping its y), the terrace top and a stair end; kind, smooth, wall, width and grammar stay"));
	Check(!PatchJson(TEXT("not json"), Edited, Out, Err) && !Err.IsEmpty(), TEXT("PatchJson on a file that is not JSON refuses and says why"));
	FS47TownMapData Same;
	{
		FS47MapBuilding B;
		B.Id = TEXT("b"); B.Footprint = { FVector2D(1, 1), FVector2D(2, 1), FVector2D(2, 2) };
		Same.Buildings.Add(B);
	}
	FString Out2;
	const bool bSamePatched = PatchJson(Json, Same, Out2, Err);
	Check(bSamePatched && S47J::Write(S47J::Read(Out2)) == S47J::Write(S47J::Read(Json)), TEXT("PatchJson with nothing edited gives the same file back (element for element)"));

	// feature off: nothing to edit, nothing happens
	{
		FString R;
		Check(!Regen(nullptr, TEXT("t"), R) && !R.IsEmpty() && !WriteMap(nullptr, TEXT("t"), R) && !R.IsEmpty(), TEXT("with no game Regen and WriteMap refuse and say why"));
	}
	return bAll;
}

}

namespace
{
	FAutoConsoleCommandWithWorldAndArgs GRegen(TEXT("s47.townmap.Regen"), TEXT("Build a town-map place again from its JSON (the tools run again), the player stays put. Args: <place> (default: the place nearest her)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			US47Main* M = US47Main::Get(World);
			FString Said;
			const bool bOk = S47TownMapDev::Regen(M, Args.Num() > 0 ? Args[0] : FString(), Said);
			UE_LOG(LogS47TownMapDev, Display, TEXT("S47: %s TOWNMAP regen: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *Said);
			if (M && M->UI) M->UI->Toast(Said, 8.f);
		}));

	FAutoConsoleCommand GDevTest(TEXT("s47.townmap.DevTest"), TEXT("Self-test of the town map's F10 editing: points, moves, levels and the JSON patch. Logs PASS/FAIL TOWNMAPDEV lines."),
		FConsoleCommandDelegate::CreateLambda([]
		{
			TArray<FString> Lines;
			const bool bOk = S47TownMapDev::SelfTest(Lines);
			for (const FString& L : Lines) UE_LOG(LogS47TownMapDev, Display, TEXT("S47: %s"), *L);
			UE_LOG(LogS47TownMapDev, Display, TEXT("S47: %s TOWNMAPDEV: %d lines"), bOk ? TEXT("PASS") : TEXT("FAIL"), Lines.Num());
		}));
}
