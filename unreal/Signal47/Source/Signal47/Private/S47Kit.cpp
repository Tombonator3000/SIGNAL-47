#include "S47Kit.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "S47UI.h"
#include "S47Gamepad.h"
#include "SS47Widgets.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SCompoundWidget.h"
#include "Framework/Application/SlateApplication.h"

// Sizes: the web version's CSS pixels times this, as the HUD's text (a 1080p screen reads them
// at about the size the browser draws them at its default zoom).
static constexpr float PX = 1.25f;

FLinearColor S47Kit::Css(uint32 Rgb, float A)
{
	FLinearColor C = FLinearColor::FromSRGBColor(FColor((Rgb >> 16) & 255, (Rgb >> 8) & 255, Rgb & 255));
	C.A = A;
	return C;
}

namespace
{
	using namespace S47Kit;

	const FSlateBrush* Box(const FLinearColor& Fill, const FLinearColor& Line, float LineW = 1.f)
	{
		// brushes live for the session; a handful of colours in all
		static TMap<FString, TSharedPtr<FSlateBrush>> Cache;
		const FString Key = Fill.ToString() + Line.ToString() + FString::SanitizeFloat(LineW);
		TSharedPtr<FSlateBrush>& B = Cache.FindOrAdd(Key);
		if (!B.IsValid()) B = MakeShared<FSlateRoundedBoxBrush>(Fill, 0.f, Line, LineW);
		return B.Get();
	}

	const FButtonStyle* ButtonStyle(const FLinearColor& Line, float Fill, float FillHover)
	{
		static TMap<FString, TSharedPtr<FButtonStyle>> Cache;
		const FString Key = Line.ToString() + FString::SanitizeFloat(Fill);
		TSharedPtr<FButtonStyle>& S = Cache.FindOrAdd(Key);
		if (!S.IsValid())
		{
			S = MakeShared<FButtonStyle>();
			const FLinearColor F = Css(0xffc896, Fill), H = Css(0xffc896, FillHover);
			S->SetNormal(*Box(F, Line)).SetHovered(*Box(H, Line)).SetPressed(*Box(H, Line)).SetDisabled(*Box(Css(0x808080, 0.03f), Line * FLinearColor(1, 1, 1, 0.4f)));
			S->SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
		}
		return S.Get();
	}

	FSlateFontInfo Term(float Px) { return S47Style::Mono(Px * PX); }
	FSlateFontInfo Type(float Px) { return S47Style::Body(Px * PX); }

	// the knobs' range inputs: the core slider with a track thick enough to see on the dark panel
	const FSliderStyle& KnobStyle()
	{
		static FSliderStyle S = []
		{
			// (the track a plain bar the bar colour tints, the thumb a round knob the handle colour tints)
			FSliderStyle X = FCoreStyle::Get().GetWidgetStyle<FSliderStyle>("Slider");
			const FSlateColorBrush Bar(FLinearColor::White);
			const FSlateRoundedBoxBrush Thumb(FLinearColor::White, 8.f * PX, FVector2f(16.f * PX, 16.f * PX));
			X.SetNormalBarImage(Bar).SetHoveredBarImage(Bar).SetDisabledBarImage(Bar);
			X.SetNormalThumbImage(Thumb).SetHoveredThumbImage(Thumb).SetDisabledThumbImage(Thumb);
			X.SetBarThickness(4.f * PX);
			return X;
		}();
		return S;
	}
}

S47Kit::FW S47Kit::Shell(US47UI* UI, const FString& Title, FW Body, float Width, bool bLow)
{
	FirstFrameWrap(Body, (Width - 44.f) * PX);
	// (UI.open: a lab panel's descriptions can be read, the box at its end: descriptionReadings)
	return ShellFixed(UI, Title, SNew(SScrollBox) + SScrollBox::Slot()[Body] + SScrollBox::Slot()[UI ? UI->DescriptionReadings(Body) : SNullWidget::NullWidget], SNullWidget::NullWidget, Width, bLow);
}

// PT159-INPUT-20261121 (playtest of 0.9.159, the field recorder's TAKE / LEAVE: Enter, Space, A, B, Tab and the arrows did nothing
// until the right stick moved the pointer). The HUD gave the keys to the panel's dark overlay, which takes none, so Slate passed them
// up to the game's viewport, where a UI-only modal ignores them. The shell now takes the keys while nothing in it has them and hands
// them at once to its default key (S47Kit::DefaultFocus, shown with Slate's focus frame); from there the arrows, the D-pad and Tab
// move between its keys (and stay in the panel), Enter, Space and A press the key, and Esc or B close the panel as its Close does.
// A panel that sits inside a screen with keys of its own (SS47LeaveWarning) leaves the keys to that screen.
class SS47KitShell : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47KitShell) {}
		SLATE_ARGUMENT(TFunction<void()>, OnBack)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()
	void Construct(const FArguments& In)
	{
		OnBack = In._OnBack;
		ChildSlot[In._Content.Widget];
	}
	// (focusable only while none of its keys has the keys: the pad's navigation never lands on the whole panel)
	virtual bool SupportsKeyboardFocus() const override { return !FSlateApplication::IsInitialized() || !HasFocusedDescendants(); }
	virtual FReply OnFocusReceived(const FGeometry& G, const FFocusEvent& E) override
	{
		if (const TSharedPtr<SWidget> Key = S47Kit::DefaultFocus(ChildSlot.GetWidget())) return FReply::Handled().SetUserFocus(Key.ToSharedRef(), EFocusCause::Navigation);
		return FReply::Handled();
	}
	virtual FReply OnPreviewKeyDown(const FGeometry& G, const FKeyEvent& E) override
	{
		// a held Enter, Space or A: its repeats press nothing (the key that answered one panel must not answer the next one too)
		if (E.IsRepeat() && !KeysOwnedAbove() && IsAccept(E)) return FReply::Handled();
		return FReply::Unhandled();
	}
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override
	{
		if (KeysOwnedAbove()) return FReply::Unhandled();
		if (IsBack(E))
		{
			if (!E.IsRepeat()) { const TFunction<void()> Fn = OnBack; if (Fn) Fn(); }
			return FReply::Handled();
		}
		// the panel itself still has the keys (its key was not laid out yet): Enter, Space or A press its default key
		if (IsAccept(E) && !E.IsRepeat() && !HasFocusedDescendants())
		{
			if (const TSharedPtr<SWidget> Key = S47Kit::DefaultFocus(ChildSlot.GetWidget()))
			{
				Key->OnKeyDown(G, E);
				Key->OnKeyUp(G, E);
				return FReply::Handled();
			}
		}
		return FReply::Unhandled();
	}
	virtual FNavigationReply OnNavigation(const FGeometry& G, const FNavigationEvent& E) override
	{
		if (KeysOwnedAbove()) return SCompoundWidget::OnNavigation(G, E);
		// the panel's own keys first; the pad's moves stop at its edge
		if (!HasFocusedDescendants())
			if (const TSharedPtr<SWidget> Key = S47Kit::DefaultFocus(ChildSlot.GetWidget())) return FNavigationReply::Explicit(Key);
		return FNavigationReply::Stop();
	}
	static bool IsAccept(const FKeyEvent& E)
	{
		const FKey K = E.GetKey();
		return K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom
			|| (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetNavigationActionFromKey(E) == EUINavigationAction::Accept);
	}
	static bool IsBack(const FKeyEvent& E)
	{
		const FKey K = E.GetKey();
		return K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right
			|| (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetNavigationActionFromKey(E) == EUINavigationAction::Back);
	}

