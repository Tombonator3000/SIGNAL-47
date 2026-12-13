// Native SARO visitor lot, small Blender-authored signs and the ramp entrance.
#include "S47SaroArrival.h"
#include "S47Atmos.h"
#include "S47Fab1116.h"
#include "S47SaroSurfaces.h"
#include "S47SaroLight.h"
#include "S47Web.h"
#include "S47WorldLayer.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47Obj.h"
#include "S47Three.h"
#include "S47Night.h"
#include "S47Main.h"
#include "S47Story.h"
#include "S47Timeline.h"
#include "Components/RectLightComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StaticMeshResources.h"
#include "Misc/PackageName.h"
#include "RenderUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroArrival,Log,All);
namespace
{
 struct FSignPatch { UStaticMeshComponent* Comp=nullptr; UStaticMesh* Mesh=nullptr; int32 Removed=0,Kept=0; };
 bool OldSignPoint(const FVector3f& U)
 {
  const FVector P=S47Three::ToThree(FVector(U));
  return P.X>=-14.76&&P.X<=-14.24&&P.Y>=-.62&&P.Y<=.66&&P.Z>=18.99&&P.Z<=22.61;
 }
 bool OldFoot(double X0,double X1,double Z0,double Z1)
 {return FMath::Abs(X0+14.8)<.025&&FMath::Abs(X1+14.2)<.025&&FMath::Abs(Z0-19.05)<.025&&FMath::Abs(Z1-22.55)<.025;}
 const FVector NewSign(-7.3,-.6,15.5),SignDelta(7.2,0,-5.3);
 // One consistent finish above the desert, with the original gameplay floor retained.
 constexpr double FinishOffset=.024;
 struct FBounds {double X0,X1,Y0,Y1,Z0,Z1;};
 // Exact remaining 19 original axis-aligned concrete boxes from immutable g435.
 const FBounds Physics[]={
 {7.7,8,-.6,-.155,-12.6,-11.4},{7.4,7.7,-.6,-.31,-12.6,-11.4},{7.1,7.4,-.6,-.465,-12.6,-11.4},
 {3.55,5.05,-.6,-.48,6.9,9.9},{-4.425,-4.175,-.6,-.3,17.2,18},{-3.025,-2.775,-.6,-.3,17.2,18},
 {-1.35,-.65,-.62,-.56,-6.9,-5.9},{-1.35,-.65,-.62,-.56,-7.95,-6.95},{-1.35,-.65,-.62,-.56,-9,-8},
 {-1.35,-.65,-.62,-.56,-10.05,-9.05},{-1.35,-.65,-.62,-.56,-11.1,-10.1},{-1.35,-.65,-.62,-.56,-12.15,-11.15},
 {-1.35,-.65,-.62,-.56,-13.2,-12.2},{-1.35,-.65,-.62,-.56,-14.25,-13.25},{-1.35,-.65,-.62,-.56,-15.3,-14.3},
 {-1.35,-.65,-.62,-.56,-16.35,-15.35},{-1.35,-.65,-.62,-.56,-17.4,-16.4},{-1.35,-.65,-.62,-.56,-18.45,-17.45},{-1.35,-.65,-.62,-.56,-19.5,-18.5}};
 bool KnownConcrete(const FVector3f& V)
 {
  const FVector P=S47Three::ToThree(FVector(V));if(OldSignPoint(V))return true;
  for(const FBounds& B:Physics)if(P.X>=B.X0-.001&&P.X<=B.X1+.001&&P.Y>=B.Y0-.001&&P.Y<=B.Y1+.001&&P.Z>=B.Z0-.001&&P.Z<=B.Z1+.001)return true;
  return false;
 }
 bool MakeSignPatch(AS47Web* W,UStaticMeshComponent* C,FSignPatch& Out)
 {
  UStaticMesh* Original=C?C->GetStaticMesh():nullptr;
  if(!Original||!Original->bAllowCPUAccess||!Original->GetRenderData()||Original->GetRenderData()->LODResources.Num()!=1)return false;
  const FStaticMeshLODResources& Src=Original->GetRenderData()->LODResources[0];
  const FStaticMeshVertexBuffers& B=Src.VertexBuffers;
  if(Src.GetNumTriangles()!=240||!B.PositionVertexBuffer.GetVertexData()||
     !B.StaticMeshVertexBuffer.GetTangentData()||!B.StaticMeshVertexBuffer.GetTexCoordData()||Src.IndexBuffer.GetIndexDataSize()==0)return false;
  for(uint32 I=0;I<B.PositionVertexBuffer.GetNumVertices();++I)if(!KnownConcrete(B.PositionVertexBuffer.VertexPosition(I)))return false;
  TArray<uint32> Old,Keep;Src.IndexBuffer.GetCopy(Old);Keep.Reserve(Old.Num());
  TArray<FStaticMeshSection> Sections;
  int32 Removed=0;
  for(const FStaticMeshSection& Section:Src.Sections)
  {
   FStaticMeshSection Copy=Section;Copy.FirstIndex=Keep.Num();Copy.NumTriangles=0;
   for(uint32 I=Section.FirstIndex;I<Section.FirstIndex+Section.NumTriangles*3;I+=3)
   {
    if(I+2>=uint32(Old.Num()))return false;
    const uint32 A=Old[I],Bidx=Old[I+1],Cidx=Old[I+2];
    if(FMath::Max3(A,Bidx,Cidx)>=B.PositionVertexBuffer.GetNumVertices())return false;
    if(OldSignPoint(B.PositionVertexBuffer.VertexPosition(A))&&OldSignPoint(B.PositionVertexBuffer.VertexPosition(Bidx))&&OldSignPoint(B.PositionVertexBuffer.VertexPosition(Cidx))) {++Removed;continue;}
    Keep.Append({A,Bidx,Cidx});++Copy.NumTriangles;
   }
   if(Copy.NumTriangles)Sections.Add(Copy);
  }
  if(Removed!=12||Keep.Num()!=228*3||Keep.Num()+Removed*3!=Old.Num())return false;
  // Preserve every other concrete triangle, normal, UV and slot; imported asset is immutable.
  // The imported asset itself is immutable and remains available for atomic fallback.
  UStaticMesh* Cut=NewObject<UStaticMesh>(W,NAME_None,RF_Transient);
  Cut->bAllowCPUAccess=true;Cut->NeverStream=true;Cut->GetStaticMaterials()=Original->GetStaticMaterials();
  // This concrete clone keeps native ray tracing with correctly initialised render geometry.
  Cut->bSupportRayTracing=true;
  auto Data=MakeUnique<FStaticMeshRenderData>();Data->AllocateLODResources(1);
  Data->Bounds=Original->GetRenderData()->Bounds;Data->ScreenSize[0].Default=1;
  Data->NumInlinedLODs=1;Data->CurrentFirstLODIdx=0;Data->bReadyForStreaming=false;
  FStaticMeshLODResources& Dst=Data->LODResources[0];Dst.Sections.Append(Sections);
  Dst.VertexBuffers.PositionVertexBuffer.Init(B.PositionVertexBuffer,true);
  auto& Tangents=Dst.VertexBuffers.StaticMeshVertexBuffer;
  Tangents.SetUseHighPrecisionTangentBasis(B.StaticMeshVertexBuffer.GetUseHighPrecisionTangentBasis());
  Tangents.SetUseFullPrecisionUVs(B.StaticMeshVertexBuffer.GetUseFullPrecisionUVs());
  Tangents.Init(B.StaticMeshVertexBuffer.GetNumVertices(),B.StaticMeshVertexBuffer.GetNumTexCoords(),true);
  for(uint32 I=0;I<B.StaticMeshVertexBuffer.GetNumVertices();++I)
  {
   Tangents.SetVertexTangents(I,FVector3f(B.StaticMeshVertexBuffer.VertexTangentX(I)),B.StaticMeshVertexBuffer.VertexTangentY(I),FVector3f(B.StaticMeshVertexBuffer.VertexTangentZ(I)));
   for(uint32 U=0;U<B.StaticMeshVertexBuffer.GetNumTexCoords();++U)Tangents.SetVertexUV(I,U,B.StaticMeshVertexBuffer.GetVertexUV(I,U));
  }
  const uint32 Colors=B.ColorVertexBuffer.GetNumVertices();
  if(Colors)
  {
   if(!B.ColorVertexBuffer.GetVertexData())return false;
   Dst.VertexBuffers.ColorVertexBuffer.Init(Colors,true);
   for(uint32 I=0;I<Colors;++I)Dst.VertexBuffers.ColorVertexBuffer.VertexColor(I)=B.ColorVertexBuffer.VertexColor(I);
  }
  Dst.bHasColorVertexData=Colors>0;Dst.bBuffersInlined=true;Dst.bIsOptionalLOD=false;
  Dst.SourceMeshBounds=Data->Bounds;Dst.MaxDeviation=0;Dst.IndexBuffer.SetIndices(Keep,EIndexBufferStride::Force32Bit);
  // Same runtime RT-proxy construction policy as UStaticMesh::BuildFromMeshDescriptions.
  // If enabled, InitResources builds its geometry from these indices without renderer overrides.
  bool bInitRayTracing=Cut->bSupportRayTracing;
#if !WITH_EDITOR
  bInitRayTracing=bInitRayTracing&&IsRayTracingAllowed();
#endif
  if(bInitRayTracing)Data->InitializeRayTracingRepresentationFromRenderingLODs();
  Cut->SetRenderData(MoveTemp(Data));Cut->SetExtendedBounds(Original->GetBounds());
  Out={C,Cut,Removed,Keep.Num()/3};return true;
 }

}

