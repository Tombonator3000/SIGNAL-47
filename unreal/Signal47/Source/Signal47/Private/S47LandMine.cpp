// LAND-PLACES-MINE-20261114 (→ M6, M1): see S47LandMine.h. The model's root stands on the place, turned by Yaw; under it every piece
// is placed in the meshes' own frame (Unreal: x east, y = -north, z up, centimetres; Blender's north is -y here).
#include "S47LandMine.h"
#include "S47BakedLand.h"
#include "S47Drive.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47PredecessorText.h"
#include "S47Props.h"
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
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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

 // ---- runde 4: the mountain and the mine inside it (Tools/landplaces/mine/cave_layout.py writes the table) ----
 struct FCavePiece{int32 Mesh,Mat,Group,Flags;double X,Y,Z,Pitch,Yaw,Roll,SX,SY,SZ,BX0,BX1,BY0,BY1;};
 enum ECaveFlag:int32{CaveSolid=1,CaveShadow=2,CaveUse=4,CaveFloor=8};
 enum ECaveGroup:int32{CaveExt=0,CaveIn=1,CaveRamp=2};
#include "S47LandMineCave.inl"
 constexpr int32 CaveCount=UE_ARRAY_COUNT(CavePieces);
 const TCHAR* const CaveFloorTag=TEXT("landplace:mine:cave");
 // the mountain's own rock (Cliff_03, _02, _01, Merlin's basalt cliff): its material clips the hollow
 bool Clipped(int32 Mesh){const FString P(CaveMeshes[Mesh]);return P.Contains(TEXT("SM_Cliff_0"))||P.Contains(TEXT("SM_BasaltCliff01"));}
 const TCHAR* const HillClip=TEXT("/Game/Rocket/MineCave/S47/M_MineCave_HillClip");
 bool CaveOff(){static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("S47MineCaveOff"));return bOff;}
 template<class T> T* LoadPath(const TCHAR* Path)
 {
  const FString Package(Path);
  if(Package.IsEmpty())return nullptr;
  if(!Package.StartsWith(TEXT("/Engine/"))&&!FPackageName::DoesPackageExist(Package))return nullptr;
  return LoadObject<T>(nullptr,*(Package+TEXT(".")+FPackageName::GetShortName(Package)),nullptr,LOAD_NoWarn|LOAD_Quiet);
 }
 int32 CavePresent()
 {
  int32 N=0;
  for(const TCHAR* P:CaveMeshes)N+=FString(P).StartsWith(TEXT("/Engine/"))||FPackageName::DoesPackageExist(P)?1:0;
  for(const TCHAR* P:CaveMats)N+=FString(P).IsEmpty()||FPackageName::DoesPackageExist(P)?1:0;
  N+=FPackageName::DoesPackageExist(HillClip)?1:0;
  return N;
 }
 constexpr int32 CaveWanted=UE_ARRAY_COUNT(CaveMeshes)+UE_ARRAY_COUNT(CaveMats)+1;

 struct FMine
 {
  bool bBuilt=false,bShown=false,bSolidOn=false;
  bool bCave=false;                       // the mountain and the mine inside it are drawn (round 4)
  TArray<TWeakObjectPtr<UStaticMeshComponent>> CaveComp;
  TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Clips;
  double Lift=0,CaveUp[CaveCount]={},CaveLand[CaveCount]={};
  double FloorCheckIn=0;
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

 // Round 4: the Cosmos pieces under the same root, after the round-3 ones. All or none: a piece that will not load leaves round 3 as it was.
 bool BuildCave(AS47Web* W,USceneComponent* R,int32 RoadRoot,const FString& Use)
 {
  if(!CaveAvailable())return false;
  TArray<UStaticMesh*> Meshes;TArray<UMaterialInterface*> Mats;
  for(const TCHAR* P:CaveMeshes)Meshes.Add(LoadPath<UStaticMesh>(P));
  for(const TCHAR* P:CaveMats)Mats.Add(LoadPath<UMaterialInterface>(P));
  UMaterialInterface* Hill=LoadPath<UMaterialInterface>(HillClip);
  bool bAll=Hill!=nullptr;
  for(int32 K=0;K<Meshes.Num();++K)if(!Meshes[K]){bAll=false;UE_LOG(LogS47LandMine,Warning,TEXT("S47: land mine: the mountain: %s would not load"),CaveMeshes[K]);}
  for(int32 K=1;K<Mats.Num();++K)if(!Mats[K]){bAll=false;UE_LOG(LogS47LandMine,Warning,TEXT("S47: land mine: the mountain: %s would not load"),CaveMats[K]);}
  if(!bAll){UE_LOG(LogS47LandMine,Warning,TEXT("S47: land mine: the mountain is not drawn; the mine stays as round 3"));return false;}
  Mine.CaveComp.Reset();Mine.Clips.Reset();
  for(int32 K=0;K<CaveCount;++K)
  {
   const FCavePiece& P=CavePieces[K];
   const FString Key=FString::Printf(TEXT("S47LandMineCave_%03d"),K);
   const bool bFixed=!(P.Flags&(CaveSolid|CaveUse|CaveFloor))&&P.Group!=CaveRamp&&!Clipped(P.Mesh);
   if(bFixed&&W->HasBakedOutposts())
   {
    if(auto* Baked=S47BakedLand::Find(W,Key)){Mine.CaveComp.Add(Baked);continue;}
    UE_LOG(LogS47LandMine,Warning,TEXT("S47: no baked %s, using live component"),*Key);
   }
   auto* C=NewObject<UStaticMeshComponent>(W,*Key);
   if(bFixed)C->ComponentTags.Add(TEXT("S47StaticLand"));
   C->SetupAttachment(R);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Meshes[P.Mesh]);
   C->SetCastShadow((P.Flags&CaveShadow)!=0);C->bCastContactShadow=false;
   C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetReceivesDecals(false);
   if(P.Mat>0)for(int32 Slot=0;Slot<FMath::Max(1,C->GetNumMaterials());++Slot)C->SetMaterial(Slot,Mats[P.Mat]);
   // the mountain's rock is not drawn inside the hollow: its own material, clipped by boxes set where it is seated
   if(Clipped(P.Mesh))if(UMaterialInstanceDynamic* D=C->CreateAndSetMaterialInstanceDynamic(0))Mine.Clips.Add(D);
   if(P.Flags&CaveSolid){C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);}
   else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   C->RegisterComponent();
   Mine.CaveComp.Add(C);
   const FS47Obj O=W->ObjAt(W->AdoptNode(C,RoadRoot,FString::Printf(TEXT("landplace:%s"),*C->GetName())));
   if(O&&(P.Flags&CaveUse))W->MarkUsable(O.I,Use);
  }
  // the round-3 drift's own timbers, winze and black give way to the long drift; the hill's back slope is clipped where it crossed it
  for(const TCHAR* Gone:{TEXT("Adit"),TEXT("Void")})
   if(auto* C=Mine.Comp[IndexOf(Gone)].Get()){C->SetHiddenInGame(true);C->SetVisibility(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
  if(auto* C=Mine.Comp[IndexOf(TEXT("Hill"))].Get())
  {
   C->SetMaterial(0,Hill);
   if(UMaterialInstanceDynamic* D=C->CreateAndSetMaterialInstanceDynamic(0))Mine.Clips.Add(D);
  }
  // round 5: the spoil heaps in the same material as the hill (one atlas, MineHill): the hill's and the mountain's ochre, not round 3's grey
  for(const TCHAR* Heap:{TEXT("HeapN"),TEXT("HeapS")})
   if(auto* C=Mine.Comp[IndexOf(Heap)].Get())for(int32 Slot=0;Slot<FMath::Max(1,C->GetNumMaterials());++Slot)C->SetMaterial(Slot,Hill);
  Mine.bCave=true;
  UE_LOG(LogS47LandMine,Display,TEXT("S47: land mine: the mountain and the mine inside it drawn from /Game/Rocket/MineCave (%d pieces, %d clipped)"),CaveCount,Mine.Clips.Num());
  return true;
 }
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
  BuildCave(W,R,RoadRoot,Use);
  // the brief's boarding across the portal: kept, not shown (the boards are off and stacked)
  if(auto* C=Mine.Comp[IndexOf(TEXT("Boards"))].Get()){C->SetHiddenInGame(true);C->SetVisibility(false);}
  UE_LOG(LogS47LandMine,Display,TEXT("S47: land mine: the Esperanza mine drawn from /Game/LandPlaces/Mine (%d of %d meshes)"),Present(),PieceCount);
  return true;
 }
 double RampF(double Y){return FMath::Clamp((Y-CaveRampY0)/(CaveRampY1-CaveRampY0),0.,1.);}
 double LiftAt(double Y){return Mine.Lift*RampF(Y);}
 // Round 5: the floor's own points, model metres (every floor piece of the table and the winze's hole, Step apart, edges included):
 // where the land must stay under the floor (Fn(X, Y, bWinze)). Seat, SeatCave and Audit ask the same points.
 void ForCaveFloor(double Step,TFunctionRef<void(double,double,bool)> Fn)
 {
  const auto Grid=[&](double X0,double X1,double Y0,double Y1,bool bWinze)
  {
   if(X1<=X0||Y1<=Y0)return;
   const int32 Nx=FMath::Max(1,FMath::CeilToInt((X1-X0)/Step)),Ny=FMath::Max(1,FMath::CeilToInt((Y1-Y0)/Step));
   for(int32 J=0;J<=Ny;++J)for(int32 I=0;I<=Nx;++I)Fn(X0+(X1-X0)*I/Nx,Y0+(Y1-Y0)*J/Ny,bWinze);
  };
  for(const FCavePiece& P:CavePieces)if(P.Flags&CaveFloor)Grid(P.BX0+.02,P.BX1-.02,FMath::Max(P.BY0,P0+.3)+.02,P.BY1-.02,false);
  Grid(CaveWinzeX0,CaveWinzeX1,CaveWinzeY0,CaveWinzeY1,true);
 }
 // what the floor (or the winze's black, CaveWinzeTop-.1 under it) must stand over the PLANNED land: the drawn land's triangles stand
 // up to some 6 cm over it in the hollows (round 4: 1 cm through the floor with 5 cm asked), and the audit asks 2 cm of the drawn
 inline constexpr double CaveFloorMargin=.12;
 double CaveUnder(bool bWinze){return CaveFloorMargin+(bWinze?.1-CaveWinzeTop:0.);}
 // Every piece on its ground. Ground: metres over the place's own height at a place offset (x east, z south).
 void Seat(TFunctionRef<double(double,double)> Ground)
 {
  double Hi=-1e9;
  for(int32 K=0;K<int32(UE_ARRAY_COUNT(SeatProbes));++K){const FVector2D O=PlaceOff(SeatProbes[K].X,SeatProbes[K].Y);Mine.SeatLand[K]=Ground(O.X,O.Y);Hi=FMath::Max(Hi,Mine.SeatLand[K]);}
  // round 5: in the mountain the drift's floor before its ramp lies on the sill too: the land under all of it, not only the adit's
  if(Mine.bCave)ForCaveFloor(.25,[&](double X,double Y,bool bWinze){if(RampF(Y)>0)return;const FVector2D O=PlaceOff(X,Y);Hi=FMath::Max(Hi,Ground(O.X,O.Y)+CaveUnder(bWinze)-RootLift);});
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
 // round 3's short drift: its walls' and the plank's boxes, not there when the long drift is drawn
 bool RoundThreeDrift(const FBlock& B){const FString W(B.What);return W.StartsWith(TEXT("the adit's"))||W.StartsWith(TEXT("the plank"));}
 // Round 4, each piece on its seat: the mountain's blocks on the lowest land under them and CaveSink further down (no foot in the
 // air on a slope); the drift and the room on the sill, lifted past the ramp as far as the land under the room asks (its floor
 // 5 cm over the land, the winze's black 10 cm over it); the clip boxes in the world, for the rock's and the hill's materials.
 void SeatCave(TFunctionRef<double(double,double)> Ground)
 {
  if(!Mine.bCave)return;
  // the lift: every floor point past the ramp's start, as the ramp lifts it (a point at Y rises RampF(Y) of the whole). Round 4 asked
  // the full lift at points on the ramp itself (and only every 0.75 m): the land stood 1 cm through the floor there.
  double Need=0;
  ForCaveFloor(.25,[&](double X,double Y,bool bWinze)
  {
   const double F=RampF(Y);if(F<=0)return;
   const FVector2D O=PlaceOff(X,Y);
   const double Want=Ground(O.X,O.Y)+CaveUnder(bWinze)-Mine.RootUp;
   if(Want>0)Need=FMath::Max(Need,Want/F);
  });
  if(Need>3.){UE_LOG(LogS47LandMine,Warning,TEXT("S47: land mine: the land under the drift asks a lift of %.2f m; held at 3 m"),Need);Need=3.;}
  Mine.Lift=Need;
  const double Tilt=FMath::RadiansToDegrees(FMath::Atan2(Mine.Lift,CaveRampY1-CaveRampY0));
  for(int32 K=0;K<CaveCount&&K<Mine.CaveComp.Num();++K)
  {
   const FCavePiece& P=CavePieces[K];
   double Up=P.Z+LiftAt(P.Y);
   if(P.Group==CaveExt)
   {
    double G=1e9;
    const double Cx=(P.BX0+P.BX1)/2,Cy=(P.BY0+P.BY1)/2;
    for(const FVector2D& D:{FVector2D(Cx,Cy),FVector2D(P.BX0,P.BY0),FVector2D(P.BX1,P.BY0),FVector2D(P.BX0,P.BY1),FVector2D(P.BX1,P.BY1),FVector2D(P.X,P.Y)})
    {const FVector2D O=PlaceOff(D.X,D.Y);G=FMath::Min(G,Ground(O.X,O.Y));}
    Mine.CaveLand[K]=G;
    Up=G-CaveSink+P.Z-Mine.RootUp;
   }
   Mine.CaveUp[K]=Up;
   FQuat Q(FRotator(P.Pitch,P.Yaw,P.Roll));
   if(P.Group==CaveRamp)Q=FQuat(FRotator(0,0,Tilt))*Q;   // (a positive roll lifts model north, into the mountain)
   if(auto* C=Mine.CaveComp[K].Get();C&&C->GetOwner()==Mine.Web.Get())
   {
    C->SetRelativeLocationAndRotation(FVector(P.X*100,-P.Y*100,Up*100),Q);
    C->SetRelativeScale3D(FVector(P.SX,P.SY,P.SZ));
   }
  }
  // the clip boxes, model metres to the world (the root is turned by a quarter: they stay boxes)
  const USceneComponent* R=Mine.Root.Get();if(!R)return;
  const FTransform T=R->GetComponentTransform();
  for(int32 B=0;B<int32(UE_ARRAY_COUNT(CaveClips));++B)
  {
   const double* C=CaveClips[B];
   const double L=C[6]>0?Mine.Lift:0.;
   FBox Box(ForceInit);
   for(int32 Corner=0;Corner<8;++Corner)
    Box+=T.TransformPosition(FVector(C[(Corner&1)?1:0]*100,-C[(Corner&2)?3:2]*100,(C[(Corner&4)?5:4]+((Corner&4)?L:0.))*100));
   for(const auto& D:Mine.Clips)if(UMaterialInstanceDynamic* Mi=D.Get())
   {
    Mi->SetVectorParameterValue(*FString::Printf(TEXT("Clip%d_Min"),B),FLinearColor(Box.Min.X,Box.Min.Y,Box.Min.Z,0));
    Mi->SetVectorParameterValue(*FString::Printf(TEXT("Clip%d_Max"),B),FLinearColor(Box.Max.X,Box.Max.Y,Box.Max.Z,0));
   }
  }
 }
 // The floor inside (S47Props' floors: asked before the walker's own trace, so the hill's and the rock's faces that the hollow cuts
 // through are never stood on): the drift on the sill, its ramp, the drift past it and the room, in the world's three metres.
 void CaveFloors(bool bOn)
 {
  AS47Props::RemoveFloors(CaveFloorTag);
  if(!bOn||!Mine.bCave)return;
  const double Y0=Mine.Stand.Y+Mine.RootUp;
  const auto Add=[&](double X0,double X1,double Ya,double Yb,double La,double Lb)
  {
   // model x across, y in: a place box (x = -y, z = -x); the ramp runs along place x, its low end (model ya) at place -ya
   const FBox2D Pl=ToPlace(FBox2D(FVector2D(X0,Ya),FVector2D(X1,Yb)));
   AS47Props::AddFloor(Mine.Stand.X+Pl.Min.X,Mine.Stand.X+Pl.Max.X,Mine.Stand.Z+Pl.Min.Y,Mine.Stand.Z+Pl.Max.Y,Y0+Lb,Y0+La,TEXT("x"),true,CaveFloorTag);
  };
  Add(-1.,1.,P0+.05,CaveRampY0,0,0);
  Add(-1.,1.,CaveRampY0,CaveRampY1,0,Mine.Lift);
  Add(-1.,1.,CaveRampY1,CaveRoomY0+.2,Mine.Lift,Mine.Lift);
  Add(CaveRoomX0-.5,CaveRoomX1+.5,CaveRoomY0,CaveRoomY1+.4,Mine.Lift,Mine.Lift);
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
    // round 4: the mouth's zone ends just in under the cap; the drift's and the room's take over (overlapping by more than a walker)
    TArray<FS47Rect>& Zones=W->ZonesMutable(List);
    const auto Zone=[&](const TCHAR* ZoneId,const FBox2D& Model,bool bWant)
    {
     FS47Rect* Z=Zones.FindByPredicate([ZoneId](const FS47Rect& R){return R.Id==ZoneId;});
     if(!Z&&bWant){FS47Rect New;New.Id=ZoneId;Z=&Zones[Zones.Add(New)];}
     if(!Z)return;
     const FBox2D A=ToPlace(Model);
     Z->MinX=Mine.Stand.X+A.Min.X;Z->MaxX=Mine.Stand.X+A.Max.X;Z->MinZ=Mine.Stand.Z+A.Min.Y;Z->MaxZ=Mine.Stand.Z+A.Max.Y;Z->bEnabled=bWant;
    };
    const bool bCave=bOn&&Mine.bCave;
    Zone(TEXT("landplace:mine:adit"),FBox2D(FVector2D(-OpenW/2-.1,P0-1.2),FVector2D(OpenW/2+.1,bCave?P0+1.2:AditEnd+.1)),bOn);
    Zone(TEXT("landplace:mine:drift"),FBox2D(FVector2D(CaveZoneDrift[0],CaveZoneDrift[2]),FVector2D(CaveZoneDrift[1],CaveZoneDrift[3])),bCave);
    Zone(TEXT("landplace:mine:room"),FBox2D(FVector2D(CaveZoneRoom[0],CaveZoneRoom[2]),FVector2D(CaveZoneRoom[1],CaveZoneRoom[3])),bCave);
   }
   TArray<FS47Rect>& Rows=W->CollidersMutable(List);
   const auto Box=[&](const FString& Id,const FBlock& B,bool bWant)
   {
    FS47Rect* Row=Rows.FindByPredicate([&Id](const FS47Rect& R){return R.Id==Id;});
    if(!Row){if(!bWant)return;FS47Rect New;New.Id=Id;Row=&Rows[Rows.Add(New)];}
    const FBox2D P=ToPlace(FBox2D(FVector2D(B.X0,B.Y0),FVector2D(B.X1,B.Y1)));
    Row->MinX=Mine.Stand.X+P.Min.X;Row->MaxX=Mine.Stand.X+P.Max.X;Row->MinZ=Mine.Stand.Z+P.Min.Y;Row->MaxZ=Mine.Stand.Z+P.Max.Y;Row->bEnabled=bWant;
   };
   N=0;
   for(const FBlock& B:BlockTable)
   {
    if(!B.bWalk)continue;
    Box(FString::Printf(TEXT("%s%d"),BoxId,N++),B,bOn&&!(Mine.bCave&&RoundThreeDrift(B)));
   }
   int32 C=0;
   for(const FBlock& B:CaveBlocks)if(B.bWalk)Box(FString::Printf(TEXT("%sc%d"),BoxId,C++),B,bOn&&Mine.bCave);
  }
  CaveFloors(bOn);
  IS47DriveArea* Leg=M&&M->World?M->World->LegArea(TEXT("road")):nullptr;if(!Leg){Mine.bSolidOn=bOn;return;}
  TArray<FBlock> Truckish(BlockTable,UE_ARRAY_COUNT(BlockTable));
  if(Mine.bCave)Truckish.Append(CaveBlocks,UE_ARRAY_COUNT(CaveBlocks));   // (round 4: the mountain's blocks)
  if(Mine.Drive.IsEmpty())
   for(const FBlock& B:Truckish)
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
  // round 4: none growing through the mountain's blocks (their footprints, a little inside their bounds)
  for(int32 K=0;K<Mine.CaveComp.Num();++K)
   if(CavePieces[K].Group==CaveExt&&(CavePieces[K].Flags&CaveSolid))if(const UStaticMeshComponent* C=Mine.CaveComp[K].Get())
    Boxes.Add(C->Bounds.GetBox().ExpandBy(FVector(-60,-60,150)));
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
   SeatCave(Ground);
   Mine.bShown=true;Mine.Drive.Reset();Solid(M,true);
   UE_LOG(LogS47LandMine,Display,TEXT("S47: land mine: stands at road %.1f %.1f facing east; the portal's sill %.2f m about the place's ground (%.2f over the highest ground under the adit)%s"),
    Mine.PlaceX,Mine.PlaceZ,Mine.RootUp,RootLift,Mine.bCave?*FString::Printf(TEXT("; in the mountain, the drift's floor rises %.2f m past its ramp"),Mine.Lift):TEXT(""));
  }
  // the props' floors are laid down again when the props are (AS47Props::Build): the cave's floor back if it went with them
  if(Mine.bCave&&Mine.bSolidOn&&(Mine.FloorCheckIn-=Dt)<=0)
  {
   Mine.FloorCheckIn=1.;
   const FVector2D In=PlaceOff(0,CaveRoomY0+2.);
   if(FMath::IsNaN(AS47Props::FloorAt(Mine.Stand.X+In.X,Mine.Stand.Z+In.Y)))CaveFloors(true);
  }
  ClearPlants(Dt,M->Player&&FVector2D(M->Player->Pos.X-World.X,M->Player->Pos.Z-World.Z).Size()<160);
 }
}
using namespace S47LandMineLocal;

