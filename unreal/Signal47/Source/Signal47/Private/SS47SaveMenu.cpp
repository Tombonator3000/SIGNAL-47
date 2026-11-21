#include "SS47SaveMenu.h"

#include "Engine/Texture2D.h"
#include "S47Image.h"
#include "S47Kit.h"
#include "S47Theme.h"
#include "S47UI.h"
#include "S47Feedback.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaveMenu, Log, All);

FString S47SaveMenu::When(double Ms)
{
	// new Intl.DateTimeFormat('en-US', { month: 'short', day: 'numeric', hour: '2-digit', minute: '2-digit', hour12: false })
	static const TCHAR* Mon[] = { TEXT("Jan"), TEXT("Feb"), TEXT("Mar"), TEXT("Apr"), TEXT("May"), TEXT("Jun"), TEXT("Jul"), TEXT("Aug"), TEXT("Sep"), TEXT("Oct"), TEXT("Nov"), TEXT("Dec") };
	const FDateTime Utc = FDateTime(1970, 1, 1) + FTimespan::FromMilliseconds(Ms);
	const FDateTime L = Utc + (FDateTime::Now() - FDateTime::UtcNow());
	return FString::Printf(TEXT("%s %d, %02d:%02d"), Mon[L.GetMonth() - 1], L.GetDay(), L.GetHour(), L.GetMinute());
}

FString S47SaveMenu::KindName(const FS47SaveMeta& M)
{
	return M.Kind == TEXT("auto") ? FString::Printf(TEXT("AUTOSAVE %d"), M.Slot + 1) : FString::Printf(TEXT("SAVE %d"), M.Slot + 1);
}

FString S47SaveMenu::CaseLabel(int32 CaseId, const TArray<FS47SaveMeta>& Metas)
{
	const FS47SaveMeta* Newest = nullptr;
	for (const FS47SaveMeta& M : Metas) if (M.CaseId == CaseId && (!Newest || M.SavedAt > Newest->SavedAt)) Newest = &M;
	if (!Newest) return FString::Printf(TEXT("CASE %d"), CaseId);
	const int32 At = Newest->Chapter.Find(TEXT("DAY "));
	const FString Day = At != INDEX_NONE ? Newest->Chapter.Mid(At) : Newest->Chapter;
	return Day.IsEmpty() ? FString::Printf(TEXT("CASE %d"), CaseId) : FString::Printf(TEXT("CASE %d (%s)"), CaseId, *Day);
}

FString S47SaveMenu::ArchiveQuestion(int32 CaseId, const TArray<FS47SaveMeta>& Metas)
{
	return FString::Printf(TEXT("This archives %s. It can be restored from LOAD CASE \u2192 ARCHIVE."), *CaseLabel(CaseId, Metas));
}

void S47SaveMenu::Open(US47UI* UI, const FS47SaveMenuOpts& O)
{
	if (!UI) return;
	// ui.open(el, o.onBack)
	UI->Open(SNew(SS47SaveMenu).UI(UI).Opts(O), O.OnBack);
	UE_LOG(LogS47SaveMenu, Display, TEXT("S47: case menu %s, %d saves"), *O.Mode, O.Metas.Num());
}

namespace S47SaveMenuLocal
{
	// a card or a line in it: the mouse chooses it by hovering, and a click uses it
	class SS47Pick : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47Pick) {}
			SLATE_ARGUMENT(TFunction<void()>, OnHover)
			SLATE_ARGUMENT(TFunction<void()>, OnClick)
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { OnHover = InArgs._OnHover; OnClick = InArgs._OnClick; ChildSlot[InArgs._Content.Widget]; }
		virtual void OnMouseEnter(const FGeometry& G, const FPointerEvent& E) override { SCompoundWidget::OnMouseEnter(G, E); if (OnHover) OnHover(); }
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override
		{
			if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
			if (OnHover) OnHover();
			if (OnClick) OnClick();
			return FReply::Handled();
		}

	private:
		TFunction<void()> OnHover, OnClick;
	};

	const FSlateBrush* Thumb(const FS47SaveMeta* M)
	{
		UTexture2D* T = M && !M->Thumb.IsEmpty() ? S47Image::FromDataUrl(M->Thumb) : nullptr;
		const TSharedPtr<FSlateBrush> B = S47Kit::BrushFor(T);
		return B.Get();
	}
}

