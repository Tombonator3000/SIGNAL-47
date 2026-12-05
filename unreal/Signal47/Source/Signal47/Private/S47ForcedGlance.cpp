#include "S47ForcedGlance.h"
#include "S47Abduction.h"
#include "S47Away.h"
#include "S47CameraMoment.h"
#include "S47EventScript.h"
#include "S47FieldCamera.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Gaze.h"
#include "S47Main.h"
#include "S47NightTally.h"
#include "S47Story.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47ForcedGlance,Log,All);

// FORCED-GLANCE-20261203 (PLAN item 13): the view drawn toward an anchor's sound for under a second, once a week at most (S47ForcedGlance.h).

static TAutoConsoleVariable<int32> CVarForcedGlance(TEXT("s47.gaze.ForcedGlance"),1,TEXT("FORCED-GLANCE-20261203 (PLAN item 13): 1 at most once an in-game week, right after an anchor's own sound where the thing will stand (farm:lamp_edge: the Pale One at the edge of the lamp's light), the view is eased 60-80% of the way toward it for at most s47.gaze.ForcedGlanceMaxSec, then handed back; never while driving, in menus, a cinematic or an abduction, with the field camera raised, with Camera moments or Head motion off, or with the source already within 15 degrees; close contact only from night 5 and 22:00. 0 = as before (no glance, no extra cue)."),ECVF_Default);
static TAutoConsoleVariable<float> CVarForcedGlanceMaxSec(TEXT("s47.gaze.ForcedGlanceMaxSec"),1.f,TEXT("FORCED-GLANCE-20261203: the forced glance's whole move (ease in, hold, ease back), seconds; clamped 0.3 to 1."),ECVF_Default);

bool S47ForcedGlance::On(){return CVarForcedGlance.GetValueOnAnyThread()!=0;}
double S47ForcedGlance::MaxSec()
{
 const double V=CVarForcedGlanceMaxSec.GetValueOnAnyThread();
 return FMath::IsFinite(V)?FMath::Clamp(V,MinSec,MostSec):MostSec;
}

bool S47ForcedGlance::CloseOpen(int32 Night,double HourOfDay){return Night>=CloseFromNight&&NightHour(HourOfDay)>=CloseFromHour;}

double S47ForcedGlance::ReachOf(double Draw01){return FMath::Lerp(ReachMin,ReachMax,FMath::Clamp(FMath::IsFinite(Draw01)?Draw01:0.,0.,1.));}

double S47ForcedGlance::ReachFor(double OffDeg,double Reach)
{
 const double R=FMath::Clamp(FMath::IsFinite(Reach)?Reach:ReachMin,0.,1.);
 if(!FMath::IsFinite(OffDeg)||OffDeg<=0)return R;
 return FMath::Min(R,MaxTurnDeg/OffDeg);
}

void S47ForcedGlance::Shape(double Whole,double& In,double& Hold,double& Out)
{
 const double W=FMath::Clamp(FMath::IsFinite(Whole)?Whole:MostSec,MinSec,MostSec);
 In=W*.35;Hold=W*.25;Out=W*.4;
}

void S47ForcedGlance::Use(FBook& B,int32 Seed,int32 Night){B.Seed=Seed;B.Night=FMath::Max(1,Night);B.Week=WeekOf(B.Night);}

bool S47ForcedGlance::StillFree(const FIn& In,const TCHAR*& Why)
{
 Why=TEXT("");
 if(!In.bOn){Why=TEXT("s47.gaze.ForcedGlance is 0");return false;}
 if(!In.bMoments){Why=TEXT("Camera moments is off");return false;}
 if(!In.bHeadMotion){Why=TEXT("Head motion and bumps is off (reduced motion)");return false;}
 if(In.bDriving){Why=TEXT("driving");return false;}
 if(In.bMenu){Why=TEXT("a menu, a modal or a held night");return false;}
 if(In.bCinematic){Why=TEXT("a cinematic");return false;}
 if(In.bTaken){Why=TEXT("being taken");return false;}
 if(In.bHeld){Why=TEXT("the camera is held or layered by something else");return false;}
 if(In.bLens){Why=TEXT("looking through the field camera");return false;}
 if(In.bDialogue){Why=TEXT("Dale is speaking");return false;}
 if(!FMath::IsFinite(In.OffDeg)||In.OffDeg<0){Why=TEXT("no line to the source");return false;}
 if(In.OffDeg<=InViewDeg){Why=TEXT("already in view");return false;}
 if(!(In.StandS>=MinStandS)){Why=TEXT("nothing stands there long enough");return false;}
 return true;
}

