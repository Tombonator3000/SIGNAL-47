// MESAS-20261201: see S47Mesas.h.
#include "S47Mesas.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "UObject/Package.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Mesas, Log, All);

namespace S47MesasLocal
{
	TAutoConsoleVariable<int32> CvMesas(TEXT("s47.look.Mesas"), 1,
		TEXT("MESAS-20261201 (Tom 1 Dec: mesas, not only round hills): 1 five mesas, a butte and a spire 4-11 km out round Freeform's land (SM_S47_Mesas, Tools/mesas), with the range; 0 as before. At once, either way."),
		ECVF_Default);
	const TCHAR* const MeshPath = TEXT("/Game/Mesas/SM_S47_Mesas.SM_S47_Mesas");
	const TCHAR* const MaterialPath = TEXT("/Game/Mesas/M_S47_Mesa.M_S47_Mesa");
	// what the material shares with the range's (import_mesas.py), copied from the range's MID whenever it changes
	const TCHAR* const Vectors[] = { TEXT("HazeColor"), TEXT("GroundTint"), TEXT("FootVertexColor"), TEXT("ShrubColor"), TEXT("RockTint") };
	const TCHAR* const Scalars[] = { TEXT("HazeMost"), TEXT("HazeStartM"), TEXT("HazeScaleM") };

	struct FState
	{
		TWeakObjectPtr<AS47Web> World;
		TWeakObjectPtr<UStaticMeshComponent> C;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		bool bTried = false, bShown = false;
		double NextTone = 0;
		FString Note = TEXT("not made");
	};
	FState& State() { static FState S; return S; }
	bool CommandLineOff() { static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("S47MesasOff")); return bOff; }

	void Make(AS47Web* W, UStaticMeshComponent* Range, FState& S)
	{
		S.bTried = true;
		USceneComponent* Parent = Range->GetAttachParent();
		if (!Parent) { S.Note = TEXT("the range has no parent: no mesas"); return; }
		if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(MeshPath)))) { S.Note = TEXT("SM_S47_Mesas is not imported: no mesas"); return; }
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, MaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh || !Material) { S.Note = TEXT("the mesas' mesh or material would not load: no mesas"); return; }
		const double Started = FPlatformTime::Seconds();
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Material, W);
		auto* C = NewObject<UStaticMeshComponent>(W, TEXT("S47Mesas"));
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);   // (as the range: a mesa's shadow would lie across the plain for kilometres)
		C->SetVisibleInRayTracing(false);
		C->bAffectDistanceFieldLighting = false;
		C->SetupAttachment(Parent);
		C->RegisterComponent();
		// in the range's own frame (build_mesas.py writes road-local x, height, z - 2060, as build_range.py)
		C->SetRelativeTransform(Range->GetRelativeTransform());
		if (Mid) { Mid->SetForceMipLevelsToBeResident(true, true, -1.f); C->SetMaterial(0, Mid); }
		C->SetVisibility(false);
		C->SetHiddenInGame(true);
		S.C = C; S.Mid = Mid; S.World = W;
		S.Note = FString::Printf(TEXT("made: %d triangles in the fallback, on %s, in %.1f ms"), Mesh->GetNumTriangles(0), *Parent->GetName(), (FPlatformTime::Seconds() - Started) * 1000);
		UE_LOG(LogS47Mesas, Display, TEXT("S47: mesas %s"), *S.Note);
	}

	void Tone(FState& S, UMaterialInstanceDynamic* From)
	{
		UMaterialInstanceDynamic* To = S.Mid.Get();
		if (!To || !From) return;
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

bool S47Mesas::On() { return S47MesasLocal::CvMesas.GetValueOnGameThread() != 0 && !S47MesasLocal::CommandLineOff(); }

void S47Mesas::Reconcile(AS47Web* W, UStaticMeshComponent* Range, UMaterialInstanceDynamic* RangeMid)
{
	namespace L = S47MesasLocal;
	if (!W) return;
	L::FState& S = L::State();
	if (S.World.Get() != W) { S = L::FState(); S.World = W; }   // a new world: made again for it, if wanted
	const bool bRangeShown = Range && Range->IsVisible() && !Range->bHiddenInGame;
	const bool bWant = On() && bRangeShown && !W->HasBakedTerrainRoads();
	if (S.bTried && !S.C.IsValid() && S.Mid.IsValid()) { S = L::FState(); S.World = W; }   // made once, then lost: made again
	if (bWant && !S.bTried) L::Make(W, Range, S);
	UStaticMeshComponent* C = S.C.Get();
	// (review: a range parent rebuilt inside the same web would leave these detached, their relative frame read as a world one)
	if (C && Range && Range->GetAttachParent() && C->GetAttachParent() != Range->GetAttachParent())
		C->AttachToComponent(Range->GetAttachParent(), FAttachmentTransformRules::KeepRelativeTransform);
	const bool bShow = bWant && C;
	if (C && bShow != S.bShown)
	{
		S.bShown = bShow;
		C->SetVisibility(bShow);
		C->SetHiddenInGame(!bShow);
	}
	if (bShow)
	{
		// the range's frame moves with the area (S47HighwayLandscape): so do these
		if (!C->GetRelativeTransform().Equals(Range->GetRelativeTransform(), .01)) C->SetRelativeTransform(Range->GetRelativeTransform());
		const double Now = FPlatformTime::Seconds();
		if (Now >= S.NextTone) { S.NextTone = Now + .5; L::Tone(S, RangeMid); }
	}
}

UStaticMeshComponent* S47Mesas::Component() { return S47MesasLocal::State().C.Get(); }
UMaterialInstanceDynamic* S47Mesas::OwnMid() { return S47MesasLocal::State().Mid.Get(); }

void S47Mesas::Report(const AS47Web*, TArray<FString>& Lines)
{
	const S47MesasLocal::FState& S = S47MesasLocal::State();
	Lines.Add(FString::Printf(TEXT("mesas: %s, %s (s47.look.Mesas %d)"), *S.Note, S.bShown ? TEXT("shown") : TEXT("hidden"), S47MesasLocal::CvMesas.GetValueOnGameThread()));
}
