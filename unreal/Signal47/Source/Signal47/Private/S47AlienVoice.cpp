#include "S47AlienVoice.h"
#include "S47Audio.h"
#include "Async/Async.h"
#include "Misc/ScopeLock.h"

// ALIEN-VOICES-20261118: see the header. The clips are copied in Tools/alienvoice/alien_voice.py (keep in step: the same draws in
// the same order, so that the ear's copy is what the game plays).
namespace S47AlienVoiceLocal
{
 constexpr float Rate=48000.f;
 constexpr double TwoPi=2.*UE_DOUBLE_PI;
 // S47AlienKinds' xorshift.
 struct FRng
 {
  uint32 S;
  explicit FRng(uint32 Seed):S(Seed?Seed:0x9e3779b9u){for(int32 I=0;I<4;++I)Next();}
  double Next(){S^=S<<13;S^=S>>17;S^=S<<5;return double(float(S&0xffffffu)/16777216.f);}
  double Range(double A,double B){return A+(B-A)*Next();}
  double Noise(){return 2.*Next()-1.;}
 };
 // An RBJ band-pass with 0 dB at its peak.
 struct FBand
 {
  double B0=0,B2=0,A1=0,A2=0,X1=0,X2=0,Y1=0,Y2=0;
  FBand(double Fc,double Q){Tune(Fc,Q);}
  void Tune(double Fc,double Q)
  {
   const double W=TwoPi*FMath::Min(Fc,double(Rate)*.45)/Rate,Al=FMath::Sin(W)/(2.*Q),A0=1.+Al;
   B0=Al/A0;B2=-Al/A0;A1=-2.*FMath::Cos(W)/A0;A2=(1.-Al)/A0;
  }
  double operator()(double X){const double Y=B0*X+B2*X2-A1*Y1-A2*Y2;X2=X1;X1=X;Y2=Y1;Y1=Y;return Y;}
 };
 double Smooth(double X){X=FMath::Clamp(X,0.,1.);return X*X*(3.-2.*X);}
 double Hump(double U){return U>=0.&&U<=1.?FMath::Square(FMath::Sin(UE_DOUBLE_PI*U)):0.;}
 int32 Samples(double Secs){return int32(Secs*Rate);}
 void Level(TArray<float>& O,double Peak)
 {
  double P=0;for(const float V:O)P=FMath::Max(P,double(FMath::Abs(V)));
  if(P>1e-9){const float K=float(Peak/P);for(float& V:O)V*=K;}
 }
 // One dry click: a little noise through a narrow band, gone in a few milliseconds.
 void Tick(TArray<float>& O,FRng& R,double At,double Fc,double Amp,double Tau)
 {
  FBand B(Fc,6.);const int32 I0=Samples(At),Len=int32(Tau*8.*Rate),Burst=int32(.0006*Rate);
  for(int32 K=0;K<Len;++K)
  {
   const int32 I=I0+K;if(I>=O.Num())break;
   const double X=K<Burst?R.Noise():0.;
   O[I]+=float(Amp*9.*B(X)*FMath::Exp(-K/(Tau*Rate)));
  }
 }