bool S47ForcedGlance::Decide(const FIn& In,const FBook& B,const TCHAR*& Why)
{
 if(!StillFree(In,Why))return false;
 if(In.bClose&&!CloseOpen(In.Night,In.HourOfDay)){Why=TEXT("close contact before night 5 or before 22:00");return false;}
 if(!FreeIn(B,In.Seed,In.Night)){Why=TEXT("one given this week already");return false;}
 if(!In.bNoDraw&&!(In.Tonight<ChanceTonight)){Why=TEXT("not tonight (the night's draw)");return false;}
 Why=TEXT("");
 return true;
}

namespace S47ForcedGlanceLocal
{
 struct FPending{bool bOn=false;FString Anchor;FVector At=FVector::ZeroVector;double Due=0,StandUntil=0;bool bClose=false;TFunction<void(US47Main*)> OnGiven;};
 struct FState
 {
  S47ForcedGlance::FBook Book;
  FPending Pend;
  int32 DrawNight=-1,DrawSeed=0;double Tonight=1,Reach=S47ForcedGlance::ReachMin;
 };
 FState& St(){static FState S;return S;}

 double HourOf(double Clock){return FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;}

 // Tonight's two draws, once a night (S47NightTally::Draw: the Hive's seed with s47.night.Seeded, FMath's without; kept for the night).
 void DrawTonight(int32 Seed,int32 Night)
 {
  FState& S=St();
  if(S.DrawNight==Night&&S.DrawSeed==Seed)return;
  S.DrawNight=Night;S.DrawSeed=Seed;
  S.Tonight=S47NightTally::Draw(Night,S47ForcedGlance::SaltTonight,Seed);
  S.Reach=S47ForcedGlance::ReachOf(S47NightTally::Draw(Night,S47ForcedGlance::SaltReach,Seed));
 }

 S47ForcedGlance::FIn Gather(US47Main* M,const FVector& AtScene,double StandS,bool bClose)
 {
  S47ForcedGlance::FIn In;
  In.bOn=S47ForcedGlance::On();
  In.bClose=bClose;In.StandS=StandS;
  AS47Walker* W=M?M->Player.Get():nullptr;
  if(!M||!W||!M->Freeform){In.OffDeg=-1;return In;}
  In.bMoments=!M->Flow||M->Flow->bCameraMoments;
  In.bHeadMotion=!M->Flow||M->Flow->bHeadMotion;
  In.bDriving=M->World&&M->World->bDriving;
  In.bMenu=M->bPausedByMenu||M->ModalOpen()||M->Freeform->Held();
  In.bDialogue=M->FieldRadio&&M->FieldRadio->DaleSpeaking();
  In.bHeld=W->bCameraHeld||bool(W->ViewLayer);
  In.bCinematic=M->Story&&M->Story->IsCinematic();
  In.bTaken=(M->Freeform->Taken&&M->Freeform->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy());
  In.bLens=M->FieldCamera&&M->FieldCamera->bRaised;
  In.OffDeg=S47Gaze::OffDeg(W->EyeUE(),W->ForwardUE(),S47Three::ToUE(AtScene));
  In.Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
  In.Seed=M->Freeform->Seed();
  In.HourOfDay=HourOf(M->Freeform->Clock());
  DrawTonight(In.Seed,In.Night);
  In.Tonight=St().Tonight;
  return In;
 }
}

bool S47ForcedGlance::Offer(US47Main* M,const TCHAR* Anchor,const FVector& AtScene,double StandS,bool bClose,bool bNoDraw,TFunction<void(US47Main*)> OnGiven)
{
 using namespace S47ForcedGlanceLocal;
 if(!On()||!M||AtScene.ContainsNaN())return false;
 FState& S=St();
 const TCHAR* Name=Anchor?Anchor:TEXT("?");
 const double Now=FPlatformTime::Seconds();
 if(S.Pend.bOn&&Stale(S.Pend.Due,Now))S.Pend=FPending(); // (a promise never stepped: dropped, never stuck)
 if(S.Pend.bOn)return false; // (one at a time; the first keeps its promise)
 FIn In=Gather(M,AtScene,StandS,bClose);
 In.bNoDraw=bNoDraw;
 const TCHAR* Why=TEXT("");
 if(!Decide(In,S.Book,Why))
 {
  UE_LOG(LogS47ForcedGlance,Display,TEXT("S47: forced glance %s: not given: %s"),Name,Why);
  return false;
 }
 S.Pend.bOn=true;S.Pend.Anchor=Name;S.Pend.At=AtScene;S.Pend.Due=Now+DelayS;S.Pend.StandUntil=Now+StandS;S.Pend.bClose=bClose;S.Pend.OnGiven=MoveTemp(OnGiven);
 return true;
}

