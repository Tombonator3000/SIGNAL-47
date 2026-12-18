#include "S47WorldInternal.h"

using namespace S47WorldLocal;

// Stopped where the truck is left: the engine off, and the player gets out by the door.
void US47World::Park(const FString& Place)
{
	FLegRec& L = Legs[Leg];
	// the trip's place reached; on the highway that is the diner's lot or Caliche's street (the old
	// road is no place to arrive at: the truck is only left there)
	const bool bArrived = Trip && Trip->To == Place && Place != TEXT("roswell") && (Place != TEXT("diner") || AtDiner(L.Drive->Pos));
	TFunction<void()> OnArrive = Trip ? Trip->OnArrive : nullptr;
	Trouble.Reset(L.Truck, L.Drive.Get());
	bDriving = false;
	// IGNITION-20261111: got out by hand with the engine running, it stays running: idling, lights on.
	// Arriving parks it as before (the engine off); the key in the cab turns it off first.
	const bool bKeep = bLeaveRunning && Engine && Engine->On() && !Engine->Stopping() && L.Drive->bEngine;
	bLeaveRunning = false;
	if (Engine && !bKeep) Engine->Stop();
	if (Engine && bKeep) Engine->Set(L.Drive->Rpm, 0);
	L.Truck->SetDriving(false);
	L.Truck->SetHeadlights(bKeep);
	if (bKeep) { bIdleOut = true; IdleTruck = L.Truck; IdleArea = AreaOf(Place); }
	TruckAt = Place; Leg.Reset(); Trip.Reset(); Autopilot.Reset();
	ParkAt(Place);
	if (bPersonalTransport) PersonalVehicle = TruckSave();
	else if (PersonalVehicle) ServiceVehicle = TruckSave();
	Hold(true);
	Fade(true);
	// out by the door at once: from this frame the camera is the player's again; where no walk zone
	// of the area is by a door, onto the ground round the truck
	Enter(AreaOf(Place));
	SetGround(Place);
	GetOut(*L.Truck);
	UE_LOG(LogS47World, Display, TEXT("S47: parked at %s%s"), *Place, bArrived ? TEXT(", arrived") : TEXT(""));
	if (M && M->Story) M->Story->After(0.4, [this, bArrived, OnArrive, Place]
	{
		Hold(false);
		Fade(false);
		if (bArrived && OnArrive) OnArrive();
		if (OnParked) OnParked(Place);
	});
}

void US47World::GetOut(FS47Truck& T)
{
	const double H = T.Rotation.Y;
	TOptional<FVector> Spot = DoorSpot(T);
	// (out anywhere, Tom 22 October 2026: where neither door has room, beside the truck a little
	// further off, or at an end of it)
	if (!Spot) Spot = RoomBy(T);
	const FVector V = Spot ? *Spot : AboutUp(FVector(-1.75, 0, -0.3), H) + T.Position;
	// (on the ground under them: where the area's floor is read off the world, it is read from the
	// truck's ground, not from wherever the walker last stood)
	if (M && M->Player) M->Player->FloorY = T.Position.Y;
	Place(V.X, V.Z, H);
}

/** Ground to stand on by one of the truck's doors, in the given walk (the area's walkable zones
 *  and what stands on them; the player's own by default, with the ground round the truck), clear of
 *  everything in the way, or unset. */
TOptional<FVector> US47World::DoorSpot(const FS47Truck& T, const FString& WalkArea) const
{
	if (!M || !M->Web || !M->Player) return {};
	const double H = T.Rotation.Y, R = M->Player->Radius, E = 1e-6;
	const TArray<FS47Rect>& Zones = WalkArea.IsEmpty() ? M->Web->Zones() : M->Web->ZonesMutable(WalkArea);
	const TArray<FS47Rect>& Cols = WalkArea.IsEmpty() ? M->Web->Colliders() : M->Web->CollidersMutable(WalkArea);
	for (const double Side : { -1.0, 1.0, -1.4, 1.4 })
	{
		const FVector V = AboutUp(FVector(Side * 1.75, 0, -0.3), H) + T.Position;
		bool bWalk = WalkArea.IsEmpty() && M->Player->Walkable(V.X, V.Z);
		if (!WalkArea.IsEmpty()) for (const FS47Rect& B : Zones) if (B.bEnabled && V.X >= B.MinX + R - E && V.X <= B.MaxX - R + E && V.Z >= B.MinZ + R - E && V.Z <= B.MaxZ - R + E) { bWalk = true; break; }
		if (!bWalk) continue;
		// (the box the walk keeps round the truck is passed over: these spots are outside the truck
		// itself, and the box is far bigger than the truck when it stands at an angle)
		bool bHit = false;
		for (const FS47Rect& C : Cols) if (C.Id != TEXT("truck") && V.X + R > C.MinX && V.X - R < C.MaxX && V.Z + R > C.MinZ && V.Z - R < C.MaxZ) { bHit = true; break; }
		if (!bHit) return V;
	}
	return {};
}

/** Room beside the truck where neither door has any (a wall, a fence, a post by it, or the truck
 *  turned across the box the walk keeps round it): further out from each side, then behind it and
 *  in front, in the player's own walk. */
TOptional<FVector> US47World::RoomBy(const FS47Truck& T) const
{
	if (!M || !M->Web || !M->Player) return {};
	const double H = T.Rotation.Y, R = M->Player->Radius;
	TArray<FVector, TInlineAllocator<16>> Tries;
	for (const double D : { 2.4, 3.2, 4.0, 4.8 }) { Tries.Add(FVector(-D, 0, -0.3)); Tries.Add(FVector(D, 0, -0.3)); }
	for (const double D : { 3.6, 4.4 }) { Tries.Add(FVector(0, 0, D)); Tries.Add(FVector(0, 0, -D)); }
	for (const FVector& L : Tries)
	{
		const FVector V = AboutUp(L, H) + T.Position;
		if (!M->Player->Walkable(V.X, V.Z)) continue;
		bool bHit = false;
		for (const FS47Rect& C : M->Web->Colliders()) if (C.Id != TEXT("truck") && V.X + R > C.MinX && V.X - R < C.MaxX && V.Z + R > C.MinZ && V.Z - R < C.MaxZ) { bHit = true; break; }
		if (!bHit) return V;
	}
	return {};
}

// ---------- the ground round the truck where it is left (Tom 22 October 2026) ----------

FS47Truck* US47World::TruckAtPlace(const FString& Place) const
{
	return Place == TEXT("roswell") ? OldTruckP.Get() : TruckOf(Place);
}

/** The walk a place's area has (AS47Web: the diner's area walks the road's). */
FString US47World::WalkOf(const FString& Place) const
{
	if (Place == TEXT("motel")) return TEXT("saro");
	if (Place == TEXT("diner")) return M && M->Web && M->Web->ZonesMutable(TEXT("road")).Num() ? FString(TEXT("road")) : Place;
	return Place;
}

void US47World::SetGround(const FString& Place)
{
	// The web version lets the player out only where the area has walk zones by a door (the lots, the
	// yard and the field, Caliche, the road's stops by the herd and the deputy's car), as nothing else
	// is walked. Here the truck can be left anywhere: where a door has a walk zone by it, that is
	// walked as it is; elsewhere the player walks where the truck itself could stand (its leg's
	// ground, clear of the leg's posts, rocks, walls and fences), within GROUND_R of it, so they can
	// walk away from it and back, and get in again.
	if (!M || !M->Player) return;
	AS47Walker* P = M->Player;
	P->Ground = nullptr;
	P->GroundArea.Reset();
	GroundLeg.Reset();
	if (Place.IsEmpty() || bDriving || !bLegsMade) return;
	const FString LegId = Place == TEXT("roswell") ? Place : S47Legs::LegOf(Place);
	const FS47Truck* T = TruckAtPlace(Place);
	if (!T || !Legs.Contains(LegId)) return;
	// (a walk zone or the open land by a door: the area's own walk will do)
	const FString A = AreaOf(Place);
	if (A == Area ? DoorSpot(*T).IsSet() : DoorSpot(*T, WalkOf(Place)).IsSet()) return;
	if (A != Area) for (const double Side : { -1.0, 1.0 })
	{
		const FVector V = AboutUp(FVector(Side * 1.75, 0, -0.3), T->Rotation.Y) + T->Position;
		if (OnLand(V.X, V.Z, A)) return;
	}
	GroundLeg = LegId;
	GroundAt = T->Position;
	P->GroundArea = AreaOf(Place);
	TWeakObjectPtr<US47World> Self = this;
	P->Ground = [Self](double X, double Z) { return Self.IsValid() && Self->OnGround(X, Z); };
	UE_LOG(LogS47World, Display, TEXT("S47: ground round the truck at %s (leg %s, %.1f %.1f)"), *Place, *LegId, GroundAt.X, GroundAt.Z);
}

bool US47World::OnGround(double X, double Z)
{
	FLegRec* L = GroundLeg.IsEmpty() ? nullptr : Legs.Find(GroundLeg);
	if (!L || !M || !M->Player) return false;
	if (FMath::Square(X - GroundAt.X) + FMath::Square(Z - GroundAt.Z) > GROUND_R * GROUND_R) return false;
	IS47DriveArea& A = *L->Area;
	const double R = M->Player->Radius;
	// where the truck could stand, the player's whole width (the old road's test also notes that the
	// highway was run into, for chapter six's word about it: not for a walk)
	FS47OldRoad* Old = GroundLeg == TEXT("roswell") ? OldRoad() : nullptr;
	const bool bHitBack = Old && Old->bHitBack;
	bool bOff = false;
	for (const FVector2D& D : { FVector2D(0, 0), FVector2D(-R, -R), FVector2D(R, -R), FVector2D(-R, R), FVector2D(R, R) })
	{
		if (A.Blocked(X + D.X, Z + D.Y)) { bOff = true; break; }
	}
	if (Old) Old->bHitBack = bHitBack;
	if (bOff) return false;
	// and clear of what stops the truck there
	for (const FS47Obstacle& O : A.Obstacles)
	{
		if (O.bCircle ? FMath::Square(X - O.X) + FMath::Square(Z - O.Z) < FMath::Square(O.R + R) : X > O.MinX - R && X < O.MaxX + R && Z > O.MinZ - R && Z < O.MaxZ + R) return false;
	}
	return true;
}

// ---------- the open land (Tom 22 October 2026: once out of the truck, walk round freely there) ----------

void US47World::MakeLands()
{
	// Each outdoor area's open land, in world terms, from what the web version's builders draw there
	// (the sources are named at each). The web version walks only its zones; these are walked as well.
	Lands.Reset();
	// ---- SARO, in the site's terms (the control room at the origin, north is -z) ----
	{
		FLand L;
		L.Leg = TEXT("saro");
		L.In = [](double X, double Z)
		{
			// Freeform's open land: up to where the walker goes on over the road's (WalkOver), and a little past it for the frame between.
			if (S47OpenLand::Live()) return S47OpenLand::InSaroCore(X + S47Geo::SARO_IN_ROAD.X, Z + S47Geo::SARO_IN_ROAD.Z, S47OpenLand::HandOverM + 4);
			// Exterior.ts ground: SARO's own land, a ring 1900 m out (flat to 300 m, rolling beyond, the
			// array graded flat: arrayLayout.ts ARRAY_FLAT), walked within 600 m. South of the site the
			// road's piece of ground lies over it (corridors.ts saroCorridorGround, site x -144..83.66,
			// z 100..900, with the ring sunk under it and a little round it): there only that piece, to
			// z 860 (the road's area takes the drive over at 784.8)
			if (X >= -146 && X <= 98 && Z >= 98 && Z <= 902) return X >= -143.5 && X <= 83 && Z >= 100.5 && Z <= 860;
			return X * X + Z * Z <= 600.0 * 600.0 || (X >= -296 && X <= 276 && Z >= -521 && Z <= 0);
		};
		L.Out = {
			// the control room and the annex on their plinths, the fire exit's stoop (ControlRoom.ts,
			// Annex.ts, Grounds.ts RAISED), the photo lab and the east wing (ServiceYard.ts, Exterior.ts):
			// their walls are no colliders, the zones keep the player to the doors
			{ -6.7, 6.7, -5.9, 5.9 }, { -6.6, 2.6, 5.8, 11.1 }, { -7.75, -6.0, 4.75, 6.65 }, { 12.6, 19.2, -6.0, 1.0 }, { 20.2, 39.0, -5.9, 5.9 },
			// the slabs at floor level, 0.6 m over the ground, their edges and rails held by the zones
			// (ServiceYard.ts): the landing, the east walk, the S-03 apron, the lab path, the pad and its ramp
			// The unrailed truck ramp is entered from its sides too. Its old excluded
			// rectangle left an impassable gap between gRamp and the surrounding ground.
			{ 6.3, 11.0, -0.6, 3.4 }, { 8.0, 11.0, -19.6, -0.6 }, { 11.0, 12.6, -13.4, -8.6 }, { 11.0, 12.6, -1.9, -0.6 }, { 6.6, 13.0, 3.4, 12.4 },
			// the array's chain-link fence at z -20 (Exterior.ts), its gate shut unless the gate's own zone
			// is open (Field.ts); the highway's opening through it as it is drawn
			{ -80, -28.6, -20, -20 }, { -19.4, 60, -20, -20 },
			// the site's ranch fence (Grounds.ts)
			{ -18.6, 46.5, 34.5, 34.5 }, { 46.5, 46.5, -19.9, 34.5 },
			// the highway's right-of-way fences on the road's piece (roadProps.ts fences, road x -21 and 21,
			// drawn from site z 100), open at the motel and at the cattle guard; the ranch's gate is shut
			{ -45, -45, 100, 640 }, { -45, -45, 732, 817 }, { -45, -45, 823, 860 }, { -3, -3, 100, 860 },
			// and the pasture's north fence
			{ -143.5, -45.3, 740, 740 },
		};
		L.Y = [](double X, double Z)
		{
			// groundCover.ts saroFlora's ground, in the site's terms: the road's surface on its piece,
			// SARO's land elsewhere, the verge of the road's stretch south of z 36
			const double Rx = X + S47Geo::SARO_IN_ROAD.X, Rz = Z + S47Geo::SARO_IN_ROAD.Z;
			if (Rz >= -200 && S47Geo::InRect(S47Geo::SARO_PATCH, Rx, Rz)) return S47RoadTerrain::SurfaceY(Rx, Rz);
			double Y = S47GroundCover::SaroLand(X, Z);
			if (Z > 36 && FMath::Abs(Rx) < S47RoadTerrain::HWY.Flat) Y = FMath::Max(Y, S47RoadShape::HLow(Rx, Rz));
			return Y;
		};
		Lands.Add(TEXT("saro"), MoveTemp(L));
	}
	// ---- the road, the diner and Caliche (the diner's area walks it; road terms are world x - 8000) ----
	{
		FLand L;
		L.Leg = TEXT("road");
		L.In = [](double X, double Z)
		{
			// roadTerrain.ts groundGeometry: the desert grid, road x -3000..2300, z -2700..4400, less 50 m.
			// North of z 450 this area shows SARO's stretch with its motel and site as far views (their own
			// area has them), and the pasture's west end the far view of STATION 01 (roadPlaces.ts)
			const double Lx = X - ROAD_ORIGIN.X;
			// Freeform's open land: all of it, to the rim's fence (the same grid, its northern half as well).
			if (S47OpenLand::Live()) return S47OpenLand::InRim(Lx, Z);
			if (Lx < -2950 || Lx > 2250 || Z < 450 || Z > 4350) return false;
			return !(Lx < -560 && Z < 730);
		};
		// the barricades across the old road's mouth, until chapter five sends the truck out on it
		// (roadProps.ts roadClosed: their posts at road x 25.5; the wall behind them at x 30 holds always)
		// (Freeform's open land: the barricades themselves, as one can go round them)
		L.Closed = [this](double X, double Z) { return Road && Road->RoadClosed() && X - ROAD_ORIGIN.X > 24.5 && (!S47OpenLand::Live() || X - ROAD_ORIGIN.X < 27) && Z > 1981.95 && Z < 2017.95; };
		Lands.Add(TEXT("diner"), MoveTemp(L));
	}
	// ---- STATION 01 (station terms are world z - 8000) ----
	{
		FLand L;
		L.Leg = TEXT("station01");
		L.In = [](double X, double Z)
		{
			// Station01.ts terrain: its own land runs 2.8 km out, with the last of the track's ground on it
			// (corridors.ts stationCorridorGround); walked within 600 m of the station (the highway, 630 m
			// off, is not drawn here)
			const double Lz = Z - STATION_ORIGIN.Z;
			if (S47OpenLand::Live())
			{
				const S47Geo::FXZ Across = S47Geo::StationToRoad(X, Lz);
				return S47OpenLand::InStationCore(Across.X, Across.Z, S47OpenLand::HandOverM + 4);
			}
			return X * X + Lz * Lz <= 600.0 * 600.0;
		};
		// the compound's fence (stationLayout.ts STATION_FENCE: posts and wire, no colliders): its zones
		// and the walk gap, chained until chapter three, are the only way in
		L.Out = { { S47Geo::STATION_FENCE.X0, S47Geo::STATION_FENCE.X1, S47Geo::STATION_FENCE.Z0 + STATION_ORIGIN.Z, S47Geo::STATION_FENCE.Z1 + STATION_ORIGIN.Z } };
		// (legs.ts StationDrive.height: the track's ground on its piece, the station's own land elsewhere)
		L.Y = [this](double X, double Z) { const FLegRec* G = Legs.Find(TEXT("station01")); return G ? G->Area->Height(X, Z) : 0.0; };
		Lands.Add(TEXT("station01"), MoveTemp(L));
	}
	// ---- the old road at dawn ----
	{
		FLand L;
		L.Leg = TEXT("roswell");
		L.In = [this](double X, double Z)
		{
			// OldRoad.ts blocked: between the old road's fences (17 m out; the truck keeps 14.5 m), and on
			// the highway by the diner. (Its Blocked notes the highway run into, for chapter six's word to
			// the driver: not for a walk.)
			FS47OldRoad* R = OldRoad();
			if (!R) return false;
			const bool bHit = R->bHitBack;
			const bool bOn = !R->Blocked(X, Z);
			R->bHitBack = bHit;
			return bOn;
		};
		// Caliche at dawn is seen from here, but its buildings hold nothing on this road (OldRoad.ts)
		L.Out = { { ROAD_ORIGIN.X - 42, ROAD_ORIGIN.X + 48, 2017.95, 2300 } };
		L.Y = [this](double X, double Z) { const FS47OldRoad* R = OldRoad(); return R ? R->Height(X, Z) : 0.0; };
		Lands.Add(TEXT("roswell"), MoveTemp(L));
	}
}

