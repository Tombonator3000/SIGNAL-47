#pragma once

#include "CoreMinimal.h"

class AActor;
class UBoxComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UPrimitiveComponent;
class USphereComponent;
class US47Main;
class UStaticMeshComponent;

// GAS-STATION-LIFT-01 (Tom, 11 November: lift the Caliche gas station): the shop's own picture. Inside the shop the frame should
// look like a 1980s photograph under fluorescent tubes: a warm yellow-green cast, less contrast, lifted blacks, soft highlights
// that do not clip, a little grain, a mild vignette, less colour. The rest of the game keeps its look: the grade is a bounded
// post-process volume on the shop's interior only, so it is on when the camera is in the room and off on the forecourt (seen
// through the window and the door), with a short blend at the walls.
//
// Built once the station's mesh is there (AS47Props::PlacedMesh("gasStation")), as the shop's Cosmos props are: one plain actor
// whose root is a box (the shop's interior in the station model's own terms, S47Three::ToUE of its town metres) with a
// UPostProcessComponent under it, which takes the box as its bounds. A spawned APostProcessVolume has no brush at run time, so it
// is not used. Only in Freeform (Story uses the Freeform world too). The values are data: Config/Props/gas_look.json, read when
// the volume is built; a missing or broken file leaves the defaults below. Its optional "exterior" object adds a second, much
// milder grade for the forecourt: a sphere round the canopy with a wide blend (FOutside), off unless enabled there.
//
// Note (read before tuning): the game's own tone pass, M_WebTone, replaces Unreal's tonemapper (S47Web.cpp, the global volume's
// blendable). While it does, Unreal's colour grading, film grain and vignette settings are not drawn by the engine; they take
// effect the day the tonemapper runs, or through a look material (gas_look.json "material", a post-process material after the
// tone pass; loaded only if present and given the same values as parameters). The volume, the box and the data are the same
// either way; the log says which case it is.
//
// GAS-COOL-20261123 (GAS-STATION-LIFT-02), found in d184's pictures (pure 0 and 255 in the shop, where this grade cannot write
// them) and in the engine (UE 5.8 PostProcessComponent.cpp EncompassesPoint): a bounded volume whose shape has no collision is
// never drawn. Its parent's GetAllPhysicsObjects gives one null entry, not none, so the distance is FLT_MAX (the 25 s check's
// "distance 340282346638528859811704183484516925440 cm") and World.cpp DoPostProcessVolume weighs it 0. The shop's grade and the
// forecourt's have not drawn since UE 5.8 (the town remodel's exposure boxes neither). s47.look.GasCool's Grade gives the shop's box
// a query-only body that answers no channel, so the engine finds the eye in it; at 0 the box has none, exactly as d184 drew it
// (nothing). The game's camera exposure is manual and fixed (S47Web.cpp: AEM_Manual, no eye adaptation), so the room's exposure
// holds by itself; what the shop needs is its own fixed trim, which is the grade's gain and shoulder after the tone pass, with the
// sky dome kept (SkyKeep): no exposure bias (pre-exposure would dim the star sky through the window).
//
// LOOK-VOLUMES-20261123 (Tom 23 Nov: «ja», the dead volumes turned on): the forecourt's sphere is given the same body
// (s47.look.PPForecourt 1, the default; 0 exactly as before: no body, never drawn). Drawn at last, its file values were looked at
// again (Config/Props/gas_look.json "exterior"): the warm grade and the lifted black follow Tom's target_exterior and stay; the
// star sky is kept (its "sky_keep", 1000, as the shop's: without it the lifted black and the warm gain would grey and yellow the
// night sky); the sphere is pulled in from 42 m with a 28 m blend (to 70 m: into 1420 AM across the street and the sheriff's
// office) to 24 m with an 8 m blend, on the forecourt and the road; the vignette from 0.32 to 0.2, as it comes and goes with the
// sphere. The town remodel's exposure boxes use GiveBody too (S47TownRemodel, s47.look.PPCinema, PPFeed, PPSheriff).
//
// FORECOURT-HANDOVER-20261123 (review of ef3dcc78d): the shop's box lies inside the forecourt's sphere, and UE 5.8 adds the look
// material of every volume the eye is in (World.cpp DoPostProcessVolume, the lower priority first; Priority orders them, it does not
// pick one). Two instances of one blendable material at one blendable location and priority are drawn as one, the later lerping the
// earlier's parameters by its weight (MaterialInstance.cpp FindExistingBlendablePostProcessNode), so with M_StationLook on both the
// shop's weight 1 did overwrite the forecourt's values; with any other material on either they would stack (the forecourt's warm
// gain, lifted black, grain and vignette over the shop's cool grade, and Tom's target_room lost). So the forecourt now hands over by
// itself: every frame its look material's weight is 1 less the shop's box's own weight for the eye, as the engine finds it
// (EngineWeight: the same EncompassesPoint distance and blend), so in the shop only the shop's grade is drawn, at the door the two
// cross over within the shop's blend with no pop, and the two weights never sum over 1. Without the shop's body (s47.look.GasCool 0,
// or its .Grade 0) the shop's weight is 0 and the forecourt is drawn as before; at s47.look.PPForecourt 0 its weight stays 1, unused.
class SIGNAL47_API FS47StationLook
{
public:
	explicit FS47StationLook(US47Main* Main) : M(Main) {}

