#include "S47Atmos.h"
#include "S47SaroHero.h"

#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "S47Props.h"
#include "S47Three.h"
#include "Components/LocalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "UObject/UObjectIterator.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "S47LampLift.h"
#include "S47NightLook.h"
#include "S47Sky.h"
#include "S47TownSites.h"
#include "S47TownLevel.h"
#include "S47Web.h"
#include "UObject/WeakObjectPtrTemplates.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Atmos, Log, All);

namespace S47AtmosLocal
{
	// ---- night haze (the fog's second layer) ----
	// Off by default (ATMOS2 pictures 19 Nov, ~/scratch-bm/atmos2-pairs): with only the beams scattering (the flashlight, the headlights,
	// the chosen lamps) and the rest at a share, the open star sky stays within about 1 % (zenith +1.3, horizon +0.6), but where a beam
	// lights the haze in front of the stars (the headlights through the windscreen +36 %, the flashlight in the desert +6 %) or the lamps'
	// own glow of before is less (the array -8 %, the farm -8 %) the sky changes more than 2 %. Tom's rule on the star sky decides: 1 to try it.
	TAutoConsoleVariable<float> CvHaze(TEXT("s47.nighthaze"), 0.f,
		TEXT("ATMOS-20261119 night haze: strength of the ground-hugging haze at night (the height fog's second layer, lit by the volumetric fog). 0, the default: none, as before; 1 to try it."));
	TAutoConsoleVariable<float> CvHazeDensity(TEXT("s47.nighthaze.Density"), .10f,
		TEXT("Night haze: fog density at the ground under the eye (F10's light mist is .04, about 100 m)."));
	TAutoConsoleVariable<float> CvHazeFalloff(TEXT("s47.nighthaze.Falloff"), 4.f,
		TEXT("Night haze: height falloff (Unreal's; 4 halves the haze about every 2.5 m up, 5 at most). What reaches the sky above the eye goes as Density / Falloff (pictures 19 Nov: .06 / .9 lifted the zenith 0.5 of 255)."));
	TAutoConsoleVariable<float> CvHazeLift(TEXT("s47.nighthaze.Lift"), 0.f,
		TEXT("Night haze: metres the haze's floor stands over the ground under the eye."));
	TAutoConsoleVariable<float> CvHazeIndoor(TEXT("s47.nighthaze.Indoor"), .3f,
		TEXT("Night haze: share kept while the player is indoors (the fog is the whole world's; the windows still show it)."));
	TAutoConsoleVariable<float> CvHeadScatter(TEXT("s47.nighthaze.HeadScatter"), .5f,
		TEXT("Night haze: the truck's headlights' volumetric scattering with the haze on (0, .4, .8). Without the haze .8, as before."));
	TAutoConsoleVariable<float> CvLampScatter(TEXT("s47.nighthaze.LampScatter"), .4f,
		TEXT("Night haze: every light but the beams keeps this share of its volumetric scattering while the haze is on (the haze is denser: about as much lit air round them as before). 1: all of it; 0: only the beams (OPPSKRIFT.md, one beam per place)."));
	TAutoConsoleVariable<float> CvHazePhase(TEXT("s47.nighthaze.Phase"), -1.f,
		TEXT("Night haze: the volumetric fog's scattering distribution (g, -.9 to .9) while the haze is on. Negative: the lookdev's own (.35), as before."));
	TAutoConsoleVariable<float> CvMoonScatter(TEXT("s47.nighthaze.MoonScatter"), 1.f,
		TEXT("Night haze: the moon's volumetric scattering is multiplied by this while the haze is on (1: as before; the moonlit haze is the faint blue)."));
	// ATMOS2: only the chosen beam lights scatter in the haze (OPPSKRIFT.md: one beam per place, the rest at 0). A light is a beam when it
	// carries the component tag S47Beam (the flashlight, the truck's headlights) or its name holds one of these words (comma list).
	TAutoConsoleVariable<FString> CvBeams(TEXT("s47.nighthaze.Beams"), TEXT("EastWingBeam,S47Exterior_Yard02,S47Exterior_WestSouth,S47FarmLightYardLight,S47TownLight_feed_porch_door,S47TownLight_sheriff_lamp_e1,S47CemeteryLampSpot"),
		TEXT("Night haze: names (parts of) of the lamps that keep a beam in the haze besides the flashlight and the headlights; every other light scatters 0 while the haze is on."));
	TAutoConsoleVariable<float> CvLampBeam(TEXT("s47.nighthaze.LampBeam"), 1.2f,
		TEXT("Night haze: the volumetric scattering of a chosen beam lamp (s47.nighthaze.Beams) while the haze is on."));
	TAutoConsoleVariable<int32> CvBeamPass(TEXT("s47.nighthaze.BeamPass"), 1,
		TEXT("Night haze: 1 puts every light but the beams at 0 scattering while the haze is on (and back after); 0 leaves them as they are."));
	TAutoConsoleVariable<float> CvHazeReach(TEXT("s47.nighthaze.Reach"), 260.f,
		TEXT("Night haze: metres of the volumetric fog (its lit froxels) with the haze on, at least the fog's own. 0: the fog's own."));

	// ---- NIGHTHAZE3: local fog pockets round chosen lights (S47Atmos::StepPockets) ----
	// Round 2 (ATMOS2) found the whole height fog's second layer barely shows at the lamps and lifts the sky over SARO; so the air is
	// made thicker only where a lamp is, in a low local fog volume voxelised into the volumetric fog (r.LocalFogVolume.RenderIntoVolumetricFog),
	// lit by the lamp's own scattering with its volumetric shadow (the canopy, the pole, the bowl are the blockers: OPPSKRIFT.md, Toonen).
	// Off by default (NIGHTHAZE3 pictures 19 Nov, ~/scratch-bm/nighthaze3-pairs/pairs4): the star sky is unchanged (sky crops within
	// 0.3 %, 1.3 % at SARO 23:30 where another change moved the horizon) and it costs 0.1 to 0.6 ms GPU, but only the canopy's soft lit air
	// and the yard heads' glow read as better; the street heads and the Plaza give a grainy orange cloud in Caliche's long, coarse
	// volumetric fog, and the diner's neon shows nothing. s47.nighthaze.PocketOnly gas,yard is the candidate to try.
	TAutoConsoleVariable<float> CvPockets(TEXT("s47.nighthaze.Pockets"), 0.f,
		TEXT("NIGHTHAZE3-20261119: strength of the night's local fog pockets at the gas station's canopy, Caliche's street heads, the Plaza's and the diner's neon and SARO's yard heads (0: none, as before; 1 the tuned look)."));
	TAutoConsoleVariable<float> CvPocketDensity(TEXT("s47.nighthaze.PocketDensity"), .22f,
		TEXT("Fog pockets: the height-mode extinction per metre at the ground in a pocket (falls off upward; the town's own ground haze is .1)."));
	TAutoConsoleVariable<float> CvPocketRadial(TEXT("s47.nighthaze.PocketRadial"), .05f,
		TEXT("Fog pockets: the radial-mode extinction per metre at a pocket's centre (softens its edge)."));
	TAutoConsoleVariable<float> CvPocketFalloff(TEXT("s47.nighthaze.PocketFalloff"), 250.f,
		TEXT("Fog pockets: Unreal's local height falloff (250: the pocket's top, its lamp plus PocketTop, has 8 % of the ground's)."));
	TAutoConsoleVariable<float> CvPocketTop(TEXT("s47.nighthaze.PocketTop"), .5f,
		TEXT("Fog pockets: metres the pocket reaches over its highest lamp (the sky above that is never in it)."));
	TAutoConsoleVariable<float> CvPocketScatter(TEXT("s47.nighthaze.PocketScatter"), 1.5f,
		TEXT("Fog pockets: a pocket's lamps' volumetric scattering at full strength (at least what they had)."));
	TAutoConsoleVariable<int32> CvPocketShadow(TEXT("s47.nighthaze.PocketShadow"), 1,
		TEXT("Fog pockets: 1 gives a pocket's shadowing lamps a volumetric shadow (the shafts); 0 leaves it as it is."));
	TAutoConsoleVariable<float> CvPocketPhase(TEXT("s47.nighthaze.PocketPhase"), .6f,
		TEXT("Fog pockets: the pockets' phase g (forward scattering: the beam brightest looking toward the lamp)."));
	TAutoConsoleVariable<float> CvPocketReach(TEXT("s47.nighthaze.PocketReach"), 110.f,
		TEXT("Fog pockets: metres from the eye within which a pocket is drawn (faded over its last 25 m)."));
	TAutoConsoleVariable<int32> CvTrailerHaze(TEXT("s47.town.TrailerHaze"), 1,
		TEXT("TRAILERS-HAZE-20261122: 1 a low light mist over the trailer park at night, its porch lights and festoon strings glowing in it (one local fog pocket of the NIGHTHAZE3 system, on by itself: not s47.nighthaze, not s47.nighthaze.Pockets, not PocketOnly); 0 no pocket there, as before. The sky above is never in it."));
	TAutoConsoleVariable<float> CvTrailerHazeDensity(TEXT("s47.town.TrailerHazeDensity"), 1.f,
		TEXT("TRAILERS-HAZE: the court's mist denser (above 1) or thinner (below), times its own fifth of s47.nighthaze.PocketDensity."));
	TAutoConsoleVariable<FString> CvPocketOnly(TEXT("s47.nighthaze.PocketOnly"), TEXT(""),
		TEXT("Fog pockets: only these (comma list of gas, caliche, plaza, diner, yard); empty: all."));
	// Each pocket's anchor: a placed prop's lamps (S47Props, attached to it), or components whose name holds a word (one pocket each or
	// one for all); with Capture the lamps within that many metres of the anchors are its lamps too (the diner's neon has no light of
	// its own: its two flood pools in front of the sign are).
	// Thick is the pocket's share of PocketDensity (NIGHTHAZE3 pictures: the canopy's broad tubes glare at more than 1; a 700 cd head
	// 4 to 8 m up needs about three times as much air under it before its cone reads).
	// TRAILERS-HAZE-20261122: bOwn: a pocket of its own, switched by s47.town.TrailerHaze and not by s47.nighthaze.Pockets or PocketOnly, its
	// top fixed over the court's highest string bulb (not over its tallest lamp, the water tower's yard light), its centre the middle of
	// its lamps' box; Radial: its share of the radial extinction (0: height mode only, a low blanket that never rises as a column: the
	// court's pocket is 60 m round, a radial density through that would stand tens of metres into the sky).
	struct FPocketSpec { const TCHAR* Name; const TCHAR* Prop; const TCHAR* Word; bool bEach; float Radius, Capture, Thick; bool bOwn; float Radial; };
	const FPocketSpec PocketSpecs[] = {
		{ TEXT("gas"), TEXT("gasCanopyTubes"), nullptr, false, 11.f, 0.f, 1.f, false, 1.f },
		{ TEXT("caliche"), nullptr, TEXT("S47Exterior_Caliche"), true, 6.5f, 0.f, 3.f, false, 1.f },
		{ TEXT("plaza"), nullptr, TEXT("S47NeonSpill_cinema"), false, 8.f, 3.f, 2.5f, false, 1.f },
		{ TEXT("diner"), nullptr, TEXT("S47NeonSpill_diner"), false, 6.5f, 2.5f, 2.5f, false, 1.f },
		{ TEXT("yard"), nullptr, TEXT("S47Exterior_Yard"), true, 5.5f, 0.f, 3.f, false, 1.f },
		// TRAILERS-HAZE-20261122 (Tom 22 Nov, the dusk photo): the trailer court's low ground mist, all its lamps (the porch lights, the
		// festoon strings' pools, the tower's yard light: S47FarmWorld's FS47TownSites names them S47TempLamp_trailers_N) in one pocket,
		// light (a fifth of the other pockets' density: a mist the bulbs glow in, not a cloud) and wide (60 m round: the court's 110 by 50 m)
		{ TEXT("trailers"), nullptr, TEXT("S47TempLamp_trailers"), false, 16.f, 0.f, .2f, true, 0.f },
	};
	struct FPocket
	{
		FString Key, Spec;
		FVector Centre = FVector::ZeroVector; // (the ground under the anchors, Unreal cm)
		float R = 5.f, H = 5.f, K = 0.f, Thick = 1.f, Radial = 1.f; // radius and height in metres, the strength now, its share of the density, of the radial one
		bool bOwn = false; // TRAILERS-HAZE: switched by s47.town.TrailerHaze alone
		TArray<TWeakObjectPtr<ULocalLightComponent>> Lights;
		TWeakObjectPtr<ULocalFogVolumeComponent> Fog;
	};
	struct FTaken { float Orig = 0.f, Set = 0.f, K = 0.f; bool bShadow = false; };
	TArray<FPocket> Pockets;
	TMap<TWeakObjectPtr<ULightComponent>, FTaken> Taken; // the lamps the pockets raise, with what they had
	TWeakObjectPtr<UWorld> PocketWorld;
	double PocketsAt = -100;
	bool bPocketsSaid = false;
	float PocketScatterOf(const FTaken& T) { return FMath::Lerp(T.Orig, FMath::Max(T.Orig, FMath::Max(0.f, CvPocketScatter.GetValueOnGameThread())), FMath::Clamp(T.K, 0.f, 1.f)); }

	// ---- LIGHT-EYE-20261203: the horror places' own air (S47Atmos::StepHorrorPocket) ----
	TAutoConsoleVariable<int32> CvHorrorPockets(TEXT("s47.look.HorrorPockets"), 1,
		TEXT("LIGHT-EYE-20261203 (light/shadow audit item 6): 1 (default) a low local fog pocket round the player inside the horror places at night (the barn, the church, the cinema, the old house, ")
		TEXT("the sheds, SARO's records room, the east wing), so the flashlight's beam shows in the air; never outdoors, never with Fog Off; the global fog untouched. 0: none, exactly as before."));
	TAutoConsoleVariable<float> CvHorrorDensity(TEXT("s47.look.HorrorPockets.Density"), .12f,
		TEXT("LIGHT-EYE-20261203: the horror pocket's height-mode extinction per metre at the floor (the yard's pockets are .22 times their share)."));
	TAutoConsoleVariable<float> CvHorrorPhase(TEXT("s47.look.HorrorPockets.Phase"), 0.f,
		TEXT("LIGHT-EYE-20261203: the horror pocket's phase g (0 even: the player's own beam, going away from the eye, still reads; forward values hide it)."));
	constexpr float HorrorRadiusM = 7.f, HorrorTopM = 2.6f, HorrorFootM = 1.6f;   // round the player; its top over the floor; the eye over the floor
	TWeakObjectPtr<ULocalFogVolumeComponent> HorrorFog;
	float HorrorK = 0.f;
	bool bHorrorSaid = false;

