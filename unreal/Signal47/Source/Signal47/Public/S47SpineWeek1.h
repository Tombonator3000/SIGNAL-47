#pragma once
#include "CoreMinimal.h"

// TOM-1127-22, slice 1, second part (Tom 27 Nov: «en hendelse hver natt som leder gjennom hver dag/natt gjennom 30 dager»; plan in
// ~/scratch-bm/night-spine-20261127/PLAN.md, story in Docs/Design/World/UFOHistorie30/05_NETTER_01-10.md). Behind s47.spine.Week1b (1;
// 0 = the game exactly as before) and s47.story.NightSpine. No runner of its own: the pure rules and words here, the world's part in the
// systems that already own them.
//  (a) The big night's aftermath, the night after it (3 when it came on 2, 4 when on 3): its marks wait at their place (they already
//      last a week) and a written row on TONIGHT/NOW points there (FS47Happenings::AftermathRow). Not looked at by dawn of that night
//      (06:00, S47EventsWait's dawn), they are missed: pencilled "marks, missed" on the map, a slip by the phone the next morning, and
//      the ground trodden in when the player does go (no record, no lead).
//  (b) Night 4, 02:14: the array's drives run a few seconds by themselves and the OPS printer strikes one line, the bearing toward the
//      Alderete place and its feed shed (FS47WeekCase::StepArrayLog). From 18:00 the row says be at the desk; resting at SARO wakes
//      at 01:55. Not at the desk, the line waits on the printer (the drives unlogged) until 19:00 on night 5, then it is torn off.
//  (c) Read, the line is the farm's bearing for night 5: the evening's bearing slip to the same farm is not printed again.
//  (d) At 02:14 the drives really run: the dishes turn a few degrees toward the shed (FS47WeekCase::NudgeArray).
// TOM-1127-22, 1 December, later: the rows below (night 2 with the big night on 3; slice 2 behind s47.spine.Weeks24).
namespace S47SpineWeek1
{
 SIGNAL47_API bool On();

 // ---- (a) the aftermath ----
 // The night after the first big night when it came on night 2 or 3; 0 otherwise.
 SIGNAL47_API int32 AftermathNight(int32 BigNight);
 // 06:00 ending the aftermath night (world clock); negative: none.
 SIGNAL47_API double AftermathDawn(int32 BigNight);
 // The row shows: switched on, its night, not found, not missed.
 SIGNAL47_API bool AftermathOpen(bool bOn,int32 BigNight,int32 Night,bool bFound,bool bMissed);
 // Missed now: switched on, not found, at or past the aftermath night's dawn.
 SIGNAL47_API bool AftermathMissed(bool bOn,int32 BigNight,double Clock,bool bFound);
 SIGNAL47_API FString AftermathRow(const FString& Title);
 SIGNAL47_API FString AftermathMissSlip(const FString& Title);
 SIGNAL47_API const TCHAR* AftermathTrodden();
 // The slip is read at SARO the morning after the miss, from half past eight while the marks are still on the map.
 // TOM-1127-22 review: never before 09:30, after the day's hook from the week's case and with Dale not talking (FS47Happenings::StepAftermath).
 constexpr double SlipHour=9.5;

 // ---- (b) the array log, night 4 ----
 constexpr int32 LogNight=4;
 constexpr double LogHour=26.+14./60.;    // 02:14 (FS47Happenings::NightHour)
 constexpr double LogRowFrom=18.;         // the row says be at the desk
 constexpr double LogWakeHour=25.+55./60.; // a rest at SARO wakes at 01:55
 constexpr double LogDeskWithin=.25;      // printed within this of 02:14 with the player in the building: seen printing
 constexpr double LogTornAt=19.;          // night 5's evening: unread, torn off (the evening's slip comes instead)
 // Prints now: switched on, the story's schedule (the case on night 5), night 4, from 02:14 to dawn, not printed yet.
 SIGNAL47_API bool LogDue(bool bOn,bool bStorySchedule,int32 CaseNight,int32 Night,double Hour,bool bPrinted);
 // Can be read now (printed, not read): from 02:14 on night 4 to 19:00 on night 5.
 SIGNAL47_API bool LogReadable(int32 CaseNight,int32 Night,double Hour);
 // TONIGHT/NOW's row on night 4 (empty: none): from 18:00 until printed, then until read.
 SIGNAL47_API FString LogRow(bool bOn,bool bStorySchedule,int32 CaseNight,int32 Night,double Hour,bool bPrinted,bool bRead);
 // INTEG-FIX-20261201: where a spine row goes on TONIGHT/NOW (US47Flow's note): the story lead when none stands, else a task line beside
 // it (the aftermath's marks beside night 4's desk row too: never hidden while its miss slip can come). None: no row.
 enum class ERowSlot : uint8 { None, Lead, Task };
 SIGNAL47_API ERowSlot RowSlot(const FString& Lead,const FString& Row);
 // The bearing as printed, whole degrees, never reading 47 (047, 147, 247, 347, 470 to 479: a degree on, as S47Hap::Bearing).
 SIGNAL47_API int32 LogAz(double Az);
 SIGNAL47_API FString LogToast(double Az,bool bAtDesk);
 SIGNAL47_API FString LogRecord(double Az,bool bAtDesk);
 SIGNAL47_API FString LogKey();

