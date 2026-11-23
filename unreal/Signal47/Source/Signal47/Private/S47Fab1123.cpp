#include "S47Fab1123.h"
// FAB-1123: Tom's Fab/Megascans of 23 November 2026, list A (S47Fab1123.h has what and where).
#include "S47PropCatalogue.h"
#include "S47Web.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Fab1123, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47Fab1123Local
{
	TAutoConsoleVariable<int32> CvLook(TEXT("s47.look.Fab1123"), 1,
		TEXT("FAB 23 Nov (Tom's Megascans, list A, M6): 1 the three layered cliffs at the range's foot, the cracked mud on the playa, the wet coarse mud round the stock tank and the trough, the gravel road scan on Caliche's gravel lots, the KEEP OUT sign at SARO's walk gate and the HIGH VOLTAGE sign on the substation's fence, and the two cacti round the roadside outcrops (each where /Game/Licensed/Fab20261123 has it); 0 all as before. At once, either way. -S47Fab1123Off: as if nothing were imported."),
		ECVF_Default);

	// As Tools/fab20261123/import_assets.py puts them.
	const TCHAR* const Meshes[] = {
		TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL02.SM_Fab1123_CliffXL02"),
		TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL06.SM_Fab1123_CliffXL06"),
		TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14.SM_Fab1123_CliffXL14"),
		TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_Cactus11.SM_Fab1123_Cactus11"),
		TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_BranchCactus.SM_Fab1123_BranchCactus"),
		TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_SignKeepOut.SM_Fab1123_SignKeepOut"),
		TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_SignHighVoltage.SM_Fab1123_SignHighVoltage") };
	static_assert(UE_ARRAY_COUNT(Meshes) == int32(S47Fab1123::EMesh::Count), "one path per mesh");
	const TCHAR* const Mats[] = {
		TEXT("/Game/Licensed/Fab20261123/Surfaces/MI_Fab1123_StockMud.MI_Fab1123_StockMud"),
		TEXT("/Game/Licensed/Fab20261123/Surfaces/MI_Fab1123_Playa.MI_Fab1123_Playa"),
		TEXT("/Game/Licensed/Fab20261123/Surfaces/MI_Fab1123_LotGravel.MI_Fab1123_LotGravel") };
	static_assert(UE_ARRAY_COUNT(Mats) == int32(S47Fab1123::EMat::Count), "one path per material");
	// The catalogue's rows for the signs (Config/Props/catalogue.json; outside.json and substation.json place them as cat:<id>).
	const TCHAR* const SignIds[] = { TEXT("fab1123KeepOut"), TEXT("fab1123HighVoltage") };
	// What the gravel lots wore (S47Lived's lots and the town sites' paths) and the outline they keep.
	const TCHAR* const OldLotGravel = TEXT("/Game/Lived/Town/Materials/M_Lived_LotGravel.M_Lived_LotGravel");
	const TCHAR* const LotShape = TEXT("/Game/Lived/Town/Materials/Textures/T_M_Lived_LotGravel.T_M_Lived_LotGravel");

	bool bDevBefore = false;
	bool OffFlag() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("S47Fab1123Off")); return b; }

	// What has been asked for: the object when it was there and whole, null when it was not. Asked again it costs nothing.
	TMap<FString, TWeakObjectPtr<UObject>>& Asked() { static TMap<FString, TWeakObjectPtr<UObject>> M; return M; }
	template<class T> T* Find(const TCHAR* Path, TFunctionRef<bool(T*)> Whole)
	{
		if (OffFlag() || !Path || !*Path) return nullptr;
		const FString Key(Path);
		if (const TWeakObjectPtr<UObject>* Had = Asked().Find(Key))
		{
			if (Had->IsValid()) return Cast<T>(Had->Get());
			if (Had->IsExplicitlyNull()) return nullptr;
			Asked().Remove(Key);
		}
		T* Got = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Key)) ? LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (Got && !Whole(Got)) { UE_LOG(LogS47Fab1123, Warning, TEXT("S47: Fab 23 Nov: %s is incomplete; what stood there before stays"), Path); Got = nullptr; }
		else if (Got) UE_LOG(LogS47Fab1123, Display, TEXT("S47: Fab 23 Nov: %s"), Path);
		Asked().Add(Key, Got);
		return Got;
	}
	// Ready for the game: the base material's usages are what a packaged game has (they cannot be set there), so they are asked of it.
	bool Usable(const UMaterialInterface* M, bool bInstanced, bool bNanite)
	{
		const UMaterial* Base = M ? M->GetMaterial() : nullptr;
		return Base && (!bInstanced || Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes)) && (!bNanite || Base->GetUsageByFlag(MATUSAGE_Nanite));
	}

	struct FLot { TWeakObjectPtr<UDecalComponent> Decal; };
	// What the mud wore, kept as values: nothing else holds the old instance once ours is on, and the collector would take it. Its
	// parent and its scalar and vector values (FS47TruckCare sets only those) make the same instance again when the look goes off.
	struct FWas
	{
		FString Parent, Plain;   // the instance's parent, or the material itself when it is not an instance made at run time
		TArray<FScalarParameterValue> Scalars;
		TArray<FVectorParameterValue> Vectors;
		bool bKnown = false;
	};
	FWas Remember(UMaterialInterface* M)
	{
		FWas W;
		if (const UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(M))
		{
			W.Parent = D->Parent ? D->Parent->GetPathName() : FString();
			W.Scalars = D->ScalarParameterValues;
			W.Vectors = D->VectorParameterValues;
		}
		else if (M) W.Plain = M->GetPathName();
		W.bKnown = !W.Parent.IsEmpty() || !W.Plain.IsEmpty();
		return W;
	}
	UMaterialInterface* Recall(const FWas& W, UObject* Outer)
	{
		if (!W.Plain.IsEmpty()) return LoadObject<UMaterialInterface>(nullptr, *W.Plain, nullptr, LOAD_NoWarn | LOAD_Quiet);
		UMaterialInterface* Parent = W.Parent.IsEmpty() ? nullptr : LoadObject<UMaterialInterface>(nullptr, *W.Parent, nullptr, LOAD_NoWarn | LOAD_Quiet);
		UMaterialInstanceDynamic* D = Parent ? UMaterialInstanceDynamic::Create(Parent, Outer) : nullptr;
		if (!D) return nullptr;
		for (const FScalarParameterValue& V : W.Scalars) D->SetScalarParameterValueByInfo(V.ParameterInfo, V.ParameterValue);
		for (const FVectorParameterValue& V : W.Vectors) D->SetVectorParameterValueByInfo(V.ParameterInfo, V.ParameterValue);
		return D;
	}
	struct FHeld { TWeakObjectPtr<UPrimitiveComponent> C; ECollisionEnabled::Type Collision = ECollisionEnabled::NoCollision; };
	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		double Born = 0, Next = 0;
		int32 Applied = -1;                       // On() as last applied to what is held and to the lots
		TArray<FHeld> Held;
		int32 Signs = 0;                          // sign components found in this world
		TWeakObjectPtr<UInstancedStaticMeshComponent> Mud;
		FWas MudWas;
		int32 MudOn = -1;
		TWeakObjectPtr<UMaterialInterface> MudFab;   // asked once a world (Material() builds its key: not every frame)
		bool bMudFabAsked = false;
		TArray<FLot> Lots;
		TWeakObjectPtr<UMaterialInstanceDynamic> LotMid;
		TArray<S47Fab1123::FCliff> Cliffs;
	};
	FState& State() { static FState S; return S; }

	void Show(FHeld& H, bool bOn)
	{
		UPrimitiveComponent* C = H.C.Get();
		if (!C) return;
		C->SetHiddenInGame(!bOn);
		// (a hidden sign must not stop a sight ray either)
		if (H.Collision != ECollisionEnabled::NoCollision) C->SetCollisionEnabled(bOn ? H.Collision : ECollisionEnabled::NoCollision);
	}

	// The gravel lots: each decal still on the old gravel takes the scan under its outline (one instance for all of them: one outline
	// picture); with the look off, each one that still wears ours goes back.
	int32 DressLots(AS47Web* W, FState& S, bool bOn)
	{
		int32 Done = 0;
		if (!bOn)
		{
			// (the old gravel by its path: once no lot wore it, nothing held it)
			UMaterialInterface* Old = S.Lots.IsEmpty() ? nullptr : LoadObject<UMaterialInterface>(nullptr, OldLotGravel, nullptr, LOAD_NoWarn | LOAD_Quiet);
			for (const FLot& L : S.Lots)
				if (UDecalComponent* D = L.Decal.Get(); D && Old && D->GetDecalMaterial() == S.LotMid.Get()) { D->SetDecalMaterial(Old); ++Done; }
			S.Lots.Reset();
			return Done;
		}
		UMaterialInterface* Old = FindObject<UMaterialInterface>(nullptr, OldLotGravel);   // (only what is loaded can be on anything)
		UMaterialInterface* Base = Old ? S47Fab1123::Material(S47Fab1123::EMat::LotGravel) : nullptr;
		if (!Base) return 0;
		UMaterialInstanceDynamic* Mid = S.LotMid.Get();
		if (!Mid || Mid->GetOuter() != W)
		{
			Mid = UMaterialInstanceDynamic::Create(Base, W);
			if (!Mid) return 0;
			if (UTexture* Shape = LoadObject<UTexture>(nullptr, LotShape, nullptr, LOAD_NoWarn | LOAD_Quiet)) Mid->SetTextureParameterValue(TEXT("Shape"), Shape);
			// (the low mips of a scan read paler than the full texture, S47MesaRock: a lot would open white)
			Mid->SetForceMipLevelsToBeResident(true, true, -1.f);
			S.LotMid = Mid;
		}
		UWorld* World = W->GetWorld();
		for (TObjectIterator<UDecalComponent> It; It; ++It)
		{
			UDecalComponent* D = *It;
			if (!D || D->GetWorld() != World || D->GetDecalMaterial() != Old) continue;
			S.Lots.Add({ D });
			D->SetDecalMaterial(Mid);
			++Done;
		}
		return Done;
	}

	// The signs, by their mesh, wherever S47Props stood them: held, so they go with the look.
	int32 FindSigns(AS47Web* W, FState& S)
	{
		UStaticMesh* Signs[] = {
			FindObject<UStaticMesh>(nullptr, Meshes[int32(S47Fab1123::EMesh::SignKeepOut)]),
			FindObject<UStaticMesh>(nullptr, Meshes[int32(S47Fab1123::EMesh::SignHighVoltage)]) };
		if (!Signs[0] && !Signs[1]) return 0;
		UWorld* World = W->GetWorld();
		int32 Found = 0;
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			UStaticMeshComponent* C = *It;
			if (!C || C->GetWorld() != World || C->IsA<UInstancedStaticMeshComponent>()) continue;
			const UStaticMesh* M = C->GetStaticMesh();
			if (!M || (M != Signs[0] && M != Signs[1])) continue;
			if (S.Held.ContainsByPredicate([C](const FHeld& H) { return H.C.Get() == C; })) continue;
			S47Fab1123::Hold(C);
			++Found;
		}
		return Found;
	}
}

