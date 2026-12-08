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
	// PLAY-1208 (s47.caliche.LampBodies; Tom's photo 2 after d319: a red light floats in the dark doorway of the back hall): each red
	// emergency lens gets its battery box above it and a rod up to the ceiling, or is lifted under a ceiling more than RodMaxCm (0.45 m) above it.
	// Called once the back rooms (their ceilings) are built. 0: the bare lenses of d319.
	void FitBodies(US47Main* Main);
	static constexpr double RodMaxCm=45., UnderCeilingCm=7., CeilingSearchCm=320.;
	void SetPower(US47Main* Main,bool bPowered);
	void Stop(US47Main* Main);
	bool PowerMatches(bool bPowered) const;
	void BagSound(US47Main* Main) const;
	void SaleSound(US47Main* Main) const;

private:
	TArray<TWeakObjectPtr<USceneComponent>> EmergencyFixtures;
	TArray<TWeakObjectPtr<USceneComponent>> LampBodies; // PLAY-1208
	TWeakObjectPtr<UMaterialInstanceDynamic> EmergencyLens;
};
