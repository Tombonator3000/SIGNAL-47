#include "S47FarmNight.h"
#include "S47Atmos.h"
#include "S47EastWing.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"
#include "S47Herd.h"
#include "S47Cryptid.h"
#include "S47Crosstalk.h"
#include "S47Hive.h"
#include "S47OpenLand.h"
#include "S47Animals.h"
#include "S47TownLayer.h"
#include "S47FarmSite.h"
#include "S47Taken.h"
#include "S47FreeformDirector.h"
#include "S47WebAudio.h"
#include "Components/LocalFogVolumeComponent.h"
#include "HAL/IConsoleManager.h"
#include "S47OutsideLight.h"
#include "S47RoomLights.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47Audio.h"
#include "S47Ambience.h"
#include "S47PassCurve.h"
#include "S47FarmHouse.h"
#include "S47FarmWorld.h"
#include "S47Drive.h"
#include "S47World.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47StreetLamps.h"
#include "S47SaroHero.h"
#include "S47HighwayPower.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Components/SpotLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
 const TCHAR* LoopKey=TEXT("farm-wind");
 constexpr double FarmX=84,FarmZ=492,FarmReach=190; // Middle of the farm in the saro frame, and how far its sounds carry.
 FVector Size(double X,double Y,double Z){const FVector V=S47Three::DirToUE(FVector(X,Y,Z));return FVector(FMath::Abs(V.X),FMath::Abs(V.Y),FMath::Abs(V.Z));}
 // The substation's own frame (Tools/substation): identity panel at (0,-7.28,3.25), facing the road side.
 FVector Substation(double X,double Y,double Z){return FVector(7890,-1.10,536.20)+FVector(-X,Z,Y);}
 TAutoConsoleVariable<int32> CvTrafoPoleShownGround(TEXT("s47.farm.TrafoPoleShownGround"),1,TEXT("1: the trafo lamp pole stands on the ground that is shown (a part of an area not shown is looked past); 0: on the first thing under it (N1823, the old road, in d176)."),ECVF_Default);
}

FVector FS47FarmNight::EntryLampRoad(){return FVector(15,-1,190);}
FVector FS47FarmNight::TrafoLampWorld(){return FVector(7990,-1,512);}
FVector FS47FarmNight::SignWorld(){return Substation(0,-7.28,3.25);}
FVector FS47FarmNight::SignLampWorld(){return Substation(0,-8.5,4.7);}

