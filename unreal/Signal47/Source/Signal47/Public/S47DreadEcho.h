#pragma once
#include "CoreMinimal.h"

class US47Main;

// DREAD-VOICES-20261202 (FELT-0212 slice D, horror master plan beats 1 and 8): the station's own voices turned against the player. Both
// are drawn through the dread ledger (S47Dread30: at most one signature beat a night, never the same form twice, a learned cue once a lie).
//
// 1 The Wrong Call (s47.dread.WrongCall). The operations phone in the control room rings between 01:00 and 04:30, from week 2, at most
// once a week, never on night 27 or its eve. Picked up, it is a real recorded take of the service line's man (the dale_de_design bank,
// FS47DaleVoice; no new spoken line) played wrong: slowed (rate .82), starting in the middle of a word, last night's call again exactly,
// or the same take twice 0.4 s apart. The night's typed sheet says "INCOMING — 00:00" at the minute it rang: nobody called, whatever was
// heard. The first call in week 2 rings at 03:10 exactly, whether anyone is there to hear it or not (it plants night 27's authored line).
// Night 3 (week 1) has the empty ring: nobody on the line, only the sheet's line. The lie (a later week, once): no ring at all; standing
// by the phone at the minute, the take comes faintly out of the handset lying in its cradle, and the sheet has nothing.
// A real Omen source at the phone while a voice plays (Stress stays honest); a heartbeat on the pad. 0: the phone as before.
//
// 8 Walkie Echo (s47.dread.WalkieEcho). From week 2, out of doors, at most once a night: the walkie in hand keys open by itself and plays
// the player's own last 4 to 8 seconds of sound (steps, the truck's door, the generator: what US47Audio played near them, kept by a small
// recorder on US47Audio::Tap while nobody else holds it) after a delay that is never the same twice (twelve delays, drawn without
// replacement). It is a real Omen source while it plays and a noise on the world's channel (S47Noise, as the walkie's own: whatever hears
// noises hears it). Week 4: with no walkie in hand, sitting in the truck, the truck radio carries it. The lie: the set opens on nothing,
// and a moment after it shuts, one of your own steps comes from behind you. 0: as before (no recorder, no echo).
//
// Hooked from FS47Predecessor (S47Predecessor.cpp): Step after its own ring, AnswerPhone first in UsePhone, Stop with it; the ledger is
// saved in its object ("dread").
namespace S47DreadEcho
{
	SIGNAL47_API bool WrongCallOn();
	SIGNAL47_API bool WalkieEchoOn();

	// ---------- the pure rules (tested) ----------
	constexpr int32 EchoVariants = 12, CallVariants = 4;
	enum ECall : int32 { Slow = 0, MidWord = 1, Yesterday = 2, Twice = 3 };
	constexpr float SlowRate = .82f;
	constexpr double TwiceGap = .4, PlantHour = 27. + 10. / 60., CallFrom = 25., CallUntil = 28.5;
	constexpr double EchoMin = 4, EchoMax = 8, EchoLead = .5, NearM = 10;
	/** The delay between the player's sound and its echo for a variant: twelve, all different. */
	SIGNAL47_API double EchoDelay(int32 Variant);
	/** How much of the player's last sound the echo plays (4 to 8 s) and the open hiss before it: Window + Lead = Delay. */
	SIGNAL47_API void EchoSplit(double Delay, double& OutWindow, double& OutLead);
	/** Whether the recorder keeps a sound: placed within NearM of the ear, or the player's own (unplaced, on the effects bus); never the
	 *  music, a radio, a loop or a sound inside another graph. */
	SIGNAL47_API bool Keeps(const FString& Name, const FString& Dest, bool bLoop, bool bInGraph, bool bPlaced, double DistM);
	/** The night's ring, in FS47Happenings::NightHour terms (25 is 01:00): the plant at 03:10, else a minute from 01:00 to 04:30. */
	SIGNAL47_API double RingHour(int32 Seed, int32 Night, bool bPlant, bool bQuiet = false);
	// DREAD-QUIET-20261202 (s47.dread.Quiet): the plant at 03:10:44 (the predecessors' log has that second), and the line's hiss before
	// a picked-up take: QuietLead seconds after the handset's click (the critique's risk: a wrong take must not sound like a bug)
	constexpr double PlantHourQuiet = 27. + 10. / 60. + 44. / 3600., QuietLead = 1.1;
	/** How a take is played wrong: rate, where in it, and a second start (seconds after the first; below 0: none). */
	struct FWrong { float Rate = 1.f; double From = 0; double Second = -1; };
	SIGNAL47_API FWrong WrongPlay(int32 Variant, double Duration, double SpeechStart, double SpeechEnd);
	/** The sheet's line (the clock goes in its margin). */
	SIGNAL47_API FString LogLine();

	// ---------- the game ----------
	SIGNAL47_API void Step(US47Main* M, double Dt, bool bPhoneBusy);
	/** The operations phone picked up: true when it was the wrong call ringing (handled here). */
	SIGNAL47_API bool AnswerPhone(US47Main* M);
	SIGNAL47_API bool Ringing();
	/** A real call on the operations phone: the wrong call's ring and voice stop at once (real calls always win, never overlap). */
	SIGNAL47_API void Yield(US47Main* M);
	/** The player walks away from the phone this far: the wrong voice stops (no tail). */
	constexpr double LeaveM = 4.5, LeaveCradleM = 10;
	SIGNAL47_API void Stop(US47Main* M);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
