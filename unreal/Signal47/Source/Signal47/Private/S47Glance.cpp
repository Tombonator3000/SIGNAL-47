#include "S47Glance.h"
#include "S47CameraMoment.h"
#include "S47EventScript.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Rhythm.h"
#include "S47Walker.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Glance,Log,All);

// GLANCE-20261130 (TOM-1127-21): the one owner of the game taking the view to show a thing (S47Glance.h).

static TAutoConsoleVariable<int32> CVarGlance(TEXT("s47.cam.Glance"),1,TEXT("GLANCE-20261130 (TOM-1127-21): 1 key beats with a known point take the view for a moment to show it (the array turning, a figure first seen at the edge of the view, one looking in at a window or round a door edge): the first two of each kind as a short eased turn and push in, later only a small pulse of the field of view; at most three takes a night, two minutes apart, cues only in the tension meter's rest, never while driving, in menus, while Dale speaks, with Camera moments off or reduced motion. 0 = as before."),ECVF_Default);

bool S47Glance::On(){return CVarGlance.GetValueOnAnyThread()!=0;}

const TCHAR* S47Glance::KindName(ES47GlanceKind K)
{
 switch(K)
 {
 case ES47GlanceKind::ArrayTurn:return TEXT("array_turn");
 case ES47GlanceKind::Figure:return TEXT("figure");
 case ES47GlanceKind::Peek:return TEXT("peek");
 case ES47GlanceKind::DishFaces:return TEXT("dish_faces");
 default:return TEXT("?");
 }
}

const TCHAR* S47Glance::DoName(ES47GlanceDo D)
{
 switch(D)
 {
 case ES47GlanceDo::Take:return TEXT("take");
 case ES47GlanceDo::Cue:return TEXT("cue");
 default:return TEXT("none");
 }
}

int32 S47Glance::TeachFor(ES47GlanceKind K){return K==ES47GlanceKind::DishFaces?1:TeachTakes;}

ES47GlanceDo S47Glance::Decide(ES47GlanceKind K,const FIn& In,const FBook& B,const TCHAR*& Why)
{
 Why=TEXT("");
 const int32 Idx=int32(K);
 if(Idx<0||Idx>=int32(ES47GlanceKind::Count)){Why=TEXT("no such kind");return ES47GlanceDo::None;}
 if(!In.bOn){Why=TEXT("s47.cam.Glance is 0");return ES47GlanceDo::None;}
 if(!In.bMoments){Why=TEXT("Camera moments is off");return ES47GlanceDo::None;}
 if(In.bReduced){Why=TEXT("reduced motion");return ES47GlanceDo::None;}
 if(In.bDriving){Why=TEXT("driving");return ES47GlanceDo::None;}
 if(In.bMenu){Why=TEXT("a menu or a held night");return ES47GlanceDo::None;}
 if(In.bDialogue){Why=TEXT("Dale is speaking");return ES47GlanceDo::None;}
 if(In.bHeld){Why=TEXT("the camera is held");return ES47GlanceDo::None;}
 if(In.Now-B.LastAny<CueCooldown){Why=TEXT("just had one");return ES47GlanceDo::None;}
 // Past teaching, the sign is known: the cue only.
 if(In.bCueOnly){Why=TEXT("the sign is known (the caller's own record)");return ES47GlanceDo::Cue;} // DREAD-ARRAY-20261202
 if(!In.bFollowUp&&B.Taught[Idx]>=TeachFor(K)){Why=TEXT("taught already");return ES47GlanceDo::Cue;}
 if(!In.bInSight){Why=TEXT("not in sight from here");return ES47GlanceDo::Cue;}
 const int32 Tonight=B.Night==In.Night?B.TakesTonight:0;
 if(!In.bFollowUp&&Tonight>=TakesPerNight){Why=TEXT("tonight's takes are spent");return ES47GlanceDo::Cue;}
 if(!In.bFollowUp&&In.Now-B.LastTake<TakeCooldown){Why=TEXT("a take not long ago");return ES47GlanceDo::Cue;}
 if(!In.bMustFeel&&!In.bFollowUp&&(In.Phase==S47Tension::EPhase::Rest||In.Phase==S47Tension::EPhase::Backstage)){Why=TEXT("the night is resting");return ES47GlanceDo::Cue;}
 return ES47GlanceDo::Take;
}

