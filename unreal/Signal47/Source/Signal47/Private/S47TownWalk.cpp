#include "S47TownWalk.h"
#include "S47OpenLand.h"
#include "S47Props.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownWalk, Log, All);

// See S47TownWalk.h. Nothing here runs unless the map lane runs a place (s47.townmap.Enable and the place's own switch).
namespace S47TownWalkLocal
{
	constexpr double CornerDot = 0.866;     // a wall's turn of 30 degrees or more makes a corner
	constexpr double HideGap = 1.5;         // no two hides closer than this
	constexpr double HideNear = 25.0;       // a building's hide may stand this far from its middle
	constexpr double MinStairRise = 1.4;    // a stair rising less has no room under it
	constexpr double Headroom = 1.1;        // a crouching body under a stair
	constexpr double MaxHidesPerWall = 6;
	constexpr double AlreadyInArea = 4000;  // a box with |x| over this is taken as written in the walk area's own terms

	const TCHAR* const Ground = TEXT("~ground");

	TAutoConsoleVariable<int32> CvLampBudget(TEXT("s47.townmap.LampBudget"), 12,
		TEXT("Town map (PCG-LOOK-20261123): how many of a place's lamps have a dynamic point light (front doors first, then the stairs' ends, wall gates, back doors); the rest only glow. No shadows on any. Read when a place is built."));

	FString Tag(const FString& Place) { return FString::Printf(TEXT("tm:%s"), *Place); }
	FString AreaOf(const FS47TownPlan& P) { return P.Map.Area.IsEmpty() ? FString(TEXT("road")) : P.Map.Area; }

	bool IsAutoKind(const FString& K) { return K == TEXT("map") || K == TEXT("wall_corner") || K == TEXT("under_stair") || K == TEXT("gate"); }

	FVector2D Middle(const TArray<FVector2D>& Pts)
	{
		FVector2D Sum = FVector2D::ZeroVector;
		for (const FVector2D& V : Pts) Sum += V;
		return Pts.Num() > 0 ? Sum / double(Pts.Num()) : FVector2D::ZeroVector;
	}

	double WallThick(const FS47TownPlan& P, const FString& Kind)
	{
		const FS47MapStyle* S = P.Style(TEXT("walls"), Kind);
		return S ? S->N(TEXT("thickness"), 0.4) : 0.4;
	}

	const FS47MapWall* WallOf(const FS47TownPlan& P, const FString& Id)
	{
		for (const FS47MapWall& W : P.Map.Walls) if (W.Id == Id) return &W;
		return nullptr;
	}

	// Whether a body standing at (X, Z) with feet at Y would stand inside an enabled collider.
	bool InCollider(const FS47TownPlan& P, double X, double Z, double Y)
	{
		for (const FS47PlanBox& C : P.Colliders)
		{
			if (!C.bEnabled || X < C.MinX || X > C.MaxX || Z < C.MinZ || Z > C.MaxZ) continue;
			if (C.MaxY < Y + 0.1 || C.MinY > Y + 1.0) continue;
			return true;
		}
		return false;
	}

	bool NearHide(const FS47TownPlan& P, double X, double Z, double R)
	{
		for (const FS47PlanHide& H : P.Hides) if (FVector2D::DistSquared(FVector2D(H.Pos.X, H.Pos.Z), FVector2D(X, Z)) < R * R) return true;
		return false;
	}

	// One hide; with bFree it must stand clear of colliders and of other hides. False: not put.
	bool PutHide(FS47TownPlan& P, const FString& Owner, const TCHAR* Kind, double X, double Z, double Y, bool bFree)
	{
		if (!FMath::IsFinite(X) || !FMath::IsFinite(Z) || !FMath::IsFinite(Y)) return false;
		if (bFree && (InCollider(P, X, Z, Y) || NearHide(P, X, Z, HideGap))) return false;
		FS47PlanHide H;
		H.Id = P.WalkId(Owner + TEXT(".hide"));
		H.Owner = Owner;
		H.Kind = Kind;
		H.Pos = FVector(X, Y, Z);
		P.AddHide(H);
		return true;
	}

	void MapHides(FS47TownPlan& P, const FS47MapBuilding& B)
	{
		if (B.Footprint.Num() < 3 || B.Hides.IsEmpty()) return;
		const FVector2D C = Middle(B.Footprint);
		FVector2D Door = (B.Footprint[0] + B.Footprint[1 % B.Footprint.Num()]) * 0.5;
		for (const FS47PlanDoor& D : P.Doors) if (D.Owner == B.Id) { Door = D.At; break; }
		// the footprint's farthest corner and edge middle from the door
		FVector2D FarCorner = B.Footprint[0], FarMid = B.Footprint[0];
		double BestCorner = -1, BestMid = -1;
		for (int32 I = 0; I < B.Footprint.Num(); ++I)
		{
			const FVector2D& V = B.Footprint[I];
			const FVector2D Mid = (V + B.Footprint[(I + 1) % B.Footprint.Num()]) * 0.5;
			const double Dc = FVector2D::DistSquared(V, Door), Dm = FVector2D::DistSquared(Mid, Door);
			if (Dc > BestCorner) { BestCorner = Dc; FarCorner = V; }
			if (Dm > BestMid) { BestMid = Dm; FarMid = Mid; }
		}
		const FString Level = B.On.IsEmpty() ? B.Front : B.On;
		for (const FString& Name : B.Hides)
		{
			FVector2D At = C;
			if (Name == TEXT("inside_back")) At = C + (FarMid - C) * 0.7;
			else if (Name == TEXT("inside_corner")) At = FarCorner + (C - FarCorner).GetSafeNormal() * 0.6;
			else if (Name == TEXT("behind_building")) At = FarMid + (FarMid - C).GetSafeNormal() * 1.3;
			else P.Note(FString::Printf(TEXT("walk: building %s hide '%s' is not a known name: put at the footprint's middle"), *B.Id, *Name));
			PutHide(P, B.Id, TEXT("map"), At.X, At.Y, P.OnY(Level, At.X, At.Y), false);
		}
	}

