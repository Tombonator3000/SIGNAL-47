#include "S47InvasionHud.h"

#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "S47Bodycam.h"

namespace S47InvasionHudLocal
{
	// film_tone.hlsl glyph() (D45-20261110), the digits, / : A C D E F I L M O P R S exactly as the shader draws them; the rest of the
	// alphabet and the marks in the same 5x7 hand (the character generator's own shapes).
	struct FRow { TCHAR C; uint8 R[7]; };
	const FRow Rows[] = {
		{ '0', { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E } }, { '1', { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E } },
		{ '2', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F } }, { '3', { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E } },
		{ '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } }, { '5', { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E } },
		{ '6', { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E } }, { '7', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 } },
		{ '8', { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E } }, { '9', { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } },
		{ 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } }, { 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } },
		{ 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } }, { 'D', { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E } },
		{ 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } }, { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
		{ 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F } }, { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
		{ 'I', { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } }, { 'J', { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C } },
		{ 'K', { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 } }, { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
		{ 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } }, { 'N', { 0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11 } },
		{ 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } }, { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
		{ 'Q', { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D } }, { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
		{ 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } }, { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
		{ 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } }, { 'V', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 } },
		{ 'W', { 0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A } }, { 'X', { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 } },
		{ 'Y', { 0x11, 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04 } }, { 'Z', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F } },
		{ '/', { 0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10 } }, { ':', { 0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00 } },
		{ '.', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C } }, { ',', { 0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08 } },
		{ '-', { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 } }, { '+', { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 } },
		{ '%', { 0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03 } }, { '[', { 0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E } },
		{ ']', { 0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E } }, { '(', { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 } },
		{ ')', { 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 } }, { '\'', { 0x0C, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 } },
		{ '!', { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 } }, { '?', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04 } },
		{ '#', { 0x0A, 0x0A, 0x1F, 0x0A, 0x1F, 0x0A, 0x0A } }, { '=', { 0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00 } },
		{ '>', { 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 } }, { '<', { 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 } },
		{ '*', { 0x00, 0x04, 0x15, 0x0E, 0x15, 0x04, 0x00 } }, { 0x00B7, { 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x00, 0x00 } },
		{ 'x', { 0x00, 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11 } }, // the streak's «x3»: a small times sign, not the letter
	};

	const FSlateBrush* WhiteBrush() { return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")); }
	void Box(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, FVector2f At, FVector2f Size, const FLinearColor& Col)
	{
		FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(Size, FSlateLayoutTransform(At)), WhiteBrush(), ESlateDrawEffect::None, Col);
	}

	// the reference sizes at text size 100 % (Slate units on a 1080-high screen)
	constexpr float Gap = 16.f, AimHalf = 40.f;
	struct FSizes { float WaveH, WaveW, RecW, RecH, VitW, VitH, GunW, GunH, CardH; };
	FSizes Sizes(const S47InvasionHud::FLayout& L, float K, float CK)
	{
		FSizes S;
		const auto H = [](float Dot) { return 7.f * Dot; };
		// the wave, its state, the score, three small lines
		S.WaveH = (H(L.WaveDot) + 8.f + H(L.StateDot) + 10.f + H(L.StateDot) + 8.f + 3.f * (H(L.SmallDot) + 6.f)) * K;
		S.WaveW = FMath::Max(6.f * L.SmallChars * L.SmallDot, 6.f * 13.f * L.StateDot) * K;
		S.RecW = 22.f * K; S.RecH = 22.f * K;
		// VITALS, the figure and its ten-segment bar
		S.VitH = (H(L.SmallDot) + 8.f + H(L.VitalDot)) * K;
		S.VitW = (6.f * 3.f * L.VitalDot + 20.f + 236.f) * K;
		// the state line (RELOADING and its bar), the gun's name, the rounds and the magazine
		S.GunH = (H(L.SmallDot) + 10.f + H(L.SmallDot) + 10.f + FMath::Max(H(L.MagDot), 74.f)) * K;
		S.GunW = FMath::Max(6.f * 18.f * L.SmallDot, 6.f * 2.f * L.MagDot + 10.f + 6.f * 5.f * L.ReserveDot + 14.f + 34.f) * K;
		// the card: its title, its lines, the line at its foot
		S.CardH = (12.f + H(L.TitleDot) + 12.f + L.CardLines * (H(L.CardDot) + 8.f) + 6.f + H(L.SmallDot) + 12.f) * CK;
		return S;
	}
}

