#include "S47PhotoTex2.h"
#include "HAL/IConsoleManager.h"
#include "S47Web.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47PhotoTex2, Log, All);

namespace S47PhotoTex2Local
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.look.PhotoTex2"), 1,
		TEXT("TEXTURES-PHOTO second round: 1 the farm's barn boards, the substation's pad and gravel and the motel's pool deck wear Tom's ChatGPT pictures (/Game/PhotoTex2, when in the build); 0 the old materials, as before. Takes effect within a few seconds, either way."),
		ECVF_Default);
	struct FRow { const TCHAR* Old; const TCHAR* New; };
	// The old material and its instance. Only these have a material that nothing else shares (the rows of photo_tex.py PT2 with an empty list are baked and
	// imported but not wired: no single material to stand on).
	const FRow Rows[] = {
		{ TEXT("/Game/FarmBuildings/Materials/M_Farm_Board.M_Farm_Board"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_BarnWood.MI_PT2_BarnWood") },
		{ TEXT("/Game/Substation/Materials/M_Substation_Concrete.M_Substation_Concrete"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_SubPad.MI_PT2_SubPad") },
		{ TEXT("/Game/Substation/Materials/M_Substation_Gravel.M_Substation_Gravel"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_SubGravel.MI_PT2_SubGravel") },
		{ TEXT("/Game/MotelV2/Materials/M_MotelV2_PoolDeck.M_MotelV2_PoolDeck"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_MotelPoolDeck.MI_PT2_MotelPoolDeck") },
	};
	struct FSwap { int32 Slot = 0; TWeakObjectPtr<UMaterialInterface> Was; TWeakObjectPtr<UMaterialInterface> Now; };
	TMap<TWeakObjectPtr<UStaticMeshComponent>, TArray<FSwap>> Swapped;   // what stands where, to put back
	TWeakObjectPtr<UWorld> Seen;
	double Born = 0, Next = 0;
	int32 LastOn = -1;
	int32 LastLogged = -1;

	// The instance for a row when it is in the build (a package on disk and loads); null otherwise. Looked for once a pass.
	UMaterialInterface* Replacement(const FRow& R)
	{
		if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(R.New)))) return nullptr;
		return LoadObject<UMaterialInterface>(nullptr, R.New, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	bool Usable(const UStaticMeshComponent* C, const UMaterialInterface* M)
	{
		const UMaterial* Base = M ? M->GetMaterial() : nullptr;
		if (!Base) return false;
		const bool bInstanced = C->IsA<UInstancedStaticMeshComponent>(), bNanite = C->GetStaticMesh() && C->GetStaticMesh()->HasValidNaniteData();
		return !((bInstanced && !Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes)) || (bNanite && !Base->GetUsageByFlag(MATUSAGE_Nanite)));
	}
}

int32 S47PhotoTex2::RowCount() { return UE_ARRAY_COUNT(S47PhotoTex2Local::Rows); }
const TCHAR* S47PhotoTex2::OldPath(int32 Row) { return S47PhotoTex2Local::Rows[Row].Old; }
const TCHAR* S47PhotoTex2::NewPath(int32 Row) { return S47PhotoTex2Local::Rows[Row].New; }

int32 S47PhotoTex2::Dress(AS47Web* W)
{
	using namespace S47PhotoTex2Local;
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return 0;
	const int32 On = CvOn.GetValueOnGameThread() != 0 ? 1 : 0;
	// Every 4 s for the first ten minutes of a world (its parts come up as the player goes), then every 30 s; at once when the cvar changes.
	const double Now = FPlatformTime::Seconds();
	if (Seen.Get() != World) { Seen = World; Born = Now; Next = 0; Swapped.Reset(); LastOn = -1; }
	if (On == LastOn && Now < Next) return 0;
	Next = Now + (Now - Born < 600. ? 4. : 30.);
	LastOn = On;
	int32 Done = 0;
	if (!On)
	{
		// Back to what stood there: only a slot that still holds the instance we put.
		for (TPair<TWeakObjectPtr<UStaticMeshComponent>, TArray<FSwap>>& P : Swapped)
		{
			UStaticMeshComponent* C = P.Key.Get();
			if (!C) continue;
			for (const FSwap& S : P.Value)
				if (UMaterialInterface* Was = S.Was.Get(); Was && C->GetNumMaterials() > S.Slot && C->GetMaterial(S.Slot) == S.Now.Get()) { C->SetMaterial(S.Slot, Was); ++Done; }
		}
		Swapped.Reset();
		if (Done) UE_LOG(LogS47PhotoTex2, Display, TEXT("S47: photo textures 2: %d slots back to their old materials (s47.look.PhotoTex2 0)"), Done);
		return Done;
	}
	// Forget components that are gone.
	for (auto It = Swapped.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
	// Only the old materials that are loaded can be on anything (FindObject: nothing is loaded for this); only the instances that are in the build.
	TMap<const UMaterialInterface*, UMaterialInterface*> Map;
	for (const FRow& R : Rows)
	{
		const UMaterialInterface* Old = FindObject<UMaterialInterface>(nullptr, R.Old);
		if (!Old) continue;
		if (UMaterialInterface* New = Replacement(R)) Map.Add(Old, New);
	}
	if (Map.IsEmpty()) return 0;
	int32 Refused = 0;
	for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
	{
		UStaticMeshComponent* C = *It;
		if (!C || C->GetWorld() != World || !C->IsRegistered() || !C->GetStaticMesh()) continue;
		for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
		{
			UMaterialInterface* Cur = C->GetMaterial(Slot);
			UMaterialInterface* New = nullptr;
			for (UMaterialInterface* M = Cur; M && !New;)
			{
				if (UMaterialInterface* const* Hit = Map.Find(M)) New = *Hit;
				const UMaterialInstance* I = Cast<UMaterialInstance>(M);
				M = I ? I->Parent.Get() : nullptr;
			}
			if (!New || New == Cur) continue;
			if (!Usable(C, New)) { ++Refused; continue; }
			FSwap S; S.Slot = Slot; S.Was = Cur; S.Now = New;
			Swapped.FindOrAdd(C).Add(S);
			C->SetMaterial(Slot, New);
			++Done;
		}
	}
	if (Done || Refused != LastLogged)
		UE_LOG(LogS47PhotoTex2, Display, TEXT("S47: photo textures 2: %d more slots wear the pictures%s"), Done,
			Refused ? *FString::Printf(TEXT(" (%d left as they were: the instance's master is not marked for instanced or Nanite meshes)"), Refused) : TEXT(""));
	LastLogged = Refused;
	return Done;
}
