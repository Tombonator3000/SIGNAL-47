// NIGHT-TALLY-20261203: one tally for the night's loud acts and the night's draws from the Hive's seed (see the header).
#include "S47NightTally.h"
#include "HAL/IConsoleManager.h"
#include "S47Hive.h"
#include "S47AlienAgenda.h"
#include "S47HiveCore.h"

namespace S47NightTallyLocal
{
 TAutoConsoleVariable<int32> NtCvOneTally(TEXT("s47.night.OneTally"),1,TEXT("NIGHT-TALLY-20261203 (NattForNatt PLAN item 3): 1 the night spine's rows and loud beats and the cryptid scenes claim through the loud slots (exempt: they count, never refused), and one counter of loud acts in progress refuses a new loud act while another is on (exempt ones excepted); the field wait waits for it. Needs s47.hive.LoudSlots. 0: as before."));
 TAutoConsoleVariable<int32> NtCvSeeded(TEXT("s47.night.Seeded"),1,TEXT("NIGHT-TALLY-20261203 (NattForNatt PLAN item 3): 1 the night's draws of what and where (the Director's farm or town lights, its car light and small things' pace, the night events, the curve's sign) come from the Hive mind's seed, night and a salt a call site: a Continue gives the same night. 0: FMath's random, as before."));
 int32 NtForceTally=-1,NtForceSeeded=-1;
 S47NightTally::FBook NtLive;
 double NtClock=-1; // the world clock as last ticked (under 0: none yet)
 TArray<S47NightTally::FEvent> NtEvents; // NIGHT-PAGE-20261203: tonight's acts with their clocks (dev page only; cleared on a new night and a Reset; not saved)
 void NtEnded(S47LoudSlots::ESys S,const FString& What,int32 Night,double Clock,const TCHAR* Why)
 {
  for(int32 I=NtEvents.Num()-1;I>=0;--I)
   if(NtEvents[I].Sys==S&&NtEvents[I].What==What&&NtEvents[I].Night==Night&&NtEvents[I].End<0.)
   {NtEvents[I].End=Clock;NtEvents[I].Why=Why?Why:TEXT("over");return;}
 }
 TArray<FString> NtRefusedSaid; // "night:sys:what" a stacking refusal has been logged for, until what blocked it ends
 FString NtName(S47LoudSlots::ESys S,const FString& What){return FString::Printf(TEXT("%s %s"),S47LoudSlots::SysName(S),*What);}
 void NtLogEnded(const TArray<FString>& Gone,int32 Night,const TCHAR* Why)
 {
  for(const FString& G:Gone)UE_LOG(LogTemp,Display,TEXT("S47: tally: night %d end %s (%s; %d in progress)"),Night,*G,Why,NtLive.Count());
  if(Gone.Num()&&NtLive.Count()==0)NtRefusedSaid.Reset();
 }
}

bool S47NightTally::OneTallyOn()
{
 using namespace S47NightTallyLocal;
 return (NtForceTally>=0?NtForceTally!=0:NtCvOneTally.GetValueOnGameThread()!=0)&&S47LoudSlots::On();
}
bool S47NightTally::SeededOn()
{
 using namespace S47NightTallyLocal;
 return NtForceSeeded>=0?NtForceSeeded!=0:NtCvSeeded.GetValueOnGameThread()!=0;
}
void S47NightTally::SetForTest(int32 InOneTally,int32 InSeeded)
{
 S47NightTallyLocal::NtForceTally=InOneTally<0?-1:(InOneTally!=0?1:0);
 S47NightTallyLocal::NtForceSeeded=InSeeded<0?-1:(InSeeded!=0?1:0);
}

// ---------------------------------------------------------------- seeded draws

