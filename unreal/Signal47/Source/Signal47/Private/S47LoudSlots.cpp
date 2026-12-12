// LOUD-SLOTS-20261203: one shared loud budget a night (see the header).
#include "S47LoudSlots.h"
#include "HAL/IConsoleManager.h"
#include "S47Hive.h"
#include "S47HiveCore.h"
#include "S47Dread30.h"
#include "S47NightTally.h"
#include "S47NightBudget.h"
#include "S47Cryptid.h"
#include "S47NightShape.h"

namespace S47LoudSlotsLocal
{
 TAutoConsoleVariable<int32> LsCvOn(TEXT("s47.hive.LoudSlots"),1,TEXT("LOUD-SLOTS-20261203 (horror critique 3, change 10): 1 one shared budget a night for everything loud (the dread ledger's beats, the tropes' events, the light act, the weekly close craft and the window flood, a cryptid's early night, the lure's hook act, the tall one at the PC screen): week 1 one, week 2 one, week 3 two, week 4 three; 28 and 29 two and 30 one with the story's own act counted. Must-land ledger beats, week cases, big nights, the fixed story nights and the craft's make-up night count but are never refused; after them the Hive's plan order: an expected act holds its slot within 45 minutes of its planned hour. Cryptid early nights (S47EarlyJN) are the owner's with s47.cryptid.Arc 0 (exempt); with the Arc they ask and may yield. Quiet things (ambience, the mark's small channels, the Omen) never ask. 0: as before (every claim granted)."));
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
 // NIGHT-BUDGET-20261203: the night that ends (the next one begins) says what it spent, one line
 void LsSay()
 {
  if(LsLive.Night<=0||!LsLive.bPoints||LsLive.bSaid)return;
  LsLive.bSaid=true;
  UE_LOG(LogTemp,Display,TEXT("S47: %s"),*S47NightBudget::Line(LsLive));
 }
 void LsSayEnded(int32 NextNight){if(LsLive.Night!=NextNight)LsSay();}
 // NIGHT-BUDGET-20261203 (review): an Arc cryptid scene on its night never gives way with the points
 bool LsArc(S47LoudSlots::ESys S,const FString& What,int32 Night)
 {
  return LsLive.bPoints&&S==S47LoudSlots::ESys::Cryptid&&S47NightBudget::ArcScene(What,S47Hive::GameSeed(),Night,S47Cryptid::ArcOn());
 }
 void LsEnsure(int32 Night)
 {
  if(LsLive.Night==Night)return;
  LsSayEnded(Night);
  LsLive.Begin(Night,S47LoudSlots::Slots(Night),nullptr,false); // (asked before the Hive prepared the night)
  if(S47NightBudget::On())LsLive.UseBudget(S47NightBudget::BudgetFor(Night,S47NightBudget::Calm(false,Night,false,LsLive.bAfterOwn)));
  else LsLive.bPoints=false;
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
 case ESys::Spine:return TEXT("spine"); // NIGHT-TALLY-20261203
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
 static const ESys Watch[SysN]={ESys::Light,ESys::Glimpse,ESys::Trope,ESys::Dread,ESys::Craft,ESys::Hook,ESys::Flood,ESys::Cryptid,ESys::Spine};
 static const ESys Station[SysN]={ESys::Dread,ESys::Flood,ESys::Glimpse,ESys::Light,ESys::Trope,ESys::Hook,ESys::Craft,ESys::Cryptid,ESys::Spine};
 static const ESys Land[SysN]={ESys::Hook,ESys::Light,ESys::Craft,ESys::Trope,ESys::Dread,ESys::Glimpse,ESys::Flood,ESys::Cryptid,ESys::Spine};
 static const ESys Draw[SysN]={ESys::Hook,ESys::Craft,ESys::Trope,ESys::Dread,ESys::Light,ESys::Glimpse,ESys::Flood,ESys::Cryptid,ESys::Spine};
 static const ESys Test[SysN]={ESys::Dread,ESys::Hook,ESys::Craft,ESys::Glimpse,ESys::Flood,ESys::Light,ESys::Trope,ESys::Cryptid,ESys::Spine};
 static const ESys Cover[SysN]={ESys::Glimpse,ESys::Dread,ESys::Light,ESys::Trope,ESys::Flood,ESys::Hook,ESys::Craft,ESys::Cryptid,ESys::Spine};
 static const ESys Kept[SysN]={ESys::Hook,ESys::Craft,ESys::Dread,ESys::Glimpse,ESys::Light,ESys::Trope,ESys::Flood,ESys::Cryptid,ESys::Spine};
 // (NIGHT-TALLY-20261203: the spine last in every order: it is always exempt, its place never holds or yields anything)
 const ESys* From=Tactic==TWorkStation?Station:Tactic==TWorkLand?Land:Tactic==TDrawOut?Draw:Tactic==TTestOperator?Test:Tactic==TCoverTracks?Cover:Tactic==TTakeKept?Kept:Watch;
 for(int32 I=0;I<SysN;++I)Out[I]=From[I];
}
bool S47LoudSlots::CraftMakeUp(int32 Night,int32 LastNight,int32 Owed){return Owed>0&&Night<=LastNight&&LastNight-Night+1<=Owed;}

void S47LoudSlots::FNight::Begin(int32 InNight,int32 InSlots,const ESys* Order,bool bOwnAct)
{
 if(InNight!=Night)
 {
  const bool bPrevOwn=Night>0&&Night==InNight-1&&Granted.Contains(TEXT("own")); // NIGHT-BUDGET-20261203 (review): the night that ends had its own act
  Night=InNight;Used=Exempt=0;
  for(bool& B:bExpect)B=false;
  for(double& H:Planned)H=DefaultPlanned;
  Granted.Reset();PendingSight.Reset();Refused.Reset();Said.Reset();ExemptKeys.Reset();
  bPoints=false;Budget=Spent=0;SpentKeys.Reset();SpentPts.Reset();ReportKeys.Reset();bAfterOwn=bPrevOwn;bSaid=false; // NIGHT-BUDGET-20261203
  for(int32& C:PlannedCost)C=0;
 }
 SlotsN=FMath::Max(0,InSlots);
 if(Granted.Contains(OwnSpineKey))++SlotsN; // NIGHT-TALLY-20261203 (review 2): the spine's extra slot stays with a night begun again
 for(int32 I=0;I<SysN;++I)Rank[I]=uint8(I);
 if(Order)for(int32 I=0;I<SysN;++I)if(int32(Order[I])<SysN)Rank[int32(Order[I])]=uint8(I);
 if(bOwnAct&&!Granted.Contains(TEXT("own")))
 {
  Granted.Add(TEXT("own"));ExemptKeys.Add(TEXT("own"));++Used;++Exempt;Said.Add(TEXT("the night's own (exempt)"));
  Spend(TEXT("own"),S47NightBudget::OwnCost); // NIGHT-BUDGET-20261203
 }
}
// NIGHT-BUDGET-20261203 ---------------------------------------------------------------- points
void S47LoudSlots::FNight::Spend(const FString& Key,int32 Pts,bool bReportOnly)
{
 if(SpentKeys.Contains(Key))return;
 SpentKeys.Add(Key);SpentPts.Add(FMath::Max(0,Pts));
 if(bReportOnly)ReportKeys.Add(Key);else Spent+=FMath::Max(0,Pts);
}
void S47LoudSlots::FNight::UseBudget(int32 InBudget)
{
 bPoints=true;
 Budget=FMath::Max(0,InBudget)+(Granted.Contains(OwnSpineKey)?S47NightBudget::OwnCost:0); // (the spine's own act brings its cost, as its slot)
}
int32 S47LoudSlots::FNight::HeldPointsAbove(ESys S,double NightHour) const
{
 int32 P=0;
 for(int32 I=0;I<SysN;++I)
  if(I!=int32(S)&&bExpect[I]&&Rank[I]<Rank[int32(S)]&&(NightHour<0||FMath::Abs(NightHour-Planned[I])<=HoldWindow))
   P+=PlannedCost[I]>0?PlannedCost[I]:S47NightBudget::CostOf(ESys(I),FString()).Points;
 return P;
}
void S47LoudSlots::FNight::Expect(ESys S,bool bOn,double PlannedHour,const FString& What)
{
 if(int32(S)>=SysN)return;
 bExpect[int32(S)]=bOn;
 if(bOn)Planned[int32(S)]=FMath::IsFinite(PlannedHour)&&PlannedHour>0?PlannedHour:DefaultPlanned;
 if(bOn)PlannedCost[int32(S)]=S47NightBudget::CostOf(S,What).Points; // NIGHT-BUDGET-20261203
}
int32 S47LoudSlots::FNight::HeldAbove(ESys S,double NightHour) const
{
 int32 N=0;
 for(int32 I=0;I<SysN;++I)
  if(I!=int32(S)&&bExpect[I]&&Rank[I]<Rank[int32(S)]&&(NightHour<0||FMath::Abs(NightHour-Planned[I])<=HoldWindow))++N; // (only near its planned hour)
 return N;
}
bool S47LoudSlots::FNight::Had(ESys S,const FString& What) const{return Granted.Contains(S47LoudSlotsLocal::LsKey(S,What));}
bool S47LoudSlots::FNight::May(ESys S,const FString& What,double NightHour,bool bExempt) const
{
 if(bExempt||Had(S,What))return true;
 if(bPoints) // NIGHT-BUDGET-20261203 (s47.night.Budget): its kind's earliest night, then the points
 {
  const S47NightBudget::FCost C=S47NightBudget::CostOf(S,What);
  if(S47NightBudget::TooEarly(C,Night,NightHour))return false;
  if(Used+HeldAbove(S,NightHour)>=S47NightBudget::CountCap(Night,SlotsN))return false; // (review: never more acts than the old slots, + 1 from week 3)
  return Spent+HeldPointsAbove(S,NightHour)+C.Points<=Budget;
 }
 return Used+HeldAbove(S,NightHour)<SlotsN;
}
bool S47LoudSlots::FNight::Claim(ESys S,const FString& What,double NightHour,bool bExempt)
{
 if(Had(S,What))return true;
 if(!May(S,What,NightHour,bExempt)){Refused.AddUnique(S47LoudSlotsLocal::LsKey(S,What));return false;}
 Took(S,What,bExempt);
 return true;
}
void S47LoudSlots::FNight::Took(ESys S,const FString& What,bool bExempt,bool bReportOnly)
{
 const FString K=S47LoudSlotsLocal::LsKey(S,What);
 if(Granted.Contains(K))return;
 Granted.Add(K);++Used;if(bExempt){++Exempt;ExemptKeys.Add(K);}
 if(int32(S)<SysN)bExpect[int32(S)]=false;
 Refused.Remove(K);
 Said.Add(FString::Printf(TEXT("%s %s%s"),SysName(S),*What,bExempt?TEXT(" (exempt)"):TEXT("")));
 // NIGHT-BUDGET-20261203: an exempt cryptid scene on a night with its own act is paid by the own act (review: never paid twice)
 // (review) an Arc scene on its night: its cost written down only
 Spend(K,bPoints&&bExempt&&S==ESys::Cryptid&&Granted.Contains(TEXT("own"))?0:S47NightBudget::CostOf(S,What).Points,bPoints&&bReportOnly);
}

bool S47LoudSlots::FNight::RemoveClaim(const FString& K)
{
 if(Granted.Remove(K)<=0)return false;
 PendingSight.Remove(K);
 Used=FMath::Max(0,Used-1);
 if(ExemptKeys.Remove(K)>0)Exempt=FMath::Max(0,Exempt-1);
 {const int32 I=SpentKeys.IndexOfByKey(K);if(I!=INDEX_NONE){if(ReportKeys.Remove(K)<=0)Spent=FMath::Max(0,Spent-(SpentPts.IsValidIndex(I)?SpentPts[I]:0));SpentKeys.RemoveAt(I);if(SpentPts.IsValidIndex(I))SpentPts.RemoveAt(I);}} // NIGHT-BUDGET-20261203
 return true;
}
void S47LoudSlots::FNight::Untake(ESys S,const FString& What)
{
 if(RemoveClaim(S47LoudSlotsLocal::LsKey(S,What)))Said.Add(FString::Printf(TEXT("%s %s given back"),SysName(S),*What));
}
void S47LoudSlots::FNight::TookOwn(ESys S,const FString& What)
{
 const FString K=S47LoudSlotsLocal::LsKey(S,What);
 if(Granted.Contains(K))return;
 if(TookShared(S,What))return;
 Granted.Add(TEXT("own"));ExemptKeys.Add(TEXT("own"));++Used;++Exempt;
 Granted.Add(OwnSpineKey);++SlotsN;
 Spend(TEXT("own"),S47NightBudget::OwnCost);if(bPoints)Budget+=S47NightBudget::OwnCost; // NIGHT-BUDGET-20261203 (its cost and as much more)
 Granted.Add(K);Refused.Remove(K);
 if(int32(S)<SysN)bExpect[int32(S)]=false;
 Said.Add(FString::Printf(TEXT("%s %s (the night's own, exempt; one slot more)"),SysName(S),*What));
}
bool S47LoudSlots::FNight::TookShared(ESys S,const FString& What)
{
 const FString K=S47LoudSlotsLocal::LsKey(S,What);
 if(Granted.Contains(K))return true;
 if(!Granted.Contains(TEXT("own")))return false;
 Granted.Add(K);Refused.Remove(K);
 Said.Add(FString::Printf(TEXT("%s %s (shares the night's own)"),SysName(S),*What));
 return true;
}
S47J::FObj S47LoudSlots::FNight::Save() const
{
 if(Night<=0)return nullptr;
 if(!PendingSight.IsEmpty())
 {
  // Continue doesn't restore the figure, so release its temporary claim in the saved book.
  FNight Saved=*this;
  for(const FString& K:PendingSight)Saved.RemoveClaim(K);
  return Saved.Save();
 }
 S47J::FObj O=S47J::New();
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("slots"),SlotsN);S47J::Set(O,TEXT("used"),Used);S47J::Set(O,TEXT("exempt"),Exempt);
 TArray<double> R,P;TArray<FString> E;
 for(int32 I=0;I<SysN;++I){R.Add(double(Rank[I]));P.Add(bExpect[I]?Planned[I]:-1.);}
 S47J::Set(O,TEXT("rank"),R);S47J::Set(O,TEXT("expect"),P);
 S47J::Set(O,TEXT("granted"),Granted);S47J::Set(O,TEXT("exemptKeys"),ExemptKeys);S47J::Set(O,TEXT("refused"),Refused);S47J::Set(O,TEXT("said"),Said);
 // NIGHT-BUDGET-20261203: the points (an older save has none: it loads with nothing spent and the slots' rule until the next night)
 S47J::Set(O,TEXT("points"),bPoints);S47J::Set(O,TEXT("reportKeys"),ReportKeys);S47J::Set(O,TEXT("afterOwn"),bAfterOwn);S47J::Set(O,TEXT("said"),bSaid);S47J::Set(O,TEXT("budget"),Budget);S47J::Set(O,TEXT("spent"),Spent);S47J::Set(O,TEXT("spentKeys"),SpentKeys);
 {TArray<double> SP,PC;for(const int32 V:SpentPts)SP.Add(double(V));for(int32 I=0;I<SysN;++I)PC.Add(double(PlannedCost[I]));S47J::Set(O,TEXT("spentPts"),SP);S47J::Set(O,TEXT("plannedCost"),PC);}
 return O;
}
void S47LoudSlots::FNight::Load(const S47J::FObj& O)
{
 *this=FNight();
 if(!O.IsValid())return;
 const int32 N=S47J::Int(O,TEXT("night"),0);
 if(N<=0||N>10000)return;
 Begin(N,FMath::Clamp(S47J::Int(O,TEXT("slots"),Slots(N)),0,9),nullptr,false);
 Used=FMath::Clamp(S47J::Int(O,TEXT("used"),0),0,99);Exempt=FMath::Clamp(S47J::Int(O,TEXT("exempt"),0),0,Used);
 const TArray<double> R=S47J::Nums(O,TEXT("rank")),P=S47J::Nums(O,TEXT("expect"));
 for(int32 I=0;I<SysN;++I)
 {
  if(R.IsValidIndex(I))Rank[I]=uint8(FMath::Clamp(int32(R[I]),0,SysN-1));
  if(P.IsValidIndex(I)&&P[I]>0){bExpect[I]=true;Planned[I]=P[I];}
 }
 Granted=S47J::Strs(O,TEXT("granted"));ExemptKeys=S47J::Strs(O,TEXT("exemptKeys"));Refused=S47J::Strs(O,TEXT("refused"));Said=S47J::Strs(O,TEXT("said"));
 // NIGHT-BUDGET-20261203
 bPoints=S47J::Bool(O,TEXT("points"),false);bAfterOwn=S47J::Bool(O,TEXT("afterOwn"),false);bSaid=S47J::Bool(O,TEXT("said"),false);Budget=FMath::Clamp(S47J::Int(O,TEXT("budget"),0),0,999);
 SpentKeys=S47J::Strs(O,TEXT("spentKeys"));SpentPts.Reset();Spent=0;ReportKeys=S47J::Strs(O,TEXT("reportKeys"));
 {const TArray<double> SP=S47J::Nums(O,TEXT("spentPts"));for(int32 I=0;I<SpentKeys.Num();++I){const int32 V=SP.IsValidIndex(I)?FMath::Clamp(int32(SP[I]),0,99):0;SpentPts.Add(V);if(!ReportKeys.Contains(SpentKeys[I]))Spent+=V;}}
 {const TArray<double> PC=S47J::Nums(O,TEXT("plannedCost"));for(int32 I=0;I<SysN;++I)PlannedCost[I]=PC.IsValidIndex(I)?FMath::Clamp(int32(PC[I]),0,99):0;}
}

