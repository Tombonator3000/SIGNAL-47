// LOOP-R4A-20261117 (critic, round 4: «innholdet finnes, men vises ikke», and nights 5 to 8 go flat): the player has a goal in sight on
// three horizons, tonight, this week and the whole game. What the array's branches give, the station's next thing once the array is
// whole, the next big step on the catalog with its progress, the case board's total, and the surplus sale's day after Dr. Ward's
// letter at the middle of the month (FS47Predecessor::StepMid). Nothing here is saved by the session.
#include "S47Freeform.h"
#include "S47ArrayWear.h"
#include "S47FieldSources.h"
#include "S47FreeformCases.h"
#include "S47FreeformDirector.h"
#include "S47MissionAlderete.h"
#include "S47MissionRock.h"
#include "S47FreeformWorld.h"
#include "S47Openings.h"
#include "S47Places.h"
#include "S47Predecessor.h"
#include "S47SaroKnows.h"
#include "S47Script.h"

FString FS47FreeformSession::KitGoalText(const FString& Title,const FString& Kind,int32 Price,const FString& Waits,int32 Cash)
{
 const FString Why=!Waits.IsEmpty()?TEXT("WAITS FOR ")+Waits.ToUpper()+TEXT(".")
  :Cash>=Price?FString(TEXT("ON THE STORES LIST AT OPS NOW."))
  :FString::Printf(TEXT("ON THE STORES LIST; THE BUDGET IS $%d SHORT."),Price-Cash);
 return FString::Printf(TEXT("STATION GOAL / ARRAY 27 OF 27. NEXT FOR THE %s: %s, $%d. %s"),*Kind.ToUpper(),*Title.ToUpper(),Price,*Why);
}
FString FS47FreeformSession::StationKitLine() const
{
 // only once the worn array is whole (StationGoalLine says nothing more), and only the station's and the truck's own gear
 if(!Field||!Field->ArrayWear().bActive||Field->ArrayWear().NextBranch())return FString();
 for(const FS47KitOffer& O:FS47Openings::Defs())
 {
  const FString Kind=FS47Openings::Kind(O.Id);
  if((Kind!=TEXT("STATION")&&Kind!=TEXT("TRUCK"))||HasKit(O.Id)||FS47Openings::InTown(O.Id))continue;
  return KitGoalText(O.Title,Kind,KitPrice(O.Id),KitWaits(O.Id),Cash);
 }
 return FString();
}
int32 FS47FreeformSession::KitDay(const FString& Id) const
{
 // the catalog's third step (the county's surplus sale) moves with Dr. Ward's word at the middle of the month
 const FS47KitOffer* O=FS47Openings::Def(Id);
 if(O&&O->Week>=3&&Predecessor)return Predecessor->LateCatalogDay();
 return FS47Openings::FirstDay(Id);
}
FString FS47FreeformSession::CatalogProgress(int32 Day,int32 EngineDay,int32 EngineKinds,int32 RdfDay,int32 RdfKinds,bool bEngineOpen,bool bRdfOpen,bool bHaveEngine,bool bHaveRdf)
{
 if(!bHaveEngine&&!bEngineOpen)return Day<EngineDay?FString::Printf(TEXT("ENGINE: DAY %d"),EngineDay):FString::Printf(TEXT("ENGINE: NIGHT RECORDS %d OF 2"),FMath::Clamp(EngineKinds,0,2));
 if(!bHaveRdf&&!bRdfOpen)return Day<RdfDay?FString::Printf(TEXT("RDF: DAY %d"),RdfDay):FString::Printf(TEXT("RDF: NIGHT RECORDS %d OF 3"),FMath::Clamp(RdfKinds,0,3));
 return FString();
}
FString FS47FreeformSession::CatalogNextLine() const
{
 if(!RulesLive())return FString();
 // LOOP-R6B-20261116 (sekvenstest 3): Saucer Rock waits for the magnetometer, said once on the log: that first
 if(const FS47MissionRock* Rock=Director&&Director->Mission()?Director->Mission()->Rock():nullptr;Rock&&Rock->WantsTool())
  return FS47MissionRock::ToolNext(KitPrice(FS47MissionRock::Tool()),KitWaits(FS47MissionRock::Tool()));
 // the first step (what a first field record opens) is TONIGHT's (FieldOpensNext); then the engine, then the direction finder
 if(const FString First=FieldOpensNext();!First.IsEmpty())return TEXT("NEXT / A FIELD RECORD OPENS THE ")+First.ToUpper()+TEXT(".");
 const FString Step=CatalogProgress(DayNumber,KitDay(TEXT("truck_engine")),NightRecordKinds(),KitDay(TEXT("rdf")),NightRecordKinds(),
  KitWaits(TEXT("truck_engine")).IsEmpty(),KitWaits(TEXT("rdf")).IsEmpty(),HasKit(TEXT("truck_engine")),HasKit(TEXT("rdf")));
 return Step.IsEmpty()?FString():TEXT("NEXT / ")+Step+TEXT(".");
}
int32 FS47FreeformSession::CasesConcluded() const
{
 int32 N=0;for(int32 L=0;L<FS47FreeformCases::HiveFollowupLine;++L)if(const auto* C=Cases.Get(L);C&&C->bConcluded)++N;
 return N;
}
FString FS47FreeformSession::CaseTotalLine(int32 Concluded,int32 Day)
{
 const int32 TrackedCases=FS47FreeformCases::HiveFollowupLine;
 const FString Total=FString::Printf(TEXT("CASES %d OF %d CONCLUDED"),FMath::Clamp(Concluded,0,TrackedCases),TrackedCases);
 if(Day<FS47Predecessor::LateCaseDay)return Total+FString::Printf(TEXT(" / LATER CASES OPEN FROM DAY %d"),FS47Predecessor::LateCaseDay);
 if(Day==FS47Predecessor::LateCaseDay)return Total+TEXT(" / LATER CASES OPEN FROM TODAY");
 return Total;
}

