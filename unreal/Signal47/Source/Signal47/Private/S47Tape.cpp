#include "S47Tape.h"
#include "UObject/GarbageCollection.h"
#include "S47SelfSource.h"
#include "S47Aftermath.h"
#include "S47AlienKinds.h"
#include "S47Audio.h"
#include "S47Dossier.h"
#include "S47Dread30.h"
#include "S47EventPlaces.h"
#include "S47FieldQuestions.h"
#include "S47FieldSources.h"
#include "S47FarmSite.h"
#include "S47Happenings.h"
#include "S47NightTally.h"
#include "S47Freeform.h"
#include "S47Inter.h"
#include "S47Kit.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47Props.h"
#include "S47Rumble.h"
#include "S47Crosstalk.h"
#include "S47Script.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "SS47FieldMap.h"
#include "SS47FieldInstruments.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Tape, Log, All);

namespace S47TapeLocal
{
	const TCHAR* const DeskProp = TEXT("cassette");   // Config/Props/saro.json: the portable recorder by the array's PC
	const TCHAR* const DeskUse = TEXT("ff:tape:desk");
	const TCHAR* const HissKey = TEXT("tape-hiss"), * const BedKey = TEXT("tape-bed");
	// SLEEP-TAPE-20261205 (N-35; S47Tape.h)
	TAutoConsoleVariable<int32> CvSleepTape(TEXT("s47.dread.SleepTape"), 1, TEXT("SLEEP-TAPE-20261205 (N-35): from night 15, once a game (twice with s47.dread.Rhythm), a rest at the station with the field recorder on the hall dresser may leave one take more on the cassette than the player made: dated in the middle of the sleep, in the hall, slow breathing close to the microphone and then footsteps coming nearer. Through the dread ledger (row SleepTape) on the sleep's night; never paid as evidence. 0: nothing is added while the player sleeps, as before. Read each time."));
	const TCHAR* const SigKey = TEXT("tape"); // EVIDENCE-DOSSIER slice 2: a known one's signature at the desk (S47AlienKinds::Follow)
	// The odd-sound generator's kind for a take whose one is known, -1 for none.
	int32 AlienOf(const FS47Tape::FTake& Tk) { return Tk.Odd.IsEmpty() ? -1 : S47Dossier::AlienKindOf(S47Dossier::KindOfId(Tk.OddKind)); }
	// A cassette's sound: the top end gone, the level down a little.
	constexpr float TapeLp = 3800, TapeGain = .7f;
	// REVIEW (dossier slice 2): the counter and the clock as the player reads them never print 47 (S47Script's shared rule)
	FString Counter(double Seconds) { return S47Script::PlayerCounter(Seconds); }
	FString ClockText(double Clock) { return S47Script::PlayerClock(Clock); }
	// The cassette's number as the player reads it: counted past any that would read 47, so no two cassettes share a number.
	int32 ShownTape(int32 N)
	{
		int32 Out = 0;
		for (int32 K = 0; K < FMath::Clamp(N, 0, 5000); ++K) { ++Out; while (FString::FromInt(Out).Contains(TEXT("47"))) { ++Out; } }
		return Out;
	}
	// The record of a take whose odd sound was heard through at the desk (and the self-test's sweep of it).
	FString HeardText(int32 N, const FString& Where, int32 Day, double Clock, double OddAt, const FString& Words)
	{
		return FString::Printf(TEXT("Cassette %d, recorded %s, day %d, %s. Played back at SARO: at %s on the counter you can hear %s. I did not hear it out there. It is on the tape."),
			ShownTape(N), *Where, Day, *ClockText(Clock), *Counter(OddAt), *Words);
	}
}

// ---------- the pure rules ----------

float FS47Tape::GainAt(double Metres)
{
	if (!FMath::IsFinite(Metres) || Metres >= 70) return 0.f;
	return float(FMath::Pow(FMath::Clamp(4.0 / FMath::Max(4.0, Metres), 0.0, 1.0), 1.1));
}

bool FS47Tape::SelfOddDue(int32 TakenNight, int32 Night, int32 GivenFor)
{
	return S47SelfSource::On() && S47SelfSource::SelfDue(TakenNight, Night) && GivenFor != TakenNight;
}

bool FS47Tape::Unheard(double Sense, double Level)
{
	return Sense >= .12 && Level < .15;
}

FString FS47Tape::OddSound(const FString& SourceId)
{
	// The kind of thing it was, as a microphone takes it: a body is something like voices, a light a low hum, marks and rings a pulse.
	if (SourceId.StartsWith(TEXT("body")) || SourceId == TEXT("visit") || SourceId == TEXT("door") || SourceId == TEXT("peek")) return TEXT("voices");
	if (SourceId.StartsWith(TEXT("night:landing")) || SourceId == TEXT("highway") || SourceId == TEXT("taken")) return TEXT("drone_52");
	if (SourceId.StartsWith(TEXT("director"))) return TEXT("carrier_hum");
	return TEXT("signal_pulses");
}

FString FS47Tape::OddWords(const FString& Sound)
{
	if (Sound == TEXT("voices")) return TEXT("something like voices, too far off or too low to make out");
	if (Sound == TEXT("drone_52")) return TEXT("a low hum that comes up under the hiss and stops");
	if (Sound == TEXT("carrier_hum")) return TEXT("a steady tone, faint, that is not the wind");
	return TEXT("a slow pulse, regular, under everything else");
}

FString FS47Tape::OddWordsOf(const FString& Sound, const FString& KindId)
{
	// EVIDENCE-DOSSIER slice 2: what each one's signature is like on a cassette, as the table's TAPE column has it. Never what it was.
	switch (S47Dossier::KindOfId(KindId))
	{
	case S47Dossier::EKind::Small: return TEXT("short runs of notes, each climbing a step and ending like a question, and a pause after each");
	case S47Dossier::EKind::Low: return TEXT("a double beat like a heart, quick, and breath that rasps close to the microphone");
	case S47Dossier::EKind::Tall: return TEXT("slow deep pulses, two low notes grinding on each other, and something like metal creaking");
	default: return OddWords(Sound);
	}
}

int32 FS47Tape::OddHeardCount() const
{
	int32 Count = 0;
	for (const FTake& Tk : Kept) Count += Tk.bOddHeard && !Tk.bSelf ? 1 : 0; // N-71: the player's own odd is never counted
	return Count;
}

FString FS47Tape::StopLine(int32 N, const FString& Counter, const FString& Top, bool bCaught, bool bQuiet)
{
	// HORROR-MEMORY-20261202 (s47.signal.ArrivalQuiet): the stop does not answer for the tape; the player finds it at SARO
	if (bCaught && bQuiet) return FString::Printf(TEXT("Tape %d stopped at %s. The meter jumped. Nothing I heard."), S47TapeLocal::ShownTape(N), *Counter);
	// FELT-0212: the stop says what the meter showed: a kick nobody heard is something on the tape
	if (bCaught) return FString::Printf(TEXT("Tape %d stopped at %s. The meter jumped on its own out here. Something on the tape. Play it at SARO."), S47TapeLocal::ShownTape(N), *Counter);
	return FString::Printf(TEXT("Tape %d stopped at %s. Only what you heard yourself, as far as the meter showed. Play it back on the %s at SARO."), S47TapeLocal::ShownTape(N), *Counter, *Top);
}

// ---------- a game's life ----------

