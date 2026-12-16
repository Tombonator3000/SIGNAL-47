#include "S47WorldLayer.h"
#include "S47Atmos.h"
#include "S47CountyMap.h"
#include "S47OptionalMeshPart.h"
#include "S47Props.h"
#include "S47SaroHero.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if WITH_EDITOR
#include "CollisionQueryParams.h"
#include "StaticMeshCompiler.h"
#include "Editor.h"
#include "Selection.h"
#include "LevelEditorViewport.h"
#include "EditorModeManager.h"
#include "LevelUtils.h"
#include "Engine/TargetPoint.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Elements/Framework/EngineElementsLibrary.h"
#include "Elements/Framework/TypedElementSelectionSet.h"
#endif
#include "S47Web.h"
#include "S47TownLevel.h"
#include "Components/DecalComponent.h"
#include "Engine/DecalActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"

namespace
{
 // Only streams explicitly retired by Web qualify. No name-based ownership inference.
 TArray<TWeakObjectPtr<ULevelStreamingDynamic>> RetiredWebStreams;
 TSet<TWeakObjectPtr<ULocalLightComponent>> ReturnedOutpostLights;
}

void FS47WorldLayer::Retire(ULevelStreamingDynamic* Stream)
{
 if (!IsValid(Stream)) return;
 RetiredWebStreams.AddUnique(Stream);
 Stream->SetIsRequestingUnloadAndRemoval(true);
}

void FS47WorldLayer::FlushRetired(UWorld* World)
{
 if (!IsValid(World)) return;
 bool bPending = false;
 for (const auto& Weak : RetiredWebStreams)
  if (auto* S = Weak.Get(); S && S->GetWorld() == World && S->GetIsRequestingUnloadAndRemoval()
      && World->GetStreamingLevels().Contains(S)) { bPending = true; break; }
 if (bPending) World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
 RetiredWebStreams.RemoveAll([World](const auto& Weak)
 {
  auto* S = Weak.Get();
  return !S || (S->GetWorld() == World && !World->GetStreamingLevels().Contains(S));
 });
}

ULevel* FS47WorldLayer::Get() const
{
 ULevel* Level = Bound.Get();
 return Level && Level->bIsVisible ? Level : nullptr;
}

// The baked actor remains the owner. AdoptNode supplies the original Web parent and
// visibility chain, without replacing editor materials or attaching to a runtime actor.
UStaticMeshComponent* FS47WorldLayer::BindSaroPart(AS47Web* Web, FName Tag, int32 Parent, const TCHAR* Name, int32& Node, const UStaticMesh* Expected, const FTransform* RequiredTransform)
{
 ULevel* Level = Get();
 if (!Level || !IsValid(Web) || Level->GetWorld() != Web->GetWorld()) return nullptr;
 AActor* Found = nullptr;
 for (AActor* A : Level->Actors)
  if (IsValid(A) && A->ActorHasTag(Tag))
  {
   if (Found) { UE_LOG(LogTemp, Error, TEXT("S47: duplicate SARO part %s"), *Tag.ToString()); return nullptr; }
   Found = A;
  }
 const bool bStorage = Tag.ToString().StartsWith(TEXT("S47SaroPart.records."));
 const bool bRestroom = Tag.ToString().StartsWith(TEXT("S47SaroPart.toilet."));
 const bool bShell = Tag == TEXT("S47SaroPart.lived.LivedSaroShell");
 const bool bExterior = Tag == TEXT("S47SaroPart.lived.LivedSaroExterior");
 const bool bWall = bShell || bExterior;
 const bool bControl = Tag.ToString().StartsWith(TEXT("S47SaroPart.control."));
 const bool bDetail = Tag == TEXT("S47SaroPart.entryDetail.serviceStopLine") || Tag == TEXT("S47SaroPart.entryDetail.receptionPlaqueBoard");
 const bool bEntry = bDetail || Tag.ToString().StartsWith(TEXT("S47SaroPart.arrival."));
 if (!Found && (bStorage || bControl || bEntry || bWall)) return nullptr; // Older maps lack these actors.
 if (!Found) { UE_LOG(LogTemp, Warning, TEXT("S47: missing %s, using runtime mesh"), *Tag.ToString()); return nullptr; }
 int32 Keys = 0;
 for (FName Key : Found->Tags) if (Key.ToString().StartsWith(TEXT("S47SaroPart."))) ++Keys;
 auto* C = Cast<UStaticMeshComponent>(Found->GetRootComponent());
 if (bControl || bWall)
 {
  // Optional placements have a transient child under a persistent scene root.
  // Check the body directly: the disabled actor masks its collision mode.
  auto* Part = Cast<AS47OptionalMeshPart>(Found);
  UStaticMesh* Model = Part ? Part->Mesh.Get() : nullptr;
#if WITH_EDITOR
  // As for MidnightDressing, finish only this optional editor mesh before reading its bounds.
  if (IsValid(Model) && Model->IsCompiling())
  {
   TArray<UStaticMesh*> Pending = { Model };
   FStaticMeshCompilingManager::Get().FinishCompilation(Pending);
  }
#endif
  C = IsValid(Part) ? Part->StaticMeshComponent.Get() : nullptr;
  if (!IsValid(Part) || !IsValid(Model) || Model->IsCompiling() || Found->IsEditorOnly() || !Found->IsHidden() || Found->GetActorEnableCollision()
      || Part->bBlockVisibility || !Found->GetRootComponent() || Part->Mesh.Get() != Model
      || !IsValid(C) || C->GetStaticMesh() != Model || C->GetComponentScale().GetMin() <= 0.
      || C->GetAttachParent() != Found->GetRootComponent() || !C->GetVisibleFlag()
      || !C->GetRelativeTransform().Equals(FTransform::Identity, .0001) || bool(C->CastShadow) != Part->bCastShadow
      || C->Mobility != EComponentMobility::Movable || C->GetGenerateOverlapEvents() || C->CanEverAffectNavigation()
      || C->BodyInstance.GetCollisionEnabled(false) != ECollisionEnabled::NoCollision
      || C->GetCollisionResponseToChannels() != FCollisionResponseContainer(ECR_Ignore))
  {
   UE_LOG(LogTemp, Warning, TEXT("S47 SARO control: incompatible %s, keeping runtime geometry"), *Tag.ToString());
   return nullptr;
  }
  // Passive trim has no walk plan or use target. Check its local shape independently
  // of the authored actor pose. The append pass checks parity against the snapshot.
  const FBox Box = Model->GetBoundingBox();
  const FVector Size = Box.GetSize();
  const double Width = FMath::Max(Size.X, Size.Y), Depth = FMath::Min(Size.X, Size.Y);
  const bool bFloor = Tag == TEXT("S47SaroPart.control.LivedControlFloor");
  const bool bRack = Tag == TEXT("S47SaroPart.control.Saro1986_RX3Detail");
  const bool bTrim = Tag == TEXT("S47SaroPart.control.Saro1986_ConsoleTrim");
  // The floor is broad (12 x 9 m); the console is a strip (6.91 x .91 m).
  // Split their low profiles at 2:1 so a raised floor cannot double as trim.
  if (!Box.IsValid || Model->GetNumLODs() < 1 || Model->GetNumTriangles(0) <= 0 || C->GetNumMaterials() < 1
      || Size.ContainsNaN() || Depth <= 0. || Size.Z < 0.
      // The shell frames real doors. Retain the model and door registration, not a bounds approximation.
      || !((bWall && Model == Expected && RequiredTransform && RequiredTransform->Equals(FTransform::Identity, .0001)
                  && C->GetNumMaterials() == (bExterior ? 9 : 8) && Found->Tags.Num() == 1)
           || (bFloor && Size.Z < Depth && Width <= 2. * Depth) || (bRack && Size.Z > Width)
           || (bTrim && Size.Z > 0. && Width > Size.Z && Width > 2. * Depth)))
  {
   UE_LOG(LogTemp, Warning, TEXT("S47 SARO control: invalid geometry for %s: %s"), *Tag.ToString(), *Model->GetPathName());
   return nullptr;
  }
  // RefreshPart can leave the native finish visible when a soft override fails to load.
  for (int32 Slot = 0; Slot < Part->Materials.Num(); ++Slot)
  {
   const auto& Override = Part->Materials[Slot];
   if (!Override.IsNull() && (Slot >= C->GetNumMaterials() || !Override.IsValid() || Override.Get() != C->GetMaterial(Slot)))
   {
    UE_LOG(LogTemp, Warning, TEXT("S47 SARO control: invalid override on %s slot %d: %s"),
     *Tag.ToString(), Slot, *Part->GetPlacementMaterialPath(Slot));
    return nullptr;
   }
  }
  for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
   if (!IsValid(C->GetMaterial(Slot)))
   {
    UE_LOG(LogTemp, Warning, TEXT("S47 SARO control: missing material on %s slot %d"), *Tag.ToString(), Slot);
    return nullptr;
   }
 }
 if (bEntry)
 {
  TInlineComponentArray<UPrimitiveComponent*> Primitives(Found);
  // A sign can be repositioned. The round rails must still cover the original collision.
  bool bReady = Expected && IsValid(C) && C->GetStaticMesh() == Expected && Found->IsHidden()
      && !C->GetAttachParent() && C->GetAttachChildren().IsEmpty()
      && !C->CanEverAffectNavigation() && !C->GetGenerateOverlapEvents()
      && Primitives.Num() == 1 && Primitives[0] == C
      && !Found->IsEditorOnly() && C->GetVisibleFlag() && C->Mobility == EComponentMobility::Movable
      && C->GetComponentScale().GetMin() > 0. && C->BodyInstance.GetCollisionEnabled(false) == ECollisionEnabled::NoCollision
      && C->GetCollisionResponseToChannels() == FCollisionResponseContainer(ECR_Ignore)
      && (bDetail || RequiredTransform || C->Bounds.BoxExtent.X < 30.) && C->GetNumMaterials() > 0;
  // A missing override would silently display the engine cube's default material.
  if (bDetail && bReady)
  {
   bReady = Found->GetClass() == AStaticMeshActor::StaticClass() && C->GetNumMaterials() == 1
       && C->OverrideMaterials.Num() == 1 && C->OverrideMaterials[0].Get() == C->GetMaterial(0);
#if WITH_EDITORONLY_DATA
   bReady &= !C->IsEditorOnly();
#endif
  }
  for (int32 Slot = 0; bReady && Slot < C->GetNumMaterials(); ++Slot) bReady = IsValid(C->GetMaterial(Slot));
  if (!bReady)
  {
   UE_LOG(LogTemp, Error, TEXT("S47: invalid entry %s, keeping runtime geometry"), *Tag.ToString());
   return nullptr;
  }
 }
 // The six original surfaces share the origin. Archive pieces are individually placed
 // in the editor and their atlas labels follow the live transform in RecordsRoom.
 if (Keys != 1 || Found->GetLevel() != Level || !IsValid(C) || C->GetOwner() != Found || !C->IsRegistered()
     || !C->GetStaticMesh() || (Expected && C->GetStaticMesh() != Expected) || (!bControl && !bWall && !bEntry && !Found->GetActorEnableCollision())
     || C->GetCollisionEnabled() != ECollisionEnabled::NoCollision || C->bHiddenInGame
     || C->GetComponentTransform().ContainsNaN()
     || (RequiredTransform && !C->GetComponentTransform().Equals(*RequiredTransform, bStorage ? .001 : .0001))
     || (!RequiredTransform && !bStorage && !bControl && !bEntry)
     || (bRestroom && (C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) != ECR_Ignore
                       || C->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Ignore))
     || (bStorage && (!C->GetComponentScale().IsUniform(.0001) || C->GetComponentScale().GetMin() <= 0.
                     || C->GetGenerateOverlapEvents() || C->CanEverAffectNavigation()
                     || C->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Ignore)))
 {
  UE_LOG(LogTemp, Error, TEXT("S47: invalid SARO part %s, keeping runtime geometry"), *Tag.ToString());
  return nullptr;
 }
 const bool bVisible = C->GetVisibleFlag();
 int32 Index = Web->NodeOf(C);
 if (Index == INDEX_NONE) Index = Web->AdoptNode(C, Parent, Name);
 const FS47WebNode* N = Index >= 0 ? Web->Node(Index) : nullptr;
 if (!N || N->Parent != Parent || N->Name != Name || N->Comp.Get() != C)
 {
  UE_LOG(LogTemp, Error, TEXT("S47: conflicting Web node for %s"), *Tag.ToString());
  return nullptr;
 }
 Node = Index;
 if (bEntry) Mask(Found, false, true);
 else Mask(Found, false);
 if (FMask* Saved = Masks.Find(Found); Saved && !Saved->SaroRoot.IsValid())
 {
  Saved->SaroRoot = C;
  Saved->bWasVisible = bVisible;
 }
 if (bControl)
  UE_LOG(LogTemp, Display, TEXT("S47 SARO control bound %s node=%d parent=%d shadow=%d slots=%d mesh=%s identity=%d x=%.3f slot0=%s"),
   *Tag.ToString(), Index, Parent, int32(C->CastShadow), C->GetNumMaterials(), *C->GetStaticMesh()->GetPathName(),
   int32(C->GetComponentTransform().Equals(FTransform::Identity, .0001)), C->GetComponentLocation().X, *C->GetMaterial(0)->GetPathName());
 return C;
}

