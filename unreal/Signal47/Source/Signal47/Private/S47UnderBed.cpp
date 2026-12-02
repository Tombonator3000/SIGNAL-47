// SOUND-SPACE-20261202: see the header.
#include "S47UnderBed.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Omen.h"
#include "S47FieldRadio.h"
#include "S47IndoorAudio.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Hive.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47UnderBed,Log,All);

namespace S47UnderBedLocal
{
 TAutoConsoleVariable<int32> CvUnderBed(TEXT("s47.audio.UnderBed"),1,
  TEXT("SOUND-SPACE-20261202: 1 (default) a low 28-40 Hz rumble (with its 2nd harmonic for small speakers) rises under everything with the dread of something near, ducked under speech; silent when nothing is. 0: none (as before)."));
 TAutoConsoleVariable<int32> CvUnderBedDrift(TEXT("s47.audio.UnderBedDrift"),1,
  TEXT("DREAD-SETS-20261202 (horror critique 2, weakness 5): 1 (default) the low bed is no danger meter: it comes and goes on its own slow schedule at its own wandering pitch, on empty nights as on bad ones, and goes completely silent before something real (a hush before the last step, a source only coming, the dread past 0.45), held silent 20 s after: the silence is the tell. Ducked under speech. 0: level and pitch follow the dread, as before."));
 double Sat(double V){return FMath::IsFinite(V)?FMath::Clamp(V,0.,1.):0.;}
 S47UnderBed::FBed GBed;
 S47UnderBed::FDrift GDrift;
 uint32 GDriftSeed=0;
 double GClockLast=-1,GRate=1.,GDueCheck=0;bool GDueNow=false; // the game clock's pace (game s a real s); the planned act's check, 4 a second
 bool GLoggedOn=false;
 double Smooth(double A,double B,double X){if(X<=A)return 0.;if(X>=B)return 1.;X=(X-A)/(B-A);return X*X*(3.-2.*X);}
 double Phase(uint32 Seed,uint32 Salt){uint32 H=HashCombine(Seed,Salt);H^=H>>13;H*=0x5bd1e995u;H^=H>>15;return 2.*UE_DOUBLE_PI*double(H%10000u)/10000.;}
}