int32 S47NightTally::NightOfClock(double Clock)
{
 if(!FMath::IsFinite(Clock))return 1;
 return FMath::Max(1,int32(FMath::FloorToDouble((Clock-8*3600.)/86400.))+1);
}
int32 S47NightTally::Seed(int32 Fallback)
{
 // The mind's seed is the save's (S47Hive::Begin: the game's jobSeed, kept in the save as "jobSeed", or s47.alien.HiveSeed): the same
 // after a Continue. A fresh game draws its jobSeed once (FS47FreeformSession::Begin) and saves it; a 0 there is still one fixed seed.
 if(const S47HiveCore::FMind* Mind=S47Hive::LiveMind())if(Mind->Seed!=0)return Mind->Seed;
 const int32 Game=S47Hive::GameSeed();
 return Game!=0?Game:Fallback;
}
float S47NightTally::DrawWith(int32 InSeed,int32 Night,uint32 Salt)
{
 return FMath::Clamp(S47HiveCore::Roll(InSeed,Night,Salt),0.f,.99999f);
}
float S47NightTally::Draw(int32 Night,uint32 Salt,int32 FallbackSeed)
{
 if(!SeededOn())return FMath::FRand(); // (the old path exactly)
 return DrawWith(Seed(FallbackSeed),Night,Salt);
}

// ---------------------------------------------------------------- in progress (pure)

bool S47NightTally::FBook::Keep(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt,double Clock,double HoldSeconds)
{
 const double Until=Clock+FMath::Max(0.,HoldSeconds);
 for(int32 I=Now.Num()-1;I>=0;--I)
 {
  FActive& A=Now[I];
  if(A.Sys!=S||A.What!=What)continue;
  if(A.Night==Night)
  {
   A.Until=FMath::Max(A.Until,Until);A.bExempt|=bExempt;
   return false;
  }
  Now.RemoveAt(I);
 }
 FActive A;A.Sys=S;A.What=What;A.Night=Night;A.Until=Until;A.bExempt=bExempt;
 Now.Add(A);
 return true;
}
bool S47NightTally::FBook::End(S47LoudSlots::ESys S,const FString& What,int32* OutNight)
{
 if(OutNight)*OutNight=0;
 bool bAny=false;
 for(int32 I=Now.Num()-1;I>=0;--I)
  if(Now[I].Sys==S&&Now[I].What==What)
  {
   if(OutNight&&*OutNight==0)*OutNight=Now[I].Night;
   Now.RemoveAt(I);bAny=true;
  }
 return bAny;
}
void S47NightTally::FBook::Lapse(double Clock,int32 Night,TArray<FString>* Out,TArray<FActive>* OutActs)
{
 for(int32 I=Now.Num()-1;I>=0;--I)
 {
  const FActive& A=Now[I];
  if(A.Until>=Clock&&A.Night==Night)continue;
  if(Out)Out->Add(S47NightTallyLocal::NtName(A.Sys,A.What));
  if(OutActs)OutActs->Add(A);
  Now.RemoveAt(I);
 }
}
bool S47NightTally::FBook::Has(S47LoudSlots::ESys S,const FString& What) const
{
 return Now.ContainsByPredicate([S,&What](const FActive& A){return A.Sys==S&&A.What==What;});
}
const S47NightTally::FActive* S47NightTally::FBook::Blocks(S47LoudSlots::ESys S,const FString& What,bool bExempt) const
{
 if(bExempt)return nullptr;
 for(const FActive& A:Now)if(!(A.Sys==S&&A.What==What))return &A;
 return nullptr;
}
double S47NightTally::HoldS(S47LoudSlots::ESys S)
{
 // (game seconds; about 16 a real second: 900 is a real minute) what each system's act usually lasts, a little over
 switch(S)
 {
 case S47LoudSlots::ESys::Dread:return 600.;
 case S47LoudSlots::ESys::Trope:return 900.;
 case S47LoudSlots::ESys::Light:return 1200.;
 case S47LoudSlots::ESys::Craft:return 600.;
 case S47LoudSlots::ESys::Flood:return 300.;
 case S47LoudSlots::ESys::Hook:return 900.;
 case S47LoudSlots::ESys::Glimpse:return 180.;
 case S47LoudSlots::ESys::Cryptid:return 60.;  // (kept each frame while held)
 case S47LoudSlots::ESys::Spine:return 120.;   // (kept while the spine's act holds the ground)
 default:return 600.;
 }
}

