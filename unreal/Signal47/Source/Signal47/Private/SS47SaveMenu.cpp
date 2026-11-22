#include "SS47SaveMenu.h"

#include "Engine/Texture2D.h"
#include "S47Image.h"
#include "S47Kit.h"
#include "S47Theme.h"
#include "S47UI.h"
#include "S47Feedback.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Bumper.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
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

// SAVE-VHS-20261122: s47.ui.SaveVhs: the tape rack (1, default) or the old three cards exactly (0)
static TAutoConsoleVariable<int32> CVarSaveVhs(TEXT("s47.ui.SaveVhs"), 1, TEXT("Save and load menus: 1 the tape rack with a CRT preview and a synopsis on the sleeve, 0 the old case cards exactly."), ECVF_Default);

bool S47SaveMenu::Vhs() { return CVarSaveVhs.GetValueOnGameThread() != 0; }

namespace S47SaveMenuLocal
{
	// "FREEFORM / DAY 4" -> 4; 0 when the chapter has no day
	int32 DayOf(const FString& Chapter)
	{
		const int32 At = Chapter.Find(TEXT("DAY "), ESearchCase::IgnoreCase);
		return At == INDEX_NONE ? 0 : FCString::Atoi(*Chapter.Mid(At + 4));
	}
	// "SARO Operations office" -> "SARO"; any other place as it is, in capitals
	FString PlaceShort(const FString& Place)
	{
		if (Place.StartsWith(TEXT("SARO"))) return TEXT("SARO");
		return Place.ToUpper();
	}
}

bool S47SaveMenu::Chewed(const FS47SaveMeta& M)
{
	return M.bChewed || (M.Place.IsEmpty() && M.Clock.IsEmpty() && M.Chapter.IsEmpty() && M.SavedAt <= 0);
}

FString S47SaveMenu::TapeLabel(const FS47SaveMeta& M, bool bCasePrefix)
{
	if (Chewed(M)) return TEXT("CHEWED TAPE");
	if (M.Newer()) return FString::Printf(TEXT("NEWER BUILD (%s)"), *(M.Build.IsEmpty() ? FString(TEXT("?")) : M.Build));
	TArray<FString> Parts;
	if (bCasePrefix) Parts.Add(FString::Printf(TEXT("CASE %d"), M.CaseId));
	const int32 Day = S47SaveMenuLocal::DayOf(M.Chapter);
	if (Day > 0) Parts.Add(FString::Printf(TEXT("NIGHT %d"), Day));
	else { const FString Ch = S47Theme::ChapterLine(M.Chapter).Key; if (!Ch.IsEmpty()) Parts.Add(Ch); }
	if (!M.Place.IsEmpty()) Parts.Add(S47SaveMenuLocal::PlaceShort(M.Place));
	if (!M.Clock.IsEmpty()) Parts.Add(M.Clock.ToUpper());
	return FString::Join(Parts, TEXT(" \u00B7 "));
}

FString S47SaveMenu::SynopsisOf(const FS47SaveMeta& M)
{
	if (Chewed(M)) return TEXT("The tape is chewed. Whatever was on it cannot be played back.");
	if (!M.Synopsis.IsEmpty()) return M.Synopsis;
	// an older save: a line from its chapter, place and date
	const int32 Day = S47SaveMenuLocal::DayOf(M.Chapter);
	FString Out = Day > 0 ? FString::Printf(TEXT("Night %d."), Day) : S47Theme::ChapterLine(M.Chapter).Key;
	if (!Out.IsEmpty() && !Out.EndsWith(TEXT("."))) Out += TEXT(".");
	if (!M.Place.IsEmpty()) Out += FString::Printf(TEXT(" I was at %s%s."), *M.Place, M.Clock.IsEmpty() ? TEXT("") : *(FString(TEXT(", ")) + M.Clock));
	if (M.SavedAt > 0) Out += TEXT(" Saved ") + S47Theme::SavedWhen(M.SavedAt) + TEXT(".");
	return Out.TrimStart();
}

