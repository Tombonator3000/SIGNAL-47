// LAND-PLACES-LINESHACK-20261114 (→ M6, M1): see S47LandLineShack.h. Unreal's frame for the shack is its own ground: x east, y south,
// z up, centimetres (the meshes come in so: Blender's north is -y here), under a root that stands on the place at the seat's height.
#include "S47LandLineShack.h"
#include "S47BakedLand.h"
#include "S47Drive.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47LandPlaceFixes.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47Props.h"
#include "S47Predecessor.h"
#include "S47PredecessorText.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47OpenLand.h"
#include "CollisionQueryParams.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47LandLineShack, Log, All);

namespace S47LandLineShack
{
namespace S47LandLineShackLocal
{
 const TCHAR* const Folder=TEXT("/Game/LandPlaces/LineShack/SM_LP_Shack_");
 const TCHAR* const Names[]={TEXT("Walls"),TEXT("Floor"),TEXT("Roof"),TEXT("Stones"),TEXT("Step"),TEXT("Door"),TEXT("BackDoor"),TEXT("Sash"),TEXT("Glass"),
  TEXT("Stove"),TEXT("Cot"),TEXT("Table"),TEXT("Shelf"),TEXT("Can"),TEXT("Barrel"),TEXT("Rail"),TEXT("Lamp"),TEXT("LampGlass"),TEXT("Calendar"),TEXT("Page"),TEXT("Tally")};
 const TCHAR* const PlaceId=TEXT("shack");
 const TCHAR* const PageDoc=TEXT("book_shack");
 const TCHAR* const DoorUse=TEXT("ff:shack:door");
 const TCHAR* const BoxId=TEXT("landplace:shack:m");
 const TCHAR* const FloorTag=TEXT("landplace:shack");
 // Each mesh's origin in the shack's frame (Unreal cm; contract.json placing_m, Blender (x, y, z) m -> (x, -y, z) cm). The rest at 0.
 const FVector DoorHinge(-246,-130,20),BackHinge(155,186,20),CanAt(216.8,45,137.2),LampAt(-200,75,96),CalNail(-140,-168.6,180),PageAt(-149,-168.7,138);
 const FVector LampLight(-200,75,118);
 constexpr double CalTilt=4,DoorSecs=1.1,LampLumens=1600,LampRadius=600,GlassGlow=14,ChimneyGlow=45;
 // The corners the shack is seated on (NE, NW, SW, SE; z south), a hand outside the stones
 const double CornerX[4]={HalfX,-HalfX,-HalfX,HalfX},CornerZ[4]={-HalfZ,-HalfZ,HalfZ,HalfZ};

 struct FShack
 {
  bool bBuilt=false,bShown=false,bSeated=false;
  TWeakObjectPtr<AS47Web> Web;
  TWeakObjectPtr<USceneComponent> Root;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> All;
  TWeakObjectPtr<UStaticMeshComponent> Door,Back,Step,Glass,LampGlass,Calendar,Page,Walls;
  TWeakObjectPtr<UPointLightComponent> Light;
  TWeakObjectPtr<UMaterialInstanceDynamic> GlassMat,ChimneyMat;
  FVector Stand=FVector::ZeroVector;      // three metres, the area's frame: the place on its ground
  double PlaceX=0,PlaceZ=0;               // road-local
  double Up=0,StepUp=0,DoorGround=0,StepGround=0,Ground[4]={0,0,0,0};
  double DoorDeg=DoorAjar,DoorWant=DoorAjar,PlantsIn=0;int32 PlantsGone=0;
  float LampK=0.f,LampShown=-1.f;double LampAge=99;
  TArray<S47LandPlaceFixes::FTruckHold> Truck;
  bool bSolidOn=false,bDoorShutOn=false;
 };
 FShack Shack;
 struct FDev{bool bOn=false;double Door=DoorAjar;float Lamp=0.f;bool bPage=false;} Dev;