double US47World::LandY(double X, double Z)
{
 if (Area == TEXT("saro"))
 {
  if (const auto* L = Legs.Find(Area))
  {
   const auto* Drive = static_cast<const FArrivalSaroDrive*>(L->Area.Get());
   if (Drive && Drive->CountyActive())
   {
    // Keep interior and structural floors, not the synthetic desert height of
    // overlapping web walk zones. The visible access crosses the old apron.
    const double Native = std::numeric_limits<double>::quiet_NaN();
    if (S47SaroSave::InStationAt(M,FVector(X,0.,Z))) return Native;
    if (S47CountyMap::StationStructure(X,Z).IsSet())
     return US47Night::SaroFloorAt(M->Web,X,Z);
    FTransform FuelFrame;
    if (S47CountyMap::FindLayerTransform(M->Web->GetWorld(), S47CountyMap::Fuel, FuelFrame))
    {
     const FVector FuelThree = S47Three::ToThree(FuelFrame.InverseTransformPosition(S47Three::ToUE(X, 0., Z)));
     const double Fx = FuelThree.X, Fz = FuelThree.Z, FuelBaseY = FuelFrame.GetLocation().Z / 100.0;
     if (Fx >= 7965.4 && Fx <= 7983.2 && Fz >= 2065.8 && Fz <= 2088.2)
     {
      double LocalY = Fz < 2077.98 ? 5.446 : 6.158;
      if (Fx >= 7967.15 && Fx <= 7968.50 && Fz >= 2077.65 && Fz <= 2078.95)
      {
       const double U = FMath::Clamp((Fz - 2077.65) / (2078.95 - 2077.65), 0.0, 1.0);
       LocalY = FMath::Lerp(5.446, 6.158, U);
      }
      return FuelBaseY + LocalY;
     }
     if (Fx >= 7962.1 && Fx <= 7965.65 && Fz >= 2074.85 && Fz <= 2077.15 && Fx >= 7964.25)
      return FuelBaseY + 5.446;
    }
    FCountyGround::FSample Ground;
    const bool Found=Drive->County.Sample(X,Z,Ground, M && M->Player ? M->Player->FloorY : -500.);
    if (Found && Ground.bApproach) return Ground.Height;
    if (Drive->StationPaving(X,Z)) return Native;
    return Found ? Ground.Height : Native;
   }
  }
 }
 // The whole exposed ramp uses its slope, including the side strips outside gRamp.
 if(Area==TEXT("saro")&&X>=6.6&&X<=13.0&&Z>=12.4&&Z<=16.7)
  return US47Night::SaroFloorAt(M?M->Web:nullptr,X,Z);
 // Open-land walking precedes the legacy zone floor. Use the same activated native seam.
 double SeamY=0;
 if(Area==TEXT("saro")&&M&&S47SaroSeam::Height(M->Web,X,Z,SeamY))return SeamY;
	const double None = std::numeric_limits<double>::quiet_NaN();
 // (ALDERETE-V2-20261115: with the walker's own floor, so the house's two storeys and its stairs give the one the feet are on)
 if(bFarmMode){const FVector O=Area==TEXT("saro")?FVector(-24,0,300):FVector(8000,0,0);if((Area==TEXT("saro")||Area==TEXT("road")||Area==TEXT("diner"))&&S47FarmWorld::InRoadAccess(X-O.X,Z-O.Z))return S47FarmWorld::FloorRoad(X-O.X,Z-O.Z,M&&M->Player?M->Player->FloorY-O.Y:None);}
	if (Area==TEXT("diner") || Area==TEXT("road"))
	{
		const double Access=S47CalicheAccess::FloorAt(X,Z);
		if (FMath::IsFinite(Access)) return Access;
	}
	if (!bLegsMade || InZone(X, Z)) return None;
	if (Area == TEXT("diner"))
	{
		if (const auto* SaroRec = Legs.Find(TEXT("saro")))
		{
			const auto* Drive = static_cast<const FArrivalSaroDrive*>(SaroRec->Area.Get());
			if (Drive && (Drive->CountyActive() || Drive->County.Scene.IsValid()))
			{
				FCountyGround::FSample Ground;
				return Drive->County.Sample(X, Z, Ground, M && M->Player ? M->Player->FloorY : -500.) ? Ground.Height : None;
			}
		}
	}
	if (Lands.IsEmpty()) MakeLands();
	const FLand* L = Lands.Find(Area);
	return L && L->Y && L->In && L->In(X, Z) ? L->Y(X, Z) : None;
}

bool US47World::InZone(double X, double Z) const
{
	if (!M || !M->Web) return false;
	for (const FS47Rect& B : M->Web->Zones()) if (B.bEnabled && X >= B.MinX && X <= B.MaxX && Z >= B.MinZ && Z <= B.MaxZ) return true;
	return false;
}

bool US47World::OnLand(double X, double Z, const FString& InArea)
{
	// On the area's ground, the player's whole width; not into a building, a raised slab, a fenced
	// compound or across a fence (with a margin wider than a step: their own zones and gates lead in);
	// within the story's limits now; clear of what stands there (the drive leg's posts, poles, rocks,
	// fences and walls; the walk's colliders and the truck hold as ever); and with the area's ground
	// meshes under it (never into the void at an area's edge).
	const FString& A = InArea.IsEmpty() ? Area : InArea;
	if (!M || !M->Player || !bLegsMade) return false;
	if ((A == TEXT("saro") && !S47SaroSave::OnStationGround(X,Z)) || A == TEXT("diner"))
	{
		if (const auto* Rec = Legs.Find(TEXT("saro")))
		{
			const auto* Drive = static_cast<const FArrivalSaroDrive*>(Rec->Area.Get());
			const bool bUseCounty = Drive && (Drive->CountyActive() || (A == TEXT("diner") && Drive->County.Scene.IsValid()));
			if (bUseCounty)
			{
				FCountyGround::FSample Ground;
				if (!Drive->County.Sample(X,Z,Ground,M->Player->FloorY) || Ground.Up < .8) return false;
				if (Drive->County.SiteBlocked(X,Z,Ground.Height,M->Player->Radius,M->Player->bCrouch ? 1.25 : 1.80)) return false;
				const double Radius = M->Player->Radius;
				for (const FVector2D D : {FVector2D(-Radius,-Radius), FVector2D(-Radius,Radius), FVector2D(Radius,-Radius), FVector2D(Radius,Radius)})
				{
					FCountyGround::FSample Side;
					if (!Drive->County.Sample(X+D.X,Z+D.Y,Side,Ground.Height) || Side.Up < .8 || FMath::Abs(Side.Height-Ground.Height) > .301) return false;
				}
				const FLegRec* ObsRec = A == TEXT("saro") ? Rec : Legs.Find(TEXT("road"));
				if (ObsRec && ObsRec->Area.IsValid())
				{
					for (const FS47Obstacle& O : ObsRec->Area->Obstacles)
						if (S47OpenLand::ObstacleHoldsOnFoot(A,O,X,Z,Radius,false,FVector::ZeroVector,M->Web.Get())) return false;
				}
				return true;
			}
		}
	}
	if (Lands.IsEmpty()) MakeLands();
	const FLand* L = Lands.Find(A);
	if (!L || !L->In) return false;
	const double R = M->Player->Radius;
 const FVector FarmOrigin=A==TEXT("saro")?FVector(-24,0,300):FVector(8000,0,0);
 const bool Farm=bFarmMode&&(A==TEXT("saro")||A==TEXT("road")||A==TEXT("diner"))&&S47FarmWorld::InRoadAccess(X-FarmOrigin.X,Z-FarmOrigin.Z);
	for (const FVector2D& D : { FVector2D(0, 0), FVector2D(-R, -R), FVector2D(R, -R), FVector2D(-R, R), FVector2D(R, R) })
	{
		if (!(Farm&&S47FarmWorld::InRoadAccess(X+D.X-FarmOrigin.X,Z+D.Y-FarmOrigin.Z))&&!L->In(X + D.X, Z + D.Y)) return false;
	}
	const double K = R + LAND_KEEP;
	// Freeform's open land: the highway's fences and the pasture's (SARO's list, from site z 100 south) are stepped through, as the road's are.
	const bool bFencesOpen = S47OpenLand::Live() && A == TEXT("saro");
	for (const FS47Box2& B : L->Out) if (!(bFencesOpen && S47PlaylogFix::SiteFenceOpen() && S47PlaylogFix::IsRanchFenceBox(B.MinX, B.MaxX, B.MinZ, B.MaxZ))) if (!(bFencesOpen && B.MinZ >= 100 && (B.MinX == B.MaxX || B.MinZ == B.MaxZ))) if (!(Farm&&A==TEXT("saro")&&B.MinX==-3&&B.MaxX==-3&&FMath::Abs(Z-(S47RoadTerrain::RanchZ(21)+300))<3.0)) if (X > B.MinX - K && X < B.MaxX + K && Z > B.MinZ - K && Z < B.MaxZ + K) return false;
	// CRIT-D254 (s47.drive.SiteFenceWalk): SARO's ranch fence holds the walker as it holds the truck, whatever the lists above did
	if (bFencesOpen && !S47PlaylogFix::SiteFenceOpen() && S47PlaylogFix::SiteFenceWalk())
	{
		if (X > -18.6 - K && X < 46.5 + K && Z > 34.5 - K && Z < 34.5 + K) return false;
		if (X > 46.5 - K && X < 46.5 + K && Z > -19.9 - K && Z < 34.5 + K) return false;
	}
	if (L->Closed && L->Closed(X, Z)) return false;
	// Freeform's hills stop where they turn steep (S47Relief, table from build_range.py; SARO's and the station's walks have none in them).
	// One who already stands inside one, an old save on what was open land, walks out.
	if (A == TEXT("diner") && S47Relief::HillStops(X - ROAD_ORIGIN.X, Z, R) && !S47Relief::HillStops(M->Player->MoveFrom.X - ROAD_ORIGIN.X, M->Player->MoveFrom.Z, R)) return false;
	if (const FLegRec* G = Legs.Find(L->Leg))
	{
		for (const FS47Obstacle& O : G->Area->Obstacles) if (S47OpenLand::ObstacleHoldsOnFoot(A, O, X, Z, R, Farm, FarmOrigin, M->Web.Get())) return false;
	}
	return GroundUnder(A, *L, X, Z);
}

bool S47OpenLand::ObstacleHoldsOnFoot(const FString& A, const FS47Obstacle& O, double X, double Z, double R, bool Farm, const FVector& FarmOrigin, const AS47Web* Web)
{
	// Grid construction checks every obstacle for each cell. Only overlapping boxes need the walking exceptions.
	if (O.bCircle) return FMath::Square(X - O.X) + FMath::Square(Z - O.Z) < FMath::Square(O.R + R);
	if (!(X > O.MinX - R && X < O.MaxX + R && Z > O.MinZ - R && Z < O.MaxZ + R)) return false;
	// SARO-GEN-RAMP-20261109: the truck ramp's open sides hold the truck, not one on foot (S47OpenLand::TruckRampSide).
	if (A == TEXT("saro") && S47OpenLand::TruckRampSide(O.MinX, O.MaxX, O.MinZ, O.MaxZ)) return false;
	// SCHOOL-V2 (Tom, d60: "en usynlig vegg rundt hele skolen"): a standing model's pad and yard hold the truck, not one on foot.
	if ((A == TEXT("road") || A == TEXT("diner")) && S47TownSites::WalkOver(O.MinX, O.MaxX, O.MinZ, O.MaxZ, Web)) return false;
	// Tom d98 («Man kan ikke gå inn i line shack»): the line shack's footprint holds the truck; on foot its walls, furniture and shut
	// doorway are walk boxes of their own (S47LandLineShack::WalkBoxes).
	if ((A == TEXT("road") || A == TEXT("diner")) && S47LandLineShack::WalkOver(O.MinX, O.MaxX, O.MinZ, O.MaxZ)) return false;
	// ALDERETE-V2-20261115: the farmhouse's whole footprint holds the truck; on foot in SARO its storeys' walls hold (FS47FarmHouseDoors).
	if (Farm && A == TEXT("saro") && S47FarmHouseV2::WalkOver(O.MinX - FarmOrigin.X, O.MaxX - FarmOrigin.X, O.MinZ - FarmOrigin.Z, O.MaxZ - FarmOrigin.Z)) return false;
	return true;
}

bool US47World::GroundUnder(const FString& InArea, const FLand& L, double X, double Z)
{
	// a ray down through each corner of the player's width onto the ground's height there, found once
	// per half-metre cell (the meshes stand still): none, and it is the edge of the world
	const FLegRec* G = Legs.Find(L.Leg);
	UWorld* W = M && M->Web ? M->Web->GetWorld() : nullptr;
	if (!G || !W || !M->Player) return false;
	TMap<FIntPoint, bool>& Cells = Under.FindOrAdd(InArea);
	const double R = M->Player->Radius;
	for (const FVector2D& D : { FVector2D(-R, -R), FVector2D(R, -R), FVector2D(-R, R), FVector2D(R, R) })
	{
		const FIntPoint C(FMath::FloorToInt((X + D.X) * 2), FMath::FloorToInt((Z + D.Y) * 2));
		if (const bool* Have = Cells.Find(C)) { if (!*Have) return false; continue; }
		const double Cx = (C.X + 0.5) / 2, Cz = (C.Y + 0.5) / 2;
  const FVector O=InArea==TEXT("saro")?FVector(-24,0,300):FVector(8000,0,0);
  const bool Farm=bFarmMode&&(InArea==TEXT("saro")||InArea==TEXT("road")||InArea==TEXT("diner"))&&S47FarmWorld::InRoadAccess(Cx-O.X,Cz-O.Z);
  const double H=Farm?S47FarmWorld::FloorRoad(Cx-O.X,Cz-O.Z):L.Y?L.Y(Cx,Cz):G->Area->Height(Cx,Cz);
		FHitResult Hit;
		const FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Land), true);
		const bool bHit = W->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(Cx, H + 3, Cz)), S47Three::ToUE(FVector(Cx, H - 6, Cz)), ECC_Visibility, Q);
		Cells.Add(C, bHit);
		if (!bHit) return false;
	}
	return true;
}

void US47World::DriveOnOldRoad()
{
	// back in the truck left on the old road: the drive goes on from where it stands (DriveOldRoad's
	// trip, without its start: the clock and chapter six's road are as they were)
	FS47TripOpts O;
	O.Leg = TEXT("roswell");
	StartTrip(TEXT("roswell"), TEXT("roswell"), O);
}

bool US47World::OwnsTruck(const FS47Truck* T) const
{
	if (!T) return false;
	if (T == SaroTruckP.Get() || T == TruckP.Get() || T == ParkedP.Get() || T == OldTruckP.Get()) return true;
	for (const TPair<FString, FLegRec>& L : Legs) if (L.Value.Truck == T) return true;
	return false;
}

FS47Truck* US47World::TruckHere() const
{
	if (Area == TEXT("roswell") || Leg == TEXT("roswell")) return nullptr;
	if (bDriving) { const FLegRec* L = Leg.IsEmpty() ? nullptr : Legs.Find(Leg); return L ? L->Truck : nullptr; }
	const FString& At = TruckAt;
	if ((At == TEXT("saro") || At == TEXT("motel")) && Area == TEXT("saro")) return SaroTruckP.Get();
	if (At == TEXT("station01") && Area == TEXT("station01")) return ParkedP.Get();
	if (At == TEXT("diner") && (Area == TEXT("diner") || Area == TEXT("road"))) return TruckP.Get();
	return nullptr;
}

// ---------- getting out wherever the truck is stopped (Tom, 16 and 19 October) ----------

FString US47World::PlaceOfLeg(const FString& Id) const
{
	// (the old road: its own truck is left where it stands, Tom 22 October 2026)
	return Id == TEXT("saro") || Id == TEXT("station01") || Id == TEXT("roswell") ? Id : Id == TEXT("road") ? FString(TEXT("diner")) : FString();
}

bool US47World::AtDiner(const FVector& Q) const
{
	// by the diner's lot (within 6 m) or on Caliche's street (Town.inTown: its walk zones)
	if (M && M->Web)
	{
		for (const FString& P : M->Web->PathsUnder(TEXT("world.town.zones[")))
		{
			const FS47Area Z = M->Web->Rect(P);
			if (Z.Contains(Q.X, Q.Z)) return true;
		}
	}
	const FS47Box2& B = DinerPark;
	return bLegsMade && Q.X > B.MinX - 6 && Q.X < B.MaxX + 6 && Q.Z > B.MinZ - 6 && Q.Z < B.MaxZ + 6;
}

bool US47World::TruckOnLot() const
{
	const FS47Truck* T = TruckAt.IsEmpty() ? nullptr : TruckOf(TruckAt);
	const TOptional<FS47Box2> B = TruckAt.IsEmpty() ? TOptional<FS47Box2>() : ParkBox(TruckAt);
	if (!T || !B) return false;
	if (bCommuteVehicle && TruckAt==TEXT("saro")) return S47ArrivalArea::Fits(T->Position,T->Rotation.Y);
	const FVector& Q = T->Position;
	return Q.X > B->MinX - 2 && Q.X < B->MaxX + 2 && Q.Z > B->MinZ - 2 && Q.Z < B->MaxZ + 2;
}

bool US47World::CanGetOut(bool bDead) const
{
	const FString& Id = Leg;
	if (!bDriving || bBusy || Id.IsEmpty() || !Trip || Trip->bFree || (Trouble.WantsKey() && !bDead)) return false;
	// (chapter six has the truck: its pedals in THE EVENT, its camera after it)
	if (OldControl) return false;
	const FLegRec* L = Legs.Find(Id);
	const FString Place = PlaceOfLeg(Id);
	if (!L || Place.IsEmpty() || FMath::Abs(L->Drive->Speed) > 0.6) return false;
	// Out wherever it is stopped (Tom 22 October 2026). The web version asks here for walk zones by
	// a door (World.walkOf: SARO's ground, STATION 01's, the diner's and Caliche's, the road's stops)
	// and keeps the player in the cab elsewhere; Park gives the ground round the truck there.
	return true;
}

bool US47World::GetOutHere(bool bDead)
{
	if (!CanGetOut(bDead)) return false;
	const FVector Q = Legs[Leg].Drive->Pos;
	const FString Place = Leg == TEXT("saro") && InBox(ParkBox(TEXT("motel")), Q) ? FString(TEXT("motel")) : PlaceOfLeg(Leg);
	UE_LOG(LogS47World, Display, TEXT("S47: getting out, leg %s at %.1f %.1f"), *Leg, Q.X, Q.Z);
	// (the diner's area is always there: no building it first behind the black)
	Park(Place);
	return true;
}

