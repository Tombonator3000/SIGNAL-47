#include "S47OfficeOwned.h"

#include "S47OptionalMeshPart.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshResources.h"

namespace S47OfficeOwned
{
namespace
{
 const FString AssetRoot(TEXT("/Game/Licensed/SaroInteriors/"));
 const FString Prefix(TEXT("officeOwned:"));
 struct FAsset
 {
  const TCHAR* Name; const TCHAR* Material; int32 Triangles;
  FVector MinCm, MaxCm;
 };
 // Geometry metadata only, measured from the historical source FBX. Rejected
 // r3 PBR is not accepted here. Root separately binds the r4 import/fresh reader.
 const FAsset Assets[] = {
  // The original FBX has 14386 faces including 192 exact zero-area faces.
  // Native import verifies all 14194 finite faces and oriented UV corners.
  {TEXT("SM_InteriorOwned_SignalCable"),TEXT("M_InteriorOwned_SignalCable"),14194,
   FVector(-19.619182,-24.127245,0),FVector(19.619183,24.127245,5.556832)},
  {TEXT("SM_InteriorOwned_ArchiveBox"),TEXT("M_InteriorOwned_ArchiveBox"),660,
   FVector(-21.248490,-17.048046,0),FVector(21.248490,17.048049,25.016913)},
  {TEXT("SM_InteriorOwned_ArchiveBoxBody"),TEXT("M_InteriorOwned_ArchiveBox"),515,
   FVector(-20.562333,-16.256168,0),FVector(20.706266,16.465151,24.816093)},
  {TEXT("SM_InteriorOwned_ArchiveBoxLid"),TEXT("M_InteriorOwned_ArchiveBox"),145,
   FVector(-21.248490,-17.048046,21.416675),FVector(21.248490,17.048049,25.016913)}
 };
 const TCHAR* Ids[] = {TEXT("signalCable"),TEXT("deskArchiveBox"),TEXT("openArchiveBody"),TEXT("openArchiveLid")};
 const TCHAR* PaperNames[] = {TEXT("office:fieldFolder"),TEXT("office:workingIndex"),TEXT("office:clippings"),
  TEXT("office:foldedNote"),TEXT("office:contactCard"),TEXT("office:deskForms"),TEXT("office:privateFolder"),TEXT("office:arrayServiceSheet")};
 struct FPaper { FString Name; int32 Node=-1; FBox Bounds=FBox(ForceInit); };
 struct FInstance { int32 Node=-1; TWeakObjectPtr<UStaticMeshComponent> Component; FTransform Wanted; };
 struct FInstalled { int32 Parent=-1; TWeakObjectPtr<UStaticMeshComponent> Desk; TArray<FInstance> Parts; TArray<FPaper> Papers; };
 TMap<TWeakObjectPtr<AS47Web>,FInstalled> Installed;

