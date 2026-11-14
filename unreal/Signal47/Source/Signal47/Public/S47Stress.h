#pragma once

#include "CoreMinimal.h"

class US47Main;

// STRESS-20261108: the player character's strain, 0 to 1, with no number on the screen. It rises near danger (something dangerous
// close by, as FS47Omen has it at the player's eyes; a figure close by; being taken, and a while after) and falls slowly where it is
// safe (indoors at SARO). The dark outside without a lamp and the night going quiet are a small unease of their own, kept under
// the breathing: heavy breath means something is near, not that it is night (M2 critic). Three things show it, and none of them
// while it is low: a darker edge (SS47Hud paints it), a view a little narrower (AS47Walker::FovScale) and heavier breathing (the
// walkie's breath, S47Walkie::Breath, through the sfx bus; OnBreath is the hook for a recorded breath later). Breathing that hard
// can be heard a few metres off (HeardWithin, for whatever listens). Held by US47Main::Stress, stepped each frame after the
// flashlight.
struct FS47StressIn
{
	/** How dangerous what is near the player is, by how near, 0 to 1 (FS47Omen::Level: an event somewhere else is not near). */
	double Danger = 0;
	/** How near a real presence is, 0 to 1, and whether it is in view / hunting. */
	double Presence = 0;
	bool bSeen = false, bHunting = false;
	/** Outdoors in the dark (Darkness 0 at the edge of dusk to 1 in full night) with no lamp lit. */
	bool bDark = false;
	double Darkness = 1;
	/** Being taken now; and seconds since the last time (a large number: not lately). */
	bool bTaken = false;
	double SinceTaken = 1e9;
	/** Taken and gone: the picture and the sound are away (FS47Taken::EStage::Away), so no breath is heard. */
	bool bAway = false;
	/** Indoors at SARO: the stress falls faster here. */
	bool bSafe = false;
	/** The night has gone quiet round the player (FS47Soundscape: something is coming): a small unease of its own. */
	bool bHush = false;
	/** FATIGUE-20261108: how tired, 0 to 1 (FS47Fatigue::Level): the strain comes on faster and goes slower. */
	double Tired = 0;
	/** VISIBLE-GEAR-20261114 (the critics agreed, Tom 14 November): seconds the player has stood still on SARO's stoop, or still with
	 *  the mug or a cigarette in the hand (FS47Handling::PausedFor, Freeform only); and whether something is going on (a happening on
	 *  the ground, or a danger met that still lasts). */
	double PauseSeconds = 0;
	bool bEvent = false;
};

class SIGNAL47_API FS47Stress
{
public:
	explicit FS47Stress(US47Main* Main) : M(Main) {}

	/** Every frame (game time: not while a menu or a paper holds the game). */
	void Step(double Dt);
	/** A new night, the title, a save opened: calm again. */
	void Reset();
	/** A start, at once (a covey going up from under the feet in the dark, FS47Animals): at least this much, falling as usual. */
	void Startle(double Jolt) { S = FMath::Max(S, FMath::Clamp(Jolt, 0.0, 1.0)); }

	/** 0 to 1. */
	double Level() const { return S; }
	/** How far off the player's breathing can be heard just now, metres: a few metres for a moment after each hard breath when
	 *  near panic, 0 otherwise (for FS47RoswellBrain's ears, as the walkie's noise is). */
	double HeardWithin() const { return SinceBreath < 1.2 ? BreathReach(S) : 0.0; }
	static double BreathReach(double Strain);
	/** The edge's darkness (alpha at the very edge, 0 when calm) and how far in it reaches (share of the screen, 0 when calm). */
	double Vignette() const { return VignetteAlpha(S); }
	double VignetteReach() const { return VignetteReachOf(S); }
	/** Called as each breath is drawn: the stress level and the breath's strength. Sound can be attached here later. */
	TFunction<void(double, double)> OnBreath;
	int32 Breaths() const { return BreathCount; }

	// ---------- the pure rules (tested) ----------
	/** Where the stress is heading with these inputs. The terms combine as chances do, so two worries are more than one, never over 1. */
	static double Target(const FS47StressIn& In);
	/** One step of Dt seconds from Cur toward Target: up quickly, down slowly (faster in a safe place). Tired: faster up, slower down
	 *  (FS47Fatigue::StressRateOf). */
	static double Advance(double Cur, double Target, double Dt, bool bSafe, double Tired = 0, double Ease = 1);
	/** VISIBLE-GEAR-20261114: a pause. With the danger over (nothing near, nothing going on, the night not gone quiet, where it heads
	 *  low) and the player standing still on the stoop or with the mug or a cigarette for PauseAfter seconds, it falls this many times
	 *  as fast (Advance's Ease); 1 otherwise. Nothing on the screen: the breathing and the view come back sooner. No health in it. */
	static double PauseEase(const FS47StressIn& In, double Target);
	static constexpr double PauseFactor = 2, PauseAfter = 20, PauseCalm = 0.3;
	/** DISCOVER-20261114: this step's fall, under the pause (Ease over 1), took the strain from at or over the narrower view's mark
	 *  (0.35) to under it: the pause has done something the player can feel (FS47FreeformSession::PauseEased says it). */
	static bool PauseEased(double Was, double Now, double Ease);
	static double VignetteAlpha(double Strain);
	static double VignetteReachOf(double Strain);
	static double FovScaleOf(double Strain);
	/** Seconds between breaths (0: none at this level) and the breath's strength. */
	static double BreathGap(double Strain);
	static double BreathStrength(double Strain);
	/** AFTER-TAKEN-20261109: where the strain is when the player comes to after being taken: dazed, a faint edge, no hard breathing. */
	static double OnWaking(double Strain);

	static bool SelfTest(TArray<FString>& Lines);

private:
	US47Main* M = nullptr;
	double S = 0, ReadIn = 0, BreathIn = 2, SinceTaken = 1e9, SinceBreath = 1e9;
	bool bWasTaken = false, bLog = false, bLogChecked = false, bPauseLogged = false;
	int32 BreathCount = 0;
	FS47StressIn Inputs;
	FS47StressIn Read();
	void Breathe(double Dt);
};
