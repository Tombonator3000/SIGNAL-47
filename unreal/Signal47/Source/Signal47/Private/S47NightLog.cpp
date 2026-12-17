#include "S47NightLog.h"
#include "HAL/IConsoleManager.h"
#include "S47Nosebleed.h"
#include "S47Script.h"
#include "S47Audio.h"
#include "S47Docs.h"
#include "S47EconFollow.h"
#include "S47EventPlaces.h"
#include "S47FieldLife.h"
#include "S47Flashlight.h"
#include "S47Geo.h"
#include "S47UfoTropes.h"
#include "SS47FieldMap.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformTerminal.h"
#include "S47FreeformWorld.h"
#include "S47GameStyle.h"
#include "S47GearFlicker.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Observing.h"
#include "S47Openings.h"
#include "S47Predecessor.h"
#include "S47RadioTips.h"
#include "S47Story.h"
#include "S47Taken.h"
#include "S47UI.h"
#include "S47Places.h"
#include "S47Witness.h"
#include "S47TextFix.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47NightLog, Log, All);

namespace S47NightLogLocal
{
	FString ClockOf(double Clock)
	{
		const double D = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0);
		return FString::Printf(TEXT("%02d:%02d"), int32(D / 3600) % 24, int32(FMath::Fmod(D, 3600.0) / 60));
	}
	FString Span(double Seconds)
	{
		const int32 Minutes = FMath::Max(1, FMath::RoundToInt(Seconds / 60));
		if (Minutes < 60) return FString::Printf(TEXT("%d min"), Minutes);
		return Minutes % 60 ? FString::Printf(TEXT("%d hr %d min"), Minutes / 60, Minutes % 60) : FString::Printf(TEXT("%d hr"), Minutes / 60);
	}
	// What is not for this sheet: records about the station's own business, Ward's notes, the shift's paperwork, and what being taken
	// writes (the sheet has the time instead).
	bool Skipped(const FString& Key)
	{
		for (const TCHAR* Not : { TEXT("taken-"), TEXT("recovery-"), TEXT("ward-"), TEXT("round-d"), TEXT("assessment"), TEXT("shiftlog"), TEXT("dev_") })
			if (Key.StartsWith(Not)) return true;
		if (S47Nosebleed::On() && S47Nosebleed::IsKey(Key)) return true; // N-73 (s47.body.Nosebleed): the bleed is no seen record (0: as before)
		// CASES-OPS-20261109: a case's own records ("case1-test2", its telexes) are not seen or heard; they go under WORK (Watch)
		if (FS47FreeformCases::IsCaseRecord(Key)) return true;
		return Key.EndsWith(TEXT("_needle"));
	}
	// The instruments' own findings go under the night's work, not under what was seen.
	bool Instrument(const FString& Key)
	{
		for (const TCHAR* Kind : { TEXT("extra_pulse"), TEXT("feeder_fault"), TEXT("wrong_source"), TEXT("time_disagreement"), TEXT("duplicate_print"), TEXT("unsigned_telex"), TEXT("bearing_d"), TEXT("array_burst") })
			if (Key.StartsWith(Kind)) return true;
		return false;
	}
	// SEEN-OUTSIDE-20261205 (N-69): the switch, and the writing that never shows 47.
	TAutoConsoleVariable<int32> CvSeen(TEXT("s47.log.SeenFromOutside"), 1, TEXT("N-69: 1 (default) from night 15 the 06:00 night log may have one more SEEN AND HEARD line: your lit flashlight as seen from outside (minute, distance, bearing from the station), and Dr. Ward's written remark on it. 0: no line, no remark, nothing saved."));
	// DARK-NIGHT-20261205 (N-76): the switch.
	TAutoConsoleVariable<int32> CvDark(TEXT("s47.log.DarkNight"), 1, TEXT("N-76: 1 (default) from night 15 a night out on foot 800 m+ from SARO for 20 min+ after 22:00 with the flashlight lit under 60 s and the work lights off is a dark night: the 06:00 sheet says something on foot without a light was lost, and the next night the Hive's land act ignores the player's places. 0: nothing counted, no line, the old plan."));
	int32 NoFortySeven(int32 N) { return N % 100 == 47 ? N + 1 : N; }
	const TCHAR* const DocPrefix = TEXT("nightlog-");
}

// ---------- the words ----------

bool FS47NightLog::CaseLine(const FString& Text)
{
	// Tom 13 Nov: the line now starts with the case's title only; an older sheet's line has "Case 1, " in front
	for (int32 Line = 0; Line < FS47FreeformCases::CaseCount; ++Line)
		if (Text.StartsWith(FString(FS47FreeformCases::Def(Line).Title) + TEXT(": "), ESearchCase::CaseSensitive)) return true;
	if (Text.Len() > 6 && Text.StartsWith(TEXT("Case "), ESearchCase::CaseSensitive) && FChar::IsDigit(Text[5])) return true;
	// an older sheet's lines from the field records the case file used to write
	for (const TCHAR* Old : { TEXT("CASE / "), TEXT("CASE CONCLUDED / "), TEXT("ASSESSMENT FILED / ") })
		if (Text.StartsWith(Old, ESearchCase::CaseSensitive)) return true;
	return false;
}