bool FS47WorldLayer::EnableRestroomLook(UStaticMeshComponent* Part)
{
 AActor* Owner = IsValid(Part) ? Part->GetOwner() : nullptr;
 if (!IsValid(Owner) || !Get() || Owner->GetLevel() != Get() || Owner->GetRootComponent() != Part
     || Part->GetCollisionEnabled() != ECollisionEnabled::NoCollision
     || Part->GetCollisionResponseToChannel(ECC_GameTraceChannel1) != ECR_Ignore) return false;
 if (Borrows(Owner))
 {
  FMask* Saved = Masks.Find(Owner);
  if (!Saved || (Saved->SaroRoot.IsValid() && Saved->SaroRoot.Get() != Part)) return false;
  if (!Saved->SaroRoot.IsValid())
  {
   Saved->SaroRoot = Part;
   Saved->bWasVisible = Part->GetVisibleFlag();
  }
  Saved->bRestroomLook = true;
 }
 Part->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
 Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 return true;
}

UStaticMeshComponent* FS47WorldLayer::ClaimWingPart(AS47Web* Web, FName Tag, const UStaticMesh* Expected, EWingPart Kind)
{
 ULevel* Level = Get();
 if (!Level || !IsValid(Web) || Level->GetWorld() != Web->GetWorld() || !Expected ||
     !Tag.ToString().StartsWith(TEXT("S47SaroPart.eastwing."))) return nullptr;
 AActor* Found = nullptr;
 int32 Matches = 0;
 for (AActor* A : Level->Actors)
 {
  if (!IsValid(A) || !A->ActorHasTag(Tag)) continue;
  if (Found) Mask(Found, true, false);
  Found = A;
  ++Matches;
 }
 if (!Found) return nullptr; // Pre-migration map.
 auto* C = Cast<UStaticMeshComponent>(Found->GetRootComponent());
 int32 Keys = 0;
 for (FName Key : Found->Tags) if (Key.ToString().StartsWith(TEXT("S47SaroPart."))) ++Keys;
 const bool bNative = Kind != EWingPart::Prop;
 const auto Collision = Kind == EWingPart::Structure ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision;
 // StaticMeshActor defaults differ from a bare Web component. A shell has to fit the
 // physical doors, the walker rectangles and the independently placed wall decals.
 const auto* Defaults = GetDefault<UStaticMeshComponent>();
 if (Matches != 1 || Keys != 1 || Found->GetLevel() != Level || !IsValid(C) || C->GetOwner() != Found || !C->IsRegistered()
     || C->GetStaticMesh() != Expected || C->Mobility != EComponentMobility::Movable
     || C->BodyInstance.GetCollisionEnabled(false) != Collision
     || C->GetGenerateOverlapEvents() != (bNative && Defaults->GetGenerateOverlapEvents())
     || C->CanEverAffectNavigation() != (bNative && Defaults->CanEverAffectNavigation())
     || C->bHiddenInGame || !C->GetVisibleFlag()
     || C->GetComponentTransform().ContainsNaN() || C->GetComponentScale().GetMin() <= 0.
     || (bNative && (!Found->IsHidden() || Found->GetActorEnableCollision() || C->GetAttachParent()
                     || !C->GetAttachChildren().IsEmpty() || !C->GetComponentTransform().Equals(FTransform::Identity, .0001)
                     || C->GetCollisionObjectType() != ECC_WorldDynamic
                     || !(C->GetCollisionResponseToChannels() == FCollisionResponseContainer(ECR_Block)))))
 {
  Mask(Found, true, false);
  UE_LOG(LogTemp, Error, TEXT("S47: invalid or duplicate %s, using runtime wing part"), *Tag.ToString());
  return nullptr;
 }
 // The wing controls component visibility. Its original visible flag belongs to the borrowed level.
 const bool bVisible = C->GetVisibleFlag();
 C->SetVisibility(Web->Area() == TEXT("saro"), false);
 // A native actor stays inert until BuildDetailed accepts all eight meshes and SignArt.
 // As before, area changes affect visibility only. Unload returns both actor flags.
 if (bNative) Mask(Found, false, true);
 else Mask(Found, false);
 if (FMask* Saved = Masks.Find(Found); Saved && !Saved->SaroRoot.IsValid())
 {
  Saved->SaroRoot = C;
  Saved->bWasVisible = bVisible;
 }
 return C;
}

