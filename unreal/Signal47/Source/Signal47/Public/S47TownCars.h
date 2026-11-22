#pragma once
#include "CoreMinimal.h"

class US47Main;

// WORLD-LIFE-20261114 (Tom, 14 November: «biler i Caliche som står på nye steder fra dag til dag (dineren, bensinstasjonen, hjemmene;
// noen borte når folk er borte)»). Freeform only. The six cars Config/Props/town.json stands in Caliche (two at the Mesa Diner, the
// maroon pickup across from the gas station, the C10 at the laundromat, the wagon on the east kerb, Earl's C10 in his yard; the junker
// by the trailer stays where it rusts) are people's cars now, each where its owner is by S47TownDay's day:
//
//   the attendant's   (gasPickup)     at the station all day and night, at the souvenir shop's side or on the kerb by it, by the day
//   Earl's            (earlPickup)    at 1420 from midnight to four, home the rest (his yard, or the kerb in front, by the day)
//   the waitress's    (streetWagon)   at the Mesa through her night shift on the nights she drives (two in three, WaitressDrives; on
//                                     the others she walks and it stays), home on the east side by day (on the kerb by H05)
//   the bench woman's (laundryPickup) at the laundromat while she sits out on its bench, home by H07 otherwise
//   the cook's        (dinerCar2)     at the Mesa while she is in the kitchen (from 06 to her walk home at dusk, 19:21 to 20:00, with
//                                     s47.town.WalkHome; to 21 without), home by H04 after
//   the regular's     (dinerCar1)     at the Mesa in his evening there, home by the trailer the rest
//
// The diner's three bays are taken in an order the day draws, the home spots and the station's two by the day as well, so the town looks
// different every morning; now and then somebody is out of town for a few hours of their day at home (an errand to Socorro); and a car is
// gone while its owner is (FS47Townsfolk: the attendant, the waitress). The kerb and bay spots that are not the cars' own are checked once
// against the walk's colliders, the people's paths and spots (S47TownDay::InTheWay), the lane, the dogs' places and the town's event
// places, and dropped if anything is in the way; plants under them are shrunk away (never removed), as under the new homes. A car moves
// only while neither where it stands nor where it goes could be seen (or the clock jumped: a sleep, a wait), never onto the player, their
// truck or the patrol car; its walk collider and the truck's obstacle go with it, and a car that is gone is out of the way of both.
// Nothing is saved: the day's layout is the seed's and the clock's (old saves load as before). s47.world.Life 0: every car back where
// town.json has it (S47WildLife::LifeOn).
// The waitress has one car that goes to the Mesa: this wagon. S47CalicheNewHomes' Negotiator by her house (H05) stays parked while these
// cars run; only with s47.world.Life 0 is it the one gone on her drive nights (the same draw, WaitressDrives).
namespace S47TownCars
{
 /** Every frame (S47Main). Outside Freeform play, or with s47.world.Life 0, puts every car back as town.json has it once. */
 SIGNAL47_API void Step(US47Main* M, double Dt);
 /** Every car back as Config/Props/town.json stands it, shown and in the way. */
 SIGNAL47_API void Restore(US47Main* M);

 /** A spot a car can stand at: three-space metres (x, z), its heading as town.json's yaw (degrees), and whether it is one of the cars'
  *  own places in town.json (trusted) or a kerb or a bay checked in the running world. */
 struct FSpot { const TCHAR* Id; double X, Z, Yaw; bool bOwn; };
 SIGNAL47_API const TArray<FSpot>& Spots();
 /** Who owns which car, and where it stands for them. Home: the home spots, the day picks one; Own: its place in town.json. */
 struct FCar { const TCHAR* Prop; const TCHAR* Who; const TCHAR* Own; const TCHAR* Home0; const TCHAR* Home1; };
 SIGNAL47_API const TArray<FCar>& Cars();

 // ---------- the pure day (self-tested) ----------
 /** Where an owner's day has them at Hour of calendar day Day (S47TownDay's: 0 the first, WeekDay 0 Monday): "home", "diner", "radio",
  *  "bench", "gas"; "" when the plan has nothing. */
 SIGNAL47_API FString PlaceAt(int32 Seed, int32 Day, int32 WeekDay, const FString& Who, double Hour);
 /** The day's draws: which home spot (0 or 1), the order the diner's bays are taken in (a permutation of 0..2 as three digits), and
  *  whether the car is out of town for part of its owner's day at home (From and To, hours; From < 0: not today). The waitress's car
  *  only: whether she drove to the counter the night that ends this morning and drives tonight (WaitressDrives); the others always. */
 struct FDay { int32 Home = 0, DinerOrder = 12, AwayFrom = -1, AwayTo = -1; bool bDroveLastNight = true, bDrivesTonight = true; };
 SIGNAL47_API FDay DayOf(int32 Seed, int32 Day, int32 CarIndex);
 /** Whether the Mesa's waitress drives to the counter on the night that begins on calendar day Night (two nights in three, seeded); on
  *  the others she walks from H05. Shared with S47CalicheNewHomes (its yard car), so the two never disagree about her night. */
 SIGNAL47_API bool WaitressDrives(int32 Seed, int32 Night);
 inline constexpr int32 CarCount = 6;
 /** The spot (an index into Spots, INDEX_NONE: gone) each car wants at Hour, none on another's: a car already at a spot of the kind it
  *  wants keeps it, the others are taken in the cars' order. Usable: whether a spot may be used (checked in the world); Gone: whether
  *  car I's owner is away from the town (FS47Townsfolk); Current: the spot car I stands at now. */
 SIGNAL47_API void Want(int32 Seed, int32 Day, int32 WeekDay, double Hour, TFunctionRef<bool(int32 Spot)> Usable, TFunctionRef<bool(int32 Car)> Gone,
  TFunctionRef<int32(int32 Car)> Current, int32 (&Out)[CarCount]);

 /** F10 and the log: where each car is now and why. */
 SIGNAL47_API FString DevState();
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
