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
 // HORROR-CRIT3-20261203 (s47.hive.OpsLogInQueue, default 1): the panel stands in the work queue's column under SHOW EARLIER WORK,
 // on screen without scrolling. 0: under the page, below the fold, as before.
 SIGNAL47_API bool InQueueOn();
 struct FLine
 {
  int32 Night=0;            // FS47FreeformSession::NightOf of the clock when it was logged
  double Clock=0;           // the line's clock in the day (0..86400)
  TOptional<double> Shown;  // FS47LogLine::DisplayClock: its own stamp (no day); below 0, no stamp at all
  FString Text;
  bool bStation=false;      // HORROR-CRIT3-20261203: one of Station's filled lines, never logged nor saved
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
 // HORROR-CRIT3-20261203 (s47.hive.OpsLogInQueue 1; TuneShots pictures d241: the panel showed the foreign line alone): the page's rows
 // with the foreign line among the station's own. The last PanelMost lines of Night and the night before (the latest foreign one kept in,
 // as Rows); when the real lines are fewer, the station's ordinary lines of the night (Station) fill up to PanelMost, the latest of them
 // before NowClock, each in its place in the night's order and in the exact row format. bFill false: Rows exactly.
 inline constexpr int32 PanelMost=4;
 // The same as lines (bStation on the filled ones), in the night's order by OrderKey.
 SIGNAL47_API TArray<FLine> PanelLines(const TArray<FLine>& Log,int32 Night,double NowClock,uint32 Seed,const FString& JobSource,double JobMhz);
 // The night's order of a line by its own logged clock (the night, then 08:00 to 08:00): the one key the page sorts and is tested by.
 SIGNAL47_API double OrderKey(const FLine& L);
 // PanelRows with the switch as it stands (s47.hive.OpsLogInQueue): the session's path (FS47FreeformSession::OpsPanelRows).
 SIGNAL47_API TArray<FString> PanelRowsNow(const TArray<FLine>& Log,int32 Night,double NowClock,uint32 Seed,const FString& JobSource,double JobMhz,bool& bOutCarries);
 // The honest notice's target on the page: the index of the foreign row (CarryingRow's, the newest with the mark's dots) watched by
 // itself, or INDEX_NONE for the whole panel as before (bInQueue false, or no row with the dots).
 SIGNAL47_API int32 WatchedRow(bool bInQueue,const TArray<FString>& Rows);
 SIGNAL47_API TArray<FString> PanelRows(bool bFill,const TArray<FLine>& Log,int32 Night,double NowClock,uint32 Seed,const FString& JobSource,double JobMhz,bool& bOutCarries);
 // Pure: the station's ordinary console lines of Night up to NowClock (the clock in the day, in the night's order 08:00 to 08:00), from
 // the game's Seed and the night's job (its source and frequency: "" / 0 leave its lines out): the telex, the printer, the logon, the
 // receiver set to the job, the line power. The same for the same inputs, frame after frame; never foreign, never the mark's dots.
 SIGNAL47_API TArray<FLine> Station(int32 Night,double NowClock,uint32 Seed,const FString& JobSource,double JobMhz);
 // HORROR-CRIT3-20261203 (s47.hive.HonestNotice, horror critique 3 change 4): the newest of Rows that ends in the mark's dots ("": none).
 // The page counts it noticed only when it is a line not counted before and it has stood in view for S47HiveMark::OpsSeenS.
 SIGNAL47_API FString CarryingRow(const TArray<FString>& Rows);
 // Inner, reporting each time it is painted how much of it is in view and the real clock (FPlatformTime::Seconds) of the paint. In view:
 // 0 to 1, its visible height over the height it could show at most (its own, or what its parents let show when it is taller), so a
 // panel taller than the screen still reaches 1; scrolled away or below the fold it is not painted at all, or only in part. The caller
 // keeps the clock between paints (a rebuilt page is a new widget).
 SIGNAL47_API TSharedRef<SWidget> Watched(const TSharedRef<SWidget>& Inner, TFunction<void(double InView, double PaintedAt)> OnPainted);
 // Pure: the share in view of a span Mine (its top and bottom) inside the visible span Cull.
 SIGNAL47_API double ShareInView(double MineTop, double MineBottom, double CullTop, double CullBottom);
 // Pure, the session's side: one paint at PaintedAt. Acc (seconds the line Row has stood in view), Last (the last paint's clock) and
 // Watching (the row Acc is for) are kept by the caller across rebuilds; a gap over GapS between paints (the page shut or hidden) or
 // another row starts Acc again. True once, when Row (not empty, not Counted) has stood in view (InView >= InViewNeed and bOpen) for Need.
 inline constexpr double GapS = .5, InViewNeed = .9;
 SIGNAL47_API bool SeenStep(double& Acc, double& Last, FString& Watching, const FString& Row, const FString& Counted, double InView, bool bOpen, double PaintedAt, double Need);
 // HORROR-CRIT4-20261203 (s47.hive.OpsType, default 1; horror critique 4, change 2: the rows of weeks 2, 3 and 4 looked alike and stood
 // ready as the page opened): in weeks 3 and 4 (nights 15-27) the foreign row is not there as the page opens; TypeDelayS after it opened
 // it types itself in, a character at a time over TypeLongS, in the mark's rhythm (three even steps, the fourth early: .62 of a step).
 // Once it is whole it stays for the session (a rebuilt page does not type it again); the honest notice counts only from then.
 // Weeks 1-2, 28-30 and 0: the row as before, whole from the first frame.
 SIGNAL47_API bool TypeOn();
 inline constexpr double TypeDelayS = 1.5, TypeLongS = 5., TypeFourthK = .62;
 SIGNAL47_API bool TypeNight(int32 Night);
 // Pure: the seconds after the page opened at which character K (0-based) of a row Len long appears.
 SIGNAL47_API double TypedAt(int32 K, int32 Len);
 // Pure: how many of a row's Len characters stand SinceOpen seconds after the page opened on Night; bOn false, or not a typing night:
 // Len (the whole row, as before).
 SIGNAL47_API int32 TypedChars(bool bOn, int32 Night, double SinceOpen, int32 Len);
 // Pure, the session's side: one paint at PaintedAt of Fresh with the page open on the glass (bOpen) or not. OpenAt (when typing of Row
 // began, below 0 none), EpochWas (the page's opening it began in) and Row are the session's, kept across rebuilds. Typing starts again
 // only when the page was really shut or opened again (Epoch: FS47FreeformSession::TerminalPageEpoch moves), the page is not open, or
 // the row is another; a hitch, a slow frame or the row culled out of view for a while go on from the wall clock. Returns how many of
 // Fresh's characters stand now (bOn false or not a typing night: all of them). (The honest notice keeps its own GapS rule, SeenStep.)
 SIGNAL47_API int32 TypeStep(double& OpenAt, uint32& EpochWas, FString& Row, const FString& Fresh, bool bOn, bool bOpen, uint32 Epoch, double PaintedAt, int32 Night);
 SIGNAL47_API TArray<FString> Save(const TArray<FLine>& Log);
 SIGNAL47_API TArray<FLine> Load(const TArray<FString>& Saved);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
