#include "S47StationLook.h"
#include "S47OneStation.h"
#include "S47CalicheLift.h"

#include "Components/BoxComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MaterialShared.h"
#include "RHI.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "S47Look86.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47StationDressing.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47StationLook, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47StationLookLocal
{
	const TCHAR* StationId = TEXT("gasStation");
	FString FilePath() { return FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("gas_look.json"); }

	// GAS-EXPOSURE-20261123 (S47StationLook.h FExposure): the shop's own light, a master and a cvar for each change
	TAutoConsoleVariable<float> CvGasExposure(TEXT("s47.look.GasExposure"), 1.f,
		TEXT("GAS-EXPOSURE-20261123: the Caliche gas station's shop brought down toward Tom's 1980s photographs by its own light (Config/Props/gas_look.json \"exposure\"), 0..1; 0: the shop exactly as before. Freeform only; the camera's exposure, the star sky, the sky and the sun are not touched."));
	TAutoConsoleVariable<float> CvGasLamps(TEXT("s47.look.GasExposure.Lamps"), 1.f,
		TEXT("GAS-EXPOSURE: the shop's ceiling tubes' light and the cooler's lamp at the file's lumens (1) or as before (0), 0..1."));
	TAutoConsoleVariable<float> CvGasColour(TEXT("s47.look.GasExposure.Colour"), 1.f,
		TEXT("GAS-EXPOSURE: the shop's ceiling tubes shine the file's tube_colour (1) or the old, more orange one (0), 0..1."));
	TAutoConsoleVariable<float> CvGasGlow(TEXT("s47.look.GasExposure.Glow"), 1.f,
		TEXT("GAS-EXPOSURE: the tubes' own glow and the cooler's at the file's (1) or as before (0), 0..1."));
	double Unit(float V) { return FMath::IsFinite(V) ? FMath::Clamp(double(V), 0.0, 1.0) : 0.0; }
	// GAS-COOL-20261123 (GAS-STATION-LIFT-02, S47StationLook.h FCool): the shop's cool light and its own photograph, drawn at last
	TAutoConsoleVariable<float> CvGasCool(TEXT("s47.look.GasCool"), 1.f,
		TEXT("GAS-COOL-20261123 (GAS-STATION-LIFT-02): the Caliche gas station's shop toward Tom's 1980s photographs: cool white fluorescent tubes and glow, and the shop's own grade drawn at last (a fixed exposure trim and shoulder after the tone pass, less colour, lifted blacks; Config/Props/gas_look.json \"cool\"), 0..1; 0: exactly as d184. Freeform only; the star sky is never graded (SkyKeep) and the camera's exposure is not touched."));
	TAutoConsoleVariable<float> CvGasCoolLight(TEXT("s47.look.GasCool.Light"), 1.f,
		TEXT("GAS-COOL: every ceiling tube of the gas station (the shop's and the bay's) shines the file's cool white and its glow is tinted to it (1), or as before (0), 0..1."));
	TAutoConsoleVariable<float> CvGasCoolGrade(TEXT("s47.look.GasCool.Grade"), 1.f,
		TEXT("GAS-COOL: the shop's grade drawn at the file's cool values (1: its box given a query-only body so the engine finds the eye in it), or not drawn, as in d184 (0), 0..1."));
	// LOOK-VOLUMES-20261123 (Tom 23 Nov: «ja»): the forecourt's sphere drawn at last (S47StationLook.h); 0: as before, never drawn
	TAutoConsoleVariable<int32> CvPPForecourt(TEXT("s47.look.PPForecourt"), 1,
		TEXT("LOOK-VOLUMES-20261123 (Tom 23 Nov): 1 (default) the Caliche gas station's forecourt grade (Config/Props/gas_look.json \"exterior\": a warm 1980s photograph round the canopy, a 24 m sphere with an 8 m blend) is drawn, its sphere given a query-only body that answers no channel, the star sky kept (SkyKeep); 0: as before (no body: never drawn since UE 5.8). Freeform only."));
	// D323 Caliche AAA Lookdev: real Unreal Filmic Bloom (BM_SOG) + GTAO + contact shadows before M_WebTone
	TAutoConsoleVariable<int32> CvCalicheAAA(TEXT("s47.look.CalicheAAA"), 1,
		TEXT("D323 Caliche AAA Lookdev: 1 enables Unreal BM_SOG bloom (threshold 1.75), shop ambient occlusion (0.40), and contact shadows on shop/canopy lights; 0 reverts to D322 look."));
	bool IsCalicheAAA() { return CvCalicheAAA.GetValueOnGameThread() != 0; }
	void ApplyCalicheAAAVolume(FPostProcessSettings& S, bool bShop, bool bOn, bool bFallbackBloomOverride, double FallbackBloom)
	{
		if (bOn)
		{
			S.bOverride_BloomMethod = true; S.BloomMethod = BM_SOG;
			// D330: keep bloom threshold safely above 1.0 (shop 1.85 / forecourt 1.45) so walls, coolers and painted masonry never bloom-blur.
			S.bOverride_BloomIntensity = true; S.BloomIntensity = bShop ? 0.34f : 0.42f;
			S.bOverride_BloomThreshold = true; S.BloomThreshold = bShop ? 1.85f : 1.45f;
			S.bOverride_BloomSizeScale = true; S.BloomSizeScale = 2.6f;
			if (bShop)
			{
				S.bOverride_AmbientOcclusionIntensity = true; S.AmbientOcclusionIntensity = 0.42f;
				S.bOverride_AmbientOcclusionRadius = true; S.AmbientOcclusionRadius = 48.f;
			}
		}
		else
		{
			S.bOverride_BloomMethod = S.bOverride_BloomThreshold = S.bOverride_BloomSizeScale = false;
			S.bOverride_BloomIntensity = bShop ? bFallbackBloomOverride : false;
			if (bShop && bFallbackBloomOverride) S.BloomIntensity = float(FallbackBloom);
			if (bShop) S.bOverride_AmbientOcclusionIntensity = S.bOverride_AmbientOcclusionRadius = false;
		}
	}
	// (an FString made once: the step asks for the tubes every frame)
	const FString& TubesId() { static const FString Id(TEXT("gasInsideTubes")); return Id; }
	const TCHAR* CoolerName = TEXT("CoolerLit"); // the station model's M_CoolerLit (gas_station.py): the reach-in cooler on the back wall

	// The shop's interior in town metres relative to the station model's pivot (the Blender model's interior_layout.json: town x
	// -26.8..-17.2, y up 5.4455..8.55, z 2066.2..2077.78; the pivot at (-16.656, 3.94, 2064.9075), gas_cosmos.json origin_town).
	// Town x is Unreal x, town z Unreal y, town y (up) Unreal z (S47Three::ToUE); the window and door wall is the +x side.
	constexpr double X0 = -10.144, X1 = -0.544, Y0 = 1.5055, Y1 = 4.61, Z0 = 1.2925, Z1 = 12.8725;
	const FVector Pivot(-16.655942535400392, 3.9399999991059302, 2064.9074993133545);
	// The shop's room, whole (not pulled in from the window), in the model's Unreal terms: gasInsideTubes stands on the same pivot as
	// the station (town.json), so its lamps' places are in these terms too. The bay (z past 13 m, its ceiling 5.5 m up) and the
	// storefront's spill lamps (x past the window wall) are outside it.
	FBox Room()
	{
		FBox B(ForceInit);
		B += S47Three::ToUE(X0, Y0, Z0);
		B += S47Three::ToUE(X1, Y1, Z1);
		return B;
	}
	// A ceiling tube: a lamp in the room shining down (the cooler's shines out of the back wall)
	bool Down(const FVector& Facing) { return Facing.Z < -.7; }
	// The gains drawn at a strength: 1 (the file's light, as before) at 0, the exposure block's values at 1
	struct FGains { float Lamp = 1.f, CoolerLamp = 1.f, Glow = 1.f, CoolerGlow = 1.f, ColourK = 0.f; };
	FGains Gains(const FS47StationLook::FExposure& E, const FS47StationLook::FExposureK& K)
	{
		FGains G;
		G.Lamp = float(FMath::Lerp(1.0, E.Lamps, K.Lamps)); G.CoolerLamp = float(FMath::Lerp(1.0, E.Cooler, K.Lamps));
		G.Glow = float(FMath::Lerp(1.0, E.Glow, K.Glow)); G.CoolerGlow = float(FMath::Lerp(1.0, E.Cooler, K.Glow));
		G.ColourK = float(K.Colour);
		return G;
	}

	// PHOTO-20261207 (LOOK-PLAN L-01, L-02, L-05, L-09; S47StationLook.h FPhoto): s47.look.GasPhoto is the master of every agent's
	// PHOTO part (the shop's lights here, the forecourt, the surfaces elsewhere), so it is found, or made once, never defined twice
	IConsoleVariable* PhotoMaster()
	{
		static IConsoleVariable* V = nullptr;
		if (!V) V = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasPhoto"));
		if (!V) V = IConsoleManager::Get().RegisterConsoleVariable(TEXT("s47.look.GasPhoto"), 1.f,
			TEXT("PHOTO-20261207 (LOOK-PLAN): the Caliche gas station and its shop toward a real 1986 night photograph, the master of every s47.look.GasPhoto.* part, 0..1; 0: exactly as d312. The star sky, global fog and the camera's exposure are not touched."), ECVF_Default);
		return V;
	}
	TAutoConsoleVariable<float> CvPhotoTubeGlow(TEXT("s47.look.GasPhoto.TubeGlow"), 1.f,
		TEXT("PHOTO L-01: the shop's ceiling tubes glow as tubes (their emissive up over exposure.glow, a soft halo along each, a spot on the ceiling round it) (1) or as before (0), 0..1; times s47.look.GasPhoto."));
	TAutoConsoleVariable<float> CvPhotoFixtures(TEXT("s47.look.GasPhoto.Fixtures"), 1.f,
		TEXT("PHOTO L-02: each ceiling tube of the shop a tube-sized source with tighter barn doors (pools under the fixtures, falloff between them, shadows under the shelf edges) and two old tubes off-colour (1), or the file's broad sources (0), 0..1; times s47.look.GasPhoto."));
	TAutoConsoleVariable<float> CvPhotoSpill(TEXT("s47.look.GasPhoto.Spill"), 1.f,
		TEXT("PHOTO L-05: the storefront's spill on the pavement and the side wall down and the tubes' colour (1), or as before (0), 0..1; times s47.look.GasPhoto."));
	TAutoConsoleVariable<float> CvPhotoCooler(TEXT("s47.look.GasPhoto.Cooler"), 1.f,
		TEXT("PHOTO L-09: the back wall cooler the coldest and brightest surface of the room, its glow and lamp up (1), or as before (0), 0..1; times s47.look.GasPhoto."));
	// PHOTO-R3-20261207 (round 3 against the 1986 photo: the room too even, the floor's highlight blown, the tubes not the brightest)
	TAutoConsoleVariable<float> CvPhotoFalloff(TEXT("s47.look.GasPhoto.Falloff"), 1.f,
		TEXT("PHOTO-R3: the shop's light falls off: each ceiling tube reaches less far, Lumen's bounce from them and the cooler's lamp turned down, deeper barn doors, the cooler's lamp shorter, the tubes' glow out of Lumen's scene (gas_look.json photo.shop.falloff): brighter pools under the tubes, darker walls, corners and upper wall (1), or as before (0), 0..1; times s47.look.GasPhoto."));
	TAutoConsoleVariable<float> CvPhotoGrade(TEXT("s47.look.GasPhoto.Grade"), 1.f,
		TEXT("PHOTO-R3: the shop's drawn grade a little more contrast and darker mids (photo.shop.grade; black kept lifted, white under the shoulder) (1), or the cool grade as before (0), 0..1; times s47.look.GasPhoto. Only while s47.look.GasCool's grade draws."));
	TAutoConsoleVariable<float> CvPhotoSpecular(TEXT("s47.look.GasPhoto.Specular"), 1.f,
		TEXT("PHOTO-R3: the shop's ceiling tubes, their ceiling spots and the cooler's lamp with less specular (photo.shop.specular): no blown highlight on the waxed floor (1), or as before (0), 0..1; times s47.look.GasPhoto."));
	// The photo's factors drawn at a strength: 1 each (as before) at 0, the file's at 1
	struct FPhotoGains { float Glow = 1.f, Lumens = 1.f, Spill = 1.f, Cooler = 1.f; };
	FPhotoGains PhotoGains(const FS47StationLook::FPhoto& P, const FS47StationLook::FPhotoK& K)
	{
		FPhotoGains G;
		G.Glow = float(FMath::Lerp(1.0, P.TubeGlow, K.TubeGlow));
		G.Lumens = float(FMath::Lerp(1.0, P.Lumens, K.Fixtures));
		G.Spill = float(FMath::Lerp(1.0, P.SpillGain, K.Spill));
		G.Cooler = float(FMath::Lerp(1.0, P.Cooler, K.Cooler));
		return G;
	}
	// A ceiling tube's source at a strength (cm): the file's at 0; at 1 its long side LongScale of the file's (not under LongMinCm nor
	// over the file's), its short side at most ShortCm; the orientation kept (the long side stays the long side)
	FVector2D FixtureSize(const FS47StationLook::FPhoto& P, double WidthCm, double HeightCm, double K)
	{
		const bool bWide = WidthCm >= HeightCm;
		const double Long = bWide ? WidthCm : HeightCm, Short = bWide ? HeightCm : WidthCm;
		const double NewLong = FMath::Clamp(Long * P.LongScale, FMath::Min(P.LongMinCm, Long), Long), NewShort = FMath::Min(Short, P.ShortCm);
		const double L = FMath::Lerp(Long, NewLong, K), S = FMath::Lerp(Short, NewShort, K);
		return bWide ? FVector2D(L, S) : FVector2D(S, L);
	}
	// A tube's own colour factor at a strength: white at 0 and for every tube the file does not name
	FLinearColor TubeTint(const FS47StationLook::FPhoto& P, int32 Lamp, double K)
	{
		const FVector* T = P.Tints.Find(Lamp);
		if (!T || K <= 0) return FLinearColor::White;
		const FVector V = FMath::Lerp(FVector::OneVector, *T, K);
		return FLinearColor(float(V.X), float(V.Y), float(V.Z), 1.f);
	}
	// PHOTO-R3: a factor at a strength (1 at 0), and a value from the file's toward the photo's
	double Toward(double V, double K) { return FMath::Lerp(1.0, V, FMath::Clamp(K, 0.0, 1.0)); }

	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Default) { double D; return O->TryGetNumberField(K, D) ? D : Default; }
	bool Vec(const TSharedPtr<FJsonObject>& O, const TCHAR* K, FVector& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(K, A) || A->Num() != 3) return false;
		const FVector V((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber());
		if (V.ContainsNaN()) return false;
		Out = V;
		return true;
	}
	bool Here(const FString& Asset) { return !Asset.IsEmpty() && FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Asset)); }
	FString V3(const FVector& V) { return FString::Printf(TEXT("%.3f %.3f %.3f"), V.X, V.Y, V.Z); }

	// One grade's keys (the shop's at the file's top, the forecourt's in "exterior") over the defaults already in L.
	void ReadGrade(const TSharedPtr<FJsonObject>& J, FS47StationLook::FLook& L)
	{
		L.Saturation = Num(J, TEXT("saturation"), L.Saturation);
		L.Contrast = Num(J, TEXT("contrast"), L.Contrast);
		Vec(J, TEXT("gamma"), L.Gamma);
		Vec(J, TEXT("gain"), L.Gain);
		Vec(J, TEXT("offset_shadows"), L.OffsetShadows);
		Vec(J, TEXT("gain_highlights"), L.GainHighlights);
		L.Grain = Num(J, TEXT("grain"), L.Grain);
		L.GrainSize = Num(J, TEXT("grain_size"), L.GrainSize);
		L.Vignette = Num(J, TEXT("vignette"), L.Vignette);
		L.Bloom = Num(J, TEXT("bloom"), L.Bloom);
		J->TryGetBoolField(TEXT("enabled"), L.bEnabled);
		J->TryGetStringField(TEXT("material"), L.Material);
	}

	// Only the grade: the global volume keeps the tone material, the exposure and everything else it sets.
	void Grade(FPostProcessSettings& S, const FS47StationLook::FLook& L, bool bBloom)
	{
		S.bOverride_ColorSaturation = true; S.ColorSaturation = FVector4(FVector(L.Saturation), 1.0);
		S.bOverride_ColorContrast = true; S.ColorContrast = FVector4(FVector(L.Contrast), 1.0);
		S.bOverride_ColorGamma = true; S.ColorGamma = FVector4(L.Gamma, 1.0);
		S.bOverride_ColorGain = true; S.ColorGain = FVector4(L.Gain, 1.0);
		S.bOverride_ColorOffsetShadows = true; S.ColorOffsetShadows = FVector4(L.OffsetShadows, 0.0);
		S.bOverride_ColorGainHighlights = true; S.ColorGainHighlights = FVector4(L.GainHighlights, 1.0);
		S.bOverride_FilmGrainIntensity = true; S.FilmGrainIntensity = float(L.Grain);
		// (grain_size: this engine has no live grain size setting, FilmGrainTexelSize is deprecated; kept in the file for the look material)
		S.bOverride_VignetteIntensity = true; S.VignetteIntensity = float(L.Vignette);
		if (bBloom) { S.bOverride_BloomIntensity = true; S.BloomIntensity = float(L.Bloom); }
	}

	// GAS-COOL-20261123: a grade written to the look material's instance, with the sky kept or not (M_StationLook's SkyKeep, 0 its default)
	void WriteLook(UMaterialInstanceDynamic* Mid, const FS47StationLook::FLook& L, double SkyKeep)
	{
		Mid->SetScalarParameterValue(TEXT("Saturation"), float(L.Saturation));
		Mid->SetScalarParameterValue(TEXT("Contrast"), float(L.Contrast));
		Mid->SetVectorParameterValue(TEXT("Gamma"), FLinearColor(L.Gamma));
		Mid->SetVectorParameterValue(TEXT("Gain"), FLinearColor(L.Gain));
		Mid->SetVectorParameterValue(TEXT("OffsetShadows"), FLinearColor(L.OffsetShadows));
		Mid->SetVectorParameterValue(TEXT("GainHighlights"), FLinearColor(L.GainHighlights));
		Mid->SetScalarParameterValue(TEXT("Grain"), float(L.Grain));
		Mid->SetScalarParameterValue(TEXT("GrainSize"), float(L.GrainSize));
		Mid->SetScalarParameterValue(TEXT("Vignette"), float(L.Vignette));
		Mid->SetScalarParameterValue(TEXT("SkyKeep"), float(SkyKeep));
	}
	FLinearColor Lin(const FVector& V) { return FLinearColor(float(V.X), float(V.Y), float(V.Z), 1.f); }

	// The look material, if here: a post-process material after the tone pass with the grade's values as parameters.
	UMaterialInstanceDynamic* LookMaterial(UObject* Owner, FPostProcessSettings& S, const FS47StationLook::FLook& L)
	{
		UMaterialInterface* Mat = Here(L.Material) ? LoadObject<UMaterialInterface>(nullptr, *L.Material) : nullptr;
		if (!Mat) return nullptr;
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Mat, Owner);
		Mid->SetScalarParameterValue(TEXT("Saturation"), float(L.Saturation));
		Mid->SetScalarParameterValue(TEXT("Contrast"), float(L.Contrast));
		Mid->SetVectorParameterValue(TEXT("Gamma"), FLinearColor(L.Gamma));
		Mid->SetVectorParameterValue(TEXT("Gain"), FLinearColor(L.Gain));
		Mid->SetVectorParameterValue(TEXT("OffsetShadows"), FLinearColor(L.OffsetShadows));
		Mid->SetVectorParameterValue(TEXT("GainHighlights"), FLinearColor(L.GainHighlights));
		Mid->SetScalarParameterValue(TEXT("Grain"), float(L.Grain));
		Mid->SetScalarParameterValue(TEXT("GrainSize"), float(L.GrainSize));
		Mid->SetScalarParameterValue(TEXT("Vignette"), float(L.Vignette));
		S.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Mid));
		return Mid;
	}
	// FORECOURT-HANDOVER-20261123: a volume's entry for its look material (LookMaterial adds one), or null
	FWeightedBlendable* BlendableOf(UPostProcessComponent* P, const UObject* Mid)
	{
		if (!P || !Mid) return nullptr;
		for (FWeightedBlendable& B : P->Settings.WeightedBlendables.Array)
			if (B.Object.Get() == Mid) return &B;
		return nullptr;
	}

	// One plain actor: a shape as its root (the volume's bounds), hung under the station's mesh in the model's own terms, as the
	// shop's Cosmos props are, and the post-process component under the shape, which takes it as its bounds.
	AActor* SpawnVolume(UWorld* World, const TCHAR* Tag, int32 Builds)
	{
		FActorSpawnParameters SP;
		SP.Name = MakeUniqueObjectName(World, AActor::StaticClass(), *FString::Printf(TEXT("S47StationLook%s_%d"), Tag, Builds));
		SP.ObjectFlags |= RF_Transient;
		return World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, SP);
	}
	UPostProcessComponent* Volume(AActor* A, UShapeComponent* Shape, UStaticMeshComponent* Station, const FVector& Centre, double Priority, double BlendCm)
	{
		Shape->SetMobility(EComponentMobility::Movable);
		Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Shape->SetGenerateOverlapEvents(false);
		A->SetRootComponent(Shape);
		Shape->RegisterComponent();
		Shape->AttachToComponent(Station, FAttachmentTransformRules::KeepRelativeTransform);
		Shape->SetRelativeTransform(FTransform(FRotator::ZeroRotator, Centre, FVector::OneVector));
		UPostProcessComponent* P = NewObject<UPostProcessComponent>(A, TEXT("Look"));
		P->SetupAttachment(Shape);
		P->bUnbound = false;
		P->bEnabled = true;
		P->Priority = float(Priority);
		P->BlendRadius = float(BlendCm);
		P->BlendWeight = 1.f;
		return P;
	}

	// Whether the game's global volume replaces Unreal's tonemapper (M_WebTone): then the engine draws no colour grading, grain or
	// vignette from any volume's settings, and only a look material shows the grade.
	bool TonemapperReplaced(const AS47Web* W)
	{
		const FPostProcessSettings* G = W ? W->GetGraphicsPostProcess() : nullptr;
		if (!G) return false;
		for (const FWeightedBlendable& B : G->WeightedBlendables.Array)
			if (const UMaterialInterface* Mat = Cast<UMaterialInterface>(B.Object.Get()))
				if (Mat->GetBlendableLocation(Mat->GetMaterial()) == BL_ReplacingTonemapper) return true;
		return false;
	}
	const TCHAR* Drawn(bool bMaterial, bool bReplaced)
	{
		return bMaterial ? TEXT("look material on") : bReplaced ? TEXT("no look material and the tone pass replaces Unreal's tonemapper: the grade is set but not drawn yet")
			: TEXT("no look material, Unreal's tonemapper draws the grade");
	}
}
namespace SSL = S47StationLookLocal;

