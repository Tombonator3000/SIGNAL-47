#pragma once
#include "CoreMinimal.h"
#include "S47Web.h"

class AS47Web;
class UStaticMesh;

// MESA-DINER-V2 (Docs/Design/World/MesaDinerV2/UNREAL_BYGGEPLAN.md, byggeplanens trinn 1-2): Tom's Tripo diner shell of 15 November
// fitted to the measured plan (Tools/mesadinerv2: plan.py, prepare.py, README), with real openings D01-D06, the counter, the booths
// (the mid row's high opaque backs), the kitchen wall and the side apron. Private, under /Game/Licensed/Tripo20261115/Diner, never in
// Git. When every part is in this build, BuildMesaDiner puts it on the old kit's own root and transform (the parts are in its site
// frame, the two hinged leaves on their hinges), hides the old kit's shell, glass, interior, booths, counter, kitchen and fixtures (rebuilt as Dressing()) (the door,
// sign, parking and truck stay), swaps the walk boxes inside the footprint for the plan's, adds the kitchen, D02, apron,
// east-walk and rear-landing walk zones, and moves the counter's proxies and objects onto the new measured surfaces under their
// same ids. When anything is missing: today's diner, untouched. -S47MesaDinerV2Off: as if none.
// MESA-DINER-V2-20261119: ON by default (walked by -S47MesaDinerAudit; Tom 19 Nov: the old diner goes once V2 is the default).
// -S47MesaDinerV2Off on the command line or the console variable s47.DinerV2 0 (console before a world loads, or [ConsoleVariables]
// s47.DinerV2=0 in Engine.ini) gives the old kit until the cleanup; read each time the diner is built.
// With V2 in, today's light stays on today's anchors under V2's lower ceiling: the three fluorescent sources and their (new, plain)
// diffusers at TubeH, the pass's amber strip in V2's hatch (S47FixtureLighting), the pendants, sign and porch lamps untouched.
//
// Plan frame (metres): x 0..18 along the facade (left to right from the parking), y 0..10 from the front wall's outer face to the
// back, h up from today's floor. Root-local Three: (2 - y, h, 9 - x).
namespace S47MesaDinerV2
{
 // s47.DinerV2 >= 1 (the default) or -S47DinerV2, and not -S47MesaDinerV2Off.
 SIGNAL47_API bool Wanted();
 // Today's kit hangs its tubes at 2.99-3.09 under a 3.105 ceiling; V2's ceiling is 2.85-2.90 and would hide them and their light.
 constexpr double Ceiling = 2.85, TubeH = 2.80;
 // Root-local Three of the pass's amber strip with V2 in: in the hatch (plan x 8.90, y 7.07), just under its 2.10 head.
 SIGNAL47_API FVector HatchLight();
 // The graphics review's 'diner' view with V2 in (Three world x, z, yaw, pitch): in the front aisle at plan (10.50, 2.60), looking
 // over the mid row's low bench backs at the counter (today's view at plan y 4.80 would stand in a mid booth).
 SIGNAL47_API void ReviewCamera(double& X, double& Z, double& Yaw, double& Pitch);
 struct FPlanRect { double X0 = 0, X1 = 0, Y0 = 0, Y1 = 0; FString Id; };
 struct FOpening { const TCHAR* Id; const TCHAR* Wall; double A0, A1, Head; };
 // An anchor moved onto a new surface: its object path under world.diner, and where it goes in the plan (h: its own height).
 struct FMove { const TCHAR* Path; double X, Y, H; const TCHAR* Surface; };

 SIGNAL47_API const TArray<FOpening>& Openings();
 SIGNAL47_API TArray<FPlanRect> Walls();       // exterior walls, kitchen wall and toilet partition, openings left out
 SIGNAL47_API TArray<FPlanRect> Furniture();   // counter, window and mid booths, kitchen and toilet fixtures, jukebox, payphone
 SIGNAL47_API TArray<FPlanRect> Leaves();      // the baked-open leaves of D02-D06 (D01's stays the old kit's)
 SIGNAL47_API TArray<FPlanRect> Zones();       // walkable: hall, kitchen, toilet, D02 and the apron, east walk, rear landing, D03
 SIGNAL47_API const TArray<FMove>& Moves();
 // MESA-DINER-V2-20261119: the player's anchors (world.diner.anchors.<Id>) V2 moves off its furniture: plan x, y and Three yaw
 struct FAnchor { const TCHAR* Id; double X, Y, Yaw; };
 SIGNAL47_API const TArray<FAnchor>& Anchors();

