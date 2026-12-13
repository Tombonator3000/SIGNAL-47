#include "S47TownLevel.h"
#include "S47Convent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47ConventPart.h"
#include "S47OptionalMeshPart.h"
#include "PhysicsEngine/BodySetup.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/RectLight.h"
#include "Engine/SpotLight.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "GameFramework/Actor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
 // A scan or cached lamp list can outlive Web even within the same UWorld.
 TSet<TWeakObjectPtr<ULocalLightComponent>> ReturnedTownLights;

 void ShowTownLamp(FS47WorldLayer& Layer, ULocalLightComponent* C, bool bShow)
 {
  // The owner also hides halos. IsVisible() on a light ignores its owner's hidden flag,
  // so hide the component for atmosphere scans without changing the driver's on/off bit.
  Layer.Mask(C->GetOwner(), !bShow);
  C->SetHiddenInGame(!bShow);
 }

 bool TownLampType(const AActor* A, const ULocalLightComponent* C)
 {
  return (A->GetClass() == APointLight::StaticClass() && C->GetClass() == UPointLightComponent::StaticClass())
      || (A->GetClass() == ARectLight::StaticClass() && C->GetClass() == URectLightComponent::StaticClass())
      || (A->GetClass() == ASpotLight::StaticClass() && C->GetClass() == USpotLightComponent::StaticClass());
 }

 void ShowTownPart(FS47WorldLayer& Layer, UStaticMeshComponent* Part, bool bShow, bool bQueryProp)
 {
  if (!Part || !IsValid(Part->GetOwner())) return;
  Layer.Mask(Part->GetOwner(), !bShow, bShow || bQueryProp);
 }
}

FName FS47TownLevel::RemodelKey(const FString& Building, const FString& Part)
{
 return FName(*(TEXT("S47TownPart.") + Building + TEXT(".") + Part));
}

bool FS47TownLevel::ReturnedLight(const TWeakObjectPtr<ULocalLightComponent>& Light)
{
 return (!ReturnedTownLights.IsEmpty() && ReturnedTownLights.Contains(Light)) || FS47WorldLayer::IsReturnedOutpostLight(Light);
}

