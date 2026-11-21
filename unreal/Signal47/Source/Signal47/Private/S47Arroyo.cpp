// SCEN-ARROYO-20261121: the pure part of scenario C (S47Arroyo.h). The world's part is S47ArroyoPlay.cpp.
#include "S47Arroyo.h"
#include "S47AlienKinds.h"
#include "S47NightRhythm.h"
#include "S47Script.h"
#include "S47Dossier.h"
#include "HAL/IConsoleManager.h"

namespace S47ArroyoLocal
{
 TAutoConsoleVariable<int32> CvArroyo(TEXT("s47.scen.Arroyo"),1,TEXT("Scenario C, the arroyo below the mine (ALIEN_SCENARIOS_20261121): 1 a planned mission on the low one's nights of week two (the seed's), a bearing from 20:00, the signs at the wash, from 23:00 a site visit by the low one that standing still does not help against (get up high, or indoors), its prints and a report ($25); 0 off (never opens)."));
 constexpr uint32 SaltPlace=0x41525250u;
 // The words a line may not have (as the cattle guard's): no kind of being, nothing explained.
 bool Plain(const FString& Text)
 {
  const FString L=Text.ToLower();
  for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("crawler"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("reyes"),TEXT("pale one")})if(L.Contains(W))return false;
  return true;
 }
}

const TCHAR* const FS47Arroyo::Places[3]={TEXT("land:wash_mine"),TEXT("land:wash_west"),TEXT("mine")};

bool FS47Arroyo::Enabled(){return S47ArroyoLocal::CvArroyo.GetValueOnGameThread()!=0;}

FString FS47Arroyo::PlaceFor(int32 Seed)
{
 // The doc's place first: the arroyo below the mine in three games of five, the west wash or the mine itself in one each.
 const float R=FS47NightRhythm::Roll(Seed,FirstNight,S47ArroyoLocal::SaltPlace);
 return Places[R<.6f?0:R<.8f?1:2];
}

bool FS47Arroyo::LowNight(int32 Seed,int32 Night,int32 ForcedNight)
{
 if(ForcedNight>0)return Night==ForcedNight;
 if(Night<FirstNight||Night>LastNight)return false;
 ES47AlienKind K;return S47AlienKinds::WeekKind(Seed,Night,K)&&K==ES47AlienKind::Pale;
}

double FS47Arroyo::StageSpeed(double T,double Asked,bool bLost)
{
 if(!FMath::IsFinite(T)||T<0)return Asked;
 const double In=FMath::Fmod(T,Period);
 double V=In<DownFor?0.:In<DownFor+SprintFor?FMath::Max(Asked,SprintMps):FMath::Min(Asked,SlowMps);
 if(Asked<=0)V=0; // what holds it (a lamp, the rule's stop, the lure, its goal reached) holds it in stages too
 return bLost?V*.5:V;
}
double FS47Arroyo::StageLow(double T)
{
 if(!FMath::IsFinite(T)||T<0)return 0;
 const double In=FMath::Fmod(T,Period);
 if(In>=DownFor)return 0;
 // down over the first third, held, and up into the sprint
 return FMath::Clamp(FMath::Min(In/(DownFor*.3),(DownFor-In)/(DownFor*.15)),0.,1.);
}

const FS47MissionDef& FS47Arroyo::Def()
{
 static const FS47MissionDef D=[]
 {
  FS47MissionDef Out;Out.Id=TEXT("arroyo");Out.Title=TEXT("The arroyo below the mine");Out.FirstPhase=TEXT("signal");
  // (the rows are the place's own, FS47MissionArroyo::Rows; the marks' words here)
  Out.Phases={
   {TEXT("signal"),TEXT("signal"),TEXT("place"),TEXT("the fix points here")},
   {TEXT("watch"),TEXT("watch"),TEXT("place"),TEXT("after eleven")},
   {TEXT("report"),TEXT("report"),TEXT("saro"),TEXT("hand in the report")},
   {TEXT("done"),FString(),FString(),FString()}};
  FS47MissionScene S;S.Id=TEXT("signs");S.Phases={TEXT("signal"),TEXT("watch")};S.Anchor=TEXT("place");S.Radius=SignsRadius;S.Leave=SignsRadius+90;
  S.Seconds=17;S.bDramatic=false;S.bNightOnly=true;S.bOncePerNight=true;S.Then=TEXT("watch");S.ThenFrom={TEXT("signal")};
  Out.Scenes.Add(S);
  Out.LastPhase=TEXT("done");
  return Out;
 }();
 return D;
}

