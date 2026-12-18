#pragma once
#include "CoreMinimal.h"

class US47Main;

// WORLD-LIFE-20261114 (Tom, 14 November: «mer liv i verden: dyreliv (kaniner, hare, prærieulv om natta, fugler i skumringen, kveg på
// gårdene, flaggermus ved lysene)»). Freeform only. The land's own small animals by the hour, from what the game already draws (no
// model is new: the jackrabbits are the animals_flee event's own recipe, S47Happenings RabbitParts; the birds are FS47Animals' quail
// recipe on the wire; the bats a body and two wings like them; the coyotes' eyes the rigged coyote's shine) and what it already plays
// (the soft thump of the rabbits' landings, the quail's whirr; no sound is new):
//
//   jackrabbits  at dusk (18:00 to 20:20) one to three sit in the brush just off the highway's gravel shoulder, ahead of the player,
//                ears up, nibbling. Come near on foot (or in the truck) and they bolt: off the shoulder and away, bounding, zig-zag,
//                each landing a soft thump; now and then one runs on ahead in the headlights first.
//   birds        at dusk (17:20 to 19:20) a row of five to twelve small dark birds sits on one of the highway power line's wires ahead
//                (the line FS47HighwayPower draws: x 15 road-local, its poles every 65 m, the wires 9.75 m up with their sag), turning
//                their heads; come under them, or drive by, and the whole row lifts at once with the quail's whirr and goes off.
//   bats         in the early night (the night life's own bat hours, FS47NightLife::Activity) two or three bats swoop round the nearest
//                lit lamp the player is out under (a street lamp, a porch light, SARO's yard lamps): loops through the light, darts out
//                of it and back. (The night life's cloud has its own small bats at every lamp; these are the few big enough to see.)
//   coyotes      heard: the soundscape's coyotes from the washes and the far land, as before. Glimpsed: after they are heard at night,
//                for half a minute two or three pairs of eyes shine low on the ground out that way, 40 to 60 m off in the lamp's reach
//                (70 to 110 m in the headlights), when a light finds them; they blink, turn away one pair at a time, and are gone.
//
// None of them ever near a place an active scenario holds tonight (S47EarlyJN::Clash for A to I and the Alderete chain, J to N on
// their open and early nights, the planned missions' places: FS47EventPlaces::MissionHeld), within 220 m (bats 150 m), so an animal
// never spoils a scare; the ordinary coyote of FS47Animals and the soundscape's far coyotes keep the same rule. The dogs and the
// cattle the scenarios use on purpose are not touched. None in town, by a building's door, in a hush or when the night's strange
// things want the life quiet (US47WorldLife::FHooks::LifeQuiet). Nothing is saved: old saves load as before.
// s47.world.Life (1): 0 as before (none of this, and the town's cars stand where Config/Props/town.json has them: S47TownCars).
namespace S47WildLife
{
 /** s47.world.Life: on (1, default) or as before (0). The town's daily cars (S47TownCars) read it too. */
 SIGNAL47_API bool LifeOn();
 /** Every frame (S47Main, after FS47Animals). Does nothing outside Freeform play, and hides what it drew. */
 SIGNAL47_API void Step(US47Main* M, double Dt);
 /** Everything out of sight (a new game, the title, the cvar off). */
 SIGNAL47_API void Reset();
 /** Whether a road-local point (x east, z south) is within Within metres of a place an active scenario holds on tonight's night. The
  *  list is worked out from the seed and the night, again every ten seconds (allocation then only). False outside Freeform. */
 SIGNAL47_API bool HeldNear(US47Main* M, const FVector2D& Road, double Within);

 // ---------- the pure rules (self-tested) ----------
 /** The highway power line's main poles, road-local z, as AS47Web::BuildHighwayPower stands them (x 15; the first one, at SARO's
  *  visitor ground, at y -.6). Made once. */
 SIGNAL47_API const TArray<double>& PoleZ();
 /** A point on the wire at Across (-1.95, -.95, .95, 1.95) between pole K and K+1, T 0 to 1 along it, with the line's sag (.85 m):
  *  road-local metres, y the wire's own height. */
 SIGNAL47_API FVector WireAt(int32 K, double Across, double T);
 /** A jackrabbit's bound (the animals_flee event's: three a second, .34 m up), height and tilt at Age, and whether it came down between. */
 SIGNAL47_API double HareHop(double Age, int32 H);
 SIGNAL47_API double HareTilt(double Age, int32 H);
 SIGNAL47_API bool HareLanded(double Prev, double Age, int32 H);
 /** The hours: dusk for the rabbits and the birds, the coyotes' night. Hour 0 to 24. */
 SIGNAL47_API bool HareHour(double Hour);
 SIGNAL47_API bool BirdHour(double Hour);
 SIGNAL47_API bool CoyoteHour(double Hour);
 /** How close the player may come before they go: the rabbits (on foot by the pace, in the truck further), the birds on the wire. */
 SIGNAL47_API double HareFlushM(double Sneak, bool bRunning, bool bDriving);
 SIGNAL47_API double BirdFlushM(double Sneak, bool bDriving);

 // ---------- F10 (S47WorldLifeDev.cpp) ----------
 /** Rabbits on the shoulder ahead now / a row of birds on the wire ahead now / the bats at the nearest lit lamp now / coyotes heard
  *  and their eyes out that way now. False with Why when this place or hour cannot have them (the rules above, said plainly). */
 SIGNAL47_API bool DevHares(US47Main* M, FString& Why);
 SIGNAL47_API bool DevBirds(US47Main* M, FString& Why);
 SIGNAL47_API bool DevBats(US47Main* M, FString& Why);
 SIGNAL47_API bool DevCoyotes(US47Main* M, FString& Why);
 /** One line: what is out now and how many have been since the game began (rabbits, flushes, birds, bats, coyote eyes, held places). */
 SIGNAL47_API FString DevState(US47Main* M);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
