// LAND-PLACES-CAIRN-20261114 (→ M6, M1): see S47LandCairn.h. The model's root stands on the place (where FS47Places::Stand says today:
// the cairn drifts), turned by Yaw; under it every piece is placed in the meshes' own frame (Unreal: x east, y = -north, z up,
// centimetres; Blender's north is -y here).
#include "S47LandCairn.h"
#include "S47Drive.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47LandPlaceFixes.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47Predecessor.h"
#include "S47PredecessorText.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "CollisionQueryParams.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47LandCairn, Log, All);

namespace S47LandCairn
{
namespace S47LandCairnLocal
{
 const TCHAR* const Folder=TEXT("/Game/LandPlaces/Cairn/SM_LP_Cairn_");
 const TCHAR* const Names[]={TEXT("Stack"),TEXT("Footing"),TEXT("Loose"),TEXT("Post"),TEXT("Tag"),TEXT("Cap"),TEXT("Can"),TEXT("CanLabel"),TEXT("Lid")};
 const TCHAR* const PlaceId=TEXT("cairn");
 const TCHAR* const PageDoc=TEXT("book_cairn");
 const TCHAR* const TopUse=TEXT("ff:cairn:top");
 const TCHAR* const CanUse=TEXT("ff:cairn:can");
 const TCHAR* const BoxId=TEXT("landplace:cairn:m0");
 const TCHAR* const RingKind=TEXT("cairnring");
 constexpr double CapSecs=.9,LiftArc=.28;
 // Where the seat is measured: the stack's foot (its middle and eight points round it), in model metres.
 constexpr int32 ProbeCount=9;
 FVector2D Probe(int32 K){if(K==0)return FVector2D::ZeroVector;const double A=(K-1)*UE_DOUBLE_PI/4;return FVector2D(FMath::Cos(A),FMath::Sin(A))*(RBase-.02);}
 // The gravel's rim: it goes into the land from 1.62 m (1.2 cm under the cairn's seat) to FootingR (14 cm under it).
 constexpr double RimR=1.62,RimDrop=.012;

 struct FCairn
 {
  bool bBuilt=false,bShown=false;
  TWeakObjectPtr<AS47Web> Web;
  TWeakObjectPtr<USceneComponent> Root;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> All;
  TWeakObjectPtr<UStaticMeshComponent> Stack,Footing,Loose,Cap,Can,CanLabel,Lid;
  FVector Stand=FVector::ZeroVector;      // three metres: the place on its planned ground today
  double PlaceX=0,PlaceZ=0;               // road-local, today
  double Up=0,Low=0,Ground[ProbeCount]={},Rim[8]={};
  double CapK=0,CapWant=0,PlantsIn=0;int32 PlantsGone=0;
  bool bReadBefore=false,bCanShown=false,bLooseShown=true,bLidAskew=false,bSolidOn=false,bTruckWaits=false;
  S47LandPlaceFixes::FTruckHold Truck;
 };
 FCairn Cairn;
 struct FDev{bool bOn=false,bLifted=false,bCan=false,bLoose=true;} Dev;