bool FS47FarmNight::Build()
{
 if(bBuilt)return true;
 if(!M||!IsValid(M->Web))return false;
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));if(!Cube||!Base)return false;
 auto Part=[&](FLamp& L,const FString& Name,const FVector& Offset,const FVector& Scale,const FLinearColor& Color)
 {
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web);Mat->SetVectorParameterValue(TEXT("Color"),Color);Mat->SetScalarParameterValue(TEXT("Roughness"),.6);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
  auto* C=NewObject<UStaticMeshComponent>(M->Web,*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(Cube);C->SetMaterial(0,Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetWorldScale3D(Scale);C->RegisterComponent();
  L.Parts.Add(C);L.Offsets.Add(Offset);return Mat;
 };
 auto Beam=[&](FLamp& L,const FString& Name,float Cone,float Reach)
 {
  auto* S=NewObject<USpotLightComponent>(M->Web,*Name);S->SetupAttachment(M->Web->GetRootComponent());S->SetMobility(EComponentMobility::Movable);
  S->SetIntensityUnits(ELightUnits::Candelas);S->SetIntensity(0);S->SetInnerConeAngle(Cone*.6f);S->SetOuterConeAngle(Cone);S->SetAttenuationRadius(Reach*100);S->SetCastShadows(false);S->SetVisibility(false);
  // STREETLAMPS-20261108: the road lamps are high-pressure sodium like every other street lamp (they were white); the sign's gooseneck stays an ordinary bulb
  if(!Name.Contains(TEXT("SignLamp")))S->SetLightColor(S47StreetLamps::Sodium());
  S->RegisterComponent();
  L.Light=S;
 };
 const FLinearColor Steel(.09,.09,.085);
 // The roadside poles are one instanced model. New lamps use the pole standing at the turn-off, and its height.
 UStaticMesh* PoleMesh=nullptr;FVector PoleScale=FVector::OneVector;double PoleTop=7.6;
 for(TObjectIterator<UInstancedStaticMeshComponent> It;It;++It)
 {
  auto* C=*It;if(C->GetWorld()!=M->Web->GetWorld()||!C->GetStaticMesh()||!C->GetStaticMesh()->GetName().Contains(TEXT("telephone_poles_Small_Pole")))continue;
  FTransform T;if(C->GetInstanceCount()>0&&C->GetInstanceTransform(0,T,true))
  {
   PoleMesh=C->GetStaticMesh();PoleScale=T.GetScale3D();
   const FBox Box=PoleMesh->GetBoundingBox();PoleTop=FMath::Clamp(Box.Max.Z*PoleScale.Z/100.,5.,12.)-.8;
   break;
  }
 }
 // POLE-FIX-20261124 (s47.look.PoleFix as the roadside line was built with it): both lamps hang on poles of the line, which stand on the
 // land as it is and are seated again when it changes. The arm goes ArmOverGround over the pole's foot, under the crossarm and over the
 // neutral; the trafo pole is the line's own (tapped off the highway), not a lone copy at a height set by hand.
 const S47HighwayPower::FStatus Line=S47HighwayPower::Status(M->Web);
 const bool bPoleFix=Line.bPoleFix;
 if(bPoleFix){PoleTop=S47HighwayPower::ArmOverGround;PoleScale=FVector::OneVector;}
 auto PoleFoot=[&](double X,double Z,FVector& Foot)
 {
  if(S47HighwayPower::PoleFootNear(M->Web,X,Z,1.,Foot))return true;
  Foot=FVector(X,S47RoadTerrain::SurfaceY(X,Z),Z);return false;
 };
 UE_LOG(LogTemp,Display,TEXT("S47: farm lamps use pole mesh %s, head at %.1f m%s"),*GetNameSafe(PoleMesh),PoleTop,bPoleFix?TEXT(" over the line pole's foot (pole fix)"):TEXT(""));
 // M6 part 2: on a wooden pole the lamp is the street lamps' own wood-pole arm (bolted to the pole's side) and cobra head, as the
 // highway's and Caliche's are (S47StreetLamps, unreal/ArtSource/StreetLamps). Without the models, the old boxes.
 UStaticMesh* WoodArm=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Signal47/Art/StreetLamps/SM_StreetLamp_WoodArm.SM_StreetLamp_WoodArm"));
 UStaticMesh* CobraHead=WoodArm?LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Signal47/Art/StreetLamps/SM_StreetLamp_Head.SM_StreetLamp_Head")):nullptr;
 auto MeshPart=[&](FLamp& L,const FString& Name,UStaticMesh* Mesh,const FVector& At,const FQuat& Q)
 {
  auto* C=NewObject<UStaticMeshComponent>(M->Web,*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(true);C->RegisterComponent();
  S47StreetLamps::MatchLodSlots(C); // STREETLAMP-GLOW: the LOD1/2 slots held WorldGridMaterial (grey from a few metres on)
  double Mx[16];S47Three::Compose(At,Q,FVector::OneVector,Mx);C->SetWorldTransform(S47Three::MatToUE(Mx));
  L.Parts.Add(C);L.Offsets.Add(At);return C;
 };
 auto WoodLampOn=[&](FLamp& L,const FString& Tag,const FVector& Foot,const FVector& Out,float Candela)
 {
  // Out: level, the way the arm reaches. The arm's pivot is the contact point on the pole's side (the pole taken as 13 cm in radius,
  // as the model is made for), the head on the arm's end (1.2 m), the light 8 mm under the bowl (model_contract.json).
  const FQuat Q(FVector(0,1,0),FMath::Atan2(-Out.Z,Out.X));
  const FVector Pivot=Foot+FVector(0,PoleTop,0)+Out*.13,Head=Pivot+Out*1.2;
  MeshPart(L,TEXT("S47")+Tag+TEXT("WoodArm"),WoodArm,Pivot,Q);
  UStaticMeshComponent* H=MeshPart(L,TEXT("S47")+Tag+TEXT("Cobra"),CobraHead,Head,Q);
  // STREETLAMP-GLOW: the lens on every LOD (it was on LOD0's slot alone, so from a few metres on the head was dark) and a halo
  L.Glow=S47StreetLamps::Dress(M->Web,H);
  // the light in the head, 3 cm under the bowl, as the highway's (S47ExteriorLighting)
  L.At=Head+Q.RotateVector(S47StreetLamps::SpotLocal());L.Aim=FVector(Head.X,Foot.Y,Head.Z)+Out*3;L.Candela=Candela;
  Beam(L,TEXT("S47")+Tag+TEXT("Light"),66,36);
  UE_LOG(LogTemp,Display,TEXT("S47: %s: wood arm and cobra head at %s, reaching %s"),*Tag,*Head.ToString(),*Out.ToString());
 };
 auto LampOn=[&](FLamp& L,const FString& Tag,const FVector& Foot,const FVector& Toward,float Candela)
 {
  if(WoodArm&&CobraHead)
  {
   FVector Out=Toward-Foot;Out.Y=0;
   // (the turn-off's pole stands on the ranch road's line: then the arm reaches over the highway's side of it)
   if(!Out.Normalize(.25))Out=FVector(-1,0,0);
   WoodLampOn(L,Tag,Foot,Out,Candela);return;
  }
  // An arm from the pole's top toward the road, its sodium head at the end.
  const FVector Dir=(Toward-Foot).GetSafeNormal2D();const FVector Top=Foot+FVector(0,PoleTop,0);
  const FVector ArmAt=Top+FVector(Dir.X,0,Dir.Z)*1.2,HeadAt=Top+FVector(Dir.X,-.1,Dir.Z)*2.4;
  const bool bAlongX=FMath::Abs(Dir.X)>FMath::Abs(Dir.Z);
  Part(L,TEXT("S47")+Tag+TEXT("Arm"),ArmAt,bAlongX?Size(2.5,.09,.09):Size(.09,.09,2.5),Steel);
  L.Head=Part(L,TEXT("S47")+Tag+TEXT("Head"),HeadAt,bAlongX?Size(.72,.13,.34):Size(.34,.13,.72),Steel);
  L.At=HeadAt+FVector(0,-.1,0);L.Aim=FVector(Toward.X,Foot.Y+.5,Toward.Z);L.Candela=Candela;
  Beam(L,TEXT("S47")+Tag+TEXT("Light"),66,36);
 };
 { // On the pole already standing by the farm's turn-off, reaching over the entrance.
  FLamp L;L.bRoadLocal=true;
  FVector Foot=EntryLampRoad();
  if(bPoleFix){PoleFoot(Foot.X,Foot.Z,Foot);L.bOnPole=true;L.PoleFoot=Foot;}
  LampOn(L,TEXT("FarmLamp"),Foot,FVector(15,0,S47RoadTerrain::RanchZ(15)),1100);Lamps.Add(L);
 }
 { // Where the service track to the substation leaves the highway: no pole stands on that side, so one of the same kind does.
  FLamp L;
  // STREETLAMPS-20261108: its foot on the ground measured under it (it was set at y -1 by hand): the first thing straight down.
  FVector Foot=TrafoLampWorld();
  if(bPoleFix)
  {
   FVector Road;const bool bLine=PoleFoot(Foot.X-8000,Foot.Z,Road);
   UE_LOG(LogTemp,Display,TEXT("S47: the trafo lamp's pole (pole fix): %s, its foot on y %.3f (it stood at %.3f by hand: %+.0f cm)"),bLine?TEXT("the roadside line's, wired"):TEXT("its own, on the terrain"),Road.Y,Foot.Y,(Foot.Y-Road.Y)*100);
   Foot=Road+FVector(8000,0,0);L.bOnPole=true;L.PoleFoot=Road;
  }
  else
  {
   FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TrafoLampFoot),true);
   if(UWorld* World=M->Web->GetWorld())
   {
    // TRAFO-POLE-20261122 (D1): the first thing straight down was N1823, the old Roswell road's land, a metre off the drawn ground and not shown
    // in road or diner (AS47Web::OutOfArea, SCEN-K-FIX3-20261122): the foot sat on a surface nobody sees. A part of an area not shown now is
    // looked past, up to eight of them, behind s47.farm.TrafoPoleShownGround.
    const bool bShown=CvTrafoPoleShownGround.GetValueOnGameThread()!=0;
    bool bHit=false;
    for(int32 Try=0;Try<8&&!bHit;++Try)
    {
     if(!World->LineTraceSingleByChannel(Hit,S47Three::ToUE(Foot.X,Foot.Y+12,Foot.Z),S47Three::ToUE(Foot.X,Foot.Y-12,Foot.Z),ECC_Visibility,Q))break;
     if(bShown&&Hit.GetComponent()&&M->Web->OutOfArea(Hit.GetComponent())){Q.AddIgnoredComponent(Hit.GetComponent());continue;}
     bHit=true;
    }
    if(bHit)
    {
     const double Y=S47Three::ToThree(Hit.ImpactPoint).Y;
     UE_LOG(LogTemp,Display,TEXT("S47: the trafo lamp's pole stands on %s at y %.3f (was %.3f by hand)"),*GetNameSafe(Hit.GetComponent()),Y,Foot.Y);
     Foot.Y=Y-.05; // set a little into it, as a pole is
    }
   }
  }
  // Tom 9 November: from the highway this lamp stayed dark until one was at the turn-off. It was drawn and lit in the road's area
  // alone, and the drive south from SARO is in SARO's terms up to z 800 there (the turn-off is SARO's z 812): only once the area
  // changed at the turn-off did it come on. Now it is road-local, as the farm's lamp is: drawn in SARO's terms too.
  L.bRoadLocal=true;
  const FVector FootRoad=Foot-FVector(8000,0,0);
  LampOn(L,TEXT("TrafoLamp"),FootRoad,FVector(-3,0,520),1100);
  // Critic round 4: one walked and drove through this pole. A 40 cm square for the walk, a circle for the truck; in SARO's terms too
  // now that it stands there as well (STREETLAMP-GLOW).
  for(const TCHAR* Where:{TEXT("road"),TEXT("saro")})
  {
   const FVector P=S47FarmWorld::RoadToArea(Where,FootRoad);
   TArray<FS47Rect>& Walk=M->Web->CollidersMutable(Where);
   if(!Walk.ContainsByPredicate([](const FS47Rect& R){return R.Id==TEXT("farmNight:trafoLampPole");}))
   {FS47Rect R;R.MinX=P.X-.2;R.MaxX=P.X+.2;R.MinZ=P.Z-.2;R.MaxZ=P.Z+.2;R.Id=TEXT("farmNight:trafoLampPole");Walk.Add(R);}
   if(M->World)if(IS47DriveArea* Leg=M->World->LegArea(Where))
    if(!Leg->Obstacles.ContainsByPredicate([&](const FS47Obstacle& O){return O.bCircle&&FMath::Abs(O.X-P.X)<.01&&FMath::Abs(O.Z-P.Z)<.01;}))Leg->Obstacles.Add(FS47Obstacle::Circle(P.X,P.Z,.3));
  }
  if(PoleMesh&&!(bPoleFix&&Line.bTrafoPole))
  {
   auto* C=NewObject<UStaticMeshComponent>(M->Web,TEXT("S47TrafoLampPole"));C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(PoleMesh);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetWorldScale3D(PoleScale);C->RegisterComponent();
   // (pole fix without the line's own: seated as the line's are, 1.5 m in the ground, its crossarm across the way to the highway)
   if(bPoleFix){C->SetWorldRotation(FRotator(0,90,0));C->SetWorldScale3D(FVector(1,1,S47HighwayPower::Stretch()));}
   L.Parts.Add(C);L.Offsets.Add(bPoleFix?FootRoad-FVector(0,S47HighwayPower::Bury,0):FootRoad);
  }
  Lamps.Add(L);
 }
 { // A gooseneck lamp over the substation's identity panel, so the name reads from the road.
  FLamp L;L.At=SignLampWorld();L.Aim=SignWorld();L.Candela=38;
  Part(L,TEXT("S47SignLampArm"),Substation(0,-7.85,4.45),Size(.05,.05,1.3),Steel);
  L.Head=Part(L,TEXT("S47SignLampHead"),Substation(0,-8.5,4.45),Size(.42,.09,.26),Steel);
  { // Critic round 4: the gooseneck and its head hung in the air over the sign with no post. A 6 cm steel post now stands from the
   // measured ground up to the arm's back end, just behind the panel, as such a sign lamp is mounted.
   const FVector Back=Substation(0,-7.2,4.45);double Ground=Back.Y-4.5;
   FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SignLampPost),true);
   if(UWorld* World=M->Web->GetWorld();World&&World->LineTraceSingleByChannel(Hit,S47Three::ToUE(Back.X,Back.Y-.3,Back.Z),S47Three::ToUE(Back.X,Back.Y-8,Back.Z),ECC_Visibility,Q))Ground=S47Three::ToThree(Hit.ImpactPoint).Y;
   const double Height=Back.Y+.05-Ground;
   Part(L,TEXT("S47SignLampPost"),FVector(Back.X,Ground+Height/2,Back.Z),Size(.06,Height,.06),Steel);
   UE_LOG(LogTemp,Display,TEXT("S47: the sign lamp's post stands on %s at y %.3f, %.2f m up to its arm"),*GetNameSafe(Hit.GetComponent()),Ground,Height);
  }
  Beam(L,TEXT("S47SignLampLight"),58,12);Lamps.Add(L);
 }
 bBuilt=true;return true;
}