void SS47SaveMenu::Construct(const FArguments& InArgs)
{
	UI = InArgs._UI;
	O = InArgs._Opts;
	Metas = O.Metas;
	// the card to start on: the case played last (or the first with a tape); for saving, the first empty slot
	if (Saving())
	{
		Card = 0;
		for (int32 C = 0; C < 3; ++C) if (!CardMetas(C).Num()) { Card = C; break; }
	}
	else
	{
		Card = FMath::Clamp(O.ActiveCase - 1, 0, 2);
		if (!CardMetas(Card).Num()) for (int32 C = 0; C < 3; ++C) if (CardMetas(C).Num()) { Card = C; break; }
	}
	Archive = O.Archive;
	if (O.Mode == TEXT("new") && O.AskCase >= 1 && O.AskCase <= 3)
	{
		// SAVE-SAFETY-20261117: NEW GAME over a case with saves asks first (they are archived, never deleted)
		Card = O.AskCase - 1;
		const int32 Cs = O.AskCase;
		Ask = FAsk{ S47SaveMenu::ArchiveQuestion(Cs, Metas), O.bNewFreeform ? TEXT("START NEW FREEFORM") : TEXT("START NEW NIGHT"),
			[this, Cs] { TFunction<void(int32)> Fn = O.OnNewCase; Close(true); if (Fn) Fn(Cs); } };
	}
	if (Saving() && !O.Block.IsEmpty()) { Status = O.Block; bStatusWarn = true; }
	else if (Saving()) Status = !O.Note.IsEmpty() ? O.Note : FString::Printf(TEXT("Case %d. Autosaves are made at each new chapter, area and finding. Manual saves stay until you overwrite them."), SaveCase());
	else if (O.bFallback) Status = TEXT("This browser blocks the photo store, so saves are kept in a smaller space and may not all fit.");
	Render();
}

TArray<FS47SaveMeta> SS47SaveMenu::CardMetas(int32 C) const
{
	if (Saving())
	{
		const int32 Cs = SaveCase();
		return Metas.FilterByPredicate([Cs, C](const FS47SaveMeta& M) { return M.CaseId == Cs && M.Kind == TEXT("manual") && M.Slot == C; });
	}
	TArray<FS47SaveMeta> L = Metas.FilterByPredicate([C](const FS47SaveMeta& M) { return M.CaseId == C + 1; });
	L.StableSort([](const FS47SaveMeta& A, const FS47SaveMeta& B) { return A.SavedAt > B.SavedAt; });
	return L;
}

const FS47SaveMeta* SS47SaveMenu::Shown(int32 C) const
{
	const TArray<FS47SaveMeta> L = CardMetas(C);
	if (!L.Num()) return nullptr;
	const FString Id = L[C == Card ? FMath::Clamp(Row, 0, L.Num() - 1) : 0].Id;
	return Metas.FindByPredicate([&Id](const FS47SaveMeta& M) { return M.Id == Id; });
}

void SS47SaveMenu::Close(bool bSilent)
{
	if (UI.IsValid()) UI->Close(bSilent);
}

