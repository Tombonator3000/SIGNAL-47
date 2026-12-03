// SCEN-JN-EARLY-20261122: the five Tripo figures' scenarios woven into the month (S47EarlyJN.h). Pure: no world.
#include "S47EarlyJN.h"
#include "S47ArrayOrbs.h"
#include "S47Arroyo.h"
#include "S47Cairn.h"
#include "S47Cryptid.h"
#include "S47CattleGuard.h"
#include "S47EventPlaces.h"
#include "S47Exposed.h"
#include "S47Grade.h"
#include "S47Happenings.h"
#include "S47Haulroad.h"
#include "S47MissionFeed.h"
#include "S47MissionMine.h"
#include "S47MissionRock.h"
#include "S47MissionTank.h"
#include "S47NightRhythm.h"
#include "S47Pump.h"
#include "S47RedHill.h"
#include "S47SchoolYard.h"
#include "S47ShadowMan.h"
#include "S47Siege.h"
#include "HAL/IConsoleManager.h"

namespace S47EarlyJNLocal
{
 TAutoConsoleVariable<int32> CvEarly(TEXT("s47.scen.EarlyJN"),1,TEXT("SCEN-JN-EARLY-20261122 (Tom 22 Nov): 1 the five Tripo figures' scenarios also come in the month, each on the seed's two or three nights of one week: M (the red light on the ridge) and J (the grade) in week two, K (the pump at the water) in week three and never on the water tank's nights, L (the siege at Baca) and N (the haul road) in week four; never two of them on one night, never at a place one of A to I has that night, no taking by any of them before night 22; after night 30 each as before. 0 exactly as before: nights 31 and on only."));
 TAutoConsoleVariable<int32> CvChain(TEXT("s47.scen.EarlyJNChain"),1,TEXT("D1 22 Nov: 1 J to N never fall on a night when Esperanza or Saucer Rock (the Alderete chain) holds a place within 350 m of theirs, by the missions' own first nights (Esperanza OpenNight, Saucer Rock night 9) and four nights from them; 0 as before."),ECVF_Default);
 // HORROR-MORE-20261130 (S47EarlyJN.h AvoidBig)
 TAutoConsoleVariable<int32> CvAvoidBig(TEXT("s47.horror.JnAvoidBig"),1,TEXT("HORROR-MORE-20261130: 1 J to N are never planned on the fixed big nights (13, 16, 25, with s47.story.BigNightFixed 1), whose danger is the big night's own; their nights are drawn from the rest of their week. 0 = as before."),ECVF_Default);
 constexpr uint32 SaltOrder=0x454a4e4fu,SaltWant=0x454a4e57u,SaltPick=0x454a4e50u;
 constexpr int32 JnNum=int32(ES47Jn::Num);
 struct FPlan{int32 Seed=0;bool bValid=false,bAvoidBig=false,bArc=false;uint32 Mask[JnNum]={0,0,0,0,0};};
 FPlan Held; // the last seed's plan (the game asks one seed; a self-test walking seeds builds each in turn)
 // The places as planned (no world: as the event places' own self-test builds them), for the rule's distances.
 const FS47EventPlaces& Planned(){static const FS47EventPlaces P(nullptr);return P;}
 // Where else it is that night besides its place: the haul road's prints lead to the east wash.
 const TCHAR* AlsoAt(ES47Jn S){return S==ES47Jn::Haulroad?FS47Haulroad::Places[2]:nullptr;}
 // CRYPTID-QUIET-20261203 (s47.cryptid.Arc): the one night the design gives it, then the nearest free one of its week (none: not this month)
 int32 ArcFirst(ES47Jn S){return S==ES47Jn::RedHill?S47EarlyJN::ArcRedHill:S==ES47Jn::Grade?S47EarlyJN::ArcGrade:0;}
 void Build(int32 Seed,bool bAvoidBig,FPlan& Out)
 {
  Out=FPlan();Out.Seed=Seed;Out.bValid=true;Out.bAvoidBig=bAvoidBig;Out.bArc=S47EarlyJN::ArcOn();
  const auto Pick=[Seed,bAvoidBig,&Out](ES47Jn S,uint32& Taken)
  {
   if(Out.bArc)
   {
    const int32 Want0=ArcFirst(S);
    if(Want0<=0)return;
    const int32 WFrom=S47EarlyJN::WeekFrom(S),WTo=S47EarlyJN::WeekTo(S);
    const FString ArcPlace=S47EarlyJN::PlaceOf(S,Seed);
    const TCHAR* const ArcAlso=AlsoAt(S);
    for(int32 Off=0;Off<=WTo-WFrom;++Off)for(const int32 Sgn:{1,-1})
    {
     if(Off==0&&Sgn<0)continue;
     const int32 Night=Want0+Sgn*Off;
     if(Night<WFrom||Night>WTo)continue; // (one night each, in weeks of their own: the week's shared mask is not asked)
     if(bAvoidBig&&S47EarlyJN::BigNight(Night))continue;
     if(S47EarlyJN::Clash(Seed,Night,ArcPlace)||(ArcAlso&&S47EarlyJN::Clash(Seed,Night,FString(ArcAlso))))continue;
     Out.Mask[int32(S)]|=1u<<(Night-WFrom);return;
    }
    return;
   }
   const int32 From=S47EarlyJN::WeekFrom(S),To=S47EarlyJN::WeekTo(S);
   const FString Place=S47EarlyJN::PlaceOf(S,Seed);
   const TCHAR* const Also=AlsoAt(S);
   TArray<TPair<float,int32>,TInlineAllocator<12>> Can;
   for(int32 Night=From;Night<=To;++Night)
   {
    if(Taken&(1u<<(Night-From)))continue;
    if(bAvoidBig&&S47EarlyJN::BigNight(Night))continue; // HORROR-MORE-20261130 (s47.horror.JnAvoidBig)
    if(S47EarlyJN::Clash(Seed,Night,Place)||(Also&&S47EarlyJN::Clash(Seed,Night,FString(Also))))continue;
    Can.Add(TPair<float,int32>(FS47NightRhythm::Roll(Seed,Night,SaltPick+uint32(S)),Night));
   }
   // The seed's shuffle of what is left of the week, and the first Want of it.
   Can.Sort([](const TPair<float,int32>& L,const TPair<float,int32>& R){return L.Key<R.Key||(L.Key==R.Key&&L.Value<R.Value);});
   const int32 Spread=S47EarlyJN::EarlyMax-S47EarlyJN::EarlyMin;
   const int32 Want=S47EarlyJN::EarlyMin+FMath::Min(Spread,int32(FS47NightRhythm::Roll(Seed,From,SaltWant+uint32(S))*float(Spread+1)));
   for(int32 I=0;I<FMath::Min(Want,Can.Num());++I){const uint32 Bit=1u<<(Can[I].Value-From);Out.Mask[int32(S)]|=Bit;Taken|=Bit;}
  };
  // Week two: J and M, the seed's which picks first. Week three: K. Week four: L and N, the seed's which first.
  {uint32 Taken=0;const bool bJ=FS47NightRhythm::Roll(Seed,8,SaltOrder)<.5f;Pick(bJ?ES47Jn::Grade:ES47Jn::RedHill,Taken);Pick(bJ?ES47Jn::RedHill:ES47Jn::Grade,Taken);}
  {uint32 Taken=0;Pick(ES47Jn::Pump,Taken);}
  {uint32 Taken=0;const bool bL=FS47NightRhythm::Roll(Seed,22,SaltOrder)<.5f;Pick(bL?ES47Jn::Siege:ES47Jn::Haulroad,Taken);Pick(bL?ES47Jn::Haulroad:ES47Jn::Siege,Taken);}
 }
 const FPlan& PlanOf(int32 Seed){const bool bAvoid=S47EarlyJN::AvoidBig();if(!Held.bValid||Held.Seed!=Seed||Held.bAvoidBig!=bAvoid||Held.bArc!=S47EarlyJN::ArcOn())Build(Seed,bAvoid,Held);return Held;}
 int32 Bits(uint32 V){int32 C=0;for(;V;V&=V-1)++C;return C;}
}

