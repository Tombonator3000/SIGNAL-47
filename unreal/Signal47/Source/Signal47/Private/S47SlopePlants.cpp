// SLOPEPLANTS-20261201: see S47SlopePlants.h.
#include "S47SlopePlants.h"
#include "S47Nature.h"
#include "S47Megaplants.h"
#include "S47Web.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SlopePlants, Log, All);

namespace S47SlopePlantsLocal
{
	TAutoConsoleVariable<int32> CvPlants(TEXT("s47.look.SlopePlants"), 1,
		TEXT("SLOPEPLANTS-20261201: 1 junipers, creosote, mormon tea, yucca and grama on the range's hills and the mesas (Tools/slopeplants, S47SlopePlants.h); 0 bare slopes as before. At once, either way."),
		ECVF_Default);
	TAutoConsoleVariable<int32> CvShadow(TEXT("s47.look.SlopePlantsShadow"), 0,
		TEXT("SLOPEPLANTS-20261201: 1 the slope junipers cast shadows (costs shadow-map time over kilometres of them); 0 (default) none of the slope plants do."),
		ECVF_Default);
	TAutoConsoleVariable<float> CvFarGrow(TEXT("s47.look.SlopePlantsFarGrow"), .5f,
		TEXT("SLOPEPLANTS-20261201: how much a slope plant swells from 1.5 km to 5.5 km away (material FarGrow), so a far juniper stays a dot of a pixel or two; 0 none."),
		ECVF_Default);

	const TCHAR* const MeshDir = TEXT("/Game/FreeformTerrain/SlopePlants");
	const TCHAR* const DataName = TEXT("slope_plants");
	// what the plants' material shares with the range's (import_slopeplants.py), copied from the range's MID whenever it changes
	const TCHAR* const Vectors[] = { TEXT("HazeColor") };
	const TCHAR* const Scalars[] = { TEXT("HazeMost"), TEXT("HazeStartM"), TEXT("HazeScaleM") };
	constexpr int32 RecordBytes = 16;
	constexpr float BoundsScale = 1.6f;   // (the far swell moves vertices out of the mesh's own bounds)

	struct FKind
	{
		FString Stem;
		double CullM = 3000;
		TArray<FTransform> Local;
		TArray<float> NatureDy;   // NATURE-20261201: cm the old range stands over the nature range under each (0: the same)
		TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> C;
		bool bJuniper = false;
		int32 NatureWas = -1;   // NATURE-20261201: the range its instances stand on: 1 the nature range (as baked), 0 the old one (NatureDy added)
	};