FString FS47NightLog::Lead(const FString& Record, FString& OutAt)
{
	OutAt.Empty();
	FString Words = Record;
	Words.TrimStartAndEndInline();
	// "At 02:14 lights came down ..." / "At 02:14, ..." : the time goes in the margin.
	if (Words.Len() > 9 && Words.StartsWith(TEXT("At ")) && FChar::IsDigit(Words[3]) && FChar::IsDigit(Words[4]) && Words[5] == TEXT(':') && FChar::IsDigit(Words[6]) && FChar::IsDigit(Words[7]))
	{
		OutAt = Words.Mid(3, 5);
		Words = Words.Mid(8);
		Words.RemoveFromStart(TEXT(","));
		Words.TrimStartInline();
		if (Words.Len()) Words[0] = FChar::ToUpper(Words[0]);
	}
	int32 Stop = INDEX_NONE;
	for (int32 I = 0; I + 1 < Words.Len(); ++I) if (Words[I] == TEXT('.') && Words[I + 1] == TEXT(' ')) { Stop = I; break; }
	if (Stop != INDEX_NONE) Words = Words.Left(Stop + 1);
	if (Words.Len() > 110)
	{
		const int32 Space = Words.Left(108).Find(TEXT(" "), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		Words = Words.Left(Space > 40 ? Space : 108) + TEXT("...");
	}
	else if (Words.Len() && Words[Words.Len() - 1] != TEXT('.') && Words[Words.Len() - 1] != TEXT('"') && Words[Words.Len() - 1] != TEXT('?')) Words += TEXT(".");
	return Words;
}

FString FS47NightLog::Type(const FNight& Nt)
{
	FString Page = FString::Printf(TEXT("SARO / NIGHT LOG\nNIGHT OF %s TO %s, 1986\n19:00 TO 06:00, STATION TIME\n"), *Nt.From, *Nt.To);
	const auto Section = [&Nt, &Page](const TCHAR* Head, EPart Part, int32 Most, const TCHAR* Empty, const FString& More)
	{
		Page += FString(TEXT("\n")) + Head + TEXT("\n");
		int32 Shown = 0, Rest = 0;
		// SEEN-OUTSIDE-20261205: the sheet's own line about the player's light always prints, first, and counts against Most
		bool bSelf = false;
		if (Part == EPart::Seen)
			for (const FLine& L : Nt.Lines)
				if (L.Part == Part && SelfLine(L.Text)) { bSelf = true; Page += (L.At.IsEmpty() ? FString() : L.At + TEXT("  ")) + L.Text + TEXT("\n"); ++Shown; break; }
		for (const FLine& L : Nt.Lines)
		{
			if (L.Part != Part) continue;
			if (Part == EPart::Seen && SelfLine(L.Text)) continue; // (printed above)
			if (Shown >= Most) { ++Rest; continue; }
			Page += (L.At.IsEmpty() ? FString() : L.At + TEXT("  ")) + L.Text + TEXT("\n");
			++Shown;
		}
		if (Rest > 0) Page += FString::Printf(TEXT("And %d more%s.\n"), Rest, *More);
		if (Shown == 0) Page += FString(Empty) + TEXT("\n");
	};
	Section(TEXT("SEEN AND HEARD"), EPart::Seen, 6, TEXT("Nothing out of the ordinary."), TEXT(" in the field records"));
	Section(TEXT("TIME"), EPart::Time, 4, TEXT("Nothing unaccounted for."), FString());
	Section(TEXT("EQUIPMENT"), EPart::Gear, 5, TEXT("No faults."), FString());
	Page += TEXT("\nWORK\n");
	bool bAnyWork = false;
	for (const FLine& L : Nt.Lines) if (L.Part == EPart::Work) { Page += (L.At.IsEmpty() ? FString() : L.At + TEXT("  ")) + L.Text + TEXT("\n"); bAnyWork = true; }
	for (const FString& Job : Nt.Work) { Page += Job + TEXT("\n"); bAnyWork = true; }
	if (!bAnyWork) Page += TEXT("Nothing outstanding.\n");
	// CHAIN-2-20261109: what the night delivered, the same three lines every morning.
	FString Money = Nt.Side > 0 ? FString::Printf(TEXT("Field allowance tonight: $%d%s."), Nt.Side, Nt.bSameNight ? TEXT(", the same-night rate in it") : TEXT("")) : FString(TEXT("No field allowance tonight."));
	if (Nt.SideLeft >= 0) Money += FString::Printf(TEXT(" $%d left of the week's $%d."), Nt.SideLeft, FS47FreeformSession::SideCapNow());
	Page += TEXT("\nDELIVERED\nMONEY   ") + Money + TEXT("\n");
	Page += TEXT("OPENED  ") + (Nt.Opened.IsEmpty() ? FString(TEXT("Nothing new.")) : TEXT("On the stores list now: ") + FString::Join(Nt.Opened, TEXT("; ")) + TEXT(".")) + TEXT("\n");
	Page += TEXT("WARD    ") + (Nt.Ward.IsEmpty() ? FString(TEXT("Nothing from out on the land tonight.")) : Nt.Ward) + TEXT("\n");
	Page += FString::Printf(TEXT("\nACCOUNT\n$%d at dusk, $%d at 06:00. In $%d, out $%d."), Nt.CashFrom, Nt.CashTo, Nt.In, Nt.Out);
	if (Nt.Carried > 0) Page += FString::Printf(TEXT(" Carried on the weekly sheet: $%d."), Nt.Carried);
	Page += TEXT("\n\nTyped at 06:00 for the shift binder.");
	return Page;
}

FString FS47NightLog::RemarkFor(const FNight& Nt)
{
	bool bLost = false, bPoor = false, bGear = false, bSeen = false;
	for (const FLine& L : Nt.Lines)
	{
		bLost |= L.Part == EPart::Time && L.Text.Contains(TEXT("not accounted for"));
		bGear |= L.Part == EPart::Gear;
		bSeen |= L.Part == EPart::Seen;
	}
	for (const FString& Job : Nt.Work) bPoor |= Job.Contains(TEXT("will not read"));
	if (bLost) return TEXT("There is time on this sheet nobody can account for. Check the station clock against WWVB at dusk, and again when you come in.");
	if (bPoor) return TEXT("A recording that will not read is a night's work lost. Retune before you record, not after.");
	// DARK-NIGHT-20261205 (N-76): the miss line asks whether that was the player as well
	for (const FLine& L : Nt.Lines)
		if (L.Part == EPart::Seen && L.At.Len() == 5 && MissLineIs(L.Text)) return FString::Printf(TEXT("Something without a light on your sheet at %s. Was that you as well?"), *L.At);
	// SEEN-OUTSIDE-20261205 (N-69): the sheet has the player's own light on it, at its minute: one dry written line (no voice); above the gear's
	for (const FLine& L : Nt.Lines)
		if (L.Part == EPart::Seen && L.At.Len() == 5 && SelfLine(L.Text)) return FString::Printf(TEXT("The light at %s was yours, I take it."), *L.At);
	if (bGear) return TEXT("Whatever failed, put down what it was and the time it quit. Bring it to the CALIBRATION / REPAIR bench in the garage and test it there.");
	if (bSeen)
	{
		// SEEN-OUTSIDE-20261205 (N-69): the sheet has the player's own light on it, at its minute: one dry written line (no voice)
		if (!S47Manus1On()) return TEXT("This is what I want: what, where and when. Keep it that way.");
		// MANUS-20261129 (left over): eight replies, by what was seen. The kind picks the column (light, figure, sound, marks) and the
		// night's parity the row, so two nights in a row never get the same one, saved or not. Only the first two keep what, where, when.
		int32 Kind = -1;
		for (const FLine& L : Nt.Lines)
		{
			if (L.Part != EPart::Seen) continue;
			const FString T = L.Text.ToLower();
			if (T.Contains(TEXT("light")) || T.Contains(TEXT("glow")) || T.Contains(TEXT("flash"))) Kind = 0;
			else if (T.Contains(TEXT("figure")) || T.Contains(TEXT("shape")) || T.Contains(TEXT("someone")) || T.Contains(TEXT("man ")) || T.Contains(TEXT("silhouette"))) Kind = 1;
			else if (T.Contains(TEXT("sound")) || T.Contains(TEXT("heard")) || T.Contains(TEXT("hum")) || T.Contains(TEXT("voice")) || T.Contains(TEXT("noise"))) Kind = 2;
			else if (T.Contains(TEXT("mark")) || T.Contains(TEXT("track")) || T.Contains(TEXT("print")) || T.Contains(TEXT("burn")) || T.Contains(TEXT("ring"))) Kind = 3;
			if (Kind >= 0) break;
		}
		if (Kind < 0) Kind = FMath::Abs(Nt.Night / 2) % 4; // nothing to tell them apart: the night picks
		static const TCHAR* const Replies[8] = {
			TEXT("This is what I want: what, where and when. Keep it that way."),
			TEXT("This is what I want: what, where and when. Say how far, and leave the shape to the photograph."),
			TEXT("Put the time down to the minute, and check it against the array log before you sign."),
			TEXT("Photograph marks with something beside them for scale, and note which way the ground ran."),
			TEXT("A light wants a bearing. Which way you faced, and by what mark on the horizon, not how it looked."),
			TEXT("If you saw someone, say how far off and for how long. A guess at who goes in the margin, if anywhere."),
			TEXT("A sound needs a direction and a duration. Whether it frightened you is not a measurement."),
			TEXT("Leave the speculation out. Mark, place, time. I will do the rest."),
		};
		return Replies[Kind + 4 * (FMath::Abs(Nt.Night) % 2)];
	}
	return TEXT("A quiet night is worth a sheet too.");
}

// ---------- a game's life ----------

void FS47NightLog::Begin(const S47J::FObj& Saved)
{
	Logs.Reset(); Lines.Reset(); Own.Reset();
	Night = 0; From = 0; CashFrom = CashIn = CashOut = 0; Flickers = Drifts = Coughs = Jumps = 0;
	bPrimed = false; bDevLost = false; Known.Reset(); SaidKnown.Reset();
	Side = 0; LastSideLeft = -1; OpenAtDusk.Reset(); bOpenKnown = false; // CHAIN-2-20261109
	Best = FSeenStop(); bStand = bStandBest = bDevSeen = false;
	if (!Saved.IsValid()) return;
	for (const auto& V : S47J::Arr(Saved, TEXT("sheets")))
	{
		const S47J::FObj* O = nullptr;
		if (!V.IsValid() || !V->TryGetObject(O) || !O) continue;
		FSheet Sh;
		Sh.Night = FMath::Clamp(S47J::Int(*O, TEXT("night")), 0, 100000);
		Sh.Title = S47J::Str(*O, TEXT("title")).Left(80);
		Sh.Page = S47J::Str(*O, TEXT("page")).Left(6000);
		Sh.Remark = S47J::Str(*O, TEXT("remark")).Left(400);
		Sh.Typed = S47J::Num(*O, TEXT("typed"));
		Sh.Sent = S47J::Num(*O, TEXT("sent"), -1);
		Sh.Read = S47J::Num(*O, TEXT("read"), -1);
		for (const auto& Fv : S47J::Arr(*O, TEXT("facts")))
		{
			const TArray<TSharedPtr<FJsonValue>>* Four = nullptr;
			if (Sh.Facts.Num() >= 40 || !Fv.IsValid() || !Fv->TryGetArray(Four) || !Four || Four->Num() < 4) continue;
			FLine L; L.Clock = (*Four)[0]->AsNumber(); L.Part = EPart(FMath::Clamp(int32((*Four)[1]->AsNumber()), 0, 3));
			L.At = (*Four)[2]->AsString().Left(80); L.Text = (*Four)[3]->AsString().Left(300);
			if (Four->Num() >= 5) L.Place = (*Four)[4]->AsString().Left(80); // D48-20261110
			if (FMath::IsFinite(L.Clock) && !L.Text.IsEmpty()) Sh.Facts.Add(L);
		}
		if (Sh.Night > 0 && !Sh.Page.IsEmpty() && !Logs.ContainsByPredicate([&Sh](const FSheet& Had) { return Had.Night == Sh.Night; })) Logs.Add(Sh);
	}
	if (const S47J::FObj Tn = S47J::Obj(Saved, TEXT("tonight")); Tn.IsValid())
	{
		Night = FMath::Clamp(S47J::Int(Tn, TEXT("night")), 0, 100000);
		From = S47J::Num(Tn, TEXT("from"));
		CashFrom = S47J::Int(Tn, TEXT("cash")); CashIn = FMath::Max(0, S47J::Int(Tn, TEXT("in"))); CashOut = FMath::Max(0, S47J::Int(Tn, TEXT("out")));
		Flickers = FMath::Max(0, S47J::Int(Tn, TEXT("flickers"))); Drifts = FMath::Max(0, S47J::Int(Tn, TEXT("drifts")));
		Coughs = FMath::Max(0, S47J::Int(Tn, TEXT("coughs"))); Jumps = FMath::Max(0, S47J::Int(Tn, TEXT("jumps")));
		// CHAIN-2-20261109: optional; an older save has neither
		Side = FMath::Clamp(S47J::Int(Tn, TEXT("side")), 0, 10000);
		if (S47J::Has(Tn, TEXT("open"))) { bOpenKnown = true; for (const FString& Id : S47J::Strs(Tn, TEXT("open"))) if (FS47Openings::Def(Id)) OpenAtDusk.Add(Id); }
		for (const auto& V : S47J::Arr(Tn, TEXT("lines")))
		{
			const S47J::FObj* O = nullptr;
			if (!V.IsValid() || !V->TryGetObject(O) || !O) continue;
			FLine L;
			L.Clock = S47J::Num(*O, TEXT("clock"));
			L.Part = EPart(FMath::Clamp(S47J::Int(*O, TEXT("part")), 0, 3));
			L.At = S47J::Str(*O, TEXT("at")).Left(8);
			L.Text = S47J::Str(*O, TEXT("text")).Left(200);
			L.Place = S47J::Str(*O, TEXT("place")).Left(80); // D48-20261110
			if (!L.Text.IsEmpty() && Lines.Num() < 60) Lines.Add(L);
		}
		if (const S47J::FObj Sn = S47J::Obj(Tn, TEXT("seen")); Sn.IsValid() && Night > 0)
		{
			Best.Clock = S47J::Num(Sn, TEXT("clock")); Best.Seconds = S47J::Num(Sn, TEXT("sec")); Best.DistM = S47J::Num(Sn, TEXT("dist")); Best.Deg = S47J::Num(Sn, TEXT("deg"));
			Best.bDark = S47J::Int(Sn, TEXT("dark")) != 0; Best.Place = S47J::Str(Sn, TEXT("place")).Left(80);
			Best.bHave = FMath::IsFinite(Best.Clock) && FMath::IsFinite(Best.Seconds) && FMath::IsFinite(Best.DistM) && FMath::IsFinite(Best.Deg) && Best.Seconds >= 0 && Best.DistM >= 0;
			if (!Best.bHave) Best = FSeenStop();
		}
		if (const S47J::FObj Dn = S47J::Obj(Tn, TEXT("dark")); Dn.IsValid() && Night > 0)
		{
			Dk.LitSec = S47J::Num(Dn, TEXT("lit")); Dk.OutSec = S47J::Num(Dn, TEXT("out")); Dk.DistM = S47J::Num(Dn, TEXT("dist")); Dk.Deg = S47J::Num(Dn, TEXT("deg"));
			Dk.StopClock = S47J::Num(Dn, TEXT("clock")); Dk.StopSec = S47J::Num(Dn, TEXT("sec")); Dk.bWork = S47J::Int(Dn, TEXT("work")) != 0; Dk.bStop = S47J::Int(Dn, TEXT("stop")) != 0; Dk.bVoid = S47J::Int(Dn, TEXT("void")) != 0;
			Dk.RunSec = S47J::Num(Dn, TEXT("rsec")); Dk.RunClock = S47J::Num(Dn, TEXT("rclock")); Dk.RunDeg = S47J::Num(Dn, TEXT("rdeg")); Dk.RunDist = S47J::Num(Dn, TEXT("rdist"));
			Dk.FarDist = S47J::Num(Dn, TEXT("fdist")); Dk.FarDeg = S47J::Num(Dn, TEXT("fdeg")); Dk.FarClock = S47J::Num(Dn, TEXT("fclock"));
			const bool bOk = FMath::IsFinite(Dk.LitSec) && FMath::IsFinite(Dk.OutSec) && FMath::IsFinite(Dk.DistM) && FMath::IsFinite(Dk.Deg) && FMath::IsFinite(Dk.StopClock) && FMath::IsFinite(Dk.StopSec) && FMath::IsFinite(Dk.RunSec) && FMath::IsFinite(Dk.RunClock) && FMath::IsFinite(Dk.RunDeg) && FMath::IsFinite(Dk.RunDist) && FMath::IsFinite(Dk.FarDist) && FMath::IsFinite(Dk.FarDeg) && FMath::IsFinite(Dk.FarClock) && Dk.LitSec >= 0 && Dk.OutSec >= 0 && Dk.DistM >= 0 && Dk.StopSec >= 0;
			if (!bOk) Dk = FDarkNote();
		}
		if (Night <= 0) Lines.Reset();
	}
	// D48-20261110: what the player logged by hand; kinds outside the list are other, nonsense dropped
	for (const auto& V : S47J::Arr(Saved, TEXT("own")))
	{
		const S47J::FObj* O = nullptr;
		if (!V.IsValid() || !V->TryGetObject(O) || !O || Own.Num() >= 60) continue;
		FOwn E;
		E.Clock = S47J::Num(*O, TEXT("clock")); E.Kind = S47J::Str(*O, TEXT("kind")); E.Place = S47J::Str(*O, TEXT("place")).Left(80); E.Text = S47J::Str(*O, TEXT("text")).Left(120);
		if (!EventKinds().Contains(E.Kind)) E.Kind = TEXT("other");
		if (FMath::IsFinite(E.Clock) && !E.Text.IsEmpty()) Own.Add(E);
	}
}

S47J::FObj FS47NightLog::Save() const
{
	auto O = S47J::New();
	if (!Logs.IsEmpty())
	{
		TArray<TSharedPtr<FJsonValue>> List;
		for (const FSheet& Sh : Logs)
		{
			auto E = S47J::New();
			S47J::Set(E, TEXT("night"), Sh.Night); S47J::Set(E, TEXT("title"), Sh.Title); S47J::Set(E, TEXT("page"), Sh.Page); S47J::Set(E, TEXT("remark"), Sh.Remark);
			S47J::Set(E, TEXT("typed"), Sh.Typed); S47J::Set(E, TEXT("sent"), Sh.Sent); S47J::Set(E, TEXT("read"), Sh.Read);
			if (Sh.Facts.Num())
			{
				TArray<TSharedPtr<FJsonValue>> Facts;
				for (const FLine& L : Sh.Facts)
					Facts.Add(MakeShared<FJsonValueArray>(TArray<TSharedPtr<FJsonValue>>{ MakeShared<FJsonValueNumber>(L.Clock), MakeShared<FJsonValueNumber>(int32(L.Part)), MakeShared<FJsonValueString>(L.At), MakeShared<FJsonValueString>(L.Text), MakeShared<FJsonValueString>(L.Place) }));
				E->SetArrayField(TEXT("facts"), Facts);
			}
			List.Add(MakeShared<FJsonValueObject>(E));
		}
		O->SetArrayField(TEXT("sheets"), List);
	}
	if (Night > 0)
	{
		auto Tn = S47J::New();
		S47J::Set(Tn, TEXT("night"), Night); S47J::Set(Tn, TEXT("from"), From);
		S47J::Set(Tn, TEXT("cash"), CashFrom); S47J::Set(Tn, TEXT("in"), CashIn); S47J::Set(Tn, TEXT("out"), CashOut);
		S47J::Set(Tn, TEXT("flickers"), Flickers); S47J::Set(Tn, TEXT("drifts"), Drifts); S47J::Set(Tn, TEXT("coughs"), Coughs); S47J::Set(Tn, TEXT("jumps"), Jumps);
		S47J::Set(Tn, TEXT("side"), Side); // CHAIN-2-20261109
		if (bOpenKnown) S47J::Set(Tn, TEXT("open"), OpenAtDusk.Array());
		TArray<TSharedPtr<FJsonValue>> List;
		for (const FLine& L : Lines)
		{
			auto E = S47J::New();
			S47J::Set(E, TEXT("clock"), L.Clock); S47J::Set(E, TEXT("part"), int32(L.Part)); S47J::Set(E, TEXT("at"), L.At); S47J::Set(E, TEXT("text"), L.Text);
			if (!L.Place.IsEmpty()) S47J::Set(E, TEXT("place"), L.Place);
			List.Add(MakeShared<FJsonValueObject>(E));
		}
		Tn->SetArrayField(TEXT("lines"), List);
		if (Best.bHave && !bDevSeen)
		{
			auto Sn = S47J::New();
			S47J::Set(Sn, TEXT("clock"), Best.Clock); S47J::Set(Sn, TEXT("sec"), Best.Seconds); S47J::Set(Sn, TEXT("dist"), Best.DistM); S47J::Set(Sn, TEXT("deg"), Best.Deg); S47J::Set(Sn, TEXT("dark"), Best.bDark ? 1 : 0); S47J::Set(Sn, TEXT("place"), Best.Place);
			S47J::Set(Tn, TEXT("seen"), Sn);
		}
		if ((Dk.OutSec > 0 || Dk.bWork || Dk.bStop || Dk.bVoid) && !bDevDark)
		{
			auto Dn = S47J::New();
			S47J::Set(Dn, TEXT("lit"), Dk.LitSec); S47J::Set(Dn, TEXT("out"), Dk.OutSec); S47J::Set(Dn, TEXT("dist"), Dk.DistM); S47J::Set(Dn, TEXT("deg"), Dk.Deg);
			S47J::Set(Dn, TEXT("clock"), Dk.StopClock); S47J::Set(Dn, TEXT("sec"), Dk.StopSec); S47J::Set(Dn, TEXT("work"), Dk.bWork ? 1 : 0); S47J::Set(Dn, TEXT("void"), Dk.bVoid ? 1 : 0);
			S47J::Set(Dn, TEXT("rsec"), Dk.RunSec); S47J::Set(Dn, TEXT("rclock"), Dk.RunClock); S47J::Set(Dn, TEXT("rdeg"), Dk.RunDeg); S47J::Set(Dn, TEXT("rdist"), Dk.RunDist);
			S47J::Set(Dn, TEXT("fdist"), Dk.FarDist); S47J::Set(Dn, TEXT("fdeg"), Dk.FarDeg); S47J::Set(Dn, TEXT("fclock"), Dk.FarClock); S47J::Set(Dn, TEXT("stop"), Dk.bStop ? 1 : 0);
			S47J::Set(Tn, TEXT("dark"), Dn);
		}
		S47J::Set(O, TEXT("tonight"), Tn);
	}
	if (!Own.IsEmpty())
	{
		TArray<TSharedPtr<FJsonValue>> List;
		for (const FOwn& E : Own)
		{
			auto Eo = S47J::New();
			S47J::Set(Eo, TEXT("clock"), E.Clock); S47J::Set(Eo, TEXT("kind"), E.Kind); S47J::Set(Eo, TEXT("place"), E.Place); S47J::Set(Eo, TEXT("text"), E.Text);
			List.Add(MakeShared<FJsonValueObject>(Eo));
		}
		O->SetArrayField(TEXT("own"), List);
	}
	return O;
}

int32 FS47NightLog::ReadCount() const
{
	int32 Count = 0;
	for (const FSheet& Sh : Logs) Count += Sh.Read >= 0 ? 1 : 0;
	return Count;
}

FS47NightLog::FSheet* FS47NightLog::Find(int32 Nt) { return Logs.FindByPredicate([Nt](const FSheet& Sh) { return Sh.Night == Nt; }); }

void FS47NightLog::Note(const FString& Text)
{
	if (!M || !M->Freeform || S47Script::LintText(Text).Len() > 0) return;
	Add(M->Freeform->Clock(), EPart::Work, Text);
}

void FS47NightLog::NoteFelt(const FString& Text)
{
	if (!M || !M->Freeform || S47Script::LintText(Text).Len() > 0) return;
	for (const FLine& L : Lines) if (L.Part == EPart::Seen) return;
	Add(M->Freeform->Clock(), EPart::Seen, Text);
}

void FS47NightLog::Add(double Clock, EPart Part, const FString& Text, const FString& At)
{
	if (Night <= 0 || Text.IsEmpty() || Lines.Num() >= 60) return;
	// At: the time in the margin; empty for the clock now, "-" for none (the line says its own times).
	FLine L; L.Clock = Clock; L.Part = Part; L.Text = Text; L.At = At == TEXT("-") ? FString() : At.IsEmpty() ? S47NightLogLocal::ClockOf(Clock) : At;
	// A record's own time ("02:14") orders the sheet, not when it was noticed by the log: on this night's clock, after midnight the next day.
	if (L.At.Len() == 5 && L.At[2] == TEXT(':'))
	{
		const int32 Hh = FCString::Atoi(*L.At.Left(2)), Mm = FCString::Atoi(*L.At.Mid(3, 2));
		L.Clock = (Night - 1) * 86400.0 + (Hh < 12 ? Hh + 24 : Hh) * 3600.0 + Mm * 60.0;
	}
	L.Place = PlaceNow(); // D48-20261110
	Lines.Add(L);
	UE_LOG(LogS47NightLog, Display, TEXT("S47: night log %d: %s %s"), Night, *L.At, *Text);
}

// D48-20261110 (D46-19): the EVENTS page
const TArray<FString>& FS47NightLog::EventKinds()
{
	static const TArray<FString> Kinds = { TEXT("lights"), TEXT("sounds"), TEXT("figure"), TEXT("power"), TEXT("animals"), TEXT("signal"), TEXT("other") };
	return Kinds;
}

const TArray<FString>& FS47NightLog::EventPhrases()
{
	static const TArray<FString> Phrases = { TEXT("I watched it for a while."), TEXT("It was over in a few seconds."), TEXT("I was alone when it happened."), TEXT("I could not tell what it was."),
		TEXT("It stopped when I looked straight at it."), TEXT("It happened more than once.") };
	return Phrases;
}

FString FS47NightLog::KindOf(const FString& Text)
{
	// by the line's own words, the first list that fits; the padding keeps a short word from matching inside a longer one
	if (SelfLine(Text)) return TEXT("lights"); // SEEN-OUTSIDE-20261205: "went dark" here is the player's own light, not the mains
	const FString T = TEXT(" ") + Text.ToLower() + TEXT(" ");
	const auto Has = [&T](std::initializer_list<const TCHAR*> Words) { for (const TCHAR* W : Words) if (T.Contains(W)) return true; return false; };
	if (Has({ TEXT("power"), TEXT("mains"), TEXT("generator"), TEXT("blackout"), TEXT("went dark"), TEXT("lights went out"), TEXT("feeder") })) return TEXT("power");
	if (Has({ TEXT("cattle"), TEXT(" cow"), TEXT(" dog"), TEXT("coyote"), TEXT("horse"), TEXT(" bird"), TEXT(" owl"), TEXT("animal"), TEXT(" herd"), TEXT(" steer"), TEXT(" calf"), TEXT("howl") })) return TEXT("animals");
	if (Has({ TEXT("figure"), TEXT("person"), TEXT("someone"), TEXT(" man "), TEXT(" woman "), TEXT(" shape"), TEXT("standing"), TEXT("silhouette"), TEXT("footsteps") })) return TEXT("figure");
	if (Has({ TEXT("light"), TEXT("glow"), TEXT(" lamp"), TEXT(" beam"), TEXT(" orb"), TEXT("flash") })) return TEXT("lights");
	if (Has({ TEXT("signal"), TEXT("radio"), TEXT("receiver"), TEXT("carrier"), TEXT("frequency"), TEXT("array"), TEXT("pulse"), TEXT("static"), TEXT(" cb"), TEXT("walkie"), TEXT("1420") })) return TEXT("signal");
	if (Has({ TEXT("heard"), TEXT("sound"), TEXT("noise"), TEXT(" hum"), TEXT("knock"), TEXT("voice"), TEXT(" tone"), TEXT("whistle"), TEXT("buzz"), TEXT(" bang"), TEXT("scream"), TEXT("music"), TEXT("whisper"), TEXT("drone"), TEXT("ringing"), TEXT(" rang") })) return TEXT("sounds");
	return TEXT("other");
}

FString FS47NightLog::PlaceNow() const
{
	if (M && M->Flow) { const FString Name = M->Flow->PlaceName(); if (!Name.IsEmpty()) return Name; }
	return Place();
}

FString FS47NightLog::WhenOf(double Clock) const
{
	// the calendar day of a clock: the world clock starts at 08:00 on shift day 1, so each 24 hours is a date
	const int32 CalendarDay = FMath::Max(1, int32(FMath::FloorToDouble(Clock / 86400.0)) + 1);
	const FString Hour = S47NightLogLocal::ClockOf(Clock);
	if (M && M->Freeform) return S47Game::DateLine(M->Freeform->DateOfDay(CalendarDay)) + TEXT("  ") + Hour;
	return FString::Printf(TEXT("DAY %d  %s"), CalendarDay, *Hour);
}

TArray<FS47NightLog::FEvent> FS47NightLog::Events() const
{
	TArray<FEvent> Out;
	const auto Take = [this, &Out](const FLine& L)
	{
		// the work and the paperwork are not happenings; neither is a night's count of failures (no time of its own)
		if (L.Part == EPart::Work || L.Text.IsEmpty() || (L.Part == EPart::Gear && L.At.IsEmpty())) return;
		FEvent E;
		E.Clock = L.Clock; E.When = WhenOf(L.Clock); E.Place = L.Place.IsEmpty() ? FString(TEXT("place not noted")) : L.Place; E.Kind = KindOf(L.Text); E.Text = L.Text;
		Out.Add(E);
	};
	for (const FSheet& Sh : Logs) for (const FLine& L : Sh.Facts) Take(L);
	for (const FLine& L : Lines) Take(L);
	for (const FOwn& O : Own)
	{
		FEvent E;
		E.Clock = O.Clock; E.When = WhenOf(O.Clock); E.Place = O.Place; E.Kind = O.Kind; E.Text = O.Text; E.bOwn = true;
		Out.Add(E);
	}
	// N1110 PHOTO-03: what people said they saw, kept with who and where; not confirmed until the player's own photograph matches
	if (M && M->Freeform && M->Freeform->Tips)
		for (const FS47Witness::FRec& R : M->Freeform->Tips->Witness().Records())
		{
			const FS47Places::FDef* Def = FS47Places::Def(R.PlaceId);
			FEvent E;
			E.Clock = R.Clock; E.When = WhenOf(R.Clock); E.Place = Def ? FString(Def->Title) : FString(TEXT("place not noted")); E.Kind = TEXT("other"); E.Text = FS47Witness::NoteText(R); E.bHearsay = true;
			Out.Add(E);
		}
	Out.StableSort([](const FEvent& A, const FEvent& B) { return A.Clock > B.Clock; });
	return Out;
}

bool FS47NightLog::LogOwn(int32 Kind, int32 Phrase)
{
	if (!M || !M->Freeform || !EventKinds().IsValidIndex(Kind) || !EventPhrases().IsValidIndex(Phrase)) return false;
	FOwn E;
	E.Clock = M->Freeform->Clock(); E.Kind = EventKinds()[Kind]; E.Place = PlaceNow(); E.Text = EventPhrases()[Phrase];
	if (Own.ContainsByPredicate([&E](const FOwn& Had) { return Had.Kind == E.Kind && Had.Place == E.Place && Had.Text == E.Text && FMath::Abs(Had.Clock - E.Clock) < 60.0; })) return false;
	if (Own.Num() >= 60) Own.RemoveAt(0);
	Own.Add(E);
	return true;
}

FString FS47NightLog::Place() const
{
	if (!M || !M->Freeform || !M->Freeform->EventPlaces) return FString(TEXT("out on the land"));
	if (const FS47EventPlace* Pl = M->Freeform->EventPlaces->Nearest(900)) return FString(TEXT("near ")) + Pl->Title;
	return FString(TEXT("out on the land"));
}

void FS47NightLog::Prime()
{
	bPrimed = true;
	auto& Fs = *M->Freeform;
	LastCash = Fs.Budget();
	LastFindings = Fs.FindingCount();
	if (M->Story) for (const FS47Doc& D : M->Story->Docs()) if (D.Id.StartsWith(TEXT("freeform-"))) Known.Add(D.Id);
	for (const FString& Key : Fs.FindingIdsFrom(0)) if (FS47FreeformCases::IsCaseRecord(Key)) Known.Add(TEXT("case:") + Key);
	if (Fs.Tips) { SaidKnown = Fs.Tips->Said(); LastSaid = SaidKnown.Num(); }
	if (M->Gear) { BaseFlickers = M->Gear->Flickers(); BaseDrifts = M->Gear->RadioDrifts(); BaseCoughs = M->Gear->Coughs(); BaseJumps = M->Gear->ClockJumps(); }
	bLampDead = M->Night && M->Night->Flashlight && M->Night->Flashlight->Dead();
	if (Fs.Care) { bStuck = Fs.Care->Stuck(); bFlat = Fs.Care->Flat(); bHot = Fs.Care->Hot(); }
	bPowerOut = Fs.PowerFault();
	bArrayOut = Fs.Field && Fs.Field->HasArrayFault();
	bWasTaken = Fs.Taken && Fs.Taken->Busy();
	// CHAIN-2-20261109
	LastSideLeft = Fs.SideLeftThisWeek();
	if (Night > 0 && !bOpenKnown) { OpenNow(OpenAtDusk); bOpenKnown = true; }
}

void FS47NightLog::OpenNow(TSet<FString>& Out) const
{
	Out.Reset();
	if (!M || !M->Freeform) return;
	for (const FS47KitOffer& O : FS47Openings::Defs()) if (M->Freeform->HasKit(O.Id) || M->Freeform->KitWaits(O.Id).IsEmpty()) Out.Add(O.Id);
}

// CHAIN-2-20261109: how tonight counts toward Dr. Ward's assessment: what came in from out on the land, the kinds of night record she
// counts, and whether a case carried through has something from out there in it (FS47Predecessor::Decide wants one).
FString FS47NightLog::WardLine() const
{
	if (!M || !M->Freeform) return FString();
	const auto& Fs = *M->Freeform;
	int32 Kept = 0;
	for (const FString& Key : Fs.FindingIdsFrom(FMath::Max(1, Night))) Kept += FS47FreeformSession::FieldRecordKey(Key) ? 1 : 0;
	FString Said = Kept > 0 ? FString::Printf(TEXT("%d %s from out on the land tonight."), Kept, Kept == 1 ? TEXT("field record") : TEXT("field records")) : FString(TEXT("Nothing from out on the land tonight."));
	if (Fs.Predecessor && Fs.Predecessor->Result() == FS47Predecessor::EOutcome::None)
	{
		const FS47Predecessor::FTally C = Fs.Predecessor->Count();
		Said += FString::Printf(TEXT(" Kinds of night record on file: %d. A case carried through with something from out there: %s."), C.Land, C.Field >= FS47Predecessor::FieldToStay ? TEXT("on file") : TEXT("none yet, and she needs one"));
	}
	return Said;
}

void FS47NightLog::Open(int32 Nt, double At)
{
	Night = Nt; From = At; CashFrom = LastCash; CashIn = CashOut = 0; Flickers = Drifts = Coughs = Jumps = 0;
	Lines.Reset();
	Side = 0; OpenNow(OpenAtDusk); bOpenKnown = true; // CHAIN-2-20261109
	if (!bDevSeen) Best = FSeenStop();
	bStand = bStandBest = false;
	UE_LOG(LogS47NightLog, Display, TEXT("S47: night log %d open from %s, $%d"), Nt, *S47NightLogLocal::ClockOf(At), CashFrom);
}

// What the night does that the player meets: the field records it leaves, the radio, the gear, the truck, the station.
void FS47NightLog::Watch(double ClockNow, bool& bOutLost)
{
	auto& Fs = *M->Freeform;
	if (Fs.FindingCount() != LastFindings && M->Story)
	{
		LastFindings = Fs.FindingCount();
		for (const FS47Doc& D : M->Story->Docs())
		{
			if (!D.Id.StartsWith(TEXT("freeform-")) || Known.Contains(D.Id)) continue;
			Known.Add(D.Id);
			const FString Key = D.Id.Mid(9);
			if (Key.StartsWith(TEXT("taken-")) || Key.StartsWith(TEXT("recovery-"))) bOutLost = true;
			if (Night <= 0 || S47NightLogLocal::Skipped(Key)) continue;
			FString At;
			const FString Text = Lead(Fs.FindingText(Key), At);
			if (Text.IsEmpty()) continue;
			const EPart Part = Key.StartsWith(TEXT("clock_ahead")) ? EPart::Time : (Key.StartsWith(TEXT("car_dies")) || Key.StartsWith(TEXT("car_light"))) ? EPart::Gear : S47NightLogLocal::Instrument(Key) ? EPart::Work : EPart::Seen;
			Add(ClockNow, Part, Text, At);
		}
		// CASES-OPS-20261109: a case's record kept tonight is one line under WORK, never a field record
		for (const FString& Key : Fs.FindingIdsFrom(FMath::Max(1, Night)))
		{
			if (!FS47FreeformCases::IsCaseRecord(Key) || Known.Contains(TEXT("case:") + Key)) continue;
			Known.Add(TEXT("case:") + Key);
			if (Night <= 0) continue;
			const FString Line = Fs.CaseRecordLine(Key);
			if (!Line.IsEmpty()) Add(ClockNow, EPart::Work, Line);
		}
	}
	if (Fs.Tips && Fs.Tips->Said().Num() != LastSaid)
	{
		LastSaid = Fs.Tips->Said().Num();
		for (const FString& Id : Fs.Tips->Said())
		{
			if (SaidKnown.Contains(Id)) continue;
			SaidKnown.Add(Id);
			if (Night <= 0) continue;
			FString Heard;
			if (const auto* Cb = FS47RadioTips::CbLines().FindByPredicate([&Id](const FS47RadioTips::FLine& L) { return Id == L.Id; })) Heard = FString(TEXT("On the CB: \"")) + Cb->Text + TEXT("\"");
			else if (const auto* Am = FS47RadioTips::AmCalls().FindByPredicate([&Id](const FS47RadioTips::FCall& Call) { return Id == Call.Id; })) Heard = FString(TEXT("A caller on 1420 AM: \"")) + Am->Text + TEXT("\"");
			if (Heard.Len() > 120) { const int32 Space = Heard.Left(116).Find(TEXT(" "), ESearchCase::CaseSensitive, ESearchDir::FromEnd); Heard = Heard.Left(Space > 40 ? Space : 116) + TEXT("...\""); }
			Add(ClockNow, EPart::Seen, Heard);
		}
	}
	if (M->Gear)
	{
		Flickers += FMath::Max(0, M->Gear->Flickers() - BaseFlickers); BaseFlickers = M->Gear->Flickers();
		Drifts += FMath::Max(0, M->Gear->RadioDrifts() - BaseDrifts); BaseDrifts = M->Gear->RadioDrifts();
		Coughs += FMath::Max(0, M->Gear->Coughs() - BaseCoughs); BaseCoughs = M->Gear->Coughs();
		Jumps += FMath::Max(0, M->Gear->ClockJumps() - BaseJumps); BaseJumps = M->Gear->ClockJumps();
	}
	const bool bLamp = M->Night && M->Night->Flashlight && M->Night->Flashlight->Dead();
	if (bLamp && !bLampDead) Add(ClockNow, EPart::Gear, TEXT("Flashlight battery ran flat."));
	bLampDead = bLamp;
	if (Fs.Care)
	{
		if (Fs.Care->Stuck() && !bStuck) Add(ClockNow, EPart::Gear, TEXT("Truck bogged down in sand ") + Place() + TEXT("."));
		if (Fs.Care->Flat() && !bFlat) Add(ClockNow, EPart::Gear, TEXT("Flat tire ") + Place() + TEXT("."));
		if (Fs.Care->Hot() && !bHot) Add(ClockNow, EPart::Gear, TEXT("Radiator boiled dry ") + Place() + TEXT("."));
	}
	if (Fs.PowerFault() && !bPowerOut) Add(ClockNow, EPart::Gear, TEXT("Feeder power to the station failed."));
	bPowerOut = Fs.PowerFault();
	const bool bArray = Fs.Field && Fs.Field->HasArrayFault();
	if (bArray && !bArrayOut) Add(ClockNow, EPart::Gear, TEXT("Array drive fault."));
	bArrayOut = bArray;
	WatchOutside(ClockNow);
	WatchDark(ClockNow);
}

// ---------- SEEN-OUTSIDE-20261205 (N-69) ----------

FString FS47NightLog::OutsideClock(double Clock)
{
	const double D = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0);
	int32 Mm = int32(FMath::Fmod(D, 3600.0) / 60);
	if (Mm == 47) Mm = 48;
	return FString::Printf(TEXT("%02d:%02d"), int32(D / 3600) % 24, Mm);
}