 bool Off(){static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("S47LandCairnOff"));return bOff;}
 FString PackageOf(const TCHAR* Name){return FString(Folder)+Name;}
 UStaticMesh* MeshOf(const TCHAR* Name)
 {
  const FString Package=PackageOf(Name);
  if(!FPackageName::DoesPackageExist(Package))return nullptr;
  return LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+FPackageName::GetShortName(Package)),nullptr,LOAD_NoWarn|LOAD_Quiet);
 }
 int32 Present(){int32 N=0;for(const TCHAR* Name:Names)N+=FPackageName::DoesPackageExist(PackageOf(Name))?1:0;return N;}
 FVector ModelCm(double X,double Y,double Z){return FVector(X*100,-Y*100,Z*100);}

 FS47Predecessor* Trail(US47Main* M){return M&&M->Freeform?M->Freeform->Predecessor.Get():nullptr;}
 bool PageRead(US47Main* M){const FS47Predecessor* P=Trail(M);return P&&P->Found(PageDoc);}
 bool PageDue(US47Main* M){const FS47Predecessor* P=Trail(M);return P&&P->BookDue(PageDoc);}
 // (a picture may ask for the can while the capstone is left to the player: bCan without bOn)
 bool CanThere(US47Main* M){return Dev.bOn?Dev.bCan:(Dev.bCan||PageRead(M)||PageDue(M));}
 bool RingOut(US47Main* M)
 {
  if(Dev.bOn)return !Dev.bLoose;
  return M&&M->Freeform&&M->Freeform->Happenings&&M->Freeform->Happenings->HasSite(RingKind);
 }

 UStaticMeshComponent* Make(AS47Web* W,USceneComponent* Parent,const TCHAR* Mesh,bool bSolid,bool bShadow=true)
 {
  UStaticMesh* Asset=MeshOf(Mesh);if(!Asset||!Parent)return nullptr;
  auto* C=NewObject<UStaticMeshComponent>(W,*FString::Printf(TEXT("S47LandCairn_%s"),Mesh));
  C->SetupAttachment(Parent);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Asset);C->SetCastShadow(bShadow);C->bCastContactShadow=false;
  C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetReceivesDecals(false);
  if(bSolid){C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);}
  else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->RegisterComponent();
  Cairn.All.Add(C);
  return C;
 }

 bool Build(US47Main* M)
 {
  AS47Web* W=M->Web.Get();
  const int32 RoadRoot=W->Handle(TEXT("world.legs.road.area.group"));if(RoadRoot<0||!IsValid(M->Inter))return false;
  FVector World;bool bOnGround=false;
  if(!M->Freeform->Places->Stand(PlaceId,World,bOnGround))return false;
  Cairn=FCairn();Cairn.bBuilt=true;Cairn.Web=W;
  auto* R=NewObject<USceneComponent>(W,TEXT("S47LandCairn_Root"));
  R->SetupAttachment(W->GetRootComponent());R->SetMobility(EComponentMobility::Movable);R->RegisterComponent();
  Cairn.Root=R;
  Cairn.Stack=Make(W,R,TEXT("Stack"),true);
  Cairn.Footing=Make(W,R,TEXT("Footing"),true);
  Cairn.Loose=Make(W,R,TEXT("Loose"),true);
  auto* PostC=Make(W,R,TEXT("Post"),true);
  auto* TagC=Make(W,R,TEXT("Tag"),false,false);
  Cairn.Cap=Make(W,R,TEXT("Cap"),true);
  Cairn.Can=Make(W,R,TEXT("Can"),true);
  Cairn.CanLabel=Make(W,R,TEXT("CanLabel"),false,false);
  Cairn.Lid=Make(W,R,TEXT("Lid"),true);
  if(!Cairn.Stack.IsValid()||!Cairn.Footing.IsValid()||!Cairn.Loose.IsValid()||!PostC||!TagC||!Cairn.Cap.IsValid()||!Cairn.Can.IsValid()||!Cairn.CanLabel.IsValid()||!Cairn.Lid.IsValid())
  {
   UE_LOG(LogS47LandCairn,Warning,TEXT("S47: land cairn: a mesh would not load; the place keeps its old shapes"));
   for(const auto& P:Cairn.All)if(auto* C=P.Get())C->DestroyComponent();
   Cairn.All.Reset();R->DestroyComponent();Cairn.Root.Reset();
   return false;
  }
  // what never moves on the root (the pieces' pivots: contract.json placing_m)
  Cairn.Can->SetRelativeLocation(ModelCm(CapX,CapY,Floor));Cairn.CanLabel->SetRelativeLocation(ModelCm(CapX,CapY,Floor));
  Cairn.Lid->SetRelativeLocation(ModelCm(CapX,CapY,LidZ));
  Cairn.Cap->SetRelativeTransform(CapAt(0));
  // each solid piece a node of the road's land (it comes and goes with it), pointed at as the place is; the capstone and the can their own
  const FString Use=FS47Places::UseId(PlaceId);
  for(const auto& P:Cairn.All)if(UStaticMeshComponent* C=P.Get())
  {
   const FS47Obj O=W->ObjAt(W->AdoptNode(C,RoadRoot,FString::Printf(TEXT("landplace:%s"),*C->GetName())));
   if(O&&C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)W->MarkUsable(O.I,C==Cairn.Cap.Get()?FString(TopUse):(C==Cairn.Can.Get()||C==Cairn.Lid.Get())?FString(CanUse):Use);
  }
  {
   FS47Interactable I;I.Id=TopUse;I.Range=3;
   I.Label=[]{if(!Cairn.bShown)return FString();return FString(Cairn.CapWant>.5?TEXT("Top stone / set it back"):TEXT("Top stone / lift it off"));};
   I.Use=[]{if(!Cairn.bShown)return;Cairn.CapWant=Cairn.CapWant>.5?0.:1.;
    UE_LOG(LogS47LandCairn,Display,TEXT("S47: land cairn: the top stone %s"),Cairn.CapWant>.5?TEXT("lifted off"):TEXT("set back"));};
   I.Examine=[]{if(!Cairn.bShown)return FString();
    return FString(TEXT("A flat stone laid on top, wider than the course under it. It sits too neatly to have been there long."));};
   M->Inter->Add(I);
  }
  {
   FS47Interactable I;I.Id=CanUse;I.Range=2.4;
   I.Label=[]{US47Main* Run=Cairn.Web.IsValid()?US47Main::Get(Cairn.Web.Get()):nullptr;if(!Cairn.bShown||!Run||Cairn.CapK<.8||!CanThere(Run))return FString();
    return FString(PageRead(Run)?TEXT("Reyes's coffee can / read the notebook again"):TEXT("A coffee can, its lid taped down / open it"));};
   I.Use=[]{US47Main* Run=Cairn.Web.IsValid()?US47Main::Get(Cairn.Web.Get()):nullptr;if(!Cairn.bShown||!Run||Cairn.CapK<.8||!CanThere(Run))return;
    if(FS47Predecessor* P=Trail(Run))P->ReadDoc(PageDoc);};
   M->Inter->Add(I);
  }
  Cairn.bReadBefore=PageRead(M);
  UE_LOG(LogS47LandCairn,Display,TEXT("S47: land cairn: drawn from /Game/LandPlaces/Cairn (%d of %d meshes)"),Present(),int32(UE_ARRAY_COUNT(Names)));
  return true;
 }
 // The walk box and the truck's circle, where the cairn stands now, there while the model is drawn. A truck parked where the cairn has
 // drifted to keeps it waiting (as S47LandPlaceFixes does for the basic shapes): no circle is put down on it.
 void Solid(US47Main* M,bool bOn)
 {
  AS47Web* W=Cairn.Web.Get();if(!W)return;
  for(const TCHAR* List:{TEXT("road"),TEXT("diner")})
  {
   TArray<FS47Rect>& Rows=W->CollidersMutable(List);
   FS47Rect* Row=Rows.FindByPredicate([](const FS47Rect& R){return R.Id==BoxId;});
   if(!Row){if(!bOn)continue;FS47Rect New;New.Id=BoxId;Row=&Rows[Rows.Add(New)];}
   Row->MinX=Cairn.Stand.X-WalkHalf;Row->MaxX=Cairn.Stand.X+WalkHalf;Row->MinZ=Cairn.Stand.Z-WalkHalf;Row->MaxZ=Cairn.Stand.Z+WalkHalf;Row->bEnabled=bOn;
  }
  Cairn.bSolidOn=bOn;
  IS47DriveArea* Leg=M&&M->World?M->World->LegArea(TEXT("road")):nullptr;if(!Leg)return;
  const FS47Obstacle Want=FS47Obstacle::Circle(Cairn.Stand.X,Cairn.Stand.Z,TruckR);
  bool bWait=false;
  if(bOn&&!(Cairn.Truck.bHave&&!S47LandPlaceFixes::IsAway(Cairn.Truck.Written)&&FMath::IsNearlyEqual(Cairn.Truck.Written.X,Want.X)&&FMath::IsNearlyEqual(Cairn.Truck.Written.Z,Want.Z)))
   if(const FS47Truck* Parked=(W->Area()==TEXT("road")||W->Area()==TEXT("diner"))&&M->World?M->World->TruckHere():nullptr)
    bWait=!S47LandPlaceFixes::TruckClear(Want,FVector2D(Parked->Position.X,Parked->Position.Z),FVector2D(Parked->HalfLength(),Parked->HalfWidth()).Size());
  S47LandPlaceFixes::HoldTruck(Leg->Obstacles,Cairn.Truck,bOn&&!bWait?&Want:nullptr);
  if(bWait&&!Cairn.bTruckWaits){UE_LOG(LogS47LandCairn,Display,TEXT("S47: land cairn: the truck stands where the cairn is now; its circle waits until the truck has left"));}
  Cairn.bTruckWaits=bWait;
 }
 // The model's round solid for S47LandPlaceFixes (the lights and marks outside it).
 void Contract(bool bOn)
 {
  if(!bOn){S47LandPlaceFixes::ClearModel(PlaceId);return;}
  S47LandPlaceFixes::FContract C;
  C.Shape=S47LandPlaceFixes::EShape::Round;C.Yaw=0;
  C.Centre=FVector(0,Height*.5,0);C.Size=FVector(2*RBase,Height,2*RBase);
  S47LandPlaceFixes::SetModel(PlaceId,C);
 }
 // The land scatters its plants and stones by cells that come in as the player nears: none left growing up through the gravel.
 void ClearPlants(double Dt,bool bNear)
 {
  AS47Web* W=Cairn.Web.Get();auto* Foot=Cairn.Footing.Get();
  if(!W||!Foot||!bNear||(Cairn.PlantsIn-=Dt)>0)return;
  Cairn.PlantsIn=1.5;
  // (the gravel reaches FootingR; a plant at its rim, where it is under the land, may stay)
  const FVector Mid=Foot->GetComponentLocation();
  const FBox Box(Mid-FVector(RimR*100,RimR*100,150),Mid+FVector(RimR*100,RimR*100,250));
  TArray<UInstancedStaticMeshComponent*> Comps;W->GetComponents<UInstancedStaticMeshComponent>(Comps);
  int32 Gone=0;
  for(UInstancedStaticMeshComponent* C:Comps)
  {
   if(!C||!C->GetStaticMesh()||!C->IsRegistered())continue;
   bool bTouched=false;
   for(const int32 I:C->GetInstancesOverlappingBox(Box,true))
   {
    FTransform T;if(!C->GetInstanceTransform(I,T,true)||T.GetScale3D().GetAbsMax()<=.001)continue;
    if(FVector2D(T.GetLocation()-Mid).Size()>RimR*100)continue;
    T.SetScale3D(FVector(.0001));C->UpdateInstanceTransform(I,T,true,false,true);bTouched=true;++Gone;
   }
   if(bTouched){C->MarkRenderStateDirty();if(auto* H=Cast<UHierarchicalInstancedStaticMeshComponent>(C))H->BuildTreeIfOutdated(false,true);}
  }
  if(Gone>0&&Cairn.PlantsGone==0){UE_LOG(LogS47LandCairn,Display,TEXT("S47: land cairn: the first %d scattered plants and stones on the gravel drawn in"),Gone);}
  Cairn.PlantsGone+=Gone;
 }
 void Show(US47Main* M,bool bOn)
 {
  if(Cairn.bShown==bOn)return;
  Cairn.bShown=bOn;
  Solid(M,bOn);Contract(bOn);
 }
 // What the trail and the night say: the can, its lid, the loose stones; the capstone toward where it is wanted.
 void Pose(US47Main* M,double Dt)
 {
  const bool bRead=PageRead(M);
  if(bRead&&!Cairn.bReadBefore&&!Dev.bOn)Cairn.CapWant=1;   // "Open the can" in the place's panel: the stone is off
  Cairn.bReadBefore=bRead;
  const double Want=Dev.bOn?(Dev.bLifted?1.:0.):Cairn.CapWant;
  Cairn.CapK=FMath::Clamp(Cairn.CapK+FMath::Sign(Want-Cairn.CapK)*Dt/CapSecs,FMath::Min(Cairn.CapK,Want),FMath::Max(Cairn.CapK,Want));
  if(auto* C=Cairn.Cap.Get())C->SetRelativeTransform(CapAt(Cairn.CapK));
  const bool bCan=CanThere(M);
  if(bCan!=Cairn.bCanShown)
  {
   Cairn.bCanShown=bCan;
   for(UStaticMeshComponent* C:{Cairn.Can.Get(),Cairn.CanLabel.Get(),Cairn.Lid.Get()})if(C)C->SetHiddenInGame(!bCan);
  }
  // the can is reached only with the stone off
  const ECollisionEnabled::Type Reach=bCan&&Cairn.CapK>.5?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision;
  for(UStaticMeshComponent* C:{Cairn.Can.Get(),Cairn.Lid.Get()})if(C&&C->GetCollisionEnabled()!=Reach)C->SetCollisionEnabled(Reach);
  const bool bAskew=bRead&&!Dev.bOn;
  if(bAskew!=Cairn.bLidAskew)
  {
   Cairn.bLidAskew=bAskew;
   if(auto* C=Cairn.Lid.Get())
   {
    // put back loosely: off its seat a little, turned, one edge up on the rim
    C->SetRelativeLocation(ModelCm(CapX+(bAskew?.022:0.),CapY+(bAskew?.018:0.),LidZ+(bAskew?.006:0.)));
    C->SetRelativeRotation(bAskew?FRotator(5,28,0):FRotator::ZeroRotator);
   }
  }
  const bool bLoose=!RingOut(M);
  if(bLoose!=Cairn.bLooseShown)
  {
   Cairn.bLooseShown=bLoose;
   if(auto* C=Cairn.Loose.Get()){C->SetHiddenInGame(!bLoose);C->SetCollisionEnabled(bLoose?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);}
   UE_LOG(LogS47LandCairn,Display,TEXT("S47: land cairn: the loose stones at its foot %s"),bLoose?TEXT("are there"):TEXT("are gone: they are the ring laid round it"));
  }
 }
}
using namespace S47LandCairnLocal;

