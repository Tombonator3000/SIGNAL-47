#include "S47CalicheFx.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "S47CountyMap.h"
#include "S47Fx.h"
#include "S47FxPass.h"
#include "S47Main.h"
#include "S47MidnightStation.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47OneStation.h"
#include "S47Props.h"
#include "S47Sky.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLife.h"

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

	double TierScaleOf(S47FxPass::ETier Tier)
	{
		switch (Tier)
		{
			case S47FxPass::ETier::Low: return 0.35;
			case S47FxPass::ETier::Medium: return 0.7;
			case S47FxPass::ETier::High: return 1.0;
		}
		return 1.0;
	}

	double EffectiveWind(bool bWeatherOn, double LiveWind)
	{
		return bWeatherOn ? FMath::Max(0.25, LiveWind) : 0.25;
	}

	float ShopDustRate(bool bShopLit, bool bUvLit, double TierScale)
	{
		return (bShopLit || bUvLit) ? float((bUvLit ? 28.0 : 24.0) * TierScale) : 0.f;
	}

	FLinearColor ShopDustColor(bool bUvLit)
	{
		return bUvLit ? FLinearColor(0.58f, 0.50f, 1.0f, 0.34f) : FLinearColor(1.0f, 0.96f, 0.86f, 0.24f);
	}

	float CoolerMistRate(bool bShopLit, double TierScale)
	{
		return bShopLit ? float(14.0 * TierScale) : 0.f;
	}

	float IceBoxMistRate(bool bCanopyLit, double TierScale)
	{
		return bCanopyLit ? float(7.5 * TierScale) : 0.f;
	}

	float DesertDriftRate(bool bCanopyLit, double Wind, double TierScale)
	{
		return bCanopyLit ? float((14.0 + 20.0 * Wind) * TierScale) : 0.f;
	}

	FVector DesertDriftWind(double Wind)
	{
		return FVector(35.0 + 75.0 * Wind, 65.0 + 110.0 * Wind, 5.0);
	}

	float CarExhaustRate(bool bActive, bool bLowTier)
	{
		return bActive ? (bLowTier ? 4.f : 9.f) : 0.f;
	}

	FVector CarExhaustVelocity(const FVector& BackDirUE)
	{
		return BackDirUE.GetSafeNormal() * 95.0 + FVector(0.0, 0.0, 16.0);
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
	if (URectLightComponent* Wash = BillboardWash.Get(); IsValid(Wash)) Wash->DestroyComponent();
	BillboardWash.Reset();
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
		if (URectLightComponent* Wash = BillboardWash.Get(); IsValid(Wash))
		{
			Wash->SetIntensity(0.f);
			Wash->SetVisibility(false);
		}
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
	if (URectLightComponent* Wash = NewObject<URectLightComponent>(W, MakeUniqueObjectName(W, URectLightComponent::StaticClass(), *FString::Printf(TEXT("CalicheBillboardWash_%d"), N))))
	{
		Wash->SetupAttachment(W->GetRootComponent());
		Wash->SetMobility(EComponentMobility::Movable);
		Wash->SetWorldLocationAndRotation(
			T.TransformPosition(S47Three::ToUE(0.65, 6.45, 7.40)),
			T.TransformVectorNoScale(S47Three::DirToUE(FVector(-0.78, -0.58, 0.0))).Rotation());
		Wash->SetIntensityUnits(ELightUnits::Lumens);
		Wash->SetIntensity(0.f);
		Wash->SetLightColor(FLinearColor(1.0f, 0.72f, 0.40f));
		Wash->SetSourceWidth(540.f);
		Wash->SetSourceHeight(45.f);
		Wash->SetBarnDoorAngle(72.f);
		Wash->SetBarnDoorLength(12.f);
		Wash->SetAttenuationRadius(520.f);
		Wash->SetCastShadows(false);
		Wash->SetVolumetricScatteringIntensity(0.15f);
		Wash->SetVisibility(false);
		Wash->RegisterComponent();
		BillboardWash = Wash;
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
	const bool bTown = !Main->World || Main->World->Area == TEXT("diner") || (S47CountyMap::IsCountyE(W->GetWorld()) && Main->World->Area == TEXT("saro"));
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
	const double TierScale = SCFL::TierScaleOf(Tier);
	const bool bShopLit = AS47Props::LitLevel(TEXT("gasInsideTubes")) > 0.05f;
	const bool bCanopyLit = AS47Props::LitLevel(TEXT("gasCanopyTubes")) > 0.05f;
	const S47Weather::FLive& Live = S47Weather::Live();
	const double Wind = SCFL::EffectiveWind(Live.bOn, Live.Wind);

	const bool bUvLit = Main->Night && Main->Night->Flashlight && Main->Night->Flashlight->IsUvLit();
	SetOn(true);
	if (UNiagaraComponent* C = ShopDust.Get(); IsValid(C))
	{
		C->SetVariableFloat(TEXT("User.Rate"), SCFL::ShopDustRate(bShopLit, bUvLit, TierScale));
		C->SetVariableLinearColor(TEXT("User.Color"), SCFL::ShopDustColor(bUvLit));
		SCFL::DriveSafe(C, bShopLit || bUvLit);
	}
	if (UNiagaraComponent* C = CoolerMist.Get(); IsValid(C))
	{
		C->SetVariableFloat(TEXT("User.Rate"), SCFL::CoolerMistRate(bShopLit, TierScale));
		SCFL::DriveSafe(C, bShopLit);
	}
	if (UNiagaraComponent* C = IceBoxMist.Get(); IsValid(C))
	{
		C->SetVariableFloat(TEXT("User.Rate"), SCFL::IceBoxMistRate(bCanopyLit, TierScale));
		SCFL::DriveSafe(C, bCanopyLit);
	}
	if (UNiagaraComponent* C = DesertDrift.Get(); IsValid(C))
	{
		const bool bDusk = Main->Life && Main->Life->Sky && Main->Life->Sky->Evening > 0.1;
		const bool bDriftActive = bCanopyLit || bDusk;
		C->SetVariableFloat(TEXT("User.Rate"), SCFL::DesertDriftRate(bDriftActive, Wind, TierScale));
		C->SetVariableVec3(TEXT("User.Wind"), SCFL::DesertDriftWind(Wind));
		SCFL::DriveSafe(C, bDriftActive);
	}
	if (URectLightComponent* Wash = BillboardWash.Get(); IsValid(Wash))
	{
		if (Wash->IsVisible() != bCanopyLit) Wash->SetVisibility(bCanopyLit);
		Wash->SetIntensity(bCanopyLit ? 190.f : 0.f);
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
	Exhaust->SetVariableFloat(TEXT("User.Rate"), SCFL::CarExhaustRate(bActive, bLowTier));
	if (bActive)
	{
		const FVector Vel = SCFL::CarExhaustVelocity(BackDirUE);
		Exhaust->SetVariableVec3(TEXT("User.Velocity"), Vel);
		Exhaust->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.78f, 0.80f, 0.84f, 0.16f));
	}
	SCFL::DriveSafe(Exhaust, bActive);
}

