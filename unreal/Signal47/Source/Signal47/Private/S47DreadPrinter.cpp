// DREAD-SETS-20261202: see the header.
#include "S47DreadPrinter.h"
#include "S47Dread30.h"
#include "S47Docs.h"
#include "S47Freeform.h"
#include "S47GameStyle.h"
#include "S47Happenings.h"
#include "S47HiveMark.h"
#include "S47Gaze.h"
#include "S47Tension.h"
#include "S47Main.h"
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
		const bool bAhead = S.SheetNight >= S47DreadPrinter::LastNight && GPrinterAheadAt >= 0;
		D.Id = FString::Printf(TEXT("dread-month-%d"), S.SheetNight);
		D.Title = TEXT("Direction solve exceptions");
		D.Kind = TEXT("printout");
		D.Page = S47HiveMark::On() ? S47DreadPrinter::MarkedSheet(Upto, Day1, bAhead, GPrinterAheadAt, [](int32 Night) { return S47HiveMark::ShownTonight(Night) != 0; })
			: S47DreadPrinter::SheetText(S47DreadPrinter::Rows(Upto, Day1, bAhead, GPrinterAheadAt));
		D.Transcript = TEXT("Fan-fold paper, still warm, torn off below the perforation.");
		return D;
	}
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

TArray<FString> S47DreadPrinter::Rows(const TArray<FEntry>& Log, const FDateTime& Day1, bool bAhead, double AheadClock)
{
	using namespace S47DreadPrinterLocal;
	TArray<FEntry> L = Log;
	L.RemoveAll([](const FEntry& E) { return !FMath::IsFinite(E.Clock) || E.Clock < 0; });
	L.StableSort([](const FEntry& A, const FEntry& B) { return A.Clock < B.Clock; });
	const auto When = [&Day1](double Clock)
	{
		const double Days = FMath::FloorToDouble(Clock / PrinterDay);
		return DateText(Day1 + FTimespan::FromDays(FMath::Clamp(Days, 0.0, 36500.0))) + TEXT("  ") + ClockText(Clock - Days * PrinterDay);
	};
	TArray<FString> Out;
	const int32 N = L.Num();
	for (int32 I = 0; I < N; ++I)
	{
		// the range closes row by row: -38 at the first, toward -1 at the last
		const int32 Range = FMath::Max(1, FMath::RoundToInt(38.0 * double(N - I) / double(N)));
		Out.Add(FString::Printf(TEXT("%s  %3d LY   INPUT ERROR   %s"), *When(L[I].Clock), -Range, *L[I].Tag));
	}
	if (bAhead && FMath::IsFinite(AheadClock) && AheadClock >= 0) Out.Add(FString::Printf(TEXT("%s   -0 LY   UNCLASSIFIED"), *When(AheadClock)));
	return Out;
}

FString S47DreadPrinter::MarkedSheet(const TArray<FEntry>& Log, const FDateTime& Day1, bool bAhead, double AheadClock, TFunctionRef<bool(int32)> Shown)
{
	TArray<FEntry> L = Log;
	L.RemoveAll([](const FEntry& E) { return !FMath::IsFinite(E.Clock) || E.Clock < 0; });
	L.StableSort([](const FEntry& A, const FEntry& B) { return A.Clock < B.Clock; });
	TArray<FString> R = Rows(L, Day1, bAhead, AheadClock);
	const FString Blank = TEXT("          ");
	for (int32 I = 0; I < R.Num(); ++I)
	{
		if (I < L.Num())
		{
			const int32 N = L[I].Night;
			R[I].ReplaceInline(TEXT("INPUT ERROR"), N >= 22 ? TEXT("--------   ") : N >= 15 ? TEXT("           ") : TEXT("INPUT ERROR"));
			R[I] = (Shown(N) ? FString(TEXT(".         ")) : Blank) + R[I];
		}
		else R[I] = S47HiveMark::Text(S47HiveMark::EStage::Complete).RightPad(10) + R[I];
	}
	FString Page = SheetText(R);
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

FString S47DreadPrinter::SheetText(const TArray<FString>& Rows)
{
	using namespace S47DreadPrinterLocal;
	return FString::Printf(TEXT("SARO RX/DSP\nDIRECTION SOLVE - EXCEPTIONS\nOPERATOR  CONSOLE 1\n\nDATE       TIME      RANGE    CLASS\n%s\n\n%d entries."),
		*FString::Join(Rows, TEXT("\n")), Rows.Num());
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
	if (!On() || !F) return;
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
	if (Night >= LastNight) GPrinterAheadAt = Clock + 47 * 60.0;
	if (M->Audio) { FS47Sound P; P.Gain = 0.7f; P.At = Printer; M->Audio->Sfx(TEXT("printer"), P); }
	M->Story->ConsoleLog(TEXT("PRINTER  OUT 1 PAGE"), FMath::Fmod(Clock, PrinterDay));
	UE_LOG(LogS47DreadPrinter, Display, TEXT("S47: dread printer: night %d, the printer ran by itself: %d rows of the month%s"), Night, S.Log.Num(), Night >= LastNight ? TEXT(" and one ahead") : TEXT(""));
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
	return Rows(L, F ? F->DateOfDay(1) : S47Game::GameDate(true, 1, 0), GPrinterAheadAt >= 0, GPrinterAheadAt);
}

FString S47DreadPrinter::Label() { return On() && S47DreadPrinterLocal::GPrinterState.bSheet ? FString(TEXT("Tear off the printout")) : FString(); }

bool S47DreadPrinter::Tear(US47Main* M)
{
	using namespace S47DreadPrinterLocal;
	if (!On() || !GPrinterState.bSheet || !M || !M->UI || !M->Story) return false;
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
	if (GPrinterState.Log.IsEmpty() && GPrinterState.Seen == 0 && !GPrinterState.Printed && !GPrinterState.bSheet && GPrinterState.LastSeen.Clock < 0) return;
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