bool S47EarlyJN::Early(){return S47EarlyJNLocal::CvEarly.GetValueOnGameThread()!=0;}
bool S47EarlyJN::ArcOn(){return S47Cryptid::ArcOn();}
bool S47EarlyJN::Chain(){return S47EarlyJNLocal::CvChain.GetValueOnGameThread()!=0;}
bool S47EarlyJN::AvoidBig(){return S47EarlyJNLocal::CvAvoidBig.GetValueOnAnyThread()!=0&&FS47Happenings::BigFixedOn();}
bool S47EarlyJN::BigNight(int32 Night){for(int32 R=1;R<FS47Happenings::BigRounds;++R)if(Night==FS47Happenings::BigFixedNight(R))return true;return false;}
uint32 S47EarlyJN::EarlyMaskWith(ES47Jn S,int32 Seed,bool bAvoidBig)
{
 const int32 I=int32(S);
 if(I<0||I>=S47EarlyJNLocal::JnNum)return 0u;
 S47EarlyJNLocal::FPlan P;S47EarlyJNLocal::Build(Seed,bAvoidBig,P);
 return P.Mask[I];
}

uint32 S47EarlyJN::EarlyMask(ES47Jn S,int32 Seed)
{
 const int32 I=int32(S);
 return I>=0&&I<S47EarlyJNLocal::JnNum?S47EarlyJNLocal::PlanOf(Seed).Mask[I]:0u;
}
namespace S47EarlyJNLocal
{
 // LOUD-SLOTS-20261203: the early nights given up to the Hive's night budget, as (seed, scenario, night)
 TSet<uint64> JnYields;
 uint64 JnYieldKey(ES47Jn S,int32 Seed,int32 Night){return (uint64(uint32(Seed))<<32)|(uint64(uint8(S))<<16)|uint64(uint16(FMath::Clamp(Night,0,65535)));}
}
bool S47EarlyJN::EarlyNight(ES47Jn S,int32 Seed,int32 Night)
{
 if(!InWeek(S,Night))return false;
 if(S47EarlyJNLocal::JnYields.Num()>0&&ArcOn()&&S47EarlyJNLocal::JnYields.Contains(S47EarlyJNLocal::JnYieldKey(S,Seed,Night)))return false;
 return (EarlyMask(S,Seed)&(1u<<(Night-WeekFrom(S))))!=0;
}
void S47EarlyJN::Yield(ES47Jn S,int32 Seed,int32 Night)
{
 if(!InWeek(S,Night))return;
 bool bAlready=false;
 S47EarlyJNLocal::JnYields.Add(S47EarlyJNLocal::JnYieldKey(S,Seed,Night),&bAlready);
 if(!bAlready)UE_LOG(LogTemp,Display,TEXT("S47: early J-N: %s gives night %d up to the Hive's loud budget"),Letter(S),Night);
}
void S47EarlyJN::ClearYields(){S47EarlyJNLocal::JnYields.Reset();}
TArray<int32> S47EarlyJN::YieldsOf(int32 Seed)
{
 TArray<int32> Out;
 for(const uint64 K:S47EarlyJNLocal::JnYields)if(uint32(K>>32)==uint32(Seed))Out.Add(int32((K>>16)&0xFFu)*100+int32(K&0xFFFFu)%100);
 Out.Sort();
 return Out;
}
int32 S47EarlyJN::FirstEarly(ES47Jn S,int32 Seed)
{
 const uint32 Mask=EarlyMask(S,Seed);
 for(int32 Night=WeekFrom(S);Night<=WeekTo(S);++Night)if(Mask&(1u<<(Night-WeekFrom(S))))return Night;
 return 0;
}

