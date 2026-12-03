// LOUD-SLOTS-20261203: one shared loud budget a night (see the header).
#include "S47LoudSlots.h"
#include "HAL/IConsoleManager.h"
#include "S47Hive.h"
#include "S47HiveCore.h"

namespace S47LoudSlotsLocal
{
 TAutoConsoleVariable<int32> LsCvOn(TEXT("s47.hive.LoudSlots"),1,TEXT("LOUD-SLOTS-20261203 (horror critique 3, change 10): 1 one shared budget a night for everything loud (the dread ledger's beats, the tropes' events, the light act, the weekly close craft and the window flood, a cryptid's early night, the lure's hook act, the tall one at the PC screen): week 1 one, week 2 one, week 3 two, week 4 three; 28 and 29 two and 30 one with the story's own act counted. Must-land ledger beats, week cases, big nights, the fixed story nights and the craft's make-up night count but are never refused; after them the Hive's plan order holds slots until 02:30. Quiet things (ambience, the mark's small channels, the Omen) never ask. 0: as before (every claim granted)."));
 int32 LsForce=-1;
 S47LoudSlots::FNight LsLive;
 FString LsKey(S47LoudSlots::ESys S,const FString& What){return FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(S),*What);}
 // (the self-test's dice: an integer hash, no engine random)
 float LsRoll(uint32 Seed,uint32 Night,uint32 Salt)
 {
  uint32 H=Seed*0x9E3779B1u^(Night+0x7F4A7C15u)*0x85EBCA77u^Salt*0xC2B2AE3Du;
  H^=H>>15;H*=0x2C1B3C6Du;H^=H>>12;H*=0x297A2D39u;H^=H>>15;
  return float(H&0xFFFFFFu)/float(0x1000000u);
 }
 void LsEnsure(int32 Night)
 {
  if(LsLive.Night!=Night)LsLive.Begin(Night,S47LoudSlots::Slots(Night),nullptr,false); // (asked before the Hive prepared the night)
 }
}

const TCHAR* S47LoudSlots::SysName(ESys S)
{
 switch(S)
 {
 case ESys::Dread:return TEXT("dread");
 case ESys::Trope:return TEXT("trope");
 case ESys::Light:return TEXT("light");
 case ESys::Craft:return TEXT("craft");
 case ESys::Flood:return TEXT("flood");
 case ESys::Cryptid:return TEXT("cryptid");
 case ESys::Hook:return TEXT("hook");
 case ESys::Glimpse:return TEXT("glimpse");
 default:return TEXT("?");
 }
}

// ---------------------------------------------------------------- pure