bool Available(){static const bool bAll=Present()==int32(UE_ARRAY_COUNT(Names));return bAll&&!Off();}
double CapOff(){return Cairn.CapK;}
void SetBack()
{
 Cairn.CapWant=0;Cairn.CapK=0;
 if(auto* C=Cairn.Cap.Get())C->SetRelativeTransform(CapAt(0));
}
void DevPose(bool bOn,bool bLifted,bool bCan,bool bLoose)
{
 if(Dev.bOn&&!bOn)Cairn.CapWant=0;   // back to the game's own: on, as it was found
 Dev.bOn=bOn;Dev.bLifted=bLifted;Dev.bCan=bCan;Dev.bLoose=bLoose;
}

FVector2D ToPlace(double Mx,double My)
{
 // the model in Unreal's frame is (x, -y); turned by Yaw as Unreal turns (x toward y); Unreal's y is the place's z (south)
 const double A=FMath::DegreesToRadians(Yaw),X=Mx,Y=-My;
 return FVector2D(X*FMath::Cos(A)-Y*FMath::Sin(A),X*FMath::Sin(A)+Y*FMath::Cos(A));
}
double Seat(TConstArrayView<double> Ground){double Hi=-1e9;for(const double G:Ground)Hi=FMath::Max(Hi,G);return Ground.Num()?Hi:0.;}
FTransform CapAt(double K)
{
 // first straight up off its bed (a third of the way), then over and down beside the cairn, kept clear of the courses' batter
 const double Kc=FMath::Clamp(K,0.,1.),Up=FMath::Clamp(Kc/.35,0.,1.),T=FMath::Clamp((Kc-.35)/.65,0.,1.);
 const FVector Rest=ModelCm(CapX,CapY,Top),Down=ModelCm(AsideX,AsideY,AsideZ);
 // Blender turns it about x by AsideTilt, then about z by AsideYaw; with north flipped both turn the other way here
 const FQuat Aside=FQuat(FVector(0,0,1),FMath::DegreesToRadians(-AsideYaw))*FQuat(FVector(1,0,0),FMath::DegreesToRadians(-AsideTilt));
 const double Over=FMath::SmoothStep(0.,1.,T),High=Rest.Z+LiftArc*100*FMath::SmoothStep(0.,1.,Up);
 FVector At=FMath::Lerp(Rest,Down,Over);
 At.Z=FMath::Lerp(High,Down.Z,FMath::Pow(T,2.2));
 return FTransform(FQuat::Slerp(FQuat::Identity,Aside,Over),At);
}