 bool Fail(FString& Why, const FString& Message) { Why=Message; return false; }
 FString ObjectPath(const FString& Package) { return Package+TEXT(".")+FPackageName::GetShortName(Package); }
 FTransform Three(const FVector& P, double X=0)
 {
  double M[16]; S47Three::Compose(P,S47Three::Euler(X,0,0),FVector::OneVector,M); return S47Three::MatToUE(M);
 }
 // The adopted desk is authoritative. Its UE Y (centimetres) is Three Z (metres).
 // Read it on each actual placement attempt and again in Audit, never from a previous Web.
 UStaticMeshComponent* ReadDesk(AS47Web* W, int32 Room, double& Shift)
 {
  UStaticMeshComponent* Desk=nullptr;
  for (int32 I=0;I<W->PartCount();++I)
  {
   const FS47WebNode* N=W->Node(I);
   if (!N || N->Name!=TEXT("office:desk")) continue;
   if (Desk || N->Parent!=Room) return nullptr;
   Desk=Cast<UStaticMeshComponent>(N->Comp.Get());
   if (!IsValid(Desk) || !Desk->IsRegistered() || Desk->GetWorld()!=W->GetWorld() || !IsValid(Desk->GetStaticMesh()) ||
       Desk->GetStaticMesh()->GetPathName()!=TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_PI_TankerDesk.retro_office_props_PI_TankerDesk")) return nullptr;
   const FTransform& T=Desk->GetComponentTransform();
   const FVector P=T.GetLocation();
   const double Dy=P.Y-973.;
   if (T.ContainsNaN() || !T.GetScale3D().Equals(FVector::OneVector,1.e-6) ||
       !T.GetRotation().Equals(FQuat(FVector::UpVector,UE_DOUBLE_PI),1.e-6) ||
       FMath::Abs(P.X-37.)>1.e-5 || FMath::Abs(P.Z-1.)>1.e-5 ||
       !S47Three::ToUE(W->NodeWorldThree(I).GetLocation()).Equals(P,1.e-5)) return nullptr;
   if (Desk->GetOwner()==W)
   {
    if (FMath::Abs(Dy)>1.e-5) return nullptr;
    Shift=0.;
   }
   else
   {
    const auto* Part=Cast<AS47OptionalMeshPart>(Desk->GetOwner());
    if (!IsValid(Part) || Part->StaticMeshComponent.Get()!=Desk ||
        !Part->ActorHasTag(TEXT("S47SaroPart.dale.dale-worktable")) || Dy<0. || Dy>2.) return nullptr;
    Shift=Dy*.01;
   }
  }
  return Desk;
 }
 FVector Position(int32 Index, double Shift)
 {
  if (Index==0) return FVector(-.47,.175,7.75); // Lower shelf top .1735m, 1.5mm clearance.
  if (Index==1) return FVector(.37,.008,9.83+Shift); // Inside the actual desk kneehole, before its rear panel.
  if (Index==2) return FVector(-.60,.008,8.70);
  // The removable lid keeps its original shared mesh origin. Its actual rear
  // low point is propped on the body's rear top rim, rather than rotated about
  // the floor origin. No hinge hardware or interactive state is invented.
  const FVector SourceContact(0,.214739099,.170266151), BodyContact(-.604,.256160928,8.864651513);
  return BodyContact-S47Three::Euler(FMath::DegreesToRadians(75.),0,0).RotateVector(SourceContact);
 }
 FTransform Wanted(int32 Index, double Shift) { return Three(Position(Index,Shift),Index==3?FMath::DegreesToRadians(75.):0); }

 bool MaterialMaps(UMaterialInterface* Material, const FAsset& Spec, bool& Preparing, FString& Why)
 {
  const FString MaterialPackage=AssetRoot+TEXT("Materials/")+Spec.Material;
  if (!Material || !Cast<UMaterial>(Material) || Material->GetPathName()!=ObjectPath(MaterialPackage) ||
      Material->GetBlendMode()!=BLEND_Opaque || Material->IsTwoSided())
   return Fail(Why,FString(Spec.Name)+TEXT(" original opaque native material identity differs"));
  FLinearColor Color, Emissive; float Strength=0;
  if (!Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("TextureTint")),Color) || !Color.Equals(FLinearColor::White,.0001f) ||
      !Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")),Emissive) ||
      FMath::Max3(FMath::Abs(Emissive.R),FMath::Abs(Emissive.G),FMath::Abs(Emissive.B))>.0001f ||
      !Material->GetScalarParameterValue(FMaterialParameterInfo(TEXT("NormalStrength")),Strength) || !FMath::IsNearlyEqual(Strength,1.f,.0001f))
   return Fail(Why,FString(Spec.Name)+TEXT(" neutral colour, nonemissive or full-strength normal parameters differ"));
  TArray<UTexture*> Used; Material->GetUsedTextures(Used);
  TSet<UTexture*> Unique; for (UTexture* T:Used) if (T) Unique.Add(T);
  if (Unique.Num()!=4) return Fail(Why,FString(Spec.Name)+FString::Printf(TEXT(" uses %d distinct textures, expected four native PBR maps"),Unique.Num()));
  TArray<UTexture2D*> Maps;
  for (const TCHAR* Role:{TEXT("base_color"),TEXT("roughness"),TEXT("metallic"),TEXT("normal")})
  {
   const FString Name=FString(TEXT("T_"))+Spec.Material+TEXT("_")+Role;
   const FString Path=ObjectPath(AssetRoot+TEXT("Materials/Textures/")+Name);
   UTexture2D* Found=nullptr;
   for (UTexture* T:Unique) if (T->GetPathName()==Path) Found=Cast<UTexture2D>(T);
   if (!Found || Found->SRGB!=(FString(Role)==TEXT("base_color")))
    return Fail(Why,FString(Spec.Name)+TEXT(" missing or incorrectly colour-spaced used map ")+Role+TEXT(" at ")+Path);
   const bool Normal=FString(Role)==TEXT("normal");
   if (Found->CompressionSettings!=(Normal?TC_Normalmap:TC_Default))
    return Fail(Why,FString(Spec.Name)+TEXT(" unexpected compression on used ")+Role+TEXT(" map"));
#if WITH_EDITORONLY_DATA
   if (Normal && Found->bFlipGreenChannel) return Fail(Why,FString(Spec.Name)+TEXT(" normal map has unexpected green-channel inversion"));
#endif
   Maps.Add(Found);
  }
  // Resource readiness is checked only after every map's type/path/colour space
  // and normal/compression contract passed. A bad later map must beat Preparing.
  for (UTexture2D* Map:Maps) if (Map->GetSizeX()<256 || Map->GetSizeY()<256)
  {
   Preparing=true;
   if (Why.IsEmpty()) Why=FString(Spec.Name)+TEXT(" awaiting native map dimensions: ")+Map->GetPathName();
  }
  return true;
 }
 bool AssetValid(UStaticMesh* Mesh, const FAsset& Spec, bool& Preparing, FString& Why)
 {
  if (!Mesh || Mesh->GetPathName()!=ObjectPath(AssetRoot+Spec.Name) || Mesh->GetStaticMaterials().Num()!=1 || !Mesh->bSupportRayTracing)
   return Fail(Why,FString(Spec.Name)+TEXT(" missing typed private mesh, single slot or RT support"));
  const bool MeshPreparing=Mesh->IsCompiling();
  const FStaticMaterial& Slot=Mesh->GetStaticMaterials()[0];
  if (Slot.MaterialSlotName.ToString()!=Spec.Material) return Fail(Why,FString(Spec.Name)+TEXT(" original material slot name differs"));
  const UBodySetup* Body=Mesh->GetBodySetup();
  if (!Body || Body->DefaultInstance.GetCollisionEnabled()!=ECollisionEnabled::NoCollision || Body->DefaultInstance.GetCollisionProfileName()!=TEXT("NoCollision"))
   return Fail(Why,FString(Spec.Name)+TEXT(" native decorative NoCollision default differs"));
  if (!MeshPreparing)
  {
   const FStaticMeshRenderData* Render=Mesh->GetRenderData();
   if (!Render || Render->LODResources.Num()!=3) return Fail(Why,FString(Spec.Name)+TEXT(" three native render LODs absent"));
   if (Mesh->GetNumTriangles(0)!=Spec.Triangles || Mesh->GetNumTriangles(1)>=Spec.Triangles ||
       Mesh->GetNumTriangles(1)<=Mesh->GetNumTriangles(2) || Mesh->GetNumTriangles(2)<=0)
    return Fail(Why,FString(Spec.Name)+TEXT(" native triangle identity or decreasing LODs differ"));
   const FBox Bounds=Mesh->GetBoundingBox();
   if (!Bounds.IsValid || !Bounds.Min.Equals(Spec.MinCm,.2) || !Bounds.Max.Equals(Spec.MaxCm,.2))
    return Fail(Why,FString(Spec.Name)+TEXT(" native metric bounds or shared source origin differ"));
   for (const FStaticMeshLODResources& LOD:Render->LODResources)
   {
    if (LOD.Sections.Num()!=1 || LOD.Sections[0].MaterialIndex!=0 || LOD.Sections[0].bEnableCollision ||
        LOD.VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords()<1)
     return Fail(Why,FString(Spec.Name)+TEXT(" actual render slot, collision section or atlas UV differs"));
   }
  }
  // Do not force async mesh completion through GetRenderData/triangle getters.
  // Their full render/UV/bounds contract is mandatory on the ready retry.
  if (!MaterialMaps(Slot.MaterialInterface,Spec,Preparing,Why)) return false;
  if (MeshPreparing)
  { Preparing=true; if (Why.IsEmpty()) Why=FString(Spec.Name)+TEXT(" awaiting native mesh compilation"); }
  return true;
 }
 bool LoadAssets(TArray<UStaticMesh*>& Meshes, FString& Why, bool* bPreparing=nullptr)
 {
  if (bPreparing) *bPreparing=false;
  Meshes.Reset();
  bool Invalid=false; FString Failure, Pending;
  // Load the complete population first. A low-resolution first texture must not
  // prevent the remaining box/body/lid packages from beginning preparation.
  for (const FAsset& Spec:Assets)
  {
   const FString Package=AssetRoot+Spec.Name;
   // Optional licensed content must not emit failed LoadObject errors on a public clone.
   if (!FPackageName::DoesPackageExist(Package))
   { Meshes.Add(nullptr); Invalid=true; if (Failure.IsEmpty()) Failure=TEXT("private native asset absent: ")+Package; continue; }
   UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*ObjectPath(Package));
   Meshes.Add(Mesh);
  }
  for (UStaticMesh* Mesh:Meshes) if (Mesh)
   for (const FStaticMaterial& Slot:Mesh->GetStaticMaterials()) if (Slot.MaterialInterface)
   { TArray<UTexture*> Used; Slot.MaterialInterface->GetUsedTextures(Used); }
  bool AnyPreparing=false;
  for (int32 I=0;I<Meshes.Num();++I)
  {
   bool Preparing=false; FString Detail;
   if (!AssetValid(Meshes[I],Assets[I],Preparing,Detail))
   { Invalid=true; if (Failure.IsEmpty()) Failure=Detail; }
   else if (Preparing)
   { AnyPreparing=true; if (Pending.IsEmpty()) Pending=Detail; }
  }
  // A real failure anywhere has precedence over pending resources elsewhere.
  if (Invalid) return Fail(Why,Failure);
  if (AnyPreparing)
  { if (bPreparing) *bPreparing=true; return Fail(Why,Pending); }
  return true;
 }
 bool Papers(const FS47Obj& Root, TArray<FPaper>& Out, FString& Why)
 {
  for (const TCHAR* Name:PaperNames)
  {
   const FS47Obj Obj=Root.Find(Name); const FBox Bounds=Obj?Obj.WorldBox():FBox(ForceInit);
   if (!Obj || !Bounds.IsValid) return Fail(Why,TEXT("original live paper absent: ")+FString(Name));
   Out.Add({Name,Obj.I,Bounds});
  }
  return true;
 }
}

