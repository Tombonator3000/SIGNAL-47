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
#include "S47GameStyle.h"
#include "S47Gamepad.h"
#include "SS47Widgets.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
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

// SAVE-VHS-POLISH-20261123 (Tom's pictures of d174: the spine labels hard to read and the cassettes weak at 1080p)
static TAutoConsoleVariable<int32> CVarSaveVhsPolish(TEXT("s47.ui.SaveVhsPolish"), 1, TEXT("Tape rack look (with s47.ui.SaveVhs 1): 1 white spine labels in black marker, the chosen tape pulled out with a shadow, green VCR OSD and scan lines on the CRT, the synopsis in the notebook's pen, a red AUTO sticker and a chewed tape that spills its tape; 0 the rack exactly as in d174. Read when the menu is drawn."), ECVF_Default);

bool S47SaveMenu::VhsPolish() { return CVarSaveVhsPolish.GetValueOnGameThread() != 0; }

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
		SLATE_BEGIN_ARGS(SS47TapeFx) : _bPolish(false) {}
			SLATE_ATTRIBUTE(float, Noise)   // 0..1 across the burst, below 0: none
			SLATE_ATTRIBUTE(bool, bChewed)
			SLATE_ARGUMENT(bool, bPolish)   // SAVE-VHS-POLISH-20261123: the tube's own scan lines, its hum bar, and snow on a chewed tape
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { Noise = InArgs._Noise; bChewed = InArgs._bChewed; bPolish = InArgs._bPolish; SetCanTick(false); ForceVolatile(true); }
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
			if (!bPolish) return Layer + 1;
			// SAVE-VHS-POLISH-20261123: the tube's scan lines, spaced in whole screen pixels from the picture's own size (about 107 lines at
			// any resolution: 4 px apart at 1080p, 5 at 1440p, 7 at 2160p), so they stay visible and even at every Slate DPI; the theme's
			// lines are 3 screen pixels apart and fade to a fine grey at 4K
			const float Sc = FMath::Max(0.1f, G.Scale);
			const float StepPx = FMath::Max(3.f, FMath::RoundToFloat(3.f * S47Theme::U * Sc)), LinePx = FMath::Max(1.f, FMath::RoundToFloat(StepPx * 0.42f));
			const float Step = StepPx / Sc, Line = LinePx / Sc;
			const FLinearColor ScanC(0.f, 0.f, 0.f, 0.34f);
			for (float Y = 0.f; Y < H; Y += Step) S47Theme::Fill(Out, Layer + 2, G, FVector2f(0, Y), FVector2f(W, FMath::Min(Line, H - Y)), ScanC);
			const float T = float(Args.GetCurrentTime());
			// the hum bar: a soft lighter band rolling down the tube every seven seconds
			const float HumY = FMath::Frac(T / 7.f) * H * 1.4f - 0.2f * H;
			for (int32 K = 0; K < 6; ++K)
			{
				const float A = 0.012f * (3.f - FMath::Abs(K - 2.5f));
				const float Y0 = FMath::Max(0.f, HumY + K * H * 0.03f), Y1 = FMath::Min(H, HumY + (K + 1) * H * 0.03f);
				if (Y1 > Y0) S47Theme::Fill(Out, Layer + 2, G, FVector2f(0, Y0), FVector2f(W, Y1 - Y0), FLinearColor(1.f, 1.f, 1.f, A));
			}
			if (bChewed.Get(false))
			{
				// snow: the grey of a tape with nothing readable on it, new specks 24 times a second (a hash of the frame, nothing kept); on the
				// tube's own layer, under the rolling tracking bands
				S47Theme::Fill(Out, Layer, G, FVector2f(0, 0), Sz, FLinearColor(0.32f, 0.32f, 0.33f, 0.55f));
				const uint32 Frame = uint32(FMath::Max(0.f, T) * 24.f);
				for (uint32 K = 0; K < 300u; ++K)
				{
					uint32 N = (Frame * 7919u + K * 104729u) * 1664525u + 1013904223u;
					N ^= N >> 13; N *= 0x5bd1e995u; N ^= N >> 15;
					const float X = float(N % 1000u) / 1000.f * W, Y = float((N / 1000u) % 1000u) / 1000.f * H;
					const float Wd = (2.f + float((N >> 20) % 9u)) * S47Theme::U, Hh = (1.f + float((N >> 28) % 2u)) * S47Theme::U;
					const bool bDark = (N >> 7) & 1u;
					S47Theme::Fill(Out, Layer, G, FVector2f(X, Y), FVector2f(FMath::Min(Wd, W - X), Hh),
						bDark ? FLinearColor(0.f, 0.f, 0.f, 0.5f) : FLinearColor(1.f, 1.f, 1.f, 0.25f + 0.5f * float((N >> 8) % 100u) / 100.f));
				}
			}
			return Layer + 2;
		}

	private:
		TAttribute<float> Noise;
		TAttribute<bool> bChewed;
		bool bPolish = false;
	};

	// SAVE-VHS-POLISH-20261123: a cassette's ribbed grip at each end of its spine (the moulded ridges every VHS tape has)
	class SS47Ribs : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47Ribs) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) { SetCanTick(false); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(16.f * S47Theme::U, 8.f); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Sz = G.GetLocalSize();
			const float Bar = 1.6f * S47Theme::U, Pitch = 4.f * S47Theme::U, Inset = 5.f * S47Theme::U;
			const FLinearColor Lit = S47Theme::Css(0x3d3d44), Dark = S47Theme::Css(0x050506);
			for (float X = Pitch * 0.5f; X + Bar <= Sz.X; X += Pitch)
			{
				S47Theme::Fill(Out, Layer, G, FVector2f(X, Inset), FVector2f(Bar, FMath::Max(0.f, Sz.Y - 2.f * Inset)), Lit);
				S47Theme::Fill(Out, Layer, G, FVector2f(X + Bar, Inset), FVector2f(Bar * 0.5f, FMath::Max(0.f, Sz.Y - 2.f * Inset)), Dark);
			}
			return Layer;
		}
	};

	// SAVE-VHS-POLISH-20261123: a chewed tape's spilled tape: two brown strands crinkling out of the cassette across its label and over
	// its edge, drawn as short turned strips along a path (no points kept, nothing allocated)
	class SS47Spill : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47Spill) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) { SetCanTick(false); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Sz = G.GetLocalSize();
			const float W = Sz.X, H = Sz.Y, Wd = 2.6f * S47Theme::U;
			const FLinearColor Tape = S47Theme::Css(0x3e2a17), Sheen = S47Theme::Css(0x8a6a42);
			const FSlateBrush* White = S47Theme::White();
			auto At = [W, H](int32 Strand, float T)
			{
				const float Ph = Strand ? 1.9f : 0.f;
				// out of the cassette at the label's middle, looping wider towards the end and sagging over the spine's lower edge
				return FVector2f(W * (0.52f + 0.4f * T + 0.035f * FMath::Sin(T * 23.f + Ph)),
					H * (0.45f + (0.3f + 0.35f * T) * FMath::Sin(T * 9.5f + Ph) + 0.25f * T));
			};
			constexpr int32 Segs = 34;
			for (int32 S = 0; S < 2; ++S)
			{
				FVector2f A = At(S, 0.f);
				for (int32 K = 1; K <= Segs; ++K)
				{
					const FVector2f B = At(S, float(K) / Segs);
					const FVector2f D = B - A;
					const float Len = D.Size();
					if (Len > 0.01f)
					{
						const FPaintGeometry PG = G.ToPaintGeometry(FVector2f(Len + Wd * 0.5f, Wd), FSlateLayoutTransform(A - FVector2f(0.f, Wd * 0.5f)),
							FSlateRenderTransform(FQuat2D(FMath::Atan2(D.Y, D.X))), FVector2f(0.f, 0.5f));
						FSlateDrawElement::MakeBox(Out, Layer, PG, White, ESlateDrawEffect::None, (K + S) % 3 == 0 ? Sheen : Tape);
					}
					A = B;
				}
			}
			return Layer;
		}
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
	bPolish = bVhs && S47SaveMenu::VhsPolish(); // SAVE-VHS-POLISH-20261123 (read again whenever the menu is drawn)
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
	CounterT = FText::FromString(CounterS); // SAVE-VHS-POLISH-20261123: the green counter's words, made here and never per frame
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
	if (bPolish) return PolishTape(I); // SAVE-VHS-POLISH-20261123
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
	if (bPolish) return PolishBody(Head_.ToSharedRef()); // SAVE-VHS-POLISH-20261123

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