 // LAND-PLACES-FIXES (Tom: the foundation stones a little too light, the wood too clean): the atlas materials' Tint, set per piece on
 // a dynamic instance when the shack is built. 0 = the models as they were made. (The atlas' roughness is a baked map: left to the editor.)
 TAutoConsoleVariable<int32> CVarTone(TEXT("s47.look.LandPlaceTone"),1,TEXT("LAND-PLACES-FIXES: 1 (default) darkens the line shack's foundation stones and weathers its wood; the windmill tank's water is smoother, with a moon glint. 0 = the old look (read when the place is built)."));
 // LAND-PLACES2-20261126 (the second pass on Tom's list: the stones still a little bright, the wood still clean): s47.look.LandPlaces2 1 =
 // a further step down on the same "Tint" parameter, per piece (stones darker, the roof the most weathered, the door and sash the least), values only,
 // no new asset. Default 1 (Tom 26 Nov: looks on; 0 = the first pass). Read when the shack is built. The windmill's water reads the same variable (S47LandWindmill).
 TAutoConsoleVariable<int32> CVarLandPlaces2(TEXT("s47.look.LandPlaces2"),1,TEXT("LAND-PLACES2: 1 (default) = second look pass on the land places (line shack stones and wood darker and more weathered, mill tank water blacker and mirror-smooth for the moon's reflection). (default 1, Tom 26 Nov) 0 = the first pass (s47.look.LandPlaceTone). Read when a place is built."));
 void Tone(UStaticMeshComponent* C,const FLinearColor& Tint)
 {
  if(!C)return;
  for(int32 I=0;I<C->GetNumMaterials();++I)
  {
   UMaterialInterface* Mat=C->GetMaterial(I);if(!Mat)continue;
   UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Mat,C);if(!Mid)continue;
   Mid->SetVectorParameterValue(TEXT("Tint"),Tint);C->SetMaterial(I,Mid);
  }
 }
 bool Off(){static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("S47LandShackOff"));return bOff;}
 FString PackageOf(const TCHAR* Name){return FString(Folder)+Name;}
 UStaticMesh* MeshOf(const TCHAR* Name)
 {
  const FString Package=PackageOf(Name);
  if(!FPackageName::DoesPackageExist(Package))return nullptr;
  return LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+FPackageName::GetShortName(Package)),nullptr,LOAD_NoWarn|LOAD_Quiet);
 }
 int32 Present(){int32 N=0;for(const TCHAR* Name:Names)N+=FPackageName::DoesPackageExist(PackageOf(Name))?1:0;return N;}

 UStaticMeshComponent* Make(AS47Web* W,USceneComponent* Parent,const TCHAR* Mesh,bool bSolid,bool bShadow=true)
 {
  UStaticMesh* Asset=MeshOf(Mesh);if(!Asset||!Parent)return nullptr;
  const FString Key=FString::Printf(TEXT("S47LandShack_%s"),Mesh);
  // The step follows the ground. Moving parts, lamp and evidence keep the live root.
  static const TSet<FString> Fixed={TEXT("Walls"),TEXT("Floor"),TEXT("Roof"),TEXT("Stones"),TEXT("Stove"),TEXT("Cot"),TEXT("Table"),TEXT("Shelf"),TEXT("Barrel"),TEXT("Rail"),TEXT("Sash")};
  const bool bFixed=Fixed.Contains(Mesh);
  if(bFixed&&W->HasBakedOutposts())
  {
   if(auto* Baked=S47BakedLand::Find(W,Key))
   {
    Shack.All.Add(Baked);
    return Baked;
   }
   UE_LOG(LogS47LandLineShack,Warning,TEXT("S47: no baked %s, using live component"),*Key);
  }
  auto* C=NewObject<UStaticMeshComponent>(W,*Key);
  if(bFixed)C->ComponentTags.Add(TEXT("S47StaticLand"));
  C->SetupAttachment(Parent);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Asset);C->SetCastShadow(bShadow);C->bCastContactShadow=false;
  C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetReceivesDecals(false);
  if(bSolid){C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);}
  else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->RegisterComponent();
  Shack.All.Add(C);
  return C;
 }
 UMaterialInstanceDynamic* Glowing(UStaticMeshComponent* C)
 {
  if(!C||!C->GetMaterial(0))return nullptr;
  UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(C->GetMaterial(0),C);
  Mid->SetScalarParameterValue(TEXT("Glow"),0.f);C->SetMaterial(0,Mid);
  return Mid;
 }
 FS47Predecessor* Trail(US47Main* M){return M&&M->Freeform?M->Freeform->Predecessor.Get():nullptr;}
 bool PageThere(US47Main* M)
 {
  if(Dev.bOn)return Dev.bPage;
  const FS47Predecessor* P=Trail(M);
  return P&&P->BookDue(PageDoc)&&!P->Found(PageDoc);   // behind the calendar until it is taken down
 }
 double DoorK(){return FMath::Clamp(Shack.DoorDeg/DoorOpen,0.,1.);}
 bool DoorShut(){return Shack.DoorDeg<60.;}

 bool Build(US47Main* M)
 {
  AS47Web* W=M->Web.Get();
  const int32 RoadRoot=W->Handle(TEXT("world.legs.road.area.group"));if(RoadRoot<0||!IsValid(M->Inter))return false;
  FVector World;bool bOnGround=false;
  if(!M->Freeform->Places->Stand(PlaceId,World,bOnGround))return false;
  Shack=FShack();Shack.bBuilt=true;Shack.Web=W;
  auto* R=NewObject<USceneComponent>(W,TEXT("S47LandShack_Root"));
  R->SetupAttachment(W->GetRootComponent());R->SetMobility(EComponentMobility::Movable);R->RegisterComponent();
  Shack.Root=R;
  for(const TCHAR* Name:{TEXT("Walls"),TEXT("Floor"),TEXT("Roof"),TEXT("Stones"),TEXT("Stove"),TEXT("Cot"),TEXT("Table"),TEXT("Shelf"),TEXT("Barrel"),TEXT("Rail")})
  {
   UStaticMeshComponent* C=Make(W,R,Name,true);if(!C){Shack.Root.Reset();return false;}
   if(FCString::Strcmp(Name,TEXT("Walls"))==0)Shack.Walls=C;
  }
  // the glass and the thin things are not in the way of a look or the lamp's sight line; the window's frame is (it is wood)
  Shack.Step=Make(W,R,TEXT("Step"),true);
  Shack.Door=Make(W,R,TEXT("Door"),true);
  Shack.Back=Make(W,R,TEXT("BackDoor"),true);
  Make(W,R,TEXT("Sash"),true);
  Shack.Glass=Make(W,R,TEXT("Glass"),false,false);
  auto* CanC=Make(W,R,TEXT("Can"),true);
  auto* LampC=Make(W,R,TEXT("Lamp"),true);
  Shack.LampGlass=Make(W,R,TEXT("LampGlass"),false,false);
  Shack.Calendar=Make(W,R,TEXT("Calendar"),true,false);
  Shack.Page=Make(W,R,TEXT("Page"),false,false);
  auto* TallyC=Make(W,R,TEXT("Tally"),false,false);
  if(!Shack.Step.IsValid()||!Shack.Door.IsValid()||!Shack.Back.IsValid()||!Shack.Glass.IsValid()||!CanC||!LampC||!Shack.LampGlass.IsValid()||!Shack.Calendar.IsValid()||!Shack.Page.IsValid()||!TallyC)
  {
   UE_LOG(LogS47LandLineShack,Warning,TEXT("S47: land line shack: a mesh would not load; the place keeps its old shapes"));
   for(const auto& P:Shack.All)if(auto* C=P.Get();C&&C->GetOwner()==W)C->DestroyComponent();
   Shack.All.Reset();R->DestroyComponent();Shack.Root.Reset();
   return false;
  }
  // what never moves on the root
  Shack.Door->SetRelativeLocation(DoorHinge);Shack.Back->SetRelativeLocation(BackHinge);Shack.Back->SetRelativeRotation(FRotator(0,-BackOpen,0));
  CanC->SetRelativeLocation(CanAt);LampC->SetRelativeLocation(LampAt);Shack.LampGlass->SetRelativeLocation(LampAt);
  Shack.Calendar->SetRelativeLocation(CalNail);Shack.Page->SetRelativeLocation(PageAt);
  Shack.GlassMat=Glowing(Shack.Glass.Get());Shack.ChimneyMat=Glowing(Shack.LampGlass.Get());
  if(CVarTone.GetValueOnGameThread()!=0||CVarLandPlaces2.GetValueOnGameThread()!=0)
  {
   // the stones a shade down, the planks greyed and dulled by weather (no per-frame work: set once)
   const bool bTwo=CVarLandPlaces2.GetValueOnGameThread()!=0;   // LAND-PLACES2: the further step (see CVarLandPlaces2)
   const FLinearColor StoneTint=bTwo?FLinearColor(.50f,.49f,.47f,1.f):FLinearColor(.72f,.71f,.69f,1.f),WoodTint=bTwo?FLinearColor(.50f,.46f,.41f,1.f):FLinearColor(.70f,.66f,.61f,1.f);
   const FLinearColor StepTint(.44f,.43f,.42f,1.f),RoofTint(.40f,.38f,.35f,1.f),HandledTint(.58f,.53f,.47f,1.f);   // LAND-PLACES2 only
   for(const auto& P:Shack.All)if(UStaticMeshComponent* C=P.Get())
   {
    if(C==Shack.Glass.Get()||C==Shack.LampGlass.Get())continue;
    FString N=C->GetName();
    if(C->GetOwner()!=W)for(const FName Tag:C->GetOwner()->Tags)
    {
     if(Tag.ToString().StartsWith(TEXT("S47LandPart."))){N=Tag.ToString();break;}
    }
    if(N.EndsWith(TEXT("_Stones")))Tone(C,StoneTint);
    else if(N.EndsWith(TEXT("_Step")))Tone(C,bTwo?StepTint:StoneTint);
    else if(bTwo&&N.EndsWith(TEXT("_Roof")))Tone(C,RoofTint);
    else if(bTwo&&(N.EndsWith(TEXT("_Door"))||N.EndsWith(TEXT("_BackDoor"))||N.EndsWith(TEXT("_Sash"))))Tone(C,HandledTint);
    else if(N.EndsWith(TEXT("_Walls"))||N.EndsWith(TEXT("_Floor"))||N.EndsWith(TEXT("_Roof"))||N.EndsWith(TEXT("_Door"))||N.EndsWith(TEXT("_BackDoor"))||N.EndsWith(TEXT("_Sash"))||N.EndsWith(TEXT("_Rail")))Tone(C,WoodTint);
   }
  }
  {
   auto* L=NewObject<UPointLightComponent>(W,TEXT("S47LandShack_LampLight"));
   L->SetupAttachment(R);L->SetMobility(EComponentMobility::Movable);
   L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0.f);L->SetAttenuationRadius(LampRadius);L->SetLightColor(FLinearColor(1.f,.70f,.40f));
   L->SetCastShadows(true);L->SetSourceRadius(4.f);L->SetVisibility(false);
   L->RegisterComponent();L->SetRelativeLocation(LampLight);
   Shack.Light=L;
  }
  // each solid piece a node of the road's land (it comes and goes with it), pointed at as the place is; the door its own
  const FString Use=FS47Places::UseId(PlaceId);
  for(const auto& P:Shack.All)if(UStaticMeshComponent* C=P.Get())
  {
   if(C->GetOwner()!=W){W->MarkBakedUsable(C,Use);continue;}
   const FS47Obj O=W->ObjAt(W->AdoptNode(C,RoadRoot,FString::Printf(TEXT("landplace:%s"),*C->GetName())));
   if(O&&C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)W->MarkUsable(O.I,C==Shack.Door.Get()?FString(DoorUse):Use);
  }
  {
   FS47Interactable I;I.Id=DoorUse;I.Range=2.5;
   I.Label=[]{if(!Shack.bShown)return FString();return FString(DoorShut()?TEXT("Plank door / push it open"):TEXT("Plank door / pull it to"));};
   I.Use=[]{if(!Shack.bShown)return;Shack.DoorWant=DoorShut()?DoorOpen:0.;
    UE_LOG(LogS47LandLineShack,Display,TEXT("S47: land line shack: the door %s"),Shack.DoorWant>1?TEXT("pushed open"):TEXT("pulled to"));};
   I.Examine=[]{if(!Shack.bShown)return FString();
    return FString(TEXT("A plank door on two strap hinges, its bolt rusted back. Up the inside of the frame, in pencil, somebody has kept a count."));};
   M->Inter->Add(I);
  }
  UE_LOG(LogS47LandLineShack,Display,TEXT("S47: land line shack: drawn from /Game/LandPlaces/LineShack (%d of %d meshes)"),Present(),int32(UE_ARRAY_COUNT(Names)));
  return true;
 }
 // Where the shack and its door stone sit, from the ground under them. Ground: metres over the place's own height at an offset.
 void SeatAll(TFunctionRef<double(double,double)> GroundAt)
 {
  for(int32 K=0;K<4;++K)Shack.Ground[K]=GroundAt(CornerX[K],CornerZ[K]);
  Shack.DoorGround=GroundAt(-HalfX-.3,(DoorZ0+DoorZ1)*.5);
  Shack.StepGround=GroundAt(StepX,StepZ);
  Shack.Up=Seat(Shack.Ground,Shack.DoorGround);
  Shack.StepUp=StepAt(Shack.Up,Shack.StepGround);
  if(auto* C=Shack.Step.Get())C->SetRelativeLocation(FVector(StepX*100,StepZ*100,(Shack.StepUp-Shack.Up)*100));
 }
 void Pose()
 {
  if(auto* C=Shack.Door.Get())C->SetRelativeRotation(FRotator(0,Shack.DoorDeg,0));
  const bool bPage=Shack.Page.IsValid()&&!Shack.Page->bHiddenInGame;
  if(auto* C=Shack.Calendar.Get())C->SetRelativeRotation(FQuat(FVector(1,0,0),FMath::DegreesToRadians(bPage?CalTilt:0.)));
  // the lamp: chimney and window glass glow with it, a warm light in the room
  const float K=Dev.bOn?Dev.Lamp:Shack.LampK;
  if(FMath::Abs(K-Shack.LampShown)>.002f)
  {
   Shack.LampShown=K;
   if(auto* Mid=Shack.GlassMat.Get())Mid->SetScalarParameterValue(TEXT("Glow"),float(GlassGlow)*K);
   if(auto* Mid=Shack.ChimneyMat.Get())Mid->SetScalarParameterValue(TEXT("Glow"),float(ChimneyGlow)*K);
   if(auto* L=Shack.Light.Get()){L->SetVisibility(K>.01f);L->SetIntensity(float(LampLumens)*K);}
  }
 }
 // The walk boxes of the road's list and the truck's obstacles, there while the model is drawn.
 void Solid(US47Main* M,bool bOn)
 {
  AS47Web* W=Shack.Web.Get();if(!W)return;
  const TArray<FBox2D> Boxes=WalkBoxes(true);   // (the last one is the doorway's: on while the door is shut or ajar)
  const bool bShut=DoorShut();
  for(const TCHAR* List:{TEXT("road"),TEXT("diner")})
  {
   TArray<FS47Rect>& Rows=W->CollidersMutable(List);
   for(int32 K=0;K<Boxes.Num();++K)
   {
    const FString Id=FString::Printf(TEXT("%s%d"),BoxId,K);
    const bool bThis=bOn&&(K<Boxes.Num()-1||bShut);
    FS47Rect* Row=Rows.FindByPredicate([&Id](const FS47Rect& R){return R.Id==Id;});
    if(!Row){if(!bThis)continue;FS47Rect New;New.Id=Id;Row=&Rows[Rows.Add(New)];}
    Row->MinX=Shack.Stand.X+Boxes[K].Min.X;Row->MaxX=Shack.Stand.X+Boxes[K].Max.X;Row->MinZ=Shack.Stand.Z+Boxes[K].Min.Y;Row->MaxZ=Shack.Stand.Z+Boxes[K].Max.Y;Row->bEnabled=bThis;
   }
  }
  Shack.bSolidOn=bOn;Shack.bDoorShutOn=bShut;
  // Tom d98 («Man kan ikke gå inn i line shack»): the floor inside is what one stands on (AS47Walker::FloorAt reads the props' floors
  // before the land's), at its own height, while the model is drawn
  AS47Props::RemoveFloors(FloorTag);
  if(bOn)
  {
   const double In=HalfX-WallIn,InZ=HalfZ-WallIn,Y=Shack.Stand.Y+Shack.Up+Floor;
   AS47Props::AddFloor(Shack.Stand.X-In,Shack.Stand.X+In,Shack.Stand.Z-InZ,Shack.Stand.Z+InZ,Y,Y,TEXT("x"),true,FloorTag);
  }
  IS47DriveArea* Leg=M&&M->World?M->World->LegArea(TEXT("road")):nullptr;if(!Leg)return;
  // the shack's box, the barrel, the rail: what stands over 0.45 m and can be seen from the cab (never removed: sent far off)
  const FVector2D S(Shack.Stand.X,Shack.Stand.Z);
  const FBox2D Foot=TruckFoot(S);
  const FS47Obstacle Want[3]={FS47Obstacle::Box(Foot.Min.X,Foot.Max.X,Foot.Min.Y,Foot.Max.Y),FS47Obstacle::Circle(S.X-2.80,S.Y+1.45,.30),
   FS47Obstacle::Box(S.X-3.93,S.X-3.77,S.Y+.05,S.Y+1.85)};
  if(Shack.Truck.Num()!=3)Shack.Truck.SetNum(3);
  for(int32 K=0;K<3;++K)S47LandPlaceFixes::HoldTruck(Leg->Obstacles,Shack.Truck[K],bOn?&Want[K]:nullptr);
 }
 // The model's box and its window for S47LandPlaceFixes (the lamp's pose and sight line, the lights and marks outside).
 void Contract(bool bOn)
 {
  if(!bOn){S47LandPlaceFixes::ClearModel(PlaceId);return;}
  S47LandPlaceFixes::FContract C;
  C.Shape=S47LandPlaceFixes::EShape::Box;C.Yaw=0;
  C.Centre=FVector(0,1.25,0);C.Size=FVector(2*(HalfX+.04),2.5,2*(HalfZ+.04));
  C.bWindow=true;C.Window=FVector(-(HalfX+.04),WinY,WinZ);C.WindowNormal=FVector2D(-1,0);
  S47LandPlaceFixes::SetModel(PlaceId,C);
 }
 // The land scatters its plants and stones by cells that come in as the player nears: none is left growing up through the floor.
 void ClearPlants(double Dt,bool bNear)
 {
  AS47Web* W=Shack.Web.Get();auto* Walls=Shack.Walls.Get();
  if(!W||!Walls||!bNear||(Shack.PlantsIn-=Dt)>0)return;
  Shack.PlantsIn=1.5;
  FBox Foot=Walls->Bounds.GetBox();Foot.Max.Z=Foot.Min.Z+250;Foot.Min.Z-=150;Foot=Foot.ExpandBy(FVector(10,10,0));
  TArray<UInstancedStaticMeshComponent*> Comps;W->GetComponents<UInstancedStaticMeshComponent>(Comps);
  int32 Gone=0;
  for(UInstancedStaticMeshComponent* C:Comps)
  {
   if(!C||!C->GetStaticMesh()||!C->IsRegistered())continue;
   bool bTouched=false;
   for(const int32 I:C->GetInstancesOverlappingBox(Foot,true))
   {
    FTransform T;if(!C->GetInstanceTransform(I,T,false)||T.GetScale3D().GetAbsMax()<=.001)continue;
    T.SetScale3D(FVector(.0001));C->UpdateInstanceTransform(I,T,false,false,true);bTouched=true;++Gone;
   }
   if(bTouched){C->MarkRenderStateDirty();if(auto* H=Cast<UHierarchicalInstancedStaticMeshComponent>(C))H->BuildTreeIfOutdated(false,true);}
  }
  if(Gone>0&&Shack.PlantsGone==0){UE_LOG(LogS47LandLineShack,Display,TEXT("S47: land line shack: the first %d scattered plants and stones under the floor drawn in"),Gone);}
  Shack.PlantsGone+=Gone;
 }
 void Show(US47Main* M,bool bOn)
 {
  if(Shack.bShown==bOn)return;
  Shack.bShown=bOn;
  Solid(M,bOn);Contract(bOn);
 }
}
using namespace S47LandLineShackLocal;