// The autopilot (tests, the developer menu): along the way to the next area, or to where the
// truck is left. Pure pursuit, slowed in time for the bends ahead; when the way lies behind, a
// turn in three points (forward on full lock, back on the other lock when it can go no further,
// and so on until it faces the way). Dt: the step (the stall timer of the turn); 0 to only look.
FS47DriveIn US47World::AutoInput(double Dt)
{
	FS47DriveIn In;
	FLegRec* L = Legs.Find(Leg);
	if (!L) return In;
	FS47DriveController& D = *L->Drive;
	const FString& Id = Leg;
	FString Next;
	if (Trip && !Trip->To.IsEmpty()) { if (S47Legs::LegOf(Trip->To) == Id) Next = TEXT("park"); else { const TArray<FString> B = S47Legs::LegsBetween(Id, Trip->To); Next = B.IsValidIndex(1) ? B[1] : FString(); } }
	const FString RoadTo = Next == TEXT("park") ? Trip->To : Next;
	// to the motel's lot: from the north, or from the south once past it
	const FString Key = Next == TEXT("park") && Trip->To == TEXT("motel") ? (D.Pos.Z > S47Geo::MOTEL_RECT().MinZ + 20 ? FString(TEXT("motelS")) : FString(TEXT("motel"))) : Next;
	const TArray<FVector>* Route = nullptr;
	if (!Key.IsEmpty()) Route = Id == TEXT("road") ? &S47Legs::RoadRoute(RoadTo, D.Pos.Z - ROAD_ORIGIN.Z) : L->Area->Routes.Find(Key);
	const bool Visitor = bCommuteVehicle && Id==TEXT("saro") && Next==TEXT("park") && Trip->To==TEXT("saro");
	// Personal arrival turns off before the ramp. Service routes remain unchanged.
	static const TArray<FVector> VisitorRoute={FVector(-22.2,-.62,60),FVector(-22.2,-.62,32),FVector(-20,-.62,26),FVector(-16.8,-.62,24),FVector(-13,-.62,22),FVector(-12.8,-.62,18),S47ArrivalArea::Park()};
	if (Visitor) Route=&VisitorRoute;
	// JOURNEY-GARAGE-20261117: a new game's Jeep stands in the east wing's garage (US47Flow::StartGame, 35.4 -0.4, facing the roll-up
	// door). The road route starts on the old pad (9, 9); aimed at from the garage, the autopilot turned into the wing's wall (eastwing:g1/g2).
	// Out through the door (x 33.2..37.6), up the apron on the corridor's middle, a 6 m turn into the access lane and west along it on
	// z 20.5 (the line the self-test "access road drives continuously east" drives), onto the route's own junction arc. Only the autopilot
	// and the test input come here (Frame); a hand-driven trip never reads a route.
	static TArray<FVector> GarageOut;
	if (Route && Id == TEXT("saro") && Key == TEXT("road") && !Visitor && D.Pos.X > 14. && D.Pos.X < 40. && D.Pos.Z > -6. && D.Pos.Z < 23.)
	{
		// built afresh for each trip (and whenever the route it continues on is another one), never a tail left from an earlier trip
		static int32 GarageTrip = -1; static const TArray<FVector>* GarageFrom = nullptr;
		const int32 ThisTrip = Trip ? Trip->N : -1;
		if (GarageOut.IsEmpty() || GarageTrip != ThisTrip || GarageFrom != Route)
		{
			GarageOut.Reset(); GarageTrip = ThisTrip; GarageFrom = Route;
			for (const FVector2D& P : { FVector2D(35.4, 1.), FVector2D(35.4, 5.5), FVector2D(35.4, 9.5), FVector2D(35.4, 14.5), FVector2D(35.2, 16.05),
				FVector2D(34.6, 17.5), FVector2D(33.64, 18.74), FVector2D(32.4, 19.7), FVector2D(30.95, 20.3), FVector2D(29.4, 20.5), FVector2D(25., 20.5),
				FVector2D(20., 20.5), FVector2D(15., 20.5) })
				GarageOut.Add(FVector(P.X, P.Y > 6. ? -.576 : 0., P.Y));
			for (int32 I = 0; I < Route->Num(); ++I) if ((*Route)[I].Z > 19.5 && (*Route)[I].X < 14.) { for (int32 J2 = I; J2 < Route->Num(); ++J2) GarageOut.Add((*Route)[J2]); break; }
		}
		// Once a trip: the least room beside the truck (half width 1.05 m) along the way out, from the obstacles the truck meets now.
		static int32 GarageChecked = -1;
		if (Trip && GarageChecked != Trip->N)
		{
			GarageChecked = Trip->N;
			double Least = TNumericLimits<double>::Max(); int32 Which = INDEX_NONE; FVector Where = FVector::ZeroVector;
			for (int32 S = 0; S + 1 < GarageOut.Num() && GarageOut[S].X > 14.; ++S)
				for (int32 Step = 0; Step < 10; ++Step)
				{
					const FVector P = FMath::Lerp(GarageOut[S], GarageOut[S + 1], Step / 10.);
					for (int32 O = 0; O < L->Area->Obstacles.Num(); ++O)
					{
						const FS47Obstacle& B = L->Area->Obstacles[O];
						const double Gap = B.bCircle ? FVector2D::Distance(FVector2D(P.X, P.Z), FVector2D(B.X, B.Z)) - B.R
							: FVector2D(FMath::Max3(B.MinX - P.X, 0., P.X - B.MaxX), FMath::Max3(B.MinZ - P.Z, 0., P.Z - B.MaxZ)).Size();
						if (Gap - 1.05 < Least) { Least = Gap - 1.05; Which = O; Where = P; }
					}
				}
			if (Which != INDEX_NONE)
			{
				const FS47Obstacle& B = L->Area->Obstacles[Which];
				UE_LOG(LogS47World, Display, TEXT("S47: autopilot garage exit: least room beside the truck %.2f m at %.1f %.1f, obstacle %d (%s)%s"), Least, Where.X, Where.Z, Which,
					*(B.bCircle ? FString::Printf(TEXT("circle r %.2f at %.1f %.1f"), B.R, B.X, B.Z) : FString::Printf(TEXT("box x %.2f..%.2f z %.2f..%.2f"), B.MinX, B.MaxX, B.MinZ, B.MaxZ)),
					Least < 1.1 ? TEXT("; TOO TIGHT (the 4.4 m roll-up door itself leaves 1.15 m a side)") : TEXT(""));
			}
		}
		Route = &GarageOut;
	}
	if (!Route || !Route->Num()) { In.Throttle = D.Speed > 0.2 ? -0.6 : 0; return In; }
	const TArray<FVector>& R = *Route;
	int32 K = 0;
	double Best = TNumericLimits<double>::Max();
	for (int32 i = 0; i < R.Num(); ++i) { const double Dd = FVector::DistSquared(R[i], D.Pos); if (Dd < Best) { Best = Dd; K = i; } }
	const double Sp = FMath::Abs(D.Speed), Look = FMath::Clamp(3.5 + Sp * 0.7, 4.0, 16.0);
	int32 J = K;
	while (J < R.Num() - 1 && FVector::Dist(R[J], D.Pos) < Look) J++;
	const FVector& Tg = R[J];
	double Err = FMath::Atan2(-(Tg.X - D.Pos.X), -(Tg.Z - D.Pos.Z)) - D.Heading;
	Err = FMath::Atan2(FMath::Sin(Err), FMath::Cos(Err));
	FAuto& A = Auto;
	// ---------- stuck against something: back off a little, then on ----------
	if (A.Back > 0)
	{
		A.Back -= Dt;
		if (!D.Reversing()) { In.Throttle = -1; return In; }
		In.Steer = Err > 0 ? 0.6 : -0.6; In.Throttle = Sp < 1.2 ? -0.6 : 0;
		return In;
	}
	// ---------- turning round ----------
	if (FMath::Abs(Err) > 0.9 || A.bRev)
	{
		const double Want = A.bRev ? -1 : 1;
		const bool bMoving = D.Reversing() == A.bRev && Sp > 0.25;
		A.Stall = bMoving ? 0 : A.Stall + Dt;
		if (A.bRev && (FMath::Abs(Err) < 0.6 || A.Stall > 1.2)) { A.bRev = false; A.Stall = 0; }
		else if (!A.bRev && A.Stall > 1.2 && FMath::Abs(Err) > 0.9) { A.bRev = true; A.Stall = 0; }
		const double Lock = Err > 0 ? 1 : -1;
		if (A.bRev) { In.Steer = Lock; In.Throttle = D.Reversing() ? (Sp < 1.8 ? -0.7 : 0) : -1; return In; }
		if (D.Reversing()) { In.Steer = -Lock; In.Throttle = 1; return In; }
		In.Steer = -Lock; In.Throttle = FMath::Clamp((2 * Want - D.Speed) * 0.6, -1.0, 0.7);
		return In;
	}
	A.Stall = 0;
	if (D.Reversing()) { In.Throttle = 1; return In; }
	// ---------- along the way: the speed each bend ahead allows, braked to in time ----------
	double V = FMath::Min(Autopilot.Get(15), D.Surface.Top * 0.7);
	double Dist = FVector::Dist(R[K], D.Pos);
	for (int32 i = K; i < R.Num() - 2 && Dist < 90; ++i)
	{
		const FVector& P0 = R[i];
		const FVector& P1 = R[i + 1];
		const FVector& P2 = R[i + 2];
		const double H1 = FMath::Atan2(P1.X - P0.X, P1.Z - P0.Z), H2 = FMath::Atan2(P2.X - P1.X, P2.Z - P1.Z);
		const double Bend = FMath::Abs(FMath::Atan2(FMath::Sin(H2 - H1), FMath::Cos(H2 - H1)));
		const double Curv = Bend / FMath::Max((FVector::Dist(P1, P0) + FVector::Dist(P2, P1)) / 2, 0.5);
		const double Vb = FMath::Sqrt(2.2 / FMath::Max(Curv, 1e-4));       // about 2.2 m/s² sideways
		V = FMath::Min(V, FMath::Sqrt(Vb * Vb + 2 * 2.5 * Dist));          // braking at 2.5 m/s²
		Dist += FVector::Dist(P1, P0);
	}
	const double End = Next == TEXT("park") ? FVector::Dist(R.Last(), D.Pos) : TNumericLimits<double>::Max();
	const double StopDistance = Visitor ? .12 : 2.2;
	V = FMath::Min(V, FMath::Max(0.0, (End - StopDistance) * 0.6)) * FMath::Clamp(1.15 - FMath::Abs(Err) * 1.4, 0.3, 1.0);
	if (End < StopDistance) V = 0;
	// wanting to go but not going (a post, a kerb): back off for a moment
	A.Stuck = V > 0.8 && Sp < 0.15 ? A.Stuck + Dt : 0;
	if (A.Stuck > 1.5) { A.Stuck = 0; A.Back = 1.4; }
	// pure pursuit: the curvature that reaches the aim point, turned into the wheel the truck has
	// at this speed on this ground (the same lock as the physics, Drive.ts)
	const double Kappa = 2 * FMath::Sin(Err) / Look;
	In.Steer = D.SteerFor(-Kappa);
	In.Throttle = FMath::Clamp((V - D.Speed) * 0.5, -1.0, 1.0);
	return In;
}

void US47World::StartEngine()
{
	if (!M || !M->Audio) return;
	if (!Engine) Engine = MakeUnique<FS47EngineSound>(M->Audio.Get());
	// the keys, left in it, jingle as it is turned (the start's recording is quiet at its head)
	if (!Engine->On()) { FS47Sound S; S.Gain = 0.6f; M->Audio->Sfx(M->Audio->Or(TEXT("keys")), S); }
	Engine->Start();
}

void US47World::StopDriving()
{
	EndIdle();
	const FString Id = Leg;
	FLegRec* L = Id.IsEmpty() ? nullptr : Legs.Find(Id);
	Trouble.Reset(L ? L->Truck : nullptr, L ? L->Drive.Get() : nullptr);
	bDriving = false;
	OldControl.Reset();
	if (Engine) Engine->Stop();
	if (L) { L->Truck->SetDriving(false); L->Truck->SetHeadlights(false); }
	if (Trip)
	{
		for (const FHome& H : TrucksHome) { H.T->SetPose(FVector(H.X, H.Y, H.Z), FVector(H.P, H.H, H.R)); H.T->SetDriving(false); }
		TruckAt = Trip->Home;
	}
	Leg.Reset(); Trip.Reset(); Autopilot.Reset();
	for (const TCHAR* P : TRUCKS) ParkAt(P);
	SetGround(TruckAt);
	Free.Reset(); FreeBack.Reset();
}

TOptional<double> US47World::TripSecs() const
{
	if (!bDriving || !Trip || Trip->bFree) return {};
	return Trip->Secs;
}

double US47World::DrivingSpeed() const
{
	const FLegRec* L = bDriving && !Leg.IsEmpty() ? Legs.Find(Leg) : nullptr;
	return L ? L->Drive->Speed : 0;
}

S47J::FObj US47World::TruckSave() const
{
	const FString At = Trip ? Trip->Home : TruckAt;
	const FS47Truck* T = At.IsEmpty() ? nullptr : TruckOf(At);
	if (At.IsEmpty() || !T) return nullptr;
	const FHome* Home = Trip ? TrucksHome.FindByPredicate([T](const FHome& H) { return H.T == T; }) : nullptr;
	S47J::FObj Pose = S47J::New();
	S47J::Set(Pose, TEXT("at"), At);
	S47J::Set(Pose, TEXT("x"), Home ? Home->X : T->Position.X);
	S47J::Set(Pose, TEXT("y"), Home ? Home->Y : T->Position.Y);
	S47J::Set(Pose, TEXT("z"), Home ? Home->Z : T->Position.Z);
	S47J::Set(Pose, TEXT("h"), Home ? Home->H : T->Rotation.Y);
	S47J::Set(Pose, TEXT("p"), Home ? Home->P : T->Rotation.X);
	S47J::Set(Pose, TEXT("r"), Home ? Home->R : T->Rotation.Z);
	S47J::FObj O = S47J::New();
	S47J::Set(O, TEXT("at"), At);
	S47J::Set(O, TEXT("area"), AreaOf(At));
	S47J::Set(O, TEXT("pose"), Pose);
	return O;
}

void US47World::PlaceTruck(const FString& At, const S47J::FObj& Pose)
{
	EnsureLegs();
	StopDriving();
	TruckAt = At;
	auto Put = [this](FS47Truck* T, double X, double Z, double H, double Y)
	{
		if (!T) return;
		// Canonical lots are level. The commute's last suspension pitch/roll belongs
		// to that road pose, not to SARO 07 waiting on its original concrete pad.
		T->SetParkPose(FVector(X, Y, Z), H);
		T->SetPersonalVehicle(bCommuteVehicle && (T == SaroTruckP.Get() || T == TruckP.Get() || T == ParkedP.Get()));
	};
	// YARD.truck: on its pad by the service yard
	const S47Geo::FAt& MA = S47Geo::MOTEL_AT();
	// on the motel's lot, nosed in towards the office
	if (At == TEXT("motel")) Put(SaroTruckP.Get(), -35.3 + MA.X, 9.5 + MA.Z, UE_DOUBLE_PI / 2, MA.Y);
	else Put(SaroTruckP.Get(), 8.9, 8.0, UE_DOUBLE_PI, 0);
	// the station's truck anchor (Station01 anchors.truck: STATION_TRUCK at its origin)
	Put(ParkedP.Get(), S47Geo::STATION_TRUCK.X + STATION_ORIGIN.X, S47Geo::STATION_TRUCK.Z + STATION_ORIGIN.Z, S47Geo::STATION_TRUCK.Heading, 0);
	// at the diner it is the road's truck that stands on the lot (Diner anchors.truckPark)
	const FVector DO = DINER_ORIGIN();
	if (At == TEXT("diner")) Put(TruckP.Get(), DO.X + 9, DO.Z + 6, 0, DO.Y);
	// a save from 18 October 2026 on knows the very spot: only for the place it is at, and only
	// within reach of that place (the areas lie kilometres apart), or it goes on the place as before
	FS47Truck* T = TruckOf(At);
	auto Ok = [&Pose](const TCHAR* K) { double V = 0; return Pose.IsValid() && Pose->TryGetNumberField(K, V) && FMath::IsFinite(V); };
	if (T && Pose.IsValid() && S47J::Str(Pose, TEXT("at")) == At && Ok(TEXT("x")) && Ok(TEXT("y")) && Ok(TEXT("z")) && Ok(TEXT("h"))
		// (Freeform's open land reaches past that from the diner: 5.6 km to the rim's far corner, and still less than to the next area)
		&& FMath::Sqrt(FMath::Square(S47J::Num(Pose, TEXT("x")) - T->Position.X) + FMath::Square(S47J::Num(Pose, TEXT("z")) - T->Position.Z)) < (At == TEXT("diner") && M && M->IsFreeform() && !S47OpenLand::Off() ? 6000 : 2600))
	{
		T->SetPose(FVector(S47J::Num(Pose, TEXT("x")), S47J::Num(Pose, TEXT("y")), S47J::Num(Pose, TEXT("z"))),
			FVector(Ok(TEXT("p")) ? S47J::Num(Pose, TEXT("p")) : 0, S47J::Num(Pose, TEXT("h")), Ok(TEXT("r")) ? S47J::Num(Pose, TEXT("r")) : 0));
		// Repair old opening saves: the flat original pad cannot inherit ramp tilt.
		if (At == TEXT("saro") && T->Position.Equals(FVector(8.9, 0, 8), 0.01))
			T->SetParkPose(T->Position, T->Rotation.Y);
	}
	for (const TCHAR* P : TRUCKS) ParkAt(P);
	// TOW-SHOW-20261109 (Tom: towed home to SARO, the truck was not there, only its "Drive" in the air): the county tow entered SARO's
	// area while the truck still stood on the road and only then put it on its pad, and the trucks were shown only on entering.
	ShowTrucks();
	// (a save made on foot by the truck left somewhere with no walk of its own: the ground round it again)
	SetGround(At);
}

void US47World::ShowTrucks()
{
	if (!SaroTruckP || !TruckP || !ParkedP || !OldTruckP) return;
	auto Here = [this](const TCHAR* Id) { return Area == Id && (TruckAt == Id || Leg == Id); };
	// (on the motel's lot it is SARO's truck too, in SARO's area)
	SaroTruckP->Group.SetVisible(Here(TEXT("saro")) || (Area == TEXT("saro") && TruckAt == TEXT("motel")));
	const bool bOnRoad = Area == TEXT("road") || Area == TEXT("diner");
	TruckP->Group.SetVisible(bOnRoad && (Leg == TEXT("road") || TruckAt == TEXT("diner")));
	ParkedP->Group.SetVisible(Here(TEXT("station01")));
	OldTruckP->Group.SetVisible(Area == TEXT("roswell"));
	if (bCommuteVehicle) { SaroTruckP->Group.SetVisible(false); TruckP->Group.SetVisible(false); ParkedP->Group.SetVisible(false); }
}