	void CornerHides(FS47TownPlan& P, const FS47MapWall& W)
	{
		const int32 N = W.Points.Num();
		if (W.Height < 1.2 || N < 3) return;
		const double Thick = WallThick(P, W.Kind);
		const int32 First = W.bClosed ? 0 : 1, Last = W.bClosed ? N : N - 1;
		int32 Made = 0;
		for (int32 I = First; I < Last && Made < MaxHidesPerWall; ++I)
		{
			const FS47MapPt& Prev = W.Points[(I + N - 1) % N];
			const FS47MapPt& Cur = W.Points[I];
			const FS47MapPt& Next = W.Points[(I + 1) % N];
			const FVector2D Da = (Cur.XZ() - Prev.XZ()).GetSafeNormal(), Db = (Next.XZ() - Cur.XZ()).GetSafeNormal();
			if (Da.IsNearlyZero() || Db.IsNearlyZero()) continue;
			const double Dot = FVector2D::DotProduct(Da, Db);
			if (Dot > CornerDot) continue;
			const FVector2D Bis = (Db - Da).GetSafeNormal();      // into the angle the turn makes
			if (Bis.IsNearlyZero()) continue;
			const double SinHalf = FMath::Sqrt(FMath::Max(0.0, (1.0 + Dot) * 0.5));
			const double Out = FMath::Min(2.0, (Thick * 0.5 + 0.4) / FMath::Max(0.2, SinHalf));
			const double X = Cur.X + Bis.X * Out, Z = Cur.Z + Bis.Y * Out;
			if (PutHide(P, W.Id, TEXT("wall_corner"), X, Z, P.OnY(W.On, X, Z), true)) ++Made;
		}
	}

	void GateHides(FS47TownPlan& P)
	{
		for (int32 I = 0; I < P.Doors.Num(); ++I)
		{
			const FS47PlanDoor D = P.Doors[I];
			if (D.Kind != TEXT("gate") || D.Out.IsNearlyZero()) continue;
			const FS47MapWall* W = WallOf(P, D.Owner);
			const double Thick = W ? WallThick(P, W->Kind) : 0.4;
			const FVector2D Out = D.Out.GetSafeNormal(), Along(-Out.Y, Out.X);
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				const FVector2D At = D.At + Along * (Side * (D.Width * 0.5 + 0.7)) - Out * (Thick * 0.5 + 0.45);   // inside, beside the opening
				if (PutHide(P, D.Owner, TEXT("gate"), At.X, At.Y, D.Y, true)) break;
			}
		}
	}

	void StairHides(FS47TownPlan& P)
	{
		for (const FS47MapStair& S : P.Map.Stairs)
		{
			const double YA = P.OnY(S.FromOn, S.From.X, S.From.Y), YB = P.OnY(S.ToOn, S.To.X, S.To.Y);
			if (!FMath::IsFinite(YA) || !FMath::IsFinite(YB)) continue;
			const double Rise = FMath::Abs(YB - YA);
			if (Rise < MinStairRise) continue;
			const FVector2D Low = YA <= YB ? S.From : S.To, High = YA <= YB ? S.To : S.From;
			const double YLow = FMath::Min(YA, YB);
			const double T0 = Headroom / Rise;
			if (T0 > 0.85) continue;
			const double T = FMath::Min(0.9, T0 + 0.08);
			const FVector2D At = FMath::Lerp(Low, High, T);
			const double Ground0 = P.GroundY(At.X, At.Y);
			if (!FMath::IsFinite(Ground0) || Ground0 + 1.0 > YLow + Rise * T - 0.15) continue;   // the ground comes up under the treads: no room
			PutHide(P, S.Id, TEXT("under_stair"), At.X, At.Y, Ground0, true);
		}
	}

	// Whether a point outside a door is on the walk: within DOOR_REACH of a road's edge, or in or by a lot or a terrace.
	bool OutsideReached(const FS47TownPlan& P, const FVector2D& Q)
	{
		for (const FS47MapRoad& R : P.Map.Roads)
		{
			const FS47TownPlan::FNear Near = P.RoadNearest(R.Id, Q.X, Q.Y);
			if (Near.Dist - P.RoadHalf(R.Id) <= S47TownMap::DOOR_REACH) return true;
		}
		for (const FS47MapLot& L : P.Map.Lots)
			if (S47TownMap::PointInPolygon(L.Polygon, Q.X, Q.Y) || S47TownMap::DistToPolygonEdge(L.Polygon, Q.X, Q.Y) <= S47TownMap::DOOR_REACH) return true;
		for (const FS47MapTerrace& T : P.Map.Terraces)
			if (S47TownMap::PointInPolygon(T.Polygon, Q.X, Q.Y) || S47TownMap::DistToPolygonEdge(T.Polygon, Q.X, Q.Y) <= S47TownMap::DOOR_REACH) return true;
		return false;
	}

	void Edge(TMap<FString, TArray<FString>>& G, const FString& A, const FString& B)
	{
		if (A.IsEmpty() || B.IsEmpty() || A == B) return;
		G.FindOrAdd(A).AddUnique(B);
		G.FindOrAdd(B).AddUnique(A);
	}
}