 // MESA-DINER-V2-DRESSING (15 Nov, Tom's target pictures Docs/Design/World/MesaDinerV2/Mal/1-5): the dressing on V2's measured faces,
 // from engine basic shapes (/Engine/BasicShapes) in today's M_Mesa_ materials and text in TextRender (no new assets; every piece a
 // stand-in until a modelled kit replaces it). X, Y: plan centre (a text's anchor, Align -1 left / 0 centre / 1 right, Sx its width);
 // H: bottom (a text's middle); Sx, Sy, Sz: plan extents and height. Surface: floor, counter (disk, kitchen counters), table, shelf
 // (on a "shelf:" board), stack (on another piece), part (fixed to another piece), wall, ceiling, door (on an open leaf), apron.
 // Ids starting "out:" stand outside the shell; "trim:" are edge bands just under the top they trim.
 enum EDressShape : uint8 { DressCube, DressCylinder, DressSphere, DressCone, DressText };
 // Axis: a cylinder's axis, 0 up, 1 along plan x, 2 along plan y (Sx, Sy, Sz stay its plan extents and height).
 struct FDress { FString Id; uint8 Shape = DressCube; double X = 0, Y = 0, H = 0, Sx = 0, Sy = 0, Sz = 0; const TCHAR* Mat = nullptr; const TCHAR* Surface = nullptr; FString Text; int32 Align = 0; uint8 Axis = 0; };
 // the clear depth of the counter aisle and the front aisle with the stools, tables, booths and counter in place (plan: >= 1.20 each)
 SIGNAL47_API void AisleDepths(double& CounterAisle, double& FrontAisle);
 SIGNAL47_API const TArray<FDress>& Dressing();
 // the walker's boxes for the dressing that stands on the floor (stools, fridge, the planter outside D02)
 SIGNAL47_API TArray<FPlanRect> DressColliders();
 // the booth tables' tops (h 0.765), as prepare.py's booth_row
 SIGNAL47_API TArray<FPlanRect> Tables();
 // the dressing's rules: inside the shell, on a surface, out of the walk lines (bottom < 2.0) and the door swings (bottom < 2.20). Empty: all good.
 SIGNAL47_API TArray<FString> DressProblems();
 SIGNAL47_API FVector ThreeLocal(double X, double Y, double H);
 // Where -S47MesaDinerAudit stands to pick the counter and the coffee with V2 in: in the counter aisle between two stools (plan x, y).
 SIGNAL47_API FVector2D CounterSpot();
 // Takes back the land's pad Apply gave outside D02 and D03 (S47GroundEdits), when V2 is not put in.
 SIGNAL47_API void LeaveGround();
 SIGNAL47_API FS47Rect ToWorld(const FPlanRect& R, const FVector& Origin);

 // The mesh paths, in BuildMesaDiner's order (the shell first), and the two hinges in the plan.
 SIGNAL47_API const TArray<const TCHAR*>& PartPaths();
 // The parts when every one of them is in this build and whole (a triangle, a material in every slot); empty otherwise.
 SIGNAL47_API TArray<UStaticMesh*> LoadAll();

 // The plan's rules on this table: openings >= 2.10 m clear and >= 1.0 m wide, aisles >= 1.33 m, the side walk >= 1.35 m, the
 // apron to x 20.75 over y 3.90..7.00, no way from the toilet to the kitchen. Empty: all good.
 SIGNAL47_API TArray<FString> PlanProblems();
 // A walk along plan points (every 0.1 m) stays in some zone and Radius clear of every collider; Why: the first point that fails.
 SIGNAL47_API bool RouteClear(const TArray<FS47Rect>& Colliders, const TArray<FS47Rect>& WalkZones, const TArray<FVector2D>& PlanPoints,
  const FVector& Origin, double Radius, FString& Why);
 // The public routes (plan points): green D01 > front aisle > east cross > D02 > apron > east walk > lot > D01, rust the same by the
 // west cross and the counter aisle; staff: hall > D04 > kitchen > D03 > rear landing > east walk > lot.
 SIGNAL47_API const TArray<FVector2D>& RouteGreen();
 SIGNAL47_API const TArray<FVector2D>& RouteRust();
 SIGNAL47_API const TArray<FVector2D>& RouteStaff();

 // Puts V2 in. False, and nothing touched, unless Meshes is LoadAll()'s full set and W has the old kit's root.
 SIGNAL47_API bool Apply(AS47Web* W, const FVector& Origin, const TArray<UStaticMesh*>& Meshes);
 // -S47MesaDinerAudit's data checks on the live walk sets (no engine walk): both routes both ways, D01 blocked, D02 blocked, the
 // staff route, the apron's land against the floor. Lines: one per check, PASS/FAIL.
 SIGNAL47_API bool AuditData(AS47Web* W, const FVector& Origin, TArray<FString>& Lines);
 // MESA-DINER-V2-20261119: -S47MesaDinerAudit's walks with the game's walker (after Ready() says the old walk is done): both public
 // routes both ways, D01 and D02 blocked in turn both ways, the staff route by D04/D03, D05 and D06, and a blocked D01 that must
 // stall. One PASS/FAIL line per route, a total, and the process exits (1 on any FAIL).
 SIGNAL47_API void WalkAudit(AS47Web* W, const FVector& Origin, TFunction<bool()> Ready);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