bool S47EarlyJN::Near(const FString& A,const FString& B)
{
 if(A.IsEmpty()||B.IsEmpty())return false;
 if(A==B)return true;
 // The stock tank on the old grade and the salt lick's trough: the same water (K's two places; F's tank).
 const auto Water=[](const FString& Id){return Id==TEXT("tank")||Id==TEXT("trough");};
 if(Water(A)&&Water(B))return true;
 const FS47EventPlace* Pa=S47EarlyJNLocal::Planned().Find(A);
 const FS47EventPlace* Pb=S47EarlyJNLocal::Planned().Find(B);
 return Pa&&Pb&&FVector2D::Distance(FVector2D(Pa->X,Pa->Z),FVector2D(Pb->X,Pb->Z))<=ClashM;
}

const TCHAR* S47EarlyJN::Clash(int32 Seed,int32 Night,const FString& Place)
{
 // Each of A to I by its own pure draw: on tonight (its nights, or its planned mission's open window), at its place for the seed.
 if(FS47ArrayOrbs::NightOpen(Night)&&Near(Place,FS47ArrayOrbs::PlaceFor(Seed)))return TEXT("A");
 if(FS47CattleGuard::NightOpen(Night)&&Near(Place,FS47CattleGuard::PlaceFor(Seed)))return TEXT("B");
 if(FS47Arroyo::LowNight(Seed,Night)&&Near(Place,FS47Arroyo::PlaceFor(Seed)))return TEXT("C");
 if(FS47SchoolYard::SmallNight(Seed,Night)&&Near(Place,FS47SchoolYard::PlaceFor(Seed)))return TEXT("D");
 if(FS47Cairn::HisNight(Seed,Night)&&Near(Place,FS47Cairn::PlaceFor(Seed)))return TEXT("E");
 if(Night>=FS47MissionTank::OpenNight(Seed)&&Night<=FS47MissionTank::LastNight&&Near(Place,FS47MissionTank::PlaceFor(Seed)))return TEXT("F");
 if(Night>=FS47MissionFeed::OpenNight(Seed)&&Night<=FS47MissionFeed::LastNight&&Near(Place,FS47MissionFeed::PlaceFor(Seed)))return TEXT("G");
 if(FS47Ce5Lights::ItsNight(Seed,Night)&&Near(Place,FS47Ce5Lights::PlaceFor(Seed)))return TEXT("H");
 if(FS47ShadowMan::HisNight(Seed,Night)&&Near(Place,FS47ShadowMan::PlaceFor(Seed)))return TEXT("I");
 return Chain()?ChainClash(Seed,Night,Place):nullptr;
}

