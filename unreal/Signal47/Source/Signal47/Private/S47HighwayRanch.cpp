// Share only the existing ranch triangles across the ordinary road/SARO handoff.
#include "S47Web.h"
#include "S47FarmWorld.h"
#include "S47FarmBuildings.h"
#include "S47FarmWindmill.h"
#include "S47Main.h"
#include "S47RoadTerrain.h"
#include "S47HighwayLandscape.h"
#include "S47Geo.h"
#include "S47Three.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/SecureHash.h"
#include "RenderUtils.h"
#include "StaticMeshResources.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47HighwayRanch,Log,All);
namespace
{
 struct FExpected { int32 Node,Geo,Material,Total,Farm; };
 const FExpected Expected[]={{1301,910,590,204,12},{1302,911,589,3708,248},{1303,912,587,360,40}};
 const FVector RoadOrigin(8000,0,0);
 const FVector SaroToRoad(8000+S47Geo::SARO_IN_ROAD.X,0,S47Geo::SARO_IN_ROAD.Z);
 struct FSelection
 {
  TArray<uint32> Indices;
  TArray<FStaticMeshSection> Sections;
  FBox Bounds=FBox(ForceInit);
 };
 struct FPart
 {
  FExpected Source{};
  // Both mode variants must outlive a mesh swap; an unbound weak reference
  // would be collected before returning from Freeform to Story.
  TStrongObjectPtr<UStaticMesh> Original,GroundedFarm,RestMesh,FarmMesh;
 FString GroundedHash;
  TWeakObjectPtr<UStaticMeshComponent> Rest,Farm;
  int32 FarmNode=INDEX_NONE;
  FTransform OriginalTransform;
  ECollisionEnabled::Type Collision=ECollisionEnabled::NoCollision;
  FCollisionResponseContainer Responses;
  bool Hidden=false,Shadow=false,RayVisible=false,AuthoredVisible=false;
  FSelection FarmSelection,RestSelection;
  FString VertexHash,OriginalHash,RestHash,FarmHash;
  TArray<uint32> RenderFlags;
 };
 TArray<uint32> RenderFlags(const UStaticMeshComponent* C)
 {
  if(!C)return {};
  return {uint32(C->bUseAsOccluder),uint32(C->bRenderInMainPass),uint32(C->bRenderInDepthPass),uint32(C->bReceivesDecals),
   uint32(C->bVisibleInReflectionCaptures),uint32(C->bVisibleInRealTimeSkyCaptures),uint32(C->bVisibleInRayTracing),
   uint32(C->CastShadow),uint32(C->bCastDynamicShadow),uint32(C->bCastStaticShadow),uint32(C->bCastContactShadow),
   uint32(C->bCastHiddenShadow),uint32(C->bCastShadowAsTwoSided),uint32(C->bEmissiveLightSource),
   uint32(C->bAffectDynamicIndirectLighting),uint32(C->bAffectIndirectLightingWhileHidden),uint32(C->bAffectDistanceFieldLighting),
   uint32(C->bRenderCustomDepth),uint32(C->CustomDepthStencilValue),uint32(C->CustomDepthStencilWriteMask),
   uint32(C->bOwnerNoSee),uint32(C->bOnlyOwnerSee),uint32(C->bUseAttachParentBound)};
 }
 void CopyRenderFlags(const UStaticMeshComponent* S,UStaticMeshComponent* D)
 {
  D->bUseAsOccluder=S->bUseAsOccluder;D->bRenderInMainPass=S->bRenderInMainPass;D->bRenderInDepthPass=S->bRenderInDepthPass;D->bReceivesDecals=S->bReceivesDecals;
  D->bVisibleInReflectionCaptures=S->bVisibleInReflectionCaptures;D->bVisibleInRealTimeSkyCaptures=S->bVisibleInRealTimeSkyCaptures;D->bVisibleInRayTracing=S->bVisibleInRayTracing;
  D->CastShadow=S->CastShadow;D->bCastDynamicShadow=S->bCastDynamicShadow;D->bCastStaticShadow=S->bCastStaticShadow;D->bCastContactShadow=S->bCastContactShadow;
  D->bCastHiddenShadow=S->bCastHiddenShadow;D->bCastShadowAsTwoSided=S->bCastShadowAsTwoSided;D->bEmissiveLightSource=S->bEmissiveLightSource;
  D->bAffectDynamicIndirectLighting=S->bAffectDynamicIndirectLighting;D->bAffectIndirectLightingWhileHidden=S->bAffectIndirectLightingWhileHidden;D->bAffectDistanceFieldLighting=S->bAffectDistanceFieldLighting;
  D->bRenderCustomDepth=S->bRenderCustomDepth;D->CustomDepthStencilValue=S->CustomDepthStencilValue;D->CustomDepthStencilWriteMask=S->CustomDepthStencilWriteMask;
  D->bOwnerNoSee=S->bOwnerNoSee;D->bOnlyOwnerSee=S->bOnlyOwnerSee;D->bUseAttachParentBound=S->bUseAttachParentBound;
  D->MinDrawDistance=S->MinDrawDistance;D->SetCullDistance(S->LDMaxDrawDistance);D->BoundsScale=S->BoundsScale;
 }
 bool InRanch(const FVector3f& Position)
 {
  const FVector P=S47Three::ToThree(FVector(Position));
  return P.X>=390&&P.X<=485&&P.Z>=140&&P.Z<=235;
 }
 // The boxes the new farm buildings replace, by where they stand in the source: the house's wall and two roof
 // boxes, the barn's wall and two roof boxes. The tank, the windmill and the lamp post share these meshes and stay.
 bool ReplacedBox(const FVector& ThreePos)
 {
  return (ThreePos.X>=437.1&&ThreePos.X<=454.9&&ThreePos.Z>=163.5&&ThreePos.Z<=176.5)||(ThreePos.X>=411.2&&ThreePos.X<=424.8&&ThreePos.Z>=187.25&&ThreePos.Z<=196.75);
 }
 void Bytes(FSHA1& Hash,const void* Data,uint32 Count)
 {
  if(Count)Hash.Update(static_cast<const uint8*>(Data),Count);
 }
 FString Finish(FSHA1& Hash)
 {
  Hash.Final();FSHAHash Result;Hash.GetHash(Result.Hash);return Result.ToString();
 }
 void String(FSHA1& Hash,const FString& Value)
 {
  const FTCHARToUTF8 Text(*Value);const int32 Count=Text.Length();Bytes(Hash,&Count,sizeof(Count));Bytes(Hash,Text.Get(),Count);
 }
 FString VertexHash(const FStaticMeshLODResources& L)
 {
  const auto& B=L.VertexBuffers;const auto& T=B.StaticMeshVertexBuffer;
  const uint32 PCount=B.PositionVertexBuffer.GetNumVertices(),TCount=T.GetNumVertices(),UVs=T.GetNumTexCoords(),Colors=B.ColorVertexBuffer.GetNumVertices();
  if(!PCount||PCount!=TCount||!UVs||!B.PositionVertexBuffer.GetVertexData()||!T.GetTangentData()||!T.GetTexCoordData()||(Colors&&!B.ColorVertexBuffer.GetVertexData()))return {};
  FSHA1 Hash;const uint32 Format[]={PCount,UVs,Colors,uint32(T.GetUseHighPrecisionTangentBasis()),uint32(T.GetUseFullPrecisionUVs())};Bytes(Hash,Format,sizeof(Format));
  Bytes(Hash,B.PositionVertexBuffer.GetVertexData(),PCount*B.PositionVertexBuffer.GetStride());
  Bytes(Hash,T.GetTangentData(),T.GetTangentSize());Bytes(Hash,T.GetTexCoordData(),T.GetTexCoordSize());
  Bytes(Hash,B.ColorVertexBuffer.GetVertexData(),Colors*B.ColorVertexBuffer.GetStride());return Finish(Hash);
 }
 void SectionHash(FSHA1& Hash,const FStaticMeshSection& S)
 {
  const uint32 Fields[]={uint32(S.MaterialIndex),S.FirstIndex,S.NumTriangles,S.MinVertexIndex,S.MaxVertexIndex,
   uint32(S.bEnableCollision),uint32(S.bCastShadow),uint32(S.bVisibleInRayTracing),uint32(S.bAffectDistanceFieldLighting),uint32(S.bForceOpaque)};
  Bytes(Hash,Fields,sizeof(Fields));
#if WITH_EDITORONLY_DATA
  Bytes(Hash,S.UVDensities,sizeof(S.UVDensities));Bytes(Hash,S.Weights,sizeof(S.Weights));
#endif
 }
 FString MeshHash(UStaticMesh* Mesh)
 {
  if(!Mesh||!Mesh->GetRenderData()||Mesh->GetRenderData()->LODResources.Num()!=1)return {};
  const auto& L=Mesh->GetRenderData()->LODResources[0];const FString Vertices=VertexHash(L);if(Vertices.IsEmpty())return {};
  FSHA1 Hash;String(Hash,Vertices);TArray<uint32> Indices;L.IndexBuffer.GetCopy(Indices);Bytes(Hash,Indices.GetData(),Indices.Num()*sizeof(uint32));
  for(const auto& Section:L.Sections)SectionHash(Hash,Section);
  for(const auto& Material:Mesh->GetStaticMaterials())
  {
   String(Hash,Material.MaterialSlotName.ToString());String(Hash,Material.ImportedMaterialSlotName.ToString());
   String(Hash,GetPathNameSafe(Material.MaterialInterface.Get()));String(Hash,GetPathNameSafe(Material.OverlayMaterialInterface.Get()));
  }
  const uint32 Flags[]={uint32(Mesh->bSupportRayTracing),uint32(Mesh->bAllowCPUAccess),uint32(Mesh->GetLightMapCoordinateIndex())};Bytes(Hash,Flags,sizeof(Flags));return Finish(Hash);
 }
 bool Select(UStaticMesh* Mesh,const FExpected& E,FSelection& Farm,FSelection& Rest)
 {
  if(!Mesh||!Mesh->bAllowCPUAccess||!Mesh->bSupportRayTracing||!Mesh->GetRenderData()||Mesh->GetRenderData()->LODResources.Num()!=1)return false;
  const auto& L=Mesh->GetRenderData()->LODResources[0];const auto& B=L.VertexBuffers;
  if(L.GetNumTriangles()!=E.Total||VertexHash(L).IsEmpty()||L.IndexBuffer.GetIndexDataSize()==0)return false;
  TArray<uint32> Indices;L.IndexBuffer.GetCopy(Indices);if(Indices.Num()!=E.Total*3)return false;
  uint32 Covered=0;
  for(const auto& Section:L.Sections)
  {
   if(Section.FirstIndex!=Covered||Section.MaterialIndex<0||Section.MaterialIndex>=Mesh->GetStaticMaterials().Num())return false;
   FStaticMeshSection F=Section,R=Section;F.FirstIndex=Farm.Indices.Num();R.FirstIndex=Rest.Indices.Num();F.NumTriangles=R.NumTriangles=0;
   for(uint32 I=Section.FirstIndex;I<Section.FirstIndex+Section.NumTriangles*3;I+=3)
   {
    if(I+2>=uint32(Indices.Num()))return false;
    const uint32 A=Indices[I],Bidx=Indices[I+1],Cidx=Indices[I+2];
    if(FMath::Max3(A,Bidx,Cidx)>=B.PositionVertexBuffer.GetNumVertices())return false;
    const bool Ia=InRanch(B.PositionVertexBuffer.VertexPosition(A)),Ib=InRanch(B.PositionVertexBuffer.VertexPosition(Bidx)),Ic=InRanch(B.PositionVertexBuffer.VertexPosition(Cidx));
    if((Ia||Ib||Ic)&&!(Ia&&Ib&&Ic))return false; // Never clip or guess across a changed source boundary.
    FSelection& Target=Ia?Farm:Rest;FStaticMeshSection& TargetSection=Ia?F:R;
    Target.Indices.Append({A,Bidx,Cidx});++TargetSection.NumTriangles;
    for(uint32 Index:{A,Bidx,Cidx})Target.Bounds+=FVector(B.PositionVertexBuffer.VertexPosition(Index));
   }
   Covered+=Section.NumTriangles*3;if(F.NumTriangles)Farm.Sections.Add(F);if(R.NumTriangles)Rest.Sections.Add(R);
  }
  return Covered==uint32(Indices.Num())&&Farm.Indices.Num()==E.Farm*3&&Rest.Indices.Num()==(E.Total-E.Farm)*3&&Farm.Bounds.IsValid&&Rest.Bounds.IsValid;
 }
 FString IndicesHash(const TArray<uint32>& Indices)
 {
  FSHA1 Hash;Bytes(Hash,Indices.GetData(),Indices.Num()*sizeof(uint32));return Finish(Hash);
 }
 void IndexDiagnosis(int32 Geo,const TCHAR* Part,UStaticMesh* Mesh,const FSelection& Want)
 {
  TArray<uint32> Actual;int32 Triangles=-1,Sections=-1;
  if(Mesh&&Mesh->GetRenderData()&&Mesh->GetRenderData()->LODResources.Num()==1)
  {
   const auto& L=Mesh->GetRenderData()->LODResources[0];L.IndexBuffer.GetCopy(Actual);Triangles=L.GetNumTriangles();Sections=L.Sections.Num();
  }
  UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch reject g%d part=%s branch=indices actualIndices=%d expectedIndices=%d actualTriangles=%d expectedTriangles=%d sections=%d expectedSections=%d actualIndexSHA1=%s expectedIndexSHA1=%s"),
   Geo,Part,Actual.Num(),Want.Indices.Num(),Triangles,Want.Indices.Num()/3,Sections,Want.Sections.Num(),*IndicesHash(Actual),*IndicesHash(Want.Indices));
 }
 UStaticMesh* Clone(AS47Web* W,UStaticMesh* Original,const FSelection& Selected,bool Farm,int32 Geo)
 {
  const auto& Src=Original->GetRenderData()->LODResources[0];const auto& B=Src.VertexBuffers;
  const TCHAR* Part=Farm?TEXT("farm"):TEXT("rest");
  auto Reject=[&](const TCHAR* Branch)
  {
   UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch reject g%d part=%s branch=%s selectedIndices=%d selectedTriangles=%d sourceVertexSHA1=%s"),Geo,Part,Branch,Selected.Indices.Num(),Selected.Indices.Num()/3,*VertexHash(Src));
   return static_cast<UStaticMesh*>(nullptr);
  };
  UStaticMesh* Copy=NewObject<UStaticMesh>(W,NAME_None,RF_Transient);
  Copy->bAllowCPUAccess=true;Copy->NeverStream=true;Copy->bSupportRayTracing=Original->bSupportRayTracing;
  Copy->GetStaticMaterials()=Original->GetStaticMaterials();Copy->SetLightMapCoordinateIndex(Original->GetLightMapCoordinateIndex());
  // The remainder's original component retains its existing cooked collision, including story traces.
  // The shared visual has no collision body. No source asset or BodySetup is changed.
  if(!Farm)Copy->SetBodySetup(Original->GetBodySetup());
  auto Data=MakeUnique<FStaticMeshRenderData>();Data->AllocateLODResources(1);
  Data->Bounds=Farm?FBoxSphereBounds(Selected.Bounds):Original->GetRenderData()->Bounds;
  Data->ScreenSize[0].Default=1;Data->NumInlinedLODs=1;Data->CurrentFirstLODIdx=0;Data->bReadyForStreaming=false;
  auto& Dst=Data->LODResources[0];Dst.Sections.Append(Selected.Sections);
  Dst.VertexBuffers.PositionVertexBuffer.Init(B.PositionVertexBuffer,true);
  auto& T=Dst.VertexBuffers.StaticMeshVertexBuffer;const auto& SourceT=B.StaticMeshVertexBuffer;
  T.SetUseHighPrecisionTangentBasis(SourceT.GetUseHighPrecisionTangentBasis());T.SetUseFullPrecisionUVs(SourceT.GetUseFullPrecisionUVs());
  T.Init(SourceT.GetNumVertices(),SourceT.GetNumTexCoords(),true);
  // Same allocation policy as MakeWirePatch, with packed bytes copied rather than requantized.
  if(T.GetTangentSize()!=SourceT.GetTangentSize()||T.GetTexCoordSize()!=SourceT.GetTexCoordSize())
  {
   UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch buffer sizes g%d part=%s tangent=%d/%d uv=%d/%d"),Geo,Part,T.GetTangentSize(),SourceT.GetTangentSize(),T.GetTexCoordSize(),SourceT.GetTexCoordSize());
   return Reject(TEXT("packed-tangent-uv-size"));
  }
  FMemory::Memcpy(T.GetTangentData(),SourceT.GetTangentData(),SourceT.GetTangentSize());
  FMemory::Memcpy(T.GetTexCoordData(),SourceT.GetTexCoordData(),SourceT.GetTexCoordSize());
  const uint32 Colors=B.ColorVertexBuffer.GetNumVertices();
  if(Colors)
  {
   auto& C=Dst.VertexBuffers.ColorVertexBuffer;C.Init(Colors,true);
   if(C.GetStride()!=B.ColorVertexBuffer.GetStride())
   {
    UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch color stride g%d part=%s actual=%u expected=%u colors=%u"),Geo,Part,C.GetStride(),B.ColorVertexBuffer.GetStride(),Colors);
    return Reject(TEXT("packed-color-stride"));
   }
   FMemory::Memcpy(C.GetVertexData(),B.ColorVertexBuffer.GetVertexData(),Colors*C.GetStride());
  }
  Dst.bHasColorVertexData=Src.bHasColorVertexData;Dst.bBuffersInlined=true;Dst.bIsOptionalLOD=false;
  Dst.SourceMeshBounds=Data->Bounds;Dst.MaxDeviation=Src.MaxDeviation;
  Dst.IndexBuffer.SetIndices(Selected.Indices,EIndexBufferStride::Force32Bit);
  // UE5.8 initializes CachedNumIndices to -1. A fresh empty buffer cannot yet
  // confirm retention; require success after SetIndices, before any RHI initialization.
  if(!Dst.IndexBuffer.TrySetAllowCPUAccess(true))
  {
   UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch CPU retention g%d part=%s indices=%d bytes=%d expectedIndices=%d"),Geo,Part,Dst.IndexBuffer.GetNumIndices(),Dst.IndexBuffer.GetIndexDataSize(),Selected.Indices.Num());
   return Reject(TEXT("index-cpu-retention-after-set"));
  }
  // Solid ranch and remainder retain native ray tracing, including a correct selected-index BLAS.
  bool InitRT=Copy->bSupportRayTracing;
#if !WITH_EDITOR
  InitRT=InitRT&&IsRayTracingAllowed();
#endif
  if(InitRT)Data->InitializeRayTracingRepresentationFromRenderingLODs();
  const FBoxSphereBounds Bounds=Data->Bounds;Copy->SetRenderData(MoveTemp(Data));Copy->SetExtendedBounds(Bounds);
  const auto& Actual=Copy->GetRenderData()->LODResources[0];
  const FString ActualHash=VertexHash(Actual),SourceHash=VertexHash(Src);
  if(ActualHash!=SourceHash)
  {
   UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch packed hash g%d part=%s actualSHA1=%s sourceSHA1=%s vertices=%u/%u uvChannels=%u/%u colors=%u/%u"),Geo,Part,*ActualHash,*SourceHash,
    Actual.VertexBuffers.PositionVertexBuffer.GetNumVertices(),B.PositionVertexBuffer.GetNumVertices(),Actual.VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords(),SourceT.GetNumTexCoords(),Actual.VertexBuffers.ColorVertexBuffer.GetNumVertices(),Colors);
   return Reject(TEXT("packed-vertex-hash"));
  }
  return Copy;
 }
 bool ExactIndices(UStaticMesh* Mesh,const FSelection& Want)
 {
  if(!Mesh||!Mesh->GetRenderData()||Mesh->GetRenderData()->LODResources.Num()!=1)return false;
  const auto& L=Mesh->GetRenderData()->LODResources[0];TArray<uint32> Actual;L.IndexBuffer.GetCopy(Actual);
  return Actual==Want.Indices&&L.GetNumTriangles()==Want.Indices.Num()/3;
 }
}

