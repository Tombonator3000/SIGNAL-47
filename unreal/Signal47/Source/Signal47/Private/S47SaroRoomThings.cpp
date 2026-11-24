#include "S47SaroRoomThings.h"

#include "Dom/JsonObject.h"
#include "HAL/IConsoleManager.h"
#include "S47Audio.h"
#include "S47Docs.h"
#include "S47Fatigue.h"
#include "S47Freeform.h"
#include "S47HUD.h"
#include "S47Json.h"
#include "S47Main.h"
#include "S47SaroNoRadio.h"
#include "S47Story.h"
#include "S47Web.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroRoom, Log, All);

// STORY-OUT-20261123: the wall clock in SARO's control room said the old Story night's line in Freeform too ("Six hours and change to
// go": 23:41 to the 06:00 series). In Freeform it says the time; 1 adds the old line again, as before. (Moved here from S47Story.cpp
// with the clock, slice 2; the name and its meaning are unchanged.)
static TAutoConsoleVariable<int32> CVarWallClockStoryLine(TEXT("s47.saro.WallClockStoryLine"), 0,
	TEXT("SARO wall clock in Freeform: 0 says only the time, 1 adds the old Story night's line (\"Six hours and change to go.\"), as before."), ECVF_Default);

namespace
{
	// The ids AS47Story::Label/Use answered that FS47FreeformSession did not (the doors are AS47Web's, asked by IsDoor).
	const TCHAR* const RoomIds[] = { TEXT("clock"), TEXT("map"), TEXT("rfiCard"), TEXT("halley"), TEXT("jacket"), TEXT("radio"), TEXT("coffeePot"), TEXT("mug") };
}

bool FS47SaroRoomThings::Owns(const FString& Id)
{
	for (const TCHAR* R : RoomIds) if (Id == R) return true;
	return false;
}

FString FS47SaroRoomThings::PlainLabel(const FString& Id, const FFacts& F)
{
	// AS47Story::Label's words for these ids (the cinematic hides the papers and the jacket, not the clock, the map or the radio)
	if (Id == TEXT("clock")) return TEXT("Wall clock");
	if (Id == TEXT("map")) return TEXT("Map of New Mexico");
	if (Id == TEXT("rfiCard")) return F.bCinematic ? FString() : FString(TEXT("Dale's card"));
	if (Id == TEXT("halley")) return F.bCinematic ? FString() : FString(TEXT("Halley's comet poster"));
	if (Id == TEXT("jacket")) return (F.bCinematic || F.bJacketTaken) ? FString() : FString(TEXT("Your jacket"));
	// NO-RADIO-20261125: the set is gone from the cabinets; the id stays the room's, so nothing falls through to the Story host
	if (Id == TEXT("radio")) return F.bNoRadio ? FString() : F.bRadioOn ? FString(TEXT("Turn the radio off")) : FString(TEXT("Turn the radio on"));
	return FString();
}

FString FS47SaroRoomThings::ClockLine(double Clock, bool bStoryLine)
{
	// Freeform's host night is always at its Shift phase (AS47Story::BeginFreeform), so the old line was always the first one.
	return S47Text::ClockText(Clock, false) + (bStoryLine ? TEXT(". Six hours and change to go.") : TEXT("."));
}

bool FS47SaroRoomThings::LabelIn(const US47Main* M, const FString& Id, FString& Out)
{
	if (!M || !M->IsFreeform() || !M->Freeform || !M->Freeform->SaroRoom) return false;
	return M->Freeform->SaroRoom->Label(Id, Out);
}

bool FS47SaroRoomThings::UseIn(US47Main* M, const FString& Id)
{
	if (!M || !M->IsFreeform() || !M->Freeform || !M->Freeform->SaroRoom) return false;
	return M->Freeform->SaroRoom->Use(Id);
}

bool FS47SaroRoomThings::Label(const FString& Id, FString& Out) const
{
	if (!M) return false;
	const bool bDoor = M->Web && M->Web->IsDoor(Id);
	if (!bDoor && !Owns(Id)) return false;
	Out.Reset();
	if (bDoor) { Out = M->Web->DoorLabel(Id); return true; }
	// the mug and the pot: FS47Fatigue's (FS47FreeformSession::Label asked it first; empty here: not at SARO, or the mug not there)
	if (Id == TEXT("coffeePot") || Id == TEXT("mug")) { if (M->Freeform && M->Freeform->Fatigue) Out = M->Freeform->Fatigue->Label(Id); return true; }
	FFacts F;
	F.bCinematic = M->Story && M->Story->IsCinematic();
	F.bJacketTaken = bJacketTaken;
	F.bRadioOn = bRadioOn;
	F.bNoRadio = S47SaroNoRadio::On();
	Out = PlainLabel(Id, F);
	return true;
}