void FS47FarmNight::Place(const FString& Area)
{
 const bool bRoadSide=Area==TEXT("road")||Area==TEXT("diner");
 for(FLamp& L:Lamps)
 {
  const bool bShown=L.bRoadLocal?(bRoadSide||Area==TEXT("saro")):bRoadSide;
  auto To=[&](const FVector& P){return L.bRoadLocal?S47FarmWorld::RoadToArea(Area,P):P;};
  for(int32 I=0;I<L.Parts.Num();++I)if(auto* C=L.Parts[I].Get())
  {
   if(bShown)C->SetWorldLocation(S47Three::ToUE(To(L.Offsets[I])));
   C->SetVisibility(bShown);C->SetHiddenInGame(!bShown);
  }
  if(auto* S=L.Light.Get())if(bShown)S->SetWorldLocationAndRotation(S47Three::ToUE(To(L.At)),S47Three::DirToUE(L.Aim-L.At).Rotation());
 }
}

void FS47FarmNight::SetOn(bool bNow,const FString& Area)
{
 bOn=bNow;const bool bRoadSide=Area==TEXT("road")||Area==TEXT("diner");
 for(FLamp& L:Lamps)
 {
  const bool bShown=L.bRoadLocal?(bRoadSide||Area==TEXT("saro")):bRoadSide;
  if(auto* S=L.Light.Get()){S->SetIntensity(bNow&&bShown?L.Candela:0);S->SetVisibility(bNow&&bShown);}
  // a cobra head: its lens on every LOD and its halo, as bright as the highway's (S47ExteriorLighting: six times the feed)
  L.GlowOn=bNow&&bShown?S47StreetLamps::Sodium()*6.f:FLinearColor::Black;L.bPassDim=false; // FARM-PASS-LAMPS-20261204
  if(L.Glow)S47StreetLamps::Shine(L.Glow,L.GlowOn);
  if(auto* Mat=L.Head.Get())
  {
   Mat->SetVectorParameterValue(TEXT("Emissive"),bNow?FLinearColor(1,.68,.34)*40.f:FLinearColor::Black);Mat->SetScalarParameterValue(TEXT("EmissivePower"),bNow?1.f:0.f);
   // a cobra head's bowl (M_StreetLamp_Lens), as bright as the highway's (S47ExteriorLighting: six times the feed)
   Mat->SetVectorParameterValue(TEXT("EmissiveFactor"),bNow&&bShown?S47StreetLamps::Sodium()*6.f:FLinearColor::Black);
  }
 }
}

