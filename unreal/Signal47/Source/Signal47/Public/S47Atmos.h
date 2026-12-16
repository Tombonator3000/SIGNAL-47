#pragma once

#include "CoreMinimal.h"

class AS47Web;
class UExponentialHeightFogComponent;
class ULightComponent;
class USceneComponent;
class UWorld;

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
	/** ATMOS2: the tag that makes a light a beam in the night haze (the flashlight, the truck's headlights). */
	SIGNAL47_API extern const FName BeamTag;
	/** An exterior lamp's scattering: as LampScatter, but a chosen beam lamp (s47.nighthaze.Beams) gets s47.nighthaze.LampBeam. */
	SIGNAL47_API float LampScatterFor(const ULightComponent* L, float Unscaled);
	/** FX-LIFT-R2: LampScatterFor without the lamp lift on it. */
	SIGNAL47_API float LampScatterOwn(const ULightComponent* L, float Unscaled);
	/** LAMP-LIFT-20261125: the haze's beam pass or a fog pocket holds this light's scattering now (S47LampLift leaves it to them). */
	SIGNAL47_API bool OwnsLight(const ULightComponent* L);
	/** Each frame: with the haze on, every light but the beams scatters 0 (and gets its own back when the haze goes); chosen lamps a beam. */
	SIGNAL47_API void StepBeams(UWorld* World, const FVector& EyeUE);
	/** NIGHTHAZE3 (19 Nov): the night's local fog pockets round chosen light sources (the gas station's canopy, Caliche's street heads,
	 *  the Plaza's and the diner's neon, SARO's yard heads): a low local fog volume at each, lit only through the volumetric fog by its
	 *  own lamps, which scatter more and cast a volumetric shadow in it, so their beams read as shafts. No global fog is touched, nothing
	 *  is emissive and each pocket's top stays under its lamp's height plus a little: the sky and the stars are left as they are.
	 *  In after dusk (Daylight .45 to .05) and out before dawn, outside only, Fog Low/High only, within s47.nighthaze.PocketReach.
	 *  s47.nighthaze.Pockets 0: none (and every light given back what it had). Each frame from UpdateNativeFog, after StepBeams. */
	SIGNAL47_API void StepPockets(UWorld* World, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed);
	/** FOG-MORE-20261204 s47.fog.GroundNight (Tom 4 Dec: «mer tåke/dis langs bakken, lokal tåke om natten»): a thin ground fog at night,
	 *  1 to 3 m deep, in local fog volumes only (the global fog is never touched): one blanket round the player, its floor the lowest ground
	 *  near by (so it pools in the hollows and arroyos and thins on the rises, at the farm, the array field and the town's edges as anywhere),
	 *  and a few more in the lowest hollows within some 150 m. Lit only through the volumetric fog (the moon, the lamps, the flashlight, the
	 *  headlights), no glow of its own; in after dusk and out before dawn (as the pockets), outside only, Fog Standard/High only; its
	 *  height falloff keeps it metres deep, so the sky and the stars are left as they are. Each frame from UpdateNativeFog. */
	SIGNAL47_API void StepGroundNight(UWorld* World, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed, const FString& Area);
	/** FOG-MORE4 s47.fog.PocketMask (1, default): UE 5.8 multiplies a local fog volume's radial and height coverages
	 *  (LocalFogVolumeCommon.ush:271-273, VolumetricFog.usf:264-266), so a volume with one mode at 0 (or very thin) draws nothing (or a few
	 *  percent of what was designed). With the switch on, a height-designed volume gets this radial extinction as its mask (its coverage
	 *  is then its height fog's, with a soft rim); with it 0 the old value Old is given back exactly. Kind: the log's name (once each). */
	SIGNAL47_API float PocketRadialMask(float Old, const TCHAR* Kind, bool bHero = false);
	/** FOG-HOTFIX-20261204: whether a pocket is masked now (bHero: SARO's hero yard pockets, wisps and ground mist, which also need
	 *  s47.fog.PocketMask.Hero 1), and the density factor for it then (s47.fog.PocketMask.Gain; 1 when not masked). */
	SIGNAL47_API bool PocketMaskOn(bool bHero = false);
	SIGNAL47_API float PocketMaskGain(bool bHero = false);
	/** The same for a radial-designed volume (height extinction 0): with the switch on, the height extinction and falloff that make the
	 *  height mode an even mask over the whole sphere (so its coverage is its radial fog's); with it 0, OldExt and OldFalloff exactly. */
	SIGNAL47_API void PocketHeightMask(float OldExt, float OldFalloff, float& OutExt, float& OutFalloff, const TCHAR* Kind, bool bHero = false);
	/** FOG-TUNE2-20261204 s47.fog.GroundNight.LampTame (1): a lamp's volumetric scattering lifted over its base (S47SaroLight's
	 *  s47.look.SaroLightHaze 3 on SARO's wall packs, tuned for air with almost no fog) eased back to its base as the ground fog comes in;
	 *  in that fog the lift washed SARO's entrance warm white (d261). Lifted unchanged with the switch 0 or no ground fog. */
	SIGNAL47_API float GroundLampTame(float Lifted, float Base);
	/** FOG-GAS-20261204 s47.fog.GroundNight.GasTame (1): the gas canopy's lamp-lift multiplier (s47.look.LampLiftGasMul, 5) eased to
	 *  s47.fog.GroundNight.GasLiftMul (2) as the ground fog comes in (d262: the ×5 scattering in the ground fog made the canopy milky).
	 *  Mul unchanged with the switch 0 or no ground fog. */
	SIGNAL47_API float GroundGasLiftMul(float Mul);
	/** The ground fog's strength now (0 to 1) and how many of its volumes are drawn (logs and tests). */
	SIGNAL47_API float GroundNightNow(int32* OutShown = nullptr);
	/** How many pockets are drawn now, and the strongest of them (0 to 1) (logs and tests). */
	SIGNAL47_API int32 PocketsShown(float* OutStrongest = nullptr);
	/** Logs every lit light within RadiusM of the eye: its name, owner, distance, intensity and scattering (and what it had). */
	SIGNAL47_API void LogLights(UWorld* World, const FVector& EyeUE, float RadiusM, const FString& Label);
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
	/** ATMOS2 (Tom's target 19 Nov: the rose afterglow, the sun just under the mesa, the whole sky salmon and rose, the land in its
	 *  rose light): how much of it there is now, 0 to 1, from the light's sun (just over the horizon to 6 degrees under) and gone on the
	 *  game's clock by 18:52, before the stars (which are never touched). StepRose sets it each frame after the sky's clock. */
	SIGNAL47_API void StepRose(UWorld* World, double LightSunElevDeg, double GameClockOfDay, double Daylight);
	SIGNAL47_API float RoseNow();
	SIGNAL47_API FLinearColor RoseColor();
	SIGNAL47_API float RoseSkyShare();
	/** The rose by the light's sun height and the game's clock (tests). */
	SIGNAL47_API double RoseAt(double LightSunElevDeg, double GameClockOfDay);
	/** LIGHT-EYE-20261203 s47.look.HorrorPockets (light/shadow audit item 6): one local fog pocket round the player inside a horror place
	 *  at night (S47NightLook::HorrorRoom: the barn, the church, the cinema, the old house, the sheds, SARO's records, the east wing),
	 *  so the flashlight's beam has a body in the air there. Low (under the ceiling), lit only through the volumetric fog by the lamps
	 *  and the flashlight, no glow of its own; the global fog is never touched and it is never drawn outdoors (so never in the town's
	 *  streets) or with Fog Off. Its strength (pure): bOn the switch, Night 0 to 1, Outdoors 0 under a roof to 1. 0: none. */
	SIGNAL47_API double HorrorPocketK(bool bOn, double Night, double Outdoors, bool bHorrorRoom, int32 FogTier, bool bAllowed);
	/** Each frame from S47NightLook::Step: eases toward HorrorPocketK and keeps the pocket on the player (EyeUE). */
	SIGNAL47_API void StepHorrorPocket(UWorld* World, double Night, double Outdoors, bool bHorrorRoom, const FVector& EyeUE, int32 FogTier, bool bAllowed, double Dt);
	/** The pocket's strength drawn now, 0 to 1 (logs and tests). */
	SIGNAL47_API float HorrorPocketNow();
	SIGNAL47_API bool HorrorPocketSelfTest(TArray<FString>& Lines);
	// ---- WINDSCREEN-FOG-20261205 (Tom, d278: the headlights lit the ground fog into a white wall in front of the windscreen) ----
	/** A: s47.fog.GroundHeadTame (1). The truck's headlights' volumetric scattering times this (pure): Lerp(1, .2, GroundK) with the
	 *  switch on, 1 with it off. */
	SIGNAL47_API float GroundHeadMul(bool bOn, float GroundK);
	/** A (pure): whether the truck's headlights lose their air pocket and their lamp-lift gain (gain 1): the switch on and GroundK over .05. */
	SIGNAL47_API bool GroundHeadNoPocket(bool bOn, float GroundK);
	/** A, now: GroundHeadNoPocket with the switch and the ground fog as they are (S47LampLift asks it). */
	SIGNAL47_API bool GroundHeadTamed();
	/** B: s47.fog.StartOwner (1): r.LocalFogVolume.GlobalStartDistance has one writer. Each system that wants the local fog near the eye
	 *  claims a distance under its own key and releases it when done. The shortest request can lower the existing engine value.
	 *  An explicit higher-priority engine override still wins. At 0, use the original writers for comparisons. */
	SIGNAL47_API bool StartOwnerOn();
	SIGNAL47_API void ClaimStart(const TCHAR* Key, float Cm, const void* Instance = nullptr);
	SIGNAL47_API void ReleaseStart(const TCHAR* Key, const void* Instance = nullptr);
	/** B (pure): the distance the claims give, min(claims, 1000); 1000 with none. */
	SIGNAL47_API float StartFromClaims(const TArray<float>& Claims);
	/** B: once a frame (after the ground fog's step): writes the claims' distance if it changed. */
	SIGNAL47_API void StepStart();
	SIGNAL47_API void ResetStart();
	SIGNAL47_API void ResetVolumes();
	/** C: s47.fog.GroundSmooth (1) (pure): the ground fog's floor one step on toward Want (Unreal cm): taken at once only when the eye
	 *  moved more than 50 m in one step or the area changed (bOutSnapped then), else at most .75 m a second. */
	SIGNAL47_API double GroundFloorStep(double Floor, double Want, double Dt, double EyeStepCm, bool bAreaChanged, bool& bOutSnapped);
	/** C: components (with everything attached under them) the ground fog's rays go through: the trucks and their cabs (S47Truck). */
	SIGNAL47_API void AddGroundIgnore(USceneComponent* Root);
	/** Self-test lines (S47SelfTest): the pure parts. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
