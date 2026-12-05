#include "S47CasesWard.h"
#include "S47TextCritic.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47FreeformJobs.h"
#include "S47FreeformTerminal.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Predecessor.h"
#include "S47PredecessorText.h"
#include "S47SaroKnows.h"
#include "S47Script.h"
#include "S47Tension.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47TextFix.h"
#include "S47PointOut.h"
#include "S47FarmSite.h"
#include "S47FieldPay.h"
#include "S47HiveAuthor.h"
#include "S47HiveMark.h"
#include "S47PhotoLoop.h"

// CASES-WARD-20261124 (Docs: the analysis of 24 November, sections 6 and 7, "Det jeg anbefaler" 2 and 3). Everything here sits behind
// one of four switches; 0 is the game exactly as before. Nothing is taken from an older save: a case it carried half way under the
// old rules goes on with what it has (its kept test results are pieces brought), and one closed under the old rules stays closed.

namespace
{
 TAutoConsoleVariable<int32> CVarSimpleCases(TEXT("s47.loop.SimpleCases"),1,
  TEXT("CASES-WARD-20261124: 1 a case is one open question on the OPS case board; each fitting piece of evidence brought in (a recording, a photograph, a field record, a sample) ticks it on with one plain line, and three (a two-place question: two) close it. No explanations to pick, no control tests. 0 the three explanations and their tests as before."));
 TAutoConsoleVariable<int32> CVarCasesFromWeek2(TEXT("s47.loop.CasesFromWeek2"),1,
  TEXT("CASES-WARD-20261124: 1 the case board is shut in week one (nights 1 to 7) with one line saying it opens Monday, and the job cards' instrument comparisons wait for week two. 0 as before."));
 TAutoConsoleVariable<int32> CVarWardLedger(TEXT("s47.ward.Ledger"),1,
  TEXT("CASES-WARD-20261124: 1 Dr. Ward's Monday note ends with her five conditions as plain lines (questions carried through, one from out on the land, owed on the sheet, cards filed, and the rest as thin, fair or sound). 0 as before."));
 TAutoConsoleVariable<int32> CVarOriginalsEarly(TEXT("s47.ward.OriginalsEarly"),1,
  TEXT("CASES-WARD-20261124: 1 MERIDIAN / ROUTING 7's telex comes at the turn into week three, not after the assessment, and from then on each original filed at the binder is sent up with the weekly report (paid, counts for Dr. Ward) or kept at the station (not paid, counted as kept). 0 as before."));
 // TOM-1127-23 (Tom 27 Nov, DECISIONS «30-nattershistorien, runde 2» (4)): ROUTING 7 on day 16, and its point 4 after the credits.
 TAutoConsoleVariable<int32> CVarRouting16(TEXT("s47.story.Routing16"),1,
  TEXT("TOM-1127-23: 1 ROUTING 7's early telex (s47.ward.OriginalsEarly) on day 16 at 08:00, the morning after night 15's light outside the house. 0 = day 15, as before."));
 TAutoConsoleVariable<int32> CVarPart4After(TEXT("s47.story.Part4After"),1,
  TEXT("TOM-1127-23: 1 ROUTING 7's point 4 (April 1 to 13, kept back by s47.tension.Credits) comes after the end credits: the credits roll after the assessment night without waiting for it, and point 4 is on the telex the morning after the roll, once Continue has taken the player back in. 0 = as before: the morning after the letter, the credits waiting until it is read."));
 // STORY-REST-20261201 (STORY_ANALYSE T3, T4; TEKST_KRITIKK 8): the rest of the story analyst's small structural fixes.
 TAutoConsoleVariable<int32> CVarRest1201(TEXT("s47.story.Rest1201"),1,
  TEXT("STORY-REST-20261201: 1 what was found of Reyes counts toward the month (wagon 23 found, the notebook with the deputy: a point each) and Dr. Ward says so in her Monday note and a closing letter; her line has three MERIDIAN topics once their traces are in hand (the contract, her office's telex ahead, all eight); Dale's plain evening reply on the walkie is never his \"The amber is normal\". 0 = as before."));
 TAutoConsoleVariable<int32> CVarCaseHonest(TEXT("s47.case.Honest"),1,
  TEXT("CASE-HONEST-20261203: 1 OUT ON THE LAND never closes itself on a piece from the Hive's act (its marks, its lights, the lure's place): its cause is held at Not accounted for, the player files the report on the OPS case board from the case's own answers, the morning telex says only FILED, NOT CHECKED., and Dr. Ward answers in her Monday note inside the week's cap; a CLEAR or CLOSE photograph weighs two pieces. 0 = as before."));
 IConsoleVariable* const* Vars()
 {
  static IConsoleVariable* const All[4]={CVarSimpleCases.AsVariable(),CVarCasesFromWeek2.AsVariable(),CVarWardLedger.AsVariable(),CVarOriginalsEarly.AsVariable()};
  return All;
 }
 const TCHAR* const DayNames[]={TEXT("Monday"),TEXT("Tuesday"),TEXT("Wednesday"),TEXT("Thursday"),TEXT("Friday"),TEXT("Saturday"),TEXT("Sunday")};
 // The first sentence (or line) of a record, plain and short.
 FString FirstSentence(const FString& Text)
 {
  FString S=Text;int32 Stop=INDEX_NONE;
  if(S.FindChar(TEXT('\n'),Stop))S=S.Left(Stop);
  if(S.FindChar(TEXT('.'),Stop)&&Stop>0)S=S.Left(Stop);
  S.TrimStartAndEndInline();
  if(S.Len()>110){const int32 Space=S.Left(110).Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromEnd);S=S.Left(Space>30?Space:110)+TEXT("...");}
  return S;
 }
}

bool S47CasesWard::OldRulesRun()
{
 static const bool bOld=[]
 {
  const TCHAR* Line=FCommandLine::Get();if(!Line||FParse::Param(Line,TEXT("S47NewCases")))return false;
  const FString L=Line;
  for(const TCHAR* Flag:{TEXT("-S47AssessMonthTest"),TEXT("-S47CaseField"),TEXT("-S47FirstHourTest"),TEXT("-S47FieldPlanTest"),TEXT("-S47MenuPointer"),TEXT("-S47FreeformTest"),TEXT("-S47FreeformEvidenceTest")})
   if(L.Contains(Flag))return true;
  return false;
 }();
 return bOld;
}
bool S47CasesWard::On(ESwitch S)
{
 return Vars()[int32(S)]->GetInt()!=0&&!OldRulesRun();
}
void S47CasesWard::HoldSet(IConsoleVariable* V,int32 Value,int32& Was,uint32& WasFlags)
{
 if(!V)return;
 Was=V->GetInt();WasFlags=uint32(V->GetFlags());
 V->Set(Value,ECVF_SetByConsole); // the strongest SetBy: never refused
}
void S47CasesWard::HoldRestore(IConsoleVariable* V,int32 Was,uint32 WasFlags)
{
 if(!V)return;
 V->Set(Was,ECVF_SetByConsole);V->SetFlags(EConsoleVariableFlags(WasFlags)); // the value and the priority it was set by, as before
}
S47CasesWard::FSwitches::FSwitches(int32 Value)
{
 for(int32 I=0;I<4;++I)HoldSet(Vars()[I],Value,Was[I],WasFlags[I]);
}
S47CasesWard::FSwitches::~FSwitches()
{
 for(int32 I=0;I<4;++I)HoldRestore(Vars()[I],Was[I],WasFlags[I]);
}