const uint8* S47InvasionHud::Glyph(TCHAR C)
{
	using namespace S47InvasionHudLocal;
	if (C == 'x') { for (const FRow& R : Rows) if (R.C == 'x') return R.R; }
	const TCHAR U = FChar::ToUpper(C);
	if (U == ' ') return nullptr;
	for (const FRow& R : Rows) if (R.C == U && R.C != 'x') return R.R;
	for (const FRow& R : Rows) if (R.C == '?') return R.R;
	return nullptr;
}

FVector2f S47InvasionHud::Measure(const FString& S, float Dot)
{
	return S.IsEmpty() ? FVector2f::ZeroVector : FVector2f((6.f * S.Len() - 1.f) * Dot, 7.f * Dot);
}

FVector2f S47InvasionHud::Text(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, const FString& S, FVector2f At, float Dot, float Align, const FLinearColor& Col)
{
	using namespace S47InvasionHudLocal;
	const FVector2f Size = Measure(S, Dot);
	if (S.IsEmpty() || Col.A <= .003f) return Size;
	At.X = FMath::RoundToFloat(At.X - Size.X * Align);
	At.Y = FMath::RoundToFloat(At.Y);
	// the tube's soft glow round the ink, the date generator's dark edge one dot down and right (as the shader burns it in) and
	// the ink itself with a scanline through each dot row
	const FLinearColor Glow(Col.R, Col.G, Col.B, Col.A * .16f), Edge(0.f, 0.f, 0.f, Col.A * .62f);
	const float Ink = FMath::Max(1.f, Dot * .74f), Bleed = Dot * .45f;
	for (int32 I = 0; I < S.Len(); ++I)
	{
		const uint8* Rows7 = Glyph(S[I]);
		if (!Rows7) continue;
		const float X0 = At.X + 6.f * Dot * I;
		for (int32 Y = 0; Y < 7; ++Y)
		{
			const uint8 Bits = Rows7[Y];
			for (int32 X = 0; X < 5;)
			{
				if (!((Bits >> (4 - X)) & 1)) { ++X; continue; }
				int32 End = X;
				while (End < 5 && ((Bits >> (4 - End)) & 1)) ++End;
				const FVector2f P(X0 + X * Dot, At.Y + Y * Dot), W((End - X) * Dot, Dot);
				Box(Out, Layer, G, P - FVector2f(Bleed, Bleed * .6f), W + FVector2f(2.f * Bleed, 1.2f * Bleed), Glow);
				Box(Out, Layer + 1, G, P + FVector2f(Dot * .6f, Dot * .6f), FVector2f(W.X, Ink), Edge);
				Box(Out, Layer + 2, G, P, FVector2f(W.X, Ink), Col);
				X = End;
			}
		}
	}
	return Size;
}

void S47InvasionHud::Rule(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, FVector2f At, float Width, float Dot, const FLinearColor& Col)
{
	using namespace S47InvasionHudLocal;
	const int32 N = FMath::Clamp(int32(Width / (2.f * Dot)), 0, 1200);
	for (int32 I = 0; I < N; ++I) Box(Out, Layer, G, FVector2f(At.X + I * 2.f * Dot, At.Y), FVector2f(Dot, FMath::Max(1.f, Dot * .74f)), Col);
}