const TCHAR* S47Fab1123::MeshPath(EMesh M)
{
	const int32 I = int32(M);
	return I >= 0 && I < int32(EMesh::Count) ? S47Fab1123Local::Meshes[I] : nullptr;
}

const TCHAR* S47Fab1123::MaterialPath(EMat M)
{
	const int32 I = int32(M);
	return I >= 0 && I < int32(EMat::Count) ? S47Fab1123Local::Mats[I] : nullptr;
}

UStaticMesh* S47Fab1123::Mesh(EMesh Which)
{
	return S47Fab1123Local::Find<UStaticMesh>(MeshPath(Which), [](UStaticMesh* M)
	{
		if (M->GetNumLODs() < 1 || M->GetNumTriangles(0) <= 0 || M->GetStaticMaterials().IsEmpty()) return false;
		// (D44: a Nanite mesh whose material is not marked for Nanite draws grey in the packaged game)
		const bool bNanite = M->HasValidNaniteData();
		for (const FStaticMaterial& Slot : M->GetStaticMaterials())
			if (!S47Fab1123Local::Usable(Slot.MaterialInterface, true, bNanite)) return false;
		return true;
	});
}

UMaterialInterface* S47Fab1123::Material(EMat Which)
{
	return S47Fab1123Local::Find<UMaterialInterface>(MaterialPath(Which), [Which](UMaterialInterface* M)
	{
		const UMaterial* Base = M->GetMaterial();
		if (!Base) return false;
		// the mud goes on an instanced dome; the playa and the lots are decals
		if (Which == EMat::StockMud) return Base->MaterialDomain == MD_Surface && S47Fab1123Local::Usable(M, true, false);
		return Base->MaterialDomain == MD_DeferredDecal;
	});
}

