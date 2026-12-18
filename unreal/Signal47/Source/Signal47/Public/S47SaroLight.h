#pragma once

#include "CoreMinimal.h"

class AS47Web;
class ULightComponent;
class URectLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/**
 * SARO-LIGHT-20261203 (the owner, 3 Dec: realistic light and shadow give immersion; the MAX preset triples the frame time for little
 * gain, so the lighting DESIGN at SARO gets better on the default High preset instead). Rendering only, nothing here is a game rule. It
 * makes no new light: every light it touches already stands at a fixture (a wall pack's or a cobra head's lens, a field post's head, a
 * CRT's glass, a tube, a desk lamp's shade, a control-room window pane). The global fog, the sky, the stars, the exposure and the tone
 * pass are never touched.
 *
 *  - exterior (S47ExteriorLighting, SARO's site lamps): each lamp a role. Key (the entrance canopy, the two west wall packs by the
 *    visitor door, the lab door, the lane's head Yard04): shadows as built at every shadowed tier, and with Fog on the only SARO lamps
 *    with a volumetric shadow and the only ones S47LampLift puts in the air. Path (the other yard heads, the annex and wing packs, the
 *    highway's heads): shadows on Medium/High within 60 m (the yard heads between the buildings within 30 m on Low too: cover). Other (the B12 reference lamp): shadows on Ultra only. The cones soft to
 *    their edge (the inner cone a fifth of the outer, as a refractor's or a pack's prismatic lens throws), inverse-square, a source the
 *    lens's size for a soft penumbra, contact shadows. Each lamp a slightly different brightness and colour (a hash of its name), and
 *    one failing pack (AnnexSouth) that sags and stutters in spells (never more than 2.5 dips a second; with calm flashes a slow sag;
 *    steady while a real tell drives the lamps: LampsDie, a passing craft, danger near, a power ramp).
 *    The key fixtures' lenses count as emissive light sources for Lumen; SARO's lamps bounce a little more (warm walls and ground,
 *    no ambient lift).
 *  - the dish field (AS47Web::ArrayLights, the six field posts): orange as today by default; s47.look.SaroLightMercury 1 makes them
 *    colour-corrected mercury, a green-white (not the alien light's cyan), awaiting Tom's yes (ART_BIBLE: no new main colour without it);
 *    each post a little different; shadows on Medium/High within 80 m, no volumetric shadow.
 *  - the control room: the four CRTs light the operator's desk (more lumens, their light turned
 *    down onto the desk and toward white, reach and barn doors as built: not the ceiling), the desk lamps a tighter
 *    pool with crisper shadows, the ceiling tubes' louvres longer (through S47SaroInside) (darker corners; their light as built, the walkway kept readable), and at night two of the six
 *    window panes (SaroControlWindowSky1 and 4, fitted to the windows) let in the field's and the yard's light while those lamps burn.
 *
 * s47.look.SaroLight 1 (default); 0: every one of these lights exactly as before (each value it changed is given back).
 * -S47SaroLightShots=<dir>: four fixed SARO views at 23:00 on High, each with the switch 0 then 1 (before_*.png / after_*.png), the GPU
 * milliseconds of each logged; the dish field once more with s47.look.SaroLightMercury 1 (after_dishfield_mercury.png), then the game quits. Needs an isolated developer profile (-UserDir=).
 */
struct SIGNAL47_API FS47SaroLight
{
	enum class ERole : uint8 { None, Key, Path, Other };
	/** a value as built (before this module's change), for an owner that captures its own base: FS47SaroHero */
	enum class EBuilt : uint8 { Inner, Source, Soft, Outer };

	static bool On();
	static void SetForTest(bool bEnabled);
	/** an exterior lamp's role by its component name (S47Exterior_<Name>); None for anything that is not one of SARO's site lamps */
	static ERole RoleOf(const FString& ComponentName);
	/** the same, cached per light (no string work after the first ask) */
	static ERole RoleOf(const ULightComponent* L);

	// ---- the pure rules (bOn passed in, for the self test) ----
	/** may this SARO exterior lamp cast shadows (bOld: the built rule's answer, never exceeded; Dist in metres; bWas: it casts now;
	 *  bCover: a yard head between the buildings, shadowed within 30 m on Low too: the chase and escape cover) */
	static bool ShadowRule(bool bOn, ERole Role, bool bCover, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM, bool bWas);
	/** a volumetric shadow (Old: as built) */
	static bool VolumetricRule(bool bOn, ERole Role, bool bOld, bool bStreetHead, int32 Fog);
	/** a field post's shadow (bOld: as built, never exceeded) */
	static bool ArrayShadowRule(bool bOn, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM, bool bWas);
	/** a lamp's brightness variation (1 +- vary) from its name */
	static float VaryOf(const FString& Name, float Vary);
	/** the failing lamp's level at time Now (seconds), its seed and calm flashes */
	static float FlickerAt(double Now, uint32 Seed, bool bCalm);
	/** the failing lamp's dip: 1 while any tell drives the lamps (bTell), its spells else */
	static float DipFor(bool bOn, bool bFailing, bool bFlicker, bool bTell, double Now, uint32 Seed, bool bCalm);
	/** shadowed / volumetric counts of SARO's exterior lamps and field posts at a tier, every lamp lit and near */
	struct FCounts { int32 Lamps = 0, Shadowed = 0, Volumetric = 0, Field = 0, FieldShadowed = 0, Panes = 0, PanesShadowed = 0; };
	static FCounts CountsFor(bool bOn, int32 Shadows, int32 Detail, int32 Fog);

