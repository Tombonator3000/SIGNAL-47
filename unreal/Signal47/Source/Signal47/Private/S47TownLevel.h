#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "S47WorldLayer.h"

class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class ULocalLightComponent;
class URectLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UWorld;

// Caliche_Town stays loaded in the road frame. Only claimed parts take
// over for the runtime builder, including when an optional plan is off.
struct FS47TownLevel
{
 enum class EProp { None, Home, Sign, Store, Access, FrontWalk, Boundary };
 void Load(UWorld* World);
 void SetArea(const FString& Area, bool bVisible);
 void Unload();
 bool IsActiveRoof(const UStaticMeshComponent* Component) const;
 bool HasMesaParts() const { return !Mesa.IsEmpty(); }
 bool ClaimMesa(const TArray<UStaticMesh*>& Fixed, const FTransform& Frame, UMaterialInterface* Clean,
   UMaterialInterface* LeafClean, int32& CleanSlots, int32& LeafSlots);
 UStaticMeshComponent* Claim(FName Key, const FTransform* WalkPlan = nullptr, const UStaticMesh* ExpectedMesh = nullptr, EProp Prop = EProp::None);
 UDecalComponent* ClaimDecal(FName Key, UMaterialInstanceDynamic* Tint = nullptr);
 UMaterialInstanceDynamic* UseMid(UStaticMeshComponent* C, int32 Slot, UMaterialInstanceDynamic* Supplied = nullptr);
 void TrackPropLight(UStaticMeshComponent* Fixture, URectLightComponent* Light);
 static bool ReturnedLight(const TWeakObjectPtr<ULocalLightComponent>& Light);
 ULocalLightComponent* ClaimLight(FName Key, const UClass* Expected, bool bInterior, double& Lumens);
 static FName RemodelKey(const FString& Building, const FString& Part);

private:
 FS47WorldLayer Layer;
 // Always shown once applied. Never add these to the area-managed Parts or Claimed sets.
 TMap<FName, TWeakObjectPtr<AActor>> Mesa;
 void AuditMesa(const TCHAR* Phase) const;
 struct FMaterialChange
 {
  TWeakObjectPtr<UStaticMeshComponent> Part;
  TWeakObjectPtr<UStaticMesh> Mesh;
  TWeakObjectPtr<UDecalComponent> Decal;
  int32 Slot = INDEX_NONE;
  TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
  TWeakObjectPtr<UMaterialInterface> Before;
 };
 TArray<FMaterialChange> ChangedMaterials;
 struct FPartState
 {
  TWeakObjectPtr<UStaticMeshComponent> Part;
  TWeakObjectPtr<UStaticMesh> Mesh;
  double Height = 0, ScaleZ = 1;
  float Cull = 0;
  ECollisionEnabled::Type Collision = ECollisionEnabled::NoCollision;
  FCollisionResponseContainer Responses;
  bool bHidden = false, bVisible = false, bBoundary = false;
 };
 TMap<FName, FPartState> BorrowedParts;
 TMap<FName,TWeakObjectPtr<UStaticMeshComponent>> Parts;
 TMap<FName,TWeakObjectPtr<UDecalComponent>> Decals;
 struct FLamp
 {
  TWeakObjectPtr<ULocalLightComponent> Component;
  float Lumens = 0;
  bool bShadow = false, bVisible = false, bHidden = false;
  TWeakObjectPtr<AActor> Owner;
  float Scattering = 0;
  bool bVolumetricShadow = false;
 };
 // Includes rejected and duplicate components, which are muted before claims.
 TArray<FLamp> BorrowedLamps;
 struct FPropLight
 {
  TWeakObjectPtr<UStaticMeshComponent> Fixture;
  TWeakObjectPtr<URectLightComponent> Light;
 };
 TArray<FPropLight> RuntimePropLights;
 TMap<FName,FLamp> Lamps;
 TSet<FName> ClaimedLights;
 TSet<FName> ClaimedDecals;
 TSet<FName> Claimed;
 TSet<FName> QueryProps;
 bool bShow = false;
};

namespace S47TownRemodel { void ReleaseTownLights(const FS47TownLevel* Owner); }
namespace S47PassCurve { void ForgetTownLight(ULocalLightComponent* C); }
namespace S47LampLift { void ForgetTownLight(ULocalLightComponent* C); }
namespace S47Atmos { void ForgetTownLight(ULocalLightComponent* C); }
