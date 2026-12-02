#pragma once

#include "CoreMinimal.h"

class US47Main;

// FELT-0212 (Tom 2 Dec: «mye skjer, men merkes ikke»): the game's first haptics, and the few shared "felt" cues the danger slice uses.
//
// S47Rumble::Pulse: a pulse on the local player's pad (APlayerController::PlayDynamicForceFeedback), nothing without a pad, nothing
// outside play, nothing with s47.input.Rumble 0. s47.input.RumbleScale (1) scales every pulse (0 to 2). Kinds shape the motors:
//   Thump      0  both large and small motors: a hit, a hunt starting (the default)
//   Heartbeat  1  two short beats on the left large motor (lub, then dub 0.2 s later, softer)
//   Low        2  the large motors only, long and soft: something big near, the carrier in the ground
//   Tick       3  the right small motor, very short: a needle, a pencil on the map, a step in the dark
// Shape is the pure part (tested); Pulse does it. Pulses counts what was asked for (the self test and the log).
namespace S47Rumble
{
	enum EKind : int32 { Thump = 0, Heartbeat = 1, Low = 2, Tick = 3 };
	struct FMotors
	{
		float Intensity = 0.f, Seconds = 0.f;
		bool bLeftLarge = false, bLeftSmall = false, bRightLarge = false, bRightSmall = false;
		float EchoAfter = -1.f, EchoIntensity = 0.f; // the heartbeat's second beat (EchoAfter below 0: none)
		bool Any() const { return Intensity > 0.f && Seconds > 0.f && (bLeftLarge || bLeftSmall || bRightLarge || bRightSmall); }
	};
	SIGNAL47_API bool On();      // s47.input.Rumble
	SIGNAL47_API float Scale();  // s47.input.RumbleScale, clamped 0 to 2
	SIGNAL47_API FMotors Shape(float Strength01, float Seconds, int32 Kind, bool bOn, float InScale);
	SIGNAL47_API void Pulse(const UObject* WorldContext, float Strength01, float Seconds, int32 Kind = 0);
	SIGNAL47_API int32 Pulses();
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// FELT-0212: cues the danger slice shares (each caller keeps its own switch; these only do).
namespace S47Felt
{
	// s47.ui.DangerPriority (1): a danger cue (a hunt beginning, being found, something near the hidden player) is the player's thought
	// sent as a danger line: the queue shows it at once, before anything waiting, never let go for its age or held for pacing
	// (FS47MessageQueue::EPri::Cue). 0: the plain thought as before (US47UI::Thought).
	SIGNAL47_API bool DangerPriorityOn();
	SIGNAL47_API void DangerThought(US47Main* M, const FString& Text, float Secs = 4.f);
	// The view shakes a little (AS47Walker::Shake, as the door loop's knock does), only with head motion on.
	SIGNAL47_API void Shake(US47Main* M, double Amount);
	// s47.signal.CircleFelt (1): stepping into a bearing circle is felt: the map's paper, a click of the pencil, a soft tick on the pad
	// and a small start of the view. 0: the toast alone, as before. True when it did something.
	SIGNAL47_API bool CircleFeltOn();
	SIGNAL47_API bool CircleEntry(US47Main* M);