FString S47SaveMenu::Counter(const FS47SaveMeta& M)
{
	if (M.Playtime > 0)
	{
		const int64 T = int64(M.Playtime);
		return FString::Printf(TEXT("%d:%02d:%02d"), int32(T / 3600), int32((T / 60) % 60), int32(T % 60));
	}
	int32 H = 0, Mi = 0;
	if (M.Clock.Len() >= 4 && M.Clock.Contains(TEXT(":"))) { FString L, R; M.Clock.Split(TEXT(":"), &L, &R); H = FCString::Atoi(*L); Mi = FCString::Atoi(*R); }
	return FString::Printf(TEXT("%d:%02d:00"), H, Mi);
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

namespace S47SaveMenuLocal
{
	FString ThumbSample(int32 Tint)
	{
		// a plain generated picture: a dusk sky over a dark ground, one lit window
		const int32 W = 192, H = 108;
		TArray<FColor> Px;
		Px.SetNumUninitialized(W * H);
		for (int32 Y = 0; Y < H; ++Y)
			for (int32 X = 0; X < W; ++X)
			{
				const float Sky = 1.f - float(Y) / 62.f;
				const bool bGround = Y >= 62;
				const float R = bGround ? 14.f : 20.f + 50.f * Sky * (Tint == 0 ? 1.f : 0.5f);
				const float G = bGround ? 12.f : 24.f + 40.f * Sky * (Tint == 1 ? 1.4f : 1.f);
				const float B = bGround ? 10.f : 44.f + 60.f * Sky * (Tint == 2 ? 1.3f : 1.f);
				const bool bWindow = X > 92 && X < 104 && Y > 48 && Y < 58;
				Px[Y * W + X] = bWindow ? FColor(236, 190, 110, 255) : FColor(uint8(FMath::Clamp(R, 0.f, 255.f)), uint8(FMath::Clamp(G, 0.f, 255.f)), uint8(FMath::Clamp(B, 0.f, 255.f)), 255);
			}
		return S47Image::ToDataUrl(Px, W, H, true, 72);
	}

	void FillSample(FS47SaveMenuOpts& Out)
	{
		const double Now = (FDateTime::UtcNow() - FDateTime(1970, 1, 1)).GetTotalMilliseconds();
		auto Make = [Now](const TCHAR* Kind, int32 Slot, double AgoMin, const TCHAR* Chapter, const TCHAR* Place, const TCHAR* Clock, double Play, int32 Tint, const TCHAR* Syn)
		{
			FS47SaveMeta M;
			M.CaseId = 1; M.Kind = Kind; M.Slot = Slot; M.Id = TEXT("sample-") + S47Saves::SaveId(1, M.Kind, Slot);
			M.SavedAt = Now - AgoMin * 60000.0; M.Playtime = Play; M.Chapter = Chapter; M.Place = Place; M.Clock = Clock; M.Synopsis = Syn;
			M.Thumb = ThumbSample(Tint);
			return M;
		};
		Out.Metas.Reset();
		Out.Metas.Add(Make(TEXT("auto"), 0, 3, TEXT("FREEFORM / DAY 4"), TEXT("SARO Operations office"), TEXT("02:14"), 2537, 0,
			TEXT("Night 4. Lights over the dishes, then a long drive out to the cattle guard. Dale wants the bearing by morning.")));
		Out.Metas.Add(Make(TEXT("manual"), 0, 600, TEXT("FREEFORM / DAY 2"), TEXT("Alderete farm"), TEXT("23:48"), 5400, 1,
			TEXT("Night 2. I was at the Alderete farm. I had noticed the animals going quiet. The case file was still open.")));
		Out.Metas.Add(Make(TEXT("manual"), 1, 1700, TEXT("FREEFORM / DAY 3"), TEXT("Highway south"), TEXT("01:05"), 7260, 2, TEXT("")));
		FS47SaveMeta Bad;
		Bad.CaseId = 1; Bad.Kind = TEXT("manual"); Bad.Slot = 2; Bad.Id = TEXT("sample-") + S47Saves::SaveId(1, Bad.Kind, 2); Bad.SavedAt = 1; Bad.bChewed = true;
		Out.Metas.Add(Bad);
		Out.ActiveCase = 1;
		Out.Archive.Reset();
	}

	// the CRT's wear over the picture: a dark edge (a vignette from a few thin frames, no allocation) and tracking noise, one or two white
	// bands moving down for a moment when the selection moves; a chewed tape keeps its bands rolling
	class SS47TapeFx : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47TapeFx) {}
			SLATE_ATTRIBUTE(float, Noise)   // 0..1 across the burst, below 0: none
			SLATE_ATTRIBUTE(bool, bChewed)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { Noise = InArgs._Noise; bChewed = InArgs._bChewed; SetCanTick(false); ForceVolatile(true); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Sz = G.GetLocalSize();
			const float W = Sz.X, H = Sz.Y;
			const FLinearColor Dark(0.f, 0.f, 0.f, 0.1f);
			for (int32 K = 1; K <= 4; ++K)
			{
				const float T = K * H * 0.02f;
				S47Theme::Fill(Out, Layer, G, FVector2f(0, 0), FVector2f(W, T), Dark);
				S47Theme::Fill(Out, Layer, G, FVector2f(0, H - T), FVector2f(W, T), Dark);
				S47Theme::Fill(Out, Layer, G, FVector2f(0, 0), FVector2f(T * 1.4f, H), Dark);
				S47Theme::Fill(Out, Layer, G, FVector2f(W - T * 1.4f, 0), FVector2f(T * 1.4f, H), Dark);
			}
			auto Band = [&](float Y, float Hh, float A)
			{
				const float Y0 = FMath::Max(0.f, Y), Y1 = FMath::Min(H, Y + Hh);
				if (Y1 > Y0) S47Theme::Fill(Out, Layer + 1, G, FVector2f(0, Y0), FVector2f(W, Y1 - Y0), FLinearColor(1.f, 1.f, 1.f, A));
			};
			if (bChewed.Get(false))
			{
				const float T = float(Args.GetCurrentTime());
				S47Theme::Fill(Out, Layer + 1, G, FVector2f(0, 0), Sz, FLinearColor(1.f, 1.f, 1.f, 0.06f));
				Band(FMath::Frac(T * 0.55f) * H * 1.2f - 0.1f * H, H * 0.08f, 0.26f);
				Band(FMath::Frac(T * 0.55f + 0.37f) * H * 1.2f - 0.1f * H, H * 0.03f, 0.34f);
				Band(FMath::Frac(T * 0.9f + 0.7f) * H * 1.2f - 0.1f * H, H * 0.015f, 0.4f);
			}
			else
			{
				const float P = Noise.Get(-1.f);
				if (P >= 0.f && P <= 1.f)
				{
					const float Fade = 1.f - 0.5f * P;
					S47Theme::Fill(Out, Layer + 1, G, FVector2f(0, 0), Sz, FLinearColor(1.f, 1.f, 1.f, 0.05f * (1.f - P)));
					Band(P * H * 1.3f - 0.15f * H, H * 0.07f, 0.22f * Fade);
					Band(P * H * 1.3f - 0.45f * H, H * 0.025f, 0.32f * Fade);
				}
			}
			return Layer + 1;
		}

	private:
		TAttribute<float> Noise;
		TAttribute<bool> bChewed;
	};
}