	// ---- the hooks (each gives back exactly what it changed when the switch is 0, or when its light is no longer asked for) ----
	/** S47ExteriorLighting: a SARO lamp's brightness variation (1 for any other or with the switch 0) */
	static float LampVary(const ULightComponent* L);
	/** S47ExteriorLighting: the failing pack's dip (1 for any other, with the switch 0, and while bTell: a real event drives the lamps) */
	static float LampDip(const ULightComponent* L, double Now, bool bCalm, bool bTell);
	/** S47ExteriorLighting: the lamp's shape (cone, source, contact shadow) and its colour's small variation, after FS47SaroHero::Exterior */
	static void Exterior(USpotLightComponent* L, UStaticMeshComponent* Fixture, FLinearColor& Colour);
	/** S47ExteriorLighting: the shadow and volumetric shadow budget (bOld: the built answer) */
	static bool ExteriorShadow(const USpotLightComponent* L, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM);
	static bool ExteriorVolumetric(const USpotLightComponent* L, bool bOld, bool bStreetHead, int32 Fog);
	/** FS47SaroHero: what this module changed, as it was built (Cur when it changed nothing) */
	static float Built(const ULightComponent* L, EBuilt Which, float Cur);
	/** S47LampLift: a SARO lamp that is not a key lamp gets no lift into the air and no fog pocket */
	static bool NoAir(const ULightComponent* L);
	/** S47LampLift: no wall-lamp halo sprite for this lamp (the entrance canopy's: it hung under the roof as a ball; s47.look.SaroLightCanopy) */
	static bool NoHalo(const ULightComponent* L);
	/** S47Lighting: a SARO wall pack's and the canopy's volumetric scattering, at least s47.look.SaroLightHaze (Scatter else) */
	static float Haze(const ULightComponent* L, float Scatter);
	/** S47LampLift: a SARO wall pack's halo at its lens face (no offset down the beam), SizeM across (s47.look.SaroLightHaloLens) */
	static bool HaloAtLens(const ULightComponent* L, float& SizeM);
	/** S47LampLift: a lens halo seen as the lens is, a flat glow on its face: Across the screen (metres), Up it (thinner as the eye
	 *  drops to the lens's plane, never under a quarter of Across), Bright 0..1 (none near the lens's plane or behind it). False when
	 *  s47.look.SaroLightHaloFace is 0 (a round sprite). NB UMaterialBillboardComponent draws BaseSizeX up the screen, BaseSizeY across. */
	static bool HaloFace(const ULightComponent* L, const FVector& EyeUE, float SizeM, float& Across, float& Up, float& Bright);
	/** the same for a lens at LensUE facing NormalUE, Wide times SizeM across (S47SaroArrival's parking pack) */
	static bool HaloFaceAt(const FVector& LensUE, const FVector& NormalUE, const FVector& EyeUE, float SizeM, float Wide, float& Across, float& Up, float& Bright);
	/** S47SaroArrival: the parking pack's volumetric scattering, at least s47.look.SaroLightHaze as the other packs (Built else) */
	static float PackHaze(float Built);
	/** S47SaroArrival: metres across a SARO lens halo (s47.look.SaroLightHaloLens; 0: none) */
	static float LensHaloSize();
	/** S47ExteriorLighting: the B-12 vane's reference lamp shows its own small fixture (s47.look.SaroLightB12Fixture) */
	static bool B12Fixture();
	/** S47SaroArrival: the visitor entrance's leaf in painted steel's finish, not the export's part metal (s47.look.SaroLightDoorPaint) */
	static bool DoorPaint();
	/** S47ExteriorLighting: an authored lens's glow colour (the canopy's in the same warm-neutral as its light; Colour else) */
	static FLinearColor LensColour(const ULightComponent* L, const FLinearColor& Colour);
	/** S47Lighting: a SARO lamp's bounce, times its indirect (1 else) */
	static float Bounce(const ULightComponent* L);
	static float FieldBounce();
	/** S47Lighting: a field post's colour (mercury), its candela's variation, its shadows; Index 0..5, bRed the alarm's red event */
	static FLinearColor ArrayColour(int32 Index, const FLinearColor& Colour, bool bRed);
	static FLinearColor ArrayColourFor(bool bOn, int32 Index, const FLinearColor& Colour, bool bRed, float Mercury, float Vary);
	static float ArrayVary(int32 Index);
	static bool ArrayShadow(USpotLightComponent* L, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM);
	/** the field's and the yard's feed this frame (for the window spill; never the alarm's red) */
	static void NoteFeed(float Feed);
	/** S47ScreenLighting: a CRT's light (its shape once, its lumens times the return); Screen >= 0 the four CRTs */
	static float Crt(URectLightComponent* L, int32 Screen);
	/** S47FixtureLighting: a control-room desk lamp's shape and gain, a control tube's gain (1 else) */
	static float Fixture(URectLightComponent* L, bool bDesk, bool bControlTube);
	/** S47SaroInside: a control tube's louvre (barn door length) as SaroInside writes it when its own look leaves it as built */
	static float TubeLouvre(float Built, bool bControl);
	/** S47Lighting (end of UpdateNativeLighting): every light changed but not asked for this frame given back; dead ones pruned */
	static void Sweep();
	/** S47SaroRooms: the night spill through control-room window pane Index (0..5), lumens; its colour; its shadows */
	static float WindowSpill(int32 Index, float Daylight, bool bShown);
	static FLinearColor WindowSpillColour();
	static bool WindowShadow(int32 Index, float Daylight, int32 Detail);

	static bool SelfTest(TArray<FString>& Lines);
	/** -S47SaroLightShots=<dir> (S47Web's BeginPlay) */
	static void BeginShots(AS47Web* W);
};