void FS47Tape::Begin(const S47J::FObj& Saved)
{
	Stop();
	Life = MakeShared<uint8>(0);
	Kept.Reset(); Next = 1; bCarried = false; SelfOddFor = 0; Unbidden = 0; bForceSleep = false;
	EchoIndex = INDEX_NONE; EchoNeedle = 0; // HORROR-MEMORY-20261202
	if (Saved.IsValid())
	{
		bCarried = S47J::Bool(Saved, TEXT("carried"));
		SelfOddFor = FMath::Max(0, S47J::Int(Saved, TEXT("selfOddFor"), 0)); // N-71
		Next = FMath::Clamp(S47J::Int(Saved, TEXT("next"), 1), 1, 100000);
		Unbidden = FMath::Clamp(S47J::Int(Saved, TEXT("slept"), 0), 0, 100); // SLEEP-TAPE-20261205 (optional)
		for (const auto& V : S47J::Arr(Saved, TEXT("takes")))
		{
			const S47J::FObj* O = nullptr;
			if (!V.IsValid() || !V->TryGetObject(O) || !O) continue;
			FTake Tk;
			Tk.N = S47J::Int(*O, TEXT("n")); Tk.Day = S47J::Int(*O, TEXT("day")); Tk.Clock = S47J::Num(*O, TEXT("clock"));
			Tk.Where = S47J::Str(*O, TEXT("where")).Left(120); Tk.bOutdoors = S47J::Bool(*O, TEXT("out"), true);
			Tk.RoadX = S47J::Num(*O, TEXT("x"), 0); Tk.RoadZ = S47J::Num(*O, TEXT("z"), 0);
			Tk.bPlaced = (*O)->HasField(TEXT("x")) && FMath::IsFinite(Tk.RoadX) && FMath::IsFinite(Tk.RoadZ) && FMath::Abs(Tk.RoadX) < 1e6 && FMath::Abs(Tk.RoadZ) < 1e6;
			Tk.Seconds = FMath::Clamp(float(S47J::Num(*O, TEXT("seconds"))), 0.f, SideSeconds);
			Tk.Odd = S47J::Str(*O, TEXT("odd")).Left(40); Tk.OddAt = float(S47J::Num(*O, TEXT("oddAt"), -1)); Tk.OddGain = FMath::Clamp(float(S47J::Num(*O, TEXT("oddGain"))), 0.f, 1.f);
			{ const FString Kind = S47J::Str(*O, TEXT("oddKind")); if (!Tk.Odd.IsEmpty() && S47Dossier::KindOfId(Kind) != S47Dossier::EKind::None) Tk.OddKind = Kind; } // slice 2
			Tk.bPlayed = S47J::Bool(*O, TEXT("played")); Tk.bOddHeard = S47J::Bool(*O, TEXT("oddHeard"));
			Tk.bSelf = !Tk.Odd.IsEmpty() && S47J::Bool(*O, TEXT("oddSelf")); // N-71
			Tk.bUnbidden = S47J::Bool(*O, TEXT("unbidden")); // SLEEP-TAPE-20261205 (optional)
			// DREAD-HOLE-20261202: a blank span (optional)
			if ((*O)->HasField(TEXT("blankFrom"))) { Tk.BlankFrom = float(S47J::Num(*O, TEXT("blankFrom"), -1)); Tk.BlankTo = float(S47J::Num(*O, TEXT("blankTo"), -1)); if (!(Tk.BlankFrom >= 0 && Tk.BlankTo > Tk.BlankFrom && Tk.BlankTo <= SideSeconds + 1)) Tk.BlankFrom = Tk.BlankTo = -1; }
			for (const auto& Sv : S47J::Arr(*O, TEXT("sounds")))
			{
				const S47J::FObj* So = nullptr;
				if (!Sv.IsValid() || !Sv->TryGetObject(So) || !So || Tk.Sounds.Num() >= MostSounds) continue;
				FSound Clip; Clip.At = float(S47J::Num(*So, TEXT("t"))); Clip.Name = S47J::Str(*So, TEXT("s")).Left(80);
				Clip.Gain = FMath::Clamp(float(S47J::Num(*So, TEXT("g"), 1)), 0.f, 2.f); Clip.Rate = FMath::Clamp(float(S47J::Num(*So, TEXT("r"), 1)), .25f, 4.f); Clip.Lp = float(S47J::Num(*So, TEXT("lp")));
				if (!Clip.Name.IsEmpty() && Clip.At >= 0 && Clip.At <= SideSeconds) Tk.Sounds.Add(Clip);
			}
			if (Tk.N > 0 && Kept.Num() < MostTakes) Kept.Add(Tk);
		}
	}
	// The key, once: through the session, so that a new one finds it too (as the counter's).
	if (M && !M->Keys.ContainsByPredicate([](const US47Main::FKeyHandler& K) { return K.Action == FName(TEXT("tape")); }))
	{
		US47Main* Owner = M;
		M->OnAction(TEXT("tape"), [Owner] { return IsValid(Owner) && Owner->IsFreeform() && Owner->Freeform && Owner->Freeform->Tape && Owner->Freeform->Tape->ToggleRecord(); });
	}
	bHooked = false;
}

void FS47Tape::Stop()
{
	// The session also stops from US47Main's destructor during final UObject purge.
	// Audio can already be destroyed. Invalidate its weak tap without dereferencing it.
	if (IsEngineExitRequested() || IsGarbageCollecting() || !IsValid(M) || M->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed))
	{
		Life.Reset();
		bRec = false;
		PlayIndex = INDEX_NONE;
		return;
	}
	if (bRec) Finish();
	StopPlay();
	if (M && IsValid(M->Audio)) M->Audio->Tap = nullptr;
	Life.Reset();
}

namespace S47TapeLocal
{
	TAutoConsoleVariable<int32> CvTapeLive(TEXT("s47.save.TapeLive"), 1, TEXT("N-61: a recording that is running when the game is saved (leaving a building, the autosave) is kept in the save as a finished take as long as it was; Continue finds it among the tapes. 0 = as before: only finished tapes are saved, the running one is lost."), ECVF_Default);
}
bool FS47Tape::LiveOn() { return S47TapeLocal::CvTapeLive.GetValueOnAnyThread() != 0; }

static TAutoConsoleVariable<int32> CVarSaveTapeTake(TEXT("s47.save.TapeTake"), 1, TEXT("N-31: 1 a take still running when the game saves (autosave, leaving SARO) is written as a finished take of what is on the tape so far (same pay and evidence as any take, never more; the recorder keeps running); 0 only finished takes are saved, as before. Read at save."));

// N-31 (s47.save.TapeTake) and N-61 (s47.save.TapeLive), one path: the running take is saved only with both on; either at 0 is as before
TArray<FS47Tape::FTake> FS47Tape::TakesToSave(int32& NextOut) const
{
	TArray<FTake> Out = Kept;
	NextOut = Next;
	if (bRec && CVarSaveTapeTake.GetValueOnGameThread() != 0 && LiveOn())
	{
		FTake Part = Rec;
		Part.Seconds = float(FMath::Min(FMath::Max(RecT, double(HoleEnd)), double(SideSeconds)));
		if (BestSense > 0) { Part.Odd = OddSound(BestSource); Part.OddGain = float(FMath::Clamp(BestSense, .15, .6)); Part.OddKind = BestKind; Part.bSelf = BestSource == S47SelfSource::Id; }
		else { Part.Odd.Empty(); Part.OddAt = -1; Part.OddKind.Empty(); Part.bSelf = false; }
		if (Part.Seconds >= 2 && Part.N > 0)
		{
			Out.Add(Part); NextOut = FMath::Max(Next, Part.N + 1);
			while (Out.Num() > MostTakes) Out.RemoveAt(0);
			if (LiveLogged != Part.N) { LiveLogged = Part.N; UE_LOG(LogS47Tape, Display, TEXT("S47: tape %d saved while running: %.0f s, %d sounds"), Part.N, Part.Seconds, Part.Sounds.Num()); }
		}
	}
	return Out;
}

S47J::FObj FS47Tape::Save() const
{
	auto O = S47J::New();
	int32 NextSave = Next;
	const TArray<FTake> Takes = TakesToSave(NextSave);
	if (!bCarried && Takes.IsEmpty()) return O;
	S47J::Set(O, TEXT("carried"), bCarried);
	if (SelfOddFor > 0) S47J::Set(O, TEXT("selfOddFor"), SelfOddFor); // N-71
	S47J::Set(O, TEXT("next"), NextSave);
	if (Unbidden > 0) S47J::Set(O, TEXT("slept"), Unbidden); // SLEEP-TAPE-20261205
	TArray<TSharedPtr<FJsonValue>> List;
	for (const FTake& Tk : Takes)
	{
		auto E = S47J::New();
		S47J::Set(E, TEXT("n"), Tk.N); S47J::Set(E, TEXT("day"), Tk.Day); S47J::Set(E, TEXT("clock"), Tk.Clock); S47J::Set(E, TEXT("where"), Tk.Where);
		S47J::Set(E, TEXT("out"), Tk.bOutdoors); S47J::Set(E, TEXT("seconds"), double(Tk.Seconds));
		if (Tk.bPlaced) { S47J::Set(E, TEXT("x"), FMath::RoundToDouble(Tk.RoadX * 10) / 10); S47J::Set(E, TEXT("z"), FMath::RoundToDouble(Tk.RoadZ * 10) / 10); }
		if (!Tk.Odd.IsEmpty()) { S47J::Set(E, TEXT("odd"), Tk.Odd); S47J::Set(E, TEXT("oddAt"), double(Tk.OddAt)); S47J::Set(E, TEXT("oddGain"), double(Tk.OddGain)); if (!Tk.OddKind.IsEmpty()) S47J::Set(E, TEXT("oddKind"), Tk.OddKind); }
		S47J::Set(E, TEXT("played"), Tk.bPlayed); S47J::Set(E, TEXT("oddHeard"), Tk.bOddHeard);
		if (Tk.bSelf && !Tk.Odd.IsEmpty()) S47J::Set(E, TEXT("oddSelf"), true); // N-71
		if (Tk.bUnbidden) S47J::Set(E, TEXT("unbidden"), true); // SLEEP-TAPE-20261205
		if (Tk.BlankFrom >= 0) { S47J::Set(E, TEXT("blankFrom"), double(Tk.BlankFrom)); S47J::Set(E, TEXT("blankTo"), double(Tk.BlankTo)); } // DREAD-HOLE-20261202
		TArray<TSharedPtr<FJsonValue>> Snds;
		for (const FSound& Clip : Tk.Sounds)
		{
			auto So = S47J::New();
			S47J::Set(So, TEXT("t"), FMath::RoundToDouble(Clip.At * 100) / 100); S47J::Set(So, TEXT("s"), Clip.Name); S47J::Set(So, TEXT("g"), FMath::RoundToDouble(Clip.Gain * 1000) / 1000);
			if (Clip.Rate != 1.f) S47J::Set(So, TEXT("r"), double(Clip.Rate));
			if (Clip.Lp > 0) S47J::Set(So, TEXT("lp"), double(Clip.Lp));
			Snds.Add(MakeShared<FJsonValueObject>(So));
		}
		E->SetArrayField(TEXT("sounds"), Snds);
		List.Add(MakeShared<FJsonValueObject>(E));
	}
	O->SetArrayField(TEXT("takes"), List);
	return O;
}

// ---------- the desk ----------