 void GreyBreath(FRng& R,TArray<float>& O)
 {
  // A loop of 6.4 s: quick shallow breaths, uneven, one held now and then; silent at both ends.
  O.SetNumZeroed(Samples(6.4));const int32 N=O.Num();
  double T=.25;
  while(T<6.4-1.3)
  {
   const double Ins=R.Range(.30,.46),Gap=R.Range(.04,.09),Outs=R.Range(.38,.62);
   const double Fi=R.Range(2300.,2900.),Fo=R.Range(1300.,1700.);
   FBand Bi(Fi,1.3),Bo(Fo,.9);
   const double Whistle=R.Range(2850.,3300.),A=R.Range(.7,1.);
   const int32 I0=Samples(T),I1=Samples(T+Ins);
   for(int32 I=I0;I<FMath::Min(I1,N);++I)
   {
    const double U=double(I-I0)/FMath::Max(1,I1-I0),E=Hump(U)*A;
    O[I]+=float(E*(Bi(R.Noise())*1.4+.05*FMath::Sin(TwoPi*Whistle*I/Rate)));
   }
   const int32 O0=Samples(T+Ins+Gap),O1=Samples(T+Ins+Gap+Outs);
   for(int32 I=O0;I<FMath::Min(O1,N);++I)
   {
    const double U=double(I-O0)/FMath::Max(1,O1-O0);
    const double E=FMath::Square(FMath::Sin(UE_DOUBLE_PI*FMath::Min(1.,U/.25)/2.))*FMath::Pow(1.-U,1.5)*A;
    const double Flutter=1.+.35*FMath::Sin(TwoPi*24.*I/Rate);
    O[I]+=float(E*Flutter*Bo(R.Noise())*1.2);
   }
   T+=Ins+Gap+Outs;
   if(R.Next()<.3){const double Fc=R.Range(3800.,4600.);Tick(O,R,T+.02,Fc,.25,.0025);} // a wet click of the lips after it
   const bool bHold=R.Next()<.2;
   T+=bHold?R.Range(1.,1.4):R.Range(.22,.62);
  }
  Level(O,.5);
 }
 void GreyChitter(FRng& R,TArray<float>& O)
 {
  // 1.4 s: a run of small clicks that quickens and slows again, and ends higher, as if it asked.
  O.SetNumZeroed(Samples(1.4));
  const int32 Clicks=7+int32(R.Next()*8.);
  double T=.06;const double Base=R.Range(2900.,3600.);
  for(int32 K=0;K<Clicks;++K)
  {
   const double X=double(K)/FMath::Max(1,Clicks-1);const bool bAsk=K>=Clicks-2;
   const double Fc=Base*(1.+.25*X)*(bAsk?1.32:1.)*R.Range(.96,1.04);
   const double Amp=R.Range(.55,1.);
   Tick(O,R,T,Fc,Amp,.0018);
   T+=.085-.06*FMath::Sin(UE_DOUBLE_PI*X)+R.Range(-.008,.008);
  }
  const int32 Tongue=1+int32(R.Next()*2.); // the tongue: lower, wetter
  for(int32 K=0;K<Tongue;++K){const double At=R.Range(.05,T);const double Fc=R.Range(700.,950.);Tick(O,R,At,Fc,.6,.007);}
  Level(O,.7);
 }
 void TallHum(FRng& R,TArray<float>& O)
 {
  // A loop of 8 s: whole cycles of every partial in it, and the rumble cross-faded into its own start.
  constexpr double L=8.;O.SetNumZeroed(Samples(L));const int32 N=O.Num();
  const double Ph=R.Range(0.,1.);
  static const double F[7]={17.,34.,51.,38.,39.25,68.,136.},Amp[7]={.50,.34,.22,.16,.16,.07,.035};
  static const bool bSwell[7]={false,false,true,false,false,true,true};
  const int32 Xf=Samples(1.);TArray<double> Rumble;Rumble.SetNumZeroed(N+Xf);
  double Lo=0;const double A=1.-FMath::Exp(-TwoPi*55./Rate);
  for(int32 I=0;I<N+Xf;++I){Lo+=A*(R.Noise()-Lo);Rumble[I]=Lo;}
  for(int32 I=0;I<N;++I)
  {
   const double T=I/double(Rate),Swell=.7+.3*FMath::Sin(TwoPi*.625*T);
   double V=0;for(int32 K=0;K<7;++K)V+=Amp[K]*(bSwell[K]?Swell:1.)*FMath::Sin(TwoPi*(F[K]*T+Ph));
   const double G=I<Xf?double(I)/Xf:1.;
   const double Rb=Rumble[I]*G+(I<Xf?Rumble[N+I]*(1.-G):0.);
   O[I]=float(V+2.2*Rb);
  }
  Level(O,.6);
 }
 void TallInhale(FRng& R,TArray<float>& O)
 {
  // 2.9 s: one long breath in that goes on too long and sinks as it fills, then stops dead. No breath out.
  O.SetNumZeroed(Samples(2.9));
  const double Dur=R.Range(2.3,2.55),Cut=.025,F0=R.Range(1600.,1900.),F1=R.Range(380.,460.);
  FBand B(F0,1.4),B2(F0*2.1,3.);double ThroatPh=0;
  const int32 End=Samples(Dur+Cut);
  for(int32 I=0;I<End&&I<O.Num();++I)
  {
   const double T=I/double(Rate),X=FMath::Min(1.,T/Dur);
   const double Fc=F0*FMath::Pow(F1/F0,FMath::Pow(X,.8));
   if(I%64==0){B.Tune(Fc,1.4);B2.Tune(Fc*2.1,3.);}
   const double E=FMath::Pow(X,1.6)*(T<Dur?1.:FMath::Max(0.,1.-(T-Dur)/Cut));
   ThroatPh+=(140.-45.*X)/Rate;
   const double Throat=.06*FMath::Sin(TwoPi*ThroatPh)*(.5+.5*R.Next());
   const double Nb=B(R.Noise()),Nb2=B2(R.Noise());
   O[I]=float(E*(Nb*1.5+Nb2*.5+Throat));
  }
  // and under it, as it stops, something large settles
  for(int32 K=0;K<Samples(.45);++K)
  {
   if(End+K>=O.Num())break;
   const double T=K/double(Rate);
   O[End+K]+=float(.3*FMath::Exp(-T/.12)*FMath::Sin(TwoPi*34.*T)*FMath::Min(1.,T/.01));
  }
  Level(O,.6);
 }
 void PaleRasp(FRng& R,TArray<float>& O)
 {
  // A loop of 4.2 s: five quick breaths, in and out, rasped 45 times a second, through a low throat.
  constexpr double L=4.2,Per=L/5.;O.SetNumZeroed(Samples(L));
  const double Fi=R.Range(1000.,1250.);const double Fo=R.Range(700.,850.);
  FBand Bi(Fi,.8),Bo(Fo,.8);
  for(int32 I=0;I<O.Num();++I)
  {
   const double T=I/double(Rate),P=FMath::Fmod(T/Per+.9,1.); // the seam falls in the pause between breaths
   const double Ein=P<.36?Hump(P/.36):0.,Eout=P>=.42&&P<.87?Hump((P-.42)/.45):0.;
   const double Rasp=.4+.6*(FMath::Fmod(T*45.,1.)<.35?1.6:.15);
   const double Ni=Bi(R.Noise()),No=Bo(R.Noise());
   O[I]=float(Rasp*(.7*Ein*Ni+Eout*No));
  }
  Level(O,.55);
 }
 void ContactVoice(FRng& R,TArray<float>& O)
 {
  // 3.4 s: syllables from a throat too slow and too long, mouths no person makes (a low first resonance and a very high second),
  // each swelled, cut short and lifted at its end, rung at 31 Hz. No words, no person's voice.
  constexpr double L=3.4;O.SetNumZeroed(Samples(L));const int32 N=O.Num();
  struct FSyl{double At,Len,F1,F2;};TArray<FSyl> Syl;
  for(double T=.18;T<L-.45;)
  {
   const double Len=R.Range(.22,.48);const double Fa=R.Range(260.,420.);const double Fb=R.Range(2200.,2900.);
   Syl.Add({T,Len,Fa,Fb});
   const bool bPause=R.Next()<.3;
   T+=Len+(bPause?R.Range(.18,.34):R.Range(.05,.11));
  }
  FBand Fm1(300.,6.),Fm2(2500.,9.),Fm3(3400.,8.);
  double Ph=0,Period=1.,Tilt=0;const double Ta=1.-FMath::Exp(-TwoPi*700./Rate); // a throat's pulse is soft, not a click
  TArray<double> Comb;Comb.SetNumZeroed(Samples(.007));int32 Ci=0,S=0;
  Fm1.Tune(Syl[0].F1,6.);Fm2.Tune(Syl[0].F2,9.);
  for(int32 I=0;I<N;++I)
  {
   const double T=I/double(Rate);
   while(S<Syl.Num()-1&&T>Syl[S].At+Syl[S].Len){++S;Fm1.Tune(Syl[S].F1,6.);Fm2.Tune(Syl[S].F2,9.);}
   const FSyl& Y=Syl[S];const double U=(T-Y.At)/Y.Len;const bool bIn=U>=0.&&U<=1.;
   const double Env=bIn?FMath::Pow(FMath::Min(1.,U/.7),1.5)*(U<.92?1.:FMath::Max(0.,(1.-U)/.08)):0.;
   const double F0=64.*(bIn?1.+.3*Smooth((U-.6)/.4):1.);
   Ph+=F0/Rate;double Pulse=0;
   if(Ph>=Period){Ph-=Period;Period=1.+R.Range(-.06,.06);Pulse=1.;} // the throat does not keep time
   Tilt+=Ta*(Pulse*Env*40.-Tilt);
   const double Src=Tilt+.05*R.Noise()*FMath::Max(Env,.15);
   double V=Fm1(Src)+Fm2(Src)*.5+Fm3(Src)*.25;
   V*=.55+.45*FMath::Sin(TwoPi*31.*T);
   const double D=Comb[Ci];Comb[Ci]=V+.45*D;Ci=(Ci+1)%Comb.Num();
   O[I]=float(FMath::Atan((V+.6*D)*3.));
  }
  Level(O,.6);
 }
 void RadioBleed(uint32 Seed,FRng& R,TArray<float>& O)
 {
  // 2.6 s: the contact voice as a set picks it up when one is near: squelch open, a piece of it in the set's band breaking up
  // under hiss, squelch closed.
  TArray<float> Voice;{FRng Rv(Seed^0x5a5au);ContactVoice(Rv,Voice);}
  constexpr double L=2.6,Op=.12,Cl=.12;O.SetNumZeroed(Samples(L));
  const int32 Start=Samples(R.Range(.1,.6));
  FBand Hp(900.,.5),Lp(1700.,.7);double Drop=0;
  for(int32 I=0;I<O.Num();++I)
  {
   const double T=I/double(Rate);const bool bOpen=T>=Op&&T<=L-Cl;
   double V=bOpen?Voice[(Start+I)%Voice.Num()]:0.;
   if(R.Next()<.00015)Drop=R.Range(.03,.12);
   const double Keep=Drop>0?.12:1.;Drop=FMath::Max(0.,Drop-1./Rate);
   const double Flutter=.75+.25*FMath::Sin(TwoPi*7.*T+2.*FMath::Sin(TwoPi*.9*T));
   V=Lp(Hp(V))*7.*Keep*Flutter;
   const double Hiss=R.Noise()*(bOpen?.06:.45);
   const double Click=FMath::Exp(-T*340.)*.25+(T>L-Cl?FMath::Exp(-(T-(L-Cl))*340.)*.2:0.);
   O[I]=float(FMath::Atan((V+Hiss+Click)*1.5)*.66*FMath::Min(1.,(L-T)/.01));
  }
  Level(O,.42);
 }

