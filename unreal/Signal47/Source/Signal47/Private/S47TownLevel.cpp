#include "S47TownLevel.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"

namespace
{
 void ShowTownPart(UStaticMeshComponent* Part, bool bShow)
 {
  if (!Part || !IsValid(Part->GetOwner())) return;
  Part->GetOwner()->SetActorHiddenInGame(!bShow);
  Part->GetOwner()->SetActorEnableCollision(bShow);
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
  UE_LOG(LogTemp, Error, TEXT("S47 Town: invalid or duplicate %s, keeping runtime part"), *Bad.ToString());
 }
 UE_LOG(LogTemp, Display, TEXT("S47 Town: %d parts indexed"), Parts.Num());
}

UStaticMeshComponent* FS47TownLevel::Claim(FName Key, const FTransform* WalkPlan)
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
 Claimed.Add(Key);
 ShowTownPart(Part, bShow);
 return Part;
}

void FS47TownLevel::SetArea(const FString& Area, bool bVisible)
{
 if (bShow == bVisible) return;
 bShow = bVisible;
 for (FName Key : Claimed) ShowTownPart(Parts.FindChecked(Key).Get(), bShow);
 UE_LOG(LogTemp, Display, TEXT("S47 Town: %d/%d bound, shown=%d area=%s"), Claimed.Num(), Parts.Num(), bShow, *Area);
}

void FS47TownLevel::Unload()
{
 if (Stream.IsValid()) Stream->SetIsRequestingUnloadAndRemoval(true);
 Stream.Reset();
 Parts.Reset();
 Claimed.Reset();
 bShow = false;
}