S47J::FObj US47World::OdoSave() const
{
	S47J::FObj O = S47J::New();
	S47J::Set(O, TEXT("m"), double(FMath::RoundToDouble(OdoM)));
	S47J::Set(O, TEXT("x"), FMath::RoundToDouble(OdoX * 1000) / 1000);
	if (OdoAtSaro) S47J::Set(O, TEXT("s"), FMath::RoundToDouble(*OdoAtSaro * 1000) / 1000);
	return O;
}

void US47World::OdoRestore(const S47J::FObj& O)
{
	auto N = [&O](const TCHAR* K) { double V = 0; return O.IsValid() && O->TryGetNumberField(K, V) && FMath::IsFinite(V) && V >= 0 ? V : 0.0; };
	OdoM = N(TEXT("m")); OdoX = N(TEXT("x"));
	double S = 0;
	if (O.IsValid() && O->TryGetNumberField(TEXT("s"), S) && FMath::IsFinite(S)) OdoAtSaro = S; else OdoAtSaro.Reset();
	EnsureLegs();
	for (FS47Truck* T : { SaroTruckP.Get(), TruckP.Get(), ParkedP.Get(), OldTruckP.Get() }) if (T) T->SetOdometer(Odometer());
}

bool US47World::Indoors(const FVector& P) const
{
	if (!M || !M->Web) return false;
	if (Area == TEXT("room6")) return P.Z < -8000.0 + 3.0;  // ROOM6_ORIGIN.z + 3: in the room, not on the walk outside
	if (Area == TEXT("diner"))
	{
		for (const FS47Rect& Z : M->Web->Zones())
		{
			if ((Z.Id == TEXT("inside") || Z.Id == TEXT("phone")) && P.X >= Z.MinX && P.X <= Z.MaxX && P.Z >= Z.MinZ && P.Z <= Z.MaxZ) return true;
		}
		return false;
	}
	if (Area != TEXT("station01")) return false;
	return M->Web->Rect(TEXT("world.site.hutBounds")).Contains(P);
}

bool US47World::MoveDriven(double X, double Z, double Heading)
{
	// World.moveDriven
	FLegRec* L = Leg.IsEmpty() ? nullptr : Legs.Find(Leg);
	if (!bDriving || !L || !Trip) return false;
	L->Drive->Place(FVector(X, 0, Z), Heading);
	L->Drive->bEngine = false;
	if (Engine) Engine->Still();
	const FS47Truck& G = *L->Truck;
	for (FHome& H : TrucksHome) if (H.T == L->Truck) { H.X = G.Position.X; H.Y = G.Position.Y; H.Z = G.Position.Z; H.H = G.Rotation.Y; H.P = G.Rotation.X; H.R = G.Rotation.Z; }
	const FString Place = PlaceOfLeg(Leg);
	if (!Place.IsEmpty()) Trip->Home = Place;
	Trip->StartPos = G.Position; Trip->bLeft = true;
	if (const TOptional<FVector> V = DoorSpot(G, Leg)) this->Place(V->X, V->Z, Heading);
	return true;
}

bool US47World::MoveParked(double X, double Z, double Heading, double Y)
{
	// World.moveParked
	FS47Truck* T = SaroTruckP.Get();
	if (bDriving || !T || (TruckAt != TEXT("saro") && TruckAt != TEXT("motel"))) return false;
	T->SetPose(FVector(X, Y, Z), FVector(0, Heading, 0));
	TruckAt = TEXT("saro");
	ParkAt(TEXT("saro"));
	SetGround(TruckAt);
	return true;
}

void US47World::AddMiles(double Miles)
{
	OdoX += Miles;
	if (FS47Truck* T = TruckHere()) T->SetOdometer(Odometer());
}

// ---------- free drive (the developer menu): the truck on a road, any time, no story ----------

void US47World::FreeDrive(const FString& Which)
{
	if (bBusy || !M || !M->Player) return;
	EnsureLegs();
	const FFreeBack Back = FreeBack ? *FreeBack : FFreeBack{ Area, M->Player->Pos.X, M->Player->Pos.Z, M->Player->Yaw, M->Player->Pitch };
	if (bDriving) StopDriving();
	FreeBack = Back;
	const bool bRoad = Which == TEXT("road");
	FS47TripOpts O;
	if (bRoad && Road) { O.AtPos = Road->Start.Pos; O.AtHeading = Road->Start.Heading; }
	else if (FS47OldRoad* R = OldRoad()) { O.AtPos = R->Start.Pos; O.AtHeading = R->Start.Heading; R->bHitBack = false; }
	O.bFree = true;
	O.Legs = bRoad ? TArray<FString>{ TEXT("saro"), TEXT("road"), TEXT("station01") } : TArray<FString>{ TEXT("roswell") };
	O.OnStart = [this, Which, Back]
	{
		Free = Which == TEXT("road") ? Which : FString(TEXT("oldroad")); FreeBack = Back;
		Toast(TEXT("Free drive. The developer menu takes you back."), 3.5f);
	};
	StartTrip(bRoad ? FString(TEXT("road")) : FString(TEXT("roswell")), FString(), O);
}

// ---------- in the cab ----------

bool US47World::RadioAimed() const
{
	// main.ts radioAimed: a ray from the view's centre to the radio's faceplate, 1.6 m at most
	const FS47Truck* T = bDriving ? TruckHere() : nullptr;
	if (!T || !bHaveView) return false;
	const FQuat Q = S47Three::Euler(LastView.Pitch, LastView.Yaw, LastView.Roll, TEXT("YXZ"));
	return T->RadioHit(LastView.Eye, Q.RotateVector(FVector(0, 0, -1)), 1.6);
}

bool US47World::IgnitionAimed() const
{
	// CAB-CLICK-20261117 (Tom, d98: «tenningen må også kunne brukes med museklikk»): as RadioAimed, on the key
	// (review 17 Nov: not while the cab holds the player at the wheel, keeps him in it, or chapter six has the truck)
	if (OldControl || (CabStay && CabStay()) || (CabHeld && CabHeld())) return false;
	const FS47Truck* T = bDriving ? TruckHere() : nullptr;
	if (!T || !bHaveView) return false;
	const FQuat Q = S47Three::Euler(LastView.Pitch, LastView.Yaw, LastView.Roll, TEXT("YXZ"));
	return T->IgnitionHit(LastView.Eye, Q.RotateVector(FVector(0, 0, -1)), 1.6);
}

bool US47World::CbAimed() const
{
	const FS47Truck* T = bDriving ? TruckHere() : nullptr;
	if (!T || !bHaveView || !T->HasCbSet()) return false;
	const FQuat Q = S47Three::Euler(LastView.Pitch, LastView.Yaw, LastView.Roll, TEXT("YXZ"));
	return T->CbHit(LastView.Eye, Q.RotateVector(FVector(0, 0, -1)), 1.6);
}

bool US47World::CabAimReady() const
{
	if (!M || !bDriving || (M->Story && M->Story->IsCinematic())) return false;
	if (Trouble.WantsKey() && !(CabHeld && CabHeld())) return false; // (the prompt's bKey: Use turns the key wherever one looks)
	return (OnRadio && RadioAimed()) || IgnitionAimed() || CbAimed();
}

bool US47World::EngineOn() const
{
	const FLegRec* L = Leg.IsEmpty() ? nullptr : Legs.Find(Leg);
	return L && L->Drive && L->Drive->bEngine;
}

bool US47World::CabUse()
{
	// main.ts useCurrent, in the truck: Use turns the key when the engine has died and waits for
	// it, uses the radio when it is looked at, or gets out where the truck stands when it is stopped
	if (!M || !bDriving || M->ModalOpen() || (M->Story && M->Story->IsCinematic())) return false;
	if (OnCabUse && OnCabUse()) return true;
	if (S47DreadArray::DeadKey(M)) return true; // DREAD-ARRAY-20261202: the truck pulse holds the key: a dead click, not out of the cab
	if (Trouble.TurnKey()) return true;
	// TRUCK-SWITCHES-20261118: a click on the faceplate turns the radio on or off (R still steps the dial)
	if (OnRadio && RadioAimed()) { if (OnRadioPower) OnRadioPower(); else OnRadio(); return true; }
	// CAB-CLICK-20261117: a click (or Use) on the key turns it, as the ignition key does
	if (IgnitionAimed()) return CabIgnition();
	// CB-IN-CAB-20261117 / TRUCK-SWITCHES-20261118: the CB set under the dash, on 19: a click turns it on or off
	if (CbAimed()) return CabCb();
	// (not out in the middle of the truck's count on B, nor by Use in its warning on B: main.ts useCurrent)
	if (CabStay && CabStay()) return true;
	CabGetOut();
	return true;
}

bool US47World::CabCb()
{
	if (!M || !bDriving || M->ModalOpen() || (M->Story && M->Story->IsCinematic())) return false;
	bCbOn = !bCbOn;
	// a call on the set goes with it; its caller tries again later (CbAtHand is false while it is off)
	if (!bCbOn && M->CB.IsValid() && M->CB->bBusy) M->CB->Stop();
	FS47FieldRadio::CbSwitchSound(M, bCbOn);
	if (FS47Truck* T = TruckHere()) T->SetCbLit(bCbOn);
	Toast(bCbOn ? TEXT("The CB on: channel 19, squelch up. Anyone calling the truck comes in here.") : TEXT("The CB off. Nobody on 19 gets through until it is on again."), 2.5f);
	UE_LOG(LogS47World, Display, TEXT("S47: CB switched %s"), bCbOn ? TEXT("on") : TEXT("off"));
	return true;
}

bool US47World::CabGetOut()
{
	bLeaveRunning = true;
	const bool bOut = GetOutHere();
	bLeaveRunning = false;
	if (bOut && bIdleOut && FirstTime(TEXT("idle")))
		Toast(FString::Printf(TEXT("You leave the engine running: it idles, headlights on, using a little fuel, heard and seen a long way off. %s in the cab turns the key."), *S47Keys::Said(TEXT("ignition"))), 6.f);
	return bOut;
}

double US47World::IdleBeam() const { return bIdleOut && IdleTruck ? IdleTruck->Beam() : 0; }

bool US47World::CabIgnition()
{
	if (!M || !bDriving || M->ModalOpen() || (M->Story && M->Story->IsCinematic())) return false;
	if (S47DreadArray::DeadKey(M)) return true; // DREAD-ARRAY-20261202: the truck pulse holds the key: it does not start the engine
	if (Trouble.TurnKey()) return true;
	FLegRec* L = Leg.IsEmpty() ? nullptr : Legs.Find(Leg);
	if (!L || bBusy) return false;
	if (FMath::Abs(L->Drive->Speed) > 0.6) { Toast(TEXT("Stop first."), 2.f); return true; }
	if (L->Drive->bEngine)
	{
		L->Drive->bEngine = false;
		if (Engine) Engine->Stop();
		L->Truck->SetHeadlights(false); L->Truck->SetDashLevel(0.05);
		UE_LOG(LogS47World, Display, TEXT("S47: ignition off"));
		return true;
	}
	if (M->IsFreeform() && M->Freeform && M->Freeform->Field && !M->Freeform->Field->HasVehicleFuel())
	{
		if (Engine) Engine->Crank(1.0);
		Toast(TEXT("It turns over and will not catch: the tank is empty."), 3.f);
		return true;
	}
	L->Drive->bEngine = true;
	LightsOn(*L->Truck);
	StartEngine();
	UE_LOG(LogS47World, Display, TEXT("S47: ignition on"));
	return true;
}

void US47World::EndIdle(bool bDied)
{
	if (!bIdleOut) return;
	bIdleOut = false;
	if (IdleTruck) IdleTruck->SetHeadlights(false);
	IdleTruck = nullptr;
	if (Engine) { if (bDied) Engine->Stall(); else Engine->Stop(); Engine->Far(1); }
	UE_LOG(LogS47World, Display, TEXT("S47: the idling truck %s"), bDied ? TEXT("ran dry and died") : TEXT("is switched off"));
}

void US47World::IdleStep()
{
	if (!bIdleOut || bDriving || !Engine || !IdleTruck || !M || !M->Player) return;
	// heard from where the player is: full by the door, gone some sixty metres off or in another area
	const FVector P = M->Player->Pos, T = IdleTruck->Position;
	const double D = FMath::Sqrt(FMath::Square(P.X - T.X) + FMath::Square(P.Z - T.Z));
	const double K = Area == IdleArea ? FMath::Clamp(1 - (D - 3) / 55, 0.0, 1.0) : 0;
	Engine->Far(0.8 * K * K);
}

bool US47World::CabRadio()
{
	// main.ts turnRadio: on, then the next station along the dial, and after the last, off
	if (!M || !bDriving || M->ModalOpen() || (M->Story && M->Story->IsCinematic())) return false;
	if (!TruckHere()) { Toast(TEXT("The radio stays on the Roswell station."), 2.5f); return true; }
	if (OnRadio) OnRadio();
	else
	{
		static bool bTold = false;
		if (!bTold) { bTold = true; UE_LOG(LogS47World, Display, TEXT("S47: the truck's radio is not ported yet")); }
	}
	return true;
}

// ---------- per frame ----------

void US47World::Update(double Dt, double T) { (void)Dt; (void)T; VehicleChoices(); WalkOver(); }

// ---------- Freeform's open land, on foot: over a line between two areas as the truck goes over (TripStep) ----------

void US47World::WalkOver()
{
	if (M && M->Web && M->IsFreeform() && S47CountyMap::IsCountyE(M->Web->GetWorld())) return;
	if (!S47OpenLand::Live() || bDriving || bBusy || Trip || !bLegsMade || !M || !M->Player || !M->Web || M->ModalOpen()) return;
	if (M->Story && M->Story->IsCinematic()) return;
	if (Area != TEXT("saro") && Area != TEXT("diner") && Area != TEXT("station01")) return;
	AS47Walker* P = M->Player;
	if (!P->IsActive()) return;
	const FString From = Area == TEXT("diner") ? FString(TEXT("road")) : Area;
	double Rx = 0, Rz = 0;
	if (!S47OpenLand::RoadOf(From, P->Pos.X, P->Pos.Z, Rx, Rz)) return;
	// Nobody walks past the rim. Numbers out there mean the walker and the area do not belong together: moving it would add up frame by frame.
	if (Rx < S47OpenLand::RimX0 - 200 || Rx > S47OpenLand::RimX1 + 200 || Rz < S47OpenLand::RimZ0 - 200 || Rz > S47OpenLand::RimZ1 + 200) return;
	const FString To = S47OpenLand::LegFor(From, Rx, Rz);
	if (To == From || !Legs.Contains(To)) return;
	const FVector Across = S47OpenLand::FromRoad(To, Rx, Rz);
	P->Pos.X = Across.X; P->Pos.Z = Across.Z; P->MoveFrom = P->Pos;
	P->Yaw = S47OpenLand::Turned(From, To, P->Yaw);
	BringTruckOver(To);
	Enter(To == TEXT("road") ? FString(TEXT("diner")) : To);
	// Both areas draw their own land under the eye: on the new floor at once, not risen to it, or the eye is in the ground for a moment.
	P->SettleOnFloor();
	SetGround(TruckAt);
	UE_LOG(LogS47World, Display, TEXT("S47: on foot from %s to %s at road %.1f %.1f, floor %.3f"), *From, *To, Rx, Rz, P->FloorY);
}

// Each area has its own copy of the truck. Left somewhere and walked away from, it is seen from the next area as well: the same spot, on that area's ground.
void US47World::BringTruckOver(const FString& ToLeg)
{
	if (TruckAt.IsEmpty() || bCommuteVehicle) return;
	const FString FromLeg = S47Legs::LegOf(TruckAt);
	if (FromLeg == ToLeg) return;
	const FLegRec* FromRec = Legs.Find(FromLeg), * ToRec = Legs.Find(ToLeg);
	const FString NewAt = PlaceOfLeg(ToLeg);
	FS47Truck* A = TruckOf(TruckAt), * B = TruckOf(NewAt);
	double Rx = 0, Rz = 0;
	if (!FromRec || !ToRec || !A || !B || NewAt.IsEmpty() || !S47OpenLand::RoadOf(FromLeg, A->Position.X, A->Position.Z, Rx, Rz)) return;
	const FVector Pos = S47OpenLand::FromRoad(ToLeg, Rx, Rz);
	const double Y = A->Position.Y - FromRec->Area->Height(A->Position.X, A->Position.Z) + ToRec->Area->Height(Pos.X, Pos.Z);
	B->CopyCab(*A);
	B->SetPose(FVector(Pos.X, Y, Pos.Z), FVector(A->Rotation.X, S47OpenLand::Turned(FromLeg, ToLeg, A->Rotation.Y), A->Rotation.Z));
	TruckAt = NewAt;
	for (const TCHAR* Id : TRUCKS) ParkAt(Id);
	if (bPersonalTransport) PersonalVehicle = TruckSave();
	else if (PersonalVehicle) ServiceVehicle = TruckSave();
}

IS47DriveArea* US47World::LegArea(const FString& Id) const
{
	const FLegRec* L = Legs.Find(Id);
	return L ? L->Area.Get() : nullptr;
}

const TArray<FS47Box2>* US47World::LandOut(const FString& InArea) const
{
	const FLand* L = Lands.Find(InArea);
	return L ? &L->Out : nullptr;
}

