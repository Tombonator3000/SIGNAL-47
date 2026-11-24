#include "S47FeederLook.h"
#include "S47ArrayWork.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Main.h"
#include "S47Obj.h"
#include "S47Sky.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

// FEEDER-V2-20261124: the fused isolation switch at the CALICHE FEEDER cabinet (S47FeederLook.h has the why, the switch and the sizes).

namespace S47FeederLookLocal
{
 TAutoConsoleVariable<int32> CvOn(TEXT("s47.look.FeederV2"),1,TEXT("FEEDER-V2-20261124: 1 (default) the feeder's isolation switch at the CALICHE FEEDER cabinet is a steel enclosure with a hinged door, a dead-front panel (meters, pilot lamps, the operating handle, three fuse carriers) and a caged lamp over it, and the old Story test fixture on posts beside the cabinet is put away; 0 the three feeder boxes and the fixture as before. The work's steps, prompts and use boxes are the same in both."));
 TAutoConsoleVariable<int32> CvPlain(TEXT("s47.look.FeederPlainPaint"),0,TEXT("FEEDER-V2-20261124: 0 (default) the enclosure wears the substation's own materials (olive paint, galvanised and dark steel, copper); 1 flat colours of the same kind, if the materials sit badly on the engine's shapes. Read when the enclosure is made."));
 TAutoConsoleVariable<float> CvLamp(TEXT("s47.look.FeederLampLight"),14.f,TEXT("FEEDER-V2-20261124: the caged lamp over the isolation switch, its point light at full glow in lumens (reach 2.6 m, no shadows; on a photocell, from dusk). 0: no light."));
 TAutoConsoleVariable<float> CvArc(TEXT("s47.look.FeederArcLight"),40.f,TEXT("FEEDER-V2-20261124: the arc at the contacts as the isolation switch is thrown open, its point light at the peak in lumens (0.1 s, reach 3.2 m, no shadows). 0: no light."));
 TAutoConsoleVariable<int32> CvArcHold(TEXT("s47.look.FeederArcHold"),0,TEXT("FEEDER-V2-20261124, for a picture: 1 holds the arc at its peak for as long as the switch stands open. The look only."));

 const FLinearColor RedGlow(1.f,.07f,.03f),GreenGlow(.08f,1.f,.18f),BulbGlow(1.f,.72f,.38f),ArcGlow(.62f,.80f,1.f);
 constexpr uint32 Cream=0xd9d2bd,Soot=0x3a3028;
 constexpr double SoundReach=40;
}

// what the enclosure is made of and how it stands now; all of it the look's own, none of it saved
struct FS47FeederRig
{
 TWeakObjectPtr<USceneComponent> Root,Door,Handle,NeedleV,NeedleA,Fuse;
 TWeakObjectPtr<UStaticMeshComponent> ArcBall;
 TWeakObjectPtr<UMaterialInstanceDynamic> RedMat,GreenMat,GripMat,FuseMat,ArcMat,BulbMat;
 TWeakObjectPtr<UPointLightComponent> PilotLight,ArcLight,CageLight;
 // the old look's parts this one puts away: the component and whether it was hidden already
 TArray<TPair<TWeakObjectPtr<UPrimitiveComponent>,bool>> Old;
 TArray<FString> Wanted;
 FS47Obj UseBox,RoadObj;
 TWeakObjectPtr<USceneComponent> LeverComp;FTransform LeverRest;
 FVector FuseHome=FVector::ZeroVector;
 bool bShown=true,bSynced=false,bOwns=false,bCage=false,bWasHandleOn=true,bWasDoorOpen=false,bWasFault=false;
 int32 WasStage=0,ScanTries=0;
 double DoorK=0,HandleK=1,Volts=0,VoltsV=0,Amps=0,AmpsV=0,ArcT=-1,FuseT=-1,Peek=0,Time=0,Red=0,Green=0,Cage=0,ScanIn=0;
 float ArcNow=0;
};

bool S47FeederLook::On(){return S47FeederLookLocal::CvOn.GetValueOnAnyThread()!=0;}
bool S47FeederLook::PlainPaint(){return S47FeederLookLocal::CvPlain.GetValueOnAnyThread()!=0;}
float S47FeederLook::LampLumens(){return FMath::Clamp(S47FeederLookLocal::CvLamp.GetValueOnAnyThread(),0.f,200.f);}
float S47FeederLook::ArcLumens(){return FMath::Clamp(S47FeederLookLocal::CvArc.GetValueOnAnyThread(),0.f,400.f);}
int32 S47FeederLook::ArcHold(){return S47FeederLookLocal::CvArcHold.GetValueOnAnyThread()!=0?1:0;}

S47FeederLook::FLook S47FeederLook::Look(bool bV2,bool bFault,int32 Stage,double TestSeconds,bool bPeek)
{
 FLook L;L.bOldProps=!bV2;
 // a sound feeder: shut, closed, the red lamp, the needles at their marks (the door open only for a look at them)
 L.bDoorOpen=bPeek;L.bHandleOn=true;L.bFuseBlown=false;L.Red=1;L.Green=0;L.Volts=float(VoltsNormal);L.Amps=float(AmpsNormal);L.Tremble=0;
 if(!bFault||Stage<=0||Stage>=5)return L;
 L.bDoorOpen=Stage>=2; // opened to measure, and open until the test has passed
 const bool bTesting=Stage==4&&TestSeconds>0;
 if(Stage<=2)
 {
  // unstable: the switch still closed on a sagging line
  L.bFuseBlown=true;L.Tremble=1;L.Volts=float(VoltsFault);L.Amps=float(AmpsFault);
 }
 else if(!bTesting)
 {
  // isolated: the handle down, the green lamp, both needles on their pegs; the sooty carrier until the new one is in (stage 4)
  L.bHandleOn=false;L.bFuseBlown=Stage==3;L.Red=0;L.Green=1;L.Volts=L.Amps=0;
 }
 // (the test: the handle closed again on the new fuse, the needles coming up to their marks: the sound feeder's look, the door still open)
 return L;
}

