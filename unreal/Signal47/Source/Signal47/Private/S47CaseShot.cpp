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
#include "S47Walker.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"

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
  { FIn X=In;X.bMoments=false;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bHeadMotion=false;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bDriving=true;bNo&=!Decide(X,Why);bNo&=FCString::Strcmp(Why,TEXT("in the truck"))==0; }
  { FIn X=In;X.bMenu=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bCinematic=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bTaken=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bHeld=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bLens=true;bNo&=!Decide(X,Why); }
  { FIn X=In;X.DistM=MaxDistM+1;bNo&=!Decide(X,Why); }
  { FIn X=In;X.bLight=true;X.DistM=1.0;const bool bNear=!Decide(X,Why);X.DistM=MinLightM+.5;const bool bFar=Decide(X,Why);X.bLight=false;X.DistM=1.0;bNo&=bNear&&bFar&&Decide(X,Why);} // N-40: a light grab aimed within 3 m of the eye (the hide the player stands in) is refused; the door grab is not
  Check(bOk&&bNo,TEXT("given with all clear; refused with the switch off, reduced motion, Camera moments off, in the truck, a menu, a cinematic, a taking, a held camera, the lens or far off"));
 }
 // ---- the player's input breaks it ----
 Check(!Broken(0,0,0)&&!Broken(.01,.01,.1)&&Broken(.2,0,0)&&Broken(0,-.2,0)&&Broken(0,0,.8),TEXT("a small drift of the mouse leaves it; a turn of the look or a step breaks it"));
 return bAll;
}