	// ---- FOG-MORE-20261204: the night's ground fog (S47Atmos::StepGroundNight) ----
	// Local fog volumes in height mode, with a radial part only as the mask the engine multiplies it by (FOG-MORE4; it adds no fog of its own: a low blanket, never a column), lit through the volumetric fog. The density
	// below a volume's centre grows as exp(depth / Depth), so each volume's floor is the LOWEST ground sampled under it: the fog is thickest
	// there (the hollows, the arroyos) and thins on the rises. Deeper ground missed by the rays is bounded in the volumetric fog by
	// r.LocalFogVolume.MaxDensityIntoVolumetricFog (1 per metre). The trailer court's mist (.044 per metre at its ground) is the reference.
	TAutoConsoleVariable<int32> CvGroundNight(TEXT("s47.fog.GroundNight"), 1,
		TEXT("FOG-MORE-20261204: 1 (default) a thin ground fog at night (1-3 m deep, local fog volumes round the player and in the nearest hollows; in after dusk, out before dawn; outdoors; Fog Standard/High only; the global fog untouched); 0 none, as before."));
	// FOG-MORE2-20261204 (d257 pictures: .03 / .9 m unlit was nowhere to be seen, not even in the flashlight): .10 per metre at the floor,
	// a third left 1 m up (at a standing eye about .018 per metre: some 40 % over 30 m along the ground, the ground at 30-100 m milky),
	// a faint glow of its own (half the farm site's mist) so the moon alone shows it, and the local fog's start distance brought to 2 m.
	TAutoConsoleVariable<float> CvGroundDensity(TEXT("s47.fog.GroundNight.Density"), .05f, // (FOG-HOTFIX-20261204: .05, was .10)
		TEXT("Ground fog: extinction per metre at a blanket's floor (the lowest ground under it). The trailer court's mist is .044, a lamp pocket .22-.66."));
	TAutoConsoleVariable<float> CvGroundDepth(TEXT("s47.fog.GroundNight.Depth"), 1.0f,
		TEXT("Ground fog: metres over the floor where it has thinned to a third (1/e); about three times this is all there is of it."));
	TAutoConsoleVariable<float> CvGroundRadius(TEXT("s47.fog.GroundNight.Radius"), 60.f,
		TEXT("Ground fog: the blanket round the player, metres (it follows the player; its floor the lowest ground within it)."));
	TAutoConsoleVariable<int32> CvGroundHollows(TEXT("s47.fog.GroundNight.Hollows"), 2,
		TEXT("Ground fog: how many pools besides, in the lowest hollows 80-150 m out (0-4; 0: the blanket alone)."));
	TAutoConsoleVariable<float> CvGroundHollowGain(TEXT("s47.fog.GroundNight.HollowGain"), 1.4f,
		TEXT("Ground fog: a hollow pool's density, times the blanket's."));
	// FOG-MORE4-20261204 (d258: the volume in every tile, visible, 0.1/m, and nothing drawn): UE 5.8 combines a local fog volume's two
	// modes as coverages MULTIPLIED, 1 - T = (1 - T_radial)(1 - T_height) (LocalFogVolumeCommon.ush:271-273; VolumetricFog.usf:264-266,
	// "Sigma_T = -log(A - A*B + B)"), so with the radial extinction 0 (T_radial 1) the height fog is multiplied by 0 and nothing at all is
	// drawn, however dense. The radial part is the volume's mask: dense enough that its own transmittance is about 0 over the blanket
	// (then 1 - T is the height fog's alone), thinning to 0 at the sphere's edge, which softens the blanket's rim.
	TAutoConsoleVariable<float> CvGroundRadial(TEXT("s47.fog.GroundNight.Radial"), 6.f,
		TEXT("FOG-MORE4: the ground fog volumes' radial extinction, the mask the engine multiplies the height fog by (0: NOTHING is drawn; 4-8: the height fog whole, a soft rim at the edge)."));
	TAutoConsoleVariable<int32> CvPocketMask(TEXT("s47.fog.PocketMask"), 1,
		TEXT("FOG-MORE4: 1 (default) the night's pockets (NIGHTHAZE3, SARO's hero yard pockets, wisps and ground mist, the trailer court's mist, the horror pocket) get the mask the engine multiplies their fog by, so they are drawn as designed (their own density and height); 0 exactly the old values (most of them drew nothing or a few percent)."));
	// FOG-HOTFIX-20261204 (d259: SARO's yard at 23:30 an orange whiteout once its hero pockets, wisps and mist were drawn; the town's gas
	// canopy and SARO's entrance too thick): SARO's hero volumes stay as they were unless .Hero is 1, and every masked pocket's density
	// is scaled by .Gain (they were tuned while the engine drew almost none of it)
	TAutoConsoleVariable<int32> CvPocketMaskHero(TEXT("s47.fog.PocketMask.Hero"), 0,
		TEXT("FOG-HOTFIX: 1 masks SARO's hero yard pockets, wisps and ground mist too (d259: a whiteout); 0 (default) their old values, as before FOG-MORE4."));
	TAutoConsoleVariable<float> CvPocketMaskGain(TEXT("s47.fog.PocketMask.Gain"), .35f,
		TEXT("FOG-HOTFIX: a masked pocket's density times this (they were tuned while drawn at a few percent). 1: as designed."));
	TAutoConsoleVariable<float> CvPocketMaskRadial(TEXT("s47.fog.PocketMask.Radial"), 6.f,
		TEXT("FOG-MORE4: the radial extinction given as the mask to height-designed pockets (4-8: their height fog whole, a soft rim)."));
	TAutoConsoleVariable<float> CvPocketMaskHeight(TEXT("s47.fog.PocketMask.Height"), 6.f,
		TEXT("FOG-MORE4: the height extinction (with falloff 1: even over the sphere) given as the mask to radial-designed volumes."));
	TAutoConsoleVariable<float> CvGroundGlow(TEXT("s47.fog.GroundNight.Glow"), 1.f,
		TEXT("FOG-MORE2: the ground fog's own faint moonlit glow, times (.006, .007, .010) (the farm site's night mist has .012, .014, .018). 0: lit only by the lights through the volumetric fog."));
	// FOG-TUNE-20261204 (d260: SARO's entrance at 23:00, the wall lamp over the door bloomed in the ground fog and washed the wall and the
	// ground warm white; the gas canopy a little thick): the ground fog thins round strong lamps near the eye
	TAutoConsoleVariable<int32> CvGroundLampFade(TEXT("s47.fog.GroundNight.LampFade"), 1,
		TEXT("FOG-TUNE: 1 (default) the ground fog thins to s47.fog.GroundNight.LampFadeTo when the eye is within s47.fog.GroundNight.LampFadeRange of a lit lamp that scatters (not the flashlight or the headlights); 0 as before."));
	TAutoConsoleVariable<float> CvGroundLampFadeTo(TEXT("s47.fog.GroundNight.LampFadeTo"), .3f, TEXT("FOG-TUNE: the ground fog's density share right under a strong lamp."));
	TAutoConsoleVariable<float> CvGroundLampFadeRange(TEXT("s47.fog.GroundNight.LampFadeRange"), 15.f, TEXT("FOG-TUNE: metres from a lamp within which the ground fog thins (linearly, whole at the lamp)."));
	TAutoConsoleVariable<float> CvGroundLampFadeRef(TEXT("s47.fog.GroundNight.LampFadeRef"), 500.f, // (SARO's yard heads are 500-600 cd)
		TEXT("FOG-TUNE: a lamp's luminous intensity in candela (converted from the lamp's own unit) counted as a strong lamp: a dimmer one thins the fog in proportion (a street's small lamps hardly at all)."));
	// FOG-TUNE2-20261204 (d261 tests, /tmp/s47-fogdbg: SARO's entrance stayed washed with Start 0, Glow 0 and LampFadeTo .1; it cleared
	// with s47.look.SaroLightHaze 0, the wall packs' scattering lift of 3, tuned for air with almost no fog)
	TAutoConsoleVariable<int32> CvGroundLampTame(TEXT("s47.fog.GroundNight.LampTame"), 1,
		TEXT("FOG-TUNE2: 1 (default) a lamp's lifted volumetric scattering (SARO's wall packs, s47.look.SaroLightHaze) eases back to its base as the ground fog comes in; 0 as before."));
	// FOG-GAS-20261204 (installed d262, town-gas-night 22:30, mean of the off/on shots: as is 63.9/67.5, ground fog off 49.4/56.2,
	// s47.look.LampLift 0 46.9/44.1, LampLiftGasMul 1 48.1/43.7, GasMul 2 53.0/54.0 (soft, not milky), TownRemodelHaze 0, PocketMask 0
	// and ScatterWide 0 no change, LampLiftAir 0 60.1/65.2): the canopy's lamps lifted ×5 in a fog that now draws
	TAutoConsoleVariable<int32> CvGroundGasTame(TEXT("s47.fog.GroundNight.GasTame"), 1,
		TEXT("FOG-GAS: 1 (default) the gas canopy's lamp lift (s47.look.LampLiftGasMul) eases to s47.fog.GroundNight.GasLiftMul as the ground fog comes in; 0 as before."));
	TAutoConsoleVariable<float> CvGroundGasLiftMul(TEXT("s47.fog.GroundNight.GasLiftMul"), 2.f,
		TEXT("FOG-GAS: the gas canopy lamps' scattering multiplier in the full ground fog (2: soft air under the canopy; 1: no lift)."));
	TAutoConsoleVariable<float> CvGroundStart(TEXT("s47.fog.GroundNight.Start"), 200.f,
		TEXT("FOG-MORE2: r.LocalFogVolume.GlobalStartDistance in cm while the ground fog is out (the engine's 1000 keeps every local fog 10 m from the eye, so none shows in the flashlight's near cone; a volume's own start distance can only be further). Lowered only, never raised; given back 1000 when it goes if it is still ours. 0: not touched."));
	TAutoConsoleVariable<float> CvGroundPhase(TEXT("s47.fog.GroundNight.Phase"), .25f,
		TEXT("Ground fog: phase g (low: the flashlight's beam going away still reads; the headlights' glow forward)."));
	TAutoConsoleVariable<int32> CvGroundHeadTame(TEXT("s47.fog.GroundHeadTame"), 1,
		TEXT("N-93: reduce headlight scatter and remove the truck's headlight air pockets in visible ground fog. 0: previous behaviour."));
	TAutoConsoleVariable<int32> CvGroundSmooth(TEXT("s47.fog.GroundSmooth"), 1,
		TEXT("N-93: continuous ground fog movement, more frequent floor samples and terrain traces through the truck. 0: previous behaviour."));
	TArray<TWeakObjectPtr<USceneComponent>> GroundIgnoreRoots;
	FVector GroundLastEye = FVector::ZeroVector;
	FString GroundLastArea;
	bool bGroundLastView = false;
	struct FGroundFog
	{
		FVector Centre = FVector::ZeroVector; // the floor under it (Unreal cm); XY its middle
		float R = 30.f, K = 0.f, Want = 0.f; // (Want: a hollow pool's; the blanket is always wanted)
		bool bPlayer = false;
		TWeakObjectPtr<ULocalFogVolumeComponent> Fog;
	};
	TArray<FGroundFog> GroundFogs; // [0]: the player's blanket, once made
	TWeakObjectPtr<UWorld> GroundWorld;
	double GroundSampledAt = -100, GroundHollowsAt = -100, GroundLast = -1;
	double GroundFloorWant = 0, GroundFloor = 0; bool bGroundFloor = false;
	float GroundK = 0.f;
	bool bGroundSaid = false; int32 GroundHollowSaid = 0;
	float GroundHeldStart = -1.f; // the start distance the ground fog set (as S47SaroHero's yard: lowered only, given back if still ours)
	void HoldGroundStart(bool bHold)
	{
		static IConsoleVariable* Start = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance"));
		if (!Start) return;
		const float Want = CvGroundStart.GetValueOnGameThread();
		if (S47Atmos::StartOwnerOn())
		{
			if (bHold && Want > 0.f) S47Atmos::ClaimStart(TEXT("ground"), FMath::Max(50.f, Want));
			else S47Atmos::ReleaseStart(TEXT("ground"));
			GroundHeldStart = -1.f;
			return;
		}
		if (bHold && Want > 0.f)
		{
			const float W = FMath::Max(50.f, Want);
			if (Start->GetFloat() > W) { Start->Set(W, ECVF_SetByGameOverride); GroundHeldStart = W; }
		}
		else if (GroundHeldStart > 0.f)
		{
			if (FMath::IsNearlyEqual(Start->GetFloat(), GroundHeldStart)) Start->Set(1000.f, ECVF_SetByGameOverride);
			GroundHeldStart = -1.f;
		}
	}
	TWeakObjectPtr<AActor> GroundOwner; double GroundOwnerTried = -100; // the web the volumes hang on, looked up at most every 2 s
	double GroundLampAt = -100; float GroundLampWant = 1.f, GroundLampMul = 1.f; bool bGroundLampSaid = false; // FOG-TUNE: the lamp fade
	// FOG-TUNE: the ground fog's share near the eye from the lit, scattering lamps round it (1: none near; LampFadeTo: right under one).
	// Every local light in this world, once a second; the flashlight and the headlights (S47Beam) are what the fog is for, so not them.
	float GroundLampShare(UWorld* World, const FVector& EyeUE, FString* OutNearest)
	{
		if (CvGroundLampFade.GetValueOnGameThread() == 0) return 1.f;
		const double Range = FMath::Clamp(CvGroundLampFadeRange.GetValueOnGameThread(), 1.f, 200.f) * 100.0;
		float Most = 0.f; const ULocalLightComponent* Near = nullptr;
		for (TObjectIterator<ULocalLightComponent> It; It; ++It)
		{
			const ULocalLightComponent* L = *It;
			if (!L || L->GetWorld() != World || !L->IsRegistered() || !L->IsVisible() || L->Intensity <= 0.f || L->VolumetricScatteringIntensity < .2f) continue;
			if (L->ComponentHasTag(S47Atmos::BeamTag)) continue;
			const double D = FVector::Dist(L->GetComponentLocation(), EyeUE);
			if (D >= Range) continue;
			// (its brightness against a strong lamp's, in candela whatever the lamp's own unit, so a dim porch light barely counts)
			const float Cd = L->Intensity * ULocalLightComponent::GetUnitsConversionFactor(L->IntensityUnits, ELightUnits::Candelas);
			const float Bright = FMath::Clamp(Cd / FMath::Max(1.f, CvGroundLampFadeRef.GetValueOnGameThread()), 0.f, 1.f);
			const float W = float(1.0 - D / Range) * FMath::Clamp(L->VolumetricScatteringIntensity, 0.f, 1.f) * Bright;
			if (W > Most) { Most = W; Near = L; }
		}
		if (OutNearest && Near) *OutNearest = Near->GetName();
		return FMath::Lerp(1.f, FMath::Clamp(CvGroundLampFadeTo.GetValueOnGameThread(), 0.f, 1.f), FMath::Clamp(Most, 0.f, 1.f));
	}

