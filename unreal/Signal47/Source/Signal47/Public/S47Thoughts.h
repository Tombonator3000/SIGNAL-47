#pragma once
#include "CoreMinimal.h"
class US47Main;

// D46-5-20261110 (Tom, d46: «Snakker til seg selv»): the player's own short thoughts on the screen when something happens at night, in
// the typewriter face (Special Elite), plain and deniable. Through the one queue (US47UI::Thought, S47Thought in S47UI.h), so one at a
// time and never over a voice or Dale's caption. Each event has a small pool; a line never repeats at once for the same key. At most
// one thought in Cooldown real seconds (not the game's clock). Never says what it is, never a spoiler word.
namespace S47Thoughts
{
 inline constexpr double Cooldown=90.;       // real seconds between two thoughts
 inline constexpr int32 MaxLen=48;           // a line is one short breath
 // The pool for a happening's id (FS47Happenings::Ids()) or one of the places' own keys ("peek", "roof", "noise"). Empty: none.
 const TArray<FString>& Pool(const FString& Key);
 // Every key with a pool, for the self-test.
 const TArray<FString>& Keys();
 // Pure: which line (0..Count-1) for a roll in 0..1 that is not Last (-1 none yet).
 int32 PickIndex(int32 Count,int32 Last,double Roll);
 // Pure: whether a thought may come now (real seconds).
 bool May(double NowReal,double LastReal);
 // As the night's events ask: a thought for Key, if the pool, the cooldown and the screen allow. True when one was sent.
 bool Think(US47Main* M,const FString& Key);
 // EVIDENCE-DOSSIER-20261113 slice 3: one line of the player's own (a file's habit at HABITS, S47Dossier::HabitHourThought and
 // HabitLampThought), under the same cooldown and screen rules as Think. Tag: for the log. True when it was sent.
 bool ThinkLine(US47Main* M,const FString& Line,const TCHAR* Tag);
 // UI-20261112 (Tom: «flere anledninger»): more occasions, each its own pool, all under the same cooldown.
 //  "find": a field record the player has just found out on the land (FS47FreeformSession::RecordEvidence);
 //  "two": once a night as the clock passes 02:00; "anomaly": the chart off the printer shows a discrepancy;
 //  "tired", "exhausted": in a heavy spell, by how tired (FS47Fatigue).
 inline constexpr double TiredFrom=.55,ExhaustedFrom=.8;
 // Pure: the pool for this tiredness (FS47Fatigue::Level), empty up to TiredFrom.
 const TCHAR* TiredKey(double Tired);
 // Pure: "find" for an evidence id that is a find out on the land (a place, a trace), empty for the desk's, a case's and the rest.
 const TCHAR* FindKey(const FString& EvidenceId);
 // Pure: whether the game's clock (seconds, FS47FreeformSession::Clock) went past 02:00 between Prev and Now while being played
 // (a rest or lost time that jumps over it is not it).
 bool PassedTwo(double PrevClock,double NowClock);
 // A thought for Key in After seconds of play (never over a panel: it waits until the panel is shut, and for the cooldown a while).
 void Later(const FString& Key,double After=1.2);
 // Every frame (US47Main::Step): the clock's 02:00 and the thoughts that wait.
 void Step(US47Main* M,double Dt);
 // UI-20261112 (Tom: «gli bort fadende i forskjellige retninger hver gang»): as a thought goes it drifts a little way off, a new
 // way each time. DriftAngle: degrees (0 right, 90 down) at least DriftApart from the last one, for a roll 0..1. DriftOffset: how
 // far along it at K (0 just going, 1 gone), in the mock's pixels; nothing with reduced motion (bStill). Both pure.
 inline constexpr double DriftPx=46.,DriftSecs=1.4,DriftApart=70.;
 double DriftAngle(double LastDeg,double Roll);
 FVector2D DriftOffset(double Deg,double K,bool bStill);
 // MORE-THOUGHTS-20261115 (Tom 15 November, d74: «går litt tregt da mange arrays er offline»). The receiver crawling with part of
 // the array down: a take that runs more than 1.5 times its normal time (FS47FreeformSession::ArrayMeasurementRate under SlowRate),
 // once it has run SlowAfter seconds of source time, is thought about once a take and at most once in SlowGapClock seconds of the
 // game's clock ("slow_rx"). Once that was said, the take (that one or a later) running BetterBy faster, or no longer slow, says so once ("rx_better").
 inline constexpr double SlowRate=1./1.5,SlowAfter=3.,SlowGapClock=600.,BetterBy=.08;
 // Pure: a measuring rate (0 blocked, 1 the whole array) that is slow enough to be felt. A blocked array (0) is not slow: it stops.
 bool Slow(double Rate);
 // Pure: whether the slow thought comes now. LastSlowClock: when it last came (game clock, -1e9 never).
 bool SlowSays(bool bIntegrating,double Rate,double Elapsed,bool bSaidThisTake,double ClockNow,double LastSlowClock);
 // PLAYLOG-20261124: the slow thought's pool for the game clock: "slow_rx_day" from 06:00 to 19:00 (no "tonight"), else "slow_rx". Pure.
 const TCHAR* SlowKey(double Clock);
 // Pure: whether a take at RateNow is felt to go faster than the one the slow thought was said at (SaidRate; negative: none said).
 bool Better(double SaidRate,double RateNow);
 // MORE-THOUGHTS-20261115: the everyday ones (a take ending clean or odd, a card filed, back at SARO from out on the land, three
 // o'clock, the day's first rain, the walkie quiet a long time, the first fresh marks): each under the one cooldown and, together,
 // at most one in AmbientGap real seconds, so they never nag. They wait their turn (Later) and are let go if it does not come.
 inline constexpr double AmbientGap=180.,BackAway=300.,WalkieQuiet=1200.,RainFrom=.25;
 // N-32 (s47.thought.QuietReal): the quiet walkie is felt only after WalkieQuietLong game seconds (90 min) of silence; on the evening his bench is
 // empty before the big night (hush) after WalkieQuietHush (25 min), as its own pool "walkie_hush".
 inline constexpr double WalkieQuietLong=5400.,WalkieQuietHush=1500.;
 // Pure: whether the quiet-walkie thought is due. Since: game seconds since his last line. bReal false: the old fixed WalkieQuiet, no hush case.
 bool QuietDue(double Since,bool bHush,bool bHailing,int32 Waiting,bool bReal=true);
 bool Ambient(const FString& Key);
 // Pure: whether a thought for a key of that kind may come now (real seconds; LastAny: any thought, LastAmbient: an everyday one).
 bool MayKind(bool bAmbient,double NowReal,double LastAny,double LastAmbient);
 // Pure: the thought for a job's stage going from Was to Now (FS47FreeformSession::EJobStage as uint8), bAnomaly the card's: a take
 // ending clean ("take_clean"), odd ("take_odd"), a card filed ("filed"); empty for the rest.
 const TCHAR* StageKey(uint8 Was,uint8 Now,bool bAnomaly);
 // Pure: whether the game's clock went past Hour:00 between Prev and Now while being played (PassedTwo is Hour 2).
 bool PassedHour(double PrevClock,double NowClock,int32 Hour);
 // A field record just kept (FS47FreeformSession::RecordEvidence): the first fresh marks of a session have their own thought
 // ("trace_first"), the rest of the finds out there "find" (FindKey).
 void Found(const FString& EvidenceId);
 bool SelfTest(TArray<FString>& Lines);
}