namespace S47UnderBed
{
using namespace S47UnderBedLocal;

double LevelFor(double Dread01,bool bSpeech,bool bOn)
{
 const double D=Sat(Dread01);
 if(!bOn||D<=FloorDread)return 0.;
 // in from the floor, steeper toward the top (the last stretch is the one felt)
 const double K=FMath::Pow((D-FloorDread)/(1.-FloorDread),1.3);
 return MaxLevel*K*(bSpeech?SpeechDuck:1.);
}

double FreqFor(double Dread01){return HighHz+(LowHz-HighHz)*Sat(Dread01);}

double Breath(double Seconds)
{
 const double S=FMath::IsFinite(Seconds)?Seconds:0.;
 // a slow swell with a slower drift on it, never quite regular
 const double W=.5+.5*FMath::Sin(2.*UE_DOUBLE_PI*LfoHz*S+.6*FMath::Sin(2.*UE_DOUBLE_PI*.017*S));
 return .7+.3*W;
}

bool Enabled(){return CvUnderBed.GetValueOnGameThread()!=0;}
bool DriftOn(){return CvUnderBedDrift.GetValueOnGameThread()!=0;}

double DriftPresence(double Seconds,uint32 Seed)
{
 const double S=FMath::IsFinite(Seconds)?Seconds:0.;
 // two slow swells (about four and a half and under two minutes) on the seed's phases: up a third of the time or so, in spells
 const double R=.6*FMath::Sin(2.*UE_DOUBLE_PI*S/263.+Phase(Seed,0x51u))+.4*FMath::Sin(2.*UE_DOUBLE_PI*S/101.+Phase(Seed,0x52u));
 return Smooth(.25,.7,R);
}

double DriftFreq(double Seconds,uint32 Seed)
{
 const double S=FMath::IsFinite(Seconds)?Seconds:0.;
 return FMath::Clamp(33.+4.*FMath::Sin(2.*UE_DOUBLE_PI*S/149.+Phase(Seed,0x53u))+1.5*FMath::Sin(2.*UE_DOUBLE_PI*S/37.+Phase(Seed,0x54u)),LowHz,HighHz);
}

double DriftLevel(FDrift& St,double Seconds,uint32 Seed,double Dread01,bool bBefore,bool bSpeech,double Dt)
{
 // before something real: nothing at all, and held a while after the last sign of it
 if(bBefore||Sat(Dread01)>=DropDread){St.Silent=HoldAfter;return 0.;}
 if(St.Silent>0.){St.Silent=FMath::Max(0.,St.Silent-(FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.));return 0.;}
 return MaxLevel*DriftShare*DriftPresence(Seconds,Seed)*(bSpeech?SpeechDuck:1.);
}

bool ActDue(double NowClock,double ActClock,double GameRate,bool bNear)
{
 if(!bNear||!FMath::IsFinite(NowClock)||!FMath::IsFinite(ActClock)||!FMath::IsFinite(GameRate)||GameRate<=0.)return false;
 return NowClock>=ActClock-DueLead*GameRate&&NowClock<=ActClock+DueAfter*GameRate;
}

bool BeforeOf(US47Main* M)
{
 if(!M||!M->IsFreeform()||M->Mode!=US47Main::EMode::Play)return false;
 if(M->Omen.IsValid())for(const FS47OmenSource& S:M->Omen->Sources())if(S.bHushOnly||(S.bComing&&!FS47Omen::IsScript(S.Id)))return true;
 return GDueNow;
}

namespace
{
 // the planned act due near the player (S47Hive's plan): measured four times a second
 void UnderBedStepDue(US47Main* M,double Dt)
 {
  using namespace S47UnderBedLocal;
  FS47FreeformSession* F=M&&M->IsFreeform()?M->Freeform.Get():nullptr;
  if(!F||!F->Active()){GClockLast=-1;GDueNow=false;return;}
  const double Clock=F->Clock();
  if(GClockLast>=0&&Dt>0.){const double Moved=Clock-GClockLast;if(Moved>=0.&&Moved<=Dt*600.)GRate=FMath::Lerp(GRate,Moved/Dt,FMath::Min(1.,Dt*2.));}
  GClockLast=Clock;
  if((GDueCheck-=Dt)>0.)return;
  GDueCheck=.25;GDueNow=false;
  if(!S47Hive::On())return;
  const int32 Night=FS47FreeformSession::NightOf(Clock);
  const FString Area=IsValid(M->Web.Get())?M->Web->Area():FString();
  for(const FS47HiveEmission& E:S47Hive::TonightEmissions())
  {
   if(E.Night!=Night||E.ActId.IsNone())continue;
   bool bNear=E.bNoPlace||(E.bAtSaro&&Area==TEXT("saro"));
   if(!bNear&&F->EventPlaces&&E.PlaceId.StartsWith(TEXT("place:")))
    if(const FS47EventPlace* P=F->EventPlaces->Find(E.PlaceId.Mid(6))){const double D=F->EventPlaces->DistanceFromPlayer(*P);bNear=D>=0.&&D<=S47UnderBed::DueNearM;}
   if(S47UnderBed::ActDue(Clock,E.ActClock,FMath::Max(GRate,1.),bNear)){GDueNow=true;return;}
  }
 }
}

double DreadOf(US47Main* M)
{
 if(!M||!M->IsFreeform()||M->Mode!=US47Main::EMode::Play)return 0.;
 double D=0.;
 if(M->Omen.IsValid())D=FMath::Max(D,Sat(M->Omen->Level()));
 if(M->FieldRadio.IsValid())D=FMath::Max(D,Sat(M->FieldRadio->DreadNow()));
 return D;
}

void FBed::Build(US47Audio* A)
{
 FS47AudioContext& C=*A->Ctx;
 FS47AudioContext::FBatch Batch(C);
 const double T=C.CurrentTime();
 Out=C.CreateGain();Out->Gain.SetValue(0.);Out->Connect(A->Amb);
 // the rumble: brown noise, a band from about 24 to 40 Hz
 Noise=A->NoiseSrc(true,true);
 auto Lp=C.CreateBiquadFilter();Lp->SetType(TEXT("lowpass"));Lp->Frequency.SetValue(40.);Lp->Q.SetValue(.7);
 auto Hp=C.CreateBiquadFilter();Hp->SetType(TEXT("highpass"));Hp->Frequency.SetValue(24.);
 auto Ng=C.CreateGain();Ng->Gain.SetValue(2.6);
 Noise->Connect(Lp);Lp->Connect(Hp);Hp->Connect(Ng);Ng->Connect(Out);
 // the sub and its 2nd harmonic (a TV or a laptop has nothing at 30 Hz; the octave above is what it can hint at)
 const double F=FreqNow>0.?FreqNow:HighHz;
 Sub=C.CreateOscillator();Sub->Frequency.SetValue(F);
 auto Sg=C.CreateGain();Sg->Gain.SetValue(.22);Sub->Connect(Sg);Sg->Connect(Out);
 Second=C.CreateOscillator();Second->Frequency.SetValue(2.*F);
 auto Hg=C.CreateGain();Hg->Gain.SetValue(.14);Second->Connect(Hg);Hg->Connect(Out);
 Noise->Start(T,FMath::FRand()*2.);Sub->Start(T);Second->Start(T);
 For=A;WantNow=0.;
}

void FBed::Set(US47Audio* A,double Level,double Freq,double Tau)
{
 if(!A||!A->Ctx.IsValid()||!A->Amb.IsValid())return;
 if(For.Get()!=A){Out.Reset();Sub.Reset();Second.Reset();Noise.Reset();WantNow=-1;FreqNow=-1;For=A;} // (another audio: its graph went with the old one)
 const double L=FMath::IsFinite(Level)?FMath::Clamp(Level,0.,1.):0.;
 if(!Out.IsValid())
 {
  if(L<=0.)return; // made only when wanted
  FreqNow=FMath::Clamp(Freq,20.,80.);
  Build(A);
 }
 FS47AudioContext::FBatch Batch(*A->Ctx);
 const double T=A->Ctx->CurrentTime(),Tc=FMath::Clamp(Tau,.01,10.);
 // (only a change worth hearing: the timelines stay short)
 if(WantNow<0.||FMath::Abs(L-WantNow)>.004||(L==0.&&WantNow!=0.)){Out->Gain.CancelAndHoldAtTime(T);Out->Gain.SetTargetAtTime(L,T,Tc);WantNow=L;}
 const double F=FMath::Clamp(FMath::IsFinite(Freq)?Freq:HighHz,20.,80.);
 if(FMath::Abs(F-FreqNow)>.25)
 {
  FreqNow=F;
  if(Sub.IsValid())Sub->Frequency.SetTargetAtTime(F,T,2.);
  if(Second.IsValid())Second->Frequency.SetTargetAtTime(2.*F,T,2.);
 }
}

void FBed::Stop(US47Audio* A,float Fade)
{
 if(A&&A->Ctx.IsValid()&&For.Get()==A&&Out.IsValid())
 {
  FS47AudioContext::FBatch Batch(*A->Ctx);
  const double T=A->Ctx->CurrentTime();
  Out->Gain.CancelAndHoldAtTime(T);Out->Gain.SetTargetAtTime(0.,T,FMath::Max(.01f,Fade));
  const double End=T+FMath::Max(.05f,Fade)*6.;
  if(Noise.IsValid())Noise->Stop(End);
  if(Sub.IsValid())Sub->Stop(End);
  if(Second.IsValid())Second->Stop(End);
 }
 Out.Reset();Sub.Reset();Second.Reset();Noise.Reset();WantNow=-1;FreqNow=-1;QuietFor=0;
}

void Step(US47Main* M,double Dt)
{
 US47Audio* A=M?M->Audio.Get():nullptr;
 if(!A||!A->Ctx.IsValid()||!A->bReady)return;
 const bool bLive=M->IsFreeform()&&M->Mode==US47Main::EMode::Play&&!M->bPausedByMenu;
 const double Dread=bLive?DreadOf(M):0.;
 const bool bSpeech=A->PhonePlaying()||FS47FieldRadio::DaleOnAir(M);
 const double Now=A->Ctx->CurrentTime();
 const bool bDrift=DriftOn();
 double L=0.,Hz=FreqFor(Dread),Tau=bSpeech?.25:1.2;
 if(!bDrift)L=bLive?LevelFor(Dread,bSpeech,Enabled()):0.;
 else
 {
  // DREAD-SETS-20261202 (s47.audio.UnderBedDrift): its own schedule and pitch; gone at once before something real
  if(GDriftSeed==0)GDriftSeed=uint32(FPlatformTime::Cycles())|1u;
  UnderBedStepDue(bLive?M:nullptr,Dt);
  const bool bBefore=bLive&&BeforeOf(M);
  const bool bWasSilent=GDrift.Silent>0.;
  L=bLive&&Enabled()?DriftLevel(GDrift,Now,GDriftSeed,Dread,bBefore,bSpeech,Dt):0.;
  Hz=DriftFreq(Now,GDriftSeed);
  if(bLive&&GDrift.Silent>0.&&!bWasSilent){Tau=DropTau;UE_LOG(LogS47UnderBed,Display,TEXT("S47: under bed: dropped out (dread %.2f%s)"),Dread,bBefore?TEXT(", a hush or something coming"):TEXT(""));}
  else if(GDrift.Silent>0.)Tau=DropTau;
  else if(!bSpeech)Tau=3.;
 }
 // speech: duck fast; the dread itself rises and falls slowly
 GBed.Set(A,L*Breath(Now),Hz,Tau);
 if(L>0.){GBed.QuietFor=0;if(!GLoggedOn){GLoggedOn=true;UE_LOG(LogS47UnderBed,Display,TEXT("S47: under bed: up (dread %.2f, level %.3f, %.1f Hz%s)"),Dread,L,Hz,bDrift?TEXT(", drifting"):TEXT(""));}}
 else if(GBed.Running()&&(GBed.QuietFor+=FMath::Max(0.,Dt))>10.)
 {
  GBed.Stop(A,.5f);
  if(GLoggedOn){GLoggedOn=false;UE_LOG(LogS47UnderBed,Display,TEXT("S47: under bed: let go"));}
 }
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bPass,const FString& Why){Lines.Add(FString::Printf(TEXT("%s under bed: %s"),bPass?TEXT("PASS"):TEXT("FAIL"),*Why));bAll&=bPass;};
 Check(LevelFor(0.,false,true)==0.&&LevelFor(FloorDread,false,true)==0.&&LevelFor(1.,false,false)==0.,TEXT("silent at dread 0, at the floor, and with s47.audio.UnderBed 0"));
 Check(LevelFor(.5,false,true)>0.&&LevelFor(1.,false,true)>LevelFor(.5,false,true)&&FMath::IsNearlyEqual(LevelFor(1.,false,true),MaxLevel),TEXT("rises with the dread to its most at full"));
 Check(FMath::IsNearlyEqual(LevelFor(.8,true,true),LevelFor(.8,false,true)*SpeechDuck),TEXT("ducked under speech"));
 Check(FreqFor(0.)==HighHz&&FreqFor(1.)==LowHz&&FreqFor(.5)>LowHz&&FreqFor(.5)<HighHz,TEXT("the sub is 40 Hz at the floor, 28 Hz at full dread"));
 {
  double Lo=1,Hi=0;for(double S=0;S<120;S+=.25){Lo=FMath::Min(Lo,Breath(S));Hi=FMath::Max(Hi,Breath(S));}
  Check(Lo>=.7-1e-9&&Hi<=1.+1e-9&&Hi-Lo>.2,TEXT("the slow LFO breathes between 0.7 and 1"));
 }
 Check(DreadOf(nullptr)==0.,TEXT("no game: no dread"));
 Check(ActDue(1000.,1020.,10.,true)&&!ActDue(1000.,1030.,10.,true)&&ActDue(1110.,1000.,10.,true)&&!ActDue(1130.,1000.,10.,true)&&!ActDue(1000.,1020.,10.,false)&&!ActDue(1000.,1020.,std::numeric_limits<double>::quiet_NaN(),true),
  TEXT("DREAD-SETS: a planned act near the player: silent from 2.5 real s before it is due (the game clock's pace) to 12 s after; not when it is elsewhere"));
 // DREAD-SETS-20261202 (s47.audio.UnderBedDrift): no danger meter. A simulated hour: a low background dread with three near contacts,
 // each one rising over 30 s, with a hush 2.5 s before it (the ladder's last step).
 {
  Check(DriftOn(),TEXT("DREAD-SETS: s47.audio.UnderBedDrift is 1 as shipped"));
  bool bQuietAtContact=true,bSomeOnEmpty=true,bPitchOwn=true;double WorstR=0.,OldR=1.;
  const auto Corr=[](const TArray<double>& X,const TArray<double>& Y)
  {
   const int32 N=X.Num();double Mx=0,My=0;for(int32 I=0;I<N;++I){Mx+=X[I];My+=Y[I];}Mx/=N;My/=N;
   double C=0,Vx=0,Vy=0;for(int32 I=0;I<N;++I){C+=(X[I]-Mx)*(Y[I]-My);Vx+=FMath::Square(X[I]-Mx);Vy+=FMath::Square(Y[I]-My);}
   return Vx>0&&Vy>0?C/FMath::Sqrt(Vx*Vy):0.;
  };
  for(uint32 Seed:{3u,77u,1986u,0xBEEFu,12345u})
  {
   const double Contacts[3]={600.+double(Seed%97),1500.,2700.-double(Seed%61)};
   FDrift D;TArray<double> Xs,Ys,Old,Hzs;bool bOnEmpty=false;
   for(double T=0;T<3600.;T+=.25)
   {
    double Dr=.1+.05*FMath::Sin(T/40.);bool bBefore=false,bNear=false,bEmpty=true;
    for(const double C:Contacts){if(T>=C-30.&&T<C+20.){Dr=FMath::Max(Dr,FMath::Min(1.,(T-(C-30.))/30.));bEmpty=false;}if(T>=C-2.5&&T<C)bBefore=true;if(T>=C-2.&&T<=C)bNear=true;}
    const double L=DriftLevel(D,T,Seed,Dr,bBefore,false,.25);
    if(bNear&&L>0.)bQuietAtContact=false;
    if(bEmpty&&L>0.)bOnEmpty=true;
    Xs.Add(Dr);Ys.Add(L);Old.Add(LevelFor(Dr,false,true));Hzs.Add(DriftFreq(T,Seed));
   }
   bSomeOnEmpty&=bOnEmpty;
   WorstR=FMath::Max(WorstR,FMath::Abs(Corr(Xs,Ys)));OldR=FMath::Min(OldR,Corr(Xs,Old));
   bPitchOwn&=FMath::Abs(Corr(Xs,Hzs))<.3;
  }
  Check(WorstR<.3&&OldR>.6,FString::Printf(TEXT("DREAD-SETS: over a simulated night the bed's level hardly follows the danger (|r| at most %.2f over five seeds; the old meter %.2f)"),WorstR,OldR));
  Check(bQuietAtContact,TEXT("DREAD-SETS: completely silent the last 2 s before each near contact (the hush), and while it is near"));
  Check(bSomeOnEmpty,TEXT("DREAD-SETS: present at times with nothing near"));
  Check(bPitchOwn,TEXT("DREAD-SETS: its pitch wanders by itself, not with the danger"));
  {
   FDrift D;bool bHeld=true;
   DriftLevel(D,0.,7u,.9,false,false,.25);
   for(double T=0;T<HoldAfter-1.;T+=.5)bHeld&=DriftLevel(D,T,7u,0.,false,false,.5)==0.;
   double Back=0;for(double T=0;T<600.;T+=.5)Back=FMath::Max(Back,DriftLevel(D,T,7u,0.,false,false,.5));
   Check(bHeld&&Back>0.,TEXT("DREAD-SETS: held silent a while after the danger, then back on its own schedule"));
  }
  {
   double Hi=0,Lo=1e9;bool bDuck=true;
   for(double T=0;T<900.;T+=1.){const double F=DriftFreq(T,5u);Hi=FMath::Max(Hi,F);Lo=FMath::Min(Lo,F);FDrift A,B;const double P=DriftLevel(A,T,5u,0.,false,false,1.),Q=DriftLevel(B,T,5u,0.,false,true,1.);bDuck&=FMath::IsNearlyEqual(Q,P*SpeechDuck);}
   Check(Lo>=LowHz&&Hi<=HighHz&&Hi-Lo>4.&&bDuck,TEXT("DREAD-SETS: its pitch stays within 28-40 Hz and moves; under speech still ducked"));
  }
 }
 // the sounding, offline: nothing made at dread 0; up when asked; down again
 US47Audio* A=S47IndoorAudio::NewTestAudio();
 if(A)
 {
  TArray<float> Pcm;Pcm.SetNumZeroed(4800*2);
  const auto Rms=[&](double Secs){double E=0;int64 N=0;for(double T=0;T<Secs;T+=.1){A->Ctx->Render(Pcm.GetData(),4800,2);A->Ctx->Tick(.1);for(int32 J=0;J<4800;++J){E+=double(Pcm[J*2])*Pcm[J*2];++N;}}return FMath::Sqrt(E/FMath::Max<int64>(1,N));};
  FBed B;
  B.Set(A,LevelFor(0.,false,true),FreqFor(0.),.05);
  const double Quiet=Rms(1.);
  Check(!B.Running()&&Quiet<1e-7,FString::Printf(TEXT("at dread 0 nothing is made and nothing is heard (rms %.2g)"),Quiet));
  B.Set(A,LevelFor(.9,false,true),FreqFor(.9),.05);Rms(.5);
  const double Up=Rms(1.);
  B.Set(A,LevelFor(.9,true,true),FreqFor(.9),.05);Rms(.5);
  const double Under=Rms(1.);
  B.Set(A,0.,FreqFor(0.),.05);Rms(.5);
  const double Down=Rms(1.);
  Check(B.Running()&&Up>2e-3,FString::Printf(TEXT("at dread 0.9 it is heard (rms %.3g)"),Up));
  Check(Under<Up*.5,FString::Printf(TEXT("under speech it steps back (rms %.3g against %.3g)"),Under,Up));
  Check(Down<Up*.01,FString::Printf(TEXT("back at 0 it is gone again (rms %.2g)"),Down));
  B.Stop(A,.05f);
  A->Ctx->Close();
 }
 else Check(false,TEXT("an offline audio for the render"));
 return bAll;
}
}
