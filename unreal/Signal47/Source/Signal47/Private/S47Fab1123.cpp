#include "S47Fab1123.h"
// FAB-1123: Tom's Fab/Megascans of 23 November 2026, list A (S47Fab1123.h has what and where).
#include "S47Fab1123B.h"
#include "S47Megaplants.h"
#include "S47PropCatalogue.h"
#include "S47Props.h"
#include "S47RoadTerrain.h"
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
#include "UObject/Package.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Fab1123, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47Fab1123Local
{
	TAutoConsoleVariable<int32> CvLook(TEXT("s47.look.Fab1123"), 1,
		TEXT("FAB 23 Nov (Tom's Megascans, list A, M6): 1 the three layered cliffs at the range's foot, the cracked mud on the playa, the dark wet coarse mud round the stock tank and the trough, the gravel road scan on Caliche's gravel lots, the KEEP OUT sign at SARO's walk gate and the HIGH VOLTAGE sign on the substation's fence, and cactus medium 11 round the roadside outcrops (each where /Game/Licensed/Fab20261123 has it); 0 all as before. At once, either way. -S47Fab1123Off: as if nothing were imported."),
		ECVF_Default);
	// F10 of d190 (Tom's pictures, fab23-cacti-now-close): the large branch cactus is a saguaro, which grows only in the Sonoran desert
	// (Arizona and Sonora), not in New Mexico: the same mistake as a Joshua tree (MODELLER.md; S47Props' region rule). Off by default.
	constexpr int32 SaguaroDefault = 0;
	TAutoConsoleVariable<int32> CvSaguaro(TEXT("s47.look.Fab1123Saguaro"), SaguaroDefault,
		TEXT("FAB 23 Nov: 1 the large branch cactus (a saguaro) stands round the roadside outcrops again, three round each, shown with s47.look.Fab1123 1; 0 (the default) none: a saguaro grows only in the Sonoran desert (Arizona), not in New Mexico (as no Joshua tree, MODELLER.md), and its spots go to cactus medium 11 at its own size. Read when the roadside nature is built, as the world begins."),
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
	// The catalogue's rows for the signs (Config/Props/catalogue.json; outside.json and substation.json place them as cat:<id>, under the
	// same id, which is how AS47Props::PlacedMesh finds them), and their meshes.
	const TCHAR* const SignIds[] = { TEXT("fab1123KeepOut"), TEXT("fab1123HighVoltage") };
	const S47Fab1123::EMesh SignMeshes[] = { S47Fab1123::EMesh::SignKeepOut, S47Fab1123::EMesh::SignHighVoltage };
	constexpr int32 SignCount = int32(UE_ARRAY_COUNT(SignIds));
	constexpr uint8 AllSigns = (1u << SignCount) - 1;
	static_assert(UE_ARRAY_COUNT(SignMeshes) == UE_ARRAY_COUNT(SignIds), "one mesh per sign");
	// What the gravel lots wore (S47Lived's lots and the town sites' paths) and the outline they keep.
	const TCHAR* const OldLotGravel = TEXT("/Game/Lived/Town/Materials/M_Lived_LotGravel.M_Lived_LotGravel");
	const TCHAR* const LotShape = TEXT("/Game/Lived/Town/Materials/Textures/T_M_Lived_LotGravel.T_M_Lived_LotGravel");
	constexpr float LotSpanM = 2.5f;

	// The stock tank's mud. F10 of d190 (Tom's pictures, fab23-tankmud-now-close): on MI_Fab1123_StockMud's own values (tint .62 .54 .47,
	// roughness the scan's times .55 less .04, about .41) the patches read as bright orange-red discs, sRGB 209 119 84 against the soil's
	// 154 114 82 round them: the coarse mud scan is a red clay (T_Fab1123_MudCoarse_BaseColor's mean .333 .117 .065 linear, MudScan), and
	// a tint that only darkens it keeps it orange. Churned mud round a tank, wet enough to bog the truck, is darker, browner and greyer than
	// the dry soil, and shines: a tint that takes the red out (the scan's mean comes to about .046 .035 .025 linear, sRGB 61 53 44 before
	// the light), the hollows at full depth, the clods' relief a little stronger, and the scan's roughness (.76 to .91, mean .82) brought to
	// .21 to .40 (mean .28), a wet sheen. Set on a dynamic instance of the FAB instance when the look comes on (MudMid): no re-import, and
	// MI_Fab1123_StockMud keeps its values. The parameters are M_Fab1123_WorldSurface's (Tools/fab20261123/import_assets.py layer):
	// colour times Tint times lerp(1, AO, AOStrength); roughness saturate(R * RoughnessScale + RoughnessAdd); SpanM stays the scan's 2 m.
	struct FMudLook
	{
		FLinearColor Tint = FLinearColor(.15f, .325f, .42f, 1.f);
		float AOStrength = 1.f, NormalStrength = 1.15f, RoughnessScale = 1.2f, RoughnessAdd = -.7f;
		double Rough(double Scan) const { return FMath::Clamp(Scan * RoughnessScale + RoughnessAdd, 0., 1.); }
	};
	// T_Fab1123_MudCoarse measured (2K, as imported): the colour's mean (linear), the ORH roughness's least, mean and most, its AO's mean.
	struct FMudScan { double R = .333, G = .117, B = .065, RoughMin = .761, Rough = .816, RoughMax = .914, AO = .919; };
	// The scan's mean colour under a tint, with the hollows (linear albedo, before the light; pure).
	FLinearColor MudAlbedo(const FMudScan& Scan, const FMudLook& L)
	{
		const double AO = FMath::Lerp(1., Scan.AO, FMath::Clamp(double(L.AOStrength), 0., 1.));
		return FLinearColor(float(Scan.R * L.Tint.R * AO), float(Scan.G * L.Tint.G * AO), float(Scan.B * L.Tint.B * AO), 1.f);
	}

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
		double Born = 0, NextSigns = 0;
		int32 Applied = -1;                       // On() as last applied to what is held and to the lots
		TArray<FHeld> Held;
		uint8 SignsHeld = 0;                      // which of SignIds are held in this world (bit I)
		TWeakObjectPtr<UInstancedStaticMeshComponent> Mud;
		FWas MudWas;
		int32 MudOn = -1;
		// The scan, dark and wet (FMudLook): asked once each time the look comes on (Material() builds its key: not every frame), made
		// only when there is none on this world's actor. Nothing holds it while the old mud is on, so the collector may take it then; asked
		// again when the look comes back, it is made again only if it went.
		TWeakObjectPtr<UMaterialInstanceDynamic> MudMid;
		bool bMudFabAsked = false;
		TArray<FLot> Lots;                        // every gravel lot DressLot was given (S47Lived, S47TownSites), worn or not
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

	// The gravel lots (FAB-1123 review: no object scan; S47Lived and S47TownSites hand each lot to DressLot as they make it).
	// The scan for this world's lots: one instance for all of them (one outline picture), made when first wanted; null without the pack.
	UMaterialInstanceDynamic* LotMid(AS47Web* W, FState& S)
	{
		UMaterialInstanceDynamic* Mid = S.LotMid.Get();
		if (Mid && Mid->GetOuter() == W) return Mid;
		UMaterialInterface* Base = S47Fab1123::Material(S47Fab1123::EMat::LotGravel);
		Mid = Base ? UMaterialInstanceDynamic::Create(Base, W) : nullptr;
		if (!Mid) return nullptr;
		if (UTexture* Shape = LoadObject<UTexture>(nullptr, LotShape, nullptr, LOAD_NoWarn | LOAD_Quiet)) Mid->SetTextureParameterValue(TEXT("Shape"), Shape);
		// F10 of d188 (Tom's «teatralsk»): on the scan's own values the feed store's lot read from 12 m as one flat beige, sRGB 192 168 136
		// with p10 to p90 within 11, between the old pale sand and the soil: no gravel to be seen. Stones a quarter bigger (2.5 m to the
		// scan), its hollows at full depth and its relief stronger, and a little greyer (the gravel's own mean, .19 .15 .12 linear, comes out
		// about sRGB 170 158 140 by day).
		Mid->SetScalarParameterValue(TEXT("SpanM"), LotSpanM);
		Mid->SetScalarParameterValue(TEXT("AOStrength"), 1.f);
		Mid->SetScalarParameterValue(TEXT("NormalStrength"), 1.25f);
		Mid->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.96f, 1.f, 1.08f, 1.f));
		// (the low mips of a scan read paler than the full texture, S47MesaRock: a lot would open white)
		Mid->SetForceMipLevelsToBeResident(true, true, -1.f);
		S.LotMid = Mid;
		return Mid;
	}
	// The stock tank's mud: one dynamic instance of MI_Fab1123_StockMud with FMudLook's values, on the world's actor (as LotMid), made
	// when the look comes on and there is none; null without the pack. Never asked per frame (Reconcile's bMudFabAsked).
	UMaterialInstanceDynamic* MudMid(AS47Web* W, FState& S)
	{
		UMaterialInstanceDynamic* Mid = S.MudMid.Get();
		if (Mid && Mid->GetOuter() == W) return Mid;
		UMaterialInterface* Base = S47Fab1123::Material(S47Fab1123::EMat::StockMud);
		Mid = Base ? UMaterialInstanceDynamic::Create(Base, W) : nullptr;
		if (!Mid) return nullptr;
		const FMudLook L;
		Mid->SetVectorParameterValue(TEXT("Tint"), L.Tint);
		Mid->SetScalarParameterValue(TEXT("AOStrength"), L.AOStrength);
		Mid->SetScalarParameterValue(TEXT("NormalStrength"), L.NormalStrength);
		Mid->SetScalarParameterValue(TEXT("RoughnessScale"), L.RoughnessScale);
		Mid->SetScalarParameterValue(TEXT("RoughnessAdd"), L.RoughnessAdd);
		S.MudMid = Mid;
		return Mid;
	}
	// One lot to the look: the scan on it while it wears the old gravel (bOn), the old gravel back while it wears the scan (!bOn); a
	// decal wearing anything else is left as it is. What it is to wear, null for no change (pure: the self-test asks it).
	UMaterialInterface* Switched(const UMaterialInterface* Has, UMaterialInterface* Old, UMaterialInterface* Scan, bool bOn)
	{
		if (!Old || !Scan || Has != (bOn ? Old : Scan)) return nullptr;
		return bOn ? Scan : Old;
	}
	bool DressOne(UDecalComponent* D, UMaterialInterface* Old, UMaterialInterface* Scan, bool bOn)
	{
		UMaterialInterface* To = D ? Switched(D->GetDecalMaterial(), Old, Scan, bOn) : nullptr;
		if (To) D->SetDecalMaterial(To);
		return To != nullptr;
	}
	// Every lot given so far to the look, when the look changes.
	int32 DressLots(AS47Web* W, FState& S, bool bOn)
	{
		S.Lots.RemoveAll([](const FLot& L) { return !L.Decal.IsValid(); });
		if (S.Lots.IsEmpty()) return 0;
		UMaterialInterface* Scan = bOn ? LotMid(W, S) : S.LotMid.Get();
		if (!Scan) return 0;
		// (the old gravel by its path: while every lot wore the scan nothing held it)
		UMaterialInterface* Old = LoadObject<UMaterialInterface>(nullptr, OldLotGravel, nullptr, LOAD_NoWarn | LOAD_Quiet);
		int32 Done = 0;
		for (const FLot& L : S.Lots) Done += DressOne(L.Decal.Get(), Old, Scan, bOn) ? 1 : 0;
		return Done;
	}

	// The signs where S47Props stood them (AS47Web::BeginPlay), by their placement id and their mesh: held, so they go with the look.
	// AS47Props::PlacedMesh looks in its own list of what it placed: no object scan.
	void FindSigns(UWorld* World, FState& S)
	{
		static const FString Ids[] = { FString(SignIds[0]), FString(SignIds[1]) };
		static_assert(UE_ARRAY_COUNT(Ids) == SignCount, "one id string per sign");
		for (int32 I = 0; I < SignCount; ++I)
		{
			if (S.SignsHeld & (1u << I)) continue;
			UStaticMeshComponent* C = AS47Props::PlacedMesh(Ids[I]);
			if (!C || C->GetWorld() != World) continue;
			const UStaticMesh* Want = FindObject<UStaticMesh>(nullptr, Meshes[int32(SignMeshes[I])]);
			if (!Want || C->GetStaticMesh() != Want) continue;
			S47Fab1123::Hold(C);
			S.SignsHeld |= uint8(1u << I);
		}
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

bool S47Fab1123::Saguaro() { return S47Fab1123Local::CvSaguaro.GetValueOnGameThread() != 0; }

S47Fab1123::EMesh S47Fab1123::OutcropCactus(EMesh Planned, bool bSaguaro)
{
	return Planned == EMesh::BranchCactus && !bSaguaro ? EMesh::Cactus11 : Planned;
}

void S47Fab1123::Hold(UPrimitiveComponent* C)
{
	using namespace S47Fab1123Local;
	if (!C) return;
	FState& S = State();
	// (once: a second hold would take the collision it switched off for the one to give back)
	if (S.Held.ContainsByPredicate([C](const FHeld& H) { return H.C.Get() == C; })) return;
	FHeld H;
	H.C = C;
	H.Collision = C->GetCollisionEnabled();
	Show(H, On());
	S.Held.Add(H);
}

void S47Fab1123::DressLot(AS47Web* W, UDecalComponent* Lot)
{
	using namespace S47Fab1123Local;
	if (!W || !Lot || OffFlag()) return;
	// (only a lot on the old gravel: it is loaded, it has just been put on this one)
	UMaterialInterface* Old = FindObject<UMaterialInterface>(nullptr, OldLotGravel);
	if (!Old || Lot->GetDecalMaterial() != Old) return;
	FState& S = State();
	S.Lots.RemoveAll([](const FLot& L) { return !L.Decal.IsValid(); });
	if (!S.Lots.ContainsByPredicate([Lot](const FLot& L) { return L.Decal.Get() == Lot; })) S.Lots.Add({ Lot });
	if (On()) DressOne(Lot, Old, LotMid(W, S), true);
}

void S47Fab1123::Reconcile(AS47Web* W)
{
	using namespace S47Fab1123Local;
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	S47Fab1123B::Reconcile(W); // FAB-1123B (s47.look.Fab1123B, s47.look.Fab1123Pump): list B's pieces and the gas station's pump follow theirs
	FState& S = State();
	const bool bOn = On();
	if (S.World.Get() != World)
	{
		S.World = World; S.Born = FPlatformTime::Seconds(); S.NextSigns = 0; S.SignsHeld = 0; S.Applied = -1;
		// (what this world made before its first frame here stays: S47Lived's lots and RouteNature's cacti may come first)
		S.Lots.RemoveAll([World](const FLot& L) { const UDecalComponent* D = L.Decal.Get(); return !D || D->GetWorld() != World; });
		S.Held.RemoveAll([World](const FHeld& H) { const UPrimitiveComponent* C = H.C.Get(); return !C || C->GetWorld() != World; });
		S.Mud.Reset(); S.MudWas = FWas(); S.MudOn = -1; S.MudMid.Reset(); S.bMudFabAsked = false;
	}
	// The stock tank's mud: FS47TruckCare makes its patches once a world (an instanced dome, "ff:mud", on the world's actor) and never
	// sets their material again, so only the material changes here, and back. It wears our dynamic instance of the scan (MudMid,
	// FMudLook: dark and wet), made when the look comes on, never per frame.
	static const FName MudName(TEXT("ff:mud"));
	if (UInstancedStaticMeshComponent* Mud = FindObjectFast<UInstancedStaticMeshComponent>(W, MudName))
	{
		if (S.Mud.Get() != Mud) { S.Mud = Mud; S.MudWas = Remember(Mud->GetMaterial(0)); S.MudOn = -1; }
		if (bOn && !S.bMudFabAsked) { S.bMudFabAsked = true; MudMid(W, S); }
		UMaterialInterface* Fab = bOn && S.MudWas.bKnown ? S.MudMid.Get() : nullptr;
		const int32 Want = Fab ? 1 : 0;
		// (as before: nothing to do until ours went on)
		if (Want != S.MudOn && (Want || S.MudOn == 1))
		{
			UMaterialInterface* Was = Want ? nullptr : Recall(S.MudWas, W);
			if (Fab || Was) Mud->SetMaterial(0, Fab ? Fab : Was);
			UE_LOG(LogS47Fab1123, Display, TEXT("S47: Fab 23 Nov: the stock tank's mud %s"), Fab ? TEXT("wears the coarse mud scan, dark and wet") : Was ? TEXT("as before") : TEXT("left on the scan (its old material would not come back)"));
		}
		S.MudOn = Want;
	}
	const int32 OnNow = bOn ? 1 : 0;
	if (OnNow != S.Applied)
	{
		S.Applied = OnNow;
		for (FHeld& H : S.Held) Show(H, bOn);
		const int32 Lots = DressLots(W, S, bOn);
		if (!bOn) S.bMudFabAsked = false;   // (asked again when the look comes back, made again only if it went: FState's note)
		UE_LOG(LogS47Fab1123, Display, TEXT("S47: Fab 23 Nov: %s (%d held parts, %d of %d gravel lots changed)"), bOn ? TEXT("on") : TEXT("off, as before"), S.Held.Num(), Lots, S.Lots.Num());
	}
	// The signs: S47Props stands them as the world begins; asked of its list every 4 s in a world's first ten minutes until both are
	// held, then never again (none in a build without the pack).
	if (S.SignsHeld == AllSigns) return;
	const double Now = FPlatformTime::Seconds();
	if (Now < S.NextSigns || Now - S.Born > 600.) return;
	S.NextSigns = Now + 4.;
	FindSigns(World, S);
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

const TArray<S47Fab1123::FCliff>& S47Fab1123::AllCliffs() { return S47Fab1123Local::State().Cliffs; }

double S47Fab1123::HighwayM(double RoadX, double RoadZ)
{
	const double Along = FMath::Clamp(RoadZ, S47RoadTerrain::HWY.Z0, S47RoadTerrain::HWY.Z1);
	return FMath::Sqrt(FMath::Square(RoadX) + FMath::Square(RoadZ - Along));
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

void S47Fab1123::Pieces(EPieces Which, TArray<FVector>& OutWorld)
{
	using namespace S47Fab1123Local;
	const FState& S = State();
	if (Which == EPieces::Lots)
	{
		for (const FLot& L : S.Lots) if (const UDecalComponent* D = L.Decal.Get()) OutWorld.Add(D->GetComponentLocation());
		return;
	}
	if (Which == EPieces::Mud)
	{
		if (const UInstancedStaticMeshComponent* Mud = S.Mud.Get())
			for (int32 I = 0; I < Mud->GetInstanceCount(); ++I) { FTransform T; if (Mud->GetInstanceTransform(I, T, true)) OutWorld.Add(T.GetLocation()); }
		return;
	}
	// the cacti: the held instanced plants (the signs are single meshes)
	for (const FHeld& H : S.Held)
		if (const UInstancedStaticMeshComponent* C = Cast<UInstancedStaticMeshComponent>(H.C.Get()))
		{
			const UStaticMesh* Plant = C->GetStaticMesh();
			const FVector Middle = Plant ? Plant->GetBoundingBox().GetCenter() : FVector::ZeroVector;
			for (int32 I = 0; I < C->GetInstanceCount(); ++I) { FTransform T; if (C->GetInstanceTransform(I, T, true)) OutWorld.Add(T.TransformPosition(Middle)); }
		}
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
	const FMudLook Look;
	const FMudScan Scan;
	Lines.Add(FString::Printf(TEXT("  stock tank mud: %s (tint %.3f %.3f %.3f, roughness %.2f to %.2f)"), !S.Mud.IsValid() ? TEXT("no patches laid yet in this world") : S.MudOn == 1 ? TEXT("the coarse mud scan, dark and wet") : TEXT("as before"),
		Look.Tint.R, Look.Tint.G, Look.Tint.B, Look.Rough(Scan.RoughMin), Look.Rough(Scan.RoughMax)));
	Lines.Add(FString::Printf(TEXT("  the large branch cactus (a saguaro, Sonoran, not New Mexico): %s"), Saguaro() ? TEXT("stands round the outcrops (s47.look.Fab1123Saguaro 1)") : TEXT("none, its spots to cactus 11 (s47.look.Fab1123Saguaro 0)")));
	int32 Lots = 0, Dressed = 0;
	for (const FLot& L : S.Lots) if (const UDecalComponent* D = L.Decal.Get()) { ++Lots; Dressed += S.LotMid.IsValid() && D->GetDecalMaterial() == S.LotMid.Get() ? 1 : 0; }
	Lines.Add(FString::Printf(TEXT("  gravel lots on the gravel road scan: %d of %d"), Dressed, Lots));
	Lines.Add(FString::Printf(TEXT("  held with the look (cacti, signs): %d, of them signs %d"), S.Held.Num(), FMath::CountBits(S.SignsHeld)));
	Lines.Add(FString::Printf(TEXT("  cliffs at the range's foot: %d"), S.Cliffs.Num()));
	S47Megaplants::Report(Lines);   // (MEGAPLANTS-20261123: USE_PLAN section 3, s47.look.Megaplants)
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
	DressLot(nullptr, nullptr);
	// The switch on a lot, both ways, on stand-ins (the engine's default material as the old gravel, two passing instances of it as
	// the scan and as something else): the scan goes on only over the old gravel, comes off only where it is, nothing else changes.
	{
		UMaterialInterface* Old = UMaterial::GetDefaultMaterial(MD_Surface);
		UMaterialInterface* Scan = Old ? UMaterialInstanceDynamic::Create(Old, GetTransientPackage()) : nullptr;
		UMaterialInterface* Else = Old ? UMaterialInstanceDynamic::Create(Old, GetTransientPackage()) : nullptr;
		const bool bSwitch = Old && Scan && Else && Old != Scan && Else != Old && Else != Scan
			&& Switched(Old, Old, Scan, true) == Scan && !Switched(Scan, Old, Scan, true)
			&& Switched(Scan, Old, Scan, false) == Old && !Switched(Old, Old, Scan, false)
			&& !Switched(Else, Old, Scan, true) && !Switched(Else, Old, Scan, false) && !Switched(nullptr, Old, Scan, true)
			&& !Switched(Old, Old, nullptr, true) && !Switched(nullptr, nullptr, Scan, false);
		Check(bSwitch, TEXT("a gravel lot takes the scan with the look and the old gravel back without it (s47.look.Fab1123 0); nothing else is touched"));
	}
	// The signs' catalogue rows: here or not, they are in the catalogue as the placements ask, at the mesh's path, bought, small, front +Y.
	bool bRows = true;
	for (int32 I = 0; I < SignCount; ++I)
	{
		const S47PropCatalogue::FEntry* E = S47PropCatalogue::Find(SignIds[I]);
		bRows &= E && E->Asset == MeshPath(SignMeshes[I]) && E->bLicensed && E->SizeCm.GetMax() < 60 && E->SizeCm.GetMin() > 0 && E->Front == TEXT("+Y");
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
	// F10 of d188: it reads from the player's height (the scan at 6 m or more, so its cracks are 30 cm or more across; paler and less red
	// than the scan; a solid middle over half its radius), and Reach says middle, solid, edge and outside as the region does.
	const double Solid = P.Solid(), Along = P.RadiusX * .5;
	const double Cx = FMath::Cos(FMath::DegreesToRadians(P.TurnDeg)), Sx = FMath::Sin(FMath::DegreesToRadians(P.TurnDeg));
	const bool bReach = P.Reach(P.X, P.Z) < 1e-9 && FMath::IsNearlyEqual(P.Reach(P.X + Cx * Along, P.Z + Sx * Along), .5, 1e-6)
		&& FMath::IsNearlyEqual(P.Reach(P.X - Sx * P.RadiusZ, P.Z + Cx * P.RadiusZ), 1., 1e-6) && P.Reach(P.X + 2 * P.RadiusX, P.Z) > 1;
	Check(bReach && P.SpanM >= 6 && P.AOStrength >= 1 && P.NormalStrength > 1 && P.Tint.B > P.Tint.G && P.Tint.G > P.Tint.R && Solid > .5,
		FString::Printf(TEXT("the playa reads: cracks on a %.0f m scan, relief %.1f, hollows %.1f, the scan greyed toward pale (tint %.2f %.2f %.2f), solid to %.0f %% of its radius"),
			P.SpanM, P.NormalStrength, P.AOStrength, P.Tint.R, P.Tint.G, P.Tint.B, Solid * 100));
	// F10 of d190: the stock tank's mud reads dark and wet, not orange (FMudLook on the scan's measured mean): its albedo dark but not black,
	// brown rather than grey (red over green over blue), much less saturated than the red clay of the scan, and a sheen that is no mirror.
	{
		const FMudScan Scan;
		const FMudLook Look;
		const FLinearColor A = MudAlbedo(Scan, Look);
		const double Luma = A.R * .2126 + A.G * .7152 + A.B * .0722;
		const double Sat = (A.R - A.B) / FMath::Max(double(A.R), 1e-6), ScanSat = (Scan.R - Scan.B) / Scan.R;
		const double Rough = Look.Rough(Scan.Rough), RoughLo = Look.Rough(Scan.RoughMin), RoughHi = Look.Rough(Scan.RoughMax);
		Check(Luma > .025 && Luma < .06 && A.R > A.G && A.G > A.B && Sat > .2 && Sat < ScanSat * .6 && Rough > .2 && Rough < .35 && RoughLo > .15 && RoughHi < .45
			&& Look.AOStrength >= 1 && Look.NormalStrength >= 1,
			FString::Printf(TEXT("the stock tank's mud reads dark and wet: the scan's mean comes to albedo %.3f %.3f %.3f (luminance %.3f; saturation %.0f %%, the scan's %.0f %%), roughness %.2f (%.2f to %.2f)"),
				A.R, A.G, A.B, Luma, Sat * 100, ScanSat * 100, Rough, RoughLo, RoughHi));
		// (MudMid sets them by name, and a name the material lacks would be passed over without a word)
		UMaterialInterface* Mi = OffFlag() ? nullptr : Material(EMat::StockMud);
		bool bNames = true;
		if (Mi)
		{
			float Value = 0;
			FLinearColor Colour;
			bNames = Mi->GetVectorParameterValue(FName(TEXT("Tint")), Colour);
			for (const TCHAR* Name : { TEXT("AOStrength"), TEXT("NormalStrength"), TEXT("RoughnessScale"), TEXT("RoughnessAdd"), TEXT("SpanM") })
				bNames &= Mi->GetScalarParameterValue(FName(Name), Value);
		}
		Check(bNames, FString::Printf(TEXT("the stock tank's mud: %s"), Mi ? TEXT("MI_Fab1123_StockMud has Tint, AOStrength, NormalStrength, RoughnessScale, RoughnessAdd and SpanM, which MudMid sets")
			: TEXT("MI_Fab1123_StockMud not used here (not in this build, or -S47Fab1123Off): the mud stands as before")));
	}
	// F10 of d190: no saguaro round the outcrops by default (it grows only in the Sonoran desert, not in New Mexico, as no Joshua tree): the
	// switch is off unless asked, the plan gives its spots to cactus 11, and nothing held in this world draws the branch cactus while off.
	{
		const UStaticMesh* Branch = FindObject<UStaticMesh>(nullptr, Meshes[int32(EMesh::BranchCactus)]);
		int32 Standing = 0;
		for (const FHeld& H : State().Held)
			if (const UInstancedStaticMeshComponent* C = Cast<UInstancedStaticMeshComponent>(H.C.Get()))
				Standing += Branch && C->GetStaticMesh() == Branch ? C->GetInstanceCount() : 0;
		const bool bPlan = OutcropCactus(EMesh::BranchCactus, false) == EMesh::Cactus11 && OutcropCactus(EMesh::Cactus11, false) == EMesh::Cactus11
			&& OutcropCactus(EMesh::BranchCactus, true) == EMesh::BranchCactus && OutcropCactus(EMesh::Cactus11, true) == EMesh::Cactus11;
		Check(SaguaroDefault == 0 && bPlan && (Saguaro() || Standing == 0),
			FString::Printf(TEXT("no saguaro round the outcrops by default (Sonoran, not New Mexico): s47.look.Fab1123Saguaro %d (default %d), its spots to cactus 11, %d standing in this world"),
				CvSaguaro.GetValueOnGameThread(), SaguaroDefault, Standing));
	}
	// The highway the cliffs go nearest: x 0 between its ends, the ends' distance past them.
	const bool bHighway = FMath::IsNearlyEqual(HighwayM(-30, 900), 30., 1e-9) && FMath::IsNearlyEqual(HighwayM(0, S47RoadTerrain::HWY.Z1 + 40), 40., 1e-9)
		&& FMath::IsNearlyEqual(HighwayM(30, S47RoadTerrain::HWY.Z0 - 40), 50., 1e-9) && HighwayM(0, 0) == 0;
	Check(bHighway, TEXT("the cliffs' distance to the highway: across it between its ends, to its end past them"));
	// Here or not: either way a pass, the line says which. What is here must be whole, though: the game refuses an asset that is not
	// (a half import, a material without the usage it needs) and stands as before, which only the log would say. Not asked with
	// -S47Fab1123Off (nothing of it is used then).
	const auto Present = [](const TCHAR* Path) { return FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path))); };
	int32 Here = 0;
	TArray<FString> Refused;
	for (int32 I = 0; I < int32(EMesh::Count); ++I)
		if (Present(MeshPath(EMesh(I)))) { ++Here; if (!OffFlag() && !Mesh(EMesh(I))) Refused.Add(FPackageName::ObjectPathToObjectName(FString(MeshPath(EMesh(I))))); }
	for (int32 I = 0; I < int32(EMat::Count); ++I)
		if (Present(MaterialPath(EMat(I)))) { ++Here; if (!OffFlag() && !Material(EMat(I))) Refused.Add(FPackageName::ObjectPathToObjectName(FString(MaterialPath(EMat(I))))); }
	Check(Refused.IsEmpty(), FString::Printf(TEXT("%d of 10 assets in this build%s%s"), Here, Here ? (OffFlag() ? TEXT(" (-S47Fab1123Off: none used)") : TEXT(", every one whole")) : TEXT(" (none: everything stands as before)"),
		Refused.IsEmpty() ? TEXT("") : *(TEXT("; refused by the game (Tools/fab20261123 again): ") + FString::Join(Refused, TEXT(", ")))));
	return bAll;
}