UStaticMeshComponent* FS47WorldLayer::ClaimOfficePart(AS47Web* Web, const FString& Id, EOfficeGroup Group)
{
 const bool bDesk = Group == EOfficeGroup::Desk, bStation = Group == EOfficeGroup::Station;
 const FName Key(*((bStation ? TEXT("S47SaroPart.station.") : bDesk ? TEXT("S47SaroPart.desk.") : TEXT("S47SaroPart.dale.")) + Id));
 const auto& Actors = bStation ? StationActors : bDesk ? DeskActors : DaleActors;
 auto* Part = Cast<AS47OptionalMeshPart>(Actors.FindRef(Key).Get());
 if (!Part || !IsValid(Web) || !Get() || Part->GetLevel() != Get() || Web->GetWorld() != Part->GetWorld()) return nullptr;
 auto* C = Part->StaticMeshComponent.Get();
 if (!IsValid(C)) return nullptr; // The editor's optional mesh may be absent on this machine.
 FCollisionResponseContainer Channels(ECR_Ignore);
 Channels.SetResponse(ECC_Visibility, ECR_Block);
 if (!Part->IsHidden() || Part->GetActorEnableCollision() || !Part->bBlockVisibility
     || !C->IsRegistered() || C->GetOwner() != Part || !Part->GetRootComponent() || C->GetAttachParent() != Part->GetRootComponent()
     || !C->GetRelativeTransform().Equals(FTransform::Identity, .0001) || C->GetComponentTransform().ContainsNaN()
     || C->GetComponentScale().GetMin() <= 0. || !C->GetStaticMesh() || C->GetStaticMesh() != Part->Mesh.Get()
     || C->GetCollisionObjectType() != ECC_WorldDynamic || C->Mobility != EComponentMobility::Movable || C->bHiddenInGame || !C->GetVisibleFlag()
     || C->BodyInstance.GetCollisionEnabled(false) != ECollisionEnabled::QueryOnly || C->GetCollisionResponseToChannels() != Channels
     || Web->NodeOf(C) != INDEX_NONE)
 {
  UE_LOG(LogTemp, Error, TEXT("S47 SARO: incompatible %s, using runtime office prop"), *Key.ToString());
  return nullptr;
 }
 if (bStation)
 {
  if (!Part->ActorHasTag(Key) || !C->GetNumMaterials()) return nullptr;
  for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
   if (!IsValid(C->GetMaterial(Slot))) return nullptr;
  for (int32 Slot = 0; Slot < Part->Materials.Num(); ++Slot)
  {
   const auto& Override = Part->Materials[Slot];
   if (!Override.IsNull() && (Slot >= C->GetNumMaterials() || Override.Get() != C->GetMaterial(Slot)))
   {
    UE_LOG(LogTemp, Warning, TEXT("S47 SARO: unavailable %s material %d, using runtime prop"), *Key.ToString(), Slot);
    return nullptr;
   }
  }
 }
 // AdoptNode will supply the room or annex visibility chain. No collision, material or transform writes on the component.
 Mask(Part, false, true);
 if (FMask* Saved = Masks.Find(Part))
 {
  Saved->SaroRoot = C;
  Saved->bWasVisible = C->GetVisibleFlag();
 }
 return C;
}

void FS47WorldLayer::AuditOfficeParts(const TCHAR* Phase, EOfficeGroup Group) const
{
 const bool bDesk = Group == EOfficeGroup::Desk, bStation = Group == EOfficeGroup::Station;
 if (!FParse::Param(FCommandLine::Get(), bStation ? TEXT("S47StationPropsAudit") : bDesk ? TEXT("S47DeskAudit") : TEXT("S47DaleAudit"))) return;
 const auto& Actors = bStation ? StationActors : bDesk ? DeskActors : DaleActors;
 int32 Active = 0, Dormant = 0, Visible = 0, Registered = 0, Ready = 0;
 for (const auto& Pair : Actors)
 {
  const auto* A = Cast<AS47OptionalMeshPart>(Pair.Value.Get());
  if (!A) continue;
  const auto* C = A->StaticMeshComponent.Get();
  if (A->IsHidden() && !A->GetActorEnableCollision()) ++Dormant;
  if (IsValid(C) && C->IsRegistered() && !A->IsHidden() && A->GetActorEnableCollision()
      && C->GetCollisionEnabled() == ECollisionEnabled::QueryOnly) ++Active;
  // EndPlay may run after the sublevel unregistered its components. Report the
  // visibility flag we return separately from availability in a live world.
  if (IsValid(C))
  {
   const bool bVisible = C->GetVisibleFlag() && !C->bHiddenInGame;
   if (bVisible) ++Visible;
   if (C->IsRegistered()) ++Registered;
   if (C->IsRegistered() && bVisible) ++Ready;
  }
 }
 UE_LOG(LogTemp, Display, TEXT("S47 %s %s indexed=%d active=%d dormant=%d componentVisible=%d registered=%d ready=%d"),
  bStation ? TEXT("StationProps") : bDesk ? TEXT("Desk") : TEXT("Dale"), Phase, Actors.Num(), Active, Dormant, Visible, Registered, Ready);
}

void FS47WorldLayer::IndexSaroParts(ULevel* Level)
{
 for (AActor* A : Level->Actors)
 {
  if (!IsValid(A)) continue;
  // Dormant even if arrival validation stops early or a duplicated key needs a runtime fallback.
  for (FName Tag : A->Tags) if (Tag.ToString().StartsWith(TEXT("S47SaroPart.arrival."))) Mask(A, true, false);
  for (FName Tag : A->Tags) if (Tag.ToString().StartsWith(TEXT("S47SaroPart.entryDetail."))) Mask(A, true, false);
  if (A->ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroShell")) || A->ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroExterior"))) Mask(A, true, false);
  // The independent Lived and RX3 flags may leave the passive parts unclaimed.
  for (FName Tag : A->Tags) if (Tag.ToString().StartsWith(TEXT("S47SaroPart.control."))) Mask(A, true, false);
  // No model is active until its exact manifest row is accepted (including -S47PropsOff).
  int32 PartKeys = 0;
  for (FName Tag : A->Tags) if (Tag.ToString().StartsWith(TEXT("S47SaroPart."))) ++PartKeys;
  for (FName Tag : A->Tags)
  {
   const FString Name = Tag.ToString();
   const bool bDesk = Name.StartsWith(TEXT("S47SaroPart.desk."));
   const bool bStation = Name.StartsWith(TEXT("S47SaroPart.station."));
   if (!bStation && !bDesk && !Name.StartsWith(TEXT("S47SaroPart.dale."))) continue;
   auto& Actors = bStation ? StationActors : bDesk ? DeskActors : DaleActors;
   Mask(A, true, false);
   const bool bUnknownStation = bStation && Tag != TEXT("S47SaroPart.station.cbMic") && Tag != TEXT("S47SaroPart.station.recordsPhone");
   if (bUnknownStation || PartKeys != 1 || !A->IsA<AS47OptionalMeshPart>() || Actors.Contains(Tag))
   {
    Actors.FindOrAdd(Tag).Reset();
    UE_LOG(LogTemp, Error, TEXT("S47 SARO: invalid or duplicate office key %s"), *Tag.ToString());
   }
   else Actors.Add(Tag, A);
  }
  TArray<FName, TInlineAllocator<1>> Keys;
  for (FName Tag : A->Tags)
   if (Tag.ToString().StartsWith(TEXT("S47SaroDecal."))) Keys.Add(Tag);
  for (FName Key : Keys)
  {
   // Reject the entire collision, including an earlier entry for the same key.
   if (Keys.Num() != 1 || DecalActors.Contains(Key))
   {
    DecalActors.FindOrAdd(Key).Reset();
    UE_LOG(LogTemp, Error, TEXT("S47 SARO: duplicate or ambiguous decal %s"), *Key.ToString());
   }
   else DecalActors.Add(Key, A);
  }
 }
}

UDecalComponent* FS47WorldLayer::ClaimDecal(FName Key, UMaterialInterface* Parent, UMaterialInstanceDynamic*& OutMID,
   UMaterialInstanceDynamic* Shared)
{
 OutMID = nullptr;
 if (Shared && (!IsValid(Shared) || Shared->Parent.Get() != Parent)) return nullptr;
 ULevel* Level = Get();
 AActor* A = DecalActors.FindRef(Key).Get();
 if (!Level || !A || !IsValid(Parent)) return nullptr;
 auto* D = Cast<UDecalComponent>(A->GetRootComponent());
 if (!IsValid(D) || D->GetOwner() != A || A->GetLevel() != Level || !A->ActorHasTag(Key)
     || A->GetClass() != ADecalActor::StaticClass() || !D->IsRegistered()) return nullptr;
 if (FDecalLease* Existing = DecalLeases.Find(D))
 {
  auto* Mid = Existing->Applied.Get();
  if (!Mid || Existing->Key != Key || Existing->Owner.Get() != A || Existing->Before.Get() != Parent
      || D->GetDecalMaterial() != Mid) return nullptr;
  // Hero dress rebuilds its two shared drivers on re-entry or a shape change.
  // Only replace our own previous binding, never an intervening material edit.
  if (Shared && Shared != Mid)
  {
   if (Mid->GetOuter() != Shared->GetOuter()) return nullptr;
   D->SetDecalMaterial(Shared);
   if (D->GetDecalMaterial() != Shared) return nullptr;
   Existing->Applied = Mid = Shared;
  }
  OutMID = Mid;
  return D;
 }
 // Parent is the same loaded asset passed by EastWing or SaroInside. Never reuse
 // a material instance belonging to a different Web or an editor override.
 if (!A->IsHidden() || D->Mobility != EComponentMobility::Movable || !D->GetVisibleFlag() || D->bHiddenInGame
     || D->GetDecalMaterial() != Parent || Parent->IsA<UMaterialInstanceDynamic>()
     || D->GetComponentTransform().ContainsNaN() || D->DecalSize.ContainsNaN() || D->DecalSize.GetMin() <= 0.)
 {
  UE_LOG(LogTemp, Error, TEXT("S47 SARO: incompatible decal %s"), *Key.ToString());
  return nullptr;
 }
 auto* Mid = Shared ? Shared : UMaterialInstanceDynamic::Create(Parent, D);
 if (!Mid || Mid->Parent.Get() != Parent) return nullptr;
 D->SetDecalMaterial(Mid);
 if (D->GetDecalMaterial() != Mid) return nullptr;
 // Mid is held by the component and keeps its parent alive through GC.
 DecalLeases.Add(TWeakObjectPtr<UDecalComponent>(D), FDecalLease{Key, A, Parent, Mid, FFlag{}});
 Mask(A, false);
 OutMID = Mid;
 return D;
}

