#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class US47Main;

// GAS-PHOTO-20261207 (LOOK-PLAN L-03 and L-06: the Caliche gas station's shop toward a real 1986 photograph, Tom's target_room and
// target_counter): the shop's own surfaces on the station model, by its imported materials' parameters, nothing re-imported.
//   L-03 floor: the VCT tiles (M_Vinyl) get a light wax sheen (RoughnessFactor under the imported one: the tubes smear in it), a
//     browner, less salmon colour (BaseColorFactor) and the grout a little deeper (NormalScale);
//   L-06 surfaces: the wall panelling (M_WoodPanel) and the wood top (M_WoodTop) finer in the grain (the texture transform's UV scale,
//     BaseColorTexture/NormalTexture/MetallicRoughnessTexture_OffsetScale) and less orange; the counter's laminate (M_Laminate) a soft
//     sheen; the ceiling tiles (M_Ceiling) a light yellowing and an uneven face.
// The station model is glTF through Interchange: each of these is an MI_Default_Opaque_DS instance (BaseColorFactor, RoughnessFactor,
// NormalScale and the <Map>Texture_OffsetScale transforms from /InterchangeAssets/gltf/M_Default). Each slot is given its own dynamic
// instance on the station's component (parent: the imported material), only while drawn; at 0 the slot gets the imported material
// back: exactly d312. The cooler (M_CoolerLit, S47StationLook's), the tubes, the bay's floor and the glass are never touched.
//
// Strength: s47.look.GasPhoto (the look plan's master, 0..1) times s47.look.GasPhoto.Floor (L-03) or s47.look.GasPhoto.Surfaces (L-06),
// and s47.look.GasPhoto.Surfaces.Grain over the grain's UV scale alone (the one change that can show seams or doubled grooves). Live:
// every value is a lerp from the imported one, so one run gives before and after. In Freeform and Night Shift only.
//
// The values are data: Config/Props/gas_look.json "photo" -> "surfaces" (floor, wood: panel/top, laminate, ceiling), read once when
// the station is first seen; a missing block leaves the defaults (Defaults()), which are the file's values.
class SIGNAL47_API FS47StationSurfaces
{
public:
	explicit FS47StationSurfaces(US47Main* Main) : M(Main) {}

	/** Every frame, cheap: the station's slots given their look when the strength, the station, its mesh or a slot's material changed. */
	void Step();

	/** One surface: the station material it is on (its asset name without the M_, matched to the slot's name or the material's), which
	 *  switch draws it (bFloor: .Floor, else .Surfaces), and its look as factors over the imported values. */
	struct FPart
	{
		FString Key;                        // the file's name for it (floor, panel, top, laminate, ceiling)
		FString Slot;                       // the material: Vinyl, WoodPanel, WoodTop, Laminate, Ceiling
		bool bFloor = false;
		FVector Tint = FVector(1, 1, 1);    // over BaseColorFactor (RGB)
		double Roughness = 1;               // over RoughnessFactor
		double NormalScale = 1;             // over NormalScale
		double UvScale = 1;                 // over the texture transform's scale (finer grain over 1)
		double Specular = 1;                // PHOTO-R3: over SpecularFactor (glTF KHR_materials_specular, M_Default's): under 1 a lower F0, no blown highlight
	};
	static TArray<FPart> Defaults();
	/** gas_look.json "photo"."surfaces" over the defaults. False (the defaults stand, Out set to them) when the file or block is not there. */
	static bool ReadFile(TArray<FPart>& Out, FString* Error = nullptr);

	/** How much is drawn now, 0..1 each: the master times the floor's switch, the surfaces', and the grain's under the surfaces'. */
	struct FK
	{
		double Floor = 0, Surfaces = 0, Grain = 0;
		bool operator==(const FK& O) const { return Floor == O.Floor && Surfaces == O.Surfaces && Grain == O.Grain; }
	};
	static FK Strength();
	/** The strength from the four switches' values (NaN or out of range clamped to 0..1): pure, for the self-test. */
	static FK StrengthOf(float Master, float Floor, float Surfaces, float Grain);

	/** An imported material's values, as read off its parent at build (the parameters' defaults when the instance does not set them). */
	struct FValues
	{
		FLinearColor BaseColor = FLinearColor::White;
		float Roughness = 1.f, NormalScale = 1.f, Specular = 1.f;
		FLinearColor BaseUv = FLinearColor(0, 0, 1, 1), NormalUv = FLinearColor(0, 0, 1, 1), RoughUv = FLinearColor(0, 0, 1, 1);
		bool operator==(const FValues& O) const
		{
			return BaseColor == O.BaseColor && Roughness == O.Roughness && NormalScale == O.NormalScale && Specular == O.Specular && BaseUv == O.BaseUv && NormalUv == O.NormalUv && RoughUv == O.RoughUv;
		}
	};
	/** The values drawn for a part at strength K (its grain at KGrain): the imported ones exactly at 0, the part's factors over them at 1. */
	static FValues At(const FPart& P, const FValues& Base, double K, double KGrain);
	/** The part a slot belongs to (its slot name or its material's name is M_<Slot> or <Slot>), INDEX_NONE for none or a guarded one. */
	static int32 PartFor(const TArray<FPart>& Parts, const FString& SlotName, const FString& MaterialName);

	/** The defaults and the file in range; every look is the imported one at 0; the floor less salmon, the wood less orange, nothing
	 *  brightened; the station's material names each match at most one part, the floor M_Vinyl, never the cooler, tubes, bay or glass. */
	static bool SelfTest(TArray<FString>& Lines);

private:
	US47Main* M = nullptr;
	TArray<FPart> Parts;
	bool bRead = false;

	/** One of the station's slots with a part: the imported material, its values, the dynamic instance made for it (kept while the
	 *  component lives, given again when switched back on), and the material it should have now. */
	struct FSlot
	{
		int32 Index = INDEX_NONE, Part = INDEX_NONE;
		TWeakObjectPtr<UMaterialInterface> Base;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		FValues Values;
		bool bRough = false, bColour = false, bNormal = false, bUv = false, bSpec = false; // which parameters the imported material has
	};
	TArray<FSlot> Slots;
	TWeakObjectPtr<UStaticMeshComponent> For;
	TWeakObjectPtr<UStaticMesh> MeshFor;
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Made; // every instance made here (a slot's material that is one of these is ours)
	FK Applied;
	bool bAppliedOnce = false;
	int32 Reapplied = 0; // times a slot was found changed by someone else (stops at a bound: no fight over a slot every frame)

	/** The slots with a part, read again (every slot's name and the parameters found logged when bLog: a new station or mesh). */
	void Resolve(UStaticMeshComponent* Station, bool bLog);
	void Apply(UStaticMeshComponent* Station, const FK& K);
	bool Kept(UStaticMeshComponent* Station, const FK& K) const;
	UMaterialInterface* Wanted(const FSlot& S, const FK& K) const;
	double KOf(int32 PartIndex, const FK& K) const;
};