bool FS47Tape::Hook()
{
	if (bHooked) return true;
	if (!M || !M->Web || !M->Inter) return false;
	const int32 Node = AS47Props::PlacedNode(S47TapeLocal::DeskProp);
	if (Node < 0) return false;
	// FIX-20261110: on the hall dresser; without the dresser's model the recorder goes back where it was, on the desk.
	bHall = AS47Props::PlacedMesh(TEXT("hallDresser")) != nullptr;
	if (!bHall) if (UStaticMeshComponent* Mesh = AS47Props::PlacedMesh(S47TapeLocal::DeskProp)) { Mesh->SetWorldLocation(S47Three::ToUE(FVector(-3.12, .78, -3.82))); UE_LOG(LogS47Tape, Display, TEXT("S47: tape: no hall dresser in this build, the recorder is on the control room desk")); }
	FS47Interactable I;
	I.Id = S47TapeLocal::DeskUse;
	I.Object = M->Web->ObjAt(Node);
	I.Range = 2.6;
	const TWeakPtr<uint8> Guard = Life;
	I.Label = [this, Guard]() -> FString
	{
		if (!Guard.IsValid() || !M || !M->IsFreeform()) return FString();
		if (bCarried) return FString::Printf(TEXT("Put the field recorder back on the %s"), Top());
		if (Playing()) return TEXT("Stop the tape");
		return Kept.IsEmpty() ? FString(TEXT("Field recorder / take it with you")) : FString(TEXT("Field recorder / play a cassette, or take it with you"));
	};
	I.Use = [this, Guard] { if (Guard.IsValid()) UseDesk(); };
	I.Examine = [this, Guard]() -> FString
	{
		if (!Guard.IsValid()) return FString();
		return bCarried ? FString::Printf(TEXT("The recorder's place on the %s, a clean square in the dust."), Top()) : FString(TEXT("A portable cassette recorder, the kind radio people carry: a meter, a microphone socket, a C-60 in it."));
	};
	M->Inter->Add(I);
	M->Web->MarkUsable(Node, I.Id);
	bHooked = true;
	Show();
	return true;
}

void FS47Tape::Show()
{
	if (UStaticMeshComponent* Mesh = AS47Props::PlacedMesh(S47TapeLocal::DeskProp)) Mesh->SetVisibility(!bCarried, true);
}

FVector FS47Tape::Desk() const
{
	if (const UStaticMeshComponent* Mesh = AS47Props::PlacedMesh(S47TapeLocal::DeskProp)) return S47Three::ToThree(Mesh->GetComponentLocation());
	return FVector(-3.12, .9, -3.82);
}

FVector FS47Tape::Ear() const
{
	if (!M || !M->Player) return FVector::ZeroVector;
	return FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z);
}

FString FS47Tape::PlaceTitle() const
{
	if (M && M->Freeform && M->Freeform->EventPlaces)
		if (const FS47EventPlace* Pl = M->Freeform->EventPlaces->Nearest(600)) return Pl->Title;
	return TEXT("out on the land");
}

void FS47Tape::UseDesk()
{
	if (!M || !M->Freeform) return;
	if (bCarried)
	{
		if (bRec) Finish();
		bCarried = false; Show();
		if (M->Audio) M->Audio->Play(TEXT("click"), .5f, Desk());
		if (M->UI) M->UI->Toast(Kept.IsEmpty() ? FString::Printf(TEXT("Recorder back on the %s."), Top()) : FString::Printf(TEXT("Recorder back on the %s. Use it to play a cassette."), Top()), 4);
		M->RequestAutosave();
		return;
	}
	if (Playing()) { StopPlay(); return; }
	OpenDesk();
}

void FS47Tape::OpenDesk()
{
	if (!M || !M->UI) return;
	using namespace S47TapeLocal;
	TArray<S47Kit::FW> Offer;
	const TWeakPtr<uint8> Guard = Life;
	Offer.Add(S47Kit::Paper(TEXT("A portable cassette recorder. The station's field recorder, a C-60 in it, a stick microphone on a cord. Press RECORD out there, play it back here.")));
	for (int32 I = Kept.Num() - 1, Shown = 0; I >= 0 && Shown < 6; --I, ++Shown)
	{
		const FTake& Tk = Kept[I];
		const FString Label = FString::Printf(TEXT("PLAY / Tape %d, day %d, %s, %s / %s"), ShownTape(Tk.N), Tk.Day, *ClockText(Tk.Clock), *Tk.Where, *Counter(Tk.Seconds));
		Offer.Add(S47Kit::Button(Label, [this, Guard, I] { if (Guard.IsValid()) { if (M && M->UI) M->UI->Close(); PlayTake(I); } }, I == Kept.Num() - 1));
	}
	Offer.Add(S47Kit::Button(TEXT("Take the recorder with you"), [this, Guard]
	{
		if (!Guard.IsValid() || !M) return;
		bCarried = true; Show();
		if (M->UI) { M->UI->Close(); M->UI->Toast(FString::Printf(TEXT("Field recorder. %s starts and stops it; a side runs about half an hour."), *S47Keys::Said(TEXT("tape"))), 5); }
		if (M->Audio) M->Audio->Play(TEXT("click"), .5f, Desk());
		UE_LOG(LogS47Tape, Display, TEXT("S47: tape: recorder taken from the desk"));
		M->RequestAutosave();
	}, Kept.IsEmpty()));
	Offer.Add(S47Kit::Button(TEXT("Leave it"), [this] { if (M && M->UI) M->UI->Close(); }));
	M->UI->Open(S47Kit::Shell(M->UI, TEXT("FIELD RECORDER"), S47Kit::Col(Offer), 860));
}

// ---------- recording ----------

bool FS47Tape::ToggleRecord()
{
	if (!M || !M->Freeform || !M->Freeform->Active()) return false;
	if (bRec) { Finish(); return true; }
	if (!bCarried)
	{
		if (M->UI) M->UI->Toast(FString::Printf(TEXT("The field recorder is %s."), Where()), 3.5f);
		return true;
	}
	if (!IsValid(M->Audio)) return false;
	EchoIndex = INDEX_NONE; EchoNeedle = 0; // HORROR-MEMORY (review): recording stops an echo, its needle is the recorder's own
	bRec = true; RecT = 0; SenseTry = 0; BestSense = 0; BestSource.Empty(); BestKind.Empty(); MeterLevel = 0; MeterKick = 0;
	Rec = FTake(); HoleEnd = 0; // DREAD-HOLE-20261202
	Rec.N = Next; Rec.Day = M->Freeform->Day(); Rec.Clock = M->Freeform->Clock(); Rec.Where = PlaceTitle();
	Rec.bOutdoors = !(M->World && M->World->Indoors(Ear()));
	{
		double Facing = 0; FString OnLeg; bool bInCab = false;
		Rec.bPlaced = S47FieldMap::Me(M, Rec.RoadX, Rec.RoadZ, Facing, OnLeg, bInCab);
	}
	const TWeakPtr<uint8> Guard = Life;
	M->Audio->Tap = [this, Guard](const FString& Name, const FS47Sound& O) { if (Guard.IsValid()) Heard(Name, O); };
	M->Audio->Play(TEXT("click"), .45f);
	if (M->UI) M->UI->Toast(FString::Printf(TEXT("Recording. Tape %d. %s stops it."), S47TapeLocal::ShownTape(Rec.N), *S47Keys::Said(TEXT("tape"))), 3.5f);
	UE_LOG(LogS47Tape, Display, TEXT("S47: tape %d recording at %s, %s"), Rec.N, *Rec.Where, Rec.bOutdoors ? TEXT("outdoors") : TEXT("indoors"));
	return true;
}

void FS47Tape::Heard(const FString& Name, const FS47Sound& O)
{
	if (!bRec || Rec.Sounds.Num() >= MostSounds) return;
	// The score is not in the room; the radio and the walkie are.
	if (O.Dest == TEXT("music")) return;
	float G = O.Gain;
	// M7 (Tom, 9 November): the better field recorder's gun microphone (FS47Openings "field_recorder") hears twice as far
	const bool bGun = M && M->Freeform && M->Freeform->HasKit(TEXT("field_recorder"));
	if (O.At.IsSet()) G *= GainAt(FVector::Distance(*O.At, Ear()) * (bGun ? 0.5 : 1.0));
	else G *= O.Dest == TEXT("radio") || O.Dest == TEXT("radioBus") ? .6f : .5f;
	if (G < .01f) return;
	MeterLevel = FMath::Max(MeterLevel, FMath::Clamp(G * .9f, 0.f, .8f)); // FELT-0212: the meter rides what the microphone takes
	FSound Clip; Clip.At = float(RecT + O.When); Clip.Name = Name; Clip.Gain = G; Clip.Rate = O.Rate; Clip.Lp = O.Lp;
	if (Clip.At > SideSeconds) return;
	// DREAD-HOLE-20261202 (s47.dread.GapTape): nothing goes on a blank span, and a clip due after what is already on the take (a hole
	// written ahead) goes in at its place, so the take stays in order of its times (playback, the echo and the meter walk it in order).
	// Off: appended as before.
	if (FS47Aftermath::GapTapeOn())
	{
		if (Rec.InBlank(Clip.At)) return;
		Rec.Sounds.Insert(Clip, SortedSlot(Rec.Sounds, Clip.At));
	}
	else Rec.Sounds.Add(Clip);
}

int32 FS47Tape::SortedSlot(const TArray<FSound>& Sounds, float At)
{
	int32 I = Sounds.Num();
	while (I > 0 && Sounds[I - 1].At > At) --I; // from the end: in the usual case (in order) this is the end at once
	return I;
}

