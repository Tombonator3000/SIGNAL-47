#pragma once

#include "CoreMinimal.h"

class US47Main;

// GAS-PHOTO-20261207, LOOK-PLAN L-12 (the night window mirrors the room; Tom's target_counter against kassa-tre-runder): behind the
// till and along the front, the shop's window is one quad of M_GlassNight on the station mesh (glTF x -0.264, 2.15 to 3.90 m over
// the model's origin, z 5.79 to 10.39; the door's leaf has its own quad on gas_station_Door). Imported through Interchange as an
// MI_Default_Blend_DS instance (translucent, parent /InterchangeAssets/gltf/M_Default: Surface ForwardShading, front-layer
// translucency allowed): BaseColorFactor (0.004, 0.005, 0.007, alpha .10), MetallicFactor 0, RoughnessFactor .02. In a translucent
// material Unreal scales the specular by the opacity, so at alpha .10 and an F0 of .04 the glass reflects almost nothing: the
// clerk looks into plain darkness.
//
// At night, while the shop's tubes are lit, each glass slot gets a dynamic instance of its own imported material: a half-silvered
// pane (metallic, a grey base, alpha .20: about a tenth of the room comes back, eight tenths of the forecourt still come through,
// the watcher's red eyes too), sharp (roughness .03). Lumen gives a translucent surface only the radiance cache's glossy
// reflection unless front-layer translucency reflections are on; a small post-process box on the shop's interior (camera inside)
// turns on just that (LumenFrontLayerTranslucencyReflections), nothing else, so the tubes and shelves show in the glass from the
// till. No planar reflection, no scene capture.
//
// Strength: s47.look.GasPhoto times s47.look.GasPhoto.Window times how lit the shop's tubes are (AS47Props::LitLevel of
// "gasInsideTubes": 0 by day, at a power cut and with the circuit tripped, so a power cut kills the reflection at once). At 0 the
// imported material is put back on each slot and the box loses its body: exactly d312. Values: Config/Props/gas_shop_photo.json
// "window". Freeform and Night Shift; every frame after the station look.
namespace S47StationWindow
{
	struct FConfig
	{
		TArray<FString> Props = { TEXT("gasStation"), TEXT("gasDoor") }; // the placed props whose glass slot is changed
		FString Slot = TEXT("GlassNight");       // a slot whose name or material's name is M_<Slot> or <Slot>
		FString Light = TEXT("gasInsideTubes");  // the lit prop whose level fades it (AS47Props::LitLevel)
		double Opacity = .20;                    // BaseColorFactor's alpha at full strength (imported .10)
		FVector Tint = FVector(.50, .52, .55);   // BaseColorFactor's colour at full strength: the metallic F0 (imported near black)
		double Metallic = 1;                     // MetallicFactor (imported 0)
		double Roughness = .03;                  // RoughnessFactor (imported .02)
		bool bFrontLayer = true;                 // the shop box turning on Lumen's front-layer translucency reflections
		FVector Pivot = FVector(7983.3441, 3.94, 2064.9075);
		FVector BoxMin = FVector(-10.35, 1.45, 1.05), BoxMax = FVector(-.20, 4.80, 12.95); // the shop, model metres (x, height, z)
		static FConfig Defaults() { return FConfig(); }
	};
	bool ReadFile(FConfig& Out, FString* Error = nullptr);

	/** A glass slot's values. */
	struct FGlass
	{
		FLinearColor Colour = FLinearColor::Black; // BaseColorFactor, alpha the opacity
		float Metallic = 0.f, Roughness = 0.f;
		bool operator==(const FGlass& O) const { return Colour == O.Colour && Metallic == O.Metallic && Roughness == O.Roughness; }
	};
	/** The values drawn at strength K: the imported ones exactly at 0, the file's at 1, a lerp between. */
	FGlass At(const FGlass& Base, const FConfig& C, double K);
	/** How much of the room comes back and how much of the outside comes through, for values V (alpha blend: lit times opacity). */
	double Reflectance(const FGlass& V);
	double Transmission(const FGlass& V);
	/** The strength from the switches and the tubes' level (-1, unknown: 0; NaN or out of range clamped). */
	double StrengthOf(float Master, float Window, float Light);
	double Strength(const FConfig& C);

	void Step(US47Main* M);
	/** F10: s47.look.GasPhoto.Window 1 <-> 0; true when now on. */
	bool Toggle();
	/** The switches and the fade with the tubes (dark by day and at a power cut), the imported glass exactly at 0, the file's values
	 *  never opaque (the forecourt and the watcher's eyes stay visible), a visible but faint reflection, the file read. */
	bool SelfTest(TArray<FString>& Lines);
}
