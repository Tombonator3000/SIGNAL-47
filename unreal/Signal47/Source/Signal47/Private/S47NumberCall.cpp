// NUMBER-CALL-20261117 (Tom, 17 November: «Dette bør først være lyd, f.eks. med ringing etc., så teksten»): the number on the back
// of the contract, heard on the handset before it is a paper (S47SaroKnows.h, by EBeat). The plan is pure and tested; PlayPlan puts
// it on the audio clock through one handset line; StepCall follows that clock (the pause menu holds it), shows each beat's caption on
// the line's panel, counts the answer at its Commit beat and gives the paper at the end or at a hang-up.
#include "S47SaroKnows.h"
#include "S47Audio.h"
#include "S47Docs.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Script.h"
#include "S47SoundExport.h"
#include "S47UI.h"
#include "S47WebAudio.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47NumberCall, Log, All);

struct FS47SaroKnows::FCallRun
{
 FCallPlan Plan;
 ECall Answer=ECall::Tone;
 int32 Check=0,Day=1,Beat=-1;
 double Started=0,Elapsed=0,GoneAt=0;
 int32 Commits=0;
 // bPanel: the line's panel is up; bGone: it closed by itself this frame (StepCall tells a hang-up from another panel over it);
 // bHeld: another panel (the pause menu, a paper) is over the call: its sound stopped, to start again at the beat it was in
 bool bAudio=false,bCounted=false,bPanel=false,bGone=false,bHeld=false;
 TArray<TSharedPtr<FS47ScheduledSourceNode>> Sources;
 TArray<TSharedPtr<FS47AudioNode>> Nodes;
 FString Caption;
};

namespace S47NumberCallLocal
{
 using EB=FS47SaroKnows::EBeat;
 const TCHAR* const Counts[]={TEXT("One"),TEXT("Two"),TEXT("Three"),TEXT("Four"),TEXT("Five"),TEXT("Six"),TEXT("Seven"),TEXT("Eight"),TEXT("Nine"),TEXT("Ten"),TEXT("Eleven"),TEXT("Twelve")};
 FString CountWord(int32 N){return N>=1&&N<=12?FString(Counts[N-1]):FString::FromInt(N);}
 const TCHAR* const NotThrough=TEXT("You put the handset down before the number is through.");
 const TCHAR* const NoAnswerYet=TEXT("You put the handset down before anyone answers.");
 const TCHAR* const PutDown=TEXT("You put the handset down.");
 const TCHAR* const SaySaro=TEXT("You say it is the night desk at SARO.");
 bool EndsBed(EB K){return K==EB::Click||K==EB::Cut||K==EB::DialTone;}
 // what is still to sound on a call's line, stopped and cut off
 void Silence(TArray<TSharedPtr<FS47ScheduledSourceNode>>& Sources,TArray<TSharedPtr<FS47AudioNode>>& Nodes)
 {
  if(Sources.IsEmpty()&&Nodes.IsEmpty())return;
  const TSharedRef<FS47AudioContext> Ctx=Sources.Num()?Sources[0]->Ctx:Nodes[0]->Ctx;
  FS47AudioContext::FBatch Batch(*Ctx);
  for(const TSharedPtr<FS47ScheduledSourceNode>& Src:Sources){Src->OnEnded=nullptr;Src->Stop();Src->Disconnect();}
  for(const TSharedPtr<FS47AudioNode>& N:Nodes)N->Disconnect();
  Sources.Reset();Nodes.Reset();
 }
}

double FS47SaroKnows::DialSecs(const FString& Digits)
{
 const FString Keys=TEXT("123456789*0#");
 double When=.25;int32 K=INDEX_NONE;
 for(const TCHAR Ch:Digits)When+=Keys.FindChar(Ch,K)?.16:.2;
 return When;
}

