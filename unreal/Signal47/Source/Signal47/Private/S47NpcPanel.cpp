#include "S47NpcPanel.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Rendering/SlateRenderer.h"
#include "S47Fatigue.h"
#include "S47GameStyle.h"
#include "S47Gamepad.h"
#include "S47Image.h"
#include "S47Kit.h"
#include "S47Panels.h"
#include "S47PredecessorText.h"
#include "S47Townsfolk.h"
#include "S47UI.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "SS47Widgets.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	TAutoConsoleVariable<int32> CVarNpcPanelV2(TEXT("s47.ui.NpcPanelV2"), 1,
		TEXT("NPC-PANEL-V2: 1 a talk with the town's people is a lower-third band (the speaker's name on the left, narration muted apart from the spoken line in quotes, typed out fast, A skips; a long talk in pages, A goes on; numbered choices with the pad's key, a cost tag, Close on B); 0 the old centred panel. Read when a talk opens."));

	using namespace S47Game;

	// Mockup pixels (S47Game: 1600 x 900, times U in Slate units) of the band's type.
	constexpr float NamePx = 26.f, PlacePx = 18.f, NarrationPx = 19.f, SpokenPx = 22.f, WhoPx = 18.f, ChoicePxMock = 22.f, KeyPx = 20.f;
	constexpr double RevealRate = 80.0; // characters a second: fast, still read as typed
	constexpr double RevealDelay = .12;
	// the band's frame round its text column (mockup pixels): its padding, the name column's gap and rule
	constexpr float PadX = 22.f, PadTop = 16.f, PadBottom = 14.f, ColumnGap = 18.f;

	const FLinearColor& BandFill() { static const FLinearColor X = C(0x0d0f0a, .93f); return X; }
	const FLinearColor& Rule() { static const FLinearColor X = C(0xd9d0b4, .35f); return X; }
	const FLinearColor& Spoken() { static const FLinearColor X = C(0xf1e8cf); return X; }
	const FLinearColor& Narration() { static const FLinearColor X = C(0xb3ab98); return X; }
	const FLinearColor& Muted() { static const FLinearColor X = C(0x9b9584); return X; }
	const FLinearColor& LitInk() { static const FLinearColor X = C(0x1b1408); return X; }

	const FButtonStyle* PlainStyle()
	{
		static const FButtonStyle Plain = []
		{
			FButtonStyle S;
			const FSlateNoResource None;
			S.SetNormal(None).SetHovered(None).SetPressed(None).SetDisabled(None);
			S.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
			return S;
		}();
		return &Plain;
	}

	FString OpenSpeakerNow;
	TWeakPtr<SWidget> OpenBand;

	// The band's state: which page of a long talk is up, and how much of each spoken line on it is typed out (in order, one after the
	// other, from when the page came up); narration at once.
	struct FReveal
	{
		double Start = 0;
		bool bAll = false;
		int32 Page = 0, Pages = 1;
		TArray<int32> Len;    // characters of each line
		TArray<bool> Typed;   // whether it is typed out (a spoken line)
		TArray<int32> PageOf; // the page each line is on
		static double Now() { return FPlatformTime::Seconds(); }
		bool Here(int32 I) const { return PageOf.IsValidIndex(I) && PageOf[I] == Page; }
		int32 Shown(int32 I) const
		{
			if (!Len.IsValidIndex(I)) return 0;
			if (bAll || !Typed[I] || PageOf[I] < Page) return Len[I];
			if (PageOf[I] > Page) return 0;
			double Chars = (Now() - Start - RevealDelay) * RevealRate;
			for (int32 K = 0; K < I; ++K) if (Typed[K] && PageOf[K] == Page) Chars -= Len[K];
			return FMath::Clamp(FMath::FloorToInt32(Chars), 0, Len[I]);
		}
		bool Done() const
		{
			if (bAll) return true;
			for (int32 I = 0; I < Len.Num(); ++I) if (Typed[I] && PageOf[I] == Page && Shown(I) < Len[I]) return false;
			return true;
		}
		bool Last() const { return Page >= Pages - 1; }
		void Next() { if (!Last()) { ++Page; Start = Now(); bAll = false; } }
	};

	// (straight marks, as the game's captions have them: every font of the game has them)
	FString Quoted(const FString& S)
	{
		const FString T = S.TrimStartAndEnd();
		if (T.StartsWith(TEXT("\""))) return T;
		return TEXT("\"") + T + TEXT("\"");
	}

	bool IsAccept(const FKeyEvent& E)
	{
		const FKey K = E.GetKey();
		return K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom
			|| (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetNavigationActionFromKey(E) == EUINavigationAction::Accept);
	}
	bool IsBack(const FKeyEvent& E)
	{
		const FKey K = E.GetKey();
		return K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right
			|| (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetNavigationActionFromKey(E) == EUINavigationAction::Back);
	}
	int32 NumberOf(const FKey& K)
	{
		static const FKey Keys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		static const FKey Pad[] = { EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine };
		for (int32 I = 0; I < 9; ++I) if (K == Keys[I] || K == Pad[I]) return I;
		return -1;
	}

	// ---------- the measure: the same for the band's pages and for the self-test ----------

	struct FFonts { FSlateFontInfo Spoken, Narr, Choice, Key, Who; float TextW = 0; };
	// Live: the fonts as the game draws them now (the text size setting, the controller's floor). For the test: the controller's floor at
	// the default size (the TV).
	FFonts FontsFor(float DesignW, bool bLive)
	{
		FFonts F;
		auto Body = [bLive](float Px) { return bLive ? Type(Px) : S47Style::FontRaw(TEXT("SpecialElite-Regular.ttf"), S47Style::TextPx(Px * U, 1.f, true)); };
		auto Mono = [bLive](float Px) { return bLive ? Term(Px) : S47Style::FontRaw(TEXT("VT323-Regular.ttf"), S47Style::TextPx(Px * U, 1.f, true)); };
		F.Spoken = Body(SpokenPx); F.Narr = Body(NarrationPx); F.Choice = Body(ChoicePxMock); F.Key = Mono(KeyPx); F.Who = Mono(WhoPx);
		const float BandW = FMath::Min(S47NpcPanel::MaxWidth, DesignW - 2 * S47NpcPanel::Gutter);
		F.TextW = BandW - S47NpcPanel::NameColumn - P(2 * PadX) - P(ColumnGap) - 1.f - P(ColumnGap);
		return F;
	}
	// the width of S in Font, in Slate units: the font measure where Slate runs, else a bound (Special Elite and VT323 run at most .62 of
	// their size a character)
	float Measure(const FString& S, const FSlateFontInfo& Font)
	{
		if (FSlateApplication::IsInitialized())
			if (FSlateRenderer* R = FSlateApplication::Get().GetRenderer())
				return float(R->GetFontMeasureService()->Measure(S, Font).X);
		return S.Len() * Font.Size / .75f * .62f;
	}
	// a line's height: the type's size and the leading (LineHeightPercentage 1.12 over the font's own, about 1.3 of its size)
	float LineH(const FSlateFontInfo& Font, float Leading = 1.12f) { return Font.Size / .75f * 1.3f * Leading; }
	// how many lines S wraps to in Width; a word wider than the line is cut (bCut)
	int32 Wrapped(const FString& S, const FSlateFontInfo& Font, float Width, bool& bCut)
	{
		TArray<FString> Words; S.ParseIntoArrayWS(Words);
		int32 Lines = 1; FString Now;
		for (const FString& W : Words)
		{
			const FString Try = Now.IsEmpty() ? W : Now + TEXT(" ") + W;
			if (Measure(Try, Font) <= Width) { Now = Try; continue; }
			if (Measure(W, Font) > Width) bCut = true;
			if (!Now.IsEmpty()) ++Lines;
			Now = W;
		}
		return Lines;
	}
	float LineHeight(const S47NpcPanel::FLine& L, const FString& Speaker, const FFonts& F, bool& bCut)
	{
		const FSlateFontInfo& Font = L.bSpoken ? F.Spoken : F.Narr;
		float H = Wrapped(L.bSpoken ? Quoted(L.Text) : L.Text, Font, F.TextW, bCut) * LineH(Font) + P(L.bSpoken ? 8 : 9);
		if (L.bSpoken && !L.Who.IsEmpty() && L.Who != Speaker) H += LineH(F.Who, 1.f) + P(8);
		return H;
	}
	float ChoiceHeight(const FString& Label, const FFonts& F, bool& bCut)
	{
		const float W = F.TextW - P(20) - P(40) - P(20) - Measure(TEXT("ENTER"), F.Key) - P(26) - Measure(TEXT("-$0.25"), F.Key);
		return Wrapped(Label, F.Choice, W, bCut) * LineH(F.Choice, 1.f) + P(14);
	}
	// the frame, the rule and the hints under the choices
	float Frame(const FFonts& F) { return P(PadTop + PadBottom) + P(10) + 1.f + P(6) + LineH(F.Key, 1.f) + P(10); }
	// A long talk in pages that each fit the band: the last page holds the choices and as many of the last lines as fit with them, the
	// pages before it a "go on" key each. Out: the page of each line. Returns the number of pages; bCut: a word wider than the column.
	int32 Paginate(const S47NpcPanel::FPanel& Panel, const FFonts& F, TArray<int32>& OutPage, bool& bCut, float* OutTallest = nullptr)
	{
		const FString Speaker = Panel.Speaker.IsEmpty() ? S47NpcPanel::SpeakerOf(Panel.Title) : Panel.Speaker;
		TArray<float> H; for (const S47NpcPanel::FLine& L : Panel.Lines) H.Add(LineHeight(L, Speaker, F, bCut));
		float Choices = 0; for (const S47NpcPanel::FChoice& Ch : Panel.Choices) Choices += ChoiceHeight(Ch.Label, F, bCut);
		const float Room = S47NpcPanel::MaxHeight - Frame(F);
		const float GoOn = ChoiceHeight(TEXT("Go on"), F, bCut);
		OutPage.Init(0, H.Num());
		// the last page, from the end: the lines that fit over the choices (none, when the choices fill it)
		int32 FirstOfLast = H.Num(); float Last = Choices;
		while (FirstOfLast > 0 && Last + H[FirstOfLast - 1] <= Room) { Last += H[FirstOfLast - 1]; --FirstOfLast; }
		// the pages before it, from the start
		int32 Page = 0; float Now = GoOn, Tallest = Last;
		for (int32 I = 0; I < FirstOfLast; ++I)
		{
			if (Now + H[I] > Room && Now > GoOn) { Tallest = FMath::Max(Tallest, Now); ++Page; Now = GoOn; }
			Now += H[I]; OutPage[I] = Page;
		}
		if (FirstOfLast > 0) { Tallest = FMath::Max(Tallest, Now); ++Page; }
		for (int32 I = FirstOfLast; I < H.Num(); ++I) OutPage[I] = Page;
		if (OutTallest) *OutTallest = Tallest + Frame(F);
		return Page + 1;
	}
}

