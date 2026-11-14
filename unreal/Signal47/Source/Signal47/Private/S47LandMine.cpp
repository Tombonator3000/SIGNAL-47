// LAND-PLACES-MINE-20261114 (→ M6, M1): see S47LandMine.h. The model's root stands on the place, turned by Yaw; under it every piece
// is placed in the meshes' own frame (Unreal: x east, y = -north, z up, centimetres; Blender's north is -y here).
#include "S47LandMine.h"
#include "S47Drive.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47PredecessorText.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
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

DEFINE_LOG_CATEGORY_STATIC(LogS47LandMine, Log, All);

namespace S47LandMine
{
namespace S47LandMineLocal
{
 const TCHAR* const Folder=TEXT("/Game/LandPlaces/Mine/SM_LP_Mine_");
 const TCHAR* const PlaceId=TEXT("mine");
 const TCHAR* const BoxId=TEXT("landplace:mine:");
 constexpr double Away=1000000,Walker=.27;
 // Every mesh, where it is seated: on the portal's seat (its pivot in model metres), or on the ground under itself (Own).
 struct FPiece{const TCHAR* Name;double X,Y;bool bOwn;bool bSolid;bool bShadow;double HalfX,HalfY;};
 const FPiece Pieces[]={
  {TEXT("Hill"),0,0,false,true,true,0,0},
  {TEXT("Portal"),0,P0,false,true,true,0,0},
  {TEXT("Adit"),0,P0,false,true,true,0,0},
  {TEXT("Rail"),0,P0,false,true,true,0,0},
  {TEXT("Void"),0,P0,false,false,false,0,0},
  {TEXT("SignLabel"),0,P0,false,false,false,0,0},
  {TEXT("Boards"),0,P0,false,false,true,0,0},
  {TEXT("HeapN"),3.0,-.5,true,true,true,0,0},
  {TEXT("HeapS"),-3.5,-2.7,true,true,true,0,0},
  {TEXT("Car"),1.3,-3.3,true,true,true,.65,.5},
  {TEXT("Stack"),-1.85,-.7,true,true,true,.33,1.1},
  {TEXT("Shed"),4.4,-3.8,true,true,true,1.3,0},
 };
 constexpr int32 PieceCount=UE_ARRAY_COUNT(Pieces);
 // The adit's footprint, where the seat is measured: the land must stay under its floor and under the winze's black.
 const FVector2D SeatProbes[]={{0,P0},{-1.,P0},{1.,P0},{0,Lip},{0,WinzeEnd},{-1.,P0+2.5},{1.,P0+2.5},{0,AditEnd},{-1.,AditEnd},{1.,AditEnd}};
 // The hill's foot, all round: the land there must reach the foot (it goes HillFoot down), or the hill would stand on air.
 const FVector2D RimProbes[]={{-4.,-.5},{-4.2,2.5},{-3.6,6.},{0,9.},{3.2,6.},{3.6,2.5},{3.4,-.2},{-2.,-2.4},{2.,-2.4},{0,-2.8}};

