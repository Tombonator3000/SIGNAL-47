// LOOP-DESK-20261120 (Tom: carte blanche for the gameplay loops; the desk is played, not waited). See S47LoopDesk.h and the block in
// S47Freeform.h. The existing dials, the existing cross and the existing photograph registration: nothing new to learn, the take now
// asks for the GAIN dial while it is written, the cross is clicked a point at a time, and a print is paid as it comes out of the fixer.
#include "S47LoopDesk.h"
#include "S47PhotoLoop.h"
#include "S47PhotoOwn.h"
#include "S47Album.h"
#include "S47Night.h"
#include "HAL/IConsoleManager.h"
#include "Math/RandomStream.h"
#include "S47Audio.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Rx.h"
#include "S47RxLook.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Web.h"

namespace S47LoopDeskLocal
{
 TAutoConsoleVariable<int32> CVarLoopDesk(TEXT("s47.loop.Desk"),1,TEXT("LOOP-DESK-20261120: the desk is played (the take level drifts and GAIN holds it for the clean bonus, the calibration cross by hand on TRACKING, a print paid at the wet bench). 1 on, 0 as before."));
 double HalfWidth(const FS47Profile& P){return FMath::Max(0.,(P.Gain[1]-P.Gain[0])*.5);}
 const TCHAR* const Names[5]={TEXT("NORTH"),TEXT("SOUTH"),TEXT("EAST"),TEXT("WEST"),TEXT("CENTRE")};
 // FS47FreeformSession's cross (S47Freeform.cpp), az and el offsets in degrees, the same order
 const FVector2D Offsets[5]={{0,.5},{0,-.5},{.5,0},{-.5,0},{0,0}};
 uint32 JobSeed(const FS47FreeformSession::FJob& J){return HashCombine(GetTypeHash(J.Id),GetTypeHash(J.Day*7919+3));}
}