double S47FeederLook::HandleAngle(double OnK)
{
 const double K=FMath::Clamp(OnK,0.,1.);
 return FMath::Lerp(-HandleDeg,HandleDeg,K*K*(3-2*K));
}
double S47FeederLook::DoorAngle(double OpenK)
{
 const double K=FMath::Clamp(OpenK,0.,1.);
 return DoorOpenDeg*K*K*(3-2*K);
}
double S47FeederLook::NeedleAngle(double Fraction)
{
 return FMath::Lerp(-NeedleDeg,NeedleDeg,FMath::Clamp(FMath::IsFinite(Fraction)?Fraction:0.,-.04,1.06));
}
double S47FeederLook::Tremble(double T)
{
 if(!FMath::IsFinite(T))return 0;
 return (FMath::Sin(T*17.)+.6*FMath::Sin(T*29.3+1.1)+.4*FMath::Sin(T*6.1+.4))/2.;
}
float S47FeederLook::ArcLevel(double T,bool bCalm)
{
 if(!FMath::IsFinite(T)||T<0||T>=ArcSeconds)return 0;
 // a strike, a dip as the blades part, a second flare, gone: 100 ms. Comfort mode: one soft pulse a third as bright.
 if(bCalm)return .35f*float(FMath::Sin(UE_DOUBLE_PI*T/ArcSeconds));
 if(T<.008)return float(T/.008);
 if(T<.035)return 1.f;
 if(T<.050)return .3f;
 if(T<.070)return .85f;
 return .85f*float(1.-(T-.070)/(ArcSeconds-.070));
}
double S47FeederLook::FusePull(double T)
{
 if(!FMath::IsFinite(T)||T<=0||T>=.9)return 0;
 constexpr double Out=9;
 return T<.3?Out*T/.3:T<.55?Out:Out*(1.-(T-.55)/.35);
}
bool S47FeederLook::FuseAway(double T){return T>=.34&&T<.52;}
FLinearColor S47FeederLook::GripColour(double OnK)
{
 return FMath::Lerp(FLinearColor(.012f,.012f,.012f),S47Three::Hex(0xb3261c),float(FMath::Clamp(OnK,0.,1.)));
}
bool S47FeederLook::Photocell(double Daylight,bool bWasOn)
{
 // on as the day goes under a third, off when it is back over .45 (no chatter at dusk)
 return bWasOn?Daylight<.45:Daylight<.33;
}

bool S47FeederLook::SelfTest(TArray<FString>& Lines)
{
 bool Good=true;auto C=[&](bool P,const TCHAR* N){Lines.Add(FString(P?TEXT("ok  feeder look: "):TEXT("FAIL feeder look: "))+N);Good&=P;};
 const FLook Sound=Look(true,false,0,0,false),Peek=Look(true,false,0,0,true),Fault=Look(true,true,1,0,false),Open=Look(true,true,2,0,false);
 const FLook Iso=Look(true,true,3,0,false),Fused=Look(true,true,4,0,false),Test=Look(true,true,4,1.2,false),Done=Look(true,false,5,0,false);
 C(!Sound.bDoorOpen&&Sound.bHandleOn&&Sound.Red==1&&Sound.Green==0&&Sound.Volts==float(VoltsNormal)&&Sound.Amps==float(AmpsNormal)&&Sound.Tremble==0&&!Sound.bFuseBlown,
  TEXT("a sound feeder: door shut, handle ON, red lamp, both needles steady at their marks"));
 C(Peek.bDoorOpen&&Peek.bHandleOn&&Peek.Red==1&&Peek.Tremble==0&&!Look(true,true,1,0,true).bDoorOpen,TEXT("a look at a sound feeder opens the door on steady meters; a fault not yet measured keeps it shut"));
 C(!Fault.bDoorOpen&&Fault.bHandleOn&&Fault.Tremble==1&&Fault.Volts<Sound.Volts&&Fault.bFuseBlown,TEXT("a fault before measuring: still shut and closed, the line sagging and trembling"));
 C(Open.bDoorOpen&&Open.bHandleOn&&Open.Tremble==1&&Open.Red>0&&Open.Green==0&&Open.Volts==float(VoltsFault),TEXT("measured (stage 2): the door open, handle still ON, red lamp and needles trembling"));
 C(Iso.bDoorOpen&&!Iso.bHandleOn&&Iso.Red==0&&Iso.Green==1&&Iso.Volts==0&&Iso.Amps==0&&Iso.Tremble==0&&Iso.bFuseBlown,TEXT("isolated (stage 3): handle OFF, green lamp for red, both needles at zero, the blown carrier still in"));
 C(Fused.bDoorOpen&&!Fused.bHandleOn&&Fused.Green==1&&!Fused.bFuseBlown,TEXT("fuse replaced (stage 4): still open and OFF, the carrier clean"));
 C(Test.bDoorOpen&&Test.bHandleOn&&Test.Red==1&&Test.Green==0&&Test.Volts==float(VoltsNormal)&&Test.Tremble==0,TEXT("the test: handle ON again, red lamp, needles to their marks, the door open until it passes"));
 C(!Done.bDoorOpen&&Done.bHandleOn&&Done.Red==1&&!Look(true,true,5,0,false).bDoorOpen&&!Look(true,true,0,0,false).bDoorOpen,TEXT("restored (stage 5, or a fault the field has not taken up yet): shut and sound"));
 {
  bool bOld=true,bNew=true;
  for(int32 Stage=0;Stage<=5;++Stage)for(const bool bFault:{false,true}){bOld&=Look(false,bFault,Stage,0,false).bOldProps;bNew&=!Look(true,bFault,Stage,0,false).bOldProps;}
  IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.FeederV2"));
  C(bOld&&bNew&&V&&On()==(V->GetInt()!=0),TEXT("s47.look.FeederV2 is the switch: 0 gives the old feeder boxes back at every stage, anything else the enclosure"));
 }
 C(HandleAngle(1)==HandleDeg&&HandleAngle(0)==-HandleDeg&&HandleAngle(.5)==0&&HandleAngle(7)==HandleDeg&&HandleAngle(-1)==-HandleDeg,TEXT("the handle: 45 degrees up at ON, 45 down at OFF, level half way, never past its stops"));
 C(DoorAngle(0)==0&&DoorAngle(1)==DoorOpenDeg&&DoorAngle(.5)>0&&DoorAngle(.5)<DoorOpenDeg&&DoorAngle(2)==DoorOpenDeg&&DoorOpenDeg>90&&DoorOpenDeg<=125,TEXT("the door swings from shut to 118 degrees on its hinges and no further"));
 C(NeedleAngle(0)==-NeedleDeg&&NeedleAngle(1)==NeedleDeg&&NeedleAngle(.5)==0&&NeedleAngle(-5)>-NeedleDeg-5&&NeedleAngle(9)<NeedleDeg+7&&NeedleAngle(VoltsNormal)>NeedleAngle(VoltsFault),
  TEXT("the needles: zero at the left peg, full scale at the right, pegged just past either, a sagging line reads under a sound one"));
 {
  double Lo=1,Hi=-1;bool bSame=true;
  for(int32 I=0;I<400;++I){const double V=Tremble(I*.013);Lo=FMath::Min(Lo,V);Hi=FMath::Max(Hi,V);bSame&=V==Tremble(I*.013);}
  C(bSame&&Lo>=-1&&Hi<=1&&Hi-Lo>.8&&Tremble(NAN)==0,TEXT("the tremble is the same every time, within -1 to 1, and really moves"));
  // the unstable needle stays on the scale
  C(VoltsFault-.09>0&&VoltsFault+.09<VoltsNormal&&AmpsFault+.12<1,TEXT("a trembling voltmeter stays between zero and the sound mark"));
 }
 {
  float Peak=0,CalmPeak=0;bool bIn=true;
  for(int32 I=0;I<100;++I){const double T=I*.001;Peak=FMath::Max(Peak,ArcLevel(T,false));CalmPeak=FMath::Max(CalmPeak,ArcLevel(T,true));bIn&=ArcLevel(T,false)>=0&&ArcLevel(T,false)<=1;}
  C(bIn&&Peak==1&&ArcLevel(-.01,false)==0&&ArcLevel(ArcSeconds,false)==0&&ArcLevel(1,false)==0&&ArcLevel(.04,false)<.5f&&ArcSeconds>=.06&&ArcSeconds<=.12,
   TEXT("the arc: a 100 ms flash with a dip in it, nothing before or after"));
  C(CalmPeak<=.36f&&CalmPeak>.2f,TEXT("comfort mode: one soft pulse a third as bright"));
  C(ArcEmissive<=2.f&&LampEmissive<=1.f&&BulbEmissive<=1.2f&&PilotLumens<=5.f&&CvarDefaults(),TEXT("dim enough at one metre: emissive at most 2 (the arc, 100 ms) and about 1 (lamps), the caged lamp 14 lm, the arc 40 lm, the pilots 2.5 lm"));
 }
 C(FusePull(0)==0&&FusePull(.3)==9&&FusePull(.45)==9&&FusePull(.9)==0&&FusePull(2)==0&&!FuseAway(.2)&&FuseAway(.4)&&!FuseAway(.6),TEXT("the fuse change: the carrier 9 cm out of its clips, away a moment, pushed home within a second"));
 C(GripColour(1).R>.4f&&GripColour(1).G<.1f&&GripColour(0).R<.05f,TEXT("the grip is red with the switch closed, black open"));
 C(Photocell(.2,false)&&!Photocell(.4,false)&&Photocell(.4,true)&&!Photocell(.5,true)&&!Photocell(1,false),TEXT("the caged lamp's photocell: on under a third of daylight, off again over .45"));
 C(BoxW<=52&&AtX-BoxW/200.>7884.375&&AtX+BoxW/200.<7884.92&&AtY+BoxH/200.<.2275&&AtZ+BoxD/100.<=527.2695&&AtZ-.6>526.4,
  TEXT("the enclosure stands on the cabinet's door: inside its right side, clear of the service record and under the status print, 2 m in front of the fence"));
 return Good;
}