// The band: it takes the keys while none of its keys has them and hands them to the lit one (as S47Kit's shell does); A, Enter or
// Space while a line is still being typed shows it all instead of picking; B or Esc closes; 1 to 9 pick a choice on the last page.
class SS47NpcBand : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47NpcBand) {}
		SLATE_ARGUMENT(TFunction<void()>, OnBack)
		SLATE_ARGUMENT(TSharedPtr<FReveal>, Reveal)
		SLATE_ARGUMENT(TArray<TFunction<void()>>, Picks)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()
	void Construct(const FArguments& In)
	{
		OnBack = In._OnBack; Reveal = In._Reveal; Picks = In._Picks;
		ChildSlot[In._Content.Widget];
	}
	// the next page: its key takes the keys (the one that was lit is hidden now)
	void TurnPage()
	{
		if (!Reveal.IsValid() || Reveal->Last()) return;
		Reveal->Next();
		if (FSlateApplication::IsInitialized())
			if (const TSharedPtr<SWidget> Key = S47Kit::DefaultFocus(ChildSlot.GetWidget())) FSlateApplication::Get().SetAllUserFocus(Key, EFocusCause::Navigation);
	}
	virtual bool SupportsKeyboardFocus() const override { return !FSlateApplication::IsInitialized() || !HasFocusedDescendants(); }
	virtual FReply OnFocusReceived(const FGeometry& G, const FFocusEvent& E) override
	{
		if (const TSharedPtr<SWidget> Key = S47Kit::DefaultFocus(ChildSlot.GetWidget())) return FReply::Handled().SetUserFocus(Key.ToSharedRef(), EFocusCause::Navigation);
		return FReply::Handled();
	}
	virtual FReply OnPreviewKeyDown(const FGeometry& G, const FKeyEvent& E) override
	{
		if (!IsAccept(E)) return FReply::Unhandled();
		if (E.IsRepeat()) return FReply::Handled();
		// the line still being typed: the first press shows all of it (it does not pick the lit key)
		if (Reveal.IsValid() && !Reveal->Done()) { Reveal->bAll = true; return FReply::Handled(); }
		return FReply::Unhandled();
	}
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override
	{
		if (IsBack(E)) { if (!E.IsRepeat()) { const TFunction<void()> Fn = OnBack; if (Fn) Fn(); } return FReply::Handled(); }
		const int32 N = NumberOf(E.GetKey());
		if (N >= 0 && !E.IsRepeat() && Reveal.IsValid())
		{
			if (!Reveal->Last()) { if (N == 0) TurnPage(); return FReply::Handled(); }
			if (Picks.IsValidIndex(N)) { const TFunction<void()> Fn = Picks[N]; if (Fn) Fn(); return FReply::Handled(); }
		}
		if (IsAccept(E) && !E.IsRepeat() && !HasFocusedDescendants())
			if (const TSharedPtr<SWidget> Key = S47Kit::DefaultFocus(ChildSlot.GetWidget())) { Key->OnKeyDown(G, E); Key->OnKeyUp(G, E); return FReply::Handled(); }
		return FReply::Unhandled();
	}
	virtual FNavigationReply OnNavigation(const FGeometry& G, const FNavigationEvent& E) override
	{
		if (!HasFocusedDescendants())
			if (const TSharedPtr<SWidget> Key = S47Kit::DefaultFocus(ChildSlot.GetWidget())) return FNavigationReply::Explicit(Key);
		return FNavigationReply::Stop();
	}