void S47Glance::Note(ES47GlanceKind K,ES47GlanceDo D,const FIn& In,FBook& B)
{
 const int32 Idx=int32(K);
 if(D==ES47GlanceDo::None||Idx<0||Idx>=int32(ES47GlanceKind::Count))return;
 if(B.Night!=In.Night){B.Night=In.Night;B.TakesTonight=0;}
 B.LastAny=In.Now;
 if(D==ES47GlanceDo::Take)
 {
  if(!In.bFollowUp){++B.TakesTonight;++B.Taught[Idx];} // TURN-LIGHT-20261201: the second half of a beat costs nothing more
  B.LastTake=In.Now;
  double TIn=0,THold=0,TOut=0,TFov=1;
  if(In.bFollowUp)FollowShape(K,TIn,THold,TOut,TFov);else TakeShape(K,TIn,THold,TOut,TFov);
  B.TakeUntil=In.Now+TIn+THold+TOut+LookGrace;
 }
}

bool S47Glance::Taking(const FBook& B,double Now){return Now>=B.LastTake&&Now<B.TakeUntil;}

void S47Glance::TakeShape(ES47GlanceKind K,double& In,double& Hold,double& Out,double& FovK)
{
 // The array is big and far (some 70 m): a slower way in, a longer hold while the dishes swing, less push. A figure or a face at the
 // edge of a wall: quick, the push harder, back a little slower than in.
 if(K==ES47GlanceKind::ArrayTurn||K==ES47GlanceKind::DishFaces){In=.55;Hold=1.3;Out=.75;FovK=.7;}
 else{In=.3;Hold=.95;Out=.7;FovK=.62;}
}

void S47Glance::FollowShape(ES47GlanceKind K,double& In,double& Hold,double& Out,double& FovK){TakeShape(K,In,Hold,Out,FovK);Hold=FMath::Max(Hold,FollowHold);}

ES47GlanceReady S47Glance::Ready(const FIn& In,const FBook& B,const TCHAR*& Why)
{
 Why=TEXT("");
 if(!In.bOn){Why=TEXT("s47.cam.Glance is 0");return ES47GlanceReady::Never;}
 if(!In.bMoments){Why=TEXT("Camera moments is off");return ES47GlanceReady::Never;}
 if(In.bReduced){Why=TEXT("reduced motion");return ES47GlanceReady::Never;}
 if(In.bDriving){Why=TEXT("driving");return ES47GlanceReady::Never;}
 if(In.bMenu){Why=TEXT("a menu or a held night");return ES47GlanceReady::Wait;}
 if(In.bDialogue){Why=TEXT("Dale is speaking");return ES47GlanceReady::Wait;}
 if(In.bHeld){Why=TEXT("the camera is held");return ES47GlanceReady::Wait;}
 if(In.Now-B.LastAny<CueCooldown){Why=TEXT("just had one");return ES47GlanceReady::Wait;}
 return ES47GlanceReady::Free;
}

void S47Glance::CueShape(double& In,double& Hold,double& Out,double& FovK){In=.12;Hold=.12;Out=.4;FovK=.92;}

namespace S47GlanceLocal{FS47Glance& TheOne(){static FS47Glance One;return One;}}

FS47Glance& FS47Glance::Of(US47Main* Main)
{
 FS47Glance& One=S47GlanceLocal::TheOne();
 if(One.M.Get()!=Main){One=FS47Glance();One.M=Main;}
 return One;
}

bool FS47Glance::Taking(){return S47Glance::On()&&S47Glance::Taking(S47GlanceLocal::TheOne().Bk,FPlatformTime::Seconds());}