bool Build(AS47Web* W, bool* bPreparing)
{
 if (bPreparing) *bPreparing=false;
 if (!W || !W->IsLoaded() || FParse::Param(FCommandLine::Get(),TEXT("S47OfficeOwnedOff")) ||
     FParse::Param(FCommandLine::Get(),TEXT("S47PropsOff"))) return false;
 if (Installed.Contains(W)) { TArray<FString> Lines; return Audit(W,Lines); }
 const FS47Obj Annex=W->Obj(TEXT("annex.group")), Root=Annex?Annex.Find(TEXT("operations:room")):FS47Obj();
 const FS47WebNode* Parent=Root?W->Node(Root.I):nullptr;
 if (!Parent || !Parent->Comp.IsValid() || !W->NodeWorldThree(Root.I).Equals(FTransform::Identity,.0001) ||
     !Parent->Comp->GetComponentTransform().Equals(FTransform::Identity,.001)) return false;
 USceneComponent* ParentComponent=Parent->Comp.Get(); // AdoptNode may reallocate W's node array.
 for (int32 I=0;I<W->PartCount();++I) if (const FS47WebNode* N=W->Node(I);N && N->Name.StartsWith(Prefix))
 { UE_LOG(LogTemp,Warning,TEXT("S47: owned Office props skipped: partial or unregistered existing component set")); return false; }
 FInstalled Candidate; Candidate.Parent=Root.I; TArray<UStaticMesh*> Meshes; FString Why, PaperWhy; bool Preparing=false;
 const bool Ready=LoadAssets(Meshes,Why,&Preparing), PaperReady=Papers(Root,Candidate.Papers,PaperWhy);
 if ((!Ready && !Preparing) || !PaperReady)
 { UE_LOG(LogTemp,Warning,TEXT("S47: owned Office props skipped: %s; baseline retained"),*(PaperReady?Why:PaperWhy)); return false; }
 if (Preparing)
 {
  if (bPreparing) *bPreparing=true;
  UE_LOG(LogTemp,Display,TEXT("S47: owned Office props Preparing: %s; all packages loaded, no components placed"),*Why);
  return false;
 }
 double Shift=0.;
 Candidate.Desk=ReadDesk(W,Root.I,Shift);
 if (!Candidate.Desk.IsValid())
 { UE_LOG(LogTemp,Warning,TEXT("S47: owned Office props skipped: missing, ambiguous or invalid office:desk binding")); return false; }
 double LowestPaper=100;
 for (const FPaper& P:Candidate.Papers) LowestPaper=FMath::Min(LowestPaper,P.Bounds.Min.Y);
 for (int32 I=0;I<Meshes.Num();++I)
  if (S47Three::ToThree(Meshes[I]->GetBoundingBox().TransformBy(Wanted(I,Shift)).Max).Y>=LowestPaper-.02)
  { UE_LOG(LogTemp,Warning,TEXT("S47: owned Office props skipped: source prop exceeds protected paper underside")); return false; }
 // All four assets, their original materials/maps and eight paper surfaces have
 // passed before any new component is created. Never hide the baseline furniture.
 for (int32 I=0;I<Meshes.Num();++I)
 {
  const FString Name=Prefix+Ids[I]; UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(W,*Name);
  C->SetupAttachment(ParentComponent); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes[I]);
  C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCastShadow(true); W->AddInstanceComponent(C); C->RegisterComponent(); C->SetWorldTransform(Wanted(I,Shift));
  const int32 Node=W->AdoptNode(C,Root.I,Name);
  // AdoptNode initially records position only; set the tipped lid's genuine Three
  // rotation too so component and named scene-node transforms agree in audits.
  W->SetPosition(Node,Position(I,Shift)); W->SetRotation(Node,I==3?FMath::DegreesToRadians(75.):0,0,0);
  Candidate.Parts.Add({Node,C,Wanted(I,Shift)});
 }
 Installed.Add(W,MoveTemp(Candidate));
 UE_LOG(LogTemp,Display,TEXT("S47: owned Office props placed: cable on lower trolley shelf, closed desk box, open body and supported removable lid; native bindings only, bake and visual acceptance separate"));
 TArray<FString> Lines;
 if (Audit(W,Lines)) return true;
 // A post-placement programming/binding error must still retain the baseline.
 // Adopted nodes hold weak components and never become gameplay handles.
 if (FInstalled* Set=Installed.Find(W)) for (FInstance& Part:Set->Parts) if (UStaticMeshComponent* C=Part.Component.Get()) C->DestroyComponent();
 Installed.Remove(W);
 for (const FString& Line:Lines) UE_LOG(LogTemp,Warning,TEXT("S47: %s"),*Line);
 return false;
}

