#pragma once
#include "CoreMinimal.h"

// TIERS-20261109 (Tom, 9 November, replacing "nothing alien before about two in the morning"): what the unexplained may be, by the
// clock and the week. One rule for every system that asks.
//   Hint     18 to 24, and by day: a normal job. Only what can be explained away: far lights, sounds, odd things on the radio, data that
//            does not agree, an eye's glint a long way off.
//   Glimpse  24 to 02: a silhouette at the edge of the lamp or far out on the flat, something crossing the road far ahead of the truck.
//            Never near, never contact, never taken.
//   Full     from 02: near, inside, taken.
// In the fourth week (night 22 on, the curve's last row) the edges creep an hour earlier: glimpses from 23:00, full from 01:00.
// An authored night (the big night, a director script) may start earlier when it says so on purpose ("early": true): Allows' bEarly.
// The tiers say the most a moment may hold; each system keeps its own hours inside them (their hours still end at six).
//
// DARK-OUT-20261117 (Tom, 17 November: «Spill må gradvis eskalere i fare og horror. Spiller må motiveres til å utforske miljøet utenfor
// saro, skumle ting kan skje så fort det mørkner ute ikke bastant 02 og utover natten.»): the place opens the tiers. Out in the county,
// away from SARO and not under a roof (on foot or in the truck: AwayOutdoors), the dark is enough for a glimpse from the first night,
// and a full meeting comes earlier each week: 00:00 in the first, 23:00 in the second, 22:00 in the third, and at dark in the fourth.
// At SARO (its grounds and buildings) and inside any other building the hours above stand, so that SARO stays the safe hub and the
// danger, and what it pays, is out there. AtPlace is the one question; At is AtPlace at SARO. Dark: DarkFrom to six.
enum class ES47Allowed : uint8 { Hint, Glimpse, Full };