void FS47TownLevel::Load(UWorld* World)
{
 ULevel* Level = Layer.Load(World, TEXT("Caliche_Town"));
 if (!Level) return;
 for (auto It = ReturnedTownLights.CreateIterator(); It; ++It)
  if (!It->IsValid()) It.RemoveCurrent();
 TSet<FName> Duplicates;
 for (AActor* A : Level->Actors)
 {
  if (!IsValid(A)) continue;
  const auto IsMesa = [](FName Key) { return Key.ToString().StartsWith(TEXT("S47TownPart.diner.SM_MesaV2_")); };
  if (A->Tags.ContainsByPredicate(IsMesa))
  {
   Layer.Mask(A, true, false);
   const int32 Keys = A->Tags.FilterByPredicate([](FName Key) { return Key.ToString().StartsWith(TEXT("S47TownPart.")); }).Num();
   for (FName Tag : A->Tags) if (IsMesa(Tag))
   {
    if (Keys != 1 || Mesa.Contains(Tag) || !A->IsA<AS47OptionalMeshPart>())
    {
     Mesa.FindOrAdd(Tag).Reset();
     UE_LOG(LogTemp, Error, TEXT("S47 Town: invalid or duplicate Mesa key %s"), *Tag.ToString());
    }
    else Mesa.Add(Tag, A);
   }
   continue;
  }
  if (A->IsA<AS47ConventPart>())
  {
   Layer.Mask(A, true, false);
   if (!S47Convent::Present()) continue;
  }
  // A partial tag edit must not leave a second light shining alongside the fallback.
  auto* Lamp = Cast<ULocalLightComponent>(A->GetRootComponent());
  const auto IsLamp = [](FName Tag) { return Tag.ToString().StartsWith(TEXT("S47TownLight_")); };
  const FName* ActorKey = A->Tags.FindByPredicate(IsLamp);
  const FName* ComponentKey = Lamp ? Lamp->ComponentTags.FindByPredicate(IsLamp) : nullptr;
  if (ActorKey || ComponentKey)
  {
   FLamp Original;
   if (Lamp)
   {
    Original = FLamp{Lamp, Lamp->Intensity, bool(Lamp->CastShadows), Lamp->GetVisibleFlag(), bool(Lamp->bHiddenInGame), A,
      Lamp->VolumetricScatteringIntensity, bool(Lamp->bCastVolumetricShadow)};
    if (Layer.Borrows(A)) BorrowedLamps.Add(Original);
   }
   Layer.Mask(A, true);
   const FName Key = ActorKey ? *ActorKey : *ComponentKey;
   const bool bLampValid = Lamp && ActorKey && ComponentKey && *ComponentKey == Key
     && A->Tags.FilterByPredicate(IsLamp).Num() == 1 && Lamp->ComponentTags.FilterByPredicate(IsLamp).Num() == 1
     && TownLampType(A, Lamp) && A->GetLevel() == Level && Lamp->GetOwner() == A && Lamp->GetWorld() == World
     && Lamp->IsRegistered() && Lamp->GetMobility() == EComponentMobility::Movable && Lamp->bAffectsWorld
     && Lamp->IntensityUnits == ELightUnits::Lumens && FMath::IsFinite(Lamp->Intensity) && Lamp->Intensity >= 0
     && !Lamp->GetComponentTransform().ContainsNaN() && Lamp->GetComponentScale().Equals(FVector::OneVector, .001);
   if (!bLampValid || Lamps.Contains(Key)) Duplicates.Add(Key);
   else Lamps.Add(Key, Original);
   if (Lamp) { Lamp->SetHiddenInGame(true); Lamp->SetVisibility(false); Lamp->SetIntensity(0); }
   continue;
  }
  for (FName Tag : A->Tags)
  {
   if (Tag.ToString().StartsWith(TEXT("S47TownDecal.")))
   {
    Layer.Mask(A, true);
    auto* Decal = Cast<UDecalComponent>(A->GetRootComponent());
    if (Decals.Contains(Tag) || !Decal || !Decal->GetDecalMaterial()) Duplicates.Add(Tag);
    else Decals.Add(Tag, Decal);
    continue;
   }
   if (!Tag.ToString().StartsWith(TEXT("S47TownPart."))) continue;
   auto* Part = A->FindComponentByClass<UStaticMeshComponent>();
   Layer.Mask(A, true, false);
   if (Parts.Contains(Tag) || !Part || !Part->GetStaticMesh()) Duplicates.Add(Tag);
   else Parts.Add(Tag, Part);
  }
 }
 for (FName Bad : Duplicates)
 {
  Parts.Remove(Bad);
  Decals.Remove(Bad);
  Lamps.Remove(Bad);
  UE_LOG(LogTemp, Error, TEXT("S47 Town: invalid or duplicate %s, keeping runtime part"), *Bad.ToString());
 }
 UE_LOG(LogTemp, Display, TEXT("S47 Town: %d parts indexed"), Parts.Num());
 AuditMesa(TEXT("loaded"));
}