 uint32 ClipSeed(int32 Clip,int32 Variant){return uint32(4747+131*Clip+17*Variant);}
 constexpr int32 NumClips=int32(S47AlienVoice::EClip::Num);
 // The made clips, by Clip*16+Variant. Filled by Prewarm's worker or, before it, by Clip on the caller's thread; read under the lock.
 TMap<int32,TSharedPtr<FS47AudioBuffer>>& Made(){static TMap<int32,TSharedPtr<FS47AudioBuffer>> M;return M;}
 FCriticalSection& MadeLock(){static FCriticalSection L;return L;}
 TAtomic<bool> bPrewarming(false);
 int32 MomentCount[int32(ES47Appearance::Num)]={};
 // As US47Audio::Panner (equal power, inverse distance) onto the SFX bus.
 TSharedRef<FS47PannerNode> Pan(US47Audio* A,const FVector& At,double Ref,double Rolloff,double MaxD=60.)
 {
  auto P=A->Ctx->CreatePanner();
  P->PanningModel=TEXT("equalpower");P->DistanceModel=ES47DistanceModel::Inverse;P->RefDistance=Ref;P->RolloffFactor=Rolloff;P->MaxDistance=MaxD;
  P->SetPosition(At.X,At.Y,At.Z);P->Connect(A->SfxBus);
  return P;
 }

