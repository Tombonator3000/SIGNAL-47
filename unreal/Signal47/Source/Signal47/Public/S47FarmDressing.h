#pragma once
#include "CoreMinimal.h"

class AS47Web;
class US47Main;

// FARM-AIR-20261106-13 (Tom, 18 November: «trenges mer jobb innomhus og utenomhus for at det skal se ut som en ekte gård»).
// What a working cattle and alfalfa place has standing about in 1986: hay, the tractor and its implements, a fuel tank, the
// working pen with its chute and trailer by the windmill, gates and feed in the cattle pen, the fenced field with its water,
// and round the house the pickup, propane, clothesline, dog house and coop. Inside: what hangs and lies in a lived-in house,
// tack, sacks and hay in the barn, the bench and the oil in the machine shed.
// Own models (unreal/ArtSource/Lived/farmyard, /Game/Lived/Farmyard) and a few the project already has. Every place is a row
// of S47FarmDressingRows.inl, written by layout.py, which also checks them against what the game uses on the farm.
// Freeform only, as the farm's buildings. Not imported, or with -S47FarmDressingOff: the farm stands as before.
// The house has two sets: the one-storey house's, and one for Tom's two-storey shell (ALDERETE-V2, -S47FarmV2), which has rooms
// and no furniture yet: there everything keeps within .3 m of a wall or lies flat, so no route of its plan changes.
namespace S47FarmDressing
{
 // Something of it is imported and the switch is not thrown. Each row stands by itself: one whose mesh is missing (another kit's
 // pickup, say) is left out with its own solids, and the rest is drawn.
 bool Available();
 // On every component of it: the scans that take the land's scattered plants out from under things leave these alone.
 FName Tag();
 // What holds the truck and one on foot, road-local: a circle (X, Z, R) or a thin box (MinX, MaxX, MinZ, MaxZ).
 struct FSolid { bool bCircle=true; double X=0,Z=0,R=0,MinX=0,MaxX=0,MinZ=0,MaxZ=0; };
 // Only those of rows that are drawn: nothing unseen may hold anyone.
 const TArray<FSolid>& Solids();
 // Under something that stands there (a solid, widened by Margin): no plant or stone of the land's scatter is left standing through it.
 bool Covers(double RoadX,double RoadZ,double Margin=0);
 // Built once per world, then placed for the area and shown in Freeform only (as S47FarmWorld's parts).
 void Reconcile(AS47Web* W,bool bOn);
 // How many pieces are drawn now.
 int32 Shown();
 bool SelfTest(TArray<FString>& Lines);
}