// Anchor sight traces used to hit Web-owned components. Check the exact
// active component, not just a tag or the presence of the town sublevel.
bool FS47TownLevel::IsActiveRoof(const UStaticMeshComponent* Component) const
{
 const AActor* Owner = IsValid(Component) ? Component->GetOwner() : nullptr;
 if (!IsValid(Owner) || !Layer.Get() || Owner->GetLevel() != Layer.Get()
     || Owner->IsHidden() || !Owner->GetActorEnableCollision() || !Component->IsRegistered()
     || !Component->IsQueryCollisionEnabled() || Component->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block)
  return false;
 // Mesa keeps its parts outside the area-managed Claimed set.
 static const FName Shell = RemodelKey(TEXT("diner"), TEXT("SM_MesaV2_Shell"));
 if (Owner->ActorHasTag(Shell) && Mesa.FindRef(Shell).Get() == Owner)
 {
  const auto* Part = Cast<AS47OptionalMeshPart>(Owner);
  return Part && Part->StaticMeshComponent.Get() == Component;
 }
 static const FName Roofs[] = {
  RemodelKey(TEXT("convent.box"), TEXT("roofNave")),
  RemodelKey(TEXT("convent.box"), TEXT("roofSacristy")),
  RemodelKey(TEXT("cinema"), TEXT("SM_TR_Cinema_Roof"))
 };
 for (FName Key : Roofs)
  if (Owner->ActorHasTag(Key) && Claimed.Contains(Key) && Parts.FindRef(Key).Get() == Component) return true;
 return false;
}

bool FS47TownLevel::ClaimMesa(const TArray<UStaticMesh*>& Fixed, const FTransform& Frame, UMaterialInterface* Clean,
 UMaterialInterface* LeafClean, int32& CleanSlots, int32& LeafSlots)
{
 if (Fixed.Num() != 7 || Mesa.Num() != Fixed.Num() || !Layer.Get()) return false;
 int32 Shell = 0, Walls = 0;
 bool bOriginal = true;
 TSet<FName> Checked;
 for (UStaticMesh* Mesh : Fixed)
 {
  if (!IsValid(Mesh)) return false;
  const FString Name = Mesh->GetName();
  const FName Key = RemodelKey(TEXT("diner"), Name);
  auto* Part = Cast<AS47OptionalMeshPart>(Mesa.FindRef(Key).Get());
  if (!Part || Part->GetLevel() != Layer.Get() || !Part->ActorHasTag(Key) || Checked.Contains(Key)) return false;
  Checked.Add(Key);
  const auto* C = Part->StaticMeshComponent.Get();
  const UStaticMesh* Model = Part->Mesh.Get();
  const auto Reject = [&](const TCHAR* Reason) {
   UE_LOG(LogTemp, Warning, TEXT("S47 Mesa rejected %s (%s): %s; check the walk plan before replacing the kit"),
    *Key.ToString(), *Part->GetPlacementMeshPath(), Reason);
   return false;
  };
  const bool bSolid = Name != TEXT("SM_MesaV2_Glass");
  FCollisionResponseContainer Channels(ECR_Ignore);
  if (bSolid) Channels.SetResponse(ECC_Visibility, ECR_Block);
  if (!Part->IsHidden() || Part->GetActorEnableCollision() || !IsValid(Model)
      || Part->bBlockVisibility != bSolid || !Part->GetRootComponent()
      || !IsValid(C) || C->GetOwner() != Part || C->GetAttachParent() != Part->GetRootComponent()
      || !C->IsRegistered() || !C->bReceivesDecals || !C->GetVisibleFlag() || C->bHiddenInGame || bool(C->CastShadow) != Part->bCastShadow
      || C->Mobility != EComponentMobility::Movable || C->GetStaticMesh() != Model || C->GetNumMaterials() < 1
      || C->GetComponentTransform().ContainsNaN() || !C->GetComponentTransform().Equals(Frame, .001)
      || !C->GetRelativeTransform().Equals(FTransform::Identity, .0001) || C->GetCollisionObjectType() != ECC_WorldDynamic
      || C->BodyInstance.GetCollisionEnabled(false) != (bSolid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision)
      || C->GetCollisionResponseToChannels() != Channels) return Reject(TEXT("placement, component or collision"));
  // Keys identify roles, not the editor's current model. A replacement must still fit
  // the locked pivot and local envelope. Recheck openings on the live route after an edit.
  if (Model != Mesh)
  {
   const FBox Original = Mesh->GetBoundingBox(), Edited = Model->GetBoundingBox();
   if (Model->GetNumLODs() < 1 || Model->GetNumTriangles(0) <= 0 || !Edited.IsValid || !Original.IsValid
       || !Edited.Min.Equals(Original.Min, 1.) || !Edited.Max.Equals(Original.Max, 1.))
    return Reject(TEXT("replacement outside measured bounds or empty"));
   if (bSolid)
   {
    const auto* Body = Model->GetBodySetup();
    if (!Body || !Mesh->GetBodySetup() || Body->GetCollisionTraceFlag() != Mesh->GetBodySetup()->GetCollisionTraceFlag()
        || (Body->AggGeom.GetElementCount() == 0 && Body->GetCollisionTraceFlag() != CTF_UseComplexAsSimple))
     return Reject(TEXT("replacement collision"));
   }
  }
  // The append pass checks exact parity. Later edits own their finish and shadows.
  if (Model != Mesh || Part->bCastShadow != bSolid) bOriginal = false;
  for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
  {
   const auto* Actual = C->GetMaterial(Slot);
   if (!IsValid(Actual)) return Reject(TEXT("missing material"));
   if (Part->Materials.IsValidIndex(Slot) && !Part->Materials[Slot].IsNull() && Part->Materials[Slot].Get() != Actual)
    return Reject(TEXT("unresolved material override"));
   if (Clean == Actual) ++Shell;
   if (LeafClean == Actual) ++Walls;
   if (Model != Mesh) continue;
   const auto* Expected = Mesh->GetMaterial(Slot);
   if (!Expected) return Reject(TEXT("missing original material"));
   if (Expected->GetName() == TEXT("M_MesaV2_Tripo")) Expected = Clean;
   else if (Name == TEXT("SM_MesaV2_Walls") && Expected->GetName() == TEXT("M_Mesa_WallCream")) Expected = LeafClean;
   if (Actual != Expected) bOriginal = false;
  }
 }
 if (FParse::Param(FCommandLine::Get(), TEXT("S47MesaPartAudit")))
  UE_LOG(LogTemp, Display, TEXT("S47 Mesa fixed importParity=%d shellClean=%d leafClean=%d"), int32(bOriginal), Shell, Walls);
 // Whole kit or none. These seven used to hang off Web's root with no area visibility chain.
 for (const auto& Pair : Mesa) Layer.Mask(Pair.Value.Get(), false, true);
 CleanSlots += Shell;
 LeafSlots += Walls;
 AuditMesa(TEXT("applied"));
 return true;
}

