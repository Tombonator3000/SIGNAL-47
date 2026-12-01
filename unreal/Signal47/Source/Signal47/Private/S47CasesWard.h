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