// ---------- SAVE-VHS-POLISH-20261123: the rack made to read at 1080p (s47.ui.SaveVhsPolish) ----------
// Tom's pictures of d174: the spine labels were hard to read and the cassettes did not look like cassettes at 1080p. Every size here is in
// mockup pixels times U (Slate units), so the rack keeps its proportions at 1080p, 1440p and 2160p (Slate's DPI scale 1, 1.33, 2), and the
// words keep their size relative to the screen. The spine's hand is 48 screen pixels high at 1080p (64 at 1440p, 96 at 2160p).

namespace S47SaveMenuLocal
{
	// the polished rack's measures in mockup pixels: a row and the gap under it, how far the chosen tape is pulled out (each row keeps the
	// room for it), the ribbed grips, the sticker's place, the shelf's frame
	constexpr float PolRowH = 64.f, PolGap = 6.f, PolSlide = 56.f, PolRib = 16.f, PolStick = 76.f, PolFrame = 12.f;

	// a hand in marker: Reenie Beanie's thin pen widened by a one-pixel outline in the ink's own colour (Slate scales the outline with its
	// DPI: 1 px at 1080p and 1440p, 2 px at 2160p)
	FSlateFontInfo Marker(float MockPx, const FLinearColor& InkC)
	{
		FSlateFontInfo F = S47Theme::Hand(MockPx);
		F.OutlineSettings = FFontOutlineSettings(1, InkC);
		return F;
	}

