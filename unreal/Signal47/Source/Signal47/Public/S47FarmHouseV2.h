#pragma once
#include "CoreMinimal.h"
#include "S47FarmHouse.h"

// ALDERETE-V2-20261115: Alderete Farm V2 (Docs/Design/World/AldereteFarmV2, Tools/alderetev2). Two storeys on v1's pivot and pad:
// the plan is in metres with the front at y 0 and x east, road-local Road = (104 - x, PadY() + h, 216 + y). Tom's Tripo shell outside,
// its own slabs, walls, two stairs (T1 inside, T2 outside with a new upper landing) and D01 to D09 from Tools/alderetev2/plan.py.
// Drawn only when asked for (-S47FarmV2, or s47.FarmV2 1 in [ConsoleVariables] of Engine.ini; read once, at the farm's first build)
// and its meshes are imported (/Game/Licensed/Tripo20261115/Alderete); otherwise the house is v1 exactly as before. Off by default
// until V2 has been walked (ALDERETE-V2-20261115).
namespace S47FarmHouseV2
{
 // -S47FarmV2 or s47.FarmV2 >= 1, and not -S47AldereteV1.
 bool Wanted();
 // Asked for, the meshes are there (and the reserve is not forced, -S47AldereteV1 or ForceReserve).
 bool Has();
 // Tests: draw the reserve as if the meshes were missing (true), or as they are (false).
 void ForceReserve(bool bOn);
 // The house site's own mesh, and the other parts on the same pivot: structure, stairs, walk strip, frames. Object paths.
 const TCHAR* ShellMesh();
 const TArray<const TCHAR*>& PartMeshes();
 const TCHAR* LeafMesh();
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
 // The plan's own rules, the floors and the routes, without the meshes; and the reserve still the old house.
 bool SelfTest(TArray<FString>& Lines);
}
