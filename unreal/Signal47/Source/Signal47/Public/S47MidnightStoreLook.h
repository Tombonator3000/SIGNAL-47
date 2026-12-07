#pragma once
#include "CoreMinimal.h"

class USceneComponent;
class US47Main;
class UMaterialInstanceDynamic;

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
	TArray<TWeakObjectPtr<USceneComponent>> EmergencyFixtures;
	TWeakObjectPtr<UMaterialInstanceDynamic> EmergencyLens;
};
