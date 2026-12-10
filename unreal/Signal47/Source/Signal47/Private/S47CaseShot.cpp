#include "S47CaseShot.h"
#include "S47Abduction.h"
#include "S47Away.h"
#include "S47CameraMoment.h"
#include "S47FieldCamera.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Story.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47CaseShot,Log,All);

// CASE-SHOT-20261204 (N-11): the week case's two camera grabs on the camera moment (S47CaseShot.h).

static TAutoConsoleVariable<int32> CVarCaseShot(TEXT("s47.week.CaseShot"),1,TEXT("CASE-SHOT-20261204 (N-11, PLAN-CHECK-2 without the arm): 1 the week case's two camera grabs: when the door bursts (the shed's, the sacristy's) the view eases onto it for 1.2 s with the field of view narrowed 15 %; when the searcher's light sweeps over the hiding place the player is in, 1.0 s. At most one of each a case, broken by the player's input, never in the truck, never with Camera moments or Head motion off. 0 = as before (no grab)."),ECVF_Default);

bool S47CaseShot::On(){return CVarCaseShot.GetValueOnAnyThread()!=0;}
const TCHAR* S47CaseShot::KindName(EKind K){return K==EKind::Door?TEXT("door"):TEXT("light");}
double S47CaseShot::WholeOf(EKind K){return K==EKind::Door?DoorWhole:LightWhole;}
double S47CaseShot::FovShare(EKind K){return K==EKind::Door?DoorFov:LightFov;}

void S47CaseShot::Shape(EKind K,double& In,double& Hold,double& Out)
{
 In=K==EKind::Door?.25:.2;Out=K==EKind::Door?.35:.3;
 Hold=WholeOf(K)-In-Out;
}

bool S47CaseShot::FreeFor(const FBook& B,EKind K,int32 Night,const FString& Tag)
{
 if(B.Night!=Night||B.Tag!=Tag)return true;
 return K==EKind::Door?!B.bDoor:!B.bLight;
}

void S47CaseShot::Use(FBook& B,EKind K,int32 Night,const FString& Tag)
{
 if(B.Night!=Night||B.Tag!=Tag){B=FBook();B.Night=Night;B.Tag=Tag;}
 if(K==EKind::Door)B.bDoor=true;else B.bLight=true;
}

bool S47CaseShot::Decide(const FIn& In,const TCHAR*& Why)
{
 Why=TEXT("");
 if(!In.bOn){Why=TEXT("s47.week.CaseShot is 0");return false;}
 if(!In.bMoments){Why=TEXT("Camera moments is off");return false;}
 if(!In.bHeadMotion){Why=TEXT("reduced motion (Head motion and bumps off)");return false;}
 if(In.bDriving){Why=TEXT("in the truck");return false;}
 if(In.bMenu){Why=TEXT("a menu, a modal or a held night");return false;}
 if(In.bCinematic){Why=TEXT("a cinematic");return false;}
 if(In.bTaken){Why=TEXT("being taken");return false;}
 if(In.bHeld){Why=TEXT("the camera is held or layered by something else");return false;}
 if(In.bLens){Why=TEXT("looking through the field camera");return false;}
 if(In.bLight&&In.DistM<MinLightM){Why=TEXT("the aim is at the player's own place");return false;} // N-40: under 3 m the look would swing at random
 if(!FMath::IsFinite(In.DistM)||In.DistM>MaxDistM){Why=TEXT("too far from the place");return false;}
 return true;
}

bool S47CaseShot::Broken(double DYawRad,double DPitchRad,double MovedM)
{
 return FMath::Abs(DYawRad)+FMath::Abs(DPitchRad)>BreakLookRad||MovedM>BreakMoveM;
}

namespace S47CaseShotLocal
{
 struct FState
 {
  TWeakObjectPtr<US47Main> Main;
  TWeakObjectPtr<AS47Walker> Walker;
  TSharedPtr<FS47CameraMoment> Moment;
  S47CaseShot::FBook Book;
  S47CaseShot::EKind Kind=S47CaseShot::EKind::Door;
  double Yaw0=0,Pitch0=0,X0=0,Z0=0;
  bool bBroken=false;
  // Breach arm visual components (attached to the shed door's Hinge/JambRoot)
  TWeakObjectPtr<AS47Web> ArmWeb;
  TWeakObjectPtr<USceneComponent> ArmJamb,ArmPivot;
  TWeakObjectPtr<UStaticMeshComponent> ArmUpper,ArmLower,ArmPalm;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> ArmFingers;
  TStrongObjectPtr<UMaterialInstanceDynamic> ShadowMat,PaleMat;
  S47CaseShot::EArmStyle ArmStyle=S47CaseShot::EArmStyle::ShadowFingers;
  bool bArmLive=false,bArmUsesSc02=false;
 };
 // (never destroyed: its moment would be stopped at the engine's exit, with the walker already gone)
 FState& St(){static FState* S=new FState();return *S;}