	/** Every frame. Builds the volume the first time the station is there in Freeform; keeps it on only in Freeform. */
	void Step();

	/** The grade as the file has it (the defaults are Tom's starting values). */
	struct FLook
	{
		double Saturation = .78, Contrast = .88;
		FVector Gamma = FVector(1, 1, 1);
		FVector Gain = FVector(1, .985, .86);               // warm yellow-green
		FVector OffsetShadows = FVector(.012, .013, .010);  // lifted blacks
		FVector GainHighlights = FVector(.92, .92, .92);    // soft highlights
		double Grain = .35, GrainSize = 1, Vignette = .45, Bloom = .9;
		double BlendCm = 70;        // the blend's reach outside the box
		double Priority = 10;       // above the game's global volume (engine default 0, S47Web.cpp)
		double WindowInsetCm = 30;  // the box pulled in from the window and door wall so the blend stays off the pavement
		bool bEnabled = true;
		FString Material;           // optional post-process material, loaded if present
	};
	/** The forecourt's own, much milder grade: a sphere round the canopy with a wide blend, so no edge is ever seen; below the
	 *  shop's box (priority one under it), above the global volume. Off unless the file's "exterior" says "enabled": true. */
	struct FOutside
	{
		FLook Grade;                            // its own defaults (set in ReadFile); Grade.Bloom is not overridden
		FVector Centre = FVector(6.4, 0, -9.9); // town metres from the station's pivot: the canopy's middle
		double RadiusM = 42, BlendM = 28;
		double SkyKeep = 1000;                  // LOOK-VOLUMES-20261123: M_StationLook's SkyKeep while drawn ("sky_keep"; see FCool)
	};
	/** GAS-EXPOSURE-20261123 (GAS-STATION-LIFT-01: the room overexposed against Tom's targets): the shop brought down by its own
	 *  light, not by the camera. The game's exposure is left as it is: a bias in the shop's volume would dim the star sky seen through
	 *  the window with the room (Tom: «Ikke endre stjernehimmelen punktum»), and the game keeps its exposure fixed (FILMLOOK_OPPSKRIFT:
	 *  a room too bright is fixed with its lamps). In the file's "exposure" object; the defaults are its values:
	 *    Lamps: the ceiling tubes' lumens (gasInsideTubes' lamps in the shop's box shining down) times this;
	 *    TubeColour: the colour those tubes shine (the file's [1, .88, .64] was more orange than the tubes' own glow);
	 *    Glow: the tubes' own emissive (every tube of gasInsideTubes, the bay's too, as they share one material) times this;
	 *    Cooler: the back wall cooler's glow (the station model's M_CoolerLit) and its lamp, times this.
	 *  The bay's lamps, the storefront's spill on the pavement and every light outside keep the file's values. */
	struct FExposure
	{
		double Lamps = .6, Glow = .4, Cooler = .5;
		FVector TubeColour = FVector(1, .94, .78);
	};
	/** How much of FExposure is drawn now, 0..1 each: s47.look.GasExposure times s47.look.GasExposure.Lamps, .Colour and .Glow. */
	struct FExposureK
	{
		double Lamps = 0, Colour = 0, Glow = 0;
		bool operator==(const FExposureK& O) const { return Lamps == O.Lamps && Colour == O.Colour && Glow == O.Glow; }
	};
	static FExposureK ExposureStrength();
	/** s47.look.GasExposure set (0..1; F10's before and after lines), and turned between 0 and 1: true when now on. Nothing saved. */
	static void SetExposureMaster(double V);
	static bool ToggleExposure();
	/** GAS-COOL-20261123 (GAS-STATION-LIFT-02: the tubes and the ceiling still warm yellow-orange against Tom's targets, the ceiling
	 *  by the tubes blown, the d184 pictures nearly unchanged): the shop's cool fluorescent light and its own photograph, in the
	 *  file's "cool" object; the defaults are its values.
	 *    TubeColour: the colour every ceiling tube of gasInsideTubes shines (the shop's and the bay's; the cooler and the storefront's
	 *      spill keep theirs): cool white fluorescent as daylight film sees it, near white with the mercury green;
	 *    GlowTint: per channel over the tubes' own glow (the file's emissive_tint [1, .94, .74] times this, about [.92, 1, .96]);
	 *    Grade: the shop's grade drawn at last (see the note above): a film tint warm in the mids and neutral at the top, the shoulder
	 *      under white (no blown ceiling), lifted blacks, less colour and contrast, a little grain and vignette;
	 *    SkyKeep: M_StationLook's SkyKeep, which leaves the sky dome exactly as it came in when over 0.5. Unreal blends a volume's
	 *      material parameters from the material's defaults (SkyKeep 0) by the blend weight, so it is large: the sky is kept down to a
	 *      weight of 1/(2 SkyKeep) at the box's soft edge, where the rest of the grade is all but gone. */
	struct FCool
	{
		FVector TubeColour = FVector(.92, 1, .90);
		FVector GlowTint = FVector(.92, 1.064, 1.297);
		FLook Grade = Defaults();
		double SkyKeep = 1000;
		static FLook Defaults();
	};
	/** How much of FCool is drawn now, 0..1 each: s47.look.GasCool times s47.look.GasCool.Light and .Grade. */
	struct FCoolK
	{
		double Light = 0, Grade = 0;
		bool operator==(const FCoolK& O) const { return Light == O.Light && Grade == O.Grade; }
	};
	static FCoolK CoolStrength();
	/** s47.look.GasCool set (0..1; F10's lines), and turned between 0 and 1: true when now on. Nothing saved. */
	static void SetCoolMaster(double V);
	static bool ToggleCool();
	/** LOOK-VOLUMES-20261123: the forecourt's sphere alive (s47.look.PPForecourt 1, the default) or as before (0: never drawn), set
	 *  for F10's before and after lines; nothing saved. Wanted: the switch as it stands. */
	static void SetForecourt(bool bAlive);
	static bool ForecourtWanted();
	/** What a look volume is now, for F10 and the self-tests: built, alive, with a body, its look material's SkyKeep, and whether the
	 *  engine finds this eye in it (UPostProcessComponent::EncompassesPoint, 0 cm inside) and how far out it is. */
	struct FVolumeState { bool bBuilt = false, bAlive = false, bBody = false, bEyeIn = false; double SkyKeep = 0; float Distance = -1; };
	static FVolumeState Forecourt(const FVector& EyeUE);
	/** The state of any bounded look volume: its shape's body, the SkyKeep of its look material (Mid, may be null), the eye in it. */
	static FVolumeState StateOf(UPostProcessComponent* P, const UPrimitiveComponent* Shape, const UMaterialInstanceDynamic* Mid, const FVector& EyeUE);
	/** UE 5.8: a bounded post-process volume is found by the engine only through its shape's body. True: a body that answers queries
	 *  and no channel (no trace, sweep, overlap, step or walk ever meets it); false: none (the volume is never drawn, as before). The
	 *  physics state is remade only when the collision setting changes. */
	static void GiveBody(UPrimitiveComponent* Shape, bool bBody);
	/** FORECOURT-HANDOVER-20261123: the weight UE 5.8 gives a post-process volume for an eye, as World.cpp DoPostProcessVolume finds it:
	 *  0 when off (bEnabled, ShouldRender), its BlendWeight when unbound, else its BlendWeight inside its shape, down to 0 over its
	 *  BlendRadius outside, 0 when the engine finds no distance (no body). Null: 0. Our code allocates nothing (the engine's own
	 *  EncompassesPoint makes the one small array it makes for its own pass, and only within the blend's reach). */
	static double EngineWeight(UPostProcessComponent* P, const FVector& EyeUE);
	/** The same for a bounded volume from its parts, Distance as EncompassesPoint gives it (FLT_MAX without a body). */
	static double EngineWeightAt(double BlendWeight, double BlendRadius, double Distance);
	/** The forecourt's look material's weight for the shop's box's weight for the eye: 1 less it (1 with no shop, 0 in it). */
	static double ForecourtShare(double ShopWeight);
	/** For F10 and the self-test: this eye's engine weight of the shop's box and of the forecourt's sphere (EngineWeight), the forecourt's
	 *  look material's weight as the last step gave it, and the forecourt as drawn (its weight times that). */
	struct FHandOver { bool bShop = false, bForecourt = false; double Shop = 0, Forecourt = 0, Share = 1, ForecourtDrawn = 0; };
	static FHandOver HandOver(const FVector& EyeUE);
	/** The grade drawn at a strength: the identity (Unreal's neutral, M_StationLook's defaults) at 0, Cool.Grade at 1. */
	static FLook CoolGradeAt(const FCool& C, double K);
	/** Config/Props/gas_look.json read over the defaults: the flat keys are the shop's grade, "exterior" the forecourt's, "exposure"
	 *  the shop's light, "cool" its cool light and drawn grade (when asked for). False when it does not read (all keep the defaults;
	 *  the forecourt off). */
	static bool ReadFile(FLook& Out, FOutside& Outside, FString* Error = nullptr, FExposure* Exposure = nullptr, FCool* Cool = nullptr);
	/** The box in the station model's terms (Unreal cm, relative to the station's pivot) for a look: its min and max corners. */
	static void BoxOf(const FLook& L, FVector& Min, FVector& Max);
	/** The file reads (or the defaults stand, said so); every value in a sane range; the box inside the shop, pulled in from the
	 *  window wall; whether the look material is here (passes with and without it). */
	static bool SelfTest(TArray<FString>& Lines);