private:
	TFunction<void()> OnBack;
	// a screen of ours round the panel that takes the keys itself (SS47LeaveWarning: its own Up, Down, Enter and Esc)
	bool KeysOwnedAbove() const
	{
		for (TSharedPtr<SWidget> P = GetParentWidget(); P.IsValid(); P = P->GetParentWidget())
			if (P->GetTypeAsString().StartsWith(TEXT("SS47")) && P->SupportsKeyboardFocus()) return true;
		return false;
	}
};

namespace
{
	// the Shell with its way back (the UI's Close; the self-test's own)
	// SHOP-CLEAR-20261125: Right, when given, sits at the right of the heading before Close (the counter's CASH)
	S47Kit::FW ShellWith(const FString& Title, S47Kit::FW Content, S47Kit::FW Footer, float Width, bool bLow, TFunction<void()> Back, S47Kit::FW Right = SNullWidget::NullWidget)
	{
		FSlateFontInfo H3 = Term(28.f);
		H3.LetterSpacing = 60;
		FirstFrameWrap(Footer, (Width - 44.f) * PX);
		const TSharedRef<SButton> CloseKey = SNew(SButton).ButtonStyle(ButtonStyle(FLinearColor::Transparent, 0.f, 0.08f)).ContentPadding(FMargin(10, 4))
			.OnClicked_Lambda([Back] { if (Back) Back(); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("Close"))).Font(Term(22.f)).ColorAndOpacity(Css(0xcfc8b5))
			];
		CloseKey->AddMetadata(MakeShared<FS47DefaultMark>(true)); // (PT159-INPUT-20261121: the keys start here only when nothing else takes them)
		return SNew(SS47KitShell).OnBack(Back)
		[
		SNew(SBorder)
		// .overlay: the dark over the game; a click on it closes the panel
		.BorderImage(Box(Css(0x020306, 0.72f), FLinearColor::Transparent, 0.f))
		.HAlign(HAlign_Center).VAlign(bLow ? VAlign_Bottom : VAlign_Center).Padding(bLow ? FMargin(12.f, 12.f, 12.f, 72.f * PX) : FMargin(12.f))
		.OnMouseButtonDown_Lambda([Back](const FGeometry&, const FPointerEvent&) { if (Back) Back(); return FReply::Handled(); })
		[
			SNew(SBox).WidthOverride(Width * PX).MaxDesiredHeight(1040.f)
			[
				SNew(SBorder)
				.BorderImage(Box(Css(0x1b1e14, 0.97f), Css(0xd9d0b4, 0.55f)))
				.Padding(FMargin(22 * PX, 18 * PX, 22 * PX, 20 * PX))
				.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10 * PX)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(Title.ToUpper())).Font(H3).ColorAndOpacity(Css(0xf1e8cf))
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16 * PX, 0, 16 * PX, 0)
						[
							Right
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							CloseKey
						]
					]
					+ SVerticalBox::Slot().FillHeight(1.f)
					[
						Content
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 8 * PX, 0, 0)
					[
						Footer
					]
				]
			]
		]
		];
	}
}

S47Kit::FW S47Kit::ModalContent(US47UI* UI, FW Body, TFunction<void()> OnBack)
{
	if (OnBack) return SNew(SS47KitShell).OnBack(MoveTemp(OnBack))[Body];
	const TWeakObjectPtr<US47UI> Owner = UI;
	return SNew(SS47KitShell).OnBack([Owner] { if (Owner.IsValid()) Owner->Close(); })[Body];
}

S47Kit::FW S47Kit::ShellFixed(US47UI* UI, const FString& Title, FW Content, FW Footer, float Width, bool bLow)
{
	const TWeakObjectPtr<US47UI> U = UI;
	return ShellWith(Title, Content, Footer, Width, bLow, [U] { if (U.IsValid()) U->Close(); });
}

// SHOP-CLEAR-20261125 (Tom, 25 November, 0.9.208: "the shop is far too messy; you must see how much money you have"): the pieces of the
// counter's plain panel (S47ShopClear.h). ShellTop: the Shell with a widget at the right of its heading and a footer that never scrolls.
S47Kit::FW S47Kit::ShellTop(US47UI* UI, const FString& Title, FW Right, FW Body, FW Footer, float Width)
{
	FirstFrameWrap(Body, (Width - 44.f) * PX);
	const TWeakObjectPtr<US47UI> U = UI;
	return ShellWith(Title, SNew(SScrollBox) + SScrollBox::Slot()[Body] + SScrollBox::Slot()[UI ? UI->DescriptionReadings(Body) : SNullWidget::NullWidget], Footer, Width, false,
		[U] { if (U.IsValid()) U->Close(); }, Right);
}

S47Kit::FW S47Kit::Money(TAttribute<FString> Cash, TAttribute<FString> Second)
{
	FSlateFontInfo Big = Term(27.f);
	Big.LetterSpacing = 40;
	return SNew(SBorder).BorderImage(Box(Css(0xffb052, 0.08f), Css(0xffb052, 0.7f), 1.5f)).Padding(FMargin(14, 4, 14, 5))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(STextBlock).Text_Lambda([Cash] { return FText::FromString(Cash.Get()); }).Font(Big).ColorAndOpacity(Css(0xffb052))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(STextBlock).Text_Lambda([Second] { return FText::FromString(Second.Get()); }).Font(Term(17.f)).ColorAndOpacity(Css(0xff8a70))
				.Visibility_Lambda([Second] { return Second.Get().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
			]
		];
}

