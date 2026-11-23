#pragma once

#include "CoreMinimal.h"

class AS47Web;

// PHOTO86-20261120 (Tom, 20 November 2026): the day grade. His method: a picture from the game -> GPT's real 1986 film photograph of
// the same framing -> the game moved toward the photograph. Measured on 15 pairs from d157 at 11:00 (Tools/photo86/photo86.py): by day
// the game was about .09 brighter in luminance than the photographs with clipped sunlit ground, the sky pale (blue/red 1.1-1.3 against
// the photographs' 1.4-2.0), the ground less warm and less saturated, black at 0 where a print has a film base, and the bushes a
// saturated green where creosote is a dusty olive.
//
// How it is drawn: like Look86 (S47Look86.h), after M_WebTone (the game's one tone curve) through a material of its own,
// /Game/Signal47/Look/M_Photo86 (Tools/photo86/make_photo86.py), as a weighted blendable on a volume of its own. The values are the
// table below. Amount follows the lighting's daylight factor: full by day, fading out through the last sunlit half hour, and 0 from
// before sunset to after sunrise. At 0 the volume is disabled and its blendable removed: the night and its star sky are not drawn
// through this material at all (Tom: «Ikke endre stjernehimmelen punktum»).
//
// Switches: s47.look.Photo86 (default 1: the new day grade; 0: the picture exactly as before), s47.look.Photo86.Dev for trying values
// without a rebuild ("Sat=1.3,Grain=.2,Tone1=.26": the table's names), s47.look.Photo86.Haze / .Bounce (the daylight's far haze and the
// indoor bounce that go with the grade, S47Lighting.cpp; both follow the same Amount, so the night is as before).
//
// NOEDGEHALO-20261123 (Tom, 23 November 2026, playing 0.9.185: «er også blitt en omriss rundt fjell formasjoner og objekter litt
// unna spiller»): a pale rim a few pixels wide where the ridges, dishes and poles meet the graded day sky. The material splits the
// sky from the land by the scene depth, but the picture it grades did not lie on that depth: M_WebTone (film_tone.hlsl) read TSR's
// output-resolution picture through the render-resolution scene buffer's mapping, so the picture was drawn 0.1-0.8 % too large
// from the top-left corner (measured 0.993 across and 0.998 down at 1600 x 900 and 60 %: the render view 961 of a 968 buffer;
// expected 1537/1544 across and 865/872 down at 2560 x 1440, 6 px at the horizon). Along every silhouette against the day sky a
// strip of sky took the land branch (left pale and grey against the deep blue) and a strip of the object the sky's.
// s47.look.NoEdgeHalo (default 1) has M_WebTone read the picture through its own mapping while the day grade is drawn, faded with
// its amount (MPC_Body BodyGlow.y, written by FS47Bodycam::Write); 0: as in 0.9.185. At night the amount is 0: the picture and the
// star sky are read exactly as before.
struct SIGNAL47_API FS47Photo86
{
	struct FTable
	{
		FVector Gain = FVector(1.04, 1.0, .92);          // white balance: the photographs' ground is warmer (red/blue 1.5 against 1.3)
		double Tone[5] = { .045, .262, .445, .665, .90 }; // the luminance curve's knots at 0, .25, .5, .75, 1 (outdoor quantiles, game -> photo)
		double Saturation = 1.10;
		double SkyGamma = 1.05, SkySaturation = 1.05;    // the sky dome only
		FVector SkyTint = FVector(.47, .84, 1.48);       // at its darkest; white clouds keep their white (round 2: bluer, .52 .85 1.36 before)
		double GreenHue = .75, GreenSaturation = .60, GreenGain = 1.42; // green-dominant pixels toward dusty olive (round 2: .59 .62 1.30 before)
		double Grain = .22;
		double FadeFrom = .80, FadeTo = .98;             // the daylight factor over which Amount comes in (smoothstep)
	};
	/** The table with s47.look.Photo86.Dev's overrides. */
	static FTable Table();
	/** 0..1: how much of the day grade is drawn at this daylight factor (0 at night, exactly). */
	static double AmountAt(double Daylight);
	/** The amount drawn this frame (0 when off): for the lighting's haze and bounce, and for the logs. */
	static double Drawn();
	/** The lighting's parts that go with the grade (S47Lighting.cpp), each exactly neutral when nothing is drawn (night, or the switch at 0):
	 *  Bounce: a multiplier on the sun's and the sky light's indirect lighting (1 neutral); Leak: Lumen's skylight leaking (0 neutral);
	 *  Haze: a multiplier on the height fog's density, never over 1 (1 neutral). */
	static float Bounce();
	static float Leak();
	static float Haze();
	/** NOEDGEHALO-20261123: how far M_WebTone reads the picture through its own mapping, 0..1 (MPC_Body BodyGlow.y): the drawn amount
	 *  with s47.look.NoEdgeHalo 1, otherwise 0. Exactly 0 at night. */
	static float EdgeAlign();
	/** Every frame from AS47Web::SetSkyLighting. */
	static void Step(AS47Web* W, double Daylight);
};
