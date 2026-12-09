// FAB-1116: Tom's Fab/Megascans download of 16 November 2026: asphalt, ground and nature (S47Fab1116.h).
#include "S47Fab1116.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/DecalComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "Materials/MaterialInstance.h"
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
 // FAB-WORLD-20261119: the lots' decal copy, and what it takes over (S47Lived, S47TownRemodel MoveLot) with the outline it keeps.
 const TCHAR* const LotDecalPath=TEXT("/Game/Licensed/Fab20261116/Asphalt/M_Fab1116_AsphaltLot.M_Fab1116_AsphaltLot");
 const TCHAR* const OldLots[]={TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphalt.M_Lived_LotAsphalt"),TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphaltWorn.M_Lived_LotAsphaltWorn")};
 const TCHAR* const LotShape=TEXT("/Game/Lived/Town/Materials/Textures/T_M_Lived_LotAsphalt.T_M_Lived_LotAsphalt");
 // The old asphalt materials on meshes, found in a slot's material or one of its parents. Shade: the scan's Tint there. Not
 // Caliche's street surface (M_CS_OldAsphalt, M_CS_TarRepair): it is the highway through town with its lines and crack seals
 // painted in, and the scan in its place took the lines away (seen 19 Nov); it keeps them, as the highway strips keep theirs.
 // -S47FabWorldOff: neither the lots nor these (the before pictures; the highway's scan and decals stay, FAB-1116's own).
 bool WorldOff(){static const bool b=FParse::Param(FCommandLine::Get(),TEXT("S47FabWorldOff"));return b;}
 struct FOldSurface { const TCHAR* Path; float Shade; };
 const FOldSurface OldSurfaces[]={
  {TEXT("/Game/MesaDiner/Materials/M_Mesa_Asphalt.M_Mesa_Asphalt"),1.f},
  {TEXT("/Game/Backdrop/M_S47_ParkingAsphalt.M_S47_ParkingAsphalt"),1.f},
  {TEXT("/Game/MotelV2/Materials/M_MotelV2_CourtSurface.M_MotelV2_CourtSurface"),1.f},
  {TEXT("/Game/Web/Mat/MI_W299.MI_W299"),1.f},     // the web's lot asphalt (texture lotAsphalt)
  {TEXT("/Game/Web/Mat/MI_W320.MI_W320"),1.f},     // the old motel court (lotAsphalt)
  {TEXT("/Game/Web/Mat/MI_W444.MI_W444"),1.f}};    // Station01's road (art/asphalt)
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
 TMap<TWeakObjectPtr<UDecalComponent>,TArray<TWeakObjectPtr<UDecalComponent>>>& LotRepairs(){static TMap<TWeakObjectPtr<UDecalComponent>,TArray<TWeakObjectPtr<UDecalComponent>>> M;return M;}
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

