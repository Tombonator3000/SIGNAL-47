#include "S47EastWing.h"
#include "S47Atmos.h"
#include "S47EastWingProps.h"
#include "S47EastWingSound.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformTest.h"
#include "S47FreeformWorld.h"
#include "S47Story.h"
#include "S47Web.h"
#include "S47WorldLayer.h"
#include "S47Obj.h"
#include "S47Three.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47Props.h"
#include "S47Flow.h"
#include "S47Drive.h"
#include "S47Truck.h"
#include "S47Startup.h"
#include "Misc/FileHelper.h"
#include "S47SaroSite.h"
#include "S47CountyMap.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/DecalComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "S47Inter.h"
#include "S47MesaRock.h"
#include "S47Audio.h"
#include "S47UI.h"
#include "S47OutsideLight.h"
#include "S47Taken.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47EastWing,Log,All);

namespace
{
 // ATMOS-20261119, CinematicFog/OPPSKRIFT.md step 3-4 (light before haze, one beam and one fog pocket): the lab's tubes shape the beam,
 // compared at volumetric scattering 0, .4 and .8 with the surface light unchanged; every other tube then 0. -1: as before (Unreal's 1 on all).
 TAutoConsoleVariable<float> CvTubeScatter(TEXT("s47.eastwing.TubeScatter"),-1.f,TEXT("East Wing: the lab tubes' volumetric scattering (0, .4, .8), the other tubes 0. -1: as before (1 on every tube)."));
 // The lab's haze pocket: 0 as built (radial .35, height .15, the room-shaped ellipsoid), 1 the recipe's thinner .18 / .08 in a uniform
 // sphere moved toward the personnel door (Local Fog Volumes are spheres with uniform scale).
 // (pictures only: -S47AtmosViews lights the tubes for its East Wing night views, power or not)
 TAutoConsoleVariable<int32> CvTubesTest(TEXT("s47.eastwing.TubesTest"),0,TEXT("East Wing, pictures only: 1 lights every tube whatever the power and the switches."));
 // ATMOS2-20261119 (OPPSKRIFT.md step 2-3): one Movable Spot Light at the lab's first tube, straight down onto the bench, 16 degree
 // outer cone, 8 m reach, candela, shadows and volumetric shadow: the beam the haze pocket shows. Lit with the tube; 0: none (as before).
 TAutoConsoleVariable<int32> CvBeam(TEXT("s47.eastwing.Beam"),0,TEXT("East Wing: 1 adds the lab's shaped beam (a spot at the first tube, 16 degree cone, 8 m, candela) while the tube is lit. 0: none, as before."));
 TAutoConsoleVariable<float> CvBeamCd(TEXT("s47.eastwing.BeamCd"),120.f,TEXT("East Wing: the lab beam's candela on its axis."));
 TAutoConsoleVariable<float> CvBeamScatter(TEXT("s47.eastwing.BeamScatter"),.8f,TEXT("East Wing: the lab beam's volumetric scattering (0, .4, .8)."));
 // FOG4-20261119 (FILMLOOK_OPPSKRIFT.md test 1): the engine keeps every local fog volume 10 m off the eye
 // (r.LocalFogVolume.GlobalStartDistance 1000 cm), and in the East Wing the player is always nearer than that to the room's air. While the
 // player is inside the wing (under its roof) the start is held at this many cm, given back on the way out. 0: not touched (as before).
 // It holds with SetByGameOverride as the yard's (S47FarmNight, 150 outside at night) and the massive light's do, and never over the latter.
 TAutoConsoleVariable<float> CvLabStart(TEXT("s47.eastwing.LabStart"),0.f,TEXT("East Wing: r.LocalFogVolume.GlobalStartDistance in cm while the player is inside the wing (at least 100). 0: not touched, the engine's 1000."));
 struct FStartHold{bool bHeld=false;float Was=1000.f,Set=0.f;};
 FStartHold LabStartHold;
 TAutoConsoleVariable<int32> CvLabHaze(TEXT("s47.eastwing.LabHaze"),0,TEXT("East Wing: the lab's haze pocket. 0: as built (.35/.15, a sphere at the room's middle). 1: .18/.08, a smaller sphere toward the door. -1: none (pictures: the beam without the pocket)."));
 // FOG5-20261119: the pocket's density for the measured steps (pictures only). 0: as s47.eastwing.LabHaze has it.
 TAutoConsoleVariable<float> CvLabRadial(TEXT("s47.eastwing.LabRadial"),0.f,TEXT("East Wing: the lab pocket's radial extinction. 0: as s47.eastwing.LabHaze has it (.35 or .18)."));
 TAutoConsoleVariable<float> CvLabHeight(TEXT("s47.eastwing.LabHeight"),0.f,TEXT("East Wing: the lab pocket's height extinction. 0: as s47.eastwing.LabHaze has it (.15 or .08)."));
 // FOG6-20261120 (FILMLOOK_OPPSKRIFT.md layer 1, light first: a pool of light with dark round it): at night the lab's two tubes go low and
 // the beam under the first tube is the room's source, in the pocket as built, with the local fog's start at 150 while inside, the tubes'
 // own scattering 0 and the yard haze's glow off the lab's pocket (S47FarmNight). Only what is drawn changes: the tubes' level K (switch,
 // power, flicker), s47.eastwing.TubesTest, the diffusers' glow and everything that reads them are as before. 0: exactly as before.
 // The values are the measured pick (variant e of ~/scratch-bm/fog5-pairs): the fixed exposure burns the vinyl floor white near 100 cd,
 // so the beam is 45 cd and lights the air through its scattering (2.0) instead.
 TAutoConsoleVariable<int32> CvLabMood(TEXT("s47.eastwing.LabMood"),0,TEXT("East Wing: 1 lights the lab for its beam at night (tubes low, the beam the room's source, no glow in the pocket). 0: as before."));
 TAutoConsoleVariable<float> CvLabMoodTubeA(TEXT("s47.eastwing.LabMoodTubeA"),.2f,TEXT("East Wing, LabMood: the first lab tube's share of its lumens (the one over the beam)."));
 TAutoConsoleVariable<float> CvLabMoodTubeB(TEXT("s47.eastwing.LabMoodTubeB"),.2f,TEXT("East Wing, LabMood: the second lab tube's share of its lumens (the one toward the personnel door)."));
 TAutoConsoleVariable<float> CvLabMoodCd(TEXT("s47.eastwing.LabMoodCd"),45.f,TEXT("East Wing, LabMood: the beam's candela (0: no beam)."));
 TAutoConsoleVariable<float> CvLabMoodCone(TEXT("s47.eastwing.LabMoodCone"),22.f,TEXT("East Wing, LabMood: the beam's outer cone in degrees (the inner is 9/16 of it)."));
 TAutoConsoleVariable<float> CvLabMoodScatter(TEXT("s47.eastwing.LabMoodScatter"),2.f,TEXT("East Wing, LabMood: the beam's volumetric scattering (over 1 lights the air more than the floor)."));
 TAutoConsoleVariable<int32> CvLabNightLight(TEXT("s47.eastwing.LabNightLight"),1,TEXT("PT160-DARK-20261121: 1 (default) the test lab's tubes come on for one in the lab at night with current, unless he switched them off on this visit. 0: as before (the switch only)."));
 float LabMoodAmount=0.f;
 // Exterior wall planes of the exported shell, wall thickness and openings (three.js metres).
 constexpr double X0=20.6,X1=38.6,Z0=-5.5,Z1=5.5,T=.25,H=3.6,Ceil=3.32;
 constexpr double LabX=26.0,GarageX=31.6,StoreZ=.5;
 struct FGap{double A,B,Y0,Y1;};
 const FGap SouthGaps[]={{21.3,22.4,0,2.15},{33.2,37.6,0,3.0}};            // personnel door, roll-up door
 // DOORFIT-20261124: the authored leaf from its hinge anchor (Shell/layout.py: along the wall .05..1.05, up .02..2.12, its outer face
 // 45 mm outside the wall plane), the frame's opening, and what s47.look.DoorFit makes of it: the leaf scaled and moved in its own
 // frame so it ends 3 mm from both jambs and the head and 8 mm over a 6 mm saddle; a stop on the outside of the frame laps it.
 TAutoConsoleVariable<int32> CvDoorFit(TEXT("s47.look.DoorFit"),1,TEXT("DOORFIT-20261124: 1 (default) the east wing's personnel and service leaves fill their frames (3 mm at jambs and head, a stop outside, a saddle under); DOORFIT2-20261125 also the restroom (liners, a stop, butt hinges), SARO's visitor entrance and its service door (the export leaves fitted, a stop each). 0: all as before (east wing 50 / 30 mm, restroom 15 / 18, visitor entrance 5 mm and 17.5 under the surround, service door 15 / 60, no stops)."));
 constexpr double EwLeafA0=.05,EwLeafA1=1.05,EwLeafY0=.02,EwLeafY1=2.12,EwLeafFace=.045,EwFrameW=1.10,EwFrameH=2.15;
 constexpr double EwFitGap=.003,EwFitSaddle=.006,EwFitUnder=.008,EwStopLip=.018,EwStopDepth=.018,EwStopClear=.002,EwStopCover=.054;
 constexpr double EwFitSX=(EwFrameW-2*EwFitGap)/(EwLeafA1-EwLeafA0),EwFitDX=EwFitGap-EwLeafA0*EwFitSX;
 constexpr double EwFitSY=(EwFrameH-EwFitGap-EwFitSaddle-EwFitUnder)/(EwLeafY1-EwLeafY0),EwFitDY=EwFitSaddle+EwFitUnder-EwLeafY0*EwFitSY;
 const FGap NorthGaps[]={{21.4,23.0,1.0,2.25},{23.6,25.2,1.0,2.25},{27.0,28.6,1.0,2.25},{29.2,30.8,1.0,2.25},{33.0,34.6,1.6,2.4},{35.6,37.2,1.6,2.4}};
}

FS47EastWing::FS47EastWing(US47Main* InM):M(InM)
{
 Tick=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float Dt){return Step(Dt);}));
}
FS47EastWing::~FS47EastWing()
{
 FTSTicker::GetCoreTicker().RemoveTicker(Tick);
 S47Atmos::ReleaseStart(TEXT("East Wing lab"),this);
}

int32 FS47EastWing::RoomAt(double X,double Z)
{
 // each room with half the wall round it, so a threshold belongs to a room; the outer walls whole (the doorway's own depth is indoors)
 if(X<X0||X>X1||Z<Z0||Z>Z1)return -1;
 for(int32 I=0;I<4;++I){const FBox2D R=Room(I).ExpandBy(T+.01);if(R.IsInside(FVector2D(X,Z)))return I;}
 return -1;
}
int32 FS47EastWing::RoomOfPlayer() const{return bBuilt&&bShown&&M&&M->Player?RoomAt(M->Player->Pos.X,M->Player->Pos.Z):-1;}
float FS47EastWing::RoomLight(int32 Room) const
{
 if(!bBuilt||!bShown)return -1.f;
 float Most=0.f;
 for(int32 I=0;I<Tubes.Num()&&I<TubeKNow.Num();++I)if(const URectLightComponent* L=Tubes[I].Get())
 {
  const FVector At=S47Three::ToThree(L->GetComponentLocation());
  if(RoomAt(At.X,At.Z)==Room)Most=FMath::Max(Most,TubeKNow[I]);
 }
 return Most;
}

FBox2D FS47EastWing::Room(int32 I)
{
 switch(I)
 {
  case 0:return FBox2D(FVector2D(X0+T,Z0+T),FVector2D(LabX,Z1-T));
  case 1:return FBox2D(FVector2D(LabX,Z0+T),FVector2D(GarageX,StoreZ));
  case 2:return FBox2D(FVector2D(LabX,StoreZ),FVector2D(GarageX,Z1-T));
  default:return FBox2D(FVector2D(GarageX,Z0+T),FVector2D(X1-T,Z1-T));
 }
}

void FS47EastWing::Init()
{
 if(bBuilt||!M||!M->Web||!M->Web->IsLoaded()||!M->World)return;
 if(FParse::Param(FCommandLine::Get(),TEXT("S47EastWingDump")))Dump();
 if(!Retire()){UE_LOG(LogS47EastWing,Error,TEXT("S47: east wing: exported shell not found exactly; original retained"));bBuilt=true;return;}
 if(FS47SaroSite* Site=M->Web->Site())Site->ReplaceWing(); // the earlier native facade yields to this building
 RelocateAccessDressing();Build();PropsHelper=MakeUnique<FS47EastWingProps>();PropsHelper->Build(M,Parts);bBuilt=true;
 UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing native shell built (test lab, parts, calibration, garage)"));
}

void FS47EastWing::Dump() const
{
 AS47Web* W=M->Web;const FBox Wing=Footprint().ExpandBy(FVector(.6,.2,.6));
 int32 Inside=0,Crossing=0;
 for(int32 Node=0;Node<W->PartCount();++Node)
 {
  const FS47WebNode* N=W->Node(Node);if(!N||N->Geo<0)continue;
  const FBox B=W->ObjAt(Node).WorldBox();if(!B.IsValid||!B.Intersect(Wing))continue;
  const bool Full=Wing.IsInside(B.Min)&&Wing.IsInside(B.Max);(Full?Inside:Crossing)++;
  UE_LOG(LogS47EastWing,Display,TEXT("S47: eastwing node %d %s name=%s geo=%d min=(%.2f %.2f %.2f) max=(%.2f %.2f %.2f)"),Node,Full?TEXT("INSIDE"):TEXT("CROSS"),*N->Name,N->Geo,B.Min.X,B.Min.Y,B.Min.Z,B.Max.X,B.Max.Y,B.Max.Z);
 }
 UE_LOG(LogS47EastWing,Display,TEXT("S47: eastwing survey inside=%d crossing=%d"),Inside,Crossing);
}

bool FS47EastWing::Retire()
{
 // Exactly three exported pieces belong to the wing alone: its shell and the two layers of
 // its south-face lettering. Everything else on its roof and walls is shared site dressing.
 AS47Web* W=M->Web;const FBox Wing=Footprint().ExpandBy(FVector(.6,.2,.6));
 TArray<int32> Shell,Letters;
 for(int32 Node=0;Node<W->PartCount();++Node)
 {
  const FS47WebNode* N=W->Node(Node);if(!N||N->Geo<0)continue;
  const FBox B=W->ObjAt(Node).WorldBox();if(!B.IsValid||!Wing.IsInside(B.Min)||!Wing.IsInside(B.Max))continue;
  if(N->Name==TEXT("house:wing"))Shell.Add(Node);
  else if(N->Name==TEXT("look:wingLetters")||(N->Name.IsEmpty()&&B.Min.Z>5.4&&B.Max.Z<5.7&&B.Min.X>22&&B.Max.X<31))Letters.Add(Node);
 }
 if(Shell.Num()!=1||Letters.Num()!=2){UE_LOG(LogS47EastWing,Error,TEXT("S47: east wing retire expected shell=1 letters=2, found %d/%d"),Shell.Num(),Letters.Num());return false;}
 Parent=W->Node(Shell[0])->Parent;
 TArray<int32> All=Shell;All.Append(Letters);
 for(int32 Node:All)if(UPrimitiveComponent* C=Cast<UPrimitiveComponent>(W->Node(Node)->Comp.Get())){C->SetVisibility(false,true);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);}
 return true;
}

void FS47EastWing::Block(const FString& Name,const FVector& Min,const FVector& Max,UMaterialInterface* Mat,bool bShadow)
{
 UStaticMesh* const Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 AS47Web* W=M->Web;if(!Cube||!W)return;
 const FVector C=(Min+Max)*.5,S=(Max-Min).GetAbs();if(S.X<1e-4||S.Y<1e-4||S.Z<1e-4)return;
 UStaticMeshComponent* Comp=NewObject<UStaticMeshComponent>(W,*FString::Printf(TEXT("EastWing_%s"),*Name));
 Comp->SetStaticMesh(Cube);Comp->SetMaterial(0,Mat);Comp->SetMobility(EComponentMobility::Movable);Comp->SetCastShadow(bShadow);
 Comp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Comp->SetCollisionResponseToAllChannels(ECR_Block);
 Comp->SetupAttachment(W->GetRootComponent());Comp->RegisterComponent();
 Comp->SetWorldTransform(FTransform(FQuat::Identity,S47Three::ToUE(C),FVector(S.X,S.Z,S.Y))); // engine cube is 1 m
 Parts.Add(Comp);
}

// Fluorescent fixture: a downward rect light the size of the SM_EW_FluorescentFixture diffuser (0.95 x 0.25 m),
// soft shadows and barn doors so ceilings stay darker than work surfaces (EASTWING photo pass).
void FS47EastWing::Light(const FString& Name,const FVector& At,float Lumens,const FLinearColor& Colour,double YawDegrees)
{
 AS47Web* W=M->Web;URectLightComponent* L=NewObject<URectLightComponent>(W,*FString::Printf(TEXT("EastWingLight_%s"),*Name));
 L->SetMobility(EComponentMobility::Movable);L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(Lumens);L->SetLightColor(Colour);
 L->SetAttenuationRadius(1100);L->SetSourceWidth(95);L->SetSourceHeight(25);L->SetBarnDoorAngle(70);L->SetBarnDoorLength(12);L->SetCastShadows(true);
 L->SetupAttachment(W->GetRootComponent());L->RegisterComponent();
 // Rect lights emit along +X; pitch down. Source width runs along local Y: yaw 0 = tube along site z
 // (the fixture mesh's long axis at its yaw 0), yaw 90 = along site x.
 L->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotator(-90,YawDegrees,0));Parts.Add(L);
 Tubes.Add(L);TubeLumens.Add(Lumens);TubeFlicker.AddDefaulted();TubeGarage.Add(Name.StartsWith(TEXT("Garage"))); // PLAYTEST-20261115
}