	// ---- heat haze ----
	TAutoConsoleVariable<float> CvHeat(TEXT("s47.heathaze"), 1.f,
		TEXT("ATMOS-20261119 heat haze: strength of the shimmer near the ground at distance on a hot afternoon. 0: none."));
	TAutoConsoleVariable<float> CvHeatForce(TEXT("s47.heathaze.Force"), -1.f,
		TEXT("Heat haze: the afternoon's heat held at this value (0 to 1) for pictures; negative: the day's own."));
	TAutoConsoleVariable<float> CvHeatPixels(TEXT("s47.heathaze.Pixels"), 1.6f,
		TEXT("Heat haze: the shimmer's largest displacement in pixels at 1080 lines (scaled with the view)."));
	TAutoConsoleVariable<int32> CvHeatTiers(TEXT("s47.fog.HeatHaze"), 1,
		TEXT("FOG-MORE-20261204: 1 (default) the heat shimmer in Tom's hours (from 11:00, strongest 13:00-15:00, gone by 17:00) and never with the graphics menu's Fog Off (Low); 0 as before (11:30-18:15, every tier)."));

	// ---- the longer dusk ----
	TAutoConsoleVariable<float> CvStretch(TEXT("s47.dusk.Stretch"), 0.f,
		TEXT("ATMOS2-20261119: minutes the light lags at 18:50 so the gold and the rose after sunset last longer and the deep blue less (FS47Sky::LightClock; 12 suggested, 15 at most). 0: as before. The stars' fade-in follows the light; the star field and the game clock are untouched, the night the same from 18:58."));

	// ---- the rose afterglow (ATMOS2) ----
	TAutoConsoleVariable<float> CvRose(TEXT("s47.dusk.Rose"), 1.f,
		TEXT("ATMOS2-20261119: the rose afterglow after sunset (Tom's target): a rose veil over the sky and rose in the sky's light on the land. 0: none, as before."));
	TAutoConsoleVariable<float> CvRoseVeil(TEXT("s47.dusk.RoseVeil"), .14f, TEXT("Rose afterglow: the veil's opacity over the sky at its fullest."));
	TAutoConsoleVariable<float> CvRoseGain(TEXT("s47.dusk.RoseGain"), 1.25f, TEXT("Rose afterglow: the veil's brightness (times the sky's own at that light)."));
	TAutoConsoleVariable<float> CvRoseSat(TEXT("s47.dusk.RoseSat"), .3f, TEXT("Rose afterglow: 0 a soft dusty rose, 1 a saturated salmon pink (Tom's target)."));
	TAutoConsoleVariable<float> CvRoseSky(TEXT("s47.dusk.RoseSky"), .30f, TEXT("Rose afterglow: how far the sky's light on the land turns rose at its fullest."));
	float RoseK = 0.f;
	TWeakObjectPtr<UStaticMeshComponent> RoseVeil;
	TWeakObjectPtr<UMaterialInstanceDynamic> RoseMid;
	bool bRoseTried = false;

	constexpr const TCHAR* HeatMaterialPath = TEXT("/Game/Signal47/Look/M_S47HeatHaze.M_S47HeatHaze");

	S47Atmos::FState GState;
	// the lights the beam pass has put at 0 (or raised to a beam), with what they had
	TMap<TWeakObjectPtr<ULightComponent>, float> Saved;
	TArray<TWeakObjectPtr<ULocalLightComponent>> Known;
	double KnownAt = -100; int32 Fights = 0;
	bool IsBeam(const ULightComponent* L, const TArray<FString>& Words)
	{
		if (!L) return false;
		if (L->ComponentHasTag(S47Atmos::BeamTag)) return true;
		const FString Name = L->GetName();
		for (const FString& W : Words) if (!W.IsEmpty() && Name.Contains(W)) return true;
		// (the town's rebuilt buildings tag theirs S47TownLight_<building>_<id>)
		for (const FName& T : L->ComponentTags) { const FString Tag = T.ToString(); for (const FString& W : Words) if (!W.IsEmpty() && Tag.Contains(W)) return true; }
		return false;
	}
	float HazeNow = 0.f, HeatNow = 0.f;
	TWeakObjectPtr<APostProcessVolume> HeatVolume;
	TWeakObjectPtr<UMaterialInstanceDynamic> HeatMid;
	bool bHeatMissingSaid = false, bHeatOnSaid = false, bHazeSaid = false;

	double Smooth(double A, double B, double X) { const double K = FMath::Clamp((X - A) / (B - A), 0.0, 1.0); return K * K * (3 - 2 * K); }
}

S47Atmos::FState& S47Atmos::State() { return S47AtmosLocal::GState; }

double S47Atmos::HeatAt(int32 HighF, double Clock, double Cloud, double Rain, double Dust)
{
	using namespace S47AtmosLocal;
	const double H = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0) / 3600.0;
	// A 72 F day has none, an 86 F day all of it; the ground is hottest from early afternoon, gone as the sun gets low (sunset 18:27).
	const double Warm = Smooth(72.0, 86.0, double(HighF));
	// FOG-MORE-20261204 (s47.fog.HeatHaze): Tom's hours, from 11, whole 13 to 15, gone by 17; 0: as before
	const double Hour = CvHeatTiers.GetValueOnAnyThread() != 0 ? Smooth(11.0, 13.0, H) * (1.0 - Smooth(15.0, 17.0, H))
		: Smooth(11.5, 13.5, H) * (1.0 - Smooth(16.75, 18.25, H));
	return FMath::Clamp(Warm * Hour * (1.0 - .7 * FMath::Clamp(Cloud, 0.0, 1.0)) * (1.0 - FMath::Clamp(Rain, 0.0, 1.0)) * (1.0 - .6 * FMath::Clamp(Dust, 0.0, 1.0)), 0.0, 1.0);
}

double S47Atmos::DuskStretchMinutes() { return FMath::Clamp(double(S47AtmosLocal::CvStretch.GetValueOnGameThread()), 0.0, 30.0); }
// (LAMP-LIFT-20261125: times s47.look.LampLiftHeadGain with s47.look.LampLift; as before with it 0)
float S47Atmos::HeadlightScatter()
{
	using namespace S47AtmosLocal;
	const float Base = HazeNow > .01f ? FMath::Clamp(CvHeadScatter.GetValueOnGameThread(), 0.f, 4.f) : .8f;
	return S47LampLift::HeadScatter(Base) * GroundHeadMul(CvGroundHeadTame.GetValueOnGameThread() != 0, GroundK);
}

float S47Atmos::GroundHeadMul(bool bOn, float K)
{
	return bOn ? FMath::Lerp(1.f, .2f, FMath::Clamp(K, 0.f, 1.f)) : 1.f;
}

bool S47Atmos::GroundHeadNoPocket(bool bOn, float K)
{
	return bOn && K > .05f;
}

bool S47Atmos::GroundHeadTamed()
{
	return GroundHeadNoPocket(S47AtmosLocal::CvGroundHeadTame.GetValueOnGameThread() != 0, S47AtmosLocal::GroundK);
}

double S47Atmos::GroundFloorStep(double Floor, double Want, double Dt, double EyeStepCm, bool bAreaChanged, bool& bOutSnapped)
{
	bOutSnapped = bAreaChanged || EyeStepCm > 5000.0;
	return bOutSnapped ? Want : FMath::FInterpConstantTo(Floor, Want, FMath::Max(0.0, Dt), 75.0);
}

void S47Atmos::AddGroundIgnore(USceneComponent* Root)
{
	if (Root) S47AtmosLocal::GroundIgnoreRoots.AddUnique(Root);
}
bool S47Atmos::OwnsLight(const ULightComponent* L)
{
	using namespace S47AtmosLocal;
	const TWeakObjectPtr<ULightComponent> W(const_cast<ULightComponent*>(L));
	return L && (Saved.Contains(W) || Taken.Contains(W));
}
float S47Atmos::LampScatter(float Unscaled) { using namespace S47AtmosLocal; return Unscaled * FMath::Lerp(1.f, FMath::Max(0.f, CvLampScatter.GetValueOnGameThread()), FMath::Clamp(HazeNow, 0.f, 1.f)); }
float S47Atmos::NightHazePhase(float Otherwise)
{
	using namespace S47AtmosLocal;
	const float G = CvHazePhase.GetValueOnGameThread();
	return HazeNow > .01f && G >= 0.f ? FMath::Lerp(Otherwise, FMath::Min(G, .9f), FMath::Clamp(HazeNow, 0.f, 1.f)) : Otherwise;
}
float S47Atmos::MoonScatter(float Unscaled) { using namespace S47AtmosLocal; return Unscaled * FMath::Lerp(1.f, FMath::Max(0.f, CvMoonScatter.GetValueOnGameThread()), FMath::Clamp(HazeNow, 0.f, 1.f)); }
double S47Atmos::RoseAt(double El, double Clock)
{
	using namespace S47AtmosLocal;
	const double S = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0);
	// in as the sun's limb goes under the mesas (+3 to 0 degrees), whole to -3.5, out by -6.5 (civil dusk), the first faint stars
	// coming through its end; an evening thing only, and nothing on the game's clock from 19:10 whatever the light does
	// (Tom 19 Nov, his arrow on the dusk series: the rose until about 18:45, then a glide of a quarter of an hour or more through the
	// blue hour, the lamps on, to the night by about 19:05: out from -3.5 to -6.5 degrees is 18:46 to 19:03 on an unstretched clock)
	const double In = Smooth(3.0, 0.0, El), Out = 1.0 - Smooth(-3.5, -6.5, El);
	const double Before = S > 12 * 3600 ? 1.0 - Smooth(19 * 3600 + 5 * 60, 19 * 3600 + 10 * 60, S) : 0.0;
	return FMath::Clamp(In * Out * Before, 0.0, 1.0);
}
float S47Atmos::RoseNow() { return S47AtmosLocal::RoseK; }
FLinearColor S47Atmos::RoseColor() { return FMath::Lerp(FLinearColor(1.00f, .88f, .68f), FLinearColor(1.00f, .76f, .48f), FMath::Clamp(S47AtmosLocal::CvRoseSat.GetValueOnGameThread(), 0.f, 1.f)); }
float S47Atmos::RoseSkyShare() { return FMath::Clamp(S47AtmosLocal::CvRoseSky.GetValueOnGameThread(), 0.f, 1.f); }

void S47Atmos::StepRose(UWorld* World, double LightSunElevDeg, double GameClockOfDay, double Daylight)
{
	using namespace S47AtmosLocal;
	RoseK = float(FMath::Max(0.0, double(CvRose.GetValueOnGameThread())) * RoseAt(LightSunElevDeg, GameClockOfDay));
	if (!World) return;
	const float A = FMath::Clamp(CvRoseVeil.GetValueOnGameThread(), 0.f, 1.f) * FMath::Min(RoseK, 1.f);
	UStaticMeshComponent* C = RoseVeil.Get();
	if (C && C->GetWorld() != World) C = nullptr;
	if (A < .005f) { if (C && C->IsVisible()) C->SetVisibility(false); return; }
	if (!C)
	{
		bRoseTried = true;
		UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Trans_2S.M_Web_Unlit_Trans_2S"));
		AActor* Owner = nullptr;
		if (TActorIterator<AS47Web> It(World); It) Owner = *It;
		if (!Ball || !Base || !Owner) return;
		// as the weather's veil (FS47Sky::DrawVeil): a sphere 18 km round the eye, inside the dome (30 km), past the land's mesas
		C = NewObject<UStaticMeshComponent>(Owner, TEXT("S47RoseVeil"));
		C->SetupAttachment(Owner->GetRootComponent());
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Ball);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->bAffectDistanceFieldLighting = false;
		C->bVisibleInReflectionCaptures = false;
		C->bVisibleInRealTimeSkyCaptures = false;
		C->SetVisibleInRayTracing(false);
		C->SetWorldScale3D(FVector(35000.f));
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base, C);
		C->SetMaterial(0, D);
		C->RegisterComponent();
		RoseVeil = C; RoseMid = D;
		UE_LOG(LogS47Atmos, Display, TEXT("S47: rose afterglow veil built"));
	}
	if (APlayerController* PC = World->GetFirstPlayerController()) if (PC->PlayerCameraManager) C->SetWorldLocation(PC->PlayerCameraManager->GetCameraLocation());
	if (UMaterialInstanceDynamic* D = RoseMid.Get())
	{
		// as bright as the sky it lies over is at that light (the dusk's Daylight about .1 to .5), salmon low, rose higher by the dome's own gradient
		const float Gain = FMath::Max(0.f, CvRoseGain.GetValueOnGameThread()) * float(FMath::Lerp(.06, .5, FMath::Clamp(Daylight, 0.0, 1.0)));
		D->SetVectorParameterValue(TEXT("Color"), RoseColor() * Gain);
		D->SetScalarParameterValue(TEXT("Opacity"), A);
	}
	if (!C->IsVisible()) C->SetVisibility(true);
}

float S47Atmos::NightHazeNow() { return S47AtmosLocal::HazeNow; }
float S47Atmos::HeatHazeNow() { return S47AtmosLocal::HeatNow; }

