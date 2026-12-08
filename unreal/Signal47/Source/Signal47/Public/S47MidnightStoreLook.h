#pragma once
#include "CoreMinimal.h"

class USceneComponent;
class US47Main;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class AS47Web;
namespace S47MidnightDressing { class FSwap; }

// Local practicals and sounds used by the Caliche clerk, removed at clock-out.
class FS47MidnightStoreLook
{
public:
	FS47MidnightStoreLook();
	~FS47MidnightStoreLook();
	void Start(US47Main* Main);
	void SetPower(US47Main* Main,bool bPowered);
	void Stop(US47Main* Main);
	bool PowerMatches(bool bPowered) const;
	void BagSound(US47Main* Main) const;
	void SaleSound(US47Main* Main) const;

private:
	void BuildUnits(AS47Web* World,UStaticMesh* Cube,UMaterialInterface* Base,UMaterialInstanceDynamic* Lens);
	TArray<TWeakObjectPtr<USceneComponent>> EmergencyFixtures;
	TWeakObjectPtr<UMaterialInstanceDynamic> EmergencyLens;
	// BACKROOMS-3A (s47.look.GasModels.Emergency): the five wall units in place of the lens cubes, each its own red cone at a power cut;
	// the unit's charge lamp lit on mains (S47MidnightDressing swaps them live with the d319 cubes)
	TArray<TWeakObjectPtr<USceneComponent>> UnitParts, UnitLights;
	TWeakObjectPtr<UMaterialInstanceDynamic> ChargeLamp;
	TUniquePtr<S47MidnightDressing::FSwap> EmergencySwap;
};