const TCHAR* S47EarlyJN::ChainClash(int32 Seed,int32 Night,const FString& Place)
{
 // Esperanza: from the seed's night 3 to 5 (OpenNight), its places the shack and the mine (Def). Saucer Rock: from night 9, the cairn and the rock.
 // Both from their Def's own place lists, for ChainNights nights; the chain's later missions are the player's pace, which a pure draw cannot know.
 const auto Holds=[&Place](const FS47MissionDef& D){for(const FS47MissionPlace& P:D.Places)if(Near(Place,P.Id))return true;return false;};
 const int32 Esp=FS47MissionMine::OpenNight(Seed);
 if(Night>=Esp&&Night<Esp+ChainNights&&Holds(FS47MissionMine::Def()))return TEXT("Esp");
 if(Night>=FS47MissionRock::FirstNight&&Night<FS47MissionRock::FirstNight+ChainNights&&Holds(FS47MissionRock::Def()))return TEXT("Rock");
 return nullptr;
}

FString S47EarlyJN::PlaceOf(ES47Jn S,int32 Seed)
{
 switch(S)
 {
 case ES47Jn::Grade:return FS47Grade::PlaceFor(Seed);
 case ES47Jn::Pump:return FS47Pump::PlaceFor(Seed);
 case ES47Jn::Siege:return FS47Siege::PlaceFor(Seed);
 case ES47Jn::RedHill:return FS47RedHill::PlaceFor(Seed);
 case ES47Jn::Haulroad:return FString(FS47Haulroad::Places[0]); // the meeting is always at the pull-off south of Caliche
 default:break;
 }
 return FString();
}
const TCHAR* S47EarlyJN::Letter(ES47Jn S)
{
 switch(S){case ES47Jn::Grade:return TEXT("J");case ES47Jn::Pump:return TEXT("K");case ES47Jn::Siege:return TEXT("L");case ES47Jn::RedHill:return TEXT("M");case ES47Jn::Haulroad:return TEXT("N");default:break;}
 return TEXT("?");
}
FString S47EarlyJN::Plan(int32 Seed)
{
 FString Out;
 for(const ES47Jn S:{ES47Jn::Grade,ES47Jn::RedHill,ES47Jn::Pump,ES47Jn::Siege,ES47Jn::Haulroad})
 {
  if(!Out.IsEmpty())Out+=TEXT(", ");
  Out+=Letter(S);
  bool bAny=false;
  for(int32 Night=WeekFrom(S);Night<=WeekTo(S);++Night)if(EarlyNight(S,Seed,Night)){Out+=FString::Printf(TEXT(" %d"),Night);bAny=true;}
  if(!bAny)Out+=TEXT(" -");
 }
 return Out;
}