// (11 Nov, while the look did not show in the game's pictures) a one-time report some seconds after the build: whether the look
// material's shaders are ready for this platform, and whether the shop's volume holds the camera; one Display line, no behaviour.
static TWeakObjectPtr<UMaterialInstanceDynamic> GS47LookMid;
static double GS47LookBuiltAt = -1.0;
static bool GS47LookReported = false;
// LOOK-VOLUMES-20261123: the forecourt's volume as last built, for F10 and the self-test (FS47StationLook::Forecourt)
static TWeakObjectPtr<UPostProcessComponent> GS47OutVolume;
static TWeakObjectPtr<USphereComponent> GS47OutSphere;
static TWeakObjectPtr<UMaterialInstanceDynamic> GS47OutMid;
static bool GS47OutAlive = false;
// FORECOURT-HANDOVER-20261123: the shop's volume and box as last built, for F10 and the self-test (FS47StationLook::HandOver)
static TWeakObjectPtr<UPostProcessComponent> GS47ShopVolume;
static TWeakObjectPtr<UBoxComponent> GS47ShopBox;

double FS47StationLook::EngineWeightAt(double BlendWeight, double BlendRadius, double Distance)
{
	// World.cpp DoPostProcessVolume for a bounded volume, in its floats: no distance (FLT_MAX, NaN, negative) or past the blend gives
	// 0; inside the blend the weight falls off with the distance (a blend under 1 cm: a hard edge)
	float W = FMath::Clamp(float(BlendWeight), 0.f, 1.f);
	const float D = float(Distance), R = float(BlendRadius);
	if (!(D >= 0.f) || D > R) return 0;
	if (R >= 1.f) W *= 1.f - D / R;
	return FMath::Clamp(W, 0.f, 1.f);
}

double FS47StationLook::EngineWeight(UPostProcessComponent* P, const FVector& EyeUE)
{
	// The component's fields, as its GetProperties gives them (not called: it uses GetPostProcessBounds, which the engine does not
	// export); bounded through its parent primitive (none of the game's volumes has a VolumeBoundsMesh), else the whole world
	if (!P || !P->bEnabled || !P->ShouldRender()) return 0;
	const float W = FMath::Clamp(P->BlendWeight, 0.f, 1.f);
	if (P->bUnbound || !Cast<UPrimitiveComponent>(P->GetAttachParent())) return W;
	float D = 0.f;
	P->EncompassesPoint(EyeUE, 0.f, &D);
	return EngineWeightAt(W, P->BlendRadius, D);
}

double FS47StationLook::ForecourtShare(double ShopWeight)
{
	return 1.0 - (FMath::IsFinite(ShopWeight) ? FMath::Clamp(ShopWeight, 0.0, 1.0) : 0.0);
}

FS47StationLook::FHandOver FS47StationLook::HandOver(const FVector& EyeUE)
{
	FHandOver H;
	UPostProcessComponent* Shop = GS47ShopVolume.Get();
	UPostProcessComponent* Fore = GS47OutVolume.Get();
	H.bShop = Shop != nullptr;
	H.bForecourt = Fore != nullptr;
	H.Shop = EngineWeight(Shop, EyeUE);
	H.Forecourt = EngineWeight(Fore, EyeUE);
	// (as SceneView.cpp OverridePostProcessSettings weighs a blendable: its own weight, at most 1, times the volume's; none: nothing)
	const FWeightedBlendable* B = SSL::BlendableOf(Fore, GS47OutMid.Get());
	H.Share = B ? double(B->Weight) : 0.0;
	H.ForecourtDrawn = FMath::Max(0.0, FMath::Min(1.0, H.Share) * H.Forecourt);
	return H;
}

void FS47StationLook::GiveBody(UPrimitiveComponent* Shape, bool bBody)
{
	if (!Shape) return;
	// (GAS-COOL-20261123's fix, shared: S47StationLook.h's note on UE 5.8's EncompassesPoint)
	const ECollisionEnabled::Type Want = bBody ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision;
	if (Shape->GetCollisionEnabled() == Want) return;
	Shape->SetCanEverAffectNavigation(false);
	Shape->SetGenerateOverlapEvents(false);
	Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
	Shape->SetCollisionEnabled(Want);
	Shape->RecreatePhysicsState();
}

FS47StationLook::FVolumeState FS47StationLook::StateOf(UPostProcessComponent* P, const UPrimitiveComponent* Shape, const UMaterialInstanceDynamic* Mid, const FVector& EyeUE)
{
	FVolumeState S;
	S.bBuilt = P && Shape;
	if (!S.bBuilt) return S;
	S.bBody = Shape->BodyInstance.IsValidBodyInstance();
	float Keep = 0.f;
	if (Mid && Mid->GetScalarParameterValue(FName(TEXT("SkyKeep")), Keep)) S.SkyKeep = Keep;
	float Dist = -1.f;
	S.bEyeIn = P->EncompassesPoint(EyeUE, 0.f, &Dist) && Dist <= 0.f;
	S.Distance = Dist;
	return S;
}

void FS47StationLook::SetForecourt(bool bAlive)
{
	SSL::CvPPForecourt.AsVariable()->Set(bAlive ? 1 : 0, ECVF_SetByConsole);
}

bool FS47StationLook::ForecourtWanted()
{
	return SSL::CvPPForecourt.GetValueOnGameThread() != 0;
}

FS47StationLook::FVolumeState FS47StationLook::Forecourt(const FVector& EyeUE)
{
	FVolumeState S = StateOf(GS47OutVolume.Get(), GS47OutSphere.Get(), GS47OutMid.Get(), EyeUE);
	S.bAlive = S.bBuilt && GS47OutAlive;
	return S;
}

FS47StationLook::FExposureK FS47StationLook::ExposureStrength()
{
	const double Master = SSL::Unit(SSL::CvGasExposure.GetValueOnGameThread());
	FExposureK K;
	K.Lamps = Master * SSL::Unit(SSL::CvGasLamps.GetValueOnGameThread());
	K.Colour = Master * SSL::Unit(SSL::CvGasColour.GetValueOnGameThread());
	K.Glow = Master * SSL::Unit(SSL::CvGasGlow.GetValueOnGameThread());
	return K;
}

void FS47StationLook::SetExposureMaster(double V)
{
	SSL::CvGasExposure.AsVariable()->Set(float(FMath::IsFinite(V) ? FMath::Clamp(V, 0.0, 1.0) : 1.0), ECVF_SetByConsole);
}

bool FS47StationLook::ToggleExposure()
{
	const bool bOn = SSL::Unit(SSL::CvGasExposure.GetValueOnGameThread()) <= 0;
	SetExposureMaster(bOn ? 1.0 : 0.0);
	return bOn;
}

// GAS-COOL-20261123: the cool block's grade (gas_look.json "cool"; these are its values). Fitted on d184's two pictures against Tom's
// two targets (the pictures taken back through Carpenter and M_WebTone's ACES fit to the scene's light, the tubes' colour changed, then
// this grade, with M_StationLook's own HLSL): the middle about (122-131, 94-96, 63-68) against the targets' (130-134, 93-103, 61-80),
// the 95th percentile about (200-206, 188-193, 163-172) against (200-223, 186-208, 175-197), white no higher than about 215.
FS47StationLook::FLook FS47StationLook::FCool::Defaults()
{
	FLook L;
	L.Saturation = .88; L.Contrast = .92;
	L.Gamma = FVector(1.04);
	L.Gain = FVector(1, .99, .95);               // warm in the mids, as daylight film under tubes and old paint
	L.OffsetShadows = FVector(.010, .010, .008);  // lifted blacks, a little warm
	L.GainHighlights = FVector(.86, .87, .90);    // the shoulder: white about .86 of itself and neutral (the tubes white, nothing blown)
	L.Grain = .35; L.GrainSize = 1.5; L.Vignette = .15; L.Bloom = 0;
	L.Material.Empty(); // (the shop's volume keeps the file's material; this grade is written to it)
	return L;
}

FS47StationLook::FCoolK FS47StationLook::CoolStrength()
{
	const double Master = SSL::Unit(SSL::CvGasCool.GetValueOnGameThread());
	FCoolK K;
	K.Light = Master * SSL::Unit(SSL::CvGasCoolLight.GetValueOnGameThread());
	K.Grade = Master * SSL::Unit(SSL::CvGasCoolGrade.GetValueOnGameThread());
	return K;
}

void FS47StationLook::SetCoolMaster(double V)
{
	SSL::CvGasCool.AsVariable()->Set(float(FMath::IsFinite(V) ? FMath::Clamp(V, 0.0, 1.0) : 1.0), ECVF_SetByConsole);
}

bool FS47StationLook::ToggleCool()
{
	const bool bOn = SSL::Unit(SSL::CvGasCool.GetValueOnGameThread()) <= 0;
	SetCoolMaster(bOn ? 1.0 : 0.0);
	return bOn;
}

FS47StationLook::FLook FS47StationLook::CoolGradeAt(const FCool& C, double K)
{
	// from the identity (M_StationLook's defaults: nothing changed) to the cool grade
	const double T = FMath::IsFinite(K) ? FMath::Clamp(K, 0.0, 1.0) : 0.0;
	const FLook& G = C.Grade;
	FLook L = G;
	L.Saturation = FMath::Lerp(1.0, G.Saturation, T);
	L.Contrast = FMath::Lerp(1.0, G.Contrast, T);
	L.Gamma = FMath::Lerp(FVector::OneVector, G.Gamma, T);
	L.Gain = FMath::Lerp(FVector::OneVector, G.Gain, T);
	L.OffsetShadows = G.OffsetShadows * T;
	L.GainHighlights = FMath::Lerp(FVector::OneVector, G.GainHighlights, T);
	L.Grain = G.Grain * T;
	L.Vignette = G.Vignette * T;
	return L;
}

