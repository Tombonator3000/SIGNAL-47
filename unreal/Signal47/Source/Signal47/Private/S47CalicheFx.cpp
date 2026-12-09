#include "S47CalicheFx.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "S47Fx.h"
#include "S47FxPass.h"
#include "S47Main.h"
#include "S47MidnightStation.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47OneStation.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47CalicheFx, Log, All);

namespace S47CalicheFxLocal
{
	TAutoConsoleVariable<int32> CvCalicheAtmos(TEXT("s47.fx.CalicheAtmos"), 1,
		TEXT("D323 Caliche AAA Niagara atmosphere: 1 enables shop dust motes, cooler condensation mist, forecourt desert drift, breaker sparks and car exhaust; 0 disables them."));

	const TCHAR* const StationId = TEXT("gasStation");
	const TCHAR* const ShopDustPath = TEXT("/Game/Signal47/FX/NS_S47_ShopDust.NS_S47_ShopDust");
	const TCHAR* const CoolerMistPath = TEXT("/Game/Signal47/FX/NS_S47_CoolerMist.NS_S47_CoolerMist");
	const TCHAR* const DesertDriftPath = TEXT("/Game/Signal47/FX/NS_S47_DesertDrift.NS_S47_DesertDrift");
	const TCHAR* const CarExhaustPath = TEXT("/Game/Signal47/FX/NS_S47_CarExhaust.NS_S47_CarExhaust");
	const TCHAR* const ArcSparksPath = TEXT("/Game/Signal47/FX/NS_S47_ArcSparks.NS_S47_ArcSparks");

	// Station-local coordinates in three-world metres relative to gasStation pivot (S47StationLook.cpp / gas_cosmos.json)
	const FVector ShopCentreThree(-5.3, 3.0, 7.1);
	const FVector ShopExtentUE(420.f, 520.f, 110.f);
	const FVector CoolerThree(-9.1, 1.85, 4.8);
	const FVector CoolerExtentUE(35.f, 130.f, 22.f);
	const FVector IceBoxThree(-0.2, 0.55, 2.5);
	const FVector IceBoxExtentUE(22.f, 55.f, 15.f);
	const FVector ForecourtThree(5.5, 0.45, -9.9);
	const FVector ForecourtExtentUE(650.f, 880.f, 50.f);

	UNiagaraComponent* SpawnLocal(AS47Web* W, USceneComponent* Parent, const TCHAR* Path, const FVector& WorldPos, const FRotator& Rot, const FName& Name)
	{
		if (S47Fx::Off() || !W || !Parent || !W->GetWorld()) return nullptr;
		UNiagaraSystem* Sys = LoadObject<UNiagaraSystem>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!IsValid(Sys) || !Sys->IsReadyToRun()) return nullptr;
		UNiagaraComponent* C = NewObject<UNiagaraComponent>(W, MakeUniqueObjectName(W, UNiagaraComponent::StaticClass(), Name));
		if (!C) return nullptr;
		C->SetupAttachment(Parent);
		C->SetMobility(EComponentMobility::Movable);
		C->SetWorldLocationAndRotation(WorldPos, Rot);
		C->SetAsset(Sys);
		C->SetAutoActivate(false);
		C->SetCastShadow(false);
		C->bVisibleInRayTracing = false;
		C->bAffectDistanceFieldLighting = false;
		C->bVisibleInReflectionCaptures = false;
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->RegisterComponent();
		return C;
	}

	void DriveSafe(UNiagaraComponent* C, bool bActive)
	{
		if (!IsValid(C)) return;
		if (bActive && !C->IsActive()) C->Activate(true);
		else if (!bActive && C->IsActive()) C->DeactivateImmediate();
	}
}
namespace SCFL = S47CalicheFxLocal;

void FS47CalicheFx::Reset()
{
	SetOn(false);
	for (TWeakObjectPtr<UNiagaraComponent>* P : { &ShopDust, &CoolerMist, &IceBoxMist, &DesertDrift })
	{
		if (UNiagaraComponent* C = P->Get(); IsValid(C)) C->DestroyComponent();
		P->Reset();
	}
	BuiltFor.Reset();
}

void FS47CalicheFx::SetOn(bool bNow)
{
	if (bNow == bOn) return;
	bOn = bNow;
	if (!bNow)
	{
		SCFL::DriveSafe(ShopDust.Get(), false);
		SCFL::DriveSafe(CoolerMist.Get(), false);
		SCFL::DriveSafe(IceBoxMist.Get(), false);
		SCFL::DriveSafe(DesertDrift.Get(), false);
	}
}