bool S47EarlyJN::SelfTest(TArray<FString>& Lines)
{
 using namespace S47EarlyJNLocal;
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bPass,const FString& Why){bOk&=bPass;Lines.Add(FString::Printf(TEXT("%s early J-N: %s"),bPass?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The weeks, the taking's night, the first nights in both modes.
 Check(WeekFrom(ES47Jn::Grade)==8&&WeekTo(ES47Jn::Grade)==14&&WeekFrom(ES47Jn::RedHill)==8&&WeekTo(ES47Jn::RedHill)==14&&WeekFrom(ES47Jn::Pump)==15&&WeekTo(ES47Jn::Pump)==21
  &&WeekFrom(ES47Jn::Siege)==22&&WeekTo(ES47Jn::Siege)==30&&WeekFrom(ES47Jn::Haulroad)==22&&WeekTo(ES47Jn::Haulroad)==30&&!InWeek(ES47Jn::Grade,7)&&!InWeek(ES47Jn::Haulroad,31)
  &&!MayTake(21)&&MayTake(22)&&FirstOpen(ES47Jn::Grade,FS47Grade::FirstNight,true)==8&&FirstOpen(ES47Jn::Grade,FS47Grade::FirstNight,false)==FS47Grade::FirstNight
  &&FirstOpen(ES47Jn::Pump,FS47Pump::FirstNight,true)==15&&FirstOpen(ES47Jn::Siege,FS47Siege::FirstNight,true)==22&&FirstOpen(ES47Jn::Haulroad,FS47Haulroad::FirstNight,false)==FS47Haulroad::FirstNight,
  TEXT("M and J in week two (8 to 14), K in week three (15 to 21), L and N in week four (22 to 30); no taking by them before night 22; s47.scen.EarlyJN 0: their first nights after the month, as before"));
 // One place to the rule: the same place, the same water, two planned places within ClashM.
 Check(Near(TEXT("tank"),TEXT("tank"))&&Near(TEXT("tank"),TEXT("trough"))&&Near(TEXT("trough"),TEXT("tank"))&&Near(TEXT("h08"),TEXT("feed"))&&Near(TEXT("h08"),TEXT("cinema"))
  &&Near(TEXT("land:flat_north"),TEXT("road:pullout_north"))&&Near(TEXT("cairn"),TEXT("motel"))&&!Near(TEXT("tank"),TEXT("windmill"))&&!Near(TEXT("baca"),TEXT("land:playa"))
  &&!Near(TEXT("road:pullout_south"),TEXT("cinema"))&&!Near(TEXT(""),TEXT("tank"))&&!Near(TEXT("nowhere"),TEXT("tank")),
  TEXT("one place to the rule: the same place, the stock tank and the trough (the same water), or two planned places within 350 m (the trailer and the feed store or the Plaza, the flat and the pull-off north, the cairn and the motel); not the tank and the windmill, not Baca's and the playa"));
 {
  bool bAll=true;FString Missing;
  for(const TCHAR* Id:{TEXT("array"),TEXT("saro_yard"),TEXT("land:flat_north"),TEXT("road:cattle_guard"),TEXT("road:turnoff"),TEXT("road:pullout_south"),TEXT("land:wash_mine"),TEXT("land:wash_west"),
   TEXT("mine"),TEXT("school"),TEXT("cemetery"),TEXT("h08"),TEXT("cairn"),TEXT("motel"),TEXT("road:pullout_north"),TEXT("tank"),TEXT("windmill"),TEXT("feed"),TEXT("sheriff"),TEXT("land:playa"),
   TEXT("saucer_rock"),TEXT("cinema"),TEXT("trough"),TEXT("baca"),TEXT("shack"),TEXT("land:far_east"),TEXT("land:wash_east")})
   if(!Planned().Find(Id)){bAll=false;Missing+=FString(TEXT(" "))+Id;}
  Check(bAll,FString::Printf(TEXT("every place of A to N is on the planned list of event places%s"),Missing.IsEmpty()?TEXT(""):*(FString(TEXT(" (missing:"))+Missing+TEXT(")"))));
 }
 // The rule finds what it must: F's tank on its open nights, nothing of A to I after the month.
 {
  int32 TankSeed=0;for(int32 Seed=1;Seed<=60&&!TankSeed;++Seed)if(FS47MissionTank::PlaceFor(Seed)==TEXT("tank"))TankSeed=Seed;
  const int32 Open=TankSeed?FS47MissionTank::OpenNight(TankSeed):0;
  bool bAfter=true;for(int32 Seed=1;Seed<=40;++Seed)for(int32 Night=31;Night<=46;++Night)for(const TCHAR* Id:{TEXT("tank"),TEXT("cairn"),TEXT("h08"),TEXT("road:pullout_south"),TEXT("saucer_rock")})bAfter&=Clash(Seed,Night,FString(Id))==nullptr;
  const auto Is=[](const TCHAR* Got,const TCHAR* Want){return Got&&FCString::Strcmp(Got,Want)==0;};
  Check(TankSeed>0&&Is(Clash(TankSeed,Open,TEXT("trough")),TEXT("F"))&&Is(Clash(TankSeed,21,TEXT("tank")),TEXT("F"))&&!Clash(TankSeed,Open-1,TEXT("trough"))&&bAfter,
   FString::Printf(TEXT("the water tank's mission holds the water from its opening night (game %d: night %d) to 21; after the month none of A to I holds anything"),TankSeed,Open));
 }
 // The Alderete chain: Saucer Rock holds the cairn and the rock from night 9 for ChainNights nights, Esperanza the shack and the mine from its
 // seed's night; M (the red light, at the rock or the cairn in two games of three) never falls on them, and with the cvar off nothing holds.
 {
  const auto Is=[](const TCHAR* Got,const TCHAR* Want){return Got&&FCString::Strcmp(Got,Want)==0;};
  const int32 Esp=FS47MissionMine::OpenNight(7);
  bool bNone=true;for(int32 Seed=1;Seed<=40;++Seed)for(int32 Night=15;Night<=46;++Night)for(const TCHAR* Id:{TEXT("saucer_rock"),TEXT("cairn"),TEXT("mine"),TEXT("shack")})bNone&=ChainClash(Seed,Night,FString(Id))==nullptr;
  bool bM=true,bAny=false;
  for(int32 Seed=1;Seed<=400;++Seed)
  {
   const FString Place=PlaceOf(ES47Jn::RedHill,Seed);
   for(int32 Night=8;Night<=14;++Night){if(ChainClash(Seed,Night,Place))bAny=true;if(EarlyNight(ES47Jn::RedHill,Seed,Night))bM&=!Chain()||ChainClash(Seed,Night,Place)==nullptr;}
  }
  Check(Is(ChainClash(7,FS47MissionRock::FirstNight,TEXT("saucer_rock")),TEXT("Rock"))&&Is(ChainClash(7,FS47MissionRock::FirstNight+ChainNights-1,TEXT("cairn")),TEXT("Rock"))&&!ChainClash(7,FS47MissionRock::FirstNight+ChainNights,TEXT("saucer_rock"))
   &&!ChainClash(7,FS47MissionRock::FirstNight-1,TEXT("saucer_rock"))&&Is(ChainClash(7,Esp,TEXT("mine")),TEXT("Esp"))&&Is(ChainClash(7,Esp,TEXT("shack")),TEXT("Esp"))&&!ChainClash(7,Esp-1,TEXT("mine"))
   &&!ChainClash(7,FS47MissionRock::FirstNight,TEXT("land:flat_north"))&&bNone&&bAny&&bM,
   FString::Printf(TEXT("the chain: Saucer Rock holds its cairn and rock (and what is within 350 m) from night %d for %d nights, Esperanza its shack and mine from its seed's night (game 7: %d); not the nights around them, not the flat north; no M night falls on them (s47.scen.EarlyJNChain %d)"),
    FS47MissionRock::FirstNight,ChainNights,Esp,Chain()?1:0));
 }
 // Over 400 games: each in its own week only, at most EarlyMax nights, never two of them on one night, never where one of A to I is that
 // night, K never on the water tank's nights when F is at the tank, the same answer every time, and most games have each of them.
 {
  int32 With[JnNum]={0,0,0,0,0},Total[JnNum]={0,0,0,0,0};
  bool bWeek=true,bCount=true,bApart=true,bClear=true,bSame=true,bFirst=true,bKf=true;
  for(int32 Seed=1;Seed<=400;++Seed)
  {
   for(int32 I=0;I<JnNum;++I)
   {
    const ES47Jn S=ES47Jn(I);
    const uint32 Mask=EarlyMask(S,Seed);
    const int32 Many=Bits(Mask);
    bCount&=Many<=EarlyMax;With[I]+=Many>0?1:0;Total[I]+=Many;
    bWeek&=(Mask>>(WeekTo(S)-WeekFrom(S)+1))==0;
    const FString Place=PlaceOf(S,Seed);const TCHAR* const Also=AlsoAt(S);
    int32 First=0;
    for(int32 Night=1;Night<=46;++Night)
    {
     const bool bOn=EarlyNight(S,Seed,Night);
     bWeek&=!bOn||InWeek(S,Night);
     if(!bOn)continue;
     if(!First)First=Night;
     bClear&=Clash(Seed,Night,Place)==nullptr&&(!Also||Clash(Seed,Night,FString(Also))==nullptr);
    }
    bFirst&=FirstEarly(S,Seed)==First;
   }
   for(int32 Night=8;Night<=30;++Night)
   {
    int32 On=0;for(int32 I=0;I<JnNum;++I)On+=EarlyNight(ES47Jn(I),Seed,Night)?1:0;
    bApart&=On<=1;
   }
   if(FS47MissionTank::PlaceFor(Seed)==TEXT("tank"))for(int32 Night=15;Night<=21;++Night)bKf&=!EarlyNight(ES47Jn::Pump,Seed,Night)||Night<FS47MissionTank::OpenNight(Seed);
   // asked again after another seed: the same (the plan is the seed's, not the order it was asked in)
   const uint32 Again=EarlyMask(ES47Jn::Grade,Seed);EarlyMask(ES47Jn::Grade,Seed+1000);bSame&=EarlyMask(ES47Jn::Grade,Seed)==Again;
  }
  const auto Of=[&With](ES47Jn S){return With[int32(S)];};
  Check(bWeek&&bCount&&bApart&&bClear&&bSame&&bFirst&&bKf&&Of(ES47Jn::Grade)>370&&Of(ES47Jn::RedHill)>340&&Of(ES47Jn::Pump)>250&&Of(ES47Jn::Siege)>350&&Of(ES47Jn::Haulroad)>370,
   FString::Printf(TEXT("each only in its week, two or three nights (fewer where A to I hold its place), never two of J to N on one night, never where one of A to I is, K never on the water tank's nights; of 400 games J %d (%d nights), M %d (%d), K %d (%d), L %d (%d), N %d (%d); game 11: %s"),
    Of(ES47Jn::Grade),Total[int32(ES47Jn::Grade)],Of(ES47Jn::RedHill),Total[int32(ES47Jn::RedHill)],Of(ES47Jn::Pump),Total[int32(ES47Jn::Pump)],Of(ES47Jn::Siege),Total[int32(ES47Jn::Siege)],
    Of(ES47Jn::Haulroad),Total[int32(ES47Jn::Haulroad)],*Plan(11)));
 }
 // HORROR-MORE-20261130 (s47.horror.JnAvoidBig): with it, no J to N night is 13, 16 or 25, and each still has its nights in about as many
 // games (at least nine in ten of the games and eight in ten of the nights it had without); without, the plan as before.
 {
  int32 WithA[JnNum]={0,0,0,0,0},WithO[JnNum]={0,0,0,0,0},NightsA[JnNum]={0,0,0,0,0},NightsO[JnNum]={0,0,0,0,0};bool bOff=true,bApartA=true;int32 OnBig=0;
  for(int32 Seed=1;Seed<=400;++Seed)
  {
   uint32 Week[JnNum]={0,0,0,0,0};
   FPlan PlanA,PlanO;Build(Seed,true,PlanA);Build(Seed,false,PlanO);
   for(int32 I=0;I<JnNum;++I)
   {
    const ES47Jn S=ES47Jn(I);
    const uint32 A=PlanA.Mask[I],O=PlanO.Mask[I];
    Week[I]=A;
    WithA[I]+=A?1:0;WithO[I]+=O?1:0;NightsA[I]+=Bits(A);NightsO[I]+=Bits(O);
    for(int32 Night=WeekFrom(S);Night<=WeekTo(S);++Night)OnBig+=(A&(1u<<(Night-WeekFrom(S))))&&BigNight(Night)?1:0;
    bOff&=Bits(A)<=EarlyMax;
   }
   for(int32 Night=8;Night<=30;++Night)
   {
    int32 On=0;for(int32 I=0;I<JnNum;++I)On+=InWeek(ES47Jn(I),Night)&&(Week[I]&(1u<<(Night-WeekFrom(ES47Jn(I)))))?1:0;
    bApartA&=On<=1;
   }
   bOff&=EarlyMask(ES47Jn::Grade,Seed)==EarlyMaskWith(ES47Jn::Grade,Seed,AvoidBig())&&EarlyMaskWith(ES47Jn::Grade,Seed,false)==PlanO.Mask[int32(ES47Jn::Grade)];
  }
  bool bKept=true;for(int32 I=0;I<JnNum;++I)bKept&=WithA[I]*10>=WithO[I]*9&&NightsA[I]*10>=NightsO[I]*8&&WithA[I]>0;
  Check(OnBig==0&&bKept&&bOff&&bApartA&&BigNight(13)&&BigNight(16)&&BigNight(25)&&!BigNight(14),
   FString::Printf(TEXT("HORROR-MORE JnAvoidBig: no J to N on the fixed big nights 13, 16, 25 over 400 games; each keeps its nights (games J %d/%d, M %d/%d, K %d/%d, L %d/%d, N %d/%d; s47.horror.JnAvoidBig with BigNightFixed: %d)"),
    WithA[0],WithO[0],WithA[3],WithO[3],WithA[1],WithO[1],WithA[2],WithO[2],WithA[4],WithO[4],AvoidBig()?1:0));
 }
 return bOk;
}