TSharedRef<SWidget> SS47SaveMenu::CardWidget(int32 C)
{
	S47_USING_THEME
	using S47SaveMenuLocal::SS47Pick;
	const TArray<FS47SaveMeta> L = CardMetas(C);
	const bool bEmpty = L.Num() == 0;
	double Most = 0;
	for (const FS47SaveMeta& X : L) Most = FMath::Max(Most, X.Playtime);
	auto IsSel = [this, C] { return Card == C && !Ask.IsSet(); };

	// .n: CASE n (or SAVE n) and the time played
	TSharedRef<SWidget> Top = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
		[
			SNew(STextBlock).Text(FText::FromString((Saving() ? FString::Printf(TEXT("SAVE %d"), C + 1) : FString::Printf(TEXT("CASE %d"), C + 1)))).Font(Term(30, 3)).ColorAndOpacity(Amber())
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SSpacer)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 0, 3 * U)
		[
			SNew(STextBlock).Text(FText::FromString(bEmpty ? FString() : Played(Most))).Font(Term(22, 3)).ColorAndOpacity(Arrow())
		];

	// .shot: the picture at 16:9, the night's clock on it as the tape shows it; NO TAPE when there is none
	TSharedRef<SWidget> Shot = SNew(SScaleBox).Stretch(EStretch::ScaleToFitX)
		[
			SNew(SBox).WidthOverride(405 * U).HeightOverride(228 * U)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBorder).BorderImage(Box(Css(0x020306), Paper(0.12f), 1.f)).Padding(0)]
				+ SOverlay::Slot().Padding(1)
				[
					SNew(SImage).Image_Lambda([this, C] { return S47SaveMenuLocal::Thumb(Shown(C)); })
					.Visibility_Lambda([this, C] { const FS47SaveMeta* M = Shown(C); return M && !M->Thumb.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(bEmpty ? TEXT("NO TAPE") : TEXT("NO PICTURE"))).Font(Term(26, 3)).ColorAndOpacity(Css(0x4d483f))
					.Visibility_Lambda([this, C] { const FS47SaveMeta* M = Shown(C); return !M || M->Thumb.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Pad(0, 0, 8, 4))
				[
					SNew(SS47Osd).Px(20).Text_Lambda([this, C] { const FS47SaveMeta* M = Shown(C); return M ? M->Clock : FString(); })
				]
			]
		];

	// .ch and .sub: the chapter, the place and when it was saved
	TSharedRef<SVerticalBox> Words = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Font(Heading(24, 1)).AutoWrapText(true)
			.ColorAndOpacity(bEmpty ? Arrow() : Head())
			.Text_Lambda([this, C]
			{
				const FS47SaveMeta* M = Shown(C);
				if (!M) return FText::FromString(TEXT("EMPTY"));
				const TPair<FString, FString> Ch = ChapterLine(M->Chapter);
				return FText::FromString(Ch.Value.IsEmpty() ? Ch.Key : Ch.Key + TEXT(" · ") + Ch.Value);
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4 * U, 0, 0)
		[
			SNew(STextBlock).Font(Type(15)).ColorAndOpacity(PaperDim()).AutoWrapText(true)
			.Text_Lambda([this, C]
			{
				const FS47SaveMeta* M = Shown(C);
				if (!M) return FText::FromString(Saving() ? TEXT("Save the night here.") : TEXT("A new night starts here."));
				return FText::FromString(M->Place + TEXT(" · saved ") + SavedWhen(M->SavedAt));
			})
		];

	// .auto: the case's saves, to choose from (loading); the one chosen in amber with its rule
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	if (!Saving() && !bEmpty)
	{
		List->AddSlot().AutoHeight().Padding(0, 14 * U, 0, 10 * U)[SNew(SBox).HeightOverride(1)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Paper(0.1f))]];
		for (int32 R = 0; R < L.Num(); ++R)
		{
			const FS47SaveMeta& M = L[R];
			auto Lit = [this, C, R] { return O.Mode == TEXT("load") && Card == C && Row == R && !Ask.IsSet(); };
			const FString Kind = M.Kind == TEXT("auto") ? FString(TEXT("AUTO")) : FString::Printf(TEXT("SAVE %d"), M.Slot + 1);
			List->AddSlot().AutoHeight()
			[
				SNew(SS47Pick).OnHover([this, C, R] { Pick(C, R); }).OnClick([this] { Activate(); })
				[
					SNew(SBorder).Padding(FMargin(0)).BorderImage_Lambda([Lit] { return Lit() ? Box(Amber(0.1f)) : Box(FLinearColor::Transparent); })
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(3 * U)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor_Lambda([Lit] { return FSlateColor(Lit() ? Amber() : FLinearColor::Transparent); })]]
						+ SHorizontalBox::Slot().AutoWidth().Padding(6 * U, 1 * U, 10 * U, 1 * U)
						[
							SNew(SBox).MinDesiredWidth(62 * U)[SNew(STextBlock).Text(FText::FromString(Kind)).Font(Term(21, 1)).ColorAndOpacity_Lambda([Lit] { return FSlateColor(Lit() ? Amber() : Body()); })]
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 1 * U)
						[
							// SAVE-SAFETY-20261117: a newer build's save is shown as such (not opened, not written over)
							SNew(STextBlock).Text(FText::FromString(M.Newer() ? FString::Printf(TEXT("NEWER BUILD (%s)"), *(M.Build.IsEmpty() ? FString(TEXT("?")) : M.Build)) : M.Clock + TEXT(" · ") + M.Place.ToUpper()))
							.Font(Term(21, 1)).ColorAndOpacity_Lambda([Lit] { return FSlateColor(Lit() ? Css(0xd9b27f) : Mute()); })
						]
					]
				]
			];
		}
	}

	// .case: the card, amber round the one chosen
	return SNew(SS47Pick).OnHover([this, C] { if (Card != C) Pick(C, 0); }).OnClick([this] { Activate(); })
		[
			SNew(SBorder).Padding(1).BorderImage_Lambda([IsSel] { return Box(FLinearColor::Transparent, IsSel() ? Amber(0.4f) : FLinearColor::Transparent, 1.f); })
			[
				SNew(SBorder).Padding(Pad(18, 18, 18, 16))
				.BorderImage_Lambda([IsSel] { return Box(Css(0x080b13, IsSel() ? 0.94f : 0.88f), IsSel() ? Amber() : Paper(0.14f), 1.f); })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Top]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 12 * U)[Shot]
					+ SVerticalBox::Slot().AutoHeight()[Words]
					+ SVerticalBox::Slot().AutoHeight()[List]
				]
			]
		];
}