 S47CaseShot::FIn Gather(US47Main* M,const FVector& At)
 {
  S47CaseShot::FIn In;
  In.bOn=S47CaseShot::On();
  AS47Walker* W=M?M->Player.Get():nullptr;
  if(!M||!W||!M->Freeform){In.DistM=1e9;return In;}
  In.bMoments=!M->Flow||M->Flow->bCameraMoments;
  In.bHeadMotion=!M->Flow||M->Flow->bHeadMotion;
  In.bDriving=M->World&&M->World->bDriving;
  In.bMenu=M->bPausedByMenu||M->ModalOpen()||M->Freeform->Held();
  In.bHeld=W->bCameraHeld||(bool(W->ViewLayer)&&!S47CaseShot::Live());
  In.bCinematic=M->Story&&M->Story->IsCinematic();
  In.bTaken=(M->Freeform->Taken&&M->Freeform->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy());
  In.bLens=M->FieldCamera&&M->FieldCamera->bRaised;
  In.DistM=FMath::Sqrt(FMath::Square(W->Pos.X-At.X)+FMath::Square(W->Pos.Z-At.Z));
  return In;
 }

 bool Start(US47Main* M,S47CaseShot::EKind K,const FVector& At,FString& Why)
 {
  FState& S=St();
  AS47Walker* W=M->Player.Get();
  if(!W){Why=TEXT("no walker");return false;}
  const double PlayerFov=double(W->Fov);
  FS47CameraSnap Snap;
  Snap.At=At;Snap.Fov=PlayerFov*S47CaseShot::FovShare(K);
  S47CaseShot::Shape(K,Snap.In,Snap.Hold,Snap.Out);
  if(!(Snap.Fov>=S47CameraMoment::FovMin&&Snap.Fov<=S47CameraMoment::FovMax)){Why=TEXT("the field of view is outside the camera moment's limits");return false;}
  if(!S.Moment.IsValid()||S.Main.Get()!=M){if(S.Moment.IsValid())S.Moment->Stop();S.Moment=MakeShared<FS47CameraMoment>(M);S.Main=M;}
  if(!S.Moment->Start(Snap,Why))return false;
  S.Walker=W;S.Kind=K;S.Yaw0=W->Yaw;S.Pitch0=W->Pitch;S.X0=W->Pos.X;S.Z0=W->Pos.Z;S.bBroken=false;
  UE_LOG(LogS47CaseShot,Display,TEXT("S47: case shot %s %.1fs"),S47CaseShot::KindName(K),Snap.In+Snap.Hold+Snap.Out);
  return true;
 }
}

// A moment left live for a walker that is gone or changed (a new world, a load) must not block later grabs: it is let go.
static void DropStale(US47Main* M)
{
 using namespace S47CaseShotLocal;
 FState& S=St();
 if(!S.Moment.IsValid())return;
 AS47Walker* W=M?M->Player.Get():nullptr;
 if(!M||!W||S.Main.Get()!=M||S.Walker.Get()!=W){S.Moment->Stop();S.Moment.Reset();S.Walker.Reset();S.Main.Reset();}
}

void S47CaseShot::ResetSession()
{
 S47CaseShotLocal::FState& S=S47CaseShotLocal::St();
 if(S.Moment.IsValid())S.Moment->Stop();
 S.Moment.Reset();S.Walker.Reset();S.Main.Reset();S.Book=FBook();S.bBroken=false;
 HideBreachArm();
 S.ShadowMat.Reset();S.PaleMat.Reset();
 S.ArmWeb.Reset();S.ArmJamb.Reset();S.ArmPivot.Reset();
 S.ArmUpper.Reset();S.ArmLower.Reset();S.ArmPalm.Reset();S.ArmFingers.Reset();
}

