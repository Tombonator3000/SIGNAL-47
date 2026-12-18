#pragma once
#include "CoreMinimal.h"
#include "S47Neon.h"
#include "UObject/StrongObjectPtr.h"
class AActor;
class AS47Web;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USceneComponent;
class URectLightComponent;

/** Authored motel replacement; live story nodes and existing vehicle assets remain authoritative. */
class FS47MotelV2
{
public:
 ~FS47MotelV2();
 static TSharedPtr<FS47MotelV2> Build(AS47Web* Web);
 void Update();
 void DetachBakedDuplicates(const TMap<FString,int32>& Handles,const struct FS47WorldLayer* Layer);
 void ReturnBakedGlows();
 bool Audit(TArray<FString>& Lines) const;
 static double FloorAt(double X,double Z);
 static TOptional<FVector> SignPhotoTarget();
 // World Three XZ rectangles: [minX,maxX,minZ,maxZ]. Empty when the replacement is inactive.
 static TArray<FVector4> LandscapeFootprints();
private:
 TWeakObjectPtr<AS47Web> Web;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts,Retired;
 TArray<int32> RetiredNamedRoots;
 struct FMovedInteraction { int32 Node; FVector Position,Scale; };
 TArray<FMovedInteraction> MovedInteractions;
 int32 PayphoneNode=INDEX_NONE;
 // Originale additive lyskvad er dekor, ikke en gangflate eller synshindring.
 TWeakObjectPtr<UStaticMeshComponent> CourtLightPools;
 TWeakObjectPtr<UStaticMesh> CourtLightPoolMesh;
 TWeakObjectPtr<UMaterialInterface> CourtLightPoolMaterial;
 FTransform CourtLightPoolRelativeTransform=FTransform::Identity;
 // Door leaves can remove earlier rows from the shared walk array. Identity must survive reindexing.
 TArray<FString> DisabledColliderIds;
 TArray<FIntPoint> RetiredSignGlows,RetiredSignPools;
 TMap<int32,FVector> ProtectedPositions;
 TMap<int32,TWeakObjectPtr<USceneComponent>> ProtectedComponents;
 bool bInitialAnchorsPreserved=false;
 int32 ExpectedPartCount=0;
 struct FGlow { TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Base; int32 Slot; float Reference; int32 DaySlot=INDEX_NONE; bool SpatialDaylight=false; };
 TArray<FGlow> Glows;
 struct FGlowLease
 {
  TWeakObjectPtr<UStaticMeshComponent> Part;
  TWeakObjectPtr<AActor> Owner;
  TWeakObjectPtr<UStaticMesh> Mesh;
  int32 Slot;
  TWeakObjectPtr<UMaterialInstanceDynamic> Applied;
  // The office daylight parent is not the original material. Keep that override alive across GC.
  TStrongObjectPtr<UMaterialInterface> Before;
 };
 TArray<FGlowLease> GlowLeases;
 TWeakObjectPtr<class ULevel> BoundGlowLevel;
 TWeakObjectPtr<UStaticMeshComponent> NeonSign;
 TArray<TWeakObjectPtr<URectLightComponent>> NeonSpill;
 // NEON-20261119: the sign's halo (its rect lights are the spill); the letters are one slot, so the whole sign is a worn tube
 S47Neon::FSign NeonHalo;
 struct FFloor { double MinX,MaxX,MinZ,MaxZ,Y; };
 static TArray<FFloor> Floors;
 static TWeakObjectPtr<UStaticMeshComponent> PhotoSignComponent;
 int32 PatchCount=0,CarCount=0,AddedColliders=0;
};
