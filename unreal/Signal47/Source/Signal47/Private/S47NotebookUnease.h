#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Rendering/SlateRenderTransform.h"

class SWidget;
struct FS47NbNowLine;
struct FS47NbExtras;
struct FS47NbScare;

// NOTEBOOK-NOW-20261122 (Tom, 22 November 20:50, A16 of the question sheet: «NOW med ett stort "gjør dette", og uro i boka utover uka
// (kafferinger, skjelven skrift)»). Two things in the field notebook (SS47Notebook), Freeform only, both drawn from what the game
// already has and nothing saved, so every save loads as it did:
//
//  DO THIS (s47.notebook.DoThis, on). NOW's next step (the row the HUD's ladder chose, FS47FreeformSession::ObjectiveRow, pinned or
//   not: the row with the red arrow) written large at the top of the page as a note to self in the player's hand, from the row's own
//   words: the instruction in them, the place woven in where the words name one, and the row's window as a deadline ("Drive out to
//   the windmill on the Baca lease and look before noon."), underlined twice in red pencil. It is that row (chosen, followed, pinned
//   with F2 as before), not a copy of it, so NOW says it once. 0: the row as it was (the red arrow, about twice the size).
//
//  UNEASE (s47.notebook.Unease, on). The book wears with the month: week 1 clean; from week 2 a coffee ring under the pages, one more
//   each week (three at most, each staying where it fell), the hand a little less steady (each line of the hand tilted and slanted a
//   hair by its own words: at most 0.8 degrees and a slant of .06, so it never reads worse) and false starts struck out before a few of
//   NOW's lines (one in week 2, two in week 3, three from week 4). After a night with a scare (what the night log met: a figure, lights,
//   sounds, time not accounted for; never hearsay or the player's own entries) its hour is circled in the margin in pencil with a small
//   doodle of the kind, that night and the day after. The rings are one texture made in code (S47Image::FromPixels); the doodles and the
//   strokes are Slate splines, worked out as they are drawn (no allocation of ours per frame). 0: the clean book.
//   For pictures: s47.notebook.UneaseWeek 1..4 draws that week whatever the day; s47.notebook.UneaseScares N (0..4) draws N made-up
//   scares in place of the night log's (-1, the default: the night log's).
namespace S47NbUnease
{
	bool DoThisOn();
	bool UneaseOn();

	// The note to self for a NOW row: its instruction, its place and its deadline, in the hand's case. Empty: nothing to say (the
	// caller keeps the row as it was).
	FString DoThisLine(const FS47NbNowLine& N);

	// How far the month has worn the book: 0 in week 1 (days 1 to 7), 1 in week 2, 2 in week 3, 3 from week 4. Day 0: 0.
	int32 StageOf(int32 ShiftDay);
	// What a night-log line is as a scare: "figure", "lights", "sounds" (FS47NightLog::KindOf's word) or "time" (time not accounted
	// for); empty: no scare (animals, power, a signal, the rest).
	FString ScareKind(const FString& Kind, const FString& Text);

	// A coffee ring: its page, its centre and radius in a page's mockup pixels (620 x 734), turned, how dark.
	struct FRing { bool bLeft = true; FVector2f At = FVector2f::ZeroVector; float Radius = 100.f, Deg = 0.f, Alpha = .2f; };
	// The margin's pencil after a scare: its hour circled (HourAt its middle) and a doodle of its kind (0 a figure, 1 a light, 2 a
	// sound, 3 a clock for lost time, 4 a scrawled spiral; -1 none) in the box at DoodleAt, DoodleSize big; page mockup pixels.
	struct FMark { bool bLeft = true; FVector2f HourAt = FVector2f::ZeroVector, DoodleAt = FVector2f::ZeroVector, DoodleSize = FVector2f(44.f, 56.f); int32 Kind = -1; FString Hour; float Deg = 0.f; };
	// N-73 (s47.body.Nosebleed): a small rust-brown drop of blood on a page (page mockup pixels), Size across.
	struct FDrop { bool bLeft = false; FVector2f At = FVector2f::ZeroVector; float Size = 8.f, Alpha = .4f; };
	struct FLook
	{
		int32 Stage = 0;    // StageOf
		float Shake = 0.f;  // 0 to 1: how unsteady the hand is
		int32 Struck = 0;   // NOW's lines with a false start struck out before them
		float Vignette = 0.f; // NOTEBOOK-2-20261123 (s47.notebook.Vignette): how dark the pages' outer edges, top and foot are, 0 to 1 (0 in weeks 1-2)
		uint32 Seed = 0;
		TArray<FRing> Rings;
		TArray<FMark> Marks;
		TArray<FDrop> Drops;
		bool IsClean() const { return Shake <= 0.f && Rings.IsEmpty() && Marks.IsEmpty() && Drops.IsEmpty() && Struck == 0 && Vignette <= 0.f; }
	};
	// The look a notebook opens with: clean outside Freeform or with s47.notebook.Unease 0; the cvars for pictures applied.
	FLook Make(const FS47NbExtras& X);
	// Pure: the shift day, tonight's night, the game's seed and the scares met (those of tonight and last night are drawn, newest first).
	// BleedNights (N-73): the nights the nose bled again; tonight's and last night's put 3 to 6 drops in a page's margin or foot, the same ones each time the book opens.
	FLook Make(int32 ShiftDay, int32 NightNow, uint32 Seed, const TArray<FS47NbScare>& Scares, const TArray<int32>& BleedNights = TArray<int32>());

	// A line of the hand as the unsteady hand writes it: its tilt in degrees and its slant, by its own words; and as a transform.
	void ShakeOf(float Shake, const FString& Words, float& OutDeg, float& OutSlant);
	FSlateRenderTransform ShakeOf(float Shake, const FString& Words);
	// The false start struck out before a line: the first word begun and given up ("Deve" before "Develop"); empty when the line does
	// not start with a word of four letters or more.
	FString FalseStart(const FString& Line);
	// Which of the candidate lines (by their keys) get a false start: Look.Struck of them, the same ones each time the book opens.
	TArray<int32> StruckRows(const FLook& Look, const TArray<FString>& Keys);

	// The widgets. PageLayer: the stains and the margin's pencil for a page, between its paper and its words (SpineInset: mockup
	// pixels kept clear at the spine for a drawn book's rings); nothing when the look is clean. StruckWord: a word struck out by hand.
	// Underline: two strokes of red pencil under the note to self.
	TSharedRef<SWidget> PageLayer(const TSharedPtr<const FLook>& Look, bool bLeft, float SpineInset);
	TSharedRef<SWidget> StruckWord(const FString& Word, const FSlateFontInfo& Font, const FLinearColor& Ink, uint32 Seed, float LineHeight = 1.f); // (LineHeight: the line's STextBlock LineHeightPercentage, so the two sit alike)
	TSharedRef<SWidget> Underline(uint32 Seed, const FLinearColor& Ink);

	bool SelfTest(TArray<FString>& Lines);
}