void Update(US47Main* M,double Dt)
{
 if(!M||!M->Web||!Available())return;
 const bool bLive=M->IsFreeform()&&M->Freeform&&M->Freeform->Active()&&M->Freeform->Places&&M->Web->IsLoaded();
 if(Cairn.bBuilt&&Cairn.Web.Get()!=M->Web.Get())
 {
  // a new scene: what was held in the truck's list (the world's legs outlive it) is let go first
  if(IS47DriveArea* Leg=M->World?M->World->LegArea(TEXT("road")):nullptr)S47LandPlaceFixes::HoldTruck(Leg->Obstacles,Cairn.Truck,nullptr);
  S47LandPlaceFixes::ClearModel(PlaceId);
  Cairn=FCairn();
 }
 if(!bLive){if(Cairn.bShown)Show(M,false);return;}
 if(!Cairn.bBuilt&&!Build(M))return;
 if(!Cairn.Root.IsValid())return;
 auto& F=*M->Freeform;
 FVector World;bool bOnGround=false;
 if(!F.Places->Stand(PlaceId,World,bOnGround))return;
 if(!Cairn.bShown||!World.Equals(Cairn.Stand,.005))
 {
  // where it stands today (it drifts: never the spot it had before), on the land as it is planned there
  Cairn.Stand=World;F.Places->Spot(PlaceId,Cairn.PlaceX,Cairn.PlaceZ);
  const FVector Road=S47Legs::ORIGINS(TEXT("road"));
  const auto Ground=[&](double Mx,double My){const FVector2D O=ToPlace(Mx,My);return Road.Y+S47RoadTerrain::SurfaceY(Cairn.PlaceX+O.X,Cairn.PlaceZ+O.Y)-World.Y;};
  for(int32 K=0;K<ProbeCount;++K)Cairn.Ground[K]=Ground(Probe(K).X,Probe(K).Y);
  for(int32 K=0;K<8;++K){const double A=K*UE_DOUBLE_PI/4;Cairn.Rim[K]=Ground(FMath::Cos(A)*RimR,FMath::Sin(A)*RimR);}
  Cairn.Up=Seat(MakeArrayView(Cairn.Ground,ProbeCount));
  Cairn.Low=Cairn.Ground[0];for(const double G:Cairn.Ground)Cairn.Low=FMath::Min(Cairn.Low,G);
  if(auto* R=Cairn.Root.Get())R->SetWorldLocationAndRotation(S47Three::ToUE(World+FVector(0,Cairn.Up,0)),FRotator(0,Yaw,0));
  const bool bWas=Cairn.bShown;
  Cairn.bShown=false;Show(M,true);
  if(bWas)Solid(M,true);
  UE_LOG(LogS47LandCairn,Display,TEXT("S47: land cairn: stands at road %.1f %.1f facing the array (az %.0f), on %.2f m about the place's planned ground (its foot's ground %.2f to %.2f)"),
   Cairn.PlaceX,Cairn.PlaceZ,FaceAz,Cairn.Up,Cairn.Low,Cairn.Up);
 }
 // a truck that kept the circle waiting has gone
 if(Cairn.bTruckWaits)Solid(M,true);
 Pose(M,Dt);
 ClearPlants(Dt,M->Player&&FVector2D(M->Player->Pos.X-World.X,M->Player->Pos.Z-World.Z).Size()<160);
}