S47Kit::FW S47Kit::TableKey(const FString& Name, const FString& Price, const FString& Tag, int32 TagTone, bool bLive, TFunction<void()> OnClick)
{
	// name | price | tag, one compact line; a row that cannot be bought now stays a key (the pad and the mouse can stand on it and the
	// panel's foot reads its words), dim, and pressing it does nothing
	const FLinearColor NameInk = bLive ? Css(0xf1e8d2) : Css(0x8f897b);
	const FLinearColor PriceInk = bLive ? Css(0xffb052) : Css(0x8f897b);
	const FLinearColor TagInk = TagTone > 0 ? Css(0xa4d890) : TagTone < 0 ? Css(0xff9a6a) : Css(0x8f897b);
	return SNew(SButton)
		.ButtonStyle(ButtonStyle(bLive ? Css(0xffd6aa, 0.45f) : Css(0xd9d0b4, 0.16f), bLive ? 0.05f : 0.01f, bLive ? 0.14f : 0.06f))
		.ContentPadding(FMargin(12, 3))
		.OnClicked_Lambda([OnClick, bLive] { if (bLive && OnClick) OnClick(); return FReply::Handled(); })
		[
			SNew(SBox).MinDesiredHeight(30.f).VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(Name)).Font(Term(19.f)).ColorAndOpacity(NameInk).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(84.f * PX).HAlign(HAlign_Right)
					[
						SNew(STextBlock).Text(FText::FromString(Price)).Font(Term(19.f)).ColorAndOpacity(PriceInk)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(190.f * PX).HAlign(HAlign_Right)
					[
						SNew(STextBlock).Text(FText::FromString(Tag)).Font(Term(16.f)).ColorAndOpacity(TagInk)
					]
				]
			]
		];
}

S47Kit::FW S47Kit::Footnote(TAttribute<FString> S)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
		[
			SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Box(Css(0xd9d0b4, 0.4f), FLinearColor::Transparent, 0.f))]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).MinDesiredHeight(44.f * PX)
			[
				Readable(SNew(STextBlock).Text_Lambda([S] { return FText::FromString(S.Get()); }).Font(Type(14.5f)).ColorAndOpacity(Css(0xddd5c2))
				.AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()).LineHeightPercentage(1.1f))
			]
		];
}

S47Kit::FW S47Kit::Text(const FString& S, int32 Tone)
{
	return Text(TAttribute<FString>(S), TAttribute<int32>(Tone));
}

S47Kit::FW S47Kit::Text(TAttribute<FString> S, TAttribute<int32> Tone)
{
	return Readable(SNew(STextBlock)
		.Text_Lambda([S] { return FText::FromString(S.Get()); })
		.Font(Type(15.5f)).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()).LineHeightPercentage(1.15f)
		.ColorAndOpacity_Lambda([Tone] { const int32 T = Tone.Get(); return FSlateColor(T > 0 ? Css(0xb9ffc7) : T < 0 ? Css(0xffb3a0) : Css(0xddd5c2)); })
		.Margin(FMargin(0, 10, 0, 10)));
}

S47Kit::FW S47Kit::Badge(const FString& S, int32 Tone)
{
	// Tone > 0 green (ready), < 0 amber (fault), 0 a plain outline
	const FLinearColor Fill = Tone > 0 ? Css(0xa4d890) : Tone < 0 ? Css(0xe5a33f) : FLinearColor::Transparent;
	const FLinearColor Ink = Tone == 0 ? Css(0xcfc8b5) : Css(0x1a160f);
	return SNew(SBorder).BorderImage(Box(Fill, Tone == 0 ? Css(0xd9d0b4, 0.4f) : Fill)).Padding(FMargin(10, 3))
		[
			SNew(STextBlock).Text(FText::FromString(S)).Font(Term(18.f)).ColorAndOpacity(Ink)
		];
}

S47Kit::FW S47Kit::Status(const FString& Name, const FString& State, int32 Tone, const FString& Detail, bool bBadge, bool bSelected)
{
	// One row: name left, state in its own column, so a list can be read down the right edge.
	// The selected row is the light strip with dark ink (the same as a pressed choice).
	const FLinearColor Ink = bSelected ? Css(0x12100e) : Css(0xf1e8cf);
	const FLinearColor Tint = bSelected ? Css(0x12100e) : Tone > 0 ? Css(0xa4d890) : Tone < 0 ? Css(0xff8a70) : Css(0xcfc8b5);
	TSharedRef<SVerticalBox> NameCol = SNew(SVerticalBox);
	NameCol->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Name)).Font(Term(21.f)).ColorAndOpacity(Ink)];
	if (!Detail.IsEmpty())
		NameCol->AddSlot().AutoHeight().Padding(0, 2, 0, 0)[Readable(SNew(STextBlock).Text(FText::FromString(Detail)).Font(Type(14.f)).ColorAndOpacity(bSelected ? Css(0x3d3626) : Css(0xb9b29f)).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()))];
	FW StateW = Badge(State, Tone);
	if (!bBadge) StateW = SNew(STextBlock).Text(FText::FromString(State)).Font(Term(21.f)).ColorAndOpacity(Tint);
	return SNew(SBorder).BorderImage(bSelected ? Box(Css(0xc9d6c2), Css(0xc9d6c2)) : Box(FLinearColor::Transparent, Css(0xd9d0b4, 0.16f))).Padding(FMargin(12, 6))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[NameCol]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 0, 0)[StateW]
		];
}

S47Kit::FW S47Kit::Section(const FString& Title, const FString& Right)
{
	FSlateFontInfo Head = Term(21.f);
	Head.LetterSpacing = 40;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Title)).Font(Head).ColorAndOpacity(Css(0xffb052))]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Right)).Font(Term(19.f)).ColorAndOpacity(Css(0xcfc8b5))]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 10)
		[
			SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Box(Css(0xd9d0b4, 0.4f), FLinearColor::Transparent, 0.f))]
		];
}