bool S47CaseShot::Live(){const S47CaseShotLocal::FState& S=S47CaseShotLocal::St();return S.Moment.IsValid()&&S.Moment->Live();}

bool S47CaseShot::Offer(US47Main* M,EKind K,const FVector& At,int32 Night,const FString& Tag)
{
 using namespace S47CaseShotLocal;
 if(!On()||!M)return false;
 FState& S=St();
 DropStale(M);
 if(!FreeFor(S.Book,K,Night,Tag)||Live())return false; // (once a case; one at a time, said nowhere: the other is simply not given)
 const TCHAR* Why=TEXT("");
 FIn GIn=Gather(M,At);GIn.bLight=K==EKind::Light;
 if(!Decide(GIn,Why)){UE_LOG(LogS47CaseShot,Display,TEXT("S47: case shot %s: not given: %s"),KindName(K),Why);return false;}
 FString StartWhy;
 if(!Start(M,K,At,StartWhy)){UE_LOG(LogS47CaseShot,Display,TEXT("S47: case shot %s: not given: the camera would not start: %s"),KindName(K),*StartWhy);return false;}
 Use(S.Book,K,Night,Tag);
 return true;
}

bool S47CaseShot::Force(US47Main* M,EKind K,const FVector& At,FString& Why)
{
 using namespace S47CaseShotLocal;
 if(!M){Why=TEXT("no game");return false;}
 DropStale(M);
 if(Live()){Why=TEXT("a grab is under way");return false;}
 FIn In=Gather(M,At);In.bOn=true;In.DistM=0;
 const TCHAR* W=TEXT("");
 if(!Decide(In,W)){Why=W;return false;}
 return Start(M,K,At,Why);
}

void S47CaseShot::Step(US47Main* M)
{
 using namespace S47CaseShotLocal;
 FState& S=St();
 DropStale(M);
 if(!S.Moment.IsValid()||!S.Moment->Live()||S.bBroken||!M||S.Main.Get()!=M)return;
 AS47Walker* W=M->Player.Get();
 if(!W)return;
 const double DYaw=FMath::UnwindRadians(W->Yaw-S.Yaw0);
 const double Moved=FMath::Sqrt(FMath::Square(W->Pos.X-S.X0)+FMath::Square(W->Pos.Z-S.Z0));
 if(!Broken(DYaw,W->Pitch-S.Pitch0,Moved))return;
 S.bBroken=true;
 S.Moment->Release(BreakOut);
 UE_LOG(LogS47CaseShot,Display,TEXT("S47: case shot %s: broken by the player's input"),KindName(S.Kind));
}

const TCHAR* S47CaseShot::ArmStyleName(EArmStyle Style)
{
 switch(Style)
 {
 case EArmStyle::ShadowFingers:return TEXT("shadow_fingers");
 case EArmStyle::FullBacklitArm:return TEXT("full_backlit_arm");
 }
 return TEXT("shadow_fingers");
}

S47CaseShot::FBreachArmPose S47CaseShot::BreachArmPose(double AgeS,bool bMoments,bool bHeadMotion,EArmStyle Style)
{
 FBreachArmPose Out;Out.Style=Style;
 if(!bMoments||!FMath::IsFinite(AgeS)||AgeS<0.||AgeS>=BreachArmSeconds)return Out;
 const bool bSoft=!bHeadMotion;
 const double InS=bSoft?.50:.14;
 const double OutS=bSoft?.50:.42;
 const double InU=FMath::Clamp(AgeS/InS,0.,1.);
 const double OutU=FMath::Clamp((BreachArmSeconds-AgeS)/OutS,0.,1.);
 const double EaseIn=bSoft?InU*InU*(3.-2.*InU):1.-(1.-InU)*(1.-InU);
 const double EaseOut=OutU*OutU*(3.-2.*OutU);
 Out.Alpha=FMath::Clamp(FMath::Min(EaseIn,EaseOut),0.,1.);
 const double BaseReach=Style==EArmStyle::FullBacklitArm?42.:20.;
 Out.ReachOutCm=Out.Alpha*BaseReach*(bSoft?.4:1.);
 Out.CurlDeg=Out.Alpha*(Style==EArmStyle::FullBacklitArm?58.:68.)*(bSoft?.65:1.);
 Out.bVisible=Out.Alpha>.001;
 return Out;
}

