#include "S47Office.h"
#include "S47CountyMap.h"
#include "S47TextCritic.h"
#include "S47SaroFixes.h"
#include "S47Evening.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Inter.h"
#include "S47Kit.h"
#include "S47SaroInterior.h"
#include "S47SaroInside.h"
#include "S47SaroDoorDetail.h"
#include "S47OfficeOwned.h"
#include "S47OfficePapers.h"
#include "S47Props.h"
#include "SS47Dev.h"
#include "SS47DevMenu.h"
#include "S47OfficeTv.h"
#include "S47OfficeWindow.h"
#include "S47Sky.h"
#include "S47Main.h"
#include "S47RoomLights.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WorldLayer.h"
#include "S47OptionalMeshPart.h"
#include "Engine/Level.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/MessageDialog.h"
#if WITH_EDITOR
#include "Editor.h"
#endif
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "Components/BoxComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "StaticMeshResources.h"
#include "RenderUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Office, Log, All);

namespace
{
 constexpr double FrontOffset = .50;
 constexpr double HingeX = -.03, HingeZ = 6.70 + FrontOffset, LeafWidth = 1.0;
 // Reserve the actual inward quarter-turn and the two leaf end positions for
 // the player's capsule. The doorway restore strip has a different purpose.
 bool InDoorSweep(const FVector& P, double Radius)
 {
  const double X = P.X - HingeX, Z = P.Z - HingeZ;
  const double Margin = Radius + .075; // leaf, handle and a small body clearance
  if (X >= 0 && Z >= 0 && X * X + Z * Z <= FMath::Square(LeafWidth + Margin)) return true;
  const double ClosedX = FMath::Clamp(X, 0., LeafWidth);
  const double OpenZ = FMath::Clamp(Z, 0., LeafWidth);
  return FMath::Square(X - ClosedX) + Z * Z <= Margin * Margin ||
   X * X + FMath::Square(Z - OpenZ) <= Margin * Margin;
 }
 struct FPortalPatch
 {
  UStaticMeshComponent* Comp = nullptr;
  UStaticMesh* Cut = nullptr;
  int32 Partition = 0, Skirting = 0, Door = 0;
  bool bHide = false;
 };
 bool InBox(const FVector& P, double X0, double X1, double Y0, double Y1, double Z0, double Z1)
 { return P.X >= X0 && P.X <= X1 && P.Y >= Y0 && P.Y <= Y1 && P.Z >= Z0 && P.Z <= Z1; }
 bool PartitionTriangle(const FVector& A, const FVector& B, const FVector& C)
 {
  auto In = [](const FVector& P) { return InBox(P, -3.406, 2.006, -.006, 2.806, 6.597, 6.806); };
  return In(A) && In(B) && In(C) && FMath::Max3(A.X, B.X, C.X) - FMath::Min3(A.X, B.X, C.X) > 5.3;
 }
 bool SkirtingTriangle(const FVector& A, const FVector& B, const FVector& C)
 {
  auto In = [](const FVector& P) { return InBox(P, -3.406, 2.006, -.006, .106, 6.569, 6.601); };
  return In(A) && In(B) && In(C) && FMath::Max3(A.X, B.X, C.X) - FMath::Min3(A.X, B.X, C.X) > 5.3;
 }
 // ART-01: finished paper artwork from ArtSource (Tools/documentprops/surfaces.json).
 // The art is a separate plane above each existing paper; the paper keeps its object
 // name, interaction ID and document mapping. Without the texture the old paper stays.
 struct FDocumentArt { const TCHAR* Object; const TCHAR* Asset; double Width, Depth; };
 const FDocumentArt DocumentArt[] = {
  {TEXT("office:fieldFolder"), TEXT("T_Doc_DaleFolder"), .24, .32},
  {TEXT("office:workingIndex"), TEXT("T_Doc_DaleIndex"), .225, .30},
  {TEXT("office:clippings"), TEXT("T_Doc_DaleClippings"), .255, .34},
  {TEXT("office:foldedNote"), TEXT("T_Doc_DaleNote"), .15, .20},
  {TEXT("office:contactCard"), TEXT("T_Doc_DaleContact"), .16, .12},
  {TEXT("office:deskForms"), TEXT("T_Doc_ServiceForm"), .20, .30}
 };
 struct FResearchArt
 {
  const TCHAR* Name; const TCHAR* Texture; FVector At;
  double Width, Height, Roll, U0, V0, U1, V1;
 };
 const FResearchArt ResearchArt[] = {
#include "S47OfficeResearchData.inl"
 };
 // UV rows (u' = a*u + b*v + c) for /Engine/BasicShapes/Plane. Its measured corners give
 // u = (x + 50) / 100 and v = (y + 50) / 100 in UE cm. A reader facing +UE Y has -X on the
 // right, so the image runs u' = 1 - u, and its top row (v' = 0) lies at the far +Y edge.
 const FLinearColor DocumentMapU(-1, 0, 1, 0), DocumentMapV(0, -1, 1, 0);
 UTexture2D* DocumentTexture(const TCHAR* Asset)
 { return LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Signal47/Art/Documents/%s.%s"), Asset, Asset)); }
 bool OldDoorPoint(const FVector& P) { return InBox(P, -.04, .94, -.01, 2.061, 6.499, 6.60); }
 // The immutable Annex export merges the closed Operations door with unrelated geometry.
 // Retire only its exact leaf/handle/sign, wide partition/painted faces and low skirting.
 // The unchanged end caps lie outside the new aperture. Keep every other
 // vertex, UV, normal, material slot and ray tracing resource, as in SaroArrival's sign patch.
 bool PreparePortal(AS47Web* W, UStaticMeshComponent* Comp, FPortalPatch& Out)
 {
  UStaticMesh* Original = Comp ? Comp->GetStaticMesh() : nullptr;
  if (!Original || !Original->bAllowCPUAccess || !Original->GetRenderData() || Original->GetRenderData()->LODResources.Num() != 1) return false;
  const FStaticMeshLODResources& Src = Original->GetRenderData()->LODResources[0];
  const FStaticMeshVertexBuffers& Buffers = Src.VertexBuffers;
  if (!Buffers.PositionVertexBuffer.GetVertexData() || !Buffers.StaticMeshVertexBuffer.GetTangentData() || !Buffers.StaticMeshVertexBuffer.GetTexCoordData() || Src.IndexBuffer.GetIndexDataSize() == 0) return false;
  TArray<uint32> Old, Keep; Src.IndexBuffer.GetCopy(Old); Keep.Reserve(Old.Num());
  TArray<FStaticMeshSection> Sections; int32 Partition = 0, Skirting = 0, Door = 0;
  auto Point = [&](uint32 Idx) { return S47Three::ToThree(Comp->GetComponentTransform().TransformPosition(FVector(Buffers.PositionVertexBuffer.VertexPosition(Idx)))); };
  for (const FStaticMeshSection& Section : Src.Sections)
  {
   FStaticMeshSection Copy = Section; Copy.FirstIndex = Keep.Num(); Copy.NumTriangles = 0;
   for (uint32 Index = Section.FirstIndex; Index < Section.FirstIndex + Section.NumTriangles * 3; Index += 3)
   {
    if (Index + 2 >= uint32(Old.Num())) return false;
    const uint32 Aidx = Old[Index], Bidx = Old[Index + 1], Cidx = Old[Index + 2];
    if (FMath::Max3(Aidx, Bidx, Cidx) >= Buffers.PositionVertexBuffer.GetNumVertices()) return false;
    const FVector A = Point(Aidx), B = Point(Bidx), C = Point(Cidx);
    if (SkirtingTriangle(A, B, C)) { ++Skirting; continue; }
    if (PartitionTriangle(A, B, C)) { ++Partition; continue; }
    if (OldDoorPoint(A) && OldDoorPoint(B) && OldDoorPoint(C)) { ++Door; continue; }
    Keep.Append({Aidx, Bidx, Cidx}); ++Copy.NumTriangles;
   }
   if (Copy.NumTriangles) Sections.Add(Copy);
  }
  if (!Partition && !Skirting && !Door) return false;
  Out.Comp = Comp; Out.Partition = Partition; Out.Skirting = Skirting; Out.Door = Door;
  if (Keep.IsEmpty()) { Out.bHide = true; return true; }
  UStaticMesh* Cut = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
  Cut->bAllowCPUAccess = true; Cut->NeverStream = true; Cut->GetStaticMaterials() = Original->GetStaticMaterials(); Cut->bSupportRayTracing = true;
  auto Data = MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
  Data->Bounds = Original->GetRenderData()->Bounds; Data->ScreenSize[0].Default = 1;
  Data->NumInlinedLODs = 1; Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
  FStaticMeshLODResources& Dst = Data->LODResources[0]; Dst.Sections.Append(Sections);
  Dst.VertexBuffers.PositionVertexBuffer.Init(Buffers.PositionVertexBuffer, true);
  auto& Tangents = Dst.VertexBuffers.StaticMeshVertexBuffer;
  Tangents.SetUseHighPrecisionTangentBasis(Buffers.StaticMeshVertexBuffer.GetUseHighPrecisionTangentBasis());
  Tangents.SetUseFullPrecisionUVs(Buffers.StaticMeshVertexBuffer.GetUseFullPrecisionUVs());
  Tangents.Init(Buffers.StaticMeshVertexBuffer.GetNumVertices(), Buffers.StaticMeshVertexBuffer.GetNumTexCoords(), true);
  for (uint32 Vertex = 0; Vertex < Buffers.StaticMeshVertexBuffer.GetNumVertices(); ++Vertex)
  {
   Tangents.SetVertexTangents(Vertex, FVector3f(Buffers.StaticMeshVertexBuffer.VertexTangentX(Vertex)), Buffers.StaticMeshVertexBuffer.VertexTangentY(Vertex), FVector3f(Buffers.StaticMeshVertexBuffer.VertexTangentZ(Vertex)));
   for (uint32 UV = 0; UV < Buffers.StaticMeshVertexBuffer.GetNumTexCoords(); ++UV) Tangents.SetVertexUV(Vertex, UV, Buffers.StaticMeshVertexBuffer.GetVertexUV(Vertex, UV));
  }
  const uint32 Colors = Buffers.ColorVertexBuffer.GetNumVertices();
  if (Colors)
  {
   if (!Buffers.ColorVertexBuffer.GetVertexData()) return false;
   Dst.VertexBuffers.ColorVertexBuffer.Init(Colors, true);
   for (uint32 Vertex = 0; Vertex < Colors; ++Vertex) Dst.VertexBuffers.ColorVertexBuffer.VertexColor(Vertex) = Buffers.ColorVertexBuffer.VertexColor(Vertex);
  }
  Dst.bHasColorVertexData = Colors > 0; Dst.bBuffersInlined = true; Dst.bIsOptionalLOD = false;
  Dst.SourceMeshBounds = Data->Bounds; Dst.MaxDeviation = 0;
  // The window clips this transient portal mesh next. Retain its actual index
  // array after RHI upload in cooked builds, as well as the asset-level flag.
  Dst.IndexBuffer.TrySetAllowCPUAccess(true);
  Dst.IndexBuffer.SetIndices(Keep, EIndexBufferStride::Force32Bit);
  bool bInitRayTracing = Cut->bSupportRayTracing;
#if !WITH_EDITOR
  bInitRayTracing = bInitRayTracing && IsRayTracingAllowed();
#endif
  if (bInitRayTracing) Data->InitializeRayTracingRepresentationFromRenderingLODs();
  Cut->SetRenderData(MoveTemp(Data)); Cut->SetExtendedBounds(Original->GetBounds()); Out.Cut = Cut; return true;
 }
 FTransform Transform(const FVector& At, double Yaw = 0)
 {
  double Matrix[16]; S47Three::Compose(At, S47Three::Euler(0, Yaw, 0), FVector::OneVector, Matrix); return S47Three::MatToUE(Matrix);
 }
 constexpr const TCHAR* DaleDeskPath = TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_PI_TankerDesk.retro_office_props_PI_TankerDesk");
 bool MaskedOfficePart(AS47Web* W, AS47OptionalMeshPart* Part, UStaticMeshComponent* Component)
 {
  // Mirror the masked component requirements of ClaimOfficePart without changing the lease.
  FCollisionResponseContainer Channels(ECR_Ignore);
  Channels.SetResponse(ECC_Visibility, ECR_Block);
  if (!Part->IsHidden() || Part->GetActorEnableCollision() || !Part->bBlockVisibility
      || !Component->IsRegistered() || Component->GetOwner() != Part || Component->GetAttachParent() != Part->GetRootComponent()
      || !Component->GetRelativeTransform().Equals(FTransform::Identity, .0001)
      || Component->GetCollisionObjectType() != ECC_WorldDynamic || Component->Mobility != EComponentMobility::Movable
      || Component->bHiddenInGame || !Component->GetVisibleFlag()
      || Component->BodyInstance.GetCollisionEnabled(false) != ECollisionEnabled::QueryOnly
      || Component->GetCollisionResponseToChannels() != Channels || W->NodeOf(Component) != INDEX_NONE) return false;
  return true;
 }

 // The three mesh actors are required together. Observe without loading,
 // unmasking or adopting anything until all desk and room checks pass.
 struct FDaleDressing
 {
  struct FPiece
  {
   const TCHAR* Id;
   const TCHAR* Asset;
   FName Tag = FName(*(FString(TEXT("S47SaroPart.dale.")) + Id));
   AS47OptionalMeshPart* Part = nullptr;
  };
  FPiece Pieces[3] = {
   {TEXT("dale-dressing-fixed"), TEXT("DressingFixed")},
   {TEXT("dale-desk-accessories"), TEXT("DeskAccessories")},
   {TEXT("dale-desk-cable"), TEXT("DeskCable")}
  };
  const AActor* Marker = nullptr;
  static constexpr const TCHAR* Base = TEXT("/Game/Signal47/Art/Office/DeskParts/");
  bool Observe(AActor* A, bool Here)
  {
   for (FName Tag : A->Tags)
    if (Tag == TEXT("S47Schema.DaleDressing1"))
    {
     if (!Here || Marker || !A->ActorHasTag(TEXT("S47Schema.DaleDesk1"))) return false;
     Marker = A;
    }
   for (FPiece& Piece : Pieces)
    if (A->ActorHasTag(Piece.Tag))
    {
     if (!Here || Piece.Part || A->Tags.Num() != 1 || !A->IsA<AS47OptionalMeshPart>()) return false;
     Piece.Part = Cast<AS47OptionalMeshPart>(A);
     return true;
    }
   const auto* Other = Cast<AS47OptionalMeshPart>(A);
   return !Other || !Other->GetPlacementMeshPath().StartsWith(Base);
  }

  bool Validate(AS47Web* W, double Dy) const
  {
   if (!FMath::IsFinite(Dy) || Dy < 0. || Dy > 2.) return false;
   const int32 Code = FMath::RoundToInt(Dy * 1000.);
   if (Marker && ((Dy > 0. && Code == 0) || FMath::Abs(Dy - Code * .001) > .00001)) return false;
   for (int32 I = 0; I < 3; ++I)
   {
    const FPiece& Piece = Pieces[I];
    auto* Part = Piece.Part;
    if (!Marker) { if (Part) return false; continue; }
    const FString Name = FString(TEXT("SM_Office_")) + Piece.Asset +
     (I == 2 && Code ? FString::Printf(TEXT("_Y%04d"), Code) : FString());
    const FString Path = FString(Base) + Name + TEXT(".") + Name;
    const FTransform Pose(FVector(0., I == 1 ? Dy : 0., 0.));
    if (!IsValid(Part) || Part->GetWorld() != W->GetWorld() || Part->GetLevel() != W->SaroLayer->Get()
        || Part->IsEditorOnly() || !IsValid(Part->GetRootComponent()) || Part->GetRootComponent()->GetAttachParent()
        || Part->GetPlacementMeshPath() != Path || !Part->GetActorTransform().Equals(Pose, .00001)) return false;
    auto* C = Part->StaticMeshComponent.Get();
    auto* Model = Part->Mesh.Get();
    if (!IsValid(C) || !IsValid(Model) || Model->GetPathName() != Path || C->GetStaticMesh() != Model
        || !MaskedOfficePart(W, Part, C) || C->GetComponentTransform().ContainsNaN()
        || !C->GetComponentTransform().Equals(Pose, .00001) || C->CastShadow != Part->bCastShadow
        || !C->GetNumMaterials() || Part->Materials.Num() > C->GetNumMaterials()) return false;
    for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
     if (!IsValid(C->GetMaterial(Slot)) || (Part->Materials.IsValidIndex(Slot) && !Part->Materials[Slot].IsNull()
         && Part->Materials[Slot].Get() != C->GetMaterial(Slot))) return false;
   }
   return true;
  }
 };
 // The level supplies the desk and nine independently editable props.
 // Only the use surfaces, walking footprint and task lighting are composed here.
 bool ResolveDaleDesk(AS47Web* W, UStaticMesh* Expected, UStaticMeshComponent*& Out, FVector& Delta, FDaleDressing& Set)
 {
  Out = nullptr;
  Delta = FVector::ZeroVector;
  ULevel* Level = W->SaroLayer ? W->SaroLayer->Get() : nullptr;
  const bool Audit = FParse::Param(FCommandLine::Get(), TEXT("S47DaleDeskAudit"));
  const FName Key(TEXT("S47SaroPart.dale.dale-worktable"));
  const FName Schema(TEXT("S47Schema.DaleDesk1"));
  // A rejected borrowed level, or a copy on Main, must not look like an old runtime-only world.
  if (!W->GetWorld()) return false;
  for (const ULevel* Other : W->GetWorld()->GetLevels())
   if (IsValid(Other) && Other != Level)
    for (AActor* A : Other->Actors)
     if (IsValid(A) && (A->ActorHasTag(Schema) || A->ActorHasTag(Key) || !Set.Observe(A, false))) return false;
  // Main / CountyE requires the split even if the marker and all three owners were deleted.
  const bool bCountyMain = S47CountyMap::IsCountyE(W->GetWorld())
      || UWorld::RemovePIEPrefix(W->GetWorld()->GetOutermost()->GetName()) == S47CountyMap::Main;
  if (!Level) return !Audit && !bCountyMain;
  bool bDeclared = false;
  AActor* Owner = nullptr;
  for (AActor* Actor : Level->Actors)
  {
   if (!IsValid(Actor)) continue;
   if (!Set.Observe(Actor, true)) return false;
   for (FName Tag : Actor->Tags)
    if (Tag == Schema)
    {
     if (bDeclared || !Actor->IsA<ATargetPoint>() || Actor->IsEditorOnly()
         || !Actor->ActorHasTag(TEXT("S47Baked.SARO_Observatory"))) return false;
     bDeclared = true;
    }
   if (Actor->ActorHasTag(Key))
   {
    if (Owner) return false;
    Owner = Actor;
   }
   else if (const auto* Other = Cast<AS47OptionalMeshPart>(Actor))
   {
    // Refuse an untagged copy instead of drawing two desks at this site.
    if (FVector::Dist(Actor->GetActorLocation(), FVector(37.,973.,1.)) < 3.
        && Other->GetPlacementMeshPath() == DaleDeskPath) return false;
   }
  }
  if (bCountyMain && !Set.Marker)
  {
   UE_LOG(LogS47Office, Error, TEXT("S47: Main requires S47Schema.DaleDressing1 and all three DeskParts in SARO_Observatory."));
   return false;
  }
  if (!Owner) return !Audit && !bDeclared && Set.Validate(W, 0.); // 630 and earlier.
  auto* Part = Cast<AS47OptionalMeshPart>(Owner);
  if (!Part || Part->Tags.Num() != 1 || Part->IsEditorOnly() || !Part->GetRootComponent()
      || Part->GetRootComponent()->GetAttachParent() || Part->GetPlacementMeshPath() != DaleDeskPath) return false;
  if (!Expected) Expected = Part->Mesh.Get(); // Preflight never loads or claims an asset.
  auto* Component = Part->StaticMeshComponent.Get();
  if (!IsValid(Expected) || Part->Mesh.Get() != Expected || !IsValid(Component)) return false;
  if (!MaskedOfficePart(W, Part, Component)) return false;
  if (Component->GetStaticMesh() != Expected || Component->GetNumMaterials() != 1
      || !IsValid(Component->GetMaterial(0)) || Part->Materials.Num() > 1
      || (Part->Materials.Num() && !Part->Materials[0].IsNull() && Part->Materials[0].Get() != Component->GetMaterial(0))) return false;
  const FTransform& T = Component->GetComponentTransform();
  const double Dy = T.GetLocation().Y - 973.;
  if (T.ContainsNaN() || Dy < 0. || Dy > 2. || !T.Equals(Transform(FVector(.37, .01, 9.73 + Dy * .01), PI), .00001)) return false;
  // Props::Build has already claimed the optional actors. Never translate their
  // components a second time. A missing package can stay absent on this machine.
  struct FItem { const TCHAR* Suffix; double Y; };
  const FItem Items[] = {
   {TEXT("pending-paper-bundle"),1003.7}, {TEXT("pending-folder"),1003.7}, {TEXT("used-stapler"),1005.3},
   {TEXT("telephone"),1001.5}, {TEXT("typewriter"),995.}, {TEXT("pending-overflow"),1003.3},
   {TEXT("pending-notebook"),1002.6}, {TEXT("pending-loose-sheet"),1002.}, {TEXT("working-pen"),978.}
  };
  for (const auto& Item : Items)
  {
   const FString Prop = FString(TEXT("dale-desk-")) + Item.Suffix;
   const FName Tag(*(TEXT("S47SaroPart.dale.") + Prop));
   const AS47OptionalMeshPart* Placement = nullptr;
   for (const AActor* Actor : Level->Actors)
    if (IsValid(Actor) && Actor->ActorHasTag(Tag))
    {
     if (Placement || Actor->Tags.Num() != 1 || !Actor->IsA<AS47OptionalMeshPart>()) return false;
     Placement = Cast<AS47OptionalMeshPart>(Actor);
    }
   if (!Placement || Placement->IsEditorOnly() || !Placement->GetRootComponent() || Placement->GetRootComponent()->GetAttachParent()
       || Placement->GetActorTransform().ContainsNaN()) return false;
   const auto* Active = AS47Props::PlacedMesh(Prop);
   if (Active && (Active->GetOwner() != Placement || Placement->StaticMeshComponent.Get() != Active
       || !Active->IsRegistered() || W->NodeOf(Active) == INDEX_NONE)) return false;
   // For the first group placement preserve X, height, angle and material edits.
   // Verify the saved root even if this machine lacks the optional model.
   if (FMath::Abs(Placement->GetActorLocation().Y - (Item.Y + Dy)) > .001
       || (Audit && !Active)
       || (Active && !Active->GetComponentLocation().Equals(Placement->GetActorLocation(), .001))) return false;
  }
  if (!Set.Validate(W, Dy)) return false;
  Out = Component;
  Delta.Z = Dy * .01;
  return true;
 }
}

namespace S47OfficeLocal
{
 TAutoConsoleVariable<int32> CVarKeyInDresser(TEXT("s47.saro.KeyInDresser"), 1,
  TEXT("KEY-DRESSER-20261125 (Tom: the corridor is narrow): 1 (the default): no service cabinet in the SARO hall; Dale's tagged spare lies on the hall dresser's top beside the walkie, taken as the old key was. 0: as before (PT-HALL's service cabinet with its drawer in the hall). Read when the office is built."));
 const TCHAR* const DresserPackage = TEXT("/Game/Licensed/Models/dresser/StaticMeshes/dresser");
}
bool FS47Office::KeyInDresserOn() { return S47OfficeLocal::CVarKeyInDresser.GetValueOnAnyThread() != 0; }

struct FS47Office::FVisual
{
 FS47Obj Root, Leaf;
 TMap<FString, FS47Obj> Objects;
 TArray<TPair<FS47Obj, FVector>> DrawerParts;
 TArray<FS47Obj> KeyParts;
 // KEY-DRESSER-20261125: the spare on the hall dresser (no cabinet, no drawer); placed from the dresser's bounds once the props are in.
 bool bKeyOnDresser = false, bKeyPlaced = false;
 double KeyRetry = 0;
 // ENTRANCE-USABLE-20261204: the hidden pick box over the key and its tag on the dresser (answers the use ray as office:key)
 FS47Obj KeyPick;
 TWeakObjectPtr<UBoxComponent> KeyPickBox;
 TWeakObjectPtr<URectLightComponent> Light, TaskLight, DeskBounce, WindowLight;
 bool bRecoverLegacyPose = false, bRestoredCurrentLayout = false;
 bool bMigrationFailed = false;
 bool bOwnedPreparing = false, bOwnedFootprint = false;
 double OwnedRetryWait = 0;
 // ART-01 sheets: paper object name, its art plane and the bound texture.
 struct FSheet { FString Paper; FS47Obj PaperObj, Art; TWeakObjectPtr<UTexture2D> Texture; };
 TArray<FSheet> Sheets;
 struct FReference { FString Name; FS47Obj Surface; TWeakObjectPtr<UTexture2D> Texture; };
 TArray<FReference> References;
 // TV-SCHEDULE-20261109: Dale's set on the shelf, on the late station (S47OfficeTv.h).
 TUniquePtr<FS47OfficeTv> Tv;
};

bool FS47Office::CheckDeskStartup(AS47Web* Web, bool bRoomFailed)
{
 UStaticMeshComponent* Desk = nullptr;
 FVector Delta;
 if (bRoomFailed && !Web) return true; // No Operations room in a world without a Web.
 FDaleDressing Set;
 if (Web && ResolveDaleDesk(Web, nullptr, Desk, Delta, Set) && !(bRoomFailed && Desk)) return true;
 const TCHAR* Reason = bRoomFailed ? TEXT("Operations failed to bind the desk or room.")
     : TEXT("Invalid Operations desk group or split dressing.");
 UE_LOG(LogS47Office, Error, TEXT("S47: SARO placement rejected: %s Check dale-worktable and all nine desk props."), Reason);
 if (!FApp::IsUnattended() && !IsRunningCommandlet())
  FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(FString::Printf(
   TEXT("Cannot start SARO. %s Check dale-worktable and all nine desktop objects in SARO_Observatory. Move the group together (Y +0 to +2 cm)."), Reason)));
#if WITH_EDITOR
 if (GIsEditor)
 {
  if (GEditor && Web && Web->GetWorld() && Web->GetWorld()->WorldType == EWorldType::PIE)
   GEditor->RequestEndPlayMap();
  return false;
 }
#endif
 FPlatformMisc::RequestExitWithStatus(false, 1);
 return false;
}