FString FS47NightLog::OutsideLine(double Clock, int32 Minutes, double Km, double Deg, bool bWentDark)
{
	static_cast<void>(Clock);
	const int32 Brg = S47NightLogLocal::NoFortySeven(FMath::RoundToInt(FMath::Fmod(FMath::Fmod(Deg, 360.0) + 360.0, 360.0)) % 360);
	const double K = FMath::Clamp(Km, 0.0, 99.0);
	const FString Dist = K >= 10.0 ? FString::Printf(TEXT("%d"), S47NightLogLocal::NoFortySeven(FMath::RoundToInt32(K))) : FString::Printf(TEXT("%.1f"), K);
	return FString::Printf(TEXT("One white light low on the ground, %s km at %03d from the station. It moved, stopped %d minutes, then %s."), *Dist, Brg % 360,
		S47NightLogLocal::NoFortySeven(FMath::Clamp(Minutes, 1, 600)), bWentDark ? TEXT("went dark") : TEXT("moved off toward the station"));
}

bool FS47NightLog::SelfLine(const FString& Text) { return Text.StartsWith(TEXT("One white light low on the ground")) || MissLineIs(Text); }

// ---------- DARK-NIGHT-20261205 (N-76) ----------

bool FS47NightLog::DarkOn() { return S47NightLogLocal::CvDark.GetValueOnAnyThread() != 0; }