namespace S47NightTiers
{
 // Hours of the night, past midnight counted on past 24 (as FS47Happenings::NightHour counts them): noon to noon.
 inline constexpr double GlimpseFrom=24.,FullFrom=26.,LateGlimpseFrom=23.,LateFullFrom=25.;
 // The first night of the fourth week (director.json's curve row from day 22).
 inline constexpr int32 LateFromNight=22;
 inline double NightHour(double HourOfDay){const double H=FMath::Fmod(FMath::Fmod(HourOfDay,24.)+24.,24.);return H<12?H+24:H;}
 inline bool Late(int32 Night){return Night>=LateFromNight;}
 inline double GlimpseHour(int32 Night){return Late(Night)?LateGlimpseFrom:GlimpseFrom;}
 inline double FullHour(int32 Night){return Late(Night)?LateFullFrom:FullFrom;}
 // The clock hour (0 to 24) from which a night's full meetings may start: 2 for weeks one to three, 1 for the fourth.
 inline double FullClockHour(int32 Night){return FullHour(Night)-24.;}
 // What the hour of the day (0 to 24) holds on this night (FS47FreeformSession::NightOf).
 inline ES47Allowed At(double HourOfDay,int32 Night)
 {
  const double H=NightHour(HourOfDay);
  return H>=FullHour(Night)?ES47Allowed::Full:H>=GlimpseHour(Night)?ES47Allowed::Glimpse:ES47Allowed::Hint;
 }
 // From the session's world clock (seconds since the first day's midnight).
 inline ES47Allowed AtClock(double Clock,int32 Night){return At(FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.,Night);}
 // Whether something that needs Need may start now. bEarly: an authored exception, set on purpose.
 inline bool Allows(ES47Allowed Need,double HourOfDay,int32 Night,bool bEarly=false){return bEarly||uint8(At(HourOfDay,Night))>=uint8(Need);}
 // The clock hour the tier begins on this night ("02:00" for a full meeting in week one), for the panels and the lint.
 inline double FromClockHour(ES47Allowed Need,int32 Night)
 {return Need==ES47Allowed::Full?FullHour(Night)-24.:Need==ES47Allowed::Glimpse?FMath::Fmod(GlimpseHour(Night),24.):18.;}
 // DARK-OUT-20261117. The dark, in night hours: the sun sets at 18:27 (S47Weather::SunsetClock) and the dusk is gone by seven, as the
 // rhythm's "night" hours and FS47FarmSite::ByDaylight have it. Until six.
 inline constexpr double DarkFrom=19.;
 // SARO's ground: its area within this many metres of the station (as FS47FarmSite::OutOnFoot and RecordEvidence tell it).
 inline constexpr double SaroGroundM=220.;
 inline bool Dark(double HourOfDay){const double H=NightHour(HourOfDay);return H>=DarkFrom&&H<30.;}
 // The week of the month a night belongs to, 1 to 4 (the curve's rows: days 1, 8, 15, 22; the fourth goes on).
 inline int32 WeekOf(int32 Night){return Late(Night)?4:FMath::Clamp((FMath::Max(1,Night)-1)/7+1,1,3);}
 // Away outdoors: a glimpse from dark; a full meeting from midnight, 23:00, 22:00, and at dark in the fourth week (night hours).
 inline double AwayGlimpseHour(int32 /*Night*/){return DarkFrom;}
 inline double AwayFullHour(int32 Night){const int32 W=WeekOf(Night);return W>=4?DarkFrom:W==3?22.:W==2?23.:24.;}
 // What the hour holds where the player is: bAwayOutdoors (AwayOutdoors) the county's tiers, otherwise SARO's (At). Never less than At.
 inline ES47Allowed AtPlace(double HourOfDay,int32 Night,bool bAwayOutdoors)
 {
  const ES47Allowed Here=At(HourOfDay,Night);
  if(!bAwayOutdoors)return Here;
  const double H=NightHour(HourOfDay);
  const ES47Allowed Out=H>=AwayFullHour(Night)?ES47Allowed::Full:H>=AwayGlimpseHour(Night)?ES47Allowed::Glimpse:ES47Allowed::Hint;
  return uint8(Out)>uint8(Here)?Out:Here;
 }
 inline ES47Allowed AtClockPlace(double Clock,int32 Night,bool bAwayOutdoors){return AtPlace(FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.,Night,bAwayOutdoors);}
 inline bool AllowsAt(ES47Allowed Need,double HourOfDay,int32 Night,bool bAwayOutdoors,bool bEarly=false){return bEarly||uint8(AtPlace(HourOfDay,Night,bAwayOutdoors))>=uint8(Need);}
 // The clock hour the tier begins here (for the panels and the refusals).
 inline double FromClockHourAt(ES47Allowed Need,int32 Night,bool bAwayOutdoors)
 {
  if(!bAwayOutdoors||Need==ES47Allowed::Hint)return FromClockHour(Need,Night);
  return FMath::Fmod(Need==ES47Allowed::Full?AwayFullHour(Night):AwayGlimpseHour(Night),24.);
 }
 // Their hours away (FS47FreeformSession::TheirHoursNow with the place): the night's own start (StartClockHour, FS47NightRhythm::StartHour,
 // 1 to 3) moved as much earlier as the full tier moves out there, so it is still the night's dice and never before AwayFullHour. Night hours.
 inline double AwayStartHour(double StartClockHour,int32 Night){return FMath::Max(AwayFullHour(Night),StartClockHour+24.-(FullHour(Night)-AwayFullHour(Night)));}
 // The place from the world's own answers: the area (AS47Web::Area), metres from the station in it, in the truck, under a roof
 // (FS47Taken::Indoors). In the truck or on foot, out of SARO's ground (its area within SaroGroundM, and the motel's court) and not
 // under a roof. An unknown place (no area) is not away.
 SIGNAL47_API bool AwayOutdoors(const FString& Area,double FromStation,bool bDriving,bool bRoof);
 SIGNAL47_API const TCHAR* Name(ES47Allowed Tier);
 // "hint", "glimpse" or "full"; false for anything else.
 SIGNAL47_API bool FromName(const FString& Text,ES47Allowed& Out);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