void S47SaveMenu::Open(US47UI* UI, const FS47SaveMenuOpts& O)
{
	if (!UI) return;
	// SAVE-VHS-20261122: -S47SaveMenuSample (a tool or test run only): four saves in memory, nothing on disk
	FS47SaveMenuOpts Shown = O;
	if (FParse::Param(FCommandLine::Get(), TEXT("S47SaveMenuSample")) && S47Bumper::IsToolRun(FCommandLine::Get(), FApp::IsUnattended()))
	{
		S47SaveMenuLocal::FillSample(Shown);
		// no callback may reach the real store: every disk action is left unwired (the menu skips a null one)
		Shown.OnSave = nullptr; Shown.OnDelete = nullptr; Shown.OnLoad = nullptr; Shown.OnRestore = nullptr; Shown.OnRefresh = nullptr; Shown.OnNewCase = nullptr;
	}
	// ui.open(el, o.onBack)
	UI->Open(SNew(SS47SaveMenu).UI(UI).Opts(Shown), O.OnBack);
	UE_LOG(LogS47SaveMenu, Display, TEXT("S47: case menu %s, %d saves"), *Shown.Mode, Shown.Metas.Num());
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
	bVhs = S47SaveMenu::Vhs();
	Slide.SetNumZeroed(8);
	Rebuild();
	if (bVhs) PlayT = 0; // the blue PLAY screen on opening too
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

// ---------- SAVE-VHS-20261122: the tape rack ----------

void SS47SaveMenu::Rebuild()
{
	RackIdx.Reset();
	if (Saving())
	{
		const int32 Cs = SaveCase();
		for (int32 Slot = 0; Slot < S47Saves::MANUAL; ++Slot)
			RackIdx.Add(Metas.IndexOfByPredicate([Cs, Slot](const FS47SaveMeta& M) { return M.CaseId == Cs && M.Kind == TEXT("manual") && M.Slot == Slot; }));
	}
	else if (O.Mode == TEXT("new"))
	{
		for (int32 C = 0; C < S47Saves::CASES; ++C)
		{
			int32 Newest = INDEX_NONE;
			for (int32 K = 0; K < Metas.Num(); ++K) if (Metas[K].CaseId == C + 1 && (Newest == INDEX_NONE || Metas[K].SavedAt > Metas[Newest].SavedAt)) Newest = K;
			RackIdx.Add(Newest);
		}
	}
	else
	{
		for (int32 K = 0; K < Metas.Num(); ++K) if (Metas[K].CaseId == Card + 1) RackIdx.Add(K);
		RackIdx.StableSort([this](int32 A, int32 B) { return Metas[A].SavedAt > Metas[B].SavedAt; });
		if (!RackIdx.Num()) RackIdx.Add(INDEX_NONE);
	}
	// the words on the tapes, the sleeve and the screen
	RowLabelT.SetNum(8); RowNumT.SetNum(8);
	for (int32 I = 0; I < 8; ++I)
	{
		const FS47SaveMeta* M = TapeMeta(I);
		RowLabelT[I] = M ? FText::FromString(S47SaveMenu::TapeLabel(*M, O.Mode == TEXT("new"))) : FText::GetEmpty();
		RowNumT[I] = M ? FText::FromString(FString::FromInt(O.Mode == TEXT("new") ? M->CaseId : M->Slot + 1)) : (RackIdx.IsValidIndex(I) ? FText::FromString(FString::FromInt(I + 1)) : FText::GetEmpty());
	}
	const FS47SaveMeta* Sel = SelMeta();
	const bool bBad = Sel && S47SaveMenu::Chewed(*Sel);
	ThumbBrush = Sel && !bBad && !Sel->Thumb.IsEmpty() ? S47SaveMenuLocal::Thumb(Sel) : nullptr;
	CounterS = Sel && !bBad ? S47SaveMenu::Counter(*Sel) : FString(TEXT("-:--:--"));
	ScreenNoteT = bBad ? FText::FromString(TEXT("TRACKING LOST")) : !Sel ? FText::FromString(Saving() ? TEXT("BLANK TAPE") : TEXT("NO TAPE")) : Sel->Thumb.IsEmpty() ? FText::FromString(TEXT("NO PICTURE")) : FText::GetEmpty();
	if (!Sel) { SleeveHeadT = FText::FromString(Saving() ? TEXT("BLANK TAPE") : TEXT("NO TAPE")); SleeveT = FText::FromString(Saving() ? TEXT("Nothing recorded here. Record the night on it.") : TEXT("There is nothing on this tape.")); }
	else
	{
		SleeveHeadT = FText::FromString(bBad ? FString(TEXT("UNREADABLE")) : S47SaveMenu::KindName(*Sel) + TEXT(" \u00B7 ") + S47Theme::SavedWhen(Sel->SavedAt));
		SleeveT = FText::FromString(S47SaveMenu::SynopsisOf(*Sel));
	}
}

int32 SS47SaveMenu::SelIdx() const
{
	const int32 N = RackIdx.Num();
	return N ? FMath::Clamp(O.Mode == TEXT("load") ? Row : Card, 0, N - 1) : 0;
}

const FS47SaveMeta* SS47SaveMenu::TapeMeta(int32 I) const
{
	if (!RackIdx.IsValidIndex(I) || !Metas.IsValidIndex(RackIdx[I])) return nullptr;
	return &Metas[RackIdx[I]];
}

void SS47SaveMenu::PlayTape(const TCHAR* Name, float Gain, float Rate)
{
	// existing sound buffers only: "thudSoft" (the clunk of a tape chosen) and "click" (Play, Record)
	if (!UI.IsValid()) return;
	US47Main* M = US47Main::Get(UI.Get());
	if (!M || !IsValid(M->Audio) || !M->Audio->Ctx.IsValid()) return;
	FS47Sound S; S.Gain = Gain; S.Rate = Rate;
	M->Audio->Sfx(Name, S);
}

TSharedRef<SWidget> SS47SaveMenu::TapeRow(int32 I)
{
	S47_USING_THEME
	using S47SaveMenuLocal::SS47Pick;
	// SAVE-VHS2-20261122: a cassette seen end-on: black plastic body, lighter ridges top and bottom, the paper label set into it
	const FSlateBrush* SpineOn = Box(Css(0x0b0b0d), Css(0x4a3a1c), 1.f, 3.f);
	const FSlateBrush* SpineOff = Box(Css(0x0b0b0d), Css(0x2c2c31), 1.f, 3.f);
	const FSlateBrush* RidgeTop = Box(Css(0x3a3a40), FLinearColor::Transparent, 0.f, 2.f);
	const FSlateBrush* RidgeBot = Box(Css(0x26262b), FLinearColor::Transparent, 0.f, 2.f);
	const FSlateBrush* DeckLine = Box(Amber(0.95f), FLinearColor::Transparent, 0.f, 0.f);
	const FSlateBrush* LabelBlank = Box(Css(0x17171a), Css(0x303035), 1.f, 2.f);
	const FSlateBrush* LabelOn = Box(Css(0xf3ead2), Css(0xc4b88e), 1.f, 1.f);
	const FSlateBrush* LabelOff = Box(Css(0xb0a68c), Css(0x8c8268), 1.f, 1.f);
	const FSlateBrush* LabelBad = Box(Css(0x9a8a6c), Css(0x6b2d22), 1.f, 2.f);
	const FSlateBrush* WinBrush = Box(Css(0x040405), Css(0x33353b), 1.f, 2.f);
	const FSlateBrush* StickRed = Box(Css(0xc4372c), FLinearColor::Transparent, 0.f, 2.f);
	const FSlateBrush* StickNum = Box(Css(0xdcd2a6), Css(0x85795a), 1.f, 10.f);
	const FLinearColor InkOn = Ink(), InkOff = Css(0x4a4638), InkBad = Css(0x7a2a1e);
	auto IsSel = [this, I] { return SelIdx() == I && !Ask.IsSet(); };
	auto Choose = [this, I] { if (StackNav()) Pick(I, 0); else Pick(Card, I); };

	return SNew(SS47Pick).OnHover(Choose).OnClick([this, Choose] { if (!Ask) { Choose(); Activate(); } })
		.Visibility_Lambda([this, I] { return RackIdx.IsValidIndex(I) ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SBox).HeightOverride(52 * U)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride_Lambda([this, I] { return FOptionalSize(Slide.IsValidIndex(I) ? Slide[I] : 0.f); })
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SBorder).Padding(0).BorderImage_Lambda([IsSel, SpineOn, SpineOff] { return IsSel() ? SpineOn : SpineOff; })
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SNew(SVerticalBox)
							// the cassette's lighter top ridge
							+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(3 * U)[SNew(SBorder).BorderImage(RidgeTop).Padding(0)]]
							+ SVerticalBox::Slot().FillHeight(1.f).Padding(Pad(8, 3 + (I % 2), 8, 3 + ((I / 2) % 2)))
							[
								SNew(SHorizontalBox)
								// the spine's little window, with the slot's number on a blank tape
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8 * U, 0)
								[
									SNew(SBox).WidthOverride(34 * U).HeightOverride(24 * U)
									[
										SNew(SBorder).BorderImage(WinBrush).Padding(0).HAlign(HAlign_Center).VAlign(VAlign_Center)
										[
											SNew(STextBlock).Font(Term(18)).ColorAndOpacity(Mute()).Text_Lambda([this, I] { return TapeMeta(I) ? FText::GetEmpty() : (RowNumT.IsValidIndex(I) ? RowNumT[I] : FText::GetEmpty()); })
										]
									]
								]
								// the paper label (blank tape: no label)
								+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, (I % 2) * 1.f * U, (I % 3) * 1.5f * U, ((I + 1) % 2) * 1.f * U) // the sticker sits a little crooked
								[
									SNew(SBorder).Padding(Pad(10, 0, 8, 0)).VAlign(VAlign_Center)
									.BorderImage_Lambda([this, I, IsSel, LabelBlank, LabelOn, LabelOff, LabelBad]
									{
										const FS47SaveMeta* M = TapeMeta(I);
										return !M ? LabelBlank : S47SaveMenu::Chewed(*M) ? LabelBad : IsSel() ? LabelOn : LabelOff;
									})
									[
										SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)
										[
											SNew(STextBlock).Font(Hand(30)).Text_Lambda([this, I] { return RowLabelT.IsValidIndex(I) ? RowLabelT[I] : FText::GetEmpty(); })
											.ColorAndOpacity_Lambda([this, I, IsSel, InkOn, InkOff, InkBad]
											{
												const FS47SaveMeta* M = TapeMeta(I);
												return FSlateColor(M && S47SaveMenu::Chewed(*M) ? InkBad : IsSel() ? InkOn : InkOff);
											})
										]
									]
								]
								// the stickers: a small red AUTO, or the manual save's hand-written number
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8 * U, 0, 0, 0)
								[
									SNew(SOverlay)
									+ SOverlay::Slot()
									[
										SNew(SBorder).BorderImage(StickRed).Padding(Pad(6, 1, 6, 1))
										.Visibility_Lambda([this, I] { const FS47SaveMeta* M = TapeMeta(I); return M && !S47SaveMenu::Chewed(*M) && M->Kind == TEXT("auto") ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
										[
											SNew(STextBlock).Text(FText::FromString(TEXT("AUTO"))).Font(Term(18, 1)).ColorAndOpacity(Css(0xfff3e0))
										]
									]
									+ SOverlay::Slot()
									[
										SNew(SBorder).BorderImage(StickNum).Padding(Pad(8, 0, 8, 0))
										.Visibility_Lambda([this, I] { const FS47SaveMeta* M = TapeMeta(I); return M && !S47SaveMenu::Chewed(*M) && M->Kind != TEXT("auto") ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
										[
											SNew(STextBlock).Font(Hand(26)).ColorAndOpacity(Css(0x2a2a6a)).Text_Lambda([this, I] { return RowNumT.IsValidIndex(I) ? RowNumT[I] : FText::GetEmpty(); })
										]
									]
								]
							]
							// ... and its bottom ridge
							+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(3 * U)[SNew(SBorder).BorderImage(RidgeBot).Padding(0)]]
						]
						// SAVE-VHS2-20261122: the thin amber line of a tape that is in the deck
						+ SOverlay::Slot().HAlign(HAlign_Left)
						[
							SNew(SBox).WidthOverride(3 * U)[SNew(SBorder).BorderImage(DeckLine).Padding(0).Visibility_Lambda([IsSel] { return IsSel() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })]
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SS47SaveMenu::VhsBody()
{
	S47_USING_THEME
	using S47SaveMenuLocal::SS47Pick;
	using S47SaveMenuLocal::SS47TapeFx;

	// the rack's head: the cases to choose from (load), or what the rack holds
	TSharedPtr<SWidget> Head_;
	if (O.Mode == TEXT("load"))
	{
		TSharedRef<SHorizontalBox> Tabs_ = SNew(SHorizontalBox);
		for (int32 C = 0; C < S47Saves::CASES; ++C)
		{
			Tabs_->AddSlot().AutoWidth().Padding(C ? 22 * U : 0.f, 0, 0, 0)
			[
				SNew(SS47Pick).OnHover([this, C] { Pick(C, 0); }).OnClick([this, C] { Pick(C, 0); })
				[
					SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("CASE %d"), C + 1))).Font(Term(30, 3))
					.ColorAndOpacity_Lambda([this, C] { return FSlateColor(Card == C ? Amber() : Arrow()); })
				]
			];
		}
		Head_ = Tabs_;
	}
	else
	{
		Head_ = SNew(STextBlock).Text(FText::FromString(Saving() ? FString::Printf(TEXT("CASE %d \u00B7 BLANK TAPES AND RECORDINGS"), SaveCase()) : FString(TEXT("CHOOSE A CASE TO REPLACE")))).Font(Term(26, 2)).ColorAndOpacity(Amber());
	}

	TSharedRef<SVerticalBox> Rack = SNew(SVerticalBox);
	const int32 Rows = O.Mode == TEXT("load") ? 8 : 3;
	for (int32 I = 0; I < Rows; ++I) Rack->AddSlot().AutoHeight().Padding(0, 0, 0, 5 * U)[TapeRow(I)];

	const FSlateBrush* Bezel = Box(Css(0x17181c), Css(0x3b3d44), 2.f, 16.f);
	const FSlateBrush* Sleeve = Box(Css(0xe6dcc0), Css(0x8a7e62), 1.f, 2.f);
	const FSlateBrush* RecDot = Box(Css(0xe0301f), FLinearColor::Transparent, 0.f, 8.f);
	const FSlateBrush* BlueScreen = Box(Css(0x1d2fb4));

	TSharedRef<SWidget> Crt = SNew(SBox).WidthOverride(620 * U).HeightOverride(364 * U)
		[
			SNew(SBorder).BorderImage(Bezel).Padding(Pad(22, 20, 22, 24))
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBorder).BorderImage(Box(Css(0x020306))).Padding(0)]
				+ SOverlay::Slot().Padding(1)
				[
					SNew(SImage).Image_Lambda([this] { return ThumbBrush; })
					// SAVE-VHS2-20261122: the picture fades in once the blue VCR screen is gone
					.ColorAndOpacity_Lambda([this] { const FS47SaveMeta* M = SelMeta(); const bool bBlue = PlayT >= 0.0 && !Saving() && M && !S47SaveMenu::Chewed(*M); /* same condition as the blue screen: no blue, no fade */ return FSlateColor(FLinearColor(1.f, 1.f, 1.f, !bBlue ? 1.f : FMath::Clamp(float((PlayT - 0.18) / 0.14), 0.f, 1.f))); })
					.Visibility_Lambda([this] { return ThumbBrush ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Term(30, 3)).ColorAndOpacity(Css(0x6a655a)).Text_Lambda([this] { return ScreenNoteT; })
					.Visibility_Lambda([this] { return ScreenNoteT.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
				]
				+ SOverlay::Slot()
				[
					SNew(SS47TapeFx)
					.Noise_Lambda([this] { return NoiseT >= 0.0 ? float(NoiseT / 0.4) : -1.f; })
					.bChewed_Lambda([this] { const FS47SaveMeta* M = SelMeta(); return M && S47SaveMenu::Chewed(*M); })
				]
				// SAVE-VHS2-20261122: the blue VCR screen for 0.3 s when a playable tape is chosen; the PLAY below sits on it
				+ SOverlay::Slot().Padding(1)
				[
					SNew(SBorder).BorderImage(BlueScreen).Padding(0)
					.BorderBackgroundColor_Lambda([this] { return FSlateColor(FLinearColor(1.f, 1.f, 1.f, PlayT < 0.0 ? 0.f : 1.f - FMath::Clamp(float((PlayT - 0.18) / 0.14), 0.f, 1.f))); })
					.Visibility_Lambda([this] { const FS47SaveMeta* M = SelMeta(); return PlayT >= 0.0 && !Saving() && M && !S47SaveMenu::Chewed(*M) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				]
				+ SOverlay::Slot()[Scanlines(0.3f)]
				// the VCR's on-screen display: PLAY (load), REC with its red dot (save), STOP (nothing to play)
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(16, 12, 0, 0))
				[
					SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SNew(SS47Osd).Px(30).Text(FString(TEXT("PLAY"))).bPlay(true)
						.Visibility_Lambda([this] { const FS47SaveMeta* M = SelMeta(); return !Saving() && M && !S47SaveMenu::Chewed(*M) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					]
					+ SOverlay::Slot()
					[
						SNew(SHorizontalBox)
						.Visibility_Lambda([this] { return Saving() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8 * U, 0)[SNew(SBox).WidthOverride(14 * U).HeightOverride(14 * U)[SNew(SBorder).BorderImage(RecDot).Padding(0)]]
						+ SHorizontalBox::Slot().AutoWidth()[SNew(SS47Osd).Px(30).Text(FString(TEXT("REC")))]
					]
					+ SOverlay::Slot()
					[
						SNew(SS47Osd).Px(30).Text(FString(TEXT("STOP")))
						.Visibility_Lambda([this] { const FS47SaveMeta* M = SelMeta(); return !Saving() && (!M || S47SaveMenu::Chewed(*M)) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Pad(0, 0, 16, 10))
				[
					SNew(SS47Osd).Px(26).Text_Lambda([this] { return CounterS; })
				]
			]
		];

	// the sleeve under the screen: the synopsis in the notebook's hand
	TSharedRef<SWidget> Sleeve_ = SNew(SBox).WidthOverride(620 * U).HeightOverride(150 * U).Clipping(EWidgetClipping::ClipToBounds)
		[
			SNew(SBorder).BorderImage(Sleeve).Padding(Pad(18, 10, 18, 8))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(Term(20, 2)).ColorAndOpacity(Css(0x5a5140)).Text_Lambda([this] { return SleeveHeadT; })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2 * U, 0, 0)
				[
					SNew(STextBlock).Font(Hand(30)).ColorAndOpacity(Css(0x1e2430)).AutoWrapText(true).Text_Lambda([this] { return SleeveT; })
				]
			]
		];

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Top)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12 * U)[Head_.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight()[Rack]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(36 * U, 0, 0, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Crt]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 12 * U, 0, 0)[Sleeve_]
		];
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
	if (bVhs) Rebuild();
	TArray<S47Theme::FHint> Keys;
	// SAVE-SARO-20261108: a Freeform menu that cannot save offers no SAVE (the station rule); the Story's keeps its keys as they were
	if (Saving() && O.bFreeform && !O.Block.IsEmpty()) Keys.Add(S47Theme::FHint{ TEXT("ESC"), bVhs ? TEXT("EJECT") : TEXT("BACK"), [this] { Close(); } });
	else if (Saving() && bVhs) Keys = { { TEXT("UP DOWN"), TEXT("TAPE"), nullptr }, { TEXT("ENTER"), TEXT("RECORD"), [this] { Activate(); } }, { TEXT("ESC"), TEXT("EJECT"), [this] { Close(); } } };
	else if (O.Mode == TEXT("new") && bVhs) Keys = { { TEXT("UP DOWN"), TEXT("CASE"), nullptr }, { TEXT("ENTER"), TEXT("REPLACE"), [this] { Activate(); } }, { TEXT("ESC"), TEXT("EJECT"), [this] { Close(); } } };
	else if (Saving()) Keys = { { TEXT("LEFT RIGHT"), TEXT("SLOT"), nullptr }, { TEXT("ENTER"), TEXT("SAVE"), [this] { Activate(); } }, { TEXT("ESC"), TEXT("BACK"), [this] { Close(); } } };
	else if (O.Mode == TEXT("new")) Keys = { { TEXT("LEFT RIGHT"), TEXT("CASE"), nullptr }, { TEXT("ENTER"), TEXT("REPLACE"), [this] { Activate(); } }, { TEXT("ESC"), TEXT("BACK"), [this] { Close(); } } };
	else if (bArchive) Keys = { { TEXT("UP DOWN"), TEXT("CASE"), nullptr }, { TEXT("ENTER"), TEXT("RESTORE"), [this] { Restore(); } },
		{ TEXT("TAB"), TEXT("CASES"), [this] { ToggleArchive(); } }, { TEXT("ESC"), TEXT("BACK"), [this] { Close(); } } };
	else if (bVhs) Keys = { { TEXT("LEFT RIGHT"), TEXT("CASE"), nullptr }, { TEXT("UP DOWN"), TEXT("TAPE"), nullptr }, { TEXT("ENTER"), TEXT("PLAY"), [this] { Activate(); } },
		{ TEXT("DEL"), TEXT("ERASE"), [this] { Erase(); } }, { TEXT("TAB"), TEXT("ARCHIVE"), [this] { ToggleArchive(); } }, { TEXT("ESC"), TEXT("EJECT"), [this] { Close(); } } };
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
		+ SOverlay::Slot().VAlign(VAlign_Top).Padding(Pad(110, 170, 110, 0))[bArchive ? ArchiveWidget() : bVhs ? VhsBody() : TSharedRef<SWidget>(Cards)]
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
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							// SAVE-VHS-20261122: recording over a tape carries the VCR's small red REC dot
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8 * U, 0)
							[
								SNew(SBox).WidthOverride(12 * U).HeightOverride(12 * U).Visibility(bVhs && Ask->Yes == TEXT("RECORD OVER") ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
								[SNew(SBorder).BorderImage(Box(Css(0xe0301f), FLinearColor::Transparent, 0.f, 6.f)).Padding(0)]
							]
							+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(Id)).Font(Term(22, 2)).ColorAndOpacity(Sage())]
						]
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
	if (bVhs)
	{
		// the chosen tape slides out of the rack a little, eased; the tracking noise runs 0.4 s
		const int32 Sel = SelIdx();
		for (int32 I = 0; I < Slide.Num(); ++I) Slide[I] = FMath::FInterpTo(Slide[I], (I == Sel && !Ask.IsSet()) ? 24.f * S47Theme::U : 0.f, InDeltaTime, 14.f);
		if (NoiseT >= 0.0) { NoiseT += InDeltaTime; if (NoiseT > 0.4) NoiseT = -1; }
		if (PlayT >= 0.0) { PlayT += InDeltaTime; if (PlayT > 0.32) PlayT = -1; }
	}
}

