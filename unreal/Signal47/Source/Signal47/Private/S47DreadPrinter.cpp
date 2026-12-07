// DREAD-SETS-20261202: see the header.
#include "S47DreadPrinter.h"
#include "S47UfoTropes.h" // STUDY-20261205 (N-74a)
#include "S47Dread30.h"
#include "S47Docs.h"
#include "S47Freeform.h"
#include "S47GameStyle.h"
#include "S47Happenings.h"
#include "S47HiveMark.h"
#include "S47Gaze.h"
#include "S47Tension.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47EventPlaces.h"
#include "S47Three.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "S47WeekCaseChurch.h"
#include "S47Rumble.h"
#include "S47Audio.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47DreadPrinter, Log, All);

namespace S47DreadPrinterLocal
{
	TAutoConsoleVariable<int32> CvPrinterMonth(TEXT("s47.dread.PrinterMonth"), 1,
		TEXT("DREAD-SETS-20261202 (horror critique 2, missing 4): 1 on night 29 and night 30 the control room's printer runs by itself once the player is near it after 22:00: a page in the predecessors' exceptions format (DATE TIME RANGE INPUT ERROR) listing this player's month, each signature beat the ledger had at its minute; night 30 has one row more, later the same night, not come yet. The rows also on the OPS terminal's SHOW EXCEPTIONS. Nothing explains it. 0: none (as before)."));
	TAutoConsoleVariable<int32> CvPrinterNotes(TEXT("s47.dread.PrinterNotes"), 1,
		TEXT("N-65 (night shift 4-5 Dec; the phenomenon investigating you): 1 from night 15, at most once a week (weeks 3 and 4), on a night after the player kept a new field record out on the land, from 22:00 while they are at SARO but away from the printer, the control room's dot matrix printer runs by itself (heard through the walls) and holds a sheet: their own record's title and first sentence word for word in block capitals, dated to the minute they kept it, the range closing week by week; in week 4 also NEXT and the place of their last pencil mark. No thought, no toast. 0: none (as before)."));
	TAutoConsoleVariable<int32> CvPrinterSubject(TEXT("s47.dread.PrinterSubject"), 1,
		TEXT("N-77 (night shift 4-5 Dec; the phenomenon investigating you): 1 the month's sheets (nights 29 and 30, and OPS SHOW EXCEPTIONS) also carry every entry of the study log (N-74) as a row of its own at its own minute: CLASS SUBJECT, tag OPERATOR LAMP/ROUTE/MARK/NOTES/READINGS/POSITION/FIX/REPORT, at most 12 (the newest); night 30's row ahead says SUBJECT when the operator's file is at HABITS; a 47 prints as 48. 0: the sheets as before."),
		ECVF_Default);
	S47DreadPrinter::FState GPrinterState;
	double GLastGazeEnd = -1; // N-10: the newest gaze record already taken as seen
	double GPrinterAheadAt = -1; // night 30's row ahead (the game's clock); kept in the save as "pAhead"
	constexpr double PrinterDay = 86400.0;
	const TCHAR* const PrinterMon[12] = { TEXT("JAN"), TEXT("FEB"), TEXT("MAR"), TEXT("APR"), TEXT("MAY"), TEXT("JUN"), TEXT("JUL"), TEXT("AUG"), TEXT("SEP"), TEXT("OCT"), TEXT("NOV"), TEXT("DEC") };
	double PrinterUnit(uint32 H) { H ^= H >> 13; H *= 0x5bd1e995u; H ^= H >> 15; return double(H % 100000u) / 100000.0; }

	void PrinterSaveState(const S47DreadPrinter::FState& S, double Ahead, const S47J::FObj& O)
	{
		TArray<double> Nights, Clocks; TArray<FString> Tags;
		for (const S47DreadPrinter::FEntry& E : S.Log) { Nights.Add(E.Night); Clocks.Add(E.Clock); Tags.Add(E.Tag); }
		S47J::Set(O, TEXT("pNight"), Nights); S47J::Set(O, TEXT("pClock"), Clocks); S47J::Set(O, TEXT("pTag"), Tags);
		S47J::Set(O, TEXT("pSeen"), S.Seen);
		if (S.Printed) S47J::Set(O, TEXT("pPrinted"), S.Printed);
		if (S.bSheet) { S47J::Set(O, TEXT("pSheet"), true); S47J::Set(O, TEXT("pSheetNight"), S.SheetNight); S47J::Set(O, TEXT("pSheetClock"), S.SheetClock); }
		if (Ahead >= 0) S47J::Set(O, TEXT("pAhead"), Ahead);
		if (S.LastSeen.Clock >= 0) { S47J::Set(O, TEXT("pSeenTag"), S.LastSeen.Tag); S47J::Set(O, TEXT("pSeenClock"), S.LastSeen.Clock); S47J::Set(O, TEXT("pSeenNight"), S.LastSeen.Night); }
		// N-65: the last field record, the one typed back, the week's sheet (all optional: an older save has none)
		if (S.NoteClock >= 0) { S47J::Set(O, TEXT("nTitle"), S.NoteTitle); S47J::Set(O, TEXT("nText"), S.NoteText); S47J::Set(O, TEXT("nClock"), S.NoteClock); }
		if (S.NotePrintedClock >= 0) S47J::Set(O, TEXT("nPrinted"), S.NotePrintedClock);
		if (S.NotesWeek) S47J::Set(O, TEXT("nWeek"), S.NotesWeek);
		if (S.bNotesSheet) { S47J::Set(O, TEXT("nSheet"), true); S47J::Set(O, TEXT("nSheetNight"), S.NotesSheetNight); S47J::Set(O, TEXT("nSheetClock"), S.NotesSheetClock); S47J::Set(O, TEXT("nNext"), S.NotesNext); S47J::Set(O, TEXT("nSTitle"), S.NotesSheetTitle); S47J::Set(O, TEXT("nSBody"), S.NotesSheetBody); }
	}
	S47DreadPrinter::FState PrinterLoadState(const S47J::FObj& O, double& OutAhead, bool& bOutHadSeen)
	{
		S47DreadPrinter::FState S; OutAhead = -1; bOutHadSeen = false;
		if (!O.IsValid()) return S;
		const TArray<double> Nights = S47J::Nums(O, TEXT("pNight")), Clocks = S47J::Nums(O, TEXT("pClock"));
		const TArray<FString> Tags = S47J::Strs(O, TEXT("pTag"));
		for (int32 I = 0; I < FMath::Min3(Nights.Num(), Clocks.Num(), Tags.Num()); ++I)
		{
			if (!FMath::IsFinite(Clocks[I]) || Clocks[I] < 0) continue;
			S47DreadPrinter::FEntry E; E.Night = FMath::Clamp(int32(Nights[I]), 0, 36500); E.Clock = Clocks[I]; E.Tag = Tags[I].Left(40);
			S.Log.Add(E);
		}
		bOutHadSeen = S47J::Has(O, TEXT("pSeen"));
		S.Seen = FMath::Max(0, S47J::Int(O, TEXT("pSeen")));
		S.Printed = S47J::Int(O, TEXT("pPrinted")) & 3;
		S.bSheet = S47J::Bool(O, TEXT("pSheet"));
		S.SheetNight = S47J::Int(O, TEXT("pSheetNight"));
		S.SheetClock = S47J::Num(O, TEXT("pSheetClock"));
		if (S47J::Has(O, TEXT("pSeenClock")) && FMath::IsFinite(S47J::Num(O, TEXT("pSeenClock"))) && S47J::Num(O, TEXT("pSeenClock")) >= 0)
		{ S.LastSeen.Tag = S47J::Str(O, TEXT("pSeenTag")).Left(40); S.LastSeen.Clock = S47J::Num(O, TEXT("pSeenClock")); S.LastSeen.Night = FMath::Clamp(S47J::Int(O, TEXT("pSeenNight")), 0, 36500); }
		OutAhead = S47J::Has(O, TEXT("pAhead")) ? S47J::Num(O, TEXT("pAhead"), -1) : -1;
		if (S47J::Has(O, TEXT("nClock")) && FMath::IsFinite(S47J::Num(O, TEXT("nClock"))) && S47J::Num(O, TEXT("nClock")) >= 0)
		{ S.NoteTitle = S47J::Str(O, TEXT("nTitle")).Left(200); S.NoteText = S47J::Str(O, TEXT("nText")).Left(600); S.NoteClock = S47J::Num(O, TEXT("nClock")); }
		S.NotePrintedClock = S47J::Has(O, TEXT("nPrinted")) && FMath::IsFinite(S47J::Num(O, TEXT("nPrinted"))) ? S47J::Num(O, TEXT("nPrinted")) : -1;
		S.NotesWeek = FMath::Clamp(S47J::Int(O, TEXT("nWeek")), 0, 9);
		S.bNotesSheet = S47J::Bool(O, TEXT("nSheet"));
		S.NotesSheetNight = FMath::Clamp(S47J::Int(O, TEXT("nSheetNight")), 0, 36500);
		S.NotesSheetClock = FMath::IsFinite(S47J::Num(O, TEXT("nSheetClock"))) ? S47J::Num(O, TEXT("nSheetClock")) : 0;
		S.NotesNext = S47J::Str(O, TEXT("nNext")).Left(80);
		S.NotesSheetTitle = S47J::Has(O, TEXT("nSTitle")) ? S47J::Str(O, TEXT("nSTitle")).Left(200) : S.NoteTitle;
		S.NotesSheetBody = S47J::Has(O, TEXT("nSBody")) ? S47J::Str(O, TEXT("nSBody")).Left(600) : S.NoteText;
		return S;
	}
	FS47FreeformSession* PrinterSession(US47Main* M)
	{
		FS47FreeformSession* F = M && M->IsFreeform() ? M->Freeform.Get() : nullptr;
		return F && F->Active() && !F->InTutorial() ? F : nullptr;
	}
	FVector PrinterSpot(US47Main* M)
	{
		if (!M || !IsValid(M->Web.Get())) return FVector::ZeroVector;
		FVector P = M->Web->Obj(TEXT("room.objs.printer")).WorldPosition(); P.Y = 0.95;
		return P;
	}
	FS47Doc PrinterSheetDoc(US47Main* M)
	{
		FS47Doc D;
		const S47DreadPrinter::FState& S = GPrinterState;
		FS47FreeformSession* F = PrinterSession(M);
		const FDateTime Day1 = F ? F->DateOfDay(1) : S47Game::GameDate(true, 1, 0);
		TArray<S47DreadPrinter::FEntry> Upto;
		for (const S47DreadPrinter::FEntry& E : S.Log) if (E.Clock <= S.SheetClock + 1) Upto.Add(E);
		Upto = S47DreadPrinter::WithSeen(Upto, S.LastSeen, S.SheetClock + 1, S47Tension::FinaleReadsOn());
		Upto = S47DreadPrinter::WithSubject(Upto, S47UfoTropes::Studies(), S.SheetClock + 1, S47DreadPrinter::SubjectOn()); // N-77
		const bool bAheadSubject = S47DreadPrinter::SubjectAhead(S47DreadPrinter::SubjectOn(), S47UfoTropes::YouStageNow()), bSkip47 = S47DreadPrinter::SubjectOn();
		const bool bAhead = S.SheetNight >= S47DreadPrinter::LastNight && GPrinterAheadAt >= 0;
		D.Id = FString::Printf(TEXT("dread-month-%d"), S.SheetNight);
		D.Title = TEXT("Direction solve exceptions");
		D.Kind = TEXT("printout");
		D.Page = S47HiveMark::On() ? S47DreadPrinter::MarkedSheet(Upto, Day1, bAhead, GPrinterAheadAt, [](int32 Night) { return S47HiveMark::ShownTonight(Night) != 0; }, bAheadSubject, bSkip47)
			: S47DreadPrinter::SheetText(S47DreadPrinter::Rows(Upto, Day1, bAhead, GPrinterAheadAt, bAheadSubject, bSkip47), bSkip47);
		D.Transcript = TEXT("Fan-fold paper, still warm, torn off below the perforation.");
		return D;
	}
	// N-65 (s47.dread.PrinterNotes): the game's half, below
	void NotesStep(US47Main* M, FS47FreeformSession* F);
	bool NotesTear(US47Main* M);
}