// PHOTO-20261207: the photo block's defaults (gas_look.json "photo"."shop"; these are its values). Two old tubes off-colour, as a
// shop's tubes are never all one batch: lamp 2 (over the middle aisle, the one whose lumens already sag, "flicker" .6) a little rosy
// (less green, a little bluer), lamp 5 (by the back wall) a little greener; on the cool white [.96, .99, .91] they give [.960, .962,
// .921] and [.946, .990, .883]: green still on top, red and blue within .08 (the D311 lesson: the warmth is never in the tubes).
FS47StationLook::FPhoto FS47StationLook::FPhoto::Defaults()
{
	FPhoto P;
	P.Tints.Add(2, FVector(1.0, .972, 1.012));
	P.Tints.Add(5, FVector(.985, 1.0, .97));
	return P;
}

FS47StationLook::FPhotoK FS47StationLook::PhotoStrength()
{
	IConsoleVariable* V = SSL::PhotoMaster();
	const double Master = V ? SSL::Unit(V->GetFloat()) : 1.0;
	FPhotoK K;
	K.TubeGlow = Master * SSL::Unit(SSL::CvPhotoTubeGlow.GetValueOnGameThread());
	K.Fixtures = Master * SSL::Unit(SSL::CvPhotoFixtures.GetValueOnGameThread());
	K.Spill = Master * SSL::Unit(SSL::CvPhotoSpill.GetValueOnGameThread());
	K.Cooler = Master * SSL::Unit(SSL::CvPhotoCooler.GetValueOnGameThread());
	K.Falloff = Master * SSL::Unit(SSL::CvPhotoFalloff.GetValueOnGameThread());
	K.Grade = Master * SSL::Unit(SSL::CvPhotoGrade.GetValueOnGameThread());
	K.Specular = Master * SSL::Unit(SSL::CvPhotoSpecular.GetValueOnGameThread());
	return K;
}

void FS47StationLook::SetPhotoMaster(double V)
{
	if (IConsoleVariable* C = SSL::PhotoMaster()) C->Set(float(FMath::IsFinite(V) ? FMath::Clamp(V, 0.0, 1.0) : 1.0), ECVF_SetByConsole);
}

double FS47StationLook::FixtureReach(const FPhoto& P, int32 Lamp, double FileCm, double K)
{
	const double T = FMath::IsFinite(K) ? FMath::Clamp(K, 0.0, 1.0) : 0.0;
	if (T <= 0 || !FMath::IsFinite(FileCm) || FileCm <= 0) return FileCm;
	const double* M = P.ReachM.Find(Lamp);
	const double Want = M ? *M * 100.0 : FileCm * P.ReachScale;
	const double Target = FMath::Clamp(FMath::IsFinite(Want) ? Want : FileCm, FMath::Min(MinReachCm, FileCm), FileCm);
	return FMath::Lerp(FileCm, Target, T);
}

FS47StationLook::FLook FS47StationLook::PhotoGrade(const FLook& G, const FPhoto& P, double K)
{
	const double T = FMath::IsFinite(K) ? FMath::Clamp(K, 0.0, 1.0) : 0.0;
	if (T <= 0) return G;
	FLook L = G;
	L.Contrast = G.Contrast * SSL::Toward(P.GradeContrast, T);
	L.Gamma = G.Gamma * SSL::Toward(P.GradeGamma, T);
	return L;
}

double FS47StationLook::GlowCap(double K)
{
	return FMath::Lerp(1.0, MaxPhotoGlow, FMath::IsFinite(K) ? FMath::Clamp(K, 0.0, 1.0) : 0.0);
}

bool FS47StationLook::TogglePhoto()
{
	IConsoleVariable* C = SSL::PhotoMaster();
	const bool bNowOn = !C || SSL::Unit(C->GetFloat()) <= 0;
	SetPhotoMaster(bNowOn ? 1.0 : 0.0);
	return bNowOn;
}

bool FS47StationLook::ReadPhoto(FPhoto& Out, FString* Error)
{
	Out = FPhoto::Defaults();
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *SSL::FilePath())) { if (Error) *Error = TEXT("no Config/Props/gas_look.json"); return false; }
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) { if (Error) *Error = TEXT("gas_look.json does not read"); return false; }
	const TSharedPtr<FJsonObject>* Ph = nullptr;
	const TSharedPtr<FJsonObject>* Sh = nullptr;
	if (!J->TryGetObjectField(TEXT("photo"), Ph) || !Ph || !Ph->IsValid() || !(*Ph)->TryGetObjectField(TEXT("shop"), Sh) || !Sh || !Sh->IsValid()) return true; // (the defaults)
	const TSharedPtr<FJsonObject>& S = *Sh;
	FPhoto P = FPhoto::Defaults();
	P.TubeGlow = SSL::Num(S, TEXT("tube_glow"), P.TubeGlow);
	P.HaloShare = SSL::Num(S, TEXT("halo_share"), P.HaloShare);
	P.HaloSizeM = SSL::Num(S, TEXT("halo_size_m"), P.HaloSizeM);
	P.HaloStepM = SSL::Num(S, TEXT("halo_step_m"), P.HaloStepM);
	P.CeilingCd = SSL::Num(S, TEXT("ceiling_cd"), P.CeilingCd);
	P.CeilingReachM = SSL::Num(S, TEXT("ceiling_reach_m"), P.CeilingReachM);
	const TSharedPtr<FJsonObject>* Fx = nullptr;
	if (S->TryGetObjectField(TEXT("fixtures"), Fx) && Fx && Fx->IsValid())
	{
		P.LongScale = SSL::Num(*Fx, TEXT("long_scale"), P.LongScale);
		P.LongMinCm = SSL::Num(*Fx, TEXT("long_min_cm"), P.LongMinCm);
		P.ShortCm = SSL::Num(*Fx, TEXT("short_cm"), P.ShortCm);
		P.Barn = SSL::Num(*Fx, TEXT("barn"), P.Barn);
		P.Lumens = SSL::Num(*Fx, TEXT("lumens"), P.Lumens);
		const TSharedPtr<FJsonObject>* Ti = nullptr;
		if ((*Fx)->TryGetObjectField(TEXT("tints"), Ti) && Ti && Ti->IsValid())
		{
			P.Tints.Reset();
			for (const auto& KV : (*Ti)->Values)
			{
				const FString Key(KV.Key);
				FVector V;
				if (Key.IsNumeric() && SSL::Vec(*Ti, *Key, V)) P.Tints.Add(FCString::Atoi(*Key), V);
			}
		}
	}
	const TSharedPtr<FJsonObject>* Sp = nullptr;
	if (S->TryGetObjectField(TEXT("spill"), Sp) && Sp && Sp->IsValid()) P.SpillGain = SSL::Num(*Sp, TEXT("gain"), P.SpillGain);
	P.Cooler = SSL::Num(S, TEXT("cooler"), P.Cooler);
	// PHOTO-R3: the falloff, the grade's nudge and the lights' specular
	const TSharedPtr<FJsonObject>* Fo = nullptr;
	if (S->TryGetObjectField(TEXT("falloff"), Fo) && Fo && Fo->IsValid())
	{
		P.ReachScale = SSL::Num(*Fo, TEXT("reach_scale"), P.ReachScale);
		P.Indirect = SSL::Num(*Fo, TEXT("indirect"), P.Indirect);
		P.BarnLengthCm = SSL::Num(*Fo, TEXT("barn_length_cm"), P.BarnLengthCm);
		P.CoolerReachScale = SSL::Num(*Fo, TEXT("cooler_reach_scale"), P.CoolerReachScale);
		(*Fo)->TryGetBoolField(TEXT("tube_gi"), P.bTubeGi);
		const TSharedPtr<FJsonObject>* Rm = nullptr;
		if ((*Fo)->TryGetObjectField(TEXT("reach_m"), Rm) && Rm && Rm->IsValid())
		{
			P.ReachM.Reset();
			for (const auto& KV : (*Rm)->Values)
			{
				const FString Key(KV.Key);
				double V = 0;
				if (Key.IsNumeric() && KV.Value.IsValid() && KV.Value->TryGetNumber(V) && FMath::IsFinite(V)) P.ReachM.Add(FCString::Atoi(*Key), V);
			}
		}
	}
	const TSharedPtr<FJsonObject>* Gr = nullptr;
	if (S->TryGetObjectField(TEXT("grade"), Gr) && Gr && Gr->IsValid())
	{
		P.GradeContrast = SSL::Num(*Gr, TEXT("contrast"), P.GradeContrast);
		P.GradeGamma = SSL::Num(*Gr, TEXT("gamma"), P.GradeGamma);
	}
	const TSharedPtr<FJsonObject>* Sc = nullptr;
	if (S->TryGetObjectField(TEXT("specular"), Sc) && Sc && Sc->IsValid())
	{
		P.TubeSpecular = SSL::Num(*Sc, TEXT("tubes"), P.TubeSpecular);
		P.CoolerSpecular = SSL::Num(*Sc, TEXT("cooler"), P.CoolerSpecular);
	}
	Out = P;
	return true;
}

bool FS47StationLook::ReadFile(FLook& Out, FOutside& Outside, FString* Error, FExposure* Exposure, FCool* Cool)
{
	auto Fail = [&](const FString& Why) { if (Error) *Error = Why; return false; };
	// the forecourt's defaults, off until the file says so
	FOutside O;
	O.Grade.bEnabled = false;
	O.Grade.Saturation = .88; O.Grade.Contrast = .94;
	O.Grade.Gain = FVector(1, .97, .9);
	O.Grade.OffsetShadows = FVector(.008, .008, .007);
	O.Grade.GainHighlights = FVector(.95, .95, .95);
	O.Grade.Grain = .22; O.Grade.Vignette = .32;
	Outside = O;
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *SSL::FilePath())) return Fail(TEXT("no Config/Props/gas_look.json"));
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return Fail(TEXT("gas_look.json does not read"));
	FLook L; // the defaults; written to Out only when the whole file reads
	SSL::ReadGrade(J, L);
	L.BlendCm = SSL::Num(J, TEXT("blend_cm"), L.BlendCm);
	L.Priority = SSL::Num(J, TEXT("priority"), L.Priority);
	L.WindowInsetCm = SSL::Num(J, TEXT("window_inset_cm"), L.WindowInsetCm);
	Out = L;
	const TSharedPtr<FJsonObject>* Ext = nullptr;
	if (J->TryGetObjectField(TEXT("exterior"), Ext) && Ext && Ext->IsValid())
	{
		SSL::ReadGrade(*Ext, O.Grade);
		SSL::Vec(*Ext, TEXT("centre"), O.Centre);
		O.RadiusM = SSL::Num(*Ext, TEXT("radius_m"), O.RadiusM);
		O.BlendM = SSL::Num(*Ext, TEXT("blend_m"), O.BlendM);
		O.SkyKeep = SSL::Num(*Ext, TEXT("sky_keep"), O.SkyKeep); // LOOK-VOLUMES-20261123
		Outside = O;
	}
	const TSharedPtr<FJsonObject>* Ex = nullptr;
	if (Exposure && J->TryGetObjectField(TEXT("exposure"), Ex) && Ex && Ex->IsValid())
	{
		FExposure E; // the defaults under what the file has
		E.Lamps = SSL::Num(*Ex, TEXT("lamps"), E.Lamps);
		E.Glow = SSL::Num(*Ex, TEXT("glow"), E.Glow);
		E.Cooler = SSL::Num(*Ex, TEXT("cooler"), E.Cooler);
		SSL::Vec(*Ex, TEXT("tube_colour"), E.TubeColour);
		*Exposure = E;
	}
	const TSharedPtr<FJsonObject>* Co = nullptr;
	if (Cool && J->TryGetObjectField(TEXT("cool"), Co) && Co && Co->IsValid())
	{
		FCool C; // the defaults under what the file has
		SSL::Vec(*Co, TEXT("tube_colour"), C.TubeColour);
		SSL::Vec(*Co, TEXT("glow_tint"), C.GlowTint);
		SSL::ReadGrade(*Co, C.Grade);
		C.SkyKeep = SSL::Num(*Co, TEXT("sky_keep"), C.SkyKeep);
		*Cool = C;
	}
	return true;
}

void FS47StationLook::BoxOf(const FLook& L, FVector& Min, FVector& Max)
{
	Min = S47Three::ToUE(SSL::X0, SSL::Y0, SSL::Z0);
	Max = S47Three::ToUE(SSL::X1, SSL::Y1, SSL::Z1);
	Max.X -= L.WindowInsetCm; // in from the window and door wall, so the blend does not reach the pavement
}

void FS47StationLook::SetOn(bool bEnable)
{
	if (bEnable == bOn) return;
	bOn = bEnable;
	if (UPostProcessComponent* P = Volume.Get()) P->bEnabled = bEnable;
	if (UPostProcessComponent* P = OutVolume.Get()) P->bEnabled = bEnable;
}