S47Kit::FW S47Kit::Banner(const FString& Kicker, const FString& Headline, const FString& Detail, const FString& BadgeText, int32 Tone)
{
	// the light strip: dark ink on paper, so the state of the whole panel reads before anything else
	TSharedRef<SVerticalBox> TextCol = SNew(SVerticalBox);
	if (!Kicker.IsEmpty())
		TextCol->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Kicker)).Font(Term(16.f)).ColorAndOpacity(Css(0x5a5648))];
	TextCol->AddSlot().AutoHeight().Padding(0, 2, 0, 0)[Readable(SNew(STextBlock).Text(FText::FromString(Headline)).Font(Term(25.f)).ColorAndOpacity(Css(0x1a160f)).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()))];
	if (!Detail.IsEmpty())
		TextCol->AddSlot().AutoHeight().Padding(0, 4, 0, 0)[Readable(SNew(STextBlock).Text(FText::FromString(Detail)).Font(Type(15.f)).ColorAndOpacity(Css(0x26262a)).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()))];
	return SNew(SBorder).BorderImage(Box(Css(0xebe3cf), FLinearColor::Transparent, 0.f)).Padding(FMargin(16, 12))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[TextCol]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 0, 0)[BadgeText.IsEmpty() ? SNullWidget::NullWidget : Badge(BadgeText, Tone)]
		];
}

S47Kit::FW S47Kit::Table(const FString& Head1, const FString& Head2, const TArray<TPair<FString, FString>>& Lines)
{
	TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
	auto AddLine = [&L](const FString& A, const FString& B, bool bHead)
	{
		const FLinearColor Ink = bHead ? Css(0xffb052) : Css(0xf1e8cf);
		L->AddSlot().AutoHeight()
		[
			SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, Css(0xd9d0b4, bHead ? 0.4f : 0.16f))).Padding(FMargin(12, 5))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(STextBlock).Text(FText::FromString(A)).Font(Term(bHead ? 18.f : 20.f)).ColorAndOpacity(Ink)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(14, 0, 0, 0)[SNew(STextBlock).Text(FText::FromString(B)).Font(Term(bHead ? 18.f : 20.f)).ColorAndOpacity(Ink)]
			]
		];
	};
	AddLine(Head1, Head2, true);
	for (const TPair<FString, FString>& P : Lines) AddLine(P.Key, P.Value, false);
	return L;
}

S47Kit::FW S47Kit::Sub(const FString& S)
{
	return SNew(STextBlock).Text(FText::FromString(S)).Font(Term(21.f)).ColorAndOpacity(Css(0xffb052)).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()).Margin(FMargin(0, 0, 0, 10));
}

S47Kit::FW S47Kit::Small(const FString& S)
{
	return Readable(SNew(STextBlock).Text(FText::FromString(S)).Font(Type(13.5f)).ColorAndOpacity(Css(0xa59e90)).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()).Margin(FMargin(0, 12, 0, 0)));
}

S47Kit::FW S47Kit::Question(const FString& S)
{
	return Readable(SNew(STextBlock).Text(FText::FromString(S)).Font(Term(20.f)).ColorAndOpacity(Css(0xf0e7d0)).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()).Margin(FMargin(0, 8, 0, 6)));
}

S47Kit::FW S47Kit::Paper(const FString& S, bool bReport)
{
	TSharedRef<SVerticalBox> Ps = SNew(SVerticalBox);
	TArray<FString> Paras;
	S.ParseIntoArray(Paras, TEXT("\n\n"), false);
	for (int32 i = 0; i < Paras.Num(); ++i)
	{
		FSlateFontInfo F = Type(bReport && i == 0 ? 17.f : 14.5f);
		if (bReport && i == 0) F.LetterSpacing = 40;
		Ps->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[Readable(SNew(STextBlock).Text(FText::FromString(Paras[i])).Font(F).ColorAndOpacity(Css(0x26262a)).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()))];
	}
	TSharedRef<SWidget> W = SNew(SBorder).BorderImage(Box(Css(0xebe3cf), FLinearColor::Transparent, 0.f)).Padding(FMargin(22, 18))[Ps];
	W->SetRenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(-0.4f))));
	W->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	return W;
}

S47Kit::FW S47Kit::Steps(const TArray<TPair<FString, FString>>& Items, int32 Active)
{
	// Numbered rows with their state on the right; the current one is the light strip (Tom, wet bench concept 6 November).
	TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		const bool bNow = i == Active, bDone = i < Active;
		FString Title = Items[i].Key, Left, Right;
		if (Title.Split(TEXT(" / "), &Left, &Right) && Left.IsNumeric()) Title = Right;
		const FLinearColor Ink = bNow ? Css(0x1a160f) : bDone ? Css(0x8b9284) : Css(0xe9e2cf);
		const FLinearColor Line = bNow ? Css(0x3d3626) : bDone ? Css(0x7f8a78) : Css(0xc4bfae);
		const FString State = bNow ? TEXT("CURRENT STEP") : bDone ? TEXT("DONE") : i == Active + 1 ? TEXT("NEXT") : TEXT("THEN");
		L->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
		[
			SNew(SBorder)
			.BorderImage(bNow ? Box(Css(0xeeddb8), Css(0xeeddb8)) : Box(FLinearColor::Transparent, Css(0x6d7562, bDone ? 0.45f : 0.9f)))
			.Padding(FMargin(12, 9))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
				[
					SNew(SBorder).BorderImage(Box(bNow ? Css(0xe5a33f) : Css(0x3d4a37), bNow ? Css(0xe5a33f) : Css(0x3d4a37))).Padding(FMargin(9, 3))
					[
						SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%02d"), i + 1))).Font(Term(22.f)).ColorAndOpacity(bNow ? Css(0x1a160f) : Css(0xd6d9c4))
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Title)).Font(Term(22.f)).ColorAndOpacity(Ink)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)[Readable(SNew(STextBlock).Text(FText::FromString(Items[i].Value)).Font(Type(15.f)).ColorAndOpacity(Line).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()))]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 0, 0)
				[
					SNew(SBorder).BorderImage(bNow ? Box(Css(0xe5a33f), Css(0xe5a33f)) : Box(FLinearColor::Transparent, FLinearColor::Transparent)).Padding(FMargin(9, 3))
					[
						SNew(STextBlock).Text(FText::FromString(State)).Font(Term(18.f)).ColorAndOpacity(bNow ? Css(0x1a160f) : bDone ? Css(0x8b9284) : Css(0xc4bfae))
					]
				]
			]
		];
	}
	return SNew(SBox).Padding(FMargin(0, 0, 0, 10))[L];
}