bool S47LoopDesk::On(){return S47LoopDeskLocal::CVarLoopDesk.GetValueOnAnyThread()!=0;}
double S47LoopDesk::Range(const FS47Profile& P){return FMath::Clamp(.75*S47LoopDeskLocal::HalfWidth(P),2.,8.);}
double S47LoopDesk::Tolerance(const FS47Profile& P){return FMath::Clamp(.3*S47LoopDeskLocal::HalfWidth(P),1.5,3.);}
double S47LoopDesk::Centre(const FS47Profile& P){return (P.Gain[0]+P.Gain[1])*.5;}
double S47LoopDesk::Drift(uint32 Seed,double T,double R)
{
 if(!FMath::IsFinite(T)||!FMath::IsFinite(R)||T<=0||R<=0)return 0;
 FRandomStream Rand(int32(Seed&0x7fffffffu));
 const double Side=Rand.FRand()<.5f?-1.:1.,Phase=.71+(double(Rand.FRand())-.5)*.6,Wobble=double(Rand.FRand())*2*UE_DOUBLE_PI;
 // One side within four seconds and held there by a slow swell (its peak about 11 s in, so a whole take stays off centre); a small,
 // quicker wobble over it. Tuned by a simulation of 3000 takes of 10 to 30 s: left alone, at most about 46% of a take reads centred.
 const double Ramp=FMath::Min(1.,T/4.);
 const double V=Side*Ramp*.9*FMath::Sin(2*UE_DOUBLE_PI*T/80.+Phase)+.16*(FMath::Sin(2*UE_DOUBLE_PI*T/6.+Wobble)-FMath::Sin(Wobble));
 return R*FMath::Clamp(V,-1.,1.);
}
double S47LoopDesk::FinalQuality(double Start,double Held)
{
 if(!FMath::IsFinite(Start))return 0;
 Start=FMath::Clamp(Start,0.,1.);Held=FMath::IsFinite(Held)?FMath::Clamp(Held,0.,1.):0.;
 if(Held>=HoldClean)return Start; // held long enough: the take keeps its quality (S47LoopDesk.h)
 double Q=Start*FMath::Lerp(FloorFactor,1.,Held);
 Q=FMath::Min(Q,CleanCap);
 return FMath::Max(Q,FMath::Min(Start,UsableFloor));
}
double S47LoopDesk::Tone(double Needle,double Tol,double R)
{
 if(!FMath::IsFinite(Needle))return FloorFactor;
 const double Off=FMath::Abs(Needle)-Tol,Span=FMath::Max(.5,R-Tol);
 return FMath::Lerp(1.,FloorFactor,FMath::Clamp(Off/Span,0.,1.));
}
FString S47LoopDesk::LevelText(double Needle,double Tol)
{
 if(!FMath::IsFinite(Needle))return FString(TEXT("---"));
 if(FMath::Abs(Needle)<=Tol)return FString(TEXT("CENTRED"));
 return (Needle>0?FString(TEXT("HIGH ")):FString(TEXT("LOW ")))+S47RxLook::Num(Needle,0,0,true);
}
const TCHAR* S47LoopDesk::PointName(int32 Point){return S47LoopDeskLocal::Names[FMath::Clamp(Point,0,4)];}
double S47LoopDesk::PointLevel(int32 Point,uint32 Seed)
{
 // The beam's shape at the point (the array's own: .35 degrees in azimuth, .5 in elevation, as ReceiverReception has it), a hair of noise.
 const FVector2D O=S47LoopDeskLocal::Offsets[FMath::Clamp(Point,0,4)];
 const double Shape=FMath::Exp(-FMath::Square(O.X/.35)-FMath::Square(O.Y/.5));
 const double Noise=(double((HashCombine(Seed,uint32(Point+1))%1000u))/1000.-.5)*.04;
 return FMath::Clamp(Shape+Noise,0.,1.);
}
FString S47LoopDesk::PointReading(int32 Point,double Level)
{
 return FString::Printf(TEXT("%s / LEVEL %s%%"),PointName(Point),*S47RxLook::Num(100.*FMath::Clamp(Level,0.,1.)));
}
TArray<FString> S47LoopDesk::BenchClaims(const TArray<FClaimRef>& Claims,const FString& PhotoId)
{
 TArray<FString> Out;
 if(PhotoId.IsEmpty())return Out;
 for(const FClaimRef& C:Claims)if(!C.bPaid&&C.PhotoId==PhotoId&&!C.Id.IsEmpty())Out.AddUnique(C.Id);
 return Out;
}
FString S47LoopDesk::BenchLine(int32 Registered)
{
 if(Registered<=0)return FString();
 return Registered==1?FString(TEXT("STAMPED AT THE BENCH / The field photograph is registered and paid as it comes out of the fixer. No walk to OPS for this one."))
  :FString::Printf(TEXT("STAMPED AT THE BENCH / %d field photographs on this print are registered and paid as it comes out of the fixer."),Registered);
}

// ---------- the session's hooks ----------

