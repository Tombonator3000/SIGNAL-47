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
// M_WebTone's curve stays the one tone curve; the look is a trim after it (pivot contrast, gains, gamma, lifted black), not a second curve.
// The sky is never graded: the look sets M_StationLook's SkyKeep, and draws nothing from a material built before SkyKeep existed
// (rebuild: bash Tools/stationlook/make_look.sh).
//
// Off (s47.Look86 0, the default): the look's volume is never spawned, or is disabled with its blendable removed; the game's own
// post-process settings are never touched, so the picture is exactly as before.
//
// Switches: -S47Look86 (start with the master at 1), s47.Look86 0..1 (master strength), s47.Look86.Grade / .Film / .Lens 0..1
// (default 1, one group at a time), F10 "Look 86" (S47LooksDev.cpp). The tour -S47Look86Views (S47Look86Views.cpp) takes each view
// off and on.
struct SIGNAL47_API FS47Look86
{
	/** Every number of the look in one place, in Unreal's own terms (engine default -> designer's guide -> the value drawn at strength 1).
	 *  LOOK86-B 20261118: the first pass halved every guide number and held black at black, which measured 1-3 sRGB units of change in
	 *  the picture centre (look86-shots, d106): only the vignette showed. Strength 1 is now the guide's grade at full strength, but the
	 *  night keeps its levels (Tom plays at night and must see): the gains are taken to luminance 1 (they tint, not brighten or darken),
	 *  and what moves levels (shadow gamma, lifted black, the slope, the vignette) follows the sun (Exposure(), 0 at night, 1 by day).
	 *  Predicted on the 22 shots: night mean luminance within 1 %, lamps and windows not dimmer, the sky unchanged. */
	struct FTable
	{
		// ---- Grade (1980s_scifi_new_mexico_unreal_guide.md §4.1); the three gains are drawn at luminance 1 ----
		double Saturation = .90;                        // ColorSaturation: engine 1, guide .88 -> .90 (10 % less colour)
		FVector ShadowGain = FVector(.96, .99, 1.05);   // ColorGainShadows: engine 1, guide (.96, .99, 1.05): the night's base (cool)
		double ShadowGamma = 1.04;                      // ColorGammaShadows: engine 1, guide 1.04 (by day only)
		FVector MidGain = FVector(1.02, 1.0, .97);      // ColorGainMidtones: engine 1, guide (1.02, 1, .97): the day's base (warm)
		FVector HighGain = FVector(1.03, 1.01, .94);    // ColorGainHighlights: engine 1, guide (1.03, 1.01, .94): lamps, windows, sun
		double HighLift = 1.02;                         // the highlights' luminance: desaturating a warm lamp takes ~1 % off its
		                                                // luminance, so they end a little above 1 (lamps never dimmer)
		double TempDay = 6800, TempNight = 5600;        // WhiteTemp K: engine 6500, guide 6800 day / 5400 night -> 6800 / 5600; blended by
		                                                // the lighting's sun factor (AS47Web::SkyDawn = FS47Sky::Daylight()); the highlights
		                                                // end at HighGain without it (the night's cool never reaches the warm lamps)
		double BlackLift = .004;                        // guide §2 «løft svartnivået»: by day M_StationLook's neutral dark offset; with the
		                                                // shadow tint and the slope black becomes about (5, 7, 11) /255 in full sun; 0 at night
		// ---- Film (tone curve; the game sets none of these: Unreal's curve is not drawn, M_WebTone's ACES fit is) ----
		double Slope = .85;                             // FilmSlope: engine .88, guide .82 -> .85 (drawn by day: contrast .85/.88 round
		                                                // M_StationLook's pivot, a soft toe and shoulder; at night 1, it would grey the dark)
		double Toe = .62;                               // FilmToe: engine .55, guide .62 (NOT drawn: no such control after the tone pass)
		double Shoulder = .35;                          // FilmShoulder: engine .26, guide .35 (NOT drawn, as Toe)
		// ---- Lens (§4.2) ----
		double Vignette = .12;                          // VignetteIntensity: game 0 (global volume), guide .45 -> .12 by day, 0 at night
		                                                // (M_StationLook's vignette is strong per unit; at night it hid the lit house)
		double Fringe = .35, FringeStart = .65;         // SceneFringeIntensity / StartOffset: guide .35 / .65 (NOT drawn: no control)
		double Grain = .25;                             // FilmGrainIntensity: engine 0, guide .25 (M_StationLook's hash grain, no texture)
		// ---- how the Unreal terms are drawn in M_StationLook (not designer values) ----
		double GrainDraw = 1.8;                         // M_StationLook's grain per unit of Unreal's: .25 -> .45, about 2 sRGB units RMS in
		                                                // the dark; none on pure black (GrainBlack 0: clipped grain there would lift it)
		double EngineSlope = .88;                       // the slope the deltas are taken from (the game overrides none)
		double NeutralTemp = 6500;                      // Unreal's neutral white balance
		double ShadowRef = .15;                         // the display level (sRGB 0..1) where the shadow tint matches ShadowGain
		double Pivot = .42;                             // M_StationLook's contrast pivot (make_look.py)
		double ExposureFrom = .3, ExposureTo = 1;       // the sun factor over which the level moves come in (smoothstep)
	};
	static const FTable& Table();

	/** The master and the three groups, 0..1 each (the console variables). */
	struct FStrength { double Master = 0, Grade = 1, Film = 1, Lens = 1; };
	static FStrength Strength();

	/** M_StationLook's parameters (the names S47StationLook sets) for a strength and the lighting's daylight 0..1. */
	struct FParams
	{
		double Saturation = 1, Contrast = 1, Grain = 0, GrainSize = 1, Vignette = 0, TempK = 6500;
		/** M_StationLook's SkyKeep: 1 leaves the sky dome (stars, moon, painted horizon; everything past 24 km) exactly as it came in.
		 *  Set whenever the look draws (Tom: «Ikke endre stjernehimmelen punktum»); not part of IsNeutral. */
		double SkyKeep = 0;
		/** M_StationLook's GrainBlack: 1 grain on pure black too (the gas station), 0 none there. */
		double GrainBlack = 1;
		FVector Gamma = FVector::OneVector, Gain = FVector::OneVector, OffsetShadows = FVector::ZeroVector, GainHighlights = FVector::OneVector;
		bool IsNeutral() const;
		bool operator==(const FParams& O) const;
	};
	static FParams Params(const FStrength& S, double Daylight);
	/** How much of the level moves (gamma, lifted black, slope, vignette) at this daylight: 0 at night, 1 in full sun. */
	static double Exposure(double Daylight);
	/** A gain taken to luminance 1 (M_StationLook's weights): it tints and neither brightens nor darkens. */
	static FVector Tint(const FVector& Gain);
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
	/** The options row (0 off, 1 subtle = master 0.5, 2 full = 1): sets the master when the choice changes. A first apply of 0 leaves -S47Look86 and the console alone. */
	static void SetOption(int32 Tier);

	/** What is drawn now, for the tour: the master drawn (0 when off), the frame it last changed, the lighting's last daylight and sun. */
	static double DrawnMaster();
	static uint64 ChangedFrame();
	static double LastDaylight();
	static double LastSunDeg();

	static bool SelfTest(TArray<FString>& Lines);
};

/** -S47Look86Views: the before/after picture tour (S47Look86Views.cpp). Called from AS47Web's start beside the other tours. */
SIGNAL47_API void S47BeginLook86Views(AS47Web* W);