int32 S47LoudSlots::Slots(int32 Night)
{
 if(Night<=0)return 1;
 if(Night<=14)return 1;  // weeks 1 and 2
 if(Night<=21)return 2;  // week 3
 if(Night<=27)return 3;  // week 4
 if(Night<=29)return 2;  // the fourth missing: the story's own and one of the Hive's
 if(Night==30)return 1;  // the departure: the story's own alone
 return 3;               // after the month
}
bool S47LoudSlots::StoryNight(int32 Night){return Night==25||Night==27||(Night>=28&&Night<=30);}
void S47LoudSlots::OrderFor(uint8 Tactic,ESys* Out)
{
 using namespace S47HiveCore;
 static const ESys Watch[SysN]={ESys::Light,ESys::Glimpse,ESys::Trope,ESys::Dread,ESys::Craft,ESys::Hook,ESys::Flood,ESys::Cryptid};
 static const ESys Station[SysN]={ESys::Dread,ESys::Flood,ESys::Glimpse,ESys::Light,ESys::Trope,ESys::Hook,ESys::Craft,ESys::Cryptid};
 static const ESys Land[SysN]={ESys::Hook,ESys::Light,ESys::Craft,ESys::Trope,ESys::Dread,ESys::Glimpse,ESys::Flood,ESys::Cryptid};
 static const ESys Draw[SysN]={ESys::Hook,ESys::Craft,ESys::Trope,ESys::Dread,ESys::Light,ESys::Glimpse,ESys::Flood,ESys::Cryptid};
 static const ESys Test[SysN]={ESys::Dread,ESys::Hook,ESys::Craft,ESys::Glimpse,ESys::Flood,ESys::Light,ESys::Trope,ESys::Cryptid};
 static const ESys Cover[SysN]={ESys::Glimpse,ESys::Dread,ESys::Light,ESys::Trope,ESys::Flood,ESys::Hook,ESys::Craft,ESys::Cryptid};
 static const ESys Kept[SysN]={ESys::Hook,ESys::Craft,ESys::Dread,ESys::Glimpse,ESys::Light,ESys::Trope,ESys::Flood,ESys::Cryptid};
 const ESys* From=Tactic==TWorkStation?Station:Tactic==TWorkLand?Land:Tactic==TDrawOut?Draw:Tactic==TTestOperator?Test:Tactic==TCoverTracks?Cover:Tactic==TTakeKept?Kept:Watch;
 for(int32 I=0;I<SysN;++I)Out[I]=From[I];
}
bool S47LoudSlots::CraftMakeUp(int32 Night,int32 LastNight,int32 Owed){return Owed>0&&Night<=LastNight&&LastNight-Night+1<=Owed;}

void S47LoudSlots::FNight::Begin(int32 InNight,int32 InSlots,const ESys* Order,bool bOwnAct)
{
 if(InNight!=Night)
 {
  Night=InNight;Used=Exempt=0;
  for(bool& B:bExpect)B=false;
  Granted.Reset();Refused.Reset();Said.Reset();
 }
 SlotsN=FMath::Max(0,InSlots);
 for(int32 I=0;I<SysN;++I)Rank[I]=uint8(I);
 if(Order)for(int32 I=0;I<SysN;++I)if(int32(Order[I])<SysN)Rank[int32(Order[I])]=uint8(I);
 if(bOwnAct&&!Granted.Contains(TEXT("own")))
 {
  Granted.Add(TEXT("own"));++Used;++Exempt;Said.Add(TEXT("the night's own (exempt)"));
 }
}
void S47LoudSlots::FNight::Expect(ESys S,bool bOn){if(int32(S)<SysN)bExpect[int32(S)]=bOn;}
int32 S47LoudSlots::FNight::HeldAbove(ESys S,double NightHour) const
{
 if(NightHour>=HoldUntil)return 0;
 int32 N=0;
 for(int32 I=0;I<SysN;++I)if(I!=int32(S)&&bExpect[I]&&Rank[I]<Rank[int32(S)])++N;
 return N;
}
bool S47LoudSlots::FNight::Had(ESys S,const FString& What) const{return Granted.Contains(S47LoudSlotsLocal::LsKey(S,What));}
bool S47LoudSlots::FNight::May(ESys S,const FString& What,double NightHour,bool bExempt) const
{
 if(bExempt||Had(S,What))return true;
 return Used+HeldAbove(S,NightHour)<SlotsN;
}
bool S47LoudSlots::FNight::Claim(ESys S,const FString& What,double NightHour,bool bExempt)
{
 if(Had(S,What))return true;
 if(!May(S,What,NightHour,bExempt)){Refused.AddUnique(S47LoudSlotsLocal::LsKey(S,What));return false;}
 Took(S,What,bExempt);
 return true;
}
void S47LoudSlots::FNight::Took(ESys S,const FString& What,bool bExempt)
{
 const FString K=S47LoudSlotsLocal::LsKey(S,What);
 if(Granted.Contains(K))return;
 Granted.Add(K);++Used;if(bExempt)++Exempt;
 if(int32(S)<SysN)bExpect[int32(S)]=false;
 Refused.Remove(K);
 Said.Add(FString::Printf(TEXT("%s %s%s"),SysName(S),*What,bExempt?TEXT(" (exempt)"):TEXT("")));
}

