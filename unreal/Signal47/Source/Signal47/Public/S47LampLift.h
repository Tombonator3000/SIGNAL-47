#pragma once

#include "CoreMinimal.h"

class ULightComponent;
class UWorld;

// LAMP-LIFT-20261125 (Tom 25 Nov, SARO's yard at night: the street lamps, yard lamps and police lights "just look like a glowing object
// glued on top"; "maybe a weak cone of fog in the light so there is depth?"). Rendering only, nothing here is a game rule, and the
// global fog, the sky and the stars are never touched (Tom: «Ikke endre stjernehimmelen punktum»): the height fog keeps its density,
// falloff and reach, so the open sky away from the lamps is exactly as before. What changes is what the lamps themselves put into the
// thin night air that is already there (volumetric fog on with the graphics menu's Fog Low/High):
//  - the air: each practical lamp within s47.look.LampLiftReach (60 m) of the eye scatters more in the volumetric fog, so a soft cone
//    stands under a street head and a soft ball round a wall pack. The street heads get no volumetric shadow (M6 critic round 4: the
//    head's own shadow cut a ragged orange cloud into Caliche's coarse froxels). Nearest first, at most s47.look.LampLiftMax at once,
//    asked four times a second; each light is given back what it had when it leaves the reach, by day, with Fog Off, or with the switch 0.
//    The gas station (signed off) only gets this air part, on its own switch s47.look.LampLiftGas.
//  - the head: the cobra heads' own halo (S47StreetLamps::Shine, M_WebGlow) brighter and a little wider near (bloom is 0 in this game's
//    picture, so a lit bowl was a hard disc against its dark housing); SARO's wall packs, the station lamps and the motel's porches get
//    a small camera-facing M_WebGlow halo of their own that follows their light (feed, flicker, outage) each frame.
//  - the police light bar (S47Props' beacon): its two turning beams scatter more, a soft halo flashes on each lens, and a low shadowless
//    wash under each half throws the flash red and blue onto the car and the ground (S47Props::UpdateBeacon).
//  - the headlights: the truck's beams scatter s47.look.LampLiftHeadGain times what they would (S47Atmos::HeadlightScatter); the
//    sheriff's and the deputy's cars' headlights (0 before) get s47.look.LampLiftHead in the reach.
// s47.look.LampLift 0: everything exactly as before (no light changed, no halo drawn, nothing made).
namespace S47LampLift
{
	/** s47.look.LampLift is on. */
	SIGNAL47_API bool On();
	SIGNAL47_API void SetForTest(bool bEnabled);
	/** On, and s47.look.LampLiftGas: the gas station's canopy lights take part (the air only). */
	SIGNAL47_API bool GasOn();
	/** The cobra heads' halo near the lamp: its centre's share of the lens's glow and its width (m), from what it would otherwise be. */
	SIGNAL47_API float HaloShare(float Otherwise);
	SIGNAL47_API float HaloSize(float Otherwise);
	/** The truck's headlights' volumetric scattering, from what it would otherwise be. */
	SIGNAL47_API float HeadScatter(float Otherwise);
	/** The police light bar: the beams' scattering (from theirs), its lens halo's share of the lens glow and width (m), the wash's candelas
	 *  at a full flash (0: none). */
	SIGNAL47_API float BarScatter(float Otherwise);
	SIGNAL47_API float BarHaloShare();
	SIGNAL47_API float BarHaloSize();
	SIGNAL47_API float BarWash();
	/** The tags that make a light a headlight or a light bar lamp for the lift (the sheriff's and the deputy's cars). */
	SIGNAL47_API extern const FName HeadTag;
	SIGNAL47_API extern const FName BarTag;

	/** What kind of practical lamp a light is (pure, from its name and tags; the self-test reads it). */
	enum class EKind : uint8 { None, Street, Wall, Gas, Bar, Head };
	SIGNAL47_API EKind KindOf(const FString& Name, const TArray<FName>& Tags, bool bGasCanopy, bool bInterior);
	/** The scattering a lamp of a kind is lifted to, from what it has (before the distance and the night's fade). */
	SIGNAL47_API float TargetFor(EKind Kind, float Orig, bool bPoint);

	/** FX-LOOSE-20261125: how many pockets of air at most and how dense each at most (radial extinction per metre), from the graphics:
	 *  bTierOn s47.look.LampLiftAirTier; FogTier the menu's (0 Off, 1 standard: High and Medium, 2 high: Ultra); Effects 0 reduced
	 *  (Medium, Low); bVolumetricFog r.VolumetricFog; bIntoVolumetric r.LocalFogVolume.RenderIntoVolumetricFog; Reduced
	 *  s47.look.LampLiftAirReduced. None without volumetric fog to voxelise into (pure; the self-test reads it). */
	struct FAirTier { int32 MaxCount = 16; float MaxExt = 1.f; };
	SIGNAL47_API FAirTier AirTierFor(bool bTierOn, int32 FogTier, int32 Effects, bool bVolumetricFog, bool bIntoVolumetric, int32 Reduced);
	/** FX-LOOSE-20261125: a lamp's reach in metres for its lift and its pocket: Caliche's street heads TownM (s47.look.LampLiftAirTownReach,
	 *  0 off) if that is further, every other lamp BaseM (pure). */
	SIGNAL47_API float AirReachFor(EKind Kind, const FString& Name, float BaseM, float TownM);
	/** FX-LOOSE-20261125 (review): a pocket's fade K one step toward Target over FadeS seconds (0: at once), and a lamp's place in the
	 *  pockets' order (its distance, 20 % nearer when it has a pocket and bHold: s47.look.LampLiftAirHold) (pure). */
	SIGNAL47_API float AirFadeStep(float K, float Target, float Dt, float FadeS);
	SIGNAL47_API float AirRank(float Dist, bool bHeld, bool bHold);
	/** FX-LOOSE-20261125: whether a pocket (centre At, radius in cm) is within HalfConeDeg of the view (Fwd; zero: always), widened by its
	 *  own size; the eye inside it counts as in view (pure). */
	SIGNAL47_API bool InView(const FVector& Eye, const FVector& Fwd, const FVector& At, float RadiusCm, float HalfConeDeg);

	/** Each frame from AS47Web::UpdateNativeFog, after the fog pockets: Daylight as the sky has it, Eye the camera (Unreal), FogTier the
	 *  graphics menu's (0 Off), bAllowed false (the finale's sky) gives everything back; Effects the menu's (0 reduced: fewer pockets). */
	SIGNAL47_API void Step(UWorld* World, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed, int32 Effects = 1);
	/** FX-LIFT-R2: a lamp's scattering as its owner sets it each frame (Otherwise), with the lift on it if it is lifted. */
	SIGNAL47_API float Scatter(const ULightComponent* L, float Otherwise);
	/** How many lights are lifted now, and how many halos drawn (logs and the F10 lines). */
	SIGNAL47_API int32 Lifted();
	SIGNAL47_API int32 HalosShown();
	/** FX-LIFT-R2: how many lamp air pockets are drawn. */
	SIGNAL47_API int32 AirShown();
	/** Logs each lifted light (name, kind, distance, what it had and has). */
	SIGNAL47_API void LogLifted(const FString& Label);
	/** Self-test lines (pure parts). */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