bool S47FeederLook::CvarDefaults()
{
 const IConsoleVariable* L=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.FeederLampLight"));
 const IConsoleVariable* A=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.FeederArcLight"));
 return L&&A&&L->GetFloat()<=40.f&&A->GetFloat()<=60.f;
}

// ---------- in the world ----------

void FS47FreeformWorld::MakeFeederLook(int32 Road)
{
 using namespace S47FeederLook;using namespace S47FeederLookLocal;
 if(FeederRig||!M||!M->Web||!FeederPanel||!FeederLever||!FeederLamp)return;
 AS47Web* W=M->Web.Get();
 const auto* Parent=W->Node(Road);if(!Parent||!Parent->Comp.IsValid())return;
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UStaticMesh* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 if(!Cube||!Cylinder||!Sphere||!Base){UE_LOG(LogTemp,Warning,TEXT("S47: feeder look: engine shapes or the lit material absent; the old feeder boxes stay"));return;}
 TSharedPtr<FS47FeederRig> R=MakeShared<FS47FeederRig>();
 // ---- materials: the substation's own where there is one, the world's lit material in a colour otherwise
 enum EMat{Olive,Dark,Galv,Copper,Grey,Black,CreamPaint,White,Red,Brass,Stick,Count};
 struct FPaint{const TCHAR* Asset;uint32 Colour;float Rough,Metal;};
 static const FPaint Paints[Count]={
  {TEXT("/Game/Substation/Materials/M_Substation_OlivePaint.M_Substation_OlivePaint"),0x39452f,.62f,0.f},
  {TEXT("/Game/Substation/Materials/M_Substation_DarkSteel.M_Substation_DarkSteel"),0x1b1d1c,.55f,.6f},
  {TEXT("/Game/Substation/Materials/M_Substation_GalvanizedSteel.M_Substation_GalvanizedSteel"),0x9a9d98,.45f,.85f},
  {TEXT("/Game/Substation/Materials/M_Substation_Copper.M_Substation_Copper"),0x9c5a34,.4f,.9f},
  {nullptr,0x858a82,.6f,0.f},{nullptr,0x0c0c0c,.5f,0.f},{nullptr,0xd8d2bc,.5f,0.f},{nullptr,0xdedbd0,.55f,0.f},{nullptr,0xa81f17,.5f,0.f},{nullptr,0x9a7a34,.35f,.9f},{nullptr,0xc08a22,.5f,0.f}};
 auto Flat=[&](uint32 Colour,float Rough,float Metal)
 {
  UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Base,W);
  Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Colour));Mid->SetScalarParameterValue(TEXT("Roughness"),Rough);Mid->SetScalarParameterValue(TEXT("Metalness"),Metal);
  Mid->SetScalarParameterValue(TEXT("Specular"),.45f);Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);Mid->SetScalarParameterValue(TEXT("UseMap"),0);
  return Mid;
 };
 UMaterialInterface* Mats[Count];int32 Own=0;
 for(int32 K=0;K<Count;++K)
 {
  UMaterialInterface* Found=Paints[K].Asset&&!PlainPaint()?LoadObject<UMaterialInterface>(nullptr,Paints[K].Asset):nullptr;
  if(Found)++Own;
  Mats[K]=Found?Found:Flat(Paints[K].Colour,Paints[K].Rough,Paints[K].Metal);
 }
 // ---- the frame: u to the right of one facing the door, v up, w out towards them, centimetres from the middle of the rim.
 // Unreal: +X is their left, +Y away from them into the cabinet, +Z up.
 auto L=[](double U,double V,double Wd){return FVector(-U,-Wd,V);};
 auto S=[](double Du,double Dv,double Dw){return FVector(Du,Dw,Dv);};
 auto Group=[&](USceneComponent* To,const TCHAR* Name,const FVector& At)
 {
  USceneComponent* G=NewObject<USceneComponent>(W,Name);G->SetMobility(EComponentMobility::Movable);G->SetupAttachment(To);G->SetRelativeLocation(At);G->RegisterComponent();return G;
 };
 USceneComponent* Root=NewObject<USceneComponent>(W,TEXT("FeederV2Root"));Root->SetMobility(EComponentMobility::Movable);Root->SetupAttachment(Parent->Comp.Get());Root->RegisterComponent();
 Root->SetWorldLocation(S47Three::ToUE(FVector(AtX,AtY,AtZ)));Root->SetWorldRotation(FQuat::Identity);Root->SetWorldScale3D(FVector::OneVector);
 int32 Made=0;
 auto Part=[&](USceneComponent* To,UStaticMesh* Mesh,UMaterialInterface* Mat,const FVector& At,const FVector& SizeCm,const FQuat& Turn,bool bShadow)
 {
  UStaticMeshComponent* P=NewObject<UStaticMeshComponent>(W,*FString::Printf(TEXT("FeederV2Part%d"),Made++));
  P->SetMobility(EComponentMobility::Movable);P->SetupAttachment(To);P->SetStaticMesh(Mesh);P->SetMaterial(0,Mat);
  // seen, never touched: the use boxes and the cabinet's blocker have the touching
  P->SetCollisionEnabled(ECollisionEnabled::NoCollision);P->SetCollisionResponseToAllChannels(ECR_Ignore);P->SetGenerateOverlapEvents(false);P->SetCanEverAffectNavigation(false);
  P->SetCastShadow(bShadow);P->SetRelativeLocation(At);P->SetRelativeRotation(Turn);P->SetRelativeScale3D(SizeCm/100.);P->RegisterComponent();
  return P;
 };
 auto Bx=[&](USceneComponent* To,UMaterialInterface* Mat,const FVector& At,const FVector& SizeCm,const FQuat& Turn=FQuat::Identity,bool bShadow=false){return Part(To,Cube,Mat,At,SizeCm,Turn,bShadow);};
 // the engine's cylinder: 1 m across and long, along its own Z
 auto Cy=[&](USceneComponent* To,UMaterialInterface* Mat,const FVector& At,double Dia,double Len,const FVector& Axis){return Part(To,Cylinder,Mat,At,FVector(Dia,Dia,Len),FRotationMatrix::MakeFromZ(Axis).ToQuat(),false);};
 const FVector AxU(1,0,0),AxW(0,1,0),AxV(0,0,1);
 const FColor Ink(22,22,20),Paper(226,222,206),SignRed(170,28,20);
 // text faces its own +X: yaw -90 turns that out of the door towards the reader, +90 into the cabinet (the door's inside)
 auto Text=[&](USceneComponent* To,const TCHAR* Words,const FVector& At,float SizeCm,const FColor& Colour,bool bInside=false)
 {
  UTextRenderComponent* T=NewObject<UTextRenderComponent>(W,*FString::Printf(TEXT("FeederV2Text%d"),Made++));T->SetupAttachment(To);T->SetMobility(EComponentMobility::Movable);
  T->SetText(FText::FromString(Words));T->SetTextRenderColor(Colour);T->SetWorldSize(SizeCm);T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
  T->SetCollisionEnabled(ECollisionEnabled::NoCollision);T->SetCastShadow(false);T->SetRelativeLocation(At);T->SetRelativeRotation(FRotator(0,bInside?90:-90,0));T->RegisterComponent();
 };
 // ---- the box: four walls, a drip hood, hinge barrels, the conduit down to the plinth
 const double Hw=BoxW/2,Hh=BoxH/2,Mid=-BoxD/2;
 Bx(Root,Mats[Olive],L(0,Hh-Wall/2,Mid),S(BoxW,Wall,BoxD),FQuat::Identity,true);
 Bx(Root,Mats[Olive],L(0,-Hh+Wall/2,Mid),S(BoxW,Wall,BoxD),FQuat::Identity,true);
 Bx(Root,Mats[Olive],L(-Hw+Wall/2,0,Mid),S(Wall,BoxH-2*Wall,BoxD),FQuat::Identity,true);
 Bx(Root,Mats[Olive],L(Hw-Wall/2,0,Mid),S(Wall,BoxH-2*Wall,BoxD),FQuat::Identity,true);
 Bx(Root,Mats[Olive],L(0,Hh+.55,-6.2),S(BoxW+4,1.0,21.5));
 for(const double V:{-30.,0.,30.})Cy(Root,Mats[Galv],L(Hw+.9,V,1.3),1.8,9,AxV);
 {
  // the plinth's top is 87.5 cm under the rim's middle (world y -1.10)
  const double Floor=(-1.10-AtY)*100.;
  Cy(Root,Mats[Galv],L(12,(-Hh+Floor)/2,-8),3.2,-Hh-Floor,AxV);Cy(Root,Mats[Dark],L(12,-Hh-1.2,-8),4.6,2.4,AxV);Cy(Root,Mats[Galv],L(12,Floor+.4,-8),6.4,.8,AxV);
 }
 // ---- the dead-front panel, its face 10.5 cm behind the rim
 const double Face=-PanelBack+.5;
 auto F=[&](double U,double V,double Proud){return L(U,V,Face+Proud);};
 Bx(Root,Mats[Grey],L(0,0,-PanelBack),S(BoxW-2*Wall,BoxH-2*Wall,1.0));
 for(const double U:{-22.5,22.5})for(const double V:{-40.3,40.3})Cy(Root,Mats[Galv],F(U,V,.2),1.2,.4,AxW);
 // the meters: a black case, a cream dial with seven marks, a needle on its pivot
 for(int32 K=0;K<2;++K)
 {
  const double U=K==0?-11.5:11.5,Pv=27.4;
  Bx(Root,Mats[Black],F(U,31,1.0),S(15,13.5,2.0));
  Bx(Root,Mats[CreamPaint],F(U,31.6,2.05),S(12.6,9.6,.15));
  for(int32 T=0;T<7;++T)
  {
   const double Deg=-NeedleDeg+T*15.,Rad=FMath::DegreesToRadians(Deg);
   Bx(Root,Mats[Black],F(U+7.2*FMath::Sin(Rad),Pv+7.2*FMath::Cos(Rad),2.15),S(T%3==0?.3:.2,1.1,.1),FQuat(AxW,-Rad));
  }
  if(K==0){const double Rad=FMath::DegreesToRadians(NeedleAngle(VoltsNormal));Bx(Root,Mats[Red],F(U+6.1*FMath::Sin(Rad),Pv+6.1*FMath::Cos(Rad),2.16),S(.35,1.0,.1),FQuat(AxW,-Rad));}
  USceneComponent* Needle=Group(Root,K==0?TEXT("FeederV2NeedleVolts"):TEXT("FeederV2NeedleAmps"),F(U,Pv,2.3));
  Bx(Needle,Mats[Black],FVector(0,0,3.1),S(.22,6.2,.12));
  Cy(Root,Mats[Black],F(U,Pv,2.45),1.2,.5,AxW);
  Text(Root,K==0?TEXT("kV"):TEXT("A"),F(U,29.9,2.2),1.2f,Ink);
  Text(Root,K==0?TEXT("LINE VOLTS"):TEXT("LOAD AMPS"),F(U,22.4,.15),1.05f,Ink);
  (K==0?R->NeedleV:R->NeedleA)=Needle;
 }
 // the pilot lamps: red, line on; green, open
 for(int32 K=0;K<2;++K)
 {
  const double U=K==0?-6.5:6.5;
  Cy(Root,Mats[Galv],F(U,17.5,.6),4.4,1.2,AxW);
  UMaterialInstanceDynamic* Lens=Flat(K==0?0x4a0b08:0x0b3a12,.15f,0.f);
  Part(Root,Sphere,Lens,F(U,17.5,1.3),FVector(3.4,2.2,3.4),FQuat::Identity,false);
  Text(Root,K==0?TEXT("LINE ON"):TEXT("OPEN"),F(U,14.2,.15),.95f,Ink);
  (K==0?R->RedMat:R->GreenMat)=Lens;
 }
 // the operating handle: a dark plate with its slot, ON over OFF, the lever on a pivot a centimetre behind the face
 Bx(Root,Mats[Dark],F(-4,-1.5,.3),S(18,25,.6));
 Bx(Root,Mats[Black],F(-8,-1.5,.65),S(3.6,19,.12));
 Text(Root,TEXT("ON"),F(.5,6.2,.75),2.3f,Paper);Text(Root,TEXT("OFF"),F(.5,-9.2,.75),2.3f,Paper);Text(Root,TEXT("FEEDER SW-1"),F(.5,-1.5,.75),.8f,Paper);
 {
  USceneComponent* Handle=Group(Root,TEXT("FeederV2Handle"),L(-8,-1.5,-PanelBack-.5));
  Bx(Handle,Mats[Galv],FVector(0,-4.75,0),FVector(2.0,9.5,1.4));
  UMaterialInstanceDynamic* Grip=Flat(0xb3261c,.45f,0.f);
  Part(Handle,Cylinder,Grip,FVector(0,-9.5,0),FVector(3.0,3.0,9.0),FRotationMatrix::MakeFromZ(AxU).ToQuat(),false);
  R->Handle=Handle;R->GripMat=Grip;
 }
 // the arc: a point at the slot over the pivot, dark and put away until the blades part
 {
  UMaterialInstanceDynamic* Arc=Flat(0x05070a,.3f,0.f);
  UStaticMeshComponent* Ball=Part(Root,Sphere,Arc,F(-8,3,.5),FVector(2.2,2.2,2.2),FQuat::Identity,false);
  Ball->SetVisibility(false);R->ArcBall=Ball;R->ArcMat=Arc;
 }
 // the key interlock (it also covers the old cabinet lock's tip, which reaches a centimetre through the panel there)
 Cy(Root,Mats[Galv],F(10,7.5,1.0),6.4,2.0,AxW);Bx(Root,Mats[Black],F(10,7.5,2.02),S(.5,2.0,.1));Text(Root,TEXT("KEY INTERLOCK"),F(10,3.0,.15),.8f,Ink);
 // the three fuse carriers: a base, copper clips, a porcelain carrier with brass ends and a grip; the middle one comes out
 UMaterialInstanceDynamic* Porcelain=Flat(Cream,.25f,0.f);
 for(int32 K=-1;K<=1;++K)
 {
  const double U=14.*K,V=-29;
  Bx(Root,Mats[Dark],F(U,V,.3),S(9.5,19,.6));
  for(const double Dv:{-7.2,7.2})Bx(Root,Mats[Copper],F(U,V+Dv,1.8),S(5.6,2.2,2.4));
  USceneComponent* Carrier=Group(Root,*FString::Printf(TEXT("FeederV2Carrier%d"),K+1),F(U,V,0));
  UMaterialInstanceDynamic* Body=K==0?Flat(Cream,.25f,0.f):Porcelain;
  Bx(Carrier,Body,FVector(0,-3.0,0),FVector(5.2,4.6,11.5));Bx(Carrier,Body,FVector(0,-5.9,0),FVector(6.4,1.4,3.2));
  for(const double Dv:{-5.,5.})Bx(Carrier,Mats[Brass],FVector(0,-3.0,Dv),FVector(5.4,4.8,1.4));
  Text(Root,K<0?TEXT("A"):K==0?TEXT("B"):TEXT("C"),F(U,-17.4,.15),1.6f,Ink);
  if(K==0){R->Fuse=Carrier;R->FuseMat=Body;R->FuseHome=Carrier->GetRelativeLocation();}
 }
 Text(Root,TEXT("CONTROL FUSES  5 A"),F(0,-40.6,.15),1.0f,Ink);
 // ---- the door on its hinges at the right-hand edge. In the door's own terms: x from the hinge to the latch edge, out from its
 // middle plane towards one facing it shut, z up.
 USceneComponent* Door=Group(Root,TEXT("FeederV2Door"),L(Hw,0,.2+DoorThick/2));R->Door=Door;
 auto D=[](double X,double Z,double Out){return FVector(X,-Out,Z);};
 const double Front=DoorThick/2;
 Bx(Door,Mats[Olive],D(Hw,0,0),FVector(BoxW+.6,DoorThick,BoxH-.2),FQuat::Identity,true); // its top 1.5 mm under the hood, so it swings clear of it
 // DANGER / HIGH VOLTAGE
 Bx(Door,Mats[White],D(Hw,24,Front+.15),FVector(26,.3,17));Bx(Door,Mats[Red],D(Hw,29.2,Front+.2),FVector(25,.3,5.6));
 Text(Door,TEXT("DANGER"),D(Hw,29.2,Front+.45),3.6f,Paper);Text(Door,TEXT("HIGH VOLTAGE"),D(Hw,22.8,Front+.4),2.3f,Ink);Text(Door,TEXT("AUTHORIZED PERSONNEL ONLY"),D(Hw,18.2,Front+.4),.95f,SignRed);
 // the operating plate
 Bx(Door,Mats[Galv],D(Hw,6.5,Front+.12),FVector(27,.25,8.4));
 Text(Door,TEXT("CALICHE FEEDER"),D(Hw,9.0,Front+.35),1.7f,Ink);Text(Door,TEXT("ISOLATION SWITCH  SW-1"),D(Hw,6.5,Front+.35),1.25f,Ink);Text(Door,TEXT("FUSED / 3 POLE / 7.2 KV"),D(Hw,4.2,Front+.35),1.0f,Ink);
 // louvres low on the door
 Bx(Door,Mats[Dark],D(Hw,-24.2,Front+.1),FVector(24,.2,17));
 for(int32 K=0;K<6;++K)Bx(Door,Mats[Olive],D(Hw,-31.+K*2.7,Front+.75),FVector(22.5,1.7,.5),FQuat(AxU,FMath::DegreesToRadians(30.)));
 // the quarter-turn latch, the hasp and its padlock at the free edge
 Cy(Door,Mats[Galv],D(46.5,0,Front+.4),4.2,.8,AxW);Bx(Door,Mats[Black],D(46.5,0,Front+1.6),FVector(1.6,1.6,9));
 Bx(Door,Mats[Galv],D(48.2,-14,Front+.2),FVector(6.5,.4,3.6));Bx(Door,Mats[Galv],D(50.4,-14,Front+1.3),FVector(1.2,2.2,2.4));
 Bx(Door,Mats[Brass],D(50.4,-19.4,Front+1.4),FVector(4.2,1.9,3.8));
 for(const double X:{49.4,51.4})Cy(Door,Mats[Galv],D(X,-16.1,Front+1.4),.6,3.2,AxV);
 Cy(Door,Mats[Galv],D(50.4,-14.5,Front+1.4),.6,2.6,AxU);
 // inside the door: the fuse stick in two clips and the operating order
 const double Back=-DoorThick/2;
 for(const double Z:{-10.,22.})Bx(Door,Mats[Galv],D(40,Z,Back-.8),FVector(3,1.6,1.4));
 Cy(Door,Mats[Stick],D(40,6,Back-1.8),1.8,44,AxV);Cy(Door,Mats[Black],D(40,-11,Back-1.8),2.2,10,AxV);Bx(Door,Mats[Dark],D(41.2,28.6,Back-1.8),FVector(4.2,1.2,1.6));
 Bx(Door,Mats[White],D(15,8,Back-.1),FVector(17,.2,25));
 {
  static const TCHAR* const Order[]={TEXT("OPERATING ORDER"),TEXT("1  MEASURE"),TEXT("2  OPEN SWITCH"),TEXT("3  REPLACE FUSE"),TEXT("4  CLOSE / TEST")};
  for(int32 K=0;K<5;++K)Text(Door,Order[K],D(15,17.-K*3.3,Back-.3),K==0?1.1f:.95f,Ink,true);
  Text(Door,TEXT("SWITCH OFF BEFORE"),D(15,-.6,Back-.3),.8f,SignRed,true);Text(Door,TEXT("PULLING FUSES"),D(15,-2.4,Back-.3),.8f,SignRed,true);
 }
 // ---- the caged lamp on a conduit over the box's right-hand end, with its photocell
 {
  const double U=19,Out=10;
  Cy(Root,Mats[Galv],L(U,Hh+6.75,-10),2.2,11.5,AxV);Cy(Root,Mats[Galv],L(U,Hh+12.5,-.5),2.2,21,AxW);Cy(Root,Mats[Black],L(U,Hh+14.3,-10),2.0,2.0,AxV);
  Cy(Root,Mats[Dark],L(U,Hh+10.7,Out),7.5,2.4,AxV);
  UMaterialInstanceDynamic* Bulb=Flat(0xcfc8b4,.2f,0.f);
  Part(Root,Sphere,Bulb,L(U,Hh+6.8,Out),FVector(5.2,5.2,6.5),FQuat::Identity,false);R->BulbMat=Bulb;
  for(int32 K=0;K<4;++K){const double A=K*UE_DOUBLE_PI/2;Cy(Root,Mats[Galv],L(U+3.3*FMath::Cos(A),Hh+6.0,Out+3.3*FMath::Sin(A)),.35,8,AxV);}
  Cy(Root,Mats[Galv],L(U,Hh+2.1,Out),6.9,.3,AxV);
  UPointLightComponent* Light=NewObject<UPointLightComponent>(W,TEXT("FeederV2CageLight"));
  Light->SetMobility(EComponentMobility::Movable);Light->SetupAttachment(Root);Light->SetIntensityUnits(ELightUnits::Lumens);Light->SetIntensity(0);
  Light->SetLightColor(BulbGlow);Light->SetAttenuationRadius(260);Light->SetSourceRadius(2.f);Light->SetCastShadows(false);Light->SetVolumetricScatteringIntensity(0);
  Light->SetRelativeLocation(L(U,Hh+1.,Out+2));Light->SetVisibility(false);Light->RegisterComponent();R->CageLight=Light;
 }
 {
  // the two pilots' own small glow on the panel, and the arc's flash in front of the slot
  UPointLightComponent* Pilot=NewObject<UPointLightComponent>(W,TEXT("FeederV2PilotLight"));
  Pilot->SetMobility(EComponentMobility::Movable);Pilot->SetupAttachment(Root);Pilot->SetIntensityUnits(ELightUnits::Lumens);Pilot->SetIntensity(0);
  Pilot->SetAttenuationRadius(90);Pilot->SetSourceRadius(1.f);Pilot->SetCastShadows(false);Pilot->SetVolumetricScatteringIntensity(0);
  Pilot->SetRelativeLocation(F(0,17.5,5));Pilot->SetVisibility(false);Pilot->RegisterComponent();R->PilotLight=Pilot;
  UPointLightComponent* Arc=NewObject<UPointLightComponent>(W,TEXT("FeederV2ArcLight"));
  Arc->SetMobility(EComponentMobility::Movable);Arc->SetupAttachment(Root);Arc->SetIntensityUnits(ELightUnits::Lumens);Arc->SetIntensity(0);Arc->SetLightColor(ArcGlow);
  Arc->SetAttenuationRadius(320);Arc->SetSourceRadius(1.5f);Arc->SetCastShadows(false);Arc->SetVolumetricScatteringIntensity(0);
  Arc->SetRelativeLocation(F(-8,3,6));Arc->SetVisibility(false);Arc->RegisterComponent();R->ArcLight=Arc;
 }
 // ---- one use box over the enclosure for the same use (the three old boxes keep theirs), hidden in game as they are now
 R->UseBox=Box(TEXT("FreeformFeederV2Use"),FVector(AtX,AtY,AtZ+(BoxD-DoorThick-.2)/200.),FVector(BoxW/100.,BoxH/100.,(BoxD+DoorThick+.2)/100.),0x39452f,Road);
 if(R->UseBox)
 {
  M->Web->MarkUsable(R->UseBox.I,TEXT("ff:feeder"));
  if(const auto* N=W->Node(R->UseBox.I))if(auto* P=Cast<UPrimitiveComponent>(N->Comp.Get())){P->SetHiddenInGame(true);P->SetCastShadow(false);}
 }
 if(const auto* N=W->Node(FeederLever.I))if(USceneComponent* P=N->Comp.Get()){R->LeverComp=P;R->LeverRest=P->GetRelativeTransform();}
 R->RoadObj=W->ObjAt(Road);R->Root=Root;
 // what the old look shows there: the lever on the cabinet and the Story follow-up's fixture with its windows and handles
 R->Wanted={TEXT("prop:substationLever"),TEXT("substationField:SM_SubstationField_TestFixture"),TEXT("T02EnclosedFixture"),TEXT("T02PanelIndicator"),TEXT("T02IsolationResponse"),
  TEXT("T02AuxiliaryResponse"),TEXT("T02IsolationHandle"),TEXT("T02AuxiliaryHandle"),TEXT("T02ReportPlate")};
 FeederRig=R;
 UE_LOG(LogTemp,Display,TEXT("S47: feeder look made: enclosure %.0f x %.0f x %.1f cm, rim at (%.3f %.3f %.3f), %d parts, %d of 4 substation materials%s"),
  BoxW,BoxH,BoxD,AtX,AtY,AtZ,Made,Own,PlainPaint()?TEXT(" (plain paint asked for)"):TEXT(""));
}

