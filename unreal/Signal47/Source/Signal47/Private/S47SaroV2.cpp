// SARO V2: Blender 1986 architectural exterior arch, control room shell & hero consoles, corridor ceiling hatch & vending machine.
#include "S47SaroV2.h"

#include "S47Flashlight.h"
#include "S47Fx.h"
#include "S47FxPass.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47SaroLegacyCleanup.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47Three.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLayer.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "NiagaraComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroV2, Log, All);

namespace S47SaroV2
{
	namespace
	{
		TOptional<bool> GDeskLampShotOverride;
	}

	void SetDeskLampShotOverride(TOptional<bool> bForcedOn)
	{
		GDeskLampShotOverride = bForcedOn;
	}
}

namespace S47SaroV2Local
{
	const TCHAR* const ExtArchPath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_ExteriorArch");
	const TCHAR* const ControlShellPath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_ControlShell");
	const TCHAR* const HeroConsolesPath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_HeroConsoles");
	const TCHAR* const CorridorDetailPath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_CorridorDetail");
	const TCHAR* const VendingMachinePath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_VendingMachine");
	const TCHAR* const OperatorDeskKitPath = TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroE7_OperatorDeskKit");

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
		FSlot ExtArch, ControlShell, HeroConsoles, CorridorDetail, Vending, OperatorDeskKit;
		TWeakObjectPtr<UMaterialInstanceDynamic> VendingFrontMid, LampBulbMid;
		TWeakObjectPtr<USpotLightComponent> DeskLampLight;
		TWeakObjectPtr<UPointLightComponent> UnderDeskPilotLight;
		TWeakObjectPtr<UNiagaraComponent> ControlDust, AnnexDust, YardDrift;
		FLinearColor VendingEmissiveOn = FLinearColor(1.65f, 1.35f, 0.92f, 1.0f);
		FLinearColor LampBulbEmissiveOn = FLinearColor(1.15f, 0.88f, 0.52f, 1.0f);
		float LastPower = -1.f;
		TOptional<bool> LastDeskLampOverride;
		bool bLastRoomVis = false;
		bool bLegacyVendingHidden = false;
		bool bLegacyTileHidden = false;
		bool bLegacyYardHidden = false;
		bool bLegacyClutterCut = false;
		bool bFxBuilt = false;
		double RetryWait = 0.0;

