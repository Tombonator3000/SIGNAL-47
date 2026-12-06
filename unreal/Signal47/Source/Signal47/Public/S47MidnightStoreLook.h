#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class URectLightComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class US47Main;

// Local practicals and sounds used by the Caliche clerk, removed at clock-out.
class FS47MidnightStoreLook
{
public:
	void Start(US47Main* Main);
	void SetPower(US47Main* Main,bool bPowered);
	void Stop(US47Main* Main);
	bool PowerMatches(bool bPowered) const;
	void BagSound(US47Main* Main) const;
	void SaleSound(US47Main* Main) const;

private:
	struct FTube
	{
		TWeakObjectPtr<URectLightComponent> Light;
		FColor Original;
	};
	TArray<FTube> Tubes;
	TWeakObjectPtr<UStaticMeshComponent> PanelMesh;
	TWeakObjectPtr<UMaterialInterface> AppliedPaint;
	TStrongObjectPtr<UMaterialInterface> PriorWallOverride;
	int32 PanelSlot=INDEX_NONE;
	TWeakObjectPtr<URectLightComponent> CounterLight, DoorLight;
};