FS47Office::FS47Office(US47Main* InM) : Visual(MakeUnique<FVisual>()), M(InM) {}
FS47Office::~FS47Office() = default;

void FS47Office::Init()
{
 if (bBuilt || !M || !M->Web || !M->Inter || !M->Web->IsLoaded()) return;
 bBuilt = true;
 AS47Web* W = M->Web; const int32 Parent = W->Handle(TEXT("annex.group"));
 const FS47WebNode* ParentNode = W->Node(Parent); USceneComponent* ParentComp = ParentNode ? ParentNode->Comp.Get() : nullptr;
 UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
 UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 auto Authored = [](const TCHAR* Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Signal47/Art/Office/%s.%s"), Name, Name)); };
 // Unreal art revision: use the existing authored PBR furniture instead of
 // another layer of details over the simple procedural desk and chair.
 UStaticMesh* Desk = LoadObject<UStaticMesh>(nullptr, DaleDeskPath);
 const TCHAR* ChairPackage = TEXT("/Game/Licensed/DaleRealism/SM_Dale_Chair_H31");
 UStaticMesh* Chair = FPackageName::DoesPackageExist(ChairPackage)
  ? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Licensed/DaleRealism/SM_Dale_Chair_H31.SM_Dale_Chair_H31"))
  : LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_PI_OfficeChair.retro_office_props_PI_OfficeChair"));
 UStaticMesh* Room = Authored(TEXT("SM_Office_Room"));
 FDaleDressing Set;
 UStaticMeshComponent* PlacedDesk = nullptr;
 FVector DeskOffset;
 if (!ResolveDaleDesk(W, Desk, PlacedDesk, DeskOffset, Set))
 {
  UE_LOG(LogS47Office, Error, TEXT("S47: inconsistent Operations desk or split dressing"));
  return;
 }
 UStaticMesh* Dressing = Set.Marker ? nullptr : Authored(TEXT("SM_Office_Dressing"));
 UStaticMesh* Door = Authored(TEXT("SM_Office_Door"));
 UStaticMesh* Cabinet = Authored(TEXT("SM_Office_ServiceCabinet"));
 UStaticMesh* Drawer = Authored(TEXT("SM_Office_ServiceDrawer"));
 UStaticMesh* Spare = Authored(TEXT("SM_Office_SpareKey"));
 UStaticMesh* Lamp = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_PI_DeskLamp.retro_office_props_PI_DeskLamp"));
 UStaticMesh* TV = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Kelvora/SM_Kelvora_TV.SM_Kelvora_TV"));
 if (!ParentComp || !Cube || !Base || !Desk || !Chair || !Lamp || !TV || !Room || (!Set.Marker && !Dressing) || !Door || !Cabinet || !Drawer || !Spare)
 { UE_LOG(LogS47Office, Error, TEXT("S47: office unavailable: existing annex or owned office assets absent; original partition retained")); return; }
 TArray<FPortalPatch> Patches; int32 PartitionCount = 0, SkirtingCount = 0, DoorCount = 0; const int32 OriginalNodes = W->PartCount();
 auto Under = [W, Parent](int32 Node)
 {
  for (; Node >= 0;) { if (Node == Parent) return true; const FS47WebNode* N = W->Node(Node); if (!N) break; Node = N->Parent; } return false;
 };
 for (int32 Node = 0; Node < OriginalNodes; ++Node)
 {
  const FS47WebNode* N = W->Node(Node); if (!N || !Under(Node) || N->Geo == 402 || N->Geo < 0) continue;
  UStaticMeshComponent* Comp = Cast<UStaticMeshComponent>(N->Comp.Get()); if (!Comp || !Comp->GetStaticMesh()) continue;
  // Bound the scan before requiring CPU data from any unrelated imported furniture.
  const FBox Box = W->ObjAt(Node).WorldBox();
  if (!Box.IsValid || Box.Max.X < -3.41 || Box.Min.X > 2.01 || Box.Max.Z < 6.49 || Box.Min.Z > 6.81) continue;
  FPortalPatch Patch; if (PreparePortal(W, Comp, Patch)) { PartitionCount += Patch.Partition; SkirtingCount += Patch.Skirting; DoorCount += Patch.Door; Patches.Add(Patch); }
 }
 if (PartitionCount != 10 || SkirtingCount != 8 || DoorCount != 26)
 { UE_LOG(LogS47Office, Error, TEXT("S47: office exact portal rejected partition=%d/10 skirting=%d/8 oldDoor=%d/26; original retained"), PartitionCount, SkirtingCount, DoorCount); return; }
 auto Material = [W, Base](uint32 Color, float Roughness = .8f, float Metalness = 0.f)
 {
  UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, W);
  Mat->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Color)); Mat->SetScalarParameterValue(TEXT("NativeLighting"), 1);
  Mat->SetScalarParameterValue(TEXT("Roughness"), Roughness); Mat->SetScalarParameterValue(TEXT("Metalness"), Metalness); Mat->SetScalarParameterValue(TEXT("EmissivePower"), 0); return Mat;
 };
 UMaterialInterface* Wall = Material(0xa8a48c), *Green = Material(0x718073), *Wood = Material(0x56432c), *Steel = Material(0x4d5553, .6, .45), *Paper = Material(0xd5c9a6), *Kraft = Material(0x9c895e), *Ink = Material(0x182620);
 if (PlacedDesk && W->SaroLayer->ClaimOfficePart(W, TEXT("dale-worktable"), FS47WorldLayer::EOfficeGroup::Dale) != PlacedDesk)
 {
  UE_LOG(LogS47Office, Error, TEXT("S47: inconsistent Operations desk group, check the desk and nine desktop placements"));
  return;
 }
 UBoxComponent* Group = NewObject<UBoxComponent>(W, TEXT("OperationsRoomRoot")); Group->SetMobility(EComponentMobility::Movable);
 Group->SetupAttachment(ParentComp); Group->SetCollisionEnabled(ECollisionEnabled::NoCollision); Group->SetBoxExtent(FVector(1)); Group->RegisterComponent();
 Visual->Root = W->ObjAt(W->AdoptNode(Group, Parent, TEXT("operations:room")));
 const int32 Root = Visual->Root.I;
 auto Mesh = [&](const FString& Name, UStaticMesh* Asset, const FVector& At, const FVector& Scale, UMaterialInterface* Mat, double Yaw = 0, int32 Attach = -1)
 {
  const int32 Owner = Attach >= 0 ? Attach : Root; const FS47WebNode* N = W->Node(Owner);
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *Name); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(N->Comp.Get()); C->SetStaticMesh(Asset);
  if (Mat) C->SetMaterial(0, Mat); C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
  C->RegisterComponent(); C->SetWorldTransform(Transform(At, Yaw)); C->SetWorldScale3D(S47Three::DirToUE(Scale));
  FS47Obj Obj = W->ObjAt(W->AdoptNode(C, Owner, Name)); Obj.SetScale(Scale); Obj.SetRotation(FVector(0, Yaw, 0)); return Obj;
 };
 auto Box = [&](const FString& Name, const FVector& At, const FVector& Size, UMaterialInterface* Mat) { return Mesh(Name, Cube, At, Size, Mat); };
 auto Label = [&](const FString& Name, const FString& Text, const FVector& At, double Yaw, float Size = 4.f, int32 Attach = -1)
 {
  const int32 Owner = Attach >= 0 ? Attach : Root; const FS47WebNode* N = W->Node(Owner);
  UTextRenderComponent* C = NewObject<UTextRenderComponent>(W, *Name); C->SetupAttachment(N->Comp.Get()); C->SetMobility(EComponentMobility::Movable);
  C->SetText(FText::FromString(Text)); C->SetWorldSize(Size); C->SetHorizontalAlignment(EHTA_Center); C->SetVerticalAlignment(EVRTA_TextCenter); C->SetTextRenderColor(FColor(30, 38, 30)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->RegisterComponent(); C->SetWorldLocation(S47Three::ToUE(At)); C->SetWorldRotation(FRotator(0, Yaw, 0));
  return W->ObjAt(W->AdoptNode(C, Owner, Name));
 };
 auto Collider = [W](const TCHAR* Id, double X0, double X1, double Z0, double Z1)
 { W->CollidersMutable(TEXT("saro")).Add({X0, X1, Z0, Z1, FString(Id), true}); };
 // Printed enamel wayfinding, on the measured corridor_dressing.SIGNS faces.
 Label(TEXT("corridor:controlSign"), TEXT("CONTROL ROOM"), FVector(-2.4,2.405,4.854), 90,3.3f);
 Label(TEXT("corridor:recordsSign"), TEXT("RECORDS"), FVector(-3.9,2.405,6.548), -90,3.3f);
 Label(TEXT("corridor:fireSign"), TEXT("FIRE EXIT"), FVector(-5.956,2.55,5.7), 0,2.7f);
 Label(TEXT("corridor:restroomsSign"), TEXT("RESTROOMS"), FVector(1.924,2.405,5.7), 180,3.1f);
 Label(TEXT("corridor:operationsSign"), TEXT("OPERATIONS"), FVector(.46,2.43,7.052), -90,3.3f);
 // Keep the records partition and its entrance in place. Recess only Operations
 // by 0.5m to form a real passing bay without squeezing the archive table route.
 Box(TEXT("office:partitionRecordsWest"), FVector(-2.17, 1.4, 6.70), FVector(2.46, 2.8, .2), Wall);
 Box(TEXT("office:partitionRecords"), FVector(-2.17, 1.4, 6.803), FVector(2.46, 2.8, .006), Green);
 Box(TEXT("office:partitionLeft"), FVector(-.51, 1.4, 6.70 + FrontOffset), FVector(.86, 2.8, .2), Wall);
 Box(TEXT("office:partitionRight"), FVector(1.5, 1.4, 6.70 + FrontOffset), FVector(1, 2.8, .2), Wall);
 Box(TEXT("office:partitionHeader"), FVector(.46, 2.46, 6.70 + FrontOffset), FVector(1.08, .68, .2), Wall);
 Box(TEXT("office:partitionSkirtingRecords"), FVector(-2.17, .05, 6.585), FVector(2.46, .1, .02), Wood);
 Box(TEXT("office:partitionSkirtingLeft"), FVector(-.51, .05, 6.585 + FrontOffset), FVector(.86, .1, .02), Wood);
 Box(TEXT("office:partitionSkirtingRight"), FVector(1.5, .05, 6.585 + FrontOffset), FVector(1, .1, .02), Wood);
 // Original Blender joinery, floor tiles, ceiling grid, door frame and PBR surfaces.
 Mesh(TEXT("office:authoredRoom"), Room, FVector::ZeroVector, FVector::OneVector, nullptr);
 if (!Set.Marker) Mesh(TEXT("office:authoredDressing"), Dressing, FVector::ZeroVector, FVector::OneVector, nullptr);
 else for (const auto& Piece : Set.Pieces)
 {
  auto* Component = W->SaroLayer->ClaimOfficePart(W, Piece.Id, FS47WorldLayer::EOfficeGroup::Dale);
  if (!Component || Component != Piece.Part->StaticMeshComponent.Get()) return;
  const int32 Node = W->AdoptNode(Component, Root, FString(TEXT("office:")) + Piece.Id);
  if (Node < 0 || W->NodeOf(Component) != Node
      || !S47Three::ToUE(W->NodeWorldThree(Node).GetLocation()).Equals(Component->GetComponentLocation(), .0001)) return;
  UE_LOG(LogS47Office, Display, TEXT("S47: Operations dressing id=%s owner=%s mesh=%s y=%.6f"),
   Piece.Id, *GetPathNameSafe(Piece.Part), *GetPathNameSafe(Component->GetStaticMesh()), Component->GetComponentLocation().Y);
 }
 Collider(TEXT("office:recordsPartition"), -3.4, -.94, 6.6, 6.8);
 Collider(TEXT("office:leftPartition"), -.94, -.08, 6.6 + FrontOffset, 6.8 + FrontOffset); Collider(TEXT("office:rightPartition"), 1, 2, 6.6 + FrontOffset, 6.8 + FrontOffset);
 Collider(TEXT("office:westWall"), -.94, -.82, 6.6, 10.43); Collider(TEXT("office:eastWall"), 1.77, 1.89, 6.6, 10.43); Collider(TEXT("office:rearWall"), -.94, 1.89, 10.31, 10.43);
 // The board and its pins project in front of the east wall at head height.
 // Include that authored envelope in the walking capsule instead of allowing
 // the old narrow desk-side slit to clip through the new research wall.
 Collider(TEXT("office:researchWall"), 1.63, 1.78, 8.11, 10.21);
 W->ZonesMutable(TEXT("saro")).Add({-.82, 1.77, 6.8 + FrontOffset, 10.31, TEXT("office:roomZone"), true});
 W->ZonesMutable(TEXT("saro")).Add({-.82, 1.77, 5.70, 6.60 + FrontOffset, TEXT("office:passingBayZone"), true});
 // Walker shrinks each rectangle by the capsule radius independently. Overlap both
 // corridor and room by more than two radii, so an open doorway has no centreline gap.
 W->ZonesMutable(TEXT("saro")).Add({-.08, 1, 5.70, 7.50 + FrontOffset, TEXT("office:thresholdZone"), false});
 Collider(TEXT("office:doorCollider"), HingeX, HingeX + LeafWidth, HingeZ - .035, HingeZ + .035);
 UBoxComponent* Hinge = NewObject<UBoxComponent>(W, TEXT("OperationsDoorHinge")); Hinge->SetMobility(EComponentMobility::Movable); Hinge->SetupAttachment(Group); Hinge->SetCollisionEnabled(ECollisionEnabled::NoCollision); Hinge->SetBoxExtent(FVector(1)); Hinge->RegisterComponent(); Hinge->SetWorldLocation(S47Three::ToUE(FVector(HingeX, 0, HingeZ)));
 Visual->Leaf = W->ObjAt(W->AdoptNode(Hinge, Root, TEXT("office:doorHinge")));
 FS47Obj DoorPanel = Mesh(TEXT("office:doorLeaf"), Door, FVector(.47, 1.047, HingeZ), FVector(1, 1, .045 / .055), nullptr, 0, Visual->Leaf.I);
 // The Blender leaf includes real lock cylinder, lever, hinges and kick plates.
 Label(TEXT("office:doorTitle"), TEXT("DALE / OPERATIONS"), FVector(.47, 1.662, HingeZ - .039), -90, 3.3f, Visual->Leaf.I);
 Label(TEXT("office:doorTitleInside"), TEXT("OPERATIONS"), FVector(.47, 1.662, HingeZ + .039), 90, 3.3f, Visual->Leaf.I);
 // PT-HALL (Tom's test of d36): the paper "SPARE IN SERVICE DRAWER" and the "SERVICE / SPARE" label are gone as needless text;
 // the door's own words say where the spare is kept. -S47SaroFixesBefore keeps the old for F10's before pictures.
 const bool bHallBefore = S47SaroFixes::Before();
 if (bHallBefore)
 {
  Box(TEXT("office:spareNotice"), FVector(-.29, 1.45, 6.585 + FrontOffset), FVector(.30, .31, .018), Paper);
  Label(TEXT("office:spareText"), TEXT("SPARE IN\nSERVICE DRAWER"), FVector(-.29, 1.45, 6.572 + FrontOffset), -90, 2.8f);
 }
 // Own service cabinet at the workbench. It is unrelated to the archive's REEL047 drawer.
 // SARO-CLIP-20261108: 12 cm east of where it stood, which put its west side 12 cm into the passing bay's west wall (x -.82).
 // PT-HALL: it still stood across the bay's west corner: 0.57 m deep in a 0.5 m bay, so from the corridor its back went into the
 // corner's wall. It now stands out in the corridor against the records partition (its painted face about z 6.586), clear of the
 // bay, the records door (x -4.4..-3.4), the poster (x -2.51..-2.09) and the clock over it (x -1.15, 2.3 m).
 // KEY-DRESSER-20261125 (Tom: "remove the cabinet with the key, put the key in the dresser ... the same place as the walkie-talkie"):
 // s47.saro.KeyInDresser 1 builds no cabinet, foot collider or drawer in the hall; the key and its tag are made here and put on the hall
 // dresser's top beside the walkie (PlaceKeyOnDresser). Without the licensed dresser (or with -S47SaroFixesBefore) the cabinet as before.
 const bool bOnDresser = KeyInDresserOn() && !bHallBefore && FPackageName::DoesPackageExist(S47OfficeLocal::DresserPackage);
 Visual->bKeyOnDresser = bOnDresser; Visual->bKeyPlaced = false; Visual->KeyRetry = 0;
 const double CabinetDx = bHallBefore ? .12 : -1.35 + .59, CabinetDz = bHallBefore ? FrontOffset : -.02;
 FS47Obj DrawerFront;
 if (!bOnDresser)
 {
  Mesh(TEXT("office:serviceCabinet"), Cabinet, FVector(-.59 + CabinetDx, .525, 6.32 + CabinetDz), FVector::OneVector, nullptr);
  Collider(TEXT("office:serviceCabinetFoot"), -.94 + CabinetDx, -.26 + CabinetDx, 6.045 + CabinetDz, 6.60 + CabinetDz);
  DrawerFront = Mesh(TEXT("office:serviceDrawer"), Drawer, FVector(-.59 + CabinetDx, .85, 6.22 + CabinetDz), FVector::OneVector, nullptr);
  Visual->DrawerParts.Add({DrawerFront, DrawerFront.Position()});
 }
 FS47Obj KeyBody = Mesh(TEXT("office:taggedSpare"), Spare, FVector(-.59 + CabinetDx, .805, 6.17 + CabinetDz), FVector::OneVector, nullptr);
 if (!bOnDresser) Visual->DrawerParts.Add({KeyBody, KeyBody.Position()});
 Visual->KeyParts.Add(KeyBody);
 // The real paper inset on the plastic tag is the usable face. The bounds centre
 // of the entire cut key falls inside its open split ring and is not a surface.
 FS47Obj KeyTag = Box(TEXT("office:keyTagPaper"), FVector(-.513 + CabinetDx, .8086, 6.215 + CabinetDz), FVector(.053, .001, .025), Paper);
 if (!bOnDresser) Visual->DrawerParts.Add({KeyTag, KeyTag.Position()});
 Visual->KeyParts.Add(KeyTag);
 // ENTRANCE-USABLE-20261204 (critic d255: "the spare on the hall dresser cannot be taken: no prompt, E does nothing"): on the dresser
 // the key's only use surface was the tag's paper, a 5 x 2.5 cm card 1 mm thick lying flat (in the drawer the drawer front took the
 // key as well). A hidden box over the key and its tag, 26 x 14 x 7 cm, answers the use ray as office:key (PlaceKeyOnDresser puts
 // it there, Apply lets it answer only while the key lies on the dresser).
 if (bOnDresser)
 {
  UBoxComponent* Pick = NewObject<UBoxComponent>(W, TEXT("OperationsSparePick"));
  Pick->SetMobility(EComponentMobility::Movable); Pick->SetupAttachment(Group); Pick->SetBoxExtent(FVector(13, 7, 3.5));
  Pick->SetCollisionEnabled(ECollisionEnabled::QueryOnly); Pick->SetCollisionResponseToAllChannels(ECR_Ignore); Pick->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
  Pick->SetCanEverAffectNavigation(false); Pick->SetGenerateOverlapEvents(false); Pick->SetHiddenInGame(true); Pick->SetVisibility(false);
  Pick->RegisterComponent(); Pick->SetWorldLocation(S47Three::ToUE(FVector(-.59 + CabinetDx, .82, 6.17 + CabinetDz)));
  Visual->KeyPick = W->ObjAt(W->AdoptNode(Pick, Root, TEXT("office:sparePick")));
  Visual->KeyPickBox = Pick;
 }
 if (bHallBefore && !bOnDresser) Label(TEXT("office:drawerLabel"), TEXT("SERVICE / SPARE"), FVector(-.59 + CabinetDx, 1.14, 6.565 + CabinetDz), -90, 3.f);
 // The native desk's measured top is .790m. A 10mm height offset retains the
 // existing .800m work surface and all six independent document/use anchors.
 if (PlacedDesk)
 {
  const FQuat LocalYaw = S47Three::Euler(0, PI, 0);
  const int32 IndexDesk = W->AdoptOrientedNode(PlacedDesk, Root, TEXT("office:desk"), LocalYaw);
  const FTransform DeskPose = W->NodeWorldThree(IndexDesk);
  if (IndexDesk < 0 || W->NodeOf(PlacedDesk) != IndexDesk || !DeskPose.GetRotation().Equals(LocalYaw, .00001)
      || !S47Three::ToUE(DeskPose.GetLocation()).Equals(PlacedDesk->GetComponentLocation(), .0001))
  {
   UE_LOG(LogS47Office, Error, TEXT("S47: Operations desk binding failed"));
   return;
  }
  UE_LOG(LogS47Office, Display, TEXT("S47: Operations desk owner=%s component=%s y=%.6f yaw=180 material=%s"),
   *GetPathNameSafe(PlacedDesk->GetOwner()), *PlacedDesk->GetPathName(), PlacedDesk->GetComponentLocation().Y,
   *GetPathNameSafe(PlacedDesk->GetMaterial(0)));
 }
 else Mesh(TEXT("office:desk"), Desk, FVector(.37, .01, 9.73), FVector::OneVector, nullptr, PI);
 const FS47Obj ChairObj = Mesh(TEXT("office:chair"), Chair, FVector(1.15, 0, 8.73), FVector::OneVector, nullptr, .37);
 Mesh(TEXT("office:deskLamp"), Lamp, FVector(-.24, .79, 9.70) + DeskOffset, FVector::OneVector, nullptr);
 Collider(TEXT("office:deskFoot"), -.47, 1.21, 9.31 + DeskOffset.Z, 10.16 + DeskOffset.Z);
 // Both chair candidates are authored at metre scale. Walking follows the
 // actual rotated native envelope, including armrests and the caster base.
 const FBox ChairBounds = ChairObj.WorldBox();
 if (ChairBounds.IsValid)
  Collider(TEXT("office:chairFoot"), ChairBounds.Min.X, ChairBounds.Max.X, ChairBounds.Min.Z, ChairBounds.Max.Z);
 // ART-01: a paper with finished art takes the art's proportions around its centre. The
 // larger sheets moved back onto the desktop (front edge Three z 9.31); the note now lies
 // beside the cup instead of over the index, so neither printed face is hidden.
 TMap<FString, UTexture2D*> ArtTextures; TMap<FString, FVector2D> ArtSizes; TMap<FString, FVector> PaperTops;
 for (const FDocumentArt& Art : DocumentArt) if (UTexture2D* Tex = DocumentTexture(Art.Asset)) { ArtTextures.Add(Art.Object, Tex); ArtSizes.Add(Art.Object, FVector2D(Art.Width, Art.Depth)); }
 auto PaperBox = [&](const TCHAR* Name, const FVector& At, const FVector& Size, UMaterialInterface* Mat, double YawDegrees)
 {
  const FVector2D* Art = ArtSizes.Find(Name); const FVector Used = Art ? FVector(Art->X, Size.Y, Art->Y) : Size;
  PaperTops.Add(Name, At + DeskOffset + FVector(0, Used.Y * .5, 0));
  return Mesh(Name, Cube, At + DeskOffset, Used, Mat, FMath::DegreesToRadians(YawDegrees));
 };
 FS47Obj DeskPaper = PaperBox(TEXT("office:deskForms"), FVector(.39, .8044, 9.50), FVector(.40, .0008, .21), Paper, 2.5);
 FS47Obj Folder = PaperBox(TEXT("office:fieldFolder"), FVector(.05, .8055, 9.51), FVector(.31, .003, .31), Kraft, -4);
 FS47Obj Index = PaperBox(TEXT("office:workingIndex"), FVector(-.28, .8044, 9.52), FVector(.23, .0008, .29), Paper, 6);
 FS47Obj Clippings = PaperBox(TEXT("office:clippings"), FVector(.79, .8046, 9.73), FVector(.29, .0012, .34), Paper, -3);
 FS47Obj Note = PaperBox(TEXT("office:foldedNote"), FVector(1.02, .8043, 9.47), FVector(.20, .0006, .13), Paper, 5);
 FS47Obj Contact = PaperBox(TEXT("office:contactCard"), FVector(.76, .8042, 9.42), FVector(.16, .0004, .10), Paper, -7);
 if (UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
 {
  const TMap<FString, FS47Obj> Papers = {{TEXT("office:deskForms"), DeskPaper}, {TEXT("office:fieldFolder"), Folder}, {TEXT("office:workingIndex"), Index},
   {TEXT("office:clippings"), Clippings}, {TEXT("office:foldedNote"), Note}, {TEXT("office:contactCard"), Contact}};
  for (const FDocumentArt& Art : DocumentArt)
  {
   UTexture2D* Tex = ArtTextures.FindRef(Art.Object); const FS47Obj* PaperObj = Papers.Find(Art.Object);
   if (!Tex || !PaperObj) continue;
   UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, W);
   Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(.92f, .92f, .92f)); Mat->SetScalarParameterValue(TEXT("NativeLighting"), 1);
   Mat->SetScalarParameterValue(TEXT("Roughness"), .88f); Mat->SetScalarParameterValue(TEXT("Metalness"), 0); Mat->SetScalarParameterValue(TEXT("EmissivePower"), 0);
   Mat->SetScalarParameterValue(TEXT("UseMap"), 1); Mat->SetScalarParameterValue(TEXT("MapIsLinear"), 0); Mat->SetTextureParameterValue(TEXT("Map"), Tex);
   // Engine plane UVs (measured at import): the image's top faces the far edge of the desk
   // (+Three Z) and reads left to right for a reader standing in front of it.
   Mat->SetVectorParameterValue(TEXT("MapU"), DocumentMapU); Mat->SetVectorParameterValue(TEXT("MapV"), DocumentMapV);
   const FVector Top = PaperTops.FindChecked(Art.Object) + FVector(0, .0008, 0);
   FS47Obj Sheet = Mesh(FString(Art.Object) + TEXT(":art"), Plane, Top, FVector(Art.Width, 1, Art.Depth), Mat);
   Sheet.SetRotation(PaperObj->Rotation());
   if (const FS47WebNode* N = W->Node(Sheet.I)) if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(N->Comp.Get())) { C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); }
   Visual->Sheets.Add({Art.Object, *PaperObj, Sheet, Tex});
  }
  // The research wall is decorative. Reusing a document's artwork never grants
  // that document, read status or a story fact. The six live papers stay separate.
  for (const FResearchArt& Art : ResearchArt)
  {
   UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, Art.Texture); if (!Tex) continue;
   UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, W);
   Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(.90f, .90f, .90f)); Mat->SetScalarParameterValue(TEXT("NativeLighting"), 1);
   Mat->SetScalarParameterValue(TEXT("Roughness"), .90f); Mat->SetScalarParameterValue(TEXT("Metalness"), 0); Mat->SetScalarParameterValue(TEXT("EmissivePower"), 0);
   Mat->SetScalarParameterValue(TEXT("UseMap"), 1); Mat->SetScalarParameterValue(TEXT("MapIsLinear"), 0); Mat->SetTextureParameterValue(TEXT("Map"), Tex);
   // On the east wall, original engine-plane U points up and V points right.
   Mat->SetVectorParameterValue(TEXT("MapU"), FLinearColor(0, float(Art.U1 - Art.U0), float(Art.U0), 0));
   Mat->SetVectorParameterValue(TEXT("MapV"), FLinearColor(float(Art.V0 - Art.V1), 0, float(Art.V1), 0));
   FS47Obj Surface = Mesh(FString(Art.Name) + TEXT(":art"), Plane, Art.At, FVector(Art.Height, 1, Art.Width), Mat);
   Surface.SetRotation(FVector(-FMath::DegreesToRadians(Art.Roll), 0, PI * .5));
   if (const FS47WebNode* N = W->Node(Surface.I)) if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(N->Comp.Get())) { C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); }
   Visual->References.Add({Art.Name, Surface, Tex});
  }
 }
 auto HasArt = [this](const TCHAR* Paper) { return Visual->Sheets.ContainsByPredicate([Paper](const FVisual::FSheet& S) { return S.Paper == Paper; }); };
 // NP1 private notes and the separate array appendix remain real, reachable papers.
 // Their slim shelf fits below the authored bookcase without restoring the old cube cabinet.
 Box(TEXT("office:privateShelf"), FVector(-.66, .645, 8.75), FVector(.28, .035, .84), Wood);
 for (double Z : {8.43, 9.07})
 {
  Box(FString::Printf(TEXT("office:privateBracketBack%.2f"), Z), FVector(-.795, .55, Z), FVector(.018, .20, .025), Steel);
  Box(FString::Printf(TEXT("office:privateBracketArm%.2f"), Z), FVector(-.69, .62, Z), FVector(.21, .022, .025), Steel);
 }
 FS47Obj PrivateFolder = Box(TEXT("office:privateFolder"), FVector(-.64, .676, 8.98), FVector(.25, .025, .30), Kraft);
 FS47Obj ArraySheet = Box(TEXT("office:arrayServiceSheet"), FVector(-.65, .676, 8.48), FVector(.21, .012, .25), Paper);
 Collider(TEXT("office:privateCabinetFoot"), -.80, -.52, 8.33, 9.17);
 // Printed lines and labels lie on real paper; flat text faces up in Unreal.
 auto PaperText = [&](const FString& Name, const FString& Text, const FVector& At, float Size)
 {
  FS47Obj Obj = Label(Name, Text, At, 0, Size); const FS47WebNode* N = W->Node(Obj.I);
  if (N && N->Comp.IsValid()) N->Comp->SetWorldRotation(FRotator(90, 0, 0)); return Obj;
 };
 // The plain printed labels remain only where no finished art is bound.
 if (!HasArt(TEXT("office:fieldFolder"))) PaperText(TEXT("office:folderPrint"), TEXT("FIELD CHECKS\nTAKE A COPY"), FVector(.05, .834, 9.51) + DeskOffset, 2.4f);
 if (!HasArt(TEXT("office:workingIndex"))) PaperText(TEXT("office:indexPrint"), TEXT("WORKING INDEX"), FVector(-.28, .819, 9.52) + DeskOffset, 1.9f);
 if (!HasArt(TEXT("office:foldedNote"))) PaperText(TEXT("office:notePrint"), TEXT("D. / WORKING NOTE"), FVector(1.02, .823, 9.47) + DeskOffset, 1.6f);
 if (!HasArt(TEXT("office:contactCard"))) PaperText(TEXT("office:contactPrint"), TEXT("DALE / SERVICE"), FVector(.76, .823, 9.42) + DeskOffset, 1.4f);
 PaperText(TEXT("office:privatePrint"), TEXT("PRIVATE / NOTES"), FVector(-.64, .692, 8.98), 1.3f);
 PaperText(TEXT("office:arrayServicePrint"), TEXT("ARRAY SERVICE\nROW 1 / A + B"), FVector(-.65, .687, 8.48), 1.2f);
 // Ordinary service boards on the existing gravel row, not encounter-result props.
 // The 0.27 m walking radius has clear access from gate/spine and either A/B order.
 for (const auto& Mark : TArray<TPair<FString, double>>{{TEXT("A / ROW 1 WEST"), -8.}, {TEXT("REF / R1"), -1.}, {TEXT("B / ROW 1 EAST"), 18.}})
 {
  const FString Name = FString(TEXT("office:arrayBoard:")) + Mark.Key;
  Box(Name + TEXT(":post"), FVector(Mark.Value, -.04, -75.3), FVector(.035, 1.16, .035), Steel);
  Box(Name, FVector(Mark.Value, .37, -75.3), FVector(.66, .23, .018), Paper);
  Label(Name + TEXT(":label"), Mark.Key, FVector(Mark.Value, .37, -75.286), 90, 3.6f);
 }
 FS47Obj TVObj = Mesh(TEXT("office:fieldDeck"), TV, FVector(-.45, .73, 7.75), FVector(.7), nullptr);
 if (const FS47WebNode* N = W->Node(TVObj.I)) if (UStaticMeshComponent* C = Cast<UStaticMeshComponent>(N->Comp.Get()))
 {
  // The unproduced tape still has no substitute image: the set is on the late station instead (TV-SCHEDULE-20261109, Tom), its
  // KELVORA screen and pilot driven by FS47OfficeTv. Without its screen slot it stays dark, as before.
  if (C->GetNumMaterials() > 2) Visual->Tv = MakeUnique<FS47OfficeTv>(M, C, TVObj, [this] { return M && M->Player && Contains(M->Player->Pos); }, &bTvOff);
  else { if (C->GetNumMaterials() > 1) C->SetMaterial(1, Ink); }
 }
 Collider(TEXT("office:deckFoot"), -.77, -.17, 7.43, 8.07);
 FS47Obj Deck = Box(TEXT("office:cassette"), FVector(-.43, .72, 8.08), FVector(.20, .025, .12), Ink);
 PaperText(TEXT("office:tapePrint"), TEXT("FIELD 01"), FVector(-.43, .739, 8.08), 1.8f);
 // Native fixture dimensions follow build_office.py. The emitter sits below the
 // two opal diffusers, faces down and retains the existing power/area driver.
 URectLightComponent* Light = NewObject<URectLightComponent>(W, TEXT("OperationsCeilingLight")); Light->SetMobility(EComponentMobility::Movable); Light->SetupAttachment(Group);
 Light->SetWorldLocation(S47Three::ToUE(FVector(.47, 2.594, 8.8))); Light->SetWorldRotation(FRotator(-90, 0, 0));
 Light->SetSourceWidth(115); Light->SetSourceHeight(32); Light->SetIntensityUnits(ELightUnits::Lumens); Light->SetIntensity(32); Light->SetLightColor(FLinearColor(1, .94f, .84f)); Light->SetAttenuationRadius(340); Light->SetCastShadows(true); Light->ComponentTags.AddUnique(TEXT("S47RoomCeiling:office")); Light->RegisterComponent(); Visual->Light = Light;
 // The native banker's lamp has a wide shade, 28cm above its foot. Keep its
 // small warm pool under the shade rather than illuminating the entire room.
 URectLightComponent* Task = NewObject<URectLightComponent>(W, TEXT("OperationsDeskLight")); Task->SetMobility(EComponentMobility::Movable); Task->SetupAttachment(Group);
 Task->SetWorldLocation(S47Three::ToUE(FVector(-.24, 1.030, 9.59) + DeskOffset)); Task->SetWorldRotation(FRotator(-90, 0, 0));
 Task->SetSourceWidth(38); Task->SetSourceHeight(5); Task->SetIntensityUnits(ELightUnits::Lumens); Task->SetIntensity(2.4f);
 Task->SetLightColor(FLinearColor(1, .72f, .46f)); Task->SetAttenuationRadius(82); Task->SetCastShadows(true); Task->RegisterComponent(); Visual->TaskLight = Task;
 // Unreal room revision: the real rear opening supplies the broad sky key.
 // The vertical emitter is behind the blind, at the rear lining plane, so its
 // forward hemisphere includes the full ceiling instead of leaving a dark seam.
 // All room surfaces still occlude it. This is sky fill, never an electric lamp.
 URectLightComponent* Window = NewObject<URectLightComponent>(W, TEXT("OperationsWindowSky")); Window->SetMobility(EComponentMobility::Movable); Window->SetupAttachment(Group);
 Window->SetWorldLocation(S47Three::ToUE(FVector(.375, 1.77, 10.315))); Window->SetWorldRotation(FRotator(0, -90, 0));
 Window->SetSourceWidth(166); Window->SetSourceHeight(100); Window->SetIntensityUnits(ELightUnits::Lumens); Window->SetIntensity(0);
 Window->SetLightColor(FLinearColor(.82f, .90f, 1)); Window->SetAttenuationRadius(335); Window->SetCastShadows(true); Window->RegisterComponent(); Visual->WindowLight = Window;
 // Low has no GI. Approximate the first fixture and window bounce off this real
 // desktop. It faces up, retains wall occlusion, and is disabled whenever Lumen
 // supplies the reflection itself. Each contribution keeps its own driver.
 URectLightComponent* Bounce = NewObject<URectLightComponent>(W, TEXT("OperationsDesktopBounce")); Bounce->SetMobility(EComponentMobility::Movable); Bounce->SetupAttachment(Group);
 Bounce->SetWorldLocation(S47Three::ToUE(FVector(.37, .84, 9.73) + DeskOffset)); Bounce->SetWorldRotation(FRotator(90, 0, 0));
 Bounce->SetSourceWidth(150); Bounce->SetSourceHeight(70); Bounce->SetIntensityUnits(ELightUnits::Lumens); Bounce->SetIntensity(2.2f);
 Bounce->SetLightColor(FLinearColor(.86f, .80f, .68f)); Bounce->SetAttenuationRadius(230); Bounce->SetCastShadows(true); Bounce->RegisterComponent(); Visual->DeskBounce = Bounce;
 FS47Obj Depart = Box(TEXT("office:departureCard"), FVector(1.39, 1.45, 6.815 + FrontOffset), FVector(.55, .30, .015), Paper);
 Label(TEXT("office:departureText"), TEXT("SURVEY FILE\nSTATION 01"), FVector(1.39, 1.45, 6.829 + FrontOffset), 90, 3.8f);
 Visual->Objects.Add(TEXT("office:door"), DoorPanel); Visual->Objects.Add(TEXT("officeDoor"), DoorPanel);
 if (DrawerFront) Visual->Objects.Add(TEXT("office:drawer"), DrawerFront);
 Visual->Objects.Add(TEXT("office:key"), KeyTag);
 Visual->Objects.Add(TEXT("office:desk"), DeskPaper); Visual->Objects.Add(TEXT("office:folder"), Folder); Visual->Objects.Add(TEXT("office:index"), Index);
 Visual->Objects.Add(TEXT("office:private"), PrivateFolder); Visual->Objects.Add(TEXT("office:arrayService"), ArraySheet);
 Visual->Objects.Add(TEXT("office:clippings"), Clippings); Visual->Objects.Add(TEXT("office:note"), Note); Visual->Objects.Add(TEXT("office:contact"), Contact);
 Visual->Objects.Add(TEXT("office:tape"), Deck); Visual->Objects.Add(TEXT("office:depart"), Depart);
 auto Bind = [&](const FString& Id)
 {
  FS47Interactable It; It.Id = Id; It.Object = Visual->Objects.FindChecked(Id); It.Range = 2.2;
  if (const FS47WebNode* N = W->Node(It.Object.I)) if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
  It.Label = [this, Id]() -> FString
  {
   if (!Here() || !AccessAvailable()) return {};
   if (Id == TEXT("office:door") || Id == TEXT("officeDoor")) return !bKey ? TEXT("Operations office / locked") : !bUnlocked ? TEXT("Use the Operations spare") : bDoorTarget ? TEXT("Close Operations door") : TEXT("Open Operations door");
   if (Id == TEXT("office:drawer")) return !bDrawerTarget ? TEXT("Open service drawer") : !bKey ? TEXT("Take Operations spare key") : TEXT("Close service drawer");
   if (Id == TEXT("office:key")) return !bKey && (Visual->bKeyOnDresser ? Visual->bKeyPlaced : DrawerK >= .995) ? TEXT("Take Operations spare key") : FString();
   if (!Contains(M->Player->Pos) || !WasUnlocked()) return {};
   if (Id == TEXT("office:desk")) return TEXT("Examine the working desk");
   if (Id == TEXT("office:folder")) return bFieldSheet ? TEXT("Read retained field sheet") : TEXT("Take the field sheet");
   if (Id == TEXT("office:index")) return TEXT("Read the working index");
   if (Id == TEXT("office:clippings")) return TEXT("Examine the local clippings");
   if (Id == TEXT("office:note")) return TEXT("Read the folded note");
   if (Id == TEXT("office:contact")) return TEXT("Copy the field contact");
   if (Id == TEXT("office:private")) return TEXT("Browse Dale's private notes");
   if (Id == TEXT("office:arrayService")) return TEXT("Read Row One array service sheet");
   if (Id == TEXT("office:tape")) return TEXT("Inspect Service Road / Field 01");
   if (Id == TEXT("office:depart")) return WantsDeparture() ? TEXT("Leave for STATION 01") : FString();
   return {};
  };
  It.Use = [this, Id] { Use(Id); }; It.Examine = [this, Id]
  {
   // PT-HALL moved the cabinet out into the hall (critic round 7: as the locked door's toast says it, one place to look).
   if (Id == TEXT("office:door") || Id == TEXT("officeDoor")) return FString(S47SaroFixes::Before()
    ? TEXT("OPERATIONS. The spare is in the service drawer at the workbench. The office uses its own tagged key.")
    : Visual->bKeyOnDresser ? TEXT("OPERATIONS. Dale keeps a spare on the hall dresser, by the walkie. The office uses its own tagged key.")
    : TEXT("OPERATIONS. Dale keeps a spare in the service cabinet in the hall. The office uses its own tagged key."));
   if (Id == TEXT("office:tape")) return FString(TEXT("SERVICE ROAD / FIELD 01. The deck is present, but this tape cannot be played. The paper beside the maintenance forms gives the camera position."));
   return FString(TEXT("An ordinary Operations working copy. Survey-station records keep their separate file."));
  }; M->Inter->Add(It);
 };
 // Replace the old inert officeDoor interaction, then give the physical leaf its new ID.
 Bind(TEXT("officeDoor"));
 for (const auto& Entry : Visual->Objects) if (Entry.Key != TEXT("officeDoor")) Bind(Entry.Key);
 if (Visual->KeyPick) W->MarkUsable(Visual->KeyPick.I, TEXT("office:key")); // ENTRANCE-USABLE-20261204
 // All guards and all replacement geometry are prepared before touching the old source.
 for (const FPortalPatch& Patch : Patches)
 {
  if (Patch.bHide)
  {
   for (int32 Node = 0; Node < OriginalNodes; ++Node) if (const FS47WebNode* N = W->Node(Node)) if (N->Comp.Get() == Patch.Comp) W->ObjAt(Node).SetVisible(false);
   Patch.Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  }
  else
  {
   const TArray<UMaterialInterface*> Materials = Patch.Comp->GetMaterials(); Patch.Cut->InitResources(); Patch.Comp->SetStaticMesh(Patch.Cut);
   for (int32 Slot = 0; Slot < Materials.Num(); ++Slot) if (Materials[Slot]) Patch.Comp->SetMaterial(Slot, Materials[Slot]);
  }
 }
 FS47Obj OldProxy = W->Obj(TEXT("annex.objs.officeDoor")); if (OldProxy) { OldProxy.SetVisible(false); if (const FS47WebNode* N = W->Node(OldProxy.I)) if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
 bReady = true; S47SaroInterior::Build(W); S47SaroDoorDetail::Build(W);
 S47SaroDoorDetail::BuildFit(W); // DOORFIT2-20261125: the visitor entrance and the service door in their frames (s47.look.DoorFit)
 if (!S47OfficeWindow::Build(W))
  UE_LOG(LogS47Office, Warning, TEXT("S47: Operations rear window unavailable; native Room/Dressing and original CPU-retention update required"));
 const bool bOwnedReady = S47OfficeOwned::Build(W, &Visual->bOwnedPreparing);
 if (bOwnedReady || Visual->bOwnedPreparing)
 {
  // Capsule envelope includes the propped lid, which overhangs the body by 34mm.
  // Reserve it before Flow restores an old pose, including during texture warmup.
  Collider(TEXT("office:ownedOpenBox"), -.817, -.391, 8.537, 8.900);
  Visual->bOwnedFootprint = true;
 }
 Apply();
 UE_LOG(LogS47Office, Display, TEXT("S47: Operations ready physical portal=10 skirting=8 leaf/handle/sign=26; own spare/drawer; eight authored Blender/PBR assemblies; early physical access; field sheet independent of unavailable tape"));
}