float S47Atmos::NightHazeVolumetricDistance(float Otherwise)
{
	using namespace S47AtmosLocal;
	const float Reach = FMath::Max(0.f, CvHazeReach.GetValueOnGameThread()) * 100.f;
	return HazeNow > .001f && Reach > Otherwise ? FMath::Lerp(Otherwise, Reach, FMath::Clamp(HazeNow * 4.f, 0.f, 1.f)) : Otherwise;
}

void S47Atmos::ApplyNightHaze(UExponentialHeightFogComponent* Fog, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed)
{
	using namespace S47AtmosLocal;
	if (!Fog) return;
	// Night only: in as the dusk deepens (the sky's Daylight under .45), whole by full dark; less indoors.
	const float Night = 1.f - float(Smooth(.05, .45, FMath::Clamp(double(Daylight), 0.0, 1.0)));
	const float Open = float(FMath::Lerp(double(FMath::Clamp(CvHazeIndoor.GetValueOnGameThread(), 0.f, 1.f)), 1.0, FMath::Clamp(GState.Outdoors, 0.0, 1.0)));
	const float K = bAllowed && FogTier > 0 ? FMath::Max(0.f, CvHaze.GetValueOnGameThread()) * Night * Open : 0.f;
	HazeNow = K;
	const float Density = K * FMath::Max(0.f, CvHazeDensity.GetValueOnGameThread());
	// The layer's floor: the ground under the eye (the eye stands 1.7 m over it on foot, about 2 in the cab), relative to the fog's own
	// height. Out in the land the ground is never far from that; on a mesa top the haze lies on the mesa, which is what one sees there.
	const float Floor = float(EyeUE.Z) - 170.f + CvHazeLift.GetValueOnGameThread() * 100.f - float(Fog->GetComponentLocation().Z);
	const float Falloff = FMath::Clamp(CvHazeFalloff.GetValueOnGameThread(), .05f, 5.f);
	FExponentialHeightFogData Second = Fog->SecondFogData;
	// (half a metre of movement or a thousandth of the density: the fog's render state is not rebuilt every frame for nothing)
	if (!FMath::IsNearlyEqual(Second.FogDensity, Density, .00002f) || !FMath::IsNearlyEqual(Second.FogHeightOffset, Floor, 50.f) || !FMath::IsNearlyEqual(Second.FogHeightFalloff, Falloff, .001f))
	{
		Second.FogDensity = Density; Second.FogHeightOffset = Floor; Second.FogHeightFalloff = Falloff;
		Fog->SetSecondFogData(Second);
	}
	if (!bHazeSaid && K > .5f)
	{
		bHazeSaid = true;
		UE_LOG(LogS47Atmos, Display, TEXT("S47: night haze on: density %.4f, falloff %.2f, floor %.1f m under the fog's height, volumetric reach %.0f m"),
			Density, Falloff, -Floor / 100.f, Fog->VolumetricFogDistance / 100.f);
	}
}

const FName S47Atmos::BeamTag(TEXT("S47Beam"));

float S47Atmos::LampScatterFor(const ULightComponent* L, float Unscaled)
{
	return S47LampLift::Scatter(L, LampScatterOwn(L, Unscaled)); // FX-LIFT-R2: a lifted lamp keeps its lift
}

float S47Atmos::LampScatterOwn(const ULightComponent* L, float Unscaled)
{
	using namespace S47AtmosLocal;
	// NIGHTHAZE3: a pocket's lamp (StepPockets ran first this frame): its own value raised by the pocket's strength
	if (FTaken* T = Taken.Find(TWeakObjectPtr<ULightComponent>(const_cast<ULightComponent*>(L))))
	{
		T->Orig = HazeNow <= .01f ? Unscaled : LampScatter(Unscaled);
		return T->Set = PocketScatterOf(*T);
	}
	if (HazeNow <= .01f) return Unscaled;
	TArray<FString> Words; CvBeams.GetValueOnGameThread().ParseIntoArray(Words, TEXT(","));
	return IsBeam(L, Words) ? FMath::Max(0.f, CvLampBeam.GetValueOnGameThread()) : LampScatter(Unscaled);
}

void S47Atmos::ForgetTownLight(ULocalLightComponent* C)
{
 // TownLevel restores its authored values. Neither pass may write back an old frame later.
 const TWeakObjectPtr<ULightComponent> Key(C);
 S47AtmosLocal::Saved.Remove(Key);
 S47AtmosLocal::Taken.Remove(Key);
}

void S47Atmos::StepBeams(UWorld* World, const FVector& EyeUE)
{
	using namespace S47AtmosLocal;
	if (!World) return;
	const bool bOn = HazeNow > .01f && CvBeamPass.GetValueOnGameThread() != 0;
	if (!bOn)
	{
		if (Saved.Num())
		{
			for (const auto& P : Saved) if (ULightComponent* L = P.Key.Get()) L->SetVolumetricScatteringIntensity(P.Value);
			UE_LOG(LogS47Atmos, Display, TEXT("S47: night haze beams: %d lights given back their scattering"), Saved.Num());
			Saved.Reset();
		}
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (Now - KnownAt > 1.0 || Now < KnownAt)
	{
		KnownAt = Now; Known.Reset();
		for (TObjectIterator<ULocalLightComponent> It; It; ++It) if (It->GetWorld() == World && !It->IsTemplate()) Known.Add(*It);
	}
	TArray<FString> Words; CvBeams.GetValueOnGameThread().ParseIntoArray(Words, TEXT(","));
	const float Lamp = FMath::Max(0.f, CvLampBeam.GetValueOnGameThread());
	const float Other = FMath::Max(0.f, CvLampScatter.GetValueOnGameThread());
	for (const TWeakObjectPtr<ULocalLightComponent>& W : Known)
	{
		ULocalLightComponent* L = W.Get();
		if (!L || FS47TownLevel::ReturnedLight(W) || L->ComponentHasTag(BeamTag)) continue; // (the flashlight and the headlights set their own each frame)
		if (Taken.Contains(TWeakObjectPtr<ULightComponent>(L))) continue; // (NIGHTHAZE3: a fog pocket's lamp is the pocket's)
		// (a light made to scatter more than Unreal's default 1 is an effect of its own: the shed's shafts, the massive light, the
		// UFOs' beams, the invasion's floods. They keep theirs; so does one this pass has already taken down)
		if (L->VolumetricScatteringIntensity > 1.01f && !Saved.Contains(L)) continue;
		const bool bBeam = IsBeam(L, Words);
		const float Cur = L->VolumetricScatteringIntensity;
		float* Was = Saved.Find(L);
		float Orig = Was ? *Was : Cur;
		// the others keep a share of what they had (s47.nighthaze.LampScatter): the haze is denser, so the air round them is about as
		// lit as it was without it, not more (the star sky over the lamps as before) and not less
		float Want = bBeam ? Lamp : Orig * Other;
		if (FMath::IsNearlyEqual(Cur, Want)) continue;
		if (Was) { Orig = *Was = Cur; Want = bBeam ? Lamp : Orig * Other; ++Fights; if (FMath::IsNearlyEqual(Cur, Want)) continue; } // its owner set it again since
		else Saved.Add(L, Cur);
		L->SetVolumetricScatteringIntensity(Want);
		// (a beam is shaped by what stands in its way: its volumetric shadow on, OPPSKRIFT.md after Faucher)
		if (bBeam && !L->bCastVolumetricShadow) L->SetCastVolumetricShadow(true);
	}
}

namespace S47AtmosLocal
{
	// The ground under an anchor: the lowest of five rays down (a sign over an awning, a head over its own arm), at most 30 m.
	double GroundUnder(UWorld* World, const FVector& At)
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FogPocket), false);
		double Low = At.Z - 400.0; bool bHit = false;
		const FVector Offsets[] = { FVector::ZeroVector, FVector(200, 0, 0), FVector(-200, 0, 0), FVector(0, 200, 0), FVector(0, -200, 0) };
		for (const FVector& O : Offsets)
		{
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, At + O, At + O - FVector(0, 0, 3000), ECC_Visibility, Q)) { Low = bHit ? FMath::Min(Low, Hit.ImpactPoint.Z) : Hit.ImpactPoint.Z; bHit = true; }
		}
		return Low;
	}
	// Finds (again) each pocket's anchors and lamps; a pocket found before keeps its fog volume.
	void FindPockets(UWorld* World, bool bOnlyOwn = false)
	{
		AS47Web* Web = nullptr;
		if (TActorIterator<AS47Web> It(World); It) Web = *It;
		if (!Web) return;
		TInlineComponentArray<USceneComponent*> Comps(Web);
		TArray<ULocalLightComponent*> AllLights;
		if (!bOnlyOwn) for (USceneComponent* C : Comps) if (ULocalLightComponent* L = Cast<ULocalLightComponent>(C)) AllLights.Add(L);
		TArray<FPocket> Found;
		// (only the own pocket wanted: the others stay as they were, with no search and no ground rays for them)
		if (bOnlyOwn) for (const FPocket& O : Pockets) if (!O.bOwn) Found.Add(O);
		for (const FPocketSpec& S : PocketSpecs)
		{
			if (bOnlyOwn && !S.bOwn) continue;
			// the anchors' places (Unreal cm) and the lamps that come with them
			TArray<TPair<FString, TArray<USceneComponent*>>> Groups;
			if (S.Prop)
			{
				UStaticMeshComponent* Mesh = AS47Props::PlacedMesh(S.Prop);
				if (!Mesh || Mesh->GetWorld() != World) continue;
				TArray<USceneComponent*> Kids;
				for (USceneComponent* K : Mesh->GetAttachChildren()) if (Cast<ULocalLightComponent>(K)) Kids.Add(K);
				if (Kids.Num()) Groups.Emplace(FString(S.Prop), Kids);
			}
			else
			{
				TArray<USceneComponent*> Hits;
				// (a neon's halo or spill not yet placed stands at the origin)
				for (USceneComponent* C : Comps) if (C->GetName().StartsWith(S.Word) && C->GetComponentLocation().SizeSquared() > 1e4) Hits.Add(C);
				if (S.bEach) for (USceneComponent* C : Hits) Groups.Emplace(C->GetName(), TArray<USceneComponent*>{ C });
				else if (Hits.Num()) Groups.Emplace(FString(S.Word), Hits);
			}
			for (const TPair<FString, TArray<USceneComponent*>>& G : Groups)
			{
				FPocket P; P.Spec = S.Name; P.Key = FString(S.Name) + TEXT(":") + G.Key; P.Thick = S.Thick; P.Radial = S.Radial; P.bOwn = S.bOwn;
				FVector Sum = FVector::ZeroVector; double Top = -1e9; FBox Spread(ForceInit);
				// (a prop's pocket stands round its first lamp, the canopy's main tube: the shop front's tubes are its lamps too)
				const TArray<USceneComponent*> Anchors = S.Prop ? TArray<USceneComponent*>{ G.Value[0] } : G.Value;
				for (USceneComponent* A : Anchors) { const FVector At = A->GetComponentLocation(); Sum += At; Spread += At; Top = FMath::Max(Top, At.Z); }
				FVector Centre = Sum / double(Anchors.Num());
				for (USceneComponent* A : G.Value) if (ULocalLightComponent* L = Cast<ULocalLightComponent>(A)) P.Lights.AddUnique(L);
				if (S.Capture > 0) for (ULocalLightComponent* L : AllLights)
				{
					if (P.Lights.Contains(L)) continue;
					for (USceneComponent* A : G.Value) if (FVector::Dist(A->GetComponentLocation(), L->GetComponentLocation()) < S.Capture * 100.f) { P.Lights.Add(L); Top = FMath::Max(Top, L->GetComponentLocation().Z); break; }
				}
				if (P.Lights.IsEmpty()) continue;
				// (a prop stands on the ground: its root; the canopy's own collision is in the way of a ray from under it)
				UStaticMeshComponent* PropMesh = S.Prop ? AS47Props::PlacedMesh(S.Prop) : nullptr;
				Centre.Z = PropMesh ? PropMesh->GetComponentLocation().Z : GroundUnder(World, Centre);
				// (the court's pocket: the middle of its lamps' box, and its top half a metre over the highest string bulb above the ground there)
				if (S.bOwn) { const FVector Mid = Spread.GetCenter(); Centre.X = Mid.X; Centre.Y = Mid.Y; Centre.Z = GroundUnder(World, Centre); }
				P.Centre = Centre;
				P.R = S.Radius + float(FVector2D(Spread.GetExtent().X, Spread.GetExtent().Y).Size() / 100.0);
				P.H = FMath::Max(3.f, S.bOwn ? float(S47TownSites::TrailerStringTop()) + FMath::Max(0.f, CvPocketTop.GetValueOnGameThread()) : float((Top - Centre.Z) / 100.0) + FMath::Max(0.f, CvPocketTop.GetValueOnGameThread()));
				if (const FPocket* Was = Pockets.FindByPredicate([&P](const FPocket& O) { return O.Key == P.Key; })) { P.Fog = Was->Fog; P.K = Was->K; }
				Found.Add(MoveTemp(P));
			}
		}
		// a pocket no longer found: its fog volume goes
		for (FPocket& O : Pockets) if (!Found.ContainsByPredicate([&O](const FPocket& P) { return P.Key == O.Key; })) if (ULocalFogVolumeComponent* F = O.Fog.Get()) F->DestroyComponent();
		const bool bNew = Found.Num() != Pockets.Num();
		Pockets = MoveTemp(Found);
		if (bNew)
		{
			for (const FPocket& P : Pockets)
			{
				FString Names; for (const TWeakObjectPtr<ULocalLightComponent>& L : P.Lights) if (L.IsValid()) Names += (Names.IsEmpty() ? TEXT("") : TEXT(", ")) + L->GetName();
				const FVector T = S47Three::ToThree(P.Centre);
				UE_LOG(LogS47Atmos, Display, TEXT("S47: fog pocket %s at (%.1f, %.1f, %.1f) three, %.1f m round, %.1f m high: %s"), *P.Key, T.X, T.Y, T.Z, P.R, P.H, *Names);
			}
		}
	}
}

int32 S47Atmos::PocketsShown(float* OutStrongest)
{
	int32 N = 0; float Most = 0.f;
	for (const S47AtmosLocal::FPocket& P : S47AtmosLocal::Pockets) if (P.K > .005f) { ++N; Most = FMath::Max(Most, P.K); }
	if (OutStrongest) *OutStrongest = Most;
	return N;
}

