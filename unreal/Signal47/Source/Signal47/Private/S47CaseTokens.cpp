#include "S47CaseTokens.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47EventPlaces.h"
#include "S47Places.h"
#include "S47Townsfolk.h"
#include "S47Visitors.h"
#include "S47DeputyRound.h"
#include "HAL/IConsoleManager.h"

// CASE-TOKENS-20261202: see S47CaseTokens.h.
namespace S47CaseTokensLocal
{
 TAutoConsoleVariable<int32> CvTokens(TEXT("s47.case.Tokens"),1,TEXT("CASE-TOKENS-20261202 (TODO PLAN-CHECK-4): a concluded case's access opens what the plan gave it: the county night log at the deputy's (DISAGREEING RECORDS), Eloy Baca's witness (VISITORS AROUND THE BASE), pole 31-B's line recorder at the remote feeder (THE SAME MINUTE), the recovery team held a day (THE RAKED GROUND); each said on the case's telex and marked on the survey sheet until used. 1 on, 0 exactly as before. Read live."));
 const TCHAR* const NightLogPrefix=TEXT("county_nightlog_d");
 const TCHAR* const PolePrefix=TEXT("pole31b_d");
 const TCHAR* const BacaFinding=TEXT("baca_witness_visitors");
 bool AnyFrom(const FS47FreeformSession& F,const TCHAR* Prefix){for(const FString& Id:F.FindingIdsFrom(0))if(Id.StartsWith(Prefix))return true;return false;}
 double HourOf(double Clock){return FMath::Fmod(FMath::Fmod(Clock,86400.)+86400.,86400.)/3600.;}
 // The evening before midnight first: 18:00 to 06:00 as one night's order.
 double NightOrder(double Clock){const double H=HourOf(Clock);return H<12?H+24:H;}
 FString KindWords(const FString& Talk)
 {
  return Talk==TEXT("lights")?FString(TEXT("caller reports lights over"))
   :Talk==TEXT("doors")?FString(TEXT("caller reports doors found standing open at"))
   :Talk==TEXT("figure")?FString(TEXT("caller reports somebody on foot at"))
   :Talk==TEXT("stock")?FString(TEXT("caller reports stock run off at"))
   :FString(TEXT("a call about"));
 }
}

