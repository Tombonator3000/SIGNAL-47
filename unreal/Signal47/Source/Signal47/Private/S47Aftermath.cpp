#include "S47Aftermath.h"
#include "S47AlienAgenda.h"
#include "S47Taken.h"
#include "S47Audio.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Taken.h"
#include "S47Herd.h"
#include "S47Main.h"
#include "S47Story.h"
#include "S47TownLayer.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

namespace
{
 constexpr double AftermathDay=86400;
 constexpr double CowOutOfSight=90; // metres from the middle of the pasture: nothing changes where it could be watched
 constexpr double CowCloseEnough=40;
}

FString FS47Aftermath::NoteFor(int32 Kind,double SafeClock,float InRoll,const TArray<FString>& Have)
{
 if((Kind!=1&&Kind!=2)||InRoll>=NoteChance)return FString();
 // In the player's own hand, and each one tidies away something their field record says cannot be explained.
 TArray<FString> Pool;
 if(Kind==1)Pool={TEXT("Fell on the way back. Nothing broken."),TEXT("Walked it off. Did not need the truck."),TEXT("Stay off the soft ground.")};
 else
 {
  const int32 S=int32(FMath::Fmod(FMath::Max(0.,SafeClock),AftermathDay));
  Pool={FString::Printf(TEXT("Back at SARO by %02d:%02d. Nothing to report."),S/3600,(S/60)%60),TEXT("Tied them myself."),TEXT("Parked it straight this time.")};
 }
 Pool.RemoveAll([&Have](const FString& Text){return Have.Contains(Text);});
 if(Pool.IsEmpty())return FString();
 return Pool[FMath::Clamp(int32(InRoll/NoteChance*Pool.Num()),0,Pool.Num()-1)];
}

double FS47Aftermath::NextMorning(double Clock)
{
 const double Start=FMath::FloorToDouble(Clock/AftermathDay)*AftermathDay,Time=Clock-Start;
 return Time<6*3600?Start+6*3600:Time<12*3600?Clock:Start+AftermathDay+6*3600;
}

float FS47Aftermath::Roll(float Test) const
{
 if(Test>=0)return Test;
 return M&&M->Flow&&!M->Flow->bDevRun?FMath::FRand():1.f;
}

FString FS47Aftermath::CowFindingId() const{return FString::Printf(TEXT("farm_cow_%d_visit"),int32(CowFrom/AftermathDay));}

void FS47Aftermath::Begin(const S47J::FObj& Saved)
{
 Line.Empty();LogOn=0;
 PcAt=Saved.IsValid()?S47J::Num(Saved,TEXT("pcAt"),-1):-1;PcUntil=S47J::Num(Saved,TEXT("pcUntil"));
 if(!FMath::IsFinite(PcAt)||!FMath::IsFinite(PcUntil)||PcAt<0||PcUntil<=PcAt)PcAt=-1;
 CowFrom=S47J::Num(Saved,TEXT("cowFrom"));CowUntil=S47J::Num(Saved,TEXT("cowUntil"));
 if(!FMath::IsFinite(CowFrom)||!FMath::IsFinite(CowUntil)||CowFrom<=0||CowUntil<=CowFrom)CowFrom=CowUntil=0;
 bCowOut=CowFrom>0&&S47J::Bool(Saved,TEXT("cowOut"));bCowNoted=S47J::Bool(Saved,TEXT("cowNoted"));
 Cows=FMath::Max(0,S47J::Int(Saved,TEXT("cows")));
 // LOOP-R4C: the take's echo the next night, and the night of the last take (both absent in older saves: nothing comes back)
 EchoAt=S47J::Num(Saved,TEXT("echoAt"),-1);EchoSafe=S47J::Num(Saved,TEXT("echoSafe"));LastTaken=S47J::Num(Saved,TEXT("lastTaken"));EchoTry=0;
 if(!FMath::IsFinite(EchoAt)||EchoAt<=0||!FMath::IsFinite(EchoSafe)||EchoSafe<=0)EchoAt=-1,EchoSafe=0;
 if(!FMath::IsFinite(LastTaken)||LastTaken<0)LastTaken=0;
 // Only a lift that goes with a cow still planned: a lift under way without her plan is nothing.
 Lift.Begin(CowFrom>0&&!bCowOut?S47J::Obj(Saved,TEXT("lift")):S47J::FObj());
}

