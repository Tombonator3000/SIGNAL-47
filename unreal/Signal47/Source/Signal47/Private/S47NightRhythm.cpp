#include "S47NightRhythm.h"
#include "HAL/IConsoleManager.h"

// HORROR-MORE-20261130 (Docs/Research/Gameplay/SKREKK_FREKVENS_FOTO_SNIK_2026-11-30.md, port 5)
static TAutoConsoleVariable<int32> CVarHorrorCalm(TEXT("s47.horror.Calm"),1,TEXT("HORROR-MORE-20261130 (port 5, Tom 30 Nov: too boring, more aliens): fewer calm nights: the seed's roll makes a night calm at .15 falling to .10 with the nights (was .3 to .15); still never two running, none before night 3, never a fixed big night. 0 = as before."),ECVF_Default);
bool FS47NightRhythm::FewerCalm(){return CVarHorrorCalm.GetValueOnAnyThread()!=0;}

bool FS47NightRhythm::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s night rhythm: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 double Early=0,Late=0;int32 Quiets=0,Runs=0,Nights=0,Faults=0,Reserve=0,FaultRuns=0,Days=0,Taken=0;bool bBounds=true,bStable=true,bHoursRight=true;
 for(int32 Seed:{0,1,47,-1,MAX_int32,123456,987654,31337})
 {
  for(int32 Night=1;Night<=120;++Night)
  {
   const double S=StartHour(Seed,Night);
   bBounds&=S>=EarliestHour&&S>=S47NightTiers::FullClockHour(Night)&&S<=LatestHour;bStable&=S==StartHour(Seed,Night);
   if(Night<=3)Late+=S;if(Night>=22&&Night<=24)Early+=S;
   Taken+=StartHour(Seed,Night,3)<=S?1:0;
   ++Nights;const bool Q=Quiet(Seed,Night);Quiets+=Q?1:0;Runs+=Q&&Quiet(Seed,Night-1)?1:0;
   bHoursRight&=!BodyHours(Seed,Night,.5)&&!BodyHours(Seed,Night,6.)&&!BodyHours(Seed,Night,20.)&&!BodyHours(Seed,Night,S-.01)&&BodyHours(Seed,Night,S+.01)==!Q;
   ++Days;const bool F=FaultDay(Seed,Night,false);Faults+=F?1:0;Reserve+=FaultDay(Seed,Night,true)?1:0;FaultRuns+=F&&FaultDay(Seed,Night-1,false)?1:0;
   bBounds&=FaultHour(Seed,Night)>=10&&FaultHour(Seed,Night)<=16;
  }
  bBounds&=!Quiet(Seed,1)&&!Quiet(Seed,2)&&!FaultDay(Seed,1,false)&&!FaultDay(Seed,1,true);
 }
 Check(bBounds,TEXT("bodies start between the full tier's hour (02:00, 01:00 in the fourth week) and 03:00, faults from ten until four, the first nights are never calm and the first day has no fault"));
 Check(bStable,TEXT("the same game and night always gives the same hour"));
 Check(Late/24>2.3&&Early/24<1.75,TEXT("the start comes earlier as the nights go on (the first nights against the fourth week's)"));
 Check(Taken==Nights,TEXT("those who have been taken are never come for later"));
 Check(bHoursRight,TEXT("body hours follow the night's own start, and end at six"));
 Check(Runs==0&&Quiets>Nights/20&&Quiets<Nights/3,TEXT("some nights are calm, never two running"));
 // HORROR-MORE-20261130 (s47.horror.Calm): with fewer calm nights still some, never two running, none on the first two; the old share
 // higher at every night; the live rule the switch's.
 {
  int32 Few=0,Many=0,FewRuns=0,All=0;bool bLower=true,bFirst=true;
  for(int32 Seed=1;Seed<=500;++Seed)for(int32 Night=1;Night<=30;++Night)
  {
   ++All;
   const bool Q=RawQuietWith(true,Seed,Night)&&!RawQuietWith(true,Seed,Night-1),Qo=RawQuietWith(false,Seed,Night)&&!RawQuietWith(false,Seed,Night-1);
   Few+=Q?1:0;Many+=Qo?1:0;FewRuns+=Q&&RawQuietWith(true,Seed,Night-1)?1:0;
   bLower&=QuietShareWith(true,Night)<QuietShareWith(false,Night)&&QuietShareWith(true,Night)>=.1-1e-9;
   bFirst&=Night>=3||(!RawQuietWith(true,Seed,Night)&&!RawQuietWith(false,Seed,Night));
  }
  Check(bLower&&bFirst&&FewRuns==0&&Few>All/20&&Few<Many&&QuietShare(9)==QuietShareWith(FewerCalm(),9)&&FMath::IsNearlyEqual(QuietShareWith(false,1),.3)&&FMath::IsNearlyEqual(QuietShareWith(true,1),.15),
   *FString::Printf(TEXT("HORROR-MORE Calm: fewer calm nights (%d of %d over 500 games, was %d), never two running, none before night 3 (s47.horror.Calm %d)"),Few,All,Many,FewerCalm()?1:0));
 }
 Check(FaultRuns==0&&Faults>Days/6&&Faults<Days/2&&Reserve<Faults,TEXT("array faults fall on uneven days, and the relay reserve makes them rarer"));
 Check(VisitChance(1)<VisitChance(9)&&FieldChance(1)<FieldChance(9)&&Threat(1)<Threat(9),TEXT("every chance grows with the nights"));
 return OK;
}
