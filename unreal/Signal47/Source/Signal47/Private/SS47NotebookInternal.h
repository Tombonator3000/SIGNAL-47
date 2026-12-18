#pragma once

#include "SS47Notebook.h"
#include "S47KnowledgePic.h"
#include "S47Keys.h"
#include "S47NotebookUnease.h"
#include "S47Body.h"
#include "S47UiSound.h"
#include "S47Truck.h"
#include "S47Gamepad.h"
#include "S47DarkroomWall.h"

#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Internationalization/Regex.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "S47GameStyle.h"
#include "S47Freeform.h"
#include "S47FieldSamples.h"
#include "S47Holdings.h"
#include "S47FreeformCases.h"
#include "S47Script.h"
#include "S47StationFiles.h"
#include "S47Marginalia.h"
#include "S47Image.h"
#include "S47Kit.h"
#include "S47ShopClear.h"
#include "S47Main.h"
#include "SS47AreaMap.h"
#include "SS47FieldMap.h"
namespace S47NbNewFix { bool Pending(const FS47NbExtras& Ex); void MarkSeen(const FS47NbExtras& Ex); } // CRIT-D254
#include "SS47Widgets.h"
#include "Styling/CoreStyle.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Flashlight.h"
#include "S47FreeformWorld.h"
#include "S47Night.h"

namespace S47NotebookLocal
{
	extern bool bForcePencilIcons;
	UTexture2D* NbSharpen(UTexture2D* T);
}

