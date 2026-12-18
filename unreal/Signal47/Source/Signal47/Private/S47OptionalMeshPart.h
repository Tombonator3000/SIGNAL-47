#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "S47OptionalMeshPart.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

// Placement lives in the level even on machines without the optional model.
// The area driver enables visibility and collision only after claiming a part.
UCLASS()
class AS47OptionalMeshPart : public AActor
{
	GENERATED_BODY()

public:
	AS47OptionalMeshPart();
	virtual void PostRegisterAllComponents() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Placement")
	TSoftObjectPtr<UStaticMesh> Mesh;

	// Leave a slot empty to keep the model's material.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Placement")
	TArray<TSoftObjectPtr<UMaterialInterface>> Materials;

	UPROPERTY(EditAnywhere, Category="Placement")
	bool bCastShadow = true;

	UPROPERTY(EditAnywhere, Category="Placement")
	bool bBlockVisibility = true;

	UPROPERTY(Transient, DuplicateTransient, VisibleAnywhere, BlueprintReadOnly, Category="Placement")
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;

	// Inspect the saved path even when this machine does not have the asset.
	UFUNCTION(BlueprintPure, Category="Placement")
	FString GetPlacementMeshPath() const;

	// Python must distinguish an empty slot from a missing optional override.
	UFUNCTION(BlueprintPure, Category="Placement")
	FString GetPlacementMaterialPath(int32 Index) const;

#if WITH_EDITOR
	// Unreal Python hides most trace channels. Compare the full mask before accepting a placement.
	UFUNCTION(BlueprintPure, Category="Placement")
	static bool HasPlacementResponses(UStaticMeshComponent* Component, bool bTraceVisibility);
#endif

	UFUNCTION(BlueprintCallable, CallInEditor, Category="Placement")
	void RefreshPart();
};