bool FS47WorldLayer::SetDecalVisible(UDecalComponent* Decal, bool bVisible)
{
 if (!IsValid(Decal)) return false;
 auto* Lease = DecalLeases.Find(Decal);
 if (!Lease) return false;
 AActor* A = Lease->Owner.Get();
 if (A && Bound.IsValid() && A->GetLevel() == Bound.Get() && A->GetRootComponent() == Decal
     && Decal->GetOwner() == A && A->ActorHasTag(Lease->Key) && Lease->Applied.IsValid()
     && Decal->GetDecalMaterial() == Lease->Applied.Get() && Decal->GetVisibleFlag() != bVisible)
 {
  Lease->Visible.Write(Decal->GetVisibleFlag(), bVisible);
  Decal->SetVisibility(bVisible, false);
 }
 return true;
}

void FS47WorldLayer::AuditDecals(FName Area, bool bInside)
{
 int32 Wing = 0, Wear = 0, Valid = 0, ArrivalCount = 0, ArrivalValid = 0, ArrivalVisible = 0;
 for (const auto& Pair : DecalLeases)
 {
  auto* D = Pair.Key.Get();
  auto* Owner = Pair.Value.Owner.Get();
  if (!D || !Owner || !D->IsRegistered() || !Bound.IsValid() || Owner->GetLevel() != Bound.Get()
      || D->GetOwner() != Owner || !Pair.Value.Applied.IsValid() || D->GetDecalMaterial() != Pair.Value.Applied.Get()) continue;
  const bool bArrival = Pair.Value.Key.ToString().StartsWith(TEXT("S47SaroDecal.Arrival"));
  if (bArrival) ++ArrivalValid;
  else ++Valid;
  if (Owner->IsHidden() || !D->IsVisible() || D->bHiddenInGame) continue;
  if (bArrival) ++ArrivalVisible;
  else if (Pair.Value.Key.ToString().StartsWith(TEXT("S47SaroDecal.EastWingGrime_"))) ++Wing;
  else ++Wear;
 }
 int32 UnclaimedVisible = 0;
 for (const auto& Entry : DecalActors)
 {
  if (Entry.Key.ToString().StartsWith(TEXT("S47SaroDecal.Arrival"))) ++ArrivalCount;
  AActor* A = Entry.Value.Get();
  if (!A || A->IsHidden()) continue;
  auto* D = Cast<UDecalComponent>(A->GetRootComponent());
  if (D && D->IsRegistered() && D->IsVisible() && !D->bHiddenInGame && !DecalLeases.Contains(D)) ++UnclaimedVisible;
 }
 const FString Line = FString::Printf(TEXT("area=%s inside=%d valid=%d/%d wing=%d wear=%d unclaimed_visible=%d arrival_valid=%d/%d arrival_visible=%d"),
   *Area.ToString(), int32(bInside), Valid, DecalActors.Num() - ArrivalCount, Wing, Wear, UnclaimedVisible,
   ArrivalValid, ArrivalCount, ArrivalVisible);
 if (LastDecalAudit == Line) return;
 LastDecalAudit = Line;
 UE_LOG(LogTemp, Display, TEXT("S47 SARO decal visibility %s"), *Line);
}

void FS47WorldLayer::ReturnSaroDecals()
{
 int32 Restored = 0;
 for (const auto& Pair : DecalLeases)
 {
  auto* D = Pair.Key.Get();
  const auto& Lease = Pair.Value;
  AActor* A = Lease.Owner.Get();
  if (!D || !A || !Bound.IsValid() || A->GetLevel() != Bound.Get() || A->GetRootComponent() != D
      || D->GetOwner() != A || !A->ActorHasTag(Lease.Key) || !Lease.Before.IsValid()
      || !Lease.Applied.IsValid() || D->GetDecalMaterial() != Lease.Applied.Get()) continue;
  if (Lease.Visible.ShouldRestore(D->GetVisibleFlag())) D->SetVisibility(Lease.Visible.bBefore, false);
  D->SetDecalMaterial(Lease.Before.Get());
  // Borrowed actors are restored by Masks. Hide private actors until their stream is gone.
  if (Owned.IsValid()) A->SetActorHiddenInGame(true);
  ++Restored;
 }
 if (!DecalActors.IsEmpty())
  UE_LOG(LogTemp, Display, TEXT("S47 SARO: returned %d decals, %d claimed, %d indexed"), Restored, DecalLeases.Num(), DecalActors.Num());
 DecalLeases.Reset();
 DecalActors.Reset();
}

void FS47WorldLayer::Mask(AActor* Actor, bool bHidden, TOptional<bool> Collision)
{
 if (!IsValid(Actor) || !Bound.IsValid() || Actor->GetLevel() != Bound.Get()) return;
 if (!Owned.IsValid())
 {
  FMask& State = Masks.FindOrAdd(TWeakObjectPtr<AActor>(Actor));
  State.Hidden.Write(Actor->IsHidden(), bHidden);
  if (Collision.IsSet()) State.Collision.Write(Actor->GetActorEnableCollision(), Collision.GetValue());
 }
 Actor->SetActorHiddenInGame(bHidden);
 if (Collision.IsSet()) Actor->SetActorEnableCollision(Collision.GetValue());
}

bool FS47WorldLayer::Borrows(const AActor* Actor) const
{
 return !Owned.IsValid() && Bound.IsValid() && IsValid(Actor) && Actor->GetLevel() == Bound.Get();
}

bool FS47WorldLayer::IsReturnedOutpostLight(const TWeakObjectPtr<ULocalLightComponent>& Light)
{
 return !ReturnedOutpostLights.IsEmpty() && ReturnedOutpostLights.Contains(Light);
}

// Snapshot the identity copy before any Farm, Motel or Station driver sees it.
// A projected copy is owned by Web and disappears with its stream.
void FS47WorldLayer::SaveOutpostLights(ULevel* Level)
{
 static const FName Roles[] = {
  TEXT("S47Light.farm.barn"), TEXT("S47Light.farm.exterior"), TEXT("S47Light.motel.neon"),
  TEXT("S47Light.motel.window"), TEXT("S47Light.motel.porch"),
  TEXT("S47Light.station01.exterior"), TEXT("S47Light.station01.hut") };
 for (auto It = ReturnedOutpostLights.CreateIterator(); It; ++It)
  if (!It->IsValid()) It.RemoveCurrent();
 for (AActor* A : Level->Actors)
 {
  if (!Borrows(A)) continue;
  auto* C = Cast<ULocalLightComponent>(A->GetRootComponent());
  if (!IsValid(C) || C->GetOwner() != A) continue;
  FName Role = NAME_None;
  for (FName Tag : Roles)
   if (A->ActorHasTag(Tag) || C->ComponentHasTag(Tag)) { Role = Tag; break; }
  if (Role.IsNone()) continue;
  const TWeakObjectPtr<AActor> Owner(A);
  const TWeakObjectPtr<ULocalLightComponent> Weak(C);
  ReturnedOutpostLights.Remove(Weak);
  const EComponentMobility::Type Mobility = C->Mobility;
  const FTransform Pose = C->GetRelativeTransform();
  const auto Units = C->IntensityUnits;
  const FColor Color = C->LightColor;
  const bool Visible = C->GetVisibleFlag(), Shadows = C->CastShadows, VolShadow = C->bCastVolumetricShadow;
  const float Power = C->Intensity, Radius = C->AttenuationRadius, Specular = C->SpecularScale;
  const float Scatter = C->VolumetricScatteringIntensity, Indirect = C->IndirectLightingIntensity;
  const float Bias = C->ShadowBias, Slope = C->ShadowSlopeBias;
  const bool WorldLength = C->ContactShadowLengthInWS;
  const float Length = C->ContactShadowLength, Casting = C->ContactShadowCastingIntensity;
  const auto* Point = Cast<UPointLightComponent>(C);
  const auto* Spot = Cast<USpotLightComponent>(C);
  const auto* Rect = Cast<URectLightComponent>(C);
  const float Source = Point ? Point->SourceRadius : 0, Soft = Point ? Point->SoftSourceRadius : 0;
  const float Inner = Spot ? Spot->InnerConeAngle : 0, Outer = Spot ? Spot->OuterConeAngle : 0;
  const float Width = Rect ? Rect->SourceWidth : 0, Height = Rect ? Rect->SourceHeight : 0;
  const float BarnAngle = Rect ? Rect->BarnDoorAngle : 0, BarnLength = Rect ? Rect->BarnDoorLength : 0;

  RestoreLights.Emplace([=](const FS47WorldLayer& Layer)
  {
   auto* L = Weak.Get();
   auto* Actor = Owner.Get();
   if (!L || !Layer.Borrows(Actor) || Actor->GetRootComponent() != L || L->GetOwner() != Actor
       || !(Actor->ActorHasTag(Role) || L->ComponentHasTag(Role))) return false;
   ReturnedOutpostLights.Add(Weak);
   S47PassCurve::ForgetTownLight(L);
   S47LampLift::ForgetTownLight(L);
   S47Atmos::ForgetTownLight(L);
   if (L->Mobility != EComponentMobility::Movable) L->SetMobility(EComponentMobility::Movable);
   if (!L->GetRelativeTransform().EqualsNoScale(Pose, 1.e-6)) L->SetRelativeLocationAndRotation(Pose.GetLocation(), Pose.GetRotation());
   L->SetIntensityUnits(Units);
   L->SetLightFColor(Color);
   L->SetAttenuationRadius(Radius);
   L->SetSpecularScale(Specular);
   L->SetCastShadows(Shadows);
   L->SetCastVolumetricShadow(VolShadow);
   L->SetVolumetricScatteringIntensity(Scatter);
   L->SetIndirectLightingIntensity(Indirect);
   L->SetShadowBias(Bias);
   L->SetShadowSlopeBias(Slope);
   L->ContactShadowLengthInWS = WorldLength;
   L->ContactShadowLength = Length;
   L->ContactShadowCastingIntensity = Casting;
   if (auto* P = Cast<UPointLightComponent>(L))
   {
    P->SetSourceRadius(Source);
    P->SetSoftSourceRadius(Soft);
   }
   if (auto* S = Cast<USpotLightComponent>(L))
   {
    S->SetInnerConeAngle(Inner);
    S->SetOuterConeAngle(Outer);
   }
   if (auto* R = Cast<URectLightComponent>(L))
   {
    R->SetSourceWidth(Width);
    R->SetSourceHeight(Height);
    R->SetBarnDoorAngle(BarnAngle);
    R->SetBarnDoorLength(BarnLength);
   }
   L->SetIntensity(Power);
   L->SetVisibility(Visible);
   if (L->Mobility != Mobility) L->SetMobility(Mobility);
   L->MarkRenderStateDirty();
   return true;
  });
 }
}