void FS47Office::Begin(const S47J::FObj& Saved, bool bNewNight)
{
 Visual->bRecoverLegacyPose = Saved.IsValid() && S47J::Num(Saved, TEXT("interiorLayout"), 1) < 2;
 Visual->bMigrationFailed = false;
 Visual->bRestoredCurrentLayout = false;
 bRequired = bNewNight; bKey = bUnlocked = bEverOpened = bEntered = false;
 bDoorInspected = bDoorTarget = bDrawerTarget = false;
 bDeskSeen = bIndexRead = bClippingsRead = bNoteRead = bContactRead = bFieldSheet = bDeparted = false;
 ReadDocuments.Reset(); bTvOff = false;
 DoorK = DrawerK = FieldSheetAt = SyncWait = 0;
 double Version = 0;
 if (Saved.IsValid() && Saved->HasTypedField<EJson::Number>(TEXT("v")) && Saved->TryGetNumberField(TEXT("v"), Version) && Version == 1.)
 {
  Visual->bRestoredCurrentLayout = S47J::Num(Saved, TEXT("interiorLayout"), 1) == 2.;
  // Only explicitly versioned new-night cases acquire this departure requirement.
  // Missing/unknown route versions preserve optional access to the room in old cases.
  double RouteVersion = 0;
  bRequired = Saved->HasTypedField<EJson::Number>(TEXT("routeVersion")) && Saved->TryGetNumberField(TEXT("routeVersion"), RouteVersion) && RouteVersion == 1. && S47J::Bool(Saved, TEXT("routeRequired"));
  bKey = S47J::Bool(Saved, TEXT("key")); bUnlocked = bKey && S47J::Bool(Saved, TEXT("unlocked"));
  bEverOpened = bUnlocked && S47J::Bool(Saved, TEXT("everOpened")); bEntered = bEverOpened && S47J::Bool(Saved, TEXT("entered"));
  bDoorInspected = S47J::Bool(Saved, TEXT("doorInspected")); bDoorTarget = bUnlocked && S47J::Bool(Saved, TEXT("doorOpen"));
  bDrawerTarget = S47J::Bool(Saved, TEXT("drawerOpen")); bTvOff = S47J::Bool(Saved, TEXT("tvOff"));
  bDeskSeen = bEntered && S47J::Bool(Saved, TEXT("deskSeen")); bIndexRead = bEntered && S47J::Bool(Saved, TEXT("indexRead"));
  bClippingsRead = bEntered && S47J::Bool(Saved, TEXT("clippingsRead")); bNoteRead = bEntered && S47J::Bool(Saved, TEXT("noteRead")); bContactRead = bEntered && S47J::Bool(Saved, TEXT("contactRead"));
  const bool bHasAcquisitionTime = Saved->HasTypedField<EJson::Number>(TEXT("fieldSheetAt")) && Saved->TryGetNumberField(TEXT("fieldSheetAt"), FieldSheetAt) && FMath::IsFinite(FieldSheetAt);
  bFieldSheet = bEntered && S47J::Bool(Saved, TEXT("fieldSheet")) && bHasAcquisitionTime;
  bDeparted = bFieldSheet && S47J::Bool(Saved, TEXT("departed"));
  // Legacy office saves omit this optional list and therefore gain no read credit.
  // Reject the whole list when one entry is not a registered string; never coerce bools.
  const TArray<TSharedPtr<FJsonValue>>* Read = nullptr;
  if (bEntered && Saved->TryGetArrayField(TEXT("readDocuments"), Read))
  {
   bool Valid = true;
   for (const auto& Value : *Read)
   {
    FString Id;
    if (!Value.IsValid() || Value->Type != EJson::String || !Value->TryGetString(Id) || !LibraryDocumentIds().Contains(Id)) { Valid = false; break; }
    ReadDocuments.AddUnique(Id);
   }
   if (!Valid) ReadDocuments.Reset();
  }
 }
 Init();
 if (Visual->bKeyOnDresser) bDrawerTarget = false; // KEY-DRESSER-20261125: an old save's open cabinet drawer has no drawer now; its key state stays
 // Rebuild the saved opening before the host validates the restored walking pose.
 // A saved mid-open door resumes fully open; it never traps a valid room occupant.
 DoorK = bDoorTarget ? 1 : 0; DrawerK = bDrawerTarget ? 1 : 0;
 if (bDoorTarget) bEverOpened = true;
 Apply();
 RefileReadDocuments();
}