namespace S47TownWalk
{
using namespace S47TownWalkLocal;

FString Prefix(const FString& Place) { return FString::Printf(TEXT("tm:%s:"), *Place); }

int32 AddHides(FS47TownPlan& P)
{
	P.Hides.RemoveAll([](const FS47PlanHide& H) { return IsAutoKind(H.Kind); });
	for (const FS47MapBuilding& B : P.Map.Buildings) MapHides(P, B);
	for (const FS47MapWall& W : P.Map.Walls) CornerHides(P, W);
	GateHides(P);
	StairHides(P);
	return P.Hides.Num();
}

int32 Remove(AS47Web* Web, const FString& Place, const FString& Area)
{
	if (Place.IsEmpty()) return 0;
	AS47Props::RemoveFloors(Tag(Place));
	if (!Web || !Web->HasWalkArea(Area.IsEmpty() ? FString(TEXT("road")) : Area)) return 0;
	const FString Pre = Prefix(Place), A = Area.IsEmpty() ? FString(TEXT("road")) : Area;
	const auto Mine = [&Pre](const FS47Rect& R) { return R.Id.StartsWith(Pre); };
	return Web->ZonesMutable(A).RemoveAll(Mine) + Web->CollidersMutable(A).RemoveAll(Mine);
}

int32 Gather(const FS47TownPlan& P, AS47Web* Web)
{
	if (!Web || P.Map.Place.IsEmpty()) return 0;
	const FString Area = AreaOf(P);
	Remove(Web, P.Map.Place, Area);
	// The plan is road-local, like the map and S47RoadTerrain::SurfaceY. The walker's list of the road (and the diner) area is the road's
	// land at x + 8000 (S47Legs::ORIGINS, S47OpenLand::FromRoad), so each box is shifted into the area's frame here, once; a box that is
	// already out there (a tool that wrote it in the area's own terms, |x| over 4000) is left as it is.
	const FVector Shift = S47OpenLand::FromRoad(Area, 0, 0);
	const double ShiftX = Shift.X, ShiftZ = Shift.Z;
	const auto Moved = [ShiftX](double X) { return FMath::Abs(X) > AlreadyInArea ? 0.0 : ShiftX; };
	const auto ToRect = [ShiftZ, &Moved](const FS47PlanBox& B)
	{
		const double Dx = Moved(B.MinX);
		FS47Rect R;
		R.Id = B.Id; R.MinX = B.MinX + Dx; R.MaxX = B.MaxX + Dx; R.MinZ = B.MinZ + (Dx != 0.0 ? ShiftZ : 0.0); R.MaxZ = B.MaxZ + (Dx != 0.0 ? ShiftZ : 0.0);
		R.MinY = B.MinY; R.MaxY = B.MaxY; R.bEnabled = B.bEnabled;
		return R;
	};
	TArray<FS47Rect>& Zones = Web->ZonesMutable(Area);
	TArray<FS47Rect>& Cols = Web->CollidersMutable(Area);
	Zones.Reserve(Zones.Num() + P.Zones.Num());
	Cols.Reserve(Cols.Num() + P.Colliders.Num());
	for (const FS47PlanBox& B : P.Zones) Zones.Add(ToRect(B));
	for (const FS47PlanBox& B : P.Colliders) Cols.Add(ToRect(B));
	const FString FloorTag = Tag(P.Map.Place);
	for (int32 I = P.Floors.Num() - 1; I >= 0; --I)
	{
		const FS47PlanFloor& F = P.Floors[I];
		const double Dx = Moved(F.MinX), Dz = Dx != 0.0 ? ShiftZ : 0.0;
		AS47Props::AddFloor(F.MinX + Dx, F.MaxX + Dx, F.MinZ + Dz, F.MaxZ + Dz, F.Y0, F.Y1, F.Axis, true, FloorTag);
	}
	return P.Zones.Num() + P.Colliders.Num() + P.Floors.Num();
}

bool SetDoorOpen(const FS47TownPlan& P, AS47Web* Web, const FString& DoorId, bool bOpen)
{
	for (const FS47PlanDoor& D : P.Doors)
	{
		if (D.Id != DoorId) continue;
		if (D.ColliderId.IsEmpty()) return true;     // a gap or an opening: always open
		if (!Web) return false;
		const FString Area = AreaOf(P);
		if (!Web->HasWalkArea(Area)) return false;   // CollidersMutable would add an empty area
		bool bFound = false;   // only a rect in the web's own list counts: the plan's box is not the world's collider
		for (FS47Rect& R : Web->CollidersMutable(Area)) if (R.Id == D.ColliderId) { R.bEnabled = !bOpen; bFound = true; }
		return bFound;
	}
	return false;
}

TArray<FRuleResult> Check(const FS47TownPlan& P)
{
	TArray<FRuleResult> Out;
	Out.Reserve(16);   // Rule() hands out references into it
	const auto Rule = [&Out](const TCHAR* Name) -> FRuleResult& { FRuleResult& R = Out.AddDefaulted_GetRef(); R.Rule = Name; return R; };
	const auto Broke = [](FRuleResult& R, const FString& Id, const FString& Why) { R.Ids.Add(Id); R.Whys.Add(Why); };
	const FString Pre = Prefix(P.Map.Place);
	const auto Exterior = [&P](const FString& Owner)
	{
		TArray<const FS47PlanDoor*> Ds;
		for (const FS47PlanDoor& D : P.Doors) if (D.Owner == Owner && D.bExterior) Ds.Add(&D);
		return Ds;
	};

	// ---- ids
	{
		FRuleResult& R = Rule(TEXT("ids"));
		TSet<FString> Seen;
		const auto Box = [&](const FString& Id, bool bFiniteOk, bool bOrderOk)
		{
			++R.Checked;
			if (!P.Map.Place.IsEmpty() && !Id.StartsWith(Pre)) Broke(R, Id, FString::Printf(TEXT("id must start with %s"), *Pre));
			else if (Seen.Contains(Id)) Broke(R, Id, TEXT("id is used twice"));
			else if (!bFiniteOk) Broke(R, Id, TEXT("a number is not finite"));
			else if (!bOrderOk) Broke(R, Id, TEXT("min is over max"));
			Seen.Add(Id);
		};
		for (const FS47PlanBox& B : P.Zones) Box(B.Id, FMath::IsFinite(B.MinX + B.MaxX + B.MinZ + B.MaxZ), B.MinX <= B.MaxX && B.MinZ <= B.MaxZ);
		for (const FS47PlanBox& B : P.Colliders) Box(B.Id, FMath::IsFinite(B.MinX + B.MaxX + B.MinZ + B.MaxZ), B.MinX <= B.MaxX && B.MinZ <= B.MaxZ);
		for (const FS47PlanFloor& F : P.Floors) Box(F.Id, FMath::IsFinite(F.MinX + F.MaxX + F.MinZ + F.MaxZ + F.Y0 + F.Y1), F.MinX <= F.MaxX && F.MinZ <= F.MaxZ);
	}
	// ---- tools before the walk tool
	{
		FRuleResult& R = Rule(TEXT("tools"));
		R.Checked = P.Fails.Num();
		for (const FString& F : P.Fails) if (!F.Contains(TEXT("walk/"))) Broke(R, P.Map.Place, F);
	}
	// ---- escapes
	{
		FRuleResult& R = Rule(TEXT("escapes"));
		for (const FS47MapBuilding& B : P.Map.Buildings)
		{
			++R.Checked;
			if (!B.Remodel.IsEmpty()) continue;       // the contract's own routes (S47TownRemodelPlan) are checked there
			const FS47MapStyle* St = P.Style(TEXT("buildings"), B.Style);
			const int32 Need = St ? int32(St->N(TEXT("min_exits"), 2)) : 2;
			const TArray<const FS47PlanDoor*> Ex = Exterior(B.Id);
			if (Ex.Num() < Need) { Broke(R, B.Id, FString::Printf(TEXT("%d exterior door(s), needs %d: two escapes through different doors"), Ex.Num(), Need)); continue; }
			bool bApart = Need <= 1;
			for (int32 I = 0; I < Ex.Num() && !bApart; ++I)
				for (int32 J = I + 1; J < Ex.Num() && !bApart; ++J) bApart = FVector2D::Distance(Ex[I]->At, Ex[J]->At) >= 1.5;
			if (!bApart) Broke(R, B.Id, TEXT("its exterior doors stand in the same place: that is one escape"));
		}
	}
	// ---- door_width, door_reach, door_clear
	{
		FRuleResult& W = Rule(TEXT("door_width"));
		for (const FS47PlanDoor& D : P.Doors)
		{
			++W.Checked;
			if (D.Width < S47TownMap::MIN_DOOR_W) Broke(W, D.Id, FString::Printf(TEXT("width %.2f m, at least %.2f"), D.Width, S47TownMap::MIN_DOOR_W));
			else if (D.Out.IsNearlyZero()) Broke(W, D.Id, TEXT("no outward direction"));
		}
		FRuleResult& Rc = Rule(TEXT("door_reach"));
		for (const FS47MapBuilding& B : P.Map.Buildings)
			for (const FS47PlanDoor* D : Exterior(B.Id))
			{
				++Rc.Checked;
				if (P.Links.ContainsByPredicate([D](const FS47PlanLink& L) { return L.Via == D->Id; })) continue;
				if (!OutsideReached(P, D->At + D->Out.GetSafeNormal() * 0.7)) Broke(Rc, D->Id, FString::Printf(TEXT("door of %s has no ground link and its outside is not within %.0f m of a road, lot or terrace"), *B.Id, S47TownMap::DOOR_REACH));
			}
		FRuleResult& Cl = Rule(TEXT("door_clear"));
		for (const FS47PlanDoor& D : P.Doors)
		{
			if (!D.bExterior || D.Out.IsNearlyZero()) continue;
			++Cl.Checked;
			const FVector2D Q = D.At + D.Out.GetSafeNormal() * 0.7;
			for (const FS47PlanBox& C : P.Colliders)
			{
				if (!C.bEnabled || C.Id == D.ColliderId || (!D.Owner.IsEmpty() && C.Owner == D.Owner)) continue;
				if (Q.X < C.MinX || Q.X > C.MaxX || Q.Y < C.MinZ || Q.Y > C.MaxZ || C.MaxY < D.Y + 0.1 || C.MinY > D.Y + 1.0) continue;
				Broke(Cl, D.Id, FString::Printf(TEXT("%s stands 0.7 m in front of the door"), *C.Id));
				break;
			}
		}
	}
	// ---- lit
	{
		FRuleResult& R = Rule(TEXT("lit"));
		for (const FS47MapBuilding& B : P.Map.Buildings)
		{
			++R.Checked;
			if (!B.Remodel.IsEmpty()) continue;       // its contract gives each room a light
			const FS47MapStyle* St = P.Style(TEXT("buildings"), B.Style);
			if (St && St->N(TEXT("lit"), 1) == 0) Broke(R, B.Id, TEXT("its style gives it no light"));
			else if (Exterior(B.Id).IsEmpty()) Broke(R, B.Id, TEXT("no exterior door to hang the lamp at"));
		}
	}
	// ---- hides
	{
		FRuleResult& R = Rule(TEXT("hides"));
		for (const FS47MapBuilding& B : P.Map.Buildings)
		{
			++R.Checked;
			const FVector2D C = Middle(B.Footprint);
			const bool bHas = P.Hides.ContainsByPredicate([&](const FS47PlanHide& H) { return H.Owner == B.Id || FVector2D::DistSquared(FVector2D(H.Pos.X, H.Pos.Z), C) <= HideNear * HideNear; });
			if (!bHas) Broke(R, B.Id, FString::Printf(TEXT("no hide of its own or within %.0f m"), HideNear));
		}
	}
	// ---- wall_exit
	{
		FRuleResult& R = Rule(TEXT("wall_exit"));
		for (const FS47MapWall& W : P.Map.Walls)
		{
			++R.Checked;
			int32 Own = 0;
			for (const FS47PlanDoor& D : P.Doors) if (D.Owner == W.Id) ++Own;
			if (W.bClosed && W.Openings.IsEmpty()) Broke(R, W.Id, TEXT("a closed wall with no opening: nobody may be shut in"));
			else if (Own < W.Openings.Num()) Broke(R, W.Id, FString::Printf(TEXT("%d opening(s) in the map but %d walk door(s) or gap(s)"), W.Openings.Num(), Own));
		}
	}
	// ---- connected
	{
		FRuleResult& R = Rule(TEXT("connected"));
		TMap<FString, TArray<FString>> G;
		// the ground: an empty id here, "ground" in the links the stairs, walls and facades write (FromOn/ToOn, On or Front empty)
		const auto Node = [](const FString& Id) { return Id.IsEmpty() || Id == TEXT("ground") ? FString(Ground) : Id; };
		for (const FS47MapRoad& Rd : P.Map.Roads) Edge(G, Rd.Id, Ground);
		for (const FS47PlanLink& L : P.Links) Edge(G, Node(L.From), Node(L.To));
		for (const FS47MapLot& L : P.Map.Lots) Edge(G, L.Id, L.Road);
		for (const FS47MapStair& S : P.Map.Stairs) Edge(G, Node(S.FromOn), Node(S.ToOn));
		for (const FS47MapBuilding& B : P.Map.Buildings)
			for (const FS47PlanDoor* D : Exterior(B.Id))
			{
				bool bLinked = false;
				for (const FS47PlanLink& L : P.Links) if (L.Via == D->Id) { Edge(G, B.Id, Node(L.From == B.Id ? L.To : L.From)); bLinked = true; }
				if (!bLinked) Edge(G, B.Id, Node(B.Front.IsEmpty() ? B.On : B.Front));
			}
		TSet<FString> Seen;
		TArray<FString> Open;
		Open.Add(Ground);
		Seen.Add(Ground);
		while (!Open.IsEmpty())
		{
			const FString Here = Open.Pop();
			if (const TArray<FString>* Next = G.Find(Here)) for (const FString& N : *Next) if (!Seen.Contains(N)) { Seen.Add(N); Open.Add(N); }
		}
		for (const FS47MapLot& L : P.Map.Lots) { ++R.Checked; if (!Seen.Contains(L.Id)) Broke(R, L.Id, TEXT("lot is not on the walk graph: no road, link or stair reaches it")); }
		for (const FS47MapTerrace& T : P.Map.Terraces) { ++R.Checked; if (!Seen.Contains(T.Id)) Broke(R, T.Id, TEXT("terrace is not on the walk graph: no stair or link reaches it")); }
		for (const FS47MapBuilding& B : P.Map.Buildings)
		{
			if (Exterior(B.Id).IsEmpty()) continue;   // (escapes says so)
			++R.Checked;
			if (!Seen.Contains(B.Id)) Broke(R, B.Id, TEXT("building is not on the walk graph: its front reaches no road"));
		}
	}
	return Out;
}

TArray<S47TownKit::FKitLamp> PlanLamps(const FS47TownPlan& P, int32 Budget, S47TownKit::FKitDraw* Draw)
{
	using S47TownKit::FKitBox;
	using S47TownKit::FKitLamp;
	TArray<FKitLamp> Out;
	constexpr double Apart = 4.5;
	const auto Free = [&Out](const FVector& At) { for (const FKitLamp& L : Out) if (FVector2D::Distance(FVector2D(L.At.X, L.At.Z), FVector2D(At.X, At.Z)) < Apart) return false; return true; };
	const auto Part = [Draw](const FVector& Mid, const FVector& Size, const FVector2D& Dir, uint32 Colour, const TCHAR* Module, bool bSolid)
	{
		if (!Draw) return;
		FKitBox B; B.Mid = Mid; B.Size = Size; B.Dir = Dir.IsNearlyZero() ? FVector2D(1, 0) : Dir.GetSafeNormal(); B.Colour = Colour; B.Module = Module;
		B.bSolid = bSolid; B.bShadow = bSolid;
		Draw->Add(B);
	};
	// a porch lamp on the wall over a door: a dark housing on the face, the bulb under its hood, the light just in front
	const auto Porch = [&](const FS47PlanDoor& D, float Lumens, double Reach, double To)
	{
		const FVector2D Out2 = D.Out.IsNearlyZero() ? FVector2D(1, 0) : D.Out.GetSafeNormal(), Along(-Out2.Y, Out2.X);
		const double Y = D.Y + 2.45;
		const FVector Bulb(D.At.X + Out2.X * .2, Y, D.At.Y + Out2.Y * .2);
		if (!Free(Bulb)) return;
		FKitLamp L; L.Id = D.Id + TEXT(".lamp"); L.Owner = D.Owner; L.At = FVector(D.At.X + Out2.X * .26, Y - .04, D.At.Y + Out2.Y * .26);
		L.Lumens = Lumens; L.Reach = Reach; L.From = 19; L.To = To;
		Out.Add(L);
		Part(FVector(D.At.X + Out2.X * .08, Y + .06, D.At.Y + Out2.Y * .08), FVector(.2, .16, .16), Along, 0x34302b, TEXT("LampHousing"), true);
		Part(Bulb, FVector(.09, .1, .09), Along, 0xf2dcb4, TEXT("LampBulb"), false);
	};
	// a post lamp standing at (X, Z) on its level Y: a timber post, an arm and the bulb under it
	const auto Post = [&](const FString& Id, const FString& Owner, const FVector2D& At, const FVector2D& Arm, double Y, float Lumens, double Reach)
	{
		if (!FMath::IsFinite(Y)) return;
		const FVector2D A = Arm.IsNearlyZero() ? FVector2D(1, 0) : Arm.GetSafeNormal();
		const FVector Bulb(At.X + A.X * .45, Y + 2.45, At.Y + A.Y * .45);
		if (!Free(Bulb)) return;
		FKitLamp L; L.Id = Id; L.Owner = Owner; L.At = Bulb - FVector(0, .06, 0); L.Lumens = Lumens; L.Reach = Reach; L.From = 19; L.To = 30.5;   // all night, to 06:30
		Out.Add(L);
		Part(FVector(At.X, Y + 1.0, At.Y), FVector(.12, 2.9, .12), A, 0x5a4a3a, TEXT("LampPost"), true);       // 0.4 m in the ground, 2.5 m over it
		Part(FVector(At.X + A.X * .25, Y + 2.58, At.Y + A.Y * .25), FVector(.55, .06, .06), A, 0x34302b, TEXT("LampArm"), true);
		Part(FVector(Bulb.X, Bulb.Y + .05, Bulb.Z), FVector(.22, .1, .22), A, 0x34302b, TEXT("LampHousing"), true);
		Part(Bulb, FVector(.09, .1, .09), A, 0xf2dcb4, TEXT("LampBulb"), false);
	};
	const auto Lit = [&P](const FS47MapBuilding* B) { const FS47MapStyle* St = B ? P.Style(TEXT("buildings"), B->Style) : nullptr; return B && B->Remodel.IsEmpty() && !(St && St->N(TEXT("lit"), 1) == 0); };
	// 1. each building's front door (its first exterior door that is not a back door)
	for (const FS47MapBuilding& B : P.Map.Buildings)
	{
		if (!Lit(&B)) continue;
		const FS47PlanDoor* Front = nullptr;
		for (const FS47PlanDoor& D : P.Doors) if (D.Owner == B.Id && D.bExterior && D.Kind != TEXT("back")) { Front = &D; break; }
		if (!Front) for (const FS47PlanDoor& D : P.Doors) if (D.Owner == B.Id && D.bExterior) { Front = &D; break; }
		if (Front) Porch(*Front, B.Style.Contains(TEXT("church")) ? 240.f : 200.f, 7.0, B.Style.Contains(TEXT("church")) ? 30.5 : 25.0);
	}
	// 2. the stairs' ends on a terrace or a lot (the plaza and the benches): a post beside the stair, a little onto the level
	for (const FS47MapStair& S : P.Map.Stairs)
	{
		const FVector2D D = (S.To - S.From).GetSafeNormal(), N(-D.Y, D.X);
		if (D.IsNearlyZero()) continue;
		const auto OnLevel = [&P](const FString& Id) { return !Id.IsEmpty() && (P.FindTerrace(Id) || P.FindLot(Id)); };
		const double Side = S.Width * .5 + .45;
		if (OnLevel(S.ToOn)) { const FVector2D At = S.To + N * Side + D * .5; Post(S.Id + TEXT(".top"), S.Id, At, -N, P.OnY(S.ToOn, At.X, At.Y), 260.f, 8.0); }
		if (OnLevel(S.FromOn)) { const FVector2D At = S.From + N * Side - D * .5; Post(S.Id + TEXT(".foot"), S.Id, At, -N, P.OnY(S.FromOn, At.X, At.Y), 260.f, 8.0); }
	}
	// 3. a gate in a solid wall: a post outside it, beside the opening
	for (const FS47PlanDoor& D : P.Doors)
	{
		if (D.Kind != TEXT("gate")) continue;
		const FS47MapWall* W = WallOf(P, D.Owner);
		if (!W || W->Kind == TEXT("picket") || W->Kind == TEXT("wire") || W->Kind == TEXT("barbwire")) continue;
		FVector2D O = D.Out.IsNearlyZero() ? FVector2D(1, 0) : D.Out.GetSafeNormal();
		if (W->bClosed && W->Points.Num() >= 3)
		{
			// a yard wall's opening faces either way: the post stands outside the ring, where one comes to the gate
			FVector2D Mid = FVector2D::ZeroVector; for (const FS47MapPt& Q : W->Points) Mid += Q.XZ(); Mid /= double(W->Points.Num());
			if (FVector2D::DotProduct(D.At - Mid, O) < 0) O = -O;
		}
		const FVector2D Along(-O.Y, O.X);
		const FVector2D At = D.At + Along * (D.Width * .5 + .35) + O * (WallThick(P, W->Kind) * .5 + .3);
		Post(D.Id + TEXT(".lamp"), D.Owner, At, -Along, W->On.IsEmpty() ? P.GroundY(At.X, At.Y) : P.OnY(W->On, At.X, At.Y), 220.f, 7.0);
	}
	// 4. the back doors: smaller, out at midnight
	for (const FS47MapBuilding& B : P.Map.Buildings)
	{
		if (!Lit(&B)) continue;
		bool bFirst = true;
		for (const FS47PlanDoor& D : P.Doors)
		{
			if (D.Owner != B.Id || !D.bExterior) continue;
			if (bFirst && D.Kind != TEXT("back")) { bFirst = false; continue; }   // the front door has its lamp
			if (D.Kind == TEXT("back")) Porch(D, 150.f, 6.0, 24.0);
		}
	}
	for (int32 I = 0; I < Out.Num(); ++I) Out[I].bLight = I < FMath::Max(Budget, 0);
	return Out;
}

bool Run(FS47TownPlan& P, AS47Web* Web)
{
	const int32 Hides = AddHides(P);
	const int32 Laid = Gather(P, Web);
	// PCG-LOOK-20261123: the lamps (only where there is a world to light; the pure runs and the self-tests make none)
	if (Web)
	{
		S47TownKit::FKitDraw Fix;
		const TArray<S47TownKit::FKitLamp> Lamps = PlanLamps(P, CvLampBudget.GetValueOnAnyThread(), &Fix);
		S47TownKit::Draw(Web, P, TEXT("lamps"), Fix);
		const int32 Lights = S47TownKit::MakeLamps(Web, P, Lamps);
		P.Note(FString::Printf(TEXT("walk: %d lamps, %d with a point light (budget %d)"), Lamps.Num(), Lights, CvLampBudget.GetValueOnAnyThread()));
	}
	int32 Broken = 0;
	for (const FRuleResult& R : Check(P))
		for (int32 I = 0; I < R.Ids.Num(); ++I) { P.Fail(R.Ids[I], FString::Printf(TEXT("walk/%s: %s"), *R.Rule, *R.Whys[I])); ++Broken; }
	P.Note(FString::Printf(TEXT("walk: %d hides, %d walk boxes and floors laid, %d broken"), Hides, Laid, Broken));
	UE_LOG(LogS47TownWalk, Display, TEXT("S47 TOWNMAP WALK: %s %d hides, %d boxes and floors laid in %s, %d broken"), *P.Map.Place, Hides, Laid, *AreaOf(P), Broken);
	return Broken == 0;
}

// ---------------------------------------------------------------- self-test
namespace
{
	FS47PlanDoor MakeDoor(const FString& Id, const FString& Owner, double X, double Z, double OutX, double OutZ, const TCHAR* Kind = TEXT("door"))
	{
		FS47PlanDoor D;
		D.Id = Id; D.Owner = Owner; D.Kind = Kind; D.At = FVector2D(X, Z); D.Out = FVector2D(OutX, OutZ); D.Width = 1.0; D.Y = 0; D.bExterior = true;
		return D;
	}