 // ---- (d) the 02:14 drives: the dishes on remote turn a few degrees toward the shed's bearing by themselves (FS47WeekCase::NudgeArray),
 //      slow enough to be seen from the control room's windows; never more than LogNudgeDeg, at LogSlew degrees a second.
 constexpr double LogNudgeDeg=7.5,LogSlew=2.5; // three seconds of the drives
 // Where a dish on remote is sent at 02:14 from CurAz toward ShedAz (degrees, 0 to 360): toward it by at most LogNudgeDeg; already on it
 // (within a degree), the same few degrees past it, so that the drives are seen to run either way.
 SIGNAL47_API double LogNudgeAz(double CurAz,double ShedAz);

 // ---- the week: one lead a night, what points there, what a miss leaves (for the self-test and F10) ----
 struct FLead { const TCHAR* Id=nullptr; const TCHAR* Pointer=nullptr; const TCHAR* Miss=nullptr; };
 SIGNAL47_API FLead Lead(int32 Night,int32 BigNight);

 // ---- the spine's own rows through FS47Happenings (TOM-1127-22: slice 1's night 2 and slice 2) ----
 // Night 2 when the first big night is planned for night 3 (s47.spine.Week1b), and nights 8, 10, 14, 19, 21 and 22 (s47.spine.Weeks24, 1; 0 = as
 // before): an existing happening scheduled for its night as nights 6 and 7 are (FS47Happenings::SpineLead: forced into the plan, due
 // From to Until, never handed away, the rhythm asked as the floor asks it), at its place, waiting there for the player (it starts only
 // when the player comes, or lies there until dawn), a written row on TONIGHT/NOW pointing at it, and a miss: by the dawn ending the night
 // not met or not looked at, pencilled "<pin>, missed" on the map until the next evening (S47EventsWait::MissedKeepS) and a slip by the
 // phone at SARO the next morning (from SlipHour, while nobody talks).
 SIGNAL47_API bool WeeksOn();
 struct FRow
 {
  int32 Night=0;
  const TCHAR* Lead=nullptr;      // the lead's id in Lead() (n08_carcass)
  const TCHAR* Happening=nullptr; // FS47Happenings' event it schedules
  double From=-1,Until=-1;        // hours of the night (after midnight over 24): due from, and waits for the player until
  const TCHAR* Place=nullptr;     // its place in FS47EventPlaces (a miss is pencilled there); nullptr: the site it leaves (carcass)
  const TCHAR* Pin=nullptr;       // the map's word for it when missed
  const TCHAR* Row=nullptr;       // TONIGHT/NOW's row (%s: the site's place, carcass only)
  const TCHAR* Slip=nullptr;      // the slip the morning after a miss (%s: the place)
  const TCHAR* Gone=nullptr;      // carcass: what is left when the player goes after the miss after all
  bool bWeek1b=false;             // its switch: s47.spine.Week1b (true) or s47.spine.Weeks24
 };
 // The row of a night by itself (nullptr: none), whatever the switches and the big night.
 SIGNAL47_API const FRow* RowOf(int32 Night);
 // Scheduled: the night's row, its switch on, and night 2's only when the first big night is planned for night 3.
 SIGNAL47_API const FRow* Scheduled(int32 Night,int32 BigNight,bool bWeek1b,bool bWeeks24);
 // TOM-1127-22 (slice 2 rest): a Weeks24 row gives way to a big night: none on the night a round is planned for (PlannedBig, its
 // FS47Happenings::BigPlan) or came on (CameOn; 0: none). Tom's fixed nights (13, 16, 25) hold no row; with the old windows a round
 // may come on 14 or 19, and then that night is the big night's alone.
 SIGNAL47_API bool BigHolds(int32 Night,int32 PlannedBig,int32 CameOn);
 // Review (1 Dec): a row is never booked missed for what the player could not help. Its night's planned mission holds its place: no
 // row that night (MissionTakes). And it is missed at dawn only if, at some moment while it was up (From to Until, not begun), nothing
 // but the player's absence kept it back (OpenNow): a scenario, the big night on the ground, the mission at its place, the week's case
 // holding the night or another happening on the ground the whole time, and the row lapses with no pencil and no slip.
 struct FHeldBy{bool bScenario=false,bBig=false,bMission=false,bCase=false,bOtherOn=false;};
 SIGNAL47_API bool HeldForOthers(const FHeldBy& H);
 SIGNAL47_API bool MissionTakes(const FRow& R,const TArray<FString>& MissionPlaces);
 SIGNAL47_API bool OpenNow(const FRow& R,double NightHour,bool bStarted,const FHeldBy& H);
 // HOOK-WAITS-20261203 (S47Crosstalk.h, s47.hive.HookWaits; SPILLERREISE.md 2 «Ett sted per natt»): a night's row yields to a lure
 // caught on that night whose hook has met the player (bEngaged: its hook shown, or the player arrived in its circle, or followed out;
 // a catch alone, refused hook or player at home, keeps the row), before the row has begun. The spine has no later night to move a row to (one row a night, each with its own
 // night's happening and place; 14 has the shack), so the row is skipped: given up as a row held by others all its hours is (no pencil,
 // no slip, its happening not due). Week 1b's night 2 never yields (week one's lure gives no bearing). bOn false: never. Pure.
 SIGNAL47_API bool YieldsToLure(bool bOn,const FRow* R,bool bLureCaught,bool bEngaged,bool bStarted);
 // director.json's from_day does not hold back a scheduled row's own happening on its night (carcass is from day 22, its row night 8).
 SIGNAL47_API bool FromDayWaived(bool bWeeks24,const FString& Id,int32 Night);
 SIGNAL47_API FString RowText(const FRow& R,const FString& Title);
 SIGNAL47_API FString SlipText(const FRow& R,const FString& Title);
 // The dawn (06:00) ending a night, world clock: a row not met by then is missed.
 SIGNAL47_API double MissAt(int32 Night);
 // The slip about a miss of MissNight is read now: the next morning from SlipHour to 20:00.
 SIGNAL47_API bool SlipDue(int32 MissNight,double Clock);

