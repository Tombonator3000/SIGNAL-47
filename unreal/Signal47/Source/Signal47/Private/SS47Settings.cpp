#include "SS47Settings.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "S47Keys.h"
#include "S47Gamepad.h"
#include "S47HudGauges.h"
#include "S47AimDot.h"
#include "S47Picture.h"
#include "S47Pointer.h"
#include "S47Theme.h"
#include "S47VramGuard.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Settings, Log, All);

namespace S47SettingsLocal
{
	const TCHAR* TabNames[] = { TEXT("GAME"), TEXT("PICTURE"), TEXT("SOUND"), TEXT("VOICES"), TEXT("CONTROLS"), TEXT("ACCESSIBILITY"), TEXT("GRAPHICS") };
	const float FrameRates[] = { 30.f, 60.f, 90.f, 120.f, 144.f, 0.f };
	const TCHAR* ModeNames[] = { TEXT("FULLSCREEN"), TEXT("BORDERLESS"), TEXT("WINDOWED") };

	FString Percent(float V) { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt32(V * 100.f)); }
	float Snap(float V, float Min, float Max, float Step) { return FMath::Clamp(Min + FMath::RoundToFloat((V - Min) / Step) * Step, Min, Max); }
}

const TArray<FString>& SS47Settings::TabIds()
{
	static const TArray<FString> Ids = { TEXT("game"), TEXT("picture"), TEXT("sound"), TEXT("voices"), TEXT("controls"), TEXT("accessibility"), TEXT("graphics") };
	return Ids;
}

int32 SS47Settings::TabIndex(const FString& Id) { return TabIds().IndexOfByKey(Id.ToLower()); }
FString SS47Settings::ActiveTabId() const { return TabIds().IsValidIndex(Tab) ? TabIds()[Tab] : FString(); }
FString SS47Settings::SelectedRowLabel() const { const FRow* R = Current(); return R ? R->Label : FString(); }

void SS47Settings::Construct(const FArguments& InArgs)
{
	S47_USING_THEME
	O = InArgs._Opts.IsValid() ? InArgs._Opts : MakeShared<FS47PauseOpts>();
	OnBack = InArgs._OnBack;
	bLarge = O->bLargeText;
	bInv = O->bInvertY;
	ReadDisplay();

	TArray<FString> Names;
	for (const TCHAR* N : S47SettingsLocal::TabNames) Names.Add(N);
	FSlateFontInfo H2 = Heading(54, 2);

	ChildSlot
	[
		SNew(SOverlay)
		// .bg { filter: blur(6px) brightness(.45) } and .tint rgba(4,6,11,.62): what is left of the picture is .17 of it
		+ SOverlay::Slot()[Backdrop(6.f, Css(0x04060b, 0.83f), false)]
		+ SOverlay::Slot().Padding(Pad(90, 64, 90, 84))
		[
			Frame(
				SNew(SOverlay)
				// .head: SETTINGS and the terminal's id
				+ SOverlay::Slot().VAlign(VAlign_Top).Padding(Pad(48, 30, 48, 0))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[SNew(STextBlock).Text(FText::FromString(TEXT("SETTINGS"))).Font(H2).ColorAndOpacity(Head())]
					+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SSpacer)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 0, 13 * U)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("SARO OPS // TERMINAL 3 // SETUP"))).Font(Term(22, 2)).ColorAndOpacity(Sage())
					]
				]
				// .tabs
				+ SOverlay::Slot().VAlign(VAlign_Top).Padding(Pad(48, 118, 48, 0))
				[
					Tabs(Names, TAttribute<int32>::CreateLambda([this] { return Tab; }), [this](int32 T) { if (Listening.IsNone() && ConfirmLeft < 0) SetTab(T); })
				]
				// .rows and .side
				+ SOverlay::Slot().Padding(Pad(48, 186, 48, 108))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(840.f)
					[
						SNew(SBox).MaxDesiredWidth(840 * U)
						[
							SAssignNew(Scroll, SScrollBox).ScrollBarStyle(S47Theme::ScrollStyle()).ScrollBarThickness(FVector2D(3 * U, 3 * U)).ScrollBarPadding(FMargin(0))
							+ SScrollBox::Slot()[SAssignNew(RowBox, SVerticalBox)]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SSpacer).Size(FVector2D(14 * U, 1))]
					+ SHorizontalBox::Slot().FillWidth(470.f)[SNew(SBox).MaxDesiredWidth(470 * U)[Side()]]
				]
				// .foot: the keys, APPLY and REVERT
				+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(Pad(48, 0, 48, 22))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Hints()]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).Visibility_Lambda([this] { return HasButtons() ? EVisibility::Visible : EVisibility::Hidden; })
						[
							Button(TEXT("APPLY DISPLAY"), true, [this] { Apply(); }, TAttribute<bool>::CreateLambda([this] { return !(Shown == Applied); }),
								TAttribute<bool>::CreateLambda([this] { return OnButtons() && BtnSel == 0; }))
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12 * U, 0, 0, 0)
					[
						SNew(SBox).Visibility_Lambda([this] { return HasButtons() ? EVisibility::Visible : EVisibility::Hidden; })
						[
							Button(TEXT("REVERT"), false, [this] { Revert(); }, TAttribute<bool>::CreateLambda([this] { return !(Shown == Applied); }),
								TAttribute<bool>::CreateLambda([this] { return OnButtons() && BtnSel == 1; }))
						]
					]
				])
		]
		+ SOverlay::Slot()[Scanlines()]
		// keep the new display, or it goes back by itself
		+ SOverlay::Slot()[SNew(SBorder).BorderImage(Box(Night(0.8f))).Padding(0).Visibility_Lambda([this] { return ConfirmLeft >= 0.f ? EVisibility::Visible : EVisibility::Collapsed; })]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).Visibility_Lambda([this] { return ConfirmLeft >= 0.f ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				Frame(
					SNew(SBox).Padding(Pad(36, 28, 36, 26)).WidthOverride(560 * U)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("DISPLAY"))).Font(Term(22, 2)).ColorAndOpacity(Sage())]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 8 * U, 0, 10 * U)[SNew(STextBlock).Text(FText::FromString(TEXT("Keep this display?"))).Font(Heading(32, 1)).ColorAndOpacity(Head())]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(Type(17)).ColorAndOpacity(Body()).AutoWrapText(true).LineHeightPercentage(1.3f)
							.Text_Lambda([this] { return FText::FromString(FString::Printf(TEXT("It goes back to the one before in %d seconds."), FMath::CeilToInt32(FMath::Max(0.f, ConfirmLeft)))); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 22 * U, 0, 0)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("KEEP"), true, [this] { Keep(); }, true, true)]
							+ SHorizontalBox::Slot().AutoWidth().Padding(12 * U, 0, 0, 0)[Button(TEXT("GO BACK"), false, [this] { Revert(); })]
							+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SSpacer)]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Font(Term(20)).ColorAndOpacity(Mute()).Text_Lambda([] { return FText::FromString(S47Gamepad::UsingGamepad() ? TEXT("A keep   B go back") : TEXT("ENTER keep   ESC go back")); })]
						]
					])
			]
		]
	];
	const int32 T = TabIndex(InArgs._Tab);
	SetTab(T < 0 ? 0 : T);
}

// ---------- the rows of each tab ----------

