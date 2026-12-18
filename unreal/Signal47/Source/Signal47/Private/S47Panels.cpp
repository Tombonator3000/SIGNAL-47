// Active panels used in Freeform / Night Shift (retired Story-only chapter panels removed in Fase D4).
#include "S47Panels.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "S47Kit.h"
#include "S47UI.h"
#include "SS47Widgets.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// sizes: the web version's CSS pixels times this, as S47Kit's
	constexpr float PX = 1.25f;
	using FW = TSharedRef<SWidget>;
}

// ---------- wet bench ----------

void S47Panels::WetBench(US47UI* UI, const FString& Frame, int32 Step, const FString& Empty, TFunction<void()> OnAct)
{
	const TArray<TPair<FString, FString>> Steps = {
		{ TEXT("1 / LOAD LIGHT-TIGHT TANK"), TEXT("The exposed film stays protected from room light.") },
		{ TEXT("2 / TRANSFER PRINT TO FIXER"), TEXT("Lift the contact print into the adjacent tray.") },
		{ TEXT("3 / COLLECT STABLE PRINT"), TEXT("The image can now be handled, filed and examined.") },
	};
	static const TCHAR* Labels[4] = { TEXT("LOAD SEALED FILM INTO TANK"), TEXT(""), TEXT("TRANSFER CONTACT PRINT TO FIXER"), TEXT("COLLECT AND EXAMINE PRINT") };
	const int32 Active = Step == 0 ? 0 : Step == 1 ? 0 : Step == 2 ? 1 : 2;
	TWeakObjectPtr<US47UI> U = UI;
	FW Body = SNullWidget::NullWidget;
	// "SARO / PHOTO LAB  |  FILM: id  |  place": the kicker as the section heading, film and place in its note (concept 09)
	TArray<FString> Parts;
	Frame.ParseIntoArray(Parts, TEXT("  |  "), true);
	const FW Heading = Parts.Num() > 1 ? S47Kit::Section(Parts[0], FString::Join(TArray<FString>(Parts.GetData() + 1, Parts.Num() - 1), TEXT("  /  "))) : S47Kit::Sub(Frame);
	if (!Empty.IsEmpty()) Body = S47Kit::Banner(TEXT("SARO / PHOTO LAB"), TEXT("NO FILM TO DEVELOP"), Empty, TEXT("IDLE"));
	else
	{
		Body = S47Kit::Col({
			Heading,
			S47Kit::Steps(Steps, Active),
			Step == 1 ? S47Kit::Text(TEXT("The film is in the tank. Wait for the timer."))
				: S47Kit::Action(Labels[FMath::Clamp(Step, 0, 3)], [U, OnAct] { if (U.IsValid()) U->Close(); if (OnAct) OnAct(); }) }, 0.f);
	}
	if (UI) UI->Open(S47Kit::Shell(UI, TEXT("WET BENCH"), Body));
}

// ---------- speaker portraits ----------

FString S47Panels::PortraitOf(const FString& Who)
{
	// core/portraits.ts: the names the conversations and calls give the speakers (BY_NAME), and the
	// picture by the name the brief gives (assets/art/people/portrait_<id>.jpg; Content/WebData/art)
	static const TMap<FString, FString> BY_NAME = {
		{ TEXT("N. VEGA"), TEXT("nora") }, { TEXT("NORA"), TEXT("nora") }, { TEXT("THE WAITRESS"), TEXT("waitress") }, { TEXT("THE DRIVER"), TEXT("driver") },
		{ TEXT("E. WARD"), TEXT("ward") }, { TEXT("WARD"), TEXT("ward") }, { TEXT("DALE"), TEXT("dale") },
		{ TEXT("THE ATTENDANT"), TEXT("attendant") }, { TEXT("THE DEPUTY"), TEXT("deputy") }, { TEXT("EARL"), TEXT("host") }, { TEXT("THE WOMAN"), TEXT("radio_woman") }, { TEXT("THE SOUVENIR MAN"), TEXT("souvenir_man") },
	};
	const FString* Id = BY_NAME.Find(Who.TrimStartAndEnd().ToUpper());
	return Id ? TEXT("portrait_") + *Id : FString();
}

// ---------- the signal processor on the control room rack ----------

void S47Panels::DecoderScopeBar(int32 I, const FString& Mode, double H, double& OutX, double& OutHh)
{
	static const double Four[4] = { 0, 3, 7, 10 }, Seven[7] = { 12, 10, 7, 5, 3, 2, 0 };
	OutX = 30 + (I < 4 ? I : I + 1.5) * 47;
	OutHh = (I < 4 ? 0.55 : 0.75) * H * (Mode == TEXT("raw") ? 0.8 : 0.5 + 0.05 * (I < 4 ? Four[I] : Seven[I - 4]));
}