void FS47WorldLayer::Unload()
{
 for (auto& Restore : TrackReturns) Restore();
 TrackUsesLevel.Reset();
 TrackReturns.Reset();
 ReturnSaroDecals();
 if (!RestoreLights.IsEmpty())
 {
  int32 Restored = 0;
  for (auto& Restore : RestoreLights) if (Restore(*this)) ++Restored;
  UE_LOG(LogTemp, Display, TEXT("S47 Outposts: returned %d/%d borrowed lights"), Restored, RestoreLights.Num());
  RestoreLights.Reset();
 }
 // A borrowed map can outlive its Web. Restore scoped actors before returning stream flags.
 for (const auto& Pair : Masks)
 {
  AActor* A = Pair.Key.Get();
  if (!A || !Bound.IsValid() || A->GetLevel() != Bound.Get()) continue;
  const FMask& State = Pair.Value;
  const auto* Optional = Cast<AS47OptionalMeshPart>(A);
  if (auto* C = State.SaroRoot.Get(); C && C->GetOwner() == A && (A->GetRootComponent() == C
      || (Optional && Optional->StaticMeshComponent.Get() == C && C->GetAttachParent() == A->GetRootComponent())))
  {
   if (Optional && (A->ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroShell")) || A->ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroExterior"))))
   {
    FS47SaroHero::ReturnShellChannel(C);
    if (A->ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroExterior")))
    {
     if (FParse::Param(FCommandLine::Get(), TEXT("S47ExteriorAudit")))
      UE_LOG(LogTemp, Display, TEXT("S47 exterior release channel2=%d"), int32(C->LightingChannels.bChannel2));
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("S47ShellAudit")))
     UE_LOG(LogTemp, Display, TEXT("S47 shell release channel2=%d"), int32(C->LightingChannels.bChannel2));
   }
   if (C->GetVisibleFlag() != State.bWasVisible) C->SetVisibility(State.bWasVisible, false);
   // Look lends its use trace to the current Web. Return only the state
   // we installed on top of the verified NoCollision / Ignore defaults.
   if (State.bRestroomLook && C->BodyInstance.GetCollisionEnabled(false) == ECollisionEnabled::QueryOnly
       && C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Block)
   {
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
   }
  }
  if (State.Hidden.ShouldRestore(A->IsHidden())) A->SetActorHiddenInGame(State.Hidden.bBefore);
  if (State.Collision.ShouldRestore(A->GetActorEnableCollision())) A->SetActorEnableCollision(State.Collision.bBefore);
  if (State.SaroRoot.IsValid() && FParse::Param(FCommandLine::Get(), TEXT("S47EntryDetailAudit")))
   for (FName Tag : A->Tags)
    if (Tag.ToString().StartsWith(TEXT("S47SaroPart.entryDetail.")))
     UE_LOG(LogTemp, Display, TEXT("S47 EntryDetail returned key=%s hidden=%d actorCollision=%d visible=%d slot0=%s"),
      *Tag.ToString(), int32(A->IsHidden()), int32(A->GetActorEnableCollision()), int32(State.SaroRoot->GetVisibleFlag()),
      *GetPathNameSafe(State.SaroRoot->GetMaterial(0)));
  if (State.SaroRoot.IsValid() && FParse::Param(FCommandLine::Get(), TEXT("S47EntryAudit")))
   for (FName Tag : A->Tags)
   {
    FString Id = Tag.ToString();
    if (Id.RemoveFromStart(TEXT("S47SaroPart.arrival.")))
     UE_LOG(LogTemp, Display, TEXT("S47 Entry returned id=%s hidden=%d collision=%d visible=%d"),
      *Id, int32(A->IsHidden()), int32(A->GetActorEnableCollision()), int32(State.SaroRoot->GetVisibleFlag()));
   }
 }
 if (!DaleActors.IsEmpty() && !Owned.IsValid()) AuditOfficeParts(TEXT("returned"), EOfficeGroup::Dale);
 if (!DeskActors.IsEmpty() && !Owned.IsValid()) AuditOfficeParts(TEXT("returned"), EOfficeGroup::Desk);
 if (!StationActors.IsEmpty() && !Owned.IsValid()) AuditOfficeParts(TEXT("returned"), EOfficeGroup::Station);
 StationActors.Reset();
 DaleActors.Reset();
 DeskActors.Reset();
 Masks.Reset();
 Bound.Reset();
 if (auto* Area = BorrowedArea.Get(); Area && !Area->GetIsRequestingUnloadAndRemoval())
 {
  Area->SetShouldBeVisible(bWasVisible);
  Area->SetShouldBeLoaded(bWasLoaded);
 }
 BorrowedArea.Reset();
 if (ULevelStreamingDynamic* Stream = Owned.Get())
 {
  Stream->SetShouldBeVisible(false);
  Retire(Stream);
 }
 Owned.Reset();
}

namespace
{
 ULevelStreaming* FindCountyStream(const UWorld* World, const TCHAR* Package)
 {
  if (!S47CountyMap::IsCountyE(World) || !Package) return nullptr;
  ULevelStreaming* Found = nullptr;
  for (ULevelStreaming* Stream : World->GetStreamingLevels())
  {
   if (!IsValid(Stream)) continue;
   const FString Asset = UWorld::RemovePIEPrefix(Stream->GetWorldAssetPackageName());
   const FString Source = Stream->PackageNameToLoad.IsNone() ? Asset : UWorld::RemovePIEPrefix(Stream->PackageNameToLoad.ToString());
   if (Asset != Package && Source != Package) continue;
   // County layers are deliberately translated. Keep the authored rigid, Z-up frame.
   const FTransform& Frame = Stream->LevelTransform;
   ULevel* Level = Stream->GetLoadedLevel();
   if (Found || Asset != Package || Source != Package || Stream->GetWorld() != World
       || Stream->GetIsRequestingUnloadAndRemoval() || !Stream->ShouldBeAlwaysLoaded()
       || !Frame.IsValid() || !Frame.GetScale3D().Equals(FVector::OneVector, .0001)
       || !Frame.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector, .0001)
       || !IsValid(Level) || !Level->bIsVisible || Level->GetWorld() != World
       || UWorld::RemovePIEPrefix(Level->GetOutermost()->GetName()) != Package) return nullptr;
   Found = Stream;
  }
  return Found;
 }
}

bool S47CountyMap::IsCountyE(const UWorld* World)
{
 return IsValid(World) && UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) == CountyE;
}

bool S47CountyMap::IsFuelOrigin(const UWorld* World)
{
 if (!IsCountyE(World)) return true;
 FTransform FuelFrame;
 return FindLayerTransform(World, Fuel, FuelFrame) && FuelFrame.GetLocation().IsNearlyZero(5.0);
}

ULevel* S47CountyMap::FindLayer(const UWorld* World, const TCHAR* Package)
{
 ULevelStreaming* Stream = FindCountyStream(World, Package);
 return Stream ? Stream->GetLoadedLevel() : nullptr;
}

bool S47CountyMap::FindLayerTransform(const UWorld* World, const TCHAR* Package, FTransform& OutTransform)
{
 const ULevelStreaming* Stream = FindCountyStream(World, Package);
 if (!Stream)
 {
  OutTransform = FTransform::Identity;
  return false;
 }
 OutTransform = Stream->LevelTransform;
 OutTransform.SetTranslation(Stream->LevelTransform.GetLocation() - FVector(World->OriginLocation));
 return true;
}