bool Available(){static const bool bAll=Present()==int32(UE_ARRAY_COUNT(Names));return bAll&&!Off();}
bool DrawsLamp(){return Available()&&Shack.bShown;}
void Lamp(float K){Shack.LampK=FMath::Clamp(K,0.f,1.5f);Shack.LampAge=0;}
double DoorOpenK(){return DoorK();}
float LampNow(){return Dev.bOn?Dev.Lamp:Shack.LampK;}
void DevPose(bool bOn,double DoorDeg,float LampK,bool bPage)
{
 if(Dev.bOn&&!bOn)Shack.DoorWant=DoorAjar;   // back to the game's own: ajar, as it was found
 Dev.bOn=bOn;Dev.Door=DoorDeg;Dev.Lamp=LampK;Dev.bPage=bPage;
}

double Seat(const double Corner[4],double DoorGround)
{
 const double Hi=FMath::Max(FMath::Max(Corner[0],Corner[1]),FMath::Max(Corner[2],Corner[3]));
 // on the door's ground (the floor a step over it), lifted only as far as keeps the sill beam out of the highest corner's ground
 // (the stones under it are then buried there to their tops)
 return FMath::Max(DoorGround,Hi-Sill0);
}
double StepAt(double ShackUp,double StepGround){return FMath::Max(StepGround+.05,(ShackUp+Floor+StepGround)*.5);}