// ---------------------------------------------------------------- the game

bool S47LoudSlots::On()
{
 using namespace S47LoudSlotsLocal;
 return (LsForce>=0?LsForce!=0:LsCvOn.GetValueOnGameThread()!=0)&&S47Hive::On();
}
void S47LoudSlots::SetForTest(int32 OnNow){S47LoudSlotsLocal::LsForce=OnNow<0?-1:(OnNow!=0?1:0);}
void S47LoudSlots::Reset(){S47LoudSlotsLocal::LsLive=FNight();S47NightTally::Reset();S47NightShape::Reset();} // (NIGHT-SHAPE-20261203)
void S47LoudSlots::BeginNight(int32 Night,bool bOwnAct,bool bQuiet)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return;
 LsSayEnded(Night); // NIGHT-BUDGET-20261203
 // (the same night again, as asked before it was prepared: its order kept)
 ESys Order[SysN];
 for(int32 I=0;I<SysN;++I)Order[I]=ESys(I);
 if(LsLive.Night==Night)for(int32 R=0;R<SysN;++R)if(LsLive.Rank[R]<SysN)Order[LsLive.Rank[R]]=ESys(R);
 LsLive.Begin(Night,Slots(Night),Order,bOwnAct);
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d has %d loud slot%s%s"),Night,LsLive.SlotsN,LsLive.SlotsN==1?TEXT(""):TEXT("s"),bOwnAct?TEXT(", one the night's own (a week case, a big night or the story's)"):TEXT(""));
 // NIGHT-BUDGET-20261203 (s47.night.Budget): tonight's points instead of the slots
 if(S47NightBudget::On())
 {
  const bool bCalm=S47NightBudget::Calm(bQuiet,Night,bOwnAct,LsLive.bAfterOwn);
  LsLive.UseBudget(S47NightBudget::BudgetFor(Night,bCalm));
  UE_LOG(LogTemp,Display,TEXT("S47: night budget %d: %d points%s, at most %d acts, %d spent on the night's own"),Night,LsLive.Budget,bCalm?(bQuiet?TEXT(" (a calm night: half)"):TEXT(" (after a big night: half)")):TEXT(""),S47NightBudget::CountCap(Night,LsLive.SlotsN),LsLive.Spent);
 }
 else LsLive.bPoints=false; // (review: the switch 0, the slots exactly, also on a night begun again)
}
void S47LoudSlots::SetOrder(int32 Night,uint8 Tactic)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return;
 LsEnsure(Night);
 // NIGHT-BUDGET-20261203 (s47.night.Budget): the tactic's order moved by the Hive's seeded draw for tonight; 0: the tactic's own
 const bool bDrawn=S47NightBudget::On();
 ESys Order[SysN];S47NightBudget::OrderTonight(bDrawn,Tactic,S47NightTally::Seed(),Night,Order);
 for(int32 I=0;I<SysN;++I)LsLive.Rank[int32(Order[I])]=uint8(I);
 TArray<FString> Names;for(const ESys S:Order)Names.Add(SysName(S));
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d the Hive's order (%s%s): %s"),Night,S47Hive::TacticName(Tactic),bDrawn?TEXT(", drawn from its seed"):TEXT(""),*FString::Join(Names,TEXT(", ")));
}
void S47LoudSlots::Expect(ESys S,int32 Night,double PlannedHour,const FString& What)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return;
 LsEnsure(Night);
 if(int32(S)>=SysN)return;
 LsLive.Expect(S,true,PlannedHour,What);
}
bool S47LoudSlots::Had(ESys S,int32 Night,const FString& What){return S47LoudSlotsLocal::LsLive.Night==Night&&S47LoudSlotsLocal::LsLive.Had(S,What);}
void S47LoudSlots::Untake(ESys S,int32 Night,const FString& What)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||LsLive.Night!=Night||!LsLive.Had(S,What))return;
 LsLive.Untake(S,What);
 // A caller may have already sealed its own row with a more specific reason.
 if(!S47NightTally::OneTallyOn()||S47NightTally::Owns(S,What))S47NightTally::End(S,What,TEXT("its slot was given back"));
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d %s %s gives its slot back (%d of %d)"),Night,SysName(S),*What,LsLive.Used,LsLive.SlotsN);
}
void S47LoudSlots::TookOwn(ESys S,int32 Night,const FString& What)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return;
 LsEnsure(Night);
 if(LsLive.Had(S,What))return;
 // (review 3: one act, one claim: the same act claimed as a cryptid scene first is given back)
 if(S!=ESys::Cryptid&&LsLive.Had(ESys::Cryptid,What))Untake(ESys::Cryptid,Night,What);
 const bool bExtra=!LsLive.Granted.Contains(TEXT("own"));
 LsLive.TookOwn(S,What);
 S47NightShape::NoteTook(S,Night,What,true); // NIGHT-SHAPE-20261203: the night's own act defines the Peak
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d %s %s is the night's own act (%s; %d of %d)"),Night,SysName(S),*What,bExtra?TEXT("counted, exempt, one slot more"):TEXT("shares the night's own claim"),LsLive.Used,LsLive.SlotsN);
}
bool S47LoudSlots::TookShared(ESys S,int32 Night,const FString& What)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return false;
 LsEnsure(Night);
 if(LsLive.Had(S,What))return true;
 if(!LsLive.TookShared(S,What))return false;
 S47NightShape::NoteTook(S,Night,What,true); // NIGHT-SHAPE-20261203
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d %s %s shares the night's own claim (%d of %d)"),Night,SysName(S),*What,LsLive.Used,LsLive.SlotsN);
 return true;
}
S47J::FObj S47LoudSlots::Save()
{
 S47J::FObj O=S47LoudSlotsLocal::LsLive.Save();
 if(O.IsValid()){const S47J::FObj Shape=S47NightShape::Save();if(Shape.IsValid())S47J::Set(O,TEXT("shape"),Shape);} // NIGHT-SHAPE-20261203 (switch 0: none, the book as before)
 return O;
}
void S47LoudSlots::Load(const S47J::FObj& O)
{
 S47NightTally::Reset(); // NIGHT-TALLY-20261203 (review 4): a Continue (or a new game) has nothing in progress
 S47LoudSlotsLocal::LsLive.Load(O);
 S47NightShape::Load(S47J::Obj(O,TEXT("shape"))); // NIGHT-SHAPE-20261203: the phase a Continue resumes in (an older save: the night's shape begins again from its clock)
 if(!S47NightBudget::On())S47LoudSlotsLocal::LsLive.bPoints=false; // NIGHT-BUDGET-20261203 (review): the switch 0 on a Continue: the slots
 if(S47LoudSlotsLocal::LsLive.Night>0)UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d resumed from the save (%d of %d used)"),S47LoudSlotsLocal::LsLive.Night,S47LoudSlotsLocal::LsLive.Used,S47LoudSlotsLocal::LsLive.SlotsN);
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
 if(LsArc(S,What,Night))bExempt=true; // NIGHT-BUDGET-20261203 (review): the Arc's scene on its night never gives way
 // NIGHT-SHAPE-20261203 (s47.night.Shape): tonight's phase refuses a live ask out of its place (Quiet, signs only before the Peak, nothing
 // loud on the way home but the Peak's chase, the Afterglow's one small sign); exempt acts and a plan's ask (no hour) never (logged there)
 if(!LsLive.Had(S,What)&&S47NightShape::Refuses(S,Night,NightHour,bExempt,What))return false;
 // NIGHT-TALLY-20261203 (s47.night.OneTally): another loud act in progress refuses a live ask (not itself, not an exempt one; logged there)
 if(!LsLive.Had(S,What)&&S47NightTally::Stacks(S,Night,NightHour,bExempt,What))return false;
 if(LsLive.May(S,What,NightHour,bExempt))return true;
 const FString K=LsKey(S,What);
 if(!LsLive.Refused.Contains(K))
 {
  LsLive.Refused.Add(K);
  if(LsLive.bPoints) // NIGHT-BUDGET-20261203
  {
   const S47NightBudget::FCost C=S47NightBudget::CostOf(S,What);
   if(S47NightBudget::TooEarly(C,Night,NightHour)){UE_LOG(LogTemp,Display,TEXT("S47: night budget %d: %s %s refused: too early (from night %d%s)"),Night,SysName(S),*What,C.Earliest,S47NightBudget::Near(C)?TEXT(", near contact not before night 5 and 22:00"):TEXT(""));}
   else {UE_LOG(LogTemp,Display,TEXT("S47: night budget %d: %s %s refused: costs %d, %d of %d spent, %d held for the Hive's plan"),Night,SysName(S),*What,C.Points,LsLive.Spent,LsLive.Budget,LsLive.HeldPointsAbove(S,NightHour));}
  }
  else {UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d %s %s refused (%d of %d used, %d held for the Hive's plan)"),Night,SysName(S),*What,LsLive.Used,LsLive.SlotsN,LsLive.HeldAbove(S,NightHour));}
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
void S47LoudSlots::Took(ESys S,int32 Night,bool bExempt,const FString& What,bool bAwaitSight)
{
 using namespace S47LoudSlotsLocal;
 if(!On()||Night<=0)return;
 LsEnsure(Night);
 if(LsLive.Had(S,What))return;
 const bool bArc=LsArc(S,What,Night); // NIGHT-BUDGET-20261203 (review): exempt, its cost only written down
 if(bArc)bExempt=true;
 LsLive.Took(S,What,bExempt,bArc);
 if(bAwaitSight)LsLive.PendingSight.Add(LsKey(S,What));
 else S47NightShape::NoteTook(S,Night,What,bExempt);
 UE_LOG(LogTemp,Display,TEXT("S47: loud slots: night %d %s %s claims a slot (%d of %d%s)"),Night,SysName(S),*What,LsLive.Used,LsLive.SlotsN,bExempt?TEXT(", exempt: never refused"):TEXT(""));
 if(LsLive.bPoints){UE_LOG(LogTemp,Display,TEXT("S47: night budget %d: %s %s spends %d (%d of %d)"),Night,SysName(S),*What,S47NightBudget::CostOf(S,What).Points,LsLive.Spent,LsLive.Budget);} // NIGHT-BUDGET-20261203
 // NIGHT-TALLY-20261203 (s47.night.OneTally): it has begun, it is in progress for its system's usual length. Not the cryptids (the Hive
 // author claims an early night when it plans it, before it is out: S47Cryptid::Frame keeps them while they are held) nor the spine
 // (FS47Happenings::StepSpineBeats keeps its acts while they hold the ground).
 if(S!=ESys::Cryptid&&S!=ESys::Spine)S47NightTally::Begin(S,Night,What,bExempt);
}
void S47LoudSlots::ConfirmSight(ESys S,int32 Night,const FString& What)
{
 using namespace S47LoudSlotsLocal;
 const FString Key=LsKey(S,What);
 if(LsLive.Night==Night&&LsLive.PendingSight.Remove(Key)>0)
  S47NightShape::NoteTook(S,Night,What,LsLive.ExemptKeys.Contains(Key));
}
void S47LoudSlots::Dawn(double Clock)
{
 using namespace S47LoudSlotsLocal;
 // night N runs 08:00 on day N to 08:00 on day N+1 (S47NightTally::NightOfClock): its dawn is 06:00 on day N+1
 if(LsLive.Night>0&&!LsLive.bSaid&&FMath::IsFinite(Clock)&&Clock>=double(LsLive.Night)*86400.+6.*3600.)LsSay();
}
const S47LoudSlots::FNight& S47LoudSlots::Tonight(){return S47LoudSlotsLocal::LsLive;}
S47LoudSlots::FNight S47LoudSlots::SwapForTest(const FNight& In){const FNight Old=S47LoudSlotsLocal::LsLive;S47LoudSlotsLocal::LsLive=In;return Old;}
FString S47LoudSlots::Readout()
{
 using namespace S47LoudSlotsLocal;
 if(!On())return TEXT("loud slots off (s47.hive.LoudSlots 0 or no Hive): every claim granted, as before");
 if(LsLive.Night<=0)return TEXT("loud slots: no night begun yet");
 TArray<FString> Held;
 for(int32 I=0;I<SysN;++I)if(LsLive.bExpect[I])Held.Add(FString::Printf(TEXT("%s at %02d:%02d"),SysName(ESys(I)),int32(LsLive.Planned[I])%24,int32(FMath::Fmod(LsLive.Planned[I],1.)*60.)));
 FString Out=FString::Printf(TEXT("loud slots night %d: %d of %d used (%s); held for the plan near its hour: %s; refused: %s"),LsLive.Night,LsLive.Used,LsLive.SlotsN,
  LsLive.Said.IsEmpty()?TEXT("nothing yet"):*FString::Join(LsLive.Said,TEXT(", ")),Held.IsEmpty()?TEXT("none"):*FString::Join(Held,TEXT(", ")),
  LsLive.Refused.IsEmpty()?TEXT("none"):*FString::Join(LsLive.Refused,TEXT(", ")));
 // NIGHT-TALLY-20261203: what is in progress now (only with s47.night.OneTally: the readout is as before without it)
 if(S47NightTally::OneTallyOn()){const FString Now=S47NightTally::ActiveText();Out+=FString::Printf(TEXT("; in progress: %s"),Now.IsEmpty()?TEXT("none"):*Now);}
 if(LsLive.bPoints)Out+=FString::Printf(TEXT("; %s"),*S47NightBudget::Line(LsLive)); // NIGHT-BUDGET-20261203
 return Out;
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
 // 2. the plan's order holds slots near the planned hour; exempt acts are never refused and count
 {
  FNight N;ESys Order[SysN];OrderFor(S47HiveCore::TDrawOut,Order);
  N.Begin(10,1,Order,false);N.Expect(ESys::Hook,true,23.);
  const bool bBefore=N.May(ESys::Dread,TEXT("WrongCall"),22.,false); // (an hour before the hook's hour its hold does not count)
  const bool bHeld=!N.Claim(ESys::Dread,TEXT("WrongCall"),23.,false);
  const bool bLapse=N.Claim(ESys::Dread,TEXT("WrongCall"),23.8,false)&&N.Used==1;
  const bool bFull=!N.Claim(ESys::Hook,TEXT("cattle_ring"),27.,false);
  const bool bMust=N.Claim(ESys::Dread,TEXT("NightOperator"),27.5,true)&&N.Used==2&&N.Exempt==1;
  const bool bAgain=N.Claim(ESys::Dread,TEXT("WrongCall"),28.,false)&&N.Used==2;
  FNight Back;Back.Load(N.Save());
  const bool bSaved=Back.Night==10&&Back.Used==2&&Back.Exempt==1&&Back.Had(ESys::Dread,TEXT("WrongCall"))&&!Back.May(ESys::Trope,TEXT("pacer"),28.,false);
  N.Untake(ESys::Dread,TEXT("NightOperator"));
  const bool bUntake=N.Used==1&&N.Exempt==0&&!N.Had(ESys::Dread,TEXT("NightOperator"));
  FNight H;H.Begin(10,1,Order,false);H.Expect(ESys::Trope);
  const bool bFirst=H.Claim(ESys::Hook,TEXT("cattle_ring"),23.,false); // (the hook before the trope in drawing out)
  FNight O;O.Begin(13,1,Order,true);
  const bool bOwn=O.Used==1&&O.Exempt==1&&!O.Claim(ESys::Trope,TEXT("pacer"),27.,false)&&O.Claim(ESys::Dread,TEXT("must"),27.,true);
  Check(bBefore&&bHeld&&bLapse&&bFull&&bMust&&bAgain&&bFirst&&bOwn,TEXT("a system after the plan's expected one waits only within 45 minutes of its planned hour; the slot spent, the next is refused; an exempt act always comes and counts; a claim again is free; the night's own act counts"));
  Check(bSaved&&bUntake,TEXT("the night's state survives a save and load (a Continue never resets the budget); a slot given back is free again"));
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
    if(LsRoll(Seed,Night,8)<.35f){Asks.Add({ESys::Light,TEXT("farm_lights"),21.+4.*LsRoll(Seed,Night,9),false,LsRoll(Seed,Night,10)<.7f});}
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
    for(const FAsk& A:Asks)if(N.bExpect[int32(A.S)])N.Planned[int32(A.S)]=A.From; // (the plan's hour for each)
    // the night by the hour: every asker asks again each quarter hour until 05:00 (the modules do: the tropes each half second)
    int32 Asked=0;
    for(double Hour=20.;Hour<=29.;Hour+=.25)
     for(FAsk& A:Asks)
     {
      if(!A.bComes)continue; // (expected, never comes: it holds near its hour)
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
 // 4. with the real ledger (S47Dread30::FLedger) and the Hive's holds: a player who stays at SARO all of week 2, while the Hive plans a
 // hook out on the land and a trope on the road (neither ever comes), still gets the night's loud act whenever the ledger offers one
 {
  using S47Dread30::FLedger;
  bool bGot=true;int32 Offered=0,Landed=0;
  const FName SaroBeats[]={FName(TEXT("WrongCall")),FName(TEXT("ArrayFaces")),FName(TEXT("LightsFail")),FName(TEXT("NightOperator")),FName(TEXT("EmptyChair"))};
  for(int32 Seed=1;Seed<=40;++Seed)
  {
   FLedger L;
   for(int32 Night=1;Night<=14;++Night)
   {
    S47Dread30::FIn In;In.bOn=true;In.Seed=Seed;In.Night=Night;In.bQuiet=In.bRhythm=In.bBig=true;
    In.BigNight=[](int32 Nt){return Nt==12||Nt==13;};
    ESys Order[SysN];OrderFor(S47HiveCore::TDrawOut,Order);
    const bool bOwn=Night==5||Night==12||Night==13||Night==3;
    FNight N;N.Begin(Night,Slots(Night),Order,bOwn&&Night!=3);
    if(Night>=8){N.Expect(ESys::Hook,true,23.);N.Expect(ESys::Trope,true,22.5);}
    bool bOffer=false,bTook=false;
    for(double Hour=22.;Hour<=29.&&!bTook;Hour+=.25)
     for(const FName& Beat:SaroBeats)
     {
      In.Hour=Hour;int32 V=-1;bool bLie=false;
      if(!L.Want(In,Beat,V,&bLie))continue;
      bOffer=true;
      const S47Dread30::FDef* D=S47Dread30::DefOf(Beat);
      const bool bExempt=(D&&L.Due(*D,Night,true))||Night<S47Dread30::FirstNight;
      if(!N.May(ESys::Dread,Beat.ToString(),Hour,bExempt))continue;
      N.Took(ESys::Dread,Beat.ToString(),bExempt);L.Did(Night,Beat,V,bLie);
      bTook=true;break;
     }
    if(Night>=8&&Night<=14&&bOffer){++Offered;if(bTook)++Landed;else bGot=false;}
   }
  }
  Check(bGot&&Offered>0,FString::Printf(TEXT("the real ledger with the Hive's holds: staying at SARO in week 2, every night the ledger offers a beat gets it (%d of %d nights over 40 seeds); the hook and the trope that never come hold only near their hour"),Landed,Offered));
 }
 // 5. the switch: 0 grants everything and counts nothing
 {
  SetForTest(0);
  const int32 UsedBefore=LsLive.Used,NightBefore=LsLive.Night;
  const bool bFree=Claim(ESys::Trope,7,23.,false,TEXT("pacer"))&&Claim(ESys::Dread,7,23.,false,TEXT("WrongCall"))&&May(ESys::Light,7,23.,false,TEXT("farm_lights"))&&LsLive.Used==UsedBefore&&LsLive.Night==NightBefore;
  SetForTest(-1);
  Check(bFree,TEXT("s47.hive.LoudSlots 0: every claim granted, nothing counted (as before)"));
 }
 return bOk;
}