bool S47DreadPrinter::On() { return S47DreadPrinterLocal::CvPrinterMonth.GetValueOnGameThread() != 0; }
S47DreadPrinter::FState& S47DreadPrinter::Live() { return S47DreadPrinterLocal::GPrinterState; }

FString S47DreadPrinter::TagOf(FName Beat)
{
	using namespace S47DreadPrinterLocal;
	static const TMap<FName, const TCHAR*> Words = {
		{ FName(TEXT("WrongCall")), TEXT("PHONE LINE 1") }, { FName(TEXT("GapTape")), TEXT("REEL DECK") }, { FName(TEXT("ArrayFaces")), TEXT("ARRAY AZ") },
		{ FName(TEXT("QuietGap")), TEXT("STATION CLOCK") }, { FName(TEXT("NightOperator")), TEXT("CONSOLE 1") }, { FName(TEXT("LightsFail")), TEXT("LINE POWER") },
		{ FName(TEXT("EmptyChair")), TEXT("FRAME +1") }, { FName(TEXT("WalkieEcho")), TEXT("WALKIE CH 4") }, { FName(TEXT("TruckPulse")), TEXT("VEHICLE 2") },
		{ FName(TEXT("FalseRelief")), TEXT("AMBIENT LOOP") }, { FName(TEXT("AheadNote")), TEXT("NOTEBOOK") }, { FName(TEXT("NearGap")), TEXT("OPS CLOCK") }, { FName(TEXT("LampsDie")), TEXT("YARD LIGHTING") },
		{ FName(TEXT("Blink")), TEXT("OPS CLOCK") }, // BLACK-MOMENT-20261204
		{ FName(TEXT("MarkMoved")), TEXT("MAP TABLE") }, // N-34 s47.dread.MarkMoved
		{ FName(TEXT("SleepTape")), TEXT("HALL RECORDER") }, // SLEEP-TAPE-20261205 (N-35)
		{ FName(TEXT("PlaceGap")), TEXT("OPS CLOCK") }, // N-83 s47.dread.PlaceGap
		// N-91 (s47.body.Budget): the body's told beats are the ledger's too, but never the printer's (Observe passes them by)
		{ FName(TEXT("BodyWake")), TEXT("OPERATOR") }, { FName(TEXT("BodyWalk")), TEXT("OPERATOR") }, { FName(TEXT("BodyHair")), TEXT("OPERATOR") },
		{ FName(TEXT("BodyNose")), TEXT("OPERATOR") }, { FName(TEXT("BodyWatch")), TEXT("OPERATOR") }, { FName(TEXT("BodySleep")), TEXT("OPERATOR") },
		{ FName(TEXT("BodyGlimpse")), TEXT("OPERATOR") },
	};
	const TCHAR* const* W = Words.Find(Beat);
	return W ? FString(*W) : FString(TEXT("UNLOGGED"));
}

double S47DreadPrinter::GuessClock(int32 Seed, int32 Night, int32 I)
{
	using namespace S47DreadPrinterLocal;
	const double R = PrinterUnit(HashCombine(HashCombine(GetTypeHash(Seed), GetTypeHash(Night)), GetTypeHash(I * 7919 + 0x50524E54)));
	return double(FMath::Max(1, Night) - 1) * PrinterDay + 22 * 3600.0 + FMath::FloorToDouble(R * (5 * 3600.0 + 40 * 60.0));
}

FString S47DreadPrinter::DateText(const FDateTime& D)
{
	using namespace S47DreadPrinterLocal;
	return FString::Printf(TEXT("%02d-%s-%02d"), D.GetDay(), PrinterMon[FMath::Clamp(D.GetMonth(), 1, 12) - 1], D.GetYear() % 100);
}

FString S47DreadPrinter::ClockText(double SecOfDay)
{
	using namespace S47DreadPrinterLocal;
	const int32 S = FMath::Clamp(int32(FMath::FloorToDouble(FMath::IsFinite(SecOfDay) ? SecOfDay : 0.0)), 0, int32(PrinterDay) - 1);
	return FString::Printf(TEXT("%02d:%02d:%02d"), S / 3600, (S / 60) % 60, S % 60);
}

TArray<FString> S47DreadPrinter::Rows(const TArray<FEntry>& Log, const FDateTime& Day1, bool bAhead, double AheadClock, bool bAheadSubject, bool bSkip47)
{
	using namespace S47DreadPrinterLocal;
	TArray<FEntry> L = Log;
	L.RemoveAll([](const FEntry& E) { return !FMath::IsFinite(E.Clock) || E.Clock < 0; });
	L.StableSort([](const FEntry& A, const FEntry& B) { return A.Clock < B.Clock; });
	const auto When = [&Day1](double Clock, bool bNo47 = false)
	{
		const double Days = FMath::FloorToDouble(Clock / PrinterDay);
		return DateText(Day1 + FTimespan::FromDays(FMath::Clamp(Days, 0.0, 36500.0))) + TEXT("  ") + (bNo47 ? ClockText48(Clock - Days * PrinterDay) : ClockText(Clock - Days * PrinterDay));
	};
	TArray<FString> Out;
	const int32 N = L.Num();
	for (int32 I = 0; I < N; ++I)
	{
		// the range closes row by row: -38 at the first, toward -1 at the last
		const int32 Range = FMath::Max(1, FMath::RoundToInt(38.0 * double(N - I) / double(N)));
		// N-77 (review): with s47.dread.PrinterSubject every row's clock is 47-free (the ledger's INPUT ERROR and the OBSERVED row too);
		// a study row always is (it only comes with the switch)
		const FString At = When(L[I].Clock, bSkip47 || L[I].bSubject);
		if (L[I].bSubject) Out.Add(FString::Printf(TEXT("%s  %3d LY   SUBJECT      %s"), *At, -Range, *L[I].Tag)); // N-77: 13 wide, so a marked row stays within 70
		else Out.Add(FString::Printf(TEXT("%s  %3d LY   INPUT ERROR   %s"), *At, -Range, *L[I].Tag));
	}
	if (bAhead && FMath::IsFinite(AheadClock) && AheadClock >= 0) Out.Add(FString::Printf(TEXT("%s   -0 LY   %s"), *When(AheadClock, bSkip47), bAheadSubject ? TEXT("SUBJECT") : TEXT("UNCLASSIFIED")));
	return Out;
}

FString S47DreadPrinter::MarkedSheet(const TArray<FEntry>& Log, const FDateTime& Day1, bool bAhead, double AheadClock, TFunctionRef<bool(int32)> Shown, bool bAheadSubject, bool bSkip47)
{
	TArray<FEntry> L = Log;
	L.RemoveAll([](const FEntry& E) { return !FMath::IsFinite(E.Clock) || E.Clock < 0; });
	L.StableSort([](const FEntry& A, const FEntry& B) { return A.Clock < B.Clock; });
	TArray<FString> R = Rows(L, Day1, bAhead, AheadClock, bAheadSubject, bSkip47);
	const FString Blank = TEXT("          ");
	for (int32 I = 0; I < R.Num(); ++I)
	{
		if (I < L.Num())
		{
			const int32 N = L[I].Night;
			if (!L[I].bSubject) R[I].ReplaceInline(TEXT("INPUT ERROR"), N >= 22 ? TEXT("--------   ") : N >= 15 ? TEXT("           ") : TEXT("INPUT ERROR"));
			R[I] = (Shown(N) ? FString(TEXT(".         ")) : Blank) + R[I];
		}
		else R[I] = S47HiveMark::Text(S47HiveMark::EStage::Complete).RightPad(10) + R[I];
	}
	FString Page = SheetText(R, bSkip47);
	Page.ReplaceInline(TEXT("\nDATE       TIME"), *(TEXT("\n") + Blank + TEXT("DATE       TIME")));
	return Page;
}

TArray<S47DreadPrinter::FEntry> S47DreadPrinter::WithSeen(const TArray<FEntry>& Log, const FEntry& LastSeen, double UpTo, bool bOn)
{
	TArray<FEntry> Out = Log;
	if (!bOn || LastSeen.Tag.IsEmpty() || !FMath::IsFinite(LastSeen.Clock) || LastSeen.Clock < 0 || LastSeen.Clock > UpTo) return Out;
	FEntry E = LastSeen; E.Tag = LastSeen.Tag + TEXT("  OBSERVED");
	Out.Add(E);
	return Out;
}

FString S47DreadPrinter::SeenTagOfGaze(const FString& Kind)
{
	if (Kind == TEXT("figure") || Kind == TEXT("cryptid")) return TEXT("FRAME +1");
	if (Kind == TEXT("moved")) return TEXT("CONSOLE 1");
	if (Kind == TEXT("door") || Kind == TEXT("set") || Kind == TEXT("lamp")) return TEXT("YARD LIGHTING");
	if (Kind == TEXT("heard")) return TEXT("AUDIO 1");
	return TEXT("HORIZON 1"); // lights over the farm, place lights, the Peak
}

