#pragma once

#include "CoreMinimal.h"

class US47Main;
class FS47FreeformSession;
struct FS47RhythmData;
struct FS47ArcadeLive;
namespace S47InvasionArenas { struct FRecords; }

// ARCADE-WAKES-20261122 (S47ArcadeWakes.cpp; cvar s47.town.ArcadeWakes, default 1, 0 = as before). A night happening of Caliche's: the
// cabinet wakes. The upright cabinet on the Mesa Diner's east walk (S47DinerArcade) is switched off at the wall from one until six. On the
// seed's one night of a week, from night 3, between 01:00 and 03:15 (FS47Happenings' planner, its rhythm row "arcade_wakes": observation,
// hint tier, hours 01 to 05), with the player in Caliche's street and the cabinet in sight or in earshot, it comes on by itself: a thunk,
// the screen warming up from a line, the marquee catching twice, the pool of blue on the walk. Its loop is not its attract loop: a scope
// whose needle swings round and stops on the bearing the player is chasing (the newest live slip from SARO; with none, the way to SARO
// from the cabinet), and, when the player has a take with extra ticks, a row of blocks and dots out along the needle lighting one at a
// time in that take's own rhythm, each with the receiver's own tick in a soft tune made here (no file; Tom hears it first as a WAV from
// -S47ExportSounds). A minute or two, longer while the player stands by it; then the screen collapses to a dot, the tune stops and the
// coin-door lamp blinks once. E while it runs: its high-score table, the player's own three letters at the top (INVASION's, when the
// player has entered any; else S47) over the score that stood since last summer, a short jingle and a thought. It is no danger.
// Noticed by sight (its screen's face in view within 150 m, by its own light) or by ear (within 30 m). What it leaves: a field note in
// the notebook ("arcade_wakes_d<N>", which the night log takes under SEEN AND HEARD), a deed the voice that repeats you may say back,
// the needle's history at the diner for two nights, Dale's word at the start of the next evening's errand call, and the morning sheet's
// line: the diner's owner on the phone, the machine ran all night. F10: "Night events: places", the cabinet wakes.
namespace S47ArcadeWakes
{
 SIGNAL47_API bool On();
 inline constexpr const TCHAR* Id=TEXT("arcade_wakes");
 inline constexpr const TCHAR* KeyPrefix=TEXT("arcade_wakes_d");
 // The rules, pure: switched off at the wall from one until six (clock hours); drawn from night 3 on the seed's one night of each week
 // (nights 1-7, 8-14, ...), at the usual chance (times the week's worth of an observation), between 01:00 and 03:15 (night hours).
 inline constexpr int32 FromNight=3;
 inline constexpr double OffFrom=1.,OffTo=6.,DrawFrom=25.,DrawSpan=2.25;
 inline constexpr float Usual=.8f;
 inline constexpr uint32 Salt=0x41524344u;
 SIGNAL47_API bool OffAt(double ClockHour);
 SIGNAL47_API int32 WeekNight(int32 Seed,int32 Night); // the week's one night it may wake (0: none in that week)
 SIGNAL47_API bool WeekSpent(int32 LastDay,int32 Night); // it already woke this week (LastDay 0: never)
 // Its rhythm row, added in code when the file has none (with the cvar on): no file under Content changes for it.
 SIGNAL47_API void AddRow(FS47RhythmData& D);
 // How long it plays (seconds of the night's pace) and how long more while the player stands by it, and the cap.
 inline constexpr double KeepM=20.,KeepFor=15.,MaxLen=360.,HeardM=30.,SeenM=150.,StartM=160.;
 SIGNAL47_API double LenOf(int32 Seed,int32 Night);

 // ---- what it echoes, and its pictures (128 x 96, top row first) ----
 inline constexpr int32 W=128,H=96,MostTicks=12,SweepFrames=8;
 inline constexpr double SweepStep=.3,GapSecs=.4,TailSecs=1.2,NoTickSecs=2.,WarmSecs=.7,DownSecs=1.4;
 struct FEcho{TArray<double> Ticks;double Az=0;bool bSlip=false;};
 // A take's ticks as the cabinet plays them: from the first, at most MostTicks, squeezed into five seconds.
 SIGNAL47_API TArray<double> TicksOf(const TArray<double>& TakeTicks);
 SIGNAL47_API double CycleOf(const FEcho& E);
 // The kept frames: 0 warm-up, 1 collapse, 2.. the sweep (SweepFrames, the last on the bearing), then one per tick, the held needle, the table.
 inline constexpr int32 WarmFrame=0,DownFrame=1,SweepFirst=2;
 inline int32 TickFirst(){return SweepFirst+SweepFrames;}
 inline int32 HoldFrame(const FEcho& E){return TickFirst()+E.Ticks.Num();}
 inline int32 ScoreFrame(const FEcho& E){return HoldFrame(E)+1;}
 inline int32 FrameCount(const FEcho& E){return ScoreFrame(E)+1;}
 SIGNAL47_API int32 FrameAt(const FEcho& E,double Phase); // the frame for a phase of its loop (seconds from the loop's start)
 SIGNAL47_API TArray<FColor> Picture(const FEcho& E,int32 Frame,const FString& Letters);
 // The three letters at the top of its table: INVASION's last when the player has ever entered any, else "S47". bOwn: the player's own.
 SIGNAL47_API FString LettersOf(const S47InvasionArenas::FRecords& R,bool& bOwn);
 // The marquee as it catches (0..1 for seconds since the thunk): twice, never more than three swells a second; steady with calm flashes.
 SIGNAL47_API float MarqueeK(double T,bool bCalm);
 // The sounds, made here (mono at Hz): the loop's tune (one cycle, silent at both ends), and the high-score entry's jingle.
 SIGNAL47_API TArray<float> Tune(const FEcho& E,float Hz);
 SIGNAL47_API TArray<float> Entry(float Hz);

 // ---- what it leaves ----
 // Outcome 0: seen or heard from off; 1: stood by it while it ran; 2: read its table.
 SIGNAL47_API FString Record(const FString& Clock,int32 Outcome,bool bTicks,bool bOwn);
 SIGNAL47_API FString DeedOf(int32 Outcome);
 SIGNAL47_API FString Thought(bool bOwn,bool bAgain);
 SIGNAL47_API FString SheetLines(const FS47FreeformSession& F,int32 Night);   // the morning sheet of that night: the owner's call
 SIGNAL47_API FString SheetToast(int32 Night); // 08:00's toast for a sheet that paid nothing and has the owner's call: the call, no pay, no stamp
 SIGNAL47_API FString DaleLead(const FS47FreeformSession& F,int32 Night);     // what Dale says first on the evening's errand call
 SIGNAL47_API void DaleLeadSaid(const FS47FreeformSession& F,int32 Night);      // once his message went out: said, once
 // The morning sheet is printed for a night that paid nothing, too, once the cabinet's note is kept (FS47FreeformSession::NightPay).
 SIGNAL47_API void SheetOwed(FS47FreeformSession& F);
 // E on the cabinet (S47DinerArcade): true when the happening holds it and took the use.
 SIGNAL47_API bool Use(US47Main* M);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