bool FS47SaroRoomThings::Use(const FString& Id)
{
	if (!M) return false;
	const bool bDoor = M->Web && M->Web->IsDoor(Id);
	if (!bDoor && !Owns(Id)) return false;
	// as AS47Story::Use: nothing but a door answers while a cinematic holds the room
	if (!bDoor && M->Story && M->Story->IsCinematic()) return true;
	UE_LOG(LogS47SaroRoom, Display, TEXT("S47: used %s (SARO room, Freeform)"), *Id);
	if (bDoor) { if (!M->Web->ToggleDoor(Id)) Toast(TEXT("Step clear of the doorway before closing it.")); return true; }
	if (Id == TEXT("coffeePot") || Id == TEXT("mug")) { if (M->Freeform && M->Freeform->Fatigue) M->Freeform->Fatigue->Use(Id); return true; }
	if (Id == TEXT("clock"))
	{
		const double C = M->Story ? M->Story->Clock() : (M->Freeform ? FMath::Fmod(M->Freeform->Clock(), 86400.) : 0.);
		Toast(ClockLine(C, CVarWallClockStoryLine.GetValueOnGameThread() != 0));
		return true;
	}
	if (Id == TEXT("map")) { Toast(TEXT("SARO is the red X on the plains. Somebody drew a ring around Roswell and a question mark.")); return true; }
	if (Id == TEXT("jacket")) { Toast(TEXT("SARO issue, with a reflective band all the way round. Too warm for in here."), 3.2f); return true; }
	if (Id == TEXT("radio")) { if (!S47SaroNoRadio::On()) ToggleRadio(); return true; } // NO-RADIO-20261125: nothing there to switch
	if (Id == TEXT("rfiCard") || Id == TEXT("halley"))
	{
		// read, then filed with the night's papers (AS47Story::FilePaper: the paper's id kept, the document added)
		const FS47Doc D = Id == TEXT("halley") ? S47Docs::HalleyPoster() : S47Docs::InterferenceCard(M->Story && M->Story->Rx.Stage >= 3);
		const TWeakObjectPtr<AS47Story> St = M->Story;
		if (M->Hud) M->Hud->ShowDocument(D, [St, D] { if (St.IsValid()) { St->NightMutable().Papers.AddUnique(D.Id); St->AddDoc(D); } });
		return true;
	}
	return true;
}

void FS47SaroRoomThings::ToggleRadio()
{
	// AS47Story::ToggleRadio
	if (S47SaroNoRadio::On()) { bRadioOn = false; return; }
	if (M->Story && M->Story->bDark) { Toast(TEXT("Nothing. The power is out.")); return; }
	bRadioOn = !bRadioOn;
	if (M->Audio)
	{
		M->Audio->Play(TEXT("click"), 0.35f, FVector::ZeroVector, 1.3f);
		M->Audio->AmRadio(bRadioOn, M->Web ? M->Web->PropLocation(TEXT("radio")) : FVector::ZeroVector);
	}
	if (bRadioOn && !bRadioHeard) { bRadioHeard = true; Toast(TEXT("A station a long way off, coming and going in the static."), 3.f); }
}

void FS47SaroRoomThings::Toast(const FString& S, float Secs) const
{
	// AS47Story::Toast: through the HUD
	if (M && M->Hud) M->Hud->Toast(S, Secs);
}

void FS47SaroRoomThings::Begin(const TSharedPtr<FJsonObject>& Routine)
{
	// AS47Story::BeginFreeform: ResetAll put the radio off (its sound with the shared world), RestoreRoutine read radioOn, radioHeard
	// and jacket and turned the radio on. radioHeard stays as it was in a new game, as the host's did.
	bRadioOn = false; bJacketTaken = false;
	if (Routine.IsValid())
	{
		bRadioOn = S47J::Bool(Routine, TEXT("radioOn"));
		bRadioHeard = S47J::Bool(Routine, TEXT("radioHeard"));
		bJacketTaken = S47J::Bool(Routine, TEXT("jacket"));
	}
	// NO-RADIO-20261125: an old save's set left on comes back off (radioHeard is kept as it was)
	if (S47SaroNoRadio::On()) bRadioOn = false;
	if (M && M->Web) M->Web->SetJacketVisible(!bJacketTaken);
	bDarkSeen = M && M->Story && M->Story->bDark;
	if (RadioWouldPlay(S47SaroNoRadio::On(), bDarkSeen, bRadioOn) && M && M->Audio) M->Audio->AmRadio(true, M->Web ? M->Web->PropLocation(TEXT("radio")) : FVector::ZeroVector);
}

void FS47SaroRoomThings::SaveTo(const TSharedPtr<FJsonObject>& Routine) const
{
	if (!Routine.IsValid()) return;
	S47J::Set(Routine, TEXT("radioOn"), bRadioOn);
	S47J::Set(Routine, TEXT("radioHeard"), bRadioHeard);
	S47J::Set(Routine, TEXT("jacket"), bJacketTaken);
}

