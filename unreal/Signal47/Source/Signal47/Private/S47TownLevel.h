#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "S47WorldLayer.h"
#include "S47TownSites.h"

class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class ULocalLightComponent;
class URectLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UWorld;
class AS47Web;

// Caliche_Town stays loaded in the road frame. Only claimed parts take
// over for the runtime builder, including when an optional plan is off.
struct FS47TownLevel
{
 enum class EProp { None, Home, Sign, Store, Access, FrontWalk, Boundary };
 void Load(UWorld* World);
 void BindCountyLights(UWorld* World, bool bFuel);
 void SetCountyServiceVisible(bool bVisible);
 UStaticMeshComponent* CountyFixture(FName Key);
 UStaticMeshComponent* RadioFrame() const { return CountyGlass.Get(); }
 void SetArea(const FString& Area, bool bVisible);
 void Unload();
 const TArray<S47TownSites::FSite>& SitePlan() const { return PlacedSites; }
 UStaticMeshComponent* ClaimGrange(const AS47Web* Web);
 void PlaceSchool(bool bInvalid, const AS47Web* Web);
 bool IsActiveRoof(const UStaticMeshComponent* Component) const;
 // Guard only: inspect even rejected actors before optional assets or InspectMesa.
 bool HasMesaFrameEdit() const;
 bool ReadRadioBoard(TOptional<double>& OutX) const;
 // After Load, before ClaimMesa. Kit is the complete result of LoadAll().
 enum class EMesaFrame { Absent, Invalid, Ready };
 EMesaFrame InspectMesa(const TArray<UStaticMesh*>& Kit, double& OutYcm) const;
 bool HasMesaParts() const { return !Mesa.IsEmpty(); }
#if WITH_EDITOR
 bool IsActiveMesaFloor(const UStaticMeshComponent* Component) const;
#endif
 bool ClaimMesa(const TArray<UStaticMesh*>& Fixed, const FTransform& Frame, UMaterialInterface* Clean,
   UMaterialInterface* LeafClean, int32& CleanSlots, int32& LeafSlots);
 UStaticMeshComponent* Claim(FName Key, const FTransform* WalkPlan = nullptr, const UStaticMesh* ExpectedMesh = nullptr, EProp Prop = EProp::None);
 UDecalComponent* ClaimDecal(FName Key, UMaterialInstanceDynamic* Tint = nullptr);
 bool HasConventBoxes() const;
 // Probe indexed slots without claiming anything until the whole group fits.
 const UStaticMeshComponent* PeekPart(FName Key) const;
 UMaterialInstanceDynamic* UseMid(UStaticMeshComponent* C, int32 Slot, UMaterialInstanceDynamic* Supplied = nullptr);
 void TrackPropLight(UStaticMeshComponent* Fixture, URectLightComponent* Light);
 static bool ReturnedLight(const TWeakObjectPtr<ULocalLightComponent>& Light);
 ULocalLightComponent* ClaimLight(FName Key, const UClass* Expected, bool bInterior, double& Lumens);
 static FName RemodelKey(const FString& Building, const FString& Part);

private:
 TWeakObjectPtr<UStaticMeshComponent> CountyGlass;
 bool IndexLamp(AActor* A, ULevel* Level, UWorld* World, TSet<FName>& Duplicates);
 void PlaceGrange(bool bInvalid);
 bool bGrange = false;
 bool bGrangeMoved = false;
 FTransform HallFrame = FTransform::Identity;
 static bool SingleHallKey(const AActor* A, FName Key);
 TArray<S47TownSites::FSite> PlacedSites;
 FS47WorldLayer Layer;
 TMap<FName, TWeakObjectPtr<AActor>> Decorations;
 // Always shown once applied. Never add these to the area-managed Parts or Claimed sets.
 TMap<FName, TWeakObjectPtr<AActor>> Mesa;
 bool bInvalidMesaSource = false;
 bool CheckMesa(const TArray<UStaticMesh*>& Fixed, const FTransform& Frame, UMaterialInterface* Clean,
   UMaterialInterface* LeafClean, int32& Shell, int32& Walls, bool& bOriginal, bool bReport) const;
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
 struct FCountyServiceActor
 {
  TWeakObjectPtr<AActor> Actor;
  bool bHadCollision = false;
 };
 TArray<FCountyServiceActor> CountyServiceActors;
 bool bCountyServiceShown = true;
};

namespace S47TownRemodel { void ReleaseTownLights(const FS47TownLevel* Owner); }
namespace S47PassCurve { void ForgetTownLight(ULocalLightComponent* C); }
namespace S47LampLift { void ForgetTownLight(ULocalLightComponent* C); }
namespace S47Atmos { void ForgetTownLight(ULocalLightComponent* C); }
