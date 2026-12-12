#include "S47SaroDoorDetail.h"
#include "S47OfficeAudit.h"

#include "S47Three.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace S47SaroDoorDetail
{
namespace
{
 constexpr double DepthScale = .045 / .055;
 const FString Office = TEXT("/Game/Signal47/Art/Office/");
 struct FSpec { const TCHAR* Id; const TCHAR* Title; bool bArchive; double ClosedYaw, FrameDepthSign; bool bAlongZ; };
 const FSpec Specs[] = {
  {TEXT("records"), TEXT("RECORDS"), true, PI, 1, false},
  {TEXT("south"), TEXT("CONTROL"), false, PI, 1, false},
  {TEXT("lab"), TEXT("PHOTO LAB"), false, PI*.5, -1, true}
 };
 struct FOld
 {
  int32 Node = -1; bool bVis = false;
  TWeakObjectPtr<UStaticMeshComponent> Comp;
 };
 struct FDoor
 {
  FString Id, Inter, Title; bool bArchive = false;
  int32 Hinge = -1, Parent = -1, Proxy = -1, LeafNode = -1, FrameNode = -1;
  double Width = 0, Height = 0, Bottom = 0;
  FTransform LeafLocal, FrameLocal;
  FBox OldBounds = FBox(ForceInit);
  TArray<FOld> Old;
  TWeakObjectPtr<UStaticMeshComponent> Leaf, Frame;
  TArray<TWeakObjectPtr<UTextRenderComponent>> Labels;
 };
 struct FKit
 {
  UStaticMesh* Leaf = nullptr; UStaticMesh* Service = nullptr; UStaticMesh* Archive = nullptr;
  TMap<FName, UMaterialInterface*> Materials;
 };
 struct FInstalled { TArray<FDoor> Doors; FKit Kit; };
 // Actor-owned registered components retain their assets. The audit registry is weak.
 TMap<TWeakObjectPtr<AS47Web>, FInstalled> Installed;

 FTransform Three(const FVector& P, double Yaw, const FVector& Scale)
 {
  double M[16]; S47Three::Compose(P, S47Three::Euler(0, Yaw, 0), Scale, M);
  return S47Three::MatToUE(M);
 }
 bool Fail(FString& Why, const FString& Detail) { Why = Detail; return false; }
 bool Matrix(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, FTransform& Out)
 {
  const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
  if (!J->TryGetArrayField(Key, A) || A->Num() != 16) return false;
  TArray<double> Values; for (const auto& V : *A) Values.Add(V->AsNumber());
  Out = S47Three::MatToUE(Values); return true;
 }
 bool Bindings(UStaticMesh* Mesh, FKit& Kit, FString& Why)
 {
  if (!Mesh || Mesh->GetStaticMaterials().IsEmpty()) return Fail(Why, TEXT("missing typed native mesh/material slots"));
  TSet<FName> Seen;
  for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
  {
   const FName Name = Slot.MaterialSlotName;
   if (!Name.ToString().StartsWith(TEXT("M_Office_")) || Seen.Contains(Name))
    return Fail(Why, TEXT("unexpected or repeated Office slot: ") + Name.ToString());
   Seen.Add(Name);
   UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr,
    *(Office + TEXT("Materials/") + Name.ToString() + TEXT(".") + Name.ToString()));
   if (!Material || Slot.MaterialInterface != Material)
    return Fail(Why, TEXT("slot does not bind the current native Office material: ") + Name.ToString());
   Kit.Materials.Add(Name, Material);
  }
  return true;
 }
 bool LoadKit(FKit& Kit, FString& Why)
 {
  Kit.Leaf = LoadObject<UStaticMesh>(nullptr, *(Office + TEXT("SM_Office_Door.SM_Office_Door")));
  Kit.Service = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Signal47/Art/Doors/SM_DoorFrame_Service.SM_DoorFrame_Service"));
  Kit.Archive = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Signal47/Art/Doors/SM_DoorFrame_Archive.SM_DoorFrame_Archive"));
  if (!Bindings(Kit.Leaf, Kit, Why) || !Bindings(Kit.Service, Kit, Why) || !Bindings(Kit.Archive, Kit, Why)) return false;
  const FBox Leaf = Kit.Leaf->GetBoundingBox();
  if (!FMath::IsNearlyEqual(Leaf.GetSize().Z, 207., .2) ||
      FMath::Abs(Leaf.GetCenter().X) > 1 || FMath::Abs(Leaf.GetCenter().Z) > .1 ||
      !Kit.Materials.Contains(TEXT("M_Office_Walnut")) || !Kit.Materials.Contains(TEXT("M_Office_CabinetEnamel")))
   return Fail(Why, TEXT("Office leaf metric/pivot/material contract differs"));
  const FBox Service = Kit.Service->GetBoundingBox(), Archive = Kit.Archive->GetBoundingBox();
  if (!Service.Min.Equals(FVector(-5.2,-10.4,-.4), .2) || !Service.Max.Equals(FVector(105.2,10.4,213.4), .2) ||
      !Archive.Min.Equals(FVector(-7.9,-11.3,-.4), .2) || !Archive.Max.Equals(FVector(107.9,11.3,216.1), .2))
   return Fail(Why, TEXT("authored frame origin/profile bounds differ"));
  return true;
 }
 FBox RelativeBounds(UStaticMeshComponent* Comp, USceneComponent* Hinge)
 {
  FBox Result(ForceInit);
  const FBox Box = Comp->GetStaticMesh()->GetBoundingBox();
  const FTransform Local = Comp->GetComponentTransform().GetRelativeTransform(Hinge->GetComponentTransform());
  for (int32 I = 0; I < 8; ++I)
   Result += S47Three::ToThree(Local.TransformPosition(FVector(
    I & 1 ? Box.Max.X : Box.Min.X, I & 2 ? Box.Max.Y : Box.Min.Y, I & 4 ? Box.Max.Z : Box.Min.Z)));
  return Result;
 }
 bool Prepare(AS47Web* W, const FSpec& Spec, const TSharedPtr<FJsonObject>& J, FDoor& D, FString& Why)
 {
  const TArray<TSharedPtr<FJsonValue>>* Moved = nullptr;
  if (!J->TryGetArrayField(TEXT("moved"), Moved) || Moved->Num() != 1) return Fail(Why, TEXT("expected one original moving hinge"));
  const auto Move = (*Moved)[0]->AsObject();
  if (!Move.IsValid()) return Fail(Why, TEXT("invalid moved metadata"));
  D.Id = Spec.Id; D.Title = Spec.Title; D.bArchive = Spec.bArchive;
  D.Inter = J->GetStringField(TEXT("inter")); D.Hinge = int32(Move->GetNumberField(TEXT("node")));
  D.Proxy = int32(J->GetNumberField(TEXT("proxy")));
  const FS47WebNode* HingeNode = W->Node(D.Hinge);
  const FS47WebNode* Proxy = W->Node(D.Proxy);
  const FS47WebItem* Item = W->Item(D.Inter);
  if (!HingeNode || !HingeNode->Comp.IsValid() || !Proxy || !Item || Item->Node != D.Proxy || !W->IsDoor(D.Inter))
   return Fail(Why, TEXT("original hinge/proxy/item identity mismatch"));
  D.Parent = HingeNode->Parent;
  const FS47WebNode* Parent = W->Node(D.Parent);
  if (!Parent || !Parent->Comp.IsValid()) return Fail(Why, TEXT("missing fixed hinge parent"));
  FTransform Shut, Open;
  if (!Matrix(Move, TEXT("shut"), Shut) || !Matrix(Move, TEXT("open"), Open) ||
      !Shut.GetRotation().Equals(FQuat::Identity, 1e-5) || !Shut.GetScale3D().Equals(FVector::OneVector, 1e-5))
   return Fail(Why, TEXT("closed hinge basis changed"));
  // Only the original two renderer children: one leaf and its handle. Never
  // inspect/retire the photolab parent, which contains unrelated room geometry.
  if (HingeNode->Children.Num() != 2) return Fail(Why, TEXT("unexpected children below original hinge"));
  double Largest = 0;
  for (int32 I : HingeNode->Children)
  {
   const FS47WebNode* N = W->Node(I);
   UStaticMeshComponent* C = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
   if (!C || !C->GetStaticMesh() || C->bHiddenInGame || C->GetCollisionEnabled() != ECollisionEnabled::QueryOnly ||
       C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) != ECR_Block || W->UsableAt(C) != D.Inter)
    return Fail(Why, TEXT("original renderer/query proxy contract differs"));
   D.Old.Add({I, N->bVis, C});
   const FBox B = RelativeBounds(C, HingeNode->Comp.Get());
   const double Area = FMath::Max(B.GetSize().X,B.GetSize().Z) * B.GetSize().Y;
   if (Area > Largest) { Largest = Area; D.OldBounds = B; }
  }
  const FBox& B = D.OldBounds;
  D.Width = Spec.bAlongZ ? B.GetSize().Z : B.GetSize().X;
  D.Height = B.GetSize().Y; D.Bottom = B.Min.Y;
  const double Near = Spec.bAlongZ ? B.Max.Z : B.Max.X;
  const double CenterAlong = Spec.bAlongZ ? B.GetCenter().Z : B.GetCenter().X;
  const double Thickness = Spec.bAlongZ ? B.GetSize().X : B.GetSize().Z;
  if (D.Width < .85 || D.Width > 1.05 || D.Height < 2 || D.Height > 2.15 ||
      !FMath::IsNearlyEqual(Thickness, .045, .003) || FMath::Abs(Near) > .035 ||
      FMath::Abs(D.Bottom) > .005 || CenterAlong > -.4)
   return Fail(Why, TEXT("actual native leaf bounds do not match the original closed doorway: ") + B.ToString());
  const FVector Test = S47Three::ToUE(B.GetCenter());
  const FVector ClosedPoint = Shut.TransformPosition(Test);
  const FVector MidPoint = FTransform(FQuat::Slerp(Shut.GetRotation(), Open.GetRotation(), .5),
   Shut.GetTranslation(), FVector::OneVector).TransformPosition(Test);
  const double Motion = Spec.bAlongZ ? MidPoint.X-ClosedPoint.X : MidPoint.Y-ClosedPoint.Y;
  if (Motion < 20) return Fail(Why, TEXT("original opening direction changed"));
  D.LeafLocal = Three(FVector(B.GetCenter().X, D.Bottom+.012+D.Height*.5, B.GetCenter().Z), Spec.ClosedYaw,
    FVector(D.Width, D.Height/2.07, DepthScale));
  // Closed native X runs along the measured old leaf. The fixed stop faces away
  // from the original opening motion (+Z for records/control, +X for lab).
  const FVector FrameOrigin = Spec.bAlongZ ? FVector(B.GetCenter().X,D.Bottom,Near) : FVector(Near,D.Bottom,B.GetCenter().Z);
  const FTransform FrameAtHinge = Three(FrameOrigin, Spec.ClosedYaw,
    FVector(D.Width,D.Height/2.07, Spec.FrameDepthSign));
  D.FrameLocal = FrameAtHinge * Shut;
  return true;
 }
 void SetMaterials(UStaticMeshComponent* C, FKit& Kit, bool bServiceLeaf)
 {
  const auto& Slots = C->GetStaticMesh()->GetStaticMaterials();
  for (int32 I = 0; I < Slots.Num(); ++I)
  {
   const FName Name = bServiceLeaf && Slots[I].MaterialSlotName == TEXT("M_Office_Walnut") ?
    FName(TEXT("M_Office_CabinetEnamel")) : Slots[I].MaterialSlotName;
   C->SetMaterial(I, Kit.Materials.FindChecked(Name));
  }
 }
 UStaticMeshComponent* AddMesh(AS47Web* W, FKit& Kit, const FString& Name, UStaticMesh* Mesh,
                             int32 Parent, const FTransform& Local, bool bServiceLeaf, int32& Node)
 {
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *Name);
  C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->Node(Parent)->Comp.Get());
  C->SetStaticMesh(Mesh); C->SetRelativeTransform(Local); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetGenerateOverlapEvents(false); C->SetCastShadow(true); SetMaterials(C, Kit, bServiceLeaf);
  W->AddInstanceComponent(C); C->RegisterComponent(); Node = W->AdoptNode(C, Parent, Name); return C;
 }
 bool CurrentMaterials(const AS47Web* W, const UStaticMeshComponent* C, const FKit& Kit, bool bServiceLeaf)
 {
  if (!C || !C->GetStaticMesh()) return false;
  const auto& Slots = C->GetStaticMesh()->GetStaticMaterials();
  if (C->GetNumMaterials() != Slots.Num()) return false;
  for (int32 I = 0; I < Slots.Num(); ++I)
  {
   FName Name = Slots[I].MaterialSlotName;
   if (bServiceLeaf && Name == TEXT("M_Office_Walnut")) Name = TEXT("M_Office_CabinetEnamel");
   UMaterialInterface* const* Expected = Kit.Materials.Find(Name);
   if (!Expected || !S47Lookdev::MatchesSlot(W, C, I, *Expected)) return false;
  }
  return true;
 }
 FString Semantics(AS47Web* W)
 {
  FString S;
  for (const FS47Rect& R : W->ZonesMutable(TEXT("saro")))
   S += FString::Printf(TEXT("Z%s %.9f %.9f %.9f %.9f %d;"), *R.Id,R.MinX,R.MaxX,R.MinZ,R.MaxZ,R.bEnabled);
  for (const FS47Rect& R : W->CollidersMutable(TEXT("saro")))
   S += FString::Printf(TEXT("C%s %.9f %.9f %.9f %.9f %d;"), *R.Id,R.MinX,R.MaxX,R.MinZ,R.MaxZ,R.bEnabled);
  const auto States = W->DoorStates();
  for (const FSpec& Spec : Specs) S += FString::Printf(TEXT("D%s=%d;"), Spec.Id, States.FindRef(Spec.Id));
  return S;
 }
}