bool FS47NightLog::DarkDue(int32 Nt, double LitSec, double OutMin, double DistM, bool bWork)
{
	return DarkOn() && !bWork && Nt >= 15 && LitSec < 60.0 && OutMin >= 20.0 && DistM >= 800.0;
}

FString FS47NightLog::MissLine(double Deg)
{
	const int32 Brg = S47NightLogLocal::NoFortySeven(FMath::RoundToInt(FMath::Fmod(FMath::Fmod(Deg, 360.0) + 360.0, 360.0)) % 360);
	return FString::Printf(TEXT("Something on foot without a light, near the %03d line from the station. Lost it."), Brg % 360);
}

bool FS47NightLog::MissLineIs(const FString& Text) { return Text.StartsWith(TEXT("Something on foot without a light")); }

bool FS47NightLog::DarkBefore(int32 Nt)
{
	if (Nt <= 1 || !DarkOn()) return false;
	if (S47UfoTropes::DarkNoted(Nt - 1)) return true;
	// at 06:00 the Hive may plan before CloseSeen has run: then the night's own count says it (the same test CloseSeen makes)
	const FS47NightLog* L = Live();
	return L && L->Night == Nt - 1 && L->DarkNow();
}

// Every step: on foot in the open (the areas N-69 uses, never inside) 800 m or more from SARO after 22:00. Counts the seconds out, the seconds the
// flashlight burns in them, whether the work lights ever did, and whether the lamp was dead or missing (that voids the night). Keeps the longest stand
// without a light (120 s or more, within 10 m), else the longest stretch without a light, else the point farthest out.
void FS47NightLog::WatchDark(double Now)
{
	const double Dt = Now - DarkLast; DarkLast = Now;
	auto Out = [this]() { bDStand = bDBest = bRun = false; };
	if (Night < 15 || !DarkOn() || !M || !M->Night || !M->Night->Flashlight || !M->Freeform) { Out(); return; }
	const double Hour = (Now - (Night - 1) * 86400.0) / 3600.0;
	if (Dt <= 0.0 || Dt > 120.0 || Hour < 22.0 || Hour >= 30.0) { Out(); return; }
	double X = 0, Z = 0, H = 0; FString Area; bool bDrive = false;
	if (!S47FieldMap::Me(M, X, Z, H, Area, bDrive)) { Out(); return; }
	const double Dist = FVector2D::Distance(FVector2D(X, Z), FVector2D(S47Geo::SARO_IN_ROAD.X, S47Geo::SARO_IN_ROAD.Z));
	if (Dist < 800.0) { Out(); return; }
	if (M->Freeform->WorkLights && M->Freeform->WorkLights->Lit()) Dk.bWork = true;
	const bool bOutdoors = Area == TEXT("road") || Area == TEXT("saro") || Area == TEXT("diner") || Area == TEXT("station01"); // as N-69: no stand inside a building
	if (bDrive || !bOutdoors) { Out(); return; }
	Dk.OutSec += Dt;
	const double Deg = FS47Places::AzimuthOf(S47Geo::SARO_IN_ROAD.X, S47Geo::SARO_IN_ROAD.Z, X, Z);
	if (Dist > Dk.FarDist) { Dk.FarDist = Dist; Dk.FarDeg = Deg; Dk.FarClock = Now; }
	const FS47Flashlight& Fl = *M->Night->Flashlight;
	if (!Fl.bHave || Fl.Dead()) Dk.bVoid = true; // no lamp or a dead battery out there: the dark was not kept, it was forced
	if (Fl.bHave && Fl.bOn && !Fl.Dead()) { Dk.LitSec += Dt; bDStand = bDBest = bRun = false; return; }
	if (!bRun) { bRun = true; RunX = X; RunZ = Z; RunSince = Now; RunBest = false; }
	else if (Now - RunSince > Dk.RunSec) { Dk.RunSec = Now - RunSince; Dk.RunClock = RunSince; Dk.RunDist = FVector2D::Distance(FVector2D(RunX, RunZ), FVector2D(S47Geo::SARO_IN_ROAD.X, S47Geo::SARO_IN_ROAD.Z));
		Dk.RunDeg = FS47Places::AzimuthOf(S47Geo::SARO_IN_ROAD.X, S47Geo::SARO_IN_ROAD.Z, RunX, RunZ); }
	if (bDStand && FVector2D::Distance(FVector2D(X, Z), FVector2D(DsX, DsZ)) > 10.0) bDStand = bDBest = false;
	if (!bDStand) { bDStand = true; bDBest = false; DsX = X; DsZ = Z; DsSince = Now; return; }
	const double Secs = Now - DsSince;
	if (Secs >= 120.0 && (!Dk.bStop || Secs > Dk.StopSec || bDBest))
	{
		Dk.bStop = true; Dk.StopClock = DsSince; Dk.StopSec = Secs; Dk.DistM = Dist; Dk.Deg = Deg;
		bDBest = true;
	}
}

bool FS47NightLog::DarkPick(double& Clock, double& Deg, double& Dist) const
{
	if (Dk.bStop) { Clock = Dk.StopClock; Deg = Dk.Deg; Dist = Dk.DistM; return true; }
	if (Dk.RunSec > 0.0) { Clock = Dk.RunClock; Deg = Dk.RunDeg; Dist = Dk.RunDist; return true; }
	if (Dk.FarDist > 0.0) { Clock = Dk.FarClock; Deg = Dk.FarDeg; Dist = Dk.FarDist; return true; }
	return false;
}

bool FS47NightLog::DarkNow() const
{
	double C = 0, D = 0, Ds = 0;
	return Night > 0 && !bDevDark && !Dk.bVoid && DarkPick(C, D, Ds) && DarkDue(Night, Dk.LitSec, Dk.OutSec / 60.0, Ds, Dk.bWork) && !S47UfoTropes::Watched(Night);
}

bool FS47NightLog::SeenOutsideOn() { return S47NightLogLocal::CvSeen.GetValueOnAnyThread() != 0; }

bool FS47NightLog::OutsideDue(int32 Nt, int32 Seed, double StopMin, double DistM, bool bAtSaro)
{
	if (!SeenOutsideOn() || bAtSaro || Nt < 15 || StopMin < 3.0 || DistM < 800.0) return false;
	if (Nt <= 21) return ((Nt + FMath::Abs(Seed)) & 1) == 0; // week 3: every other night
	return true;
}