	bool Built() const { return Volume.IsValid(); }

private:
	US47Main* M = nullptr;
	TWeakObjectPtr<UStaticMeshComponent> BuiltFor;
	TWeakObjectPtr<AActor> Actor, OutActor;
	TWeakObjectPtr<UPostProcessComponent> Volume, OutVolume;
	bool bOn = false;
	int32 Builds = 0;
	void Build(UStaticMeshComponent* Station);
	void SetOn(bool bEnable);

	// GAS-EXPOSURE-20261123: the file's exposure (read at the build), what was given to the lamps last and to which tubes, the cooler's
	// own material instance on the station and its glow as imported
	FExposure Exposure;
	FExposureK Applied;
	bool bAppliedOnce = false;
	TWeakObjectPtr<UStaticMeshComponent> TubesFor, StationFor;
	TWeakObjectPtr<UMaterialInstanceDynamic> CoolerMid;
	FLinearColor CoolerBase = FLinearColor::Black;
	int32 CoolerSlot = INDEX_NONE;
	/** Every frame, cheap: gives the lamps and the cooler the look when the strength or the tubes changed (in Story, none). */
	void StepExposure(UStaticMeshComponent* Station, bool bFree);

	// GAS-COOL-20261123: the file's cool block and its grade (read at the build), the shop's box, its material and the file's own grade
	// (given back at strength 0), what was drawn last and for which volume, and whether the eye was in the box (logged when it changes)
	FCool Cool;
	FLook FileGrade;
	TWeakObjectPtr<UBoxComponent> LookBox;
	TWeakObjectPtr<UMaterialInstanceDynamic> LookMid;
	double CoolLightApplied = 0;
	double CoolGradeApplied = -1;
	TWeakObjectPtr<UPostProcessComponent> CoolFor;
	bool bEyeIn = false;
	/** Every frame, cheap: the drawn grade when s47.look.GasCool.Grade or the volume changed; the eye's way in and out logged. */
	void StepCool(bool bFree);

	// LOOK-VOLUMES-20261123: the forecourt's sphere and its look material, the file's outside block (read at the build), what was
	// given last and to which volume, and whether the eye was in the sphere (logged when it changes)
	FOutside Outside;
	TWeakObjectPtr<USphereComponent> OutSphere;
	TWeakObjectPtr<UMaterialInstanceDynamic> OutMid;
	int32 ForecourtApplied = -1;
	TWeakObjectPtr<UPostProcessComponent> ForecourtFor;
	bool bEyeInOut = false;
	// FORECOURT-HANDOVER-20261123: where the hand-over to the shop stood last (0 the forecourt whole, 1 crossing over, 2 the shop alone;
	// logged when it changes)
	int32 HandOverState = 0;
	/** Every frame, cheap: the forecourt's body and its sky kept when s47.look.PPForecourt or the volume changed; and its look
	 *  material's weight handed over to the shop's box for the eye (FORECOURT-HANDOVER-20261123). */
	void StepForecourt(bool bFree);
};