// ---- Motorised roll-up door -------------------------------------------------------------------
// Freeform: the shell's curtain (NativeDoors[1]) rolls into the head drum by shrinking its height
// from the top pivot; walking lock and vehicle collision follow its position. Story: closed, inert.
namespace { const FVector DoorPivot(35.4,3,5.5); constexpr double DoorTravel=4.5; }

FString FS47EastWing::DoorLabel() const
{
 if(!M||!M->IsFreeform())return FString();
 const bool Powered=M->Freeform&&M->Freeform->HasPowerForReactiveLight();
 // No softlock: the Jeep is the only way to the feeder and the shop, so a dead opener leaves a hand chain.
 if(!Powered)return bDoorMoving?TEXT("Stop hand chain"):bDoorUp?TEXT("No power / lower garage door by hand chain"):TEXT("No power / raise garage door by hand chain");
 if(bDoorMoving)return TEXT("Stop garage door");
 return bDoorUp?TEXT("Lower garage door"):TEXT("Raise garage door");
}

void FS47EastWing::UseDoor()
{
 if(!M||!M->IsFreeform())return;
 if(!bDoorUp&&!bDoorMoving&&M->Freeform&&M->Freeform->RefuseLocked(TEXT("eastwing:garage-door-out")))return; // FIX-20261110
 const FVector At=S47Three::ToUE(FVector(38.,1.3,5.3));
 if(M->Audio)M->Audio->Play(TEXT("rack_switch"),.7f,At);
 if(bDoorMoving){bDoorMoving=bDoorHand=false;if(M->Audio){M->Audio->Stop(TEXT("eastwing-door-motor"),.15f);M->Audio->Play(TEXT("door_metal"),.45f,S47Three::ToUE(FVector(35.4,2.6,5.5)),.8f);}return;}
 bDoorUp=!bDoorUp;bDoorMoving=true;bDoorHand=!(M->Freeform&&M->Freeform->HasPowerForReactiveLight());
 if(bDoorHand)
 {
  if(M->UI)M->UI->Toast(TEXT("The door opener is dead: no power to the garage. You haul on the hand chain; it is slow, but the door moves."));
  if(M->Audio)M->Audio->Play(TEXT("door_metal"),.45f,S47Three::ToUE(FVector(35.4,2.6,5.5)),.7f);
  return;
 }
 if(M->Audio){M->Audio->Play(TEXT("door_metal"),.55f,S47Three::ToUE(FVector(35.4,2.6,5.5)),.7f);M->Audio->Loop(TEXT("eastwing-door-motor"),TEXT("engine_idle"),.16f,S47Three::ToUE(FVector(35.4,3.1,5.3)));}
}

void FS47EastWing::Begin(const S47J::FObj& Saved)
{
 for(int32 I=0;I<2;++I){LeafOpen[I]=!Saved||S47J::Bool(Saved,I==0?TEXT("personnel"):TEXT("service"),true);LeafAmount[I]=LeafOpen[I]?1.:0.;}
 DoorOpen=Saved?FMath::Clamp(S47J::Num(Saved,TEXT("garage"),1.),0.,1.):1.;
 bDoorUp=Saved?S47J::Bool(Saved,TEXT("garageUp"),DoorOpen>.5):true;bDoorMoving=bDoorHand=false;
 // A part-open door in a save is where its last move would have taken it. So is one that contradicts its own direction: a save
 // written while a locked Story frame held the curtain at 0 (garage 0, garageUp true) is a door that was up in Freeform, and the
 // control says so ("Lower garage door"), so it is up; before, it stood shut under a control that offered to lower it.
 DoorOpen=bDoorUp?1.:0.;
 bWasFree=M&&M->IsFreeform();
 bTubesOn=Saved&&S47J::Bool(Saved,TEXT("tubes"),false); // FIX10-10: absent = off
 bGarageTubesOn=Saved&&S47J::Bool(Saved,TEXT("garageTubes"),bTubesOn); // PLAYTEST-20261115: absent = as the lab switch had them
}
S47J::FObj FS47EastWing::Save() const
{
 auto O=S47J::New();S47J::Set(O,TEXT("personnel"),LeafOpen[0]);S47J::Set(O,TEXT("service"),LeafOpen[1]);
 // Outside Freeform StepDoor holds the curtain at 0 without touching the Freeform state; what is kept is that state.
 S47J::Set(O,TEXT("garage"),bWasFree?DoorOpen:(bDoorUp?1.:0.));S47J::Set(O,TEXT("garageUp"),bDoorUp);S47J::Set(O,TEXT("tubes"),bTubesOn);S47J::Set(O,TEXT("garageTubes"),bGarageTubesOn);return O;
}
void FS47EastWing::HoldOpen(bool bHold)
{
 if(bHold==bHeldOpen)return;
 bHeldOpen=bHold;
 if(bHold)
 {
  for(int32 I=0;I<2;++I){bHeldLeaf[I]=LeafOpen[I];LeafOpen[I]=true;LeafAmount[I]=1.;}
  bHeldUp=bDoorUp;HeldDoor=DoorOpen;
  TestDoorUp();
 }
 else
 {
  for(int32 I=0;I<2;++I){LeafOpen[I]=bHeldLeaf[I];LeafAmount[I]=LeafOpen[I]?1.:0.;}
  bDoorUp=bHeldUp;DoorOpen=HeldDoor;bDoorMoving=bDoorHand=false;
 }
 UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing doors %s (INVASION)"),bHold?TEXT("held open"):TEXT("given back as they were"));
}

void FS47EastWing::UseLeaf(int32 Index)
{
 if(!M||!M->IsFreeform()||Index<0||Index>1)return;
 // FIX-20261110: locked with the rest of the station until the keys are out of the mailbox (closing is never refused).
 if(!LeafOpen[Index]&&M->Freeform&&M->Freeform->RefuseLocked(Index==0?TEXT("eastwing:personnel-door"):TEXT("eastwing:service-door")))return;
 LeafOpen[Index]=!LeafOpen[Index];
 // (EASTWING-SOUND-20261120: its sound is FS47EastWingSound's, by the leaf as it moves: opening and shutting told apart)
}
bool FS47EastWing::LeafControls()
{
 if(bLeafControls)return true;
 if(!M||!M->Web||!M->Inter||NativeDoors.Num()!=3)return false;
 const int32 Group=M->Web->Handle(TEXT("ext.group"));if(Group<0)return false;
 for(int32 I=0;I<2;++I)
 {
  auto* C=NativeDoors[I==0?0:2].Get();if(!C)return false;
  const FString Id=I==0?TEXT("eastwing:personnel-door"):TEXT("eastwing:service-door");
  FS47Interactable It;It.Id=Id;It.Object=M->Web->ObjAt(M->Web->AdoptNode(C,Group,Id));It.Range=2.4;
  // PT159-S7: "lab door" was also the photo lab's own door (the web door's name); this one is the east wing's (its test lab behind it)
  It.Label=[this,I]{return M&&M->IsFreeform()?FString(LeafOpen[I]?TEXT("Close "):TEXT("Open "))+(I==0?TEXT("east wing door"):TEXT("east wing service door")):FString(TEXT("East wing door (locked)"));};
  It.Use=[this,I]{UseLeaf(I);};M->Inter->Add(It);
 }
 bLeafControls=true;return true;
}

void FS47EastWing::UseTubeSwitch()
{
 if(!M||!M->IsFreeform())return;
 bTubesOn=!bTubesOn;
 bLabHeldOff=!bTubesOn&&bLabWasIn; // PT160-DARK-20261121: switched off by hand in the lab: left off until he leaves it
 if(M->Audio){FS47Sound S;S.At=S47Three::ToUE(FVector(22.9,1.3,Z1-T));S.Gain=.45f;M->Audio->Sfx(M->Audio->Or(TEXT("small_switch"),TEXT("switch")),S);}
 const bool Powered=M->Freeform&&M->Freeform->HasPowerForReactiveLight();
 if(M->UI)M->UI->Toast(FString::Printf(TEXT("East wing ceiling lights %s.%s"),bTubesOn?TEXT("ON"):TEXT("OFF"),bTubesOn&&!Powered?TEXT(" No power: the tubes stay dark until the station has current."):TEXT("")),3);
 M->RequestAutosave();
}
bool FS47EastWing::TubeSwitchControls()
{
 if(bTubeSwitch)return true;
 if(!M||!M->Web||!M->Inter)return false;
 const int32 Group=M->Web->Handle(TEXT("ext.group"));const auto* P=M->Web->Node(Group);if(!P||!P->Comp.IsValid())return false;
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 if(!Cube||!Base)return false;
 UMaterialInstanceDynamic* Made=nullptr;
 auto Part=[&](const FString& Name,const FVector& Centre,const FVector& Size,uint32 Colour)->FS47Obj
 {
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web);Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Colour));Mat->SetScalarParameterValue(TEXT("Roughness"),.6f);Made=Mat;
  auto* C=NewObject<UStaticMeshComponent>(M->Web,*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(P->Comp.Get());C->SetStaticMesh(Cube);C->SetMaterial(0,Mat);
  C->SetWorldLocation(S47Three::ToUE(Centre));C->SetWorldScale3D(FVector(Size.X,Size.Z,Size.Y));
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
  C->RegisterComponent();return M->Web->ObjAt(M->Web->AdoptNode(C,Group,Name));
 };
 // Inside the lab on the south wall, 0.6 m along from the personnel door (hinge x 21.3), at hand height.
 const double Face=Z1-T-.011;
 FS47Obj Plate=Part(TEXT("EastWingTubeSwitchPlate"),FVector(22.9,1.3,Face),FVector(.09,.15,.022),0xc3baa5);
 FS47Obj Lever=Part(TEXT("EastWingTubeSwitchLever"),FVector(22.9,1.3,Face-.02),FVector(.025,.055,.026),0xe0d8c5);
 if(const auto* N=M->Web->Node(Lever.I))TubeLever=N->Comp.Get();
 // Tom d98: «Lysbryteren i garasjefløyen må også lyse i mørket som på SARO»: the lever's amber locator, as FS47RoomLights' (SwitchGlows)
 TubeGlow=Made;if(Made){Made->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(SwitchGlowColour));Made->SetScalarParameterValue(TEXT("EmissivePower"),0);}
 FS47Interactable It;It.Id=TEXT("eastwing:tube-switch");It.Object=Plate;It.Range=2.2;
 It.Label=[this]{return M&&M->IsFreeform()?FString::Printf(TEXT("East wing ceiling lights / switch %s"),bTubesOn?TEXT("OFF"):TEXT("ON")):FString(TEXT("East wing ceiling lights (locked)"));};
 It.Use=[this]{UseTubeSwitch();};
 It.Examine=[]{return FString(TEXT("A wall switch for the wing's fluorescent tubes. They need the station's current."));};
 M->Inter->Add(It);M->Web->MarkUsable(Lever.I,It.Id);
 bTubeSwitch=true;return true;
}

void FS47EastWing::UseGarageSwitch()
{
 if(!M||!M->IsFreeform())return;
 bGarageTubesOn=!bGarageTubesOn;
 if(M->Audio){FS47Sound S;S.At=S47Three::ToUE(FVector(GarageSwitchX,GarageSwitchY,Z1-T));S.Gain=.45f;M->Audio->Sfx(M->Audio->Or(TEXT("small_switch"),TEXT("switch")),S);}
 const bool Powered=M->Freeform&&M->Freeform->HasPowerForReactiveLight();
 if(M->UI)M->UI->Toast(FString::Printf(TEXT("Garage ceiling lights %s.%s"),bGarageTubesOn?TEXT("ON"):TEXT("OFF"),bGarageTubesOn&&!Powered?TEXT(" No power: the tubes stay dark until the station has current."):TEXT("")),3);
 M->RequestAutosave();
}
bool FS47EastWing::GarageSwitchControls()
{
 // PLAYTEST-20261115 (Tom, d74): a switch for the garage's own tubes by the roll-up door, the lab switch's plate and lever
 // (TubeSwitchControls), inside on the south wall west of the opening (x 33.2), clear of the compressor in the corner.
 if(bGarageSwitch)return true;
 if(!M||!M->Web||!M->Inter)return false;
 const int32 Group=M->Web->Handle(TEXT("ext.group"));const auto* P=M->Web->Node(Group);if(!P||!P->Comp.IsValid())return false;
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 if(!Cube||!Base)return false;
 UMaterialInstanceDynamic* Made=nullptr;
 auto Part=[&](const FString& Name,const FVector& Centre,const FVector& Size,uint32 Colour)->FS47Obj
 {
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web);Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Colour));Mat->SetScalarParameterValue(TEXT("Roughness"),.6f);Made=Mat;
  auto* C=NewObject<UStaticMeshComponent>(M->Web,*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(P->Comp.Get());C->SetStaticMesh(Cube);C->SetMaterial(0,Mat);
  C->SetWorldLocation(S47Three::ToUE(Centre));C->SetWorldScale3D(FVector(Size.X,Size.Z,Size.Y));
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
  C->RegisterComponent();return M->Web->ObjAt(M->Web->AdoptNode(C,Group,Name));
 };
 const double Face=Z1-T-.011;
 FS47Obj Plate=Part(TEXT("EastWingGarageSwitchPlate"),FVector(GarageSwitchX,GarageSwitchY,Face),FVector(.09,.15,.022),0xc3baa5);
 FS47Obj Lever=Part(TEXT("EastWingGarageSwitchLever"),FVector(GarageSwitchX,GarageSwitchY,Face-.02),FVector(.025,.055,.026),0xe0d8c5);
 if(const auto* N=M->Web->Node(Lever.I))GarageLever=N->Comp.Get();
 GarageGlow=Made;if(Made){Made->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(SwitchGlowColour));Made->SetScalarParameterValue(TEXT("EmissivePower"),0);}
 FS47Interactable It;It.Id=TEXT("eastwing:garage-switch");It.Object=Plate;It.Range=2.2;
 It.Label=[this]{return M&&M->IsFreeform()?FString::Printf(TEXT("Garage ceiling lights / switch %s"),bGarageTubesOn?TEXT("OFF"):TEXT("ON")):FString(TEXT("Garage ceiling lights (locked)"));};
 It.Use=[this]{UseGarageSwitch();};
 It.Examine=[]{return FString(TEXT("A wall switch for the garage's three tubes, by the big door. They need the station's current."));};
 M->Inter->Add(It);M->Web->MarkUsable(Lever.I,It.Id);
 bGarageSwitch=true;return true;
}

bool FS47EastWing::DoorControls()
{
 if(bDoorControls)return true;
 if(!M||!M->Web||!M->Inter)return false;
 const int32 Group=M->Web->Handle(TEXT("ext.group"));const auto* P=M->Web->Node(Group);if(!P||!P->Comp.IsValid())return false;
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 if(!Cube||!Base)return false;
 auto Part=[&](const FString& Name,const FVector& Centre,const FVector& Size,uint32 Colour,float Rough)->FS47Obj
 {
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web);Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Colour));Mat->SetScalarParameterValue(TEXT("Roughness"),Rough);
  auto* C=NewObject<UStaticMeshComponent>(M->Web,*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(P->Comp.Get());C->SetStaticMesh(Cube);C->SetMaterial(0,Mat);
  C->SetWorldLocation(S47Three::ToUE(Centre));C->SetWorldScale3D(FVector(Size.X,Size.Z,Size.Y));
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
  C->RegisterComponent();return M->Web->ObjAt(M->Web->AdoptNode(C,Group,Name));
 };
 // Inside on the garage's south wall east of the opening; outside on the facade by the east bollard.
 struct FStation{const TCHAR* Id;double Z,Out;};
 const FStation Stations[]={{TEXT("in"),Z1-T,-1},{TEXT("out"),Z1,1}};
 for(const FStation& S:Stations)
 {
  const double Face=S.Z+S.Out*.035;const double X=S.Out>0?38.1:38.0;
  FS47Obj Housing=Part(FString::Printf(TEXT("EastWingDoorControl_%s"),S.Id),FVector(X,1.3,Face),FVector(.13,.22,.07),0x7d7a6e,.55f);
  FS47Obj Up=Part(FString::Printf(TEXT("EastWingDoorControlUp_%s"),S.Id),FVector(X,1.35,Face+S.Out*.04),FVector(.045,.045,.02),0x2f7d3a,.4f);
  FS47Obj Down=Part(FString::Printf(TEXT("EastWingDoorControlDown_%s"),S.Id),FVector(X,1.26,Face+S.Out*.04),FVector(.045,.045,.02),0xa3271c,.4f);
  Part(FString::Printf(TEXT("EastWingDoorConduit_%s"),S.Id),FVector(X,2.25,S.Z+S.Out*.015),FVector(.025,1.7,.025),0x8c8f8c,.35f);
  FS47Interactable It;It.Id=FString::Printf(TEXT("eastwing:garage-door-%s"),S.Id);It.Object=Housing;It.Label=[this]{return DoorLabel();};It.Use=[this]{UseDoor();};It.Range=2.2;
  It.Examine=[]{return FString(TEXT("A push-button station for the roll-up door opener: UP in green, DOWN in red. A hand chain hangs beside it for when the power is out."));};
  M->Inter->Add(It);M->Web->MarkUsable(Up.I,It.Id);M->Web->MarkUsable(Down.I,It.Id);
 }
 bDoorControls=true;
 // -S47EastWingDoor=0..1: developer start position for screenshots of a part-open door.
 float Start=1.f;if(FParse::Value(FCommandLine::Get(),TEXT("S47EastWingDoor="),Start)){DoorOpen=FMath::Clamp(Start,0.f,1.f);bDoorUp=DoorOpen>.5;bWasFree=true;}
 return true;
}

