// ARRAY-WORK-20261120: F10's "Array work" group (S47ArrayWork.h): a dish sabotaged, each kind of fault, the worn branches as they read,
// the alarm, a burst against the sectors, the parts and an outage for the movement test. Nothing here is saved by itself.
#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47ArrayWork.h"
#include "S47ArrayMini.h"
#include "HAL/IConsoleManager.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47Audio.h"
#include "S47Observing.h"
#include "S47SignalBasis.h"
#include "S47SignalInstrument.h"
#include "S47SignalKept.h"
#include "S47Rx.h"
#include "S47Story.h"

void FS47DevFreeform::AddArrayWork(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Array work");
 using EK=S47ArrayWork::EFault;
 // A working dish near the station for the faults: S-07 first (an open cabinet by the apron), else the next the station would pick
 const auto Pick=[this]()->FString
 {
  auto* F=Session();if(!F||!F->Field)return FString();
  for(const TCHAR* D:{TEXT("S-07"),TEXT("S-05"),TEXT("S-08"),TEXT("S-02")})if(F->Field->DishWorking(D))return D;
  return F->Field->NextServiceDish();
 };
 // Stand a few metres off a dish's cabinet at Hour (the clock goes on to it), looking at it, then Then
 const auto AtDish=[this](const FString& Dish,double Hour,TFunction<void()> Then)
 {
  FStage S;S.From=Hour;S.To=Hour+1.5;S.Area=TEXT("saro");
  S.Where=[this,Dish]{auto* F=Session();const FVector P=F&&F->Field?F->Field->CabinetPoint(Dish):FVector::ZeroVector;return FVector2D(P.X+3.2,P.Z+2.4);};
  Go(S,[this,Dish,Then]{if(auto* F=Session())if(F->Field)AimAt(F->Field->CabinetPoint(Dish)+FVector(0,.7,0));if(Then)Then();});
 };
 const auto Refused=[](FS47FreeformSession* F){return !F||!F->Field?FString(TEXT("Freeform only")):F->Field->HasArrayFault()?FString(TEXT("the array already has an open fault: repair it first")):F->PowerFault()?FString(TEXT("the power is out: repair the feeder first")):FString(TEXT("no working dish for it"));};
 E.AddFreeform(G,TEXT("Sabotage a dish: sparks, a trace, the alarm"),TEXT("23:00, by S-07's cabinet; photograph the trace for a find"),[this,Pick,AtDish,Refused]
 {
  const FString Dish=Pick();if(Dish.IsEmpty()){Tell(false,TEXT("Freeform only"));return;}
  AtDish(Dish,23,[this,Dish,Refused]
  {
   auto* F=Session();
   if(!F||!F->Field||!F->Field->SabotageDish(Dish)){Tell(false,Refused(F));return;}
   Tell(true,FString::Printf(TEXT("%s sabotaged (%s): sparks and a crackle at the cabinet, the pilot flickering, the hatch forced, trace %d. The array PC alarms; the photo is a find."),*Dish,*F->Field->DishStatus(Dish),F->Field->SabotageTraceKind()),8);
  });
 });
 struct FKind{EK Kind;const TCHAR* Label;const TCHAR* Note;};
 static const FKind Kinds[]={
  {EK::NoDrive,TEXT("Fault: NO DRIVE (the drive hums, does not turn)"),TEXT("11:00, by S-07; stand near: the hum and the shudder every few seconds")},
  {EK::NoPower,TEXT("Fault: NO POWER (the pilot lamp is dead)"),TEXT("21:00, by S-07; its pilot dark among the lit ones")},
  {EK::Skewed,TEXT("Fault: SKEWED (it hangs off the array)"),TEXT("11:00, by S-07; it swings round and sags over half a minute")}};
 for(const FKind& K:Kinds)
 {
  const EK Kind=K.Kind;const double Hour=Kind==EK::NoPower?21.:11.;
  E.AddFreeform(G,K.Label,K.Note,[this,Pick,AtDish,Refused,Kind,Hour]
  {
   const FString Dish=Pick();if(Dish.IsEmpty()){Tell(false,TEXT("Freeform only"));return;}
   AtDish(Dish,Hour,[this,Dish,Refused,Kind]
   {
    auto* F=Session();
    if(!F||!F->Field||!F->Field->TriggerServiceFault(false,Dish,Kind)){Tell(false,Refused(F));return;}
    Tell(true,FString::Printf(TEXT("%s: %s. The PC says only that; open its hatch to see what it needs (%s)."),*Dish,*F->Field->DishStatus(Dish),*FS47FreeformWorld::SupplyTitle(F->Field->ServicePart())),7);
   });
  });
 }
 E.AddFreeform(G,TEXT("Worn east branch: the skewed dishes"),TEXT("13:00, by S-16; a new game's east branch hangs off the array"),[this,AtDish]{AtDish(TEXT("S-16"),13,[this]{Tell(true,TEXT("The east branch's burnt relays leave its dishes hanging skewed. Its junction is S-16."),6);});});
 E.AddFreeform(G,TEXT("Worn far branch: the stalled drives"),TEXT("13:00, by S-17; listen for the hum"),[this,AtDish]{AtDish(TEXT("S-17"),13,[this]{Tell(true,TEXT("The far branch's seized motors hum and shudder every few seconds while you are near. Its junction is S-17."),6);});});
 E.AddFreeform(G,TEXT("Alarm: a dish stops working"),TEXT("11:00, the control room; acknowledge it on the array PC"),[this,Refused]
 {
  FStage S;S.From=11;S.To=18;S.Area=TEXT("saro");S.Where=[]{return FVector2D(0,-1.2);};S.Yaw=UE_DOUBLE_PI;
  Go(S,[this,Refused]
  {
   auto* F=Session();
   if(!F||!F->Field||!F->Field->TriggerServiceFault(false)){Tell(false,Refused(F));return;}
   Tell(true,FString::Printf(TEXT("%s stopped working (%s): the array PC sounds and blinks until it is acknowledged there."),*F->Field->ServiceDishId(),*F->Field->DishStatus(F->Field->ServiceDishId())),7);
  });
 });
 E.AddFreeform(G,TEXT("A burst against the sectors"),TEXT("23:00, the control room; heard only from a sector with a working dish"),[this]
 {
  FStage S;S.From=23;S.To=24;S.Area=TEXT("saro");S.Where=[]{return FVector2D(0,-1.2);};S.Yaw=UE_DOUBLE_PI;
  Go(S,[this]
  {
   auto* F=Session();FString Why;
   if(!F||!F->Happenings||!F->Happenings->DevStart(TEXT("array_burst"),FString(),Why)){Tell(false,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);return;}
   const FString Key=FString::Printf(TEXT("array_burst_d%d"),F->Day());
   Tell(true,F->HasFinding(Key)?FString(TEXT("Heard: "))+F->FindingText(Key):FString(TEXT("Missed: no working antenna in that sector (the line on the screen says which branch)."))
    ,8);
  });
 });
 E.AddFreeform(G,TEXT("Parts in the pouch for every repair"),TEXT("anywhere; two fuses, three relays, a drive motor, a splice"),[this]
 {
  auto* F=Session();if(!F||!F->Field){Tell(false,TEXT("Freeform only"));return;}
  F->Field->AddItem(TEXT("fuse"),2);F->Field->AddItem(TEXT("relay"),3);F->Field->AddItem(TEXT("drive_motor"),1);F->Field->AddItem(TEXT("splice_kit"),1);
  Tell(true,TEXT("In the pouch: two fuses, three relays, a drive motor and a splice."),5);
 });
 // ARRAY-MINI-20261120: the repair by hand: the switch, and each job to try anywhere (nothing spent, nothing mended)
 E.AddFreeform(G,TEXT("Repair by hand: switch on / off (s47.array.MiniGames)"),TEXT("anywhere; 1 the jobs in the open box, 0 the timed buttons as before"),[this]
 {
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.array.MiniGames"));if(!Cv){Tell(false,TEXT("no such switch"));return;}
  const int32 To=Cv->GetInt()!=0?0:1;Cv->Set(To);
  Tell(true,To?TEXT("s47.array.MiniGames 1: fuses, relays, splice, drive motor and the peaking are done by hand in the open box."):TEXT("s47.array.MiniGames 0: the timed buttons, as before."),5);
 });
 struct FTry{S47ArrayMini::EGame Game;const TCHAR* Label;};
 static const FTry Tries[]={
  {S47ArrayMini::EGame::Fuse,TEXT("Try a job: FUSES (the tester, pull, push)")},
  {S47ArrayMini::EGame::Relay,TEXT("Try a job: RELAYS (breaker off, the key notch)")},
  {S47ArrayMini::EGame::Splice,TEXT("Try a job: SPLICE (colours and stripes, crimp, power)")},
  {S47ArrayMini::EGame::Motor,TEXT("Try a job: DRIVE MOTOR (cross order, the crank)")},
  {S47ArrayMini::EGame::Peak,TEXT("Try a job: PEAK THE DISH (the trim and the meter)")}};
 for(const FTry& T:Tries)
 {
  const S47ArrayMini::EGame Game=T.Game;
  E.AddFreeform(G,T.Label,TEXT("anywhere; practice: nothing is spent, nothing is mended"),[this,Game]
  {
   // (a moment later: the menu closes behind the choice, and would take the box with it)
   After(.4,[this,Game]
   {
    auto* F=Session();
    if(!F||!F->Field||!F->Field->DevMini(Game)){Tell(false,TEXT("Freeform only"));return;}
    Tell(true,FString(TEXT("Practice: "))+S47ArrayMini::Title(Game)+TEXT(". Nothing is spent or mended."),4);
   });
  });
 }
 E.AddFreeform(G,TEXT("Power out: the test needs the generator"),TEXT("anywhere; the feeder fault, the generator behind the control room"),[this]
 {
  auto* F=Session();if(!F||!F->Field){Tell(false,TEXT("Freeform only"));return;}
  F->SetPowerFault(true);
  Tell(true,TEXT("Mains out. A repair's movement test waits for the generator (behind the control room) or the feeder."),6);
 });
 // SIGNAL-EXT-02 (S47SignalBasis.h): the shared signal basis on and off, and the four card sources by ear, one after the other: each 6 s
 // clear with one extra tick in its colour at 3 s, then the same 6 s under the noise (clarity .1). Synthesized, nothing saved.
 static const TCHAR* const GS=TEXT("Signal basis (EXT-02)");
 E.AddFreeform(GS,TEXT("Signal basis: on / off (s47.signal.SharedBasis)"),TEXT("anywhere; 1 each card source its own rhythm, beat sound and deviation, live, on the trace and on tape, 0 as before"),[this]
 {
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.signal.SharedBasis"));if(!Cv){Tell(false,TEXT("no such switch"));return;}
  const int32 To=Cv->GetInt()!=0?0:1;Cv->Set(To);
  Tell(true,To?TEXT("s47.signal.SharedBasis 1: each card source beats its own rhythm and colours its extra ticks; poor reception hides it. Reopen the receiver's pages to redraw."):TEXT("s47.signal.SharedBasis 0: the pulsar's bare pulse and the plain ticks, as before."),6);
 });
 E.AddFreeform(GS,TEXT("Hear the four sources: clear, then under the noise"),TEXT("anywhere; 3C 286, the pulsar, HI strip 12 and Virgo A, each 6 s clear with an extra tick at 3 s, then 6 s poor; 48 s in all"),[this]
 {
  if(!M||!IsValid(M->Audio)){Tell(false,TEXT("no sound"));return;}
  US47Audio* A=M->Audio;
  for(int32 S=0;S<S47SignalBasis::Count;++S)for(int32 Pass=0;Pass<2;++Pass)
  {
   const double Start=S*12.+Pass*6.;const float C=Pass?.1f:1.f;
   S47SignalBasis::Sounds(S,0.,6.,6.,C,[A,Start](const S47SignalBasis::FSound& X){A->Beep(X.Hz,X.Len,X.Gain,float(Start+X.At),X.Wave);});
   S47SignalBasis::Tick(S,C,[A,Start](const S47SignalBasis::FSound& X){A->Beep(X.Hz,X.Len,X.Gain,float(Start+3.+X.At),X.Wave);});
  }
  FString Said;
  for(int32 S=0;S<S47SignalBasis::Count;++S)Said+=FString::Printf(TEXT("%d %s: %s. "),S+1,FS47Observing::Runs()[S].Source,*S47SignalBasis::Words(S,1.f,true));
  Tell(true,TEXT("Each 6 s clear, then 6 s under the noise. ")+Said,14);
  UE_LOG(LogTemp,Display,TEXT("S47: signal basis: the four sources scheduled, 48 s: %s"),*Said);
 });
 // SIGNAL-EXT-03 (S47SignalInstrument.h): the receiver's dials and the array heard, on and off; a sweep of the dials by ear on the pulsar,
 // shaped as the monitor shapes it; and what the receiver hears now, in numbers. Synthesized or read, nothing saved.
 static const TCHAR* const GI=TEXT("Signal instrument (EXT-03/05)");
 E.AddFreeform(GI,TEXT("Signal instrument: on / off (s47.signal.Instrument)"),TEXT("anywhere; 1 frequency, bandwidth, gain and the array heard on the monitor (at TRACKING too), 0 as before"),[this]
 {
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.signal.Instrument"));if(!Cv){Tell(false,TEXT("no such switch"));return;}
  const int32 To=Cv->GetInt()!=0?0:1;Cv->Set(To);
  Tell(true,To?TEXT("s47.signal.Instrument 1: off frequency the beats slide, too narrow a band smears them, too wide drowns them, too much gain clips; the array's own bearing and its motion are heard, at TRACKING too."):TEXT("s47.signal.Instrument 0: the monitor as before."),7);
 });
 E.AddFreeform(GI,TEXT("Hear the dials: a sweep away and back"),TEXT("anywhere; the pulsar 6 s on its card, 6 s with the frequency walking off and back, 6 s in too narrow a band, 6 s with the gain past the top, 6 s on its card again; 30 s"),[this]
 {
  if(!M||!IsValid(M->Audio)){Tell(false,TEXT("no sound"));return;}
  US47Audio* A=M->Audio;
  const FS47Profile& P=FS47Observing::Runs()[1].P;
  FS47Rx Card;Card.bPowered=true;Card.Frequency=P.F;Card.Gain=(P.Gain[0]+P.Gain[1])*.5;Card.Bandwidth=(P.Bw[0]+P.Bw[1])*.5;Card.Azimuth=(P.Az[0]+P.Az[1])*.5;
  for(int32 Part=0;Part<5;++Part)
  {
   const double Start=Part*6.;
   S47SignalBasis::Sounds(1,0.,6.,6.,1.f,[A,&P,&Card,Part,Start](const S47SignalBasis::FSound& X)
   {
    FS47Rx Rx=Card;
    if(Part==1)Rx.Frequency=P.F+P.FTol*(1.+3.*FMath::Sin(UE_DOUBLE_PI*X.At/6.)); // off and back
    else if(Part==2)Rx.Bandwidth=P.Bw[0]-12.;
    else if(Part==3)Rx.Gain=P.Gain[1]+8.;
    S47SignalBasis::FSound Y=X;S47SignalInstrument::Shape(Y,1,S47SignalInstrument::Dials(Rx,P));
    A->Beep(Y.Hz,Y.Len,Y.Gain,float(Start+Y.At),Y.Wave);
   });
  }
  Tell(true,TEXT("The pulsar: on its card; the frequency off and back (the beats slide up and come home); too narrow a band (drawn out, run together); too much gain (flat, buzzing, bright and faint alike); on its card again."),12);
  UE_LOG(LogTemp,Display,TEXT("S47: signal instrument: the dial sweep scheduled, 30 s"));
 });
 E.AddFreeform(GI,TEXT("What the receiver hears now"),TEXT("anywhere with a job; the dials against the card, by ear, in numbers"),[this]
 {
  auto* F=Session();const FS47Profile* P=F?F->ConsoleProfile():nullptr;
  if(!P||!M||!M->Story){Tell(false,TEXT("no job selected"));return;}
  const auto H=S47SignalInstrument::Dials(M->Story->Rx,*P);
  const FString Said=FString::Printf(TEXT("fault %d / through %.2f / smear %.2f / flood %.2f / overload %.2f / under %.2f / pitch %+.0f Hz / level %.2f / hiss %.2f"),
   int32(S47SignalInstrument::Fault(H)),H.Through,H.Smear,H.Flood,H.Overload,H.Under,H.Pitch,H.Level,H.Noise);
  const FString Toast=S47SignalInstrument::Toast(S47SignalInstrument::Fault(H),*P);
  Tell(true,(Toast.IsEmpty()?FString(TEXT("Nothing wrong by ear: the card's own setting. ")):Toast+TEXT(" "))+Said,10);
  UE_LOG(LogTemp,Display,TEXT("S47: signal instrument now: %s"),*Said);
 });
 // SIGNAL-EXT-05: the dial onto the card's neighbour station and back, to see and hear that the zoom's spike and the key are the same
 // marks (about every other six seconds); on the card again the key is gone from the ear and stays on the zoom beside the band
 E.AddFreeform(GI,TEXT("Tune onto the neighbour station, or back to the card"),TEXT("with a job; RECEIVER, TUNE: its key heard and spiking on the zoom together; again: back on the card's frequency"),[this]
 {
  auto* F=Session();const FS47Profile* P=F?F->ConsoleProfile():nullptr;
  if(!P||!M||!M->Story){Tell(false,TEXT("no job selected"));return;}
  const double Neighbour=S47SignalInstrument::NeighbourMhz(*P);
  const bool bOnIt=FMath::Abs(M->Story->Rx.Frequency-Neighbour)<.0005;
  M->Story->Rx.Frequency=bOnIt?P->F:Neighbour;
  Tell(true,bOnIt?FString::Printf(TEXT("Back on the card's %.3f MHz: the neighbour's key leaves the speaker and keeps spiking on the zoom past the band."),P->F)
   :FString::Printf(TEXT("On the neighbour station at %.3f MHz: its key on the speaker and its spike on the zoom (and its dash on the waterfall) come and go together."),Neighbour),8);
  UE_LOG(LogTemp,Display,TEXT("S47: signal instrument: dial %s the neighbour at %.3f MHz (card %.3f)"),bOnIt?TEXT("off"):TEXT("on"),Neighbour,P->F);
 });
 // SIGNAL-EXT-04 (S47SignalKept.h): the take kept as the receiver heard it, on and off; what the selected take kept; the dials thrown off
 // the card (the reel must not change); and a kept take by ear. Read or synthesized; nothing here is saved by itself.
 static const TCHAR* const GK=TEXT("Signal kept as heard (EXT-04)");
 E.AddFreeform(GK,TEXT("Kept as heard: on / off (s47.signal.KeptAsHeard)"),TEXT("anywhere; 1 each take keeps what the receiver heard and the reel deck plays and draws it so, 0 as before"),[this]
 {
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.signal.KeptAsHeard"));if(!Cv){Tell(false,TEXT("no such switch"));return;}
  const int32 To=Cv->GetInt()!=0?0:1;Cv->Set(To);
  Tell(true,To?TEXT("s47.signal.KeptAsHeard 1: a take keeps what the receiver heard while it was written; the reel deck, its trace and the kept marks play and show it so, whatever the dials say later."):TEXT("s47.signal.KeptAsHeard 0: the reel as before (the take's saved quality, unshaped). Records already kept stay in the save."),7);
 });
 E.AddFreeform(GK,TEXT("What the selected take kept"),TEXT("with a recorded job; its stretches, clarity as heard and what the whole take and the marked stretch held"),[this]
 {
  auto* F=Session();const FS47FreeformSession::FJob* J=F?F->CurrentJob():nullptr;
  if(!J){Tell(false,TEXT("no job selected"));return;}
  const S47SignalKept::FTake& K=J->AsHeard;
  if(!K.Kept()){Tell(true,FString::Printf(TEXT("%s keeps nothing as heard (a take from before, not yet recorded, or recorded with the switch off): the reel plays it as before."),*J->Id),7);return;}
  const FString Whole=S47SignalKept::Stretch(K,0.,K.Length),Marked=J->MarkStart>=0&&J->MarkEnd>=J->MarkStart?S47SignalKept::Stretch(K,J->MarkStart,J->MarkEnd):FString();
  const FString Said=FString::Printf(TEXT("%s: %d of %d stretches kept, as heard %.2f. Whole take: %s.%s"),*J->Id,K.KeptCount(),S47SignalKept::Bins,K.Mean(0.f),*Whole,Marked.IsEmpty()?TEXT(""):*(FString(TEXT(" Marked: "))+Marked+TEXT(".")));
  Tell(true,Said,10);
  UE_LOG(LogTemp,Display,TEXT("S47: signal kept: %s"),*Said);
 });
 E.AddFreeform(GK,TEXT("Throw the dials off the card, or back"),TEXT("with a job; GAIN past the card's top and the band past its widest: play the kept take at the reel deck, it must not change; again: the card's middle"),[this]
 {
  auto* F=Session();const FS47Profile* P=F?F->ConsoleProfile():nullptr;
  if(!P||!M||!M->Story){Tell(false,TEXT("no job selected"));return;}
  FS47Rx& Rx=M->Story->Rx;
  const double Hot=FMath::Min(100.,P->Gain[1]+FMath::Max(4.,(P->Gain[1]-P->Gain[0])*.5)),Wide=FMath::Min(100.,P->Bw[1]+1.5*(P->Bw[1]-P->Bw[0])*.5+6.);
  const bool bOff=FMath::Abs(Rx.Gain-Hot)<.01;
  if(bOff){Rx.Gain=FMath::RoundToDouble((P->Gain[0]+P->Gain[1])*.5);Rx.Bandwidth=FMath::RoundToDouble((P->Bw[0]+P->Bw[1])*.5);}
  else{Rx.Gain=Hot;Rx.Bandwidth=Wide;}
  Tell(true,bOff?TEXT("The dials back at the card's middle. The kept take plays as it did before and after."):TEXT("GAIN past the card's top, the band past its widest: the live monitor clips and drowns. Play the kept take at the reel deck: it sounds and draws exactly as it was heard."),8);
  UE_LOG(LogTemp,Display,TEXT("S47: signal kept: dials %s (gain %.1f, band %.1f kHz)"),bOff?TEXT("back on the card"):TEXT("off the card"),Rx.Gain,Rx.Bandwidth);
 });
 E.AddFreeform(GK,TEXT("Hear a kept take: level HIGH 6-9 s, LOW 12-13.5 s"),TEXT("anywhere; the selected job's source (else the pulsar), 18 s as the reel plays a take kept with the level let wander: clipped, then sunk"),[this]
 {
  if(!M||!IsValid(M->Audio)){Tell(false,TEXT("no sound"));return;}
  auto* F=Session();const FS47FreeformSession::FJob* J=F?F->CurrentJob():nullptr;
  const int32 Src=J&&S47SignalBasis::Known(J->Source)?J->Source:1;
  const FS47Profile& P=FS47Observing::Runs()[Src].P;
  FS47Rx Card;Card.bPowered=true;Card.Frequency=P.F;Card.Gain=(P.Gain[0]+P.Gain[1])*.5;Card.Bandwidth=(P.Bw[0]+P.Bw[1])*.5;Card.Azimuth=(P.Az[0]+P.Az[1])*.5;
  S47SignalKept::FTake K;K.Begin(Src,18.);
  for(int32 Fr=0;Fr<1080;++Fr)
  {
   const double T=Fr/60.,Drift=T>=6.&&T<9.?1.:T>=12.&&T<13.5?-1.:0.;
   const S47SignalInstrument::FHeard H=S47SignalInstrument::Dials(Card,P,Drift);
   K.Add(T,FMath::Min(18.,T+1./60.),S47SignalInstrument::Clear(1.f,H,S47SignalInstrument::FMotion()),1.,Card.Gain,H.Bandwidth,H);
  }
  US47Audio* A=M->Audio;
  S47SignalKept::Sounds(K,0.,18.,18.,1.f,[A](const S47SignalBasis::FSound& X){A->Beep(X.Hz,X.Len,X.Gain,float(X.At),X.Wave);});
  for(const double At:{9.30,11.40,12.60})S47SignalKept::Tick(K,At,1.f,[A,At](const S47SignalBasis::FSound& X){A->Beep(X.Hz,X.Len,X.Gain,float(At+X.At),X.Wave);});
  const FString Said=FString::Printf(TEXT("%s, as the reel plays a take kept with the level let wander: %s."),FS47Observing::Runs()[Src].Source,*S47SignalKept::Stretch(K,0.,18.));
  Tell(true,Said,10);
  UE_LOG(LogTemp,Display,TEXT("S47: signal kept: a kept take scheduled, 18 s: %s"),*Said);
 });
}
