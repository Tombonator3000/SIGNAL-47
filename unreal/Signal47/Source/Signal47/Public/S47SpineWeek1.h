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
 // The bearing as printed, whole degrees, never reading 47 (047, 147, 247, 347, 470 to 479: a degree on, as S47Hap::Bearing).
 SIGNAL47_API int32 LogAz(double Az);
 SIGNAL47_API FString LogToast(double Az,bool bAtDesk);
 SIGNAL47_API FString LogRecord(double Az,bool bAtDesk);
 SIGNAL47_API FString LogKey();

 // ---- the week: one lead a night, what points there, what a miss leaves (for the self-test and F10) ----
 struct FLead { const TCHAR* Id=nullptr; const TCHAR* Pointer=nullptr; const TCHAR* Miss=nullptr; };
 SIGNAL47_API FLead Lead(int32 Night,int32 BigNight);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