void SS47Settings::BuildRows()
{
	S47_USING_THEME
	Rows.Reset();
	FS47PauseOpts* P = O.Get();
	auto Push = [this](FRow R) -> FRow& { return Rows.Add_GetRef(MoveTemp(R)); };
	auto AddSep = [&](const FString& Label = FString()) { FRow R; R.Kind = FRow::EKind::Sep; R.Label = Label; Push(MoveTemp(R)); };
	auto Says = [](const FString& S) { return [S] { return S; }; };
	// Fixed controller bindings are reference rows, never keyboard rebinding targets.
	auto AddPad = [&](const FString& Label, const FString& Buttons, const FString& Help)
	{
		FRow R; R.Kind = FRow::EKind::Info; R.Label = Label;
		R.Value = Says(Buttons); R.Title = Says(TEXT("Controller: ") + Label);
		R.Text = Says(Help + TEXT("\n\nThe controller layout is fixed. Keyboard and mouse bindings are listed below."));
		Push(MoveTemp(R));
	};
	// an ON / OFF setting
	auto AddToggle = [&](const FString& Label, bool FS47PauseOpts::*Field, TFunction<void(bool)> FS47PauseOpts::*Fn, bool bDefault, const FString& Help)
	{
		FRow R; R.Kind = FRow::EKind::Toggle; R.Label = Label;
		auto Set = [P, Field, Fn](bool V) { if (P->*Field == V) return; P->*Field = V; if (P->*Fn) (P->*Fn)(V); };
		R.On = [P, Field] { return P->*Field; };
		R.Activate = [P, Field, Set] { Set(!(P->*Field)); };
		R.Step = [Set](int32 Dir) { Set(Dir < 0); };
		R.Default = [Set, bDefault] { Set(bDefault); };
		R.Title = Says(Label); R.Text = Says(Help);
		Push(MoveTemp(R));
	};
	// a level on the 20 segments
	auto AddSlider = [&](const FString& Label, float FS47PauseOpts::*Field, TFunction<void(float)> FS47PauseOpts::*Fn, float Min, float Max, float Step, float Def,
		TFunction<FString(float)> Fmt, const FString& Help)
	{
		FRow R; R.Kind = FRow::EKind::Slider; R.Label = Label;
		auto Set = [P, Field, Fn, Min, Max, Step](float V) { V = S47SettingsLocal::Snap(V, Min, Max, Step); if (FMath::IsNearlyEqual(P->*Field, V)) return; P->*Field = V; if (P->*Fn) (P->*Fn)(V); };
		R.Frac = [P, Field, Min, Max] { return (P->*Field - Min) / (Max - Min); };
		R.SetFrac = [Set, Min, Max](float F) { Set(Min + F * (Max - Min)); };
		R.Value = [P, Field, Fmt] { return Fmt(P->*Field); };
		R.Step = [P, Field, Set, Step](int32 Dir) { Set(P->*Field + Dir * Step); };
		R.Default = [Set, Def] { Set(Def); };
		R.Title = Says(Label); R.Text = Says(Help);
		Push(MoveTemp(R));
	};
	// a choice among a few (◀ VALUE ▶)
	auto AddChoice = [&](const FString& Label, TArray<FString> Names, TFunction<int32()> Get, TFunction<void(int32)> Set, int32 Def, TFunction<FString()> Title, TFunction<FString()> Help)
	{
		FRow R; R.Kind = FRow::EKind::Choice; R.Label = Label;
		const int32 N = Names.Num();
		R.Value = [Names, Get] { const int32 I = Get(); return Names.IsValidIndex(I) ? Names[I] : FString(); };
		R.Step = [Get, Set, N](int32 Dir) { Set((Get() + Dir + N) % N); };
		R.Activate = [Get, Set, N] { Set((Get() + 1) % N); };
		R.Default = [Set, Def] { Set(Def); };
		R.Title = Title; R.Text = Help;
		Push(MoveTemp(R));
	};

	switch (Tab)
	{
	case 0: // GAME
	{
		if (P->OnAbduct)
		{
			AddToggle(TEXT("Missing time"), &FS47PauseOpts::bAbduct, &FS47PauseOpts::OnAbduct, true,
				TEXT("Out in the dark at night, now and then, time goes missing: a light, a few single frames, and you come to somewhere else with the minutes gone. Off: the night keeps all of its time."));
		}
		AddChoice(TEXT("Still shots at the end"), { TEXT("MOVING"), TEXT("STILL SHOTS") }, [P] { return P->bStillShots ? 1 : 0; },
			[P](int32 I) { const bool V = I == 1; if (P->bStillShots == V) return; P->bStillShots = V; if (P->OnStillShots) P->OnStillShots(V); }, 0,
			[P] { return FString(P->bStillShots ? TEXT("Still shots") : TEXT("Moving camera")); },
			Says(TEXT("The camera in the last minutes of the night: it moves as the scene does, or it holds still shots one after another, for anyone the movement makes unwell. It also stops film flicker, frame weave and moving tape disturbances.")));
		// UI-20261112 (Tom): the place's name typed out bottom left on arriving (S47LocationCards)
		AddToggle(TEXT("Location cards"), &FS47PauseOpts::bLocationCards, &FS47PauseOpts::OnLocationCards, true,
			TEXT("On arriving somewhere, the name of the place, the town and the time are typed out in the lower left corner for a few seconds, with a quiet teleprinter tick. Once a day for each place. Off: no cards and no ticking."));
		break;
	}
	case 1: // PICTURE
	{
		auto Display = [&](FRow& R) { R.bDisplay = true; };
		AddChoice(TEXT("Display mode"), { S47SettingsLocal::ModeNames[0], S47SettingsLocal::ModeNames[1], S47SettingsLocal::ModeNames[2] }, [this] { return Shown.Mode; },
			[this](int32 I)
			{
				Shown.Mode = I;
				// borderless covers the screen at its own size (FULLSCREEN-MOUSE-20261123: on Linux so does FULLSCREEN, S47Pointer.h)
				if (S47Pointer::ModeFor(I) == EWindowMode::WindowedFullscreen) if (UGameUserSettings* GS = GEngine ? GEngine->GetGameUserSettings() : nullptr) Shown.Res = GS->GetDesktopResolution();
			}, 0,
			Says(TEXT("Display mode")), Says(S47Pointer::ModeFor(0) == EWindowMode::WindowedFullscreen
				? TEXT("Fullscreen covers the whole screen. On Linux it is a borderless window as large as the screen, the same as Borderless, so the mouse keeps working. Windowed is a window you can move. Choose, then APPLY.")
				: TEXT("Fullscreen has the screen to itself. Borderless is a window as large as the screen, quick to leave. Windowed is a window you can move. Choose, then APPLY.")));
		Display(Rows.Last());
		{
			TArray<FString> Names;
			for (const FIntPoint& R : Resolutions) Names.Add(FString::Printf(TEXT("%d × %d"), R.X, R.Y));
			AddChoice(TEXT("Resolution"), Names, [this] { return FMath::Max(0, Resolutions.IndexOfByKey(Shown.Res)); },
				[this](int32 I) { if (Resolutions.IsValidIndex(I)) Shown.Res = Resolutions[I]; }, FMath::Max(0, Resolutions.Num() - 1),
				Says(TEXT("Resolution")), Says(S47Pointer::ModeFor(0) == EWindowMode::WindowedFullscreen
					? TEXT("The picture's size in pixels, from the sizes this screen offers. Fullscreen and Borderless always take the screen's own. Choose, then APPLY.")
					: TEXT("The picture's size in pixels, from the sizes this screen offers. Borderless always takes the screen's own. Choose, then APPLY.")));
			Rows.Last().Usable = [this] { return S47Pointer::ModeFor(Shown.Mode) != EWindowMode::WindowedFullscreen; };
			Display(Rows.Last());
		}
		AddChoice(TEXT("Frame limit"), { TEXT("30 FPS"), TEXT("60 FPS"), TEXT("90 FPS"), TEXT("120 FPS"), TEXT("144 FPS"), TEXT("UNLIMITED") },
			[this]
			{
				int32 Best = 5;
				for (int32 i = 0; i < 6; ++i) if (FMath::IsNearlyEqual(S47SettingsLocal::FrameRates[i], Shown.Fps, 0.5f)) Best = i;
				return Best;
			},
			[this](int32 I) { Shown.Fps = S47SettingsLocal::FrameRates[I]; }, 5,
			Says(TEXT("Frame limit")), Says(TEXT("The most pictures a second the game will draw. A limit keeps a laptop cooler and quieter. Choose, then APPLY.")));
		Display(Rows.Last());
		{
			FRow R; R.Kind = FRow::EKind::Toggle; R.Label = TEXT("V-sync");
			R.On = [this] { return Shown.bVSync; };
			R.Activate = [this] { Shown.bVSync = !Shown.bVSync; };
			R.Step = [this](int32 Dir) { Shown.bVSync = Dir < 0; };
			R.Default = [this] { Shown.bVSync = false; };
			R.Title = Says(TEXT("V-sync")); R.Text = Says(TEXT("Each picture waits for the screen, so none is torn across the middle. It can add a little delay to the mouse. Choose, then APPLY."));
			R.bDisplay = true;
			Push(MoveTemp(R));
		}
		AddSep();
		{
			FRow R; R.Kind = FRow::EKind::Action; R.Label = TEXT("Graphics and performance");
			R.Activate = [this] { SetTab(TabIndex(TEXT("graphics"))); };
			R.Title = Says(TEXT("Graphics and performance"));
			R.Text = Says(TEXT("Open Graphics for presets, render scale, lighting, shadows and scene detail. Graphics changes apply immediately and are saved automatically. Display mode and screen resolution use APPLY here."));
			Push(MoveTemp(R));
		}
		AddChoice(TEXT("Picture"), S47Picture::Labels(), [P] { return S47Picture::Ids().IndexOfByKey(S47Picture::Normalize(P->Picture)); },
			[P](int32 I)
			{
				if (!S47Picture::Ids().IsValidIndex(I)) return;
				const FString V = S47Picture::Ids()[I];
				if (P->Picture == V) return;
				P->Picture = V;
				if (P->OnPicture) P->OnPicture(V);
			}, 0,
			[P] { return S47Picture::Label(P->Picture); },
			[P] { return S47Picture::Description(P->Picture); });
		AddSlider(TEXT("Picture strength"), &FS47PauseOpts::PictureStrength, &FS47PauseOpts::OnPictureStrength, 0.f, 1.f, 0.05f, 1.f, [](float V) { return S47SettingsLocal::Percent(V); },
			TEXT("How much of the selected film or tape look is blended into the picture. 100% is the full look; 0% gives the base picture and keeps your look selected. Clean stays unchanged."));
		AddSlider(TEXT("Brightness"), &FS47PauseOpts::Brightness, &FS47PauseOpts::OnBrightness, 0.f, 1.f, 0.05f, 0.5f, [](float V) { return S47SettingsLocal::Percent(V); },
			TEXT("How bright the night is, before the picture's curve. At 50% it is as it was made; raise it if the dark hides too much on your screen, but the night should stay dark."));
		AddSlider(TEXT("Field of view"), &FS47PauseOpts::Fov, &FS47PauseOpts::OnFov, 60.f, 90.f, 1.f, 70.f, [](float V) { return FString::Printf(TEXT("%d°"), FMath::RoundToInt32(V)); },
			TEXT("How wide you see, in degrees across the height of the picture. 70 is the game's own."));
		// HUD-D-20261109: the HUD's colours (the clock, the battery, the radio line), at once and kept with the rest
		if (P->OnHudColor)
		{
			TArray<FString> Names;
			for (int32 I = 0; I < S47HudGauges::HudColors; ++I) Names.Add(FString(S47HudGauges::Palette(S47HudGauges::EHudColor(I)).Label).ToUpper());
			AddChoice(TEXT("HUD color"), Names, [P] { return int32(S47HudGauges::HudColorFrom(P->HudColor)); },
				[P](int32 I)
				{
					const FString Id = S47HudGauges::HudColorId(S47HudGauges::EHudColor(FMath::Clamp(I, 0, S47HudGauges::HudColors - 1)));
					if (P->HudColor == Id) return;
					P->HudColor = Id;
					P->OnHudColor(Id);
				}, 0,
				[P] { return FString(S47HudGauges::Palette(S47HudGauges::HudColorFrom(P->HudColor)).Label); },
				[P] { return FString(S47HudGauges::Palette(S47HudGauges::HudColorFrom(P->HudColor)).Help) + TEXT("\n\nThe clock, the flashlight's battery and the radio line. Captions and papers keep their own colours."); });
		}
		// UI-TV-20261115 (game-ui-ux): a TV that crops the picture's edges; the HUD's words move in by this share of the screen
		if (P->OnScreenEdge)
			AddChoice(TEXT("Screen edge"), { TEXT("0 %"), TEXT("1 %"), TEXT("2 %"), TEXT("3 %"), TEXT("4 %"), TEXT("5 %") },
				[P] { return FMath::Clamp(FMath::RoundToInt32(P->ScreenEdge * 100.f), 0, 5); },
				[P](int32 I) { const float V = FMath::Clamp(I, 0, 5) / 100.f; if (FMath::IsNearlyEqual(P->ScreenEdge, V)) return; P->ScreenEdge = V; P->OnScreenEdge(V); }, 0,
				[] { return FString(TEXT("Screen edge")); },
				Says(TEXT("Moves the clock, the task card, the prompts, the captions and the gauges in from the edges of the screen. On a computer screen leave it at 0 %. On a TV that cuts off the edges of the picture, try 3 to 5 %.")));
		// AIM-DOT-20261124: the aim point at the middle of the screen (s47.hud.AimDot; S47AimDot.h), kept in GameUserSettings.ini
		AddChoice(TEXT("Aim point"), { TEXT("ON"), TEXT("OFF") }, [] { return S47AimDot::Mode() > 0 ? 0 : 1; },
			[](int32 I) { const bool bOn = I == 0; if ((S47AimDot::Mode() > 0) == bOn) return; S47AimDot::SetOn(bOn); }, 0,
			Says(TEXT("Aim point")),
			Says(TEXT("A small dot in the middle of the screen, where you look and where Use and a click land. It opens to a ring on something you can use, on foot and in the truck. Off: the plain ring as before, and none in the truck.")));
		break;
	}
	case 2: // SOUND
		AddSlider(TEXT("Volume"), &FS47PauseOpts::Volume, &FS47PauseOpts::OnVolume, 0.f, 1.f, 0.05f, 0.8f, [](float V) { return S47SettingsLocal::Percent(V); },
			TEXT("Everything you hear. Headphones help: the night has a lot in it that is quiet and far away."));
		// MUSIC-20261113: the piece heard now, in the slider's own help (nothing on screen in play), so Tom can name the one he hears
		AddSlider(TEXT("Music"), &FS47PauseOpts::Music, &FS47PauseOpts::OnMusic, 0.f, 1.f, 0.05f, 0.7f, [](float V) { return S47SettingsLocal::Percent(V); },
			FString(TEXT("The music on the title and the score under the night.")) + (P->NowPlaying.IsEmpty() ? FString() : TEXT("\n\nNow playing: ") + P->NowPlaying));
		AddSlider(TEXT("Radio"), &FS47PauseOpts::Radio, &FS47PauseOpts::OnRadio, 0.f, 1.f, 0.05f, 1.f, [](float V) { return S47SettingsLocal::Percent(V); },
			TEXT("The radios: Night Line on AM 1420, the truck's radio, the diner's set."));
		// SIDEBAND-20261113: how much the score itself changes with the night, and the one hit at a sight
		{
			static const TCHAR* const Reacts[3] = { TEXT("on"), TEXT("soft"), TEXT("off") };
			static const TCHAR* const Sting[3] = { TEXT("full"), TEXT("soft"), TEXT("off") };
			const auto IndexOf = [](const TCHAR* const* Ids, const FString& V) { for (int32 I = 0; I < 3; ++I) if (V == Ids[I]) return I; return 0; };
			AddChoice(TEXT("Music reacts"), { TEXT("ON"), TEXT("SOFT"), TEXT("OFF") }, [P, IndexOf] { return IndexOf(Reacts, P->MusicReacts); },
				[P](int32 I) { const FString V = Reacts[FMath::Clamp(I, 0, 2)]; if (P->MusicReacts == V) return; P->MusicReacts = V; if (P->OnMusicReacts) P->OnMusicReacts(V); }, 0,
				Says(TEXT("Music reacts")),
				Says(TEXT("How much the score changes with the night: worn when it is late and you are tired, breaking up when something is close, wide on open land, far off afterwards. Soft: less of each. Off: the score plays as it was recorded. Voices, the walkie, the phone, the receiver and the radios are never changed by it.")));
			AddChoice(TEXT("Stingers"), { TEXT("FULL"), TEXT("SOFT"), TEXT("OFF") }, [P, IndexOf] { return IndexOf(Sting, P->Stingers); },
				[P](int32 I) { const FString V = Sting[FMath::Clamp(I, 0, 2)]; if (P->Stingers == V) return; P->Stingers = V; if (P->OnStingers) P->OnStingers(V); }, 0,
				Says(TEXT("Stingers")),
				Says(TEXT("At most one short musical hit when something is seen, and not every time. Soft: quieter, with a slow start. Off: none; the music still drops away and comes back, and nothing you need to know is told by that sound alone.")));
		}
		break;
	case 3: // VOICES (UI.pause's notes)
		AddToggle(TEXT("Character voices"), &FS47PauseOpts::bCharacters, &FS47PauseOpts::OnCharacters, true,
			TEXT("Recorded voices for Dale on the walkie and the phone, and for the people who have one. Off: every line is text."));
		// (VOICE-CLONES-20261122, Tom 22 November: no "The Night Narrator" toggle; the Serling narrator, a clone, is gone, and the
		// attendant and the deputy, whose voices were clones too, are text)
		// (KINSKI-READ-OUT, Tom 9 November 2026: no "Dale's voice (read-aloud)" toggle; papers are text only)
		AddToggle(TEXT("Earl, 1420 AM (radio host)"), &FS47PauseOpts::bArtBell, &FS47PauseOpts::OnArtBell, true,
			TEXT("Earl's voice on Night Line, AM 1420, and when you speak with him in Caliche."));
		AddToggle(TEXT("Radio callers & bulletin"), &FS47PauseOpts::bRadioCast, &FS47PauseOpts::OnRadioCast, true,
			TEXT("Synthetic callers and the 1947 news bulletin on AM 1420."));
		break;
	case 4: // CONTROLS
	{
		AddSep(TEXT("XBOX CONTROLLER"));
		AddSlider(TEXT("Controller look speed"), &FS47PauseOpts::PadLookSpeed, &FS47PauseOpts::OnPadLookSpeed, 0.3f, 2.5f, 0.05f, 1.f,
			[](float V) { return FString::Printf(TEXT("%.2f"), V); },
			TEXT("How quickly the right stick turns the view, on foot and in the truck. 1.00 is the game's own. Mouse sensitivity is separate."));
		AddToggle(TEXT("Controller invert Y"), &FS47PauseOpts::bPadInvertY, &FS47PauseOpts::OnPadInvertY, false,
			TEXT("Push the right stick up to look down. This changes the controller only; mouse inversion is separate."));
		AddPad(TEXT("Walk"), TEXT("LS"), TEXT("Move the left stick to walk. Push partway for a slower pace."));
		AddPad(TEXT("Look"), TEXT("RS"), TEXT("Move the right stick to look around."));
		AddPad(TEXT("Run"), TEXT("L3"), TEXT("Press the left stick while moving to run."));
		AddPad(TEXT("Use / talk"), TEXT("A"), TEXT("Use what you are looking at, talk, or choose the main offered action."));
		AddPad(TEXT("Second choice / takeaway"), TEXT("B"), TEXT("On foot, manage takeaway: set down, stow, take out or discard. Otherwise choose the secondary offered action. In menus, B goes back or closes the screen."));
		AddPad(TEXT("Raise / lower camera"), TEXT("X"), TEXT("Raise the field camera, or put it away."));
		AddPad(TEXT("Jump"), TEXT("Y"), TEXT("Jump while on foot."));
		AddPad(TEXT("Look closer / zoom"), TEXT("LT"), TEXT("Hold the left trigger for a closer look or camera zoom while on foot."));
		AddPad(TEXT("Camera shutter"), TEXT("RT"), TEXT("Use the right trigger to take a photograph while the camera is raised."));
		AddPad(TEXT("Flashlight"), TEXT("D-PAD UP"), TEXT("Switch the flashlight on or off."));
		AddPad(TEXT("Radio"), TEXT("D-PAD DOWN"), TEXT("Change the radio station, including in the truck."));
		AddPad(TEXT("Map"), TEXT("D-PAD LEFT"), TEXT("Open the notebook's map."));
		AddPad(TEXT("Describe"), TEXT("D-PAD RIGHT"), TEXT("Repeat the description of what you are looking at when spoken descriptions are enabled."));
		// PADALL-20261201 (s47.input.PadAll): LB held is the kit layer, so the notebook opens when LB is let go
		if (S47Gamepad::PadAll())
		{
			AddPad(TEXT("Notebook"), TEXT("LB / VIEW"), TEXT("Open or close the notebook. View opens it at once; LB opens it when you let go, as LB held is the kit. View is the small two-squares button."));
			AddPad(TEXT("Kit (LB held)"), TEXT("LB + A/B/X/Y"), TEXT("Hold LB: A starts or stops the field recorder, B takes a sample, X throws (hold) or sets down, Y turns the walkie channel, D-pad Up the Geiger counter, D-pad Down talks on the walkie (in the truck too)."));
		}
		else AddPad(TEXT("Notebook"), TEXT("LB / VIEW"), TEXT("Open or close the notebook. View is the small two-squares button."));
		AddPad(TEXT("Case board"), TEXT("RB"), TEXT("Open the case board."));
		AddPad(TEXT("Pause"), TEXT("MENU"), TEXT("Pause or resume the night. Menu is the small button with three horizontal lines."));
		AddPad(TEXT("Menus and panels"), TEXT("D-PAD / A / B"), TEXT("D-pad or left stick selects; A confirms; B goes back. LB and RB turn tabs. On complex panels, move the right stick for a pointer and use A to click or hold A to drag. D-pad or left stick returns to selection navigation."));
		AddPad(TEXT("Drive the truck"), TEXT("LS / RT / LT"), TEXT("Left stick steers; right trigger is the throttle; left trigger brakes or reverses. Right stick looks around. A uses the key or exits when offered; B chooses the secondary action. D-pad Down changes the radio. The triggers control driving rather than the field camera while in the truck."));
		AddSep(TEXT("KEYBOARD AND MOUSE"));
		AddSlider(TEXT("Mouse sensitivity"), &FS47PauseOpts::Sens, &FS47PauseOpts::OnSens, 0.3f, 2.5f, 0.05f, 1.f, [](float V) { return FString::Printf(TEXT("%.2f"), V); },
			TEXT("How far the view turns for the mouse's movement. 1.00 is the game's own."));
		AddToggle(TEXT("Mouse invert Y"), &FS47PauseOpts::bInvertY, &FS47PauseOpts::OnInvertY, false,
			TEXT("Mouse up looks down, as a pilot's stick does."));
		FString Group;
		for (const S47Keys::FAction& A : S47Keys::Actions())
			if (A.Id != FName(TEXT("describe")))
		{
			if (A.Group != Group) { Group = A.Group; AddSep(Group.ToUpper()); }
			FRow R; R.Kind = FRow::EKind::Keys; R.Label = A.Label; R.Action = A.Id;
			const FName Id = A.Id;
			R.Step = [this, Id](int32 Dir) { const S47Keys::FAction* X = S47Keys::Find(Id); KeySlot = FMath::Clamp(KeySlot + Dir, X && X->bFixedFirst ? 1 : 0, 1); };
			R.Activate = [this, Id] { Listen(Id, KeySlot); };
			R.Default = [this, Id] { S47Keys::Reset(Id); KeysChanged(); Status = TEXT("Back to its own keys."); };
			R.Title = Says(A.Label);
			R.Text = [Help = A.Help] { return Help + TEXT("\n\nEnter, then the new key. Left and right choose the first or the second key; Backspace clears one."); };
			Push(MoveTemp(R));
		}
		AddSep();
		FRow R; R.Kind = FRow::EKind::Action; R.Label = TEXT("Restore every key");
		R.Activate = [this] { S47Keys::ResetAll(); KeysChanged(); Status = TEXT("Every key is back where it was."); };
		R.Default = R.Activate;
		R.Title = Says(TEXT("Restore every key")); R.Text = Says(TEXT("Every action back on the keys the game came with."));
		Push(MoveTemp(R));
		break;
	}
	case 5: // ACCESSIBILITY
		AddChoice(TEXT("Flashing images"), { TEXT("FLASHES"), TEXT("SLOW FADES") }, [P] { return P->bCalmFlash ? 1 : 0; },
			[P](int32 I) { const bool V = I == 1; if (P->bCalmFlash == V) return; P->bCalmFlash = V; if (P->OnCalmFlash) P->OnCalmFlash(V); }, 0,
			[P] { return FString(P->bCalmFlash ? TEXT("Slow fades") : TEXT("Flashes")); },
			Says(TEXT("Near the end of the night there is a short sequence of flashing images. Slow fades shows the same pictures fading in and out instead. It also stops film flicker, frame weave and moving tape disturbances.")));
		// UI-TV-20261115 (game-ui-ux): one text size for every screen (menus, HUD, captions, notebook, papers). Large text sets 150 %.
		AddChoice(TEXT("Text size"), { TEXT("100 %"), TEXT("125 %"), TEXT("150 %"), TEXT("200 %") },
			[P] { return P->UiScale >= 200 ? 3 : P->UiScale >= 150 ? 2 : P->UiScale >= 125 ? 1 : 0; },
			[this, P](int32 I) { static const int32 Pct[] = { 100, 125, 150, 200 }; const int32 V = Pct[FMath::Clamp(I, 0, 3)]; if (P->UiScale == V) return; P->UiScale = V; if (P->OnUiScale) P->OnUiScale(V); bRestyle = true; }, 0,
			[] { return FString(TEXT("Text size")); },
			Says(TEXT("The size of the words on every screen: the menus, the HUD, the captions, the notebook and the papers. Never smaller than 18 pixels at 1080p, or 26 with the controller (a TV across the room). Screens opened before keep their size until they are opened again.")));
		{
			auto SetLarge = [this, P](bool V)
			{
				if (P->bLargeText != V) { P->bLargeText = V; if (P->OnLargeText) P->OnLargeText(V); }
				const int32 Pct = V ? 150 : 100;
				if (P->UiScale != Pct) { P->UiScale = Pct; if (P->OnUiScale) P->OnUiScale(Pct); bRestyle = true; }
			};
			FRow R; R.Kind = FRow::EKind::Toggle; R.Label = TEXT("Large text");
			R.On = [P] { return P->bLargeText; };
			R.Activate = [P, SetLarge] { SetLarge(!P->bLargeText); };
			R.Step = [SetLarge](int32 Dir) { SetLarge(Dir < 0); };
			R.Default = [SetLarge] { SetLarge(false); };
			R.Title = Says(TEXT("Large text"));
			R.Text = Says(TEXT("Larger words in the notebook, on the case board's evidence and question cards, and at the end of the night. Also sets the text size to 150 % (off: 100 %)."));
			Push(MoveTemp(R));
		}
		AddToggle(TEXT("Head motion and bumps"), &FS47PauseOpts::bHeadMotion, &FS47PauseOpts::OnHeadMotion, true,
			TEXT("Walking bob, camera roll, landing dip and camera shake, plus engine vibration and suspension bumps while driving, and the chest sway of the Bodycam 1986 picture. Turn off for a steadier view; movement and vehicle handling stay the same."));
		AddToggle(TEXT("Camera moments"), &FS47PauseOpts::bCameraMoments, &FS47PauseOpts::OnCameraMoments, true,
			TEXT("Now and then at night the view snaps toward something for a second or two and comes back. Turn off to keep the view your own the whole time; the sounds and the notebook entry stay. With Head motion and bumps off the snap is gentler: half the zoom, no shake."));
		AddToggle(TEXT("Still shots at the end"), &FS47PauseOpts::bStillShots, &FS47PauseOpts::OnStillShots, false,
			TEXT("The camera in the last minutes holds still shots instead of moving, for anyone the movement makes unwell. It also stops film flicker, frame weave and moving tape disturbances. The same setting as on the Game tab."));
		break;
	case 6: // GRAPHICS, desktop rendering controls separate from film/tape looks
	{
		const FS47GraphicsSettings Defaults = FS47GraphicsSettings::ForPreset(TEXT("high"));
		auto SetGraphics = [this, P](FS47GraphicsSettings G)
		{
			G.Normalize();
			if (P->Graphics == G) return;
			P->Graphics = G;
			if (P->OnGraphics) P->OnGraphics(G);
			// VRAM-GUARD-20261123: the guard's notice (S47VramGuard): a level that runs as a lighter one, caps that show, a card short of memory
			Status = S47VramGuard::Notice().IsEmpty() ? FString(TEXT("Applied. Saved automatically.")) : S47VramGuard::Notice();
		};
		if (Status.IsEmpty()) Status = S47VramGuard::Notice();
		auto GraphicsChoice = [&](const FString& Label, int32 FS47GraphicsSettings::*Field, int32 Min,
			TArray<FString> Names, const FString& Help)
		{
			AddChoice(Label, Names, [P, Field, Min] { return P->Graphics.*Field - Min; },
				[P, Field, Min, SetGraphics](int32 I) { FS47GraphicsSettings G = P->Graphics; G.*Field = I + Min; SetGraphics(G); },
				Defaults.*Field - Min, Says(Label), Says(Help + TEXT("\n\nApplies immediately and saves automatically. R restores this setting to High's default.")));
		};
		{
			const TArray<FString> Ids = { TEXT("verylow"), TEXT("low"), TEXT("medium"), TEXT("high"), TEXT("ultra"), TEXT("max") }; // GRAPHICS-MAX-20261203: MAX after Ultra
			FRow R; R.Kind = FRow::EKind::Choice; R.Label = TEXT("Graphics preset");
			// VRAM-GUARD-20261124: the row says what runs when the guard holds the choice lighter ("ULTRA, RUNS AS HIGH"; s47.display.VramSessionReserve 0: the choice alone)
			R.Value = [P]
			{
				const FString Id = P->Graphics.PresetId(), Name = Id == TEXT("verylow") ? FString(TEXT("VERY LOW")) : Id.ToUpper(), Runs = S47VramGuard::RunsAs(P->Graphics);
				return Runs.IsEmpty() ? Name : Name + TEXT(", RUNS AS ") + Runs;
			};
			R.Step = [P, Ids, SetGraphics](int32 Dir)
			{
				const int32 I = Ids.IndexOfByKey(P->Graphics.PresetId());
				const int32 Next = I == INDEX_NONE ? (Dir < 0 ? Ids.Num() - 1 : 0) : (I + Dir + Ids.Num()) % Ids.Num();
				FS47GraphicsSettings NextG = FS47GraphicsSettings::ForPreset(Ids[Next]); NextG.Look86 = P->Graphics.Look86; // the film look stays as chosen
				NextG.bMegaLights = P->Graphics.bMegaLights; // GRAPHICS-MAX-20261203: and so does the MegaLights switch
				SetGraphics(NextG);
			};
			R.Activate = [Step = R.Step] { Step(1); };
			R.Default = [Defaults, SetGraphics, P] { FS47GraphicsSettings G = Defaults; G.Look86 = P->Graphics.Look86; G.bMegaLights = P->Graphics.bMegaLights; SetGraphics(G); };
			R.Title = Says(TEXT("Choose a starting point"));
			R.Text = Says(TEXT("Very Low reduces the most expensive rendering for weaker computers. Low and Medium keep simpler lighting; High is the game's normal balance. Ultra spends more on sharpness and lighting. MAX goes further for the most realistic light and shadow: soft, accurate shadows, shafts of light in the night air, finer bounced light and reflections. It costs a lot of frame rate and needs a powerful graphics card; if the card's memory cannot hold it, it runs as Ultra or lower and says so here. Changing one of the controls below shows Custom.\n\nChanges apply immediately and save automatically. Display size, frame limit and V-sync are on Picture. A preset does not change those or your film/tape look."));
			Push(MoveTemp(R));
		}
		{
			FRow R; R.Kind = FRow::EKind::Slider; R.Label = TEXT("Render scale");
			auto Set = [P, SetGraphics](float V) { FS47GraphicsSettings G = P->Graphics; G.RenderScale = FMath::RoundToInt32(S47SettingsLocal::Snap(V, 50.f, 100.f, 5.f)); SetGraphics(G); };
			R.Frac = [P] { return (P->Graphics.RenderScale - 50.f) / 50.f; };
			R.SetFrac = [Set](float F) { Set(50.f + F * 50.f); };
			R.Value = [P] { return FString::Printf(TEXT("%d%%"), P->Graphics.RenderScale); };
			R.Step = [P, Set](int32 Dir) { Set(float(P->Graphics.RenderScale + Dir * 5)); };
			R.Default = [Set, Defaults] { Set(float(Defaults.RenderScale)); };
			R.Title = Says(TEXT("Render scale"));
			R.Text = Says(TEXT("Draw the 3D scene at a lower resolution, then reconstruct it to fit the screen. Lower values reduce GPU work but soften fine details. Menus and text keep their screen resolution. This is often the first setting to lower on a weaker GPU.\n\n50% draws half the width and height. Changes apply immediately and save automatically."));
			Push(MoveTemp(R));
		}
		AddSep(TEXT("LIGHTING"));
		GraphicsChoice(TEXT("Shadows"), &FS47GraphicsSettings::Shadows, 0,
			{ TEXT("OFF"), TEXT("LOW"), TEXT("HIGH"), TEXT("ULTRA"), TEXT("MAX") },
			TEXT("Lower settings simplify dynamic shadows and reduce GPU work. Off removes dynamic shadows, so objects can look flatter. Lights still illuminate the scene.\n\nMax draws lamp shadows at a finer resolution with softer, more accurate edges, and uses a finer volume in the night air so lamp, headlight and flashlight beams show shafts where something blocks them. It costs a lot of frame rate and video memory."));
		GraphicsChoice(TEXT("Indirect lighting"), &FS47GraphicsSettings::IndirectLighting, 0,
			{ TEXT("OFF"), TEXT("LUMEN HIGH"), TEXT("LUMEN ULTRA"), TEXT("LUMEN MAX") },
			TEXT("Lumen adds light bouncing from nearby surfaces. It can be expensive, especially indoors with many lights. Off keeps direct lights and a simpler ambient fill; rooms can look less natural.\n\nLumen Max gathers bounced light more finely, includes small objects and reaches twice as far, for less noise and steadier dark corners. It costs a lot of frame rate."));
		GraphicsChoice(TEXT("Reflections"), &FS47GraphicsSettings::Reflections, 0,
			{ TEXT("OFF"), TEXT("SCREEN SPACE"), TEXT("LUMEN HIGH"), TEXT("LUMEN ULTRA"), TEXT("LUMEN MAX") },
			TEXT("Screen Space reflects what is already on screen and costs less than Lumen, but reflections can disappear at the edges. Lumen can include surfaces outside the view. Off removes these dynamic reflections. Lumen Max traces rougher surfaces too and reflects them at full resolution; it costs frame rate.\n\nWith Indirect lighting Off, a Lumen choice uses Screen Space instead. Your Lumen preference is kept and returns automatically when indirect lighting is enabled."));
		Rows.Last().Value = [P]
		{
			if (P->Graphics.IndirectLighting == 0 && P->Graphics.Reflections >= 2) return FString(TEXT("SSR (GI OFF)"));
			const TCHAR* Names[] = { TEXT("OFF"), TEXT("SCREEN SPACE"), TEXT("LUMEN HIGH"), TEXT("LUMEN ULTRA"), TEXT("LUMEN MAX") };
			return FString(Names[FMath::Clamp(P->Graphics.Reflections, 0, 4)]);
		};
		{
			AddChoice(TEXT("Lumen tracing"), { TEXT("SOFTWARE"), TEXT("HARDWARE IF AVAILABLE") }, [P] { return P->Graphics.bHardwareRayTracing ? 1 : 0; },
				[P, SetGraphics](int32 I) { FS47GraphicsSettings G = P->Graphics; G.bHardwareRayTracing = I == 1; SetGraphics(G); }, Defaults.bHardwareRayTracing ? 1 : 0,
				Says(TEXT("Lumen tracing")), Says(TEXT("Hardware uses ray-tracing support when the GPU and driver provide it; otherwise Lumen uses its software path. Software can suit older cards, but which runs faster depends on the scene and GPU.\n\nThis affects Lumen lighting and reflections only. It has no effect when neither lighting nor reflections uses Lumen. Changes apply immediately and save automatically.")));
		}
		{
			// GRAPHICS-MAX-20261203: the engine's experimental MegaLights, off by default and in every preset; a preset keeps it as chosen
			AddChoice(TEXT("MegaLights"), { TEXT("OFF"), TEXT("ON (EXPERIMENTAL)") }, [P] { return P->Graphics.bMegaLights ? 1 : 0; },
				[P, SetGraphics](int32 I) { FS47GraphicsSettings G = P->Graphics; G.bMegaLights = I == 1; SetGraphics(G); }, 0,
				Says(TEXT("MegaLights (experimental)")), Says(TEXT("An experimental renderer feature that lets many lamps cast shadows at once, with ray-traced soft shadows. It needs a graphics card with ray tracing and may show noise, flicker or missing shadows; it can cost frame rate and some video memory. Where the card or driver cannot run it, lighting stays as before.\n\nOff by default; a preset does not change it. Changes apply immediately and save automatically.")));
		}
		AddSep(TEXT("SCENE DETAIL"));
		GraphicsChoice(TEXT("Streamed textures"), &FS47GraphicsSettings::Textures, 0,
			{ TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH"), TEXT("ULTRA") },
			TEXT("Lower settings allow less detailed streamed textures under memory pressure and use lighter surface filtering. Textures can become softer. Fixed-resolution assets, interface text and some special materials are unaffected; this is not a cap on total GPU memory."));
		GraphicsChoice(TEXT("Anti-aliasing"), &FS47GraphicsSettings::AntiAliasing, 1,
			{ TEXT("LOW"), TEXT("HIGH"), TEXT("ULTRA") },
			TEXT("Controls the quality of temporal reconstruction and smoothing on fine edges. Lower values reduce GPU work but can leave more shimmer on wires, fences and distant details, especially at a low render scale."));
		GraphicsChoice(TEXT("Volumetric fog"), &FS47GraphicsSettings::Fog, 0,
			{ TEXT("OFF"), TEXT("STANDARD"), TEXT("HIGH") },
			TEXT("Adds light beams and illuminated mist in the air. Off reduces GPU work while keeping the scene's basic distance haze. High uses a finer volume and costs more."));
		GraphicsChoice(TEXT("Volumetric clouds"), &FS47GraphicsSettings::Clouds, 0,
			{ TEXT("OFF"), TEXT("STANDARD"), TEXT("HIGH") },
			TEXT("Controls the moving volume clouds and their shadows. Off uses the photographic sky fallback, saving GPU work. High samples the cloud volume more finely. Story events in the sky remain enabled."));
		GraphicsChoice(TEXT("Effect detail"), &FS47GraphicsSettings::Effects, 0,
			{ TEXT("REDUCED"), TEXT("FULL") },
			TEXT("Reduced uses fewer sparks in supported effects and reduces optional particles. Important event cues remain visible. This is separate from Slow Fades on Accessibility, which controls flashing."));
		// Legacy Ultra keeps internal tier 2 for compatibility, but flora/decor currently
		// have only two real budgets. Do not offer a separate Dense option with no effect.
		AddChoice(TEXT("Scenery detail"), { TEXT("REDUCED"), TEXT("STANDARD") },
			[P] { return FMath::Min(P->Graphics.Detail, 1); },
			[P, SetGraphics](int32 I) { FS47GraphicsSettings G = P->Graphics; G.Detail = I; SetGraphics(G); }, 1,
			Says(TEXT("Scenery detail")),
			Says(TEXT("Reduced simplifies optional distant vegetation and scenery details. Lower detail can reduce drawing and scene work; it does not remove story objects or change interaction distances.")));
		AddToggle(TEXT("Vehicle mirrors"), &FS47PauseOpts::bVehicleMirrors, &FS47PauseOpts::OnVehicleMirrors, true,
			TEXT("Live side and rear-view mirrors in the truck: each mirror shows the road behind you as you drive. They draw a few small extra views of the scene, which costs a little performance while you are in the driver's seat. Off shows plain dark mirror glass.\n\nChanges apply immediately and save automatically."));
		// MIRROR-OPTION-20261126: the mirrors' cost follows the presets (Low 0, Medium and High 1, Ultra 2)
		GraphicsChoice(TEXT("Mirror quality"), &FS47GraphicsSettings::Mirrors, 0,
			{ TEXT("LOW"), TEXT("STANDARD"), TEXT("FULL") },
			TEXT("How the live truck mirrors are drawn. Standard leaves dynamic shadows out of the mirror views, which saves a lot of GPU work in the driver's seat while the picture looks nearly the same. Low also updates the mirrors less often, saving a little more but making them less smooth. Full draws the mirrors with shadows. Has no effect with Vehicle mirrors off."));
		// LOOK86-OPTION-20261126: the 1986 film look (grade, film curve, vignette and grain; the star sky is kept), off as before
		GraphicsChoice(TEXT("1986 film look"), &FS47GraphicsSettings::Look86, 0,
			{ TEXT("OFF"), TEXT("SUBTLE"), TEXT("FULL") },
			TEXT("A colour grade, film grain and soft vignette after the look of 1980s photographs. Off is the picture as the game draws it. Subtle is half strength. Full is the whole look. The night sky's stars are left as they are. A preset does not change this."));
		AddSep();
		FRow R; R.Kind = FRow::EKind::Action; R.Label = TEXT("Restore High defaults");
		R.Activate = [Defaults, SetGraphics, P]
		{
			FS47GraphicsSettings Reset = Defaults; Reset.Look86 = P->Graphics.Look86; // the film look stays as chosen
			SetGraphics(Reset);
			if (!P->bVehicleMirrors) { P->bVehicleMirrors = true; if (P->OnVehicleMirrors) P->OnVehicleMirrors(true); }
		};
		R.Default = R.Activate;
		R.Title = Says(TEXT("Restore graphics defaults"));
		R.Text = Says(TEXT("Restore every control on this tab to the High preset. Your display size, frame limit, V-sync, film/tape look and accessibility settings stay as you chose them.\n\nChanges apply immediately and save automatically."));
		Push(MoveTemp(R));
		break;
	}
	default: break;
	}

	// the widgets
	RowBox->ClearChildren();
	RowWidgets.Reset();
	for (int32 i = 0; i < Rows.Num(); ++i)
	{
		const FRow& R = Rows[i];
		if (R.Kind == FRow::EKind::Sep)
		{
			TSharedRef<SWidget> W = R.Label.IsEmpty()
				? StaticCastSharedRef<SWidget>(SNew(SBox).Padding(FMargin(18 * U, 10 * U)).HeightOverride(21 * U).VAlign(VAlign_Center)[SNew(SBox).HeightOverride(1)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Paper(0.08f))]])
				: StaticCastSharedRef<SWidget>(SNew(SBox).Padding(FMargin(21 * U, 18 * U, 18 * U, 6 * U))[SNew(STextBlock).Text(FText::FromString(R.Label)).Font(Term(20, 2)).ColorAndOpacity(Sage())]);
			RowWidgets.Add(W);
			RowBox->AddSlot().AutoHeight()[W];
			continue;
		}
		auto IsSel = [this, i] { return Sel == i; };
		const TFunction<bool()> Usable = R.Usable;
		TAttribute<bool> Can = TAttribute<bool>::CreateLambda([Usable] { return !Usable || Usable(); });
		TSharedRef<SWidget> Value = SNullWidget::NullWidget;
		switch (R.Kind)
		{
		case FRow::EKind::Choice: Value = S47Theme::Choice(TAttribute<FString>::CreateLambda(R.Value), TAttribute<bool>::CreateLambda(IsSel), [this, i](int32 Dir) { Sel = i; if (Rows.IsValidIndex(i) && Rows[i].Step) Rows[i].Step(Dir); }, Can); break;
		case FRow::EKind::Slider: Value = Segments(TAttribute<float>::CreateLambda(R.Frac), TAttribute<FString>::CreateLambda(R.Value), [this, i](float F) { Sel = i; if (Rows.IsValidIndex(i) && Rows[i].SetFrac) Rows[i].SetFrac(F); }, Can); break;
		case FRow::EKind::Toggle: Value = S47Theme::Toggle(TAttribute<bool>::CreateLambda(R.On), [this, i](bool V) { Sel = i; if (Rows.IsValidIndex(i) && Rows[i].On && Rows[i].On() != V && Rows[i].Activate) Rows[i].Activate(); }, Can); break;
		case FRow::EKind::Keys: Value = KeyCaps(R.Action, i); break;
		case FRow::EKind::Action: Value = Keycap(TEXT("ENTER"), 22); break;
		case FRow::EKind::Info: Value = Keycap(R.Value(), 22); break;
		default: break;
		}
		TSharedRef<SWidget> W = SNew(SS47Row).Label(R.Label).Height(R.Kind == FRow::EKind::Keys || R.Kind == FRow::EKind::Info ? 46.f : 58.f)
			.Selected_Lambda(IsSel).Usable(Can)
			.OnHover([this, i] { if (Listening.IsNone() && ConfirmLeft < 0) Sel = i; })
			.OnClick([this, i] { if (!Listening.IsNone() || ConfirmLeft >= 0) return; Sel = i; if (Rows.IsValidIndex(i) && Rows[i].Kind == FRow::EKind::Action && Rows[i].Activate) Rows[i].Activate(); })
			[Value];
		RowWidgets.Add(W);
		RowBox->AddSlot().AutoHeight()[W];
	}
}