private:
	TFunction<void()> OnBack;
	TSharedPtr<FReveal> Reveal;
	TArray<TFunction<void()>> Picks;
};

namespace
{
	// One key of the list: its number, the label, a cost tag, and the key that picks it while it is lit (A on the pad, Enter).
	TSharedRef<SButton> ChoiceKey(int32 Number, const FString& Label, bool bBye, const FString& Cost, TFunction<void()> Do)
	{
		const TSharedRef<TWeakPtr<SButton>> Self = MakeShared<TWeakPtr<SButton>>();
		const auto Lit = [Self] { const TSharedPtr<SButton> B = Self->Pin(); return B.IsValid() && (B->HasAnyUserFocus().IsSet() || B->IsHovered()); };
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, P(10), 0)
			[
				SNew(SBox).WidthOverride(P(30))
				[
					SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d."), Number))).Font(Term(ChoicePxMock))
					.ColorAndOpacity_Lambda([Lit] { return FSlateColor(Lit() ? LitInk() : Muted()); })
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Label)).Font(Type(ChoicePxMock)).AutoWrapText(true)
				.ColorAndOpacity_Lambda([Lit, bBye] { return FSlateColor(Lit() ? LitInk() : bBye ? Narration() : Spoken()); })
			];
		if (!Cost.IsEmpty())
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(P(10), 0, 0, 0)
			[
				SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, C(0xffb052, .8f), 1.f, 2.f)).Padding(FMargin(P(6), 0))
				[
					SNew(STextBlock).Text(FText::FromString(Cost)).Font(Term(KeyPx)).ColorAndOpacity_Lambda([Lit] { return FSlateColor(Lit() ? LitInk() : Amber()); })
				]
			];
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(P(10), 0, 0, 0)
		[
			SNew(SBox).Visibility_Lambda([Lit] { return Lit() ? EVisibility::Visible : EVisibility::Hidden; })
			[
				SNew(SBorder).BorderImage(Box(LitInk())).Padding(FMargin(P(7), 0))
				[
					SNew(STextBlock).Text_Lambda([] { return FText::FromString(S47Gamepad::UsingGamepad() ? TEXT("A") : TEXT("ENTER")); }).Font(Term(KeyPx)).ColorAndOpacity(Amber())
				]
			]
		];
		const TSharedRef<SButton> Key = SNew(SButton).ButtonStyle(PlainStyle()).ContentPadding(FMargin(0))
			.OnClicked_Lambda([Do] { if (Do) Do(); return FReply::Handled(); })
			[
				SNew(SBorder).BorderImage(Box(FLinearColor::White)).Padding(FMargin(P(10), P(5)))
				.BorderBackgroundColor_Lambda([Lit] { return FSlateColor(Lit() ? Amber() : FLinearColor(1, 1, 1, 0)); })
				[Row]
			];
		*Self = Key;
		return Key;
	}
}

