#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

class US47UI;
class UTexture2D;

// NPC-PANEL-V2-20261124 (Tom, 0.9.203 on the TV: "I also think the NPC windows must be better"; the cook's window was a centred
// document box with a paragraph of narration and one button). A talk with one of the town's people as a lower-third band: the scene
// and the person stay in view above it. The speaker's name on the left; on the right what is seen (narration, muted) apart from
// what is said (the line in quotes, in the main colour, typed out fast; A, Enter, Space or a click shows it all at once); the
// player's choices as a numbered list with the pad's key on the one that is lit, a small tag for what a choice costs ("-$0.25");
// Close on B (Esc). Keyboard and mouse as before: arrows and Tab move, Enter or a click picks, 1 to 9 pick a choice by its number.
// s47.ui.NpcPanelV2 (default 1; 0: the old centred Kit panel, as the call sites built it). Slate only; S47Game's look (the HUD's
// fonts, amber and keycaps).
namespace S47NpcPanel
{
	// One line of a talk. Who: who says it ("THE COOK", "YOU"); empty with bSpoken false: narration (what is seen and done).
	struct FLine { FString Who; FString Text; bool bSpoken = false; };
	// Cents: what picking it really takes off (negative: pays) through the game's cash; the tag shows it and nothing else does. 0: no tag.
	struct FChoice { FString Label; TFunction<void()> Do; bool bBye = false; int32 Cents = 0; };
	struct FPanel
	{
		FString Title;    // the old panel's title, "MESA DINER / THE COOK": its place and speaker
		FString Speaker;  // empty: from the title (SpeakerOf)
		TArray<FLine> Lines;
		TArray<FChoice> Choices;
		UTexture2D* Portrait = nullptr; // a picture of the speaker, where the game has one (null: none)
		float OldWidth = 820.f;         // the Kit width the old panel had (s47.ui.NpcPanelV2 0)
	};

	SIGNAL47_API bool On();
	// "MESA DINER / THE COOK": "THE COOK" and "MESA DINER" (no " / ": no speaker, all of it the place).
	SIGNAL47_API FString SpeakerOf(const FString& Title);
	SIGNAL47_API FString PlaceOf(const FString& Title);
	// An existing text as lines, its words unchanged: "THE DEPUTY: I'm on my lunch." is the deputy's line; THE WAITRESS: "..." hers
	// without the quote marks; a paragraph of narration with a "quoted" part in it is narration, the quote (said by DefaultWho), and
	// the narration after it. Empty parts are left out.
	SIGNAL47_API TArray<FLine> Split(const FString& Text, const FString& DefaultWho = FString());
	// A choice's tag from what it really charges (FChoice::Cents): 25 is "-$0.25", -300 "+$3.00", 0 none. Never read off the label.
	SIGNAL47_API FString CostOf(int32 Cents);
	// The panel. Back: what Close (B, Esc, a click outside) does.
	SIGNAL47_API TSharedRef<SWidget> Build(US47UI* UI, const FPanel& P, TFunction<void()> Back);
	// UI->Open with it (V2), or with the old Kit panel built from the same lines and choices (s47.ui.NpcPanelV2 0).
	SIGNAL47_API void Open(US47UI* UI, const FPanel& P, TFunction<void()> OnClose = nullptr);
	// The same from texts as the call sites write them (a paragraph of narration, "THE DEPUTY: ..."): each Split with the title's
	// speaker; the portrait by the speaker's name where the game has one.
	SIGNAL47_API void OpenTexts(US47UI* UI, const FString& Title, const TArray<FString>& Texts, TArray<FChoice> Choices, float OldWidth = 820.f);
	// The speaker of the V2 panel open now (empty: none), for the camera and the body that turns to the player (S47NpcTalk).
	SIGNAL47_API FString OpenSpeaker();

	// The band's measures in Slate units at the 1080-high design size (the DPI curve scales them by the screen's height).
	constexpr float MaxWidth = 1760.f, Gutter = 40.f, NameColumn = 240.f, MaxHeight = 480.f;
	// Pure (with the font measure when Slate runs, else a character bound): whether P is shown whole on a ScreenW x ScreenH screen: no
	// word cut, and each page of it (a long talk goes in pages, A goes on) within MaxHeight, so nothing scrolls. Why: the pages, or
	// what does not fit.
	SIGNAL47_API bool Fits(const FPanel& P, int32 ScreenW, int32 ScreenH, FString& Why);
	// The choices' type in real pixels on a ScreenH-high screen (the TV's 1440p: at least 32).
	SIGNAL47_API float ChoicePx(int32 ScreenH);
	// TIP-TRUE-20261124: the Mesa's "Leave a quarter and go" as the cash stands (loose change in cents, the budget in dollars): the
	// label and the cents it takes (Do left empty: the caller's). Under a quarter and no dollar: what you have; nothing: a plain leave.
	SIGNAL47_API FChoice DinerTip(int32 ChangeCents, int32 BudgetDollars);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