// ---------------------------------------------------------------- the session: one question, a few pieces
bool FS47FreeformSession::SimpleCasesOn(){return S47CasesWard::On(S47CasesWard::ESwitch::SimpleCases);}
bool FS47FreeformSession::CasesFromWeek2On(){return S47CasesWard::On(S47CasesWard::ESwitch::CasesFromWeek2);}
bool FS47FreeformSession::CasesHeld() const{return CasesFromWeek2On()&&DayNumber<=7;}
bool FS47FreeformSession::ControlStepsHeld(int32 JobDay) const{return CasesFromWeek2On()&&JobDay<=7;}
FString FS47FreeformSession::CaseBoardOpensLine() const
{
 const int32 Day=int32(DateOfDay(8).GetDayOfWeek());
 return FString::Printf(TEXT("The case board opens on %s. Until then, the cards and the land."),DayNames[FMath::Clamp(Day,0,6)]);
}
bool FS47FreeformSession::NoteCaseOnce(int32 Line,const FString& Text) const
{
 // PLAY-1127-B (5): every path that says "Noted for the case board" shares this guard (CaseNewsLine and BringPiece)
 if(!S47TextFixOn())return true;
 const int64 Key=int64(Line)*100000+DayNumber;
 if(CaseNotedDay.Contains(Key))return false;
 const double* Was=CaseNotedAt.Find(Text);
 if(Was&&WorldClock-*Was<600.)return false;
 CaseNotedDay.Add(Key);CaseNotedAt.Add(Text,WorldClock);
 return true;
}
FString FS47FreeformSession::CaseNewsLine(int32 Line,const FString& Old) const
{
 if(Line<0||Line>=FS47FreeformCases::CaseCount)return Old;
 const FString Title=FS47FreeformCases::Def(Line).Title;
 if(CasesHeld()){const FString Said=TEXT("Noted for the case board: ")+Title+TEXT(". ")+CaseBoardOpensLine();return NoteCaseOnce(Line,Said)?Said:FString();} // (empty: already said, Changed says nothing)
 if(Line==FS47FreeformCases::HiveFollowupLine)return TEXT("New field evidence. File your follow-up on the OPS case board.");
 if(SimpleCasesOn())return FString::Printf(TEXT("A new question on the OPS case board: %s. Bring in what you find for it."),*Title);
 return Old;
}
FString FS47FreeformSession::PieceLine(const FString& Id,const FString& Text) const
{
 const TCHAR* Kind=TEXT("A record");
 if(Id.Contains(TEXT("sample")))Kind=TEXT("A sample");
 else if(Id.StartsWith(TEXT("tripcam_d"))||Id.Contains(TEXT("photo")))Kind=TEXT("A photograph");
 else if(Id==TEXT("pulse-review")||Id.StartsWith(TEXT("extra_pulse"))||Id.StartsWith(TEXT("mains-ride"))||Id.StartsWith(TEXT("fieldlogger"))||Id.StartsWith(TEXT("time_disagreement"))||Id.StartsWith(TEXT("duplicate_print")))Kind=TEXT("A recording");
 else if(Id.StartsWith(TEXT("unsigned_telex")))Kind=TEXT("A telex");
 else if(FieldRecordKey(Id))Kind=TEXT("A field record");
 const FString First=FirstSentence(Text);
 return First.IsEmpty()?FString::Printf(TEXT("%s, day %d."),Kind,DayNumber):FString::Printf(TEXT("%s: %s."),Kind,*First);
}
bool FS47FreeformSession::PieceFromLand(int32 Line,const FString& Id,bool bWhereNow) const
{
 if(Line==FS47FreeformCases::LandLine||FieldRecordKey(Id))return true;
 if(Line>=0&&Line<FS47FreeformCases::CaseCount)if(const auto* Y=FS47FreeformCases::Def(Line).Mystery)for(const auto& Clue:Y->Clues)
 {
  const FString Where=Clue.Place;
  if((Id==Clue.Finding||Id.StartsWith(FString(Clue.Finding)+TEXT(".day")))&&!Where.StartsWith(TEXT("SARO"))&&!Where.StartsWith(TEXT("The OPS")))return true;
 }
 // Brought in where it was found: away from the station's own ground (as RecordEvidence stamps a field record).
 if(!bWhereNow||!M||!IsValid(M->Web.Get())||!IsValid(M->Player.Get()))return false;
 return M->Web->Area()!=TEXT("saro")||FVector2D(M->Player->Pos.X,M->Player->Pos.Z).Size()>=220;
}
FString FS47FreeformSession::PieceKey(const FString& Id,int32 Day)
{
 // Already dated (Base.dayN), or a key of its own (with a dot: an observation's, a photograph's): as it is. A bare kind: its night.
 int32 Dot=INDEX_NONE;
 if(Id.FindLastChar(TEXT('.'),Dot))return Id;
 return FString::Printf(TEXT("%s.day%d"),*Id,FMath::Max(0,Day));
}
FString FS47FreeformSession::RepeatKey(const FString& Base) const
{
 return Findings.Contains(Base)?FString::Printf(TEXT("%s.day%d"),*Base,DayNumber):Base;
}
void FS47FreeformSession::FillOlderPieces()
{
 // An older save's open question counts what it already kept: its leads, and the findings of its kind in the notebook (those
 // RecordEvidence brings as pieces today), each once and by its night; its kept test results count too (PieceCount). A save made
 // since carries its pieces itself ("pieceRules"), and this is not done again. Closed questions stay as they were.
 if(!Cases.FromBeforePieces())return;
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
 {
  const auto* C=Cases.Get(Line);if(!C||!C->bOpen||C->bConcluded||!C->Pieces.IsEmpty())continue;
  TArray<FString> Kept=C->Leads;
  if(Line>0)for(const auto& F:Findings)if(FS47FreeformCases::LineForFinding(F.Key)==Line&&!FS47FreeformCases::IsCaseRecord(F.Key)&&!F.Key.StartsWith(TEXT("taken-"))&&!F.Key.StartsWith(TEXT("flood-room-")))Kept.AddUnique(F.Key);
  Kept.Sort([this](const FString& A,const FString& B){const int32 DA=FindingDays.FindRef(A),DB=FindingDays.FindRef(B);return DA==DB?A<B:DA<DB;});
  int32 Added=0;
  for(const FString& Id:Kept)
  {
   const int32 Night=FindingDays.Contains(Id)?FindingDays.FindRef(Id):DayNumber;
   Added+=Cases.AddPiece(Line,PieceKey(Id,Night),PieceLine(Id,Findings.FindRef(Id)),PieceFromLand(Line,Id,false))?1:0;
  }
  if(Added>0)UE_LOG(LogTemp,Display,TEXT("S47: case %d from an older save: %d kept traces counted as pieces"),Line+1,Added);
 }
}
bool FS47FreeformSession::BringPiece(int32 Line,const FString& Id,const FString& Said,bool bLand,int32 Grade)
{
 return BringPieceFrom(Line,Id,Said,bLand,Grade,PieceFromHive(Line,Id));
}
bool FS47FreeformSession::BringPieceFrom(int32 Line,const FString& Id,const FString& Said,bool bLand,int32 Grade,bool bFromHive)
{
 if(!SimpleCasesOn()||Id.IsEmpty())return false;
 using FC=FS47FreeformCases;
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen)return false;
 const bool bHonest=S47CaseHonest::On();
 const FString Key=PieceKey(Id,DayNumber);
 if(Line==FC::LandLine&&C->bConcluded&&C->bByPieces&&!C->bHive&&bHonest&&bFromHive)
 {
  // The earlier report remains filed. Only the new finding belongs to the follow-up.
  if(Key.Len()>160||C->Pieces.Contains(Key))return false;
  const int32 Followup=FC::HiveFollowupLine;
  const bool bOpened=Cases.Open(Followup,DayNumber,WorldClock);
  if(!Cases.AddPiece(Followup,Key,Said,bLand))return false;
  Cases.MarkHive(Followup);
  Cases.AddLead(Followup,Id,DayNumber,WorldClock);
  Changed(bOpened?CaseNewsLine(Followup,FString()):FString());
  return true;
 }
 if(C->bConcluded||Line==FC::HiveFollowupLine)return false;
 // A CLEAR or CLOSE frame weighs one more on the original land question when one of its pieces is from the Hive.
 if(!Cases.AddPiece(Line,Key,Said,bLand,bHonest&&Line==FC::LandLine&&S47CaseHonest::Good(Grade)))return false;
 const bool bHive=bHonest&&bFromHive&&Cases.MarkHive(Line);
 if(bHive)
 {
  // kept without a word: what the player stands at is not answered for them (SPILLERREISE.md 4.2); the board has it
  UE_LOG(LogTemp,Display,TEXT("S47: case %d piece from the Hive's act, kept for the player's filing (cause held at not accounted for: %s): %s"),Line+1,Cases.Get(Line)->Truth==FS47FreeformCases::LandUnaccounted?TEXT("yes"):TEXT("no, a kept control says otherwise"),*Id);
  Changed();return true;
 }
 // review 24 Nov: in week one the piece is kept and counted when the board opens (SettlePieces from day 8); the line says just that
 if(CasesHeld())
 {
  // (the first piece of a question just opened: its news line has said this already, CaseNewsLine)
  // PLAY-1127-B (5): once per case and day, not at every piece
  if(Cases.Get(Line)->Pieces.Num()>1){const FString Noted=TEXT("Noted for the case board: ")+FString(FS47FreeformCases::Def(Line).Title)+TEXT(". ")+CaseBoardOpensLine();if(NoteCaseOnce(Line,Noted))Changed(Noted);}
  UE_LOG(LogTemp,Display,TEXT("S47: case %d piece noted in week one: %s"),Line+1,*Id);
  return true;
 }
 const int32 Need=FS47FreeformCases::PiecesNeeded(Line),Have=FMath::Min(Cases.PieceCount(Line),Need);
 Changed(FString::Printf(TEXT("%s, %d of %d: %s"),FS47FreeformCases::Def(Line).Title,Have,Need,*Said));
 UE_LOG(LogTemp,Display,TEXT("S47: case %d piece %d of %d: %s%s"),Line+1,Have,Need,*Id,bLand?TEXT(" (from the land)"):TEXT(""));
 SettlePieces(Line);
 return true;
}
void FS47FreeformSession::SettlePieces(int32 Line)
{
 if(!SimpleCasesOn()||CasesHeld()||Line==FS47FreeformCases::HiveFollowupLine)return;
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen||C->bConcluded||Cases.PieceCount(Line)<FS47FreeformCases::PiecesNeeded(Line))return;
 if(!S47CaseHonest::AutoCloses(S47CaseHonest::On(),C->bHive))return; // CASE-HONEST-20261203: the player files it (OpenSimpleCaseBoard)
 if(!ConcludeCase(Line,0,true))return;
 const auto& D=FS47FreeformCases::Def(Line);
 Feedback=FString(D.Title)+(D.Mystery?TEXT(": that is enough to close the question. The reply comes by telex in the morning."):TEXT(": that is enough to close the question. The records reply is at the telex."));
 Changed(Feedback);
 UE_LOG(LogTemp,Display,TEXT("S47: case %d closed on %d pieces, %d from the land, day %d"),Line+1,Cases.PieceCount(Line),Cases.Get(Line)->LandPieces,DayNumber);
}
FS47FreeformSession::FCaseStep FS47FreeformSession::GatherStep(int32 Line) const
{
 FCaseStep S;const auto* C=Cases.Get(Line);if(!C||!C->bOpen||C->bConcluded)return S;
 const FString Title=FS47FreeformCases::Def(Line).Title;
 const int32 Need=FS47FreeformCases::PiecesNeeded(Line),Have=FMath::Min(Cases.PieceCount(Line),Need);
 S.Step=ECaseStep::Gather;
 if(HonestWaits(Line))
 {
  S.Step=ECaseStep::File; // (the board's star: something to do there, CaseAwaitingChoice)
  // CASE-HONEST-20261203: what was seen out there waits for the player's own report, not for more pieces
  S.Short=TEXT("FILE YOUR REPORT");
  S.Next=FString::Printf(TEXT("OPS / CASE BOARD: %s. %s."),*Title,*S.Short);
  S.Card=FString::Printf(TEXT("CASE // %s: %s."),*Title,*S.Short);
  S.Task=FString::Printf(TEXT("CASE / %s: file your report on the OPS case board"),*Title);
  return S;
 }
 S.Short=FString::Printf(TEXT("BRING IN WHAT YOU FIND / %d OF %d"),Have,Need);
 S.Next=FString::Printf(TEXT("OPS / CASE BOARD: %s. %s."),*Title,*S.Short);
 S.Card=FString::Printf(TEXT("CASE // %s: %s."),*Title,*S.Short);
 S.Task=FString::Printf(TEXT("CASE / %s: bring in what you find (%d of %d)"),*Title,Have,Need);
 // PLAN-CHECK-5 / P3 (s47.case.PointOut): the question that points out says where today
 if(Line==FS47FreeformCases::LandLine)if(const FString Pointed=S47PointOut::PlannedLine(*this);!Pointed.IsEmpty()){S.Next+=TEXT(" ")+Pointed.ToUpper();S.Task+=TEXT(". ")+Pointed;}
 return S;
}
void FS47FreeformSession::OpenSimpleCaseBoard(int32 Line)
{
 namespace T=S47FreeformTerminal;
 TArray<S47Kit::FW> Rows,Left,Right;
 if(CasesHeld())
 {
  Rows.Add(T::Paper(TEXT("OPS / CASE BOARD\n")+CaseBoardOpensLine().ToUpper()));
  OpenTerminal(3,TEXT("OPS / CASE BOARD"),OpsShell(2,S47Kit::Col(Rows,4)));return;
 }
 TArray<int32> Order;for(int32 I=0;I<FS47FreeformCases::CaseCount;++I)if(const auto* X=Cases.Get(I);X&&X->bOpen)Order.Add(I);
 // open questions first, then those closed
 Order.StableSort([this](int32 A,int32 B){return !Cases.Get(A)->bConcluded&&Cases.Get(B)->bConcluded;});
 if(!Order.Contains(Line))Line=Order.IsEmpty()?-1:Order[0];
 if(Line<0)
 {
  Rows.Add(T::Paper(TEXT("OPS / CASE BOARD\nNO OPEN QUESTION. AN ODD TAKE REGISTERED AT DAILY WORK, OR SOMETHING FOUND OUT ON THE LAND, OPENS ONE HERE.")));
  OpenTerminal(3,TEXT("OPS / CASE BOARD"),OpsShell(2,S47Kit::Col(Rows,4)));return;
 }
 {
  TArray<T::FRow> CaseRows;
  for(const int32 I:Order)
  {
   const auto* X=Cases.Get(I);
   FString State=CaseNextLine(I);
   // TOM-1127-02 (s47.case.Endings): a closed question says what it concluded, not only that it is closed
   if(!State.StartsWith(TEXT("NEXT > "))&&X->bConcluded&&FS47WeekCase::EndingsOn())State=S47CasesWard::ConcludedLine(X->Conclusion>=0&&X->Conclusion<FS47FreeformCases::CauseCount?FString(FS47FreeformCases::Def(I).Causes[X->Conclusion]):FString());
   T::FRow R;R.Cells={FString::Printf(TEXT("%s\n%s"),FS47FreeformCases::Def(I).Title,*State)};R.bSelected=I==Line;
   R.Action=[this,I]{Feedback.Empty();OpenCaseBoard(I);};
   CaseRows.Add(R);
  }
  Left.Add(T::Table({TEXT("QUESTIONS")},{1.f},CaseRows,19));
  Left.Add(T::Small(CaseTotalLine(CasesConcluded(),DayNumber)));
 }
 const auto* C=Cases.Get(Line);const auto& D=FS47FreeformCases::Def(Line);
 {
  FString Question=Cases.QuestionText(Line);int32 Stop=INDEX_NONE;
  for(int32 I=0;I<Question.Len();++I)if(Question[I]==TEXT('?')||Question[I]==TEXT('.')){Stop=I;break;}
  if(Stop>0)Question=Question.Left(Stop+1);
  FString Page=FString(D.Title)+TEXT("\n")+Question+TEXT("\n\n");
  // TOM-1127-02 (s47.case.Endings): the closed question's conclusion first, in one line (a tested one's NEXT line says it already)
  if(C->bConcluded&&FS47WeekCase::EndingsOn()&&!CaseNextLine(Line).Contains(TEXT("CONCLUDED:")))
   Page+=S47CasesWard::ConcludedLine(C->Conclusion>=0&&C->Conclusion<FS47FreeformCases::CauseCount?FString(D.Causes[C->Conclusion]):FString())+TEXT("\n");
  Page+=CaseNextLine(Line);
  // PLAN-CHECK-5 / P3 (s47.case.PointOut): today's place, on the question's own card
  if(Line==FS47FreeformCases::LandLine&&!C->bConcluded)if(const FString Pointed=S47PointOut::PlannedLine(*this);!Pointed.IsEmpty())Page+=TEXT("\n\n")+Pointed;
  Right.Add(T::Paper(Page));
 }
 {
  FString Brought=TEXT("WHAT WAS BROUGHT IN");int32 Shown=0;
  for(const FString& Said:C->PieceSaid)if(!Said.IsEmpty()){Brought+=TEXT("\n- ")+Said;++Shown;}
  for(int32 Test=0;Test<FS47FreeformCases::TestCount;++Test)if(C->Results[Test].bDone){Brought+=FString::Printf(TEXT("\n- Day %d, %s: %s"),C->Results[Test].Day,D.Tests[Test].Name,*FS47FreeformCases::TestResultText(Line,Test,C->Results[Test].bPresent));++Shown;}
  if(Shown==0)Brought+=TEXT("\nNothing yet. A recording, a photograph, a field record or a sample that fits it counts.");
  Right.Add(T::Small(Brought));
 }
 // CASE-HONEST-20261203: the filing, as the old board's assessment buttons (OpenCaseBoard): one per answer the records leave
 if(HonestWaits(Line))
 {
  for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)if(!Cases.Excluded(Line,I))
   Left.Add(T::Button(FString(TEXT("File report: "))+D.Short[I],[this,Line,I]{Feedback.Empty();ConcludeCase(Line,I);OpenCaseBoard(Line);},false));
 }
 if(!Feedback.IsEmpty())Left.Add(T::Small(Feedback));
 Rows.Add(T::Columns({{.3f,S47Kit::Col(Left,6)},{.7f,S47Kit::Col(Right,4)}},14));
 Rows.Add(T::Small(TEXT("DR. WARD WANTS ONE QUESTION CARRIED THROUGH WITH SOMETHING FROM OUT ON THE LAND.")));
 OpenTerminal(3,TEXT("OPS / CASE BOARD"),OpsShell(2,S47Kit::Col(Rows,4)));
}

