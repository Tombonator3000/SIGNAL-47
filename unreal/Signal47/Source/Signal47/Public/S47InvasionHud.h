#pragma once

#include "CoreMinimal.h"

class FSlateWindowElementList;
struct FGeometry;

// INVASION-HUD-20261116 (Tom 16 Nov, d77: «for mye tekst oppå hverandre»): INVASION's screen as one 1986 camcorder display.
// Four fixed corners and nothing else at rest:
//   top left      the wave, how many are left, the score (and a streak, what was got, the crate, small under it)
//   top right     only the tape's REC dot
//   bottom left   the vitals
//   bottom right  the gun and its rounds
// and the card (a wave coming, the round lost) in the middle band between the top left and the sights, while it is up.
// Every word is drawn in the field camera's own 5x7 dot character generator (film_tone.hlsl's glyph(): the font of the
// burned-in date «04/29/86 12:40:00 AM»), whole alphabet here, with the tape's soft glow, its dark edge one dot down and right
// and a scanline through every dot row. The layout is a pure function of the screen, the text size and the screen edge, so the
// self-test can sweep 16:9, 21:9 and every text size for overlaps. The game's own clock, keys row, gauges and ring stand down
// while INVASION runs (SS47Hud), and the field camera's date and unit line are not burned in (FS47Bodycam::StampAlpha).
namespace S47InvasionHud
{
	// One character's seven dot rows, top first, five bits each, the leftmost dot the highest bit. Lower case is drawn as upper
	// case; a space or an unknown character is blank (nullptr).
	SIGNAL47_API const uint8* Glyph(TCHAR C);
	// A line's size: 6 dots a character less the last gap, 7 dots high.
	SIGNAL47_API FVector2f Measure(const FString& S, float Dot);
	// Paints a line with its top at At (Align 0: from At.X, .5: about it, 1: up to it); returns its size.
	SIGNAL47_API FVector2f Text(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, const FString& S, FVector2f At, float Dot, float Align, const FLinearColor& Col);
	// A dotted rule of the same dots (the card's edges), Width long from At.
	SIGNAL47_API void Rule(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, FVector2f At, float Width, float Dot, const FLinearColor& Col);

	struct FZone
	{
		FVector2f Min = FVector2f::ZeroVector, Max = FVector2f::ZeroVector;
		bool Hits(const FZone& O, float Gap = 0.f) const { return Min.X < O.Max.X + Gap && O.Min.X < Max.X + Gap && Min.Y < O.Max.Y + Gap && O.Min.Y < Max.Y + Gap; }
		bool Inside(const FVector2f& S) const { return Min.X >= 0.f && Min.Y >= 0.f && Max.X <= S.X && Max.Y <= S.Y; }
	};
	// The zones and the dot sizes for a screen of Size Slate units, the player's text size (1..2) and screen edge (0..0.05 of the
	// short side). K is the scale used: the text size, made smaller only where the zones would otherwise touch.
	struct FLayout
	{
		float K = 1.f, CardK = 1.f, Margin = 28.f;
		FZone Wave, Rec, Vitals, Gun, Card, Aim;
		// INVASION-EXTRAS (r3): the extras' words in their own places, measured with the rest
		//   Radio  top right under the REC dot, over the card: the post's state and the walkie's words (right aligned)
		//   Foot   bottom middle between the vitals and the gun: the flash
		//   Warn   under the sights: the beam, the ground humming, the generator
		//   List   right of the sights, under the card, over the gun: the arena's top ten and the three letters (the round lost)
		// Warn and List share their band: the warnings only in a fight, the list only on the card of a round lost.
		FZone Radio, Foot, Warn, List;
		int32 RadioLines = 4;   // the post's line and three lines of the walkie
		// dots: the wave's number, its state and the score, the small lines; the vitals' figure; the rounds; the card's title and lines
		float WaveDot = 4.5f, StateDot = 3.f, SmallDot = 2.6f, VitalDot = 6.f, MagDot = 8.f, ReserveDot = 3.5f, TitleDot = 8.f, CardDot = 3.f;
		int32 SmallChars = 24;  // the widest small line the top left takes
		int32 CardLines = 2;    // the card's sub lines at most (under its title), and one line at its foot
	};
	SIGNAL47_API FLayout Layout(FVector2f Size, float UiScale, float Edge);
	// No two zones touch, all inside the screen, the card clear of the sights.
	SIGNAL47_API bool Clear(const FLayout& L, FVector2f Size, FString* Why = nullptr);
	// The card's sub line split at its «   /   » into lines no wider than Width at Dot, at most Most lines.
	SIGNAL47_API TArray<FString> Pack(const FString& Sub, float Width, float Dot, int32 Most);
	// Words broken at their spaces into lines no wider than Width at Dot, at most Most (the last cut to fit).
	SIGNAL47_API TArray<FString> Wrap(const FString& Words, float Width, float Dot, int32 Most);

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
