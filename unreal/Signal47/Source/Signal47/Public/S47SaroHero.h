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
		float YardGain = .5f, YardReach = 2.2f, YardCone = 1.22f;
		float WallGain = 2.4f, WallReach = 1.5f;
		float DoorGain = 3.f, DoorReach = 1.6f;
		float HighwayGain = 1.f;
		// the luminaire itself (Tom, 26 Nov: «selve kuppelen må være gjennomsiktig/hvit så lyset strømmer utifra»): the refractor bowl is
		// what shines. Its emissive times HeadLens (it was 6, darker than the ground the lamp lights: a black dome; at 240 the glass is
		// some ten times the lit truck), no halo pasted outside it near by (HeadHalo 0; the far glint over 60 m is as before), and the
		// light's source the size of the lens (radius and length in cm), so it lies in wet ground as a bowl
		float HeadLens = 40.f, HeadHalo = 0.f, HeadHaloSize = .5f, HeadSource = 13.f, HeadLength = 30.f;
		// the bowl: its brightness (the lit truck under it is about 10), its size times the authored refractor's (50 by 28 cm, 9 cm deep),
		// and how far it hangs under the rim (times the depth)
		float HeadBowl = 4.f, HeadBowlSize = 1.10f, HeadBowlDrop = 1.1f;
		// every SARO lamp's bounce (Lumen's indirect light from it, times this): the walls drawn by the yard's own light, not by a fill
		float Bounce = 3.f;
		// the walls' painted block skin in the art bible's family (FAB, Content/Licensed/Fab20261126): 0 as it was, 1 the sun-bleached
		// stucco, 2 the cinder-block scan; WallTile times the family's own tiling
		float Walls = 2.f, WallTile = 1.f;  // Tom 26 Nov 16:58: «Ta blokkvegg» (2 = FAB cinder block; 1 = stucco, the art bible; 0 = the web skin)
		// the web version's untextured dark lanes round the yard in the asphalt scan (0: as they were), the scan times LaneTint
		float Lanes = 1.f, LaneTint = .8f;
		// the air: the yard heads' pockets (0..1 of the NIGHTHAZE3 look), from StartCm on
		float Pocket = .6f, StartCm = 150.f;
		// wet ground after a shower: SARO's asphalt and concrete walk darker, water standing on the asphalt (three sets, the last to dry the largest)
		float WetDark = .55f;      // the asphalt's and the walk's colour times this when wet
		float WalkRough = .45f;    // the concrete walk's roughness when wet (it is .95 dry)
		float PuddleRough = .035f; // standing water on the asphalt
		float PuddleTone = .012f;  // its colour (what little the water and the tar under it give back)
		// the yard lamps' streak in wet ground: a shadowless point light at each bowl, this share of the lamp's candela, its
		// highlight times StreakSpec, reaching StreakReach metres
		float StreakShare = .03f, StreakSpec = 30.f, StreakReach = 24.f;
		float SlabRough = .16f;    // the yard's truck pad and walk (one flat concrete colour) when wet: the lamp over it lies in it as a streak
		float WearWet = .12f;      // the web's matte dust-and-wear sheet over the lots: its opacity times this when soaked
		float Puddles = .85f;      // 0: no standing water
		// with the asphalt scan's wet copy (M_SaroHero_AsphaltWet): the scan's roughness times WetRough when soaked, the wet colour times
		// PuddleMix under standing water, the water's patches PuddleSize cm across
		float WetRough = .14f, PuddleMix = .5f, PuddleSize = 300.f;
		// ---- round 6 (S47SaroHeroDress.cpp; all of it gone at s47.look.SaroHero 0) ----
		// the operations room's rear window (the left building of the night picture) lit warm while the station's lamps burn: the pane's
		// own glow, a soft brighter heart behind it, and its light on the ground under it (a share of a wall pack's candela). Seen from
		// outside only: nothing is drawn while the eye is in the building.
		float Window = 1.f, WindowPane = .15f, WindowCard = .28f, WindowSpill = .16f;
		// the bare ground round the lots, a shade darker and matte (decals of damp earth in soft patches: opacity dry, more when wet)
		float SandShade = .26f, SandWet = .08f, SandRough = .95f;
		// the asphalt's edge: tongues of the ground's dust over the tar (opacity, metres across, metres between them, their tone) and
		// stones along it (the share of the edge's points that get one)
		float EdgeDust = .9f, EdgeSize = 4.2f, EdgeStep = 1.5f, DustTone = 1.f, EdgeStones = .45f;
		// the hero frames' foreground: wheel stops on the lot's south row, a few rocks and dry plants (0: none)
		float Props = 1.f;
		// ---- round 7 (S47SaroHeroDress.cpp; every one 0: as round 6) ----
		// the truck ramp south of the pad (one flat, untextured concrete colour that went to a black mirror when wet): a skin of the
		// pad's own FAB concrete slab laid RampLift metres over it; wet, the pad and the ramp darken to RampDark, their roughness
		// falls to about RampRough and breaks into wet and drier patches (RampPatch: the scan's macro mask on the roughness and
		// the colour); RampDust: dust tongues, stones and tufts along the ramp's sides and foot (the hard trapezoid broken)
		float Ramp = 1.f, RampLift = .006f, RampDark = .9f, RampRough = .34f, RampPatch = .8f, RampDust = 1.f;
		// the lane's own lamp on the ramp: Yard04's cone is aimed up the lane and ended at the pad's edge; a shadowless cone from the
		// same bowl, down and south, this share of the lamp's candela, its half angle and its reach in metres (with Ramp 0: none)
		// RampStains: debris decals on the ramp and on the tar at its foot (the lot's own FAB decals). 0, the default: none. The
		// critic read them as pale stickers on the wet concrete under the lamp; 1 lays them for another try.
		float RampStains = 0.f;
		// RampBank: low banks of earth and rock against the ramp's east side and its foot's corners (the FAB mound, pressed flat),
		// so the slab stands in the ground and not on it (times their size). 0, the default: none. Tried at 1 (round-7 picture
		// tried-rampbank-*): the mound is a red rock 20 cm high and, pressed to a bank's height, stands as jagged red ridges
		// against the ochre ground. It needs a soil model of its own.
		float RampBank = 0.f;
		float RampPool = .45f, RampPoolCone = 64.f, RampPoolReach = 26.f;
		// the bare ground round the lots in ochre (it read grey-lilac under the dusk sky): the shade decals' colour from damp earth
		// (0) to ochre (1), OchreTone times its lightness, and their cover OchreShade in place of SandShade. Local decals only: the
		// terrain's shared material, the sky and the grade are not touched.
		float Ochre = 1.f, OchreTone = 2.6f, OchreShade = .9f;
		// (under the sodium lamps a light ochre burns to orange: its lightness times OchreNight by full night)
		float OchreNight = .5f;
		// (OchreVary: every third patch a darker, redder earth, this far toward it: the ground in patches of two tones 5 to 13 m across)
		float OchreVary = .6f;
		// large shrubs in the two hero frames' foreground and middle ground (DesertPlants creosote, mesquite and yucca; 0: none)
		// (ShrubShade: their leaves' own shade, 1 as the models are; lower is duller and darker, as dry brush at dusk is)
		float Shrubs = 1.f, ShrubShade = .6f;
		// grit on the bare ground of the two hero frames: pebbles, small stones and dry grass strewn over it (times this many; 0: none)
		float Grit = 1.f;
		// the roof line: a swamp cooler on the annex's roof and a condenser on the photo lab's (0: none)
		float Roof = 1.f;
		// ---- round 8 (27 Nov; every one 0: as round 7) ----
		// the wall packs as real ones: their cone tighter (the built 58 degrees times 1 - WallTight), their colour from the pale cream
		// they had toward an incandescent-sodium amber (WallWarm 0..1), their light in the air (the pale veil that hid the wall) times
		// 1 - WallAir, and their candela times 1 - WallTrim
		float WallTight = .38f, WallWarm = .85f, WallAir = .45f, WallTrim = .1f;
		// (WallDown: the pack's cone turned from its built aim, out into the yard, this far toward straight down: its scallop on the
		// wall under the housing and its pool at the wall's foot)
		float WallDown = .65f;
		// the annex's front (the left building of the night picture, flat black beside its one pack): the lane's own cobra head
		// (Yard04, two metres from the wall's east end) spills on the walk and the ground before it (AnnexWash: a share of that
		// lamp's candela, a shadowless cone from its bowl, its bounce by Lumen), and that lit ground's bounce drawn on the wall
		// (AnnexFill: times a wall pack's candela, a wide soft source under the ground south of the wall, so the ground itself takes
		// none of it; AnnexEast: the same on the annex's east face from the pad's side, times AnnexFill's)
		float AnnexWash = .5f, AnnexFill = 9.f, AnnexEast = .3f;
		// the highway's heads west of the station (1): no air pocket of S47LampLift's round them and no wet-ground streak light. With
		// the yard's own heads in the hero look's pockets, LampLift's few air pockets went to the next lamps out, and a highway
		// head's stood as an orange blob at the horizon west of the annex in the night picture.
		float FarCalm = 1.f;
		// the yard's parked truck, its bollards and its barrels under the sodium lamps: their paint's lightness times 1 - PaintDim
		// and its colour this far toward its own grey (PaintGrey), while the look is on
		float PaintDim = .72f, PaintGrey = .35f;
		// (the lane's head, Yard04, stands 3.5 m from the truck's white nose, which burnt out: its candela times 1 - LaneTrim; its
		// pool on the ramp and its wash before the annex are shares of what is left)
		float LaneTrim = .45f;
		// dusk: the low sun's and the glow's shadows soft (the source's angle at least DuskSoft degrees while the eye is at SARO and
		// the day is under DuskDay; the shadow rays DuskRay times as long, so the penumbra is not cut short)
		float DuskSoft = 12.f, DuskRay = 6.f, DuskDay = .8f;
		// the truck ramp's ruler-straight sides: banks of the yard's earth against them (a mesh made in code, the ground's own
		// shade decals over it; RampSoilTone times its earth colour). The FAB mound (RampBank) stays off.
		float RampSoil = 1.f, RampSoilTone = 1.f;
		// ---- round 9 (27 Nov, Tom: «det mangler lyskjegler med dis i over bilen ved gatelysene»; every one 0: as round 8) ----
		// the yard heads' cone in the air: a shadowless cone straight down from each bowl that is nearly all air light (two hundredths
		// of the lamp's candela on the ground, its light in the air AirCone times the lamp's own, the lane's head counted before its
		// LaneTrim so the four cones are alike), AirConeAngle degrees to its edge,
		// AirConeReach metres long (a little over the lamp's height: the cone fades toward the ground and the truck under the
		// lane's head is not washed out). It lies in the yard's own pockets only: the wall packs' air and the highway's heads are as round 8.
		float AirCone = 6.f, AirConeAngle = 46.f, AirConeReach = 6.f;
		// (AirBack: the three heads between the buildings, behind the truck in the night picture, have their cones at this share
		// of the lane head's, so the lane is a row of lit pools and not one lamp; 0: the lane's head alone)
		float AirBack = .5f;
		// (AirEven 0..1: the yard pockets' air thins less toward the lamp, so the cone is drawn from the bowl down and not only at
		// the ground; the pocket's top stays where it was, half a metre over the lamp, and the sky over it is not in it)
		float AirEven = 1.f;
		// the glow in the air round each yard head's lens: a point of air light at the bowl (LensHalo times the lamp's own light in
		// the air, LensHaloReach metres round it; nothing of it on the ground)
		float LensHalo = 1.f, LensHaloReach = 1.5f;
		// the wet lane, pad and ramp shinier (0..1): the wet roughness of the asphalt, the slab and the ramp down by up to half, the
		// dust sheet thinner, more standing water, and the lamps' streak stronger
		float Gloss = .7f;
		// ---- round 10 (27 Nov, the critics: the cone a "CG shaft", bare walls, a smooth ramp, soil as smooth lumps; every one 0: as round 9) ----
		// the cone as air and not a shaft. AirWisps: thicker air in a few slow drifts through each yard cone (times their number, six
		// under the lane's head and two under each behind it), AirWispDense their own density, so the cone is uneven and moves;
		// AirSkirt: a second, wider and softer cone at this share of AirCone under the lane's head, so the cone has no one edge;
		// AirMotes: dust and moths in the light under the lane's head (times their number, two dozen)
		// (AirConeTrim: the even cone itself thinner by this share, so the wisps carry part of it: at AirCone 6 alone the cone stood
		// as one flat orange sheet)
		float AirWisps = 1.f, AirWispDense = .35f, AirSkirt = .5f, AirMotes = 1.f, AirConeTrim = .5f;
		// the lane head's pool on the ground under its cone: a shadowless cone straight down from the bowl, this share of the lamp's
		// candela, GroundPoolCone degrees to its edge (the air cone's own angle: the cone lands in its pool)
		float GroundPool = .2f, GroundPoolCone = 48.f;
		// the walls. WallRelief: the block scan's joints deeper (its normal map times 1 + this) and its macro stain stronger;
		// WallStain: rain's dark streaks under the copings and damp at the downspouts' feet (decals, their opacity);
		// WallFoot: the yard's dust up the walls' foot (decals, their opacity)
		float WallRelief = 1.f, WallStain = .9f, WallFoot = .4f;
		// the ramp. RampTracks: two tyre tracks up the ramp and down the lane before it (decals, their opacity); RampWetPatch: standing
		// water in patches at the ramp's foot when wet (their opacity); RampDry: drier, paler patches up the ramp (their opacity)
		float RampTracks = .6f, RampWetPatch = .4f, RampDry = .15f;
		// the soil banks against the ramp. SoilTex: in the ground's own soil (the terrain's material, its scan's relief) under a
		// thinner shade of the yard's earth; SoilLump: the bank's surface uneven (six points a section, lumps a few centimetres
		// high, times this); SoilStones: pebbles and small stones lying in it (times their number)
		float SoilTex = 1.f, SoilLump = 1.f, SoilStones = 1.f;
		// round 8's regressions. FillWalls: the annex's two bounce sources light the station's walls only (their own lighting
		// channel), not the walk's and the plinth's edges under them (thin orange lines) nor the generator (washed pale);
		// GenDim: the generator's pale concrete pad under the lamps, its colour times 1 - this
		float FillWalls = 1.f, GenDim = .5f;
		// ---- round 11 (27 Nov, the critics: the cone still a "CG shaft", a bright disc on the dish, streaks and tracks not seen from the
		// hero frames, the annex's foot black, a thin orange line along it, the dusk frame untouched, an empty foreground; every one 0: as round 10) ----
		// the cone as a gradient in mist. The yard's air is drawn on what stands behind it and not on the sky (the star sky takes no
		// fog), so a strong cone stood on the dish behind the lamps as a bright disc and thin on the sky beside it.
		// AirSoft: the cone in the yard's air (the even cone, its skirt, the wisps) thinner by this share;
		// GlowCone: the cone drawn instead as soft glows under each yard head, turned to the eye (eight of them from the bowl down, wider
		// and fainter as they go: no edge, the same on the sky as on the dish; their brightness), GlowConeLong metres long;
		// LensGlare: the glare round the lens itself (one soft glow at the bowl, its brightness), LensGlareSize metres across
		float AirSoft = .85f, GlowCone = 0.f, GlowConeLong = 4.2f, LensGlare = 0.f, LensGlareSize = 1.3f;
		// (PocketTrim: the yard's own air pockets thinner by this share: what is left of the disc on the dish is the lamps' own light in them)
		float PocketTrim = .6f;
		// Mist: a low, thin ground mist over the ramp's foot, the lot and the ground before the annex (five flat local fog volumes that
		// drift, times their number); MistDense its density at the ground, MistHigh metres to its top; MistLit: the lane head's pool
		// on the ramp (RampPool) lights the air too, this much, so the mist under it glows and thins away from the lamp
		float Mist = 1.f, MistDense = .45f, MistHigh = 1.2f, MistLit = 5.f;
		// WallStreak: the rain streaks broader and longer (their noise up to 2.3 times as wide, most of them down to the lamp's field)
		// and pale lime runs beside the dark ones, so they are seen from the hero frames; TrackMud: the tyre tracks as the yard's
		// mud carried up the concrete (wider, unbroken, an earth colour a shade over the wet slab's)
		float WallStreak = 1.f, TrackMud = .3f;
		// LowFill: the lit ramp's bounce on the annex's lower wall, its plinth and the generator (a low, wide, shadowless source at
		// the ramp's west side, times a wall pack's candela); LedgeDim: the plinths' top ledge under the wall packs, a few centimetres
		// wide and lit from straight above (a thin orange line along the wall's foot), under a dark matte strip (its opacity)
		float LowFill = .5f, LedgeDim = .9f;
		// the sky's own light on the yard (a wide, shadowless, highlight-free source high over it; the sky itself is not touched):
		// DuskSky candela at dusk in the dusk sky's lilac, NightSky by night in a deep blue; DuskGround: the ground's ochre is dimmed
		// for the sodium lamps by night (OchreNight), this share less of that at dusk, while the sky still lights it
		float DuskSky = 2000.f, NightSky = 1300.f, DuskGround = .7f;
		// Fore: the night frame's foreground: more plants on the bare ground either side of the lane, dry scrub blown onto the tar, tufts in its edge (times their size; 0: none)
		float Fore = 1.f;
		// EdgeBreak (Tom, 27 Nov: the roads in have too straight edges): the asphalt's edge broken from both sides, the tar's dark crumbled
		// out over the ground and the ground's grit spilled a metre or two in over the tar (times their reach and size; 0: none)
		float EdgeBreak = 1.f;
		// TruckTrim: the parked truck under the lane's head was still the frame's brightest thing: the lane head's trim (LaneTrim) and
		// the paint's dimming (PaintDim) each this share deeper
		float TruckTrim = .27f;
		// SkyWall: the sky's light (DuskSky, NightSky) on the walls that look south too, this share of what the ground has of it (a second
		// source of the same kind low in the south); GlareFar: the lens's glare keeps this width in the picture from afar (its width
		// at least this share of the distance to the eye: a lamp 35 m off in the dusk frame was a dot)
		float SkyWall = .5f, GlareFar = .06f;
		// ---- SARO-FAR-20261201 (TOM-1127-08; s47.look.SaroFar 0: none of it) ----
		// FarReach: metres from the yard out to which the yard heads' lens glare and the lit window are drawn when the near look is off
		// (from the highway past 260 m, and from the road's area, where the station itself is not drawn; faded over its last tenth);
		// FarWindow: the window's soft glow outside the wall from afar, times the near heart's (WindowCard)
		float FarReach = 2000.f, FarWindow = .5f;
	};
	static const FTable& Table(); // (parsed once a frame: integration review 1 Dec)
	static FTable TableParsed();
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
	/** A SARO cobra head's lens emissive times this (1 for any other lamp, and at 0). */
	static float HeadLens(const USpotLightComponent* L);
	/** S47StreetLamps: the halo under a cobra head's bowl, its near share and its width times these while the eye is at SARO (1 elsewhere). */
	/** AS47Web::UpdateExteriorLighting, each frame for a SARO cobra head: the shining bowl under its housing (made at first use, hidden
	 *  at 0 and when the lamp is out). Colour the lamp's, K its feed 0..1. */
	static void Bowl(AS47Web* W, class UStaticMeshComponent* Head, const USpotLightComponent* L, const FLinearColor& Colour, float K);
	/** A SARO cobra head's glint sprite under the bowl times this (0 with the look on: the bowl itself shines). */
	static float HeadGlint();
	static float HeadHalo();
	static float HeadHaloSize();
	/** LAMPS-ALL-20261201 (Tom 1 Dec: every street lamp the look of SARO's yard heads): the near halo's share and width for this cobra head
	 *  (as at SARO while the head has the yard look through StreetHead; else HeadHalo() and HeadHaloSize(), as before). */
	static float HeadHaloAt(const class UStaticMeshComponent* Head);
	static float HeadHaloSizeAt(const class UStaticMeshComponent* Head);
	/** LAMPS-ALL-20261201: s47.look.LampsAll on (and the look itself). */
	static bool AllOn();
	/** LAMPS-ALL-20261201: this head's bowl from StreetHead is shown now (its glint sprite is put out then, as at SARO). */
	static bool BowlShown(const class UStaticMeshComponent* Head);
	/** LAMPS-ALL-20261201, each frame for a cobra head outside SARO's own set (Caliche's, the motel lot's, the farm road's by the highway; SARO's, the highway's by the turn-off among them, as before):
	 *  within s47.look.LampsAllReach the yard heads' shining bowl and, nearest first, their soft cone of glows under it with the glare at the lens (round 11). No light
	 *  and no fog volume is made. Colour the lamp's, K its feed 0..1 (0: out, nothing shown). Nothing at s47.look.LampsAll 0.
	 *  LAMPS-ALL2: W null: the head's owner; bSaroSet: a head of SARO's own set (the array field's), also switched by s47.look.LampsAllSaroSet. */
	static void StreetHead(AS47Web* W, class UStaticMeshComponent* Head, const USpotLightComponent* L, const FLinearColor& Colour, float K, bool bSaroSet = false);
	/** SARO-FAR-20261201: s47.look.SaroFar on (and the look itself). */
	static bool FarOn();
	/** SARO-FAR-20261201, AS47Web::UpdateExteriorLighting each frame for a SARO street head (FarOn only): the lamp's feed 0..1 as it
	 *  would be with the station shown (its node hidden only by the area), for its far glare and the far window. */
	static void FarFeed(const class UStaticMeshComponent* Head, const USpotLightComponent* L, float Feed);
	/** S47Atmos::StepPockets: the strength a pocket of this kind has from the hero look alone (0..1; 0 for all but SARO's). */
	static float PocketBase(const TCHAR* Spec);
	/** Round 8, S47LampLift: false for a lamp that gets no air pocket while the look is on (the highway's heads at SARO). */
	static bool LiftAir(const class ULocalLightComponent* L);
	/** Integration review 1 Dec (s47.look.LampsAllNoPocket), pure: a lamp's cone of glows last fed at LitAt (under 0: not) still counts at
	 *  NowS for half a second, or two of its caller's steps (StepS, capped at 10 s) when that caller steps less often. */
	static bool ConeHeld(double LitAt, double NowS, double StepS);
	/** Pure: LiftAir's answer from the look's amount, a held cone (bConeHeld), NearK, a SARO highway head and the table's FarCalm. */
	static bool LiftAirFor(float On, bool bConeHeld, float NearK, bool bHighway, float FarCalm);
	/** Round 8, S47LampLift: what a lamp's light in the air (its volumetric scattering) is times (a SARO wall pack's with the look on; else 1). */
	static float LampAir(const class ULightComponent* L);
	/** Round 9, S47Atmos::StepPockets: a pocket's height falloff times this (the yard's pockets with the look on; else 1). */
	static float PocketFalloff(const TCHAR* Spec);
	/** Round 8, S47Lighting: the least source angle in degrees the sun and the dusk glow have while the eye is at SARO at dusk (0: none). */
	static float DuskSoft();
	/** Round 11: the dusk's share 0..1 (whole between a daylight of .08 and .25; 0 by day and by night), as Step found it. */
	static float Dusk();
	/** Remove only the borrowed station shell from the wall bounce channel before another Web can claim it. */
	static void ReturnShellChannel(class UStaticMeshComponent* Shell);
	/** Release only the temporary wall materials still owned by this look. */
	static void ReturnWallMaterials(class UStaticMeshComponent* Shell);
	/** Round 6, from Step: the lit window, the ground's shade and the asphalt's edge, the foreground's pieces (S47SaroHeroDress.cpp).
	 *  bOn: the look on and the eye at SARO; Night, Wet 0..1; LampK: the station's wall packs' feed 0..1 and their candela at full. */
	static void Dress(AS47Web* W, bool bOn, float Night, float Wet, float LampK, float LampCd, const FVector& EyeThree, const FTable& T);
};