void FS47StationLook::Build(UStaticMeshComponent* Station)
{
	BuiltFor = Station;
	AS47Web* W = M ? M->Web.Get() : nullptr;
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	if (AActor* Old = Actor.Get()) Old->Destroy();
	if (AActor* Old = OutActor.Get()) Old->Destroy();
	Actor = nullptr; OutActor = nullptr;
	Volume = nullptr; OutVolume = nullptr;
	OutSphere = nullptr; OutMid = nullptr; ForecourtApplied = -1; ForecourtFor = nullptr; bEyeInOut = false; // LOOK-VOLUMES-20261123
	GS47OutVolume = nullptr; GS47OutSphere = nullptr; GS47OutMid = nullptr; GS47OutAlive = false;
	GS47ShopVolume = nullptr; GS47ShopBox = nullptr; HandOverState = 0; // FORECOURT-HANDOVER-20261123
	bOn = true;

	FLook L;
	FOutside Out;
	FString Error;
	Exposure = FExposure();
	Cool = FCool();
	if (!ReadFile(L, Out, &Error, &Exposure, &Cool)) UE_LOG(LogS47StationLook, Warning, TEXT("S47: station look: %s, the defaults stand"), *Error);
	// GAS-COOL-20261123: the file's own grade (given back to the material at strength 0) and the cool grade, drawn at the next step (StepCool)
	FileGrade = L;
	Outside = Out; // LOOK-VOLUMES-20261123: its SkyKeep, given at the next step (StepForecourt)
	LookBox = nullptr; LookMid = nullptr;
	CoolGradeApplied = -1; CoolFor = nullptr; bEyeIn = false;
	{
		const FCoolK C = CoolStrength();
		const FLook& G = Cool.Grade;
		UE_LOG(LogS47StationLook, Display, TEXT("S47: station look cool: the ceiling tubes shine %s, their glow tinted %s; the shop's grade drawn: saturation %.2f contrast %.2f gamma %s gain %s shadows +%s highlights %s grain %.2f vignette %.2f, the sky kept (SkyKeep %.0f); drawn at light %.2f grade %.2f (s47.look.GasCool)"),
			*SSL::V3(Cool.TubeColour), *SSL::V3(Cool.GlowTint), G.Saturation, G.Contrast, *SSL::V3(G.Gamma), *SSL::V3(G.Gain), *SSL::V3(G.OffsetShadows), *SSL::V3(G.GainHighlights), G.Grain, G.Vignette, Cool.SkyKeep, C.Light, C.Grade);
	}
	// PHOTO-20261207: the shop's photo lights, given at the next step (StepExposure, StepPhoto)
	{
		FString PhotoError;
		if (!ReadPhoto(Photo, &PhotoError)) UE_LOG(LogS47StationLook, Warning, TEXT("S47: station look photo: %s, the defaults stand"), *PhotoError);
		const FPhotoK K = PhotoStrength();
		FString Tints;
		for (const TPair<int32, FVector>& T : Photo.Tints) Tints += FString::Printf(TEXT(" lamp %d x%s;"), T.Key, *SSL::V3(T.Value));
		UE_LOG(LogS47StationLook, Display, TEXT("S47: station look photo: at 0 the shop's lights exactly as d312; at 1 the tubes' glow x%.2f with halos (%.2f of the glow, %.2f m, every %.2f m) and ceiling spots (%.1f cd, %.1f m), each ceiling tube a source of its long side x%.2f (at least %.0f cm) by at most %.0f cm, barn %.0f, lumens x%.2f, tints:%s the storefront's spill x%.2f in the tubes' colour, the cooler x%.2f; drawn at tube glow %.2f fixtures %.2f spill %.2f cooler %.2f (s47.look.GasPhoto)"),
			Photo.TubeGlow, Photo.HaloShare, Photo.HaloSizeM, Photo.HaloStepM, Photo.CeilingCd, Photo.CeilingReachM, Photo.LongScale, Photo.LongMinCm, Photo.ShortCm, Photo.Barn, Photo.Lumens,
			Tints.IsEmpty() ? TEXT(" none;") : *Tints, Photo.SpillGain, Photo.Cooler, K.TubeGlow, K.Fixtures, K.Spill, K.Cooler);
		FString Reaches;
		for (const TPair<int32, double>& R : Photo.ReachM) Reaches += FString::Printf(TEXT(" lamp %d %.1f m;"), R.Key, R.Value);
		UE_LOG(LogS47StationLook, Display, TEXT("S47: station look photo r3: at 0 as d312 (and as round 2); at 1 the tubes' glow may reach x%.1f of the file's (now x%.2f), falloff: shop tubes' reach x%.2f (at least %.0f cm; per lamp:%s) barn doors %.0f cm deep, bounce x%.2f, the cooler's lamp reach x%.2f, the tubes %s Lumen's scene; grade contrast x%.3f gamma x%.3f; specular tubes x%.2f cooler x%.2f; drawn at falloff %.2f grade %.2f specular %.2f (s47.look.GasPhoto .Falloff .Grade .Specular)"),
			MaxPhotoGlow, Exposure.Glow * Photo.TubeGlow, Photo.ReachScale, MinReachCm, Reaches.IsEmpty() ? TEXT(" none;") : *Reaches, Photo.BarnLengthCm, Photo.Indirect, Photo.CoolerReachScale,
			Photo.bTubeGi ? TEXT("kept in") : TEXT("out of"), Photo.GradeContrast, Photo.GradeGamma, Photo.TubeSpecular, Photo.CoolerSpecular, K.Falloff, K.Grade, K.Specular);
	}
	// GAS-EXPOSURE-20261123: given to this station's lamps and cooler at the next step (StepExposure)
	bAppliedOnce = false;
	{
		const FExposureK K = ExposureStrength();
		UE_LOG(LogS47StationLook, Display, TEXT("S47: station look exposure: the shop's ceiling tubes at %.2f of their lumens shining %s, their glow %.2f, the cooler %.2f; drawn at lamps %.2f colour %.2f glow %.2f (s47.look.GasExposure); the camera's exposure and the sky untouched"),
			Exposure.Lamps, *SSL::V3(Exposure.TubeColour), Exposure.Glow, Exposure.Cooler, K.Lamps, K.Colour, K.Glow);
	}
	const bool bReplaced = SSL::TonemapperReplaced(W);
	const int32 BuildN = Builds++;

	// the shop: a box on the room
	if (!L.bEnabled) { UE_LOG(LogS47StationLook, Display, TEXT("S47: station look: the shop's grade off in gas_look.json")); }
	else if (AActor* A = SSL::SpawnVolume(World, TEXT(""), BuildN))
	{
		FVector Min, Max;
		BoxOf(L, Min, Max);
		UBoxComponent* Box = NewObject<UBoxComponent>(A, TEXT("LookBox"));
		Box->SetBoxExtent(FVector((Max - Min) * .5), false);
		UPostProcessComponent* P = SSL::Volume(A, Box, Station, (Min + Max) * .5, L.Priority, L.BlendCm);
		UMaterialInstanceDynamic* Mid = SSL::LookMaterial(A, P->Settings, L);
		if (!Mid || bReplaced) SSL::Grade(P->Settings, L, true);
		P->RegisterComponent();
		Actor = A;
		Volume = P;
		LookBox = Box; LookMid = Mid; // GAS-COOL-20261123
		GS47ShopVolume = P; GS47ShopBox = Box; // FORECOURT-HANDOVER-20261123
		GS47LookMid = Mid;
		GS47LookBuiltAt = FPlatformTime::Seconds();
		GS47LookReported = false;
		UE_LOG(LogS47StationLook, Display,
			TEXT("S47: station look: saturation %.2f contrast %.2f gamma %s gain %s shadows +%s highlights %s grain %.2f (size %.2f) vignette %.2f bloom %.2f, blend %.0f cm, priority %.0f; box x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f cm from the station's pivot (window wall pulled in %.0f cm); %s"),
			L.Saturation, L.Contrast, *SSL::V3(L.Gamma), *SSL::V3(L.Gain), *SSL::V3(L.OffsetShadows), *SSL::V3(L.GainHighlights), L.Grain, L.GrainSize, L.Vignette, L.Bloom,
			L.BlendCm, L.Priority, Min.X, Max.X, Min.Y, Max.Y, Min.Z, Max.Z, L.WindowInsetCm, SSL::Drawn(Mid != nullptr, bReplaced));
	}

	// the forecourt: a sphere round the canopy, a wide blend, one priority under the shop's box
	if (!Out.Grade.bEnabled) return;
	if (AActor* A = SSL::SpawnVolume(World, TEXT("Outside"), BuildN))
	{
		const FVector Centre = S47Three::ToUE(Out.Centre);
		USphereComponent* Sphere = NewObject<USphereComponent>(A, TEXT("LookSphere"));
		Sphere->SetSphereRadius(float(Out.RadiusM * 100.0), false);
		UPostProcessComponent* P = SSL::Volume(A, Sphere, Station, Centre, L.Priority - 1, Out.BlendM * 100.0);
		UMaterialInstanceDynamic* Mid = SSL::LookMaterial(A, P->Settings, Out.Grade);
		if (!Mid || bReplaced) SSL::Grade(P->Settings, Out.Grade, false);
		P->RegisterComponent();
		OutActor = A;
		OutVolume = P;
		OutSphere = Sphere; OutMid = Mid; // LOOK-VOLUMES-20261123: its body and sky given at the next step (StepForecourt)
		GS47OutVolume = P; GS47OutSphere = Sphere; GS47OutMid = Mid;
		UE_LOG(LogS47StationLook, Display,
			TEXT("S47: station look outside: saturation %.2f contrast %.2f gamma %s gain %s shadows +%s highlights %s grain %.2f vignette %.2f (bloom as the game has it), sphere %.0f m round (%.0f %.0f %.0f) cm from the station's pivot, blend %.0f m, priority %.0f; %s"),
			Out.Grade.Saturation, Out.Grade.Contrast, *SSL::V3(Out.Grade.Gamma), *SSL::V3(Out.Grade.Gain), *SSL::V3(Out.Grade.OffsetShadows), *SSL::V3(Out.Grade.GainHighlights),
			Out.Grade.Grain, Out.Grade.Vignette, Out.RadiusM, Centre.X, Centre.Y, Centre.Z, Out.BlendM, L.Priority - 1, SSL::Drawn(Mid != nullptr, bReplaced));
	}
}

void FS47StationLook::StepExposure(UStaticMeshComponent* Station, bool bFree)
{
	// Cheap every frame: the strength (four cvars) and the tubes' mesh; the work only when one of them, or the station, changed.
	const FExposureK K = bFree ? ExposureStrength() : FExposureK();
	// GAS-COOL-20261123: and the cool light's strength (s47.look.GasCool times .Light)
	const double CoolK = bFree ? CoolStrength().Light : 0.0;
	UStaticMeshComponent* Tubes = AS47Props::PlacedMesh(SSL::TubesId());
	// (and whether the cooler's instance is still the one on the station: another system may set that slot's material later)
	const UMaterialInstanceDynamic* Own = CoolerMid.Get();
	const bool bCoolerKept = !Own || !Station || (CoolerSlot != INDEX_NONE && Station->GetMaterial(CoolerSlot) == Own);
	// PHOTO-20261207: and the photo's strength (s47.look.GasPhoto times its four)
	const FPhotoK PK = bFree ? PhotoStrength() : FPhotoK();
	const int32 AaaOn = bFree && SSL::IsCalicheAAA() ? 1 : 0;
	StepPhoto(Tubes, PK);
	if (bAppliedOnce && K == Applied && CoolK == CoolLightApplied && PK == PhotoApplied && AaaOn == AAAExposureApplied && Tubes == TubesFor.Get() && Station == StationFor.Get() && bCoolerKept) return;
	bAppliedOnce = true;
	const FPhotoK PhotoWas = PhotoApplied;
	Applied = K;
	CoolLightApplied = CoolK;
	PhotoApplied = PK;
	AAAExposureApplied = AaaOn;
	TubesFor = Tubes;
	StationFor = Station;

	const FExposure& E = Exposure;
	const SSL::FGains G = SSL::Gains(E, K);
	// PHOTO-20261207: over the exposure's gains, 1 each at strength 0 (the lamps, glow and cooler exactly as before)
	const SSL::FPhotoGains PG = SSL::PhotoGains(Photo, PK);
	const float Lamp = G.Lamp * PG.Lumens, CoolerLamp = G.CoolerLamp * PG.Cooler, CoolerGlow = G.CoolerGlow * PG.Cooler, ColourK = G.ColourK;
	// PHOTO-R3: the tubes' glow up to GlowCap of the file's under the photo (the old guard, exposure.glow 1 or under, without it)
	const float Glow = PK.TubeGlow > 0 ? FMath::Min(G.Glow * PG.Glow, float(GlowCap(PK.TubeGlow))) : G.Glow * PG.Glow;
	const FLinearColor Tube(float(E.TubeColour.X), float(E.TubeColour.Y), float(E.TubeColour.Z));
	const FBox Room = SSL::Room();
	// GAS-COOL-20261123: every ceiling tube (the shop's and the bay's, one glow material between them) toward the cool white, the glow
	// tinted to it; at 0 the colour each had before and the glow white (the file's)
	const float CoolF = float(CoolK);
	const FLinearColor CoolTube = SSL::Lin(Cool.TubeColour);
	const FLinearColor GlowTint = CoolF > 0.f ? FLinearColor::White + (SSL::Lin(Cool.GlowTint) - FLinearColor::White) * CoolF : FLinearColor::White;
	int32 NTubes = 0, NCooler = 0, NKept = 0, NBay = 0, NSpill = 0;
	// PHOTO-20261207: each lamp's place and kind as walked (in the file's order: the lamp's index in town.json), and the colour the
	// shop's ceiling tubes shine before their own tint (the storefront's spill takes it; the tubes come first in the file)
	LampAts.Reset();
	LampKinds.Reset();
	FLinearColor RoomColour = FLinearColor::White;
	bool bRoomColour = false;
	const float SpillK = float(PK.Spill), TintK = float(PK.Fixtures);
	// The shop's lamps: the ceiling tubes down and toward the tubes' own colour, the cooler's lamp with its glow; the bay's lamps and
	// the storefront's spill on the pavement as the file has them (the bay's tubes cool with the shop's, under GasCool)
	const bool bTubes = Tubes && AS47Props::SetLitLook(SSL::TubesId(), Glow, GlowTint,
		[&](const FVector& At, const FVector& Facing, const FLinearColor& File, float& Gain, FLinearColor& Colour)
		{
			const int32 Index = LampAts.Num();
			LampAts.Add(At);
			const bool bRoom = Room.IsInsideOrOn(At), bDown = SSL::Down(Facing);
			LampKinds.Add(bRoom && bDown ? 1 : !bRoom && !bDown ? 2 : bRoom ? 3 : 0); // (3: the cooler's, PHOTO-R3)
			if (!bRoom && !bDown)
			{
				++NKept;
				// PHOTO L-05: the storefront's spill down and in the tubes' colour (at 0 exactly as the file has it)
				if (SpillK > 0.f)
				{
					Gain = PG.Spill; ++NSpill;
					if (bRoomColour) { Colour = File + (RoomColour - File) * SpillK; Colour.A = 1.f; }
				}
				return;
			}
			if (!bDown) { Gain = CoolerLamp; ++NCooler; return; }
			if (bRoom) { Gain = Lamp; Colour = File + (Tube - File) * ColourK; ++NTubes; }
			else ++NBay;
			if (CoolF > 0.f) { Colour = Colour + (CoolTube - Colour) * CoolF; Colour.A = 1.f; }
			// PHOTO L-02: an old tube a little off-colour, over the colour drawn (white for the rest, and at 0)
			if (bRoom)
			{
				if (!bRoomColour) { RoomColour = Colour; bRoomColour = true; }
				if (TintK > 0.f) { Colour = Colour * SSL::TubeTint(Photo, Index, TintK); Colour.A = 1.f; }
			}
		});
	// PHOTO L-02: each ceiling tube of the shop a tube-sized source (its rect light under gasInsideTubes, found by its place; the file's
	// size and barn kept for strength 0)
	const bool bNewTubes = Tubes != FixturesFor.Get();
	if (bNewTubes)
	{
		for (FFixture& F : Fixtures)
		{
			for (const TWeakObjectPtr<UMaterialBillboardComponent>& H : F.Halos) if (UMaterialBillboardComponent* Hb = H.Get()) Hb->DestroyComponent();
			if (UPointLightComponent* Sp = F.Spot.Get()) Sp->DestroyComponent();
		}
		Fixtures.Reset();
		GlowSlot = INDEX_NONE;
		FixturesFor = Tubes;
		// PHOTO-R3: the cooler's lamp found again, its file values kept; the tubes' place in Lumen's scene as S47Props left it
		if (URectLightComponent* Old = CoolerLight.Get())
		{
			Old->SetAttenuationRadius(CoolerReach); Old->SetIndirectLightingIntensity(CoolerIndirect); Old->SetSpecularScale(CoolerSpec);
		}
		CoolerLight = nullptr;
		if (Tubes) bTubesGiFile = Tubes->bAffectDynamicIndirectLighting;
		if (Tubes && bTubes)
		{
			for (USceneComponent* Child : Tubes->GetAttachChildren())
			{
				URectLightComponent* R = Cast<URectLightComponent>(Child);
				if (!R) continue;
				const FVector RAt = R->GetRelativeLocation();
				for (int32 I = 0; I < LampAts.Num(); ++I)
				{
					if (LampKinds[I] != 1 || !LampAts[I].Equals(RAt, .5)) continue;
					FFixture F;
					F.Light = R; F.Lamp = I; F.Width = R->SourceWidth; F.Height = R->SourceHeight; F.Barn = R->BarnDoorAngle;
					F.Reach = R->AttenuationRadius; F.Indirect = R->IndirectLightingIntensity; F.Specular = R->SpecularScale; F.BarnLength = R->BarnDoorLength;
					Fixtures.Add(F);
					break;
				}
				for (int32 I = 0; I < LampAts.Num() && !CoolerLight.IsValid(); ++I)
					if (LampKinds[I] == 3 && LampAts[I].Equals(RAt, .5))
					{
						CoolerLight = R; CoolerReach = R->AttenuationRadius; CoolerIndirect = R->IndirectLightingIntensity; CoolerSpec = R->SpecularScale;
					}
			}
			Fixtures.Sort([](const FFixture& A, const FFixture& B) { return A.Lamp < B.Lamp; });
		}
	}
	FString Sizes, Reaches;
	for (FFixture& F : Fixtures)
	{
		URectLightComponent* R = F.Light.Get();
		if (!R) continue;
		const FVector2D S = SSL::FixtureSize(Photo, F.Width, F.Height, PK.Fixtures);
		const float Barn = float(FMath::Lerp(double(F.Barn), Photo.Barn, PK.Fixtures));
		if (R->SourceWidth != float(S.X)) R->SetSourceWidth(float(S.X));
		if (R->SourceHeight != float(S.Y)) R->SetSourceHeight(float(S.Y));
		if (R->BarnDoorAngle != Barn) R->SetBarnDoorAngle(Barn);
		F.Ref = 0; // (the halo's reference brightness found again: the lumens may have changed)
		Sizes += FString::Printf(TEXT(" %d: %.0fx%.0f barn %.0f;"), F.Lamp, S.X, S.Y, Barn);
		// PHOTO-R3: the falloff (reach, bounce, barn doors' depth) and the specular, each the file's at 0
		const float Reach = float(FixtureReach(Photo, F.Lamp, F.Reach, PK.Falloff));
		const float Bounce = float(FMath::Lerp(double(F.Indirect), double(F.Indirect) * Photo.Indirect, PK.Falloff));
		const float Depth = float(FMath::Lerp(double(F.BarnLength), Photo.BarnLengthCm, PK.Falloff));
		const float Spec = float(FMath::Lerp(double(F.Specular), double(F.Specular) * Photo.TubeSpecular, PK.Specular));
		if (R->AttenuationRadius != Reach) R->SetAttenuationRadius(Reach);
		if (R->IndirectLightingIntensity != Bounce) R->SetIndirectLightingIntensity(Bounce);
		if (R->BarnDoorLength != Depth) R->SetBarnDoorLength(Depth);
		if (R->SpecularScale != Spec) R->SetSpecularScale(Spec);
		const float ContactLen = AaaOn ? 0.06f : 0.0f;
		if (!FMath::IsNearlyEqual(R->ContactShadowLength, ContactLen, 1e-4f)) { R->ContactShadowLength = ContactLen; R->MarkRenderStateDirty(); }
		Reaches += FString::Printf(TEXT(" %d: %.0f cm;"), F.Lamp, Reach);
	}
	// PHOTO-R3: the cooler's lamp shorter, its bounce and specular down; the tubes in or out of Lumen's scene
	float CoolerReachNow = 0.f;
	if (URectLightComponent* Cr = CoolerLight.Get())
	{
		CoolerReachNow = float(FMath::Lerp(double(CoolerReach), CoolerReach * FMath::Clamp(Photo.CoolerReachScale, .1, 1.0), PK.Falloff));
		const float Bounce = float(FMath::Lerp(double(CoolerIndirect), CoolerIndirect * Photo.Indirect, PK.Falloff));
		const float Spec = float(FMath::Lerp(double(CoolerSpec), CoolerSpec * Photo.CoolerSpecular, PK.Specular));
		if (Cr->AttenuationRadius != CoolerReachNow) Cr->SetAttenuationRadius(CoolerReachNow);
		if (Cr->IndirectLightingIntensity != Bounce) Cr->SetIndirectLightingIntensity(Bounce);
		if (Cr->SpecularScale != Spec) Cr->SetSpecularScale(Spec);
	}
	const bool bGi = PK.Falloff >= .5 ? Photo.bTubeGi : bTubesGiFile;
	if (Tubes && Tubes->bAffectDynamicIndirectLighting != bGi) Tubes->SetAffectDynamicIndirectLighting(bGi);
	// One line for each photo effect whose strength changed, or that is drawn on new tubes
	if (Tubes && bTubes)
	{
		if (PK.TubeGlow != PhotoWas.TubeGlow || (bNewTubes && PK.TubeGlow > 0))
			UE_LOG(LogS47StationLook, Display, TEXT("S47: station look: photo tube glow %.2f (L-01): the tubes' glow x%.2f (%.2f of the file's), halos and ceiling spots on %d shop tubes at %.2f (s47.look.GasPhoto.TubeGlow)"),
				PK.TubeGlow, PG.Glow, Glow, Fixtures.Num(), PK.TubeGlow);
		if (PK.Fixtures != PhotoWas.Fixtures || (bNewTubes && PK.Fixtures > 0))
			UE_LOG(LogS47StationLook, Display, TEXT("S47: station look: photo fixtures %.2f (L-02): %d shop tubes, lumens x%.2f, sizes cm and barn:%s tints at %.2f (s47.look.GasPhoto.Fixtures)"),
				PK.Fixtures, Fixtures.Num(), PG.Lumens, Sizes.IsEmpty() ? TEXT(" none found;") : *Sizes, PK.Fixtures);
		if (PK.Spill != PhotoWas.Spill || (bNewTubes && PK.Spill > 0))
			UE_LOG(LogS47StationLook, Display, TEXT("S47: station look: photo spill %.2f (L-05): %d storefront lamps at x%.2f of their lumens, %.2f of the way to the tubes' colour %s (s47.look.GasPhoto.Spill)"),
				PK.Spill, NSpill, PG.Spill, PK.Spill, *FString::Printf(TEXT("%.3f %.3f %.3f"), RoomColour.R, RoomColour.G, RoomColour.B));
		if (PK.Falloff != PhotoWas.Falloff || (bNewTubes && PK.Falloff > 0))
			UE_LOG(LogS47StationLook, Display, TEXT("S47: station look: photo falloff %.2f (r3): %d shop tubes' reach:%s bounce x%.2f, barn doors %.0f cm deep; the cooler's lamp %s %.0f cm; gasInsideTubes %s Lumen's scene (s47.look.GasPhoto.Falloff)"),
				PK.Falloff, Fixtures.Num(), Reaches.IsEmpty() ? TEXT(" none found;") : *Reaches, SSL::Toward(Photo.Indirect, PK.Falloff), FMath::Lerp(10.0, Photo.BarnLengthCm, PK.Falloff),
				CoolerLight.IsValid() ? TEXT("to") : TEXT("NOT found, its reach"), double(CoolerReachNow), bGi ? TEXT("in") : TEXT("out of"));
		if (PK.Specular != PhotoWas.Specular || (bNewTubes && PK.Specular > 0))
			UE_LOG(LogS47StationLook, Display, TEXT("S47: station look: photo specular %.2f (r3): %d shop tubes and their ceiling spots x%.2f, the cooler's lamp x%.2f (%s) (s47.look.GasPhoto.Specular)"),
				PK.Specular, Fixtures.Num(), SSL::Toward(Photo.TubeSpecular, PK.Specular), SSL::Toward(Photo.CoolerSpecular, PK.Specular), CoolerLight.IsValid() ? TEXT("found") : TEXT("NOT found"));
		if (PK.Cooler != PhotoWas.Cooler || (bNewTubes && PK.Cooler > 0))
			UE_LOG(LogS47StationLook, Display, TEXT("S47: station look: photo cooler %.2f (L-09): the cooler's glow and lamp x%.2f, %.2f and %.2f of the file's (s47.look.GasPhoto.Cooler)"),
				PK.Cooler, PG.Cooler, CoolerGlow, CoolerLamp);
	}
	// The cooler's glow on the station's own mesh (its imported material, made a dynamic instance only once it is needed: at strength
	// 0 the station keeps its own material untouched)
	UMaterialInstanceDynamic* D = CoolerMid.Get();
	if (Station && (!D || CoolerSlot == INDEX_NONE || Station->GetMaterial(CoolerSlot) != D))
	{
		D = nullptr;
		CoolerMid = nullptr;
		CoolerSlot = INDEX_NONE;
		if (CoolerGlow != 1.f)
		{
			const TArray<FName> Names = Station->GetMaterialSlotNames();
			for (int32 I = 0; I < Station->GetNumMaterials() && CoolerSlot == INDEX_NONE; ++I)
			{
				const UMaterialInterface* Mi = Station->GetMaterial(I);
				if ((Names.IsValidIndex(I) && Names[I].ToString().Contains(SSL::CoolerName)) || (Mi && Mi->GetName().Contains(SSL::CoolerName))) CoolerSlot = I;
			}
			FLinearColor F;
			const UMaterialInterface* Mi = CoolerSlot != INDEX_NONE ? Station->GetMaterial(CoolerSlot) : nullptr;
			if (Mi && Mi->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), F) && F.R + F.G + F.B > .001f)
			{
				CoolerBase = F;
				D = Station->CreateDynamicMaterialInstance(CoolerSlot);
				CoolerMid = D;
			}
		}
	}
	if (D) D->SetVectorParameterValue(TEXT("EmissiveFactor"), CoolerBase * CoolerGlow);
	// MODEL-LIFT D: the same factor for the modelled cooler's M_CoolerLit and, on the stripped station, the old cooler part's (S47CalicheLift)
	S47CalicheLift::SetCoolerGlow(CoolerGlow);
	UE_LOG(LogS47StationLook, Display, TEXT("S47: station look exposure given: lamps %.2f colour %.2f glow %.2f; %d ceiling tubes at %.2f of their lumens, %.2f of the way to %s, %d cooler lamp at %.2f, %d bay tubes and %d storefront lamps at the file's lumens; the tubes' glow %.2f, the cooler's %.2f (%s); cool light %.2f: every tube %.2f of the way to %s, the glow tinted %s (s47.look.GasCool)%s"),
		K.Lamps, K.Colour, K.Glow, NTubes, Lamp, ColourK, *SSL::V3(E.TubeColour), NCooler, CoolerLamp, NBay, NKept, Glow, CoolerGlow,
		D ? TEXT("its own instance") : CoolerGlow != 1.f ? TEXT("NOT found on the station") : TEXT("its own material"),
		CoolK, CoolK, *SSL::V3(Cool.TubeColour), *FString::Printf(TEXT("%.3f %.3f %.3f"), GlowTint.R, GlowTint.G, GlowTint.B),
		bTubes ? TEXT("") : Tubes ? TEXT("; gasInsideTubes is not lit") : TEXT("; no gasInsideTubes yet"));
}