FString S47DreadPrinter::SheetText(const TArray<FString>& Rows, bool bSkip47)
{
	using namespace S47DreadPrinterLocal;
	const int32 N = Rows.Num();
	return FString::Printf(TEXT("SARO RX/DSP\nDIRECTION SOLVE - EXCEPTIONS\nOPERATOR  CONSOLE 1\n\nDATE       TIME      RANGE    CLASS\n%s\n\n%d entries."),
		*FString::Join(Rows, TEXT("\n")), bSkip47 && N % 100 == 47 ? N + 1 : N); // N-77 (review): with s47.dread.PrinterSubject a count of 47 prints 48
}

bool S47DreadPrinter::PrintMay(bool bOn, int32 Night, double Hour, int32 Printed, bool bAtPrinter, bool bPower)
{
	using namespace S47DreadPrinterLocal;
	if (!bOn || Night < FirstNight || Night > LastNight || !FMath::IsFinite(Hour) || Hour < FromHour) return false;
	return !(Printed & (1 << (Night - FirstNight))) && bAtPrinter && bPower;
}

void S47DreadPrinter::Observe(FState& S, TConstArrayView<int32> DoneNights, TConstArrayView<FName> DoneBeats, double Now, bool bGuess, int32 Seed)
{
	using namespace S47DreadPrinterLocal;
	const int32 N = FMath::Min(DoneNights.Num(), DoneBeats.Num());
	if (N < S.Seen) { S.Seen = N; return; } // the ledger began again (a new game): nothing of its old rows is ours
	for (int32 I = S.Seen; I < N; ++I)
	{
		if (S47Dread30::IsBodyRow(DoneBeats[I])) continue; // N-91: the body's beats are not the station's exceptions
		FEntry E; E.Night = DoneNights[I]; E.Tag = TagOf(DoneBeats[I]);
		E.Clock = bGuess ? GuessClock(Seed, E.Night, I) : Now;
		S.Log.Add(E);
	}
	S.Seen = N;
}

void S47DreadPrinter::Note(US47Main* M, const TCHAR* Tag)
{
	using namespace S47DreadPrinterLocal;
	FS47FreeformSession* F = PrinterSession(M);
	if (!On() || !F || !Tag) return;
	FEntry E; E.Clock = F->Clock(); E.Night = FS47FreeformSession::NightOf(E.Clock); E.Tag = Tag;
	GPrinterState.Log.Add(E);
}

void S47DreadPrinter::NoteSeen(US47Main* M, const TCHAR* Tag)
{
	using namespace S47DreadPrinterLocal;
	FS47FreeformSession* F = PrinterSession(M);
	if (!On() || !F || !Tag) return;
	FEntry& L = GPrinterState.LastSeen;
	L.Clock = F->Clock(); L.Night = FS47FreeformSession::NightOf(L.Clock); L.Tag = Tag;
}

void S47DreadPrinter::Step(US47Main* M, double Dt)
{
	using namespace S47DreadPrinterLocal;
	FS47FreeformSession* F = PrinterSession(M);
	if (!F) return;
	NotesStep(M, F); // N-65: its own switch (s47.dread.PrinterNotes)
	if (!On()) return;
	FState& S = GPrinterState;
	// N-10: a watched thing the gaze check judged seen since last time is the last thing the player saw
	{
		const TArray<S47Gaze::FRecord>& Rs = S47Gaze::Records();
		for (int32 I = Rs.Num() - 1; I >= 0; --I)
			if (Rs[I].Verdict == S47Gaze::EVerdict::Seen && Rs[I].EndedAt > GLastGazeEnd)
			{
				GLastGazeEnd = Rs[I].EndedAt;
				NoteSeen(M, *SeenTagOfGaze(Rs[I].Kind));
				break;
			}
	}
	{
		const S47Dread30::FLedger& L = S47Dread30::Live(); // read only
		if (L.Done.Num() != S.Seen)
		{
			TArray<int32> Nights; TArray<FName> Beats;
			for (const S47Dread30::FDone& D : L.Done) { Nights.Add(D.Night); Beats.Add(D.Beat); }
			Observe(S, Nights, Beats, F->Clock(), false, F->Seed());
		}
	}
	const double Clock = F->Clock();
	const int32 Night = FS47FreeformSession::NightOf(Clock);
	const double Hour = FS47Happenings::NightHour(Clock);
	if (Night < FirstNight || Hour < FromHour || !M->Story || !M->Player || !M->World || !IsValid(M->Web.Get())) return;
	const FVector Printer = PrinterSpot(M);
	const bool bAt = M->Web->Area() == TEXT("saro") && !M->World->bDriving && M->World->Indoors(M->Player->Pos) && !M->ModalOpen() && !M->bPausedByMenu
		&& !Printer.IsNearlyZero() && FVector2D::Distance(FVector2D(M->Player->Pos.X, M->Player->Pos.Z), FVector2D(Printer.X, Printer.Z)) <= NearPrinterM;
	if (!PrintMay(true, Night, Hour, S.Printed, bAt, !M->Story->bDark)) return;
	S.Printed |= 1 << (Night - FirstNight);
	S.bSheet = true; S.SheetNight = Night; S.SheetClock = Clock;
	if (Night >= LastNight) GPrinterAheadAt = Clock + 47 * 60.0; // (the clock it prints is 48 with s47.dread.PrinterSubject)
	if (M->Audio) { FS47Sound P; P.Gain = 0.7f; P.At = Printer; M->Audio->Sfx(TEXT("printer"), P); }
	M->Story->ConsoleLog(TEXT("PRINTER  OUT 1 PAGE"), FMath::Fmod(Clock, PrinterDay));
	const int32 NSubject = SubjectEntries(S47UfoTropes::Studies(), Clock + 1, SubjectOn()).Num(); // N-77
	if (NSubject > 0) { UE_LOG(LogS47DreadPrinter, Display, TEXT("S47: dread printer: night %d, the printer ran by itself: %d rows of the month, %d of them the operator%s"), Night, S.Log.Num() + NSubject, NSubject, Night >= LastNight ? TEXT(" and one ahead") : TEXT("")); }
	else { UE_LOG(LogS47DreadPrinter, Display, TEXT("S47: dread printer: night %d, the printer ran by itself: %d rows of the month%s"), Night, S.Log.Num(), Night >= LastNight ? TEXT(" and one ahead") : TEXT("")); }
	M->RequestAutosave();
}

TArray<FString> S47DreadPrinter::ExceptionRows(US47Main* M)
{
	using namespace S47DreadPrinterLocal;
	if (!On() || !GPrinterState.Printed) return {};
	FS47FreeformSession* F = PrinterSession(M);
	const double Upto = GPrinterState.SheetClock + 1;
	TArray<FEntry> L; for (const FEntry& E : GPrinterState.Log) if (E.Clock <= Upto) L.Add(E);
	L = WithSeen(L, GPrinterState.LastSeen, Upto, S47Tension::FinaleReadsOn());
	L = WithSubject(L, S47UfoTropes::Studies(), Upto, SubjectOn()); // N-77
	return Rows(L, F ? F->DateOfDay(1) : S47Game::GameDate(true, 1, 0), GPrinterAheadAt >= 0, GPrinterAheadAt, SubjectAhead(SubjectOn(), S47UfoTropes::YouStageNow()), SubjectOn());
}

FString S47DreadPrinter::Label()
{
	const FState& S = S47DreadPrinterLocal::GPrinterState;
	return (On() && S.bSheet) || (NotesOn() && S.bNotesSheet) ? FString(TEXT("Tear off the printout")) : FString(); // N-65: the notes' sheet too
}

bool S47DreadPrinter::Tear(US47Main* M)
{
	using namespace S47DreadPrinterLocal;
	if (!M || !M->UI || !M->Story) return false;
	if (!(On() && GPrinterState.bSheet)) return NotesTear(M); // N-65: the month's sheet first, then the notes' sheet
	if (!On() || !GPrinterState.bSheet) return false;
	const FS47Doc D = PrinterSheetDoc(M);
	GPrinterState.bSheet = false;
	if (M->Audio) { FS47Sound O; O.Gain = 0.35f; O.Rate = 1.6f; O.At = PrinterSpot(M); M->Audio->Sfx(TEXT("thudSoft"), O); }
	M->Story->AddDoc(D);
	M->UI->Document(D);
	S47Rumble::Pulse(M, .2f, .15f, S47Rumble::Tick); // the sheet torn off
	UE_LOG(LogS47DreadPrinter, Display, TEXT("S47: dread printer: the sheet of night %d torn off and read"), GPrinterState.SheetNight);
	M->RequestAutosave();
	return true;
}

void S47DreadPrinter::Save(S47J::FObj& Into)
{
	using namespace S47DreadPrinterLocal;
	if (!Into.IsValid()) return;
	if (GPrinterState.Log.IsEmpty() && GPrinterState.Seen == 0 && !GPrinterState.Printed && !GPrinterState.bSheet && GPrinterState.LastSeen.Clock < 0
		&& GPrinterState.NoteClock < 0 && GPrinterState.NotePrintedClock < 0 && !GPrinterState.NotesWeek && !GPrinterState.bNotesSheet) return;
	PrinterSaveState(GPrinterState, GPrinterAheadAt, Into);
}

void S47DreadPrinter::Load(const S47J::FObj& From, int32 Seed)
{
	using namespace S47DreadPrinterLocal;
	bool bHadSeen = false;
	GPrinterState = PrinterLoadState(From, GPrinterAheadAt, bHadSeen);
	if (!bHadSeen) GPrinterState.Seen = 0;
	// N-10: the gaze records of an earlier session are not new: take the newest as already read
	GLastGazeEnd = -1;
	for (const S47Gaze::FRecord& R : S47Gaze::Records()) GLastGazeEnd = FMath::Max(GLastGazeEnd, R.EndedAt);
	// what the ledger has that this never saw (an older save, or the switch was off): its rows at a time drawn from the seed
	const S47Dread30::FLedger& L = S47Dread30::Live();
	TArray<int32> Nights; TArray<FName> Beats;
	for (const S47Dread30::FDone& D : L.Done) { Nights.Add(D.Night); Beats.Add(D.Beat); }
	if (On()) Observe(GPrinterState, Nights, Beats, 0, true, Seed);
}

