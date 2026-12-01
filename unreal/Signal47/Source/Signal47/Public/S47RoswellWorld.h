#pragma once

#include "CoreMinimal.h"

class US47Main;
class UPrimitiveComponent;
class UBoxComponent;
class UStaticMesh;
struct FS47Rect;
struct FCollisionQueryParams;

// Feet and paths use Three metres, Y up. The roof is a separate supported layer,
// never a destination which a ground agent may reach by climbing an invisible edge.
class SIGNAL47_API FS47RoswellWorld
{
public:
 struct FPoint
 {
  FString Id;
  FVector Pos = FVector::ZeroVector;
  bool bCover = false, bRoof = false, bWindow = false;
 };

 ~FS47RoswellWorld();
 // DOOR-FLOOR-20261127: whether -S47AlienDoorTest runs (its diagnostics only then)
 static bool DoorTestOn();
 void Init(US47Main* Main);
 // Only the group's own bodies belong here. Doors and structural proxies still block.
 TArray<TWeakObjectPtr<UPrimitiveComponent>> IgnoredComponents;
 static constexpr double Radius = .22, Height = 1.20, MaxStep = .24;

 TOptional<double> Floor(const FVector& NearFoot) const;
 // STALL-ROUTES-20261125: Floor, and when there is none near this height (s47.alien.RoswellLiftGround), Floor near the ground the
 // place says is here (its props' floor, the land, SARO's floor); the roof layer as Floor
 TOptional<double> FloorOrGround(const FVector& NearFoot) const;
 // How the last Path call ended (a fixed text: "complete native route", "native query budget", "no complete graph route", ...), by
 // which way ("direct", "shared", "graph") and with how many of its native queries (the path test says them)
 const TCHAR* LastPathOutcome() const { return LastOutcome; }
 const TCHAR* LastPathMethod() const { return LastMethod; }
 int32 LastPathQueries() const { return LastQueries; }
 // PATH-TEST2-20261125: how the shared way fared in the last Path call ("not offered", "no grid", "no firm way on the grid", "proved,
 // sampled", "a leg refused at x z: <why>", "query budget", ...), for the path test
 FString LastPathShared() const;
 // Project a proposed horizontal microstep onto its measured support BEFORE
 // the brain commits its position. A bool-only collision callback cannot plant Y.
 TOptional<FVector> GroundedStep(const FVector& From, const FVector& Desired) const;
 bool IsStandable(const FVector& Foot) const;
 // ROSWELL-HITS2-20261125: why IsStandable refuses Foot (nullptr: it may stand there; the same tests in the same order, uncached); for a
 // capsule that meets something, StandHit() says what (as the shared way's "leg refused" line does)
 const TCHAR* StandWhy(const FVector& Foot) const;
 FString StandHit() const { return DescribeBlock(); }
 bool MoveAllowed(const FVector& From, const FVector& To) const;
 // SARO-RAMP-20261126: why the last MoveAllowed refused, and where (which 0.2 m step, the point, the floor there; what the capsule met
 // when that was the refusal, else "no capsule hit in this call": the door test's old "hit N175" line was a hit left from an earlier sweep)
 FString MoveWhy() const;
 // SARO-RAMP-20261126: why the last GroundedStep refused (its own tests, then MoveWhy's), for the doorway turn-back line
 FString StepWhy() const;
 // Empty means no complete physical route; no partial/direct fallback is supplied.
 TArray<FVector> Path(const FVector& From, const FVector& To) const;
 bool ClearSight(const FVector& Eye, const FVector& Target) const;
 // PLAY-31-19: where a body that no longer stands where a body may stand (a door shut on it, an opened leaf over it, the doorway's
 // walk zone shut) may stand nearest, within Reach, the way back (BackYaw) first (FS47RoswellBrain::NearestFree), and Extra too (the
 // group's: no other body there). The way out crosses no walk box but what it stands in, and no solid short of what touches it.
 // Bounded as a route is (the planning budget); empty when nothing is near enough.
 TOptional<FVector> FreeFrom(const FVector& At, double BackYaw, double Reach, TFunctionRef<bool(const FVector&)> Extra) const;
 TArray<FPoint> Candidates(const FVector& Near, const FString& Scene, bool bRoof = false) const;
 // DOOR-FLOOR-20261127: Support's trace over a doorway's way through (1 cm along Axis, 4 cm across), the spans without floor (test log)
 FString FloorScan(const FVector2D& Centre, const FVector2D& Axis, double HalfAlong, double HalfAcross, double Y) const;

private:
 US47Main* M = nullptr;
 mutable TWeakObjectPtr<UBoxComponent> RoofQuery;
 mutable TWeakObjectPtr<UStaticMesh> VerifiedRoofMesh;
 mutable FTransform VerifiedRoofTransform;
 bool EnsureRoofSupport() const;
 // Cache only inside one synchronous Path call. Physical movement never consults it.
 mutable bool bPlanning = false;
 mutable int32 PlanningQueries = 0;
 mutable bool bPlanningExhausted = false;
 mutable TMap<FIntVector, TOptional<double>> PlanningSupport;
 mutable TMap<FIntVector, bool> PlanningStand;
 mutable const TCHAR* LastOutcome = TEXT("none");
 mutable const TCHAR* LastMethod = TEXT("none");
 mutable int32 LastQueries = 0;
 mutable const TCHAR* LastShared = TEXT("not offered");
 mutable FVector2D LastSharedAt = FVector2D::ZeroVector;
 mutable int32 LastSharedQueries = 0;
 // ROSWELL-SWEEP-20261125: what the capsule last hit (BodyClear records every refusal; the shared way says it in its "leg refused"
 // line), and how many side steps the shared way took round something the grid cannot see (s47.alien.RoswellSweepFix)
 mutable TWeakObjectPtr<UPrimitiveComponent> BlockComp;
 mutable FVector BlockAt = FVector::ZeroVector, BlockNormal = FVector::ZeroVector, BlockFoot = FVector::ZeroVector;
 mutable bool bBlockPenetrating = false;
 mutable int32 BlockSerial = 0;
 mutable const TCHAR* LastMoveWhy = nullptr;
 mutable FVector LastMoveAt = FVector::ZeroVector;
 mutable double LastMoveFloor = 0;
 mutable int32 LastMoveStep = 0, LastMoveSteps = 0, LastMoveSerial = -1;
 mutable const TCHAR* LastStepWhy = nullptr;
 mutable FVector LastStepAt = FVector::ZeroVector;
 mutable double BlockDepth = 0;
 mutable FString LastSharedHit;
 mutable int32 LastSharedSteps = 0;
 FString DescribeBlock() const;
 bool NativeQueryAllowed() const;
 bool RoofLayer(const FVector& P) const;
 bool InRoof(const FVector& P) const;
 bool GroundAllowed(const FVector& P) const;
 bool BodyClear(const FVector& From, const FVector& To) const;
 TOptional<double> Support(const FVector& P) const;
 // DOOR-FLOOR-20261127 (s47.alien.DoorFloor): whether A..B comes within 0.6 m of a doorway's walk zone of this area (read once for it), and
 // why MoveAllowed's 0.2 m steps from From to To would find no floor or sole support (nullptr: supported; its sweep aside)
 bool ByDoor(const FVector& A, const FVector& B) const;
 void ReadDoorRects() const;
 // PLAY-1127-D (s47.alien.DoorThresholds): a walk zone of the area that a building's own code made as a doorway's threshold (S47SaroToilet's
 // saroToilet:threshold, S47Office's office:thresholdZone; no door of the web, so DoorStates never had them) is a doorway's walk zone too
public:
 // The ids taken: exactly saroToilet:threshold and office:thresholdZone, or any id ending ":threshold" or ":thresholdZone".
 static bool CodeThreshold(const FString& ZoneId);
 /** Its way through: along x when the zone is at least as long in x as in z (as ReadDoorRects reads a web door's zones). */
 static bool ThresholdAlongX(double MinX, double MaxX, double MinZ, double MaxZ) { return MaxX - MinX >= MaxZ - MinZ; }
 /** What ReadDoorRects adds for an area's zones (on or off): each code-built threshold's rect (MinX, MaxX, MinZ, MaxZ) and its way
  *  through; nothing when bOn is false (s47.alien.DoorThresholds 0). Pure. */
 static void ThresholdRects(const TArray<FS47Rect>& Zones, bool bOn, TArray<FVector4>& OutRects, TArray<uint8>& OutAlongX);
 /** Integration review 1 Dec (perf): ThresholdRects in two steps, so ReadDoorRects reads the ids only when the zone list changes: the
  *  indices of the code-built thresholds (none when bOn is false), and their rects and ways through as they stand now. Pure. */
 static void ThresholdIndices(const TArray<FS47Rect>& Zones, bool bOn, TArray<int32>& OutIdx);
 static void ThresholdRectsAt(const TArray<FS47Rect>& Zones, const TArray<int32>& Idx, TArray<FVector4>& OutRects, TArray<uint8>& OutAlongX);
private:
 bool DoorZoneAt(const FVector& P, double Pad = 0., bool* bAlongX = nullptr) const; // (P within Pad of a doorway's walk zone; its way through)
 FCollisionQueryParams FloorQuery() const; // (Support's query: the group's ignores and the annex's three look boxes)
 mutable uint64 DoorRectFrame = 0;
 mutable TArray<uint8> DoorRectAlongX;
 const TCHAR* StepsWhy(const FVector& From, const FVector& To) const;
 const TCHAR* StartWhy(const FVector& From, const FVector& To) const; // (the first 0.2 m every cm: walk ground and rects, no query)
 mutable FString DoorRectArea;
 mutable FString LastMoveFloorHit, LastStepFloorHit; // (FloorHit, on a live refusal for no floor)
 FString FloorHit(const FVector& P) const;
 mutable TArray<FVector4> DoorRects; // (MinX, MaxX, MinZ, MaxZ)
 // (integration review 1 Dec, perf: the thresholds' indices in the area's zone list, read again only when that list or its area changes)
 mutable TArray<int32> ThresholdIdx;
 mutable const FS47Rect* ThresholdKeyData = nullptr;
 mutable int32 ThresholdKeyNum = -1;
 mutable FString ThresholdKeyArea;
 mutable uint32 ThresholdKeyIds = 0; // (ZoneIdsKey: the ids' storage and lengths, no characters read)
public:
 /** Pure, cheap: a key of a zone list's ids from each id's storage address and length (no characters read), so a list built again in
  *  the same storage with the same length still reads as changed. */
 static uint32 ZoneIdsKey(const TArray<FS47Rect>& Zones);
private:
 double ExpectedGround(double X, double Z, double Fallback) const;
 TArray<FS47Rect> Blocks(bool bRoof) const;
};