// What OnLand would say no to here, by name, for the probe of how far one gets (S47ReliefProbe).
FString US47World::WhyNotLand(double X, double Z)
{
	if (!M || !M->Player || !bLegsMade) return TEXT("no game");
	if (Lands.IsEmpty()) MakeLands();
	const FLand* L = Lands.Find(Area);
	if (!L || !L->In) return TEXT("no land in this area");
	const double R = M->Player->Radius, K = R + LAND_KEEP;
	double Rx = 0, Rz = 0;
	S47OpenLand::RoadOf(Area, X, Z, Rx, Rz);
	if (S47OpenLand::Live() && !S47OpenLand::InRim(Rx, Rz, R)) return TEXT("the rim's fence");
	for (const FVector2D& D : { FVector2D(0, 0), FVector2D(-R, -R), FVector2D(R, -R), FVector2D(-R, R), FVector2D(R, R) })
		if (!L->In(X + D.X, Z + D.Y)) return TEXT("the area's land ends (MakeLands In)");
	if (Area == TEXT("diner") && S47Relief::HillStops(Rx, Rz, R)) return TEXT("hill (HillStops)");
	for (const FS47Box2& B : L->Out) if (X > B.MinX - K && X < B.MaxX + K && Z > B.MinZ - K && Z < B.MaxZ + K) return FString::Printf(TEXT("out of bounds box %.1f..%.1f, %.1f..%.1f (MakeLands Out)"), B.MinX, B.MaxX, B.MinZ, B.MaxZ);
	if (L->Closed && L->Closed(X, Z)) return TEXT("the barricades");
	if (const FLegRec* G = Legs.Find(L->Leg))
	{
		for (const FS47Obstacle& O : G->Area->Obstacles)
		{
			if (!O.bCircle && Area == TEXT("saro") && S47OpenLand::TruckRampSide(O.MinX, O.MaxX, O.MinZ, O.MaxZ)) continue; // (as OnLand)
			if (O.bCircle ? FMath::Square(X - O.X) + FMath::Square(Z - O.Z) < FMath::Square(O.R + R) : X > O.MinX - R && X < O.MaxX + R && Z > O.MinZ - R && Z < O.MaxZ + R)
				return O.bCircle ? FString::Printf(TEXT("post or rock r %.2f at %.1f %.1f"), O.R, O.X, O.Z) : FString::Printf(TEXT("obstacle box %.1f..%.1f, %.1f..%.1f"), O.MinX, O.MaxX, O.MinZ, O.MaxZ);
		}
	}
	for (const FS47Rect& C : M->Web->Colliders())
		if (C.bEnabled && C.Id != TEXT("truck") && C.Id != TEXT("personalCar") && X > C.MinX - R && X < C.MaxX + R && Z > C.MinZ - R && Z < C.MaxZ + R)
			return FString::Printf(TEXT("collider %s %.1f..%.1f, %.1f..%.1f"), *C.Id, C.MinX, C.MaxX, C.MinZ, C.MaxZ);
	if (!GroundUnder(Area, *L, X, Z)) return TEXT("no ground under it (GroundUnder)");
	return TEXT("nothing says no here");
}

bool US47World::Frame(double Dt, const FVector2D& Move, const FVector2D& LookIn, FS47View& Out)
{
	if (!M || !bLegsMade) return false;
	if (Engine) Engine->Tick();
	IdleStep();
	const bool bModal = M->ModalOpen();
	// Tom 12 Nov (d60): the key was there (S47Keys "ignition") but nothing in the cab said so. Stopped in the truck for a moment, the
	// cab says once per stop (the first few stops of a session) which key gets out and which turns the engine off or on.
	if (bDriving && !bModal && !bBusy && !(M->Story && M->Story->IsCinematic()))
	{
		const FLegRec* KeyLeg = Leg.IsEmpty() ? nullptr : Legs.Find(Leg);
		// (SLOPE-STOP-20261123: dug in at a bank with the wheels spinning it is still being driven, not stopped)
		const double Spd = KeyLeg && KeyLeg->Drive ? (KeyLeg->Drive->Spin() > .3 ? 99. : FMath::Abs(KeyLeg->Drive->Speed)) : 99.;
		// PLAYLOG-20261124 (s47.ui.StopHintOnce): said again only once the truck has really moved on from where it was said (three
		// times in 22 s parked at the garage in Tom's play: a frame of spinning wheels read as driving off)
		const FVector HintPos = KeyLeg && KeyLeg->Drive ? KeyLeg->Drive->Pos : StopHintAt;
		if (Spd > 2.) { StoppedFor = 0; if (S47PlaylogFix::StopHintRearm(S47PlaylogFix::StopHintOnce(), FMath::Sqrt(FMath::Square(HintPos.X - StopHintAt.X) + FMath::Square(HintPos.Z - StopHintAt.Z)), FPlatformTime::Seconds() - StopHintClock)) bStopHintSaid = false; }
		else if (Spd < .3 && !bStopHintSaid && StopHints < 4 && (StoppedFor += Dt) > 1.5)
		{
			bStopHintSaid = true; ++StopHints; StopHintAt = HintPos; StopHintClock = FPlatformTime::Seconds();
			Toast(FString::Printf(TEXT("Stopped. %s: get out. %s: turn the key, engine %s."), *S47Keys::Said(TEXT("use")), *S47Keys::Said(TEXT("ignition")),
				KeyLeg && KeyLeg->Drive && KeyLeg->Drive->bEngine ? TEXT("off") : TEXT("on")), 4.f);
		}
	}
	else StoppedFor = 0;
	// World.update: the road's cattle guard under the truck driven there (before the step, as there)
	if (!bModal && (Area == TEXT("road") || Area == TEXT("diner")) && Road)
	{
		if (const FLegRec* R = Legs.Find(TEXT("road"))) Road->Update(Dt, M->T, R->Drive->Pos);
	}
	// drivingStep: the truck being driven, by the keys, by chapter six, by the autopilot or by a test
	const FString Id = Leg;
	FLegRec* L = !Id.IsEmpty() && Id == Area ? Legs.Find(Id) : nullptr;
	if (!L) return false;
	// (main.ts: nothing is stepped while a panel is open; the view stays where it was)
	if (bModal) { if (bHaveView) Out = LastView; return bHaveView && (bDriving || (OldControl && OldControl->Camera)); }
	const FOldControl* C = Id == TEXT("roswell") && OldControl ? OldControl.GetPtrOrNull() : nullptr;
	bool bCamera = false;
	if (C && C->Camera) { C->Camera(Dt, Out); bCamera = true; }
	else if (bDriving)
	{
		// main.ts: steer = move.x, throttle = -move.z
		FS47DriveIn In;
		// Xbox uses proportional triggers for throttle/brake; left-stick forward never accelerates.
		In.Steer = FMath::Clamp(Move.X, -1., 1.);
		In.Throttle = FMath::Clamp(-Move.Y, -1., 1.);
		if (C && C->Input) In = C->Input(Dt);
		else if (Autopilot) In = AutoInput(Dt);
		else if (TestInput) In = TestInput();
		// the fuller handling only for the player's own hands on the wheel (not in Drive.ts; the
		// autopilot, tests and chapter input drive as the web version does)
		const bool bOwnHands = !(C && C->Input) && !Autopilot && !TestInput;
		L->Drive->bHandling = bOwnHands && S47Drive::HandlingOn();
		// SLOPE-STOP-20261123 (s47.drive.SlopeFeel 1): with it, a bank too steep to climb bogs the truck down instead of stopping it dead
		L->Drive->bSlopeFeel = L->Drive->bHandling && S47Drive::SlopeFeelTruck();
		// a stick: finer near the centre, full lock at the end (keys give -1, 0 or 1 and are unchanged)
		if (L->Drive->bHandling && S47Gamepad::UsingGamepad()) In.Steer = FMath::Sign(In.Steer) * (0.4 * FMath::Abs(In.Steer) + 0.6 * FMath::Square(In.Steer));
		L->Drive->bCameraMotion = !M->Player || M->Player->bHeadMotion;
		L->Drive->Update(Dt, In, LookIn);
		TripStep(Dt);
	}
	FLegRec* N = (!Leg.IsEmpty() ? Legs.Find(Leg) : nullptr);
	if (!N) N = L;
	FS47DriveController& D = *N->Drive;
	// trouble with the truck, on the story's trips and the player's own (not chapter six's road)
	if (bDriving && Trip && Id != TEXT("roswell")) Trouble.Step(Dt, D, *N->Truck, Engine.Get(), !bCommuteVehicle && TroubleOk ? TroubleOk() : false);
	// (SLOPE-STOP-20261123: wheels spinning on a bank scrabble at the tread's speed; with nothing spinning, as before)
	if (Engine) { Engine->Set(D.Rpm, D.Load); Engine->Tyres(D.Surface.Kind, D.WheelSpeed(), FMath::Max(D.Slip(), D.Spin())); }
	// the odometer turns with the miles driven (not on a free drive)
	if (bDriving && !bCommuteVehicle && !(Trip && Trip->bFree) && Free.IsEmpty()) OdoM += FMath::Abs(D.Speed) * Dt;
	DashT -= Dt;
	if (DashT <= 0)
	{
		DashT = 0.1;
		// (GEAR-FLICKER-20261108: close to something the dash clock jumps with the watch)
		const FString DashSays = M->Story && !bCommuteVehicle ? FS47Happenings::DashClock(M, M->Story->ClockText(false)) : FString();
		N->Truck->SetDash(D.Mph, D.Rpm, M->IsFreeform() && M->Gear.IsValid() ? M->Gear->ClockSays(DashSays, false) : DashSays, M->IsFreeform() && M->Freeform && M->Freeform->Field ? M->Freeform->Field->VehicleFuel()/M->Freeform->Field->TankCap() : Id == TEXT("roswell") ? 0.55 : 0.62);
		// (M2: the temperature needle reads the radiator, FS47TruckCare)
		if (M->IsFreeform() && M->Freeform && M->Freeform->Care && !bCommuteVehicle) N->Truck->SetTempNeedle(M->Freeform->Care->TempNeedle());
		N->Truck->SetOdometer(Odometer());
	}
	// main.ts: the compass on the dash of the truck being driven reads the sky's north here
	if (bDriving) N->Truck->CompassNorth = SkyYaw();
	if (!bCamera)
	{
		const FVector E = EulerYXZ(D.CamQuat);
		Out.Eye = D.CamPos; Out.Pitch = E.X; Out.Yaw = E.Y; Out.Roll = E.Z;
		// WEEKLY-CASE-20261109: rocked from outside, in shoves rather than a hum (three slow beats that only now and then line up)
		if (CabShake > 0 && bDriving)
		{
			if (D.bCameraMotion)
			{
				const double T = M->T, K = FMath::Min(1.0, CabShake);
				const double Shove = FMath::Max(0.0, FMath::Sin(T * 5.3) * FMath::Sin(T * 1.7 + 0.6) + 0.25 * FMath::Sin(T * 11.1));
				Out.Eye += FVector(0.035 * FMath::Sin(T * 7.9), 0.045 * Shove, 0.02 * FMath::Sin(T * 6.1 + 1.3)) * K;
				Out.Roll += 0.03 * K * Shove * FMath::Sin(T * 2.3);
			}
			CabShake = FMath::Max(0.0, CabShake - Dt * 0.9);
		}
	}
	// a camera that has left the cab sees the whole truck in this very frame
	N->Truck->ViewFrom(Out.Eye);
	N->Truck->SetCbLit(bCbOn); // TRUCK-SWITCHES-20261118: its readout dark while it is off (nothing done when unchanged)
	if (bCommuteVehicle) N->Truck->SetPersonalVehicle(true);
	// Unreal only: the Jeep's live mirrors, from the eye as it is in this frame (S47Mirrors)
	if (FS47Mirrors* Mirrors = N->Truck->Mirrors()) Mirrors->Step(*N->Truck, bDriving, Out.Eye, S47Three::Euler(Out.Pitch, Out.Yaw, Out.Roll, TEXT("YXZ")));
	const bool bView = bDriving || bCamera;
	if (bView) { LastView = Out; bHaveView = true; }
	// CRIT-D254 (s47.ui.StopHintClears): in the cab but with no prompt set this frame (a cinematic): nothing is left up from the last one
	if (bDriving && M->UI && M->Story && M->Story->IsCinematic() && S47PlaylogFix::StopHintClears()) M->UI->Prompt(FString(), FString());
	// main.ts: in the cab the prompt is the key, the radio or the way out
	if (bDriving && M->UI && !(M->Story && M->Story->IsCinematic()))
	{
		// (held at the wheel on waking: no key; in the truck's warning on B, Q gets out: story/abduction.ts, truckTaken.ts)
		const bool bKey = Trouble.WantsKey() && !(CabHeld && CabHeld()), bRadio = !bKey && OnRadio && RadioAimed(), bIgn = !bKey && !bRadio && IgnitionAimed(), bCb = !bKey && !bRadio && !bIgn && CbAimed(), bOut = !bKey && !bRadio && !bIgn && !bCb && !(CabStay && CabStay()) && CanGetOut();
		const bool bRun = CabRunOffered && CabRunOffered();
		// FATIGUE-COFFEE-20261114: the second slot is the thermos when the night does not want it (CabSecondLabel)
		const FString Second = bRun ? FString(TEXT("Get out")) : CabSecondLabel ? CabSecondLabel() : FString();
		M->UI->Prompt(bKey ? TEXT("Turn the key") : bRadio ? (!M->CabRadioOn() ? FString(TEXT("Turn the radio on")) : FString::Printf(TEXT("Turn the radio off (%s: next station)"), *S47Keys::Said(TEXT("radio")))) : bIgn ? (EngineOn() ? TEXT("Turn the key off") : TEXT("Start the engine")) : bCb ? (bCbOn ? TEXT("Turn the CB off (channel 19)") : TEXT("Turn the CB on (channel 19)")) : bOut ? TEXT("Get out") : TEXT(""), Second);
	}
	return bView;
}

// World.ts tripNow: only the actual night trip, with the direction inferred on an open drive.
TOptional<FS47TripNow> US47World::TripNow() const
{
	if (!bDriving || !Trip.IsSet() || Trip->bFree || Leg.IsEmpty() || Leg == TEXT("roswell")) return {};
	const FLegRec* L = Legs.Find(Leg); if (!L || !L->Drive) return {};
	const FS47DriveController& D = *L->Drive;
	return FS47TripNow{Trip->N, Trip->From, Trip->To, !Trip->To.IsEmpty() ? Trip->To : S47Legs::BoundOn(Leg, D.Pos.X, D.Pos.Z, D.Heading, D.Reversing()), Trip->Metres};
}
bool US47World::AtMotel(const FVector& P) const
{
	const auto& R = S47Geo::MOTEL_RECT(); return P.X >= R.MinX && P.X <= R.MaxX + 1 && P.Z >= R.MinZ - 4 && P.Z <= R.MaxZ + 4;
}
bool US47World::RoadStopAt(const FVector& P) const
{
	if (Area != TEXT("diner") || !Road || Indoors(P)) return false;
	if (M && M->Web) for (int32 I = 0;; I++)
	{
		const FS47Area Zone = M->Web->Rect(FString::Printf(TEXT("world.town.zones[%d]"), I)); if (!Zone.bValid) break; if (Zone.Contains(P)) return false;
	}
	const double X = P.X - ROAD_ORIGIN.X, Z = P.Z - ROAD_ORIGIN.Z;
	for (const auto& R : S47RoadTerrain::ROAD_STOPS()) if (X >= R.MinX && X <= R.MaxX && Z >= R.MinZ && Z <= R.MaxZ) return true;
	return false;
}

// World.ensureTown: the patrol car's mutable collider also belongs to the road's obstacles.
void US47World::TownCarMoved(const FS47Area& Box)
{
	EnsureLegs(); if (!Road || !M || !M->Web) return;
	if (TownCarObstacle < 0)
	{
		const auto Original = M->Web->Rect(TEXT("world.town.carCol"));
		TownCarObstacle = Road->Obstacles.IndexOfByPredicate([&](const FS47Obstacle& O) { return !O.bCircle && FMath::Abs(O.MinX - Original.MinX) < .01 && FMath::Abs(O.MinZ - Original.MinZ) < .01; });
	}
	if (Road->Obstacles.IsValidIndex(TownCarObstacle)) Road->Obstacles[TownCarObstacle] = FS47Obstacle::Box(Box.MinX, Box.MaxX, Box.MinZ, Box.MaxZ);
}

// Evening opening: drive the existing continuous highway north through Caliche.
void US47World::BeginCommute(const S47J::FObj& SavedCar)
{
 EnsureLegs(); StopDriving(); bPersonalTransport = false; PersonalVehicle.Reset(); ServiceVehicle.Reset(); bCommuteVehicle = true;
 for (FS47Truck* T : {SaroTruckP.Get(),TruckP.Get()}) if (T) T->SetPersonalVehicle(true);
 FS47TripOpts O;
 const bool Saved = SavedCar.IsValid();
 const FString A = Saved ? S47J::Str(SavedCar, TEXT("leg"), TEXT("road")) : FString(TEXT("road"));
 const FString Leg0 = A == TEXT("saro") ? FString(TEXT("saro")) : FString(TEXT("road"));
 O.Leg = Leg0;
 O.AtPos = Saved ? FVector(S47J::Num(SavedCar,TEXT("x")), S47J::Num(SavedCar,TEXT("y")), S47J::Num(SavedCar,TEXT("z"))) : FVector(8001.8,0,S47RoadShape::TOWN().Z1+35);
 O.AtHeading = Saved ? S47J::Num(SavedCar,TEXT("h")) : 0;
 O.Hint = TEXT("SARO: stop anywhere in the visitor parking area left of the sign. Supper at Mesa Diner is optional.");
 O.OnStart = [this] { Toast(S47Gamepad::UsingGamepad() ? FString(TEXT("RT: throttle. LT: brake / reverse. LS: steer. D-pad down: radio. Stop and press A to get out. SARO is north through town; the diner stop is optional.")) : FString::Printf(TEXT("%s/%s: throttle and brake. %s/%s: steer. %s: radio. Stop and press %s to get out. SARO is north through town; the diner stop is optional."), *S47Keys::Said(TEXT("forward")), *S47Keys::Said(TEXT("back")), *S47Keys::Said(TEXT("left")), *S47Keys::Said(TEXT("right")), *S47Keys::Said(TEXT("radio")), *S47Keys::Said(TEXT("use"))),9); };
 TruckAt = TEXT("saro");
 // (STORY-OUT 29: -S47EveningRoute='s autopilot run by the diner went with the -S47Evening start; no script or gate gave it)
 StartTrip(Leg0,TEXT("saro"),O);
}

void US47World::FinishCommute()
{
 StopDriving(); bCommuteVehicle = false;
 for (FS47Truck* T : {SaroTruckP.Get(),TruckP.Get(),ParkedP.Get()}) if (T) T->SetPersonalVehicle(false);
 // SARO 07 has stayed at work. The player's car is retained separately by Evening.
 PlaceTruck(TEXT("saro"));
 if (SaroTruckP) { SaroTruckP->Body.SetVisible(true); SaroTruckP->Shell.SetVisible(true); }
 if (TruckP) { TruckP->Body.SetVisible(true); TruckP->Shell.SetVisible(true); }
 Enter(TEXT("saro"));
 RestoreTransport(nullptr);
}

