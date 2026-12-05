#pragma once

#include "CoreMinimal.h"

class US47Main;
SIGNAL47_API double S47BreathHeard(); // SOUND-MOOD-20261203: S47Breath::HeardWithin (S47Breath.cpp)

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
	/** N-72 (s47.body.DarkAfter): the dark after a taking, 0 to 1 (ScarFor): the dark is no longer under the breathing. */
	double DarkScar = 0;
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
	/** FELT-0212 (s47.sneak.Felt): how low the player is (AS47Walker::Sneak, 0 standing to 2 hidden under a table) and whether a lamp
	 *  shows them. The strain's Target does not read them; only the hidden player's tells do. */
	double Lowness = 0;
	bool bLit = false;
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
	void Startle(double Jolt) { S = FMath::Max(S, FMath::Clamp(Jolt, 0.0, 1.0)); SPlain = FMath::Max(SPlain, FMath::Clamp(Jolt, 0.0, 1.0)); }

	/** 0 to 1. */
	double Level() const { return S; }
	/** N-72: the strain without the dark after's scar (Level on a night with none): for what must not lose its quiet to the scar (dead air). */
	double LevelWithoutScar() const { return FMath::Min(S, SPlain); }
	/** How far off the player's breathing can be heard just now, metres: a few metres for a moment after each hard breath when
	 *  near panic, 0 otherwise (for FS47RoswellBrain's ears, as the walkie's noise is). */
	double HeardWithin() const { return FMath::Max(SinceBreath < 1.2 ? BreathReach(S) * (bFelt ? BreathMuffle(HideK) : 1.0) : 0.0, S47BreathHeard()); } // FELT-0212: muffled when hidden; SOUND-MOOD-20261203: a gasp

	static double BreathReach(double Strain);
	/** The edge's darkness (alpha at the very edge, 0 when calm) and how far in it reaches (share of the screen, 0 when calm). */
	// FELT-0212 (s47.sneak.Felt): hidden (low and dark), the edge deepens a little whatever the strain (HideEdge); 0: as before
	double Vignette() const { return bFelt ? FMath::Max(VignetteAlpha(S), HideEdge(HideK)) : VignetteAlpha(S); }
	double VignetteReach() const { return bFelt ? FMath::Max(VignetteReachOf(S), HideReach(HideK)) : VignetteReachOf(S); }
	/** FELT-0212: how hidden the player feels now, 0 to 1 (eased), and the heartbeats heard so far. */
	double Hidden() const { return HideK; }
	int32 Heartbeats() const { return HeartCount; }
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
	/** FELT-0212 (s47.sneak.Felt; audit 15: «ingen indikator for lav/skjult»). Low and dark enough to be hard to see (S47Sneak's
	 *  LowAndDark mark and under a table), the player feels it: the edge of the view deepens a little (HideEdge, HideReach), the breath
	 *  is muffled (BreathMuffle: quieter, and heard less far: the consequence), and with something searching near a heartbeat comes,
	 *  felt on the pad (HeartGap: seconds between beats, 0 none), faster the nearer and the more afraid. A lamp on is never hidden. */
	static double HiddenFeel(double Lowness, bool bLit);
	static double HideEdge(double HideK);
	static double HideReach(double HideK);
	static double BreathMuffle(double HideK);
	static double HeartGap(double HideK, double Near, double Strain);
	static bool FeltOn(); // s47.sneak.Felt
	/** N-72 (s47.body.DarkAfter): the nights after a taking (the saved lastTaken, as N-71's SelfDue; three nights): 1, .6, .3 on the
	 *  taking's night + 1, + 2, + 3; 0 on the taking's own night, after, and without a taking. Pure; ignores the switch. */
	static double ScarFor(int32 TakenNight, int32 Night);
	static bool DarkAfterOn(); // s47.body.DarkAfter
	/** HORROR-LADDER-20261202 (s47.sneak.RealHeart 1, horror critique 6): no heartbeat without a real threat. The heartbeat's nearness
	 *  is the walkie's presence and FS47Omen's level of what is really out there (LevelReal: not the felt ladders' own "script:"
	 *  signs); 0: the whole level, as before. Pure. */
	static bool RealHeartOn();
	static double HeartNear(bool bReal, double Presence, double Danger, double DangerReal);

	static bool SelfTest(TArray<FString>& Lines);

private:
	US47Main* M = nullptr;
	double S = 0, ReadIn = 0, BreathIn = 2, SinceTaken = 1e9, SinceBreath = 1e9;
	int32 ScarLogged = 0;
	double SPlain = 0;
	bool bWasTaken = false, bLog = false, bLogChecked = false, bPauseLogged = false;
	int32 BreathCount = 0;
	FS47StressIn Inputs;
	FS47StressIn Read();
	void Breathe(double Dt);
	// FELT-0212: the hidden player's tells
	bool bFelt = false;
	double HideK = 0, HeartIn = 0, HideSaidAgo = 1e9;
	int32 HeartCount = 0;
	void StepHidden(double Dt);
};