bool S47DreadPrinter::SelfTest(TArray<FString>& Lines)
{
	using namespace S47DreadPrinterLocal;
	bool bOk = true;
	const auto Check = [&](bool bPass, const FString& Why) { Lines.Add(FString::Printf(TEXT("%s dread printer: %s"), bPass ? TEXT("ok") : TEXT("FAIL"), *Why)); bOk &= bPass; };
	Check(On(), TEXT("s47.dread.PrinterMonth is 1 as shipped"));
	Check(TagOf(FName(TEXT("WrongCall"))) == TEXT("PHONE LINE 1") && TagOf(FName(TEXT("NightOperator"))) == TEXT("CONSOLE 1") && TagOf(FName(TEXT("Nope"))) == TEXT("UNLOGGED"),
		TEXT("each beat has the machine's word, an unknown one UNLOGGED"));
	{
		bool bAll = true;
		for (const S47Dread30::FDef& D : S47Dread30::Defs()) bAll &= TagOf(FName(D.Beat)) != TEXT("UNLOGGED");
		Check(bAll, TEXT("every beat the ledger knows has a word"));
	}
	Check(DateText(FDateTime(1986, 11, 9)) == TEXT("09-NOV-86") && ClockText(23 * 3600 + 14 * 60 + 8) == TEXT("23:14:08") && ClockText(-5) == TEXT("00:00:00"),
		TEXT("the date and the time as the predecessors' rows have them (09-NOV-86, 23:14:08)"));
	{
		bool bIn = true;
		for (int32 N = 1; N <= 30; ++N) for (int32 I = 0; I < 6; ++I)
		{
			const double C = GuessClock(1986, N, I), Base = (N - 1) * PrinterDay;
			bIn &= C >= Base + 22 * 3600.0 && C <= Base + 27 * 3600.0 + 40 * 60.0 && C == GuessClock(1986, N, I);
		}
		Check(bIn, TEXT("a row without a kept time: 22:00 to 03:40 of its own night, the same every time"));
	}
	{
		const FDateTime Day1(1986, 11, 1);
		TArray<FEntry> L;
		FEntry A; A.Night = 9; A.Clock = 8 * PrinterDay + 23 * 3600.0 + 14 * 60 + 8; A.Tag = TEXT("PHONE LINE 1");
		FEntry B; B.Night = 3; B.Clock = 2 * PrinterDay + 22 * 3600.0 + 5 * 60; B.Tag = TEXT("PHONE LINE 1");
		FEntry C; C.Night = 15; C.Clock = 15 * PrinterDay + 2 * 3600.0 + 10 * 60 + 44; C.Tag = TEXT("CONSOLE 1"); // night 15, after midnight
		L = { A, B, C };
		const TArray<FString> R = Rows(L, Day1, false, 0);
		Check(R.Num() == 3 && R[0] == TEXT("03-NOV-86  22:05:00  -38 LY   INPUT ERROR   PHONE LINE 1") && R[1].StartsWith(TEXT("09-NOV-86  23:14:08  -25 LY"))
			&& R[2] == TEXT("16-NOV-86  02:10:44  -13 LY   INPUT ERROR   CONSOLE 1"),
			FString::Printf(TEXT("the month in the clock's order, the date past midnight the next day's, the range closing (%s | %s | %s)"), R.Num() > 0 ? *R[0] : TEXT(""), R.Num() > 1 ? *R[1] : TEXT(""), R.Num() > 2 ? *R[2] : TEXT("")));
		const TArray<FString> R2 = Rows(L, Day1, true, 29 * PrinterDay + 1 * 3600.0 + 3 * 60);
		Check(R2.Num() == 4 && R2[3] == TEXT("30-NOV-86  01:03:00   -0 LY   UNCLASSIFIED"), FString::Printf(TEXT("night 30: one row more, ahead, -0 LY UNCLASSIFIED (%s)"), R2.Num() > 3 ? *R2[3] : TEXT("")));
		const FString Sheet = SheetText(R);
		Check(Sheet.Contains(TEXT("DATE       TIME      RANGE    CLASS\n03-NOV-86")) && Sheet.EndsWith(TEXT("3 entries.")), TEXT("the sheet: the exceptions page's header, the rows, the count"));
		Check(SheetText(Rows(TArray<FEntry>(), Day1, false, 0)).EndsWith(TEXT("0 entries.")), TEXT("an empty month prints an empty page"));
		// HIVE-MARK-20261203 (W5): the margin's dots by the nights the mark was shown, the class by the week, the last row's four
		const FString Marked = MarkedSheet(L, Day1, true, 29 * PrinterDay + 1 * 3600.0 + 3 * 60, [](int32 Night) { return Night == 9 || Night == 15; });
		Check(Marked.Contains(TEXT("\n          03-NOV-86  22:05:00  -38 LY   INPUT ERROR   PHONE LINE 1")) && Marked.Contains(TEXT("\n.         09-NOV-86  23:14:08"))
			&& Marked.Contains(TEXT("\n.         16-NOV-86  02:10:44  -13 LY                 CONSOLE 1")) && Marked.Contains(TEXT("\n.  .  . . 30-NOV-86  01:03:00   -0 LY   UNCLASSIFIED"))
			&& Marked.Contains(TEXT("\n          DATE       TIME")) && !Marked.Contains(TEXT("47 ")),
			TEXT("the marked sheet: a dot in the margin by the nights the mark was shown, the class blank in week 3, the last row ahead with all four"));
		bool bClean = true;
		for (const FString& Row : R2) { const FString Lo = Row.ToLower(); for (const TCHAR* W : { TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("dale") }) bClean &= !Lo.Contains(W); }
		Check(bClean, TEXT("no banned word on the sheet"));
	}
	Check(!PrintMay(true, 28, 23, 0, true, true) && !PrintMay(true, 29, 21.5, 0, true, true) && PrintMay(true, 29, 22.5, 0, true, true) && !PrintMay(true, 29, 23, 1, true, true)
		&& PrintMay(true, 30, 26, 1, true, true) && !PrintMay(true, 30, 26, 3, true, true) && !PrintMay(true, 29, 23, 0, false, true) && !PrintMay(true, 29, 23, 0, true, false)
		&& !PrintMay(false, 29, 23, 0, true, true) && !PrintMay(true, 31, 23, 0, true, true),
		TEXT("prints on nights 29 and 30 only, from 22:00, once a night, at the printer, with power; never with the switch off"));
	{
		FState S;
		const TArray<int32> N3 = { 3, 9, 12 }; const TArray<FName> B3 = { FName(TEXT("WrongCall")), FName(TEXT("WrongCall")), FName(TEXT("WalkieEcho")) };
		Observe(S, TConstArrayView<int32>(N3.GetData(), 2), TConstArrayView<FName>(B3.GetData(), 2), 0, true, 7);
		const bool bGuessed = S.Log.Num() == 2 && S.Seen == 2 && S.Log[0].Clock == GuessClock(7, 3, 0);
		Observe(S, N3, B3, 11 * PrinterDay + 23 * 3600.0, false, 7);
		const bool bNow = S.Log.Num() == 3 && S.Log[2].Clock == 11 * PrinterDay + 23 * 3600.0 && S.Log[2].Tag == TEXT("WALKIE CH 4");
		Observe(S, N3, B3, 12 * PrinterDay, false, 7);
		const bool bOnce = S.Log.Num() == 3;
		Observe(S, TConstArrayView<int32>(), TConstArrayView<FName>(), 12 * PrinterDay, false, 7);
		Check(bGuessed && bNow && bOnce && S.Seen == 0 && S.Log.Num() == 3, TEXT("the ledger's rows logged once each: an older save's at a drawn time, a new one at its minute; a ledger begun again is not ours"));
		S.Printed = 1; S.bSheet = true; S.SheetNight = 29; S.SheetClock = 28 * PrinterDay + 23 * 3600.0;
		const S47J::FObj O = S47J::New(); PrinterSaveState(S, 29 * PrinterDay + 1 * 3600.0, O);
		double Ahead = -1; bool bSeen = false;
		const FState Back = PrinterLoadState(S47J::Read(S47J::Write(O)), Ahead, bSeen);
		bool bSame = Back.Log.Num() == S.Log.Num() && bSeen && Back.Seen == S.Seen && Back.Printed == 1 && Back.bSheet && Back.SheetNight == 29 && Back.SheetClock == S.SheetClock && Ahead == 29 * PrinterDay + 1 * 3600.0;
		for (int32 I = 0; bSame && I < S.Log.Num(); ++I) bSame &= Back.Log[I].Clock == S.Log[I].Clock && Back.Log[I].Tag == S.Log[I].Tag && Back.Log[I].Night == S.Log[I].Night;
		double Ahead2 = 0; bool bSeen2 = true;
		const FState None = PrinterLoadState(S47J::FObj(), Ahead2, bSeen2);
		Check(bSame && None.Log.IsEmpty() && !bSeen2 && Ahead2 < 0 && !None.bSheet, TEXT("saved and loaded the same; an older save (no object) starts empty"));
	}
	{
		// N-10: the last thing the player saw as a row of its own (after the ledger's rows, at the minute it was seen), only with the switch on and when it falls within the sheet
		TArray<FEntry> Lg; FEntry A; A.Night = 3; A.Clock = 2 * PrinterDay + 23 * 3600.; A.Tag = TEXT("ARRAY AZ"); Lg.Add(A);
		FEntry Sn; Sn.Night = 4; Sn.Clock = 3 * PrinterDay + 23.5 * 3600.; Sn.Tag = TEXT("HORIZON 1");
		const FDateTime D1(1986, 11, 9);
		const TArray<FEntry> W = WithSeen(Lg, Sn, Sn.Clock + 1, true);
		const TArray<FString> R = Rows(W, D1, false, -1);
		FEntry None; None.Clock = -1;
		Check(W.Num() == 2 && R.Num() == 2 && R[1].Contains(TEXT("HORIZON 1  OBSERVED")) && WithSeen(Lg, Sn, Sn.Clock + 1, false).Num() == 1 && WithSeen(Lg, Sn, Sn.Clock - 10, true).Num() == 1 && WithSeen(Lg, None, 1e9, true).Num() == 1,
			TEXT("FINALE READS: the sheet gets one row for the last thing the player saw; none with the switch off, before it, or when nothing was seen"));
		FState St; St.LastSeen = Sn; St.LastSeen.Night = 4;
		S47J::FObj O = S47J::New(); PrinterSaveState(St, -1, O);
		double Ah = 0; bool bH = false; const FState Back = PrinterLoadState(S47J::Read(S47J::Write(O)), Ah, bH);
		Check(Back.LastSeen.Tag == TEXT("HORIZON 1") && FMath::IsNearlyEqual(Back.LastSeen.Clock, Sn.Clock) && Back.LastSeen.Night == 4 && FState().LastSeen.Clock < 0 && SeenTagOfGaze(TEXT("figure")) == TEXT("FRAME +1") && SeenTagOfGaze(TEXT("heard")) == TEXT("AUDIO 1"),
			TEXT("FINALE READS: the last seen thing is saved and loaded"));
	}
	return bOk;
}