	// the VCR's own signs in its blocky on-screen display: the play triangle in steps (as a character generator drew it) or the stop square,
	// over its dark edge; boxes only, nothing allocated
	class SS47OsdSign : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47OsdSign) : _bStop(false), _Color(FLinearColor::White), _Shade(FLinearColor::Black) {}
			SLATE_ARGUMENT(bool, bStop)
			SLATE_ARGUMENT(FLinearColor, Color)
			SLATE_ARGUMENT(FLinearColor, Shade)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { bStop = InArgs._bStop; Color = InArgs._Color; Shade = InArgs._Shade; SetCanTick(false); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(26.f * S47Theme::U, 28.f * S47Theme::U); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Sz = G.GetLocalSize();
			const float D = 1.6f * S47Theme::U, Step = 2.f * S47Theme::U;
			const float W = FMath::Max(0.f, Sz.X - D), H = FMath::Max(0.f, Sz.Y - D);
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				const FVector2f Off = Pass ? FVector2f(0.f, 0.f) : FVector2f(D, D);
				const FLinearColor C = Pass ? Color : Shade;
				if (bStop) { S47Theme::Fill(Out, Layer + Pass, G, Off + FVector2f(W * 0.12f, H * 0.12f), FVector2f(W * 0.76f, H * 0.76f), C); continue; }
				for (float Y = 0.f; Y < H - 0.01f; Y += Step)
				{
					const float Mid = (Y + Step * 0.5f) / FMath::Max(1.f, H);
					S47Theme::Fill(Out, Layer + Pass, G, Off + FVector2f(0.f, Y), FVector2f(W * (1.f - FMath::Abs(Mid * 2.f - 1.f)), FMath::Min(Step, H - Y)), C);
				}
			}
			return Layer + 1;
		}

	private:
		bool bStop = false;
		FLinearColor Color, Shade;
	};
}

