#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Dossier.h"

class US47Main;
struct FS47Doc;

// DREAD-SETS-20261202 (horror critique 2, "missing entirely" 4: the end reads your month; s47.dread.PrinterMonth 1). On night 29 and on
// night 30, from 22:00, the first time the player is in the control room with the power on, the dot matrix printer by RX bank 3 runs by
// itself: the console log gets PRINTER OUT 1 PAGE, and the printer holds a sheet ("Tear off the printout"). The sheet is the solver's
// exceptions page in the predecessors' own dry format (02-MAR-83  03:10:44  -36 LY   INPUT ERROR), but its rows are THIS player's month:
// every signature beat the dread ledger really had (S47Dread30::Live().Done, read only) and the haunts of S47DreadHaunt, each at the
// minute it happened, the range closing toward zero row by row, as if someone else had been keeping a log of the player. Night 30's
// sheet has one row more, dated later the same night, not yet come: -0 LY, UNCLASSIFIED. From the first sheet the rows are on the
// operations terminal's SHOW EXCEPTIONS too. Nothing explains it: no thought, no toast.
// The times: this keeps the clock of each ledger row as it appears (the ledger itself keeps none); rows from before (an older save) get
// a time drawn from the seed in the small hours of their night. Saved inside S47DreadHaunt's "haunt" object (optional).
// 0: no printing, no rows, nothing tracked (as before).
namespace S47DreadPrinter
{
	constexpr int32 FirstNight = 29, LastNight = 30;
	constexpr double FromHour = 22, NearPrinterM = 9;

	// Clock: the game's clock (FS47FreeformSession::Clock). bSubject (N-77): a row from the study log, printed with CLASS SUBJECT.
	struct FEntry { int32 Night = 0; double Clock = -1; FString Tag; bool bSubject = false; };
	struct FState
	{
		TArray<FEntry> Log;
		int32 Seen = 0;        // ledger rows already in Log
		int32 Printed = 0;     // bit (night - FirstNight): printed that night
		bool bSheet = false;   // a sheet waits in the printer
		int32 SheetNight = 0;
		double SheetClock = 0;
		// N-10 (s47.tension.FinaleReads): the last thing the player saw (Clock < 0: nothing yet); the sheets of nights 29 and 30 carry it as one row
		FEntry LastSeen; // Tag: the machine's word for it
		// N-65 (s47.dread.PrinterNotes): the player's latest field record out on the land (its title, its words, the minute it was kept;
		// NoteClock < 0: none yet), the clock of the record last typed back, the week of the last sheet, and that sheet while it waits
		FString NoteTitle, NoteText;
		double NoteClock = -1, NotePrintedClock = -1;
		int32 NotesWeek = 0;
		bool bNotesSheet = false;
		int32 NotesSheetNight = 0;
		double NotesSheetClock = 0;
		FString NotesNext; // week 4: the place of the player's last pencil mark ("" none)
		FString NotesSheetTitle, NotesSheetBody; // the record as it was when the sheet printed: a newer record never changes a waiting sheet
		FState() { LastSeen.Clock = -1; }
		void Reset() { *this = FState(); }
	};

	SIGNAL47_API bool On(); // s47.dread.PrinterMonth
	SIGNAL47_API FState& Live();