void FS47StationLook::StepPhoto(UStaticMeshComponent* Tubes, const FPhotoK& PK)
{
	const double GlowK = PK.TubeGlow;
	// PHOTO-R3: the ceiling spots' specular with their tubes' (1, a point light's own, at 0)
	const float SpotSpec = float(SSL::Toward(Photo.TubeSpecular, PK.Specular));
	// PHOTO L-01, every frame and cheap: each shop tube's halo and ceiling spot follow it (shown only while its rect light is: power,
	// the back rooms' mask, the photocell; dimmed with its flicker) and the tubes' own glow as drawn; written only when they change.
	// Made the first time they are wanted; hidden at 0 (nothing drawn, as before).
	if (!Tubes || Tubes != FixturesFor.Get() || Fixtures.Num() == 0) return;
	if (GlowSlot == INDEX_NONE)
	{
		// The tubes' glow material as AS47Props made it (a dynamic instance on the glTF's M_InTube, not the flickering one): its
		// EmissiveFactor is the glow drawn now. Every slot logged once, so the log shows what the Interchange names are.
		GlowSlot = -2;
		const TArray<FName> Names = Tubes->GetMaterialSlotNames();
		FString Seen;
		int32 Fallback = INDEX_NONE;
		for (int32 I = 0; I < Tubes->GetNumMaterials(); ++I)
		{
			UMaterialInterface* Mi = Tubes->GetMaterial(I);
			const UMaterialInstance* Inst = Cast<UMaterialInstance>(Mi);
			const FString Name = Inst && Inst->Parent ? Inst->Parent->GetName() : Mi ? Mi->GetName() : FString(TEXT("none"));
			FLinearColor F;
			const bool bEm = Mi && Mi->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), F);
			Seen += FString::Printf(TEXT(" %d %s (%s)%s;"), I, Names.IsValidIndex(I) ? *Names[I].ToString() : TEXT("?"), *Name, bEm ? TEXT(" EmissiveFactor") : TEXT(""));
			if (!bEm || !Cast<UMaterialInstanceDynamic>(Mi) || Name.Contains(TEXT("Flicker"))) continue;
			if (GlowSlot < 0 && Name.Contains(TEXT("InTube"))) GlowSlot = I;
			if (Fallback == INDEX_NONE) Fallback = I;
		}
		if (GlowSlot < 0 && Fallback != INDEX_NONE) GlowSlot = Fallback;
		UE_LOG(LogS47StationLook, Display, TEXT("S47: station look: photo halos read the tubes' glow from slot %d; gasInsideTubes' slots:%s"), GlowSlot, *Seen);
	}
	FLinearColor Em = FLinearColor::Black;
	if (GlowSlot >= 0)
		if (const UMaterialInterface* Mi = Tubes->GetMaterial(GlowSlot)) Mi->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), Em);
	int32 NMade = 0;
	for (FFixture& F : Fixtures)
	{
		URectLightComponent* R = F.Light.Get();
		if (!R) continue;
		if (GlowK > 0 && F.Halos.Num() == 0)
		{
			static TWeakObjectPtr<UMaterialInterface> GlowBase;
			static bool bGlowTried = false; // (once: a missing asset is not looked up, nor warned about, every frame)
			if (!GlowBase.IsValid() && !bGlowTried)
			{
				bGlowTried = true;
				GlowBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
				if (!GlowBase.IsValid()) UE_LOG(LogS47StationLook, Warning, TEXT("S47: station look: photo halos: /Game/Web/Base/M_WebGlow not found, no halos (the ceiling spots neither)"));
			}
			if (GlowBase.IsValid())
			{
				// along the tube as the file has it (its long side: the rect light's width is its local y, its height its local z),
				// a little under it, so the fixture does not cut the halo as one looks up
				const FRotator Rot = R->GetRelativeRotation();
				const FVector At = R->GetRelativeLocation(), Face = Rot.Vector();
				const bool bWide = F.Width >= F.Height;
				const FVector Axis = Rot.RotateVector(bWide ? FVector(0, 1, 0) : FVector(0, 0, 1));
				const double LongCm = FMath::Max(F.Width, F.Height);
				const int32 N = FMath::Clamp(FMath::RoundToInt32(LongCm / FMath::Max(Photo.HaloStepM * 100.0, 10.0)), 1, 12);
				const float Half = float(FMath::Max(Photo.HaloSizeM, .05) * 50.0);
				UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(GlowBase.Get(), Tubes);
				D->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black);
				D->SetScalarParameterValue(TEXT("Brightness"), 1.f);
				F.HaloMid = D;
				F.HaloShown = FLinearColor::Black;
				for (int32 I = 0; I < N; ++I)
				{
					UMaterialBillboardComponent* Hb = NewObject<UMaterialBillboardComponent>(Tubes);
					Hb->SetupAttachment(Tubes);
					Hb->SetMobility(EComponentMobility::Movable);
					Hb->SetRelativeLocation(At + Face * 6.0 + Axis * (LongCm * ((I + .5) / N - .5)));
					Hb->AddElement(D, nullptr, false, Half, Half, nullptr);
					Hb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Hb->SetCastShadow(false);
					Hb->bVisibleInRayTracing = false; Hb->bVisibleInReflectionCaptures = false; Hb->bVisibleInRealTimeSkyCaptures = false;
					Hb->SetVisibility(false);
					Hb->RegisterComponent();
					F.Halos.Add(Hb);
				}
				// the ceiling round the tube: a weak shadowless point 30 cm under it, short, so the ceiling is brightest by the tubes
				UPointLightComponent* Sp = NewObject<UPointLightComponent>(Tubes);
				Sp->SetupAttachment(Tubes);
				Sp->SetMobility(EComponentMobility::Movable);
				Sp->SetRelativeLocation(At + Face * 30.0);
				Sp->SetIntensityUnits(ELightUnits::Candelas);
				Sp->SetIntensity(0.f);
				Sp->SetAttenuationRadius(float(FMath::Max(Photo.CeilingReachM, .1) * 100.0));
				Sp->SetSourceRadius(4.f);
				Sp->SetCastShadows(false);
				Sp->SetVolumetricScatteringIntensity(0.f);
				Sp->SetVisibility(false);
				Sp->RegisterComponent();
				F.Spot = Sp;
				F.SpotShown = 0.f;
				++NMade;
			}
		}
		// lit now, and how bright against the brightest this lamp has been since its lumens were last set (its flicker)
		const float Lum = R->Intensity;
		F.Ref = FMath::Max(F.Ref, Lum);
		const bool bLit = GlowK > 0 && R->IsVisible() && Lum > 0.f && F.Ref > 0.f;
		const float Ratio = bLit ? Lum / F.Ref : 0.f;
		const FLinearColor Want = bLit ? FLinearColor(Em.R, Em.G, Em.B, 1.f) * float(Photo.HaloShare * GlowK * Ratio) : FLinearColor::Black;
		if (UMaterialInstanceDynamic* D = F.HaloMid.Get(); D && !Want.Equals(F.HaloShown, 1e-5f))
		{
			const bool bShow = Want.R + Want.G + Want.B > 1e-5f, bShown = F.HaloShown.R + F.HaloShown.G + F.HaloShown.B > 1e-5f;
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(Want.R, Want.G, Want.B, 1.f));
			if (bShow != bShown) for (const TWeakObjectPtr<UMaterialBillboardComponent>& H : F.Halos) if (UMaterialBillboardComponent* Hb = H.Get()) Hb->SetVisibility(bShow);
			F.HaloShown = bShow ? Want : FLinearColor::Black;
		}
		if (UPointLightComponent* Sp = F.Spot.Get())
		{
			if (Sp->SpecularScale != SpotSpec) Sp->SetSpecularScale(SpotSpec);
			const float Cd = bLit ? float(Photo.CeilingCd * GlowK * Ratio) : 0.f;
			const FLinearColor Col = R->GetLightColor();
			if (FMath::Abs(Cd - F.SpotShown) > 1e-3f || (Cd > 0.f && !Sp->GetLightColor().Equals(Col, 1e-3f)))
			{
				Sp->SetIntensity(Cd);
				Sp->SetLightColor(Col);
				if (Sp->IsVisible() != (Cd > 0.f)) Sp->SetVisibility(Cd > 0.f);
				F.SpotShown = Cd;
			}
		}
	}
	if (NMade > 0)
		UE_LOG(LogS47StationLook, Display, TEXT("S47: station look: photo halos made on %d shop tubes (M_WebGlow, %.2f m, every %.2f m, %.2f of the glow %s) and %d ceiling spots (%.2f cd, %.1f m)"),
			NMade, Photo.HaloSizeM, Photo.HaloStepM, Photo.HaloShare, *FString::Printf(TEXT("%.3f %.3f %.3f"), Em.R, Em.G, Em.B), NMade, Photo.CeilingCd, Photo.CeilingReachM);
}