// ---------------------------------------------------------------- N-65: the printer types back your own notes (see the header)
bool S47DreadPrinter::NotesOn() { return S47DreadPrinterLocal::CvPrinterNotes.GetValueOnGameThread() != 0; }

int32 S47DreadPrinter::NotesWeekOf(int32 Night) { return (FMath::Max(1, Night) - 1) / 7 + 1; }

bool S47DreadPrinter::NotesSheetDue(bool bOn, int32 Night, int32 LastWeekPrinted, bool bNewRecord)
{
	return bOn && bNewRecord && Night >= NotesFirstNight && Night < FirstNight && NotesWeekOf(Night) != LastWeekPrinted;
}

FString S47DreadPrinter::CleanCopy(const FString& Text)
{
	FString T = Text.ToUpper();
	T.ReplaceInline(TEXT("\r"), TEXT(""));
	for (int32 Pass = 0; Pass < 64; ++Pass)
	{
		FString Which;
		if (S47ChurchCase::WordsClean(T, &Which)) return T;
		if (Which == TEXT("47")) { T.ReplaceInline(TEXT("47"), TEXT("46")); continue; } // as the OPS mark does: never a 47 on paper
		const FString W = Which.ToUpper();
		const int32 N = W.Len();
		if (N <= 0) break;
		const auto Strike = [&T](int32 From, int32 To) { for (int32 I = FMath::Max(0, From); I < FMath::Min(To, T.Len()); ++I) T[I] = TEXT('-'); };
		bool bAny = false;
		// a banned whole word: struck out where it stands alone ("dale", not "dalesman")
		for (int32 At = T.Find(W, ESearchCase::CaseSensitive); At != INDEX_NONE; At = T.Find(W, ESearchCase::CaseSensitive, ESearchDir::FromStart, At + 1))
			if ((At == 0 || !FChar::IsAlpha(T[At - 1])) && (At + N >= T.Len() || !FChar::IsAlpha(T[At + N]))) { Strike(At, At + N); bAny = true; }
		// a banned part: the whole word around it struck out
		if (!bAny)
			for (int32 At = T.Find(W, ESearchCase::CaseSensitive); At != INDEX_NONE; At = T.Find(W, ESearchCase::CaseSensitive, ESearchDir::FromStart, At + 1))
			{
				int32 From = At, To = At + N;
				while (From > 0 && FChar::IsAlpha(T[From - 1])) --From;
				while (To < T.Len() && FChar::IsAlpha(T[To])) ++To;
				Strike(From, To); bAny = true;
			}
		if (!bAny) break;
	}
	return S47ChurchCase::WordsClean(T) ? T : FString(); // never reached with the list as it is; nothing rather than a banned word
}