 // The bed of each kind: its clip, its level on the bus at the nearest (before the panner), the panner's reference distance and
 // rolloff, and its rate when it hunts.
 struct FKind { S47AlienVoice::EClip Bed; double Gain,Ref,Rolloff,HuntRate; };
 const FKind& KindOf(ES47AlienVoice V)
 {
  static const FKind K[int32(ES47AlienVoice::Num)]={
   {S47AlienVoice::EClip::GreyBreath,1.3,1.5,1.,1.12},
   {S47AlienVoice::EClip::TallHum,.38,6.,.5,1.},
   {S47AlienVoice::EClip::PaleRasp,1.,1.5,1.,1.15}};
  return K[FMath::Clamp(int32(V),0,int32(ES47AlienVoice::Num)-1)];
 }
}

int32 S47AlienVoice::Variants(EClip Clip)
{
 static const int32 V[S47AlienVoiceLocal::NumClips]={1,4,1,3,1,3,3};
 return V[FMath::Clamp(int32(Clip),0,S47AlienVoiceLocal::NumClips-1)];
}

const TCHAR* S47AlienVoice::ClipName(EClip Clip)
{
 static const TCHAR* const N[S47AlienVoiceLocal::NumClips]={TEXT("grey_breath"),TEXT("grey_chitter"),TEXT("tall_hum"),TEXT("tall_inhale"),TEXT("pale_rasp"),TEXT("contact_voice"),TEXT("radio_bleed")};
 return N[FMath::Clamp(int32(Clip),0,S47AlienVoiceLocal::NumClips-1)];
}

void S47AlienVoice::Render(EClip Clip,int32 Variant,TArray<float>& Out)
{
 using namespace S47AlienVoiceLocal;
 const int32 C=FMath::Clamp(int32(Clip),0,NumClips-1);
 const int32 V=((Variant%Variants(Clip))+Variants(Clip))%Variants(Clip);
 const uint32 Seed=ClipSeed(C,V);FRng R(Seed);
 Out.Reset();
 switch(EClip(C))
 {
 case EClip::GreyBreath: GreyBreath(R,Out); break;
 case EClip::GreyChitter: GreyChitter(R,Out); break;
 case EClip::TallHum: TallHum(R,Out); break;
 case EClip::TallInhale: TallInhale(R,Out); break;
 case EClip::PaleRasp: PaleRasp(R,Out); break;
 case EClip::ContactVoice: ContactVoice(R,Out); break;
 case EClip::RadioBleed: RadioBleed(Seed,R,Out); break;
 default: break;
 }
}

namespace S47AlienVoiceLocal
{
 int32 KeyOf(S47AlienVoice::EClip Clip,int32 Variant)
 {
  const int32 N=S47AlienVoice::Variants(Clip);
  return FMath::Clamp(int32(Clip),0,NumClips-1)*16+((Variant%N)+N)%N;
 }
 TSharedPtr<FS47AudioBuffer> Make(int32 Key)
 {
  TArray<float> Pcm;S47AlienVoice::Render(S47AlienVoice::EClip(Key/16),Key%16,Pcm);
  auto B=MakeShared<FS47AudioBuffer>(1,FMath::Max(1,Pcm.Num()),Rate);
  FMemory::Memcpy(B->GetChannelData(0),Pcm.GetData(),sizeof(float)*Pcm.Num());
  return B;
 }
 TSharedPtr<FS47AudioBuffer> Keep(int32 Key,const TSharedPtr<FS47AudioBuffer>& B)
 {
  FScopeLock Lock(&MadeLock());
  if(const TSharedPtr<FS47AudioBuffer>* Have=Made().Find(Key))return *Have; // the other thread was first
  Made().Add(Key,B);return B;
 }
}

TSharedPtr<FS47AudioBuffer> S47AlienVoice::Clip(EClip Clip,int32 Variant)
{
 using namespace S47AlienVoiceLocal;
 const int32 Key=KeyOf(Clip,Variant);
 {FScopeLock Lock(&MadeLock());if(const TSharedPtr<FS47AudioBuffer>* Have=Made().Find(Key))return *Have;}
 return Keep(Key,Make(Key));
}

bool S47AlienVoice::Ready(EClip Clip,int32 Variant)
{
 using namespace S47AlienVoiceLocal;
 FScopeLock Lock(&MadeLock());return Made().Contains(KeyOf(Clip,Variant));
}

void S47AlienVoice::Prewarm()
{
 using namespace S47AlienVoiceLocal;
 if(bPrewarming.Exchange(true))return; // once a session
 AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[]
 {
  for(int32 C=0;C<NumClips;++C)for(int32 V=0;V<Variants(EClip(C));++V)
  {
   const int32 Key=KeyOf(EClip(C),V);
   {FScopeLock Lock(&MadeLock());if(Made().Contains(Key))continue;}
   Keep(Key,Make(Key));
  }
 });
}

ES47AlienVoice S47AlienVoice::VoiceOf(ES47Appearance Who)
{
 switch(Who)
 {
 case ES47Appearance::Glimpse: case ES47Appearance::DoorVisit: case ES47Appearance::DoorLoop: case ES47Appearance::GreyErrand:
 case ES47Appearance::FarmRoswell: case ES47Appearance::IndoorPeek: return ES47AlienVoice::Grey;
 case ES47Appearance::FarmTall: case ES47Appearance::ScreenTall: case ES47Appearance::Taken: return ES47AlienVoice::Tall;
 case ES47Appearance::FarmPale: case ES47Appearance::Hunter: return ES47AlienVoice::Pale;
 default: return ES47AlienVoice::Num;
 }
}

