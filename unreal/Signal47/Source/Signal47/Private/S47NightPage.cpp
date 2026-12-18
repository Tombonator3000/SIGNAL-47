// NIGHT-PAGE-20261203: F10 "Tonight (N)" (see the header).
#include "S47NightPage.h"
#include "S47DevEvents.h"
#include "S47Flow.h"
#include "S47Hive.h"
#include "S47HiveAuthor.h"
#include "S47HiveLures.h"
#include "S47LoudSlots.h"
#include "S47NightBudget.h"
#include "S47NightShape.h"
#include "S47PeakComes.h"
#include "S47Main.h"
#include "S47OneNear.h"
#include "S47TextFix.h"
#include "S47UI.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47NightPage, Log, All);

FString S47NightPage::ClockText(double WorldClock)
{
	if (!FMath::IsFinite(WorldClock) || WorldClock < 0) return TEXT("--:--");
	const int32 Minutes = int32(FMath::FloorToDouble(FMath::Fmod(WorldClock, 86400.) / 60.));
	return FString::Printf(TEXT("%02d:%02d"), (Minutes / 60) % 24, Minutes % 60);
}

TArray<S47NightPage::FRow> S47NightPage::Build(const FInput& In)
{
	using S47LoudSlots::SysName;
	TArray<FRow> Rows;
	TArray<FString> Keys;
	const auto KeyOf = [](S47LoudSlots::ESys S, const FString& What) { return FString::Printf(TEXT("%s:%s"), SysName(S), *What); };
	const auto ClaimOf = [&In](const FString& Key)
	{
		if (In.Refused.Contains(Key) && !In.Granted.Contains(Key)) return EClaim::Refused;
		if (In.ExemptKeys.Contains(Key)) return EClaim::Exempt;
		return In.Granted.Contains(Key) ? EClaim::Claimed : EClaim::None;
	};
	TArray<bool> GazeUsed;
	GazeUsed.Init(false, In.Gaze.Num());
	const auto Watch = [&In, &GazeUsed](FRow& R, const FString& What, const FString& GazeId)
	{
		for (int32 I = In.Gaze.Num() - 1; I >= 0; --I)
		{
			const S47Gaze::FRecord& G = In.Gaze[I];
			if (GazeUsed[I] || G.Night != In.Night || What.IsEmpty() || G.Id.IsEmpty()) continue;
			// The field tally keeps the rule ID. Its watcher and shutter share a typed subject ID.
			// Never let a shorter legacy prefix claim a field observation.
			const bool bField = G.Id.StartsWith(TEXT("ufo:ft_")) || G.Id.StartsWith(TEXT("body:ft_"));
			if (!GazeId.IsEmpty() || G.Id.StartsWith(TEXT("lure:")))
			{
				if (GazeId != G.Id) continue;
				R.bPhoto = In.Photo.Contains(G.Id);
			}
			else if (bField || What.StartsWith(TEXT("ft_")))
			{
				if (G.Id != What && !(bField && What.StartsWith(TEXT("ft_")) && G.Id.Mid(G.Id.Find(TEXT(":")) + 1) == What)) continue;
				R.bPhoto = In.Photo.Contains(G.Id);
			}
			else if (!G.Id.StartsWith(What) && !What.StartsWith(G.Id)) continue;
			GazeUsed[I] = true;
			R.bGaze = true; R.Verdict = G.Verdict; R.Secs = G.Secs; R.Dist = G.Dist;
			if (!G.Place.IsEmpty()) R.Place = G.Place;
			return;
		}
	};
	const auto Photo = [&In](FRow& R, const FString& Key) { R.bPhoto = R.bPhoto || In.Photo.Contains(Key) || In.Photo.Contains(R.Id); };
	// 1. what the tally began (it has the clocks)
	for (const S47NightTally::FEvent& E : In.Events)
	{
		if (E.Night != In.Night) continue;
		FRow R;
		R.Start = E.Start; R.End = E.End; R.bStarted = true; R.bEnded = E.End >= 0;
		R.Sys = SysName(E.Sys); R.Id = E.What;
		const FString Key = KeyOf(E.Sys, E.What);
		R.Claim = ClaimOf(Key);
		// On initial presentation failure Untake can close the row before FinishManifest.
		// A later scene loss after presentation retains its real grant.
		const bool bTicker = E.What.StartsWith(TEXT("ft_"));
		const bool bLure = E.Sys == S47LoudSlots::ESys::Hook && E.What.StartsWith(TEXT("lure_"));
		const bool bReleased = R.bEnded && !In.Granted.Contains(Key)
			&& ((bTicker && (E.Why == TEXT("false_alarm") || E.Why == TEXT("manifest_skipped") || E.Why == TEXT("cancelled")))
				|| ((bTicker || bLure) && (E.Why == TEXT("presentation unavailable") || E.Why == TEXT("its slot was given back"))));
		if (!bReleased && (R.Claim == EClaim::None || (E.bExempt && R.Claim == EClaim::Claimed)))
			R.Claim = E.bExempt ? EClaim::Exempt : EClaim::Claimed;
		Watch(R, E.What, E.GazeId);
		if (E.GazeId.IsEmpty()) Photo(R, Key);
		Keys.Add(Key); Rows.Add(R);
	}
	// 2. the slots' own book: claims the tally did not carry (a cryptid, the spine, the switch off) and refusals; no clock
	const auto FromKey = [&](const FString& Key)
	{
		FRow R;
		FString Sys, What;
		if (!Key.Split(TEXT(":"), &Sys, &What)) { Sys = TEXT("?"); What = Key; }
		R.Sys = Sys; R.Id = What; R.Claim = ClaimOf(Key);
		Watch(R, What, FString()); Photo(R, Key);
		Rows.Add(R);
	};
	for (const FString& K : In.Granted) if (K != TEXT("own") && !Keys.Contains(K)) { Keys.Add(K); FromKey(K); }
	for (const FString& K : In.Refused) if (K != TEXT("own") && !Keys.Contains(K)) { Keys.Add(K); FromKey(K); }
	// 3. watched things that were never an act of the loud book
	for (int32 I = 0; I < In.Gaze.Num(); ++I)
	{
		const S47Gaze::FRecord& G = In.Gaze[I];
		if (GazeUsed[I] || G.Night != In.Night) continue;
		FRow R;
		R.Sys = TEXT("-"); R.Id = G.Id; R.Place = G.Place; R.bGaze = true; R.Verdict = G.Verdict; R.Secs = G.Secs; R.Dist = G.Dist;
		R.bPhoto = In.Photo.Contains(G.Id);
		Rows.Add(R);
	}
	Rows.StableSort([](const FRow& A, const FRow& B)
	{
		const double Ka = A.Start >= 0 ? A.Start : 1e18, Kb = B.Start >= 0 ? B.Start : 1e18;
		return Ka < Kb;
	});
	return Rows;
}