FString S47DreadPrinter::FirstSentence(const FString& Text)
{
	FString T = Text.TrimStartAndEnd();
	int32 Stop = INDEX_NONE;
	for (int32 I = 0; I < T.Len() && Stop == INDEX_NONE; ++I)
		if (T[I] == TEXT('\n')) Stop = I;
		else if ((T[I] == TEXT('.') || T[I] == TEXT('?') || T[I] == TEXT('!')) && (I + 1 >= T.Len() || FChar::IsWhitespace(T[I + 1]))) Stop = I + 1;
	if (Stop != INDEX_NONE) T = T.Left(Stop);
	T.TrimStartAndEndInline();
	if (T.Len() > 160)
	{
		const int32 Space = T.Left(160).Find(TEXT(" "), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		T = T.Left(Space > 40 ? Space : 160) + TEXT("...");
	}
	return T;
}

FString S47DreadPrinter::NotesClockText(double SecOfDay)
{
	using namespace S47DreadPrinterLocal;
	int32 S = FMath::Clamp(int32(FMath::FloorToDouble(FMath::IsFinite(SecOfDay) ? SecOfDay : 0.0)), 0, int32(PrinterDay) - 1);
	int32 H = S / 3600, Mi = (S / 60) % 60, Se = S % 60;
	if (Mi == 47) Mi = 46;
	if (Se == 47) Se = 46;
	return FString::Printf(TEXT("%02d:%02d:%02d"), H, Mi, Se);
}

namespace S47DreadPrinterLocal
{
	// the words cut to lines of at most Width (a word longer than that is cut where it must)
	TArray<FString> NotesWrap(const FString& Text, int32 Width)
	{
		TArray<FString> Words, Out;
		Text.ParseIntoArrayWS(Words);
		FString Line;
		for (FString W : Words)
		{
			while (W.Len() > Width) { if (!Line.IsEmpty()) { Out.Add(Line); Line.Reset(); } Out.Add(W.Left(Width)); W.RightChopInline(Width); }
			if (W.IsEmpty()) continue;
			if (Line.IsEmpty()) Line = W;
			else if (Line.Len() + 1 + W.Len() <= Width) Line += TEXT(" ") + W;
			else { Out.Add(Line); Line = W; }
		}
		if (!Line.IsEmpty()) Out.Add(Line);
		return Out;
	}
	constexpr int32 NotesCol = 30, NotesWidth = 40;
}

TArray<FString> S47DreadPrinter::NotesRows(const FString& Title, const FString& Text, double Clock, int32 Night, const FDateTime& Day1, const FString& Next, double SheetClock)
{
	using namespace S47DreadPrinterLocal;
	TArray<FString> Out;
	if (!FMath::IsFinite(Clock) || Clock < 0) return Out;
	const auto Date = [&Day1](double C) { return DateText(Day1 + FTimespan::FromDays(FMath::Clamp(FMath::FloorToDouble(C / PrinterDay), 0.0, 36500.0))); };
	const int32 Range = FMath::Max(1, 7 * (5 - NotesWeekOf(Night))); // week 3: -14 LY, week 4: -7 LY
	const FString Pad = FString::ChrN(NotesCol, TEXT(' '));
	const FString TitleU = CleanCopy(Title.IsEmpty() ? FString(TEXT("Field record")) : Title);
	TArray<FString> Lines = NotesWrap(TitleU, NotesWidth);
	if (Lines.IsEmpty()) Lines.Add(TEXT("FIELD RECORD"));
	const double Day = FMath::FloorToDouble(Clock / PrinterDay);
	for (int32 I = 0; I < Lines.Num(); ++I)
		Out.Add(I == 0 ? FString::Printf(TEXT("%s  %s  %3d LY   %s"), *Date(Clock), *NotesClockText(Clock - Day * PrinterDay), -Range, *Lines[I]) : Pad + Lines[I]);
	// the first sentence, word for word, when it says more than the title does (a field record's title is its first words)
	FString Sentence = CleanCopy(FirstSentence(Text)), Bare = Sentence;
	while (Bare.EndsWith(TEXT(".")) || Bare.EndsWith(TEXT("!")) || Bare.EndsWith(TEXT("?"))) Bare.LeftChopInline(1);
	FString Tail = TitleU;
	if (const int32 Colon = Tail.Find(TEXT(": ")); Colon != INDEX_NONE) Tail.RightChopInline(Colon + 2);
	if (Tail.EndsWith(TEXT("..."))) Tail.LeftChopInline(3); // a title cut short: the sentence is printed whole under it
	if (!Bare.IsEmpty() && !Tail.Contains(Bare, ESearchCase::CaseSensitive))
		for (const FString& L : NotesWrap(Sentence, NotesWidth)) Out.Add(Pad + L);
	if (!Next.IsEmpty())
	{
		const FString NextU = CleanCopy(Next);
		const TArray<FString> NL = NotesWrap(NextU, NotesWidth - 6);
		const double SheetDay = FMath::IsFinite(SheetClock) && SheetClock >= 0 ? FMath::FloorToDouble(SheetClock / PrinterDay) + 1 : Day + 1;
		for (int32 I = 0; I < NL.Num(); ++I)
			Out.Add(I == 0 ? FString::Printf(TEXT("%s  --:--:--  %3d LY   NEXT  %s"), *Date(SheetDay * PrinterDay), -FMath::Max(1, Range - 4), *NL[I]) : Pad + TEXT("      ") + NL[I]);
	}
	return Out;
}

FString S47DreadPrinter::NotesSheet(const TArray<FString>& Rows, int32 Entries)
{
	return FString::Printf(TEXT("SARO RX/DSP\nDIRECTION SOLVE - EXCEPTIONS\nOPERATOR  CONSOLE 1\n\nDATE       TIME      RANGE    CLASS\n%s\n\n%s"),
		*FString::Join(Rows, TEXT("\n")), Entries == 1 ? TEXT("1 entry.") : *FString::Printf(TEXT("%d entries."), Entries));
}

FString S47DreadPrinter::NotesPlaceName(const FString& MapWord, const FString& EventTitle, const FString& DefTitle)
{
	const auto Bare = [](const FString& T)
	{
		FString N = T.TrimStartAndEnd();
		if (N.StartsWith(TEXT("the "), ESearchCase::IgnoreCase)) N.RightChopInline(4);
		return N;
	};
	for (const FString& Name : { Bare(MapWord), Bare(EventTitle), Bare(DefTitle) })
		if (!Name.IsEmpty() && S47ChurchCase::WordsClean(Name)) return Name.ToUpper();
	return FString();
}

void S47DreadPrinter::NoteRecord(US47Main* M, const FString& Id, const FString& Title, const FString& Text)
{
	using namespace S47DreadPrinterLocal;
	FS47FreeformSession* F = PrinterSession(M);
	if (!NotesOn() || !F || Text.TrimStartAndEnd().IsEmpty()) return;
	// the station's own sheets are not the player's notes
	if (Id.StartsWith(TEXT("week-review-")) || Id.StartsWith(TEXT("morning-sheet-")) || Id.StartsWith(TEXT("recovery-")) || Id == TEXT("first-shift")) return;
	FState& S = GPrinterState;
	S.NoteTitle = Title.Left(200); S.NoteText = Text.Left(600); S.NoteClock = F->Clock();
}

namespace S47DreadPrinterLocal
{
	// week 4: the place nearest the player's last pencil mark on the notebook map, and the mark's number ("" with no mark)
	FString NotesNextPlace(US47Main* M)
	{
		FS47FreeformSession* F = PrinterSession(M);
		if (!F || !F->Places) return FString();
		const TArray<FVector2D>& Marks = F->Places->MapMarks();
		if (Marks.IsEmpty()) return FString();
		const FVector2D Mk = Marks.Last();
		const FS47Places::FDef* Best = nullptr; double BestD = 400.0;
		for (const FS47Places::FDef& D : FS47Places::Defs())
		{
			double X = 0, Z = 0;
			if (FS47Places::AtSaro(D.Id) || !F->Places->Spot(D.Id, X, Z)) continue;
			const double Dist = FVector2D::Distance(Mk, FVector2D(X, Z));
			if (Dist < BestD) { BestD = Dist; Best = &D; }
		}
		const FString Num = FString::Printf(TEXT("MARK %d"), Marks.Num());
		if (!Best) return Num;
		const FS47EventPlace* E = F->EventPlaces ? F->EventPlaces->Find(Best->Id) : nullptr;
		const FString Name = S47DreadPrinter::NotesPlaceName(Best->Kind, E ? E->Title : FString(), Best->Title);
		return Name.IsEmpty() ? Num : Name + TEXT(" (") + Num + TEXT(")");
	}

	void NotesPrint(US47Main* M, FS47FreeformSession* F, double Clock, int32 Night)
	{
		S47DreadPrinter::FState& S = GPrinterState;
		S.NotesWeek = S47DreadPrinter::NotesWeekOf(Night);
		S.NotePrintedClock = S.NoteClock;
		S.bNotesSheet = true; S.NotesSheetNight = Night; S.NotesSheetClock = Clock;
		S.NotesNext = S.NotesWeek >= 4 ? NotesNextPlace(M) : FString();
		S.NotesSheetTitle = S.NoteTitle; S.NotesSheetBody = S.NoteText; // the sheet keeps the record it printed
		const FVector Printer = PrinterSpot(M);
		// the head: three passes, a line feed's pause between, heard through the walls; then the paper settles
		if (M->Audio)
		{
			const float Whens[3] = { 0.f, 1.7f, 3.3f }, Rates[3] = { 1.f, .97f, 1.03f };
			for (int32 I = 0; I < 3; ++I) { FS47Sound P; P.Gain = .9f; P.Rate = Rates[I]; P.When = Whens[I]; if (!Printer.IsNearlyZero()) P.At = Printer; M->Audio->Sfx(TEXT("printer"), P); }
			FS47Sound O; O.Gain = .25f; O.Rate = 1.7f; O.When = 5.2f; if (!Printer.IsNearlyZero()) O.At = Printer; M->Audio->Sfx(TEXT("thudSoft"), O);
		}
		if (M->Story) M->Story->ConsoleLog(TEXT("PRINTER  OUT 1 PAGE"), FMath::Fmod(Clock, PrinterDay));
		S47DreadPrinter::Note(M, TEXT("FIELD RECORD")); // the month's sheet on night 29 has it as a row (s47.dread.PrinterMonth)
		S47UfoTropes::NoteStudy(Night, S47Dossier::EStudy::Notes, S.NotePrintedClock, nullptr, 0, FString(), true); // STUDY-20261205 (N-74a): logged (at the minute it was kept), and the night is had
		UE_LOG(LogS47DreadPrinter, Display, TEXT("S47: printer: the player's own record printed back (night %d, \"%s\")%s%s"), Night,
			*S47DreadPrinter::CleanCopy(S.NotesSheetTitle).Left(80), S.NotesNext.IsEmpty() ? TEXT("") : TEXT(", next "), *S47DreadPrinter::CleanCopy(S.NotesNext));
		M->RequestAutosave();
		(void)F;
	}

	// the printer in sight from the player's eye: a clear line both ways (a ceiling or a wall with one face lets a ray through from one
	// side, as FS47Taken::LightReaches found); the last half metre at the printer (its table, its own case) does not count
	bool NotesPrinterInSight(US47Main* M, const FVector& Printer)
	{
		UWorld* World = M && IsValid(M->Web.Get()) ? M->Web->GetWorld() : nullptr;
		if (!World || !M->Player) return true; // unsure: as if seen, nothing prints
		const FVector Eye(M->Player->Pos.X, M->Player->FloorY + 1.6, M->Player->Pos.Z);
		const FVector A = S47Three::ToUE(Eye), P = S47Three::ToUE(Printer);
		const FVector B = P + (A - P).GetSafeNormal() * 50.0; // half a metre off the printer, toward the eye
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PrinterNotesSight), true);
		FHitResult Hit, Back;
		const bool bBlockedOut = World->LineTraceSingleByChannel(Hit, A, B, ECC_Visibility, Q);
		const bool bBlockedBack = World->LineTraceSingleByChannel(Back, B, A, ECC_Visibility, Q);
		return !(bBlockedOut || bBlockedBack);
	}

	void NotesStep(US47Main* M, FS47FreeformSession* F)
	{
		S47DreadPrinter::FState& S = GPrinterState;
		if (!S47DreadPrinter::NotesOn() || !F || S.bNotesSheet || !M->Story || !M->Player || !M->World || !IsValid(M->Web.Get())) return;
		const double Clock = F->Clock();
		const int32 Night = FS47FreeformSession::NightOf(Clock);
		const bool bNew = S.NoteClock >= 0 && S.NoteClock > S.NotePrintedClock && FS47FreeformSession::NightOf(S.NoteClock) < Night;
		if (FS47Happenings::NightHour(Clock) < S47DreadPrinter::FromHour || !S47DreadPrinter::NotesSheetDue(true, Night, S.NotesWeek, bNew) || M->Story->bDark) return;
		if (S47UfoTropes::StudyTaken(Night)) return; // STUDY-20261205 (N-74a, s47.study.OneGate): something else studied the player tonight; another night of the week
		// out of sight: at SARO on foot, but not by the printer (another room, the hall, the yard); it is there when they come in
		if (M->Web->Area() != TEXT("saro") || M->World->bDriving || M->ModalOpen() || M->bPausedByMenu) return;
		const FVector Printer = PrinterSpot(M);
		if (Printer.IsNearlyZero()) return;
		const double D = FVector2D::Distance(FVector2D(M->Player->Pos.X, M->Player->Pos.Z), FVector2D(Printer.X, Printer.Z));
		if (D <= S47DreadPrinter::NearPrinterM || D > S47DreadPrinter::NotesHearM || NotesPrinterInSight(M, Printer)) return;
		NotesPrint(M, F, Clock, Night);
	}

	bool NotesTear(US47Main* M)
	{
		S47DreadPrinter::FState& S = GPrinterState;
		if (!S47DreadPrinter::NotesOn() || !S.bNotesSheet || !M || !M->UI || !M->Story) return false;
		FS47FreeformSession* F = PrinterSession(M);
		const FDateTime Day1 = F ? F->DateOfDay(1) : S47Game::GameDate(true, 1, 0);
		const TArray<FString> Rows = S47DreadPrinter::NotesRows(S.NotesSheetTitle, S.NotesSheetBody, S.NotePrintedClock, S.NotesSheetNight, Day1, S.NotesNext, S.NotesSheetClock);
		FS47Doc D;
		D.Id = FString::Printf(TEXT("dread-notes-%d"), S.NotesSheetNight);
		D.Title = TEXT("Direction solve exceptions");
		D.Kind = TEXT("printout");
		D.Page = S47DreadPrinter::NotesSheet(Rows, S.NotesNext.IsEmpty() ? 1 : 2);
		D.Transcript = TEXT("Fan-fold paper, still warm, torn off below the perforation.");
		S.bNotesSheet = false;
		if (M->Audio) { FS47Sound O; O.Gain = 0.35f; O.Rate = 1.6f; O.At = PrinterSpot(M); M->Audio->Sfx(TEXT("thudSoft"), O); }
		M->Story->AddDoc(D);
		M->UI->Document(D);
		S47Rumble::Pulse(M, .2f, .15f, S47Rumble::Tick);
		UE_LOG(LogS47DreadPrinter, Display, TEXT("S47: printer: the sheet of the player's own record torn off and read (night %d)"), S.NotesSheetNight);
		M->RequestAutosave();
		return true;
	}
}

FString S47DreadPrinter::DevNotesPrint(US47Main* M)
{
	using namespace S47DreadPrinterLocal;
	FS47FreeformSession* F = PrinterSession(M);
	if (!F) return TEXT("Freeform only");
	if (!NotesOn()) return TEXT("s47.dread.PrinterNotes is 0");
	FState& S = GPrinterState;
	if (S.bNotesSheet) return TEXT("a sheet already waits at the printer: tear it off");
	if (S.NoteClock < 0)
	{
		S.NoteTitle = TEXT("Field record: Three lights low over the north fence");
		S.NoteText = TEXT("Three lights low over the north fence, holding still. They went out one at a time when I raised the camera.");
		S.NoteClock = FMath::Max(0.0, F->Clock() - PrinterDay + 1234.0);
	}
	NotesPrint(M, F, F->Clock(), FS47FreeformSession::NightOf(F->Clock()));
	return FString();
}

