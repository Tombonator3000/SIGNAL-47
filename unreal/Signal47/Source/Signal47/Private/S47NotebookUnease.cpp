// NOTEBOOK-NOW-20261122 (Tom, 22 November 20:50, A16): NOW's one big "do this" and the book's unease through the month
// (S47NotebookUnease.h).
#include "S47NotebookUnease.h"
#include "S47GameStyle.h"
#include "S47HudGauges.h"
#include "S47Image.h"
#include "S47HiveMark.h"
#include "S47Nosebleed.h"
#include "S47Places.h"
#include "S47Script.h"
#include "S47TonightNote.h"
#include "S47UI.h"

#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace S47NbUnease { namespace Local
{
	TAutoConsoleVariable<int32> CVarNbDoThis(TEXT("s47.notebook.DoThis"), 1,
		TEXT("NOTEBOOK-NOW-20261122 (Tom 22 Nov, A16): NOW's next step written large at the top of the page as a note to self in the hand, from the row's own words, underlined twice in red pencil. 0: the row as before (the red arrow)."));
	TAutoConsoleVariable<int32> CVarNbUnease(TEXT("s47.notebook.Unease"), 1,
		TEXT("NOTEBOOK-NOW-20261122 (Tom 22 Nov, A16): the field notebook wears with the month (coffee rings, a less steady hand, false starts struck out; from week 2) and pencils the hour of a scare in the margin. 0: the clean book."));
	TAutoConsoleVariable<int32> CVarNbVignette(TEXT("s47.notebook.Vignette"), 1,
		TEXT("NOTEBOOK-2-20261123 (the TODO's larger suggestions, unease): from week 3 the pages' outer edges, top and foot darken like paper kept in a drawer, more in week 4 (needs s47.notebook.Unease 1). 0: no dark edge."));
	TAutoConsoleVariable<int32> CVarNbUneaseWeek(TEXT("s47.notebook.UneaseWeek"), 0,
		TEXT("NOTEBOOK-NOW-20261122, for pictures: draw the book's unease as in week 1 to 4 whatever the day. 0: the game's own week."));
	TAutoConsoleVariable<int32> CVarNbUneaseScares(TEXT("s47.notebook.UneaseScares"), -1,
		TEXT("NOTEBOOK-NOW-20261122, for pictures: draw this many made-up scares tonight (0 to 4) in the margin instead of the night log's. -1: the night log's."));

	// N-73: where a night's drops fall (page, centre, half-widths): left margin low, the left foot, the right foot; the spread of a set is within twice the widest half-width
	struct FBleedSpot { bool bLeft; float X, Y, Wx, Wy; };
	constexpr FBleedSpot BleedSpots[3] = { { true, 16.f, 650.f, 10.f, 46.f }, { true, 250.f, 708.f, 150.f, 8.f }, { false, 300.f, 708.f, 170.f, 8.f } };
	constexpr float MostSpotWx = 170.f, MostSpotWy = 46.f;

	// how unsteady the hand gets at the most (the shake 1, week 4): a line's tilt in degrees and its slant (a shear of x by y)
	constexpr float MostTilt = .8f, MostSlant = .06f;
	// the ring texture's ring sits at this part of its half-width: a ring of radius R is drawn in a square 2R / RingAt wide
	constexpr float RingAt = .86f;

	uint32 Mix(uint32 X)
	{
		X ^= X >> 16; X *= 0x7feb352dU; X ^= X >> 15; X *= 0x846ca68bU; X ^= X >> 16;
		return X;
	}
	// 0 to 1 from a seed and a key, the same every time
	float Unit(uint32 Seed, uint32 Key) { return float(Mix(Seed * 0x9e3779b9U + Mix(Key + 0x165667b1U)) & 0xffffffU) / float(0x1000000); }

	// ---------- the note to self ----------
	bool HasLower(const FString& S) { for (const TCHAR Ch : S) if (FChar::IsLower(Ch)) return true; return false; }
	FString NoStop(FString S) { S.TrimEndInline(); while (S.EndsWith(TEXT(".")) || S.EndsWith(TEXT(";")) || S.EndsWith(TEXT(":"))) S.LeftChopInline(1); return S.TrimEnd(); }
	FString WithStop(FString S) { S.TrimEndInline(); if (!(S.EndsWith(TEXT(".")) || S.EndsWith(TEXT("!")) || S.EndsWith(TEXT("?")))) S += TEXT("."); return S; }
	FString UpperFirst(FString S) { if (S.Len() && FChar::IsLower(S[0])) S[0] = FChar::ToUpper(S[0]); return S; }
	// the first letter small, unless the first word is a name or a capital the hand keeps (Dale, Dr. Ward, OPS)
	FString LowerFirst(FString S)
	{
		if (S.Len() < 2 || !FChar::IsUpper(S[0]) || FChar::IsUpper(S[1])) return S;
		int32 N = 0;
		while (N < S.Len() && FChar::IsAlpha(S[N])) ++N;
		static const TCHAR* const Names[] = { TEXT("Dale"), TEXT("Dr"), TEXT("Ward"), TEXT("Earl"), TEXT("Nora"), TEXT("Vega"), TEXT("Caliche"), TEXT("Reyes"), TEXT("Saucer") };
		const FString First = S.Left(N);
		for (const TCHAR* Name : Names) if (First == Name) return S;
		S[0] = FChar::ToLower(S[0]);
		return S;
	}
	// a sentence cut at its first clause: "The remote feeder on the county road, after midnight." is the remote feeder on the county road
	FString CutClause(const FString& S) { const int32 Comma = S.Find(TEXT(", ")); return Comma > 0 ? S.Left(Comma) : S; }
	// a sentence that tells how something is rather than names it
	bool NamesState(const FString& S)
	{
		const FString L = TEXT(" ") + S.ToLower() + TEXT(" ");
		for (const TCHAR* W : { TEXT(" is "), TEXT(" are "), TEXT(" was "), TEXT(" were "), TEXT(" has "), TEXT(" have "), TEXT(" points "), TEXT(" came "), TEXT(" waits "), TEXT(" reads ") })
			if (L.Contains(W)) return true;
		return false;
	}
	// The task lines' own verbs, as their instructions start ("Drive out and look", "Develop, fix and collect", "Stand in the circle").
	bool Imperative(const FString& Sentence)
	{
		static const TSet<FString> Verbs = {
			TEXT("drive"), TEXT("go"), TEXT("walk"), TEXT("head"), TEXT("take"), TEXT("develop"), TEXT("register"), TEXT("stand"), TEXT("return"), TEXT("check"),
			TEXT("look"), TEXT("listen"), TEXT("run"), TEXT("read"), TEXT("answer"), TEXT("call"), TEXT("fill"), TEXT("fix"), TEXT("replace"), TEXT("point"),
			TEXT("record"), TEXT("play"), TEXT("press"), TEXT("wait"), TEXT("rest"), TEXT("bring"), TEXT("fetch"), TEXT("collect"), TEXT("open"), TEXT("put"),
			TEXT("write"), TEXT("log"), TEXT("compare"), TEXT("photograph"), TEXT("tear"), TEXT("file"), TEXT("report"), TEXT("get"), TEXT("use"), TEXT("find"),
			TEXT("pick"), TEXT("load"), TEXT("sleep"), TEXT("clear"), TEXT("tune"), TEXT("turn"), TEXT("switch"), TEXT("diagnose"), TEXT("inspect"), TEXT("fit"),
			TEXT("swap"), TEXT("carry"), TEXT("deliver"), TEXT("send"), TEXT("telex"), TEXT("sign"), TEXT("mark"), TEXT("follow"), TEXT("choose"), TEXT("prepare"),
			TEXT("start"), TEXT("begin"), TEXT("finish"), TEXT("visit"), TEXT("meet"), TEXT("ask"), TEXT("tell"), TEXT("leave"), TEXT("lock"), TEXT("close"),
			TEXT("restart"), TEXT("reset"), TEXT("refuel"), TEXT("buy"), TEXT("order"), TEXT("mend"), TEXT("repair"), TEXT("retain"), TEXT("confirm"), TEXT("scan"),
			TEXT("park"), TEXT("search"), TEXT("keep"), TEXT("stay"), TEXT("hold"), TEXT("cast"), TEXT("shoot"), TEXT("expose"), TEXT("print"), TEXT("review"),
			TEXT("watch"), TEXT("pin"), TEXT("see"), TEXT("try"), TEXT("stop"), TEXT("drop"), TEXT("set"), TEXT("hang"), TEXT("climb"), TEXT("lift"),
			TEXT("pull"), TEXT("push"), TEXT("empty"), TEXT("unload"), TEXT("reboot"), TEXT("align"), TEXT("calibrate"), TEXT("sweep"), TEXT("integrate"), TEXT("dig") };
		static const TSet<FString> NotAfter = { TEXT("is"), TEXT("are"), TEXT("was"), TEXT("were"), TEXT("has"), TEXT("have"), TEXT("had"), TEXT("up"), TEXT("waiting"), TEXT("ready"), TEXT("done") };
		FString Words[2];
		int32 I = 0;
		for (int32 W = 0; W < 2; ++W)
		{
			while (I < Sentence.Len() && !FChar::IsAlpha(Sentence[I])) { if (W == 0 && !FChar::IsWhitespace(Sentence[I])) return false; ++I; }
			while (I < Sentence.Len() && FChar::IsAlpha(Sentence[I])) Words[W].AppendChar(FChar::ToLower(Sentence[I++]));
		}
		return Verbs.Contains(Words[0]) && !NotAfter.Contains(Words[1]);
	}
	// a sentence that already says when ("before noon", "after two", "01:45")
	bool SaysWhen(const FString& S)
	{
		const FString L = TEXT(" ") + S.ToLower() + TEXT(" ");
		for (const TCHAR* W : { TEXT(" before "), TEXT(" by "), TEXT(" until "), TEXT(" till "), TEXT(" after "), TEXT(" between "), TEXT("tonight"), TEXT(" now "), TEXT(" now."),
			TEXT("noon"), TEXT("midnight"), TEXT("morning"), TEXT("daylight"), TEXT("dawn") })
			if (L.Contains(W)) return true;
		for (int32 I = 0; I + 4 < S.Len(); ++I)
			if (FChar::IsDigit(S[I]) && FChar::IsDigit(S[I + 1]) && S[I + 2] == TEXT(':') && FChar::IsDigit(S[I + 3]) && FChar::IsDigit(S[I + 4])) return true;
		return false;
	}
	// a task's sentences (and its clauses after a semicolon), a doctor's "Dr." not counted as an end
	TArray<FString> Sentences(const FString& Body)
	{
		TArray<FString> Out;
		FString Piece;
		for (int32 I = 0; I < Body.Len(); ++I)
		{
			const TCHAR Ch = Body[I];
			Piece.AppendChar(Ch);
			const bool bLast = I + 1 == Body.Len();
			if (!bLast && !((Ch == TEXT('.') || Ch == TEXT('!') || Ch == TEXT('?') || Ch == TEXT(';')) && Body[I + 1] == TEXT(' '))) continue;
			const FString Low = Piece.ToLower();
			if (!bLast && Ch == TEXT('.') && (Low.EndsWith(TEXT(" dr.")) || Low == TEXT("dr.") || Low.EndsWith(TEXT(" mr.")) || Low.EndsWith(TEXT(" st.")))) continue;
			FString S = Piece.TrimStartAndEnd();
			Piece.Reset();
			if (S.EndsWith(TEXT(";"))) { S.LeftChopInline(1); S += TEXT("."); }
			if (!S.IsEmpty()) Out.Add(S);
		}
		return Out;
	}
	// a short head in capitals before the words ("OUTSIDE: Get outside and look", "LAST NIGHT'S LIGHTS: GO AND LOOK AT ...")
	FString StripHeads(FString S)
	{
		for (int32 Guard = 0; Guard < 3; ++Guard)
		{
			const int32 Colon = S.Find(TEXT(": "));
			if (Colon <= 0 || Colon > 24) break;
			bool bCaps = true;
			for (int32 I = 0; I < Colon && bCaps; ++I)
			{
				const TCHAR Ch = S[I];
				bCaps = !FChar::IsLower(Ch) && (FChar::IsAlpha(Ch) || FChar::IsDigit(Ch) || Ch == TEXT(' ') || Ch == TEXT('-') || Ch == TEXT('\''));
			}
			if (!bCaps) break;
			S = S.Mid(Colon + 2).TrimStart();
		}
		return S;
	}
	// a room's sign or a screen's ("PHOTO LAB", "OPS", "TRACKING"), not the kind of row it is ("BEARING SLIP", "ERRAND")
	bool IsSign(const FString& Where)
	{
		const FString W = Where.TrimStartAndEnd();
		if (W.IsEmpty() || W.Len() > 20 || HasLower(W) || W.Contains(TEXT("/"))) return false;
		static const TSet<FString> Heads = { TEXT("BEARING SLIP"), TEXT("ARRAY BURST"), TEXT("WORTH A LOOK"), TEXT("REPORTED"), TEXT("DALE ASKED"), TEXT("ERRAND"), TEXT("NIGHT READ"),
			TEXT("STATION GOAL"), TEXT("CASE"), TEXT("FIELD TEST"), TEXT("ROUND"), TEXT("LEFT BEHIND"), TEXT("INSTRUMENT BOX"), TEXT("YOU"), TEXT("JOB CARDS"), TEXT("OUTSIDE"),
			TEXT("MAP"), TEXT("NIGHT LOG") };
		return !Heads.Contains(W) && !W.StartsWith(TEXT("UNKNOWN")) && !W.StartsWith(TEXT("FIRST SHIFT"));
	}
	// the row's window as a note's deadline: "until noon" is before noon, "01:45-02:15" between 01:45 and 02:15; "now" stays now
	FString Deadline(const FString& Span)
	{
		FString S = Span.TrimStartAndEnd();
		const int32 Paren = S.Find(TEXT(" ("));
		if (Paren > 0) S.LeftInline(Paren);
		const FString L = S.ToLower();
		if (L.IsEmpty() || L == TEXT("open") || L == TEXT("unknown")) return FString();
		if (L.StartsWith(TEXT("until "))) return TEXT("before ") + S.Mid(6);
		FString A, B;
		if (S.Split(TEXT("-"), &A, &B) && A.Len() == 5 && B.Len() == 5 && A[2] == TEXT(':') && B[2] == TEXT(':')) return TEXT("between ") + A + TEXT(" and ") + B;
		return S;
	}
	// the land's places with their own capitals again ("the windmill on the Baca lease"): the hand's case writes a line of capitals small
	FString Titled(FString S)
	{
		for (const FS47Places::FDef& D : FS47Places::Defs())
		{
			const FString T = D.Title;
			if (T.Len() < 6) continue;
			const int32 At = S.Find(T, ESearchCase::IgnoreCase);
			if (At == INDEX_NONE) continue;
			FString With = T;
			if (FChar::IsUpper(S[At])) With[0] = FChar::ToUpper(With[0]);
			S = S.Left(At) + With + S.Mid(At + T.Len());
		}
		return S;
	}
	// an instruction that goes out to a place it does not name, with the place in it: "Drive out to <place> and look", "Go and look at
	// <place>"; one that says "it" with the thing it means, named in the sentence before ("Check <the remote feeder> before noon.")
	FString Weave(const FString& Do, const FString& Place, const FString& Thing)
	{
		const FString Low = Do.ToLower();
		if (!Place.IsEmpty() && !Low.Contains(Place.Left(12).ToLower()))
		{
			for (const TCHAR* Out : { TEXT("drive out"), TEXT("go out"), TEXT("head out"), TEXT("walk out") })
			{
				const int32 N = FCString::Strlen(Out);
				const FString After = Low.Mid(N);
				if (Low.StartsWith(Out) && (After.StartsWith(TEXT(" and ")) || After.StartsWith(TEXT(",")) || After.StartsWith(TEXT(".")) || After.StartsWith(TEXT(" before ")) || After.StartsWith(TEXT(" to look"))))
					return Do.Left(N) + (FChar::IsDigit(Place[0]) ? TEXT(" ") : TEXT(" to ")) + Place + Do.Mid(N);
			}
			for (const TCHAR* Look : { TEXT("go and look"), TEXT("go and see"), TEXT("look again") })
			{
				const int32 N = FCString::Strlen(Look);
				if (Low.StartsWith(Look) && !Low.Mid(N).StartsWith(TEXT(" at "))) return Do.Left(N) + TEXT(" at ") + Place + Do.Mid(N);
			}
		}
		if (!Thing.IsEmpty())
			for (const TCHAR* Word : { TEXT(" it "), TEXT(" it."), TEXT(" it,") })
			{
				const int32 At = Do.Find(Word, ESearchCase::CaseSensitive);
				if (At != INDEX_NONE) return Do.Left(At) + TEXT(" ") + Thing + Do.Mid(At + 3);
			}
		return Do;
	}

	// ---------- the coffee ring, made once ----------
	// How dark the stain is at (U, V) in -1..1: a rim that wobbles and is heavier on one side, sharp outside and soft inside, a gap where
	// the cup was lifted unevenly, a faint wash inside and two drops flicked off it.
	float RingAlpha(float U, float V)
	{
		const float R = FMath::Sqrt(U * U + V * V);
		if (R > .985f) return 0.f;
		const float A = FMath::Atan2(V, U);
		const float R0 = RingAt + .018f * FMath::Sin(3.f * A + .7f) + .010f * FMath::Sin(7.f * A + 2.1f) + .005f * FMath::Sin(13.f * A + 4.f);
		const float W = .026f + .016f * (.5f + .5f * FMath::Sin(2.f * A + 1.3f));
		const float Heavy = .5f + .5f * (.5f + .5f * FMath::Sin(A - .9f));
		const float Off = FMath::Abs(FMath::Fmod(A + .8f + 3.f * PI, 2.f * PI) - PI); // how far round from the gap at -0.8
		const float Gap = FMath::Clamp((Off - .1f) / .35f, 0.f, 1.f);
		const float D = R - R0;
		const float Rim = (D > 0.f ? FMath::Exp(-FMath::Square(D / (W * .45f))) : FMath::Exp(-FMath::Square(D / W))) * Heavy * (.25f + .75f * Gap);
		const float Wash = R < R0 ? (.07f + .07f * R / R0) * (.75f + .25f * FMath::Sin(U * 9.f + V * 4.f) * FMath::Sin(V * 7.f - U * 5.f)) : 0.f;
		float Drop = 0.f;
		for (const FVector2f& C : { FVector2f(.74f, .52f), FVector2f(.80f, .40f) })
			Drop = FMath::Max(Drop, .8f * FMath::Clamp(1.f - FVector2f(U - C.X, V - C.Y).Size() / .022f, 0.f, 1.f));
		return FMath::Clamp(Rim + Wash + Drop, 0.f, 1.f);
	}
	UTexture2D* RingTexture()
	{
		static TWeakObjectPtr<UTexture2D> Made;
		if (Made.IsValid()) return Made.Get();
		constexpr int32 N = 256;
		TArray<FColor> Px;
		Px.SetNumUninitialized(N * N);
		for (int32 Y = 0; Y < N; ++Y)
			for (int32 X = 0; X < N; ++X)
				Px[Y * N + X] = FColor(255, 255, 255, uint8(FMath::Clamp(FMath::RoundToInt32(255.f * RingAlpha((X + .5f) / N * 2.f - 1.f, (Y + .5f) / N * 2.f - 1.f)), 0, 255)));
		UTexture2D* T = S47Image::FromPixels(Px, N, N); // (kept for the session there; none without a renderer, and the rings are left out)
		Made = T;
		return T;
	}

	// ---------- pencil strokes, as Slate splines ----------
	void Curve(FSlateWindowElementList& Out, int32 Layer, const FPaintGeometry& Pg, const FVector2f& A, const FVector2f& B, const FVector2f& C, const FVector2f& D, const FLinearColor& Ink, float Th)
	{
		FSlateDrawElement::MakeCubicBezierSpline(Out, Layer, Pg, A, B, C, D, Th, ESlateDrawEffect::None, Ink);
	}
	// a nearly straight stroke, bowed a little to one side (Bend in local units)
	void Stroke(FSlateWindowElementList& Out, int32 Layer, const FPaintGeometry& Pg, const FVector2f& A, const FVector2f& B, float Bend, const FLinearColor& Ink, float Th)
	{
		const FVector2f D = B - A;
		const FVector2f N = FVector2f(-D.Y, D.X).GetSafeNormal();
		Curve(Out, Layer, Pg, A, A + D / 3.f + N * Bend, A + D * (2.f / 3.f) - N * (Bend * .6f), B, Ink, Th);
	}
	FVector2f Turn(const FVector2f& V, float Rot) { const float Cr = FMath::Cos(Rot), Sr = FMath::Sin(Rot); return FVector2f(V.X * Cr - V.Y * Sr, V.X * Sr + V.Y * Cr); }
	// a piece of an ellipse (at most a quarter), the radius going from F0 to F1 times along it
	void Arc(FSlateWindowElementList& Out, int32 Layer, const FPaintGeometry& Pg, const FVector2f& C, float Rx, float Ry, float Rot, float A0, float A1, float F0, float F1, const FLinearColor& Ink, float Th)
	{
		const float K = 4.f / 3.f * FMath::Tan((A1 - A0) / 4.f);
		const FVector2f P0 = C + Turn(FVector2f(Rx * F0 * FMath::Cos(A0), Ry * F0 * FMath::Sin(A0)), Rot);
		const FVector2f P3 = C + Turn(FVector2f(Rx * F1 * FMath::Cos(A1), Ry * F1 * FMath::Sin(A1)), Rot);
		const FVector2f T0 = Turn(FVector2f(-Rx * F0 * FMath::Sin(A0), Ry * F0 * FMath::Cos(A0)), Rot);
		const FVector2f T1 = Turn(FVector2f(-Rx * F1 * FMath::Sin(A1), Ry * F1 * FMath::Cos(A1)), Rot);
		Curve(Out, Layer, Pg, P0, P0 + T0 * K, P3 - T1 * K, P3, Ink, Th);
	}
	// the pencil going round Turns times from Start, the loop opening by Grow on the way so that its ends do not meet
	void Loop(FSlateWindowElementList& Out, int32 Layer, const FPaintGeometry& Pg, const FVector2f& C, float Rx, float Ry, float Rot, float Turns, float Start, float Grow, const FLinearColor& Ink, float Th)
	{
		const float Total = Turns * 2.f * PI;
		const int32 Pieces = FMath::Max(1, FMath::CeilToInt32(Total / (.5f * PI)));
		for (int32 I = 0; I < Pieces; ++I)
			Arc(Out, Layer, Pg, C, Rx, Ry, Rot, Start + Total * I / Pieces, Start + Total * (I + 1) / Pieces, 1.f + Grow * I / Pieces, 1.f + Grow * (I + 1) / Pieces, Ink, Th);
	}
	// a doodle of what came (FMark::Kind) in the box at Origin, Size big (local units)
	void Doodle(FSlateWindowElementList& Out, int32 Layer, const FPaintGeometry& Pg, int32 Kind, const FVector2f& Origin, const FVector2f& Size, const FLinearColor& Lead, const FLinearColor& Soft, float Th)
	{
		const auto B = [&](float X, float Y) { return Origin + FVector2f(X * Size.X, Y * Size.Y); };
		const float Small = FMath::Min(Size.X, Size.Y);
		switch (Kind)
		{
		case 0: // a figure, tall and thin, the arms too long; gone over twice
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				const FVector2f O(Pass * .9f, Pass * -.6f);
				const FLinearColor& Ink = Pass ? Soft : Lead;
				Loop(Out, Layer, Pg, B(.5f, .13f) + O, .11f * Size.X, .07f * Size.Y, 0.f, 1.1f, -1.6f, .08f, Ink, Th);
				Stroke(Out, Layer, Pg, B(.5f, .21f) + O, B(.49f, .62f) + O, .6f, Ink, Th);
				Stroke(Out, Layer, Pg, B(.5f, .3f) + O, B(.2f, .66f) + O, -.8f, Ink, Th);
				Stroke(Out, Layer, Pg, B(.5f, .3f) + O, B(.8f, .66f) + O, .8f, Ink, Th);
				Stroke(Out, Layer, Pg, B(.49f, .62f) + O, B(.38f, .97f) + O, .5f, Ink, Th);
				Stroke(Out, Layer, Pg, B(.49f, .62f) + O, B(.6f, .97f) + O, -.5f, Ink, Th);
			}
			break;
		case 1: // a point of light low over the ground, and its rays
		{
			const FVector2f Cn = B(.5f, .34f);
			const float R = .1f * Size.X;
			Loop(Out, Layer, Pg, Cn, R, R, 0.f, 1.3f, .4f, .1f, Lead, Th);
			for (int32 I = 0; I < 8; ++I)
			{
				const float A = 2.f * PI * I / 8.f + .2f;
				const FVector2f Dir(FMath::Cos(A), FMath::Sin(A));
				Stroke(Out, Layer, Pg, Cn + Dir * (R * 1.9f), Cn + Dir * (R * ((I % 2) ? 3.2f : 4.f)), .3f, Soft, Th);
			}
			Stroke(Out, Layer, Pg, B(.04f, .9f), B(.96f, .88f), 1.f, Lead, Th);
			break;
		}
		case 2: // a sound: a mark and three arcs off it
		{
			const FVector2f Cn = B(.16f, .5f);
			Loop(Out, Layer, Pg, Cn, .04f * Size.X, .04f * Size.X, 0.f, 1.f, 0.f, 0.f, Lead, Th);
			for (int32 K = 1; K <= 3; ++K)
			{
				const float R = K * .27f * Size.X;
				const FLinearColor& Ink = K == 3 ? Soft : Lead;
				Arc(Out, Layer, Pg, Cn, R, R, 0.f, -.9f, 0.f, 1.f, 1.02f, Ink, Th);
				Arc(Out, Layer, Pg, Cn, R, R, 0.f, 0.f, .9f, 1.02f, 1.04f, Ink, Th);
			}
			break;
		}
		case 3: // time gone: a clock face and its hands
		{
			const FVector2f Cn = B(.5f, .5f);
			const float R = .44f * Small;
			Loop(Out, Layer, Pg, Cn, R, R, 0.f, 1.08f, -1.7f, .05f, Lead, Th);
			Stroke(Out, Layer, Pg, Cn, Cn + FVector2f(0.f, -.72f * R), .2f, Lead, Th);
			Stroke(Out, Layer, Pg, Cn, Cn + FVector2f(.5f * R, .3f * R), -.2f, Lead, Th);
			for (int32 T = 0; T < 4; ++T)
			{
				const FVector2f Dir(FMath::Cos(.5f * PI * T), FMath::Sin(.5f * PI * T));
				Stroke(Out, Layer, Pg, Cn + Dir * (R * .8f), Cn + Dir * (R * .95f), 0.f, Soft, Th);
			}
			break;
		}
		case 5: // HIVE-MARK2-20261203: the indent, pressed through from a page above: four dents seen only by their faint shadow
		case 6: // ... and the mark pencilled hard in the margin, mirrored (the fourth first)
		{
			FVector2D Pts[4]; int32 N = 0;
			S47HiveMark::Points(Kind == 5 ? S47HiveMark::EStage::Fourth : S47HiveMark::EStage::FourthFirst, Pts, N);
			const float R = .045f * Size.X;
			for (int32 I = 0; I < N; ++I)
			{
				const FVector2f Dot = B(float((Pts[I].X + .8) / 3.6), float(.4 - Pts[I].Y * .5));
				if (Kind == 5)
				{
					Loop(Out, Layer, Pg, Dot + FVector2f(.8f, .8f), R, R, 0.f, 1.f, 0.f, 0.f, FLinearColor(1.f, 1.f, 1.f, .14f), Th);
					Loop(Out, Layer, Pg, Dot, R, R, 0.f, 1.f, 0.f, 0.f, FLinearColor(0.f, 0.f, 0.f, .08f), Th);
				}
				else
				{
					Loop(Out, Layer, Pg, Dot, R, R, 0.f, 1.3f, .4f, .05f, Lead, Th * 1.4f);
					Loop(Out, Layer, Pg, Dot, R * .45f, R * .45f, 0.f, 1.f, 1.f, 0.f, Lead, Th * 1.4f);
				}
			}
			break;
		}
		default: // a spiral scrawled round and round, twice
		{
			const FVector2f Cn = B(.5f, .5f);
			const float R = .46f * Small;
			Loop(Out, Layer, Pg, Cn, R * .12f, R * .12f, 0.f, 2.75f, 0.f, 7.f, Lead, Th);
			Loop(Out, Layer, Pg, Cn + FVector2f(.8f, .5f), R * .14f, R * .14f, 0.f, 2.5f, 1.f, 5.5f, Soft, Th);
			break;
		}
		}
	}

	// The stains and the margin's pencil of one page (a page's mockup pixels; OriginX: where this widget's left edge is in them).
	class SS47NbStains : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47NbStains) : _bLeft(true), _OriginX(0.f) {}
			SLATE_ARGUMENT(TSharedPtr<const S47NbUnease::FLook>, Look)
			SLATE_ARGUMENT(bool, bLeft)
			SLATE_ARGUMENT(float, OriginX)
		SLATE_END_ARGS()
		void Construct(const FArguments& A)
		{
			Look = A._Look; bLeft = A._bLeft; OriginX = A._OriginX;
			SetClipping(EWidgetClipping::ClipToBounds); // (a ring that runs off the page stops at its edge)
			if (Look.IsValid() && Look->Rings.ContainsByPredicate([this](const S47NbUnease::FRing& R) { return R.bLeft == bLeft; }))
				if (UTexture2D* T = RingTexture())
				{
					Ring.SetResourceObject(T);
					Ring.ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
					Ring.DrawAs = ESlateBrushDrawType::Image;
					bRing = true;
				}
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(8, 8); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			if (!Look.IsValid()) return Layer;
			const float U = S47Game::U;
			const FLinearColor Coffee = S47Game::C(0x6b4321);
			if (Look->Vignette > 0.f)
			{
				// the dark edge: the page's outer side, its top and its foot (not the spine), as a few nested bands (no allocation)
				const FVector2f Sz = FVector2f(G.GetLocalSize());
				const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
				const FLinearColor Dark = S47Game::C(0x140c04);
				constexpr int32 Bands = 8;
				const float Depth = 78.f * U, MostA = .30f * Look->Vignette / Bands;
				for (int32 B = 0; B < Bands; ++B)
				{
					const float D = Depth * float(Bands - B) / float(Bands);
					const FLinearColor Col = Dark.CopyWithNewOpacity(MostA);
					FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(Sz.X, D), FSlateLayoutTransform(FVector2f(0.f, 0.f))), White, ESlateDrawEffect::None, Col);
					FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(Sz.X, D), FSlateLayoutTransform(FVector2f(0.f, Sz.Y - D))), White, ESlateDrawEffect::None, Col);
					FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(D, Sz.Y), FSlateLayoutTransform(FVector2f(bLeft ? 0.f : Sz.X - D, 0.f))), White, ESlateDrawEffect::None, Col);
				}
			}
			if (bRing)
				for (const S47NbUnease::FRing& R : Look->Rings)
				{
					if (R.bLeft != bLeft) continue;
					const float D = 2.f * R.Radius / RingAt * U;
					const FVector2f Corner((R.At.X - OriginX) * U - D * .5f, R.At.Y * U - D * .5f);
					FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(D, D), FSlateLayoutTransform(Corner), FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(R.Deg))), FVector2f(.5f, .5f)),
						&Ring, ESlateDrawEffect::None, Coffee.CopyWithNewOpacity(R.Alpha));
				}
			// N-73: a drop of blood, rust brown, never bright: three squares turned 0, 30 and 60 degrees make a round blot
			for (const S47NbUnease::FDrop& Dr : Look->Drops)
			{
				if (Dr.bLeft != bLeft) continue;
				const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
				const float D = Dr.Size * .78f * U;
				const FVector2f Corner((Dr.At.X - OriginX) * U - D * .5f, Dr.At.Y * U - D * .5f);
				for (int32 K = 0; K < 3; ++K)
					FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(D, D), FSlateLayoutTransform(Corner), FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(30.f * K))), FVector2f(.5f, .5f)),
						White, ESlateDrawEffect::None, S47Game::C(0x5a2a1c).CopyWithNewOpacity(Dr.Alpha * .55f));
			}
			const FPaintGeometry Pg = G.ToPaintGeometry();
			const FLinearColor Lead = S47Game::C(0x3a3a40, .78f), Soft = S47Game::C(0x3a3a40, .45f);
			const float Th = FMath::Max(1.f, 1.3f * U);
			const auto At = [&](const FVector2f& Mock) { return FVector2f((Mock.X - OriginX) * U, Mock.Y * U); };
			for (const S47NbUnease::FMark& M : Look->Marks)
			{
				if (M.bLeft != bLeft) continue;
				if (!M.Hour.IsEmpty())
				{
					// the hour circled hard: round once and a bit, then once more a little wider and lighter
					const float Rot = FMath::DegreesToRadians(M.Deg);
					Loop(Out, Layer + 1, Pg, At(M.HourAt), 31.f * U, 16.f * U, Rot, 1.2f, -2.2f, .06f, Lead, Th);
					Loop(Out, Layer + 1, Pg, At(M.HourAt), 33.f * U, 18.f * U, Rot, 1.05f, -1.4f, .05f, Soft, Th * .8f);
				}
				if (M.Kind >= 0) Doodle(Out, Layer + 1, Pg, M.Kind, At(M.DoodleAt), M.DoodleSize * U, Lead, Soft, Th);
			}
			return Layer + 2;
		}
	private:
		TSharedPtr<const S47NbUnease::FLook> Look;
		bool bLeft = true, bRing = false;
		float OriginX = 0.f;
		FSlateBrush Ring;
	};

	// A word struck out by hand (Kind 0: two strokes across it, one back), or the note's double underline in red pencil (Kind 1).
	class SS47NbScratch : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47NbScratch) : _Seed(0), _Ink(FLinearColor::Black), _Kind(0) {}
			SLATE_ARGUMENT(uint32, Seed)
			SLATE_ARGUMENT(FLinearColor, Ink)
			SLATE_ARGUMENT(int32, Kind)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Seed = A._Seed; Ink = A._Ink; Kind = A._Kind; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(4, 4); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f S = FVector2f(G.GetLocalSize());
			const FPaintGeometry Pg = G.ToPaintGeometry();
			const float U = S47Game::U;
			if (Kind == 0)
			{
				// across at about the middle of the letters, then back a little lower, each a hair past the word's ends
				const float Y0 = S.Y * (.5f + .06f * (Unit(Seed, 1) - .5f)), Y1 = S.Y * (.62f + .06f * (Unit(Seed, 2) - .5f));
				const float Th = FMath::Max(1.f, 1.6f * U);
				Curve(Out, Layer, Pg, FVector2f(-.06f * S.X, Y0 + .04f * S.Y), FVector2f(.3f * S.X, Y0 - .05f * S.Y), FVector2f(.7f * S.X, Y0 + .05f * S.Y), FVector2f(1.06f * S.X, Y0 - .04f * S.Y), Ink, Th);
				Curve(Out, Layer, Pg, FVector2f(1.04f * S.X, Y0 - .02f * S.Y), FVector2f(.7f * S.X, Y1 + .03f * S.Y), FVector2f(.3f * S.X, Y1 - .04f * S.Y), FVector2f(-.03f * S.X, Y1 + .02f * S.Y), Ink, Th * .85f);
				return Layer + 1;
			}
			// two strokes of red pencil about as long as the words over them, the second a little short of the first and starting after it
			const float L0 = S.X * (.9f + .1f * Unit(Seed, 3)), L1 = L0 * (.8f + .12f * Unit(Seed, 4)), X1 = S.X * (.02f + .04f * Unit(Seed, 5));
			const float Y0 = S.Y * .3f, Y1 = S.Y * .78f;
			Curve(Out, Layer, Pg, FVector2f(0.f, Y0 + 1.f), FVector2f(L0 * .35f, Y0 - 1.5f), FVector2f(L0 * .7f, Y0 + 1.f), FVector2f(L0, Y0 - 1.2f), Ink, FMath::Max(1.f, 1.9f * U));
			Curve(Out, Layer, Pg, FVector2f(X1, Y1), FVector2f(X1 + L1 * .3f, Y1 - 1.f), FVector2f(X1 + L1 * .65f, Y1 + 1.2f), FVector2f(X1 + L1, Y1 - .8f), Ink.CopyWithNewOpacity(Ink.A * .85f), FMath::Max(1.f, 1.5f * U));
			return Layer + 1;
		}
	private:
		uint32 Seed = 0;
		FLinearColor Ink = FLinearColor::Black;
		int32 Kind = 0;
	};
} } // S47NbUnease::Local