FString S47NightPage::RowLine(const FRow& R)
{
	const TCHAR* Claim = R.Claim == EClaim::Refused ? TEXT("refused") : R.Claim == EClaim::Exempt ? TEXT("exempt") : R.Claim == EClaim::Claimed ? TEXT("claimed") : TEXT("no claim");
	FString Run = R.bStarted ? (R.bEnded ? FString::Printf(TEXT("started %s ended %s"), *ClockText(R.Start), *ClockText(R.End)) : FString::Printf(TEXT("started %s, in progress"), *ClockText(R.Start))) : FString(TEXT("not started"));
	FString Gaze = R.bGaze ? FString::Printf(TEXT("gaze %s %.1fs %.0fm"), S47Gaze::VerdictName(R.Verdict), R.Secs, R.Dist) : FString(TEXT("not watched"));
	return FString::Printf(TEXT("%s %s %s @%s | %s | %s | %s%s"), *ClockText(R.Start), *R.Sys, *R.Id, R.Place.IsEmpty() ? TEXT("-") : *R.Place, Claim, *Run, *Gaze, R.bPhoto ? TEXT(" | photo seen") : TEXT(""));
}

FString S47NightPage::Header(int32 Night, const FString& Near, const FString& Debt, int32 Used, int32 Total)
{
	return FString::Printf(TEXT("Tonight (night %d): %s; debt owed %s; loud slots %d of %d"), Night, *Near, *Debt, Used, Total);
}

TArray<FString> S47NightPage::PageLines(const FInput& In, const FString& Near, const FString& Debt, int32 Used, int32 Total)
{
	TArray<FString> Out;
	Out.Add(Header(In.Night, Near, Debt, Used, Total));
	const TArray<FRow> Rows = Build(In);
	for (const FRow& R : Rows) Out.Add(RowLine(R));
	if (Rows.IsEmpty()) Out.Add(TEXT("no loud act yet tonight"));
	return Out;
}

