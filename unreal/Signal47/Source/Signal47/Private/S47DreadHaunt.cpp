// DREAD-SETS-20261202: see the header.
#include "S47DreadHaunt.h"
#include "S47DreadPrinter.h"
#include "S47Aftermath.h"
#include "S47Ambience.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47EventPlaces.h"
#include "S47FarmHides.h"
#include "S47FieldChase.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Hive.h"
#include "S47Main.h"
#include "S47Rumble.h"
#include "S47Omen.h"
#include "S47OpenLand.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47DreadHaunt, Log, All);

namespace S47DreadHauntLocal
{
	TAutoConsoleVariable<int32> CvSetsQuiet(TEXT("s47.horror.SetsQuiet"), 1,
		TEXT("DREAD-SETS-20261202 (horror critique 2, weakness 6): 1 the set pieces (the farm's hiding places, the week cases, the open-land chase, the pump) no longer say what the creature is doing or thinking: such a line is said as what the player perceives ('The light stopped. On me.', 'The breathing stopped.') and only the first time in a session, some never; the sound at the place carries the rest. 0: every line every time, as before."));
	TAutoConsoleVariable<int32> CvWaitsThere(TEXT("s47.dread.WaitsThere"), 1,
		TEXT("DREAD-SETS-20261202 (horror critique 2, missing 3): 1 the player's standing spots out of doors at night are counted (saved); once in week 4 (nights 22-28, from 22:00) a small still figure stands on their most used spot as they come back toward it, 40-140 m off, the night's sounds still near it; gone when looked at and looked away from, or come near (16 m, 30 m at SARO). Counts on the night's attention. 0: nothing counted, nothing stands."));
	TAutoConsoleVariable<int32> CvUiLie(TEXT("s47.dread.UiLie"), 1,
		TEXT("DREAD-SETS-20261202 (horror critique 2, missing 2): 1 once in week 4 (nights 22-28, from 22:00) the notebook's survey sheet carries one numbered pencil mark more than the player made, at tonight's first act out there (else their most used spot), for 25 s; the next time it is drawn it is gone. Never explained. 0: the sheet as the player made it."));

	TSet<FString> GSetsSaid;
	TArray<S47DreadHaunt::FSpot> GHauntSpots;
	bool bHauntWaitDone = false, bHauntLieDone = false;
	// not saved: the figure up now, the sampling, the lie on the sheet
	bool bHauntShown = false; FString HauntShownArea; FVector HauntShownAt = FVector::ZeroVector; double HauntShownSecs = 0, HauntLookedSecs = 0, HauntTryAgain = 0;
	double HauntSampleLeft = 0; FVector HauntLastPos = FVector::ZeroVector; bool bHauntHaveLast = false;
	double HauntLieStart = -1; FVector2D HauntLieAt = FVector2D::ZeroVector; int32 HauntLieN = 0;
	const FString HauntOmenId = TEXT("script:haunt_waits");

	FS47FreeformSession* HauntSession(US47Main* M)
	{
		FS47FreeformSession* F = M && M->IsFreeform() ? M->Freeform.Get() : nullptr;
		return F && F->Active() && !F->InTutorial() ? F : nullptr;
	}
	void HauntHide(US47Main* M, const TCHAR* Why)
	{
		if (!bHauntShown) return;
		bHauntShown = false;
		FS47FreeformSession* F = M && M->Freeform ? M->Freeform.Get() : nullptr;
		if (F && F->Happenings) F->Happenings->FirstHourFigure(false);
		if (M && M->Omen) { FS47OmenSource Src; Src.Id = HauntOmenId; M->Omen->Post(Src, 0); }
		UE_LOG(LogS47DreadHaunt, Display, TEXT("S47: dread haunt: the figure on the player's spot is not there any more (%s, %.0f s)"), Why, HauntShownSecs);
	}
}


// ================================================================ the set pieces, quiet
bool S47SetsQuiet::On() { return S47DreadHauntLocal::CvSetsQuiet.GetValueOnGameThread() != 0; }