bool S47DreadPrinter::NotesSelfTest(TArray<FString>& Lines)
{
	using namespace S47DreadPrinterLocal;
	bool bOk = true;
	const auto Check = [&](bool bPass, const FString& Why) { Lines.Add(FString::Printf(TEXT("%s printer notes: %s"), bPass ? TEXT("ok") : TEXT("FAIL"), *Why)); bOk &= bPass; };
	Check(NotesOn(), TEXT("s47.dread.PrinterNotes is 1 as shipped"));
	// due: never before night 15, never on the month's nights, once a week, only with a new record, never with the switch off
	{
		const bool bNever = !NotesSheetDue(true, 1, 0, true) && !NotesSheetDue(true, 14, 0, true) && !NotesSheetDue(true, 29, 0, true) && !NotesSheetDue(true, 30, 0, true);
		const bool bWeek = NotesSheetDue(true, 15, 0, true) && !NotesSheetDue(true, 16, 3, true) && !NotesSheetDue(true, 21, 3, true) && NotesSheetDue(true, 22, 3, true) && !NotesSheetDue(true, 28, 4, true);
		const bool bNew = !NotesSheetDue(true, 17, 0, false);
		const bool bOff = !NotesSheetDue(false, 17, 0, true) && !NotesSheetDue(false, 22, 3, true);
		Check(bNever && bWeek && bNew && bOff && NotesWeekOf(15) == 3 && NotesWeekOf(21) == 3 && NotesWeekOf(22) == 4 && NotesWeekOf(1) == 1,
			FString::Printf(TEXT("due from night 15, not on 29-30, once a week, only after a new record; the switch 0 gives no sheet (never %d week %d new %d off %d)"), bNever, bWeek, bNew, bOff));
	}
	// the copy: word for word, block capitals; the banned words struck out; no 47 anywhere
	{
		const FString A = CleanCopy(TEXT("The windmill turned against the wind."));
		const FString B = CleanCopy(TEXT("Dale said the UFOs came at 0347, over the jeep. The dalesman saw a grey saucer by the cable."));
		const FString C = CleanCopy(TEXT("Mile 147, 47 steps, at 4:47."));
		bool bBClean = S47ChurchCase::WordsClean(B);
		for (const TCHAR* W : { TEXT("DALE "), TEXT("UFO"), TEXT("JEEP"), TEXT("GREY"), TEXT("SAUCER"), TEXT("CABLE"), TEXT("47") }) bBClean &= !B.Contains(W);
		Check(A == TEXT("THE WINDMILL TURNED AGAINST THE WIND."), FString::Printf(TEXT("the record copied word for word in block capitals (%s)"), *A));
		Check(bBClean && B.StartsWith(TEXT("---- SAID THE ---- CAME AT 0346, OVER THE ----.")) && B.Contains(TEXT("THE DALESMAN SAW A ---- ------ BY THE -----.")),
			FString::Printf(TEXT("banned words struck out, a word inside another left (%s)"), *B));
		Check(!C.Contains(TEXT("47")) && S47ChurchCase::WordsClean(C), FString::Printf(TEXT("no 47 on paper (%s)"), *C));
	}
	Check(FirstSentence(TEXT(" Tracks by the gate. Small ones.")) == TEXT("Tracks by the gate.") && FirstSentence(TEXT("No stop here\nsecond")) == TEXT("No stop here")
		&& FirstSentence(TEXT("Lights 3.5 km off. Then dark.")) == TEXT("Lights 3.5 km off."), TEXT("the first sentence: to the first full stop or line break, a decimal point is no stop"));
	{
		bool bNo47 = true;
		for (int32 Sec = 0; Sec < int32(PrinterDay); Sec += 7) bNo47 &= !NotesClockText(Sec).Contains(TEXT(":47"));
		Check(bNo47 && NotesClockText(23 * 3600 + 14 * 60 + 8) == TEXT("23:14:08") && NotesClockText(2 * 3600 + 47 * 60 + 47) == TEXT("02:46:46"),
			TEXT("the minute kept as written, never a :47 (02:47:47 prints 02:46:46)"));
	}
	{
		const FDateTime Day1(1986, 11, 1);
		const double Kept = 15 * PrinterDay + 23 * 3600.0 + 14 * 60 + 8; // night 16, 23:14:08, 16-NOV-86
		const TArray<FString> R = NotesRows(TEXT("Field record: Tracks by the gate"), TEXT("Tracks by the gate. Small ones, three toes."), Kept, 17, Day1, FString(), Kept + PrinterDay);
		Check(R.Num() == 1 && R[0] == TEXT("16-NOV-86  23:14:08  -14 LY   FIELD RECORD: TRACKS BY THE GATE"),
			FString::Printf(TEXT("week 3: the title in capitals at the minute it was kept, -14 LY, the sentence not doubled (%s)"), R.Num() ? *R[0] : TEXT("")));
		const TArray<FString> R2 = NotesRows(TEXT("Field record"), TEXT("The windmill turned against the wind for an hour, and the road was empty both ways."), Kept, 23, Day1, TEXT("Windmill (MARK 4)"), 22 * PrinterDay + 22.5 * 3600.0);
		bool bClean = true;
		for (const FString& Row : R2) bClean &= S47ChurchCase::WordsClean(Row) && Row.Len() <= NotesCol + NotesWidth;
		Check(R2.Num() >= 4 && R2[0].EndsWith(TEXT("-7 LY   FIELD RECORD")) && R2[1].TrimStart() == TEXT("THE WINDMILL TURNED AGAINST THE WIND FOR") && R2.Last().Contains(TEXT("NEXT  WINDMILL (MARK 4)"))
			&& R2.Last().StartsWith(TEXT("24-NOV-86  --:--:--   -3 LY")) && bClean,
			FString::Printf(TEXT("week 4: -7 LY, the first sentence under the title word for word, one more row NEXT with the place of the last pencil mark, clean, no line past 70 (%s)"), *FString::Join(R2, TEXT(" | "))));
		const FString Sheet = NotesSheet(R2, 2);
		Check(Sheet.StartsWith(TEXT("SARO RX/DSP\nDIRECTION SOLVE - EXCEPTIONS")) && Sheet.EndsWith(TEXT("2 entries.")) && NotesSheet(R, 1).EndsWith(TEXT("1 entry.")) && !Sheet.Contains(TEXT("47")),
			TEXT("the sheet in the exceptions page's format, no 47"));
		Check(NotesRows(TEXT("x"), TEXT("y"), -1, 17, Day1, FString(), 0).IsEmpty(), TEXT("no record, no rows"));
		// the place as the player knows it: the map's word; where that holds a banned word the radio's name for it, never struck out
		const FString Rock = NotesPlaceName(TEXT("saucer rock"), TEXT("the flat-top rock west of town"), TEXT("Saucer Rock"));
		Check(NotesPlaceName(TEXT("windmill"), TEXT("the windmill on the Baca lease"), TEXT("the windmill on the Baca lease")) == TEXT("WINDMILL")
			&& Rock == TEXT("FLAT-TOP ROCK WEST OF TOWN") && !Rock.Contains(TEXT("-----")) && NotesPlaceName(TEXT("ufo"), FString(), TEXT("saucer")).IsEmpty(),
			FString::Printf(TEXT("NEXT names the place as the map does; a banned map word gives the radio's name (%s), nothing struck out"), *Rock));
	}
	{
		FState S; S.NoteTitle = TEXT("Field record: Tracks"); S.NoteText = TEXT("Tracks."); S.NoteClock = 15 * PrinterDay + 3600; S.NotePrintedClock = 8 * PrinterDay;
		S.NotesWeek = 3; S.bNotesSheet = true; S.NotesSheetNight = 17; S.NotesSheetClock = 16 * PrinterDay + 23 * 3600; S.NotesNext = TEXT("MARK 2"); S.NotesSheetTitle = TEXT("Field record: Older"); S.NotesSheetBody = TEXT("Older.");
		const S47J::FObj O = S47J::New(); PrinterSaveState(S, -1, O);
		double Ah = 0; bool bH = false;
		const FState Back = PrinterLoadState(S47J::Read(S47J::Write(O)), Ah, bH);
		const FState None = PrinterLoadState(S47J::FObj(), Ah, bH);
		Check(Back.NoteTitle == S.NoteTitle && Back.NoteText == S.NoteText && Back.NoteClock == S.NoteClock && Back.NotePrintedClock == S.NotePrintedClock && Back.NotesWeek == 3
			&& Back.bNotesSheet && Back.NotesSheetNight == 17 && Back.NotesSheetClock == S.NotesSheetClock && Back.NotesNext == TEXT("MARK 2") && Back.NotesSheetTitle == TEXT("Field record: Older") && Back.NotesSheetBody == TEXT("Older.") && None.NoteClock < 0 && None.NotePrintedClock < 0 && !None.bNotesSheet,
			TEXT("the record and the week's sheet saved and loaded; an older save has none"));
	}
	return bOk;
}


// ---------------------------------------------------------------- N-77: the month's sheet reads the study log (see the header)
bool S47DreadPrinter::SubjectOn() { return S47DreadPrinterLocal::CvPrinterSubject.GetValueOnGameThread() != 0; }

FString S47DreadPrinter::SubjectTag(S47Dossier::EStudy Kind)
{
	using S47Dossier::EStudy;
	switch (Kind)
	{
	case EStudy::Lamp: return TEXT("OPERATOR LAMP");
	case EStudy::Route: return TEXT("OPERATOR ROUTE");
	case EStudy::Mark: return TEXT("OPERATOR MARK");
	case EStudy::Notes: return TEXT("OPERATOR NOTES");
	case EStudy::Readings: return TEXT("OPERATOR READINGS");
	case EStudy::Stood: return TEXT("OPERATOR POSITION");
	case EStudy::Fix: return TEXT("OPERATOR FIX");
	case EStudy::Report: return TEXT("OPERATOR REPORT");
	case EStudy::None: case EStudy::Count: default: return FString();
	}
}

FString S47DreadPrinter::ClockText48(double SecOfDay)
{
	const int32 S = FMath::Clamp(int32(FMath::FloorToDouble(FMath::IsFinite(SecOfDay) ? SecOfDay : 0.0)), 0, 86399);
	int32 H = S / 3600, Mi = (S / 60) % 60, Se = S % 60;
	if (Mi == 47) Mi = 48;
	if (Se == 47) Se = 48;
	return FString::Printf(TEXT("%02d:%02d:%02d"), H, Mi, Se);
}

TArray<S47DreadPrinter::FEntry> S47DreadPrinter::SubjectEntries(const TArray<S47Dossier::FStudy>& Studies, double UpTo, bool bOn)
{
	TArray<FEntry> Out;
	if (!bOn) return Out;
	for (const S47Dossier::FStudy& One : Studies)
	{
		const FString Tag = SubjectTag(One.Kind);
		if (Tag.IsEmpty() || One.Night <= 0 || !FMath::IsFinite(One.Clock) || One.Clock <= 0 || One.Clock > UpTo) continue;
		FEntry E; E.Night = One.Night; E.Clock = One.Clock; E.Tag = Tag; E.bSubject = true;
		Out.Add(E);
	}
	Out.StableSort([](const FEntry& A, const FEntry& B) { return A.Clock < B.Clock; });
	if (Out.Num() > SubjectMost) Out.RemoveAt(0, Out.Num() - SubjectMost);
	return Out;
}

TArray<S47DreadPrinter::FEntry> S47DreadPrinter::WithSubject(const TArray<FEntry>& Log, const TArray<S47Dossier::FStudy>& Studies, double UpTo, bool bOn)
{
	TArray<FEntry> Out = Log;
	Out.Append(SubjectEntries(Studies, UpTo, bOn));
	return Out;
}

bool S47DreadPrinter::SubjectAhead(bool bOn, S47Dossier::EStage Stage) { return bOn && Stage == S47Dossier::EStage::Habits; }

