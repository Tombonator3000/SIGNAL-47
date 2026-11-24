#include "S47Freeform.h"
#include "S47Album.h"
#include "S47CasesWard.h"
#include "S47Dossier.h"
#include "S47FieldPay.h"
#include "S47FieldSamples.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47PhotoLoop.h"
#include "S47Predecessor.h"
#include "HAL/IConsoleManager.h"

// STANDING-20261124 (Tom 24 November: "Instead of money, photos and evidence give points that increase the chance of keeping SARO open?",
// then: build the BLEND). Behind s47.econ.EvidenceStanding; 0 is the game exactly as before. The rules are in S47Freeform.h (EvidenceStanding).
//  Marks: a photograph by its grade, FAINT 1, FAIR 2, CLEAR 4, CLOSE 6 (no grade: 2, as its pay is x1); a jar, a logger tape or a plaster cast
//  by a quarter of its offer at the EvidenceLeads level ($8 a jar: 2, $6 a tape: 2), 1 to 4. A week counts at most 10; every 5 counted is
//  one of Dr. Ward's points, in place of the old part for photographs (3 or more: 1) and land records (4 kinds: 1, 8: 2).
//  A week of three field nights, each with a FAIR or CLEAR frame and a jar or a tape (4 to 6 marks a night): 10, two points.
//  The month: week one two nights (8), weeks two to four full (30), days 29 and 30 one night (4): 42 marks, 8 points against
//  PointsToStay 6; a player out one night a week with a FAIR frame and a jar: 4 a week, 3 or 4 points, the rest from a case and the cards.
//  A desk-only player has none of it: the clean records (2), the night logs (1), the tapes (1), the array (0 to 2), her trust.

namespace
{
 TAutoConsoleVariable<int32> CVarEvidenceStanding(TEXT("s47.econ.EvidenceStanding"),1,
  TEXT("STANDING-20261124: 1 (default): evidence is first of all standing with Dr. Ward: each registered photograph adds to her points by its grade (FAINT 1, FAIR 2, CLEAR 4, CLOSE 6 marks), each jar, tape or cast by its worth, at most 10 marks a week, 5 marks a point; the evidence pays half the EvidenceLeads level and the field allowance is $60 again; the receipts say what it did for the station's standing, and her Monday ledger what moved it. 0 = as before."));
}