FBox2D TruckFoot(const FVector2D& Stand){return FBox2D(FVector2D(Stand.X-HalfX-.04,Stand.Y-HalfZ-.04),FVector2D(Stand.X+HalfX+.04,Stand.Y+HalfZ+.04));}
bool WalkOver(double MinX,double MaxX,double MinZ,double MaxZ)
{
 if(!Shack.bSolidOn)return false;
 const FBox2D F=TruckFoot(FVector2D(Shack.Stand.X,Shack.Stand.Z));
 return FMath::IsNearlyEqual(MinX,F.Min.X,1e-6)&&FMath::IsNearlyEqual(MaxX,F.Max.X,1e-6)&&FMath::IsNearlyEqual(MinZ,F.Min.Y,1e-6)&&FMath::IsNearlyEqual(MaxZ,F.Max.Y,1e-6);
}

TArray<FBox2D> WalkBoxes(bool bDoorShut)
{
 const double O=HalfX+.04,I=HalfX-WallIn,Oz=HalfZ+.04,Iz=HalfZ-WallIn;
 TArray<FBox2D> B;
 B.Add(FBox2D(FVector2D(-O,-Oz),FVector2D(-I,DoorZ0)));          // west wall north of the door
 B.Add(FBox2D(FVector2D(-O,DoorZ1),FVector2D(-I,Oz)));           // west wall south of it (the window's)
 B.Add(FBox2D(FVector2D(I,-Oz),FVector2D(O,Oz)));                // east wall
 B.Add(FBox2D(FVector2D(-O,-Oz),FVector2D(O,-Iz)));              // north wall
 B.Add(FBox2D(FVector2D(-O,Iz),FVector2D(BackX0,Oz)));           // south wall west of the back door
 B.Add(FBox2D(FVector2D(BackX1,Iz),FVector2D(O,Oz)));            // and east of it
 B.Add(FBox2D(FVector2D(.23,-1.68),FVector2D(2.17,-.96)));       // the cot
 B.Add(FBox2D(FVector2D(-1.30,1.18),FVector2D(-.74,1.68)));      // the stove
 B.Add(FBox2D(FVector2D(-2.28,0.),FVector2D(-1.52,1.30)));       // the table and the crate under it
 B.Add(FBox2D(FVector2D(-3.05,1.20),FVector2D(-2.55,1.70)));     // the barrel (inside its round)
 B.Add(FBox2D(FVector2D(-3.93,.05),FVector2D(-3.77,1.85)));      // the rail
 if(bDoorShut)B.Add(FBox2D(FVector2D(-O-.04,DoorZ0),FVector2D(-I,DoorZ1)));   // the doorway, while the door is shut or ajar
 return B;
}