// ---------------------------------------------------------------- the originals: sent up or kept (s47.ward.OriginalsEarly)
bool FS47FreeformSession::OriginalChoiceLive() const
{
 return Predecessor&&FS47Predecessor::OriginalsEarlyOn()&&Predecessor->EarlyRouted();
}
bool FS47FreeformSession::OriginalKind(const FJob& J)
{
 return J.Stage==EJobStage::Packet&&PlainAnomaly(J)&&J.Routed==0&&!J.bPaid; // review 24 Nov: PlainAnomaly, not a clock or a duplicate print
}
FString FS47FreeformSession::OriginalAskText(const FString& Id)
{
 // STANDING-20261124 (s47.econ.EvidenceStanding): a kept original is never seen by Dr. Ward, so it does nothing for the station's standing
 return FString::Printf(TEXT("PACKET %s\nAN ORIGINAL THAT MATCHES NO KNOWN SOURCE.\n\nSent up with the weekly report, it is paid as before and Dr. Ward counts it. Kept here at the station, it is not paid, and it stays with you%s."),
  *Id,EvidenceStanding()?TEXT(", where Dr. Ward never sees it"):TEXT(""));
}
bool FS47FreeformSession::OriginalAsks(const FJob& J) const
{
 return OriginalKind(J)&&OriginalChoiceLive();
}
void FS47FreeformSession::AskOriginalRoute()
{
 if(!M||!M->UI)return;
 const FJob* J=CurrentJob()&&CurrentJob()->Stage==EJobStage::Packet?CurrentJob():Work.FindByPredicate([](const FJob& X){return X.Stage==EJobStage::Packet;});
 if(!J||!OriginalAsks(*J))return;
 const FString Id=J->Id;
 auto Route=[this](int32 Way)
 {
  RouteNext=Way;FString Words;const bool bFiled=FileAtBinder(Words);RouteNext=0;
  if(!bFiled&&!Words.IsEmpty()){Feedback=Words;Changed(Words);}
  if(M&&M->UI)M->UI->Close();
  OpenBinder();
 };
 TArray<S47Kit::FW> Rows;
 Rows.Add(S47Kit::Paper(OriginalAskText(Id)));
 Rows.Add(S47Kit::Button(TEXT("Send it up with the weekly report"),[Route]{Route(1);},true));
 Rows.Add(S47Kit::Button(TEXT("Keep it here at the station"),[Route]{Route(2);}));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("THE BINDER / AN ORIGINAL"),S47Kit::Col(Rows),760));
}

// ---------------------------------------------------------------- Dr. Ward: the ledger, ROUTING 7 at week three
bool FS47Predecessor::LedgerOn(){return S47CasesWard::On(S47CasesWard::ESwitch::Ledger);}
bool FS47Predecessor::OriginalsEarlyOn(){return S47CasesWard::On(S47CasesWard::ESwitch::OriginalsEarly);}
bool FS47Predecessor::Routing16On(){return CVarRouting16.GetValueOnAnyThread()!=0;}
bool FS47Predecessor::Part4AfterOn(){return CVarPart4After.GetValueOnAnyThread()!=0;}
bool FS47Predecessor::Rest1201On(){return CVarRest1201.GetValueOnAnyThread()!=0;}
FString FS47Predecessor::NoAmber(const FString& Said,const FString& Last)
{
 // STORY-REST-20261201 (TEKST_KRITIKK 8): "evening" is recorded with "The amber is normal", which ARRAY contradicts; his other two
 // recorded evening replies say only "do the card". Never the same one twice running (as S47DalePlaces::Variant).
 if(!Rest1201On()||Said!=TEXT("evening"))return Said;
 return Last==TEXT("evening_2")?FString(TEXT("evening_3")):FString(TEXT("evening_2"));
}
// STANDING-20261124 (s47.econ.EvidenceStanding): the evidence can carry the record well past what she needs: "strong" at twice it
const TCHAR* FS47Predecessor::PointsWord(int32 P){return P*2<PointsToStay?TEXT("thin"):P<PointsToStay?TEXT("fair"):FS47FreeformSession::EvidenceStanding()&&P>=2*PointsToStay?TEXT("strong"):TEXT("sound");}
FString FS47Predecessor::LedgerText(const FTally& C)
{
 // Decide's five conditions, in the order she asks them, each as far as it has got; the points as a word.
 const auto Met=[](bool bMet){return bMet?TEXT(" Met."):TEXT("");};
 const int32 Cap=FS47FreeformSession::ArrearsCap;
 return FString::Printf(TEXT("\n\nWHERE THE STATION STANDS\nQuestions carried to the end: %d of %d.%s\nOf those, with something from out on the land: %d of %d.%s\nOwed on the weekly sheet: $%d (must stay under $%d).%s\nCards filed: %d of %d.%s\nThe rest of the record: %s.%s"),
  C.Concluded,CasesToStay,Met(C.Concluded>=CasesToStay),C.Field,FieldToStay,Met(C.Field>=FieldToStay),C.Arrears,Cap,Met(C.Arrears<Cap),C.Filed,FiledFloor,Met(C.Filed>=FiledFloor),PointsWord(Points(C)),
  *(FS47FreeformSession::EvidenceStanding()?TEXT("\n")+MovedLine(C.WeekMarks):FString())); // STANDING-20261124: what moved it in the week
}
FString FS47Predecessor::EarlyRoutingText(int32 Check,const FString& AssessOn,bool bSplit)
{
 FString Out=FString::Printf(TEXT("ZCZC MRD 0690\nTO   SARO CALICHE / NIGHT DESK\nFM   MERIDIAN / ROUTING 7\nRE   CANDLEWOOD, SERVICES CONTRACT\n\n1. THE COUNTY ASSESSES THE STATION ON %s. THAT IS DR. WARD'S BUSINESS. THE CONTRACT DOES NOT WAIT FOR IT.\n"),*AssessOn.ToUpper());
 Out+=TEXT("2. ROUTING 7 HOLDS THE CONTRACT. IT SITS ABOVE THE DISTRICT OFFICE. DR. WARD ASSESSES THE STATION. THIS OFFICE COLLECTS FROM IT.\n");
 Out+=TEXT("3. WHAT IS COLLECTED: THE ORIGINAL OF EVERY RECORDING THE ARRAY MAKES THAT MATCHES NO KNOWN SOURCE. RECEIVER LOGS, STRIP CHARTS, TAPES, PRINTS. COPY 2 OF EACH NIGHT FILE COMES HERE.\n");
 // TENSION-20261127 slice 1b: split, April 1 to 13 is kept for after the assessment (Part4Text), and the points after it move up one.
 int32 N=4;
 if(!bSplit)Out+=FString::Printf(TEXT("%d. THE NIGHTS OF APRIL 1 TO 13 WERE COLLECTED IN FULL FROM THE NIGHT OPERATOR BEFORE YOU, ORIGINALS INCLUDED.\n"),N++);
 Out+=FString::Printf(TEXT("%d. FROM THIS DATE AN ORIGINAL SENT UP WITH YOUR WEEKLY REPORT IS PAID AS BEFORE. AN ORIGINAL KEPT AT THE STATION IS NOT PAID. SAY WHICH WHEN YOU FILE IT IN THE BINDER.\n"),N++);
 if(Check==3)Out+=FString::Printf(TEXT("%d. PAYMENT NO. 0002 WAS PRESENTED. YOU ARE ON THE SCHEDULE AS A PAID SOURCE.\n"),N);
 else if(Check==1)Out+=FString::Printf(TEXT("%d. PAYMENT NO. 0002 HAS BEEN CASHED. YOU ARE ON THE SCHEDULE AS A PAID SOURCE.\n"),N);
 else if(Check==2)Out+=FString::Printf(TEXT("%d. PAYMENT NO. 0002 HAS NOT BEEN PRESENTED. IT IS NOT REQUIRED.\n"),N);
 return Out+TEXT("\nNNNN");
}
FString FS47Predecessor::Part4Text(EOutcome O,const FString& AssessOn)
{
 // TENSION-20261127 slice 1b (STORY_ANALYSE T5, the decision of 17 November): the one thing the early telex kept back, after the verdict.
 FString Out=FString::Printf(TEXT("ZCZC MRD 0703\nTO   SARO CALICHE / NIGHT DESK\nFM   MERIDIAN / ROUTING 7\nRE   CANDLEWOOD, SERVICES CONTRACT\n\n1. THE COUNTY ASSESSMENT OF %s IS NOTED HERE. %s\n"),*AssessOn.ToUpper(),
  O==EOutcome::Stays?TEXT("COLLECTION CONTINUES UNDER THE CONTRACT ON FILE."):TEXT("COLLECTION IS COMPLETED BEFORE THE STATION CLOSES."));
 Out+=TEXT("2. FOR YOUR FILE. THE NIGHTS OF APRIL 1 TO 13 WERE COLLECTED IN FULL FROM THE NIGHT OPERATOR BEFORE YOU, ORIGINALS INCLUDED. THEY ARE NOT AVAILABLE TO THE COUNTY, TO THE DISTRICT OR TO YOU.\n");
 Out+=TEXT("3. NO REPLY IS REQUIRED.\n");
 return Out+TEXT("\nNNNN");
}
FString FS47Predecessor::OriginalsSaid(int32 Sent,int32 Kept,bool bAfter)
{
 if(bAfter)return Kept>0?FString(TEXT("The originals you kept are still at the station, where you left them.")):Sent>0?FString(TEXT("The originals you sent up are not at the station any more.")):FString();
 if(Kept>0&&Sent>0)return FString::Printf(TEXT("Some of your originals went up with the weekly reports, and %d you kept at the station. Both have been noticed, and not by me."),Kept);
 if(Kept>0)return TEXT("You kept your originals at the station. None of them went up with your reports, and somebody above my office has noticed.");
 if(Sent>0)return TEXT("Your originals went up with the weekly reports, as the contract asks. I have not seen them since.");
 return FString();
}
void FS47Predecessor::StepEarlyRouting()
{
 if(!M||!M->Freeform)return;
 auto& F=*M->Freeform;
 const double Hour=FMath::Fmod(FMath::Max(0.,F.Clock()),86400.)/3600.;
 if(!EarlyRoutingDue(OriginalsEarlyOn(),Outcome,EarlyRouted()||Seen.Contains(TEXT("routing7")),F.Day(),OpensDay,Hour,Routing16On()))return; // TOM-1127-23: day 16
 const int32 Check=F.SaroKnows?F.SaroKnows->State().Check:0;
 const bool bSplit=S47Tension::CreditsOn(); // TENSION-20261127 slice 1b: April 1 to 13 after the assessment
 if(!F.QueueTelex(EarlyRoutingDoc(),TEXT("Telex: MERIDIAN / ROUTING 7"),TEXT("MERIDIAN / ROUTING 7"),EarlyRoutingText(Check,DateText(AssessDay),bSplit)))return;
 // Once: the telex after the assessment is then not sent a second time (RoutingDue, and the credits' RoutingRead, go by "routing7").
 Seen.Add(TEXT("routing7-early"));Seen.Add(TEXT("routing7"));
 if(bSplit)Seen.Add(TEXT("routing7-split")); // owed its point 4 after the assessment (StepAfterAssess), whatever the switch says then
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: ROUTING 7's telex at the turn into week three (check %d), day %d (s47.story.Routing16 %d)"),Check,F.Day(),Routing16On()?1:0);
 M->RequestAutosave();
}