FS47SaroKnows::FCallPlan FS47SaroKnows::CallPlan(ECall C,int32 Check)
{
 using namespace S47NumberCallLocal;
 FCallPlan P;
 const auto Add=[&P](EBeat Kind,double Dur,const FString& Caption,const FString& Heard=FString())->int32
 {FBeat B;B.Kind=Kind;B.At=P.Length;B.Dur=Dur;B.Caption=Caption;B.Heard=Heard;P.Length+=Dur;return P.Beats.Add(B);};
 Add(EBeat::Dial,DialToneLead+DialSecs(NumberDialled)+Connect,FString::Printf(TEXT("The dial tone, then the number: %s."),NumberDialled));
 // the rings: the ringback's own 3.2 s (US47Audio::Ringback); an answer comes in the quiet after the last one
 const auto Rings=[&](int32 N,bool bAnswered)
 {
  int32 First=-1;
  for(int32 I=0;I<N;++I){const int32 B=Add(EBeat::Ring,bAnswered&&I==N-1?RingOn+PickGap:RingPeriod,FString(TEXT("It rings. "))+CountWord(I+1)+TEXT("."));if(First<0)First=B;}
  P.Rings=N;return First;
 };
 switch(C)
 {
  case ECall::Tone: // by day: eleven rings, picked up, nobody; a click, the tone nobody has heard, the dial tone
   Rings(11,true);
   P.Commit=Add(EBeat::Pickup,.6,TEXT("It is picked up."),TEXT("Then it is picked up."));
   Add(EBeat::Silence,3.6,TEXT("Nobody is there. Not a breath."),TEXT("Nobody is there. Not a breath."));
   Add(EBeat::Click,.7,TEXT("A click."),TEXT("A click."));
   Add(EBeat::Strange,StrangeSecs,TEXT("A tone you have never heard on a line before."),TEXT("Then a tone you have never heard on a line before."));
   P.Whole=Add(EBeat::DialTone,DialToneSecs,TEXT("Then the dial tone."));
   break;
  case ECall::April: // the first night: a room, and a man who knows
   Rings(2,true);
   P.Commit=Add(EBeat::Pickup,.8,TEXT("Somebody picks up and says nothing."),TEXT("Somebody picks up and says nothing."));
   Add(EBeat::Room,3.,TEXT("A room: a fan, a chair that creaks."),TEXT("A room: a fan, a chair that creaks."));
   Add(EBeat::Words,2.6,SaySaro,SaySaro);
   Add(EBeat::Voice,5.,TEXT("A man, unhurried: \"We know who you are. You're not the one who called in April.\""),TEXT("A man, unhurried: \"We know who you are. You're not the one who called in April.\""));
   P.Whole=Add(EBeat::Click,.6,TEXT("A click."));
   Add(EBeat::DialTone,DialToneSecs,TEXT("The dial tone."));
   break;
  case ECall::Breath: // another night: breathing, a second extension, the line breaks
   Rings(1,true);
   P.Commit=Add(EBeat::Pickup,.6,TEXT("Somebody picks up."),TEXT("Somebody picks up."));
   Add(EBeat::Breath,5.,TEXT("Breathing, close to the mouthpiece, slow."),TEXT("Breathing, close to the mouthpiece, slow."));
   Add(EBeat::Extension,2.4,TEXT("A click on the line, like a second extension lifted somewhere."),TEXT("A click on the line, like a second extension lifted somewhere."));
   Add(EBeat::Words,2.,SaySaro,SaySaro);
   P.Whole=Add(EBeat::Cut,1.2,TEXT("The line breaks before you have finished."));
   Add(EBeat::DialTone,DialToneSecs,TEXT("The dial tone."));
   break;
  case ECall::Second: // after the check: a woman, waiting by it
   Rings(2,true);
   P.Commit=Add(EBeat::Pickup,.6,TEXT("Somebody picks up at once."),TEXT("Somebody picks up at once."));
   {
    const FString Said=FString(TEXT("A different voice, a woman's, level, as if she had been waiting by it: "))+(Check==2?TEXT("\"You can keep the check. We have the file.\""):TEXT("\"Thank you for the file.\""));
    Add(EBeat::Voice,5.,Said,Said);
   }
   P.Whole=Add(EBeat::Click,.6,TEXT("A click."));
   Add(EBeat::DialTone,DialToneSecs,TEXT("The dial tone."));
   break;
  case ECall::NoAnswer: // one answer a night: it rings on
   P.Commit=Rings(10,false);
   P.Whole=P.Commit+5;
   break;
  case ECall::Dead: // after the third: three rising tones and the intercept
  default:
   P.Commit=Add(EBeat::Sit,1.2,TEXT("Three rising tones."),TEXT("Three rising tones."));
   Add(EBeat::Recording,5.6,TEXT("A recording: \"The number you have dialed is not in service. Please check the number and dial again.\""),TEXT("Then a recording: \"The number you have dialed is not in service.\""));
   P.Whole=Add(EBeat::Click,.6,TEXT("A click."));
   Add(EBeat::DialTone,DialToneSecs,TEXT("The dial tone."));
   break;
 }
 return P;
}

int32 FS47SaroKnows::BeatAt(const FCallPlan& P,double T)
{
 int32 Out=-1;
 for(int32 I=0;I<P.Beats.Num()&&P.Beats[I].At<=T;++I)Out=I;
 return Out;
}

FString FS47SaroKnows::HeardWords(const FCallPlan& P,ECall C,int32 Check,double T)
{
 using namespace S47NumberCallLocal;
 if(HeardWhole(P,T))return CallWords(C,Check);
 const int32 Now=BeatAt(P,T);
 if(Now<=0)return NotThrough;
 int32 Rung=0,LastRing=0;
 for(int32 I=0;I<=Now;++I)if(P.Beats[I].Kind==EBeat::Ring){++Rung;LastRing=I;}
 FString Out=Rung<=0?FString():Rung==1?FString(TEXT("It rings once.")):FString::Printf(TEXT("It rings %s times."),*CountWord(Rung).ToLower());
 if(!Counted(P,T))return Out.IsEmpty()?FString(NotThrough):Out+TEXT(" ")+NoAnswerYet;
 for(int32 I=LastRing+1;I<=Now;++I)if(!P.Beats[I].Heard.IsEmpty())Out+=(Out.IsEmpty()?TEXT(""):TEXT(" "))+P.Beats[I].Heard;
 return Out+TEXT("\n\n")+PutDown;
}