void FS47EastWing::StepDoor(float Dt,bool bFree,bool bPowered)
{
 if(!bFree){DoorOpen=0;bDoorMoving=bDoorHand=false;bWasFree=false;return;} // Story: the opener is locked out
 // Into Freeform from anything else (the title, a Story frame before the mode is set): the door stands as the save or the new game
 // left it (Begin), not as the locked Story frame shut it a moment ago.
 if(!bWasFree){bWasFree=true;DoorOpen=bDoorUp?1.:0.;}
 if(!bDoorMoving)return;
 if(!bPowered&&!bDoorHand)
 {
  bDoorMoving=false;
  if(M&&M->Audio)M->Audio->Stop(TEXT("eastwing-door-motor"),.3f);
  return;
 }
 const double Target=bDoorUp?1.:0.;
 DoorOpen=FMath::Clamp(DoorOpen+(bDoorUp?1.:-1.)*Dt/(bDoorHand?2.*DoorTravel:DoorTravel),0.,1.);
 if(FMath::IsNearlyEqual(DoorOpen,Target))
 {
  bDoorMoving=bDoorHand=false;
  if(M&&M->Audio){M->Audio->Stop(TEXT("eastwing-door-motor"),.2f);M->Audio->Play(bDoorUp?TEXT("door_metal"):TEXT("door_heavy"),.6f,S47Three::ToUE(FVector(35.4,bDoorUp?2.9:.3,5.5)));}
 }
}

// EASTWING photo pass. Decal X projects into the surface; size is half-extent (depth, width, height) in cm.
void FS47EastWing::Grime()
{
 AS47Web* W=M->Web;
 auto Mat=[](const TCHAR* Name){return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/EastWing/Decals/%s.%s"),Name,Name));};
 UMaterialInterface* Base=Mat(TEXT("M_EW_GrimeWallBase"));UMaterialInterface* Dust=Mat(TEXT("M_EW_FloorEdgeDust"));
 UMaterialInterface* Scuff=Mat(TEXT("M_EW_GrimeScuff"));UMaterialInterface* Streak=Mat(TEXT("M_EW_GrimeStreaks"));
 if(!Base||!Dust||!Scuff||!Streak){UE_LOG(LogS47EastWing,Warning,TEXT("S47: east wing grime decals unavailable; clean surfaces kept"));return;}
 int32 Count=0; int32 BoundCount = 0;
 auto Decal=[&](UMaterialInterface* Mt,const FVector& At,const FRotator& Rot,const FVector& HalfCm,float Opacity)
 {
  const FString Name = FString::Printf(TEXT("EastWingGrime_%03d"), Count++);
  const FName Key(*(FString(TEXT("S47SaroDecal.")) + Name));
  UMaterialInstanceDynamic* I = nullptr;
  UDecalComponent* D = W->SaroLayer ? W->SaroLayer->ClaimDecal(Key, Mt, I) : nullptr;
  if (D) ++BoundCount;
  else
  {
   D = NewObject<UDecalComponent>(W, *Name);
   I = UMaterialInstanceDynamic::Create(Mt, D);
   D->SetDecalMaterial(I); D->DecalSize = HalfCm; D->SetFadeScreenSize(0.f);
   D->SetupAttachment(W->GetRootComponent()); D->RegisterComponent();
   D->SetWorldLocationAndRotation(S47Three::ToUE(At), Rot);
  }
  I->SetScalarParameterValue(TEXT("Opacity"), Opacity);
  if (FParse::Param(FCommandLine::Get(), TEXT("S47EastWingDecalProbe")) && (Mt == Base || Mt == Dust))
   I->SetVectorParameterValue(TEXT("Tint"), FLinearColor(3, 0, 0));
  Parts.Add(D);
  if (FParse::Param(FCommandLine::Get(), TEXT("S47SaroDecalAudit")))
  {
   const FTransform Plan(Rot, S47Three::ToUE(At));
   const bool bMatches = Plan.Equals(D->GetComponentTransform(), .001) && D->DecalSize.Equals(HalfCm, .001)
    && D->SortOrder == 0 && FMath::IsNearlyEqual(D->FadeScreenSize, 0.f) && D->GetDecalMaterial() == I
    && I->Parent.Get() == Mt && FMath::IsNearlyEqual(I->K2_GetScalarParameterValue(TEXT("Opacity")), Opacity);
   UE_LOG(LogTemp, Display, TEXT("S47 SARO decal %s level=%d plan=%d opacity=%.7f"), *Name, int32(D->GetOwner()!=W), int32(bMatches), Opacity);
  }
 };
 // Interior wall faces per room: bX true = wall at x=C spanning z A..B; Dir is +1/-1 toward the wall.
 struct FWall{bool bX;double C,A,B;int Dir;};
 static const FWall Walls_[]={
  {true,20.85,-5.25,5.25,-1},{true,25.925,-5.25,5.25,1},{false,-5.25,20.85,25.925,-1},{false,5.25,20.85,25.925,1},     // lab
  {true,26.075,-5.25,.425,-1},{true,31.525,-5.25,.425,1},{false,-5.25,26.075,31.525,-1},{false,.425,26.075,31.525,1}, // storage
  {true,26.075,.575,5.25,-1},{true,31.525,.575,5.25,1},{false,.575,26.075,31.525,-1},{false,5.25,26.075,31.525,1},    // calibration
  {true,31.675,-5.25,5.25,-1},{true,38.35,-5.25,5.25,1},{false,-5.25,31.675,38.35,-1},                                 // garage
  {false,5.25,31.675,33.2,1},{false,5.25,37.6,38.35,1}};
 for(const FWall& Wl:Walls_)
 {
  // Shallow boxes stopping short of corners: deeper boxes smear onto perpendicular returns and jambs.
  const double Mid=(Wl.A+Wl.B)*.5,Half=(Wl.B-Wl.A)*.5*100-6;
  const double Yaw=Wl.bX?(Wl.Dir<0?180.:0.):(Wl.Dir<0?-90.:90.);
  const FVector WallAt=Wl.bX?FVector(Wl.C,.28,Mid):FVector(Mid,.28,Wl.C);
  // Roll 90: Unreal maps decal texture U/V to local Z/Y, so rolled decals put texture-up on world-up.
  Decal(Base,WallAt,FRotator(0,Yaw,90),FVector(4,28,Half),.85f);
  // Floor dust strip, 0.22 m into the room, projected straight down.
  const FVector FloorAt=Wl.bX?FVector(Wl.C-Wl.Dir*.22,0,Mid):FVector(Mid,0,Wl.C-Wl.Dir*.22);
  Decal(Dust,FloorAt,FRotator(-90,Yaw,90),FVector(6,22,Half),.8f);
 }
 // Hand and hip scuffs on both jambs of every door (centre of jamb, room side and far side).
 struct FJamb{bool bX;double C,Edge;int Dir;};
 static const FJamb Jambs[]={
  {false,5.25,21.3,1},{false,5.25,22.4,1},                                 // personnel door (lab side)
  {true,25.925,2.4,1},{true,25.925,3.4,1},{true,26.075,2.4,-1},{true,26.075,3.4,-1},
  {true,31.525,-3.,1},{true,31.525,-2.,1},{true,31.675,-3.,-1},{true,31.675,-2.,-1},
  {true,31.525,2.9,1},{true,31.525,3.9,1},{true,31.675,2.9,-1},{true,31.675,3.9,-1},
  {false,.425,28.3,1},{false,.425,29.3,1},{false,.575,28.3,-1},{false,.575,29.3,-1},
  {true,38.35,1.2,1},{true,38.35,2.3,1}};
 for(const FJamb& J:Jambs)
 {
  const double Yaw=J.bX?(J.Dir<0?180.:0.):(J.Dir<0?-90.:90.);
  Decal(Scuff,J.bX?FVector(J.C,1.05,J.Edge):FVector(J.Edge,1.05,J.C),FRotator(0,Yaw,90),FVector(4,48,32),.7f);
 }
 // Outside: run-off streaks under each north window sill and under the south sign board.
 // Streak decals roll 90 deg: with roll 0 Unreal laid the vertical run-off texture along the wall.
 // Rolled, local Y is vertical and local Z horizontal, so extents are (depth, half-height, half-width).
 for(const FGap& G:NorthGaps)Decal(Streak,FVector((G.A+G.B)*.5,G.Y0-.5,Z0),FRotator(0,90,90),FVector(12,50,(G.B-G.A)*50+8),.75f);
 Decal(Streak,FVector(26.9,.62,Z1),FRotator(0,-90,90),FVector(12,45,350),.55f);
 // Roof-edge run-off: flat-roof water stains hanging below the parapet on all four facades.
 // Many narrow decals (1.0-1.6 m) so the 1 m streak texture keeps its scale; deterministic spread.
 {
  FRandomStream R(1986);
  struct FFacade{bool bX;double C,A,B;double Yaw;};
  const FFacade Facades[]={{false,Z0,X0,X1,90.},{false,Z1,X0,X1,-90.},{true,X1,Z0,Z1,180.},{true,X0,Z0,Z1,0.}};
  for(const FFacade& F:Facades)
   for(double At=F.A+.4;At<F.B-.4;)
   {
    const double Wd=R.FRandRange(1.f,1.6f);const double Mid=FMath::Min(At+Wd*.5,F.B-.5);
    const FVector Pos=F.bX?FVector(F.C,3.0,Mid):FVector(Mid,3.0,F.C);
    Decal(Streak,Pos,FRotator(0,F.Yaw,90),FVector(6,R.FRandRange(45.f,70.f),Wd*50),R.FRandRange(.55f,1.f));
    At+=Wd*R.FRandRange(.75f,1.05f);
   }
 }
 // Ground integration (Tom 4 Nov): splash dirt up the outside plinth and wind-blown dust on the ground
 // along every facade, so the wing sits in the desert instead of on it. Ground is site y -0.576.
 {
  struct FFoot{bool bX;double C,A,B;double Yaw;int Out;};
  const FFoot Feet[]={{false,Z0,X0,X1,90.,-1},{false,Z1,X0,X1,-90.,1},{true,X1,Z0,Z1,180.,1},{true,X0,Z0,Z1,0.,-1}};
  for(const FFoot& F:Feet)
   for(double At=F.A;At<F.B-.1;At+=2.)
   {
    const double Mid=FMath::Min(At+1.,F.B-1.),Half=FMath::Min(100.,(F.B-F.A)*50.);
    const FVector Wall=F.bX?FVector(F.C,-.576+.32,Mid):FVector(Mid,-.576+.32,F.C);
    Decal(Base,Wall,FRotator(0,F.Yaw,90),FVector(5,32,Half),.95f);
    const FVector Ground=F.bX?FVector(F.C+F.Out*.55,-.576,Mid):FVector(Mid,-.576,F.C+F.Out*.55);
    Decal(Dust,Ground,FRotator(-90,F.Yaw+180,90),FVector(12,55,Half),.9f);
   }
 }
 UE_LOG(LogTemp, Display, TEXT("S47 SARO EastWingGrime bound %d/%d"), BoundCount, Count);
 UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing grime: %d deferred decals (wall bases, floor dust, jamb scuffs, run-off)"),Count);
}

void FS47EastWing::Build()
{
 if(BuildDetailed())
 {
  // Cool-white 4500 K tubes, one rect light per fixture (fixtures listed in S47EastWingProps Layout).
  const FLinearColor Tube=FLinearColor::MakeFromColorTemperature(4500.f);
  struct FFix{const TCHAR* Name;double X,Z,Yaw;float Lumens;};
  static const FFix Fixtures[]={{TEXT("Lab"),23.4,-.7,0,68},{TEXT("Lab2"),23.4,2.6,0,68},{TEXT("Store"),28.75,-2.1,90,56},
   {TEXT("Cal"),28.85,3.1,90,56},{TEXT("Garage"),35.4,.1,0,75},{TEXT("Garage2"),35.4,-3.2,0,75},{TEXT("Garage3"),35.4,3.4,0,75}};
  for(const FFix& F:Fixtures)Light(F.Name,FVector(F.X,3.16,F.Z),F.Lumens,Tube,F.Yaw);
  {
   // ATMOS2: the lab's shaped beam, a hand under the first tube, straight down (off until s47.eastwing.Beam)
   USpotLightComponent* B=NewObject<USpotLightComponent>(M->Web,TEXT("EastWingBeam_Lab"));
   B->SetMobility(EComponentMobility::Movable);B->SetIntensityUnits(ELightUnits::Candelas);B->SetIntensity(0);B->SetLightColor(Tube);
   B->SetOuterConeAngle(16);B->SetInnerConeAngle(9);B->SetAttenuationRadius(800);B->SetSourceRadius(4);
   B->SetCastShadows(true);B->SetCastVolumetricShadow(true);B->SetVolumetricScatteringIntensity(.8f);B->SetVisibility(false);
   B->SetupAttachment(M->Web->GetRootComponent());B->RegisterComponent();
   B->SetWorldLocationAndRotation(S47Three::ToUE(FVector(23.4,3.0,-.7)),FRotator(-90,0,0));
   Parts.Add(B);LabBeam=B;
  }
  Grime();
  // Reference pass: faint interior haze so sun through blinds/doors and the tubes read as shafts
  // (the global height fog already renders volumetric fog). One volume per room, scaled ellipsoid.
  {
   struct FHaze{const TCHAR* Name;double X0,X1,Z0,Z1;};
   const FHaze Haze[]={{TEXT("Lab"),20.85,25.925,-5.25,5.25},{TEXT("Store"),26.075,31.525,-5.25,.425},
    {TEXT("Cal"),26.075,31.525,.575,5.25},{TEXT("Garage"),31.675,38.35,-5.25,5.25}};
   for(const FHaze& Hz:Haze)
   {
    ULocalFogVolumeComponent* F=NewObject<ULocalFogVolumeComponent>(M->Web,*FString::Printf(TEXT("EastWingHaze_%s"),Hz.Name));
    F->SetupAttachment(M->Web->GetRootComponent());F->RegisterComponent();
    F->SetWorldLocation(S47Three::ToUE(FVector((Hz.X0+Hz.X1)*.5,1.6,(Hz.Z0+Hz.Z1)*.5)));
    // Unit volume radius is 500 cm; oversize a little so corners keep some haze.
    // FOG4-20261119: a local fog volume must be scaled alike on every axis (Epic; the shader keeps one scale). The lab's is a sphere of
    // the room's half width (oversized a little, as before), its falloff scaled with it so the air at the ceiling is as thin as it was.
    // (The store's, calibration's and garage's are left as they were: not looked at in this round.)
    const bool bLab=FCString::Strcmp(Hz.Name,TEXT("Lab"))==0;
    const double Wide=(Hz.X1-Hz.X0)*.12;
    F->SetWorldScale3D(bLab?FVector(Wide):FVector((Hz.X1-Hz.X0)*.12,(Hz.Z1-Hz.Z0)*.12,.42));
    F->SetRadialFogExtinction(.35f);F->SetHeightFogExtinction(.15f);F->SetHeightFogFalloff(bLab?float(400.*Wide/.42):400.f);
    F->SetFogAlbedo(FLinearColor(.85f,.8f,.7f));F->SetFogPhaseG(.55f);
    Parts.Add(F);if(bLab)LabFog=F;
   }
  }
  Walls();return;
 }
 AS47Web* W=M->Web;
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 auto Mat=[W,Base](uint32 Color,float Rough=.85f,float Metal=0.f)->UMaterialInterface*
 {
  UMaterialInstanceDynamic* I=UMaterialInstanceDynamic::Create(Base,W);
  I->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Color));I->SetScalarParameterValue(TEXT("NativeLighting"),1);
  I->SetScalarParameterValue(TEXT("Roughness"),Rough);I->SetScalarParameterValue(TEXT("Metalness"),Metal);I->SetScalarParameterValue(TEXT("EmissivePower"),0);return I;
 };
 UMaterialInterface *Stucco=Mat(0xc9bba0),*Masonry=Mat(0xd8cdb2),*Floor=Mat(0x8a8478,.7f),*Garage=Mat(0x7b776f,.6f),*Ceiling=Mat(0xb9b3a4),*Plinth=Mat(0x8f8576),*Door=Mat(0x3e5a4c,.5f),*Sign=Mat(0x324238,.6f),*Yellow=Mat(0xd6a51c,.6f);
 // Exterior shell: each wall split round its openings. Exterior skin stucco, inner face block.
 auto Wall=[&](const TCHAR* Name,bool bAlongX,double Fixed,double A,double B,const TArray<FGap>& Gaps,double Inward)
 {
  TArray<FGap> G=Gaps;G.Sort([](const FGap& L,const FGap& R){return L.A<R.A;});
  double At=A;int32 I=0;
  auto Piece=[&](double S0,double S1,double Y0,double Y1)
  {
   if(S1-S0<1e-3||Y1-Y0<1e-3)return;
   const double F0=FMath::Min(Fixed,Fixed+Inward),F1=FMath::Max(Fixed,Fixed+Inward);
   const FVector Mn=bAlongX?FVector(S0,Y0,F0):FVector(F0,Y0,S0),Mx=bAlongX?FVector(S1,Y1,F1):FVector(F1,Y1,S1);
   Block(FString::Printf(TEXT("%s_%d"),Name,I++),Mn,Mx,Stucco);
  };
  for(const FGap& Gap:G){Piece(At,Gap.A,0,H);Piece(Gap.A,Gap.B,Gap.Y1,H);Piece(Gap.A,Gap.B,0,Gap.Y0);At=Gap.B;}
  Piece(At,B,0,H);
 };
 TArray<FGap> S(SouthGaps,UE_ARRAY_COUNT(SouthGaps)),N(NorthGaps,UE_ARRAY_COUNT(NorthGaps)),None;
 Wall(TEXT("South"),true,Z1,X0,X1,S,-T);Wall(TEXT("North"),true,Z0,X0,X1,N,T);
 Wall(TEXT("West"),false,X0,Z0,Z1,None,T);Wall(TEXT("East"),false,X1,Z0,Z1,None,-T);
 // Plinth band round the base (the old shell stood on a 0.6 m plinth down to the ground).
 Block(TEXT("PlinthS"),FVector(X0,-.6,Z1-.02),FVector(X1,0,Z1+.06),Plinth);Block(TEXT("PlinthN"),FVector(X0,-.6,Z0-.06),FVector(X1,0,Z0+.02),Plinth);
 Block(TEXT("PlinthW"),FVector(X0-.06,-.6,Z0),FVector(X0+.02,0,Z1),Plinth);Block(TEXT("PlinthE"),FVector(X1-.02,-.6,Z0),FVector(X1+.06,0,Z1),Plinth);
 // Floors and ceiling.
 Block(TEXT("Floor"),FVector(X0+T,-.08,Z0+T),FVector(GarageX,0,Z1-T),Floor,false);
 Block(TEXT("GarageFloor"),FVector(GarageX,-.08,Z0+T),FVector(X1-T,0,Z1-T),Garage,false);
 Block(TEXT("Ceiling"),FVector(X0+T,Ceil,Z0+T),FVector(X1-T,Ceil+.06,Z1-T),Ceiling);
 // Interior partitions with doors: lab | middle, middle | garage, storage over calibration.
 const double P=.15;
 Block(TEXT("LabWallA"),FVector(LabX-P*.5,0,Z0+T),FVector(LabX+P*.5,Ceil,2.4),Masonry);
 Block(TEXT("LabWallB"),FVector(LabX-P*.5,0,3.4),FVector(LabX+P*.5,Ceil,Z1-T),Masonry);
 Block(TEXT("LabWallHead"),FVector(LabX-P*.5,2.15,2.4),FVector(LabX+P*.5,Ceil,3.4),Masonry);
 Block(TEXT("GarWallA"),FVector(GarageX-P*.5,0,Z0+T),FVector(GarageX+P*.5,Ceil,-3.0),Masonry);
 Block(TEXT("GarWallB"),FVector(GarageX-P*.5,0,-2.0),FVector(GarageX+P*.5,Ceil,2.9),Masonry);
 Block(TEXT("GarWallC"),FVector(GarageX-P*.5,0,3.9),FVector(GarageX+P*.5,Ceil,Z1-T),Masonry);
 Block(TEXT("GarWallHead1"),FVector(GarageX-P*.5,2.15,-3.0),FVector(GarageX+P*.5,Ceil,-2.0),Masonry);
 Block(TEXT("GarWallHead2"),FVector(GarageX-P*.5,2.15,2.9),FVector(GarageX+P*.5,Ceil,3.9),Masonry);
 Block(TEXT("StoreWallA"),FVector(LabX,0,StoreZ-P*.5),FVector(28.3,Ceil,StoreZ+P*.5),Masonry);
 Block(TEXT("StoreWallB"),FVector(29.3,0,StoreZ-P*.5),FVector(GarageX,Ceil,StoreZ+P*.5),Masonry);
 Block(TEXT("StoreWallHead"),FVector(28.3,2.15,StoreZ-P*.5),FVector(29.3,Ceil,StoreZ+P*.5),Masonry);
 // South facade: the retained SARO sign as a dark green board, personnel door, roll-up door, apron and ramps.
 Block(TEXT("SignBoard"),FVector(23.4,1.05,Z1),FVector(30.4,2.75,Z1+.08),Sign);
 // Keep an open leaf in Freeform and a visibly closed leaf in Story; custom wall locks follow mode.
 Block(TEXT("DoorClosed"),FVector(21.35,0,Z1-.06),FVector(22.35,2.12,Z1-.02),Door);
 Block(TEXT("DoorOpen"),FVector(21.30,0,Z1-1.02),FVector(21.35,2.12,Z1-.02),Door);
 Block(TEXT("GarageClosed"),FVector(33.2,0,Z1-.06),FVector(37.6,3.0,Z1-.02),Door);
 Block(TEXT("Awning"),FVector(21.0,2.35,Z1),FVector(22.7,2.42,Z1+.9),Door);
 Block(TEXT("RollUpHead"),FVector(33.1,3.0,Z1-.02),FVector(37.7,3.35,Z1+.25),Plinth);
 Block(TEXT("Apron"),FVector(32.6,-.6,Z1),FVector(38.2,-.02,Z1+5.0),Garage,false);
 Block(TEXT("DoorStep"),FVector(20.9,-.6,Z1),FVector(22.8,-.02,Z1+1.6),Garage,false);
 for(const double X:{32.7,38.1})Block(FString::Printf(TEXT("Bollard%.0f"),X*10),FVector(X-.09,-.58,Z1+.12),FVector(X+.09,.55,Z1+.3),Yellow);
 // Garage floor lines.
 for(const double X:{33.6,37.2})Block(FString::Printf(TEXT("Line%.0f"),X*10),FVector(X-.05,0,Z0+1.0),FVector(X+.05,.005,Z1-T),Yellow,false);
 // Blockout light per room (fluorescent white); replaced by fixtures in the detail pass.
 const FLinearColor Tube(1.f,.95f,.86f);
 Light(TEXT("Lab"),FVector(23.4,3.12,-.7),350,Tube);Light(TEXT("Store"),FVector(28.75,3.12,-2.1),250,Tube);
 Light(TEXT("Cal"),FVector(28.85,3.12,3.1),250,Tube);Light(TEXT("Garage"),FVector(35.4,3.12,.1),400,Tube);
 Walls();
}

