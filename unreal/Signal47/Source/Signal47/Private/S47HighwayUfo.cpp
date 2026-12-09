#include "S47HighwayUfo.h"
#include "S47TextCritic.h"
#include "S47LampLift.h"
#include "S47EconFollow.h"
#include "S47CarPaint.h"
#include "S47Dossier.h"
#include "S47Script.h"
#include "S47UI.h"
#include "S47Rhythm.h"
#include "S47FarmSite.h"

#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Glimpses.h"
#include "S47Openings.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Props.h"
#include "S47RoadTerrain.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47UfoPresentation.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WeekCase.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "S47StrangeLight.h"
#include "S47UfoClose.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47HighwayUfo,Log,All);

namespace
{
 constexpr double EndTime=44,QuietTime=45,CarHalfW=1.1,CarHalfL=2.65;
 // Tom, 7 November: both ways along the highway. Road metres, and Along is +1 south (towards Caliche), -1 north (towards SARO).
 // The patrol's own stretch: past the motel's lot at the north end, short of the diner at the south.
 constexpr double PatrolNorth=320,PatrolSouth=1860,PatrolLead=180;
 // Where a developer's encounter has room ahead for the patrol to start and run on.
 bool RoomAhead(double Z,double Along){return Along>0?Z>=300&&Z<=1500:Z>=500&&Z<=1900;}
 // The stretch where it starts by itself: south-bound past the motel and the survey track, north-bound past the town's edge.
 // Either way the patrol's whole run stays on the open road, clear of the survey track at 430 to 610.
 bool OpenStretch(double Z,double Along){return Along>0?Z>=650&&Z<=900:Z>=1350&&Z<=1650;}
 const TCHAR* Bound(double Along){return Along>0?TEXT("south"):TEXT("north");}
 const FString ColliderId=TEXT("highway-ufo-patrol");
 double Smooth(double A,double B,double X){const double T=FMath::Clamp((X-A)/(B-A),0.,1.);return T*T*(3-2*T);}
 FVector RoadOrigin(){return S47Legs::ORIGINS(TEXT("road"));}
 FVector2D HwyAt(double RoadZ,double LaneOff)
 {
  const FVector O=RoadOrigin();
  const S47RoadTerrain::FHighwaySample H=S47RoadTerrain::HighwayAt(RoadZ);
  return FVector2D(O.X+H.CenterX+LaneOff*H.NormalX,O.Z+RoadZ+LaneOff*H.NormalZ);
 }
 FVector Ground(double X,double Z){const FVector O=RoadOrigin();return FVector(X,O.Y+S47RoadTerrain::SurfaceY(X-O.X,Z-O.Z),Z);}
 TArray<double> Vector(const FVector& P){return {P.X,P.Y,P.Z};}
 FVector ReadVector(const S47J::FObj& O,const TCHAR* Key,const FVector& Fallback=FVector::ZeroVector)
 {
  const auto A=S47J::Nums(O,Key);if(A.Num()!=3)return Fallback;
  for(double V:A)if(!FMath::IsFinite(V)||FMath::Abs(V)>100000)return Fallback;
  return FVector(A[0],A[1],A[2]);
 }
 double Number(const S47J::FObj& O,const TCHAR* Key,double Lo,double Hi,double Default=0)
 {const double V=S47J::Num(O,Key,Default);return FMath::IsFinite(V)?FMath::Clamp(V,Lo,Hi):Default;}
 bool FootprintHits(const FVector& At,const FS47Obstacle& O)
 {
  if(O.bCircle)
  {const double X=FMath::Max(0.,FMath::Abs(O.X-At.X)-CarHalfW),Z=FMath::Max(0.,FMath::Abs(O.Z-At.Z)-CarHalfL);return X*X+Z*Z<O.R*O.R;}
  return At.X+CarHalfW>O.MinX&&At.X-CarHalfW<O.MaxX&&At.Z+CarHalfL>O.MinZ&&At.Z-CarHalfL<O.MaxZ;
 }
 bool Live(const UObject* O){return IsValid(O)&&!O->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed);}
 UStaticMesh* Asset(const TCHAR* Path)
 {return FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path)))?LoadObject<UStaticMesh>(nullptr,Path):nullptr;}
 // SHERIFF-CAR-BAR (Tom 9 November, "lysene på politibilen er langt over bilen": two orange ovals hanging over the sheriff's roof).
 // The roof lamps were the Tripo car's, two red spheres 1.74 m up, left over when the Fairheaven came back in the sheriff's role:
 // its bar is a quarter of a metre lower. Now each half of the bar has its lens and its light inside the glass of the car it sits
 // on, in the body mesh's own terms (three's metres): red on the driver's side, blue on the other, as S47Props does in town.
 // The Fairheaven's glass is Config/Props/town.json's patrolCar beacon.bar [x0, x1, y0, y1, z0, z1] (x forward, z to its right;
 // the body is turned a quarter about y here, so its z is the road's x); the Tripo car's is where RetargetPatrolCar puts its lenses.
 constexpr double FairBar[6]={-0.342,-0.181,1.385,1.495,-0.531,0.532};
 constexpr double LensProud=.003; // (a hair over the glass, so the lens and the bar's own glass do not fight for the same face)
 FBox BarGlass(bool bTripo,int32 Half)
 {
  if(bTripo)return Half==0?FBox(FVector(-.68,1.62,.07),FVector(-.24,1.72,.35)):FBox(FVector(.24,1.62,.07),FVector(.68,1.72,.35));
  return Half==0?FBox(FVector(FairBar[0],FairBar[2],FairBar[4]),FVector(FairBar[1],FairBar[3],-.03)):FBox(FVector(FairBar[0],FairBar[2],.03),FVector(FairBar[1],FairBar[3],FairBar[5]));
 }
 FBox LensBox(bool bTripo,int32 Half){return BarGlass(bTripo,Half).ExpandBy(LensProud);}
 FVector LampAt(bool bTripo,int32 Half){return BarGlass(bTripo,Half).GetCenter();}
 // The half's side of the road, as the driver sits: below zero is the driver's (left) side, the car heading down three's -z.
 double RoadSide(bool bTripo,const FVector& P){return bTripo?P.X:P.Z;}
}

struct FS47HighwayUfo::FVisual
{
 TWeakObjectPtr<US47Main> Main;
 TWeakObjectPtr<US47World> CollisionWorld;
 TWeakObjectPtr<AS47Web> Web;
 TUniquePtr<FS47UfoPresentation> Ufo;
 TWeakObjectPtr<USceneComponent> Root;
 TWeakObjectPtr<UStaticMeshComponent> Body;
 TWeakObjectPtr<UBoxComponent> HitBox;
 TArray<TWeakObjectPtr<USceneComponent>> Components;
 TArray<TWeakObjectPtr<USpotLightComponent>> Headlights;
 TArray<TWeakObjectPtr<UPointLightComponent>> Beacons;
 TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> BeaconMids;
 IS47DriveArea* CollisionArea=nullptr;
 int32 CollisionSlot=INDEX_NONE;
 bool bReady=false,bTripo=false,bCarShown=false;
 TSharedPtr<FS47GainNode> UfoGain,SirenGain;
 TSharedPtr<FS47PannerNode> UfoPan,CarPan;
 TArray<TSharedPtr<FS47OscillatorNode>> Tones;
 FS47Play Engine;
 // SKY-FX-20261115: the shared crackle near the craft and the world's answer under it (its own drone stays the 46/69/138 Hz above).
 FS47StrangeSound Strange{ES47StrangeKind::Craft,true,false};
 // SHERIFF-AFTER-20261115: his hand lamp, the marks where he sat, and the parked car's idle and radio
 TWeakObjectPtr<USpotLightComponent> HandLamp;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Marks;
 TSharedPtr<FS47GainNode> ParkGain;TSharedPtr<FS47PannerNode> ParkPan;TSharedPtr<FS47BiquadFilterNode> ParkBp;TSharedPtr<FS47BufferSourceNode> ParkNoise;FS47Play ParkEngine;
 double Burst=0,Gap=2;