// Every step: the player in the open (not at the wheel) with the flashlight lit and standing still: one stand; the longest tonight is kept.
void FS47NightLog::WatchOutside(double Now)
{
	if (Night <= 0 || !SeenOutsideOn() || !M || !M->Night || !M->Night->Flashlight) { bStand = bStandBest = false; return; }
	double X = 0, Z = 0, H = 0; FString Area; bool bDrive = false;
	const bool bMe = S47FieldMap::Me(M, X, Z, H, Area, bDrive);
	const FS47Flashlight& Fl = *M->Night->Flashlight;
	const bool bLit = Fl.bHave && Fl.bOn && !Fl.Dead();
	if (bStand && (Now < StandLast || Now - StandLast > 120.0)) bStand = bStandBest = false; // a rest or a wait: no stand to keep
	const bool bOutdoors = Area == TEXT("road") || Area == TEXT("saro") || Area == TEXT("diner") || Area == TEXT("station01"); // no stand inside a building
	const bool bOk = bMe && !bDrive && bLit && bOutdoors;
	const double Away = bStand && bMe ? FVector2D::Distance(FVector2D(X, Z), FVector2D(StandX, StandZ)) : 0.0;
	if (bStand && (!bOk || Away > 10.0))
	{
		// over: the light went out where they stood (dark), or they walked or drove off with it lit
		if (bStandBest && bMe && !bDrive && !bLit && Away <= 10.0) Best.bDark = true;
		bStand = bStandBest = false;
	}
	if (!bOk) return;
	if (!bStand) { bStand = true; bStandBest = false; StandX = X; StandZ = Z; StandSince = StandLast = Now; return; }
	StandLast = Now;
	const double Secs = StandLast - StandSince;
	const double Dist = FVector2D::Distance(FVector2D(X, Z), FVector2D(S47Geo::SARO_IN_ROAD.X, S47Geo::SARO_IN_ROAD.Z));
	if (Secs >= 180.0 && Dist >= 800.0 && (!Best.bHave || Secs > Best.Seconds || bStandBest))
	{
		Best.bHave = true; Best.bDark = false; Best.Clock = StandSince; Best.Seconds = Secs; Best.DistM = Dist;
		Best.Deg = FS47Places::AzimuthOf(S47Geo::SARO_IN_ROAD.X, S47Geo::SARO_IN_ROAD.Z, X, Z);
		if (!bStandBest) Best.Place = PlaceNow();
		bStandBest = true;
	}
}

// At 06:00, before the sheet is gathered: the longest stand, when the night is due it and nothing else has watched the player tonight.
void FS47NightLog::CloseSeen()
{
	const bool bDev = bDevSeen;
	// DARK-NIGHT-20261205 (N-76): a dark night has the miss line in place of the light line, and takes the night's Watched
	bool bMissed = false;
	double MissClock = 0, MissDeg = 0, MissDist = 0;
	if (Night > 0 && M && M->Freeform && DarkOn() && DarkPick(MissClock, MissDeg, MissDist) && (bDevDark || DarkNow()))
	{
		const FString At = OutsideClock(MissClock);
		const FString Text = MissLine(MissDeg);
		if (S47Script::LintText(Text).IsEmpty())
		{
			if (Lines.Num() >= 60) { const int32 Drop = Lines.FindLastByPredicate([](const FLine& L) { return L.Part == EPart::Seen && !SelfLine(L.Text); }); Lines.RemoveAt(Drop != INDEX_NONE ? Drop : Lines.Num() - 1); }
			Add(MissClock, EPart::Seen, Text, At);
			if (Lines.Num() && MissLineIs(Lines.Last().Text)) Lines.Last().Place = TEXT("place not noted");
			bMissed = true;
			// STUDY-20261205 (N-74 with N-76): the dark night takes the night like the gate's own items (DarkNow asked it first), but it is
			// no study: no Lamp entry (Best is let go below), and NoteStudy writes nothing more for a DarkNoted night
			if (!bDevDark) { S47UfoTropes::NoteWatched(Night, TEXT("night log: unseen")); S47UfoTropes::NoteDark(Night); }
			UE_LOG(LogS47NightLog, Display, TEXT("S47: night log: the player went unseen (night %d, lamp %d s, %d min out); lost at %s, %03d%s"), Night, FMath::RoundToInt32(Dk.LitSec), FMath::RoundToInt32(Dk.OutSec / 60.0), *At,
				S47NightLogLocal::NoFortySeven(FMath::RoundToInt(MissDeg) % 360), bDevDark ? TEXT(" (F10)") : TEXT(""));
		}
	}
	if (bMissed) Best = FSeenStop();
	if (Best.bHave && SeenOutsideOn() && Night > 0 && M && M->Freeform)
	{
		const bool bDue = bDev || (OutsideDue(Night, M->Freeform->Seed(), Best.Seconds / 60.0, Best.DistM, false) && !S47UfoTropes::Watched(Night));
		if (bDue)
		{
			const FString At = OutsideClock(Best.Clock);
			const FString Text = OutsideLine(Best.Clock, FMath::RoundToInt(Best.Seconds / 60.0), Best.DistM / 1000.0, Best.Deg, Best.bDark);
			if (S47Script::LintText(Text).IsEmpty())
			{
				// a full night keeps this one: the last line the night had is let go for it
				if (Lines.Num() >= 60) { const int32 Drop = Lines.FindLastByPredicate([](const FLine& L) { return L.Part == EPart::Seen && !SelfLine(L.Text); }); Lines.RemoveAt(Drop != INDEX_NONE ? Drop : Lines.Num() - 1); }
				Add(Best.Clock, EPart::Seen, Text, At);
				if (Lines.Num() && SelfLine(Lines.Last().Text)) Lines.Last().Place = Best.Place.IsEmpty() ? FString(TEXT("place not noted")) : Best.Place;
				if (!bDev) S47UfoTropes::NoteWatched(Night, TEXT("night log: seen from outside"));
				if (!bDev) // STUDY-20261205 (N-74a, s47.study.OneGate): in the log of being studied, where the player stood (from SARO by its km and bearing)
				{
					const double Rad = FMath::DegreesToRadians(Best.Deg);
					const FVector2D Stood(S47Geo::SARO_IN_ROAD.X + FMath::Sin(Rad) * Best.DistM, S47Geo::SARO_IN_ROAD.Z - FMath::Cos(Rad) * Best.DistM);
					S47UfoTropes::NoteStudy(Night, S47Dossier::EStudy::Lamp, Best.Clock, &Stood, FMath::RoundToInt(Best.Seconds / 60.0), Best.Place);
				}
				UE_LOG(LogS47NightLog, Display, TEXT("S47: night log: the player on the sheet as a sighting (night %d, %s, %d min, %.1f km %03d)"), Night, *At, FMath::RoundToInt32(Best.Seconds / 60.0), Best.DistM / 1000.0,
					S47NightLogLocal::NoFortySeven(FMath::RoundToInt(Best.Deg) % 360));
			}
		}
	}
	Best = FSeenStop(); bStand = bStandBest = bDevSeen = false;
	Dk = FDarkNote(); bDStand = bDBest = bRun = bDevDark = false;
}

bool FS47NightLog::DevTypeMissed()
{
	if (!M || !M->Freeform || !DarkOn()) return false;
	const int32 Nt = Night > 0 ? Night : FS47FreeformSession::NightOf(M->Freeform->Clock());
	Best = FSeenStop();
	Dk = FDarkNote(); Dk.bStop = true; Dk.LitSec = 12; Dk.OutSec = 41 * 60.0; Dk.DistM = 2000; Dk.Deg = 254; Dk.StopClock = DuskOf(Nt) + (6 * 60 + 12) * 60.0; Dk.StopSec = 300;
	bDevDark = true;
	return DevTypeNow();
}

bool FS47NightLog::DevTypeSeenOutside()
{
	if (!M || !M->Freeform) return false;
	const int32 Nt = Night > 0 ? Night : FS47FreeformSession::NightOf(M->Freeform->Clock());
	Best.bHave = true; Best.bDark = true; Best.Place = TEXT("near the highway"); Best.Clock = DuskOf(Nt) + (4 * 60 + 14) * 60.0; Best.Seconds = 660; Best.DistM = 3200; Best.Deg = 254;
	bDevSeen = true;
	return DevTypeNow();
}

void FS47NightLog::Step(double Dt)
{
	static_cast<void>(Dt);
	if (!M || !M->Freeform || !M->Freeform->Active()) return;
	auto& Fs = *M->Freeform;
	const double ClockNow = Fs.Clock();
	if (!bPrimed) { Prime(); LastClock = ClockNow; }
	// A night the sheet keeps begins at dusk; the first one too, once the first shift is done.
	const int32 Nt = FS47FreeformSession::NightOf(ClockNow);
	if (Night <= 0 && !Fs.InTutorial() && ClockNow >= DuskOf(Nt) && ClockNow < SixOf(Nt) && !Find(Nt)) Open(Nt, FMath::Max(DuskOf(Nt), FMath::Min(LastClock, ClockNow)));
	const bool bTakenNow = Fs.Taken && Fs.Taken->Busy();
	bool bLost = bDevLost || bTakenNow || bWasTaken;
	Watch(ClockNow, bLost);
	// The clock jumped: a rest or a wait, work that takes time, or time nobody can account for.
	const double Jump = ClockNow - LastClock;
	if (Night > 0 && Jump > 5 * 60)
	{
		const double A = FMath::Max(LastClock, From), B = FMath::Min(ClockNow, SixOf(Night));
		const bool bWasStuck = bStuck, bWasFlat = bFlat, bWasHot = bHot;
		const bool bFixed = Fs.Care && ((bWasStuck && !Fs.Care->Stuck()) || (bWasFlat && !Fs.Care->Flat()) || (bWasHot && !Fs.Care->Hot()));
		if (B > A)
		{
			const FString Between = S47NightLogLocal::ClockOf(A) + TEXT(" to ") + S47NightLogLocal::ClockOf(B);
			if (bLost) Add(A, EPart::Time, Between + TEXT(" not accounted for (") + S47NightLogLocal::Span(B - A) + TEXT(")."), TEXT("-"));
			else if (bFixed && Fs.Budget() < LastCash) Add(A, EPart::Gear, FString::Printf(TEXT("County tow for the truck, %s, $%d."), *S47NightLogLocal::Span(B - A), LastCash - Fs.Budget()));
			else if (bFixed && bWasStuck && !Fs.Care->Stuck()) Add(A, EPart::Gear, TEXT("Dug the truck out of the sand (") + S47NightLogLocal::Span(B - A) + TEXT(")."));
			else if (bFixed && bWasFlat && !Fs.Care->Flat()) Add(A, EPart::Gear, TEXT("Changed the wheel (") + S47NightLogLocal::Span(B - A) + TEXT(")."));
			else if (B - A >= 30 * 60) Add(A, EPart::Time, TEXT("Off watch ") + Between + TEXT("."), TEXT("-"));
		}
	}
	if (Fs.Care) { bStuck = Fs.Care->Stuck(); bFlat = Fs.Care->Flat(); bHot = Fs.Care->Hot(); }
	bDevLost = false;
	bWasTaken = bTakenNow;
	// The money, as it moves tonight.
	const int32 Cash = Fs.Budget();
	if (Night > 0) { if (Cash > LastCash) CashIn += Cash - LastCash; else CashOut += LastCash - Cash; }
	LastCash = Cash;
	// CHAIN-2-20261109: field allowance is what comes off the week's cap (FS47FreeformSession::EarnSide); the cap filling again is no money.
	const int32 SideLeft = Fs.SideLeftThisWeek();
	if (Night > 0 && LastSideLeft >= 0 && SideLeft < LastSideLeft) Side += LastSideLeft - SideLeft;
	LastSideLeft = SideLeft;
	LastClock = ClockNow;
	if (Night > 0 && ClockNow >= SixOf(Night)) Close(ClockNow);
	Receive(ClockNow);
}

FString FS47NightLog::DayThreeReceiverCheck() const
{
	if (!M || !M->Freeform) return FString();
	const auto* Day = M->Freeform->DayThreeReference();
	if (!Day) return FString();
	const auto Reading = [](const FS47FreeformSession::FJob& Job)
	{
		FString Line = FString::Printf(TEXT("original %s at %s. Pointing response %.0f%%, gain %.1f, bandwidth %.1f"),
			*Job.Id, *S47NightLogLocal::ClockOf(Job.ReferenceClock), Job.ReceivedLevel * 100., Job.RecordingGain, Job.RecordingBandwidth);
		if (Job.ReferenceTunedMHz > 0.) Line += FString::Printf(TEXT(", %.3f MHz"), Job.ReferenceTunedMHz);
		return Line + TEXT(".");
	};
	FString Report = TEXT("3C 286 RECEIVER CHECK\nDaylight ") + Reading(*Day);
	const auto* Evening = M->Freeform->DayThreeReference(true);
	if (!Evening) return Report + TEXT("\nOnly the daylight baseline is on file.");
	Report += TEXT("\nEvening ") + Reading(*Evening);
	if (Day->ReferenceTunedMHz <= 0. || Evening->ReferenceTunedMHz <= 0.)
		return Report + TEXT("\nTuned frequency missing from the record. Keep the readings separate.");
	if (Day->RecordingQuality < FS47FreeformSession::PoorRecordQuality || Evening->RecordingQuality < FS47FreeformSession::PoorRecordQuality)
		return Report + TEXT("\nOne recording was too weak for comparison.");
	if (!FMath::IsNearlyEqual(Day->RecordingGain, Evening->RecordingGain, 0.01)
		|| !FMath::IsNearlyEqual(Day->RecordingBandwidth, Evening->RecordingBandwidth, 0.01)
		|| !FMath::IsNearlyEqual(Day->ReferenceTunedMHz, Evening->ReferenceTunedMHz, 0.0005))
		return Report + TEXT("\nReceiver settings differed. Keep the readings separate.");
	const int32 Difference = FMath::RoundToInt(Evening->ReceivedLevel * 100.) - FMath::RoundToInt(Day->ReceivedLevel * 100.);
	return Report + (Difference == 0 ? FString(TEXT("\nThe array reproduced its daylight response on this target to the nearest percent."))
		: FString::Printf(TEXT("\nPointing response changed by %+d percentage points. Check the array pointing before attributing the change to a source."), Difference));
}