TSharedRef<SWidget> S47NpcPanel::Build(US47UI* UI, const FPanel& Panel, TFunction<void()> Back)
{
	const FString Speaker = Panel.Speaker.IsEmpty() ? SpeakerOf(Panel.Title) : Panel.Speaker;
	const FString Place = Panel.Speaker.IsEmpty() ? PlaceOf(Panel.Title) : Panel.Title;
	const TSharedPtr<FReveal> Reveal = MakeShared<FReveal>();
	Reveal->Start = FReveal::Now();
	// the pages, measured with the type as it is drawn now on a 16:9 screen (the band's own width at most)
	const FFonts Fonts = FontsFor(1920.f, true);
	bool bCut = false;
	Reveal->Pages = Paginate(Panel, Fonts, Reveal->PageOf, bCut);

	// ---- the lines, each shown on its own page ----
	const TSharedRef<SVerticalBox> LinesCol = SNew(SVerticalBox);
	FString LastWho;
	int32 LastPage = -1;
	for (int32 I = 0; I < Panel.Lines.Num(); ++I)
	{
		const FLine& L = Panel.Lines[I];
		const FString Text = L.bSpoken ? Quoted(L.Text) : L.Text.TrimStartAndEnd();
		Reveal->Len.Add(Text.Len()); Reveal->Typed.Add(L.bSpoken);
		const int32 Index = I;
		const auto Here = [Reveal, Index] { return Reveal->Here(Index) ? EVisibility::Visible : EVisibility::Collapsed; };
		if (Reveal->PageOf[I] != LastPage) { LastPage = Reveal->PageOf[I]; LastWho.Reset(); }
		// another speaker than the band's (YOU, somebody else in the room): a small name over the line, once a turn
		if (L.bSpoken && !L.Who.IsEmpty() && L.Who != Speaker && L.Who != LastWho)
			LinesCol->AddSlot().AutoHeight().Padding(0, P(8), 0, 0)
			[
				SNew(STextBlock).Visibility_Lambda(Here).Text(FText::FromString(L.Who)).Font(Term(WhoPx, 1.f)).ColorAndOpacity(L.Who == TEXT("YOU") ? Muted() : Amber())
			];
		LastWho = L.bSpoken ? L.Who : FString();
		const FSlateFontInfo Font = L.bSpoken ? Type(SpokenPx) : Type(NarrationPx);
		const FLinearColor Ink = L.bSpoken ? Spoken() : Narration();
		// the whole text, unseen, keeps the line's room while it is typed (nothing below jumps); the typed part over it
		const TSharedRef<STextBlock> Full = SNew(STextBlock).Text(FText::FromString(Text)).Font(Font).ColorAndOpacity(FLinearColor::Transparent)
			.AutoWrapText(true).LineHeightPercentage(1.12f);
		Full->AddMetadata(MakeShared<FS47WrapMark>());
		const TSharedRef<STextBlock> Typed = SNew(STextBlock)
			.Text_Lambda([Reveal, Text, Index] { return FText::FromString(Text.Left(Reveal->Shown(Index))); })
			.Font(Font).ColorAndOpacity(Ink).AutoWrapText(true).LineHeightPercentage(1.12f);
		Typed->AddMetadata(MakeShared<FS47WrapMark>());
		LinesCol->AddSlot().AutoHeight().Padding(0, P(L.bSpoken ? 4 : 7), 0, P(L.bSpoken ? 4 : 2))
		[
			SNew(SOverlay).Visibility_Lambda(Here)
			+ SOverlay::Slot()[S47Kit::Readable(Full)]
			+ SOverlay::Slot()[S47Kit::Unread(Typed)]
		];
	}

	// ---- the keys: "Go on" on a page with more to come, the choices on the last ----
	const TSharedRef<SVerticalBox> ChoiceCol = SNew(SVerticalBox);
	const TSharedRef<TWeakPtr<SS47NpcBand>> BandRef = MakeShared<TWeakPtr<SS47NpcBand>>();
	{
		const TSharedRef<SButton> GoOn = ChoiceKey(1, TEXT("Go on"), false, FString(), [BandRef] { if (const TSharedPtr<SS47NpcBand> B = BandRef->Pin()) B->TurnPage(); });
		S47Kit::Default(GoOn);
		ChoiceCol->AddSlot().AutoHeight().Padding(0, P(2))[SNew(SBox).Visibility_Lambda([Reveal] { return Reveal->Last() ? EVisibility::Collapsed : EVisibility::Visible; })[GoOn]];
	}
	TArray<TFunction<void()>> Picks;
	const TSharedRef<SVerticalBox> Last = SNew(SVerticalBox);
	for (int32 I = 0; I < Panel.Choices.Num(); ++I)
	{
		const FChoice& Ch = Panel.Choices[I];
		Picks.Add(Ch.Do);
		const TSharedRef<SButton> Key = ChoiceKey(I + 1, Ch.Label, Ch.bBye, CostOf(Ch.Cents), Ch.Do);
		if (I == 0) S47Kit::Default(Key);
		Last->AddSlot().AutoHeight().Padding(0, P(2))[Key];
	}
	ChoiceCol->AddSlot().AutoHeight()[SNew(SBox).Visibility_Lambda([Reveal] { return Reveal->Last() ? EVisibility::Visible : EVisibility::Collapsed; })[Last]];

	// ---- Close, on B ----
	const TSharedRef<SButton> CloseKey = SNew(SButton).ButtonStyle(PlainStyle()).ContentPadding(FMargin(P(6), P(2)))
		.OnClicked_Lambda([Back] { if (Back) Back(); return FReply::Handled(); })
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, P(6), 0)
			[
				SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, C(0x5d584e), 1.f, 2.f)).Padding(FMargin(P(6), 0))
				[
					SNew(STextBlock).Text_Lambda([] { return FText::FromString(S47Gamepad::UsingGamepad() ? TEXT("B") : TEXT("ESC")); }).Font(Term(KeyPx)).ColorAndOpacity(Paper())
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("Close"))).Font(Term(KeyPx, 1.f)).ColorAndOpacity(Hint())
			]
		];
	CloseKey->AddMetadata(MakeShared<FS47DefaultMark>(true));
	const TSharedRef<SWidget> Hints = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Term(KeyPx, 1.f)).ColorAndOpacity(Hint())
			.Text_Lambda([Reveal, bAny = Panel.Choices.Num() > 0]
			{
				const bool bPad = S47Gamepad::UsingGamepad();
				FString Page = Reveal->Pages > 1 ? FString::Printf(TEXT("%d / %d    "), Reveal->Page + 1, Reveal->Pages) : FString();
				if (!Reveal->Done()) return FText::FromString(Page + (bPad ? TEXT("A  SHOW ALL") : TEXT("ENTER  SHOW ALL")));
				if (!Reveal->Last()) return FText::FromString(Page + (bPad ? TEXT("A  GO ON") : TEXT("ENTER  GO ON")));
				return FText::FromString(Page + (!bAny ? FString() : bPad ? TEXT("D-PAD  CHOOSE    A  SELECT") : TEXT("1-9 OR ARROWS  CHOOSE    ENTER  SELECT")));
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[CloseKey];

	// ---- the name on the left ----
	const TSharedRef<SVerticalBox> NameCol = SNew(SVerticalBox);
	if (Panel.Portrait)
		if (const FSlateBrush* Pic = Picture(Panel.Portrait))
			NameCol->AddSlot().AutoHeight().Padding(0, 0, 0, P(8))[SNew(SBox).WidthOverride(P(120)).HeightOverride(P(150))[SNew(SImage).Image(Pic)]];
	NameCol->AddSlot().AutoHeight()
	[
		SNew(STextBlock).Text(FText::FromString(Speaker.IsEmpty() ? Place.ToUpper() : Speaker.ToUpper())).Font(Display(NamePx, 1.f)).ColorAndOpacity(Amber()).AutoWrapText(true)
	];
	if (!Speaker.IsEmpty() && !Place.IsEmpty())
		NameCol->AddSlot().AutoHeight().Padding(0, P(4), 0, 0)
		[
			SNew(STextBlock).Text(FText::FromString(Place.ToUpper())).Font(Term(PlacePx, 1.f)).ColorAndOpacity(Muted()).AutoWrapText(true)
		];

	// (the scroll box only in case a page is still taller than the band: a text size above the default)
	const TSharedRef<SVerticalBox> Right = SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SScrollBox) + SScrollBox::Slot()[LinesCol] + SScrollBox::Slot()[UI ? UI->DescriptionReadings(LinesCol) : SNullWidget::NullWidget]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, P(10), 0, 0)[ChoiceCol]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, P(10), 0, 0)
		[
			SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Box(Rule()))]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, P(6), 0, 0)[Hints];
	S47Kit::FirstFrameWrap(Right, Fonts.TextW);

	TSharedPtr<SS47NpcBand> Band;
	SAssignNew(Band, SS47NpcBand).OnBack(Back).Reveal(Reveal).Picks(Picks)
	[
		SNew(SBorder).BorderImage(Box(FLinearColor::Transparent))
		.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(Gutter, 12.f, Gutter, P(36)))
		// a click on the scene above closes, as a Kit panel's dark around it did
		.OnMouseButtonDown_Lambda([Back](const FGeometry&, const FPointerEvent&) { if (Back) Back(); return FReply::Handled(); })
		[
			SNew(SBox).WidthOverride(MaxWidth).MaxDesiredHeight(MaxHeight)
			[
				SNew(SBorder).BorderImage(Box(BandFill(), Rule(), 1.f))
				.Padding(FMargin(P(PadX), P(PadTop), P(PadX), P(PadBottom)))
				// a click on the band shows a line being typed at once (and closes nothing)
				.OnMouseButtonDown_Lambda([Reveal](const FGeometry&, const FPointerEvent&) { Reveal->bAll = true; return FReply::Handled(); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, P(ColumnGap), 0)
					[
						SNew(SBox).WidthOverride(NameColumn)[NameCol]
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, P(ColumnGap), 0)
					[
						SNew(SBox).WidthOverride(1.f)[SNew(SBorder).BorderImage(Box(Rule()))]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f)[Right]
				]
			]
		]
	];
	*BandRef = Band;
	return Band.ToSharedRef();
}