void FS47TownLevel::AuditMesa(const TCHAR* Phase) const
{
 if (!FParse::Param(FCommandLine::Get(), TEXT("S47MesaPartAudit"))) return;
 int32 Visible = 0, Query = 0, Dormant = 0, Registered = 0;
 for (const auto& Pair : Mesa)
 {
  const auto* Part = Cast<AS47OptionalMeshPart>(Pair.Value.Get());
  if (!Part) continue;
  const auto* C = Part->StaticMeshComponent.Get();
  if (Part->IsHidden() && !Part->GetActorEnableCollision()) ++Dormant;
  // During world teardown a borrowed component can be unregistered before
  // Unload. Its mesh and materials are still readable, but it cannot draw or trace.
  if (!IsValid(C)) continue;
  const bool bRegistered = C->IsRegistered();
  if (bRegistered) ++Registered;
  const UStaticMesh* Model = C->GetStaticMesh();
  if (bRegistered && !Part->IsHidden() && C->GetVisibleFlag() && !C->bHiddenInGame) ++Visible;
  if (bRegistered && Part->GetActorEnableCollision() && C->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
      && C->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block && C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Ignore) ++Query;
  if (FCString::Strcmp(Phase, TEXT("loaded")) == 0 || FCString::Strcmp(Phase, TEXT("released")) == 0 || FCString::Strcmp(Phase, TEXT("applied")) == 0)
  {
   FString Slots;
   for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) Slots += TEXT(" ") + GetPathNameSafe(C->GetMaterial(Slot));
   UE_LOG(LogTemp, Display, TEXT("S47 Mesa appearance %s key=%s mesh=%s shadow=%d materials=%s"), Phase, *Pair.Key.ToString(),
    *GetPathNameSafe(Model), int32(C->CastShadow), *Slots);
  }
  if (FCString::Strcmp(Phase, TEXT("applied")) == 0)
   for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
    UE_LOG(LogTemp, Display, TEXT("S47 Mesa fixed key=%s mesh=%s slot=%d material=%s"), *Pair.Key.ToString(),
     *GetPathNameSafe(Model), Slot, *GetPathNameSafe(C->GetMaterial(Slot)));
 }
 UE_LOG(LogTemp, Display, TEXT("S47 Mesa fixed %s indexed=%d visible=%d query=%d dormant=%d registered=%d"), Phase, Mesa.Num(), Visible, Query, Dormant, Registered);
}