bool S47AlienVoice::IsMoment(ES47Appearance Who){return Who==ES47Appearance::Contact||Who==ES47Appearance::WalkieAnswer;}

const TCHAR* S47AlienVoice::Name(ES47Appearance Who)
{
 static const TCHAR* const N[int32(ES47Appearance::Num)]={TEXT("glimpse"),TEXT("door visit"),TEXT("door loop"),TEXT("grey errand"),
  TEXT("farm roswell"),TEXT("farm pale (crab)"),TEXT("farm tall"),TEXT("screen tall"),TEXT("hunter"),TEXT("indoor peek"),
  TEXT("taken"),TEXT("contact (CE-3/CE-4)"),TEXT("walkie answer (CE-5)")};
 return int32(Who)<int32(ES47Appearance::Num)?N[int32(Who)]:TEXT("?");
}

double S47AlienVoice::Reach(ES47AlienVoice V){return V==ES47AlienVoice::Tall?45.:V==ES47AlienVoice::Pale?22.:16.;}
double S47AlienVoice::Near(ES47AlienVoice V){return V==ES47AlienVoice::Tall?8.:3.;}
double S47AlienVoice::Heard(ES47AlienVoice V,double D)
{
 if(!FMath::IsFinite(D)||int32(V)>=int32(ES47AlienVoice::Num))return 0;
 return S47AlienVoiceLocal::Smooth((Reach(V)-D)/(Reach(V)-Near(V)));
}

bool S47AlienVoice::Moment(US47Audio* A,ES47Appearance Who,TOptional<FVector> At,double Strength)
{
 if(!IsMoment(Who)||!A||!A->bReady||!A->Ctx||!A->SfxBus||A->Ctx->State()!=TEXT("running")||!FMath::IsFinite(Strength)||Strength<=0)return false;
 if(At&&At->ContainsNaN())At.Reset();
 const bool bVoice=Who==ES47Appearance::Contact;
 int32& Count=S47AlienVoiceLocal::MomentCount[int32(Who)];
 const TSharedPtr<FS47AudioBuffer> B=Clip(bVoice?EClip::ContactVoice:EClip::RadioBleed,Count);
 FS47AudioContext::FBatch Batch(*A->Ctx);
 auto Src=A->Ctx->CreateBufferSource();Src->Buffer=B;
 // the voice a little slower each time, never the same twice in a row
 Src->PlaybackRate.SetValue(bVoice?FMath::FRandRange(.86f,1.f):1.f);
 auto G=A->Ctx->CreateGain();
 // the bleed is the set's: under the radio slider
 G->Gain.SetValue(FMath::Clamp(Strength,0.,1.)*(bVoice?(At?.8:.45):.5*FMath::Clamp(double(A->RadioLevel),0.,1.)));
 Src->Connect(G);
 if(At&&bVoice)G->Connect(S47AlienVoiceLocal::Pan(A,*At,3.,.6,40.));
 else G->Connect(A->SfxBus);
 Src->Start(A->Ctx->CurrentTime());
 ++Count;
 UE_LOG(LogTemp,Display,TEXT("S47: alien voice moment %s (%s, gain %.2f)"),Name(Who),ClipName(bVoice?EClip::ContactVoice:EClip::RadioBleed),G->Gain.Value());
 return true;
}

int32 S47AlienVoice::Moments(ES47Appearance Who){return int32(Who)<int32(ES47Appearance::Num)?S47AlienVoiceLocal::MomentCount[int32(Who)]:0;}

FS47AlienVoices::~FS47AlienVoices(){Reset();}

void FS47AlienVoices::Reset()
{
 if(Context.IsValid())
 {
  FS47AudioContext::FBatch Batch(*Context);const double Now=Context->CurrentTime();
  for(FBed& B:Beds)if(B.Src){B.Gain->Gain.CancelAndHoldAtTime(Now);B.Gain->Gain.SetTargetAtTime(0,Now,.08);B.Src->Stop(Now+.5);}
 }
 for(FBed& B:Beds)B=FBed();
 Context.Reset();Owner.Reset();NearestNow=0;
}

void FS47AlienVoices::Shot(US47Audio* A,S47AlienVoice::EClip Clip,const FVector& At,double Gain,double Rolloff,double When,double Rate,double Dur)
{
 FS47AudioContext::FBatch Batch(*A->Ctx);
 auto Src=A->Ctx->CreateBufferSource();Src->Buffer=S47AlienVoice::Clip(Clip,int32(++Turn));
 Src->PlaybackRate.SetValue(Rate>0?Rate:FMath::FRandRange(.92f,1.06f));
 auto G=A->Ctx->CreateGain();G->Gain.SetValue(Gain);
 const double Start=A->Ctx->CurrentTime()+FMath::Max(0.,When);
 Src->Connect(G);G->Connect(S47AlienVoiceLocal::Pan(A,At,1.5,Rolloff));Src->Start(Start);
 if(Dur>0)
 {
  // cut short, with a quick fade so the cut does not click
  G->Gain.SetValueAtTime(Gain,Start+FMath::Max(0.,Dur-.025));G->Gain.LinearRampToValueAtTime(0.,Start+Dur);Src->Stop(Start+Dur+.01);
 }
 ++NShots;
}
bool FS47AlienVoices::MarkShots(US47Audio* A,S47AlienVoice::EClip Clip,S47HiveMark::EVoice V,const FVector& At,double Gain,double Rolloff,double Period,double Piece)
{
 double T[4];float Cents[4],Len[4];int32 N=0;
 S47HiveMark::VoiceBeats(Mark.Stage,V,Period,T,Cents,Len,N);
 for(int32 I=0;I<N;++I)if(!S47AlienVoice::Ready(Clip,int32(Turn)+1+I))return false;
 for(int32 I=0;I<N;++I)Shot(A,Clip,At,Gain,Rolloff,T[I],S47HiveMark::RateOf(Cents[I]),Piece*double(Len[I]));
 bMarkPlayed=true;
 return true;
}

