#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "S47WorldLayer.generated.h"

class AActor;
class AS47Web;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class ULocalLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class ULevel;
class ULevelStreamingDynamic;
class UWorld;

// One identity layer. Projected copies remain separate and always belong to Web.
// Fixed layers may be persistent or AlwaysLoaded. Area switches need dynamic streams.
struct FS47WorldLayer
{
 FS47WorldLayer() = default;
 FS47WorldLayer(const FS47WorldLayer&) = delete;
 FS47WorldLayer& operator=(const FS47WorldLayer&) = delete;
 ULevel* Load(UWorld* World, const TCHAR* MapName);
 ULevel* BorrowCountyTown(UWorld* World, bool bFuel);
 ULevelStreamingDynamic* LoadArea(UWorld* World, const TCHAR* MapName, const TCHAR* InstanceName, bool bStartVisible);
 ULevel* Get() const;
 UStaticMeshComponent* BindSaroPart(AS47Web* Web, FName Tag, int32 Parent, const TCHAR* Name, int32& Node, const UStaticMesh* Expected = nullptr,
   const FTransform* RequiredTransform = &FTransform::Identity);
 bool EnableRestroomLook(UStaticMeshComponent* Part);
 enum class EOfficeGroup : uint8 { Dale, Desk, Station };
 UStaticMeshComponent* ClaimOfficePart(AS47Web* Web, const FString& Id, EOfficeGroup Group);
 void AuditOfficeParts(const TCHAR* Phase, EOfficeGroup Group) const;
 // EastWing owns visibility in Parts. Only the fixed walls and ceiling participate in traces.
 enum class EWingPart : uint8 { Prop, Finish, Structure };
 UStaticMeshComponent* ClaimWingPart(AS47Web* Web, FName Tag, const UStaticMesh* Expected, EWingPart Kind = EWingPart::Prop);
 // Full S47SaroDecal.<ComponentName> key. Placement and projection belong to the level.
 // An invalid or ambiguous level entry still owns its key. A second projector must not cover it.
 bool HasDecalKey(FName Key) const { return DecalActors.Contains(Key); }
 UDecalComponent* ClaimDecal(FName Key, UMaterialInterface* Parent, UMaterialInstanceDynamic*& OutMID,
   UMaterialInstanceDynamic* Shared = nullptr);
 // False only for non-layer components. A replaced decal no longer accepts driver writes.
 bool SetDecalVisible(UDecalComponent* Decal, bool bVisible);
 void AuditDecals(FName Area, bool bInside);
 // Only the flags written by Web belong to this mask. A decal or finish never claims collision.
 void Mask(AActor* Actor, bool bHidden, TOptional<bool> Collision = {});
 bool Borrows(const AActor* Actor) const;
 static bool IsReturnedOutpostLight(const TWeakObjectPtr<ULocalLightComponent>& Light);
 // Keep the authored track in charge of placement, replacing only its stock material during play.
 bool BindTrack(AS47Web* Web, int32 Node);
 void Unload();
 static void Retire(ULevelStreamingDynamic* Stream);
 static void FlushRetired(UWorld* World);
private:
 // Reconcile can run twice per frame. Decide once per loaded layer, including the live ranch strip.
 TMap<int32, bool> TrackUsesLevel;
 TArray<TUniqueFunction<void()>> TrackReturns;
 void SaveOutpostLights(ULevel* Level);
 TArray<TUniqueFunction<bool(const FS47WorldLayer&)>> RestoreLights;
 struct FFlag
 {
  bool bTracked = false, bBefore = false, bLast = false;
  void Write(bool bCurrent, bool bNext)
  {
   // A later writer may have taken over this flag between area switches.
   if (!bTracked || bCurrent != bLast) bBefore = bCurrent;
   bTracked = true;
   bLast = bNext;
  }
  bool ShouldRestore(bool bCurrent) const { return bTracked && bCurrent == bLast && bCurrent != bBefore; }
 };
 struct FDecalLease
 {
  FName Key;
  TWeakObjectPtr<AActor> Owner;
  TWeakObjectPtr<UMaterialInterface> Before;
  TWeakObjectPtr<UMaterialInstanceDynamic> Applied;
  FFlag Visible;
 };
 TMap<FName, TWeakObjectPtr<AActor>> DecalActors;
 TMap<TWeakObjectPtr<UDecalComponent>, FDecalLease> DecalLeases;
 TMap<FName, TWeakObjectPtr<AActor>> DaleActors, DeskActors, StationActors;
 void IndexSaroParts(ULevel* Level);
 void ReturnSaroDecals();
 FString LastDecalAudit;
 struct FMask
 {
  FFlag Hidden, Collision;
  TWeakObjectPtr<UStaticMeshComponent> SaroRoot;
  bool bRestroomLook = false;
  bool bWasVisible = false;
 };
 TMap<TWeakObjectPtr<AActor>, FMask> Masks;
 ULevel* Bind(UWorld* World, const TCHAR* MapName, const TCHAR* InstanceName, bool bStartVisible);
 TWeakObjectPtr<ULevelStreamingDynamic> BorrowedArea;
 bool bWasLoaded = false, bWasVisible = false;
 TWeakObjectPtr<ULevelStreamingDynamic> Owned;
 TWeakObjectPtr<ULevel> Bound;
};

// Pass objects and values across the scripting boundary. Typed element handles
// are only meaningful inside the current level editor selection set.
UCLASS()
class US47WorldEditorTools : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable, Category="Signal47|Authoring")
 static bool CanMoveInEditor(AActor* Actor);
 UFUNCTION(BlueprintCallable, Category="Signal47|Authoring")
 static bool IsNatureInstanceSelected(class UHierarchicalInstancedStaticMeshComponent* Component, int32 Index);
 UFUNCTION(BlueprintCallable, Category="Signal47|Authoring")
 static FString FocusNatureInstance(class UHierarchicalInstancedStaticMeshComponent* Component, int32 Index, FVector ExpectedPivot);
#endif
};