void Update(US47Main* M,double Dt)
{
 if(!M||!M->Web||!Available())return;
 const bool bLive=M->IsFreeform()&&M->Freeform&&M->Freeform->Active()&&M->Freeform->Places&&M->Web->IsLoaded();
 if(Shack.bBuilt&&Shack.Web.Get()!=M->Web.Get())
 {
  // a new scene: what was held in the truck's list (the world's legs outlive it) is let go first
  if(IS47DriveArea* Leg=M->World?M->World->LegArea(TEXT("road")):nullptr)for(S47LandPlaceFixes::FTruckHold& H:Shack.Truck)S47LandPlaceFixes::HoldTruck(Leg->Obstacles,H,nullptr);
  S47LandPlaceFixes::ClearModel(PlaceId);
  AS47Props::RemoveFloors(FloorTag);
  Shack=FShack();
 }
 if(!bLive){if(Shack.bShown)Show(M,false);return;}
 if(!Shack.bBuilt&&!Build(M))return;
 if(!Shack.Root.IsValid())return;
 auto& F=*M->Freeform;
 FVector World;bool bOnGround=false;
 if(!F.Places->Stand(PlaceId,World,bOnGround))return;
 if(!Shack.bShown||!World.Equals(Shack.Stand,.005)||bOnGround!=Shack.bSeated)
 {
  Shack.Stand=World;Shack.bSeated=bOnGround;F.Places->Spot(PlaceId,Shack.PlaceX,Shack.PlaceZ);
  const FVector Road=S47Legs::ORIGINS(TEXT("road"));
  SeatAll([&](double Lx,double Lz)
  {
   // as FS47Places::Seat: what the player will stand on once it can be measured, else the land as it is planned
   if(bOnGround&&M->Player&&M->Player->Floor){const double Y=M->Player->Floor(World.X+Lx,World.Z+Lz);if(FMath::IsFinite(Y))return Y-World.Y;}
   return Road.Y+S47RoadTerrain::SurfaceY(Shack.PlaceX+Lx,Shack.PlaceZ+Lz)-World.Y;
  });
  if(auto* R=Shack.Root.Get())R->SetWorldLocationAndRotation(S47Three::ToUE(World+FVector(0,Shack.Up,0)),FRotator::ZeroRotator);
  const bool bWas=Shack.bShown;
  Shack.bShown=false;Show(M,true);
  if(bWas)Solid(M,true);   // (moved: the boxes and the truck's obstacles with it)
  UE_LOG(LogS47LandLineShack,Display,TEXT("S47: land line shack: stands at road %.1f %.1f, %s; the corners' ground %.2f %.2f %.2f %.2f m about the place's, the door's %.2f; the shack on %.2f (the floor %.2f over the door's ground), the door stone's top on %.2f"),
   Shack.PlaceX,Shack.PlaceZ,bOnGround?TEXT("on the measured ground"):TEXT("on the planned ground"),Shack.Ground[0],Shack.Ground[1],Shack.Ground[2],Shack.Ground[3],Shack.DoorGround,Shack.Up,Shack.Up+Floor-Shack.DoorGround,Shack.StepUp);
 }
 // the door: the game's, or the pictures'
 const double Want=Dev.bOn?Dev.Door:Shack.DoorWant;
 const double Step=(DoorOpen/DoorSecs)*Dt;
 Shack.DoorDeg=FMath::Abs(Want-Shack.DoorDeg)<=Step?Want:Shack.DoorDeg+FMath::Sign(Want-Shack.DoorDeg)*Step;
 if(DoorShut()!=Shack.bDoorShutOn)Solid(M,true);
 // the page behind the calendar
 if(auto* C=Shack.Page.Get()){const bool bThere=PageThere(M);if(C->bHiddenInGame==bThere)C->SetHiddenInGame(!bThere);}
 // the lamp goes out by itself when shack_lamp has stopped calling
 if((Shack.LampAge+=Dt)>.5)Shack.LampK=FMath::Max(0.f,Shack.LampK-float(Dt)*2.f);
 Pose();
 ClearPlants(Dt,M->Player&&FVector2D(M->Player->Pos.X-World.X,M->Player->Pos.Z-World.Z).Size()<160);
}