namespace S47CaseShotLocal
{
 bool LiveWorldOk(US47Main* M){return !IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting()&&IsValid(M)&&IsValid(M->Web);}

 UMaterialInstanceDynamic* MakeArmMat(AS47Web* Web,uint32 Rgb,float Rough)
 {
  UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if(!Base||!Web)return nullptr;
  UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Base,Web);
  Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Rgb));
  Mid->SetScalarParameterValue(TEXT("Roughness"),Rough);
  Mid->SetScalarParameterValue(TEXT("NativeLighting"),1.f);
  return Mid;
 }

 UStaticMeshComponent* MakeArmPart(AS47Web* Web,USceneComponent* Parent,UStaticMesh* Mesh)
 {
  auto* C=NewObject<UStaticMeshComponent>(Web);
  C->SetMobility(EComponentMobility::Movable);
  C->SetupAttachment(Parent);
  C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCollisionResponseToAllChannels(ECR_Ignore);
  C->SetCastShadow(true);
  C->SetReceivesDecals(false);
  C->SetVisibility(false);
  C->RegisterComponent();
  return C;
 }

 bool EnsureArmRig(US47Main* M,USceneComponent* JambRoot)
 {
  FState& S=St();
  if(!LiveWorldOk(M)||!JambRoot)return false;
  AS47Web* Web=M->Web.Get();
  if(S.ArmPivot.IsValid()&&S.ArmWeb.Get()==Web&&S.ArmJamb.Get()==JambRoot&&S.ArmPalm.IsValid()&&S.ArmFingers.Num()==5&&S.ShadowMat.IsValid()&&S.PaleMat.IsValid())return true;
  if(USceneComponent* OldPivot=S.ArmPivot.Get())OldPivot->SetVisibility(false,true);
  UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
  UStaticMesh* Cyl=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  if(!Cube||!Cyl)return false;
  const TCHAR* Sc02UpPkg=TEXT("/Game/Signal47/HorrorSC02/SM_SC02_PaleUpperArm");
  const TCHAR* Sc02LoPkg=TEXT("/Game/Signal47/HorrorSC02/SM_SC02_PaleLowerArm");
  UStaticMesh* UpperMesh=FPackageName::DoesPackageExist(Sc02UpPkg)?LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Signal47/HorrorSC02/SM_SC02_PaleUpperArm.SM_SC02_PaleUpperArm")):nullptr;
  UStaticMesh* LowerMesh=FPackageName::DoesPackageExist(Sc02LoPkg)?LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Signal47/HorrorSC02/SM_SC02_PaleLowerArm.SM_SC02_PaleLowerArm")):nullptr;
  S.bArmUsesSc02=UpperMesh!=nullptr&&LowerMesh!=nullptr;
  if(!UpperMesh)UpperMesh=Cyl;
  if(!LowerMesh)LowerMesh=Cyl;
  auto* Pivot=NewObject<USceneComponent>(Web);
  Pivot->SetMobility(EComponentMobility::Movable);
  Pivot->SetupAttachment(JambRoot);
  Pivot->RegisterComponent();
  S.ArmWeb=Web;S.ArmJamb=JambRoot;S.ArmPivot=Pivot;
  S.ArmUpper=MakeArmPart(Web,Pivot,UpperMesh);
  S.ArmLower=MakeArmPart(Web,Pivot,LowerMesh);
  S.ArmPalm=MakeArmPart(Web,Pivot,Cube);
  S.ArmFingers.Reset();
  for(int32 Fi=0;Fi<5;++Fi)S.ArmFingers.Add(MakeArmPart(Web,Pivot,Cyl));
  S.ShadowMat.Reset(MakeArmMat(Web,0x0c0e11,0.86f));
  UMaterialInterface* Sc02Skin=FPackageName::DoesPackageExist(TEXT("/Game/Signal47/HorrorSC02/Materials/M_SC02_PaleSkin"))?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Signal47/HorrorSC02/Materials/M_SC02_PaleSkin.M_SC02_PaleSkin")):nullptr;
  S.PaleMat.Reset(MakeArmMat(Web,0xa3aaaf,0.68f));
  if(Sc02Skin&&S.ArmUpper.IsValid())S.ArmUpper->SetMaterial(0,Sc02Skin);
  return true;
 }
}

void S47CaseShot::ShowBreachArm(US47Main* M,USceneComponent* JambRoot,EArmStyle Style)
{
 StepBreachArm(M,JambRoot,0.01,Style);
}