TArray<FString> FS47SaroKnows::CallPlanText()
{
 TArray<FString> Out;
 for(const ECall C:{ECall::Tone,ECall::April,ECall::Breath,ECall::Second,ECall::NoAnswer,ECall::Dead})for(const int32 Ch:{1,2})
 {
  const FCallPlan P=CallPlan(C,Ch);
  for(const FBeat& B:P.Beats){Out.Add(B.Caption);if(!B.Heard.IsEmpty())Out.Add(B.Heard);}
  for(const FBeat& B:P.Beats)Out.Add(HeardWords(P,C,Ch,B.At+.01));
 }
 return Out;
}

// ---------- the sounds ----------
void FS47SaroKnows::PlayPlan(US47Audio* A,const FCallPlan& P,TArray<TSharedPtr<FS47ScheduledSourceNode>>& Sources,TArray<TSharedPtr<FS47AudioNode>>& Nodes,double From)
{
 using namespace S47NumberCallLocal;
 if(!A||!A->Ctx.IsValid()||!A->NoiseBuffer().IsValid())return;
 FS47AudioContext& Ctx=*A->Ctx;
 FS47AudioContext::FBatch Batch(Ctx);
 const FS47PhoneLine Line=A->PhoneLine();
 Nodes.Append(Line.Nodes);
 const TSharedPtr<FS47AudioNode> In=Line.Input;
 // From (a call taken up again after a panel over it): plan time From is now; what began before it is left out, a bed under it goes on
 From=FMath::IsFinite(From)?FMath::Max(0.,From):0.;
 const double Now=Ctx.CurrentTime()-From;
 // Abs: plan seconds on the context's clock; Rel: from now (Sfx, Dial, Ringback)
 const auto Abs=[Now](double T){return Now+T;};
 const auto Rel=[From](double T){return float(T-From);};
 const auto Rec=[&](const TCHAR* Name,double At,float Gain,float Rate=1.f)
 {if(At<From-1e-9)return;FS47Sound O;O.Gain=Gain;O.Rate=Rate;O.When=Rel(At);O.DestNode=In;const FS47Play Pl=A->Sfx(Name,O);if(Pl){Sources.Add(Pl.Src);Nodes.Add(Pl.Gain);}};
 const auto Tone=[&](double Freq,double T0,double T1,double Gain)
 {
  if(T0<From-1e-9)return;
  auto O=Ctx.CreateOscillator();O->Frequency.SetValue(Freq);
  auto G=Ctx.CreateGain();G->Gain.SetValueAtTime(0,Abs(T0));G->Gain.LinearRampToValueAtTime(Gain,Abs(T0)+.02);G->Gain.SetValueAtTime(Gain,Abs(T1)-.02);G->Gain.LinearRampToValueAtTime(0,Abs(T1));
  O->Connect(G);G->Connect(In);O->Start(Abs(T0));O->Stop(Abs(T1)+.02);Sources.Add(O);Nodes.Add(G);
 };
 // the end of a bed begun at beat I: the next click, break or dial tone (or the end)
 const auto BedEnd=[&P](int32 I){for(int32 J=I+1;J<P.Beats.Num();++J)if(EndsBed(P.Beats[J].Kind))return P.Beats[J].At;return P.Length;};
 const auto Noise=[&](bool bBrown,double T0,double T1,double Gain,const TCHAR* Type,double Freq,double Q)
 {
  T0=FMath::Max(T0,From);if(T1<=T0+.1)return;
  auto N=A->NoiseSrc(bBrown);auto F=Ctx.CreateBiquadFilter();F->SetType(Type);F->Frequency.SetValue(Freq);F->Q.SetValue(Q);
  auto G=Ctx.CreateGain();G->Gain.SetValueAtTime(0,Abs(T0));G->Gain.LinearRampToValueAtTime(Gain,Abs(T0)+.05);G->Gain.SetValueAtTime(Gain,Abs(T1)-.05);G->Gain.LinearRampToValueAtTime(0,Abs(T1));
  N->Connect(F);F->Connect(G);G->Connect(In);N->Start(Abs(T0),FMath::FRand()*2.);N->Stop(Abs(T1)+.05);Sources.Add(N);Nodes.Add(F);Nodes.Add(G);
 };
 // the far end's line hiss (as US47Audio::PhoneCall's, .025), from the pickup to the dial tone or the break
 int32 HissFrom=-1;double HissTo=P.Length;
 for(int32 I=0;I<P.Beats.Num();++I)
 {
  const FBeat& B=P.Beats[I];
  if(HissFrom<0&&(B.Kind==EBeat::Pickup||B.Kind==EBeat::Sit))HissFrom=I;
  if(HissFrom>=0&&HissTo>=P.Length&&(B.Kind==EBeat::Cut||B.Kind==EBeat::DialTone))HissTo=B.At;
 }
 if(HissFrom>=0)Noise(false,P.Beats[HissFrom].At,HissTo,.025,TEXT("lowpass"),3200,.7);
 for(int32 I=0;I<P.Beats.Num();++I)
 {
  const FBeat& B=P.Beats[I];
  const double End=B.At+B.Dur;
  switch(B.Kind)
  {
   case EBeat::Dial: // the handset lifted, the dial tone, the touch-tone digits (US47Audio::Dial, as N. Vega's call has them)
    Rec(TEXT("click"),B.At,.6f);
    Tone(350,B.At+.05,B.At+DialToneLead+.1,.04);Tone(440,B.At+.05,B.At+DialToneLead+.1,.04);
    if(B.At>=From-1e-9)A->Dial(NumberDialled,Rel(B.At+DialToneLead),In,&Sources);
    break;
   case EBeat::Ring: // the ringback, one ring a beat (US47Audio::Ringback: 440 and 480 Hz, 1.6 s on in 3.2)
    if(B.At>=From-1e-9)A->Ringback(1,Rel(B.At),In,&Sources);
    break;
   case EBeat::Pickup:Rec(TEXT("click"),B.At+.05,.55f);break;
   case EBeat::Click:Rec(TEXT("click"),B.At+.05,.5f);break;
   case EBeat::Cut:Rec(TEXT("click"),B.At,.35f,1.4f);break; // the line breaks: a dry tick and nothing under it
   case EBeat::Room: // a room at the far end: a fan (low brown noise) and a chair (the office phone's creak, S47OfficePhone.cpp)
   {
    const double To=BedEnd(I);
    Noise(true,P.Beats[I>0?I-1:0].At+.1,To,.32,TEXT("lowpass"),420,.7);
    Rec(TEXT("doorCreak0"),B.At+1.1,.16f,2.3f);
    break;
   }
   case EBeat::Breath: // slow breathing close to the mouthpiece: in through a narrow band, out lower and longer, a cycle of 4.1 s
   {
    const double To=BedEnd(I);
    for(double T=B.At+.2;T+1.<To;T+=4.1)
    {
     struct FPart{double From,Len,Freq,Q,Gain;};
     for(const FPart& Pt:{FPart{0,1.3,1100,1.4,.22},FPart{1.6,1.9,560,1.,.3}})
     {
      const double T0=T+Pt.From,T1=FMath::Min(T0+Pt.Len,To);if(T1<=T0+.1||T0<From-1e-9)continue;
      auto N=A->NoiseSrc(false);auto F=Ctx.CreateBiquadFilter();F->SetType(TEXT("bandpass"));F->Frequency.SetValue(Pt.Freq);F->Q.SetValue(Pt.Q);
      auto G=Ctx.CreateGain();G->Gain.SetValueAtTime(0,Abs(T0));G->Gain.LinearRampToValueAtTime(Pt.Gain,Abs(T0)+(T1-T0)*.4);G->Gain.LinearRampToValueAtTime(0,Abs(T1));
      N->Connect(F);F->Connect(G);G->Connect(In);N->Start(Abs(T0),FMath::FRand()*2.);N->Stop(Abs(T1)+.02);Sources.Add(N);Nodes.Add(F);Nodes.Add(G);
     }
    }
    break;
   }
   case EBeat::Extension: // a second extension lifted: a soft click, and the line's level dips as the load comes on
    Rec(TEXT("click"),B.At+.1,.28f,.8f);
    if(B.At+.12>=From)Line.Gain->Gain.SetValueAtTime(1,Abs(B.At+.12)).LinearRampToValueAtTime(.78,Abs(B.At+.2));else Line.Gain->Gain.SetValue(.78);
    break;
   case EBeat::Strange: // the tone nobody has heard on a line: two pure tones .8 Hz apart (a slow beat), then both fall a minor third and fade
   {
    if(B.At<From-1e-9)break;
    for(const double F0:{1020.,1020.8})
    {
     auto O=Ctx.CreateOscillator();O->Frequency.SetValueAtTime(F0,Abs(B.At));O->Frequency.SetValueAtTime(F0,Abs(B.At+2.));O->Frequency.ExponentialRampToValueAtTime(F0*.84,Abs(End));
     auto G=Ctx.CreateGain();G->Gain.SetValueAtTime(0,Abs(B.At));G->Gain.LinearRampToValueAtTime(.03,Abs(B.At+.35));G->Gain.SetValueAtTime(.03,Abs(B.At+2.));G->Gain.LinearRampToValueAtTime(0,Abs(End));
     O->Connect(G);G->Connect(In);O->Start(Abs(B.At));O->Stop(Abs(End)+.02);Sources.Add(O);Nodes.Add(G);
    }
    break;
   }
   case EBeat::Sit: // the intercept's three rising tones (913.8, 1370.6, 1776.7 Hz), then the recording
    Tone(913.8,B.At+.1,B.At+.374,.05);Tone(1370.6,B.At+.374,B.At+.648,.05);Tone(1776.7,B.At+.648,B.At+1.028,.05);
    break;
   case EBeat::Recording:Noise(true,B.At,End,.12,TEXT("lowpass"),900,.7);break; // the announcement machine's tape under the words (they are a caption)
   case EBeat::DialTone:Tone(350,B.At,End,.04);Tone(440,B.At,End,.04);break; // North American dial tone, 350 and 440 Hz
   default:break; // Silence, Words, Voice: the hiss alone (the voices are captions: nobody's voice is recorded for this line)
  }
 }
}

