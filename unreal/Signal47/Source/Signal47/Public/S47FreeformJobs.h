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
 // DAY-WORK-MORE-20261125 (Tom 25 Nov: «spilleren skal ikke måtte vente til kl. 19 på arbeid etter at han har våknet ... flere enn tre
 // jobber per dag, et tilfeldig antall opp til 6-7»; s47.loop.DayWorkMore, 1 on, 0 as before): from day 2 a day has 5 to 7 cards (7
 // rare), fixed by the seed and the day. The three cards as ever (slots 0-2), and the rest (slots 3 up) are day surveys: hydrogen-line
 // drift strips (source 2, the HI run, which has no catalogue place and so is not held to the sky's hours), opening through the day
 // from 08:00 to about 17:00 around the early cards (DaySurveyOpens), each open until the evening's close (23:30) and then the next day, as any card, so a
 // late sleeper finds them waiting, never failed. DAY-PAY-20261125 (Tom: «Full pay, small extras»): the three cards pay as before
 // and a day survey a flat SurveyPay, at most SurveyWeekCap a week (FS47FreeformSession::SurveyPayFor).
 // DAY-WORK-WEEKS-20261203: MaxDaily rose from 7 (OldMaxDaily, s47.loop.DayWorkWeeks 0) to 9 (week three on, DayWorkWeeks 1).
 static constexpr int32 MaxDaily=9,OldMaxDaily=7;
 static bool DayWorkMore();
 // DAY-WORK-WEEKS-20261203 (Tom's playtest 3 Dec: «too few array tasks by day: I finished day 1 before 13:00. Need more day
 // measurements over the weeks, and more sources than HI»; s47.loop.DayWorkWeeks, 1 on, 0 exactly as before): with DayWorkMore the day's
 // day surveys open at set hours through the working day (WeeksPlan: day 1 from about 11:00 to about 15:45, after the first shift's
 // morning; from day 2 from 08:30 evenly through the hours before the first of the two early cards opens by day, at the latest 16:30 in
 // week one, 17:00 in week two, 17:30 from week three; those cards then carry the day into the late afternoon), so they cannot all be done by
 // noon; the count grows by the week (WeeksCount: day 1 and week one 5-6 cards, week two 6-8, week three on 7-9), and so do the kinds
 // (EDayKind: week one the hydrogen strip and the receiver baseline, week two adds the band watch and a late pointing recheck on 3C 286,
 // week three a second pulsar epoch and a Virgo A flux check). Each kind is one of the four known sources and its own control
 // (FSourceRule::Control): the screens and the reel deck as ever. A kind with a place in the sky opens only once its source is up
 // (SourceUp), and a recheck an hour after its source's own card. Pay as DAY-PAY, the week's cap SurveyWeekCapNow ($12 with the switch).
 // TestWeeks: the self-test's override (-1 the switch, 0 off, 1 on).
 static bool DayWorkWeeks();
 static int32 TestWeeks;
 enum class EDayKind : uint8 { HiDrift, Baseline, BandWatch, PointingRecheck, PulsarEpoch, VirgoFlux, Count };
 static int32 KindSource(EDayKind Kind);
 static int32 KindWeek(EDayKind Kind); // the week (0 the first) it is first issued
 static bool KindSky(EDayKind Kind){return KindSource(Kind)!=2;}
 static const TCHAR* KindName(EDayKind Kind);
 static int32 WeeksCount(int32 Seed,int32 Day);
 static void WeeksPlan(int32 Seed,int32 Day,TArray<double>& Opens,TArray<EDayKind>& Kinds);
 static EDayKind DayKind(int32 Seed,int32 Day,int32 Slot); // a day survey's kind (HiDrift with the switch off)
 static constexpr int32 SurveyWeekCapWeeks=12;
 static constexpr double CardsCarryFrom=16*3600.; // WeeksPlan: the early cards carry the day when the later opens from here
 static int32 SurveyWeekCapNow(){return DayWorkWeeks()?SurveyWeekCapWeeks:SurveyWeekCap;}
 static int32 DayCountFor(int32 Seed,int32 Day,bool bMore);
 static int32 DayCount(int32 Seed,int32 Day){return DayCountFor(Seed,Day,DayWorkMore());}
 static bool DaySurveySlot(int32 Slot){return Slot>=DailyCount;}
 static bool DaySurvey(const FCard& Card){return DaySurveySlot(Card.Slot);}
 // The clock of day a day survey opens: 08:00 for the first, the rest placed so that the longest wait from 08:00 to 19:00 over all the
 // day's openings (the early cards' by day included) is as short as the count allows (DaySurveyPlan: the plan's openings, sorted, the
 // early cards' fixed ones and the widest gap), on the five-minute steps.
 static double DaySurveyOpens(int32 Seed,int32 Day,int32 Slot);
 static void DaySurveyPlan(int32 Seed,int32 Day,TArray<double>& Opens,TArray<double>* Fixed=nullptr,double* Widest=nullptr);
 static constexpr double DaySurveyFrom=8*3600.,DaySurveyUntil=19*3600.;
 // DAY-PAY-20261125: a day survey's pay ($1, on time; $0 once lapsed) and the most the day surveys pay in a week. Week one's
 // most: 6 days of at most 4 surveys = 24 cards, capped at $10, so the week-one band ($90 to $130 after the sheet, LOOP-CASH) stays
 // under $150 ($140 at the top).
 static constexpr int32 SurveyPay=1,SurveyWeekCap=10;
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
 static TArray<FCard> Generate(int32 Seed,int32 Day); // the three cards (slots 0-2), as ever
 // DAY-WORK-MORE-20261125: the day's whole deck: the three cards and, with bMore from day 2, its day surveys (DayCountFor cards).
 static TArray<FCard> GenerateWith(int32 Seed,int32 Day,bool bMore);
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