TSharedRef<SWidget> SS47Settings::KeyCaps(FName Action, int32 Index)
{
	S47_USING_THEME
	// the action's two keys; the one the arrows have chosen framed in amber, PRESS A KEY while it is being taken
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 S = 0; S < 2; ++S)
	{
		auto Lit = [this, Index, S] { return Sel == Index && KeySlot == S; };
		auto Taking = [this, Action, S] { return Listening == Action && KeySlot == S; };
		const S47Keys::FAction* A = S47Keys::Find(Action);
		const bool bFixed = A && A->bFixedFirst && S == 0;
		TSharedRef<SWidget> Cap = SNew(SBorder).Padding(FMargin(8 * U, 0)).VAlign(VAlign_Center).HAlign(HAlign_Center)
			.BorderImage_Lambda([Lit, Taking, bFixed]
			{
				if (Taking()) return Box(Amber(0.14f), Amber(), 1.f, 2 * U);
				if (Lit()) return Box(FLinearColor::Transparent, Amber(), 1.f, 2 * U);
				return Box(FLinearColor::Transparent, bFixed ? Css(0x3a3730) : Rule(), 1.f, 2 * U);
			})
			.OnMouseButtonDown_Lambda([this, Index, S, bFixed](const FGeometry&, const FPointerEvent& E)
			{
				if (E.GetEffectingButton() != EKeys::LeftMouseButton || !Listening.IsNone() || ConfirmLeft >= 0) return FReply::Unhandled();
				Sel = Index;
				KeySlot = S;
				if (!bFixed && Rows.IsValidIndex(Index)) Listen(Rows[Index].Action, S);
				return FReply::Handled();
			})
			[
				SNew(SBox).MinDesiredWidth(96 * U).MinDesiredHeight(30 * U).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Term(22, 1))
					.Text_Lambda([this, Action, S, Taking]
					{
						if (Taking()) return FText::FromString(FMath::Fmod(Blink, 1.f) < 0.6f ? TEXT("PRESS A KEY") : TEXT(""));
						const FKey K = S47Keys::Key(Action, S);
						return FText::FromString(K.IsValid() ? S47Keys::Short(K) : TEXT("·"));
					})
					.ColorAndOpacity_Lambda([Taking, Lit, bFixed] { return FSlateColor(Taking() || Lit() ? Amber() : bFixed ? Mute() : Paper()); })
				]
			];
		Row->AddSlot().AutoWidth().Padding(S ? 10 * U : 0.f, 0, 0, 0)[Cap];
	}
	return Row;
}