void SS47SaveMenu::Render()
{
	S47_USING_THEME
	const FString TitleText = Saving() ? TEXT("SAVE CASE") : O.Mode == TEXT("new") ? (O.bNewFreeform ? TEXT("NEW FREEFORM / CHOOSE CASE") : TEXT("NEW NIGHT")) : bArchive ? TEXT("LOAD CASE / ARCHIVE") : TEXT("LOAD CASE");
	const FString Id = Saving() ? FString::Printf(TEXT("CASE %d // MANUAL SAVES"), SaveCase()) : O.Mode == TEXT("new") ? TEXT("EVERY CASE IS IN USE // CHOOSE ONE TO REPLACE") : TEXT("CASE FILES // SARO ARCHIVE");
	TArray<S47Theme::FHint> Keys;
	// SAVE-SARO-20261108: a Freeform menu that cannot save offers no SAVE (the station rule); the Story's keeps its keys as they were
	if (Saving() && O.bFreeform && !O.Block.IsEmpty()) Keys.Add(S47Theme::FHint{ TEXT("ESC"), TEXT("BACK"), [this] { Close(); } });
	else if (Saving()) Keys = { { TEXT("LEFT RIGHT"), TEXT("SLOT"), nullptr }, { TEXT("ENTER"), TEXT("SAVE"), [this] { Activate(); } }, { TEXT("ESC"), TEXT("BACK"), [this] { Close(); } } };
	else if (O.Mode == TEXT("new")) Keys = { { TEXT("LEFT RIGHT"), TEXT("CASE"), nullptr }, { TEXT("ENTER"), TEXT("REPLACE"), [this] { Activate(); } }, { TEXT("ESC"), TEXT("BACK"), [this] { Close(); } } };
	else if (bArchive) Keys = { { TEXT("UP DOWN"), TEXT("CASE"), nullptr }, { TEXT("ENTER"), TEXT("RESTORE"), [this] { Restore(); } },
		{ TEXT("TAB"), TEXT("CASES"), [this] { ToggleArchive(); } }, { TEXT("ESC"), TEXT("BACK"), [this] { Close(); } } };
	else Keys = { { TEXT("LEFT RIGHT"), TEXT("CASE"), nullptr }, { TEXT("UP DOWN"), TEXT("SAVE"), nullptr }, { TEXT("ENTER"), TEXT("LOAD"), [this] { Activate(); } },
		{ TEXT("DEL"), TEXT("ERASE"), [this] { Erase(); } }, { TEXT("TAB"), TEXT("ARCHIVE"), [this] { ToggleArchive(); } }, { TEXT("ESC"), TEXT("BACK"), [this] { Close(); } } };

	TSharedRef<SHorizontalBox> Cards = SNew(SHorizontalBox);
	for (int32 C = 0; C < 3; ++C) Cards->AddSlot().FillWidth(1.f).VAlign(VAlign_Top).Padding(C ? 28 * U : 0.f, 0, 0, 0)[CardWidget(C)];

	TSharedRef<SOverlay> Root = SNew(SOverlay)
		// .bg { filter: blur(6px) brightness(.4) } and .tint rgba(4,6,11,.6): .16 of the picture is left
		+ SOverlay::Slot()[Backdrop(6.f, Css(0x04060b, 0.84f), false)]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(110, 74, 0, 0))
		[
			SNew(STextBlock).Text(FText::FromString(TitleText)).Font(Heading(56, 2)).ColorAndOpacity(Head())
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Pad(0, 96, 110, 0))
		[
			SNew(STextBlock).Text(FText::FromString(Id)).Font(Term(22, 2)).ColorAndOpacity(Sage())
		]
		+ SOverlay::Slot().VAlign(VAlign_Top).Padding(Pad(110, 170, 110, 0))[bArchive ? ArchiveWidget() : TSharedRef<SWidget>(Cards)]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(Pad(110, 0, 110, 70))
		[
			SNew(STextBlock).Text_Lambda([this] { return FText::FromString(Status); }).Font(Term(22, 1)).AutoWrapText(true)
			.ColorAndOpacity_Lambda([this] { return FSlateColor(bStatusWarn ? Css(0xffd27a) : Phos(0.9f)); })
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(Pad(110, 0, 0, 26))[KeyHints(Keys)]
		+ SOverlay::Slot()[Scanlines()];
	if (Ask)
	{
		// the question, over the cards: Enter or its button does it, Escape or Cancel leaves it
		const TFunction<void()> Act = Ask->Act;
		Root->AddSlot()[SNew(SBorder).BorderImage(Box(Night(0.8f))).Padding(0)];
		Root->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(600 * U)
			[
				Frame(
					SNew(SBox).Padding(Pad(36, 28, 36, 26))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Id)).Font(Term(22, 2)).ColorAndOpacity(Sage())]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 10 * U, 0, 22 * U)
						[
							SNew(STextBlock).Text(FText::FromString(Ask->Text)).Font(Heading(30, 1)).ColorAndOpacity(Head()).AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							// PT159-INPUT-20261121: the chosen answer lit (a load asks with CANCEL chosen); Enter answers with it
							+ SHorizontalBox::Slot().AutoWidth()[Button(Ask->Yes, true, [Act] { if (Act) Act(); }, true, TAttribute<bool>::CreateLambda([this] { return bAskYes; }))]
							+ SHorizontalBox::Slot().AutoWidth().Padding(12 * U, 0, 0, 0)[Button(TEXT("CANCEL"), false, [this] { Ask.Reset(); Render(); }, true, TAttribute<bool>::CreateLambda([this] { return !bAskYes; }))]
							+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SSpacer)]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[KeyHints({ { TEXT("\u2190 \u2192"), TEXT("CHOOSE"), nullptr }, { TEXT("ENTER"), TEXT("OK"), [this] { AnswerAsk(); } }, { TEXT("ESC"), TEXT("CANCEL"), [this] { Ask.Reset(); Render(); } } }, 20)]
						]
					])
			]
		];
	}
	ChildSlot[Root];
}

