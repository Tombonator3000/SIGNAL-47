#pragma once

#include "CoreMinimal.h"

class US47Main;
struct FS47OmenSource;

// N-71 (THEME «investigated back», Tom 5 December): after a taking the gear knows the player. The night after it and the night after
// that (SelfDue: the taking's night + 1 and + 2, from FS47Aftermath::TakenOn, the saved "lastTaken", so a Continue keeps it), the player
// is a weak source of their own, and only the gear reads it, at the player's own moments:
//
//   the lamp      blinks when the player turns sharply on foot with it lit (TurnAcc over TurnSharp; a pulse, then TurnRest)
//   the walkie    goes to hiss as the player raises it (FS47FieldRadio::RaisedByPlayer, its rising edge), never over a line of Dale's or
//                 the air's or WalkieQuiet after one, while OneAtATime, nor during a taking; the audible hiss only (SetOrdinaryNoise)
//   the AM set    crackles as the player gets into the truck with it on (FS47World::bDriving, its rising edge)
//   the watch     hops a minute for about a second, now and then (WatchEvery), one chirp
//   the monitors  roll as the player passes within ScreenNear (2 m) of a control-room screen (FS47Web::CrtGlass), once per pass
//
// None of it goes through FS47Omen: the level, the hush, the animals, the onsets, the stress, the tape's own odd search and the readers
// of Sources() never see it (the omen is a shared owner, read by twenty systems; this stays out of all of them). What it would be as an
// omen source (AsSource: "script:self", residual, Severity .12, Reach 4 m) is kept for the test, which shows that even posted it would
// count nowhere but in LevelAt within 4 m. Nothing the gear does from it goes to FS47Omen::Felt: no sign in the night's tally, no note
// (gearnote), no FS47FeltEvents. The watch's hop never shows :47 (FS47GearFlicker::SelfHopMinutes). The tape: the first recording in these nights gets an odd of its own
// ("script:self"), heard back at SARO and logged, but never in the records, never paid, never counted for the assessment (FS47Tape).
// No text. s47.body.SelfSource 1; 0 exactly as before (every level 0, nothing taken, nothing on the tape).
namespace S47SelfSource
{
	inline constexpr double Severity = .12, Reach = 4;
	inline constexpr double ScreenNear = 2, ScreenRearm = 2.6;     // metres from a screen's glass, horizontal
	inline constexpr double TurnTau = .2, TurnSharp = .7, TurnRest = 6; // radians of turn kept over about TurnTau; seconds between
	inline constexpr double LampPulse = .6, LampSeconds = .9;
	inline constexpr double RadioPulse = .45, RadioSeconds = 1.6, WalkieQuiet = 4; // the hiss only (never gear noise); seconds after a line
	inline constexpr double LampMarkTail = .6; // a blink this long after the pulse is still the player's own (LampMarked)
	inline constexpr double ScreenPulse = .5, ScreenSeconds = 1.5;
	inline constexpr double WatchEveryLeast = 70, WatchEveryMost = 150;
	inline constexpr int32 Nights = 2;
	inline const TCHAR* const Id = TEXT("script:self");

	SIGNAL47_API bool On(); // s47.body.SelfSource

	// ---- the pure rules (tested) ----
	/** The night after the taking and the one after that: TakenNight + 1 and + 2 (never the taking's own night, never + 3). */
	SIGNAL47_API bool SelfDue(int32 TakenNight, int32 Night);
	/** Which of the nights it is (1 or 2), 0 when not due. */
	SIGNAL47_API int32 NightOfTwo(int32 TakenNight, int32 Night);
	/** The turn kept: what was, eased over TurnTau, and this frame's turn (radians, either way). */
	SIGNAL47_API double TurnAcc(double Was, double DYaw, double Dt);
	/** A pulse Peak strong that lasts Seconds, at Left seconds still to go: falls from Peak to 0. */
	SIGNAL47_API double PulseAt(double Peak, double Seconds, double Left);
	/** The source as the omen would have it, at the player's eyes (three-space). */
	SIGNAL47_API FS47OmenSource AsSource(const FVector& At);

	// ---- in play (static, as S47OneNear) ----
	/** Every frame from FS47GearFlicker::Step, after S47OneNear::Frame. Outside Freeform play, with the switch off or not due: all 0. */
	SIGNAL47_API void Frame(US47Main* M, double Dt);
	SIGNAL47_API void Reset();
	/** The gear's levels from the player now (0 to 1), max-combined by the reader with what it had. */
	SIGNAL47_API double Lamp();
	SIGNAL47_API double Radio();
	SIGNAL47_API double Screens();
	/** True once for each moment: the truck's AM set crackles; the watch hops a minute. */
	SIGNAL47_API bool TakeCarCrackle();
	/** The lamp's pulse runs, or ran within LampMarkTail: a blink now is the player's own (not felt, no note, no FS47FeltEvents). */
	SIGNAL47_API bool LampMarked();
	SIGNAL47_API bool TakeWatchHop();
	/** The last Frame found the player a source (switch on, Freeform play, a due night). */
	SIGNAL47_API bool Active();

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
