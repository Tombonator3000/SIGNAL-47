#pragma once

#include "CoreMinimal.h"

class US47Main;

// LOOK-PLAN L-04 and L-07 (night shift 7-8 Dec 2026; Tom's target_exterior and the neon reference in
// Docs/Design/World/CalicheNightShift/Veiskilt): the Caliche gas station's forecourt and its roadside sign read as a real 1986
// photograph at night. Everything here is behind s47.look.GasPhoto (the shared master, 0..1) times its own switch, and at 0 the
// forecourt is exactly d312's: nothing is written while both are 0, and going back to 0 writes the file's values once.
//
// L-04 the canopy (s47.look.GasPhoto.Canopy): town.json's gasCanopyTubes, whose lamps no other code gives a look. Their light goes
// from the file's sodium orange [1, .68, .36] to a warm white fluorescent (photo.exterior.canopy.colour), at the same luminance
// (keep_luminance: the lumens scaled by the old colour's luma over the new one's, so the forecourt is not simply brighter); the big
// soft fill over the whole canopy is turned down and the main tube's barn doors closed in, so the concrete gets pools under the
// canopy instead of one even wash; each lamp's own volumetric scattering (its "haze", the orange veil round the station) is scaled
// down. The global fog, the town's local fog pockets and the star sky are not touched. Other systems that raise these lamps'
// scattering (S47LampLift near the eye, S47Atmos' fog pockets) take the new value as the lamp's own: it is written only when it
// changes, and they re-read it then. The canopy tubes' own glow is tinted from the file's orange toward warm white too.
//
// L-07 the neon (s47.look.GasPhoto.Neon): town.json's gasSignFaces. Its two face lights (red, 26 lm, 4 m) brighter and reaching
// further, so the sign's box and the ground round the pole take the colour; two faint coloured washes of its own under the sign
// (red under GAS, blue under DIESEL, no shadow, made in code the first time they are wanted and hidden at 0); the DIESEL tube
// (the mesh's M_CalicheRoadNeonBlue, one material for the whole word) flutters faintly now and then; the price board's backlight
// (M_CalicheRoadPricePanel) dimmed and yellowed to old plastic. The glow of those two materials is the one S47Props gives them
// (the flood's level, AS47Props::LitLevel) times ours, written only when it differs.
//
// The values are Config/Props/gas_look.json "photo" -> "exterior" -> "canopy" and "neon" (every key optional: the defaults below
// are the file's values), read when the forecourt's props are first seen in a world. Called every frame after FS47StationLook::Step.
namespace S47StationExterior
{
	struct FCanopy
	{
		FVector Colour = FVector(1, .88, .70);  // the light's colour at full strength (warm white fluorescent)
		bool bKeepLuminance = true;             // lumens times luma(file colour) / luma(Colour)
		TArray<double> Gains;                   // per lamp (town.json order) over the file's lumens; missing: 1
		TArray<double> Barn, BarnLength;        // per lamp barn door angle (deg) and length (cm); under 0 or missing: the file's
		double HazeScale = .33;                 // each lamp's volumetric scattering times this
		FVector GlowTint = FVector(1, 1.107, 1.333); // the tubes' glow per channel (town.json emissive_tint [1, .84, .6] -> [1, .93, .80])
	};
	struct FWash
	{
		FVector At = FVector::ZeroVector;       // in the sign model's terms, three metres
		FVector2D Size = FVector2D(.5, 2.2);    // rect source width, height (m)
		FVector Colour = FVector(1, .2, .12);
		double Lumens = 90, ReachM = 9;
	};
	struct FNeon
	{
		double FaceGain = 2.5, FaceReachM = 7;  // the sign's two face lights: lumens times FaceGain, reach in metres
		/** PHOTO-R3: the face light that shines toward the canopy (town.json's second, facing +z) reaches no further than this: at 7 m its
		 *  red took the canopy's near end fascia 3.5 m away (round 2's forplass-veien: the white fascia salmon-red at the sign's end; the
		 *  canopy's own painted red stripe runs the whole length in both pictures). Under 3.5 m it stops short of the fascia. */
		double CanopySideReachM = 3.0;
		FWash Red, Blue;
		double FlutterDepth = .35;              // the DIESEL tube's dips (0: steady)
		double PanelGlow = .55;                 // the price board's backlight times this
		FVector PanelTint = FVector(1, .92, .70); // and tinted (yellowed plastic)
	};
	struct FConfig
	{
		FCanopy Canopy;
		FNeon Neon;
		static FConfig Defaults();
	};

	/** Every frame (Freeform and the Night Shift; elsewhere the forecourt goes back to the file's). */
	void Step(US47Main* M);

	/** gas_look.json's photo.exterior over the defaults. False when the file or its block does not read (Out: the defaults). */
	bool ReadFile(FConfig& Out, FString* Error = nullptr);

	/** Strengths now, 0..1: s47.look.GasPhoto times .Canopy / .Neon. */
	double CanopyStrength();
	double NeonStrength();
	/** F10 lines: the sub-switch flipped between 0 and 1; true when now on. Nothing saved. */
	bool ToggleCanopy();
	bool ToggleNeon();

	/** Pure: a canopy lamp's lumens gain and colour at strength K (0: 1 and the file's colour exactly). */
	void CanopyLamp(const FCanopy& C, int32 Index, double K, const FLinearColor& FileColour, float& OutGain, FLinearColor& OutColour);
	/** Pure: Rec. 709 luma. */
	double Luma(const FLinearColor& C);
	/** Pure: the DIESEL tube's flutter at time T (seconds), in [1 - Depth, 1]; 1 most of the time. */
	float Flutter(double T, double Depth);
	/** Pure (PHOTO-R3): a face light's reach (cm) at strength K: the file's at 0; at 1 FaceReachM, or for the one facing the canopy the
	 *  lesser of FaceReachM and CanopySideReachM. */
	double FaceReachCm(const FNeon& N, double FileCm, bool bCanopySide, double K);
	/** The canopy's middle (its main tube) in the sign model's terms (three metres; town.json: the sign stands 8.35 m along x from the
	 *  station's pivot, the canopy's lamp 0 at (6.406, 4.68, -9.907) from it), and the near end of its fascia (z, its top's height,
	 *  its x span) in the same terms (gas_station.py: CZ0 2045.55, FT 9.45, CX -14.25..-6.25, the station's pivot -16.656 3.94 2064.9075). */
	FVector CanopyInSign();
	/** Pure: a lamp (at, facing; the sign model's Unreal terms) faces the canopy. */
	bool FacesCanopy(const FVector& AtUE, const FVector& FacingUE);
	/** Pure: the nearest point of the canopy's near end fascia from a point (three metres, the sign model's terms), metres. */
	double FasciaDistanceM(const FVector& AtThree);
	/** Pure: a factor drawn at strength K: 1 at 0, V at 1. */
	double Toward(double V, double K);

	/** The file reads (or the defaults stand, said so), values in range, the pure mappings exact at 0 and as meant at 1. */
	bool SelfTest(TArray<FString>& Lines);
}
