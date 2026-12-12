#include "S47TownLevel.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"

namespace
{
 void ShowTownPart(UStaticMeshComponent* Part, bool bShow, bool bQueryProp)
 {
  if (!Part || !IsValid(Part->GetOwner())) return;
  Part->GetOwner()->SetActorHiddenInGame(!bShow);
  Part->GetOwner()->SetActorEnableCollision(bShow || bQueryProp);
 }
}

FName FS47TownLevel::RemodelKey(const FString& Building, const FString& Part)
{
 return FName(*(TEXT("S47TownPart.") + Building + TEXT(".") + Part));
}

void FS47TownLevel::Load(UWorld* World)
{
 if (!World || !FPackageName::DoesPackageExist(TEXT("/Game/Signal47/Maps/Caliche_Town"))) return;
 const TSoftObjectPtr<UWorld> Map(FSoftObjectPath(TEXT("/Game/Signal47/Maps/Caliche_Town.Caliche_Town")));
 bool bOk = false;
 Stream = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(World, Map, FTransform::Identity, bOk, TEXT("Caliche_Town_Main"));
 if (!bOk || !Stream.IsValid())
 {
  UE_LOG(LogTemp, Error, TEXT("S47 Town: stream failed"));
  return;
 }
 Stream->SetShouldBeVisible(true);
 World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
 ULevel* Level = Stream->GetLoadedLevel();
 if (!Level || !Level->bIsVisible)
 {
  UE_LOG(LogTemp, Error, TEXT("S47 Town: level not ready"));
  Unload();
  return;
 }
 TSet<FName> Duplicates;
 for (AActor* A : Level->Actors)
 {
  if (!IsValid(A)) continue;
  for (FName Tag : A->Tags)
  {
   if (Tag.ToString().StartsWith(TEXT("S47TownDecal.")))
   {
    A->SetActorHiddenInGame(true);
    auto* Decal = Cast<UDecalComponent>(A->GetRootComponent());
    if (Decals.Contains(Tag) || !Decal || !Decal->GetDecalMaterial()) Duplicates.Add(Tag);
    else Decals.Add(Tag, Decal);
    continue;
   }
   if (!Tag.ToString().StartsWith(TEXT("S47TownPart."))) continue;
   auto* Part = A->FindComponentByClass<UStaticMeshComponent>();
   A->SetActorHiddenInGame(true);
   A->SetActorEnableCollision(false);
   if (Parts.Contains(Tag) || !Part || !Part->GetStaticMesh()) Duplicates.Add(Tag);
   else Parts.Add(Tag, Part);
  }
 }
 for (FName Bad : Duplicates)
 {
  Parts.Remove(Bad);
  Decals.Remove(Bad);
  UE_LOG(LogTemp, Error, TEXT("S47 Town: invalid or duplicate %s, keeping runtime part"), *Bad.ToString());
 }
 UE_LOG(LogTemp, Display, TEXT("S47 Town: %d parts indexed"), Parts.Num());
}

UStaticMeshComponent* FS47TownLevel::Claim(FName Key, const FTransform* WalkPlan, const UStaticMesh* ExpectedMesh, EProp Prop)
{
 const auto* Found = Parts.Find(Key);
 auto* Part = Found ? Found->Get() : nullptr;
 if (!Part) return nullptr;
 // A moved model must never silently separate from its plan's walls, exits and stairs.
 if (WalkPlan && (FVector::Dist2D(Part->GetComponentLocation(), WalkPlan->GetLocation()) > 1.0
     || !Part->GetComponentQuat().Equals(WalkPlan->GetRotation(), 1.e-5)
     || !Part->GetComponentScale().Equals(WalkPlan->GetScale3D(), .001)))
 {
  UE_LOG(LogTemp, Error, TEXT("S47 Town: %s misaligned with walk plan, keeping runtime part"), *Key.ToString());
  return nullptr;
 }
 // The sign posts and the store's sockets use exact plan heights. House height is authored.
 if (Prop != EProp::None)
 {
  if (!WalkPlan || Part->GetStaticMesh() != ExpectedMesh
      || (Prop == EProp::Store && Part->Mobility != EComponentMobility::Movable)
      || (Prop != EProp::Home && FMath::Abs(Part->GetComponentLocation().Z - WalkPlan->GetLocation().Z) > 1.0))
  {
   UE_LOG(LogTemp, Error, TEXT("S47 Town: %s incompatible with prop plan, keeping runtime part"), *Key.ToString());
   return nullptr;
  }
  // These props retain query collision outside town, as on Web. CalicheGround probes
  // the shells and store variants copy effective collision even when starting at SARO.
  QueryProps.Add(Key);
 }
 Claimed.Add(Key);
 ShowTownPart(Part, bShow, Prop != EProp::None);
 return Part;
}

UDecalComponent* FS47TownLevel::ClaimDecal(FName Key)
{
 const auto* Found = Decals.Find(Key);
 auto* Decal = Found ? Found->Get() : nullptr;
 if (!Decal || !IsValid(Decal->GetOwner())) return nullptr;
 ClaimedDecals.Add(Key);
 Decal->GetOwner()->SetActorHiddenInGame(!bShow);
 return Decal;
}

void FS47TownLevel::SetArea(const FString& Area, bool bVisible)
{
 if (bShow == bVisible) return;
 bShow = bVisible;
 int32 VisibleDecals = 0;
 for (FName Key : ClaimedDecals)
  if (auto* D = Decals.FindChecked(Key).Get(); D && IsValid(D->GetOwner()))
  {
   D->GetOwner()->SetActorHiddenInGame(!bShow);
   if (D->IsRegistered() && D->IsVisible() && !D->bHiddenInGame && !D->GetOwner()->IsHidden()) ++VisibleDecals;
  }
 UE_LOG(LogTemp, Display, TEXT("S47 Town decals: %d/%d bound, shown=%d area=%s visible=%d"), ClaimedDecals.Num(), Decals.Num(), bShow, *Area, VisibleDecals);
 for (FName Key : Claimed) ShowTownPart(Parts.FindChecked(Key).Get(), bShow, QueryProps.Contains(Key));
 UE_LOG(LogTemp, Display, TEXT("S47 Town: %d/%d bound, shown=%d area=%s"), Claimed.Num(), Parts.Num(), bShow, *Area);
}

void FS47TownLevel::Unload()
{
 if (Stream.IsValid()) Stream->SetIsRequestingUnloadAndRemoval(true);
 Stream.Reset();
 Decals.Reset();
 ClaimedDecals.Reset();
 Parts.Reset();
 Claimed.Reset();
 QueryProps.Reset();
 bShow = false;
}