	// ---------- pure ----------
	SIGNAL47_API FString TagOf(FName Beat);                       // the machine's word for a beat ("PHONE LINE 1")
	SIGNAL47_API double GuessClock(int32 Seed, int32 Night, int32 I); // a row with no time kept: 22:00 to 03:40 of that night, from the seed
	SIGNAL47_API FString DateText(const FDateTime& D);           // "09-NOV-86"
	SIGNAL47_API FString ClockText(double SecOfDay);              // "23:14:08"
	// The rows: the log by the clock, the range closing toward 0 (-38 at the first); with bAhead one more row at AheadClock, -0 LY,
	// UNCLASSIFIED. Day1: the calendar date of the game's day 1 (FS47FreeformSession::DateOfDay(1)).
	SIGNAL47_API TArray<FString> Rows(const TArray<FEntry>& Log, const FDateTime& Day1, bool bAhead, double AheadClock, bool bAheadSubject = false, bool bSkip47 = false);
	SIGNAL47_API FString SheetText(const TArray<FString>& Rows, bool bSkip47 = false); // bSkip47 (N-77): a count of 47 prints 48
	// N-10: the log with the last seen thing as a row of its own (its tag and OBSERVED), at the minute the player saw it, when it falls
	// within the sheet (Clock <= UpTo) and the switch is on. Pure.
	SIGNAL47_API TArray<FEntry> WithSeen(const TArray<FEntry>& Log, const FEntry& LastSeen, double UpTo, bool bOn);
	SIGNAL47_API FString SeenTagOfGaze(const FString& Kind); // the machine's word for a watched thing's kind
	// HIVE-MARK-20261203 (s47.hive.Mark; TOTAL-PAKKE.md 2.4 E, W5): the sheet with the mark in its left margin: a dot by the rows of the
	// nights the mark was shown (Shown), the CLASS by the row's week (INPUT ERROR weeks 1-2, blank week 3, -------- week 4), and the last
	// row ahead (-0 LY UNCLASSIFIED) with all four. The player's month reads as the predecessor's row. Pure.
	SIGNAL47_API FString MarkedSheet(const TArray<FEntry>& Log, const FDateTime& Day1, bool bAhead, double AheadClock, TFunctionRef<bool(int32)> Shown, bool bAheadSubject = false, bool bSkip47 = false);
	SIGNAL47_API bool PrintMay(bool bOn, int32 Night, double Hour, int32 Printed, bool bAtPrinter, bool bPower);
	// Ledger rows not yet logged: append them at Now (bGuess: an older save's, at GuessClock).
	SIGNAL47_API void Observe(FState& S, TConstArrayView<int32> DoneNights, TConstArrayView<FName> DoneBeats, double Now, bool bGuess, int32 Seed);

	// ---------- the game ----------
	SIGNAL47_API void Note(US47Main* M, const TCHAR* Tag);   // one of the haunts happened now (a row of its own)
	SIGNAL47_API void NoteSeen(US47Main* M, const TCHAR* Tag); // N-10: the player saw this just now (the last one kept)
	SIGNAL47_API void Step(US47Main* M, double Dt);          // from S47DreadHaunt::Step
	SIGNAL47_API TArray<FString> ExceptionRows(US47Main* M); // for the OPS screen: the sheet's rows once one has printed
	SIGNAL47_API FString Label();                            // the printer's word while a sheet waits ("" otherwise)
	SIGNAL47_API bool Tear(US47Main* M);                     // the sheet torn off and read; false: none waits
	SIGNAL47_API void Save(S47J::FObj& Into);
	SIGNAL47_API void Load(const S47J::FObj& From, int32 Seed);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