FS47NightLog::FNight FS47NightLog::Gather() const
{
	FNight Got;
	Got.Night = Night;
	auto& Fs = *M->Freeform;
	Got.From = S47Game::DateLine(Fs.DateOfDay(Night));
	Got.To = S47Game::DateLine(Fs.DateOfDay(Night + 1));
	Got.CashFrom = CashFrom; Got.CashTo = Fs.Budget(); Got.In = CashIn; Got.Out = CashOut; Got.Carried = Fs.Arrears();
	Got.Lines = Lines;
	Got.Lines.Sort([](const FLine& A, const FLine& B) { return A.Clock < B.Clock; });
	// The gear's own complaints, counted.
	if (Flickers > 0) Got.Lines.Add({ SixOf(Night), EPart::Gear, FString(), Flickers == 1 ? FString(TEXT("Flashlight cut out once.")) : FString::Printf(TEXT("Flashlight cut out %d times."), Flickers) });
	if (Drifts > 0) Got.Lines.Add({ SixOf(Night), EPart::Gear, FString(), Drifts == 1 ? FString(TEXT("Walkie and truck radio lost the channel once.")) : FString::Printf(TEXT("Walkie and truck radio lost the channel %d times."), Drifts) });
	if (Coughs > 0) Got.Lines.Add({ SixOf(Night), EPart::Gear, FString(), Coughs == 1 ? FString(TEXT("Truck engine missed once.")) : FString::Printf(TEXT("Truck engine missed %d times."), Coughs) });
	if (Jumps > 0) Got.Lines.Add({ SixOf(Night), EPart::Time, FString(), Jumps == 1 ? FString(TEXT("Watch and dash clock jumped once, then came right.")) : FString::Printf(TEXT("Watch and dash clock jumped %d times, then came right."), Jumps) });
	// Tonight's work as the record has it.
	int32 Older = 0;
	for (const auto& J : Fs.Jobs())
	{
		if (J.CaseTest >= 0 || J.bDuplicateRejected) continue;
		if (J.Day < Night) { Older += J.Stage != FS47FreeformSession::EJobStage::Filed ? 1 : 0; continue; }
		if (J.Day != Night) continue;
		const FString Name = FString::Printf(TEXT("%s, %s"), *J.Id, FS47Observing::Runs()[FMath::Clamp(J.Source, 0, FS47Observing::Runs().Num() - 1)].Source);
		if (J.Stage == FS47FreeformSession::EJobStage::Filed)
		{
			if (J.RecordingSoundVersion >= 2 && J.RecordingQuality < FS47FreeformSession::PoorRecordQuality) Got.Work.Add(FString::Printf(TEXT("%s: filed, but the recording will not read (quality %.2f)."), *Name, J.RecordingQuality));
			if (J.bDocked) Got.Work.Add(FString::Printf(TEXT("%s: filed at half rate."), *Name));
			if (J.bAnomaly) Got.Work.Add(FString::Printf(TEXT("%s: result off normal, both measurements kept."), *Name));
		}
		else if (J.Stage >= FS47FreeformSession::EJobStage::Recorded) Got.Work.Add(FString::Printf(TEXT("%s: recorded, not filed."), *Name));
		else Got.Work.Add(FString::Printf(TEXT("%s: not recorded."), *Name));
	}
	if (Older > 0) Got.Work.Add(FString::Printf(TEXT("%d older %s still open."), Older, Older == 1 ? TEXT("job") : TEXT("jobs")));
	// CHAIN-2-20261109: DELIVERED
	Got.Side = Side; Got.SideLeft = Fs.SideLeftThisWeek();
	for (const FString& Key : Fs.FindingIdsFrom(FMath::Max(1, Night))) Got.bSameNight |= Key.StartsWith(TEXT("field-registration.")) && Fs.FindingText(Key).Contains(FS47FreeformSession::SameNightMark);
	if (bOpenKnown) for (const FS47KitOffer& O : FS47Openings::Defs())
		if (!OpenAtDusk.Contains(O.Id) && !Fs.HasKit(O.Id) && Fs.KitWaits(O.Id).IsEmpty()) Got.Opened.Add(FString::Printf(TEXT("%s ($%d)"), O.Title, Fs.KitPrice(O.Id)));
	Got.Ward = WardLine();
	if (Night == 3)
	{
		const FString Check = DayThreeReceiverCheck();
		if (!Check.IsEmpty()) Got.Work.Insert(Check, 0);
		for (const FString& Key : Fs.FindingIdsFrom(Night))
		{
			if (!Key.StartsWith(TEXT("lights_trace_landing_d")) || Fs.FindingDay(Key) != Night) continue;
			Got.Ward += TEXT("\nLANDING FIELD RECORD   ") + Fs.FindingText(Key);
			Got.ReceiptAttachment = TEXT("I have the four ground marks on file. The cause remains open.");
			if (Fs.DayThreeReference(true) && !Check.IsEmpty())
				Got.ReceiptAttachment += TEXT(" Keep both 3C 286 originals. Your station readings are on file.");
			else if (!Check.IsEmpty())
				Got.ReceiptAttachment += TEXT(" Keep the daylight original. I have the baseline reading.");
			break;
		}
	}
	return Got;
}

void FS47NightLog::Close(double ClockNow)
{
	if (Night <= 0 || !M || !M->Freeform) return;
	CloseSeen();
	const FNight Done = Gather();
	FSheet Sh;
	Sh.Night = Night;
	Sh.Title = FString::Printf(TEXT("Night log, night of %s"), *Done.From);
	Sh.Page = Type(Done);
	Sh.Remark = RemarkFor(Done);
	if (!Done.ReceiptAttachment.IsEmpty()) Sh.Remark += TEXT(" ") + Done.ReceiptAttachment;
	Sh.Typed = ClockNow;
	Sh.Facts = Done.Lines;
	for (const FString& Job : Done.Work) Sh.Facts.Add({ SixOf(Night), EPart::Work, FString(), Job });
	if (Sh.Facts.Num() > 40) Sh.Facts.SetNum(40);
	Logs.Add(Sh);
	File(Sh);
	int32 NSeen = 0, NTime = 0, NGear = 0;
	for (const FLine& L : Done.Lines) { NSeen += L.Part == EPart::Seen; NTime += L.Part == EPart::Time; NGear += L.Part == EPart::Gear; }
	UE_LOG(LogS47NightLog, Display, TEXT("S47: night log %d typed: %d seen and heard, %d time, %d equipment, %d work, $%d to $%d"), Night, NSeen, NTime, NGear, Done.Work.Num(), Done.CashFrom, Done.CashTo);
	UE_LOG(LogS47NightLog, Display, TEXT("S47: night log %d page: %s"), Night, *Sh.Page.Replace(TEXT("\n"), TEXT(" | ")));
	if (M->UI && M->Freeform->Clock() < SixOf(Night) + 3 * 3600) M->UI->Toast(TEXT("06:00. The night log is typed: Documents, in your notebook. OPS can telex it to Dr. Ward."), 6);
	Night = 0; Lines.Reset(); Flickers = Drifts = Coughs = Jumps = 0; Side = 0;
	M->RequestAutosave();
}

void FS47NightLog::File(const FSheet& Sh) const
{
	if (!M || !M->Story) return;
	FString Page = Sh.Page;
	// The calendar date of a moment: the clock's day count from midnight (shift days turn at 08:00, dates at midnight).
	const auto Dated = [this](double Clock) { return M->Freeform ? S47Game::DateLine(M->Freeform->DateOfDay(int32(FMath::FloorToDouble(Clock / 86400.0)) + 1)) : FString(); };
	if (Sh.Sent >= 0) Page += FString::Printf(TEXT("\n\nTELEXED TO DR. WARD'S OFFICE %s, %s."), *S47NightLogLocal::ClockOf(Sh.Sent), *Dated(Sh.Sent));
	if (Sh.Read >= 0) Page += FString::Printf(TEXT("\nRECEIVED %s, %s. %s  W."), *S47NightLogLocal::ClockOf(Sh.Read), *Dated(Sh.Read), *Sh.Remark);
	FS47Doc D;
	D.Id = S47NightLogLocal::DocPrefix + FString::FromInt(Sh.Night);
	D.Title = Sh.Title;
	D.Kind = TEXT("typed");
	D.Stamp = Sh.Read >= 0 ? TEXT("INITIALED") : Sh.Sent >= 0 ? TEXT("TELEXED") : TEXT("NIGHT LOG");
	D.Page = Page;
	D.Transcript = Page;
	M->Story->AddDoc(D);
}

bool FS47NightLog::Send(int32 Nt)
{
	FSheet* Sh = Find(Nt);
	if (!Sh || Sh->Sent >= 0 || !M || !M->Freeform) return false;
	Sh->Sent = M->Freeform->Clock();
	File(*Sh);
	if (M->Audio) { M->Audio->Beep(1180.f, .05f, .04f); M->Audio->Beep(1180.f, .05f, .04f, .09f); M->Audio->Beep(1180.f, .05f, .04f, .18f); }
	if (M->UI) M->UI->Toast(FS47Predecessor::WardHours(M->Freeform->Clock()) ? TEXT("Night log telexed. Dr. Ward's office will initial it.") : TEXT("Night log telexed. Dr. Ward's office opens at 08:00."), 5);
	UE_LOG(LogS47NightLog, Display, TEXT("S47: night log %d telexed at %s"), Nt, *S47NightLogLocal::ClockOf(Sh->Sent));
	M->RequestAutosave();
	return true;
}

void FS47NightLog::Receive(double ClockNow)
{
	// Her office reads the telex in office hours, half an hour after it comes in at the soonest.
	if (!FS47Predecessor::WardHours(ClockNow)) return;
	for (FSheet& Sh : Logs)
	{
		if (Sh.Sent < 0 || Sh.Read >= 0 || ClockNow < Sh.Sent + 30 * 60) continue;
		Sh.Read = ClockNow;
		// TELEX-20261109: the receipt prints on the telex; the sheet in the notebook has her line once it is torn off (Received). A full
		// machine files it at once, as before.
		const auto Dated = [this](double Clock) { return M->Freeform ? S47Game::DateLine(M->Freeform->DateOfDay(int32(FMath::FloorToDouble(Clock / 86400.0)) + 1)) : FString(); };
		const FString Page = FString::Printf(TEXT("DR. WARD'S OFFICE\nTO SARO NIGHT OPERATOR\nRE NIGHT LOG, NIGHT OF %s\n\nRECEIVED %s, %s.\n%s\n\nW."),
			*S47Game::DateLine(M->Freeform->DateOfDay(Sh.Night)), *S47NightLogLocal::ClockOf(ClockNow), *Dated(ClockNow), *Sh.Remark);
		if (M->Freeform->QueueTelex(ReceiptId(Sh.Night), FString::Printf(TEXT("Dr. Ward's office: night log of %s"), *S47Game::DateLine(M->Freeform->DateOfDay(Sh.Night))), TEXT("TELEX / INITIALED"), Page))
		{
			if (M->UI) M->UI->Toast(TEXT("In the control room, the telex starts up: Dr. Ward's office."), 5);
		}
		else
		{
			File(Sh);
			if (M->UI) M->UI->Toast(TEXT("Dr. Ward's office initialed your night log. Her note is on it."), 5);
		}
		UE_LOG(LogS47NightLog, Display, TEXT("S47: night log %d initialed at %s: %s (%d initialed)"), Sh.Night, *S47NightLogLocal::ClockOf(ClockNow), *Sh.Remark, ReadCount());
		M->RequestAutosave();
	}
}

void FS47NightLog::Received(int32 Nt)
{
	if (const FSheet* Sh = Find(Nt); Sh && Sh->Read >= 0) File(*Sh);
}

void FS47NightLog::OpsRows(TArray<TSharedRef<SWidget>>& Into)
{
	if (!M || !M->Freeform) return;
	namespace FT = S47FreeformTerminal;
	const double Clock = M->Freeform->Clock();
	if (Clock >= DuskOf(3) && Clock < SixOf(3))
	{
		const FString Check = DayThreeReceiverCheck();
		if (!Check.IsEmpty()) Into.Add(FT::Small(Check));
	}
	if (Logs.IsEmpty()) return;
	TArray<S47Kit::FW> Col;
	int32 Shown = 0;
	for (int32 I = Logs.Num() - 1; I >= 0 && Shown < 3; --I)
	{
		const FSheet& Sh = Logs[I];
		if (Sh.Sent >= 0 || M->Freeform->Clock() - Sh.Typed > 7 * 86400.0) continue;
		++Shown;
		const int32 Nt = Sh.Night;
		Col.Add(FT::Button(FString::Printf(TEXT("TELEX TO DR. WARD / NIGHT OF %s"), *S47Game::DateLine(M->Freeform->DateOfDay(Nt))), [this, Nt]
		{
			Send(Nt);
			if (M && M->Freeform) M->Freeform->OpenOperations();
		}, Shown == 1));
	}
	const int32 Got = ReadCount();
	const FSheet* Last = nullptr;
	for (const FSheet& Sh : Logs) if (Sh.Sent >= 0 && (!Last || Sh.Sent > Last->Sent)) Last = &Sh;
	FString Status = FString::Printf(TEXT("Initialed by Dr. Ward's office: %d."), Got);
	// TELEX-20261109: what came back is read off the telex first
	if (Last && Last->Read >= 0 && M->Freeform->OnTelex(ReceiptId(Last->Night))) Status += TEXT(" Her office's receipt for the last is on the telex.");
	else if (Last) Status += Last->Read >= 0 ? FString::Printf(TEXT(" The last came back with a note on it: \"%s\""), *Last->Remark) : FString(TEXT(" The last is waiting for her office (08:00 to 21:00)."));
	Col.Add(FT::Small(Status));
	Into.Add(FT::Panel(TEXT("NIGHT LOG"), S47Kit::Col(Col)));
}