	struct FState
	{
		TWeakObjectPtr<AS47Web> World;
		TArray<FKind> Kinds;
		TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Mids;
		int32 NextKind = 0, Instances = 0, Built = 0;
		bool bLoaded = false, bFailed = false, bShown = false;
		int32 ShadowWas = -1;
		double DyStepM = 0;
		float GrowWas = -1;
		int32 AirWas = -1;   // NAir last written on the plants' MIDs (1 the range's air, 0 none)
		double NextTone = 0, BuildMs = 0;
		FString Inputs, Note = TEXT("not made");
	};
	FState& State() { static FState S; return S; }
	bool CommandLineOff() { static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("S47SlopePlantsOff")); return bOff; }

	/** slope_plants.json and .bin (bake_slopeplants.py) into each kind's transforms, in the range mesh's own frame (cm). */
	bool Load(FState& S)
	{
		const FString Dir = FPaths::ProjectContentDir() / TEXT("FreeformTerrain");
		FString Text;
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToString(Text, *(Dir / (FString(DataName) + TEXT(".json")))) || !FFileHelper::LoadFileToArray(Bytes, *(Dir / (FString(DataName) + TEXT(".bin"))), FILEREAD_Silent))
		{
			S.Note = TEXT("no slope_plants.json/.bin in Content/FreeformTerrain: no slope plants");
			return false;
		}
		TSharedPtr<FJsonObject> J;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid())
		{
			S.Note = TEXT("slope_plants.json does not parse: no slope plants");
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* KindNames = nullptr;
		const TSharedPtr<FJsonObject>* Culls = nullptr;
		if (!J->TryGetArrayField(TEXT("kinds"), KindNames) || !J->TryGetObjectField(TEXT("culls_m"), Culls) || Bytes.Num() % RecordBytes != 0)
		{
			S.Note = TEXT("slope_plants.json lacks kinds or culls, or the .bin is not whole records: no slope plants");
			return false;
		}
		for (const TSharedPtr<FJsonValue>& Name : *KindNames)
		{
			FKind& K = S.Kinds.AddDefaulted_GetRef();
			K.Stem = Name->AsString();
			(*Culls)->TryGetNumberField(K.Stem, K.CullM);
			K.bJuniper = K.Stem.Contains(TEXT("Juniper"));
		}
		const TSharedPtr<FJsonObject>* In = nullptr;
		if (J->TryGetObjectField(TEXT("inputs"), In))
			S.Inputs = FString::Printf(TEXT("range %s, mesas %s"), *(*In)->GetStringField(TEXT("range_sha256")).Left(10), *(*In)->GetStringField(TEXT("mesas_sha256")).Left(10));
		// NATURE-20261201 (Tools/nature/plants_dy.py): baked on SM_S47_NatureRange, each record's spare byte the old range's height over it
		J->TryGetNumberField(TEXT("nature_dy_step_m"), S.DyStepM);
		const int32 N = Bytes.Num() / RecordBytes;
		const uint8* P = Bytes.GetData();
		for (int32 I = 0; I < N; ++I, P += RecordBytes)
		{
			float X = 0, Y = 0, Z = 0;
			FMemory::Memcpy(&X, P, 4);
			FMemory::Memcpy(&Y, P + 4, 4);
			FMemory::Memcpy(&Z, P + 8, 4);
			const int32 Kind = P[12];
			if (!S.Kinds.IsValidIndex(Kind) || !FMath::IsFinite(X) || !FMath::IsFinite(Y) || !FMath::IsFinite(Z)) continue;
			const double Yaw = P[13] * (360.0 / 256.0);
			const double Size = .5 + P[14] / 255.0 * 1.5;
			// the range's GLB is (x east, y up, z south) in metres; imported, its mesh is (x, z, y) in centimetres
			S.Kinds[Kind].Local.Emplace(FRotator(0, Yaw, 0).Quaternion(), FVector(X * 100.0, Z * 100.0, Y * 100.0), FVector(Size));
			S.Kinds[Kind].NatureDy.Add(S.DyStepM > 0 ? float((int32(P[15]) - 128) * S.DyStepM * 100.0) : 0.f);
			++S.Instances;
		}
		return true;
	}

	/** The kind's transforms on the range now drawn: as baked on the nature range, or lifted by NatureDy onto the old one. */
	TArray<FTransform> Placed(const FState& S, FKind& K, bool bNature)
	{
		K.NatureWas = bNature ? 1 : 0;
		if (bNature || S.DyStepM <= 0) return K.Local;
		TArray<FTransform> Out = K.Local;
		for (int32 I = 0; I < Out.Num() && I < K.NatureDy.Num(); ++I) Out[I].AddToTranslation(FVector(0, 0, K.NatureDy[I]));
		return Out;
	}

	/** One kind's component (one a frame, so the first showing is not one long hitch). */
	void MakeKind(AS47Web* W, UStaticMeshComponent* Range, FState& S, FKind& K)
	{
		if (!K.Local.Num()) return;
		const FString Path = FString::Printf(TEXT("%s/%s.%s"), MeshDir, *K.Stem, *K.Stem);
		if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))) { UE_LOG(LogS47SlopePlants, Warning, TEXT("S47: slope plants: %s is not imported"), *K.Stem); return; }
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh) return;
		auto* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(W, *FString::Printf(TEXT("S47SlopePlants_%s"), *K.Stem));
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(K.bJuniper && CvShadow.GetValueOnGameThread() != 0);
		C->SetVisibleInRayTracing(false);
		C->bAffectDistanceFieldLighting = false;
		C->bAffectDynamicIndirectLighting = false;   // (small and many: Lumen gains nothing from them)
		C->BoundsScale = BoundsScale;
		const int32 CullCm = FMath::Max(100, FMath::RoundToInt32(K.CullM * 100));
		C->SetCullDistances(FMath::RoundToInt32(CullCm * .9), CullCm);
		C->bAutoRebuildTreeOnInstanceChanges = false;
		C->SetupAttachment(Range->GetAttachParent());
		C->RegisterComponent();
		C->SetRelativeTransform(Range->GetRelativeTransform());
		// one MID per material the models use, shared by every component that draws with it
		if (UMaterialInterface* Base = Mesh->GetMaterial(0))
		{
			UMaterialInstanceDynamic* Mid = nullptr;
			for (const TWeakObjectPtr<UMaterialInstanceDynamic>& Weak : S.Mids)
				if (UMaterialInstanceDynamic* Have = Weak.Get()) if (Have->Parent == Base) Mid = Have;
			if (!Mid)
			{
				Mid = UMaterialInstanceDynamic::Create(Base, W);
				S.Mids.Add(Mid);
				S.GrowWas = -1;   // (a new MID: FarGrow and NAir written again on it)
				S.AirWas = -1;
			}
			for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) C->SetMaterial(Slot, Mid);
		}
		// (on the mesh the range actually has now, not on what s47.look.Nature asks for)
		C->AddInstances(Placed(S, K, S47Nature::IsNatureMesh(Range->GetStaticMesh())), false, false, false);
		C->BuildTreeIfOutdated(true, true);
		C->SetVisibility(false);
		C->SetHiddenInGame(true);
		K.C = C;
		++S.Built;
	}

	void Tone(FState& S, UMaterialInstanceDynamic* From)
	{
		const float Grow = FMath::Max(0.f, CvFarGrow.GetValueOnGameThread());
		const bool bGrow = !FMath::IsNearlyEqual(Grow, S.GrowWas);
		S.GrowWas = Grow;
		// NATURE-20261201 (s47.look.Nature): the range's air, its light and how much it dims, as the range takes them
		UMaterialInstanceDynamic* Air = S47Nature::AirSource();
		const int32 AirNow = Air ? 1 : 0;
		const bool bAir = AirNow != S.AirWas;
		S.AirWas = AirNow;
		for (const TWeakObjectPtr<UMaterialInstanceDynamic>& Weak : S.Mids)
		{
			UMaterialInstanceDynamic* To = Weak.Get();
			if (!To) continue;
			if (bGrow) To->SetScalarParameterValue(TEXT("FarGrow"), Grow);
			if (bAir) To->SetScalarParameterValue(TEXT("NAir"), float(AirNow));
			if (Air)
			{
				FLinearColor Light, Was;
				float Absorb = 1.f, AbsorbWas = 0.f;
				if (Air->GetVectorParameterValue(TEXT("NHazeLight"), Light) && (!To->GetVectorParameterValue(TEXT("NHazeLight"), Was) || !Was.Equals(Light, 1e-5f))) To->SetVectorParameterValue(TEXT("NHazeLight"), Light);
				if (Air->GetScalarParameterValue(TEXT("NHazeAbsorb"), Absorb) && (!To->GetScalarParameterValue(TEXT("NHazeAbsorb"), AbsorbWas) || FMath::Abs(AbsorbWas - Absorb) > 1e-5f)) To->SetScalarParameterValue(TEXT("NHazeAbsorb"), Absorb);
			}
			if (!From) continue;
			for (const TCHAR* Name : Vectors)
			{
				FLinearColor V, Was;
				if (From->GetVectorParameterValue(FName(Name), V) && (!To->GetVectorParameterValue(FName(Name), Was) || !Was.Equals(V, 1e-4f))) To->SetVectorParameterValue(FName(Name), V);
			}
			for (const TCHAR* Name : Scalars)
			{
				float V = 0, Was = 0;
				if (From->GetScalarParameterValue(FName(Name), V) && (!To->GetScalarParameterValue(FName(Name), Was) || FMath::Abs(Was - V) > 1e-4f)) To->SetScalarParameterValue(FName(Name), V);
			}
		}
	}

	void Show(FState& S, bool bShow)
	{
		S.bShown = bShow;
		for (FKind& K : S.Kinds)
			if (UHierarchicalInstancedStaticMeshComponent* C = K.C.Get())
			{
				C->SetVisibility(bShow);
				C->SetHiddenInGame(!bShow);
			}
	}
}

