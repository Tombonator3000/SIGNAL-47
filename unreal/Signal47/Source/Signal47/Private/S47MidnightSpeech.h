#pragma once

#include "CoreMinimal.h"

class UPoseableMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

// Drives the existing face on the current physical customer for the duration of a spoken line.
class FS47MidnightSpeech
{
public:
	void Begin(UPoseableMeshComponent* Shopper, const FString& Words);
	void Step(double Dt);
	void Stop();
	bool Speaking() const { return Remaining>0.; }
	double SecondsLeft() const { return FMath::Max(0.,Remaining-Elapsed); }
	float MouthOpen() const;
private:
	TWeakObjectPtr<UPoseableMeshComponent> Skin;
	TWeakObjectPtr<UMaterialInstanceDynamic> Face;
	TWeakObjectPtr<UMaterialInterface> Rest;
	TArray<float> Articulation;
	double Elapsed=0., Remaining=0.;
};