 explicit FVisual(US47Main* M):Main(M){}
 bool CanTouch()const{return Main.IsValid()&&Web.IsValid()&&Live(Web.Get())&&Web->GetWorld()&&!Web->GetWorld()->bIsTearingDown;}
 ~FVisual()
 {
  SoundOff();ReleaseCollision();Ufo.Reset();
  if(CanTouch())for(auto& C:Components)if(Live(C.Get()))C->DestroyComponent();
 }
 bool Prepare(bool bCar)
 {
  if(!Main.IsValid()||!Live(Main->Web.Get())||!Main->Web->IsLoaded())return false;
  Web=Main->Web;if(!Ufo)Ufo=MakeUnique<FS47UfoPresentation>(Web.Get());
  if(!Ufo->Prepare())return false;if(!bCar)return true;if(bReady)return true;
  auto* Car=Asset(TEXT("/Game/Licensed/TripoFleet/police_car/SM_TripoFleet_PoliceCar.SM_TripoFleet_PoliceCar"));
  auto* Door=Asset(TEXT("/Game/Licensed/TripoFleet/police_car/SM_TripoFleet_PoliceCarDoor.SM_TripoFleet_PoliceCarDoor"));
  // SHERIFF-CAR: the county's tan and white Fairheaven; the Tripo STATE POLICE car only with -S47TripoPatrol.
  bTripo=Car&&Door&&S47CarPaint::TripoPatrol();
  if(!bTripo)
  {
   Car=Asset(TEXT("/Game/Free/Vehicles/fairheaven_lt80_cop/StaticMeshes/fairheaven_lt80_cop.fairheaven_lt80_cop"));
   Door=Asset(TEXT("/Game/Free/Vehicles/fairheaven_lt80_cop/StaticMeshes/fairheaven_lt80_cop_door_driver.fairheaven_lt80_cop_door_driver"));
  }
  if(!Car||!Door)return false;
  auto* R=NewObject<USceneComponent>(Web.Get());R->SetupAttachment(Web->GetRootComponent());R->SetMobility(EComponentMobility::Movable);R->RegisterComponent();Root=R;Components.Add(R);
  auto Part=[&](UStaticMesh* Mesh,const FVector& At,double Heading)->UStaticMeshComponent*
  {
   auto* C=NewObject<UStaticMeshComponent>(Web.Get());C->SetupAttachment(R);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(true);
   double Mat[16];S47Three::Compose(At,S47Three::Euler(0,Heading,0),FVector::OneVector,Mat);C->SetRelativeTransform(S47Three::MatToUE(Mat));C->RegisterComponent();Components.Add(C);return C;
  };
  Body=Part(Car,FVector::ZeroVector,bTripo?0:UE_DOUBLE_HALF_PI);
  Part(Door,bTripo?FVector(-.99,.83,-1):FVector::ZeroVector,bTripo?0:UE_DOUBLE_HALF_PI);
  auto* Box=NewObject<UBoxComponent>(Web.Get());Box->SetupAttachment(R);Box->SetMobility(EComponentMobility::Movable);Box->SetBoxExtent(FVector(CarHalfW*100,CarHalfL*100,85));Box->SetRelativeLocation(S47Three::ToUE(0,.85,0));
  Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Box->SetHiddenInGame(true);Box->RegisterComponent();HitBox=Box;Components.Add(Box);
  auto* Sphere=Asset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  auto* Cube=Asset(TEXT("/Engine/BasicShapes/Cube.Cube"));
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  UStaticMeshComponent* CarBody=Body.Get();if(!CarBody)return false;
  for(int32 I=0;I<2;++I)
  {
   // SHERIFF-CAR-BAR: the lens and the light hang under the body (its own terms, its own quarter turn), inside its bar's glass.
   const FBox Lens=LensBox(bTripo,I);const FVector Lamp=LampAt(bTripo,I);
   if(Cube&&Base)
   {
    auto* C=NewObject<UStaticMeshComponent>(Web.Get());C->SetupAttachment(CarBody);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Cube);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);
    C->SetRelativeLocation(S47Three::ToUE(Lens.GetCenter()));C->SetRelativeScale3D(S47Three::ToUE(Lens.GetSize()).GetAbs()/100.0);C->RegisterComponent();Components.Add(C);
    auto* Mid=UMaterialInstanceDynamic::Create(Base,Web.Get());Mid->SetVectorParameterValue(TEXT("Color"),I==0?S47Three::Hex(0xff2414):S47Three::Hex(0x2a4cff));Mid->SetScalarParameterValue(TEXT("EmissivePower"),0);C->SetMaterial(0,Mid);BeaconMids.Add(Mid);
   }
   if(Sphere&&Base)
   {
    auto* Tail=Part(Sphere,FVector(I==0?-.78:.78,.62,2.25),0);Tail->SetRelativeScale3D(FVector(.18,.04,.14));Tail->SetCastShadow(false);
    auto* TailMid=UMaterialInstanceDynamic::Create(Base,Web.Get());TailMid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(0xc8170b));TailMid->SetScalarParameterValue(TEXT("EmissivePower"),3);Tail->SetMaterial(0,TailMid);
   }
   auto* B=NewObject<UPointLightComponent>(Web.Get());B->SetupAttachment(CarBody);B->SetMobility(EComponentMobility::Movable);B->SetRelativeLocation(S47Three::ToUE(Lamp));
   B->SetLightColor(I==0?FLinearColor(1,.025,.01):FLinearColor(.12,.28,1));B->SetAttenuationRadius(1300);B->SetIntensity(0);B->SetCastShadows(false);B->SetVolumetricScatteringIntensity(0);B->ComponentTags.Add(S47LampLift::BarTag);B->RegisterComponent();Components.Add(B);Beacons.Add(B);
   auto* H=NewObject<USpotLightComponent>(Web.Get());H->SetupAttachment(R);H->SetMobility(EComponentMobility::Movable);H->SetRelativeLocation(S47Three::ToUE(I==0?-.78:.78,.72,-2.15));H->SetRelativeRotation(FVector(0,-1,-.035).Rotation());H->SetLightColor(FLinearColor(1,.8,.52));H->SetInnerConeAngle(12);H->SetOuterConeAngle(28);H->SetAttenuationRadius(7000);H->SetIntensity(0);H->SetCastShadows(false);H->SetVolumetricScatteringIntensity(0);H->ComponentTags.Add(S47LampLift::HeadTag);H->RegisterComponent();Components.Add(H);Headlights.Add(H); // (LAMP-LIFT: tagged for the lift)
  }
  {
   // SHERIFF-AFTER-20261115: the door-post spotlight on the side towards the shoulder, outside the body so the car does not shade it
   auto* L=NewObject<USpotLightComponent>(Web.Get());L->SetupAttachment(R);L->SetMobility(EComponentMobility::Movable);L->SetRelativeLocation(S47Three::ToUE(1.0,1.22,-.55));
   L->SetLightColor(FLinearColor(1,.86,.62));L->SetInnerConeAngle(4);L->SetOuterConeAngle(10);L->SetAttenuationRadius(5500);L->SetIntensity(0);L->SetCastShadows(true);L->SetVolumetricScatteringIntensity(0);L->RegisterComponent();Components.Add(L);HandLamp=L;
  }
  if(Cube&&Base)for(int32 I=0;I<2;++I)
  {
   auto* C=NewObject<UStaticMeshComponent>(Web.Get());C->SetupAttachment(Web->GetRootComponent());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Cube);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);
   auto* Mid=UMaterialInstanceDynamic::Create(Base,Web.Get());Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(0x2b2218));Mid->SetScalarParameterValue(TEXT("EmissivePower"),0);C->SetMaterial(0,Mid);
   C->SetVisibility(false);C->RegisterComponent();Components.Add(C);Marks.Add(C);
  }
  bReady=true;ShowCar(false,FVector::ZeroVector,1,0,false);return true;
 }
 // SHERIFF-CAR-BAR, in the running game: each roof light under the body, where the bar's glass is (Readback's patrolLampsInBar).
 bool LampsInBar()const
 {
  if(!bReady||Beacons.Num()!=2)return false;
  for(int32 I=0;I<2;++I)
  {
   const UPointLightComponent* L=Beacons[I].Get();if(!L||L->GetAttachParent()!=Body.Get())return false;
   const FVector U=L->GetRelativeLocation();if(!BarGlass(bTripo,I).IsInside(FVector(U.X,U.Z,U.Y)/100.0))return false;
  }
  return true;
 }
 void ReleaseCollision()
 {
  if(CollisionWorld.IsValid()&&Live(CollisionWorld.Get())&&CollisionArea&&CollisionArea->Obstacles.IsValidIndex(CollisionSlot))
   CollisionArea->Obstacles[CollisionSlot]=FS47Obstacle::Box(1e6,1e6+1,1e6,1e6+1);
  if(Web.IsValid()&&Live(Web.Get()))for(auto& C:Web->CollidersMutable(TEXT("road")))if(C.Id==ColliderId){C.MinX=C.MinZ=1e6;C.MaxX=C.MaxZ=1e6+1;}
  if(HitBox.IsValid())HitBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 }
 void BindCollision()
 {
  if(!Main.IsValid()||!Main->World)return;
  if(auto* D=Main->World->CabDrive())if(D->Area&&D->Area!=CollisionArea)
  {ReleaseCollision();CollisionWorld=Main->World;CollisionArea=D->Area;CollisionSlot=CollisionArea->Obstacles.Add(FS47Obstacle::Box(1e6,1e6+1,1e6,1e6+1));}
 }
 bool Clear(const FVector& P)const
 {
  if(CollisionWorld.IsValid()&&CollisionArea)
  {
   if(CollisionArea->Blocked(P.X,P.Z))return false;
   for(int32 I=0;I<CollisionArea->Obstacles.Num();++I)if(I!=CollisionSlot&&FootprintHits(P,CollisionArea->Obstacles[I]))return false;
  }
  if(Main.IsValid()&&Main->Player)
  {
   const FVector Player=Main->World&&Main->World->bDriving&&Main->World->CabDrive()?Main->World->CabDrive()->Pos:Main->Player->Pos;
   const double Half=Main->World&&Main->World->bDriving?3.5:.65;
   if(FMath::Abs(Player.X-P.X)<CarHalfW+1.1&&FMath::Abs(Player.Z-P.Z)<CarHalfL+Half)return false;
  }
  return true;
 }
 // Yaw: the body's turn about the vertical (pi: facing south); left at NoYaw, from Direction. Bar: the roof lights (1 on, 0 off).
 // Lamp and Sweep (SHERIFF-AFTER-20261115): the hand lamp's strength and its angle from the bonnet round to the shoulder side.
 static constexpr double NoYaw=1e9;
 void ShowCar(bool On,const FVector& At,double Direction,double T,bool Calm,double Yaw=NoYaw,double Bar=1,double Lamp=0,double Sweep=0)
 {
  if(!bReady||!CanTouch()||!Root.IsValid())return;
  bCarShown=On;Root->SetVisibility(On,true);
  if(!On){ReleaseCollision();for(auto& L:Headlights)if(L.IsValid())L->SetIntensity(0);for(auto& L:Beacons)if(L.IsValid())L->SetIntensity(0);if(HandLamp.IsValid())HandLamp->SetIntensity(0);return;}
  const double H=Yaw!=NoYaw?Yaw:Direction>0?UE_DOUBLE_PI:0;const FVector Fwd(-FMath::Sin(H),0,-FMath::Cos(H));
  const double Front=Ground(At.X+Fwd.X*1.45,At.Z+Fwd.Z*1.45).Y,Back=Ground(At.X-Fwd.X*1.45,At.Z-Fwd.Z*1.45).Y;
  if(HandLamp.IsValid())
  {
   HandLamp->SetIntensity(float(38000*FMath::Clamp(Lamp,0.,1.)));
   if(Lamp>0)HandLamp->SetRelativeRotation(S47Three::DirToUE(FVector(FMath::Sin(Sweep),-.1,-FMath::Cos(Sweep))).Rotation());
  }
  double Mat[16];S47Three::Compose(At,S47Three::Euler(FMath::Atan2(Front-Back,2.9),H,0,TEXT("YXZ")),FVector::OneVector,Mat);Root->SetWorldTransform(S47Three::MatToUE(Mat));
  const double Fade=Smooth(0,3,T);float Lens[2],Turn[2];AS47Props::BeaconAt(T,Lens,Turn);
  for(int32 I=0;I<2;++I)
  {const float K=float((Calm?.65:.25+.75*Lens[I])*FMath::Clamp(Bar,0.,1.));if(Beacons.IsValidIndex(I)&&Beacons[I].IsValid())Beacons[I]->SetIntensity(900*Fade*K);if(BeaconMids.IsValidIndex(I)&&BeaconMids[I].IsValid())BeaconMids[I]->SetScalarParameterValue(TEXT("EmissivePower"),float((3*FMath::Clamp(Bar,0.,1.)+4*K)*Fade));if(Headlights.IsValidIndex(I)&&Headlights[I].IsValid())Headlights[I]->SetIntensity(12000*Fade);}
  BindCollision();
  if(CollisionWorld.IsValid()&&CollisionArea&&CollisionArea->Obstacles.IsValidIndex(CollisionSlot))CollisionArea->Obstacles[CollisionSlot]=FS47Obstacle::Box(At.X-CarHalfW,At.X+CarHalfW,At.Z-CarHalfL,At.Z+CarHalfL);
  auto& Rows=Web->CollidersMutable(TEXT("road"));auto* C=Rows.FindByPredicate([](const FS47Rect& R){return R.Id==ColliderId;});
  if(!C){FS47Rect R;R.Id=ColliderId;Rows.Add(R);C=&Rows.Last();}C->MinX=At.X-CarHalfW;C->MaxX=At.X+CarHalfW;C->MinZ=At.Z-CarHalfL;C->MaxZ=At.Z+CarHalfL;
  if(HitBox.IsValid())HitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 }
 // SHERIFF-AFTER-20261115: where the car sat, two dark tyre tracks pressed into the shoulder (H as ShowCar's Yaw).
 void ShowMarks(bool On,const FVector& At,double H)
 {
  if(!bReady||!CanTouch())return;
  const FVector Fwd(-FMath::Sin(H),0,-FMath::Cos(H)),Side(FMath::Cos(H),0,-FMath::Sin(H));
  for(int32 I=0;I<Marks.Num();++I)if(UStaticMeshComponent* C=Marks[I].Get())
  {
   C->SetVisibility(On);if(!On)continue;
   const FVector P=At+Side*(I==0?-.78:.78);
   C->SetWorldLocation(S47Three::ToUE(Ground(P.X,P.Z)+FVector(0,.004,0)));C->SetWorldRotation(S47Three::DirToUE(Fwd).Rotation());C->SetWorldScale3D(FVector(3.4,.24,.04));
  }
 }
 // The parked car: its idle, and the radio inside, bursts of voice-band hiss with no words in them. Radio and Idle 0 to 1.
 void ParkSound(bool On,const FVector& At,double Dt,double Radio,double Idle)
 {
  if(!On){ParkSoundOff();return;}
  if(!Main.IsValid()||!Live(Main->Audio.Get())||!Main->Audio->Ctx)return;auto A=Main->Audio.Get();
  FS47AudioContext::FBatch Batch(*A->Ctx);
  if(!ParkPan)
  {
   ParkPan=A->Ctx->CreatePanner();ParkPan->RefDistance=6;ParkPan->Connect(A->SfxBus);
   ParkGain=A->Ctx->CreateGain();ParkGain->Gain.SetValue(0);ParkGain->Connect(ParkPan);
   ParkBp=A->Ctx->CreateBiquadFilter();ParkBp->SetType(TEXT("bandpass"));ParkBp->Frequency.SetValue(1700);ParkBp->Q.SetValue(1.4);ParkBp->Connect(ParkGain);
   ParkNoise=A->NoiseSrc(false);ParkNoise->Connect(ParkBp);ParkNoise->Start();
   FS47Sound S;S.Gain=.18f;S.Rate=.62f;S.bLoop=true;S.DestNode=ParkPan;S.Lp=900;ParkEngine=A->Sfx(TEXT("engineDrive"),S);Burst=0;Gap=1.2;
  }
  ParkPan->SetPosition(At.X,At.Y+1,At.Z);
  if(Burst>0){Burst-=Dt;ParkGain->Gain.SetValue(.05*Radio*FMath::FRandRange(.55,1.));ParkBp->Frequency.SetValue(FMath::FRandRange(1300.,2300.));}
  else{ParkGain->Gain.SetValue(0);Gap-=Dt;if(Gap<=0){Burst=FMath::FRandRange(.15,1.4);Gap=FMath::FRandRange(1.5,6.);}}
  if(ParkEngine.Gain)ParkEngine.Gain->Gain.SetValue(.16*FMath::Clamp(Idle,0.,1.5));
 }
 void ParkSoundOff()
 {
  if(ParkNoise)ParkNoise->Stop();if(ParkEngine.Src)ParkEngine.Src->Stop();ParkEngine={};
  if(ParkGain)ParkGain->Disconnect();if(ParkPan)ParkPan->Disconnect();if(ParkBp)ParkBp->Disconnect();
  ParkGain.Reset();ParkPan.Reset();ParkBp.Reset();ParkNoise.Reset();
 }
 void SoundOff()
 {
  ParkSoundOff();
  for(auto& O:Tones)if(O)O->Stop();Tones.Reset();if(Engine.Src)Engine.Src->Stop();Engine={};
  if(UfoGain)UfoGain->Disconnect();if(SirenGain)SirenGain->Disconnect();if(UfoPan)UfoPan->Disconnect();if(CarPan)CarPan->Disconnect();
  UfoGain.Reset();SirenGain.Reset();UfoPan.Reset();CarPan.Reset();
  Strange.Stop();
 }
 void Sound(bool On,bool Follow,const FVector& Craft,const FVector& Patrol,double T,double Speed)
 {
  if(!Main.IsValid()||!Live(Main->Audio.Get())||!Main->Audio->Ctx)return;auto A=Main->Audio.Get();
  if(!On){SoundOff();return;}
  FS47AudioContext::FBatch Batch(*A->Ctx);
  if(!UfoGain)
  {
   UfoPan=A->Ctx->CreatePanner();UfoPan->RefDistance=18;UfoPan->Connect(A->SfxBus);
   UfoGain=A->Ctx->CreateGain();UfoGain->Gain.SetValue(0);UfoGain->Connect(UfoPan);
   for(double Hz:{46.,69.,138.}){auto O=A->Ctx->CreateOscillator();O->Frequency.SetValue(Hz);O->Connect(UfoGain);O->Start();Tones.Add(O);}
   if(!Follow)
   {
    CarPan=A->Ctx->CreatePanner();CarPan->RefDistance=12;CarPan->Connect(A->SfxBus);SirenGain=A->Ctx->CreateGain();SirenGain->Gain.SetValue(.025);SirenGain->Connect(CarPan);
    auto Siren=A->Ctx->CreateOscillator();Siren->Frequency.SetValue(510);Siren->Connect(SirenGain);Siren->Start();Tones.Add(Siren);
    FS47Sound S;S.Gain=.3f;S.Rate=.9f;S.bLoop=true;S.DestNode=CarPan;S.Lp=1600;Engine=A->Sfx(TEXT("engineDrive"),S);
   }
  }
  UfoPan->SetPosition(Craft.X,Craft.Y,Craft.Z);UfoGain->Gain.SetValue(.035*Smooth(0,4,T)*(1-Smooth(35,44,T)));
  if(CarPan)CarPan->SetPosition(Patrol.X,Patrol.Y+1,Patrol.Z);
  if(Tones.Num()==4)Tones[3]->Frequency.SetValue(510+160*FMath::Sin(T*1.8));
  if(SirenGain)SirenGain->Gain.SetValue(.025*(1-Smooth(26,38,T)));
  if(Engine.Gain)Engine.Gain->Gain.SetValue(.2*FMath::Clamp(Speed/14.,.15,1.));
 }
 void Hide(){if(Ufo)Ufo->Hide();ShowCar(false,FVector::ZeroVector,1,0,false);ShowMarks(false,FVector::ZeroVector,0);SoundOff();}
};

