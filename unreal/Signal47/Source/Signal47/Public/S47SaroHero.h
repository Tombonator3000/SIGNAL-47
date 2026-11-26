#pragma once

#include "CoreMinimal.h"

class AS47Web;
class USpotLightComponent;

/**
 * SARO-HERO-20261126 (Tom, 26 Nov 2026: one area at a time, lighting first, the look upgrades on by default; the hero picture at SARO first).
 * The station's yard at dusk and at night, as a 1986 photograph would have it: each lamp its own kind (the yard posts high-pressure sodium,
 * the wall packs warm and strong enough to draw the walls, the door lamps a fluorescent green-white), the air round the yard lamps drawn
 * (the NIGHTHAZE3 pockets, at the yard only, and from close by), and after a shower the paved and packed ground wet: dark, with a sheen
 * in patches that the lamps lie in. Nothing here touches the sky, the stars, the exposure or the tone pass.
 *
 * s47.look.SaroHero 1 (default; 0: the station exactly as before). s47.look.SaroHero.Dev "Name=value,..." tries the table's values without
 * a rebuild; s47.look.SaroHero.Wet forces the wet for pictures (-1: the weather's own).
 */
struct SIGNAL47_API FS47SaroHero
{
	struct FTable
	{
		// lamps (times what they had; reach in times too)
		float YardGain = .7f, YardReach = 1.25f, YardCone = 1.f;
		float WallGain = 2.f, WallReach = 2.f;
		float DoorGain = 3.f, DoorReach = 1.6f;
		float HighwayGain = 1.f;
		// every SARO lamp's bounce (Lumen's indirect light from it, times this): the walls drawn by the yard's own light, not by a fill
		float Bounce = 3.f;
		// the walls' painted block skin in the art bible's family (FAB, Content/Licensed/Fab20261126): 0 as it was, 1 the sun-bleached
		// stucco, 2 the cinder-block scan; WallTile times the family's own tiling
		float Walls = 1.f, WallTile = 1.f;
		// the air: the yard heads' pockets (0..1 of the NIGHTHAZE3 look), from StartCm on
		float Pocket = 1.f, StartCm = 150.f;
		// wet ground after a shower: SARO's asphalt and concrete walk darker, water standing on the asphalt (three sets, the last to dry the largest)
		float WetDark = .55f;      // the asphalt's and the walk's colour times this when wet
		float WalkRough = .45f;    // the concrete walk's roughness when wet (it is .95 dry)
		float PuddleRough = .035f; // standing water on the asphalt
		float PuddleTone = .012f;  // its colour (what little the water and the tar under it give back)
		float Puddles = 1.f;       // 0: no standing water
		// with the asphalt scan's wet copy (M_SaroHero_AsphaltWet): the scan's roughness times WetRough when soaked, the wet colour times
		// PuddleMix under standing water, the water's patches PuddleSize cm across
		float WetRough = .45f, PuddleMix = .5f, PuddleSize = 300.f;
	};
	static FTable Table();
	/** The switch, 0..1. */
	static float Amount();
	/** The pictures' forced wet, 0..1 (0 when not forced). */
	static float ForcedWet();
	/** Once a frame (AS47Web::SetSkyLighting): the night's share, the eye at SARO or not, the wet ground's materials. */
	static void Step(AS47Web* W, double Daylight, const FVector& EyeUE);
	/** AS47Web::UpdateExteriorLighting, before a lamp's intensity and colour are written: the lamp's own kind. */
	static void Exterior(USpotLightComponent* L, bool bSodium, float& Candela, FLinearColor& Colour);
	/** AS47Web::UpdateNativeLighting: what a SARO lamp's indirect light is times (1 for any other lamp, and at 0). */
	static float Bounce(const USpotLightComponent* L);
	/** S47Atmos::StepPockets: the strength a pocket of this kind has from the hero look alone (0..1; 0 for all but SARO's). */
	static float PocketBase(const TCHAR* Spec);
};