bool Build(AS47Web* W)
{
 if (!W || !W->IsLoaded() || FParse::Param(FCommandLine::Get(), TEXT("S47SaroDoorDetailOff")) ||
     FParse::Param(FCommandLine::Get(), TEXT("S47PropsOff"))) return false;
 if (Installed.Contains(W)) return true;
 FInstalled Candidate; FString Why, Text;
 TSharedPtr<FJsonObject> Manifest = W->SharedManifest(); // LAG-STARTUP-20261126 (s47.startup.SharedManifest 1; null at 0: read as before)
 if (!LoadKit(Candidate.Kit, Why) || (!Manifest.IsValid() && (!FFileHelper::LoadFileToString(Text,
     *(FPaths::ProjectContentDir()/TEXT("WebData/manifest.json"))) ||
     !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Manifest) || !Manifest.IsValid())))
 {
  UE_LOG(LogTemp, Warning, TEXT("S47 door detail skipped; originals retained: %s"), *Why); return false;
 }
 const TArray<TSharedPtr<FJsonValue>>* Doors = nullptr;
 if (!Manifest->TryGetArrayField(TEXT("doors"), Doors)) return false;
 for (const FSpec& Spec : Specs)
 {
  TSharedPtr<FJsonObject> Match; int32 Count = 0;
  for (const auto& V : *Doors) if (V->AsObject().IsValid() && V->AsObject()->GetStringField(TEXT("id")) == Spec.Id)
  { Match = V->AsObject(); ++Count; }
  FDoor D;
  if (Count != 1 || !Prepare(W, Spec, Match, D, Why))
  {
   UE_LOG(LogTemp, Warning, TEXT("S47 door detail skipped; all originals retained, %s: %s"), Spec.Id, *Why); return false;
  }
  Candidate.Doors.Add(MoveTemp(D));
 }
 const FString Before = Semantics(W);
 // Every asset, material and all three original door contracts passed first.
 for (FDoor& D : Candidate.Doors)
 {
  const FString Name = TEXT("saroDoorDetail:") + D.Id;
  D.Leaf = AddMesh(W, Candidate.Kit, Name+TEXT(":leaf"), Candidate.Kit.Leaf, D.Hinge, D.LeafLocal, !D.bArchive, D.LeafNode);
  D.Frame = AddMesh(W, Candidate.Kit, Name+TEXT(":frame"), D.bArchive ? Candidate.Kit.Archive : Candidate.Kit.Service,
                    D.Parent, D.FrameLocal, false, D.FrameNode);
  for (int32 Side : {-1, 1})
  {
   UTextRenderComponent* C = NewObject<UTextRenderComponent>(W, *(Name+FString::Printf(TEXT(":label%d"),Side)));
   C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(D.Leaf.Get());
   C->SetText(FText::FromString(D.Title)); C->SetWorldSize(D.bArchive ? 3.8f : 3.5f);
   C->SetHorizontalAlignment(EHTA_Center); C->SetVerticalAlignment(EVRTA_TextCenter);
   C->SetTextRenderColor(FColor(28,35,29)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   C->SetRelativeLocation(FVector(0,Side*4.6,61.5)); C->SetRelativeRotation(FRotator(0,Side*90,0));
   W->AddInstanceComponent(C); C->RegisterComponent(); W->AdoptNode(C, D.LeafNode, Name+TEXT(":label"));
   D.Labels.Add(C);
  }
 }
 for (FDoor& D : Candidate.Doors) for (const FOld& Old : D.Old)
  Old.Comp->SetHiddenInGame(true, false); // QueryOnly/use and every original node visibility flag stay intact.
 const bool bSame = Before == Semantics(W);
 if (!bSame)
 {
  // No story setter is called here. Still retain the old renderers if a future
  // change accidentally mutates state while adding the visual children.
  for (FDoor& D : Candidate.Doors)
  {
   for (const FOld& Old : D.Old) Old.Comp->SetHiddenInGame(false,false);
   D.Leaf->SetHiddenInGame(true,true); D.Frame->SetHiddenInGame(true,true);
  }
  UE_LOG(LogTemp, Error, TEXT("S47 door detail state guard failed; original renderers restored")); return false;
 }
 Installed.Add(W, MoveTemp(Candidate));
 UE_LOG(LogTemp, Display, TEXT("S47 door detail installed: three native leaves/frames, six English plaques; original state/zones/colliders %s"), bSame?TEXT("UNCHANGED"):TEXT("FAIL"));
 return bSame;
}