bool FS47Office::HasFieldSheet() const
{ return bReady && bKey && bUnlocked && bEverOpened && bEntered && bFieldSheet && FMath::IsFinite(FieldSheetAt); }

bool FS47Office::Contains(const FVector& P) const
{ return bReady && InBox(P, -.82, 1.77, -2, 4, 6.80 + FrontOffset, 10.31); }

bool FS47Office::InThreshold(const FVector& P, double Radius) const
{ return bReady && P.X >= -.08 - Radius && P.X <= 1 + Radius && P.Z >= 6.05 - Radius && P.Z <= 7.05 + FrontOffset + Radius; }

bool FS47Office::RestoreDoorwayAt(const FVector& P, double Radius)
{
 if (!WasUnlocked() || !InThreshold(P, Radius) || DoorOpen()) return false;
 // The host supplies the incoming saved pose before placing the player. Reopen only
 // this already unlocked doorway; retain entrance, paper, acquisition and departure facts.
 bDoorTarget = true; DoorK = 1; Apply();
 UE_LOG(LogS47Office, Display, TEXT("S47: restored unlocked office doorway at %.3f %.3f; saved pose retained"), P.X, P.Z);
 return true;
}

bool FS47Office::AccessAvailable() const
{
 // The tagged spare is a physical key at SARO, not an archive-chapter reward.
 // Permit the same real drawer/key/door/paper route during arrival and the evening;
 // STATION 01 departure remains guarded independently by WantsDeparture().
 return M && M->Story && M->Mode == US47Main::EMode::Play;
}