// ---------- the call ----------
void FS47SaroKnows::StartRun(ECall C,int32 Day)
{
 DropCall();
 const TSharedPtr<FCallRun> R=MakeShared<FCallRun>();
 R->Plan=CallPlan(C,S.Check);R->Answer=C;R->Check=S.Check;R->Day=Day;R->Beat=0;R->Caption=R->Plan.Beats[0].Caption;
 CallRun=R;
 PlayRun(0);
 UE_LOG(LogS47NumberCall,Display,TEXT("S47: number call: answer %d, %d beats, %.1f s, %d rings, counts from %.1f s%s"),int32(C),R->Plan.Beats.Num(),R->Plan.Length,R->Plan.Rings,
  R->Plan.Beats.IsValidIndex(R->Plan.Commit)?R->Plan.Beats[R->Plan.Commit].At:0.,R->bAudio?TEXT(""):TEXT(" (no sound: captions only)"));
}
void FS47SaroKnows::BeginCall(ECall C,int32 Day)
{
 if(!M||!M->UI)return;
 StartRun(C,Day);
 OpenCallPanel();
}
void FS47SaroKnows::PlayRun(double From)
{
 const TSharedPtr<FCallRun> R=CallRun;
 if(!R)return;
 R->Elapsed=From;R->bAudio=false;
 US47Audio* A=M?M->Audio.Get():nullptr;
 if(!A||!A->Ctx.IsValid()||A->Ctx->State()==TEXT("closed"))return;
 A->StopPhoneCalls();
 R->Started=A->Ctx->CurrentTime()-From;
 PlayPlan(A,R->Plan,R->Sources,R->Nodes,From);
 R->bAudio=R->Sources.Num()>0;
}
double FS47SaroKnows::CallElapsed() const
{
 const TSharedPtr<FCallRun> R=CallRun;
 if(!R)return 0;
 if(!R->bHeld&&R->bAudio&&M&&M->Audio&&M->Audio->Ctx.IsValid())return FMath::Max(R->Elapsed,M->Audio->Ctx->CurrentTime()-R->Started); // the pause menu holds the context's clock
 return R->Elapsed;
}