bool FS47Tape::WriteHole(const TArray<FSound>& Block, float Span, bool bBlank)
{
	if (!bRec || Span <= 0) return false;
	const float From = float(RecT), Left = SideSeconds - From;
	if (Left < MinHole) return false;
	const float K = Span > Left ? Left / Span : 1.f; // squeezed to the side
	const float To = FMath::Min(From + Span * K, SideSeconds);
	if (bBlank)
	{
		Rec.BlankFrom = From; Rec.BlankTo = To;
		Rec.Sounds.RemoveAll([this](const FSound& S) { return Rec.InBlank(S.At); });
	}
	else for (const FSound& Cue : Block)
	{
		if (Rec.Sounds.Num() >= MostSounds) break;
		FSound Clip = Cue; Clip.At = FMath::Min(From + FMath::Clamp(Cue.At, 0.f, Span) * K, SideSeconds);
		if (Clip.At <= SideSeconds) Rec.Sounds.Insert(Clip, SortedSlot(Rec.Sounds, Clip.At));
	}
	HoleEnd = FMath::Max(HoleEnd, To);
	UE_LOG(LogS47Tape, Display, TEXT("S47: tape %d: the hole from %.1f to %.1f s%s"), Rec.N, From, To, bBlank ? TEXT(", blank") : TEXT(""));
	return true;
}

void FS47Tape::Finish()
{
	if (!bRec) return;
	bRec = false;
	if (M && IsValid(M->Audio)) { M->Audio->Tap = nullptr; M->Audio->Play(TEXT("click"), .45f); }
	Rec.Seconds = float(FMath::Min(FMath::Max(RecT, double(HoleEnd)), double(SideSeconds))); // DREAD-HOLE-20261202: a hole written is kept whole (HoleEnd 0 otherwise)
	HoleEnd = 0;
	// What the microphone had that the player did not: the nearest it came, if it came at all.
	if (BestSense > 0) { Rec.Odd = OddSound(BestSource); Rec.OddGain = float(FMath::Clamp(BestSense, .15, .6)); Rec.OddKind = BestKind; Rec.bSelf = BestSource == S47SelfSource::Id; }
	else { Rec.Odd.Empty(); Rec.OddAt = -1; Rec.OddKind.Empty(); Rec.bSelf = false; }
	if (Rec.Seconds >= 2)
	{
		Kept.Add(Rec); ++Next;
		while (Kept.Num() > MostTakes) Kept.RemoveAt(0); // taped over
		if (S47FieldQuestions::TapeFeel())
		{
			// FELT-0212 (s47.field.TapeFeel): the stop differs: something on the tape has its own line and its own sound
			const bool bCaught = !Rec.Odd.IsEmpty() && !Rec.bSelf; // N-71: the player's own odd stops as a plain tape (no line of its own, no sound, no SayOnce)
			// HORROR-CRIT3-20261203 (s47.hive.QuietToasts): "Something on the tape. Play it at SARO." at most once in a save, then the quiet stop
			const bool bTapeQuiet = S47Crosstalk::ArrivalQuietOn() || (bCaught && !S47Crosstalk::SayOnce(M && M->Freeform ? M->Freeform->Attention.Get() : nullptr, TEXT("tape_odd")));
			if (M && M->UI) M->UI->Toast(StopLine(Rec.N, S47TapeLocal::Counter(Rec.Seconds), Top(), bCaught, bTapeQuiet), bCaught ? 6.f : 4.f);
			if (bCaught && M && IsValid(M->Audio))
			{
				// the transport's thunk, then the low hum of the playback head as the tape stops on it
				FS47Sound Thunk; Thunk.Gain = .4f; Thunk.Rate = .7f; Thunk.When = .08f; M->Audio->Sfx(TEXT("thudSoft"), Thunk);
				M->Audio->Beep(110.f, .5f, .05f, .15f, TEXT("sine")); M->Audio->Beep(165.f, .35f, .03f, .3f, TEXT("sine"));
			}
		}
		else if (M && M->UI) M->UI->Toast(FString::Printf(TEXT("Tape %d stopped at %s. Play it back on the %s at SARO."), S47TapeLocal::ShownTape(Rec.N), *S47TapeLocal::Counter(Rec.Seconds), Top()), 4);
		UE_LOG(LogS47Tape, Display, TEXT("S47: tape %d stopped: %.0f s, %d sounds, %s"), Rec.N, Rec.Seconds, Rec.Sounds.Num(), Rec.Odd.IsEmpty() ? TEXT("nothing else") : *FString::Printf(TEXT("%s at %.1f s (sense %.2f, %s)"), *Rec.Odd, Rec.OddAt, BestSense, *BestSource));
		if (M) M->RequestAutosave();
	}
}

// ---------- playing back ----------

bool FS47Tape::PlayTake(int32 Index)
{
	if (!Kept.IsValidIndex(Index) || bCarried || !M || !IsValid(M->Audio)) return false;
	StopPlay();
	EchoIndex = INDEX_NONE; EchoNeedle = 0; // HORROR-MEMORY (review): the desk's playback stops an echo on the monitor
	PlayIndex = Index; PlayNext = 0; PlayT = -.6; bOddPlayed = false; bBlankHush = false;
	const FVector At = Desk();
	M->Audio->Play(TEXT("click"), .5f, At);
	M->Audio->Loop(S47TapeLocal::HissKey, TEXT("static_noise"), .035f, At);
	if (Kept[Index].bOutdoors) M->Audio->Loop(S47TapeLocal::BedKey, TEXT("wind"), .07f, At);
	UE_LOG(LogS47Tape, Display, TEXT("S47: tape %d playing on the desk"), Kept[Index].N);
	return true;
}

void FS47Tape::StopPlay()
{
	if (PlayIndex == INDEX_NONE) return;
	if (Kept.IsValidIndex(PlayIndex)) Kept[PlayIndex].bPlayed = true;
	PlayIndex = INDEX_NONE;
	S47AlienKinds::Hush(S47TapeLocal::SigKey); // EVIDENCE-DOSSIER slice 2
	if (!IsEngineExitRequested() && !IsGarbageCollecting() && IsValid(M) && IsValid(M->Audio)) { M->Audio->Stop(S47TapeLocal::HissKey, .1f); M->Audio->Stop(S47TapeLocal::BedKey, .1f); M->Audio->Play(TEXT("click"), .5f, Desk()); }
}

// ---------- HORROR-MEMORY-20261202: the player's own tape on the receiver's monitor (s47.hive.EchoQuiet "taped") ----------

float FS47Tape::EchoKickAt(const FTake& Tk)
{
	if (!Tk.Odd.IsEmpty() && Tk.OddAt >= 0) return FMath::Min(Tk.OddAt, Tk.Seconds);
	float Loud = -1.f, At = Tk.Seconds * .5f;
	for (const FSound& S : Tk.Sounds) if (S.Gain > Loud && S.At <= Tk.Seconds) { Loud = S.Gain; At = S.At; }
	return FMath::Clamp(At, 0.f, FMath::Max(0.f, Tk.Seconds));
}

bool FS47Tape::PlayEcho()
{
	if (Kept.IsEmpty() || Echoing() || Playing() || bRec || !M || !IsValid(M->Audio)) return false; // (review: never while recording)
	const FTake& Tk = Kept.Last();
	if (Tk.Seconds < 2) return false;
	EchoIndex = Kept.Num() - 1; EchoKick = EchoKickAt(Tk);
	EchoT = FMath::Max(0., double(EchoKick) - EchoLead); EchoEnd = FMath::Min(double(Tk.Seconds), double(EchoKick) + EchoTail);
	EchoNext = 0; while (EchoNext < Tk.Sounds.Num() && Tk.Sounds[EchoNext].At < EchoT) ++EchoNext;
	bEchoKicked = false; EchoNeedle = 0;
	UE_LOG(LogS47Tape, Display, TEXT("S47: tape %d echoed on the receiver's monitor from %s, the kick at %s"), Tk.N, *S47TapeLocal::Counter(EchoT), *S47TapeLocal::Counter(EchoKick));
	return true;
}

float FS47Tape::EchoLevel() const { return Echoing() ? FMath::Clamp(EchoNeedle, 0.f, 1.f) : -1.f; }

void FS47Tape::StepEcho(double Dt)
{
	if (!Echoing()) return;
	if (!Kept.IsValidIndex(EchoIndex) || !M || !IsValid(M->Audio) || bRec || Playing()) { EchoIndex = INDEX_NONE; EchoNeedle = 0; return; }
	const FTake& Tk = Kept[EchoIndex];
	EchoT += Dt;
	// its own sounds, through the monitor's small speaker: thin, low, unplaced
	while (EchoNext < Tk.Sounds.Num() && Tk.Sounds[EchoNext].At <= EchoT)
	{
		const FSound& Clip = Tk.Sounds[EchoNext++];
		FS47Sound O; O.Gain = Clip.Gain * S47TapeLocal::TapeGain * .55f; O.Rate = Clip.Rate; O.Lp = 1900.f;
		M->Audio->Sfx(Clip.Name, O);
	}
	EchoNeedle = FMath::Max(.05f, EchoNeedle - float(Dt) * 1.2f) + .02f * FMath::Sin(float(EchoT) * 9.1f);
	if (!bEchoKicked && EchoT >= EchoKick)
	{
		bEchoKicked = true; EchoNeedle = 1.f;
		if (!Tk.Odd.IsEmpty()) { FS47Sound O; O.Gain = Tk.OddGain * .4f; O.Rate = .85f; O.Lp = 900; O.Dur = 4.f; M->Audio->Sfx(Tk.Odd, O); }
		S47Rumble::Pulse(M, .35f, .2f, S47Rumble::Tick);
	}
	// the recorder's own needle and counter, as it was out there (never over a recording's own: the echo stops when one starts)
	S47FieldInstruments::FTape View; View.Seconds = float(EchoT); View.Take = Tk.N; View.bCaught = bEchoKicked && !Tk.Odd.IsEmpty();
	View.Level = FMath::Clamp(EchoNeedle, 0.f, 1.f); View.Kick = bEchoKicked ? FMath::Max(0.f, 1.f - float(EchoT - EchoKick) * .8f) : 0.f;
	S47FieldInstruments::Tape(View);
	if (EchoT >= EchoEnd) { EchoIndex = INDEX_NONE; EchoNeedle = 0; }
}

