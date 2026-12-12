// Unreal-only replacement of the motel presentation. Imported assets never own story interactions.
#include "S47MotelV2.h"
#include "HAL/IConsoleManager.h"
#include "S47Web.h"
#include "S47WorldLayer.h"
#include "S47Glow.h"
#include "S47Three.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/RectLightComponent.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicsEngine/BodySetup.h"
#include "RenderUtils.h"
#include "StaticMeshResources.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47MotelV2,Log,All);
TArray<FS47MotelV2::FFloor> FS47MotelV2::Floors;
TWeakObjectPtr<UStaticMeshComponent> FS47MotelV2::PhotoSignComponent;
namespace
{
 using FValues=TArray<TSharedPtr<FJsonValue>>;
 FVector Vec(const FValues& A){return FVector(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber());}
 bool VectorValid(const FValues& A,int32 N){if(A.Num()!=N)return false;for(const auto& V:A)if(V->Type!=EJson::Number||!FMath::IsFinite(V->AsNumber()))return false;return true;}
 int32 Tris(UStaticMesh* M){return M&&M->GetRenderData()&&M->GetNumLODs()>0?M->GetNumTriangles(0):-1;}
 UStaticMeshComponent* MeshAt(AS47Web* W,int32 I){const auto* N=W->Node(I);return N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;}
 void Retire(UStaticMeshComponent* C){C->SetVisibility(false,false);C->SetHiddenInGame(true,false);C->SetCastShadow(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
 int32 FindChild(AS47Web* W,int32 Root,const FString& Name)
 {
  TArray<int32> Pending;Pending.Add(Root);
  while(!Pending.IsEmpty()){const int32 I=Pending.Pop(EAllowShrinking::No);const auto* N=W->Node(I);if(!N)continue;if(N->Name==Name)return I;Pending.Append(N->Children);}
  return INDEX_NONE;
 }
 FS47Rect ParseMotelRect(const FValues& A){FS47Rect R;R.MinX=A[0]->AsNumber();R.MaxX=A[1]->AsNumber();R.MinZ=A[2]->AsNumber();R.MaxZ=A[3]->AsNumber();return R;}
 bool Same(const FS47Rect& A,const FS47Rect& B){return FMath::Abs(A.MinX-B.MinX)<.06&&FMath::Abs(A.MaxX-B.MaxX)<.06&&FMath::Abs(A.MinZ-B.MinZ)<.06&&FMath::Abs(A.MaxZ-B.MaxZ)<.06;}
 bool ValidRect(const FValues& A){return VectorValid(A,4)&&A[0]->AsNumber()<A[1]->AsNumber()&&A[2]->AsNumber()<A[3]->AsNumber();}
 FValues RectValues(const FS47Rect& R){return {MakeShared<FJsonValueNumber>(R.MinX),MakeShared<FJsonValueNumber>(R.MaxX),MakeShared<FJsonValueNumber>(R.MinZ),MakeShared<FJsonValueNumber>(R.MaxZ)};}
 // MOTEL-FACADE-20261109: the old office front in the court's wear layer (node 769, /Game/MotelV2/Trim/g529): 52 triangles in one
 // plane at x -40.988, y 0..2.8, z 22..27.8 (the layer's own terms, three metres; Tools/motelv2 trim_geo_004.glb, counted 9 November).
 const FBox OfficeFront(FVector(-41.0,-.05,21.98),FVector(-40.975,2.85,27.82));
 constexpr int32 OfficeFrontTriangles=52;
 // A runtime copy of a cooked mesh without the triangles wholly inside Box (the mesh's own terms, three metres): the same render-data
 // clone as S47StreetLamps' Cut(), every other triangle, vertex, UV, colour and slot kept. It reads the vertex buffer only when the
 // asset keeps its CPU data (bAllowCPUAccess, Tools/streetlamps/prepare_motel_cpu.py); otherwise nullptr and nothing is read.
 UStaticMesh* CutOut(UObject* Outer,UStaticMesh* Original,const FBox& Box,int32& Removed)
 {
  Removed=0;
  if(!Original||!Original->bAllowCPUAccess||!Original->GetRenderData()||Original->GetRenderData()->LODResources.Num()!=1)return nullptr;
  const auto& Src=Original->GetRenderData()->LODResources[0];const auto& VB=Src.VertexBuffers;
  if(!VB.PositionVertexBuffer.GetVertexData()||!VB.StaticMeshVertexBuffer.GetTangentData()||!VB.StaticMeshVertexBuffer.GetTexCoordData()||Src.IndexBuffer.GetIndexDataSize()==0)return nullptr;
  TArray<uint32> Old,Keep;Src.IndexBuffer.GetCopy(Old);Keep.Reserve(Old.Num());
  TArray<FStaticMeshSection> Sections;
  const uint32 Verts=VB.PositionVertexBuffer.GetNumVertices();
  const auto In=[&VB,&Box](uint32 V){return Box.IsInsideOrOn(S47Three::ToThree(FVector(VB.PositionVertexBuffer.VertexPosition(V))));};
  for(const FStaticMeshSection& Section:Src.Sections)
  {
   FStaticMeshSection Copy=Section;Copy.FirstIndex=Keep.Num();Copy.NumTriangles=0;
   for(uint32 I=Section.FirstIndex;I<Section.FirstIndex+Section.NumTriangles*3;I+=3)
   {
    if(I+2>=uint32(Old.Num()))return nullptr;
    const uint32 A=Old[I],Bv=Old[I+1],Cv=Old[I+2];
    if(FMath::Max3(A,Bv,Cv)>=Verts)return nullptr;
    if(In(A)&&In(Bv)&&In(Cv)){++Removed;continue;}
    Keep.Append({A,Bv,Cv});++Copy.NumTriangles;
   }
   if(Copy.NumTriangles)Sections.Add(Copy);
  }
  auto* Out=NewObject<UStaticMesh>(Outer,NAME_None,RF_Transient);
  Out->bAllowCPUAccess=true;Out->NeverStream=true;Out->bSupportRayTracing=Original->bSupportRayTracing;
  Out->GetStaticMaterials()=Original->GetStaticMaterials();Out->SetLightMapCoordinateIndex(Original->GetLightMapCoordinateIndex());
  auto Data=MakeUnique<FStaticMeshRenderData>();Data->AllocateLODResources(1);
  Data->Bounds=Original->GetRenderData()->Bounds;Data->ScreenSize[0].Default=1;
  Data->NumInlinedLODs=1;Data->CurrentFirstLODIdx=0;Data->bReadyForStreaming=false;
  auto& Dst=Data->LODResources[0];Dst.Sections.Append(Sections);
  Dst.VertexBuffers.PositionVertexBuffer.Init(VB.PositionVertexBuffer,true);
  auto& Tangents=Dst.VertexBuffers.StaticMeshVertexBuffer;
  Tangents.SetUseHighPrecisionTangentBasis(VB.StaticMeshVertexBuffer.GetUseHighPrecisionTangentBasis());
  Tangents.SetUseFullPrecisionUVs(VB.StaticMeshVertexBuffer.GetUseFullPrecisionUVs());
  Tangents.Init(VB.StaticMeshVertexBuffer.GetNumVertices(),VB.StaticMeshVertexBuffer.GetNumTexCoords(),true);
  for(uint32 I=0;I<VB.StaticMeshVertexBuffer.GetNumVertices();++I)
  {
   Tangents.SetVertexTangents(I,FVector3f(VB.StaticMeshVertexBuffer.VertexTangentX(I)),VB.StaticMeshVertexBuffer.VertexTangentY(I),FVector3f(VB.StaticMeshVertexBuffer.VertexTangentZ(I)));
   for(uint32 U=0;U<VB.StaticMeshVertexBuffer.GetNumTexCoords();++U)Tangents.SetVertexUV(I,U,VB.StaticMeshVertexBuffer.GetVertexUV(I,U));
  }
  const uint32 Colors=VB.ColorVertexBuffer.GetNumVertices();
  if(Colors)
  {
   if(!VB.ColorVertexBuffer.GetVertexData())return nullptr;
   Dst.VertexBuffers.ColorVertexBuffer.Init(Colors,true);
   for(uint32 I=0;I<Colors;++I)Dst.VertexBuffers.ColorVertexBuffer.VertexColor(I)=VB.ColorVertexBuffer.VertexColor(I);
  }
  Dst.bHasColorVertexData=Colors>0;Dst.bBuffersInlined=true;Dst.bIsOptionalLOD=false;
  // the index buffer keeps its CPU copy too: the new collision below is cooked from it
  Dst.SourceMeshBounds=Data->Bounds;Dst.MaxDeviation=0;Dst.IndexBuffer.TrySetAllowCPUAccess(true);Dst.IndexBuffer.SetIndices(Keep,EIndexBufferStride::Force32Bit);
  bool InitRT=Out->bSupportRayTracing;
#if !WITH_EDITOR
  InitRT=InitRT&&IsRayTracingAllowed();
#endif
  if(InitRT)Data->InitializeRayTracingRepresentationFromRenderingLODs();
  Out->SetRenderData(MoveTemp(Data));Out->SetExtendedBounds(Original->GetBounds());
  return Out;
 }
 // Collision of its own for the copy, cooked at runtime from what it draws (complex as simple, every section), so a trace meets what
 // is drawn and not the removed faces. False: nothing was cooked (the caller keeps the original's body then).
 bool CookOwnCollision(UStaticMesh* Mesh)
 {
  if(!Mesh)return false;
  auto* Body=NewObject<UBodySetup>(Mesh,NAME_None,RF_Transient);
  Body->CollisionTraceFlag=CTF_UseComplexAsSimple;Body->bMeshCollideAll=true;Body->bHasCookedCollisionData=true;Body->bNeverNeedsCookedCollisionData=false;
  Mesh->SetBodySetup(Body);Body->InvalidatePhysicsData();Body->CreatePhysicsMeshes();
  return !Body->bFailedToCreatePhysicsMeshes&&Body->TriMeshGeometries.Num()>0;
 }
}

FS47MotelV2::~FS47MotelV2()
{
 for(const auto& Weak:NeonSpill)if(auto* L=Weak.Get();L&&L->GetOwner()==Web.Get())L->DestroyComponent();
 NeonHalo.Destroy();
}

TSharedPtr<FS47MotelV2> FS47MotelV2::Build(AS47Web* W)
{
 Floors.Reset();PhotoSignComponent.Reset();
 if(!W||FParse::Param(FCommandLine::Get(),TEXT("S47MotelV2Off"))||FParse::Param(FCommandLine::Get(),TEXT("S47TownBuildingsOff"))||FParse::Param(FCommandLine::Get(),TEXT("S47PropsOff")))return {};
 FString Text;TSharedPtr<FJsonObject> J;
 if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("MotelV2/assembly.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),J)||!J.IsValid())
 {UE_LOG(LogS47MotelV2,Warning,TEXT("S47: motel V2 metadata unavailable; existing motel retained"));return {};}
 auto Reject=[](const FString& Reason){UE_LOG(LogS47MotelV2,Error,TEXT("S47: motel V2 rejected: %s; existing motel retained"),*Reason);};
 const TSharedPtr<FJsonObject>* PartsJson=nullptr;
 if(!J->TryGetObjectField(TEXT("parts"),PartsJson)||(*PartsJson)->Values.IsEmpty()){Reject(TEXT("missing parts"));return {};}
 const int32 Motel=W->Handle(TEXT("world.motel.group"));if(!W->Node(Motel)||W->Node(Motel)->Parent>=0||!W->Node(Motel)->Q.Equals(FQuat::Identity,.00001)||!W->Node(Motel)->S.Equals(FVector::OneVector,.00001)){Reject(TEXT("motel parent must remain an unrotated translation root"));return {};}
 struct FPart {FString Name;UStaticMesh* Mesh;int32 Parent;FVector At;};
 struct FPatch {UStaticMeshComponent* Comp;UStaticMesh* Mesh;TArray<int32> Slots;bool Hidden;};
 struct FCar {int32 Node;FVector Target;FString Id;};
 TArray<FPart> NewParts;TArray<FPatch> Patches;TArray<UStaticMeshComponent*> Retired;TArray<FCar> Cars;
 TArray<int32> RetiredRoots;TArray<FMovedInteraction> Moves;
 TArray<FS47Rect> Disable,Add,Zones;TArray<TPair<FS47Rect,FS47Rect>> CarRects;TArray<FFloor> NewFloors;
 TMap<int32,FVector> Protected;
 for(const TCHAR* H:{TEXT("world.motel.tv.group"),TEXT("world.motel.objs.envelope"),TEXT("world.motel.objs.message"),TEXT("world.motel.objs.key6Hook"),TEXT("world.motel.objs.officePhoneHandset"),TEXT("world.motel.objs.room6DoorLeaf"),TEXT("world.motel.proxies.register"),TEXT("world.motel.proxies.room6Door")})
 {
  const int32 I=W->Handle(H);if(!W->Node(I)||!W->Node(I)->Comp.IsValid()){Reject(FString(TEXT("protected handle "))+H);return {};}
  Protected.Add(I,W->WorldThree(I));
 }
 // The room6 window owns a live lit/dark material. Its old native replacement had hidden this leaf.
 auto* RoomWindow=MeshAt(W,686);const auto* WindowNode=W->Node(686);
 if(!RoomWindow||!WindowNode||WindowNode->Geo!=471||WindowNode->Parent!=663||RoomWindow->GetNumMaterials()!=1){Reject(TEXT("room6 live window predecessor"));return {};}
 // weathering.ts pool(...,'up') legger additive lyskvad 2cm over mottakerflaten
 // for å unngå z-fighting. Tegning og materialbinding beholdes; dette er
 // lysdekor, ikke solide gulvflater som skal besvare fysikkspørringer.
 const auto* PoolNode=W->Node(770);const auto* PoolParent=W->Node(767);auto* LightPools=MeshAt(W,770);
 UStaticMesh* PoolMesh=LightPools?LightPools->GetStaticMesh():nullptr;
 UMaterialInterface* PoolMaterial=LightPools?LightPools->GetMaterial(0):nullptr;
 if(!PoolNode||PoolNode->Geo!=530||PoolNode->Parent!=767||PoolNode->bInstanced||PoolNode->Mats.Num()!=1||PoolNode->Mats[0]!=351
  ||!PoolParent||PoolParent->Name!=TEXT("dress/court")||!PoolParent->Comp.IsValid()||!LightPools||LightPools->GetAttachParent()!=PoolParent->Comp.Get()
  ||!PoolMesh||PoolMesh!=W->GeoMesh(530)||LightPools->GetNumMaterials()!=1||!PoolMaterial||PoolMaterial!=W->MatAsset(351)||PoolMaterial->GetBlendMode()!=BLEND_Additive)
 {Reject(TEXT("original court light pools node770/g530/parent767/material351 additive binding"));return {};}
 // Four existing native exterior parts must exist. Room 6 is deliberately a separate untouched set.
 for(const TCHAR* Name:{TEXT("SM_Town_Motel_Shell"),TEXT("SM_Town_Motel_Glass"),TEXT("SM_Town_Motel_Office"),TEXT("SM_Town_Motel_Fixtures")})
 {
  auto* C=MeshAt(W,FindChild(W,Motel,FString(TEXT("town-production:"))+Name));
  if(!C||!C->GetStaticMesh()||C->GetStaticMesh()->GetName()!=Name){Reject(FString(TEXT("native predecessor "))+Name);return {};}
  Retired.Add(C);
 }
 // Two dedicated legacy material leaves were outside the mixed structural trim recipes.
 // court/paint contains the box-car body and obsolete parking stripes; V2 owns the new markings.
 for(const FIntVector& Leaf:{FIntVector(673,458,322),FIntVector(688,473,337)})
 {
  const auto* N=W->Node(Leaf.X);auto* C=MeshAt(W,Leaf.X);
  if(!N||!C||N->Parent!=663||N->Geo!=Leaf.Y||N->Mats.Num()!=1||N->Mats[0]!=Leaf.Z){Reject(TEXT("legacy car paint / pool water predecessor"));return {};}
  Retired.AddUnique(C);
 }
 // PLAY-31-13: these measured Exterior leaves are the still-visible near-road sign.
 // The optional imported prop signs were already retired; keep the authored V2 entrance sign.
 for(const FIntVector& Old:{FIntVector(26,19,25),FIntVector(27,20,25),FIntVector(28,21,25),FIntVector(1252,883,1240)})
 {
  const auto* N=W->Node(Old.X);auto* C=MeshAt(W,Old.X);
  if(!N||!C||N->Parent!=Old.Z||N->Geo!=Old.Y||N->Mats.Num()!=1||N->Mats[0]!=(Old.X==26?19:Old.X==27?20:Old.X==28?21:581))
  {Reject(TEXT("near-road sign predecessor identity"));return {};}
  Retired.AddUnique(C);RetiredRoots.AddUnique(Old.X);
 }
 struct FSignGlow {int32 Node,Point;FVector Position;float Size;};
 const FSignGlow SignGlows[]={
  {36,23,{-32.9,3.7014316154,680.2},12},{36,24,{-31.5,1.9014316154,682},5},
  {1125,53,{-8.9,3.7014316154,380.2},12},{1125,54,{-7.5,1.9014316154,382},5},
  {1312,165,{-8.9,3.7014316154,380.2},12},{1312,166,{-7.5,1.9014316154,382},5}};
 for(const auto& G:SignGlows)
 {
  const auto* P=W->Glow(G.Node);
  if(!P||!P->Pos.IsValidIndex(G.Point)||!P->Size.IsValidIndex(G.Point)||!P->Pos[G.Point].Equals(G.Position,.002)||!FMath::IsNearlyEqual(P->Size[G.Point],G.Size,.001f))
  {Reject(FString::Printf(TEXT("legacy sign glow node%d point%d"),G.Node,G.Point));return {};}
 }
 struct FSignPool {const TCHAR* Key;int32 Slot;FVector Position;};
 const FSignPool SignPools[]={
  {TEXT("site"),10,{-31.5,3.9014316154,682}},{TEXT("site"),11,{-31.5,1.9014316154,682}},
  {TEXT("court"),8,{-33.4,2.5014316154,680}},{TEXT("court"),9,{-32.5,1.7014316154,680}}};
 for(const auto& P:SignPools)
 {
  const int32 Set=W->FloodSet(P.Key);const FLinearColor At=W->FloodPos(Set,P.Slot);
  if(Set<0||!FVector(At.R,At.G,At.B).Equals(P.Position,.002)){Reject(TEXT("legacy sign flood predecessor"));return {};}
 }
 for(const auto& Pair:(*PartsJson)->Values)
 {
  const auto R=Pair.Value->AsObject();if(!R){Reject(TEXT("part object"));return {};}
  FString Asset,Parent;const FValues *At=nullptr,*Lods=nullptr,*Bounds=nullptr;
  if(!R->TryGetStringField(TEXT("asset"),Asset)||!Asset.StartsWith(TEXT("/Game/MotelV2/"))||!R->TryGetStringField(TEXT("parent_handle"),Parent)||(Parent!=TEXT("world.motel.group")&&!(FString(Pair.Key.ToView()).StartsWith(TEXT("SM_Sierra_Room6Lining"))&&Parent==TEXT("world.room6.group")))||!R->TryGetArrayField(TEXT("site_world_three_m"),At)||!VectorValid(*At,3)||!R->TryGetArrayField(TEXT("lod_triangles"),Lods)||Lods->IsEmpty()||!R->TryGetArrayField(TEXT("bounds_local_m"),Bounds)||Bounds->Num()!=2||!VectorValid((*Bounds)[0]->AsArray(),3)||!VectorValid((*Bounds)[1]->AsArray(),3))
  {Reject(FString(Pair.Key.ToView())+TEXT(" metadata"));return {};}
  const FVector Expected=Parent==TEXT("world.room6.group")?FVector(0,0,-8000):FVector(-45.9,-2.0985683853163195,674.9);
  if(!Vec(*At).Equals(Expected,.001)){Reject(Asset+TEXT(" site anchor"));return {};}
  auto* M=LoadObject<UStaticMesh>(nullptr,*Asset);const int32 P=W->Handle(Parent);
  if(!M||!W->Node(P)||!M->GetRenderData()||M->GetNumLODs()!=Lods->Num()){Reject(Asset+TEXT(" asset/LOD count"));return {};}
  for(int32 L=0;L<Lods->Num();++L)if(M->GetNumTriangles(L)!=int32((*Lods)[L]->AsNumber())||M->GetNumTriangles(L)<=0){Reject(Asset+TEXT(" triangles"));return {};}
  const FVector Lo=Vec((*Bounds)[0]->AsArray()),Hi=Vec((*Bounds)[1]->AsArray());
  const FVector Origin((Lo.X+Hi.X)*50,-(Lo.Y+Hi.Y)*50,(Lo.Z+Hi.Z)*50);
  if(!M->GetBounds().Origin.Equals(Origin,.5)||!M->GetBounds().BoxExtent.Equals((Hi-Lo)*50,.5)){Reject(Asset+TEXT(" metric pivot"));return {};}
  for(const auto& Slot:M->GetStaticMaterials())if(!Slot.MaterialInterface){Reject(Asset+TEXT(" missing material"));return {};}
  NewParts.Add({FString(Pair.Key.ToView()),M,P,Vec(*At)});
 }
 int32 PhotoSignParts=0;for(const auto& P:NewParts)if(P.Name==TEXT("SM_Sierra_GlowSign"))++PhotoSignParts;
 if(PhotoSignParts!=1){Reject(TEXT("single authored sign face for existing photo subject"));return {};}
 const FValues* Rows=nullptr;
 if(J->TryGetArrayField(TEXT("patches"),Rows))for(const auto& V:*Rows)
 {
  const auto R=V->AsObject();const FValues *Counts=nullptr,*Slots=nullptr;double Node,Geo,Parent,Result;bool Hidden=false;FString Asset;
  if(!R||!R->TryGetNumberField(TEXT("node"),Node)||!R->TryGetNumberField(TEXT("geo"),Geo)||!R->TryGetNumberField(TEXT("parent"),Parent)||!R->TryGetNumberField(TEXT("result_tris"),Result)||!R->TryGetArrayField(TEXT("accepted_previous_tris"),Counts)||!R->TryGetBoolField(TEXT("hidden"),Hidden)) {Reject(TEXT("patch metadata"));return {};}
  auto* C=MeshAt(W,int32(Node));const auto* N=W->Node(int32(Node));bool Accepted=false;
  if(C)for(const auto& Count:*Counts)Accepted|=Tris(C->GetStaticMesh())==int32(Count->AsNumber());
  if(!C||!N||N->Geo!=int32(Geo)||N->Parent!=int32(Parent)||!Accepted){Reject(FString::Printf(TEXT("patch predecessor node%d g%d"),int32(Node),int32(Geo)));return {};}
  FPatch Patch{C,nullptr,{},Hidden};
  if(!Hidden)
  {
   if(!R->TryGetStringField(TEXT("asset"),Asset)||!Asset.StartsWith(TEXT("/Game/MotelV2/"))||!R->TryGetArrayField(TEXT("original_material_indices"),Slots)){Reject(TEXT("patch asset metadata"));return {};}
   Patch.Mesh=LoadObject<UStaticMesh>(nullptr,*Asset);
   if(!Patch.Mesh||Tris(Patch.Mesh)!=int32(Result)||Slots->Num()!=Patch.Mesh->GetStaticMaterials().Num()){Reject(Asset+TEXT(" patch count"));return {};}
   for(const auto& Slot:*Slots){const int32 S=int32(Slot->AsNumber());if(S<0||S>=C->GetNumMaterials()){Reject(Asset+TEXT(" patch material"));return {};}Patch.Slots.Add(S);}
  }
  Patches.Add(Patch);
 }
 if(J->TryGetArrayField(TEXT("retire_nodes"),Rows))for(const auto& V:*Rows)
 {
  const auto R=V->AsObject();double I,G,P;if(!R||!R->TryGetNumberField(TEXT("node"),I)||!R->TryGetNumberField(TEXT("geo"),G)||!R->TryGetNumberField(TEXT("parent"),P)){Reject(TEXT("retire metadata"));return {};}
  auto* C=MeshAt(W,int32(I));const auto* N=W->Node(int32(I));
  if(!C||N->Geo!=int32(G)||N->Parent!=int32(P)||Protected.Contains(int32(I))){Reject(TEXT("retire predecessor"));return {};}Retired.AddUnique(C);
 }
 if(J->TryGetArrayField(TEXT("retire_named_nodes"),Rows))for(const auto& V:*Rows)
 {
  const auto R=V->AsObject();double I,P;FString Name;
  if(!R||!R->TryGetNumberField(TEXT("node"),I)||!R->TryGetNumberField(TEXT("parent"),P)||!R->TryGetStringField(TEXT("name"),Name)) {Reject(TEXT("named retirement metadata"));return {};}
  const auto* N=W->Node(int32(I));
  // Only the measured active reception lamp is superseded. Keep its asset and credit.
  if(int32(I)!=737||int32(P)!=689||Name!=TEXT("lic:lamp_marble")||!N||N->Parent!=int32(P)||N->Name!=Name||Protected.Contains(int32(I))) {Reject(TEXT("named retirement predecessor"));return {};}
  RetiredRoots.Add(int32(I));TArray<int32> Pending=N->Children;int32 Meshes=0;
  while(!Pending.IsEmpty()) {const int32 K=Pending.Pop(EAllowShrinking::No);const auto* Child=W->Node(K);if(!Child){Reject(TEXT("named retirement child"));return {};}Pending.Append(Child->Children);if(auto* C=MeshAt(W,K)){Retired.AddUnique(C);++Meshes;}}
  if(Meshes!=2){Reject(TEXT("reception lamp must contain exactly two original leaves"));return {};}
 }
 if(J->TryGetArrayField(TEXT("move_interaction_nodes"),Rows))for(const auto& V:*Rows)
 {
  const auto R=V->AsObject();double I,G,P;FString Handle;const FValues *Expected=nullptr,*Target=nullptr,*Scale=nullptr;
  if(!R||!R->TryGetNumberField(TEXT("node"),I)||!R->TryGetNumberField(TEXT("geo"),G)||!R->TryGetNumberField(TEXT("parent"),P)||!R->TryGetStringField(TEXT("handle"),Handle)||!R->TryGetArrayField(TEXT("expected_world_three_m"),Expected)||!VectorValid(*Expected,3)||!R->TryGetArrayField(TEXT("world_three_m"),Target)||!VectorValid(*Target,3)||!R->TryGetArrayField(TEXT("scale"),Scale)||!VectorValid(*Scale,3)) {Reject(TEXT("interaction relocation metadata"));return {};}
  const auto* N=W->Node(int32(I));const FVector Size=Vec(*Scale);
  if(Handle!=TEXT("world.motel.proxies.iceMachine")||W->Handle(Handle)!=int32(I)||!N||N->Geo!=int32(G)||N->Parent!=int32(P)||!W->WorldThree(int32(I)).Equals(Vec(*Expected),.01)||!N->S.Equals(FVector::OneVector,.0001)||Size.GetMin()<=0||Protected.Contains(int32(I))) {Reject(TEXT("interaction relocation predecessor"));return {};}
  Moves.Add({int32(I),Vec(*Target),Size});
 }
 for(const TCHAR* Prop:{TEXT("motelBlade"),TEXT("motelNeon")})
 {
  const int32 PropNode=FindChild(W,Motel,FString(TEXT("prop:"))+Prop);
  if(FParse::Param(FCommandLine::Get(),TEXT("S47MotelSignReview")))UE_LOG(LogS47MotelV2,Display,TEXT("S47 sign predecessor %s node=%d component=%s"),Prop,PropNode,*GetPathNameSafe(MeshAt(W,PropNode)));
  if(auto* C=MeshAt(W,PropNode))Retired.AddUnique(C);
  for(const auto& R:W->CollidersMutable(TEXT("saro")))if(R.Id==FString(TEXT("prop:"))+Prop)Disable.Add(R);
 }
 auto ReadRects=[&](const TCHAR* Field,TArray<FS47Rect>& Out){const FValues* A=nullptr;if(J->TryGetArrayField(Field,A))for(const auto& V:*A){const auto& Q=V->AsArray();if(!ValidRect(Q))return false;Out.Add(ParseMotelRect(Q));}return true;};
 if(!ReadRects(TEXT("disable_colliders"),Disable)||!ReadRects(TEXT("add_colliders"),Add)||!ReadRects(TEXT("add_zones"),Zones)){Reject(TEXT("collision rectangles"));return {};}
 if(J->TryGetArrayField(TEXT("floors"),Rows))for(const auto& V:*Rows)
 {
  const auto R=V->AsObject();const FValues* A=nullptr;double Y;
  if(!R||!R->TryGetArrayField(TEXT("rect"),A)||!ValidRect(*A)||!R->TryGetNumberField(TEXT("y"),Y)||!FMath::IsFinite(Y)){Reject(TEXT("floor metadata"));return {};}
  const auto Q=ParseMotelRect(*A);NewFloors.Add({Q.MinX,Q.MaxX,Q.MinZ,Q.MaxZ,Y});
 }
 for(const auto& R:Disable)
 {
  bool Found=false;for(const auto& C:W->CollidersMutable(TEXT("saro")))Found|=Same(C,R);
  if(!Found){Reject(FString::Printf(TEXT("missing collider predecessor %.2f %.2f %.2f %.2f"),R.MinX,R.MaxX,R.MinZ,R.MaxZ));return {};}
 }
 // The real highway starts east of the court. A presentation-scene pool must never overlap it.
 for(const auto& R:Add)if(R.MaxX>-30.1){Reject(TEXT("new collider crosses highway shoulder"));return {};}
 const TSharedPtr<FJsonObject>* CarJson=nullptr;
 if(!J->TryGetObjectField(TEXT("car_positions"),CarJson)){Reject(TEXT("three original car placements missing"));return {};}
 for(const TCHAR* Id:{TEXT("motelCar1"),TEXT("motelCar2"),TEXT("motelCar3")})
 {
  const int32 I=FindChild(W,Motel,FString(TEXT("prop:"))+Id);const FValues* A=nullptr;
  if(!MeshAt(W,I)||W->Node(I)->Parent!=Motel||!(*CarJson)->TryGetArrayField(Id,A)||!VectorValid(*A,3)){Reject(FString(TEXT("original car "))+Id);return {};}
  Cars.Add({I,Vec(*A),Id});
 }
 if(Retired.Contains(LightPools)||Patches.ContainsByPredicate([LightPools](const FPatch& P){return P.Comp==LightPools;}))
 {Reject(TEXT("original court light pools must remain untrimmed and unretired"));return {};}
 // All validation ends before the first mutation. A missing cooked asset leaves the full predecessor visible.
 auto F=MakeShared<FS47MotelV2>();F->Web=W;F->ProtectedPositions=Protected;F->ExpectedPartCount=NewParts.Num()+1;
 F->CourtLightPools=LightPools;F->CourtLightPoolMesh=PoolMesh;F->CourtLightPoolMaterial=PoolMaterial;
 F->CourtLightPoolRelativeTransform=LightPools->GetRelativeTransform();LightPools->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 F->RetiredNamedRoots=RetiredRoots;F->MovedInteractions=Moves;F->PayphoneNode=FindChild(W,Motel,TEXT("prop:motelPhone"));
 for(const auto& Pair:Protected)F->ProtectedComponents.Add(Pair.Key,W->Node(Pair.Key)->Comp);
 for(const auto& G:SignGlows)F->RetiredSignGlows.Add(FIntPoint(G.Node,G.Point));
 for(const auto& P:SignPools){const int32 Set=W->FloodSet(P.Key);F->RetiredSignPools.Add(FIntPoint(Set,P.Slot));W->SuppressFloodLight(Set,P.Slot);}
 for(const FPart& P:NewParts)
 {
  auto* C=NewObject<UStaticMeshComponent>(W);C->SetupAttachment(W->Node(P.Parent)->Comp.Get());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(P.Mesh);
  const bool Glass=P.Name.Contains(TEXT("Glass"))||P.Name.Contains(TEXT("Water"));C->SetCollisionEnabled(Glass?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
  C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,Glass?ECR_Ignore:ECR_Block);C->SetCastShadow(!Glass);C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(P.At));C->SetWorldRotation(FRotator::ZeroRotator);W->AdoptNode(C,P.Parent,TEXT("motel-v2:")+P.Name);F->Parts.Add(C);
  if(P.Name==TEXT("SM_Sierra_GlowSign"))PhotoSignComponent=C;
  const bool Office=P.Name==TEXT("SM_Sierra_GlowOffice"),Exterior=P.Name==TEXT("SM_Sierra_GlowExterior"),Room06=P.Name==TEXT("SM_Sierra_GlowRoom06"),Sign=P.Name==TEXT("SM_Sierra_GlowSign");
  const int32 Slot=Room06?6:Office?0:Sign?8:INDEX_NONE,DaySlot=Room06?6:Sign?8:2;
  if(Office||Exterior||Room06||Sign)for(int32 K=0;K<C->GetNumMaterials();++K)
  {
   bool Spatial=false;
   // This exact material is mixed: localX>200cm is the exterior sign, not the ceiling.
   if(Office&&K==0&&C->GetMaterial(K)&&C->GetMaterial(K)->GetName()==TEXT("M_MotelV2_GlowOffice"))
   {
    auto* DayMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/MotelV2/Materials/M_MotelV2_GlowOfficeDaylight.M_MotelV2_GlowOfficeDaylight"));float Mask=0;FLinearColor Base;
    if(DayMaterial&&DayMaterial->GetScalarParameterValue(FMaterialParameterInfo(TEXT("ExteriorDaylightMask")),Mask)&&DayMaterial->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")),Base))
    {C->SetMaterial(K,DayMaterial);Spatial=true;}
    else UE_LOG(LogS47MotelV2,Warning,TEXT("S47 LIGHT01: verified mixed Office daylight material unavailable; original ceiling/sign material retained"));
   }
   if(auto* Mid=C->CreateDynamicMaterialInstance(K))F->Glows.Add({Mid,Mid->K2_GetVectorParameterValue(TEXT("EmissiveFactor")),Slot,Room06?4.f:Office?6.f:Sign?9.f:1.f,DaySlot,Spatial});
  }
  if(Sign&&!FParse::Param(FCommandLine::Get(),TEXT("S47MotelNeonSpillOff")))
  {
   // Actual source has SIERRA and MOTOR COURT on the +X face only:
   // Blender X4.645..4.691, Y4.215..7.205, Z3.582..4.876m.
   // Native import keeps X/Z and reverses Y. Illuminate back toward -X;
   // never invent a rear neon face or move the existing text/photo geometry.
   const FBox B=P.Mesh->GetBoundingBox();const FVector Size=B.GetSize(),Centre=B.GetCenter();F->NeonSign=C;
   FLinearColor Tint(1.f,.65f,.35f);FLinearColor Emission;
   if(C->GetMaterial(0)&&C->GetMaterial(0)->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")),Emission))
   {const float Peak=FMath::Max3(Emission.R,Emission.G,Emission.B);if(Peak>.001f){Tint=Emission/Peak;Tint.A=1.f;}}
   for(int32 Row=0;Row<2;++Row)
   {
    auto* L=NewObject<URectLightComponent>(W,Row==0?TEXT("S47MotelNeonLower"):TEXT("S47MotelNeonUpper"));
    L->ComponentTags.AddUnique(TEXT("S47Light.motel.neon"));
    L->SetupAttachment(C);L->SetMobility(EComponentMobility::Movable);L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0);
    L->SetLightColor(Tint);L->SetSourceWidth(Size.Y*(Row==0?.94f:.82f));L->SetSourceHeight(Size.Z*.20f);
    L->SetAttenuationRadius(180.f);L->SetCastShadows(true);L->SetCastVolumetricShadow(false);L->SetVolumetricScatteringIntensity(0.f);L->SetSpecularScale(0.f);
    L->SetVisibility(false);L->RegisterComponent();
    L->SetRelativeLocation(FVector(B.Max.X+25.,Centre.Y,B.Min.Z+Size.Z*(Row==0?.18:.73)));
    L->SetRelativeRotation(FRotator(0,180,0));F->NeonSpill.Add(L);
   }
   // NEON-20261119: the halo over the lettered +X face, as wide and tall as the sign and a little more
   {
    const FTransform& X=C->GetComponentTransform();const FVector S3=Size*X.GetScale3D().GetAbs();
    S47Neon::FSign& H=F->NeonHalo;H.Name=TEXT("motel");H.Normal=X.TransformVectorNoScale(FVector(1,0,0)).GetSafeNormal();
    H.Centre=X.TransformPosition(FVector(B.Max.X,Centre.Y,Centre.Z))+H.Normal*5.;H.Size=FVector2D(S3.Y+150.,S3.Z+120.);
    H.Colour=Tint;H.HaloShare=1.5;H.SpillLumens=0;H.bTwoSided=false;H.bBillboard=false;H.Make(W);
   }
  }
 }
 // Playtest: natural oiled timber over the seven static painted leaves. Hardware and frames stay.
 // PLAY-31-01: the live Room6 leaf gets the same timber, raised panels and peephole, attached to the leaf so they swing with it
 // (it used to keep only a flat brown tint, a darker, plainer door that gave the story door away). Its number plate, the
 // lit window and the Look text tell the door now; it keeps its movement, proxy and interaction.
 // (the leaf's own brown tint first: SetColor reaches every mesh under the leaf, and would tint the metal added below)
 W->Obj(TEXT("world.motel.objs.room6DoorLeaf")).SetColor(S47Three::Hex(0x61432b));
 const int32 Leaf6=W->Handle(TEXT("world.motel.objs.room6DoorLeaf"));
 USceneComponent* Leaf6Comp=W->Node(Leaf6)?W->Node(Leaf6)->Comp.Get():nullptr;
 double Leaf6Shift=0;
 if(Leaf6Comp&&!Leaf6Comp->GetRelativeRotation().IsNearlyZero(.01)){UE_LOG(LogS47MotelV2,Warning,TEXT("S47: room 6 leaf is not shut at build; it keeps its tint only (PLAY-31-01)"));Leaf6Comp=nullptr;}
 if(Leaf6Comp)
 {
  // The finish sits just in front of the leaf's own face (its brass hardware left out), never behind it.
  FBox Face(ForceInit);
  for(const int32 LeafChild:W->Node(Leaf6)->Children){const auto* LeafNode=W->Node(LeafChild);if(auto* LeafMesh=MeshAt(W,LeafChild);LeafMesh&&LeafNode&&!(LeafNode->Mats.Num()&&LeafNode->Mats[0]==332))Face+=LeafMesh->Bounds.GetBox();}
  if(Face.IsValid){const FVector FaceLo=S47Three::ToThree(Face.Min),FaceHi=S47Three::ToThree(Face.Max);Leaf6Shift=FMath::Max(0.,FMath::Max(FaceLo.X,FaceHi.X)+.002-(-45.9+2.316));}
  UE_LOG(LogS47MotelV2,Display,TEXT("S47: room 6 leaf gets the timber finish of the other seven doors, %.3f m out (PLAY-31-01)"),Leaf6Shift);
 }
 if(auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")))
 if(auto* Wood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TownBuildings/Materials/M_Town_DarkWood.M_Town_DarkWood")))
 for(int32 Room=1;Room<=8;++Room)
 {
  const bool bLive=Room==6;
  if(bLive&&!Leaf6Comp)continue;
  USceneComponent* Holder=bLive?Leaf6Comp:W->Node(Motel)->Comp.Get();const int32 HolderNode=bLive?Leaf6:Motel;
  const double DoorY=-.1-5.*Room,Out=bLive?Leaf6Shift:0.;
  auto Panel=[&](double X,double Y,double Z,double Width,double Height)
  {
   auto* C=NewObject<UStaticMeshComponent>(W);C->SetupAttachment(Holder);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Cube);C->SetMaterial(0,Wood);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(true);C->RegisterComponent();
   C->SetWorldLocation(S47Three::ToUE(FVector(-45.9,-2.0985683853163195,674.9)+FVector(X+Out,Z,-Y)));C->SetWorldScale3D(FVector(.012,Width,Height));W->AdoptNode(C,HolderNode,FString::Printf(TEXT("motel-v2:timber-door-%d"),Room));F->Parts.Add(C);++F->ExpectedPartCount;
  };
  Panel(2.322,DoorY,1.035,.94,2.05);
  for(double DY:{-.215,.215})for(double Z:{.40,1.02,1.66})Panel(2.331,DoorY+DY,Z,.35,.48);
  // The thin finish covers the old inset peephole: retain its original position in front of timber.
  if(auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
  if(auto* Metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TownBuildings/Materials/M_Town_Metal.M_Town_Metal")))
  {
   auto* C=NewObject<UStaticMeshComponent>(W);C->SetupAttachment(Holder);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Cylinder);C->SetMaterial(0,Metal);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();
   C->SetWorldLocation(S47Three::ToUE(FVector(-45.9,-2.0985683853163195,674.9)+FVector(2.345+Out,1.62,-DoorY)));C->SetWorldRotation(FRotator(90,0,0));C->SetWorldScale3D(FVector(.024,.024,.014));W->AdoptNode(C,HolderNode,FString::Printf(TEXT("motel-v2:timber-door-peephole-%d"),Room));F->Parts.Add(C);++F->ExpectedPartCount;
   // The seven static leaves have the model's round knob and three hinges; the live leaf (the model has no room-6 leaf) gets
   // the same in the same metal, its knob on its latch side (north: it hinges on its south edge) instead of the export's brass.
   if(bLive)if(auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")))
   {
    auto Metal3=[&](UStaticMesh* Shape,double X,double Y,double Z,const FVector& Scale,const FRotator& Turn,const TCHAR* What)
    {
     auto* K=NewObject<UStaticMeshComponent>(W);K->SetupAttachment(Holder);K->SetMobility(EComponentMobility::Movable);K->SetStaticMesh(Shape);K->SetMaterial(0,Metal);K->SetCollisionEnabled(ECollisionEnabled::NoCollision);K->RegisterComponent();
     K->SetWorldLocation(S47Three::ToUE(FVector(-45.9,-2.0985683853163195,674.9)+FVector(X+Out,Z,-Y)));K->SetWorldRotation(Turn);K->SetWorldScale3D(Scale);W->AdoptNode(K,HolderNode,FString::Printf(TEXT("motel-v2:timber-door-%s-%d"),What,Room));F->Parts.Add(K);++F->ExpectedPartCount;
    };
    Metal3(Cylinder,2.334,DoorY+.36,.98,FVector(.065,.065,.012),FRotator(90,0,0),TEXT("rose"));
    Metal3(Sphere,2.37,DoorY+.36,.98,FVector(.055,.055,.055),FRotator::ZeroRotator,TEXT("knob"));
    for(double Z:{.30,1.05,1.80})Metal3(Cube,2.331,DoorY-.452,Z,FVector(.012,.035,.10),FRotator::ZeroRotator,TEXT("hinge"));
    for(const int32 LeafChild:W->Node(Leaf6)->Children){const auto* LeafNode=W->Node(LeafChild);if(auto* Brass=MeshAt(W,LeafChild);Brass&&LeafNode&&LeafNode->Mats.Num()&&LeafNode->Mats[0]==332)Retire(Brass);}
   }
  }
 }
 W->Obj(TEXT("world.room6.objs.door")).SetColor(S47Three::Hex(0x61432b));
 // PLAY-31-01: the desert scatter outside the motel (saroCorridor's boulders, export instances) does not know the building; one
 // boulder (node 962, instance 5, at x -44.1 z 672.8) lay on the office floor by the door. Any scatter instance under the motel's
 // roof (x -52.65..-40.69, z 671.5..720.5, the room row and the office) is shrunk to nothing where it stands; instance indices stay.
 {
  int32 Shrunk=0;
  for(int32 I=0;I<W->PartCount();++I)
  {
   const auto* N=W->Node(I);auto* Ism=N&&N->bInstanced&&N->Root!=Motel?Cast<UInstancedStaticMeshComponent>(N->Comp.Get()):nullptr;
   if(!Ism)continue;
   for(int32 K=0;K<Ism->GetInstanceCount();++K)
   {
    FTransform T;if(!Ism->GetInstanceTransform(K,T,true))continue;
    const FVector P=S47Three::ToThree(T.GetLocation());
    if(P.X<-52.65||P.X>-40.69||P.Z<671.5||P.Z>720.5||P.Y>W->WorldThree(Motel).Y+3.5)continue;
    T.SetScale3D(FVector(1e-4));Ism->UpdateInstanceTransform(K,T,true,true,true);++Shrunk;
    UE_LOG(LogS47MotelV2,Display,TEXT("S47: motel: scatter node%d instance %d at x %.2f z %.2f was under the motel's roof; shrunk (PLAY-31-01)"),I,K,P.X,P.Z);
   }
  }
  if(!Shrunk)UE_LOG(LogS47MotelV2,Display,TEXT("S47: motel: no scatter instance under the motel's roof (PLAY-31-01)"));
 }
 // Copy only the dedicated pane, sharing the original dynamic material so gameplay still switches it.
 {
  auto* C=NewObject<UStaticMeshComponent>(W);C->SetupAttachment(W->Node(663)->Comp.Get());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(RoomWindow->GetStaticMesh());
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();C->SetWorldTransform(RoomWindow->GetComponentTransform());
  C->SetMaterial(0,W->SharedMid(335));W->AdoptNode(C,663,TEXT("motel-v2:live-room6-window"));F->Parts.Add(C);
 }
 for(const FPatch& P:Patches)
 {
  if(P.Hidden){Retired.AddUnique(P.Comp);continue;}
  TArray<UMaterialInterface*> Mats;for(auto* M:P.Comp->GetMaterials())Mats.Add(M);P.Comp->SetStaticMesh(P.Mesh);
  for(int32 S=0;S<P.Slots.Num();++S)P.Comp->SetMaterial(S,Mats[P.Slots[S]]);
 }
 // MOTEL-FACADE-20261109: the office keeps V2's front. The export's wear layer for the court (node 769, g529, dressMotel.ts; since the
 // patches above it draws /Game/MotelV2/Trim/g529) has the old office front, a plate at x -43.488, 1.2 cm proud of V2's own wall
 // (-43.50, SM_Sierra_Office); under the sill V2's wall lies deeper (-43.60..-43.75), so there the plate stood in front of it and the
 // window read as a box standing out. Its 52 triangles are cut out of a runtime copy of the layer (CutOut, as S47StreetLamps' Cut()),
 // with collision cooked from what is left, so neither the eye nor a trace meets them; the rest of the layer stays where it is. That
 // needs the trim's CPU data (Tools/streetlamps/prepare_motel_cpu.py, run once in the editor; the asset is in Git). Without it, or if
 // the 52 are not all found, the whole layer goes 3 cm back instead (the plate then 1.8 cm inside V2's wall, but not under the sill),
 // and the log says why.
 // s47.motel.SingleFacade 0 = the export's old office plates left in front of V2's wall (read when the motel is built)
 static TAutoConsoleVariable<int32> CVarSingleFacade(TEXT("s47.motel.SingleFacade"),1,TEXT("MOTEL-FACADE-20261109: 1 (default) cuts the export's old office plates out so V2's office front is the only one; 0 = the old double front."));
 if(const auto* Wear=W->Node(769);CVarSingleFacade.GetValueOnGameThread()!=0&&Wear&&Wear->Geo==529&&Wear->Parent==767)
 {
  UStaticMeshComponent* WearMesh=MeshAt(W,769);UStaticMesh* Drawn=WearMesh?WearMesh->GetStaticMesh():nullptr;
  int32 Found=0;
  UStaticMesh* Without=Drawn&&Drawn->bAllowCPUAccess?CutOut(W,Drawn,OfficeFront,Found):nullptr;
  if(Without&&Found==OfficeFrontTriangles)
  {
   Without->InitResources();
   const bool bOwnBody=CookOwnCollision(Without);
   if(!bOwnBody)Without->SetBodySetup(Drawn->GetBodySetup());
   WearMesh->SetStaticMesh(Without);
   UE_LOG(LogS47MotelV2,Display,TEXT("S47: motel office front: %d old triangles cut out of the court's wear layer (node769 %s, %d left); %s; V2's office wall is the front (MOTEL-FACADE-20261109)"),
    Found,*GetPathNameSafe(Drawn),Without->GetNumTriangles(0),bOwnBody?TEXT("its collision cooked from what is left"):TEXT("WARNING: no collision could be cooked, the old body is kept and a trace still meets the old plate"));
  }
  else
  {
   if(!Drawn||!Drawn->bAllowCPUAccess)
   {UE_LOG(LogS47MotelV2,Warning,TEXT("S47: motel office front: %s has no CPU data (run Tools/streetlamps/prepare_motel_cpu.py in the editor); the old plate is not cut, the layer is set back 3 cm instead (MOTEL-FACADE-20261109)"),*GetPathNameSafe(Drawn));}
   else
   {UE_LOG(LogS47MotelV2,Warning,TEXT("S47: motel office front: %d of the %d old triangles found in %s (%s); not cut, the layer is set back 3 cm instead (MOTEL-FACADE-20261109)"),Found,OfficeFrontTriangles,*GetPathNameSafe(Drawn),Without?TEXT("a different count"):TEXT("no readable render data"));}
   const USceneComponent* Parent=Wear->Comp.IsValid()?Wear->Comp->GetAttachParent():nullptr;
   if(Parent&&Parent->GetComponentQuat().Equals(FQuat::Identity,1e-4)&&Wear->Q.Equals(FQuat::Identity,1e-4))
   {
    const double Before=W->WorldThree(769).X;W->SetPosition(769,Wear->P+FVector(-.03,0,0));
    UE_LOG(LogS47MotelV2,Display,TEXT("S47: motel office front: the court's wear layer (node769 g529) set back from x %.3f to %.3f (MOTEL-FACADE-20261109, the reserve)"),Before,W->WorldThree(769).X);
   }
   else UE_LOG(LogS47MotelV2,Warning,TEXT("S47: motel office front: the court's wear layer is turned; left where it is (MOTEL-FACADE-20261109)"));
  }
 }
 for(auto* C:Retired){Retire(C);F->Retired.Add(C);}
 for(const int32 I:RetiredRoots)W->SetVisible(I,false);
 for(const auto& Move:Moves){const auto* N=W->Node(Move.Node);W->SetPosition(Move.Node,Move.Position-W->WorldThree(N->Parent));W->SetScale(Move.Node,Move.Scale);}
 auto& Colliders=W->CollidersMutable(TEXT("saro"));
 for(int32 I=0;I<Colliders.Num();++I)for(const auto& R:Disable)if(Same(Colliders[I],R))
 {
  // SARO driving copies rectangle coordinates even when bEnabled=false. Preserve indices but remove both collisions.
  const FString StableId=FString::Printf(TEXT("motel-v2:retired-collider:%d"),I);
  Colliders[I].Id=StableId;Colliders[I].bEnabled=false;Colliders[I].MinX=Colliders[I].MinZ=1.e9;Colliders[I].MaxX=Colliders[I].MaxZ=1.e9+.01;
  F->DisabledColliderIds.AddUnique(StableId);break;
 }
 for(const FCar& Car:Cars)
 {
  const FVector Old=W->WorldThree(Car.Node),Delta=Car.Target-Old;const auto* N=W->Node(Car.Node);W->SetPosition(Car.Node,N->P+Delta);
  for(auto& R:Colliders)if(R.Id==TEXT("prop:")+Car.Id){const FS47Rect Before=R;R.MinX+=Delta.X;R.MaxX+=Delta.X;R.MinZ+=Delta.Z;R.MaxZ+=Delta.Z;CarRects.Add({Before,R});}
  ++F->CarCount;
 }
 for(auto R:Add){R.Id=FString::Printf(TEXT("motel-v2:%d"),F->AddedColliders++);Colliders.Add(R);}
 for(auto R:Zones){R.Id=TEXT("motel-v2:walk");W->ZonesMutable(TEXT("saro")).Add(R);}
 // Drive metadata can replace the initial collider copy; compose the same exact changes into that list.
 const auto D=W->DriveData();const TSharedPtr<FJsonObject> *Legs=nullptr,*Saro=nullptr;const FValues* Obstacles=nullptr;
 if(D&&D->TryGetObjectField(TEXT("legs"),Legs)&&(*Legs)->TryGetObjectField(TEXT("saro"),Saro)&&(*Saro)->TryGetArrayField(TEXT("obstacles"),Obstacles))
 {
  FValues Out;for(const auto& V:*Obstacles)
  {
   const auto& A=V->AsArray();bool Remove=false,Moved=false;
   if(ValidRect(A))
   {
    const FS47Rect Old=ParseMotelRect(A);for(const auto& R:Disable)Remove|=Same(Old,R);
    if(!Remove)for(const auto& Pair:CarRects)if(Same(Old,Pair.Key)){Out.Add(MakeShared<FJsonValueArray>(RectValues(Pair.Value)));Moved=true;break;}
   }
   if(!Remove&&!Moved)Out.Add(V);
  }
  for(const auto& R:Add)Out.Add(MakeShared<FJsonValueArray>(RectValues(R)));(*Saro)->SetArrayField(TEXT("obstacles"),Out);
 }
 Floors=MoveTemp(NewFloors);F->PatchCount=Patches.Num();F->bInitialAnchorsPreserved=true;
 for(const auto& Pair:Protected)F->bInitialAnchorsPreserved&=W->WorldThree(Pair.Key).Equals(Pair.Value,.0001);
 F->Update();TArray<FString> Checks;const bool Pass=F->Audit(Checks);
 for(const auto& Line:Checks)UE_LOG(LogS47MotelV2,Display,TEXT("S47: %s"),*Line);
 UE_LOG(LogS47MotelV2,Display,TEXT("S47: motel V2 installed; audit=%s; existing KELVORA, story anchors and three original cars retained"),Pass?TEXT("PASS"):TEXT("FAIL"));
 return F;
}
void FS47MotelV2::Update()
{
 for(const auto& P:Retired)if(auto* C=P.Get())Retire(C);
 AS47Web* W=Web.Get();if(!W){for(const auto& Weak:NeonSpill)if(auto* L=Weak.Get()){L->SetIntensity(0);L->SetVisibility(false);}return;}const int32 Set=W->FloodSet(TEXT("court"));
 for(const int32 I:RetiredNamedRoots)W->SetVisible(I,false);
 // Retired sign halos are mirrored in SARO, the road and STATION01. Keep only these six points dark.
 for(const auto& P:RetiredSignGlows)if(auto* G=W->Glow(P.X)){G->SetSize(P.Y,0);G->SetColor(P.Y,FLinearColor::Black);}
 // Keep the historical flicker width as the new sign's emission feed, but remove the old coloured light.
 for(const auto& P:RetiredSignPools)if(!W->FloodCol(P.X,P.Y).Equals(FLinearColor::Black))W->SetFloodColor(P.X,P.Y,FLinearColor::Black);
 const double Tube=S47Neon::TubeAt(S47Neon::ETube::Worn,W->GetWorld()?W->GetWorld()->GetTimeSeconds():0.,0x3071);
 for(const auto& G:Glows)if(auto* Mid=G.Mid.Get())
 {
  const float Driver=G.Slot==INDEX_NONE?1.f:FMath::Clamp(W->FloodPos(Set,G.Slot).A/G.Reference,0.f,1.f);
  const float Day=W->ExteriorDaylightMask(Set,G.DaySlot);
  // NEON-20261119: the sign's letters (court8) as neon: the worn tube's shimmer and stutter, the colour through S47Neon::Tone
  const FLinearColor Glow=G.Base*(Driver*(G.Slot==8?2.6f:1.f)*(G.Slot==0?1.f:Day));
  Mid->SetVectorParameterValue(TEXT("EmissiveFactor"),G.Slot==8?S47Neon::Tone(Glow*float(Tube),false):Glow);
  if(G.SpatialDaylight)Mid->SetScalarParameterValue(TEXT("ExteriorDaylightMask"),Day);
 }
 // Exact same court8 power/flicker and daylight feed as the retained letters.
 // Explicit visibility matters: a hidden mesh parent alone does not mute a light.
 const auto* Sign=NeonSign.Get();
 const bool Visible=Sign&&Sign->IsVisible()&&!Sign->bHiddenInGame&&!W->IsHidden();
 const float NeonFeed=Visible?FMath::Clamp(W->FloodPos(Set,8).A/9.f,0.f,1.f)*W->ExteriorDaylightMask(Set,8):0.f;
 for(const auto& Weak:NeonSpill)if(auto* L=Weak.Get())
 {L->SetIntensity(22.f*NeonFeed*float(Tube));L->SetVisibility(NeonFeed>.001f);}
 NeonHalo.Drive(NeonFeed*Tube);
}
bool FS47MotelV2::Audit(TArray<FString>& Lines) const
{
 AS47Web* W=Web.Get();bool Ok=true;
 auto Check=[&](bool Pass,const FString& Detail){if(!Pass){Ok=false;Lines.Add(TEXT("motel V2 audit FAIL ")+Detail);}};
 Check(W!=nullptr,TEXT("world reference expired"));
 Check(ExpectedPartCount>1&&Parts.Num()==ExpectedPartCount,FString::Printf(TEXT("part count actual=%d expected=%d"),Parts.Num(),ExpectedPartCount));
 Check(CarCount==3,FString::Printf(TEXT("original car count=%d/3"),CarCount));
 Check(ProtectedComponents.Num()==8,FString::Printf(TEXT("protected component count=%d/8"),ProtectedComponents.Num()));
 Check(bInitialAnchorsPreserved,TEXT("protected anchors changed during installation"));
 for(int32 I=0;I<Parts.Num();++I)
 {
  auto* C=Parts[I].Get();UStaticMesh* Mesh=C?C->GetStaticMesh():nullptr;const int32 Count=Tris(Mesh);
  Check(C&&Mesh&&Count>0,FString::Printf(TEXT("part[%d] component=%s mesh=%s lod0Tris=%d lods=%d"),I,*GetNameSafe(C),*GetNameSafe(Mesh),Count,Mesh?Mesh->GetNumLODs():-1));
 }
 for(int32 I=0;I<Retired.Num();++I)
 {
  auto* C=Retired[I].Get();
  Check(C&&!C->IsVisible()&&C->bHiddenInGame&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision,
   FString::Printf(TEXT("retired[%d] component=%s mesh=%s visible=%d hidden=%d collision=%d"),I,*GetNameSafe(C),*GetNameSafe(C?C->GetStaticMesh():nullptr),C?C->IsVisible():-1,C?int32(C->bHiddenInGame):-1,C?int32(C->GetCollisionEnabled()):-1));
 }
 if(W)
 {
  {
  const auto* N=W->Node(770);const auto* Parent=W->Node(767);auto* C=CourtLightPools.Get();auto* Material=CourtLightPoolMaterial.Get();
  Check(N&&C&&N->Comp.Get()==C&&N->Geo==530&&N->Parent==767&&!N->bInstanced&&N->Mats.Num()==1&&N->Mats[0]==351
   &&Parent&&Parent->Name==TEXT("dress/court")&&Parent->Comp.IsValid()&&C->GetAttachParent()==Parent->Comp.Get(),TEXT("original court light-pool component identity"));
  Check(C&&CourtLightPoolMesh.IsValid()&&C->GetStaticMesh()==CourtLightPoolMesh.Get()&&C->GetNumMaterials()==1
   &&Material&&C->GetMaterial(0)==Material&&Material->GetBlendMode()==BLEND_Additive
   &&C->GetRelativeTransform().Equals(CourtLightPoolRelativeTransform,.0001),TEXT("original court light-pool mesh, material and transform preserved"));
  Check(C&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("additive court light pools must remain NoCollision"));
  }
  for(const int32 I:RetiredNamedRoots)Check(!W->IsVisible(I),FString::Printf(TEXT("superseded reception lamp root%d remains visible"),I));
  for(const auto& Move:MovedInteractions)
  {
   const auto* N=W->Node(Move.Node);
   Check(N&&W->WorldThree(Move.Node).Equals(Move.Position,.001)&&N->S.Equals(Move.Scale,.0001),FString::Printf(TEXT("relocated interaction node%d no longer matches native front"),Move.Node));
  }
  const auto* Phone=MeshAt(W,PayphoneNode);
  Check(Phone&&Phone->GetStaticMesh()&&Phone->GetStaticMesh()->GetName()==TEXT("payphone_blue"),TEXT("original payphone asset missing"));
  if(Phone)
  {
   // AdoptNode records a prop's position only. Measure the actual rendered transform,
   // whose imported glTF axes use the Three-to-Unreal swap, rather than its identity node Q.
   Check(S47Three::ToThree(Phone->GetComponentLocation()).Equals(FVector(-43.25,-2.0985683853163195,671.32),.01),TEXT("payphone base differs from measured path height"));
   const FVector KeypadFront=Phone->GetComponentQuat().RotateVector(S47Three::DirToUE(FVector(0,0,1)));
   Check(KeypadFront.Equals(S47Three::DirToUE(FVector(0,0,-1)),.001),TEXT("payphone keypad does not face north path"));
  }
  for(const auto& Pair:ProtectedComponents)
  {
   const auto* N=W->Node(Pair.Key);auto* Expected=Pair.Value.Get();auto* Actual=N?N->Comp.Get():nullptr;
   Check(Expected&&Actual==Expected,FString::Printf(TEXT("protected node=%d expected=%s actual=%s expectedValid=%d"),Pair.Key,*GetNameSafe(Expected),*GetNameSafe(Actual),Pair.Value.IsValid()));
  }
  const auto& Cs=W->CollidersMutable(TEXT("saro"));
  for(const FString& Id:DisabledColliderIds)
  {
   // SetDoorOpen removes/appends leaves in this array. A construction-time index is not an identity.
   int32 Matches=0;
   for(int32 I=0;I<Cs.Num();++I)if(Cs[I].Id==Id)
   {
    ++Matches;const auto& C=Cs[I];
    Check(!C.bEnabled&&C.MinX>=1.e9&&C.MinZ>=1.e9,
     FString::Printf(TEXT("retired collider id=%s currentIndex=%d enabled=%d rect=[%.3f,%.3f,%.3f,%.3f]"),*Id,I,C.bEnabled,C.MinX,C.MaxX,C.MinZ,C.MaxZ));
   }
   Check(Matches==1,FString::Printf(TEXT("retired collider id=%s matches=%d expected=1 sharedArraySize=%d"),*Id,Matches,Cs.Num()));
  }
 }
 if(W)
 {
  Check(RetiredSignGlows.Num()==6&&RetiredSignPools.Num()==4,TEXT("legacy sign light retirement count"));
  for(const auto& P:RetiredSignGlows)
  {
   const auto* G=W->Glow(P.X);
   Check(G&&G->Size.IsValidIndex(P.Y)&&G->Col.IsValidIndex(P.Y)&&FMath::IsNearlyZero(G->Size[P.Y])&&G->Col[P.Y].Equals(FLinearColor::Black),FString::Printf(TEXT("legacy sign glow remains node%d point%d"),P.X,P.Y));
  }
  for(const auto& P:RetiredSignPools)Check(W->FloodCol(P.X,P.Y).Equals(FLinearColor::Black),FString::Printf(TEXT("legacy sign flood remains set%d slot%d"),P.X,P.Y));
 }
 const auto PhotoTarget=SignPhotoTarget();
 // The user requested one sign. Verify retirement in both near and road-area copies.
 for(const FIntVector& Sign:{FIntVector(26,19,25),FIntVector(27,20,25),FIntVector(28,21,25),FIntVector(1252,883,1240)})
 {
  const auto* N=W?W->Node(Sign.X):nullptr;auto* C=W?MeshAt(W,Sign.X):nullptr;
  Check(N&&N->Parent==Sign.Z&&N->Geo==Sign.Y&&!N->bVis&&C&&C->bHiddenInGame&&!C->IsVisible()
   &&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&RetiredNamedRoots.Contains(Sign.X),
   FString::Printf(TEXT("obsolete near/road sign not retired node%d"),Sign.X));
 }
 Check(PhotoTarget.IsSet(),TEXT("authored sign photo target unavailable"));
 if(PhotoTarget.IsSet())Check(PhotoTarget->Equals(FVector(-41.2320000172,2.1300242489,669.1897799015),.01),TEXT("authored sign photo target differs from verified sign-face bounds"));
 const auto Landscape=LandscapeFootprints();
 auto Cleared=[&Landscape](double X,double Z){for(const auto& B:Landscape)if(X>=B.X&&X<=B.Y&&Z>=B.Z&&Z<=B.W)return true;return false;};
 // Integration boundary checks: the new paved/water surfaces are clear; neighbouring desert is untouched.
 Check(Landscape.Num()==Floors.Num()+1&&!Floors.IsEmpty(),TEXT("landscape exclusion count does not match installed floors plus water"));
 for(const FVector2D& P:{FVector2D(-63,699),FVector2D(-58.9,699),FVector2D(-53.2,705.6),FVector2D(-47,670.7),FVector2D(-50.5,683),FVector2D(-52,695.7)})
  Check(Cleared(P.X,P.Y),FString::Printf(TEXT("landscape footprint misses built surface %.2f %.2f"),P.X,P.Y));
 for(const FVector2D& P:{FVector2D(-65.2,699),FVector2D(-59,690.6),FVector2D(-52.2,705.6),FVector2D(-47,669.5),FVector2D(-58.9,674)})
  Check(!Cleared(P.X,P.Y),FString::Printf(TEXT("landscape footprint clears neighbouring desert %.2f %.2f"),P.X,P.Y));
 Lines.Add(FString::Printf(TEXT("motel V2 %s parts=%d/%d patches=%d retired=%d cars=%d/3 protected=%d/8 disabledColliders=%d addedColliders=%d floors=%d"),Ok?TEXT("PASS"):TEXT("FAIL"),Parts.Num(),ExpectedPartCount,PatchCount,Retired.Num(),CarCount,ProtectedComponents.Num(),DisabledColliderIds.Num(),AddedColliders,Floors.Num()));return Ok;
}
double FS47MotelV2::FloorAt(double X,double Z)
{
 for(const auto& F:Floors)if(X>=F.MinX&&X<=F.MaxX&&Z>=F.MinZ&&Z<=F.MaxZ)return F.Y;
 return std::numeric_limits<double>::quiet_NaN();
}

TArray<FVector4> FS47MotelV2::LandscapeFootprints()
{
 TArray<FVector4> Out;
 if(Floors.IsEmpty())return Out; // Missing assets / explicit opt-out preserve the original desert.
 for(const auto& F:Floors)Out.Add(FVector4(F.MinX,F.MaxX,F.MinZ,F.MaxZ));
 // Water deliberately has no walking floor, but must also reject grass, scrub and stones.
 Out.Add(FVector4(-61,-56.8,694.8,703));
 return Out;
}

TOptional<FVector> FS47MotelV2::SignPhotoTarget()
{
 const auto* C=PhotoSignComponent.Get();const UStaticMesh* Mesh=C?C->GetStaticMesh():nullptr;
 if(!C||!Mesh)return {};
 // The illuminated lettering bounds exclude the long support posts; aim at the actual installed sign face.
 return S47Three::ToThree(C->GetComponentTransform().TransformPosition(Mesh->GetBounds().Origin));
}

void FS47MotelV2::ReturnBakedGlows()
{
 for(const auto& Lease:GlowLeases)
 {
  auto* C=Lease.Part.Get();
  auto* A=Lease.Owner.Get();
  auto* Applied=Lease.Applied.Get();
  if(!C||!A||!Applied||!BoundGlowLevel.IsValid()||A->GetLevel()!=BoundGlowLevel.Get()||C->GetOwner()!=A||
     C->GetStaticMesh()!=Lease.Mesh.Get()||!C->OverrideMaterials.IsValidIndex(Lease.Slot)||
     C->OverrideMaterials[Lease.Slot].Get()!=Applied)continue;
  // Restore inheritance as well as explicit overrides. Never overwrite a later assignment.
  C->SetMaterial(Lease.Slot,Lease.Before.Get());
 }
 GlowLeases.Reset();
 if(BoundGlowLevel.IsValid())Glows.Reset();
 BoundGlowLevel.Reset();
}

void FS47MotelV2::DetachBakedDuplicates(const TMap<FString,int32>& Handles,const FS47WorldLayer* Layer)
{
 AS47Web* W=Web.Get();
 if(!W||!W->HasBakedOutposts())return;
 TSet<int32> KeepNodes;
 auto MarkKeepTree=[&](int32 RootNode)
 {
  if(RootNode<0)return;
  TArray<int32> Pending;Pending.Add(RootNode);
  while(!Pending.IsEmpty())
  {
   const int32 N=Pending.Pop(EAllowShrinking::No);
   if(KeepNodes.Contains(N))continue;
   KeepNodes.Add(N);
   if(const auto* Node=W->Node(N))Pending.Append(Node->Children);
  }
 };
 // The exporter excludes interaction proxies, including grouped room doors.
 // Keep their hit areas and children live in both the court and room 6.
 for(const auto& Entry:Handles)
  if(Entry.Key.StartsWith(TEXT("world.motel.proxies."))||Entry.Key.StartsWith(TEXT("world.room6.proxies.")))
   MarkKeepTree(Entry.Value);
 // This separate interior is never in the exterior snapshot. Keep its
 // lining, furnishing and collision when the player visits the room.
 MarkKeepTree(W->Handle(TEXT("world.room6.group")));
 for(const auto& Pair:ProtectedComponents)MarkKeepTree(Pair.Key);
 KeepNodes.Add(686);KeepNodes.Add(770);
 for(int32 I=0;I<W->PartCount();++I)
 {
  const auto* N=W->Node(I);if(!N)continue;
  if(N->Name==TEXT("motel-v2:live-room6-window")||(N->Name.StartsWith(TEXT("motel-v2:timber-door-"))&&N->Name.EndsWith(TEXT("-6"))))KeepNodes.Add(I);
 }
 for(const auto& P:Parts)
 {
  UStaticMeshComponent* C=P.Get();if(!C)continue;
  const int32 N=W->NodeOf(C);
  if(N>=0&&KeepNodes.Contains(N))continue;
  Retire(C);
 }
 auto RetireWebSubtree=[&](const TCHAR* HandlePath)
 {
  const int32 RootNode=W->Handle(HandlePath);if(RootNode<0)return;
  TArray<int32> Pending;Pending.Add(RootNode);
  while(!Pending.IsEmpty())
  {
   const int32 I=Pending.Pop(EAllowShrinking::No);
   const auto* N=W->Node(I);if(!N)continue;
   Pending.Append(N->Children);
   if(KeepNodes.Contains(I))continue;
   if(auto* C=Cast<UStaticMeshComponent>(N->Comp.Get()))
   {
    if(I==PayphoneNode){C->SetVisibility(false,false);C->SetHiddenInGame(true,false);}
    else Retire(C);
   }
  }
 };
 RetireWebSubtree(TEXT("world.motel.group"));

 if(ULevel* MainLvl=W->BakedOutpostsMainLevel();MainLvl&&BoundGlowLevel.Get()!=MainLvl)
 {
  ReturnBakedGlows();
  // Preserve undimmed emissive factors across repeated area switches.
  TArray<FGlow> BakedGlows;
  for(AActor* A:MainLvl->Actors)
  {
   if(!IsValid(A)||!A->ActorHasTag(TEXT("S47Scope.MotelSaro")))continue;
   auto* SMC=A->FindComponentByClass<UStaticMeshComponent>();
   if(!SMC||!SMC->GetStaticMesh())continue;
   const FString MeshName=SMC->GetStaticMesh()->GetName();
   const bool Office=MeshName==TEXT("SM_Sierra_GlowOffice"),Exterior=MeshName==TEXT("SM_Sierra_GlowExterior"),Room06=MeshName==TEXT("SM_Sierra_GlowRoom06"),Sign=MeshName==TEXT("SM_Sierra_GlowSign");
   if(!Office&&!Exterior&&!Room06&&!Sign)continue;
   const int32 Slot=Room06?6:Office?0:Sign?8:INDEX_NONE,DaySlot=Room06?6:Sign?8:2;
   for(int32 K=0;K<SMC->GetNumMaterials();++K)
   {
    auto* Source=SMC->GetMaterial(K);
    if(!Source)continue;
    auto* Before=SMC->OverrideMaterials.IsValidIndex(K)?SMC->OverrideMaterials[K].Get():nullptr;
    bool Spatial=false;
    if(Office&&K==0&&Source->GetName()==TEXT("M_MotelV2_GlowOffice"))
    {
     auto* DayMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/MotelV2/Materials/M_MotelV2_GlowOfficeDaylight.M_MotelV2_GlowOfficeDaylight"));float Mask=0;FLinearColor Base;
     if(DayMaterial&&DayMaterial->GetScalarParameterValue(FMaterialParameterInfo(TEXT("ExteriorDaylightMask")),Mask)&&DayMaterial->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")),Base))
     {Source=DayMaterial;Spatial=true;}
    }
    // CreateDynamicMaterialInstance(K) can return somebody else's MID. Never drive it directly.
    auto* Existing=Cast<UMaterialInstanceDynamic>(Source);
    auto* Parent=Existing?Existing->Parent.Get():Source;
    if(!Parent)continue;
    if(auto* Mid=UMaterialInstanceDynamic::Create(Parent,SMC))
    {
     if(Existing)Mid->CopyInterpParameters(Existing);
     SMC->SetMaterial(K,Mid);
     if(SMC->GetMaterial(K)!=Mid)continue;
     if(Layer&&Layer->Borrows(A))
      GlowLeases.Add({SMC,A,SMC->GetStaticMesh(),K,Mid,TStrongObjectPtr<UMaterialInterface>(Before)});
     BakedGlows.Add({Mid,Mid->K2_GetVectorParameterValue(TEXT("EmissiveFactor")),Slot,Room06?4.f:Office?6.f:Sign?9.f:1.f,DaySlot,Spatial});
    }
   }
   if(Sign)
   {
    NeonSign=SMC;
    PhotoSignComponent=SMC;
   }
  }
  if(!BakedGlows.IsEmpty()){Glows=MoveTemp(BakedGlows);BoundGlowLevel=MainLvl;}
 }
 const TArray<ULightComponent*> BakedNeon=W->FindBakedLightsByRole(TEXT("S47Light.motel.neon"),true);
 if(!BakedNeon.IsEmpty())
 {
  TSet<ULightComponent*> Used;
  for(auto& Weak:NeonSpill)
  {
   URectLightComponent* Old=Weak.Get();if(!Old||Old->GetOwner()!=W)continue;
   URectLightComponent* Best=nullptr;double BestDistSq=50.0*50.0;
   for(ULightComponent* Cand:BakedNeon)
   {
    if(!Cand||Used.Contains(Cand))continue;
    auto* Rect=Cast<URectLightComponent>(Cand);if(!Rect)continue;
    const double D=FVector::DistSquared(Rect->GetComponentLocation(),Old->GetComponentLocation());
    if(D<=BestDistSq){BestDistSq=D;Best=Rect;}
   }
   if(Best)
   {
    Used.Add(Best);
    Best->SetMobility(EComponentMobility::Movable);Best->SetIntensityUnits(ELightUnits::Lumens);
    Best->SetLightColor(Old->GetLightColor());Best->SetSourceWidth(Old->SourceWidth);Best->SetSourceHeight(Old->SourceHeight);
    Best->SetAttenuationRadius(Old->AttenuationRadius);Best->SetCastShadows(Old->CastShadows);Best->SetCastVolumetricShadow(Old->bCastVolumetricShadow);
    Best->SetVolumetricScatteringIntensity(Old->VolumetricScatteringIntensity);Best->SetSpecularScale(Old->SpecularScale);
    Weak=Best;Old->SetVisibility(false);Old->DestroyComponent();
   }
  }
 }
 Update();
}