FString FS47Arroyo::Say::HighThought(){return TEXT("It has stopped below me. It cannot come up. Stay up here.");}
FString FS47Arroyo::Say::HighGone(){return TEXT("It went back along the bottom of the wash. Up here it could not reach me.");}
FString FS47Arroyo::Say::Habit(){return TEXT("The low one does not pass you in the dark. Get indoors, or get up high.");}
FString FS47Arroyo::Say::Opens(const FString& Where,bool bAfterMine)
{
 return FString::Printf(TEXT("SARO LOG / A double pulse under the noise, and something like a breath, rasping. The fix points to %s%s. Marked on your map."),*Where,
  bAfterMine?TEXT(", down the hill from the adit with the cold air"):TEXT(""));
}
FString FS47Arroyo::Say::Dale(const FString& Where)
{
 return FString::Printf(TEXT("You saw the log. %s. Down in a wash you cannot see what is coming along the bottom. Know your way up out of it before you go down."),*Where.Left(1).ToUpper().Append(Where.Mid(1)));
}
FString FS47Arroyo::Say::Report(int32 Night,const FString& Where,int32 Outcome,bool bSigns,bool bBroke,bool bPrints)
{
 FString T=FString::Printf(TEXT("FIELD REPORT / %s / NIGHT %d\nSTATUS: %s\n"),*Where.ToUpper(),Night,Outcome>0?TEXT("COMPLETE"):TEXT("PROVISIONAL"));
 T+=TEXT("Signal: a double pulse and a rasping breath on the log, a fix to the wash.\n");
 if(bSigns)T+=TEXT("At the wash: coyotes that stopped all at once; a dead calf with no flies on it; the needle would not settle; the counter at background, no more; knocking from the mine, two and two.\n");
 if(Outcome>0)T+=TEXT("Something low came along the bottom of the wash, in short runs, low to the ground before each.\n");
 if(bBroke)T+=TEXT("Lamp off and standing still did not turn it.\n");
 if(Outcome==3)T+=TEXT("From higher ground it did not reach me. It stood below and went.\n");
 if(Outcome==2)T+=TEXT("Time unaccounted for. I came to further down the wash.\n");
 if(bPrints)T+=TEXT("Prints in fours out of the wash, wide apart, at a run.\n");
 T+=Outcome>0?TEXT("Filed."):TEXT("Filed as provisional: it did not come while I was there.");
 return T;
}

