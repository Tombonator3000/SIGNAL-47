#pragma once
#include "CoreMinimal.h"

class AS47Web;

// SARO-BEACON-20261204 (night shift 4-5 Dec, N-06; d255 H6 and d256 point 6: the player walked 1.5 km the wrong way with no landmark
// home). Two red obstruction lamps over SARO's array, seen from the highway and the town as a landmark: on the rim top of the tallest
// dish an L-864-style flasher (slow red flash, PeriodS: about 33 a minute, a third of each period lit with a short rise and fall), on
// the rim top of the next tallest dish at least SteadyApartM away an L-810-style steady red lamp (SARO has no radio mast of its own:
// the second dish stands in for it). Each is a small unlit red sphere (the title's red lamps' material), never smaller than its lens
// (LensM) and never narrower than about SizeK of its distance, so it stays a point of two or three pixels out to 4 to 5 km, drawn in
// SARO's area and at the station's place in the road's and the town's areas (where the station itself is not drawn). Near the array
// (the eye within LightReachM in SARO's area) each has a small shadowless red point light (two at most), no volumetric scattering. No
// fog, no bloom setting, no change to the sky. Lit from dusk to dawn (the yard's own photocell curve) and with SARO's power.
//
// When a craft passes over SARO (S47PassCurve's own pure curve: its TargetFor from the craft's horizontal distance to the nearer lamp,
// its NextK easing, its LampScale and floor; and the yard's own K while the eye is within S47PassCurve::TaperToM), the lamps dim with
// the yard lamps, and past DropK their relay drops: both go dark until the craft has gone. They come back out of step: the flasher
// first (FlashBackS), the steady lamp later (SteadyBackS), the flasher's rate wandering and the steady lamp chattering, easing back to
// the plain rhythm over RecoverS. One log line at the drop ("S47: beacon dark for pass (near .7)") and one when they come back.
// s47.look.SaroBeacon 0: nothing is made, read or written (exactly as before).
namespace S47SaroBeacon
{
	SIGNAL47_API bool On(); // s47.look.SaroBeacon

	constexpr double PeriodS = 1.8, DropK = .35, FlashBackS = 1.2, SteadyBackS = 3.5, RecoverS = 180.;
	constexpr double LensM = .45, SizeK = .0016, LightReachM = 400., SteadyApartM = 40.;
	// s47.look.SaroBeacon.Halo (1, N-50): far off each lamp gets a dimmer, larger disc round it (HaloK times the lamp's size, HaloDim of its
	// colour), full from HaloFarM, none within HaloNearM, so a lamp 2 km off reads as a red blink with a halo and the same close up. 0: none.
	constexpr double HaloK = 7., HaloDim = .16, HaloNearM = 250., HaloFarM = 1500.;
	SIGNAL47_API bool HaloOn();
	SIGNAL47_API double HaloAmount(double DistM); // 0 within HaloNearM, 1 from HaloFarM, smooth between; 0 with the switch 0 or a bad distance

	// ---------- the pure rules (self-tested) ----------
	/** The flasher's shape over one period, P 0..1: a short rise, a third lit, a short fall, dark. */
	SIGNAL47_API double FlashShape(double P);
	struct FRelay
	{
		bool bDead = false;
		double Since = -1; // seconds since the lamps came back after a drop (under 0: not coming back, in step)
		double Ph = 0;     // the flasher's place in its period, 0..1
		int32 Drops = 0;
	};
	/** How far out of step the lamps are now, 1 just back to 0 in step. */
	SIGNAL47_API double OutOfStep(const FRelay& R);
	/** The flasher's period now (PeriodS in step; wandering while out of step). */
	SIGNAL47_API double PeriodAt(const FRelay& R);
	/** One step: K the pass's curve now (0..1). Returns +1 when the relay dropped this step, -1 when the lamps came back, else 0. */
	SIGNAL47_API int32 StepRelay(FRelay& R, double K, double Dt);
	struct FLevels { double Flash = 0, Steady = 0; };
	/** The two lamps' levels 0..1 (before the night and the power): dark while dropped; LampScale(K) of the pass curve on both; the
	 *  flasher's shape; while coming back the flasher dark for FlashBackS, the steady lamp for SteadyBackS, then chattering. */
	SIGNAL47_API FLevels LevelsOf(const FRelay& R, double K, double T, double Floor);

	// ---------- the game ----------
	/** Once a frame (AS47Web::SetSkyLighting, after the hero look): the lamps placed, lit and dimmed. */
	SIGNAL47_API void Step(AS47Web* W, double Daylight, const FVector& EyeUE);
	/** F10 / s47.look.SaroBeaconPass: a made-up craft passing straight over the flasher (30 m to the side, 18 m/s, starting 108 m out). */
	SIGNAL47_API void DevPass();
	SIGNAL47_API FString DevState();
	/** The flasher in this area's terms (three metres; ZeroVector when there is none: the switch 0, no array, another area). */
	SIGNAL47_API FVector FlasherAt(const FString& Area);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