TArrayView<const S47SetsQuiet::FLine> S47SetsQuiet::Lines()
{
	using namespace S47DreadHauntLocal;
	// What the creature does or thinks, said as what the player perceives (or nothing). The old lines are the call sites' exactly.
	static const FLine L[] = {
		// the farm's hiding places (S47FarmHides; the Alderete search, S47WeekCaseSearch)
		{ TEXT("It's seen me. Get out of its light."), TEXT("The light stopped. On me. Get out of it."), TEXT("Get out of its light.") },
		{ TEXT("It looked right at me. It went on."), TEXT("The light went over me. And on."), TEXT("") },
		{ TEXT("It's going back in."), TEXT(""), TEXT("") },                                            // all-clear: its steps go off, the crickets come back
		{ TEXT("It had me. Then it just stood there, and turned away."), TEXT("It stood there. Then it turned away."), TEXT("") }, // and the all-clear
		// the church (S47WeekCaseChurch): its breath at each place it looks, the heavy breath when it finds
		{ TEXT("It looked right at me. And went on."), TEXT("Breathing. Right over me. Then further off."), TEXT("") },
		{ TEXT("It has me. Out. Out of a door, now."), TEXT("The breathing stopped. Out. Out of a door, now."), TEXT("Out of a door, now.") },
		{ TEXT("Quiet. It has gone back out the way it came."), TEXT(""), TEXT("") },                   // all-clear: steps on the floor going off, a door shut far off
		// the dish field (S47WeekCaseField): its light, the radio burst when it finds
		{ TEXT("The light is on the truck. On me. Drive, or get out and run."), TEXT("Light. All through the cab. Drive, or get out and run."), TEXT("Drive, or get out and run.") },
		{ TEXT("It has me. Inside, or away from it. Now."), TEXT("The light stopped. On me. Inside, or away from it."), TEXT("Inside, or away from it. Now.") },
		{ TEXT("The light went right over me. And on."), TEXT("The light went right over me. And on."), TEXT("") },
		{ TEXT("Quiet. The light has gone out among the dishes."), TEXT(""), TEXT("") },                // all-clear: its steps go off among the dishes, the crickets
		// the open-land chase (FS47FieldChase::CueThought, from FS47FarmSite::SayChase; its thump and shake stay)
		{ TEXT("It saw my lamp. It is coming."), TEXT("Its head came round. To my lamp."), TEXT("") },
		{ TEXT("It heard me. It is coming this way."), TEXT("Out there, something stopped moving."), TEXT("") },
		{ TEXT("It has seen me. It is coming, low and fast."), TEXT("Fast steps. Low."), TEXT("") },
		{ TEXT("It has turned to me. It is coming."), TEXT("It turned."), TEXT("") },
		{ TEXT("It has seen me. It is coming for me."), TEXT("Steps. Coming."), TEXT("") },
		{ TEXT("It is looking where I was."), TEXT(""), TEXT("") },
		{ TEXT("It has found me again."), TEXT(""), TEXT("") },
		{ TEXT("It has lost me. It is going."), TEXT(""), TEXT("") },                                   // all-clear (SayChase GaveUp)
		{ TEXT("It has lost me. It stood a while, and now it goes."), TEXT(""), TEXT("") },
		{ TEXT("It has lost me. It is going back into the dark."), TEXT(""), TEXT("") },
		{ TEXT("It looked my way. It did not come."), TEXT(""), TEXT("") },
		// the farm visit's tall one (FS47FarmSite)
		{ TEXT("It is getting up. It knows I am here."), TEXT("It is getting up."), TEXT("") },
		{ TEXT("It heard that. It is getting up."), TEXT("It is getting up."), TEXT("") },
		{ TEXT("It is still sitting there. I don't think it has seen me."), TEXT("It is still sitting there."), TEXT("") },
		// the pump (S47PumpPlay)
		{ TEXT("It's looking for me. Stay down, lamp off."), TEXT("Its steps stopped. Stay down, lamp off."), TEXT("Stay down, lamp off.") },
		{ TEXT("It lost me in the dark."), TEXT(""), TEXT("") },                                         // all-clear
	};
	return TArrayView<const FLine>(L, UE_ARRAY_COUNT(L));
}

const S47SetsQuiet::FLine* S47SetsQuiet::Find(const FString& Old)
{
	using namespace S47DreadHauntLocal;
	for (const FLine& L : Lines()) if (Old.Equals(L.Old, ESearchCase::CaseSensitive)) return &L;
	return nullptr;
}

FString S47SetsQuiet::Pick(const FString& Old, bool bQuiet, bool bSaidBefore)
{
	using namespace S47DreadHauntLocal;
	if (!bQuiet) return Old;
	const FLine* L = Find(Old);
	if (!L) return Old;
	return FString(bSaidBefore ? L->After : L->First);
}

FString S47SetsQuiet::Say(const FString& Old)
{
	using namespace S47DreadHauntLocal;
	const bool bQuiet = On();
	if (!bQuiet || !Find(Old)) return Old;
	const bool bBefore = GSetsSaid.Contains(Old);
	GSetsSaid.Add(Old);
	return Pick(Old, true, bBefore);
}

void S47SetsQuiet::ResetSession() { S47DreadHauntLocal::GSetsSaid.Reset(); }

TArray<S47SetsQuiet::FStep> S47SetsQuiet::RecedeSteps()
{
	// seven steps, each a little later, further and fainter than the last, and then none
	TArray<FStep> Out;
	float When = 0; double Far = 1.0;
	for (int32 I = 0; I < 7; ++I)
	{
		FStep S; S.When = When; S.Out = Far; S.Gain = .5f * FMath::Pow(.78f, float(I));
		Out.Add(S);
		When += .55f + .12f * I; Far += .8 + .15 * I;
	}
	return Out;
}

float S47SetsQuiet::AllClearSeconds() { const TArray<FStep> S = RecedeSteps(); return S.Last().When + 1.4f; }