// (inside the namespace, with Local's names found there first: a unity build's other files have helpers of their own at file scope)
namespace S47NbUnease
{
using namespace Local;


bool DoThisOn() { return Local::CVarNbDoThis.GetValueOnGameThread() != 0; }
bool UneaseOn() { return Local::CVarNbUnease.GetValueOnGameThread() != 0; }

FString DoThisLine(const FS47NbNowLine& N)
{
	const FString Source = (N.Why.IsEmpty() ? N.Text : N.Why).TrimStartAndEnd();
	if (Source.IsEmpty() && N.What.IsEmpty()) return FString();
	// the task's own words after their head ("BEARING SLIP / ...", "PHOTO LAB: ..."), in the hand's case
	const FString Card = S47HudGauges::CardLine(Source, 1000);
	FString Head, Body;
	if (!Card.Split(TEXT(" // "), &Head, &Body)) Body = Card;
	Body = S47HudGauges::Handwritten(StripHeads(Body.TrimStartAndEnd()), false);
	const TArray<FString> Said = Sentences(Body);
	// the instruction: the first sentence that says what to do, or what follows the colon in one ("The bearing points at X: go and look")
	FString Do, Before;
	int32 DoAt = INDEX_NONE;
	for (int32 I = 0; I < Said.Num() && DoAt == INDEX_NONE; ++I)
	{
		FString L, R;
		if (Imperative(Said[I])) { Do = Said[I]; DoAt = I; }
		else if (Said[I].Split(TEXT(": "), &L, &R) && Imperative(R)) { Do = UpperFirst(R.TrimStart()); Before = L; DoAt = I; }
	}
	bool bOrder = DoAt != INDEX_NONE; // an instruction (its deadline written "before ..."), not how things stand
	if (!bOrder)
	{
		// no instruction in the words: what the row says; a thing named alone is a thing to go and look at
		FString What = S47HudGauges::Handwritten(StripHeads(N.What.TrimStartAndEnd()), false);
		if (What.IsEmpty() && Said.Num()) What = Said[0];
		if (What.IsEmpty()) return FString();
		if ((What.StartsWith(TEXT("The ")) || What.StartsWith(TEXT("A "))) && !NamesState(What)) { Do = TEXT("Go and look at ") + LowerFirst(NoStop(CutClause(What))) + TEXT("."); bOrder = true; }
		else Do = What;
	}
	else
	{
		// where it goes: NOW's WHERE when it is words (a bearing slip's circle, S47TonightNote::PlaceText), or the place the row's other
		// words name (": the windmill on the Baca lease, marked on your map"), or the one before the instruction's colon ("points at X")
		FString Place = HasLower(N.Where) ? N.Where.TrimStartAndEnd() : FString();
		FString Thing;
		for (int32 I = 0; I < Said.Num(); ++I)
		{
			if (I == DoAt) continue;
			const int32 Mark = Said[I].Find(TEXT(", marked on your map"));
			if (Place.IsEmpty() && Mark > 0)
			{
				const FString Lead = Said[I].Left(Mark);
				const int32 Colon = Lead.Find(TEXT(": "), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
				if (Colon != INDEX_NONE) Place = Lead.Mid(Colon + 2).TrimStartAndEnd();
			}
			if (Thing.IsEmpty() && I < DoAt && (Said[I].StartsWith(TEXT("The ")) || Said[I].StartsWith(TEXT("A "))) && !NamesState(Said[I])) Thing = LowerFirst(NoStop(CutClause(Said[I])));
		}
		if (Place.IsEmpty() && !Before.IsEmpty())
		{
			const int32 AtWord = Before.Find(TEXT(" at "), ESearchCase::IgnoreCase, ESearchDir::FromEnd);
			if (AtWord != INDEX_NONE) Place = Before.Mid(AtWord + 4).TrimStartAndEnd();
		}
		Do = Weave(Do, LowerFirst(Place), Thing);
	}
	// a room's sign before an instruction that does not say it ("Photo lab: develop ...")
	if (IsSign(N.Where) && !Do.ToLower().Contains(N.Where.TrimStartAndEnd().ToLower()))
		Do = S47HudGauges::Handwritten(N.Where.TrimStartAndEnd(), false) + TEXT(": ") + LowerFirst(Do);
	// the row's window as its deadline, when the words do not say when already (TagText: "GIVER / window / worth")
	FString Span;
	{
		TArray<FString> Parts;
		N.Tag.ParseIntoArray(Parts, TEXT(" / "));
		if (Parts.Num() >= 3) Span = Parts[1].TrimStartAndEnd();
	}
	if (Span.IsEmpty()) Span = N.When.TrimStartAndEnd();
	const FString By = Deadline(Span);
	if (!By.IsEmpty() && !SaysWhen(Do))
	{
		const FString Bare = NoStop(Do);
		int32 Comma = INDEX_NONE;
		const bool bClause = (Comma = Bare.Find(TEXT(", "), ESearchCase::CaseSensitive, ESearchDir::FromEnd)) != INDEX_NONE && Comma > Bare.Len() / 2;
		if (By == TEXT("now")) Do = WithStop(Do) + TEXT(" Now.");
		else if (!bOrder) Do = Bare + TEXT(", ") + (Span.StartsWith(TEXT("until ")) || Span.StartsWith(TEXT("by ")) || Span.StartsWith(TEXT("around ")) || Span.StartsWith(TEXT("before ")) ? Span : By) + TEXT(".");
		else Do = Bare + (bClause ? TEXT(", ") : TEXT(" ")) + By + TEXT(".");
	}
	Do = UpperFirst(Titled(WithStop(Do.TrimStartAndEnd())));
	if (Do.Len() > 150)
	{
		FString Cut = Do.Left(147);
		int32 Space = INDEX_NONE;
		if (Cut.FindLastChar(TEXT(' '), Space) && Space > 60) Cut.LeftInline(Space);
		Do = NoStop(Cut) + TEXT("...");
	}
	return Do;
}

int32 StageOf(int32 ShiftDay)
{
	if (ShiftDay <= 0) return 0;
	return FMath::Clamp((ShiftDay - 1) / 7, 0, 3);
}

FString ScareKind(const FString& Kind, const FString& Text)
{
	if (Text.Contains(TEXT("not accounted for"))) return TEXT("time");
	if (Kind == TEXT("figure") || Kind == TEXT("lights") || Kind == TEXT("sounds")) return Kind;
	return FString();
}

void AddHiveMark(FLook& L, const FS47NbExtras& X);
FLook MakeWorn(const FS47NbExtras& X);
FLook Make(const FS47NbExtras& X)
{
	FLook L = MakeWorn(X);
	if (X.bFreeform && UneaseOn()) AddHiveMark(L, X);
	return L;
}
FLook MakeWorn(const FS47NbExtras& X)
{
	if (!X.bFreeform || !UneaseOn()) return FLook();
	int32 Day = X.UneaseDay;
	const int32 Night = X.UneaseNight > 0 ? X.UneaseNight : FMath::Max(1, X.UneaseDay);
	const int32 Week = CVarNbUneaseWeek.GetValueOnGameThread();
	if (Week >= 1) Day = (FMath::Min(Week, 4) - 1) * 7 + 1;
	const int32 Fake = CVarNbUneaseScares.GetValueOnGameThread();
	if (Fake < 0) return Make(Day, Night, X.UneaseSeed, X.Scares, X.BleedNights);
	// made-up scares for pictures: tonight at 02:14, 23:48, 03:31 and 01:05 (the shift's clock: 26.23 is 02:14 after midnight)
	static const TCHAR* const Kinds[] = { TEXT("figure"), TEXT("lights"), TEXT("sounds"), TEXT("time") };
	static const double Hours[] = { 26. + 14. / 60., 23. + 48. / 60., 27. + 31. / 60., 25. + 5. / 60. };
	TArray<FS47NbScare> Made;
	for (int32 I = 0; I < FMath::Min(Fake, 4); ++I) { FS47NbScare S; S.Night = Night; S.Clock = (Night - 1) * 86400. + Hours[I] * 3600.; S.Kind = Kinds[I]; Made.Add(S); }
	return Make(Day, Night, X.UneaseSeed, Made, X.BleedNights);
}

// HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md 2.4 F): the book carries the Hive's mark by the week, never explained:
// week 2 after time not accounted for (a taking, a gap) an indent on the right page, pressed through from a sheet above, so faint it is
// seen only as a shadow; week 3, after a night with something of theirs, the mark pencilled hard in the left margin of the player's own
// pages, mirrored. Week 4 is the map's (S47HiveMarkWorld). Nothing in week 1 or at the end.
void AddHiveMark(FLook& L, const FS47NbExtras& X)
{
	if (!S47HiveMark::WorldOn()) return;
	const int32 Night = X.UneaseNight > 0 ? X.UneaseNight : X.UneaseDay;
	const S47HiveMark::ENote Form = S47HiveMark::NoteForm(S47HiveMark::StageFor(Night));
	if (Form != S47HiveMark::ENote::Indent && Form != S47HiveMark::ENote::Margin) return;
	bool bAct = false;
	for (const FS47NbScare& Sc : X.Scares)
		if (Sc.Night <= Night && Sc.Night >= Night - 1 && (Form == S47HiveMark::ENote::Margin ? !Sc.Kind.IsEmpty() : Sc.Kind == TEXT("time"))) { bAct = true; break; }
	const S47HiveMark::FMark Mk = S47HiveMark::ForAct(S47HiveMark::EChannel::Notebook, Night, int32(X.UneaseSeed), bAct);
	if (!Mk.bShow) return;
	FMark Pressed;
	Pressed.Hour.Reset();
	if (Form == S47HiveMark::ENote::Indent) { Pressed.bLeft = false; Pressed.Kind = 5; Pressed.DoodleAt = FVector2f(330.f, 590.f); Pressed.DoodleSize = FVector2f(170.f, 80.f); }
	else { Pressed.bLeft = true; Pressed.Kind = 6; Pressed.DoodleAt = FVector2f(4.f, 640.f); Pressed.DoodleSize = FVector2f(58.f, 34.f); }
	L.Marks.Add(Pressed);
	S47HiveMark::NoteShown(S47HiveMark::EChannel::Notebook, Night);
}

FLook Make(int32 ShiftDay, int32 NightNow, uint32 Seed, const TArray<FS47NbScare>& Scares, const TArray<int32>& BleedNights)
{
	FLook L;
	L.Seed = Seed;
	L.Stage = StageOf(ShiftDay);
	static const float Shakes[4] = { 0.f, .35f, .65f, 1.f };
	L.Shake = Shakes[L.Stage];
	L.Struck = L.Stage;
	// NOTEBOOK-2-20261123: the dark edge from week 3 (stage 2), half then full
	L.Vignette = (CVarNbVignette.GetValueOnGameThread() != 0 && L.Stage >= 2) ? (L.Stage >= 3 ? 1.f : .5f) : 0.f;
	// a ring a week from week 2, each where it fell: ring I is chosen from the seed and I alone, so last week's stays put. The spots lie
	// towards the pages' edges and corners, the rings running off them, under the words.
	static const FRing Spots[6] = {
		{ true, FVector2f(500.f, 610.f), 112.f, 0.f, .2f }, { false, FVector2f(150.f, 560.f), 104.f, 0.f, .2f }, { true, FVector2f(110.f, 150.f), 98.f, 0.f, .2f },
		{ false, FVector2f(500.f, 170.f), 108.f, 0.f, .2f }, { true, FVector2f(560.f, 330.f), 106.f, 0.f, .2f }, { false, FVector2f(330.f, 690.f), 100.f, 0.f, .2f } };
	const int32 Start = int32(Mix(Seed ^ 0x51u) % 6u), Step = (Mix(Seed ^ 0xa7u) & 1u) ? 1 : 5;
	for (int32 I = 0; I < L.Stage; ++I)
	{
		FRing R = Spots[(Start + I * Step) % 6];
		R.At += FVector2f((Unit(Seed, 10 + I) - .5f) * 48.f, (Unit(Seed, 20 + I) - .5f) * 48.f);
		R.Radius += (Unit(Seed, 30 + I) - .5f) * 16.f;
		R.Deg = 360.f * Unit(Seed, 40 + I);
		R.Alpha = .15f + .06f * Unit(Seed, 50 + I);
		L.Rings.Add(R);
	}
	// the scares of tonight and last night, newest first, one to a minute
	TArray<FS47NbScare> Met;
	for (const FS47NbScare& S : Scares)
		if (!S.Kind.IsEmpty() && S.Night <= NightNow && S.Night >= NightNow - 1 && !Met.ContainsByPredicate([&S](const FS47NbScare& O) { return FMath::Abs(O.Clock - S.Clock) < 60.; }))
			Met.Add(S);
	Met.Sort([](const FS47NbScare& A, const FS47NbScare& B) { return A.Clock > B.Clock; });
	for (int32 I = 0; I < Met.Num() && I < 4; ++I)
	{
		const FString& K = Met[I].Kind;
		const uint32 S = Seed ^ Mix(uint32(int64(Met[I].Clock / 60.)));
		FMark M;
		M.Kind = K == TEXT("figure") ? 0 : K == TEXT("lights") ? 1 : K == TEXT("sounds") ? 2 : K == TEXT("time") ? 3 : 4;
		M.Hour = S47TonightNote::HourMinute(Met[I].Clock);
		M.Deg = (Unit(S, 1) - .5f) * 14.f;
		if (I == 0) { const float Y = 200.f + 120.f * Unit(S, 2); M.HourAt = FVector2f(30.f, Y); M.DoodleAt = FVector2f(7.f, Y + 26.f); }      // the left page's margin
		else if (I == 1) { const float Xr = 400.f + 80.f * Unit(S, 2); M.bLeft = false; M.HourAt = FVector2f(Xr, 24.f); M.DoodleAt = FVector2f(Xr - 76.f, 4.f); M.DoodleSize = FVector2f(32.f, 40.f); } // the right page's top
		else if (I == 2) { const float Y = 470.f + 90.f * Unit(S, 2); M.HourAt = FVector2f(30.f, Y); M.DoodleAt = FVector2f(7.f, Y + 26.f); } // lower in the margin
		else { M.Hour.Reset(); M.Kind = 4; M.DoodleAt = FVector2f(9.f, 96.f); M.DoodleSize = FVector2f(40.f, 40.f); } // more than three: a spiral scrawled at the top
		L.Marks.Add(M);
	}
	// N-73: the nights the nose bled again (tonight's and last night's): 3 to 6 small rust drops at one place on one page, in a margin or at
	// the foot like the rings, never over the words; the same ones each time the book opens (chosen from the seed and the night alone).
	TArray<int32> Done;
	for (const int32 Bn : BleedNights)
	{
		if (!S47Nosebleed::Shown(Bn, NightNow) || Done.Contains(Bn)) continue;
		Done.Add(Bn);
		const uint32 S = Seed ^ Mix(uint32(Bn) * 7919u + 13u);
		const FBleedSpot& Sp = BleedSpots[Mix(S ^ 0x3bu) % 3u];
		const int32 N = 3 + int32(Mix(S ^ 0x71u) % 4u);
		for (int32 I = 0; I < N; ++I)
		{
			FDrop D;
			D.bLeft = Sp.bLeft;
			D.At = FVector2f(Sp.X + (Unit(S, 100 + I) - .5f) * 2.f * Sp.Wx, Sp.Y + (Unit(S, 200 + I) - .5f) * 2.f * Sp.Wy);
			D.Size = 6.f + 8.f * Unit(S, 300 + I) * Unit(S, 400 + I) + (I == 0 ? 2.f : 0.f);
			D.Size = FMath::Clamp(D.Size, 6.f, 14.f);
			D.Alpha = .35f + .15f * Unit(S, 500 + I);
			L.Drops.Add(D);
		}
	}
	return L;
}

void ShakeOf(float Shake, const FString& Words, float& OutDeg, float& OutSlant)
{
	OutDeg = OutSlant = 0.f;
	const float S = FMath::Clamp(Shake, 0.f, 1.f);
	if (S <= 0.f || Words.IsEmpty()) return;
	const uint32 H = GetTypeHash(Words);
	// each line at least a third of the way to the most, one way or the other, so the hand is seen to waver
	const auto Some = [](float Unit01) { const float V = Unit01 * 2.f - 1.f; return FMath::Sign(V) * (.35f + .65f * FMath::Abs(V)); };
	OutDeg = Some(Unit(H, 1)) * MostTilt * S;
	OutSlant = Some(Unit(H, 2)) * MostSlant * S;
}

FSlateRenderTransform ShakeOf(float Shake, const FString& Words)
{
	float Deg = 0.f, Slant = 0.f;
	ShakeOf(Shake, Words, Deg, Slant);
	if (Deg == 0.f && Slant == 0.f) return FSlateRenderTransform();
	return FSlateRenderTransform(FShear2D(Slant, 0.f)).Concatenate(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Deg))));
}