bool S47SlopePlants::On() { return S47SlopePlantsLocal::CvPlants.GetValueOnGameThread() != 0 && !S47SlopePlantsLocal::CommandLineOff(); }

void S47SlopePlants::Reconcile(AS47Web* W, UStaticMeshComponent* Range, UMaterialInstanceDynamic* RangeMid)
{
	namespace L = S47SlopePlantsLocal;
	if (!W) return;
	L::FState& S = L::State();
	if (S.World.Get() != W) { S = L::FState(); S.World = W; }   // a new world: made again for it, if wanted
	const bool bRangeShown = Range && Range->GetAttachParent() && Range->IsVisible() && !Range->bHiddenInGame;
	const bool bWant = On() && bRangeShown && !S47Megaplants::Low() && !W->HasBakedTerrainRoads();
	if (bWant && !S.bLoaded && !S.bFailed)
	{
		const double Started = FPlatformTime::Seconds();
		S.bLoaded = L::Load(S);
		S.bFailed = !S.bLoaded;
		S.BuildMs += (FPlatformTime::Seconds() - Started) * 1000;
		if (S.bFailed) UE_LOG(LogS47SlopePlants, Display, TEXT("S47: slope plants: %s"), *S.Note);
	}
	// a model a frame until every kind has its component
	if (bWant && S.bLoaded && S.NextKind < S.Kinds.Num())
	{
		const double Started = FPlatformTime::Seconds();
		const int32 BuiltWas = S.Built;
		L::MakeKind(W, Range, S, S.Kinds[S.NextKind++]);
		S.BuildMs += (FPlatformTime::Seconds() - Started) * 1000;
		if (S.NextKind == S.Kinds.Num())
		{
			S.Note = FString::Printf(TEXT("made: %d plants in %d of %d models (%s), in %.1f ms"), S.Instances, S.Built, S.Kinds.Num(), *S.Inputs, S.BuildMs);
			UE_LOG(LogS47SlopePlants, Display, TEXT("S47: slope plants %s"), *S.Note);
		}
		if (S.Built != BuiltWas) S.bShown = false;   // (the new component is hidden: show it below)
	}
	const bool bShow = bWant && S.Built > 0;
	if (bShow != S.bShown) L::Show(S, bShow);
	if (!bShow) return;
	// the range's frame moves with the area (S47HighwayLandscape), and its parent may be rebuilt: so do these
	const int32 Shadow = L::CvShadow.GetValueOnGameThread() != 0 ? 1 : 0;
	const bool bShadowChanged = Shadow != S.ShadowWas;
	S.ShadowWas = Shadow;
	for (L::FKind& K : S.Kinds)
	{
		UHierarchicalInstancedStaticMeshComponent* C = K.C.Get();
		if (!C) continue;
		if (C->GetAttachParent() != Range->GetAttachParent()) C->AttachToComponent(Range->GetAttachParent(), FAttachmentTransformRules::KeepRelativeTransform);
		if (!C->GetRelativeTransform().Equals(Range->GetRelativeTransform(), .01)) C->SetRelativeTransform(Range->GetRelativeTransform());
		if (bShadowChanged) C->SetCastShadow(K.bJuniper && Shadow != 0);
	}
	// NATURE-20261201: the range's mesh swapped (s47.look.Nature turned, or the nature range missing or put back): the plants onto the
	// range now drawn, kind by kind, so one built while the other range was on is moved as well
	if (S.DyStepM > 0)
	{
		const bool bNature = S47Nature::IsNatureMesh(Range->GetStaticMesh());
		for (L::FKind& K : S.Kinds)
			if (UHierarchicalInstancedStaticMeshComponent* C = K.C.Get(); C && K.NatureWas != (bNature ? 1 : 0) && C->GetInstanceCount() == K.Local.Num())
			{
				C->BatchUpdateInstancesTransforms(0, L::Placed(S, K, bNature), false, true, true);
				C->BuildTreeIfOutdated(true, true);
			}
	}
	const double Now = FPlatformTime::Seconds();
	if (Now >= S.NextTone) { S.NextTone = Now + .5; L::Tone(S, RangeMid); }
}

void S47SlopePlants::Report(const AS47Web*, TArray<FString>& Lines)
{
	const S47SlopePlantsLocal::FState& S = S47SlopePlantsLocal::State();
	Lines.Add(FString::Printf(TEXT("slope plants: %s, %s (s47.look.SlopePlants %d, shadow %d, far grow %.2f)"), *S.Note, S.bShown ? TEXT("shown") : TEXT("hidden"),
		S47SlopePlantsLocal::CvPlants.GetValueOnGameThread(), S47SlopePlantsLocal::CvShadow.GetValueOnGameThread(), S47SlopePlantsLocal::CvFarGrow.GetValueOnGameThread()));
}