// ---------------------------------------------------------------- self test
bool FS47FreeformSession::CasesWardSelfTest(TArray<FString>& Lines)
{
 bool OK=true;auto Check=[&](bool B,const TCHAR* Name){OK&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+Name);};
 using FC=FS47FreeformCases;
 {
  const S47CasesWard::FSwitches On(1);
  // Week one: the question opens, nothing is counted, the board says when it opens.
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.DayNumber=3;
  S.RecordEvidence(TEXT("roof_steps"),TEXT("Steps on the roof over the control room."));
  S.CaseNotedDay.Reset();S.CaseNotedAt.Reset(); // (PLAY-1127-B (5): the news line was said at the evidence; asked again here as new)
  Check(S.CasesHeld()&&S.Cases.Get(2)->bOpen&&S.CasePieces(2)==1&&S.CaseStep(2).Step==ECaseStep::Closed&&S.CaseNewsLine(2,TEXT("old")).Contains(TEXT("case board opens"))&&S.ControlStepsHeld(3)&&!S.ControlStepsHeld(8),
   TEXT("CASES-WARD: s47.loop.CasesFromWeek2: in week one the question is noted and its piece kept for the board, the board says when it opens, the instrument steps wait"));
  // Week two: the week-one piece counts; each further piece ticks it on; three close it, supported, with no test.
  S.DayNumber=9;S.SettlePieces(2);
  const bool bHeldCounts=S.CasePieces(2)==1&&!S.Cases.Get(2)->bConcluded&&S.CaseStep(2).Task.Contains(TEXT("1 of 3"));
  S.RecordEvidence(TEXT("observer.day9"),TEXT("A figure at the array fence. It did not move."));
  const bool bOne=S.CasePieces(2)==2&&S.CaseStep(2).Step==ECaseStep::Gather&&S.CaseStep(2).Task.Contains(TEXT("2 of 3"))&&S.Cases.Get(2)->PieceSaid[1].Contains(TEXT("A figure at the array fence"));
  S.RecordEvidence(TEXT("observer.day9"),TEXT("again"));
  const bool bTwo=S.CasePieces(2)==2&&!S.Cases.Get(2)->bConcluded;
  S.RecordEvidence(TEXT("landing_trace.day9"),TEXT("A ring of pressed grass."));
  const auto* V=S.Cases.Get(2);
  Check(bHeldCounts,TEXT("CASES-WARD: a piece brought in week one is kept and counts when the board opens on day 8 (review 24 Nov)"));
  Check(bOne&&bTwo&&V->bConcluded&&V->bByPieces&&S.CaseSupported(2)&&S.CaseFile().ConclusionText(2).Contains(TEXT("WHAT WAS BROUGHT IN"))&&S.CasesConcluded()>=1,
   TEXT("CASES-WARD: s47.loop.SimpleCases: a piece ticks the question on once (a repeat does not), and the third closes it, supported, with no test"));
  // TOM-1127-02 (s47.case.Endings): the closed question shows CONCLUDED with what it concluded, on the board's list and page
  // (ConcludeByPieces always sets Conclusion, the hidden cause or the next still possible; an older save's -1 reads WHAT WAS BROUGHT IN)
  Check(V->bConcluded&&V->Conclusion>=0&&V->Conclusion<FC::CauseCount&&S47CasesWard::ConcludedLine(FC::Def(2).Causes[V->Conclusion])==TEXT("CONCLUDED: ")+FString(FC::Def(2).Causes[V->Conclusion]).ToUpper()+TEXT(".")
   &&S47CasesWard::ConcludedLine(FString())==TEXT("CONCLUDED: WHAT WAS BROUGHT IN.")&&S.CaseStep(2).Step!=ECaseStep::Gather,
   TEXT("CASES-WARD: a question closed on its pieces has a conclusion the board can say in one line (CONCLUDED: ...), with a fallback"));
  Check(FC::PiecesNeeded(0)==3&&FC::PiecesNeeded(FC::LandLine)==3&&FC::PiecesNeeded(FC::MysteryLine)==FC::ClueCount,TEXT("CASES-WARD: three pieces close a question; a two-place question closes on its two places"));
  // Out on the land: a field case for Ward; it survives Save and Continue.
  S.RecordEvidence(TEXT("tripcam_d9"),TEXT("The trip camera's frame shows a light low over the wash."));
  S.RecordEvidence(TEXT("road_tracks_d10"),S47TextCritic::T(TEXT("Tire tracks off the road."),TEXT("Tyre tracks off the road.")));
  S.RecordEvidence(TEXT("place_trace_d10"),TEXT("The ground at the windmill is scorched."));
  const auto* L=S.Cases.Get(FC::LandLine);
  const bool bLand=L&&L->bConcluded&&L->bByPieces&&L->LandPieces>0&&S.CaseFromField(FC::LandLine);
  FS47FreeformSession R(nullptr);R.Begin(S47J::Read(S47J::Write(S.Save())));
  Check(bLand&&R.CaseFile().Get(FC::LandLine)->bConcluded&&R.CaseFile().Get(FC::LandLine)->bByPieces&&R.CaseFromField(FC::LandLine)&&R.CaseFile().Get(2)->bConcluded&&R.CaseFile().Get(2)->PieceSaid.Num()==3,
   TEXT("CASES-WARD: a question closed with a piece from out on the land is a field case for Dr. Ward, and both closes survive Save and Continue"));
  // An older save, half way under the old rules: its kept test result is a piece brought, and the question goes on.
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);Old.Tutorial=0;Old.DayNumber=12;Old.Cases.Open(0,2,22*3600.);
  int32 Kind=-1;for(int32 Test=0;Test<FC::TestCount&&Kind<0;++Test)if(FC::Offered(0,Test))Kind=Test;
  bool bFirst=false;const bool bPlanned=Kind>=0&&Old.Cases.Plan(0,Kind,TEXT("old-plan"))&&Old.Cases.Record(0,Kind,4,true,FC::PresentFor(0,Old.Cases.Get(0)->Truth,Kind),bFirst);
  FS47FreeformSession OldBack(nullptr);OldBack.Begin(S47J::Read(S47J::Write(Old.Save())));OldBack.Tutorial=0;OldBack.DayNumber=12;
  Check(bPlanned&&OldBack.CasePieces(0)==1&&OldBack.CaseStep(0).Step==ECaseStep::Gather&&!OldBack.CaseFile().Get(0)->bConcluded,TEXT("CASES-WARD: a case half way under the old rules loads with its test as a piece brought, and goes on"));
  if(OldBack.Work.Num()>0)
  {
   OldBack.Work[0].Routed=2;FS47FreeformSession Routed(nullptr);Routed.Begin(S47J::Read(S47J::Write(OldBack.Save())));
   Check(Routed.Work.Num()>0&&Routed.Work[0].Routed==2&&!Routed.OriginalChoiceLive(),TEXT("CASES-WARD: an original kept at the station stays kept after Save and Continue; no choice without ROUTING 7's telex"));
  }
  else Check(false,TEXT("CASES-WARD: an original kept at the station stays kept after Save and Continue; no choice without ROUTING 7's telex"));
  S.Stop();R.Stop();Old.Stop();OldBack.Stop();
  // review 24 Nov: every question can reach its closing count by means that can come again. A mystery's places are each found once,
  // and it needs as many as it has; the rest need a kind that comes back on another night, each night one more piece (PieceKey),
  // the station's record and the director's of the same night one piece; THE REPEATED INTERVAL counts its registered takes.
  {
   bool bAll=true;FString Stuck;
   // The separate Hive report is exercised by CaseHonestSelfTest with its verified field finding.
   for(int32 Line=0;Line<FC::HiveFollowupLine;++Line)
   {
    const auto& D=FC::Def(Line);const int32 Need=FC::PiecesNeeded(Line);
    if(D.Mystery&&Line!=FC::LandLine)
    {
     TArray<FString> Places;for(const auto& Clue:D.Mystery->Clues)if(FC::LineForFinding(Clue.Finding)==Line)Places.AddUnique(Clue.Finding);
     if(Need>Places.Num()){bAll=false;Stuck+=FString::Printf(TEXT(" %d"),Line+1);}
     continue;
    }
    FS47FreeformSession K(nullptr);K.Begin(nullptr);K.Tutorial=0;K.DayNumber=9;
    const TCHAR* Again=Line==1?TEXT("time_disagreement"):Line==2?TEXT("observer"):Line==FC::LandLine?TEXT("mains-ride"):nullptr;
    if(Line==0)
    {
     K.Cases.Open(0,9,22*3600.);
     for(int32 N=0;N<Need;++N){K.DayNumber=9+N;K.BringPiece(0,FString::Printf(TEXT("take-J%d"),N+1),TEXT("A recording."),false);}
    }
    else if(!Again||FC::LineForFinding(Again)!=Line){bAll=false;Stuck+=FString::Printf(TEXT(" %d(no kind)"),Line+1);K.Stop();continue;}
    else for(int32 N=0;N<Need;++N)
    {
     K.DayNumber=9+N;
     K.RecordEvidence(K.RepeatKey(Again),TEXT("The same again."));
     if(N==0){K.RecordEvidence(FString(Again)+TEXT(".day9"),TEXT("The director's record of the same night."));bAll&=K.CasePieces(Line)==1;}
    }
    const auto* X=K.Cases.Get(Line);
    if(!X||!X->bConcluded||!X->bByPieces){bAll=false;Stuck+=FString::Printf(TEXT(" %d(%d of %d)"),Line+1,K.CasePieces(Line),Need);}
    K.Stop();
   }
   Check(bAll&&FS47FreeformSession::PieceKey(TEXT("duplicate_print"),4)==TEXT("duplicate_print.day4")&&FS47FreeformSession::PieceKey(TEXT("observer.day9"),3)==TEXT("observer.day9"),
    *(TEXT("CASES-WARD: every question can reach its closing count by means that come again (the same kind on another night is a further piece)")+(Stuck.IsEmpty()?FString():TEXT(", stuck:")+Stuck)));
  }
  // review 24 Nov: an older save (before the pieces) with a question half way: its kept traces count, and a further one closes it.
  {
   FS47FreeformSession Was(nullptr);Was.Begin(nullptr);Was.Tutorial=0;Was.DayNumber=9;
   Was.RecordEvidence(TEXT("observer"),TEXT("A figure at the fence."));Was.DayNumber=10;Was.RecordEvidence(TEXT("roof_steps.day10"),TEXT("Steps on the roof."));
   Was.Cases.AddLead(2,TEXT("observer"),9,0);
   // as an older save has it: no pieces, no "pieceRules"
   auto Saved=S47J::Read(S47J::Write(Was.Save()));
   bool bShaped=false;
   if(auto CasesObj=S47J::Obj(Saved,TEXT("cases")))
   {
    CasesObj->RemoveField(TEXT("pieceRules"));
    const auto List=S47J::Arr(CasesObj,TEXT("cases"));
    if(List.IsValidIndex(2)&&List[2]&&List[2]->Type==EJson::Object){List[2]->AsObject()->RemoveField(TEXT("pieces"));List[2]->AsObject()->RemoveField(TEXT("pieceSaid"));bShaped=List[2]->AsObject()->GetBoolField(TEXT("open"));}
   }
   FS47FreeformSession Back(nullptr);Back.Begin(Saved);Back.Tutorial=0;Back.DayNumber=11;
   const bool bCounted=bShaped&&Back.CaseFile().FromBeforePieces()&&Back.CasePieces(2)==2&&Back.CaseStep(2).Task.Contains(TEXT("2 of 3"))&&Back.CaseFile().Get(2)->PieceSaid.Num()==2&&!Back.CaseFile().Get(2)->PieceSaid[0].IsEmpty();
   Back.RecordEvidence(TEXT("landing_trace.day11"),TEXT("A ring of pressed grass."));
   FS47FreeformSession Again(nullptr);Again.Begin(S47J::Read(S47J::Write(Back.Save())));
   Check(bCounted&&Back.CaseFile().Get(2)->bConcluded&&!Again.CaseFile().FromBeforePieces()&&Again.CasePieces(2)==3,
    TEXT("CASES-WARD: an older save counts the traces it kept as pieces (once), and a further one closes the question (review 24 Nov)"));
   Was.Stop();Back.Stop();Again.Stop();
  }
  // review 24 Nov: an older save's plan with one explanation left: the simple board gathers it, it does not ask for a conclusion
  {
   FS47FreeformSession Was(nullptr);Was.Begin(nullptr);Was.Tutorial=0;Was.DayNumber=12;Was.Cases.Open(1,10,22*3600.);
   const int32 Truth=Was.CaseFile().Get(1)->Truth;
   auto Saved=S47J::Read(S47J::Write(Was.Save()));bool bShaped=false;
   if(auto CasesObj=S47J::Obj(Saved,TEXT("cases")))
   {
    const auto List=S47J::Arr(CasesObj,TEXT("cases"));
    if(List.IsValidIndex(1)&&List[1]&&List[1]->Type==EJson::Object)
    {
     const auto O=List[1]->AsObject();const int32 Planned=(Truth+1)%FC::TestCount;
     S47J::Set(O,TEXT("planned"),Planned);S47J::Set(O,TEXT("plannedJob"),TEXT("old-plan"));
     const auto Res=S47J::Arr(O,TEXT("results"));
     if(Res.IsValidIndex(Truth)&&Res[Truth]&&Res[Truth]->Type==EJson::Object){const auto X=Res[Truth]->AsObject();S47J::Set(X,TEXT("done"),true);S47J::Set(X,TEXT("present"),FC::PresentFor(1,Truth,Truth));S47J::Set(X,TEXT("day"),11);bShaped=true;}
    }
   }
   FS47FreeformSession Back(nullptr);Back.Begin(Saved);Back.Tutorial=0;Back.DayNumber=12;
   const auto* B=Back.CaseFile().Get(1);
   const bool bState=bShaped&&B&&B->bOpen&&Back.CaseFile().Remaining(1)<=1; // a plan whose job is gone is dropped on load (probe 24 Nov)
   const ECaseStep Simple=Back.CaseStep(1).Step;
   ECaseStep OldStep=ECaseStep::Closed;{const S47CasesWard::FSwitches Off(0);OldStep=Back.CaseStep(1).Step;}
   Check(bState&&Simple==ECaseStep::Gather&&Back.CaseStep(1).Task.Contains(TEXT("1 of 3"))&&OldStep==ECaseStep::Conclude,
    TEXT("CASES-WARD: an older save's case with a plan and one explanation left gathers on the simple board, and asks for the conclusion only with the switches at 0"));
   Was.Stop();Back.Stop();
  }
  // review 24 Nov: only an original that matches no known source asks to be sent up or kept, never an instrument fault
  {
   FJob P;P.Stage=EJobStage::Packet;P.bAnomaly=true;P.CaseTest=-1;
   const bool bOdd=FS47FreeformSession::OriginalKind(P);
   P.Phenomenon=TEXT("time_disagreement");const bool bClock=FS47FreeformSession::OriginalKind(P);
   P.Phenomenon=TEXT("duplicate_print");const bool bPrint=FS47FreeformSession::OriginalKind(P);
   P.Phenomenon=TEXT("wrong_source");const bool bOff=FS47FreeformSession::OriginalKind(P);
   P.Phenomenon.Empty();P.CaseTest=0;const bool bTest=FS47FreeformSession::OriginalKind(P);
   Check(bOdd&&!bClock&&!bPrint&&!bOff&&!bTest,TEXT("CASES-WARD: an explained clock, duplicate print or off-source packet does not ask send up or keep; an odd take does"));
  }
  // review 24 Nov: with s47.loop.DeckDecides the cards' words never send the player to RETAIN TAKE, the ledger's or the fallback
  {
   bool bWords=true;
   {
    const FSwitchScope Deck(TEXT("s47.loop.DeckDecides"),1),Ledger(TEXT("s47.loop.Ledger"),0);
    bWords&=!FS47FreeformJobs::ControlText(FS47FreeformJobs::EControl::PulsarTiming).Contains(TEXT("RETAIN TAKE"))&&!FS47FreeformJobs::ControlText(FS47FreeformJobs::EControl::InternalReference).Contains(TEXT("RETAIN TAKE"));
   }
   {
    const FSwitchScope Deck(TEXT("s47.loop.DeckDecides"),0),Ledger(TEXT("s47.loop.Ledger"),0);
    bWords&=FS47FreeformJobs::ControlText(FS47FreeformJobs::EControl::PulsarTiming).Contains(TEXT("RETAIN TAKE"));
   }
   Check(bWords,TEXT("CASES-WARD: the cards' fallback words follow s47.loop.DeckDecides (no RETAIN TAKE with it on, as before with it off)"));
  }
 }
 {
  const S47CasesWard::FSwitches Off(0);
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.DayNumber=3;S.Cases.Open(0,3,22*3600.);
  S.RecordEvidence(TEXT("extra_pulse.day3"),TEXT("An extra pulse group."));
  Check(!S.CasesHeld()&&!S.ControlStepsHeld(3)&&S.CaseStep(0).Step==ECaseStep::ChooseTest&&S.CasePieces(0)==0&&S.CaseNewsLine(0,TEXT("old"))==TEXT("old"),TEXT("CASES-WARD: with both switches at 0 the case asks for a test as before, and nothing is counted as a piece"));
  S.Stop();
 }
 return OK;
}
bool FS47Predecessor::CasesWardSelfTest(TArray<FString>& Lines)
{
 bool OK=true;auto Check=[&](bool B,const TCHAR* Name){OK&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+Name);};
 FTally T;T.Filed=6;T.Arrears=12;
 const FString Ledger=LedgerText(T);
 Check(Ledger.Contains(TEXT("Questions carried to the end: 0 of 1."))&&Ledger.Contains(TEXT("Of those, with something from out on the land: 0 of 1."))&&Ledger.Contains(TEXT("Owed on the weekly sheet: $12 (must stay under $80). Met."))
  &&Ledger.Contains(TEXT("Cards filed: 6 of 10."))&&Ledger.Contains(TEXT("The rest of the record: thin.")),TEXT("CASES-WARD: s47.ward.Ledger: the Monday note's five conditions as plain lines, the points as a word"));
 Check(FCString::Strcmp(PointsWord(0),TEXT("thin"))==0&&FCString::Strcmp(PointsWord(PointsToStay-1),TEXT("fair"))==0&&FCString::Strcmp(PointsWord(PointsToStay),TEXT("sound"))==0,TEXT("CASES-WARD: thin below half of what she needs, fair below it, sound at it"));
 FTally Kept;Kept.Kept=2;
 Check(Decide(Kept)==EOutcome::ClosedOriginals&&Decide(FTally())==EOutcome::ClosedNothing,TEXT("CASES-WARD: originals kept at the station are the station's originals for the closing; none is as before"));
 Check(EarlyRoutingDue(true,EOutcome::None,false,15,1,8)&&!EarlyRoutingDue(true,EOutcome::None,false,14,1,9)&&!EarlyRoutingDue(false,EOutcome::None,false,15,1,9)&&!EarlyRoutingDue(true,EOutcome::Stays,false,31,1,9)&&!EarlyRoutingDue(true,EOutcome::None,true,16,1,9)&&!EarlyRoutingDue(true,EOutcome::None,false,15,1,7.5),
  TEXT("CASES-WARD: s47.ward.OriginalsEarly: ROUTING 7's telex from day 15 at 08:00, once, never after the verdict"));
 Check(EarlyRoutingDue(true,EOutcome::None,false,16,1,8,true)&&!EarlyRoutingDue(true,EOutcome::None,false,15,1,9,true)&&!EarlyRoutingDue(true,EOutcome::None,false,16,1,7.5,true)&&!EarlyRoutingDue(true,EOutcome::None,true,17,1,9,true)
  &&!EarlyRoutingDue(true,EOutcome::Stays,false,31,1,9,true)&&EarlyRoutingDue(true,EOutcome::None,false,15,1,8,false)&&EarlyRoutingLead(true)==15&&EarlyRoutingLead(false)==14,
  TEXT("TOM-1127-23: s47.story.Routing16 1 (the default): ROUTING 7's early telex from day 16 at 08:00, not day 15; 0 = day 15 as before"));
 {
  // TOM-1127-23 (s47.story.Part4After): split, letter read day 30, credits seen day 31: point 4 not before the roll, not on its day,
  // the morning after (day 32, 08:00), once; the credits do not wait for it. Off: they wait, as before. Not split: never owed.
  bool bFlow=!Part4AfterCreditsDue(true,false,true,false,0,31,9)&&!Part4AfterCreditsDue(true,false,true,true,31,31,12)&&Part4AfterCreditsDue(true,false,true,true,31,32,8)
   &&!Part4AfterCreditsDue(true,false,true,true,31,32,7.5)&&!Part4AfterCreditsDue(true,true,true,true,31,32,9)&&!Part4AfterCreditsDue(false,false,true,true,31,32,9)&&!Part4AfterCreditsDue(true,false,false,true,31,32,9);
  bFlow&=!CreditsWaitForPart4(true,true)&&CreditsWaitForPart4(true,false)&&!CreditsWaitForPart4(false,false)&&!CreditsWaitForPart4(false,true);
  Check(bFlow,TEXT("TOM-1127-23: s47.story.Part4After 1: the credits roll without waiting for ROUTING 7's point 4, which comes the morning after the roll, once; 0 = as before"));
 }
 {
  // TENSION-20261127 slice 1b: split, the early telex keeps April 1 to 13 back and numbers on; point 4 comes after the verdict.
  const FString Split=EarlyRoutingText(3,TEXT("Friday, May 30"),true),Whole=EarlyRoutingText(3,TEXT("Friday, May 30"),false);
  const FString P4=Part4Text(EOutcome::Stays,TEXT("Friday, May 30")),P4c=Part4Text(EOutcome::ClosedNothing,TEXT("Friday, May 30"));
  Check(!Split.Contains(TEXT("APRIL 1 TO 13"))&&Split.Contains(TEXT("4. FROM THIS DATE"))&&Split.Contains(TEXT("5. PAYMENT NO. 0002 WAS PRESENTED"))
   &&Whole.Contains(TEXT("4. THE NIGHTS OF APRIL 1 TO 13"))&&Whole.Contains(TEXT("5. FROM THIS DATE"))&&Whole.Contains(TEXT("6. PAYMENT"))
   &&P4.Contains(TEXT("APRIL 1 TO 13"))&&P4.Contains(TEXT("FRIDAY, MAY 30"))&&P4.Contains(TEXT("CONTINUES"))&&P4c.Contains(TEXT("BEFORE THE STATION CLOSES"))&&S47Script::LintText(P4+P4c+Split).IsEmpty(),
   TEXT("TENSION 1b: split, the early ROUTING 7 telex keeps April 1 to 13 back for its own telex after the verdict; whole, as before"));
 }
 const FString Telex=EarlyRoutingText(0,TEXT("Friday, May 30"));
 Check(Telex.Contains(TEXT("FM   MERIDIAN / ROUTING 7"))&&Telex.Contains(TEXT("MATCHES NO KNOWN SOURCE"))&&Telex.Contains(TEXT("KEPT AT THE STATION IS NOT PAID"))&&!Telex.Contains(TEXT("STAYS OPEN"))&&!Telex.Contains(TEXT("CLOSES")),
  TEXT("CASES-WARD: the early telex says who collects what, and that a kept original is not paid, without the verdict"));
 Check(OriginalsSaid(3,0,false).Contains(TEXT("went up"))&&OriginalsSaid(0,2,false).Contains(TEXT("kept"))&&OriginalsSaid(1,1,false).Contains(TEXT("1 you kept"))&&OriginalsSaid(0,0,false).IsEmpty()&&OriginalsSaid(0,1,true).Contains(TEXT("still at the station"))&&OriginalsSaid(0,0,true).IsEmpty(),
  TEXT("CASES-WARD: the letter and the page after the credits say whether the originals went up or were kept"));
 // review 24 Nov: a save that had the early telex, played on with s47.ward.OriginalsEarly at 0, is still owed the one after the
 // assessment, once; with the switch at 1 the early one stands for it, and an older save without the early one is as before
 {
  auto J=S47J::New();S47J::Set(J,TEXT("opens"),1);S47J::Set(J,TEXT("assess"),30);
  S47J::Set(J,TEXT("seen"),TArray<FString>{TEXT("routing7-early"),TEXT("routing7")});
  FS47Predecessor Early(nullptr);Early.Begin(S47J::Read(S47J::Write(J)),false,31);
  bool bOn=false,bOff=false,bLate=false,bPlain=false;
  {const S47CasesWard::FSwitches On(1);bOn=Early.RoutingSent();}
  {
   const S47CasesWard::FSwitches Off(0);bOff=!Early.RoutingSent();
   Early.Seen.Add(TEXT("routing7-late"));bLate=Early.RoutingSent();
   S47J::Set(J,TEXT("seen"),TArray<FString>{TEXT("routing7")});FS47Predecessor Plain(nullptr);Plain.Begin(S47J::Read(S47J::Write(J)),false,31);bPlain=Plain.RoutingSent();
  }
  Check(bOn&&bOff&&bLate&&bPlain,TEXT("CASES-WARD: with s47.ward.OriginalsEarly at 0 a save that had the early ROUTING 7 telex still gets the one after the assessment, once"));
 }
 {
  // STORY-REST-20261201 (T3): what was found of Reyes counts, a point each, and only with the switch on
  namespace X=S47PredecessorText;
  FTally Base;Base.Filed=12;Base.Clean=10;Base.Concluded=1;
  FTally Wagon=Base;Wagon.bWagon=true;FTally Both=Wagon;Both.bBook=true;
  bool bOn=false,bOff=false;
  {const FS47FreeformSession::FSwitchScope On(TEXT("s47.story.Rest1201"),1);bOn=Points(Wagon)==Points(Base)+1&&Points(Both)==Points(Base)+2&&ReyesPoints(Both)==2&&ReyesPoints(Base)==0;}
  {const FS47FreeformSession::FSwitchScope Off(TEXT("s47.story.Rest1201"),0);bOff=Points(Both)==Points(Base)&&ReyesPoints(Both)==0;}
  Check(bOn&&bOff,TEXT("STORY-REST: s47.story.Rest1201 1: wagon 23 found and Reyes's notebook with the deputy are a point each toward the month; 0 none, as before"));
  // her words: plain, no dash, nothing the lint refuses; in a closing letter before her name
  const FString Wg=X::ReyesCounted(true,false,false),Bk=X::ReyesCounted(false,true,false),Wb=X::ReyesCounted(true,true,false),Cl=X::ReyesCounted(true,true,true);
  const FString Letter=X::BeforeSign(TEXT("SARO\n\nThe station closes.\n\nWard"),Cl);
  bool bWords=X::ReyesCounted(false,false,false).IsEmpty()&&X::ReyesCounted(false,false,true).IsEmpty()&&Wg.Contains(TEXT("Wagon 23 counts"))&&Bk.Contains(TEXT("notebook"))&&Wb.Contains(TEXT("both count"))&&Cl.Contains(TEXT("not enough by itself"))
   &&Letter.EndsWith(TEXT("by itself.\n\nWard"))&&X::BeforeSign(TEXT("A\n\nWard"),FString())==TEXT("A\n\nWard");
  for(const FString& Txt:{Wg,Bk,Wb,Cl})bWords&=Txt.StartsWith(TEXT(" "))&&!Txt.Contains(TEXT("\u2014"))&&!Txt.Contains(TEXT("47"))&&S47Script::LintText(Txt).IsEmpty();
  Check(bWords,TEXT("STORY-REST: Dr. Ward says what was found of Reyes counts (Monday note), and in a closing letter that it counted, before her name"));
  // T4: three MERIDIAN topics on her line, each behind a trace; nothing without a game or with the switch at 0
  const X::FPerson* WardLine=X::Person(TEXT("ward"));
  int32 Topics=0;bool bTopicWords=WardLine!=nullptr;
  if(WardLine)for(const X::FTopic& Q:WardLine->Topics)if(Q.Needs&&FString(Q.Needs).StartsWith(TEXT("meridian:")))
  {
   ++Topics;bTopicWords&=Q.Note&&Q.Says.Num()>=3&&S47Script::LintText(Q.Note).IsEmpty()&&!FString(Q.Note).Contains(TEXT("\u2014"));
   for(const X::FSay& L:Q.Says)bTopicWords&=S47Script::LintText(L.Line).IsEmpty()&&!FString(L.Line).Contains(TEXT("\u2014"))&&!FString(L.Line).Contains(TEXT("47"));
  }
  FS47Predecessor NoGame(nullptr);
  bool bGated=!NoGame.Meets(TEXT("meridian:contract"))&&!NoGame.Meets(TEXT("meridian:ahead"))&&!NoGame.Meets(TEXT("meridian:all"));
  Check(Topics==3&&bTopicWords&&bGated,TEXT("STORY-REST: Dr. Ward has three MERIDIAN topics (the contract, the telex ahead, all eight), each behind its trace, in plain words"));
  // TEKST_KRITIKK 8: Dale's plain evening reply is a recorded one without the amber line, never twice running
  bool bAmber=false,bAmberOff=false;
  {
   const FS47FreeformSession::FSwitchScope On(TEXT("s47.story.Rest1201"),1);
   bAmber=NoAmber(TEXT("evening"),FString())==TEXT("evening_2")&&NoAmber(TEXT("evening"),TEXT("evening_2"))==TEXT("evening_3")&&NoAmber(TEXT("array"),FString())==TEXT("array")
    &&!X::WalkieLine(TEXT("evening_2")).IsEmpty()&&!X::WalkieLine(TEXT("evening_3")).IsEmpty()&&!X::WalkieLine(TEXT("evening_2")).Contains(TEXT("amber"))&&!X::WalkieLine(TEXT("evening_3")).Contains(TEXT("amber"));
  }
  {const FS47FreeformSession::FSwitchScope Off(TEXT("s47.story.Rest1201"),0);bAmberOff=NoAmber(TEXT("evening"),FString())==TEXT("evening");}
  Check(bAmber&&bAmberOff,TEXT("STORY-REST: s47.story.Rest1201 1: Dale's plain evening reply on the walkie is never \"The amber is normal\" (ARRAY says otherwise); 0 as before"));
 }
 return OK;
}
FString S47CasesWard::ConcludedLine(const FString& Cause){return TEXT("CONCLUDED: ")+(Cause.IsEmpty()?FString(TEXT("WHAT WAS BROUGHT IN")):Cause.ToUpper())+TEXT(".");}
bool S47CasesWard::SelfTest(TArray<FString>& Lines)
{
 bool bOk=FS47FreeformSession::CasesWardSelfTest(Lines);
 bOk&=FS47Predecessor::CasesWardSelfTest(Lines);
 bOk&=FS47FreeformSession::CaseHonestSelfTest(Lines); // CASE-HONEST-20261203
 return bOk;
}