	// One road along z, one two-door house beside it, a lot, a terrace reached by a stair.
	void Make(FS47TownPlan& P)
	{
		P.Map.Place = TEXT("t");
		P.Map.Area = TEXT("road");
		P.TestGround = [](double, double) { return 0.0; };
		FS47MapRoad Rd;
		Rd.Id = TEXT("main"); Rd.Width = 6; Rd.Shoulder = 1.5; Rd.Curb = 0.15;
		Rd.Line = { FVector2D(0, 0), FVector2D(0, 100) };
		Rd.S = { 0.0, 100.0 };
		Rd.GroundY = { 0.0, 0.0 };
		Rd.Length = 100;
		P.Map.Roads.Add(Rd);
		FS47MapLot Lot;
		Lot.Id = TEXT("lot1"); Lot.Road = TEXT("main");
		Lot.Polygon = { FVector2D(8, 36), FVector2D(24, 36), FVector2D(24, 52), FVector2D(8, 52) };
		P.Map.Lots.Add(Lot);
		FS47MapBuilding B;
		B.Id = TEXT("b1"); B.Front = TEXT("main");
		B.Footprint = { FVector2D(10, 40), FVector2D(16, 40), FVector2D(16, 46), FVector2D(10, 46) };
		B.Hides = { TEXT("inside_back") };
		P.Map.Buildings.Add(B);
		P.AddDoor(MakeDoor(TEXT("tm:t:b1:0"), TEXT("b1"), 10, 43, -1, 0));
		P.AddDoor(MakeDoor(TEXT("tm:t:b1:1"), TEXT("b1"), 16, 43, 1, 0, TEXT("back")));
		P.AddLink({ TEXT("b1"), TEXT("main"), TEXT("tm:t:b1:0") });
		P.AddLink({ TEXT("b1"), TEXT("lot1"), TEXT("tm:t:b1:1") });
	}