void FS47Aftermath::Stop()
{
 // Story's cattle stand where Story left them. Not while the owner or the scene is going away.
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)&&IsValid(M->TownLayer.Get());
 if(bLive)for(const auto& H:M->TownLayer->Herds)if(H)H->SetAway(-1);
 Lift.Stop();
}

S47J::FObj FS47Aftermath::Save() const
{
 const auto O=S47J::New();
 if(PcAt>=0){S47J::Set(O,TEXT("pcAt"),PcAt);S47J::Set(O,TEXT("pcUntil"),PcUntil);}
 if(CowFrom>0){S47J::Set(O,TEXT("cowFrom"),CowFrom);S47J::Set(O,TEXT("cowUntil"),CowUntil);if(bCowOut)S47J::Set(O,TEXT("cowOut"),true);if(bCowNoted)S47J::Set(O,TEXT("cowNoted"),true);}
 if(Cows>0)S47J::Set(O,TEXT("cows"),Cows);
 if(EchoAt>0){S47J::Set(O,TEXT("echoAt"),EchoAt);S47J::Set(O,TEXT("echoSafe"),EchoSafe);}
 if(LastTaken>0)S47J::Set(O,TEXT("lastTaken"),LastTaken);
 {const auto L=Lift.Save();if(L->Values.Num()>0)S47J::Set(O,TEXT("lift"),L);}
 return O;
}

void FS47Aftermath::AfterTaken(int32 Kind,double SafeClock)
{
 if(!M||!M->Freeform||!FMath::IsFinite(SafeClock))return;
 PcAt=FMath::Max(0.,SafeClock);PcUntil=M->Freeform->Clock()+PcDays*AftermathDay;LogOn=0;
 // LOOP-R4C: the next night at the same minute (EchoClock)
 LastTaken=FMath::Max(0.,SafeClock);EchoSafe=LastTaken;EchoAt=EchoClock(SafeClock);EchoTry=0;
 if(!S47AlienAgenda::IsCryptid(ES47Taker(Kind)))S47AlienAgenda::Answer(M->Freeform->Clock(),true); // ALIEN-AGENDA-20261124: the light answers the crew's taking (S47SkyVisitors); AGENDA-CARDS-20261125: always her night
 if(EchoAt>0)UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the take comes back at clock %.0f"),EchoAt);
 Line.Empty();
 if(!M->Story)return;
 Line=NoteFor(Kind,SafeClock,Roll(TestNote),M->Story->Notes());
 // Past Note on purpose: no slip on the HUD. It is simply there the next time they read back.
 if(!Line.IsEmpty()){M->Story->NotesMutable().Add(Line);UE_LOG(LogTemp,Display,TEXT("S47: aftermath: a line in the notes: %s"),*Line);}
}

void FS47Aftermath::AfterFarmVisit(double Clock)
{
 // One at a time, and not often in one game: if every visit cost a cow it would be a rule, not something wrong.
 if(CowFrom>0||Cows>=MaxCows||Roll(TestCow)>=CowChance)return;
 CowFrom=NextMorning(Clock);CowUntil=CowFrom+FMath::FRandRange(2.5f,4.5f)*AftermathDay;bCowOut=bCowNoted=false;++Cows;
 UE_LOG(LogTemp,Display,TEXT("S47: aftermath: a cow from clock %.0f to %.0f"),CowFrom,CowUntil);
}

void FS47Aftermath::Step(double Dt)
{
 if(!M||!M->Freeform||!M->Freeform->Active())return;
 const double Clock=M->Freeform->Clock();
 if(PcAt>=0)
 {
  // Logging on is what puts it right: being at OPS, seeing it wrong for a moment, and the small click as it corrects.
  bool bDone=Clock>=PcUntil;
  if(!bDone&&M->Freeform->OpsOnGlass()&&!M->bPausedByMenu){LogOn+=Dt;bDone=LogOn>=LogOnSeconds;}
  if(bDone)
  {
   if(LogOn>=LogOnSeconds&&M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.4f});
   if(LogOn>=LogOnSeconds)M->Freeform->LostTimeTrace(0);
   PcAt=-1;PcUntil=LogOn=0;M->RequestAutosave();
   UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the workstation clock is right again"));
  }
 }
 StepLift(Dt,Clock);
 StepCow(Clock);
 StepEcho(Clock);
}