void FS47SaroKnows::OpenCallPanel()
{
 if(!M||!M->UI||!CallRun)return;
 const TWeakPtr<FCallRun> Weak=CallRun;
 TArray<S47Kit::FW> Rows;
 Rows.Add(S47Kit::Text(FString::Printf(TEXT("%s, the number on the back of the contract. The handset at your ear."),NumberDialled)));
 Rows.Add(S47Kit::Text(TAttribute<FString>::CreateLambda([Weak]{const TSharedPtr<FCallRun> R=Weak.Pin();return R?R->Caption:FString();}),TAttribute<int32>(0)));
 Rows.Add(S47Kit::Small(TEXT("Put it down whenever you like.")));
 Rows.Add(S47Kit::Button(TEXT("Hang up"),[this,Weak]{const TSharedPtr<FCallRun> R=Weak.Pin();if(R&&R==CallRun){HangUp();if(M&&M->UI)M->UI->Close();}},true));
 CallRun->bPanel=true;
 // closed by itself (its own close, Escape) or put under another panel (the pause menu): StepCall tells which on the next frame
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("SARO OPERATIONS LINE"),S47Kit::Col(Rows),760),[this,Weak]
 {
  const TSharedPtr<FCallRun> R=Weak.Pin();
  if(!R||R!=CallRun||!R->bPanel)return;
  R->bPanel=false;R->bGone=true;R->GoneAt=CallElapsed();
 });
}

void FS47SaroKnows::StepCall(double Dt)
{
 if(CallPaper&&M&&M->UI&&!M->UI->Modal()){const FS47Doc D=*CallPaper;CallPaper.Reset();M->UI->Document(D);}
 const TSharedPtr<FCallRun> R=CallRun;
 if(!R)return;
 const bool bOther=M&&M->UI&&M->UI->Modal();
 if(R->bGone)
 {
  R->bGone=false;
  if(!bOther){R->Elapsed=R->GoneAt;EndCall(true);return;} // the panel closed and nothing in its place: put down
  // another panel over the call: its sound stops, and the call waits at the start of the beat it was in
  R->Elapsed=R->GoneAt;R->bHeld=true;
  S47NumberCallLocal::Silence(R->Sources,R->Nodes);
  UE_LOG(LogS47NumberCall,Display,TEXT("S47: number call: held under another panel at %.1f s"),R->Elapsed);
 }
 if(R->bHeld)
 {
  if(bOther)return;
  R->bHeld=false;
  const int32 Beat=FMath::Max(0,BeatAt(R->Plan,R->Elapsed));
  const double From=R->Plan.Beats.IsValidIndex(Beat)?R->Plan.Beats[Beat].At:0.;
  PlayRun(From);
  if(M&&M->UI)OpenCallPanel();
  UE_LOG(LogS47NumberCall,Display,TEXT("S47: number call: taken up again from %.1f s"),From);
 }
 if(R->bAudio&&M&&M->Audio&&M->Audio->Ctx.IsValid())R->Elapsed=CallElapsed();
 else if(!(M&&M->bPausedByMenu)&&FMath::IsFinite(Dt))R->Elapsed+=FMath::Clamp(Dt,0.,.1);
 const int32 Beat=BeatAt(R->Plan,R->Elapsed);
 if(Beat!=R->Beat&&R->Plan.Beats.IsValidIndex(Beat)){R->Beat=Beat;R->Caption=R->Plan.Beats[Beat].Caption;}
 if(!R->bCounted&&Counted(R->Plan,R->Elapsed)){R->bCounted=true;++R->Commits;CommitCall(R->Answer,R->Day,R->Check);}
 if(R->Elapsed>=R->Plan.Length)EndCall(false);
}