// ---------------------------------------------------------------- the game

bool S47LoudSlots::On()
{
 using namespace S47LoudSlotsLocal;
 return (LsForce>=0?LsForce!=0:LsCvOn.GetValueOnGameThread()!=0)&&S47Hive::On();
}
void S47LoudSlots::SetForTest(int32 OnNow){S47LoudSlotsLocal::LsForce=OnNow<0?-1:(OnNow!=0?1:0);}
void S47LoudSlots::Reset(){S47LoudSlotsLocal::LsLive=FNight();}
void S47LoudSlots::BeginNight(int32 Night,bool bOwnAct)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return;
 // (the same night again, as asked before it was prepared: its order kept)
 ESys Order[SysN];
 for(int32 I=0;I<SysN;++I)Order[I]=ESys(I);
 if(LsLive.Night==Night)for(int32 R=0;R<SysN;++R)if(LsLive.Rank[R]<SysN)Order[LsLive.Rank[R]]=ESys(R);
 LsLive.Begin(Night,Slots(Night),Order,bOwnAct);
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d has %d loud slot%s%s"),Night,LsLive.SlotsN,LsLive.SlotsN==1?TEXT(""):TEXT("s"),bOwnAct?TEXT(", one the night's own (a week case, a big night or the story's)"):TEXT(""));
}
void S47LoudSlots::SetOrder(int32 Night,uint8 Tactic)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return;
 LsEnsure(Night);
 ESys Order[SysN];OrderFor(Tactic,Order);
 for(int32 I=0;I<SysN;++I)LsLive.Rank[int32(Order[I])]=uint8(I);
 TArray<FString> Names;for(const ESys S:Order)Names.Add(SysName(S));
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d the Hive's order (%s): %s"),Night,S47Hive::TacticName(Tactic),*FString::Join(Names,TEXT(", ")));
}
void S47LoudSlots::Expect(ESys S,int32 Night)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return;
 LsEnsure(Night);
 if(int32(S)>=SysN)return;
 LsLive.Expect(S,true);
}
void S47LoudSlots::Release(ESys S,int32 Night)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||LsLive.Night!=Night||int32(S)>=SysN||!LsLive.bExpect[int32(S)])return;
 LsLive.Expect(S,false);
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d %s let go of its hold (it will not come tonight)"),Night,SysName(S));
}
bool S47LoudSlots::May(ESys S,int32 Night,double NightHour,bool bExempt,const FString& What)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return true;
 LsEnsure(Night);
 if(LsLive.May(S,What,NightHour,bExempt))return true;
 const FString K=LsKey(S,What);
 if(!LsLive.Refused.Contains(K))
 {
  LsLive.Refused.Add(K);
  UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d %s %s refused (%d of %d used, %d held for the Hive's plan)"),Night,SysName(S),*What,LsLive.Used,LsLive.SlotsN,LsLive.HeldAbove(S,NightHour));
 }
 return false;
}
bool S47LoudSlots::Claim(ESys S,int32 Night,double NightHour,bool bExempt,const FString& What)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return true;
 LsEnsure(Night);
 if(LsLive.Had(S,What))return true;
 if(!May(S,Night,NightHour,bExempt,What))return false;
 Took(S,Night,bExempt,What);
 return true;
}
void S47LoudSlots::Took(ESys S,int32 Night,bool bExempt,const FString& What)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return;
 LsEnsure(Night);
 if(LsLive.Had(S,What))return;
 LsLive.Took(S,What,bExempt);
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d %s %s claims a slot (%d of %d%s)"),Night,SysName(S),*What,LsLive.Used,LsLive.SlotsN,bExempt?TEXT(", exempt: never refused"):TEXT(""));
}
FString S47LoudSlots::Readout()
{
 using namespace S47LoudSlotsLocal;
 if(!On())return TEXT("loud slots off (s47.hive.LoudSlots 0 or no Hive): every claim granted, as before");
 if(LsLive.Night<=0)return TEXT("loud slots: no night begun yet");
 TArray<FString> Held;
 for(int32 I=0;I<SysN;++I)if(LsLive.bExpect[I])Held.Add(SysName(ESys(I)));
 return FString::Printf(TEXT("loud slots night %d: %d of %d used (%s); held for the plan till 02:30: %s; refused: %s"),LsLive.Night,LsLive.Used,LsLive.SlotsN,
  LsLive.Said.IsEmpty()?TEXT("nothing yet"):*FString::Join(LsLive.Said,TEXT(", ")),Held.IsEmpty()?TEXT("none"):*FString::Join(Held,TEXT(", ")),
  LsLive.Refused.IsEmpty()?TEXT("none"):*FString::Join(LsLive.Refused,TEXT(", ")));
}