TSharedRef<SWidget> SS47SaveMenu::PolishTape(int32 I)
{
	S47_USING_THEME
	using S47SaveMenuLocal::SS47Pick;
	using S47SaveMenuLocal::SS47Ribs;
	using S47SaveMenuLocal::SS47Spill;
	namespace L = S47SaveMenuLocal;
	// a cassette seen end-on: black plastic, ribbed grips at both ends, a white paper label written on in black marker
	const FSlateBrush* BodyOff = Box(Css(0x0c0c0f), Css(0x2e2e34), 1.f, 3.f);
	const FSlateBrush* BodyOn = Box(Css(0x111115), Amber(0.9f), 1.f, 3.f);
	const FSlateBrush* RidgeTop = Box(Css(0x3f3f46), FLinearColor::Transparent, 0.f, 2.f);
	const FSlateBrush* RidgeBot = Box(Css(0x202025), FLinearColor::Transparent, 0.f, 2.f);
	const FSlateBrush* LabelOn = Box(Css(0xfbf8ee), Css(0xd8d1bc), 1.f, 1.f);
	const FSlateBrush* LabelOff = Box(Css(0xe2dccd), Css(0xb7b09a), 1.f, 1.f);
	const FSlateBrush* LabelBlank = Box(Css(0xc9c4b5), Css(0x9f9986), 1.f, 1.f);
	const FSlateBrush* LabelBad = Box(Css(0xc2a978), Css(0x7a2a1e), 1.f, 1.f);   // stained and torn
	const FSlateBrush* StickRed = Box(Css(0xd8322a), Css(0xff8a74), 1.f, 3.f);
	const FSlateBrush* StickNum = Box(Css(0xf3ecd2), Css(0x8c8160), 1.f, 12.f);
	const FSlateBrush* DeckLine = Box(Amber(0.95f));
	const FLinearColor InkK = Css(0x101115), InkRed = Css(0x9c241a), Pencil = Css(0x6f6a58), PenBlue = S47Game::InkBlue();
	const FSlateFontInfo Spine = L::Marker(S47SaveMenu::PolishLabelPx, InkK), SpineBad = L::Marker(S47SaveMenu::PolishLabelPx, InkRed);
	const FSlateFontInfo NumFont = L::Marker(34.f, PenBlue), CrossFont = L::Marker(46.f, InkRed);
	auto IsSel = [this, I] { return SelIdx() == I && !Ask.IsSet(); };
	auto Bad = [this, I] { const FS47SaveMeta* M = TapeMeta(I); return M && S47SaveMenu::Chewed(*M); };
	auto Vis = [](bool bOn) { return bOn ? EVisibility::HitTestInvisible : EVisibility::Collapsed; };
	auto Choose = [this, I] { if (StackNav()) Pick(I, 0); else Pick(Card, I); };
	auto LabelText = [this, I] { return RowLabelT.IsValidIndex(I) ? RowLabelT[I] : FText::GetEmpty(); };

	// the label's words: the night, place and clock in marker (a chewed tape's in red), made smaller only when they would not fit the strip;
	// a blank tape's label has only "blank" pencilled on it
	TSharedRef<SWidget> Words = SNew(SOverlay)
		+ SOverlay::Slot().VAlign(VAlign_Center)
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left).VAlign(VAlign_Center)
			.Visibility_Lambda([this, I, Bad, Vis] { return Vis(TapeMeta(I) && !Bad()); })
			[
				SNew(STextBlock).Font(Spine).ColorAndOpacity(InkK).Text_Lambda(LabelText)
			]
		]
		+ SOverlay::Slot().VAlign(VAlign_Center)
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left).VAlign(VAlign_Center)
			.Visibility_Lambda([Bad, Vis] { return Vis(Bad()); })
			[
				SNew(STextBlock).Font(SpineBad).ColorAndOpacity(InkRed).Text_Lambda(LabelText)
			]
		]
		+ SOverlay::Slot().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Hand(32)).ColorAndOpacity(Pencil).Text(FText::FromString(TEXT("blank")))
			.Visibility_Lambda([this, I, Vis] { return Vis(RackIdx.IsValidIndex(I) && !TapeMeta(I)); })
		];

	// the stickers beside the label: a red AUTO, a manual save's (or an empty slot's) number in blue pen on a round one, a chewed tape's red cross
	TSharedRef<SWidget> Sticker = SNew(SBox).WidthOverride(L::PolStick * U).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBorder).BorderImage(StickRed).Padding(Pad(8, 2, 8, 1))
				.RenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(-5.f)))).RenderTransformPivot(FVector2D(0.5f, 0.5f))
				.Visibility_Lambda([this, I, Bad, Vis] { const FS47SaveMeta* M = TapeMeta(I); return Vis(M && !Bad() && M->Kind == TEXT("auto")); })
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("AUTO"))).Font(Term(26, 2)).ColorAndOpacity(Css(0xfff8ee))
					.ShadowOffset(FVector2D(U, U)).ShadowColorAndOpacity(Css(0x5a0d08, 0.8f))
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBorder).BorderImage(StickNum).Padding(Pad(11, 0, 11, 0))
				.Visibility_Lambda([this, I, Bad, Vis] { const FS47SaveMeta* M = TapeMeta(I); return Vis(RackIdx.IsValidIndex(I) && (!M || (!Bad() && M->Kind != TEXT("auto")))); })
				[
					SNew(STextBlock).Font(NumFont).ColorAndOpacity(PenBlue).Text_Lambda([this, I] { return RowNumT.IsValidIndex(I) ? RowNumT[I] : FText::GetEmpty(); })
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(CrossFont).ColorAndOpacity(InkRed).Text(FText::FromString(TEXT("X"))).Visibility_Lambda([Bad, Vis] { return Vis(Bad()); })
			]
		];

	TSharedRef<SWidget> Cassette = SNew(SBorder).Padding(0).BorderImage_Lambda([IsSel, BodyOn, BodyOff] { return IsSel() ? BodyOn : BodyOff; })
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(3 * U)[SNew(SBorder).BorderImage(RidgeTop).Padding(0)]]
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(L::PolRib * U)[SNew(SS47Ribs)]]
					// the white label strip, stuck on a little crooked
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6 * U, (6 + (I % 2)) * U, (2 + (I % 3) * 1.5f) * U, (6 + ((I + 1) % 2)) * U)
					[
						SNew(SBorder).Padding(Pad(10, 0, 8, 0))
						.BorderImage_Lambda([this, I, IsSel, Bad, LabelBlank, LabelOn, LabelOff, LabelBad] { return !TapeMeta(I) ? LabelBlank : Bad() ? LabelBad : IsSel() ? LabelOn : LabelOff; })
						[
							SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[Words]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6 * U, 0, 6 * U, 0)[Sticker]
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(L::PolRib * U)[SNew(SS47Ribs)]]
				]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(3 * U)[SNew(SBorder).BorderImage(RidgeBot).Padding(0)]]
			]
			// the thin amber line of the tape that is in the deck
			+ SOverlay::Slot().HAlign(HAlign_Left)
			[
				SNew(SBox).WidthOverride(4 * U)[SNew(SBorder).BorderImage(DeckLine).Padding(0).Visibility_Lambda([IsSel, Vis] { return Vis(IsSel()); })]
			]
			// a chewed tape: its tape spilling out over the label and the spine's edge
			+ SOverlay::Slot()[SNew(SS47Spill).Visibility_Lambda([Bad, Vis] { return Vis(Bad()); })]
		];

	// the row: the cassette, pulled out to the right into the room the row keeps for it (a render transform: the layout and the hit box of
	// the row stay put, so the mouse chooses the same row wherever the tape is), knocked askew when it is chewed, over its soft shadow,
	// which deepens the further it is out and falls on the tape under it (the chosen row is painted last, RaiseTape)
	const float Room = L::PolSlide * U, B = 12.f * U, Ox = 6.f * U, Oy = 10.f * U;
	return SNew(SS47Pick).OnHover(Choose).OnClick([this, Choose] { if (!Ask) { Choose(); Activate(); } })
		.Visibility_Lambda([this, I] { return RackIdx.IsValidIndex(I) ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SBox).HeightOverride(L::PolRowH * U)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SOverlay)
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.RenderTransform_Lambda([this, I, Bad]
					{
						const float X = Slide.IsValidIndex(I) ? Slide[I] : 0.f;
						return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Bad() ? -0.9f : 0.f)), FVector2f(X, 0.f)));
					})
					+ SOverlay::Slot().Padding(FMargin(-B + Ox, -B + Oy, -B - Ox, -B - Oy))
					[
						SNew(SImage).Image(S47Game::Soft(12.f)).Visibility(EVisibility::HitTestInvisible)
						.ColorAndOpacity_Lambda([this, I, Room] { const float F = Slide.IsValidIndex(I) && Room > 0.f ? FMath::Clamp(Slide[I] / Room, 0.f, 1.f) : 0.f; return FSlateColor(FLinearColor(0.f, 0.f, 0.f, 0.85f * F)); })
					]
					+ SOverlay::Slot()[Cassette]
				]
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(Room)]
			]
		];
}