S47InvasionHud::FLayout S47InvasionHud::Layout(FVector2f Size, float UiScale, float Edge)
{
	using namespace S47InvasionHudLocal;
	FLayout L;
	Size.X = FMath::Max(Size.X, 320.f); Size.Y = FMath::Max(Size.Y, 240.f);
	// the same edge as the game's HUD (SS47Hud::EdgeInset), and 28 units beyond it
	L.Margin = 28.f + FMath::Min(Size.X, Size.Y) * FMath::Clamp(Edge, 0.f, .05f);
	const float Want = FMath::Clamp(UiScale, .5f, 2.f) * Size.Y / 1080.f;
	const FVector2f Mid = Size * .5f;
	// the largest scale up to the one asked whose zones stand clear of one another (in steps of 2 %)
	for (float K = Want; ; K -= .02f)
	{
		K = FMath::Max(K, .3f);
		const FSizes S = Sizes(L, K, K);
		const float M = L.Margin;
		L.K = K; L.CardK = K;
		L.Wave = { FVector2f(M, M), FVector2f(M + S.WaveW, M + S.WaveH) };
		L.Rec = { FVector2f(Size.X - M - S.RecW, M), FVector2f(Size.X - M, M + S.RecH) };
		L.Vitals = { FVector2f(M, Size.Y - M - S.VitH), FVector2f(M + S.VitW, Size.Y - M) };
		L.Gun = { FVector2f(Size.X - M - S.GunW, Size.Y - M - S.GunH), FVector2f(Size.X - M, Size.Y - M) };
		L.Aim = { Mid - FVector2f(AimHalf, AimHalf) * K, Mid + FVector2f(AimHalf, AimHalf) * K };
		// the card under the top left, as wide as the screen allows between the edges (its words are centred)
		const float CardTop = L.Wave.Max.Y + Gap * K;
		L.Card = { FVector2f(M, CardTop), FVector2f(Size.X - M, CardTop + S.CardH) };
		// INVASION-EXTRAS (r3): the extras' places, each in what the corners, the card and the sights leave
		const float G2 = Gap * K;
		L.Radio = { FVector2f(L.Wave.Max.X + G2, L.Rec.Max.Y + G2), FVector2f(Size.X - M, CardTop - G2) };
		const float FootH = (7.f * L.SmallDot + 9.f) * K;
		L.Foot = { FVector2f(L.Vitals.Max.X + G2, Size.Y - M - FootH), FVector2f(L.Gun.Min.X - G2, Size.Y - M) };
		const float WarnH = (2.f * (7.f * L.CardDot + 8.f) + 16.f) * K;
		L.Warn = { FVector2f(M, L.Aim.Max.Y + G2), FVector2f(Size.X - M, L.Aim.Max.Y + G2 + WarnH) };
		L.List = { FVector2f(L.Aim.Max.X + G2, L.Card.Max.Y + G2), FVector2f(Size.X - M, L.Gun.Min.Y - G2) };
		if (K <= .3f || Clear(L, Size)) break;
	}
	return L;
}

bool S47InvasionHud::Clear(const FLayout& L, FVector2f Size, FString* Why)
{
	const FZone* Z[] = { &L.Wave, &L.Rec, &L.Vitals, &L.Gun, &L.Card, &L.Aim, &L.Radio, &L.Foot, &L.Warn, &L.List };
	const TCHAR* N[] = { TEXT("wave"), TEXT("rec"), TEXT("vitals"), TEXT("gun"), TEXT("card"), TEXT("aim"), TEXT("radio"), TEXT("foot"), TEXT("warn"), TEXT("list") };
	constexpr int32 Num = UE_ARRAY_COUNT(Z), WarnAt = 8, ListAt = 9;
	for (int32 A = 0; A < Num; ++A)
	{
		if (!Z[A]->Inside(Size)) { if (Why) *Why = FString::Printf(TEXT("%s off the screen"), N[A]); return false; }
		if (Z[A]->Max.X - Z[A]->Min.X < 8.f || Z[A]->Max.Y - Z[A]->Min.Y < 8.f) { if (Why) *Why = FString::Printf(TEXT("%s has no room"), N[A]); return false; }
		for (int32 B = A + 1; B < Num; ++B)
		{
			if (A == WarnAt && B == ListAt) continue; // (never up at once: the warnings in a fight, the list on the card of a round lost)
			if (Z[A]->Hits(*Z[B], 4.f)) { if (Why) *Why = FString::Printf(TEXT("%s touches %s"), N[A], N[B]); return false; }
		}
	}
	return true;
}