void FS47StationLook::StepCool(bool bFree)
{
	// Cheap every frame: the strength (three cvars) and the volume; the work only when one of them changed.
	const double K = bFree ? CoolStrength().Grade : 0.0;
	// PHOTO-R3: and the photo's nudge on that grade (s47.look.GasPhoto.Grade), only while it draws
	const double Kg = K > 0 ? PhotoStrength().Grade : 0.0;
	UPostProcessComponent* P = Volume.Get();
	UBoxComponent* B = LookBox.Get();
	const int32 AaaOn = bFree && SSL::IsCalicheAAA() ? 1 : 0;
	if (K != CoolGradeApplied || Kg != PhotoGradeApplied || AaaOn != AAACoolApplied || P != CoolFor.Get())
	{
		// (drawn before on this very volume: what to give back at 0; a new volume has the file's grade and no body already)
		const bool bWasOn = CoolGradeApplied > 0 && P && P == CoolFor.Get();
		CoolGradeApplied = K;
		PhotoGradeApplied = Kg;
		AAACoolApplied = AaaOn;
		CoolFor = P;
		const bool bDraw = K > 0;
		if (P && B && (bDraw || bWasOn))
		{
			// The engine finds the eye in the box only through a body (S47StationLook.h): one that only answers queries, and answers no
			// channel, so no trace, sweep, overlap, step or walk ever meets it; none at 0, as d184 had it (nothing drawn).
			GiveBody(B, bDraw);
			// The grade on the look material: the cool one at this strength with the sky kept, or the file's back as it was
			if (UMaterialInstanceDynamic* D = LookMid.Get()) SSL::WriteLook(D, bDraw ? PhotoGrade(CoolGradeAt(Cool, K), Photo, Kg) : FileGrade, bDraw ? Cool.SkyKeep : 0.0);
			// D323 Caliche AAA: keep BM_SOG bloom + AO active on the shop volume when CalicheAAA=1; otherwise revert to !bDraw
			SSL::ApplyCalicheAAAVolume(P->Settings, true, bDraw && AaaOn != 0, !bDraw, FileGrade.Bloom);
			const FLook L = PhotoGrade(CoolGradeAt(Cool, K), Photo, Kg);
			UE_LOG(LogS47StationLook, Display, TEXT("S47: station look cool grade %.2f (photo r3 grade %.2f: contrast x%.3f gamma x%.3f, s47.look.GasPhoto.Grade): %s; saturation %.2f contrast %.2f gamma %s gain %s shadows +%s highlights %s grain %.2f vignette %.2f, SkyKeep %.0f; the box %s a body (%s)"),
				K, Kg, SSL::Toward(Photo.GradeContrast, Kg), SSL::Toward(Photo.GradeGamma, Kg), bDraw ? TEXT("drawn in the shop") : TEXT("not drawn, as d184"), L.Saturation, L.Contrast, *SSL::V3(L.Gamma), *SSL::V3(L.Gain), *SSL::V3(L.OffsetShadows), *SSL::V3(L.GainHighlights),
				L.Grain, L.Vignette, bDraw ? Cool.SkyKeep : 0.0, B->BodyInstance.IsValidBodyInstance() ? TEXT("has") : TEXT("has no"), LookMid.IsValid() ? TEXT("look material on") : TEXT("no look material: nothing to draw"));
		}
	}
	// The eye's way into the box and out, logged while the grade is drawn (for the F10 pictures): the eye in the box's own terms
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (K > 0 && B && W)
	{
		const APlayerController* PC = W->GetWorld() ? W->GetWorld()->GetFirstPlayerController() : nullptr;
		if (PC && PC->PlayerCameraManager)
		{
			const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
			const FVector Local = B->GetComponentTransform().InverseTransformPosition(Eye);
			const FVector Ext = B->GetUnscaledBoxExtent();
			const bool bIn = FMath::Abs(Local.X) <= Ext.X && FMath::Abs(Local.Y) <= Ext.Y && FMath::Abs(Local.Z) <= Ext.Z;
			if (bIn != bEyeIn)
			{
				bEyeIn = bIn;
				UE_LOG(LogS47StationLook, Display, TEXT("S47: station look cool: the eye %s the shop's box at %s (the grade drawn at %.2f there, the box %s a body)"),
					bIn ? TEXT("came into") : TEXT("left"), *Eye.ToString(), K, B->BodyInstance.IsValidBodyInstance() ? TEXT("with") : TEXT("WITHOUT"));
			}
		}
	}
	else bEyeIn = false;
}

// ONE-STATION-20261208 (D2, the canopy bright in the Night Shift's pictures and dark in Freeform's): not a lamp. The forecourt's grade is
// handed over to the shop's box by the player camera's place (below), while the engine weighs the volumes by the view drawn. The mode
// pictures (play-20261208/modes) were taken with r.LockView: Freeform's player stood on the forecourt (the grade whole), the Night Shift's
// clerk at the till inside the shop's box (the forecourt's look written to 0), so the Night Shift's forecourt and sky were drawn without
// the forecourt's grade. s47.look.ForecourtEyeAt "x y z" (Unreal cm; the capture writes the locked view's eye): the handover reads that
// place instead of the player camera's; empty (the default): the player camera's, as before. Not in a shipping build.
#if !UE_BUILD_SHIPPING
namespace S47StationLookLocal
{
	TAutoConsoleVariable<FString> CvForecourtEyeAt(TEXT("s47.look.ForecourtEyeAt"), TEXT(""),
		TEXT("ONE-STATION (D2): \"x y z\" in Unreal cm: the forecourt's grade handed over to the shop's box by this eye (a locked view's, for pictures) instead of the player camera's; empty: the player camera's, as before."));
	bool ForecourtEyeAt(FVector& Eye)
	{
		TArray<FString> P;
		CvForecourtEyeAt.GetValueOnGameThread().ParseIntoArrayWS(P);
		if (P.Num() != 3) return false;
		const FVector At(FCString::Atod(*P[0]), FCString::Atod(*P[1]), FCString::Atod(*P[2]));
		if (At.ContainsNaN()) return false;
		Eye = At;
		return true;
	}
}
#endif

void FS47StationLook::StepForecourt(bool bFree)
{
	// Cheap every frame: one cvar and the volume; the work only when one of them changed (LOOK-VOLUMES-20261123)
	UPostProcessComponent* P = OutVolume.Get();
	USphereComponent* Sphere = OutSphere.Get();
	UMaterialInstanceDynamic* Mid = OutMid.Get();
	// (drawn only with its look material, which keeps the star sky: without one the engine's own grade is not drawn either, M_WebTone)
	const int32 Want = bFree && P && Sphere && Mid && ForecourtWanted() ? 1 : 0;
	const int32 AaaOn = Want && SSL::IsCalicheAAA() ? 1 : 0;
	if (Want != ForecourtApplied || AaaOn != AAAForecourtApplied || P != ForecourtFor.Get())
	{
		ForecourtApplied = Want;
		AAAForecourtApplied = AaaOn;
		ForecourtFor = P;
		GS47OutAlive = Want != 0;
		if (P && Sphere)
		{
			GiveBody(Sphere, Want != 0);
			SSL::ApplyCalicheAAAVolume(P->Settings, false, AaaOn != 0, false, 0.0);
			// the sky as it came in while drawn (the material's own 0 at 0: as before, when nothing was drawn)
			if (Mid) Mid->SetScalarParameterValue(TEXT("SkyKeep"), Want ? float(Outside.SkyKeep) : 0.f);
			UE_LOG(LogS47StationLook, Display, TEXT("S47: station look forecourt %s (s47.look.PPForecourt %d): a %.0f m sphere with a %.0f m blend round the canopy, the sphere %s a body, SkyKeep %.0f%s"),
				Want ? TEXT("drawn") : TEXT("not drawn, as before"), ForecourtWanted() ? 1 : 0, Outside.RadiusM, Outside.BlendM, Sphere->BodyInstance.IsValidBodyInstance() ? TEXT("has") : TEXT("has no"),
				Want ? Outside.SkyKeep : 0.0, Mid ? TEXT("") : TEXT("; no look material: nothing to draw"));
		}
	}
	// The eye while it is drawn, where the engine's view stands (the camera's)
	AS47Web* W = M ? M->Web.Get() : nullptr;
	const APlayerController* PC = Want && W && W->GetWorld() ? W->GetWorld()->GetFirstPlayerController() : nullptr;
	const bool bEye = PC && PC->PlayerCameraManager;
	FVector Eye = bEye ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
#if !UE_BUILD_SHIPPING
	if (bEye) SSL::ForecourtEyeAt(Eye); // ONE-STATION (D2): a locked view's eye for the pictures (empty: the player camera's)
#endif
	// FORECOURT-HANDOVER-20261123 (S47StationLook.h): the forecourt's look material handed over to the shop's box, 1 less the box's own
	// weight for this eye as the engine finds it (0 without its body, at s47.look.GasCool 0: the forecourt whole, as before); 1 while not
	// drawn (as built). One float written, nothing allocated.
	const double ShopW = bEye ? EngineWeight(Volume.Get(), Eye) : 0.0;
	if (FWeightedBlendable* B = SSL::BlendableOf(P, Mid)) B->Weight = float(ForecourtShare(ShopW));
	const int32 Hand = !bEye || ShopW <= 0 ? 0 : ShopW >= 1 ? 2 : 1;
	if (bEye && Hand != HandOverState)
		UE_LOG(LogS47StationLook, Display, TEXT("S47: station look forecourt: %s at %s (the shop's box %.2f, the forecourt's look %.2f)"),
			Hand == 2 ? TEXT("handed over, the shop's grade alone") : Hand == 1 ? TEXT("crossing over to the shop's grade at its edge") : TEXT("its grade whole, the shop's box not drawn here"),
			*Eye.ToString(), ShopW, ForecourtShare(ShopW));
	HandOverState = Hand;
	// The eye's way into the sphere and out, logged while it is drawn (for the F10 pictures)
	if (Want && Sphere && bEye)
	{
		const bool bIn = FVector::DistSquared(Eye, Sphere->GetComponentLocation()) <= FMath::Square(double(Sphere->GetScaledSphereRadius()));
		if (bIn != bEyeInOut)
		{
			bEyeInOut = bIn;
			UE_LOG(LogS47StationLook, Display, TEXT("S47: station look forecourt: the eye %s the sphere at %s"), bIn ? TEXT("came into") : TEXT("left"), *Eye.ToString());
		}
	}
	else bEyeInOut = false;
}

void FS47StationLook::Step()
{
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!W) return;
	const bool bFree = S47OneStation::LookDrawn(M); // ONE-STATION-20261208 (s47.look.OneStation.Gate): every mode; 0 Freeform or the Night Shift, as before
	if (bFree)
		if (UStaticMeshComponent* Station = AS47Props::PlacedMesh(SSL::StationId); Station && BuiltFor.Get() != Station) Build(Station);
	SetOn(bFree);
	StepExposure(BuiltFor.Get(), bFree);
	StepCool(bFree);
	StepForecourt(bFree);
	if (!GS47LookReported && GS47LookBuiltAt > 0 && FPlatformTime::Seconds() - GS47LookBuiltAt > 25.0)
	{
		GS47LookReported = true;
		UMaterialInstanceDynamic* Mid = GS47LookMid.Get();
		UPostProcessComponent* P = Volume.Get();
		UMaterial* Base = Mid ? Mid->GetMaterial() : nullptr;
		// (game-thread safe: the render proxy is not touched here; the first try did and crashed)
		const bool bReady = Base && Base->IsComplete();
		const bool bBusy = Base && Base->IsCompilingOrHadCompileError(GMaxRHIShaderPlatform);
		FVector Eye = FVector::ZeroVector;
		if (const APlayerController* PC = W->GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) Eye = PC->PlayerCameraManager->GetCameraLocation();
		float Dist = -1.f;
		const bool bIn = P && P->EncompassesPoint(Eye, 0.f, &Dist);
		UE_LOG(LogS47StationLook, Display, TEXT("S47: station look check: material %s, shaders %s (%s), domain post process %s, location %d; volume %s, eye %s %s the box (distance %.0f cm), enabled %s, %d blendables"),
			Mid ? TEXT("here") : TEXT("missing"), bReady ? TEXT("ready") : TEXT("NOT ready"), bBusy ? TEXT("compiling or errored") : TEXT("not compiling"),
			Base && Base->MaterialDomain == MD_PostProcess ? TEXT("yes") : TEXT("no"), Base ? int32(Base->BlendableLocation.GetValue()) : -1,
			P ? TEXT("here") : TEXT("missing"), *Eye.ToString(), bIn ? TEXT("inside") : TEXT("outside"), Dist, P && P->bEnabled ? TEXT("yes") : TEXT("no"), P ? P->Settings.WeightedBlendables.Array.Num() : 0);
		// LOOK-VOLUMES-20261123: and the forecourt's, as the engine finds the eye in it
		const FVolumeState F = Forecourt(Eye);
		const FHandOver H = HandOver(Eye); // FORECOURT-HANDOVER-20261123
		UE_LOG(LogS47StationLook, Display, TEXT("S47: station look check, forecourt: %s, %s (s47.look.PPForecourt %d), the sphere %s a body, SkyKeep %.0f, eye %s (distance %.0f cm); here the shop's box %.2f, the forecourt %.2f times its look's %.2f: drawn %.2f"),
			F.bBuilt ? TEXT("built") : TEXT("not built"), F.bAlive ? TEXT("drawn") : TEXT("not drawn"), ForecourtWanted() ? 1 : 0, F.bBody ? TEXT("has") : TEXT("has no"), F.SkyKeep,
			F.bEyeIn ? TEXT("inside") : TEXT("outside"), F.Distance, H.Shop, H.Forecourt, H.Share, H.ForecourtDrawn);
	}
}