UMaterialInterface* S47Fab1116::LotDecal()
{
 return S47Fab1116Local::Material(S47Fab1116Local::LotDecalPath,MD_DeferredDecal);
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

TArray<S47Fab1116::FRoadDecal> S47Fab1116::LotRepairPlan(double HalfAlong,double HalfOut,uint32 Seed)
{
 using namespace S47Fab1116Local;
 TArray<FRoadDecal> Out;
 // A metre in from the lot's ragged edge; nothing on a lot too small to hold a patch.
 const double A=HalfAlong-1.,B=HalfOut-1.;
 if(A<.5||B<.5)return Out;
 // One repair or stain for about every 45 square metres, two to seven: a few cut patches anywhere, oil where the cars stand
 // (the half toward the road, in pairs a car's track apart), now and then one large stain.
 const int32 Count=FMath::Clamp(FMath::RoundToInt(4*A*B/45.),2,7);
 for(int32 I=0;I<Count;++I)
 {
  FRoadDecal D;
  const double K=Unit(Seed,10+I*7);
  D.Kind=K<.45?Patch:K<.88?Oil:LargeOil;
  D.X=(Unit(Seed,11+I*7)*2-1)*A;
  D.Z=D.Kind==Patch?(Unit(Seed,12+I*7)*2-1)*B:(.15+Unit(Seed,12+I*7)*.8)*B*(Unit(Seed,13+I*7)<.5?-1.:1.);
  D.Yaw=D.Kind==Patch?Unit(Seed,14+I*7)*360.:(Unit(Seed,14+I*7)-.5)*40.;
  D.Length=D.Width=D.Kind==Patch?1.4+Unit(Seed,15+I*7)*1.6:.8+Unit(Seed,15+I*7)*.5;
  Out.Add(D);
 }
 return Out;
}

bool S47Fab1116::DressLot(AS47Web* W,UDecalComponent* Lot)
{
 using namespace S47Fab1116Local;
 UMaterialInterface* Base=WorldOff()?nullptr:LotDecal();
 if(!W||!Lot||!Base)return false;
 UMaterialInterface* Had=Lot->GetDecalMaterial();
 UMaterialInstanceDynamic* Mid=Cast<UMaterialInstanceDynamic>(Had);
 if(!Mid||Mid->Parent!=Base)
 {
  const FString Path=Had?Had->GetPathName():FString();
  bool bOld=false;
  for(const TCHAR* P:OldLots)bOld|=Path==P;
  if(!bOld)return false;
  Mid=UMaterialInstanceDynamic::Create(Base,Lot);
  if(!Mid)return false;
  // The old lot's ragged outline (its picture's alpha); the old picture's own drawn patches go, FAB's are laid below.
  if(UTexture* Shape=LoadObject<UTexture>(nullptr,LotShape,nullptr,LOAD_NoWarn|LOAD_Quiet))Mid->SetTextureParameterValue(TEXT("Shape"),Shape);
  // (the low mips of a scan read paler than the full texture, S47MesaRock: a lot would open white)
  Mid->SetForceMipLevelsToBeResident(true,true,-1.f);
  Lot->SetDecalMaterial(Mid);
 }
 // Repairs and stains for the lot's present size and place: those of an earlier call go.
 TArray<TWeakObjectPtr<UDecalComponent>>& Mine=LotRepairs().FindOrAdd(Lot);
 for(const TWeakObjectPtr<UDecalComponent>& Old:Mine)if(UDecalComponent* D=Old.Get())D->DestroyComponent();
 Mine.Reset();
 UMaterialInterface* Mats[UE_ARRAY_COUNT(Kinds)];
 for(int32 K=0;K<UE_ARRAY_COUNT(Kinds);++K)Mats[K]=Material(Kinds[K].Path,MD_DeferredDecal);
 UWorld* World=Lot->GetWorld();
 const FTransform& T=Lot->GetComponentTransform();
 const uint32 Seed=FCrc::StrCrc32(*Lot->GetName());
 for(const FRoadDecal& R:LotRepairPlan(Lot->DecalSize.Y/100.,Lot->DecalSize.Z/100.,Seed))
 {
  UMaterialInterface* M=Mats[R.Kind];
  if(!M)continue;
  // The lot's local Y runs along the frontage, Z out to the road, X straight down (S47Lived). On the surface the eye sees there:
  // a trace down within 1.5 m of the lot's own plane, else that plane.
  FVector At=T.TransformPosition(FVector(0,R.X*100,R.Z*100));
  if(World)
  {
   FHitResult Hit;FCollisionQueryParams Q(TEXT("S47Fab1116Lot"),false);
   if(World->LineTraceSingleByChannel(Hit,At+FVector(0,0,150),At-FVector(0,0,150),ECC_Visibility,Q))At.Z=Hit.ImpactPoint.Z;
  }
  auto* D=NewObject<UDecalComponent>(Lot->GetOwner()?static_cast<UObject*>(Lot->GetOwner()):static_cast<UObject*>(Lot));
  D->SetDecalMaterial(M);
  const FKind& K=Kinds[R.Kind];
  D->DecalSize=FVector(25.,K.U*R.Length*50.,K.V*R.Length*50.);
  D->SetFadeScreenSize(.004f);
  D->SortOrder=Lot->SortOrder+1;   // over the lot
  D->SetupAttachment(Lot);
  D->RegisterComponent();
  // the lot's own projection (straight down), turned in its plane
  D->SetWorldLocation(At);
  D->SetRelativeRotation(FRotator(0.,0.,R.Yaw));
  Mine.Add(D);
 }
 UE_LOG(LogS47Fab1116,Display,TEXT("S47: Fab 16 Nov: the asphalt scan on street lot %s (%.1f x %.1f m), %d patches and stains"),*Lot->GetName(),Lot->DecalSize.Y/50.,Lot->DecalSize.Z/50.,Mine.Num());
 return true;
}

int32 S47Fab1116::DressSurfaces(AS47Web* W)
{
 using namespace S47Fab1116Local;
 UWorld* World=W&&!WorldOff()?W->GetWorld():nullptr;
 if(!World)return 0;
 // Every 4 s for the first ten minutes of a world (its parts come up as the player goes), then every 30 s.
 static TWeakObjectPtr<UWorld> Seen;static double Born=0,Next=0;
 const double Now=FPlatformTime::Seconds();
 if(Seen.Get()!=World){Seen=World;Born=Now;Next=0;}
 if(Now<Next)return 0;
 Next=Now+(Now-Born<600.?4.:30.);
 UMaterialInterface* Fab=LotAsphalt();
 if(!Fab)return 0;
 const UMaterial* FabBase=Fab->GetMaterial();
 // One instance for each shade, made once and kept with the world's actor.
 static TMap<uint32,TWeakObjectPtr<UMaterialInstanceDynamic>> Mids;
 const auto MidFor=[&](float Shade)->UMaterialInstanceDynamic*
 {
  TWeakObjectPtr<UMaterialInstanceDynamic>& Had=Mids.FindOrAdd(uint32(FMath::RoundToInt(Shade*1000.f)));
  if(Had.IsValid()&&Had->GetOuter()==W)return Had.Get();
  UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Fab,W);
  Mid->SetVectorParameterValue(TEXT("Tint"),FLinearColor(Shade,Shade,Shade,1.f));
  Mid->SetForceMipLevelsToBeResident(true,true,-1.f);
  Had=Mid;
  return Mid;
 };
 // Only the old materials that are loaded can be on anything (FindObject: nothing is loaded for this).
 TMap<const UMaterialInterface*,float> Old;
 for(const FOldSurface& O:OldSurfaces)if(const UMaterialInterface* M=FindObject<UMaterialInterface>(nullptr,O.Path))Old.Add(M,O.Shade);
 if(Old.IsEmpty())return 0;
 int32 Done=0,Refused=0;
 for(TObjectIterator<UStaticMeshComponent> It;It;++It)
 {
  UStaticMeshComponent* C=*It;
  if(!C||C->GetWorld()!=World||!C->IsRegistered()||!C->GetStaticMesh())continue;
  for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot)
  {
   const float* Shade=nullptr;
   for(UMaterialInterface* M=C->GetMaterial(Slot);M&&!Shade;)
   {
    Shade=Old.Find(M);
    const UMaterialInstance* I=Cast<UMaterialInstance>(M);
    M=I?I->Parent.Get():nullptr;
   }
   if(!Shade)continue;
   // The scan's material as saved (a usage asked here would be set in the editor only, never in the packaged game).
   const bool bInstanced=C->IsA<UInstancedStaticMeshComponent>(),bNanite=C->GetStaticMesh()->HasValidNaniteData();
   if(!FabBase||(bInstanced&&!FabBase->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes))||(bNanite&&!FabBase->GetUsageByFlag(MATUSAGE_Nanite))){++Refused;continue;}
   UE_LOG(LogS47Fab1116,Display,TEXT("S47: Fab 16 Nov: the asphalt scan on %s slot %d (was %s)"),*C->GetPathName(),Slot,*GetNameSafe(C->GetMaterial(Slot)));
   C->SetMaterial(Slot,MidFor(*Shade));
   ++Done;
  }
 }
 static int32 LastRefused=-1;
 if(Done||Refused!=LastRefused)UE_LOG(LogS47Fab1116,Display,TEXT("S47: Fab 16 Nov: the asphalt scan on %d more old asphalt slots%s"),Done,
  Refused?*FString::Printf(TEXT(" (%d left as they were: the scan's material is not marked for instanced or Nanite meshes)"),Refused):TEXT(""));
 LastRefused=Refused;
 return Done;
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
  const S47RoadTerrain::FHighwaySample H=S47RoadTerrain::HighwayAt(D.Z);
  const double Wx=H.CenterX+D.X*H.NormalX,Wz=D.Z+D.X*H.NormalZ;
  const double Ax=FMath::Abs(D.X);
  const double Y=S47RoadShape::HLow(Wx,Wz)+S47RoadShape::HwyLift(Ax);
  // Unreal's yaw turns +X toward +Y; the road runs along Unreal Y (road-local z), so 90 lays the texture's width along the road.
  if(UDecalComponent* C=Lay(Under,M,Kinds[D.Kind],D.Length,D.Yaw+H.YawDeg,S47Three::ToUE(Wx,Y,Wz)))
  {
   C->SetVisibility(false);
   RoadDecals().Add(C);
   ++Laid;
  }
 }
 UE_LOG(LogS47Fab1116,Display,TEXT("S47: Fab 16 Nov: %d decals on the highway (road z %.0f..%.0f)"),Laid,Z0,Z1);
 return Laid;
}