TArray<FString> S47InvasionHud::Pack(const FString& Sub, float Width, float Dot, int32 Most)
{
	TArray<FString> Parts, Lines;
	Sub.ParseIntoArray(Parts, TEXT("/"), true);
	for (FString& P : Parts)
	{
		P.TrimStartAndEndInline();
		if (P.IsEmpty()) continue;
		const FString Try = Lines.Num() ? Lines.Last() + TEXT("  ") + FString::ChrN(1, TCHAR(0x00B7)) + TEXT("  ") + P : P;
		if (Lines.Num() && Measure(Try, Dot).X <= Width) Lines.Last() = Try;
		else if (Lines.Num() < Most) Lines.Add(P);
		else break; // (what does not fit is left out: the card never grows into the sights)
	}
	for (FString& Line : Lines)
	{
		const int32 Fit = FMath::Max(1, int32((Width + Dot) / (6.f * Dot)));
		if (Line.Len() > Fit) Line = Line.Left(Fit);
	}
	return Lines;
}

TArray<FString> S47InvasionHud::Wrap(const FString& Words, float Width, float Dot, int32 Most)
{
	TArray<FString> Parts, Lines;
	Words.ParseIntoArray(Parts, TEXT(" "), true);
	const int32 Fit = FMath::Max(4, int32((Width + Dot) / (6.f * FMath::Max(Dot, .01f))));
	for (const FString& P : Parts)
	{
		if (Lines.Num() && Lines.Last().Len() + 1 + P.Len() <= Fit) { Lines.Last() += TEXT(" ") + P; continue; }
		if (Lines.Num() >= Most) { if (Lines.Num()) Lines.Last() = Lines.Last().Left(Fit - 3) + TEXT("..."); break; }
		Lines.Add(P.Left(Fit));
	}
	return Lines;
}