void S47CaseShot::StepBreachArm(US47Main* M,USceneComponent* JambRoot,double AgeS,EArmStyle Style)
{
 using namespace S47CaseShotLocal;
 const bool bMoments=!M||!M->Flow||M->Flow->bCameraMoments;
 const bool bHead=!M||!M->Flow||M->Flow->bHeadMotion;
 const FBreachArmPose Pose=BreachArmPose(AgeS,bMoments,bHead,Style);
 if(!Pose.bVisible){HideBreachArm();return;}
 if(!EnsureArmRig(M,JambRoot))return;
 FState& S=St();
 S.ArmStyle=Style;S.bArmLive=true;
 const bool bFull=Style==EArmStyle::FullBacklitArm;
 UMaterialInterface* Mat=bFull?Cast<UMaterialInterface>(S.PaleMat.Get()):Cast<UMaterialInterface>(S.ShadowMat.Get());
 if(bFull&&S.bArmUsesSc02)
 {
  if(UMaterialInterface* Sc02Skin=FPackageName::DoesPackageExist(TEXT("/Game/Signal47/HorrorSC02/Materials/M_SC02_PaleSkin"))?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Signal47/HorrorSC02/Materials/M_SC02_PaleSkin.M_SC02_PaleSkin")):nullptr)
   Mat=Sc02Skin;
 }
 // Jamb anchor: right-hand latch jamb relative to FS47FarmShedDoor::Hinge (+X east = 96 cm, +Y south/outward, +Z up = 118 cm).
 if(USceneComponent* Pivot=S.ArmPivot.Get())
 {
  Pivot->SetRelativeLocation(FVector(96.0,-2.0+Pose.ReachOutCm*0.35,118.0));
  Pivot->SetVisibility(true,true);
 }
 if(auto* Up=S.ArmUpper.Get())
 {
  if(Mat)Up->SetMaterial(0,Mat);
  Up->SetVisibility(bFull);Up->SetHiddenInGame(!bFull);
  if(bFull)
  {
   Up->SetRelativeLocation(FVector(-6.0,-28.0+Pose.ReachOutCm*0.25,10.0));
   Up->SetRelativeRotation(FRotator(68.0,-18.0,0.0));
   Up->SetRelativeScale3D(S.bArmUsesSc02?FVector(0.92,0.92,0.92):FVector(0.11,0.11,0.42));
  }
 }
 if(auto* Lo=S.ArmLower.Get())
 {
  if(Mat)Lo->SetMaterial(0,Mat);
  Lo->SetVisibility(true);Lo->SetHiddenInGame(false);
  const double ForeOut=bFull?-10.0+Pose.ReachOutCm*0.65:-12.0+Pose.ReachOutCm*0.30;
  Lo->SetRelativeLocation(FVector(bFull?-2.0:1.5,ForeOut,bFull?2.0:0.0));
  Lo->SetRelativeRotation(FRotator(bFull?78.0:86.0,bFull?-12.0:-6.0,0.0));
  Lo->SetRelativeScale3D(S.bArmUsesSc02?FVector(0.88,0.88,0.88):FVector(0.085,0.085,0.38));
 }
 if(auto* Palm=S.ArmPalm.Get())
 {
  if(Mat)Palm->SetMaterial(0,Mat);
  Palm->SetVisibility(true);Palm->SetHiddenInGame(false);
  Palm->SetRelativeLocation(FVector(1.5,3.5+Pose.ReachOutCm*0.20,0.0));
  Palm->SetRelativeRotation(FRotator(0.0,-Pose.CurlDeg*0.25,0.0));
  Palm->SetRelativeScale3D(FVector(0.032,0.095,0.105));
 }
 // 5 long articulated fingers wrapping around the outer (+Y) face of the latch jamb toward +X.
 const double FingerZ[5]={4.4,2.0,-0.4,-2.8,-5.2};
 const double FingerLen[5]={0.115,0.132,0.125,0.105,0.088};
 const double FingerPitch[5]={8.0,2.0,-4.0,-10.0,-32.0};
 for(int32 Fi=0;Fi<S.ArmFingers.Num();++Fi)if(auto* F=S.ArmFingers[Fi].Get())
 {
  if(Mat)F->SetMaterial(0,Mat);
  F->SetVisibility(true);F->SetHiddenInGame(false);
  const double Curl=Pose.CurlDeg*(Fi==4?0.55:1.0);
  F->SetRelativeLocation(FVector(3.8+Pose.ReachOutCm*0.08,7.0+Pose.ReachOutCm*0.24,FingerZ[Fi]));
  F->SetRelativeRotation(FRotator(90.0+FingerPitch[Fi],-Curl,0.0));
  F->SetRelativeScale3D(FVector(0.022,0.020,FingerLen[Fi]));
 }
}

void S47CaseShot::HideBreachArm()
{
 using namespace S47CaseShotLocal;
 FState& S=St();
 S.bArmLive=false;
 if(IsEngineExitRequested()||GExitPurge||IsGarbageCollecting())
 {
  S.ShadowMat.Reset();S.PaleMat.Reset();
  return;
 }
 const auto Hide=[](UStaticMeshComponent* C){if(C){C->SetVisibility(false);C->SetHiddenInGame(true);}};
 Hide(S.ArmUpper.Get());Hide(S.ArmLower.Get());Hide(S.ArmPalm.Get());
 for(const auto& F:S.ArmFingers)Hide(F.Get());
 if(USceneComponent* Pivot=S.ArmPivot.Get())Pivot->SetVisibility(false,true);
}

bool S47CaseShot::BreachArmLive(){return S47CaseShotLocal::St().bArmLive;}

bool S47CaseShot::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("case shot: ")+What);};
 // ---- the shape ----
 {
  bool bShape=true;
  for(const EKind K:{EKind::Door,EKind::Light})
  {
   double I=0,H=0,O=0;Shape(K,I,H,O);
   bShape&=I>0&&H>0&&O>0&&FMath::IsNearlyEqual(I+H+O,WholeOf(K))&&I+H+O<MostWhole&&I+H+O>=S47CameraMoment::LeastSeconds;
  }
  Check(bShape,TEXT("each grab is in, hold and out, under 1.5 s"));
  Check(FMath::IsNearlyEqual(WholeOf(EKind::Door),1.2)&&FMath::IsNearlyEqual(FovShare(EKind::Door),.85)&&WholeOf(EKind::Light)<=1.01&&FovShare(EKind::Light)>FovShare(EKind::Door),TEXT("the door: 1.2 s and the field of view narrowed 15 %; the light: about 1 s, less"));
  double I=0,H=0,O=0;Shape(EKind::Door,I,H,O);
  Check(S47CameraMoment::Curve(I+H+O,I,H,O)==0&&S47CameraMoment::Curve(I,I,H,O)==1,TEXT("on the camera moment's own curve: all in after the move in, nothing left at the end"));
 }
 // ---- once a case, two at most ----
 {
  FBook B;
  const bool bFresh=FreeFor(B,EKind::Door,7,TEXT("shed"))&&FreeFor(B,EKind::Light,7,TEXT("shed"));
  Use(B,EKind::Door,7,TEXT("shed"));
  const bool bOne=!FreeFor(B,EKind::Door,7,TEXT("shed"))&&FreeFor(B,EKind::Light,7,TEXT("shed"))&&B.Count()==1;
  Use(B,EKind::Light,7,TEXT("shed"));
  const bool bTwo=!FreeFor(B,EKind::Door,7,TEXT("shed"))&&!FreeFor(B,EKind::Light,7,TEXT("shed"))&&B.Count()==2;
  const bool bOther=FreeFor(B,EKind::Door,12,TEXT("church"))&&FreeFor(B,EKind::Door,7,TEXT("church"));
  FBook C=B;Use(C,EKind::Door,12,TEXT("church"));
  Check(bFresh&&bOne&&bTwo&&bOther&&C.Count()==1,TEXT("one grab of each kind in a case, two at most; another case starts again"));
 }
 // ---- refusals ----
 {
  const TCHAR* Why=TEXT("");
  FIn In;
  const bool bOk=Decide(In,Why);
  bool bNo=true;
  { FIn X=In;X.bOn=false;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bMoments=false;bNo&=!Decide(X,Why)&&*Why!=0; }
  { FIn X=In;X.bHeadMotion=false;bNo&=!Decide(X,Why)&&*Why!=0; }
  { FIn X=In;X.bDriving=true;bNo&=!Decide(X,Why);bNo&=FCString::Strcmp(Why,TEXT("in the truck"))==0; }
  { FIn X=In;X.bMenu=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bCinematic=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bTaken=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bHeld=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bLens=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.DistM=MaxDistM+1;bNo&=!Decide(X,Why); }
  { FIn X=In;X.DistM=FMath::Sqrt(-1.0);bNo&=!Decide(X,Why); }
  { FIn X=In;X.bLight=true;X.DistM=1.0;const bool bNear=!Decide(X,Why);X.DistM=MinLightM+.5;const bool bFar=Decide(X,Why);X.bLight=false;X.DistM=1.0;bNo&=bNear&&bFar&&Decide(X,Why);} // N-40: a light grab aimed within 3 m of the eye (the hide the player stands in) is refused; the door grab is not
  Check(bOk&&bNo,TEXT("given with all clear; refused with the switch off, reduced motion, Camera moments off, in the truck, a menu, a cinematic, a taking, a held camera, the lens or far off"));
 }
 // ---- the player's input breaks it ----
 {
  const double Nan=FMath::Sqrt(-1.0);
  Check(!Broken(0,0,0)&&!Broken(.01,.01,.1)&&!Broken(Nan,0,0)&&Broken(.2,0,0)&&Broken(0,-.2,0)&&Broken(0,0,.8),TEXT("a small drift of the mouse leaves it; a turn of the look or a step breaks it"));
 }
 // ---- breach arm visual: both styles, reduced motion gating, and clean teardown ----
 {
  const FBreachArmPose Shadow=BreachArmPose(.25,true,true,EArmStyle::ShadowFingers);
  const FBreachArmPose Full=BreachArmPose(.25,true,true,EArmStyle::FullBacklitArm);
  const FBreachArmPose AtZero=BreachArmPose(0.0,true,true,EArmStyle::ShadowFingers);
  const FBreachArmPose AtNan=BreachArmPose(FMath::Sqrt(-1.0),true,true,EArmStyle::ShadowFingers);
  const FBreachArmPose Before=BreachArmPose(-.05,true,true,EArmStyle::ShadowFingers);
  const FBreachArmPose After=BreachArmPose(BreachArmSeconds,true,true,EArmStyle::ShadowFingers);
  const bool bVariants=Shadow.bVisible&&Full.bVisible&&Shadow.Alpha>0&&Full.ReachOutCm>Shadow.ReachOutCm&&!AtZero.bVisible&&!AtNan.bVisible&&!Before.bVisible&&!After.bVisible
   &&FCString::Strcmp(ArmStyleName(EArmStyle::ShadowFingers),TEXT("shadow_fingers"))==0
   &&FCString::Strcmp(ArmStyleName(EArmStyle::FullBacklitArm),TEXT("full_backlit_arm"))==0;
  const FBreachArmPose NoMoments=BreachArmPose(.25,false,true,EArmStyle::ShadowFingers);
  const FBreachArmPose RushNormal=BreachArmPose(.08,true,true,EArmStyle::FullBacklitArm);
  const FBreachArmPose RushSoft=BreachArmPose(.08,true,false,EArmStyle::FullBacklitArm);
  const FBreachArmPose PeakNormal=BreachArmPose(.7,true,true,EArmStyle::FullBacklitArm);
  const FBreachArmPose PeakSoft=BreachArmPose(.7,true,false,EArmStyle::FullBacklitArm);
  const bool bReduced=!NoMoments.bVisible&&RushSoft.bVisible&&RushSoft.ReachOutCm<RushNormal.ReachOutCm
   &&PeakSoft.bVisible&&PeakSoft.ReachOutCm<PeakNormal.ReachOutCm&&PeakSoft.CurlDeg<PeakNormal.CurlDeg;
  FString ForceWhy;
  const bool bNullCalls=!Offer(nullptr,EKind::Door,FVector::ZeroVector,5,TEXT("shed"))&&!Force(nullptr,EKind::Door,FVector::ZeroVector,ForceWhy);
  ShowBreachArm(nullptr,nullptr,EArmStyle::FullBacklitArm);
  const bool bSafeNull=!BreachArmLive();
  HideBreachArm();
  const bool bTeardown=!BreachArmLive();
  Check(bVariants&&bReduced&&bNullCalls&&bSafeNull&&bTeardown,TEXT("breach arm supports shadow fingers and full backlit arm, gates on reduced motion, and tears down cleanly"));
 }
 return bAll;
}