void FS47EastWing::Walls()
{
 // Walking: the wing stops being an excluded block of open land; its floor is y 0 with ramps
 // down to the apron (-0.58) at the personnel door and the roll-up door; walls collide.
 const int32 Removed=M->World->RemoveLandOut(TEXT("saro"),20.2,39.0,-5.9,5.9);
 UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing opened to walking (%d exclusion zone removed)"),Removed);
 // The E driveway meets the sill at grade. Do not make walkers descend
 // through the visible road. The original station still needs its ramp.
 if (S47CountyMap::IsCountyE(M->Web->GetWorld()))
  AS47Props::AddFloor(33.2,37.6,Z1,Z1+.4,0,0,TEXT("z"),true);
 else AS47Props::AddFloor(33.2,37.6,Z1,Z1+4.0,0,-.576,TEXT("z"),true);
 // Personnel and service doors have concrete steps (Shell/layout.py steps()): 0.45 m landing at floor
 // level, then a 0.60 m flight of three 0.192 m risers; the walk plane slopes over the flight.
 AS47Props::AddFloor(21.0,22.7,Z1,Z1+.45,0,0,TEXT("z"),true);
 AS47Props::AddFloor(21.0,22.7,Z1+.45,Z1+1.05,0,-.576,TEXT("z"),true);
 AS47Props::AddFloor(X0,X1,Z0,Z1,0,0,TEXT("x"),false);             // floor inside
 TArray<FS47Rect>& C=M->Web->CollidersMutable(TEXT("saro"));
 auto R=[&C](double A,double B,double D,double E,const TCHAR* Id){C.Add({A,B,D,E,FString(TEXT("eastwing:"))+Id,true});};
 // South: west of door, between door and roll-up, east of roll-up. North and gables solid.
 R(X0,21.3,Z1-T,Z1,TEXT("s0"));R(22.4,33.2,Z1-T,Z1,TEXT("s1"));R(37.6,X1,Z1-T,Z1,TEXT("s2"));
 R(X0,X1,Z0,Z0+T,TEXT("n"));R(X0,X0+T,Z0,Z1,TEXT("w"));
 if(NativeDoors.Num()==3)
 {
  R(X1-T,X1,Z0,1.2,TEXT("e0"));R(X1-T,X1,2.3,Z1,TEXT("e1"));R(X1-T,X1,1.2,2.3,TEXT("lock-service"));
  AS47Props::AddFloor(X1,X1+.45,1.,2.5,0,0,TEXT("x"),true);
  AS47Props::AddFloor(X1+.45,X1+1.05,1.,2.5,0,-.576,TEXT("x"),true);
 }
 else R(X1-T,X1,Z0,Z1,TEXT("e"));
 R(LabX-.08,LabX+.08,Z0,2.4,TEXT("lab0"));R(LabX-.08,LabX+.08,3.4,Z1,TEXT("lab1"));
 R(GarageX-.08,GarageX+.08,Z0,-3.0,TEXT("g0"));R(GarageX-.08,GarageX+.08,-2.0,2.9,TEXT("g1"));R(GarageX-.08,GarageX+.08,3.9,Z1,TEXT("g2"));
 R(LabX,28.3,StoreZ-.08,StoreZ+.08,TEXT("st0"));R(29.3,GarageX,StoreZ-.08,StoreZ+.08,TEXT("st1"));
 R(21.3,22.4,Z1-T,Z1,TEXT("lock-personnel"));R(33.2,37.6,Z1-T,Z1,TEXT("lock-garage"));
 for(auto& Rect:C)if(Rect.Id.StartsWith(TEXT("eastwing:lock-")))Rect.bEnabled=!M->IsFreeform();
}

// FOG5-20261119: the lab beam and the lab's pocket as they are now, one line for a picture's log (S47AtmosViews). The overlap is the length
// of the beam's axis (from the spot down to the floor or its reach) that lies inside the pocket's sphere.
float FS47EastWing::LabMood(){return LabMoodAmount;}
bool FS47EastWing::OwnsLabFogDensity(){return CvLabHaze.GetValueOnAnyThread()==1||CvLabRadial.GetValueOnAnyThread()>0.f;}

FString FS47EastWing::LabFogState(const FVector& EyeUE) const
{
 const USpotLightComponent* B=LabBeam.Get();const ULocalFogVolumeComponent* F=LabFog.Get();
 const URectLightComponent* T0=Tubes.Num()?Tubes[0].Get():nullptr;const URectLightComponent* T1=Tubes.Num()>1?Tubes[1].Get():nullptr;
 const float K=LabTubeK;
 FString Out=FString::Printf(TEXT("shown=%d K=%.3f mood=%.2f tube0 vis=%d lm=%.1f scatter=%.2f tube1 vis=%d lm=%.1f"),bShown?1:0,K,LabMoodAmount,T0&&T0->IsVisible()?1:0,T0?T0->Intensity:-1.f,T0?T0->VolumetricScatteringIntensity:-1.f,T1&&T1->IsVisible()?1:0,T1?T1->Intensity:-1.f);
 if(B)
 {
  const FVector P=B->GetComponentLocation(),D=B->GetForwardVector();
  Out+=FString::Printf(TEXT(" | beam vis=%d cd=%.1f scatter=%.2f cone=%.0f/%.0f reach=%.0f cm pos=%.0f,%.0f,%.0f dir=%.2f,%.2f,%.2f volshadow=%d eye-dist=%.2f m"),B->IsVisible()?1:0,B->Intensity,B->VolumetricScatteringIntensity,
   B->InnerConeAngle,B->OuterConeAngle,B->AttenuationRadius,P.X,P.Y,P.Z,D.X,D.Y,D.Z,B->bCastVolumetricShadow?1:0,FVector::Dist(P,EyeUE)/100.);
 }
 else Out+=TEXT(" | beam none");
 if(F)
 {
  const FVector C=F->GetComponentLocation(),Sc=F->GetComponentScale();const double R=500.*Sc.X;const double De=FVector::Dist(C,EyeUE);
  Out+=FString::Printf(TEXT(" | fog vis=%d pos=%.0f,%.0f,%.0f scale=%.3f,%.3f,%.3f radius=%.0f cm radial=%.3f height=%.3f falloff=%.0f offset=%.0f g=%.2f glow=%.3f,%.3f,%.3f eye-centre=%.2f m eye-inside=%d eye-to-edge=%.2f m"),F->IsVisible()?1:0,C.X,C.Y,C.Z,Sc.X,Sc.Y,Sc.Z,R,
   F->RadialFogExtinction,F->HeightFogExtinction,F->HeightFogFalloff,F->HeightFogOffset,F->FogPhaseG,F->FogEmissive.R,F->FogEmissive.G,F->FogEmissive.B,De/100.,De<R?1:0,FMath::Max(0.,De-R)/100.);
  if(B)
  {
   const FVector P=B->GetComponentLocation(),D=B->GetForwardVector().GetSafeNormal();
   const double Len=D.Z<-1e-3?FMath::Min(double(B->AttenuationRadius),P.Z/-D.Z):double(B->AttenuationRadius); // (down to the floor, UE z 0)
   const FVector Rel=P-C;const double Bq=FVector::DotProduct(Rel,D),Cq=Rel.SizeSquared()-R*R,Disc=Bq*Bq-Cq;
   double In=0.;
   if(Disc>0.){const double Rt=FMath::Sqrt(Disc);In=FMath::Max(0.,FMath::Min(Len,-Bq+Rt)-FMath::Max(0.,-Bq-Rt));}
   Out+=FString::Printf(TEXT(" | axis %.2f m, in fog %.2f m, axis-to-centre %.2f m"),Len/100.,In/100.,FMath::Sqrt(FMath::Max(0.,Rel.SizeSquared()-Bq*Bq))/100.);
  }
 }
 else Out+=TEXT(" | fog none");
 return Out;
}

void FS47EastWing::SyncGrimeVisibility()
{
 if(!bBuilt||!M||!M->Web)return;
 const bool Shown=M->Web->Area()==TEXT("saro");
 // Only decals change here. The ticker owns the power, haze and door states.
 for(const auto& P:Parts)
  if(auto* D=Cast<UDecalComponent>(P.Get()))
   if(!M->Web->SaroLayer||!M->Web->SaroLayer->SetDecalVisible(D,Shown))D->SetVisibility(Shown,false);
}

