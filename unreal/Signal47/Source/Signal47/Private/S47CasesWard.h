#pragma once
#include "CoreMinimal.h"

// CASES-WARD-20261124 (Tom, 24 November: "is the hypothesis function too advanced, can it be much simpler and streamlined?"): four
// switches, 1 by default, 0 exactly as before. The session's and Dr. Ward's parts are in S47CasesWard.cpp.
//  s47.loop.SimpleCases     a case is one open question; each fitting piece of evidence brought in ticks it on; a few close it.
//  s47.loop.CasesFromWeek2  the case board shut in week one; the job cards' instrument comparisons wait for week two.
//  s47.ward.Ledger          Ward's Monday note lists the five conditions of her assessment as plain lines.
//  s47.ward.OriginalsEarly  ROUTING 7's telex at the turn into week three; after it, each original is sent up or kept.
namespace S47CasesWard
{
 enum class ESwitch : uint8 { SimpleCases, CasesFromWeek2, Ledger, OriginalsEarly };
 // The switch as the game reads it: on, and not a run of one of the heavy tests written for the old rules (OldRulesRun).
 bool On(ESwitch S);
 // -S47AssessMonthTest, -S47CaseField..., -S47FirstHourTest, -S47FieldPlanTest, -S47MenuPointer..., -S47FreeformTest,
 // -S47FreeformEvidenceTest: they play the old case board, the old telex and the old Monday note step by step, so they keep the old
 // rules. -S47NewCases overrides that.
 bool OldRulesRun();
 // All four set to one value for a scope (the self test runs the old checks with 0, and its own with 1), then put back.
 struct FSwitches
 {
  explicit FSwitches(int32 Value);
  ~FSwitches();
  int32 Was[4]={1,1,1,1};
  uint32 WasFlags[4]={0,0,0,0}; // the priority each was set by, put back with the value (a console or command-line value wins over code)
 };
 // A self test's hold on one switch: set at the console's priority, so a value given at the console or on the command line cannot
 // refuse it; put back afterwards with the value and the priority it had (FSwitches, FS47FreeformSession::FSwitchScope).
 void HoldSet(class IConsoleVariable* V,int32 Value,int32& Was,uint32& WasFlags);
 void HoldRestore(class IConsoleVariable* V,int32 Was,uint32 WasFlags);
 bool SelfTest(TArray<FString>& Lines);
 // TOM-1127-02 (s47.case.Endings, FS47WeekCase::EndingsOn): a closed question's one line on the OPS case board, what it concluded.
 FString ConcludedLine(const FString& Cause);
}

// CASE-HONEST-20261203 (Docs/Design/World/Spillerreise_SARO/SPILLERREISE.md 4.2, «Saken lyver ikke, og spilleren skriver rapporten»):
// s47.case.Honest, 1 by default, 0 exactly as before. Under the simple board (s47.loop.SimpleCases):
//  - a piece of OUT ON THE LAND that comes from the Hive's act (its marks on the ground, the lights it showed, the lure's place) holds the
//    question's cause at "Not accounted for" (FS47FreeformCases::MarkHive, FollowCause), and the question never closes itself on it: the
//    player files it at the OPS case board, choosing among the case's own three answers;
//  - the morning telex for that filing says only FiledTelex; Dr. Ward answers in her Monday note (WardLine), an agreeing report adding
//    AgreeMarks inside the week's cap (FS47FreeformSession::AddStanding, StandingWeekCap);
//  - a CLEAR or CLOSE photograph (S47PhotoLoop's grades) weighs two pieces toward closing a question, a fainter one or a record one.
// Not with the heavy tests written for the old rules (S47CasesWard::OldRulesRun).
namespace S47CaseHonest
{
 bool On();
 // Pure. A piece for Line (with Id its finding or observation key) comes from the Hive's act: only OUT ON THE LAND, and only a record of
 // the marks themselves (lights_trace_<place>, its _suffixes and its RepeatKey .dayN): the marks where the carrier pointed (FS47FarmSite's
 // "crosstalk" place), or the marks at Site (the place FS47FarmSite's marks stand at, empty: none) when they are the Hive's (bSiteHive),
 // or their night's Hive mark was shown on the ground or in the lights (MarkShown: S47HiveMark::ShownTonight of the marks' night), or
 // their night's hook act came (bHookShown). Anything else on such a night is not.
 bool FromHive(int32 Line,const FString& Id,const FString& Site,bool bSiteHive,uint32 MarkShown,bool bHookShown);
 bool Good(int32 Grade); // a CLEAR or CLOSE frame
 inline constexpr int32 AgreeMarks=2;
 // Whether a question with enough pieces closes itself: not one with a piece from the Hive's act while the switch is on.
 inline bool AutoCloses(bool bHonest,bool bHive){return !(bHonest&&bHive);}
 const TCHAR* FiledTelex(); // "FILED, NOT CHECKED."
 // Dr. Ward's Monday words on the field reports filed since her last note (empty: none filed).
 FString WardLine(int32 Filed,int32 Agree);
}