bool Audit(US47Main* M,TArray<FString>& Lines,bool bTrace)
{
 bool bOk=true;
 const auto Say=[&](bool bGood,const FString& What){Lines.Add(FString::Printf(TEXT("%s land cairn: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=bGood;};
 if(!Available()){Lines.Add(FString::Printf(TEXT("PASS land cairn: %d of %d meshes%s: the old shapes are drawn"),Present(),int32(UE_ARRAY_COUNT(Names)),Off()?TEXT(", -S47LandCairnOff"):TEXT("")));return true;}
 if(!Cairn.bBuilt||!Cairn.Root.IsValid()||!Cairn.bShown){Lines.Add(TEXT("PASS land cairn: not drawn yet (the place is not built, or not in Freeform)"));return true;}
 int32 Seen=0;for(const auto& P:Cairn.All)if(const UStaticMeshComponent* C=P.Get())Seen+=C->IsVisible()&&!C->bHiddenInGame?1:0;
 Say(Seen>=5,FString::Printf(TEXT("the model is placed at road %.1f %.1f facing the array (%d pieces drawn; the can %s, the loose stones %s)"),Cairn.PlaceX,Cairn.PlaceZ,Seen,
  Cairn.bCanShown?TEXT("there"):TEXT("not yet"),Cairn.bLooseShown?TEXT("at its foot"):TEXT("out in the ring")));
 const double Lo=Cairn.Low;
 Say(Cairn.Up-Lo<=-Z0-.02,FString::Printf(TEXT("the stack stands on the highest ground under its foot and its base course reaches the lowest (%.2f m of fall under it; the course goes %.2f m down)"),Cairn.Up-Lo,-Z0));
 double Worst=1e9;for(const double G:Cairn.Rim)Worst=FMath::Min(Worst,G-(Cairn.Up-RimDrop));
 Say(Worst>=-.05,FString::Printf(TEXT("the gravel round it meets the land at its rim (the lowest land at %.2f m out is %.2f m about its edge)"),RimR,Worst));
 if(bTrace&&M&&M->Web&&M->Web->GetWorld())
 {
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47LandCairnSeat),true);
  for(const auto& P:Cairn.All)if(UStaticMeshComponent* C=P.Get())Q.AddIgnoredComponent(C);
  double Most=0;FString Where;int32 Hits=0;
  for(int32 K=0;K<ProbeCount;++K)
  {
   const FVector2D O=ToPlace(Probe(K).X,Probe(K).Y);
   const FVector TopP=S47Three::ToUE(Cairn.Stand+FVector(O.X,30,O.Y)),Bottom=S47Three::ToUE(Cairn.Stand+FVector(O.X,-30,O.Y));
   FCollisionQueryParams Each=Q;FHitResult Hit;bool bFound=false;
   for(int32 Try=0;Try<16&&!bFound;++Try)
   {
    if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,TopP,Bottom,ECC_Visibility,Each))break;
    UPrimitiveComponent* C=Hit.GetComponent();if(!C)break;
    if(C->IsVisible()&&!C->bHiddenInGame&&!C->GetName().StartsWith(TEXT("S47Place_")))bFound=true;else Each.AddIgnoredComponent(C);
   }
   if(!bFound)continue;
   ++Hits;
   const double Drawn=Hit.ImpactPoint.Z/100.-Cairn.Stand.Y,Diff=Drawn-Cairn.Ground[K];
   Lines.Add(FString::Printf(TEXT("     land cairn: foot %d: drawn ground %.3f (%s), planned %.3f (%+.3f m), the stack on %.3f"),K,Drawn,*Hit.GetComponent()->GetName(),Cairn.Ground[K],Diff,Cairn.Up));
   if(FMath::Abs(Diff)>Most){Most=FMath::Abs(Diff);Where=FString::Printf(TEXT("foot %d"),K);}
  }
  Say(Hits==ProbeCount&&Most<=.05,FString::Printf(TEXT("the ground it was seated on is the drawn ground within 5 cm: the most %.3f m (%s), %d of %d probes found ground"),Most,*Where,Hits,ProbeCount));
 }
 return bOk;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool bCond,const FString& What){Lines.Add(FString::Printf(TEXT("%s land cairn: %s"),bCond?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=bCond;};
 // 1. the frame: built facing south, turned to face the array; the root's yaw does what ToPlace says
 const FVector2D Front=ToPlace(0,-1),Want(FMath::Sin(FMath::DegreesToRadians(FaceAz)),-FMath::Cos(FMath::DegreesToRadians(FaceAz)));
 const FVector Turned=FRotator(0,Yaw,0).RotateVector(FVector(0,100,0));
 Check(Front.Equals(Want,1e-6)&&FVector2D(Turned.X,Turned.Y).Equals(Want*100,1e-3)&&FMath::IsNearlyEqual(ToPlace(1,0).Size(),1.,1e-9),
  FString::Printf(TEXT("the model is built facing south and turned to face the array at az %.0f (its front %.3f %.3f in the place's x, z)"),FaceAz,Front.X,Front.Y));
 // 2. what stops a walker and the truck is inside what is drawn, and stands for something the driver sees
 Check(WalkHalf*UE_DOUBLE_SQRT_2<=StackMidR+.01&&TruckR<=StackMidR+.04&&Height>.45&&Height<1.62,
  FString::Printf(TEXT("the walk box (%.2f m square) and the truck's circle (r %.2f) are inside the stack (r %.2f at its narrowest); it stands %.2f m: over the truck's 0.45, under the eye's 1.62 (the array and the farm are seen over it)"),2*WalkHalf,TruckR,StackMidR,Height));
 // 3. what else stands at the place keeps its ground: Reyes's tag, F10's standing point, the ring at 2.6 m
 const FVector2D Tag(TagX,TagZ),Stand(0,5);
 const FBox2D Box(FVector2D(-WalkHalf,-WalkHalf),FVector2D(WalkHalf,WalkHalf));
 const double Near=FMath::Min(FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(Tag)),FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(Stand)));
 const double Gravel=FMath::Min(Tag.Size(),Stand.Size())-FootingR;
 Check(Near>=.6&&Gravel>=.6&&FootingR<2.6-.3,FString::Printf(TEXT("Reyes's tag and F10's standing point are clear of the walk box (%.2f m) and of the gravel (%.2f m); the ring's stones at 2.6 m lie past it"),Near,Gravel));
 // 4. the can fits the recess under the capstone, and the stone is off it when lifted
 const FTransform Rest=CapAt(0),Aside=CapAt(1),Mid=CapAt(.5);
 const double Clear=FVector2D(Aside.GetLocation().X-CapX*100,Aside.GetLocation().Y+CapY*100).Size()/100.;
 Check(RecessR-CanR>=.03&&Top-Floor>=CanH+.015&&FMath::IsNearlyEqual(Rest.GetLocation().Z,Top*100,1e-6)&&Rest.GetRotation().Equals(FQuat::Identity)&&Clear>.6&&Mid.GetLocation().Z>Top*100,
  FString::Printf(TEXT("the can (%.2f x %.2f m) fits the recess (%.2f across, %.2f deep); the top stone lifts over the cairn and is set down %.2f m off it"),2*CanR,CanH,2*RecessR,Top-Floor,Clear));
 // 5. the model follows the drift: nothing here is a fixed spot, the walk box is where the place stands
 Check(FS47Places::Drifts(PlaceId),TEXT("the cairn drifts (FS47Places::Drifts): the model stands where FS47Places::Stand says each time, the box and circle with it"));
 // 6. the hooks
 const FS47Places::FDef* Def=FS47Places::Def(PlaceId);
 bool bTag=false;for(const S47PredecessorText::FTagDef& T:S47PredecessorText::Tags())bTag|=FString(T.Place)==PlaceId&&FVector2D(T.OffX,T.OffZ).Equals(Tag,.01);
 const S47PredecessorText::FBookStep* Book=S47PredecessorText::BookStep(PageDoc);
 const FS47Happenings::FPlaceDef* Night=FS47Happenings::PlaceDef(TEXT("cairn_stones"));
 Check(Def&&Def->X==-320&&Def->Z==430&&bTag&&Book&&FString(Book->Where)==PlaceId&&Night&&FString(Night->Place)==PlaceId&&FString(Def->Finding).Contains(TEXT("post in the top")),
  TEXT("the hooks: the place at road -320 430, its finding (a post in the top, facing the array), Reyes's tag, the page under the top stone, the night's ring"));
 Check(true,FString::Printf(TEXT("%d of %d meshes of /Game/LandPlaces/Cairn are here%s: %s"),Present(),int32(UE_ARRAY_COUNT(Names)),Off()?TEXT(" (-S47LandCairnOff)"):TEXT(""),
  Available()?TEXT("the model stands at the cairn"):TEXT("the old shapes are shown (fallback)")));
 return bOk;
}
}