void S47ForcedGlance::Cancel(const TCHAR* Anchor)
{
 S47ForcedGlanceLocal::FPending& P=S47ForcedGlanceLocal::St().Pend;
 if(P.bOn&&(!Anchor||P.Anchor==Anchor))P=S47ForcedGlanceLocal::FPending();
}

void S47ForcedGlance::Step(US47Main* M)
{
 using namespace S47ForcedGlanceLocal;
 FState& S=St();
 if(!S.Pend.bOn)return;
 const double Now=FPlatformTime::Seconds();
 if(Now<S.Pend.Due)return;
 const FPending P=S.Pend;
 S.Pend=FPending();
 if(!M||!M->Player||!M->Freeform)return;
 // (a pause or a hold between the cue and now: Step was not called, the wall clock ran on: dropped, never given on the way back)
 if(Stale(P.Due,Now)||M->bPausedByMenu||M->Freeform->Held())
 {
  UE_LOG(LogS47ForcedGlance,Display,TEXT("S47: forced glance %s: not given: late (%.1f s past due: paused or held between)"),*P.Anchor,Now-P.Due);
  return;
 }
 const FIn In=Gather(M,P.At,P.StandUntil-Now,P.bClose);
 const TCHAR* Why=TEXT("");
 if(!StillFree(In,Why))
 {
  UE_LOG(LogS47ForcedGlance,Display,TEXT("S47: forced glance %s: not given: %s (when due)"),*P.Anchor,Why);
  return;
 }
 FS47CameraSnap Snap;
 Snap.At=P.At;
 Shape(MaxSec(),Snap.In,Snap.Hold,Snap.Out);
 // The player's field of view exactly as it is (no push, never pulled in): one outside the camera moment's limits (the settings give
 // 60-90; a stored value or a zoom may differ) is not clamped: no glance then.
 const double PlayerFov=double(M->Player->Fov);
 if(!(PlayerFov>=S47CameraMoment::FovMin&&PlayerFov<=S47CameraMoment::FovMax))
 {
  UE_LOG(LogS47ForcedGlance,Display,TEXT("S47: forced glance %s: not given: the field of view %.0f is outside the camera moment's %.0f-%.0f"),*P.Anchor,PlayerFov,S47CameraMoment::FovMin,S47CameraMoment::FovMax);
  return;
 }
 Snap.Fov=PlayerFov;
 Snap.Reach=ReachFor(In.OffDeg,S.Reach);
 FString StartWhy;
 if(!S47EventScript::CameraSnap(M,Snap,StartWhy))
 {
  UE_LOG(LogS47ForcedGlance,Display,TEXT("S47: forced glance %s: not given: the camera would not start: %s"),*P.Anchor,*StartWhy);
  return;
 }
 Use(S.Book,In.Seed,In.Night);
 const double Whole=Snap.In+Snap.Hold+Snap.Out;
 UE_LOG(LogS47ForcedGlance,Display,TEXT("S47: forced glance %s %.0f deg %.2f s"),*P.Anchor,In.OffDeg*Snap.Reach,Whole);
 UE_LOG(LogS47ForcedGlance,Display,TEXT("S47: forced glance %s: the source was %.0f deg off, %.0f%% of the way (night %d, week %d)"),*P.Anchor,In.OffDeg,Snap.Reach*100.,In.Night,S.Book.Week);
 if(P.OnGiven)P.OnGiven(M); // GLANCE-PEAK-20261205: the anchor's own cue, only when the glance really starts
}

S47J::FObj S47ForcedGlance::Save()
{
 const FBook& B=S47ForcedGlanceLocal::St().Book;
 if(B.Week<=0)return S47J::FObj();
 S47J::FObj O=S47J::New();
 S47J::Set(O,TEXT("seed"),B.Seed);S47J::Set(O,TEXT("week"),B.Week);S47J::Set(O,TEXT("night"),B.Night);
 return O;
}