bool S47CaseTokens::On(){return S47CaseTokensLocal::CvTokens.GetValueOnGameThread()!=0;}
int32 S47CaseTokens::LineOf(const FString& Access)
{
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)if(const TCHAR* A=FS47FreeformCases::Def(Line).Access;A&&Access==A)return Line;
 return -1;
}
bool S47CaseTokens::LiveFor(bool bOn,bool bHeld,bool bMystery,bool bReplied){return bOn&&bHeld&&(!bMystery||bReplied);}
bool S47CaseTokens::Live(const FS47FreeformSession& F,const FString& Access)
{
 const int32 Line=LineOf(Access);if(Line<0)return false;
 const auto* C=F.CaseFile().Get(Line);
 return LiveFor(On(),F.CaseFile().HasAccess(Access),FS47FreeformCases::Def(Line).Mystery!=nullptr,C&&C->bReplied);
}
FString S47CaseTokens::TelexLine(const FString& Access)
{
 if(Access==NightWatch)return TEXT("The county opens its night log to the station. Ask the deputy at the Caliche substation in office hours; he will show you a night, and the hours on it.");
 if(Access==Visitors)return TEXT("A rancher under the east rim, Eloy Baca, has told the county he watches the station's road at night. He will talk to the station.");
 if(Access==SameMinute)return TEXT("The co-op leaves the line recorder on pole 31-B, at the remote feeder on the county road, open to the station. Read it at the panel: it keeps what the line felt overnight.");
 if(Access==RakedGround)return TEXT("The county is to hear before the range sends a recovery team onto state land, and will hold them a day for the station's own look. The station will be told where.");
 return FString();
}
FString S47CaseTokens::ToastLine(const FString& Access)
{
 if(Access==NightWatch)return TEXT("The county's night log is open to you: ask the deputy in Caliche.");
 if(Access==Visitors)return TEXT("Eloy Baca, under the east rim, has something to tell the station.");
 if(Access==SameMinute)return TEXT("Pole 31-B's line recorder at the remote feeder is open to you.");
 if(Access==RakedGround)return TEXT("A recovery team will be held a day for your look at the ground.");
 return FString();
}
FString S47CaseTokens::ClockWords(double Clock)
{
 const int32 Minutes=FMath::Clamp(int32(FMath::FloorToDouble(S47CaseTokensLocal::HourOf(Clock)*60.)),0,24*60-1)/5*5;
 return FString::Printf(TEXT("%02d:%02d"),Minutes/60,Minutes%60);
}
TArray<FString> S47CaseTokens::NightLogLines(TArray<FLogEntry> Entries,bool bLastNight)
{
 using namespace S47CaseTokensLocal;
 Entries.Sort([](const FLogEntry& A,const FLogEntry& B){return NightOrder(A.Clock)<NightOrder(B.Clock);});
 TArray<FString> Out;
 Out.Add(FString(TEXT("THE DEPUTY: One night, the county says. "))+(bLastNight?TEXT("Here's last night."):TEXT("Here's the night before last; last night nobody called.")));
 bool bCall=false;
 for(const FLogEntry& E:Entries)
 {
  if(E.bPatrol)Out.Add(ClockWords(E.Clock)+TEXT(" / PATROL / past SARO on the highway. Nothing seen."));
  else{Out.Add(ClockWords(E.Clock)+TEXT(" / CALL / ")+KindWords(E.Kind)+TEXT(" ")+E.Title+TEXT(". Not attended."));bCall=true;}
 }
 if(Entries.IsEmpty())Out.Add(TEXT("QUIET / nobody called, and no patrol out that way."));
 Out.Add(bCall?FString(TEXT("THE DEPUTY: I write down where and when. What it was is your department.")):FString(TEXT("THE DEPUTY: A quiet night's a night too. Write that down.")));
 return Out;
}
FString S47CaseTokens::BacaWitness(int32 Truth)
{
 switch(Truth)
 {
  case 1:return TEXT("Some nights a pickup goes up your service road with its lights off. Two men in it. It comes back down sitting low, like it's carrying weight. I'd lock that gate if I were you.");
  case 2:return TEXT("I parked on the county road one night with the engine off and watched your fence. Something walked the length of it, slow, upright. Not a man and not a cow. At the corner it stopped and looked at my truck. I drove home.");
  default:return TEXT("That roof sheet on your annex. I drove by one windy night and heard it from the cattle guard, banging like a gate nobody shut. Nobody near it. I looked, and I'd tell you if there was.");
 }
}
FString S47CaseTokens::PoleReading(bool bAny,bool bFeeder,double Clock)
{
 const FString Head=TEXT("POLE 31-B / CO-OP LINE RECORDER. The paper roll in the box on the pole, read at the panel. ");
 if(bFeeder)return Head+TEXT("Last night: a dip at ")+ClockWords(Clock)+TEXT(", the line pulled down for two seconds and back, as if something had hold of it here.");
 if(bAny)return Head+TEXT("Last night: steady, but for one small flutter at ")+ClockWords(Clock)+TEXT(". The pen hardly moved, and then it did.");
 return Head+TEXT("Last night: steady from dusk to dawn. Nothing touched the line.");
}
double S47CaseTokens::HeldStart(double Start){return Start+86400.;}
bool S47CaseTokens::IsHeld(int32 Night,double Start){return Start>=double(Night)*86400.+6*3600.+86400.-1.;}
bool S47CaseTokens::HeldPending(int32 Night,double Start,double Now,bool bLooked,bool bGone){return !bLooked&&!bGone&&Now<Start&&IsHeld(Night,Start);}
TArray<FString> S47CaseTokens::HeldSkip(const FString& PendingPlace){return PendingPlace.IsEmpty()?TArray<FString>():TArray<FString>{PendingPlace};}
TArray<FString> S47CaseTokens::HeldTonight(const FS47FreeformSession& F){return On()&&F.Visitors?HeldSkip(F.Visitors->HeldPlace()):TArray<FString>();}
FString S47CaseTokens::HeldToast(const FString& Title){return FString::Printf(TEXT("Word from the county: the recovery team for %s is held a day. The ground stays as the night left it through today; they come at first light tomorrow. It is on your map."),*Title);}
FString S47CaseTokens::PoleLabel(){return TEXT("Check normal feeder supply / read the pole 31-B recorder");}
FString S47CaseTokens::NightLogHead(){return TEXT("SOCORRO COUNTY SHERIFF / NIGHT LOG, as the deputy showed it");}
TArray<FString> S47CaseTokens::MarkTexts(){return {TEXT("night log: ask the deputy"),TEXT("Eloy Baca: a witness"),TEXT("pole 31-B: the line recorder"),TEXT("held a day: look before first light")};}