 // ---- night 16 (s47.spine.Weeks24): the sabotage certain (FS47Attention::StepSabotage) ----
 // Tonight a hand comes to the array whatever the attention reads: from 23:30 once the player is at SARO (it waits for them there), and
 // from 04:00 anyway (then nobody heard the alarm, and the slip the next morning says so). The big night's round 2 (02:06 to 03:36) holds
 // it as it holds every sabotage (FS47ScriptPlayer::BigEvent).
 constexpr int32 SabNight=16;
 constexpr double SabFrom=23.5,SabAnyway=4.;
 // Hour: the clock's hour (0 to 24), as FS47Attention::SabotageHours reads it.
 SIGNAL47_API bool SabotageNow(bool bOn,int32 Night,double Hour,bool bAtSaro);
 // TOM-1127-22 review: night 16 is also the big night's round 2 (BigFixedNight(2)): from SabBigBefore before its planned hour to
 // SabBigAfter after it the hand waits (ClockHour 0 to 24; BigHour of the night, over 24 after midnight). From 04:00 the cap holds.
 constexpr double SabBigBefore=.25,SabBigAfter=100./60.;
 SIGNAL47_API bool SabHeldForBig(int32 Night,int32 BigNight,double BigHour,double ClockHour);
 // TONIGHT/NOW's row on night 16 (empty: none), NightHour as FS47Happenings::NightHour: from 18:00 until it has come.
 SIGNAL47_API FString SabotageRow(bool bOn,int32 Night,double NightHour,bool bCame);
 // INTEG-FIX-20261201: the window on the world clock: SARO's from 23:30 of night 16 (a rest there wakes at it, FS47FreeformSession::
 // StoryRest), closed at 05:00. A rest from From to To that ends at or past the close, begun before it, skipped it (SabSkipped): the relay
 // is taken on waking (FS47Attention::SpineSabSkipped).
 SIGNAL47_API double SabOpensAt();
 SIGNAL47_API double SabClosesAt();
 SIGNAL47_API bool SabSkipped(bool bOn,double From,double To);
 SIGNAL47_API const TCHAR* SabotageSlip();

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
