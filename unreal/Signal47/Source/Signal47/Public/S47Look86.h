#pragma once

#include "CoreMinimal.h"

class AS47Web;
class UObject;
struct FPostProcessSettings;

// LOOK86-20261117 (FARGEDESIGN.md, «Første Unreal-pass», step 2): a switchable 1986 film look for testing, OFF by default.
//
// How it is drawn. The game's global volume replaces Unreal's tonemapper with M_WebTone (S47Web.cpp; film_tone.hlsl: its fog and
// fixed ACES fit are the game's only tone curve). With a replacing tonemapper Unreal draws none of its colour grading, white balance,
// film curve (slope, toe, shoulder), film grain, vignette or chromatic aberration from any volume. So the look does not write those
// FPostProcessSettings fields (they would do nothing); it draws through the existing look material /Game/Signal47/Look/M_StationLook
// (Tools/stationlook/make_look.py: after the tone pass, display-referred; always cooked) as a weighted blendable on a volume of its own.
// M_WebTone's curve stays the one tone curve; the look is a small trim after it (pivot contrast, gains, gamma), not a second curve.
//
// Off (s47.Look86 0, the default): the look's volume is never spawned, or is disabled with its blendable removed; the game's own
// post-process settings are never touched, so the picture is exactly as before.
//
// Switches: -S47Look86 (start with the master at 1), s47.Look86 0..1 (master strength), s47.Look86.Grade / .Film / .Lens 0..1
// (default 1, one group at a time), F10 "Look 86" (S47LooksDev.cpp). The tour -S47Look86Views (S47Look86Views.cpp) takes each view
// off and on.
struct SIGNAL47_API FS47Look86
{
	/** Every number of the look in one place, in Unreal's own terms (engine default -> designer's guide -> the value tested at
	 *  strength 1, about halfway: the guide's numbers are too strong for hours of play and for reading CRT text). */
	struct FTable
	{
		// ---- Grade (1980s_scifi_new_mexico_unreal_guide.md §4.1) ----
		double Saturation = .92;                        // ColorSaturation: engine 1, guide .88 -> .92
		FVector ShadowGain = FVector(.97, .99, 1.04);   // ColorGainShadows: engine 1, guide (.96, .99, 1.05) -> (.97, .99, 1.04)
		double ShadowGamma = 1.02;                      // ColorGammaShadows: engine 1, guide 1.04 -> 1.02
		FVector MidGain = FVector(1.015, 1.0, .98);     // ColorGainMidtones: engine 1, guide (1.02, 1, .97) -> (1.015, 1, .98)
		FVector HighGain = FVector(1.02, 1.005, .96);   // ColorGainHighlights: engine 1, guide (1.03, 1.01, .94) -> (1.02, 1.005, .96)
		double TempDay = 6700, TempNight = 5700;        // WhiteTemp K: engine 6500, guide 6800 day / 5400 night -> 6700 / 5700,
		                                                // blended by the lighting's own sun factor (AS47Web::SkyDawn = FS47Sky::Daylight())
		// ---- Film (tone curve; the game sets none of these: Unreal's curve is not drawn, M_WebTone's ACES fit is) ----
		double Slope = .85;                             // FilmSlope: engine .88, guide .82 -> .85 (drawn: contrast .85/.88 after M_WebTone)
		double Toe = .58;                               // FilmToe: engine .55, guide .62 -> .58 (NOT drawn: no such control after the tone pass)
		double Shoulder = .30;                          // FilmShoulder: engine .26, guide .35 -> .30 (NOT drawn, as Toe)
		// ---- Lens (§4.2) ----
		double Vignette = .30;                          // VignetteIntensity: game 0 (global volume), guide .45 -> .30 (M_StationLook's own vignette)
		double Fringe = .15, FringeStart = .65;         // SceneFringeIntensity / StartOffset: guide .35 / .65 -> .15 / .65 (NOT drawn: no control)
		double Grain = .12;                             // FilmGrainIntensity: engine 0, guide .25 -> .12 (M_StationLook's hash grain, no texture)
		// ---- how the Unreal terms are drawn in M_StationLook (not designer values) ----
		double EngineSlope = .88;                       // the slope the deltas are taken from (the game overrides none)
		double NeutralTemp = 6500;                      // Unreal's neutral white balance
		double ShadowRef = .10;                         // the display level (sRGB 0..1) where the shadow tint matches ShadowGain
		double Pivot = .42;                             // M_StationLook's contrast pivot (make_look.py)
	};
	static const FTable& Table();

	/** The master and the three groups, 0..1 each (the console variables). */
	struct FStrength { double Master = 0, Grade = 1, Film = 1, Lens = 1; };
	static FStrength Strength();

	/** M_StationLook's parameters (the names S47StationLook sets) for a strength and the lighting's daylight 0..1. */
	struct FParams
	{
		double Saturation = 1, Contrast = 1, Grain = 0, GrainSize = 1, Vignette = 0, TempK = 6500;
		FVector Gamma = FVector::OneVector, Gain = FVector::OneVector, OffsetShadows = FVector::ZeroVector, GainHighlights = FVector::OneVector;
		bool IsNeutral() const;
		bool operator==(const FParams& O) const;
	};
	static FParams Params(const FStrength& S, double Daylight);
	/** The white balance the look uses at this daylight (Kelvin), monotonic: TempNight at 0, TempDay at 1. */
	static double TempAt(double Daylight);
	/** Unreal's white balance model as a display-space multiplier (luminance 1): 6500 K neutral, lower cooler, higher warmer. */
	static FVector WhiteBalance(double TempK);
	/** M_StationLook's HLSL (make_look.py) at the frame's centre without grain, for the self-test and the sky numbers: display in, display out. */
	static FVector Shade(const FParams& P, const FVector& In, double VignetteMask = 0);

	/** The look's blendable into a settings struct: on adds it once (weight 1) or keeps it; off removes only that entry. Nothing else
	 *  in the struct is read or written; off with nothing added leaves the struct byte for byte as it was. */
	static void Apply(FPostProcessSettings& S, UObject* Blendable, bool bOn);

	/** Every frame from AS47Web::SetSkyLighting (S47Lighting.cpp): Daylight is the lighting's sun factor, SunY the sun direction's
	 *  height (three.js y, sin of the elevation). Spawns the look's volume the first time it is turned on. */
	static void Step(AS47Web* W, double Daylight, double SunY);
	/** F10: the master between 0 and 1; true when it is now on. */
	static bool Toggle();
	/** The tour's switch (the console's priority, so it wins over -S47Look86). */
	static void SetMaster(double V);

	/** What is drawn now, for the tour: the master drawn (0 when off), the frame it last changed, the lighting's last daylight and sun. */
	static double DrawnMaster();
	static uint64 ChangedFrame();
	static double LastDaylight();
	static double LastSunDeg();

	static bool SelfTest(TArray<FString>& Lines);
};

/** -S47Look86Views: the before/after picture tour (S47Look86Views.cpp). Called from AS47Web's start beside the other tours. */
SIGNAL47_API void S47BeginLook86Views(AS47Web* W);
