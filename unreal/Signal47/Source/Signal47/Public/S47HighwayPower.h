#pragma once
#include "CoreMinimal.h"
class AS47Web;
namespace S47HighwayPower
{
 struct FStatus
 {
  bool bReady = false;
  int32 MainPoles = 0, SpurPoles = 0, WireSegments = 0;
  int32 RemovedOverheadTriangles = 0, PreservedWireTriangles = 0;
  int32 RemovedWalkBlocks = 0, RemovedDriveBlocks = 0;
  int32 RemovedOutsidePowerSegments = 0, PreservedOutsideFenceSegments = 0;
  int32 SaroMainWithin100m = 0, SaroServicePoles = 0, SaroTotalWithin100m = 0;
  // POLE-FIX-20261124 (s47.look.PoleFix, read once when the line is built)
  bool bPoleFix = false, bTrafoPole = false;
  int32 Guys = 0, Seats = 0;
 };
 SIGNAL47_API FStatus Status(const AS47Web* Web);

 // POLE-FIX-20261124 (Tom 24 Nov, pole-1935.jpg: "power pole with light stands in the air and is missing wires"). The pole with the street
 // lamp by the STATION 01 sign is FS47FarmNight's trafo lamp pole: it was made alone, at a height set by hand (y -1: the ray that was to
 // measure it found nothing in 0.9.203's log), with no wire to anything. s47.look.PoleFix 1 (default): every pole of the roadside line
 // stands on the land under it as it is now (Freeform's relief included: seated again when the land changes), its foot 1.5 m in the
 // ground and its crossarm where it was; the trafo lamp pole is one of the line's, tapped off the nearest highway pole (three conductors
 // and a neutral); the dead ends of a run hold a down-guy; the main line carries a neutral under its crossarm. 0: as before.
 SIGNAL47_API bool PoleFixWanted();
 inline constexpr double Top = 9.75, OldSink = .4, Bury = 1.5, NeutralDrop = 1.9, ArmOverGround = 8.7;
 /** Z scale for a pole set Bury deep with its crossarm (Top over the ground) where OldSink had it. */
 SIGNAL47_API double Stretch();
 /** Road-local foot of the trafo lamp pole (FS47FarmNight::TrafoLampWorld), x and z. */
 SIGNAL47_API FVector2D TrafoXZ();

 struct FPole
 {
  FString Id;
  FVector Foot = FVector::ZeroVector;   // road-local; y: where it meets the ground
  double Yaw = 0, CenterZ = 0;
  bool bSpurMesh = false, bInsulators = true, bEnd = false;
  int32 Links = 0;                      // spans of conductors to other poles (or to a structure)
  int32 Guy = -1;                       // index in Guys
  FString SeatAllowed;                  // why it may stand off the terrain function (SARO's authored lot)
  FString GuyAllowed;                   // why a dead end may stand without a down-guy
 };
 struct FGuy { int32 Pole = -1; FVector From = FVector::ZeroVector, Anchor = FVector::ZeroVector; };
 struct FLayout
 {
  bool bFix = false, bSubstation = false, bTrafo = false;
  TArray<FVector> Main;
  int32 SaroSource = 0, TrafoMain = -1;
  TArray<TArray<FVector>> Spurs;
  FVector Trafo = FVector::ZeroVector;
  TArray<FPole> Poles;
  TArray<FGuy> Guys;
  double TapSpan = 0, TapSag = 0;
  int32 TapConductors = 0, TapNeutrals = 0;
 };
 /** The roadside line on the land as S47RoadTerrain::SurfaceY has it now. Pure: no world. */
 SIGNAL47_API FLayout Layout(bool bSubstation, bool bFix);
 /** Seat the built line again on the land as it is now (Freeform's relief went on or off). Only with the fix. */
 SIGNAL47_API void Reseat(AS47Web* Web);
 SIGNAL47_API bool Reseats(const AS47Web* Web);
 /** Foot of the built pole within Within metres of road-local (x, z); false without the fix or without one there. */
 SIGNAL47_API bool PoleFootNear(const AS47Web* Web, double X, double Z, double Within, FVector& Foot);
 /** Every built pole's foot against the drawn ground under it (a ray down, now). Lines PASS/FAIL. */
 SIGNAL47_API bool AuditLive(AS47Web* Web, TArray<FString>& Lines);
 /** The built line's poles (road-local feet), for the pictures. */
 SIGNAL47_API TArray<FPole> BuiltPoles(const AS47Web* Web);
 /** Fixture check: seats, spans, guys, the trafo pole's tap; and the poles that stood off the land before, listed with the gap. */
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