// WHY-GREY-20261115: the reason line under a grey key. Focusable, so the pad's navigation lands on it where the grey key itself is
// skipped; pressing it does nothing (it swallows accept, so nothing behind it is pressed either).
class SS47WhyLine : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47WhyLine) {}
		SLATE_ATTRIBUTE(FString, Text)
		SLATE_ATTRIBUTE(bool, Live)
	SLATE_END_ARGS()
	void Construct(const FArguments& In, const FSlateFontInfo& Font, const FLinearColor& Colour, const FLinearColor& Focus)
	{
		Text = In._Text;
		Live = In._Live;
		// (a rounded box draws its outline in its own colour whatever the tint; with bUseBrushTransparency the tint's alpha shows or hides it)
		Frame = FSlateRoundedBoxBrush(FLinearColor::Transparent, 2.f, Focus, 1.5f);
		Frame.OutlineSettings.bUseBrushTransparency = true;
		ChildSlot
		[
			SNew(SBorder).BorderImage(&Frame).Padding(FMargin(6, 2))
			.BorderBackgroundColor_Lambda([this] { return FSlateColor(FLinearColor(1, 1, 1, HasAnyUserFocus().IsSet() ? 1.f : 0.f)); })
			[
				Readable(SNew(STextBlock).Text_Lambda([this] { return FText::FromString(Text.Get()); }).Font(Font).ColorAndOpacity(Colour)
				.AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()))
			]
		];
	}
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override
	{
		if (FSlateApplication::Get().GetNavigationActionFromKey(E) == EUINavigationAction::Accept) return FReply::Handled();
		return SCompoundWidget::OnKeyDown(G, E);
	}
	// The live rule, not the box's cached visibility: a bound Slate visibility is only evaluated in the prepass, so a widget built
	// and read in the same frame (the self test) would still report the construction default (Visible) for a key that works.
	FString Shown() const { return Live.Get(true) ? Text.Get() : FString(); }
	TAttribute<FString> Text;
	TAttribute<bool> Live;
	FSlateRoundedBoxBrush Frame{FLinearColor::Transparent, 2.f};
};

S47Kit::FW S47Kit::WhyStyled(FW Key, TAttribute<bool> Enabled, TAttribute<FString> Reason, const FSlateFontInfo& Font, const FLinearColor& Colour, const FLinearColor& Focus)
{
	const TAttribute<bool> Live = TAttribute<bool>::CreateLambda([Enabled, Reason] { return !Enabled.Get() && !Reason.Get().IsEmpty(); });
	const TAttribute<EVisibility> Shown = TAttribute<EVisibility>::CreateLambda([Live] { return Live.Get() ? EVisibility::Visible : EVisibility::Collapsed; });
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Key]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)[SNew(SBox).Visibility(Shown)[SNew(SS47WhyLine, Font, Colour, Focus).Text(Reason).Live(Live)]];
}

S47Kit::FW S47Kit::Why(FW Key, TAttribute<bool> Enabled, TAttribute<FString> Reason)
{
	return WhyStyled(Key, Enabled, Reason, Type(13.5f), Css(0xa59e90), Css(0xffb052));
}

FString S47Kit::WhyShown(const FW& Root)
{
	if (!Root->GetVisibility().IsVisible()) return FString();
	if (Root->GetType() == FName(TEXT("SS47WhyLine"))) return StaticCastSharedRef<SS47WhyLine>(Root)->Shown();
	FChildren* Kids = Root->GetChildren();
	for (int32 I = 0; Kids && I < Kids->Num(); ++I)
		if (const FString Found = WhyShown(Kids->GetChildAt(I)); !Found.IsEmpty()) return Found;
	return FString();
}

S47Kit::FW S47Kit::Button(const FString& Label, TFunction<void()> OnClick, bool bPrimary, TAttribute<bool> Enabled, TAttribute<FString> Why)
{
	if (Why.IsSet()) return S47Kit::Why(Button(Label, OnClick, bPrimary, Enabled), Enabled, Why);
	const FW Key = SNew(SButton)
		.ButtonStyle(ButtonStyle(bPrimary ? Css(0xffb052) : Css(0xffd6aa, 0.45f), 0.05f, 0.14f))
		.ContentPadding(FMargin(14, 6)).IsEnabled(Enabled)
		.OnClicked_Lambda([OnClick] { if (OnClick) OnClick(); return FReply::Handled(); })
		[
			SNew(SBox).MinDesiredHeight(44.f - 12.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Label)).Font(Term(bPrimary ? 22.f : 20.f)).ColorAndOpacity(bPrimary ? Css(0xffb052) : Css(0xf1e8d2))
			]
		];
	return bPrimary ? Default(Key) : Key; // (PT159-INPUT-20261121: the primary key is where the keys start)
}

S47Kit::FW S47Kit::Action(const FString& Label, TFunction<void()> OnClick)
{
	return Default(SNew(SButton)
		.ButtonStyle([]() -> const FButtonStyle*
		{
			static const FButtonStyle Style = []
			{
				FButtonStyle B = *ButtonStyle(Css(0xffb052), 0.05f, 0.14f);
				return B.SetNormal(*Box(Css(0xe5a33f), Css(0xf0b040))).SetHovered(*Box(Css(0xf0b858), Css(0xf0b040))).SetPressed(*Box(Css(0xcc8f30), Css(0xf0b040)));
			}();
			return &Style;
		}())
		.ContentPadding(FMargin(14, 8)).HAlign(HAlign_Center)
		.OnClicked_Lambda([OnClick] { if (OnClick) OnClick(); return FReply::Handled(); })
		[
			SNew(STextBlock).Text(FText::FromString(Label)).Font(Term(24.f)).ColorAndOpacity(Css(0x0c0a09))
		]);
}

S47Kit::FW S47Kit::Card(const FString& Title, const FString& Line, TFunction<void()> OnClick, TAttribute<bool> Enabled)
{
	return SNew(SButton)
		.ButtonStyle(ButtonStyle(Css(0xffd6aa, 0.4f), 0.04f, 0.12f))
		.ContentPadding(FMargin(16, 14)).IsEnabled(Enabled)
		.OnClicked_Lambda([OnClick] { if (OnClick) OnClick(); return FReply::Handled(); })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Title)).Font(Term(22.f)).ColorAndOpacity(Css(0xffb052))]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[Readable(SNew(STextBlock).Text(FText::FromString(Line)).Font(Type(14.5f)).ColorAndOpacity(Css(0xd6cebb)).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()))]
		];
}

