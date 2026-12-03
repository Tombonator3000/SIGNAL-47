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
 *    highway's heads): shadows on Medium/High within 60 m. Other (the B12 reference lamp): shadows on Ultra only. The cones soft to
 *    their edge (the inner cone a fifth of the outer, as a refractor's or a pack's prismatic lens throws), inverse-square, a source the
 *    lens's size for a soft penumbra, contact shadows. Each lamp a slightly different brightness and colour (a hash of its name), and
 *    one failing pack (AnnexSouth) that sags and stutters in spells (never more than 2.5 dips a second; with calm flashes a slow sag).
 *    The key fixtures' lenses count as emissive light sources for Lumen; SARO's lamps bounce a little more (warm walls and ground,
 *    no ambient lift).
 *  - the dish field (AS47Web::ArrayLights, the six field posts): orange as today by default; s47.look.SaroLightMercury 1 makes them
 *    colour-corrected mercury, a green-white (not the alien light's cyan), awaiting Tom's yes (ART_BIBLE: no new main colour without it);
 *    each post a little different; shadows on Medium/High within 80 m, no volumetric shadow.
 *  - the control room: the four CRTs light the operator's desk (more lumens, a longer reach, wider barn doors), the desk lamps a tighter
 *    pool with crisper shadows, the ceiling tubes' barn doors longer and a tenth dimmer (darker corners), and at night two of the six
 *    window panes (SaroControlWindowSky1 and 4, fitted to the windows) let in the field's and the yard's light while those lamps burn.
 *
 * s47.look.SaroLight 1 (default); 0: every one of these lights exactly as before (each value it changed is given back).
 * -S47SaroLightShots=<dir>: four fixed SARO views at 23:00 on High, each with the switch 0 then 1 (before_*.png / after_*.png), the GPU
 * milliseconds of each logged; the dish field once more with s47.look.SaroLightMercury 1 (after_dishfield_mercury.png), then the game quits. Needs an isolated developer profile (-UserDir=).
 */
struct SIGNAL47_API FS47SaroLight
{
	enum class ERole : uint8 { None, Key, Path, Other };

	static bool On();
	/** an exterior lamp's role by its component name (S47Exterior_<Name>); None for anything that is not one of SARO's site lamps */
	static ERole RoleOf(const FString& ComponentName);
	static ERole RoleOf(const ULightComponent* L);

	// ---- the pure rules (bOn passed in, for the self test) ----
	/** may this SARO exterior lamp cast shadows (Old: the built rule's answer; Dist in metres; bWas: it casts now) */
	static bool ShadowRule(bool bOn, ERole Role, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM, bool bWas);
	/** a volumetric shadow (Old: as built) */
	static bool VolumetricRule(bool bOn, ERole Role, bool bOld, bool bStreetHead, int32 Fog);
	/** a field post's shadow (Old: as built) */
	static bool ArrayShadowRule(bool bOn, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM, bool bWas);
	/** a lamp's brightness variation (1 +- vary) from its name */
	static float VaryOf(const FString& Name, float Vary);
	/** the failing lamp's level at time Now (seconds), its seed and calm flashes */
	static float FlickerAt(double Now, uint32 Seed, bool bCalm);
	/** shadowed / volumetric counts of SARO's exterior lamps and field posts at a tier, every lamp lit and near */
	struct FCounts { int32 Lamps = 0, Shadowed = 0, Volumetric = 0, Field = 0, FieldShadowed = 0, Panes = 0, PanesShadowed = 0; };
	static FCounts CountsFor(bool bOn, int32 Shadows, int32 Detail, int32 Fog);

	// ---- the hooks (each gives back exactly what it changed when the switch is 0) ----
	/** S47ExteriorLighting: the feed's share for a SARO lamp (variation and the failing lamp), 1 for any other or with the switch 0 */
	static float LampK(const USpotLightComponent* L, double Now, bool bCalm);
	/** S47ExteriorLighting: the lamp's shape (cone, source, contact shadow) and its colour's small variation, after FS47SaroHero::Exterior */
	static void Exterior(USpotLightComponent* L, UStaticMeshComponent* Fixture, FLinearColor& Colour);
	/** S47ExteriorLighting: the shadow and volumetric shadow budget (bOld: the built answer) */
	static bool ExteriorShadow(const USpotLightComponent* L, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM);
	static bool ExteriorVolumetric(const USpotLightComponent* L, bool bOld, bool bStreetHead, int32 Fog);
	/** S47LampLift: a SARO lamp that is not a key lamp gets no lift into the air and no fog pocket */
	static bool NoAir(const ULightComponent* L);
	/** S47Lighting: a SARO lamp's bounce, times its indirect (1 else) */
	static float Bounce(const ULightComponent* L);
	static float FieldBounce();
	/** S47Lighting: a field post's colour (mercury), its candela's variation, its shadows; Index 0..5, bRed the alarm's red event */
	static FLinearColor ArrayColour(int32 Index, const FLinearColor& Colour, bool bRed);
	static FLinearColor ArrayColourFor(bool bOn, int32 Index, const FLinearColor& Colour, bool bRed, float Mercury, float Vary);
	static float ArrayVary(int32 Index);
	static bool ArrayShadow(USpotLightComponent* L, bool bOld, bool bLit, int32 Shadows, int32 Detail, float DistM);
	/** the field's and the yard's feed this frame (for the window spill) */
	static void NoteFeed(float Feed);
	/** S47ScreenLighting: a CRT's light (its shape once, its lumens times the return); Screen >= 0 the four CRTs */
	static float Crt(URectLightComponent* L, int32 Screen);
	/** S47FixtureLighting: a control-room desk lamp's or ceiling tube's shape and gain (1 else) */
	static float Fixture(URectLightComponent* L, bool bDesk, bool bControlTube);
	/** S47SaroRooms: the night spill through control-room window pane Index (0..5), lumens; its colour; its shadows */
	static float WindowSpill(int32 Index, float Daylight, bool bShown);
	static FLinearColor WindowSpillColour();
	static bool WindowShadow(int32 Index, float Daylight, int32 Detail);

	static bool SelfTest(TArray<FString>& Lines);
	/** -S47SaroLightShots=<dir> (S47Web's BeginPlay) */
	static void BeginShots(AS47Web* W);
};
