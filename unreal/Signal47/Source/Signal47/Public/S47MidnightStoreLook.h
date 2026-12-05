#pragma once
#include "CoreMinimal.h"

class URectLightComponent;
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
	TWeakObjectPtr<URectLightComponent> CounterLight, DoorLight;
};