void SS47SaveMenu::Tick(const FGeometry& G, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(G, InCurrentTime, InDeltaTime);
	S47Theme::KeepFocus(SharedThis(this));
}

void SS47SaveMenu::Pick(int32 C, int32 R)
{
	if (Ask) return;
	Card = FMath::Clamp(C, 0, 2);
	Row = FMath::Clamp(R, 0, FMath::Max(0, CardMetas(Card).Num() - 1));
}

void SS47SaveMenu::Confirm(const FString& Text, const FString& Yes, TFunction<void()> Act, bool bYesFirst)
{
	Ask = FAsk{ Text, Yes, MoveTemp(Act) };
	bAskYes = bYesFirst;
	Render();
}

void SS47SaveMenu::AnswerAsk()
{
	if (!Ask) return;
	if (!bAskYes) { Ask.Reset(); Render(); return; }
	// (a copy: the answer may close the menu)
	const TFunction<void()> Act = Ask->Act;
	if (Act) Act();
}

void SS47SaveMenu::Activate()
{
	if (Ask) return;
	const TArray<FS47SaveMeta> L = CardMetas(Card);
	if (Saving())
	{
		if (!O.Block.IsEmpty()) { Status = O.Block; bStatusWarn = true; return; }
		const int32 S = Card;
		auto Go = [this, S]
		{
			Ask.Reset();
			FString Err;
			const TOptional<FS47SaveMeta> M = O.OnSave ? O.OnSave(S, Err) : TOptional<FS47SaveMeta>();
			if (M)
			{
				Metas.RemoveAll([&](const FS47SaveMeta& X) { return X.Id == M->Id; });
				Metas.Add(*M);
				Status = FString::Printf(TEXT("Saved to save %d."), S + 1); bStatusWarn = false;
				// FEEL-TIERS-20261117: a small quiet receipt, seen when the menu is left (an autosave says nothing)
				if (UI.IsValid()) UI->Toast(S47Feedback::SavedLine(true), S47Feedback::SavedSecs);
			}
			else { Status = Err.IsEmpty() ? TEXT("The save failed. Your earlier saves are unchanged.") : Err; bStatusWarn = true; }
			Render();
		};
		if (L.Num()) Confirm(FString::Printf(TEXT("Overwrite save %d?"), S + 1), TEXT("OVERWRITE"), Go);
		else Go();
		return;
	}
	if (O.Mode == TEXT("new"))
	{
		const int32 Cs = Card + 1;
		auto Go = [this, Cs] { TFunction<void(int32)> Fn = O.OnNewCase; Close(true); if (Fn) Fn(Cs); };
		// SAVE-SAFETY-20261117: nothing is deleted; the case is archived at the new game's first save
		if (L.Num()) Confirm(S47SaveMenu::ArchiveQuestion(Cs, Metas), O.bNewFreeform ? TEXT("START NEW FREEFORM") : TEXT("START NEW NIGHT"), Go);
		else Go();
		return;
	}
	if (bArchive) { Restore(); return; }
	const FS47SaveMeta* M = Shown(Card);
	if (!M) { Status = FString::Printf(TEXT("There is no tape in case %d."), Card + 1); bStatusWarn = false; return; }
	if (M->Newer()) { Status = FString::Printf(TEXT("Saved by a newer build (%s). Not opened."), *(M->Build.IsEmpty() ? FString(TEXT("unknown")) : M->Build)); bStatusWarn = true; return; }
	const FS47SaveMeta Chosen = *M;
	auto Go = [this, Chosen]
	{
		Ask.Reset();
		TFunction<void(const FS47SaveMeta&)> Fn = O.OnLoad;
		Close(true);
		if (Fn) Fn(Chosen);
	};
	// PT159-INPUT-20261121 (playtest of 0.9.159: one click loaded a save over the night being played): with a game in progress the
	// load asks first, CANCEL chosen
	if (O.bConfirmLoad) { Confirm(FString::Printf(TEXT("Load %s? Unsaved progress since the last save is lost."), *S47SaveMenu::KindName(Chosen)), TEXT("LOAD"), Go, false); return; }
	Go();
}