bool S47InvasionHud::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool bGood, const FString& What) { Lines.Add(FString::Printf(TEXT("%s invasionHud: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
	// the font is the field camera's: the shader's packed glyphs read back the same
	{
		const auto Unpack = [](uint32 X, uint32 Y, int32 Row) { return uint8(Row < 4 ? (X >> (Row * 5)) & 31u : (Y >> ((Row - 4) * 5)) & 31u); };
		struct FShader { TCHAR C; uint32 X, Y; };
		const FShader Shader[] = { { '0', 0xACE2Eu, 0x3A39u }, { '4', 0x928C2u, 0x085Fu }, { '/', 0x20821u, 0x4208u }, { 'A', 0xFC62Eu, 0x4631u },
			{ 'M', 0xAD771u, 0x4631u }, { 'R', 0xF463Eu, 0x4654u }, { 'S', 0x7420Fu, 0x7821u }, { ':', 0x03180u, 0x018Cu } };
		bool bSame = true;
		for (const FShader& F : Shader) { const uint8* G = Glyph(F.C); for (int32 R = 0; R < 7; ++R) bSame &= G && G[R] == Unpack(F.X, F.Y, R); }
		bool bAll = true;
		for (TCHAR C = 'A'; C <= 'Z'; ++C) bAll &= Glyph(C) != nullptr && Glyph(C) != Glyph('?');
		for (TCHAR C = '0'; C <= '9'; ++C) bAll &= Glyph(C) != nullptr;
		Check(bSame && bAll && Glyph(' ') == nullptr && Glyph('w') == Glyph('W') && Measure(TEXT("WAVE 08"), 2.f) == FVector2f(82.f, 14.f),
			TEXT("every INVASION word is in the field camera's own 5x7 dot font (the shader's date glyphs read back the same; A-Z and 0-9 all there)"));
	}
	// no zone touches another in 16:9 and 21:9, at every text size and screen edge; at 100 % nothing is made smaller
	{
		const FVector2f Screens[] = { FVector2f(1920, 1080), FVector2f(2560, 1080), FVector2f(2580, 1080), FVector2f(1280, 720), FVector2f(3840, 2160), FVector2f(1440, 1080) };
		bool bClear = true, bFull = true, bGrow = true;
		FString Worst;
		for (const FVector2f& S : Screens) for (const float Ui : { 1.f, 1.25f, 1.5f, 2.f }) for (const float E : { 0.f, .025f, .05f })
		{
			const FLayout L = Layout(S, Ui, E);
			FString Why;
			if (!Clear(L, S, &Why)) { bClear = false; Worst = FString::Printf(TEXT("%.0fx%.0f at %.0f %%, edge %.3f: %s"), S.X, S.Y, Ui * 100.f, E, *Why); }
			if (Ui == 1.f && E == 0.f) bFull &= FMath::IsNearlyEqual(L.K, S.Y / 1080.f, .001f);
			if (Ui > 1.f && E == 0.f) bGrow &= L.K > S.Y / 1080.f;
		}
		Check(bClear && bFull && bGrow, Worst.IsEmpty() ? TEXT("the four corners, the card and the sights never touch in 16:9, 21:9, 4:3, at 100-200 % text and any screen edge (100 %: full size; larger text: larger)") : Worst);
	}
	// the card's lines fit its width, at most its number
	{
		const FLayout L = Layout(FVector2f(1920, 1080), 1.f, 0.f);
		const TArray<FString> Card = Pack(TEXT("WAVE 3 CLEARED   /   9 CONTACTS   /   WIND AND DUST   /   CRAWLERS AMONG THEM"), 900.f, L.CardDot, L.CardLines);
		bool bFits = Card.Num() >= 1 && Card.Num() <= L.CardLines;
		for (const FString& C : Card) bFits &= Measure(C, L.CardDot).X <= 900.f;
		const TArray<FString> Dead = Pack(TEXT("WAVE 8   /   SCORE 157250   /   109 DOWN   /   BEST STREAK 9"), 900.f, L.CardDot, L.CardLines);
		Check(bFits && Dead.Num() >= 1 && Dead[0].StartsWith(TEXT("WAVE 8")), TEXT("the card's sub line is packed into at most two lines that fit it"));
		// INVASION-EXTRAS (r3): the round lost with its place on the arena's list: the place has the card's second line
		const TArray<FString> Placed = Pack(TEXT("WAVE 12   /   SCORE 1257250   /   209 DOWN   /   BEST STREAK 19   /   NUMBER 3 AT TAFOYA FLAT: YOUR LETTERS BELOW"), 1100.f, L.CardDot, L.CardLines);
		const float RadioW = L.Radio.Max.X - L.Radio.Min.X;
		const TArray<FString> Radio = Wrap(TEXT("WALKIE 1, SARO: Contact from the north. 14 of them, over the fence by the gate. Lights are going down all over."), RadioW, L.SmallDot * L.K, L.RadioLines - 1);
		bool bRadio = Radio.Num() >= 2 && Radio.Num() <= L.RadioLines - 1 && (L.Radio.Max.Y - L.Radio.Min.Y) >= L.RadioLines * (7.f * L.SmallDot + 6.f) * L.K;
		for (const FString& R : Radio) bRadio &= Measure(R, L.SmallDot * L.K).X <= RadioW;
		const float ListH = (7.f * L.TitleDot + 12.f + 7.f * L.SmallDot + 14.f + 12.f * (7.f * L.SmallDot + 6.f)) * L.K;
		Check(Placed.Num() == 2 && Placed[1].StartsWith(TEXT("NUMBER 3 AT TAFOYA FLAT")) && bRadio && L.List.Max.Y - L.List.Min.Y >= ListH,
			TEXT("the card of a round lost keeps its place on the arena's list; the walkie's words fit their place under REC; the list and the three letters fit theirs right of the sights"));
	}
	// the field camera's date and SARO FIELD CAM 2 are not burned in while INVASION runs; in the game they are
	Check(FS47Bodycam::StampAlpha(true, false) == 1.f && FS47Bodycam::StampAlpha(true, true) == 0.f && FS47Bodycam::StampAlpha(false, false) == 0.f,
		TEXT("the field camera's date and unit line are hidden in INVASION (the bodycam's lens, tape and glow stay)"));
	return bOk;
}
