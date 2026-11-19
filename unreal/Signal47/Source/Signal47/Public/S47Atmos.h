#pragma once

#include "CoreMinimal.h"

class AS47Web;
class UExponentialHeightFogComponent;

// ATMOS-20261119 (Tom 19 Nov: «definer natthaze», «heat haze om dagen ute når det er varmt», «la solnedgang gå litt saktere»).
// Rendering only: nothing here is a game rule, and the star sky is never touched (Tom: «Ikke endre stjernehimmelen punktum»).
//  - Night haze: the native height fog's second layer, a thin ground-hugging haze at night (low, steep falloff, following the
//    ground under the eye), seen through the volumetric fog that is already on (Fog Low/High), so the lamps, the flashlight, the
//    truck's headlights and the moon scatter in it. Looking up the eye goes through a few metres of it: the sky is as it was.
//    s47.nighthaze: 0 by default (none, as before; see S47Atmos.cpp for why), 1 to try it. Fog Off in the graphics menu: none.
//  - Heat haze: a post-process shimmer near the ground at distance on a hot afternoon (M_S47HeatHaze, Tools/atmos/make_heathaze.py),
//    off at night and in the morning, outdoors only; the sky (further than 24 km) is left exactly as it came in. s47.heathaze 0: none.
//  - The longer dusk: FS47Sky::DuskStretchMin (s47.dusk.Stretch), the light's clock only.
namespace S47Atmos
{
	/** What the game writes for the atmosphere each frame (FS47WeatherLive in Freeform): how much the player is out in the open
	 *  (0 indoors, 1 outside or in the cab), and the afternoon's heat, 0 to 1 (the day's high, the hour, the sun and the cloud). */
	struct FState { double Outdoors = 1, Heat = 0; };
	SIGNAL47_API FState& State();
	/** The afternoon's heat, 0 to 1: HighF the day's high (F), Clock seconds after midnight, Cloud the afternoon's cover (0 to 1),
	 *  Rain and Dust now (0 to 1). Nothing before 11:30 or after 18:15, none under a 72 F day. */
	SIGNAL47_API double HeatAt(int32 HighF, double Clock, double Cloud, double Rain, double Dust);
	/** The night haze on the fog's second layer: Daylight as the sky has it, Eye the camera (Unreal), FogTier the graphics menu's
	 *  (0 Off). bAllowed false (the finale's sky, a developer fog) clears it. */
	SIGNAL47_API void ApplyNightHaze(UExponentialHeightFogComponent* Fog, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed);
	/** How much of the night haze is on now, 0 to 1 (logs and tests). */
	SIGNAL47_API float NightHazeNow();
	/** The truck's headlights' volumetric scattering: .8 as before while the night haze is off, s47.nighthaze.HeadScatter with it
	 *  (CinematicFog/OPPSKRIFT.md: the lowest readable step; at .8 the lit haze rose over the stars in the windscreen). */
	SIGNAL47_API float HeadlightScatter();
	/** The site's and the town's exterior lamps' volumetric scattering: Unscaled as before while the night haze is off, times
	 *  s47.nighthaze.LampScatter with it (the denser air near the ground would otherwise make every lamp a halo). */
	SIGNAL47_API float LampScatter(float Unscaled);
	/** The volumetric fog's scattering distribution (phase g) to use, from the one it would otherwise have: s47.nighthaze.Phase
	 *  while the haze is on and it is 0 or more (OPPSKRIFT.md, after Faucher: today's, one step lower, one higher), else Otherwise. */
	SIGNAL47_API float NightHazePhase(float Otherwise);
	/** The moon's volumetric scattering: Unscaled as before while the night haze is off, times s47.nighthaze.MoonScatter with it. */
	SIGNAL47_API float MoonScatter(float Unscaled);
	/** The fog's volumetric reach (cm) to use with the haze on, from the reach it would otherwise have. */
	SIGNAL47_API float NightHazeVolumetricDistance(float Otherwise);
	/** The heat haze's post-process volume, each frame from the sky lighting (Daylight 0 to 1). */
	SIGNAL47_API void StepHeatHaze(AS47Web* W, float Daylight);
	/** How strong the shimmer is drawn now, 0 to 1 (logs and tests). */
	SIGNAL47_API float HeatHazeNow();
	/** The dusk stretch in minutes the sky's light clock takes (s47.dusk.Stretch; 0: the light as before). */
	SIGNAL47_API double DuskStretchMinutes();
	/** -S47AtmosViews: the before/after picture tour (S47AtmosViews.cpp), started with the world. */
	SIGNAL47_API void BeginViews(AS47Web* W);
	/** Self-test lines (S47SelfTest): the pure parts. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