void FS47FarmNight::Stop()
{
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed);
 if(bWind&&bLive&&IsValid(M->Audio))M->Audio->Stop(LoopKey,.5f);bWind=false;WindGain.Reset();
 for(FLamp& L:Lamps)
 {
  for(const auto& C:L.Parts)if(C.IsValid()){C->SetVisibility(false);C->SetHiddenInGame(true);}
  if(auto* S=L.Light.Get()){S->SetIntensity(0);S->SetVisibility(false);}
  L.GlowOn=FLinearColor::Black;L.bPassDim=false; // FARM-PASS-LAMPS-20261204
  if(L.Glow)S47StreetLamps::Shine(L.Glow,FLinearColor::Black);
  if(bLive&&IsValid(M->Web))if(UStaticMeshComponent* H=L.Glow.Head.Get())FS47SaroHero::StreetHead(M->Web,H,L.Light.Get(),S47StreetLamps::Sodium(),0.f); // (LAMPS-ALL-20261201: out with the lamp)
 }
 LastArea.Empty();bOn=false;
 HazeNear(false);HazeGlow=0;
 // Back to the Story's air, when Freeform ends with the scene still up.
 if(!IsEngineExitRequested()&&!IsGarbageCollecting())for(const auto& H:Hazes)if(auto* F=H.Get())F->DestroyComponent();
 Hazes.Reset();
}

void FS47FarmNight::Step(double Dt)
{
 if(!M||!IsValid(M->Web)||!M->Freeform)return;
 if(Scene.Get()!=M->Web){Scene=M->Web;bBuilt=false;Lamps.Reset();LastArea.Empty();Hazes.Reset();}
 if(!Build())return;
 const FString Area=M->Web->Area();
 // POLE-FIX-20261124: a lamp goes up and down with its pole when the line is seated again on the land (Freeform's relief on or off).
 bool bMoved=false;
 for(FLamp& L:Lamps)if(L.bOnPole)
 {
  FVector Now;
  if(!S47HighwayPower::PoleFootNear(M->Web,L.PoleFoot.X,L.PoleFoot.Z,1.,Now))continue;
  const double Dy=Now.Y-L.PoleFoot.Y;if(FMath::Abs(Dy)<.005)continue;
  for(FVector& O:L.Offsets)O.Y+=Dy;
  L.At.Y+=Dy;L.Aim.Y+=Dy;L.PoleFoot=Now;bMoved=true;
 }
 if(bMoved&&!LastArea.IsEmpty())Place(LastArea);
 const double Hour=FMath::Fmod(M->Freeform->Clock(),86400.)/3600.;const bool bNight=Hour>=18.75||Hour<6.25;
 const bool bAreaChanged=Area!=LastArea;
 if(bAreaChanged){Place(Area);LastArea=Area;}
 if(bAreaChanged||bNight!=bOn)SetOn(bNight,Area);
 // FARM-PASS-LAMPS-20261204 (s47.near.LampsCrickets): a passing craft's curve (S47PassCurve::FarmLampFactor, exactly 1 with the switch 0) on
 // each lit lamp's light, lens, halo and head together, written here only (this module owns these lights); given back when it is over
 for(FLamp& L:Lamps)
 {
  USpotLightComponent* S=L.Light.Get();
  const bool bLit=S&&S->IsVisible()&&S->Intensity>0.f&&L.Candela>0.f;
  const float F=bLit?S47PassCurve::FarmLampFactor(S->GetComponentLocation()):1.f;
  if(F<1.f||L.bPassDim)
  {
   if(S&&bLit){const float Want=L.Candela*F;if(S->Intensity!=Want)S->SetIntensity(Want);}
   if(L.Glow)S47StreetLamps::Shine(L.Glow,L.GlowOn*F);
   // the box head (no cobra model) and the sign lamp's head: their own emissive (SetOn's), scaled too and given back at F 1; the
   // cobra head's lens is Glow's (above) and its bowl StreetHead's (below)
   if(UMaterialInstanceDynamic* Mat=L.Head.Get();Mat&&bLit)
   {
    Mat->SetScalarParameterValue(TEXT("EmissivePower"),F);
    Mat->SetVectorParameterValue(TEXT("EmissiveFactor"),L.GlowOn*F);
   }
   L.bPassDim=F<1.f;
  }
  // STREETLAMP-GLOW: the halo keeps its width and brightness for the eye's distance (the lens's value is not set again)
  else if(L.Glow)S47StreetLamps::Shine(L.Glow,L.Glow.Emissive);
  // LAMPS-ALL-20261201 (Tom 1 Dec: «la ALLE gatelys gi samme look som ved SARO»): the road lamps' cobra heads the yard heads' bowl and cone of glows (s47.look.LampsAll; 0 as before)
  if(UStaticMeshComponent* H=L.Glow.Head.Get())FS47SaroHero::StreetHead(M->Web,H,S,S47StreetLamps::Sodium(),S&&S->IsVisible()&&S->Intensity>0.f?F:0.f);
 }
 BuildHaze();
 StepHaze(Dt,bNight);
 // A menu or a panel holds them: nothing starts in a paused sound context, to all come at once on the way out.
 if(M->bPausedByMenu||M->ModalOpen())return;
 StepCattle(Dt,Area);
 StepSound(Dt,bNight,Area);
}