void FS47AlienVoices::Step(US47Audio* A,const FVector& Eye,const TArray<FBody>& Bodies,double Dt,bool bHeld)
{
 using namespace S47AlienVoiceLocal;
 if(!A||!A->bReady||!A->Ctx||!A->SfxBus||A->Ctx->State()!=TEXT("running")){NearestNow=0;return;}
 if(Context!=A->Ctx||Owner.Get()!=A){Reset();Context=A->Ctx;Owner=A;S47AlienVoice::Prewarm();}
 const double Now=Context->CurrentTime();
 NearestNow=0;bMarkPlayed=false;
 const bool bMk=Mark.bShow&&S47HiveMark::WorldOn();
 for(int32 K=0;K<int32(ES47AlienVoice::Num);++K)
 {
  const ES47AlienVoice V=ES47AlienVoice(K);const FKind& Kind=KindOf(V);FBed& B=Beds[K];
  // the nearest of this kind, and how many of them are near (the greys chitter at any of them)
  const FBody* Best=nullptr;double BestD=1e9;TArray<const FBody*,TInlineAllocator<8>> InReach;
  for(const FBody& Y:Bodies)
  {
   if(Y.At.ContainsNaN()||S47AlienVoice::VoiceOf(Y.Who)!=V)continue;
   const double D=FVector::Distance(Eye,Y.At);
   if(D<S47AlienVoice::Reach(V))InReach.Add(&Y);
   if(D<BestD){BestD=D;Best=&Y;}
  }
  const double Heard=Best?S47AlienVoice::Heard(V,BestD):0.;
  NearestNow=FMath::Max(NearestNow,Heard);
  const double Want=bHeld?0.:Heard*Kind.Gain;
  FS47AudioContext::FBatch Batch(*Context);
  if(!B.Src&&Want>.002&&S47AlienVoice::Ready(Kind.Bed))
  {
   B.Src=Context->CreateBufferSource();B.Src->Buffer=S47AlienVoice::Clip(Kind.Bed,0);B.Src->bLoop=true;
   B.Gain=Context->CreateGain();B.Gain->Gain.SetValue(0);
   B.Pan=Pan(A,Best->At,Kind.Ref,Kind.Rolloff,80.);
   B.Src->Connect(B.Gain);B.Gain->Connect(B.Pan);
   B.Src->Start(Now,FMath::FRandRange(0.f,float(B.Src->Buffer->Duration()*.9)));
   B.NextShot=Now+FMath::FRandRange(2.5f,5.f);
   UE_LOG(LogTemp,Display,TEXT("S47: alien voice %s comes up (%s at %.0f m)"),S47AlienVoice::ClipName(Kind.Bed),S47AlienVoice::Name(Best->Who),BestD);
  }
  if(!B.Src)continue;
  if(Best)B.Pan->SetPosition(Best->At.X,Best->At.Y,Best->At.Z);
  // up slowly, so that it is there before it is plain (two seconds and more); down a little quicker; at once under a menu
  B.Gain->Gain.CancelAndHoldAtTime(Now);
  // (gone with the body when the body is gone: within about a second)
  B.Gain->Gain.SetTargetAtTime(Want,Now,bHeld?.06:Want>B.Level?1.:Best?.7:.3);
  B.Src->PlaybackRate.SetValue(Best&&Best->bHunting?Kind.HuntRate:1.);
  B.Level=Want;
  if(Want<=.002)
  {
   // quiet: freed once it has faded (every kind, whatever its one-shots' timing)
   if(B.GoneSince<0)B.GoneSince=Now;
   else if(Now-B.GoneSince>=FreeAfter){B.Src->Stop(Now+.2);B=FBed();}
   continue;
  }
  B.GoneSince=-1;
  if(Now<B.NextShot||InReach.IsEmpty()||!S47AlienVoice::Ready(V==ES47AlienVoice::Grey?S47AlienVoice::EClip::GreyChitter:S47AlienVoice::EClip::TallInhale,int32(Turn+1)))continue;
  const bool bHunt=Best&&Best->bHunting;
  if(V==ES47AlienVoice::Grey)
  {
   // the chitter, at any of them near, now and then; quicker when one comes
   const FBody* Y=InReach[FMath::RandRange(0,InReach.Num()-1)];
   const double H=S47AlienVoice::Heard(V,FVector::Distance(Eye,Y->At));
   if(H>.05)
   {
    if(!(bMk&&MarkShots(A,S47AlienVoice::EClip::GreyChitter,S47HiveMark::EVoice::Clicks,Y->At,.8*H,1.,.2,.11))) // HIVE-MARK2: the clicks are the mark
     Shot(A,S47AlienVoice::EClip::GreyChitter,Y->At,.8*H,1.);
   }
   B.NextShot=Now+(bHunt?FMath::FRandRange(2.5f,5.f):FMath::FRandRange(6.f,14.f));
  }
  else if(V==ES47AlienVoice::Tall)
  {
   // the breath that is too long, only close
   if(BestD<10.)
   {
    const double TallGain=.9*S47AlienVoiceLocal::Smooth((10.-BestD)/7.);
    // HIVE-MARK2: the inhale in three equal pulls, and nothing where the fourth would be
    if(!(bMk&&MarkShots(A,S47AlienVoice::EClip::TallInhale,S47HiveMark::EVoice::Inhale,Best->At,TallGain,.8,.62,.4)))
     Shot(A,S47AlienVoice::EClip::TallInhale,Best->At,TallGain,.8);
   }
   B.NextShot=Now+(BestD<10.?FMath::FRandRange(12.f,22.f):FMath::FRandRange(2.f,4.f));
  }
  else if(bMk)
  {
   // HIVE-MARK2: the pale one's double pulse, two of the three, now and then over its rasp (waits for Prewarm's clips)
   const double H=S47AlienVoice::Heard(V,BestD);
   if(H>.05)(void)MarkShots(A,S47AlienVoice::EClip::PaleRasp,S47HiveMark::EVoice::Double,Best->At,.7*H,1.,.34,.22);
   B.NextShot=Now+(bHunt?FMath::FRandRange(4.f,7.f):FMath::FRandRange(7.f,13.f));
  }
  else B.NextShot=Now+(S47HiveMark::WorldOn()?3.:1e6); // the rasp is its whole voice (HIVE-MARK2: asked again now and then)
 }
 (void)Dt;
}

