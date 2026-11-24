#include "S47SaroInterior.h"

#include "S47Web.h"
#include "S47SaroToilet.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace S47SaroInterior
{
namespace
{
 // Annex.ts: north skirting ends at z=4.83; south skirting begins at z=6.575.
 // The original walk rectangle (5.05..6.35) unnecessarily discarded 0.445 m.
 // Leave small measured setbacks from both skirts, without crossing either wall.
 constexpr double CorridorMinX = -5.75, CorridorMaxX = 1.75;
 constexpr double CorridorMinZ = 4.84, CorridorMaxZ = 6.57;
 constexpr double WalkerRadius = .27;
 const TCHAR* CorridorPath = TEXT("annex.zone.corridor");

 bool IsCorridor(const FS47Area& R, double MinZ, double MaxZ)
 {
  return R.bValid && FMath::IsNearlyEqual(R.MinX, CorridorMinX, 1e-6) &&
   FMath::IsNearlyEqual(R.MaxX, CorridorMaxX, 1e-6) &&
   FMath::IsNearlyEqual(R.MinZ, MinZ, 1e-6) && FMath::IsNearlyEqual(R.MaxZ, MaxZ, 1e-6);
 }
}

bool Build(AS47Web* W)
{
 if (!W || !W->IsLoaded() || FParse::Param(FCommandLine::Get(), TEXT("S47SaroInteriorOff")) ||
     FParse::Param(FCommandLine::Get(), TEXT("S47PropsOff"))) return false;
 if (W->Handle(TEXT("annex.group")) < 0 || W->Handle(TEXT("annex.interior")) < 0) return false;
 const FS47Area Old = W->Rect(CorridorPath);
 if (!IsCorridor(Old, 5.05, 6.35) && !IsCorridor(Old, CorridorMinZ, CorridorMaxZ))
 {
  UE_LOG(LogTemp, Warning, TEXT("S47: SARO corridor correction skipped: original bounds differ"));
  return false;
 }
 FS47Area Bounds = Old; Bounds.MinZ = CorridorMinZ; Bounds.MaxZ = CorridorMaxZ;
 // All four exported references name this rectangle. No append/reorder:
 // existing door.Zone indices and closed/open/restore semantics retain their identity.
 if (!W->SetWalkZoneBounds(TEXT("saro"), TEXT("corridor"), Bounds,
     {TEXT("annex.zone.corridor"), TEXT("annex.zones[1]"), TEXT("world.d.player.zones[10]"), TEXT("world.d.saro.zones[10]")}))
 {
  UE_LOG(LogTemp, Warning, TEXT("S47: SARO corridor correction skipped: walk zone/aliases disagree"));
  return false;
 }
 const bool bVending = W->RecessSaroVending(true);
 const bool bLighting = W->RehouseSaroCorridorLights(true);
 if (!bLighting) UE_LOG(LogTemp, Warning, TEXT("S47: native corridor fixture rehouse pending: geometry/slots/drivers differ"));
 if (!bVending)
  UE_LOG(LogTemp, Warning, TEXT("S47: SARO vending relocation skipped: bay/object/item/collider/light contract differs; original retained"));
 UE_LOG(LogTemp, Display, TEXT("S47: SARO corridor candidate walk width=%.3fm centre travel=%.3fm; vending relocation=%s; original use/photo/power identities retained"),
  CorridorMaxZ - CorridorMinZ, CorridorMaxZ - CorridorMinZ - 2 * WalkerRadius, bVending ? TEXT("APPLIED") : TEXT("PENDING"));
 return true;
}

bool ContainsPassingBay(AS47Web* W, const FVector& P)
{
 if (!W || !W->IsLoaded() || W->Area() != TEXT("saro") || P.Y < -2 || P.Y > 4) return false;
 // Validate the actual native zone, never expand the full old corridor rectangle
 // across the unchanged west records wall. Only the new eastern bay is added.
 int32 Bays = 0; bool bBay = false, bThreshold = false;
 for (const FS47Rect& R : W->ZonesMutable(TEXT("saro")))
 {
  if (R.Id == TEXT("office:passingBayZone"))
  {
   ++Bays;
   bBay = R.bEnabled && FMath::IsNearlyEqual(R.MinX, -.82, 1e-6) && FMath::IsNearlyEqual(R.MaxX, 1.77, 1e-6) &&
    FMath::IsNearlyEqual(R.MinZ, 5.70, 1e-6) && FMath::IsNearlyEqual(R.MaxZ, 7.10, 1e-6);
  }
  if (R.Id == TEXT("office:thresholdZone"))
   bThreshold = R.bEnabled && FMath::IsNearlyEqual(R.MinX, -.08, 1e-6) && FMath::IsNearlyEqual(R.MaxX, 1, 1e-6) &&
    FMath::IsNearlyEqual(R.MinZ, 5.70, 1e-6) && FMath::IsNearlyEqual(R.MaxZ, 8.0, 1e-6);
 }
 if (Bays != 1 || !bBay) return false;
 const bool bInBay = P.X >= -.82 && P.X <= 1.77 && P.Z >= CorridorMaxZ && P.Z <= 7.10;
 // The open aperture also bridges the 20cm wall depth before Office::Contains.
 // Keep that genuine room-entry boundary unchanged for bEntered/story facts.
 const bool bInAperture = bThreshold && P.X >= -.08 && P.X <= 1 && P.Z >= 7.10 && P.Z <= 7.30;
 if (!bInBay && !bInAperture) return false;
 for (const FS47Rect& C : W->CollidersMutable(TEXT("saro")))
  if (C.bEnabled && P.X > C.MinX && P.X < C.MaxX && P.Z > C.MinZ && P.Z < C.MaxZ) return false;
 return true;
}

bool Audit(AS47Web* W, TArray<FString>& Lines)
{
 if (!W) return false;
 bool bSemantic = true;
 for (const TCHAR* Path : {CorridorPath, TEXT("annex.zones[1]"), TEXT("world.d.player.zones[10]"), TEXT("world.d.saro.zones[10]")})
  bSemantic &= IsCorridor(W->Rect(Path), CorridorMinZ, CorridorMaxZ);
 int32 Count = 0; bool bWalk = false;
 for (const FS47Rect& R : W->ZonesMutable(TEXT("saro"))) if (R.Id == TEXT("corridor"))
 {
  ++Count;
  bWalk = R.bEnabled && FMath::IsNearlyEqual(R.MinX, CorridorMinX, 1e-6) &&
   FMath::IsNearlyEqual(R.MaxX, CorridorMaxX, 1e-6) && FMath::IsNearlyEqual(R.MinZ, CorridorMinZ, 1e-6) &&
   FMath::IsNearlyEqual(R.MaxZ, CorridorMaxZ, 1e-6);
 }
 const bool bBounds = bSemantic && bWalk && Count == 1;
 Lines.Add(FString::Printf(TEXT("SARO corridor bounds %s: zone+four semantic aliases, width %.3fm, radius %.3fm, centre travel %.3fm"),
  bBounds ? TEXT("PASS") : TEXT("FAIL"), CorridorMaxZ - CorridorMinZ, WalkerRadius, CorridorMaxZ - CorridorMinZ - 2 * WalkerRadius));
 const FS47Obj Machine = W->Obj(TEXT("annex.objs.vending"));
 const bool bMoved = Machine && Machine.WorldPosition().Equals(FVector(1.35, 0, 6.55), .0001) && W->RecessSaroVending(false);
 Lines.Add(FString::Printf(TEXT("SARO vending coupled relocation %s: original group/item/photo, collider+alias, physical screen light and annex pool slot2; north clearance=1.310m, centre travel=.770m"),
  bMoved ? TEXT("PASS") : TEXT("FAIL")));
 const bool bBay = ContainsPassingBay(W, FVector(.47, 0, 6.8)) && !ContainsPassingBay(W, FVector(-1.2, 0, 6.9)) &&
  !ContainsPassingBay(W, FVector(1.35, 0, 6.8));
 Lines.Add(FString::Printf(TEXT("SARO passing bay semantics %s: new clear eastern bay indoors, unchanged records wall and vending volume excluded"), bBay ? TEXT("PASS") : TEXT("FAIL")));
 Lines.Add(TEXT("SARO interior candidate: physical route, existing-save restore and rendered geometry require runtime verification"));
 const bool bLighting = W->RehouseSaroCorridorLights(false);
 Lines.Add(FString::Printf(TEXT("SARO corridor physical lighting %s: two existing tube drivers, original pool suppression/power/flicker retained"),bLighting?TEXT("PASS"):TEXT("FAIL")));
 return bBounds && bMoved && bBay && bLighting;
}

// ---- ROOM-VIS-20261124: the doorways' bands (S47SaroInterior.h) ----
namespace
{
 TAutoConsoleVariable<int32> CVarRoomVisBands(TEXT("s47.saro.RoomVisBands"), 1,
  TEXT("ROOM-VIS-20261124: 1 (default) the annex interior is drawn in every annex door's band (the opening, its reveal and .35 m into both rooms); 0 only in the zones, as up to 0.9.201 (the restroom's doorway at x 1.75..2.0 then hides it)"));
 using S47SaroToilet::WallX0; using S47SaroToilet::RoomX0; using S47SaroToilet::DoorZ0; using S47SaroToilet::DoorZ1;
 constexpr double BandMargin = .35;
 // Only where the zones leave a gap or hang on a condition: the restroom (the corridor's zone ends .25 m short of its end wall; the
 // doorway counts only with the leaf open past .3) and the office (its aperture counts only with the passing bay's contract and no
 // collider on the point). The south, records and exit doors have zones of their own right through their openings (the self-test
 // checks all five).
 const FDoorBand Bands[] = {
  { TEXT("restroom"), WallX0 - BandMargin, RoomX0 + BandMargin, DoorZ0 - .05, DoorZ1 + .05 },
  { TEXT("office"), -.08, 1.0, 7.20 - .10 - BandMargin, 7.20 + .10 + BandMargin },
 };
}

TConstArrayView<FDoorBand> DoorBands() { return MakeArrayView(Bands); }

bool BandsOn() { return CVarRoomVisBands.GetValueOnGameThread() != 0; }

const TCHAR* DoorBandAt(double X, double Z)
{
 for (const FDoorBand& B : Bands) if (X >= B.X0 && X <= B.X1 && Z >= B.Z0 && Z <= B.Z1) return B.Id;
 return nullptr;
}

bool InteriorDrawnAt(double X, double Z, TConstArrayView<FBox2D> Inside, bool bBands)
{
 for (const FBox2D& R : Inside) if (X >= R.Min.X && X <= R.Max.X && Z >= R.Min.Y && Z <= R.Max.Y) return true;
 return bBands && DoorBandAt(X, Z) != nullptr;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 auto Check = [&](bool b, const FString& What) { bOk &= b; Lines.Add(FString::Printf(TEXT("SARO room vis %s: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); };
 using namespace S47SaroToilet;
 auto R = [](double X0, double X1, double Z0, double Z1) { return FBox2D(FVector2D(X0, Z0), FVector2D(X1, Z1)); };
 // US47Main's inside zones at SARO with every door open (the export's rects, the corrected corridor, FS47Office::Contains, the passing
 // bay and its aperture, S47SaroToilet::Contains, room.bounds with the south door open, the stoop with the exit open)
 const FBox2D Inside[] = {
  R(-2.88, -1.92, 3.6, 5.8), R(CorridorMinX, CorridorMaxX, CorridorMinZ, CorridorMaxZ), R(-4.38, -3.42, 5.6, 7.7), R(-5.75, -1.25, 7.05, 10.25),
  R(-6.9, -5, 5.25, 6.15), R(-.82, 1.77, 7.30, 10.31), R(-.82, 1.77, CorridorMaxZ, 7.10), R(-.08, 1, 7.10, 7.30),
  R(RoomX0 - .02, RoomX1, RoomZ0, RoomZ1), R(WallX0, RoomX0 - .02 - 1e-6, DoorZ0, DoorZ1), R(-5.75, 5.75, -4.22, 4.22), R(-7.75, -6, 4.75, 6.65),
 };
 // the annex doors: the opening's middle and the way through it (1, 0) along x or (0, 1) along z
 struct FDoor { const TCHAR* Id; FVector2D Mid, Through; };
 const FDoor Doors[] = {
  { TEXT("restroom"), FVector2D((WallX0 + RoomX0) * .5, (DoorZ0 + DoorZ1) * .5), FVector2D(1, 0) },
  { TEXT("southDoor"), FVector2D(-2.40, (4.22 + CorridorMinZ) * .5), FVector2D(0, 1) },
  { TEXT("recordsDoor"), FVector2D(-3.90, (CorridorMaxZ + 7.05) * .5), FVector2D(0, 1) },
  { TEXT("exitDoor"), FVector2D(-5.875, 5.70), FVector2D(1, 0) },
  { TEXT("officeDoor"), FVector2D(.46, 7.20), FVector2D(0, 1) },
 };
 int32 LegacyMiss = 0; FString LegacyAt;
 for (const FDoor& D : Doors)
 {
  const FVector2D Along(D.Through.Y, D.Through.X);
  FString Miss;
  for (const double T : { -.3, 0., .3 })
   for (const double S : { -.3, 0., .3 })
   {
    const FVector2D P = D.Mid + D.Through * T + Along * S;
    if (!InteriorDrawnAt(P.X, P.Y, Inside, true)) Miss += FString::Printf(TEXT(" (%.2f %.2f)"), P.X, P.Y);
    if (!InteriorDrawnAt(P.X, P.Y, Inside, false)) { ++LegacyMiss; LegacyAt += FString::Printf(TEXT(" %s(%.2f %.2f)"), D.Id, P.X, P.Y); }
   }
  Check(Miss.IsEmpty(), FString::Printf(TEXT("%s: the eye in the opening and .3 m to either side draws the interior%s"), D.Id, Miss.IsEmpty() ? TEXT("") : *(TEXT(", not at") + Miss)));
 }
 // the bug as it was: without the bands the restroom's threshold (x 1.85, a step short of its end wall) drew nothing
 Check(!InteriorDrawnAt(1.85, 5.70, Inside, false) && LegacyMiss > 0 && LegacyAt.Contains(TEXT("restroom")),
  FString::Printf(TEXT("without the bands the doorways leave %d of 45 eyes undrawn:%s"), LegacyMiss, *LegacyAt));
 // the bands stay indoors: east of the restroom's outer wall, south of it in the yard, and the yard east of the corridor's end
 Check(!InteriorDrawnAt(4.70, 5.70, Inside, true) && !InteriorDrawnAt(3.30, 7.40, Inside, true) && !InteriorDrawnAt(2.15, 4.40, Inside, true) && DoorBandAt(2.15, 5.70) != nullptr,
  TEXT("the bands do not reach outside (x 4.70 east of the restroom, z 7.40 south of it, z 4.40 north of its door)"));
 return bOk;
}
}
