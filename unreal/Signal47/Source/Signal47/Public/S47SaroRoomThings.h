#pragma once
#include "CoreMinimal.h"

class US47Main;
class FJsonObject;

// STORY-OUT-20261123 (slice 2): the SARO room's things that Freeform got from the old Story host until now. FS47FreeformSession::Use
// and Label had nothing for them, so they fell through the use ray's fallback (US47Inter::FallbackUse/FallbackLabel) to
// AS47Story::Use/Label. In Freeform they are answered here now, with the same words, sounds and papers:
//  - the doors (AS47Web's: their label, the swing, and "Step clear of the doorway before closing it.");
//  - the cabinet radio: on and off, the first "A station a long way off" line, quiet while SARO is dark (AS47Story::bDark, which
//    AS47Story::PowerOut still sets); saved as before in the case's "routine" as radioOn and radioHeard;
//  - the wall clock (the time; s47.saro.WallClockStoryLine 1 adds the old Story night's line, as before);
//  - the map, Dale's card (rfiCard) and the Halley poster (the papers are filed in the shared documents, AS47Story::AddDoc);
//  - the jacket (its "taken" flag still read from and saved in the routine as jacket);
//  - the mug and the coffee pot: FS47Fatigue's, as before; nothing else answers them in Freeform now.
// The old prologue (the night the self check still starts) keeps its own doors, radio and coffee in AS47Story.
// Held by FS47FreeformSession::SaroRoom. Nothing per frame but the power check.
class SIGNAL47_API FS47SaroRoomThings
{
public:
	explicit FS47SaroRoomThings(US47Main* Main) : M(Main) {}

	// From the use ray's fallback (S47HUD's US47Inter::FallbackLabel/FallbackUse): true when this is one of the room's things in a
	// Freeform game (Out may be empty: nothing to do with it right now, no prompt), false to leave the id to the Story host.
	static bool LabelIn(const US47Main* M, const FString& Id, FString& Out);
	static bool UseIn(US47Main* M, const FString& Id);

	bool Label(const FString& Id, FString& Out) const;
	bool Use(const FString& Id);

	// The case's "routine" (radioOn, radioHeard, jacket), as AS47Story::RestoreRoutine read it; none: a new game (the radio off).
	void Begin(const TSharedPtr<FJsonObject>& Routine);
	// Into the routine AS47Story::SaveRoutine wrote, over its own (false in Freeform) values.
	void SaveTo(const TSharedPtr<FJsonObject>& Routine) const;
	// The radio follows SARO's power: quiet while it is dark, back with it (as AS47Story::PowerOut did for its own radio).
	void Step();
	bool RadioOn() const { return bRadioOn; }

	// What the labels are, pure (AS47Story::Label's words for these ids).
	// bNoRadio: NO-RADIO-20261125 (s47.saro.NoRadio, S47SaroNoRadio.h): the set is gone, "radio" has no prompt and does nothing.
	struct FFacts { bool bCinematic = false, bJacketTaken = false, bRadioOn = false, bMugVisible = true, bNoRadio = false; };
	static bool Owns(const FString& Id);
	static FString PlainLabel(const FString& Id, const FFacts& F);
	static FString ClockLine(double Clock, bool bStoryLine);
	// Whether the set's AM hiss may play: never with the radio gone (NO-RADIO-20261125), else on and the power up.
	static bool RadioWouldPlay(bool bNoRadio, bool bDark, bool bOn) { return !bNoRadio && !bDark && bOn; }
	static bool SelfTest(TArray<FString>& Lines);

private:
	US47Main* M = nullptr;
	bool bRadioOn = false, bRadioHeard = false, bJacketTaken = false, bDarkSeen = false;
	void ToggleRadio();
	void Toast(const FString& S, float Secs = 3.2f) const;
};
