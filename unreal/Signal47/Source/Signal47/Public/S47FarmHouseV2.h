#pragma once
#include "CoreMinimal.h"
#include "S47FarmHouse.h"

// ALDERETE-V2-20261115: Alderete Farm V2 (Docs/Design/World/AldereteFarmV2, Tools/alderetev2). Two storeys on v1's pivot and pad:
// the plan is in metres with the front at y 0 and x east, road-local Road = (104 - x, PadY() + h, 216 + y). Tom's Tripo shell outside,
// its own slabs, walls, two stairs (T1 inside, T2 outside with a new upper landing) and D01 to D09 from Tools/alderetev2/plan.py.
// The default since ALDERETE-V2-20261119 (walked by -S47FarmV2RouteTest) when its meshes are imported (/Game/Licensed/Tripo20261115/
// Alderete); -S47FarmV2Off, -S47AldereteV1 or s47.FarmV2 0 (command line or [ConsoleVariables] of Engine.ini; read once, at the farm's
// first build) give the old one-storey house exactly as before, until it is removed. Without the meshes the house is the old one too.
namespace S47FarmHouseV2
{
 // -S47FarmV2Off or -S47AldereteV1 on the command line: the old house.
 bool Off();
 // Not Off() and s47.FarmV2 >= 1 (the default).
 bool Wanted();
 // Wanted, the meshes are there (and the reserve is not forced by ForceReserve).
 bool Has();
 // Tests: draw the reserve as if the meshes were missing (true), or as they are (false).
 void ForceReserve(bool bOn);
 // The house site's own mesh, and the other parts on the same pivot: structure, stairs, walk strip, frames. Object paths.
 const TCHAR* ShellMesh();
 const TArray<const TCHAR*>& PartMeshes();
 const TCHAR* LeafMesh();
 // ALDERETE-V2-20261119: the furniture (Tools/alderetev2/furniture.py, /Game/AldereteV2/Furniture, in Git) and the lit glass of five
 // windows downstairs, both on the shell's pivot; the furniture holds the feet (WalkBoxes) only when its mesh is in the build.
 const TCHAR* FurnitureMesh();
 const TCHAR* LitPanesMesh();
 bool FurnitureHere();
 // Where S47Places stands the tally book in V2: on the kitchen table (road-local, floor of plan 01).
 FVector KitchenTable();
 // A plan point (x, y) at height h over the floor of plan 01, road-local.
 FVector Point(double X,double Y,double H=0);
 // The floor under road (X, Z): the highest surface no more than a metre over RefY (road Y of the feet), or the lowest with RefY NaN.
 // False off the house, its veranda, its stairs and the walk strip by the east wall.
 bool FloorAt(double RoadX,double RoadZ,double RefY,double& OutY);
 // What holds one on foot: road-local rectangles with the heights of the feet (over PadY) they hold at; a storey's walls hold only on it.
 struct FWalk { FString Name; FBox2D Road; double MinH,MaxH; };
 const TArray<FWalk>& WalkBoxes();
 // The truck's: the house and T2 whole, road-local (one on foot walks the walk boxes instead, WalkOver).
 const TArray<FBox2D>& TruckBoxes();
 bool WalkOver(double MinX,double MaxX,double MinZ,double MaxZ);
 // D01 to D09: v1's names for D01 (south0) and D02 (north0) with their hinges, d03 to d09 for the new ones. Road-local, at floor height.
 TArray<S47FarmHouse::FDoorPlan> DoorPlans();
 // D01, D02, D03 and D07 lead outside: shut at first, never locked.
 bool IsOuter(const FString& Name);
 // FARM-V2-WINDOWS-20261116: the windows (plan.py WINDOWS, V01 to V15), where the Tripo shell has painted ones. Real windows are holes
 // in the walls with frame, glass, blind or curtain: the walker is held by the wall's walk box as before, sight traces go through (the
 // windows mesh has no collision). Two are blind (real false): a shut blind behind glass on a solid wall. Road-local, metres; V2's
 // numbers whether or not it is drawn, so ask Has() first.
 //  Glass    the middle of the opening, in the glass.
 //  Outward  unit, out of the house through the window. Along: unit, along the wall toward higher plan x (front, back) or y (sides).
 //  Inside   an eye inside the room: .6 m in from the wall's inner face and 1.6 m over the storey's floor; for WindowUpBarn on the line
 //           from the barn's main door through the middle of the opening, so it looks out at the door.
 //  Outside  1.5 m out from the wall, at the glass's height (in the air for the upstairs ones: put it on the land for something standing).
 // Names: WindowLiving, WindowDining, WindowLivingWest, WindowStairLow (blind), WindowBath, WindowKitchen (over the bench with the time
 // note, the mission's window light), WindowUpBarn (bedroom 1, front, toward the barn's door), WindowUpMid (blind), WindowUpYard
 // (bedroom 2, front, over the yard), WindowUpEast (bedroom 2, east, over T2), WindowUpWest, WindowStair (over T1), WindowLanding,
 // WindowUpBack, WindowUpHall.
 struct FWindowSpot { FString Name,Plan; int32 Storey=1; bool bReal=true; FVector Glass,Outward,Along,Inside,Outside; double Width=0,Height=0; };
 const TArray<FString>& WindowNames();
 bool WindowSpot(const FString& Name,FWindowSpot& Out);
 // The mission's light past the kitchen window, outside: K 0 to 1 sweeps 2.8 m each side of it, 1.6 m out, at the glass's height.
 FVector KitchenSweep(double K);
 // Over the roof behind the kitchen, where the light goes on its way to the barn (it would go through the house otherwise).
 FVector KitchenSweepOver();
 // The plan's own rules, the floors, the routes and the windows (FARM-V2-WINDOWS-20261116), without the meshes; and the reserve still the old house.
 bool SelfTest(TArray<FString>& Lines);
}