bool S47Fab1123::Off() { return S47Fab1123Local::OffFlag(); }

bool S47Fab1123::On()
{
	return !S47Fab1123Local::OffFlag() && !S47Fab1123Local::bDevBefore && S47Fab1123Local::CvLook.GetValueOnGameThread() != 0;
}

void S47Fab1123::DevBefore(bool bBefore) { S47Fab1123Local::bDevBefore = bBefore; }

void S47Fab1123::Hold(UPrimitiveComponent* C)
{
	using namespace S47Fab1123Local;
	if (!C) return;
	FState& S = State();
	FHeld H;
	H.C = C;
	H.Collision = C->GetCollisionEnabled();
	Show(H, On());
	S.Held.Add(H);
}

void S47Fab1123::Reconcile(AS47Web* W)
{
	using namespace S47Fab1123Local;
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	FState& S = State();
	const bool bOn = On();
	const double Now = FPlatformTime::Seconds();
	if (S.World.Get() != World)
	{
		S.World = World; S.Born = Now; S.Next = 0; S.Signs = 0; S.Applied = -1;
		S.Lots.Reset();
		S.Held.RemoveAll([](const FHeld& H) { return !H.C.IsValid(); });
		S.Mud.Reset(); S.MudWas = FWas(); S.MudOn = -1; S.MudFab.Reset(); S.bMudFabAsked = false;
	}
	// The stock tank's mud: FS47TruckCare makes its patches once a world (an instanced dome, "ff:mud", on the world's actor) and never
	// sets their material again, so only the material changes here, and back.
	static const FName MudName(TEXT("ff:mud"));
	if (UInstancedStaticMeshComponent* Mud = FindObjectFast<UInstancedStaticMeshComponent>(W, MudName))
	{
		if (S.Mud.Get() != Mud) { S.Mud = Mud; S.MudWas = Remember(Mud->GetMaterial(0)); S.MudOn = -1; }
		if (bOn && !S.bMudFabAsked) { S.bMudFabAsked = true; S.MudFab = Material(EMat::StockMud); }
		UMaterialInterface* Fab = bOn && S.MudWas.bKnown ? S.MudFab.Get() : nullptr;
		const int32 Want = Fab ? 1 : 0;
		// (as before: nothing to do until ours went on)
		if (Want != S.MudOn && (Want || S.MudOn == 1))
		{
			UMaterialInterface* Was = Want ? nullptr : Recall(S.MudWas, W);
			if (Fab || Was) Mud->SetMaterial(0, Fab ? Fab : Was);
			UE_LOG(LogS47Fab1123, Display, TEXT("S47: Fab 23 Nov: the stock tank's mud %s"), Fab ? TEXT("wears the coarse mud scan, wet") : Was ? TEXT("as before") : TEXT("left on the scan (its old material would not come back)"));
		}
		S.MudOn = Want;
	}
	const int32 OnNow = bOn ? 1 : 0;
	if (OnNow != S.Applied)
	{
		S.Applied = OnNow;
		for (FHeld& H : S.Held) Show(H, bOn);
		const int32 Lots = DressLots(W, S, bOn);
		S.Next = 0;
		UE_LOG(LogS47Fab1123, Display, TEXT("S47: Fab 23 Nov: %s (%d held parts, %d gravel lots)"), bOn ? TEXT("on") : TEXT("off, as before"), S.Held.Num(), Lots);
	}
	// What comes up as the player goes: every 4 s for the first ten minutes of a world, then every 30 s (the signs only until both stand).
	if (Now < S.Next) return;
	S.Next = Now + (Now - S.Born < 600. ? 4. : 30.);
	if (S.Signs < 2 && Now - S.Born < 600.) S.Signs += FindSigns(W, S);
	if (bOn)
	{
		const int32 More = DressLots(W, S, true);
		if (More) UE_LOG(LogS47Fab1123, Display, TEXT("S47: Fab 23 Nov: the gravel road scan on %d more gravel lots"), More);
	}
}

