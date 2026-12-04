// NIGHT-BUDGET-20261203: a point budget a night, a cost and an earliest night per kind (see the header).
#include "S47NightBudget.h"
#include "S47AnchorActs.h"
#include "S47GateLight.h"
#include "S47TownAnchors.h"
#include "HAL/IConsoleManager.h"
#include "S47Hive.h"
#include "S47HiveCore.h"
#include "S47LightAct.h"
#include "S47NightTally.h"
#include "S47Dread30.h"
#include "S47Cryptid.h"

namespace S47NightBudgetLocal
{
 TAutoConsoleVariable<int32> NbCvOn(TEXT("s47.night.Budget"),1,TEXT("NIGHT-BUDGET-20261203 (NattForNatt PLAN item 9): 1 the loud slots also spend points: each act costs by how close it comes (a distant light 1, a light over SARO or a glimpse 2, a close craft 3, near contact 4), each kind has an earliest night (near contact never before night 5 nor 22:00), and each night has a budget (week 1 2, week 2 3, week 3 4-5, week 4 6-7, 28-29 six, 30 three), half on a calm night and the night after one with its own act; never more acts than the old slots (nights 1-14) or the slots + 1 (after); the Hive's plan order is drawn from its seed per night. Exempt acts count and are never refused; no stacking as before. Logs 'S47: night budget N: spent X of Y (kind:cost, ...)' at dawn. Needs s47.hive.LoudSlots. 0: the slot caps exactly as before."));
 int32 NbForce=-1;
 // the key's what ("light:farm_lights" -> "farm_lights"; "own" stays)
 FString NbWhat(const FString& Key){int32 C=INDEX_NONE;return Key.FindChar(TEXT(':'),C)?Key.Mid(C+1):Key;}
}

bool S47NightBudget::On()
{
 using namespace S47NightBudgetLocal;
 return (NbForce>=0?NbForce!=0:NbCvOn.GetValueOnGameThread()!=0)&&S47LoudSlots::On();
}
void S47NightBudget::SetForTest(int32 OnNow){S47NightBudgetLocal::NbForce=OnNow<0?-1:(OnNow!=0?1:0);}

// ---------------------------------------------------------------- the cost table (pure)

S47NightBudget::FCost S47NightBudget::CostOf(S47LoudSlots::ESys S,const FString& What)
{
 using S47LoudSlots::ESys;
 const auto Mk=[](int32 P,int32 E){FCost C;C.Points=P;C.Earliest=E;return C;};
 switch(S)
 {
 case ESys::Light:
  // farm_lights, town_lights and the formations are lights far off (1); flyover and response_lights come over SARO (2)
  return S47LightAct::FormOf(What)==S47LightAct::EForm::OverSaro?Mk(2,1):Mk(1,1);
 case ESys::Trope:
  // (S47UfoTropes::Hard's own nights: the pacer and the dogs from 2, the radio and the shadow from 5, the answer from week 2, sleep 22)
  if(What==TEXT("sleep"))return Mk(NearCost,22);        // the figure in SARO's doorway: near contact
  if(What==TEXT("pacer")||What==TEXT("dogs"))return Mk(2,2);
  if(What==TEXT("shadow"))return Mk(2,5);
  if(What==TEXT("radio"))return Mk(1,5);
  if(What==TEXT("answer"))return Mk(1,8);
  return Mk(1,1);                                         // devices, compass, odometer: small signs
 case ESys::Glimpse:
 {
  // ANCHOR-TOWN-20261204: Caliche's anchors claim with their id (S47TownAnchors: a sound or a light far off 1, a body or its shadow 2)
  int32 TownPts=0,TownFirst=1;
  if(S47TownAnchors::CostFor(What,TownPts,TownFirst))return Mk(TownPts,TownFirst);
  // ANCHOR-ACTS-20261204: the station's and the road's anchors' acts claim with their key (S47AnchorActs: 1 a light far off or a sound, 2 a body, 3 one at SARO while hiding)
  if(S47AnchorActs::CostFor(What,TownPts,TownFirst))return Mk(TownPts,TownFirst);
  // GATE-LIGHT-20261205: the light behind the truck on the way home 1, the one that comes over SARO on night 15 2 (S47GateLight)
  if(S47GateLight::CostFor(What,TownPts,TownFirst))return Mk(TownPts,TownFirst);
  return Mk(2,2);                                         // the tall one at the PC screen (S47ScreenTall: from night 2)
 }
 case ESys::Craft:return Mk(3,8);                         // the weekly close craft (from week 2)
 case ESys::Flood:return Mk(NearCost,15);                 // light floods SARO's windows (S47UfoClose: from night 15)
 case ESys::Cryptid:return Mk(NearCost,NearNight);        // a cryptid scene: a body near
 case ESys::Spine:return Mk(OwnCost,1);                   // the night's own act
 case ESys::Dread:
 {
  // the ledger's beats at SARO: the phone, the walkie, the tape and notes are small (1); the dishes turning, the operator, the lamps,
  // the lights failing, the empty chair (2). (Their own first nights stay the ledger's: S47Dread30::FDef::MinNight.)
  static const TCHAR* const Two[]={TEXT("ArrayFaces"),TEXT("NightOperator"),TEXT("LightsFail"),TEXT("EmptyChair"),TEXT("TruckPulse"),TEXT("LampsDie")};
  for(const TCHAR* T:Two)if(What==T)return Mk(2,1);
  return Mk(1,1);
 }
 case ESys::Hook:
 {
  // the lure's hook act: the Hive catalog's tier (1 a hint to 4), danger near contact; its first night the catalog's
  const int32 I=What.IsEmpty()?-1:S47Hive::Find(FName(*What));
  const TArray<S47HiveCore::FAct>& A=S47Hive::Catalog();
  if(!A.IsValidIndex(I))return Mk(3,1);
  const S47HiveCore::FAct& X=A[I];
  const int32 P=X.Level==S47HiveCore::LDanger?NearCost:FMath::Clamp(int32(X.Tier),1,NearCost);
  return Mk(P,FMath::Max(1,int32(X.FromNight)));
 }
 default:return Mk(2,1);
 }
}
bool S47NightBudget::Near(const FCost& C){return C.Points>=NearCost;}
bool S47NightBudget::TooEarly(const FCost& C,int32 Night,double NightHour)
{
 if(Night<C.Earliest)return true;
 if(!Near(C))return false;
 return Night<NearNight||(NightHour>=0&&NightHour<NearHour); // (Tom 17 and 22 Nov: near contact never before night 5 nor before 22:00)
}