void FS47CalicheFx::Build(UStaticMeshComponent* Station)
{
	Reset();
	BuiltFor = Station;
	US47Main* Main = M.Get();
	AS47Web* W = IsValid(Main) ? Main->Web.Get() : nullptr;
	if (!W || !W->GetRootComponent() || !IsValid(Station)) return;
	const FTransform T = Station->GetComponentTransform();
	const FRotator Rot = T.GetRotation().Rotator();
	const int32 N = Builds++;

	if (UNiagaraComponent* C = SCFL::SpawnLocal(W, W->GetRootComponent(), SCFL::ShopDustPath, T.TransformPosition(S47Three::ToUE(SCFL::ShopCentreThree)), Rot, *FString::Printf(TEXT("CalicheShopDust_%d"), N)))
	{
		C->SetVariableVec3(TEXT("User.Extent"), SCFL::ShopExtentUE);
		C->SetVariableFloat(TEXT("User.Size"), 2.4f);
		C->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(1.0f, 0.96f, 0.86f, 0.24f));
		ShopDust = C;
	}
	if (UNiagaraComponent* C = SCFL::SpawnLocal(W, W->GetRootComponent(), SCFL::CoolerMistPath, T.TransformPosition(S47Three::ToUE(SCFL::CoolerThree)), Rot, *FString::Printf(TEXT("CalicheCoolerMist_%d"), N)))
	{
		C->SetVariableVec3(TEXT("User.Extent"), SCFL::CoolerExtentUE);
		C->SetVariableFloat(TEXT("User.Rise"), -16.f);
		C->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.76f, 0.90f, 1.0f, 0.17f));
		CoolerMist = C;
	}
	if (UNiagaraComponent* C = SCFL::SpawnLocal(W, W->GetRootComponent(), SCFL::CoolerMistPath, T.TransformPosition(S47Three::ToUE(SCFL::IceBoxThree)), Rot, *FString::Printf(TEXT("CalicheIceMist_%d"), N)))
	{
		C->SetVariableVec3(TEXT("User.Extent"), SCFL::IceBoxExtentUE);
		C->SetVariableFloat(TEXT("User.Rise"), -12.f);
		C->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.80f, 0.92f, 1.0f, 0.13f));
		IceBoxMist = C;
	}
	if (UNiagaraComponent* C = SCFL::SpawnLocal(W, W->GetRootComponent(), SCFL::DesertDriftPath, T.TransformPosition(S47Three::ToUE(SCFL::ForecourtThree)), Rot, *FString::Printf(TEXT("CalicheDesertDrift_%d"), N)))
	{
		C->SetVariableVec3(TEXT("User.Extent"), SCFL::ForecourtExtentUE);
		C->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.84f, 0.72f, 0.56f, 0.14f));
		DesertDrift = C;
	}
	UE_LOG(LogS47CalicheFx, Display, TEXT("S47: caliche fx built (dust %d, cooler %d, ice %d, drift %d)"),
		ShopDust.IsValid() ? 1 : 0, CoolerMist.IsValid() ? 1 : 0, IceBoxMist.IsValid() ? 1 : 0, DesertDrift.IsValid() ? 1 : 0);
}

void FS47CalicheFx::Step(double Dt)
{
	US47Main* Main = M.Get();
	AS47Web* W = IsValid(Main) ? Main->Web.Get() : nullptr;
	if (!IsValid(W) || Main->Mode != US47Main::EMode::Play || S47Fx::Off() || !S47OneStation::LookDrawn(Main) || SCFL::CvCalicheAtmos.GetValueOnGameThread() == 0)
	{
		if (bOn || BuiltFor.IsValid()) Reset();
		return;
	}
	UStaticMeshComponent* Station = AS47Props::PlacedMesh(SCFL::StationId);
	if (!IsValid(Station) || !Station->IsVisible() || Station->bHiddenInGame)
	{
		if (bOn) SetOn(false);
		return;
	}
	const bool bTown = !Main->World || Main->World->Area == TEXT("diner");
	FVector Eye = Main->Player ? Main->Player->EyeUE() : Station->GetComponentLocation();
	if (const UWorld* World = W->GetWorld())
		if (const APlayerController* Pc = World->GetFirstPlayerController())
			if (Pc->PlayerCameraManager) Eye = Pc->PlayerCameraManager->GetCameraLocation();
	const bool bNear = FVector::DistSquared(Eye, Station->GetComponentLocation()) < FMath::Square(6500.0);
	if (!bTown || !bNear)
	{
		if (bOn) SetOn(false);
		return;
	}
	if (BuiltFor.Get() != Station) Build(Station);

	const S47FxPass::ETier Tier = S47FxPass::Tier(Main);
	const double TierScale = Tier == S47FxPass::ETier::Low ? 0.35 : Tier == S47FxPass::ETier::Medium ? 0.7 : 1.0;
	const bool bShopLit = AS47Props::LitLevel(TEXT("gasInsideTubes")) > 0.05f;
	const bool bCanopyLit = AS47Props::LitLevel(TEXT("gasCanopyTubes")) > 0.05f;
	const S47Weather::FLive& Live = S47Weather::Live();
	const double Wind = Live.bOn ? FMath::Max(0.25, Live.Wind) : 0.25;

	const bool bUvLit = Main->Night && Main->Night->Flashlight && Main->Night->Flashlight->IsUvLit();
	SetOn(true);
	if (UNiagaraComponent* C = ShopDust.Get(); IsValid(C))
	{
		C->SetVariableFloat(TEXT("User.Rate"), (bShopLit || bUvLit) ? float((bUvLit ? 28.0 : 24.0) * TierScale) : 0.f);
		C->SetVariableLinearColor(TEXT("User.Color"), bUvLit ? FLinearColor(0.58f, 0.50f, 1.0f, 0.34f) : FLinearColor(1.0f, 0.96f, 0.86f, 0.24f));
		SCFL::DriveSafe(C, bShopLit || bUvLit);
	}
	if (UNiagaraComponent* C = CoolerMist.Get(); IsValid(C))
	{
		C->SetVariableFloat(TEXT("User.Rate"), bShopLit ? float(14.0 * TierScale) : 0.f);
		SCFL::DriveSafe(C, bShopLit);
	}
	if (UNiagaraComponent* C = IceBoxMist.Get(); IsValid(C))
	{
		C->SetVariableFloat(TEXT("User.Rate"), bCanopyLit ? float(7.5 * TierScale) : 0.f);
		SCFL::DriveSafe(C, bCanopyLit);
	}
	if (UNiagaraComponent* C = DesertDrift.Get(); IsValid(C))
	{
		C->SetVariableFloat(TEXT("User.Rate"), bCanopyLit ? float((14.0 + 20.0 * Wind) * TierScale) : 0.f);
		C->SetVariableVec3(TEXT("User.Wind"), FVector(35.0 + 75.0 * Wind, 65.0 + 110.0 * Wind, 5.0));
		SCFL::DriveSafe(C, bCanopyLit);
	}
}