// ---------------------------------------------------------------- the self-test (pure, bounded)

bool S47LoudSlots::SelfTest(TArray<FString>& Lines)
{
 using namespace S47LoudSlotsLocal;
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s loud slots: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 // 1. the table
 {
  bool bTable=true;
  for(int32 N=1;N<=7;++N)bTable&=Slots(N)==1;
  for(int32 N=8;N<=14;++N)bTable&=Slots(N)==1;
  for(int32 N=15;N<=21;++N)bTable&=Slots(N)==2;
  for(int32 N=22;N<=27;++N)bTable&=Slots(N)==3;
  bTable&=Slots(28)==2&&Slots(29)==2&&Slots(30)==1&&StoryNight(25)&&StoryNight(27)&&StoryNight(30)&&!StoryNight(26)&&!StoryNight(24);
  Check(bTable,TEXT("1, 1, 2, 3 a night by the week; 28 and 29 two and 30 one (the story's own counted); 25, 27 and 28-30 the story's"));
  Check(CraftMakeUp(24,24,1)&&CraftMakeUp(23,24,2)&&!CraftMakeUp(22,24,2)&&!CraftMakeUp(20,21,0)&&!CraftMakeUp(25,24,3),TEXT("the craft's make-up night: the week owes as many as it has nights left"));
 }
 // 2. the plan's order holds slots until 02:30; exempt acts are never refused and count
 {
  FNight N;ESys Order[SysN];OrderFor(S47HiveCore::TDrawOut,Order);
  N.Begin(10,1,Order,false);N.Expect(ESys::Hook);
  const bool bHeld=!N.Claim(ESys::Dread,TEXT("WrongCall"),23.,false);
  const bool bLapse=N.Claim(ESys::Dread,TEXT("WrongCall"),26.6,false)&&N.Used==1;
  const bool bFull=!N.Claim(ESys::Hook,TEXT("cattle_ring"),27.,false);
  const bool bMust=N.Claim(ESys::Dread,TEXT("NightOperator"),27.5,true)&&N.Used==2&&N.Exempt==1;
  const bool bAgain=N.Claim(ESys::Dread,TEXT("WrongCall"),28.,false)&&N.Used==2;
  FNight H;H.Begin(10,1,Order,false);H.Expect(ESys::Trope);
  const bool bFirst=H.Claim(ESys::Hook,TEXT("cattle_ring"),23.,false); // (the hook before the trope in drawing out)
  FNight O;O.Begin(13,1,Order,true);
  const bool bOwn=O.Used==1&&O.Exempt==1&&!O.Claim(ESys::Trope,TEXT("pacer"),27.,false)&&O.Claim(ESys::Dread,TEXT("must"),27.,true);
  Check(bHeld&&bLapse&&bFull&&bMust&&bAgain&&bFirst&&bOwn,TEXT("a system after the plan's expected one waits until 02:30; the slot spent, the next is refused; an exempt act always comes and counts; a claim again is free; the night's own act counts"));
 }
 // 3. thirty nights over many seeds: no night over its slots but for exempt acts; every week's musts and craft quota; week one not empty
 {
  constexpr int32 Seeds=240;
  bool bNeverOver=true,bMusts=true,bQuota=true,bWeek1=true,bRefusedSome=false;
  int32 Week1Busy=0,Week1Asked=0,OverNights=0;
  for(int32 Seed=1;Seed<=Seeds;++Seed)
  {
   const int32 BigFirst=LsRoll(Seed,0,0x42494731u)<.5f?2:3;
   int32 CraftDone[5]={},MustDone[5]={};
   for(int32 Night=1;Night<=30;++Night)
   {
    const int32 Week=Night>=22?4:(Night-1)/7+1;
    const bool bCase=Night==5||Night==12||Night==18||Night==26;
    const bool bBig=Night==BigFirst||Night==13||Night==16||Night==25;
    const bool bOwn=bCase||bBig||StoryNight(Night);
    const uint8 Tactic=uint8(LsRoll(Seed,Night,0x54414354u)*7.f)%7;
    ESys Order[SysN];OrderFor(Tactic,Order);
    FNight N;N.Begin(Night,Slots(Night),Order,bOwn);
    // what wants a slot tonight, and from when (night hours); expected ones may never come (the player elsewhere)
    struct FAsk{ESys S;FString What;double From;bool bExempt;bool bComes;};
    TArray<FAsk> Asks;
    const bool bHive=Week>=2&&Night<28;
    if(bHive&&LsRoll(Seed,Night,1)<.45f){N.Expect(ESys::Hook);Asks.Add({ESys::Hook,TEXT("hook"),22.5+3.*LsRoll(Seed,Night,2),false,LsRoll(Seed,Night,3)<.6f});}
    if(Week>=2&&Night<28&&LsRoll(Seed,Night,4)<.6f){N.Expect(ESys::Trope);Asks.Add({ESys::Trope,TEXT("pacer"),22.+4.*LsRoll(Seed,Night,5),false,true});}
    if(Week==1&&LsRoll(Seed,Night,6)<.6f)Asks.Add({ESys::Trope,TEXT("radio"),21.+5.*LsRoll(Seed,Night,7),false,true});
    if(LsRoll(Seed,Night,8)<.35f){if(bHive)N.Expect(ESys::Light);Asks.Add({ESys::Light,TEXT("farm_lights"),21.+4.*LsRoll(Seed,Night,9),false,LsRoll(Seed,Night,10)<.7f});}
    if(LsRoll(Seed,Night,11)<.15f)Asks.Add({ESys::Glimpse,TEXT("screen_tall"),20.+6.*LsRoll(Seed,Night,12),false,true});
    if(Night>=15&&Night<=27&&LsRoll(Seed,Night,13)<.16f)Asks.Add({ESys::Flood,TEXT("saro_windows"),22.5+4.5*LsRoll(Seed,Night,14),false,true});
    if(Week>=2&&Week<=3&&LsRoll(Seed,Night,15)<.3f)Asks.Add({ESys::Cryptid,TEXT("early"),22.,false,true});
    if(Night==3)Asks.Add({ESys::Dread,TEXT("WrongCall ring"),22.,false,true});
    // the ledger's: what the week is written for (three in weeks 2-4) lands on its own nights and is exempt; free beats are not
    const int32 MustWant=Week>=2?3:0;
    const int32 WeekLast=Week>=4?24:Week*7;
    if(Night>=5&&!bOwn&&Night<=WeekLast&&MustDone[Week]<MustWant&&(LsRoll(Seed,Night,16)<.55f||WeekLast-Night<MustWant-MustDone[Week]+2))
    {N.Expect(ESys::Dread);Asks.Add({ESys::Dread,TEXT("must"),22.+3.*LsRoll(Seed,Night,17),true,true});}
    else if(Night>=5&&!bOwn&&Night<28&&LsRoll(Seed,Night,18)<.4f){N.Expect(ESys::Dread);Asks.Add({ESys::Dread,TEXT("free"),22.+5.*LsRoll(Seed,Night,19),false,LsRoll(Seed,Night,20)<.7f});}
    // the weekly craft: its quota from week 2 (week 4: 22-24), planned on the Hive's nights, made up at the week's end (exempt then)
    const int32 Quota=Week==2?1:Week==3?2:Week==4?3:0;
    const int32 CraftLast=Week>=4?24:Week*7;
    if(Quota>0&&Night>=FMath::Max(8,(Week-1)*7+1)&&Night<=CraftLast&&CraftDone[Week]<Quota)
    {
     const int32 Owed=Quota-CraftDone[Week];
     if(LsRoll(Seed,Night,21)<.45f||CraftLast-Night<=Owed){N.Expect(ESys::Craft);Asks.Add({ESys::Craft,TEXT("pass"),22.25+3.5*LsRoll(Seed,Night,22),CraftMakeUp(Night,CraftLast,Owed),true});}
    }
    // the night by the hour: every asker asks again each quarter hour until 05:00 (the modules do: the tropes each half second)
    int32 Asked=0;
    for(double Hour=20.;Hour<=29.;Hour+=.25)
     for(FAsk& A:Asks)
     {
      if(!A.bComes)continue; // (expected, never comes: it holds until 02:30)
      if(Hour<A.From||N.Had(A.S,A.What))continue;
      ++Asked;
      const int32 Before=N.Used;
      if(N.Claim(A.S,A.What,Hour,A.bExempt))
      {
       if(!A.bExempt&&Before>=N.SlotsN)bNeverOver=false;
       if(A.S==ESys::Dread&&A.What==TEXT("must"))++MustDone[Week];
       if(A.S==ESys::Craft)++CraftDone[Week];
      }
      else bRefusedSome=true;
     }
    if(N.Used-N.Exempt>N.SlotsN)++OverNights;
    if(Week==1){if(Asked>0||bOwn){++Week1Asked;if(N.Used>0)++Week1Busy;else bWeek1=false;}}
   }
   for(int32 W=2;W<=4;++W){bMusts&=MustDone[W]>=3;bQuota&=CraftDone[W]==(W==2?1:W==3?2:3);}
  }
  Check(bNeverOver&&OverNights==0&&bRefusedSome,FString::Printf(TEXT("over %d seeds and thirty nights no claim is granted past the night's slots but an exempt one (and some are refused)"),Seeds));
  Check(bMusts,TEXT("every week 2-4 still lands the three beats it is written for (exempt, never refused)"));
  Check(bQuota,TEXT("every week 2-4 still gets its whole craft quota (1, 2, 3; week 4 on 22-24): a refused craft is owed and made up, exempt on the week's last nights"));
  Check(bWeek1&&Week1Busy==Week1Asked&&Week1Asked>Seeds*4,FString::Printf(TEXT("week 1: every night on which something asked has something (%d of %d nights), the plan's holds never starve it"),Week1Busy,Week1Asked));
 }
 // 4. the switch: 0 grants everything and counts nothing
 {
  SetForTest(0);
  const int32 UsedBefore=LsLive.Used,NightBefore=LsLive.Night;
  const bool bFree=Claim(ESys::Trope,7,23.,false,TEXT("pacer"))&&Claim(ESys::Dread,7,23.,false,TEXT("WrongCall"))&&May(ESys::Light,7,23.,false,TEXT("farm_lights"))&&LsLive.Used==UsedBefore&&LsLive.Night==NightBefore;
  SetForTest(-1);
  Check(bFree,TEXT("s47.hive.LoudSlots 0: every claim granted, nothing counted (as before)"));
 }
 return bOk;
}
