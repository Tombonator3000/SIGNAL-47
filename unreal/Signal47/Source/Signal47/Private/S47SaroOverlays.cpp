#include "S47SaroOverlays.h"
#include "S47Web.h"
#include "S47Three.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "RenderUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformTime.h"
#include "HAL/IConsoleManager.h"
namespace
{
// ROSWELL-HITS-20261125: the photo lab's grime (web node 'clutter:lab:dirt', geo 311: a transparent overlay, no depth write, no shadow)
// was laid by the web's room-dirt pass round the room's own bounds, so eight of its floor plates (y 0.004, the lab's floor) run past the
// lab's north wall (z -5.8) and east wall (x 19.0) out over the yard (y -0.62): x 12.0..19.8, z -6.6..-5.8 and the gap by the east wing
// (x 19.0..19.8), 0.6 m over the ground. Like every web mesh it blocked Visibility, so a Roswell body's capsule met a floating plate at
// 19.7 -6.5 (path4: "hit N473 ... 'clutter:lab:dirt' #473 at 19.66 0.00 -6.46, the capsule began inside it"), and the lab's dirt stood
// in the way of every other Visibility query in the yard there (alien sight lines, the walker's own floor ray, a look ray).
TAutoConsoleVariable<int32> CVarHideLabDirt(TEXT("s47.saro.HideLabDirt"),1,
 TEXT("ROSWELL-HITS-20261125: the photo lab's grime overlay (clutter:lab:dirt) answers no query (it is a transparent dirt film) and the floor ")
 TEXT("plates of it that lie outside the lab, 0.6 m over the yard, are cut away (1); or no query and the whole overlay hidden (2); or as ")
 TEXT("before: it blocks Visibility queries and its yard plates float by the north wall (0)."));
// the lab's floor (the walk zone 'lab', x 12.8..19.0, z -5.8..0.8; its grime mesh begins at x 11.7): a floor plate whose middle lies
// outside it is in the yard
bool LabYardPlate(const FVector& A,const FVector& B,const FVector& C)
{
 if(FMath::Max3(A.Y,B.Y,C.Y)>.05||FMath::Min3(A.Y,B.Y,C.Y)<-.05)return false;
 const FVector M=(A+B+C)/3.;
 return M.Z<-5.8||M.X>19.0;
}
UStaticMesh* LabDirtCut(AS47Web* W,UStaticMesh* Original,int32& Removed)
{
 Removed=0;
 if(!Original||!Original->bAllowCPUAccess||!Original->GetRenderData()||Original->GetRenderData()->LODResources.Num()!=1)return nullptr;
 const auto& Src=Original->GetRenderData()->LODResources[0];const auto& B=Src.VertexBuffers;
 if(!B.PositionVertexBuffer.GetVertexData()||!B.StaticMeshVertexBuffer.GetTangentData()||!B.StaticMeshVertexBuffer.GetTexCoordData()||Src.IndexBuffer.GetIndexDataSize()==0)return nullptr;
 TArray<uint32> Old,Keep;Src.IndexBuffer.GetCopy(Old);Keep.Reserve(Old.Num());
 TArray<FStaticMeshSection> Sections;
 const auto At=[&B](uint32 I){return S47Three::ToThree(FVector(B.PositionVertexBuffer.VertexPosition(I)));};
 for(const FStaticMeshSection& Section:Src.Sections)
 {
  FStaticMeshSection Copy=Section;Copy.FirstIndex=Keep.Num();Copy.NumTriangles=0;
  for(uint32 I=Section.FirstIndex;I<Section.FirstIndex+Section.NumTriangles*3;I+=3)
  {
   if(I+2>=uint32(Old.Num()))return nullptr;
   const uint32 A=Old[I],Bb=Old[I+1],Cc=Old[I+2];
   if(FMath::Max3(A,Bb,Cc)>=B.PositionVertexBuffer.GetNumVertices())return nullptr;
   if(LabYardPlate(At(A),At(Bb),At(Cc))){++Removed;continue;}
   Keep.Append({A,Bb,Cc});++Copy.NumTriangles;
  }
  if(Copy.NumTriangles)Sections.Add(Copy);
 }
 if(Removed==0||Sections.Num()==0)return nullptr;
 // the same runtime render-data clone as S47ExteriorFixtures' Patch: every vertex, normal, UV and colour kept, only the yard's triangles gone
 auto* Cut=NewObject<UStaticMesh>(W,TEXT("SaroLabDirtIndoors"),RF_Transient);
 Cut->bAllowCPUAccess=true;Cut->NeverStream=true;Cut->bSupportRayTracing=Original->bSupportRayTracing;
 Cut->GetStaticMaterials()=Original->GetStaticMaterials();
 auto Data=MakeUnique<FStaticMeshRenderData>();Data->AllocateLODResources(1);
 Data->Bounds=Original->GetRenderData()->Bounds;Data->ScreenSize[0].Default=1;
 Data->NumInlinedLODs=1;Data->CurrentFirstLODIdx=0;Data->bReadyForStreaming=false;
 auto& Dst=Data->LODResources[0];Dst.Sections.Append(Sections);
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
  if(!B.ColorVertexBuffer.GetVertexData())return nullptr;
  Dst.VertexBuffers.ColorVertexBuffer.Init(Colors,true);
  for(uint32 I=0;I<Colors;++I)Dst.VertexBuffers.ColorVertexBuffer.VertexColor(I)=B.ColorVertexBuffer.VertexColor(I);
 }
 Dst.bHasColorVertexData=Colors>0;Dst.bBuffersInlined=true;Dst.bIsOptionalLOD=false;
 Dst.SourceMeshBounds=Data->Bounds;Dst.MaxDeviation=0;Dst.IndexBuffer.SetIndices(Keep,EIndexBufferStride::Force32Bit);
 bool InitRT=Cut->bSupportRayTracing;
#if !WITH_EDITOR
 InitRT=InitRT&&IsRayTracingAllowed();
#endif
 if(InitRT)Data->InitializeRayTracingRepresentationFromRenderingLODs();
 Cut->SetRenderData(MoveTemp(Data));Cut->SetExtendedBounds(Original->GetBounds());Cut->InitResources();
 return Cut;
}
// s47.saro.HideLabDirt, asked each update (cheap: the node is found once; a change of the cvar is applied, and a query another system
// turned back on is turned off again)
void LabDirt(AS47Web* W)
{
 struct FLab { int32 Node=-2; TWeakObjectPtr<UStaticMesh> Original,Cut; int32 Mode=0; bool bCutTried=false; };
 static TMap<TWeakObjectPtr<AS47Web>,FLab> Labs;
 for(auto It=Labs.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
 FLab& L=Labs.FindOrAdd(TWeakObjectPtr<AS47Web>(W));
 if(L.Node==-2)
 {
  L.Node=-1;
  for(int32 I=0;I<W->PartCount();++I)if(const auto* N=W->Node(I))if(N->Geo==311&&N->Name==TEXT("clutter:lab:dirt")){L.Node=I;break;}
 }
 const auto* N=W->Node(L.Node);
 auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
 if(!C)return;
 const int32 Mode=FMath::Clamp(CVarHideLabDirt.GetValueOnGameThread(),0,2);
 if(Mode>0&&C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 if(Mode==L.Mode)return;
 if(!L.Original.IsValid())L.Original=C->GetStaticMesh();
 if(Mode==0)C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); // (as AS47Web made it: QueryOnly, Visibility blocked)
 if(Mode==1&&!L.bCutTried)
 {
  L.bCutTried=true;int32 Removed=0;
  // (its node sits at the web's origin, so its vertices are the world's three.js metres, as S47ExteriorFixtures' Patch asks)
  if(W->NodeWorldThree(L.Node).Equals(FTransform::Identity,.0001))L.Cut=LabDirtCut(W,L.Original.Get(),Removed);
  UE_LOG(LogTemp,Display,TEXT("S47: the photo lab's grime answers no query; %s"),L.Cut.IsValid()?*FString::Printf(TEXT("%d triangles of its floor plates out over the yard cut away"),Removed)
   :TEXT("its yard plates could not be cut (no CPU copy of the mesh, or not at the origin): they stay"));
 }
 UStaticMesh* Want=Mode==1&&L.Cut.IsValid()?L.Cut.Get():L.Original.Get();
 if(Want&&C->GetStaticMesh()!=Want)C->SetStaticMesh(Want);
 if(Mode==2||L.Mode==2)C->SetHiddenInGame(Mode==2);
 L.Mode=Mode;
}

struct FOverlayVertex { float X,Y,Z,NX,NY,NZ,U,V,R,G,B,A; };
#include "S47SaroOverlayGeometry.inl"
UStaticMesh* Finish(AS47Web* W,const FName Name,TUniquePtr<FStaticMeshRenderData> Data,UMaterialInterface* Material,const FBox& Bounds)
{
 auto* Mesh=NewObject<UStaticMesh>(W,Name,RF_Transient);
 Mesh->bAllowCPUAccess=true;Mesh->NeverStream=true;Mesh->bSupportRayTracing=false;
 FStaticMaterial Slot(Material);Slot.UVChannelData=FMeshUVChannelInfo(1.f);Mesh->GetStaticMaterials().Add(Slot);
 Data->Bounds=FBoxSphereBounds(Bounds);Data->CurrentFirstLODIdx=0;Data->bReadyForStreaming=false;
 Mesh->SetRenderData(MoveTemp(Data));Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds));Mesh->InitResources();return Mesh;
}
void Section(FStaticMeshLODResources& L,uint32 Count)
{
 FStaticMeshSection S;S.MaterialIndex=0;S.FirstIndex=0;S.NumTriangles=Count/3;S.MinVertexIndex=0;S.MaxVertexIndex=Count-1;S.bEnableCollision=false;S.bCastShadow=false;L.Sections.Add(S);
 L.bHasColorVertexData=true;L.bBuffersInlined=true;L.bIsOptionalLOD=false;L.MaxDeviation=0;
}
UStaticMesh* RoomMesh(AS47Web* W,int32 Geo,UMaterialInterface* Material)
{
 const FOverlayVertex* V=Geo==220?Grime220:Grime377;
 const uint32 Count=Geo==220?UE_ARRAY_COUNT(Grime220):UE_ARRAY_COUNT(Grime377);
 auto Data=MakeUnique<FStaticMeshRenderData>();Data->AllocateLODResources(1);Data->ScreenSize[0].Default=1;Data->NumInlinedLODs=1;
 auto& L=Data->LODResources[0];L.VertexBuffers.PositionVertexBuffer.Init(Count,true);
 auto& T=L.VertexBuffers.StaticMeshVertexBuffer;T.SetUseFullPrecisionUVs(true);T.Init(Count,1,true);
 FBox Bounds(ForceInit);TArray<uint32> Indices;TArray<FColor> Colors;Indices.Reserve(Count);Colors.Reserve(Count);
 for(uint32 I=0;I<Count;++I)
 {
  const auto& P=V[I];const FVector At=S47Three::ToUE(FVector(P.X,P.Y,P.Z));Bounds+=At;
  L.VertexBuffers.PositionVertexBuffer.VertexPosition(I)=FVector3f(At);
  const FVector N(P.NX,P.NZ,P.NY);const FVector Tangent=FVector::CrossProduct(FMath::Abs(N.Z)>.9?FVector::RightVector:FVector::UpVector,N).GetSafeNormal();
  T.SetVertexTangents(I,FVector3f(Tangent),FVector3f(FVector::CrossProduct(N,Tangent)),FVector3f(N));
  // Exported glTF UVs and linear vertex colour, matching the native importer.
  T.SetVertexUV(I,0,FVector2f(P.U,P.V));Colors.Add(FLinearColor(P.R,P.G,P.B,P.A).ToFColor(false));
  // The three.js to UE axis swap already changes glTF CCW to UE clockwise.
  Indices.Add(I);
 }
 L.VertexBuffers.ColorVertexBuffer.InitFromColorArray(Colors);Section(L,Count);L.SourceMeshBounds=FBoxSphereBounds(Bounds);
 L.IndexBuffer.TrySetAllowCPUAccess(true);L.IndexBuffer.SetIndices(Indices,EIndexBufferStride::Force32Bit);
 return Finish(W,*FString::Printf(TEXT("SaroOverlayStable%d"),Geo),MoveTemp(Data),Material,Bounds);
}
UStaticMesh* PipeMesh(AS47Web* W,UStaticMesh* Source,UMaterialInterface* Material)
{
 if(!Source||!Source->bAllowCPUAccess||!Source->GetRenderData())return nullptr;
 const auto& Old=*Source->GetRenderData();if(Old.LODResources.Num()!=3)return nullptr;
 auto Data=MakeUnique<FStaticMeshRenderData>();Data->AllocateLODResources(3);Data->NumInlinedLODs=3;FBox Bounds(ForceInit);int32 Moved=0,Doorway=0;
 for(int32 Level=0;Level<3;++Level)
 {
  const auto& O=Old.LODResources[Level];auto& L=Data->LODResources[Level];const uint32 Count=O.VertexBuffers.PositionVertexBuffer.GetNumVertices();
  if(Count==0||O.GetNumTriangles()!=1233||O.Sections.Num()!=1)return nullptr;
  Data->ScreenSize[Level]=Old.ScreenSize[Level];L.VertexBuffers.PositionVertexBuffer.Init(Count,true);
  auto& T=L.VertexBuffers.StaticMeshVertexBuffer;const auto& OT=O.VertexBuffers.StaticMeshVertexBuffer;T.SetUseFullPrecisionUVs(true);T.Init(Count,OT.GetNumTexCoords(),true);
  TArray<FColor> Colors;FBox LocalBounds(ForceInit);
  for(uint32 I=0;I<Count;++I)
  {
   FVector3f P=O.VertexBuffers.PositionVertexBuffer.VertexPosition(I);
   // Six roof leaders: their legacy wet marks were 112mm off the wall,
   // inside the pipe's 55..145mm volume. Put the marks on the wall instead.
   const bool South=FMath::Abs(P.Y-561.2f)<.02f,North=FMath::Abs(P.Y+561.2f)<.02f;
   const float X= P.X*.01f;bool Leader=false;
   for(float Centre:South?TArray<float>{20.75f,31.85f,38.4f}:TArray<float>{20.8f,29.6f,38.4f})Leader|=FMath::Abs(X-Centre)<.351f;
   if((South||North)&&Leader&&P.Z>=4.9f&&P.Z<=65.1f){P.Y=South?551.6f:-551.6f;++Moved;}
   L.VertexBuffers.PositionVertexBuffer.VertexPosition(I)=P;LocalBounds+=FVector(P);Bounds+=FVector(P);
   T.SetVertexTangents(I,OT.VertexTangentX(I),OT.VertexTangentY(I),OT.VertexTangentZ(I));
   for(uint32 UV=0;UV<OT.GetNumTexCoords();++UV)T.SetVertexUV(I,UV,OT.GetVertexUV(I,UV));
   Colors.Add(O.VertexBuffers.ColorVertexBuffer.GetNumVertices()==Count?O.VertexBuffers.ColorVertexBuffer.VertexColor(I):FColor::White);
  }
  L.VertexBuffers.ColorVertexBuffer.InitFromColorArray(Colors);TArray<uint32> Indices;O.IndexBuffer.GetCopy(Indices);
  // SARO-DOOR-20261203 (the owner: a plane before the visitor entrance that stays with the door open): g455's stain card stood 1.7cm
  // before the leaf, inside the opening (Three x -6.312, z 5.525..5.875, y 1.3..2.2). A triangle wholly on that wall plane, inside the
  // opening's width (5.22..6.18) and reaching under its head (2.12) collapses to a point; the stains over the head and beside it stay.
  // Same test as Tools/sarosite/prepare_stain_trim.py DOORWAYS; counts and sections are kept so every LOD check still holds.
  for(int32 K=0;K+2<Indices.Num();K+=3)
  {
   bool In=true;float Low=1e9f;
   for(int32 J=0;J<3;++J){const FVector3f& P=L.VertexBuffers.PositionVertexBuffer.VertexPosition(Indices[K+J]);In&=FMath::Abs(P.X+631.2f)<.02f&&P.Y>=521.9f&&P.Y<=618.1f;Low=FMath::Min(Low,P.Z);}
   if(In&&Low<211.9f){Indices[K+1]=Indices[K+2]=Indices[K];++Doorway;}
  }
  L.IndexBuffer.TrySetAllowCPUAccess(true);L.IndexBuffer.SetIndices(Indices,EIndexBufferStride::Force32Bit);
  L.Sections=O.Sections;for(auto& S:L.Sections){S.bCastShadow=false;S.bEnableCollision=false;}L.bHasColorVertexData=true;L.bBuffersInlined=true;L.bIsOptionalLOD=false;L.SourceMeshBounds=FBoxSphereBounds(LocalBounds);L.MaxDeviation=O.MaxDeviation;
 }
 if(Moved==0)return nullptr;
 UE_LOG(LogTemp,Display,TEXT("S47: downpipe wet marks seated on wall, %d vertices across three LODs; %d entrance doorway stain triangles removed"),Moved,Doorway);
 return Finish(W,TEXT("SaroOverlayStablePipes"),MoveTemp(Data),Material,Bounds);
}
}
void S47SaroOverlays::Update(AS47Web* W)
{
 if(!W||!W->IsLoaded()||FParse::Param(FCommandLine::Get(),TEXT("S47SaroOverlayOriginal")))return;
 LabDirt(W); // ROSWELL-HITS-20261125 (s47.saro.HideLabDirt)
 struct FProgress { uint8 Done=0; double NextAttempt=0; };
 static TMap<TWeakObjectPtr<AS47Web>,FProgress> Progress;
 for(auto It=Progress.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
 auto& State=Progress.FindOrAdd(TWeakObjectPtr<AS47Web>(W));
 if(State.Done==7||FPlatformTime::Seconds()<State.NextAttempt)return;
 State.NextAttempt=FPlatformTime::Seconds()+.5;
 for(int32 I=0;I<W->PartCount();++I)if(const auto* N=W->Node(I))
 {
  const bool Room=(N->Geo==220&&N->Name==TEXT("clutter:control:dirt"))||(N->Geo==377&&N->Name==TEXT("clutter:annex:dirt"));
  if(!Room&&N->Geo!=455)continue;
  const uint8 Bit=N->Geo==220?1:N->Geo==377?2:4;if(State.Done&Bit)continue;
  auto* C=Cast<UStaticMeshComponent>(N->Comp.Get());if(!C||!C->GetStaticMesh()||!C->GetMaterial(0))continue;
  UStaticMesh* Old=C->GetStaticMesh();if(Old->GetName().StartsWith(TEXT("SaroOverlayStable"))){State.Done|=Bit;continue;}
  UStaticMesh* New=nullptr;
  if(Room&&Old->GetNumTriangles(0)==(N->Geo==220?176:284))New=RoomMesh(W,N->Geo,C->GetMaterial(0));
  else if(N->Geo==455&&Old->GetName()==TEXT("SM_EW_AccessStains"))New=PipeMesh(W,Old,C->GetMaterial(0));
  if(New){State.Done|=Bit;C->SetStaticMesh(New);C->SetCastShadow(false);UE_LOG(LogTemp,Display,TEXT("S47: stable SARO overlay geometry %d"),N->Geo);}
 }
}