// ---------------------------------------------------------------- the game

void S47NightTally::Tick(double Clock)
{
 using namespace S47NightTallyLocal;
 if(!FMath::IsFinite(Clock))return;
 NtClock=Clock;
 S47LoudSlots::Dawn(Clock); // NIGHT-BUDGET-20261203: the night's budget line at dawn
 if(NtLive.Count()==0)return;
 if(!OneTallyOn()){NtLive.Now.Reset();NtRefusedSaid.Reset();return;}
 TArray<FString> Gone;TArray<FActive> Acts;
 const int32 Night=NightOfClock(Clock);
 NtLive.Lapse(Clock,Night,&Gone,&Acts);
 for(const FActive& A:Acts)NtEnded(A.Sys,A.What,A.Night,FMath::Min(A.Until,Clock),TEXT("its time is over"));
 NtLogEnded(Gone,Night,TEXT("its time is over"));
}
void S47NightTally::Keep(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt,double HoldSeconds)
{
 using namespace S47NightTallyLocal;
 if(!OneTallyOn()||Night<=0||NtClock<0||NightOfClock(NtClock)!=Night)return; // (no clock yet, or asked for another night: nothing is in progress)
 if(NtLive.Count()>0)
 {
  TArray<FString> Gone;TArray<FActive> Acts;
  NtLive.Lapse(NtClock,Night,&Gone,&Acts);
  for(const FActive& A:Acts)NtEnded(A.Sys,A.What,A.Night,FMath::Min(A.Until,NtClock),TEXT("its time is over"));
  NtLogEnded(Gone,Night,TEXT("its time is over"));
 }
 if(NtLive.Keep(S,Night,What,bExempt,NtClock,HoldSeconds))
 {
  if(NtEvents.Num()&&NtEvents[0].Night!=Night)NtEvents.Reset(); // (a new night: last night's list goes)
  FEvent E;E.Sys=S;E.What=What;E.Night=Night;E.Start=NtClock;E.bExempt=bExempt;NtEvents.Add(E);
  UE_LOG(LogTemp,Display,TEXT("S47: tally: night %d start %s%s (%d in progress)"),Night,*NtName(S,What),bExempt?TEXT(", exempt"):TEXT(""),NtLive.Count());
 }
}
void S47NightTally::Begin(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt){Keep(S,Night,What,bExempt,HoldS(S));}
void S47NightTally::NoteLureGaze(int32 Night,const FString& What,const FString& Subject)
{
 using namespace S47NightTallyLocal;
 if(!What.StartsWith(TEXT("lure_"))||!Subject.StartsWith(TEXT("lure:"))||Subject.Len()<=5)return;
 for(int32 I=NtEvents.Num()-1;I>=0;--I)
 {
  FEvent& E=NtEvents[I];
  if(E.Sys!=S47LoudSlots::ESys::Hook||E.Night!=Night||E.What!=What||E.End>=0.)continue;
  if(E.GazeId.IsEmpty())E.GazeId=Subject;
  return;
 }
}
void S47NightTally::End(S47LoudSlots::ESys S,const FString& What,const TCHAR* Why)
{
 using namespace S47NightTallyLocal;
 int32 EndedNight=0;
 if(!NtLive.End(S,What,&EndedNight))return;
 const int32 Night=EndedNight>0?EndedNight:(NtClock>=0?NightOfClock(NtClock):0);
 NtEnded(S,What,Night,NtClock,Why);
 TArray<FString> Gone;Gone.Add(NtName(S,What));
 NtLogEnded(Gone,Night,Why?Why:TEXT("over"));
}
bool S47NightTally::Stacks(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What)
{
 using namespace S47NightTallyLocal;
 if(!OneTallyOn()||bExempt||NightHour<0||Night<=0||NtLive.Count()==0)return false;
 if(NtClock>=0)
 {
  TArray<FString> Gone;TArray<FActive> Acts;
  NtLive.Lapse(NtClock,NightOfClock(NtClock),&Gone,&Acts);
  for(const FActive& A:Acts)NtEnded(A.Sys,A.What,A.Night,FMath::Min(A.Until,NtClock),TEXT("its time is over"));
  NtLogEnded(Gone,Night,TEXT("its time is over"));
 }
 const FActive* B=NtLive.Blocks(S,What,bExempt);
 if(!B||B->Night!=Night)return false;
 const FString Said=FString::Printf(TEXT("%d:%s"),Night,*NtName(S,What));
 if(!NtRefusedSaid.Contains(Said))
 {
  NtRefusedSaid.Add(Said);
  UE_LOG(LogTemp,Display,TEXT("S47: tally: night %d refused %s: %s in progress (%d in progress, no stacking)"),Night,*NtName(S,What),*NtName(B->Sys,B->What),NtLive.Count());
 }
 return true;
}
bool S47NightTally::Blocking(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What)
{
 using namespace S47NightTallyLocal;
 if(!OneTallyOn()||bExempt||NightHour<0||Night<=0||NtLive.Count()==0)return false;
 for(const FActive& A:NtLive.Now)
  if(!(A.Sys==S&&A.What==What)&&A.Night==Night&&(NtClock<0||A.Until>=NtClock))return true;
 return false;
}
int32 S47NightTally::Active(){return OneTallyOn()?S47NightTallyLocal::NtLive.Count():0;}
bool S47NightTally::Busy(){return Active()>0;}
bool S47NightTally::BusyNonLight()
{
 using namespace S47NightTallyLocal;
 if(!OneTallyOn())return false;
 for(const FActive& A:NtLive.Now)if(A.Sys!=S47LoudSlots::ESys::Light)return true;
 return false;
}
bool S47NightTally::Owns(S47LoudSlots::ESys S,const FString& What){return OneTallyOn()&&S47NightTallyLocal::NtLive.Has(S,What);}
FString S47NightTally::ActiveText()
{
 using namespace S47NightTallyLocal;
 TArray<FString> Names;
 for(const FActive& A:NtLive.Now)Names.Add(NtName(A.Sys,A.What));
 return FString::Join(Names,TEXT(", "));
}
void S47NightTally::Reset()
{
 using namespace S47NightTallyLocal;
 NtLive=FBook();NtRefusedSaid.Reset();NtClock=-1;NtEvents.Reset();
}
const TArray<S47NightTally::FEvent>& S47NightTally::Events(){return S47NightTallyLocal::NtEvents;}
double S47NightTally::Now(){return S47NightTallyLocal::NtClock;}