TSharedPtr<FS47SaroArrival> FS47SaroArrival::Build(AS47Web* W)
{
 if(!W)return {};
 const int32 Parent=W->Handle(TEXT("world.grounds.group")),Room=W->Handle(TEXT("room.group"));
 const FS47WebNode* G=W->Node(Parent);if(!G||!G->Comp.IsValid())return {};
 USceneComponent* ParentComp=G->Comp.Get();
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 // (FAB-1116: Tom's Megascans asphalt scan, world-projected, when it is imported; the old parking asphalt otherwise)
 UMaterialInterface* Asphalt=S47Fab1116::LotAsphalt();
 if(!Asphalt)Asphalt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Backdrop/M_S47_ParkingAsphalt.M_S47_ParkingAsphalt"));
 UMaterialInterface* GlassBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/MesaDiner/Materials/M_Mesa_FacadeGlass.M_Mesa_FacadeGlass"));
 if(!Cube||!Base||Base->GetBlendMode()!=BLEND_Opaque||!Asphalt||!GlassBase)return {};
 UStaticMesh* EntranceMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Signal47/Art/ArrivalEntrance/SM_Arrival_Entrance.SM_Arrival_Entrance"));
 UStaticMesh* DoorMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Signal47/Art/ArrivalEntrance/SM_Arrival_DoorDetails.SM_Arrival_DoorDetails"));
 UStaticMesh* VisitorMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Signal47/Art/ArrivalEntrance/SM_Arrival_VisitorSign.SM_Arrival_VisitorSign"));
 const int32 Hinge=W->Handle(TEXT("annex.exitHinge"));
 if(!EntranceMesh||!DoorMesh||!VisitorMesh||!W->Node(Hinge)||!W->Node(Hinge)->Comp.IsValid())
 {UE_LOG(LogS47SaroArrival,Error,TEXT("S47: arrival entrance authored assets or original hinge missing"));return {};}
 auto Under=[W](int32 I,int32 P){for(;I>=0;I=W->Node(I)->Parent)if(I==P)return true;return false;};
 UStaticMeshComponent* Concrete=nullptr,*Face=nullptr,*Pane=nullptr;int32 FaceNode=-1;
 TArray<int32> RetiredSurfaces;
 for(int32 I=0;I<W->PartCount();++I)
 {
  const FS47WebNode* N=W->Node(I);if(!N)continue;
  UStaticMeshComponent* C=Cast<UStaticMeshComponent>(N->Comp.Get());
  if(C&&C->GetStaticMesh()&&((Under(I,Parent)&&N->Geo>=431&&N->Geo<=434)||N->Geo==428))RetiredSurfaces.Add(I);
  if(Under(I,Parent)&&N->Geo==435)Concrete=C;
  if(Under(I,Parent)&&N->Geo==443){Face=C;FaceNode=I;}
  if(N->Parent==Room&&N->Geo==78)Pane=C;
 }
 FSignPatch Patch;
 if(RetiredSurfaces.Num()!=5||!Concrete||!Face||!Face->GetStaticMesh()||!Face->GetMaterial(0)||!Pane||!MakeSignPatch(W,Concrete,Patch))
 {UE_LOG(LogS47SaroArrival,Error,TEXT("S47: SARO arrival rejected: exact g435/g443/window or CPU render data unavailable; complete original retained"));return {};}
 int32 WalkCount=0,DriveCount=0;
 for(const FS47Rect& R:W->CollidersMutable(TEXT("saro")))if(OldFoot(R.MinX,R.MaxX,R.MinZ,R.MaxZ))++WalkCount;
 const TSharedPtr<FJsonObject>& Drive=W->DriveData();const TSharedPtr<FJsonObject>* Legs=nullptr,*Leg=nullptr;const TArray<TSharedPtr<FJsonValue>>* Obs=nullptr;
 if(Drive.IsValid()&&Drive->TryGetObjectField(TEXT("legs"),Legs)&&(*Legs)->TryGetObjectField(TEXT("saro"),Leg))(*Leg)->TryGetArrayField(TEXT("obstacles"),Obs);
 if(Obs)for(const TSharedPtr<FJsonValue>& V:*Obs){const auto& A=V->AsArray();if(A.Num()==4&&OldFoot(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber(),A[3]->AsNumber()))++DriveCount;}
 bool Heights=true;for(double X:{-18.2,-12.8,-7.8})for(double Z:{10.5,14.3,20.5})Heights&=FMath::Abs(US47Night::SaroFloorAt(W,X,Z)+.6)<1e-8;
 if(WalkCount!=1||DriveCount!=1||!Heights){UE_LOG(LogS47SaroArrival,Error,TEXT("S47: SARO arrival rejected: sign collider counts %d/%d or existing flat floor mismatch"),WalkCount,DriveCount);return {};}
 TSharedPtr<FS47SaroArrival> S=MakeShared<FS47SaroArrival>();S->Web=W;S->OldConcrete=Concrete;S->OldSignFace=Face;S->RemovedTriangles=Patch.Removed;
 TArray<TWeakObjectPtr<UPrimitiveComponent>> Floors;
 auto Mat=[W,Base](uint32 Color,float Rough=.85f,float Metal=0.f)
 {
  UMaterialInstanceDynamic* M=UMaterialInstanceDynamic::Create(Base,W);M->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Color));M->SetScalarParameterValue(TEXT("NativeLighting"),1);
  M->SetScalarParameterValue(TEXT("Roughness"),Rough);M->SetScalarParameterValue(TEXT("Metalness"),Metal);M->SetScalarParameterValue(TEXT("EmissivePower"),0);return M;
 };
 UMaterialInstanceDynamic* Kerb=Mat(0x8c8776,.92),*Paint=Mat(0xb6ad8a,.95),*Metal=Mat(0x777f79,.48,.7),*Cream=Mat(0xb4ac96,.91);
 // Both parking areas and the full curved approach share one physical-scale material.
 UStaticMesh* PavedMesh=S47SaroSurfaces::Mesh(W,Asphalt,false);
 UStaticMesh* WalkMesh=S47SaroSurfaces::Mesh(W,Kerb,true);
 if(!PavedMesh||!WalkMesh)return {};
 auto Box=[&](const TCHAR* Name,const FVector& At,const FVector& Size,UMaterialInterface* Material,bool Floor=false)
 {
  UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(W);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Cube);C->SetMaterial(0,Material);C->SetupAttachment(ParentComp);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCastShadow(!Floor);C->SetHiddenInGame(true);C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(At));C->SetWorldScale3D(S47Three::DirToUE(Size));
  const int32 I=W->AdoptNode(C,Parent,FString(TEXT("arrival:"))+Name);W->ObjAt(I).SetScale(Size);S->Parts.Add(C);if(Floor)Floors.Add(C);return C;
 };
 // Neither of these visual-only boxes participates in Batch B's size-dependent swaps.
 // Keep the level's cube transform and material intact. The legacy route still uses the original MID.
 auto FixedBox=[&](const TCHAR* Name,const FVector& At,const FVector& Size,UMaterialInterface* Original)
 {
  const FName Key(*(FString(TEXT("S47SaroPart.entryDetail."))+Name));
  const FString NodeName=FString(TEXT("arrival:"))+Name;
  int32 Index=INDEX_NONE;
  auto* C=W->SaroLayer?W->SaroLayer->BindSaroPart(W,Key,Parent,*NodeName,Index,Cube,nullptr):nullptr;
  const bool bBound=C!=nullptr;
  if(bBound)S->Parts.Add(C);
  else C=Box(Name,At,Size,Original);
  if(!FParse::Param(FCommandLine::Get(),TEXT("S47EntryDetailAudit")))return;
  const auto* N=W->Node(W->NodeOf(C));
  const bool NodeOk=N&&N->Parent==Parent&&N->Name==NodeName&&N->Comp.Get()==C&&(!bBound||W->NodeOf(C)==Index);
  const bool NoQuery=C->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&C->GetCollisionResponseToChannels()==FCollisionResponseContainer(ECR_Ignore);
  auto* Actual=C->GetMaterial(0);
  // Runtime MIDs can retain zero overrides even for names absent from this base.
  // Compare the declared inputs and reject unexpected nonzero values on either side.
  FLinearColor A=FLinearColor::Black,B=FLinearColor::Black,DefaultColor;
  const FHashedMaterialParameterInfo ColorInfo(TEXT("Color"));
  bool Matches=Actual&&Original&&Base&&Actual->GetBaseMaterial()==Base->GetBaseMaterial()
   &&Original->GetBaseMaterial()==Base->GetBaseMaterial()&&Base->GetVectorParameterValue(ColorInfo,DefaultColor)
   &&Actual->GetVectorParameterValue(ColorInfo,A)&&Original->GetVectorParameterValue(ColorInfo,B)&&A.Equals(B,.00001f);
  UE_LOG(LogS47SaroArrival,Display,TEXT("S47 EntryPaint %s color=%s original=%s baseMatch=%d"),Name,*A.ToString(),*B.ToString(),int32(Matches));
  for(const TCHAR* Param:{TEXT("Roughness"),TEXT("Metallic"),TEXT("Metalness"),TEXT("EmissivePower")})
  {
   const FHashedMaterialParameterInfo Info(Param);
   float DefaultValue=0,Value=0,Expected=0;
   const bool Declared=Base&&Base->GetScalarParameterValue(Info,DefaultValue);
   const bool Have=Actual&&Actual->GetScalarParameterValue(Info,Value);
   const bool Had=Original&&Original->GetScalarParameterValue(Info,Expected);
   const bool Required=FCString::Strcmp(Param,TEXT("Roughness"))==0||FCString::Strcmp(Param,TEXT("Metallic"))==0;
   const bool Same=Declared?(Have&&Had&&FMath::IsNearlyEqual(Value,Expected,.00001f))
     :(!Required&&(!Have||Value==0.f)&&(!Had||Expected==0.f));
   UE_LOG(LogS47SaroArrival,Display,TEXT("S47 EntryPaint %s %s declared=%d actual=%d/%.7f original=%d/%.7f match=%d"),
    Name,Param,int32(Declared),int32(Have),Value,int32(Had),Expected,int32(Same));
   Matches&=Same;
  }
  const FTransform Plan(FQuat::Identity,S47Three::ToUE(At),S47Three::DirToUE(Size));
  UE_LOG(LogS47SaroArrival,Display,TEXT("S47 EntryDetail key=%s level=%d node=%d noQuery=%d pose=%d shadow=%d params=%d slot0=%s transform=%s"),
   *Key.ToString(),int32(bBound),int32(NodeOk),int32(NoQuery),int32(C->GetComponentTransform().Equals(Plan,.0001)),
   int32(C->CastShadow),int32(Matches),*GetPathNameSafe(Actual),*C->GetComponentTransform().ToString());
 };
 auto Query=[&](const FVector& At,const FVector& Size)
 {
  UBoxComponent* Q=NewObject<UBoxComponent>(W);Q->SetMobility(EComponentMobility::Movable);Q->SetupAttachment(ParentComp);
  Q->SetBoxExtent(S47Three::DirToUE(Size*50));Q->SetCollisionEnabled(ECollisionEnabled::NoCollision);Q->SetCollisionResponseToAllChannels(ECR_Ignore);
  Q->SetHiddenInGame(true);Q->RegisterComponent();Q->SetWorldLocation(S47Three::ToUE(At));Floors.Add(Q);
 };
 auto Paving=[&](const TCHAR* Name,UStaticMesh* Mesh,UMaterialInterface* Material)
 {
  auto* C=NewObject<UStaticMeshComponent>(W);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetMaterial(0,Material);
  C->SetupAttachment(ParentComp);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetHiddenInGame(true);C->RegisterComponent();
  C->SetWorldTransform(FTransform::Identity);W->AdoptNode(C,Parent,FString(TEXT("arrival:"))+Name);S->Parts.Add(C);return C;
 };
 S->Parking=Paving(TEXT("continuousAsphalt"),PavedMesh,Asphalt);
 S->WalkPaving=Paving(TEXT("continuousConcreteWalk"),WalkMesh,Kerb);
 Query(FVector(-13,-.66,15.5),FVector(10.4,.12,10));
 Query(FVector(-13,-.66,21.25),FVector(7,.12,1.5));
 FixedBox(TEXT("serviceStopLine"),FVector(-18.6,-.573,23.15),FVector(.4,.004,2.2),Paint);
 for(double X:{-17.3,-14.3,-11.3,-8.3})Box(TEXT("bayLine"),FVector(X,-.597+FinishOffset,14.3),FVector(.065,.004,5.5),Paint);
 for(double X:{-15.8,-12.8,-9.8})
 {
  Box(TEXT("bayEndLine"),FVector(X,-.597+FinishOffset,11.55),FVector(3,.004,.065),Paint);
  Box(TEXT("wheelStop"),FVector(X,-.54,11.2),FVector(1.8,.12,.18),Kerb);
 }
 // Original Blender meshes use the measured FBX mapping (x,-y,z). The original
 // door and ramp retain all movement/query authority; detail follows its live hinge.
 auto Authored=[&](const TCHAR* Name,UStaticMesh* Asset,const FVector& At,int32 Attach)
 {
  auto* C=NewObject<UStaticMeshComponent>(W);C->SetMobility(EComponentMobility::Movable);
  C->SetupAttachment(W->Node(Attach)->Comp.Get());C->SetStaticMesh(Asset);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
  C->RegisterComponent();C->SetWorldTransform(FTransform(S47Three::ToUE(At)));
  W->AdoptNode(C,Attach,FString(TEXT("arrival:"))+Name);S->Parts.Add(C);return C;
 };
 const bool bAuditEntry=FParse::Param(FCommandLine::Get(),TEXT("S47EntryAudit"));
 int32 EntryBound=0;
 auto FixedEntry=[&](const TCHAR* Id,const TCHAR* Name,UStaticMesh* Asset,const FVector& At,bool bRamp)
 {
  const FName Key(*(FString(TEXT("S47SaroPart.arrival."))+Id));
  const FString NodeName=FString(TEXT("arrival:"))+Name;
  const FTransform Pose(S47Three::ToUE(At));
  int32 Node=INDEX_NONE;
  auto* C=W->SaroLayer?W->SaroLayer->BindSaroPart(W,Key,Parent,*NodeName,Node,Asset,bRamp?&Pose:nullptr):nullptr;
  const bool bBound=C!=nullptr;
  if(bBound){S->Parts.Add(C);++EntryBound;}
  else C=Authored(Name,Asset,At,Parent);
  if(bAuditEntry)
  {
   const auto* N=W->Node(W->NodeOf(C));
   const bool bNode=N&&N->Parent==Parent&&N->Comp.Get()==C&&N->Name==NodeName;
   const bool bQuery=C->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&C->GetCollisionResponseToChannels()==FCollisionResponseContainer(ECR_Ignore);
   UE_LOG(LogS47SaroArrival,Display,TEXT("S47 Entry id=%s bound=%d node=%d plan=%d query=%d shadow=%d slots=%d mesh=%s"),
    Id,int32(bBound),int32(bNode),int32(C->GetComponentTransform().Equals(Pose,.0001)),int32(bQuery),int32(C->CastShadow),C->GetNumMaterials(),*C->GetStaticMesh()->GetPathName());
   for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot)
    UE_LOG(LogS47SaroArrival,Display,TEXT("S47 Entry material id=%s slot=%d asset=%s"),Id,Slot,*GetPathNameSafe(C->GetMaterial(Slot)));
  }
  return C;
 };
 S->VisitorSigns.Add(FixedEntry(TEXT("visitorWest"),TEXT("visitorSign"),VisitorMesh,FVector(-15.8,-.6,10.85),false));
 S->VisitorSigns.Add(FixedEntry(TEXT("visitorEast"),TEXT("visitorSign"),VisitorMesh,FVector(-9.8,-.6,10.85),false));
 const FVector EntryRoot(-6.27,0,5.22);
 S->Entrance=FixedEntry(TEXT("rampEntrance"),TEXT("rampEntrance"),EntranceMesh,EntryRoot,true);
 if(bAuditEntry)UE_LOG(LogS47SaroArrival,Display,TEXT("S47 Entry ownership level=%d runtime=%d"),EntryBound,3-EntryBound);
 S->EntranceDoor=Authored(TEXT("entranceDoorDetails"),DoorMesh,EntryRoot,Hinge);
 // SARO-DOOR-20261203 (s47.look.SaroLightDoorPaint): the leaf's export paint as painted steel (a dielectric, roughness .7, its colour kept)
 for(const int32 LeafI:W->Node(Hinge)->Children)if(const FS47WebNode* LeafN=W->Node(LeafI);LeafN&&LeafN->Geo==404)if(auto* Leaf=Cast<UStaticMeshComponent>(LeafN->Comp.Get()))
  if(UMaterialInterface* Was=Leaf->GetMaterial(0))
  {
   // ENTRANCE-USABLE-20261204 (critic d255: the inside of the entrance door a grey checkerboard, l4/l6/l7): Was is the web's own dynamic
   // instance (MID_MI_W279); a dynamic instance made of a dynamic instance draws the engine's default checker texture (S47Web's
   // instanced parts met the same and make theirs from the asset with the values copied over). Made that way here, kept by the web
   // with its fake floodlight, and put on every one of the leaf's six face slots (Update), not on slot 0 alone (+x, the inside face).
   UMaterialInstanceDynamic* WasMid=Cast<UMaterialInstanceDynamic>(Was);
   UMaterialInstanceDynamic* LeafMid=UMaterialInstanceDynamic::Create(WasMid&&WasMid->Parent?WasMid->Parent.Get():Was,W);
   if(WasMid)LeafMid->CopyParameterOverrides(WasMid);
   W->AdoptFloodMid(LeafMid,LeafN->Mats.Num()?LeafN->Mats[0]:-1);
   LeafMid->SetScalarParameterValue(TEXT("Metalness"),0.f);LeafMid->SetScalarParameterValue(TEXT("Roughness"),.7f);
   float MetalK=-1.f,RoughK=-1.f;
   const bool bParams=LeafMid->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Metalness")),MetalK)&&LeafMid->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Roughness")),RoughK);
   S->DoorLeaf=Leaf;S->LeafWas=Was;S->LeafPaint=LeafMid;
   UE_LOG(LogS47SaroArrival,Display,TEXT("S47: SARO entrance leaf paint: %s -> metalness %.2f roughness %.2f%s"),*Was->GetName(),MetalK,RoughK,bParams?TEXT(""):TEXT(" (its material has no such parameters: no change)"));
   break;
  }
 // SARO-ENTRANCE-20261203 (the owner: the ramp's railing doubled): the entrance's round rails (build_entrance.py's sleeves, posts at
 // x -10.5/-9.1/-7.6/-6.45, z 5.05 and 6.35) stand 5 cm inside the export's square ones (g427 under world.crossing: z 4.98..5.025 and
 // 6.38..6.425), two railings side by side. The square ones are hidden, their query collision kept (the walk's rails are the crossing's
 // collider rects, z 4.7..5 and 6.4..6.7, and stay); BatchB's steel on them is moot hidden.
 {
  const int32 Crossing=W->Handle(TEXT("world.crossing.group"));
  for(int32 I=0;Crossing>=0&&I<W->PartCount();++I)if(const FS47WebNode* N=W->Node(I);N&&N->Geo==427&&Under(I,Crossing)&&Cast<UStaticMeshComponent>(N->Comp.Get()))
  {S->OldRampRails=I;W->SetVisible(I,false);break;}
  if(S->OldRampRails<0)UE_LOG(LogS47SaroArrival,Warning,TEXT("S47: SARO arrival: the export's ramp handrails (g427) not found; both railings stay"));
 }
 // SARO-DOOR-20261203 (the owner: the SARO RECEPTION sign floats off the wall, its shadow shows a gap): build_entrance.py's
 // reception_plaque, 26 mm thick at x -.070 of the root, has its back at x -6.327; the annex's west face stands at -6.300 (g313), a
 // 27 mm gap. A mounting board fills it, a little inside the plaque's edge (as the plaque's own standoff), so it bears on the blocks.
 FixedBox(TEXT("receptionPlaqueBoard"),FVector(-6.3135,1.50,7.05),FVector(.027,.22,.42),Mat(0x3c3b37,.8f));
 Box(TEXT("westKerb"),FVector(-18.25,-.57,15.5),FVector(.10,.18,10.10),Kerb);
 // Leave a real opening where the short visitor path meets the entrance ramp.
 for(const FVector& Span:{FVector(-18.3,-12.2,0),FVector(-11.0,-7.7,0)})
  Box(TEXT("northKerb"),FVector((Span.X+Span.Y)*.5,-.57,10.45),FVector(Span.Y-Span.X,.18,.10),Kerb);
 for(const FVector& Span:{FVector(10.5,11.6,0),FVector(12.8,20.5,0)})Box(TEXT("eastKerb"),FVector(-7.75,-.57,(Span.X+Span.Y)*.5),FVector(.10,.18,Span.Y-Span.X),Kerb);
 for(const FVector& Span:{FVector(-18.2,-16.5,0),FVector(-9.5,-7.8,0)})Box(TEXT("entryKerb"),FVector((Span.X+Span.Y)*.5,-.57,20.55),FVector(Span.Y-Span.X,.18,.10),Kerb);
 // Concrete routes are part of one disjoint mesh, with no hidden crossing slabs.
 // Query-only floor boxes keep the existing flat gameplay authority at -.600m.
 Query(FVector(-14.7,-.66,5.7),FVector(10.6,.12,1.2));
 Query(FVector(-11.6,-.66,8.4),FVector(1.2,.12,4.2));
 Query(FVector(-8.2625,-.66,15.5),FVector(.925,.12,10));
 Query(FVector(-1.175,-.66,12.2),FVector(14.25,.12,1.1));
 Query(FVector(5.4,-.66,15.225),FVector(1.1,.12,4.95));
 Query(FVector(6.625,-.66,17.15),FVector(1.35,.12,1.1));
 // Low shouldered monument: prefer Blender 1986 PBR SM_SaroV2_MonumentSign (retires BasicShapes/Cube monument/frame + legibleSiteSign clone).
 UStaticMesh* V2Monument=FPackageName::DoesPackageExist(TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_MonumentSign"))
  ? LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_MonumentSign.SM_SaroV2_MonumentSign"),nullptr,LOAD_NoWarn|LOAD_Quiet)
  : nullptr;
 if(V2Monument)
 {
  UStaticMeshComponent* Mon=Authored(TEXT("v2MonumentSign"),V2Monument,NewSign,Parent);
  Mon->SetCastShadow(true);
 }
 else
 {
  Box(TEXT("signFoundation"),FVector(-7.3,-.59,15.5),FVector(.50,.18,3.50),Kerb);
  Box(TEXT("signMonument"),FVector(-7.3,.06,15.5),FVector(.40,1.32,3.40),Cream);
  Box(TEXT("signCap"),FVector(-7.3,.755,15.5),FVector(.50,.07,3.50),Kerb);
  for(double X:{-7.54,-7.06})
  {
   for(double Z:{13.91,17.09})Box(TEXT("signVerticalFrame"),FVector(X,.12,Z),FVector(.022,1.09,.035),Metal);
   for(double Y:{-.42,.66})Box(TEXT("signHorizontalFrame"),FVector(X,Y,15.5),FVector(.022,.035,3.21),Metal);
  }
  UStaticMeshComponent* Sign=NewObject<UStaticMeshComponent>(W);Sign->SetMobility(EComponentMobility::Movable);Sign->SetStaticMesh(Face->GetStaticMesh());Sign->SetMaterial(0,Face->GetMaterial(0));Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);Sign->SetCastShadow(false);Sign->SetHiddenInGame(true);Sign->SetupAttachment(ParentComp);Sign->RegisterComponent();
  FTransform SignPose=Face->GetComponentTransform();SignPose.AddToTranslation(S47Three::ToUE(SignDelta));Sign->SetWorldTransform(SignPose);W->AdoptNode(Sign,Parent,TEXT("arrival:legibleSiteSign"));S->Parts.Add(Sign);
 }
 // Shielded period-style sign lamps and one annex wall pack illuminate the new visitor ground.
 auto Lamp=[&](const FVector& At,const FVector& Target,float Lumens,float Width,float Reach,const S47ExteriorFixtures::FFixture& Fixture=S47ExteriorFixtures::FFixture())
 {
  URectLightComponent* L=NewObject<URectLightComponent>(W);L->SetupAttachment(ParentComp);L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0);L->SetLightColor(FLinearColor(1.f,.76f,.43f));
  L->SetSourceWidth(Width);L->SetSourceHeight(Fixture?Fixture.Height:12);L->SetAttenuationRadius(Reach);L->SetBarnDoorAngle(65);L->SetBarnDoorLength(15);
  L->SetCastShadows(true);L->SetVolumetricScatteringIntensity(.15f);L->RegisterComponent();
  L->SetWorldLocationAndRotation(S47Three::ToUE(At),S47Three::DirToUE(Target-At).Rotation());
  S->ArrivalLights.Add(L);S->ArrivalLightLumens.Add(Lumens);S->LightFixtures.Add(Fixture);
 };
 for(double Z:{14.4,16.6})
 {
  const auto Fixture=S47ExteriorFixtures::Make(W,Z<15?TEXT("MonumentSouth"):TEXT("MonumentNorth"),S47ExteriorFixtures::EKind::SignWash,
   FVector(-8.10,-.576,Z),S47Three::Euler(0,UE_DOUBLE_PI/2,0),Parent);
  if(Fixture)Lamp(Fixture.Aperture,Fixture.Aperture+Fixture.Normal*3,25,Fixture.Width,450,Fixture);
  else
  {
   Box(TEXT("signLampStem"),FVector(-7.3,1.03,Z),FVector(.045,.55,.045),Metal);
   Box(TEXT("signLampArm"),FVector(-7.70,1.30,Z),FVector(.80,.045,.045),Metal);
   Box(TEXT("signLampHood"),FVector(-8.10,1.27,Z),FVector(.24,.10,.32),Metal);
   Lamp(FVector(-8.10,1.21,Z),FVector(-7.52,.10,Z),65,90,450);
  }
 }
 const auto ParkingFixture=S47ExteriorFixtures::Make(W,TEXT("AnnexParking"),S47ExteriorFixtures::EKind::WallPack,
  FVector(-6.30,2.50,8.5),S47Three::Euler(0,-UE_DOUBLE_PI/2,0),Parent);
 FVector ParkingAt,ParkingTarget;
 if(ParkingFixture)Lamp(ParkingAt=ParkingFixture.Aperture,ParkingTarget=ParkingFixture.Aperture+ParkingFixture.Normal*8,350,ParkingFixture.Width,1800,ParkingFixture);
 else
 {
  Box(TEXT("annexParkingWallPack"),FVector(-6.14,2.50,8.5),FVector(.22,.28,.42),Metal);
  Lamp(ParkingAt=FVector(-6.28,2.42,8.5),ParkingTarget=FVector(-13,-.60,15.5),700,70,1800);
 }
 // SARO-ENTRANCE-20261203 (the owner's marks 5 and 6 at the entrance: a warm pool on the ground with no lamp over it, a wall pack that
 // lights nothing of its wall, and 2, the canopy's north end lit edge-on): this pack's lens tilts 16.7 degrees under the horizontal and
 // its light went out along it, to the lot 8 m off and across the canopy's end at its own height. With s47.look.SaroLight its light is
 // the wall pack's downlight, as S47ExteriorLighting's packs have it (out .35, down 1): a scallop on its blocks, its pool at the wall's
 // foot under it; the canopy's end above its barn doors. 0: as built.
 if(S->ArrivalLights.Num())if(URectLightComponent* L=S->ArrivalLights.Last().Get())
 {
  const FVector Out=FVector(ParkingTarget.X-ParkingAt.X,0,ParkingTarget.Z-ParkingAt.Z).GetSafeNormal();
  S->ParkingLight=S->ArrivalLights.Num()-1;S->ParkingBuilt=L->GetComponentQuat();
  S->ParkingDown=S47Three::DirToUE((Out*.35+FVector(0,-1,0)).GetSafeNormal()).Rotation().Quaternion();
  // SARO-PACK-20261203: its lens halo, a glow sprite on the lens face (as S47LampLift's at the other packs), hidden until night
  if(ParkingFixture)if(UMaterialInterface* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow")))
  {
   S->ParkingNormalUE=S47Three::DirToUE(ParkingFixture.Normal).GetSafeNormal();S->ParkingLensUE=S47Three::ToUE(ParkingFixture.Aperture)+S->ParkingNormalUE; // (1 cm proud of the lens)
   UMaterialBillboardComponent* B=NewObject<UMaterialBillboardComponent>(W,TEXT("S47SaroParkingHalo"));B->SetupAttachment(ParentComp);B->SetMobility(EComponentMobility::Movable);
   UMaterialInstanceDynamic* D=UMaterialInstanceDynamic::Create(Glow,W);D->SetVectorParameterValue(TEXT("Color"),FLinearColor::Black);D->SetScalarParameterValue(TEXT("Brightness"),1.f);
   B->AddElement(D,nullptr,false,20.f,20.f,nullptr);B->SetCollisionEnabled(ECollisionEnabled::NoCollision);B->SetCastShadow(false);
   B->bVisibleInRayTracing=false;B->bVisibleInReflectionCaptures=false;B->bVisibleInRealTimeSkyCaptures=false;B->SetVisibility(false);B->RegisterComponent();
   B->SetWorldLocation(S->ParkingLensUE);S->ParkingHalo=B;S->ParkingHaloMid=D;
  }
 }
 Lamp(FVector(-7.05,2.37,5.7),FVector(-7.5,0,5.7),60,45,600);
 // Existing glazing geometry keeps its exact aperture, with a restrained physically lit glass.
 UMaterialInstanceDynamic* Glass=UMaterialInstanceDynamic::Create(GlassBase,W);Glass->SetVectorParameterValue(TEXT("Color"),FLinearColor(.44,.52,.53,1));Glass->SetVectorParameterValue(TEXT("EmissiveFactor"),FLinearColor::Black);Glass->SetScalarParameterValue(TEXT("Opacity"),.045);Glass->SetScalarParameterValue(TEXT("Roughness"),.12);S->WindowGlass=Glass;
 for(int32 K=0;K<=6;++K)Box(TEXT("exteriorWindowBead"),FVector(-5.4+K*1.8,1.85,-4.685),FVector(.035,1.78,.04),Metal);
 for(double Y:{.945,2.755})Box(TEXT("windowDripFrame"),FVector(0,Y,-4.685),FVector(10.94,.055,.08),Metal);
 Box(TEXT("interiorWindowSill"),FVector(0,.938,-4.31),FVector(10.9,.035,.36),Cream);
 // Exact old concrete collision is rebuilt as axis-aligned floor boxes, excluding only the sign.
 for(const FBounds& B:Physics)
 {
  UBoxComponent* Q=NewObject<UBoxComponent>(W);Q->SetMobility(EComponentMobility::Movable);Q->SetBoxExtent(S47Three::DirToUE(FVector((B.X1-B.X0)*50,(B.Y1-B.Y0)*50,(B.Z1-B.Z0)*50)));Q->SetCollisionEnabled(ECollisionEnabled::NoCollision);Q->SetCollisionResponseToAllChannels(ECR_Ignore);Q->SetHiddenInGame(true);Q->SetupAttachment(ParentComp);Q->RegisterComponent();Q->SetWorldLocation(S47Three::ToUE(FVector((B.X0+B.X1)*.5,(B.Y0+B.Y1)*.5,(B.Z0+B.Z1)*.5)));Floors.Add(Q);
 }
 // Commit only after exact source, both collision lists and all nine floor probes validated.
 Patch.Mesh->InitResources();Concrete->SetStaticMesh(Patch.Mesh);Concrete->SetCollisionEnabled(ECollisionEnabled::NoCollision);W->SetVisible(FaceNode,false);Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);Pane->SetMaterial(0,Glass);
 for(FS47Rect& R:W->CollidersMutable(TEXT("saro")))if(OldFoot(R.MinX,R.MaxX,R.MinZ,R.MaxZ)){R.MinX=-7.55;R.MaxX=-7.05;R.MinZ=13.75;R.MaxZ=17.25;++S->WalkMoved;}
 TArray<TSharedPtr<FJsonValue>> NewObs=*Obs;
 for(TSharedPtr<FJsonValue>& V:NewObs){const auto& A=V->AsArray();if(A.Num()==4&&OldFoot(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber(),A[3]->AsNumber())){TArray<TSharedPtr<FJsonValue>> NewBox;for(double D:{-7.55,-7.05,13.75,17.25})NewBox.Add(MakeShared<FJsonValueNumber>(D));V=MakeShared<FJsonValueArray>(NewBox);++S->DriveMoved;}}
 (*Leg)->SetArrayField(TEXT("obstacles"),NewObs);
 S->RetiredSurfaces=RetiredSurfaces;
 for(int32 I:RetiredSurfaces){auto* C=Cast<UStaticMeshComponent>(W->Node(I)->Comp.Get());C->SetVisibility(false,false);C->SetHiddenInGame(true,false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
 S->FloorQueries=Floors;
 for(const auto& Weak:Floors)if(UPrimitiveComponent* Q=Weak.Get()){Q->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Q->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);}
 for(const auto& Weak:S->Parts)if(UPrimitiveComponent* C=Weak.Get())C->SetHiddenInGame(false);
 S->Update();UE_LOG(LogS47SaroArrival,Display,TEXT("S47: SARO arrival ready: opaque lot visual top -0.576 / query and gameplay -0.600, personal bay -12.8/14.3, sign -7.3/15.5, exact concrete cut %d+%d, walk/drive moved %d/%d; original ramps and room apertures preserved"),Patch.Kept,Patch.Removed,S->WalkMoved,S->DriveMoved);return S;
}