		void Reset()
		{
			auto ReleaseSlot = [this](FSlot& S)
			{
				// The level returns borrowed roots at EndPlay. A delayed reset must not
				// hide or destroy a component already in use by another Web.
				if (auto* C = S.Comp.Get(); C && Web.IsValid() && C->GetOwner() == Web.Get()) C->DestroyComponent();
				S = FSlot();
			};
			ReleaseSlot(ExtArch);
			ReleaseSlot(ControlShell);
			ReleaseSlot(HeroConsoles);
			ReleaseSlot(CorridorDetail);
			ReleaseSlot(Vending);
			ReleaseSlot(OperatorDeskKit);
			if (USpotLightComponent* L = DeskLampLight.Get(); IsValid(L) && Web.IsValid() && L->GetOwner() == Web.Get())
			{
				L->DestroyComponent();
			}
			DeskLampLight.Reset();
			if (UPointLightComponent* L = UnderDeskPilotLight.Get(); IsValid(L) && Web.IsValid() && L->GetOwner() == Web.Get())
			{
				L->DestroyComponent();
			}
			UnderDeskPilotLight.Reset();
			for (TWeakObjectPtr<UNiagaraComponent>* Fx : { &ControlDust, &AnnexDust, &YardDrift })
			{
				if (UNiagaraComponent* C = Fx->Get(); IsValid(C))
				{
					C->DeactivateImmediate();
					C->DestroyComponent();
				}
				Fx->Reset();
			}
			VendingFrontMid.Reset();
			LampBulbMid.Reset();
			LastPower = -1.f;
			bLastRoomVis = false;
			bLegacyVendingHidden = false;
			bLegacyTileHidden = false;
			bLegacyYardHidden = false;
			bLegacyClutterCut = false;
			bFxBuilt = false;
			RetryWait = 0.0;
		}
	};

	TMap<TWeakObjectPtr<US47Main>, TSharedPtr<FState>> States;

	void SpawnMesh(AS47Web* W, int32 ParentIdx, const TCHAR* PackagePath, const TCHAR* CompName,
		const FVector& ThreePos, bool bCastShadow, FSlot& OutSlot, bool bLevelPart = false)
	{
		if (OutSlot.Comp.IsValid() || OutSlot.bTried || ParentIdx < 0) return;
		const FS47WebNode* Parent = W->Node(ParentIdx);
		if (!Parent || !Parent->Comp.IsValid()) return;
		USceneComponent* Attach = Parent->Comp.Get();
		UStaticMesh* Asset = nullptr;
		const EMeshLoad Status = TryLoadMesh(PackagePath, Asset);
		if (Status == EMeshLoad::Compiling) return;
		if (Status == EMeshLoad::Missing || !Asset)
		{
			OutSlot.bTried = true;
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 optional mesh unavailable: %s"), PackagePath);
			return;
		}
		// Only the four identity meshes are candidates. The vending machine
		// keeps its live emissive material, placement and existing interaction.
		if (bLevelPart && W->SaroLayer)
		{
			const FName Key(*(FString(TEXT("S47SaroPart.")) + CompName));
			if (auto* Bound = W->SaroLayer->BindSaroPart(W, Key, ParentIdx, CompName, OutSlot.NodeId, Asset))
			{
				OutSlot.Comp = Bound;
				OutSlot.bTried = true;
				UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO V2 bound %s as %s"), *Key.ToString(), CompName);
				return;
			}
		}
		auto* C = NewObject<UStaticMeshComponent>(W, CompName);
		C->SetupAttachment(Attach);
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

	void CutLegacyDeskClutter(AS47Web* W, FState& S)
	{
		if (S.bLegacyClutterCut || !S.OperatorDeskKit.Comp.IsValid()) return;
		S.bLegacyClutterCut = true;
		S47SaroLegacyCleanup::FEdit PadEdit;
		PadEdit.Id = TEXT("saro-e7-desk-clutter-pad");
		PadEdit.RootPath = TEXT("room.group");
		PadEdit.GeometryIds = { 219 };
		PadEdit.ThreeBounds = FBox(FVector(0.72, 0.77, -4.05), FVector(1.16, 0.88, -3.58));
		PadEdit.MinTriangles = 1;
		PadEdit.MaxTriangles = 400;
		PadEdit.bRemove = true;
		FString Why;
		if (S47SaroLegacyCleanup::Apply(W, { PadEdit }, &Why))
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO E7 trimmed overlapping legacy desk pad/pencil from g219"));
		}
		else
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO E7 legacy desk clutter cut skipped: %s"), *Why);
		}
		S47SaroLegacyCleanup::FEdit Rx3Lift;
		Rx3Lift.Id = TEXT("saro-e7-desk-rx3-lift");
		Rx3Lift.RootPath = TEXT("room.group");
		Rx3Lift.GeometryIds = { 219 };
		Rx3Lift.ThreeBounds = FBox(FVector(-0.98, 0.779, -3.95), FVector(-0.42, 0.7835, -3.442));
		Rx3Lift.OffsetThree = FVector(0.0, 0.0014, 0.0);
		Rx3Lift.MinTriangles = 1;
		Rx3Lift.MaxTriangles = 80;
		Rx3Lift.bRemove = false;
		Why.Empty();
		if (S47SaroLegacyCleanup::Apply(W, { Rx3Lift }, &Why))
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO E7 lifted desk RX3 printout +1.4 mm in g219"));
		}
		else
		{
			UE_LOG(LogS47SaroV2, Display, TEXT("S47: SARO E7 desk RX3 lift skipped: %s"), *Why);
		}
		if (const FS47WebNode* RfiNode = W->Node(W->Handle(TEXT("room.objs.rfiCard"))))
		{
			if (USceneComponent* C = RfiNode->Comp.Get(); IsValid(C))
			{
				C->SetWorldLocation(S47Three::ToUE(0.36, 0.783, -3.53));
			}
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

	void DriveFx(UNiagaraComponent* C, bool bActive)
	{
		if (!IsValid(C)) return;
		if (bActive && !C->IsActive()) C->Activate(true);
		else if (!bActive && C->IsActive()) C->DeactivateImmediate();
	}

	void EnsureSaroFx(AS47Web* W, FState& S)
	{
		if (S.bFxBuilt || S47Fx::Off() || !W || !W->GetRootComponent()) return;
		S.bFxBuilt = true;
		USceneComponent* Root = W->GetRootComponent();
		auto MakeAt = [&](const TCHAR* Path, const TCHAR* Name, const FVector& ThreePos, const FVector& ExtentUE) -> UNiagaraComponent*
		{
			UNiagaraComponent* C = S47Fx::Make(W, Root, Path, Name);
			if (!C) return nullptr;
			C->SetWorldLocation(S47Three::ToUE(ThreePos));
			C->SetVariableVec3(TEXT("User.Extent"), ExtentUE);
			return C;
		};
		if (UNiagaraComponent* C = MakeAt(TEXT("/Game/Signal47/FX/NS_S47_ShopDust.NS_S47_ShopDust"),
			TEXT("saro:v2:controlDust"), FVector(0.0, 1.5, 0.0), FVector(450.f, 350.f, 110.f)))
		{
			C->SetVariableFloat(TEXT("User.Size"), 0.85f);
			S.ControlDust = C;
		}
		if (UNiagaraComponent* C = MakeAt(TEXT("/Game/Signal47/FX/NS_S47_ShopDust.NS_S47_ShopDust"),
			TEXT("saro:v2:annexDust"), FVector(-2.0, 1.4, 5.7), FVector(320.f, 80.f, 100.f)))
		{
			C->SetVariableFloat(TEXT("User.Size"), 2.2f);
			S.AnnexDust = C;
		}
		if (UNiagaraComponent* C = MakeAt(TEXT("/Game/Signal47/FX/NS_S47_DesertDrift.NS_S47_DesertDrift"),
			TEXT("saro:v2:yardDrift"), FVector(-5.0, 0.5, 13.0), FVector(1100.f, 900.f, 120.f)))
		{
			C->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.84f, 0.72f, 0.56f, 0.14f));
			S.YardDrift = C;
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
				SpawnMesh(W, ExtIdx, ExtArchPath, TEXT("saro:v2:exteriorArch"), FVector::ZeroVector, true, S.ExtArch, true);
				HideLegacyYardProps(W, S);
			}
			if (RoomIdx >= 0 && W->NodeWorldThree(RoomIdx).Equals(FTransform::Identity, 0.0001))
			{
				SpawnMesh(W, RoomIdx, ControlShellPath, TEXT("saro:v2:controlShell"), FVector::ZeroVector, true, S.ControlShell, true);
				SpawnMesh(W, RoomIdx, HeroConsolesPath, TEXT("saro:v2:heroConsoles"), FVector::ZeroVector, true, S.HeroConsoles, true);
				SpawnMesh(W, RoomIdx, OperatorDeskKitPath, TEXT("saro:e7:operatorDeskKit"), FVector::ZeroVector, true, S.OperatorDeskKit, false);
				CutLegacyDeskClutter(W, S);
				if (UStaticMeshComponent* KitComp = S.OperatorDeskKit.Comp.Get(); IsValid(KitComp))
				{
					for (int32 Slot = 0; Slot < KitComp->GetNumMaterials(); ++Slot)
					{
						UMaterialInterface* Mat = KitComp->GetMaterial(Slot);
						const FString SlotName = KitComp->GetMaterialSlotNames().IsValidIndex(Slot) ? KitComp->GetMaterialSlotNames()[Slot].ToString() : FString();
						if (!Mat) continue;
						if (!S.LampBulbMid.IsValid() && (Mat->GetName().Contains(TEXT("BulbGlow")) || SlotName.Contains(TEXT("BulbGlow"))))
						{
							if (UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Mat) ? Cast<UMaterialInstanceDynamic>(Mat) : KitComp->CreateDynamicMaterialInstance(Slot, Mat))
							{
								FLinearColor DefaultGlow = S.LampBulbEmissiveOn;
								if (Mid->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")), DefaultGlow))
									S.LampBulbEmissiveOn = FLinearColor(DefaultGlow.R * 0.48f, DefaultGlow.G * 0.48f, DefaultGlow.B * 0.48f, 1.f);
								S.LampBulbMid = Mid;
							}
						}
						else if (Mat->GetName().Contains(TEXT("ShiftLog")) || SlotName.Contains(TEXT("ShiftLog")))
						{
							if (UMaterialInstanceDynamic* LogMid = Cast<UMaterialInstanceDynamic>(Mat) ? Cast<UMaterialInstanceDynamic>(Mat) : KitComp->CreateDynamicMaterialInstance(Slot, Mat))
							{
								LogMid->SetVectorParameterValue(TEXT("TextureTint"), FLinearColor(0.45f, 0.42f, 0.36f, 1.f));
								LogMid->SetScalarParameterValue(TEXT("Specular"), 0.04f);
							}
						}
					}
				}
				if (!S.DeskLampLight.IsValid())
				{
					const FS47WebNode* RoomNode = W->Node(RoomIdx);
					if (USceneComponent* RoomRoot = RoomNode ? RoomNode->Comp.Get() : nullptr)
					{
						USpotLightComponent* Spot = NewObject<USpotLightComponent>(W, TEXT("S47DeskLamp_Spot"));
						Spot->SetupAttachment(RoomRoot);
						const FVector SpotPos = S47Three::ToUE(0.55, 1.12, -3.82);
						const FVector AimDir = (S47Three::ToUE(0.50, 0.78, -3.82) - SpotPos).GetSafeNormal();
						Spot->SetRelativeLocation(SpotPos);
						Spot->SetRelativeRotation(AimDir.Rotation());
						Spot->SetMobility(EComponentMobility::Movable);
						Spot->SetIntensityUnits(ELightUnits::Lumens);
						Spot->SetIntensity(2.6f);
						Spot->SetLightColor(FLinearColor(1.0f, 0.72f, 0.38f));
						Spot->SetInnerConeAngle(22.f);
						Spot->SetOuterConeAngle(52.f);
						Spot->SetAttenuationRadius(110.f);
						Spot->SetSourceRadius(2.0f);
						Spot->SetSpecularScale(0.25f);
						Spot->SetCastShadows(true);
						Spot->ContactShadowLengthInWS = true;
						Spot->ContactShadowLength = 6.f;
						Spot->SetVolumetricScatteringIntensity(0.08f);
						Spot->SetVisibility(false);
						Spot->RegisterComponent();
						S.DeskLampLight = Spot;
					}
				}
				if (!S.UnderDeskPilotLight.IsValid())
				{
					const FS47WebNode* RoomNode = W->Node(RoomIdx);
					if (USceneComponent* RoomRoot = RoomNode ? RoomNode->Comp.Get() : nullptr)
					{
						UPointLightComponent* Fill = NewObject<UPointLightComponent>(W, TEXT("S47UnderDesk_PilotFill"));
						Fill->SetupAttachment(RoomRoot);
						Fill->SetRelativeLocation(S47Three::ToUE(-0.38, 0.34, -4.16));
						Fill->SetMobility(EComponentMobility::Movable);
						Fill->SetIntensityUnits(ELightUnits::Lumens);
						Fill->SetIntensity(2.2f);
						Fill->SetLightColor(FLinearColor(0.95f, 0.78f, 0.56f));
						Fill->SetAttenuationRadius(115.f);
						Fill->SetSourceRadius(4.0f);
						Fill->SetSpecularScale(0.35f);
						Fill->SetCastShadows(false);
						Fill->SetVolumetricScatteringIntensity(0.f);
						Fill->SetVisibility(false);
						Fill->RegisterComponent();
						S.UnderDeskPilotLight = Fill;
					}
				}
			}
			if (AnnexIdx >= 0 && W->NodeWorldThree(AnnexIdx).Equals(FTransform::Identity, 0.0001))
			{
				SpawnMesh(W, AnnexIdx, CorridorDetailPath, TEXT("saro:v2:corridorDetail"), FVector::ZeroVector, true, S.CorridorDetail, true);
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
		if (S.OperatorDeskKit.NodeId >= 0) W->ObjAt(S.OperatorDeskKit.NodeId).SetVisible(bRoomVis);
		if (S.CorridorDetail.NodeId >= 0) W->ObjAt(S.CorridorDetail.NodeId).SetVisible(bAnnexVis);
		if (S.Vending.NodeId >= 0) W->ObjAt(S.Vending.NodeId).SetVisible(bAnnexVis);

		const float Power = IsValid(Main->SaroNight) && Main->SaroNight->Power
			? float(FMath::Clamp(Main->SaroNight->Power->Inner, 0.0, 1.0))
			: 1.0f;
		const TOptional<bool> LampOverride = GDeskLampShotOverride;
		if (!FMath::IsNearlyEqual(Power, S.LastPower, 0.002f) || bRoomVis != S.bLastRoomVis || LampOverride != S.LastDeskLampOverride)
		{
			const bool bLampAllowed = !LampOverride.IsSet() || LampOverride.GetValue();
			const float LampPower = (bRoomVis && bLampAllowed) ? Power : 0.f;
			if (UMaterialInstanceDynamic* Mid = S.VendingFrontMid.Get())
				Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), S.VendingEmissiveOn * Power);
			if (UMaterialInstanceDynamic* BulbMid = S.LampBulbMid.Get())
				BulbMid->SetVectorParameterValue(TEXT("EmissiveFactor"), S.LampBulbEmissiveOn * LampPower);
			if (USpotLightComponent* Spot = S.DeskLampLight.Get(); IsValid(Spot))
			{
				const bool bLampOn = LampPower > 0.02f;
				if (Spot->IsVisible() != bLampOn) Spot->SetVisibility(bLampOn);
				Spot->SetIntensity(bLampOn ? 2.6f * LampPower : 0.f);
			}
			if (UPointLightComponent* Fill = S.UnderDeskPilotLight.Get(); IsValid(Fill))
			{
				const float UnderPower = bRoomVis ? Power : 0.f;
				const bool bUnderOn = UnderPower > 0.02f;
				if (Fill->IsVisible() != bUnderOn) Fill->SetVisibility(bUnderOn);
				Fill->SetIntensity(bUnderOn ? 2.2f * UnderPower : 0.f);
			}
			S.LastPower = Power;
			S.bLastRoomVis = bRoomVis;
			S.LastDeskLampOverride = LampOverride;
		}

		EnsureSaroFx(W, S);
		if (!S47Fx::Off())
		{
			const S47FxPass::ETier Tier = S47FxPass::Tier(Main);
			const double TierScale = Tier == S47FxPass::ETier::Low ? 0.35 : Tier == S47FxPass::ETier::Medium ? 0.70 : 1.0;
			const bool bUvLit = Main->Night && Main->Night->Flashlight && Main->Night->Flashlight->IsUvLit();
			const bool bDustActive = Power > 0.05f || bUvLit;
			const FLinearColor DustCol = bUvLit ? FLinearColor(0.58f, 0.50f, 1.0f, 0.26f) : FLinearColor(1.0f, 0.96f, 0.86f, 0.13f);

			if (UNiagaraComponent* C = S.ControlDust.Get(); IsValid(C))
			{
				const bool bOn = bRoomVis && bDustActive;
				C->SetVariableFloat(TEXT("User.Rate"), bOn ? float((bUvLit ? 24.0 : 18.0) * TierScale) : 0.f);
				if (bOn) C->SetVariableLinearColor(TEXT("User.Color"), DustCol);
				DriveFx(C, bOn);
			}
			if (UNiagaraComponent* C = S.AnnexDust.Get(); IsValid(C))
			{
				const bool bOn = bAnnexVis && bDustActive;
				C->SetVariableFloat(TEXT("User.Rate"), bOn ? float((bUvLit ? 16.0 : 12.0) * TierScale) : 0.f);
				if (bOn) C->SetVariableLinearColor(TEXT("User.Color"), DustCol);
				DriveFx(C, bOn);
			}
			if (UNiagaraComponent* C = S.YardDrift.Get(); IsValid(C))
			{
				const S47Weather::FLive& Live = S47Weather::Live();
				const double Wind = Live.bOn ? FMath::Max(0.25, Live.Wind) : 0.25;
				C->SetVariableFloat(TEXT("User.Rate"), bExtVis ? float((12.0 + 22.0 * Wind) * TierScale) : 0.f);
				if (bExtVis) C->SetVariableVec3(TEXT("User.Wind"), FVector(35.0 + 75.0 * Wind, 65.0 + 110.0 * Wind, 5.0));
				DriveFx(C, bExtVis);
			}
		}
	}
}