bool FS47FreeformSession::DeskLive(const FJob& J)const{return S47LoopDesk::On()&&RulesLive()&&!TrainingCard(J)&&J.CaseTest<0&&!InTutorial();}
bool FS47FreeformSession::DriftLive(const FJob& J)const{return DeskLive(J)&&J.Source!=0;} // the calibration cross is its own work (PickCross)
bool FS47FreeformSession::CrossByHand()const{const FJob* J=CurrentJob();return J&&J->Source==0&&DeskLive(*J)&&!bCrossAuto;}
bool FS47FreeformSession::CrossWaiting()const
{
 // By hand, the next point waits for its click: no dish on remote is yet commanded to it.
 const FJob* J=CurrentJob();
 if(!J||J->Stage!=EJobStage::Integrating||!bCrossRunning||!CrossByHand()||!M||!M->Web||!M->Web->IsLoaded())return false;
 const FVector2D Off=CrossOffsetNow();const double Az=TargetAz()+Off.X,El=TargetEl()+Off.Y;
 for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I))
  if(FMath::Abs(FMath::FindDeltaAngleDegrees(M->Web->DishTargetAz(I),Az))>.05||FMath::Abs(M->Web->DishTargetEl(I)-El)>.05)return true;
 return false; // (no dish on remote: nothing to command, ArrayBlocked says why)
}
bool FS47FreeformSession::PickCross(int32 Point)
{
 FJob* J=Job();
 if(!J||J->Stage!=EJobStage::Integrating||!bCrossRunning||!CrossByHand())return false;
 if(Point!=CrossPoint)
 {
  if(M&&M->UI)M->UI->Toast(FString::Printf(TEXT("TRACKING: %s is next on the cross."),S47LoopDesk::PointName(CrossPoint)),3);
  return false;
 }
 if(!CrossWaiting())return false;
 CrossIdle=0;PointCross();
 if(M&&IsValid(M->Audio)&&M->Story)M->Audio->RelayClack(M->Story->RackAt(),false); // the command relay; the drives are heard as they turn (StepEquipmentFeedback)
 Changed(FString::Printf(TEXT("TRACKING (right PC): Slewing to %s. The encoders count it in; the level reads once the dishes settle."),S47LoopDesk::PointName(Point)));
 return true;
}
bool FS47FreeformSession::HoldGainLikePlayer()
{
 const FJob* J=CurrentJob();
 if(!J||!DeskShown()||!M||!M->Story)return false;
 const double N=DeskNeedle(*J);
 if(FMath::Abs(N)<1e-6)return false;
 M->Story->Rx.Gain-=N;return true;
}
void FS47FreeformSession::StepCrossIdle(double Dt)
{
 if(!CrossWaiting()){CrossIdle=0;return;}
 CrossIdle+=Dt;
 if(CrossIdle>=CrossIdleLimit){CrossIdle=0;AutoCross(true);}
}
void FS47FreeformSession::AutoCross(bool bTimedOut)
{
 if(!bCrossRunning||bCrossAuto)return;
 const bool bWaited=CrossWaiting();
 bCrossAuto=true;CrossIdle=0;
 if(bWaited)PointCross();
 if(bTimedOut)Changed(FString::Printf(TEXT("TRACKING (right PC): No click for %d s, so the AUTO SCAN carries on by itself. It dwells %s s longer at each point; the take waits for it."),int32(CrossIdleLimit),*S47RxLook::Num(S47LoopDesk::AutoDwell)));
 else Changed(FString::Printf(TEXT("TRACKING (right PC): Automatic scan. It dwells %s s longer at each point; the take waits for it."),*S47RxLook::Num(S47LoopDesk::AutoDwell)));
}
void FS47FreeformSession::CrossRead(int32 Point)
{
 const FJob* J=CurrentJob();if(!J)return;
 const double Level=S47LoopDesk::PointLevel(Point,S47LoopDeskLocal::JobSeed(*J));
 if(M&&IsValid(M->Audio))M->Audio->Beep(float(520.+900.*Level),.09f,.12f); // the reading, heard: high at the centre, low off it
 const FString Read=S47LoopDesk::PointReading(Point,Level);
 if(Point<4&&!bCrossAuto)Changed(FString::Printf(TEXT("TRACKING (right PC): %s. Click %s on the cross next."),*Read,S47LoopDesk::PointName(Point+1)));
 else if(M&&M->UI)M->UI->Toast(TEXT("TRACKING: ")+Read,3);
}
double FS47FreeformSession::DeskNeedle(const FJob& J)const
{
 if(!M||!M->Story)return 0;
 const FS47Profile P=EffectiveProfile(J);
 return M->Story->Rx.Gain+S47LoopDesk::Drift(S47LoopDeskLocal::JobSeed(J),J.Elapsed,S47LoopDesk::Range(P))-S47LoopDesk::Centre(P);
}
bool FS47FreeformSession::DeskShown()const{const FJob* J=CurrentJob();return J&&J->Stage==EJobStage::Integrating&&DriftLive(*J)&&M&&M->Story;}
double FS47FreeformSession::DeskTone()const
{
 if(!DeskShown())return 1;
 const FJob& J=*CurrentJob();const FS47Profile P=EffectiveProfile(J);
 return S47LoopDesk::Tone(DeskNeedle(J),S47LoopDesk::Tolerance(P),S47LoopDesk::Range(P));
}
FString FS47FreeformSession::DeskLevelText()const
{
 if(!DeskShown())return FString();
 const FJob& J=*CurrentJob();
 return S47LoopDesk::LevelText(DeskNeedle(J),S47LoopDesk::Tolerance(EffectiveProfile(J)));
}
float FS47FreeformSession::DeskHoldFill()const
{
 const FJob* J=CurrentJob();
 return J&&J->DeskCounted>0?float(FMath::Clamp(J->DeskHeld/J->DeskCounted,0.,1.)):1.f;
}
FString FS47FreeformSession::DeskStatus(const FJob& /*J*/)const
{
 // One line that does not count (D45-20261110: the task card flickered with a count); the held share is on the TAKE LEVEL bar.
 return FString::Printf(TEXT("RECEIVER (centre PC), TUNE tab: the take level drifts. Keep TAKE LEVEL at CENTRED with GAIN; held for %s%% of the take it stays clean (+$%d)."),
  *S47RxLook::Num(100.*S47LoopDesk::HoldClean),int32(CleanBonus));
}
void FS47FreeformSession::StepDesk(FJob& J,double Measured)
{
 if(Measured<=0||!FMath::IsFinite(Measured)||!DriftLive(J)||!M||!M->Story)return;
 const FS47Profile P=EffectiveProfile(J);
 const double Needle=DeskNeedle(J);const bool bIn=FMath::Abs(Needle)<=S47LoopDesk::Tolerance(P);
 J.DeskCounted+=Measured;if(bIn)J.DeskHeld+=Measured;
 const int32 Now=bIn?1:0;
 // Heard as it crosses the edge: a low buzz as it goes, a clean tick as it comes back. Said (at most every ten seconds) as it goes.
 if(DeskWas>=0&&Now!=DeskWas&&IsValid(M->Audio))M->Audio->Beep(bIn?1480.f:300.f,bIn?.04f:.14f,bIn?.08f:.11f);
 if(!bIn&&DeskWas!=0)
 {
  const double T=FPlatformTime::Seconds();
  if(T-DeskSaidAt>=10&&M->UI)
  {
   DeskSaidAt=T;
   M->UI->Toast(FString::Printf(TEXT("TAKE LEVEL DRIFTING %s. RECEIVER, TUNE tab: trim GAIN %s until it reads CENTRED. A take held centred stays clean (+$%d)."),
    Needle>0?TEXT("HIGH"):TEXT("LOW"),Needle>0?TEXT("down"):TEXT("up"),int32(CleanBonus)),4);
  }
 }
 DeskWas=Now;
}
void FS47FreeformSession::FinishDesk(FJob& J)
{
 if(!DriftLive(J)||J.DeskCounted<=0)return; // a take from an older save mid-way: nothing measured, nothing changed
 const double Share=FMath::Clamp(J.DeskHeld/J.DeskCounted,0.,1.),Was=J.RecordingQuality;
 J.RecordingQuality=S47LoopDesk::FinalQuality(Was,Share);
 J.DeskHeld=J.DeskCounted=0;DeskWas=-1;
 UE_LOG(LogTemp,Display,TEXT("S47: desk: take %s held %.0f%%, quality %.2f -> %.2f"),*J.Id,100.*Share,Was,J.RecordingQuality);
 const bool bClean=J.RecordingQuality>=CleanRecordQuality;
 if(M&&IsValid(M->Audio))M->Audio->Beep(bClean?1320.f:330.f,bClean?.12f:.22f,.14f);
 if(M&&M->UI)M->UI->Toast(bClean?FString::Printf(TEXT("TAKE HELD %s%%. The level stayed centred: the recording reads clean."),*S47RxLook::Num(100.*Share))
  :Was<CleanRecordQuality?FString::Printf(TEXT("TAKE HELD %s%%. The recording does not read clean (the reception was thin from the start)."),*S47RxLook::Num(100.*Share))
  :FString::Printf(TEXT("TAKE HELD %s%%. The level wandered: the recording is usable, but not clean. No clean bonus."),*S47RxLook::Num(100.*Share)),5);
}
int32 FS47FreeformSession::RegisterAtBench(const FString& PhotoId)
{
 // PHOTO-LOOP-20261122 (s47.photo.PayAtPickup): the bench pays with either setting (S47PhotoLoop::BenchPays)
 if(!S47PhotoLoop::BenchPays()||!RulesLive()||InTutorial()||!Director||PhotoId.IsEmpty())return 0;
 TGuardValue<bool> AtBench(bLabRegister,true); // CanRegisterPhotoEvidence: the bench stands in for the OPS desk, for these calls only
 return RegisterOnPrint(PhotoId,TEXT("wet bench"));
}
// PHOTO-LOOP-20261122 (S47PhotoLoop.h, s47.photo.PayAtPickup): a print collected over the Caliche film counter, back from the Socorro lab, is
// registered and paid there, the counter standing in for the OPS desk (bCounterRegister) as the bench does
int32 FS47FreeformSession::RegisterAtCounter(const FString& PhotoId)
{
 // PAY-AT-OPS-20261127 (s47.econ.PayAtOps): the counter hands the prints over and pays nothing; they are filed for the OPS PC
 if(!S47PhotoLoop::CounterPaysFor(S47PhotoLoop::PayAtPickup(),S47PhotoOwn::PayAtOps())||!RulesLive()||InTutorial()||!Director||PhotoId.IsEmpty())return 0;
 TGuardValue<bool> AtCounter(bCounterRegister,true);
 return RegisterOnPrint(PhotoId,TEXT("film counter"));
}
int32 FS47FreeformSession::RegisterOnPrint(const FString& PhotoId,const TCHAR* Where)
{
 if(!Director||PhotoId.IsEmpty())return 0;
 TArray<S47LoopDesk::FClaimRef> Refs;
 for(const FS47FreeformDirector::FPhotoClaim& C:Director->PhotoClaims())Refs.Add(S47LoopDesk::FClaimRef{C.Id,C.PhotoId,C.bPaid});
 const TArray<FString> Ids=S47LoopDesk::BenchClaims(Refs,PhotoId);
 int32 Registered=0;
 for(const FString& Id:Ids)Registered+=Director->RegisterPhotoClaim(Id)?1:0;
 // PHOTO-LOOP-20261122 (s47.photo.PayAtPickup): and the night's field record a print with no claim of its own is (FieldRecordDue), here too
 if(S47PhotoLoop::PayAtPickup()&&M&&M->Night&&M->Night->Album)
  if(const FS47AlbumShot* Shot=M->Night->Album->Shots().FindByPredicate([&PhotoId](const FS47AlbumShot& S){return S.Id==PhotoId;}))
   if(Shot->IsDeveloped()&&FieldRecordDue(*Shot))Registered+=Director->RegisterFieldRecord(PhotoId)?1:0;
 if(Registered>0)UE_LOG(LogTemp,Display,TEXT("S47: %d claim(s) on %s registered at the %s"),Registered,*PhotoId,Where?Where:TEXT("pickup"));
 return Registered;
}