	// ---------- N-65: the printer types back your own notes (s47.dread.PrinterNotes 1; TEMA: the phenomenon investigating you) ----------
	// From night 15, at most once a week (weeks 3 and 4; nights 29 and 30 are the month's), on a night after the player kept a new field
	// record out on the land, from 22:00, while the player is at SARO on foot but not by the printer (out of sight: in another room, or
	// coming in from the yard), the dot matrix printer by RX bank 3 runs by itself: the head chatters three passes (heard through the
	// walls), the console log gets PRINTER OUT 1 PAGE, and a sheet waits ("Tear off the printout"). On it, in the exceptions page's dry
	// format: the player's own record, its title and first sentence word for word in block capitals, dated to the minute they kept it,
	// the range closing week by week (-14 LY, then -7 LY). In week 4 one more row: NEXT and the place of their last pencil mark on the
	// notebook map, by its name as the player knows it (NotesPlaceName). The printer runs only where the player cannot see it (the
	// distance, and a sight line from the eye both ways blocked). The record is copied into the sheet when it prints. Nothing explains it: no thought, no toast. The banned words are struck out on the sheet, and no 47 is printed
	// (the number, the minute and the second all go to 46). The month's sheet on night 29 has a row for it (FIELD RECORD).
	// 0: no record kept, no sheet, nothing printed (as before).
	constexpr int32 NotesFirstNight = 15;
	constexpr double NotesHearM = 60; // the printer runs only with the player farther than NearPrinterM and nearer than this
	SIGNAL47_API bool NotesOn(); // s47.dread.PrinterNotes
	SIGNAL47_API int32 NotesWeekOf(int32 Night); // 1 for nights 1-7, 3 for 15-21, 4 for 22-28
	// pure: due on a night from 15 to 28, a week not printed yet, with a record kept on an earlier night not yet typed back
	SIGNAL47_API bool NotesSheetDue(bool bOn, int32 Night, int32 LastWeekPrinted, bool bNewRecord);
	SIGNAL47_API FString CleanCopy(const FString& Text);   // pure: block capitals, the banned words struck out (----), no 47
	SIGNAL47_API FString FirstSentence(const FString& Text); // pure: up to the first full stop, question mark or line break (word cut at 160)
	SIGNAL47_API FString NotesClockText(double SecOfDay);   // pure: ClockText with a minute or a second of 47 printed as 46
	// pure: the sheet's rows: the record's title, its first sentence (when it says more than the title) indented under it, and with
	// Next one row more. Clock: the game's clock the record was kept at; SheetClock: when the sheet printed.
	SIGNAL47_API TArray<FString> NotesRows(const FString& Title, const FString& Text, double Clock, int32 Night, const FDateTime& Day1, const FString& Next, double SheetClock);
	SIGNAL47_API FString NotesSheet(const TArray<FString>& Rows, int32 Entries);
	// pure: the place's name as the player knows it: the notebook map's own word for it (FS47Places::FDef::Kind, "windmill"); where that
	// holds a banned word, the name the radio and the log give it (FS47EventPlace::Title without its article, "flat-top rock west of
	// town"), else the place's title. Never struck out: a clean name is chosen. Upper case.
	SIGNAL47_API FString NotesPlaceName(const FString& MapWord, const FString& EventTitle, const FString& DefTitle);
	// the game's: a field record was kept just now (FS47FreeformSession::RecordEvidence, out on the land)
	SIGNAL47_API void NoteRecord(US47Main* M, const FString& Id, const FString& Title, const FString& Text);
	SIGNAL47_API FString DevNotesPrint(US47Main* M); // F10: type back the last record now (one sampled if none); "" or why not
	SIGNAL47_API bool NotesSelfTest(TArray<FString>& Lines);

	// ---------- N-77: the month's sheet reads the study log (s47.dread.PrinterSubject 1; TEMA: the phenomenon investigating you) ----------
	// On the sheets of nights 29 and 30 and on OPS SHOW EXCEPTIONS every entry of the study log (S47UfoTropes::Studies, N-74; the newest
	// SubjectMost up to the sheet's minute) is a row of its own at its own minute, merged with the ledger's by the clock: CLASS says
	// SUBJECT in place of INPUT ERROR and the tag is the machine's word for the kind (OPERATOR LAMP, ROUTE, MARK, NOTES, READINGS,
	// POSITION, FIX, REPORT). The range closes row by row as before. Night 30's row ahead (-0 LY) says SUBJECT when the operator's file
	// is at HABITS, else UNCLASSIFIED as before. A minute or a second of 47 is printed as 48 on the study rows and on the row ahead.
	// Nothing is stored: the rows are read from the study log each time (so they survive Continue with it). 0: the sheets as before.
	constexpr int32 SubjectMost = 12;
	SIGNAL47_API bool SubjectOn(); // s47.dread.PrinterSubject
	SIGNAL47_API FString SubjectTag(S47Dossier::EStudy Kind);                       // "OPERATOR LAMP"; empty for none
	SIGNAL47_API FString ClockText48(double SecOfDay);                              // ClockText with a minute or a second of 47 printed as 48
	// pure: the newest SubjectMost entries (Clock 0 to UpTo) as rows, the oldest first; none with bOn false
	SIGNAL47_API TArray<FEntry> SubjectEntries(const TArray<S47Dossier::FStudy>& Studies, double UpTo, bool bOn);
	SIGNAL47_API TArray<FEntry> WithSubject(const TArray<FEntry>& Log, const TArray<S47Dossier::FStudy>& Studies, double UpTo, bool bOn); // pure: Log plus those rows
	SIGNAL47_API bool SubjectAhead(bool bOn, S47Dossier::EStage Stage);              // pure: the row ahead says SUBJECT (HABITS only)
	SIGNAL47_API FString DevMonthPrint(US47Main* M);                                // F10: the month's sheet now with the study rows; "" or why not
	SIGNAL47_API bool SubjectSelfTest(TArray<FString>& Lines);
}