bool S47CountyMap::RebaseOrigin(UWorld* World, AS47Web* Web, const TCHAR* Package, bool bSnapSubCm)
{
 if (!IsValid(World) || !World->IsGameWorld() || !IsCountyE(World) || World->IsVisibilityRequestPending()) return false;
 const ULevelStreaming* Stream = FindCountyStream(World, Package);
 if (!Stream) return false;
 const FTransform& Frame = Stream->LevelTransform;
 if (!Frame.GetRotation().Equals(FQuat::Identity, .0001)) return false;
 // Stream->LevelTransform stays in survey coordinates across SetNewWorldOrigin calls.
 const FVector Absolute = Frame.GetLocation();
 if (Absolute.GetAbsMax() > double(MAX_int32)) return false;
 const FIntVector Origin(FMath::RoundToInt(Absolute.X), FMath::RoundToInt(Absolute.Y), FMath::RoundToInt(Absolute.Z));
 if (!bSnapSubCm && !Absolute.Equals(FVector(Origin), .00001)) return false;
 const FIntVector OldOrigin = World->OriginLocation;
 if (!World->SetNewWorldOrigin(Origin)) return false;
 const FVector Remaining = Absolute - FVector(World->OriginLocation);
 if (!Remaining.IsNearlyZero(bSnapSubCm ? 1.0 : .00001)) return false;

 if (IsValid(Web))
 {
  Web->SetActorLocationAndRotation(FVector::ZeroVector, FQuat::Identity);
  for (AActor* Child : Web->Children)
  {
   if (!IsValid(Child) || Child->GetOwner() != Web) continue;
   if (Child->IsA<AExponentialHeightFog>()
       || (Child->GetClass() == AS47Props::StaticClass() && Child->ActorHasTag(TEXT("S47WebRuntimeProps"))))
   {
    Child->SetActorLocationAndRotation(FVector::ZeroVector, FQuat::Identity);
   }
  }
  S47Atmos::ResetStart();
  S47Atmos::ResetVolumes();
  if (Origin != OldOrigin)
  {
   AS47Props::RebaseCountyDoors(FVector(OldOrigin - Origin));
  }
  if (Web->CountyFuel)
  {
   const bool bFuelOrigin = FCString::Strcmp(Package, S47CountyMap::Fuel) == 0;
   Web->CountyFuel->SetCountyServiceVisible(!bFuelOrigin);
  }
 }

#if PLATFORM_LINUX
 // AP4 GB18: cooked Vulkan loses the original Nanite shell and rooms while
 // their lights and collision remain. Use their own fallback LODs, never
 // change the asset, the reference town or a replacement mesh in the editor.
 if (ULevel* RadioLevel = FindLayer(World, S47CountyMap::Radio))
 {
  int32 RadioFallbacks = 0;
  for (AActor* Actor : RadioLevel->Actors)
  {
   if (!IsValid(Actor)) continue;
   auto* Component = Cast<UStaticMeshComponent>(Actor->GetRootComponent());
   UStaticMesh* Mesh = Component ? Component->GetStaticMesh() : nullptr;
   if (!IsValid(Mesh) || !Mesh->HasValidNaniteData()) continue;
   const FString Name = Mesh->GetName();
   if (!Name.StartsWith(TEXT("SM_TR_Radio_")) ||
       !Actor->ActorHasTag(FName(*(TEXT("S47TownPart.radio.") + Name))) ||
       Mesh->GetOutermost()->GetName() != TEXT("/Game/TownRemodel/Radio/") + Name) continue;
   Component->SetForceDisableNanite(true);
   ++RadioFallbacks;
  }
  UE_LOG(LogTemp, Display, TEXT("S47 County AM1420: %d local fallback meshes"), RadioFallbacks);
 }
#endif

 // Only the survey height lookup needs the pre-rebase coordinates. Keep
 // material projection in the same world space as the active Landscape.
 const FName GroundOrigin(TEXT("CountySurveyOriginCm"));
 int32 GroundMeshes = 0;
 for (ULevel* Level : World->GetLevels())
 {
  if (!IsValid(Level)) continue;
  for (AActor* Actor : Level->Actors)
  {
   if (!IsValid(Actor)) continue;
   for (UActorComponent* Part : Actor->GetComponents())
   {
    auto* Mesh = Cast<UStaticMeshComponent>(Part);
    if (!Mesh || !Mesh->ComponentHasTag(TEXT("S47.County.GroundBlend"))) continue;
    const int32 Slot = Mesh->GetCustomPrimitiveDataIndexForVectorParameter(GroundOrigin);
    if (Slot == INDEX_NONE)
    {
     UE_LOG(LogTemp, Warning, TEXT("S47 GroundBlend missing origin parameter on %s"), *Mesh->GetPathName());
     continue;
    }
    Mesh->SetCustomPrimitiveDataVector3(Slot, FVector(Origin));
    ++GroundMeshes;
   }
  }
 }
 UE_LOG(LogTemp, Display, TEXT("S47 GroundBlend rebased %d components"), GroundMeshes);
 UE_LOG(LogTemp, Display, TEXT("S47 County: origin %s -> %s (%s)"), *OldOrigin.ToString(), *Origin.ToString(), Package);
 return true;
}

// E has two AlwaysLoaded Caliche_Town packages. Never resolve by short name,
// create a stream, change its visibility or take ownership.
ULevel* FS47WorldLayer::BorrowCountyTown(UWorld* World, bool bFuel)
{
 if (Bound.IsValid() || Owned.IsValid() || BorrowedArea.IsValid() || !S47CountyMap::IsCountyE(World)) return nullptr;
 Bound = S47CountyMap::FindLayer(World, bFuel ? S47CountyMap::Fuel : S47CountyMap::Radio);
 return Bound.Get();
}

ULevel* FS47WorldLayer::Load(UWorld* World, const TCHAR* MapName)
{
 return Bind(World, MapName, nullptr, true);
}

ULevelStreamingDynamic* FS47WorldLayer::LoadArea(UWorld* World, const TCHAR* MapName, const TCHAR* InstanceName, bool bStartVisible)
{
 if (!InstanceName || !Bind(World, MapName, InstanceName, bStartVisible)) return nullptr;
 return Owned.IsValid() ? Owned.Get() : BorrowedArea.Get();
}

ULevel* FS47WorldLayer::Bind(UWorld* World, const TCHAR* MapName, const TCHAR* InstanceName, bool bStartVisible)
{
 if (!IsValid(World) || !MapName || !*MapName || Bound.IsValid() || Owned.IsValid() || BorrowedArea.IsValid()) return nullptr;
 const bool bArea = InstanceName != nullptr;
 const bool bArt = FCString::Strcmp(MapName, TEXT("CalicheWorld_Art")) == 0;
 const bool bCounty = S47CountyMap::IsCountyE(World);
 const bool bSaro = FCString::Strcmp(MapName, TEXT("SARO_Observatory")) == 0;
 // The old town/outposts/terrain have no single corresponding source in County E.
 // Never dynamically load a legacy level into this world, even if a source is missing.
 if (bCounty && (bArea || (!bSaro && !bArt))) return nullptr;
 const FString Package = bCounty ? FString(bArt ? S47CountyMap::Art : S47CountyMap::Saro)
                                 : FString(TEXT("/Game/Signal47/Maps/")) + MapName;
 const FName Marker(*(FString(TEXT("S47Baked.")) + MapName));
 const auto Reject = [&](const TCHAR* Why) -> ULevel*
 {
  UE_LOG(LogTemp, Error, TEXT("S47 layer %s rejected: %s"), MapName, Why);
  Unload();
  return nullptr;
 };
 // Compare the full asset path, never just the short map name. PIE renames WorldAsset,
 // and a dynamic instance can refer to the same source through PackageNameToLoad.
 ULevel* Level = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) == Package ? World->PersistentLevel.Get() : nullptr;
 ULevelStreaming* Stream = nullptr;
 for (ULevelStreaming* Candidate : World->GetStreamingLevels())
 {
  if (!IsValid(Candidate)) continue;
  const FString Asset = UWorld::RemovePIEPrefix(Candidate->GetWorldAssetPackageName());
  const FString Source = Candidate->PackageNameToLoad.IsNone() ? Asset : UWorld::RemovePIEPrefix(Candidate->PackageNameToLoad.ToString());
  if (Asset != Package && Source != Package) continue;
  if (Level || Stream) return Reject(TEXT("duplicate persistent or streaming source"));
  if (Asset != Package || Source != Package
      || (!bCounty && !Candidate->LevelTransform.Equals(FTransform::Identity, .0001)) || Candidate->GetIsRequestingUnloadAndRemoval())
   return Reject(TEXT("conflicting instance, transform or streaming policy"));
  Stream = Candidate;
 }
 if (bArea && Level) return Reject(TEXT("area cannot be the persistent level"));
 if (Stream && bArea)
 {
  auto* Area = Cast<ULevelStreamingDynamic>(Stream);
  if (!Area || Area->ShouldBeAlwaysLoaded()) return Reject(TEXT("area must use dynamic streaming"));
  BorrowedArea = Area;
  bWasLoaded = Area->ShouldBeLoaded();
  bWasVisible = Area->GetShouldBeVisibleFlag();
  Area->SetShouldBeLoaded(true);
  Area->SetShouldBeVisible(bStartVisible);
 }
 else if (Stream && !Stream->ShouldBeAlwaysLoaded()) return Reject(TEXT("expected AlwaysLoaded"));
 if (!Level && !Stream)
 {
  if (bCounty) return Reject(TEXT("missing County E layer"));
  if (!FPackageName::DoesPackageExist(Package)) return nullptr;
  const TSoftObjectPtr<UWorld> Map{FSoftObjectPath(Package + TEXT(".") + MapName)};
  bool bOk = false;
  const FString Alias = bArea ? FString(InstanceName) : FString(MapName) + (bArt ? TEXT("_Inst") : TEXT("_Main"));
  Owned = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(World, Map, FTransform::Identity, bOk, Alias);
  Stream = Owned.Get();
  if (!bOk || !Stream) return Reject(TEXT("dynamic load failed"));
  Stream->SetShouldBeVisible(bStartVisible);
 }
 if (Stream)
 {
  if (!Stream->GetLoadedLevel() || bool(Stream->GetLoadedLevel()->bIsVisible) != bStartVisible)
   World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
  if (!IsValid(Stream) || Stream->GetIsRequestingUnloadAndRemoval()) return Reject(TEXT("stream removed during load"));
  Level = Stream->GetLoadedLevel();
 }
 // Removing a level from visibility clears OwningWorld in game, even when the stream still owns the loaded level.
 const bool bOurStream = Stream && Stream->GetWorld() == World && Stream->GetLoadedLevel() == Level;
 if (!IsValid(Level) || bool(Level->bIsVisible) != bStartVisible || (Stream && !bOurStream)
     || (Level->GetWorld() != World && !(bArea && !bStartVisible && bOurStream && !Level->GetWorld())))
  return Reject(TEXT("level missing, wrong visibility or wrong world"));
 if (!Owned.IsValid() && UWorld::RemovePIEPrefix(Level->GetOutermost()->GetName()) != Package)
  return Reject(TEXT("loaded package mismatch"));
 if (bCounty && S47CountyMap::FindLayer(World, *Package) != Level)
  return Reject(TEXT("invalid County E source or transform"));
 // Art is hand-authored and predates the bake sentinel.
 if (!bArt)
 {
  int32 Count = 0;
  for (const AActor* A : Level->Actors)
   if (IsValid(A)) for (FName Tag : A->Tags) if (Tag == Marker) ++Count;
  if (Count != 1) return Reject(TEXT("missing or duplicate sentinel"));
  for (const ULevel* Other : World->GetLevels())
   if (IsValid(Other) && Other != Level)
    for (const AActor* A : Other->Actors)
     if (IsValid(A) && A->ActorHasTag(Marker)) return Reject(TEXT("sentinel also present in another level"));
 }
 Bound = Level;
 if (!bArea && FCString::Strcmp(MapName, TEXT("SARO_Observatory")) == 0) IndexSaroParts(Level);
 if (BorrowedArea.IsValid() && FCString::Strcmp(MapName, TEXT("Caliche_Outposts")) == 0)
  SaveOutpostLights(Level);
 UE_LOG(LogTemp, Display, TEXT("S47 layer %s: %s, package=%s"), MapName,
  Owned.IsValid() ? TEXT("owned") : bArea ? TEXT("borrowed dynamic") : Stream ? TEXT("borrowed AlwaysLoaded") : TEXT("borrowed persistent"), *Level->GetOutermost()->GetName());
 return Level;
}