TArray<FString> S47CaseTokens::ReadNightLog(FS47FreeformSession& F)
{
 using namespace S47CaseTokensLocal;
 const int32 Done=FS47FreeformSession::NightsOver(F.Clock());
 // the most recent night of the last two with a call in it; else last night, with the patrol alone
 int32 Night=FMath::Max(1,Done);
 TArray<FLogEntry> Entries;FString Called;
 const auto CallsOn=[&F](int32 N,TArray<FLogEntry>& Out,FString& OutPlace)
 {
  if(!F.EventPlaces)return;
  for(const FS47EventPlace& P:F.EventPlaces->All())
  {
   if(F.EventPlaces->LastNight(P.Id)!=N||P.Id==TEXT("motel"))continue;
   const FString Talk=FS47Townsfolk::Talk(F.EventPlaces->LastKind(P.Id));
   const double At=F.EventPlaces->LastClock(P.Id);
   // only what somebody could have called in (FS47Townsfolk's rule): lights from far off, the rest where people are
   if(Talk.IsEmpty()||At<0||(Talk!=TEXT("lights")&&!P.HasAny(ES47PlaceTrait::People|ES47PlaceTrait::Town|ES47PlaceTrait::Road|ES47PlaceTrait::Farm)))continue;
   FLogEntry E;E.Clock=At;E.Kind=Talk;E.Title=P.Title;Out.Add(E);if(OutPlace.IsEmpty())OutPlace=P.Id;
   if(Out.Num()>=3)break;
  }
 };
 CallsOn(Night,Entries,Called);
 bool bLast=true;
 if(Entries.IsEmpty()&&Night>1){TArray<FLogEntry> Before;FString Was;CallsOn(Night-1,Before,Was);if(!Before.IsEmpty()){Entries=Before;Called=Was;--Night;bLast=false;}}
 if(F.DeputyOnRoute()&&FS47DeputyRound::Comes(F.Seed(),Night,F.SheriffTrust()))
 {
  FLogEntry Round;Round.bPatrol=true;const double H=FS47DeputyRound::DueHour(F.Seed(),Night);Round.Clock=FMath::Fmod(H,24.)*3600.;Entries.Add(Round);
 }
 TArray<FString> Lines=NightLogLines(Entries,bLast);
 const FString Id=FString::Printf(TEXT("%s%d"),NightLogPrefix,F.Day());
 if(!F.HasFinding(Id))
 {
  TArray<FString> Log;for(const FString& L:Lines)if(!L.StartsWith(TEXT("THE DEPUTY")))Log.Add(L);
  F.RecordEvidence(Id,NightLogHead()+TEXT("\n")+FString::Join(Log,TEXT("\n")));
  // a place called in that the station has not been to: on the map with a question mark
  if(!Called.IsEmpty()&&F.Places&&FS47Places::Def(Called)&&!F.Places->Found(Called))F.Places->Hear(Called);
  UE_LOG(LogTemp,Display,TEXT("S47: case tokens: county night log read, night %d, %d entries, place %s"),Night,Entries.Num(),Called.IsEmpty()?TEXT("none"):*Called);
 }
 return Lines;
}
bool S47CaseTokens::PoleReadToday(const FS47FreeformSession& F){return F.HasFinding(FString::Printf(TEXT("%s%d"),S47CaseTokensLocal::PolePrefix,F.Day()));}
FString S47CaseTokens::ReadPole(FS47FreeformSession& F)
{
 using namespace S47CaseTokensLocal;
 const int32 Night=FS47FreeformSession::NightsOver(F.Clock());
 bool bAny=false,bFeeder=false;double At=0;
 if(F.EventPlaces&&Night>0)
 {
  if(F.EventPlaces->LastNight(TEXT("feeder"))==Night&&F.EventPlaces->LastClock(TEXT("feeder"))>=0){bAny=bFeeder=true;At=F.EventPlaces->LastClock(TEXT("feeder"));}
  else for(const FS47EventPlace& P:F.EventPlaces->All())
   if(F.EventPlaces->LastNight(P.Id)==Night&&F.EventPlaces->LastClock(P.Id)>=0&&FS47Visitors::Big(F.EventPlaces->LastKind(P.Id))){bAny=true;At=F.EventPlaces->LastClock(P.Id);break;}
 }
 const FString Text=PoleReading(bAny,bFeeder,At);
 const FString Id=FString::Printf(TEXT("%s%d"),PolePrefix,F.Day());
 if(!F.HasFinding(Id)){F.RecordEvidence(Id,Text);UE_LOG(LogTemp,Display,TEXT("S47: case tokens: pole 31-B read, night %d (%s)"),Night,bFeeder?TEXT("dip"):bAny?TEXT("flutter"):TEXT("steady"));}
 return Text;
}
TArray<S47CaseTokens::FMark> S47CaseTokens::Marks(const FS47FreeformSession& F)
{
 using namespace S47CaseTokensLocal;
 TArray<FMark> Out;
 if(!On())return Out;
 const TArray<FString> Said=MarkTexts();
 if(Live(F,NightWatch)&&!AnyFrom(F,NightLogPrefix))Out.Add({TEXT("token:nightlog"),TEXT("sheriff"),Said[0]});
 // (only while he is there to tell it: not while his door stands open and he is gone)
 if(Live(F,Visitors)&&!F.HasFinding(BacaFinding)&&!(F.Visitors&&F.Visitors->BacaGone()))Out.Add({TEXT("token:baca"),TEXT("baca"),Said[1]});
 if(Live(F,SameMinute)&&!AnyFrom(F,PolePrefix))Out.Add({TEXT("token:pole"),TEXT("feeder"),Said[2]});
 if(Live(F,RakedGround)&&F.Visitors)if(const FString Held=F.Visitors->HeldPlace();!Held.IsEmpty())Out.Add({TEXT("token:held"),Held,Said[3]});
 return Out;
}

