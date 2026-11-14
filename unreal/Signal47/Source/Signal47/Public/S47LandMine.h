#pragma once
#include "CoreMinimal.h"

class US47Main;

// LAND-PLACES-MINE-20261114 (→ M6, M1; Tom: the four land places modelled from reference packs). The Esperanza mine on the west side
// as a model of its own (/Game/LandPlaces/Mine, made by Tools/landplaces/mine): a timbered portal with lagging and a headboard set
// into the cut face of its own hill, ESPERANZA / KEEP OUT painted on a board over the cap, two old survey tags on the posts, the
// adit's sets and lagging going in 5 m into the black, and 1.9 m in a timbered winze going DOWN with a plank nailed across in front
// of it; a narrow-gauge rail out of the mouth sinking into the dirt, an ore car on its side, two pale spoil heaps, the shed's one
// standing wall, and the boards that were pulled off the portal, stacked neat beside it (the finding, Reyes's tag, the CB and the
// ledger all say so; the brief's boarding across with a gap is a mesh of its own, Boards, kept hidden).
// It stands where FS47Places::Stand("mine") says and takes nothing from the place: the finding, the panel, the night's mine_knock
// (its sound from 2 m under the place's middle, now 2 m under the cut 0.8 m in front of the portal), Reyes's tag 3.5 m west and 4.5 m
// north (on open ground off the hill's north foot), F10's stand 5 m south (in the open), the lights and marks (the old west post's
// middle, which is now in the portal's mouth). The place's seven basic shapes are hidden while the model is drawn and stay as they
// were when the assets are not in the build.
// The model faces EAST (toward the highway and SARO, the way the player comes); it is built facing south and turned (Yaw).
// Its frame ("model metres"): x east, y NORTH, as the meshes were built; a model point (x, y) stands at place (x = -y, z = -x).
// Seat: the portal, the adit, the hill, the rail and the sign on one seat, RootLift over the highest planned ground under the adit
// (the land is not cut: its floor and the winze's black must stay over it); the hill's foot goes HillFoot (2 m) down, the apron in front
// falls ApronPerM a metre to meet the land. The heaps, the car, the stack and the shed each sit on the ground under themselves.
// Walking and driving: the posts and their lagging, the adit's walls and everything past the plank are walk boxes of the road's list
// ("landplace:mine:<n>"): the player walks in under the cap to the plank and looks down the winze, never further (no dead end to
// hide in). The stack, the car and the shed wall are walk boxes too. The hill and the heaps are walked on (their own triangles). The
// truck's obstacles: the portal, the hill's core, the two heaps' cores, the car, the stack and the shed wall; nothing under 0.45 m.
// -S47LandMineOff: the place as it was before (for the before pictures, and the fallback's own test).
namespace S47LandMine
{
 // Model metres (Tools/landplaces/mine/build_mine.py, contract.json "placing_m").
 inline constexpr double P0=.8,OpenW=1.8,OpenH=2.,PostX=1.025,RootLift=.3,ApronPerM=.28,ApronDrop=.03,HillFoot=2.;   // round 2: the foot 2 m down (was 1.1: a seam where the land fell away)
 inline constexpr double Lip=P0+1.9,WinzeEnd=P0+3.,AditEnd=P0+5.,PlankY=Lip-.13;
 inline constexpr double Yaw=-90.;   // Unreal yaw of the model: its front (-y, built) to the east

 SIGNAL47_API bool Available();
 // Each frame (US47Main): builds, seats and keeps the mine.
 SIGNAL47_API void Update(US47Main* M,double Dt);

 // ---- pure parts (the self-test holds them) ----
 inline FVector2D ToPlace(double Mx,double My){return FVector2D(-My,-Mx);}
 // A box in model metres as a box in place metres (FBox2D's Y is z).
 SIGNAL47_API FBox2D ToPlace(const FBox2D& Model);
 // The apron's height (metres over the portal's sill) at a model point in front of the portal.
 SIGNAL47_API double Apron(double Mx,double My);
 struct FBlock{const TCHAR* What;double X0,X1,Y0,Y1;double Height;bool bWalk,bTruck,bCircle;};   // model metres; a circle: its middle and radius in X0, Y0, X1
 SIGNAL47_API TConstArrayView<FBlock> Blocks();
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

 // ---- runde 4 (Tom 14 Nov: «Gruven må jo faktisk gå inn i et fjell, og være gruve der inne»): the mountain and the mine inside it ----
 // Tom's Cosmos meshes (Merlin's Cave, Abandoned Village, Spanish Cottage; git-ignored under /Game/Rocket/MineCave, never in Git:
 // Tools/landplaces/mine/cosmos_cave.py, cave_import.py) set together by Tools/landplaces/mine/cave_layout.py (S47LandMineCave.inl):
 // a rock mountain some 25 m high behind the round-3 hill, the drift 14 m in from the portal (timbered, then bare rock) and a room at
 // its end (6.4 x 7 m, 3 m high) with the winze moved into it (plank across, a walk box round it), an ore car on its side, a caved
 // side drift. Black and light-tight behind the rock (unlit shell); no light inside. The mountain's material is not drawn inside the
 // hollow (clip boxes per component), nor the hill's back slope where it crossed the drift. A dead end with one way out, on purpose
 // (a mine; nothing the game asks for is inside: the knocking stops at 25 m from the mouth). Without the pack, or with
 // -S47MineCaveOff, the mine is round 3 as it was.
 struct FCaveMeasures{double P0,DriftY1,RoomX0,RoomX1,RoomY0,RoomY1,WinzeX0,WinzeX1,WinzeY0,WinzeY1,PlankY;};
 SIGNAL47_API FCaveMeasures Cave();
 SIGNAL47_API bool CaveAvailable();
 SIGNAL47_API bool CaveShown();
 SIGNAL47_API double CaveLift();   // metres the floor rises over the ramp (6-9 m in), so the land never stands in the room's floor

 // ---- for the pictures and the tests ----
 // What is drawn now and how it sits: lines for the shot test. Traces the drawn ground under each piece when bTrace.
 SIGNAL47_API bool Audit(US47Main* M,TArray<FString>& Lines,bool bTrace);
}
