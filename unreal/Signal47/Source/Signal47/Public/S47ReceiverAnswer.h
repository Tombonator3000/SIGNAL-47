#pragma once
#include "CoreMinimal.h"
#include "S47Audio.h"

class US47Main;
namespace S47Dread30 { struct FIn; }

// SOUND-CONTENT-20261202 (FELT-0212 sound audit, item 11; s47.audio.RxAnswer): the receiver answers you. A small recorder keeps the
// last KeepS seconds of the player's own sound (steps, a door, the truck, a switch: what S47DreadEcho::Keeps keeps, near them or their
// own). Rarely, at SARO's receiver at night, the receiver plays back what the player did DelayS (47) seconds ago, exactly 47 s after
// it happened, through the radio bus with the set's band and hiss: you walk in, you sit down, and the receiver plays your own footsteps
// coming in. A real Omen sign at the receiver and a noise that carries (S47Noise) while it plays; a thought after.
//
// This is the receiver at SARO; S47DreadEcho's walkie echo is the set in the player's hand out in the field (its own recorder, its own
// delays). The two share US47Audio::Tap: this one never takes the microphone from the walkie's recorder or the field recorder (the
// field recorder always wins). It wraps whichever recorder holds it; with nobody on it, it listens alone (at SARO, too, where the
// walkie's recorder may not run), letting go for a frame now and then so the walkie's recorder can take it and be wrapped.
//
// When (all pure, MayAnswer): from week 2, on one night a week drawn from the save's seed (never 25 or 27, never the night of or after
// a taking: the dread ledger's bars), between 22:00 and 04:30, on a night when the ledger (S47Dread30) has spent no signature beat yet,
// once that week (saved as "rxanswer:w<week>" in FS47Attention's said keys, so a Continue does not hear it again; a new game starts
// clean). With s47.dread.Ledger 0 the dread beats are off and so is this.
// 0: no recorder, no answer (as before).
namespace S47ReceiverAnswer
{
	SIGNAL47_API bool On();

	constexpr double KeepS = 60, DelayS = 47, WindowS = 8, HissLead = .6;
	constexpr int32 MinSounds = 3, MaxKept = 200;

	struct FHeard { FString Name; FS47Sound O; double T = 0; };

	// ---------- pure (tested) ----------
	/** Keeps H (its T on the audio clock) and lets go of what is older than KeepS before Now (and the oldest past MaxKept). */
	SIGNAL47_API void Keep(TArray<FHeard>& Ring, const FHeard& H, double Now);
	/** What plays now: the sounds heard between DelayS and DelayS - WindowS seconds ago; each is played DelayS after it was heard. */
	SIGNAL47_API TArray<FHeard> Due(const TArray<FHeard>& Ring, double Now);
	/** UFO-TROPES-20261203 (s47.ufo.AnswerBearing): the take kept out on the land (more than FieldFromSaroM from SARO; a new take
	 *  beyond FieldApartM of the last one's place; FieldKept sounds at most), played in place of the last 47 s when it is tonight's, all of
	 *  it in its own order squeezed into the window; and how far round where it was the marks are left at a place (AnswerPlaceM). */
	constexpr double FieldFromSaroM = 350, FieldApartM = 150, AnswerPlaceM = 600;
	constexpr int32 FieldKept = 40;
	SIGNAL47_API TArray<FHeard> FieldTake(const TArray<FHeard>& Field, double Now);
	/** The week's one night for the answer (week 2..4; 0 before week 2). */
	SIGNAL47_API int32 NightFor(int32 Seed, int32 Week);
	/** Whether the receiver may answer now (see the header). bOn: the switch; DoneTonight: the ledger's beats tonight; AnsweredWeek: the
	 *  week it last answered (0: never). */
	SIGNAL47_API bool MayAnswer(bool bOn, const S47Dread30::FIn& In, int32 DoneTonight, int32 AnsweredWeek);

	// ---------- the game ----------
	/** Every frame in Freeform (FS47FreeformAudioDesk::Step): the recorder, and the answer when it may come. bPowered: the receiver's. */
	SIGNAL47_API void Step(US47Main* M, double Dt, bool bPowered);
	/** HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md 2.4 J, week 4: the fourth is yours): the player's own last kept sound (a
	 *  step, a door, the lamp's click; at least MinOwnAge seconds old), played once now as Where says (its place, when, bus, low-pass, rate)
	 *  at Level, the beat's own level it stands in for: normalised to the recording's peak, never louder. Never kept again by this
	 *  recorder. False: nothing kept. OwnGain: the gain for it (Peak <= 0: not known; the kept gain then, capped). Pure. */
	constexpr double MinOwnAge = .3;
	SIGNAL47_API bool PlayOwn(US47Main* M, const FS47Sound& Where, float Level);
	SIGNAL47_API float OwnGain(float Level, float KeptGain, float Peak);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
