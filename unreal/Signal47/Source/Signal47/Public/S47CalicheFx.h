#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class UNiagaraComponent;
class URectLightComponent;
class US47Main;
class UStaticMeshComponent;

/**
 * CALICHE-ATMOS-20261208 (D323): Subtle atmospheric Niagara effects for Caliche Motor Service
 * across all modes (dust motes in shop light cones, cold mist under the cooler, low desert dust
 * drift on the forecourt, power-outage breaker sparks, and idling car exhaust in Night Shift).
 * Controlled by s47.fx.CalicheAtmos (1 on, 0 off). Falls back gracefully if any Niagara asset is absent.
 */
class SIGNAL47_API FS47CalicheFx
{
public:
	explicit FS47CalicheFx(US47Main* Main) : M(Main) {}

	void Step(double Dt);
	void Reset();
	bool IsOn() const { return bOn; }

	/** Trigger a brief electrical arc burst (NS_S47_ArcSparks) at an Unreal world position. */
	static void TriggerPowerArc(US47Main* Main, const FVector& AtUE);

	/** Create or update an idling exhaust component attached to a car root component. */
	static UNiagaraComponent* EnsureCarExhaust(US47Main* Main, USceneComponent* CarRoot, const FVector& LocalOffsetUE);
	static void DriveCarExhaust(UNiagaraComponent* Exhaust, bool bRunning, const FVector& BackDirUE, bool bLowTier);

	static bool SelfTest(TArray<FString>& Lines);

private:
	void Build(UStaticMeshComponent* Station);
	void SetOn(bool bNow);

	TWeakObjectPtr<US47Main> M;
	TWeakObjectPtr<UStaticMeshComponent> BuiltFor;
	TWeakObjectPtr<UNiagaraComponent> ShopDust;
	TWeakObjectPtr<UNiagaraComponent> CoolerMist;
	TWeakObjectPtr<UNiagaraComponent> IceBoxMist;
	TWeakObjectPtr<UNiagaraComponent> DesertDrift;
	TWeakObjectPtr<URectLightComponent> BillboardWash;
	bool bOn = false;
	int32 Builds = 0;
};