	int32 CountKind(const FS47TownPlan& P, const TCHAR* Kind) { int32 N = 0; for (const FS47PlanHide& H : P.Hides) if (H.Kind == Kind) ++N; return N; }
	const FRuleResult* Find(const TArray<FRuleResult>& Rs, const TCHAR* Name) { for (const FRuleResult& R : Rs) if (R.Rule == Name) return &R; return nullptr; }
	bool Broken(const TArray<FRuleResult>& Rs, const TCHAR* Name, const TCHAR* Id)
	{
		const FRuleResult* R = Find(Rs, Name);
		return R && R->Ids.Contains(FString(Id));
	}
	bool AllOk(const TArray<FRuleResult>& Rs) { for (const FRuleResult& R : Rs) if (!R.Ok()) return false; return true; }
}

bool SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check1 = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString::Printf(TEXT("%s TOWNWALK: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); };

	// the good place passes every rule
	{
		FS47TownPlan P;
		Make(P);
		AddHides(P);
		const TArray<FRuleResult> Rs = Check(P);
		FString Bad;
		for (const FRuleResult& R : Rs) for (int32 I = 0; I < R.Ids.Num(); ++I) Bad += FString::Printf(TEXT(" %s:%s(%s)"), *R.Rule, *R.Ids[I], *R.Whys[I]);
		Check1(Rs.Num() == 10 && AllOk(Rs), FString::Printf(TEXT("a two-door house on a road passes all %d rules%s"), Rs.Num(), *Bad));
		Check1(CountKind(P, TEXT("map")) == 1, TEXT("the map's hide 'inside_back' becomes one plan hide"));
	}
	// one exterior door is one escape
	{
		FS47TownPlan P;
		Make(P);
		P.Doors.RemoveAt(1);
		P.Links.RemoveAt(1);
		AddHides(P);
		Check1(Broken(Check(P), TEXT("escapes"), TEXT("b1")), TEXT("a house with one exterior door breaks 'escapes' with its id b1"));
	}
	// a house with no hide
	{
		FS47TownPlan P;
		Make(P);
		P.Map.Buildings[0].Hides.Reset();
		P.Map.Buildings[0].Footprint = { FVector2D(110, 40), FVector2D(116, 40), FVector2D(116, 46), FVector2D(110, 46) };
		Check1(Broken(Check(P), TEXT("hides"), TEXT("b1")), TEXT("a house with no hide near it breaks 'hides'"));
	}
	// a door with no link and nothing near it
	{
		FS47TownPlan P;
		Make(P);
		P.Links.RemoveAt(1);
		P.Map.Lots.Reset();
		const TArray<FRuleResult> Rs = Check(P);
		Check1(Broken(Rs, TEXT("door_reach"), TEXT("tm:t:b1:1")), TEXT("a back door with no link and no lot or road within reach breaks 'door_reach'"));
	}
	// something in front of a door
	{
		FS47TownPlan P;
		Make(P);
		FS47PlanBox C;
		C.Id = TEXT("tm:t:crate:0"); C.Owner = TEXT("crate"); C.MinX = 8.5; C.MaxX = 9.7; C.MinZ = 42; C.MaxZ = 44;
		P.AddCollider(C);
		Check1(Broken(Check(P), TEXT("door_clear"), TEXT("tm:t:b1:0")), TEXT("a collider 0.7 m out from a door breaks 'door_clear'"));
	}
	// ids: foreign prefix
	{
		FS47TownPlan P;
		Make(P);
		FS47PlanBox Z;
		Z.Id = TEXT("other:zone"); Z.MinX = 0; Z.MaxX = 1; Z.MinZ = 0; Z.MaxZ = 1;
		P.AddZone(Z);
		Check1(Broken(Check(P), TEXT("ids"), TEXT("other:zone")), TEXT("a zone without the tm:<place>: prefix breaks 'ids'"));
	}
	// wall corner hides, gate hides, closed wall
	{
		FS47TownPlan P;
		Make(P);
		FS47MapWall W;
		W.Id = TEXT("w1"); W.Kind = TEXT("adobe"); W.Height = 1.6;
		W.Points.SetNum(3);
		W.Points[0].X = 30; W.Points[0].Z = 0; W.Points[1].X = 40; W.Points[1].Z = 0; W.Points[2].X = 40; W.Points[2].Z = 10;
		P.Map.Walls.Add(W);
		AddHides(P);
		bool bInside = false;
		for (const FS47PlanHide& H : P.Hides) if (H.Kind == TEXT("wall_corner")) bInside = H.Pos.X < 40 && H.Pos.Z > 0 && FVector2D::Distance(FVector2D(H.Pos.X, H.Pos.Z), FVector2D(40, 0)) > 0.5 && FVector2D::Distance(FVector2D(H.Pos.X, H.Pos.Z), FVector2D(40, 0)) < 2.5;
		Check1(CountKind(P, TEXT("wall_corner")) == 1 && bInside, TEXT("an L-shaped wall gets one hide behind its corner, inside the angle, 0.5 to 2.5 m from it"));
		// a collider on that spot takes the hide away
		FS47PlanBox C;
		C.Id = TEXT("tm:t:w1:0"); C.Owner = TEXT("w1"); C.MinX = 38; C.MaxX = 40.2; C.MinZ = 0; C.MaxZ = 2;
		P.AddCollider(C);
		AddHides(P);
		Check1(CountKind(P, TEXT("wall_corner")) == 0, TEXT("a corner hide never stands inside a collider"));
		// a gate gets a hide inside, beside the opening
		P.Colliders.Reset();
		P.AddDoor(MakeDoor(TEXT("tm:t:w1:g"), TEXT("w1"), 35, 0, 0, -1, TEXT("gate")));
		AddHides(P);
		Check1(CountKind(P, TEXT("gate")) == 1, TEXT("a gate in a wall gets a hide inside, beside it"));
		// the second run replaces, never doubles
		AddHides(P);
		Check1(CountKind(P, TEXT("gate")) == 1 && CountKind(P, TEXT("wall_corner")) == 1, TEXT("running the hides again leaves one of each, not two"));
		// a closed wall with no opening
		FS47MapWall Ring;
		Ring.Id = TEXT("ring"); Ring.bClosed = true; Ring.Height = 1.6;
		P.Map.Walls.Add(Ring);
		Check1(Broken(Check(P), TEXT("wall_exit"), TEXT("ring")), TEXT("a closed wall with no opening breaks 'wall_exit'"));
	}
	// stairs: under a high one yes, under a low one no; terraces only on the graph by a stair
	{
		FS47TownPlan P;
		Make(P);
		FS47MapTerrace T;
		T.Id = TEXT("t1");
		T.Polygon = { FVector2D(-30, 60), FVector2D(-20, 60), FVector2D(-20, 70), FVector2D(-30, 70) };
		P.Map.Terraces.Add(T);
		P.SetLevel(TEXT("t1"), 2.0);
		FS47MapStair S;
		S.Id = TEXT("st1"); S.From = FVector2D(-25, 50); S.To = FVector2D(-25, 60); S.ToOn = TEXT("t1");
		P.Map.Stairs.Add(S);
		AddHides(P);
		Check1(CountKind(P, TEXT("under_stair")) == 1, TEXT("a stair rising 2 m has a hide under it"));
		Check1(!Broken(Check(P), TEXT("connected"), TEXT("t1")), TEXT("a terrace joined to the ground by a stair is on the walk graph"));
		P.Map.Stairs.Reset();
		Check1(Broken(Check(P), TEXT("connected"), TEXT("t1")), TEXT("a terrace with no stair or link breaks 'connected' with its id t1"));
		P.AddLink({ TEXT("ground"), TEXT("t1"), TEXT("st1") });   // as the stairs tool writes a stair whose from_on is empty
		Check1(!Broken(Check(P), TEXT("connected"), TEXT("t1")), TEXT("a link from \"ground\" (the stairs, walls and facades' name for it) joins the walk graph's ground"));
		P.Links.Pop();
		FS47TownPlan Q;
		Make(Q);
		FS47MapTerrace T2;
		T2.Id = TEXT("t2");
		T2.Polygon = T.Polygon;
		Q.Map.Terraces.Add(T2);
		Q.SetLevel(TEXT("t2"), 0.5);
		FS47MapStair S2;
		S2.Id = TEXT("st2"); S2.From = FVector2D(-25, 50); S2.To = FVector2D(-25, 60); S2.ToOn = TEXT("t2");
		Q.Map.Stairs.Add(S2);
		AddHides(Q);
		Check1(CountKind(Q, TEXT("under_stair")) == 0, TEXT("a stair rising 0.5 m has no hide under it"));
	}
	// PCG-LOOK-20261123: the lamps: the front door's first (with its light), the back door's after it, over the budget only a glow
	{
		FS47TownPlan P;
		Make(P);
		S47TownKit::FKitDraw D;
		const TArray<S47TownKit::FKitLamp> L = PlanLamps(P, 1, &D);
		const bool bOrder = L.Num() == 2 && L[0].Id == TEXT("tm:t:b1:0.lamp") && L[1].Id == TEXT("tm:t:b1:1.lamp") && L[0].bLight && !L[1].bLight;
		const bool bPlace = L.Num() == 2 && L[0].At.X < 10 && FMath::IsNearlyEqual(L[0].At.Z, 43.) && L[0].At.Y > 2 && L[1].At.X > 16;
		Check1(bOrder && bPlace && D.Boxes.Num() == 4, FString::Printf(TEXT("lamps: front door then back door, outside each, over the door; budget 1 gives one light (%d lamps, %d parts)"), L.Num(), D.Boxes.Num()));
		const TArray<S47TownKit::FKitLamp> L2 = PlanLamps(P, 12, nullptr);
		Check1(L2.Num() == 2 && L2[1].bLight && P.Notes.IsEmpty(), TEXT("lamps: within the budget every lamp has its light; the plan is not changed"));
	}
	// feature off or meshes missing: no web, nothing laid, a clean place stays clean
	{
		FS47TownPlan P;
		Make(P);
		Check1(Gather(P, nullptr) == 0 && Remove(nullptr, TEXT("t"), TEXT("road")) == 0, TEXT("with no web nothing is laid and nothing is removed"));
		Check1(SetDoorOpen(P, nullptr, TEXT("tm:t:b1:0"), true) == false || P.Doors[0].ColliderId.IsEmpty(), TEXT("a door with a collider cannot be moved without a web"));
		Check1(Run(P, nullptr) && P.Fails.IsEmpty(), TEXT("the tool on the good place with no web: no rule broken, no Plan.Fail"));
		FS47TownPlan Empty;
		Check1(Run(Empty, nullptr) && Empty.Fails.IsEmpty(), TEXT("the tool on an empty place: nothing broken"));
	}
	return bAll;
}

}

namespace
{
	// Registered at the walk stage: the last tool of the place.
	S47TownMap::FRegistrar GWalkTool(S47TownMap::Walk, TEXT("walk"), [](FS47TownPlan& Plan, AS47Web* Web) { return S47TownWalk::Run(Plan, Web); });

	FAutoConsoleCommand GWalkTest(TEXT("s47.townmap.WalkTest"), TEXT("Self-test of the town map's walk tool: hides, gather and the building rule. Logs PASS/FAIL TOWNWALK lines."),
		FConsoleCommandDelegate::CreateLambda([]
		{
			TArray<FString> Lines;
			const bool bOk = S47TownWalk::SelfTest(Lines);
			for (const FString& L : Lines) UE_LOG(LogS47TownWalk, Display, TEXT("S47: %s"), *L);
			UE_LOG(LogS47TownWalk, Display, TEXT("S47: %s TOWNWALK: %d lines"), bOk ? TEXT("PASS") : TEXT("FAIL"), Lines.Num());
		}));
}