void S47NpcPanel::Open(US47UI* UI, const FPanel& Panel, TFunction<void()> OnClose)
{
	if (!UI) return;
	if (!On())
	{
		// as the call sites built it: the narration on paper, a spoken line as "WHO: text", the choices as the Kit's keys
		TArray<S47Kit::FW> Rows;
		for (const FLine& L : Panel.Lines)
			Rows.Add(!L.bSpoken ? S47Kit::Paper(L.Text) : S47Kit::Text(L.Who.IsEmpty() ? L.Text : L.Who + TEXT(": ") + L.Text));
		for (const FChoice& Ch : Panel.Choices) { const TFunction<void()> Do = Ch.Do; Rows.Add(S47Kit::Button(Ch.Label, [Do] { if (Do) Do(); })); }
		OpenSpeakerNow.Reset(); OpenBand.Reset();
		UI->Open(S47Kit::Shell(UI, Panel.Title, S47Kit::Col(Rows), Panel.OldWidth), MoveTemp(OnClose));
		return;
	}
	const TWeakObjectPtr<US47UI> Ui = UI;
	const TSharedRef<SWidget> W = Build(UI, Panel, [Ui] { if (Ui.IsValid()) Ui->Close(); });
	OpenSpeakerNow = Panel.Speaker.IsEmpty() ? SpeakerOf(Panel.Title) : Panel.Speaker;
	OpenBand = W;
	UI->Open(W, MoveTemp(OnClose));
}