void SS47SaveMenu::RaiseTape()
{
	// the chosen tape's row to the top of the rack's overlay (its slot made again at the same place), so its shadow lies over the tape under it
	if (!bPolish || !RackOv.IsValid()) return;
	const int32 Sel = SelIdx();
	if (!RowW.IsValidIndex(Sel) || !RowW[Sel].IsValid()) return;
	const TSharedRef<SWidget> RowRef = RowW[Sel].ToSharedRef();
	RackOv->RemoveSlot(RowRef);
	RackOv->AddSlot().VAlign(VAlign_Top).Padding(0, Sel * (S47SaveMenuLocal::PolRowH + S47SaveMenuLocal::PolGap) * S47Theme::U, 0, 0)[RowRef];
}

TSharedRef<SWidget> SS47SaveMenu::PolishBody(const TSharedRef<SWidget>& HeadW)
{
	S47_USING_THEME
	using S47SaveMenuLocal::SS47TapeFx;
	using S47SaveMenuLocal::SS47OsdSign;
	namespace L = S47SaveMenuLocal;

	// the rack: the tapes lying in a dark wooden shelf, one fixed row each, the chosen one added last so it is painted over the others
	const int32 Rows = O.Mode == TEXT("load") ? 8 : 3;
	const float Pitch = (L::PolRowH + L::PolGap) * U;
	RackOv = SNew(SOverlay);
	RowW.SetNum(Rows);
	for (int32 I = 0; I < Rows; ++I) RowW[I] = TapeRow(I);
	const int32 Sel = SelIdx();
	for (int32 I = 0; I < Rows; ++I) if (I != Sel) RackOv->AddSlot().VAlign(VAlign_Top).Padding(0, I * Pitch, 0, 0)[RowW[I].ToSharedRef()];
	if (RowW.IsValidIndex(Sel)) RackOv->AddSlot().VAlign(VAlign_Top).Padding(0, Sel * Pitch, 0, 0)[RowW[Sel].ToSharedRef()];
	const FSlateBrush* Shelf = Box(Css(0x3a2a1b), Css(0x5a4330), 2.f, 4.f);
	const FSlateBrush* ShelfBack = Box(Css(0x2b2017));
	TSharedRef<SWidget> Rack = SNew(SBorder).BorderImage(Shelf).Padding(Pad(L::PolFrame, L::PolFrame, L::PolFrame, L::PolFrame - L::PolGap))
		[
			SNew(SBorder).BorderImage(ShelfBack).Padding(0)[RackOv.ToSharedRef()]
		];

	// the CRT (the SARO set's bezel), its picture, the blue VCR screen, the tube's lines and the VCR's green on-screen display
	const FSlateBrush* Bezel = Box(Css(0x17181c), Css(0x3b3d44), 2.f, 16.f);
	const FSlateBrush* Glass = Box(Css(0x020306));
	const FSlateBrush* RecDot = Box(Css(0xe0301f), FLinearColor::Transparent, 0.f, 8.f);
	const FSlateBrush* BlueScreen = Box(Css(0x1d2fb4));
	const FLinearColor OsdG = Css(0x6cff8c), OsdShade = Css(0x02200a, 0.9f);
	const FVector2D Drop(1.6f * U, 1.6f * U);
	auto Vis = [](bool bOn) { return bOn ? EVisibility::HitTestInvisible : EVisibility::Collapsed; };
	auto Playable = [this] { const FS47SaveMeta* M = SelMeta(); return !Saving() && M && !S47SaveMenu::Chewed(*M); };
	auto BadSel = [this] { const FS47SaveMeta* M = SelMeta(); return M && S47SaveMenu::Chewed(*M); };
	auto Green = [OsdG, OsdShade, Drop](const TCHAR* Words, float MockPx)
	{
		return SNew(STextBlock).Text(FText::FromString(Words)).Font(Term(MockPx, 3)).ColorAndOpacity(OsdG).ShadowOffset(Drop).ShadowColorAndOpacity(OsdShade);
	};

	TSharedRef<SWidget> Crt = SNew(SBox).WidthOverride(620 * U).HeightOverride(364 * U)
		[
			SNew(SBorder).BorderImage(Bezel).Padding(Pad(22, 20, 22, 24))
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBorder).BorderImage(Glass).Padding(0)]
				+ SOverlay::Slot().Padding(1)
				[
					SNew(SImage).Image_Lambda([this] { return ThumbBrush; })
					.ColorAndOpacity_Lambda([this, Playable] { const bool bBlue = PlayT >= 0.0 && Playable(); return FSlateColor(FLinearColor(1.f, 1.f, 1.f, !bBlue ? 1.f : FMath::Clamp(float((PlayT - 0.18) / 0.14), 0.f, 1.f))); })
					.Visibility_Lambda([this] { return ThumbBrush ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				]
				+ SOverlay::Slot().Padding(1)
				[
					SNew(SBorder).BorderImage(BlueScreen).Padding(0)
					.BorderBackgroundColor_Lambda([this] { return FSlateColor(FLinearColor(1.f, 1.f, 1.f, PlayT < 0.0 ? 0.f : 1.f - FMath::Clamp(float((PlayT - 0.18) / 0.14), 0.f, 1.f))); })
					.Visibility_Lambda([this, Playable, Vis] { return Vis(PlayT >= 0.0 && Playable()); })
				]
				// the tube: its dark edge, the tracking noise, its own scan lines and hum bar, and a chewed tape's snow
				+ SOverlay::Slot()
				[
					SNew(SS47TapeFx).bPolish(true)
					.Noise_Lambda([this] { return NoiseT >= 0.0 ? float(NoiseT / 0.4) : -1.f; })
					.bChewed_Lambda(BadSel)
				]
				// NO TAPE, BLANK TAPE, NO PICTURE in the OSD's green; TRACKING LOST in white, blinking, over a chewed tape's snow
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Term(44, 4)).Text_Lambda([this] { return ScreenNoteT; }).ShadowOffset(Drop).ShadowColorAndOpacity(OsdShade)
					.ColorAndOpacity_Lambda([BadSel, OsdG]
					{
						if (!BadSel()) return FSlateColor(FLinearColor(OsdG.R, OsdG.G, OsdG.B, 0.85f));
						return FSlateColor(FLinearColor(1.f, 1.f, 1.f, FMath::Frac(FPlatformTime::Seconds() * 1.25) < 0.62 ? 1.f : 0.3f));
					})
					.Visibility_Lambda([this] { return ScreenNoteT.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
				]
				// the OSD: PLAY with its triangle (load), the red dot and REC (save), STOP with its square (nothing to play)
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(18, 12, 0, 0))
				[
					SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SNew(SHorizontalBox).Visibility_Lambda([Playable, Vis] { return Vis(Playable()); })
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Green(TEXT("PLAY"), 40)]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12 * U, 0, 0, 0)[SNew(SS47OsdSign).Color(OsdG).Shade(OsdShade)]
					]
					+ SOverlay::Slot()
					[
						SNew(SHorizontalBox).Visibility_Lambda([this, Vis] { return Vis(Saving()); })
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10 * U, 0)[SNew(SBox).WidthOverride(18 * U).HeightOverride(18 * U)[SNew(SBorder).BorderImage(RecDot).Padding(0)]]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Green(TEXT("REC"), 40)]
					]
					+ SOverlay::Slot()
					[
						SNew(SHorizontalBox).Visibility_Lambda([this, Vis] { const FS47SaveMeta* M = SelMeta(); return Vis(!Saving() && (!M || S47SaveMenu::Chewed(*M))); })
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Green(TEXT("STOP"), 40)]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12 * U, 0, 0, 0)[SNew(SS47OsdSign).bStop(true).Color(OsdG).Shade(OsdShade)]
					]
				]
				// the tape speed, as a VCR shows it
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Pad(0, 14, 20, 0))[Green(TEXT("SP"), 34)]
				// the tape counter
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Pad(0, 0, 20, 10))
				[
					SNew(STextBlock).Text_Lambda([this] { return CounterT; }).Font(Term(40, 3)).ColorAndOpacity(OsdG).ShadowOffset(Drop).ShadowColorAndOpacity(OsdShade)
				]
			]
		];

	// the sleeve under the screen: a notebook page taped into it, the synopsis on it in the notebook's blue pen and hand (a chewed tape's
	// sleeve stamped CHEWED in red)
	const FSlateBrush* SleeveBox = Box(Css(0x1c1915), Css(0x3d352b), 1.f, 3.f);
	const FSlateBrush* PageB = Box(S47Game::Page(), Css(0xbfb497), 1.f, 1.f);
	const FSlateBrush* MarginB = Box(FLinearColor(0.4f, 0.02f, 0.02f, 0.35f));
	const FLinearColor PenBlue = S47Game::InkBlue(), Printed = Css(0x3a3226), Stamped = S47Game::StampRed();
	TSharedRef<SWidget> Sleeve_ = SNew(SBox).WidthOverride(620 * U).HeightOverride(176 * U).Clipping(EWidgetClipping::ClipToBounds)
		[
			SNew(SBorder).BorderImage(SleeveBox).Padding(Pad(8, 8, 8, 8))
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBorder).BorderImage(PageB).Padding(0)]
				+ SOverlay::Slot().HAlign(HAlign_Left).Padding(Pad(40, 0, 0, 0))[SNew(SBox).WidthOverride(FMath::Max(1.f, 1.2f * U))[SNew(SBorder).BorderImage(MarginB).Padding(0)]]
				+ SOverlay::Slot().Padding(Pad(54, 8, 18, 6))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Font(Type(19)).Text_Lambda([this] { return SleeveHeadT; })
						.ColorAndOpacity_Lambda([BadSel, Printed, Stamped] { return FSlateColor(BadSel() ? Stamped : Printed); })
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2 * U, 0, 0)
					[
						SNew(STextBlock).Font(Hand(34)).ColorAndOpacity(PenBlue).AutoWrapText(true).Text_Lambda([this] { return SleeveT; })
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(Pad(0, 0, 28, 0))
				[
					SNew(SBox).Visibility_Lambda([BadSel, Vis] { return Vis(BadSel()); })[S47Game::Stamp(TEXT("CHEWED"), 34.f, -9.f)]
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Pad(0, 0, 46, 0))[S47Game::Tape(70.f, 18.f, 5.f)]
			]
		];

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Top)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12 * U)[HeadW]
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
	bPolish = bVhs && S47SaveMenu::VhsPolish();
	RackOv.Reset(); RowW.Reset();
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

	if (Ask)
	{
		Keys = { { TEXT("LEFT RIGHT"), TEXT("CHOOSE"), nullptr },
			{ TEXT("ENTER / A"), TEXT("OK"), [this] { AnswerAsk(); } },
			{ TEXT("ESC / B"), TEXT("CANCEL"), [this] { Ask.Reset(); Render(); } } };
	}
	TArray<S47Theme::FHint> PadKeys = Keys;
	for (S47Theme::FHint& Hint : PadKeys)
	{
		if (Hint.Keys == TEXT("LEFT RIGHT")) Hint.Keys = TEXT("D-PAD LEFT/RIGHT");
		else if (Hint.Keys == TEXT("UP DOWN")) Hint.Keys = TEXT("D-PAD UP/DOWN");
		else if (Hint.Keys == TEXT("ENTER")) Hint.Keys = TEXT("A");
		else if (Hint.Keys == TEXT("DEL")) Hint.Keys = TEXT("X");
		else if (Hint.Keys == TEXT("TAB")) Hint.Keys = TEXT("Y");
		else if (Hint.Keys == TEXT("ESC")) Hint.Keys = TEXT("B");
	}
	const TSharedRef<SWidget> KeyboardHints = KeyHints(Keys);
	const TSharedRef<SWidget> GamepadHints = KeyHints(PadKeys);
	KeyboardHints->SetVisibility(TAttribute<EVisibility>::CreateLambda([] { return S47Gamepad::UsingGamepad() ? EVisibility::Collapsed : EVisibility::Visible; }));
	GamepadHints->SetVisibility(TAttribute<EVisibility>::CreateLambda([] { return S47Gamepad::UsingGamepad() ? EVisibility::Visible : EVisibility::Collapsed; }));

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
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(Pad(110, 0, 0, 26))[SNew(SOverlay) + SOverlay::Slot()[KeyboardHints] + SOverlay::Slot()[GamepadHints]]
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
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[KeyHints({ { TEXT("\u2190 \u2192 / D-PAD"), TEXT("CHOOSE"), nullptr }, { TEXT("ENTER / A"), TEXT("OK"), [this] { AnswerAsk(); } }, { TEXT("ESC / B"), TEXT("CANCEL"), [this] { Ask.Reset(); Render(); } } }, 20)]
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
		// SAVE-VHS-POLISH-20261123: pulled well out of the rack (56 mockup px, into the room each row keeps for it) instead of 24
		const float SlideTo = (bPolish ? 56.f : 24.f) * S47Theme::U;
		for (int32 I = 0; I < Slide.Num(); ++I) Slide[I] = FMath::FInterpTo(Slide[I], (I == Sel && !Ask.IsSet()) ? SlideTo : 0.f, InDeltaTime, 14.f);
		if (bRaise) { bRaise = false; RaiseTape(); }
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
		bRaise = bPolish; // SAVE-VHS-POLISH-20261123: the chosen tape is painted last, its shadow over its neighbours (next Tick, out of the event)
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
	if (K == EKeys::Tab || K == EKeys::Gamepad_FaceButton_Top) { if (!E.IsRepeat()) ToggleArchive(); return FReply::Handled(); }
	if (bArchive && (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up)) { ArcRow = FMath::Max(0, ArcRow - 1); return FReply::Handled(); }
	if (bArchive && (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down)) { ArcRow = FMath::Clamp(ArcRow + 1, 0, FMath::Max(0, Archive.Num() - 1)); return FReply::Handled(); }
	if (K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left) { Pick(Card - 1, 0); return FReply::Handled(); }
	if (K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right) { Pick(Card + 1, 0); return FReply::Handled(); }
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up) { if (StackNav()) Pick(Card - 1, 0); else Pick(Card, Row - 1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down) { if (StackNav()) Pick(Card + 1, 0); else Pick(Card, Row + 1); return FReply::Handled(); }
	if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) { if (!E.IsRepeat()) Activate(); return FReply::Handled(); }
	if (K == EKeys::Delete || K == EKeys::BackSpace || K == EKeys::Gamepad_FaceButton_Left) { if (!E.IsRepeat()) Erase(); return FReply::Handled(); }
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

	// SAVE-VHS-POLISH-20261123: the polished rack (only with s47.ui.SaveVhs and s47.ui.SaveVhsPolish at their defaults)
	auto Polish = [&](bool bPass, const TCHAR* What) { Lines.Add(FString(bPass ? TEXT("ok   vhs polish: ") : TEXT("FAIL vhs polish: ")) + What); bOk &= bPass; };
	if (!S47SaveMenu::Vhs() || !S47SaveMenu::VhsPolish()) { Lines.Add(TEXT("skip vhs polish: s47.ui.SaveVhs or s47.ui.SaveVhsPolish is 0")); return bOk; }
	{
		FS47SaveMeta A = Save;
		A.Id = TEXT("polish-auto"); A.Kind = TEXT("auto"); A.Slot = 0; A.SavedAt = 3000; A.Chapter = TEXT("FREEFORM / DAY 4"); A.Place = TEXT("SARO Operations office"); A.Clock = TEXT("02:14");
		FS47SaveMeta Ch = Save;
		Ch.Id = TEXT("polish-chewed"); Ch.Slot = 2; Ch.SavedAt = 2000; Ch.bChewed = true;
		FS47SaveMenuOpts P;
		P.Mode = TEXT("load"); P.Metas = { A, Ch }; P.ActiveCase = 1;
		int32 PolLoaded = 0;
		P.OnLoad = [&PolLoaded](const FS47SaveMeta&) { ++PolLoaded; };
		const TSharedRef<SS47SaveMenu> Pm = SNew(SS47SaveMenu).UI(nullptr).Opts(P);
		Polish(Pm->bPolish && Pm->RackOv.IsValid() && Pm->RowW.Num() == 8, TEXT("the load rack is eight fixed rows in one overlay"));
		Polish(Pm->RowLabelT.IsValidIndex(1) && Pm->RowLabelT[0].ToString() == TEXT("NIGHT 4 \u00B7 SARO \u00B7 02:14") && Pm->RowLabelT[1].ToString() == TEXT("CHEWED TAPE"),
			TEXT("the spines read \"NIGHT 4 \u00B7 SARO \u00B7 02:14\" and \"CHEWED TAPE\""));
		Pm->OnKeyDown(G, Key(EKeys::Down));
		Polish(Pm->SelIdx() == 1 && Pm->bRaise, TEXT("Down chooses the chewed tape and asks for its row to be raised"));
		Pm->RaiseTape();
		Polish(Pm->CounterT.ToString() == TEXT("-:--:--"), TEXT("a chewed tape's counter is blank"));
		Pm->OnKeyDown(G, Key(EKeys::Enter));
		Polish(PolLoaded == 0 && Pm->Status.Contains(TEXT("chewed")), TEXT("Enter on a chewed tape plays nothing and says so"));
		Pm->OnKeyDown(G, Key(EKeys::Up));
		Pm->OnKeyDown(G, Key(EKeys::Enter));
		Polish(PolLoaded == 1, TEXT("PLAY on the autosave loads it, once"));
	}
	// the spine's marker hand at 1080p, 1440p and 2160p (Slate's DPI scale 1, 4/3 and 2): the night's labels fit their strip (squeezed to
	// no less than 80 %), a line is at least 40 screen pixels high at 1080p, and it grows with the screen
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer())
	{
		const S47Style::FFixedText Fixed; // the base sizes, not the player's text size
		const TSharedRef<FSlateFontMeasure> Fm = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const FSlateFontInfo Spine = S47SaveMenuLocal::Marker(S47SaveMenu::PolishLabelPx, FLinearColor::Black);
		const TCHAR* Labels[] = { TEXT("NIGHT 4 \u00B7 SARO \u00B7 02:14"), TEXT("NIGHT 2 \u00B7 ALDERETE FARM \u00B7 23:48"), TEXT("NIGHT 3 \u00B7 HIGHWAY SOUTH \u00B7 01:05"), TEXT("CHEWED TAPE") };
		const float Scales[] = { 1.f, 4.f / 3.f, 2.f };
		float Worst = 1.f, Line1080 = 0.f, LastLine = 0.f;
		bool bGrows = true;
		for (const float Sc : Scales)
		{
			float LineH = 0.f;
			for (const TCHAR* Lb : Labels)
			{
				const FVector2D Sz = Fm->Measure(FString(Lb), Spine, Sc);
				Worst = FMath::Min(Worst, float(S47SaveMenu::PolishLabelW * S47Theme::U * Sc / FMath::Max(1.0, Sz.X)));
				LineH = FMath::Max(LineH, float(Sz.Y));
			}
			if (Sc == 1.f) Line1080 = LineH;
			bGrows &= LineH > LastLine;
			LastLine = LineH;
		}
		Polish(Worst >= 0.8f, *FString::Printf(TEXT("the longest spine label fits its strip at 1080p, 1440p and 2160p (squeezed to %.0f %%)"), FMath::Min(1.f, Worst) * 100.f));
		Polish(Line1080 >= 40.f && bGrows, *FString::Printf(TEXT("the spine's hand is %.0f px high at 1080p and %.0f at 2160p"), Line1080, LastLine));
	}
	return bOk;
}