TSharedRef<SWidget> SS47Settings::Side()
{
	S47_USING_THEME
	// .side: the tab's name, the selected row's title and what it does
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10 * U)
		[
			SNew(STextBlock).Font(Term(22, 2)).ColorAndOpacity(Sage()).Text_Lambda([this] { return FText::FromString(S47SettingsLocal::TabNames[FMath::Clamp(Tab, 0, TabIds().Num() - 1)]); })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12 * U)
		[
			SNew(STextBlock).Font(Heading(32, 1)).ColorAndOpacity(Head()).AutoWrapText(true)
			.Text_Lambda([this]
			{
				if (OnButtons()) return FText::FromString(TEXT("The display"));
				const FRow* R = Current();
				return FText::FromString(R && R->Title ? R->Title() : FString());
			})
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Font(Type(17)).ColorAndOpacity(Body()).AutoWrapText(true).LineHeightPercentage(1.6f)
			.Text_Lambda([this]
			{
				if (OnButtons()) return FText::FromString(TEXT("APPLY puts the display mode, resolution, frame limit and v-sync into force; a new mode or size waits ten seconds for you to keep it. REVERT puts back what is in force now."));
				const FRow* R = Current();
				return FText::FromString(R && R->Text ? R->Text() : FString());
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 18 * U, 0, 0)
		[
			SNew(STextBlock).Font(Term(22, 1)).ColorAndOpacity(Phos(0.9f)).AutoWrapText(true)
			.Text_Lambda([this] { return FText::FromString(Status); })
			.Visibility_Lambda([this] { return Status.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 18 * U, 0, 0)
		[
			SNew(STextBlock).Font(Term(22, 1)).AutoWrapText(true)
			.ColorAndOpacity_Lambda([this] { return FSlateColor(Shown == Applied ? Sage(.9f) : Amber(.9f)); })
			.Text_Lambda([this] { return FText::FromString(DisplayStatus()); })
			.Visibility_Lambda([this] { return ConfirmLeft < 0 ? EVisibility::Visible : EVisibility::Collapsed; })
		];
}

TSharedRef<SWidget> SS47Settings::Hints()
{
	S47_USING_THEME
	auto Next = [this](int32 Dir) { if (Listening.IsNone() && ConfirmLeft < 0) SetTab((Tab + Dir + TabIds().Num()) % TabIds().Num()); };
	auto Default = [this] { if (const FRow* R = Current(); R && R->Default && Listening.IsNone()) R->Default(); };
	TSharedRef<SWidget> Normal = KeyHints({
		{ TEXT("UP DOWN"), TEXT("SELECT"), nullptr }, { TEXT("LEFT RIGHT"), TEXT("CHANGE"), nullptr }, { TEXT("Q E"), TEXT("TAB"), [Next] { Next(1); } },
		{ TEXT("R"), TEXT("DEFAULT"), Default }, { TEXT("ESC"), TEXT("BACK"), [this] { Back(); } } });
	TSharedRef<SWidget> Keys = KeyHints({
		{ TEXT("UP DOWN"), TEXT("SELECT"), nullptr }, { TEXT("LEFT RIGHT"), TEXT("KEY"), nullptr }, { TEXT("ENTER"), TEXT("BIND"), [this] { if (const FRow* R = Current()) Listen(R->Action, KeySlot); } },
		{ TEXT("BKSP"), TEXT("CLEAR"), [this] { if (const FRow* R = Current()) { S47Keys::Clear(R->Action, KeySlot); KeysChanged(); } } }, { TEXT("R"), TEXT("DEFAULT"), Default },
		{ TEXT("ESC"), TEXT("BACK"), [this] { Back(); } } });
	TSharedRef<SWidget> Taking = KeyHints({ { TEXT("ANY KEY"), TEXT("BIND"), nullptr }, { TEXT("ESC"), TEXT("CANCEL"), [this] { Listening = NAME_None; Status.Reset(); } } });
	TSharedRef<SWidget> PadNormal = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[KeyHints({ { TEXT("D-PAD"), TEXT("SELECT / CHANGE"), nullptr }, { TEXT("A"), TEXT("CONFIRM"), nullptr }, { TEXT("B"), TEXT("BACK"), [this] { Back(); } } }, 20)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 5 * U, 0, 0)[KeyHints({ { TEXT("LB RB"), TEXT("TAB"), [Next] { Next(1); } }, { TEXT("X"), TEXT("DEFAULT"), Default }, { TEXT("RS"), TEXT("POINTER"), nullptr } }, 20)];
	TSharedRef<SWidget> PadKeys = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[KeyHints({ { TEXT("D-PAD"), TEXT("SELECT KEY"), nullptr }, { TEXT("A"), TEXT("BIND KEY"), [this] { if (const FRow* R = Current()) Listen(R->Action, KeySlot); } }, { TEXT("B"), TEXT("BACK"), [this] { Back(); } } }, 20)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 5 * U, 0, 0)[KeyHints({ { TEXT("LB RB"), TEXT("TAB"), [Next] { Next(1); } }, { TEXT("X"), TEXT("DEFAULT"), Default } }, 20)];
	TSharedRef<SWidget> PadTaking = KeyHints({ { TEXT("KEYBOARD KEY"), TEXT("BIND"), nullptr }, { TEXT("B"), TEXT("CANCEL"), [this] { Listening = NAME_None; Status.Reset(); } } }, 20);
	auto Mode = [this] { const FRow* R = Current(); return !Listening.IsNone() ? 2 : R && R->Kind == FRow::EKind::Keys ? 1 : 0; };
	return SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Mode] { return Mode() == 0 && !S47Gamepad::UsingGamepad() ? EVisibility::Visible : EVisibility::Collapsed; })[Normal]]
		+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Mode] { return Mode() == 1 && !S47Gamepad::UsingGamepad() ? EVisibility::Visible : EVisibility::Collapsed; })[Keys]]
		+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Mode] { return Mode() == 2 && !S47Gamepad::UsingGamepad() ? EVisibility::Visible : EVisibility::Collapsed; })[Taking]]
		+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Mode] { return Mode() == 0 && S47Gamepad::UsingGamepad() ? EVisibility::Visible : EVisibility::Collapsed; })[PadNormal]]
		+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Mode] { return Mode() == 1 && S47Gamepad::UsingGamepad() ? EVisibility::Visible : EVisibility::Collapsed; })[PadKeys]]
		+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Mode] { return Mode() == 2 && S47Gamepad::UsingGamepad() ? EVisibility::Visible : EVisibility::Collapsed; })[PadTaking]];
}