bool Audit(AS47Web* W, TArray<FString>& Lines)
{
 const FInstalled* Have = W ? Installed.Find(W) : nullptr;
 if (!Have) { Lines.Add(TEXT("SARO native door detail FAIL: no installed candidate; original doors retained")); return false; }
 bool All = true;
 for (const FDoor& D : Have->Doors)
 {
  const FS47WebNode* H = W->Node(D.Hinge); const FS47WebNode* P = W->Node(D.Parent);
  const FS47WebItem* Item = W->Item(D.Inter);
  bool Pass = H && P && H->Parent == D.Parent && W->Node(D.Proxy) && Item && Item->Node == D.Proxy && W->IsDoor(D.Inter);
  Pass &= D.Leaf.IsValid() && D.Frame.IsValid();
  if (H && P && D.Leaf.IsValid() && D.Frame.IsValid())
  {
   Pass &= D.Leaf->GetAttachParent() == H->Comp.Get() && D.Frame->GetAttachParent() == P->Comp.Get() &&
    D.Leaf->GetRelativeTransform().Equals(D.LeafLocal,.001) && D.Frame->GetRelativeTransform().Equals(D.FrameLocal,.001) &&
    D.Leaf->GetStaticMesh() == Have->Kit.Leaf && D.Frame->GetStaticMesh() == (D.bArchive?Have->Kit.Archive:Have->Kit.Service) &&
    !D.Leaf->bHiddenInGame && !D.Frame->bHiddenInGame &&
    D.Leaf->IsVisible() == W->ObjAt(D.LeafNode).Shown() && D.Frame->IsVisible() == W->ObjAt(D.FrameNode).Shown() &&
    D.Leaf->GetCollisionEnabled() == ECollisionEnabled::NoCollision && D.Frame->GetCollisionEnabled() == ECollisionEnabled::NoCollision &&
    CurrentMaterials(W,D.Leaf.Get(),Have->Kit,!D.bArchive) && CurrentMaterials(W,D.Frame.Get(),Have->Kit,false);
  }
  for (const FOld& Old : D.Old)
  {
   const FS47WebNode* N = W->Node(Old.Node);
   Pass &= Old.Comp.IsValid() && N && N->Parent == D.Hinge && N->Comp.Get() == Old.Comp.Get() && N->bVis == Old.bVis;
   if (Old.Comp.IsValid()) Pass &= Old.Comp->bHiddenInGame && Old.Comp->GetCollisionEnabled() == ECollisionEnabled::QueryOnly &&
    Old.Comp->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Block && W->UsableAt(Old.Comp.Get()) == D.Inter;
  }
  Pass &= D.Labels.Num() == 2;
  for (const auto& C : D.Labels) Pass &= C.IsValid() && C->GetAttachParent() == D.Leaf.Get() &&
   C->Text.ToString() == D.Title && !C->bHiddenInGame && C->GetCollisionEnabled() == ECollisionEnabled::NoCollision;
  Lines.Add(FString::Printf(TEXT("SARO native door %s %s: hinge=%d fixedParent=%d proxy=%d item=%s state=%s; measured leaf=%s; native slots/renderer/local transforms/English plaques/query proxy checked"),
   *D.Id, Pass?TEXT("PASS"):TEXT("FAIL"), D.Hinge,D.Parent,D.Proxy,*D.Inter,W->IsDoorOpen(D.Inter)?TEXT("open"):TEXT("closed"),*D.OldBounds.ToString()));
  if (H && H->Comp.IsValid() && D.Leaf.IsValid() && D.Frame.IsValid())
  {
   Lines.Add(FString::Printf(TEXT("SARO native door %s actual hinge-local leaf bounds=%s; fixed-parent frame transform=%s; visible leaf/frame=%d/%d"),
    *D.Id,*RelativeBounds(D.Leaf.Get(),H->Comp.Get()).ToString(),*D.Frame->GetRelativeTransform().ToString(),D.Leaf->IsVisible(),D.Frame->IsVisible()));
   for (int32 I = 0; I < D.Leaf->GetNumMaterials(); ++I)
    Lines.Add(FString::Printf(TEXT("SARO native door %s leaf slot %s = %s"),*D.Id,
     *D.Leaf->GetStaticMesh()->GetStaticMaterials()[I].MaterialSlotName.ToString(),*GetPathNameSafe(D.Leaf->GetMaterial(I))));
  }
  All &= Pass;
 }
 Lines.Add(TEXT("SARO native doors: swinging, both-side use, existing-save restore and rendered fit require runtime verification"));
 return All;
}