FString FalseStart(const FString& Line)
{
	const FString T = Line.TrimStart();
	int32 N = 0;
	while (N < T.Len() && FChar::IsAlpha(T[N])) ++N;
	if (N < 4) return FString();
	return T.Left(FMath::Clamp(FMath::RoundToInt32(N * .55f), 2, N - 2));
}

TArray<int32> StruckRows(const FLook& Look, const TArray<FString>& Keys)
{
	TArray<int32> Order;
	for (int32 I = 0; I < Keys.Num(); ++I) Order.Add(I);
	TArray<float> Rank;
	for (const FString& K : Keys) Rank.Add(Unit(Look.Seed ^ 0x5bd1e995u, GetTypeHash(K)));
	Order.Sort([&Rank](int32 A, int32 B) { return Rank[A] != Rank[B] ? Rank[A] < Rank[B] : A < B; });
	Order.SetNum(FMath::Min(Order.Num(), FMath::Max(0, Look.Struck)));
	Order.Sort();
	return Order;
}

TSharedRef<SWidget> PageLayer(const TSharedPtr<const FLook>& Look, bool bLeft, float SpineInset)
{
	if (!Look.IsValid()) return SNullWidget::NullWidget;
	const bool bRings = Look->Rings.ContainsByPredicate([bLeft](const FRing& R) { return R.bLeft == bLeft; });
	const bool bMarks = Look->Marks.ContainsByPredicate([bLeft](const FMark& M) { return M.bLeft == bLeft; });
	const bool bDrops = Look->Drops.ContainsByPredicate([bLeft](const FDrop& D) { return D.bLeft == bLeft; });
	if (!bRings && !bMarks && !bDrops && Look->Vignette <= 0.f) return SNullWidget::NullWidget;
	const float In = FMath::Max(0.f, SpineInset);
	TSharedRef<SCanvas> Hours = SNew(SCanvas);
	for (const FMark& M : Look->Marks)
	{
		if (M.bLeft != bLeft || M.Hour.IsEmpty()) continue;
		Hours->AddSlot().Position(S47Game::P2(M.HourAt.X, M.HourAt.Y)).Size(S47Game::P2(64, 34)).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(M.Hour)).Font(S47Game::Hand(26)).ColorAndOpacity(S47Game::C(0x3a3a40, .82f))
				.RenderTransformPivot(FVector2D(.5f, .5f)).RenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(M.Deg))))
			]
		];
	}
	return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
		+ SOverlay::Slot().Padding(bLeft ? FMargin(0, 0, S47Game::P(In), 0) : FMargin(S47Game::P(In), 0, 0, 0))[SNew(SS47NbStains).Look(Look).bLeft(bLeft).OriginX(bLeft ? 0.f : In)]
		+ SOverlay::Slot()[Hours];
}