void S47Fab1123::NoteCliffs(const TArray<FCliff>& Cliffs) { S47Fab1123Local::State().Cliffs = Cliffs; }

bool S47Fab1123::NearestCliff(double RoadX, double RoadZ, FCliff& Out)
{
	const TArray<FCliff>& All = S47Fab1123Local::State().Cliffs;
	double Best = 1e30;
	for (const FCliff& C : All)
	{
		const double D = FMath::Square(C.Road.X - RoadX) + FMath::Square(C.Road.Z - RoadZ);
		if (D < Best) { Best = D; Out = C; }
	}
	return !All.IsEmpty();
}

S47Fab1123::FPlaya S47Fab1123::Playa() { return FPlaya(); }

TArray<FVector2D> S47Fab1123::PlayaTiles(double Tile)
{
	TArray<FVector2D> Out;
	const FPlaya P = Playa();
	if (!(Tile > 1)) return Out;
	const double C = FMath::Cos(FMath::DegreesToRadians(P.TurnDeg)), Sn = FMath::Sin(FMath::DegreesToRadians(P.TurnDeg));
	const double Reach = FMath::Max(P.RadiusX, P.RadiusZ) + P.TearM;
	// A tile is laid where any of nine points over it lies within the region and its torn edge (the material does the rest).
	const auto Inside = [&](double X, double Z)
	{
		const double Dx = X - P.X, Dz = Z - P.Z, Qx = Dx * C + Dz * Sn, Qz = -Dx * Sn + Dz * C;
		return FMath::Sqrt(FMath::Square(Qx / P.RadiusX) + FMath::Square(Qz / P.RadiusZ)) <= 1 + P.TearM / FMath::Min(P.RadiusX, P.RadiusZ);
	};
	const int32 N = FMath::CeilToInt(Reach / Tile);
	for (int32 J = -N; J < N; ++J) for (int32 I = -N; I < N; ++I)
	{
		const double X0 = P.X + I * Tile, Z0 = P.Z + J * Tile;
		bool bIn = false;
		for (int32 A = 0; A <= 2 && !bIn; ++A) for (int32 B = 0; B <= 2 && !bIn; ++B) bIn = Inside(X0 + A * Tile / 2, Z0 + B * Tile / 2);
		if (bIn) Out.Add(FVector2D(X0 + Tile / 2, Z0 + Tile / 2));
	}
	return Out;
}