FString FS47Aftermath::EchoLine(double SafeClock)
{
 const int32 S=int32(FMath::Fmod(FMath::Max(0.,SafeClock),AftermathDay));
 return FString::Printf(TEXT("%02d:%02d again. Last night is gone from there on."),S/3600,(S/60)%60);
}

int32 FS47Aftermath::TakenOn() const{return LastTaken>0?FS47FreeformSession::NightOf(LastTaken):0;}

void FS47Aftermath::StepEcho(double Clock)
{
 if(EchoAt<=0||Clock<EchoAt||!M||!M->Freeform)return;
 // Not in the middle of another take, a menu or the first shift: it waits, within its window.
 const bool bBusy=M->ModalOpen()||M->bPausedByMenu||M->Freeform->InTutorial()||(M->Freeform->Taken&&M->Freeform->Taken->Busy());
 bool bCame=false;
 if(!bBusy&&Clock>=EchoTry&&Clock<EchoAt+EchoWindow&&M->Freeform->Happenings)
 {
  EchoTry=Clock+5;FString Why;
  bCame=M->Freeform->Happenings->EchoUnease(Why);
  if(!bCame)UE_LOG(LogTemp,Verbose,TEXT("S47: aftermath: the take's echo waits: %s"),*Why);
 }
 if(!bCame&&Clock<EchoAt+EchoWindow)return;
 // The thought, in the player's own notes: the time, and nothing that explains it.
 const FString Text=EchoLine(EchoSafe);
 if(M->Story&&!M->Story->Notes().Contains(Text))M->Story->NotesMutable().Add(Text);
 if(M->UI)M->UI->Toast(Text,5);
 UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the take came back at %.0f (%s): %s"),Clock,bCame?TEXT("something where they are"):TEXT("nothing could come there"),*Text);
 EchoAt=-1;EchoTry=0;M->RequestAutosave();
}

bool FS47Aftermath::CowWatched() const
{
 if(!M||!M->TownLayer||!M->Web||!M->Player)return false;
 const FString Here=M->Web->Area()==TEXT("diner")?FString(TEXT("road")):M->Web->Area();
 for(const auto& H:M->TownLayer->Herds)if(H&&H->Area==Here&&FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(H->Middle().X,H->Middle().Z))<CowOutOfSight)return true;
 return false;
}

void FS47Aftermath::StepLift(double Dt,double Clock)
{
 if(!M||!M->TownLayer||!M->Web||!M->Player||!M->Freeform)return;
 // Standing at the pasture: the herd is in the area the player is in, and the player is where the light can be seen from.
 const FString Here=M->Web->Area()==TEXT("diner")?FString(TEXT("road")):M->Web->Area();
 double Distance=1e9;
 for(const auto& H:M->TownLayer->Herds)if(H&&H->Area==Here)Distance=FMath::Min(Distance,FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(H->Middle().X,H->Middle().Z)));
 const bool bAway=M->bPausedByMenu||M->ModalOpen();
 const bool bWatching=!bAway&&Distance<=FS47CowLift::MaxDistance+10;
 const bool bPlanned=CowFrom>0&&!bCowOut&&Clock<CowFrom;
 const double Hour=FMath::Fmod(Clock,AftermathDay)/3600.;
 const bool bBusy=M->Freeform->InTutorial()||(M->Freeform->Director.IsValid()&&!M->Freeform->Director->ActiveEvent().IsEmpty());
 const bool bMay=FS47CowLift::MayBegin(Hour,CowFrom-Clock,Distance,bPlanned,bBusy);
 if(bAway&&!Lift.Active())return;
 switch(Lift.Step(bAway?0.:Dt,bMay,bWatching))
 {
 case FS47CowLift::EStep::Done:
  // Seen to go: from now on she is simply not there, as for the silent track, and the finding says what was seen instead of a count.
  CowFrom=Clock;CowUntil=Clock+FMath::FRandRange(2.5f,4.5f)*AftermathDay;bCowOut=true;bCowNoted=true;
  if(M->Freeform)M->Freeform->RecordEvidence(CowFindingId(),TEXT("The Alderete pasture, after two in the morning. A pale light over the cattle, a beam down on one cow. She went up turning, slowly, and did not come down. Tag 25. The light went up after her."));
  M->RequestAutosave();
  UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the ninth cow was lifted before the player, until clock %.0f"),CowUntil);
  break;
 case FS47CowLift::EStep::LetDown:M->RequestAutosave();break;
 default:break;
 }
}

