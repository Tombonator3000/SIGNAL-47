// One detailed roadside line, shared in the canonical road frame. Unreal only.
#include "S47HighwayPower.h"
#include "S47CountyMap.h"
#include "S47Drive.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Geo.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47Relief.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "S47Three.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "StaticMeshResources.h"
#include "RenderUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47HighwayPower, Log, All);
namespace
{
 TMap<TWeakObjectPtr<const AS47Web>, S47HighwayPower::FStatus> Results;
 const FVector RoadOrigin(8000,0,0);
 constexpr double StemHalf=.24; // (the line's sink and crossarm height: S47HighwayPower::OldSink, Top)
 const TCHAR* Pole1=TEXT("/Game/Free/Roadside/telephone_poles/StaticMeshes/telephone_poles_Small_Pole1.telephone_poles_Small_Pole1");
 const TCHAR* Pole2=TEXT("/Game/Free/Roadside/telephone_poles/StaticMeshes/telephone_poles_Small_Pole2.telephone_poles_Small_Pole2");
 struct FWirePatch { UStaticMeshComponent* Comp=nullptr; UStaticMesh* Mesh=nullptr; int32 Removed=0, Kept=0; };

 bool Overhead(const FVector3f& UE)
 {
  // g684/g918 vertices are both in road-local metres before their different parents.
  const FVector P=S47Three::ToThree(FVector(UE));
  return P.Y-S47RoadTerrain::SurfaceY(P.X,P.Z)>6.0;
 }
 bool MakeWirePatch(AS47Web* W,UStaticMeshComponent* C,int32 Expected,FWirePatch& Out)
 {
  UStaticMesh* Original=C?C->GetStaticMesh():nullptr;
  if(!Original||!Original->bAllowCPUAccess||!Original->GetRenderData()||Original->GetRenderData()->LODResources.Num()!=1)return false;
  const FStaticMeshLODResources& Src=Original->GetRenderData()->LODResources[0];
  const FStaticMeshVertexBuffers& B=Src.VertexBuffers;
  if(Src.GetNumTriangles()!=Expected||!B.PositionVertexBuffer.GetVertexData()||
     !B.StaticMeshVertexBuffer.GetTangentData()||!B.StaticMeshVertexBuffer.GetTexCoordData()||Src.IndexBuffer.GetIndexDataSize()==0)return false;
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
    if(Overhead(B.PositionVertexBuffer.VertexPosition(A))&&Overhead(B.PositionVertexBuffer.VertexPosition(Bidx))&&Overhead(B.PositionVertexBuffer.VertexPosition(Cidx))) {++Removed;continue;}
    Keep.Append({A,Bidx,Cidx});++Copy.NumTriangles;
   }
   if(Copy.NumTriangles)Sections.Add(Copy);
  }
  if(Removed==0||Keep.Num()==0||Keep.Num()+Removed*3!=Old.Num())return false;
  // Copy every original vertex, tangent, UV, color and slot. Only overhead indices differ.
  // The imported asset itself is immutable and remains available for atomic fallback.
  UStaticMesh* Cut=NewObject<UStaticMesh>(W,NAME_None,RF_Transient);
  Cut->bAllowCPUAccess=true;Cut->NeverStream=true;Cut->GetStaticMaterials()=Original->GetStaticMaterials();
  // Only these two 6mm non-shadow fence-wire clones omit duplicate always-resident RT BLAS.
  // Their raster geometry stays exact; all new power poles/cables retain their original RT policy.
  Cut->bSupportRayTracing=false;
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
  Dst.SourceMeshBounds=Data->Bounds;Dst.MaxDeviation=0;
  // ROAD-FENCE-20261115 (Tom, d74: "Er fremdeles gjerde langs vegen"): the indices stay readable after InitResources. Without it the RHI
  // threw them away, and S47FreeformTerrain::LiftedCopy, which cuts the highway's fence wires out of this very copy in Freeform, found
  // no indices and quietly left every wire standing along both sides of the highway (no "S47: wires:" line in any log).
  Dst.IndexBuffer.TrySetAllowCPUAccess(true);Dst.IndexBuffer.SetIndices(Keep,EIndexBufferStride::Force32Bit);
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

 bool OldFoot(const FS47Rect& R,const TArray<FVector>& Feet,const FVector& Offset)
 {
  if(R.Id.StartsWith(TEXT("highway:power")))return true;
  const double X=(R.MinX+R.MaxX)*.5-Offset.X,Z=(R.MinZ+R.MaxZ)*.5-Offset.Z;
  const double Sx=R.MaxX-R.MinX,Sz=R.MaxZ-R.MinZ;
  if(Sx<.35||Sx>.65||Sz<.35||Sz>.65)return false;
  for(const FVector& P:Feet)if(FMath::Abs(P.X-X)<.025&&FMath::Abs(P.Z-Z)<.025)return true;
  return false;
 }
}
// ---------- POLE-FIX-20261124 ----------
namespace
{
 TAutoConsoleVariable<int32> CvPoleFix(TEXT("s47.look.PoleFix"),1,
  TEXT("POLE-FIX-20261124 (Tom 24 Nov, pole-1935.jpg): 1 (default): every roadside power pole stands on the land under it, 1.5 m in the ground (seated again when Freeform's relief comes or goes), the trafo lamp pole by the STATION 01 sign wired into the line, down-guys at the dead ends, a neutral under the crossarms; 0: the line and the lone lamp pole as before. Read when the line is built."),
  ECVF_Default);
 struct FBuilt
 {
  TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Poles,Branch,Wires,Glass;
  S47HighwayPower::FLayout L;
  bool bCurvedWire=false;
 };
 TMap<TWeakObjectPtr<const AS47Web>,FBuilt> Built;
 // Where a guy's anchor may go: not on the highway, the survey track, the old road or the ranch road.
 bool ClearOfWays(double X,double Z)
 {
  using namespace S47RoadTerrain;
  if(FMath::Abs(HighwaySignedOffset(X,Z))<=HWY.Shoulder+1)return false;
  const FNear T=TrackNearest(X,Z);if(T.D<=TrackHalf(T.S)+TRK.Soft+.5)return false;
  if(OldNearest(X,Z).D<=OLD.Shoulder+.5)return false;
  return !OnRanchRoad(X,Z);
 }
 // What Freeform's relief adds under a point fixed by hand (SARO's lot, the annex, the motel roof, the substation's structure).
 double Lifted(bool bFix,double X,double Z){return bFix?S47Relief::Off(X,Z):0;}
 constexpr double GuyLead=6,NeutralSide=.17,TapSagRatio=.02,MainSagRatio=.016,SpurSagRatio=.018;
 const double TapPorts[3]={-1.95,-.95,.95};
 const FVector2D StationSign(-36.5+24,811.5-300); // look:stationSign (SARO frame -36.5, 811.5) in road-local terms
}
bool S47HighwayPower::PoleFixWanted(){return CvPoleFix.GetValueOnGameThread()!=0;}
double S47HighwayPower::Stretch(){const double Arm=Top+OldSink;return (Arm-OldSink+Bury)/Arm;}
FVector2D S47HighwayPower::TrafoXZ(){return FVector2D(7990-8000,512);} // FS47FarmNight::TrafoLampWorld, road-local

