// SARO V2: Blender 1986 architectural exterior arch, control room shell & hero consoles, corridor ceiling hatch & vending machine.
#include "S47SaroV2.h"

#include "S47Main.h"
#include "S47SaroLegacyCleanup.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroV2, Log, All);

namespace S47SaroV2Local
{
	const TCHAR* const ExtArchPath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_ExteriorArch");
	const TCHAR* const ControlShellPath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_ControlShell");
	const TCHAR* const HeroConsolesPath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_HeroConsoles");
	const TCHAR* const CorridorDetailPath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_CorridorDetail");
	const TCHAR* const VendingMachinePath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_VendingMachine");

	enum class EMeshLoad : uint8 { Missing, Compiling, Ready };
	EMeshLoad TryLoadMesh(const TCHAR* PackagePath, UStaticMesh*& OutMesh)
	{
		OutMesh = nullptr;
		if (!FPackageName::DoesPackageExist(PackagePath)) return EMeshLoad::Missing;
		const FString FullPath = FString(PackagePath) + TEXT(".") + FPackageName::GetShortName(PackagePath);
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FullPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh) return EMeshLoad::Missing;
		if (Mesh->IsCompiling()) return EMeshLoad::Compiling;
		OutMesh = Mesh;
		return EMeshLoad::Ready;
	}

	struct FSlot
	{
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		int32 NodeId = -1;
		bool bTried = false;
	};

	struct FState
	{
		TWeakObjectPtr<AS47Web> Web;
		FSlot ExtArch, ControlShell, HeroConsoles, CorridorDetail, Vending;
		TWeakObjectPtr<UMaterialInstanceDynamic> VendingFrontMid;
		FLinearColor VendingEmissiveOn = FLinearColor(1.65f, 1.35f, 0.92f, 1.0f);
		float LastPower = -1.f;
		bool bLegacyVendingHidden = false;
		bool bLegacyTileHidden = false;
		bool bLegacyYardHidden = false;
		double RetryWait = 0.0;

		void Reset()
		{
			auto DestroySlot = [](FSlot& S)
			{
				if (UStaticMeshComponent* C = S.Comp.Get()) C->DestroyComponent();
				S = FSlot();
			};
			DestroySlot(ExtArch);
			DestroySlot(ControlShell);
			DestroySlot(HeroConsoles);
			DestroySlot(CorridorDetail);
			DestroySlot(Vending);
			VendingFrontMid.Reset();
			LastPower = -1.f;
			bLegacyVendingHidden = false;
			bLegacyTileHidden = false;
			bLegacyYardHidden = false;
			RetryWait = 0.0;
		}
	};

	TMap<TWeakObjectPtr<US47Main>, TSharedPtr<FState>> States;

	void SpawnMesh(AS47Web* W, int32 ParentIdx, const TCHAR* PackagePath, const TCHAR* CompName,
		const FVector& ThreePos, bool bCastShadow, FSlot& OutSlot)
	{
		if (OutSlot.Comp.IsValid() || OutSlot.bTried || ParentIdx < 0) return;
		const FS47WebNode* Parent = W->Node(ParentIdx);
		if (!Parent || !Parent->Comp.IsValid()) return;
		UStaticMesh* Asset = nullptr;
		const EMeshLoad Status = TryLoadMesh(PackagePath, Asset);
		if (Status == EMeshLoad::Compiling) return;
		if (Status == EMeshLoad::Missing || !Asset)
		{
			OutSlot.bTried = true;
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 optional mesh unavailable: %s"), PackagePath);
			return;
		}
		auto* C = NewObject<UStaticMeshComponent>(W, CompName);
		C->SetupAttachment(Parent->Comp.Get());
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Asset);
		C->SetCollisionProfileName(TEXT("NoCollision"));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(bCastShadow);
		W->AddInstanceComponent(C);
		C->RegisterComponent();
		C->SetWorldLocationAndRotation(S47Three::ToUE(ThreePos), FQuat::Identity);
		OutSlot.Comp = C;
		OutSlot.NodeId = W->AdoptNode(C, ParentIdx, CompName);
		OutSlot.bTried = true;
	}

	void HideLegacyVendingVisuals(AS47Web* W, FState& S)
	{
		if (S.bLegacyVendingHidden || !S.Vending.Comp.IsValid()) return;
		const FS47Obj VendingGroup = W->Obj(TEXT("annex.objs.vending"));
		if (!VendingGroup) return;
		int32 HiddenCount = 0;
		// Hide ONLY leaf UStaticMeshComponent visuals; never call SetVisible(Parent, false)
		// so RecessSaroVending(false) / ObjAt(Group).WorldBox() and colliders remain intact.
		VendingGroup.Traverse([W, &HiddenCount](FS47Obj O)
		{
			const FS47WebNode* N = W->Node(O.I);
			if (!N || N->Comp.Get() == nullptr) return;
			if (auto* C = Cast<UStaticMeshComponent>(N->Comp.Get()))
			{
				C->SetVisibility(false, false);
				C->SetHiddenInGame(true, false);
				++HiddenCount;
			}
		});
		S.bLegacyVendingHidden = true;
		UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 hid %d legacy vending mesh component(s); group/colliders/lights retained"), HiddenCount);
	}

	void HideCrookedCorridorTile(AS47Web* W, FState& S)
	{
		if (S.bLegacyTileHidden || !S.CorridorDetail.Comp.IsValid()) return;
		S.bLegacyTileHidden = true;
		S47SaroLegacyCleanup::FEdit TileEdit;
		TileEdit.Id = TEXT("saro-v2-corridor-crooked-tile");
		TileEdit.RootPath = TEXT("annex.group");
		TileEdit.GeometryIds = { 376 };
		TileEdit.ThreeBounds = FBox(FVector(-2.05, 2.30, 5.50), FVector(-1.10, 2.88, 6.35));
		TileEdit.MinTriangles = 1;
		TileEdit.MaxTriangles = 200;
		TileEdit.bRemove = true;
		FString Why;
		if (S47SaroLegacyCleanup::Apply(W, { TileEdit }, &Why))
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 removed legacy crooked corridor ceiling tile from g376"));
		}
		else
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 corridor ceiling tile cut skipped: %s"), *Why);
		}
	}

	void HideLegacyYardProps(AS47Web* W, FState& S)
	{
		if (S.bLegacyYardHidden || !S.ExtArch.Comp.IsValid()) return;
		S.bLegacyYardHidden = true;

		S47SaroLegacyCleanup::FEdit DumpsterEdit;
		DumpsterEdit.Id = TEXT("saro-v2-exterior-dumpster");
		DumpsterEdit.RootPath = TEXT("world.grounds.group");
		DumpsterEdit.GeometryIds = { 446, 450 };
		DumpsterEdit.ThreeBounds = FBox(FVector(-0.75, -0.65, 18.45), FVector(1.55, 1.60, 20.05));
		DumpsterEdit.MinTriangles = 1;
		DumpsterEdit.MaxTriangles = 300;
		DumpsterEdit.bRemove = true;

		S47SaroLegacyCleanup::FEdit PropaneEdit;
		PropaneEdit.Id = TEXT("saro-v2-exterior-propane");
		PropaneEdit.RootPath = TEXT("world.grounds.group");
		PropaneEdit.GeometryIds = { 448 };
		PropaneEdit.ThreeBounds = FBox(FVector(-5.40, -0.65, 16.90), FVector(-1.80, 1.45, 18.30));
		PropaneEdit.MinTriangles = 1;
		PropaneEdit.MaxTriangles = 600;
		PropaneEdit.bRemove = true;

		FString Why;
		if (S47SaroLegacyCleanup::Apply(W, { DumpsterEdit }, &Why))
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 replaced legacy yard dumpster (g446/g450); colliders retained"));
		}
		else
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 dumpster cut skipped: %s"), *Why);
		}
		Why.Empty();
		if (S47SaroLegacyCleanup::Apply(W, { PropaneEdit }, &Why))
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 replaced legacy yard propane tank (g448); g449 bollards/colliders retained"));
		}
		else
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 propane cut skipped: %s"), *Why);
		}
	}

	void BindVendingEmissive(AS47Web* W, FState& S)
	{
		if (S.VendingFrontMid.IsValid()) return;
		UStaticMeshComponent* C = S.Vending.Comp.Get();
		if (!C) return;
		for (int32 K = 0; K < C->GetNumMaterials(); ++K)
		{
			UMaterialInterface* Mat = C->GetMaterial(K);
			if (!Mat) continue;
			const FString SlotName = C->GetMaterialSlotNames().IsValidIndex(K) ? C->GetMaterialSlotNames()[K].ToString() : FString();
			if (!Mat->GetName().Contains(TEXT("VendingFront")) && !SlotName.Contains(TEXT("VendingFront"))) continue;
			UMaterialInstanceDynamic* OldMid = Cast<UMaterialInstanceDynamic>(Mat);
			UMaterialInterface* Parent = OldMid && OldMid->Parent ? OldMid->Parent.Get() : Mat;
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Parent, W);
			if (OldMid) Mid->CopyParameterOverrides(OldMid);
			C->SetMaterial(K, Mid);
			FLinearColor DefaultGlow;
			if (Mid->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")), DefaultGlow))
				S.VendingEmissiveOn = FLinearColor(DefaultGlow.R, DefaultGlow.G, DefaultGlow.B, 1.f);
			S.VendingFrontMid = Mid;
			S.LastPower = -1.f;
			break;
		}
	}
}