bool FS47EastWing::Step(float Dt)
{
 if(!bBuilt&&M&&M->Web&&M->Web->IsLoaded()&&M->World)Init();
 if(M&&M->Web&&M->Web->IsLoaded())S47MesaRock::Step(M->Web,Dt); // distant mesas (independent of the wing)
 if(bBuilt&&M&&M->Web)
 {
  // Not adopted into the exported hierarchy: shown only while SARO is the loaded area.
  const bool Shown=M->Web->Area()==TEXT("saro");
  if(Shown!=bShown)
  {
   bShown=Shown;
   for(const auto& P:Parts)if(USceneComponent* C=P.Get())
   {
    if(auto* D=Cast<UDecalComponent>(C); D && M->Web->SaroLayer && M->Web->SaroLayer->SetDecalVisible(D,Shown))continue;
    C->SetVisibility(Shown,true);
   }
  }
  const bool Free=M->IsFreeform();
  const bool Powered=Free?(M->Freeform&&M->Freeform->HasPowerForReactiveLight()):(M->Story&&M->Story->bPowered);
  DoorControls();LeafControls();TubeSwitchControls();GarageSwitchControls();StepDoor(Dt,Free,Powered);
  // PT160-DARK-20261121: the test lab lit at night for one in it (s47.eastwing.LabNightLight)
  if(Free&&bTubeSwitch&&M->Player&&M->Freeform)
  {
   const FBox2D Lab=Room(0);
   const bool bIn=Shown&&M->Mode==US47Main::EMode::Play&&Lab.IsInside(FVector2D(M->Player->Pos.X,M->Player->Pos.Z))&&M->Player->FloorY<2.;
   if(!bIn)bLabHeldOff=false;
   const double Hour=FMath::Fmod(FMath::Fmod(M->Freeform->Clock(),86400.)+86400.,86400.)/3600.;
   if(LabAutoOn(CvLabNightLight.GetValueOnGameThread()!=0,Free,Powered,bIn,Hour>=18.||Hour<7.,bTubesOn,bLabHeldOff))
   {
    bTubesOn=true;
    if(M->Audio){FS47Sound S;S.At=S47Three::ToUE(FVector(22.9,1.3,Z1-T));S.Gain=.45f;M->Audio->Sfx(M->Audio->Or(TEXT("small_switch"),TEXT("switch")),S);}
    if(M->UI)M->UI->Toast(TEXT("You find the switch inside the lab door: the tubes flicker on."),3);
    UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing lab tubes on for one in the lab at night (hour %.2f, %s)"),Hour,bLabWasIn?TEXT("power back"):TEXT("came in"));
    M->RequestAutosave();
   }
   bLabWasIn=bIn;
  }
  for(int32 I=0;I<2;++I)LeafAmount[I]=FMath::FInterpConstantTo(LeafAmount[I],Free&&LeafOpen[I]?1.:0.,double(Dt),2.5);
  // Tubes strike on / die off individually (S47TubeFlicker); the diffuser glow follows their mean.
  {
   const double Now=M->Web->GetWorld()?M->Web->GetWorld()->GetTimeSeconds():0.;
   const float Target=TubeTarget(Shown,Free,Powered);float Sum=0;int32 N=0;
   // FOG6: the mood's amount, 0..1 over two seconds: asked for, Freeform, and night by Freeform's clock (as S47FarmNight has night)
   {
    const double Hour=Free&&M->Freeform?FMath::Fmod(M->Freeform->Clock(),86400.)/3600.:12.;
    const bool bWant=CvLabMood.GetValueOnGameThread()!=0&&Free&&(Hour>=18.75||Hour<6.25);
    LabMoodAmount=FMath::FInterpConstantTo(LabMoodAmount,bWant?1.f:0.f,Dt,.5f);
   }
   const float Mood=LabMoodAmount;
   TubeKNow.SetNumZeroed(Tubes.Num());
   for(int32 I=0;I<Tubes.Num();++I)if(URectLightComponent* L=Tubes[I].Get())
   {const float K=TubeFlicker[I].Apply(Now,CvTubesTest.GetValueOnGameThread()!=0&&Shown?1.f:TubeTarget(Shown,Free,Powered,TubeGarage.IsValidIndex(I)&&TubeGarage[I]),uint32(I+11)); /* PLAYTEST-20261115: the garage's own switch */if(I==0)LabTubeK=Shown?K:0.f;if(TubeKNow.IsValidIndex(I))TubeKNow[I]=K;
    // FOG6: the lab's two tubes drawn lower in the mood; K itself, and with it the beam, the diffusers and the sums, as before
    const float Drawn=I<2&&Mood>0.f?FMath::Lerp(1.f,FMath::Clamp((I==0?CvLabMoodTubeA:CvLabMoodTubeB).GetValueOnGameThread(),0.f,1.f),Mood):1.f;
    L->SetIntensity(TubeLumens[I]*K*Drawn);L->SetVisibility(Shown&&K*Drawn>1e-4f);Sum+=K;++N;
    // ATMOS-20261119: the scattering step (the lab's two tubes are the first two fixtures)
    // (-1: not touched here at all, so the night haze's beam pass can hold the tubes at 0)
    const float Step=CvTubeScatter.GetValueOnGameThread();const float Want=I<2?FMath::Clamp(Step,0.f,4.f):0.f;
    if(Step>=0.f&&!FMath::IsNearlyEqual(L->VolumetricScatteringIntensity,Want))L->SetVolumetricScatteringIntensity(Want);
    // (FOG6: in the mood the lab tubes do not light the air, only the beam does; given back as Unreal's 1 after)
    else if(Step<0.f&&I<2){const bool bHold=Mood>0.f;if(bHold&&L->VolumetricScatteringIntensity!=0.f){L->SetVolumetricScatteringIntensity(0.f);bMoodScatter=true;}else if(!bHold&&bMoodScatter&&I==1){for(int32 J=0;J<2;++J)if(URectLightComponent* Tb=Tubes.IsValidIndex(J)?Tubes[J].Get():nullptr)Tb->SetVolumetricScatteringIntensity(1.f);bMoodScatter=false;}}}
   // EASTWING-SOUND-20261120: the wing as it sounds from where the player stands (each tube's hum at its K)
   if(M->Audio)
   {
    if(!Sound)Sound=MakeUnique<FS47EastWingSound>();
    FS47EastWingSound::FIn In;In.bShown=Shown&&M->Mode==US47Main::EMode::Play;In.bPowered=Powered;In.Now=Now;In.Leaf[0]=LeafAmount[0];In.Leaf[1]=LeafAmount[1];In.Door=DoorOpen;
    In.Room=RoomOfPlayer();if(M->Player)In.Eye=M->Player->Pos+FVector(0,1.6,0);
    {const double Hour=Free&&M->Freeform?FMath::Fmod(M->Freeform->Clock(),86400.)/3600.:12.;In.bNight=Free&&(Hour>=20.||Hour<6.);}
    In.TubeK=TubeKNow;for(const auto& Tb:Tubes)In.TubeAt.Add(Tb.IsValid()?S47Three::ToThree(Tb->GetComponentLocation()):FVector::ZeroVector);
    Sound->Step(M->Audio,In);
   }
   if(USpotLightComponent* B=LabBeam.Get())
   {
    // ATMOS2: the lab beam follows the first tube (the lab's own switch and power), when asked for
    // (FOG6: from the tube's level K, not from its drawn lumens, which the mood lowers; the mood brings its own candela and cone)
    const float K=LabTubeK>1e-4f?LabTubeK:0.f;
    const float Cd=FMath::Lerp(CvBeam.GetValueOnGameThread()!=0?FMath::Max(0.f,CvBeamCd.GetValueOnGameThread()):0.f,FMath::Max(0.f,CvLabMoodCd.GetValueOnGameThread()),Mood);
    const bool bOn=Cd>0.f&&Shown&&K>1e-3f;
    if(B->IsVisible()!=bOn)B->SetVisibility(bOn);
    const float Cone=FMath::Lerp(16.f,FMath::Clamp(CvLabMoodCone.GetValueOnGameThread(),8.f,40.f),Mood);
    if(!FMath::IsNearlyEqual(B->OuterConeAngle,Cone,.01f)){B->SetOuterConeAngle(Cone);B->SetInnerConeAngle(Cone*9.f/16.f);}
    if(bOn){B->SetIntensity(Cd*K);const float Sc=FMath::Lerp(CvBeamScatter.GetValueOnGameThread(),CvLabMoodScatter.GetValueOnGameThread(),Mood);if(!FMath::IsNearlyEqual(B->VolumetricScatteringIntensity,Sc))B->SetVolumetricScatteringIntensity(Sc);}
   }
   {
    // ATMOS-20261119: the lab's haze pocket, as built or the recipe's thinner sphere (s47.eastwing.LabHaze)
    const int32 Haze=CvLabHaze.GetValueOnGameThread();
    if(ULocalFogVolumeComponent* F=LabFog.Get())
    {
     if(Haze!=LabHazeShown)
     {
      LabHazeShown=Haze;
      const bool bThin=Haze==1;
      // FOG5: the thin sphere stood at 22.6/2.2, 3.0 m from the beam's axis with a radius of 2.75 m: the beam never crossed it. Now
      // halfway between there and the beam (1.55 m from the axis, all 3 m of the beam inside).
      F->SetWorldLocation(S47Three::ToUE(bThin?FVector(23.0,1.6,.8):FVector((20.85+25.925)*.5,1.6,0.)));
      // (FOG4: both spheres alike on every axis; as built, the room's half width with the falloff scaled to keep the ceiling as thin)
      F->SetWorldScale3D(bThin?FVector(.55):FVector((25.925-20.85)*.12));F->SetHeightFogFalloff(bThin?400.f:float(400.*(25.925-20.85)*.12/.42));
     }
     // FOG5: the density (the steps' own, else the pocket's) and -1's none, looked at every frame: the area's show/hide above sets every part
     // The radial extinction is the yard haze's by default (S47FarmNight writes .35 and its glow's extra on every EastWingHaze_ each
     // frame, which also wrote over the thin pocket's .18 in FOG4); it is this file's only while OwnsLabFogDensity, and given back after.
     const bool bThin=Haze==1;const float Rad=CvLabRadial.GetValueOnGameThread(),Hgt=CvLabHeight.GetValueOnGameThread();
     const float WantRad=Rad>0.f?Rad:bThin?.18f:.35f,WantHgt=Hgt>0.f?Hgt:bThin?.08f:.15f;
     const bool bOwn=OwnsLabFogDensity();
     if((bOwn||bLabFogOwned)&&!FMath::IsNearlyEqual(F->RadialFogExtinction,WantRad))F->SetRadialFogExtinction(WantRad);
     bLabFogOwned=bOwn;
     if(!FMath::IsNearlyEqual(F->HeightFogExtinction,WantHgt))F->SetHeightFogExtinction(WantHgt);
     const bool bFog=Shown&&Haze>=0;
     if(F->IsVisible()!=bFog)F->SetVisibility(bFog);
    }
   }
   // FOG4: the local fog's start distance while inside the wing (s47.eastwing.LabStart)
   const float Asked=CvLabStart.GetValueOnGameThread(), Want=Asked>0.f?Asked:Mood>0.f?150.f:0.f;
   const FS47Taken* Tk=M->Freeform?M->Freeform->Taken.Get():nullptr;
   const bool bIn=Want>0.f&&Shown&&M->Player&&!FS47OutsideLight::AnyShown()&&M->Player->Pos.X>X0&&M->Player->Pos.X<X1&&M->Player->Pos.Z>Z0&&M->Player->Pos.Z<Z1&&(!Tk||Tk->Indoors());
   static IConsoleVariable* LabStartCv=nullptr; if(!LabStartCv)LabStartCv=IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance")); // PLAY-1127-D: looked up once, not every frame
   if(S47Atmos::StartOwnerOn())
   {
    if(bIn)S47Atmos::ClaimStart(TEXT("East Wing lab"),FMath::Max(100.f,Want),this);
    else S47Atmos::ReleaseStart(TEXT("East Wing lab"),this);
   }
   else if(IConsoleVariable* Sd=LabStartCv)
   {
    FStartHold& Hd=LabStartHold;
    if(bIn)
    {
     if(!Hd.bHeld){Hd.bHeld=true;Hd.Was=Sd->GetFloat();}
     Hd.Set=FMath::Max(100.f,Want);
     if(!FMath::IsNearlyEqual(Sd->GetFloat(),Hd.Set))Sd->Set(Hd.Set,ECVF_SetByGameOverride);
    }
    else if(Hd.bHeld)
    {
     // Given back only if it is still ours; out in the yard the yard's own hold (S47FarmNight) takes it at its next look, so a value equal
     // to the yard's is left to it there.
     Hd.bHeld=false;
     static const IConsoleVariable* Yard=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.haze.Start"));
     const bool bYards=Tk&&!Tk->Indoors()&&Yard&&FMath::IsNearlyEqual(Sd->GetFloat(),Yard->GetFloat());
     // (FOG6: let go while still indoors, the value goes back to the engine's own, not to a yard's 150 that was held on the way in)
     if(FMath::IsNearlyEqual(Sd->GetFloat(),Hd.Set)&&!bYards)Sd->Set(Tk&&Tk->Indoors()?FMath::Max(Hd.Was,1000.f):Hd.Was,ECVF_SetByGameOverride);
    }
   }
   if(USceneComponent* Lv=TubeLever.Get()){const FVector Rest=S47Three::ToUE(FVector(22.9,bTubesOn?1.325:1.275,Z1-T-.031));if(!Lv->GetComponentLocation().Equals(Rest,.01))Lv->SetWorldLocation(Rest);} // lever up = on
   // the levers' locators: FS47RoomLights' rule at SARO (lit while their tubes are switched off, unless the story's dark)
   const bool StoryDark=M->Story&&M->Story->bDark;
   if(UMaterialInstanceDynamic* G=TubeGlow.Get())G->SetScalarParameterValue(TEXT("EmissivePower"),SwitchGlows(Shown,Free,StoryDark,bTubesOn)?SwitchGlowPower:0.f);
   if(UMaterialInstanceDynamic* G=GarageGlow.Get())G->SetScalarParameterValue(TEXT("EmissivePower"),SwitchGlows(Shown,Free,StoryDark,bGarageTubesOn)?SwitchGlowPower:0.f);
   if(USceneComponent* Lv=GarageLever.Get()){const FVector Rest=S47Three::ToUE(FVector(GarageSwitchX,GarageSwitchY+(bGarageTubesOn?.025:-.025),Z1-T-.031));if(!Lv->GetComponentLocation().Equals(Rest,.01))Lv->SetWorldLocation(Rest);}
   if(PropsHelper){PropsHelper->SetLevel(N?Sum/N:Target);if(Shown)PropsHelper->UpdateCalendar(M);}
  }
  for(const auto& P:Parts)if(USceneComponent* C=P.Get())
  {
   if(Cast<ULocalLightComponent>(C))continue; // tubes handled above
   const FString Name=C->GetName();
   const bool Open=Name==TEXT("EastWing_DoorOpen"),Closed=Name==TEXT("EastWing_DoorClosed")||Name==TEXT("EastWing_GarageClosed");
   if(Open||Closed)
   {
    const bool Visible=Shown&&(Open?Free:!Free);C->SetVisibility(Visible);
    if(UStaticMeshComponent* Mesh=Cast<UStaticMeshComponent>(C)){Mesh->SetCollisionEnabled(Visible?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);Mesh->SetCastShadow(Visible);}
   }
  }
  const bool bDoorFit=CvDoorFit.GetValueOnGameThread()!=0;
  // (hidden in game, not by visibility: the area's show and hide above sets every part's visibility)
  if(DoorFitShown!=int32(bDoorFit)){DoorFitShown=int32(bDoorFit);for(const auto& Fp:DoorFitParts)if(UStaticMeshComponent* Fc=Fp.Get())Fc->SetHiddenInGame(!bDoorFit);}
  for(int32 I=0;I<NativeDoors.Num();++I)if(UStaticMeshComponent* C=NativeDoors[I].Get())
  {
   FVector At=I==0?FVector(21.3,0,5.5):I==1?FVector(35.4,3,5.5):FVector(38.6,0,1.2);
   // The roll-up curtain (I==1) shrinks toward its top pivot as it rolls into the head drum.
   const FQuat Q=I!=1?S47Three::Euler(0,LeafAngle(I==0?0:1,LeafAmount[I==0?0:1]),0):FQuat::Identity;
   FVector Scale=I==1?FVector(1,FMath::Max(.04,1.-.96*DoorOpen),1):FVector::OneVector;
   // DOORFIT-20261124: the leaf to its frame, in the leaf's own frame (the hinge line stays the anchor: about it the leaf still turns)
   if(I!=1&&bDoorFit){Scale=I==0?FVector(EwFitSX,EwFitSY,1):FVector(1,EwFitSY,EwFitSX);At+=Q.RotateVector(I==0?FVector(EwFitDX,EwFitDY,0):FVector(0,EwFitDY,EwFitDX));}
   double Matrix[16];S47Three::Compose(At,Q,Scale,Matrix);C->SetWorldTransform(S47Three::MatToUE(Matrix));
   const bool Blocks=I==1?(!Free||DoorOpen<.9):(!Free||LeafAmount[I==0?0:1]<.85);
   C->SetVisibility(Shown&&(I!=1||DoorOpen<.995));
   // Open leaves remain traceable so either side can close them. Walking uses the doorway rectangles.
   C->SetCollisionEnabled(Shown&&(I!=1||Blocks)?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
  }
  bool LocksChanged=false;
  for(auto& R:M->Web->CollidersMutable(TEXT("saro")))if(R.Id.StartsWith(TEXT("eastwing:lock-")))
  {
   const bool Want=R.Id==TEXT("eastwing:lock-garage")?(!Free||DoorOpen<.85):(!Free||LeafAmount[R.Id==TEXT("eastwing:lock-personnel")?0:1]<.85);
   LocksChanged|=R.bEnabled!=Want;R.bEnabled=Want;
  }
  // T16-10: the walking obstacles are a copy; a door that opens or shuts is not seen by them until they are refreshed.
  if(LocksChanged&&M->World)M->World->RefreshWingObstacles();
  DoorTest();
 }
 DriveTest();
 if(FParse::Param(FCommandLine::Get(),TEXT("S47DoorFitShots")))return DoorFitShots(); // DOORFIT-20261124
 // Developer views (-S47EastWingShots): exterior and each room, then exit.
 const bool bFrameShots=FParse::Param(FCommandLine::Get(),TEXT("S47FrameFlickerShots"));
 if((!bFrameShots&&!FParse::Param(FCommandLine::Get(),TEXT("S47EastWingShots")))||!M||!M->Player||!bBuilt||S47Startup::Blocking()||M->Mode!=US47Main::EMode::Play||!M->World||M->World->Area!=TEXT("saro"))return true;
 struct FView{const TCHAR* Name;double X,Z,Yaw,Pitch;};
 static const FView Views[]={
  {TEXT("01-exterior-south"),29.5,19.0,0.,-.04},{TEXT("02-exterior-southwest"),17.5,15.0,-.75,-.03},{TEXT("03-garage-door"),35.4,12.5,0.,-.02},
  {TEXT("04-test-lab"),25.0,1.0,2.87,-.12},{TEXT("05-parts-storage"),27.6,-1.5,-.4,-.08},{TEXT("06-calibration"),28.5,2.0,-2.56,-.12},
  {TEXT("07-garage-in"),35.4,-4.2,PI,-.05},{TEXT("08-garage-out"),35.4,4.6,0.,-.05},{TEXT("09-sample-analysis"),23.5,-1.4,-.12,-.12},{TEXT("10-service-entry"),42.0,1.8,PI/2,-.04},
  {TEXT("11-lab-west"),24.9,.1,PI/2,-.10},{TEXT("12-lab-east"),22.4,-.4,-PI/2,-.02},{TEXT("13-calibration-north"),29.6,4.2,0.,-.04},
  {TEXT("14-storage-west"),29.8,-2.4,PI/2,-.04},{TEXT("15-garage-west"),36.6,1.1,PI/2,-.04},
  {TEXT("16-roof-northeast"),48.0,-14.0,2.23,.04},
  {TEXT("17-garage-receiving"),34.4,-1.6,.9,-.10},
  {TEXT("18-lab-corner-low"),22.2,-3.6,PI*.75,-.35},
  {TEXT("19-parking-access"),10.5,27.0,-.85,-.18},
  {TEXT("20-parking-aisle"),39.0,17.0,1.20,-.22},
  {TEXT("21-parking-surface"),29.0,16.5,0.,-.48},
  {TEXT("22-desert-relief-near"),24.0,24.0,PI,-.62},
  {TEXT("23-desert-relief-grazing"),24.0,24.0,PI,-.12},
  // PT160-DARK-20261121: the generator's box from beside it, from the pad and from the yard; the pad's west and east steps; the lab's cot
  {TEXT("24-gen-box-pocket"),5.9,8.6,PI/4,-.37},{TEXT("25-gen-from-pad"),9.5,9.0,1.275,-.23},{TEXT("26-yard-west-steps"),8.8,10.7,PI/2,-.30},
  {TEXT("27-yard-east-steps"),15.5,8.0,PI/2,-.15},{TEXT("28-lab-cot"),24.0,1.5,2.06,-.25},{TEXT("29-gen-from-yard"),11.5,13.5,.841,-.12}};
 const double Now=FPlatformTime::Seconds();
 if(ShotStage==0)
 {
  int32 Hour=0;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  if(bFrameShots&&(!User.StartsWith(TEXT("/tmp/"))||!M->IsFreeform()||!M->Freeform||!bLeafControls||!bDoorControls||NativeDoors.Num()!=3))
  {UE_LOG(LogS47EastWing,Error,TEXT("S47: frame flicker series requires isolated /tmp profile, Freeform and native doors"));FPlatformMisc::RequestExitWithStatus(false,1);return false;}
  if(FParse::Value(FCommandLine::Get(),TEXT("S47EastWingHour="),Hour)&&Hour>=0&&Hour<24&&User.StartsWith(TEXT("/tmp/")))
  {
   if(M->IsFreeform()&&M->Freeform)
   {
    const double Delta=FMath::Fmod(Hour*3600.-FMath::Fmod(M->Freeform->Clock(),86400.)+86400.,86400.);
    M->Freeform->TestAdvance(Delta);M->Freeform->SetPowerFault(FParse::Param(FCommandLine::Get(),TEXT("S47EastWingPowerOff")));
   }
   else if(M->Story)M->Story->SetClock(Hour*3600.);
   UE_LOG(LogS47EastWing,Display,TEXT("S47: explicit isolated east wing lighting fixture hour=%d powerFault=%d"),Hour,M->Freeform&&M->Freeform->PowerFault());
  }
  if(User.StartsWith(TEXT("/tmp/"))&&FParse::Param(FCommandLine::Get(),TEXT("S47EastWingSampleFixture"))&&M->IsFreeform()&&M->Freeform&&M->Freeform->Field)
  {
   M->Freeform->Field->AddItem(TEXT("fragment"));
   UE_LOG(LogS47EastWing,Display,TEXT("S47: explicit isolated sample-holder visual fixture"));
  }
  ShotAt=Now+6;ShotStage=!bFrameShots&&FParse::Param(FCommandLine::Get(),TEXT("S47GroundReliefShots"))?43:1;
  {int32 From=0;if(!bFrameShots&&FParse::Value(FCommandLine::Get(),TEXT("S47EastWingFrom="),From)&&From>0)ShotStage=2*From+1;} // PT160-DARK-20261121: from that view on
  return true;
 }
 if(Now<ShotAt)return true;
 if(bFrameShots)
 {
  // One short, isolated before/after series. Interaction callbacks drive all motion.
  static const FView FrameViews[]={
   {TEXT("personnel-out"),21.85,7.6,0.,.30},
   {TEXT("personnel-in"),21.85,3.5,PI,.13},
   {TEXT("garage-out"),35.4,9.3,0.,.28},
   {TEXT("garage-in"),35.4,1.8,PI,.18}};
  const int32 Camera=(ShotStage-1)/6,Phase=(ShotStage-1)%6;
  auto Fail=[&](const TCHAR* Why){UE_LOG(LogS47EastWing,Error,TEXT("S47: frame flicker series failed: %s"),Why);FPlatformMisc::RequestExitWithStatus(false,1);return false;};
  if(Camera>=int32(UE_ARRAY_COUNT(FrameViews)))
  {UE_LOG(LogS47EastWing,Display,TEXT("S47: frame flicker series complete; inspect PNGs, no automatic visual PASS"));FPlatformMisc::RequestExit(false);return false;}
  const FView& V=FrameViews[Camera];const bool Garage=Camera>=2;
  const double Amount=Garage?DoorOpen:LeafAmount[0];
  auto Toggle=[&]{if(Garage)UseDoor();else UseLeaf(0);};
  auto Shot=[&](const TCHAR* State)
  {
   const FString Dir=FPaths::ProjectSavedDir()/TEXT("FrameFlickerShots");IFileManager::Get().MakeDirectory(*Dir,true);
   FScreenshotRequest::RequestScreenshot(Dir/(FString(V.Name)+TEXT("-")+State+TEXT(".png")),false,false);
   UE_LOG(LogS47EastWing,Display,TEXT("S47: frame flicker request %s %s amount=%.4f floor=%.3f clock=%.3f camera=(%.2f,%.2f,%.5f,%.3f)"),V.Name,State,Amount,M->Player->FloorY,M->Freeform->Clock(),V.X,V.Z,V.Yaw,V.Pitch);
  };
  if(Phase==0)
  {
   M->Player->Place(V.X,V.Z,V.Yaw);M->Player->Pitch=V.Pitch;M->Player->bHeadMotion=false;
   if(Garage?bDoorUp:LeafOpen[0])Toggle();
   ShotAt=Now+1.6;++ShotStage;return true;
  }
  if(Phase==1)
  {
   if(Amount>.001){if(Now-ShotAt>12)return Fail(TEXT("door did not close"));return true;}
   Shot(TEXT("closed"));ShotAt=Now+1.;++ShotStage;return true;
  }
  if(Phase==2){Toggle();ShotAt=Now;++ShotStage;return true;}
  if(Phase==3)
  {
   if(Amount<.45){if(Now-ShotAt>12)return Fail(TEXT("door did not begin opening"));return true;}
   if(Amount>=.95)return Fail(TEXT("opening frame missed; reduce frame stalls and retake"));
   Shot(TEXT("opening"));ShotAt=Now+1.;++ShotStage;return true;
  }
  if(Phase==4)
  {
   if(Amount<.999){if(Now-ShotAt>12)return Fail(TEXT("door did not finish opening"));return true;}
   ShotAt=Now+.4;++ShotStage;return true;
  }
  Shot(TEXT("open"));ShotAt=Now+1.;++ShotStage;return true;
 }
 const int32 I=(ShotStage-1)/2;
 if(I>=int32(UE_ARRAY_COUNT(Views))){UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing shots done"));FPlatformMisc::RequestExit(false);return false;}
 if((ShotStage-1)%2==0){const FView& V=Views[I];M->Player->Place(V.X,V.Z,V.Yaw);M->Player->Pitch=V.Pitch;M->Player->bHeadMotion=false;ShotAt=Now+1.6;}
 else
 {
  const FString Dir=FPaths::ProjectSavedDir()/TEXT("EastWingShots");IFileManager::Get().MakeDirectory(*Dir,true);
  FScreenshotRequest::RequestScreenshot(Dir/(FString(Views[I].Name)+TEXT(".png")),false,false);ShotAt=Now+1.2;
  UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing shot %s floor %.2f power %d beacon %d lab tubes %d clock %.2f"),Views[I].Name,M->Player->FloorY,
   M->Freeform&&M->Freeform->HasPowerForReactiveLight()?1:0,M->Freeform&&M->Freeform->Field&&M->Freeform->Field->CutBeaconLit()?1:0,bTubesOn?1:0,
   M->Freeform?FMath::Fmod(M->Freeform->Clock(),86400.)/3600.:-1.);
 }
 ++ShotStage;return true;
}

// DOORFIT-20261124, -S47DoorFitShots: SARO's doors shut, each from 2 m inside and 2 m outside at 10:00 (the sky behind a gap shows by
// day), first with s47.look.DoorFit 1 and then 0: the east wing's personnel and service doors, the visitor entrance and the restroom
// door (DOORFIT2-20261125: the switch changes these too) and the office door (its build_frames frame already fits it, 4 mm). Pictures in
// <Saved>/DoorFitShots: doorfit-<fit|old>-<door>-<in|out>.png; the game quits after the last. An isolated profile only:
//   -S47Freeform -S47Relaunched -S47DoorFitShots -UserDir=/tmp/<isolated dir> -unattended
bool FS47EastWing::DoorFitShots()
{
 if(!M||!M->Player||!M->Web||!bBuilt||S47Startup::Blocking()||M->Mode!=US47Main::EMode::Play||!M->World||M->World->Area!=TEXT("saro"))return true;
 struct FShot{const TCHAR* Name;double X,Z,Tx,Tz;};
 static const FShot Shots[]={
  {TEXT("eastwing-personnel-in"),21.85,3.5,21.85,5.5},{TEXT("eastwing-personnel-out"),21.85,7.5,21.85,5.5},
  {TEXT("eastwing-service-in"),36.6,1.75,38.6,1.75},{TEXT("eastwing-service-out"),40.6,1.75,38.6,1.75},
  {TEXT("visitor-entrance-in"),-4.27,5.70,-6.27,5.70},{TEXT("visitor-entrance-out"),-8.27,5.70,-6.27,5.70},
  {TEXT("office-in"),.47,9.2,.47,7.2},{TEXT("office-out"),.47,5.2,.47,7.2},
  {TEXT("restroom-in"),4.1,5.70,2.15,5.70},{TEXT("restroom-out"),.15,5.70,2.15,5.70},
  {TEXT("saro-service-in"),4.06,1.60,6.06,1.60},{TEXT("saro-service-out"),8.06,1.60,6.06,1.60}}; // DOORFIT2-20261125
 constexpr int32 Count=int32(UE_ARRAY_COUNT(Shots));
 static IConsoleVariable* const Fit=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.DoorFit"));
 const double Now=FPlatformTime::Seconds();
 auto Shut=[this]
 {
  for(int32 I=0;I<2;++I){LeafOpen[I]=false;LeafAmount[I]=0.;}
  for(const TCHAR* Id:{TEXT("exit"),TEXT("east"),TEXT("south"),TEXT("lab"),TEXT("records")})M->Web->SetDoorOpen(Id,false,true);
 };
 if(ShotStage==0)
 {
  FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  if(!User.StartsWith(TEXT("/tmp/"))||!M->IsFreeform()||!M->Freeform||!Fit||NativeDoors.Num()!=3)
  {UE_LOG(LogS47EastWing,Error,TEXT("S47: door fit shots require an isolated /tmp profile, Freeform and the wing's native doors"));FPlatformMisc::RequestExitWithStatus(false,1);return false;}
  M->Freeform->TestAdvance(FMath::Fmod(10*3600.-FMath::Fmod(M->Freeform->Clock(),86400.)+86400.,86400.));
  UE_LOG(LogS47EastWing,Display,TEXT("S47: door fit shot dir: %s"),*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("DoorFitShots")));
  ShotAt=Now+6;ShotStage=1;return true;
 }
 if(Now<ShotAt)return true;
 const int32 Index=(ShotStage-1)/2;
 if(Index>=Count*2)
 {
  Fit->Set(1,ECVF_SetByCode);
  UE_LOG(LogS47EastWing,Display,TEXT("S47: door fit shots done, %d pictures"),Count*2);FPlatformMisc::RequestExit(false);return false;
 }
 const bool bOld=Index>=Count;const FShot& V=Shots[Index%Count];
 Fit->Set(bOld?0:1,ECVF_SetByCode);Shut();
 const double Dx=V.Tx-V.X,Dz=V.Tz-V.Z;
 M->Player->Place(V.X,V.Z,FMath::Atan2(-Dx,-Dz));M->Player->bHeadMotion=false;
 M->Player->Pitch=FMath::Clamp(FMath::Atan2(1.15-(M->Player->FloorY+M->Player->Eye),FMath::Sqrt(Dx*Dx+Dz*Dz)),-1.2,1.2);
 if((ShotStage-1)%2==0){if(M->UI)M->UI->Close(true);ShotAt=Now+1.8;}
 else
 {
  if(M->UI)M->UI->ClearToasts();
  const FString Dir=FPaths::ProjectSavedDir()/TEXT("DoorFitShots");IFileManager::Get().MakeDirectory(*Dir,true);
  const FString Name=FString::Printf(TEXT("doorfit-%s-%s"),bOld?TEXT("old"):TEXT("fit"),V.Name);
  FScreenshotRequest::RequestScreenshot(Dir/(Name+TEXT(".png")),false,false);ShotAt=Now+1.2;
  const FDoorFit F=DoorFit(!bOld);
  UE_LOG(LogS47EastWing,Display,TEXT("S47: door fit shot %s from (%.2f %.2f) floor %.2f; east wing leaf %.0f x %.0f mm, hinge %.1f latch %.1f head %.1f mm, stop %d"),*Name,V.X,V.Z,M->Player->FloorY,
   F.LeafW*1000,F.LeafH*1000,F.Hinge*1000,F.Latch*1000,F.Head*1000,int32(F.bStop));
 }
 ++ShotStage;return true;
}