void FS47SaroKnows::HangUp()
{
 if(const TSharedPtr<FCallRun> R=CallRun){R->Elapsed=CallElapsed();EndCall(true);} // the moment it is put down, not the last frame's
}

void FS47SaroKnows::EndCall(bool bHungUp)
{
 const TSharedPtr<FCallRun> R=CallRun;
 if(!R)return;
 CallRun.Reset();
 S47NumberCallLocal::Silence(R->Sources,R->Nodes);
 const double T=bHungUp?R->Elapsed:R->Plan.Length;
 if(!R->bCounted&&Counted(R->Plan,T)){R->bCounted=true;++R->Commits;CommitCall(R->Answer,R->Day,R->Check);}
 LastCommits=R->Commits;
 // the handset back on its hook (not into a held context: it would sound when the pause menu goes)
 if(M&&M->Audio&&M->Audio->Ctx.IsValid()&&M->Audio->Ctx->State()==TEXT("running")){FS47Sound O;O.Gain=.5f;M->Audio->Sfx(TEXT("click"),O);}
 const TSharedPtr<FS47Doc> D=MakeShared<FS47Doc>();
 D->Id=TEXT("saro-call");D->Title=TEXT("The number on the back of the contract");D->Kind=TEXT("hand");D->Page=HeardWords(R->Plan,R->Answer,R->Check,T);D->Transcript=D->Page;
 UE_LOG(LogS47NumberCall,Display,TEXT("S47: number call: %s at %.1f of %.1f s, %s"),bHungUp?TEXT("hung up"):TEXT("over"),T,R->Plan.Length,R->bCounted?(HeardWhole(R->Plan,T)?TEXT("counted, heard whole"):TEXT("counted, heard in part")):TEXT("not counted"));
 // at the end the paper takes the panel's place; after a hang-up the panel is closing, so it waits for it to be gone (StepCall)
 if(!bHungUp&&R->bPanel&&M&&M->UI)M->UI->Document(*D);
 else CallPaper=D;
}

void FS47SaroKnows::DropCall()
{
 CallPaper.Reset();
 const TSharedPtr<FCallRun> R=CallRun;
 if(!R)return;
 CallRun.Reset();
 S47NumberCallLocal::Silence(R->Sources,R->Nodes);
 if(R->bPanel&&M&&M->UI){R->bPanel=false;M->UI->Close(true);} // the line's panel goes with it
 UE_LOG(LogS47NumberCall,Display,TEXT("S47: number call: dropped at %.1f s (the night ended under it)"),R->Elapsed);
}