S47HighwayPower::FLayout S47HighwayPower::Layout(bool bSubstation,bool bFix)
{
 FLayout L;L.bFix=bFix;L.bSubstation=bSubstation;
 auto At=[](double X,double Z){return FVector(X,S47RoadTerrain::SurfaceY(X,Z),Z);};
 // New junctions replace the closest ordinary pole, rather than adding a crowded second row.
 TArray<double> Zs;
 // Wider spans reduce both poles and the four twelve-segment cable runs.
 // Keep the installed SARO source position and all authored service junctions.
 const double SaroSourceZ=-280+(S47RoadShape::Hash(-280,1)-.5)*4;
 for(int32 Z=-1900;Z<=3400;Z+=65)Zs.Add(Z+(S47RoadShape::Hash(Z,1)-.5)*4);
 for(double Z:{SaroSourceZ,190.0,380.0,622.0})
 {
  int32 Closest=0;for(int32 K=1;K<Zs.Num();++K)if(FMath::Abs(Zs[K]-Z)<FMath::Abs(Zs[Closest]-Z))Closest=K;
  Zs[Closest]=Z;
 }
 Zs.Sort();
 TArray<S47RoadTerrain::FHighwaySample> MainSamples;
 MainSamples.Reserve(Zs.Num());
 for(double Z:Zs)
 {
  const S47RoadTerrain::FHighwaySample H=S47RoadTerrain::HighwayAt(Z);
  L.Main.Add(At(H.CenterX+15.*H.NormalX,Z+15.*H.NormalZ));
  MainSamples.Add(H);
 }
 int32 SaroSource=0;
 for(int32 K=1;K<L.Main.Num();++K)if(FMath::Abs(L.Main[K].Z+281.4)<FMath::Abs(L.Main[SaroSource].Z+281.4))SaroSource=K;
 // Terminate the highway line before the antenna field. The previous north extension
 // crossed actual S02/S11 reflector triangles; the field uses its existing buried cable.
 L.Main.RemoveAt(0,SaroSource);MainSamples.RemoveAt(0,SaroSource);L.SaroSource=0;
 // This one natural-spaced highway stem stands on SARO's authored planar visitor ground.
 L.Main[0].Y=-.6+Lifted(bFix,L.Main[0].X,L.Main[0].Z);
 L.Spurs.Add({L.Main[0],FVector(27.6,-.6+Lifted(bFix,27.6,-281.4),-281.4)}); // one necessary SARO transformer pole
 L.Spurs.Add({At(15,190),At(75,190.72),At(135,191.44),At(195,192.16),At(255,192.88),At(315,193.60),At(375,194.32),At(435,195.04)});
 L.Spurs.Add({At(15,380),At(-13,380)}); // Motor Court service drop, clear of the highway
 if(bSubstation)L.Spurs.Add({At(15,622),At(-25,622),At(-65,622)});

 // The poles, what each is wired to, and where a run ends.
 auto Add=[&L](const FString& Id,const FVector& P,double Yaw,bool bSpur,double CenterZ=0){FPole Q;Q.Id=Id;Q.Foot=P;Q.Yaw=Yaw;Q.CenterZ=CenterZ;Q.bSpurMesh=bSpur;return L.Poles.Add(Q);};
 TArray<int32> MainIdx;
 for(int32 K=0;K<L.Main.Num();++K)MainIdx.Add(Add(FString::Printf(TEXT("main%02d(z %.0f)"),K,L.Main[K].Z),L.Main[K],MainSamples[K].YawDeg,false,Zs[K+SaroSource]));
 for(int32 K=0;K+1<MainIdx.Num();++K){++L.Poles[MainIdx[K]].Links;++L.Poles[MainIdx[K+1]].Links;}
 L.Poles[MainIdx[0]].SeatAllowed=TEXT("SARO's authored visitor ground (y -0.6), where the SARO tap turns off the line");
 L.Poles[MainIdx[0]].GuyAllowed=TEXT("a corner held by the SARO tap");
 TMap<int32,FVector> EndFrom;
 EndFrom.Add(MainIdx.Last(),L.Main.Num()>1?L.Main[L.Main.Num()-2]:L.Main.Last()-FVector(0,0,1));
 L.Poles[MainIdx.Last()].bEnd=true;
 auto MainAt=[&](const FVector& P)->int32{for(int32 K=0;K<L.Main.Num();++K)if(FMath::Abs(L.Main[K].X-P.X)<.01&&FMath::Abs(L.Main[K].Z-P.Z)<.01)return MainIdx[K];return INDEX_NONE;};
 for(int32 Si=0;Si<L.Spurs.Num();++Si)
 {
  const TArray<FVector>& S=L.Spurs[Si];
  int32 Prev=MainAt(S[0]);
  for(int32 K=1;K<S.Num();++K)
  {
   const int32 I=Add(FString::Printf(TEXT("spur%d:%d(%.0f %.0f)"),Si,K,S[K].X,S[K].Z),S[K],90,true);
   if(Prev!=INDEX_NONE)++L.Poles[Prev].Links;
   ++L.Poles[I].Links;Prev=I;
  }
  FPole& Last=L.Poles[Prev];
  const bool bSub=bSubstation&&Si==L.Spurs.Num()-1;
  if(bSub){++Last.Links;continue;}                     // its three phases go on to the substation's structure C
  Last.bEnd=true;EndFrom.Add(Prev,S[S.Num()-2]);
  if(Si==0)
  {
   ++Last.Links;                                     // the jumpers and the three-wire service to the annex
   Last.SeatAllowed=TEXT("SARO's authored visitor ground (y -0.6)");
   Last.GuyAllowed=TEXT("SARO's service pole, held by its service to the annex on SARO's own lot");
  }
  if(Si==2)++Last.Links;                             // the drop to the motel's roof
 }
 // The trafo lamp pole by the STATION 01 sign: one of the line's now, tapped off the nearest highway pole.
 if(bFix)
 {
  const FVector2D T=TrafoXZ();
  L.Trafo=At(T.X,T.Y);
  int32 Near=0;for(int32 K=1;K<L.Main.Num();++K)if(FVector2D::Distance(FVector2D(L.Main[K].X,L.Main[K].Z),T)<FVector2D::Distance(FVector2D(L.Main[Near].X,L.Main[Near].Z),T))Near=K;
  L.TrafoMain=Near;L.bTrafo=true;
  const int32 I=Add(TEXT("trafo-lamp(STATION 01 sign)"),L.Trafo,90,false);
  ++L.Poles[I].Links;++L.Poles[MainIdx[Near]].Links;
  L.Poles[I].bEnd=true;EndFrom.Add(I,L.Main[Near]);
  L.TapSpan=FVector2D::Distance(FVector2D(L.Main[Near].X,L.Main[Near].Z),T);L.TapSag=L.TapSpan*TapSagRatio;
  L.TapConductors=UE_ARRAY_COUNT(TapPorts);L.TapNeutrals=1;
 }
 // A dead end holds a down-guy, out along the line's pull and onto clear ground.
 if(bFix)
  for(const TPair<int32,FVector>& E:EndFrom)
  {
   FPole& P=L.Poles[E.Key];
   if(!P.GuyAllowed.IsEmpty())continue;
   const FVector2D Away=FVector2D(P.Foot.X-E.Value.X,P.Foot.Z-E.Value.Z).GetSafeNormal();
   for(const double Turn:{0.,20.,-20.,40.,-40.,60.,-60.})
   {
    const FVector2D D=Away.GetRotated(Turn),A=FVector2D(P.Foot.X,P.Foot.Z)+D*GuyLead,Mid=FVector2D(P.Foot.X,P.Foot.Z)+D*GuyLead*.5;
    if(!ClearOfWays(A.X,A.Y)||!ClearOfWays(Mid.X,Mid.Y))continue;
    FGuy G;G.Pole=E.Key;G.From=P.Foot+FVector(D.X*.14,Top-.35,D.Y*.14);G.Anchor=At(A.X,A.Y);
    P.Guy=L.Guys.Add(G);break;
   }
   if(P.Guy<0)P.GuyAllowed=TEXT("no clear ground for an anchor within 60 degrees of the line");
  }
 return L;
}

namespace
{
 // County E has no shared highway root. Retain the existing station tap and
 // annex service in SARO space, without projecting distant spans onto the new road.
 S47HighwayPower::FLayout LayoutForWorld(bool bCounty, bool bSubstation, bool bFix)
 {
  using namespace S47HighwayPower;
  FLayout Full=Layout(bSubstation,bFix);
  if(!bCounty)return Full;
  FLayout Site;
  Site.bFix=bFix;
  // Layout puts the main stems first and the SARO transformer first among the branches.
  const int32 Branch=Full.Main.Num();
  if(Full.SaroSource!=0||Full.Main.Num()<2||!Full.Poles.IsValidIndex(Branch)
     ||Full.Poles[0].bSpurMesh||Full.Poles[1].bSpurMesh
     ||Full.Spurs.IsEmpty()||Full.Spurs[0].Num()!=2
     ||!Full.Spurs[0][0].Equals(Full.Main[Full.SaroSource])
     ||!Full.Spurs[0][1].Equals(Full.Poles[Branch].Foot)||!Full.Poles[Branch].bSpurMesh)
  {
   UE_LOG(LogS47HighwayPower,Error,TEXT("SARO service layout inconsistent, keeping original components"));
   return Site;
  }
  // SaroSite and FleetParked require both local main stems plus the service drop.
  Site.Main.Append(Full.Main.GetData(),2);
  Site.Spurs.Add(Full.Spurs[0]);
  Site.Poles.Append(Full.Poles.GetData(),2);
  Site.Poles[1].bEnd=true;
  Site.Poles[1].Links=1;
  Site.Poles[1].Guy=INDEX_NONE;
  Site.Poles.Add(Full.Poles[Branch]);
  return Site;
 }