void S47Atmos::StepPockets(UWorld* World, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed)
{
	using namespace S47AtmosLocal;
	if (!World) return;
	if (PocketWorld.Get() != World) { Pockets.Reset(); Taken.Reset(); PocketWorld = World; PocketsAt = -100; }
	// the same night as the haze (in as the dusk deepens, whole by full dark, out before the dawn), outside only
	const float Night = 1.f - float(Smooth(.05, .45, FMath::Clamp(double(Daylight), 0.0, 1.0)));
	const float Base = bAllowed && FogTier > 0 ? FMath::Max(0.f, CvPockets.GetValueOnGameThread()) * Night * float(FMath::Clamp(GState.Outdoors, 0.0, 1.0)) : 0.f;
	// TRAILERS-HAZE: the court's own pocket runs on its own cvar; the system was never tied to s47.nighthaze (the volumetric fog is on with the
	// graphics menu's Fog, whatever the global haze), only to s47.nighthaze.Pockets, which returned early here. Same night, same gate, same reach.
	// SARO-HERO-20261126: SARO's yard pockets are drawn by the hero look as well (s47.look.SaroHero, on by default), whatever s47.nighthaze.Pockets
	const float HeroGate = bAllowed && FogTier > 0 ? Night * float(FMath::Clamp(GState.Outdoors, 0.0, 1.0)) : 0.f;
	float HeroMost = 0.f;
	for (const FPocketSpec& S : PocketSpecs) HeroMost = FMath::Max(HeroMost, HeroGate * FS47SaroHero::PocketBase(S.Name));
	const float BaseOwn = bAllowed && FogTier > 0 ? (CvTrailerHaze.GetValueOnGameThread() != 0 ? 1.f : 0.f) * Night * float(FMath::Clamp(GState.Outdoors, 0.0, 1.0)) : 0.f;
	if (Base <= .001f && HeroMost <= .001f && BaseOwn <= .001f && Taken.IsEmpty() && !Pockets.ContainsByPredicate([](const FPocket& P) { return P.K > 0.f; })) return;
	const double Now = World->GetTimeSeconds();
	// Search again every 3 s. With only the court's own pocket wanted (Base 0, the default) the search is that pocket's alone, and only while
	// the eye is near the court (once found), else every 10 s: the court may not be in this area at all.
	if (Base > .001f || HeroMost > .001f || BaseOwn > .001f)
	{
		double Every = 3.0; bool bNear = true;
		if (Base <= .001f && HeroMost <= .001f)
		{
			const FPocket* Own = Pockets.FindByPredicate([](const FPocket& P) { return P.bOwn; });
			if (Own) bNear = FVector::Dist2D(Own->Centre, EyeUE) / 100.0 - Own->R < FMath::Max(1.f, CvPocketReach.GetValueOnGameThread()) + 30.0;
			else Every = 10.0;
		}
		if (bNear && (Now - PocketsAt > Every || Now < PocketsAt)) { PocketsAt = Now; FindPockets(World, Base <= .001f && HeroMost <= .001f); }
	}
	TArray<FString> Only; CvPocketOnly.GetValueOnGameThread().ParseIntoArray(Only, TEXT(","));
	for (FString& O : Only) O.TrimStartAndEndInline();
	const float Reach = FMath::Max(1.f, CvPocketReach.GetValueOnGameThread());
	AActor* Owner = nullptr;
	TMap<ULocalLightComponent*, float> Want; // each lamp's strongest pocket
	for (FPocket& P : Pockets)
	{
		const double D = FVector::Dist2D(P.Centre, EyeUE) / 100.0 - P.R;
		bool bLit = false;
		for (const TWeakObjectPtr<ULocalLightComponent>& W : P.Lights) if (const ULocalLightComponent* L = W.Get(); L && !FS47TownLevel::ReturnedLight(W)) bLit |= L->IsVisible() && L->Intensity > 0.f;
		const float HeroK = P.bOwn ? 0.f : HeroGate * FS47SaroHero::PocketBase(*P.Spec);
		P.K = FMath::Max((P.bOwn ? BaseOwn : Base) * (P.bOwn || Only.IsEmpty() || Only.Contains(P.Spec) ? 1.f : 0.f), HeroK) * float(FMath::Clamp((Reach - D) / 25.0, 0.0, 1.0)) * (bLit ? 1.f : 0.f);
		ULocalFogVolumeComponent* F = P.Fog.Get();
		if (P.K <= .005f) { if (F && F->IsVisible()) F->SetVisibility(false); continue; }
		if (!F)
		{
			if (!Owner) if (TActorIterator<AS47Web> It(World); It) Owner = *It;
			if (!Owner) continue;
			F = NewObject<ULocalFogVolumeComponent>(Owner, MakeUniqueObjectName(Owner, ULocalFogVolumeComponent::StaticClass(), FName(*(TEXT("S47FogPocket_") + P.Spec))));
			F->SetupAttachment(Owner->GetRootComponent());
			F->RegisterComponent();
			// (no glow of its own: what lights it is its lamps through the volumetric fog, and a little moon; the pocket is centred on the
			// ground, so its upper half is the pocket and the height mode thins it upward to its top over the lamp)
			F->SetFogEmissive(FLinearColor::Black);
			F->SetFogAlbedo(FLinearColor(.70f, .70f, .74f));
			F->SetHeightFogOffset(0.f);
			P.Fog = F;
		}
		F->SetWorldLocation(P.Centre);
		// FOG4-20261119: a local fog volume is a sphere and must be scaled alike on every axis (Epic; the shader keeps one scale, so
		// the round-3 R,R,H ellipsoid was drawn wrong). The sphere is as big as the pocket's widest; its height is the falloff's, scaled
		// by Size/H so the density at a height above the ground is what it was with the Z scale (the falloff is per unit-sphere radius).
		const float Size = FMath::Max(P.R, P.H);
		F->SetWorldScale3D(FVector(Size / 5.f));
		F->SetHeightFogFalloff(FMath::Max(1.f, CvPocketFalloff.GetValueOnGameThread()) * Size / FMath::Max(P.H, 1.f) * (HeroK > 0 ? FS47SaroHero::PocketFalloff(*P.Spec) : 1.f)); // (SARO-HERO round 9: the yard's pockets thin less toward the lamp)
		F->SetFogPhaseG(FMath::Clamp(CvPocketPhase.GetValueOnGameThread(), 0.f, .95f));
		// (FOG-HOTFIX: a pocket SARO's hero look draws is a hero pocket: masked only with s47.fog.PocketMask.Hero 1)
		const bool bHeroPocket = !P.bOwn && HeroK > 0;
		const float Ht = P.K * P.Thick * FMath::Max(0.f, CvPocketDensity.GetValueOnGameThread()) * (P.bOwn ? FMath::Max(0.f, CvTrailerHazeDensity.GetValueOnGameThread()) : 1.f) * PocketMaskGain(bHeroPocket),
			Rd = PocketRadialMask(P.K * P.Thick * P.Radial * FMath::Max(0.f, CvPocketRadial.GetValueOnGameThread()), P.bOwn ? TEXT("trailer court mist") : bHeroPocket ? TEXT("SARO hero yard pockets") : TEXT("NIGHTHAZE3 pockets"), bHeroPocket);
		if (!FMath::IsNearlyEqual(F->HeightFogExtinction, Ht, .0005f)) F->SetHeightFogExtinction(Ht);
		if (!FMath::IsNearlyEqual(F->RadialFogExtinction, Rd, .0005f)) F->SetRadialFogExtinction(Rd);
		if (!F->IsVisible()) F->SetVisibility(true);
		for (const TWeakObjectPtr<ULocalLightComponent>& W : P.Lights) if (ULocalLightComponent* L = W.Get(); L && !FS47TownLevel::ReturnedLight(W)) { float& K = Want.FindOrAdd(L); K = FMath::Max(K, P.K); }
	}
	// the lamps: raised by their pocket's strength from what they had (their owner may set it again: that is what they have then),
	// with a volumetric shadow while in it; given back all they had once no pocket wants them
	const bool bShadow = CvPocketShadow.GetValueOnGameThread() != 0;
	for (const TPair<ULocalLightComponent*, float>& P : Want)
	{
		ULocalLightComponent* L = P.Key;
		FTaken* T = Taken.Find(TWeakObjectPtr<ULightComponent>(L));
		if (!T) { T = &Taken.Add(TWeakObjectPtr<ULightComponent>(L)); T->Orig = L->VolumetricScatteringIntensity; T->Set = T->Orig; T->bShadow = L->bCastVolumetricShadow; }
		else if (!FMath::IsNearlyEqual(L->VolumetricScatteringIntensity, T->Set, .002f)) T->Orig = L->VolumetricScatteringIntensity;
		T->K = P.Value;
		T->Set = PocketScatterOf(*T);
		if (!FMath::IsNearlyEqual(L->VolumetricScatteringIntensity, T->Set, .002f)) L->SetVolumetricScatteringIntensity(T->Set);
		if (bShadow && L->CastShadows && !L->bCastVolumetricShadow) L->SetCastVolumetricShadow(true);
	}
	for (auto It = Taken.CreateIterator(); It; ++It)
	{
		ULightComponent* L = It->Key.Get();
		if (L && Want.Contains(Cast<ULocalLightComponent>(L))) continue;
		if (L) { L->SetVolumetricScatteringIntensity(It->Value.Orig); if (L->bCastVolumetricShadow != It->Value.bShadow) L->SetCastVolumetricShadow(It->Value.bShadow); }
		It.RemoveCurrent();
	}
	if (!bPocketsSaid && Want.Num())
	{
		bPocketsSaid = true;
		UE_LOG(LogS47Atmos, Display, TEXT("S47: fog pockets on: %d of %d drawn, %d lamps raised"), PocketsShown(), Pockets.Num(), Want.Num());
	}
}

double S47Atmos::HorrorPocketK(bool bOn, double Night, double Outdoors, bool bHorrorRoom, int32 FogTier, bool bAllowed)
{
	if (!bOn || !bHorrorRoom || FogTier <= 0 || !bAllowed) return 0;
	const double N = FMath::Clamp(FMath::IsFinite(Night) ? Night : 0.0, 0.0, 1.0), O = FMath::Clamp(FMath::IsFinite(Outdoors) ? Outdoors : 1.0, 0.0, 1.0);
	return N * (1 - O);
}

void S47Atmos::StepHorrorPocket(UWorld* World, double Night, double Outdoors, bool bHorrorRoom, const FVector& EyeUE, int32 FogTier, bool bAllowed, double Dt)
{
	using namespace S47AtmosLocal;
	const bool bOn = CvHorrorPockets.GetValueOnGameThread() != 0;
	ULocalFogVolumeComponent* F = HorrorFog.Get();
	if (F && F->GetWorld() != World) { F = nullptr; HorrorFog.Reset(); HorrorK = 0.f; }
	if (!bOn)
	{
		// the switch 0: none at once, nothing made
		HorrorK = 0.f;
		if (F && F->IsVisible()) F->SetVisibility(false);
		return;
	}
	const float Want = float(HorrorPocketK(bOn, Night, Outdoors, bHorrorRoom, FogTier, bAllowed));
	// in and out over about a second and a half (no pop at the door)
	HorrorK = !FMath::IsFinite(Dt) || Dt > .5 ? Want : HorrorK + (Want - HorrorK) * float(1 - FMath::Exp(-FMath::Max(0.0, Dt) / 1.5));
	if (HorrorK <= .005f) { HorrorK = Want <= 0.f ? 0.f : HorrorK; if (F && F->IsVisible()) F->SetVisibility(false); return; }
	if (!F)
	{
		AActor* Owner = nullptr;
		if (World) if (TActorIterator<AS47Web> It(World); It) Owner = *It;
		if (!Owner) return;
		F = NewObject<ULocalFogVolumeComponent>(Owner, MakeUniqueObjectName(Owner, ULocalFogVolumeComponent::StaticClass(), FName(TEXT("S47HorrorPocket"))));
		F->SetupAttachment(Owner->GetRootComponent());
		F->RegisterComponent();
		// (as the night's pockets: no glow of its own, lit only by the lamps and the flashlight through the volumetric fog)
		F->SetFogEmissive(FLinearColor::Black);
		F->SetFogAlbedo(FLinearColor(.70f, .70f, .72f));
		F->SetHeightFogOffset(0.f);
		HorrorFog = F;
	}
	// centred on the floor under the eye (the height mode thins it upward to its top under the ceiling; a sphere, scaled alike: FOG4)
	F->SetWorldLocation(EyeUE - FVector(0, 0, HorrorFootM * 100.f));
	const float Size = FMath::Max(HorrorRadiusM, HorrorTopM);
	F->SetWorldScale3D(FVector(Size / 5.f));
	F->SetHeightFogFalloff(FMath::Max(1.f, CvPocketFalloff.GetValueOnGameThread()) * Size / HorrorTopM);
	F->SetFogPhaseG(FMath::Clamp(CvHorrorPhase.GetValueOnGameThread(), -.9f, .9f));
	const float Ht = HorrorK * FMath::Clamp(CvHorrorDensity.GetValueOnGameThread(), 0.f, 1.f) * PocketMaskGain(), Rd = PocketRadialMask(HorrorK * .25f * FMath::Max(0.f, CvPocketRadial.GetValueOnGameThread()), TEXT("horror pocket"));
	if (!FMath::IsNearlyEqual(F->HeightFogExtinction, Ht, .0005f)) F->SetHeightFogExtinction(Ht);
	if (!FMath::IsNearlyEqual(F->RadialFogExtinction, Rd, .0005f)) F->SetRadialFogExtinction(Rd);
	if (!F->IsVisible()) F->SetVisibility(true);
	if (!bHorrorSaid)
	{
		bHorrorSaid = true;
		UE_LOG(LogS47Atmos, Display, TEXT("S47: horror pocket on (density %.3f, %.0f m round, top %.1f m): measure 'stat gpu' LocalFogVolume and VolumetricFog here against s47.look.HorrorPockets 0"),
			Ht, HorrorRadiusM, HorrorTopM);
	}
}

float S47Atmos::HorrorPocketNow()
{
	return S47AtmosLocal::HorrorK;
}