FS47HighwayUfo::FS47HighwayUfo(US47Main* Main):Visual(MakeUnique<FVisual>(Main)),M(Main){}
FS47HighwayUfo::~FS47HighwayUfo()=default;
void FS47HighwayUfo::Begin(const S47J::FObj& O)
{
 Stop();bEnabled=true;bActive=bFollow=bSeen=bSawCar=bSawPass=bLogged=bEscaped=bCarRetained=bResumePending=false;
 LastNight=-1000;Serial=0;Age=Rest=StartZ=CarSpeed=HiddenFor=SoundAt=0;Sign=1;CarAt=UfoAt=PassStart=PassTarget=FVector::ZeroVector;Outcome.Empty();UfoSightBlocker.Empty();CarSightBlocker.Empty();FollowSightBlocker.Empty();PhotoSightBlocker.Empty();
 After=EAfter::None;Sat=SitFor=LeaveT=Travel=Blocked=ParkX=ParkZ=CarYaw=MarkUntil=0;TalkT=-1;Talk=0;bAfterLogged=bMarkSeen=false;MarkAt=FVector::ZeroVector;
 if(!O||S47J::Int(O,TEXT("v"))!=1)return;
 LastNight=int32(Number(O,TEXT("night"),-1000,1000000,-1000));Serial=int32(Number(O,TEXT("serial"),0,1000000));
 Age=Number(O,TEXT("age"),0,EndTime);Rest=Number(O,TEXT("rest"),0,QuietTime);Sign=Number(O,TEXT("direction"),-1,1,1)<0?-1:1;
 StartZ=Number(O,TEXT("startZ"),0,2400);CarSpeed=Number(O,TEXT("carSpeed"),0,18);HiddenFor=Number(O,TEXT("hiddenFor"),0,3);
 bFollow=S47J::Bool(O,TEXT("follow"));bSeen=S47J::Bool(O,TEXT("seen"));bSawCar=S47J::Bool(O,TEXT("sawCar"));bSawPass=S47J::Bool(O,TEXT("sawPass"));bLogged=S47J::Bool(O,TEXT("logged"));bEscaped=S47J::Bool(O,TEXT("escaped"));
 CarAt=ReadVector(O,TEXT("car"));UfoAt=ReadVector(O,TEXT("ufo"));PassStart=ReadVector(O,TEXT("passStart"));PassTarget=ReadVector(O,TEXT("passTarget"));Outcome=S47J::Str(O,TEXT("outcome"));
 bActive=S47J::Bool(O,TEXT("active"))&&Age<EndTime&&Serial>0;
 bCarRetained=S47J::Bool(O,TEXT("carRetained"))&&!bFollow&&Serial>0;
 const auto ValidRoad=[](const FVector& P){const FVector O=RoadOrigin();return FMath::Abs(P.X-O.X)<60&&P.Z-O.Z>=-120&&P.Z-O.Z<=2700&&FMath::Abs(P.Y)<100;};
 const auto ValidSky=[](const FVector& P){const FVector O=RoadOrigin();return FMath::Abs(P.X-O.X)<1000&&P.Z-O.Z>=-1000&&P.Z-O.Z<=4000&&P.Y>-100&&P.Y<500;};
 if(((bActive||bCarRetained)&&(!ValidRoad(CarAt)||StartZ<200||StartZ>2200))||(bActive&&(!ValidSky(UfoAt)||(Age>=24&&(!ValidSky(PassStart)||!ValidSky(PassTarget))))))
 {bActive=bCarRetained=false;Outcome=TEXT("invalid-resume");Rest=FMath::Max(Rest,QuietTime);}
 LoadAfter(O);
 bResumePending=bActive||bCarRetained;
}
void FS47HighwayUfo::Stop(){bEnabled=false;bActive=bCarRetained=false;Rest=0;if(Visual)Visual->Hide();}
bool FS47HighwayUfo::Busy()const{return bEnabled&&(bActive||Rest>0||After==EAfter::Waiting||After==EAfter::Leaving);}
bool FS47HighwayUfo::Held()const
 {return !M||M->Mode!=US47Main::EMode::Play||M->bPausedByMenu||M->ModalOpen()||(M->IsFreeform()&&M->Freeform&&M->Freeform->Held());}