// ---------- the developer's menu ----------

bool FS47NightLog::DevTypeNow()
{
	if (!M || !M->Freeform) return false;
	if (!bPrimed) { Prime(); LastClock = M->Freeform->Clock(); }
	if (Night <= 0)
	{
		const int32 Nt = FS47FreeformSession::NightOf(M->Freeform->Clock());
		if (Find(Nt)) Logs.RemoveAll([Nt](const FSheet& Sh) { return Sh.Night == Nt; });
		Open(Nt, FMath::Min(M->Freeform->Clock(), DuskOf(Nt)));
	}
	Close(M->Freeform->Clock());
	return DevOpenLast();
}

void FS47NightLog::DevLostTime(double Minutes)
{
	if (!M || !M->Freeform) return;
	bDevLost = true;
	M->Freeform->TestAdvance(FMath::Max(6., Minutes) * 60.0);
}

bool FS47NightLog::DevOpenLast() const
{
	if (Logs.IsEmpty() || !M || !M->Story || !M->UI) return false;
	const FString Id = S47NightLogLocal::DocPrefix + FString::FromInt(Logs.Last().Night);
	for (const FS47Doc& D : M->Story->Docs()) if (D.Id == Id) { M->UI->Document(D); return true; }
	return false;
}

// ---------- the self-test ----------