int32 S47Fab1116::LayRoadDecals(AS47Web* W,int32 Parent,const TArray<FRoadDecal>& Plan,TArray<TWeakObjectPtr<UDecalComponent>>& Out)
{
 using namespace S47Fab1116Local;
 const FS47WebNode* N=W?W->Node(Parent):nullptr;
 USceneComponent* Under=N?N->Comp.Get():nullptr;
 if(!Under||Plan.IsEmpty())return 0;
 UMaterialInterface* Mats[UE_ARRAY_COUNT(Kinds)];
 for(int32 K=0;K<UE_ARRAY_COUNT(Kinds);++K)Mats[K]=Material(Kinds[K].Path,MD_DeferredDecal);
 int32 Laid=0;
 for(const FRoadDecal& D:Plan)
 {
  const int32 K=FMath::Clamp(D.Kind,0,int32(UE_ARRAY_COUNT(Kinds))-1);
  if(!Mats[K])continue;
  // (HwyLift: the crown on the asphalt, the shoulder's fall, 0 on the verge)
  const S47RoadTerrain::FHighwaySample H=S47RoadTerrain::HighwayAt(D.Z);
  const double Wx=H.CenterX+D.X*H.NormalX,Wz=D.Z+D.X*H.NormalZ;
  const double Y=S47RoadShape::HLow(Wx,Wz)+S47RoadShape::HwyLift(FMath::Abs(D.X));
  if(UDecalComponent* C=Lay(Under,Mats[K],Kinds[K],D.Length,D.Yaw+H.YawDeg,S47Three::ToUE(Wx,Y,Wz)))
  {
   C->SetVisibility(false);
   Out.Add(C);
   ++Laid;
  }
 }
 UE_LOG(LogS47Fab1116,Display,TEXT("S47: Fab 16 Nov: %d decals where cars pull off the highway (road edge 2)"),Laid);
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
 All.Append({S47Fab1116Local::Ground,S47Fab1116Local::RoadEdge,S47Fab1116Local::Lot,S47Fab1116Local::Detail,S47Fab1116Local::LotDecalPath});
 for(const TCHAR* P:All)
 {
  const FString S(P?P:TEXT(""));FString Package,Object;
  const bool bOurs=S.StartsWith(TEXT("/Game/Licensed/Fab20261116/"))&&S.Split(TEXT("."),&Package,&Object)&&Package.EndsWith(TEXT("/")+Object);
  bPaths&=bOurs&&(Object.StartsWith(TEXT("M_Fab1116_"))||Object.StartsWith(TEXT("SM_Fab1116_"))||Object.StartsWith(TEXT("T_Fab1116_")));
 }
 for(int32 I=0;I<int32(EMesh::Count);++I)Here+=Mesh(EMesh(I))?1:0;
 Here+=GroundMaterial()?1:0;Here+=LotAsphalt()?1:0;Here+=AsphaltDetail()?1:0;
 Check(bPaths&&All.Num()==14&&!MeshPath(EMesh::Count),FString::Printf(TEXT("14 private assets under /Game/Licensed/Fab20261116; %d of the 8 the game asks for in this build, the rest stand as before"),Here));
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
 // FAB-WORLD-20261119: the lots' repairs, within the lot a metre in, the same each time, none on a lot too small for one.
 const TArray<FRoadDecal> L1=LotRepairPlan(8.5,7.,1234u),L2=LotRepairPlan(8.5,7.,1234u),L0=LotRepairPlan(1.2,9.,99u);
 bool bLot=L1.Num()>=2&&L1.Num()<=7&&L1.Num()==L2.Num()&&L0.IsEmpty();
 for(int32 I=0;I<L1.Num();++I)bLot&=L1[I].X==L2[I].X&&L1[I].Z==L2[I].Z&&FMath::Abs(L1[I].X)<=7.5&&FMath::Abs(L1[I].Z)<=6.&&L1[I].Kind!=3;
 Check(bLot,FString::Printf(TEXT("street lot repairs: %d on a 17 x 14 m lot, inside it, the same each time; none on a 2.4 m strip; decal copy %s"),L1.Num(),LotDecal()?TEXT("imported"):TEXT("not imported (the old lot asphalt stays)")));
 return bAll;
}