struct FS47NbArt
{
	// bokoppslag.png cut to the book, 1475 x 993 px, halved at the spine (x 737). Its pages' light fields: x 53..724 and 744..1423,
	// y 31..947. The book is drawn so that those fields lie under the notebook's page fields (172..792 and 808..1428, 88..822 at
	// 1600 x 900) at one scale K; the halves are nine-sliced only across the pages' plain middles (the cover, the edges and the rings
	// keep their proportions).
	static constexpr float PxW = 1475.f, PxH = 993.f, Cut = 737.f, PageL = 53.f, PageT = 31.f, PageB = 947.f, PageR = 1423.f;
	static constexpr float K = 734.f / (PageB - PageT);
	static constexpr float X = 172.f - PageL * K, Y = 88.f - PageT * K, H = PxH * K;
	static constexpr float LeftW = 792.f + (Cut - 724.f) * K - X;
	static constexpr float W = 1428.f + (PxW - PageR) * K - X;
	// NOTEBOOK-FIX-20261118: the rings and their punched holes lie across x 702..769 of the book (measured in bokoppslag.png),
	// inside the halves' unscaled spine slices; the pages' paper, lines and margin stop 2 px short of them
	static constexpr float RingL = 702.f, RingR = 769.f;
	static constexpr float SpineInL = 792.f - (X + LeftW - (Cut - RingL) * K) + 2.f, SpineInR = (X + LeftW + (RingR - Cut) * K) - 808.f + 2.f;
	static_assert(RingL > Cut - 70.f && RingR < Cut + 70.f, "the rings must lie in the halves' unscaled spine slices (BookLB/BookRB margins)");
	UTexture2D *BookL = nullptr, *BookR = nullptr, *Paper = nullptr, *Tab = nullptr, *TabOn = nullptr, *Evidence = nullptr, *Note = nullptr,
		*PostIt = nullptr, *Tape = nullptr, *Clip = nullptr, *Flashlight = nullptr, *FlashlightPencil = nullptr;
	FSlateBrush BookLB, BookRB, PaperB, TabB, TabOnB, EvidenceB, NoteB, PostItB, TapeB, ClipB;
	FString Dir;
	bool Book() const { return BookL && BookR; }
	// a Kit item's drawing by its stable id (field_notebook_<id>.png, ':' as '_'), loaded the first time it is asked for; a miss is kept too
	UTexture2D* Icon(const FString& Id) const
	{
		if (Id.IsEmpty()) return nullptr;
		// NOTEBOOK-ICONS-20261123: the pencil sketch first (with internal test hold)
		if (S47NotebookLocal::bForcePencilIcons)
			if (UTexture2D* P = Cached(Id, true)) return P;
		return Cached(Id, false);
	}
	// the flashlight drawn large: the pencil sketch when staged, else the old drawing
	UTexture2D* Lamp() const { return FlashlightPencil && S47NotebookLocal::bForcePencilIcons ? FlashlightPencil : Flashlight; }
	static TSharedRef<const FS47NbArt> Load(const FString& InDir)
	{
		using S47Game::P;
		using S47Game::P2;
		TSharedRef<FS47NbArt> A = MakeShared<FS47NbArt>();
		A->Dir = InDir;
		auto Get = [&InDir](const TCHAR* Name) { return S47NotebookLocal::NbSharpen(S47Image::FromFile(InDir / (FString(Name) + TEXT(".png")))); };
		auto Ratio = [](const UTexture2D* T) { return T ? float(T->GetSizeX()) / float(FMath::Max(1, T->GetSizeY())) : 0.f; };
		auto Brush = [](FSlateBrush& B, UTexture2D* T, ESlateBrushDrawType::Type As, const FMargin& M, const FVector2D& Size)
		{
			if (!T) return;
			B.SetResourceObject(T);
			B.DrawAs = As;
			B.Margin = M;
			B.ImageSize = Size;
			B.Tiling = ESlateBrushTileType::NoTile;
		};
		A->BookL = Get(TEXT("nb_book_left")); A->BookR = Get(TEXT("nb_book_right"));
		if (FMath::Abs(Ratio(A->BookL) - Cut / PxH) > 0.01f || FMath::Abs(Ratio(A->BookR) - (PxW - Cut) / PxH) > 0.01f) A->BookL = A->BookR = nullptr;
		Brush(A->BookLB, A->BookL, ESlateBrushDrawType::Box, FMargin(110.f / Cut, 0, 70.f / Cut, 0), P2(Cut * K, H));
		Brush(A->BookRB, A->BookR, ESlateBrushDrawType::Box, FMargin(70.f / (PxW - Cut), 0, 98.f / (PxW - Cut), 0), P2((PxW - Cut) * K, H));
		A->Paper = Get(TEXT("nb_paper"));
		Brush(A->PaperB, A->Paper, ESlateBrushDrawType::Image, FMargin(0), P2(620, 734));
		A->Tab = Get(TEXT("nb_tab")); A->TabOn = Get(TEXT("nb_tab_on"));
		Brush(A->TabB, A->Tab, ESlateBrushDrawType::Box, FMargin(0.02f, 0.12f, 0.06f, 0.12f), P2(45 * Ratio(A->Tab), 45));
		Brush(A->TabOnB, A->TabOn, ESlateBrushDrawType::Box, FMargin(0.02f, 0.12f, 0.06f, 0.12f), P2(45 * Ratio(A->TabOn), 45));
		A->Evidence = Get(TEXT("nb_evidence"));
		Brush(A->EvidenceB, A->Evidence, ESlateBrushDrawType::Box, FMargin(0.05f, 0.17f, 0.05f, 0.07f), P2(524, 524 / FMath::Max(0.1f, Ratio(A->Evidence))));
		A->Note = Get(TEXT("nb_note"));
		Brush(A->NoteB, A->Note, ESlateBrushDrawType::Image, FMargin(0), P2(400, 400 / FMath::Max(0.1f, Ratio(A->Note))));
		A->PostIt = Get(TEXT("nb_postit"));
		Brush(A->PostItB, A->PostIt, ESlateBrushDrawType::Box, FMargin(0.08f), P2(250, 250));
		A->Tape = Get(TEXT("nb_tape"));
		Brush(A->TapeB, A->Tape, ESlateBrushDrawType::Image, FMargin(0), P2(54, 16));
		A->Clip = Get(TEXT("nb_clip"));
		Brush(A->ClipB, A->Clip, ESlateBrushDrawType::Image, FMargin(0), P2(24, 24 / FMath::Max(0.1f, Ratio(A->Clip))));
		A->Flashlight = Get(TEXT("nb_flashlight"));
		A->FlashlightPencil = Get(TEXT("pencil_nb_flashlight"));
		return A;
	}
	// the build's pictures, loaded the first time a notebook opens
	static TSharedRef<const FS47NbArt> Shared()
	{
		static TSharedPtr<const FS47NbArt> One;
		if (!One.IsValid()) One = Load(FPaths::ProjectContentDir() / TEXT("WebData/art"));
		return One.ToSharedRef();
	}
private:
	UTexture2D* Cached(const FString& Id, bool bPencil) const
	{
		const FString Key = bPencil ? TEXT("pencil/") + Id : Id;
		if (NoIcon.Contains(Key)) return nullptr;
		if (const TWeakObjectPtr<UTexture2D>* Have = Icons.Find(Key); Have && Have->IsValid()) return Have->Get();
		UTexture2D* T = S47NotebookLocal::NbSharpen(S47Image::FromFile(Dir / (FString(bPencil ? TEXT("pencil_") : TEXT("")) + TEXT("field_notebook_") + Id.Replace(TEXT(":"), TEXT("_")) + TEXT(".png"))));
		if (T) Icons.Add(Key, T); else NoIcon.Add(Key);
		return T;
	}
	mutable TMap<FString, TWeakObjectPtr<UTexture2D>> Icons;
	mutable TSet<FString> NoIcon;
};