bool FS47HighwayUfo::RoadVisible()const{return M&&M->Web&&M->World&&(M->Web->Area()==TEXT("road")||M->Web->Area()==TEXT("diner"))&&(M->World->Area==TEXT("road")||M->World->Area==TEXT("diner"));}
double FS47HighwayUfo::Clock()const{return M&&M->IsFreeform()&&M->Freeform?M->Freeform->Clock():M&&M->Story?M->Story->Clock():0;}
int32 FS47HighwayUfo::NightId()const{return M&&M->IsFreeform()&&M->Freeform?M->Freeform->Day():1;}
FVector FS47HighwayUfo::PlayerAt()const
 {return M&&M->World&&M->World->bDriving&&M->World->CabDrive()?M->World->CabDrive()->Pos:M&&M->Player?M->Player->Pos:FVector::ZeroVector;}
bool FS47HighwayUfo::CanStart(bool Forced)const
{
 if(!bEnabled||Busy()||Held()||!RoadVisible()||!M->World->bDriving||!M->World->CabDrive())return false;
 if(M->IsFreeform()&&S47UfoClose::CraftNow())return false; // UFO-CLOSE-20261203: a craft pass or the window flood holds the night
 const auto D=M->World->CabDrive();const FVector P=D->Pos-RoadOrigin();
 if(!D->bEngine||D->Held>0||FMath::Abs(P.X)>4.2||D->Speed<1)return false;
 if(M->Story&&M->Story->IsCinematic())return false;
 if(M->IsFreeform())
 {if(!M->Freeform||!M->Freeform->Active()||(M->Freeform->Director&&M->Freeform->Director->Busy()))return false;}
 else if(M->OneAtATime())return false;
 const double Along=-FMath::Cos(D->Heading);const double Way=Along>=0?1:-1;
 if(Forced)return RoomAhead(P.Z,Way);
 double Hour=FMath::Fmod(Clock(),86400.)/3600.;if(Hour<0)Hour+=24;
 if(Hour>=6&&Hour<19)return false;
 // A full hull beside the truck is not an evening's small hint: in Freeform it waits as a body does (DARK-OUT-20261117: out on
 // the road, as their hours are out there; S47NightTiers::AtPlace).
 // UFO-CLOSE-20261203 (s47.ufo.CraftWeekly): on a craft night from night 5 it may come from 22:00 (S47UfoClose::RoadHoursWiden)
 if(M->IsFreeform()&&(!M->Freeform||!M->Freeform->TheirHoursNow(Clock(),M->Freeform->AwayOutdoorsNow()))&&!S47UfoClose::RoadHoursWiden(M))return false;
 // LOOP-R13B-20261117: a week case's night is the case's, from the slip hour to its end (a taking on the road would wreck it).
 if(M->IsFreeform()&&FS47WeekCase::WeekCaseNightHolds(M))return false;
 // A lit roof spotlight is seen from a long way off: that night it need not wait its usual turn.
 const bool bRoofLit=M->IsFreeform()&&M->Freeform&&S47EconFollow::RoofLitTonight(*M->Freeform,NightId()); // (ECON-FOLLOW-20261122: or the work lights)
 if(M->IsFreeform()?NightId()-LastNight<(bRoofLit?1:3):LastNight>=0)return false;
 if(M->IsFreeform()&&M->Rhythm&&!M->Rhythm->Allow(TEXT("highway_ufo")))return false;
 // Story keeps the one south-bound stretch it was written with.
 if(Way<0&&!M->IsFreeform())return false;
 return FMath::Abs(Along)>.85&&OpenStretch(P.Z,Way);
}
bool FS47HighwayUfo::Start(bool Forced,bool Follow)
{
 if(!CanStart(Forced)||!Visual->Prepare(!Follow))return false;
 Visual->ReleaseCollision();Visual->BindCollision();
 const auto D=M->World->CabDrive();const FVector O=RoadOrigin();Sign=-FMath::Cos(D->Heading)>=0?1:-1;
 StartZ=FMath::Clamp(D->Pos.Z-O.Z+Sign*PatrolLead,PatrolNorth,PatrolSouth);
 const FVector2D StartPos=HwyAt(StartZ,-Sign*1.8);
 CarAt=Ground(StartPos.X,StartPos.Y);
 if(!Follow&&!Visual->Clear(CarAt)){Visual->ReleaseCollision();return false;}
 bActive=true;bFollow=Follow;bSeen=bSawCar=bSawPass=bLogged=bEscaped=false;bCarRetained=!Follow;bResumePending=false;
 Age=Rest=HiddenFor=SoundAt=0;CarSpeed=14;LastNight=NightId();After=EAfter::None;Serial=FMath::Min(1000000,Serial+1);Outcome.Empty();
 UfoAt=Follow?Ground(D->Pos.X-Sign*2,D->Pos.Z-Sign*55)+FVector(0,12,0):Ground(CarAt.X,CarAt.Z+Sign*85)+FVector(0,15,0);PassStart=PassTarget=FVector::ZeroVector;
 Draw();Changed();UE_LOG(LogS47HighwayUfo,Display,TEXT("S47: highway UFO %s started at road %.1fm going %s, player at %.1fm, %s, incident %d"),Follow?TEXT("follow"):TEXT("patrol"),StartZ,Bound(Sign),D->Pos.Z-O.Z,Forced?TEXT("asked for"):TEXT("by itself"),Serial);return true;
}
bool FS47HighwayUfo::Force(bool Follow){return Start(true,Follow);}
FString FS47HighwayUfo::PhotoIncidentId()const
 {return bActive&&RoadVisible()&&Visual&&Visual->Ufo&&Visual->Ufo->Presented()?FString::Printf(TEXT("highway-ufo.%s.%d.%d"),bFollow?TEXT("follow"):TEXT("patrol"),LastNight,Serial):FString();}
TArray<UStaticMeshComponent*> FS47HighwayUfo::PhotoParts()const
 {return !PhotoIncidentId().IsEmpty()?Visual->Ufo->PhotoParts():TArray<UStaticMeshComponent*>();}
bool FS47HighwayUfo::CancelForTest(){if(!bActive)return false;Finish(TEXT("cancelled"));bCarRetained=false;After=EAfter::None;Visual->Hide();return true;}
void FS47HighwayUfo::Changed()const{if(M)M->RequestAutosave();}
bool FS47HighwayUfo::ClearSight(const FVector& Eye,const FVector& At,const UPrimitiveComponent* Target,FString* BlockedBy)const
{
 if(BlockedBy)BlockedBy->Empty();
 if(!M||!M->Web||!M->Web->GetWorld()){if(BlockedBy)*BlockedBy=TEXT("world-unavailable");return false;}
 auto* Web=M->Web.Get();FCollisionQueryParams Q(SCENE_QUERY_STAT(HighwayUfoSight),true);if(M->Player)Q.AddIgnoredActor(M->Player);
 // Match the established Glimpses/SC03 sight policy. Keep tracing after an
 // interaction proxy or clear pane; the wall, sill or cab pillar behind it still blocks.
 for(int32 I=0;I<24;++I)
 {
  FHitResult Hit;
  if(!Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(Eye),S47Three::ToUE(At),ECC_Visibility,Q))return true;
  const auto* C=Hit.GetComponent();if(!C){if(BlockedBy)*BlockedBy=TEXT("unknown-component");return false;}
  if(Target&&C==Target)return true;
  bool Solid=C->IsVisible()&&!C->bHiddenInGame;
  const auto* Node=Web->Node(Web->NodeOf(C));
  if(Node&&Node->Name.StartsWith(TEXT("proxy")))Solid=false;
  if(const auto* Mat=C->GetMaterial(FMath::Max<int32>(0,Hit.ElementIndex)))
  {
   float Opacity=1;Mat->GetScalarParameterValue(TEXT("Opacity"),Opacity);
   if(Mat->GetBlendMode()==BLEND_Additive||(Mat->GetBlendMode()==BLEND_Translucent&&Opacity<.5f))Solid=false;
  }
  if(Solid){if(BlockedBy)*BlockedBy=Node&&!Node->Name.IsEmpty()?Node->Name:C->GetName();return false;}
  Q.AddIgnoredComponent(C);
 }
 if(BlockedBy)*BlockedBy=TEXT("trace-limit");return false;
}
bool FS47HighwayUfo::PhotoLineClear(const FVector& FromUE,const FVector& AtUE,const UPrimitiveComponent* Subject)const
 {return ClearSight(S47Three::ToThree(FromUE),S47Three::ToThree(AtUE),Subject,&PhotoSightBlocker);}