void FS47Aftermath::StepCow(double Clock)
{
 if(CowFrom>0)
 {
  const bool bDue=Clock>=CowFrom&&Clock<CowUntil;
  if(bDue!=bCowOut&&!CowWatched())
  {
   bCowOut=bDue;
   if(!bCowOut){CowFrom=CowUntil=0;bCowNoted=false;}
   M->RequestAutosave();
   UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the ninth cow is %s"),bCowOut?TEXT("gone"):TEXT("back"));
  }
  else if(!bCowOut&&Clock>=CowUntil){CowFrom=CowUntil=0;bCowNoted=false;M->RequestAutosave();}
 }
 if(!M->TownLayer)return;
 for(const auto& H:M->TownLayer->Herds)if(H)H->SetAway(bCowOut?S47Herd::MISSING:-1);
 if(!bCowOut||bCowNoted||!M->Web||!M->Player||M->ModalOpen())return;
 // Counted once, on the spot: the same words Story has for it. It is a record of a count, not of where she went.
 const FString Here=M->Web->Area()==TEXT("diner")?FString(TEXT("road")):M->Web->Area();
 for(const auto& H:M->TownLayer->Herds)if(H&&H->Area==Here&&FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(H->Middle().X,H->Middle().Z))<CowCloseEnough)
 {
  bCowNoted=true;
  M->Freeform->RecordEvidence(CowFindingId(),TEXT("The Alderete pasture. Eight head where there were nine. Tag 25 is not with them. Cattle stray."));
  if(M->UI)M->UI->Toast(TEXT("Eight of them. There were nine."),5);
  M->RequestAutosave();
  return;
 }
}