bool S47CaseTokens::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s case tokens: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 const TCHAR* const Four[]={NightWatch,Visitors,SameMinute,RakedGround};
 {
  // each token is a real case's, and the two the plan leaves alone have no words
  bool bLines=LineOf(NightWatch)==1&&LineOf(Visitors)==2&&LineOf(SameMinute)==FS47FreeformCases::MysteryLine&&LineOf(RakedGround)==FS47FreeformCases::RakedLine;
  bLines&=LineOf(TEXT("access.emptyPost"))==FS47FreeformCases::PostLine&&LineOf(TEXT("access.printedMinute"))==FS47FreeformCases::MinuteLine&&LineOf(TEXT("access.nothing"))<0;
  bool bWords=true;for(const TCHAR* A:Four)bWords&=TelexLine(A).Len()>40&&ToastLine(A).Len()>20;
  bWords&=TelexLine(TEXT("access.emptyPost")).IsEmpty()&&TelexLine(TEXT("access.printedMinute")).IsEmpty()&&ToastLine(TEXT("access.fieldlogger")).IsEmpty();
  Check(bLines&&bWords,TEXT("four tokens are the plan's cases' and have a telex line and a toast; the empty post and the printed minute stay unread"));
 }
 {
  // a test's token acts at once, an assessment's once its reply is in, and nothing with the switch off
  Check(LiveFor(true,true,false,false)&&!LiveFor(true,true,true,false)&&LiveFor(true,true,true,true)&&!LiveFor(false,true,true,true)&&!LiveFor(true,false,false,true),
   TEXT("a token acts when held (an assessment's after its reply), never with s47.case.Tokens 0"));
 }
 {
  // the county's clock: fives, and never the canon number, at any minute of the day
  bool bClock=ClockWords(1*3600.+43*60.)==TEXT("01:40")&&ClockWords(86400.*3+23*3600.+59*60.)==TEXT("23:55")&&ClockWords(0)==TEXT("00:00");
  for(int32 Min=0;Min<24*60;++Min)bClock&=!ClockWords(Min*60.+7).Contains(TEXT("47"));
  Check(bClock,TEXT("the night log writes clock times in fives, and no time reads 47"));
 }
 {
  // the night log: evening before midnight, a call named with its place, a quiet night says so
  FLogEntry Late;Late.Clock=86400.*4+2*3600.+12*60.;Late.Kind=TEXT("lights");Late.Title=TEXT("the line shack");
  FLogEntry Early;Early.Clock=86400.*3+22*3600.+31*60.;Early.bPatrol=true;
  const TArray<FString> L=NightLogLines({Late,Early},true);
  const bool bOrder=L.Num()==4&&L[1].StartsWith(TEXT("22:30 / PATROL"))&&L[2].StartsWith(TEXT("02:10 / CALL"))&&L[2].Contains(TEXT("the line shack"))&&L[2].Contains(TEXT("lights"));
  const TArray<FString> Q=NightLogLines({},false);
  Check(bOrder&&Q.Num()==3&&Q[1].StartsWith(TEXT("QUIET"))&&Q[0].Contains(TEXT("night before last")),TEXT("the night log keeps the night's order, names the place called in, and says a quiet night"));
 }
 {
  // Baca says it as it was, three different ways; the pole's three readings differ and carry their hour
  const bool bBaca=BacaWitness(0)!=BacaWitness(1)&&BacaWitness(1)!=BacaWitness(2)&&BacaWitness(-1)==BacaWitness(0);
  const FString Dip=PoleReading(true,true,86400.*2+1*3600.+40*60.),Flutter=PoleReading(true,false,86400.*2+3*3600.),Steady=PoleReading(false,false,0);
  Check(bBaca&&Dip.Contains(TEXT("01:40"))&&Dip.Contains(TEXT("dip"))&&Flutter.Contains(TEXT("03:00"))&&Steady.Contains(TEXT("steady from dusk"))&&Dip!=Flutter,
   TEXT("Baca's witness follows the visitors' hidden cause; pole 31-B reads a dip, a flutter or a steady night, with its hour"));
 }
 {
  // the held day: a day after first light, and only that is a held start
  const double First=7*86400.+6*3600.;
  Check(HeldStart(First)==First+86400.&&IsHeld(7,HeldStart(First))&&!IsHeld(7,First)&&!IsHeld(7,First+3600.),TEXT("the recovery team held a day comes at first light a day later, and only that start reads as held"));
  // the place is reserved while the team is due, and free once it has come (or was looked at first, or an unheld team)
  const double Held=HeldStart(First);
  const bool bPending=HeldPending(7,Held,First+3600.,false,false)&&HeldSkip(TEXT("farm"))==TArray<FString>{TEXT("farm")};
  const bool bAfter=!HeldPending(7,Held,Held+60.,false,false)&&!HeldPending(7,Held,First,true,false)&&!HeldPending(7,First,First-60.,false,false)&&HeldSkip(FString()).IsEmpty();
  Check(bPending&&bAfter,TEXT("the held place is in the pickers' skip list while the team is due and out of it once they have come"));
 }
 {
  // the words: no banned word in anything new (happenings and week-case rules)
  TArray<FString> All;for(const TCHAR* A:Four){All.Add(TelexLine(A));All.Add(ToastLine(A));}
  for(int32 T=0;T<3;++T)All.Add(BacaWitness(T));
  All.Add(PoleReading(true,true,3600.));All.Add(PoleReading(true,false,3600.));All.Add(PoleReading(false,false,0));
  All.Add(HeldToast(TEXT("the line shack")));All.Add(PoleLabel());All.Add(NightLogHead());All.Append(MarkTexts());
  for(const FString& L:NightLogLines({FLogEntry{3600.,TEXT("lights"),TEXT("x"),false},FLogEntry{7200.,TEXT("doors"),TEXT("x"),false},FLogEntry{9000.,TEXT("figure"),TEXT("x"),false},FLogEntry{9600.,TEXT("stock"),TEXT("x"),false},FLogEntry{9900.,TEXT(""),TEXT("x"),true}},true))All.Add(L);
  All.Append(NightLogLines({},false));
  bool bClean=true;
  for(const FString& Text:All)
  {
   const FString Low=Text.ToLower();
   for(const TCHAR* Bad:{TEXT("47"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("cable"),TEXT("thermos"),TEXT("the event")})bClean&=!Low.Contains(Bad);
   TArray<FString> Words;const TCHAR* const Seps[]={TEXT(" "),TEXT("/"),TEXT("\n"),TEXT("\t")};Low.ParseIntoArray(Words,Seps,UE_ARRAY_COUNT(Seps));
   for(FString W:Words){W=W.TrimStartAndEnd();while(!W.IsEmpty()&&!FChar::IsAlpha(W[W.Len()-1]))W.LeftChopInline(1);while(!W.IsEmpty()&&!FChar::IsAlpha(W[0]))W.RightChopInline(1);
    for(const TCHAR* Bad:{TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour")})bClean&=W!=Bad;}
  }
  Check(bClean,TEXT("no banned word or the canon number in the tokens' words"));
 }
 {
  // save and Continue: the token and the reply survive a reload, and with them the token acts again
  FS47FreeformCases C;C.Reset(7);FString Why;
  bool bSaved=C.Open(FS47FreeformCases::RakedLine,20,3600.)&&C.Conclude(FS47FreeformCases::RakedLine,0,Why,20)&&C.HasAccess(RakedGround);
  const bool bBefore=bSaved&&!LiveFor(true,C.HasAccess(RakedGround),true,C.Get(FS47FreeformCases::RakedLine)->bReplied);
  C.MarkReplied(FS47FreeformCases::RakedLine);
  FS47FreeformCases Back;Back.Load(S47J::Read(S47J::Write(C.Save())),7);
  const auto* K=Back.Get(FS47FreeformCases::RakedLine);
  Check(bBefore&&K&&K->bReplied&&LiveFor(true,Back.HasAccess(RakedGround),true,K->bReplied)&&!Back.HasAccess(NightWatch),
   TEXT("an assessment's token waits for its reply, and after a save and Continue both are there and it acts"));
 }
 return OK;
}
