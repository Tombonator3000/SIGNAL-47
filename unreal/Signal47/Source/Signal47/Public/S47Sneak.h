#pragma once

#include "CoreMinimal.h"

// SNEAK-20261108 (Tom, 8 November): keep low. A key crouches the player (AS47Walker): slower, quieter steps and an eye some
// 60 cm lower. What looks and listens for the player takes a little less from that: the small ones see and hear a crouching
// player from less far (FS47RoswellBrain), a visit loses interest a little faster and comes on a little slower (FS47FarmSite),
// a thing at a shut door may give up on a room where nobody moves (FS47DoorVisit), and the light under a roof finds a chest
// that is under the sill a little later (FS47Taken), and the figure out on the open ground comes nearer more slowly
// (FS47Happenings figure_near, 13 November). A small advantage, never invisibility: close by, in a lamp's beam or out
// in the open, it all still works as before. Lowness: 0 standing, 1 fully down; every number here is in one place.
//
// N1110 (HORROR-IDEAS-20261106-10 point 6): under a table. AS47Walker::Sneak() runs on past 1, to 2 for a player who has crept in under
// the control-room desk or the archive table (S47Hide.h): 1 to 2 is the share of the way from crouching to hidden. Hidden, what looks
// for the player sees them from a few metres (HiddenSight), hears the feet from about one (HiddenSteps), its interest grows slowly
// (HiddenHunt, a lamp still shows where they are) and the light looks for a chest nearly on the floor (HiddenChest). Never invisible:
// close by, it all still works. The approach and the light's pace do not change with it.
namespace S47Sneak
{
	constexpr double EyeDrop = 0.62;     // metres off the eye at 1.62
	constexpr double Pace = 0.5;         // times the walking speed
	constexpr double StepGain = 0.35;    // times a footstep's loudness
	constexpr double StepEvery = 0.6;    // metres between footsteps (0.8 standing)
	constexpr double SightLoss = 0.4;    // the small ones' 24 m of sight, less this share
	constexpr double HearingLoss = 0.6;  // their 9 m of hearing a walk, less this share
	constexpr double HuntLoss = 0.5;     // a visit's growing interest, less this share, while the lamp is off
	constexpr double ApproachLoss = 0.25; // a visitor's approach, less this share, while the lamp is off
	constexpr double ChestDrop = 0.5;    // the chest the light looks for, this much lower
	constexpr double TrackLoss = 0.2;    // the light's search pace, less this share
	constexpr double DoorGiveUp = 0.5;   // chance that the thing at a door goes, if nobody in the room has moved
	constexpr double DoorStillSeconds = 4.0; // ... for this long, low and dark, while it waits
	constexpr double HiddenSight = 3.0;  // under a table: seen from this far (m), in the lamp's light or not
	constexpr double HiddenSteps = 1.2;  // ... feet heard from this far (m)
	constexpr double HiddenHuntPace = 0.15; // ... a visit's interest grows at this share of the standing pace, lamp off
	constexpr double HiddenChest = 0.3;  // ... the chest the light looks for, this high (m)
	constexpr double HideEyeDrop = 0.45; // ... the eye this much lower still than crouching