 // Poles, wires, insulators and guys of a layout into the line's four instanced batches (cleared first).
 void Draw(FBuilt& B,S47HighwayPower::FStatus& State)
 {
  using namespace S47HighwayPower;
  UHierarchicalInstancedStaticMeshComponent* Poles=B.Poles.Get(),*Branch=B.Branch.Get(),*Wires=B.Wires.Get(),*Glass=B.Glass.Get();
  if(!Poles||!Branch||!Wires||!Glass)return;
  const FLayout& L=B.L;
  for(UHierarchicalInstancedStaticMeshComponent* C:{Poles,Branch,Wires,Glass})C->ClearInstances();
  State.WireSegments=0;
  const double Sink=L.bFix?Bury:OldSink,Tall=L.bFix?Stretch():1.;
  for(const FPole& P:L.Poles)
   (P.bSpurMesh?Branch:Poles)->AddInstance(FTransform(FRotator(0,P.Yaw,0),S47Three::ToUE(P.Foot-FVector(0,Sink,0)),FVector(1,1,Tall)),false);
  auto Span=[&](const FVector& A,const FVector& Bv,double Sag)
  {
   if(B.bCurvedWire)
   {
    const FVector UA=S47Three::ToUE(A),UB=S47Three::ToUE(Bv),D=UB-UA;
    const float LenUE=float(D.Size());
    if(LenUE>1.f)
    {
     const FVector Mid=(A+Bv)*.5;
     const float Seed=float(FMath::Frac(FMath::Sin(Mid.X*12.9898+Mid.Z*78.233)*43758.5453));
     const int32 Idx=Wires->AddInstance(FTransform(FRotationMatrix::MakeFromZ(D/LenUE).ToQuat(),(UA+UB)*.5,FVector(1.15,1.15,LenUE/100.f)),false);
     Wires->SetCustomDataValue(Idx,0,float(Sag*100.0),false);
     Wires->SetCustomDataValue(Idx,1,Seed,false);
     ++State.WireSegments;
    }
    return;
   }
   FVector Prev=S47Three::ToUE(A);
   for(int32 K=1;K<=12;++K)
   {
    const double T=K/12.0;FVector P=FMath::Lerp(A,Bv,T);P.Y-=4*Sag*T*(1-T);
    const FVector Next=S47Three::ToUE(P),D=Next-Prev;
    Wires->AddInstance(FTransform(FRotationMatrix::MakeFromZ(D.GetSafeNormal()).ToQuat(),(Next+Prev)*.5,FVector(.022,.022,D.Size()/100.0)),false);
    Prev=Next;++State.WireSegments;
   }
  };
  auto Straight=[&](const FVector& A,const FVector& Bv,double Thick)
  {
   const FVector UA=S47Three::ToUE(A),UB=S47Three::ToUE(Bv),D=UB-UA;
   if(B.bCurvedWire)
   {
    const float LenUE=float(D.Size());
    if(LenUE>1.f)
    {
     const float ScaleXY=float(Thick/0.022);
     const int32 Idx=Wires->AddInstance(FTransform(FRotationMatrix::MakeFromZ(D/LenUE).ToQuat(),(UA+UB)*.5,FVector(ScaleXY,ScaleXY,LenUE/100.f)),false);
     Wires->SetCustomDataValue(Idx,0,0.f,false);
     Wires->SetCustomDataValue(Idx,1,-1.f,false);
     ++State.WireSegments;
    }
    return;
   }
   Wires->AddInstance(FTransform(FRotationMatrix::MakeFromZ(D.GetSafeNormal()).ToQuat(),(UA+UB)*.5,FVector(Thick,Thick,D.Size()/100.0)),false);
   ++State.WireSegments;
  };
  auto Len=[](const FVector& A,const FVector& Bv){return FVector2D::Distance(FVector2D(A.X,A.Z),FVector2D(Bv.X,Bv.Z));};
  const TArray<FVector>& Main=L.Main;
  for(int32 K=0;K+1<Main.Num();++K)
  {
   const double Sag=L.bFix?Len(Main[K],Main[K+1])*MainSagRatio:.85;
   const double Z0=K<L.Poles.Num()&&L.Poles[K].CenterZ!=0.?L.Poles[K].CenterZ:Main[K].Z;
   const double Z1=K+1<L.Poles.Num()&&L.Poles[K+1].CenterZ!=0.?L.Poles[K+1].CenterZ:Main[K+1].Z;
   const S47RoadTerrain::FHighwaySample H0=S47RoadTerrain::HighwayAt(Z0),H1=S47RoadTerrain::HighwayAt(Z1);
   for(double X:{-1.95,-.95,.95,1.95})Span(Main[K]+FVector(X*H0.NormalX,Top,X*H0.NormalZ),Main[K+1]+FVector(X*H1.NormalX,Top,X*H1.NormalZ),Sag);
   // the neutral under the crossarm, on the road's side of the poles
   if(L.bFix)Span(Main[K]+FVector(-NeutralSide*H0.NormalX,Top-NeutralDrop,-NeutralSide*H0.NormalZ),Main[K+1]+FVector(-NeutralSide*H1.NormalX,Top-NeutralDrop,-NeutralSide*H1.NormalZ),Len(Main[K],Main[K+1])*TapSagRatio);
  }
  const TArray<TArray<FVector>>& Spurs=L.Spurs;
  const bool bSubstation=L.bSubstation;
  for(int32 Si=0;Si<Spurs.Num();++Si)
  {
   const TArray<FVector>& S=Spurs[Si];const bool Sub=bSubstation&&Si==Spurs.Num()-1;
   const TArray<double> Ports=Sub?TArray<double>{-1.95,0,1.95}:TArray<double>{-1.95,1.95};
   for(int32 K=0;K+1<S.Num();++K)
    for(int32 Phase=0;Phase<Ports.Num();++Phase)
    {
     // A branch turns off the real main crossarm, not an unattached point beside it.
     const double MainPort=Sub&&Phase==1?.95:Ports[Phase];
     const FVector A=S[K]+(K==0?FVector(MainPort,Top,0):FVector(0,Top,Ports[Phase]));
     Span(A,S[K+1]+FVector(0,Top,Ports[Phase]),L.bFix?Len(S[K],S[K+1])*SpurSagRatio:.7);
    }
  }
  // Critic 8 November: the branch poles' arms ended bare where the wires met them. A pin insulator of old green glass under each
  // wire's end on every branch pole (the main poles' crossarms keep what their model has).
  for(int32 Si=0;Si<Spurs.Num();++Si)
  {
   const TArray<FVector>& S=Spurs[Si];const bool Sub=bSubstation&&Si==Spurs.Num()-1;
   for(int32 K=1;K<S.Num();++K)for(const double Port:Sub?TArray<double>{-1.95,0,1.95}:TArray<double>{-1.95,1.95})
    Glass->AddInstance(FTransform(FQuat::Identity,S47Three::ToUE(S[K]+FVector(0,Top-.075,Port)),FVector(.085,.085,.13)),false);
  }
  // Two short primary jumpers and a three-wire service to the existing annex weatherhead.
  const FVector Transformer=Spurs[0][1];
  const double Annex=Lifted(L.bFix,25.6,-289.14);
  Span(Transformer+FVector(0,Top,-1.95),Transformer+FVector(-.53,8.20,.16),.12);
  Span(Transformer+FVector(0,Top,1.95),Transformer+FVector(-.19,8.20,-.16),.12);
  for(double D:{-.06,0.,.06})Span(Transformer+FVector(-.36,7.70,D*3),FVector(25.6,3.55+Annex,-289.14+D),.28);
  // Preserve the original authored transformer branch; terminate its three phases exactly at C.
  if(bSubstation)
   for(int32 Phase=0;Phase<3;++Phase)
   {
    const double EndX=(Phase-1)*1.04,StartZ=(Phase-1)*1.95;
    Span(Spurs.Last().Last()+FVector(0,Top,StartZ),FVector(-110-EndX,7.798202+Lifted(L.bFix,-110-EndX,622),622),.75);
   }
  // The existing motel roof point is authoritative (Roadside.cpp RoofPoint), a two-wire drop.
  if(Spurs.IsValidIndex(2))
  {
   const auto& M=S47Geo::MOTEL_AT();
   for(double Offset:{-.12,.12})
   {
    const FVector Roof(-46.5+M.X+24,M.Y+3.01,31+M.Z-300+Offset);
    Span(Spurs[2][1]+FVector(0,Top,Offset),Roof+FVector(0,Lifted(L.bFix,Roof.X,Roof.Z),0),.35);
   }
  }
  // POLE-FIX: the trafo lamp pole's tap off the main crossarm (three conductors onto its own crossarm, turned across the tap) and a
  // neutral under them, pole body to pole body.
  if(L.bTrafo&&Main.IsValidIndex(L.TrafoMain))
  {
   const FVector& From=Main[L.TrafoMain];
   for(double Port:TapPorts)Span(From+FVector(Port,Top,0),L.Trafo+FVector(0,Top,Port),L.TapSag);
   const FVector2D Back=FVector2D(From.X-L.Trafo.X,From.Z-L.Trafo.Z).GetSafeNormal();
   Span(From+FVector(-NeutralSide,Top-NeutralDrop,0),L.Trafo+FVector(Back.X*NeutralSide,Top-NeutralDrop,Back.Y*NeutralSide),L.TapSag);
  }
  // POLE-FIX: a down-guy at each dead end: the wire from under the crossarm to a rod set in the ground, the rod's eye 35 cm out of it.
  for(const FGuy& G:L.Guys)
  {
   const FVector U=(G.Anchor-G.From).GetSafeNormal(),Eye=G.Anchor-U*.35;
   Straight(G.From,Eye,.016);
   Straight(Eye,G.Anchor+U*.5,.03);
  }
  for(UHierarchicalInstancedStaticMeshComponent* C:{Poles,Branch,Wires,Glass})C->BuildTreeIfOutdated(false,true);
  State.bTrafoPole=L.bTrafo;State.Guys=L.Guys.Num();++State.Seats;
 }
}