struct FS47HighwayRanch
{
 TArray<FPart> Parts;
};

void AS47Web::BuildHighwayRanch()
{
 if(HighwayRanch.IsValid())return;
 auto Reject=[](const TCHAR* Why){UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch original fallback: %s; no original component changed"),Why);};
 for(const TCHAR* Flag:{TEXT("S47HighwayRanchOff"),TEXT("S47LegacyHighway"),TEXT("S47PropsOff"),TEXT("S47LegacyCalicheStreet")})
  if(FParse::Param(FCommandLine::Get(),Flag)){Reject(Flag);return;}
 const int32 RootIndex=Handle(TEXT("world.legs.road.area.group"));
 if(RootIndex!=1240||!Nodes.IsValidIndex(1289)||Nodes[1289].Parent!=RootIndex||!Nodes[RootIndex].Comp.IsValid()||HighwayLandscapeReady())
 {Reject(TEXT("original road root/parent or shared landscape order"));return;}
 bool Backdrop=false;
 for(const auto& N:Nodes)if(N.Name==TEXT("prop:streetGroundMesas")&&N.bVis)
  if(const auto* C=Cast<UStaticMeshComponent>(N.Comp.Get());C&&C->GetStaticMesh()&&!C->bHiddenInGame)Backdrop=true;
 if(!Backdrop){Reject(TEXT("continuous landscape backdrop unavailable"));return;}
 auto Ready=MakeShared<FS47HighwayRanch>();Ready->Parts.Reserve(3);
 for(const auto& E:Expected)
 {
  if(!Nodes.IsValidIndex(E.Node)){Reject(TEXT("source node missing"));return;}
  const auto& N=Nodes[E.Node];auto* C=Cast<UStaticMeshComponent>(N.Comp.Get());UStaticMesh* Mesh=C?C->GetStaticMesh().Get():nullptr;
  const FString Asset=FString::Printf(TEXT("/Game/Web/Geo/geo_007/StaticMeshes/g%d.g%d"),E.Geo,E.Geo);
  if(N.Parent!=1289||N.Geo!=E.Geo||N.Mats!=TArray<int32>{E.Material}||!N.bVis||N.bInstanced||!C||!Mesh||Mesh->GetPathName()!=Asset||C->bHiddenInGame||C->GetNumMaterials()==0
   ||!C->GetComponentTransform().Equals(FTransform(S47Three::ToUE(RoadOrigin)),.02))
  {Reject(TEXT("exact source parent/geometry/material/transform"));return;}
  bool SlotsReady=true;for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot)SlotsReady&=C->GetMaterial(Slot)!=nullptr;
  if(!SlotsReady){Reject(TEXT("source material binding missing"));return;}
  FPart Part;Part.Source=E;Part.Original.Reset(Mesh);Part.Rest=C;Part.OriginalTransform=C->GetComponentTransform();
  Part.Collision=C->GetCollisionEnabled();Part.Responses=C->GetCollisionResponseToChannels();Part.Hidden=C->bHiddenInGame;
  Part.Shadow=C->CastShadow;Part.RayVisible=C->bVisibleInRayTracing;Part.AuthoredVisible=N.bVis;Part.RenderFlags=RenderFlags(C);
  if(!Select(Mesh,E,Part.FarmSelection,Part.RestSelection)){Reject(TEXT("CPU-ready exact 300/3972 partition required"));return;}
  Part.OriginalHash=MeshHash(Mesh);Part.VertexHash=VertexHash(Mesh->GetRenderData()->LODResources[0]);
  if(Part.OriginalHash.IsEmpty()){Reject(TEXT("source buffer fingerprint unavailable"));return;}
  UStaticMesh* Rest=Clone(this,Mesh,Part.RestSelection,false,E.Geo);
  if(!Rest){Reject(*FString::Printf(TEXT("g%d rest clone rejected; see precise branch above"),E.Geo));return;}
  UStaticMesh* Farm=Clone(this,Mesh,Part.FarmSelection,true,E.Geo);
  if(!Farm){Reject(*FString::Printf(TEXT("g%d farm clone rejected; see precise branch above"),E.Geo));return;}
  for(UStaticMesh* Copy:{Rest,Farm})if(Copy->GetStaticMaterials()!=Mesh->GetStaticMaterials())
  {
   UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch reject g%d part=%s branch=static-material-slots actualSlots=%d expectedSlots=%d actualMeshSHA1=%s sourceMeshSHA1=%s"),
    E.Geo,Copy==Farm?TEXT("farm"):TEXT("rest"),Copy->GetStaticMaterials().Num(),Mesh->GetStaticMaterials().Num(),*MeshHash(Copy),*MeshHash(Mesh));
   for(int32 Slot=0;Slot<FMath::Max(Copy->GetStaticMaterials().Num(),Mesh->GetStaticMaterials().Num());++Slot)
   {
    const auto* A=Copy->GetStaticMaterials().IsValidIndex(Slot)?&Copy->GetStaticMaterials()[Slot]:nullptr;
    const auto* B=Mesh->GetStaticMaterials().IsValidIndex(Slot)?&Mesh->GetStaticMaterials()[Slot]:nullptr;
    UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch g%d slot=%d actualName=%s sourceName=%s actualImported=%s sourceImported=%s actualMat=%s sourceMat=%s"),E.Geo,Slot,
     A?*A->MaterialSlotName.ToString():TEXT("missing"),B?*B->MaterialSlotName.ToString():TEXT("missing"),A?*A->ImportedMaterialSlotName.ToString():TEXT("missing"),B?*B->ImportedMaterialSlotName.ToString():TEXT("missing"),*GetPathNameSafe(A?A->MaterialInterface.Get():nullptr),*GetPathNameSafe(B?B->MaterialInterface.Get():nullptr));
   }
   Reject(*FString::Printf(TEXT("g%d static material slots changed"),E.Geo));return;
  }
  if(!ExactIndices(Rest,Part.RestSelection)){IndexDiagnosis(E.Geo,TEXT("rest"),Rest,Part.RestSelection);Reject(*FString::Printf(TEXT("g%d rest indices changed"),E.Geo));return;}
  if(!ExactIndices(Farm,Part.FarmSelection)){IndexDiagnosis(E.Geo,TEXT("farm"),Farm,Part.FarmSelection);Reject(*FString::Printf(TEXT("g%d farm indices changed"),E.Geo));return;}
  const FString AfterOriginal=MeshHash(Mesh);
  if(AfterOriginal!=Part.OriginalHash)
  {
   UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch reject g%d branch=original-mutated beforeSHA1=%s afterSHA1=%s verticesBeforeSHA1=%s verticesAfterSHA1=%s"),E.Geo,*Part.OriginalHash,*AfterOriginal,*Part.VertexHash,*VertexHash(Mesh->GetRenderData()->LODResources[0]));
   Reject(*FString::Printf(TEXT("g%d original source fingerprint changed"),E.Geo));return;
  }
  Part.RestMesh.Reset(Rest);Part.FarmMesh.Reset(Farm);Part.RestHash=MeshHash(Rest);Part.FarmHash=MeshHash(Farm);Ready->Parts.Add(MoveTemp(Part));
 }
 // All six clones and their exact buffer/index/slot checks are complete. UE5.8
 // SetStaticMesh requires initialized render data even on an unregistered component.
 // Initialize the whole set before the first binding; original swaps remain the last phase.
 for(auto& Part:Ready->Parts)
 {
  Part.RestMesh->InitResources();Part.FarmMesh->InitResources();
 }
 for(const auto& Part:Ready->Parts)
 {
  const auto* RestData=Part.RestMesh->GetRenderData();const auto* FarmData=Part.FarmMesh->GetRenderData();
  if(!RestData||!FarmData||!RestData->IsInitialized()||!FarmData->IsInitialized())
  {
   UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch reject g%d branch=render-init-before-component-binding restInitialized=%d farmInitialized=%d"),Part.Source.Geo,RestData&&RestData->IsInitialized(),FarmData&&FarmData->IsInitialized());
   Reject(*FString::Printf(TEXT("g%d clone render resources not initialized; originals preserved"),Part.Source.Geo));return;
  }
 }
 // Prepare unregistered visuals before committing any original component swap.
 for(auto& Part:Ready->Parts)
 {
  auto* Source=Part.Rest.Get();auto* C=NewObject<UStaticMeshComponent>(this);
  C->SetMobility(Source->Mobility);C->SetStaticMesh(Part.FarmMesh.Get());C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCollisionResponseToAllChannels(ECR_Ignore);CopyRenderFlags(Source,C);
  for(int32 Slot=0;Slot<Source->GetNumMaterials();++Slot)C->SetMaterial(Slot,Source->GetMaterial(Slot));
  C->SetupAttachment(Nodes[RootIndex].Comp.Get());Part.Farm=C;
 }
 for(auto& Part:Ready->Parts)
 {
  auto* Source=Part.Rest.Get();const auto Materials=Source->GetMaterials();
  Source->SetStaticMesh(Part.RestMesh.Get());for(int32 Slot=0;Slot<Materials.Num();++Slot)Source->SetMaterial(Slot,Materials[Slot]);
  auto* C=Part.Farm.Get();C->RegisterComponent();C->SetWorldTransform(Part.OriginalTransform);
  Part.FarmNode=AdoptNode(C,RootIndex,FString::Printf(TEXT("highway:ranch:g%d"),Part.Source.Geo));
  // Preserve normal material-producer updates on both sides of this index partition.
  Nodes[Part.FarmNode].Mats=Nodes[Part.Source.Node].Mats;
  UE_LOG(LogS47HighwayRanch,Display,TEXT("S47: highway ranch partition g%d original=%d shared=%d rest=%d vertexSHA1=%s originalSHA1=%s sharedSHA1=%s restSHA1=%s"),
   Part.Source.Geo,Part.Source.Total,Part.Source.Farm,Part.Source.Total-Part.Source.Farm,*Part.VertexHash,*Part.OriginalHash,*Part.FarmHash,*Part.RestHash);
 }
 HighwayRanch=MoveTemp(Ready);
 UE_LOG(LogS47HighwayRanch,Display,TEXT("S47: highway ranch ready: exactly300 shared+3972 retained triangles; original assets/buffers/slots intact, rest collision retained, native RT retained; awaiting canonical landscape sharing"));
}