FS47EastWing::FDoorFit FS47EastWing::DoorFit(bool bOn)
{
 FDoorFit F;const double SX=bOn?EwFitSX:1.,DX=bOn?EwFitDX:0.,SY=bOn?EwFitSY:1.,DY=bOn?EwFitDY:0.;
 const double A0=EwLeafA0*SX+DX,A1=EwLeafA1*SX+DX,Y0=EwLeafY0*SY+DY,Y1=EwLeafY1*SY+DY;
 F.RebateW=EwFrameW;F.RebateH=EwFrameH;F.LeafW=A1-A0;F.LeafH=Y1-Y0;F.Hinge=A0;F.Latch=EwFrameW-A1;F.Head=EwFrameH-Y1;
 F.Bottom=Y0-(bOn?EwFitSaddle:0.);F.bStop=bOn;F.StopLap=bOn?EwStopLip-EwFitGap:0.;F.ClosedAngle=FMath::Max(FMath::Abs(LeafAngle(0,0.)),FMath::Abs(LeafAngle(1,0.)));
 return F;
}
bool FS47EastWing::DoorFitGood(const FDoorFit& F)
{
 auto Gap=[](double G){return G>=.002-1e-9&&G<=.005+1e-9;};
 return Gap(F.Hinge)&&Gap(F.Latch)&&Gap(F.Head)&&F.Bottom>=.006-1e-9&&F.Bottom<=.010+1e-9&&F.bStop&&F.StopLap>=.010&&F.ClosedAngle==0.
  &&F.LeafW<F.RebateW&&F.LeafH<F.RebateH;
}
double FS47EastWing::LeafAngle(int32 Leaf,double Amount){return (Leaf==0?PI/2:-PI/2)*Amount;}

// DOORFIT-20261124: what the frames lacked: a stop on the outside of each frame (the leaves open into the wing, so they shut against
// it), as a flat plate over the frame's face that reaches 18 mm into the opening and laps the leaf by 15 mm, in the frame's own paint;
// and a 6 mm saddle under each leaf. No collision (the use ray and the walking rectangles are as they were); shown by the switch.
void FS47EastWing::BuildDoorFit(UStaticMesh* Trim,UStaticMesh* Door)
{
 UStaticMesh* const Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 AS47Web* W=M?M->Web:nullptr;if(!Cube||!W||!Trim||!Door)return;
 auto Slot=[](UStaticMesh* Mesh,const TCHAR* Name)->UMaterialInterface*
 {for(int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)if(Mesh->GetStaticMaterials()[I].MaterialSlotName==Name)return Mesh->GetMaterial(I);return nullptr;};
 UMaterialInterface* Paint=Slot(Trim,TEXT("EW_Shell_GreenTrim"));if(!Paint)Paint=Slot(Door,TEXT("EW_Shell_GreenSteel"));
 UMaterialInterface* Metal=Slot(Door,TEXT("EW_Shell_Galvanized"));if(!Metal)Metal=Paint;
 if(!Paint){UE_LOG(LogS47EastWing,Warning,TEXT("S47: east wing door fit: the frame's paint not found, no stops made"));return;}
 auto Box=[&](const TCHAR* Name,const FVector& Min,const FVector& Max,UMaterialInterface* Mat)
 {
  const FVector C=(Min+Max)*.5,S=(Max-Min).GetAbs();
  UStaticMeshComponent* Comp=NewObject<UStaticMeshComponent>(W,*FString::Printf(TEXT("EastWingDoorFit_%s"),Name));
  Comp->SetStaticMesh(Cube);Comp->SetMaterial(0,Mat);Comp->SetMobility(EComponentMobility::Movable);Comp->SetCastShadow(true);
  Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);Comp->SetGenerateOverlapEvents(false);
  Comp->SetupAttachment(W->GetRootComponent());Comp->RegisterComponent();
  Comp->SetWorldTransform(FTransform(FQuat::Identity,S47Three::ToUE(C),FVector(S.X,S.Z,S.Y))); // engine cube is 1 m
  Comp->SetHiddenInGame(true);Parts.Add(Comp);DoorFitParts.Add(Comp);
 };
 // Along the wall A..B, out from the wall plane O0..O1 (outside positive), up Y0..Y1; the personnel door in the south wall, the service door in the east.
 for(int32 I=0;I<2;++I)
 {
  const double A=I==0?SouthGaps[0].A:1.2,B=A+EwFrameW,Plane=I==0?Z1:X1;
  auto Put=[&](const TCHAR* Part,double S0,double S1,double Y0,double Y1,double O0,double O1,UMaterialInterface* Mat)
  {
   const FString Name=FString::Printf(TEXT("%s_%s"),I==0?TEXT("Personnel"):TEXT("Service"),Part);
   if(I==0)Box(*Name,FVector(S0,Y0,Plane+O0),FVector(S1,Y1,Plane+O1),Mat);else Box(*Name,FVector(Plane+O0,Y0,S0),FVector(Plane+O1,Y1,S1),Mat);
  };
  const double Near=EwLeafFace+EwStopClear,Far=Near+EwStopDepth;
  Put(TEXT("StopHinge"),A-EwStopCover,A+EwStopLip,0,EwFrameH-EwStopLip,Near,Far,Paint);
  Put(TEXT("StopLatch"),B-EwStopLip,B+EwStopCover,0,EwFrameH-EwStopLip,Near,Far,Paint);
  Put(TEXT("StopHead"),A-EwStopCover,B+EwStopCover,EwFrameH-EwStopLip,EwFrameH+EwStopCover,Near,Far,Paint);
  Put(TEXT("Saddle"),A,B,0,EwFitSaddle,-.010,EwLeafFace+.012,Metal);
 }
 UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing door fit: %d parts (a stop of three pieces and a saddle at the personnel and the service door); s47.look.DoorFit shows them"),DoorFitParts.Num());
}