// ---------------------------------------------------------------- the curve (pure)

int32 S47NightBudget::Curve(int32 Night)
{
 // (review: the old slots' shape is the ceiling; silence first)
 if(Night<=7)return 2;   // week 1 (with night <= 0)
 if(Night<=14)return 3;  // week 2
 if(Night<=18)return 4;  // week 3
 if(Night<=21)return 5;
 if(Night<=24)return 6;  // week 4
 if(Night<=27)return 7;
 if(Night<=29)return 6;  // the finale: the story's own (3) and as much again for the Hive
 if(Night==30)return 3;  // the departure alone
 return 7;
}
int32 S47NightBudget::CountCap(int32 Night,int32 SlotsN){return Night<=14?SlotsN:SlotsN+1;}
bool S47NightBudget::Calm(bool bQuiet,int32 Night,bool bOwnTonight,bool bAfterOwn){return bQuiet||(bAfterOwn&&!bOwnTonight&&Night<28);}
bool S47NightBudget::ArcScene(const FString& What,int32 Seed,int32 Night,bool bArc)
{
 if(!bArc||Night<=0)return false;
 // (the keys the cryptid scenes and the Hive author claim by: S47EarlyJN's letters, S47Cryptid's "night:" ground ids without the prefix)
 if(What==TEXT("M")||What==TEXT("redhill"))return Night==S47Cryptid::ArcRedHill;
 if(What==TEXT("J")||What==TEXT("grade"))return Night==S47Cryptid::ArcGrade;
 if(What==TEXT("hitchhiker"))return Night==S47Cryptid::HitchNight(Seed);
 if(What==TEXT("shadow_man")||What==TEXT("figure_near")||What==TEXT("shade")||What==TEXT("shadow"))
  return (Night>=22&&Night<=S47Cryptid::ArcShadowLast)||Night==S47Cryptid::StandNight;
 return false;
}
bool S47NightBudget::ExemptFor(bool bPoints,S47LoudSlots::ESys S,const FString& What,int32 Seed,int32 Night,bool bArc,bool bExempt)
{
 return bExempt||(bPoints&&S==S47LoudSlots::ESys::Cryptid&&ArcScene(What,Seed,Night,bArc));
}
int32 S47NightBudget::BudgetFor(int32 Night,bool bCalm)
{
 const int32 B=Curve(Night);
 return bCalm?FMath::Max(1,B/2):B;
}

// ---------------------------------------------------------------- the order (pure)