void S47Fab1123::Report(TArray<FString>& Lines)
{
	using namespace S47Fab1123Local;
	const FState& S = State();
	int32 MeshesHere = 0, MatsHere = 0;
	for (int32 I = 0; I < int32(EMesh::Count); ++I) MeshesHere += Mesh(EMesh(I)) ? 1 : 0;
	for (int32 I = 0; I < int32(EMat::Count); ++I) MatsHere += Material(EMat(I)) ? 1 : 0;
	Lines.Add(FString::Printf(TEXT("FAB 23 Nov (s47.look.Fab1123 %d%s%s): %d of %d meshes and %d of %d materials in this build"), CvLook.GetValueOnGameThread(),
		OffFlag() ? TEXT(", -S47Fab1123Off") : TEXT(""), bDevBefore ? TEXT(", F10 before") : TEXT(""), MeshesHere, int32(EMesh::Count), MatsHere, int32(EMat::Count)));
	Lines.Add(FString::Printf(TEXT("  stock tank mud: %s"), !S.Mud.IsValid() ? TEXT("no patches laid yet in this world") : S.MudOn == 1 ? TEXT("the coarse mud scan, wet") : TEXT("as before")));
	Lines.Add(FString::Printf(TEXT("  gravel lots on the gravel road scan: %d"), S.Lots.Num()));
	Lines.Add(FString::Printf(TEXT("  held with the look (cacti, signs): %d, of them signs %d"), S.Held.Num(), S.Signs));
	Lines.Add(FString::Printf(TEXT("  cliffs at the range's foot: %d"), S.Cliffs.Num()));
}