bool FS47EastWing::SelfTest(TArray<FString>& Lines)
{
 bool Good=true;double Area=0;for(int32 I=0;I<4;++I){const FBox2D R=Room(I);Good&=R.bIsValid&&R.GetArea()>15;Area+=R.GetArea();}
 Good&=Area>150&&Area<200&&Room(3).GetSize().X>6.5&&Room(3).GetSize().Y>10;
 Lines.Add(FString::Printf(TEXT("%s / East wing: four rooms on the exported footprint, garage wide and deep enough for the Jeep"),Good?TEXT("PASS"):TEXT("FAIL")));
 // DOORFIT-20261124: the personnel and service leaves in their frames (s47.look.DoorFit 1), and what Tom saw (0) is told apart
 {
  const FDoorFit F=DoorFit(true),Was=DoorFit(false);
  const bool Ok=DoorFitGood(F)&&!DoorFitGood(Was)&&FMath::IsNearlyEqual(Was.Hinge,.05,1e-6)&&FMath::IsNearlyEqual(Was.Latch,.05,1e-6)&&FMath::IsNearlyEqual(Was.Head,.03,1e-6)
   &&FMath::IsNearlyEqual(F.RebateW,SouthGaps[0].B-SouthGaps[0].A,1e-9)&&FMath::IsNearlyEqual(F.RebateH,SouthGaps[0].Y1,1e-9)
   &&FMath::Abs(FMath::Abs(LeafAngle(0,1.))-PI/2)<1e-9&&FMath::Abs(FMath::Abs(LeafAngle(1,1.))-PI/2)<1e-9&&LeafAngle(0,1.)*LeafAngle(1,1.)<0;
  Good&=Ok;
  Lines.Add(FString::Printf(TEXT("%s / East wing door fit: leaf %.0f x %.0f mm in a %.0f x %.0f mm frame, %.1f mm at the hinge, %.1f at the latch, %.1f at the head, %.1f over the saddle, a stop lapping %.0f mm, shut at 0 (before: %.0f x %.0f mm, %.0f / %.0f / %.0f mm, no stop)"),
   Ok?TEXT("PASS"):TEXT("FAIL"),F.LeafW*1000,F.LeafH*1000,F.RebateW*1000,F.RebateH*1000,F.Hinge*1000,F.Latch*1000,F.Head*1000,F.Bottom*1000,F.StopLap*1000,Was.LeafW*1000,Was.LeafH*1000,Was.Hinge*1000,Was.Latch*1000,Was.Head*1000));
 }
 // Tom d98: the wing's two light switches glow in the dark as SARO's do (FS47RoomLights: amber, EmissivePower 4, lights off and current on)
 {
  const bool Ok=SwitchGlows(true,true,false,false)&&!SwitchGlows(true,true,false,true)&&!SwitchGlows(true,true,true,false)&&!SwitchGlows(false,true,false,false)&&!SwitchGlows(true,false,false,false)
   &&SwitchGlowColour==0xff8a1c&&SwitchGlowPower==4.f;
  Good&=Ok;
  Lines.Add(FString::Printf(TEXT("%s / East wing: the lab and garage switches show SARO's amber locator by its rule (tubes switched off, not the story's dark; a power cut keeps it)"),Ok?TEXT("PASS"):TEXT("FAIL")));
 }
 // Shared fluorescent tube behaviour: first frame steady, switch-on strikes then holds, switch-off dies off,
 // and fast authored flicker (< 0.6 s dark) passes straight through.
 {
  FS47TubeFlicker F;bool Ok=FMath::IsNearlyEqual(F.Apply(0,1),1.f);
  for(double t=.1;t<=2.;t+=.1)Ok&=FMath::IsNearlyEqual(F.Apply(t,1),1.f);
  bool Glow=false;for(double t=2.;t<=3.;t+=.005){const float K=F.Apply(t,0);if(t<2.04)Glow|=K>0.f;if(t>2.2)Ok&=K==0.f;}
  bool Dark=false,Lit=false;for(double t=3.;t<=5.;t+=.005){const float K=F.Apply(t,1);if(t<3.04)Dark|=K==0.f;if(t<3.8&&K>0&&K<1)Lit=true;}
  Ok&=Glow&&Dark&&Lit&&FMath::IsNearlyEqual(F.Apply(5.,1),1.f);
  F.Apply(5.2,0);Ok&=FMath::IsNearlyEqual(F.Apply(5.25,1),1.f); // 50 ms story blip: no restrike
  Lines.Add(FString::Printf(TEXT("%s / Fluorescent tubes: steady on load, strike on switch-on, die-off on switch-off, story flicker untouched"),Ok?TEXT("PASS"):TEXT("FAIL")));
  Good&=Ok;
 }
 // Garage door: Freeform starts with the roll-up door where the save or the new game left it, whatever locked frames (the title,
 // a Story frame before the mode is set) came first; a save made under the lock keeps the Freeform state, not the lock's 0.
 {
  FS47EastWing W(nullptr);bool Ok=true;
  auto Door=[](double Open,bool bUp){auto O=S47J::New();S47J::Set(O,TEXT("garage"),Open);S47J::Set(O,TEXT("garageUp"),bUp);return O;};
  // Begin, a few locked frames (saved meanwhile), then the first Freeform frame. Returns the curtain then.
  auto Start=[&W](const S47J::FObj& Saved,double& SavedUnderLock){W.Begin(Saved);for(int32 I=0;I<3;++I)W.StepDoor(1.f/60.f,false,true);SavedUnderLock=S47J::Num(W.Save(),TEXT("garage"),-1.);W.StepDoor(1.f/60.f,true,true);return W.DoorOpen;};
  double Kept=-1;
  Ok&=Start(nullptr,Kept)==1.&&Kept==1.&&!W.GarageShut()&&W.bDoorUp;                       // no save (developer start, the old journey): up
  Ok&=Start(Door(1.,true),Kept)==1.&&Kept==1.&&!W.GarageShut();                             // a save with the door up
  Ok&=Start(Door(0.,true),Kept)==1.&&!W.GarageShut();                                       // a save the lock wrote: up, as its control says
  Ok&=Start(Door(.4,true),Kept)==1.;                                                         // part-open on its way up
  Ok&=Start(Door(0.,false),Kept)==0.&&Kept==0.&&W.GarageShut()&&!S47J::Bool(W.Save(),TEXT("garageUp"),true); // the new game's shut garage stays shut
  // Out of Freeform and back: the lock holds it at 0 and lets it go again where it was.
  Start(Door(1.,true),Kept);W.StepDoor(1.f/60.f,false,true);Ok&=W.DoorOpen==0.;W.StepDoor(1.f/60.f,true,true);Ok&=W.DoorOpen==1.;
  Lines.Add(FString::Printf(TEXT("%s / East wing garage door: up at the start of Freeform after locked frames, a save under the lock keeps it up, a new game's shut door stays shut"),Ok?TEXT("PASS"):TEXT("FAIL")));
  Good&=Ok;
 }
 // FIX10-10: the wing's tubes are off at the first start of Freeform (no saved key = off), saved when switched on, dark without power.
 {
  // PT160-DARK-20261121: the lab's tubes come on at night with current for one in it, not by day, not without current, not if he put them off
  const bool bLabAuto=LabAutoOn(true,true,true,true,true,false,false)&&!LabAutoOn(true,true,false,true,true,false,false)&&!LabAutoOn(true,true,true,false,true,false,false)
   &&!LabAutoOn(true,true,true,true,false,false,false)&&!LabAutoOn(true,true,true,true,true,false,true)&&!LabAutoOn(false,true,true,true,true,false,false)&&!LabAutoOn(true,false,true,true,true,false,false)
   ;Good&=bLabAuto;
  Lines.Add(FString(bLabAuto?TEXT("PASS "):TEXT("FAIL "))+TEXT("PT160-DARK: the east wing test lab lights for one in it at night with current (unless he switched it off there), not by day or without current"));
  FS47EastWing W(nullptr);bool Ok=!W.bTubesOn&&W.TubeTarget(true,true,true)==0.f;
  W.Begin(nullptr);Ok&=!W.bTubesOn&&!S47J::Bool(W.Save(),TEXT("tubes"),true);
  auto Old=S47J::New();S47J::Set(Old,TEXT("garage"),1.);W.Begin(Old);Ok&=W.TubeTarget(true,true,true)==0.f; // an older save without the key
  W.bTubesOn=true;const auto Kept=W.Save();Ok&=S47J::Bool(Kept,TEXT("tubes"),false);
  W.Begin(Kept);Ok&=W.bTubesOn&&W.TubeTarget(true,true,true)==1.f&&W.TubeTarget(true,true,false)==0.f&&W.TubeTarget(false,true,true)==0.f;
  Ok&=W.TubeTarget(true,false,true)==1.f; // Story keeps the wing lit by current alone
  Lines.Add(FString::Printf(TEXT("%s / East wing tube switch: off at first start and in older saves, saved when on, dark without power"),Ok?TEXT("PASS"):TEXT("FAIL")));
  Good&=Ok;
 }
 // PLAYTEST-20261115: the garage's own switch by the roll-up door: its three tubes answer to it alone, it is saved, and an older save
 // without it keeps the garage as the lab switch had it; it stands on the inside face west of the opening, clear of the compressor.
 {
  FS47EastWing W(nullptr);W.Begin(nullptr);bool Ok=!W.bGarageTubesOn&&W.TubeTarget(true,true,true,true)==0.f;
  W.bGarageTubesOn=true;Ok&=W.TubeTarget(true,true,true,true)==1.f&&W.TubeTarget(true,true,true,false)==0.f&&W.TubeTarget(true,true,false,true)==0.f;
  const auto Kept=W.Save();Ok&=S47J::Bool(Kept,TEXT("garageTubes"),false)&&!S47J::Bool(Kept,TEXT("tubes"),true);
  FS47EastWing R(nullptr);R.Begin(Kept);Ok&=R.bGarageTubesOn&&!R.bTubesOn;
  auto Older=S47J::New();S47J::Set(Older,TEXT("tubes"),true);R.Begin(Older);Ok&=R.bGarageTubesOn&&R.bTubesOn; // older save: as the lab switch had it
  Ok&=GarageSwitchX>GarageX+.5&&GarageSwitchX<SouthGaps[1].A-.2&&GarageSwitchY>1.&&GarageSwitchY<1.6;
  Lines.Add(FString::Printf(TEXT("%s / East wing garage switch: its own three tubes, saved, an older save as the lab switch had them, on the wall by the roll-up door"),Ok?TEXT("PASS"):TEXT("FAIL")));
  Good&=Ok;
 }
 Good&=FS47EastWingProps::SelfTest(Lines);
 // EASTWING-SOUND-20261120: rooms by where one stands, and the wing's sound (its own checks)
 {
  const bool Ok=RoomAt(23.,0.)==0&&RoomAt(28.5,-2.)==1&&RoomAt(28.5,3.)==2&&RoomAt(35.,0.)==3&&RoomAt(21.8,5.4)==0&&RoomAt(35.4,5.45)==3&&RoomAt(21.8,5.9)==-1&&RoomAt(10.,0.)==-1&&RoomAt(39.,0.)==-1;
  Good&=Ok;Lines.Add(FString::Printf(TEXT("%s / East wing: a point is in its room, the thresholds with it; the yard is no room"),Ok?TEXT("PASS"):TEXT("FAIL")));
 }
 Good&=FS47EastWingSound::SelfTest(Lines);
 return Good;
}


void FS47EastWing::DriveTest()
{
 if(!FParse::Param(FCommandLine::Get(),TEXT("S47EastWingDriveTest"))||DriveStage<0)return;
 US47World* W=M?M->World.Get():nullptr;const double Now=FPlatformTime::Seconds();
 auto Finish=[&](bool Good,const TCHAR* Why)
 {
  if(W)W->TestInput=nullptr;if(M&&M->Player)M->Player->TestMove.Reset();DriveStage=-1;
  DriveChecks.Add(FString(Good?TEXT("PASS / "):TEXT("FAIL / "))+Why);
  const FString Dir=FPaths::ProjectSavedDir()/TEXT("EastWingDriveTest");IFileManager::Get().MakeDirectory(*Dir,true);
  FFileHelper::SaveStringToFile(FString::Join(DriveChecks,TEXT("\n")),*(Dir/TEXT("result.txt")));
  for(const FString& Line:DriveChecks)UE_LOG(LogS47EastWing,Display,TEXT("%s"),*Line);
  auto Result=S47J::New();S47J::Set(Result,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(Result,TEXT("reason"),Why);
  S47J::Set(Result,TEXT("method"),TEXT("Explicit approach fixtures; production Walker movement and owned Jeep input; Story chapter1 fixture only, no progression injection. Not normal menu input."));
  S47J::Set(Result,TEXT("story"),M&&!M->IsFreeform());S47J::Set(Result,TEXT("checks"),FString::Join(DriveChecks,TEXT("\n")));
  FFileHelper::SaveStringToFile(S47J::Write(Result,true),*(Dir/TEXT("result.json")));
  FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
 };
 // STORY-OUT-20261123: the Story-after-Freeform handoff (-S47StoryAccessAfterFreeform) waited for a Story Continue that nothing gave any more
 if(FParse::Param(FCommandLine::Get(),TEXT("S47StoryAccessAfterFreeform"))){Finish(false,TEXT("the Story-after-Freeform handoff went with Story mode"));return;}
 if(DriveStarted==0){DriveStarted=Now;return;}
 if(Now-DriveStarted>160){DriveChecks.Add(FString::Printf(TEXT("MEASURE / timeout at stage %d busy=%d driving=%d door=%.2f moving=%d"),DriveStage,W&&W->bBusy,W&&W->bDriving,DoorOpen,bDoorMoving));Finish(false,TEXT("bounded actual Jeep integration timeout"));return;}
 if(S47Startup::Blocking()||!bBuilt||!M||!W||!M->Player||M->Mode!=US47Main::EMode::Play||W->Area!=TEXT("saro"))return;
 if(DriveStage==0)
 {
  if(Now-DriveStarted<5||W->bBusy)return;
  FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("isolated temporary profile required"));return;}
  if(!W->AuditEastWingDrive(DriveChecks)){Finish(false,TEXT("production controller corridor audit"));return;}
  if(!M->IsFreeform()){Finish(false,TEXT("the east wing drive test is Freeform's (Story is gone)"));return;}
  M->Player->Place(21.85,9,0);M->Player->TestMove=FVector2D(0,-1);DriveStage=10;return;
 }
 if(DriveStage==10)
 {
  if(M->Player->Pos.Z>4.5)return;
  M->Player->TestMove.Reset();
  if(FMath::Abs(M->Player->FloorY)>.02){Finish(false,TEXT("personnel ramp leads to native walking floor"));return;}
  DriveChecks.Add(TEXT("PASS / Actual walking input crosses personnel apron and door onto lab floor"));
  M->Player->Place(42,1.75,PI/2);M->Player->TestMove=FVector2D(0,-1);DriveStage=11;return;
 }
 if(DriveStage==11)
 {
  if(M->Player->Pos.X>37.5)return;
  M->Player->TestMove.Reset();
  if(FMath::Abs(M->Player->FloorY)>.02){Finish(false,TEXT("east service ramp leads to native walking floor"));return;}
  DriveChecks.Add(TEXT("PASS / Actual walking input crosses east service ramp and door into garage"));
  auto Pose=S47J::New();S47J::Set(Pose,TEXT("at"),TEXT("saro"));S47J::Set(Pose,TEXT("x"),35.4);S47J::Set(Pose,TEXT("y"),-.576);S47J::Set(Pose,TEXT("z"),15.);S47J::Set(Pose,TEXT("h"),0.);
  W->PlaceTruck(TEXT("saro"),Pose);W->Roam(TEXT("saro"));DriveStage=1;return;
 }
 FS47DriveController* D=W->CabDrive();FS47Truck* Jeep=W->CabTruck();
 if(DriveStage==1)
 {
  if(!W->bDriving||!D||!Jeep)return;
  W->TestInput=[] {FS47DriveIn A;A.Throttle=.28;return A;};DriveStage=2;
 }
 if(DriveStage==2&&D&&Jeep)
 {
  if(D->Pos.Z>6&&D->Pos.Z<9&&Jeep->Position.Y>-.55&&Jeep->Position.Y<-.02)bDriveRampSeen=true;
  if(D->Pos.Z<1.){W->TestInput=[W]{FS47DriveIn A;const auto* C=W->CabDrive();A.Throttle=C&&C->Speed>.08?-1.:0.;return A;};DriveStage=3;}
 }
 else if(DriveStage==3&&D&&Jeep&&FMath::Abs(D->Speed)<.1)
 {
  DriveChecks.Add(FString::Printf(TEXT("MEASURE / ramp=%d position=(%.3f %.3f %.3f) half=(%.3f %.3f) lot=%d speed=%.3f"),bDriveRampSeen,Jeep->Position.X,Jeep->Position.Y,Jeep->Position.Z,Jeep->HalfWidth(),Jeep->HalfLength(),W->TruckOnLot(),D->Speed));
  if(!bDriveRampSeen||FMath::Abs(Jeep->Position.Y)>.08){Finish(false,TEXT("actual Jeep ramp height and level garage floor"));return;}
  DriveChecks.Add(TEXT("PASS / Actual Jeep drove from apron over ramp onto garage floor"));
  W->TestInput=nullptr;if(!W->GetOutHere()){Finish(false,TEXT("actual Jeep allows garage exit"));return;}DriveStage=4;return;
 }
 else if(DriveStage==4&&!W->bBusy&&!W->bDriving)
 {
  const auto Saved=W->TruckSave(),Pose=S47J::Obj(Saved,TEXT("pose"));
  if(!Pose||FMath::Abs(S47J::Num(Pose,TEXT("x"))-35.4)>.1||FMath::Abs(S47J::Num(Pose,TEXT("y")))>.08||!W->TruckOnLot()){Finish(false,TEXT("garage parking preserves actual Jeep save pose"));return;}
  DriveChecks.Add(TEXT("PASS / Actual garage exit preserves Jeep pose and parking state"));W->Roam(TEXT("saro"));DriveStage=5;return;
 }
 else if(DriveStage==5&&W->bDriving&&D)
 {
  W->TestInput=[] {FS47DriveIn A;A.Throttle=-.6;return A;};DriveStage=6;
 }
 else if(DriveStage==6&&D&&Jeep&&D->Pos.Z>13)
 {
  if(Jeep->Position.Y>=-.5){Finish(false,TEXT("actual Jeep reverses out through garage opening to apron"));return;}
  DriveChecks.Add(TEXT("PASS / actual Jeep reverses out through garage opening to apron"));
  W->TestInput=[W]{FS47DriveIn A;const auto* C=W->CabDrive();A.Throttle=C&&C->Speed<-.08?1.:0.;return A;};DriveStage=70;return;
 }
 else if(DriveStage==70&&D&&FMath::Abs(D->Speed)<.1)
 {
  W->TestInput=nullptr;if(!W->GetOutHere()){Finish(false,TEXT("actual Jeep allows exit on the apron"));return;}DriveStage=7;return;
 }
 // Motorised roll-up door through the production interaction (both control stations exist).
 else if(DriveStage==7&&!W->bBusy&&!W->bDriving)
 {
  FS47Interactable* Out=M->Inter?M->Inter->Get(TEXT("eastwing:garage-door-out")):nullptr;FS47Interactable* In=M->Inter?M->Inter->Get(TEXT("eastwing:garage-door-in")):nullptr;
  if(!Out||!In||!Out->Use||!Out->Label){Finish(false,TEXT("garage door control stations registered inside and outside"));return;}
  if(Out->Label()!=TEXT("Lower garage door")){Finish(false,TEXT("open powered door offers Lower"));return;}
  DriveChecks.Add(TEXT("PASS / garage door control stations registered inside and outside"));
  Out->Use();DriveSince=Now;DriveStage=8;return;
 }
 else if(DriveStage==8)
 {
  if(bDoorMoving&&Now-DriveSince<12)return;
  bool Lock=false;for(const FS47Rect& R:M->Web->CollidersMutable(TEXT("saro")))if(R.Id==TEXT("eastwing:lock-garage"))Lock=R.bEnabled;
  const bool Blocks=NativeDoors.IsValidIndex(1)&&NativeDoors[1].IsValid()&&NativeDoors[1]->GetCollisionEnabled()==ECollisionEnabled::QueryOnly;
  if(!(DoorOpen<.001&&Lock&&Blocks)){Finish(false,TEXT("lowered door closes walking lock and vehicle collision"));return;}
  DriveChecks.Add(TEXT("PASS / motor lowers the roll-up door; walking lock and vehicle collision close"));
  M->Inter->Get(TEXT("eastwing:garage-door-in"))->Use();DriveSince=Now;DriveStage=9;return;
 }
 else if(DriveStage==9)
 {
  if(bDoorMoving&&Now-DriveSince<12)return;
  bool Lock=true;for(const FS47Rect& R:M->Web->CollidersMutable(TEXT("saro")))if(R.Id==TEXT("eastwing:lock-garage"))Lock=R.bEnabled;
  const bool Blocks=NativeDoors.IsValidIndex(1)&&NativeDoors[1].IsValid()&&NativeDoors[1]->GetCollisionEnabled()==ECollisionEnabled::QueryOnly;
  Finish(DoorOpen>.999&&!Lock&&!Blocks,TEXT("inside station raises the door; lock and collision open again"));
 }
}