namespace S47LoopTest
{
 void SetQuickRepair(bool bOn);
 bool QuickRepair();
 void SetPartsAtHand(bool bOn);
 struct FPartsAtHandHold{bool bPrev=true;explicit FPartsAtHandHold(bool bOn);~FPartsAtHandHold();FPartsAtHandHold(const FPartsAtHandHold&)=delete;FPartsAtHandHold& operator=(const FPartsAtHandHold&)=delete;};
 struct FLedgerHold{bool bPrev=true;explicit FLedgerHold(bool bOn);~FLedgerHold();FLedgerHold(const FLedgerHold&)=delete;FLedgerHold& operator=(const FLedgerHold&)=delete;};
 struct FDeckDecidesHold{bool bPrev=true;explicit FDeckDecidesHold(bool bOn);~FDeckDecidesHold();FDeckDecidesHold(const FDeckDecidesHold&)=delete;FDeckDecidesHold& operator=(const FDeckDecidesHold&)=delete;};
 struct FAutoFileHold{bool bPrev=true;explicit FAutoFileHold(bool bOn);~FAutoFileHold();FAutoFileHold(const FAutoFileHold&)=delete;FAutoFileHold& operator=(const FAutoFileHold&)=delete;};
 struct FDayWorkHold{bool bPrev=true;explicit FDayWorkHold(bool bOn);~FDayWorkHold();FDayWorkHold(const FDayWorkHold&)=delete;FDayWorkHold& operator=(const FDayWorkHold&)=delete;};
 struct FDayWorkMoreHold{bool bPrev=true;explicit FDayWorkMoreHold(bool bOn);~FDayWorkMoreHold();FDayWorkMoreHold(const FDayWorkMoreHold&)=delete;FDayWorkMoreHold& operator=(const FDayWorkMoreHold&)=delete;};
 struct FDayWorkWeeksHold{int32 Prev=-1;explicit FDayWorkWeeksHold(int32 Value);~FDayWorkWeeksHold();FDayWorkWeeksHold(const FDayWorkWeeksHold&)=delete;FDayWorkWeeksHold& operator=(const FDayWorkWeeksHold&)=delete;};
 void SetNight1(bool bOn);
 void SetFirstHour(bool bOn);
 bool FirstHour();
 void SetWeekCaseEarly(bool bOn);
 void SetMiniGames(bool bOn);
 bool MiniGames();
 void SetMiniLook(bool bOn);
 void SetM1Reach(bool bOn);
 void SetShopClear(bool bOn);
 void SetTellsKept(bool bOn);
 void SetCattleRig2(bool bOn);
 void SetRainOcclusion(bool bOn);
 struct FFarSignsAgendaHold{int32 Was=-1;explicit FFarSignsAgendaHold(bool bOn);~FFarSignsAgendaHold();FFarSignsAgendaHold(const FFarSignsAgendaHold&)=delete;FFarSignsAgendaHold& operator=(const FFarSignsAgendaHold&)=delete;};
 struct FSharedPathingHold{bool bWas=true;explicit FSharedPathingHold(bool bOn);~FSharedPathingHold();FSharedPathingHold(const FSharedPathingHold&)=delete;FSharedPathingHold& operator=(const FSharedPathingHold&)=delete;};
}