// COW-MOO-20261116 (Tom, d76): with the recordings gone from the build a made voice (a sawtooth through two resonators) stood
// in, an electronic «WOOOW», and its panner (ref 9, rolloff .55) left a sixth of it at 100 m and a twelfth at 220. Now there is
// no made cow: no file, no sound. The fall is the panner's inverse one (ref MooRef, rolloff 1) with a fade to nothing at MooReach.
double FS47FarmNight::MooGain(double Dist)
{
 const double Fade=FMath::Square(FMath::Clamp(1.-Dist/MooReach,0.,1.));
 return FS47PannerNode::DistanceGain(ES47DistanceModel::Inverse,Dist,MooRef,1e4,1.)*Fade;
}

TSharedPtr<FS47AudioBuffer> FS47FarmNight::MooClip(const FString& File)
{
 TArray<uint8> Bytes;
 if(!FPaths::FileExists(File)||!FFileHelper::LoadFileToArray(Bytes,*File,FILEREAD_Silent))return nullptr;
 return S47Wa::DecodeWav(Bytes);
}

namespace
{
 bool PlayMoo(US47Audio* A,const FVector& At,const FVector& Eye,bool bAfraid)
 {
  if(!A||!A->bReady||!A->Ctx||!A->SfxBus)return false;
  const double Fade=FMath::Square(FMath::Clamp(1.-FVector::Dist(At,Eye)/FS47FarmNight::MooReach,0.,1.));
  if(Fade<=0)return false;
  // Real cows (BigSoundBank, CC0, see FREE_ASSET_CATALOG); each file is looked for once.
  static TSharedPtr<FS47AudioBuffer> Real[3];static bool bTried[3]={};
  const int32 K=FMath::RandRange(0,2);
  if(!bTried[K])
  {
   bTried[K]=true;
   Real[K]=FS47FarmNight::MooClip(FPaths::ProjectContentDir()/FString::Printf(TEXT("Audio/Raw/sound_design/cow_moo_%d.wav"),K));
   if(!Real[K])UE_LOG(LogTemp,Warning,TEXT("S47: no cow_moo_%d.wav in this build: that cow stays silent"),K);
  }
  if(!Real[K])return false;
  FS47AudioContext::FBatch Batch(*A->Ctx);
  auto Src=A->Ctx->CreateBufferSource();Src->Buffer=Real[K];Src->PlaybackRate.SetValue(bAfraid?FMath::FRandRange(1.25f,1.55f):FMath::FRandRange(.92f,1.08f));
  // Low: a calm cow well under the yard's other noises; the fade rides here, the panner does the rest of MooGain.
  auto Gain=A->Ctx->CreateGain();Gain->Gain.SetValue((bAfraid?.6:.38)*Fade);
  auto Pan=A->Ctx->CreatePanner();Pan->RefDistance=FS47FarmNight::MooRef;Pan->RolloffFactor=1.;Pan->MaxDistance=1e4;Pan->SetPosition(At.X,At.Y,At.Z);
  Src->Connect(Gain);Gain->Connect(Pan);Pan->Connect(A->OutdoorBus.IsValid()?A->OutdoorBus:A->SfxBus);Src->Start(A->Ctx->CurrentTime()); // (INDOOR-QUIET-20261120: the outdoor bus)
  return true;
 }
}

bool FS47FarmNight::MooAt(US47Audio* A,const FVector& At,const FVector& Eye,bool bAfraid){return PlayMoo(A,At,Eye,bAfraid);}

// HIVE-NEXT-20261203 (s47.herd.Face): the Hive's lure place tonight (three-space of Area) while its act is due within LureFaceS: a lure
// first, else a planned act with a place out on the land. False: none ahead.
bool FS47FarmNight::HiveLureAhead(const FString& Area,FVector& Out) const
{
 if(!M||!M->Freeform)return false;
 constexpr double LureFaceS=900.;
 const double Now=M->Freeform->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Now);
 for(int32 Pass=0;Pass<2;++Pass)for(const FS47HiveEmission& E:S47Hive::TonightEmissions())
 {
  if(E.Night!=Night||!E.bBearing||E.bAtSaro||E.bNoPlace||(Pass==0)!=E.bLure||(!E.bLure&&E.ActId.IsNone()))continue;
  if(!FMath::IsFinite(E.ActClock)||Now<E.ActClock-LureFaceS||Now>=E.ActClock)continue;
  const FVector2D P=S47Crosstalk::PointAt(E.BearingDeg,FMath::Clamp(E.DistanceM,S47Crosstalk::LeakMinM,S47Crosstalk::LeakMaxM));
  Out=S47OpenLand::FromRoad(Area,P.X,P.Y);
  return true;
 }
 return false;
}