bool FS47EastWing::BuildDetailed()
{
 const TCHAR* Names[]={TEXT("SM_EW_Shell"),TEXT("SM_EW_Ceiling"),TEXT("SM_EW_Trim"),TEXT("SM_EW_WindowGlass"),TEXT("SM_EW_SignBoard"),TEXT("SM_EW_PersonnelDoor"),TEXT("SM_EW_RollUpDoor"),TEXT("SM_EW_ServiceDoor")};
 TArray<UStaticMesh*> Meshes;
 for(const TCHAR* Name:Names)
 {
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/EastWing/Shell/%s.%s"),Name,Name));
  if(!Mesh||Mesh->GetNumLODs()!=3||Mesh->GetNumTriangles(0)<=0)
  {UE_LOG(LogS47EastWing,Warning,TEXT("S47: east wing detailed shell unavailable %s; retaining blockout"),Name);return false;}
  Meshes.Add(Mesh);
 }
 UMaterialInterface* SignArt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SaroSite/Materials/M_SaroSite_Sign.M_SaroSite_Sign"));
 if(!SignArt)return false;
 AS47Web* W=M->Web;
 int32 LevelParts=0;
 for(int32 I=0;I<Meshes.Num();++I)
 {
  const FString PartName=FString::Printf(TEXT("EastWingNative_%s"),Names[I]);
  if(I<5&&W->SaroLayer)
  {
   const FName Key(*(TEXT("S47SaroPart.eastwing.")+PartName));
   const auto Kind=I<2?FS47WorldLayer::EWingPart::Structure:FS47WorldLayer::EWingPart::Finish;
   if(auto* Part=W->SaroLayer->ClaimWingPart(W,Key,Meshes[I],Kind))
   {
    // Paint and sign overrides are persistent level materials. Never stack MIDs across Web lifetimes.
    Parts.Add(Part);
    ++LevelParts;
    continue;
   }
  }
  UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(W,*PartName);
  C->SetStaticMesh(Meshes[I]);C->SetMobility(EComponentMobility::Movable);C->SetCastShadow(I!=3);
  C->SetCollisionEnabled(I==0||I==1?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Block);
  if(I==4)for(int32 Slot=0;Slot<Meshes[I]->GetStaticMaterials().Num();++Slot)
   if(Meshes[I]->GetStaticMaterials()[Slot].MaterialSlotName==TEXT("EW_Shell_SignFace"))C->SetMaterial(Slot,SignArt);
  // Photo pass: neutralise the cream cinderblock toward a period off-white (TextureTint from the import recipe).
  for(int32 Slot=0;Slot<Meshes[I]->GetStaticMaterials().Num();++Slot)
   if(Meshes[I]->GetStaticMaterials()[Slot].MaterialSlotName==TEXT("EW_Shell_Masonry"))
    if(UMaterialInterface* Base=Meshes[I]->GetMaterial(Slot))
    {UMaterialInstanceDynamic* Paint=UMaterialInstanceDynamic::Create(Base,C);Paint->SetVectorParameterValue(TEXT("TextureTint"),FLinearColor(.95f,.97f,1.03f));C->SetMaterial(Slot,Paint);}
  // Photo pass: the authored ceiling reads as a dirty brown; repaint deck and ribs in a period off-white.
  if(I==1)for(int32 Slot=0;Slot<Meshes[I]->GetStaticMaterials().Num();++Slot)
  {
   const FString SlotName=Meshes[I]->GetStaticMaterials()[Slot].MaterialSlotName.ToString();
   if(!SlotName.Contains(TEXT("Ceiling")))continue;
   if(UMaterialInterface* Base=Meshes[I]->GetMaterial(Slot))
   {
    UMaterialInstanceDynamic* Paint=UMaterialInstanceDynamic::Create(Base,C);
    Paint->SetVectorParameterValue(TEXT("Color"),SlotName.Contains(TEXT("Steel"))?FLinearColor(.50f,.49f,.45f):FLinearColor(.64f,.62f,.56f));
    C->SetMaterial(Slot,Paint);
   }
  }
  C->SetupAttachment(W->GetRootComponent());C->RegisterComponent();C->SetWorldTransform(FTransform::Identity);Parts.Add(C);
  if(I>=5)NativeDoors.Add(C);
 }
 BuildDoorFit(Meshes[2],Meshes[5]);
 UE_LOG(LogS47EastWing,Display,TEXT("S47: EastWing native fixed parts bound %d/5, runtime doors %d"),LevelParts,NativeDoors.Num());
 UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing authored shell mounted: eight meshes, three LODs, retained sign art, native mode-controlled doors"));
 return true;
}


bool FS47EastWing::RelocateAccessDressing()
{
 // Preserve every unrelated atlas triangle and both established forecourt trims.
 UStaticMesh* Dressing=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/EastWing/Access/SM_EW_AccessDressing.SM_EW_AccessDressing"));
 UStaticMesh* Stains=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/EastWing/Access/SM_EW_AccessStains.SM_EW_AccessStains"));
 auto Valid=[](UStaticMesh* Mesh,int32 Count){if(!Mesh||Mesh->GetNumLODs()!=3||Mesh->GetStaticMaterials().Num()!=1)return false;for(int32 I=0;I<3;++I)if(Mesh->GetNumTriangles(I)!=Count)return false;return true;};
 // EASTWING-01: derivatives also drop the old east rain leader (72) and its streak (4) at the service door.
 if(!Valid(Dressing,10256)||!Valid(Stains,1233))return false;
 UStaticMeshComponent *OldDressing=nullptr,*OldStains=nullptr;int32 FoundDressing=0,FoundStains=0;
 for(int32 I=0;I<M->Web->PartCount();++I)if(const FS47WebNode* Node=M->Web->Node(I))
 {
  if(Node->Geo==454){OldDressing=Cast<UStaticMeshComponent>(Node->Comp.Get());++FoundDressing;}
  if(Node->Geo==455){OldStains=Cast<UStaticMeshComponent>(Node->Comp.Get());++FoundStains;}
 }
 if(FoundDressing!=1||FoundStains!=1||!OldDressing||!OldStains||!OldDressing->GetStaticMesh()||!OldStains->GetStaticMesh()
  ||OldDressing->GetStaticMesh()->GetName()!=TEXT("SM_SaroPark_ForecourtTrim")||OldDressing->GetStaticMesh()->GetNumTriangles(0)!=10328
  ||(OldStains->GetStaticMesh()->GetNumTriangles(0)!=1224&&OldStains->GetStaticMesh()->GetNumTriangles(0)!=1222)||!OldDressing->GetMaterial(0)||!OldStains->GetMaterial(0))return false;
 const FS47Rect Feet[]={{21.,21.6,6.45,7.05},{21.65,22.25,6.3,6.9},{21.781442517895076,22.818557482104925,7.080414960264715,7.919585039735285}};
 TArray<int32> Matches;auto& All=M->Web->CollidersMutable(TEXT("saro"));
 for(const FS47Rect& Foot:Feet)
 {
  int32 Count=0,Index=-1;for(int32 I=0;I<All.Num();++I)
   if(FMath::IsNearlyEqual(All[I].MinX,Foot.MinX,.0001)&&FMath::IsNearlyEqual(All[I].MaxX,Foot.MaxX,.0001)&&FMath::IsNearlyEqual(All[I].MinZ,Foot.MinZ,.0001)&&FMath::IsNearlyEqual(All[I].MaxZ,Foot.MaxZ,.0001)){++Count;Index=I;}
  if(Count!=1)return false;Matches.Add(Index);
 }
 UMaterialInterface* DressingAtlas=OldDressing->GetMaterial(0);UMaterialInterface* StainAtlas=OldStains->GetMaterial(0);
 OldDressing->SetStaticMesh(Dressing);OldDressing->SetMaterial(0,DressingAtlas);OldStains->SetStaticMesh(Stains);OldStains->SetMaterial(0,StainAtlas);
 for(int32 I:Matches){All[I].MinX-=2.6;All[I].MaxX-=2.6;}
 UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing access: three drums and contact shadows moved west2.6m with exact walking feet; 10256/1233-triangle dressing retained (old east rain leader removed; grime clipped at service aperture)"));return true;
}

void FS47EastWing::DoorTest()
{
 if(!FParse::Param(FCommandLine::Get(),TEXT("S47EastWingLeafTest"))||DoorTestStage<0||!M||!M->Web||!M->Flow||M->Flow->bStarting||!M->IsFreeform()||!bLeafControls)return;
 const double Now=FPlatformTime::Seconds();if(DoorTestAt==0){DoorTestAt=Now;return;}if(Now-DoorTestAt<1.)return;
 const FString Dir=FPaths::ProjectSavedDir()/TEXT("EastWingLeafTest");IFileManager::Get().MakeDirectory(*Dir,true);
 auto Finish=[&](bool Good,const FString& Why){FFileHelper::SaveStringToFile((Good?TEXT("PASS: "):TEXT("FAIL: "))+Why,*(Dir/TEXT("result.txt")));UE_LOG(LogS47EastWing,Display,TEXT("Door interaction %s: %s"),Good?TEXT("PASS"):TEXT("FAIL"),*Why);DoorTestStage=-1;FPlatformMisc::RequestExitWithStatus(false,Good?0:1);};
 auto Blocked=[&](int32 I){const FString Id=I==0?TEXT("eastwing:lock-personnel"):TEXT("eastwing:lock-service");for(const auto& R:M->Web->CollidersMutable(TEXT("saro")))if(R.Id==Id)return R.bEnabled;return false;};
 auto PickBoth=[&](int32 I){auto* C=NativeDoors[I==0?0:2].Get();const FString Id=I==0?TEXT("eastwing:personnel-door"):TEXT("eastwing:service-door");FVector Target=C->Bounds.Origin;Target.Z-=C->Bounds.BoxExtent.Z*.6;const FVector N=C->GetComponentTransform().TransformVectorNoScale(S47Three::ToUE(I==0?FVector(0,0,1):FVector(1,0,0))).GetSafeNormal();for(double Side:{-1.,1.}){const FString Pick=M->Inter->Pick(Target+N*Side*25.,-N*Side);if(Pick!=Id){UE_LOG(LogS47EastWing,Warning,TEXT("Leaf %d side %.0f target %s normal %s pick %s collision %d visible %d"),I,Side,*Target.ToString(),*N.ToString(),*Pick,int32(C->GetCollisionEnabled()),C->IsVisible());return false;}}return true;};
 // T16-10: on foot through each doorway with the production walker (its colliders, the drive leg's obstacle copy and the open
 // land), from 0.65 m (lab door) or 0.45 m (service door) inside to clear of the doorway outside. The walker is put back.
 auto WalkThrough=[&](int32 I)
 {
  AS47Walker* P=M->Player.Get();if(!P||M->Web->Area()!=TEXT("saro"))return false;
  const FVector Was=P->Pos;const double WasFloor=P->FloorY,WasLift=P->Lift;
  P->Pos.X=I==0?21.85:37.9;P->Pos.Z=I==0?4.6:1.75;P->Lift=0;
  for(int32 Step=0;Step<80;++Step)P->MoveBy(I==0?0.:.03,I==0?.03:0.);
  // Clear of the doorway on the far side (wall face plus the walker's radius, and a little): what stands further out is not the door's.
  const bool Through=I==0?P->Pos.Z>5.85:P->Pos.X>38.95;
  UE_LOG(LogS47EastWing,Display,TEXT("S47: east wing %s doorway on foot: reached %.2f %.2f, through %d"),I==0?TEXT("personnel"):TEXT("service"),P->Pos.X,P->Pos.Z,Through);
  P->Pos=Was;P->FloorY=WasFloor;P->Lift=WasLift;return Through;
 };
 if(DoorTestStage==0){Begin(nullptr);DoorTestStage=1;DoorTestAt=Now;return;}
 if(DoorTestStage==1)
 {
  for(int32 I=0;I<2;++I){if(Blocked(I)||!PickBoth(I)){Finish(false,TEXT("open leaf must be selectable from both sides and doorway passable"));return;}M->Inter->UseId(I==0?TEXT("eastwing:personnel-door"):TEXT("eastwing:service-door"));}
  DoorTestStage=2;DoorTestAt=Now;return;
 }
 if(DoorTestStage==2)
 {
  for(int32 I=0;I<2;++I)if(!Blocked(I)||!PickBoth(I)||LeafAmount[I]>.001||WalkThrough(I)){Finish(false,TEXT("closed leaf must block passage and remain selectable from both sides"));return;}
  FFileHelper::SaveStringToFile(S47J::Write(Save()),*(Dir/TEXT("doors.json")));Begin(nullptr);FString Data;FFileHelper::LoadFileToString(Data,*(Dir/TEXT("doors.json")));Begin(S47J::Read(Data));
  if(LeafOpen[0]||LeafOpen[1]){Finish(false,TEXT("closed state did not survive disk reload"));return;}
  for(int32 I=0;I<2;++I)M->Inter->UseId(I==0?TEXT("eastwing:personnel-door"):TEXT("eastwing:service-door"));DoorTestStage=3;DoorTestAt=Now;return;
 }
 if(DoorTestStage==3)
 {
  for(int32 I=0;I<2;++I)if(Blocked(I)||!PickBoth(I)||LeafAmount[I]<.999){Finish(false,TEXT("reopened leaves must release both doorways"));return;}
  for(int32 I=0;I<2;++I)if(!WalkThrough(I)){Finish(false,I==0?TEXT("open lab door must let the walker through on foot"):TEXT("open service door must let the walker through on foot (T16-10)"));return;}
  for(int32 I=0;I<2;++I)
  {
   const double Side=I==0?1.:-1.,Face=(I==0?Z1:Z1-T)+Side*.035,X=I==0?38.1:38.;const FString Id=I==0?TEXT("eastwing:garage-door-out"):TEXT("eastwing:garage-door-in");
   for(double Y:{1.35,1.26})if(M->Inter->Pick(S47Three::ToUE(FVector(X,Y,Face+Side*.8)),S47Three::ToUE(FVector(0,0,-Side)))!=Id){Finish(false,TEXT("Both physical opener buttons must select their control station"));return;}
  }
  M->Inter->UseId(TEXT("eastwing:garage-door-out"));DoorTestStage=4;DoorTestAt=Now;return;
 }
 if(DoorTestStage==4)
 {
  if(Now-DoorTestAt<5)return;
  if(DoorOpen>.001){Finish(false,TEXT("Exterior opener must close garage curtain"));return;}
  M->Inter->UseId(TEXT("eastwing:garage-door-in"));DoorTestStage=5;DoorTestAt=Now;return;
 }
 if(DoorTestStage==5)
 {
  if(Now-DoorTestAt<5)return;
  if(DoorOpen<.999){Finish(false,TEXT("Interior opener must reopen garage curtain"));return;}
  Finish(true,TEXT("Both leaves picked from both sides, close/open interaction, closed doorway collision, disk state; both garage buttons selectable and curtain closes/reopens."));
 }
}