// ---------- the self-test ----------
bool FS47SaroKnows::CallPlanSelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("saro-knows: NUMBER-CALL-20261117 ")+What);};
 const auto Near=[](double A,double B){return FMath::Abs(A-B)<1e-6;};
 // the beats follow each other with no gap and no overlap, every one with a caption; it counts before it is whole
 bool bOrder=true;FString Bad;
 struct FWant{ECall C;int32 Rings;EBeat Commit;};
 for(const FWant& W:{FWant{ECall::Tone,11,EBeat::Pickup},FWant{ECall::April,2,EBeat::Pickup},FWant{ECall::Breath,1,EBeat::Pickup},FWant{ECall::Second,2,EBeat::Pickup},FWant{ECall::NoAnswer,10,EBeat::Ring},FWant{ECall::Dead,0,EBeat::Sit}})
 {
  const FCallPlan P=CallPlan(W.C,1);double End=0;int32 Rung=0;
  bool bOk=P.Beats.Num()>1&&P.Beats[0].Kind==EBeat::Dial&&P.Rings==W.Rings&&P.Beats.IsValidIndex(P.Commit)&&P.Beats[P.Commit].Kind==W.Commit&&P.Commit<P.Whole&&P.Beats.IsValidIndex(P.Whole);
  for(const FBeat& B:P.Beats){bOk&=Near(B.At,End)&&B.Dur>0&&!B.Caption.IsEmpty();End=B.At+B.Dur;Rung+=B.Kind==EBeat::Ring?1:0;}
  bOk&=Near(End,P.Length)&&Rung==W.Rings&&BeatAt(P,-1)==-1&&BeatAt(P,0)==0&&BeatAt(P,P.Length+5)==P.Beats.Num()-1&&HeardWords(P,W.C,1,P.Length)==CallWords(W.C,1);
  if(!bOk){bOrder=false;Bad=FString::Printf(TEXT(" (answer %d)"),int32(W.C));}
 }
 Check(bOrder,TEXT("every answer is a row of beats in order, dial first, its rings, counted before it is whole, the paper at the end the answer's own")+Bad);
 // the day's call: 3.85 s of dial tone and digits, eleven rings, the pickup at 38 s, the strange tone at 42.9 s, 49.1 s in all
 const FCallPlan Day=CallPlan(ECall::Tone,0);
 const double Dialled=DialSecs(NumberDialled);
 int32 Strange=-1;for(int32 I=0;I<Day.Beats.Num();++I)if(Day.Beats[I].Kind==EBeat::Strange)Strange=I;
 Check(Near(DialSecs(TEXT("555-0147")),1.57)&&Near(Dialled,2.25)&&Near(Day.Beats[Day.Commit].At,DialToneLead+Dialled+Connect+10*RingPeriod+RingOn+PickGap)&&Near(Day.Beats[Day.Commit].At,38.)
  &&Strange>Day.Commit&&Near(Day.Beats[Strange].At,42.9)&&Near(Day.Beats[Strange].Dur,StrangeSecs)&&Near(Day.Length,49.1)&&Day.Beats[Day.Whole].Kind==EBeat::DialTone&&Day.Whole==Strange+1,
  FString::Printf(TEXT("the day's call: dialled in %.2f s, eleven rings, picked up at %.1f s, the tone at %.1f s, %.1f s in all"),Dialled,Day.Beats[Day.Commit].At,Strange>=0?Day.Beats[Strange].At:-1.,Day.Length));
 // a hang-up: while dialling, nothing; while it rings, the rings counted and nothing counts; after the pickup, what was heard; after the tone, the whole
 const FString Dialling=HeardWords(Day,ECall::Tone,0,1.),Ringing=HeardWords(Day,ECall::Tone,0,Day.Beats[4].At+.5),Quiet=HeardWords(Day,ECall::Tone,0,39.),InTone=HeardWords(Day,ECall::Tone,0,43.5),After=HeardWords(Day,ECall::Tone,0,46.5);
 Check(Dialling.Contains(TEXT("before the number is through"))&&!Counted(Day,1.)&&Ringing.StartsWith(TEXT("It rings four times."))&&Ringing.Contains(TEXT("before anyone answers"))&&!Counted(Day,Day.Beats[4].At+.5)
  &&Quiet.StartsWith(TEXT("It rings eleven times. Then it is picked up. Nobody is there. Not a breath."))&&!Quiet.Contains(TEXT("tone you have never"))&&Quiet.EndsWith(TEXT("You put the handset down."))&&Counted(Day,39.)
  &&InTone.Contains(TEXT("tone you have never heard"))&&!HeardWhole(Day,43.5)&&!HeardWhole(Day,46.)&&HeardWhole(Day,46.5)&&After==CallText(false,false)&&HeardWords(Day,ECall::Tone,0,Day.Beats[1].At)==TEXT("It rings once. You put the handset down before anyone answers."),
  TEXT("a hang-up: dialling, nothing counted; ringing, the rings and nothing counted; after the pickup, only what was heard; past the tone, the whole paper"));
 // the other answers cut short; and the check's two words for the woman
 const FCallPlan Ap=CallPlan(ECall::April,0),Br=CallPlan(ECall::Breath,0),Dd=CallPlan(ECall::Dead,0),Na=CallPlan(ECall::NoAnswer,0);
 Check(HeardWords(Ap,ECall::April,0,Ap.Beats[Ap.Commit+2].At+.1).Contains(TEXT("night desk at SARO"))&&!HeardWords(Ap,ECall::April,0,Ap.Beats[Ap.Commit+2].At+.1).Contains(TEXT("called in April"))
  &&HeardWords(Br,ECall::Breath,0,Br.Beats[Br.Commit+1].At+.1).Contains(TEXT("Breathing"))&&HeardWords(Dd,ECall::Dead,0,Dd.Beats[Dd.Commit].At+.1).StartsWith(TEXT("Three rising tones."))
  &&HeardWords(Na,ECall::NoAnswer,0,Na.Beats[3].At+.1).StartsWith(TEXT("It rings three times."))&&Counted(Na,Na.Beats[1].At)&&HeardWords(Na,ECall::NoAnswer,0,Na.Beats[7].At)==CallWords(ECall::NoAnswer,0)
  &&CallPlan(ECall::Second,2).Beats[CallPlan(ECall::Second,2).Commit+1].Caption.Contains(TEXT("keep the check"))&&CallPlan(ECall::Second,1).Beats[CallPlan(ECall::Second,1).Commit+1].Caption.Contains(TEXT("Thank you for the file.")),
  TEXT("the night answers cut short say only what was heard; no answer counts from its first ring; the woman's words follow the check"));
 bool bLint=true;FString Why;
 for(const FString& T:CallPlanText())if(const FString L=S47Script::LintText(T);!L.IsEmpty()){bLint=false;Why=L;}
 Check(bLint,Why.IsEmpty()?FString(TEXT("the captions and the cut-short papers keep to Freeform's limits")):TEXT("a word over the line: ")+Why);
 bAll&=CallRunSelfTest(Lines);
 return bAll;
}