void FS47Tape::Step(double Dt)
{
	if (!M || !M->Freeform || !M->Freeform->Active()) return;
	if (!bHooked) Hook();
	StepEcho(Dt);
	const bool bHeld = M->Freeform->Held();
	if (bRec)
	{
		if (!bCarried) { Finish(); return; }
		if (!bHeld) RecT += Dt;
		// Four times a second: what is out there within the microphone's reach, against what the player can feel of it.
		SenseTry -= Dt;
		if (SenseTry <= 0 && M->Omen)
		{
			SenseTry = .25;
			FVector From = FVector::ZeroVector; bool bComing = false;
			const double Sense = M->Omen->SenseAt(Ear(), M->Freeform && M->Freeform->HasKit(TEXT("field_recorder")) ? 3.6 : 2.4, &From, &bComing);
			if (Unheard(Sense, M->Omen->Level()) && Sense > BestSense)
			{
				if (BestSense <= 0) // FELT-0212: the needle kicks the first time, on its own
				{
					MeterKick = 1.f;
					if (S47Crosstalk::ArrivalQuietOn()) S47Rumble::Pulse(M, .35f, .2f, S47Rumble::Tick); // HORROR-MEMORY-20261202 (critique 15): the tick the kick lacked
				}
				BestSense = Sense; Rec.OddAt = float(RecT);
				double Nearest = 1e18;
				for (const FS47OmenSource& Src : M->Omen->Sources())
				{
					if (Src.bHushOnly) continue; // HORROR-LADDER-20261202: a felt hush is no source
					const double D = FVector::DistSquared(Src.At, From);
					if (D < Nearest) { Nearest = D; BestSource = Src.Id; }
				}
				// EVIDENCE-DOSSIER slice 2: which one, where its source knows, at this moment (the visit's kind is the visit's now)
				const S47Dossier::EKind Was = S47Dossier::KindOfOmen(BestSource, M->Freeform && M->Freeform->FarmSite ? M->Freeform->FarmSite->VisitKind() : 0);
				BestKind = Was == S47Dossier::EKind::None ? FString() : FString(S47Dossier::KindId(Was));
			}
		}
		// N-71 (s47.body.SelfSource): the first recording of the two nights after a taking takes the player themselves, once, when
		// nothing out there was on it yet (something real after it still takes its place, as a nearer source would)
		if (bRec && BestSense <= 0 && RecT >= SelfOddAfter && S47SelfSource::Active() && M->Freeform->Aftermath)
		{
			const int32 Taken = M->Freeform->Aftermath->TakenOn();
			if (SelfOddDue(Taken, FS47FreeformSession::NightOf(M->Freeform->Clock()), SelfOddFor))
			{
				SelfOddFor = Taken; BestSense = .15; BestSource = S47SelfSource::Id; BestKind.Empty(); Rec.OddAt = float(RecT); MeterKick = 1.f;
				UE_LOG(LogS47Tape, Display, TEXT("S47: body: tape %d took the player at %s (the nights after the taking on night %d)"), Rec.N, *S47TapeLocal::Counter(RecT), Taken);
			}
		}
		// FELT-0212 (s47.field.TapeFeel): REC, the reels and the level needle while it runs
		if (bRec && S47FieldQuestions::TapeFeel() && S47FieldQuestions::InstrumentsLive(M))
		{
			MeterLevel = FMath::Max(0.f, MeterLevel - float(Dt) * 1.4f); MeterKick = FMath::Max(0.f, MeterKick - float(Dt) * .8f);
			S47FieldInstruments::FTape View; View.Seconds = float(RecT); View.Take = Rec.N; View.bCaught = BestSense > 0;
			View.Level = FMath::Clamp(.06f + MeterLevel + .03f * FMath::Sin(float(RecT) * 7.3f), 0.f, 1.f); View.Kick = MeterKick;
			S47FieldInstruments::Tape(View);
		}
		if (RecT >= SideSeconds) Finish();
	}
	if (PlayIndex != INDEX_NONE && Kept.IsValidIndex(PlayIndex))
	{
		FTake& Tk = Kept[PlayIndex];
		PlayT += Dt;
		const FVector At = Desk();
		while (PlayNext < Tk.Sounds.Num() && Tk.Sounds[PlayNext].At <= PlayT)
		{
			const FSound& Clip = Tk.Sounds[PlayNext++];
			if (Tk.InBlank(Clip.At)) continue; // DREAD-HOLE-20261202
			FS47Sound O; O.Gain = Clip.Gain * S47TapeLocal::TapeGain; O.Rate = Clip.Rate; O.At = At; O.Lp = Clip.Lp > 0 ? FMath::Min(Clip.Lp, S47TapeLocal::TapeLp) : S47TapeLocal::TapeLp;
			M->Audio->Sfx(Clip.Name, O);
		}
		// DREAD-HOLE-20261202 (s47.dread.GapTape): over a blank span not even the hiss or the bed; they come back after it
		if (Tk.InBlank(float(PlayT)) != bBlankHush)
		{
			bBlankHush = !bBlankHush;
			if (bBlankHush) { M->Audio->Stop(S47TapeLocal::HissKey, .02f); M->Audio->Stop(S47TapeLocal::BedKey, .02f); }
			else { M->Audio->Loop(S47TapeLocal::HissKey, TEXT("static_noise"), .035f, At); if (Tk.bOutdoors) M->Audio->Loop(S47TapeLocal::BedKey, TEXT("wind"), .07f, At); }
		}
		const int32 Alien = S47TapeLocal::AlienOf(Tk);
		if (!Tk.Odd.IsEmpty() && !bOddPlayed && Tk.OddAt >= 0 && PlayT >= Tk.OddAt)
		{
			bOddPlayed = true;
			// EVIDENCE-DOSSIER slice 2: a known one's own signature plays in its place (below), at the level of the hour it was taped
			if (Alien < 0) { FS47Sound O; O.Gain = Tk.OddGain * .55f; O.Rate = .85f; O.At = At; O.Lp = 900; O.Dur = 7.f; M->Audio->Sfx(Tk.Odd, O); }
			UE_LOG(LogS47Tape, Display, TEXT("S47: tape %d at %s: %s%s"), Tk.N, *S47TapeLocal::Counter(Tk.OddAt), *Tk.Odd, Alien >= 0 ? *FString::Printf(TEXT(", the signature of %s"), *Tk.OddKind) : TEXT(""));
		}
		if (Alien >= 0 && Tk.OddAt >= 0)
		{
			const float Level = S47AlienKinds::TierLevel(S47NightTiers::AtClock(Tk.Clock, FS47FreeformSession::NightOf(Tk.Clock))) * FMath::Clamp(Tk.OddGain / .45f, .35f, 1.f);
			S47AlienKinds::Follow(M->Audio, S47TapeLocal::SigKey, true, PlayT - Tk.OddAt + S47AlienKinds::SignalFrom, ES47AlienKind(Alien), S47AlienKinds::TakeSeed(M->Freeform->Seed(), FString::Printf(TEXT("tape%d"), Tk.N)), Level);
		}
		// Heard through to a little past it: it is in the record now, as the player has it.
		if (bOddPlayed && !Tk.bOddHeard && Tk.bSelf && HeardThrough(PlayT, Tk.OddAt))
		{
			// N-71: the player's own odd: heard, and that is all (no record, no pay, no case, not counted)
			Tk.bOddHeard = true;
			UE_LOG(LogS47Tape, Display, TEXT("S47: body: tape %d heard back: the odd sits on the player, not in the records"), Tk.N);
		}
		if (bOddPlayed && !Tk.bOddHeard && HeardThrough(PlayT, Tk.OddAt))
		{
			Tk.bOddHeard = true;
			const FString Key = FString::Printf(TEXT("tape_%d"), Tk.N);
			M->Freeform->RecordEvidence(Key, S47TapeLocal::HeardText(Tk.N, Tk.Where, Tk.Day, Tk.Clock, Tk.OddAt, OddWordsOf(Tk.Odd, Tk.OddKind)));
			// LOOP-R1-20261116 (Tom: a cassette with something on it never paid): field work, once a tape (type "logger"), under the cap
			{
				const FString Pay = M->Freeform->PayRecording(Key, TEXT("cassette"), FS47FreeformSession::TapePay);
				if (M->UI) M->UI->Toast(FString::Printf(TEXT("Tape %d: it is on the tape, in the records. %s"), S47TapeLocal::ShownTape(Tk.N), *Pay), 5);
				// FELT-0212 (s47.field.Questions): the tape is the WHEN of the source it was taped by
				if (Tk.bPlaced) S47FieldQuestions::Tie(*M->Freeform, M, M->Freeform->FieldSources.Near(FS47FreeformSession::NightOf(Tk.Clock), Tk.RoadX, Tk.RoadZ), TEXT("tape"));
			}
			// EVIDENCE-DOSSIER slice 2: heard, a known one's tape goes in the files, with the hour and the place it was taped
			if (Alien >= 0)
			{
				const FVector2D Taped(Tk.RoadX, Tk.RoadZ);
				const int32 Hour = FMath::Clamp(int32(FMath::Fmod(FMath::Max(0., Tk.Clock), 86400.) / 3600.), 0, 23);
				M->Freeform->TagEvidenceAt(Key, S47Dossier::KindOfId(Tk.OddKind), S47Dossier::EType::Tape, Tk.Day, Hour, Tk.bPlaced ? &Taped : nullptr);
			}
			M->RequestAutosave();
		}
		if (PlayT >= Tk.Seconds + .5) StopPlay();
	}
}