S47NightPage::FInput S47NightPage::Collect()
{
	FInput In;
	const S47LoudSlots::FNight& L = S47LoudSlots::Tonight();
	const double Clock = S47NightTally::Now();
	In.Night = Clock >= 0 ? S47NightTally::NightOfClock(Clock) : L.Night;
	In.Events = S47NightTally::Events();
	if (L.Night == In.Night) { In.Granted = L.Granted; In.Refused = L.Refused; In.ExemptKeys = L.ExemptKeys; }
	In.Gaze = S47Gaze::Records();
	// a photograph kept for the id on this night, at any time
	const auto Shot = [&In](const FString& Id) { if (!Id.IsEmpty() && !In.Photo.Contains(Id) && S47Gaze::PhotoSeenDuring(Id, In.Night, 0., 1e300)) In.Photo.Add(Id); };
	for (const S47Gaze::FRecord& G : In.Gaze) Shot(G.Id);
	for (const S47NightTally::FEvent& E : In.Events) Shot(E.What);
	return In;
}

TArray<FString> S47NightPage::LiveLines()
{
	const FInput In = Collect();
	const S47LoudSlots::FNight& L = S47LoudSlots::Tonight();
	const FString Near = S47OneNear::On() ? FString::Printf(TEXT("Near %.2f%s"), S47OneNear::Value(), S47OneNear::Source().IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" from %s %.0f m"), *S47OneNear::Source(), S47OneNear::SourceMetres())) : FString(TEXT("Near off"));
	FString Debt = TEXT("off");
	if (S47HiveAuthor::RetreatDebtOn()) Debt = FString::Printf(TEXT("%.2f"), S47HiveAuthor::DebtDue(S47HiveAuthor::Live(), In.Night));
	TArray<FString> Out = PageLines(In, Near, Debt, L.Night == In.Night ? L.Used : 0, L.Night == In.Night ? L.SlotsN : 0);
	if (S47HiveLures::On() && Out.Num() > 0) Out.Insert(S47HiveLures::TonightLine(In.Night), 1); // LURES-20261203: tonight's lure and its face, under the header
	if (L.Night == In.Night && L.bPoints && Out.Num() > 0) Out.Insert(S47NightBudget::Line(L), 1); // NIGHT-BUDGET-20261203: tonight's points, under the header
	if (S47NightShape::On() && Out.Num() > 0) Out.Insert(S47NightShape::Line(), 1); // NIGHT-SHAPE-20261203: tonight's phase, first under the header
	if (S47PeakComes::GlancePeakOn() && S47PeakComes::On() && In.Night >= 1 && In.Night <= S47PeakComes::GlanceLastNight && Out.Num() > 1) Out.Insert(S47PeakComes::Line(), 2); // GLANCE-PEAK-20261205: the Peak's act and the week's glance to it, under the shape
	return Out;
}

void S47NightPage::Add(FS47DevEvents& E, US47Main* M)
{
	const TWeakObjectPtr<US47Main> Weak(M);
	E.AddFreeform(TEXT("Tonight (N)"), TEXT("Tonight: every loud act in clock order"), TEXT("clock, system, id, place, claimed/refused/exempt, started/ended, gaze verdict, photo seen; header: Near, debt, slots"), [Weak]
	{
		const TArray<FString> L = LiveLines();
		for (const FString& Line : L) UE_LOG(LogS47NightPage, Display, TEXT("S47: tonight: %s"), *Line);
		US47Main* Live = Weak.Get();
		if (!Live || !Live->UI) return;
		TArray<FString> Shown;
		for (int32 I = 0; I < L.Num() && I < 16; ++I) Shown.Add(L[I]);
		if (L.Num() > 16) Shown.Add(FString::Printf(TEXT("(+%d more in the log)"), L.Num() - 16));
		Live->UI->Toast(FString::Join(Shown, TEXT("\n")), 20);
	});
}