	// ---- HORROR-LADDER-20261202 (the horror director's critique of the felt layer, items 1 to 6 and 12; ~/scratch-bm/felt-20261202/
	// horror-critique.md): «the felt layer works mechanically but has become a second HUD». Horror that is felt, not a readout.
	//
	// s47.felt.OneLadder (1): one ladder at a time. The place's ladder (FS47Attention's on-site steps) and a visit's (FS47FarmSite's
	//   interest) used to climb at once; now one owns it (Claim) and the other's steps are dropped while it does (a visit outranks the
	//   place; a claim lapses LadderHold seconds after its owner's last step, or when it lets go). And before the last step there is a
	//   real silence: the night hushes (a hush on FS47Omen that stills the crickets but touches no gear) for 1.5 to 2.5 s (HushSeconds),
	//   and only then the step. 0: both ladders at once, step 3 at once, as before.
	// s47.felt.WeekShape (1): the ladders grow by the week (FeltPlan): week 1 only the first step (no far alien noise); week 2 as it was;
	//   week 3 sooner (the place's marks at 0.8) and the second step's sound moves from one shoulder to the other; week 4 the last step
	//   has no words: silence, then something near, right behind the player. 0: every week as week 2.
	// s47.attention.FeltTiers (1): the place's ladder keeps the owner's hours (Tom 17 Nov: near contact rare before 22:00 and before
	//   night 5): before 22:00 or before night 5 it stops at step 2, with no alien sound (FeltCap). 0: all three steps any time.
	// s47.felt.OffAxis (1): the sounds of the ladders are placed off the line of sight, 110 to 160 degrees round from where the player
	//   looks, behind one shoulder (FeltSoundAt), and the visit's steps sound on the ground they walk on (StepSoundFor: dirt and gravel
	//   out on the land, not concrete). 0: ahead of the camera, concrete, as before.
	// s47.felt.QuietRules (1): no line that says the rules aloud: «Not tonight.», «Lamp off, keep low, or go.», «Time to go.» are gone;
	//   something withdrawing is only steps going off and the night staying a little wrong (an omen of 0.15 for 20 to 40 s); a line that
	//   teaches (how to hide) is said the first time in a save only (FirstTime). 0: the lines as before.
	enum EOwner : int32 { NoOwner = 0, PlaceOwner = 1, VisitOwner = 2 };
	struct FLadder { int32 Owner = NoOwner; int32 Step = 0; double At = -1e9; };
	inline constexpr double LadderHold = 45.0, HushLeast = 1.5, HushMost = 2.5;
	struct FPlan
	{
		int32 MaxStep = 3;         // the last step this ladder may reach tonight (the ones past it are counted, not felt)
		bool bAlienSound = true;   // the far alien noise at the last step
		double AtScale = 1.0;      // the place's marks times this (week 3: sooner)
		bool bMovingStep2 = false; // week 3: the second step's sound moves from one shoulder to the other
		bool bWords = true;        // a thought with the last step
		bool bNearBehind = false;  // week 4: the last step is silence, then something near right behind
		bool Same(const FPlan& O) const { return MaxStep == O.MaxStep && bAlienSound == O.bAlienSound && AtScale == O.AtScale && bMovingStep2 == O.bMovingStep2 && bWords == O.bWords && bNearBehind == O.bNearBehind; }
	};
	SIGNAL47_API bool OneLadderOn();
	SIGNAL47_API bool WeekShapeOn();
	SIGNAL47_API bool FeltTiersOn();
	SIGNAL47_API bool OffAxisOn();
	SIGNAL47_API bool QuietRulesOn();
	// pure: whether Owner may climb to Step now (Now: seconds), and the ladder taken if so. With bOn false always yes, nothing kept.
	SIGNAL47_API bool ClaimWith(FLadder& L, bool bOn, int32 Owner, int32 Step, double Now);
	SIGNAL47_API void ReleaseWith(FLadder& L, int32 Owner);
	// the game's one ladder (world seconds)
	SIGNAL47_API bool Claim(US47Main* M, int32 Owner, int32 Step);
	SIGNAL47_API void Release(int32 Owner);
	SIGNAL47_API int32 LadderOwner(US47Main* M);
	// pure: how long the hush before the last step is (1.5 to 2.5 s by Seed); 0 with the switch off
	SIGNAL47_API double HushSecondsWith(bool bOn, uint32 Seed);
	// the hush itself: the crickets and the night go still round the player for Seconds, nothing on the gear. True when it began.
	SIGNAL47_API bool Hush(US47Main* M, double Seconds);
	// the same at a place (three-space, the area the player is in) under its own id ("script:" kept): FS47FarmSite's aftermath
	SIGNAL47_API bool HushAt(US47Main* M, const FVector& At, double Seconds, const FString& IdBase);
	// pure: tonight's shape of the ladder; bOn false: as before (week 2's)
	SIGNAL47_API FPlan FeltPlanWith(bool bOn, int32 Night);
	// pure: the owner's hours on top (before 22:00 or before night 5: two steps at most, no alien sound). Hour: 0 to 24.
	SIGNAL47_API FPlan FeltCapWith(bool bOn, const FPlan& In, int32 Night, double Hour);
	inline constexpr double CapHour = 22.0; inline constexpr int32 CapNight = 5;
	// pure: where a ladder's sound is placed: Dist metres from Feet, 110 to 160 degrees round from Forward (flat, three-space: y up),
	// behind the left or the right shoulder by Seed. bOn false: Dist ahead along Forward, as before.
	SIGNAL47_API FVector FeltSoundAtWith(bool bOn, const FVector& Feet, const FVector& Forward, double Dist, uint32 Seed);
	SIGNAL47_API FVector FeltSoundAt(const FVector& Feet, const FVector& Forward, double Dist, uint32 Seed);
	inline constexpr double OffAxisLeast = 110.0, OffAxisMost = 160.0;
	// pure: a step's sound on this ground (FS47Night::SurfaceAt's words: 'dirt', 'concrete', 'tile', 'wood', 'carpet'; empty: open
	// land). V: which of the takes. bOn false: concrete, as before.
	SIGNAL47_API FString StepSoundForWith(bool bOn, const FString& Surface, int32 V);
	// whether this teaching line is said: the first time in a save (kept in FS47Attention, saved "feltSaid"); with
	// s47.felt.QuietRules 0 always. No game: yes.
	SIGNAL47_API bool FirstTime(US47Main* M, const FString& Key);
	// the seed of a felt beat (the game's seed, the night, a salt)
	SIGNAL47_API uint32 BeatSeed(US47Main* M, int32 Night, uint32 Salt);
}