// Keep the exported, hidden look mesh and its metadata together. Its local parent
// is the identity SARO group, not the monument's grounds group. Never reparent it.
bool FS47SaroArrival::SyncMonumentLook(FS47WebItem& Look) const
{
 AS47Web* W=Web.Get();
 if(!W||WalkMoved!=1||DriveMoved!=1||RemovedTriangles!=12||!Look.bBox||!Look.bLook||
    Look.Id!=TEXT("look:siteSign")||W->Item(Look.Id)!=&Look)return false;
 for(const auto& It:W->Items())if(&It!=&Look&&(It.Id==Look.Id||It.Node==Look.Node))return false;
 const auto* N=W->Node(Look.Node);
 const auto* Root=N?W->Node(N->Parent):nullptr;
 auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
 if(!N||N->Name!=Look.Id||N->Geo!=34||N->Parent!=6||!N->Children.IsEmpty()||N->bInstanced||
    !N->Q.Equals(FQuat::Identity,.000001)||!N->S.Equals(FVector::OneVector,.000001)||
    !Root||!Root->Comp.IsValid()||!Root->Comp->GetComponentTransform().Equals(FTransform::Identity,.0001)||
    !IsValid(C)||C->GetOwner()!=W||!C->IsRegistered()||C->GetMobility()!=EComponentMobility::Movable||
    !C->bHiddenInGame||C->GetAttachParent()!=Root->Comp.Get()||C->GetAttachChildren().Num()!=0||
    !C->GetStaticMesh()||C->GetStaticMesh()->GetPathName()!=TEXT("/Game/Web/Geo/geo_000/StaticMeshes/g34.g34")||!C->IsQueryCollisionEnabled()||
    C->GetCollisionResponseToChannel(ECC_GameTraceChannel1)!=ECR_Block||W->UsableAt(C)!=Look.Id||
    W->ItemOf(C)!=&Look||!W->ObjAt(Look.Node).Shown())return false;

 // The V2 monument and the older raised slab both stand at NewSign in X/Z.
 // Only accept the exact installed runtime part. Leave replacements and custom positions alone.
 int32 Matches=0;
 for(const auto& Weak:Parts)if(auto* Part=Cast<UStaticMeshComponent>(Weak.Get()))
 {
  const int32 I=W->NodeOf(Part);
  const auto* P=W->Node(I);
  if(!P)continue;
  const bool V2=P->Name==TEXT("arrival:v2MonumentSign");
  if(!V2&&P->Name!=TEXT("arrival:signMonument"))continue;
  const FVector At=V2?NewSign:FVector(NewSign.X,.06,NewSign.Z);
  const FVector Scale=V2?FVector::OneVector:S47Three::DirToUE(FVector(.4,1.32,3.4));
  const TCHAR* Model=V2?TEXT("/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_MonumentSign.SM_SaroV2_MonumentSign"):TEXT("/Engine/BasicShapes/Cube.Cube");
  if(++Matches!=1||Part->GetOwner()!=W||!Part->IsRegistered()||!Part->GetVisibleFlag()||Part->bHiddenInGame||
     !W->ObjAt(I).Shown()||!Part->GetStaticMesh()||Part->GetStaticMesh()->GetPathName()!=Model||
     !Part->GetComponentTransform().Equals(FTransform(FQuat::Identity,S47Three::ToUE(At),Scale),.0001))return false;
 }
 if(Matches!=1)return false;
 const FVector Target=NewSign+FVector(0,.65,0),Source(-14.5,.05,20.8),Half(.30,.65,1.75);
 if(!(Source+SignDelta).Equals(Target,.000001))return false;
 auto AtBox=[&](const FVector& Centre)
 {
  const FBox B=W->ObjAt(Look.Node).WorldBox();
  return B.IsValid&&N->P.Equals(Centre,.00001)&&C->GetComponentTransform().Equals(FTransform(S47Three::ToUE(Centre)),.0001)
   &&Look.Min.Equals(Centre-Half,.00001)&&Look.Max.Equals(Centre+Half,.00001)
   &&B.Min.Equals(Look.Min,.0001)&&B.Max.Equals(Look.Max,.0001);
 };
 if(AtBox(Target))return true;
 if(!AtBox(Source))return false;
 const FVector Original=N->P,OldMin=Look.Min,OldMax=Look.Max;
 W->SetPosition(Look.Node,Original+SignDelta);
 Look.Min+=SignDelta;Look.Max+=SignDelta;
 if(AtBox(Target))return true;
 W->SetPosition(Look.Node,Original);Look.Min=OldMin;Look.Max=OldMax;
 return false;
}