// ---------- SLEEP-TAPE-20261205 (N-35, s47.dread.SleepTape): the recorder ran while the player slept ----------

bool FS47Tape::SleepTapeOn() { return S47TapeLocal::CvSleepTape.GetValueOnAnyThread() != 0; }

double FS47Tape::SleepClock(double From, double To, float Draw)
{
	return From + FMath::Max(0., To - From) * (1. / 3. + FMath::Clamp(double(Draw), 0., 1.) / 3.);
}

bool FS47Tape::SleepTapeDue(int32 Night, double Hour, double Slept, int32 Had, bool bRhythm, float Draw)
{
	return Night >= SleepFromNight && Hour >= S47Dread30::LateHour && Hour < 30 && Slept >= SleepMin && Had < (bRhythm ? 2 : 1) && Draw < SleepChance;
}

bool FS47Tape::AddUnbidden(double Clock, const TArray<FSound>& Sounds, float Span, const FString& Where)
{
	// a running take is never touched (N-31 keeps partial ones), and nothing of the player's is taped over to make room
	if (bRec || Kept.Num() >= MostTakes || Sounds.IsEmpty() || !(Span >= MinHole) || Span > SideSeconds || !FMath::IsFinite(Clock)) return false;
	FTake Tk;
	Tk.N = Next; Tk.Day = FS47FreeformSession::NightOf(Clock); Tk.Clock = Clock; Tk.Where = Where.Left(120); Tk.bOutdoors = false; Tk.Seconds = Span; Tk.bUnbidden = true;
	for (const FSound& Clip : Sounds)
	{
		if (Tk.Sounds.Num() >= MostSounds) break;
		if (Clip.Name.IsEmpty() || !(Clip.At >= 0) || Clip.At > Span) continue;
		Tk.Sounds.Insert(Clip, SortedSlot(Tk.Sounds, Clip.At));
	}
	if (Tk.Sounds.IsEmpty()) return false;
	Kept.Add(Tk); ++Next;
	return true;
}

bool FS47Tape::AfterSleep(double From, double To)
{
	const bool bForce = bForceSleep;
	bForceSleep = false;
	if (!SleepTapeOn() || !M || !M->Freeform || !M->Freeform->Active() || M->Freeform->InTutorial()) return false;
	// the recorder lies on the dresser with nothing running on it
	if (bCarried || bRec || Playing() || Echoing()) return false;
	FS47FreeformSession& F = *M->Freeform;
	const int32 Seed = S47NightTally::Seed(F.Seed());
	const double Mid = SleepClock(From, To, S47NightTally::DrawWith(Seed, FS47FreeformSession::NightOf(From), S47NightTally::SaltOf(SaltSleepTape, 1)));
	const int32 Night = FS47FreeformSession::NightOf(Mid);
	const double Hour = FS47Happenings::NightHour(Mid);
	int32 Variant = Unbidden;
	if (bForce) { if (To - From < 1800) return false; }
	else
	{
		const float Roll = S47NightTally::DrawWith(Seed, Night, S47NightTally::SaltOf(SaltSleepTape, 2 + Unbidden));
		if (!SleepTapeDue(Night, Hour, To - From, Unbidden, S47Dread30::Rhythm(), Roll)) return false;
		if (S47Dread30::On())
		{
			// asked on the sleep's own night and hour; tonight's plan is left as it was (the ledger's plan is drawn once a night)
			const FName Beat(TEXT("SleepTape")), Op(TEXT("NightOperator"));
			S47Dread30::FLedger& L = S47Dread30::Live();
			S47Dread30::FIn In = S47Dread30::InFor(F, Mid); // the sleep's own night and hour (the hive's list for that night)
			In.bSleep = true; // the row is a candidate only here: no night's own plan ever holds it
			if (S47Dread30::FLedger::Barred(In, Night, Beat)) return false;
			if (L.Done.ContainsByPredicate([Night, Op](const S47Dread30::FDone& D) { return D.Night == Night && D.Beat == Op; })) return false; // not the night of the take while away
			const TArray<FName> KeepPlan = L.Plan; const int32 KeepPlanNight = L.PlanNight, KeepAsked = L.AskedNight; const uint32 KeepKey = L.PlanKey;
			int32 V = -1;
			L.PlanNight = 0; // drawn again for the sleep's night with the row in it; the plan as it was is put back below
			const bool bWant = L.Want(In, Beat, V);
			L.Plan = KeepPlan; L.PlanNight = KeepPlanNight; L.AskedNight = KeepAsked; L.PlanKey = KeepKey;
			if (!bWant) return false;
			Variant = V;
		}
	}
	TArray<FS47Taken::FTapeCue> Cues; FS47Taken::SleepTapeCues(Variant, Cues);
	const float Span = FS47Taken::SleepTapeSpan(Cues);
	TArray<FSound> Block;
	for (const FS47Taken::FTapeCue& C : Cues) { FSound Clip; Clip.At = C.When; Clip.Name = C.Name; Clip.Gain = C.Gain; Clip.Rate = C.Rate; Clip.Lp = C.Lp; Block.Add(Clip); }
	const FString Where = bHall ? TEXT("the hall") : TEXT("the control room");
	if (!AddUnbidden(Mid, Block, Span, Where))
	{
		UE_LOG(LogS47Tape, Display, TEXT("S47: dread: the recorder could not take anything while the player slept (cassette full: %d takes)"), Kept.Num());
		return false;
	}
	++Unbidden;
	if (!bForce) S47Dread30::Record(Night, FName(TEXT("SleepTape")), Variant);
	UE_LOG(LogTemp, Display, TEXT("S47: dread: the recorder took %.0f s in %s at %s while the player slept (tape %d, night %d, variant %d%s)"),
		Span, *Where, *S47TapeLocal::ClockText(Mid), Kept.Last().N, Night, Variant, bForce ? TEXT(", forced") : TEXT(""));
	M->RequestAutosave();
	return true;
}

void FS47Tape::DevGive()
{
	bCarried = true; Show();
}

// ---------- the self-test ----------

