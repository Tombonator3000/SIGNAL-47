#include "S47StationLook.h"

#include "Components/BoxComponent.h"
#include "Components/PostProcessComponent.h"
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

bool FS47StationLook::ReadFile(FLook& Out, FOutside& Outside, FString* Error, FExposure* Exposure)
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
	bOn = true;

	FLook L;
	FOutside Out;
	FString Error;
	Exposure = FExposure();
	if (!ReadFile(L, Out, &Error, &Exposure)) UE_LOG(LogS47StationLook, Warning, TEXT("S47: station look: %s, the defaults stand"), *Error);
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
		SSL::Grade(P->Settings, L, true);
		UMaterialInstanceDynamic* Mid = SSL::LookMaterial(A, P->Settings, L);
		P->RegisterComponent();
		Actor = A;
		Volume = P;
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
		SSL::Grade(P->Settings, Out.Grade, false);
		const UMaterialInstanceDynamic* Mid = SSL::LookMaterial(A, P->Settings, Out.Grade);
		P->RegisterComponent();
		OutActor = A;
		OutVolume = P;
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
	UStaticMeshComponent* Tubes = AS47Props::PlacedMesh(SSL::TubesId());
	// (and whether the cooler's instance is still the one on the station: another system may set that slot's material later)
	const UMaterialInstanceDynamic* Own = CoolerMid.Get();
	const bool bCoolerKept = !Own || !Station || (CoolerSlot != INDEX_NONE && Station->GetMaterial(CoolerSlot) == Own);
	if (bAppliedOnce && K == Applied && Tubes == TubesFor.Get() && Station == StationFor.Get() && bCoolerKept) return;
	bAppliedOnce = true;
	Applied = K;
	TubesFor = Tubes;
	StationFor = Station;

	const FExposure& E = Exposure;
	const SSL::FGains G = SSL::Gains(E, K);
	const float Lamp = G.Lamp, CoolerLamp = G.CoolerLamp, Glow = G.Glow, CoolerGlow = G.CoolerGlow, ColourK = G.ColourK;
	const FLinearColor Tube(float(E.TubeColour.X), float(E.TubeColour.Y), float(E.TubeColour.Z));
	const FBox Room = SSL::Room();
	int32 NTubes = 0, NCooler = 0, NKept = 0;
	// The shop's lamps: the ceiling tubes down and toward the tubes' own colour, the cooler's lamp with its glow; the bay's lamps and
	// the storefront's spill on the pavement as the file has them
	const bool bTubes = Tubes && AS47Props::SetLitLook(SSL::TubesId(), Glow,
		[&](const FVector& At, const FVector& Facing, const FLinearColor& File, float& Gain, FLinearColor& Colour)
		{
			if (!Room.IsInsideOrOn(At)) { ++NKept; return; }
			if (SSL::Down(Facing)) { Gain = Lamp; Colour = File + (Tube - File) * ColourK; ++NTubes; }
			else { Gain = CoolerLamp; ++NCooler; }
		});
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
	UE_LOG(LogS47StationLook, Display, TEXT("S47: station look exposure given: lamps %.2f colour %.2f glow %.2f; %d ceiling tubes at %.2f of their lumens, %.2f of the way to %s, %d cooler lamp at %.2f, %d kept as the file has them (bay, storefront); the tubes' glow %.2f, the cooler's %.2f (%s)%s"),
		K.Lamps, K.Colour, K.Glow, NTubes, Lamp, ColourK, *SSL::V3(E.TubeColour), NCooler, CoolerLamp, NKept, Glow, CoolerGlow,
		D ? TEXT("its own instance") : CoolerGlow != 1.f ? TEXT("NOT found on the station") : TEXT("its own material"),
		bTubes ? TEXT("") : Tubes ? TEXT("; gasInsideTubes is not lit") : TEXT("; no gasInsideTubes yet"));
}

void FS47StationLook::Step()
{
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!W) return;
	const bool bFree = M->IsFreeform();
	if (bFree)
		if (UStaticMeshComponent* Station = AS47Props::PlacedMesh(SSL::StationId); Station && BuiltFor.Get() != Station) Build(Station);
	SetOn(bFree);
	StepExposure(BuiltFor.Get(), bFree);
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
	// load-if-present: either way is a pass; the line says which
	Lines.Add(FString::Printf(TEXT("PASS station look: look material %s"), L.Material.IsEmpty() ? TEXT("not named (Unreal's settings only)")
		: SSL::Here(L.Material) ? TEXT("here") : TEXT("not here (Unreal's settings only)")));
	return bOk;
}