bool FS47Office::Here() const
{
 return bReady && M && M->World && M->Player && M->Story && M->UI && M->Mode == US47Main::EMode::Play &&
  M->World->Area == TEXT("saro") && !M->World->bDriving && !M->World->bBusy && !M->ModalOpen() && !M->Story->IsCinematic();
}

FS47Obj FS47Office::Object(const FString& Id) const
{ const FS47Obj* Obj = Visual ? Visual->Objects.Find(Id) : nullptr; return Obj ? *Obj : FS47Obj(); }

bool FS47Office::InReach(const FString& Id) const
{
 const FS47Obj Obj = Object(Id); if (!Obj || !M || !M->Player) return false;
 const FVector At = Obj.WorldPosition(); return FVector2D(M->Player->Pos.X - At.X, M->Player->Pos.Z - At.Z).Size() <= 2.2;
}

bool FS47Office::WantsDeparture() const
{ return (!M || !M->IsFreeform()) && !bDeparted && HasFieldSheet() && CanDepart && CanDepart(); }

bool FS47Office::DepartureReleased() const
{ return (!M || !M->IsFreeform()) && bDeparted && HasFieldSheet(); }

namespace
{
 // STORY-OUT-20261123 (slice 5): where Dale's papers come from. In Freeform, Freeform's own holder (FS47FreeformSession::OfficePapers,
 // S47OfficePapers.h: the same eleven from the same pack data, under the same ids); the old Story evening, its host's pack as before.
 const FS47EveningDocument* DalePaper(US47Main* Main, const FString& Id)
 {
  if (!Main) return nullptr;
  if (Main->IsFreeform()) return Main->Freeform && Main->Freeform->OfficePapers ? Main->Freeform->OfficePapers->Find(Id) : nullptr;
  return Main->Evening ? Main->Evening->Pack.FindDocument(Id) : nullptr;
 }
 bool HasPapers(const US47Main* Main)
 { return Main && (Main->IsFreeform() ? Main->Freeform && Main->Freeform->OfficePapers : Main->Evening.IsValid()); }
}