S47HighwayPower::FStatus S47HighwayPower::Status(const AS47Web* W) {return Results.FindRef(W);}

void AS47Web::BuildHighwayPower()
{
 if(FParse::Param(FCommandLine::Get(),TEXT("S47HighwayPowerOff"))||FParse::Param(FCommandLine::Get(),TEXT("S47PropsOff")))return;
 if(S47HighwayPower::Status(this).bReady)return;
 S47HighwayPower::FStatus State;
 const bool bCounty=S47CountyMap::IsCountyE(GetWorld());
 const int32 Parent=Handle(bCounty?TEXT("ext.group"):TEXT("world.legs.road.area.group"));
 const FVector StationOffset(-S47Geo::SARO_IN_ROAD.X,0,-S47Geo::SARO_IN_ROAD.Z);
 UStaticMesh* MainMesh=LoadObject<UStaticMesh>(nullptr,Pole1);
 UStaticMesh* SpurMesh=LoadObject<UStaticMesh>(nullptr,Pole2);
 UStaticMesh* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 UMaterialInterface* WireBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 UStaticMesh* WireSpanMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Signal47/Meshes/SM_S47_PowerWireSpan.SM_S47_PowerWireSpan"),nullptr,LOAD_NoWarn|LOAD_Quiet);
 UMaterialInterface* WireWindAsset=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Signal47/Materials/M_S47_PowerWireWind.M_S47_PowerWireWind"),nullptr,LOAD_NoWarn|LOAD_Quiet);
 const bool bCurvedWire=WireSpanMesh!=nullptr&&WireWindAsset!=nullptr;
 if(!Nodes.IsValidIndex(Parent)||!MainMesh||!SpurMesh||!Cylinder||!WireBase)return;
 TArray<int32> Hide;
 TArray<FWirePatch> Patches;
 UInstancedStaticMeshComponent* OutsideWires=nullptr;TArray<int32> OutsidePower;
 int32 OldMainNodes=0;
 TArray<FVector> OldFeet;
 for(int32 I=0;I<Nodes.Num();++I)
 {
  const FS47WebNode& N=Nodes[I];
  if(N.Geo==666||N.Geo==877)
  {
   UInstancedStaticMeshComponent* C=Cast<UInstancedStaticMeshComponent>(N.Comp.Get());
   const int32 Expected=N.Geo==666?19:125;
   if(!C||C->GetInstanceCount()!=Expected||!C->GetStaticMesh()||C->GetStaticMesh()->GetNumTriangles(0)!=156)return;
   for(int32 K=0;K<C->GetInstanceCount();++K)
   {
    FTransform T;C->GetInstanceTransform(K,T,false);FVector P=S47Three::ToThree(T.GetLocation());
    // Source instance transforms are road-local for both copies, independent of parent.
    if(!OldFeet.ContainsByPredicate([&](const FVector& V){return FMath::Abs(V.X-P.X)<.01&&FMath::Abs(V.Z-P.Z)<.01;}))OldFeet.Add(P);
   }
   Hide.Add(I);++OldMainNodes;
  }
  if(N.Geo==684||N.Geo==918)
  {
   FWirePatch P;
   if(!MakeWirePatch(this,Cast<UStaticMeshComponent>(N.Comp.Get()),N.Geo==684?7776:46992,P))
   { UE_LOG(LogS47HighwayPower,Warning,TEXT("S47: highway power preserved legacy line: CPU-ready exact wire mesh g%d required"),N.Geo);return; }
   Patches.Add(P);
  }
  if(N.Name==TEXT("props:powerline")||N.Name==TEXT("props:spur"))Hide.Add(I);
  if(N.Name==TEXT("props:powerline_wires"))
  {
   // BuildRows shares ONE wire ISM across this file, including both ranch fences.
   OutsideWires=Cast<UInstancedStaticMeshComponent>(N.Comp.Get());if(!OutsideWires)return;
   for(int32 K=0;K<OutsideWires->GetInstanceCount();++K)
   {
    FTransform T;OutsideWires->GetInstanceTransform(K,T,true);
    const FVector Site=S47Three::ToThree(T.GetLocation());
    if(Site.Y-S47RoadTerrain::SurfaceY(Site.X+24,Site.Z-300)>6)OutsidePower.Add(K);
   }
   // The obsolete decorative fence rows may be absent. Accept the exact
   // power-only batch too; never retire arbitrary low wires as overhead cable.
   const int32 FenceSegments=OutsideWires->GetInstanceCount()-OutsidePower.Num();
   if(OutsidePower.Num()<500||OutsidePower.Num()>1000||(FenceSegments!=0&&FenceSegments<500))return;
  }
 }
 if(OldMainNodes!=2||Patches.Num()!=2)return;
 // POLE-FIX-20261124: the poles, wires and guys come from one layout (S47HighwayPower::Layout), drawn again when the land changes.
 const bool bSubstation=Nodes.ContainsByPredicate([](const FS47WebNode& N){return N.Name==TEXT("prop:substationSitePole_C");});
 const bool bFix=S47HighwayPower::PoleFixWanted();
 FBuilt Line;Line.L=LayoutForWorld(bCounty,bSubstation,bFix);
 if(Line.L.Main.IsEmpty()||!Nodes[Parent].Comp.IsValid())return;
 const TArray<FVector> Main=Line.L.Main; // (a copy: Line goes into Built below)

 // Prepare every component before changing any old visibility or movement data.
 auto Batch=[&](UStaticMesh* Mesh,const TCHAR* Name,bool bWire)->UHierarchicalInstancedStaticMeshComponent*
 {
  auto* C=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,Name);
  C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCastShadow(!bWire);
  C->SetCollisionEnabled(bWire?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
  C->SetCollisionResponseToAllChannels(ECR_Ignore);if(!bWire)C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  C->SetCullDistances(140000,170000);C->bAutoRebuildTreeOnInstanceChanges=false;
  C->RegisterComponent();C->AttachToComponent(Nodes[Parent].Comp.Get(),FAttachmentTransformRules::KeepWorldTransform);
  C->SetWorldTransform(FTransform(S47Three::ToUE(bCounty?StationOffset:RoadOrigin)));return C;
 };
 auto* Poles=Batch(MainMesh,TEXT("HighwayPowerMain"),false);
 auto* Branch=Batch(SpurMesh,TEXT("HighwayPowerSpurs"),false);
 auto* Wires=Batch(bCurvedWire?WireSpanMesh:Cylinder,TEXT("HighwayPowerWires"),true);
 if(bCurvedWire)
 {
  Wires->SetNumCustomDataFloats(2);
  Wires->SetBoundsScale(3.5f);
  Wires->SetMaterial(0,WireWindAsset);
 }
 else
 {
  UMaterialInstanceDynamic* WireMat=UMaterialInstanceDynamic::Create(WireBase,this);
  WireMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.016f,.015f,.013f));Wires->SetMaterial(0,WireMat);
 }
 auto* Glass=Batch(Cylinder,TEXT("HighwayPowerInsulators"),true);
 UMaterialInstanceDynamic* GlassMat=UMaterialInstanceDynamic::Create(WireBase,this);
 GlassMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.16f,.27f,.24f));GlassMat->SetScalarParameterValue(TEXT("Roughness"),.15f);Glass->SetMaterial(0,GlassMat);
 Line.Poles=Poles;Line.Branch=Branch;Line.Wires=Wires;Line.Glass=Glass;Line.bCurvedWire=bCurvedWire;
 Draw(Line,State);
 State.bPoleFix=bFix;
 TArray<FVector> Feet;
 for(const S47HighwayPower::FPole& P:Line.L.Poles)Feet.Add(P.Foot);
 if(bFix&&!bCounty)
 {
  // What the fix changed, named in the log: the trafo lamp pole was set at y -1 by hand (its ray found nothing in 0.9.203's log).
  const FVector2D T=S47HighwayPower::TrafoXZ();
  UE_LOG(LogS47HighwayPower,Display,TEXT("S47: pole fix: %d poles seated %.1f m deep on the land (crossarm %.2f m over it); the trafo lamp pole at (%.1f %.1f) on y %.3f (it stood at -1.000 by hand: %+.0f cm), tapped off main z %.0f over %.1f m (sag %.2f m), %d down-guys"),
   Line.L.Poles.Num(),S47HighwayPower::Bury,S47HighwayPower::Top,T.X,T.Y,Line.L.Trafo.Y,(-1.-Line.L.Trafo.Y)*100,Line.L.Main.IsValidIndex(Line.L.TrafoMain)?Line.L.Main[Line.L.TrafoMain].Z:0.,Line.L.TapSpan,Line.L.TapSag,Line.L.Guys.Num());
  for(const S47HighwayPower::FPole& P:Line.L.Poles)if(P.bEnd)
   UE_LOG(LogS47HighwayPower,Display,TEXT("S47: pole fix: dead end %s: %s"),*P.Id,P.Guy>=0?TEXT("down-guy"):*P.GuyAllowed);
 }
 const int32 SpurPoles=Line.L.Poles.FilterByPredicate([](const S47HighwayPower::FPole& P){return P.bSpurMesh;}).Num();
 Built.Add(this,MoveTemp(Line));
 // All source checks succeeded; commit meshes, components and stem collisions together.
 for(const FWirePatch& P:Patches)
 {
  P.Mesh->InitResources();TArray<UMaterialInterface*> Materials=P.Comp->GetMaterials();
  P.Comp->SetStaticMesh(P.Mesh);P.Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  for(int32 I=0;I<Materials.Num();++I)P.Comp->SetMaterial(I,Materials[I]);
  State.RemovedOverheadTriangles+=P.Removed;State.PreservedWireTriangles+=P.Kept;
 }
 if(OutsideWires)
 {
  State.RemovedOutsidePowerSegments=OutsidePower.Num();
  State.PreservedOutsideFenceSegments=OutsideWires->GetInstanceCount()-OutsidePower.Num();
  OutsideWires->RemoveInstances(OutsidePower);
 }
 for(int32 I:Hide) {SetVisible(I,false);if(auto* C=Cast<UPrimitiveComponent>(Nodes[I].Comp.Get()))C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
 AdoptNode(Poles,Parent,TEXT("highway:power:main"));AdoptNode(Branch,Parent,TEXT("highway:power:spurs"));AdoptNode(Wires,Parent,TEXT("highway:power:wires"));AdoptNode(Glass,Parent,TEXT("highway:power:insulators"));
 // Match exact old small stem footprints, not signs, fences, trees, wreck or whole row AABBs.
 for(const FString& Area:{FString(TEXT("saro")),FString(TEXT("road"))})
 {
  const FVector Offset=Area==TEXT("saro")?StationOffset:RoadOrigin;
  TArray<FS47Rect>& Cs=CollidersMutable(Area);
  State.RemovedWalkBlocks+=Cs.RemoveAll([&](const FS47Rect& R){return OldFoot(R,OldFeet,Offset);});
  for(const FVector& P:Feet)
  {
   if(Area==TEXT("saro")&&(P.Z<-316||P.Z>485))continue;
   FS47Rect R;R.MinX=P.X+Offset.X-StemHalf;R.MaxX=P.X+Offset.X+StemHalf;R.MinZ=P.Z+Offset.Z-StemHalf;R.MaxZ=P.Z+Offset.Z+StemHalf;R.Id=TEXT("highway:power:stem");Cs.Add(R);
  }
  const TSharedPtr<FJsonObject>* Legs=nullptr,*Leg=nullptr;const TArray<TSharedPtr<FJsonValue>>* Obstacles=nullptr;
  if(!Drive.IsValid()||!Drive->TryGetObjectField(TEXT("legs"),Legs)||!(*Legs)->TryGetObjectField(Area,Leg)||!(*Leg)->TryGetArrayField(TEXT("obstacles"),Obstacles))continue;
  TArray<TSharedPtr<FJsonValue>> Kept;
  for(const auto& Value:*Obstacles)
  {
   const auto& A=Value->AsArray();bool Old=false;
   if(A.Num()==3&&FMath::Abs(A[2]->AsNumber()-.3)<.001)
    Old=OldFeet.ContainsByPredicate([&](const FVector& P){return FMath::Abs(P.X+Offset.X-A[0]->AsNumber())<.025&&FMath::Abs(P.Z+Offset.Z-A[1]->AsNumber())<.025;});
   if(A.Num()==4)
   {
    FS47Rect R;R.MinX=A[0]->AsNumber();R.MaxX=A[1]->AsNumber();R.MinZ=A[2]->AsNumber();R.MaxZ=A[3]->AsNumber();Old=OldFoot(R,OldFeet,Offset);
   }
   if(Old)++State.RemovedDriveBlocks;else Kept.Add(Value);
  }
  for(const FVector& P:Feet)
  {
   if(Area==TEXT("saro")&&(P.Z<-316||P.Z>485))continue;
   Kept.Add(MakeShared<FJsonValueArray>(TArray<TSharedPtr<FJsonValue>>{MakeShared<FJsonValueNumber>(P.X+Offset.X),MakeShared<FJsonValueNumber>(P.Z+Offset.Z),MakeShared<FJsonValueNumber>(StemHalf)}));
  }
  (*Leg)->SetArrayField(TEXT("obstacles"),Kept);
 }
 State.bReady=true;State.MainPoles=Main.Num();State.SpurPoles=SpurPoles;
 for(const FVector& P:Main)if(FMath::Square(P.X-24)+FMath::Square(P.Z+300)<=10000)++State.SaroMainWithin100m;
 State.SaroServicePoles=1;State.SaroTotalWithin100m=State.SaroMainWithin100m+1;Results.Add(this,State);
 UE_LOG(LogS47HighwayPower,Display,TEXT("S47: SARO utility layout mainWithin100m=%d service=%d totalWithin100m=%d naturalSourceSite=-9,%.6f sourceGround=-.600 serviceSite=3.6,18.6; legacy Grounds stems retired only by complete SaroSite kit"),State.SaroMainWithin100m,State.SaroServicePoles,State.SaroTotalWithin100m,Main[0].Z+300);
 UE_LOG(LogS47HighwayPower,Display,TEXT("S47: highway power ready main=%d spur=%d wireSegments=%d oldOverheadTriangles=%d preservedFenceTriangles=%d removedWalkStems=%d removedDriveStems=%d outsidePowerSegments=%d outsideFenceSegments=%d; canonical roadX15, wreck/fences/substation preserved"),State.MainPoles,State.SpurPoles,State.WireSegments,State.RemovedOverheadTriangles,State.PreservedWireTriangles,State.RemovedWalkBlocks,State.RemovedDriveBlocks,State.RemovedOutsidePowerSegments,State.PreservedOutsideFenceSegments);
}