// ---------- moving about ----------

void SS47Settings::SetTab(int32 T)
{
	Tab = FMath::Clamp(T, 0, TabIds().Num() - 1);
	Status.Reset();
	Listening = NAME_None;
	KeySlot = 0;
	BuildRows();
	Sel = Rows.IndexOfByPredicate([](const FRow& R) { return R.Kind != FRow::EKind::Sep; });
	if (Sel < 0) Sel = 0;
	if (Scroll.IsValid()) Scroll->ScrollToStart();
}

bool SS47Settings::HasButtons() const
{
	return Rows.ContainsByPredicate([](const FRow& R) { return R.bDisplay; });
}

void SS47Settings::Move(int32 Dir)
{
	const int32 Last = HasButtons() ? Rows.Num() : Rows.Num() - 1;
	int32 I = Sel;
	for (int32 Tries = 0; Tries <= Rows.Num() + 1; ++Tries)
	{
		I += Dir;
		if (I < 0 || I > Last) return; // (no wrap: the ends stay where they are)
		if (I == Rows.Num() || (Rows[I].Kind != FRow::EKind::Sep && (!Rows[I].Usable || Rows[I].Usable()))) break;
	}
	Sel = I;
	if (const FRow* R = Current(); R && R->Kind == FRow::EKind::Keys)
	{
		const S47Keys::FAction* A = S47Keys::Find(R->Action);
		if (A && A->bFixedFirst) KeySlot = 1;
	}
	BtnSel = 0;
	Status.Reset();
	Scrolled();
}