void FS47Office::RefileReadDocuments()
{
 if (!bReady || !bEntered || !WasUnlocked() || !M || !M->Story || !HasPapers(M)) return;
 // Opening saves have no chapter/routine document store. Rebuild only paper that
 // this office controller actually read or copied; do not advance D02 or open UI.
 TArray<TPair<bool, FString>> Read = {
  {bDeskSeen || bIndexRead || bFieldSheet, TEXT("EV_DALE_INDEX")},
  {bClippingsRead, TEXT("EV_DALE_CLIPPINGS")},
  {bNoteRead, TEXT("EV_DALE_NOTE")},
  {bContactRead, TEXT("EV_DALE_CONTACT")}
 };
 for (const FString& Id : ReadDocuments) if (DocumentRead(Id)) Read.Add({true, Id});
 for (const auto& Paper : Read)
 {
  if (!Paper.Key || M->Story->Docs().ContainsByPredicate([&](const FS47Doc& D) { return D.Id == Paper.Value; })) continue;
  if (const FS47EveningDocument* Source = DalePaper(M, Paper.Value))
  {
   FS47Doc Copy; Copy.Id = Source->Id; Copy.Title = Source->Title; Copy.Kind = Source->Kind; Copy.Stamp = Source->Stamp;
   Copy.Page = FString::Join(Source->Body, TEXT("\n\n")); Copy.Transcript = Copy.Page; M->Story->AddDoc(Copy);
  }
 }
}

bool FS47Office::OpenDocument(const FString& Id)
{
 if (!M || !M->Story || !M->UI) return false;
 const FS47Doc* Doc = M->Story->Docs().FindByPredicate([&](const FS47Doc& D) { return D.Id == Id; });
 const bool bLibrary = LibraryDocumentIds().Contains(Id);
 // New private pages always show their registered text, even when an older saved
 // notebook copy is blank/corrupt. The original seven papers retain historical copies.
 if (bLibrary && !DalePaper(M, Id)) return false;
 // Physical paper retrieval remains useful if an authored scene is currently occupied.
 // Filing this actual paper is independent of granting Pack scene/route facts.
 if (!Doc || bLibrary)
 {
  if (const FS47EveningDocument* Source = DalePaper(M, Id))
  {
   FS47Doc Copy; Copy.Id = Source->Id; Copy.Title = Source->Title; Copy.Kind = Source->Kind; Copy.Stamp = Source->Stamp;
   Copy.Page = FString::Join(Source->Body, TEXT("\n\n")); Copy.Transcript = Copy.Page; M->Story->AddDoc(Copy);
   Doc = M->Story->Docs().FindByPredicate([&](const FS47Doc& D) { return D.Id == Id; });
  }
 }
 if (Doc) { M->UI->Document(*Doc); return true; }
 M->UI->Toast(TEXT("The working sheet remains on the desk. The document source is unavailable."), 4);
 return false;
}


const TArray<FString>& FS47Office::LibraryDocumentIds()
{
 static const TArray<FString> Ids = {TEXT("EV_DALE_SKYLOG"), TEXT("EV_DALE_WITNESS"), TEXT("EV_DALE_EXPLANATIONS"),
  TEXT("EV_DALE_FRAME18"), TEXT("EV_DALE_TAPELOAN"), TEXT("EV_DALE_UNSENT"), TEXT("EV_DALE_ARRAY_SERVICE")};
 return Ids;
}

bool FS47Office::DocumentRead(const FString& Id) const
{ return bEntered && WasUnlocked() && LibraryDocumentIds().Contains(Id) && ReadDocuments.Contains(Id); }

void FS47Office::OpenLibrary()
{
 if (!M || !M->UI || !HasPapers(M)) return;
 TArray<S47Kit::FW> Rows;
 Rows.Add(S47Kit::Text(TEXT("Personal copies. Choose a page to read; you can leave with the field sheet at any time.")));
 for (const FString& Id : LibraryDocumentIds())
 {
  if (Id == TEXT("EV_DALE_ARRAY_SERVICE")) continue;
  const auto* Source = DalePaper(M, Id); if (!Source) continue;
  Rows.Add(S47Kit::Card(Source->Title, DocumentRead(Id) ? TEXT("Read / retained in notebook") : TEXT("Unread"), [this, Id]
  {
   if (!M || !M->UI) return;
   M->UI->Close(); ReadLibraryDocument(Id);
  }));
 }
 M->UI->Open(S47Kit::Shell(M->UI, TEXT("DALE / PRIVATE NOTES"), S47Kit::Col(Rows), 920.f));
}

bool FS47Office::ReadLibraryDocument(const FString& Id)
{
 const FString ObjectId = Id == TEXT("EV_DALE_ARRAY_SERVICE") ? TEXT("office:arrayService") : TEXT("office:private");
 if (!LibraryDocumentIds().Contains(Id) || !Here() || !AccessAvailable() || !Contains(M->Player->Pos) ||
  !WasUnlocked() || !bEverOpened || !bEntered || !InReach(ObjectId)) return false;
 // Only opening the actual document gives read credit. Browsing, missing sources,
 // unavailable film and uncreated photographs cannot acknowledge this transaction.
 if (!OpenDocument(Id)) return false;
 ReadDocuments.AddUnique(Id); Changed(); return true;
}

void FS47Office::SyncFacts()
{
 // Physical room use and retained papers also work in Freeform. They must never
 // acknowledge story scenes, even if an evening controller remains allocated.
 if (!bReady || !M || M->IsFreeform() || !M->Evening || (M->Flow && M->Flow->bStarting)) return;
 auto Commit = [this](bool Fact, const TCHAR* Scene) { if (Fact) M->Evening->CommitWorldScene(Scene); };
 Commit(bDoorInspected, TEXT("D02_LOCKED_OFFICE")); Commit(bKey, TEXT("D02_SERVICE_DRAWER"));
 Commit(bEverOpened && WasUnlocked(), TEXT("D02_OPEN_OFFICE")); Commit(bDeskSeen, TEXT("D02_DESK_FIRST_LOOK"));
 Commit(bIndexRead, TEXT("D02_READ_FIELD_INDEX")); Commit(bClippingsRead, TEXT("D02_READ_CLIPPINGS"));
 Commit(bNoteRead, TEXT("D02_READ_DALE_NOTE")); Commit(bContactRead, TEXT("D02_SAVE_CONTACT"));
 Commit(HasFieldSheet(), TEXT("D02_TAKE_FIELD_FOLDER"));
 for (const FString& Id : ReadDocuments) if (DocumentRead(Id))
  M->Evening->CommitWorldScene(FString(TEXT("D02_READ_")) + Id.Mid(8));
 // There is no produced 72-second tape. Neither tape-start nor vhs_seen is acknowledged.
}

FS47OfficeTv* FS47Office::Television() const { return Visual ? Visual->Tv.Get() : nullptr; }
void FS47Office::Changed() { Apply(); SyncFacts(); if (M) M->RequestAutosave(); }

bool FS47Office::AuditDocumentArt(TArray<FString>& Lines) const
{
 bool bOk = bReady && Visual && Visual->Sheets.Num() == UE_ARRAY_COUNT(DocumentArt);
 Lines.Add(FString::Printf(TEXT("document art %s: %d/%d sheets bound"), bOk ? TEXT("PASS") : TEXT("FAIL"), Visual ? Visual->Sheets.Num() : 0, int32(UE_ARRAY_COUNT(DocumentArt))));
 if (!Visual) return false;
 bOk &= S47OfficeWindow::Audit(M->Web, Lines);
 const bool bReferences = Visual->References.Num() == UE_ARRAY_COUNT(ResearchArt); bOk &= bReferences;
 Lines.Add(FString::Printf(TEXT("research art %s: %d/%d decorative references; live document acquisition separate"), bReferences ? TEXT("PASS") : TEXT("FAIL"), Visual->References.Num(), int32(UE_ARRAY_COUNT(ResearchArt))));
 for (int32 I = 0; I < Visual->References.Num(); ++I)
 {
  const FVisual::FReference& Ref = Visual->References[I]; const FResearchArt& Art = ResearchArt[I];
  const FS47WebNode* Node = M->Web->Node(Ref.Surface.I);
  UPrimitiveComponent* Comp = Node ? Cast<UPrimitiveComponent>(Node->Comp.Get()) : nullptr;
  UMaterialInstanceDynamic* Mat = Comp ? Cast<UMaterialInstanceDynamic>(Comp->GetMaterial(0)) : nullptr;
  UTexture* Actual = nullptr; FLinearColor U, V; float UseMap = 0;
  UTexture2D* Tex = Ref.Texture.Get(); const double Angle = FMath::DegreesToRadians(Art.Roll);
  const FVector Up = Comp ? S47Three::ToThree(Comp->GetComponentTransform().GetUnitAxis(EAxis::X) * 100) : FVector::ZeroVector;
  const FVector Right = Comp ? S47Three::ToThree(Comp->GetComponentTransform().GetUnitAxis(EAxis::Y) * 100) : FVector::ZeroVector;
  const bool bMaterial = Mat && Mat->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Map")), Actual) && Actual == Tex &&
   Mat->GetVectorParameterValue(FMaterialParameterInfo(TEXT("MapU")), U) && U.Equals(FLinearColor(0, float(Art.U1 - Art.U0), float(Art.U0), 0), .00001f) &&
   Mat->GetVectorParameterValue(FMaterialParameterInfo(TEXT("MapV")), V) && V.Equals(FLinearColor(float(Art.V0 - Art.V1), 0, float(Art.V1), 0), .00001f) &&
   Mat->GetScalarParameterValue(FMaterialParameterInfo(TEXT("UseMap")), UseMap) && FMath::IsNearlyEqual(UseMap, 1.f);
  const bool bRef = Tex && Tex->GetSizeX() >= 512 && Tex->GetSizeY() >= 512 && Tex->GetPathName() == Art.Texture &&
   Ref.Surface.WorldPosition().Equals(Art.At, .0001) && Up.Equals(FVector(0, FMath::Cos(Angle), -FMath::Sin(Angle)), .0001) &&
   Right.Equals(FVector(0, FMath::Sin(Angle), FMath::Cos(Angle)), .0001) && bMaterial && Comp->GetCollisionEnabled() == ECollisionEnabled::NoCollision;
  bOk &= bRef;
  Lines.Add(FString::Printf(TEXT("research actual binding %s %s: texture=%s %dx%d up=%s right=%s non-interactive plane"),
   bRef ? TEXT("PASS") : TEXT("FAIL"), *Ref.Name, *GetPathNameSafe(Actual), Tex ? Tex->GetSizeX() : 0, Tex ? Tex->GetSizeY() : 0, *Up.ToString(), *Right.ToString()));
 }
 for (const TCHAR* Id : {TEXT("office:desk"), TEXT("office:folder"), TEXT("office:index"), TEXT("office:clippings"), TEXT("office:note"), TEXT("office:contact")})
 { const bool bHave = Visual->Objects.Contains(Id) && Visual->Objects[Id].IsValid(); bOk &= bHave; if (!bHave) Lines.Add(FString(TEXT("document art FAIL: interaction paper missing ")) + Id); }
 for (int32 SheetIndex = 0; SheetIndex < Visual->Sheets.Num(); ++SheetIndex)
 {
  const FVisual::FSheet& Sheet = Visual->Sheets[SheetIndex];
  const FDocumentArt* Expected = SheetIndex < UE_ARRAY_COUNT(DocumentArt) ? &DocumentArt[SheetIndex] : nullptr;
  const UTexture2D* Tex = Sheet.Texture.Get();
  const FS47WebNode* ArtNode = M && M->Web ? M->Web->Node(Sheet.Art.I) : nullptr;
  const UStaticMeshComponent* ArtComp = ArtNode ? Cast<UStaticMeshComponent>(ArtNode->Comp.Get()) : nullptr;
  const UMaterialInstanceDynamic* ActualMaterial = ArtComp ? Cast<UMaterialInstanceDynamic>(ArtComp->GetMaterial(0)) : nullptr;
  UTexture* ActualTexture = nullptr;
  float UseMap = -1, MapIsLinear = -1, NativeLighting = -1, Roughness = -1, Metalness = -1, EmissivePower = -1;
  FLinearColor MapU = FLinearColor::Transparent, MapV = FLinearColor::Transparent;
  bool bParameters = ActualMaterial != nullptr;
  if (ActualMaterial)
  {
   bParameters &= ActualMaterial->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Map")), ActualTexture);
   bParameters &= ActualMaterial->GetScalarParameterValue(FMaterialParameterInfo(TEXT("UseMap")), UseMap);
   bParameters &= ActualMaterial->GetScalarParameterValue(FMaterialParameterInfo(TEXT("MapIsLinear")), MapIsLinear);
   bParameters &= ActualMaterial->GetScalarParameterValue(FMaterialParameterInfo(TEXT("NativeLighting")), NativeLighting);
   bParameters &= ActualMaterial->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Roughness")), Roughness);
   bParameters &= ActualMaterial->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Metalness")), Metalness);
   bParameters &= ActualMaterial->GetScalarParameterValue(FMaterialParameterInfo(TEXT("EmissivePower")), EmissivePower);
   bParameters &= ActualMaterial->GetVectorParameterValue(FMaterialParameterInfo(TEXT("MapU")), MapU);
   bParameters &= ActualMaterial->GetVectorParameterValue(FMaterialParameterInfo(TEXT("MapV")), MapV);
  }
  const bool bMaterial = Expected && Sheet.Paper == Expected->Object && Tex && ActualTexture == Tex && bParameters
   && Tex->GetPathName() == FString::Printf(TEXT("/Game/Signal47/Art/Documents/%s.%s"), Expected->Asset, Expected->Asset)
   && ActualMaterial->Parent && ActualMaterial->Parent->GetPathName() == TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")
   && FMath::IsNearlyEqual(UseMap, 1.f) && FMath::IsNearlyZero(MapIsLinear) && FMath::IsNearlyEqual(NativeLighting, 1.f)
   && FMath::IsNearlyEqual(Roughness, .88f) && FMath::IsNearlyZero(Metalness) && FMath::IsNearlyZero(EmissivePower)
   && MapU.Equals(DocumentMapU, .00001f) && MapV.Equals(DocumentMapV, .00001f);
  const bool bPlane = ArtComp && ArtComp->GetStaticMesh() && ArtComp->GetStaticMesh()->GetPathName() == TEXT("/Engine/BasicShapes/Plane.Plane")
   && ArtComp->GetNumMaterials() == 1 && ArtComp->GetCollisionEnabled() == ECollisionEnabled::NoCollision && !ArtComp->CastShadow;
  const FBox ArtBox = Sheet.Art.IsValid() ? Sheet.Art.WorldBox() : FBox(ForceInit);
  const FBox PaperBox = Sheet.PaperObj.IsValid() ? Sheet.PaperObj.WorldBox() : FBox(ForceInit);
  const FS47WebNode* PaperNode = M->Web->Node(Sheet.PaperObj.I);
  const UPrimitiveComponent* PaperComp = PaperNode ? Cast<UPrimitiveComponent>(PaperNode->Comp.Get()) : nullptr;
  const bool bSizeAndPose = Expected && ArtComp && PaperComp &&
   ArtComp->GetComponentScale().Equals(S47Three::DirToUE(FVector(Expected->Width,1,Expected->Depth)),.00001) &&
   ArtComp->GetComponentQuat().Equals(PaperComp->GetComponentQuat(),.00001);
  const bool bOn = bMaterial && bPlane && Sheet.Art.IsValid() && Sheet.Art.Shown() && Tex && Tex->GetSizeX() >= 1024 && Tex->GetSizeY() >= 1024
   && ArtBox.IsValid && PaperBox.IsValid && ArtBox.Min.Y >= PaperBox.Max.Y - .0001 && ArtBox.Min.Y - PaperBox.Max.Y < .003
   && FMath::Abs(ArtBox.GetCenter().X - PaperBox.GetCenter().X) < .001 && FMath::Abs(ArtBox.GetCenter().Z - PaperBox.GetCenter().Z) < .001
   && bSizeAndPose;
  bOk &= bOn;
  Lines.Add(FString::Printf(TEXT("document art %s %s: %s %dx%d art=%.3fx%.3f m lift=%.4f m"), bOn ? TEXT("PASS") : TEXT("FAIL"), *Sheet.Paper, Tex ? *Tex->GetName() : TEXT("none"),
   Tex ? Tex->GetSizeX() : 0, Tex ? Tex->GetSizeY() : 0, ArtBox.IsValid ? ArtBox.GetSize().X : 0., ArtBox.IsValid ? ArtBox.GetSize().Z : 0., ArtBox.IsValid && PaperBox.IsValid ? ArtBox.Min.Y - PaperBox.Max.Y : -1.));
  Lines.Add(FString::Printf(TEXT("document actual material %s %s: slot0=%s Map=%s UseMap=%.4f MapIsLinear=%.4f NativeLighting=%.4f Roughness=%.4f Metalness=%.4f EmissivePower=%.4f MapU=%s MapV=%s planeNoCollision=%s; UV rows read from actual material, engine-plane source UVs measured by import"),
   bMaterial && bPlane ? TEXT("PASS") : TEXT("FAIL"), *Sheet.Paper, *GetPathNameSafe(ActualMaterial), *GetPathNameSafe(ActualTexture),
   UseMap, MapIsLinear, NativeLighting, Roughness, Metalness, EmissivePower, *MapU.ToString(), *MapV.ToString(), bPlane ? TEXT("yes") : TEXT("no")));
 }
 return bOk;
}