bool FS47CalicheFx::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&Lines, &bOk](bool bPass, const TCHAR* What)
	{
		Lines.Add(FString::Printf(TEXT("%s caliche fx: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), What));
		bOk &= bPass;
	};

	// 1. Null-safe lifecycle: SetOn, Build(nullptr), Reset, Step with null Main
	FS47CalicheFx Fx(nullptr);
	const bool bInitClean = !Fx.IsOn() && !Fx.BuiltFor.IsValid() && Fx.Builds == 0
		&& !Fx.ShopDust.IsValid() && !Fx.CoolerMist.IsValid() && !Fx.IceBoxMist.IsValid() && !Fx.DesertDrift.IsValid();
	Fx.SetOn(true);
	const bool bOnTrue = Fx.IsOn();
	Fx.SetOn(true);
	const bool bOnIdempotent = Fx.IsOn();
	Fx.SetOn(false);
	const bool bOnFalse = !Fx.IsOn();
	Fx.SetOn(true);
	Fx.Build(nullptr);
	const bool bBuildNullSafe = !Fx.IsOn() && !Fx.BuiltFor.IsValid() && Fx.Builds == 0;
	Fx.SetOn(true);
	Fx.Reset();
	const bool bResetClean = !Fx.IsOn() && !Fx.BuiltFor.IsValid()
		&& !Fx.ShopDust.IsValid() && !Fx.CoolerMist.IsValid() && !Fx.IceBoxMist.IsValid() && !Fx.DesertDrift.IsValid();
	Fx.SetOn(true);
	Fx.Step(0.016);
	const bool bStepNullSafe = !Fx.IsOn() && !Fx.BuiltFor.IsValid();
	Check(bInitClean && bOnTrue && bOnIdempotent && bOnFalse && bBuildNullSafe && bResetClean && bStepNullSafe,
		TEXT("null-safe lifecycle for SetOn(true/false), Build(nullptr), Reset(), and Step(0.016)"));

	// 2. Null-safe static and local Niagara entry points
	TriggerPowerArc(nullptr, FVector::ZeroVector);
	const UNiagaraComponent* NullExhaust = EnsureCarExhaust(nullptr, nullptr, FVector::ZeroVector);
	DriveCarExhaust(nullptr, true, FVector::ForwardVector, false);
	DriveCarExhaust(nullptr, false, FVector::ZeroVector, true);
	const UNiagaraComponent* NullSpawn = SCFL::SpawnLocal(nullptr, nullptr, SCFL::ShopDustPath, FVector::ZeroVector, FRotator::ZeroRotator, TEXT("CalicheFxTestNull"));
	SCFL::DriveSafe(nullptr, true);
	SCFL::DriveSafe(nullptr, false);
	Check(NullExhaust == nullptr && NullSpawn == nullptr,
		TEXT("null-safe static and local Niagara helpers (TriggerPowerArc, EnsureCarExhaust, DriveCarExhaust, SpawnLocal, DriveSafe)"));

	// 3. Tier scaling and S47FxPass::Tier(nullptr) fallback
	const double ScaleLow = SCFL::TierScaleOf(S47FxPass::ETier::Low);
	const double ScaleMed = SCFL::TierScaleOf(S47FxPass::ETier::Medium);
	const double ScaleHigh = SCFL::TierScaleOf(S47FxPass::ETier::High);
	Check(S47FxPass::Tier(nullptr) == S47FxPass::ETier::High
		&& FMath::IsNearlyEqual(ScaleLow, 0.35)
		&& FMath::IsNearlyEqual(ScaleMed, 0.70)
		&& FMath::IsNearlyEqual(ScaleHigh, 1.00)
		&& ScaleLow < ScaleMed && ScaleMed < ScaleHigh,
		TEXT("tier scaling Low (0.35) < Medium (0.70) < High (1.00) and null Main defaults to High"));

	// 4. Wind coupling and desert drift invariants
	const double WindOff = SCFL::EffectiveWind(false, 2.0);
	const double WindFloor = SCFL::EffectiveWind(true, 0.05);
	const double WindLive = SCFL::EffectiveWind(true, 0.8);
	const float DriftOff = SCFL::DesertDriftRate(false, WindLive, ScaleHigh);
	const float DriftCalm = SCFL::DesertDriftRate(true, WindFloor, ScaleHigh);
	const float DriftGust = SCFL::DesertDriftRate(true, WindLive, ScaleHigh);
	const float DriftLow = SCFL::DesertDriftRate(true, WindLive, ScaleLow);
	const FVector DriftVecCalm = SCFL::DesertDriftWind(WindFloor);
	const FVector DriftVecGust = SCFL::DesertDriftWind(WindLive);
	Check(FMath::IsNearlyEqual(WindOff, 0.25)
		&& FMath::IsNearlyEqual(WindFloor, 0.25)
		&& FMath::IsNearlyEqual(WindLive, 0.8)
		&& DriftOff == 0.f
		&& FMath::IsNearlyEqual(DriftCalm, 19.f)
		&& FMath::IsNearlyEqual(DriftGust, 30.f)
		&& FMath::IsNearlyEqual(DriftLow, 30.f * 0.35f, 1e-4f)
		&& DriftVecCalm.Equals(FVector(53.75, 92.5, 5.0), 1e-4)
		&& DriftVecGust.X > DriftVecCalm.X && DriftVecGust.Y > DriftVecCalm.Y,
		TEXT("wind floor (0.25) and canopy-gated desert drift rate/vector invariants"));

	// 5. Light gating and UV tint invariants for shop dust, cooler mist, and icebox mist
	const float DustDark = SCFL::ShopDustRate(false, false, ScaleHigh);
	const float DustLit = SCFL::ShopDustRate(true, false, ScaleHigh);
	const float DustUv = SCFL::ShopDustRate(false, true, ScaleHigh);
	const float CoolerDark = SCFL::CoolerMistRate(false, ScaleHigh);
	const float CoolerLit = SCFL::CoolerMistRate(true, ScaleHigh);
	const float IceDark = SCFL::IceBoxMistRate(false, ScaleHigh);
	const float IceLit = SCFL::IceBoxMistRate(true, ScaleHigh);
	const FLinearColor WarmDust = SCFL::ShopDustColor(false);
	const FLinearColor UvDust = SCFL::ShopDustColor(true);
	Check(DustDark == 0.f && CoolerDark == 0.f && IceDark == 0.f
		&& FMath::IsNearlyEqual(DustLit, 24.f)
		&& FMath::IsNearlyEqual(DustUv, 28.f)
		&& FMath::IsNearlyEqual(CoolerLit, 14.f)
		&& FMath::IsNearlyEqual(IceLit, 7.5f)
		&& WarmDust.R > WarmDust.B && UvDust.B > UvDust.R,
		TEXT("light gating extinguishes rates when unlit; UV boosts shop dust rate and shifts tint violet"));

	// 6. Car exhaust rate and velocity invariants
	const float ExhOffHigh = SCFL::CarExhaustRate(false, false);
	const float ExhOffLow = SCFL::CarExhaustRate(false, true);
	const float ExhOnLow = SCFL::CarExhaustRate(true, true);
	const float ExhOnHigh = SCFL::CarExhaustRate(true, false);
	const FVector ExhVelZero = SCFL::CarExhaustVelocity(FVector::ZeroVector);
	const FVector ExhVelBack = SCFL::CarExhaustVelocity(FVector(3.0, 0.0, 0.0));
	Check(ExhOffHigh == 0.f && ExhOffLow == 0.f
		&& FMath::IsNearlyEqual(ExhOnLow, 4.f)
		&& FMath::IsNearlyEqual(ExhOnHigh, 9.f)
		&& ExhVelZero.Equals(FVector(0.0, 0.0, 16.0), 1e-6)
		&& ExhVelBack.Equals(FVector(95.0, 0.0, 16.0), 1e-6),
		TEXT("car exhaust rates (0 off, 4 low, 9 high) and normalized 95 cm/s + 16 cm/s lift velocity"));

	// 7. Station anchors, extents, asset paths, and existing cvar presence
	bool bPathsOk = FString(SCFL::StationId) == TEXT("gasStation");
	for (const TCHAR* AssetPath : { SCFL::ShopDustPath, SCFL::CoolerMistPath, SCFL::DesertDriftPath, SCFL::CarExhaustPath, SCFL::ArcSparksPath })
	{
		bPathsOk &= FString(AssetPath).StartsWith(TEXT("/Game/Signal47/FX/NS_S47_"));
	}
	bool bExtentsOk = true;
	for (const FVector& Ext : { SCFL::ShopExtentUE, SCFL::CoolerExtentUE, SCFL::IceBoxExtentUE, SCFL::ForecourtExtentUE })
	{
		bExtentsOk &= !Ext.ContainsNaN() && Ext.GetMin() > 0.0;
	}
	const FVector ShopUE = S47Three::ToUE(SCFL::ShopCentreThree);
	const bool bCoordOk = !ShopUE.ContainsNaN() && ShopUE.Equals(FVector(-530.0, 710.0, 300.0), 1e-4);
	const bool bCvarOk = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.fx.CalicheAtmos")) != nullptr;
	Check(bPathsOk && bExtentsOk && bCoordOk && bCvarOk,
		TEXT("station id, FX asset paths, positive extents, Three->UE anchor conversion, and s47.fx.CalicheAtmos cvar"));

	return bOk;
}