void SS47Settings::Scrolled()
{
	if (!Scroll.IsValid()) return;
	if (Sel >= 0 && Sel < RowWidgets.Num())
	{
		// the group's heading over the first key of a group comes into view with it
		const int32 Show = Sel > 0 && Rows[Sel - 1].Kind == FRow::EKind::Sep ? Sel - 1 : Sel;
		Scroll->ScrollDescendantIntoView(RowWidgets[Show], true, EDescendantScrollDestination::IntoView, 0);
		if (Show != Sel) Scroll->ScrollDescendantIntoView(RowWidgets[Sel], true, EDescendantScrollDestination::IntoView, 0);
	}
}

void SS47Settings::Back()
{
	if (ConfirmLeft >= 0.f) { Revert(); return; }
	if (!Listening.IsNone()) { Listening = NAME_None; Status.Reset(); return; }
	// what was chosen for the display and not applied is let go
	Shown = Applied;
	if (OnBack) OnBack();
}

FReply SS47Settings::OnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
	const FKey K = E.GetKey();
	if (!Listening.IsNone())
	{
		if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right) { Listening = NAME_None; Status.Reset(); }
		else if (!E.IsRepeat()) Take(K);
		return FReply::Handled();
	}
	if (ConfirmLeft >= 0.f)
	{
		if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) Keep();
		else if (K == EKeys::Escape || K == EKeys::BackSpace || K == EKeys::Gamepad_FaceButton_Right) Revert();
		return FReply::Handled();
	}
	const FRow* R = Current();
	if (K == EKeys::Up || K == EKeys::Gamepad_DPad_Up) { Move(-1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::Gamepad_DPad_Down) { Move(1); return FReply::Handled(); }
	if (K == EKeys::Left || K == EKeys::Right || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_DPad_Right)
	{
		const int32 Dir = K == EKeys::Left || K == EKeys::Gamepad_DPad_Left ? -1 : 1;
		if (OnButtons()) BtnSel = FMath::Clamp(BtnSel + Dir, 0, 1);
		else if (R && R->Step && (!R->Usable || R->Usable())) R->Step(Dir);
		return FReply::Handled();
	}
	if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (OnButtons()) { if (BtnSel == 0) Apply(); else Revert(); }
		else if (R && R->Activate && (!R->Usable || R->Usable())) R->Activate();
		return FReply::Handled();
	}
	if (K == EKeys::Q || K == EKeys::Gamepad_LeftShoulder || (K == EKeys::Tab && E.IsShiftDown())) { SetTab((Tab + TabIds().Num() - 1) % TabIds().Num()); return FReply::Handled(); }
	if (K == EKeys::E || K == EKeys::Gamepad_RightShoulder || K == EKeys::Tab) { SetTab((Tab + 1) % TabIds().Num()); return FReply::Handled(); }
	if (K == EKeys::R || K == EKeys::Gamepad_FaceButton_Left)
	{
		if (R && R->Default && (!R->Usable || R->Usable())) R->Default();
		return FReply::Handled();
	}
	if ((K == EKeys::BackSpace || K == EKeys::Delete) && R && R->Kind == FRow::EKind::Keys)
	{
		S47Keys::Clear(R->Action, KeySlot);
		KeysChanged();
		return FReply::Handled();
	}
	if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right || K == EKeys::Gamepad_Special_Right) { Back(); return FReply::Handled(); }
	return FReply::Handled(); // (the settings keep the keys: nothing reaches the game behind them)
}