bool S47Atmos::HorrorPocketSelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s atmos: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bCond; };
	Check(HorrorPocketK(true, 1, 0, true, 1, true) == 1, TEXT("horror pocket: inside a horror place at night, full (LIGHT-EYE)"));
	Check(HorrorPocketK(true, 1, 1, true, 1, true) == 0 && HorrorPocketK(true, 1, 1, false, 2, true) == 0, TEXT("horror pocket: never outdoors (the town's streets) (LIGHT-EYE)"));
	Check(HorrorPocketK(true, 0, 0, true, 1, true) == 0, TEXT("horror pocket: not by day (LIGHT-EYE)"));
	Check(HorrorPocketK(true, 1, 0, false, 1, true) == 0, TEXT("horror pocket: not in an ordinary room (LIGHT-EYE)"));
	Check(HorrorPocketK(true, 1, 0, true, 0, true) == 0 && HorrorPocketK(true, 1, 0, true, 1, false) == 0, TEXT("horror pocket: not with Fog Off nor in the finale (LIGHT-EYE)"));
	Check(HorrorPocketK(false, 1, 0, true, 2, true) == 0, TEXT("horror pocket: s47.look.HorrorPockets 0, none (LIGHT-EYE)"));
	return bOk;
}

namespace S47AtmosLocal
{
	// The ground at XY: the first hit of a ray down from well over the eye (a roof or a tree counts: the lowest of many is what is used).
	FCollisionQueryParams GroundTraceParams(UWorld* World, FName TraceTag)
	{
		FCollisionQueryParams Q(TraceTag, false);
		if (CvGroundSmooth.GetValueOnGameThread() == 0) return Q;
		GroundIgnoreRoots.RemoveAll([](const TWeakObjectPtr<USceneComponent>& Root) { return !Root.IsValid(); });
		for (const TWeakObjectPtr<USceneComponent>& Weak : GroundIgnoreRoots)
		{
			USceneComponent* Root = Weak.Get();
			if (!Root || Root->GetWorld() != World) continue;
			TArray<USceneComponent*> Children;
			Root->GetChildrenComponents(true, Children);
			Children.Add(Root);
			for (USceneComponent* Child : Children)
				if (const UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Child))
					if (Primitive->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Ignore && Primitive->IsQueryCollisionEnabled())
						Q.AddIgnoredComponent(Primitive);
		}
		return Q;
	}

	bool GroundZ(UWorld* World, const FVector2D& XY, double FromZ, double& OutZ, const FCollisionQueryParams& Q)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, FVector(XY, FromZ + 4000.0), FVector(XY, FromZ - 8000.0), ECC_Visibility, Q)) return false;
		OutZ = Hit.ImpactPoint.Z;
		return true;
	}
	// The lowest ground within Radius (cm) of XY: the middle and rings at a quarter, half, three quarters and all of it, Dirs rays each.
	// FOG-MORE3: the floor is a low percentile of the hits, not their minimum. One ray through a gap in the ground's collision (or onto
	// something under it) used to set the whole blanket's floor metres to tens of metres under the land, and the fog over the land, which
	// falls off as exp(-height over the floor / Depth), was then nothing (d257: no fog at 1 per metre). Out: the percentile, the lowest
	// hit and how many rays hit of how many were cast.
	struct FFloorSample { double Floor = 0, Low = 0; int32 Hits = 0, Rays = 0; };
	bool LowestWithin(UWorld* World, const FVector2D& XY, double FromZ, double Radius, int32 Dirs, double& OutZ, const FCollisionQueryParams& Q, FFloorSample* Out = nullptr)
	{
		TArray<double, TInlineAllocator<64>> Zs; int32 Rays = 0;
		auto Take = [&](const FVector2D& P) { double Z; ++Rays; if (GroundZ(World, P, FromZ, Z, Q)) Zs.Add(Z); };
		Take(XY);
		for (int32 Ring = 1; Ring <= 4; ++Ring)
			for (int32 D = 0; D < Dirs; ++D)
			{
				const double A = (D + .5 * (Ring & 1)) * UE_TWO_PI / Dirs;
				Take(XY + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Radius * Ring / 4.0);
			}
		if (Zs.IsEmpty()) { if (Out) { Out->Hits = 0; Out->Rays = Rays; } return false; }
		Zs.Sort();
		OutZ = Zs[FMath::Min(Zs.Num() - 1, Zs.Num() / 5)]; // (the 20th percentile: a hollow is still low, a lone ray through the floor is not)
		if (Out) { Out->Floor = OutZ; Out->Low = Zs[0]; Out->Hits = Zs.Num(); Out->Rays = Rays; }
		return true;
	}
	// The ground straight under the eye: the first hit going down from the eye (not from over it: a roof or a canopy is not the ground).
	bool GroundUnderEye(UWorld* World, const FVector& EyeUE, double& OutZ, const FCollisionQueryParams& Q)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, EyeUE, EyeUE - FVector(0, 0, 2500.0), ECC_Visibility, Q)) return false;
		OutZ = Hit.ImpactPoint.Z;
		return true;
	}
	// A hollow pool's spot is kept out of the buildings: nothing over it within 30 m (a roof, a canopy) and no wall within 15 m at 2.5 m
	// over its floor (eight rays; an arroyo's banks are lower than that). There is no building-box test this side of the game (the
	// indoor tests need US47Main), so this is the ray's word for it.
	bool ClearOfBuildings(UWorld* World, const FVector& Floor)
	{
		static const FName TraceTag(TEXT("S47GroundFogClear"));
		FCollisionQueryParams Q(TraceTag, false);
		FHitResult Hit;
		const FVector Up = Floor + FVector(0, 0, 250.0);
		if (World->LineTraceSingleByChannel(Hit, Floor + FVector(0, 0, 50.0), Floor + FVector(0, 0, 3000.0), ECC_Visibility, Q)) return false;
		for (int32 D = 0; D < 8; ++D)
		{
			const double A = D * UE_TWO_PI / 8;
			if (World->LineTraceSingleByChannel(Hit, Up, Up + FVector(FMath::Cos(A), FMath::Sin(A), 0.0) * 1500.0, ECC_Visibility, Q)) return false;
		}
		return true;
	}
	ULocalFogVolumeComponent* GroundFogVolume(UWorld* World, FGroundFog& G)
	{
		if (ULocalFogVolumeComponent* F = G.Fog.Get()) return F;
		AActor* Owner = GroundOwner.Get();
		if (Owner && Owner->GetWorld() != World) Owner = nullptr;
		if (!Owner)
		{
			const double Now = World->GetTimeSeconds();
			if (Now - GroundOwnerTried < 2.0 && Now >= GroundOwnerTried) return nullptr;
			GroundOwnerTried = Now;
			if (TActorIterator<AS47Web> It(World); It) Owner = *It;
			GroundOwner = Owner;
			if (!Owner) return nullptr;
		}
		ULocalFogVolumeComponent* F = NewObject<ULocalFogVolumeComponent>(Owner, MakeUniqueObjectName(Owner, ULocalFogVolumeComponent::StaticClass(), FName(G.bPlayer ? TEXT("S47GroundFog") : TEXT("S47GroundFogHollow"))));
		F->SetupAttachment(Owner->GetRootComponent());
		F->RegisterComponent();
		// (as the pockets: no glow of its own, lit by the moon, the lamps, the flashlight and the headlights through the volumetric fog)
		F->SetFogEmissive(FLinearColor::Black);
		F->SetFogAlbedo(FLinearColor(.70f, .71f, .75f));
		F->SetHeightFogOffset(0.f);
		F->SetRadialFogExtinction(0.f);
		F->SetHeightFogExtinction(0.f);
		G.Fog = F;
		return F;
	}
}

namespace S47AtmosLocal
{
	void SayMask(const TCHAR* Kind, const TCHAR* What, float Value)
	{
		static TSet<FString> Said;
		const FString Key = FString(Kind) + What;
		if (Said.Contains(Key)) return;
		Said.Add(Key);
		UE_LOG(LogS47Atmos, Display, TEXT("S47: fog mask %s: %s %.2f (s47.fog.PocketMask 1; the engine multiplies the radial and height coverages)"), Kind, What, Value);
	}
}

bool S47Atmos::PocketMaskOn(bool bHero)
{
	using namespace S47AtmosLocal;
	return CvPocketMask.GetValueOnGameThread() != 0 && (!bHero || CvPocketMaskHero.GetValueOnGameThread() != 0);
}

float S47Atmos::PocketMaskGain(bool bHero)
{
	using namespace S47AtmosLocal;
	return PocketMaskOn(bHero) ? FMath::Clamp(CvPocketMaskGain.GetValueOnGameThread(), 0.f, 4.f) : 1.f;
}

float S47Atmos::PocketRadialMask(float Old, const TCHAR* Kind, bool bHero)
{
	using namespace S47AtmosLocal;
	if (!PocketMaskOn(bHero)) return Old;
	const float R = FMath::Max(Old, FMath::Clamp(CvPocketMaskRadial.GetValueOnGameThread(), 0.f, 50.f));
	SayMask(Kind, TEXT("radial"), R);
	return R;
}

void S47Atmos::PocketHeightMask(float OldExt, float OldFalloff, float& OutExt, float& OutFalloff, const TCHAR* Kind, bool bHero)
{
	using namespace S47AtmosLocal;
	if (!PocketMaskOn(bHero)) { OutExt = OldExt; OutFalloff = OldFalloff; return; }
	OutExt = FMath::Max(OldExt, FMath::Clamp(CvPocketMaskHeight.GetValueOnGameThread(), 0.f, 50.f));
	OutFalloff = 1.f; // (the engine's least: about 1 % thinner over the sphere's radius)
	SayMask(Kind, TEXT("height"), OutExt);
}

