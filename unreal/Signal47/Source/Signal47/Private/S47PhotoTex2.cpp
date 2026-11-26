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
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47PhotoTex2, Log, All);

namespace S47PhotoTex2Local
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.look.PhotoTex2"), 1,
		TEXT("TEXTURES-PHOTO second round: 1 the farm's barn boards, the substation's pad and gravel, the motel's pool deck, the school's VCT floor and chalkboards and the farm house's plank floors (and the one-storey house's linoleum and plaster) wear Tom's ChatGPT pictures (/Game/PhotoTex2, when in the build); 0 the old materials, as before. Takes effect within a few seconds, either way."),
		ECVF_Default);
	// U, V: when not 0, the picture's repeats over one UV unit of the old mesh (MapU/MapV, NormalU/V, RoughU/V of a dynamic instance made here), for a
	// row whose instance was imported with photo_tex.py PT2's guess of the mesh's UV unit before the mesh was known (uvm / span: the instance says 1).
	struct FRow { const TCHAR* Old; const TCHAR* New; float U = 0, V = 0; };
	// The old material and its instance. Only these have a material that nothing else shares (the rows of photo_tex.py PT2 left out have no single
	// material to stand on: the motel's stucco, the doors, the road's two).
	const FRow Rows[] = {
		{ TEXT("/Game/FarmBuildings/Materials/M_Farm_Board.M_Farm_Board"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_BarnWood.MI_PT2_BarnWood") },
		{ TEXT("/Game/Substation/Materials/M_Substation_Concrete.M_Substation_Concrete"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_SubPad.MI_PT2_SubPad") },
		{ TEXT("/Game/Substation/Materials/M_Substation_Gravel.M_Substation_Gravel"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_SubGravel.MI_PT2_SubGravel") },
		{ TEXT("/Game/MotelV2/Materials/M_MotelV2_PoolDeck.M_MotelV2_PoolDeck"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_MotelPoolDeck.MI_PT2_MotelPoolDeck") },
		// 26 Nov: the school V2 (caliche_school.py: M_Floor the VCT at 3.6576 m a UV unit, M_Chalk the classroom boards at 2 m); the picture is
		// 1.2 m of VCT and a 2 x 1 m board. M_Floor is also the basement's floors and the E2 areaway's.
		{ TEXT("/Game/Free/Town/caliche_school/Materials/M_Floor.M_Floor"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_SchoolVct.MI_PT2_SchoolVct"), 3.048f, 3.048f },
		{ TEXT("/Game/Free/Town/caliche_school/Materials/M_Chalk.M_Chalk"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_SchoolChalkboard.MI_PT2_SchoolChalkboard"), 1.f, 2.f },
		// The Alderete house V2's floors and the slab's underside (S47FarmWorld puts M_Alderete_PlankClean on the structure's M_Alderete_Plank
		// slots; the structure's own UVs are a metre, assumed from S47FarmWorld's note); the picture is 2 m of boards.
		{ TEXT("/Game/AldereteV2/Materials/M_Alderete_PlankClean.M_Alderete_PlankClean"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_PlankFloor.MI_PT2_PlankFloor"), .5f, .5f },
		// The one-storey house (Lived/Farm, s47.FarmV2 0; ArtSource/Lived/house/build_house.py uvscale: planks 2 m, linoleum 1.2 m, plaster 3 m a UV
		// unit). Its plaster is the inside walls and ceilings only (the outside is M_Farm_Stucco); the linoleum the kitchen's and the bath's floors.
		// M_House_Plank is also V2's floors when M_Alderete_PlankClean is not in the build.
		{ TEXT("/Game/Lived/Farm/Materials/M_House_Plank.M_House_Plank"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_PlankFloor.MI_PT2_PlankFloor"), 1.f, 1.f },
		{ TEXT("/Game/Lived/Farm/Materials/M_House_Lino.M_House_Lino"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_Linoleum.MI_PT2_Linoleum") },
		{ TEXT("/Game/Lived/Farm/Materials/M_House_Plaster.M_House_Plaster"), TEXT("/Game/PhotoTex2/Materials/MI_PT2_PlasterInt.MI_PT2_PlasterInt") },
	};
	constexpr int32 RowNum = UE_ARRAY_COUNT(Rows);
	struct FSwap { int32 Slot = 0; TWeakObjectPtr<UMaterialInterface> Was; TWeakObjectPtr<UMaterialInterface> Now; };
	TMap<TWeakObjectPtr<UStaticMeshComponent>, TArray<FSwap>> Swapped;   // what stands where, to put back
	TWeakObjectPtr<UWorld> Seen;
	double Born = 0, Next = 0;
	int32 LastOn = -1;
	int32 LastLogged = -1;
	TWeakObjectPtr<UMaterialInstanceDynamic> Scaled[RowNum];   // a row's dynamic instance with its own repeats (U, V), this world's

	// The instance for a row when it is in the build (a package on disk and loads); null otherwise. Looked for once a pass.
	UMaterialInterface* Loaded(const FRow& R)
	{
		if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(R.New)))) return nullptr;
		return LoadObject<UMaterialInterface>(nullptr, R.New, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	// What goes on the slots: the instance itself, or (a row with U, V) a dynamic instance of it with those repeats, made once a world and kept while
	// a slot holds it.
	UMaterialInterface* Replacement(int32 Index)
	{
		const FRow& R = Rows[Index];
		UMaterialInterface* Mi = Loaded(R);
		if (!Mi || R.U <= 0 || R.V <= 0) return Mi;
		if (UMaterialInstanceDynamic* Have = Scaled[Index].Get()) return Have;
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Mi, GetTransientPackage());
		if (!Mid) return Mi;
		static const TCHAR* const Params[][2] = { { TEXT("MapU"), TEXT("MapV") }, { TEXT("NormalU"), TEXT("NormalV") }, { TEXT("RoughU"), TEXT("RoughV") } };
		for (const auto& P : Params)
		{
			Mid->SetVectorParameterValue(FName(P[0]), FLinearColor(R.U, 0, 0, 0));
			Mid->SetVectorParameterValue(FName(P[1]), FLinearColor(0, R.V, 0, 0));
		}
		Scaled[Index] = Mid;
		return Mid;
	}
	// Is M the row's picture (its instance, or a dynamic instance of it)?
	bool IsPicture(const UMaterialInterface* M, const UMaterialInterface* Mi)
	{
		for (; M; )
		{
			if (M == Mi) return true;
			const UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(M);
			M = D ? D->Parent.Get() : nullptr;
		}
		return false;
	}
	bool Usable(const UStaticMeshComponent* C, const UMaterialInterface* M)
	{
		const UMaterial* Base = M ? M->GetMaterial() : nullptr;
		if (!Base) return false;
		const bool bInstanced = C->IsA<UInstancedStaticMeshComponent>(), bNanite = C->GetStaticMesh() && C->GetStaticMesh()->HasValidNaniteData();
		return !((bInstanced && !Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes)) || (bNanite && !Base->GetUsageByFlag(MATUSAGE_Nanite)));
	}
}

int32 S47PhotoTex2::RowCount() { return S47PhotoTex2Local::RowNum; }

void S47PhotoTex2::Kick() { S47PhotoTex2Local::Next = 0; }

void S47PhotoTex2::Report(UWorld* World, TArray<FString>& Lines)
{
	using namespace S47PhotoTex2Local;
	Lines.Add(FString::Printf(TEXT("photo textures 2 (s47.look.PhotoTex2 %d): %d rows"), CvOn.GetValueOnGameThread(), RowNum));
	if (!World) return;
	for (int32 Index = 0; Index < RowNum; ++Index)
	{
		const FRow& R = Rows[Index];
		const UMaterialInterface* Old = FindObject<UMaterialInterface>(nullptr, R.Old);
		const UMaterialInterface* Mi = Loaded(R);
		int32 OldSlots = 0, NewSlots = 0;
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			const UStaticMeshComponent* C = *It;
			if (!C || C->GetWorld() != World || !C->IsRegistered() || !C->GetStaticMesh()) continue;
			for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
			{
				const UMaterialInterface* Cur = C->GetMaterial(Slot);
				if (Mi && IsPicture(Cur, Mi)) { ++NewSlots; continue; }
				for (const UMaterialInterface* M = Cur; M && Old; M = Cast<UMaterialInstance>(M) ? Cast<UMaterialInstance>(M)->Parent.Get() : nullptr)
					if (M == Old) { ++OldSlots; break; }
			}
		}
		Lines.Add(FString::Printf(TEXT("%s -> %s%s: %d slots the picture, %d the old%s%s"), *FPaths::GetBaseFilename(R.Old), *FPaths::GetBaseFilename(R.New),
			R.U > 0 ? *FString::Printf(TEXT(" (repeats %.3g x %.3g a UV unit)"), R.U, R.V) : TEXT(""), NewSlots, OldSlots,
			Old ? TEXT("") : TEXT(", the old material not loaded here"), Mi ? TEXT("") : TEXT(", the instance not in this build")));
	}
}

int32 S47PhotoTex2::Dress(AS47Web* W)
{
	using namespace S47PhotoTex2Local;
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return 0;
	const int32 On = CvOn.GetValueOnGameThread() != 0 ? 1 : 0;
	// Every 4 s for the first ten minutes of a world (its parts come up as the player goes), then every 30 s; at once when the cvar changes.
	const double Now = FPlatformTime::Seconds();
	if (Seen.Get() != World) { Seen = World; Born = Now; Next = 0; Swapped.Reset(); LastOn = -1; for (TWeakObjectPtr<UMaterialInstanceDynamic>& Sc : Scaled) Sc.Reset(); }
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
	for (int32 Index = 0; Index < RowNum; ++Index)
	{
		const UMaterialInterface* Old = FindObject<UMaterialInterface>(nullptr, Rows[Index].Old);
		if (!Old) continue;
		if (UMaterialInterface* New = Replacement(Index)) Map.Add(Old, New);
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
