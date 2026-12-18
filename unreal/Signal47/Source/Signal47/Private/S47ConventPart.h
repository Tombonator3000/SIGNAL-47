#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "S47ConventPart.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;

// The private pack is optional. The map owns placement and identity, but must
// still load with the white church if the pack is absent on another machine.
UCLASS()
class AS47ConventPart : public AActor
{
	GENERATED_BODY()

public:
	AS47ConventPart();
	virtual void PostRegisterAllComponents() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, Category="San Isidro")
	bool bCastShadow = true;

	// Fixed box parts only. The original 105 meshes keep their native materials.
	UPROPERTY(EditAnywhere, Category="San Isidro")
	FLinearColor BoxColor = FLinearColor::White;

	// An empty slot uses the mesh's own material, or BoxColor for the fixed boxes.
	UPROPERTY(EditAnywhere, Category="San Isidro")
	TArray<TSoftObjectPtr<UMaterialInterface>> Materials;

	UPROPERTY(Transient, DuplicateTransient, VisibleAnywhere, BlueprintReadOnly, Category="San Isidro")
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;

	UFUNCTION(BlueprintPure, Category="San Isidro")
	bool UsesMissionChurch() const;

	UFUNCTION(BlueprintPure, Category="San Isidro")
	FString GetPlacementMaterialPath(int32 Index) const;

	UFUNCTION(BlueprintCallable, CallInEditor, Category="San Isidro")
	void RefreshPart();
};