namespace S47SaroV2
{
	void Update(US47Main* Main, double Dt)
	{
		using namespace S47SaroV2Local;
		for (auto It = States.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
		if (!Main || !Main->Web || !Main->Web->IsLoaded()) return;

		TSharedPtr<FState>& Ptr = States.FindOrAdd(TWeakObjectPtr<US47Main>(Main));
		if (!Ptr) Ptr = MakeShared<FState>();
		FState& S = *Ptr;

		AS47Web* W = Main->Web.Get();
		if (S.Web.Get() != W)
		{
			S.Reset();
			S.Web = W;
		}

		S.RetryWait -= FMath::Max(0.0, Dt);
		if (S.RetryWait <= 0.0)
		{
			S.RetryWait = 1.0;
			const int32 ExtIdx = W->Handle(TEXT("ext.group"));
			const int32 RoomIdx = W->Handle(TEXT("room.group"));
			const int32 AnnexIdx = W->Handle(TEXT("annex.interior"));
			if (ExtIdx >= 0 && W->NodeWorldThree(ExtIdx).Equals(FTransform::Identity, 0.0001))
			{
				SpawnMesh(W, ExtIdx, ExtArchPath, TEXT("saro:v2:exteriorArch"), FVector::ZeroVector, true, S.ExtArch);
				HideLegacyYardProps(W, S);
			}
			if (RoomIdx >= 0 && W->NodeWorldThree(RoomIdx).Equals(FTransform::Identity, 0.0001))
			{
				SpawnMesh(W, RoomIdx, ControlShellPath, TEXT("saro:v2:controlShell"), FVector::ZeroVector, true, S.ControlShell);
				SpawnMesh(W, RoomIdx, HeroConsolesPath, TEXT("saro:v2:heroConsoles"), FVector::ZeroVector, true, S.HeroConsoles);
			}
			if (AnnexIdx >= 0 && W->NodeWorldThree(AnnexIdx).Equals(FTransform::Identity, 0.0001))
			{
				SpawnMesh(W, AnnexIdx, CorridorDetailPath, TEXT("saro:v2:corridorDetail"), FVector::ZeroVector, true, S.CorridorDetail);
				SpawnMesh(W, AnnexIdx, VendingMachinePath, TEXT("saro:v2:vendingMachine"), FVector(1.35, 0.0, 6.55), true, S.Vending);
				HideLegacyVendingVisuals(W, S);
				HideCrookedCorridorTile(W, S);
				BindVendingEmissive(W, S);
			}
		}

		const bool bPlaySaro = Main->Mode == US47Main::EMode::Play && Main->World && Main->World->Area == TEXT("saro");
		const bool bExtVis = bPlaySaro && W->Obj(TEXT("ext.group")).Shown();
		const bool bRoomVis = bPlaySaro && W->Obj(TEXT("room.group")).Shown();
		const bool bAnnexVis = bPlaySaro && W->Obj(TEXT("annex.interior")).Shown();

		if (S.ExtArch.NodeId >= 0) W->ObjAt(S.ExtArch.NodeId).SetVisible(bExtVis);
		if (S.ControlShell.NodeId >= 0) W->ObjAt(S.ControlShell.NodeId).SetVisible(bRoomVis);
		if (S.HeroConsoles.NodeId >= 0) W->ObjAt(S.HeroConsoles.NodeId).SetVisible(bRoomVis);
		if (S.CorridorDetail.NodeId >= 0) W->ObjAt(S.CorridorDetail.NodeId).SetVisible(bAnnexVis);
		if (S.Vending.NodeId >= 0) W->ObjAt(S.Vending.NodeId).SetVisible(bAnnexVis);

		const float Power = IsValid(Main->SaroNight) && Main->SaroNight->Power
			? float(FMath::Clamp(Main->SaroNight->Power->Inner, 0.0, 1.0))
			: 1.0f;
		if (UMaterialInstanceDynamic* Mid = S.VendingFrontMid.Get())
		{
			if (!FMath::IsNearlyEqual(Power, S.LastPower, 0.002f))
			{
				Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), S.VendingEmissiveOn * Power);
				S.LastPower = Power;
			}
		}
	}
}