void S47SetsQuiet::AllClear(US47Main* M, const FVector& From, bool bIndoors, bool bDoor)
{
	if (!On() || !M || !M->Audio || !M->Player || !FMath::IsFinite(From.X) || !FMath::IsFinite(From.Z)) return;
	FVector Away = From - M->Player->Pos; Away.Y = 0;
	Away = Away.SizeSquared() > .01 ? Away.GetSafeNormal() : FVector(1, 0, 0);
	const TArray<FStep> Steps = RecedeSteps();
	for (int32 I = 0; I < Steps.Num(); ++I)
	{
		FS47Sound S; S.At = From + Away * Steps[I].Out + FVector(0, .1, 0); S.Gain = Steps[I].Gain; S.When = Steps[I].When;
		S.Rate = .92f + .04f * (I % 3); S.Lp = float(FMath::Max(900.0, 3200.0 - 260.0 * I));
		M->Audio->Sfx(bIndoors ? (I % 2 ? TEXT("stepConcrete1") : TEXT("stepConcrete0")) : (I % 2 ? TEXT("stepGravel2") : TEXT("stepGravel1")), S);
	}
	const float End = Steps.Last().When + .9f;
	if (bDoor) { FS47Sound D; D.At = From + Away * (Steps.Last().Out + 4.0) + FVector(0, 1.0, 0); D.Gain = .32f; D.When = End; D.Lp = 1600; M->Audio->Sfx(TEXT("doorClose"), D); }
	// out of doors: the night held still while it goes, then the crickets swell back in
	if (!bIndoors && M->Audio->Night.IsValid()) M->Audio->Night->Hush(End, .06, .2, 4.5);
	S47Rumble::Pulse(M, .12f, .7f, S47Rumble::Low); // (the last of it, under the hands)
}