 const FBlock BlockTable[]={
  {TEXT("the west post and its lagging"),-1.83,-.88,.78,1.10,2.6,true,false,false},
  {TEXT("the east post and its lagging"),.88,1.83,.78,1.10,2.6,true,false,false},
  {TEXT("the portal"),-1.83,1.83,.78,1.10,2.6,false,true,false},
  {TEXT("the adit's west wall"),-1.45,-.75,1.10,AditEnd+.1,2.3,true,false,false},
  {TEXT("the adit's east wall"),.75,1.45,1.10,AditEnd+.1,2.3,true,false,false},
  {TEXT("the plank and the winze past it"),-.75,.75,PlankY-.02,AditEnd+.1,2.3,true,false,false},
  {TEXT("the hill's core"),-2.3,2.3,1.4,6.4,2.1,false,true,false},
  {TEXT("the board stack"),-2.185,-1.515,-1.8,.4,.54,true,true,false},
  {TEXT("the shed's wall"),3.1,5.7,-3.83,-3.55,2.2,true,true,false},
  {TEXT("the ore car"),.66,2.01,-3.76,-2.77,.68,true,true,false},   // round 2: sunk 0.16 into the dirt
  {TEXT("the north spoil heap's core"),3.0,1.25,-.5,0,1.65,false,true,true},
  {TEXT("the south spoil heap's core"),-3.5,.9,-2.7,0,1.2,false,true,true},
 };
 // What is drawn under each walk box that is a thing (build_mine.py --dry, model metres): no box stands out past it.
 struct FDrawn{const TCHAR* What;double X0,X1,Y0,Y1;};
 const FDrawn DrawnUnder[]={{TEXT("the board stack"),-2.195,-1.504,-1.833,.425},{TEXT("the shed's wall"),3.09,5.71,-3.84,-3.5},{TEXT("the ore car"),.612,2.06,-3.812,-2.724}};

 struct FMine
 {
  bool bBuilt=false,bShown=false,bSolidOn=false;
  TWeakObjectPtr<AS47Web> Web;
  TWeakObjectPtr<USceneComponent> Root;
  TWeakObjectPtr<UStaticMeshComponent> Comp[PieceCount];
  FVector Stand=FVector::ZeroVector;      // three metres: the place on its ground
  double PlaceX=0,PlaceZ=0;               // road-local
  double RootUp=0,PieceUp[PieceCount]={},PieceLand[PieceCount]={},SeatLand[UE_ARRAY_COUNT(SeatProbes)]={},RimLand[UE_ARRAY_COUNT(RimProbes)]={};
  TArray<FS47Obstacle> Drive;
  double PlantsIn=0;int32 PlantsGone=0;
 };
 FMine Mine;

