#pragma once

#include "CoreMinimal.h"

// LIGHT-EYE-20261203 s47.look.EyeAdapt (light/shadow audit 2 Dec, item 2): the eyes need time. The picture's exposure is fixed (the
// global volume's manual exposure, DefaultEngine.ini AutoExposure off) and Unreal's auto exposure is never used here, so the star sky
// stays as authored. Instead this is the eye's own state, plain numbers: how dark-adapted the eyes are (0 to 1) against how dark it is
// where the player stands (0 lit or day, 1 the open night). Out of a lit room into the dark yard the scene is drawn darker at first
// (DarkEv, 1.5 EV) and comes back over DarkSecs (6 s) on the same eased curve as chapter one's power cut (S47SaroDark's ADAPT); into a
// lit room out of the dark it is over-exposed at first (GlareEv, toward white) and settles in GlareSecs (1 s). S47NightLook draws the
// result after the tone pass on M_StationLook with SkyKeep, so the sky dome is never touched. Nothing here is a game rule.
namespace S47EyeAdapt
{
	/** The eased step both adaptations use (S47SaroDark's ADAPT curve): 0 at 0, 1 at 1, flat at both ends. */
	inline double Ease(double K)
	{
		K = FMath::Clamp(FMath::IsFinite(K) ? K : 0.0, 0.0, 1.0);
		return K * K * (3 - 2 * K);
	}

	struct FTune { double DarkSecs = 6, GlareSecs = 1, DarkEv = 1.5, GlareEv = 1; };

	/** N-85 s47.body.LightEyes: after a taking the eyes keep the light. Scar 0 to 1 from the nights since the taking (the night itself and the next
	 *  one 1, the third .5, TakenOn 0 never) and the hands' floor (S47Body, at most about .4; Floor / .4), the larger. */
	SIGNAL47_API double ScarOf(int32 TakenOn, int32 Night, double HandsFloor);

	/** The tune with the scar: DarkSecs times 1+2*Scar (up to 20), DarkEv + 1.0*Scar, GlareEv + .7*Scar (up to 3 and 2). Scar 0 is the same tune. */
	SIGNAL47_API FTune Scarred(const FTune& T, double Scar);

	/** How dark it is for the eyes, 0 to 1: Night 0 by day to 1 in full dark (the lighting's daylight), Outdoors 0 under a roof to 1 in
	 *  the open, RoomLit 0 to 1 whether the room the player is in has its lamps lit. A lit room at night is 0, a dark room or the yard 1. */
	SIGNAL47_API double DarkWanted(double Night, double Outdoors, double RoomLit);

	/** The eyes: Adapted below 0 until the first step. */
	struct FEye { double Adapted = -1; };

	/** One step: the eyes follow Want (slowly into the dark, quickly into the light). Returns the exposure offset now (EV: negative while
	 *  the eyes are still opening, positive while dazzled, 0 adapted). The first step, a jump (Dt over half a second: a load, a teleport,
	 *  a hitch) or a bad Dt sets the eyes adapted at once. */
	SIGNAL47_API double Step(FEye& E, double Want, double Dt, const FTune& T);

	/** The offset for eyes at Adapted where Want is wanted (no step). */
	SIGNAL47_API double EvOf(double Want, double Adapted, const FTune& T);

	/** An EV as a gain after the tone pass (display values, about the 2.2nd root of the scene's light; S47TownRemodel's TrimOf). */
	inline double DisplayGain(double Ev) { return FMath::Pow(2.0, FMath::Clamp(FMath::IsFinite(Ev) ? Ev : 0.0, -4.0, 4.0) / 2.2); }

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