static int32 SyncStemObstacles(TArray<FS47Obstacle>& Obstacles,const FString& Area,const FVector& Offset,const TArray<FVector>& MatchOldFeet,const TArray<FVector>& NewFeet)
{
 TArray<FS47Obstacle> Wanted;
 Wanted.Reserve(NewFeet.Num());
 for(const FVector& P:NewFeet)
 {
  if(Area==TEXT("saro")&&(P.Z<-316||P.Z>485))continue;
  Wanted.Add(FS47Obstacle::Circle(P.X+Offset.X,P.Z+Offset.Z,StemHalf));
 }
 const auto MatchesOld=[&](const FS47Obstacle& O)
 {
  if(O.bCircle)
  {
   if(FMath::Abs(O.R-.3)>=.002&&FMath::Abs(O.R-StemHalf)>=.002)return false;
   return MatchOldFeet.ContainsByPredicate([&](const FVector& P){return FMath::Abs(P.X+Offset.X-O.X)<.05&&FMath::Abs(P.Z+Offset.Z-O.Z)<.05;});
  }
  FS47Rect R;R.MinX=O.MinX;R.MaxX=O.MaxX;R.MinZ=O.MinZ;R.MaxZ=O.MaxZ;
  return OldFoot(R,MatchOldFeet,Offset);
 };
 int32 Removed=0,Next=0;
 for(int32 I=0;I<Obstacles.Num();++I)
 {
  if(!MatchesOld(Obstacles[I]))continue;
  ++Removed;
  if(Next<Wanted.Num())Obstacles[I]=Wanted[Next++];
  else Obstacles[I]=FS47Obstacle::Box(1e9,1e9+.01,1e9,1e9+.01);
 }
 for(;Next<Wanted.Num();++Next)Obstacles.Add(Wanted[Next]);
 return Removed;
}