	inline double QuietOf(double Lowness) { return FMath::IsFinite(Lowness) ? FMath::Clamp(Lowness, 0.0, 1.0) : 0.0; }
	/** 0 up to crouching, then 0 to 1 over the way in under a table (lowness 1 to 2). */
	inline double HiddenOf(double Lowness) { return FMath::IsFinite(Lowness) ? FMath::Clamp(Lowness - 1.0, 0.0, 1.0) : 0.0; }
	/** How far the small ones see the player: 24 m standing. */
	inline double SightReach(double Lowness) { return FMath::Lerp(24.0 * (1.0 - SightLoss * QuietOf(Lowness)), HiddenSight, HiddenOf(Lowness)); }
	/** How far they hear the player's feet at FeetSpeed m/s: 9 m walking, 18 running, nothing standing still. */
	inline double StepReach(double FeetSpeed, double Lowness)
	{
		if (!FMath::IsFinite(FeetSpeed) || FeetSpeed <= 0.35 || FeetSpeed >= 12.0) return 0.0;
		return FMath::Lerp((FeetSpeed > 2.5 ? 18.0 : 9.0) * (1.0 - HearingLoss * QuietOf(Lowness)), FMath::Min(HiddenSteps, (FeetSpeed > 2.5 ? 18.0 : 9.0) * (1.0 - HearingLoss)), HiddenOf(Lowness));
	}
	/** How fast a visit's interest grows, against 1 standing. A lamp on shows where the player is, low or not. */
	inline double HuntPace(double Lowness, bool bLampLitNow) { return bLampLitNow ? 1.0 : FMath::Lerp(1.0 - HuntLoss * QuietOf(Lowness), HiddenHuntPace, HiddenOf(Lowness)); }
	inline double ApproachPace(double Lowness, bool bLampLitNow) { return bLampLitNow ? 1.0 : 1.0 - ApproachLoss * QuietOf(Lowness); }
	inline double ChestHeight(double Lowness) { return FMath::Lerp(1.25 - ChestDrop * QuietOf(Lowness), HiddenChest, HiddenOf(Lowness)); }
	inline double TrackPace(double Lowness) { return 1.0 - TrackLoss * QuietOf(Lowness); }
	/** SNEAK-20261108 (13 November): the figure out on the open ground (FS47Happenings figure_near) takes this long, low and dark,
	 *  for one of its own waits: at a visit's pace, so about twice as long crouching, the same with the lamp on. */
	inline double FigureWait(double Wait, double Lowness, bool bLampLitNow) { return FMath::Max(0.0, Wait) / FMath::Max(0.05, HuntPace(Lowness, bLampLitNow)); }
	/** ... done per frame: how far its stage's start moves on, so that Age-Yaw grows at the pace above. */
	inline double FigureShift(double Dt, double Lowness, bool bLampLitNow) { return FMath::IsFinite(Dt) && Dt > 0 ? Dt * (1.0 - HuntPace(Lowness, bLampLitNow)) : 0.0; }
	/** The thing at a shut door goes away unopened if the room has stayed low, dark and still long enough. Roll: 0 to 1. */
	inline bool DoorGoesAway(double StillTime, double DiceRoll) { return StillTime >= DoorStillSeconds && DiceRoll < DoorGiveUp; }
	/** Low, dark and still enough this frame to count towards it. */
	inline bool StillInRoom(double Lowness, bool bLampLitNow, double FeetSpeed) { return QuietOf(Lowness) > 0.6 && !bLampLitNow && FMath::IsFinite(FeetSpeed) && FeetSpeed < 0.4; }

	/** PHOTO-SNEAK-20261130 (Tom 30 November; SKREKK_FREKVENS_FOTO_SNIK_2026-11-30.md, Gruppe 2, 2): s47.sneak.Stare (1). Crouched
	 *  with the lamp off (LowAndDark), what shows itself to be looked at lets the player look longer: the figure on the open ground
	 *  (FS47Happenings figure_near) is gone only after StareSeconds of being seen (0.6 standing or lit), a small one at a window or
	 *  corner (FS47Glimpses) is gone only after StareSeconds of being looked at (1.15), is not sent off by the long lens, and stays up
	 *  to LowGlimpseCap (24 s; GlimpseCap 12 s otherwise). 0: as before. The figures' own rules (a lamp on it, coming too near) are unchanged. */
	constexpr double LowDarkQuiet = 0.6;  // as StillInRoom: most of the way down
	constexpr double StareSeconds = 2.0, FigureLook = 0.6, GlimpseLook = 1.15, GlimpseCap = 12.0, LowGlimpseCap = 24.0;
	SIGNAL47_API bool StareOn();
	inline bool LowAndDark(double Lowness, bool bLampLitNow) { return QuietOf(Lowness) > LowDarkQuiet && !bLampLitNow; }
	/** How long the figure on the open ground may be seen before it goes; bRule: s47.sneak.Stare. */
	inline double FigureLookFor(double Lowness, bool bLampLitNow, bool bRule) { return bRule && LowAndDark(Lowness, bLampLitNow) ? StareSeconds : FigureLook; }
	/** The small one's: how long it may be looked at, whether the long lens sends it off, how long it stays at the most. */
	inline double GlimpseLookFor(double Lowness, bool bLampLitNow, bool bRule) { return bRule && LowAndDark(Lowness, bLampLitNow) ? StareSeconds : GlimpseLook; }
	inline bool ZoomScares(double Lowness, bool bLampLitNow, bool bRule) { return !(bRule && LowAndDark(Lowness, bLampLitNow)); }
	inline double GlimpseCapFor(double Lowness, bool bLampLitNow, bool bRule) { return bRule && LowAndDark(Lowness, bLampLitNow) ? LowGlimpseCap : GlimpseCap; }