TSharedRef<SWidget> StruckWord(const FString& Word, const FSlateFontInfo& Font, const FLinearColor& Ink, uint32 Seed, float LineHeight)
{
	return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
		+ SOverlay::Slot()[SNew(STextBlock).Text(FText::FromString(Word)).Font(Font).LineHeightPercentage(LineHeight).ColorAndOpacity(Ink.CopyWithNewOpacity(Ink.A * .6f))]
		+ SOverlay::Slot()[SNew(SS47NbScratch).Seed(Seed).Ink(Ink.CopyWithNewOpacity(Ink.A * .85f)).Kind(0)];
}

TSharedRef<SWidget> Underline(uint32 Seed, const FLinearColor& Ink)
{
	return SNew(SBox).HeightOverride(S47Game::P(12)).Visibility(EVisibility::HitTestInvisible)[SNew(SS47NbScratch).Seed(Seed).Ink(Ink).Kind(1)];
}

bool SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](const TCHAR* Name, bool bPass, const FString& Got = FString())
	{
		Lines.Add(bPass ? FString::Printf(TEXT("ok  notebook unease: %s"), Name) : FString::Printf(TEXT("FAIL notebook unease: %s %s"), Name, *Got));
		bOk &= bPass;
	};
	// DO THIS: the next step's own words as a note to self, the place woven in, the window as its deadline
	{
		const auto Row = [](const TCHAR* Why, const TCHAR* What, const TCHAR* Where, const TCHAR* Tag)
		{
			FS47NbNowLine N; N.Group = TEXT("next"); N.Why = Why; N.What = What; N.Where = Where; N.Tag = Tag; N.Text = FString(Where) + TEXT(": ") + What;
			return N;
		};
		TArray<FString> Made;
		const auto Says = [&](const FS47NbNowLine& N, const TCHAR* Want, const TCHAR* Name) { const FString Got = DoThisLine(N); Made.Add(Got); Check(Name, Got == Want, Got); };
		Says(Row(TEXT("ARRAY BURST / Off the main beam at 22:58, about 173 degrees: the windmill on the Baca lease, marked on your map. Drive out and look before noon."),
			TEXT("Off the main beam at 22:58, about 173 degrees: the windmill on the Baca lease, marked on your map."), TEXT("ARRAY BURST"), TEXT("THE LAND / until noon / unknown")),
			TEXT("Drive out to the windmill on the Baca lease and look before noon."), TEXT("do this: an array burst is a drive out to the place it points at"));
		Says(Row(TEXT("BEARING SLIP / New circle on your map, 1.2 miles south-southwest of SARO. Drive out and look before noon."), TEXT("New circle on your map, 1.2 miles south-southwest of SARO."),
			TEXT("1.2 miles south-southwest of SARO"), TEXT("THE LAND / until noon / unknown")),
			TEXT("Drive out 1.2 miles south-southwest of SARO and look before noon."), TEXT("do this: a bearing slip says how far out its circle is"));
		Says(Row(TEXT("WORTH A LOOK / The remote feeder on the county road, after midnight. Check it before noon."), TEXT("The remote feeder on the county road, after midnight."),
			TEXT("WORTH A LOOK"), TEXT("THE LAND / until noon / unknown")),
			TEXT("Check the remote feeder on the county road before noon."), TEXT("do this: \"it\" is the thing the row names"));
		Says(Row(TEXT("PHOTO LAB: DEVELOP, FIX AND COLLECT YOUR EXPOSED PHOTOGRAPH AT THE WET BENCH."), TEXT("Develop, fix and collect your exposed photograph at the wet bench."), TEXT("PHOTO LAB"),
			TEXT("STATION / until 08:00 / allowance")),
			TEXT("Photo lab: develop, fix and collect your exposed photograph at the wet bench before 08:00."), TEXT("do this: a room's sign before its work, the window as a deadline"));
		Says(Row(TEXT("ERRAND / THE BEARING POINTS AT THE WINDMILL ON THE BACA LEASE: GO AND LOOK, WITH THE CAMERA AND THE WALKIE."),
			TEXT("The bearing points at the windmill on the baca lease: go and look, with the camera and the walkie."), TEXT("ERRAND"), TEXT("DALE / before the watch / unknown")),
			TEXT("Go and look at the windmill on the Baca lease, with the camera and the walkie, before the watch."), TEXT("do this: Dale's errand in capitals, in the hand, the place's own capitals kept"));
		{
			FS47NbNowLine Cards; Cards.Group = TEXT("next"); Cards.Text = TEXT("OPS: 2 job cards up."); Cards.What = TEXT("2 job cards up."); Cards.Where = TEXT("OPS"); Cards.Tag = TEXT("STATION / until 23:30 / $40");
			Says(Cards, TEXT("OPS: 2 job cards up, until 23:30."), TEXT("do this: a row with no instruction says itself, its window after it"));
		}
		Says(Row(TEXT("NIGHT READ / Stay in after two. I mean it."), TEXT("Stay in after two."), TEXT("NIGHT READ"), TEXT("DALE / tonight / no pay")),
			TEXT("Stay in after two."), TEXT("do this: words that say when already get no other deadline"));
		{
			FS47NbNowLine Feeder = Row(TEXT("FEEDER / Clear the breaker at the remote feeder."), TEXT("Clear the breaker at the remote feeder."), TEXT("FEEDER"), TEXT("STATION / now / no pay"));
			Says(Feeder, TEXT("Clear the breaker at the remote feeder. Now."), TEXT("do this: what blocks now says so, and a sign the words say already is not said again"));
		}
		bool bClean = true, bShort = true;
		for (const FString& M : Made) { bClean &= S47Script::LintText(M).IsEmpty(); bShort &= M.Len() <= 150 && !M.IsEmpty(); }
		Check(TEXT("do this: every note keeps to the spoiler limits and to three lines of the hand"), bClean && bShort);
		FS47NbNowLine Empty;
		Check(TEXT("do this: a row with no words has no note (the row stays as it was)"), DoThisLine(Empty).IsEmpty());
	}
	// UNEASE: the weeks, the rings staying put, the hand within its bounds, the scares of tonight and last night only, in the margins
	{
		Check(TEXT("unease: week 1 clean, then one stage a week, three at most"), StageOf(0) == 0 && StageOf(1) == 0 && StageOf(7) == 0 && StageOf(8) == 1 && StageOf(14) == 1 && StageOf(15) == 2
			&& StageOf(22) == 3 && StageOf(60) == 3);
		const FLook W1 = Make(5, 5, 7u, {}), W2 = Make(9, 9, 7u, {}), W3 = Make(16, 16, 7u, {}), W4 = Make(26, 26, 7u, {});
		Check(TEXT("unease: the dark edge comes in week 3 (s47.notebook.Vignette), darker in week 4, never before"), W1.Vignette == 0.f && W2.Vignette == 0.f
			&& (CVarNbVignette.GetValueOnGameThread() == 0 || (W3.Vignette > 0.f && W4.Vignette > W3.Vignette && W4.Vignette <= 1.f)));
		Check(TEXT("unease: week 1 is the clean book"), W1.IsClean() && W1.Stage == 0, FString::FromInt(W1.Rings.Num()));
		Check(TEXT("unease: a ring and a false start a week, the hand less steady each week"), W2.Rings.Num() == 1 && W3.Rings.Num() == 2 && W4.Rings.Num() == 3 && W2.Struck == 1 && W4.Struck == 3
			&& W2.Shake > 0.f && W3.Shake > W2.Shake && W4.Shake > W3.Shake && W4.Shake <= 1.f);
		bool bPut = W4.Rings.Num() == 3 && W2.Rings.Num() == 1 && W4.Rings[0].At == W2.Rings[0].At && W4.Rings[0].Radius == W2.Rings[0].Radius && W3.Rings[1].At == W4.Rings[1].At;
		for (int32 A = 0; A < W4.Rings.Num(); ++A) for (int32 B = A + 1; B < W4.Rings.Num(); ++B) bPut &= FVector2f::Distance(W4.Rings[A].At, W4.Rings[B].At) > 60.f || W4.Rings[A].bLeft != W4.Rings[B].bLeft;
		bool bFaint = true;
		for (const FRing& R : W4.Rings) bFaint &= R.Alpha <= .22f && R.Radius >= 80.f && R.Radius <= 130.f;
		Check(TEXT("unease: last week's rings stay where they fell, apart, faint"), bPut && bFaint);
		float Most = 0.f, MostSlantSeen = 0.f;
		bool bBounded = true;
		for (int32 I = 0; I < 200; ++I)
		{
			float Deg = 0.f, Slant = 0.f;
			ShakeOf(1.f, FString::Printf(TEXT("A line of the hand, number %d."), I), Deg, Slant);
			bBounded &= FMath::Abs(Deg) <= MostTilt + 1e-4f && FMath::Abs(Slant) <= MostSlant + 1e-4f;
			Most = FMath::Max(Most, FMath::Abs(Deg)); MostSlantSeen = FMath::Max(MostSlantSeen, FMath::Abs(Slant));
		}
		float Deg0 = 1.f, Slant0 = 1.f;
		ShakeOf(0.f, TEXT("A line."), Deg0, Slant0);
		float DegA = 0.f, SlantA = 0.f, DegB = 0.f, SlantB = 0.f;
		ShakeOf(.65f, TEXT("The same line."), DegA, SlantA); ShakeOf(.65f, TEXT("The same line."), DegB, SlantB);
		Check(TEXT("unease: the hand wavers at most 0.8 degrees and .06 of slant, steady in week 1, the same each time for the same words"),
			bBounded && Most > .5f && MostSlantSeen > .04f && Deg0 == 0.f && Slant0 == 0.f && DegA == DegB && SlantA == SlantB && ShakeOf(0.f, TEXT("x")).IsIdentity(), FString::Printf(TEXT("%.2f %.3f"), Most, MostSlantSeen));
		Check(TEXT("unease: a scare is a figure, lights, sounds or time not accounted for"), ScareKind(TEXT("other"), TEXT("02:10-02:57 not accounted for (47 min).")) == TEXT("time")
			&& ScareKind(TEXT("figure"), TEXT("A figure at the fence.")) == TEXT("figure") && ScareKind(TEXT("lights"), TEXT("A light over the ridge.")) == TEXT("lights")
			&& ScareKind(TEXT("animals"), TEXT("A coyote at the trough.")).IsEmpty() && ScareKind(TEXT("power"), TEXT("The mains went.")).IsEmpty() && ScareKind(TEXT("signal"), TEXT("Static.")).IsEmpty());
		const auto Scare = [](int32 Night, double Hour, const TCHAR* Kind) { FS47NbScare S; S.Night = Night; S.Clock = (Night - 1) * 86400. + Hour * 3600.; S.Kind = Kind; return S; };
		const FLook Marked = Make(6, 6, 7u, { Scare(4, 26.5, TEXT("figure")), Scare(5, 26. + 14. / 60., TEXT("lights")), Scare(6, 23.75, TEXT("sounds")), Scare(6, 23.75 + 20. / 3600., TEXT("sounds")) });
		Check(TEXT("unease: tonight's and last night's scares, newest first, one to a minute, their hours in pencil"), Marked.Marks.Num() == 2 && Marked.Marks[0].Kind == 2 && Marked.Marks[0].Hour == TEXT("23:45")
			&& Marked.Marks[1].Kind == 1 && Marked.Marks[1].Hour == TEXT("02:14") && Marked.Stage == 0 && Marked.Rings.IsEmpty(), Marked.Marks.Num() ? Marked.Marks[0].Hour : FString());
		const FLook Busy = Make(6, 6, 9u, { Scare(6, 22., TEXT("figure")), Scare(6, 23., TEXT("lights")), Scare(6, 25., TEXT("sounds")), Scare(6, 26., TEXT("time")), Scare(6, 27., TEXT("figure")) });
		bool bMargins = Busy.Marks.Num() == 4 && Busy.Marks.Last().Kind == 4 && Busy.Marks.Last().Hour.IsEmpty();
		for (const FMark& M : Busy.Marks)
		{
			if (M.bLeft) bMargins &= M.DoodleAt.X >= 0.f && M.DoodleAt.X + M.DoodleSize.X <= 58.f && (M.Hour.IsEmpty() || M.HourAt.X + 33.f <= 66.f) && M.DoodleAt.Y + M.DoodleSize.Y <= 700.f;
			else bMargins &= M.HourAt.Y + 18.f <= 46.f && M.DoodleAt.Y + M.DoodleSize.Y <= 46.f && M.DoodleAt.X >= 300.f && M.HourAt.X + 33.f <= 566.f;
		}
		Check(TEXT("unease: the pencil keeps to the margins (left of the left page's red line, over the right page's heading), a spiral for more than three"), bMargins);
		Check(TEXT("unease: a false start is the first word begun and given up, none before a time or a short word"), FalseStart(TEXT("Develop your exposed film.")) == TEXT("Deve")
			&& FalseStart(TEXT("PHOTO LAB: Develop")) == TEXT("PHO") && FalseStart(TEXT("OPS: 2 job cards up.")).IsEmpty() && FalseStart(TEXT("01:30-04:30  CONTROL ROOM: Return")).IsEmpty(),
			FalseStart(TEXT("Develop your exposed film.")));
		const TArray<FString> Keys = { TEXT("a"), TEXT("b"), TEXT("c"), TEXT("d"), TEXT("e") };
		FLook Two; Two.Seed = 7u; Two.Struck = 2;
		FLook Many = Two; Many.Struck = 9;
		const TArray<int32> Got = StruckRows(Two, Keys);
		Check(TEXT("unease: the same lines get their false starts each time the book opens, as many as the week has"), Got.Num() == 2 && Got == StruckRows(Two, Keys) && Got[0] < Got[1]
			&& StruckRows(FLook(), Keys).IsEmpty() && StruckRows(Many, Keys).Num() == 5);
		float Rim = 0.f;
		for (float R = .8f; R < .93f; R += .004f) Rim = FMath::Max(Rim, RingAlpha(R * FMath::Cos(2.47f), R * FMath::Sin(2.47f)));
		Check(TEXT("unease: the ring texture: a dark rim, a pale middle, nothing in the corners"), Rim > .5f && RingAlpha(0.f, 0.f) < .2f && RingAlpha(.99f, .99f) == 0.f, FString::Printf(TEXT("%.2f"), Rim));
		// N-73: the nose bleeding again leaves drops in the book (s47.body.Nosebleed; Flow gives none with the switch at 0)
		{
			const TArray<FS47NbScare> NoScares;
			const FLook BClean = Make(1, 3, 47u, NoScares), BBled = Make(1, 3, 47u, NoScares, TArray<int32>{ 3 }), BAgain = Make(1, 3, 47u, NoScares, TArray<int32>{ 3 });
			const FLook BLate = Make(1, 6, 47u, NoScares, TArray<int32>{ 3 }), BTwo = Make(1, 4, 47u, NoScares, TArray<int32>{ 3, 4 }), BOther = Make(1, 3, 99u, NoScares, TArray<int32>{ 3 });
			bool bOneSpot = BBled.Drops.Num() >= 3 && BBled.Drops.Num() <= 6, bSized = true;
			for (const FDrop& D : BBled.Drops)
			{
				bOneSpot &= D.bLeft == BBled.Drops[0].bLeft && FMath::Abs(D.At.X - BBled.Drops[0].At.X) <= 2.f * MostSpotWx + .01f && FMath::Abs(D.At.Y - BBled.Drops[0].At.Y) <= 2.f * MostSpotWy + .01f;
				bSized &= D.Size >= 6.f && D.Size <= 14.f && D.Alpha >= .35f && D.Alpha <= .5f && D.At.Y >= 0.f && D.At.Y <= 730.f && D.At.X >= 0.f && D.At.X <= 620.f;
			}
			bool bSame = BBled.Drops.Num() == BAgain.Drops.Num();
			for (int32 I = 0; bSame && I < BBled.Drops.Num(); ++I) bSame &= BBled.Drops[I].At == BAgain.Drops[I].At && BBled.Drops[I].Size == BAgain.Drops[I].Size;
			Check(TEXT("nosebleed: with no bleed night the book is as before, week 1 clean"), BClean.IsClean() && BClean.Drops.IsEmpty() && Make(1, 3, 47u, NoScares, TArray<int32>()).IsClean(), FString::FromInt(BClean.Drops.Num()));
			Check(TEXT("nosebleed: one bleed night puts 3 to 6 drops of 6 to 14 px at one place on a page, in the same place each time the book opens"), bOneSpot && bSized && bSame && !BBled.IsClean(), FString::FromInt(BBled.Drops.Num()));
			Check(TEXT("nosebleed: the drops stay two nights (tonight and the night after), and two nights show two sets"), BLate.Drops.IsEmpty() && BTwo.Drops.Num() > BBled.Drops.Num() - 1 && BTwo.Drops.Num() >= 6, FString::Printf(TEXT("%d %d"), BLate.Drops.Num(), BTwo.Drops.Num()));
			Check(TEXT("nosebleed: the book's seed moves the drops (a different game, a different place)"), BOther.Drops.Num() > 0 && (BOther.Drops[0].At != BBled.Drops[0].At || BOther.Drops.Num() != BBled.Drops.Num()));
		}
	}
	return bOk;
}
} // S47NbUnease