bool FS47FreeformSession::EvidenceStanding(){return CVarEvidenceStanding.GetValueOnAnyThread()!=0&&!S47CasesWard::OldRulesRun();}
int32 FS47FreeformSession::PhotoMarks(int32 Grade)
{
 using namespace S47PhotoLoop;
 return Grade==GradeFaint?1:Grade==GradeFair?2:Grade==GradeClear?4:Grade==GradeClose?6:2;
}
int32 FS47FreeformSession::AddStanding(int32 Week,int32 Marks)
{
 if(Marks<=0||Week<1||Week>10000)return 0;
 int32& Raw=StandingWeeks.FindOrAdd(Week);
 const int32 Before=FMath::Min(Raw,int32(StandingWeekCap));
 Raw=FMath::Min(Raw+Marks,1000);
 return FMath::Min(Raw,int32(StandingWeekCap))-Before;
}
int32 FS47FreeformSession::NoteStanding(int32 Marks)
{
 LastStandingOffered=LastStandingCounted=0;
 if(!EvidenceStanding()||Marks<=0)return 0;
 const int32 Week=FS47FieldPay::WeekOf(DayNumber);
 LastStandingOffered=Marks;LastStandingCounted=AddStanding(Week,Marks);
 UE_LOG(LogTemp,Display,TEXT("S47: standing +%d marks (%d counted) in week %d: %d this week, %d in all"),Marks,LastStandingCounted,Week,StandingMarksIn(Week),StandingCounted());
 return LastStandingCounted;
}
int32 FS47FreeformSession::StandingCounted() const
{
 int32 Sum=0;for(const auto& W:StandingWeeks)Sum+=FMath::Clamp(W.Value,0,int32(StandingWeekCap));
 return Sum;
}
int32 FS47FreeformSession::ShotGrade(const FString& ShotId) const
{
 if(!S47PhotoLoop::Grade()||ShotId.IsEmpty()||!M||!M->Night||!M->Night->Album)return S47PhotoLoop::GradeNone;
 const FS47AlbumShot* Shot=M->Night->Album->Shots().FindByPredicate([&ShotId](const FS47AlbumShot& S){return S.Id==ShotId;});
 return Shot?Shot->Grade:S47PhotoLoop::GradeNone;
}
FString FS47FreeformSession::StandingSaid(int32 Offered,int32 Counted)
{
 if(!EvidenceStanding()||Offered<=0)return FString();
 if(Counted<=0)return TEXT("Dr. Ward's file on the station has all it will count from the land this week.");
 return FString::Printf(TEXT("Dr. Ward's file on the station is %sthe better for it."),Counted>=5?TEXT("much "):Counted>=3?TEXT("clearly "):Counted>=2?TEXT(""):TEXT("a little "));
}
void FS47FreeformSession::LoadStanding(const S47J::FObj& Saved)
{
 StandingWeeks.Reset();LastStandingOffered=LastStandingCounted=0;bStandingOld=false;
 if(!Saved.IsValid())return; // a new game: its marks from the start
 const S47J::FObj O=S47J::Obj(Saved,TEXT("standing"));
 if(!O.IsValid()){bStandingOld=true;return;} // a save from before the marks (or made with the switch at 0): counts at least as before
 bStandingOld=S47J::Bool(O,TEXT("old"));
 if(const S47J::FObj W=S47J::Obj(O,TEXT("weeks")))for(const auto& Pair:W->Values)
 {
  double N=0;const int32 Week=FCString::Atoi(*Pair.Key);
  if(Week>=1&&Week<=10000&&Pair.Value.IsValid()&&Pair.Value->TryGetNumber(N)&&FMath::IsFinite(N)&&N>=1)StandingWeeks.Add(Week,FMath::Min(int32(N),1000));
 }
}
void FS47FreeformSession::SaveStanding(const S47J::FObj& Record) const
{
 if(!Record.IsValid()||(!EvidenceStanding()&&StandingWeeks.IsEmpty()))return; // the switch at 0 and nothing kept: as before
 const S47J::FObj O=S47J::New(),W=S47J::New();
 for(const auto& Pair:StandingWeeks)if(Pair.Value>0)S47J::Set(W,*FString::FromInt(Pair.Key),Pair.Value);
 S47J::Set(O,TEXT("weeks"),W);if(bStandingOld)S47J::Set(O,TEXT("old"),true);
 S47J::Set(Record,TEXT("standing"),O);
}

// ---------------------------------------------------------------- Dr. Ward
int32 FS47Predecessor::EvidencePoints(const FTally& C)
{
 const int32 Marked=FMath::Max(0,C.Evidence)/FS47FreeformSession::StandingPerPoint;
 const int32 AsBefore=(C.Photos>=3?1:0)+(C.Land>=8?2:C.Land>=4?1:0);
 return FMath::Max(Marked,C.bOldEvidence?AsBefore:0);
}
FString FS47Predecessor::MovedLine(int32 WeekMarks)
{
 if(!FS47FreeformSession::EvidenceStanding())return FString();
 return WeekMarks>=FS47FreeformSession::StandingPerPoint?TEXT("Mostly on the strength of what came in from the land."):WeekMarks>0?TEXT("Some of it on what came in from the land."):TEXT("Nothing came in from the land this week.");
}