S47Kit::FW S47Kit::Row(const TArray<FW>& Children)
{
	TSharedRef<SWrapBox> W = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10, 10));
	for (const FW& C : Children) W->AddSlot()[C];
	return SNew(SBox).Padding(FMargin(0, 6))[W];
}

void S47Kit::FirstFrameWrap(const FW& Root, float Width)
{
	// Depth-first, the width narrowing only where a column says by how much. A text block takes it as WrapTextAt; nothing else
	// about any widget changes.
	TFunction<void(const FW&, float, int32)> Walk = [&Walk](const FW& W, float Avail, int32 Depth)
	{
		if (Depth > 64 || Avail < 1.f) return;
		if (const TSharedPtr<FS47WidthShare> S = W->GetMetaData<FS47WidthShare>()) Avail *= FMath::Clamp(S->Share, 0.f, 1.f);
		if (W->GetMetaData<FS47WrapMark>().IsValid() && W->GetType() == FName(TEXT("STextBlock"))) StaticCastSharedRef<STextBlock>(W)->SetWrapTextAt(Avail);
		if (FChildren* C = W->GetChildren()) for (int32 I = 0; I < C->Num(); ++I) Walk(C->GetChildAt(I), Avail, Depth + 1);
	};
	Walk(Root, Width, 0);
}

S47Kit::FW S47Kit::Share(FW W, float Fraction)
{
	W->AddMetadata(MakeShared<FS47WidthShare>(Fraction));
	return W;
}

S47Kit::FW S47Kit::Col(const TArray<FW>& Children, float Gap)
{
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
	for (int32 i = 0; i < Children.Num(); ++i) V->AddSlot().AutoHeight().Padding(0, i ? Gap : 0, 0, 0)[Children[i]];
	return V;
}

S47Kit::FW S47Kit::Two(FW Left, FW Right, float LeftShare, float RightShare)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(LeftShare).Padding(0, 0, 10, 0)[Share(Left, LeftShare / FMath::Max(.001f, LeftShare + RightShare))]
		+ SHorizontalBox::Slot().FillWidth(RightShare).Padding(10, 0, 0, 0)[Share(Right, RightShare / FMath::Max(.001f, LeftShare + RightShare))];
}

S47Kit::FW S47Kit::Cards(const TArray<FW>& Children)
{
	TSharedRef<SUniformGridPanel> G = SNew(SUniformGridPanel).SlotPadding(FMargin(7));
	for (int32 i = 0; i < Children.Num(); ++i) G->AddSlot(i % 2, i / 2)[Children[i]];
	return G;
}

// PADALL-20261201: a slider's D-pad step, ten times larger while the pad's X is held (as the SARO terminals' dials, d233)
static TAttribute<float> PadStep(float Step)
{
	return TAttribute<float>::CreateLambda([Step] { return S47Gamepad::PadAll() && S47Gamepad::UsingGamepad() && S47Gamepad::Down(EKeys::Gamepad_FaceButton_Left) ? Step * 10.f : Step; });
}

// PADALL-20261201: X is the slider's coarse step while a slider in here has the keys, never also the panel's own X (the box
// sees the key first, on its way down to the slider)
class SS47PadStepBox : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47PadStepBox) {}
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()
	void Construct(const FArguments& In) { ChildSlot[In._Content.Widget]; }
	virtual FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& E) override
	{
		return S47Gamepad::PadAll() && E.GetKey() == EKeys::Gamepad_FaceButton_Left ? FReply::Handled() : FReply::Unhandled();
	}
};

S47Kit::FW S47Kit::Slider(const FString& Label, float Min, float Max, float Step, TAttribute<float> Value, TFunction<void(float)> OnChange)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).MinDesiredWidth(70 * PX)[SNew(STextBlock).Text(FText::FromString(Label)).Font(Term(18.f)).ColorAndOpacity(Css(0xcfc8b5))]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(8, 0, 0, 0)
		[
			SNew(SS47PadStepBox)
			[
				SNew(SSlider).MinValue(Min).MaxValue(Max).StepSize(PadStep(Step)).MouseUsesStep(true)
				.Value(Value).SliderBarColor(Css(0xa8641f)).SliderHandleColor(Css(0xffb052))
				.OnValueChanged_Lambda([OnChange](float V) { if (OnChange) OnChange(V); })
			]
		];
}

S47Kit::FW S47Kit::Knob(const FString& Label, TAttribute<FString> Shown, float Min, float Max, float Step, TAttribute<float> Value, TFunction<void(float)> OnChange)
{
	// .dsp-knobs label { display: grid; gap: 6px }: the name, its value (span, amber), the range (min-height 32px)
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Text(FText::FromString(Label)).Font(Term(19.f)).ColorAndOpacity(Css(0xf0e7d0))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6 * PX, 0, 0)
		[
			SNew(STextBlock).Text_Lambda([Shown] { return FText::FromString(Shown.Get()); }).Font(Term(19.f)).ColorAndOpacity(Css(0xffb052))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6 * PX, 0, 0)
		[
			SNew(SBox).MinDesiredHeight(32 * PX).VAlign(VAlign_Center)
			[
				// (a range input's track, as wide as the column, its thumb in accent-color #c9d6c2)
				SNew(SS47PadStepBox)
				[
					SNew(SSlider).Style(&KnobStyle()).MinValue(Min).MaxValue(Max).StepSize(PadStep(Step)).MouseUsesStep(true)
					.Value(Value).SliderBarColor(Css(0xcfc8b5, 0.55f)).SliderHandleColor(Css(0xc9d6c2))
					.OnValueChanged_Lambda([OnChange](float V) { if (OnChange) OnChange(V); })
				]
			]
		];
}

S47Kit::FW S47Kit::ButtonLive(TAttribute<FString> Label, TFunction<void()> OnClick, bool bPrimary, TAttribute<bool> Enabled)
{
	const FW Key = SNew(SButton)
		.ButtonStyle(ButtonStyle(bPrimary ? Css(0xffb052) : Css(0xffd6aa, 0.45f), 0.05f, 0.14f))
		.ContentPadding(FMargin(14, 6)).IsEnabled(Enabled)
		.OnClicked_Lambda([OnClick] { if (OnClick) OnClick(); return FReply::Handled(); })
		[
			SNew(SBox).MinDesiredHeight(44.f - 12.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text_Lambda([Label] { return FText::FromString(Label.Get()); }).Font(Term(bPrimary ? 22.f : 20.f)).ColorAndOpacity(bPrimary ? Css(0xffb052) : Css(0xf1e8d2))
			]
		];
	return bPrimary ? Default(Key) : Key; // (PT159-INPUT-20261121)
}

