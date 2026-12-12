#pragma once

#include "CoreMinimal.h"

class ULevelStreamingDynamic;
class UStaticMesh;
class UStaticMeshComponent;
class UWorld;

// Caliche_Town stays loaded in the road frame. Only claimed parts take
// over for the runtime builder, including when an optional plan is off.
struct FS47TownLevel
{
 enum class EProp { None, Home, Sign, Store, Access, FrontWalk };
 void Load(UWorld* World);
 void SetArea(const FString& Area, bool bVisible);
 void Unload();
 UStaticMeshComponent* Claim(FName Key, const FTransform* WalkPlan = nullptr, const UStaticMesh* ExpectedMesh = nullptr, EProp Prop = EProp::None);
 static FName RemodelKey(const FString& Building, const FString& Part);

private:
 TWeakObjectPtr<ULevelStreamingDynamic> Stream;
 TMap<FName,TWeakObjectPtr<UStaticMeshComponent>> Parts;
 TSet<FName> Claimed;
 TSet<FName> QueryProps;
 bool bShow = false;
};