bool S47AlienVoice::SelfTest(TArray<FString>& Lines)
{
 using namespace S47AlienVoiceLocal;
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s alien voice: %s"),b?TEXT("OK"):TEXT("FAIL"),*What));bOk&=b;};
 // every clip: sounds, never clips, keeps its character (the same limits as alien_voice.py --check), and is the same each time
 struct FLim{double LowMin,LowMax,HighMin;};
 static const FLim Lim[NumClips]={{0,.05,.35},{0,.05,.45},{.75,1,0},{0,.35,0},{0,.1,0},{0,.3,.05},{0,.05,0}};
 for(int32 C=0;C<NumClips;++C)for(int32 V=0;V<Variants(EClip(C));++V)
 {
  TArray<float> X,Y;Render(EClip(C),V,X);Render(EClip(C),V,Y);
  double Sum=0,Peak=0,Lo=0,Hl=0,El=0,Eh=0;const double A=1.-FMath::Exp(-TwoPi*80./Rate),Bh=1.-FMath::Exp(-TwoPi*1500./Rate);
  for(const float S:X){Sum+=double(S)*S;Peak=FMath::Max(Peak,double(FMath::Abs(S)));Lo+=A*(S-Lo);Hl+=Bh*(S-Hl);El+=Lo*Lo;Eh+=FMath::Square(S-Hl);}
  const double Rms=X.Num()?FMath::Sqrt(Sum/X.Num()):0,Low=El/FMath::Max(1e-12,Sum),High=Eh/FMath::Max(1e-12,Sum);
  const FLim& L=Lim[C];
  Check(X.Num()>0&&X==Y&&Rms>.01&&Peak<=.75&&Low>=L.LowMin&&Low<=L.LowMax&&High>=L.HighMin,
   FString::Printf(TEXT("%s %d: %.1f s, rms %.3f, peak %.2f, %.0f%% under 80 Hz, %.0f%% over 1.5 kHz"),ClipName(EClip(C)),V,X.Num()/Rate,Rms,Peak,Low*100,High*100));
 }
 // the beds loop without a seam: the last sample runs into the first
 for(const EClip C:{EClip::GreyBreath,EClip::TallHum,EClip::PaleRasp})
 {
  TArray<float> X;Render(C,0,X);
  Check(X.Num()>2&&FMath::Abs(X.Last()-X[0])<.03,FString::Printf(TEXT("%s loops (seam %.3f)"),ClipName(C),X.Num()>2?FMath::Abs(X.Last()-X[0]):1.f));
 }
 // every appearance has the voice it is meant to have (Num: a moment), against this table and not against itself; a new
 // appearance needs a row here
 {
  constexpr ES47AlienVoice G=ES47AlienVoice::Grey,T=ES47AlienVoice::Tall,P=ES47AlienVoice::Pale,Mo=ES47AlienVoice::Num;
  struct FRow{ES47Appearance Who;ES47AlienVoice Voice;};
  static const FRow Want[]={{ES47Appearance::Glimpse,G},{ES47Appearance::DoorVisit,G},{ES47Appearance::DoorLoop,G},{ES47Appearance::GreyErrand,G},
   {ES47Appearance::FarmRoswell,G},{ES47Appearance::FarmPale,P},{ES47Appearance::FarmTall,T},{ES47Appearance::ScreenTall,T},{ES47Appearance::Hunter,P},
   {ES47Appearance::IndoorPeek,G},{ES47Appearance::Taken,T},{ES47Appearance::Contact,Mo},{ES47Appearance::WalkieAnswer,Mo}};
  Check(int32(UE_ARRAY_COUNT(Want))==int32(ES47Appearance::Num),FString::Printf(TEXT("the table has a row for every appearance (%d rows, %d appearances)"),int32(UE_ARRAY_COUNT(Want)),int32(ES47Appearance::Num)));
  bool bSeen[int32(ES47Appearance::Num)]={};
  for(const FRow& R:Want)
  {
   const bool bMoment=R.Voice==Mo;bSeen[int32(R.Who)]=true;
   Check(VoiceOf(R.Who)==R.Voice&&IsMoment(R.Who)==bMoment,FString::Printf(TEXT("%s has %s"),Name(R.Who),bMoment?TEXT("a moment (the almost-voice)"):R.Voice==T?TEXT("the Tall One's hum"):R.Voice==P?TEXT("the rasp"):TEXT("the greys' breath")));
  }
  for(int32 W=0;W<int32(ES47Appearance::Num);++W)Check(bSeen[W],FString::Printf(TEXT("%s is in the table"),Name(ES47Appearance(W))));
 }
 Check(Heard(ES47AlienVoice::Grey,2.)==1.&&Heard(ES47AlienVoice::Grey,16.)==0.&&Heard(ES47AlienVoice::Tall,30.)>.2&&Heard(ES47AlienVoice::Pale,12.)>.3,
  TEXT("reach: a grey is heard at 16 m (close), the Tall One from 45 m, the Pale One from 22 m"));
 // made here and now, so that the offline run below does not wait for the worker
 for(int32 C=0;C<NumClips;++C)for(int32 V=0;V<Variants(EClip(C));++V)Clip(EClip(C),V);
 // played: offline, a grey at 4 m comes up over two seconds, the Tall One close starts its breath, and a menu takes them down
 {
  auto* A=NewObject<US47Audio>(GetTransientPackage());A->AddToRoot();
  A->Ctx=FS47AudioContext::Make(int32(Rate));A->bReady=true;
  A->Master=A->Ctx->CreateGain();A->Master->Connect(A->Ctx->Destination);A->SfxBus=A->Ctx->CreateGain();A->SfxBus->Connect(A->Master);
  FS47AlienVoices Vo;TArray<FS47AlienVoices::FBody> Bs;Bs.Add({FVector(4,1,0),ES47Appearance::Glimpse,false});Bs.Add({FVector(0,2,7),ES47Appearance::FarmTall,false});
  TArray<float> Pcm;double Early=0,Late=0;int32 NEarly=0,NLate=0;
  for(int32 F=0;F<240;++F)
  {
   Vo.Step(A,FVector::ZeroVector,Bs,1./60,false);
   TArray<float> Chunk;Chunk.SetNumZeroed(800*2);A->Ctx->Render(Chunk.GetData(),800,2);A->Ctx->Tick(800./Rate);
   for(const float S:Chunk){if(F<12){Early+=double(S)*S;++NEarly;}else if(F>=180){Late+=double(S)*S;++NLate;}}
  }
  const double RmsEarly=FMath::Sqrt(Early/FMath::Max(1,NEarly)),RmsLate=FMath::Sqrt(Late/FMath::Max(1,NLate));
  Check(Vo.BedLevel(ES47AlienVoice::Grey)>.5&&Vo.BedLevel(ES47AlienVoice::Tall)>.3&&RmsLate>.004&&RmsLate>RmsEarly*2.,
   FString::Printf(TEXT("a grey at 4 m and the Tall One at 7 m are heard and come up slowly (rms %.4f in the first 0.2 s, %.4f after 3 s)"),RmsEarly,RmsLate));
  for(int32 F=0;F<60;++F){Vo.Step(A,FVector::ZeroVector,Bs,1./60,true);TArray<float> Chunk;Chunk.SetNumZeroed(800*2);A->Ctx->Render(Chunk.GetData(),800,2);A->Ctx->Tick(800./Rate);}
  Check(Vo.BedLevel(ES47AlienVoice::Grey)==0.&&Vo.BedLevel(ES47AlienVoice::Tall)==0.,TEXT("under a menu they are taken down"));
  // every kind's bed is freed once its body is gone (the Pale One's has no one-shots to time it)
  {
   const auto Frame=[&](const TArray<FS47AlienVoices::FBody>& Bs2){Vo.Step(A,FVector::ZeroVector,Bs2,1./60,false);TArray<float> Chunk;Chunk.SetNumZeroed(800*2);A->Ctx->Render(Chunk.GetData(),800,2);A->Ctx->Tick(800./Rate);};
   TArray<FS47AlienVoices::FBody> Pale;Pale.Add({FVector(3,1,0),ES47Appearance::Hunter,false});
   for(int32 F=0;F<60;++F)Frame(Pale);
   const bool bOn=Vo.BedPlaying(ES47AlienVoice::Pale);
   for(int32 F=0;F<int32((FS47AlienVoices::FreeAfter+1.)*60);++F)Frame({});
   Check(bOn&&!Vo.BedPlaying(ES47AlienVoice::Pale)&&!Vo.BedPlaying(ES47AlienVoice::Grey)&&!Vo.BedPlaying(ES47AlienVoice::Tall),TEXT("the beds are freed when their bodies are gone, the Pale One's too"));
  }
  const int32 Before=Moments(ES47Appearance::Contact);
  Check(Moment(A,ES47Appearance::Contact,FVector(0,1.5,5))&&Moments(ES47Appearance::Contact)==Before+1&&!Moment(A,ES47Appearance::Glimpse),TEXT("a contact moment plays the almost-voice; a body is not a moment"));
  Vo.Reset();A->Ctx->Close();A->RemoveFromRoot();
 }
 return bOk;
}