// The call itself, without the game: a hang-up while it rings counts nothing; after the pickup it counts once; whatever was made
// to sound is stopped (sources on a bare context, as PlayPlan's would be).
bool FS47SaroKnows::CallRunSelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("saro-knows: NUMBER-CALL-20261117 ")+What);};
 const TSharedRef<FS47AudioContext> Ctx=FS47AudioContext::Make();
 struct FOut{int32 Calls=0,Commits=0;bool bCalled=false,bStopped=true,bGone=false,bPaper=false;FString Page;};
 const auto Run=[&Ctx](double HangAt)
 {
  FOut O;
  FS47SaroKnows K(nullptr);K.bLive=true;
  K.StartRun(ECall::April,3);
  TArray<TSharedPtr<FS47ScheduledSourceNode>> Made;
  for(const double At:{0.,5.,60.})
  {
   auto Osc=Ctx->CreateOscillator();auto G=Ctx->CreateGain();Osc->Connect(G);G->Connect(Ctx->Destination);
   Osc->Start(Ctx->CurrentTime()+At);Osc->Stop(Ctx->CurrentTime()+At+30);K.CallRun->Sources.Add(Osc);K.CallRun->Nodes.Add(G);Made.Add(Osc);
  }
  for(int32 I=0;I<2000&&K.CallRun&&K.CallRun->Elapsed+.05<HangAt;++I)K.StepCall(.05);
  K.HangUp();K.HangUp(); // twice: the second finds nothing on the line
  for(int32 I=0;I<3;++I)K.StepCall(.05);
  float Buf[S47Quantum*2];Ctx->Render(Buf,S47Quantum,2);
  for(const TSharedPtr<FS47ScheduledSourceNode>& Src:Made)O.bStopped&=!Src->Started()||Src->Ended();
  O.Calls=K.S.Calls;O.Commits=K.LastCommits;O.bCalled=K.NumberCalled();O.bGone=!K.OnCall();O.bPaper=K.CallPaper.IsValid();O.Page=O.bPaper?K.CallPaper->Page:FString();
  return O;
 };
 const FCallPlan P=CallPlan(ECall::April,0);
 const double Pick=P.Beats[P.Commit].At;
 const FOut Early=Run(Pick-1.),Late=Run(Pick+.5),Whole=Run(P.Length+1.);
 Check(Early.Calls==0&&Early.Commits==0&&!Early.bCalled&&Early.bGone&&Early.bStopped&&Early.bPaper&&Early.Page.Contains(TEXT("before anyone answers")),
  TEXT("put down while it rings: nothing counted, the number not yet called, every sound stopped, a paper of the rings"));
 Check(Late.Calls==1&&Late.Commits==1&&Late.bCalled&&Late.bGone&&Late.bStopped&&Late.Page.Contains(TEXT("says nothing"))&&!Late.Page.Contains(TEXT("called in April")),
  TEXT("put down after the pickup: counted once (one call, the thread met), every sound stopped, the paper of what was heard"));
 Check(Whole.Calls==1&&Whole.Commits==1&&Whole.bGone&&Whole.bStopped,FString::Printf(TEXT("heard to the end (%.1f s): counted once, every sound stopped"),P.Length));
 return bAll;
}

// ---------- the export (-S47ExportSounds) ----------
void S47SoundExport::NumberCallClips(const US47Audio& Live,TArray<FClip>& Out)
{
 using EC=FS47SaroKnows::ECall;
 struct FOne{EC C;const TCHAR* File;const TCHAR* Where;};
 static const FOne Calls[]={
  {EC::Tone,TEXT("number_call_day"),TEXT("SARO operations phone, 505 835-2260 by day (FS47SaroKnows, NUMBER-CALL-20261117): dial tone, touch-tone digits, eleven rings, picked up, nobody, a click, the strange tone (1020 + 1020.8 Hz, falling at the end), the dial tone. All in the handset's band.")},
  {EC::April,TEXT("number_call_night_first"),TEXT("The number at night, the first answer: two rings, picked up, a room (fan, a chair creak); the man's words are a caption only; a click, the dial tone.")},
  {EC::Breath,TEXT("number_call_night_breathing"),TEXT("The number on a later night: one ring, breathing close to the mouthpiece, a second extension's click (the level dips), the line breaks, the dial tone.")},
  {EC::Second,TEXT("number_call_night_woman"),TEXT("The number after the check: two rings, picked up at once; the woman's words are a caption only; a click, the dial tone.")},
  {EC::NoAnswer,TEXT("number_call_no_answer"),TEXT("The number a second time the same night: it rings ten times and nobody picks up.")},
  {EC::Dead,TEXT("number_call_dead"),TEXT("The number after the third answer: the intercept's three rising tones, the announcement's tape (the words are a caption), a click, the dial tone.")}};
 for(const FOne& One:Calls)
 {
  FRun R(Live);
  const FS47SaroKnows::FCallPlan P=FS47SaroKnows::CallPlan(One.C,1);
  TArray<TSharedPtr<FS47ScheduledSourceNode>> Sources;TArray<TSharedPtr<FS47AudioNode>> Nodes;
  FS47SaroKnows::PlayPlan(R.Audio(),P,Sources,Nodes);
  if(Sources.IsEmpty())continue;
  R.Go(P.Length+.6);
  Out.Add({One.File,FString::Printf(TEXT("%s %.1f s; it counts from %.1f s."),One.Where,P.Length,P.Beats.IsValidIndex(P.Commit)?P.Beats[P.Commit].At:0.),MoveTemp(R.Pcm)});
 }
}