void FS47SaroArrival::Update()
{
 AS47Web* W=Web.Get();if(!W)return;const bool Shown=W->Area()==TEXT("saro");
 for(int32 I:RetiredSurfaces)if(const auto* N=W->Node(I))if(auto* C=Cast<UStaticMeshComponent>(N->Comp.Get())){C->SetVisibility(false,false);C->SetHiddenInGame(true,false);}
 for(const auto& Weak:FloorQueries)if(UPrimitiveComponent* C=Weak.Get())C->SetCollisionEnabled(Shown?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 for(const auto& Weak:Parts)if(UPrimitiveComponent* C=Weak.Get())C->SetVisibility(Shown,false);
 if(bLastShown!=Shown&&FParse::Param(FCommandLine::Get(),TEXT("S47EntryDetailAudit")))
  for(const auto& Weak:Parts)if(auto* Part=Weak.Get())
   if(const auto* N=W->Node(W->NodeOf(Part));N&&(N->Name==TEXT("arrival:serviceStopLine")||N->Name==TEXT("arrival:receptionPlaqueBoard")))
    UE_LOG(LogS47SaroArrival,Display,TEXT("S47 EntryDetail name=%s shown=%d visible=%d"),
     *N->Name,int32(Shown),int32(Part->IsRegistered()&&Part->IsVisible()&&!Part->bHiddenInGame&&IsValid(Part->GetOwner())&&!Part->GetOwner()->IsHidden()));
 if(bLastShown!=Shown&&FParse::Param(FCommandLine::Get(),TEXT("S47EntryAudit")))
 {
  auto Visible=[](const UStaticMeshComponent* Part)
  {
   return IsValid(Part)&&Part->IsRegistered()&&Part->IsVisible()&&!Part->bHiddenInGame&&IsValid(Part->GetOwner())&&!Part->GetOwner()->IsHidden();
  };
  int32 Count=int32(Visible(Entrance.Get()));
  for(const auto& Sign:VisitorSigns)Count+=int32(Visible(Sign.Get()));
  UE_LOG(LogS47SaroArrival,Display,TEXT("S47 Entry shown=%d visible=%d"),int32(Shown),Count);
 }
 bLastShown=Shown;
 const US47Main* M=US47Main::Get(W);
 const double Hour=M&&M->Story?S47Timeline::Day(M->Story->Clock())/3600:12;
 const float Night=Hour<6?1.f:Hour<7?float(7-Hour):float(FMath::Clamp((Hour-17.5)/1.25,0.,1.));
 const float Power=Shown?Night*S47ExteriorFixtures::SaroPower(W):0.f;
 for(int32 I=0;I<ArrivalLights.Num();++I)
 {
  if(URectLightComponent* L=ArrivalLights[I].Get()){L->SetVisibility(Power>.0001f);L->SetIntensity(ArrivalLightLumens[I]*Power);}
  if(LightFixtures.IsValidIndex(I))LightFixtures[I].Update(Shown,Power,FLinearColor(1.f,.76f,.43f));
 }
 // SARO-DOOR-20261203 (s47.look.SaroLightDoorPaint): the entrance leaf painted steel, its export material with the switch 0 (only
 // between these two: a material another owner set since is left alone)
 if(UStaticMeshComponent* Leaf=DoorLeaf.Get())if(UMaterialInterface* Was=LeafWas.Get())if(UMaterialInstanceDynamic* Paint=LeafPaint.Get())
 {
  UMaterialInterface* Want=FS47SaroLight::DoorPaint()?static_cast<UMaterialInterface*>(Paint):Was;
  // ENTRANCE-USABLE-20261204: every face slot of the leaf's box, so both faces wear the same paint
  for(int32 Slot=0;Slot<Leaf->GetNumMaterials();++Slot)
  {
   UMaterialInterface* Cur=Leaf->GetMaterial(Slot);
   if(Cur!=Want&&(Cur==Was||Cur==Paint))Leaf->SetMaterial(Slot,Want);
  }
 }
 // SARO-ENTRANCE-20261203 (s47.look.SaroLight): the parking pack's light down its wall, as built with the switch 0
 if(URectLightComponent* L=ArrivalLights.IsValidIndex(ParkingLight)?ArrivalLights[ParkingLight].Get():nullptr)
 {
  const FQuat Want=FS47SaroLight::On()?ParkingDown:ParkingBuilt;
  if(!L->GetComponentQuat().Equals(Want,1e-4f))L->SetWorldRotation(Want);
  // SARO-PACK-20261203 (the owner on saro-light-6: the pack over the reception sign has almost no haze): it scattered the built .15 in
  // the night fog; it takes the other packs' night-air glow (s47.look.SaroLightHaze), with no volumetric shadow of its own (no shafts
  // from its housing: a soft cone, as the other packs); the switch off gives back what it was built with. Never lowers another owner's
  // raise (a fog pocket or the lamp lift).
  // (FOG-TUNE2: eased back to the built .15 as the ground fog comes in, S47Atmos::GroundLampTame; what it set itself it may lower again)
  const float Haze=S47Atmos::GroundLampTame(FS47SaroLight::PackHaze(.15f),.15f);
  // (ParkingHazeSet: the value this code last WROTE, -1 when it holds nothing. It is ours while the light still has exactly that; then it
  // follows the wanted value. Not ours: it is raised only, never lowered from under another owner; a value changed by someone else is theirs.)
  const float Cur=L->VolumetricScatteringIntensity;
  const bool bOurs=ParkingHazeSet>=0.f&&FMath::IsNearlyEqual(Cur,ParkingHazeSet,.002f);
  if(ParkingHazeSet>=0.f&&!bOurs)ParkingHazeSet=-1.f; // (another owner took it)
  if(Haze>.15f)
  {
   const bool bWrite=bOurs?!FMath::IsNearlyEqual(Cur,Haze,.0005f):Cur<Haze-.002f;
   if(bWrite){L->SetVolumetricScatteringIntensity(Haze);ParkingHazeSet=Haze;}
   if(ParkingHazeSet>=0.f&&L->bCastVolumetricShadow)L->SetCastVolumetricShadow(false);
  }
  else if(bOurs){L->SetVolumetricScatteringIntensity(.15f);if(!L->bCastVolumetricShadow)L->SetCastVolumetricShadow(true);ParkingHazeSet=-1.f;}
 }
 // SARO-PACK-20261203: the parking pack's lens halo, as the other packs' (S47LampLift's share of the lens's glow, s47.look.LampLiftWallHalo;
 // flat on the lens face and gone near its plane, FS47SaroLight::HaloFaceAt; BaseSizeX is the sprite's height, BaseSizeY its width)
 if(UMaterialBillboardComponent* B=ParkingHalo.Get())
 {
  bool bShow=false;
  const float Size=FS47SaroLight::LensHaloSize();
  const APlayerController* PC=W->GetWorld()?W->GetWorld()->GetFirstPlayerController():nullptr;
  if(Size>0.f&&Power>.0001f&&PC&&PC->PlayerCameraManager)
  {
   float Across=Size,Up=Size,Bright=1.f;
   FS47SaroLight::HaloFaceAt(ParkingLensUE,ParkingNormalUE,PC->PlayerCameraManager->GetCameraLocation(),Size,1.f,Across,Up,Bright);
   static const auto* Share=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.LampLiftWallHalo"));
   const float K=Bright*1.5f*Power*(Share?FMath::Max(0.f,Share->GetFloat()):.35f);
   if(K>.002f)
   {
    bShow=true;const FLinearColor C=FLinearColor(1.f,.76f,.43f)*K;
    if(UMaterialInstanceDynamic* D=ParkingHaloMid.Get())if(!D->K2_GetVectorParameterValue(TEXT("Color")).Equals(C,.0005f))D->SetVectorParameterValue(TEXT("Color"),FLinearColor(C.R,C.G,C.B,1.f));
    if(B->Elements.Num()&&(!FMath::IsNearlyEqual(Across,ParkingHaloAcross,.01f)||!FMath::IsNearlyEqual(Up,ParkingHaloUp,.015f)))
    {B->Elements[0].BaseSizeX=Up*50.f;B->Elements[0].BaseSizeY=Across*50.f;ParkingHaloAcross=Across;ParkingHaloUp=Up;B->UpdateBounds();B->MarkRenderStateDirty();}
   }
  }
  if(B->GetVisibleFlag()!=bShow)B->SetVisibility(bShow);
 }

}

void FS47SaroArrival::RetireCanopyLight()
{
 if(ArrivalLights.IsValidIndex(3))if(auto* L=ArrivalLights[3].Get())L->DestroyComponent();
}

bool FS47SaroArrival::Audit(TArray<FString>& Lines)const
{
 bool Ok=true;auto Check=[&](bool Pass,const FString& Why){Lines.Add(FString::Printf(TEXT("%s SARO arrival %s"),Pass?TEXT("OK"):TEXT("FAIL"),*Why));Ok&=Pass;};
 Check(WalkMoved==1&&DriveMoved==1,TEXT("monument moved in walk and drive data atomically"));Check(RemovedTriangles==12,TEXT("exact old sign cube removed,228 concrete triangles preserved"));
 const UStaticMeshComponent* C=Parking.Get();Check(C&&FMath::Abs(C->Bounds.GetBox().Max.Z/100+.576)<.0001,TEXT("actual lot visual top -0.576 metres,24mm over unchanged floor"));
 Check(C&&C->GetMaterial(0)&&C->GetMaterial(0)->GetBlendMode()==BLEND_Opaque&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("one world-projected opaque asphalt material; visual finish does not change query floor"));
 bool QueryAtFloor=false;for(const auto& Weak:FloorQueries)if(const UBoxComponent* Q=Cast<UBoxComponent>(Weak.Get()))
  if(FMath::Abs(Q->GetComponentLocation().X/100+13)<.0001&&FMath::Abs(Q->GetComponentLocation().Y/100-15.5)<.0001&&FMath::Abs(Q->Bounds.GetBox().Max.Z/100+.6)<.0001)QueryAtFloor=true;
 Check(QueryAtFloor,TEXT("separate actual visitor query box top remains -0.600 metres"));
 if(const AS47Web* W=Web.Get())for(double X:{-18.2,-12.8,-7.8})for(double Z:{10.5,14.3,20.5})Check(FMath::Abs(US47Night::SaroFloorAt(W,X,Z)+.6)<1e-8,TEXT("existing SARO floor equals new parking plane"));
 Check(RetiredSurfaces.Num()==5,TEXT("original crossing path, shoulder/turn gravel, road, stop stripe and gravel path retired"));
 if(const AS47Web* W=Web.Get())for(int32 I:RetiredSurfaces)
  if(const auto* N=W->Node(I))if(const auto* Old=Cast<UStaticMeshComponent>(N->Comp.Get()))Check(!Old->IsVisible()&&Old->bHiddenInGame,TEXT("retired ground ribbon stays hidden"));
 Check(C&&C->GetStaticMesh()&&C->GetStaticMesh()->GetNumTriangles(0)==191,TEXT("single 191-triangle asphalt union: no lot/road/forecourt overlap"));
 const auto* Walk=WalkPaving.Get();Check(Walk&&Walk->GetStaticMesh()&&Walk->GetStaticMesh()->GetNumTriangles(0)==16,TEXT("single 16-triangle concrete route, including highway connection"));
 Check(WindowGlass.IsValid(),TEXT("restrained lit transparent window, no opaque/emissive backing"));
 Check(Entrance.IsValid()&&EntranceDoor.IsValid(),TEXT("Blender entrance canopy, surround and live door hardware present"));
 if(const AS47Web* W=Web.Get())if(const auto* N=W->Node(OldRampRails))if(const auto* Rails=Cast<UStaticMeshComponent>(N->Comp.Get()))
  Check(!Rails->IsVisible()&&Rails->GetCollisionEnabled()!=ECollisionEnabled::NoCollision,TEXT("one railing a side: the export's square ramp rails hidden under the entrance's round ones, their collision kept"));
 Check(VisitorSigns.Num()==2&&VisitorSigns[0].IsValid()&&VisitorSigns[1].IsValid()
  &&VisitorSigns[0].Get()!=VisitorSigns[1].Get()&&VisitorSigns[0]->IsRegistered()&&VisitorSigns[1]->IsRegistered()
  &&!VisitorSigns[0]->GetComponentLocation().Equals(VisitorSigns[1]->GetComponentLocation(),.01),
  TEXT("two natural sized visitor signs replace three oversized boards"));
 for(const auto& Weak:VisitorSigns)if(const auto* Sign=Weak.Get())
  Check(Sign->GetStaticMesh()&&Sign->Bounds.BoxExtent.X<30&&Sign->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("visitor sign less than 60cm wide; original movement authority retained"));
 if(AS47Web* W=Web.Get())if(const auto* Detail=EntranceDoor.Get())
  Check(W->Obj(TEXT("annex.exitHinge")).IsValid()&&Detail->GetAttachParent()==W->Node(W->Handle(TEXT("annex.exitHinge")))->Comp.Get(),TEXT("entrance hardware follows original animated door hinge"));
 return Ok;
}