void FS47FarmNight::StepCattle(double Dt,const FString& Area)
{
 if(!M->TownLayer||M->TownLayer->Herds.IsEmpty()||!M->Player||!M->Freeform)return;
 FS47Herd* H=M->TownLayer->Herds[0].Get();if(!H)return;
 // They know before the player does: a visit at the farm, a taking, or the lights over it.
 FVector Threat=FVector::ZeroVector;double Level=0;
 const auto& Site=M->Freeform->FarmSite;
 if(Site&&Site->VisitWantsGround()&&Site->PlaceId()==TEXT("farm")){Threat=Site->Centre();Level=1;}
 if(M->Freeform->Taken&&M->Freeform->Taken->Busy()&&Area==TEXT("saro")&&FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(FarmX,FarmZ))<170)
 {Threat=FVector(M->Player->Pos.X,0,M->Player->Pos.Z);Level=1;}
 // Lights over the farm, whichever of the two draws put them there (S47EventPlaces): not lights over somewhere else.
 if(M->Freeform->Director&&Area==TEXT("saro")&&(M->Freeform->Director->ActiveEvent()==TEXT("farm_lights")||M->Freeform->Director->ActiveEvent()==TEXT("town_lights")))
 {
  const FVector Over=M->Freeform->Director->EventAnchor();
  if(FVector2D::Distance(FVector2D(Over.X,Over.Z),FVector2D(FarmX,FarmZ))<FarmReach+120){Threat=Over;Level=FMath::Max(Level,.7);}
 }
 if(!TestAlarmAt.IsZero()){Threat=TestAlarmAt;Level=1;}
 // ANIMALS-20261108: anything else near them (a figure, a light, a craft, FS47Omen): some way off they walk off together, all one
 // way; close by they run. Only on the herd's own ground.
 if(M->Animals&&Area==TEXT("saro")){FVector Felt;const double Fear=M->Animals->HerdFear(H->Middle(),Felt);if(Fear>Level){Level=Fear;Threat=Felt;}}
 H->SetAlarm(Level,Threat);
 // A site armed for the night with no visit under way: one cow stands quite still and faces the marks. Morning clears the site.
 bool bStare=Level<=0&&Site&&Site->Armed()&&Site->PlaceId()==TEXT("farm")&&!Site->VisitWantsGround();
 if(bStare&&StareCow<0)
 {
  double Best=1e18;
  for(int32 I=0;I<H->Count();++I){FVector P;if(I!=S47Herd::MISSING&&H->CowAt(I,P)){const double D=FVector::DistSquared(P,Site->Centre());if(D<Best){Best=D;StareCow=I;}}}
  bStare=StareCow>=0;
 }
 // HIVE-NEXT-20261203 (s47.herd.Face; TOTAL-PAKKE.md 7.2, 7.4): all of them with their backs to a cryptid's quiet near them, or all facing the
 // Hive's lure place in the last minutes before its act (only on the herd's own ground; fright first)
 {
  FVector CqAt=FVector::ZeroVector,LureAt=FVector::ZeroVector;
  const bool bOnGround=Area==TEXT("saro");
  const bool bCq=bOnGround&&S47Cryptid::QuietAt(H->Middle())>=S47Cryptid::QuietFrom&&S47Cryptid::Nearest(H->Middle(),CqAt);
  const bool bLure=bOnGround&&!bCq&&HiveLureAhead(Area,LureAt);
  const int32 FaceMode=FS47Herd::FaceFor(FS47Herd::FaceOn(),Level,bCq,bLure);
  if(FaceMode!=0)bStare=false;
  H->SetFace(FaceMode,FaceMode<0?CqAt:LureAt);
 }
 H->SetStare(bStare?StareCow:-1,bStare?Site->Centre():FVector::ZeroVector);
 if(!bStare)StareCow=-1;
 if(Area!=TEXT("saro"))return;
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+1.6,M->Player->Pos.Z);
 FVector Near;int32 Cow=FMath::RandRange(0,H->Count()-1);
 if(!H->CowAt(Cow,Near)||FVector::Dist(Eye,Near)>MooReach)return;
 const bool bAfraid=Level>.3;
 if(bAfraid&&MooIn>3.4)MooIn=.4; // fear does not wait its turn
 MooIn-=Dt;if(MooIn>0)return;
 // COW-MOO-20261116: calm, seldom (half a minute to over a minute); a frightened herd as before.
 MooIn=bAfraid?FMath::FRandRange(1.1f,3.4f):FMath::FRandRange(30.f,75.f);
 // (a call counts whether or not this build has the recordings: the cattle's own behaviour, MenuPointerTest stage 164)
 PlayMoo(M->Audio,Near,Eye,bAfraid);++Moos;
}

// T16-13, second round: a little more (Tom 9 Nov), half as much again of both.
static TAutoConsoleVariable<float> CvHazeGlow(TEXT("s47.haze.Glow"),.045f,TEXT("SARO's rooms at night: the air's own glow, seen from outside. 0: none."));
static TAutoConsoleVariable<float> CvHazeExtra(TEXT("s47.haze.Extra"),.18f,TEXT("SARO's rooms at night: extinction per metre on top of the day's."));
static TAutoConsoleVariable<float> CvHazeStart(TEXT("s47.haze.Start"),150.f,TEXT("r.LocalFogVolume.GlobalStartDistance in cm for someone out in the yard at night."));
static TAutoConsoleVariable<float> CvHazeIndoors(TEXT("s47.haze.Indoors"),.2f,TEXT("SARO's rooms at night: how much of the glow is left for someone inside."));
// T16-13, third round (23 Nov): seen from the yard, the lit rooms' air stands out a little more behind the glass, and only there.
static TAutoConsoleVariable<float> CvSaroHaze(TEXT("s47.look.SaroHaze"),1.f,TEXT("T16-13: SARO's rooms' night haze, seen from outside: its glow and density raised by this (1: the glow 1.7 times, the extra density 1.4 times), each room only while its own lamps are lit (the East Wing's by its tubes, no longer lit for having no switch of SARO's), full from the yard and round the buildings, fading out by s47.look.SaroHaze.Reach and none in other areas; while the massive light is in at the windows the rooms' glow gives way to it. 0: as before (d181)."));
static TAutoConsoleVariable<float> CvSaroHazeReach(TEXT("s47.look.SaroHaze.Reach"),110.f,TEXT("T16-13: metres from a room at which its glow is gone (full to two fifths of it). Its volume is put away past twice this."));

void FS47FarmNight::BuildHaze()
{
 if(!Hazes.IsEmpty()||!M||!M->Web)return;
 // The same faint air as the garage: lamplight and sun get a shape in it. One volume per room.
 struct FRoom{const TCHAR* Name;double X0,X1,Z0,Z1;double Y;};
 const FVector O(-24,0,300);const FVector A=S47FarmHouse::Point(0,0)+O,B=S47FarmHouse::Point(12,9)+O;
 const FRoom Rooms[]={{TEXT("Control"),-5.75,5.75,-4.22,4.22,1.6},{TEXT("Corridor"),-5.8,1.8,5.,6.3,1.6},{TEXT("Records"),-5.8,-1.2,7.,10.2,1.6},
  {TEXT("Lab"),12.8,19.,-5.8,.8,1.6},{TEXT("OldHouse"),FMath::Min(A.X,B.X),FMath::Max(A.X,B.X),FMath::Min(A.Z,B.Z),FMath::Max(A.Z,B.Z),A.Y+1.4}};
 for(const FRoom& R:Rooms)
 {
  auto* F=NewObject<ULocalFogVolumeComponent>(M->Web.Get(),*FString::Printf(TEXT("S47Haze_%s"),R.Name));
  F->SetupAttachment(M->Web->GetRootComponent());F->RegisterComponent();
  F->SetWorldLocation(S47Three::ToUE(FVector((R.X0+R.X1)*.5,R.Y,(R.Z0+R.Z1)*.5)));
  F->SetWorldScale3D(FVector((R.X1-R.X0)*.12,(R.Z1-R.Z0)*.12,.42));
  F->SetRadialFogExtinction(.35f);F->SetHeightFogExtinction(.15f);F->SetHeightFogFalloff(400.f);
  F->SetFogAlbedo(FLinearColor(.85f,.8f,.7f));F->SetFogPhaseG(.55f);
  Hazes.Add(F);
 }
}