bool Audit(AS47Web* W, TArray<FString>& Lines)
{
 const FInstalled* Set=W?Installed.Find(W):nullptr;
 if (!Set || Set->Parts.Num()!=4)
 {
  TArray<UStaticMesh*> Check; FString Missing;
  if (W && !LoadAssets(Check,Missing)) Lines.Add(TEXT("Owned Office props FAIL: ")+Missing);
  else Lines.Add(TEXT("Owned Office props FAIL: complete private native set not installed; baseline may be retained"));
  return false;
 }
 TArray<UStaticMesh*> Meshes; FString Why;
 if (!LoadAssets(Meshes,Why)) { Lines.Add(TEXT("Owned Office props FAIL: ")+Why); return false; }
 bool Good=true; const FS47WebNode* Parent=W->Node(Set->Parent);
 if (!Parent || !Parent->Comp.IsValid() || Parent->Name!=TEXT("operations:room"))
 { Lines.Add(TEXT("Owned Office props FAIL: original Operations parent identity differs")); return false; }
 double Shift=0.;
 if (!Set->Desk.IsValid() || ReadDesk(W,Set->Parent,Shift)!=Set->Desk.Get())
 { Lines.Add(TEXT("Owned Office props FAIL: office:desk binding differs")); return false; }
 for (int32 I=0;I<Set->Parts.Num();++I)
 {
  const FInstance& P=Set->Parts[I]; UStaticMeshComponent* C=P.Component.Get(); const FS47WebNode* N=W->Node(P.Node);
  const bool NodeBound=C && N && N->Comp.Get()==C && N->Parent==Set->Parent && N->Name==Prefix+Ids[I];
  const bool ParentBound=C && C->GetAttachParent()==Parent->Comp.Get();
  const bool MeshBound=C && C->GetStaticMesh()==Meshes[I];
  const bool MaterialBound=C && C->GetNumOverrideMaterials()==0 && C->GetMaterial(0)==Meshes[I]->GetStaticMaterials()[0].MaterialInterface;
  const bool CollisionBound=C && C->GetCollisionEnabled()==ECollisionEnabled::NoCollision && C->GetCollisionProfileName()==TEXT("NoCollision");
  const bool ComponentTransform=C && P.Wanted.Equals(Wanted(I,Shift),.001) && C->GetComponentTransform().Equals(P.Wanted,.001);
  const bool NodeTransform=W->NodeWorldThree(P.Node).Equals(FTransform(S47Three::Euler(I==3?FMath::DegreesToRadians(75.):0,0,0),Position(I,Shift),FVector::OneVector),.00001);
  const bool Unusable=C && W->UsableAt(C).IsEmpty();
  if (I==1 && C)
   Lines.Add(FString::Printf(TEXT("Owned Office desk link shift_cm=%.6f desk_y=%.6f box_y=%.6f"),
    Shift*100.,Set->Desk->GetComponentLocation().Y,C->GetComponentLocation().Y));
  const bool Bound=NodeBound && ParentBound && MeshBound && MaterialBound && CollisionBound && ComponentTransform && NodeTransform && Unusable;
  if (!Bound) Lines.Add(FString::Printf(TEXT("Owned Office %s binding diagnostics node=%d parent=%d mesh=%d material=%d collision=%d componentTransform=%d nodeTransform=%d noInteraction=%d overrides=%d usable=%s actual=%s wanted=%s"),
   Ids[I],NodeBound,ParentBound,MeshBound,MaterialBound,CollisionBound,ComponentTransform,NodeTransform,Unusable,C?C->GetNumOverrideMaterials():-1,C?*W->UsableAt(C):TEXT("<no component>"),C?*C->GetComponentTransform().ToString():TEXT("<no component>"),*P.Wanted.ToString()));
  Good &= Bound;
  Lines.Add(FString::Printf(TEXT("Owned Office %s %s: original mesh/material, four used PBR maps, parent, shared-origin transform, NoCollision and no interaction override"),Ids[I],Bound?TEXT("PASS"):TEXT("FAIL")));
 }
 for (const FPaper& P:Set->Papers)
 {
  const FS47WebNode* N=W->Node(P.Node); const FBox Actual=N?W->ObjAt(P.Node).WorldBox():FBox(ForceInit);
  const bool Same=N && N->Name==P.Name && Actual.IsValid && Actual.Min.Equals(P.Bounds.Min,.0001) && Actual.Max.Equals(P.Bounds.Max,.0001);
  Good &= Same; Lines.Add(TEXT("Owned Office protected paper ")+P.Name+(Same?TEXT(" PASS: original node and bounds unchanged"):TEXT(" FAIL: original node or bounds differs")));
 }
 Lines.Add(TEXT("Owned Office audit scope: native types, geometry metadata, original material/texture identities and transforms. Bake pixels, appearance and gameplay collision route are separate acceptance."));
 return Good;
}
}