bool FS47HighwayUfo::Visible(const FVector& At,const UPrimitiveComponent* Target)const
{
 FString& Blocker=Visual&&Target==Visual->HitBox.Get()?CarSightBlocker:UfoSightBlocker;Blocker.Empty();
 if(!M||!M->Night||!M->Web||!RoadVisible()){Blocker=TEXT("outside-road");return false;}
 const auto Cam=M->Night->GlimpseIn(true).Cam;const FVector To=At-Cam.Pos;
 if(To.Size()>600){Blocker=TEXT("outside-range");return false;}
 if(!To.IsNearlyZero()&&FVector::DotProduct(To.GetSafeNormal(),Cam.Forward)<.70){Blocker=TEXT("outside-view");return false;}
 return ClearSight(Cam.Pos,At,Target,&Blocker);
}
bool FS47HighwayUfo::ClearToPlayer()const
 {return ClearSight(UfoAt,PlayerAt()+FVector(0,1.2,0),nullptr,&FollowSightBlocker);}
FString FS47HighwayUfo::StageName()const
 {if(!bActive)return Outcome.IsEmpty()?TEXT("idle"):TEXT("done");if(Age<8)return TEXT("approach");if(Age<24)return TEXT("pursuit");if(Age<32)return TEXT("pass");return TEXT("depart");}