void S47Atmos::StepGroundNight(UWorld* World, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed, const FString& Area)
{
	using namespace S47AtmosLocal;
	if (!World) return;
	if (GroundWorld.Get() != World)
	{
		// (a new world: the old volumes went with it)
		GroundFogs.Reset(); GroundWorld = World; GroundSampledAt = GroundHollowsAt = -100; GroundLast = -1; bGroundFloor = false; GroundK = 0.f;
		bGroundLastView = false;
	}
	const bool bOn = CvGroundNight.GetValueOnGameThread() != 0;
	// the same night as the pockets (in as the dusk deepens, whole by full dark, out before the dawn), outside only, Fog Standard/High only
	const float Night = 1.f - float(Smooth(.05, .45, FMath::Clamp(double(Daylight), 0.0, 1.0)));
	const float Want = bOn && bAllowed && FogTier > 0 ? Night * float(FMath::Clamp(GState.Outdoors, 0.0, 1.0)) : 0.f;
	if (Want <= .001f && GroundK <= .001f)
	{
		GroundK = 0.f;
		bGroundLastView = false;
		for (FGroundFog& G : GroundFogs) { G.K = 0.f; if (ULocalFogVolumeComponent* F = G.Fog.Get(); F && F->IsVisible()) F->SetVisibility(false); }
		HoldGroundStart(false);
		return;
	}
	const double Now = World->GetTimeSeconds();
	const bool bSmooth = CvGroundSmooth.GetValueOnGameThread() != 0;
	const double EyeStep = bGroundLastView ? FVector::Dist(EyeUE, GroundLastEye) : 0.0;
	const bool bNewView = !bGroundLastView || GroundLastArea != Area || Now < GroundLast;
	GroundLastEye = EyeUE;
	GroundLastArea = Area;
	bGroundLastView = true;
	const bool bResampleNow = bSmooth && (bNewView || EyeStep > 5000.0);
	const double Dt = GroundLast < 0 || Now < GroundLast ? 1.0 : FMath::Min(Now - GroundLast, 1.0);
	GroundLast = Now;
	// (the switch to 0, or Fog Off: out at once; the night's own fade is already slow). Going in at a door (Outdoors falling) it goes in
	// about a second, so the blanket is not seen standing in the room; it comes back over a second and a half outside.
	GroundK = !bOn || FogTier <= 0 ? 0.f : GroundK + (Want - GroundK) * float(1.0 - FMath::Exp(-Dt / (Want < GroundK ? .3 : 1.5)));
	const double Radius = FMath::Clamp(CvGroundRadius.GetValueOnGameThread(), 15.f, 200.f) * 100.0;
	if (GroundFogs.IsEmpty()) { FGroundFog P; P.bPlayer = true; GroundFogs.Add(P); }
	FGroundFog& Blanket = GroundFogs[0];
	Blanket.R = float(Radius / 100.0);
	// Keep the low terrain percentile within 4 m below to 30 cm above the ground under the eye.
	// In normal driving the floor eases toward the sample. Area changes and teleports resample immediately.
	static FFloorSample LastSample; static double LastEyeGround = 0; static bool bLastEyeGround = false;
	const double SampleAge = Now - GroundSampledAt;
	if (bResampleNow || (bSmooth ? SampleAge >= .25 : SampleAge > 1.0) || SampleAge < 0.0)
	{
		GroundSampledAt = Now;
		static const FName FloorTraceTag(TEXT("S47GroundFog"));
		const FCollisionQueryParams Q = GroundTraceParams(World, FloorTraceTag);
		double Low = 0, Feet = 0;
		const bool bFeet = GroundUnderEye(World, EyeUE, Feet, Q);
		bLastEyeGround = bFeet; LastEyeGround = bFeet ? Feet : 0.0;
		if (LowestWithin(World, FVector2D(EyeUE), EyeUE.Z, Radius, 12, Low, Q, &LastSample) || bFeet)
		{
			double FloorWant = LastSample.Hits > 0 ? Low : Feet;
			if (bFeet) FloorWant = FMath::Clamp(FloorWant, Feet - 400.0, Feet + 30.0);
			GroundFloorWant = FloorWant;
			if (!bGroundFloor || (!bSmooth && FMath::Abs(FloorWant - GroundFloor) > 300.0))
			{
				GroundFloor = FloorWant;
				bGroundFloor = true;
			}
		}
		else if (bResampleNow)
		{
			bGroundFloor = false;
			if (ULocalFogVolumeComponent* F = Blanket.Fog.Get(); F && F->IsVisible()) F->SetVisibility(false);
		}
	}
	if (!bGroundFloor)
	{
		HoldGroundStart(false);
		return;
	}
	if (bSmooth)
	{
		bool bSnapped = false;
		GroundFloor = GroundFloorStep(GroundFloor, GroundFloorWant, Dt, EyeStep, bNewView, bSnapped);
	}
	else GroundFloor += (GroundFloorWant - GroundFloor) * (1.0 - FMath::Exp(-Dt / (GroundFloorWant < GroundFloor ? .5 : 2.0)));
	Blanket.Centre = FVector(EyeUE.X, EyeUE.Y, GroundFloor);
	// the hollows: every 3 s, two rings (85 and 140 m, 16 rays each); a point lower than its ring neighbours and at least a metre under
	// the blanket's floor is a hollow; the lowest new ones fill the free pools (a pool kept while it is within 170 m and still low)
	const int32 MaxHollows = FMath::Clamp(CvGroundHollows.GetValueOnGameThread(), 0, 4);
	if (Now - GroundHollowsAt > 3.0 || Now < GroundHollowsAt)
	{
		GroundHollowsAt = Now;
		for (int32 I = 1; I < GroundFogs.Num(); ++I)
			GroundFogs[I].Want = MaxHollows > 0 && FVector::Dist2D(GroundFogs[I].Centre, EyeUE) < 17000.0 && GroundFogs[I].Centre.Z < GroundFloor - 50.0 ? 1.f : 0.f;
		int32 Kept = 0; for (int32 I = 1; I < GroundFogs.Num(); ++I) Kept += GroundFogs[I].Want > 0.f ? 1 : 0;
		if (Kept < MaxHollows)
		{
			constexpr int32 Dirs = 16;
			const double Rings[2] = { 8500.0, 14000.0 };
			static const FName HollowTraceTag(TEXT("S47GroundFogHollows"));
			const FCollisionQueryParams Q = GroundTraceParams(World, HollowTraceTag);
			TArray<TPair<double, FVector>> Found; // depth under the floor, the place
			for (const double Ring : Rings)
			{
				double Z[Dirs]; bool bHit[Dirs];
				for (int32 D = 0; D < Dirs; ++D)
				{
					const double A = D * UE_TWO_PI / Dirs;
					bHit[D] = GroundZ(World, FVector2D(EyeUE) + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Ring, EyeUE.Z, Z[D], Q);
				}
				for (int32 D = 0; D < Dirs; ++D)
				{
					const int32 L = (D + Dirs - 1) % Dirs, Rt = (D + 1) % Dirs;
					if (!bHit[D] || Z[D] > GroundFloor - 100.0) continue;
					if ((bHit[L] && Z[L] < Z[D]) || (bHit[Rt] && Z[Rt] < Z[D])) continue;
					const double A = D * UE_TWO_PI / Dirs;
					Found.Emplace(GroundFloor - Z[D], FVector(FVector2D(EyeUE) + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Ring, Z[D]));
				}
			}
			Found.Sort([](const TPair<double, FVector>& A, const TPair<double, FVector>& B) { return A.Key > B.Key; });
			for (const TPair<double, FVector>& C : Found)
			{
				if (Kept >= MaxHollows) break;
				bool bNear = false;
				for (int32 I = 1; I < GroundFogs.Num(); ++I) bNear |= GroundFogs[I].Want > 0.f && FVector::Dist2D(GroundFogs[I].Centre, C.Value) < 4500.0;
				if (bNear) continue;
				// its floor: the lowest ground within its 30 m (33 rays), so nothing much under it is missed
				FVector Spot = C.Value; double Low;
				if (Spot.Z < (bLastEyeGround ? LastEyeGround : GroundFloor) - 1500.0) continue; // (FOG-MORE3: no "hollow" 15 m under the feet: a ray through the land)
				if (LowestWithin(World, FVector2D(Spot), Spot.Z, 3000.0, 8, Low, Q)) Spot.Z = FMath::Clamp(Low, Spot.Z - 300.0, Spot.Z);
				if (!ClearOfBuildings(World, Spot)) continue;
				// a pool faded out is used again before a new one is made
				FGroundFog* Slot = nullptr;
				for (int32 I = 1; I < GroundFogs.Num() && !Slot; ++I) if (GroundFogs[I].Want <= 0.f && GroundFogs[I].K <= .005f) Slot = &GroundFogs[I];
				if (!Slot) { Slot = &GroundFogs.AddDefaulted_GetRef(); }
				Slot->Centre = Spot; Slot->R = 30.f; Slot->Want = 1.f; Slot->K = 0.f; Slot->bPlayer = false;
				++Kept;
				if (GroundHollowSaid < 12)
				{
					++GroundHollowSaid;
					const FVector T = S47Three::ToThree(Spot);
					UE_LOG(LogS47Atmos, Display, TEXT("S47: ground fog pool in a hollow at (%.1f, %.1f, %.1f) three, %.1f m under the blanket's floor, %.0f m from the eye"),
						T.X, T.Y, T.Z, (GroundFloor - Spot.Z) / 100.0, FVector::Dist2D(Spot, EyeUE) / 100.0);
				}
			}
		}
	}
	// every volume: eased in and out (4 s), the strength the night's, a sphere scaled alike (FOG4), its height falloff from its radius
	const float Density = FMath::Clamp(CvGroundDensity.GetValueOnGameThread(), 0.f, .5f);
	const float Depth = FMath::Clamp(CvGroundDepth.GetValueOnGameThread(), .3f, 5.f);
	const float HollowGain = FMath::Clamp(CvGroundHollowGain.GetValueOnGameThread(), 0.f, 4.f);
	const float Phase = FMath::Clamp(CvGroundPhase.GetValueOnGameThread(), 0.f, .95f); // (Unreal keeps g in 0 to .999)
	const float Glow = FMath::Clamp(CvGroundGlow.GetValueOnGameThread(), 0.f, 8.f);
	// FOG-TUNE: thinner round strong lamps near the eye (looked at once a second, eased over about a second and a half)
	if (Now - GroundLampAt > 1.0 || Now < GroundLampAt)
	{
		GroundLampAt = Now;
		FString Nearest;
		GroundLampWant = GroundLampShare(World, EyeUE, &Nearest);
		if (!bGroundLampSaid && GroundLampWant < .9f)
		{
			bGroundLampSaid = true;
			UE_LOG(LogS47Atmos, Display, TEXT("S47: ground fog thins near a lamp: %.2f of its density (nearest strong lamp %s; s47.fog.GroundNight.LampFade)"), GroundLampWant, *Nearest);
		}
	}
	GroundLampMul += (GroundLampWant - GroundLampMul) * float(1.0 - FMath::Exp(-Dt / 1.5));
	HoldGroundStart(GroundK > .05f);
	for (int32 I = 0; I < GroundFogs.Num(); ++I)
	{
		FGroundFog& G = GroundFogs[I];
		G.K = G.bPlayer ? 1.f : G.K + (G.Want - G.K) * float(1.0 - FMath::Exp(-Dt / 4.0));
		const float Ht = GroundK * G.K * Density * (G.bPlayer ? GroundLampMul : HollowGain);
		ULocalFogVolumeComponent* F = G.Fog.Get();
		if (Ht <= .0002f) { if (F && F->IsVisible()) F->SetVisibility(false); continue; }
		if (!F) F = GroundFogVolume(World, G);
		if (!F) continue;
		// Follow camera motion continuously. Fixed hollows and the legacy path retain their update thresholds.
		const FVector At = F->GetComponentLocation();
		const bool bMove = bSmooth && G.bPlayer ? !At.Equals(G.Centre, .01)
			: FVector::Dist2D(At, G.Centre) > 200.0 || FMath::Abs(At.Z - G.Centre.Z) > 5.0;
		if (bMove) F->SetWorldLocation(G.Centre);
		const float Scale = G.R / 5.f;
		if (!FMath::IsNearlyEqual(float(F->GetComponentScale().X), Scale, .01f)) F->SetWorldScale3D(FVector(Scale));
		// Unreal's falloff is per unit-sphere radius in hundredths: a third left Depth metres up is 100 * R / Depth
		const float Falloff = FMath::Clamp(100.f * G.R / Depth, 1.f, 20000.f);
		if (!FMath::IsNearlyEqual(F->HeightFogFalloff, Falloff, 1.f)) F->SetHeightFogFalloff(Falloff);
		if (!FMath::IsNearlyEqual(F->FogPhaseG, Phase, .005f)) F->SetFogPhaseG(Phase);
		if (!FMath::IsNearlyEqual(F->HeightFogExtinction, Ht, .0002f)) F->SetHeightFogExtinction(Ht);
		// (FOG-MORE4: the mask; without it the engine draws nothing, see CvGroundRadial)
		const float Rd = FMath::Clamp(CvGroundRadial.GetValueOnGameThread(), 0.f, 50.f); // (its own switch, s47.fog.GroundNight.Radial)
		if (!FMath::IsNearlyEqual(F->RadialFogExtinction, Rd, .001f)) F->SetRadialFogExtinction(Rd);
		// (the glow is a radiance, the fog's own when thick: it follows the fade, not the density)
		const FLinearColor Em = FLinearColor(.006f, .007f, .010f) * (Glow * GroundK * G.K);
		if (!F->FogEmissive.Equals(Em, .0003f)) F->SetFogEmissive(Em);
		if (!F->IsVisible()) F->SetVisibility(true);
	}
	{
		// FOG-MORE3: what is drawn, every 15 s while it is out (at most 40 lines): the eye, the ground under it, the floor and its samples,
		// and the blanket's volume as the renderer gets it, so a picture without fog can be read against the numbers
		static double DiagAt = -100; static int32 DiagN = 0;
		if (GroundK > .05f && DiagN < 40 && (Now - DiagAt > 15.0 || Now < DiagAt))
		{
			DiagAt = Now; ++DiagN;
			const ULocalFogVolumeComponent* F = GroundFogs.Num() ? GroundFogs[0].Fog.Get() : nullptr;
			static IConsoleVariable* StartCv = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance"));
			UE_LOG(LogS47Atmos, Display, TEXT("S47: ground fog now: K %.2f, eye z %.1f m, ground under the eye %s, floor %.2f m under the eye (wants %.2f), samples %d of %d hit, lowest %.1f m under the eye; blanket %s visible %d at z %.1f m, scale %.1f, height extinction %.3f, radial %.2f, falloff %.0f, emissive %.4f; start distance %.0f cm; %d volumes"),
				GroundK, EyeUE.Z / 100.0, bLastEyeGround ? *FString::Printf(TEXT("%.2f m under"), (EyeUE.Z - LastEyeGround) / 100.0) : TEXT("not hit"),
				(EyeUE.Z - GroundFloor) / 100.0, (EyeUE.Z - GroundFloorWant) / 100.0, LastSample.Hits, LastSample.Rays, (EyeUE.Z - LastSample.Low) / 100.0,
				F ? TEXT("made") : TEXT("missing"), F ? int32(F->IsVisible()) : -1, F ? F->GetComponentLocation().Z / 100.0 : 0.0, F ? F->GetComponentScale().X : 0.0,
				F ? F->HeightFogExtinction : 0.f, F ? F->RadialFogExtinction : 0.f, F ? F->HeightFogFalloff : 0.f, F ? F->FogEmissive.B : 0.f, StartCv ? StartCv->GetFloat() : -1.f, GroundFogs.Num());
		}
	}
	if (!bGroundSaid && GroundK > .5f)
	{
		bGroundSaid = true;
		int32 Shown = 0; GroundNightNow(&Shown);
		static IConsoleVariable* StartCv = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance"));
		static IConsoleVariable* VolCv = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"));
		UE_LOG(LogS47Atmos, Display, TEXT("S47: ground fog on: density %.3f per metre at the floor, a third left %.1f m up, glow %.2f, blanket %.0f m round with its floor %.1f m under the eye, %d volumes (hollow pools up to %d), r.LocalFogVolume.GlobalStartDistance %.0f, r.VolumetricFog %d: measure 'stat gpu' LocalFogVolume and VolumetricFog against s47.fog.GroundNight 0"),
			Density, Depth, Glow, Radius / 100.0, (EyeUE.Z - GroundFloor) / 100.0, Shown, MaxHollows, StartCv ? StartCv->GetFloat() : -1.f, VolCv ? VolCv->GetInt() : -1);
	}
}

float S47Atmos::GroundLampTame(float Lifted, float Base)
{
	using namespace S47AtmosLocal;
	if (CvGroundLampTame.GetValueOnGameThread() == 0 || Lifted <= Base) return Lifted;
	return FMath::Lerp(Lifted, Base, FMath::Clamp(GroundK, 0.f, 1.f));
}

float S47Atmos::GroundGasLiftMul(float Mul)
{
	using namespace S47AtmosLocal;
	if (CvGroundGasTame.GetValueOnGameThread() == 0) return Mul;
	const float Fog = FMath::Min(Mul, FMath::Max(1.f, CvGroundGasLiftMul.GetValueOnGameThread()));
	return FMath::Lerp(Mul, Fog, FMath::Clamp(GroundK, 0.f, 1.f));
}

float S47Atmos::GroundNightNow(int32* OutShown)
{
	using namespace S47AtmosLocal;
	if (OutShown)
	{
		int32 N = 0;
		for (const FGroundFog& G : GroundFogs) if (const ULocalFogVolumeComponent* F = G.Fog.Get(); F && F->IsVisible()) ++N;
		*OutShown = N;
	}
	return GroundK;
}

void S47Atmos::ResetVolumes()
{
	using namespace S47AtmosLocal;
	for (FPocket& Pocket : Pockets)
	{
		if (ULocalFogVolumeComponent* Fog = Pocket.Fog.Get(); IsValid(Fog))
		{
			Fog->DestroyComponent();
		}
	}
	for (const TPair<TWeakObjectPtr<ULightComponent>, FTaken>& Pair : Taken)
	{
		if (ULightComponent* Light = Pair.Key.Get(); IsValid(Light))
		{
			Light->SetVolumetricScatteringIntensity(Pair.Value.Orig);
			if (Light->bCastVolumetricShadow != Pair.Value.bShadow)
			{
				Light->SetCastVolumetricShadow(Pair.Value.bShadow);
			}
		}
	}
	Pockets.Reset();
	Taken.Reset();
	PocketWorld.Reset();
	PocketsAt = -100;

	for (FGroundFog& GroundEntry : GroundFogs)
	{
		if (ULocalFogVolumeComponent* Fog = GroundEntry.Fog.Get(); IsValid(Fog))
		{
			Fog->DestroyComponent();
		}
	}
	GroundFogs.Reset();
	GroundWorld.Reset();
	GroundSampledAt = GroundHollowsAt = -100;
	GroundLast = -1;
	bGroundFloor = false;
	GroundK = 0.f;
	bGroundLastView = false;
	HoldGroundStart(false);
}