// KEY-DRESSER-20261125: the tagged spare on the hall dresser's top, beside the walkie. The props come after the web, so Step looks once a
// second (as FS47FieldRadio::Rest and the flashlight charger do). The walkie lies at (C.X+.34, top, C.Z-.03) and the charger at C.X+.04:
// the key goes to the walkie's corridor side (+Z, the dresser's face), about 15 cm from it, flat on the top, its tag towards the front edge.
bool FS47Office::KeyOnDresser() const { return Visual && Visual->bKeyOnDresser; }
bool FS47Office::KeyPlacedOnDresser() const { return Visual && Visual->bKeyOnDresser && Visual->bKeyPlaced; }

bool FS47Office::PlaceKeyOnDresser()
{
 if (!Visual || !Visual->bKeyOnDresser || Visual->KeyParts.Num() < 2 || !Visual->Root) return false;
 const UStaticMeshComponent* Dresser = AS47Props::PlacedMesh(TEXT("hallDresser"));
 if (!Dresser) return false;
 const FBox B = Dresser->Bounds.GetBox(); const FVector C = S47Three::ToThree(B.GetCenter()); const double Top = B.Max.Z / 100.;
 const FVector KeyAt(C.X + .28, Top + .004, C.Z + .10), TagAt(C.X + .357, Top + .0076, C.Z + .145);
 Visual->KeyParts[0].SetPosition(Visual->Root.WorldToLocal(KeyAt));
 Visual->KeyParts[1].SetPosition(Visual->Root.WorldToLocal(TagAt));
 if (Visual->KeyPick) Visual->KeyPick.SetPosition(Visual->Root.WorldToLocal(FVector(C.X + .32, Top + .025, C.Z + .12))); // ENTRANCE-USABLE-20261204: over key and tag
 Visual->bKeyPlaced = true; Apply();
 UE_LOG(LogS47Office, Display, TEXT("S47: office spare: on the hall dresser beside the walkie (%.2f %.2f %.2f)%s"), KeyAt.X, KeyAt.Y, KeyAt.Z, bKey ? TEXT(", already taken") : TEXT(""));
 return true;
}

// HORROR-IDEAS-20261106-11 (S47SaroMoved): out at once (nobody sees it slide), the spare left as it was.
bool FS47Office::OpenDrawerUnseen()
{
 if (!bReady || bDrawerTarget || !Visual || Visual->bKeyOnDresser) return false; // KEY-DRESSER: no drawer to open
 bDrawerTarget = true; DrawerK = 1; Changed();
 return true;
}

bool FS47Office::Use(const FString& Id)
{
 if (!Here() || !AccessAvailable() || !InReach(Id)) return false;
 if (Id == TEXT("office:drawer"))
 {
  if (!bDrawerTarget) { bDrawerTarget = true; Changed(); M->UI->Toast(S47TextCritic::T(TEXT("Fuses, pencils and a tagged brass spare. The drawer has to open before the key can be reached."),TEXT("Fuses, pencils and a tagged brass spare. The drawer has to open before the key can be taken.")), 3.5); return true; }
  if (DrawerK < .995) return true;
  if (!bKey) { bKey = true; Changed(); M->UI->Toast(TEXT("Operations spare key retained. This key belongs to the office latch."), 3.5); return true; }
  bDrawerTarget = false; Changed(); return true;
 }
 if (Id == TEXT("office:key"))
 {
  if (bKey || (Visual->bKeyOnDresser ? !Visual->bKeyPlaced : !bDrawerTarget || DrawerK < .995)) return false;
  bKey = true; Changed(); M->UI->Toast(TEXT("Operations spare key retained."), 3); return true;
 }
 if (Id == TEXT("office:door") || Id == TEXT("officeDoor"))
 {
  if (!bKey) { bDoorInspected = true; Changed(); M->UI->Toast(S47SaroFixes::Before() ? TEXT("OPERATIONS / LOCKED. The paper label reads: SPARE IN SERVICE DRAWER.")
   : Visual->bKeyOnDresser ? TEXT("OPERATIONS / LOCKED. Dale keeps a spare on the hall dresser, by the walkie.")
   : TEXT("OPERATIONS / LOCKED. Dale keeps a spare in the service cabinet in the hall."), 4); return true; }
  if (bDoorTarget && InDoorSweep(M->Player->Pos, M->Player->Radius)) { M->UI->Toast(TEXT("Step clear of the doorway before closing it."), 3); return true; }
  bUnlocked = true; bDoorTarget = !bDoorTarget; Changed(); return true;
 }
 if (!Contains(M->Player->Pos) || !WasUnlocked() || !bEverOpened) return false;
 bEntered = true;
 if (Id == TEXT("office:depart"))
 {
  if (!WantsDeparture()) return false;
  bDeparted = true; Changed(); // Save the explicit release before the captured chapter end callback.
  UE_LOG(LogS47Office, Display, TEXT("S47: office explicit departure released; actual field sheet at %.3f"), FieldSheetAt);
  if (OnDepart) OnDepart(); return true;
 }
 if (Id == TEXT("office:private")) { OpenLibrary(); return true; }
 if (Id == TEXT("office:arrayService")) return ReadLibraryDocument(TEXT("EV_DALE_ARRAY_SERVICE"));
 if (Id == TEXT("office:tape"))
 {
  M->UI->Toast(M->Story->bDark ? TEXT("The VHS deck has no power. The field sheet is beside the maintenance forms.") : TEXT("The tape will not play. The field sheet still gives the camera position."), 5);
  return true;
 }
 FString Doc;
 if (Id == TEXT("office:desk")) { bDeskSeen = true; Doc = TEXT("EV_DALE_INDEX"); }
 else if (Id == TEXT("office:folder"))
 {
  bDeskSeen = bIndexRead = true;
  if (!bFieldSheet) { bFieldSheet = true; FieldSheetAt = M->Story->Clock(); }
  Doc = TEXT("EV_DALE_INDEX");
 }
 else if (Id == TEXT("office:index")) { bIndexRead = true; Doc = TEXT("EV_DALE_INDEX"); }
 else if (Id == TEXT("office:clippings")) { bClippingsRead = true; Doc = TEXT("EV_DALE_CLIPPINGS"); }
 else if (Id == TEXT("office:note")) { bNoteRead = true; Doc = TEXT("EV_DALE_NOTE"); }
 else if (Id == TEXT("office:contact")) { bContactRead = true; Doc = TEXT("EV_DALE_CONTACT"); }
 else return false;
 Changed(); OpenDocument(Doc); M->RequestAutosave(); return true;
}

void FS47Office::Apply()
{
 if (!bReady || !M || !M->Web || !Visual) return;
 const bool Visible = M->World && M->World->Area == TEXT("saro") && M->Mode == US47Main::EMode::Play;
 Visual->Root.SetVisible(Visible);
 Visual->Leaf.SetRotation(FVector(0, -PI * .5 * DoorK, 0));
 for (auto& Part : Visual->DrawerParts) Part.Key.SetPosition(Part.Value + FVector(0, 0, -.24 * DrawerK));
 for (FS47Obj Part : Visual->KeyParts) Part.SetVisible(!bKey && (Visual->bKeyOnDresser ? Visual->bKeyPlaced : DrawerK >= .995));
 if (UBoxComponent* Pick = Visual->KeyPickBox.Get()) // ENTRANCE-USABLE-20261204: the key's pick box answers while the key lies there
 {
  const ECollisionResponse Want = Visible && !bKey && Visual->bKeyOnDresser && Visual->bKeyPlaced ? ECR_Block : ECR_Ignore;
  if (Pick->GetCollisionResponseToChannel(ECC_GameTraceChannel1) != Want) Pick->SetCollisionResponseToChannel(ECC_GameTraceChannel1, Want);
 }
 for (const auto& Entry : Visual->Objects) if (const FS47WebNode* N = M->Web->Node(Entry.Value.I)) if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(N->Comp.Get()))
  C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, Entry.Value.Shown() ? ECR_Block : ECR_Ignore);
 // bPowered belongs to RX bank 3, not the building lighting circuit. The office
 // is lit during handover before the receiver is started, and goes dark with SARO.
 const FS47Sky* Sky = M->Life && M->Life->Sky.IsValid() ? M->Life->Sky.Get() : nullptr;
 const float Daylight = Sky ? float(FMath::Clamp(Sky->Daylight(), 0., 1.)) : 0.f;
 const bool Powered = M->Story && !M->Story->bDark;
 const bool CeilingOn = Powered && (!M->RoomLights || M->RoomLights->RoomEnabled(TEXT("office")));
 if (URectLightComponent* Light = Visual->Light.Get())
 {
  Light->SetIntensity(CeilingOn ? FMath::Lerp(46.f, 32.f, Daylight) : 0.f); Light->SetVisibility(Visible && CeilingOn);
  // SARO-INSIDE-20261201: the station's one 1986 tube colour (s47.look.SaroInside; its own warm white when off), written on a change
  const FLinearColor Tube = FS47SaroInside::TubeColor(FLinearColor(1, .94f, .84f));
  if (!Light->GetLightColor().Equals(Tube, .01f)) Light->SetLightColor(Tube);
 }
 if (URectLightComponent* Light = Visual->TaskLight.Get()) Light->SetVisibility(Visible && M->Story && !M->Story->bDark);
 if (URectLightComponent* Light = Visual->DeskBounce.Get())
 {
  Light->SetIntensity((CeilingOn ? 2.2f : 0.f) + 1.2f * Daylight);
  Light->SetVisibility(Visible && (CeilingOn || Daylight > .001f) && M->Web->GetGraphicsSettings().IndirectLighting == 0);
 }
 if (URectLightComponent* Light = Visual->WindowLight.Get())
 {
  // The same sky curve as the exterior handles noon, dusk and dawn. At night
  // there is no substitute window glow, including during the SARO blackout.
  Light->SetIntensity(42.f * Daylight);
  Light->SetLightColor(FMath::Lerp(FLinearColor(.82f, .90f, 1), FLinearColor(1, .87f, .72f), Sky ? float(Sky->Evening) : 0.f));
  Light->SetVisibility(Visible && Daylight > .001f);
 }
 for (FS47Rect& Rect : M->Web->ZonesMutable(TEXT("saro"))) if (Rect.Id == TEXT("office:thresholdZone")) Rect.bEnabled = DoorOpen();
 const double Angle = PI * .5 * DoorK, EndX = HingeX + LeafWidth * FMath::Cos(Angle), EndZ = HingeZ + LeafWidth * FMath::Sin(Angle);
 for (FS47Rect& Rect : M->Web->CollidersMutable(TEXT("saro"))) if (Rect.Id == TEXT("office:doorCollider"))
 { Rect.MinX = FMath::Min(HingeX, EndX) - .035; Rect.MaxX = FMath::Max(HingeX, EndX) + .035; Rect.MinZ = FMath::Min(HingeZ, EndZ) - .035; Rect.MaxZ = FMath::Max(HingeZ, EndZ) + .035; }
}