void SyncStemColliders(AS47Web* W,const TArray<FVector>& MatchOldFeet,const TArray<FVector>& NewFeet,int32* OutRemovedWalk=nullptr,int32* OutRemovedDrive=nullptr)
{
 if(!W)return;
 US47Main* Main=US47Main::Get(W);
 US47World* World=Main&&Main->Web.Get()==W?Main->World.Get():nullptr;
 for(const FString& Area:{FString(TEXT("saro")),FString(TEXT("road"))})
 {
  const FVector Offset=Area==TEXT("saro")?FVector(-24,0,300):RoadOrigin;
  TArray<FS47Rect>& Cs=W->CollidersMutable(Area);
  const int32 RemovedW=Cs.RemoveAll([&](const FS47Rect& R){return R.Id==TEXT("highway:power:stem")||OldFoot(R,MatchOldFeet,Offset);});
  if(OutRemovedWalk)*OutRemovedWalk+=RemovedW;
  for(const FVector& P:NewFeet)
  {
   if(Area==TEXT("saro")&&(P.Z<-316||P.Z>485))continue;
   FS47Rect R;R.MinX=P.X+Offset.X-StemHalf;R.MaxX=P.X+Offset.X+StemHalf;R.MinZ=P.Z+Offset.Z-StemHalf;R.MaxZ=P.Z+Offset.Z+StemHalf;R.Id=TEXT("highway:power:stem");Cs.Add(R);
  }
  // EnsureLegs copies DriveData once before Freeform's living-road Reseat; keep the live leg's Obstacles in sync too.
  if(World)if(IS47DriveArea* LiveLeg=World->LegArea(Area))
  {
   const int32 RemovedLive=SyncStemObstacles(LiveLeg->Obstacles,Area,Offset,MatchOldFeet,NewFeet);
   if(OutRemovedDrive)*OutRemovedDrive+=RemovedLive;
  }
  const TSharedPtr<FJsonObject>* Legs=nullptr,*Leg=nullptr;const TArray<TSharedPtr<FJsonValue>>* Obstacles=nullptr;
  if(!W->DriveData().IsValid()||!W->DriveData()->TryGetObjectField(TEXT("legs"),Legs)||!(*Legs)->TryGetObjectField(Area,Leg)||!(*Leg)->TryGetArrayField(TEXT("obstacles"),Obstacles))continue;
  TArray<TSharedPtr<FJsonValue>> Kept;
  for(const auto& Value:*Obstacles)
  {
   const auto& A=Value->AsArray();bool bOld=false;
   if(A.Num()==3&&(FMath::Abs(A[2]->AsNumber()-.3)<.002||FMath::Abs(A[2]->AsNumber()-StemHalf)<.002))
    bOld=MatchOldFeet.ContainsByPredicate([&](const FVector& P){return FMath::Abs(P.X+Offset.X-A[0]->AsNumber())<.05&&FMath::Abs(P.Z+Offset.Z-A[1]->AsNumber())<.05;});
   if(A.Num()==4)
   {
    FS47Rect R;R.MinX=A[0]->AsNumber();R.MaxX=A[1]->AsNumber();R.MinZ=A[2]->AsNumber();R.MaxZ=A[3]->AsNumber();bOld=OldFoot(R,MatchOldFeet,Offset);
   }
   if(bOld){if(OutRemovedDrive)++(*OutRemovedDrive);}else Kept.Add(Value);
  }
  for(const FVector& P:NewFeet)
  {
   if(Area==TEXT("saro")&&(P.Z<-316||P.Z>485))continue;
   Kept.Add(MakeShared<FJsonValueArray>(TArray<TSharedPtr<FJsonValue>>{MakeShared<FJsonValueNumber>(P.X+Offset.X),MakeShared<FJsonValueNumber>(P.Z+Offset.Z),MakeShared<FJsonValueNumber>(StemHalf)}));
  }
  (*Leg)->SetArrayField(TEXT("obstacles"),Kept);
 }
}