void S47NightBudget::OrderTonight(bool bOn,uint8 Tactic,int32 Seed,int32 Night,S47LoudSlots::ESys* Out)
{
 using S47LoudSlots::ESys;
 using S47LoudSlots::SysN;
 S47LoudSlots::OrderFor(Tactic,Out);
 if(!bOn)return; // (the old order exactly)
 float Key[SysN];
 for(int32 I=0;I<SysN;++I)
  Key[int32(Out[I])]=Out[I]==ESys::Spine?1e6f:float(I)+OrderSpread*S47NightTally::DrawWith(Seed,Night,S47NightTally::SaltOf(SaltOrder,int32(Out[I])));
 // (stable: a tie keeps the tactic's order)
 for(int32 I=1;I<SysN;++I)
  for(int32 J=I;J>0&&Key[int32(Out[J])]<Key[int32(Out[J-1])];--J)Swap(Out[J],Out[J-1]);
}

FString S47NightBudget::Line(const S47LoudSlots::FNight& N)
{
 TArray<FString> Items;
 for(int32 I=0;I<N.SpentKeys.Num();++I)
  Items.Add(FString::Printf(TEXT("%s:%d%s"),*S47NightBudgetLocal::NbWhat(N.SpentKeys[I]),N.SpentPts.IsValidIndex(I)?N.SpentPts[I]:0,N.ReportKeys.Contains(N.SpentKeys[I])?TEXT(" arc"):TEXT("")));
 return FString::Printf(TEXT("night budget %d: spent %d of %d (%s)"),N.Night,N.Spent,N.Budget,Items.IsEmpty()?TEXT("nothing"):*FString::Join(Items,TEXT(", ")));
}

// ---------------------------------------------------------------- the self-test (pure, bounded)

namespace S47NightBudgetLocal
{
 using S47LoudSlots::ESys;
 struct FAsk{ESys S;const TCHAR* What;double From;bool bExempt;};
 // a night's asks for a seed (the self-test's: what the modules ask, at their hours; must beats exempt)
 TArray<FAsk> NbAsks(int32 Seed,int32 Night)
 {
  const auto R=[Seed,Night](uint32 Salt){return S47NightTally::DrawWith(Seed,Night,0x4e425400u+Salt);};
  TArray<FAsk> A;
  if(R(1)<.5f)A.Add({ESys::Light,R(2)<.5f?TEXT("farm_lights"):TEXT("flyover"),21.+4.*R(3),false});
  if(R(4)<.5f)A.Add({ESys::Trope,R(5)<.4f?TEXT("pacer"):R(5)<.8f?TEXT("radio"):TEXT("sleep"),21.+5.*R(6),false});
  if(R(7)<.2f)A.Add({ESys::Glimpse,TEXT("screen_tall"),20.+6.*R(8),false});
  if(Night>=8&&R(9)<.35f)A.Add({ESys::Craft,TEXT("pass"),22.25+3.*R(10),Night%7==0});
  if(Night>=15&&R(11)<.2f)A.Add({ESys::Flood,TEXT("saro_windows"),22.5+4.*R(12),false});
  if(R(13)<.2f)A.Add({ESys::Cryptid,TEXT("early"),20.5+3.*R(14),false});
  if(Night>=5&&R(15)<.4f)A.Add({ESys::Dread,R(16)<.5f?TEXT("WrongCall"):TEXT("ArrayFaces"),22.+3.*R(17),R(18)<.3f});
  if(Night>=8&&R(19)<.4f)A.Add({ESys::Hook,TEXT("nb_test_hook"),22.5+2.*R(20),false});
  return A;
 }
 // the old rule exactly (S47LoudSlots before NIGHT-BUDGET): Used + held above < slots
 struct FOld
 {
  int32 Night=0,SlotsN=0,Used=0;uint8 Rank[S47LoudSlots::SysN]={};bool bExpect[S47LoudSlots::SysN]={};double Planned[S47LoudSlots::SysN]={};TArray<FString> Granted;
  bool Claim(ESys S,const FString& What,double Hour,bool bExempt)
  {
   const FString K=FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(S),*What);
   if(Granted.Contains(K))return true;
   int32 Held=0;
   for(int32 I=0;I<S47LoudSlots::SysN;++I)if(I!=int32(S)&&bExpect[I]&&Rank[I]<Rank[int32(S)]&&(Hour<0||FMath::Abs(Hour-Planned[I])<=S47LoudSlots::HoldWindow))++Held;
   if(!bExempt&&Used+Held>=SlotsN)return false;
   Granted.Add(K);++Used;bExpect[int32(S)]=false;return true;
  }
 };
 // a month for a seed: each night's asks each quarter hour; the decisions as text ("night:sys:what@hour=1/0"); bPoints the budget
 FString NbMonth(int32 Seed,bool bPoints,bool bOld,bool& bNeverOver,bool& bNeverEarly,bool& bExemptAlways,int32& Granted,int32& Refused)
 {
  FString Out;
  for(int32 Night=1;Night<=30;++Night)
  {
   const bool bOwn=Night==5||Night==12||Night==13||Night==18||Night==25||Night==26||Night>=27;
   const bool bCalm=Night==6||Night==14||Night==19||Night==26||Night==9;
   const uint8 Tactic=uint8(S47NightTally::DrawWith(Seed,Night,0x4e425441u)*7.f)%7;
   ESys Order[S47LoudSlots::SysN];S47NightBudget::OrderTonight(bPoints,Tactic,Seed,Night,Order);
   S47LoudSlots::FNight N;N.Begin(Night,S47LoudSlots::Slots(Night),Order,bOwn);
   if(bPoints)N.UseBudget(S47NightBudget::BudgetFor(Night,bCalm));
   FOld O;O.Night=Night;O.SlotsN=S47LoudSlots::Slots(Night);O.Used=bOwn?1:0;if(bOwn)O.Granted.Add(TEXT("own"));
   for(int32 I=0;I<S47LoudSlots::SysN;++I){O.Rank[int32(Order[I])]=uint8(I);O.Planned[I]=S47LoudSlots::DefaultPlanned;}
   const TArray<FAsk> Asks=NbAsks(Seed,Night);
   for(const FAsk& A:Asks)if(A.S==ESys::Hook||A.S==ESys::Craft){N.Expect(A.S,true,A.From,A.What);O.bExpect[int32(A.S)]=true;O.Planned[int32(A.S)]=A.From;}
   for(double Hour=20.;Hour<=29.;Hour+=.25)
    for(const FAsk& A:Asks)
    {
     if(Hour<A.From||N.Had(A.S,A.What))continue;
     const int32 SpentBefore=N.Spent,UsedBefore=N.Used;
     const bool bGot=bOld?O.Claim(A.S,A.What,Hour,A.bExempt):N.Claim(A.S,A.What,Hour,A.bExempt);
     if(bOld&&bGot)N.Took(A.S,A.What,A.bExempt); // (the reference's grant mirrored, so Had stops the next ask)
     Out+=FString::Printf(TEXT("%d:%s:%s@%.2f=%d;"),Night,S47LoudSlots::SysName(A.S),A.What,Hour,bGot?1:0);
     if(bGot)++Granted;else ++Refused;
     if(bPoints&&bGot)
     {
      const S47NightBudget::FCost C=S47NightBudget::CostOf(A.S,A.What);
      if(!A.bExempt&&SpentBefore+C.Points>N.Budget)bNeverOver=false;
      if(!A.bExempt&&S47NightBudget::TooEarly(C,Night,Hour))bNeverEarly=false;
      if(!A.bExempt&&UsedBefore>=(Night<=14?S47LoudSlots::Slots(Night):S47LoudSlots::Slots(Night)+1))bNeverOver=false; // (review: never more acts)
     }
     if(A.bExempt&&!bGot)bExemptAlways=false;
    }
  }
  return Out;
 }
}