void FS47FreeformWorld::FeederPeek(){if(FeederRig)FeederRig->Peek=4.5;}

bool FS47FreeformWorld::ApplyFeederLook()
{
 FS47FeederRig* R=FeederRig.Get();if(!R||!M||!M->Web)return false;
 const bool bOwn=S47FeederLook::On()&&R->Root.IsValid()&&bActive; // a Freeform session's look only
 // the three old boxes: use boxes only while the enclosure shows; the lever back at the size it was made in
 for(const FS47Obj& O:{FeederPanel,FeederLever,FeederLamp})
  if(O)if(const auto* N=O.W->Node(O.I))if(auto* P=Cast<UPrimitiveComponent>(N->Comp.Get()))if(P->bHiddenInGame!=bOwn)P->SetHiddenInGame(bOwn);
 if(bOwn&&!R->bOwns)if(USceneComponent* P=R->LeverComp.Get())P->SetRelativeTransform(R->LeverRest);
 for(const auto& Pair:R->Old)if(UPrimitiveComponent* P=Pair.Key.Get()){const bool bHide=bOwn||Pair.Value;if(P->bHiddenInGame!=bHide)P->SetHiddenInGame(bHide);}
 // the enclosure's own use box: there with the enclosure only (Apply has just laid every part's collision by the session)
 if(R->UseBox)if(const auto* N=R->UseBox.W->Node(R->UseBox.I))if(auto* P=Cast<UPrimitiveComponent>(N->Comp.Get()))
  P->SetCollisionEnabled(bOwn&&bActive?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 R->bOwns=bOwn;
 return bOwn;
}

FS47FreeformWorld::FFeederLookSnapshot FS47FreeformWorld::FeederLookSnapshot() const
{
 FFeederLookSnapshot S;const FS47FeederRig* R=FeederRig.Get();if(!R)return S;
 S.bMade=R->Root.IsValid()&&R->Door.IsValid()&&R->Handle.IsValid()&&R->NeedleV.IsValid()&&R->NeedleA.IsValid()&&R->Fuse.IsValid();
 S.bShown=S.bMade&&R->bShown&&R->Root->IsVisible();S.OldParts=R->Old.Num();
 S.bOldHidden=true;
 for(const FS47Obj& O:{FeederPanel,FeederLever,FeederLamp})
 {
  const auto* N=O?O.W->Node(O.I):nullptr;const UPrimitiveComponent* P=N?Cast<UPrimitiveComponent>(N->Comp.Get()):nullptr;
  S.bOldHidden&=P&&P->bHiddenInGame;
 }
 for(const auto& Pair:R->Old)if(const UPrimitiveComponent* P=Pair.Key.Get())S.bOldHidden&=P->bHiddenInGame;
 S.DoorDeg=S47FeederLook::DoorAngle(R->DoorK);S.HandleDeg=S47FeederLook::HandleAngle(R->HandleK);
 S.VoltsDeg=S47FeederLook::NeedleAngle(R->Volts);S.AmpsDeg=S47FeederLook::NeedleAngle(R->Amps);
 S.Red=float(R->Red);S.Green=float(R->Green);
 if(const UPointLightComponent* L=R->CageLight.Get())S.CageLumens=L->IsVisible()?L->Intensity:0.f;
 if(const UPointLightComponent* L=R->ArcLight.Get())S.ArcLumens=L->IsVisible()?L->Intensity:0.f;
 return S;
}

void FS47FreeformWorld::StepFeederLook(double Dt)
{
 using namespace S47FeederLook;using namespace S47FeederLookLocal;
 FS47FeederRig* R=FeederRig.Get();if(!R||!M||!M->Web||!M->Freeform)return;
 USceneComponent* Root=R->Root.Get();if(!Root)return;
 // the old look's parts are made by the substation after this one: looked for once a second until they are all there (or half a minute)
 if(!R->Wanted.IsEmpty()&&R->ScanTries<30&&(R->ScanIn-=FMath::Max(Dt,0.))<=0)
 {
  R->ScanIn=1.;++R->ScanTries;
  for(int32 K=R->Wanted.Num()-1;K>=0;--K)
   if(const FS47Obj O=R->RoadObj.Find(R->Wanted[K]))if(const auto* N=O.W->Node(O.I))if(auto* P=Cast<UPrimitiveComponent>(N->Comp.Get()))
   {const bool bWasHidden=P->bHiddenInGame;R->Old.Emplace(P,bWasHidden);R->Wanted.RemoveAt(K);}
 }
 const bool bOwn=ApplyFeederLook();
 const bool bShow=bOwn&&bActive&&R->RoadObj.Shown();
 if(bShow!=R->bShown||!R->bSynced){R->bShown=bShow;Root->SetVisibility(bShow,true);Root->SetHiddenInGame(!bShow,true);if(UStaticMeshComponent* Ball=R->ArcBall.Get())Ball->SetVisibility(false);}
 const bool bFault=M->Freeform->PowerFault();
 const bool bHeld=M->Freeform->Held()||M->bPausedByMenu;
 const double Tick=bHeld||!FMath::IsFinite(Dt)?0.:FMath::Clamp(Dt,0.,.1);
 if(R->Peek>0)R->Peek=FMath::Max(0.,R->Peek-Tick);
 const FLook Want=Look(true,bFault,Feeder,FeederSeconds,R->Peek>0);
 const FVector Spot(AtX,AtY,AtZ);
 const bool bHear=bShow&&R->bSynced&&M->Audio&&M->Player&&FVector::Dist(M->Player->Pos,Spot)<SoundReach;
 auto Snd=[&](const TCHAR* Name,const TCHAR* Else,float Gain,float Rate,float When=0.f)
 {
  if(!bHear)return;
  FS47Sound O;O.At=Spot;O.Gain=Gain;O.Rate=Rate;O.When=When;M->Audio->Sfx(M->Audio->Or(Name,Else),O);
 };
 if(!bShow||!R->bSynced)
 {
  // out of sight, or first seen: everything where the state has it, no sound, no arc
  R->DoorK=Want.bDoorOpen?1:0;R->HandleK=Want.bHandleOn?1:0;R->Volts=Want.Volts;R->Amps=Want.Amps;R->VoltsV=R->AmpsV=0;R->ArcT=R->FuseT=-1;R->Red=Want.Red;R->Green=Want.Green;
 }
 else
 {
  // ---- what has just changed, and what is heard and seen of it
  if(Want.bDoorOpen!=R->bWasDoorOpen&&Want.bDoorOpen){Snd(TEXT("metalTap"),TEXT("click"),.55f,.8f);Snd(TEXT("doorCreak1"),TEXT("doorCreak0"),.22f,1.35f,.08f);}
  if(Want.bHandleOn!=R->bWasHandleOn)
  {
   if(!Want.bHandleOn)
   {
    // thrown open: a heavy clack, the blades part with an arc if the line was on them
    Snd(TEXT("rack_switch"),TEXT("switch"),1.f,.7f);Snd(TEXT("thudSoft"),TEXT("click"),.5f,1.3f,.02f);
    if(R->WasStage<=2&&R->bWasFault)
    {
     R->ArcT=0;
     if(bHear){FS47Sound O;O.At=Spot;O.Gain=M->Flow&&M->Flow->bCalmFlash?.3f:.55f;O.Rate=1.15f;O.When=.03f;O.Dur=.32f;M->Audio->Sfx(S47ArrayWork::Synth(M->Audio.Get(),TEXT("arc")),O);}
    }
   }
   else{Snd(TEXT("rack_switch"),TEXT("switch"),.9f,.6f);Snd(TEXT("thudSoft"),TEXT("click"),.65f,.95f,.03f);} // closed: a lower clunk
  }
  // the fuse: stage 3 to 4 with the fault still on is the change (a click out of the clips, a firmer clack home)
  if(bFault&&R->bWasFault&&R->WasStage==3&&Feeder==4){R->FuseT=0;Snd(TEXT("click"),TEXT("switch"),.7f,.85f);Snd(TEXT("switch"),TEXT("click"),.85f,.75f,.88f);Snd(TEXT("metalTap"),TEXT("click"),.35f,1.2f,.9f);}
  // ---- motion
  const double DoorWas=R->DoorK;
  R->DoorK=FMath::Clamp(R->DoorK+(Want.bDoorOpen?Tick/.6:-Tick/.5),0.,1.);
  if(DoorWas>0&&R->DoorK<=0){Snd(TEXT("doorClose"),TEXT("doorMetal"),.4f,1.3f);Snd(TEXT("metalTap"),TEXT("click"),.5f,.75f,.05f);} // shut: the door on its frame, the latch
  R->HandleK=FMath::Clamp(R->HandleK+(Want.bHandleOn?Tick:-Tick)/.11,0.,1.);
  if(R->ArcT>=0){R->ArcT+=Tick;if(R->ArcT>=ArcSeconds)R->ArcT=-1;}
  if(R->FuseT>=0){R->FuseT+=Tick;if(R->FuseT>=1.)R->FuseT=-1;}
  R->Time+=Tick;
  // the needles: a sprung movement with a little overshoot, so they settle as they come up and drop onto their pegs
  const double WantV=Want.Volts+.09*Want.Tremble*Tremble(R->Time),WantA=Want.Amps+.12*Want.Tremble*Tremble(R->Time*1.37+2.1);
  for(double Left=Tick;Left>1e-6;Left-=.01)
  {
   const double H=FMath::Min(Left,.01);
   R->VoltsV+=(140.*(WantV-R->Volts)-13.*R->VoltsV)*H;R->Volts=FMath::Clamp(R->Volts+R->VoltsV*H,-.04,1.06);
   R->AmpsV+=(140.*(WantA-R->Amps)-13.*R->AmpsV)*H;R->Amps=FMath::Clamp(R->Amps+R->AmpsV*H,-.04,1.06);
  }
  // the pilots: a filament's rise and fall; the red one wavers with an unstable line
  const double RedWant=Want.Red*(1.-.45*Want.Tremble*(.5+.5*Tremble(R->Time*.8+.7)));
  R->Red+=(RedWant-R->Red)*(1.-FMath::Exp(-Tick/(RedWant>R->Red?.035:.09)));R->Green+=(Want.Green-R->Green)*(1.-FMath::Exp(-Tick/(Want.Green>R->Green?.035:.09)));
 }
 R->bSynced=true;R->bWasDoorOpen=Want.bDoorOpen;R->bWasHandleOn=Want.bHandleOn;R->bWasFault=bFault;R->WasStage=Feeder;
 if(!bShow)
 {
  for(const auto& Lt:{R->PilotLight,R->ArcLight,R->CageLight})if(UPointLightComponent* P=Lt.Get()){P->SetIntensity(0);P->SetVisibility(false);}
  R->ArcNow=0;return;
 }
 // ---- the parts as they stand now. Turns about the engine's axes: the door about Z (from +X towards the reader is negative), the handle
 // about X (its arm lies out along -Y; up is negative), a needle about Y (to the reader's right is negative).
 if(USceneComponent* P=R->Door.Get())P->SetRelativeRotation(FQuat(FVector::ZAxisVector,-FMath::DegreesToRadians(DoorAngle(R->DoorK))));
 if(USceneComponent* P=R->Handle.Get())P->SetRelativeRotation(FQuat(FVector::XAxisVector,-FMath::DegreesToRadians(HandleAngle(R->HandleK))));
 if(USceneComponent* P=R->NeedleV.Get())P->SetRelativeRotation(FQuat(FVector::YAxisVector,-FMath::DegreesToRadians(NeedleAngle(R->Volts))));
 if(USceneComponent* P=R->NeedleA.Get())P->SetRelativeRotation(FQuat(FVector::YAxisVector,-FMath::DegreesToRadians(NeedleAngle(R->Amps))));
 if(UMaterialInstanceDynamic* Mid=R->GripMat.Get())Mid->SetVectorParameterValue(TEXT("Color"),GripColour(R->HandleK));
 if(USceneComponent* P=R->Fuse.Get())
 {
  const bool bAway=R->FuseT>=0&&FuseAway(R->FuseT);
  P->SetRelativeLocation(R->FuseHome+FVector(0,-FusePull(R->FuseT),0));
  if(P->IsVisible()==bAway)P->SetVisibility(!bAway,true);
  // sooty while blown, and on its way out; clean once the new one is in hand
  const bool bSooty=R->FuseT>=0?R->FuseT<.43:Want.bFuseBlown;
  if(UMaterialInstanceDynamic* Mid=R->FuseMat.Get())Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(bSooty?Soot:Cream));
 }
 const float RedK=float(R->Red*R->Red),GreenK=float(R->Green*R->Green);
 if(UMaterialInstanceDynamic* Mid=R->RedMat.Get())Mid->SetVectorParameterValue(TEXT("Emissive"),RedGlow*FMath::Lerp(.03f,LampEmissive,RedK));
 if(UMaterialInstanceDynamic* Mid=R->GreenMat.Get())Mid->SetVectorParameterValue(TEXT("Emissive"),GreenGlow*FMath::Lerp(.03f,LampEmissive*.85f,GreenK));
 if(UPointLightComponent* P=R->PilotLight.Get())
 {
  // seen only with the door open: shut, the pilots are behind steel
  const float K=FMath::Max(RedK,GreenK)*float(FMath::Clamp(R->DoorK*3.,0.,1.));
  P->SetLightColor(RedK>=GreenK?RedGlow:GreenGlow);P->SetIntensity(PilotLumens*K);P->SetVisibility(K>.01f);
 }
 // the arc: 100 ms as the handle goes down (held at its peak for a picture with s47.look.FeederArcHold 1)
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const float Arc=ArcHold()&&!Want.bHandleOn&&bFault?(bCalm?.35f:1.f):R->ArcT>=0?ArcLevel(R->ArcT,bCalm):0.f;
 R->ArcNow=Arc;
 if(UMaterialInstanceDynamic* Mid=R->ArcMat.Get())Mid->SetVectorParameterValue(TEXT("Emissive"),ArcGlow*(ArcEmissive*Arc));
 if(UStaticMeshComponent* Ball=R->ArcBall.Get())if(Ball->IsVisible()!=(Arc>0))Ball->SetVisibility(Arc>0);
 if(UPointLightComponent* P=R->ArcLight.Get()){const bool bLit=Arc>0&&ArcLumens()>0;P->SetIntensity(bLit?ArcLumens()*Arc:0.f);P->SetVisibility(bLit);}
 // the caged lamp: on its photocell from dusk, a filament's rise; it wavers a little while the line is unstable
 const double Daylight=M->Life&&M->Life->Sky.IsValid()?M->Life->Sky->DaylightGame:1.;
 R->bCage=Photocell(Daylight,R->bCage);
 const double CageWant=R->bCage?1.-.18*Want.Tremble*(.5+.5*Tremble(R->Time*1.3)):0.;
 R->Cage+=(CageWant-R->Cage)*(1.-FMath::Exp(-FMath::Max(Tick,1e-4)/.25));
 const float CageK=float(R->Cage*R->Cage);
 if(UMaterialInstanceDynamic* Mid=R->BulbMat.Get())Mid->SetVectorParameterValue(TEXT("Emissive"),BulbGlow*FMath::Lerp(0.f,BulbEmissive,CageK));
 if(UPointLightComponent* P=R->CageLight.Get()){const bool bLit=CageK>.01f&&LampLumens()>0;P->SetIntensity(bLit?LampLumens()*CageK:0.f);P->SetVisibility(bLit);}
}