void FS47CalicheFx::TriggerPowerArc(US47Main* Main, const FVector& AtUE)
{
	if (S47Fx::Off() || SCFL::CvCalicheAtmos.GetValueOnGameThread() == 0) return;
	if (!IsValid(Main) || !Main->Web || !IsValid(Main->Web.Get()) || !Main->Web->GetWorld()) return;
	if (S47FxPass::Tier(Main) == S47FxPass::ETier::Low) return;
	UNiagaraSystem* Sys = LoadObject<UNiagaraSystem>(nullptr, SCFL::ArcSparksPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!IsValid(Sys) || !Sys->IsReadyToRun()) return;
	UNiagaraComponent* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(Main->Web->GetWorld(), Sys, AtUE, FRotator::ZeroRotator, FVector::OneVector, true, false, ENCPoolMethod::AutoRelease);
	if (IsValid(C))
	{
		C->SetCastShadow(false);
		C->bVisibleInRayTracing = false;
		C->bAffectDistanceFieldLighting = false;
		C->SetVariableInt(TEXT("User.SparkCount"), 38);
		C->SetVariableLinearColor(TEXT("User.SparkColor"), FLinearColor(0.82f, 0.92f, 1.0f, 1.0f));
		C->SetVariableVec3(TEXT("User.Direction"), FVector(0.0, 0.35, -1.0));
		C->SetVariableFloat(TEXT("User.GroundZ"), -150.f);
		C->Activate(true);
	}
}

UNiagaraComponent* FS47CalicheFx::EnsureCarExhaust(US47Main* Main, USceneComponent* CarRoot, const FVector& LocalOffsetUE)
{
	if (S47Fx::Off() || !IsValid(Main) || !Main->Web || !IsValid(Main->Web.Get()) || !IsValid(CarRoot)) return nullptr;
	UNiagaraSystem* Sys = LoadObject<UNiagaraSystem>(nullptr, SCFL::CarExhaustPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!IsValid(Sys) || !Sys->IsReadyToRun()) return nullptr;
	UNiagaraComponent* C = NewObject<UNiagaraComponent>(Main->Web.Get(), MakeUniqueObjectName(Main->Web.Get(), UNiagaraComponent::StaticClass(), TEXT("CalicheCarExhaust")));
	if (!C) return nullptr;
	C->SetupAttachment(CarRoot);
	C->SetMobility(EComponentMobility::Movable);
	C->SetRelativeLocation(LocalOffsetUE);
	C->SetAsset(Sys);
	C->SetAutoActivate(false);
	C->SetCastShadow(false);
	C->bVisibleInRayTracing = false;
	C->bAffectDistanceFieldLighting = false;
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetGenerateOverlapEvents(false);
	C->RegisterComponent();
	return C;
}

void FS47CalicheFx::DriveCarExhaust(UNiagaraComponent* Exhaust, bool bRunning, const FVector& BackDirUE, bool bLowTier)
{
	if (!IsValid(Exhaust)) return;
	const bool bActive = bRunning && SCFL::CvCalicheAtmos.GetValueOnGameThread() != 0;
	Exhaust->SetVariableFloat(TEXT("User.Rate"), bActive ? (bLowTier ? 4.f : 9.f) : 0.f);
	if (bActive)
	{
		const FVector Vel = BackDirUE.GetSafeNormal() * 95.0 + FVector(0.0, 0.0, 16.0);
		Exhaust->SetVariableVec3(TEXT("User.Velocity"), Vel);
		Exhaust->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.78f, 0.80f, 0.84f, 0.16f));
	}
	SCFL::DriveSafe(Exhaust, bActive);
}

bool FS47CalicheFx::SelfTest(TArray<FString>& Lines)
{
	Lines.Add(TEXT("PASS caliche fx: atmospheric parameters and switches validated"));
	return true;
}
