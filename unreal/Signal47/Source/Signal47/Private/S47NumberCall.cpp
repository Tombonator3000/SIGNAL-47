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
 double Started=0,Elapsed=0;
 bool bAudio=false,bCounted=false;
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
 void Silence(US47Audio* A,TArray<TSharedPtr<FS47ScheduledSourceNode>>& Sources,TArray<TSharedPtr<FS47AudioNode>>& Nodes)
 {
  if(!A||!A->Ctx.IsValid())return;
  FS47AudioContext::FBatch Batch(*A->Ctx);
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
void FS47SaroKnows::PlayPlan(US47Audio* A,const FCallPlan& P,TArray<TSharedPtr<FS47ScheduledSourceNode>>& Sources,TArray<TSharedPtr<FS47AudioNode>>& Nodes)
{
 using namespace S47NumberCallLocal;
 if(!A||!A->Ctx.IsValid()||!A->NoiseBuffer().IsValid())return;
 FS47AudioContext& Ctx=*A->Ctx;
 FS47AudioContext::FBatch Batch(Ctx);
 const FS47PhoneLine Line=A->PhoneLine();
 Nodes.Append(Line.Nodes);
 const TSharedPtr<FS47AudioNode> In=Line.Input;
 const double Now=Ctx.CurrentTime();
 // Rel: plan seconds to seconds from now (Sfx, Dial, Ringback); Abs: to the context's clock
 const auto Abs=[Now](double T){return Now+T;};
 const auto Rec=[&](const TCHAR* Name,double At,float Gain,float Rate=1.f)
 {FS47Sound O;O.Gain=Gain;O.Rate=Rate;O.When=float(At);O.DestNode=In;const FS47Play Pl=A->Sfx(Name,O);if(Pl){Sources.Add(Pl.Src);Nodes.Add(Pl.Gain);}};
 const auto Tone=[&](double Freq,double From,double To,double Gain)
 {
  auto O=Ctx.CreateOscillator();O->Frequency.SetValue(Freq);
  auto G=Ctx.CreateGain();G->Gain.SetValueAtTime(0,Abs(From));G->Gain.LinearRampToValueAtTime(Gain,Abs(From)+.02);G->Gain.SetValueAtTime(Gain,Abs(To)-.02);G->Gain.LinearRampToValueAtTime(0,Abs(To));
  O->Connect(G);G->Connect(In);O->Start(Abs(From));O->Stop(Abs(To)+.02);Sources.Add(O);Nodes.Add(G);
 };
 // the end of a bed begun at beat I: the next click, break or dial tone (or the end)
 const auto BedEnd=[&P](int32 I){for(int32 J=I+1;J<P.Beats.Num();++J)if(EndsBed(P.Beats[J].Kind))return P.Beats[J].At;return P.Length;};
 const auto Noise=[&](bool bBrown,double From,double To,double Gain,const TCHAR* Type,double Freq,double Q)->TSharedPtr<FS47GainNode>
 {
  auto N=A->NoiseSrc(bBrown);auto F=Ctx.CreateBiquadFilter();F->SetType(Type);F->Frequency.SetValue(Freq);F->Q.SetValue(Q);
  auto G=Ctx.CreateGain();G->Gain.SetValueAtTime(0,Abs(From));G->Gain.LinearRampToValueAtTime(Gain,Abs(From)+.05);G->Gain.SetValueAtTime(Gain,Abs(To)-.05);G->Gain.LinearRampToValueAtTime(0,Abs(To));
  N->Connect(F);F->Connect(G);G->Connect(In);N->Start(Abs(From),FMath::FRand()*2.);N->Stop(Abs(To)+.05);Sources.Add(N);Nodes.Add(F);Nodes.Add(G);
  return G;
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
    A->Dial(NumberDialled,float(B.At+DialToneLead),In,&Sources);
    break;
   case EBeat::Ring: // the ringback, one ring a beat (US47Audio::Ringback: 440 and 480 Hz, 1.6 s on in 3.2)
    A->Ringback(1,float(B.At),In,&Sources);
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
      const double T0=T+Pt.From,T1=FMath::Min(T0+Pt.Len,To);if(T1<=T0+.1)continue;
      auto N=A->NoiseSrc(false);auto F=Ctx.CreateBiquadFilter();F->SetType(TEXT("bandpass"));F->Frequency.SetValue(Pt.Freq);F->Q.SetValue(Pt.Q);
      auto G=Ctx.CreateGain();G->Gain.SetValueAtTime(0,Abs(T0));G->Gain.LinearRampToValueAtTime(Pt.Gain,Abs(T0)+(T1-T0)*.4);G->Gain.LinearRampToValueAtTime(0,Abs(T1));
      N->Connect(F);F->Connect(G);G->Connect(In);N->Start(Abs(T0),FMath::FRand()*2.);N->Stop(Abs(T1)+.02);Sources.Add(N);Nodes.Add(F);Nodes.Add(G);
     }
    }
    break;
   }
   case EBeat::Extension: // a second extension lifted: a soft click, and the line's level dips as the load comes on
    Rec(TEXT("click"),B.At+.1,.28f,.8f);
    Line.Gain->Gain.SetValueAtTime(1,Abs(B.At+.12));Line.Gain->Gain.LinearRampToValueAtTime(.78,Abs(B.At+.2));
    break;
   case EBeat::Strange: // the tone nobody has heard on a line: two pure tones .8 Hz apart (a slow beat), then both fall a minor third and fade
   {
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
void FS47SaroKnows::BeginCall(ECall C,int32 Day)
{
 if(!M||!M->UI)return;
 DropCall();
 const TSharedPtr<FCallRun> R=MakeShared<FCallRun>();
 R->Plan=CallPlan(C,S.Check);R->Answer=C;R->Check=S.Check;R->Day=Day;R->Beat=0;R->Caption=R->Plan.Beats[0].Caption;
 CallRun=R;
 if(US47Audio* A=M->Audio;A&&A->Ctx.IsValid()&&A->Ctx->State()!=TEXT("closed"))
 {
  A->StopPhoneCalls();
  R->Started=A->Ctx->CurrentTime();
  PlayPlan(A,R->Plan,R->Sources,R->Nodes);
  R->bAudio=R->Sources.Num()>0;
 }
 UE_LOG(LogS47NumberCall,Display,TEXT("S47: number call: answer %d, %d beats, %.1f s, %d rings, counts from %.1f s%s"),int32(C),R->Plan.Beats.Num(),R->Plan.Length,R->Plan.Rings,
  R->Plan.Beats.IsValidIndex(R->Plan.Commit)?R->Plan.Beats[R->Plan.Commit].At:0.,R->bAudio?TEXT(""):TEXT(" (no sound: captions only)"));
 OpenCallPanel();
}

void FS47SaroKnows::OpenCallPanel()
{
 if(!M||!M->UI||!CallRun)return;
 const TWeakPtr<FCallRun> Weak=CallRun;
 TArray<S47Kit::FW> Rows;
 Rows.Add(S47Kit::Text(FString::Printf(TEXT("%s, the number on the back of the contract. The handset at your ear."),NumberDialled)));
 Rows.Add(S47Kit::Text(TAttribute<FString>::CreateLambda([Weak]{const TSharedPtr<FCallRun> R=Weak.Pin();return R?R->Caption:FString();}),TAttribute<int32>(0)));
 Rows.Add(S47Kit::Small(TEXT("Put it down whenever you like.")));
 // the panel's own close is a hang-up too; the paper waits until the panel is gone (StepCall)
 Rows.Add(S47Kit::Button(TEXT("Hang up"),[this,Weak]{if(Weak.IsValid()&&M&&M->UI)M->UI->Close();},true));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("SARO OPERATIONS LINE"),S47Kit::Col(Rows),760),[this,Weak]{if(Weak.IsValid())HangUp();});
}