void SS47SaveMenu::Pick(int32 C, int32 R)
{
	if (Ask) return;
	const int32 WasCard = Card, WasRow = Row;
	Card = FMath::Clamp(C, 0, 2);
	Row = FMath::Clamp(R, 0, FMath::Max(0, CardMetas(Card).Num() - 1));
	if (bVhs && (WasCard != Card || WasRow != Row))
	{
		// SAVE-VHS-20261122: another tape: the rack and the words are made again, the picture tracks for a moment, the tape clunks
		Rebuild();
		NoiseT = 0;
		PlayT = 0;
		PlayTape(TEXT("thudSoft"), 0.22f, 1.6f);
	}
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
				if (bVhs) PlayTape(TEXT("click"), 0.5f, 0.8f);
				// FEEL-TIERS-20261117: a small quiet receipt, seen when the menu is left (an autosave says nothing)
				if (UI.IsValid()) UI->Toast(S47Feedback::SavedLine(true), S47Feedback::SavedSecs);
			}
			else { Status = Err.IsEmpty() ? TEXT("The save failed. Your earlier saves are unchanged.") : Err; bStatusWarn = true; }
			Render();
		};
		if (L.Num()) Confirm(FString::Printf(TEXT("Overwrite save %d?"), S + 1), bVhs ? TEXT("RECORD OVER") : TEXT("OVERWRITE"), Go);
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
	// SAVE-VHS-20261122: a chewed tape cannot be played
	if (bVhs && S47SaveMenu::Chewed(*M)) { Status = TEXT("The tape is chewed. It cannot be played. ERASE it, or eject."); bStatusWarn = true; return; }
	const FS47SaveMeta Chosen = *M;
	auto Go = [this, Chosen]
	{
		Ask.Reset();
		if (bVhs) PlayTape(TEXT("click"), 0.6f, 0.9f);
		TFunction<void(const FS47SaveMeta&)> Fn = O.OnLoad;
		Close(true);
		if (Fn) Fn(Chosen);
	};
	// PT159-INPUT-20261121 (playtest of 0.9.159: one click loaded a save over the night being played): with a game in progress the
	// load asks first, CANCEL chosen
	if (O.bConfirmLoad) { Confirm(FString::Printf(TEXT("Load %s? Unsaved progress since the last save is lost."), *S47SaveMenu::KindName(Chosen)), bVhs ? TEXT("PLAY") : TEXT("LOAD"), Go, false); return; }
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
	Confirm(FString::Printf(TEXT("Delete %s?"), *S47SaveMenu::KindName(M).ToLower()), bVhs ? TEXT("ERASE") : TEXT("DELETE"), [this, M]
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
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up) { if (StackNav()) Pick(Card - 1, 0); else Pick(Card, Row - 1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down) { if (StackNav()) Pick(Card + 1, 0); else Pick(Card, Row + 1); return FReply::Handled(); }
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
	case EUINavigation::Up: if (StackNav()) Pick(Card - 1, 0); else Pick(Card, Row - 1); break;
	case EUINavigation::Down: if (StackNav()) Pick(Card + 1, 0); else Pick(Card, Row + 1); break;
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
