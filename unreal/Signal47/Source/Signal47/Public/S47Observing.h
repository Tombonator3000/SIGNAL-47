#pragma once
#include "CoreMinimal.h"
#include "S47Rx.h"

// Unreal addition (Tom 28.10.2026): the four scheduled observations of real 1986 sources visible east of the meridian from the site,
// each with the console card it is tuned on. Freeform's daily jobs, the sky and the terminals draw their sources from this table.
// STORY-OUT-20261123 (slice 2): the Story evening's observing schedule that ran them (the runs between the receiver reference and
// SC01's window round, the generator test, the pulsar control, the archive filing, the work order and its reel deck, S47SaroWork's
// S-03 service) is gone with Story; an old save's "observing" field is read by nothing. What is left is the table.
class FS47Observing
{
public:
 struct FRun
 {
  const TCHAR* Id; const TCHAR* Source; const TCHAR* Task; const TCHAR* Data;
  double Slot, Minutes, Seconds, El; // night clock, game minutes the run takes, real seconds integrating, elevation
  FS47Profile P;
 };
 static const TArray<FRun>& Runs();
 static bool SelfTest(TArray<FString>& Lines);
};