bool Audit(US47Main* M,TArray<FString>& Lines,bool bTrace)
{
 bool bOk=true;
 const auto Say=[&](bool bGood,const FString& What){Lines.Add(FString::Printf(TEXT("%s land line shack: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=bGood;};
 if(!Available()){Lines.Add(FString::Printf(TEXT("PASS land line shack: %d of %d meshes%s: the old shapes are drawn"),Present(),int32(UE_ARRAY_COUNT(Names)),Off()?TEXT(", -S47LandShackOff"):TEXT("")));return true;}
 if(!Shack.bBuilt||!Shack.Root.IsValid()||!Shack.bShown){Lines.Add(TEXT("PASS land line shack: not drawn yet (the place is not built, or not in Freeform)"));return true;}
 int32 Seen=0;for(const auto& P:Shack.All)if(const UStaticMeshComponent* C=P.Get())Seen+=C->IsVisible()&&!C->bHiddenInGame?1:0;
 Say(Seen>=int32(UE_ARRAY_COUNT(Names))-1,FString::Printf(TEXT("the model is placed at road %.1f %.1f (%d pieces drawn, %s)"),Shack.PlaceX,Shack.PlaceZ,Seen,Shack.bSeated?TEXT("on the measured ground"):TEXT("on the planned ground")));
 if(const auto* R=Shack.Root.Get())for(const auto& Weak:Shack.All)
 {
  const auto* C=Weak.Get();
  if(!C||C->GetOwner()==M->Web.Get())continue;
  const double Gap=FVector::Distance(C->GetComponentLocation(),R->GetComponentLocation());
  Say(C->IsRegistered()&&!C->GetOwner()->IsHidden()&&Gap<=5.,FString::Printf(TEXT("baked %s aligned with live door root (%.2f cm)"),*GetNameSafe(C->GetStaticMesh()),Gap));
 }
 const double FloorOver=Shack.Up+Floor-Shack.DoorGround,StepIn=Shack.Up+Floor-Shack.StepUp,StepOut=Shack.StepUp-Shack.StepGround;
 Say(FloorOver<=.36&&StepIn<=.3&&StepOut<=.3,FString::Printf(TEXT("in at the door in steps a walker takes (.3 m): the floor %.2f m over the door's ground, the door stone %.2f under the floor and %.2f over its own ground"),FloorOver,StepIn,StepOut));
 double Least=1e9,Most=-1e9;
 for(int32 K=0;K<4;++K){const double Out=Shack.Up+Sill0-Shack.Ground[K];Least=FMath::Min(Least,Out);Most=FMath::Max(Most,Out);}
 Say(Least>=-.005&&Most<=.42,FString::Printf(TEXT("the stones reach the ground at every corner (the sill %.2f to %.2f m over it; the stones go .42 m down), none floating"),Least,Most));
 if(bTrace&&M&&M->Web&&M->Web->GetWorld())
 {
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47LandShackSeat),true);
  for(const auto& P:Shack.All)if(UStaticMeshComponent* C=P.Get())Q.AddIgnoredComponent(C);
  Lines.Add(FString::Printf(TEXT("     land line shack: the place stands at height %.3f (%s), the shack %.3f over it"),Shack.Stand.Y,Shack.bSeated?TEXT("measured"):TEXT("planned"),Shack.Up));
  struct FProbe{const TCHAR* What;double X,Z,Seated;};
  TArray<FProbe> Probes;
  static const TCHAR* const CornerNames[4]={TEXT("corner NE"),TEXT("corner NW"),TEXT("corner SW"),TEXT("corner SE")};
  for(int32 K=0;K<4;++K)Probes.Add({CornerNames[K],CornerX[K],CornerZ[K],Shack.Ground[K]});
  Probes.Add({TEXT("door"),-HalfX-.3,(DoorZ0+DoorZ1)*.5,Shack.DoorGround});
  Probes.Add({TEXT("door stone"),StepX,StepZ,Shack.StepGround});
  double Worst=0;FString Where;int32 Hits=0;
  for(const FProbe& P:Probes)
  {
   // the first thing from above that is drawn (the land keeps unseen sheets of its older ground: they are passed through)
   const FVector Top=S47Three::ToUE(Shack.Stand+FVector(P.X,30,P.Z)),Bottom=S47Three::ToUE(Shack.Stand+FVector(P.X,-30,P.Z));
   FCollisionQueryParams Each=Q;FHitResult Hit;bool bFound=false;
   for(int32 Try=0;Try<16&&!bFound;++Try)
   {
    if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Top,Bottom,ECC_Visibility,Each))break;
    UPrimitiveComponent* C=Hit.GetComponent();if(!C)break;
    if(C->IsVisible()&&!C->bHiddenInGame&&!C->GetName().StartsWith(TEXT("S47Place_")))bFound=true;else Each.AddIgnoredComponent(C);
   }
   if(!bFound)continue;
   ++Hits;
   const double Drawn=Hit.ImpactPoint.Z/100.-Shack.Stand.Y,Diff=Drawn-P.Seated;
   Lines.Add(FString::Printf(TEXT("     land line shack: %s: drawn ground %.3f (%s), seated on %.3f (%+.3f m)"),P.What,Drawn,*Hit.GetComponent()->GetName(),P.Seated,Diff));
   if(FMath::Abs(Diff)>Worst){Worst=FMath::Abs(Diff);Where=P.What;}
  }
  Say(Hits==Probes.Num()&&Worst<=.05,FString::Printf(TEXT("the ground the shack was seated on is the drawn ground within 5 cm: the most %.3f m (%s), %d of %d probes found ground"),Worst,*Where,Hits,Probes.Num()));
 }
 return bOk;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool bCond,const FString& What){Lines.Add(FString::Printf(TEXT("%s land line shack: %s"),bCond?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=bCond;};
 constexpr double Walker=.27;
 const TArray<FBox2D> Open=WalkBoxes(false),Shut=WalkBoxes(true);
 // 1. two ways out, each a gap a walker passes, and a way through the room from one to the other (the building rule)
 const auto Clear=[&](const TArray<FBox2D>& Boxes,const FVector2D& P){double D=1e9;for(const FBox2D& B:Boxes)D=FMath::Min(D,FMath::Sqrt(B.ComputeSquaredDistanceToPoint(P)));return D;};
 const auto Route=[&](const TArray<FBox2D>& Boxes,TConstArrayView<FVector2D> Pts)
 {
  double Least=1e9;
  for(int32 K=0;K+1<Pts.Num();++K)for(int32 S=0;S<=20;++S)Least=FMath::Min(Least,Clear(Boxes,FMath::Lerp(Pts[K],Pts[K+1],S/20.)));
  return Least;
 };
 const FVector2D Through[]={FVector2D(-3.2,-.85),FVector2D(-1.6,-.85),FVector2D(1.125,.9),FVector2D(1.125,1.6),FVector2D(1.125,2.6)};
 const double Way=Route(Open,Through);
 Check(DoorZ1-DoorZ0>=.75&&BackX1-BackX0>=.75&&DoorH>=1.85&&BackH>=1.75&&Way>=Walker,
  FString::Printf(TEXT("two ways out: the front door (%.2f m wide) and the back door (%.2f m), and a walker (radius %.2f) goes in at one and out at the other (%.2f m clear at the narrowest)"),DoorZ1-DoorZ0,BackX1-BackX0,Walker,Way));
 // Tom d98: the walk into the room is not held off by the truck's box: it covers the whole room (so the walker is let over it,
 // US47World::OnLand by WalkOver), and the walk boxes, which do hold on foot, lie inside it
 {
  const FBox2D Foot=TruckFoot(FVector2D(0,0));
  int32 Within=0;for(const FVector2D& P:Through)Within+=Foot.IsInside(P)?1:0;
  // (the walls, the cot, the stove, the table and the shut doorway; the barrel and the rail stand outside, on the truck's own list)
  bool bBoxesIn=Shut.Num()==12;
  for(int32 K=0;K<Shut.Num();++K)if(K<9||K==11)bBoxesIn&=Foot.IsInside(Shut[K].GetCenter());
  // through the walk's own test (US47World::OnLand's per-obstacle rule) with the shack held at road 440 930: the truck's box as Solid
  // writes it does not hold one on foot inside the room while the model is drawn, it does when not, and any other box still holds
  const FVector2D At(440,930);const FBox2D Held=TruckFoot(At);
  const FS47Obstacle Box=FS47Obstacle::Box(Held.Min.X,Held.Max.X,Held.Min.Y,Held.Max.Y),Other=FS47Obstacle::Box(Held.Min.X+.5,Held.Max.X,Held.Min.Y,Held.Max.Y);
  const bool bWasOn=Shack.bSolidOn;const FVector WasStand=Shack.Stand;
  Shack.bSolidOn=true;Shack.Stand=FVector(At.X,0,At.Y);
  bool bIn=true;for(const FVector2D& P:Through)bIn&=!S47OpenLand::ObstacleHoldsOnFoot(TEXT("road"),Box,At.X+P.X,At.Y+P.Y,Walker,false,FVector::ZeroVector);
  const bool bOther=S47OpenLand::ObstacleHoldsOnFoot(TEXT("road"),Other,At.X-1.6,At.Y-.85,Walker,false,FVector::ZeroVector);
  Shack.bSolidOn=false;
  const bool bGone=S47OpenLand::ObstacleHoldsOnFoot(TEXT("road"),Box,At.X-1.6,At.Y-.85,Walker,false,FVector::ZeroVector);
  Shack.bSolidOn=bWasOn;Shack.Stand=WasStand;
  Check(Within>=3&&bBoxesIn&&bIn&&bOther&&bGone&&FMath::IsNearlyEqual(Foot.GetSize().X,2*(HalfX+.04)),
   FString::Printf(TEXT("the truck's box is the shack's whole footprint (%d of %d points of the way through inside it): OnLand lets one on foot over it while the model is drawn (the walls and the furniture hold), not otherwise"),Within,int32(UE_ARRAY_COUNT(Through))));
 }
 const FVector2D Back[]={FVector2D(1.125,2.6),FVector2D(1.125,1.0),FVector2D(-1.2,-.4),FVector2D(-1.4,-1.2)};
 Check(Route(Shut,Back)>=Walker&&Route(Shut,Through)<Walker,TEXT("with the front door shut the back door still lets a walker in to the calendar wall, and the doorway itself is closed"));
 // 2. room inside: from the door to the window, the calendar and the cot
 const FVector2D Window(-1.2,.75),Calendar(-1.40,-1.35),Cot(1.2,-.6);   // (the window from in front of the table under it)
 Check(Clear(Open,Window)>=Walker&&Clear(Open,Calendar)>=Walker&&Clear(Open,Cot)>=Walker,TEXT("a walker reaches the window, the calendar on the north wall and the cot's side"));
 // 3. nothing outside what is drawn; the floor a step up; what else stands at the place keeps its ground
 bool bInside=true;for(const FBox2D& B:Shut)bInside&=B.Min.X>=-4.0&&B.Max.X<=HalfX+.1&&B.Min.Y>=-HalfZ-.1&&B.Max.Y<=HalfZ+.1;
 const FVector2D Tag(TagX,TagZ),Stand(0,5);
 const double Near=FMath::Min(Clear(Shut,Tag),Clear(Shut,Stand));
 Check(bInside&&Floor<=.25&&Near>=.6,FString::Printf(TEXT("the walk boxes stay inside what is drawn, the floor %.2f m over the door's ground, Reyes's tag and F10's standing point clear (%.2f m)"),Floor,Near));
 // 4. the seat on sloping ground
 const double Flat[4]={0,0,0,0},Slope[4]={.10,.02,-.07,.16};
 const double U0=Seat(Flat,0),U1=Seat(Slope,.0),U2=Seat(Slope,.12);
 Check(U0==0&&FMath::IsNearlyEqual(U1,.06)&&FMath::IsNearlyEqual(U2,.12)&&StepAt(0,0)>=.05&&U1+Floor-StepAt(U1,-.02)<=.3&&StepAt(U1,-.02)+.02<=.3,
  TEXT("on sloping ground the shack stands on the door's ground or just enough over it to keep the sill out of the highest corner; the door stone halves the step"));
 // 5. the hooks
 const FS47Places::FDef* Def=FS47Places::Def(PlaceId);
 bool bTag=false;for(const S47PredecessorText::FTagDef& T:S47PredecessorText::Tags())bTag|=FString(T.Place)==PlaceId&&FVector2D(T.OffX,T.OffZ).Equals(Tag,.01);
 const S47PredecessorText::FBookStep* Book=S47PredecessorText::BookStep(PageDoc);
 const FS47Happenings::FPlaceDef* Night=FS47Happenings::PlaceDef(TEXT("shack_lamp"));
 Check(Def&&Def->X==440&&Def->Z==930&&bTag&&Book&&FString(Book->Where)==PlaceId&&Night&&FString(Night->Place)==PlaceId,
  TEXT("the hooks: the place at road 440 930, Reyes's tag, the page behind the calendar, the night's lamp"));
 // 6. the window the lamp burns in is the west wall's, at the model's own window
 S47LandPlaceFixes::FContract C;C.Shape=S47LandPlaceFixes::EShape::Box;C.Centre=FVector(0,1.25,0);C.Size=FVector(2*(HalfX+.04),2.5,2*(HalfZ+.04));
 C.bWindow=true;C.Window=FVector(-(HalfX+.04),WinY,WinZ);C.WindowNormal=FVector2D(-1,0);
 S47LandPlaceFixes::FLampPose L;
 Check(S47LandPlaceFixes::LampOn(C,FVector::ZeroVector,L)&&L.At.X<-HalfX&&FMath::Abs(L.At.Z-WinZ)<.01&&FMath::Abs(L.At.Y-WinY)<.01,
  FString::Printf(TEXT("the lamp's sight point is just outside the window in the west wall (%.2f, %.2f, %.2f)"),L.At.X,L.At.Y,L.At.Z));
 Check(true,FString::Printf(TEXT("%d of %d meshes of /Game/LandPlaces/LineShack are here%s: %s"),Present(),int32(UE_ARRAY_COUNT(Names)),Off()?TEXT(" (-S47LandShackOff)"):TEXT(""),
  Available()?TEXT("the model stands at the line shack"):TEXT("the old shapes are shown (fallback)")));
 return bOk;
}
}
