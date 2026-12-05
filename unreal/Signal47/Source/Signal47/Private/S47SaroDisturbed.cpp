#include "S47SaroDisturbed.h"
#include "S47Attention.h"
#include "S47Freeform.h"
#include "S47IndoorDread.h"
#include "S47Main.h"
#include "S47SaroMoved.h"
#include "S47NightTally.h"
#include "S47Flashlight.h"
#include "HAL/IConsoleManager.h"

// HORROR-IDEAS-20261106-11 (S47SaroDisturbed.h): SARO found disturbed the night after a visit, and what it costs.
static TAutoConsoleVariable<int32> CVarHorrorDisturbed(TEXT("s47.horror.Disturbed"),1,TEXT("HORROR-IDEAS-11: after a visit at SARO, the next time you come back or wake there a room is not as you left it (a console chair turned, the hall's drawer open, a short track of bare prints in the dust to the console), never while you look, never before night 4, never two nights running, every few nights rising in weeks 3-4; put back by the next evening. Noticed: a creak, a notebook line every time, a little more of their attention. 1 on, 0 the d181 behaviour (s47.horror.Moved alone)."),ECVF_Default);

static TAutoConsoleVariable<int32> CVarDreadLampUsed(TEXT("s47.dread.LampUsed"),1,TEXT("N-33: waking from a rest at the station from week 2, the night of a visit at SARO or a taking or the next, at most once a week and never two nights running, the flashlight is on in your hand at 18 % and no toast says it sat on the charger. 0: as before (the charger, full, off, the toast)."),ECVF_Default);

static TAutoConsoleVariable<int32> CVarBodyWakeAtMinute(TEXT("s47.body.WakeAtMinute"),1,TEXT("N-82: the night after a taking, a rest at the station or on the cot ends without warning 150 game-seconds (about 8 real) before the minute you were taken, so the echo lands instead of being slept through. 0: as before (the echo is lost if you sleep through it)."),ECVF_Default);

static TAutoConsoleVariable<int32> CVarBodySleepWalk(TEXT("s47.body.SleepWalk"),1,TEXT("N-86: once per taking, one of the three nights after it, from week 2, a rest at the station is broken between 02:30 and 04:00: you stand inside the visitor entrance facing out, the lamp off, and your own bare prints run back from the door; they stand till the next evening. Never in the rest the echo wake (s47.body.WakeAtMinute) or the used lamp (s47.dread.LampUsed) comes. 0: as before."),ECVF_Default);