// ---------- self-test ----------
bool FS47FreeformSession::HorizonsSelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const FString& Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("LOOP-R4A: ")+Name);};
 { // 1a: the array whole, the station's next gear with its price and what it waits for
  const FString Waits=KitGoalText(TEXT("Yard lights and alarm horn"),TEXT("STATION"),60,TEXT("the county on speaking terms with the station"),200);
  const FString Short=KitGoalText(TEXT("Engine rebuild"),TEXT("TRUCK"),75,FString(),50),Buy=KitGoalText(TEXT("Engine rebuild"),TEXT("TRUCK"),75,FString(),80);
  Check(Waits.StartsWith(TEXT("STATION GOAL / ARRAY 27 OF 27. NEXT FOR THE STATION: YARD LIGHTS AND ALARM HORN, $60."))&&Waits.EndsWith(TEXT("WAITS FOR THE COUNTY ON SPEAKING TERMS WITH THE STATION."))
   &&Short.EndsWith(TEXT("THE BUDGET IS $25 SHORT."))&&Buy.EndsWith(TEXT("AT OPS NOW."))&&S47Script::LintText(Waits).IsEmpty(),TEXT("1a: with the array whole the station goal names the next station or truck gear, its price and why it waits"));
  FS47FreeformSession S(nullptr);S.Begin(nullptr);
  Check(S.StationKitLine().IsEmpty(),TEXT("1a: no worn array (an older save, a fixture): no kit goal"));
  S.Stop();
 }
 { // 1b: what the branches give is real: the spotlight on the west branch, the power bill for the east, a step of the bearing, Ward's points
  const auto* East=FS47ArrayWear::Branch(TEXT("east"));
  bool bBill=East&&East->Dishes.Num()==4;
  for(int32 Week=1;Week<=5&&East;++Week){const int32 Saved=ReviewPowerFor(Week,12)-ReviewPowerFor(Week,12+East->Dishes.Num());bBill&=Saved>=8&&Saved<=12;}
  Check(bBill&&FString(East->Gives).Contains(TEXT("$8 to $12")),TEXT("1b: the east branch's four antennas take $8 to $12 a week off the power bill, as its station goal says (ECON-R3 tariff)"));
  FS47Predecessor::FTally T;T.Concluded=1;T.Field=1;T.Filed=12;T.Clean=12;T.Dishes=27;
  FS47Predecessor::FTally W=T;W.bWhole=true;
  Check(FS47Predecessor::Points(W)==FS47Predecessor::Points(T)+2,TEXT("1b: the far branch (the worn array whole, 27 of 27) is two points with Dr. Ward"));
  Check(FS47Places::StepsTaken(0,0)==0&&FS47Places::SpreadFor(1)<FS47Places::SpreadFor(0),TEXT("1b: a mended branch (the center's splice) makes the bearing one step narrower"));
 }
 { // 3: the next big thing on the catalog, with its progress
  Check(CatalogProgress(5,8,0,15,0,false,false,false,false)==TEXT("ENGINE: DAY 8")&&CatalogProgress(9,8,1,15,1,false,false,false,false)==TEXT("ENGINE: NIGHT RECORDS 1 OF 2")
   &&CatalogProgress(10,8,2,15,2,true,false,false,false)==TEXT("RDF: DAY 15")&&CatalogProgress(16,8,2,15,2,true,false,true,false)==TEXT("RDF: NIGHT RECORDS 2 OF 3")
   &&CatalogProgress(16,8,3,15,3,true,true,true,false).IsEmpty()&&CatalogProgress(30,8,3,22,3,false,false,true,true).IsEmpty(),TEXT("3: NEXT says the engine's and then the direction finder's day or night records, and nothing once both are open"));
 }
 { // 4: the surplus sale's day after the letter at the middle of the month
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.DayNumber=16;
  const bool bDefault=S.KitDay(TEXT("transfer"))==15&&S.KitDay(TEXT("rdf"))==15&&S.KitDay(TEXT("truck_engine"))==8&&S.KitWaits(TEXT("transfer")).IsEmpty();
  bool bHeld=false,bLater=false;
  if(S.Predecessor)
  {
   auto Saved=S47J::New();S47J::Set(Saved,TEXT("seen"),TArray<FString>{TEXT("letter"),TEXT("midterm"),TEXT("midterm-not")});
   S.Predecessor->Begin(Saved,false,16);
   bHeld=S.KitDay(TEXT("transfer"))==22&&!S.KitWaits(TEXT("transfer")).IsEmpty()&&S.KitWaits(TEXT("transfer")).Contains(TEXT("22"));
   S.DayNumber=22;bLater=S.KitWaits(TEXT("transfer")).IsEmpty();
   auto Kept=S47J::New();S47J::Set(Kept,TEXT("seen"),TArray<FString>{TEXT("letter"),TEXT("midterm")});S.Predecessor->Begin(Kept,false,16);S.DayNumber=15;
   bLater&=S.KitDay(TEXT("array_alarm"))==15&&S.KitWaits(TEXT("transfer")).IsEmpty();
  }
  Check(bDefault&&bHeld&&bLater,TEXT("4: kept at the middle of the month the surplus sale opens on day 15; not kept, on day 22; an older save keeps day 15"));
  FS47Predecessor::FTally T;T.Concluded=1;T.Field=1;T.Filed=12;T.Clean=12;T.Dishes=27;T.Land=4;
  FS47Predecessor::FTally Low;
  const FString Yes=FS47Predecessor::MidText(TEXT("June 14"),FS47Predecessor::MidKeeps(T),FS47Predecessor::Points(T),FS47Predecessor::PointsToStay,FS47Predecessor::MissingWords(T));
  const FString No=FS47Predecessor::MidText(TEXT("June 14"),FS47Predecessor::MidKeeps(Low),FS47Predecessor::Points(Low),FS47Predecessor::PointsToStay,FS47Predecessor::MissingWords(Low));
  Check(FS47Predecessor::MidKeeps(T)&&!FS47Predecessor::MidKeeps(Low)&&Yes.Contains(TEXT("I would keep"))&&Yes.Contains(TEXT("day 15"))&&No.Contains(TEXT("I would not keep"))&&No.Contains(TEXT("day 22"))
   &&S47Script::LintText(Yes).IsEmpty()&&S47Script::LintText(No).IsEmpty(),TEXT("4: Dr. Ward's letter on day 14 would or would not keep it, by her points"));
  S.Stop();
 }
 { // 7: the case board's total, and the word for the later cases
  Check(CaseTotalLine(2,5)==TEXT("CASES 2 OF 9 CONCLUDED / LATER CASES OPEN FROM DAY 12")&&CaseTotalLine(2,12).EndsWith(TEXT("FROM TODAY"))&&CaseTotalLine(4,13)==TEXT("CASES 4 OF 9 CONCLUDED"),
   TEXT("7: the case board says CASES n OF 9 CONCLUDED, and that later cases open on day 12"));
 }
 { // 8: one unknown more in the field sack from week 2
  Check(FS47FieldSources::SackUnknowns(1)==2&&FS47FieldSources::SackUnknowns(2)==3&&FS47FieldSources::SackUnknowns(4)==3,TEXT("8: from week 2 the week's sack has a third unknown"));
 }
 bOk&=FS47Predecessor::HorizonSelfTest(Lines);
 bOk&=FS47SaroKnows::CountSelfTest(Lines);
 return bOk;
}