// ---- DOORFIT2-20261125: the visitor entrance and the service door in their frames (s47.look.DoorFit, S47EastWing.cpp's switch) ----
// Both leaves are the export's own boxes (g404 under annex.exitHinge, g168 under the service door's hinge), one material each, hung
// off a hinge group that S47Web's door animation moves (SetLocal on the hinge only; the leaf's local transform is never written by
// anything else). So the fit is the leaf's own local transform: scaled and moved in the hinge's frame, the hinge, its swing, the
// door's state, its use box (exitDoor node 601, the service door's proxy) and the walking rectangles untouched; the leaf's QueryOnly
// box (the use ray answers it as the door) grows with it by under 3 %. The handles and S47SaroArrival's Blender hardware hang on the
// hinge, not on the leaf, and stay where they are. 0 puts back the export's transform.
//   visitor entrance (hinge -6.27, 5.22; swings out to the ramp): the leaf z .005...955, y 0..2.08 in a 300 mm wall opening z 0...96,
//   head 2.12, with SM_Arrival_Entrance's aluminium surround outside it (jambs' rubber at -.013 / .973, the head extrusion down to
//   2.0975, the threshold .018 high under the outer 20 mm of the leaf, through which the leaf's foot cut). Seen from inside 5 mm at
//   the jambs and 40 mm at the head (17.5 mm of sky under the extrusion); no stop. Fitted: z .003...957 (3 mm to the reveals), up to
//   2.0945 (3 mm under the extrusion, which the leaf clears on its outward swing), its foot 3 mm over the threshold; a stop inside the
//   opening (aluminium, the surround's) on the jambs and the head, lapping the leaf 15 mm 2 mm off its inner face, and the threshold
//   carried on under the leaf to the stop.
//   service door (hinge 6.06, 1.13; swings out to the yard): the leaf z .005...935, y 0..2.06 in the export's steel frame (jambs at
//   -.010 / .950, head 2.12), 15 mm at the jambs, 60 mm at the head, on the bare floor, no stop. Fitted: z -.007...947, y .014..2.117
//   (3 mm at jambs and head, 8 mm over a 6 mm saddle); a stop on the room side in the frame's paint, lapping 15 mm, 2 mm off.
namespace
{
 struct FWebFit
 {
  const TCHAR* Id; const TCHAR* Name; int32 LeafGeo; bool bArrival; // (the visitor entrance: SM_Arrival_Entrance's aluminium)
  double Z0, Z1, Y0, Y1;            // the leaf as exported, in its hinge's frame (Three metres)
  double FZ0, FZ1, FY0, FY1;        // fitted
  double X0, X1;                    // its thickness
  double JambA, JambB, Head;        // the frame's faces the leaf fits (the hinge side, the latch side, the opening's head)
  double HeadFit;                   // what the head's gap is to (the visitor entrance: the surround's extrusion under the wall's head)
  double Floor;                     // what the leaf stands over: the threshold's top or the new saddle's
  double StopSide;                  // +1 the stop on +x of the leaf, -1 on -x (the side it shuts toward)
  double OpenAngle, OpenSign;       // the swing: angle, and +1 when +z turns toward +x
  double SaddleX0, SaddleX1;        // the saddle under it (Floor high), 0 / 0: none
 };
 constexpr double WebFitGap = .003, WebStopLip = .015, WebStopClear = .002, WebStopDepth = .018;
 const FWebFit WebFits[] = {
  // (the visitor entrance opens to 80.2 degrees, the export's open matrix .16997 / .98545)
  { TEXT("exit"), TEXT("visitor entrance"), 404, true, .005, .955, 0, 2.08, .003, .957, .021, 2.0945, -.025, .025, 0, .96, 2.12, 2.0975, .018, 1, 1.39985, -1, -.005, .045 },
  { TEXT("east"), TEXT("service door"), 168, false, .005, .935, 0, 2.06, -.007, .947, .014, 2.117, -.0225, .0225, -.010, .950, 2.12, 2.12, .006, -1, HALF_PI, 1, -.08, .26 },
 };
 struct FWebFitGaps { double Hinge, Latch, Head, Bottom, StopLap; };
 FWebFitGaps WebFitGaps(const FWebFit& F, bool bOn)
 {
  const double Z0 = bOn ? F.FZ0 : F.Z0, Z1 = bOn ? F.FZ1 : F.Z1, Y0 = bOn ? F.FY0 : F.Y0, Y1 = bOn ? F.FY1 : F.Y1;
  return { Z0 - F.JambA, F.JambB - Z1, F.HeadFit - Y1, Y0 - (bOn ? F.Floor : 0.), bOn ? WebStopLip + WebFitGap - (Z0 - F.JambA) : 0. };
 }
 // the stop's pieces in the hinge's frame: min, max (x, y, z)
 TArray<FBox> WebStops(const FWebFit& F)
 {
  const double Near = F.StopSide > 0 ? F.X1 + WebStopClear : F.X0 - WebStopClear - WebStopDepth, Far = Near + WebStopDepth;
  const double Top = F.FY1 - WebStopLip;
  return { FBox(FVector(Near, F.Floor, F.JambA), FVector(Far, Top, F.JambA + WebStopLip + WebFitGap)),
           FBox(FVector(Near, F.Floor, F.JambB - WebStopLip - WebFitGap), FVector(Far, Top, F.JambB)),
           FBox(FVector(Near, Top, F.JambA), FVector(Far, F.Head, F.JambB)) };
 }
 // the fitted leaf's corners through its swing (sampled): how near it comes to the latch jamb's face and into the stop
 void WebSwing(const FWebFit& F, double& LatchClear, bool& bStopHit)
 {
  LatchClear = 1e9; bStopHit = false;
  const TArray<FBox> Stops = WebStops(F);
  for (int32 K = 0; K <= 180; ++K)
  {
   const double A = F.OpenAngle * K / 180., C = FMath::Cos(A), S = FMath::Sin(A) * F.OpenSign;
   for (const double X : { F.X0, F.X1 }) for (const double Z : { F.FZ0, F.FZ1 }) for (const double Y : { F.FY0 + .01, F.FY1 - .01 })
   {
    const FVector P(C * X + S * Z, Y, -S * X + C * Z);
    if (Z == F.FZ1) LatchClear = FMath::Min(LatchClear, F.JambB - P.Z);
    for (const FBox& B : Stops) bStopHit |= B.ExpandBy(-1e-6).IsInside(P);
   }
  }
 }
 struct FWebFitDoor { FWebFit Spec; int32 Leaf = -1, Parent = -1; FVector P0, S0; FQuat Q0; FVector FitP, FitS; TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts; };
 TMap<TWeakObjectPtr<AS47Web>, TArray<FWebFitDoor>> WebFitInstalled;
 bool WebFitOn() { static IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.DoorFit")); return !Cv || Cv->GetInt() != 0; }
 // ENTRANCE-USABLE-20261204 (s47.saro.EntranceInward, S47Web.cpp): the visitor entrance swings into the hall, through where its stop
 // stood on the inside of the opening (a stop is on the side a leaf shuts toward); its three stop pieces are not drawn then
 bool EntranceInwardOn() { static IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.saro.EntranceInward")); return Cv && Cv->GetInt() != 0; }
 void ApplyWebFit()
 {
  const bool bOn = WebFitOn(), bInward = EntranceInwardOn();
  for (auto& KV : WebFitInstalled) if (AS47Web* W = KV.Key.Get())
   for (FWebFitDoor& D : KV.Value)
   {
    W->SetLocal(D.Leaf, bOn ? D.FitP : D.P0, D.Q0, bOn ? D.FitS : D.S0);
    for (int32 Pi = 0; Pi < D.Parts.Num(); ++Pi) if (UStaticMeshComponent* C = D.Parts[Pi].Get()) C->SetHiddenInGame(!bOn || (D.Spec.bArrival && bInward && Pi < 3));
   }
 }
}

bool BuildFit(AS47Web* W)
{
 if (!W || !W->IsLoaded() || WebFitInstalled.Contains(W)) return W && WebFitInstalled.Contains(W);
 UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
 UStaticMesh* Entrance = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Signal47/Art/ArrivalEntrance/SM_Arrival_Entrance.SM_Arrival_Entrance"), nullptr, LOAD_NoWarn | LOAD_Quiet);
 UMaterialInterface* Metal = LoadObject<UMaterialInterface>(nullptr, *(Office + TEXT("Materials/M_Office_BrushedMetal.M_Office_BrushedMetal")), nullptr, LOAD_NoWarn | LOAD_Quiet);
 UMaterialInterface* Aluminium = nullptr;
 if (Entrance) for (int32 I = 0; I < Entrance->GetStaticMaterials().Num(); ++I)
  if (Entrance->GetStaticMaterials()[I].MaterialSlotName.ToString().Contains(TEXT("Aluminium"))) { Aluminium = Entrance->GetMaterial(I); break; }
 if (!Cube) return false;
 TArray<FWebFitDoor> Doors;
 for (const FWebFit& Spec : WebFits)
 {
  // the door's hinge (its one moved node), the leaf under it by its geometry, the frame's own material (the service door's)
  int32 Hinge = -1;
  for (int32 I = 0; I < W->PartCount() && Hinge < 0; ++I)
   if (const FS47WebNode* N = W->Node(I)) for (const int32 Ch : N->Children) if (const FS47WebNode* L = W->Node(Ch); L && L->Geo == Spec.LeafGeo && L->Parent == I) { Hinge = I; break; }
  const FS47WebNode* H = W->Node(Hinge); const FS47WebNode* Par = H ? W->Node(H->Parent) : nullptr;
  int32 Leaf = -1; if (H) for (const int32 Ch : H->Children) if (W->Node(Ch) && W->Node(Ch)->Geo == Spec.LeafGeo) Leaf = Ch;
  const FS47WebNode* L = W->Node(Leaf);
  UStaticMeshComponent* LeafC = L ? Cast<UStaticMeshComponent>(L->Comp.Get()) : nullptr;
  const FBox Mesh = LeafC && LeafC->GetStaticMesh() ? LeafC->GetStaticMesh()->GetBoundingBox() : FBox(ForceInit);
  // the leaf as the export has it: no rotation, no scale, its box where Spec says
  bool bOk = H && Par && Par->Comp.IsValid() && LeafC && Mesh.IsValid && L->Q.Equals(FQuat::Identity, 1e-6) && L->S.Equals(FVector::OneVector, 1e-6);
  FBox Got(ForceInit);
  if (bOk) for (int32 K = 0; K < 8; ++K)
   Got += L->P + S47Three::ToThree(FVector(K & 1 ? Mesh.Max.X : Mesh.Min.X, K & 2 ? Mesh.Max.Y : Mesh.Min.Y, K & 4 ? Mesh.Max.Z : Mesh.Min.Z));
  bOk &= bool(Got.IsValid) && FMath::IsNearlyEqual(Got.Min.Z, Spec.Z0, .0015) && FMath::IsNearlyEqual(Got.Max.Z, Spec.Z1, .0015)
   && FMath::IsNearlyEqual(Got.Min.Y, Spec.Y0, .0015) && FMath::IsNearlyEqual(Got.Max.Y, Spec.Y1, .0015)
   && FMath::IsNearlyEqual(Got.Min.X, Spec.X0, .0015) && FMath::IsNearlyEqual(Got.Max.X, Spec.X1, .0015);
  if (!bOk)
  {
   UE_LOG(LogTemp, Warning, TEXT("S47 door fit: %s not fitted, its leaf is not the export's (%s); as it was"), Spec.Name, Got.IsValid ? *Got.ToString() : TEXT("no leaf"));
   continue;
  }
  FWebFitDoor D; D.Spec = Spec; D.Leaf = Leaf; D.Parent = H->Parent; D.P0 = L->P; D.Q0 = L->Q; D.S0 = L->S;
  // p' = S p + t over the leaf's local box: its exported extent [Z0, Z1] to [FZ0, FZ1], the same for y
  const double SZ = (Spec.FZ1 - Spec.FZ0) / (Spec.Z1 - Spec.Z0), SY = (Spec.FY1 - Spec.FY0) / (Spec.Y1 - Spec.Y0);
  D.FitS = FVector(1, SY, SZ);
  D.FitP = FVector(L->P.X, Spec.FY0 - SY * (Spec.Y0 - L->P.Y), Spec.FZ0 - SZ * (Spec.Z0 - L->P.Z));
  // the stop in the frame's own finish: the surround's aluminium, or the service door's steel frame (its sibling over 2 m high)
  UMaterialInterface* Paint = Spec.bArrival ? Aluminium : nullptr;
  if (!Spec.bArrival) for (const int32 Ch : Par->Children) if (const FS47WebNode* Fr = W->Node(Ch); Fr && Ch != Hinge)
   if (auto* C = Cast<UStaticMeshComponent>(Fr->Comp.Get()); C && C->GetStaticMesh() && C->GetStaticMesh()->GetBoundingBox().GetSize().Z > 200) { Paint = C->GetMaterial(0); break; }
  if (!Paint) Paint = Metal;
  UMaterialInterface* SaddleMat = Spec.bArrival && Aluminium ? Aluminium : Metal ? Metal : Paint;
  // the pieces hang on the hinge's fixed parent: the hinge's place there (shut and open alike, only its turn changes), plus the
  // point in the hinge's frame
  auto Piece = [&](const FString& Name, const FBox& B, UMaterialInterface* Mat)
  {
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *Name);
   C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Par->Comp.Get()); C->SetStaticMesh(Cube);
   if (Mat) C->SetMaterial(0, Mat);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCastShadow(true);
   C->SetRelativeTransform(Three(H->P + B.GetCenter(), 0, B.GetSize()));
   W->AddInstanceComponent(C); C->RegisterComponent(); W->AdoptNode(C, H->Parent, Name);
   C->SetHiddenInGame(true); D.Parts.Add(C);
  };
  int32 K = 0;
  for (const FBox& B : WebStops(Spec)) Piece(FString::Printf(TEXT("saroDoorFit:%s:stop%d"), Spec.Id, K++), B, Paint);
  if (Spec.SaddleX1 > Spec.SaddleX0) Piece(FString::Printf(TEXT("saroDoorFit:%s:saddle"), Spec.Id), FBox(FVector(Spec.SaddleX0, 0, Spec.JambA), FVector(Spec.SaddleX1, Spec.Floor, Spec.JambB)), SaddleMat);
  Doors.Add(MoveTemp(D));
 }
 if (Doors.IsEmpty()) return false;
 WebFitInstalled.Add(W, MoveTemp(Doors));
 static bool bHooked = false;
 if (!bHooked)
  if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.DoorFit")))
  { bHooked = true; Cv->OnChangedDelegate().AddLambda([](IConsoleVariable*) { ApplyWebFit(); }); }
 static bool bHookedInward = false; // ENTRANCE-USABLE-20261204
 if (!bHookedInward)
  if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.saro.EntranceInward")))
  { bHookedInward = true; Cv->OnChangedDelegate().AddLambda([](IConsoleVariable*) { ApplyWebFit(); }); }
 ApplyWebFit();
 UE_LOG(LogTemp, Display, TEXT("S47 door fit: %d of %d export doors fitted (the visitor entrance, the service door); s47.look.DoorFit %d"), WebFitInstalled[W].Num(), int32(UE_ARRAY_COUNT(WebFits)), int32(WebFitOn()));
 return true;
}