bool Available(){static const bool bAll=Present()==PieceCount;return bAll&&!Off();}
bool CaveAvailable(){static const bool bAll=CavePresent()==CaveWanted;return bAll&&Available()&&!CaveOff();}
bool CaveShown(){return Mine.bCave&&Mine.bShown;}
double CaveLift(){return Mine.Lift;}
FCaveMeasures Cave(){return FCaveMeasures{P0,CaveDriftY1,CaveRoomX0,CaveRoomX1,CaveRoomY0,CaveRoomY1,CaveWinzeX0,CaveWinzeX1,CaveWinzeY0,CaveWinzeY1,CavePlankY};}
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
 const int32 Hidden=Mine.bCave?3:1;   // the boards across; in the mountain also round 3's short drift and its black
 Say(Seen==PieceCount-Hidden,FString::Printf(TEXT("the model is placed at road %.1f %.1f facing east (%d pieces drawn, the boards across hidden%s)"),Mine.PlaceX,Mine.PlaceZ,Seen,
  Mine.bCave?TEXT(", and round 3's drift and black under the mountain"):TEXT("")));
 if(Mine.bCave)
 {
  int32 CaveSeen=0;for(const auto& C:Mine.CaveComp)if(C.IsValid()&&C->IsVisible()&&!C->bHiddenInGame)++CaveSeen;
  Say(CaveSeen==CaveCount&&Mine.Clips.Num()>=6,FString::Printf(TEXT("the mountain and the mine inside it: %d of %d pieces drawn, %d materials clipping the hollow; the floor rises %.2f m past the ramp"),CaveSeen,CaveCount,Mine.Clips.Num(),Mine.Lift));
 }
 else Lines.Add(FString::Printf(TEXT("PASS land mine: round 3 as it was, no mountain (%d of %d of its Cosmos files and materials here%s)"),CavePresent(),CaveWanted,CaveOff()?TEXT(", -S47MineCaveOff"):TEXT("")));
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
  if(Mine.bCave)
  {
   // the drawn land (not the mine) under a model point, metres over the place's ground; NaN where none is found
   for(const auto& C:Mine.CaveComp)if(C.IsValid())Q.AddIgnoredComponent(C.Get());
   const auto Land=[&](double Mx,double My)
   {
    const FVector2D O=PlaceOff(Mx,My);
    const FVector Top=S47Three::ToUE(Mine.Stand+FVector(O.X,40,O.Y)),Bottom=S47Three::ToUE(Mine.Stand+FVector(O.X,-40,O.Y));
    FCollisionQueryParams Each=Q;FHitResult Hit;
    for(int32 Try=0;Try<16;++Try)
    {
     if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Top,Bottom,ECC_Visibility,Each))break;
     UPrimitiveComponent* C=Hit.GetComponent();if(!C)break;
     if(C->IsVisible()&&!C->bHiddenInGame&&!C->GetName().StartsWith(TEXT("S47Place_")))return Hit.ImpactPoint.Z/100.-Mine.Stand.Y;
     Each.AddIgnoredComponent(C);
    }
    return std::numeric_limits<double>::quiet_NaN();
   };
   // the mountain's blocks: their lowest point under the drawn land at each corner and the middle of their footprint (no foot in the air)
   double Deepest=1e9;FString At;int32 Probed=0;
   for(int32 K=0;K<CaveCount;++K)
   {
    const FCavePiece& P=CavePieces[K];const UStaticMeshComponent* C=Mine.CaveComp[K].Get();
    if(P.Group!=CaveExt||!(P.Flags&CaveSolid)||!C)continue;
    const double Low=C->Bounds.GetBox().Min.Z/100.-Mine.Stand.Y;
    for(const FVector2D& D:{FVector2D(P.X,P.Y),FVector2D(P.BX0,P.BY0),FVector2D(P.BX1,P.BY0),FVector2D(P.BX0,P.BY1),FVector2D(P.BX1,P.BY1)})
    {
     const double G=Land(D.X,D.Y);if(FMath::IsNaN(G))continue;
     ++Probed;if(G-Low<Deepest){Deepest=G-Low;At=FString(CaveMeshes[P.Mesh]);}
    }
   }
   Say(Probed>0&&Deepest>=.3,FString::Printf(TEXT("the mountain's blocks reach at least 0.3 m into the drawn land under every corner (the least %.2f m, %s; %d probes)"),Deepest,*FPackageName::GetShortName(At),Probed));
   // inside: the drawn land under the floor everywhere (every floor piece, 0.3 m apart), and well under the winze's black
   double Under=1e9,AtX=0,AtY=0,AtG=0;int32 Found=0;
   ForCaveFloor(.3,[&](double X,double Y,bool bWinze)
   {
    const double G=Land(X,Y);if(FMath::IsNaN(G))return;
    const double Floor=Mine.RootUp+LiftAt(Y)+(bWinze?CaveWinzeTop-.1:0.);
    ++Found;if(Floor-G<Under){Under=Floor-G;AtX=X;AtY=Y;AtG=G;}
   });
   Lines.Add(FString::Printf(TEXT("     land mine: inside, the drawn land comes nearest the floor at model %.2f %.2f: land %.3f, floor %.3f (sill %.3f, lift %.3f)"),AtX,AtY,AtG,AtG+Under,Mine.RootUp,Mine.Lift));
   Say(Found>0&&Under>=.02,FString::Printf(TEXT("the drawn land stays under the drift's and the room's floor and under the winze's black (at least %.2f m, %d probes)"),Under,Found));
  }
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
 // ---- round 4: the mountain and the mine inside it (the tables hold whether or not the Cosmos pack is here) ----
 {
  const auto In=[](const double* Z,double X,double Y,double R){return X>=Z[0]+R&&X<=Z[1]-R&&Y>=Z[2]+R&&Y<=Z[3]-R;};
  // 9. a walker goes from the mouth's zone into the drift's and on into the room's (each step inside one of them, shrunk by the walker)
  const double Mouth[4]={-OpenW/2-.1,OpenW/2+.1,P0-1.2,P0+1.2};
  double Went=0;
  for(double Y=P0-.5;Y<=CaveRoomY1;Y+=.05)
  {
   if(!(In(Mouth,0,Y,Walker)||In(CaveZoneDrift,0,Y,Walker)||In(CaveZoneRoom,0,Y,Walker)))break;
   Went=Y-P0;
  }
  Check(Went>10.,FString::Printf(TEXT("the mountain: a walker goes in from the mouth through the drift into the room, %.1f m past the portal (over 10)"),Went));
  // 10. the zones stay inside what is drawn: the drift's within its posts and lagging, the room's inside its shell, and every zone
  //     inside a clip box (no rock drawn where one walks)
  const double* Clip0=CaveClips[0];const double* Clip1=CaveClips[1];
  const bool bZonesIn=CaveZoneDrift[0]>=-(0.92-.085)-.001&&CaveZoneDrift[1]<=0.92-.085+.001&&CaveZoneRoom[0]>=Clip1[0]&&CaveZoneRoom[1]<=Clip1[1]&&CaveZoneRoom[3]<=Clip1[3]
   &&CaveZoneDrift[0]>=Clip0[0]&&CaveZoneDrift[1]<=Clip0[1]&&CaveZoneDrift[3]<=Clip1[3]&&CaveZoneDrift[2]>=P0;
  Check(bZonesIn,TEXT("the mountain: the drift's walk zone is within its posts, the room's within its shell, and no rock is drawn where one walks (both inside the clip boxes)"));
  // 11. the winze: its box holds the walker off the hole, the collar and the plank (no fall); the zone never reaches past the room
  const FBlock* Winze=nullptr;for(const FBlock& B:CaveBlocks)if(FString(B.What).StartsWith(TEXT("the winze")))Winze=&B;
  Check(Winze&&Winze->bWalk&&Winze->X0<=CaveWinzeX0-.1&&Winze->X1>=CaveWinzeX1+.1&&Winze->Y0<=CavePlankY&&Winze->Y1>=CaveWinzeY1+.1&&CaveWinzeY0>CaveZoneRoom[2]&&CaveWinzeY1<CaveZoneRoom[3],
   TEXT("the mountain: the winze stands in the room with a walk box round its hole, collar and plank: one looks down it, never falls in"));
  // 12. the mountain's truck boxes stand for what is drawn (over 0.45 m) and keep Reyes's tag and F10's stand clear (inside the drift and
  //     the room the walk zones win over them: AS47Walker::Walkable asks the zones first)
  bool bHigh=true,bOff=true;double Near=1e9;
  for(const FBlock& B:CaveBlocks)
  {
   if(!B.bTruck)continue;
   bHigh&=B.Height>.45;
   const FBox2D Bx(FVector2D(B.X0,B.Y0),FVector2D(B.X1,B.Y1));
   for(const FVector2D& Pt:{FVector2D(4.5,3.5),FVector2D(-5.,0.)})Near=FMath::Min(Near,FMath::Sqrt(Bx.ComputeSquaredDistanceToPoint(Pt)));
  }
  for(const FBlock& B:CaveBlocks)if(B.bWalk)bOff&=B.X1>CaveZoneRoom[0]-1.&&B.X0<CaveZoneRoom[1]+.5&&B.Y1>CaveZoneRoom[2]&&B.Y0<CaveZoneRoom[3]+.5;
  Check(bHigh&&Near>=.6&&bOff,FString::Printf(TEXT("the mountain: its truck boxes stand for rock over 0.45 m, Reyes's tag and F10's stand %.2f m clear of them; the room's walk boxes are in the room"),Near));
  // 13. the table itself: every piece names a mesh and a material it has; the shell's black and the floors are there
  int32 Bad=0,Black=0,Floors=0;
  for(const FCavePiece& P:CavePieces)
  {
   Bad+=(P.Mesh<0||P.Mesh>=int32(UE_ARRAY_COUNT(CaveMeshes))||P.Mat<0||P.Mat>=int32(UE_ARRAY_COUNT(CaveMats))||P.SX<=0||P.SY<=0||P.SZ<=0)?1:0;
   Black+=P.Mat>0&&FString(CaveMats[P.Mat]).EndsWith(TEXT("Black"))?1:0;Floors+=(P.Flags&CaveFloor)?1:0;
  }
  Check(Bad==0&&Black>=16&&Floors>=5,FString::Printf(TEXT("the mountain's table: %d pieces, %d black (the light-tight shell and the winze), %d floors, none wrong"),CaveCount,Black,Floors));
  // 14. without the pack (or -S47MineCaveOff) the mine is round 3: nothing of the mountain is asked for
  Check(CaveAvailable()==(CavePresent()==CaveWanted&&Available()&&!CaveOff()),FString::Printf(TEXT("the mountain: %d of %d Cosmos files and materials here%s: %s"),CavePresent(),CaveWanted,
   CaveOff()?TEXT(" (-S47MineCaveOff)"):TEXT(""),CaveAvailable()?TEXT("drawn"):TEXT("round 3 as it was (fallback, no error)")));
 }
 Check(true,FString::Printf(TEXT("%d of %d meshes of /Game/LandPlaces/Mine are here%s: %s"),Present(),PieceCount,Off()?TEXT(" (-S47LandMineOff)"):TEXT(""),
  Available()?TEXT("the model stands at the mine"):TEXT("the old shapes are shown (fallback)")));
 return bOk;
}
}