FReply SS47Settings::OnPreviewMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
	// a mouse button while a key is being taken is the new key (a left click stays Use's)
	if (Listening.IsNone()) return FReply::Unhandled();
	Take(E.GetEffectingButton());
	return FReply::Handled();
}

FNavigationReply SS47Settings::OnNavigation(const FGeometry& G, const FNavigationEvent& E)
{
	// a gamepad's stick comes as navigation (the d-pad and the keys are OnKeyDown's)
	if (!Listening.IsNone() || ConfirmLeft >= 0.f) return FNavigationReply::Stop();
	switch (E.GetNavigationType())
	{
	case EUINavigation::Up: Move(-1); break;
	case EUINavigation::Down: Move(1); break;
	case EUINavigation::Left: case EUINavigation::Right:
	{
		const int32 Dir = E.GetNavigationType() == EUINavigation::Left ? -1 : 1;
		if (OnButtons()) BtnSel = FMath::Clamp(BtnSel + Dir, 0, 1);
		else if (const FRow* R = Current(); R && R->Step) R->Step(Dir);
		break;
	}
	default: break;
	}
	return FNavigationReply::Stop();
}

void SS47Settings::Tick(const FGeometry& G, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(G, InCurrentTime, InDeltaTime);
	S47Theme::KeepFocus(SharedThis(this));
	// UI-TV-20261115: the rows again in the new text size (not from inside the row's own lambda)
	if (bRestyle) { bRestyle = false; const int32 Keep = Sel; BuildRows(); Sel = FMath::Clamp(Keep, 0, FMath::Max(0, Rows.Num() - 1)); }
	Blink += InDeltaTime;
	if (ConfirmLeft >= 0.f)
	{
		// (time up: the question is still open as Revert reads it, so the display goes back)
		ConfirmLeft = FMath::Max(0.f, ConfirmLeft - InDeltaTime);
		if (ConfirmLeft <= 0.f) Revert();
	}
}

// ---------- the display (UGameUserSettings) ----------