void S47Atmos::LogLights(UWorld* World, const FVector& EyeUE, float RadiusM, const FString& Label)
{
	using namespace S47AtmosLocal;
	if (!World) return;
	int32 N = 0;
	for (TObjectIterator<ULocalLightComponent> It; It; ++It)
	{
		ULocalLightComponent* L = *It;
		if (L->GetWorld() != World || L->IsTemplate() || !L->IsVisible() || L->Intensity <= 0.f) continue;
		const double D = FVector::Dist(L->GetComponentLocation(), EyeUE) / 100.0;
		if (D > RadiusM) continue;
		const float* Was = Saved.Find(L);
		UE_LOG(LogS47Atmos, Display, TEXT("S47: light %s: %s%s (%s, owner %s) %.0f m, intensity %.1f, scatter %.2f%s, shadow %d volshadow %d%s"),
			*Label, *L->GetName(), L->ComponentTags.Num() ? *(TEXT(" [") + L->ComponentTags[0].ToString() + TEXT("]")) : TEXT(""), *L->GetClass()->GetName(), L->GetOwner() ? *L->GetOwner()->GetName() : TEXT("-"), D, L->Intensity,
			L->VolumetricScatteringIntensity, Was ? *FString::Printf(TEXT(" (was %.2f)"), *Was) : TEXT(""), L->CastShadows ? 1 : 0, L->bCastVolumetricShadow ? 1 : 0,
			L->ComponentHasTag(S47Atmos::BeamTag) ? TEXT(" BEAM") : TEXT(""));
		++N;
	}
	UE_LOG(LogS47Atmos, Display, TEXT("S47: lights %s: %d lit within %.0f m (beam pass: %d saved, %d set again by their owners)"), *Label, N, RadiusM, Saved.Num(), Fights);
}

void S47Atmos::StepHeatHaze(AS47Web* W, float Daylight)
{
	using namespace S47AtmosLocal;
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	// LIGHT-EYE-20261203: the eyes' adaptation, the night's grain and the horror places' air ride on this per-frame call (S47NightLook.h)
	S47NightLook::Step(W, Daylight);
	const float Force = CvHeatForce.GetValueOnGameThread();
	const double Heat = Force >= 0.f ? FMath::Clamp(double(Force), 0.0, 1.0) : GState.Heat;
	// by day, out in the open: none at night or in the morning (HeatAt's hours), none under a roof, none in the finale's sky
	// FOG-MORE-20261204 (s47.fog.HeatHaze): never with Fog Off (the Low preset); Standard and High keep it (one full-screen pass)
	const bool bTierOff = CvHeatTiers.GetValueOnGameThread() != 0 && W->GetGraphicsSettings().Fog <= 0;
	const float K = W->Area() == TEXT("roswell") || bTierOff ? 0.f : FMath::Max(0.f, CvHeat.GetValueOnGameThread()) * float(Heat) * float(Smooth(.6, .95, double(Daylight))) * float(FMath::Clamp(GState.Outdoors, 0.0, 1.0));
	HeatNow = K;
	APostProcessVolume* V = HeatVolume.Get();
	if (V && V->GetWorld() != World) V = nullptr;
	if (K <= .002f)
	{
		if (V && V->bEnabled) { V->Settings.WeightedBlendables.Array.Reset(); V->bEnabled = false; }
		return;
	}
	UMaterialInterface* Mat = HeatMid.IsValid() ? nullptr : LoadObject<UMaterialInterface>(nullptr, HeatMaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!HeatMid.IsValid() && !Mat)
	{
		if (!bHeatMissingSaid) { bHeatMissingSaid = true; UE_LOG(LogS47Atmos, Warning, TEXT("S47: heat haze asked for but %s is missing: nothing drawn (Tools/atmos/make_heathaze.sh)"), HeatMaterialPath); }
		return;
	}
	if (!V)
	{
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		V = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, SP);
		if (!V) return;
		V->bUnbound = true;
		V->Priority = .5f; // over the game's global volume (0), under Look86 (1) and the gas station's shop (10); it sets no field of its own
		V->BlendWeight = 1.f;
		HeatVolume = V;
		HeatMid.Reset();
	}
	UMaterialInstanceDynamic* D = HeatMid.Get();
	if (!D || D->GetOuter() != V)
	{
		if (!Mat) Mat = LoadObject<UMaterialInterface>(nullptr, HeatMaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mat) return;
		D = UMaterialInstanceDynamic::Create(Mat, V);
		HeatMid = D;
	}
	D->SetScalarParameterValue(TEXT("Strength"), K);
	D->SetScalarParameterValue(TEXT("Pixels"), FMath::Max(0.f, CvHeatPixels.GetValueOnGameThread()));
	TArray<FWeightedBlendable>& A = V->Settings.WeightedBlendables.Array;
	if (A.Num() != 1 || A[0].Object != D) { A.Reset(); A.Add(FWeightedBlendable(1.f, D)); }
	V->bEnabled = true;
	if (!bHeatOnSaid) { bHeatOnSaid = true; UE_LOG(LogS47Atmos, Display, TEXT("S47: heat haze drawn (strength %.2f, heat %.2f)"), K, Heat); }
}

bool S47Atmos::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* What, const FString& Got = FString())
	{
		Lines.Add(FString::Printf(TEXT("%s atmos: %s%s%s"), bPass ? TEXT("ok  ") : TEXT("FAIL"), What, Got.IsEmpty() ? TEXT("") : TEXT(" "), *Got));
		bOk &= bPass;
	};
	Check(FMath::IsNearlyEqual(GroundHeadMul(true, 1.f), .2f, 1.e-6f) && FMath::IsNearlyEqual(GroundHeadMul(true, .5f), .6f, 1.e-6f)
		&& GroundHeadMul(false, 1.f) == 1.f && GroundHeadMul(true, 0.f) == 1.f, TEXT("N-93 headlights: volumetric scatter fades to one fifth in full ground fog"));
	Check(GroundHeadNoPocket(true, .1f) && !GroundHeadNoPocket(true, .05f) && !GroundHeadNoPocket(false, 1.f),
		TEXT("N-93 headlights: pockets are removed only while enabled and the ground fog is present"));
	{
		bool bSnapped = false;
		Check(GroundFloorStep(0.0, 600.0, .25, 1000.0, false, bSnapped) == 18.75 && !bSnapped,
			TEXT("N-93 fog floor: a large terrain difference eases while driving"));
		Check(GroundFloorStep(100.0, 0.0, .25, 5000.0, false, bSnapped) == 81.25 && !bSnapped,
			TEXT("N-93 fog floor: the same speed limit applies downhill"));
		Check(GroundFloorStep(0.0, 600.0, .25, 5001.0, false, bSnapped) == 600.0 && bSnapped,
			TEXT("N-93 fog floor: a teleport moves directly to the new floor"));
		Check(GroundFloorStep(0.0, 600.0, .25, 0.0, true, bSnapped) == 600.0 && bSnapped,
			TEXT("N-93 fog floor: area changes move directly to the new floor"));
	}
	Check(StartFromClaims({200.f, 150.f, 10.f}) == 10.f && StartFromClaims({200.f, 150.f}) == 150.f
		&& StartFromClaims({}) == 1000.f && StartFromClaims({1200.f}) == 1000.f,
		TEXT("N-93 fog start: the nearest active claim wins and the default returns when they release"));
	// ---- the light's clock (ATMOS2): the game's own outside 18:20-19:20, monotonic, slower through the rose, faster in the blue ----
	{
		bool bMono = true, bSame = true;
		double Last = -1, Slowest = 9, Fastest = 0;
		for (int32 Sec = 0; Sec < 86400; Sec += 30)
		{
			const double L = FS47Sky::LightClock(Sec, 12);
			bMono &= L > Last;
			if (Last >= 0 && Sec > 18 * 3600 + 20 * 60 && Sec <= 19 * 3600 + 20 * 60) { Slowest = FMath::Min(Slowest, (L - Last) / 30); Fastest = FMath::Max(Fastest, (L - Last) / 30); }
			Last = L;
			if (Sec <= 18 * 3600 + 20 * 60 || Sec >= 19 * 3600 + 20 * 60) bSame &= L == Sec;
			bSame &= FS47Sky::LightClock(Sec, 0) == Sec;
		}
		Check(bMono && bSame && Slowest < .7 && Fastest < 1.9, TEXT("light clock: the game's own outside 18:20-19:20 (and with no stretch), monotonic, slower through the rose, under twice as fast after"),
			FString::Printf(TEXT("slowest %.2f fastest %.2f"), Slowest, Fastest));
		// the rose: the light's sun from +.6 to -5 degrees (light 18:21 to 18:52), 32 game minutes without the stretch
		double In = -1, Out = -1;
		for (int32 Sec = 17 * 3600; Sec < 20 * 3600; Sec += 10)
		{
			const double L = FS47Sky::LightClock(Sec, 12);
			if (In < 0 && L >= 18 * 3600 + 21 * 60) In = Sec;
			if (Out < 0 && L >= 18 * 3600 + 52 * 60) Out = Sec;
		}
		Check((Out - In) / 60 > 40, TEXT("light clock: the rose afterglow (light 18:21-18:52, 31 min before) lasts about 42 game minutes"), FString::Printf(TEXT("%.0f min"), (Out - In) / 60));
	}
	// ---- the night sky the same from 19:20, the game's dark never moved ----
	{
		FS47Sky A, B; B.DuskStretchMin = 12;
		bool bStars = true, bNight = true, bGameDark = true;
		double DarkA = -1, DarkB = -1;
		FString Where;
		for (int32 Min = 12 * 60; Min < 36 * 60; ++Min)
		{
			A.SetClock(Min * 60.0); B.SetClock(Min * 60.0);
			const bool bS = Min < 19 * 60 + 20 || Min >= 24 * 60 || A.StarDimming() == B.StarDimming(); // (the fade-in follows the light; the night is the same)
			const bool bN = Min < 19 * 60 + 20 || Min >= 24 * 60 || (A.Daylight() == B.Daylight() && A.Twilight == B.Twilight && A.SunDir == B.SunDir && A.FogColor == B.FogColor);
			bGameDark &= A.DaylightGame == B.DaylightGame && A.DaylightGame == A.Daylight();
			if (DarkA < 0 && Min > 18 * 60 && A.Daylight() < .1) DarkA = Min;
			if (DarkB < 0 && Min > 18 * 60 && B.Daylight() < .1) DarkB = Min;
			if ((!bS || !bN || !bGameDark) && Where.IsEmpty()) Where = FString::Printf(TEXT("first at %02d:%02d (stars %d night %d game dark %d)"), (Min / 60) % 24, Min % 60, bS, bN, bGameDark ? 1 : 0);
			bStars &= bS; bNight &= bN;
		}
		Check(bStars && bNight, TEXT("dusk stretch: the stars' fade-in follows the light, and from 19:20 the sky, the stars and the light are exactly as before"), Where);
		Check(bGameDark, TEXT("dusk stretch: the game's dark (DaylightGame, for the rules) is the clock's, stretch or not"), FString::Printf(TEXT("%s; the light's dark %02d:%02d, stretched %02d:%02d"), *Where, int32(DarkA) / 60, int32(DarkA) % 60, int32(DarkB) / 60, int32(DarkB) % 60));
		A.SetClock(18 * 3600 + 45 * 60); B.SetClock(18 * 3600 + 45 * 60);
		Check(B.Daylight() >= A.Daylight() && B.SunDir.Y > A.SunDir.Y, TEXT("dusk stretch: at 18:45 the light is behind (the rose still on)"));
	}
	// ---- the rose afterglow: only around sunset and after it, none by day or at night ----
	Check(S47Atmos::RoseAt(-2, 18 * 3600 + 40 * 60) > .99 && S47Atmos::RoseAt(5, 18 * 3600) == 0 && S47Atmos::RoseAt(-8, 19 * 3600) == 0 && S47Atmos::RoseAt(-2, 19 * 3600 + 20 * 60) == 0
		&& S47Atmos::RoseAt(-2, 5 * 3600) == 0, TEXT("rose afterglow: whole with the sun 2 degrees under in the evening, none in the day, the night or the morning"));
	// ---- the heat ----
	Check(S47Atmos::HeatAt(90, 15 * 3600, 0, 0, 0) == 1 && S47Atmos::HeatAt(90, 9 * 3600, 0, 0, 0) == 0 && S47Atmos::HeatAt(90, 20 * 3600, 0, 0, 0) == 0
		&& S47Atmos::HeatAt(70, 15 * 3600, 0, 0, 0) == 0 && S47Atmos::HeatAt(80, 15 * 3600, .5, 0, 0) < S47Atmos::HeatAt(80, 15 * 3600, 0, 0, 0)
		&& S47Atmos::HeatAt(90, 15 * 3600, 0, 1, 0) == 0,
		TEXT("heat: a hot afternoon only (none in the morning, at night, on a cool day or in the rain; less under cloud)"));
	if (S47AtmosLocal::CvHeatTiers.GetValueOnGameThread() != 0)
		Check(S47Atmos::HeatAt(90, 14 * 3600, 0, 0, 0) == 1 && S47Atmos::HeatAt(90, 10.9 * 3600, 0, 0, 0) == 0 && S47Atmos::HeatAt(90, 17 * 3600, 0, 0, 0) == 0
			&& S47Atmos::HeatAt(90, 12 * 3600, 0, 0, 0) > 0 && S47Atmos::HeatAt(90, 12 * 3600, 0, 0, 0) < 1,
			TEXT("heat (s47.fog.HeatHaze): from 11:00, whole 13:00-15:00, gone by 17:00 (FOG-MORE-20261204)"));
	// LIGHT-EYE-20261203: the eyes' adaptation, the night grain and the horror pockets' gating (S47NightLook, S47EyeAdapt)
	bOk &= S47NightLook::SelfTest(Lines);
	return bOk;
}