ES47GlanceDo FS47Glance::Request(const FVector& Target,ES47GlanceKind Kind,const TCHAR* Reason,bool bInSight,bool bFollowUp,bool bCueOnly)
{
 using namespace S47Glance;
 US47Main* Main=M.Get();
 if(!On()||!Main||!Main->Player||Target.ContainsNaN())return ES47GlanceDo::None;
 FIn In=Gather(Kind,bInSight,bFollowUp);
 In.bCueOnly=bCueOnly; // DREAD-ARRAY-20261202
 const TCHAR* Why=TEXT("");
 const ES47GlanceDo D=Decide(Kind,In,Bk,Why);
 const TCHAR* Asked=Reason?Reason:TEXT("");
 if(D==ES47GlanceDo::None)
 {
  UE_LOG(LogS47Glance,Display,TEXT("S47: glance %s (%s): not taken: %s"),KindName(Kind),Asked,Why);
  return D;
 }
 FS47CameraSnap S;S.At=Target;
 double FovK=1;
 if(D==ES47GlanceDo::Take){if(bFollowUp)FollowShape(Kind,S.In,S.Hold,S.Out,FovK);else TakeShape(Kind,S.In,S.Hold,S.Out,FovK);}
 else{CueShape(S.In,S.Hold,S.Out,FovK);S.bNoTurn=true;}
 S.Fov=FMath::Clamp(double(Main->Player->Fov)*FovK,S47CameraMoment::FovMin,S47CameraMoment::FovMax);
 FString StartWhy;
 if(!S47EventScript::CameraSnap(Main,S,StartWhy))
 {
  UE_LOG(LogS47Glance,Display,TEXT("S47: glance %s (%s): the camera would not start: %s"),KindName(Kind),Asked,*StartWhy);
  return ES47GlanceDo::None;
 }
 Note(Kind,D,In,Bk);
 UE_LOG(LogS47Glance,Display,TEXT("S47: glance %s (%s): %s [%s]%s, takes tonight %d, %s taught %d"),KindName(Kind),Asked,DoName(D),Why,bFollowUp?TEXT(" (a second half)"):TEXT(""),Bk.TakesTonight,KindName(Kind),Bk.Taught[int32(Kind)]);
 return D;
}

ES47GlanceReady FS47Glance::Ready(ES47GlanceKind Kind,bool bFollowUp,const TCHAR*& Why) const
{
 Why=TEXT("");
 US47Main* Main=M.Get();
 if(!S47Glance::On()){Why=TEXT("s47.cam.Glance is 0");return ES47GlanceReady::Never;}
 if(!Main||!Main->Player){Why=TEXT("no player");return ES47GlanceReady::Never;}
 return S47Glance::Ready(Gather(Kind,true,bFollowUp),Bk,Why);
}

S47Glance::FIn FS47Glance::Gather(ES47GlanceKind Kind,bool bInSight,bool bFollowUp) const
{
 using namespace S47Glance;
 US47Main* Main=M.Get();
 FIn In;
 if(!Main||!Main->Player)return In;
 In.bOn=true;
 In.bMoments=!Main->Flow||Main->Flow->bCameraMoments;
 In.bReduced=Main->Flow&&!Main->Flow->bHeadMotion;
 In.bDriving=Main->World&&Main->World->bDriving;
 In.bMenu=Main->bPausedByMenu||Main->ModalOpen()||(Main->Freeform&&Main->Freeform->Held());
 In.bDialogue=Main->FieldRadio&&Main->FieldRadio->DaleSpeaking();
 // (a layer someone else owns, or a moment on, and FS47CameraMoment::Start refuses: nothing is counted)
 In.bHeld=Main->Player->bCameraHeld||(bool(Main->Player->ViewLayer)&&Main->Player->ViewLayerOwner==nullptr);
 In.bInSight=bInSight;
 In.bFollowUp=bFollowUp;
 static const FString TurnId(TEXT("array_turn"));
 In.bMustFeel=Kind==ES47GlanceKind::ArrayTurn&&S47Tension::MustFeel(TurnId);
 In.Night=Main->Freeform?FS47FreeformSession::NightOf(Main->Freeform->Clock()):1;
 In.Now=FPlatformTime::Seconds();
 if(Main->Rhythm&&S47Tension::MeterOn())In.Phase=Main->Rhythm->TensionNow().Phase;
 return In;
}