S47Kit::FW S47Kit::Choice(const FString& Label, TAttribute<bool> Pressed, TFunction<void()> OnClick, bool bAuto, const FString& Right)
{
	// .lp-choice: padding 8px 10px, min-height 48px, a faint line; [aria-pressed=true] filled pale green, dark text
	static FButtonStyle Bare = []
	{
		FButtonStyle B;
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		B.SetNormal(None).SetHovered(None).SetPressed(None).SetDisabled(None);
		B.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
		return B;
	}();
	const FW Face = SNew(SBorder)
		.BorderImage_Lambda([Pressed] { return Pressed.Get() ? Box(Css(0xc9d6c2), Css(0xc9d6c2)) : Box(FLinearColor::Transparent, Css(0xe9e2cf, 0.25f)); })
		.Padding(FMargin(10 * PX, 8 * PX))
		[
			SNew(SBox).MinDesiredHeight(48 * PX - 16 * PX).VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(Label)).Font(Term(19.f))
					.ColorAndOpacity_Lambda([Pressed] { return FSlateColor(Pressed.Get() ? Css(0x12100e) : Css(0xe9e2cf)); })
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14 * PX, 0, 0, 0)
				[
					SNew(STextBlock).Text(FText::FromString(Right)).Font(Term(19.f)).Visibility(Right.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible)
					.ColorAndOpacity_Lambda([Pressed] { return FSlateColor(Pressed.Get() ? Css(0x12100e) : Css(0xc4bfae)); })
				]
			]
		];
	return SNew(SBox).Padding(FMargin(0, bAuto ? 0.f : 6 * PX, 0, 0)).HAlign(bAuto ? HAlign_Left : HAlign_Fill)
		[
			SNew(SButton).ButtonStyle(&Bare).OnClicked_Lambda([OnClick] { if (OnClick) OnClick(); return FReply::Handled(); })[Face]
		];
}

S47Kit::FW S47Kit::Readable(FW W) { W->AddMetadata(MakeShared<FS47ReadingMark>(true)); return W; }
S47Kit::FW S47Kit::Unread(FW W) { W->AddMetadata(MakeShared<FS47ReadingMark>(false)); return W; }

TSharedPtr<FSlateBrush> S47Kit::BrushFor(UTexture2D* T)
{
	if (!T) return nullptr;
	static TMap<TWeakObjectPtr<UTexture2D>, TSharedPtr<FSlateBrush>> Cache;
	TSharedPtr<FSlateBrush>& B = Cache.FindOrAdd(T);
	if (!B.IsValid())
	{
		B = MakeShared<FSlateBrush>();
		B->SetResourceObject(T);
		B->ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
		B->DrawAs = ESlateBrushDrawType::Image;
	}
	return B;
}

S47Kit::FW S47Kit::Image(UTexture2D* T, float Width)
{
	TSharedPtr<FSlateBrush> B = BrushFor(T);
	if (!B.IsValid()) return SNew(SBox);
	const float H = Width * B->ImageSize.Y / FMath::Max(1.0, B->ImageSize.X);
	return SNew(SBox).WidthOverride(Width).HeightOverride(H)[SNew(SImage).Image(B.Get())];
}

// ---------- PT159-INPUT-20261121: the keys of a panel ----------

S47Kit::FW S47Kit::Default(FW W)
{
	if (!W->GetMetaData<FS47DefaultMark>().IsValid()) W->AddMetadata(MakeShared<FS47DefaultMark>());
	return W;
}

namespace
{
	// depth first, in the order the panel reads: the first marked key ends the search; a key's own insides are not keys
	void FindKeys(const TSharedRef<SWidget>& W, TSharedPtr<SWidget>& Marked, TSharedPtr<SWidget>& First, TSharedPtr<SWidget>& Last)
	{
		if (Marked.IsValid() || !W->GetVisibility().IsVisible() || !W->IsEnabled()) return;
		const FName Type = W->GetType();
		// (a grey key's reason line takes the pad's focus, but nothing starts on it; a panel inside the panel is searched, not taken)
		if (Type != FName(TEXT("SS47WhyLine")) && Type != FName(TEXT("SS47KitShell")) && W->SupportsKeyboardFocus())
		{
			const TSharedPtr<FS47DefaultMark> Mark = W->GetMetaData<FS47DefaultMark>();
			if (Mark.IsValid() && Mark->bLast) { if (!Last.IsValid()) Last = W; }
			else if (Mark.IsValid()) Marked = W;
			else if (!First.IsValid()) First = W;
			return;
		}
		FChildren* Kids = W->GetChildren();
		for (int32 I = 0; Kids && I < Kids->Num() && !Marked.IsValid(); ++I) FindKeys(Kids->GetChildAt(I), Marked, First, Last);
	}
}

TSharedPtr<SWidget> S47Kit::DefaultFocus(const FW& Root)
{
	TSharedPtr<SWidget> Marked, First, Last;
	FindKeys(Root, Marked, First, Last);
	return Marked.IsValid() ? Marked : First.IsValid() ? First : Last;
}

namespace
{
	void ListKeys(const TSharedRef<SWidget>& W, TArray<S47Kit::FW>& Out)
	{
		if (!W->GetVisibility().IsVisible() || !W->IsEnabled()) return;
		const FName Type = W->GetType();
		if (Type != FName(TEXT("SS47WhyLine")) && Type != FName(TEXT("SS47KitShell")) && W->SupportsKeyboardFocus()) { Out.Add(W); return; }
		FChildren* Kids = W->GetChildren();
		for (int32 I = 0; Kids && I < Kids->Num(); ++I) ListKeys(Kids->GetChildAt(I), Out);
	}
}

TArray<S47Kit::FW> S47Kit::KeysIn(const FW& Root)
{
	TArray<FW> Out;
	ListKeys(Root, Out);
	return Out;
}

S47Kit::FW S47Kit::FocusTargetIn(const FW& Modal)
{
	if (Modal->SupportsKeyboardFocus()) return Modal;
	const TSharedPtr<SWidget> Key = DefaultFocus(Modal);
	return Key.IsValid() ? Key.ToSharedRef() : Modal;
}