void US47World::SetPersonalPark(const FVector& Position, double Heading, bool bVisible, const FString& WalkArea, bool bService)
{
 if (!M || !M->Web || !M->Player) return;
 // A parked second vehicle remains solid in its own area, including the shared road/diner walk.
 for (const TCHAR* Other : {TEXT("saro"),TEXT("road"),TEXT("diner"),TEXT("station01")})
  for (FS47Rect& Old : M->Web->CollidersMutable(Other))
   if (Old.Id == TEXT("personalCar")) { Old.bEnabled=false; Old.MinX=Old.MaxX=Old.MinZ=Old.MaxZ=1e9; }
 auto& Cols=M->Web->CollidersMutable(WalkArea);
 // Doors append/remove leaves in this same array. Never retain a stale index.
 PersonalCol=Cols.IndexOfByPredicate([](const FS47Rect& R){return R.Id==TEXT("personalCar");});
 if (PersonalCol<0) {FS47Rect R;R.Id=TEXT("personalCar");PersonalCol=Cols.Add(R);}
 FS47Rect& R=Cols[PersonalCol]; R.bEnabled=bVisible;
 if (!bVisible)
 {
  R.MinX=R.MaxX=R.MinZ=R.MaxZ=1e9;M->Player->PersonalCarBox.Reset();return;
 }
 AS47Walker::FTruckBox B; B.Area=WalkArea; B.X=Position.X; B.Z=Position.Z; B.Heading=Heading;
 B.HalfW=bService?1.05:S47ArrivalArea::PersonalHalfWidth();B.HalfL=bService?2.75:S47ArrivalArea::PersonalHalfLength();
 const double C=FMath::Abs(FMath::Cos(Heading)),S=FMath::Abs(FMath::Sin(Heading));
 const double Hx=B.HalfW*C+B.HalfL*S,Hz=B.HalfW*S+B.HalfL*C;
 R.MinX=B.X-Hx;R.MaxX=B.X+Hx;R.MinZ=B.Z-Hz;R.MaxZ=B.Z+Hz;
 M->Player->PersonalCarBox=B;
}

void US47World::SetArrivalServiceWaiting(bool bVisible)
{
 if (!M || !M->Web) return;
 auto& Cols=M->Web->CollidersMutable(TEXT("saro"));
 int32 Index=Cols.IndexOfByPredicate([](const FS47Rect& R){return R.Id==TEXT("arrivalServicePickup");});
 if(Index<0){if(!bVisible)return;FS47Rect R;R.Id=TEXT("arrivalServicePickup");Index=Cols.Add(R);}
 FS47Rect& R=Cols[Index];R.bEnabled=bVisible;
 // Same original pad as SARO 07; the regular TruckBox takes over after arrival.
 R.MinX=bVisible?7.85:1e9;R.MaxX=bVisible?9.95:1e9;
 R.MinZ=bVisible?5.25:1e9;R.MaxZ=bVisible?10.75:1e9;
 if(FLegRec* L=Legs.Find(TEXT("saro")))
 {
  auto& Obstacles=L->Area->Obstacles;
  if(!Obstacles.IsValidIndex(ArrivalServiceObstacle))
  {
   if(!bVisible)return;
   ArrivalServiceObstacle=Obstacles.Add(FS47Obstacle::Box(1e9,1e9,1e9,1e9));
  }
  Obstacles[ArrivalServiceObstacle]=FS47Obstacle::Box(R.MinX,R.MaxX,R.MinZ,R.MaxZ);
 }
}


// Two owned vehicles share the proven road controller, but never their parked pose or odometer.
S47J::FObj US47World::ParkedVehicle(bool bPersonal) const
{
 if (bPersonal == bPersonalTransport) { const auto Live=TruckSave();if(Live)return Live; }
 return bPersonal ? PersonalVehicle : ServiceVehicle;
}
FString US47World::PersonalPlace() const { return S47J::Str(ParkedVehicle(true),TEXT("at"),TEXT("saro")); }
FVector US47World::PersonalPosition() const
{
 const auto P=S47J::Obj(ParkedVehicle(true),TEXT("pose"));
 return P?FVector(S47J::Num(P,TEXT("x")),S47J::Num(P,TEXT("y")),S47J::Num(P,TEXT("z"))):S47ArrivalArea::Park();
}
double US47World::PersonalHeading() const { return S47J::Num(S47J::Obj(ParkedVehicle(true),TEXT("pose")),TEXT("h")); }
FString US47World::ServicePlace() const { return S47J::Str(ParkedVehicle(false),TEXT("at"),TEXT("saro")); }
FVector US47World::ServicePosition() const
{
 const auto P=S47J::Obj(ParkedVehicle(false),TEXT("pose"));
 return P?FVector(S47J::Num(P,TEXT("x")),S47J::Num(P,TEXT("y")),S47J::Num(P,TEXT("z"))):FVector(8.9,0,8);
}
double US47World::ServiceHeading() const { return S47J::Num(S47J::Obj(ParkedVehicle(false),TEXT("pose")),TEXT("h"),UE_DOUBLE_PI); }
bool US47World::PersonalUnlocked() const
{
 // The personal car opened for the drive home after Story's SC03 (FS47Horror::SC03Complete, a Story evening's night sequence only);
 // STORY-OUT-20261123: SC03 went with FS47Horror, so nothing opens it now.
 return false;
}
S47J::FObj US47World::TransportSave() const
{
 if (!PersonalVehicle) return nullptr;
 auto O=S47J::New(); S47J::Set(O,TEXT("v"),1); S47J::Set(O,TEXT("personalSelected"),bPersonalTransport);
 S47J::Set(O,TEXT("personal"),ParkedVehicle(true)); S47J::Set(O,TEXT("service"),ParkedVehicle(false)); return O;
}
void US47World::RestoreTransport(const S47J::FObj& Saved)
{
 bPersonalTransport=false; bCommuteVehicle=false; PersonalVehicle.Reset(); ServiceVehicle.Reset();
 if (Saved && S47J::Int(Saved,TEXT("v"))==1)
 {
  PersonalVehicle=S47J::Obj(Saved,TEXT("personal")); ServiceVehicle=S47J::Obj(Saved,TEXT("service"));
  bPersonalTransport=S47J::Bool(Saved,TEXT("personalSelected")) && PersonalVehicle && ServiceVehicle;
  bCommuteVehicle=bPersonalTransport;
  const auto Selected=bPersonalTransport?PersonalVehicle:ServiceVehicle;
  if (Selected) PlaceTruck(S47J::Str(Selected,TEXT("at"),TEXT("saro")),S47J::Obj(Selected,TEXT("pose")));
 }
 if (!PersonalVehicle)
 {
  const FVector P = S47ArrivalArea::Park();
  constexpr double H = 0.0;
  PersonalVehicle=S47J::New(); auto Pose=S47J::New(); S47J::Set(Pose,TEXT("at"),TEXT("saro"));
  S47J::Set(Pose,TEXT("x"),P.X); S47J::Set(Pose,TEXT("y"),P.Y); S47J::Set(Pose,TEXT("z"),P.Z); S47J::Set(Pose,TEXT("h"),H);
  S47J::Set(PersonalVehicle,TEXT("at"),TEXT("saro"));S47J::Set(PersonalVehicle,TEXT("pose"),Pose);
  ServiceVehicle=TruckSave();
 }
 Enter(Area);
}
bool US47World::SelectTransport(bool bPersonal)
{
 if (bDriving || bBusy || !PersonalUnlocked() || M->Mode!=US47Main::EMode::Play || M->bPausedByMenu || M->ModalOpen() || M->Story->IsCinematic()) return false;
 if (bPersonal==bPersonalTransport) return true;
 if (bPersonal) ServiceVehicle=TruckSave(); else PersonalVehicle=TruckSave();
 const auto Target=bPersonal?PersonalVehicle:ServiceVehicle;
 if (!Target) return false;
 const FString Here=Area; bPersonalTransport=bPersonal; bCommuteVehicle=bPersonal;
 PlaceTruck(S47J::Str(Target,TEXT("at")),S47J::Obj(Target,TEXT("pose"))); Enter(Here);
 if (M) M->RequestAutosave(false);
 return true;
}
void US47World::VehicleChoices()
{
 if (!M || !M->Web || !M->Inter || !M->Web->IsLoaded()) return;
 const bool bFree=PersonalUnlocked() && M->Mode==US47Main::EMode::Play && !M->bPausedByMenu && !bDriving && !bBusy && !M->ModalOpen() && !M->Story->IsCinematic();
 const auto Bind=[&](TWeakObjectPtr<UBoxComponent>& Box,const TCHAR* Id,bool bPersonal)
 {
  if (!Box.IsValid())
  {
   auto* C=NewObject<UBoxComponent>(M->Web.Get());C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());
   C->SetBoxExtent(FVector(100,100,120));C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Overlap);C->SetHiddenInGame(true);C->SetRelativeLocation(FVector(0,0,-50000));C->RegisterComponent();
   const int32 Node=M->Web->AdoptNode(C,INDEX_NONE,Id);Box=C;
   FS47Interactable I;I.Id=Id;I.Object=FS47Obj(M->Web.Get(),Node);I.Range=3.4;
   I.Label=[this,bPersonal]
   {
    if (!PersonalUnlocked() || M->Mode!=US47Main::EMode::Play || M->bPausedByMenu || bDriving || bBusy || M->ModalOpen() || M->Story->IsCinematic()) return FString();
    if (bPersonal==bPersonalTransport)
    {
     
     const FChoice Choice=TruckChoice?TruckChoice(TruckAt):FChoice();
     if(!Choice.Label.IsEmpty())return Choice.Label;
    }
    return bPersonal?FString(TEXT("Drive your car")):FString(TEXT("Drive the service truck"));
   };
   I.Use=[this,bPersonal]
   {
    if (!SelectTransport(bPersonal)) return;
    
    FChoice Choice=TruckChoice?TruckChoice(TruckAt):FChoice();
    if (Choice.Use) Choice.Use();
   };
   M->Inter->Add(I);
  }
  const FString Place=bPersonal?PersonalPlace():ServicePlace();
  const bool bVisible=bFree && (AreaOf(Place)==Area || (Place==TEXT("diner")&&Area==TEXT("road"))) && (bPersonal || bPersonalTransport);
  const FVector P=bPersonal?PersonalPosition():ServicePosition(); const double H=bPersonal?PersonalHeading():ServiceHeading();
  FS47Obj Proxy(M->Web.Get(),M->Web->NodeOf(Box.Get()));
  const FVector WorldAt=bVisible?P+AboutUp(FVector(-1.2,1,-.3),H):FVector(0,-500,0);
  const FS47Obj Parent=Proxy.Parent();
  Proxy.SetPosition(Parent?Parent.WorldToLocal(WorldAt):WorldAt);
  Proxy.SetRotation(FVector(0,H,0));
 };
 Bind(PersonalUseBox,TEXT("personalVehicle"),true); Bind(ServiceUseBox,TEXT("parkedServiceVehicle"),false);
}

void US47World::MoveHerdObstacle(const FString& HerdArea,const FVector& Old,const FVector& New,double Radius)
{
 if(auto* L=Legs.Find(HerdArea==TEXT("diner")?TEXT("road"):HerdArea))
 {
  bool Found=false;
  for(auto& O:L->Area->Obstacles)if(O.bCircle&&FMath::Abs(O.X-Old.X)<.001&&FMath::Abs(O.Z-Old.Z)<.001)
  {O.X=New.X;O.Z=New.Z;O.R=Radius;Found=true;}
  // The exported SARO copy omits the optional ninth circle. Restore a visible
  // cow's own footprint if the selected mode includes it.
  if(!Found&&Radius>0&&!HasHerdObstacle(HerdArea,New,Radius))L->Area->Obstacles.Add(FS47Obstacle::Circle(New.X,New.Z,Radius));
 }
}
bool US47World::HasHerdObstacle(const FString& HerdArea,const FVector& At,double Radius) const
{
 const auto* L=Legs.Find(HerdArea==TEXT("diner")?TEXT("road"):HerdArea);if(!L)return false;
 if(Radius<=0)return !L->Area->Obstacles.ContainsByPredicate([&](const FS47Obstacle& O){return O.bCircle&&FMath::Abs(O.X-At.X)<.001&&FMath::Abs(O.Z-At.Z)<.001&&O.R>0;});
 return L->Area->Obstacles.ContainsByPredicate([&](const FS47Obstacle& O){return O.bCircle&&FMath::Abs(O.X-At.X)<.001&&FMath::Abs(O.Z-At.Z)<.001&&FMath::Abs(O.R-Radius)<.001;});
}

bool US47World::CopiesToTruck(const FS47Rect& C)
{
 // LAND-PLACES-FIXES-20261114: ReconcileFarm's test, on its own so that the self-test runs it (S47LandPlaceFixes::SelfTest)
 if(!C.bEnabled||C.MinX>=1e8||C.Id==TEXT("truck")||C.Id==TEXT("personalCar"))return false;
 for(const TCHAR* Own:{TEXT("door:"),TEXT("eastwing:"),TEXT("temp:"),TEXT("townuse:"),TEXT("landplace:")})if(C.Id.StartsWith(Own))return false;
 return !S47OpenLand::IsBoundaryLine(C.MinX,C.MaxX,C.MinZ,C.MaxZ);
}