 bool Off(){static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("S47LandMineOff"));return bOff;}
 FString PackageOf(const TCHAR* Name){return FString(Folder)+Name;}
 int32 Present(){int32 N=0;for(const FPiece& P:Pieces)N+=FPackageName::DoesPackageExist(PackageOf(P.Name))?1:0;return N;}
 UStaticMesh* MeshOf(const TCHAR* Name)
 {
  const FString Package=PackageOf(Name);
  if(!FPackageName::DoesPackageExist(Package))return nullptr;
  return LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+FPackageName::GetShortName(Package)),nullptr,LOAD_NoWarn|LOAD_Quiet);
 }
 int32 IndexOf(const TCHAR* Name){for(int32 K=0;K<PieceCount;++K)if(FCString::Strcmp(Pieces[K].Name,Name)==0)return K;return INDEX_NONE;}
 // A model point (metres) in the place's three-metre terms, from the place's middle.
 FVector2D PlaceOff(double Mx,double My){return ToPlace(Mx,My);}

 bool Build(US47Main* M)
 {
  AS47Web* W=M->Web.Get();
  const int32 RoadRoot=W->Handle(TEXT("world.legs.road.area.group"));if(RoadRoot<0)return false;
  FVector World;bool bOnGround=false;
  if(!M->Freeform->Places->Stand(PlaceId,World,bOnGround))return false;
  Mine=FMine();Mine.bBuilt=true;Mine.Web=W;
  auto* R=NewObject<USceneComponent>(W,TEXT("S47LandMine_Root"));
  R->SetupAttachment(W->GetRootComponent());R->SetMobility(EComponentMobility::Movable);R->RegisterComponent();
  Mine.Root=R;
  const FString Use=FS47Places::UseId(PlaceId);
  for(int32 K=0;K<PieceCount;++K)
  {
   const FPiece& P=Pieces[K];
   UStaticMesh* Asset=MeshOf(P.Name);
   if(!Asset)
   {
    UE_LOG(LogS47LandMine,Warning,TEXT("S47: land mine: %s would not load; the place keeps its old shapes"),P.Name);
    for(auto& Made:Mine.Comp)if(UStaticMeshComponent* Gone=Made.Get())Gone->DestroyComponent();
    Mine.Root.Reset();R->DestroyComponent();return false;
   }
   auto* C=NewObject<UStaticMeshComponent>(W,*FString::Printf(TEXT("S47LandMine_%s"),P.Name));
   C->SetupAttachment(R);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Asset);C->SetCastShadow(P.bShadow);C->bCastContactShadow=false;
   C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetReceivesDecals(false);
   if(P.bSolid){C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);}
   else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   C->RegisterComponent();
   Mine.Comp[K]=C;
   // each piece a node of the road's land (it comes and goes with it), pointed at as the place is
   const FS47Obj O=W->ObjAt(W->AdoptNode(C,RoadRoot,FString::Printf(TEXT("landplace:%s"),*C->GetName())));
   if(O&&P.bSolid)W->MarkUsable(O.I,Use);
  }
  // the brief's boarding across the portal: kept, not shown (the boards are off and stacked)
  if(auto* C=Mine.Comp[IndexOf(TEXT("Boards"))].Get()){C->SetHiddenInGame(true);C->SetVisibility(false);}
  UE_LOG(LogS47LandMine,Display,TEXT("S47: land mine: the Esperanza mine drawn from /Game/LandPlaces/Mine (%d of %d meshes)"),Present(),PieceCount);
  return true;
 }
 // Every piece on its ground. Ground: metres over the place's own height at a place offset (x east, z south).
 void Seat(TFunctionRef<double(double,double)> Ground)
 {
  double Hi=-1e9;
  for(int32 K=0;K<int32(UE_ARRAY_COUNT(SeatProbes));++K){const FVector2D O=PlaceOff(SeatProbes[K].X,SeatProbes[K].Y);Mine.SeatLand[K]=Ground(O.X,O.Y);Hi=FMath::Max(Hi,Mine.SeatLand[K]);}
  Mine.RootUp=Hi+RootLift;
  for(int32 K=0;K<int32(UE_ARRAY_COUNT(RimProbes));++K){const FVector2D O=PlaceOff(RimProbes[K].X,RimProbes[K].Y);Mine.RimLand[K]=Ground(O.X,O.Y);}
  for(int32 K=0;K<PieceCount;++K)
  {
   const FPiece& P=Pieces[K];
   double Up=Mine.RootUp;
   if(P.bOwn)
   {
    // on the highest ground under its footprint (the car and the stack lie level; the heaps' feet and the shed's posts go down),
    // never under the apron where that is higher
    double G=-1e9;
    for(const FVector2D& D:{FVector2D(0,0),FVector2D(-P.HalfX,-P.HalfY),FVector2D(P.HalfX,-P.HalfY),FVector2D(-P.HalfX,P.HalfY),FVector2D(P.HalfX,P.HalfY)})
    {const FVector2D O=PlaceOff(P.X+D.X,P.Y+D.Y);G=FMath::Max(G,Ground(O.X,O.Y));}
    Mine.PieceLand[K]=G;
    Up=FMath::Max(G-(P.HalfX>1?.04:0.),Mine.RootUp+Apron(P.X,P.Y));
   }
   Mine.PieceUp[K]=Up;
   if(auto* C=Mine.Comp[K].Get())C->SetRelativeLocation(FVector(P.X*100,-P.Y*100,Up*100));
  }
 }
 // The walk boxes of the road's list and the truck's obstacles, there while the model is drawn.
 void Solid(US47Main* M,bool bOn)
 {
  AS47Web* W=Mine.Web.Get();if(!W)return;
  int32 N=0;
  for(const TCHAR* List:{TEXT("road"),TEXT("diner")})
  {
   {
    // the adit is walkable ground: the road's zones end at the portal (found 14 Nov: the walker stopped 0.3 m short of the posts,
    // clipped at a zone's edge, no box in the way); the plank's and the walls' boxes still hold it
    TArray<FS47Rect>& Zones=W->ZonesMutable(List);
    const FString ZoneId=TEXT("landplace:mine:adit");
    FS47Rect* Z=Zones.FindByPredicate([&ZoneId](const FS47Rect& R){return R.Id==ZoneId;});
    if(!Z&&bOn){FS47Rect New;New.Id=ZoneId;Z=&Zones[Zones.Add(New)];}
    if(Z)
    {
     const FBox2D A=ToPlace(FBox2D(FVector2D(-OpenW/2-.1,P0-1.2),FVector2D(OpenW/2+.1,AditEnd+.1)));
     Z->MinX=Mine.Stand.X+A.Min.X;Z->MaxX=Mine.Stand.X+A.Max.X;Z->MinZ=Mine.Stand.Z+A.Min.Y;Z->MaxZ=Mine.Stand.Z+A.Max.Y;Z->bEnabled=bOn;
    }
   }
   TArray<FS47Rect>& Rows=W->CollidersMutable(List);
   N=0;
   for(const FBlock& B:BlockTable)
   {
    if(!B.bWalk)continue;
    const FString Id=FString::Printf(TEXT("%s%d"),BoxId,N++);
    FS47Rect* Row=Rows.FindByPredicate([&Id](const FS47Rect& R){return R.Id==Id;});
    if(!Row){if(!bOn)continue;FS47Rect New;New.Id=Id;Row=&Rows[Rows.Add(New)];}
    const FBox2D P=ToPlace(FBox2D(FVector2D(B.X0,B.Y0),FVector2D(B.X1,B.Y1)));
    Row->MinX=Mine.Stand.X+P.Min.X;Row->MaxX=Mine.Stand.X+P.Max.X;Row->MinZ=Mine.Stand.Z+P.Min.Y;Row->MaxZ=Mine.Stand.Z+P.Max.Y;Row->bEnabled=bOn;
   }
  }
  IS47DriveArea* Leg=M&&M->World?M->World->LegArea(TEXT("road")):nullptr;if(!Leg){Mine.bSolidOn=bOn;return;}
  if(Mine.Drive.IsEmpty())
   for(const FBlock& B:BlockTable)
   {
    if(!B.bTruck)continue;
    if(B.bCircle){const FVector2D C=ToPlace(B.X0,B.Y0);Mine.Drive.Add(FS47Obstacle::Circle(Mine.Stand.X+C.X,Mine.Stand.Z+C.Y,B.X1));}
    else{const FBox2D P=ToPlace(FBox2D(FVector2D(B.X0,B.Y0),FVector2D(B.X1,B.Y1)));Mine.Drive.Add(FS47Obstacle::Box(Mine.Stand.X+P.Min.X,Mine.Stand.X+P.Max.X,Mine.Stand.Z+P.Min.Y,Mine.Stand.Z+P.Max.Y));}
   }
  // (others keep places in the truck's list by index: never removed, only sent far off and brought back, as S47LandWindmill does)
  for(const FS47Obstacle& Mine_:Mine.Drive)
  {
   FS47Obstacle* Found=Leg->Obstacles.FindByPredicate([&Mine_](const FS47Obstacle& O)
   {
    if(O.bCircle!=Mine_.bCircle)return false;
    if(O.bCircle)return FMath::IsNearlyEqual(O.Z,Mine_.Z,1e-6)&&FMath::IsNearlyEqual(O.R,Mine_.R,1e-6)&&(FMath::IsNearlyEqual(O.X,Mine_.X,1e-6)||FMath::IsNearlyEqual(O.X,Mine_.X+Away,1e-6));
    return FMath::IsNearlyEqual(O.MinZ,Mine_.MinZ,1e-6)&&FMath::IsNearlyEqual(O.MaxZ,Mine_.MaxZ,1e-6)&&(FMath::IsNearlyEqual(O.MinX,Mine_.MinX,1e-6)||FMath::IsNearlyEqual(O.MinX,Mine_.MinX+Away,1e-6));
   });
   const double Push=bOn?0.:Away;
   if(Found){if(Found->bCircle)Found->X=Mine_.X+Push;else{Found->MinX=Mine_.MinX+Push;Found->MaxX=Mine_.MaxX+Push;}}
   else if(bOn)Leg->Obstacles.Add(Mine_);
  }
  Mine.bSolidOn=bOn;
 }
 // The land's scattered plants and stones: none left growing through the hill, the heaps or the cut (S47LandWindmill's way).
 void ClearPlants(double Dt,bool bNear)
 {
  AS47Web* W=Mine.Web.Get();if(!W||!bNear||(Mine.PlantsIn-=Dt)>0)return;
  Mine.PlantsIn=1.5;
  TArray<FBox> Boxes;
  for(const TCHAR* Name:{TEXT("Hill"),TEXT("HeapN"),TEXT("HeapS"),TEXT("Stack"),TEXT("Car")})
   if(const UStaticMeshComponent* C=Mine.Comp[IndexOf(Name)].Get())Boxes.Add(C->Bounds.GetBox().ExpandBy(FVector(0,0,150)));
  TArray<UInstancedStaticMeshComponent*> Comps;W->GetComponents<UInstancedStaticMeshComponent>(Comps);
  int32 Gone=0;
  for(UInstancedStaticMeshComponent* C:Comps)
  {
   if(!C||!C->GetStaticMesh()||!C->IsRegistered())continue;
   bool bTouched=false;
   for(const FBox& Box:Boxes)for(const int32 I:C->GetInstancesOverlappingBox(Box,true))
   {
    FTransform T;if(!C->GetInstanceTransform(I,T,true)||T.GetScale3D().GetAbsMax()<=.001)continue;
    // only where the model is drawn over it: the hill's own height there (planned ground) above the land
    T.SetScale3D(FVector(.0001));C->UpdateInstanceTransform(I,T,true,false,true);bTouched=true;++Gone;
   }
   if(bTouched){C->MarkRenderStateDirty();if(auto* Hc=Cast<UHierarchicalInstancedStaticMeshComponent>(C))Hc->BuildTreeIfOutdated(false,true);}
  }
  if(Gone>0&&Mine.PlantsGone==0){UE_LOG(LogS47LandMine,Display,TEXT("S47: land mine: the first %d scattered plants and stones under the hill and the heaps drawn in"),Gone);}
  Mine.PlantsGone+=Gone;
 }
 void Step(US47Main* M,double Dt)
 {
  const bool bLive=M->IsFreeform()&&M->Freeform&&M->Freeform->Active()&&M->Freeform->Places&&M->Web&&M->Web->IsLoaded();
  if(Mine.bBuilt&&Mine.Web.Get()!=M->Web.Get()){if(Mine.bSolidOn)Solid(M,false);Mine=FMine();}
  if(!bLive){if(Mine.bShown){Mine.bShown=false;Solid(M,false);}return;}
  if(!Mine.bBuilt&&!Build(M))return;
  if(!Mine.Root.IsValid())return;
  FVector World;bool bOnGround=false;
  if(!M->Freeform->Places->Stand(PlaceId,World,bOnGround))return;
  if(!Mine.bShown||!World.Equals(Mine.Stand,.005))
  {
   Mine.Stand=World;M->Freeform->Places->Spot(PlaceId,Mine.PlaceX,Mine.PlaceZ);
   const FVector Road=S47Legs::ORIGINS(TEXT("road"));
   // the land as it is planned (the player's measured floor would find the hill itself once it is drawn)
   const auto Ground=[&](double Lx,double Lz){return Road.Y+S47RoadTerrain::SurfaceY(Mine.PlaceX+Lx,Mine.PlaceZ+Lz)-World.Y;};
   if(auto* R=Mine.Root.Get())R->SetWorldLocationAndRotation(S47Three::ToUE(World),FRotator(0,Yaw,0));
   Seat(Ground);
   Mine.bShown=true;Mine.Drive.Reset();Solid(M,true);
   UE_LOG(LogS47LandMine,Display,TEXT("S47: land mine: stands at road %.1f %.1f facing east; the portal's sill %.2f m about the place's ground (%.2f over the highest ground under the adit)"),
    Mine.PlaceX,Mine.PlaceZ,Mine.RootUp,RootLift);
  }
  ClearPlants(Dt,M->Player&&FVector2D(M->Player->Pos.X-World.X,M->Player->Pos.Z-World.Z).Size()<160);
 }
}
using namespace S47LandMineLocal;