void SS47SaveMenu::ToggleArchive()
{
	if (Ask || O.Mode != TEXT("load")) return;
	bArchive = !bArchive;
	ArcRow = 0;
	Status = bArchive ? (Archive.Num() ? TEXT("Cases put away by NEW GAME. ENTER moves one back into an empty case, with its pictures.") : TEXT("The archive is empty.")) : FString();
	bStatusWarn = false;
	Render();
}

void SS47SaveMenu::Restore()
{
	if (Ask || !bArchive || !Archive.IsValidIndex(ArcRow)) return;
	const FS47ArchivedCase A = Archive[ArcRow];
	Confirm(FString::Printf(TEXT("Move %s back from the archive?"), *S47SaveMenu::CaseLabel(A.CaseId, { A.Newest })), TEXT("RESTORE"), [this, A]
	{
		Ask.Reset();
		int32 Into = 0;
		FString Err;
		if (O.OnRestore && O.OnRestore(A, Into, Err))
		{
			if (O.OnRefresh) O.OnRefresh(Metas, Archive);
			ArcRow = FMath::Clamp(ArcRow, 0, FMath::Max(0, Archive.Num() - 1));
			Status = FString::Printf(TEXT("Restored as CASE %d."), Into); bStatusWarn = false;
		}
		else { Status = Err.IsEmpty() ? TEXT("That case could not be restored. Nothing was changed.") : Err; bStatusWarn = true; }
		Render();
	});
}