// ---------- POLE-FIX-20261124: seated again with the land, found, measured, checked ----------
bool S47HighwayPower::Reseats(const AS47Web* W){const FBuilt* B=Built.Find(W);return B&&B->L.bFix;}
void S47HighwayPower::Reseat(AS47Web* W)
{
 FBuilt* B=Built.Find(W);if(!B||!B->L.bFix)return;
 FLayout L=LayoutForWorld(S47CountyMap::IsCountyE(W->GetWorld()),B->L.bSubstation,true);
 if(L.Poles.Num()!=B->L.Poles.Num())return;
 double Most=0;
 for(int32 I=0;I<L.Poles.Num();++I)Most=FMath::Max(Most,FVector::Distance(L.Poles[I].Foot,B->L.Poles[I].Foot));
 if(Most<.002)return;
 TArray<FVector> OldFeet,NewFeet;
 OldFeet.Reserve(B->L.Poles.Num());NewFeet.Reserve(L.Poles.Num());
 for(const FPole& P:B->L.Poles)OldFeet.Add(P.Foot);
 for(const FPole& P:L.Poles)NewFeet.Add(P.Foot);
 SyncStemColliders(W,OldFeet,NewFeet);
 B->L=MoveTemp(L);
 FStatus& State=Results.FindOrAdd(W);Draw(*B,State);
 UE_LOG(LogS47HighwayPower,Display,TEXT("S47: pole fix: the line seated again on the land as it is now (relief %s): %d poles, the most one moved %.2f m, %d wire segments"),S47Relief::Active()?TEXT("on"):TEXT("off"),B->L.Poles.Num(),Most,State.WireSegments);
}
bool S47HighwayPower::PoleFootNear(const AS47Web* W,double X,double Z,double Within,FVector& Foot)
{
 const FBuilt* B=Built.Find(W);if(!B||!B->L.bFix)return false;
 double Best=Within;bool bFound=false;
 for(const FPole& P:B->L.Poles)
 {
  const double D=FVector2D::Distance(FVector2D(P.Foot.X,P.Foot.Z),FVector2D(X,Z));
  if(D<=Best){Best=D;Foot=P.Foot;bFound=true;}
 }
 return bFound;
}
TArray<S47HighwayPower::FPole> S47HighwayPower::BuiltPoles(const AS47Web* W){const FBuilt* B=Built.Find(W);return B?B->L.Poles:TArray<FPole>();}
bool S47HighwayPower::AuditLive(AS47Web* W,TArray<FString>& Lines)
{
 FBuilt* B=Built.Find(W);
 if(!B||!B->Poles.IsValid()||!B->Branch.IsValid()||!W->GetWorld()){Lines.Add(TEXT("FAIL pole seat (live): the roadside line is not built"));return false;}
 const double Sink=B->L.bFix?Bury:OldSink;
 int32 Measured=0,Unmeasured=0,Off=0;bool Good=true;
 for(const FPole& P:B->L.Poles)
 {
  UHierarchicalInstancedStaticMeshComponent* C=(P.bSpurMesh?B->Branch:B->Poles).Get();
  // where the pole comes out of the ground, in the world as the area has it now
  const FVector At=C->GetComponentTransform().TransformPosition(S47Three::ToUE(P.Foot));
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PoleSeat),true);
  for(const auto& Mine:{B->Poles,B->Branch,B->Wires,B->Glass})if(Mine.IsValid())Q.AddIgnoredComponent(Mine.Get());
  auto IsBakedPower=[&](const UPrimitiveComponent* HitComp)
  {
   if(!HitComp||!W->HasBakedTerrainRoads())return false;
   const FString OwnerName=GetNameSafe(HitComp->GetOwner());
   const FString CompName=HitComp->GetName();
   if(OwnerName.Contains(TEXT("HighwayPower"))||CompName.Contains(TEXT("HighwayPower"))||OwnerName.Contains(TEXT("PowerLines"))||OwnerName.Contains(TEXT("S47PowerPole")))return true;
   const auto* HitStatic=Cast<UStaticMeshComponent>(HitComp);
   const UStaticMesh* HitMesh=HitStatic?HitStatic->GetStaticMesh():nullptr;
   if(!HitMesh)return false;
   const FString MeshPath=HitMesh->GetPathName();
   return MeshPath.Contains(TEXT("telephone_poles_"))||MeshPath.Contains(TEXT("SM_S47_PowerWireSpan"))||MeshPath.Contains(TEXT("S47PowerPole"))
    ||MeshPath.Contains(TEXT("PowerLines"))||(MeshPath.Contains(TEXT("/Baked/"))&&MeshPath.Contains(TEXT("Power")));
  };
  FHitResult Hit;bool bHit=false;
  for(int32 Try=0;Try<8&&!bHit;++Try)
  {
   if(!W->GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(0,0,300),At-FVector(0,0,600),ECC_Visibility,Q))break;
   if(Hit.GetComponent()&&(W->OutOfArea(Hit.GetComponent())||IsBakedPower(Hit.GetComponent()))){Q.AddIgnoredComponent(Hit.GetComponent());continue;}
   bHit=true;
  }
  if(!bHit){++Unmeasured;continue;}
  ++Measured;
  const double Gap=(At.Z-Hit.ImpactPoint.Z)/100.; // + : the pole meets the air over the ground
  const bool bOk=!P.SeatAllowed.IsEmpty()||FMath::Abs(Gap)<=.05;
  const bool bShow=!bOk||P.Id.StartsWith(TEXT("trafo"));
  if(!bOk)++Off;
  if(bShow)Lines.Add(FString::Printf(TEXT("%s pole seat (live): %s meets the drawn ground (%s) %+.1f cm off it, its bottom set %.1f m under its foot%s"),bOk?TEXT("PASS"):TEXT("FAIL"),*P.Id,*GetNameSafe(Hit.GetComponent()),Gap*100,Sink,P.SeatAllowed.IsEmpty()?TEXT(""):*(TEXT(" (allowed: ")+P.SeatAllowed+TEXT(")"))));
  Good&=bOk;
 }
 // The substation site's three Blender poles (Config/Props/substationsite.json, "ground": false) carry their own wires and guys and
 // the line's spur ends on C: they are not moved, only measured here (pivot at the foot).
 for(int32 I=0;I<W->PartCount();++I)
 {
  const FS47WebNode* N=W->Node(I);
  if(!N||!N->Name.StartsWith(TEXT("prop:substationSitePole_")))continue;
  const USceneComponent* S=N->Comp.Get();if(!S)continue;
  const FVector At=S->GetComponentLocation();
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PoleSeatSub),true);
  if(const UPrimitiveComponent* Prim=Cast<UPrimitiveComponent>(S))Q.AddIgnoredComponent(Prim);
  FHitResult Hit;
  if(W->GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(0,0,300),At-FVector(0,0,600),ECC_Visibility,Q))
   Lines.Add(FString::Printf(TEXT("INFO pole seat (live): %s (authored, not moved) meets %s %+.1f cm off it"),*N->Name,*GetNameSafe(Hit.GetComponent()),(At.Z-Hit.ImpactPoint.Z)));
 }
 Lines.Add(FString::Printf(TEXT("%s pole seat (live): %d of %d poles measured against the drawn ground under them (%d not under this area's ground), %d more than 5 cm off it; s47.look.PoleFix %d at build"),Off==0?TEXT("PASS"):TEXT("FAIL"),Measured,B->L.Poles.Num(),Unmeasured,Off,B->L.bFix?1:0));
 return Good;
}