void S47NpcPanel::OpenTexts(US47UI* UI, const FString& Title, const TArray<FString>& Texts, TArray<FChoice> Choices, float OldWidth)
{
	FPanel Band; Band.Title = Title; Band.OldWidth = OldWidth; Band.Choices = MoveTemp(Choices);
	const FString Speaker = SpeakerOf(Title);
	for (const FString& T : Texts) Band.Lines.Append(Split(T, Speaker));
	const FString Pic = Speaker == TEXT("THE SHOP MAN") ? FString(TEXT("portrait_souvenir_man")) : S47Panels::PortraitOf(Speaker);
	Band.Portrait = Pic.IsEmpty() ? nullptr : S47Image::Art(Pic);
	Open(UI, Band);
}

FString S47NpcPanel::OpenSpeaker() { return OpenBand.IsValid() ? OpenSpeakerNow : FString(); }

float S47NpcPanel::ChoicePx(int32 ScreenH)
{
	// S47Game::Type(Px) is S47Style::Body(Px * U), at least the controller's floor (26), then the DPI curve (height over 1080)
	return S47Style::TextPx(ChoicePxMock * S47Game::U, 1.f, true) * float(ScreenH) / 1080.f;
}

bool S47NpcPanel::Fits(const FPanel& Panel, int32 ScreenW, int32 ScreenH, FString& Why)
{
	// The DPI curve: Slate units are the screen over its height / 1080, so the band is the same at 720p and 1440p (16:9); the type at
	// the controller's floor (the TV).
	const float DesignW = float(ScreenW) / (float(ScreenH) / 1080.f);
	const FFonts F = FontsFor(DesignW, false);
	bool bCut = false; float Tallest = 0; TArray<int32> PageOf;
	const int32 Pages = Paginate(Panel, F, PageOf, bCut, &Tallest);
	if (bCut) { Why = TEXT("a word wider than the band's text column"); return false; }
	if (Tallest > MaxHeight) { Why = FString::Printf(TEXT("a page %.0f units high, the band holds %.0f"), Tallest, MaxHeight); return false; }
	Why = FString::Printf(TEXT("%d page%s, the tallest %.0f of %.0f units, text column %.0f"), Pages, Pages == 1 ? TEXT("") : TEXT("s"), Tallest, MaxHeight, F.TextW);
	return true;
}

bool S47NpcPanel::On() { return CVarNpcPanelV2.GetValueOnGameThread() != 0; }

FString S47NpcPanel::SpeakerOf(const FString& Title)
{
	FString Left, Right;
	return Title.Split(TEXT(" / "), &Left, &Right) ? Right.TrimStartAndEnd() : FString();
}

FString S47NpcPanel::PlaceOf(const FString& Title)
{
	FString Left, Right;
	return Title.Split(TEXT(" / "), &Left, &Right) ? Left.TrimStartAndEnd() : Title.TrimStartAndEnd();
}

TArray<S47NpcPanel::FLine> S47NpcPanel::Split(const FString& Text, const FString& DefaultWho)
{
	TArray<FLine> Out;
	const FString T = Text.TrimStartAndEnd();
	if (T.IsEmpty()) return Out;
	// "THE DEPUTY: ..." and THE WAITRESS: "...": a speaker's line (S47Game::SplitCaption's rule for a caption's speaker)
	FString Who, Said;
	S47Game::SplitCaption(T, Who, Said);
	if (!Who.IsEmpty())
	{
		FString Line = Said.TrimStartAndEnd();
		if (Line.Len() >= 2 && Line.StartsWith(TEXT("\"")) && Line.EndsWith(TEXT("\"")) && Line.Mid(1, Line.Len() - 2).Find(TEXT("\"")) == INDEX_NONE) Line = Line.Mid(1, Line.Len() - 2);
		Out.Add({ Who, Line, true });
		return Out;
	}
	// narration with "quoted" words in it: the narration, the quote, the narration after it. The parts outside the quote marks and
	// inside them, in turn; a quote that is not somebody speaking (a sign's words, all capitals, or words the sentence runs on through)
	// stays in the narration with its marks.
	TArray<FString> Parts;
	for (int32 At = 0;;)
	{
		const int32 Open = T.Find(TEXT("\""), ESearchCase::CaseSensitive, ESearchDir::FromStart, At);
		const int32 Close = Open == INDEX_NONE ? INDEX_NONE : T.Find(TEXT("\""), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open + 1);
		if (Close == INDEX_NONE) { Parts.Add(T.Mid(At)); break; }
		Parts.Add(T.Mid(At, Open - At)); Parts.Add(T.Mid(Open + 1, Close - Open - 1));
		At = Close + 1;
	}
	FString Buf;
	auto Flush = [&Out, &Buf] { const FString N = Buf.TrimStartAndEnd(); if (!N.IsEmpty()) Out.Add({ FString(), N, false }); Buf.Reset(); };
	for (int32 I = 0; I < Parts.Num(); ++I)
	{
		if (I % 2 == 0) { Buf += Parts[I]; continue; }
		const FString Quote = Parts[I].TrimStartAndEnd();
		const FString After = Parts.IsValidIndex(I + 1) ? Parts[I + 1].TrimStartAndEnd() : FString();
		bool bLower = false; for (const TCHAR Ch : Quote) bLower |= FChar::IsLower(Ch);
		const TCHAR End = Quote.Len() ? Quote[Quote.Len() - 1] : TEXT(' ');
		FString Next; After.Split(TEXT(" "), &Next, nullptr); if (Next.IsEmpty()) Next = After;
		Next = Next.ToLower().TrimChar(TEXT(','));
		static const TCHAR* const Says[] = { TEXT("he"), TEXT("she"), TEXT("they"), TEXT("i"), TEXT("says"), TEXT("said"), TEXT("asks"), TEXT("asked") };
		bool bSays = false; for (const TCHAR* Word : Says) bSays |= Next == Word;
		const bool bSpeech = bLower && (End == TEXT('.') || End == TEXT('?') || End == TEXT('!') || End == TEXT(',') || End == TEXT('-'))
			&& (After.IsEmpty() || FChar::IsUpper(After[0]) || bSays);
		if (!bSpeech) { Buf += TEXT("\"") + Parts[I] + TEXT("\""); continue; }
		Flush();
		Out.Add({ DefaultWho, Quote, true });
	}
	Flush();
	return Out;
}