FString S47DreadPrinter::DevMonthPrint(US47Main* M)
{
	using namespace S47DreadPrinterLocal;
	FS47FreeformSession* F = PrinterSession(M);
	if (!F) return TEXT("Freeform only");
	if (!On()) return TEXT("s47.dread.PrinterMonth is 0");
	if (!SubjectOn()) return TEXT("s47.dread.PrinterSubject is 0");
	FState& S = GPrinterState;
	double Last = F->Clock();
	for (const S47Dossier::FStudy& One : S47UfoTropes::Studies()) Last = FMath::Max(Last, One.Clock);
	const int32 Night = FMath::Clamp(FS47FreeformSession::NightOf(F->Clock()), FirstNight, LastNight);
	S.bSheet = true; S.SheetNight = Night; S.SheetClock = Last;
	if (Night >= LastNight) GPrinterAheadAt = Last + 47 * 60.0;
	UE_LOG(LogS47DreadPrinter, Display, TEXT("S47: dread printer: F10, the month's sheet with %d study rows waits (night %d)"), SubjectEntries(S47UfoTropes::Studies(), Last + 1, true).Num(), Night);
	return FString();
}

bool S47DreadPrinter::SubjectSelfTest(TArray<FString>& Lines)
{
	using namespace S47DreadPrinterLocal;
	using S47Dossier::EStudy;
	bool bOk = true;
	const auto Check = [&](bool bPass, const FString& Why) { Lines.Add(FString::Printf(TEXT("%s dread printer subject: %s"), bPass ? TEXT("ok") : TEXT("FAIL"), *Why)); bOk &= bPass; };
	Check(SubjectOn(), TEXT("s47.dread.PrinterSubject is 1 as shipped"));
	const FDateTime Day1(1986, 11, 1);
	const auto Study = [](int32 Night, double Hour, EStudy Kind) { S47Dossier::FStudy S; S.Night = Night; S.Clock = (Night - 1) * PrinterDay + Hour * 3600.0; S.Kind = Kind; return S; };
	TArray<S47Dossier::FStudy> St;
	St.Add(Study(17, 22.5, EStudy::Mark));
	{ S47Dossier::FStudy L = Study(16, 0, EStudy::Lamp); L.Clock = 16 * PrinterDay + 1 * 3600.0 + 47 * 60; St.Add(L); } // 01:47 the night after: a 47
	St.Add(Study(20, 23.0, EStudy::Stood));
	TArray<FEntry> Log;
	FEntry A; A.Night = 16; A.Clock = 15 * PrinterDay + 23 * 3600.0 + 14 * 60 + 8; A.Tag = TEXT("PHONE LINE 1"); Log.Add(A);
	const double Upto = 29 * PrinterDay + 23 * 3600.0;
	const TArray<FEntry> W = WithSubject(Log, St, Upto, true);
	const TArray<FString> R = Rows(W, Day1, false, 0, false, true);
	Check(W.Num() == 4 && R.Num() == 4 && R[0].Contains(TEXT("PHONE LINE 1")) && !R[0].Contains(TEXT("SUBJECT")) && R[1].Contains(TEXT("SUBJECT")) && R[1].Contains(TEXT("OPERATOR LAMP"))
		&& R[2].Contains(TEXT("OPERATOR MARK")) && R[3].Contains(TEXT("OPERATOR POSITION")) && R[0].Contains(TEXT("INPUT ERROR")) && !R[1].Contains(TEXT("INPUT ERROR")),
		FString::Printf(TEXT("the study rows are merged with the ledger's by the clock; only they say SUBJECT (%s | %s)"), R.Num() > 1 ? *R[1] : TEXT(""), R.Num() > 3 ? *R[3] : TEXT("")));
	Check(R.Num() == 4 && R[1].Contains(TEXT("17-NOV-86  01:48:00")) && !R[1].Contains(TEXT(":47")) && R[1].Contains(TEXT(" LY   SUBJECT")),
		FString::Printf(TEXT("minute 47 on a study row prints 48 (%s)"), R.Num() > 1 ? *R[1] : TEXT("")));
	Check(ClockText48(23 * 3600 + 47 * 60 + 47) == TEXT("23:48:48") && ClockText48(3 * 3600 + 5 * 60 + 9) == TEXT("03:05:09") && ClockText48(-3) == TEXT("00:00:00"), TEXT("a 47 minute and a 47 second both go to 48"));
	{
		bool bClosing = true; int32 Was = 1000;
		for (const FString& Row : R) { const int32 Ly = FCString::Atoi(*Row.Mid(21, 3).TrimStartAndEnd()); bClosing &= -Ly < Was; Was = -Ly; }
		Check(bClosing, TEXT("each row is nearer than the one before"));
	}
	Check(WithSubject(Log, St, Upto, false).Num() == 1 && SubjectEntries(St, Upto, false).Num() == 0, TEXT("with the switch off: no study row, the ledger's rows alone"));
	Check(WithSubject(Log, St, 16 * PrinterDay + 23 * 3600.0, true).Num() == 3, TEXT("only entries up to the sheet's minute"));
	{
		TArray<S47Dossier::FStudy> Many;
		for (int32 I = 0; I < 20; ++I) Many.Add(Study(3 + I, 23.0, EStudy(I % int32(EStudy::Count))));
		const TArray<FEntry> E = SubjectEntries(Many, 40 * PrinterDay, true);
		Check(E.Num() == SubjectMost && E.Last().Clock == Many.Last().Clock && E[0].Clock == Many[20 - SubjectMost].Clock, TEXT("at most 12 study rows, the newest"));
	}
	{
		bool bTags = true; int32 Kinds = 0;
		for (int32 K = 0; K < int32(EStudy::Count); ++K)
		{
			const FString T = SubjectTag(EStudy(K)); ++Kinds;
			bTags &= T.StartsWith(TEXT("OPERATOR ")) && T.Len() <= 17 && !T.Contains(TEXT("47"));
			const FString Lo = T.ToLower(); for (const TCHAR* Bad : { TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("cable"), TEXT("thermos") }) bTags &= !Lo.Contains(Bad);
		}
		Check(bTags && Kinds == 8 && SubjectTag(EStudy::None).IsEmpty(), TEXT("each of the eight kinds has a clean tag of the machine's own kind (OPERATOR ...)"));
	}
	{
		const TArray<FString> Ah = Rows(W, Day1, true, 29 * PrinterDay + 1 * 3600.0 + 47 * 60, true, true);
		const TArray<FString> Un = Rows(W, Day1, true, 29 * PrinterDay + 1 * 3600.0 + 3 * 60, false, true);
		Check(Ah.Num() == 5 && Ah.Last() == TEXT("30-NOV-86  01:48:00   -0 LY   SUBJECT") && Un.Last() == TEXT("30-NOV-86  01:03:00   -0 LY   UNCLASSIFIED")
			&& SubjectAhead(true, S47Dossier::EStage::Habits) && !SubjectAhead(true, S47Dossier::EStage::Marks) && !SubjectAhead(true, S47Dossier::EStage::NoFile) && !SubjectAhead(false, S47Dossier::EStage::Habits),
			FString::Printf(TEXT("night 30's row ahead says SUBJECT at HABITS only, else UNCLASSIFIED (%s)"), Ah.Num() ? *Ah.Last() : TEXT("")));
	}
	{
		const FString Marked = MarkedSheet(W, Day1, true, 29 * PrinterDay + 1 * 3600.0 + 3 * 60, [](int32 N) { return N == 17; }, true, true);
		TArray<FString> Ls; Marked.ParseIntoArray(Ls, TEXT("\n"), false);
		int32 Widest = 0; bool bSubj = true;
		for (const FString& Ln : Ls) { if (Ln.Contains(TEXT(" LY   SUBJECT      "))) { Widest = FMath::Max(Widest, Ln.Len()); bSubj &= Ln.Contains(TEXT("SUBJECT")); } }
		Check(Widest == 70 && bSubj && Marked.Contains(TEXT("-0 LY   SUBJECT")) && !Marked.Contains(TEXT("47 ")) && !Marked.Contains(TEXT(":47")),
			FString::Printf(TEXT("the marked sheet keeps SUBJECT, a study row at most 70 wide (%d), no 47"), Widest));
	}
	{
		// the same rows with the switch off read exactly as before
		const TArray<FString> Old = Rows(Log, Day1, true, 29 * PrinterDay + 1 * 3600.0 + 3 * 60);
		const TArray<FString> Off = Rows(WithSubject(Log, St, Upto, false), Day1, true, 29 * PrinterDay + 1 * 3600.0 + 3 * 60, SubjectAhead(false, S47Dossier::EStage::Habits), false);
		Check(Old == Off && Old.Num() == 2 && Old[0].EndsWith(TEXT("INPUT ERROR   PHONE LINE 1")), TEXT("s47.dread.PrinterSubject 0: character for character the old sheet"));
	}
	{
		// review: with the switch every row's clock is 47-free (the ledger's INPUT ERROR and the OBSERVED row too), and 47 entries print 48
		TArray<FEntry> Lg; FEntry B; B.Night = 18; B.Clock = 17 * PrinterDay + 23 * 3600.0 + 47 * 60 + 47; B.Tag = TEXT("PHONE LINE 1"); Lg.Add(B);
		FEntry Sn; Sn.Night = 19; Sn.Clock = 18 * PrinterDay + 22 * 3600.0 + 47 * 60 + 5; Sn.Tag = TEXT("HORIZON 1");
		const TArray<FString> On47 = Rows(WithSeen(Lg, Sn, 1e9, true), Day1, false, 0, false, true), Off47 = Rows(WithSeen(Lg, Sn, 1e9, true), Day1, false, 0, false, false);
		Check(On47.Num() == 2 && On47[0].Contains(TEXT("23:48:48")) && On47[0].Contains(TEXT("INPUT ERROR")) && On47[1].Contains(TEXT("22:48:05")) && On47[1].Contains(TEXT("OBSERVED")) && !On47[0].Contains(TEXT(":47")) && !On47[1].Contains(TEXT(":47"))
			&& Off47.Num() == 2 && Off47[0].Contains(TEXT("23:47:47")) && Off47[1].Contains(TEXT("22:47:05")),
			FString::Printf(TEXT("the ledger's and the OBSERVED row's clocks are 47-free with the switch, as before without (%s | %s)"), On47.Num() > 1 ? *On47[0] : TEXT(""), On47.Num() > 1 ? *On47[1] : TEXT("")));
		TArray<FString> Many; for (int32 I = 0; I < 47; ++I) Many.Add(TEXT("x"));
		Check(SheetText(Many, true).EndsWith(TEXT("48 entries.")) && SheetText(Many).EndsWith(TEXT("47 entries.")) && SheetText({ TEXT("x") }, true).EndsWith(TEXT("1 entries.")),
			TEXT("the footer prints 48 for 47 entries with the switch, 47 without"));
	}
	return bOk;
}
