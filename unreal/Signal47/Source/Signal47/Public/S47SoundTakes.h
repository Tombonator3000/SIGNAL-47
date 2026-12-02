#pragma once
#include "CoreMinimal.h"

class US47Audio;
class AS47Walker;

// SOUND-CONTENT-20261202 (FELT-0212 sound audit, slice B: content and creatures). The bought recordings are the owner's (Cosmos footsteps,
// Ultimate SFX horror folders), cut into Content/Licensed/Raw (git-ignored) as lic:<id>; without them everything here falls back to the
// sounds the game had before. Every rule is behind its own switch (default 1; 0 = exactly as before):
//
//   s47.audio.CrouchTakes    the player's steps from the bought takes: kept low lic:stepc_<kind>_<n> (a crouched walk, softer by
//                            itself), landing from a jump lic:land_<kind>_<n>; walking stays US47Audio::Step's (its lic:step_* pick of 10 Nov).
//                            Each step is remembered (take, gain, rate, filter, when) for the steps behind.
//   s47.audio.EchoSteps      the steps behind (FS47NightEvents "steps") copy the player's: the same take at the same rate, at the
//                            player's own pace, each a few hundredths of a second off (EchoErrMin..EchoErrMax). Never exactly in time.
//   s47.audio.AlienStepsReal the small ones' feet (FS47RoswellAudio) from the crouched-walk takes on the ground the listener is on,
//                            pitched 1.15-1.3 (a small, light body), irregular: a late foot, now and then a dragged second scuff.
//   s47.audio.DreadPool      the scare hits and the dread beds (FS47EncounterSound) from four or five takes per kind, in an order
//                            drawn per night; never the same take twice in a row (PoolPick).
//   (s47.audio.PreScareVacuum, slice A) ScareVacuum: the vacuum before a scare's hit, never twice within VacuumApart seconds.
namespace S47SoundTakes
{
	SIGNAL47_API bool CrouchTakesOn();
	SIGNAL47_API bool EchoStepsOn();
	SIGNAL47_API bool AlienStepsRealOn();
	SIGNAL47_API bool DreadPoolOn();

	// ---------- pure (tested) ----------
	/** The take set a surface word plays ('tile' and 'vinyl' are the concrete takes, open land the dirt). */
	SIGNAL47_API FString TakeKind(const FString& Surface);
	/** US47Audio::Step's low-pass per surface (the same table, S47AudioWeb.cpp STEPS). */
	SIGNAL47_API float StepLp(const FString& Surface);
	/** Index 0..Count-1 for the Turn-th pick of a pool on Night: the pool in an order drawn per night (and per Salt), never Last. */
	SIGNAL47_API int32 PoolPick(int32 Count, int32 Night, int32 Turn, int32 Last, uint32 Salt = 0);
	/** The steps behind: when each of N comes (seconds from the start), copying the player's pace (their last step times, oldest first)
	 *  with a small error on every interval: |error| in [EchoErrMin, EchoErrMax]. Too few steps known: the old pace (.55-.7 s). */
	constexpr double EchoLead = .35, EchoErrMin = .012, EchoErrMax = .045, EchoGapMin = .32, EchoGapMax = .95;
	SIGNAL47_API TArray<double> EchoTimes(const TArray<double>& PlayerStepTimes, int32 N, uint32 Seed);
	/** A small one's footfall: playback rate in [AlienRateMin, AlienRateMax], a late foot (0..AlienLateMax s), sometimes a dragged scuff. */
	constexpr float AlienRateMin = 1.15f, AlienRateMax = 1.3f; constexpr double AlienLateMax = .06;
	struct FAlienStep { float Rate = 1.2f; double Late = 0; bool bDrag = false; double DragAfter = .1; float DragGain = .35f; };
	SIGNAL47_API FAlienStep AlienStep(uint32 Pick);
	/** The vacuum's rate limit: a vacuum may come when none came in the last VacuumApart seconds. */
	constexpr double VacuumApart = 20.;
	SIGNAL47_API bool VacuumDue(double Now, double LastAt);

	// ---------- the game ----------
	/** The ids of a take set present in this build: lic:<Prefix>_<Kind>_0.. (stops at the first missing one). */
	SIGNAL47_API TArray<FString> Takes(const US47Audio* A, const TCHAR* Prefix, const FString& Kind, int32 Max = 8);
	/** The player's footstep (the walker's OnStep): the bought take kept low or landing; else (walking too) US47Audio::Step as before. */
	SIGNAL47_API void PlayerStep(US47Audio* A, const FString& Surface, const AS47Walker* W);
	/** The same with the walker's state given (bAirNow: in the air at this step; CrouchK: how low, 0..1). */
	SIGNAL47_API void PlayerStepWith(US47Audio* A, const FString& Surface, bool bAirNow, double CrouchK);
	/** The player's last steps as heard (game thread; T on the audio clock). Name empty: a step US47Audio::Step picked itself (Gain, Lp
	 *  and Kind are still its level, filter and take set). */
	struct FHeardStep { FString Name; float Gain = 0.f, Rate = 1.f, Lp = 0.f; double T = 0; FString Kind; };
	SIGNAL47_API const TArray<FHeardStep>& Heard();
	SIGNAL47_API void ForgetSteps();
	/** The vacuum before a scare (US47Audio::Vacuum, slice A) unless one came within VacuumApart s: returns the seconds until the hit
	 *  should land (0: no vacuum, play it now). */
	SIGNAL47_API float ScareVacuum(US47Audio* A, float Seconds);
	/** The self tests switch the vacuum off around the older tests (they count samples at fixed times). */
	SIGNAL47_API void HoldVacuumForTests(bool bHold);

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