UStaticMeshComponent* FS47TownLevel::Claim(FName Key, const FTransform* WalkPlan, const UStaticMesh* ExpectedMesh, EProp Prop)
{
 const auto* Found = Parts.Find(Key);
 auto* Part = Found ? Found->Get() : nullptr;
 if (!Part) return nullptr;
 // A moved model must never silently separate from its plan's walls, exits and stairs.
 if (WalkPlan && (FVector::Dist2D(Part->GetComponentLocation(), WalkPlan->GetLocation()) > 1.0
     || !Part->GetComponentQuat().Equals(WalkPlan->GetRotation(), 1.e-5)
     || (Prop == EProp::Boundary
         ? FVector::Dist2D(Part->GetComponentScale(), WalkPlan->GetScale3D()) > .001
         : !Part->GetComponentScale().Equals(WalkPlan->GetScale3D(), .001))))
 {
  UE_LOG(LogTemp, Error, TEXT("S47 Town: %s misaligned with walk plan, keeping runtime part"), *Key.ToString());
  return nullptr;
 }
 // The sign posts and the store's sockets use exact plan heights. House height is authored.
 if (Prop != EProp::None)
 {
  if (!WalkPlan || Part->GetStaticMesh() != ExpectedMesh
      || (Prop == EProp::Boundary && (!Part->IsRegistered() || !IsValid(Part->GetOwner())
          || Part->GetComponentTransform().ContainsNaN() || Part->GetComponentScale().Z <= 0
          || Part->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block
          || Part->GetCollisionResponseToChannel(ECC_GameTraceChannel1) != ECR_Block))
      || ((Prop == EProp::Store || Prop == EProp::Boundary) && Part->Mobility != EComponentMobility::Movable)
      || (Prop != EProp::Home && Prop != EProp::Boundary && FMath::Abs(Part->GetComponentLocation().Z - WalkPlan->GetLocation().Z) > 1.0))
  {
   UE_LOG(LogTemp, Error, TEXT("S47 Town: %s incompatible with prop plan, keeping runtime part"), *Key.ToString());
   return nullptr;
  }
  // These props retain query collision outside town, as on Web. CalicheGround probes
  // the shells and store variants copy effective collision even when starting at SARO.
  QueryProps.Add(Key);
 }
 // Web changes visibility even for non-query models. The site driver also rewrites
 // school and grange channels. Snapshot once, before either driver can touch them.
 if (Layer.Borrows(Part->GetOwner()) && !BorrowedParts.Contains(Key))
 {
  BorrowedParts.Add(Key, FPartState{Part, Part->GetStaticMesh(), Part->GetComponentLocation().Z,
    Part->GetComponentScale().Z, Part->CachedMaxDrawDistance, Part->BodyInstance.GetCollisionEnabled(false),
    Part->GetCollisionResponseToChannels(), bool(Part->bHiddenInGame), Part->GetVisibleFlag(), Prop == EProp::Boundary});
 }
 Claimed.Add(Key);
 ShowTownPart(Layer, Part, bShow, Prop != EProp::None);
 return Part;
}