bool AS47Web::AuditHighwayRanch(TArray<FString>& Lines) const
{
 bool Good=true;auto Check=[&](bool Pass,const FString& Why){Lines.Add(FString::Printf(TEXT("%s highway ranch %s"),Pass?TEXT("OK"):TEXT("FAIL"),*Why));Good&=Pass;};
 Check(HighwayRanch.IsValid()&&HighwayRanch->Parts.Num()==3&&HighwayLandscapeReady(),TEXT("complete three-part native partition and continuous landscape"));
 if(!HighwayRanch.IsValid())return false;
 int32 FarmTriangles=0,RestTriangles=0;
 for(const auto& Part:HighwayRanch->Parts)
 {
  const auto* Source=Node(Part.Source.Node);const auto* Shared=Node(Part.FarmNode);auto* Original=Part.Original.Get();auto* Rest=Part.Rest.Get();auto* Farm=Part.Farm.Get();
  auto* R=Part.RestMesh.Get();auto* F=Part.FarmMesh.Get();const FString Label=FString::Printf(TEXT("g%d"),Part.Source.Geo);
  Check(Original&&MeshHash(Original)==Part.OriginalHash,Label+TEXT(" original full index/section/packed-buffer/slot fingerprint unchanged ")+Part.OriginalHash);
  Check(R&&F&&MeshHash(R)==Part.RestHash&&MeshHash(F)==Part.FarmHash&&ExactIndices(R,Part.RestSelection)&&ExactIndices(F,Part.FarmSelection),Label+TEXT(" exact partition fingerprints/index order retained"));
  Check(R&&F&&Original&&R->GetStaticMaterials()==Original->GetStaticMaterials()&&F->GetStaticMaterials()==Original->GetStaticMaterials(),Label+TEXT(" original static material slots retained"));
  Check(R&&F&&R->bSupportRayTracing&&F->bSupportRayTracing,Label+TEXT(" solid native ray tracing policy retained"));
  Check(Rest&&R&&(Rest->GetStaticMesh()==R||S47FarmWorld::IsGateRemainder(this,Rest,R))&&Original&&R->GetBodySetup()==Original->GetBodySetup()&&Rest->GetCollisionEnabled()==Part.Collision&&Rest->GetCollisionResponseToChannels()==Part.Responses
   &&Rest->bHiddenInGame==Part.Hidden&&Rest->CastShadow==Part.Shadow&&Rest->bVisibleInRayTracing==Part.RayVisible&&Rest->GetComponentTransform().Equals(Part.OriginalTransform,.03),Label+TEXT(" original remainder component transform/collision/render flags retained"));
  Check(Source&&Source->Parent==1289&&Source->Geo==Part.Source.Geo&&Source->Mats==TArray<int32>{Part.Source.Material}&&Source->bVis==Part.AuthoredVisible,Label+TEXT(" source metadata/visibility producer retained"));
  Check(Farm&&F&&(Farm->GetStaticMesh()==F||(S47FarmWorld::Enabled(US47Main::Get(this))&&Part.GroundedFarm.Get()&&Farm->GetStaticMesh()==Part.GroundedFarm.Get()&&MeshHash(Part.GroundedFarm.Get())==Part.GroundedHash&&ExactIndices(Part.GroundedFarm.Get(),Part.FarmSelection)))&&Farm->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!Farm->bHiddenInGame&&Farm->IsRegistered()
   &&Shared&&Shared->Name==FString::Printf(TEXT("highway:ranch:g%d"),Part.Source.Geo)&&Shared->Parent==1240&&Shared->Mats==TArray<int32>{Part.Source.Material}&&HighwaySharedNodes.Contains(Part.FarmNode),Label+TEXT(" exactly the shared ranch is NoCollision in canonical landscape"));
  bool Materials=Rest&&Farm&&Rest->GetNumMaterials()==Farm->GetNumMaterials();
  if(Materials)for(int32 Slot=0;Slot<Rest->GetNumMaterials();++Slot)Materials&=Rest->GetMaterial(Slot)&&Rest->GetMaterial(Slot)==Farm->GetMaterial(Slot);
  Check(Materials,Label+TEXT(" actual original material producer bindings agree"));
  Check(RenderFlags(Rest)==Part.RenderFlags&&RenderFlags(Farm)==Part.RenderFlags&&Rest&&Farm&&Rest->MinDrawDistance==Farm->MinDrawDistance&&Rest->LDMaxDrawDistance==Farm->LDMaxDrawDistance&&Rest->BoundsScale==Farm->BoundsScale,Label+TEXT(" original occluder/depth/capture/decal/shadow/emissive/stencil and culling flags retained"));
  FTransform Want=Part.OriginalTransform;Want.AddToTranslation(S47Three::ToUE(S47FarmWorld::HouseOffset(US47Main::Get(this))));Want=Want*S47HighwayLandscape::AreaTransform(CurrentArea);
  const bool Visible=S47HighwayLandscape::Exterior(CurrentArea);
  Check(Farm&&Farm->GetComponentTransform().Equals(Want,.03)&&Farm->IsVisible()==Visible,Label+TEXT(" canonical offset and active-area visibility retained"));
  Check(F&&F->GetBounds().GetBox().Equals(Part.FarmSelection.Bounds,.03),Label+TEXT(" selected ranch bounds, local coordinates unchanged"));
  if(F&&F->GetRenderData())FarmTriangles+=F->GetRenderData()->LODResources[0].GetNumTriangles();
  if(R&&R->GetRenderData())RestTriangles+=R->GetRenderData()->LODResources[0].GetNumTriangles();
 }
 Check(FarmTriangles==300&&RestTriangles==3972,TEXT("exactly 300 ranch +3972 remainder =4272 original triangles"));return Good;
}