bool FS47Aftermath::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s aftermath: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 const TArray<FString> NoNotes;
 Check(NoteFor(0,3*3600,0,NoNotes).IsEmpty()&&!NoteFor(1,3*3600,0,NoNotes).IsEmpty()&&!NoteFor(2,3*3600,0,NoNotes).IsEmpty(),TEXT("only the crab and the tall one leave a line"));
 Check(NoteFor(1,3*3600,NoteChance,NoNotes).IsEmpty()&&NoteFor(2,3*3600,.99f,NoNotes).IsEmpty(),TEXT("most of the time they leave none"));
 Check(NoteFor(2,2*3600+40*60,0,NoNotes)==TEXT("Back at SARO by 02:40. Nothing to report."),TEXT("the tall one's line gives the time they were taken"));
 {
  // Each line once, and then none: however many nights, it never turns into a list.
  TArray<FString> Have;bool bFresh=true;int32 Written=0;
  for(int32 I=0;I<8;++I)
  {
   const FString L=NoteFor(1,0,.1f,Have);if(L.IsEmpty())continue;
   bFresh&=!Have.Contains(L);Have.Add(L);++Written;
  }
  Check(bFresh&&Written==3,TEXT("no line is written twice, and they run out"));
 }
 {
  // Short, and without an explanation: nothing in them names what happened.
  bool bPlain=true;
  for(const int32 Kind:{1,2})for(const float R:{0.f,.15f,.3f})
  {
   const FString L=NoteFor(Kind,0,R,NoNotes);
   bPlain&=!L.IsEmpty()&&L.Len()<=48;
   for(const TCHAR* Word:{TEXT("light"),TEXT("alien"),TEXT("taken"),TEXT("took"),TEXT("lost"),TEXT("remember")})bPlain&=!L.Contains(Word);
  }
  Check(bPlain,TEXT("the lines are short and explain nothing"));
 }
 Check(NextMorning(3*3600)==6*3600&&NextMorning(86400+5*3600)==86400+6*3600&&NextMorning(7*3600)==7*3600&&NextMorning(20*3600)==86400+6*3600,TEXT("the cow goes the morning after, whenever the night ended"));
 {
  // Nothing happened: nothing is saved, and an old save has nothing to come back to.
  FS47Aftermath Quiet(nullptr);Quiet.Begin(S47J::FObj());
  Check(Quiet.Save()->Values.Num()==0&&!Quiet.PcStuck()&&!Quiet.CowOut()&&!Quiet.CowPlanned(),TEXT("an old save or a quiet night has no such field"));
  const auto O=S47J::New();S47J::Set(O,TEXT("pcAt"),3600.);S47J::Set(O,TEXT("pcUntil"),90000.);S47J::Set(O,TEXT("cowFrom"),93600.);S47J::Set(O,TEXT("cowUntil"),300000.);S47J::Set(O,TEXT("cowOut"),true);S47J::Set(O,TEXT("cows"),1);
  FS47Aftermath Back(nullptr);Back.Begin(S47J::Read(S47J::Write(O)));
  Check(Back.PcStuck()&&Back.PcShown()==3600.&&Back.CowOut()&&S47J::Write(Back.Save())==S47J::Write(O),TEXT("a Continue brings back the clock and the cow as they were"));
  const auto Bad=S47J::New();S47J::Set(Bad,TEXT("pcAt"),-5.);S47J::Set(Bad,TEXT("cowFrom"),9.);S47J::Set(Bad,TEXT("cowUntil"),2.);S47J::Set(Bad,TEXT("cowOut"),true);
  FS47Aftermath Broken(nullptr);Broken.Begin(Bad);
  Check(!Broken.PcStuck()&&!Broken.CowOut()&&!Broken.CowPlanned(),TEXT("nonsense in a save means nothing is wrong"));
 }
 {
  // LOOP-R4C: the take comes back the next night at its own minute, saved and loaded; an old save has none, and the line explains nothing
  const double Safe=2*AftermathDay+2*3600.+14*60.;
  const auto E=S47J::New();S47J::Set(E,TEXT("echoAt"),EchoClock(Safe));S47J::Set(E,TEXT("echoSafe"),Safe);S47J::Set(E,TEXT("lastTaken"),Safe);
  FS47Aftermath Echo(nullptr);Echo.Begin(S47J::Read(S47J::Write(E)));
  FS47Aftermath Old(nullptr);Old.Begin(S47J::FObj());
  const FString L=EchoLine(Safe);
  bool bPlain=L.StartsWith(TEXT("02:14"))&&L.Len()<=48;
  for(const TCHAR* Word:{TEXT("light"),TEXT("alien"),TEXT("taken"),TEXT("took"),TEXT("remember")})bPlain&=!L.Contains(Word);
  Check(EchoClock(Safe)==Safe+AftermathDay&&EchoClock(0)<0&&Echo.EchoDue()==Safe+AftermathDay&&Echo.TakenOn()==FS47FreeformSession::NightOf(Safe)&&S47J::Write(Echo.Save())==S47J::Write(E)
   &&Old.EchoDue()<0&&Old.TakenOn()==0&&Old.Save()->Values.Num()==0&&bPlain&&EchoWindow>=10*60.,
   TEXT("LOOP-R4C: the next night at the minute they were taken something comes, with a line in the notes; kept over a Continue, absent in an old save"));
 }
 {
  // PHOTO-02: a lift under way is saved with her plan, and only with her plan.
  const auto Planned=S47J::New();S47J::Set(Planned,TEXT("cowFrom"),93600.);S47J::Set(Planned,TEXT("cowUntil"),300000.);S47J::Set(Planned,TEXT("cows"),1);
  const auto Up=S47J::New();S47J::Set(Up,TEXT("cow"),4);S47J::Set(Up,TEXT("t"),20.);S47J::Set(Planned,TEXT("lift"),Up);
  FS47Aftermath Mid(nullptr);Mid.Begin(S47J::Read(S47J::Write(Planned)));
  Check(Mid.CowLifting().Active()&&S47J::Write(Mid.Save())==S47J::Write(Planned),TEXT("a Continue in the middle of the lift brings the same cow back at the same height"));
  const auto NoPlan=S47J::New();S47J::Set(NoPlan,TEXT("lift"),Up);
  FS47Aftermath Stray(nullptr);Stray.Begin(S47J::Read(S47J::Write(NoPlan)));
  Check(!Stray.CowLifting().Active()&&Stray.Save()->Values.Num()==0,TEXT("a lift without her plan is nothing"));
  Check(FS47CowLift::SelfTest(Lines),TEXT("the lift rules (see the lines above)"));
 }
 return OK;
}