ULocalLightComponent* FS47TownLevel::ClaimLight(FName Key, const UClass* Expected, bool bInterior, double& Lumens)
{
 const FLamp* Slot = Lamps.Find(Key);
 if (!Slot) return nullptr;
 auto* C = Slot->Component.Get();
 // LampLift and PassCurve distinguish interior lamps by their positive max draw distance.
 if (!C || C->GetClass() != Expected || !C->IsRegistered() || !IsValid(C->GetOwner())
     || (C->MaxDrawDistance > 0.f) != bInterior)
 {
  UE_LOG(LogTemp, Error, TEXT("S47 Town: incompatible light %s, keeping runtime light"), *Key.ToString());
  return nullptr;
 }
 Lumens = Slot->Lumens;
 C->SetCastShadows(Slot->bShadow);
 ReturnedTownLights.Remove(C);
 ClaimedLights.Add(Key);
 ShowTownLamp(Layer, C, bShow);
 return C;
}

UMaterialInstanceDynamic* FS47TownLevel::UseMid(UStaticMeshComponent* C, int32 Slot, UMaterialInstanceDynamic* Supplied)
{
 if (!C || Slot < 0) return nullptr;
 auto* Before = C->OverrideMaterials.IsValidIndex(Slot) ? C->OverrideMaterials[Slot].Get() : nullptr;
 auto* Mid = Supplied ? Supplied : C->CreateDynamicMaterialInstance(Slot);
 if (Supplied) C->SetMaterial(Slot, Supplied);
 // The MID retains its parent. A null override must go back to inheriting the mesh slot.
 if (Mid && Mid != Before && Layer.Borrows(C->GetOwner()) && C->GetMaterial(Slot) == Mid)
  ChangedMaterials.Add({C, C->GetStaticMesh(), nullptr, Slot, Mid, Before});
 return Mid;
}

UDecalComponent* FS47TownLevel::ClaimDecal(FName Key, UMaterialInstanceDynamic* Tint)
{
 const auto* Found = Decals.Find(Key);
 auto* Decal = Found ? Found->Get() : nullptr;
 if (!Decal || !IsValid(Decal->GetOwner())) return nullptr;
 ClaimedDecals.Add(Key);
 if (Tint && Decal->GetDecalMaterial() == Tint->Parent.Get())
 {
  if (Layer.Borrows(Decal->GetOwner()))
   ChangedMaterials.Add({nullptr, nullptr, Decal, INDEX_NONE, Tint, Decal->GetDecalMaterial()});
  Decal->SetDecalMaterial(Tint);
 }
 Layer.Mask(Decal->GetOwner(), !bShow);
 return Decal;
}