#if WITH_EDITOR
// Only called from the standalone, pre-BeginPlay diagnostic in AS47GameMode.
bool S47TestBorrowedLayers(UWorld* World)
{
 World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
 const auto Probe = [World](const TCHAR* Name, const TCHAR* Alias = nullptr, bool bVisible = true)
 {
  UE_LOG(LogTemp, Display, TEXT("S47 layer reuse checking %s"), Name);
  ULevelStreaming* Stream = nullptr;
  const FString Path = FString(TEXT("/Game/Signal47/Maps/")) + Name;
  for (ULevelStreaming* S : World->GetStreamingLevels())
   if (IsValid(S) && S->GetWorldAssetPackageName() == Path)
   {
    if (Stream) return false;
    Stream = S;
   }
  if (!Stream || !IsValid(Stream->GetLoadedLevel())) return false;
  ULevel* Level = Stream->GetLoadedLevel();
  const bool Saro = Path.EndsWith(TEXT("/SARO_Observatory"));
  const FName Shell(TEXT("S47SaroPart.eastwing.EastWingNative_SM_EW_Shell"));
  if (Saro)
  {
   int32 Matches = 0;
   for (AActor* A : Level->Actors) if (IsValid(A) && A->ActorHasTag(Shell)) ++Matches;
   if (Matches != 1) return false;
  }
  const auto Check = [&](bool Visible)
  {
   return World->GetStreamingLevels().Num() == 5 && World->GetStreamingLevels().Contains(Stream)
    && IsValid(Stream) && !Stream->GetIsRequestingUnloadAndRemoval() && Stream->ShouldBeLoaded()
    && (!Alias || Stream->GetShouldBeVisibleFlag() == Visible)
    && Stream->GetLoadedLevel() == Level && IsValid(Level) && bool(Level->bIsVisible) == Visible;
  };
  if (!Check(bVisible)) return false;
  AActor* Sample = nullptr;
  UStaticMeshComponent* Mesh = nullptr;
  bool Hidden = false, Collision = false;
  const bool Trace = Alias || Saro;
  FVector Start = FVector::ZeroVector, End = FVector::ZeroVector;
  float Distance = -1.f;
  FCollisionQueryParams Query(TEXT("S47LayerProbe"), true);
  const auto Hit = [&](UStaticMeshComponent* C)
  {
   FHitResult Shape, Block;
   if (!C->IsRegistered() || !C->IsQueryCollisionEnabled() || !C->LineTraceComponent(Shape, Start, End, Query)
       || !World->LineTraceSingleByChannel(Block, Start, End, ECC_Visibility, Query)
       || Block.GetComponent() != C || Block.bStartPenetrating || Block.Distance <= 0.f
       || FMath::Abs(Shape.Distance - Block.Distance) >= 1.f) return false;
   if (Distance < 0.f) Distance = Block.Distance;
   return FMath::Abs(Block.Distance - Distance) < 1.f;
  };
  const auto TraceState = [&](bool Enabled)
  {
   if (!Trace) return true;
   if (!Mesh->IsRegistered() || Mesh->BodyInstance.GetCollisionEnabled(false) != ECollisionEnabled::QueryOnly) return false;
   if (Enabled) return Hit(Mesh);
   FHitResult Block;
   World->LineTraceSingleByChannel(Block, Start, End, ECC_Visibility, Query);
   return !Mesh->IsQueryCollisionEnabled() && Block.GetComponent() != Mesh;
  };
  const auto Select = [&](FS47WorldLayer& Layer)
  {
   for (AActor* A : Level->Actors)
   {
    if (!IsValid(A) || (Saro && !A->ActorHasTag(Shell))) continue;
    auto* C = Cast<UStaticMeshComponent>(A->GetRootComponent());
    if (!IsValid(C) || !C->GetStaticMesh() || !C->IsRegistered()) continue;
    if (Trace)
    {
     // The shell intentionally loads inert. Read the saved profile, not the effective actor mask.
     if (C->BodyInstance.GetCollisionEnabled(false) != ECollisionEnabled::QueryOnly
         || C->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block) continue;
     const bool WasHidden = A->IsHidden(), WasEnabled = A->GetActorEnableCollision();
     if (!Layer.Borrows(A) || (Saro && (!WasHidden || WasEnabled
         || C->GetStaticMesh()->GetPathName() != TEXT("/Game/EastWing/Shell/SM_EW_Shell.SM_EW_Shell")))) return false;
     Layer.Mask(A, false, true);
     bool Found = false;
     for (int32 Ray = 0; Ray < (Saro ? 30 : 6) && !Found; ++Ray)
     {
      const int32 I = Ray % 6, J = (I / 2 + 1 + (Ray / 6 > 2 ? 1 : 0)) % 3;
      FVector Origin = C->Bounds.Origin;
      if (Ray >= 6) Origin[J] += C->Bounds.BoxExtent[J] * (Ray / 6 % 2 ? .5 : -.5);
      FVector Offset = FVector::ZeroVector;
      Offset[I / 2] = (C->Bounds.BoxExtent[I / 2] + 2.) * (I % 2 ? -1. : 1.);
      Start = Origin + Offset;
      End = Origin - Offset;
      Found = Hit(C);
     }
     if (!Found && Saro)
      UE_LOG(LogTemp, Error, TEXT("S47 layer reuse shell no matching ray: query=%d physics=%d"),
       int32(C->IsQueryCollisionEnabled()), int32(C->IsPhysicsStateCreated()));
     Layer.Mask(A, WasHidden, WasEnabled);
     if (A->IsHidden() != WasHidden || A->GetActorEnableCollision() != WasEnabled) return false;
     if (!Found) continue;
    }
    Mesh = C;
    Sample = A;
    Hidden = A->IsHidden();
    Collision = A->GetActorEnableCollision();
    UE_LOG(LogTemp, Display, TEXT("S47 layer reuse sample %s %s trace=%d hidden=%d collision=%d distance=%.3f"),
     Name, *C->GetPathName(), int32(Trace), int32(Hidden), int32(Collision), Distance);
    return true;
   }
   return false;
  };
  const auto Restored = [&]()
  {
   return IsValid(Sample) && Sample->GetLevel() == Level && IsValid(Mesh) && Sample->GetRootComponent() == Mesh
    && Mesh->GetStaticMesh() && Sample->IsHidden() == Hidden && Sample->GetActorEnableCollision() == Collision;
  };
  const auto Restroom = [&](FS47WorldLayer* Layer)
  {
   if (!Saro) return true;
   int32 Total = 0, Active = 0;
   TSet<FString> Expected = { TEXT("Shell"), TEXT("WC"), TEXT("Basin"), TEXT("Towels"), TEXT("Paper"), TEXT("Bucket") };
   for (AActor* A : Level->Actors)
   {
    if (!IsValid(A)) continue;
    for (FName Key : A->Tags)
    {
     FString Part = Key.ToString();
     if (!Part.RemoveFromStart(TEXT("S47SaroPart.toilet.SM_SaroToiletV2_"))) continue;
     if (Expected.Remove(Part) != 1) return false;
     ++Total;
     auto* C = Cast<UStaticMeshComponent>(A->GetRootComponent());
     if (!C || !A->IsHidden() || !A->GetActorEnableCollision() || !C->GetVisibleFlag()
         || C->GetCollisionEnabled() != ECollisionEnabled::NoCollision
         || C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) != ECR_Ignore) return false;
     if (Layer && (Part == TEXT("WC") || Part == TEXT("Basin") || Part == TEXT("Bucket") || Part == TEXT("Towels")))
     {
      Layer->Mask(A, false);
      if (!Layer->EnableRestroomLook(C) || C->GetCollisionEnabled() != ECollisionEnabled::QueryOnly
          || C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) != ECR_Block) return false;
      ++Active;
     }
    }
   }
   UE_LOG(LogTemp, Display, TEXT("S47 layer reuse restroom parts=%d active=%d"), Total, Active);
   return Expected.IsEmpty() && Total == 6 && Active == (Layer ? 4 : 0);
  };
  for (int32 Round = 1; Round <= 2; ++Round)
  {
   UE_LOG(LogTemp, Display, TEXT("S47 layer reuse round %s %d"), Name, Round);
   FS47WorldLayer Layer;
   const bool BoundOK = Alias ? Layer.LoadArea(World, Name, Alias, true) == Stream : Layer.Load(World, Name) == Level;
   bool OK = BoundOK && Check(true) && Layer.Get() == Level && (Round != 1 || Select(Layer))
    && Restored() && Layer.Borrows(Sample) && TraceState(Collision);
   if (OK)
   {
    Layer.Mask(Sample, !Hidden, !Collision);
    OK = Sample->IsHidden() != Hidden && Sample->GetActorEnableCollision() != Collision && TraceState(!Collision);
    if (Alias && bVisible)
    {
     Stream->SetShouldBeVisible(false);
     World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
     OK = OK && Check(false) && !Layer.Get() && Layer.Borrows(Sample);
    }
   }
   OK = OK && Restroom(&Layer);
   Layer.Unload();
   OK = OK && Restroom(nullptr);
   // Road returns hidden. Repeat its ray before the requested hide takes effect.
   if (!bVisible) OK = OK && Restored() && TraceState(Collision);
   World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
   if (!OK || !Check(bVisible) || Layer.Get() || Layer.Borrows(Sample)
       || !Restored() || (bVisible && !TraceState(Collision)))
   {
    UE_LOG(LogTemp, Error, TEXT("S47 layer reuse %s round %d failed, active=%d"), Name, Round, int32(OK));
    return false;
   }
  }
  return true;
 };
 return Probe(TEXT("CalicheWorld_Art")) && Probe(TEXT("Caliche_Town")) && Probe(TEXT("SARO_Observatory"))
  && Probe(TEXT("Caliche_TerrainRoads"), TEXT("Caliche_TerrainRoads_Road"), false)
  && Probe(TEXT("Caliche_Outposts"), TEXT("Caliche_Outposts_Main"), true);
}
#endif