bool FitSelfTest(TArray<FString>& Lines)
{
 bool bAll = true;
 for (const FWebFit& F : WebFits)
 {
  const FWebFitGaps G = WebFitGaps(F, true), Was = WebFitGaps(F, false);
  double LatchClear = 0; bool bStopHit = true; WebSwing(F, LatchClear, bStopHit);
  auto Gap = [](double V) { return V >= .002 - 1e-9 && V <= .005 + 1e-9; };
  const bool bOk = Gap(G.Hinge) && Gap(G.Latch) && Gap(G.Head) && G.Bottom >= .002 - 1e-9 && G.Bottom <= .010 + 1e-9
   && G.StopLap >= .010 && !bStopHit && LatchClear > 0 && (Was.Hinge > .004 || Was.Head > .006) && F.FZ1 - F.FZ0 < F.JambB - F.JambA && F.FY1 < F.Head;
  bAll &= bOk;
  Lines.Add(FString::Printf(TEXT("SARO door fit %s %s: %.1f mm at the hinge, %.1f at the latch, %.1f at the head, %.1f over the floor, a stop lapping %.0f mm; the swing %s the stop and %.1f mm clear of the latch jamb (before %.1f / %.1f / %.1f mm, no stop)"),
   F.Name, bOk ? TEXT("PASS") : TEXT("FAIL"), G.Hinge * 1000, G.Latch * 1000, G.Head * 1000, G.Bottom * 1000, G.StopLap * 1000, bStopHit ? TEXT("hits") : TEXT("clears"), LatchClear * 1000,
   Was.Hinge * 1000, Was.Latch * 1000, Was.Head * 1000));
 }
 return bAll;
}
}