void FS47TownLevel::SetArea(const FString& Area, bool bVisible)
{
 if (bShow == bVisible) { AuditMesa(*Area); return; }
 bShow = bVisible;
 int32 Lit = 0;
 for (FName Key : ClaimedLights)
  if (auto* C = Lamps.FindChecked(Key).Component.Get(); C && IsValid(C->GetOwner()))
  {
   ShowTownLamp(Layer, C, bShow);
   if (C->IsVisible() && C->Intensity > 0) ++Lit;
  }
 UE_LOG(LogTemp, Display, TEXT("S47 Town lights: %d/%d bound, shown=%d area=%s lit=%d"), ClaimedLights.Num(), Lamps.Num(), bShow, *Area, Lit);
 int32 VisibleDecals = 0;
 for (FName Key : ClaimedDecals)
  if (auto* D = Decals.FindChecked(Key).Get(); D && IsValid(D->GetOwner()))
  {
   Layer.Mask(D->GetOwner(), !bShow);
   if (D->IsRegistered() && D->IsVisible() && !D->bHiddenInGame && !D->GetOwner()->IsHidden()) ++VisibleDecals;
  }
 UE_LOG(LogTemp, Display, TEXT("S47 Town decals: %d/%d bound, shown=%d area=%s visible=%d"), ClaimedDecals.Num(), Decals.Num(), bShow, *Area, VisibleDecals);
 for (FName Key : Claimed) ShowTownPart(Layer, Parts.FindChecked(Key).Get(), bShow, QueryProps.Contains(Key));
 AuditMesa(*Area);
#if !UE_BUILD_SHIPPING
 // -S47TownPartAudit=S47TownPart.diner.backPot105. Read back the claimed component
 // after masking, not the source plan. Compare the log with the saved level inventory.
 FString Requested;
 if (bShow && FParse::Value(FCommandLine::Get(), TEXT("S47TownPartAudit="), Requested))
 {
  const FName Key(*Requested);
  const auto* Found = Parts.Find(Key);
  const auto* C = Found ? Found->Get() : nullptr;
  const auto* A = IsValid(C) ? C->GetOwner() : nullptr;
  if (!IsValid(A) || !Claimed.Contains(Key) || !Layer.Borrows(A) || !A->ActorHasTag(Key)
      || !C->IsRegistered() || !C->GetStaticMesh() || C->GetNumMaterials() < 1 || !C->GetMaterial(0))
  {
   UE_LOG(LogTemp, Error, TEXT("S47 Town part audit failed for %s"), *Requested);
  }
  else
  {
   const FVector P = C->GetComponentLocation();
   UE_LOG(LogTemp, Display, TEXT("S47 Town part audit key=%s component=%s xyz=%.4f,%.4f,%.4f mesh=%s material0=%s visible=%d"),
    *Key.ToString(), *C->GetPathName(), P.X, P.Y, P.Z, *C->GetStaticMesh()->GetPathName(), *C->GetMaterial(0)->GetPathName(),
    int32(C->IsVisible() && !C->bHiddenInGame && !A->IsHidden()));
  }
 }
#endif
 UE_LOG(LogTemp, Display, TEXT("S47 Town: %d/%d bound, shown=%d area=%s"), Claimed.Num(), Parts.Num(), bShow, *Area);
}

void FS47TownLevel::TrackPropLight(UStaticMeshComponent* Fixture, URectLightComponent* Light)
{
 // Record the specific runtime child created by AddLit, never adopt an authored sibling by name.
 if (IsValid(Fixture) && IsValid(Light) && Layer.Borrows(Fixture->GetOwner()) && Light->GetOuter() == Fixture)
  RuntimePropLights.Add({Fixture, Light});
}

