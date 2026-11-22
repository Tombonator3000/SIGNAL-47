#pragma once
#include "CoreMinimal.h"

class US47Main;

// TOWN-HUMOUR-20261122 (M4, «humorhendelsene»; NATTHENDELSER-31's humour, 28 to 31, are the night's; these are the town's by day). Freeform
// only, Caliche, from morning to the early evening and never at night, so none of them can spoil a scare; small, light and 1986, and
// each on something the town already has:
//
//   the flamingo    a pink plastic lawn flamingo stands in a different front yard (or by the Mesa's door, the laundromat's bench, the
//                   substation's step) every day from day 2, 06:30 to 21:30. Seen again somewhere new, the notebook voice says so.
//   the flat        one weekday a week from day 3, while the patrol car stands at the substation in the morning (07:40 to 14:30), it
//                   sits down at one corner on a flat, the jack and the spare out on the ground beside it, nobody doing anything about
//                   either (FS47Town's car, leant; its look says so: S47Caliche).
//   the kite        on two afternoons in five from day 2, 15:00 to 19:10, with a breeze and no rain, somebody's kid flies a flying saucer
//                   made of two pie tins and a trash bag on a kite string over the trailer park (S47TownSites' court), bobbing and
//                   tilting in the wind (S47Weather::Live).
//   the jukebox     on about half the days from day 2, once, when the player has been in the Mesa a few seconds while the cook is at
//                   the range or the hatch (S47TownDay), 07:00 to 20:30: she argues with the jukebox (OUT OF ORDER) through the hatch,
//                   bangs the ledge, and it clunks and lights up, and goes dark (the spatula's metal tap, a click; no new sound).
//   the hat         one afternoon a week from day 4 (13:00 to 16:50), while the souvenir man keeps his shop, Caliche's dog (FS47Animals,
//                   the rigged one) gallops down the east side with his hat in its mouth when the player is near; he shouts after it,
//                   and the hat lies by the dog's place until half past six.
//
// Each appears and goes only while it could not be seen (S47TownDay's rule), and the two that happen (the jukebox, the hat) never
// while something dramatic is under way (FS47FreeformDirector). Nothing is saved: the day's draws are the seed's (old saves load as
// before). s47.town.Humour (1): 0 as before, none of them.
namespace S47TownHumour
{
 SIGNAL47_API bool On();
 /** Every frame (S47Main). Does nothing outside Freeform play, and puts back what it changed. */
 SIGNAL47_API void Step(US47Main* M, double Dt);
 /** Everything out of sight and the patrol car level again. */
 SIGNAL47_API void Reset(US47Main* M);
 /** The patrol car stands on a flat now (S47Caliche's look at it). */
 SIGNAL47_API bool FlatNow();

 // ---------- the pure days (self-tested) ----------
 enum class EGag : uint8 { Flamingo, Flat, Kite, Jukebox, Hat, Count };
 /** Whether a gag's day it is: Day the Freeform day (1 the first), CalDay the calendar day (floor of the clock over a day), WeekDay 0
  *  Monday. And its hours (0 to 24). */
 SIGNAL47_API bool DayOf(EGag Gag, int32 Seed, int32 Day, int32 CalDay, int32 WeekDay);
 SIGNAL47_API bool HourOf(EGag Gag, double Hour);
 /** The flamingo's yard on CalDay: an index into the usable ones (Count of them), never yesterday's. */
 SIGNAL47_API int32 FlamingoSpot(int32 Seed, int32 CalDay, int32 Count);
 /** The kite over its anchor at T seconds (road-local metres, y up from the anchor's ground) for the wind's way (DirX, DirZ). */
 SIGNAL47_API FVector KiteAt(double T, double DirX, double DirZ);

 // ---------- F10 (S47WorldLifeDev.cpp) ----------
 /** Today's draws and what is out now. */
 SIGNAL47_API FString DevState(US47Main* M);
 /** Forces Gag on now wherever its place lets it (the day's roll and the hour left out): false with Why when this place cannot. */
 SIGNAL47_API bool DevStart(US47Main* M, EGag Gag, FString& Why);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