void US47World::ReconcileFarm(bool bEnabled)
{
 EnsureLegs();if(!bLegsMade)return;
 if(auto* L=Legs.Find(TEXT("saro")))static_cast<FS47SaroDrive*>(L->Area.Get())->bFreeformFarm=bEnabled;
 S47OpenLand::SetLive(bEnabled);
 if(M&&M->Web)S47OpenLand::ReconcileFence(M->Web,S47OpenLand::Live(),Area);
 if(!bFarmObstaclesReady)
 {
  for(const FString& Id:{FString(TEXT("saro")),FString(TEXT("road"))})if(auto* L=Legs.Find(Id))
  {
   const FVector O=Id==TEXT("saro")?FVector(-24,0,300):FVector(8000,0,0);auto& Obs=L->Area->Obstacles;auto& Controlled=FarmControlledObstacles.FindOrAdd(Id);
   const double GateZ=S47RoadTerrain::RanchZ(21)+O.Z,G0=GateZ-3.4,G1=GateZ+3.4;const int32 Num=Obs.Num();
   auto Add=[&](FS47Obstacle B){const int32 Index=Obs.Add(B);Controlled.Add({-Index-1,B});};
   for(int32 I=0;I<Num;++I)
   {
    // Freeform's open land: nothing long and thin holds the truck (the highway's fences, their caps across it at z -120 and 2700, the pasture's, the unseen walls behind the town).
    if(!S47OpenLand::Off()&&!Obs[I].bCircle&&S47OpenLand::IsBoundaryLine(Obs[I].MinX,Obs[I].MaxX,Obs[I].MinZ,Obs[I].MaxZ)){Controlled.Add({I,Obs[I]});continue;}
    const auto B=Obs[I];if(B.bCircle||FMath::Abs((B.MinX+B.MaxX)*.5-(21+O.X))>.2||B.MaxX-B.MinX>.5||B.MinZ>=G1||B.MaxZ<=G0)continue;
    Controlled.Add({I,B}); // Retire only this exact gate/fence span in Freeform; preserve its outside spans.
    if(B.MinZ<G0)Add(FS47Obstacle::Box(B.MinX,B.MaxX,B.MinZ,G0));
    if(B.MaxZ>G1)Add(FS47Obstacle::Box(B.MinX,B.MaxX,G1,B.MaxZ));
   }
   auto Box=[&](double X0,double X1,double Z0,double Z1){Add(FS47Obstacle::Box(X0+O.X,X1+O.X,Z0+O.Z,Z1+O.Z));};
   // Solid exteriors stay solid. This delivery opens the farm grounds, not the background shed interiors.
   for(const FBox2D& Wall:S47FarmHouse::Solids())Box(Wall.Min.X,Wall.Max.X,Wall.Min.Y,Wall.Max.Y);
   // The new buildings' real walls with the barn's door left open, or the two old boxes when their meshes are missing.
   if(S47FarmBuildings::Available())for(const FBox2D& Solid:S47FarmBuildings::Obstacles())Box(Solid.Min.X,Solid.Max.X,Solid.Min.Y,Solid.Max.Y);
   else{Box(101,115,187,197);Box(126,146,164,177);}
   // FENCES-INVISIBLE-20261108: the old stock tank's box (Story's, 3 m round road 152,200) held the truck where nothing stands in
   // Freeform; the new tower and tank (S47FarmWindmill) are where they are drawn.
   if(S47FarmWindmill::Available())
   {
    for(const FBox2D& Foot:S47FarmWindmill::Footprints())Box(Foot.Min.X,Foot.Max.X,Foot.Min.Y,Foot.Max.Y);
    const FVector3d Tank=S47FarmWindmill::TankRound();Add(FS47Obstacle::Circle(Tank.X+O.X,Tank.Y+O.Z,Tank.Z));
   }
   else Box(148,156,196,204);
   Box(30,30,215,265);Box(80,80,215,265);Box(30,80,265,265);Box(30,66,215,215);Box(75,80,215,215);
   // FARM-AIR-20261106-13: what stands about the yard and in the barn and the shed now (S47FarmDressing), with the same lists as the fences
   // above: on in Freeform, off in Story. None while its meshes are not imported.
   for(const S47FarmDressing::FSolid& Solid:S47FarmDressing::Solids())
   {
    if(Solid.bCircle)Add(FS47Obstacle::Circle(Solid.X+O.X,Solid.Z+O.Z,Solid.R));else Box(Solid.MinX,Solid.MaxX,Solid.MinZ,Solid.MaxZ);
   }
   // The truck has only ever been able to reach what stood by its roads, and its lists hold no more than that. Off them, all that holds a walker holds it too.
   if(!S47OpenLand::Off()&&M&&M->Web)
   {
    auto Solid=[&](double X0,double X1,double Z0,double Z1)
    {
     for(const FS47Obstacle& Have:Obs)if(!Have.bCircle&&FMath::Abs(Have.MinX-X0)<.01&&FMath::Abs(Have.MaxX-X1)<.01&&FMath::Abs(Have.MinZ-Z0)<.01&&FMath::Abs(Have.MaxZ-Z1)<.01)return;
     Add(FS47Obstacle::Box(X0,X1,Z0,Z1));
    };
    for(const FS47Rect& C:M->Web->CollidersMutable(Id))
    {
     if(!CopiesToTruck(C))continue; // (temp:, townuse: M4's own, S47TownSites puts them in the truck's list itself; landplace: the windmill's, S47LandWindmill puts its own in)
     // FENCES-INVISIBLE-20261108: a cow's walk box has its own circle in the truck's list, which goes with the cow (S47Herd); a copy
     // made here stayed where the cow stood when the farm opened, and held the truck in the empty pasture.
     const double CX=(C.MinX+C.MaxX)*.5,CZ=(C.MinZ+C.MaxZ)*.5,CR=(C.MaxX-C.MinX)*.5;
     if(Obs.ContainsByPredicate([&](const FS47Obstacle& Have){return Have.bCircle&&FMath::Abs(Have.X-CX)<.01&&FMath::Abs(Have.Z-CZ)<.01&&FMath::Abs(Have.R-CR)<.02;}))continue;
     Solid(C.MinX,C.MaxX,C.MinZ,C.MaxZ);
    }
    if(Id==TEXT("saro"))
    {
     // MakeLands' walls with no collider of their own (the zones keep the walker from them), its slabs, the array's and the site's fences; the pad is reached by its ramp only.
     // SARO-GEN-RAMP-20261109: the pad's sides and the ramp's sides are separate lines. The truck keeps to the ramp by all four; one on
     // foot is held by the ramp's two in nothing (OnLand: S47OpenLand::TruckRampSide), they were the invisible wall Tom met at x 6.87.
     for(const FS47Box2& Wall:TArray<FS47Box2>{{-6.7,6.7,-5.9,5.9},{-6.6,2.6,5.8,11.1},{-7.75,-6.0,4.75,6.65},{12.6,19.2,-6.0,1.0},{6.3,11.0,-.6,3.4},{8.0,11.0,-19.6,-.6},{11.0,12.6,-13.4,-8.6},{11.0,12.6,-1.9,-.6},
      {-80,-28.6,-20,-20},{-19.4,60,-20,-20},{-18.6,46.5,34.5,34.5},{46.5,46.5,-19.9,34.5},{6.6,6.6,3.4,12.4},{6.6,6.6,12.4,16.6},{13,13,3.4,12.4},{13,13,12.4,16.6},{6.6,13,3.4,3.4}})
     {
      if(S47PlaylogFix::SiteFenceOpen()&&S47PlaylogFix::IsRanchFenceBox(Wall.MinX,Wall.MaxX,Wall.MinZ,Wall.MaxZ))continue; // CRIT-D254: the walker steps through it, so the truck is not held by it either
      Solid(Wall.MinX,Wall.MaxX,Wall.MinZ,Wall.MaxZ);
     }
    }
   }
  }
  bFarmObstaclesReady=true;
 }
  // Measured in the area whose leg it is, once each (what is drawn is that area's): SARO's in SARO, the road's on the road.
 {
 const FString Id=Area==TEXT("diner")?FString(TEXT("road")):Area;
 if(bEnabled&&bFarmObstaclesReady&&!S47OpenLand::Off()&&M&&M->Web&&M->Web->HighwayLandscapeReady()&&M->Web->Area()==Area&&(Id==TEXT("road")||Id==TEXT("saro"))&&!LowRocksMeasured.Contains(Id))
 {
  LowRocksMeasured.Add(Id);
  // HWY-WALL-20261113 (Tom, d68: off the highway toward the Baca windmill, the truck stopped dead against nothing at road 28 859): the
  // export's roadside rocks hold the truck with a circle each (roadPlaces.ts plants: "the big rocks the truck can hit"), but Freeform's
  // ground has risen round many of them, and that one stands 0.31 m over it, under the bonnet and unseen from the cab, at night not at
  // all. A rock that low is driven over: in Freeform its circle goes (Story keeps it). Measured here, once: each rock that is drawn,
  // its top over the ground the leg drives on. Rocks in road-world terms (the shared highway's canonical frame, S47HighwayLandscape).
  TArray<FVector> RockTops; // x, top y, z: road-world
   for(int32 N=0;N<M->Web->PartCount();++N)
   {
    const FS47WebNode* Node=M->Web->Node(N);
    // (any instanced thing small enough to be a rock: the export's rocks are one merged instance list per stretch, not named as such)
    auto* C=Node?Cast<UInstancedStaticMeshComponent>(Node->Comp.Get()):nullptr;UStaticMesh* Mesh=C?C->GetStaticMesh():nullptr;if(!Mesh||!C->IsVisible())continue;
    const FBox Local=Mesh->GetBoundingBox();if(Local.GetSize().GetMax()>300||C->GetInstanceCount()>5000)continue; // (not the grass)
    for(int32 K=0;K<C->GetInstanceCount();++K)
    {
     FTransform T;if(!C->GetInstanceTransform(K,T,true)||T.GetScale3D().GetMin()<=.01)continue;
     const FBox U=Local.TransformBy(T);
     const FVector Mid=S47HighwayLandscape::ToCanonical(M->Web->Area(),S47Three::ToThree(T.GetLocation()));
     const FVector Top=S47HighwayLandscape::ToCanonical(M->Web->Area(),S47Three::ToThree(FVector(U.GetCenter().X,U.GetCenter().Y,U.Max.Z)));
     RockTops.Add(FVector(Mid.X,Top.Y,Mid.Z));
    }
   }
  int32 LowRocks=0;
  if(auto* L=Legs.Find(Id))
  {
   {
    // (saro's world is the road-world less 8000 + SARO_IN_ROAD in x and less SARO_IN_ROAD in z: S47OpenLand::RoadOf)
    auto& Obs=L->Area->Obstacles;auto& Controlled=FarmControlledObstacles.FindOrAdd(Id);
    for(int32 I=0;I<Obs.Num();++I)
    {
     const FS47Obstacle& O=Obs[I];if(!O.bCircle||O.R<.25||O.R>.6)continue;
     double Rx=0,Rz=0;if(!S47OpenLand::RoadOf(Id,O.X,O.Z,Rx,Rz))continue;
     // the highest thing drawn on its middle: a pole or a post there keeps it
     double Top=-1e9;for(const FVector& P:RockTops)if(FMath::Square(P.X-8000-Rx)+FMath::Square(P.Z-Rz)<.15*.15)Top=FMath::Max(Top,P.Y);
     if(Top<-1e8||Top-L->Area->Height(O.X,O.Z)>=LowRockM)continue;
     Controlled.Add({I,O});++LowRocks;
    }
   }
  }
  UE_LOG(LogS47World,Display,TEXT("S47: Freeform: %d roadside rocks in the %s leg lower than %.2f m over the ground no longer hold the truck (%d small instances measured; HWY-WALL-20261113)"),LowRocks,*Id,LowRockM,RockTops.Num());
 }
 }
 const bool Changed=bFarmMode!=bEnabled;bFarmMode=bEnabled;
 // The road's walk has the same long fences as colliders of its own. Story needs them back.
 if(Changed&&!S47OpenLand::Off()&&M&&M->Web)for(FS47Rect& C:M->Web->CollidersMutable(TEXT("road")))if(S47OpenLand::IsBoundaryLine(C.MinX,C.MaxX,C.MinZ,C.MaxZ))C.bEnabled=!bEnabled;
 // FARM-GATE-20261109: each entry finds its own obstacle again before it is written. The lists' indices moved when something took
 // an obstacle out after they were read (SARO's stop sign, Caliche's ends), and the closed ranch gate stayed live in Freeform at the
 // slot below its own while its retired copy went over a neighbour: an invisible wall in the open gate, on foot and at the wheel.
 for(auto& Pair:FarmControlledObstacles)if(auto* L=Legs.Find(Pair.Key))S47FarmWorld::ApplyControlled(L->Area->Obstacles,Pair.Value,bEnabled); // (a circle by its middle: BLOCKERS-20261109's tank)
 if(Changed)Under.Reset();
}

void US47World::KeepParkedOutOfFarmWalls()
{
 FS47Truck* T=SaroTruckP.Get();
 if(!bFarmMode||bDriving||!T||(TruckAt!=TEXT("saro")&&TruckAt!=TEXT("motel"))||!S47FarmBuildings::Available())return;
 const FVector Origin(-24,0,300); // the saro frame of S47FarmWorld::RoadToArea
 const double RoadX=T->Position.X-Origin.X,RoadZ=T->Position.Z-Origin.Z;
 if(!S47FarmBuildings::OnPlot(RoadX,RoadZ,5))return;
 const FLegRec* L=Legs.Find(TEXT("saro"));if(!L||!L->Area)return;
 double Nx=T->Position.X,Nz=T->Position.Z;
 if(!S47FarmWorld::NearestClearTruckSpot(L->Area->Obstacles,T->Position.X,T->Position.Z,T->Rotation.Y,T->HalfWidth(),T->HalfLength(),Nx,Nz))return;
 if(FMath::IsNearlyEqual(Nx,T->Position.X)&&FMath::IsNearlyEqual(Nz,T->Position.Z))return;
 const double Y=T->Position.Y+S47RoadTerrain::SurfaceY(Nx-Origin.X,Nz-Origin.Z)-S47RoadTerrain::SurfaceY(RoadX,RoadZ);
 UE_LOG(LogTemp,Warning,TEXT("S47: farm buildings: parked truck stood in a wall at road %.2f %.2f, moved to %.2f %.2f"),RoadX,RoadZ,Nx-Origin.X,Nz-Origin.Z);
 MoveParked(Nx,Nz,T->Rotation.Y,Y);
}

void US47World::RefreshWingObstacles()
{
	if (!bLegsMade) return;
	FLegRec* L = Legs.Find(TEXT("saro"));
	if (L && L->Area) static_cast<FArrivalSaroDrive*>(L->Area.Get())->SyncWingObstacles();
}

int32 US47World::RemoveLandOut(const FString& InArea, double MinX, double MaxX, double MinZ, double MaxZ)
{
	if (Lands.IsEmpty()) MakeLands();
	FLand* L = Lands.Find(InArea); if (!L) return 0;
	return L->Out.RemoveAll([&](const FS47Box2& B) { return FMath::IsNearlyEqual(B.MinX, MinX) && FMath::IsNearlyEqual(B.MaxX, MaxX) && FMath::IsNearlyEqual(B.MinZ, MinZ) && FMath::IsNearlyEqual(B.MaxZ, MaxZ); });
}