bool FS47StationLook::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s station look: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bCond; };
	FLook L;
	FOutside Out;
	FExposure E;
	FString Error;
	const bool bRead = ReadFile(L, Out, &Error, &E);
	Check(bRead, bRead ? TEXT("Config/Props/gas_look.json reads") : Error);
	auto In = [](double V, double Lo, double Hi) { return V >= Lo && V <= Hi; };
	auto VecIn = [&](const FVector& V, double Lo, double Hi) { return In(V.X, Lo, Hi) && In(V.Y, Lo, Hi) && In(V.Z, Lo, Hi); };
	auto Sane = [&](const FLook& G) { return In(G.Saturation, .3, 1.5) && In(G.Contrast, .5, 1.5) && VecIn(G.Gamma, .5, 1.5) && VecIn(G.Gain, .5, 1.5)
		&& VecIn(G.OffsetShadows, -.1, .1) && VecIn(G.GainHighlights, .5, 1.5) && In(G.Grain, 0, 1) && In(G.GrainSize, .25, 4) && In(G.Vignette, 0, 1) && In(G.Bloom, 0, 2); };
	const bool bSane = Sane(L) && In(L.BlendCm, 0, 300) && In(L.WindowInsetCm, 0, 200) && In(L.Priority, 2, 1000);
	Check(bSane, bSane ? FString::Printf(TEXT("the shop's values sane: saturation %.2f contrast %.2f gain %s grain %.2f vignette %.2f, blend %.0f cm, priority %.0f"),
		L.Saturation, L.Contrast, *SSL::V3(L.Gain), L.Grain, L.Vignette, L.BlendCm, L.Priority) : TEXT("a value out of range in gas_look.json"));
	// the box: inside the shop's interior (StationDressing's shop in town metres, from the same pivot as gas_cosmos.json has it),
	// its window side at least 10 cm in from the wall, a room-sized volume
	FVector Min, Max;
	BoxOf(L, Min, Max);
	const FVector RoomMin = S47Three::ToUE(SSL::X0, SSL::Y0, SSL::Z0), RoomMax = S47Three::ToUE(SSL::X1, SSL::Y1, SSL::Z1);
	const bool bBox = Min.Equals(RoomMin, .01) && Max.X <= RoomMax.X - 10 && Max.X > Min.X + 500 && FMath::IsNearlyEqual(Max.Y, RoomMax.Y, .01)
		&& FMath::IsNearlyEqual(Max.Z, RoomMax.Z, .01) && FMath::IsNearlyEqual(SSL::Pivot.X + SSL::X0, -26.8, .01)
		&& FMath::IsNearlyEqual(SSL::Pivot.X + SSL::X1, -17.2, .01) && FMath::IsNearlyEqual(SSL::Pivot.Z + SSL::Z1, 2077.78, .01)
		&& FMath::IsNearlyEqual(SSL::Pivot.Y + SSL::Y1, 8.55, .01);
	Check(bBox, FString::Printf(TEXT("box x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f cm from the station's pivot, inside the shop, %.0f cm in from the window wall"),
		Min.X, Max.X, Min.Y, Max.Y, Min.Z, Max.Z, L.WindowInsetCm));
	FVector Origin;
	TArray<FS47StationDressing::FPiece> Pieces;
	if (FS47StationDressing::ReadFile(Origin, Pieces))
		Check(Origin.Equals(SSL::Pivot, .001), TEXT("the pivot is gas_cosmos.json's origin_town"));
	// the forecourt: milder than the shop, a sphere that covers the canopy with a blend wide enough to hide its edge
	if (Out.Grade.bEnabled)
	{
		const bool bOutside = Sane(Out.Grade) && Out.Grade.Saturation >= L.Saturation && Out.Grade.Grain <= L.Grain && Out.Grade.Vignette <= L.Vignette
			&& In(Out.RadiusM, 10, 100) && In(Out.BlendM, 5, 60) && Out.Centre.Size() < 30;
		Check(bOutside, bOutside ? FString::Printf(TEXT("the forecourt's values sane and milder: saturation %.2f grain %.2f vignette %.2f, sphere %.0f m at %s, blend %.0f m"),
			Out.Grade.Saturation, Out.Grade.Grain, Out.Grade.Vignette, Out.RadiusM, *SSL::V3(Out.Centre), Out.BlendM) : TEXT("the forecourt's values out of range or stronger than the shop's"));
	}
	else Lines.Add(TEXT("PASS station look: the forecourt's grade off"));
	// LOOK-VOLUMES-20261123: the forecourt drawn at last (s47.look.PPForecourt 1). Through M_StationLook's own HLSL (FS47Look86::Shade):
	// white under the top and hardly dimmed (nothing blown), black lifted no more than Tom's target_exterior has it (about 12 of 255);
	// the star sky kept; the sphere on the forecourt and the road, out to 32 m (1420 AM's nearest corner across the street is 32.4 m
	// from its middle, the sheriff's office 42.8 m); a vignette that does not swing the frame's corners as one drives through it
	if (Out.Grade.bEnabled)
	{
		FS47Look86::FParams P;
		P.Saturation = Out.Grade.Saturation; P.Contrast = Out.Grade.Contrast; P.Gamma = Out.Grade.Gamma; P.Gain = Out.Grade.Gain;
		P.OffsetShadows = Out.Grade.OffsetShadows; P.GainHighlights = Out.Grade.GainHighlights;
		const FVector White = FS47Look86::Shade(P, FVector::OneVector), Black = FS47Look86::Shade(P, FVector::ZeroVector);
		const double WhiteLum = White.X * .299 + White.Y * .587 + White.Z * .114;
		const double Reach = Out.RadiusM + Out.BlendM;
		Check(White.GetMax() <= .99 && WhiteLum >= .8 && Black.GetMax() <= 16.0 / 255 && Black.GetMin() >= 0 && Out.SkyKeep >= 100 && Reach <= 32 && Out.Grade.Vignette <= .25,
			FString::Printf(TEXT("forecourt drawn (LOOK-VOLUMES): white %.0f %.0f %.0f of 255 (nothing blown), black %.0f %.0f %.0f (as Tom's target_exterior, about 12), SkyKeep %.0f (the star sky kept), out to %.0f m (%.0f m and %.0f m of blend: not into 1420 AM or the sheriff's), vignette %.2f"),
				White.X * 255, White.Y * 255, White.Z * 255, Black.X * 255, Black.Y * 255, Black.Z * 255, Out.SkyKeep, Reach, Out.RadiusM, Out.BlendM, Out.Grade.Vignette));
	}
	// ... the switch, and in this world once the station stands: a body and the sky kept while drawn, no body (as before) at 0
	{
		const FVolumeState V = Forecourt(FVector::ZeroVector);
		if (!V.bBuilt) Lines.Add(FString::Printf(TEXT("SKIP station look: the forecourt's volume is not built in this run (s47.look.PPForecourt %d; it is built when the station stands in Freeform)"), ForecourtWanted() ? 1 : 0));
		else Check(V.bAlive ? V.bBody && V.SkyKeep >= 100 : !V.bBody, FString::Printf(TEXT("the forecourt's volume %s (s47.look.PPForecourt %d): its sphere %s a body, SkyKeep %.0f"),
			V.bAlive ? TEXT("drawn") : TEXT("not drawn, as before"), ForecourtWanted() ? 1 : 0, V.bBody ? TEXT("has") : TEXT("has no"), V.SkyKeep));
	}
	// FORECOURT-HANDOVER-20261123: the forecourt hands over to the shop at the door. A walk from the pavement outside the door (past the
	// shop's blend) in through the window and door wall to the back wall, 5 cm a step, at eye height on the box's middle, in the station
	// model's terms: the two weights as the engine gives them (EngineWeightAt of the box's distance and of the sphere's) never over 1
	// together, the forecourt's 0 everywhere in the box and whole (its own) outside the shop's blend, neither moving more than a blend's
	// step at a time (no pop); and the two switches' 0 as before: no shop body (no distance) leaves the forecourt whole
	if (Out.Grade.bEnabled && L.bEnabled)
	{
		FVector Min2, Max2;
		BoxOf(L, Min2, Max2);
		const FBox Shop(Min2, Max2);
		const FVector C = S47Three::ToUE(Out.Centre);
		const double R = Out.RadiusM * 100, Blend = Out.BlendM * 100, Pace = 5;
		const double Y = (Min2.Y + Max2.Y) * .5, Z = FMath::Min(Min2.Z + 165, Max2.Z - 10);
		const double From = Max2.X + L.BlendCm + 150, To = Min2.X + 20;
		double MaxSum = 0, MaxStep = 0, AtDoor = -1, PrevS = -1, PrevF = -1;
		int32 N = 0, NIn = 0, NInBad = 0, NOutBad = 0;
		for (double X = From; X >= To; X -= Pace, ++N)
		{
			const FVector At(X, Y, Z);
			const double Ds = FMath::Sqrt(Shop.ComputeSquaredDistanceToPoint(At));
			const double Ws = EngineWeightAt(1, L.BlendCm, Ds);
			const double Wf = EngineWeightAt(1, Blend, FMath::Max(0.0, FVector::Dist(At, C) - R));
			const double A = Wf * ForecourtShare(Ws);
			MaxSum = FMath::Max(MaxSum, A + Ws);
			if (Ds <= 0) { ++NIn; if (A > 1e-9) ++NInBad; if (AtDoor < 0) AtDoor = Wf; }
			if (Ds > L.BlendCm && !FMath::IsNearlyEqual(A, Wf, 1e-9)) ++NOutBad;
			if (PrevS >= 0) MaxStep = FMath::Max(MaxStep, FMath::Max(FMath::Abs(Ws - PrevS), FMath::Abs(A - PrevF)));
			PrevS = Ws; PrevF = A;
		}
		const double Bound = Pace / FMath::Max(L.BlendCm, 1.0) + Pace / FMath::Max(Blend, 1.0) + 1e-6;
		const bool bOff = ForecourtShare(EngineWeightAt(1, L.BlendCm, FLT_MAX)) == 1 && ForecourtShare(0) == 1 && ForecourtShare(1) == 0 && EngineWeightAt(1, L.BlendCm, -1) == 0;
		Check(MaxSum <= 1 + 1e-6 && NIn > 0 && NInBad == 0 && NOutBad == 0 && AtDoor > 0 && L.BlendCm >= 10 && MaxStep <= Bound && bOff,
			FString::Printf(TEXT("forecourt hand-over (FORECOURT-HANDOVER): %d steps of %.0f cm from the pavement %.0f cm out of the door to the back wall: the shop's box and the forecourt's look together at most %.3f (never over 1), the forecourt 0 in all %d steps in the box (%d not), whole outside the shop's %.0f cm blend (%d not), at most %.3f a step (no pop: %.3f allowed), the forecourt %.2f at the door; no shop body (s47.look.GasCool 0): the forecourt whole, as before (%s)"),
				N, Pace, From - Max2.X, MaxSum, NIn, NInBad, L.BlendCm, NOutBad, MaxStep, Bound, AtDoor, bOff ? TEXT("yes") : TEXT("NO")));
	}
	// ... and the same walk in this world, through the engine's own distances (EncompassesPoint on the bodies): deeper than 5 cm in the
	// shop's box the shop's weight 1 and the forecourt's 0, past the shop's blend the forecourt as the engine has it, never over 1
	{
		UPostProcessComponent* SP = GS47ShopVolume.Get();
		UPostProcessComponent* OP = GS47OutVolume.Get();
		const UBoxComponent* SB = GS47ShopBox.Get();
		if (!SP || !OP || !SB) Lines.Add(TEXT("SKIP station look: the forecourt hand-over in this world: the shop's and the forecourt's volumes are not both built in this run (they are when the station stands in Freeform)"));
		else if (!SB->BodyInstance.IsValidBodyInstance() || !GS47OutAlive || !SP->bEnabled || !OP->bEnabled)
			Lines.Add(FString::Printf(TEXT("SKIP station look: the forecourt hand-over in this world: nothing hands over in this run (the shop's box %s a body, s47.look.GasCool's grade %.2f; the forecourt %s, s47.look.PPForecourt %d; on in Freeform only)"),
				SB->BodyInstance.IsValidBodyInstance() ? TEXT("has") : TEXT("has no"), CoolStrength().Grade, GS47OutAlive ? TEXT("drawn") : TEXT("not drawn"), ForecourtWanted() ? 1 : 0));
		else
		{
			const FTransform T = SB->GetComponentTransform();
			const FVector Ext = SB->GetUnscaledBoxExtent();
			const FBox Local(-Ext, Ext);
			const FVector Face = T.TransformPosition(FVector(Ext.X, 0, 0)), Back = T.TransformPosition(FVector(-Ext.X, 0, 0));
			const FVector Dir = (Back - Face).GetSafeNormal();
			const double Reach = SP->BlendRadius + 150, Depth = FVector::Dist(Face, Back) - 20;
			double MaxSum = 0, AtDoor = -1;
			int32 N = 0, NDeep = 0, NDeepBad = 0, NFar = 0, NFarBad = 0;
			for (double S = -Reach; S <= Depth; S += 5, ++N)
			{
				const FVector At = Face + Dir * S;
				const double Ws = EngineWeight(SP, At), Wf = EngineWeight(OP, At);
				const double A = Wf * ForecourtShare(Ws);
				MaxSum = FMath::Max(MaxSum, A + Ws);
				const FVector P = T.InverseTransformPosition(At);
				if (FMath::Abs(P.X) <= Ext.X - 5 && FMath::Abs(P.Y) <= Ext.Y - 5 && FMath::Abs(P.Z) <= Ext.Z - 5) { ++NDeep; if (Ws < .999 || A > 1e-6) ++NDeepBad; if (AtDoor < 0) AtDoor = Wf; }
				if (Local.ComputeSquaredDistanceToPoint(P) > FMath::Square(SP->BlendRadius + 5.0)) { ++NFar; if (Ws != 0 || A != Wf) ++NFarBad; }
			}
			const bool bEntry = SSL::BlendableOf(OP, GS47OutMid.Get()) != nullptr;
			Check(MaxSum <= 1 + 1e-5 && NDeep > 0 && NDeepBad == 0 && NFar > 0 && NFarBad == 0 && bEntry,
				FString::Printf(TEXT("forecourt hand-over in this world (the engine's distances): %d steps of 5 cm in at the door: together at most %.3f, %d steps deep in the shop's box with its weight 1 and the forecourt's 0 (%d not), %d past its blend with the forecourt as the engine has it (%d not), the forecourt %.2f inside the door; its look material %s"),
					N, MaxSum, NDeep, NDeepBad, NFar, NFarBad, AtDoor, bEntry ? TEXT("in its volume") : TEXT("NOT in its volume")));
		}
	}
	// GAS-EXPOSURE-20261123: the room brought down by its light, never up, and the tube colour a light colour
	{
		const bool bDown = In(E.Lamps, .2, 1) && In(E.Glow, .1, 1) && In(E.Cooler, .1, 1) && VecIn(E.TubeColour, .3, 1) && E.TubeColour.GetMax() >= .9;
		Check(bDown, FString::Printf(TEXT("exposure: the ceiling tubes at %.2f of their lumens shining %s, their glow %.2f, the cooler %.2f (each 1 or under: the room down, not up)"),
			E.Lamps, *SSL::V3(E.TubeColour), E.Glow, E.Cooler));
		const FExposureK K = ExposureStrength();
		Check(In(K.Lamps, 0, 1) && In(K.Colour, 0, 1) && In(K.Glow, 0, 1), FString::Printf(TEXT("exposure drawn now at lamps %.2f colour %.2f glow %.2f (s47.look.GasExposure and its three, 0..1)"), K.Lamps, K.Colour, K.Glow));
		const SSL::FGains Off = SSL::Gains(E, FExposureK());
		FExposureK Full; Full.Lamps = Full.Colour = Full.Glow = 1;
		const SSL::FGains On = SSL::Gains(E, Full);
		Check(Off.Lamp == 1 && Off.CoolerLamp == 1 && Off.Glow == 1 && Off.CoolerGlow == 1 && Off.ColourK == 0
			&& FMath::IsNearlyEqual(On.Lamp, float(E.Lamps)) && FMath::IsNearlyEqual(On.Glow, float(E.Glow)) && FMath::IsNearlyEqual(On.CoolerGlow, float(E.Cooler)) && On.ColourK == 1,
			TEXT("exposure: strength 0 gives every lamp, glow and colour exactly the file's (as before), strength 1 the exposure block's"));
	}
	// ... and the lamps it picks in town.json's gasInsideTubes: on the station's own pivot (so the room's box is in their terms), the
	// ceiling tubes in the room shining down, one lamp in the room shining out (the cooler's), the rest (the bay, the storefront's
	// spill on the pavement) outside it and kept
	FVector FileTint(1, .94, .74); // (GAS-COOL-20261123: the tubes' emissive_tint, read below)
	{
		FString Town;
		TSharedPtr<FJsonObject> T;
		const TArray<TSharedPtr<FJsonValue>>* Props = nullptr;
		const bool bTown = FFileHelper::LoadFileToString(Town, *(FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("town.json")))
			&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Town), T) && T.IsValid() && T->TryGetArrayField(TEXT("props"), Props);
		TSharedPtr<FJsonObject> Tubes, StationProp;
		if (bTown) for (const TSharedPtr<FJsonValue>& V : *Props)
		{
			const TSharedPtr<FJsonObject> O = V.IsValid() ? V->AsObject() : nullptr;
			FString Id;
			if (O.IsValid() && O->TryGetStringField(TEXT("id"), Id)) { if (Id == SSL::TubesId()) Tubes = O; else if (Id == SSL::StationId) StationProp = O; }
		}
		FVector TubesAt = FVector::ZeroVector, StationAt = FVector::OneVector;
		const bool bPivot = Tubes.IsValid() && StationProp.IsValid() && SSL::Vec(Tubes, TEXT("at"), TubesAt) && SSL::Vec(StationProp, TEXT("at"), StationAt) && TubesAt.Equals(StationAt, .001);
		int32 NTubes = 0, NCooler = 0, NKept = 0;
		const TSharedPtr<FJsonObject>* Lit = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Lamps = nullptr;
		if (Tubes.IsValid() && Tubes->TryGetObjectField(TEXT("lit"), Lit) && Lit && Lit->IsValid() && (*Lit)->TryGetArrayField(TEXT("lights"), Lamps))
		{
			SSL::Vec(*Lit, TEXT("emissive_tint"), FileTint);
			const FBox Room = SSL::Room();
			for (const TSharedPtr<FJsonValue>& V : *Lamps)
			{
				const TSharedPtr<FJsonObject> O = V.IsValid() ? V->AsObject() : nullptr;
				FVector At, Face(0, -1, 0);
				if (!O.IsValid() || !SSL::Vec(O, TEXT("at"), At)) continue;
				SSL::Vec(O, TEXT("face"), Face);
				if (!Room.IsInsideOrOn(S47Three::ToUE(At))) ++NKept;
				else if (SSL::Down(S47Three::DirToUE(Face).GetSafeNormal())) ++NTubes;
				else ++NCooler;
			}
		}
		Check(bPivot && NTubes >= 4 && NCooler == 1 && NKept >= 2, FString::Printf(TEXT("exposure picks in town.json's gasInsideTubes (%s the station's pivot): %d ceiling tubes in the shop, %d cooler lamp, %d kept (bay, storefront)"),
			bPivot ? TEXT("on") : TEXT("NOT on"), NTubes, NCooler, NKept));
	}
	// GAS-COOL-20261123: the tubes' light near white with the mercury green on top; their glow over the file's tint near white too; the
	// drawn grade sane, the identity at strength 0, white under the shoulder and neutral (nothing blown), black lifted a little (through
	// M_StationLook's own HLSL, FS47Look86::Shade), and the sky kept across the whole of the box's soft edge
	{
		FLook L2;
		FOutside O2;
		FCool C;
		const bool bCool = ReadFile(L2, O2, nullptr, nullptr, &C);
		const FVector& T = C.TubeColour;
		Check(bCool && VecIn(T, .8, 1) && T.Y >= T.X && T.Y >= T.Z && FMath::Abs(T.X - T.Z) <= .08,
			FString::Printf(TEXT("cool: the ceiling tubes shine %s (near white, green on top, red and blue within .08: cool white fluorescent as daylight film sees it)"), *SSL::V3(T)));
		const FVector Glow = FileTint * C.GlowTint;
		const double GMax = FMath::Max(Glow.GetMax(), 1e-6);
		Check(VecIn(C.GlowTint, .5, 1.6) && Glow.GetMin() / GMax >= .85 && Glow.Y >= Glow.X && Glow.Y >= Glow.Z,
			FString::Printf(TEXT("cool: the tubes' glow %s over town.json's emissive_tint %s gives %s (near white, green on top)"), *SSL::V3(C.GlowTint), *SSL::V3(FileTint), *SSL::V3(Glow)));
		const FLook G = CoolGradeAt(C, 1), Z = CoolGradeAt(C, 0);
		Check(Sane(G) && Z.Saturation == 1 && Z.Contrast == 1 && Z.Gamma == FVector::OneVector && Z.Gain == FVector::OneVector && Z.OffsetShadows.IsZero()
			&& Z.GainHighlights == FVector::OneVector && Z.Grain == 0 && Z.Vignette == 0,
			FString::Printf(TEXT("cool: the drawn grade sane (saturation %.2f contrast %.2f gain %s highlights %s grain %.2f vignette %.2f), the identity at strength 0"),
				G.Saturation, G.Contrast, *SSL::V3(G.Gain), *SSL::V3(G.GainHighlights), G.Grain, G.Vignette));
		FS47Look86::FParams P;
		P.Saturation = G.Saturation; P.Contrast = G.Contrast; P.Gamma = G.Gamma; P.Gain = G.Gain; P.OffsetShadows = G.OffsetShadows; P.GainHighlights = G.GainHighlights;
		const FVector White = FS47Look86::Shade(P, FVector::OneVector), Black = FS47Look86::Shade(P, FVector::ZeroVector);
		Check(White.GetMax() <= .92 && White.GetMin() >= .75 && White.GetMax() - White.GetMin() <= .03 && Black.GetMin() >= .02 && Black.GetMax() <= .12,
			FString::Printf(TEXT("cool: white drawn %.0f %.0f %.0f of 255 (under the shoulder, neutral: nothing blown), black %.0f %.0f %.0f (lifted a little)"),
				White.X * 255, White.Y * 255, White.Z * 255, Black.X * 255, Black.Y * 255, Black.Z * 255));
		Check(C.SkyKeep >= 100, FString::Printf(TEXT("cool: SkyKeep %.0f: the sky dome left as it came in down to a blend weight of %.4f (the star sky never graded)"), C.SkyKeep, .5 / FMath::Max(C.SkyKeep, 1e-6)));
		const FCoolK K = CoolStrength();
		Check(In(K.Light, 0, 1) && In(K.Grade, 0, 1), FString::Printf(TEXT("cool drawn now at light %.2f grade %.2f (s47.look.GasCool and its two, 0..1)"), K.Light, K.Grade));
	}
	// PHOTO-20261207 (L-01, L-02, L-05, L-09): the photo block sane; every factor exactly 1 (d312) at strength 0 and the file's at 1;
	// each ceiling tube a tube-sized source with its orientation kept; every tube's colour, the old off-colour ones too, near white with
	// the mercury green on top and red and blue within .08 (the D311 lesson); the spill down, never up; the glows not over the file's
	{
		FPhoto P;
		FString PhotoError;
		const bool bPhoto = ReadPhoto(P, &PhotoError);
		Check(bPhoto && In(P.TubeGlow, 1, MaxPhotoGlow / FMath::Max(E.Glow, .1)) && In(P.HaloShare, 0, .3) && In(P.HaloSizeM, .05, 2) && In(P.HaloStepM, .1, 3) && In(P.CeilingCd, 0, 5) && In(P.CeilingReachM, .1, 4)
			&& In(P.LongScale, .1, 1) && In(P.LongMinCm, 10, 400) && In(P.ShortCm, 2, 100) && In(P.Barn, 20, 90) && In(P.Lumens, 1, 1.5) && In(P.SpillGain, .1, 1) && In(P.Cooler, 1, 2.5),
			bPhoto ? FString::Printf(TEXT("photo: tube glow x%.2f, halos %.2f of the glow %.2f m every %.2f m, ceiling spots %.2f cd %.1f m, fixtures long x%.2f (at least %.0f cm) by at most %.0f cm, barn %.0f, lumens x%.2f, spill x%.2f, cooler x%.2f (each in range)"),
				P.TubeGlow, P.HaloShare, P.HaloSizeM, P.HaloStepM, P.CeilingCd, P.CeilingReachM, P.LongScale, P.LongMinCm, P.ShortCm, P.Barn, P.Lumens, P.SpillGain, P.Cooler) : PhotoError);
		const SSL::FPhotoGains Off = SSL::PhotoGains(P, FPhotoK());
		FPhotoK Full; Full.TubeGlow = Full.Fixtures = Full.Spill = Full.Cooler = 1;
		const SSL::FPhotoGains On = SSL::PhotoGains(P, Full);
		Check(Off.Glow == 1 && Off.Lumens == 1 && Off.Spill == 1 && Off.Cooler == 1 && FMath::IsNearlyEqual(On.Glow, float(P.TubeGlow)) && FMath::IsNearlyEqual(On.Lumens, float(P.Lumens))
			&& FMath::IsNearlyEqual(On.Spill, float(P.SpillGain)) && FMath::IsNearlyEqual(On.Cooler, float(P.Cooler)) && E.Cooler * P.Cooler <= 1.05 && E.Glow * P.TubeGlow <= MaxPhotoGlow + 1e-6,
			FString::Printf(TEXT("photo: strength 0 gives every lamp and glow exactly d312's; strength 1 the tubes' glow %.2f of the file's (PHOTO-R3: up to %.1f under s47.look.GasPhoto.TubeGlow; without it the old guard, exposure.glow %.2f, not over 1) and the cooler %.2f (not over it)"),
				E.Glow * P.TubeGlow, MaxPhotoGlow, E.Glow, E.Cooler * P.Cooler));
		// PHOTO-R3: the glow's cap: 1 (the old guard) at 0, MaxPhotoGlow at 1, monotonic; the old guard still holds for the exposure block
		Check(GlowCap(0) == 1 && GlowCap(1) == MaxPhotoGlow && GlowCap(.5) > 1 && GlowCap(.5) < MaxPhotoGlow && GlowCap(-1) == 1 && GlowCap(2) == MaxPhotoGlow && E.Glow <= 1.0,
			FString::Printf(TEXT("photo r3: the tubes' glow capped at x%.1f of the file's at 0 (the old guard), x%.1f at .5, x%.1f at 1; exposure.glow %.2f alone never over the file's"), GlowCap(0), GlowCap(.5), GlowCap(1), E.Glow));
		// PHOTO-R3: the falloff: in range; the file's reach at 0; at 1 shorter or the same, never under MinReachCm (or the file's), a lamp's
		// own metres respected; the shop's file reaches (town.json 5 to 7.5 m)
		bool bReach = In(P.ReachScale, .3, 1) && In(P.Indirect, 0, 1) && In(P.BarnLengthCm, 0, 60) && In(P.CoolerReachScale, .3, 1);
		FString ReachText;
		for (const double FileCm : { 500.0, 550.0, 650.0, 700.0, 750.0, 120.0 })
			for (int32 Lamp = 0; Lamp < 7; ++Lamp)
			{
				const double R0 = FixtureReach(P, Lamp, FileCm, 0), R1 = FixtureReach(P, Lamp, FileCm, 1), Rh = FixtureReach(P, Lamp, FileCm, .5);
				const double* Own = P.ReachM.Find(Lamp);
				bReach &= R0 == FileCm && R1 <= FileCm + 1e-9 && R1 >= FMath::Min(MinReachCm, FileCm) - 1e-9 && Rh <= FileCm + 1e-9 && Rh >= R1 - 1e-9
					&& (!Own || FMath::IsNearlyEqual(R1, FMath::Clamp(*Own * 100.0, FMath::Min(MinReachCm, FileCm), FileCm), 1e-6));
				if (Lamp == 0) ReachText += FString::Printf(TEXT(" %.0f->%.0f"), FileCm, R1);
			}
		for (const TPair<int32, double>& R : P.ReachM) bReach &= In(R.Value, MinReachCm / 100.0, 12);
		Check(bReach, FString::Printf(TEXT("photo r3 falloff: shop tubes' reach x%.2f (cm:%s; %d lamps of their own), bounce x%.2f, barn doors %.0f cm, the cooler's lamp x%.2f, the tubes %s Lumen's scene: in range, the file's at 0, never further at 1"),
			P.ReachScale, *ReachText, P.ReachM.Num(), P.Indirect, P.BarnLengthCm, P.CoolerReachScale, P.bTubeGi ? TEXT("in") : TEXT("out of")));
		// PHOTO-R3: the grade's nudge through M_StationLook's own HLSL (FS47Look86::Shade) on the cool grade: the cool grade exactly at 0;
		// at 1 black still lifted (5 of 255 or more: the d311 lesson), white under the shoulder (235 at most) and neutral, no warmer than
		// the cool grade's white (the tubes never warm), the mids (the walls, 18% grey) darker or the same
		{
			FLook Lc;
			FOutside Oc;
			FCool Cc;
			ReadFile(Lc, Oc, nullptr, nullptr, &Cc);
			const FLook G0 = CoolGradeAt(Cc, 1), Z0 = PhotoGrade(G0, P, 0), G1 = PhotoGrade(G0, P, 1);
			auto ParamsOf = [](const FLook& G) { FS47Look86::FParams Q; Q.Saturation = G.Saturation; Q.Contrast = G.Contrast; Q.Gamma = G.Gamma; Q.Gain = G.Gain; Q.OffsetShadows = G.OffsetShadows; Q.GainHighlights = G.GainHighlights; return Q; };
			const FS47Look86::FParams Q0 = ParamsOf(G0), Q1 = ParamsOf(G1);
			const FVector W0 = FS47Look86::Shade(Q0, FVector::OneVector), W1 = FS47Look86::Shade(Q1, FVector::OneVector), B1 = FS47Look86::Shade(Q1, FVector::ZeroVector);
			const FVector M0 = FS47Look86::Shade(Q0, FVector(.18)), M1 = FS47Look86::Shade(Q1, FVector(.18));
			auto Luma = [](const FVector& V) { return V.X * .299 + V.Y * .587 + V.Z * .114; };
			const double Warm0 = W0.X / FMath::Max(W0.Z, 1e-6), Warm1 = W1.X / FMath::Max(W1.Z, 1e-6);
			const bool bSame = Z0.Contrast == G0.Contrast && Z0.Gamma == G0.Gamma && Z0.Gain == G0.Gain && Z0.OffsetShadows == G0.OffsetShadows;
			Check(bSame && In(P.GradeContrast, .9, 1.15) && In(P.GradeGamma, .75, 1.1) && B1.GetMin() >= 5.0 / 255 && W1.GetMax() <= 235.0 / 255 && W1.GetMax() - W1.GetMin() <= (W0.GetMax() - W0.GetMin()) * 1.15 + .004
				&& Warm1 <= Warm0 + .012 && Luma(M1) <= Luma(M0) + 1e-6,
				FString::Printf(TEXT("photo r3 grade: contrast x%.3f gamma x%.3f over the cool grade (exactly it at 0): white %.0f %.0f %.0f (was %.0f %.0f %.0f), black %.1f %.1f %.1f of 255 (5 or more), 18%% grey %.0f (was %.0f)"),
					P.GradeContrast, P.GradeGamma, W1.X * 255, W1.Y * 255, W1.Z * 255, W0.X * 255, W0.Y * 255, W0.Z * 255, B1.X * 255, B1.Y * 255, B1.Z * 255, Luma(M1) * 255, Luma(M0) * 255));
		}
		// PHOTO-R3: the lights' specular under 1 (never more than the file's), 1 at strength 0
		Check(In(P.TubeSpecular, .1, 1) && In(P.CoolerSpecular, .1, 1) && SSL::Toward(P.TubeSpecular, 0) == 1 && FMath::IsNearlyEqual(SSL::Toward(P.TubeSpecular, 1), P.TubeSpecular, 1e-12),
			FString::Printf(TEXT("photo r3 specular: the shop tubes and their ceiling spots x%.2f, the cooler's lamp x%.2f (each .1 to 1: never more than the file's; 1 at 0)"), P.TubeSpecular, P.CoolerSpecular));
		// the shop's tube sizes as town.json has them (cm): 2.4 x 2.2, 2.4 x .3, .3 x 3.6, 1.2 x .3, .3 x 1.2
		const FVector2D Files[] = { FVector2D(240, 220), FVector2D(240, 30), FVector2D(30, 360), FVector2D(120, 30), FVector2D(30, 120) };
		bool bSizes = true;
		FString SizeText;
		for (const FVector2D& Fs : Files)
		{
			const FVector2D Z = SSL::FixtureSize(P, Fs.X, Fs.Y, 0), O = SSL::FixtureSize(P, Fs.X, Fs.Y, 1);
			const bool bWide = Fs.X >= Fs.Y;
			const double OL = bWide ? O.X : O.Y, OS = bWide ? O.Y : O.X, FL = FMath::Max(Fs.X, Fs.Y);
			bSizes &= Z == Fs && OL <= FL + 1e-6 && OL >= FMath::Min(P.LongMinCm, FL) - 1e-6 && OS <= P.ShortCm + 1e-6 && OS <= OL;
			SizeText += FString::Printf(TEXT(" %.0fx%.0f->%.0fx%.0f"), Fs.X, Fs.Y, O.X, O.Y);
		}
		Check(bSizes, FString::Printf(TEXT("photo fixtures: the file's size at 0, a tube-sized source at 1, its long side kept long:%s"), *SizeText));
		FLook L3;
		FOutside O3;
		FCool C3;
		ReadFile(L3, O3, nullptr, nullptr, &C3);
		bool bTints = true;
		FString TintText;
		for (int32 I = 0; I < 12; ++I)
		{
			const FLinearColor T0 = SSL::TubeTint(P, I, 0), T1 = SSL::TubeTint(P, I, 1);
			const FVector Tc = C3.TubeColour * FVector(T1.R, T1.G, T1.B);
			const bool bOne = T0 == FLinearColor::White && VecIn(Tc, .8, 1.05) && Tc.Y >= Tc.X && Tc.Y >= Tc.Z && FMath::Abs(Tc.X - Tc.Z) <= .08;
			bTints &= bOne;
			if (P.Tints.Contains(I) || !bOne) TintText += FString::Printf(TEXT(" lamp %d %s%s;"), I, *SSL::V3(Tc), bOne ? TEXT("") : TEXT(" (NOT)"));
		}
		Check(bTints, FString::Printf(TEXT("photo fixtures: every tube near white, green on top, red and blue within .08, the old ones too:%s the rest %s"), TintText.IsEmpty() ? TEXT(" none off-colour;") : *TintText, *SSL::V3(C3.TubeColour)));
		const FPhotoK K = PhotoStrength();
		Check(In(K.TubeGlow, 0, 1) && In(K.Fixtures, 0, 1) && In(K.Spill, 0, 1) && In(K.Cooler, 0, 1) && In(K.Falloff, 0, 1) && In(K.Grade, 0, 1) && In(K.Specular, 0, 1),
			FString::Printf(TEXT("photo drawn now at tube glow %.2f fixtures %.2f spill %.2f cooler %.2f falloff %.2f grade %.2f specular %.2f (s47.look.GasPhoto and its seven, 0..1)"),
				K.TubeGlow, K.Fixtures, K.Spill, K.Cooler, K.Falloff, K.Grade, K.Specular));
	}
	// load-if-present: either way is a pass; the line says which
	Lines.Add(FString::Printf(TEXT("PASS station look: look material %s"), L.Material.IsEmpty() ? TEXT("not named (Unreal's settings only)")
		: SSL::Here(L.Material) ? TEXT("here") : TEXT("not here (Unreal's settings only)")));
	return bOk;
}