	/** SCEN-SNEAK-20261201 (TODO «Sniking for alle skapningsmøter»; SKREKK_FREKVENS_FOTO_SNIK_2026-11-30.md: the scenarios A to N
	 *  reacted to the look, the lamp and the truck, never to keeping low). s47.scen.Sneak (1): a scenario figure that decides it has
	 *  noticed the player by a distance or a time takes that through these, the same eyes and ears the shared AI has (SightReach,
	 *  StepReach): how plainly it makes the player out, against 1 standing. Crouched with the lamp off at no more than a crouched walk:
	 *  seen from 0.6 as far (or that much later), the feet heard from 0.4 as far. Never under ScenSeenMin or ScenHeardMin (never
	 *  invisible); 1 with a light on the player (the lamp, a lit tube over them), faster than ScenCreepMps, standing, or the rule off:
	 *  exactly as before. It is what a figure perceives of a body (a lower shape in the dark, softer feet), never where the player truly
	 *  is or what the player means to do; each scenario's own staging and rules are unchanged. */
	constexpr double ScenCreepMps = 1.2, ScenSeenMin = 0.5, ScenHeardMin = 0.4;
	SIGNAL47_API bool ScenOn(); // s47.scen.Sneak
	inline double ScenSeen(double Lowness, bool bLitNow, double FeetSpeed, bool bRule)
	{
		if (!bRule || bLitNow || !FMath::IsFinite(FeetSpeed) || FeetSpeed > ScenCreepMps) return 1.0;
		return FMath::Clamp(SightReach(Lowness) / SightReach(0.0), ScenSeenMin, 1.0);
	}
	inline double ScenHeard(double Lowness, double FeetSpeed, bool bRule)
	{
		const double Up = StepReach(FeetSpeed, 0.0);
		if (!bRule || Up <= 0.0) return 1.0;
		return FMath::Clamp(StepReach(FeetSpeed, Lowness) / Up, ScenHeardMin, 1.0);
	}
	/** A distance it notices the player within, by ScenSeen's or ScenHeard's share (1 or anything not finite: as given, to the bit). */
	inline double ScenNearM(double Metres, double Share) { return !FMath::IsFinite(Share) || Share >= 1.0 ? Metres : Metres * FMath::Max(ScenHeardMin, Share); }
	/** A time it takes to notice: as many seconds at Share's pace are this many (1 or not finite: as given). */
	inline double ScenNoticeDt(double Dt, double Share) { return !FMath::IsFinite(Share) || Share >= 1.0 ? Dt : Dt * FMath::Max(ScenHeardMin, Share); }

	/** SNEAK-STAGED-20261202 (FELT-0212; TODO «Sniking for alle skapningsmøter»: K, M and I had no seen decision to change). s47.scen.SneakStaged
	 *  (1, with s47.scen.Sneak): the staged scenes that do have a distance or a time of noticing take ScenSeen's share there too: K the pump
	 *  (FS47Pump: in its way, its steps, its catch and how long it keeps coming), M the red light on the ridge (FS47RedHill: the reach of
	 *  its look that drains the colour, and the middle's count), I the Shadow Man's chase (FS47ShadowMan: hidden low and dark among the rows
	 *  long enough, he loses the player and steps back into the dark; his look rule unchanged). 0: those scenes exactly as before. */
	SIGNAL47_API bool StagedOn(); // s47.scen.SneakStaged (defined in S47Observe.cpp, beside the owners' table)

	/** SNEAK-REST-20261204 (N-14; TODO «Sniking for alle skapningsmøter», FELT-0212: hiding must work everywhere). s47.scen.SneakRest (1, with
	 *  s47.scen.Sneak): the last three scenes take ScenSeen's share where they notice the player: A the lights over the dishes (FS47ArrayOrbs::FleeAt:
	 *  they go up from a person nearer, 7 m standing), B the cattle guard (FS47CattleGuard: the beat swells later for a body out by the idling truck),
	 *  D the schoolyard (FS47SchoolYard::SwingStopAt: the swing stops for a step nearer, 8 m standing). Each logs «S47: scen <X> seen late (low, dark)»
	 *  once when it matters. 0: those scenes exactly as before. (K, M and I already have theirs under s47.scen.SneakStaged.) */
	SIGNAL47_API bool RestOn(); // s47.scen.SneakRest (defined in S47Observe.cpp)
	/** The share for those three: ScenSeen under both switches. */
	inline double RestSeen(double Lowness, bool bLitNow, double FeetSpeed) { return ScenSeen(Lowness, bLitNow, FeetSpeed, ScenOn() && RestOn()); }
	/** The player's own feet over the ground, smoothed (m/s), as the pump and the red light measure them: faster than a creep and the share is 1. */
	struct FFeetPace
	{
		FVector2D Was = FVector2D(1e9, 1e9);
		double Mps = 0;
		double Step(const FVector2D& Now, double Dt, bool bHave)
		{
			if (bHave && Was.X < 1e8 && Dt > 0 && FMath::IsFinite(Dt)) Mps += (FVector2D::Distance(Now, Was) / Dt - Mps) * FMath::Min(1.0, Dt * 6.0);
			Was = bHave ? Now : FVector2D(1e9, 1e9);
			if (!FMath::IsFinite(Mps)) Mps = 0;
			return Mps;
		}
	};
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
