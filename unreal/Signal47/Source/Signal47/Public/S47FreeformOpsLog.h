#pragma once
#include "CoreMinimal.h"

class SWidget;

// OPS-FREEFORM-20261203 (s47.hive.OpsFreeform, default 1): Freeform's own OPS PC shows the console log. The station's console lines
// (AS47Story::ConsoleLog: the printer, the operator's logon, the telex, the Hive's foreign lines: S47HiveAuthor's LureOps line, the
// mark's OpsLine with its dots, the week-4 lines and night 30's held line) were only on Story's west-desk command line (SHOW LOG),
// which Freeform never opens (its opsTerminal goes to FS47FreeformSession::OpenOperations). Here they are kept per night by the session
// and listed on OPS / DAILY WORK under the work queue, in the page's own small text: the foreign lines look like the system's, just
// wrong (no day on their stamp, or none at all). The page on screen with a line ending in the mark's dots counts as noticed
// (S47HiveMark::NoteNoticed, OpsLine; with s47.hive.MarkRest). 0: the page as before.
namespace S47FreeformOpsLog
{
 SIGNAL47_API bool On();
 struct FLine
 {
  int32 Night=0;            // FS47FreeformSession::NightOf of the clock when it was logged
  double Clock=0;           // the line's clock in the day (0..86400)
  TOptional<double> Shown;  // FS47LogLine::DisplayClock: its own stamp (no day); below 0, no stamp at all
  FString Text;
 };
 inline constexpr int32 Kept=48,Most=4;
 inline constexpr const TCHAR* Title=TEXT("CONSOLE LOG");
 // Inserted in the night's order (08:00 to 08:00), after lines of the same moment; the oldest go past Kept.
 SIGNAL47_API void Add(TArray<FLine>& Log,int32 Night,double Clock,TOptional<double> Shown,const FString& Text);
 // "DAY 13 02:15:12  PRINTER  OUT 1 PAGE"; a foreign stamp with no day, or blank (the stamp column is 17 wide as SHOW LOG's).
 SIGNAL47_API FString Row(const FLine& L);
 // A line the station did not write (S47HiveMark::OpsCarries, its own stamp, or the unscheduled carrier).
 SIGNAL47_API bool Foreign(const FLine& L);
 // The rows the page shows on Night: lines of that night and the one before, the last Most of them, the latest foreign line kept in
 // when later lines would push it out. bOutCarries: a row ends in the mark's dots.
 SIGNAL47_API TArray<FString> Rows(const TArray<FLine>& Log,int32 Night,bool& bOutCarries);
 // HORROR-CRIT3-20261203 (s47.hive.HonestNotice, horror critique 3 change 4): the newest of Rows that ends in the mark's dots ("": none).
 // The page counts it noticed only when it is a line not counted before and it has stood in view for S47HiveMark::OpsSeenS.
 SIGNAL47_API FString CarryingRow(const TArray<FString>& Rows);
 // Inner, reporting each time it is painted how much of it is in view (0 to 1 of its area inside what its parents let show: a panel
 // scrolled away or below the fold is not painted at all, or only in part) and the real seconds since its last paint.
 SIGNAL47_API TSharedRef<SWidget> Watched(const TSharedRef<SWidget>& Inner, TFunction<void(double InView, double Dt)> OnPainted);
 SIGNAL47_API TArray<FString> Save(const TArray<FLine>& Log);
 SIGNAL47_API TArray<FLine> Load(const TArray<FString>& Saved);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