void FS47FarmNight::HazeNear(bool bNear)
{
 if(S47Atmos::StartOwnerOn())
 {
  if(bNear)S47Atmos::ClaimStart(TEXT("farm yard"),CvHazeStart.GetValueOnGameThread(),this);
  else S47Atmos::ReleaseStart(TEXT("farm yard"),this);
  return;
 }
 if(bNear==bHazeNear)return;
 bHazeNear=bNear;
 static IConsoleVariable* HazeStartCv=nullptr; if(!HazeStartCv)HazeStartCv=IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance")); // PLAY-1127-D
 if(IConsoleVariable* V=HazeStartCv)V->Set(bNear?CvHazeStart.GetValueOnGameThread():1000.f,ECVF_SetByGameOverride);
}

void FS47FarmNight::StepHaze(double Dt,bool bNight)
{
 // Tom, T16-13: a little more haze in SARO seen from outside at night, so the light indoors stands in the air. The lamps
 // there do not scatter into the volumetric fog (S47FixtureLighting: their flicker would leave a ghost in it, and each would be
 // a shadowed pass), so the rooms' volumes carry a faint glow of their own, only while there is power, at night, and most of it
 // for someone outside: from inside it would be a veil over the room. It is inside the walls, so the night outside is no lighter.
 HazeIn-=Dt;
 if(HazeIn>0||!M->Freeform||!M->Web)return;
 HazeIn=.25;
 const FS47Taken* Tk=M->Freeform->Taken.Get();
 const bool bHere=bNight&&!(Tk&&Tk->Busy())&&M->Freeform->HasPowerForReactiveLight()&&!(M->SaroNight&&M->SaroNight->Power&&M->SaroNight->Power->Out());
 const float Look=FMath::Clamp(CvSaroHaze.GetValueOnGameThread(),0.f,4.f);
 // (T16-13, s47.look.SaroHaze: while the massive light is in at the windows, the air is lit by it alone; the glow would veil its shafts)
 const double Want=!bHere||(Look>0.f&&FS47OutsideLight::AnyShown())?0.:Tk&&Tk->Indoors()?CvHazeIndoors.GetValueOnGameThread():1.;
 HazeGlow=FMath::FInterpConstantTo(HazeGlow,Want,.25,.6);
 // Each time round, for new volumes and for a switch thrown; the setters do nothing when nothing changes.
 // The engine holds local fog 10 m off the eye: from the yard the room behind the glass would have no air in it. Only for
 // someone outside, where none of it is round them; indoors a room's extinction would be a black fog over its own lamps.
 const bool bOutsideLight=FS47OutsideLight::AnyShown();
 if(!bOutsideLight||S47Atmos::StartOwnerOn())HazeNear(!bOutsideLight&&bNight&&Tk&&!Tk->Busy()&&!Tk->Indoors());
 const FLinearColor Colour=FLinearColor(1.f,.9f,.72f)*float(HazeGlow*CvHazeGlow.GetValueOnGameThread());
 const float Thicker=float(HazeGlow*CvHazeExtra.GetValueOnGameThread());
 // T16-13 (s47.look.SaroHaze): the eye, for each room's reach; SARO's area only (in another the volumes stand at SARO's numbers in its frame).
 FVector EyeUE=FVector::ZeroVector;bool bEye=false;
 if(Look>0.f)if(UWorld* World=M->Web->GetWorld())if(APlayerController* PC=World->GetFirstPlayerController())if(PC->PlayerCameraManager){EyeUE=PC->PlayerCameraManager->GetCameraLocation();bEye=true;}
 const bool bSaro=M->Web->Area()==TEXT("saro");
 const double Reach=FMath::Max(10.,double(CvSaroHazeReach.GetValueOnGameThread()));
 const float GlowBoost=Look>0.f?1.f+.7f*Look:1.f,ThickBoost=Look>0.f?1.f+.4f*Look:1.f;
 TInlineComponentArray<ULocalFogVolumeComponent*> Fogs(M->Web.Get());
 for(ULocalFogVolumeComponent* F:Fogs)
 {
  const FString Name=F->GetName();
  const bool bWing=Name.StartsWith(TEXT("EastWingHaze_"));
  const bool bOurs=bWing||(Name.StartsWith(TEXT("S47Haze_"))&&!Name.EndsWith(TEXT("OldHouse")));
  if(!bOurs)continue;
  // A room with its switch off has nothing to glow with.
  const TCHAR* Switch=Name.EndsWith(TEXT("_Control"))?TEXT("control"):Name.EndsWith(TEXT("_Corridor"))?TEXT("corridor"):Name.EndsWith(TEXT("_Records"))?TEXT("records"):nullptr;
  const bool bLit=!Switch||!M->RoomLights||M->RoomLights->RoomEnabled(Switch);
  float Lit=bLit?1.f:0.f,Near=1.f;
  if(Look>0.f)
  {
   // The wing's four rooms by their own tubes, lit while they are (before, lit for having no switch of SARO's). On or off, as SARO's
   // switches are: sampled four times a second, a tube's flicker would only make the air stutter.
   if(bWing&&M->EastWing)
   {
    const int32 Room=Name.EndsWith(TEXT("_Lab"))?0:Name.EndsWith(TEXT("_Store"))?1:Name.EndsWith(TEXT("_Cal"))?2:Name.EndsWith(TEXT("_Garage"))?3:-1;
    const float K=Room>=0?M->EastWing->RoomLight(Room):-1.f;
    if(K>=0.f)Lit=K>.2f?1.f:0.f;
   }
   const double Dist=bEye?FVector::Dist(EyeUE,F->GetComponentLocation())/100.:0.;
   Near=bSaro?float(1.-FMath::SmoothStep(Reach*.4,Reach,Dist)):0.f;
   // Ours put away where nobody sees them: another area, or past twice the reach (the wing's own are the wing's to show).
   if(!bWing){const bool bShow=bSaro&&Dist<Reach*2.;if(F->IsVisible()!=bShow)F->SetVisibility(bShow);}
  }
  else if(!bWing&&!F->IsVisible())F->SetVisibility(true);
  // (FOG6: no glow in the lab's pocket while the lab is lit for its beam: the glow veils the dark that the beam stands against)
  F->SetFogEmissive(Lit>0.f?(Name==TEXT("EastWingHaze_Lab")?Colour*(1.f-FS47EastWing::LabMood()):Colour)*(Lit*Near*GlowBoost):FLinearColor::Black);
  // (FOG5: the lab's pocket keeps the density the East Wing's own switches ask for, while they do: S47EastWing.cpp)
  if(!(Name==TEXT("EastWingHaze_Lab")&&FS47EastWing::OwnsLabFogDensity()))F->SetRadialFogExtinction(.35f+Thicker*Lit*(Look>0.f?ThickBoost*Near:1.f));
 }
}