void FS47SaroRoomThings::Step()
{
	// AS47Story::PowerOut set bDark and, with its radio on, put the speaker out or back; it still sets bDark (the feeder, the generator,
	// SARO dark), and the radio here follows it
	const bool bDark = M && M->Story && M->Story->bDark;
	// NO-RADIO-20261125: the switch thrown to 1 with the set on puts its hiss out, at once
	if (bRadioOn && S47SaroNoRadio::On()) { bRadioOn = false; if (M && M->Audio) M->Audio->AmRadio(false, FVector::ZeroVector); }
	if (bDark == bDarkSeen) return;
	bDarkSeen = bDark;
	if (bRadioOn && M->Audio) M->Audio->AmRadio(!bDark, M->Web ? M->Web->PropLocation(TEXT("radio")) : FVector::ZeroVector);
}

bool FS47SaroRoomThings::SelfTest(TArray<FString>& Lines)
{
	bool Ok = true;
	auto Check = [&](bool B, const TCHAR* What) { Ok &= B; Lines.Add(FString::Printf(TEXT("%s saro room: %s"), B ? TEXT("PASS") : TEXT("FAIL"), What)); };
	FFacts F;
	Check(PlainLabel(TEXT("clock"), F) == TEXT("Wall clock") && PlainLabel(TEXT("map"), F) == TEXT("Map of New Mexico") && PlainLabel(TEXT("rfiCard"), F) == TEXT("Dale's card")
		&& PlainLabel(TEXT("halley"), F) == TEXT("Halley's comet poster") && PlainLabel(TEXT("jacket"), F) == TEXT("Your jacket") && PlainLabel(TEXT("radio"), F) == TEXT("Turn the radio on"),
		TEXT("the clock, the map, Dale's card, the poster, the jacket and the radio say what the Story host said"));
	F.bRadioOn = true;
	Check(PlainLabel(TEXT("radio"), F) == TEXT("Turn the radio off"), TEXT("the radio, once on, offers to turn it off"));
	F.bCinematic = true;
	Check(PlainLabel(TEXT("rfiCard"), F).IsEmpty() && PlainLabel(TEXT("halley"), F).IsEmpty() && PlainLabel(TEXT("jacket"), F).IsEmpty()
		&& !PlainLabel(TEXT("clock"), F).IsEmpty() && !PlainLabel(TEXT("map"), F).IsEmpty() && !PlainLabel(TEXT("radio"), F).IsEmpty(),
		TEXT("a cinematic hides the card, the poster and the jacket, not the clock, the map or the radio"));
	F = FFacts(); F.bJacketTaken = true;
	Check(PlainLabel(TEXT("jacket"), F).IsEmpty(), TEXT("a jacket taken (an old save's jacket) has no prompt"));
	Check(ClockLine(14 * 3600, false) == TEXT("14:00.") && ClockLine(14 * 3600, true) == TEXT("14:00. Six hours and change to go."),
		TEXT("the wall clock says the time, and the old line only with s47.saro.WallClockStoryLine 1"));
	Check(Owns(TEXT("radio")) && Owns(TEXT("coffeePot")) && Owns(TEXT("mug")) && Owns(TEXT("jacket")) && !Owns(TEXT("crtCenter")) && !Owns(TEXT("phone")) && !Owns(TEXT("telex")) && !Owns(TEXT("rack")),
		TEXT("the room answers its own things and leaves the instruments to FS47FreeformSession"));
	{
		// the routine's fields: an old save's radioOn, radioHeard and jacket come back, and go out under the same names
		FS47SaroRoomThings R(nullptr);
		const TSharedPtr<FJsonObject> Old = MakeShared<FJsonObject>();
		S47J::Set(Old, TEXT("radioOn"), true); S47J::Set(Old, TEXT("radioHeard"), true); S47J::Set(Old, TEXT("jacket"), true);
		R.Begin(Old);
		const TSharedPtr<FJsonObject> Out = MakeShared<FJsonObject>();
		R.SaveTo(Out);
		// NO-RADIO-20261125 (s47.saro.NoRadio 1): the set left on in that save comes back off, and is saved off
		const bool bSetBack = !S47SaroNoRadio::On();
		const bool bBack = R.RadioOn() == bSetBack && S47J::Bool(Out, TEXT("radioOn")) == bSetBack && S47J::Bool(Out, TEXT("radioHeard")) && S47J::Bool(Out, TEXT("jacket"));
		R.Begin(nullptr);
		const TSharedPtr<FJsonObject> Fresh = MakeShared<FJsonObject>();
		R.SaveTo(Fresh);
		Check(bBack && !R.RadioOn() && !S47J::Bool(Fresh, TEXT("radioOn"), true) && S47J::Bool(Fresh, TEXT("radioHeard")) && !S47J::Bool(Fresh, TEXT("jacket"), true),
			TEXT("an old save's radioOn (off with s47.saro.NoRadio 1), radioHeard and jacket load and save under the same names; a new game has the radio off and still knows it was heard"));
	}
	return Ok;
}