namespace S47NotebookLocal
{
	using S47Game::P;
	using S47Game::P2;
	using S47Game::C;

	struct FLampNow { bool bOn = false, bBattery = false, bCharging = false; int32 Pct = 0; };
	struct FCtlGroup { FString Head; TArray<TPair<FString, FString>> Rows; };
	struct FCtlPage { FString Title; TArray<FCtlGroup> Groups; };

	inline constexpr float TILT[8] = { -1.4f, 0.9f, -0.5f, 1.3f, -1.f, 0.4f, 1.1f, -0.7f };
	inline const TCHAR* const FieldTail = TEXT("Interpretation remains separate from the retained observation. Compare independent sources before assigning an origin.");
	extern float GNbHandShake;

	class SNextArrow : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SNextArrow) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(P(24), P(24)); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FLinearColor Col = S47Game::StampRed();
			const float Wd = FMath::Max(1.f, P(2.2f));
			FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(P(2), P(13)), FVector2f(P(20), P(13)) }, ESlateDrawEffect::None, Col, true, Wd);
			FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(P(13), P(6)), FVector2f(P(21), P(13)), FVector2f(P(13), P(20)) }, ESlateDrawEffect::None, Col, true, Wd);
			return Layer + 1;
		}
	};

	class SGraphPaper : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SGraphPaper) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(8, 8); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Sz = FVector2f(G.GetLocalSize());
			const float Step = FMath::Max(6.f, P(24.f));
			const FLinearColor Col = C(0x233a7a, 0.09f);
			for (float X = Step; X < Sz.X; X += Step) FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(X, 0), FVector2f(X, Sz.Y) }, ESlateDrawEffect::None, Col, false, 1.f);
			for (float Y = Step; Y < Sz.Y; Y += Step) FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(0, Y), FVector2f(Sz.X, Y) }, ESlateDrawEffect::None, Col, false, 1.f);
			return Layer + 1;
		}
	};

	class SS47NbSketch : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47NbSketch) : _Kind(0), _Shape(0), _Prints(0) {}
			SLATE_ARGUMENT(int32, Kind)   // 0 the build, 1 the prints, 2 the clock
			SLATE_ARGUMENT(int32, Shape)  // S47Dossier::ESketch
			SLATE_ARGUMENT(int32, Prints) // S47Dossier::PrintsOf
			SLATE_ARGUMENT(TArray<int32>, Hours)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Kind = A._Kind; Shape = A._Shape; Prints = A._Prints; Hours = A._Hours; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(P(66), P(66)); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Sz = FVector2f(G.GetLocalSize());
			const float Wd = FMath::Max(1.f, P(1.3f)), Off = P(0.7f);
			const FLinearColor Lead = C(0x3a3a40, 0.85f), Soft = C(0x3a3a40, 0.42f);
			const auto Draw = [&](const TArray<FVector2f>& Unit, const FLinearColor& Ink)
			{
				TArray<FVector2f> Pts;
				for (int32 I = 0; I < Unit.Num(); ++I)
				{
					const float H = FMath::Frac(FMath::Sin(Unit[I].X * 91.7f + Unit[I].Y * 37.3f + I * 3.1f) * 4375.85f) - 0.5f;
					Pts.Add(FVector2f(Unit[I].X * Sz.X + H * Off, Unit[I].Y * Sz.Y - H * Off));
				}
				FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None, Ink, true, Wd);
			};
			const auto Ring = [&](float Cx, float Cy, float Rx, float Ry, const FLinearColor& Ink, bool bDashed)
			{
				constexpr int32 Steps = 16;
				for (int32 S = 0; S < Steps; ++S)
				{
					if (bDashed && (S % 2) == 1) continue;
					const float A0 = 2.f * PI * S / Steps, A1 = 2.f * PI * (S + 1) / Steps;
					Draw({ FVector2f(Cx + Rx * FMath::Cos(A0), Cy + Ry * FMath::Sin(A0)), FVector2f(Cx + Rx * FMath::Cos(A1), Cy + Ry * FMath::Sin(A1)) }, Ink);
				}
			};
			const auto Ground = [&] { Draw({ FVector2f(.12f, .92f), FVector2f(.88f, .91f) }, Soft); };
			if (Kind == 0)
			{
				switch (Shape)
				{
				case 1: // small, the head too big for it
					Ring(.5f, .3f, .17f, .19f, Lead, false);
					Draw({ FVector2f(.5f, .49f), FVector2f(.5f, .7f) }, Lead);
					Draw({ FVector2f(.37f, .6f), FVector2f(.5f, .56f), FVector2f(.63f, .6f) }, Lead);
					Draw({ FVector2f(.42f, .9f), FVector2f(.5f, .7f), FVector2f(.58f, .9f) }, Lead);
					Ground();
					break;
				case 2: // low, on four limbs
					Draw({ FVector2f(.12f, .74f), FVector2f(.3f, .6f), FVector2f(.55f, .58f), FVector2f(.78f, .63f), FVector2f(.9f, .71f) }, Lead);
					Draw({ FVector2f(.2f, .76f), FVector2f(.8f, .74f) }, Lead);
					for (const float X : { .22f, .36f, .62f, .76f }) Draw({ FVector2f(X, .75f), FVector2f(X - .04f, .83f), FVector2f(X, .91f) }, Lead);
					Ground();
					break;
				case 3: // tall and long
					Ring(.5f, .1f, .05f, .06f, Lead, false);
					Draw({ FVector2f(.5f, .16f), FVector2f(.49f, .6f) }, Lead);
					Draw({ FVector2f(.5f, .22f), FVector2f(.41f, .45f), FVector2f(.39f, .7f) }, Lead);
					Draw({ FVector2f(.5f, .22f), FVector2f(.59f, .45f), FVector2f(.61f, .7f) }, Lead);
					Draw({ FVector2f(.49f, .6f), FVector2f(.44f, .91f) }, Lead);
					Draw({ FVector2f(.49f, .6f), FVector2f(.55f, .91f) }, Lead);
					Ground();
					break;
				case 4: // a point of light, far off
					Ring(.5f, .38f, .045f, .045f, Lead, false);
					for (int32 R = 0; R < 8; ++R)
					{
						const float A = 2.f * PI * R / 8.f;
						Draw({ FVector2f(.5f + .09f * FMath::Cos(A), .38f + .09f * FMath::Sin(A)), FVector2f(.5f + .16f * FMath::Cos(A), .38f + .16f * FMath::Sin(A)) }, Soft);
					}
					Ground();
					break;
				case 5: // a bright outline: the shape gone over twice
					for (const float D : { 0.f, .025f })
					{
						const FLinearColor Ink = D == 0.f ? Lead : Soft;
						Ring(.5f, .2f + D, .08f + D, .09f + D, Ink, false);
						Draw({ FVector2f(.38f - D, .33f), FVector2f(.62f + D, .33f), FVector2f(.6f + D, .6f), FVector2f(.56f + D, .9f), FVector2f(.44f - D, .9f), FVector2f(.4f - D, .6f), FVector2f(.38f - D, .33f) }, Ink);
					}
					break;
				default: // nothing seen yet
					Ring(.5f, .5f, .2f, .26f, Soft, true);
					break;
				}
			}
			else if (Kind == 1)
			{
				switch (Prints)
				{
				case 1: // small and bare, one foot then the other
					for (int32 I = 0; I < 4; ++I) Ring(.2f + .2f * I + ((I % 2) ? .05f : -.05f), .78f - .17f * I, .035f, .055f, Lead, false);
					break;
				case 2: // in fours, close together
					for (int32 I = 0; I < 3; ++I)
						for (const FVector2f D : { FVector2f(-.04f, -.04f), FVector2f(.04f, -.04f), FVector2f(-.04f, .04f), FVector2f(.04f, .04f) })
							Ring(.22f + .28f * I + D.X, .74f - .2f * I + D.Y, .018f, .018f, Lead, false);
					break;
				case 3: // long and narrow, a long stride apart
					Ring(.28f, .72f, .03f, .1f, Lead, false);
					Ring(.72f, .3f, .03f, .1f, Lead, false);
					break;
				default: break;
				}
			}
			else
			{
				// the clock face, the hours it was logged at shaded with the side of the lead
				Ring(.5f, .5f, .42f, .42f, Lead, false);
				for (int32 T = 0; T < 12; ++T)
				{
					const float A = 2.f * PI * T / 12.f;
					Draw({ FVector2f(.5f + .35f * FMath::Cos(A), .5f + .35f * FMath::Sin(A)), FVector2f(.5f + .41f * FMath::Cos(A), .5f + .41f * FMath::Sin(A)) }, Soft);
				}
				for (const int32 Hour : Hours)
				{
					const float From = 2.f * PI * (Hour % 12) / 12.f - .5f * PI;
					for (int32 K = 0; K <= 4; ++K)
					{
						const float A = From + (PI / 6.f) * K / 4.f;
						Draw({ FVector2f(.5f + .06f * FMath::Cos(A), .5f + .06f * FMath::Sin(A)), FVector2f(.5f + .34f * FMath::Cos(A), .5f + .34f * FMath::Sin(A)) }, Lead);
					}
				}
				Ring(.5f, .5f, .02f, .02f, Lead, false);
			}
			return Layer + 1;
		}
	private:
		int32 Kind = 0, Shape = 0, Prints = 0;
		TArray<int32> Hours;
	};

	FLinearColor Ph2Red();
	FLinearColor UseInk();
	FLinearColor TypedInk();
	const FButtonStyle* Flat();
	const FEditableTextBoxStyle* PaperSearch();
	TSharedRef<SButton> Click(const TSharedRef<SWidget>& Content, TFunction<void()> Fn);
	TSharedRef<SWidget> NotebookCap(const FString& Keyboard, const FString& Pad, S47Game::EKey Style, float Size);
	bool LampNow(FLampNow& L);
	const TCHAR* BatteryWord(int32 Pct);
	FString NoPercent(const FString& S);
	bool IsLamp(const FS47KitItem& K);
	FString LampLine(const FS47KitItem& K);
	FString KitNote(const FS47KitItem& K);
	bool KitNeedsYou(const FS47KitItem& K);
	FLinearColor DarkInk();
	TSharedRef<SWidget> NewStamp(TAttribute<EVisibility> Shown);
	TSharedRef<SWidget> CountDot(TFunction<int32()> Count);
	TSharedRef<SWidget> MoreCue(const TSharedPtr<SScrollBox>& Scroll);
	FString Flatten(const FString& S);
	bool Echoes(const FString& FlatShort, const FString& FlatLong);
	TSharedRef<STextBlock> NbShaken(const TSharedRef<STextBlock>& T, const FString& Words, float Part = 1.f);
	TSharedRef<SWidget> Head(const FString& Title, const FString& Line);
	TSharedRef<STextBlock> Inked(const FString& S, float Px = 30.f, const FLinearColor& Col = S47Game::InkBlue());
	TSharedRef<STextBlock> Typed(const FString& S, float Px = 19.f, const FLinearColor& Col = TypedInk(), float Pitch = 34.f);
	TSharedRef<SWidget> Empty(const FString& S);
	UTexture2D* Picture(const FString& Src);
	FCtlPage Controls(bool bPhone, bool bPad = false);
	TSharedRef<SWidget> ControlsBlock(const FCtlPage& Pg);
	FString Initials(const FString& Name);
	UTexture2D* Developing(const FString& Id, const FString& Url, double K);
	FString KindWord(const FS47Doc& D, bool bFreeform = true);
	bool TitleRepeatsText(const FString& Title, const FString& FirstLine);
	FString ShownPage(const FS47Doc& D, bool bFreeform);
	FString ShownTitle(const FS47Doc& D, bool bFreeform);
	FSlateBrush StrikeBrush(const FLinearColor& Ink);
	FTextBlockStyle PencilStyle(float Px, bool bStruck);
	TSharedRef<SWidget> ScribbleLine(const FS47NbScribble& S, float Px, TFunction<void()> OnFollow);
	TSharedRef<SWidget> UnknownFileBox(const FS47NbUnknown& File, TArray<FString>& Said);
	TSharedRef<SWidget> UnknownPairBox(const FS47NbUnknownPair& Two, TArray<FString>& Said);
}
