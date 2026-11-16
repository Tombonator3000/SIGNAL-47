// FAB-1116: Tom's Fab/Megascans download of 16 November 2026: asphalt, ground and nature (S47Fab1116.h).
#include "S47Fab1116.h"
#include "S47RoadShape.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/DecalComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Fab1116, Log, All);

namespace S47Fab1116Local
{
 // As Tools/fab20261116/import_assets.py puts them.
 const TCHAR* const Meshes[]={
  TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock.SM_Fab1116_ClusterRock"),
  TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_PileRock.SM_Fab1116_PileRock"),
  TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_Mound.SM_Fab1116_Mound"),
  TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_Formation.SM_Fab1116_Formation"),
  TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_Cactus.SM_Fab1116_Cactus")};
 static_assert(UE_ARRAY_COUNT(Meshes)==int32(S47Fab1116::EMesh::Count),"one path per mesh");
 const TCHAR* const Ground=TEXT("/Game/Licensed/Fab20261116/Ground/M_Fab1116_FreeformGround.M_Fab1116_FreeformGround");
 const TCHAR* const RoadEdge=TEXT("/Game/Licensed/Fab20261116/Ground/M_Fab1116_RoadEdge.M_Fab1116_RoadEdge");
 const TCHAR* const Lot=TEXT("/Game/Licensed/Fab20261116/Asphalt/M_Fab1116_Asphalt.M_Fab1116_Asphalt");
 const TCHAR* const Detail=TEXT("/Game/Licensed/Fab20261116/Asphalt/T_Fab1116_AsphaltDetail.T_Fab1116_AsphaltDetail");
 // The decals, their size on the ground as the scans give it (metres: along the texture's width, along its height).
 struct FKind { const TCHAR* Path; double U, V; };
 const FKind Kinds[]={
  {TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_OilStain.M_Fab1116_Decal_OilStain"),.5,1.},
  {TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_LargeOilStain.M_Fab1116_Decal_LargeOilStain"),2.,1.},
  {TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_AsphaltPatch.M_Fab1116_Decal_AsphaltPatch"),.5,.5},
  {TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_RoadDebris.M_Fab1116_Decal_RoadDebris"),1.,1.}};
 enum EKind : int32 { Oil=0, LargeOil=1, Patch=2, Debris=3 };
 constexpr double AsphaltSpanM=2.;   // the asphalt scan's 2 x 2 m (its json)

 bool Off(){static const bool b=FParse::Param(FCommandLine::Get(),TEXT("S47Fab1116Off"));return b;}
 // What has been asked for: the object when it was there and whole, null when it was not. Asked again it costs nothing.
 TMap<FString,TWeakObjectPtr<UObject>>& Asked(){static TMap<FString,TWeakObjectPtr<UObject>> M;return M;}
 template<class T> T* Find(const TCHAR* Path,TFunctionRef<bool(T*)> Whole)
 {
  if(Off()||!Path||!*Path)return nullptr;
  const FString Key(Path);
  if(const TWeakObjectPtr<UObject>* Had=Asked().Find(Key))
  {
   if(Had->IsValid())return Cast<T>(Had->Get());
   if(Had->IsExplicitlyNull())return nullptr;
   Asked().Remove(Key);
  }
  T* Got=FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Key))?LoadObject<T>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
  if(Got&&!Whole(Got)){UE_LOG(LogS47Fab1116,Warning,TEXT("S47: Fab 16 Nov: %s is incomplete; what stood there before stays"),Path);Got=nullptr;}
  else if(Got)UE_LOG(LogS47Fab1116,Display,TEXT("S47: Fab 16 Nov: %s"),Path);
  Asked().Add(Key,Got);
  return Got;
 }
 bool Domain(UMaterialInterface* M,EMaterialDomain Want)
 {
  const UMaterial* Base=M?M->GetMaterial():nullptr;
  return Base&&Base->MaterialDomain==Want;
 }
 UMaterialInterface* Material(const TCHAR* Path,EMaterialDomain Want)
 {
  return Find<UMaterialInterface>(Path,[Want](UMaterialInterface* M){return Domain(M,Want);});
 }
 uint32 Mix(uint32 H){H^=H>>15;H*=0x2c1b3c6du;H^=H>>12;H*=0x297a2d39u;H^=H>>15;return H;}
 double Unit(uint32 Seed,uint32 Salt){return double(Mix(Seed*0x9e3779b1u^Salt*0x85ebca6bu)>>8)/double(1u<<24);}
 TArray<TWeakObjectPtr<UDecalComponent>>& RoadDecals(){static TArray<TWeakObjectPtr<UDecalComponent>> D;return D;}
 UDecalComponent* Lay(USceneComponent* Under,UMaterialInterface* Mat,const FKind& K,double Scale,double YawDeg,const FVector& At)
 {
  auto* D=NewObject<UDecalComponent>(Under->GetOwner()?static_cast<UObject*>(Under->GetOwner()):static_cast<UObject*>(Under));
  D->SetDecalMaterial(Mat);
  // X is the projection (straight down), Y the texture's width, Z its height; half sizes in centimetres. 25 cm deep: the road's
  // camber and a lot's edge, not the truck's body.
  D->DecalSize=FVector(25.,K.U*Scale*50.,K.V*Scale*50.);
  D->SetFadeScreenSize(.004f);
  D->SetupAttachment(Under);
  D->RegisterComponent();
  D->SetRelativeLocationAndRotation(At,FRotator(-90.,YawDeg,0.));
  return D;
 }
}

const TCHAR* S47Fab1116::MeshPath(EMesh M)
{
 const int32 I=int32(M);
 return I>=0&&I<int32(EMesh::Count)?S47Fab1116Local::Meshes[I]:nullptr;
}

UStaticMesh* S47Fab1116::Mesh(EMesh Which)
{
 return S47Fab1116Local::Find<UStaticMesh>(MeshPath(Which),[](UStaticMesh* M)
 {
  if(M->GetNumLODs()<1||M->GetNumTriangles(0)<=0||M->GetStaticMaterials().IsEmpty())return false;
  for(const FStaticMaterial& Slot:M->GetStaticMaterials())
   if(!Slot.MaterialInterface||!Slot.MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes))return false;
  return true;
 });
}

UMaterialInterface* S47Fab1116::RoadEdgeMaterial()
{
 return S47Fab1116Local::Material(S47Fab1116Local::RoadEdge,MD_DeferredDecal);
}

UMaterialInterface* S47Fab1116::GroundMaterial()
{
 // Both or neither: the edge is the ground's own soil, so a new ground under an old edge would show the join.
 return RoadEdgeMaterial()?S47Fab1116Local::Material(S47Fab1116Local::Ground,MD_Surface):nullptr;
}

UMaterialInterface* S47Fab1116::LotAsphalt()
{
 return S47Fab1116Local::Material(S47Fab1116Local::Lot,MD_Surface);
}

UTexture* S47Fab1116::AsphaltDetail()
{
 return S47Fab1116Local::Find<UTexture>(S47Fab1116Local::Detail,[](UTexture* T){return T->GetSurfaceWidth()>0;});
}

int32 S47Fab1116::DressHighway(AS47Web* W,const int32* Strips,int32 StripCount)
{
 UTexture* Tex=AsphaltDetail();
 if(!W||!Tex||!Strips)return 0;
 int32 Done=0;
 for(int32 I=0;I<StripCount;++I)
 {
  const FS47WebNode* N=W->Node(Strips[I]);
  auto* C=N?Cast<UPrimitiveComponent>(N->Comp.Get()):nullptr;
  if(!C)continue;
  for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot)
  {
   UMaterialInterface* M=C->GetMaterial(Slot);UTexture* Had=nullptr;
   // Only the web material's surface detail (import_web.py, the 'road' profile): anything else keeps its own look.
   if(!M||!M->GetTextureParameterValue(TEXT("SurfaceDetailTex"),Had))continue;
   UMaterialInstanceDynamic* D=Cast<UMaterialInstanceDynamic>(M);
   if(!D){D=UMaterialInstanceDynamic::Create(M,C);C->SetMaterial(Slot,D);}
   // The scan's normal at a third of its own slope (the painted highway still reads as the painted highway; strength 2 would be
   // the scan's), its roughness spread (+-0.035, packed to the full byte by prepare.py) three times over about the painted value,
   // one tile every 2 m as scanned. The broad macro breakup stays the web material's own.
   D->SetTextureParameterValue(TEXT("SurfaceDetailTex"),Tex);
   D->SetScalarParameterValue(TEXT("DetailWorldSize"),float(S47Fab1116Local::AsphaltSpanM*100.));
   D->SetScalarParameterValue(TEXT("DetailNormalStrength"),.6f);
   D->SetScalarParameterValue(TEXT("RoughnessVariation"),.1f);
   ++Done;
  }
 }
 UE_LOG(LogS47Fab1116,Display,TEXT("S47: Fab 16 Nov: the asphalt scan on %d highway material slots"),Done);
 return Done;
}

TArray<S47Fab1116::FRoadDecal> S47Fab1116::RoadDecalPlan(double Z0,double Z1)
{
 using namespace S47Fab1116Local;
 TArray<FRoadDecal> Out;
 const double Diner=S47RoadShape::DINER().Z,Motel=S47RoadShape::MOTEL().Z;
 // One slot every 23 m, a third of them used; every 6 m where cars stop and turn (the diner's and the motel's mouths).
 for(double Z=Z0;Z<Z1;)
 {
  const bool bStop=FMath::Abs(Z-Diner)<60||FMath::Abs(Z-Motel)<40;
  const uint32 Seed=uint32(int32(FMath::FloorToDouble(Z*10.)))*2654435761u^0x1116u;
  Z+=bStop?6.:23.;
  if(Unit(Seed,1)>(bStop?.6:.34))continue;
  FRoadDecal D;
  const double K=Unit(Seed,2),Side=Unit(Seed,3)<.5?-1.:1.;
  D.Kind=K<.4?Oil:K<.55?LargeOil:K<.85?Patch:Debris;
  if(bStop&&D.Kind==Debris)D.Kind=Oil;
  D.Z=Z-Unit(Seed,4)*(bStop?6.:23.);
  // Oil drips between the wheel tracks of a lane (lanes 3.6 m, centres at 1.8); a patch anywhere on the asphalt; debris where the
  // traffic throws it, at the asphalt's edge. Oil runs along the way the cars go.
  D.X=D.Kind==Patch?Side*(.6+Unit(Seed,5)*3.4):D.Kind==Debris?Side*(4.3+Unit(Seed,5)*.9):Side*(1.8+(Unit(Seed,5)-.5)*.5);
  D.Yaw=D.Kind==Oil||D.Kind==LargeOil?90.+(Unit(Seed,6)-.5)*24.:Unit(Seed,6)*360.;
  D.Length=D.Width=.8+Unit(Seed,7)*.5;
  Out.Add(D);
 }
 return Out;
}

int32 S47Fab1116::AddRoadDecals(AS47Web* W,int32 Parent,double Z0,double Z1)
{
 using namespace S47Fab1116Local;
 const FS47WebNode* N=W?W->Node(Parent):nullptr;
 USceneComponent* Under=N?N->Comp.Get():nullptr;
 if(!Under)return 0;
 UMaterialInterface* Mats[UE_ARRAY_COUNT(Kinds)];
 bool bAny=false;
 for(int32 K=0;K<UE_ARRAY_COUNT(Kinds);++K){Mats[K]=Material(Kinds[K].Path,MD_DeferredDecal);bAny|=Mats[K]!=nullptr;}
 if(!bAny)return 0;
 int32 Laid=0;
 for(const FRoadDecal& D:RoadDecalPlan(Z0,Z1))
 {
  UMaterialInterface* M=Mats[D.Kind];
  if(!M)continue;
  const double Ax=FMath::Abs(D.X);
  const double Y=S47RoadShape::HLow(D.X,D.Z)+S47RoadShape::HwyLift(Ax);
  // Unreal's yaw turns +X toward +Y; the road runs along Unreal Y (road-local z), so 90 lays the texture's width along the road.
  if(UDecalComponent* C=Lay(Under,M,Kinds[D.Kind],D.Length,D.Yaw,S47Three::ToUE(D.X,Y,D.Z)))
  {
   C->SetVisibility(false);
   RoadDecals().Add(C);
   ++Laid;
  }
 }
 UE_LOG(LogS47Fab1116,Display,TEXT("S47: Fab 16 Nov: %d decals on the highway (road z %.0f..%.0f)"),Laid,Z0,Z1);
 return Laid;
}

void S47Fab1116::ShowRoadDecals(bool bOn)
{
 for(const TWeakObjectPtr<UDecalComponent>& Weak:S47Fab1116Local::RoadDecals())
  if(UDecalComponent* D=Weak.Get())
  {
   // (a decal is no primitive: the web's node visibility does not reach it. It follows the road's own node, as the edge does.)
   const USceneComponent* Under=D->GetAttachParent();
   const bool bWant=bOn&&(!Under||Under->IsVisible());
   if(D->IsVisible()!=bWant)D->SetVisibility(bWant);
  }
}

bool S47Fab1116::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){Lines.Add(FString::Printf(TEXT("%s Fab 16 Nov: %s"),bOk?TEXT("PASS"):TEXT("FAIL"),*What));bAll&=bOk;};
 // The catalogue: every path private, under the one folder, its object named as its package.
 bool bPaths=true;int32 Here=0;
 TArray<const TCHAR*> All;
 for(int32 I=0;I<int32(EMesh::Count);++I)All.Add(MeshPath(EMesh(I)));
 for(const auto& K:S47Fab1116Local::Kinds)All.Add(K.Path);
 All.Append({S47Fab1116Local::Ground,S47Fab1116Local::RoadEdge,S47Fab1116Local::Lot,S47Fab1116Local::Detail});
 for(const TCHAR* P:All)
 {
  const FString S(P?P:TEXT(""));FString Package,Object;
  const bool bOurs=S.StartsWith(TEXT("/Game/Licensed/Fab20261116/"))&&S.Split(TEXT("."),&Package,&Object)&&Package.EndsWith(TEXT("/")+Object);
  bPaths&=bOurs&&(Object.StartsWith(TEXT("M_Fab1116_"))||Object.StartsWith(TEXT("SM_Fab1116_"))||Object.StartsWith(TEXT("T_Fab1116_")));
 }
 for(int32 I=0;I<int32(EMesh::Count);++I)Here+=Mesh(EMesh(I))?1:0;
 Here+=GroundMaterial()?1:0;Here+=LotAsphalt()?1:0;Here+=AsphaltDetail()?1:0;
 Check(bPaths&&All.Num()==13&&!MeshPath(EMesh::Count),FString::Printf(TEXT("13 private assets under /Game/Licensed/Fab20261116; %d of the 8 the game asks for in this build, the rest stand as before"),Here));
 // Without the assets: nothing is drawn, nothing is swapped.
 Check(!S47Fab1116Local::Material(TEXT("/Game/Licensed/Fab20261116/NotThere.NotThere"),MD_Surface)&&!DressHighway(nullptr,nullptr,0)&&!AddRoadDecals(nullptr,0,0,1),TEXT("an asset not here gives nothing (the ground, the edge, the strips and the lots as they were)"));
 // The road decals: the same each time, on the asphalt (debris at its edge), none on the crown's paint, more where cars stop.
 const TArray<FRoadDecal> A=RoadDecalPlan(-2000,3400),B=RoadDecalPlan(-2000,3400);
 bool bSame=A.Num()==B.Num(),bOn=true;int32 Kinds[4]={0,0,0,0},NearDiner=0;
 for(int32 I=0;I<A.Num();++I)
 {
  bSame&=I<B.Num()&&A[I].X==B[I].X&&A[I].Z==B[I].Z&&A[I].Kind==B[I].Kind;
  const double Ax=FMath::Abs(A[I].X);
  bOn&=A[I].Kind==3?Ax>=4.2&&Ax<=5.3:Ax>=.55&&Ax<=4.05;
  bOn&=A[I].Z>=-2000&&A[I].Z<3400;
  ++Kinds[FMath::Clamp(A[I].Kind,0,3)];
  NearDiner+=FMath::Abs(A[I].Z-S47RoadShape::DINER().Z)<60?1:0;
 }
 Check(bSame&&bOn&&A.Num()>60&&A.Num()<200&&Kinds[0]>0&&Kinds[1]>0&&Kinds[2]>0&&Kinds[3]>0&&NearDiner>=6,
  FString::Printf(TEXT("road decals: %d over 5.4 km (oil %d, large oil %d, patch %d, debris %d), %d at the diner's mouth, the same each time"),A.Num(),Kinds[0],Kinds[1],Kinds[2],Kinds[3],NearDiner));
 return bAll;
}