void SS47Settings::ReadDisplay()
{
	UGameUserSettings* GS = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (GS)
	{
		// (FULLSCREEN-MOUSE-20261123: a borderless window is FULLSCREEN or BORDERLESS by what was chosen, where the two are one mode)
		Applied.Mode = S47Pointer::ChoiceFor(GS->GetFullscreenMode());
		Applied.Res = GS->GetScreenResolution();
		Applied.Fps = GS->GetFrameRateLimit();
		Applied.bVSync = GS->IsVSyncEnabled();
	}
	// the window as it is now (a run started with -windowed -ResX= is not what the settings file says)
	if (GEngine && GEngine->GameViewport && GEngine->GameViewport->GetWindow().IsValid())
	{
		const TSharedPtr<SWindow> W = GEngine->GameViewport->GetWindow();
		Applied.Mode = S47Pointer::ChoiceFor(W->GetWindowMode());
		FVector2D Size(0, 0);
		GEngine->GameViewport->GetViewportSize(Size);
		if (Size.X > 0 && Size.Y > 0) Applied.Res = FIntPoint(FMath::RoundToInt32(Size.X), FMath::RoundToInt32(Size.Y));
	}
	Shown = Applied;
	Resolutions.Reset();
	// the monitor's own list; where the platform gives none (Linux here), the window sizes that fit the
	// desktop and the common 16:9 ones up to its size
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
	TArray<FIntPoint> More;
	UKismetSystemLibrary::GetConvenientWindowedResolutions(More);
	const FIntPoint Desk = GEngine && GEngine->GetGameUserSettings() ? GEngine->GetGameUserSettings()->GetDesktopResolution() : FIntPoint(1920, 1080);
	for (const FIntPoint R : { FIntPoint(1280, 720), FIntPoint(1366, 768), FIntPoint(1600, 900), FIntPoint(1920, 1080), FIntPoint(2560, 1440), FIntPoint(3200, 1800), FIntPoint(3840, 2160) })
	{
		if (R.X <= Desk.X && R.Y <= Desk.Y) More.Add(R);
	}
	if (Desk.X > 0 && Desk.Y > 0) More.Add(Desk);
	for (const FIntPoint& R : More) Resolutions.AddUnique(R);
	Resolutions.AddUnique(Applied.Res);
	Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X * A.Y != B.X * B.Y ? A.X * A.Y < B.X * B.Y : A.X < B.X; });
	UE_LOG(LogS47Settings, Display, TEXT("S47: display %s %dx%d, %d resolutions offered, frame limit %.0f, v-sync %s"), S47SettingsLocal::ModeNames[Applied.Mode], Applied.Res.X, Applied.Res.Y, Resolutions.Num(), Applied.Fps, Applied.bVSync ? TEXT("on") : TEXT("off"));
}

FString SS47Settings::DisplayStatus() const
{
 if (!(Shown == Applied)) return HasButtons()
  ? TEXT("Display changes are waiting. Choose APPLY DISPLAY below.")
  : TEXT("Display changes are still waiting. Return to PICTURE and choose APPLY DISPLAY.");
 return HasButtons()
  ? TEXT("Display settings are up to date. Other changes take effect immediately and are saved automatically.")
  : TEXT("Changes here take effect immediately and are saved automatically. No APPLY needed.");
}

bool SS47Settings::ApplyDisplay(const FDisplay& D)
{
	UGameUserSettings* GS = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!GS)
	{
		Status = TEXT("The display could not be changed. Try again after returning to the game.");
		UE_LOG(LogS47Settings, Warning, TEXT("S47: display change unavailable: GameUserSettings missing"));
		return false;
	}
	// FULLSCREEN-MOUSE-20261123 (S47Pointer.h): the engine resizes from Slate's window origin and the display GameUserSettings names, so
	// both are set to where the window is first; FULLSCREEN is the mode this platform applies for it (borderless on Linux, as a rule)
	FString Origin;
	if (S47Pointer::SyncOrigin(&Origin)) UE_LOG(LogS47Settings, Display, TEXT("S47: before the display change: %s"), *Origin);
	S47Pointer::PinDisplay(GS);
	GS->SetFullscreenMode(S47Pointer::ModeFor(D.Mode));
	S47Pointer::RememberChoice(D.Mode);
	GS->SetScreenResolution(D.Res);
	GS->SetFrameRateLimit(D.Fps);
	GS->SetVSyncEnabled(D.bVSync);
	// (ApplySettings writes GameUserSettings.ini as well)
	GS->ApplySettings(false);
	// ApplySettings resets scalability groups even for a frame-limit or window change.
	// Restore this device's independent graphics choices after both Apply and rollback.
	if (O->OnReapplyGraphics) O->OnReapplyGraphics();
	Applied = D;
	// the pointer's input set again for the menu, after the engine's own events for the new mode or size (S47Pointer::Resync)
	S47Pointer::Resync(TEXT("display change"));
	return true;
}

void SS47Settings::Apply()
{
	if (Shown == Applied) { Status = TEXT("No display changes to apply. Other settings are saved automatically."); return; }
	Before = Applied;
	// (a change of label between two choices that are one window mode changes nothing on the screen: nothing to keep or go back from)
	const bool bAsk = S47Pointer::ModeFor(Shown.Mode) != S47Pointer::ModeFor(Applied.Mode) || Shown.Res != Applied.Res;
	if (!ApplyDisplay(Shown)) return;
	ConfirmLeft = bAsk ? 10.f : -1.f;
	Status = bAsk ? FString() : TEXT("Display settings applied.");
	if (!bAsk && !S47VramGuard::Notice().IsEmpty()) Status += TEXT("\n") + S47VramGuard::Notice(); // VRAM-GUARD-20261123
	const EWindowMode::Type Applies = S47Pointer::ModeFor(Shown.Mode);
	UE_LOG(LogS47Settings, Display, TEXT("S47: display applied: %s %dx%d (%s), frame limit %.0f, v-sync %s%s"), S47SettingsLocal::ModeNames[Shown.Mode], Shown.Res.X, Shown.Res.Y,
		Applies == EWindowMode::Fullscreen ? TEXT("exclusive fullscreen") : Applies == EWindowMode::WindowedFullscreen ? TEXT("borderless window") : TEXT("window"),
		Shown.Fps, Shown.bVSync ? TEXT("on") : TEXT("off"), bAsk ? TEXT(", to keep or go back") : TEXT(""));
}

void SS47Settings::Keep()
{
	ConfirmLeft = -1.f;
	Status = TEXT("Display settings applied.");
	if (!S47VramGuard::Notice().IsEmpty()) Status += TEXT("\n") + S47VramGuard::Notice(); // VRAM-GUARD-20261123: a new size the level does not fit
}

void SS47Settings::Revert()
{
	if (ConfirmLeft >= 0.f)
	{
		// the new mode or size was not kept: back to the one before
		ConfirmLeft = -1.f;
		if (!ApplyDisplay(Before)) return;
		Shown = Before;
		UE_LOG(LogS47Settings, Display, TEXT("S47: display put back: %s %dx%d"), S47SettingsLocal::ModeNames[Before.Mode], Before.Res.X, Before.Res.Y);
		Status = TEXT("The display is back as it was.");
		return;
	}
	Shown = Applied;
	Status.Reset();
}

// ---------- the keys ----------

void SS47Settings::Listen(FName Action, int32 Slot)
{
	const S47Keys::FAction* A = S47Keys::Find(Action);
	if (!A) return;
	if (Slot == 0 && A->bFixedFirst) { Status = TEXT("Escape always pauses. The second key can be another."); return; }
	Listening = Action;
	KeySlot = Slot;
	Blink = 0.f;
	Status = FString::Printf(TEXT("Press the new key for %s."), *A->Label.ToLower());
}

void SS47Settings::Take(const FKey& K)
{
	const FName Action = Listening;
	Listening = NAME_None;
	const S47Keys::FAction* A = S47Keys::Find(Action);
	if (!A) return;
	FName Other;
	switch (S47Keys::Bind(Action, KeySlot, K, &Other))
	{
	case S47Keys::EBind::Done: Status = FString::Printf(TEXT("%s: %s."), *A->Label, *S47Keys::Short(K)); break;
	case S47Keys::EBind::Same: Status = FString::Printf(TEXT("%s is already %s's."), *S47Keys::Short(K), *A->Label.ToLower()); break;
	case S47Keys::EBind::Swapped:
	{
		const S47Keys::FAction* B = S47Keys::Find(Other);
		Status = B && Other != Action ? FString::Printf(TEXT("%s was %s's. They have changed places."), *S47Keys::Short(K), *B->Label.ToLower())
			: FString::Printf(TEXT("%s: the two keys have changed places."), *A->Label);
		break;
	}
	case S47Keys::EBind::Shared:
	{
		// (the shutter and a jump: the camera decides which it is)
		const S47Keys::FAction* B = S47Keys::Find(Other);
		Status = B ? FString::Printf(TEXT("%s: %s. It is %s's too; the camera decides which."), *A->Label, *S47Keys::Short(K), *B->Label.ToLower())
			: FString::Printf(TEXT("%s: %s."), *A->Label, *S47Keys::Short(K));
		break;
	}
	case S47Keys::EBind::Moved:
	{
		const S47Keys::FAction* B = S47Keys::Find(Other);
		Status = B ? FString::Printf(TEXT("%s was %s's. Give %s another key."), *S47Keys::Short(K), *B->Label.ToLower(), *B->Label.ToLower())
			: FString::Printf(TEXT("%s: %s."), *A->Label, *S47Keys::Short(K));
		break;
	}
	case S47Keys::EBind::Fixed: Status = TEXT("Escape stays the pause's."); break;
	case S47Keys::EBind::Reserved:
		Status = K == EKeys::LeftMouseButton ? TEXT("A click always uses. Choose another key.")
			: K == EKeys::Escape ? TEXT("Escape is kept for the pause and the menus.") : TEXT("That key cannot be used for this. Choose another.");
		break;
	}
	KeysChanged();
}

void SS47Settings::KeysChanged()
{
	if (O->OnKeys) O->OnKeys();
}