bool S47Fab1123::SelfTest(TArray<FString>& Lines)
{
	using namespace S47Fab1123Local;
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { Lines.Add(FString::Printf(TEXT("%s Fab 23 Nov: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); bAll &= bOk; };
	// Every path private, under the one folder, its object named as its package.
	bool bPaths = true;
	TArray<const TCHAR*> All;
	for (int32 I = 0; I < int32(EMesh::Count); ++I) All.Add(MeshPath(EMesh(I)));
	for (int32 I = 0; I < int32(EMat::Count); ++I) All.Add(MaterialPath(EMat(I)));
	for (const TCHAR* P : All)
	{
		const FString Path(P ? P : TEXT(""));
		FString Package, Object;
		bPaths &= Path.StartsWith(TEXT("/Game/Licensed/Fab20261123/")) && Path.Split(TEXT("."), &Package, &Object) && Package.EndsWith(TEXT("/") + Object)
			&& (Object.StartsWith(TEXT("SM_Fab1123_")) || Object.StartsWith(TEXT("MI_Fab1123_")));
	}
	Check(bPaths && All.Num() == 10 && !MeshPath(EMesh::Count) && !MaterialPath(EMat::Count), TEXT("10 private assets under /Game/Licensed/Fab20261123, each named as its package"));
	// Without the assets nothing is drawn and nothing is swapped.
	Check(!Find<UMaterialInterface>(TEXT("/Game/Licensed/Fab20261123/NotThere.NotThere"), [](UMaterialInterface*) { return true; }), TEXT("an asset not here gives nothing (what stood there stays)"));
	Reconcile(nullptr);
	Hold(nullptr);
	// The signs' catalogue rows: here or not, they are in the catalogue as the placements ask, at the mesh's path, bought, small, front +Y.
	bool bRows = true;
	for (int32 I = 0; I < UE_ARRAY_COUNT(SignIds); ++I)
	{
		const S47PropCatalogue::FEntry* E = S47PropCatalogue::Find(SignIds[I]);
		bRows &= E && E->Asset == MeshPath(I == 0 ? EMesh::SignKeepOut : EMesh::SignHighVoltage) && E->bLicensed && E->SizeCm.GetMax() < 60 && E->SizeCm.GetMin() > 0 && E->Front == TEXT("+Y");
	}
	Check(bRows, TEXT("the KEEP OUT and HIGH VOLTAGE signs are catalogue rows (fab1123KeepOut, fab1123HighVoltage) at the meshes' paths; without the pack no sign stands"));
	// The switch: an F10 before picture is the old look whatever the cvar says, and gives it back.
	const bool bWas = bDevBefore;
	DevBefore(true);
	const bool bBefore = !On();
	DevBefore(bWas);
	Check(bBefore, TEXT("an F10 before picture shows the old look (s47.look.Fab1123 0)"));
	// The playa: on the event place, wider than it, the same tiles each time, none far off.
	const FPlaya P = Playa();
	const TArray<FVector2D> T1 = PlayaTiles(30), T2 = PlayaTiles(30);
	bool bTiles = T1.Num() == T2.Num() && T1.Num() >= 8 && T1.Num() <= 40;
	for (int32 I = 0; I < T1.Num() && bTiles; ++I) bTiles &= T1[I] == T2[I] && FVector2D::Distance(T1[I], FVector2D(P.X, P.Z)) < FMath::Max(P.RadiusX, P.RadiusZ) + P.TearM + 30;
	Check(bTiles && P.X == 900 && P.Z == 500 && FMath::Min(P.RadiusX, P.RadiusZ) > 40 && PlayaTiles(0).IsEmpty(),
		FString::Printf(TEXT("the playa: %d tiles of 30 m round land:playa (900, 500), %.0f by %.0f m, the same each time"), T1.Num(), P.RadiusX * 2, P.RadiusZ * 2));
	// Here or not: either way a pass, the line says which.
	int32 Here = 0;
	for (int32 I = 0; I < int32(EMesh::Count); ++I) Here += FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(MeshPath(EMesh(I))))) ? 1 : 0;
	for (int32 I = 0; I < int32(EMat::Count); ++I) Here += FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(MaterialPath(EMat(I))))) ? 1 : 0;
	Lines.Add(FString::Printf(TEXT("PASS Fab 23 Nov: %d of 10 assets in this build%s"), Here, Here ? TEXT("") : TEXT(" (none: everything stands as before)")));
	return bAll;
}