void FS47FarmNight::StepSound(double Dt,bool bNight,const FString& Area)
{
 if(!M->Audio||!M->Player)return;
 const double Dist=Area==TEXT("saro")?FVector2D(M->Player->Pos.X-FarmX,M->Player->Pos.Z-FarmZ).Size():1e9;
 // Everything out here goes quiet before it starts. That is the warning.
 const bool bHush=(M->Freeform->FarmSite&&M->Freeform->FarmSite->VisitHushed())||(M->Freeform->Taken&&M->Freeform->Taken->Busy());
 const bool bAt=Dist<FarmReach&&!bHush;
 if(bAt!=bWind)
 {
  bWind=bAt;
  if(bAt){FS47Sound S;S.Gain=.34f;S.bLoop=true;S.Dest=TEXT("outdoor");const FS47Play H=M->Audio->LoopSfx(LoopKey,TEXT("wind"),S);WindGain=H.Gain;WindBase=H.Gain?H.Gain->Gain.Value():0;WindK=-1;UE_LOG(LogTemp,Display,TEXT("S47: farm sounds on, %.0f m out"),Dist);}
  else{M->Audio->Stop(LoopKey,1.5f);WindGain.Reset();}
 }
 // WIND-REAL-20261127: the same lulls and gusts as the night's own wind (1, unchanged, with s47.audio.WindReal 0)
 if(bAt&&WindGain&&M->Audio->Night&&M->Audio->Ctx)
 {
  const double K=M->Audio->Night->WindBreeze();
  if(FMath::Abs(K-WindK)>.01){WindK=K;WindGain->Gain.SetTargetAtTime(WindBase*K,M->Audio->Ctx->CurrentTime(),.3);}
 }
 if(!bAt)return;
 SoundIn-=Dt;if(SoundIn>0)return;
 SoundIn=FMath::FRandRange(bNight?7.f:11.f,bNight?19.f:26.f);
 // Each has a place, so it turns and fades as the player moves: never a sound that follows them.
 struct FNoise{const TCHAR* Name;double RoadX,RoadZ;float Gain;float RateLow,RateHigh;bool bNightOnly;};
 static const FNoise Noises[]={
  {TEXT("doorCreak0"),118,176,.8f,.55f,.8f,false}, // the loose sheet on the shed
  {TEXT("doorCreak1"),98,221,.8f,.6f,.85f,false}, // the old house, its door moving
  {TEXT("doorMetal"),150,200,.6f,.7f,.95f,false},  // something metal in the far shed
  {TEXT("gust"),60,240,.7f,.9f,1.1f,false},
  {TEXT("owl"),150,262,.85f,.92f,1.05f,true},
  {TEXT("dog0"),30,160,.6f,.85f,1.f,true},
  {TEXT("crickets"),70,225,.38f,.95f,1.05f,true}};
 // PASS-CURVE-20261203: no cricket while a craft's pass has the insects down (s47.night.PassCurve; 0: as before)
 const bool bPassQuiet=S47PassCurve::CurrentK()>.05;
 TArray<const FNoise*> Pick;for(const auto& N:Noises)if((bNight||!N.bNightOnly)&&!(bPassQuiet&&FCString::Strcmp(N.Name,TEXT("crickets"))==0))Pick.Add(&N);
 const FNoise& N=*Pick[FMath::RandRange(0,Pick.Num()-1)];
 const FVector At=S47FarmWorld::RoadToArea(TEXT("saro"),FVector(N.RoadX,S47FarmWorld::FloorRoad(N.RoadX,N.RoadZ)+1.5,N.RoadZ));
 const float Rate=FMath::FRandRange(N.RateLow,N.RateHigh);
 // Near noises are placed where they are; beyond the 60 m the panner carries, the far voice is what reaches the ear.
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+1.6,M->Player->Pos.Z);
 if(FVector::Dist(Eye,At)<45){FS47Sound S;S.Gain=N.Gain;S.Rate=Rate;S.At=At;S.Dest=TEXT("outdoor");M->Audio->Sfx(N.Name,S);} // (INDOOR-QUIET-20261120)
 else M->Audio->Far(N.Name,At,N.Gain,Rate);
 ++Sounds;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
// COW-MOO-20261116: a missing recording is silence, not a made voice; the moo falls off with distance and is gone by MooReach.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47CowMooTest,"S47.Audio.CowMoo",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::EngineFilter)
bool FS47CowMooTest::RunTest(const FString&)
{
 TestFalse(TEXT("a missing cow file gives no buffer (silence)"),FS47FarmNight::MooClip(FPaths::ProjectContentDir()/TEXT("Audio/Raw/sound_design/cow_moo_none.wav")).IsValid());
 TestEqual(TEXT("full at the reference distance"),FS47FarmNight::MooGain(FS47FarmNight::MooRef),FMath::Square(1.-FS47FarmNight::MooRef/FS47FarmNight::MooReach),1e-9);
 double Last=2;
 for(const double D:{8.,20.,50.,100.,150.}){const double G=FS47FarmNight::MooGain(D);TestTrue(FString::Printf(TEXT("falls with distance at %.0f m"),D),G<Last&&G>0);Last=G;}
 TestTrue(TEXT("a whisper at 150 m"),FS47FarmNight::MooGain(150)<.002);
 TestEqual(TEXT("nothing at MooReach"),FS47FarmNight::MooGain(FS47FarmNight::MooReach),0.);
 TestEqual(TEXT("nothing at 200 m"),FS47FarmNight::MooGain(200),0.);
 TestTrue(TEXT("heard no further than 200 m"),FS47FarmNight::MooReach<=200);
 return true;
}
#endif