bool FS47Tape::SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("tape: ") + What); };
	Check(GainAt(1) == 1.f && GainAt(4) == 1.f && GainAt(20) < GainAt(10) && GainAt(10) > 0 && GainAt(70) == 0 && GainAt(500) == 0, TEXT("close is as loud, farther fainter, past 70 m nothing"));
	Check(Unheard(.3, 0) && !Unheard(.3, .4) && !Unheard(.05, 0), TEXT("the tape has what was near enough for a microphone and not for the player"));
	bool bWords = true;
	for (const TCHAR* Src : { TEXT("body:3"), TEXT("night:landing"), TEXT("director:service_presence"), TEXT("visit"), TEXT("highway"), TEXT("something") })
	{
		const FString Clip = OddSound(Src), Said = OddWords(Clip);
		bWords &= !Clip.IsEmpty() && Said.Len() > 10;
		for (const TCHAR* Word : { TEXT("alien"), TEXT("UFO"), TEXT("visitor"), TEXT("Roswell") }) bWords &= !Said.Contains(Word);
	}
	Check(bWords, TEXT("what is on the tape is a sound and plain words for it, never what it was"));
	{
		// EVIDENCE-DOSSIER slice 2: each known one has its own words, in Freeform's limits; an unknown kind keeps the plain ones
		const FString S = OddWordsOf(TEXT("voices"), TEXT("roswell")), P = OddWordsOf(TEXT("voices"), TEXT("pale")), T = OddWordsOf(TEXT("voices"), TEXT("tall"));
		Check(S != P && P != T && S != T && OddWordsOf(TEXT("voices"), FString()) == OddWords(TEXT("voices")) && OddWordsOf(TEXT("voices"), TEXT("nordic")) == OddWords(TEXT("voices"))
			&& S47Dossier::LintWords({ S, P, T }).IsEmpty() && !S.Contains(TEXT("as if")) && S47TapeLocal::HeardText(1, TEXT("x"), 2, 0, 0, T).Contains(TEXT("you can hear slow deep pulses")) && HeardThrough(35.5, 31.5f) && !HeardThrough(33, 31.5f) && !HeardThrough(99, -1),
			TEXT("EVIDENCE-DOSSIER slice 2: the small ones, the low one and the tall one each sound their own on the tape, in plain words, heard through only past it"));
	}
	{
		// REVIEW (dossier slice 2, 14 Nov): every minute of the day and every counter from 0:00 to 20:00, through the heard line with
		// each kind's words: never digits that read 47, never 08:15 or 8:15; a :47 shows a minute (or a second) on, and only that
		bool bClean = true, bNear = true;
		// (18:15 is a quarter past six in the evening, or eighteen minutes on the counter: not the hour the rule keeps out)
		const auto Clean = [](const FString& Line) { return !Line.Contains(TEXT("47")) && !Line.Replace(TEXT("18:15"), TEXT("")).Contains(TEXT("8:15")) && !Line.Contains(TEXT("8.15")); };
		const FString Place = TEXT("the windmill on the Baca lease");
		for (const TCHAR* Kind : { TEXT("roswell"), TEXT("pale"), TEXT("tall"), TEXT("") })
		{
			const FString Words = OddWordsOf(TEXT("voices"), Kind);
			for (int32 Min = 0; Min < 24 * 60; ++Min)
			{
				const FString Shown = S47TapeLocal::ClockText(Min * 60. + 30);
				bClean &= Clean(S47TapeLocal::HeardText(2, Place, 4, Min * 60. + 30, 31.5, Words)) && Clean(Shown.Replace(TEXT(":"), TEXT(""))) && Shown.Len() == 5;
				bNear &= (FCString::Atoi(*Shown.Left(2)) * 60 + FCString::Atoi(*Shown.Right(2)) - Min + 1440) % 1440 <= 1;
			}
			for (int32 Sec = 0; Sec <= 1200; ++Sec)
			{
				const FString Shown = S47TapeLocal::Counter(Sec);
				bClean &= Clean(S47TapeLocal::HeardText(2, Place, 4, 23 * 3600. + 46 * 60, Sec, Words)) && Clean(Shown.Replace(TEXT(":"), TEXT("")));
				int32 Colon = INDEX_NONE;
				const bool bColon = Shown.FindChar(TEXT(':'), Colon) && Colon > 0;
				const int32 Back = bColon ? FCString::Atoi(*Shown.Left(Colon)) * 60 + FCString::Atoi(*Shown.Mid(Colon + 1)) - Sec : -1;
				bNear &= Back >= 0 && Back <= 1;
			}
		}
		Check(bClean && bNear && S47Script::PlayerClock(3 * 3600. + 47 * 60) == TEXT("03:48") && S47Script::PlayerClock(23 * 3600. + 47 * 60 + 59) == TEXT("23:48") && S47Script::PlayerClock(8 * 3600. + 15 * 60) == TEXT("08:16")
			&& S47Script::PlayerClock(20 * 3600. + 15 * 60) == TEXT("20:16") && S47Script::PlayerClock(-60) == TEXT("23:59") && S47Script::PlayerClock(2 * 3600. + 14 * 60) == TEXT("02:14")
			&& S47Script::PlayerCounter(47) == TEXT("0:48") && S47Script::PlayerCounter(107) == TEXT("1:48") && S47Script::PlayerCounter(495) == TEXT("8:16") && S47Script::PlayerCounter(31.5) == TEXT("0:32") && S47Script::PlayerCounter(-3) == TEXT("0:00"),
			TEXT("REVIEW: a clock or a counter in the tape's words never reads 47, 08:15 or 8:15: a minute or a second on, and only that"));
	}
	{
		FS47Tape A(nullptr);
		A.bCarried = true; A.Next = 3;
		FTake Tk; Tk.N = 2; Tk.Day = 4; Tk.Clock = 23 * 3600.; Tk.Where = TEXT("the windmill on the Baca lease"); Tk.Seconds = 64; Tk.Odd = TEXT("drone_52"); Tk.OddAt = 31.5f; Tk.OddGain = .4f; Tk.bOddHeard = true; Tk.OddKind = TEXT("tall");
		FSound Clip; Clip.At = 12.25f; Clip.Name = TEXT("dog0"); Clip.Gain = .3f; Tk.Sounds.Add(Clip);
		A.Kept.Add(Tk);
		FS47Tape B(nullptr);
		B.Begin(S47J::Read(S47J::Write(A.Save())));
		Check(B.bCarried && B.Next == 3 && B.Kept.Num() == 1 && B.Kept[0].Odd == TEXT("drone_52") && FMath::IsNearlyEqual(B.Kept[0].OddAt, 31.5f) && B.Kept[0].Sounds.Num() == 1 && B.Kept[0].Sounds[0].Name == TEXT("dog0") && B.OddHeardCount() == 1
			&& B.Kept[0].OddKind == TEXT("tall") && S47TapeLocal::AlienOf(B.Kept[0]) == int32(ES47AlienKind::Tall), TEXT("the recorder, its tapes and what was heard on them survive a Continue (EVIDENCE-DOSSIER slice 2: and which one it was)"));
		// EVIDENCE-DOSSIER slice 2: an older tape has no kind and plays the plain sound; a kind with nothing odd on the tape is not kept
		{
			const S47J::FObj Was = S47J::Read(S47J::Write(A.Save()));
			const TArray<TSharedPtr<FJsonValue>> Takes = S47J::Arr(Was, TEXT("takes"));
			const S47J::FObj* First = nullptr;
			if (Takes.Num() == 1 && Takes[0]->TryGetObject(First) && First) { (*First)->RemoveField(TEXT("oddKind")); }
			FS47Tape Old(nullptr); Old.Begin(Was);
			FTake Plain; Plain.N = 5; Plain.Day = 2; Plain.Seconds = 30; Plain.OddKind = TEXT("pale");
			FS47Tape Odd(nullptr); Odd.Kept.Add(Plain); Odd.bCarried = true;
			FS47Tape Back(nullptr); Back.Begin(S47J::Read(S47J::Write(Odd.Save())));
			Check(Old.Kept.Num() == 1 && Old.Kept[0].OddKind.IsEmpty() && S47TapeLocal::AlienOf(Old.Kept[0]) == -1 && Back.Kept.Num() == 1 && Back.Kept[0].OddKind.IsEmpty(),
				TEXT("EVIDENCE-DOSSIER slice 2: a tape from before has no kind and plays as it did; no kind is kept without something odd on it"));
		}
		{ // N-71 (s47.body.SelfSource): the player's own odd: once for the two nights after a taking, kept over a Continue, never counted
			const bool bOn = S47SelfSource::On();
			Check(!bOn || (SelfOddDue(12, 13, 0) && SelfOddDue(12, 14, 0) && !SelfOddDue(12, 13, 12) && !SelfOddDue(12, 12, 0) && !SelfOddDue(12, 15, 0) && !SelfOddDue(0, 1, 0)),
				TEXT("N-71: the player's own odd is due the two nights after a taking, once for that taking"));
			FS47Tape Own(nullptr); Own.bCarried = true; Own.Next = 7; Own.SelfOddFor = 12;
			FTake Mine; Mine.N = 6; Mine.Day = 13; Mine.Seconds = 40; Mine.Odd = OddSound(S47SelfSource::Id); Mine.OddAt = 6.f; Mine.OddGain = .15f; Mine.bSelf = true; Mine.bOddHeard = true;
			Own.Kept.Add(Mine);
			FS47Tape Back(nullptr); Back.Begin(S47J::Read(S47J::Write(Own.Save())));
			FS47Tape Plain(nullptr); Plain.bCarried = true; Plain.Kept.Add(Tk);
			const FString PlainSaved = S47J::Write(Plain.Save());
			Check(Back.SelfOddFor == 12 && Back.Kept.Num() == 1 && Back.Kept[0].bSelf && Back.Kept[0].OddKind.IsEmpty() && S47TapeLocal::AlienOf(Back.Kept[0]) == -1 && Back.OddHeardCount() == 0
				&& !PlainSaved.Contains(TEXT("oddSelf")) && !PlainSaved.Contains(TEXT("selfOddFor")),
				TEXT("N-71: the player's own odd and its once survive a Continue, never count for the assessment, and an ordinary save has neither"));
		}
		{ // N-61 (s47.save.TapeLive): a take running when the game is saved comes back as a tape as long as it was
			FS47Tape Run(nullptr); Run.bCarried = true; Run.Next = 4; Run.bRec = true; Run.RecT = 37.5; Run.Rec.N = 4; Run.Rec.Where = TEXT("the windmill");
			{ FSound C; C.At = 20.f; C.Name = TEXT("dog0"); C.Gain = .3f; Run.Rec.Sounds.Add(C); }
			FS47Tape Back(nullptr); Back.Begin(S47J::Read(S47J::Write(Run.Save())));
			FS47Tape Short(nullptr); Short.bCarried = true; Short.Next = 5; Short.bRec = true; Short.RecT = 1; Short.Rec.N = 5;
			FS47Tape Back2(nullptr); Back2.Begin(S47J::Read(S47J::Write(Short.Save())));
			Check(Run.bRec && Back.Kept.Num() == 1 && Back.Kept[0].N == 4 && FMath::IsNearlyEqual(Back.Kept[0].Seconds, 37.5f) && Back.Kept[0].Sounds.Num() == 1 && Back.Next == 5 && !Back.Recording()
				&& Back2.Kept.Num() == 0 && Back2.Next == 5,
				TEXT("N-61: a recording running at the save is a tape as long as it was after Continue; under 2 s is not kept"));
		}
		FS47Tape Cn(nullptr);
		Cn.Begin(nullptr);
		Check(Cn.Save()->Values.Num() == 0 && !Cn.Carried(), TEXT("an older save has the recorder on the desk and writes nothing"));
	}
	{ // FELT-0212 (s47.field.TapeFeel): the stop differs when something is on the tape; both lines pass the lint and never print 47
		const FString Caught = StopLine(3, TEXT("1:20"), TEXT("dresser"), true), Empty = StopLine(3, TEXT("1:20"), TEXT("dresser"), false);
		Check(Caught != Empty && Caught.Contains(TEXT("Something on the tape. Play it at SARO.")) && !Empty.Contains(TEXT("Something")) && Empty.Contains(TEXT("dresser"))
			&& S47Dossier::LintWords({ Caught, Empty }).IsEmpty(), TEXT("FELT-0212: the stop says whether something is on the tape (its own line and sound) or only what was heard"));
		// HORROR-MEMORY-20261202 (s47.signal.ArrivalQuiet): quiet, the caught stop says only that the meter jumped; the empty one as it was
		const FString Quiet = StopLine(3, TEXT("1:20"), TEXT("dresser"), true, true);
		Check(Quiet == TEXT("Tape 3 stopped at 1:20. The meter jumped. Nothing I heard.") && StopLine(3, TEXT("1:20"), TEXT("dresser"), false, true) == Empty
			&& StopLine(3, TEXT("1:20"), TEXT("dresser"), true, false) == Caught && S47Dossier::LintWords({ Quiet }).IsEmpty(),
			TEXT("HORROR quiet stop: \"The meter jumped. Nothing I heard.\"; with the switch off the old lines"));
	}
	{ // HORROR-MEMORY-20261202 (s47.hive.EchoQuiet "taped"): where the echo's needle kicks, and the echo with no cassette
		FTake Odd; Odd.Seconds = 80; Odd.Odd = TEXT("drone_52"); Odd.OddAt = 31.5f;
		FTake Loud; Loud.Seconds = 60; { FSound A; A.At = 10; A.Gain = .2f; FSound B; B.At = 44; B.Gain = .9f; Loud.Sounds = { A, B }; }
		FTake Bare; Bare.Seconds = 50;
		FS47Tape None(nullptr); None.Begin(nullptr);
		Check(FMath::IsNearlyEqual(EchoKickAt(Odd), 31.5f) && FMath::IsNearlyEqual(EchoKickAt(Loud), 44.f) && FMath::IsNearlyEqual(EchoKickAt(Bare), 25.f) && !None.PlayEcho() && !None.Echoing() && None.EchoLevel() < 0,
			TEXT("HORROR taped echo: the monitor's needle kicks where the tape took what was not heard (else its loudest sound, else its middle); no cassette, no echo"));
	}
	{ // DREAD-HOLE-20261202 (s47.dread.GapTape): the hole goes in at its places, squeezed to the side, held open, or blank
		TArray<FSound> Block; for (int32 K = 0; K < 6; ++K) { FSound C; C.At = 26.f - K * 5.f; C.Name = TEXT("gust"); Block.Add(C); }
		FS47Tape Late(nullptr); Late.Begin(nullptr); Late.bRec = true; Late.RecT = 100; Late.Rec.N = 7;
		{ FSound Before; Before.At = 99; Before.Name = TEXT("dog0"); Late.Rec.Sounds.Add(Before); }
		const bool bLate = Late.WriteHole(Block, 26, false);
		bool bSorted = true; for (int32 I = 1; I < Late.Rec.Sounds.Num(); ++I) bSorted &= Late.Rec.Sounds[I - 1].At <= Late.Rec.Sounds[I].At;
		FS47Tape Full(nullptr); Full.Begin(nullptr); Full.bRec = true; Full.RecT = SideSeconds - 3; Full.Rec.N = 8;
		Check(bLate && bSorted && Late.Rec.Sounds.Num() == 7 && Late.Rec.Sounds.Last().At <= SideSeconds && FMath::IsNearlyEqual(Late.HoleEnd, SideSeconds) && !Full.WriteHole(Block, 26, false)
			&& SortedSlot(Late.Rec.Sounds, 1000.f) == Late.Rec.Sounds.Num() && SortedSlot(Late.Rec.Sounds, 0.f) == 0,
			TEXT("DREAD-HOLE: a hole written ahead goes in at its places in order, squeezed to what is left of the side; with under 8 s left none"));
		FS47Tape Blank(nullptr); Blank.Begin(nullptr); Blank.bRec = true; Blank.RecT = 30; Blank.Rec.N = 9;
		{ FSound In; In.At = 40; In.Name = TEXT("dog0"); FSound Out; Out.At = 70; Out.Name = TEXT("dog1"); Blank.Rec.Sounds = { In, Out }; }
		const bool bBlank = Blank.WriteHole(Block, 26, true);
		Blank.Finish();
		FS47Tape Back(nullptr); Back.Begin(Blank.Save());
		Check(bBlank && Blank.Kept.Num() == 1 && FMath::IsNearlyEqual(Blank.Kept[0].Seconds, 56.f) && Blank.Kept[0].Sounds.Num() == 1 && Blank.Kept[0].Sounds[0].At == 70 && Blank.Kept[0].InBlank(45) && !Blank.Kept[0].InBlank(60)
			&& Back.Kept.Num() == 1 && FMath::IsNearlyEqual(Back.Kept[0].BlankFrom, 30.f) && FMath::IsNearlyEqual(Back.Kept[0].BlankTo, 56.f),
			TEXT("DREAD-HOLE: a blank hole keeps nothing over its span, holds the take open to its end when stopped at once, and survives a Continue"));
		{ // N-31 (s47.save.TapeTake): a take still running is saved as a finished one, once, no longer than what was recorded
			FS47Tape Run(nullptr); Run.Begin(nullptr); Run.bRec = true; Run.RecT = 40; Run.Rec.N = 3; Run.Next = 3;
			FS47Tape Short(nullptr); Short.Begin(nullptr); Short.bRec = true; Short.RecT = 1; Short.Rec.N = 3; Short.Next = 3;
			FS47Tape Back2(nullptr); Back2.Begin(Run.Save());
			const bool bKeep = Back2.Kept.Num() == 1 && Back2.Kept[0].N == 3 && FMath::IsNearlyEqual(Back2.Kept[0].Seconds, 40.f) && Back2.Next == 4 && Run.bRec && Run.Kept.IsEmpty() && Short.Save()->Values.Num() == 0;
			IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.save.TapeTake"));
			const int32 Was = Cv ? Cv->GetInt() : 1;
			if (Cv) Cv->Set(0, ECVF_SetByCode);
			const bool bOff = Run.Save()->Values.Num() == 0;
			if (Cv) Cv->Set(Was, ECVF_SetByCode);
			Check(bKeep && bOff, TEXT("N-31: a recording running at the save is kept as a take of what it holds (40 s, numbered, Next after it); under 2 s nothing; cvar 0 as before"));
		}
		FTake Old; Check(!Old.InBlank(0) && !Old.InBlank(50), TEXT("DREAD-HOLE: an older take has no blank span"));
	}
	{ // SLEEP-TAPE-20261205 (N-35, s47.dread.SleepTape)
		TArray<FSound> Block; for (int32 K = 0; K < 3; ++K) { FSound C; C.At = 9.f - K * 4.f; C.Name = TEXT("shedbreath0"); Block.Add(C); }
		FS47Tape Full(nullptr); Full.Begin(nullptr);
		for (int32 K = 0; K < MostTakes; ++K) { FTake Tk; Tk.N = K + 1; Tk.Seconds = 30; Full.Kept.Add(Tk); }
		FS47Tape Busy(nullptr); Busy.Begin(nullptr); Busy.bRec = true; Busy.Rec.N = 1;
		FS47Tape Ok(nullptr); Ok.Begin(nullptr); Ok.Next = 4;
		const double Clock = 15 * 86400. + 3 * 3600. + 12 * 60.; // 03:12 on day 16, still night 15 (a night runs to 08:00)
		const bool bFull = Full.AddUnbidden(Clock, Block, 23.5f, TEXT("the hall")), bBusy = Busy.AddUnbidden(Clock, Block, 23.5f, TEXT("the hall"));
		const bool bAdded = Ok.AddUnbidden(Clock, Block, 23.5f, TEXT("the hall")), bShort = Ok.AddUnbidden(Clock, Block, 5.f, TEXT("the hall"));
		Ok.Unbidden = 1;
		FS47Tape Back(nullptr); Back.Begin(S47J::Read(S47J::Write(Ok.Save())));
		Check(!bFull && Full.Kept.Num() == MostTakes && !bBusy && Busy.Kept.IsEmpty() && Busy.Rec.Sounds.IsEmpty() && !bShort,
			TEXT("SLEEP-TAPE: a take nobody made is refused on a full cassette, while a take is recording (the running one untouched) and when shorter than a hole"));
		Check(bAdded && Ok.Kept.Num() == 1 && Ok.Next == 5 && Ok.Kept[0].N == 4 && Ok.Kept[0].Day == 15 && Ok.Kept[0].bUnbidden && Ok.Kept[0].Odd.IsEmpty() && !Ok.Kept[0].bOutdoors
			&& Ok.Kept[0].Sounds.Num() == 3 && Ok.Kept[0].Sounds[0].At == 1.f && Ok.Kept[0].Sounds[2].At == 9.f
			&& Back.Kept.Num() == 1 && Back.Kept[0].bUnbidden && Back.Kept[0].Where == TEXT("the hall") && FMath::IsNearlyEqual(Back.Kept[0].Clock, Clock) && Back.Kept[0].Sounds.Num() == 3 && Back.UnbiddenCount() == 1 && Back.Next == 5,
			TEXT("SLEEP-TAPE: the take nobody made goes on after the last, in order, nothing odd on it (never paid), and survives a Continue with the game's count"));
		bool bWindow = true;
		const double From = 14 * 86400. + 23 * 3600., To = From + 8 * 3600.;
		for (int32 K = 0; K <= 100; ++K) { const double At = SleepClock(From, To, K / 100.f); bWindow &= At >= From + (To - From) / 3. - 1e-6 && At <= From + 2. * (To - From) / 3. + 1e-6; }
		Check(bWindow && SleepTapeDue(15, 26, 6 * 3600., 0, false, .1f) && !SleepTapeDue(14, 26, 6 * 3600., 0, false, .1f) && !SleepTapeDue(15, 21.5, 6 * 3600., 0, false, .1f) && !SleepTapeDue(15, 30.5, 6 * 3600., 0, false, .1f)
			&& !SleepTapeDue(15, 26, 3600., 0, false, .1f) && !SleepTapeDue(15, 26, 6 * 3600., 1, false, .1f) && SleepTapeDue(20, 26, 6 * 3600., 1, true, .1f) && !SleepTapeDue(20, 26, 6 * 3600., 2, true, .1f) && !SleepTapeDue(15, 26, 6 * 3600., 0, false, .9f),
			TEXT("SLEEP-TAPE: dated in the middle third of the sleep; only from night 15, between 22:00 and 06:00, after two hours' sleep, once a game (twice with the rhythm), on the draw"));
	}
	return bAll;
}