bool S47Glance::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("glance: ")+What);};
 const TCHAR* Why=TEXT("");
 FIn In;In.Night=3;In.Now=1000;
 FBook B;
 // ---- the first is taught, and the refusals ----
 Check(Decide(ES47GlanceKind::Figure,In,B,Why)==ES47GlanceDo::Take,TEXT("a fresh kind, nothing in the way: the view is taken"));
 {
  bool bNone=true;
  FIn X=In;X.bOn=false;bNone&=Decide(ES47GlanceKind::Figure,X,B,Why)==ES47GlanceDo::None;
  X=In;X.bMoments=false;bNone&=Decide(ES47GlanceKind::Figure,X,B,Why)==ES47GlanceDo::None;
  X=In;X.bMenu=true;bNone&=Decide(ES47GlanceKind::Figure,X,B,Why)==ES47GlanceDo::None;
  X=In;X.bDialogue=true;bNone&=Decide(ES47GlanceKind::Figure,X,B,Why)==ES47GlanceDo::None;
  X=In;X.bHeld=true;bNone&=Decide(ES47GlanceKind::Figure,X,B,Why)==ES47GlanceDo::None;
  Check(bNone,TEXT("nothing with the switch off, Camera moments off, a menu, Dale speaking or the camera held"));
  X=In;X.bDriving=true;X.bMustFeel=true;
  Check(Decide(ES47GlanceKind::ArrayTurn,X,B,Why)==ES47GlanceDo::None,TEXT("nothing while driving, not even the beat that must be felt"));
  X=In;X.bReduced=true;
  Check(Decide(ES47GlanceKind::Figure,X,B,Why)==ES47GlanceDo::None,TEXT("nothing with reduced motion: no take, no pulse"));
  X=In;X.bInSight=false;
  Check(Decide(ES47GlanceKind::ArrayTurn,X,B,Why)==ES47GlanceDo::Cue,TEXT("a point behind walls: the cue only, no turn into the wall"));
 }
 // ---- teach, then cue ----
 {
  FBook T;FIn X=In;
  for(int32 I=0;I<TeachTakes;++I){const ES47GlanceDo D=Decide(ES47GlanceKind::Peek,X,T,Why);Check(D==ES47GlanceDo::Take,FString::Printf(TEXT("teaching take %d of the peek"),I+1));Note(ES47GlanceKind::Peek,D,X,T);X.Night+=1;X.Now+=TakeCooldown+1;}
  Check(Decide(ES47GlanceKind::Peek,X,T,Why)==ES47GlanceDo::Cue&&T.Taught[int32(ES47GlanceKind::Peek)]==TeachTakes,TEXT("once taught, the peek is only cued, on a fresh night with time gone"));
  Check(Decide(ES47GlanceKind::Figure,X,T,Why)==ES47GlanceDo::Take,TEXT("another kind is still taught on its own"));
 }
 // ---- cooldown ----
 {
  FBook T;FIn X=In;
  Note(ES47GlanceKind::Figure,ES47GlanceDo::Take,X,T);
  X.Now+=CueCooldown-1;
  Check(Decide(ES47GlanceKind::ArrayTurn,X,T,Why)==ES47GlanceDo::None,TEXT("right after a take: nothing, not even a cue"));
  X.Now=In.Now+CueCooldown+1;
  Check(Decide(ES47GlanceKind::ArrayTurn,X,T,Why)==ES47GlanceDo::Cue,TEXT("inside the take's cooldown: a cue"));
  X.Now=In.Now+TakeCooldown+1;
  Check(Decide(ES47GlanceKind::ArrayTurn,X,T,Why)==ES47GlanceDo::Take,TEXT("after the cooldown: a take again"));
  // TURN-LIGHT-20261201: the second half of the array's turn half a minute after its take: taken, and it costs no take nor teaching
  {
   FBook U;FIn Z=In;
   Note(ES47GlanceKind::ArrayTurn,ES47GlanceDo::Take,Z,U);
   Z.Now+=CueCooldown+10;Z.bFollowUp=true;
   const ES47GlanceDo Fd=Decide(ES47GlanceKind::ArrayTurn,Z,U,Why);
   Note(ES47GlanceKind::ArrayTurn,Fd,Z,U);
   FIn Nf=Z;Nf.bFollowUp=false;
   Check(Fd==ES47GlanceDo::Take&&U.TakesTonight==1&&U.Taught[int32(ES47GlanceKind::ArrayTurn)]==1&&Decide(ES47GlanceKind::ArrayTurn,Nf,U,Why)==ES47GlanceDo::None,
    TEXT("a beat's second half inside the take's cooldown is taken, costs no take or teaching, and holds the cue's cooldown after it"));
   Z.Now=U.LastAny+1;
   Check(Decide(ES47GlanceKind::ArrayTurn,Z,U,Why)==ES47GlanceDo::None,TEXT("a second half right after anything: nothing"));
  }
  // TURN-LIGHT-20261201 (review): taught twice, tonight's takes spent, the meter at rest: a second half is still taken, not cued
  {
   FBook V;V.Night=In.Night;V.TakesTonight=TakesPerNight;V.Taught[int32(ES47GlanceKind::ArrayTurn)]=TeachTakes;
   FIn Q=In;Q.bFollowUp=true;Q.Phase=S47Tension::EPhase::Rest;
   FIn Qn=Q;Qn.bFollowUp=false;
   Check(Decide(ES47GlanceKind::ArrayTurn,Q,V,Why)==ES47GlanceDo::Take&&Decide(ES47GlanceKind::ArrayTurn,Qn,V,Why)==ES47GlanceDo::Cue,
    TEXT("a second half is not made a cue by the teaching, the night's budget or the rest (a first half would be)"));
   double FI=0,FH=0,FO=0,FF=1;FollowShape(ES47GlanceKind::ArrayTurn,FI,FH,FO,FF);
   double TI=0,TH=0,TO=0,TF=1;TakeShape(ES47GlanceKind::ArrayTurn,TI,TH,TO,TF);
   Check(FH>=FollowHold&&FH>TH&&FI==TI&&FI+FH+FO<=S47CameraMoment::MostSeconds,TEXT("a second half's take holds longer, within the camera moment's limit"));
  }
  // TURN-LIGHT-20261201 (review): Ready: free; a passing refusal waits; none here at all is never
  {
   FBook R;FIn Ri=In;
   bool bReady=Ready(Ri,R,Why)==ES47GlanceReady::Free;
   for(int32 K=0;K<4;++K){FIn Rw=In;if(K==0)Rw.bMenu=true;else if(K==1)Rw.bDialogue=true;else if(K==2)Rw.bHeld=true;else{R.LastAny=Rw.Now-1;}bReady&=Ready(Rw,R,Why)==ES47GlanceReady::Wait;}
   R=FBook();
   for(int32 K=0;K<4;++K){FIn Rn=In;if(K==0)Rn.bOn=false;else if(K==1)Rn.bMoments=false;else if(K==2)Rn.bReduced=true;else Rn.bDriving=true;bReady&=Ready(Rn,R,Why)==ES47GlanceReady::Never;}
   Check(bReady,TEXT("ready: free with nothing in the way; a menu, Dale, a held camera or one just given waits; off, no moments, reduced motion or driving never"));
  }
  FBook C;FIn Y=In;Note(ES47GlanceKind::Peek,ES47GlanceDo::Cue,Y,C);
  Check(C.TakesTonight==0&&C.Taught[int32(ES47GlanceKind::Peek)]==0&&C.LastTake<0,TEXT("a cue costs no take and teaches nothing"));
 }
 // ---- the night's budget ----
 {
  FBook T;FIn X=In;
  const ES47GlanceKind Kinds[]={ES47GlanceKind::ArrayTurn,ES47GlanceKind::Figure,ES47GlanceKind::Peek};
  int32 Takes=0;
  for(int32 I=0;I<TakesPerNight;++I){const ES47GlanceDo D=Decide(Kinds[I%3],X,T,Why);Takes+=D==ES47GlanceDo::Take;Note(Kinds[I%3],D,X,T);X.Now+=TakeCooldown+1;}
  T.Taught[0]=T.Taught[1]=T.Taught[2]=0; // (as if nothing were taught yet: only the night's count stands)
  Check(Takes==TakesPerNight&&Decide(ES47GlanceKind::Figure,X,T,Why)==ES47GlanceDo::Cue,TEXT("at most the night's takes; past them a cue"));
  X.Night+=1;
  Check(Decide(ES47GlanceKind::Figure,X,T,Why)==ES47GlanceDo::Take,TEXT("a new night has its takes again"));
  Note(ES47GlanceKind::Figure,ES47GlanceDo::Take,X,T);
  Check(T.TakesTonight==1&&T.Night==X.Night,TEXT("the new night's count starts over"));
 }
 // ---- the tension meter ----
 {
  FBook T;FIn X=In;X.Phase=S47Tension::EPhase::Rest;
  Check(Decide(ES47GlanceKind::Figure,X,T,Why)==ES47GlanceDo::Cue,TEXT("in the meter's rest a take is a cue"));
  X.Phase=S47Tension::EPhase::Backstage;
  Check(Decide(ES47GlanceKind::Peek,X,T,Why)==ES47GlanceDo::Cue,TEXT("backstage too"));
  X.bMustFeel=true;
  Check(Decide(ES47GlanceKind::ArrayTurn,X,T,Why)==ES47GlanceDo::Take,TEXT("the beat that must be felt is taken in the rest as well"));
  X.Phase=S47Tension::EPhase::Peak;X.bMustFeel=false;
  Check(Decide(ES47GlanceKind::Figure,X,T,Why)==ES47GlanceDo::Take,TEXT("at the peak a take"));
 }
 // ---- the shapes keep to the camera moment's limits ----
 {
  bool bOk=true;
  for(int32 K=0;K<int32(ES47GlanceKind::Count);++K)
  {
   double I=0,H=0,O=0,F=0;TakeShape(ES47GlanceKind(K),I,H,O,F);
   const double Whole=I+H+O;
   bOk&=I>0&&O>0&&H>=0&&Whole>=1&&Whole<=3&&Whole<=S47CameraMoment::MostSeconds&&F*70>=S47CameraMoment::FovMin&&F<1;
  }
  double I=0,H=0,O=0,F=0;CueShape(I,H,O,F);
  Check(bOk&&I+H+O>=S47CameraMoment::LeastSeconds&&I+H+O<1&&F>.85&&F<1,TEXT("takes are 1 to 3 s with a push in; the cue is under a second and a small pulse"));
 }
 Check(Decide(ES47GlanceKind::Count,In,B,Why)==ES47GlanceDo::None,TEXT("no kind: nothing"));
 // ---- the game's look is not the player's ----
 {
  FBook T;FIn X=In;
  Check(!Taking(T,X.Now),TEXT("before any take the view is the player's"));
  Note(ES47GlanceKind::Figure,ES47GlanceDo::Take,X,T);
  double TIn=0,THold=0,TOut=0,TFov=1;TakeShape(ES47GlanceKind::Figure,TIn,THold,TOut,TFov);
  const double Whole=TIn+THold+TOut;
  Check(Taking(T,X.Now)&&Taking(T,X.Now+Whole*.5)&&Taking(T,X.Now+Whole+LookGrace*.5)&&!Taking(T,X.Now+Whole+LookGrace+.01),TEXT("a take holds the look through its turn, hold and way back and half a second after"));
  // figure_near's seen-timer, as S47Happenings steps it: looked at, it rises by Dt; during the take it does not
  double Seen=.1;
  for(double Tm=X.Now;Tm<X.Now+Whole;Tm+=.05)Seen=HoldLook(Seen,Seen+.05,Taking(T,Tm));
  const double After=HoldLook(Seen,Seen+.05,Taking(T,X.Now+Whole+LookGrace+.1));
  Check(FMath::IsNearlyEqual(Seen,.1)&&FMath::IsNearlyEqual(After,.15),TEXT("during a take the seen-timer does not advance; after it the player's own looking counts"));
  FBook C;Note(ES47GlanceKind::Peek,ES47GlanceDo::Cue,X,C);
  Check(!Taking(C,X.Now+.1),TEXT("a cue does not hold the look (no turn: what is seen is the player's)"));
 }
 // ---- DREAD-ARRAY-20261202: a dish facing the station is taught once; a caller's own record asks for the cue only ----
 {
  FBook T;FIn X=In;
  const ES47GlanceDo First=Decide(ES47GlanceKind::DishFaces,X,T,Why);Note(ES47GlanceKind::DishFaces,First,X,T);
  X.Night+=1;X.Now+=TakeCooldown+1;
  const ES47GlanceDo Second=Decide(ES47GlanceKind::DishFaces,X,T,Why);
  FIn Y=In;Y.bCueOnly=true;FBook Fresh;
  FIn Z=Y;Z.bDriving=true;
  Check(First==ES47GlanceDo::Take&&Second==ES47GlanceDo::Cue&&Decide(ES47GlanceKind::DishFaces,Y,Fresh,Why)==ES47GlanceDo::Cue&&Decide(ES47GlanceKind::DishFaces,Z,Fresh,Why)==ES47GlanceDo::None
   &&Decide(ES47GlanceKind::Peek,Y,Fresh,Why)==ES47GlanceDo::Cue&&TeachFor(ES47GlanceKind::Peek)==TeachTakes,
   TEXT("a dish facing the station: one take, then the cue; cue-only gives the cue at most and keeps every refusal"));
 }
 return bAll;
}