void FS47HighwayUfo::Advance(double Dt)
{
 const double Before=Age;Age=FMath::Min(EndTime,Age+Dt);const FVector O=RoadOrigin();
 if(!bFollow)
 {
  // It slows for the end of its stretch rather than stopping dead at it, on whichever way it is going.
  const double Room=Sign>0?PatrolSouth-(CarAt.Z-O.Z):(CarAt.Z-O.Z)-PatrolNorth;
  const double Desired=FMath::Min(14*(1-Smooth(28,40,Age)),FMath::Max(0.,Room)*.35);double Speed=FMath::Min(Desired,CarSpeed+2.5*Dt);
  // Braking checks the swept stopping corridor, not just the destination.
  const double Brake=Speed*Speed/8+5;bool Clear=true;
  const double CurZ=CarAt.Z-O.Z;
  for(double S=1;S<=Brake;S+=1)
  {
   const FVector2D Ahead=HwyAt(CurZ+Sign*S,-Sign*1.8);
   if(!Visual->Clear(FVector(Ahead.X,CarAt.Y,Ahead.Y))){Clear=false;break;}
  }
  if(!Clear)Speed=FMath::Max(0.,CarSpeed-5*Dt);
  const double NextZ=CurZ+Sign*Speed*Dt;
  const double LaneOff=FMath::Lerp(-Sign*1.8,-Sign*7.7,Smooth(31,40,Age));
  const FVector2D NextPos=HwyAt(NextZ,LaneOff);
  FVector Next=Ground(NextPos.X,NextPos.Y);
  if(Next.Z-O.Z<PatrolNorth||Next.Z-O.Z>PatrolSouth){Speed=0;Next=CarAt;}
  if(!Visual->Clear(Next)){Speed=0;Next=CarAt;}
  CarAt=Next;CarSpeed=Speed;
  if(Age<24)
  {
   const FVector2D UfoXZ=HwyAt(CarAt.Z-O.Z+Sign*FMath::Lerp(85.,48.,Smooth(8,24,Age)),-Sign*1.3);
   UfoAt=Ground(UfoXZ.X,UfoXZ.Y)+FVector(0,FMath::Lerp(15.,9.,Smooth(0,24,Age)),0);
  }
 }
 else if(Age<24)
 {
  const FVector Target=PlayerAt()+FVector(-Sign*2,12,-Sign*35);const FVector To=Target-UfoAt;
  UfoAt+=To.GetClampedToMaxSize(22*Dt);
  const bool Outrun=FVector::Dist(UfoAt,Target)>45;
  const bool Covered=FMath::Abs(S47RoadTerrain::HighwaySignedOffset(PlayerAt().X-O.X,PlayerAt().Z-O.Z))>8&&!ClearToPlayer();
  HiddenFor=(Outrun||Covered)?HiddenFor+Dt:0;
  if(Age>8&&HiddenFor>=2){bEscaped=true;Age=24;}
 }
 if(Before<24&&Age>=24)
 {
  PassStart=UfoAt;FVector Target=PlayerAt();if(FVector::Dist2D(S47Three::ToUE(Target),S47Three::ToUE(UfoAt))>23000)Target=CarAt;
  PassTarget=Ground(Target.X+Sign*5,Target.Z-Sign*65)+FVector(0,bEscaped?45:10,0);Changed();
 }
 if(Age>=24&&Age<32)UfoAt=FMath::Lerp(PassStart,PassTarget,Smooth(24,32,Age));
 if(Age>=32)UfoAt=PassTarget+FVector(Sign*270,190,-Sign*520)*Smooth(32,44,Age);
 if(Age>=EndTime)Finish(bEscaped?TEXT("escaped"):TEXT("departed"));
}
void FS47HighwayUfo::Draw()
{
 if(!Visual||!RoadVisible()){if(Visual)Visual->Hide();return;}
 const bool Calm=M&&M->Flow&&M->Flow->bCalmFlash;
 Visual->ShowCar(bCarRetained&&!bFollow,CarAt,Sign,Age,Calm);
 if(!bActive){if(Visual->Ufo)Visual->Ufo->Hide();Visual->SoundOff();return;}
 if(!Visual->Prepare(!bFollow))return;
 FS47UfoPresentation::FFrame F;F.Position=UfoAt;F.GroundTarget=Ground(UfoAt.X,UfoAt.Z);F.Forward=Age<24?FVector(0,0,Sign):FVector(0,0,-Sign);F.Seconds=Age;
 F.Width=8;F.Opacity=Smooth(0,3,Age)*(1-Smooth(40,44,Age));F.Beam=Age<24?.40:.65*(1-Smooth(32,40,Age));F.NearWhite=Smooth(22,27,Age)*(1-Smooth(31,36,Age));F.bCalm=Calm;
 Visual->Ufo->Show(F);Visual->Sound(true,bFollow,UfoAt,CarAt,Age,CarSpeed);
 if(M&&M->Player)Visual->Strange.Frame(M,true,{UfoAt},{F.Opacity},S47Three::ToThree(M->Player->EyeUE()),FApp::GetDeltaTime(),F.GroundTarget);
}
void FS47HighwayUfo::Note()
{
 if(bLogged||!bSeen||!M)return;bLogged=true;
 FS47Happenings::TellOther(M,TEXT("highway ufo"),FString::Printf(TEXT("%d"),Serial)); // M1-MEASURE-20261113: seen, as its record says
 FString Text=bFollow?TEXT("A low light came up behind the truck and followed it along the highway."):TEXT("A low red light moved along the highway.");
 if(bSawCar&&!bFollow)Text+=TEXT(" A patrol car followed it.");
 if(bSawPass)Text+=TEXT(" Then the light turned back and came past me low, lighting up the road.");
 if(bEscaped)Text+=TEXT(" I got clear of it. The truck still ran.");
 if(M->IsFreeform()&&M->Freeform)M->Freeform->RecordEvidence(FString::Printf(TEXT("highway-light-%d"),Serial),TEXT("FIELD OBSERVATION / HIGHWAY\n")+Text);
 else if(M->Story)M->Story->Note(Text);
}
void FS47HighwayUfo::Finish(const FString& Why)
{
 if(!bActive)return;bActive=false;Outcome=Why;Rest=QuietTime;Note();
 if(!bFollow&&bCarRetained&&(Why==TEXT("departed")||Why==TEXT("escaped")))Park(); // SHERIFF-AFTER-20261115if(M&&M->IsFreeform()&&M->Rhythm)M->Rhythm->Ended(TEXT("highway_ufo"));if(Visual->Ufo)Visual->Ufo->Hide();Visual->SoundOff();Changed();
 UE_LOG(LogS47HighwayUfo,Display,TEXT("S47: highway UFO %s; seen=%d car=%d pass=%d incident=%d"),*Why,bSeen,bSawCar,bSawPass,Serial);
}
void FS47HighwayUfo::Step(double Dt)
{
 if(!bEnabled||!M||!FMath::IsFinite(Dt)||Dt<=0)return;
 if(Held()){if(Visual)Visual->SoundOff();return;}
 Dt=FMath::Min(Dt,.25);
 if(bResumePending)
 {
  bResumePending=false;
  if(!RoadVisible()){if(bActive)Finish(TEXT("resume-away"));bCarRetained=false;Visual->Hide();Changed();}
  else if(!Visual->Prepare(!bFollow)){if(bActive)Finish(TEXT("art-unavailable"));bCarRetained=false;Visual->Hide();Changed();}
 }
 if(Rest>0)Rest=FMath::Max(0.,Rest-Dt);
 if(!bActive)
 {
  StepAfter(Dt); // SHERIFF-AFTER-20261115: the parked car, its leaving, and the marks it left
  if(CanStart(false))Start(false,M->IsFreeform()&&(Serial%2)==1);return;
 }
 if(!RoadVisible()){Finish(TEXT("left-road"));bCarRetained=false;Visual->Hide();return;}
 // FLERNATT-LENGRE-20261120: in F10's natural run at speed the passage ages at the night's pace, as the Director's events do
 // (TestEventPace; 1 in a real game). Its 44 real seconds at x60 filled a whole night and held the run's tour on the road (night 11).
 {const double Pace=M->Freeform&&M->Freeform->Director?FMath::Max(1.,M->Freeform->Director->TestPaceNow()):1.;double Left=Dt*Pace;
  while(Left>1e-9&&bActive){const double Piece=FMath::Min(Left,.25);Advance(Piece);Left-=Piece;}}
 Draw();
 if(bActive&&Visual->Ufo&&Visual->Ufo->Presented())
 {
  const bool SeenNow=Visible(UfoAt,Visual->Ufo->SightTarget());bSeen|=SeenNow;bSawPass|=SeenNow&&Age>=24&&Age<32&&FVector::Dist(PlayerAt(),UfoAt)<=45;
  bSawCar|=!bFollow&&Visual->bCarShown&&Visible(CarAt+FVector(0,1,0),Visual->HitBox.Get());
 }
}
// ---------- SHERIFF-AFTER-20261115 (Tom 15 November: "Sheriff-bil fulgte UFO, og så stoppet ved veikanten og bare står der") ----------
// Before this the patrol pulled onto the shoulder at 31 to 40 seconds and, the light gone, stayed there with its lights going until the
// player was 700 m off or left the road: bCarRetained had no end of its own. Now it sits a while (SitFor, real seconds: at Freeform's
// night clock half a minute is some seven of its minutes, room to walk over), the roof lights going and a hand lamp over the brush,
// the radio on; then it drives off slowly to town (south, turning about first if it came north), out of sight past the rise, and is
// gone. Walk up to it while it sits and he says two lines. Not a dangerous encounter: nothing touches the player.
namespace
{
 struct FTalk{const TCHAR* Ask;const TCHAR* Answer;};
 const FTalk Talks[]={
  {TEXT("Evening. You see where it went?"),TEXT("Didn't see a thing. Neither did you. Go on home.")},
  {TEXT("You're the one from the dishes. Out late."),TEXT("Nothing on this road tonight but you and me. Drive careful.")},
  {TEXT("Stay back from the car, please. You see which way?"),TEXT("No? Me neither. That's how it'll read in the morning.")},
 };
 constexpr double SitLeast=25,SitMost=45,AskAfter=4.5,SouthLane=-1.8,ParkLane=7.7,UTurn=8,Pull=2;
 const TCHAR* const ShoulderRow=TEXT("WORTH A LOOK / The shoulder of the highway where the sheriff's car sat. Before noon.");
 const TCHAR* const ShoulderSeen=S47TextCritic::T(TEXT("Tire marks pressed deep into the shoulder where the patrol car sat. Boot prints go out into the brush, stop, and come back faster."),TEXT("Tyre marks pressed deep into the shoulder where the patrol car sat. Boot prints go out into the brush, stop, and come back faster."));
 double Roll(int32 Serial,int32 Night){return double((uint32(Serial)*2654435761u^uint32(Night+1000)*40503u)%1000u)/1000.;}
 FString SheriffNote(double Sign,int32 Talk,bool bGone)
 {
  FString Text=FString::Printf(TEXT("The sheriff's car followed a light %s along the highway. When the light was gone it pulled onto the shoulder and sat there with its roof lights going, a hand lamp moving over the brush."),Sign>0?TEXT("south"):TEXT("north"));
  if(Talk>=2)Text+=TEXT(" I walked over. He asked if I saw where it went, and answered for me.");
  else if(Talk==1)Text+=TEXT(" I walked over. He asked if I saw where it went.");
  Text+=bGone?TEXT(" Then it drove off slowly toward town."):TEXT(" I didn't see it go.");
  return Text;
 }
}
const TArray<FString>& FS47HighwayUfo::SheriffLines()
{
 static const TArray<FString> All=[]{TArray<FString> Out;for(const FTalk& T:Talks){Out.Add(T.Ask);Out.Add(T.Answer);}
  Out.Add(ShoulderRow);Out.Add(ShoulderSeen);for(const double Way:{1.,-1.})for(int32 K=0;K<3;++K)for(const bool bGone:{false,true})Out.Add(SheriffNote(Way,K,bGone));return Out;}();
 return All;
}
void FS47HighwayUfo::Park()
{
 After=EAfter::Waiting;Sat=LeaveT=Travel=Blocked=0;Talk=0;TalkT=-1;bAfterLogged=bMarkSeen=false;MarkUntil=0;
 SitFor=FMath::Lerp(SitLeast,SitMost,Roll(Serial,LastNight));ParkX=CarAt.X;ParkZ=CarAt.Z;CarYaw=Sign>0?UE_DOUBLE_PI:0;MarkAt=CarAt;CarSpeed=0;
 UE_LOG(LogS47HighwayUfo,Display,TEXT("S47: highway patrol sits on the shoulder at road %.1fm for %.0fs, incident %d"),CarAt.Z-RoadOrigin().Z,SitFor,Serial);Changed();
}
void FS47HighwayUfo::AdvanceAfter(double Dt,bool bSeenNow)
{
 if(After==EAfter::Waiting)
 {
  Sat+=Dt;
  if(Sat>=SitFor||Sat>=SitMost*3){After=EAfter::Leaving;LeaveT=Travel=Blocked=0;CarSpeed=0;Changed();UE_LOG(LogS47HighwayUfo,Display,TEXT("S47: highway patrol pulls out for town, incident %d, talk=%d"),Serial,Talk);}
  return;
 }
 if(After!=EAfter::Leaving)return;
 const FVector O=RoadOrigin();const double Lane=O.X+SouthLane;
 LeaveT+=Dt;
 if(Sign<0&&LeaveT<Pull+UTurn)
 {
  // It came north: round in the road to face town, a half circle from the shoulder to the south-bound lane.
  const double U=Smooth(Pull,Pull+UTurn,LeaveT),Theta=UE_DOUBLE_PI*U,Mid=(ParkX+Lane)/2,R=(ParkX-Lane)/2;
  const FVector Next=Ground(Mid+R*FMath::Cos(Theta),ParkZ-R*FMath::Sin(Theta));
  if(LeaveT<=Pull||Visual->Clear(Next)){CarAt=Next;CarYaw=Theta;Blocked=FMath::Max(0.,Blocked-Dt);}else{LeaveT-=Dt;Blocked+=Dt;}
 }
 else
 {
  const double Go=Sign<0?Pull+UTurn:Pull,Want=LeaveT<Go?0.:FMath::Min(9.,.5+.9*(LeaveT-Go));
  const double Speed=FMath::Clamp(FMath::Min(Want,CarSpeed+1.5*Dt),0.,9.);
  const double From=Sign>0?ParkX:Lane;
  const double NextTravel=Travel+Speed*Dt,NextRoadZ=CarAt.Z-O.Z+Speed*Dt;
  auto LaneX=[&](double D,double Rz){return FMath::Lerp(From,S47RoadTerrain::LivingRoadsEnabled()?HwyAt(Rz,SouthLane).X:Lane,Smooth(0,35,D));};
  const FVector Next=Ground(LaneX(NextTravel,NextRoadZ),CarAt.Z+Speed*Dt);
  if(Speed<=0||Visual->Clear(Next))
  {
   const FVector Prev=CarAt;
   CarAt=Next;Travel=NextTravel;CarSpeed=Speed;
   CarYaw=Speed>0&&FMath::Abs(Next.Z-Prev.Z)>1e-6?UE_DOUBLE_PI+FMath::Atan2(Next.X-Prev.X,Next.Z-Prev.Z):UE_DOUBLE_PI+FMath::Atan2(LaneX(Travel+1,NextRoadZ+1)-LaneX(Travel,NextRoadZ),1.);
   Blocked=FMath::Max(0.,Blocked-Dt);
  }
  else{CarSpeed=0;Blocked+=Dt;}
 }
 // Out of sight past the rise, or far enough down the road whatever is watching; never left standing in the way for good.
 if((Travel>=240&&!bSeenNow)||Travel>=480||CarAt.Z-O.Z>2550||(Blocked>20&&!bSeenNow)||Blocked>45||LeaveT>150)EndAfter(TEXT("gone"));
}
void FS47HighwayUfo::EndAfter(const TCHAR* Why)
{
 if(After!=EAfter::Waiting&&After!=EAfter::Leaving)return;
 const bool bGone=FCString::Strcmp(Why,TEXT("gone"))==0;
 NoteAfter();if(bAfterLogged&&M){FString Text=SheriffNote(Sign,Talk,bGone);
  if(M->IsFreeform()&&M->Freeform)M->Freeform->RecordEvidence(FString::Printf(TEXT("highway-sheriff-%d"),Serial),TEXT("FIELD OBSERVATION / HIGHWAY\n")+Text);
  else if(M->Story)M->Story->Note(Text);}
 After=EAfter::Done;bCarRetained=false;CarSpeed=0;if(Visual){Visual->ShowCar(false,FVector::ZeroVector,1,0,false);Visual->ParkSoundOff();}
 // Where it sat stays worth a look until noon (Freeform: the night clock runs on to the morning).
 if(bAfterLogged&&M&&M->IsFreeform()){const double Now=Clock();double Noon=FMath::FloorToDouble(Now/86400.)*86400.+12*3600.;if(Noon<=Now)Noon+=86400.;MarkUntil=Noon;}
 UE_LOG(LogS47HighwayUfo,Display,TEXT("S47: highway patrol %s; sat=%.0fs travel=%.0fm talk=%d noted=%d incident=%d"),Why,Sat,Travel,Talk,bAfterLogged,Serial);Changed();
}
void FS47HighwayUfo::NoteAfter(){bAfterLogged=bSawCar||Talk>0;}
bool FS47HighwayUfo::LookRow(double Now,FString& Row,bool& bDone)const
{
 if(After!=EAfter::Done||!bAfterLogged||MarkUntil<=0||Now>=MarkUntil)return false;
 Row=ShoulderRow;bDone=bMarkSeen;return true;
}
bool FS47HighwayUfo::LookMark(double Now,FVector& OutAt)const
{
 FString Row;bool bDone=false;
 if(!LookRow(Now,Row,bDone)||bDone)return false;
 OutAt=MarkAt;return true;
}
void FS47HighwayUfo::StepAfter(double Dt)
{
 // A car kept from an older save (or any kept car with no sitting of its own) sits and goes as the rest do.
 if(!bActive&&bCarRetained&&!bFollow&&After==EAfter::None)Park();
 if(After==EAfter::Waiting||After==EAfter::Leaving)
 {
  if(!bCarRetained)EndAfter(TEXT("hidden"));
  else if(!RoadVisible()||FVector::Dist(PlayerAt(),CarAt)>700){EndAfter(TEXT("away"));if(Visual)Visual->Hide();}
  else
  {
   if(After==EAfter::Waiting&&M&&M->World)
   {
    const bool bDrive=M->World->bDriving&&M->World->CabDrive();const FVector P=PlayerAt();
    const bool bClose=FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(CarAt.X,CarAt.Z))<(bDrive?7.5:4.5)&&(!bDrive||FMath::Abs(M->World->CabDrive()->Speed)<1.5);
    const FTalk& T=Talks[(Serial+FMath::Max(0,LastNight))%int32(UE_ARRAY_COUNT(Talks))];
    auto Say=[this](const TCHAR* Line){if(M->UI)M->UI->Toast(SheriffSpeaker()+TEXT(": ")+Line,5.5f);if(M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.25f,.Rate=.7f,.At=CarAt});};
    if(Talk==0&&bClose){Talk=1;TalkT=0;Say(T.Ask);Sat=FMath::Min(Sat,SitFor-AskAfter-4);Changed();}
    else if(Talk>=1)TalkT+=Dt;
    if(Talk==1&&TalkT>=AskAfter){Talk=2;Say(T.Answer);Sat=FMath::Min(Sat,SitFor-3.5);Changed();}
   }
   const bool bSeenNow=After==EAfter::Leaving&&Visual&&Visual->bCarShown&&Visible(CarAt+FVector(0,1,0),Visual->HitBox.Get());
   AdvanceAfter(Dt,bSeenNow);
   if(Visual&&(After==EAfter::Waiting||After==EAfter::Leaving))
   {
    const bool Calm=M&&M->Flow&&M->Flow->bCalmFlash;const bool bSit=After==EAfter::Waiting;
    const double Bar=bSit?1.:1-Smooth(0,1.5,LeaveT),Lamp=bSit?Smooth(2,4,Sat)*(1-Smooth(SitFor-2.5,SitFor-.5,Sat))*(Talk>0?0.:1.):0.;
    const double Sweep=UE_DOUBLE_HALF_PI+.75*FMath::Sin(Sat*.38)+.15*FMath::Sin(Sat*1.7);
    Visual->ShowCar(true,CarAt,Sign,EndTime+Sat+LeaveT,Calm,CarYaw,Bar,Lamp,Sweep);
    Visual->ParkSound(true,CarAt,Dt,bSit?(Talk>0?.35:1.):1-Smooth(0,2,LeaveT),bSit?1.:1+.4*FMath::Clamp(CarSpeed/9.,0.,1.));
   }
  }
 }
 if(MarkUntil>0)
 {
  if(Clock()>=MarkUntil){MarkUntil=0;if(Visual)Visual->ShowMarks(false,FVector::ZeroVector,0);Changed();return;}
  const bool bRoad=RoadVisible()&&Visual&&Visual->Prepare(true);if(Visual)Visual->ShowMarks(bRoad,MarkAt,Sign>0?UE_DOUBLE_PI:0);
  if(bRoad&&!bMarkSeen&&M&&M->World&&!M->World->bDriving&&FVector2D::Distance(FVector2D(PlayerAt().X,PlayerAt().Z),FVector2D(MarkAt.X,MarkAt.Z))<3.5)
  {
   bMarkSeen=true;if(M->UI)M->UI->Toast(ShoulderSeen,7);
   if(M->IsFreeform()&&M->Freeform)M->Freeform->RecordEvidence(FString::Printf(TEXT("highway-shoulder-%d"),Serial),FString(TEXT("FIELD OBSERVATION / HIGHWAY SHOULDER\n"))+ShoulderSeen);
   UE_LOG(LogS47HighwayUfo,Display,TEXT("S47: highway shoulder looked at, incident %d"),Serial);Changed();
  }
 }
}
void FS47HighwayUfo::SaveAfter(S47J::FObj& O)const
{
 if(After==EAfter::None&&MarkUntil<=0)return; // (optional: older saves have none)
 auto A=S47J::New();S47J::Set(A,TEXT("phase"),int32(After));S47J::Set(A,TEXT("sat"),Sat);S47J::Set(A,TEXT("sitFor"),SitFor);S47J::Set(A,TEXT("leaveT"),LeaveT);S47J::Set(A,TEXT("travel"),Travel);
 S47J::Set(A,TEXT("talk"),Talk);S47J::Set(A,TEXT("heading"),CarYaw);S47J::Set(A,TEXT("parkX"),ParkX);S47J::Set(A,TEXT("parkZ"),ParkZ);S47J::Set(A,TEXT("noted"),bAfterLogged);
 S47J::Set(A,TEXT("markSeen"),bMarkSeen);S47J::Set(A,TEXT("mark"),Vector(MarkAt));S47J::Set(A,TEXT("markUntil"),MarkUntil);S47J::Set(O,TEXT("after"),A);
}
void FS47HighwayUfo::LoadAfter(const S47J::FObj& O)
{
 const S47J::FObj A=S47J::Obj(O,TEXT("after"));if(!A)return; // an older save: a kept car sits and goes (StepAfter)
 const int32 Phase=FMath::Clamp(int32(Number(A,TEXT("phase"),0,3)),0,3);After=EAfter(Phase);
 Sat=Number(A,TEXT("sat"),0,SitMost*3);SitFor=Number(A,TEXT("sitFor"),SitLeast,SitMost,SitLeast);LeaveT=Number(A,TEXT("leaveT"),0,150);Travel=Number(A,TEXT("travel"),0,480);
 Talk=FMath::Clamp(int32(Number(A,TEXT("talk"),0,2)),0,2);TalkT=Talk>0?AskAfter:-1;CarYaw=Number(A,TEXT("heading"),-10,10,Sign>0?UE_DOUBLE_PI:0);
 ParkX=Number(A,TEXT("parkX"),-100000,100000,CarAt.X);ParkZ=Number(A,TEXT("parkZ"),-100000,100000,CarAt.Z);bAfterLogged=S47J::Bool(A,TEXT("noted"));bMarkSeen=S47J::Bool(A,TEXT("markSeen"));
 MarkAt=ReadVector(A,TEXT("mark"),CarAt);MarkUntil=Number(A,TEXT("markUntil"),0,3153600000.);
 // A sitting or leaving car only with the car itself kept and valid (Begin's checks); otherwise it is over.
 if((After==EAfter::Waiting||After==EAfter::Leaving)&&(!bCarRetained||bActive||bFollow))After=bActive?EAfter::None:EAfter::Done;
 const FVector Or=RoadOrigin();if(FMath::Abs(ParkX-Or.X)>50||FMath::Abs(MarkAt.X-Or.X)>50){ParkX=CarAt.X;ParkZ=CarAt.Z;MarkUntil=0;}
}
S47J::FObj FS47HighwayUfo::Save()const
{
 auto O=S47J::New();S47J::Set(O,TEXT("v"),1);S47J::Set(O,TEXT("active"),bActive);S47J::Set(O,TEXT("follow"),bFollow);S47J::Set(O,TEXT("seen"),bSeen);S47J::Set(O,TEXT("sawCar"),bSawCar);S47J::Set(O,TEXT("sawPass"),bSawPass);S47J::Set(O,TEXT("logged"),bLogged);S47J::Set(O,TEXT("escaped"),bEscaped);S47J::Set(O,TEXT("carRetained"),bCarRetained);
 S47J::Set(O,TEXT("night"),LastNight);S47J::Set(O,TEXT("serial"),Serial);S47J::Set(O,TEXT("age"),Age);S47J::Set(O,TEXT("rest"),Rest);S47J::Set(O,TEXT("startZ"),StartZ);S47J::Set(O,TEXT("direction"),Sign);S47J::Set(O,TEXT("carSpeed"),CarSpeed);S47J::Set(O,TEXT("hiddenFor"),HiddenFor);S47J::Set(O,TEXT("outcome"),Outcome);
 S47J::Set(O,TEXT("car"),Vector(CarAt));S47J::Set(O,TEXT("ufo"),Vector(UfoAt));S47J::Set(O,TEXT("passStart"),Vector(PassStart));S47J::Set(O,TEXT("passTarget"),Vector(PassTarget));SaveAfter(O);return O;
}
S47J::FObj FS47HighwayUfo::Readback()const
{
 auto O=Save();S47J::Set(O,TEXT("phase"),StageName());S47J::Set(O,TEXT("busy"),Busy());S47J::Set(O,TEXT("roadVisible"),RoadVisible());S47J::Set(O,TEXT("carShown"),Visual&&Visual->bCarShown);S47J::Set(O,TEXT("tripoCar"),Visual&&Visual->bTripo);S47J::Set(O,TEXT("patrolLampsInBar"),Visual&&Visual->LampsInBar());S47J::Set(O,TEXT("playerEngine"),M&&M->World&&M->World->CabDrive()?M->World->CabDrive()->bEngine:false);
 S47J::Set(O,TEXT("ufoSightBlocker"),UfoSightBlocker);S47J::Set(O,TEXT("patrolSightBlocker"),CarSightBlocker);S47J::Set(O,TEXT("followSightBlocker"),FollowSightBlocker);S47J::Set(O,TEXT("photoSightBlocker"),PhotoSightBlocker);
 {static const TCHAR* const Names[]={TEXT("none"),TEXT("waiting"),TEXT("leaving"),TEXT("done")};S47J::Set(O,TEXT("afterPhase"),Names[int32(After)]);S47J::Set(O,TEXT("afterMarks"),MarkUntil>0);}
 if(Visual&&Visual->Ufo)S47J::Set(O,TEXT("presentation"),Visual->Ufo->Readback());return O;
}
bool FS47HighwayUfo::SelfTest(TArray<FString>& Lines)
{
 bool Ok=true;auto Check=[&](bool V,const TCHAR* Text){Lines.Add(FString::Printf(TEXT("%s highway UFO: %s"),V?TEXT("PASS"):TEXT("FAIL"),Text));Ok&=V;};
 FS47HighwayUfo H(nullptr);H.Begin(nullptr);Check(!H.Busy()&&H.StageName()==TEXT("idle"),TEXT("old cases begin without an invented encounter"));
 auto S=S47J::New();S47J::Set(S,TEXT("v"),1);S47J::Set(S,TEXT("active"),true);S47J::Set(S,TEXT("serial"),3);S47J::Set(S,TEXT("night"),7);S47J::Set(S,TEXT("age"),25.5);S47J::Set(S,TEXT("startZ"),850);S47J::Set(S,TEXT("car"),Vector(Ground(7998.2,1100)));S47J::Set(S,TEXT("ufo"),TArray<double>{8005,14,1000});S47J::Set(S,TEXT("passStart"),TArray<double>{7998,14,1150});S47J::Set(S,TEXT("passTarget"),TArray<double>{8005,11,950});S47J::Set(S,TEXT("seen"),true);S47J::Set(S,TEXT("logged"),true);S47J::Set(S,TEXT("carRetained"),true);
 H.Begin(S);const auto Round=H.Save();Check(H.Busy()&&H.StageName()==TEXT("pass")&&H.EventAge()==25.5&&S47J::Bool(Round,TEXT("logged"))&&S47J::Int(Round,TEXT("serial"))==3,TEXT("pass reload preserves time, identity and written observation"));
 S47J::Set(S,TEXT("car"),TArray<double>{0,0,0});H.Begin(S);Check(!S47J::Bool(H.Save(),TEXT("active"))&&!S47J::Bool(H.Save(),TEXT("carRetained")),TEXT("malformed positions cannot materialize a car in another area"));
 H.Begin(nullptr);H.bActive=true;H.Age=24;H.PassStart=FVector(8000,12,1200);H.PassTarget=FVector(8005,10,1000);H.CarAt=Ground(7998.2,1100);H.StartZ=850;H.bFollow=true;H.Advance(4);Check(H.UfoAt.Z<1200&&H.UfoAt.Z>1000&&H.Age==28,TEXT("near pass travels a fixed world route without moving the player"));
 Check(FootprintHits(FVector(0,0,0),FS47Obstacle::Box(1,2,-1,1))&&!FootprintHits(FVector(0,0,0),FS47Obstacle::Box(2,3,-1,1))&&FootprintHits(FVector(0,0,0),FS47Obstacle::Circle(0,3,.5)),TEXT("vehicle clearance handles wall and circular road obstacles"));
 Check(RoomAhead(650,1)&&RoomAhead(1400,-1)&&!RoomAhead(1700,1)&&!RoomAhead(400,-1),TEXT("a developer's encounter asks for room ahead in the direction driven"));
 bool Runs=true;for(const double Way:{1.,-1.})for(double Z=0;Z<2400;Z+=10)if(OpenStretch(Z,Way))
 {
  // Fourteen metres a second for the half minute before it pulls over: its whole run on the patrol's stretch, clear of the survey track.
  const double From=Z+Way*PatrolLead,To=From+Way*14*30;
  Runs&=RoomAhead(Z,Way)&&From>PatrolNorth&&From<PatrolSouth&&To>PatrolNorth&&To<PatrolSouth&&FMath::Min(From,To)>610&&Way*(From-Z)>0;
 }
 Check(Runs&&OpenStretch(800,1)&&OpenStretch(1500,-1)&&!OpenStretch(800,-1)&&!OpenStretch(1500,1),TEXT("it starts by itself going north or going south, each on open road ahead of the driver"));
 // North-bound: the same stages mirrored, the patrol on its own side of the road and the light ahead of it.
 H.Begin(nullptr);H.bActive=true;H.Sign=-1;H.StartZ=1200;H.CarSpeed=14;H.CarAt=Ground(RoadOrigin().X+1.8,RoadOrigin().Z+1200);
 const FVector NorthFrom=H.CarAt;H.Advance(.25);H.Advance(.25);
 Check(H.CarAt.Z<NorthFrom.Z&&H.UfoAt.Z<H.CarAt.Z&&H.CarAt.X>RoadOrigin().X,TEXT("north-bound the patrol runs north in its own lane, behind the light"));
 S47J::Set(S,TEXT("direction"),-1.);S47J::Set(S,TEXT("car"),Vector(Ground(8001.8,1100)));H.Begin(S);Check(S47J::Num(H.Save(),TEXT("direction"))==-1.,TEXT("the direction survives Continue"));
 // SHERIFF-CAR-BAR: each roof lamp, its lens and its light, inside the light bar of the car it sits on, red on the driver's side and
 // blue on the other; and the Fairheaven's bar here is the one the town's patrol car lights (Config/Props/town.json).
 {
  bool In=true,Sides=true,Low=true;
  for(const bool bTripo:{false,true})for(int32 Half=0;Half<2;++Half)
  {
   const FBox Glass=BarGlass(bTripo,Half),Lens=LensBox(bTripo,Half);const FVector Lamp=LampAt(bTripo,Half);
   In&=Glass.ExpandBy(.005).IsInside(Lens)&&Glass.IsInside(Lamp);
   Sides&=Half==0?RoadSide(bTripo,Lamp)<-.1:RoadSide(bTripo,Lamp)>.1;
   Low&=Lens.Max.Y<=Glass.Max.Y+.005;
  }
  Low&=BarGlass(false,0).Max.Y<1.6;
  Check(In&&Low,TEXT("the patrol's roof lamps (lens and light) lie inside the bar's glass, none over it"));
  Check(Sides,TEXT("the red half on the driver's side, the blue on the other, on both cars"));
  FString Text;bool Same=false;
  if(FFileHelper::LoadFileToString(Text,*(FPaths::ProjectConfigDir()/TEXT("Props/town.json"))))
  {
   for(const auto& V:S47J::Arr(S47J::Read(Text),TEXT("props")))
   {
    const TSharedPtr<FJsonObject>* O=nullptr;if(!V.IsValid()||!V->TryGetObject(O)||!O||S47J::Str(*O,TEXT("id"))!=TEXT("patrolCar"))continue;
    const auto Bar=S47J::Nums(S47J::Obj(*O,TEXT("beacon")),TEXT("bar"));Same=Bar.Num()==6;
    for(int32 K=0;K<Bar.Num()&&Same;++K)Same&=FMath::IsNearlyEqual(Bar[K],FairBar[K],1e-6);
   }
   Check(Same,TEXT("the highway patrol's bar is the town patrol car's (Config/Props/town.json beacon.bar)"));
  }
  else Lines.Add(TEXT("SKIP highway UFO: Config/Props/town.json not here; the bar's numbers not compared"));
 }
 // SHERIFF-AFTER-20261115: the patrol does not stay on the shoulder; it sits, goes to town, and is gone; Continue keeps where it is.
 {
  bool Gone=true,Town=true,Saved=true;
  for(const double Way:{1.,-1.})
  {
   FS47HighwayUfo P(nullptr);P.Begin(nullptr);P.bEnabled=P.bActive=P.bCarRetained=true;P.Sign=Way;P.Serial=2;P.LastNight=3;P.StartZ=Way>0?800:1500;P.Age=EndTime-.1;P.CarSpeed=0;
   P.CarAt=Ground(RoadOrigin().X-Way*ParkLane,RoadOrigin().Z+1150);const double ParkedZ=P.CarAt.Z;
   P.Advance(.25);
   const bool Sits=P.After==EAfter::Waiting&&P.bCarRetained&&P.Busy()&&P.SitFor>=SitLeast&&P.SitFor<=SitMost;
   P.Sat=5;const auto Mid=P.Save();FS47HighwayUfo Q(nullptr);Q.Begin(Mid);
   Saved&=Q.After==EAfter::Waiting&&Q.bCarRetained&&FMath::IsNearlyEqual(Q.Sat,5.)&&FMath::IsNearlyEqual(Q.SitFor,P.SitFor);
   double T=0;while(P.After!=EAfter::Done&&T<300){P.AdvanceAfter(.25,false);T+=.25;}
   Gone&=Sits&&P.After==EAfter::Done&&!P.bCarRetained&&T<SitMost+60&&P.Travel>=200;
   Town&=P.CarAt.Z>ParkedZ+150&&FMath::IsNearlyEqual(P.CarYaw,UE_DOUBLE_PI,.05)&&FMath::Abs(P.CarAt.X-(RoadOrigin().X+SouthLane))<.2;
   P.Rest=0;const auto End=P.Save();FS47HighwayUfo E(nullptr);E.Begin(End);Saved&=E.After==EAfter::Done&&!E.bCarRetained&&!E.Busy();
  }
  Check(Gone,TEXT("after the light the patrol sits a while on the shoulder, then is gone; never left standing"));
  Check(Town,TEXT("it leaves for town (south), turning about first when it came north, in the south-bound lane"));
  Check(Saved,TEXT("sitting and gone survive Continue (optional key \"after\")"));
  // An older save with a kept car and no "after": read as before, and the car then sits and goes (here: no road, so at once).
  auto Old=S47J::New();S47J::Set(Old,TEXT("v"),1);S47J::Set(Old,TEXT("serial"),2);S47J::Set(Old,TEXT("night"),3);S47J::Set(Old,TEXT("startZ"),800);S47J::Set(Old,TEXT("car"),Vector(Ground(RoadOrigin().X-ParkLane,RoadOrigin().Z+1150)));S47J::Set(Old,TEXT("carRetained"),true);S47J::Set(Old,TEXT("outcome"),TEXT("departed"));
  FS47HighwayUfo L(nullptr);L.Begin(Old);const bool Read=L.bCarRetained&&L.After==EAfter::None&&!S47J::Obj(L.Save(),TEXT("after"));L.StepAfter(.1);
  Check(Read&&L.After==EAfter::Done&&!L.bCarRetained,TEXT("an older save's kept car is read as before and no longer stays"));
  FString Row;bool bDone=false;L.bAfterLogged=true;L.MarkUntil=100;Check(L.LookRow(50,Row,bDone)&&!bDone&&!L.LookRow(150,Row,bDone),TEXT("the shoulder is worth a look until noon, and then off NOW"));
  bool Clean=true;for(const FString& Line:SheriffLines()){const FString Why=S47Script::LintText(Line);if(!Why.IsEmpty()){Clean=false;Lines.Add(FString::Printf(TEXT("FAIL highway UFO: lint \"%s\": %s"),*Line,*Why));}}
  Clean&=S47Dossier::LintWords(SheriffLines()).IsEmpty()&&S47Script::LintText(SheriffSpeaker()).IsEmpty();
  Check(Clean,TEXT("the sheriff's lines, the night log and the NOW row keep to the word limits"));
 }
 H.Stop();Check(!H.Busy(),TEXT("leave-play releases both active encounter and quiet reservation"));return Ok;
}