// ---------- self-tests ----------

bool S47LoopDesk::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;auto Check=[&](bool B,const FString& Name){bOk&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+TEXT("LOOP-DESK: ")+Name);return B;};
 FS47Profile P=S47Signal::Profiles()[0];P.Gain[0]=45;P.Gain[1]=55; // a generated card's halved window (S47FreeformJobs), the narrowest
 const double R=Range(P),Tol=Tolerance(P),C=Centre(P);
 { // 1: the drift starts at nothing, stays in its range, and never needs the dial outside the card's window
  bool bZero=true,bIn=true,bPass=true,bHand=true;
  FS47Rx Rx;Rx.Frequency=P.F;Rx.Bandwidth=(P.Bw[0]+P.Bw[1])*.5;Rx.Azimuth=(P.Az[0]+P.Az[1])*.5;
  for(uint32 Seed=1;Seed<=300;++Seed)
  {
   bZero&=Drift(Seed,0,R)==0;
   for(double T=0;T<=40;T+=.25)
   {
    const double D=Drift(Seed,T,R);bIn&=FMath::Abs(D)<=R+1e-9;
    Rx.Gain=FMath::RoundToDouble(C-D);bPass&=Rx.Pass(P); // the careful operator, in whole dial steps
    bHand&=FMath::Abs(Rx.Gain+D-C)<=Tol;
   }
  }
  Check(bZero&&bIn,TEXT("the take level starts centred and wanders within its range"));
  Check(bPass&&bHand,TEXT("held centred in whole GAIN steps, the receiver stays on its card all the take (the take never stops for it)"));
 }
 { // 2: left alone it is no clean take; held, it is; and always a usable one
  double Most=0;bool bUsable=true;
  for(uint32 Seed=1;Seed<=500;++Seed)for(double Len:{12.,18.,22.})
  {
   int32 Held=0,N=0;for(double T=0;T<Len;T+=.05){Held+=FMath::Abs(Drift(Seed,T,R))<=Tol?1:0;++N;}
   const double Share=double(Held)/N;Most=FMath::Max(Most,Share);
   const double Q=FinalQuality(.95,Share);bUsable&=Q>=UsableFloor&&Q<FS47FreeformSession::CleanRecordQuality;
  }
  Check(Most<HoldClean&&bUsable,FString::Printf(TEXT("left alone a take reads centred at most %.0f%% of the time: usable, never clean"),100.*Most));
  auto Near=[](double A,double B){return FMath::IsNearlyEqual(A,B,1e-9);};
  Check(Near(FinalQuality(.95,1),.95)&&FinalQuality(.95,HoldClean)>=FS47FreeformSession::CleanRecordQuality&&FinalQuality(.95,HoldClean-.01)<FS47FreeformSession::CleanRecordQuality
   &&Near(FinalQuality(.2,0),.2)&&Near(FinalQuality(.5,0),UsableFloor)&&FinalQuality(.5,0)>FS47FreeformSession::PoorRecordQuality,
   TEXT("held 70% of the take keeps the quality; less is under the clean line, never below what reads (nor below a poor start)"));
 }
 { // 3: the needle is seen and heard
  Check(FMath::IsNearlyEqual(Tone(0,Tol,R),1.,1e-9)&&FMath::IsNearlyEqual(Tone(R,Tol,R),FloorFactor,1e-9)&&Tone(Tol+.5,Tol,R)<1&&Tone(Tol+.5,Tol,R)>Tone(R-.1,Tol,R),TEXT("the monitor thins as the needle leaves centre"));
  bool bNo47=true;for(double N=-60;N<=60;N+=1)bNo47&=!LevelText(N,Tol).Contains(TEXT("47"));
  Check(LevelText(0,Tol)==TEXT("CENTRED")&&LevelText(3,Tol)==TEXT("HIGH +3")&&LevelText(-3,Tol)==TEXT("LOW -3")&&bNo47,TEXT("TAKE LEVEL reads CENTRED, HIGH +n or LOW -n, never a 47"));
 }
 { // 4: the cross by hand reads the beam's shape
  bool bShape=PointLevel(4,7)>=.95;for(int32 I=0;I<4;++I)bShape&=PointLevel(I,7)<.6;
  bShape&=PointLevel(0,7)>PointLevel(2,7)&&PointLevel(1,7)>PointLevel(3,7); // the beam is narrower in azimuth
  Check(bShape&&PointReading(4,1)==TEXT("CENTRE / LEVEL 100%")&&FString(PointName(0))==TEXT("NORTH")&&FString(PointName(9))==TEXT("CENTRE"),TEXT("each point of the cross reads a level: the centre full, the sides lower, east and west lowest"));
 }
 { // 5: the wet bench registers the unpaid claims on this print, and only those
  const TArray<FClaimRef> Claims={{TEXT("strange.shade.n3"),TEXT("album4"),false},{TEXT("strange.sky.n3"),TEXT("album4"),true},{TEXT("strange.tall.n3"),TEXT("album5"),false},{TEXT("observer"),TEXT("album4"),false}};
  const TArray<FString> Got=BenchClaims(Claims,TEXT("album4"));
  Check(Got.Num()==2&&Got[0]==TEXT("strange.shade.n3")&&Got[1]==TEXT("observer")&&BenchClaims(Claims,FString()).IsEmpty()&&BenchClaims(Claims,TEXT("album9")).IsEmpty()
   &&BenchLine(0).IsEmpty()&&BenchLine(1).Contains(TEXT("STAMPED AT THE BENCH")),TEXT("a collected print registers its own unpaid claims; a paid one and another print's are left"));
 }
 return bOk;
}
// PHOTO-LOOP-20261122 (S47PhotoLoop.h): the pure rules, and the pickup's stand-ins never left on
bool FS47FreeformSession::PhotoLoopSelfTest(TArray<FString>& Lines)
{
 bool bOk=S47PhotoLoop::SelfTest(Lines);auto Check=[&](bool B,const FString& Name){bOk&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+TEXT("PHOTO-LOOP: ")+Name);return B;};
 FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
 const bool bNone=S.RegisterAtCounter(TEXT("album1"))==0&&S.RegisterAtBench(TEXT("album1"))==0&&!S.bCounterRegister&&!S.bLabRegister;
 bool bStandIn=false;{TGuardValue<bool> AtCounter(S.bCounterRegister,true);bStandIn=!S.CanRegisterPhotoEvidence();}
 Check(bNone&&bStandIn&&!S.bCounterRegister,TEXT("(b) without the station nothing is registered at the counter or the bench, and neither stand-in is left on"));
 S.Stop();
 return bOk;
}
bool FS47FreeformSession::DeskSelfTest(TArray<FString>& Lines)
{
 bool bOk=S47LoopDesk::SelfTest(Lines);auto Check=[&](bool B,const FString& Name){bOk&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+TEXT("LOOP-DESK: ")+Name);return B;};
 const bool bOn=S47LoopDesk::On();
 { // 6: which takes drift, and the take's end decides the clean bonus by the share held
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  if(!Check(S.Work.Num()>0,TEXT("a new session has work to test on"))){S.Stop();return bOk;}
  FJob& J=S.Work[0];J.Source=1;J.CaseTest=-1;
  const bool bLive=S.DeskLive(J)&&S.DriftLive(J);J.Source=0;const bool bCross=S.DeskLive(J)&&!S.DriftLive(J);J.Source=1;
  J.CaseTest=0;const bool bCase=!S.DeskLive(J);J.CaseTest=-1;
  Check(!bOn||(bLive&&bCross&&bCase),TEXT("a live card's take drifts; the calibration cross is clicked instead; a case test is as before"));
  J.Stage=EJobStage::Recorded;J.RecordingSoundVersion=2;J.Day=S.Day();
  J.RecordingQuality=.95;J.DeskHeld=8;J.DeskCounted=10;S.FinishDesk(J);const double QHeld=J.RecordingQuality;const int32 HeldBonus=S.JobBonus(J);
  J.RecordingQuality=.95;J.DeskHeld=2;J.DeskCounted=10;S.FinishDesk(J);const double QLet=J.RecordingQuality;const int32 LetBonus=S.JobBonus(J);
  J.RecordingQuality=.95;J.DeskHeld=J.DeskCounted=0;S.FinishDesk(J);const double QOld=J.RecordingQuality;
  Check(!bOn||(FMath::IsNearlyEqual(QHeld,.95,1e-9)&&QLet<CleanRecordQuality&&QLet>=S47LoopDesk::UsableFloor&&HeldBonus-LetBonus==CleanBonus&&FMath::IsNearlyEqual(QOld,.95,1e-12)&&J.DeskCounted==0),
   TEXT("held 80% the take is clean (+$3); held 20% it is usable without the bonus; a take with nothing measured (an older save) is unchanged"));
  J.Stage=EJobStage::Integrating;J.DeskHeld=3;J.DeskCounted=5;
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));
  Check(Back.Work.Num()>0&&Back.Work[0].DeskHeld==3&&Back.Work[0].DeskCounted==5,TEXT("a take's held share survives a Continue"));
  Back.Stop();
  { // CROSS-NOSTALL-20261121: a cross nobody clicks carries on by itself; a careful scripted player holds GAIN
  const double Limit=FS47FreeformSession::CrossIdleLimit;
  Check(Limit>0&&Limit<=20,TEXT("the idle limit before the cross carries on is a few seconds, not minutes"));
  S.bCrossRunning=true;S.bCrossAuto=false;S.CrossIdle=0;
  S.StepCrossIdle(Limit*2);
  Check(S.CrossIdle==0&&(!bOn||S.bCrossAuto||!S.CrossWaiting()),TEXT("stepping a cross that waits for no one never leaves it stuck (auto at once if it was waiting, nothing to wait for otherwise)"));
  S.bCrossRunning=false;
 }
 Check(!S.PickCross(0)&&!S.CrossWaiting()&&S.RegisterAtBench(TEXT("album1"))==0&&!S.bLabRegister,TEXT("without the station nothing is clicked or registered, and the bench's stand-in is never left on"));
  S.Stop();
 }
 return bOk;
}