bool S47HighwayPower::SelfTest(TArray<FString>& Lines)
{
 bool Good=true;
 auto C=[&](bool Ok,const FString& Text){Lines.Add(FString(Ok?TEXT("PASS "):TEXT("FAIL "))+TEXT("pole fix: ")+Text);Good&=Ok;};
 S47Relief::FSuspend Flat; // the fixtures on the flat land the world is built on; the relief is put on below for its own check
 auto Check=[&](const FLayout& L,const TCHAR* Land)
 {
  int32 Seated=0,Buried=0,Linked=0,Insulated=0,Ends=0,Guyed=0,Clear=0;
  FString Worst;
  for(const FPole& P:L.Poles)
  {
   const double Ground=S47RoadTerrain::SurfaceY(P.Foot.X,P.Foot.Z);
   if(P.SeatAllowed.IsEmpty()&&FMath::Abs(P.Foot.Y-Ground)>.05&&Worst.IsEmpty())Worst=FString::Printf(TEXT("%s %+.1f cm"),*P.Id,(P.Foot.Y-Ground)*100);
   Seated+=(!P.SeatAllowed.IsEmpty()||FMath::Abs(P.Foot.Y-Ground)<=.05)?1:0;
   const double Base=P.Foot.Y-Bury,Arm=Base+Stretch()*(Top+OldSink);
   Buried+=(P.Foot.Y-Base>=1.4&&FMath::Abs(Arm-(P.Foot.Y+Top))<.001)?1:0;
   if(P.bInsulators){++Insulated;Linked+=P.Links>=1?1:0;}
   if(P.bEnd){++Ends;Guyed+=(P.Guy>=0||!P.GuyAllowed.IsEmpty())?1:0;}
  }
  for(const FGuy& G:L.Guys)
  {
   const double Lead=FVector2D::Distance(FVector2D(G.From.X,G.From.Z),FVector2D(G.Anchor.X,G.Anchor.Z));
   Clear+=(ClearOfWays(G.Anchor.X,G.Anchor.Z)&&FMath::Abs(G.Anchor.Y-S47RoadTerrain::SurfaceY(G.Anchor.X,G.Anchor.Z))<=.05&&Lead>4.5&&Lead<7.5&&G.From.Y>G.Anchor.Y+5)?1:0;
  }
  const int32 N=L.Poles.Num();
  C(N>60&&Seated==N,FString::Printf(TEXT("%s, substation %d: every pole's foot within 5 cm of the land under it or allowed (SARO's lot): %d of %d%s"),Land,L.bSubstation?1:0,Seated,N,Worst.IsEmpty()?TEXT(""):*(TEXT("; first off: ")+Worst)));
  C(Buried==N,FString::Printf(TEXT("%s: every pole's bottom %.1f m in the ground, the crossarm %.2f m over it (stretch %.3f)"),Land,Bury,Top,Stretch()));
  C(Insulated==N&&Linked==Insulated,FString::Printf(TEXT("%s: every pole with insulators has a span to another (%d of %d)"),Land,Linked,Insulated));
  C(Ends>=4&&Guyed==Ends&&Clear==L.Guys.Num()&&L.Guys.Num()>=4,FString::Printf(TEXT("%s: every dead end of a run holds a down-guy or is allowed (%d of %d, %d guys, %d anchored on clear ground 4.5-7.5 m out)"),Land,Guyed,Ends,L.Guys.Num(),Clear));
  const FPole* T=L.Poles.FindByPredicate([](const FPole& P){return P.Id.StartsWith(TEXT("trafo"));});
  const double ToSign=T?FVector2D::Distance(FVector2D(T->Foot.X,T->Foot.Z),StationSign):1e9;
  C(L.bTrafo&&T&&ToSign<6&&T->Links>=1&&T->Guy>=0&&L.TapConductors==3&&L.TapNeutrals==1&&L.TapSag>=L.TapSpan*.015&&L.TapSag<=L.TapSpan*.03&&L.TapSpan>10&&L.TapSpan<40,
   FString::Printf(TEXT("%s: the trafo lamp pole %.1f m from the STATION 01 sign is tapped off main z %.0f: %d conductors and %d neutral over %.1f m, sag %.2f m (%.1f%%), a down-guy at its end"),Land,ToSign,L.Main.IsValidIndex(L.TrafoMain)?L.Main[L.TrafoMain].Z:0.,L.TapConductors,L.TapNeutrals,L.TapSpan,L.TapSag,L.TapSpan>0?L.TapSag/L.TapSpan*100:0.));
 };
 const FLayout Now=Layout(true,true);
 Check(Now,TEXT("flat land"));
 Check(Layout(false,true),TEXT("flat land"));
 {
  const FLayout Old=Layout(true,false);
  C(Old.Main.Num()==Now.Main.Num()&&!Old.bTrafo&&Old.Guys.Num()==0&&Old.Poles.Num()+1==Now.Poles.Num(),FString::Printf(TEXT("s47.look.PoleFix 0 gives the line as it was: %d main poles, %d poles, no trafo pole of the line's, no guys"),Old.Main.Num(),Old.Poles.Num()));
  bool bSameXZ=Old.Main.Num()==Now.Main.Num();
  for(int32 K=0;bSameXZ&&K<Old.Main.Num();++K)bSameXZ=FMath::Abs(Old.Main[K].X-Now.Main[K].X)<1e-6&&FMath::Abs(Old.Main[K].Z-Now.Main[K].Z)<1e-6&&FMath::Abs(Old.Main[K].Y-Now.Main[K].Y)<1e-6;
  C(bSameXZ,TEXT("on the flat land the fix keeps every main pole where it stood (only the depth of its foot changes)"));
 }
 // Before the fix: where each pole met the ground, against the land it stands on in Freeform (relief on). The highway ISMs were built
 // on the flat land and lifted by the relief table under them; the trafo lamp pole stood at y -1 by hand and was never lifted.
 {
  const FLayout Old=Layout(true,false);
  TArray<double> FlatGround;for(const FPole& P:Old.Poles)FlatGround.Add(P.Foot.Y);
  const double TrafoFlat=S47RoadTerrain::SurfaceY(TrafoXZ().X,TrafoXZ().Y);
  Lines.Add(FString::Printf(TEXT("INFO pole fix: before, on the flat land: the trafo lamp pole (STATION 01 sign) met the air at y -1.000 over ground %.3f: %+.0f cm (its bottom end at that height, nothing in the ground)"),TrafoFlat,(-1.-TrafoFlat)*100));
  if(S47Relief::Ready())
  {
   S47Relief::SetActive(true);
   TArray<FString> Floating;int32 Over=0,Under=0;double Most=0;
   for(int32 I=0;I<Old.Poles.Num();++I)
   {
    const FPole& P=Old.Poles[I];
    const double Was=FlatGround[I]+(P.SeatAllowed.IsEmpty()?S47Relief::Sample(P.Foot.X,P.Foot.Z):0),Ground=S47RoadTerrain::SurfaceY(P.Foot.X,P.Foot.Z),Gap=Was-Ground;
    if(!P.SeatAllowed.IsEmpty())continue;
    if(Gap>.05){++Over;Most=FMath::Max(Most,Gap);if(Floating.Num()<16)Floating.Add(FString::Printf(TEXT("%s %+.0f cm%s"),*P.Id,Gap*100,Gap>OldSink?TEXT(" (bottom end in the air)"):TEXT("")));}
    else if(Gap<-.05)++Under;
   }
   const double TrafoOn=S47RoadTerrain::SurfaceY(TrafoXZ().X,TrafoXZ().Y);
   Lines.Add(FString::Printf(TEXT("INFO pole fix: before, in Freeform's land: trafo lamp pole %+.0f cm over the ground (bottom end in the air when over 0); %d line poles met the air more than 5 cm over it (the most %.0f cm), %d were more than 5 cm under it: %s"),(-1.-TrafoOn)*100,Over,Most*100,Under,Floating.Num()?*FString::Join(Floating,TEXT(", ")):TEXT("none")));
   const FLayout Relief=Layout(true,true);
   Check(Relief,TEXT("Freeform's land"));
   S47Relief::SetActive(false);
  }
  else Lines.Add(TEXT("INFO pole fix: no relief table here; Freeform's land not checked"));
 }
 {
  const FVector SaroOff(-24,0,300);
  TArray<FS47Obstacle> Live={FS47Obstacle::Box(1,2,3,4),FS47Obstacle::Circle(-9,416.85,StemHalf),FS47Obstacle::Box(5,6,7,8),FS47Obstacle::Circle(-9,545.29,.3),FS47Obstacle::Circle(-9,610.55,StemHalf)};
  const TArray<FVector> OldFeet={FVector(15,0,116.85),FVector(15,0,245.29),FVector(15,0,310.55)};
  const TArray<FVector> NewFeet={FVector(17.4,0,116.85),FVector(12.8,0,245.29),FVector(13.1,0,310.55)};
  const int32 Moved=SyncStemObstacles(Live,TEXT("saro"),SaroOff,OldFeet,NewFeet);
  const bool bSynced=Moved==3&&Live.Num()==5&&!Live[0].bCircle&&Live[0].MinX==1&&!Live[2].bCircle&&Live[2].MinX==5
   &&Live[1].bCircle&&FMath::Abs(Live[1].X-(17.4-24))<.01&&FMath::Abs(Live[1].R-StemHalf)<.001
   &&Live[3].bCircle&&FMath::Abs(Live[3].X-(12.8-24))<.01&&FMath::Abs(Live[3].Z-545.29)<.01
   &&Live[4].bCircle&&FMath::Abs(Live[4].X-(13.1-24))<.01&&FMath::Abs(Live[4].Z-610.55)<.01;
  Lines.Add(FString::Printf(TEXT("%s pole fix: live drive stem sync moved=%d keepIndices=%s"),bSynced?TEXT("PASS"):TEXT("FAIL"),Moved,bSynced?TEXT("yes"):TEXT("no")));
  Good&=bSynced;
 }
 return Good;
}