bool US47World::AuditEastWingDrive(TArray<FString>& Lines)
{
 EnsureLegs();const FLegRec* Saro=Legs.Find(TEXT("saro"));
 bool Good=true;
 auto Check=[&](bool Pass,const TCHAR* What){Good&=Pass;Lines.Add(FString(Pass?TEXT("PASS / East wing drive: "):TEXT("FAIL / East wing drive: "))+What);};
 if(!Saro){Check(false,TEXT("SARO driving leg exists"));return false;}
 auto* DriveArea=static_cast<FArrivalSaroDrive*>(Saro->Area.Get());
 Check(DriveArea->ForecourtEnabled(),TEXT("native exterior parking surface exists"));if(!Good)return false;
 if(M&&M->Player&&Area==TEXT("saro"))
 {
  auto* P=M->Player.Get();const FVector SavedPos=P->Pos;const double SavedFloor=P->FloorY,SavedLift=P->Lift;
  for(bool West:{true,false})
  {
   const double StartX=West?6.0:13.6,Direction=West?1.:-1.;
   P->Pos=FVector(StartX,0,14.);P->FloorY=-.6;P->Lift=0;
   for(int32 I=0;I<30;++I)P->MoveBy(Direction*.02,0);
   Check(West?P->Pos.X<=6.6-P->Radius+.001:P->Pos.X>=13.+P->Radius-.001,TEXT("raised ramp side stops grounded feet at the visible edge"));
   P->Lift=.45; // jump-apex fixture; movement and edge clearance use production code
   for(int32 I=0;I<45;++I)P->MoveBy(Direction*.02,0);
   Check(West?P->Pos.X>6.65:P->Pos.X<12.95,TEXT("jump clearance admits exposed ramp side"));
   Check(FMath::IsNearlyEqual(LandY(West?6.7:12.9,14.),US47Night::SaroFloorAt(M->Web,9.8,14.),.001),TEXT("ramp side uses the same slope as its centre"));
   P->Pos=FVector(StartX,0,14.);P->FloorY=-.6;P->Lift=0;
   for(int32 I=0;I<100;++I)P->MoveBy(0,.02);
   Check(P->Pos.Z>15.95,TEXT("ground beside ramp remains walkable"));
   for(int32 I=0;I<60;++I)P->MoveBy(Direction*.02,0);
   Check(West?P->Pos.X>6.65:P->Pos.X<12.95,TEXT("low ramp side admits an ordinary step"));
  }
  P->Pos=SavedPos;P->FloorY=SavedFloor;P->Lift=SavedLift;
 }
 // Traverse the actual area with the production controller, including full-body obstacle
 // collision. These paths used to stop on the invisible x=32.6 garage-corridor boundary.
 auto Traverse=[&](const FVector& Start,double Heading,double Target,bool AlongX,const TCHAR* Label)
 {
  FS47DriveController P(nullptr,DriveArea);P.Place(Start,Heading);
  const double Begin=AlongX?Start.X:Start.Z;const bool Positive=Target>Begin;
  bool SurfaceOK=true,HeightOK=true;
  auto Reached=[&](){const double V=AlongX?P.Pos.X:P.Pos.Z;return Positive?V>=Target:V<=Target;};
  for(int32 I=0;I<720&&!Reached();++I)
  {
   P.Update(1./60.,{0,.3},FVector2D::ZeroVector);
   SurfaceOK&=DriveArea->Surface(P.Pos.X,P.Pos.Z).Kind==ES47SurfaceKind::Asphalt;
   HeightOK&=FMath::IsNearlyEqual(DriveArea->Height(P.Pos.X,P.Pos.Z),-.576,.005);
  }
  Lines.Add(FString::Printf(TEXT("MEASURE / %s: end=(%.2f,%.2f), asphalt=%d level=%d"),Label,P.Pos.X,P.Pos.Z,SurfaceOK,HeightOK));
  Check(Reached()&&SurfaceOK&&HeightOK,Label);
 };
 Traverse(FVector(14,-.576,20.5),-PI/2,36,true,TEXT("access road drives continuously east to the garage approach"));
 Traverse(FVector(36,-.576,16.2),PI/2,22,true,TEXT("full forecourt aisle drives west across all parking bays"));
 Traverse(FVector(21.5,-.576,16.2),0,9.5,false,TEXT("western paved frontage reaches the personnel entrance approach"));
 FS47DriveController StaffStop(nullptr,DriveArea);StaffStop.Place(FVector(S47SaroForecourt::SedanX,-.576,17.5),0);
 for(int32 I=0;I<480;++I)StaffStop.Update(1./60.,{0,.4},FVector2D::ZeroVector);
 // D37-SARO-EMPTY-20261109: no staff cars any more; the truck drives on into the empty bay past where the sedan's nose stopped it.
 Check(StaffStop.Pos.Z<14.5,TEXT("empty staff bay: no parked car stops the truck"));
 const FS47Box2 LotParking=FArrivalSaroDrive::ForecourtParking(0,1.05,2.75);
 Check(LotParking.Contains(21.5,10)&&!LotParking.Contains(20.5,10)&&!LotParking.Contains(35.4,17),TEXT("forecourt parking requires the full Jeep footprint on the apron"));
 if(!M||!M->IsFreeform())
 {
  Check(!DriveArea->GarageEnabled()&&DriveArea->Blocked(35.4,0),TEXT("Story keeps the garage closed to driving"));
  FS47DriveController ClosedGarage(nullptr,DriveArea);ClosedGarage.Place(FVector(35.4,-.576,15),0);
  for(int32 I=0;I<480;++I)ClosedGarage.Update(1./60.,{0,.4},FVector2D::ZeroVector);
  Check(ClosedGarage.Pos.Z>7.5&&ClosedGarage.Pos.Z<14,TEXT("Story reaches the exterior garage approach but its closed door stops the vehicle"));return Good;
 }
 Check(DriveArea->GarageEnabled(),TEXT("Freeform requires the real native floor and walls"));if(!Good)return false;
 Check(!DriveArea->Blocked(20,20)&&!DriveArea->Blocked(35.4,15)&&!DriveArea->Blocked(35.4,0),TEXT("access strip, forecourt and garage form one open corridor"));
 Check(DriveArea->Blocked(28,0),TEXT("other east-wing rooms remain outside the driving corridor"));
 // T16-10: a leaf opened after the drive leg last synced its obstacles must free the doorway on foot as well.
 if(M&&M->Web)
 {
  FS47Rect* Lock=M->Web->CollidersMutable(TEXT("saro")).FindByPredicate([](const FS47Rect& R){return R.Id==TEXT("eastwing:lock-service");});
  if(Lock)
  {
   auto InDoorway=[&]{for(const FS47Obstacle& O:DriveArea->Obstacles)if(!O.bCircle&&38.5>O.MinX&&38.5<O.MaxX&&1.75>O.MinZ&&1.75<O.MaxZ)return true;return false;};
   const bool WasOn=Lock->bEnabled;
   Lock->bEnabled=true;DriveArea->Blocked(35.4,0);const bool ShutBlocks=InDoorway();
   Lock->bEnabled=false;RefreshWingObstacles();const bool OpenFrees=!InDoorway();
   Lock->bEnabled=WasOn;RefreshWingObstacles();
   Check(ShutBlocks&&OpenFrees,TEXT("the east service doorway is an obstacle while its leaf is shut and clear once the leaf is open, without any driving"));
  }
 }
 Check(FMath::IsNearlyEqual(DriveArea->Height(35.4,0),0.,.001)&&FMath::IsNearlyEqual(DriveArea->Height(35.4,5.5),0.,.001)
  &&FMath::IsNearlyEqual(DriveArea->Height(35.4,7.5),-.288,.001)&&FMath::IsNearlyEqual(DriveArea->Height(35.4,9.5),-.576,.001),TEXT("wheel samples follow the garage floor and both ramp ends"));
 // Uses the production controller with its conservative default footprint, no actor or personal save.
 FS47DriveController Probe(nullptr,DriveArea);Probe.Place(FVector(35.4,0,15),0);
 for(int32 I=0;I<720&&Probe.Pos.Z>0;++I)Probe.Update(1./60.,{0,.28},FVector2D::ZeroVector);
 Check(Probe.Pos.Z<.2,TEXT("production drive controller follows the ramp corridor into the garage"));
 for(int32 I=0;I<480;++I)Probe.Update(1./60.,{0,1},FVector2D::ZeroVector);
 Check(Probe.Pos.Z>-3&&Probe.Pos.Z<0,TEXT("north wall stops the full vehicle footprint"));
 for(int32 I=0;I<1080&&Probe.Pos.Z<13;++I)Probe.Update(1./60.,{0,-1},FVector2D::ZeroVector);
 Check(Probe.Pos.Z>12.8,TEXT("vehicle can reverse out through the same opening"));
 Probe.Place(FVector(32.8,0,12),0);
 for(int32 I=0;I<480;++I)Probe.Update(1./60.,{0,.5},FVector2D::ZeroVector);
 Check(Probe.Pos.Z>7.7,TEXT("door jamb blocks an offset vehicle instead of clipping through the wall"));
 const FS47Box2 GarageParkingBounds=FArrivalSaroDrive::GarageParking(0,1.05,2.75);
 Check(GarageParkingBounds.Contains(35.4,0)&&!GarageParkingBounds.Contains(35.4,4)&&!GarageParkingBounds.Contains(32.2,0),TEXT("garage parking requires the complete Jeep footprint inside, not just its centre"));
 FS47SaroDrive Baseline({},{});
 Check(DriveArea->Blocked(8.9,8)==Baseline.Blocked(8.9,8)&&FMath::IsNearlyEqual(DriveArea->Height(8.9,8),Baseline.Height(8.9,8),.001),TEXT("original service pad remains unchanged"));
 return Good;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47CountyGroundTest, "S47.County.Ground",
 EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FS47CountyGroundTest::RunTest(const FString&)
{
 UWorld* Scene = nullptr;
 for (const auto& C : GEngine->GetWorldContexts())
  if (C.WorldType == EWorldType::Game && S47CountyMap::IsCountyE(C.World())) Scene = C.World();
 if (!TestNotNull(TEXT("Caliche_E game"), Scene)) return false;
 US47Main* Main = US47Main::Get(Scene);
 if (!TestTrue(TEXT("Active Freeform"),Main && Main->World && Main->Web && Main->Web->GetWorld()==Scene && Main->IsFreeform())) return false;
 auto* Drive = static_cast<FArrivalSaroDrive*>(Main->World->LegArea(TEXT("saro")));
 if (!TestTrue(TEXT("County leg"),Drive && Drive->CountyActive())) return false;
 AS47Web* Web = Main->Web.Get();
 int32 Hidden = 0, SkyOff = 0, Cross = 0;
 for (AActor* Actor : Scene->PersistentLevel->Actors)
 {
  if (!IsValid(Actor)) continue;
  if (Actor->ActorHasTag(TEXT("Caliche6B.Road_TownCross")))
  {
   ++Cross;
   TestTrue(TEXT("Caliche evening tint at live junction"), S47CountyMap::TownLightWeight(Web, S47Three::ToThree(Actor->GetActorLocation())) > .99);
  }
  if (Actor->ActorHasTag(TEXT("S47Pilot.Pilot.Sky")) && Actor->IsHidden()
      && Actor->GetRootComponent() && !Actor->GetRootComponent()->IsVisible()) ++SkyOff;
  if (Actor->IsHidden() && !Actor->GetActorEnableCollision() && Actor->Tags.ContainsByPredicate([](FName Id){return Id.ToString().StartsWith(TEXT("Caliche6B.Array."));})) ++Hidden;
 }
 TestEqual(TEXT("No town tint at SARO"), S47CountyMap::TownLightWeight(Web, FVector::ZeroVector), 0.);
 TestEqual(TEXT("Unique town marker"), Cross, 1);
 TestEqual(TEXT("Sky preview disabled"), SkyOff, 1);
 TestEqual(TEXT("All preview parts hidden"), Hidden, 108);
 TArray<UPrimitiveComponent*> Parts;
 Web->DishComponents(Parts);
 if (!TestEqual(TEXT("Live antenna groups"), Parts.Num(), 4)) return false;
 for (UPrimitiveComponent* Part : Parts)
 {
  auto* Live = Cast<UInstancedStaticMeshComponent>(Part);
  if (!TestTrue(TEXT("Visible articulated instances"), Live && Live->IsVisible() && !Live->bHiddenInGame && Live->GetInstanceCount()==27)) return false;
 }
 FString Profile;
 if (!TestTrue(TEXT("Isolated array smoke run"), FApp::IsUnattended() && FParse::Param(FCommandLine::Get(), TEXT("S47SmokeTest"))
     && FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Profile) && Profile.StartsWith(TEXT("/tmp/s47-ap2-case-"))
     && !Profile.Contains(TEXT("..")) && FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()), Profile))) return false;
 {
  // Only exercise motion in the disposable smoke process. Read back the actual drawn instances.
  Web->SnapDishes(23., 17.);
  TArray<FTransform> Poses;
  for (auto* Part : Parts)
   for (int32 I=0; I<27; ++I)
    if (!TestTrue(TEXT("Initial pose"), CastChecked<UInstancedStaticMeshComponent>(Part)->GetInstanceTransform(I, Poses.AddDefaulted_GetRef(), true))) return false;
  Web->SnapDishes(117., 58.);
  int32 N = 0, Rotated = 0;
  for (auto* Part : Parts)
  {
   auto* Live = CastChecked<UInstancedStaticMeshComponent>(Part);
   const bool bFixed = Live->GetStaticMesh()->GetName() == TEXT("SM_AnyDish_Base");
   for (int32 I=0; I<27; ++I)
   {
    FTransform Pose;
    if (!TestTrue(TEXT("Live pose"), Live->GetInstanceTransform(I, Pose, true))) return false;
    const auto& Old = Poses[N++];
    TestTrue(TEXT("Stationary axis"), Pose.GetLocation().Equals(Old.GetLocation(), .1));
    const bool bTurn = !Pose.GetRotation().Equals(Old.GetRotation(), .001);
    TestTrue(TEXT("Only moving parts rotate"), bTurn != bFixed);
    Rotated += int32(bTurn);
   }
  }
  TestEqual(TEXT("Turning components"), Rotated, 81);
  UE_LOG(LogS47World, Display, TEXT("S47 County rig test: hidden=%d moved=%d skyOff=%d town=%d"), Hidden, Rotated, SkyOff, Cross);
 }
 TSet<FName> Seen;
 int32 Asphalt = 0, Gravel = 0, Probes = 0;
 double MaxMiss = 0., Low = 1e9, High = -1e9, Moved = 0.;
 for (const auto& BandRef : Drive->County.Bands)
 {
  auto* Band = BandRef.Get();
  if (!Band || Band->GetFName() != TEXT("PilotPavement")) continue;
  const auto* Tag = Band->GetOwner()->Tags.FindByPredicate([](FName Id){return Id.ToString().StartsWith(TEXT("Caliche6B.Road_"));});
  if (!Tag || Seen.Contains(*Tag) || Band->GetInstanceCount()<1) { AddError(TEXT("Missing or repeated lane"));return false; }
  Seen.Add(*Tag);
  const int32 Mid = Band->GetInstanceCount()/2;
  for (int32 Index : {Mid/2, Mid, (Mid+Band->GetInstanceCount())/2})
  {
   FTransform T;
   if (!Band->GetInstanceTransform(Index,T,true)) { AddError(Tag->ToString());return false; }
   const FVector P = S47Three::ToThree(T.GetLocation());
   FCountyGround::FSample Contact;
   const bool bHit = Drive->County.Sample(P.X,P.Z,Contact);
   const double Y = Drive->Height(P.X,P.Z);
   const bool bBlocked = Drive->Blocked(P.X,P.Z);
   if (!bHit || !Contact.bPavement || bBlocked || !FMath::IsFinite(Y) || FMath::Abs(Y-P.Y) > .10)
    AddError(FString::Printf(TEXT("%s index %d: lane %.3f ground %.3f hit=%d road=%d blocked=%d"),
     *Tag->ToString(),Index,P.Y,Y,bHit,Contact.bPavement,bBlocked));
   MaxMiss = FMath::Max(MaxMiss,FMath::Abs(Y-P.Y));
   Low = FMath::Min(Low,Y); High = FMath::Max(High,Y); ++Probes;
   if (Index != Mid) continue;
   const auto Kind = Drive->Surface(P.X,P.Z).Kind;
   if (Kind == ES47SurfaceKind::Asphalt) ++Asphalt;
   if (Kind == ES47SurfaceKind::Gravel) ++Gravel;
   if (*Tag == TEXT("Caliche6B.Road_gate"))
   {
    // Advance the real controller against the live leg without moving the player's parked vehicle.
    const FVector Fwd = T.GetUnitAxis(EAxis::X);
    FS47DriveController Probe(nullptr,Drive);
    Probe.Place(P,FMath::Atan2(-Fwd.X,-Fwd.Y));
    for (int32 I=0;I<180;++I) Probe.Update(1./60.,{0.,.65},FVector2D::ZeroVector);
    Moved = FVector2D(Probe.Pos.X-P.X,Probe.Pos.Z-P.Z).Size();
   }
  }
 }
 UE_LOG(LogS47World,Display,TEXT("S47 County ground: roads=%d asphalt=%d gravel=%d probes=%d low=%.3f high=%.3f max_diff=%.4f moved=%.2f"),
  Seen.Num(),Asphalt,Gravel,Probes,Low,High,MaxMiss,Moved);
 TestEqual(TEXT("Road owners"),Seen.Num(),21);
 TestEqual(TEXT("Asphalt"),Asphalt,8);
 TestEqual(TEXT("Gravel"),Gravel,13);
 TestTrue(TEXT("Elevation span"), High-Low > 80.);
 TestTrue(TEXT("Drive controller moves on gate"), Moved>3.);
 TestTrue(TEXT("Missing ground blocks travel"), Drive->Blocked(10000.,10000.));
 if (FParse::Param(FCommandLine::Get(), TEXT("S47CountySites")))
 {
  AS47Walker* Player = Main->Player.Get();
  if (!TestNotNull(TEXT("Freeform walker"), Player)) return false;
  TMap<FString,AActor*> Sites;
  for (AActor* Actor : Scene->PersistentLevel->Actors)
  {
   if (!IsValid(Actor) || !FCountyGround::IsSite(Actor)) continue;
   for (FName Tag : Actor->Tags)
   {
    FString Name = Tag.ToString();
    if (!Name.RemoveFromStart(TEXT("S47County."))) continue;
    if (Sites.Contains(Name)) { AddError(TEXT("Repeated ID ")+Name); return false; }
    Sites.Add(Name,Actor);
   }
  }
  auto Top = [](const AActor* Part) { return (Part->GetActorLocation().Z + 50.*Part->GetActorScale3D().Z)*.01; };
  int32 Open = 0;
  const double OriginalFloor = Player->FloorY;
  auto Passage = [&](const FString& DoorName, const FString& FloorName)
  {
   auto* Door = Sites.FindRef(DoorName);
   auto* Floor = Sites.FindRef(FloorName);
   if (!Door || !Floor) { AddError(TEXT("No door/floor: ") + DoorName + TEXT("/") + FloorName); return; }
   const FVector At = S47Three::ToThree(Door->GetActorLocation());
   Player->FloorY = Top(Floor);
   const double Surface = Player->GroundAt(At.X,At.Z,Player->FloorY);
   if (!Player->Walkable(At.X,At.Z) || !Main->World->OnLand(At.X,At.Z) || FMath::Abs(Surface-Player->FloorY)>.03)
   {
    AddError(FString::Printf(TEXT("%s blocked or wrong floor at %s expected %.3f measured %.3f"),
     *DoorName,*At.ToString(), Player->FloorY,Surface));
    return;
   }
   ++Open;
  };
  for (auto Id : {TEXT("E1a"),TEXT("E1b"),TEXT("E2"),TEXT("E3"),TEXT("E4")})
   Passage(FString(TEXT("Town.Cinema.Header."))+Id,TEXT("Town.Cinema.Floor"));
  for (auto Id : {TEXT("E1"),TEXT("E2"),TEXT("E3")})
  {
   Passage(FString(TEXT("Town.Sheriff.Header."))+Id,TEXT("Town.Sheriff.Floor"));
   Passage(FString(TEXT("Town.School.Header."))+Id,TEXT("Town.School.Floor"));
  }
  Passage(TEXT("Town.School.Header.E4"),TEXT("Town.School.Basement.Floor"));
  for (auto Id : {TEXT("D01"),TEXT("D02"),TEXT("D03"),TEXT("D04"),TEXT("D05")})
   Passage(FString(TEXT("Town.Diner.Header."))+Id,TEXT("Town.Diner.Floor"));
  for (const FString Place : {TEXT("Town.Church"),TEXT("Ranch.House"),TEXT("TrailerPark.Home01"),TEXT("oldPump.Shed"),
                              TEXT("loneTrailer.Trailer"),TEXT("testSite.Control"),TEXT("Motel.Office")})
   for (auto Side : {TEXT(".North.Header1"),TEXT(".South.Header1")}) Passage(Place+Side, Place+TEXT(".Floor"));
  Passage(TEXT("Motel.Wing.Header.Room06Front"),TEXT("Motel.Wing.Floor"));
  Passage(TEXT("Motel.Wing.Header.Room06Rear"),TEXT("Motel.Wing.Floor"));
  Passage(TEXT("Farm.House.S1_south.Header0"),TEXT("Farm.House.Floor"));
  Passage(TEXT("Farm.House.S1_north.Header0"),TEXT("Farm.House.Floor"));
  int32 Steps = 0;
  if (auto* Bottom = Sites.FindRef(TEXT("Town.School.S2.Landing")))
  {
   Player->FloorY = Top(Bottom);
   for (int32 I=17; I>=1; --I)
   {
    const FString Name = FString::Printf(TEXT("Town.School.S2.Run.%02d"),I);
    AActor* Step = Sites.FindRef(Name);
    if (!Step) { AddError(Name); break; }
    const FVector At = S47Three::ToThree(Step->GetActorLocation());
    const double Actual = Player->GroundAt(At.X,At.Z,Player->FloorY);
    if (!Player->Walkable(At.X,At.Z) || FMath::Abs(Actual-Top(Step))>.02)
    { AddError(FString::Printf(TEXT("%s blocked or wrong floor %.3f vs %.3f"),*Name, Actual, Top(Step))); break; }
    Player->FloorY = Actual;
    ++Steps;
   }
  }
  TestEqual(TEXT("Exterior stair treads"),Steps,17);
  TestEqual(TEXT("Clear thresholds"),Open,35);
  auto* Wall = Sites.FindRef(TEXT("Town.Diner.West.End"));
  auto* Floor = Sites.FindRef(TEXT("Town.Diner.Floor"));
  if (Wall && Floor)
  {
   const FVector At = S47Three::ToThree(Wall->GetActorLocation());
   Player->FloorY = Top(Floor);
   TestFalse(TEXT("Wall blocks feet"),Player->Walkable(At.X,At.Z));
   TestTrue(TEXT("Fallback parking probe blocked"),Drive->Blocked(At.X,At.Z));
   const auto* Vehicle = Main->World->SaroTruck();
   if (TestNotNull(TEXT("Jeep"),Vehicle))
    for (double Heading : {0., .82})
     TestTrue(TEXT("Wall blocks oriented Jeep"), Drive->County.SiteBlocked(At.X,At.Z,Top(Floor), Vehicle->HalfWidth(),1.96,Heading,Vehicle->HalfLength()));
  }
  else AddError(TEXT("Missing diner wall or floor"));
  int32 Tracks=0, Pads=0, Apron=0;
  // Ground contract at the centres of the actual editable pieces from the
  // outer gate to the garage. No movement, save writes or interaction calls.
  for (const auto& Ref : Drive->County.Bands)
  {
   const auto* Band=Ref.Get();
   if (!Band || Band->GetFName()!=TEXT("GarageGravel")) continue;
   FVector Previous=FVector::ZeroVector;
   for (int32 I=0;I<Band->GetInstanceCount();++I)
   {
    FTransform T;
    if (!Band->GetInstanceTransform(I,T,true)) {AddError(TEXT("Lost approach piece"));continue;}
    const FVector V=S47Three::ToThree(T.GetLocation());
    if (I && FVector::Dist(Previous,V)>2.05) AddError(TEXT("Disconnected driveway"));
    Previous=V;
    const double Walk=Player->GroundAt(V.X,V.Z,V.Y), Ride=Drive->Height(V.X,V.Z);
    if (FMath::Abs(V.Y-Walk)>.025 || FMath::Abs(V.Y-Ride)>.025 || Drive->Surface(V.X,V.Z).Kind!=ES47SurfaceKind::Gravel)
     AddError(FString::Printf(TEXT("Approach %d at %s foot=%.3f cab=%.3f"),I,*V.ToString(),Walk,Ride));
    else ++Apron;
   }
  }
  TestEqual(TEXT("Complete driveway from garage to gate"),Apron,69);
  UE_LOG(LogS47World,Display,TEXT("S47 County approach checked=%d"),Apron);
  for (const auto& Track : Drive->County.Spurs)
  {
   if (!Track.IsValid()) { AddError(TEXT("Detached field spur")); continue; }
   for (const double K : {-.4,0.,.4})
   {
    const FVector V=S47Three::ToThree(Track->GetComponentTransform().TransformPosition(FVector(100.*K,0.,0.)));
    FCountyGround::FSample S;
    if (Drive->County.Sample(V.X,V.Z,S) && S.Surface.Kind==ES47SurfaceKind::Gravel && FMath::Abs(S.Height-V.Y)<.012) ++Tracks;
    else AddError(TEXT("No gravel contact at ")+V.ToString());
   }
  }
  if (AActor* Deck=Sites.FindRef(TEXT("testSite.Pad.Slab")))
  {
   const FVector Center=S47Three::ToThree(Deck->GetActorLocation());
   double Last=0;
   for (int32 I=-28;I<=18;++I)
   {
    const double Height=Drive->Height(Center.X+I,Center.Z);
    if ((I>-28 && FMath::Abs(Height-Last)>.18) || (I==0 && FMath::Abs(Height-Top(Deck))>.012)
       || Drive->Blocked(Center.X+I,Center.Z) || !Main->World->SaroTruck()
       || Drive->County.SiteBlocked(Center.X+I,Center.Z,Height,Main->World->SaroTruck()->HalfWidth(),
           1.96,UE_DOUBLE_PI*.5,Main->World->SaroTruck()->HalfLength()))
     AddError(FString::Printf(TEXT("Drive deck x=%d height=%.3f previous=%.3f"),I,Height,Last));
    else ++Pads;
    Last=Height;
   }
  }
  TestEqual(TEXT("All gravel strips"),Tracks,12);
  TestEqual(TEXT("Continuous west to east crossing"),Pads,47);
  UE_LOG(LogS47World,Display,TEXT("S47 County tracks=%d deck=%d"),Tracks,Pads);
  Player->FloorY = OriginalFloor;
  UE_LOG(LogS47World, Display,TEXT("S47 County sites: ids=%d clear=%d stairs=%d"),Sites.Num(),Open,Steps);
  if (!HasAnyErrors() && Floor && FParse::Param(FCommandLine::Get(), TEXT("S47CountyStreetView")))
  {
   const FVector At = S47Three::ToThree(Floor->GetActorLocation());
   Player->FloorY = Top(Floor);
   Player->Place(At.X-11.,At.Z-16.,FMath::Atan2(-11.,-16.));
   TestTrue(TEXT("Street camera on foot"), Player->Walkable(Player->Pos.X, Player->Pos.Z));
  }
 }
 return !HasAnyErrors();
}
#endif