bool FS47Arroyo::SelfTest(TArray<FString>& Lines)
{
 using namespace S47ArroyoLocal;
 bool bAll=true;
 const auto Check=[&](bool b,const FString& What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47Arroyo: SCEN-ARROYO-20261121 %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 { // the nights: only in week two, only the low one's (the seed's three or four), every seed has them, both halves of the week come
  bool bWeek=true,bEarly=false,bLate=false;int32 Places3[3]={0,0,0};
  for(int32 Seed=1;Seed<=300;++Seed)
  {
   int32 Low=0;
   for(int32 Night=1;Night<=30;++Night)
   {
    const bool b=LowNight(Seed,Night);
    bWeek&=!b||(Night>=FirstNight&&Night<=LastNight);
    if(b){++Low;bEarly|=Night==FirstNight;bLate|=Night==LastNight;}
    ES47AlienKind K;if(b)bWeek&=S47AlienKinds::WeekKind(Seed,Night,K)&&K==ES47AlienKind::Pale;
   }
   bWeek&=Low==3||Low==4;
   const FString P=PlaceFor(Seed);for(int32 I=0;I<3;++I)Places3[I]+=P==Places[I];
   bWeek&=PlaceFor(Seed)==P;
  }
  bWeek&=LowNight(5,9,9)&&!LowNight(5,10,9);
  Check(bWeek&&bEarly&&bLate&&Places3[0]>Places3[1]&&Places3[1]>0&&Places3[2]>0,FString::Printf(TEXT("its nights are the low one's three or four in week two by the seed (early or late in the week), a test may force one; its place the seed's: wash below the mine %d, west wash %d, the mine %d of 300"),Places3[0],Places3[1],Places3[2]));
 }
 { // the hours: the bearing from 20:00, the visit from 23:00 (week two's full hour out in the county), never after the night
  Check(!Opens(1,9,19.9,9)&&Opens(1,9,20,9)&&Opens(1,9,28,9)&&!Opens(1,9,29.6,9)&&!VisitHourOpen(22.9)&&VisitHourOpen(23)&&VisitHourOpen(26)&&!VisitHourOpen(29.6)&&!Opens(1,10,22,9),
   TEXT("the bearing opens from 20:00 on its night, the visit is asked for from 23:00, both end before six"));
 }
 { // the stages: down and still, a sprint, slow; held when the chase holds it; half when it has lost the trail; low only while down
  bool b=StageSpeed(.5,3,false)==0&&StageLow(.5)>.9&&StageSpeed(DownFor+.5,1.2,false)==SprintMps&&StageLow(DownFor+.5)==0&&StageSpeed(DownFor+SprintFor+.5,3.2,false)==SlowMps;
  b&=StageSpeed(DownFor+.5,0,false)==0&&StageSpeed(DownFor+.5,1.2,true)==SprintMps*.5&&StageSpeed(Period+DownFor+.5,1,false)==SprintMps&&StageLow(0)==0&&StageLow(DownFor-.01)<.2;
  double Run=0;for(double T=0;T<Period;T+=.01)Run+=StageSpeed(T,1.2,false)*.01;
  b&=Run>SprintMps*SprintFor*.95&&Run/Period>1.5&&Run/Period<3.;
  Check(b,FString::Printf(TEXT("it comes in stages: still and low %.1f s, a sprint at %.1f m/s, slow; on average %.1f m/s, never moving while something holds it"),DownFor,SprintMps,Run/Period));
 }
 { // up high: HighM over it, and not by less
  Check(UpHigh(3.,.5)&&!UpHigh(2.,.5)&&UpHigh(HighM,0)&&HighReachM>=10&&HighReachM<=16&&HighGiveUpSeconds>=6&&StartM>=30&&StartM<=60,TEXT("a player HighM over it is out of its reach; it shows 30 to 60 m off, where it can be seen coming"));
 }
 { // the mission's data: its phases link, the signs scene opens the watch only from the signal
  const FS47MissionDef& D=Def();bool b=D.Phase(D.FirstPhase)&&D.Phase(D.LastPhase)&&D.Scene(TEXT("signs"));
  for(const FS47MissionScene& S:D.Scenes){for(const FString& P:S.Phases)b&=D.Phase(P)!=nullptr;b&=S.Then.IsEmpty()||D.Phase(S.Then)!=nullptr;b&=!S.bDramatic;}
  FS47MissionState S;FS47MissionFacts F;F.bNight=true;F.Night=9;FString Where=TEXT("road");F.Near=[&Where](const FString& A,double){return A==Where;};FString Sc;
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Phase.IsEmpty();
  F.bOpen=true;S47Mission::Step(D,S,F,.1,Sc);b&=S.Phase==TEXT("signal")&&S.Active.IsEmpty();
  Where=TEXT("place");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("signs");S47Mission::Step(D,S,F,18,Sc);b&=S.Phase==TEXT("watch")&&S.Has(TEXT("signs"));
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty(); // once a night
  F.Night=10;S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("signs");S47Mission::Step(D,S,F,18,Sc);b&=S.Phase==TEXT("watch");
  FS47MissionState Back;Back.Load(S47J::Read(S47J::Write(S.Save())),D);b&=Back.Phase==TEXT("watch")&&Back.Has(TEXT("signs"));
  Check(b,TEXT("the mission: closed, the bearing, the signs at the place (once a night, never dramatic), the watch; kept over a save"));
 }
 { // the words
  TArray<FString> All={Say::HighThought(),Say::HighGone(),Say::Habit(),Say::Opens(TEXT("the arroyo below the old mine"),true),Say::Opens(TEXT("the dry wash under the west mesa"),false),Say::Dale(TEXT("the arroyo below the old mine"))};
  for(int32 O=0;O<=3;++O)All.Add(Say::Report(9,TEXT("the arroyo below the old mine"),O,true,true,true));
  bool bLint=true;FString Why;
  for(const FString& T:All){if(!Plain(T)){bLint=false;Why=T.Left(60);}if(const FString L=S47Script::LintText(T);!L.IsEmpty()){bLint=false;Why=L;}}
  if(const FString L=S47Dossier::LintWords(All);!L.IsEmpty()){bLint=false;Why=L;}
  Check(bLint&&Say::Dale(TEXT("the arroyo")).StartsWith(TEXT("You saw the log. The arroyo")),Why.IsEmpty()?FString(TEXT("every word keeps to Freeform's limits: nothing said of what it is")):TEXT("a word over the line: ")+Why);
 }
 return bAll;
}