// <canvas class="dsp-scope" width="640" height="120">: the eleven pulses of one group cycle, the
// sounding one lit, drawn every frame (requestAnimationFrame) while the panel is open. The canvas is
// stretched to the panel's width at 120 px high (.dsp-scope width 100%, max-height 120px), so it is
// drawn here in its own 640 x 120 and scaled the same way.
class SS47DspScope : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SS47DspScope) {}
		SLATE_ARGUMENT(TFunction<S47Panels::FDecoderView()>, View)
	SLATE_END_ARGS()
	void Construct(const FArguments& A) { View = A._View; White = MakeUnique<FSlateColorBrush>(FLinearColor::White); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(640 * PX, 120 * PX); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
	{
		if (!View) return Layer;
		const S47Panels::FDecoderView V = View();
		const double W = 640, H = 120;
		const float Sx = float(G.GetLocalSize().X / W), Sy = float(G.GetLocalSize().Y / H);
		auto Rect = [&](double X, double Y, double Rw, double Rh, const FLinearColor& C, int32 L)
		{
			FSlateDrawElement::MakeBox(Out, L, G.ToPaintGeometry(FVector2f(float(Rw) * Sx, float(Rh) * Sy), FSlateLayoutTransform(FVector2f(float(X) * Sx, float(Y) * Sy))), White.Get(), ESlateDrawEffect::None, C);
		};
		// (Unreal: the ANSWER row's key lights its bar while nothing plays; the player says -1 otherwise)
		const int32 Cur = V.Current ? V.Current() : -1;
		Rect(0, 0, W, H, S47Kit::Css(0x04110a), Layer);
		for (int32 I = 0; I < 11; ++I)
		{
			double X = 0, Hh = 0;
			S47Panels::DecoderScopeBar(I, V.Mode, H, X, Hh);
			Rect(X, H - 10 - Hh, 30, Hh, I == Cur ? S47Kit::Css(0xb9ffc7) : S47Kit::Css(0x6edc96, 0.35f), Layer + 1);
		}
		// '18px VT323' at (12, 22) on its baseline: the text's top a little under 8
		const FString Line = FString::Printf(TEXT("%s  4 / 7  %s"), V.Mode == TEXT("raw") ? TEXT("RAW") : TEXT("HARM"), V.bPlaying ? TEXT("PLAY") : TEXT("STOP"));
		FSlateDrawElement::MakeText(Out, Layer + 2, G.ToPaintGeometry(FVector2f(600.f * Sx, 24.f * Sy), FSlateLayoutTransform(FVector2f(12.f * Sx, (22.f - 18.f * 0.8f) * Sy))), Line, S47Style::Mono(18.f * Sy), ESlateDrawEffect::None, S47Kit::Css(0x8cffa4, 0.8f));
		return Layer + 3;
	}

private:
	TFunction<S47Panels::FDecoderView()> View;
	TUniquePtr<FSlateBrush> White;
};

