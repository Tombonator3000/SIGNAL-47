#pragma once
#include "CoreMinimal.h"

class US47Main;

// LAND-PLACES-LINESHACK-20261114 (→ M6, M1; Tom: the four land places modelled from reference packs, the line shack after the
// windmill). The line shack at road 440, 930 as a model of its own (/Game/LandPlaces/LineShack, made by Tools/landplaces/line_shack):
// a one-room board-and-batten shack, 4.8 x 3.6 m, on flat stones, under a shed roof of rusted corrugated sheet falling east. Its front
// (the plank door and the one four-pane window) faces WEST, toward the highway and SARO, as the basic shapes' window does. Inside: an
// iron cot frame, a small stove with its pipe out through the south wall, a plank table under the window with a lantern on it, a
// shelf with the coffee can, the 1971 CALICHE FEED & SEED calendar on its nail, and the pencil count up the door frame's inner edge.
// FS47Places keeps the place, its finding, its panel rows and every hook; its basic shapes are hidden while the model is drawn (and
// stay as they were when the assets are not in the build). The model tells S47LandPlaceFixes what it is (its box and its window), so
// shack_lamp's sight test and the lights and marks go by the model.
// What moves is moved here, by code (the animation rule: mechanical motion):
//   the door      found ajar; the player pushes it open and pulls it to (ff:shack:door). Shut or ajar, it closes the doorway.
//   the back door the second way out (the building rule: two exits for a one-room building, no climbing): a low door in the south
//                 wall that hangs open on its hinges.
//   the lamp      shack_lamp (S47NightPlaces) lights the lantern on the table: its chimney and the window glass glow, a warm light in
//                 the room (through the window and the door); the night's floating window plate is not drawn while the model is.
//   the calendar  stands a little off the wall at its foot while Reyes's page is behind it (book_shack), the page's corner showing;
//                 flat, and the page gone, once it has been taken down.
// Walking and driving: the four walls (cut at both doors), the cot, the stove, the table, the barrel and the rail are walk boxes of the
// road's list ("landplace:shack:m<n>"); the floor is what the player stands on inside (it blocks Visibility, 0.22 m over the ground at
// the door, a door stone between). The truck's own obstacles: the shack's box, the barrel, the rail. All there only while the model is
// drawn. -S47LandShackOff: the shack as it was before (the basic shapes; the before pictures and the fallback's own test).
namespace S47LandLineShack
{
 // The model's own measures (Tools/landplaces/line_shack/build_line_shack.py writes them to contract.json): metres on the place's
 // ground, x east, y up, z south (Blender's north is -z here), the shack's middle at the origin.
 inline constexpr double HalfX=2.40,HalfZ=1.80,WallOut=.44,WallIn=.112,Floor=.22,Sill0=.10;   // WallOut: half-depth to the battens' face: 2.4 + .04
 inline constexpr double DoorZ0=-1.25,DoorZ1=-.45,DoorH=1.95;                 // front door, west wall: clear opening (z), height over the floor
 inline constexpr double BackX0=.75,BackX1=1.50,BackH=1.80;                   // back door, south wall: clear opening (x), height
 inline constexpr double WinZ=.75,WinY=1.375,WinW=.75;                        // the window: its middle (z), its middle over the ground, its width
 inline constexpr double StepX=-2.78,StepZ=-.85,StepTop=.11;                  // the door stone
 inline constexpr double DoorAjar=30,DoorOpen=105,BackOpen=75;                // degrees (Unreal yaw: the front door + outward, the back door - outward)
 inline constexpr double TagX=5,TagZ=5;                                       // Reyes's tag (S47PredecessorText tag_shack)

 // Every mesh of the model is in the build, and -S47LandShackOff is not given.
 SIGNAL47_API bool Available();
 // Each frame (US47Main): builds, seats and moves the model.
 SIGNAL47_API void Update(US47Main* M,double Dt);
 // shack_lamp (FS47Happenings, each step while it runs): the lantern's strength now (0 out; the flicker as it is). The model lets it
 // go out by itself when no step has come for half a second.
 SIGNAL47_API void Lamp(float K);
 // Whether the model draws the lamp itself (S47NightPlaces then leaves its floating window plate out).
 SIGNAL47_API bool DrawsLamp();

 // ---- pure parts (the self-test holds them) ----
 // The walk boxes in the shack's own metres (x east, FBox2D's Y = z south). bDoorShut adds the doorway's.
 SIGNAL47_API TArray<FBox2D> WalkBoxes(bool bDoorShut);
 // How high the shack stands (over the place's ground) on these four corner heights (NE, NW, SW, SE) and the ground at the door
 // stone: the floor no more than a step over the door's ground, the sill beam never more than a hand into the highest corner.
 SIGNAL47_API double Seat(const double Corner[4],double DoorGround);
 // The door stone's top over the place's ground: halfway between the floor and its own ground (each step <= .3 m).
 SIGNAL47_API double StepAt(double ShackUp,double StepGround);
 // Tom d98 («Man kan ikke gå inn i line shack»): the truck's box for the shack (its walls and a hand round them, where the truck must
 // not go) is its whole footprint, and US47World::OnLand kept one on foot out of every truck obstacle: the room could not be walked
 // into at either door. As the school's pad (S47TownSites::WalkOver), the walker passes over this one box; the walls, the furniture
 // and the shut doorway are walk boxes of their own (WalkBoxes). TruckFoot: that box for a shack standing at Stand (x, z).
 SIGNAL47_API FBox2D TruckFoot(const FVector2D& Stand);
 // Whether this truck obstacle is the shack's footprint as held now (the model drawn).
 SIGNAL47_API bool WalkOver(double MinX,double MaxX,double MinZ,double MaxZ);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

 // ---- for the pictures and the tests ----
 SIGNAL47_API bool Audit(US47Main* M,TArray<FString>& Lines,bool bTrace);
 // The door held at an angle, the lamp lit and the page shown whatever the night and the trail say (bOn false: back to the game's own).
 SIGNAL47_API void DevPose(bool bOn,double DoorDeg,float LampK,bool bPage);
 // How far the door stands open (0 shut to 1 at DoorOpen), and the lamp's strength now.
 SIGNAL47_API double DoorOpenK();
 SIGNAL47_API float LampNow();
}