bool FS47Office::RecoverRestoredChairPose(FVector& P, double Radius)
{
 // The same physical key/door/entry facts are used in Story and Freeform.
 // This is only an incoming current-layout save, never a general unstuck action.
 if (!Visual->bRestoredCurrentLayout || !bEntered || !bEverOpened || !WasUnlocked() ||
     M->World->Area != TEXT("saro") || M->Web->Area() != TEXT("saro") ||
     !FMath::IsFinite(P.X) || !FMath::IsFinite(P.Z) || !FMath::IsFinite(Radius) || Radius <= 0) return false;
 const FS47Rect* Room = nullptr; const FS47Rect* Chair = nullptr;
 for (const FS47Rect& Z : M->Web->Zones()) if (Z.bEnabled && Z.Id == TEXT("office:roomZone")) Room = &Z;
 for (const FS47Rect& C : M->Web->Colliders()) if (C.bEnabled && C.Id == TEXT("office:chairFoot")) Chair = &C;
 if (!Room || !Chair) return false;
 auto Overlaps = [Radius](double X, double Z, const FS47Rect& C)
 {
  // Match Walker contact tolerance: a saved point on a face remains valid.
  constexpr double E = 1e-8;
  return C.bEnabled && X + Radius > C.MinX + E && X - Radius < C.MaxX - E &&
         Z + Radius > C.MinZ + E && Z - Radius < C.MaxZ - E;
 };
 // A capsule caught against the nearest wall can have its centre just outside
 // the room. It must still touch this room and be within the chair's own vicinity.
 if (P.X + Radius < Room->MinX || P.X - Radius > Room->MaxX ||
     P.Z + Radius < Room->MinZ || P.Z - Radius > Room->MaxZ) return false;
 const double NearX = FMath::Clamp(P.X, Chair->MinX, Chair->MaxX), NearZ = FMath::Clamp(P.Z, Chair->MinZ, Chair->MaxZ);
 const bool OutsideChair = FMath::Square(P.X-NearX) + FMath::Square(P.Z-NearZ) > FMath::Square(Radius + .35);
 bool bChairObstruction = false;
 for (const FS47Rect& C : M->Web->Colliders())
  if ((C.Id == TEXT("office:chairFoot") || C.Id == TEXT("office:deskFoot") ||
       C.Id == TEXT("office:researchWall") || C.Id == TEXT("office:eastWall")) && Overlaps(P.X, P.Z, C)) bChairObstruction = true;
 if (!bChairObstruction) return false;
 constexpr double Clearance = .002, MaxRecovery = 1.25;
 const double X0 = Room->MinX + Radius + Clearance, X1 = Room->MaxX - Radius - Clearance;
 const double Z0 = Room->MinZ + Radius + Clearance, Z1 = Room->MaxZ - Radius - Clearance;
 if (X0 > X1 || Z0 > Z1) return false;
 auto Clear = [&](double X, double Z)
 {
  if (X < X0 || X > X1 || Z < Z0 || Z > Z1 || !M->Player->Walkable(X, Z)) return false;
  for (const FS47Rect& C : M->Web->Colliders()) if (Overlaps(X, Z, C)) return false;
  return true;
 };
 // Only the desk's two-centimetre travel can invalidate an otherwise clear
 // saved position outside the chair radius. Back out along the front normal.
 if (OutsideChair)
 {
  const FS47Rect* Desk = nullptr;
  for (const FS47Rect& C : M->Web->Colliders())
   if (Overlaps(P.X, P.Z, C))
   {
    if (Desk || C.Id != TEXT("office:deskFoot")) return false;
    Desk = &C;
   }
  if (!Desk || Desk->MinZ < 9.31 || Desk->MinZ > 9.33 || P.Z + Radius > 9.33 + 1e-8) return false;
  const double SafeZ = Desk->MinZ - Radius - Clearance;
  if (!Clear(P.X, SafeZ)) return false;
  UE_LOG(LogS47Office, Display, TEXT("S47: restored Operations desk edge %.6f %.6f -> %.6f %.6f"), P.X, P.Z, P.X, SafeZ);
  P.Z = SafeZ;
  return true;
 }
 // For the actual axis-aligned collider union, a nearest free point is on an
 // expanded face or its intersection with another face. Use those measured
 // boundaries, not a room-wide grid or an arbitrary fallback spawn.
 TArray<double> Xs = {FMath::Clamp(P.X, X0, X1), X0, X1};
 TArray<double> Zs = {FMath::Clamp(P.Z, Z0, Z1), Z0, Z1};
 for (const FS47Rect& C : M->Web->Colliders())
 {
  if (!C.bEnabled || C.MaxX + Radius < P.X-MaxRecovery || C.MinX - Radius > P.X+MaxRecovery ||
      C.MaxZ + Radius < P.Z-MaxRecovery || C.MinZ - Radius > P.Z+MaxRecovery) continue;
  for (double X : {C.MinX-Radius-Clearance, C.MaxX+Radius+Clearance}) if (X >= X0 && X <= X1) Xs.AddUnique(X);
  for (double Z : {C.MinZ-Radius-Clearance, C.MaxZ+Radius+Clearance}) if (Z >= Z0 && Z <= Z1) Zs.AddUnique(Z);
 }
 Xs.Sort(); Zs.Sort();
 double Best = TNumericLimits<double>::Max(); FVector At = P;
 for (double X : Xs) for (double Z : Zs)
 {
  const double Distance = FMath::Square(X-P.X) + FMath::Square(Z-P.Z);
  if (Distance > MaxRecovery*MaxRecovery || Distance >= Best || !Clear(X, Z)) continue;
  Best = Distance; At.X = X; At.Z = Z;
 }
 if (Best == TNumericLimits<double>::Max()) return false;
 UE_LOG(LogS47Office, Display, TEXT("S47: restored current-layout chair overlap recovered %.3f %.3f -> %.3f %.3f; office facts and view preserved"), P.X, P.Z, At.X, At.Z);
 P = At; return true;
}

bool FS47Office::MigrateRestoredPose(FVector& P, double Radius)
{
 if (!bReady || !M || !M->Player || !M->World || !M->Web) return false;
 if (!Visual->bRecoverLegacyPose) return RecoverRestoredChairPose(P, Radius);
 Visual->bRecoverLegacyPose = false;
 const FVector Before = P;
 if (M->World->Area != TEXT("saro") || !InBox(Before, -1.1, 2.05, -2, 4, 6.0, 10.31)) return false;
 auto Clear = [&](double X, double Z)
 {
  if (!M->Player->Walkable(X, Z)) return false;
  for (const FS47Rect& C : M->Web->Colliders()) if (C.bEnabled && X + Radius > C.MinX && X - Radius < C.MaxX && Z + Radius > C.MinZ && Z - Radius < C.MaxZ) return false;
  return true;
 };
 if (Clear(P.X, P.Z)) return false;
 const bool bKeepInside = bEntered && WasUnlocked() && Before.Z >= 6.8;
 double Best = TNumericLimits<double>::Max(); FVector At = Before;
 for (int32 X = -10; X <= 30; ++X) for (int32 Z = 106; Z <= 196; ++Z)
 {
  const double PX = X * .05, PZ = Z * .05;
  if (bKeepInside && PZ < 6.8 + FrontOffset + Radius + .02) continue;
  if (!Clear(PX, PZ)) continue;
  const double Distance = FMath::Square(PX - Before.X) + FMath::Square(PZ - Before.Z);
  if (Distance < Best) { Best = Distance; At = FVector(PX, 0, PZ); }
 }
 if (Best == TNumericLimits<double>::Max())
 {
  // Do not mark a failed migration complete in a future save.
  Visual->bRecoverLegacyPose = true;
  Visual->bMigrationFailed = true;
  UE_LOG(LogS47Office, Error, TEXT("S47: legacy interior pose has no clear local recovery at %.3f %.3f"), Before.X, Before.Z);
  return false;
 }
 P = At;
 UE_LOG(LogS47Office, Display, TEXT("S47: legacy interior pose migrated %.3f %.3f -> %.3f %.3f before Flow placement; story/key/documents/view preserved"), Before.X, Before.Z, At.X, At.Z);
 return true;
}

void FS47Office::Step(double Dt)
{
 // Shared room mechanics: Main ticks this in both modes. Story progression is
 // filtered at SyncFacts/Departure, not by freezing the door, drawer and lights.
 if (!bBuilt) Init(); if (!bReady) return;
 // A case without an incoming pose has nothing to migrate. Flow handles saved
 // poses before its walkability gate, while their original coordinates exist.
 if (Visual->bRecoverLegacyPose && !Visual->bMigrationFailed && M && M->Flow && !M->Flow->bStarting) Visual->bRecoverLegacyPose = false;
 if (!bDoorTarget && DoorK > 0 && M && M->Player && M->World && M->World->Area == TEXT("saro") && InDoorSweep(M->Player->Pos, M->Player->Radius))
 { bDoorTarget = true; if (M) M->RequestAutosave(); }
 const bool WasOpen = DoorOpen();
 const double SafeDt = FMath::Clamp(Dt, 0., .1);
 if (Visual->bOwnedPreparing && M && M->Web)
 {
  Visual->OwnedRetryWait -= SafeDt;
  if (Visual->OwnedRetryWait <= 0)
  {
   const bool bOwnedReady = S47OfficeOwned::Build(M->Web, &Visual->bOwnedPreparing);
   Visual->OwnedRetryWait = .25;
   if (!bOwnedReady && !Visual->bOwnedPreparing && Visual->bOwnedFootprint)
   {
    for (FS47Rect& Rect : M->Web->CollidersMutable(TEXT("saro"))) if (Rect.Id == TEXT("office:ownedOpenBox")) Rect.bEnabled = false;
    Visual->bOwnedFootprint = false; // A genuinely unavailable optional set retains the baseline.
   }
  }
 }
 DoorK = FMath::Clamp(DoorK + (bDoorTarget ? 1 : -1) * SafeDt * 1.8, 0., 1.);
 DrawerK = FMath::Clamp(DrawerK + (bDrawerTarget ? 1 : -1) * SafeDt * 3.0, 0., 1.);
 if (Visual->bKeyOnDresser && !Visual->bKeyPlaced && bReady) { Visual->KeyRetry -= SafeDt; if (Visual->KeyRetry <= 0) { Visual->KeyRetry = 1; PlaceKeyOnDresser(); } }
 Apply();
 if (!WasOpen && DoorOpen()) { bEverOpened = true; Changed(); }
 if (!bEntered && WasUnlocked() && bEverOpened && Here() && Contains(M->Player->Pos)) { bEntered = true; Changed(); }
 SyncWait -= SafeDt;
 if (SyncWait <= 0) { SyncFacts(); SyncWait = .25; }
 if (Visual->Tv) Visual->Tv->Step(SafeDt);
}

S47J::FObj FS47Office::Save() const
{
 auto O = S47J::New(); S47J::Set(O, TEXT("v"), 1); S47J::Set(O, TEXT("interiorLayout"), Visual->bRecoverLegacyPose ? 1 : 2); S47J::Set(O, TEXT("routeVersion"), 1); S47J::Set(O, TEXT("routeRequired"), bRequired);
 S47J::Set(O, TEXT("key"), bKey); S47J::Set(O, TEXT("unlocked"), WasUnlocked()); S47J::Set(O, TEXT("everOpened"), bEverOpened);
 S47J::Set(O, TEXT("entered"), bEntered); S47J::Set(O, TEXT("doorInspected"), bDoorInspected); S47J::Set(O, TEXT("doorOpen"), bDoorTarget); S47J::Set(O, TEXT("drawerOpen"), bDrawerTarget);
 S47J::Set(O, TEXT("deskSeen"), bDeskSeen); S47J::Set(O, TEXT("indexRead"), bIndexRead); S47J::Set(O, TEXT("clippingsRead"), bClippingsRead);
 S47J::Set(O, TEXT("noteRead"), bNoteRead); S47J::Set(O, TEXT("contactRead"), bContactRead); S47J::Set(O, TEXT("fieldSheet"), bFieldSheet);
 if (bFieldSheet && FMath::IsFinite(FieldSheetAt)) S47J::Set(O, TEXT("fieldSheetAt"), FieldSheetAt);
 TArray<TSharedPtr<FJsonValue>> Read; for (const FString& Id : ReadDocuments) if (DocumentRead(Id)) Read.Add(MakeShared<FJsonValueString>(Id));
 O->SetArrayField(TEXT("readDocuments"), Read);
 if (bTvOff) S47J::Set(O, TEXT("tvOff"), true); // (an optional field: a set left on saves as it always did)
 S47J::Set(O, TEXT("hasFieldSheet"), HasFieldSheet()); S47J::Set(O, TEXT("departed"), DepartureReleased()); return O;
}

bool FS47Office::SelfTest(TArray<FString>& Lines)
{
 bool Ok = true;
 auto Check = [&](bool Value, const TCHAR* Why) { Lines.Add(FString(Value ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("Office optional papers: ") + Why); Ok &= Value; };
 FS47Office A(nullptr), B(nullptr);
 A.bKey = A.bUnlocked = A.bEverOpened = A.bEntered = true;
 A.ReadDocuments = {TEXT("EV_DALE_SKYLOG")};
 const auto Actual = A.Save(); B.Begin(S47J::Clone(Actual));
 Check(B.DocumentRead(TEXT("EV_DALE_SKYLOG")) && !B.DocumentRead(TEXT("EV_DALE_WITNESS")), TEXT("one opened page restores without reading the collection"));
 auto Old = S47J::Clone(Actual); Old->RemoveField(TEXT("readDocuments")); B.Begin(Old);
 Check(!B.DocumentRead(TEXT("EV_DALE_SKYLOG")), TEXT("old office save gains no new optional read"));
 auto Locked = S47J::Clone(Actual); S47J::Set(Locked, TEXT("key"), false); B.Begin(Locked);
 Check(!B.DocumentRead(TEXT("EV_DALE_SKYLOG")), TEXT("read list without actual entry and own key is ignored"));
 auto Invalid = S47J::Clone(Actual); Invalid->SetArrayField(TEXT("readDocuments"), {MakeShared<FJsonValueString>(TEXT("EV_DALE_SKYLOG")), MakeShared<FJsonValueBoolean>(true)}); B.Begin(Invalid);
 Check(!B.DocumentRead(TEXT("EV_DALE_SKYLOG")), TEXT("mixed invalid read-list types give no partial credit"));
 auto Unknown = S47J::Clone(Actual); S47J::Set(Unknown, TEXT("readDocuments"), TArray<FString>{TEXT("VHS_DALE_FIELD_01")}); B.Begin(Unknown);
 Check(!B.DocumentRead(TEXT("VHS_DALE_FIELD_01")), TEXT("a film ID cannot be acknowledged as an opened paper"));
 Check(LibraryDocumentIds().Num() == 7 && !LibraryDocumentIds().Contains(TEXT("EV_DALE_INDEX")), TEXT("six optional texts and separate service appendix preserve T02 index identity"));
 // STORY-OUT-20261123: Freeform's office opens Dale's papers from Freeform's own holder now (slice 5, S47OfficePapers.h), no longer from
 // the evening host's pack; its check replaces slice 3's (that all eleven are in an evening pack of its own).
 Ok &= FS47OfficePapers::SelfTest(Lines);
 // No world/renderer required: the production step still animates the physical
 // targets in Freeform, while even a permissive chapter callback cannot depart.
 US47Main* ModeHost=NewObject<US47Main>();ModeHost->SessionMode=ES47SessionMode::Freeform;
 FS47Office SharedRoom(ModeHost);SharedRoom.bBuilt=SharedRoom.bReady=true;
 SharedRoom.bDoorTarget=SharedRoom.bDrawerTarget=true;SharedRoom.Step(.1);
 Check(SharedRoom.DoorK>0 && SharedRoom.DrawerK>0,TEXT("Freeform room step advances door and drawer targets"));
 SharedRoom.bKey=SharedRoom.bUnlocked=SharedRoom.bEverOpened=SharedRoom.bEntered=SharedRoom.bFieldSheet=true;
 int32 DepartureQueries=0;SharedRoom.CanDepart=[&DepartureQueries]{++DepartureQueries;return true;};
 Check(!SharedRoom.WantsDeparture() && DepartureQueries==0 && SharedRoom.HasFieldSheet(),TEXT("Freeform retains the local field sheet without querying story departure"));
 SharedRoom.bDeparted=true;
 Check(!SharedRoom.DepartureReleased() && !S47J::Bool(SharedRoom.Save(),TEXT("departed")),TEXT("Freeform cannot restore or publish a story departure"));
 ModeHost->SessionMode=ES47SessionMode::Story;SharedRoom.bDeparted=false;
 Check(SharedRoom.WantsDeparture() && DepartureQueries==1,TEXT("Story still queries its existing departure requirements"));
 SharedRoom.bDeparted=true;
 Check(SharedRoom.DepartureReleased(),TEXT("Story retains an explicitly released departure"));
 Ok &= FS47OfficeTv::SelfTest(Lines);
 Ok &= SS47Dev::SelfTest(Lines); // FIX10-6: where a group stands in the F10 screen, and what a search finds
 Ok &= SS47DevMenu::SelfTest(Lines); // DEV-MENU-20261203: the F10 panel's categories, settings and search
 return Ok;
}