void FS47TownLevel::Unload()
{
 // Detach the driver first. A new Web must see authored lumens, not the last night frame.
 S47TownRemodel::ReleaseTownLights(this);
 for (const FPropLight& Prop : RuntimePropLights)
 {
  auto* Fixture = Prop.Fixture.Get();
  auto* Light = Prop.Light.Get();
  if (!Fixture || !Light || !Layer.Borrows(Fixture->GetOwner()) || Light->GetOwner() != Fixture->GetOwner()
      || Light->GetOuter() != Fixture || Light->GetAttachParent() != Fixture) continue;
  S47Atmos::ForgetTownLight(Light);
  Light->DestroyComponent();
 }
 RuntimePropLights.Reset();
 // Seat and ShowAll own the vertical fit and component flags until Web returns the level.
 for (const auto& Pair : BorrowedParts)
 {
  const auto& Old = Pair.Value;
  auto* Part = Old.Part.Get();
  AActor* Owner = Part ? Part->GetOwner() : nullptr;
  if (!IsValid(Owner) || !Layer.Borrows(Owner) || Part->GetStaticMesh() != Old.Mesh.Get() || !Owner->ActorHasTag(Pair.Key)) continue;
  if (Owner->GetRootComponent() != Part)
  {
   const auto* Slot = Cast<AS47ConventPart>(Owner);
   if (!Slot || Slot->StaticMeshComponent.Get() != Part || !Slot->GetRootComponent()
       || Part->GetAttachParent() != Slot->GetRootComponent()) continue;
  }
  if (Old.bBoundary && Part->GetOwner()->ActorHasTag(TEXT("S47SiteAutoSeat")))
  {
   FVector Pos = Part->GetComponentLocation(), Size = Part->GetComponentScale();
   Pos.Z = Old.Height;
   Size.Z = Old.ScaleZ;
   Part->SetWorldLocation(Pos);
   Part->SetWorldScale3D(Size);
  }
  if (Old.bBoundary) Part->SetCachedMaxDrawDistance(Old.Cull);
  Part->SetHiddenInGame(Old.bHidden);
  Part->SetVisibility(Old.bVisible);
  if (Part->GetCollisionResponseToChannels() != Old.Responses) Part->SetCollisionResponseToChannels(Old.Responses);
  if (Part->BodyInstance.GetCollisionEnabled(false) != Old.Collision) Part->SetCollisionEnabled(Old.Collision);
 }
 BorrowedParts.Reset();
 for (const FLamp& Original : BorrowedLamps)
 {
  auto* C = Original.Component.Get();
  AActor* A = Original.Owner.Get();
  if (!C || !Layer.Borrows(A) || A->GetRootComponent() != C || C->GetOwner() != A) continue;
  ReturnedTownLights.Add(C);
  S47PassCurve::ForgetTownLight(C);
  S47LampLift::ForgetTownLight(C);
  S47Atmos::ForgetTownLight(C);
  if (FMath::IsFinite(Original.Scattering) && C->VolumetricScatteringIntensity != Original.Scattering)
   C->SetVolumetricScatteringIntensity(Original.Scattering);
  if (bool(C->bCastVolumetricShadow) != Original.bVolumetricShadow) C->SetCastVolumetricShadow(Original.bVolumetricShadow);
  if (FMath::IsFinite(Original.Lumens) && C->Intensity != Original.Lumens) C->SetIntensity(Original.Lumens);
  if (bool(C->CastShadows) != Original.bShadow) C->SetCastShadows(Original.bShadow);
  if (C->GetVisibleFlag() != Original.bVisible) C->SetVisibility(Original.bVisible);
  if (bool(C->bHiddenInGame) != Original.bHidden) C->SetHiddenInGame(Original.bHidden);
 }
 BorrowedLamps.Reset();
 for (int32 I = ChangedMaterials.Num() - 1; I >= 0; --I)
 {
  const FMaterialChange& Change = ChangedMaterials[I];
  auto* Mid = Change.Mid.Get();
  if (!Mid || Change.Before.IsStale()) continue;
  if (auto* D = Change.Decal.Get(); D && Layer.Borrows(D->GetOwner()) && D->GetDecalMaterial() == Mid)
   D->SetDecalMaterial(Change.Before.Get());
  if (auto* C = Change.Part.Get(); C && Layer.Borrows(C->GetOwner()) && Change.Mesh.IsValid()
      && C->GetStaticMesh() == Change.Mesh.Get() && C->GetMaterial(Change.Slot) == Mid)
   C->SetMaterial(Change.Slot, Change.Before.Get());
 }
 ChangedMaterials.Reset();
 // An owned stream can linger until the next flush. Borrowed flags are returned by Layer.Unload.
 for (const auto& Pair : Mesa)
  if (auto* A = Pair.Value.Get(); A && !Layer.Borrows(A)) Layer.Mask(A, true, false);
 Layer.Unload();
 AuditMesa(TEXT("released"));
 Mesa.Reset();
 Lamps.Reset();
 ClaimedLights.Reset();
 Decals.Reset();
 ClaimedDecals.Reset();
 Parts.Reset();
 Claimed.Reset();
 QueryProps.Reset();
 bShow = false;
}