TSharedRef<SWidget> SS47SaveMenu::ArchiveWidget()
{
	S47_USING_THEME
	using S47SaveMenuLocal::SS47Pick;
	TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
	if (!Archive.Num())
		L->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("NOTHING IN THE ARCHIVE"))).Font(Term(26, 3)).ColorAndOpacity(Css(0x4d483f))];
	for (int32 R = 0; R < Archive.Num(); ++R)
	{
		const FS47ArchivedCase& A = Archive[R];
		auto Lit = [this, R] { return bArchive && ArcRow == R && !Ask.IsSet(); };
		const FString Line = FString::Printf(TEXT("%s  ·  %s  ·  %s  ·  PUT AWAY FROM CASE %d  ·  %d SAVE%s"), *S47SaveMenu::CaseLabel(A.CaseId, { A.Newest }),
			*A.Newest.Place.ToUpper(), *SavedWhen(A.Newest.SavedAt), A.CaseId, A.Saves, A.Saves == 1 ? TEXT("") : TEXT("S"));
		L->AddSlot().AutoHeight().Padding(0, 0, 0, 6 * U)
		[
			SNew(SS47Pick).OnHover([this, R] { if (!Ask) ArcRow = R; }).OnClick([this] { Restore(); })
			[
				SNew(SBorder).Padding(Pad(10, 6, 10, 6)).BorderImage_Lambda([Lit] { return Lit() ? Box(Amber(0.1f), Amber(), 1.f) : Box(Css(0x080b13, 0.88f), Paper(0.14f), 1.f); })
				[
					SNew(STextBlock).Text(FText::FromString(Line)).Font(Term(22, 1)).AutoWrapText(true).ColorAndOpacity_Lambda([Lit] { return FSlateColor(Lit() ? Amber() : Body()); })
				]
			]
		];
	}
	return L;
}

void SS47SaveMenu::Erase()
{
	if (Ask || O.Mode != TEXT("load") || bArchive) return;
	const FS47SaveMeta* Found = Shown(Card);
	if (!Found) return;
	const FS47SaveMeta M = *Found;
	Confirm(FString::Printf(TEXT("Delete %s?"), *S47SaveMenu::KindName(M).ToLower()), TEXT("DELETE"), [this, M]
	{
		FString Err;
		if (O.OnDelete && !O.OnDelete(M, Err)) { Status = Err.IsEmpty() ? TEXT("That save could not be deleted.") : Err; bStatusWarn = true; return; } // (a failed delete leaves the question up)
		Metas.RemoveAll([&](const FS47SaveMeta& X) { return X.Id == M.Id; });
		Ask.Reset();
		Row = FMath::Clamp(Row, 0, FMath::Max(0, CardMetas(Card).Num() - 1));
		Status = TEXT("Deleted."); bStatusWarn = false;
		Render();
	});
}

FReply SS47SaveMenu::OnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
	const FKey K = E.GetKey();
	if (Ask)
	{
		// PT159-INPUT-20261121: Enter answers with the chosen key (a held key's repeat answers nothing); the arrows choose
		if (K == EKeys::Left || K == EKeys::A || K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_DPad_Up) bAskYes = true;
		else if (K == EKeys::Right || K == EKeys::D || K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_DPad_Down) bAskYes = false;
		else if (K == EKeys::Tab) bAskYes = !bAskYes;
		else if ((K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) && !E.IsRepeat()) AnswerAsk();
		else if (K == EKeys::Escape || K == EKeys::BackSpace || K == EKeys::Gamepad_FaceButton_Right) { Ask.Reset(); Render(); }
		return FReply::Handled();
	}
	if (K == EKeys::Tab || K == EKeys::Gamepad_FaceButton_Top) { ToggleArchive(); return FReply::Handled(); }
	if (bArchive && (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up)) { ArcRow = FMath::Max(0, ArcRow - 1); return FReply::Handled(); }
	if (bArchive && (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down)) { ArcRow = FMath::Clamp(ArcRow + 1, 0, FMath::Max(0, Archive.Num() - 1)); return FReply::Handled(); }
	if (K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left) { Pick(Card - 1, 0); return FReply::Handled(); }
	if (K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right) { Pick(Card + 1, 0); return FReply::Handled(); }
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up) { Pick(Card, Row - 1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down) { Pick(Card, Row + 1); return FReply::Handled(); }
	if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) { Activate(); return FReply::Handled(); }
	if (K == EKeys::Delete || K == EKeys::BackSpace || K == EKeys::Gamepad_FaceButton_Left) { Erase(); return FReply::Handled(); }
	// main.ts: Escape or P with a menu open closes it (back to where it was opened from)
	if (K == EKeys::Escape || K == EKeys::P || K == EKeys::Gamepad_FaceButton_Right) { Close(); return FReply::Handled(); }
	return FReply::Unhandled();
}