bool S47NightBudget::SelfTest(TArray<FString>& Lines)
{
 using namespace S47NightBudgetLocal;
 using S47LoudSlots::ESys;
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s night budget: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 // 1. the curve, nights 1-30, and the rhythm
 {
  static const int32 Want[31]={0,2,2,2,2,2,2,2,3,3,3,3,3,3,3,4,4,4,4,5,5,5,6,6,6,7,7,7,6,6,3};
  bool bCurve=true,bRise=true;FString Got;
  for(int32 N=1;N<=30;++N){bCurve&=Curve(N)==Want[N];Got+=FString::Printf(TEXT("%d%s"),Curve(N),N<30?TEXT(","):TEXT(""));}
  for(int32 N=2;N<=27;++N)bRise&=Curve(N)>=Curve(N-1);
  const bool bCalm=BudgetFor(1,true)==1&&BudgetFor(10,true)==1&&BudgetFor(27,true)==3&&BudgetFor(30,true)==1&&BudgetFor(13,false)==3
   &&Calm(true,10,true,false)&&Calm(false,13,false,true)&&!Calm(false,13,true,true)&&!Calm(false,28,false,true)&&!Calm(false,9,false,false);
  bool bCap=true;for(int32 N=1;N<=30;++N)bCap&=CountCap(N,S47LoudSlots::Slots(N))==(N<=14?S47LoudSlots::Slots(N):S47LoudSlots::Slots(N)+1);
  // the night after one with its own act knows it (recorded as that night ends, saved); a night skipped forgets it
  ESys Ord[S47LoudSlots::SysN];S47LoudSlots::OrderFor(S47HiveCore::TWatchFar,Ord);
  S47LoudSlots::FNight P;P.Begin(12,1,Ord,true);P.Begin(13,1,Ord,false);
  const bool bAfter=P.bAfterOwn;S47LoudSlots::FNight PB;PB.Load(P.Save());
  P.Begin(14,1,Ord,false);const bool bNotAfter=!P.bAfterOwn;P.Begin(16,1,Ord,true);P.Begin(18,1,Ord,false);
  const bool bAfterSaved=bAfter&&PB.bAfterOwn&&bNotAfter&&!P.bAfterOwn;
  Lines.Add(FString::Printf(TEXT("ok night budget: the curve nights 1-30: %s"),*Got));
  Check(bCurve&&bRise&&bCalm&&bCap&&bAfterSaved,TEXT("week 1 2, week 2 3, week 3 4-5, week 4 6-7 (never falling), 28-29 six, 30 three; a calm night or the night after one with its own act half (not a night with its own, not 28-30), at least 1, the after recorded and saved; at most the old slots of acts on 1-14, the slots + 1 after"));
 }
 // 2. the cost table and the earliest-night rule
 {
  const FCost Farm=CostOf(ESys::Light,TEXT("farm_lights")),Fly=CostOf(ESys::Light,TEXT("flyover")),Screen=CostOf(ESys::Glimpse,TEXT("screen_tall"));
  const FCost Pass=CostOf(ESys::Craft,TEXT("pass")),Sleep=CostOf(ESys::Trope,TEXT("sleep")),Flood=CostOf(ESys::Flood,TEXT("saro_windows"));
  const FCost Cry=CostOf(ESys::Cryptid,TEXT("J")),Radio=CostOf(ESys::Trope,TEXT("radio")),Pacer=CostOf(ESys::Trope,TEXT("pacer"));
  bool bTable=Farm.Points==1&&Fly.Points==2&&Screen.Points==2&&Pass.Points==3&&Sleep.Points==4&&Flood.Points==4&&Cry.Points==4&&Radio.Points==1&&Pacer.Points==2
   &&CostOf(ESys::Dread,TEXT("WrongCall")).Points==1&&CostOf(ESys::Dread,TEXT("ArrayFaces")).Points==2&&CostOf(ESys::Spine,TEXT("lead_row")).Points==OwnCost
   &&CostOf(ESys::Hook,TEXT("nb_no_such_act")).Points==3;
  const bool bEarly=TooEarly(Cry,4,23.)&&TooEarly(Cry,6,21.5)&&!TooEarly(Cry,6,23.)&&!TooEarly(Cry,6,-1.)&&TooEarly(Flood,14,23.)&&!TooEarly(Flood,15,22.5)
   &&TooEarly(Sleep,21,23.)&&TooEarly(Radio,4,23.)&&!TooEarly(Radio,5,21.)&&!TooEarly(Farm,1,20.)&&TooEarly(Pass,7,23.)&&!TooEarly(Pass,8,23.);
  // the catalog's hooks: a tier 1-4 cost, never before the act's own first night
  bool bHooks=true;int32 Hooks=0;
  for(const S47HiveCore::FAct& X:S47Hive::Catalog())
  {
   if(!X.Id)continue;
   const FCost C=CostOf(ESys::Hook,X.Id);++Hooks;
   bHooks&=C.Points>=1&&C.Points<=NearCost&&C.Earliest>=FMath::Max(1,int32(X.FromNight))&&(X.Level!=S47HiveCore::LDanger||C.Points==NearCost);
  }
  // (review) the dread beats named in the table are the ledger's real beat ids, and every ledger beat costs 1 or 2
  bool bDreadIds=true;int32 Beats=0;
  for(const TCHAR* Id:{TEXT("ArrayFaces"),TEXT("NightOperator"),TEXT("LightsFail"),TEXT("EmptyChair"),TEXT("TruckPulse"),TEXT("LampsDie"),TEXT("WrongCall")})
   bDreadIds&=S47Dread30::DefOf(FName(Id))!=nullptr&&CostOf(ESys::Dread,Id).Points==(FCString::Strcmp(Id,TEXT("WrongCall"))==0?1:2);
  for(const S47Dread30::FDef& D:S47Dread30::Defs()){const int32 P=CostOf(ESys::Dread,D.Beat).Points;bDreadIds&=P==1||P==2;++Beats;}
  bTable&=bDreadIds&&Beats>=13;
  Check(bTable,TEXT("costs: a distant light 1, a light over SARO 2, the screen's glimpse 2, the craft 3, sleep visit, flood and cryptid 4 (near), the radio 1, the pacer 2, a phone beat 1, the dishes 2, the night's own 3"));
  Check(bEarly&&bHooks,FString::Printf(TEXT("earliest night: near contact never before night 5 nor 22:00 (a plan's ask without an hour only by night), the flood from 15, sleep from 22, the radio from 5, the craft from 8; %d catalog hooks by tier, never before their first night"),Hooks));
 }
 // 3. one night's points: spent in order, refused past the budget, exempt always, given back, the spine's own act, a save
 {
  ESys Order[S47LoudSlots::SysN];S47LoudSlots::OrderFor(S47HiveCore::TWatchFar,Order);
  S47LoudSlots::FNight N;N.Begin(22,S47LoudSlots::Slots(22),Order,false);N.UseBudget(BudgetFor(22,false)); // (6 points, at most 4 acts)
  const bool bSpend=N.Budget==6&&N.Claim(ESys::Light,TEXT("farm_lights"),23.,false)&&N.Claim(ESys::Glimpse,TEXT("screen_tall"),23.,false)&&N.Claim(ESys::Trope,TEXT("pacer"),23.,false)&&N.Spent==5
   &&!N.Claim(ESys::Light,TEXT("flyover"),23.,false)&&N.Claim(ESys::Trope,TEXT("radio"),23.,false)&&N.Spent==6&&N.Used==4;
  const bool bMust=N.Claim(ESys::Dread,TEXT("NightOperator"),24.,true)&&N.Spent==8&&N.Used==5;
  N.Untake(ESys::Trope,TEXT("radio"));
  const bool bBack=N.Spent==7&&!N.Had(ESys::Trope,TEXT("radio"));
  const FString L=Line(N);
  const bool bLine=L==TEXT("night budget 22: spent 7 of 6 (farm_lights:1, screen_tall:2, pacer:2, NightOperator:2)");
  // the count: on night 10 (one slot) a second act is refused whatever the points
  S47LoudSlots::FNight Cnt;Cnt.Begin(10,S47LoudSlots::Slots(10),Order,false);Cnt.UseBudget(20);
  const bool bCount=Cnt.Claim(ESys::Light,TEXT("farm_lights"),23.,false)&&!Cnt.Claim(ESys::Glimpse,TEXT("screen_tall"),23.,false)&&Cnt.Spent==1;
  S47LoudSlots::FNight Back;Back.Load(N.Save());
  const bool bSaved=Back.bPoints&&Back.Budget==6&&Back.Spent==7&&Back.SpentKeys==N.SpentKeys&&!Back.May(ESys::Light,TEXT("town_lights"),23.,false)&&Line(Back)==L;
  // an older save's book (no points): the slots' rule until the next night
  S47J::FObj Old=N.Save();Old->RemoveField(TEXT("points"));Old->RemoveField(TEXT("spentKeys"));
  S47LoudSlots::FNight Older;Older.Load(Old);
  const bool bOlder=!Older.bPoints&&Older.Spent==0&&Older.Night==22;
  // the spine's own act: its cost and as much more, so the Hive keeps its points (night 16: 4 points, 2 slots + the spine's + 1)
  S47LoudSlots::FNight Sp;Sp.Begin(16,S47LoudSlots::Slots(16),Order,false);Sp.UseBudget(BudgetFor(16,false));
  Sp.TookOwn(ESys::Spine,TEXT("lead_row"));
  const bool bSpine=Sp.Spent==OwnCost&&Sp.Budget==4+OwnCost&&Sp.Claim(ESys::Craft,TEXT("pass"),23.,false)&&!Sp.Claim(ESys::Light,TEXT("flyover"),23.5,false)
   &&Sp.Claim(ESys::Light,TEXT("farm_lights"),23.5,false)&&Sp.Spent==OwnCost+4;
  // a week case's night: its own act spends 3 on night 5 (2 points), nothing else; an exempt cryptid scene there is paid by the own act
  S47LoudSlots::FNight Case;Case.Begin(5,1,Order,true);Case.UseBudget(BudgetFor(5,false));
  const bool bCase=Case.Spent==3&&Case.Budget==2&&!Case.Claim(ESys::Light,TEXT("farm_lights"),22.,false);
  Case.Took(ESys::Cryptid,TEXT("figure_near"),true);
  const bool bOnce=Case.Spent==3&&Case.Used==2&&Case.Had(ESys::Cryptid,TEXT("figure_near"));
  // near contact refused before night 5 whatever the budget; before 22:00 refused, after granted
  S47LoudSlots::FNight E;E.Begin(4,1,Order,false);E.UseBudget(20);
  S47LoudSlots::FNight E6;E6.Begin(6,1,Order,false);E6.UseBudget(20);
  const bool bNear=!E.Claim(ESys::Cryptid,TEXT("early"),23.,false)&&!E6.Claim(ESys::Cryptid,TEXT("early"),21.,false)&&E6.Claim(ESys::Cryptid,TEXT("early"),22.5,false);
  Check(bSpend&&bMust&&bBack&&bLine&&bCount,FString::Printf(TEXT("a night's points: granted while they last, refused past them or past the count, an exempt act always (counted), a claim given back returns its points; the line: %s"),*L));
  Check(bSaved&&bOlder&&bSpine&&bCase&&bOnce&&bNear,TEXT("the points survive a save (a Continue); an older save loads with the slots; the spine's own act brings its cost; a week case's night is its own and its exempt cryptid scene is not paid twice; near contact never before night 5 nor 22:00"));
 }
 // 3b. (review) s47.cryptid.Arc 1 (the shipped default): the Arc's scenes on their nights are granted with the points on, even on a full
 // night, their cost written down and not spent (0 on a night with its own act); off their nights, or another cryptid, priced as before
 {
  const S47Cryptid::FTestHold Arc(-1,1,-1);
  ESys Order[S47LoudSlots::SysN];S47LoudSlots::OrderFor(S47HiveCore::TWatchFar,Order);
  bool bGranted=true,bNotSpent=true,bOthers=true,bOffArc=true;int32 Scenes=0;
  for(const int32 Sd:{4711,1,99})
  {
   const int32 Hitch=S47Cryptid::HitchNight(Sd);
   struct FScene{int32 Night;const TCHAR* What;};
   const FScene Sc[]={{S47Cryptid::ArcRedHill,TEXT("M")},{S47Cryptid::ArcGrade,TEXT("J")},{Hitch,TEXT("hitchhiker")},{24,TEXT("shadow_man")},{S47Cryptid::StandNight,TEXT("shadow_man")},{26,TEXT("figure_near")}};
   for(const FScene& X:Sc)
   {
    const bool bOwn=X.Night==S47Cryptid::StandNight;
    S47LoudSlots::FNight N;N.Begin(X.Night,S47LoudSlots::Slots(X.Night),Order,bOwn);N.UseBudget(BudgetFor(X.Night,true));
    N.Took(ESys::Light,TEXT("farm_lights"),true); // (the night already full)
    const int32 Before=N.Spent;
    const bool bEx=ExemptFor(true,ESys::Cryptid,X.What,Sd,X.Night,S47Cryptid::ArcOn(),false);
    const bool bMay=N.May(ESys::Cryptid,X.What,23.,bEx);
    N.Took(ESys::Cryptid,X.What,bEx,bEx);
    bGranted&=bEx&&bMay&&N.Had(ESys::Cryptid,X.What);
    bNotSpent&=N.Spent==Before&&(bOwn?Line(N).Contains(FString::Printf(TEXT("%s:0"),X.What)):Line(N).Contains(FString::Printf(TEXT("%s:4 arc"),X.What)));
    ++Scenes;
   }
   // off its night, another cryptid, the switch 0 or the points off: not exempt
   bOthers&=!ExemptFor(true,ESys::Cryptid,TEXT("M"),Sd,11,true,false)&&!ExemptFor(true,ESys::Cryptid,TEXT("J"),Sd,15,true,false)&&!ExemptFor(true,ESys::Cryptid,TEXT("early"),Sd,10,true,false)
    &&!ExemptFor(true,ESys::Cryptid,TEXT("hitchhiker"),Sd,Hitch==15?16:15,true,false)&&!ExemptFor(true,ESys::Cryptid,TEXT("shadow_man"),Sd,28,true,false)&&!ExemptFor(true,ESys::Light,TEXT("M"),Sd,10,true,false);
   bOffArc&=!ExemptFor(true,ESys::Cryptid,TEXT("M"),Sd,10,false,false)&&!ExemptFor(false,ESys::Cryptid,TEXT("M"),Sd,10,true,false);
  }
  // given back (the player never near it): nothing comes off Spent
  S47LoudSlots::FNight G;G.Begin(10,1,Order,false);G.UseBudget(3);G.Took(ESys::Cryptid,TEXT("M"),true,true);G.Untake(ESys::Cryptid,TEXT("M"));
  const bool bBack=G.Spent==0&&G.ReportKeys.IsEmpty()&&G.SpentKeys.IsEmpty();
  S47LoudSlots::FNight H;H.Begin(10,1,Order,false);H.UseBudget(3);H.Took(ESys::Cryptid,TEXT("M"),true,true);S47LoudSlots::FNight HB;HB.Load(H.Save());
  const bool bSaved=HB.Spent==0&&HB.ReportKeys.Num()==1&&Line(HB)==Line(H);
  Check(bGranted&&bNotSpent&&bBack&&bSaved,FString::Printf(TEXT("s47.cryptid.Arc 1 with the points: Red Hill on 10, the grade on 21, the woman by the road on her night, the Shadow Man on 22-27 and 29 are granted on a full night (%d scenes over 3 seeds), their cost written (\"M:4 arc\") not spent, 0 on a night with its own act; kept through a save, given back cleanly"),Scenes));
  Check(bOthers&&bOffArc,TEXT("off the Arc's nights, another cryptid, the Arc off or the points off: a cryptid is priced as any act"));
 }
 // 4. the plan's holds in points: an expected act holds its cost near its hour, in the drawn order
 {
  ESys Order[S47LoudSlots::SysN];S47LoudSlots::OrderFor(S47HiveCore::TDrawOut,Order); // (the hook before the dread)
  S47LoudSlots::FNight N;N.Begin(22,S47LoudSlots::Slots(22),Order,false);N.UseBudget(4);N.Expect(ESys::Hook,true,23.,TEXT("nb_no_such_act")); // (holds 3)
  const bool bFits=N.May(ESys::Dread,TEXT("WrongCall"),23.,false);           // 0 + 3 + 1 <= 4
  N.Claim(ESys::Light,TEXT("farm_lights"),21.,false);                          // (far from the hook's hour: 1 spent)
  const bool bHeld=!N.May(ESys::Dread,TEXT("WrongCall"),23.,false);           // 1 + 3 + 1 > 4
  const bool bAway=N.May(ESys::Dread,TEXT("WrongCall"),24.,false);            // (past its window: 1 + 1)
  const bool bHook=N.Claim(ESys::Hook,TEXT("nb_no_such_act"),23.,false)&&N.Spent==4;
  Check(bFits&&bHeld&&bAway&&bHook,TEXT("an expected act holds its cost only within 45 minutes of its planned hour, against those after it in the order"));
 }
 // 5. the order: drawn from the seed per night (the same after a Continue), every system once, the spine last; 0 the tactic's exactly
 {
  bool bOff=true,bSame=true,bAll=true;int32 Moved=0,Seeds=0;
  for(int32 Sd=1;Sd<=20;++Sd)
   for(int32 Night=1;Night<=30;++Night)
    for(uint8 T=0;T<S47HiveCore::TacticN;++T)
    {
     ESys Old[S47LoudSlots::SysN],Off[S47LoudSlots::SysN],A[S47LoudSlots::SysN],B[S47LoudSlots::SysN];
     S47LoudSlots::OrderFor(T,Old);OrderTonight(false,T,Sd,Night,Off);OrderTonight(true,T,Sd,Night,A);OrderTonight(true,T,Sd,Night,B);
     uint32 Seen=0;bool bDiff=false;
     for(int32 I=0;I<S47LoudSlots::SysN;++I){bOff&=Off[I]==Old[I];bSame&=A[I]==B[I];Seen|=1u<<uint32(A[I]);bDiff|=A[I]!=Old[I];}
     bAll&=Seen==(1u<<uint32(S47LoudSlots::SysN))-1u&&A[S47LoudSlots::SysN-1]==ESys::Spine;
     Moved+=bDiff?1:0;++Seeds;
    }
  Check(bOff&&bSame&&bAll&&Moved>Seeds/3&&Moved<Seeds,FString::Printf(TEXT("the Hive's order drawn from its seed per night: the same for the same seed and night, every system once, the spine last, moved on %d of %d; switch 0 the tactic's order exactly"),Moved,Seeds));
 }
 // 6. thirty nights: switch 0 gives the old choices exactly for a fixed seed; switch 1 never over the budget, never too early, exempt always
 {
  bool bSameOld=true;int32 G0=0,R0=0;
  for(const int32 Sd:{4711,1,99})
  {
   bool bA=true,bB=true,bC=true;int32 G=0,R=0,Gx=0,Rx=0;
   const FString Now=NbMonth(Sd,false,false,bA,bB,bC,G,R);
   const FString Old=NbMonth(Sd,false,true,bA,bB,bC,Gx,Rx);
   bSameOld&=Now==Old&&G==Gx&&R==Rx;G0+=G;R0+=R;
  }
  bool bNever=true,bEarly=true,bExempt=true;int32 G1=0,R1=0;
  for(int32 Sd=1;Sd<=60;++Sd)NbMonth(Sd,true,false,bNever,bEarly,bExempt,G1,R1);
  SetForTest(0);const bool bOffNow=!On();SetForTest(-1);
  Check(bSameOld&&bOffNow&&G0>0&&R0>0,FString::Printf(TEXT("s47.night.Budget 0: seeds 4711, 1 and 99 over thirty nights choose exactly as the old slot rule (%d granted, %d refused)"),G0,R0));
  Check(bNever&&bEarly&&bExempt&&G1>0&&R1>0,FString::Printf(TEXT("s47.night.Budget 1, 60 seeds' months: no act past the night's points nor past the old slots (nights 1-14) or the slots + 1 (after) but an exempt one, none before its earliest night (near: night 5 and 22:00), exempt always (%d granted, %d refused)"),G1,R1));
 }
 return bOk;
}