S47Panels::FPanelHandle S47Panels::DecoderPanel(US47UI* UI, const FDecoderPanel& O)
{
	const TFunction<FDecoderView()> View = O.View;
	const TFunction<void(const FString&)> OnMode = O.OnMode;
	const TFunction<void(const FString&, double)> OnParam = O.OnParam;
	const TFunction<void(bool)> OnPlay = O.OnPlay;
	auto V = [View] { return View ? View() : FDecoderView(); };
	// sync(): the tape line, which mode is pressed, the knobs' values and the play button follow the view
	// (Slate's attributes read them as the panel draws)
	auto Mode = [OnMode](const FString& M) { return [OnMode, M] { if (OnMode) OnMode(M); }; };
	// (Number(i.value): the range's value on its step, as the input gives it)
	auto Param = [OnParam](const FString& K, double Step) { return [OnParam, K, Step](float X) { if (OnParam) OnParam(K, FMath::RoundToDouble(double(X) / Step) * Step); }; };
	const FW Tape = SNew(STextBlock).Text_Lambda([V] { return FText::FromString(V().Tape); })
		.Font(S47Style::Mono(19.f * PX)).ColorAndOpacity(S47Kit::Css(0xffb052)).AutoWrapText(true).Margin(FMargin(0, 0, 0, 10));
	// .dsp-scope: margin 4px 0 10px, a faint green line round it
	static const FSlateRoundedBoxBrush ScopeLine(FLinearColor::Transparent, 0.f, S47Kit::Css(0x8cffa4, 0.25f), 1.f);
	const FW Scope = SNew(SBox).Padding(FMargin(0, 4 * PX, 0, 10 * PX))
		[
			SNew(SBorder).BorderImage(&ScopeLine).Padding(1.f)
			[
				SNew(SBox).HeightOverride(120 * PX)[SNew(SS47DspScope).View(View)]
			]
		];
	const FW Modes = S47Kit::Row({
		S47Kit::Choice(TEXT("RAW TAPE"), TAttribute<bool>::CreateLambda([V] { return V().Mode == TEXT("raw"); }), Mode(TEXT("raw")), true),
		S47Kit::Choice(TEXT("HARMONIZED"), TAttribute<bool>::CreateLambda([V] { return V().Mode == TEXT("harmonized"); }), Mode(TEXT("harmonized")), true) });
	// .dsp-knobs: three columns, 14 px apart, 10 px above and below
	const FW Knobs = SNew(SBox).Padding(FMargin(0, 10 * PX))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, 7 * PX, 0)
			[
				S47Kit::Knob(TEXT("PITCH"), TAttribute<FString>::CreateLambda([V] { const double P = V().Pitch; return FString::Printf(TEXT("%s%s st"), P > 0 ? TEXT("+") : TEXT(""), *FString::SanitizeFloat(P, 0)); }),
					-12.f, 12.f, 1.f, TAttribute<float>::CreateLambda([V] { return float(V().Pitch); }), Param(TEXT("pitch"), 1))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(7 * PX, 0)
			[
				S47Kit::Knob(TEXT("TIME"), TAttribute<FString>::CreateLambda([V] { return FString::Printf(TEXT("x%.1f"), V().Stretch); }),
					1.f, 6.f, 0.5f, TAttribute<float>::CreateLambda([V] { return float(V().Stretch); }), Param(TEXT("stretch"), 0.5))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(7 * PX, 0, 0, 0)
			[
				S47Kit::Knob(TEXT("SPACE"), TAttribute<FString>::CreateLambda([V] { return FString::Printf(TEXT("%d%%"), int32(FMath::FloorToDouble(V().Space * 100 + 0.5))); }),
					0.f, 1.f, 0.05f, TAttribute<float>::CreateLambda([V] { return float(V().Space); }), Param(TEXT("space"), 0.05))
			]
		];
	const FW PlayRow = S47Kit::Row({ S47Kit::ButtonLive(TAttribute<FString>::CreateLambda([V] { return V().bPlaying ? FString(TEXT("STOP")) : FString(TEXT("PLAY TAPE")); }),
		[V, OnPlay] { if (OnPlay) OnPlay(!V().bPlaying); }, true) });
	// (Unreal only, on Tom's request: the ANSWER row, S47DecoderDesk.h) seven keys, the seven of the group
	// as the harmonized playback sounds them, 1 the first and highest; the last seven pressed beside them
	const TFunction<void(int32)> OnKey = O.OnKey;
	TArray<FW> Keys;
	Keys.Add(SNew(SBox).VAlign(VAlign_Center).Padding(FMargin(0, 0, 6 * PX, 0))
		[SNew(STextBlock).Text(FText::FromString(TEXT("ANSWER"))).Font(S47Style::Mono(19.f * PX)).ColorAndOpacity(S47Kit::Css(0xffb052))]);
	for (int32 K = 1; K <= 7; ++K)
		Keys.Add(S47Kit::Button(FString::FromInt(K), [OnKey, K] { if (OnKey) OnKey(K); }, false, TAttribute<bool>::CreateLambda([V] { return !V().bAnswering; })));
	Keys.Add(SNew(SBox).VAlign(VAlign_Center).Padding(FMargin(8 * PX, 0, 0, 0))
		[
			SNew(STextBlock).Text_Lambda([V]
			{
				const FDecoderView Vw = V();
				if (Vw.bAnswering) return FText::FromString(TEXT("- - -  ANSWERING  - - -"));
				FString S;
				for (int32 I = 0; I < 7; ++I) S += (I ? TEXT(" ") : TEXT("")) + (Vw.Keys.IsValidIndex(I) ? FString::FromInt(Vw.Keys[I]) : FString(TEXT("-")));
				return FText::FromString(S);
			}).Font(S47Style::Mono(19.f * PX)).ColorAndOpacity(S47Kit::Css(0x8cffa4))
		]);
	// (Unreal only) once his page has been read, a faint header over the keys: what the page and the
	// keys have to do with each other, not the order itself
	const FW Answer = S47Kit::Col({
		SNew(SBox).Padding(FMargin(2 * PX, 6 * PX, 0, 0)).Visibility_Lambda([V] { return V().bPageRead ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("the order it sang back"))).Font(S47Style::Mono(16.f * PX)).ColorAndOpacity(S47Kit::Css(0xffb052, 0.42f))
		],
		S47Kit::Row(Keys) }, 2.f * PX);
	const FW Body = S47Kit::Col({
		Tape,
		Scope,
		Modes,
		Knobs,
		PlayRow,
		Answer,
		// (Unreal: the processor is the bought unit on the console desk, not the rack, when the export has it)
		S47Kit::Small(FString::Printf(TEXT("The deck keeps what the receiver locked on. Slowed down and harmonized, the pulses stop sounding like a machine. The processor keeps playing from the %s while you walk around."), O.bOnDesk ? TEXT("desk") : TEXT("rack"))),
		// (Unreal only) a nudge toward T. Vega's page while it is still under the spare reel
		SNew(SBox).Visibility_Lambda([V] { return V().bPageThere ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			S47Kit::Small(TEXT("Someone keeps leaving papers under the spare reel."))
		] }, 0.f);
	if (UI) UI->Open(S47Kit::Shell(UI, TEXT("SIGNAL PROCESSOR / DSP-4"), Body), O.OnClose);
	// { el, refresh: sync }: the attributes follow the view by themselves
	return { [] {} };
}