bool S47SetsQuiet::SelfTest(TArray<FString>& Out)
{
	using namespace S47DreadHauntLocal;
	bool bOk = true;
	const auto Check = [&](bool bPass, const FString& Why) { Out.Add(FString::Printf(TEXT("%s sets quiet: %s"), bPass ? TEXT("ok") : TEXT("FAIL"), *Why)); bOk &= bPass; };
	Check(On(), TEXT("s47.horror.SetsQuiet is 1 as shipped"));
	// every call site's line is in the table, word for word (a line changed there would slip back to being said every time)
	TArray<FString> Sites = { S47FarmHides::ThoughtSeen(), S47FarmHides::ThoughtPassed(), S47FarmHides::ThoughtGaveUp(), S47FarmHides::ThoughtLetGo(),
		S47ChurchCase::ThoughtPassed(), S47ChurchCase::ThoughtSeen(), S47ChurchCase::ThoughtGaveUp(),
		S47FieldCase::ThoughtSeenCab(), S47FieldCase::ThoughtSeen(), S47FieldCase::ThoughtPassed(), S47FieldCase::ThoughtGaveUp() };
	using ECue = FS47FieldChase::ECue; using EBy = FS47FieldChase::EBy;
	for (const ECue C : { ECue::Began, ECue::Searching, ECue::Found, ECue::GaveUp, ECue::Passed })
		for (int32 Who = 0; Who < 3; ++Who) for (const EBy B : { EBy::Light, EBy::Sound, EBy::Sight }) Sites.AddUnique(FS47FieldChase::CueThought(C, Who, B));
	FString Missing;
	for (const FString& S : Sites) if (!S.IsEmpty() && !Find(S)) Missing += (Missing.IsEmpty() ? TEXT("") : TEXT(" | ")) + S;
	Check(Missing.IsEmpty(), FString::Printf(TEXT("every creature-state line of the set pieces is in the table (missing: %s)"), Missing.IsEmpty() ? TEXT("none") : *Missing));
	// what is said instead names nothing the creature knows or thinks, and keeps clear of the banned words
	bool bClean = true; FString Bad;
	for (const FLine& L : Lines())
	{
		const FString F = (FString(L.First) + TEXT(" ") + L.After).ToLower();
		for (const TCHAR* W : { TEXT("seen me"), TEXT("has me"), TEXT("lost me"), TEXT("knows"), TEXT("looking for"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("silhouette"), TEXT("dale"), TEXT("grey"), TEXT("jeep") })
			if (F.Contains(W)) { bClean = false; Bad = L.First; }
	}
	Check(bClean, FString::Printf(TEXT("the perceived lines say nothing of what it knows, no banned word (%s)"), Bad.IsEmpty() ? TEXT("all clean") : *Bad));
	const FString Seen = S47FarmHides::ThoughtSeen();
	Check(Pick(Seen, true, false) == TEXT("The light stopped. On me. Get out of it.") && Pick(Seen, true, true) == TEXT("Get out of its light.")
		&& Pick(S47FarmHides::ThoughtPassed(), true, true).IsEmpty() && Pick(S47ChurchCase::ThoughtGaveUp(), true, false).IsEmpty(),
		TEXT("quiet: the perceived line the first time, after it the instruction alone or nothing; the 'it has gone' lines never (heard instead)"));
	Check(Pick(TEXT("It's looking for me. Stay down, lamp off."), true, true) == TEXT("Stay down, lamp off.") && Pick(S47ChurchCase::ThoughtSeen(), true, true) == TEXT("Out of a door, now.")
		&& Pick(S47FieldCase::ThoughtSeen(), true, true).Contains(TEXT("Inside, or away")) && Pick(S47FieldCase::ThoughtSeenCab(), true, true) == TEXT("Drive, or get out and run."),
		TEXT("an instruction in an old line is kept every time (stay down, a door, inside, drive)"));
	{
		const TArray<FStep> St = RecedeSteps();
		bool bAway = St.Num() >= 5;
		for (int32 I = 1; I < St.Num(); ++I) bAway &= St[I].When > St[I - 1].When && St[I].Out > St[I - 1].Out && St[I].Gain < St[I - 1].Gain && (I < 2 || St[I].When - St[I - 1].When > St[I - 1].When - St[I - 2].When);
		Check(bAway && AllClearSeconds() > St.Last().When && St.Last().Gain < St[0].Gain * .3f, TEXT("the all-clear: steps going off, slower, further, fainter, then none"));
	}
	Check(Pick(Seen, false, true) == Seen && Pick(S47ChurchCase::ThoughtSeen(), false, false) == S47ChurchCase::ThoughtSeen(), TEXT("s47.horror.SetsQuiet 0: the old line every time"));
	Check(Pick(S47FarmHides::ThoughtIn(), true, true) == S47FarmHides::ThoughtIn(), TEXT("a line that is not the creature's state (how to hide) is left as it was"));
	return bOk;
}

// ================================================================ it waits where the player usually is; the sheet lies once
bool S47DreadHaunt::WaitsOn() { return S47DreadHauntLocal::CvWaitsThere.GetValueOnGameThread() != 0; }
bool S47DreadHaunt::FigureShown() { return S47DreadHauntLocal::bHauntShown; }
bool S47DreadHaunt::UiLieOn() { return S47DreadHauntLocal::CvUiLie.GetValueOnGameThread() != 0; }

FIntPoint S47DreadHaunt::CellOf(double X, double Z)
{
	using namespace S47DreadHauntLocal;
	const auto C = [](double V) { return FMath::IsFinite(V) ? int32(FMath::Clamp(FMath::FloorToDouble(V / CellM), -100000.0, 100000.0)) : 0; };
	return FIntPoint(C(X), C(Z));
}

FVector S47DreadHaunt::Middle(const FSpot& S) { return FVector((S.CX + .5) * CellM, S.Y, (S.CZ + .5) * CellM); }

void S47DreadHaunt::Count(TArray<FSpot>& Spots, const FString& Area, double X, double Y, double Z, double Secs)
{
	using namespace S47DreadHauntLocal;
	if (Area.IsEmpty() || !(Secs > 0) || !FMath::IsFinite(X) || !FMath::IsFinite(Z)) return;
	const FIntPoint C = CellOf(X, Z);
	FSpot* S = Spots.FindByPredicate([&](const FSpot& P) { return P.Area == Area && P.CX == C.X && P.CZ == C.Y; });
	if (!S)
	{
		if (Spots.Num() >= MaxSpots)
		{
			// the least used makes room (a new place has to earn its keep against the old ones)
			int32 Least = 0;
			for (int32 I = 1; I < Spots.Num(); ++I) if (Spots[I].Secs < Spots[Least].Secs) Least = I;
			Spots.RemoveAt(Least);
		}
		FSpot N; N.Area = Area; N.CX = C.X; N.CZ = C.Y;
		S = &Spots.Add_GetRef(N);
	}
	S->Secs += Secs;
	if (FMath::IsFinite(Y)) S->Y = Y;
}

int32 S47DreadHaunt::Habit(const TArray<FSpot>& Spots, const FString& Area)
{
	using namespace S47DreadHauntLocal;
	int32 Best = INDEX_NONE;
	for (int32 I = 0; I < Spots.Num(); ++I)
		if (Spots[I].Area == Area && Spots[I].Secs >= SpotLeast && (Best == INDEX_NONE || Spots[I].Secs > Spots[Best].Secs)) Best = I;
	return Best;
}

bool S47DreadHaunt::PickHabit(const TArray<FSpot>& Spots, TFunctionRef<bool(const FSpot&, FVector2D&)> ToRoad, FVector2D& OutRoad)
{
	using namespace S47DreadHauntLocal;
	TArray<int32> Order;
	for (int32 I = 0; I < Spots.Num(); ++I) if (Spots[I].Secs >= SpotLeast) Order.Add(I);
	Order.StableSort([&Spots](int32 A, int32 B) { return Spots[A].Secs > Spots[B].Secs; });
	for (const int32 I : Order) { FVector2D R; if (ToRoad(Spots[I], R)) { OutRoad = R; return true; } }
	return false;
}

bool S47DreadHaunt::HabitRoadSpot(FVector2D& OutRoad)
{
	using namespace S47DreadHauntLocal;
	// home is no habit to read: not within HomeGrowM (50 m) of SARO's or the station's core, and inside the rim
	return PickHabit(GHauntSpots, [](const FSpot& S, FVector2D& Out)
	{
		const FVector At = Middle(S); double Rx = 0, Rz = 0;
		if (!S47OpenLand::RoadOf(S.Area, At.X, At.Z, Rx, Rz) || !S47OpenLand::InRim(Rx, Rz)) return false;
		if (S47OpenLand::InSaroCore(Rx, Rz, 50.) || S47OpenLand::InStationCore(Rx, Rz, 50.)) return false;
		Out = FVector2D(Rx, Rz); return true;
	}, OutRoad);
}

bool S47DreadHaunt::WeekFour(int32 Night, double Hour) { return Night >= FirstNight && Night <= LastNight && FMath::IsFinite(Hour) && Hour >= FromHour; }

bool S47DreadHaunt::WaitMay(bool bOn, bool bDone, int32 Night, double Hour, bool bOnFoot, bool bOutdoors, bool bHeld)
{
	using namespace S47DreadHauntLocal;
	return bOn && !bDone && WeekFour(Night, Hour) && bOnFoot && bOutdoors && !bHeld;
}

bool S47DreadHaunt::ShowNow(double Dist, bool bInView) { return FMath::IsFinite(Dist) && Dist >= ShowNearM && Dist <= ShowFarM && !bInView; }

bool S47DreadHaunt::GoneNow(double Dist, bool bSaro, double Looked, bool bInView, double Shown)
{
	using namespace S47DreadHauntLocal;
	if (!FMath::IsFinite(Dist) || Dist < (bSaro ? GoneSaroM : GoneM)) return true; // never met, and SARO stays safer
	if (Looked >= LookedFor && !bInView) return true;                           // looked at, then away: not there
	return Shown >= ShownMost;
}

bool S47DreadHaunt::LieMay(bool bOn, bool bDone, int32 Night, double Hour) { return bOn && !bDone && WeekFour(Night, Hour); }

void S47DreadHaunt::Step(US47Main* M, double Dt)
{
	using namespace S47DreadHauntLocal;
	FS47FreeformSession* F = HauntSession(M);
	if (!F) { if (bHauntShown) HauntHide(M, TEXT("out of the game")); return; }
	S47DreadPrinter::Step(M, Dt);
	if (!WaitsOn()) { if (bHauntShown) HauntHide(M, TEXT("switched off")); return; }
	if (!M->Player || !M->World || !IsValid(M->Web.Get()) || M->Mode != US47Main::EMode::Play || M->bPausedByMenu) return;
	const double Clock = F->Clock(), Hour = FS47Happenings::NightHour(Clock);
	const int32 Night = FS47FreeformSession::NightOf(Clock);
	const FString Area = M->Web->Area();
	const FVector Pos = M->Player->Pos;
	const bool bOnFoot = !M->World->bDriving, bOutdoors = bOnFoot && !M->World->Indoors(Pos);
	// the player's standing spots: once a second, out of doors on foot after dark, standing still
	if ((HauntSampleLeft -= FMath::Max(0.0, Dt)) <= 0)
	{
		const double Span = 1.0 - HauntSampleLeft; HauntSampleLeft = 1.0;
		const bool bStill = bHauntHaveLast && FVector2D::Distance(FVector2D(Pos.X, Pos.Z), FVector2D(HauntLastPos.X, HauntLastPos.Z)) <= StillMps * Span;
		if (bStill && bOutdoors && Hour >= CountFromHour && !F->Held()) Count(GHauntSpots, Area, Pos.X, M->Player->FloorY, Pos.Z, FMath::Min(Span, 2.0));
		HauntLastPos = Pos; bHauntHaveLast = true;
	}
	FS47Happenings* H = F->Happenings.Get();
	if (bHauntShown)
	{
		const double Dist = FVector2D::Distance(FVector2D(Pos.X, Pos.Z), FVector2D(HauntShownAt.X, HauntShownAt.Z));
		const bool bInView = FS47Happenings::FirstHourInView(M, S47Three::ToUE(HauntShownAt + FVector(0, 1.0, 0)));
		HauntShownSecs += FMath::Max(0.0, Dt);
		if (bInView) HauntLookedSecs += FMath::Max(0.0, Dt);
		if (Area != HauntShownArea || !H || !H->FirstHourFigureShown()) HauntHide(M, TEXT("the area changed"));
		else if (GoneNow(Dist, Area == TEXT("saro"), HauntLookedSecs, bInView, HauntShownSecs)) HauntHide(M, Dist < (Area == TEXT("saro") ? GoneSaroM : GoneM) ? TEXT("come near") : bInView ? TEXT("its while is over") : TEXT("looked at, then away"));
		return;
	}
	if (!H || H->FirstHourFigureShown() || Clock < HauntTryAgain || !WaitMay(true, bHauntWaitDone, Night, Hour, bOnFoot, bOutdoors, F->Held())) return;
	const int32 Best = Habit(GHauntSpots, Area);
	if (Best == INDEX_NONE) return;
	const FVector Foot = Middle(GHauntSpots[Best]);
	const double Dist = FVector2D::Distance(FVector2D(Pos.X, Pos.Z), FVector2D(Foot.X, Foot.Z));
	if (!ShowNow(Dist, FS47Happenings::FirstHourInView(M, S47Three::ToUE(Foot + FVector(0, 1.0, 0))))) return;
	const FVector To = Pos - Foot;
	if (!H->FirstHourFigure(true, Foot, FMath::Atan2(To.X, To.Z))) { HauntTryAgain = Clock + 60; return; } // (no figure here: asked again later)
	bHauntShown = true; bHauntWaitDone = true; HauntShownArea = Area; HauntShownAt = Foot; HauntShownSecs = HauntLookedSecs = 0;
	// the night's sounds near it go still (a felt sign only: "script:", not counted as real danger)
	if (M->Omen) { FS47OmenSource Src; Src.Id = HauntOmenId; Src.At = Foot; Src.Severity = .3; Src.Reach = 45; M->Omen->Post(Src, ShownMost); }
	if (F->Attention) F->Attention->Add(1.0, TEXT("haunt: it waited on the player's spot"));
	S47DreadPrinter::Note(M, TEXT("POSITION FIX"));
	S47Rumble::Pulse(M, .15f, .8f, S47Rumble::Low); // the first frame it stands: felt, not seen
	UE_LOG(LogS47DreadHaunt, Display, TEXT("S47: dread haunt: night %d, a still figure on the player's most used spot in %s (%.0f s stood there), %.0f m off"), Night, *Area, GHauntSpots[Best].Secs, Dist);
	M->RequestAutosave();
}

FVector2D S47DreadHaunt::LieSpot(const FVector2D& Near, uint32 Seed, TConstArrayView<FVector2D> Planned)
{
	uint32 H = Seed * 2654435761u + 0x4C1Eu; H ^= H >> 15; H *= 2246822519u; H ^= H >> 13;
	const double A0 = double(H % 3600u) / 3600.0 * 2.0 * UE_DOUBLE_PI, R = LieNearM + (LieFarM - LieNearM) * double((H >> 12) % 1000u) / 1000.0;
	FVector2D Best = Near + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * R; double BestClear = -1;
	for (int32 K = 0; K < 8; ++K)
	{
		const double A = A0 + K * UE_DOUBLE_PI / 4.0;
		const FVector2D C = Near + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
		double Clear = 1e9; for (const FVector2D& P : Planned) Clear = FMath::Min(Clear, FVector2D::Distance(C, P));
		if (Clear >= LieClearM) return C;
		if (Clear > BestClear) { BestClear = Clear; Best = C; }
	}
	return Best;
}

void S47DreadHaunt::FillMap(US47Main* M, FS47MapView& V)
{
	using namespace S47DreadHauntLocal;
	FS47FreeformSession* F = HauntSession(M);
	if (!F || !UiLieOn()) return;
	const double Now = FPlatformTime::Seconds();
	if (HauntLieStart >= 0)
	{
		// the lie stands its while; after it the sheet is as the player made it again
		if (Now - HauntLieStart <= LieSeconds) { FS47MapNote Note; Note.X = HauntLieAt.X; Note.Z = HauntLieAt.Y; Note.N = HauntLieN; V.Notes.Add(Note); }
		return;
	}
	const double Clock = F->Clock();
	const int32 Night = FS47FreeformSession::NightOf(Clock);
	if (!LieMay(true, bHauntLieDone, Night, FS47Happenings::NightHour(Clock))) return;
	// where: near the player's own most used spot (else where they are), but where nothing is planned tonight: a lie, not a lead
	bool bHave = false;
	FVector2D Near = FVector2D::ZeroVector;
	{
		int32 Best = INDEX_NONE;
		for (int32 I = 0; I < GHauntSpots.Num(); ++I) if (GHauntSpots[I].Secs >= SpotLeast && (Best == INDEX_NONE || GHauntSpots[I].Secs > GHauntSpots[Best].Secs)) Best = I;
		double Rx = 0, Rz = 0;
		if (Best != INDEX_NONE) { const FVector At = Middle(GHauntSpots[Best]); bHave = S47OpenLand::RoadOf(GHauntSpots[Best].Area, At.X, At.Z, Rx, Rz); }
		if (!bHave && M->Player && IsValid(M->Web.Get())) bHave = S47OpenLand::RoadOf(M->Web->Area(), M->Player->Pos.X, M->Player->Pos.Z, Rx, Rz);
		Near = FVector2D(Rx, Rz);
	}
	TArray<FVector2D> Planned;
	if (S47Hive::On() && F->EventPlaces)
		for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
			if (E.Night == Night && E.PlaceId.StartsWith(TEXT("place:")))
				if (const FS47EventPlace* P = F->EventPlaces->Find(E.PlaceId.Mid(6))) Planned.Add(FVector2D(P->X, P->Z));
	if (bHave) HauntLieAt = LieSpot(Near, uint32(F->Seed()) ^ uint32(Night * 2654435761u), Planned);
	if (!bHave) return;
	int32 Most = 0; for (const FS47MapNote& N : V.Notes) Most = FMath::Max(Most, N.N);
	HauntLieN = Most + 1; HauntLieStart = Now; bHauntLieDone = true;
	FS47MapNote Note; Note.X = HauntLieAt.X; Note.Z = HauntLieAt.Y; Note.N = HauntLieN; V.Notes.Add(Note);
	S47DreadPrinter::Note(M, TEXT("MAP SHEET"));
	UE_LOG(LogS47DreadHaunt, Display, TEXT("S47: dread haunt: night %d, the survey sheet carries mark %d the player never made (%.0f, %.0f road-local), for %.0f s"), Night, HauntLieN, HauntLieAt.X, HauntLieAt.Y, LieSeconds);
	if (M) M->RequestAutosave();
}

S47J::FObj S47DreadHaunt::Save()
{
	using namespace S47DreadHauntLocal;
	const S47J::FObj O = S47J::New();
	bool bAny = false;
	if (!GHauntSpots.IsEmpty())
	{
		TArray<FString> Areas; TArray<double> Xs, Zs, Ss, Ys;
		for (const FSpot& S : GHauntSpots) { Areas.Add(S.Area); Xs.Add(S.CX); Zs.Add(S.CZ); Ss.Add(FMath::RoundToDouble(S.Secs)); Ys.Add(S.Y); }
		S47J::Set(O, TEXT("spotArea"), Areas); S47J::Set(O, TEXT("spotX"), Xs); S47J::Set(O, TEXT("spotZ"), Zs); S47J::Set(O, TEXT("spotSecs"), Ss); S47J::Set(O, TEXT("spotY"), Ys);
		bAny = true;
	}
	if (bHauntWaitDone) { S47J::Set(O, TEXT("waited"), true); bAny = true; }
	if (bHauntLieDone) { S47J::Set(O, TEXT("lied"), true); bAny = true; }
	S47J::FObj P = O;
	S47DreadPrinter::Save(P);
	bAny |= O->Values.Num() > 0;
	return bAny ? O : S47J::FObj();
}

void S47DreadHaunt::Load(US47Main* M, const S47J::FObj& O)
{
	using namespace S47DreadHauntLocal;
	HauntHide(M, TEXT("a game loaded"));
	GHauntSpots.Reset(); bHauntWaitDone = bHauntLieDone = false; HauntLieStart = -1; HauntLieN = 0; HauntSampleLeft = 0; bHauntHaveLast = false; HauntTryAgain = 0;
	S47SetsQuiet::ResetSession();
	if (O.IsValid())
	{
		const TArray<FString> Areas = S47J::Strs(O, TEXT("spotArea"));
		const TArray<double> Xs = S47J::Nums(O, TEXT("spotX")), Zs = S47J::Nums(O, TEXT("spotZ")), Ss = S47J::Nums(O, TEXT("spotSecs")), Ys = S47J::Nums(O, TEXT("spotY"));
		const int32 N = FMath::Min(FMath::Min3(Areas.Num(), Xs.Num(), Zs.Num()), FMath::Min(Ss.Num(), MaxSpots));
		for (int32 I = 0; I < N; ++I)
		{
			if (Areas[I].IsEmpty() || !FMath::IsFinite(Xs[I]) || !FMath::IsFinite(Zs[I]) || !FMath::IsFinite(Ss[I])) continue;
			FSpot S; S.Area = Areas[I]; S.CX = int32(Xs[I]); S.CZ = int32(Zs[I]); S.Secs = FMath::Max(0.0, Ss[I]); S.Y = Ys.IsValidIndex(I) && FMath::IsFinite(Ys[I]) ? Ys[I] : 0.0;
			GHauntSpots.Add(S);
		}
		bHauntWaitDone = S47J::Bool(O, TEXT("waited"));
		bHauntLieDone = S47J::Bool(O, TEXT("lied"));
	}
	S47DreadPrinter::Load(O, M && M->Freeform ? M->Freeform->Seed() : 0);
}

bool S47DreadHaunt::SelfTest(TArray<FString>& Out)
{
	using namespace S47DreadHauntLocal;
	bool bOk = S47SetsQuiet::SelfTest(Out);
	bOk &= S47DreadPrinter::SelfTest(Out);
	bOk &= S47DreadPrinter::NotesSelfTest(Out); // N-65 (s47.dread.PrinterNotes): due, the copy, no banned word, no 47, the rows, the save
	bOk &= S47DreadPrinter::SubjectSelfTest(Out); // N-77 (s47.dread.PrinterSubject): the study rows, SUBJECT, no 47, the cap, the switch
	const auto Check = [&](bool bPass, const FString& Why) { Out.Add(FString::Printf(TEXT("%s dread haunt: %s"), bPass ? TEXT("ok") : TEXT("FAIL"), *Why)); bOk &= bPass; };
	Check(WaitsOn() && UiLieOn(), TEXT("s47.dread.WaitsThere and s47.dread.UiLie are 1 as shipped"));
	{
		TArray<FSpot> S;
		for (int32 I = 0; I < 120; ++I) Count(S, TEXT("saro"), 31.2, 1.5, -14.8, 1.0);   // the yard's corner, two minutes
		for (int32 I = 0; I < 60; ++I) Count(S, TEXT("saro"), 80.0, 1.0, 10.0, 1.0);     // the dish field, one
		for (int32 I = 0; I < 200; ++I) Count(S, TEXT("farm"), 5.0, 0.0, 5.0, 1.0);      // another area
		const int32 B = Habit(S, TEXT("saro"));
		const FVector Mid = B != INDEX_NONE ? Middle(S[B]) : FVector::ZeroVector;
		Check(S.Num() == 3 && B != INDEX_NONE && FMath::IsNearlyEqual(S[B].Secs, 120.0) && FVector2D::Distance(FVector2D(Mid.X, Mid.Z), FVector2D(31.2, -14.8)) < CellM && Mid.Y == 1.5,
			TEXT("the time stood still is counted by 6 m cell and area; the habit is the most used of this area, at its ground"));
		Check(Habit(S, TEXT("church")) == INDEX_NONE, TEXT("no habit where the player never stood"));
		TArray<FSpot> Few; for (int32 I = 0; I < 30; ++I) Count(Few, TEXT("saro"), 0, 0, 0, 1.0);
		Check(Habit(Few, TEXT("saro")) == INDEX_NONE, TEXT("half a minute is no habit (at least 90 s)"));
		TArray<FSpot> Full;
		for (int32 I = 0; I < MaxSpots; ++I) Count(Full, TEXT("land"), I * 10.0, 0, 0, 5.0 + I);
		Count(Full, TEXT("land"), -500, 0, -500, 1.0);
		Check(Full.Num() == MaxSpots && !Full.ContainsByPredicate([](const FSpot& P) { return P.Secs == 5.0; }), TEXT("at most 24 kept; the least used makes room"));
	}
	Check(!WaitMay(true, false, 21, 23, true, true, false) && WaitMay(true, false, 22, 22.5, true, true, false) && !WaitMay(true, false, 24, 21.9, true, true, false)
		&& !WaitMay(true, true, 24, 23, true, true, false) && !WaitMay(true, false, 24, 23, false, true, false) && !WaitMay(true, false, 24, 23, true, false, false)
		&& !WaitMay(true, false, 24, 23, true, true, true) && !WaitMay(false, false, 24, 23, true, true, false) && !WaitMay(true, false, 29, 23, true, true, false),
		TEXT("it waits only in week 4 (22-28) from 22:00, once a game, on foot out of doors, nothing else holding the night; never with the switch off"));
	Check(ShowNow(60, false) && !ShowNow(30, false) && !ShowNow(200, false) && !ShowNow(60, true), TEXT("it is there before the player arrives: 40-140 m off, the spot not in the middle of the view"));
	Check(GoneNow(15, false, 0, false, 1) && !GoneNow(20, false, 0, false, 1) && GoneNow(25, true, 0, false, 1) && GoneNow(60, false, 2, false, 10) && !GoneNow(60, false, 2, true, 10)
		&& !GoneNow(60, false, .5, false, 10) && GoneNow(60, false, 0, false, ShownMost),
		TEXT("gone when come near (16 m; 30 m at SARO), when looked at and then away, or after its while"));
	Check(LieMay(true, false, 25, 23) && !LieMay(true, true, 25, 23) && !LieMay(true, false, 20, 23) && !LieMay(true, false, 25, 20) && !LieMay(false, false, 25, 23),
		TEXT("the sheet lies once, in week 4 from 22:00; never with the switch off"));
	{
		const FVector2D Near(100, -40);
		bool bRing = true, bSame = true;
		for (uint32 Sd = 1; Sd < 40; ++Sd) { const FVector2D P = LieSpot(Near, Sd, TConstArrayView<FVector2D>()); const double D = FVector2D::Distance(P, Near); bRing &= D >= LieNearM - .01 && D <= LieFarM + .01; bSame &= P == LieSpot(Near, Sd, TConstArrayView<FVector2D>()); }
		// a planned place right on its first bearing: it goes elsewhere, clear of it
		const FVector2D First = LieSpot(Near, 7, TConstArrayView<FVector2D>());
		const TArray<FVector2D> Planned = { First, Near + (First - Near) * 1.3 };
		const FVector2D Moved = LieSpot(Near, 7, Planned);
		bool bClear = true; for (const FVector2D& P : Planned) bClear &= FVector2D::Distance(Moved, P) >= LieClearM;
		Check(bRing && bSame && bClear && FVector2D::Distance(Moved, Near) <= LieFarM + .01,
			TEXT("the lie's mark: 30-60 m from the player's spot, the same for the same seed, clear of every place with an act planned tonight (a lie, not a lead)"));
	}
	return bOk;
}