FString S47NpcPanel::CostOf(int32 Cents)
{
	if (Cents == 0) return FString();
	const int32 A = FMath::Abs(Cents);
	return FString::Printf(TEXT("%s$%d.%02d"), Cents > 0 ? TEXT("-") : TEXT("+"), A / 100, A % 100);
}

S47NpcPanel::FChoice S47NpcPanel::DinerTip(int32 ChangeCents, int32 BudgetDollars)
{
	int32 Dollars = 0, After = 0;
	const int32 Paid = FS47Fatigue::TipOf(25, ChangeCents, BudgetDollars, Dollars, After);
	FChoice Ch; Ch.Cents = Paid;
	Ch.Label = Paid >= 25 ? TEXT("Leave a quarter and go") : Paid > 0 ? TEXT("Leave what you have and go") : TEXT("Leave");
	return Ch;
}

bool S47NpcPanel::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const FString& What) { bOk &= bPass; Lines.Add(FString(bPass ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("npc panel: ") + What); };
	// narration and speech apart, the words unchanged
	{
		const TArray<FLine> A = Split(TEXT("THE DEPUTY: I'm on my lunch. Anything for a file, bring it by the office this afternoon."));
		const TArray<FLine> B = Split(TEXT("THE WAITRESS: \"She went in the cafe and came out with the pie.\""));
		const TArray<FLine> D = Split(TEXT("Reads behind the night window. \"Cold one tonight.\""), TEXT("THE ATTENDANT"));
		const TArray<FLine> E = Split(TEXT("MESA DINER. Nobody at the counter. The cook leans out through the hatch, pours you a cup from the kitchen pot and goes back to the grill without a word. The counter is the waitress's from about seven at night."));
		const TArray<FLine> F = Split(TEXT("Locked, with a night window and a bell. Taped inside the glass: SEEN LIGHTS? CALL THE NIGHT LINE."));
		const TArray<FLine> G = Split(TEXT("A flyer: \"SEEN LIGHTS?\" in red, and under it the number. \"Call any time,\" he says."), TEXT("THE ATTENDANT"));
		const TArray<FLine> H = Split(TEXT("A card in the frame: \"Back soon\" in ballpoint."));
		Check(A.Num() == 1 && A[0].bSpoken && A[0].Who == TEXT("THE DEPUTY") && A[0].Text.StartsWith(TEXT("I'm on my lunch.")),
			TEXT("\"THE DEPUTY: ...\" is the deputy's spoken line"));
		Check(B.Num() == 1 && B[0].bSpoken && B[0].Who == TEXT("THE WAITRESS") && B[0].Text == TEXT("She went in the cafe and came out with the pie."),
			TEXT("THE WAITRESS: \"...\" is hers, without the quote marks"));
		Check(D.Num() == 2 && !D[0].bSpoken && D[0].Text == TEXT("Reads behind the night window.") && D[1].bSpoken && D[1].Who == TEXT("THE ATTENDANT") && D[1].Text == TEXT("Cold one tonight."),
			TEXT("narration with a quoted line: the narration, then the line, said by the panel's speaker"));
		Check(E.Num() == 1 && !E[0].bSpoken && E[0].Text.Len() > 200, TEXT("the cook's hatch paragraph has nobody speaking: all narration, whole"));
		Check(F.Num() == 1 && !F[0].bSpoken, TEXT("a sign's words in running narration stay narration"));
		Check(G.Num() == 3 && !G[0].bSpoken && G[0].Text.Contains(TEXT("\"SEEN LIGHTS?\" in red")) && G[1].bSpoken && G[1].Text == TEXT("Call any time,") && !G[2].bSpoken && G[2].Text == TEXT("he says."),
			TEXT("a quoted sign is narration, a quoted remark after it is speech, and the narration after that"));
		Check(H.Num() == 1 && !H[0].bSpoken && H[0].Text.Contains(TEXT("\"Back soon\"")), TEXT("words the sentence runs on through are narration, marks and all"));
		// the words are all still there, in order
		FString Joined; for (const FLine& L : D) Joined += L.Text;
		Check(Joined.Replace(TEXT(" "), TEXT("")) == FString(TEXT("Reads behind the night window.Cold one tonight.")).Replace(TEXT(" "), TEXT("")), TEXT("splitting changes no word"));
	}
	// TIP-TRUE-20261124: a tag only where the code takes the money: from the choice's cents, never from its words; the quarter at the
	// Mesa through the coffee's own cash (FS47Fatigue::TipOf: the change, a dollar broken, never below nothing)
	{
		FChoice Plain; Plain.Label = TEXT("Leave a quarter and go");
		int32 D1 = 0, A1 = 0, D2 = 0, A2 = 0, D3 = 0, A3 = 0, D4 = 0, A4 = 0;
		const int32 P1 = FS47Fatigue::TipOf(25, 40, 0, D1, A1), P2 = FS47Fatigue::TipOf(25, 10, 3, D2, A2), P3 = FS47Fatigue::TipOf(25, 10, 0, D3, A3), P4 = FS47Fatigue::TipOf(25, 0, 0, D4, A4);
		Check(CostOf(Plain.Cents).IsEmpty() && CostOf(25) == TEXT("-$0.25") && CostOf(10) == TEXT("-$0.10") && CostOf(-300) == TEXT("+$3.00"),
			TEXT("a tag comes only from what the choice charges (a label with a quarter in it and no charge has none)"));
		Check(P1 == 25 && D1 == 0 && A1 == 15 && P2 == 25 && D2 == 1 && A2 == 85 && P3 == 10 && D3 == 0 && A3 == 0 && P4 == 0 && D4 == 0 && A4 == 0,
			TEXT("the quarter is paid from the change, a dollar broken when short, what is left when there is no dollar, nothing below $0"));
		Check(DinerTip(40, 0).Label == TEXT("Leave a quarter and go") && DinerTip(40, 0).Cents == 25 && DinerTip(10, 0).Label == TEXT("Leave what you have and go") && DinerTip(10, 0).Cents == 10
			&& DinerTip(0, 0).Label == TEXT("Leave") && DinerTip(0, 0).Cents == 0 && DinerTip(0, 2).Cents == 25,
			TEXT("the Mesa's quarter reads as what it takes: a quarter, what you have, or a plain leave with no tag"));
	}
	Check(SpeakerOf(TEXT("MESA DINER / THE COOK")) == TEXT("THE COOK") && PlaceOf(TEXT("MESA DINER / THE COOK")) == TEXT("MESA DINER") && SpeakerOf(TEXT("MESA DINER")).IsEmpty(),
		TEXT("the speaker's name on the left comes from the title"));
	Check(ChoicePx(1440) >= 32.f, FString::Printf(TEXT("choices at %.1f px on a 1440p TV (at least 32)"), ChoicePx(1440)));
	// Every page of every talk the town's people have (FS47Predecessor's: the first page and each topic's, with the other topics and
	// the way out under it) and the Mesa's counter, at 1280 x 720 and 2560 x 1440: no line cut, the band within its height.
	{
		TArray<FPanel> Pages;
		auto Choices = [](const TArray<S47PredecessorText::FTopic>& Topics, const TCHAR* Skip)
		{
			TArray<FChoice> Out;
			for (const S47PredecessorText::FTopic& Q : Topics) if (!Skip || FCString::Strcmp(Q.Id, Skip) != 0) Out.Add({ FString(Q.Label), nullptr, false });
			Out.Add({ FString(TEXT("Leave it there")), nullptr, true });
			return Out;
		};
		for (const S47PredecessorText::FPerson& Person : S47PredecessorText::People())
		{
			auto Page = [&](const TArray<S47PredecessorText::FSay>& Says, const TCHAR* Skip)
			{
				FPanel Pg; Pg.Title = Person.Title; Pg.Choices = Choices(Person.Topics, Skip);
				for (const S47PredecessorText::FSay& L : Says) Pg.Lines.Add({ FString(L.Who), FString(L.Line), FCString::Strlen(L.Who) > 0 });
				// (and the day's one thing from town, a long one)
				Pg.Lines.Add({ SpeakerOf(Pg.Title), TEXT("The deputy's car was out on the old grade till two in the morning. Nobody's saying what for, and I'm not asking."), true });
				Pages.Add(Pg);
			};
			Page(Person.First, nullptr);
			for (const S47PredecessorText::FTopic& Q : Person.Topics) Page(Q.Says, Q.Id);
		}
		for (const double Hour : { 9., 14. })
		{
			FPanel Pg; Pg.Title = TEXT("MESA DINER / THE COOK"); Pg.Lines = Split(FS47Townsfolk::DinerLine(TEXT("cook"), Hour), TEXT("THE COOK"));
			Pg.Lines.Append(Split(FS47Townsfolk::DinerLine(FString(), Hour)));
			Pg.Choices.Add({ FString(TEXT("Leave a quarter and go")), nullptr, false });
			Pages.Add(Pg);
		}
		int32 Fit = 0; FString Bad;
		for (const FPanel& Pg : Pages)
			for (const FIntPoint Screen : { FIntPoint(1280, 720), FIntPoint(2560, 1440) })
			{
				FString Why;
				if (Fits(Pg, Screen.X, Screen.Y, Why)) ++Fit;
				else if (Bad.Len() < 400) Bad += FString::Printf(TEXT(" [%s, %dx%d: %s]"), *Pg.Title, Screen.X, Screen.Y, *Why);
			}
		Check(Pages.Num() > 20 && Fit == Pages.Num() * 2, FString::Printf(TEXT("%d of %d talk pages shown whole at 1280x720 and 2560x1440 (%s)%s"),
			Fit, Pages.Num() * 2, FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer() ? TEXT("font measure") : TEXT("character bound"), *Bad));
	}
	return bOk;
}