namespace S47SaroDisturbed
{
bool SleepWalkOn(){return CVarBodySleepWalk.GetValueOnAnyThread()!=0;}
double SleepWalkDue(int32 Seed,int32 Night,int32 TakenOn,int32 Week,int32 LastWalkNight)
{
 if(!SleepWalkOn()||TakenOn<1||Night<TakenOn+1||Night>TakenOn+3||Week<2||LastWalkNight>TakenOn)return -1.;
 return SleepWalkFromS+(SleepWalkUntilS-SleepWalkFromS)*FMath::Clamp(double(S47NightTally::DrawWith(Seed,Night,SaltSleepWalk)),0.,.999);
}
bool EchoWakeOn(){return CVarBodyWakeAtMinute.GetValueOnAnyThread()!=0;}
double EchoWakeAt(double EchoAt,double From,double Until,bool bRestOk)
{
 if(!EchoWakeOn()||!bRestOk||!FMath::IsFinite(EchoAt)||!FMath::IsFinite(From)||!FMath::IsFinite(Until)||EchoAt<=0)return -1.;
 const double W=EchoAt-EchoLead;
 return W>From&&W<Until?W:-1.;
}
bool LampUsedOn(){return CVarDreadLampUsed.GetValueOnAnyThread()!=0;}
bool LampUsedMay(int32 Night,int32 VisitNight,int32 Last)
{
 if(FS47SaroMoved::WeekOf(Night)<2||VisitNight<1||Night<VisitNight||Night>VisitNight+1)return false;
 return Last<=0||(Night>Last+1&&FS47SaroMoved::WeekOf(Last)!=FS47SaroMoved::WeekOf(Night));
}
bool LampUsedDue(int32 Seed,int32 Night,int32 VisitNight,int32 Last,int32 Slot)
{
 return LampUsedMay(Night,VisitNight,Last)&&S47NightTally::DrawWith(Seed,Night,S47NightTally::SaltOf(SaltLampUsed,Slot))<LampUsedChance;
}
bool On(){return CVarHorrorDisturbed.GetValueOnAnyThread()!=0;}

int32 GapFor(int32 Week){return Week<=2?4:Week==3?3:2;}
double ChanceFor(int32 Week){return Week<=1?.5:Week==2?.6:Week==3?.75:.9;}
bool NotTwiceRunning(int32 N,int32 Last){return Last<=0||N>Last+1;}
bool AnyMay(int32 N,int32 Last){return N>=FirstNight&&NotTwiceRunning(N,Last);}
bool MayAfter(int32 N,int32 Last){return AnyMay(N,Last)&&(Last<=0||N-Last>=GapFor(FS47SaroMoved::WeekOf(N)));}
bool After(int32 Seed,int32 VisitNight,int32 N,int32 Last)
{
 if(VisitNight<1||N<VisitNight||N>VisitNight+1||!MayAfter(N,Last))return false;
 // one draw per visit (by its night), so the night it is laid on does not draw again
 return FS47SaroMoved::Roll(Seed,VisitNight,21)<ChanceFor(FS47SaroMoved::WeekOf(N));
}
int32 LastOf(const TArray<int32>& Nights){int32 L=0;for(const int32 X:Nights)L=FMath::Max(L,X);return L;}
double RestoreAt(double Placed)
{
 const double Day=86400.,Up=Placed+MinHoursUp*3600.;
 double At=FMath::FloorToDouble(FMath::Max(0.,Placed)/Day)*Day+RestoreHour*3600.;
 while(At<Up)At+=Day;
 return At;
}
FString NoteKey(int32 N){return FString::Printf(TEXT("saro_disturbed_d%d"),N);}

FString DevNow(US47Main* M)
{
 if(!M||!M->Freeform||!M->Freeform->IndoorDread||!M->Freeform->IndoorDread->Moved())return TEXT("Freeform only");
 return M->Freeform->IndoorDread->Moved()->DevDisturb();
}

bool SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s saro disturbed: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The worst case: a visit at SARO every night of five weeks, each laid the night it came.
 constexpr int32 Games=400;
 int32 Most[6]={0,0,0,0,0,0};double Sum[6]={0,0,0,0,0,0};bool bEarly=false,bRunning=false,bGap=true;
 for(int32 G=0;G<Games;++G)
 {
  const int32 Seed=G*7919+29;TArray<int32> Nights;int32 Per[6]={0,0,0,0,0,0};
  for(int32 N=1;N<=35;++N)
  {
   const int32 Last=LastOf(Nights);
   if(!After(Seed,N,N,Last))continue;
   bEarly|=N<FirstNight;bRunning|=Last>0&&N==Last+1;
   bGap&=Last<=0||N-Last>=GapFor(FS47SaroMoved::WeekOf(N));
   Nights.Add(N);++Per[FMath::Min(FS47SaroMoved::WeekOf(N),5)];
  }
  for(int32 W=1;W<=5;++W){Most[W]=FMath::Max(Most[W],Per[W]);Sum[W]+=Per[W];}
 }
 Check(!bEarly,TEXT("never before night 4"));
 Check(!bRunning,TEXT("never two nights running"));
 Check(bGap,TEXT("after a visit at least 4 nights apart in weeks 1-2, 3 in week 3, 2 from week 4"));
 Check(Most[1]<=1&&Most[2]<=2&&Most[3]<=3&&Most[4]<=4,FString::Printf(TEXT("at most 1, 2, 3, 4 in weeks 1 to 4 even with a visit every night (most %d %d %d %d)"),Most[1],Most[2],Most[3],Most[4]));
 const double A1=Sum[1]/Games,A2=Sum[2]/Games,A3=Sum[3]/Games,A4=Sum[4]/Games;
 Check(A2>A1&&A3>A2&&A4>A3,FString::Printf(TEXT("rising week by week, most in weeks 3-4 (on average %.2f %.2f %.2f %.2f)"),A1,A2,A3,A4));
 // Owed for the visit's night and the next only; the next night's draw is the visit's own.
 {
  int32 Seed=1;while(Seed<5000&&!After(Seed,20,20,0))++Seed;
  Check(Seed<5000&&After(Seed,20,21,0)&&!After(Seed,20,22,0)&&!After(Seed,20,19,0),TEXT("a visit's one is owed that night and the next, no later, and draws once"));
  Check(!After(Seed,20,21,20)&&!MayAfter(9,8)&&MayAfter(12,8)&&!MayAfter(10,8)&&MayAfter(24,22)&&!AnyMay(3,0)&&AnyMay(4,0)&&!AnyMay(6,5)&&AnyMay(7,5),
   TEXT("the gaps hold whichever way the last one came (a room left, or a visit)"));
 }
 // Put back by the next evening.
 {
  const double D=86400.,H=3600.;
  const double Night5At3=4*D+27*H; // night 5, 03:00 on day 6
  Check(FMath::IsNearlyEqual(RestoreAt(Night5At3),5*D+18*H)&&FMath::IsNearlyEqual(RestoreAt(5*D+10*H),5*D+18*H)&&FMath::IsNearlyEqual(RestoreAt(5*D+14*H),6*D+18*H)
   &&FMath::IsNearlyEqual(RestoreAt(5*D+20*H),6*D+18*H),TEXT("put back at the first 18:00 at least six hours on"));
 }
 Check(NoteKey(9)==TEXT("saro_disturbed_d9")&&NoteKey(9)!=NoteKey(10),TEXT("one notebook line a night it is noticed"));
 Check(AttentionPoints>0&&AttentionPoints<FS47Attention::WarnAt,TEXT("the attention it adds is small (below the first warning's 18 on its own)"));
 // N-33 lamp used: seeded, never before week 2, never two nights running, at most once a week, never dead.
 {
  bool bLEarly=false,bLRun=false,bLWeek=false,bLSeed=true;int32 LTotal=0;
  for(int32 G=0;G<400;++G)
  {
   const int32 LSeed=G*7919+31;int32 Last=0;int32 LPer[6]={0,0,0,0,0,0};
   for(int32 N=1;N<=35;++N)
   {
    const bool D=LampUsedDue(LSeed,N,N,Last,N%48);
    bLSeed&=D==LampUsedDue(LSeed,N,N,Last,N%48);
    if(!D)continue;
    bLEarly|=N<8;bLRun|=Last>0&&N==Last+1;++LTotal;
    bLWeek|=++LPer[FMath::Min(FS47SaroMoved::WeekOf(N),5)]>1;Last=N;
   }
  }
  Check(!bLEarly&&!bLRun&&!bLWeek&&bLSeed,TEXT("lamp used: seeded, never before night 8, never two nights running, at most once a week"));
  Check(LTotal>0&&!LampUsedMay(10,0,0)&&LampUsedMay(10,10,0)&&LampUsedMay(10,9,0)&&!LampUsedMay(10,8,0)&&!LampUsedMay(10,10,9)&&!LampUsedMay(10,10,8)&&LampUsedMay(15,15,10),
   TEXT("lamp used: only the night of a visit or the next, a week apart"));
  Check(LampUsedLevel>0&&LampUsedLevel<FS47Flashlight::LowLevel,TEXT("lamp used: low but never dead, just under LowLevel"));
 }
 // N-82 echo wake (checked with the switch on; off, it gives -1 everywhere by design)
 if(EchoWakeOn())
 {
  const double Min=3*3600.+12*60.;
  Check(FMath::IsNearlyEqual(EchoWakeAt(Min,Min-3600,Min+3600,true),Min-EchoLead),TEXT("echo wake: inside the rest it is EchoAt-150"));
  Check(EchoWakeAt(Min,Min-3600,Min-200,true)<0&&EchoWakeAt(Min,Min+60,Min+3600,true)<0&&EchoWakeAt(Min,Min-100,Min+3600,true)<0,TEXT("echo wake: outside the rest it is -1"));
  Check(EchoWakeAt(Min,Min-3600,Min+3600,false)<0&&EchoWakeAt(-1,Min-3600,Min+3600,true)<0,TEXT("echo wake: the motel and no echo owed give -1"));
 }
 // N-86 sleepwalk (named parts; with the switch at 0 every part is -1 by design, checked as such)
 if(SleepWalkOn())
 {
  bool bWindow=true,bSeeded=true;int32 Differ=0;double First=-1;
  for(int32 S=1;S<=200;++S)for(int32 D=1;D<=3;++D)
  {
   const int32 Seed=S*7919+11,N=12+D;
   const double W=SleepWalkDue(Seed,N,12,2,0);
   bWindow&=W>=SleepWalkFromS&&W<SleepWalkUntilS;
   bSeeded&=W==SleepWalkDue(Seed,N,12,2,0);
   if(First<0)First=W;else Differ+=W!=First;
  }
  Check(bWindow&&bSeeded&&Differ>100,TEXT("sleepwalk: the wake always 02:30 to 04:00, the same for a seed and night, spread over seeds"));
  Check(SleepWalkDue(5,13,12,2,0)>=0&&SleepWalkDue(5,15,12,3,0)>=0&&SleepWalkDue(5,12,12,2,0)<0&&SleepWalkDue(5,16,12,3,0)<0&&SleepWalkDue(5,10,0,2,0)<0,
   TEXT("sleepwalk: only nights +1 to +3 after a taking"));
  Check(SleepWalkDue(5,6,5,1,0)<0&&SleepWalkDue(5,9,8,2,0)>=0,TEXT("sleepwalk: from week 2"));
  Check(SleepWalkDue(5,14,12,2,13)<0&&SleepWalkDue(5,14,12,2,12)>=0&&SleepWalkDue(5,20,19,3,13)>=0,TEXT("sleepwalk: once per taking, a new taking may again"));
 }
 else Check(SleepWalkDue(5,13,12,2,0)<0&&SleepWalkDue(5,9,8,2,0)<0,TEXT("sleepwalk: the switch at 0 never"));
 return OK;
}
}