// ---------------------------------------------------------------- the self-test (pure, bounded)

bool S47NightTally::SelfTest(TArray<FString>& Lines)
{
 using S47LoudSlots::ESys;
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s night tally: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 // 1. the spine counts in the night's budget: exempt, never refused, and it takes the night's one slot from what is not
 {
  S47LoudSlots::FNight N;ESys Order[S47LoudSlots::SysN];S47LoudSlots::OrderFor(S47HiveCore::TWatchFar,Order);
  N.Begin(10,S47LoudSlots::Slots(10),Order,false);
  N.TookOwn(ESys::Spine,TEXT("lead_row"));N.TookOwn(ESys::Spine,TEXT("drone10"));
  const bool bSpine=N.Used==1&&N.Exempt==1&&N.SlotsN==2&&N.Had(ESys::Spine,TEXT("drone10"))&&N.Had(ESys::Spine,TEXT("lead_row"));
  const bool bShared=N.TookShared(ESys::Cryptid,TEXT("figure_near"))&&N.Used==1; // (the same act as a cryptid scene: one claim)
  const bool bHiveKeeps=N.Claim(ESys::Trope,TEXT("pacer"),23.,false)&&N.Used==2&&!N.May(ESys::Light,TEXT("farm_lights"),23.5,false);
  const bool bOthersOut=bShared&&bHiveKeeps;
  const bool bExemptStill=N.Claim(ESys::Cryptid,TEXT("M"),23.,true)&&N.Used==3;
  N.Begin(10,S47LoudSlots::Slots(10),Order,false); // (the night begun again: the spine's extra slot stays)
  S47LoudSlots::FNight Back;Back.Load(N.Save());
  const bool bSaved=N.SlotsN==2&&Back.Had(ESys::Spine,TEXT("drone10"))&&Back.Used==3&&Back.Exempt==2&&Back.SlotsN==2;
  S47LoudSlots::FNight Case;Case.Begin(12,1,Order,true);Case.TookOwn(ESys::Spine,TEXT("lead_row"));
  const bool bCaseShares=Case.Used==1&&Case.SlotsN==1&&Case.Had(ESys::Spine,TEXT("lead_row")); // (a week case's night: the spine shares its own)
  bool bNames=FCString::Strcmp(S47LoudSlots::SysName(ESys::Spine),TEXT("spine"))==0;
  // every order holds every system once, the spine among them
  for(uint8 T=0;T<8&&bNames;++T)
  {
   ESys O[S47LoudSlots::SysN];S47LoudSlots::OrderFor(T,O);
   uint32 Seen=0;for(const ESys S:O)Seen|=1u<<uint32(S);
   bNames&=Seen==(1u<<uint32(S47LoudSlots::SysN))-1u;
  }
  // an older save's book (eight systems, no spine) loads, its spine free
  S47J::FObj Old=N.Save();
  {TArray<double> R8,P8;for(int32 I=0;I<8;++I){R8.Add(double(I));P8.Add(-1.);}S47J::Set(Old,TEXT("rank"),R8);S47J::Set(Old,TEXT("expect"),P8);}
  S47LoudSlots::FNight Older;Older.Load(Old);
  const bool bOlder=Older.Night==10&&Older.Rank[int32(ESys::Spine)]==uint8(ESys::Spine)&&!Older.bExpect[int32(ESys::Spine)];
  Check(bSpine&&bOthersOut&&bExemptStill&&bCaseShares,TEXT("the spine is the night's own act: all its claims one counted exempt claim and one slot more, so the Hive keeps its slot; the same act as a cryptid scene shares it; on a week case's night it shares the case's own"));
  Check(bSaved&&bNames&&bOlder,TEXT("the spine's claim survives a save; every order has all nine systems once; an older save's eight-system book loads"));
 }
 // 2. in progress: no stacking; exempt never refused; it ends or lapses, then the next may start
 {
  FBook B;
  const double C=(12-1)*86400.+23.*3600.;
  const bool bStart=B.Keep(ESys::Trope,12,TEXT("pacer"),false,C,HoldS(ESys::Trope))&&B.Count()==1;
  const bool bSelf=B.Blocks(ESys::Trope,TEXT("pacer"),false)==nullptr;
  const FActive* By=B.Blocks(ESys::Light,TEXT("farm_lights"),false);
  const bool bRefused=By&&By->Sys==ESys::Trope;
  const bool bExempt=B.Blocks(ESys::Spine,TEXT("drone10"),true)==nullptr;
  const bool bKeep=!B.Keep(ESys::Trope,12,TEXT("pacer"),false,C+10.,HoldS(ESys::Trope))&&B.Count()==1;
  B.Lapse(C+HoldS(ESys::Trope)-1.,12);
  const bool bStill=B.Count()==1;
  B.Lapse(C+HoldS(ESys::Trope)+11.,12);
  const bool bLapsed=B.Count()==0&&B.Blocks(ESys::Light,TEXT("farm_lights"),false)==nullptr;
  B.Keep(ESys::Cryptid,12,TEXT("M"),true,C,60.);B.End(ESys::Cryptid,TEXT("M"));
  const bool bEnded=B.Count()==0;
  B.Keep(ESys::Dread,12,TEXT("WrongCall"),false,C,600.);B.Lapse(C+1.,13);
  const bool bNewNight=B.Count()==0;
  Check(bStart&&bSelf&&bRefused&&bExempt&&bKeep,TEXT("one loud act in progress refuses another (not itself); an exempt one is never refused; kept, it is counted once"));
  Check(bStill&&bLapsed&&bEnded&&bNewNight,TEXT("in progress until its time, its end or the next night; then the next may start"));
 }
 // 3. the live path through the loud slots: a stacking refusal, exempt through it, and the switch 0 gives the old path
 // The HUD's legacy suite holds Agenda off. Scope the live fixture to this section.
 const bool bHiveAtEntry=S47Hive::On();
 {
  const S47AlienAgenda::FTestHold WithAgenda(1);
  const S47Hive::FTestHold WithHive(1);
  using namespace S47NightTallyLocal;
  const FBook WasBook=NtLive;const double WasClock=NtClock;const TArray<FString> WasSaid=NtRefusedSaid;
  const TArray<FEvent> WasEvents=NtEvents;
  S47LoudSlots::SetForTest(1);SetForTest(1,-1);
  NtLive=FBook();NtRefusedSaid.Reset();
  const int32 Night=22; // (three slots: the budget itself never says no here)
  const S47LoudSlots::FNight WasLoud=S47LoudSlots::SwapForTest(S47LoudSlots::FNight());
  Tick((Night-1)*86400.+23.*3600.);
  Keep(ESys::Trope,Night,TEXT("pacer"),false,HoldS(ESys::Trope));
  const bool bBusy=Busy()&&BusyNonLight()&&Owns(ESys::Trope,TEXT("pacer"))&&Active()==1;
  const bool bStack=Blocking(ESys::Light,Night,23.1,false,TEXT("farm_lights_test"))&&Stacks(ESys::Light,Night,23.1,false,TEXT("farm_lights_test"));
  const bool bPlanAsk=!Stacks(ESys::Light,Night,-1.,false,TEXT("farm_lights_test")); // (a plan's ask, no hour: never refused for it)
  const bool bExemptPass=!Stacks(ESys::Spine,Night,23.1,true,TEXT("drone_test"));
  End(ESys::Trope,TEXT("pacer"),TEXT("test_done"));
  Keep(ESys::Light,Night,TEXT("farm_lights"),false,HoldS(ESys::Light));
  const bool bLightOnlyBusy=Busy()&&!BusyNonLight()&&Owns(ESys::Light,TEXT("farm_lights"));
  End(ESys::Light,TEXT("farm_lights"),TEXT("test_done"));
  SetForTest(0,-1);
  const bool bOff=!Stacks(ESys::Light,Night,23.1,false,TEXT("farm_lights_test"))&&!Busy()&&!BusyNonLight()&&Active()==0;
  S47LoudSlots::FNight WindowBook;WindowBook.Begin(24,1,nullptr,false);
  S47LoudSlots::SwapForTest(WindowBook);
  SetForTest(1,-1);NtLive=FBook();NtEvents.Reset();
  Tick(23*86400.+23.5*3600.);
  S47LoudSlots::Took(ESys::Dread,24,false,TEXT("NightOperator"),true);
  const bool bWindowHeld=Busy()&&Blocking(ESys::Light,24,23.5,false,TEXT("town_lights"));
  S47LoudSlots::Untake(ESys::Dread,24,TEXT("NightOperator"));
  const bool bWindowReleased=!Busy()&&!Blocking(ESys::Light,24,23.5,false,TEXT("town_lights"))
   &&NtEvents.Num()==1&&NtEvents[0].End==NtClock;
  const FString Lure=TEXT("lure_carrier_n24"),Subject=TEXT("lure:barn_yard");
  Keep(ESys::Hook,24,Lure,false,180.);
  NoteLureGaze(23,Lure,Subject);NoteLureGaze(24,TEXT("lure_report_n24"),Subject);
  NoteLureGaze(24,Lure,TEXT("lure:"));
  const bool bBlank=NtEvents.Num()==2&&NtEvents.Last().GazeId.IsEmpty();
  NoteLureGaze(24,Lure,Subject);NoteLureGaze(24,Lure,TEXT("lure:gate_west"));
  End(ESys::Hook,Lure,TEXT("seen"));
  Keep(ESys::Light,24,Lure,false,180.);
  NoteLureGaze(24,Lure,Subject);
  End(ESys::Light,Lure,TEXT("test_done"));
  Keep(ESys::Hook,24,TEXT("lure_report_n24"),false,180.);
  End(ESys::Hook,TEXT("lure_report_n24"),TEXT("its slot was given back"));
  NoteLureGaze(24,TEXT("lure_report_n24"),Subject);
  Check(bBlank&&NtEvents.Num()==4&&NtEvents[1].GazeId==Subject&&NtEvents[2].GazeId.IsEmpty()
    &&NtEvents[3].GazeId.IsEmpty()&&!Busy(),TEXT("F10 joins a presented lure once, only to its open hook on the same night"));
  S47LoudSlots::SwapForTest(WasLoud);
  SetForTest(-1,-1);S47LoudSlots::SetForTest(-1);
  NtLive=WasBook;NtClock=WasClock;NtRefusedSaid=WasSaid;NtEvents=WasEvents;
  Check(bWindowHeld&&bWindowReleased,TEXT("the window's temporary slot keeps other acts back while up; a miss ends the actual tally entry and unblocks the next act immediately"));
  Check(bBusy&&bLightOnlyBusy&&bStack&&bPlanAsk&&bExemptPass,TEXT("live: while a loud act is in progress the next live ask is refused (a plan's ask is not), an exempt one passes, Busy()/BusyNonLight()/Owns() say so"));
  Check(bOff,TEXT("s47.night.OneTally 0: nothing refused for stacking, nothing in progress (as before)"));
 }
 Check(S47Hive::On()==bHiveAtEntry,TEXT("live tally fixture restores the surrounding Hive setting"));
 // 4. seeded draws: the same seed, night and salt give the same choice; nights and salts vary it
 {
  bool bSame=true;int32 FarmFirst=0,Differs=0,SaltDiffers=0;
  for(int32 Sd=1;Sd<=50;++Sd)
   for(int32 Night=1;Night<=30;++Night)
   {
    const float A=DrawWith(Sd,Night,SaltDirLights),B2=DrawWith(Sd,Night,SaltDirLights);
    bSame&=A==B2&&A>=0.f&&A<1.f;
    FarmFirst+=A<.5f?1:0;
    if(Night>1&&(A<.5f)!=(DrawWith(Sd,Night-1,SaltDirLights)<.5f))++Differs;
    if((A<.5f)!=(DrawWith(Sd,Night,SaltDirCarLight)<.5f))++SaltDiffers;
   }
  // a Continue: the mind comes back with the same seed (S47HiveCore::Reset from the save's seed): the same draw
  S47HiveCore::FMind Mind,Again;S47HiveCore::Reset(Mind,4711);S47HiveCore::Reset(Again,4711);
  const bool bContinue=DrawWith(Mind.Seed,17,SaltOf(SaltDirMinor,3))==DrawWith(Again.Seed,17,SaltOf(SaltDirMinor,3))&&SaltOf(SaltNightEvent,1)!=SaltOf(SaltNightEvent,2);
  Check(bSame&&bContinue,TEXT("seeded: the same seed, night and salt always give the same draw (a Continue gives the same night)"));
  Check(FarmFirst>500&&FarmFirst<1000&&Differs>300&&SaltDiffers>400,FString::Printf(TEXT("seeded: farm or town is about even (%d of 1500 farm first), it varies across nights (%d changes) and between salts (%d)"),FarmFirst,Differs,SaltDiffers));
  SetForTest(-1,0);
  bool bOld=true;for(int32 I=0;I<8;++I){const float F=Draw(5,SaltDirLights,7);bOld&=F>=0.f&&F<=1.f;}
  SetForTest(-1,-1);
  Check(bOld,TEXT("s47.night.Seeded 0: FMath's random, as before"));
 }
 return bOk;
}