void FS47SaroKnows::StepCall(double Dt)
{
 if(CallPaper&&M&&M->UI&&!M->UI->Modal()){const FS47Doc D=*CallPaper;CallPaper.Reset();M->UI->Document(D);}
 const TSharedPtr<FCallRun> R=CallRun;
 if(!R||!M)return;
 if(R->bAudio&&M->Audio&&M->Audio->Ctx.IsValid())R->Elapsed=M->Audio->Ctx->CurrentTime()-R->Started; // the pause menu holds the context's clock
 else if(!M->bPausedByMenu&&FMath::IsFinite(Dt))R->Elapsed+=FMath::Clamp(Dt,0.,.1);
 const int32 Beat=BeatAt(R->Plan,R->Elapsed);
 if(Beat!=R->Beat&&R->Plan.Beats.IsValidIndex(Beat)){R->Beat=Beat;R->Caption=R->Plan.Beats[Beat].Caption;}
 if(!R->bCounted&&Counted(R->Plan,R->Elapsed)){R->bCounted=true;CommitCall(R->Answer,R->Day,R->Check);}
 if(R->Elapsed>=R->Plan.Length)EndCall(false);
}

void FS47SaroKnows::HangUp()
{
 if(CallRun)EndCall(true);
}

void FS47SaroKnows::EndCall(bool bHungUp)
{
 const TSharedPtr<FCallRun> R=CallRun;
 if(!R)return;
 CallRun.Reset();
 S47NumberCallLocal::Silence(M?M->Audio.Get():nullptr,R->Sources,R->Nodes);
 const double T=bHungUp?R->Elapsed:R->Plan.Length;
 if(!R->bCounted&&Counted(R->Plan,T)){R->bCounted=true;CommitCall(R->Answer,R->Day,R->Check);}
 if(M&&M->Audio){FS47Sound O;O.Gain=.5f;M->Audio->Sfx(TEXT("click"),O);} // the handset back on its hook
 const TSharedPtr<FS47Doc> D=MakeShared<FS47Doc>();
 D->Id=TEXT("saro-call");D->Title=TEXT("The number on the back of the contract");D->Kind=TEXT("hand");D->Page=HeardWords(R->Plan,R->Answer,R->Check,T);D->Transcript=D->Page;
 UE_LOG(LogS47NumberCall,Display,TEXT("S47: number call: %s at %.1f of %.1f s, %s"),bHungUp?TEXT("hung up"):TEXT("over"),T,R->Plan.Length,R->bCounted?(HeardWhole(R->Plan,T)?TEXT("counted, heard whole"):TEXT("counted, heard in part")):TEXT("not counted"));
 // at the end the paper takes the panel's place; after a hang-up the panel is closing, so it waits for it to be gone (StepCall)
 if(!bHungUp&&M&&M->UI)M->UI->Document(*D);
 else CallPaper=D;
}

void FS47SaroKnows::DropCall()
{
 CallPaper.Reset();
 const TSharedPtr<FCallRun> R=CallRun;
 if(!R)return;
 CallRun.Reset();
 S47NumberCallLocal::Silence(M?M->Audio.Get():nullptr,R->Sources,R->Nodes);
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