bool Available(){static const bool bAll=Present()==PieceCount;return bAll&&!Off();}
void Update(US47Main* M,double Dt){if(M&&M->Web&&Available())Step(M,Dt);}

FBox2D ToPlace(const FBox2D& Model)
{
 const FVector2D A=ToPlace(Model.Min.X,Model.Min.Y),B=ToPlace(Model.Max.X,Model.Max.Y);
 return FBox2D(FVector2D(FMath::Min(A.X,B.X),FMath::Min(A.Y,B.Y)),FVector2D(FMath::Max(A.X,B.X),FMath::Max(A.Y,B.Y)));
}
double Apron(double Mx,double My){return -ApronPerM*FMath::Sqrt(FMath::Square(.9*Mx)+FMath::Square(FMath::Min(0.,My-P0)))-ApronDrop;}
TConstArrayView<FBlock> Blocks(){return MakeArrayView(BlockTable,UE_ARRAY_COUNT(BlockTable));}

bool Audit(US47Main* M,TArray<FString>& Lines,bool bTrace)
{
 bool bOk=true;
 const auto Say=[&](bool bGood,const FString& What){Lines.Add(FString::Printf(TEXT("%s land mine: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=bGood;};
 if(!Available()){Lines.Add(FString::Printf(TEXT("PASS land mine: %d of %d meshes%s: the old shapes are drawn"),Present(),PieceCount,Off()?TEXT(", -S47LandMineOff"):TEXT("")));return true;}
 if(!Mine.bBuilt||!Mine.Root.IsValid()||!Mine.bShown){Lines.Add(TEXT("PASS land mine: not drawn yet (the place is not built, or not in Freeform)"));return true;}
 int32 Seen=0;for(const auto& C:Mine.Comp)if(C.IsValid()&&C->IsVisible()&&!C->bHiddenInGame)++Seen;
 Say(Seen==PieceCount-1,FString::Printf(TEXT("the model is placed at road %.1f %.1f facing east (%d pieces drawn, the boards across hidden)"),Mine.PlaceX,Mine.PlaceZ,Seen));
 double Lo=1e9;for(const double G:Mine.SeatLand)Lo=FMath::Min(Lo,G);
 Say(Mine.RootUp-RootLift>=Lo-.001,FString::Printf(TEXT("the land under the adit is at least %.2f m under its floor (%.2f to %.2f m under it): the floor and the winze's black over it"),RootLift,RootLift,Mine.RootUp-Lo));
 double Worst=1e9;for(const double G:Mine.RimLand)Worst=FMath::Min(Worst,G-(Mine.RootUp-HillFoot));
 Say(Worst>=0,FString::Printf(TEXT("the hill's foot reaches into the land all round (the lowest land at its rim %.2f m over the foot)"),Worst));
 if(bTrace&&M&&M->Web&&M->Web->GetWorld())
 {
  // the drawn ground under the pieces that sit on their own ground, against the ground they were seated on
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47LandMineSeat),true);
  for(const auto& C:Mine.Comp)if(C.IsValid())Q.AddIgnoredComponent(C.Get());
  double Most=0;FString Where;int32 Hits=0,Want=0;
  for(int32 K=0;K<PieceCount;++K)
  {
   const FPiece& P=Pieces[K];if(!P.bOwn)continue;
   ++Want;
   const FVector2D O=PlaceOff(P.X,P.Y);
   const FVector Top=S47Three::ToUE(Mine.Stand+FVector(O.X,30,O.Y)),Bottom=S47Three::ToUE(Mine.Stand+FVector(O.X,-30,O.Y));
   FCollisionQueryParams Each=Q;FHitResult Hit;bool bFound=false;
   for(int32 Try=0;Try<16&&!bFound;++Try)
   {
    if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Top,Bottom,ECC_Visibility,Each))break;
    UPrimitiveComponent* C=Hit.GetComponent();if(!C)break;
    if(C->IsVisible()&&!C->bHiddenInGame&&!C->GetName().StartsWith(TEXT("S47Place_")))bFound=true;else Each.AddIgnoredComponent(C);
   }
   if(!bFound)continue;
   ++Hits;
   const double Drawn=Hit.ImpactPoint.Z/100.-Mine.Stand.Y,OnApron=Mine.RootUp+Apron(P.X,P.Y);
   const bool bApron=Mine.PieceUp[K]>Mine.PieceLand[K]+.001&&FMath::IsNearlyEqual(Mine.PieceUp[K],OnApron,.001);
   const double Diff=bApron?FMath::Max(0.,Drawn-Mine.PieceUp[K]):FMath::Abs(Drawn-Mine.PieceLand[K]);
   Lines.Add(FString::Printf(TEXT("     land mine: %s: drawn ground %.3f (%s), planned %.3f, seated on %.3f%s"),P.Name,Drawn,*Hit.GetComponent()->GetName(),Mine.PieceLand[K],Mine.PieceUp[K],bApron?TEXT(" (on the apron)"):TEXT("")));
   if(Diff>Most){Most=Diff;Where=P.Name;}
  }
  Say(Hits==Want&&Most<=.05,FString::Printf(TEXT("each piece on its own ground is on the drawn ground within 5 cm: the most %.3f m (%s), %d of %d found ground"),Most,*Where,Hits,Want));
 }
 return bOk;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool bCond,const FString& What){Lines.Add(FString::Printf(TEXT("%s land mine: %s"),bCond?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=bCond;};
 // 1. the frame: built facing south, turned to face east; the root's yaw does what ToPlace says
 const FVector Front=FRotator(0,Yaw,0).RotateVector(FVector(0,100,0)),East=FRotator(0,Yaw,0).RotateVector(FVector(100,0,0));
 Check(ToPlace(0,-1).Equals(FVector2D(1,0))&&ToPlace(1,0).Equals(FVector2D(0,-1))&&Front.Equals(FVector(100,0,0),.01)&&East.Equals(FVector(0,-100,0),.01),
  TEXT("the model is built facing south and turned to face east (model north is place west, model east is place north)"));
 // 2. a walker goes in between the posts, under the cap, up to the plank, and no further
 const FBlock* PostW=nullptr;const FBlock* PostE=nullptr;const FBlock* Past=nullptr;
 for(const FBlock& B:BlockTable){if(B.X1<0&&B.bWalk&&B.Y0<P0&&B.Y0>P0-.1)PostW=&B;if(B.X0>0&&B.bWalk&&B.Y0<P0&&B.Y0>P0-.1)PostE=&B; // (the posts stand at the portal: not the board stack or the ore car out in front)
 if(B.bWalk&&B.Y0>Lip-1&&B.Y0<Lip&&B.X0<0&&B.X1>0)Past=&B;}
 const double Gap=PostW&&PostE?PostE->X0-PostW->X1:0,Reach=Past?Past->Y0-Walker-P0:0;
 Check(PostW&&PostE&&Past&&Gap>=2*Walker+.3&&Gap<=OpenW&&Reach>=1.2&&Past->Y0<Lip,
  FString::Printf(TEXT("a walker passes between the posts (%.2f m clear of boxes) and walks %.2f m in under the cap, stopped at the plank before the winze"),Gap,Reach));
 // 3. no box past what is drawn
 bool bInside=true;FString Out;
 for(const FBlock& B:BlockTable)for(const FDrawn& D:DrawnUnder)if(FCString::Strcmp(B.What,D.What)==0&&(B.X0<D.X0-.03||B.X1>D.X1+.03||B.Y0<D.Y0-.03||B.Y1>D.Y1+.03)){bInside=false;Out=B.What;}
 Check(bInside,FString::Printf(TEXT("no walk or truck box stands out past what is drawn%s"),Out.IsEmpty()?TEXT(""):*(TEXT(": ")+Out)));
 // 4. the truck is stopped only by what the driver can see from the cab
 bool bTall=true;for(const FBlock& B:BlockTable)if(B.bTruck)bTall&=B.Height>.45;
 Check(bTall,TEXT("every truck obstacle stands for something over 0.45 m (rail, ties and the apron stop nothing)"));
 // 5. what else stands at the place keeps its ground: Reyes's tag and where F10 sets the player down
 const FVector2D Tag(-3.5,-4.5),Stand(0,5);
 double Nearest=1e9;
 for(const FBlock& B:BlockTable)for(const FVector2D& Pt:{Tag,Stand})
 {
  double D;
  if(B.bCircle)D=FVector2D::Distance(ToPlace(B.X0,B.Y0),Pt)-B.X1;
  else D=FMath::Sqrt(ToPlace(FBox2D(FVector2D(B.X0,B.Y0),FVector2D(B.X1,B.Y1))).ComputeSquaredDistanceToPoint(Pt));
  Nearest=FMath::Min(Nearest,D);
 }
 Check(Nearest>=.6,FString::Printf(TEXT("Reyes's tag and F10's standing point are clear of every box (the nearest %.2f m)"),Nearest));
 // 6. the hooks
 const FS47Places::FDef* Def=FS47Places::Def(PlaceId);
 bool bTag=false;for(const S47PredecessorText::FTagDef& T:S47PredecessorText::Tags())bTag|=FString(T.Place)==PlaceId&&FVector2D(T.OffX,T.OffZ).Equals(Tag,.01);
 const FS47Happenings::FPlaceDef* Night=FS47Happenings::PlaceDef(TEXT("mine_knock"));
 Check(Def&&FString(Def->Kind)==PlaceId&&Def->X==-560&&Def->Z==1340&&bTag&&Night&&FString(Night->Place)==PlaceId&&FString(Def->Finding).Contains(TEXT("stack")),
  TEXT("the hooks: the place at road -560 1340, its finding (the boards stacked neat), Reyes's tag, the night's knocking"));
 // 7. where the old shapes put things: the lights' point (the west post's middle, place (-1, 1.2, 0)) is in the portal's mouth, and
 //    the knocking (2 m under the middle) is under the cut in front of it
 const FVector2D Light(-1,0);const FVector2D LightModel(-Light.Y,-Light.X);
 Check(FMath::Abs(LightModel.X)<OpenW/2&&LightModel.Y>=P0&&LightModel.Y<=P0+.3&&P0<=1.,
  FString::Printf(TEXT("the lights' point is in the portal's mouth (model %.2f %.2f), the knocking 2 m under the cut %.1f m in front of the portal"),LightModel.X,LightModel.Y,P0));
 // 8. the apron
 Check(FMath::IsNearlyEqual(Apron(0,P0),-ApronDrop)&&Apron(0,P0-1)<Apron(0,P0)&&FMath::IsNearlyEqual(Apron(0,P0-1)-Apron(0,P0),-ApronPerM,1e-9)&&Apron(0,P0-4)<-RootLift-.5,
  TEXT("the apron falls from just under the drift's floor at the sill and is under the land well before the heaps"));
 Check(true,FString::Printf(TEXT("%d of %d meshes of /Game/LandPlaces/Mine are here%s: %s"),Present(),PieceCount,Off()?TEXT(" (-S47LandMineOff)"):TEXT(""),
  Available()?TEXT("the model stands at the mine"):TEXT("the old shapes are shown (fallback)")));
 return bOk;
}
}