bool S47Kit::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* What) { Lines.Add(FString(bPass ? TEXT("ok   kit keys: ") : TEXT("FAIL kit keys: ")) + What); bOk &= bPass; };
	const auto Key = [](const FKey& K, bool bRepeat = false) { return FKeyEvent(K, FModifierKeysState(), 0, bRepeat, 0, 0); };
	// the field recorder's offer as the playtest had it: a paper, the primary TAKE, then LEAVE; the Close key comes first in the panel
	int32 Took = 0, Left = 0, Closed = 0;
	const FW Take = Button(TEXT("Take the recorder with you"), [&Took] { ++Took; }, true);
	const FW Leave = Button(TEXT("Leave it"), [&Left] { ++Left; });
	const FW Panel = ShellWith(TEXT("FIELD RECORDER"), Col({ Paper(TEXT("A portable cassette recorder.")), Take, Leave }), SNullWidget::NullWidget, 860.f, false, [&Closed] { ++Closed; });
	Check(Panel->GetType() == FName(TEXT("SS47KitShell")) && Panel->SupportsKeyboardFocus(), TEXT("a Kit panel takes the keys when it opens (the HUD's focus no longer falls through to the game)"));
	Check(DefaultFocus(Panel) == TSharedPtr<SWidget>(Take), TEXT("its keys start on the primary key, not on Close"));
	Check(FocusTargetIn(Panel) == Panel, TEXT("the HUD gives the keys to the panel itself (which hands them on)"));
	// no primary: the first key; nothing but Close: Close; a grey key is passed over
	const FW Grey = Button(TEXT("Grey"), [] {}, true, false, FString(TEXT("Not now.")));
	const FW Plain = Button(TEXT("Plain"), [] {});
	const FW NoPrimary = ShellWith(TEXT("T"), Col({ Grey, Plain }), SNullWidget::NullWidget, 600.f, false, [] {});
	Check(DefaultFocus(NoPrimary) == TSharedPtr<SWidget>(Plain), TEXT("without an enabled primary key the first enabled key; a grey key and its reason line are passed over"));
	const FW OnlyText = ShellWith(TEXT("T"), Col({ Text(TEXT("Nothing to press.")) }), SNullWidget::NullWidget, 600.f, false, [] {});
	const TSharedPtr<SWidget> CloseOnly = DefaultFocus(OnlyText);
	Check(CloseOnly.IsValid() && CloseOnly->GetMetaData<FS47DefaultMark>().IsValid() && CloseOnly->GetMetaData<FS47DefaultMark>()->bLast, TEXT("a panel with nothing else to press starts on its Close"));
	const FW Act = Action(TEXT("DO IT"), [] {});
	const FW WithAction = ShellWith(TEXT("T"), Col({ Plain, Act }), SNullWidget::NullWidget, 600.f, false, [] {});
	Check(DefaultFocus(WithAction) == TSharedPtr<SWidget>(Act), TEXT("an Action is the panel's default key"));
	const TArray<FW> Order = KeysIn(Panel);
	Check(Order.Num() == 3 && Order[1] == Take && Order[2] == Leave, TEXT("the panel's keys in reading order: Close, TAKE, LEAVE"));
	// Enter, Space and A press the key (SButton's own accept); a held key's repeat presses nothing; Esc and B close once
	if (FSlateApplication::IsInitialized())
	{
		for (const FKey& K : { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom })
		{
			Take->OnKeyDown(FGeometry(), Key(K));
			Take->OnKeyUp(FGeometry(), Key(K));
		}
		Check(Took == 3 && Left == 0, TEXT("Enter, Space and A each press the key that has the keys, once"));
		Check(Panel->OnPreviewKeyDown(FGeometry(), Key(EKeys::Enter, true)).IsEventHandled() && !Panel->OnPreviewKeyDown(FGeometry(), Key(EKeys::Enter)).IsEventHandled(),
			TEXT("a held Enter's repeat is held back by the panel before it reaches a key"));
		Check(Panel->OnKeyDown(FGeometry(), Key(EKeys::Escape)).IsEventHandled() && Closed == 1, TEXT("Esc closes the panel"));
		Check(Panel->OnKeyDown(FGeometry(), Key(EKeys::Gamepad_FaceButton_Right)).IsEventHandled() && Closed == 2, TEXT("B closes the panel"));
		Panel->OnKeyDown(FGeometry(), Key(EKeys::Escape, true));
		Check(Closed == 2, TEXT("a held Esc's repeat closes nothing more"));
		int32 Back=0;
		const auto Nested=ModalContent(nullptr,S47Kit::Button(TEXT("Step away"),[]{}),[&Back]{++Back;});
		Nested->OnKeyDown(FGeometry(),Key(EKeys::Gamepad_FaceButton_Right));
		Nested->OnKeyDown(FGeometry(),Key(EKeys::Gamepad_FaceButton_Right,true));
		Check(Back==1,TEXT("B returns from a Caliche subpage once while held"));
		// PADALL-20261201: a slider's X (its coarse step) stops at the slider's box; A, B and the D-pad go on
		{
			const TSharedRef<SS47PadStepBox> StepBox = SNew(SS47PadStepBox)[SNullWidget::NullWidget];
			const bool bSwallow = StepBox->OnPreviewKeyDown(FGeometry(), Key(EKeys::Gamepad_FaceButton_Left)).IsEventHandled() == S47Gamepad::PadAll();
			const bool bPass = !StepBox->OnPreviewKeyDown(FGeometry(), Key(EKeys::Gamepad_FaceButton_Bottom)).IsEventHandled() && !StepBox->OnPreviewKeyDown(FGeometry(), Key(EKeys::Gamepad_DPad_Right)).IsEventHandled()
				&& !StepBox->OnPreviewKeyDown(FGeometry(), Key(EKeys::Gamepad_FaceButton_Right)).IsEventHandled();
			Check(bSwallow && bPass, TEXT("a slider's coarse X never reaches the panel's own X (PadAll)"));
		}
		Check(!Panel->OnKeyDown(FGeometry(), Key(EKeys::Down)).IsEventHandled(), TEXT("the arrows are left to Slate's navigation between the keys"));
		// the panel itself still has the keys (its default key not laid out yet): Enter presses the default key
		Panel->OnKeyDown(FGeometry(), Key(EKeys::Enter));
		Check(Took == 4, TEXT("Enter on the panel itself presses its default key"));
	}
	else Lines.Add(TEXT("INFO kit keys: no Slate application, the key presses were not tried"));
	return bOk;
}
