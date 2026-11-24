#pragma once
#include "CoreMinimal.h"
#include "S47Rx.h"

// Pure, bounded daily observation cards. No world access, global RNG or deadlines.
class FS47FreeformJobs
{
public:
 enum class EControl : uint8 { PointingCross, PulsarTiming, InternalReference };
 struct FCard
 {
  int32 Day=1,Slot=0,Source=0;
  FS47Profile Receiver;
  double El=25,Seconds=12,SuggestedClock=19*3600.;
  EControl Control=EControl::PointingCross;
 };
 static constexpr int32 DailyCount=3;
 // Source override is meaningful only for slot 2: HI(2) or Virgo(3).
 static FCard Make(int32 Seed,int32 Day,int32 Slot,int32 Source=-1);
 // TUNE-VARIETY-20261124: s47.rx.TuneVariety (1 by default): a new card's frequency is its own (TuneShift, fixed by seed, day, slot
 // and source); MakeWith is Make at a given value of the switch. MaxTuneShift: the largest move for a source (Valid allows it).
 static bool TuneVariety();
 static FCard MakeWith(int32 Seed,int32 Day,int32 Slot,int32 Source,bool bTuneVariety);
 static double TuneShift(int32 Seed,int32 Day,int32 Slot,int32 Source);
 static double MaxTuneShift(int32 Source);
 // M7-SPREAD-20261113: slot 2's own survey for that day's week (days 1-7, 8-14, ...): HI(2) and Virgo(3) by turns, from the seed.
 static int32 WeekSource(int32 Seed,int32 Day);
 static TArray<FCard> Generate(int32 Seed,int32 Day);
 // LOOP-NIGHT-WATCH-20261113: a clock of day on the shift's clock, which runs from 08:00 to 08:00: the small hours after 24:00.
 static double ShiftClock(double DayClock){return DayClock<8*3600.?DayClock+86400.:DayClock;}
 // The third card from day 2 is the night watch: its suggested time is in the small hours, after midnight on its own shift day.
 static bool NightWatch(const FCard& Card){return Card.Slot==2&&Card.SuggestedClock<8*3600.;}
 // DAY-WORK-20261124 (Tom, day 2: «all jobs must wait until 19? a bit long to wait»; s47.jobs.DayWork, 1 on, 0 as before): a radio
 // telescope is not blinded by daylight, so from day 2 the two early cards open by day, each as soon as its source is really up
 // (SourceUp: at least ElMin high, inside the console's azimuth range, never within SunClear degrees of the Sun) from its target hour
 // (DayTarget: the first card the late morning, the second the afternoon), never later than its old evening hour. The night card (the
 // night watch) keeps its hours. Same cards, same pay: only the hour each opens. Pure.
 static bool DayWork();
 static constexpr double SunClear=10.;
 static double DayTarget(int32 Slot){return Slot==0?10.5*3600.:Slot==1?14.*3600.:-1.;}
 // The source of run Source (FS47Observing::Runs) at clock of day DayClock (seconds, Mountain time) on Freeform day Day (28 April 1986
 // is day 1): its azimuth and elevation and how far it stands from the Sun (degrees). False for a run with no catalogue place.
 static bool SourceSky(int32 Source,int32 Day,double DayClock,double& Az,double& El,double& FromSun);
 static bool SourceUp(int32 Source,int32 Day,double DayClock);
 // The clock of day (seconds) a day-2-or-later card of Slot opens: from DayTarget in five-minute steps the first SourceUp, if that is
 // before Latest (its old evening hour, on the shift's clock); -1 (keep the old hour) for the night card, a run with no place or none.
 static double DayWorkUp(int32 Day,int32 Slot,int32 Source,double Latest);
 // The card's opening on the shift's clock as FS47FreeformSession::EveningUp has it (19:00 at the earliest, half an hour before its
 // suggested time; by day with DayWork), and the suggested time the card shows (clock of day): half an hour after a by-day opening,
 // else SuggestedClock. A night watch and day 1 as they were. Restamp: Text with its "SUGGESTED hh:mm" set to Clock. Pure.
 static constexpr double OpenLead=30*60.;
 static double OpensAt(const FCard& Card);
 static double ShownSuggested(const FCard& Card);
 static FString Restamp(const FString& Text,double Clock);
 static FString ControlText(EControl Control);
 static bool Valid(const FCard& Card);
 static bool SelfTest(TArray<FString>& Results);
};