#if WITH_EDITOR
bool US47WorldEditorTools::CanMoveInEditor(AActor* Actor)
{
 if (!GIsEditor || IsRunningCommandlet() || !GEditor || GEditor->PlayWorld || GEdSelectionLock || !IsValid(Actor)) return false;
 UWorld* World = GEditor->GetEditorWorldContext().World();
 return World && World->WorldType == EWorldType::Editor && Actor->GetWorld() == World
  && Actor->GetLevel() == World->GetCurrentLevel() && !FLevelUtils::IsLevelLocked(Actor)
  && !Actor->IsHiddenEd() && !Actor->IsLockLocation();
}

static UTypedElementSelectionSet* NatureSelection(UHierarchicalInstancedStaticMeshComponent* Component, int32 Index)
{
 if (!IsValid(Component) || !Component->IsRegistered() || Index < 0 || Index >= Component->GetInstanceCount()) return nullptr;
 AActor* Owner = Component->GetOwner();
 if (!US47WorldEditorTools::CanMoveInEditor(Owner) || !Owner->IsA<ATargetPoint>()
  || !Owner->ActorHasTag(TEXT("S47Scope.SharedLandscape")) || Owner->GetFolderPath() != TEXT("Baked/TerrainRoads/Nature")
  || Owner->GetWorld()->GetPathName() != TEXT("/Game/Signal47/Maps/Caliche_TerrainRoads.Caliche_TerrainRoads")
  || !Component->GetStaticMesh() || !Component->IsVisible()) return nullptr;
 USelection* Actors = GEditor->GetSelectedActors();
 return Actors ? Actors->GetElementSelectionSet() : nullptr;
}

bool US47WorldEditorTools::IsNatureInstanceSelected(UHierarchicalInstancedStaticMeshComponent* Component, int32 Index)
{
 UTypedElementSelectionSet* Set = NatureSelection(Component, Index);
 if (!Set || Set->GetNumSelectedElements() != 1) return false;
 const FTypedElementHandle Instance = UEngineElementsLibrary::AcquireEditorSMInstanceElementHandle(Component, Index, false);
 return Instance && Set->IsElementSelected(Instance, FTypedElementIsSelectedOptions().SetAllowIndirect(false));
}

// The viewport filters the selection before dragging. A selected handle alone
// doesn't prove that the widget would manipulate that particular plant.
static FLevelEditorViewportClient* NatureMoveViewport()
{
 FViewport* Active = GEditor->GetActiveViewport();
 if (Active)
  for (FLevelEditorViewportClient* Client : GEditor->GetLevelViewportClients())
   if (Client && Client->Viewport == Active && Client->IsPerspective() && !Client->IsTracking()
    && Client->GetShowWidget() && Client->GetWidgetMode() == UE::Widget::WM_Translate)
    return Client;
 return nullptr;
}

FString US47WorldEditorTools::FocusNatureInstance(UHierarchicalInstancedStaticMeshComponent* Component, int32 Index, FVector ExpectedPivot)
{
 UTypedElementSelectionSet* Set = NatureSelection(Component, Index);
 FTransform Pose;
 if (!Set || ExpectedPivot.ContainsNaN() || !Component->GetInstanceTransform(Index, Pose, true)
  || Pose.ContainsNaN() || !Pose.GetLocation().Equals(ExpectedPivot, .01))
  return TEXT("Check the active level, movement locks and plant pivot.");
 if (!NatureMoveViewport()) return TEXT("Press W in a perspective level viewport with the move widget enabled.");
 const TArray<FTypedElementHandle> Previous = Set->GetSelectedElementHandles();
 const FTypedElementHandle Actor = UEngineElementsLibrary::AcquireEditorActorElementHandle(Component->GetOwner(), false);
 if (Previous.Num() != 1 || !Actor || Previous[0] != Actor) return TEXT("Select only the owning Nature actor.");
 const FTypedElementHandle Instance = UEngineElementsLibrary::AcquireEditorSMInstanceElementHandle(Component, Index, true);
 FTypedElementSelectionOptions Options;
 Options.SetAllowGroups(false).SetAllowSubRootSelection(true);
 if (!Instance || !Set->CanSelectElement(Instance, Options)) return TEXT("Unreal cannot select this instance.");
 if (Set->SetSelection(MakeArrayView(&Instance, 1), Options))
 {
  Set->NotifyPendingChanges();
  if (NatureSelection(Component, Index) != Set || !IsNatureInstanceSelected(Component, Index))
   return TEXT("Selection changed during notification. Clear the selection before editing.");
  if (FLevelEditorViewportClient* Client = NatureMoveViewport())
  {
   // DefaultEdMode and the editor pivot use the *current* level client's
   // cached, normalized list. Refresh that list before requesting the pivot.
   const bool bCurrent = GCurrentLevelEditingViewportClient == Client;
   const FTypedElementListConstRef Targets = Client->GetElementsToManipulate(true);
   if (bCurrent && Targets->Num() == 1 && Targets->Contains(Instance))
   {
    GEditor->NoteSelectionChange(false);
    if (NatureSelection(Component, Index) != Set || !IsNatureInstanceSelected(Component, Index))
     return TEXT("Selection changed during pivot update. Clear the selection before editing.");
    if (NatureMoveViewport() == Client && GCurrentLevelEditingViewportClient == Client)
    {
     const FTypedElementListConstRef Current = Client->GetElementsToManipulate(true);
     const FEditorModeTools* Modes = Client->GetModeTools();
     const FVector Pivot = Client->GetWidgetLocation();
     const bool bDraw = Modes && Modes->GetShowWidget();
     const bool bTransform = Modes && Modes->UsesTransformWidget();
     UE_LOG(LogTemp, Display, TEXT("S47 Nature widget index=%d targets=%d instance=%d flags=%d draw=%d transform=%d pivot=%s expected=%s"),
      Index, Current->Num(), Current->Contains(Instance), int32(Client->EngineShowFlags.ModeWidgets),
      bDraw, bTransform, *Pivot.ToString(), *ExpectedPivot.ToString());
     if (Current->Num() == 1 && Current->Contains(Instance) && Client->EngineShowFlags.ModeWidgets
      && bDraw && bTransform && !Pivot.ContainsNaN() && Pivot.Equals(ExpectedPivot, .01))
      return {};
    }
   }
   else
    UE_LOG(LogTemp, Display, TEXT("S47 Nature widget rejected index=%d current=%d targets=%d instance=%d"),
     Index, bCurrent, Targets->Num(), Targets->Contains(Instance));
  }
 }
 if (NatureSelection(Component, Index) != Set || (Set->GetNumSelectedElements() != 0
  && !IsNatureInstanceSelected(Component, Index) && Set->GetSelectedElementHandles() != Previous))
  return TEXT("Selection changed. Clear the selection before editing.");
 Set->SetSelection(Previous, Options);
 Set->NotifyPendingChanges();
 if (NatureSelection(Component, Index) == Set && Set->IsElementSelected(Actor, FTypedElementIsSelectedOptions()))
  GEditor->NoteSelectionChange(false);
 if (NatureSelection(Component, Index) != Set || Set->GetNumSelectedElements() != 1 || !Set->IsElementSelected(Actor, FTypedElementIsSelectedOptions()))
  return TEXT("Selection changed. Clear the selection before editing.");
 return TEXT("Move widget could not be verified. Owner restored. Do not drag.");
}
#endif