bool S47NightPage::SelfTest(TArray<FString>& Lines)
{
	using S47LoudSlots::ESys;
	bool bOk = true;
	const auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s night page: %s"), b ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= b; };
	const double Base = (12 - 1) * 86400. + 23. * 3600.; // night 12, 23:00
	Check(ClockText(Base + 30 * 60.) == TEXT("23:30") && ClockText(Base + 3600. * 2.) == TEXT("01:00") && ClockText(-1) == TEXT("--:--"), TEXT("the clock text: 23:30, past midnight 01:00, none --:--"));
	FInput In;
	In.Night = 12;
	const auto Ev = [](ESys S, const TCHAR* What, int32 Night, double Start, double End, bool bEx)
	{
		S47NightTally::FEvent E; E.Sys = S; E.What = What; E.Night = Night; E.Start = Start; E.End = End; E.bExempt = bEx; return E;
	};
	In.Events = { Ev(ESys::Light, TEXT("farm_lights"), 12, Base + 1800., Base + 3000., false), Ev(ESys::Trope, TEXT("pacer"), 12, Base + 300., Base + 900., false),
		Ev(ESys::Spine, TEXT("drone10"), 12, Base + 5400., -1., true), Ev(ESys::Dread, TEXT("WrongCall"), 11, Base - 80000., Base - 79000., false) };
	In.Granted = { TEXT("trope:pacer"), TEXT("light:farm_lights"), TEXT("spine:drone10"), TEXT("cryptid:figure_near") };
	In.ExemptKeys = { TEXT("spine:drone10") };
	In.Refused = { TEXT("flood:window") };
	S47Gaze::FRecord G1; G1.Id = TEXT("farm_lights"); G1.Place = TEXT("farm"); G1.Night = 12; G1.Verdict = S47Gaze::EVerdict::Seen; G1.Secs = 2.5; G1.Dist = 41.;
	S47Gaze::FRecord G2; G2.Id = TEXT("lamp_edge"); G2.Place = TEXT("saro"); G2.Night = 12; G2.Verdict = S47Gaze::EVerdict::Missed; G2.Dist = 80.;
	S47Gaze::FRecord G3; G3.Id = TEXT("pacer"); G3.Night = 11; // (another night: not this page's)
	In.Gaze = { G1, G2, G3 };
	In.Photo = { TEXT("light:farm_lights") };
	const TArray<FRow> R = Build(In);
	// order: pacer 23:05, farm_lights 23:30, drone10 00:30, then no clock: figure_near (granted), window (refused), lamp_edge (watched only)
	const bool bOrder = R.Num() == 6 && R[0].Id == TEXT("pacer") && R[1].Id == TEXT("farm_lights") && R[2].Id == TEXT("drone10") && R[3].Id == TEXT("figure_near") && R[4].Id == TEXT("window") && R[5].Id == TEXT("lamp_edge");
	Check(bOrder, TEXT("clock order: started acts by their clock, then claims and refusals with none, then watched-only things; another night's acts left out"));
	if (R.Num() == 6)
	{
		Check(R[0].Claim == EClaim::Claimed && R[0].bEnded && !R[0].bGaze && R[2].Claim == EClaim::Exempt && R[2].bStarted && !R[2].bEnded && R[3].Claim == EClaim::Claimed && !R[3].bStarted && R[4].Claim == EClaim::Refused,
			TEXT("claimed, exempt and refused told apart; started, ended and in progress told apart"));
		Check(R[1].bGaze && R[1].Verdict == S47Gaze::EVerdict::Seen && R[1].Place == TEXT("farm") && R[1].bPhoto && !R[0].bPhoto && R[5].bGaze && R[5].Verdict == S47Gaze::EVerdict::Missed,
			TEXT("the gaze verdict, place and a photo-seen mark join their act"));
		const FString Line = RowLine(R[1]);
		Check(Line.StartsWith(TEXT("23:30 light farm_lights @farm | claimed | started 23:30 ended 23:50 | gaze seen 2.5s 41m | photo seen")) && RowLine(R[2]).Contains(TEXT("in progress")) && RowLine(R[4]).StartsWith(TEXT("--:-- flood window")),
			TEXT("a row reads: clock system id @place | claim | run | gaze | photo"));
	}
	const TArray<FString> L = PageLines(In, TEXT("Near 0.40"), TEXT("1.50"), 2, 3);
	Check(L.Num() == 7 && L[0] == TEXT("Tonight (night 12): Near 0.40; debt owed 1.50; loud slots 2 of 3"), TEXT("the header: Near now, debt owed, slots used of total, then a line a row"));
	FInput Field;
	Field.Night = 12;
	Field.Events = { Ev(ESys::Light, TEXT("ufo"), 12, Base, Base + 2., false),
		Ev(ESys::Light, TEXT("ft_outpost_horizon_light"), 12, Base + 10., Base + 20., false),
		Ev(ESys::Dread, TEXT("ft_farm_crawler"), 12, Base + 30., Base + 40., false) };
	Field.Granted = { TEXT("light:ft_outpost_horizon_light"), TEXT("dread:ft_farm_crawler") };
	G1.Id = TEXT("ufo:ft_outpost_horizon_light");
	G2.Id = TEXT("body:ft_farm_crawler");
	G3.Id = G1.Id;
	S47Gaze::FRecord Other = G2;
	Other.Id += TEXT("_other");
	Field.Gaze = { G1, G2, Other, G3 };
	Field.Photo = { G1.Id };
	const TArray<FRow> Joined = Build(Field);
	Check(Joined.Num() == 4 && !Joined[0].bGaze && Joined[1].bEnded && Joined[1].bGaze && Joined[1].bPhoto
		&& Joined[1].Verdict == G1.Verdict && Joined[1].Place == G1.Place && Joined[1].Secs == G1.Secs,
		TEXT("typed field photo and gaze join the started light, never a shorter prefix or another night"));
	Check(Joined.Num() == 4 && Joined[2].bEnded && Joined[2].bGaze && !Joined[2].bPhoto
		&& Joined[2].Verdict == G2.Verdict && Joined[2].Place == G2.Place && Joined[3].Id == Other.Id && !Joined[3].bStarted,
		TEXT("body gaze joins only the exact field ID and preserves a different subject"));
	FInput Warning;
	Warning.Night = 12;
	Warning.Events.Add(Ev(ESys::Trope, TEXT("ft_brush_wind"), 12, Base, Base + 4., false));
	Warning.Events[0].Why = TEXT("false_alarm");
	const auto Released = Build(Warning);
	Check(Released.Num() == 1 && Released[0].bEnded && Released[0].Claim == EClaim::None
		&& RowLine(Released[0]).Contains(TEXT(" | no claim | ")), TEXT("a refunded false alarm retains its clocks without a current claim"));
	FInput Lure;
	Lure.Night = 12;
	Lure.Events = { Ev(ESys::Light, TEXT("lure"), 12, Base, Base + 2., false),
		Ev(ESys::Hook, TEXT("lure_carrier_n12"), 12, Base + 10., Base + 20., false) };
	Lure.Granted = { TEXT("hook:lure_carrier_n12") };
	G1.Id = TEXT("lure:barn_yard"); G2.Id = TEXT("lure:barn_yard_extra"); G3.Id = G1.Id;
	Lure.Events[1].GazeId = G1.Id;
	Lure.Gaze = { G1, G2, G3 }; Lure.Photo = { G1.Id };
	const auto Bound = Build(Lure);
	Check(Bound.Num() == 3 && !Bound[0].bGaze && Bound[1].Id == Lure.Events[1].What && Bound[1].Claim == EClaim::Claimed
		&& Bound[1].bGaze && Bound[1].bPhoto && Bound[1].Place == G1.Place && Bound[1].Verdict == G1.Verdict
		&& Bound[2].Id == G2.Id && !Bound[2].bPhoto && !Bound[2].bStarted,
		TEXT("only the exact same-night lure subject joins the hook's F10 row and photo"));
	Lure.Photo = { G2.Id, Lure.Events[1].What };
	const auto Wrong = Build(Lure);
	Check(Wrong.Num() == 3 && Wrong[1].bGaze && !Wrong[1].bPhoto && Wrong[2].bPhoto,
		TEXT("a related anchor or the hook name alone cannot prove a lure photograph"));
	Lure.Gaze.Reset(); Lure.Photo.Reset(); Lure.Granted.Reset();
	Lure.Events[1].GazeId.Empty();
	Lure.Events[1].Why = TEXT("its slot was given back");
	Lure.Events.Add(Ev(ESys::Light, TEXT("ft_yard_cable_snap"), 12, Base + 30., Base + 32., false));
	Lure.Events[2].Why = TEXT("presentation unavailable");
	const auto Failed = Build(Lure);
	Check(Failed.Num() == 3 && Failed[0].Claim == EClaim::Claimed && Failed[1].Claim == EClaim::None
		&& Failed[2].Claim == EClaim::None && !Failed[1].bGaze && !Failed[2].bGaze,
		TEXT("a failed first presentation leaves clocks but no invented claim, for both refund reasons"));
	Lure.Events[1].Why = TEXT("presentation unavailable");
	Lure.Granted = { TEXT("hook:lure_carrier_n12"), TEXT("light:ft_yard_cable_snap") };
	const auto Later = Build(Lure);
	Check(Later.Num() == 3 && Later[1].Claim == EClaim::Claimed && Later[2].Claim == EClaim::Claimed,
		TEXT("later scene loss cannot erase an already granted lure or ticker"));
	FInput Empty; Empty.Night = 3;
	Check(PageLines(Empty, TEXT("Near off"), TEXT("off"), 0, 1).Num() == 2, TEXT("an empty night says so"));
	return bOk;
}