// ---------------------------------------------------------------- CASE-HONEST-20261203: the case does not lie (s47.case.Honest)
bool S47CaseHonest::On(){return CVarCaseHonest.GetValueOnAnyThread()!=0&&!S47CasesWard::OldRulesRun();}
bool S47CaseHonest::FromHive(int32 Line,const FString& Id,const FString& Site,bool bSiteHive,uint32 MarkShown,bool bHookShown)
{
 if(Line!=FS47FreeformCases::LandLine||Id.IsEmpty())return false;
 // the marks' own records are keyed by their place (FS47FarmSite::FindingId, ArrivalKey; a repeat as RepeatKey's Base.dayN): that place
 // and nothing that only begins like it
 const auto AtMarks=[&Id](const FString& Where)
 {
  const FString Base=TEXT("lights_trace_")+Where;
  return !Where.IsEmpty()&&(Id==Base||Id.StartsWith(Base+TEXT("_"),ESearchCase::CaseSensitive)||Id.StartsWith(Base+TEXT("."),ESearchCase::CaseSensitive));
 };
 if(AtMarks(TEXT("crosstalk")))return true;
 using S47HiveMark::EChannel;
 const bool bNight=(MarkShown&((1u<<uint32(EChannel::Ground))|(1u<<uint32(EChannel::Lights))))!=0||bHookShown;
 return (bSiteHive||bNight)&&AtMarks(Site);
}
bool S47CaseHonest::Good(int32 Grade){return Grade>=S47PhotoLoop::GradeClear;}
const TCHAR* S47CaseHonest::FiledTelex(){return TEXT("FILED, NOT CHECKED.");}
FString S47CaseHonest::WardLine(int32 Filed,int32 Agree)
{
 if(Filed<=0)return FString();
 const int32 Agreed=FMath::Clamp(Agree,0,Filed);
 if(Filed==1)return Agreed>0?FString(TEXT("\n\nThe field report you filed agrees with the station's log.")):FString(TEXT("\n\nThe field report you filed does not agree with the station's log."));
 return FString::Printf(TEXT("\n\n%d of your %d field reports agree with the station's log."),Agreed,Filed);
}
bool FS47FreeformSession::PieceFromHive(int32 Line,const FString& Id) const
{
 // (the Hive's book is the game's: a session without the game, as the self tests make, has no Hive act to read)
 if(!M||!S47CaseHonest::On()||Line!=FS47FreeformCases::LandLine)return false;
 // the marks standing now, and their own night's Hive mark and hook act (so the morning look at them still knows its night)
 if(!FarmSite||!FarmSite->Armed()||FarmSite->FieldVisit()||FarmSite->Raked())return S47CaseHonest::FromHive(Line,Id,FString(),false,0,false);
 const int32 HonNight=FarmSite->SiteNight();
 const FName HonHook=S47HiveAuthor::HookActName(HonNight);
 return S47CaseHonest::FromHive(Line,Id,FarmSite->PlaceId(),FarmSite->HiveMarked(),S47HiveMark::ShownTonight(HonNight),!HonHook.IsNone()&&S47HiveAuthor::ShownTonight(HonHook,HonNight));
}
bool FS47FreeformSession::HonestWaits(int32 Line) const
{
 const auto* C=Cases.Get(Line);
 // (until enough is in, it gathers as any question; the filing then has as much behind it as a close on pieces, Supported)
 return C&&C->bHive&&C->bOpen&&!C->bConcluded&&!CasesHeld()&&Cases.PieceCount(Line)>=FS47FreeformCases::PiecesNeeded(Line)
  &&(Line==FS47FreeformCases::HiveFollowupLine||(S47CaseHonest::On()&&SimpleCasesOn()));
}
FString FS47FreeformSession::HonestWardLine(int32 Today)
{
 if(!S47CaseHonest::On())return FString();
 int32 HonFiled=0,HonAgree=0;
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
 {
  const auto* C=Cases.Get(Line);
  if(!C||!C->bHive||!C->bConcluded||C->bWardSaid||C->ConcludeDay>=Today)continue;
  // the station's log is what the Hive did there (the cause held at not accounted for, MarkHive), not the seed's draw
  const bool bAgrees=C->Conclusion==C->Truth;const int32 HonWeek=FS47FieldPay::WeekOf(FMath::Max(1,Today-1)); // the week her note looks back on (its ledger's WeekMarks)
  ++HonFiled;HonAgree+=bAgrees?1:0;Cases.MarkWardSaid(Line);
  // inside the week's cap, as every mark is (AddStanding): an agreeing report never takes a week past StandingWeekCap
  const int32 HonCounted=bAgrees&&EvidenceStanding()?AddStanding(HonWeek,S47CaseHonest::AgreeMarks):0;
  UE_LOG(LogTemp,Display,TEXT("S47: Dr. Ward answers the field report on case %d filed day %d: %s, %d marks counted in week %d"),Line+1,C->ConcludeDay,bAgrees?TEXT("agrees"):TEXT("does not agree"),HonCounted,HonWeek);
 }
 return S47CaseHonest::WardLine(HonFiled,HonAgree);
}
bool FS47FreeformSession::CaseHonestSelfTest(TArray<FString>& Lines)
{
 bool OK=true;auto Check=[&](bool B,const FString& Name){OK&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+TEXT("CASE-HONEST: ")+Name);};
 using FC=FS47FreeformCases;
 const int32 Land=FC::LandLine;
 const S47CasesWard::FSwitches Simple(1);
 const FSwitchScope Standing(TEXT("s47.econ.EvidenceStanding"),1);
 // a seed whose own draw for the land is animals and weather: what the old rules filed while the player stood at the marks
 int32 WindSeed=0;for(;WindSeed<256;++WindSeed){FC P;P.Reset(WindSeed);if(P.Get(Land)->Truth==0)break;}
 const FString Marks=FS47FarmSite::ArrivalKey(TEXT("mesa"),10);
 const auto Fresh=[WindSeed](FS47FreeformSession& S){S.Begin(nullptr);S.Tutorial=0;S.DayNumber=10;S.Cases.Reset(WindSeed);S.Cases.Open(FC::LandLine,10,22*3600.);};
 const auto Night=[&Marks](FS47FreeformSession& S,bool bHive,int32 Grade)
 {
  S.BringPieceFrom(FC::LandLine,Marks,TEXT("A field record: nine dark patches in the dirt."),true,Grade,bHive);
  S.BringPieceFrom(FC::LandLine,TEXT("road_tracks_d10"),TEXT("A field record: tracks off the county road."),true,-1,false);
  S.BringPieceFrom(FC::LandLine,TEXT("place_trace_d10"),TEXT("A field record: the ground at the windmill is scorched."),true,-1,false);
 };
 // 1. which pieces are the Hive's (the session asks this of the game's own book and its marks, PieceFromHive)
 {
  using S47HiveMark::EChannel;
  const uint32 Ground=1u<<uint32(EChannel::Ground),Lit=1u<<uint32(EChannel::Lights),Ops=1u<<uint32(EChannel::OpsLine);
  const FString Lure=FS47FarmSite::ArrivalKey(TEXT("crosstalk"),10),Other=FS47FarmSite::ArrivalKey(TEXT("mesa2"),10);
  const auto Hv=[](const FString& Id,const TCHAR* Site,bool bSiteHive,uint32 Mask,bool bHook){return S47CaseHonest::FromHive(FC::LandLine,Id,Site,bSiteHive,Mask,bHook);};
  const FString Again=FS47FreeformSession::PieceKey(TEXT("lights_trace_mesa"),11),OtherAgain=FS47FreeformSession::PieceKey(TEXT("lights_trace_mesa2"),11);
  Check(FC::LineForFinding(Marks)==Land&&FC::LineForFinding(Lure)==Land&&FC::LineForFinding(Again)==Land
   &&Hv(Marks,TEXT("mesa"),true,0,false)&&!Hv(Marks,TEXT(""),true,0,false)&&!Hv(Marks,TEXT("mesa"),false,0,false)&&!Hv(Other,TEXT("mesa"),true,Ground,true)
   &&Hv(Again,TEXT("mesa"),true,0,false)&&!Hv(OtherAgain,TEXT("mesa"),true,0,false)
   &&Hv(Lure,TEXT(""),false,0,false)&&Hv(Marks,TEXT("mesa"),false,Ground,false)&&Hv(Marks,TEXT("mesa"),false,Lit,false)&&Hv(Marks,TEXT("mesa"),false,0,true)&&!Hv(Marks,TEXT("mesa"),false,Ops,false)
   &&!Hv(TEXT("tripcam_d10"),TEXT("mesa"),true,Ground|Lit,true)&&!Hv(TEXT("road_tracks_d10"),TEXT("mesa"),true,Ground,true)&&!S47CaseHonest::FromHive(2,Marks,TEXT("mesa"),true,Ground,true),
   TEXT("only a record of the marks themselves is the Hive's (its key, a suffix or RepeatKey's .dayN): where the carrier pointed, or at the standing marks when they are the Hive's or their night showed its mark on the ground or in the lights or its hook act came; another place's marks (mesa2), an OPS line alone, the trip camera or tracks that same night, or another question's piece are not"));
 }
 bool bOldClosed=false;FString OldCases;int32 OldConclusion=-1;
 // 4 (first, as the reference). s47.case.Honest 0: the old rules, a piece from the Hive's act or not, a CLOSE frame or not
 {
  const FSwitchScope Off(TEXT("s47.case.Honest"),0);
  FS47FreeformSession A(nullptr),B(nullptr);Fresh(A);Fresh(B);
  Night(A,true,S47PhotoLoop::GradeClose);Night(B,false,-1);
  const auto* L=A.Cases.Get(Land);
  bOldClosed=L->bConcluded&&L->bByPieces&&!L->bHive&&L->GoodPieces==0&&A.Feedback.Contains(TEXT("enough to close"));OldConclusion=L->Conclusion;
  OldCases=S47J::Write(A.Cases.Save());
  const int32 Cash0=A.Budget();A.DayNumber=11;A.StepCaseReplies();
  const auto* Y=FC::Def(Land).Mystery;
  const bool bOldReply=Y&&A.FindingText(FString::Printf(TEXT("case%d-reply"),Land+1)).StartsWith(Y->Replies[0][0].Text)&&A.HonestWardLine(15).IsEmpty()&&A.Budget()==Cash0;
  Check(bOldClosed&&OldConclusion==0&&OldCases==S47J::Write(B.Cases.Save())&&bOldReply,
   TEXT("s47.case.Honest 0: exactly as before: the land closes itself on three pieces with the seed's own answer (animals and weather) whether a piece was the Hive's or a frame CLOSE, the case file saves the same, the morning reply is the county's, Dr. Ward says nothing"));
  A.Stop();B.Stop();
 }
 const FSwitchScope On(TEXT("s47.case.Honest"),1);
 // 2. no close on the night, no toast, the cause held, the player files from the case's own answers, the telex says only that it is filed
 {
  FS47FreeformSession S(nullptr);Fresh(S);S.Feedback.Empty();
  Night(S,true,-1);S.SettlePieces(Land);
  const auto* L=S.Cases.Get(Land);
  const FCaseStep Step=S.CaseStep(Land);
  const bool bHeld=L->bHive&&!L->bConcluded&&S.CasePieces(Land)>=FC::PiecesNeeded(Land)&&L->Truth==FC::LandUnaccounted&&S.HonestWaits(Land)&&S.Feedback.IsEmpty()
   &&Step.Step==ECaseStep::File&&Step.Task.Contains(TEXT("file your report"))&&!Step.Next.Contains(TEXT("BRING IN"));
  // (Begin sets the day from the save's clock; this test moved DayNumber alone, as the other loaded sessions here are set back)
  FS47FreeformSession R(nullptr);R.Begin(S47J::Read(S47J::Write(S.Save())));R.Tutorial=0;R.DayNumber=10;
  const auto* RL=R.Cases.Get(Land);
  Check(bHeld&&RL&&RL->bHive&&!RL->bConcluded&&RL->Truth==FC::LandUnaccounted&&R.HonestWaits(Land),
   TEXT("a piece from the Hive's act: the land does not close itself on three pieces, says nothing then, its cause is held at not accounted for (not the seed's animals and weather), and it waits for the player's report, after Save and Continue too"));
  // a save made with the switch at 1, loaded with it at 0: the old rules (the seed's own answer, closed on its pieces)
  {
   const FSwitchScope Off(TEXT("s47.case.Honest"),0);
   FS47FreeformSession Z(nullptr);Z.Begin(S47J::Read(S47J::Write(S.Save())));Z.Cases.Reset(WindSeed);Z.Cases.Load(S.Cases.Save(),WindSeed);Z.DayNumber=10;
   const bool bOldTruth=Z.Cases.Get(Land)->bHive&&Z.Cases.Get(Land)->Truth==0&&!Z.HonestWaits(Land);
   Z.SettlePieces(Land);
   Check(bOldTruth&&Z.Cases.Get(Land)->bConcluded&&Z.Cases.Get(Land)->Conclusion==0&&Z.Feedback.Contains(TEXT("enough to close")),
    TEXT("a save made with s47.case.Honest 1, played on with it at 0: the old rules (the seed's own answer, closed on its pieces), the kept mark ignored"));
   Z.Stop();
  }
  // the player's own choice, even animals and weather, is filed as chosen; next morning: FILED, NOT CHECKED., and nothing done on it
  S.DayNumber=11;const bool bFiled=S.ConcludeCase(Land,0)&&S.Cases.Get(Land)->Conclusion==0&&!S.HonestWaits(Land)&&S.CaseSupported(Land);
  const int32 Cash0=S.Budget();S.DayNumber=12;S.StepCaseReplies();
  const FString Reply=S.FindingText(FString::Printf(TEXT("case%d-reply"),Land+1));
  Check(bFiled&&Reply==TEXT("FILED, NOT CHECKED.")&&S.Budget()==Cash0&&S.Cases.Get(Land)->bReplied,
   TEXT("filed on a later visit from the case's own answers (animals and weather only if the player chooses it), and counted for Dr. Ward as carried through; the morning telex says only FILED, NOT CHECKED. and charges nothing (the county's reply to that filing would have charged a ride)"));
  // 5. Dr. Ward on Monday: answered once, inside the week's cap
  const FString Early=S.HonestWardLine(11),Monday=S.HonestWardLine(15),Again=S.HonestWardLine(22);
  Check(Early.IsEmpty()&&Monday.Contains(TEXT("does not agree"))&&Again.IsEmpty()&&S.StandingCounted()==0,
   TEXT("Dr. Ward answers the report in her Monday note, not before it is filed, once; a report that does not agree adds no marks"));
  S.Stop();R.Stop();
  FS47FreeformSession W(nullptr);Fresh(W);Night(W,true,-1);W.DayNumber=11;W.ConcludeCase(Land,FC::LandUnaccounted);
  const int32 Week=FS47FieldPay::WeekOf(11);W.AddStanding(Week,FS47FreeformSession::StandingWeekCap-1);
  FS47FreeformSession WR(nullptr);WR.Begin(S47J::Read(S47J::Write(W.Save())));
  const int32 Before=WR.StandingCounted();const FString Agrees=WR.HonestWardLine(15);
  FS47FreeformSession WA(nullptr);WA.Begin(S47J::Read(S47J::Write(WR.Save())));
  const int32 Cap=int32(FS47FreeformSession::StandingWeekCap);
  Check(Agrees.Contains(TEXT("agrees with the station's log"))&&!Agrees.Contains(TEXT("not"))&&Before==Cap-1&&WR.StandingMarksIn(Week)==Cap-1+S47CaseHonest::AgreeMarks&&WR.StandingCounted()==Cap
   &&WA.HonestWardLine(22).IsEmpty()&&WA.StandingCounted()==Cap,
   FString::Printf(TEXT("a report that agrees (not accounted for, the station's log after a Continue) offers %d marks, but a week at %d counts only up to its cap of %d, and it is answered once across a Save"),int32(S47CaseHonest::AgreeMarks),Cap-1,Cap));
  W.Stop();WR.Stop();WA.Stop();
  // the words: plain, none of the words the game keeps out of its text
  TArray<FString> Said={S47CaseHonest::FiledTelex(),S47CaseHonest::WardLine(1,1),S47CaseHonest::WardLine(1,0),S47CaseHonest::WardLine(3,2),Step.Next,Step.Card,Step.Task};
  FString Bad;
  for(const FString& Txt:Said)
  {
   if(!S47Script::LintText(Txt).IsEmpty())Bad+=TEXT(" lint:")+Txt.Left(40);
   for(const TCHAR* Word:{TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("cable"),TEXT("thermos"),TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour"),TEXT("silhouette")})
    if(Txt.Contains(Word,ESearchCase::IgnoreCase))Bad+=FString::Printf(TEXT(" %s:%s"),Word,*Txt.Left(40));
  }
  Check(Bad.IsEmpty()&&S47CaseHonest::WardLine(0,0).IsEmpty()&&S47CaseHonest::WardLine(3,2).Contains(TEXT("2 of your 3")),TEXT("the telex, Dr. Ward's line and the board's words pass the word checks")+(Bad.IsEmpty()?FString():TEXT(":")+Bad));
 }
 // 2b. the filing waits for enough: one piece from the Hive's act is one of three, gathered as any question, with no filing offered
 {
  FS47FreeformSession E(nullptr);Fresh(E);
  E.BringPieceFrom(Land,Marks,TEXT("A field record: nine dark patches in the dirt."),true,-1,true);
  const FCaseStep One=E.CaseStep(Land);
  const bool bOne=E.Cases.Get(Land)->bHive&&!E.HonestWaits(Land)&&One.Step==ECaseStep::Gather&&One.Task.Contains(TEXT("1 of 3"))&&!One.Task.Contains(TEXT("file your report"));
  E.BringPieceFrom(Land,TEXT("road_tracks_d10"),TEXT("A field record: tracks."),true,-1,false);
  E.BringPieceFrom(Land,TEXT("place_trace_d10"),TEXT("A field record: scorched ground."),true,-1,false);
  Check(bOne&&E.HonestWaits(Land)&&E.CaseStep(Land).Step==ECaseStep::File&&!E.Cases.Get(Land)->bConcluded,
   TEXT("one piece from the Hive's act: 1 of 3 and no filing yet; at three the report is asked for (and the question still does not close itself)"));
  E.Stop();
 }
 // Three ordinary records are already filed when a new set of marks is retained.
 {
  const int32 Followup=FC::HiveFollowupLine;
  FS47FreeformSession S(nullptr);Fresh(S);
  S.BringPieceFrom(Land,TEXT("tripcam_d10"),TEXT("A photograph: an animal on the frame."),true,-1,false);
  S.BringPieceFrom(Land,TEXT("road_tracks_d10"),TEXT("A field record: tracks."),true,-1,false);
  S.BringPieceFrom(Land,TEXT("place_trace_d10"),TEXT("A field record: a bent gate."),true,-1,false);
  S.DayNumber=11;S.StepCaseReplies();
  const FString PreviousReport=S.Cases.ConclusionText(Land),PreviousReply=S.FindingText(TEXT("case9-reply"));
  FS47FreeformSession Pending(nullptr);Pending.Begin(S47J::Read(S47J::Write(S.Save())));Pending.DayNumber=11;
  const bool bOpened=Pending.BringPieceFrom(Land,Marks,TEXT("A field record: nine dark patches in the dirt."),true,-1,true);
  Pending.SettlePieces(Followup);
  const bool bSharedAction=Pending.CaseStep(Followup).Short==TEXT("FILE YOUR REPORT")&&Pending.CaseNextLine(Followup)==TEXT("NEXT > FILE YOUR REPORT")
   &&Pending.TonightPlan().Contains(Pending.CaseNextLine(Followup));
  FS47FreeformSession Returned(nullptr);Returned.Begin(S47J::Read(S47J::Write(Pending.Save())));Returned.DayNumber=11;
  const bool bDraft=Returned.HonestWaits(Followup)&&Returned.CasePieces(Followup)==1&&Returned.CasePieces(Land)==3
   &&!Returned.BringPieceFrom(Land,Marks,TEXT("A field record: nine dark patches in the dirt."),true,-1,true);
  const bool bFiled=Returned.ConcludeCase(Followup,FC::LandUnaccounted)&&!Returned.ConcludeCase(Followup,0)
   &&!Returned.BringPieceFrom(Land,TEXT("lights_trace_crosstalk"),TEXT("A field record: more marks."),true,-1,true);
  Returned.DayNumber=12;Returned.StepCaseReplies();
  const FString Reply=Returned.FindingText(TEXT("case10-reply"));
  const FString Ward=Returned.HonestWardLine(15);
  FS47FreeformSession Filed(nullptr);Filed.Begin(S47J::Read(S47J::Write(Returned.Save())));Filed.DayNumber=12;Filed.StepCaseReplies();
  Check(bOpened&&bSharedAction&&bDraft&&bFiled&&Filed.Cases.Get(Followup)->bConcluded&&Filed.Cases.Get(Followup)->bReplied
   &&Filed.CasePieces(Followup)==1&&Filed.Cases.ConclusionText(Followup).Contains(TEXT("nine dark patches"))
   &&Filed.Cases.ConclusionText(Land)==PreviousReport&&!PreviousReply.IsEmpty()&&Filed.FindingText(TEXT("case9-reply"))==PreviousReply
   &&Reply==S47CaseHonest::FiledTelex()&&Filed.FindingText(TEXT("case10-reply"))==Reply
   &&Ward.Contains(TEXT("agrees with the station's log"))&&Filed.HonestWardLine(22).IsEmpty(),
   TEXT("ordinary records filed first: one separate follow-up, the same next action at OPS and the board, both filings retained across Continue, one reply and one Ward response"));
  S.Stop();Pending.Stop();Returned.Stop();Filed.Stop();
 }
 // 3. a good frame weighs more than a faint one on a question from the Hive's act, and nowhere else (the other questions' balance stands)
 {
  FS47FreeformSession G(nullptr),H(nullptr),N(nullptr),Q(nullptr);Fresh(G);Fresh(H);Fresh(N);Fresh(Q);
  G.BringPieceFrom(Land,Marks,TEXT("A field record."),true,-1,true);G.BringPieceFrom(Land,TEXT("tripcam_d10"),TEXT("A photograph: a shape on the frame."),true,S47PhotoLoop::GradeClose,false);
  H.BringPieceFrom(Land,Marks,TEXT("A field record."),true,-1,true);H.BringPieceFrom(Land,TEXT("tripcam_d10"),TEXT("A photograph: a shape on the frame."),true,S47PhotoLoop::GradeFaint,false);
  // an ordinary land question: a CLOSE frame is one piece, as before
  N.BringPieceFrom(Land,TEXT("tripcam_d10"),TEXT("A photograph: a shape on the frame."),true,S47PhotoLoop::GradeClose,false);
  N.BringPieceFrom(Land,TEXT("road_tracks_d10"),TEXT("A field record: tracks."),true,-1,false);
  // a two-place question: its one place in a CLOSE frame is one of two, as before
  Q.Cases.Open(FC::MysteryLine,10,22*3600.);const FString Place=FC::Def(FC::MysteryLine).Mystery->Clues[0].Finding;
  Q.BringPieceFrom(FC::MysteryLine,Place,TEXT("A photograph."),false,S47PhotoLoop::GradeClose,false);
  FS47FreeformSession GR(nullptr);GR.Begin(S47J::Read(S47J::Write(G.Save()))); // the weight survives Save and Continue
  Check(G.CasePieces(Land)==3&&G.HonestWaits(Land)&&H.CasePieces(Land)==2&&!H.HonestWaits(Land)&&GR.CasePieces(Land)==3
   &&N.CasePieces(Land)==2&&!N.Cases.Get(Land)->bConcluded&&Q.CasePieces(FC::MysteryLine)==1&&!Q.Cases.Get(FC::MysteryLine)->bConcluded
   &&S47CaseHonest::Good(S47PhotoLoop::GradeClear)&&!S47CaseHonest::Good(S47PhotoLoop::GradeFair)&&!S47CaseHonest::Good(S47PhotoLoop::GradeNone),
   TEXT("on a question from the Hive's act a CLEAR or CLOSE frame weighs two (marks and a CLOSE frame ask for the report, marks and a FAINT one are two of three); an ordinary question and a two-place one count a CLOSE frame as one, as before"));
  G.Stop();H.Stop();N.Stop();Q.Stop();GR.Stop();
 }
 return OK;
}