// ---------------------------------------------------------------- the checks (with the switch at 1; the old ones hold it at 0)
bool FS47FreeformSession::StandingSelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const FString& Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("STANDING: ")+Name);};
 using FP=FS47Predecessor;namespace PL=S47PhotoLoop;
 const FSwitchScope On(TEXT("s47.econ.EvidenceStanding"),1),Leads(TEXT("s47.econ.EvidenceLeads"),1);
 Check(EvidenceStanding(),TEXT("s47.econ.EvidenceStanding is 1 as shipped, and held on for these checks"));
 // 1. quality orders the points: two frames a week for four weeks of each grade
 {
  int32 P[4]={0,0,0,0};
  for(int32 G=PL::GradeFaint;G<=PL::GradeClose;++G)
  {
   FS47FreeformSession S(nullptr);S.Begin(nullptr);
   for(int32 W=1;W<=4;++W)S.AddStanding(W,2*PhotoMarks(G));
   FP::FTally T;T.Evidence=S.StandingCounted();P[G]=FP::Points(T);S.Stop();
  }
  FP::FTally Zero;
  Check(PhotoMarks(PL::GradeFaint)<PhotoMarks(PL::GradeFair)&&PhotoMarks(PL::GradeFair)<PhotoMarks(PL::GradeClear)&&PhotoMarks(PL::GradeClear)<PhotoMarks(PL::GradeClose)&&PhotoMarks(PL::GradeNone)==PhotoMarks(PL::GradeFair)
   &&P[0]<P[1]&&P[1]<P[2]&&P[2]<P[3]&&FP::Points(Zero)<P[0]&&RecordMarks(S47Samples::WardPay)==2&&RecordMarks(LoggerPay)==2&&RecordMarks(3)==1&&RecordMarks(40)==4,
   FString::Printf(TEXT("the points go by the frames' grade: two a week for four weeks, FAINT %d, FAIR %d, CLEAR %d, CLOSE %d over %d with none; a jar or a tape 2 marks"),P[0]-FP::Points(Zero),P[1]-FP::Points(Zero),P[2]-FP::Points(Zero),P[3]-FP::Points(Zero),FP::Points(Zero)));
 }
 // 2. the week's cap: one lucky night is two points at most
 {
  FS47FreeformSession S(nullptr);S.Begin(nullptr);
  const int32 First=S.AddStanding(1,4*PhotoMarks(PL::GradeClose)),Then=S.AddStanding(1,PhotoMarks(PL::GradeClear)),Next=S.AddStanding(2,PhotoMarks(PL::GradeFair));
  FP::FTally T;T.Evidence=S.StandingCounted();
  Check(First==StandingWeekCap&&Then==0&&Next==2&&S.StandingCounted()==StandingWeekCap+2&&FP::EvidencePoints(T)==2&&StandingWeekCap/StandingPerPoint<FP::PointsToStay
   &&StandingSaid(6,0).Contains(TEXT("all it will count"))&&StandingSaid(4,4).Contains(TEXT("clearly"))&&StandingSaid(6,6).Contains(TEXT("much"))&&StandingSaid(1,1).Contains(TEXT("a little")),
   FString::Printf(TEXT("a week counts %d marks at most (%d a point): four CLOSE frames in one night are %d points of the %d she needs; the receipt says when the week is full"),int32(StandingWeekCap),int32(StandingPerPoint),FP::EvidencePoints(T),FP::PointsToStay));
  S.Stop();
 }
 // 3. registered evidence: half the pay, the marks by its offer, and the words on the receipt
 {
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  const int32 Cash0=S.Budget();const int32 Paid=S.EarnFieldFor(S47Samples::WardPay,TEXT("sample to Dr. Ward"),FString(),TEXT("sample-ground"));
  const FString Said=S.StandingNow();
  const int32 Photo=S.EarnFieldFor(20,TEXT("photo credit"),FString(),TEXT("photo"));const int32 Marks=S.StandingMarksIn(1);
  FS47FreeformDirector::FPhotoClaim C;C.Id=TEXT("strange.pale.n3");C.SourceId=TEXT("src.n3.1");C.Quality=.3;
  Check(Paid==4&&S.Budget()==Cash0+4+Photo&&Photo==20&&Marks==2&&Said==TEXT("Dr. Ward's file on the station is the better for it.")&&SideCapNow()==SideCap&&EvidencePay(20)==10&&EvidencePay(27)==14
   &&FS47FreeformDirector::ClaimReward(C)==EvidencePay(FS47FreeformDirector::ClaimRewardLead(C))&&FS47FreeformDirector::ClaimRewardLead(C)==2*FS47FreeformDirector::StrangeBase(TEXT("pale")),
   FString::Printf(TEXT("a jar pays $%d (was $%d) and adds 2 marks; a photograph at a source pays half its EvidenceLeads pay ($%d of $%d), its marks are its grade's; the allowance is $%d"),Paid,S47Samples::WardPay,FS47FreeformDirector::ClaimReward(C),FS47FreeformDirector::ClaimRewardLead(C),SideCapNow()));
  S.Stop();
 }
 // 4. week one's cash for the desk-only player and the one out three nights, by the LOOP-SIMPLE test's own sums (S47Freeform.cpp)
 {
  const int32 Cut=PayAfterDaysFor(0,true)-PayAfterDaysLead(0);
  const int32 Earned[4]={246-27-22*Cut,195-21*Cut,205-21*Cut,195-21*Cut};
  bool bDesk=true;int32 Net[4];
  for(int32 W=0;W<4;++W){Net[W]=Earned[W]-(ReviewPowerFor(W+1,11,true)+ReviewFuel);bDesk&=Net[W]>=0;}
  const int32 Card=PayAfterDays(0)+OnTimeBonus+CleanBonus;
  const int32 Photos=EvidencePay(FS47FreeformDirector::SourceReward(20,.25))+EvidencePay(FS47FreeformDirector::SourceReward(20,.12));
  const int32 Allowance=FMath::Min(SideCapNow(),Photos+EvidencePay(LoggerPay)+EvidencePay(S47Samples::WardPay)),Outside=2*FirstKindPay+CloseWorkPay,FieldCosts=WearCap+2*FilmPerPrint+TapePerTake;
  const int32 FieldNet=Earned[0]-3*Card+Allowance+Outside-(ReviewPowerFor(1,11,true)+ReviewFuel+FieldCosts);
  // one ordinary outing: a FAIR frame at a source and a jar, against twelve frames of film ($10 a roll of 36), two prints at $2, 10 km of truck
  const int32 Outing=PL::GradedPay(EvidencePay(FS47FreeformDirector::SourceReward(20,.12)),PL::GradeFair)+EvidencePay(S47Samples::WardPay);
  const int32 OutingCost=FMath::CeilToInt(12*10./36.)+2*FilmPerPrint+WearFor(10);
  Check(PayAfterDays(0)==PayAfterDaysLead(0)&&bDesk&&Net[0]>=0&&Net[0]<=150&&FieldNet>=0&&FieldNet<=150&&FieldNet>Net[0]&&Outing>OutingCost&&Outing-OutingCost<=10&&Net[0]>=40&&FieldNet>=40,
   FString::Printf(TEXT("week one: desk-only keeps $%d, out three nights too $%d (allowance $%d, outside it $%d, field costs $%d), both inside $0 to $150; weeks 2-4 desk-only $%d, $%d, $%d; an outing pays $%d against $%d; the $40 magnetometer in week one for both"),
    Net[0],FieldNet,Allowance,Outside,FieldCosts,Net[1],Net[2],Net[3],Outing,OutingCost));
 }
 // 5. a kept original gives no standing: she never sees it
 {
  FP::FTally Sent;Sent.Filed=10;Sent.Clean=6;
  FP::FTally Kept=Sent;Kept.Filed=14;Kept.Clean=10;Kept.KeptFiled=4;Kept.KeptClean=4;Kept.Kept=4;
  bool bOff=false,bAskOff=false;
  {const FSwitchScope Off(TEXT("s47.econ.EvidenceStanding"),0);bOff=FP::Points(Kept)>FP::Points(Sent);bAskOff=!OriginalAskText(TEXT("D3-1")).Contains(TEXT("never sees"));}
  Check(FP::Points(Kept)==FP::Points(Sent)&&bOff&&bAskOff&&OriginalAskText(TEXT("D3-1")).Contains(TEXT("where Dr. Ward never sees it")),
   TEXT("four clean originals kept at the station add nothing to her points (they did through the share of readable records with the switch at 0); the binder's question says she never sees a kept one"));
 }
 // 6. her ledger says what moved it; the fourth word; the notebook's line has the word
 {
  FP::FTally T;T.Filed=6;T.Arrears=12;T.WeekMarks=6;
  FP::FTally Quiet=T;Quiet.WeekMarks=0;FP::FTally Some=T;Some.WeekMarks=2;
  FP::FTally Strong;Strong.Filed=12;Strong.Clean=12;Strong.Concluded=3;Strong.Field=1;Strong.Evidence=30;
  const FString Ledger=FP::LedgerText(T),Line=FP::StandingText(30,T);
  bool bOff=false;
  {const FSwitchScope Off(TEXT("s47.econ.EvidenceStanding"),0);bOff=!FP::LedgerText(T).Contains(TEXT("from the land."))&&FCString::Strcmp(FP::PointsWord(2*FP::PointsToStay),TEXT("sound"))==0&&!FP::StandingText(30,T).Contains(TEXT("THE RECORD"));}
  Check(Ledger.Contains(TEXT("The rest of the record: thin.\nMostly on the strength of what came in from the land."))&&FP::LedgerText(Quiet).EndsWith(TEXT("Nothing came in from the land this week."))&&FP::LedgerText(Some).Contains(TEXT("Some of it on"))
   &&FCString::Strcmp(FP::PointsWord(2*FP::PointsToStay),TEXT("strong"))==0&&FCString::Strcmp(FP::PointsWord(FP::PointsToStay),TEXT("sound"))==0&&FP::Points(Strong)>=2*FP::PointsToStay&&Line.Contains(TEXT(", THE RECORD THIN. MISSING:"))&&bOff,
   *(TEXT("her Monday ledger's second line says what moved it, the points read thin, fair, sound or strong, the notebook's line the same word: ")+Line));
  TArray<FString> Said={StandingSaid(1,1),StandingSaid(2,2),StandingSaid(4,4),StandingSaid(6,6),StandingSaid(6,0),FP::MovedLine(0),FP::MovedLine(2),FP::MovedLine(6),FString(FP::PointsWord(2*FP::PointsToStay)),OriginalAskText(TEXT("D3-1"))};
  const FString Bad=S47Dossier::LintWords(Said);
  Check(Bad.IsEmpty(),TEXT("the standing words pass the word check")+(Bad.IsEmpty()?FString():TEXT(": ")+Bad.Left(200)));
 }
 // 7. the marks survive a save; a save from before them counts its photographs and land records as before
 {
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.AddStanding(1,7);S.AddStanding(3,12);
  const S47J::FObj Kept=S47J::Read(S47J::Write(S.Save()));
  FS47FreeformSession Back(nullptr);Back.Begin(Kept);
  const S47J::FObj Older=S47J::Read(S47J::Write(S.Save()));Older->RemoveField(TEXT("standing"));
  FS47FreeformSession Old(nullptr);Old.Begin(Older);
  const S47J::FObj Again=S47J::Read(S47J::Write(Old.Save()));FS47FreeformSession OldBack(nullptr);OldBack.Begin(Again);
  FP::FTally Was;Was.Photos=3;Was.Land=8;FP::FTally WasNew=Was;Was.bOldEvidence=true;
  Check(Back.StandingMarksIn(1)==7&&Back.StandingMarksIn(3)==12&&Back.StandingCounted()==17&&!Back.StandingOld()&&Old.StandingOld()&&Old.StandingCounted()==0&&OldBack.StandingOld()
   &&FP::EvidencePoints(Was)==3&&FP::EvidencePoints(WasNew)==0,
   TEXT("the week's marks survive a save; an older save (no marks kept) counts its photographs and land records at least as before, and stays so after a save"));
  S.Stop();Back.Stop();Old.Stop();OldBack.Stop();
 }
 // 8. the month against PointsToStay: a field player and a desk-only player
 {
  FP::FTally Field;Field.Filed=24;Field.Clean=20;Field.Concluded=1;Field.Field=1;Field.Dishes=11;Field.Logs=FP::LogsForPoint;Field.Evidence=8+30+4;
  FP::FTally Light=Field;Light.Evidence=4*4;
  FP::FTally Desk;Desk.Filed=60;Desk.Clean=55;Desk.Dishes=11;Desk.Logs=FP::LogsForPoint;Desk.Tapes=2;
  Check(FP::Points(Field)>=FP::PointsToStay+3&&FP::Decide(Field)==FP::EOutcome::Stays&&FP::Points(Light)>=FP::PointsToStay&&FP::Points(Desk)<FP::PointsToStay,
   FString::Printf(TEXT("the month: out three nights a week %d points (%d of them the evidence), out one night a week %d, desk only %d, against %d"),FP::Points(Field),FP::EvidencePoints(Field),FP::Points(Light),FP::Points(Desk),FP::PointsToStay));
 }
 return bOk;
}