bool FS47NightLog::SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("night log: ") + What); };
	Check(DuskOf(1) == 19 * 3600. && SixOf(1) == 30 * 3600. && FS47FreeformSession::NightOf(SixOf(3) - 1) == 3 && FS47FreeformSession::NightOf(DuskOf(3)) == 3, TEXT("a night runs from 19:00 to 06:00 and is the shift day it began on"));
	{
		FString At;
		const FString A = Lead(TEXT("At 02:14 lights came down out on the land, about 112 degrees from SARO, give or take 7, and went out on the ground. More after."), At);
		Check(At == TEXT("02:14") && A.StartsWith(TEXT("Lights came down")) && A.EndsWith(TEXT("ground.")) && !A.Contains(TEXT("More after")), TEXT("a record's time goes in the margin and only its first sentence goes on the sheet"));
		FString None;
		const FString B = Lead(FString::ChrN(30, TEXT('a')) + TEXT(" ") + FString::ChrN(200, TEXT('b')), None);
		Check(None.IsEmpty() && B.Len() <= 112 && B.EndsWith(TEXT("...")), TEXT("a long record is cut short"));
	}
	{
		// SEEN-OUTSIDE-20261205 (N-69), in named parts
		bool bClean = true, bNo47 = true, bBrg = true;
		for (int32 Mi = 0; Mi < 60; ++Mi)
			for (int32 Deg = 0; Deg < 360; ++Deg)
			{
				const FString T = OutsideLine(0, Mi + 3, 3.2 + Deg * .013, Deg, (Mi + Deg) & 1);
				bClean &= S47Script::LintText(T).IsEmpty();
				bNo47 &= !T.Contains(TEXT("47")) && !T.Contains(TEXT("\u2014"));
			}
		bNo47 &= !OutsideLine(0, 5, 47.2, 90, false).Contains(TEXT("47")) && !OutsideLine(0, 5, 46.9, 90, false).Contains(TEXT("47"));
		for (int32 Mm = 0; Mm < 60; ++Mm) bNo47 &= !OutsideClock(23 * 3600. + Mm * 60. + 30).Contains(TEXT("47"));
		bBrg &= OutsideLine(0, 11, 3.2, 47, true).Contains(TEXT("at 048 ")) && OutsideLine(0, 11, 3.2, 46.6, true).Contains(TEXT("at 047 ")) == false && OutsideLine(0, 11, 3.2, 147, true).Contains(TEXT("at 148 "));
		Check(bClean && bNo47, TEXT("N-69 part 1: the line has no banned word, never 47 (minute, count, distance, bearing), no dash"));
		Check(bBrg && OutsideClock(23 * 3600. + 47 * 60.) == TEXT("23:48") && OutsideLine(0, 47, 3.2, 90, false).Contains(TEXT("stopped 48 minutes")), TEXT("N-69 part 2: 47 is written 48 (bearing 047 as 048, 147 as 148, minute :47 as :48, 47 min as 48)"));
		const FString Ex = OutsideLine(0, 11, 3.2, 254, true), Off = OutsideLine(0, 11, 3.2, 254, false);
		Check(Ex == TEXT("One white light low on the ground, 3.2 km at 254 from the station. It moved, stopped 11 minutes, then went dark.") && Off.EndsWith(TEXT("then moved off toward the station.")) && OutsideClock(23 * 3600. + 14 * 60.) == TEXT("23:14"), TEXT("N-69 part 3: the line as the ranking has it, with the other ending when the light was lit as they left"));
		bool bGate = true;
		for (int32 N = 1; N <= 40; ++N)
		{
			bGate &= !OutsideDue(N, 470047, 11, 3200, true) && !OutsideDue(N, 470047, 2.9, 3200, false) && !OutsideDue(N, 470047, 11, 799, false);
			if (N < 15) bGate &= !OutsideDue(N, 470047, 11, 3200, false);
		}
		int32 W3 = 0, W4 = 0;
		for (int32 N = 15; N <= 21; ++N) W3 += OutsideDue(N, 470047, 11, 3200, false);
		for (int32 N = 22; N <= 28; ++N) W4 += OutsideDue(N, 470047, 11, 3200, false);
		Check(bGate && W3 >= 3 && W3 <= 4 && W4 == 7, TEXT("N-69 part 4: never before night 15, under 3 min, under 800 m or at SARO; every other night in week 3, every night in week 4"));
		{
			FNight Wn; Wn.Night = 16;
			Wn.Lines.Add({ 0., EPart::Seen, TEXT("23:14"), Ex });
			const FString R = RemarkFor(Wn);
			{
				FNight Full; Full.Night = 16;
				for (int32 I = 0; I < 9; ++I) Full.Lines.Add({ 1000. + I, EPart::Seen, FString(), FString::Printf(TEXT("Thing %d."), I) });
				Full.Lines.Add({ 99999., EPart::Seen, TEXT("23:14"), Ex }); Full.Lines.Add({ 5., EPart::Gear, TEXT("20:00"), TEXT("Flashlight battery ran flat.") });
				const FString Pg = Type(Full);
				int32 Typed = 0; for (int32 I = 0; I < 9; ++I) Typed += Pg.Contains(FString::Printf(TEXT("Thing %d."), I));
				Check(Pg.Contains(TEXT("23:14  One white light")) && Typed == 5 && RemarkFor(Full).StartsWith(TEXT("The light at")) && KindOf(Ex) == TEXT("lights") && KindOf(Off) == TEXT("lights"), TEXT("N-69 part 5b: the self line always prints (first, counted in the six), Ward's line outranks the gear's, and it is a light, not the mains"));
			}
			Check(R == TEXT("The light at 23:14 was yours, I take it.") && S47Script::LintText(R).IsEmpty() && !R.Contains(TEXT("47")) && Type(Wn).Contains(TEXT("23:14  One white light low on the ground")), TEXT("N-69 part 5: the line is on the sheet at its minute and Ward's written remark names it"));
		}
		{
			FS47NightLog A(nullptr), B(nullptr);
			A.Night = 16; A.Best.bHave = true; A.Best.Clock = 1000; A.Best.Seconds = 660; A.Best.DistM = 3200; A.Best.Deg = 254; A.Best.bDark = true;
			B.Begin(S47J::Read(S47J::Write(A.Save())));
			const bool bKept = B.Best.bHave && B.Best.bDark && B.Best.Seconds == 660 && B.Best.DistM == 3200 && B.Best.Deg == 254 && B.Best.Clock == 1000;
			A.bDevSeen = true;
			FS47NightLog C(nullptr);
			C.Begin(S47J::Read(S47J::Write(A.Save())));
			A.Best = FSeenStop(); FS47NightLog D(nullptr); D.Begin(S47J::Read(S47J::Write(A.Save())));
			Check(bKept && !C.Best.bHave && !D.Best.bHave, TEXT("N-69 part 6: the stand survives a Continue; a dev stand and an older save have none"));
		}
		const int32 Was = S47NightLogLocal::CvSeen.GetValueOnAnyThread();
		S47NightLogLocal::CvSeen.AsVariable()->Set(0, ECVF_SetByCode);
		const bool bOff = !OutsideDue(16, 470047, 11, 3200, false) && !OutsideDue(25, 470047, 11, 3200, false) && !SeenOutsideOn();
		S47NightLogLocal::CvSeen.AsVariable()->Set(Was, ECVF_SetByCode);
		Check(bOff && SeenOutsideOn(), TEXT("N-69 part 7: s47.log.SeenFromOutside 0 gives no line (the gate and the watcher are shut)"));
		// DARK-NIGHT-20261205 (N-76), in named parts
		{
			bool bGateD = DarkDue(16, 59, 41, 2000, false) && !DarkDue(16, 61, 41, 2000, false) && !DarkDue(16, 60, 41, 2000, false) && !DarkDue(16, 12, 41, 2000, true)
				&& !DarkDue(16, 12, 19.9, 2000, false) && DarkDue(16, 12, 20, 2000, false) && !DarkDue(16, 12, 41, 799, false) && DarkDue(16, 12, 41, 800, false);
			for (int32 N = 1; N < 15; ++N) bGateD &= !DarkDue(N, 0, 60, 3000, false);
			Check(bGateD && DarkDue(15, 0, 60, 3000, false), TEXT("N-76 part 1: never before night 15; 59 s of light is a dark night, 61 s is not; work lights, under 800 m or under 20 min are not"));
			bool bCleanD = true, bNo47D = true;
			for (int32 Deg = 0; Deg < 720; ++Deg) { const FString T = MissLine(Deg * .5); bCleanD &= S47Script::LintText(T).IsEmpty(); bNo47D &= !T.Contains(TEXT("47")) && !T.Contains(TEXT("\u2014")); }
			for (int32 Mm = 0; Mm < 60; ++Mm) bNo47D &= !OutsideClock(25 * 3600. + Mm * 60. + 20).Contains(TEXT("47"));
			Check(bCleanD && bNo47D && MissLine(254) == TEXT("Something on foot without a light, near the 254 line from the station. Lost it.") && MissLine(47).Contains(TEXT("the 048 line")) && MissLine(147).Contains(TEXT("the 148 line")) && OutsideClock(25 * 3600. + 12 * 60.) == TEXT("01:12"), TEXT("N-76 part 2: the miss line as the ranking has it; no banned word, never 47 (047 is written 048, minute :47 as :48)"));
		}
		{
			FNight Wn; Wn.Night = 16;
			Wn.Lines.Add({ 0., EPart::Seen, TEXT("01:12"), MissLine(254) });
			const FString R = RemarkFor(Wn);
			FNight Full = Wn;
			for (int32 I = 0; I < 9; ++I) Full.Lines.Add({ 1000. + I, EPart::Seen, FString(), FString::Printf(TEXT("Thing %d."), I) });
			const FString Pg = Type(Full);
			Check(R == TEXT("Something without a light on your sheet at 01:12. Was that you as well?") && S47Script::LintText(R).IsEmpty() && !R.Contains(TEXT("47")) && Type(Wn).Contains(TEXT("01:12  Something on foot without a light")) && Pg.Contains(TEXT("01:12  Something on foot")) && SelfLine(MissLine(10)) && KindOf(MissLine(10)) == TEXT("lights"), TEXT("N-76 part 3: the miss line is on the sheet at its minute (always printed) and Ward's written remark asks whether it was the player as well"));
		}
		{
			FS47NightLog A(nullptr);
			A.Night = 16; A.Dk.bStop = true; A.Dk.LitSec = 12; A.Dk.OutSec = 2460; A.Dk.DistM = 2000; A.Dk.Deg = 254; A.Dk.StopClock = 90000; A.Dk.StopSec = 300; A.Dk.bWork = false;
			FS47NightLog B(nullptr); B.Begin(S47J::Read(S47J::Write(A.Save())));
			const bool bKeptD = B.Dk.bStop && B.Dk.LitSec == 12 && B.Dk.OutSec == 2460 && B.Dk.DistM == 2000 && B.Dk.Deg == 254 && B.Dk.StopClock == 90000 && B.Dk.StopSec == 300 && !B.Dk.bWork;
			A.bDevDark = true; FS47NightLog C(nullptr); C.Begin(S47J::Read(S47J::Write(A.Save())));
			S47UfoTropes::FRouteBook Bk, Back; Bk.Dark.Add(16); Bk.Dark.Add(21); Back.Load(Bk.Save());
			Check(bKeptD && !C.Dk.bStop && Back.Dark.Num() == 2 && Back.Dark.Contains(16) && Back.Dark.Contains(21) && !Back.Dark.Contains(17), TEXT("N-76 part 4: the night's count survives a Continue (a F10 stand does not), and the dark nights are kept with the route book"));
		}
		{
			FS47NightLog A(nullptr); A.Night = 16;
			double C = 0, Dg = 0, Ds = 0;
			const bool bNone = !A.DarkPick(C, Dg, Ds);
			A.Dk.FarDist = 1500; A.Dk.FarDeg = 90; A.Dk.FarClock = 5; const bool bFar = A.DarkPick(C, Dg, Ds) && Ds == 1500 && C == 5;
			A.Dk.RunSec = 600; A.Dk.RunClock = 9; A.Dk.RunDeg = 10; A.Dk.RunDist = 900; const bool bRunPick = A.DarkPick(C, Dg, Ds) && C == 9 && Ds == 900;
			A.Dk.bStop = true; A.Dk.StopClock = 7; A.Dk.Deg = 20; A.Dk.DistM = 1000; const bool bStandPick = A.DarkPick(C, Dg, Ds) && C == 7 && Ds == 1000;
			A.Dk.bVoid = true; A.Dk.bStop = true; A.Dk.OutSec = 3000;
			FS47NightLog B(nullptr); B.Begin(S47J::Read(S47J::Write(A.Save())));
			Check(bNone && bFar && bRunPick && bStandPick && B.Dk.bVoid && B.Dk.RunSec == 600 && B.Dk.FarDist == 1500 && !A.DarkNow(), TEXT("N-76 part 6: no stand still gives the longest stretch without a light, else the farthest point; a dead lamp voids the night; all of it survives a Continue"));
		}
		const int32 WasD = S47NightLogLocal::CvDark.GetValueOnAnyThread();
		S47NightLogLocal::CvDark.AsVariable()->Set(0, ECVF_SetByCode);
		const bool bOffD = !DarkOn() && !DarkDue(16, 0, 60, 3000, false) && !DarkBefore(17);
		S47NightLogLocal::CvDark.AsVariable()->Set(WasD, ECVF_SetByCode);
		Check(bOffD && DarkOn(), TEXT("N-76 part 5: s47.log.DarkNight 0 gives no dark night and no forgotten places (the gate, the line and DarkBefore are shut)"));
	}
	FNight Nt;
	Nt.Night = 4; Nt.From = TEXT("THU MAY 1"); Nt.To = TEXT("FRI MAY 2"); Nt.CashFrom = 142; Nt.CashTo = 167; Nt.In = 40; Nt.Out = 15;
	{
		const FString Quiet = Type(Nt);
		Check(Quiet.Contains(TEXT("NIGHT OF THU MAY 1 TO FRI MAY 2, 1986")) && Quiet.Contains(TEXT("Nothing out of the ordinary.")) && Quiet.Contains(TEXT("No faults.")) && Quiet.Contains(TEXT("$142 at dusk, $167 at 06:00. In $40, out $15.")), TEXT("a quiet night still gets its sheet, with the money"));
		Check(RemarkFor(Nt).Contains(TEXT("quiet night")), TEXT("Ward's line for a quiet night"));
		// CHAIN-2-20261109
		Check(Quiet.Contains(TEXT("\nDELIVERED\nMONEY   No field allowance tonight.\nOPENED  Nothing new.\nWARD    Nothing from out on the land tonight.\n")) && Quiet.Find(TEXT("\nDELIVERED\n")) < Quiet.Find(TEXT("\nACCOUNT\n")), TEXT("CHAIN-2: a quiet night still has its three lines of what it delivered, before the account"));
		FNight Paid = Nt;
		Paid.Side = 12; Paid.SideLeft = 23; Paid.bSameNight = true; Paid.Opened.Add(TEXT("Survey magnetometer, used ($40)")); Paid.Ward = TEXT("1 field record from out on the land tonight.");
		const FString Sheet = Type(Paid);
		Check(Sheet.Contains(FString::Printf(TEXT("MONEY   Field allowance tonight: $12, the same-night rate in it. $23 left of the week's $%d.\n"), FS47FreeformSession::SideCapNow())) && Sheet.Contains(TEXT("OPENED  On the stores list now: Survey magnetometer, used ($40).\n")) && Sheet.Contains(TEXT("WARD    1 field record from out on the land tonight.\n")),
			TEXT("CHAIN-2: the money tonight with what is left of the week's cap, what opened on the stores list, and how it counts for Ward"));
	}
	for (int32 I = 0; I < 8; ++I) Nt.Lines.Add({ 23 * 3600. + I * 60, EPart::Seen, FString::Printf(TEXT("%02d:%02d"), 23, I), FString::Printf(TEXT("Thing %d."), I) });
	Nt.Lines.Add({ 26 * 3600., EPart::Time, FString(), TEXT("02:10 to 03:55 not accounted for (1 hr 45 min).") });
	Nt.Lines.Add({ 25 * 3600., EPart::Gear, TEXT("01:00"), TEXT("Flashlight battery ran flat.") });
	Nt.Work.Add(TEXT("J-1, Virgo A: filed, but the recording will not read (quality 0.21)."));
	{
		const FString Busy = Type(Nt);
		Check(Busy.Contains(TEXT("23:05  Thing 5.")) && !Busy.Contains(TEXT("Thing 6.")) && Busy.Contains(TEXT("And 2 more in the field records.")), TEXT("six things seen at most, the rest counted"));
		Check(Busy.Contains(TEXT("not accounted for")) && Busy.Contains(TEXT("01:00  Flashlight battery ran flat.")) && Busy.Contains(TEXT("will not read")), TEXT("time, equipment and work each in their own part"));
		Check(RemarkFor(Nt).Contains(TEXT("WWVB")), TEXT("lost time comes first in Ward's line"));
		{
			// MANUS-20261129: Ward's reply to a night of sightings varies, never the same two nights running, and reads clean.
			FNight Sn; Sn.Lines.Add({ 23 * 3600., EPart::Seen, TEXT("23:00"), TEXT("Thing.") });
			bool bVary = true, bClean = true; FString Prev;
			const TCHAR* Seen[] = { TEXT("A light low over the flat."), TEXT("A figure by the fence."), TEXT("A hum from the array."), TEXT("Burn marks in the grass."), TEXT("Thing.") };
			for (const TCHAR* What : Seen)
				for (int32 N = 1; N <= 12; ++N)
				{
					Sn.Night = N; Sn.Lines[0].Text = What;
					const FString R = RemarkFor(Sn);
					bVary &= R != Prev; // same kind, consecutive nights
					bClean &= S47Script::LintText(R).IsEmpty() && !R.Contains(TEXT("\u2014")) && !R.Contains(TEXT("47"));
					Prev = R;
				}
			Check(bVary && bClean, TEXT("MANUS: Ward's reply to sightings differs night to night and has no dash, no 47 and passes the lint"));
			bool bAcross = true;
			for (int32 N = 1; N <= 12; ++N)
				for (int32 A = 0; A < 5; ++A)
					for (int32 B = 0; B < 5; ++B)
					{
						FNight X, Y; X.Night = N; Y.Night = N + 1;
						X.Lines.Add({ 0., EPart::Seen, FString(), Seen[A] }); Y.Lines.Add({ 0., EPart::Seen, FString(), Seen[B] });
						bAcross &= RemarkFor(X) != RemarkFor(Y);
					}
			Check(bAcross, TEXT("MANUS: no two consecutive nights give the same reply, whatever was seen"));
		}
		// The sheet says what was met, never what it was.
		bool bPlain = true;
		for (const TCHAR* Word : { TEXT("alien"), TEXT("UFO"), TEXT("abduct"), TEXT("Roswell 1947"), TEXT("visitor") }) bPlain &= !Busy.Contains(Word) && !RemarkFor(Nt).Contains(Word);
		Check(bPlain, TEXT("no conclusions on the sheet or in Ward's line"));
	}
	Check(S47NightLogLocal::Skipped(TEXT("taken-3")) && S47NightLogLocal::Skipped(TEXT("place_mine_needle")) && !S47NightLogLocal::Skipped(TEXT("cattle_ring_d4")) && S47NightLogLocal::Instrument(TEXT("bearing_d4")), TEXT("being taken is time, not a record; the instruments' findings are work"));
	{
		// Saved and read back: the sheets with where they have got to, and tonight's lines so far.
		FS47NightLog A(nullptr);
		FSheet Sh; Sh.Night = 3; Sh.Title = TEXT("Night log, night of WED APR 30"); Sh.Page = TEXT("SARO / NIGHT LOG"); Sh.Remark = TEXT("Keep it that way."); Sh.Typed = SixOf(3); Sh.Sent = SixOf(3) + 600; Sh.Read = SixOf(3) + 7200;
		A.Logs.Add(Sh);
		A.Night = 4; A.From = DuskOf(4); A.CashFrom = 90; A.CashIn = 15; A.Flickers = 2;
		A.Lines.Add({ DuskOf(4) + 3600, EPart::Seen, TEXT("20:00"), TEXT("A light low over the flat.") });
		A.Side = 8; A.bOpenKnown = true; A.OpenAtDusk.Add(TEXT("cot")); A.OpenAtDusk.Add(TEXT("flying carpet"));
		FS47NightLog B(nullptr);
		B.Begin(S47J::Read(S47J::Write(A.Save())));
		Check(B.Logs.Num() == 1 && B.ReadCount() == 1 && B.Logs[0].Sent == Sh.Sent && B.Night == 4 && B.CashFrom == 90 && B.CashIn == 15 && B.Flickers == 2 && B.Lines.Num() == 1 && B.Lines[0].At == TEXT("20:00"), TEXT("sheets, what Ward has had, and tonight so far survive a Continue"));
		Check(B.Side == 8 && B.bOpenKnown && B.OpenAtDusk.Num() == 1 && B.OpenAtDusk.Contains(TEXT("cot")), TEXT("CHAIN-2: tonight's field allowance and the stores list at dusk survive a Continue, nonsense dropped"));
		{
			auto Old = A.Save(); S47J::Obj(Old, TEXT("tonight"))->RemoveField(TEXT("side")); S47J::Obj(Old, TEXT("tonight"))->RemoveField(TEXT("open"));
			FS47NightLog Od(nullptr);
			Od.Begin(S47J::Read(S47J::Write(Old)));
			Check(Od.Night == 4 && Od.Side == 0 && !Od.bOpenKnown, TEXT("CHAIN-2: an older save's night has no field allowance and reads the stores list again"));
		}
		// D48-20261110 (D46-19): the EVENTS page: plain kinds, newest first, the player's own entries kept and an older save without them
		{
			Check(KindOf(TEXT("Lights came down over the flat.")) == TEXT("lights") && KindOf(TEXT("A low hum from the ridge.")) == TEXT("sounds") && KindOf(TEXT("Someone stood at the fence.")) == TEXT("figure")
				&& KindOf(TEXT("The mains went out.")) == TEXT("power") && KindOf(TEXT("Cattle bunched at the wire.")) == TEXT("animals") && KindOf(TEXT("A caller on 1420 AM.")) == TEXT("signal") && KindOf(TEXT("Dust.")) == TEXT("other"),
				TEXT("D46-19: a line gets a plain kind word from its words"));
			FS47NightLog OwnLog(nullptr);
			OwnLog.Begin(nullptr);
			FSheet OwnSheet; OwnSheet.Night = 2; OwnSheet.Page = TEXT("x");
			OwnSheet.Facts.Add({ DuskOf(2) + 3600, EPart::Seen, TEXT("20:00"), TEXT("A light low over the flat."), TEXT("Highway south") });
			OwnSheet.Facts.Add({ SixOf(2), EPart::Gear, FString(), TEXT("Flashlight cut out once.") });
			OwnSheet.Facts.Add({ SixOf(2), EPart::Work, FString(), TEXT("Job filed.") });
			OwnLog.Logs.Add(OwnSheet);
			OwnLog.Own.Add({ DuskOf(3) + 600, TEXT("sounds"), TEXT("Mesa Diner"), TEXT("It happened more than once.") });
			const TArray<FEvent> OwnList = OwnLog.Events();
			Check(OwnList.Num() == 2 && OwnList[0].bOwn && OwnList[0].Kind == TEXT("sounds") && OwnList[0].Place == TEXT("Mesa Diner") && OwnList[1].Kind == TEXT("lights") && OwnList[1].Place == TEXT("Highway south") && OwnList[0].Clock > OwnList[1].Clock,
				TEXT("D46-19: the events are the seen lines and the player's own, newest first; work and a night's gear count are not happenings"));
			FS47NightLog OwnBack(nullptr);
			OwnBack.Begin(S47J::Read(S47J::Write(OwnLog.Save())));
			const TArray<FEvent> OwnAgain = OwnBack.Events();
			Check(OwnAgain.Num() == 2 && OwnAgain[0].Text == TEXT("It happened more than once.") && OwnAgain[1].Place == TEXT("Highway south") && OwnBack.OwnCount() == 1 && !OwnBack.LogOwn(0, 0),
				TEXT("D46-19: the player's own entries and a line's place survive a save; logging needs a game"));
			auto OwnOld = OwnLog.Save(); OwnOld->RemoveField(TEXT("own"));
			FS47NightLog OwnBare(nullptr);
			OwnBare.Begin(S47J::Read(S47J::Write(OwnOld)));
			Check(OwnBare.OwnCount() == 0 && OwnBare.Events().Num() == 1, TEXT("D46-19: a save without own entries loads with none"));
		}
		FS47NightLog Cn(nullptr);
		Cn.Begin(nullptr);
		Check(Cn.Save()->Values.Num() == 0 && Cn.ReadCount() == 0, TEXT("an older save has no sheets and writes nothing"));
	}
	return bAll;
}