namespace
{
 struct FFarmGate
 {
  TWeakObjectPtr<UStaticMeshComponent> Source,Gate;
  TStrongObjectPtr<UStaticMesh> Original,Remainder,Leaf;
  FTransform Rest;int32 Node=INDEX_NONE;
 };
 TWeakObjectPtr<AS47Web> FarmGateWorld;TArray<FFarmGate> FarmGates;
 bool GateSelection(UStaticMesh* Mesh,int32 ExpectedTriangles,FSelection& Gate,FSelection& Rest)
 {
  if(!Mesh||!Mesh->bAllowCPUAccess||!Mesh->GetRenderData()||Mesh->GetNumLODs()!=1)return false;
  const auto& L=Mesh->GetRenderData()->LODResources[0];const auto& P=L.VertexBuffers.PositionVertexBuffer;
  if(L.GetNumTriangles()!=ExpectedTriangles||!P.GetVertexData()||!L.IndexBuffer.GetIndexDataSize())return false;
  TArray<uint32> All;L.IndexBuffer.GetCopy(All);if(All.Num()!=ExpectedTriangles*3)return false;
  for(const auto& Section:L.Sections)
  {
   auto G=Section,R=Section;G.FirstIndex=Gate.Indices.Num();R.FirstIndex=Rest.Indices.Num();G.NumTriangles=R.NumTriangles=0;
   for(uint32 K=Section.FirstIndex;K<Section.FirstIndex+Section.NumTriangles*3;K+=3)
   {
    if(K+2>=uint32(All.Num()))return false;bool Inside=true;
    for(int32 C=0;C<3;++C){if(All[K+C]>=P.GetNumVertices())return false;const FVector V=S47Three::ToThree(FVector(P.VertexPosition(All[K+C])));Inside&=V.X>=20.969&&V.X<=21.031&&V.Z>=193.30&&V.Z<=199.82;}
    auto& Out=Inside?Gate:Rest;auto& S=Inside?G:R;Out.Indices.Append({All[K],All[K+1],All[K+2]});++S.NumTriangles;
    for(int32 C=0;C<3;++C)Out.Bounds+=FVector(P.VertexPosition(All[K+C]));
   }
   if(G.NumTriangles)Gate.Sections.Add(G);if(R.NumTriangles)Rest.Sections.Add(R);
  }
  return Gate.Indices.Num()==192*3&&Rest.Indices.Num()==(ExpectedTriangles-192)*3;
 }
}
void AS47Web::ReconcileFarmRanch(bool bFreeform)
{
 if(!HighwayRanch.IsValid()||!HighwayLandscapeReady())return;
 const FVector Offset=bFreeform?FVector(-310,0,0):FVector::ZeroVector;
 for(auto& Part:HighwayRanch->Parts)if(auto* C=Part.Farm.Get())
 {
  if(bFreeform&&!Part.GroundedFarm.Get())
  {
   auto* Copy=Clone(this,Part.Original.Get(),Part.FarmSelection,true,Part.Source.Geo);if(!Copy)return;
   auto& Data=*Copy->GetRenderData();auto& Positions=Data.LODResources[0].VertexBuffers.PositionVertexBuffer;TSet<uint32> Used;
   // Each existing structure stays rigid. Translate vertical position by the terrain change at
   // that structure's authored anchor; never drape a roof or change original source buffers.
   const FVector2D Anchors[]={{418,192},{446,170},{462,200},{456,214},{432,204}};
   FBox NewBounds(ForceInit);
   // Where the new buildings stand their boxes go, in this Freeform copy only. The triangles stay in the index
   // buffer, each folded to a point, so the partition keeps its exact indices and Story's mesh is never touched.
   TSet<uint32> Folded;
   if(S47FarmBuildings::Available())
   {
    const TArray<uint32>& All=Part.FarmSelection.Indices;int32 FoldedTriangles=0;
    for(int32 Tri=0;Tri+2<All.Num();Tri+=3)
    {
     bool Inside=true;for(int32 Corner=0;Corner<3;++Corner)Inside&=ReplacedBox(S47Three::ToThree(FVector(Positions.VertexPosition(All[Tri+Corner]))));
     if(!Inside)continue;++FoldedTriangles;for(int32 Corner=0;Corner<3;++Corner)Folded.Add(All[Tri+Corner]);
    }
    const int32 WantTriangles=Part.Source.Geo==911?48:12;
    if(FoldedTriangles!=WantTriangles)
    {
     UE_LOG(LogS47HighwayRanch,Warning,TEXT("S47: highway ranch g%d: %d box triangles under the new buildings, expected %d; keeping them"),Part.Source.Geo,FoldedTriangles,WantTriangles);
     Folded.Reset();
    }
   }
   // The old windmill (four rods, a disc and a tail) and the plain drum of a tank go the same way: S47FarmWindmill stands there instead.
   if(S47FarmWindmill::Available())
   {
    const TArray<uint32>& All=Part.FarmSelection.Indices;int32 Gone=0;
    for(int32 Tri=0;Tri+2<All.Num();Tri+=3)
    {
     bool Inside=true;for(int32 Corner=0;Corner<3;++Corner)Inside&=S47FarmWindmill::Retired(S47Three::ToThree(FVector(Positions.VertexPosition(All[Tri+Corner]))));
     if(!Inside)continue;++Gone;for(int32 Corner=0;Corner<3;++Corner)Folded.Add(All[Tri+Corner]);
    }
    if(Gone)UE_LOG(LogS47HighwayRanch,Display,TEXT("S47: highway ranch g%d: %d triangles of the old windmill and tank retired"),Part.Source.Geo,Gone);
   }
   for(uint32 I:Part.FarmSelection.Indices)if(!Used.Contains(I))
   {
    Used.Add(I);if(Folded.Contains(I))continue;
    FVector V=S47Three::ToThree(FVector(Positions.VertexPosition(I)));int32 Best=0;double Distance=1e30;
    for(int32 K=0;K<UE_ARRAY_COUNT(Anchors);++K){const double D=FVector2D::DistSquared({V.X,V.Z},Anchors[K]);if(D<Distance){Distance=D;Best=K;}}
    const auto A=Anchors[Best];V.Y+=S47RoadTerrain::SurfaceY(A.X-310,A.Y)-S47RoadTerrain::SurfaceY(A.X,A.Y);Positions.VertexPosition(I)=FVector3f(S47Three::ToUE(V));NewBounds+=FVector(Positions.VertexPosition(I));
   }
   if(!Folded.IsEmpty())
   {
    // g910 was only the house's wall: nothing is left, so its bounds are a small box round the folded point.
    const FVector3f Point=NewBounds.IsValid?FVector3f(NewBounds.GetCenter()):FVector3f(S47Three::ToUE(FVector(108,0,190)));
    for(uint32 I:Folded)Positions.VertexPosition(I)=Point;
    NewBounds+=FBox(FVector(Point)-FVector(1.),FVector(Point)+FVector(1.));
   }
   Data.Bounds=FBoxSphereBounds(NewBounds);Data.LODResources[0].SourceMeshBounds=Data.Bounds;Copy->SetExtendedBounds(Data.Bounds);Copy->InitResources();Part.GroundedFarm.Reset(Copy);Part.GroundedHash=MeshHash(Copy);
  }
  UStaticMesh* Wanted=bFreeform?Part.GroundedFarm.Get():Part.FarmMesh.Get();if(C->GetStaticMesh()!=Wanted){auto Materials=C->GetMaterials();C->SetStaticMesh(Wanted);for(int32 I=0;I<Materials.Num();++I)C->SetMaterial(I,Materials[I]);}
  FTransform Canon=Part.OriginalTransform;Canon.AddToTranslation(S47Three::ToUE(Offset));
  if(!C->GetRelativeTransform().Equals(Canon,.0001)){HighwayVisuals.FindOrAdd(Part.FarmNode)=Canon;C->SetRelativeTransform(Canon);}
 }
 if(FarmGateWorld!=this){FarmGates.Reset();FarmGateWorld=this;}
 if(FarmGates.IsEmpty())
 {
  TArray<FFarmGate> Pending;
  for(int32 NodeId:{984,1302})
  {
   const auto* N=Node(NodeId);auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;UStaticMesh* Mesh=C?C->GetStaticMesh():nullptr;
   FSelection Gate,Rest;if(!GateSelection(Mesh,NodeId==984?1064:3460,Gate,Rest))return;
   UStaticMesh* G=Clone(this,Mesh,Gate,true,NodeId==984?678:911),*R=Clone(this,Mesh,Rest,false,NodeId==984?678:911);if(!G||!R)return;
   G->InitResources();R->InitResources();FFarmGate E;E.Source=C;E.Original.Reset(Mesh);E.Remainder.Reset(R);E.Leaf.Reset(G);E.Rest=C->GetRelativeTransform();E.Node=NodeId;Pending.Add(MoveTemp(E));
  }
  for(auto& E:Pending)
  {
   auto* C=NewObject<UStaticMeshComponent>(this);C->SetupAttachment(E.Source->GetAttachParent());C->SetMobility(E.Source->Mobility);C->SetStaticMesh(E.Leaf.Get());CopyRenderFlags(E.Source.Get(),C);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   for(int32 I=0;I<E.Source->GetNumMaterials();++I)C->SetMaterial(I,E.Source->GetMaterial(I));C->RegisterComponent();E.Gate=C;AdoptNode(C,Node(E.Node)->Parent,E.Node==984?TEXT("farm:gate:saro"):TEXT("farm:gate:road"));
  }
  FarmGates=MoveTemp(Pending);UE_LOG(LogS47HighwayRanch,Display,TEXT("S47 farm gates: exact192 triangles per area isolated; original source assets retained"));
 }
 for(auto& E:FarmGates)if(auto* Source=E.Source.Get())if(auto* Gate=E.Gate.Get())
 {
  UStaticMesh* Wanted=bFreeform?E.Remainder.Get():E.Original.Get();if(Source->GetStaticMesh()!=Wanted){auto Materials=Source->GetMaterials();Source->SetStaticMesh(Wanted);for(int32 I=0;I<Materials.Num();++I)Source->SetMaterial(I,Materials[I]);}
  const FVector Pivot=S47Three::ToUE(21,0,193.334213);const FTransform Turn=FTransform(-Pivot)*FTransform(FQuat(FVector::UpVector,-UE_DOUBLE_HALF_PI))*FTransform(Pivot);
  const FTransform GateAt=Turn*E.Rest;if(!Gate->GetRelativeTransform().Equals(GateAt,.0001))Gate->SetRelativeTransform(GateAt);Gate->SetHiddenInGame(!bFreeform);Gate->SetVisibility(bFreeform&&Source->IsVisible());
 }
}
namespace S47FarmWorld
{
 bool IsGateRemainder(const AS47Web* W,const UStaticMeshComponent* C,const UStaticMesh* Source)
 {
  if(FarmGateWorld!=W)return false;
  for(const auto& E:FarmGates)if(E.Node==1302&&E.Source.Get()==C&&E.Original.Get()==Source&&C->GetStaticMesh()==E.Remainder.Get()&&E.Remainder.Get()!=nullptr&&Source->GetNumTriangles(0)==3460&&E.Remainder->GetNumTriangles(0)==3268&&E.Leaf.Get()!=nullptr&&E.Leaf->GetNumTriangles(0)==192&&E.Remainder->GetStaticMaterials()==Source->GetStaticMaterials())return true;
  return false;
 }
 void ReconcileRanch(US47Main* M){if(M&&M->Web)M->Web->ReconcileFarmRanch(Enabled(M));}
 bool GateReady(const US47Main* M)
 {
  if(!M||FarmGateWorld!=M->Web.Get()||FarmGates.Num()!=2)return false;
  for(const auto& E:FarmGates)if(!E.Source.IsValid()||!E.Gate.IsValid()||!E.Original.Get()||!E.Leaf.Get()||E.Leaf->GetNumTriangles(0)!=192||E.Source->GetStaticMesh()!=(Enabled(M)?E.Remainder.Get():E.Original.Get()))return false;
  return true;
 }
}

#if WITH_EDITOR
namespace S47PieCleanup
{
void ReleaseGates(AS47Web* Web)
{
 if (FarmGateWorld.Get(true) != Web) return;
 FarmGates.Reset();
 FarmGateWorld.Reset();
}
}
#endif