FNavigationReply SS47SaveMenu::OnNavigation(const FGeometry& G, const FNavigationEvent& E)
{
	// a gamepad's stick
	if (Ask)
	{
		const EUINavigation N = E.GetNavigationType();
		if (N == EUINavigation::Left || N == EUINavigation::Up) bAskYes = true;
		else if (N == EUINavigation::Right || N == EUINavigation::Down) bAskYes = false;
		return FNavigationReply::Stop();
	}
	if (bArchive)
	{
		if (E.GetNavigationType() == EUINavigation::Up) ArcRow = FMath::Max(0, ArcRow - 1);
		if (E.GetNavigationType() == EUINavigation::Down) ArcRow = FMath::Clamp(ArcRow + 1, 0, FMath::Max(0, Archive.Num() - 1));
		return FNavigationReply::Stop();
	}
	switch (E.GetNavigationType())
	{
	case EUINavigation::Left: Pick(Card - 1, 0); break;
	case EUINavigation::Right: Pick(Card + 1, 0); break;
	case EUINavigation::Up: Pick(Card, Row - 1); break;
	case EUINavigation::Down: Pick(Card, Row + 1); break;
	default: break;
	}
	return FNavigationReply::Stop();
}

bool SS47SaveMenu::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* What) { Lines.Add(FString(bPass ? TEXT("ok   load asks: ") : TEXT("FAIL load asks: ")) + What); bOk &= bPass; };
	const auto Key = [](const FKey& K, bool bRepeat = false) { return FKeyEvent(K, FModifierKeysState(), 0, bRepeat, 0, 0); };
	FS47SaveMeta Save;
	Save.Id = TEXT("pt159-selftest"); Save.CaseId = 1; Save.Kind = TEXT("manual"); Save.Slot = 1; Save.SavedAt = 1000;
	int32 Loaded = 0;
	FS47SaveMenuOpts O;
	O.Mode = TEXT("load"); O.Metas = { Save }; O.ActiveCase = 1;
	O.OnLoad = [&Loaded](const FS47SaveMeta&) { ++Loaded; };
	const FGeometry G;
	{
		// from the title (no game in progress): Enter loads, as before
		const TSharedRef<SS47SaveMenu> Menu = SNew(SS47SaveMenu).UI(nullptr).Opts(O);
		Menu->OnKeyDown(G, Key(EKeys::Enter));
		Check(Loaded == 1 && !Menu->Ask.IsSet(), TEXT("on the title a case loads on Enter, with no question"));
	}
	Loaded = 0;
	O.bConfirmLoad = true;
	const TSharedRef<SS47SaveMenu> Menu = SNew(SS47SaveMenu).UI(nullptr).Opts(O);
	Menu->OnKeyDown(G, Key(EKeys::Enter));
	Check(Loaded == 0 && Menu->Ask.IsSet() && !Menu->bAskYes && Menu->Ask->Text == TEXT("Load SAVE 2? Unsaved progress since the last save is lost."),
		TEXT("in a game Enter asks \"Load SAVE 2? Unsaved progress since the last save is lost.\" with CANCEL chosen"));
	Menu->OnKeyDown(G, Key(EKeys::Enter, true));
	Check(Loaded == 0 && Menu->Ask.IsSet(), TEXT("a held Enter's repeat answers nothing"));
	Menu->OnKeyDown(G, Key(EKeys::Enter));
	Check(Loaded == 0 && !Menu->Ask.IsSet(), TEXT("Enter on CANCEL loads nothing and puts the question away"));
	Menu->OnKeyDown(G, Key(EKeys::Gamepad_FaceButton_Bottom));
	Menu->OnKeyDown(G, Key(EKeys::Gamepad_FaceButton_Right));
	Check(Loaded == 0 && !Menu->Ask.IsSet(), TEXT("B is CANCEL"));
	Menu->OnKeyDown(G, Key(EKeys::Enter));
	Menu->OnKeyDown(G, Key(EKeys::Left));
	Check(Menu->bAskYes, TEXT("Left chooses LOAD"));
	Menu->OnKeyDown(G, Key(EKeys::Enter));
	Check(Loaded == 1, TEXT("LOAD loads, once"));
	return bOk;
}