void S47ForcedGlance::Load(const S47J::FObj& O)
{
 S47ForcedGlanceLocal::FState& S=S47ForcedGlanceLocal::St();
 S=S47ForcedGlanceLocal::FState();
 if(!O.IsValid())return;
 S.Book.Seed=S47J::Int(O,TEXT("seed"));S.Book.Week=FMath::Max(0,S47J::Int(O,TEXT("week")));S.Book.Night=FMath::Max(0,S47J::Int(O,TEXT("night")));
}

bool S47ForcedGlance::SelfTest(TArray<FString>& Lines)
{
 using namespace S47ForcedGlanceLocal;
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("forced glance: ")+What);};
 const TCHAR* Why=TEXT("");
 // ---- the move: never over a second, never under the camera moment's least, eased (no snap) ----
 {
  bool bOk=true;
  for(const double W:{-1.,0.,.1,.3,.6,1.,1.5,9.})
  {
   double I=0,H=0,O=0;Shape(W,I,H,O);
   const double Whole=I+H+O;
   bOk&=I>0&&O>0&&H>=0&&Whole<=MostSec+1e-9&&Whole>=MinSec-1e-9&&Whole>=S47CameraMoment::LeastSeconds-1e-9&&O>=I;
  }
  double I=0,H=0,O=0;Shape(1.,I,H,O);
  bOk&=FMath::IsNearlyEqual(I+H+O,1.);
  Check(bOk,TEXT("the whole move is 0.3 to 1 s whatever is asked, with a way in and a slower way back"));
  // the ease: the turn's share rises smoothly (smoothstep) from 0, no step larger than a sixtieth's worth of a linear ramp's double
  double Last=0,MaxStep=0;
  for(double T=0;T<=I;T+=1./240.){const double K=S47CameraMoment::Curve(T,I,H,O);MaxStep=FMath::Max(MaxStep,K-Last);Last=K;}
  const double First=S47CameraMoment::Curve(1./60.,I,H,O);
  Check(First<.05&&MaxStep<(1./240.)/I*1.6&&S47CameraMoment::Curve(I+H+O,I,H,O)==0,TEXT("eased in (nothing much in the first frame), never a jump, and back to the player's own look at the end"));
 }
 // ---- the reach: 60-80% of the angle, at most 90 degrees turned ----
 {
  Check(FMath::IsNearlyEqual(ReachOf(0),ReachMin)&&FMath::IsNearlyEqual(ReachOf(.99999),ReachMax,1e-4)&&FMath::IsNearlyEqual(ReachOf(-3),ReachMin)&&FMath::IsNearlyEqual(ReachOf(7),ReachMax),TEXT("tonight's draw gives 60 to 80% of the angle, clamped"));
  Check(FMath::IsNearlyEqual(ReachFor(70,.7),.7)&&FMath::IsNearlyEqual(ReachFor(170,.8)*170,MaxTurnDeg)&&ReachFor(170,.8)<.8,TEXT("70 degrees off: 70% turned (49); 170 off: no more than 90 degrees turned"));
  const double Left=70-70*ReachFor(70,ReachMax);
  Check(Left>10&&Left<S47Gaze::GlanceDeg,TEXT("a thing 70 degrees off is brought within the glimpse (35), not handed to the seen cone: the rest is the player's"));
  FS47CameraSnap Sn;Check(Sn.Reach==1,TEXT("a camera moment's own turn is all the way, as before"));
 }
 // ---- refusals ----
 FIn In;In.Night=10;In.Seed=42;In.HourOfDay=23;In.OffDeg=70;In.StandS=40;In.Tonight=.1;
 FBook B;
 Check(Decide(In,B,Why),TEXT("week 2, 23:00, 70 degrees off, standing 40 s, tonight drawn: given"));
 {
  bool bNone=true;FIn X;
  X=In;X.bOn=false;bNone&=!Decide(X,B,Why);
  X=In;X.bMoments=false;bNone&=!Decide(X,B,Why);
  X=In;X.bHeadMotion=false;bNone&=!Decide(X,B,Why);
  X=In;X.bDriving=true;bNone&=!Decide(X,B,Why);
  X=In;X.bMenu=true;bNone&=!Decide(X,B,Why);
  X=In;X.bCinematic=true;bNone&=!Decide(X,B,Why);
  X=In;X.bTaken=true;bNone&=!Decide(X,B,Why);
  X=In;X.bHeld=true;bNone&=!Decide(X,B,Why);
  X=In;X.bLens=true;bNone&=!Decide(X,B,Why);
  X=In;X.bDialogue=true;bNone&=!Decide(X,B,Why);
  Check(bNone,TEXT("never with the switch off, Camera moments or Head motion off, driving, a menu, a cinematic, an abduction, a held camera, the lens up or Dale speaking"));
  X=In;X.OffDeg=14;const bool bInView=!Decide(X,B,Why);
  X=In;X.OffDeg=InViewDeg;const bool bEdge=!Decide(X,B,Why);
  X=In;X.OffDeg=-1;const bool bNoLine=!Decide(X,B,Why);
  X=In;X.OffDeg=16;const bool bJustOut=Decide(X,B,Why);
  Check(bInView&&bEdge&&bNoLine&&bJustOut,TEXT("not when the source is within 15 degrees already (or unknown); 16 degrees off: given"));
  X=In;X.StandS=MinStandS-.1;const bool bShort=!Decide(X,B,Why);
  X=In;X.StandS=MinStandS;
  Check(bShort&&Decide(X,B,Why),TEXT("only when the thing stands there at least 3 s more"));
  X=In;X.Tonight=ChanceTonight;
  Check(!Decide(X,B,Why),TEXT("not on a night the draw says no"));
 }
 // ---- near contact: night 5 and 22:00 ----
 {
  FIn X=In;X.bClose=true;
  bool bOk=Decide(X,B,Why);
  X.Night=4;bOk&=!Decide(X,B,Why);
  X.Night=5;X.HourOfDay=21.9;bOk&=!Decide(X,B,Why);
  X.HourOfDay=22;bOk&=Decide(X,B,Why);
  X.HourOfDay=3;bOk&=Decide(X,B,Why);  // (past midnight: the same night)
  X.HourOfDay=19;X.bClose=false;bOk&=Decide(X,B,Why); // (not close contact: the anchor's own rules only)
  X.Night=1;bOk&=Decide(X,B,Why);
  Check(bOk&&CloseOpen(5,1.5)&&!CloseOpen(5,20)&&!CloseOpen(4,23),TEXT("close contact only from night 5 and from 22:00 to dawn; other anchors by their own rules"));
 }
 // ---- once a week, kept by seed, through a save ----
 {
  FBook T;FIn X=In;X.Night=8;
  bool bOk=Decide(X,T,Why);
  Use(T,X.Seed,X.Night);
  for(int32 N=8;N<=14;++N){X.Night=N;bOk&=!Decide(X,T,Why);}
  X.Night=15;bOk&=Decide(X,T,Why);
  X.Night=7;bOk&=Decide(X,T,Why); // (week 1 is another week)
  X.Night=10;X.Seed=43;bOk&=Decide(X,T,Why); // (another game)
  Check(bOk&&WeekOf(1)==1&&WeekOf(7)==1&&WeekOf(8)==2&&WeekOf(14)==2&&WeekOf(15)==3&&WeekOf(0)==1,TEXT("at most one a week (nights 1-7, 8-14 ...): used on night 8, none to 14, again on 15; another game's is not ours"));
  // the save and the load: a Continue keeps the week's use
  FState Was=St();
  St().Book=T;
  const S47J::FObj Saved=Save();
  St()=FState();
  Load(Saved);
  FIn Y=In;Y.Night=12;
  const bool bKept=Saved.IsValid()&&!Decide(Y,St().Book,Why)&&St().Book.Week==2&&St().Book.Seed==42;
  Load(S47J::FObj());
  const bool bCleared=St().Book.Week==0&&!Save().IsValid();
  St()=Was;
  Check(bKept&&bCleared,TEXT("the week's use is saved and loaded (a Continue gives no second one that week); a save without it: none used"));
 }
 // ---- a promise is given on time or not at all (a pause between: dropped, never on the way back) ----
 Check(!Stale(100,100)&&!Stale(100,100+StaleS)&&Stale(100,100+StaleS+.01)&&Stale(100,160),TEXT("a glance past its due by more than half a second (a pause, nothing stepping it) is dropped"));
 // ---- tonight's draw: the same night and seed give the same ----
 {
  const float A=S47NightTally::DrawWith(42,9,SaltTonight),Bd=S47NightTally::DrawWith(42,9,SaltTonight),C=S47NightTally::DrawWith(42,9,SaltReach);
  Check(A==Bd&&A>=0.f&&A<1.f&&C>=0.f&&C<1.f&&ReachOf(C)>=ReachMin&&ReachOf(C)<=ReachMax,TEXT("tonight's draws are the Hive's seed's: the same night gives the same"));
 }
 return bAll;
}
