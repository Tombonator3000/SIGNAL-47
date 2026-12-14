#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "S47StationLampMount.generated.h"

/** Authored origin for a station rect light. The existing power and flicker system owns the live emitter. */
UCLASS(ClassGroup=(Signal47), meta=(BlueprintSpawnableComponent))
class SIGNAL47_API US47StationLampMount : public USceneComponent
{
	GENERATED_BODY()
public:
	/** Scale emitted light before power and time-of-day modulation. Does not change the tube material. */
	UPROPERTY(EditAnywhere, Category="Station Light", meta=(ClampMin="0",ClampMax="2"))
	float BrightnessScale = 1.f;
};
