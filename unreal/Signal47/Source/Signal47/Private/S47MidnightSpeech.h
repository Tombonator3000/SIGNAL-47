#pragma once

#include "CoreMinimal.h"

class UPoseableMeshComponent;
class UMaterialInstanceDynamic;
class US47Audio;
class FS47BufferSourceNode;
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
	TWeakObjectPtr<US47Audio> Audio;
	TSharedPtr<FS47BufferSourceNode> Syllable;
	FRandomStream Inflection;
	float Register=1.f;
	double NextSyllable=0.;
	void VoiceBeat(float Open);
	double Elapsed=0., Remaining=0.;
};
