// SOUND-SPACE-20261202: see the header.
#include "S47UnderBed.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Omen.h"
#include "S47FieldRadio.h"
#include "S47IndoorAudio.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47UnderBed,Log,All);

namespace S47UnderBedLocal
{
 TAutoConsoleVariable<int32> CvUnderBed(TEXT("s47.audio.UnderBed"),1,
  TEXT("SOUND-SPACE-20261202: 1 (default) a low 28-40 Hz rumble (with its 2nd harmonic for small speakers) rises under everything with the dread of something near, ducked under speech; silent when nothing is. 0: none (as before)."));
 double Sat(double V){return FMath::IsFinite(V)?FMath::Clamp(V,0.,1.):0.;}
 S47UnderBed::FBed GBed;
 bool GLoggedOn=false;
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
 const double L=bLive?LevelFor(Dread,bSpeech,Enabled()):0.;
 const double Now=A->Ctx->CurrentTime();
 // speech: duck fast; the dread itself rises and falls slowly
 GBed.Set(A,L*Breath(Now),FreqFor(Dread),bSpeech?.25:1.2);
 if(L>0.){GBed.QuietFor=0;if(!GLoggedOn){GLoggedOn=true;UE_LOG(LogS47UnderBed,Display,TEXT("S47: under bed: up (dread %.2f, level %.3f, %.1f Hz)"),Dread,L,FreqFor(Dread));}}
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
