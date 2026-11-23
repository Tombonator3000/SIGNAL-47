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
}
