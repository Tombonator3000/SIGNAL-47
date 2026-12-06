// The menus' screens in the approved look (S47Theme): the title (UI.title) and the pause menu
// (UI.pause). Declared in SS47Screens.h with the web version's other screens; the settings are
// SS47Settings and the case menus SS47SaveMenu.
#include "SS47Screens.h"
#include "S47UiSound.h"
#include "S47Bumper.h"

#include "Framework/Application/SlateApplication.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "S47Docs.h"
#include "S47Keys.h"
#include "S47Gamepad.h"
#include "S47Theme.h"
#include "S47Picture.h"
#include "S47InvasionArenas.h"
#include "Styling/CoreStyle.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#include "S47Unlocks.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Tom 1 Dec 2026: «Behold bare nightshift at SARO»: the menus show SIGNAL / 47 and the tag line NIGHT SHIFT AT SARO only;
// s47.ui.MenuSaroLine 1 brings back the SARO line under the logo (s47.ui.TitleSaro still names the window, opening and credits).
static TAutoConsoleVariable<int32> CVarS47MenuSaroLine(TEXT("s47.ui.MenuSaroLine"), 0,
	TEXT("1: the main menus show SARO as a line under the logo; 0 (Tom 1 Dec): only the tag line NIGHT SHIFT AT SARO."), ECVF_Default);
static bool S47MenuSaroLine() { return CVarS47MenuSaroLine.GetValueOnAnyThread() != 0; }

// MENU-V2-20261127 (Tom 27 Nov, TOM-1127-09, his mockup ~/scratch-bm/menu-v2-20261127/tom-mockup.png): a shorter main menu with a natural
// start, INVASION on its own screen, a thin marker in the left column, quiet scanlines over the words, ESC BACK only where it goes back.
static TAutoConsoleVariable<int32> CVarMenuV2(TEXT("s47.ui.MenuV2"), 1, TEXT("Main menu: 1 the shorter V2 menu (Tom 27 Nov: CONTINUE/LOAD CASE only with a save, INVASION on its own screen, DEVELOPER only in development builds, thin marker, the menu's own sky lift), 0 the menu exactly as before. Read as the title is built."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuLogoScale(TEXT("s47.ui.MenuLogoScale"), .85f, TEXT("Main menu V2: the size of SIGNAL / 47 against the old one (Tom 27 Nov: about 15 percent smaller), 0.6..1.3. Read as the title is built."), ECVF_Default);

// LOGO-20261204 (Tom 4 Dec: his new logo on the main menu; white on dark backgrounds, black on light): the menu V2's title is the logo
// picture (/Game/Signal47/UI/Logo, ArtSource/UI/Logo), SIGNAL over 47 with the Tall One in the A; s47.menu.Logo 0 (or the texture
// missing) gives the old SIGNAL / 47 words. The title camera is always night, so the menu takes the white one.
static TAutoConsoleVariable<int32> CVarMenuLogo(TEXT("s47.menu.Logo"), 1, TEXT("Main menu V2: 1 Tom's logo picture (4 Dec) as the title, 0 the old SIGNAL / 47 words. Read as the title is built."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuLogoWidth(TEXT("s47.menu.LogoWidth"), .4f, TEXT("Main menu V2 with s47.menu.Logo 1: the logo's width as a share of a 16:9 screen's width, 0.3..0.55 (its height follows the picture). Read as the title is built."), ECVF_Default);

bool SS47Title::V2()
{
	return CVarMenuV2.GetValueOnGameThread() != 0;
}

bool SS47Title::PlayerBuild()
{
	// the project's line between a development build and a player's: UE_BUILD_SHIPPING (as S47ScriptPlayer::DevAllowed and the tests'
	// #if !UE_BUILD_SHIPPING); Scripts/package-linux.sh packages -clientconfig=Development, so Tom's builds keep DEVELOPER
#if UE_BUILD_SHIPPING
	return true;
#else
	return FParse::Param(FCommandLine::Get(), TEXT("S47PlayerMenu"));
#endif
}

namespace S47MenusLocal
{
	TSharedRef<SWidget> InputHints(const TArray<S47Theme::FHint>& Keyboard, const TArray<S47Theme::FHint>& Controller)
	{
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([] { return S47Gamepad::UsingGamepad() ? EVisibility::Collapsed : EVisibility::Visible; })[S47Theme::KeyHints(Keyboard)]]
			+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([] { return S47Gamepad::UsingGamepad() ? EVisibility::Visible : EVisibility::Collapsed; })[S47Theme::KeyHints(Controller)]];
	}

	void Focus(const TSharedPtr<SWidget>& W)
	{
		if (W.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().SetAllUserFocus(W, EFocusCause::SetDirectly); // (not Navigation: Slate would draw its own focus frame)
	}
}

// ---------- the title (UI.title) ----------

namespace S47MenusLocal
{
	// the logo's words: SIGNAL / 47, the slash in neon; Edge: one of the tape's coloured edges
	TSharedRef<SWidget> Logo(const TOptional<FLinearColor>& Edge, TFunction<float()> NumberAlpha, TFunction<SS47Title::FErase47Sample()> NumberSample)
	{
		const FSlateFontInfo F = S47Theme::Heading(150, 2);
		const FLinearColor Word = Edge.Get(S47Theme::Head()), Slash = Edge.Get(S47Theme::Neon());
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(TEXT("SIGNAL "))).Font(F).ColorAndOpacity(Word)]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(TEXT("/"))).Font(F).ColorAndOpacity(Slash)]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(STextBlock).Text(FText::FromString(TEXT(" 47"))).Font(F)
				.ColorAndOpacity_Lambda([NumberAlpha,Word] { auto C=Word;C.A*=NumberAlpha();return C; })
				.RenderTransform_Lambda([NumberSample]
				{
					const auto S=NumberSample();
					return FSlateRenderTransform(FScale2D(S.Scale.X,S.Scale.Y),FVector2D(S.Offset.X,S.Offset.Y));
				})
			];
	}

	// LOGO-20261204: the logo picture, white (dark backgrounds) or black (light); null until the import has made it
	UTexture2D* LogoTexture(bool bLight)
	{
		static TStrongObjectPtr<UTexture2D> Tex[2];
		static bool bTried[2] = { false, false };
		const int32 I = bLight ? 1 : 0;
		if (!bTried[I])
		{
			bTried[I] = true;
			const TCHAR* Path = bLight ? TEXT("/Game/Signal47/UI/Logo/T_S47Logo_Black.T_S47Logo_Black") : TEXT("/Game/Signal47/UI/Logo/T_S47Logo_White.T_S47Logo_White");
			if (UTexture2D* T = LoadObject<UTexture2D>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet)) Tex[I].Reset(T);
		}
		return Tex[I].Get();
	}

	// the picture's rows: SIGNAL above, 47 below, with an empty band between them at 441..449 of the 685 rows; the split in its middle
	constexpr float LOGO_SPLIT = 445.f / 685.f;

	// one part of the logo (bTop: SIGNAL, else 47) as a brush; the brushes live as long as the game (the texture is held above)
	const FSlateBrush* LogoBrush(bool bLight, bool bTop)
	{
		static FSlateBrush B[2][2];
		UTexture2D* T = LogoTexture(bLight);
		FSlateBrush& R = B[bLight ? 1 : 0][bTop ? 1 : 0];
		if (T && R.GetResourceObject() != T)
		{
			R.SetResourceObject(T);
			R.DrawAs = ESlateBrushDrawType::Image;
			R.Tiling = ESlateBrushTileType::NoTile;
			R.ImageSize = FVector2D(T->GetSurfaceWidth(), T->GetSurfaceHeight() * (bTop ? LOGO_SPLIT : 1.f - LOGO_SPLIT));
			R.SetUVRegion(bTop ? FBox2f(FVector2f(0.f, 0.f), FVector2f(1.f, LOGO_SPLIT)) : FBox2f(FVector2f(0.f, LOGO_SPLIT), FVector2f(1.f, 1.f)));
		}
		return &R;
	}

	// the night's clock on the title: from 23:41:07, in real seconds
	constexpr double TITLE_CLOCK = 23 * 3600 + 41 * 60 + 7;
}

void SS47Title::Construct(const FArguments& InArgs)
{
	S47_USING_THEME
	O = InArgs._Opts;
	bHeld = S47Bumper::Playing();
 PassT=0.f;
	EraseT=O.bErase47 ? FMath::Clamp(O.Erase47InitialTime,0.f,2.7f) : 0.f;
	bEraseStarted=O.bErase47 && EraseT>=1.f;
	// Even a completed seed may retry Done on its first visible tick when the
	// persisted flag could not be written. A persisted bHide47 bypasses callbacks.
	bEraseDone=false;
	// MENU-V2-20261127 (Tom 27 Nov): the shorter menu in its own layout; s47.ui.MenuV2 0 builds the menu below exactly as before
	bV2 = V2();
	if (bV2) { BuildV2(); return; }
	// .menu: Continue (and where it would take you), New game, Load case, Settings, INVASION and its look, Developer, Quit.
	// FREEFORM-ONLY (Tom 16 Nov): Freeform is the base game; NEW GAME is the only way in from the title, there is no Story line.
	// INVASION (the wave shooter) under Settings, a bonus that is open now.
	Items.Add({ TEXT("CONTINUE"), !O.Cont.IsEmpty(), [this] { if (O.OnContinue) O.OnContinue(); } });
	Items.Add({ TEXT("NEW GAME"), O.OnFreeform != nullptr, [this] { if (O.OnFreeform) O.OnFreeform(); } });
	Items.Add({ TEXT("LOAD CASE"), O.bCanLoad, [this] { if (O.OnLoad) O.OnLoad(); } });
	Items.Add({ TEXT("SETTINGS"), true, [this] { if (O.OnSettings) O.OnSettings(); } });
	if (O.OnMidnight) Items.Add({ TEXT("CALICHE NIGHT SHIFT"), true, [this] { O.OnMidnight(); } });
	if (O.OnLastBroadcast) Items.Add({ TEXT("DEAD AIR COUNTY"), true, [this] { O.OnLastBroadcast(); } });
	if (O.OnJoinCounty) Items.Add({ TEXT("JOIN COUNTY DESK"), true, [this] { O.OnJoinCounty(); } });
	InvasionLook = S47Picture::Normalize(O.InvasionLook.IsEmpty() ? FString(TEXT("bodycam")) : O.InvasionLook);
	if (O.OnDevWaves && O.bInvasionLocked) Items.Add({ S47Unlocks::LockedLabel(), false, [] {} }); // INVASION-UNLOCK-20261116
	else if (O.OnDevWaves)
	{
		InvasionSel = Items.Num();
		Items.Add({ TEXT("INVASION"), true, [this] { if (O.OnDevWaves) O.OnDevWaves(); } });
		LookSel = Items.Num();
		Items.Add({ TEXT("LOOK"), true, [this] { CycleLook(1); } });
		ArenaSel = Items.Num();
		Items.Add({ TEXT("ARENA"), true, [] { S47InvasionArenas::Cycle(1); } });
	}
	if (O.OnDev) Items.Add({ TEXT("DEVELOPER"), true, [this] { if (O.OnDev) O.OnDev(); } });
	if (O.OnQuit) { QuitSel = Items.Num(); Items.Add({ TEXT("QUIT"), true, [this] { if (O.OnQuit) O.OnQuit(); } }); }
	BackSel = Items.Num() - 1;
	// INVASION-20261116: the old DEV line for the wave shooter is now INVASION above, in the loop.
	const int32 DevWavesAt = -1;
	// LOOP-R3A-20261116 (critic: DEVELOPER ran into the key hints): with the INVASION lines and DEVELOPER the menu is tighter and starts
	// higher, so that QUIT ends well above the hints at the foot in 16:9 and 21:9 (the layout is in height units, U)
	const bool bTight = Items.Num() > 6;
	DevSel = -1;
	Sel = Items[0].bUsable ? 0 : 1;

	// SAVE-VHS2-20261122: O.Cont may carry a second line (after a newline): the newest tape's label and synopsis
	FString ContMeta = O.Cont, ContTape;
	{ int32 Nl; if (O.Cont.FindChar(TEXT('\n'), Nl)) { ContMeta = O.Cont.Left(Nl); ContTape = O.Cont.Mid(Nl + 1); } }
	TSharedRef<SVerticalBox> Menu = SNew(SVerticalBox);
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		const bool bDevLine = i == DevWavesAt, bLookLine = i == LookSel || i == ArenaSel;
		TAttribute<FString> Meta = i == 0 ? TAttribute<FString>(ContMeta.ToUpper()) : i == InvasionSel ? TAttribute<FString>::CreateLambda([] { return S47InvasionArenas::InvasionMeta(); })
			: i == ArenaSel ? TAttribute<FString>::CreateLambda([] { return S47InvasionArenas::MenuLine(); })
			: bLookLine ? TAttribute<FString>::CreateLambda([this] { return S47Picture::Label(InvasionLook).ToUpper() + TEXT("   \u2039 \u203A"); }) : TAttribute<FString>(FString());
		Menu->AddSlot().AutoHeight().Padding(bLookLine ? 34 * U : 0.f, bDevLine ? 26 * U : 0.f, 0, (bTight ? 2 : 6) * U)
		[
			SNew(SS47MenuItem).Label(Items[i].Label).Px(bDevLine || bLookLine ? (bTight ? 26 : 28) : bTight ? 34 : 42).Spacing(2).Pad(FMargin(15, 4, 18, 4)).bArrow(true)
			.Color(bDevLine ? TOptional<FLinearColor>(Css(0x7f9a86, 0.8f)) : TOptional<FLinearColor>())
			.Meta(Meta)
			.Selected_Lambda([this, i] { return Sel == i && !bHeld; })
			.Usable(Items[i].bUsable)
			.OnHover([this, i] { Sel = i; })
			.OnClick([this, i] { Sel = i; Choose(); })
		];
		// SAVE-VHS2-20261122: the newest tape's label and the first sentence of its synopsis, small, under Continue
		if (i == 0 && !ContTape.IsEmpty())
		{
			const FString Line = ContTape.Len() > 72 ? ContTape.Left(69) + TEXT("...") : ContTape;
			Menu->AddSlot().AutoHeight().Padding(18 * U, 0, 0, (bTight ? 4 : 8) * U)
			[
				SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)
				[
					SNew(STextBlock).Text(FText::FromString(Line)).Font(Term(17, 1)).ColorAndOpacity(Items[0].bUsable ? Css(0x9a927f) : Css(0x5a5648))
				]
			];
		}
	}

	auto MenuVis = [this] { return bHeld ? EVisibility::Collapsed : EVisibility::Visible; };
	auto FadeIn = [this] { return FLinearColor(1, 1, 1, 1.f - FMath::Square(1.f - FMath::Clamp(InT / 0.5f, 0.f, 1.f))); };
	// (line-height .86: Oswald's own line is about 1.48 em, so the words sit higher than the box CSS gives them)
	const float LogoTop = 128 - (150 * 1.482f - 150 * 0.86f) / 2.f;
	// TOM-0112-20261201 (s47.ui.TitleSaro): SARO a line of its own under the logo, its letters 10 below the logo's, the tag line moved down for it
	const FString SaroLine = S47MenuSaroLine() ? S47Theme::TitleSub() : FString();
	const float SubPx = 39.f, SubLetters = 128.f + 129.f + 10.f;
	const float SubTop = SubLetters - (SubPx * 1.482f - SubPx * 0.86f) / 2.f;
	const float TagTopV1 = SaroLine.IsEmpty() ? 128.f + 129.f + 18.f : SubLetters + SubPx * 0.86f + 14.f;
	auto NumberAlpha=[this] { return Number47Opacity(); };
	auto NumberSample=[this]
	{
		auto Sample=SampleErase47(EraseT,O.bCalm);
		Sample.Offset*=S47Theme::U;
		return Sample;
	};

	ChildSlot
	[
		SNew(SOverlay)
		// the tape's display
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(56, 40, 0, 0))[SNew(SS47Osd).Text(FString(TEXT("PLAY"))).bPlay(true)]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Pad(0, 40, 56, 0))[SNew(SS47Osd).Text(FString(TEXT("SP")))]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Pad(0, 0, 56, 70))
		[
			SNew(SS47Osd).Px(30).Text_Lambda([this] { FString D, Clock; return Stamp(S47MenusLocal::TITLE_CLOCK + T).Split(TEXT("  "), &D, &Clock) ? Clock : FString(); }) // D46: Tom: no place or date on the title, only the tape's clock
		]
		// .logo: SIGNAL / 47 with the tape's red and cyan edges, and the line under it
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(118, LogoTop, 0, 0))
		[
			SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
			+ SOverlay::Slot()[SNew(SBox).RenderTransform(FSlateRenderTransform(FVector2f(3 * U, 0)))[S47MenusLocal::Logo(FLinearColor(1.f, 0.06f, 0.045f, 0.35f),NumberAlpha,NumberSample)]]
			+ SOverlay::Slot()[SNew(SBox).RenderTransform(FSlateRenderTransform(FVector2f(-3 * U, 0)))[S47MenusLocal::Logo(FLinearColor(0.06f, 0.52f, 1.f, 0.3f),NumberAlpha,NumberSample)]]
			+ SOverlay::Slot()[S47MenusLocal::Logo(TOptional<FLinearColor>(),NumberAlpha,NumberSample)]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(120, SubTop, 0, 0))
		[
			SNew(STextBlock).Visibility(SaroLine.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible).Text(FText::FromString(SaroLine)).Font(Heading(SubPx, 16)).ColorAndOpacity(Head())
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(118, TagTopV1, 0, 0))
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("NIGHT SHIFT AT SARO."))).Font(Term(30, 3)).ColorAndOpacity(Amber())
		]
		// .menu (BUMPER-20261117: no "press any key" gate any more; the menu comes in once the start tape is over)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(104, bTight ? 360 : 418, 0, 0))
		[
			SNew(SBox).WidthOverride(560 * U)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0).Visibility_Lambda(MenuVis).ColorAndOpacity_Lambda(FadeIn)
				[
					Menu
				]
			]
		]
		// PT159-INPUT-20261121 (playtest of 0.9.159: two Up presses from NEW GAME wrapped onto QUIT, and Enter quit at once): QUIT asks
		// first, beside the menu, with NO chosen; up, down, left, right and Tab choose, Enter or A answers, Esc or B is NO
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(700, bTight ? 360 : 418, 0, 0))
		[
			SNew(SBox).WidthOverride(460 * U).Visibility_Lambda([this] { return bAskQuit && !bHeld ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderImage(Box(Night(0.92f), Amber(), 1.f)).Padding(Pad(26, 20, 26, 18))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12 * U)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("QUIT TO DESKTOP?"))).Font(Term(34, 3)).ColorAndOpacity(Amber())
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4 * U)
					[
						SNew(SS47MenuItem).Label(TEXT("NO")).Px(34).Spacing(2).Pad(FMargin(15, 4, 18, 4)).bArrow(true)
						.Selected_Lambda([this] { return !bQuitYes; })
						.OnHover([this] { bQuitYes = false; })
						.OnClick([this] { AnswerQuit(false); })
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SS47MenuItem).Label(TEXT("YES")).Px(34).Spacing(2).Pad(FMargin(15, 4, 18, 4)).bArrow(true)
						.Selected_Lambda([this] { return bQuitYes; })
						.OnHover([this] { bQuitYes = true; })
						.OnClick([this] { AnswerQuit(true); })
					]
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(Pad(122, 0, 0, 26))
		[
			SNew(SBox).Visibility_Lambda(MenuVis)
			[
				S47MenusLocal::InputHints(
					{ { TEXT("UP DOWN"), TEXT("SELECT"), nullptr }, { TEXT("ENTER"), TEXT("CONFIRM"), [this] { Choose(); } }, { TEXT("ESC"), TEXT("BACK"), [this] { Sel = BackSel; } } },
					{ { TEXT("D-PAD"), TEXT("SELECT"), nullptr }, { TEXT("A"), TEXT("CONFIRM"), [this] { Choose(); } } }) // UI-TV-20261115: B does nothing here
			]
		]
		// INVASION-EXTRAS-20261116: the chosen arena's top ten, beside the menu while INVASION, its LOOK or its ARENA line is chosen
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Pad(0, 418, 96, 0))
		[
			SNew(STextBlock).Text_Lambda([] { return FText::FromString(S47InvasionArenas::TopText(S47InvasionArenas::Chosen())); }).Font(Term(22, 1)).ColorAndOpacity(Paper(0.82f))
			.Visibility_Lambda([this] { return !bHeld && InvasionSel >= 0 && (Sel == InvasionSel || Sel == LookSel || Sel == ArenaSel) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Pad(0, 0, 40, 28))
		[
			SNew(STextBlock).Text(FText::FromString(O.Version)).Font(Term(24, 1)).ColorAndOpacity(Css(0x9a927f)) // D46: the build is readable
		]
		+ SOverlay::Slot()[Scanlines()]
	];
}

// ---------- MENU-V2-20261127: the title as Tom drew it ----------

void SS47Title::BuildV2()
{
	S47_USING_THEME
	// (1) a natural start: CONTINUE and LOAD CASE only once there is a save; INVASION above SETTINGS, the game's choices together;
	// (2) INVASION one line, its LOOK, ARENA, top ten and «Nothing is saved» on its own screen; DEVELOPER last, development builds only
	if (!O.Cont.IsEmpty()) { ContSel = Items.Num(); Items.Add({ TEXT("CONTINUE"), true, [this] { if (O.OnContinue) O.OnContinue(); } }); }
	NewSel = Items.Num();
	Items.Add({ TEXT("NEW GAME"), O.OnFreeform != nullptr, [this] { if (O.OnFreeform) O.OnFreeform(); } });
	if (O.bCanLoad) Items.Add({ TEXT("LOAD CASE"), true, [this] { if (O.OnLoad) O.OnLoad(); } });
	if (O.OnMidnight) Items.Add({ TEXT("CALICHE NIGHT SHIFT"), true, [this] { O.OnMidnight(); } });
	if (O.OnLastBroadcast) Items.Add({ TEXT("DEAD AIR COUNTY"), true, [this] { O.OnLastBroadcast(); } });
	if (O.OnJoinCounty) Items.Add({ TEXT("JOIN COUNTY DESK"), true, [this] { O.OnJoinCounty(); } });
	InvasionLook = S47Picture::Normalize(O.InvasionLook.IsEmpty() ? FString(TEXT("bodycam")) : O.InvasionLook);
	if (O.OnDevWaves && O.bInvasionLocked) Items.Add({ S47Unlocks::LockedLabel(), false, [] {} });
	else if (O.OnDevWaves)
	{
		InvasionSel = Items.Num();
		Items.Add({ TEXT("INVASION"), true, [this] { OpenInvasionPage(true); } });
		InvStartSel = InvItems.Num(); InvItems.Add({ TEXT("START"), true, [this] { if (O.OnDevWaves) O.OnDevWaves(); } });
		InvLookSel = InvItems.Num(); InvItems.Add({ TEXT("LOOK"), true, [this] { CycleLook(1); } });
		InvArenaSel = InvItems.Num(); InvItems.Add({ TEXT("ARENA"), true, [] { S47InvasionArenas::Cycle(1); } });
	}
	Items.Add({ TEXT("SETTINGS"), true, [this] { if (O.OnSettings) O.OnSettings(); } });
	if (O.OnQuit) { QuitSel = Items.Num(); Items.Add({ TEXT("QUIT"), true, [this] { if (O.OnQuit) O.OnQuit(); } }); }
	const int32 DevLine = O.OnDev && !PlayerBuild() ? Items.Num() : -1;
	if (DevLine >= 0) Items.Add({ TEXT("DEVELOPER"), true, [this] { if (O.OnDev) O.OnDev(); } });
	BackSel = QuitSel >= 0 ? QuitSel : Items.Num() - 1;
	DevSel = -1; // (DEVELOPER is an ordinary last line here: the pad reaches it)
	Sel = ContSel >= 0 ? ContSel : NewSel;
	if (!Items[Sel].bUsable) { for (int32 J = 0; J < Items.Num(); ++J) if (Items[J].bUsable) { Sel = J; break; } }

	// the layout in the mockup's units (S47Theme::U each): one left edge for the logo, the tagline, the menu's rule and the keys
	constexpr float Left = 76.f;
	const bool bTight = Items.Num() > 5;
	const bool bFullMenu = Items.Num() > 7;
	const float RowPx = bFullMenu ? 30.f : bTight ? 36.f : 40.f, MenuTopWords = bTight ? 318.f : 346.f;
	// LOGO-20261204: Tom's logo picture (white: the title camera is night) when s47.menu.Logo is 1 and the import has made it
	UTexture2D* const LogoTex = CVarMenuLogo.GetValueOnGameThread() != 0 ? S47MenusLocal::LogoTexture(false) : nullptr;
	const FMargin RowPad(52, bFullMenu ? 3 : 5, 18, bFullMenu ? 3 : 5); // (the rule at 0, the triangle at 20..33, the words from 55)

	FString ContMeta = O.Cont, ContTape;
	{ int32 Nl; if (O.Cont.FindChar(TEXT('\n'), Nl)) { ContMeta = O.Cont.Left(Nl); ContTape = O.Cont.Mid(Nl + 1); } }
	TSharedRef<SVerticalBox> Menu = SNew(SVerticalBox);
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		const bool bDev = i == DevLine;
		Menu->AddSlot().AutoHeight().Padding(0, bDev ? (bFullMenu ? 8.f : 18.f) * U : 0.f, 0, (bTight ? 4 : 9) * U)
		[
			SNew(SS47MenuItem).Label(Items[i].Label).Px(bDev ? RowPx * 0.7f : RowPx).MetaPx(20).Spacing(4).Pad(RowPad).bSlim(true)
			.Color(bDev ? TOptional<FLinearColor>(Css(0x7f9a86, 0.75f)) : TOptional<FLinearColor>(Paper(0.86f)))
			.Meta(i == ContSel ? TAttribute<FString>(ContMeta.ToUpper()) : TAttribute<FString>(FString()))
			.Selected_Lambda([this, i] { return Sel == i && !bHeld; })
			.Usable(Items[i].bUsable)
			.OnHover([this, i] { Sel = i; })
			.OnClick([this, i] { Sel = i; Choose(); })
		];
		if (i == ContSel && !ContTape.IsEmpty())
		{
			const FString Line = ContTape.Len() > 72 ? ContTape.Left(69) + TEXT("...") : ContTape;
			Menu->AddSlot().AutoHeight().Padding((RowPad.Left + 3) * U, 0, 0, (bTight ? 6 : 10) * U)
			[
				SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(STextBlock).Text(FText::FromString(Line)).Font(Term(17, 1)).ColorAndOpacity(Css(0x9a927f))]
			];
		}
	}

	// INVASION's own screen, where the root menu was: its name, the night and «nothing is saved», START, LOOK and ARENA
	TSharedRef<SVerticalBox> Inv = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding((RowPad.Left + 3) * U, 0, 0, 2 * U)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("INVASION"))).Font(Term(44, 4)).ColorAndOpacity(Head())
		]
		+ SVerticalBox::Slot().AutoHeight().Padding((RowPad.Left + 3) * U, 0, 0, 22 * U)
		[
			SNew(STextBlock).Text_Lambda([] { return FText::FromString(S47InvasionArenas::InvasionMeta()); }).Font(Term(22, 2)).ColorAndOpacity(Css(0xcfc6b0, 0.8f))
		];
	for (int32 i = 0; i < InvItems.Num(); ++i)
	{
		TAttribute<FString> Meta = i == InvLookSel ? TAttribute<FString>::CreateLambda([this] { return S47Picture::Label(InvasionLook).ToUpper() + TEXT("   ‹ ›"); })
			: i == InvArenaSel ? TAttribute<FString>::CreateLambda([] { return S47InvasionArenas::MenuLine(); }) : TAttribute<FString>(FString());
		Inv->AddSlot().AutoHeight().Padding(0, 0, 0, 9 * U)
		[
			SNew(SS47MenuItem).Label(InvItems[i].Label).Px(i == InvStartSel ? 40.f : 34.f).MetaPx(20).Spacing(4).Pad(RowPad).bSlim(true)
			.Color(TOptional<FLinearColor>(Paper(0.86f)))
			.Meta(Meta)
			.Selected_Lambda([this, i] { return InvSel == i && !bHeld; })
			.OnHover([this, i] { InvSel = i; })
			.OnClick([this, i] { InvSel = i; ChooseInv(); })
		];
	}

	auto RootVis = [this] { return bHeld || bInvPage ? EVisibility::Collapsed : EVisibility::Visible; };
	auto PageVis = [this] { return !bHeld && bInvPage ? EVisibility::Visible : EVisibility::Collapsed; };
	auto FadeIn = [this] { return FLinearColor(1, 1, 1, 1.f - FMath::Square(1.f - FMath::Clamp(InT / 0.5f, 0.f, 1.f))); };
	// SIGNAL / 47 about 15 % smaller (s47.ui.MenuLogoScale), on the menu's left edge; its red slash kept, the tape's edges only a trace
	const float LogoPx = 150.f * FMath::Clamp(CVarMenuLogoScale.GetValueOnGameThread(), 0.6f, 1.3f);
	const float LogoTop = 116.f - (LogoPx * 1.482f - LogoPx * 0.86f) / 2.f;
	// TOM-0112-20261201 (s47.ui.TitleSaro): SARO a line of its own under the logo (its letters 10 below the logo's, the box set higher
	// as the logo's is), and the tag line moved down for it; with the switch 0 the old places
	const FString SaroLine = S47MenuSaroLine() ? S47Theme::TitleSub() : FString();
	// Measure the actual rows, including the optional save metadata and developer entry.
	// Keep the bottom 96 design units for hints and fit the artwork to the remaining header.
	constexpr float FrameWidth = 1600.f, FrameHeight = 900.f, FooterSpace = 96.f, PicTop = 100.f;
	Menu->SlatePrepass(1.f);
	Inv->SlatePrepass(1.f);
	const float RowsHeight = FMath::Max(Menu->GetDesiredSize().Y, Inv->GetDesiredSize().Y) / U;
	const float MenuLimit = FrameHeight - FooterSpace - RowsHeight;
	const float SubPx = LogoPx * .26f;
	const float TagGap = SaroLine.IsEmpty() ? 16.f : 24.f + SubPx * .86f;
	const float MenuGap = bTight ? 50.f : 66.f;
	const float PictureAspect = LogoTex ? LogoTex->GetSurfaceWidth() / FMath::Max(1.f, LogoTex->GetSurfaceHeight()) : 1.f;
	const float DesiredWidth = FrameWidth * FMath::Clamp(CVarMenuLogoWidth.GetValueOnGameThread(), .3f, .55f);
	const float PicH = FMath::Min(DesiredWidth / PictureAspect, FMath::Max(36.f, MenuLimit - PicTop - TagGap - MenuGap));
	const float PicW = PicH * PictureAspect;
	const float TitleBottom = LogoTex ? PicTop + PicH - 2.f : 116.f + LogoPx * .86f;
	const float SubLetters = TitleBottom + 10.f;
	const float SubTop = SubLetters - (SubPx * 1.482f - SubPx * 0.86f) / 2.f;
	const float TagTop = SaroLine.IsEmpty() ? TitleBottom + 16.f : SubLetters + SubPx * 0.86f + 14.f;
	const float MenuTop = LogoTex ? TagTop + MenuGap : MenuTopWords;
	auto NumberAlpha = [this] { return Number47Opacity(); };
	auto NumberSample = [this] { auto Sample = SampleErase47(EraseT, O.bCalm); Sample.Offset *= S47Theme::U; return Sample; };
	auto LogoV2 = [&](const TOptional<FLinearColor>& Edge) -> TSharedRef<SWidget>
	{
		const FSlateFontInfo F = Heading(LogoPx, 2);
		const FLinearColor Word = Edge.Get(Head()), Slash = Edge.Get(Neon());
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(TEXT("SIGNAL "))).Font(F).ColorAndOpacity(Word)]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(TEXT("/"))).Font(F).ColorAndOpacity(Slash)]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(STextBlock).Text(FText::FromString(TEXT(" 47"))).Font(F)
				.ColorAndOpacity_Lambda([NumberAlpha, Word] { auto C = Word; C.A *= NumberAlpha(); return C; })
				.RenderTransform_Lambda([NumberSample] { const auto S = NumberSample(); return FSlateRenderTransform(FScale2D(S.Scale.X, S.Scale.Y), FVector2D(S.Offset.X, S.Offset.Y)); })
			];
	};
	// LOGO-20261204: the picture in two parts, SIGNAL and the 47 under it, so the 47 still fades and slips as the words' did (Erase47)
	auto PicV2 = [&](const FLinearColor& Tint) -> TSharedRef<SWidget>
	{
		const float TopH = PicH * S47MenusLocal::LOGO_SPLIT, NumH = PicH - TopH;
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).WidthOverride(PicW * U).HeightOverride(TopH * U)[SNew(SImage).Image(S47MenusLocal::LogoBrush(false, true)).ColorAndOpacity(Tint)]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).WidthOverride(PicW * U).HeightOverride(NumH * U)
				[
					SNew(SImage).Image(S47MenusLocal::LogoBrush(false, false))
					.ColorAndOpacity_Lambda([NumberAlpha, Tint] { auto C = Tint; C.A *= NumberAlpha(); return FSlateColor(C); })
					.RenderTransform_Lambda([NumberSample] { const auto S = NumberSample(); return FSlateRenderTransform(FScale2D(S.Scale.X, S.Scale.Y), FVector2D(S.Offset.X, S.Offset.Y)); })
				]
			];
	};
	auto TitleV2 = [&](const TOptional<FLinearColor>& Edge) -> TSharedRef<SWidget>
	{
		return LogoTex ? PicV2(Edge.Get(FLinearColor::White)) : LogoV2(Edge);
	};
	// the keys: on the root no ESC BACK (there is nothing to go back to); on INVASION's screen ESC (B) goes back
	const TSharedRef<SWidget> RootKeys = S47MenusLocal::InputHints(
		{ { TEXT("UP DOWN"), TEXT("SELECT"), nullptr }, { TEXT("ENTER"), TEXT("CONFIRM"), [this] { Choose(); } } },
		{ { TEXT("D-PAD"), TEXT("SELECT"), nullptr }, { TEXT("A"), TEXT("CONFIRM"), [this] { Choose(); } } });
	const TSharedRef<SWidget> PageKeys = S47MenusLocal::InputHints(
		{ { TEXT("UP DOWN"), TEXT("SELECT"), nullptr }, { TEXT("LEFT RIGHT"), TEXT("CHANGE"), nullptr }, { TEXT("ENTER"), TEXT("CONFIRM"), [this] { ChooseInv(); } }, { TEXT("ESC"), TEXT("BACK"), [this] { OpenInvasionPage(false); } } },
		{ { TEXT("D-PAD"), TEXT("SELECT"), nullptr }, { TEXT("A"), TEXT("CONFIRM"), [this] { ChooseInv(); } }, { TEXT("B"), TEXT("BACK"), [this] { OpenInvasionPage(false); } } });

	ChildSlot
	[
		SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
		[SNew(SBox).WidthOverride(FrameWidth * U).HeightOverride(FrameHeight * U)
		[SNew(SOverlay)
		// the tape's display keeps its colour edges (Tom: «Behold fargeforskyvningen på PLAY, SP og tidskoden»)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(56, 40, 0, 0))[SNew(SS47Osd).Text(FString(TEXT("PLAY"))).bPlay(true)]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Pad(0, 40, 56, 0))[SNew(SS47Osd).Text(FString(TEXT("SP")))]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Pad(0, 0, 56, 70))
		[
			SNew(SS47Osd).Px(30).Text_Lambda([this] { FString D, Clock; return Stamp(S47MenusLocal::TITLE_CLOCK + T).Split(TEXT("  "), &D, &Clock) ? Clock : FString(); })
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(Left, LogoTex ? PicTop : LogoTop, 0, 0))
		[
			SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
			+ SOverlay::Slot()[SNew(SBox).RenderTransform(FSlateRenderTransform(FVector2f(1.5f * U, 0)))[TitleV2(FLinearColor(1.f, 0.06f, 0.045f, 0.14f))]]
			+ SOverlay::Slot()[SNew(SBox).RenderTransform(FSlateRenderTransform(FVector2f(-1.5f * U, 0)))[TitleV2(FLinearColor(0.06f, 0.52f, 1.f, 0.12f))]]
			+ SOverlay::Slot()[TitleV2(TOptional<FLinearColor>())]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(Left + 2.f, SubTop, 0, 0))
		[
			SNew(STextBlock).Visibility(SaroLine.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible).Text(FText::FromString(SaroLine)).Font(Heading(SubPx, 14)).ColorAndOpacity(Head())
		]
		// NIGHT SHIFT AT SARO in a muted cream, spaced out (orange is for the chosen line alone)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(Left + 2.f, TagTop, 0, 0))
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("NIGHT SHIFT AT SARO"))).Font(Term(26, 13)).ColorAndOpacity(Css(0xd9d1bd, 0.78f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill).Padding(Pad(Left, MenuTop, 0, FooterSpace))
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left).VAlign(VAlign_Top)
			[SNew(SBox).WidthOverride(585 * U)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0).ColorAndOpacity_Lambda(FadeIn)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda(RootVis)[Menu]]
					+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda(PageVis)[Inv]]
				]
			]]
		]
		// QUIT asks first, beside the menu, NO chosen (PT159-INPUT-20261121)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Pad(690, MenuTop, 0, 0))
		[
			SNew(SBox).WidthOverride(460 * U).Visibility_Lambda([this] { return bAskQuit && !bHeld ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderImage(Box(Night(0.92f), Amber(), 1.f)).Padding(Pad(26, 20, 26, 18))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12 * U)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("QUIT TO DESKTOP?"))).Font(Term(34, 3)).ColorAndOpacity(Amber())
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4 * U)
					[
						SNew(SS47MenuItem).Label(TEXT("NO")).Px(34).Spacing(2).Pad(FMargin(44, 4, 18, 4)).bSlim(true)
						.Selected_Lambda([this] { return !bQuitYes; })
						.OnHover([this] { bQuitYes = false; })
						.OnClick([this] { AnswerQuit(false); })
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SS47MenuItem).Label(TEXT("YES")).Px(34).Spacing(2).Pad(FMargin(44, 4, 18, 4)).bSlim(true)
						.Selected_Lambda([this] { return bQuitYes; })
						.OnHover([this] { bQuitYes = true; })
						.OnClick([this] { AnswerQuit(true); })
					]
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(Pad(Left - 4.f, 0, 0, 34))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda(RootVis)[RootKeys]]
			+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda(PageVis)[PageKeys]]
		]
		// the chosen arena's top ten, on INVASION's own screen
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Pad(0, MenuTop, 96, 0))
		[
			SNew(STextBlock).Text_Lambda([] { return FText::FromString(S47InvasionArenas::TopText(S47InvasionArenas::Chosen())); }).Font(Term(22, 1)).ColorAndOpacity(Paper(0.86f))
			.Visibility_Lambda([this] { return !bHeld && bInvPage ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Pad(0, 0, 40, 28))
		[
			SNew(STextBlock).Text(FText::FromString(O.Version)).Font(Term(22, 1)).ColorAndOpacity(Css(0x9a927f))
		]
		// (3) the tape's lines quieter over the words: the left column and the foot get faint lines without tears, the picture the rest
		+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(640 * U)[Scanlines(0.07f, false)]]
		+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(Pad(640, 0, 0, 0))[SNew(SBox).HeightOverride(110 * U)[Scanlines(0.07f, false)]]
		+ SOverlay::Slot().Padding(Pad(640, 0, 0, 110))[Scanlines(0.15f, false)]
		]]
	];
}

void SS47Title::OpenInvasionPage(bool bOpen)
{
	if (!bV2 || InvItems.IsEmpty() || bInvPage == bOpen) return;
	bInvPage = bOpen;
	bAskQuit = false;
	if (bOpen) InvSel = FMath::Max(0, InvStartSel);
	else if (InvasionSel >= 0) Sel = InvasionSel;
	S47UiSound::Play(nullptr, bOpen ? S47UiSound::EKind::MenuOk : S47UiSound::EKind::MenuMove);
}

void SS47Title::MoveInv(int32 Dir)
{
	if (InvItems.IsEmpty() || Dir == 0) return;
	InvSel = FMath::Clamp(InvSel + Dir, 0, InvItems.Num() - 1); // (stops at the ends, as the root does)
}

void SS47Title::ChooseInv()
{
	if (bHeld || !bInvPage || !InvItems.IsValidIndex(InvSel) || !InvItems[InvSel].bUsable) return;
	const TFunction<void()> Fn = InvItems[InvSel].Fn; // (a copy: START takes the title away)
	if (Fn) Fn();
}

FReply SS47Title::InvKeyDown(const FKey& K, bool bRepeat)
{
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up) { MoveInv(-1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down) { MoveInv(1); return FReply::Handled(); }
	const bool bLeft = K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left, bRight = K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right;
	if (bLeft || bRight)
	{
		if (InvSel == InvLookSel) CycleLook(bLeft ? -1 : 1);
		else if (InvSel == InvArenaSel) S47InvasionArenas::Cycle(bLeft ? -1 : 1);
		return FReply::Handled();
	}
	if ((K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) && !bRepeat) { ChooseInv(); return FReply::Handled(); }
	if ((K == EKeys::Escape || K == EKeys::BackSpace || K == EKeys::Gamepad_FaceButton_Right) && !bRepeat) { OpenInvasionPage(false); return FReply::Handled(); }
	return FReply::Handled();
}

SS47Title::FJolt SS47Title::SampleJolt(float Seconds)
{
	// once in 43 s, from 21 s in, for under a quarter of a second: a few torn rows somewhere in the picture's middle band
	FJolt J;
	if (!FMath::IsFinite(Seconds) || Seconds < 21.f) return J;
	const float Since = Seconds - 21.f, Phase = FMath::Fmod(Since, 43.f);
	if (Phase >= .22f) return J;
	const int32 Cycle = FMath::FloorToInt32(Since / 43.f);
	const uint32 N = uint32(Cycle * 2654435761u + 97u);
	J.bOn = true;
	J.Y = .30f + float(N % 1000u) / 1000.f * .5f;
	J.K = FMath::Sin(Phase / .22f * PI);
	J.Frame = FMath::FloorToInt32(Phase * 30.f);
	return J;
}

SS47Title::FErase47Sample SS47Title::SampleErase47(float Seconds, bool bCalm)
{
 FErase47Sample S;
 if(Seconds<1.f)return S;
 if(Seconds>=2.5f){S.Opacity=0;return S;}
 const float P=(Seconds-1.f)/1.5f;
 if(bCalm){S.Opacity=1.f-FMath::SmoothStep(0.f,1.f,P);return S;}
 // Uneven tape damage, confined to the two digits. No full-screen flashes.
 const float Shift[]={0,5,-3,0,12,-7,2,-14,4,0,-5,16,-2,7,-11,0,4};
 const float Alpha[]={1,.72f,.92f,.5f,.82f,.34f,.76f,.46f,.9f,.58f,.7f,.27f,.6f,.4f,.56f,.3f,.48f};
 const int32 I=FMath::Clamp(FMath::FloorToInt((Seconds-1.f)*11.3f),0,16);
 const float Envelope=FMath::SmoothStep(0.f,.24f,P);
 S.Opacity=FMath::Lerp(1.f,Alpha[I],Envelope)*(1.f-FMath::SmoothStep(.7f,1.f,P));
 S.Offset=FVector2f(Shift[I]*Envelope,((I%3)-1)*2.f*Envelope);
 S.Scale=FVector2f(1.f+FMath::Abs(Shift[I])*.018f*Envelope,1.f-(I%4)*.045f*Envelope);
 return S;
}

float SS47Title::Number47Opacity() const
{
 return O.bHide47 || bEraseDone ? 0.f : O.bErase47 ? SampleErase47(EraseT,O.bCalm).Opacity : 1.f;
}

// A distant lit object crossing the menu sky, not a world-space craft or story encounter.
SS47Title::FTitlePassSample SS47Title::SampleTitlePass(float Seconds)
{
 FTitlePassSample S;
 if(!FMath::IsFinite(Seconds) || Seconds<8.f)return S;
 const float Phase=FMath::Fmod(Seconds-8.f,35.f);
 if(Phase>=5.f)return S;
 const float P=Phase/5.f;
 S.Opacity=.9f*FMath::SmoothStep(0.f,.2f,P)*(1.f-FMath::SmoothStep(.8f,1.f,P));
 S.bVisible=S.Opacity>0.f;
 S.Position=FVector2f(FMath::Lerp(.96f,.64f,P),.19f-.035f*FMath::Sin(P*PI));
 return S;
}

void SS47Title::Tick(const FGeometry& G, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(G, InCurrentTime, InDeltaTime);
	T += InDeltaTime;
	InT += InDeltaTime;
	// BUMPER-20261117: held behind the start tape; when it is over the menu fades in and takes the keys
	if (bHeld && !S47Bumper::Playing()) { bHeld = false; InT = 0.f; FocusMenu(); }
	// MENU-V2-20261127: the rare tracking catch in the picture repaints only while it runs
	if (bV2 && !bHeld)
	{
		const bool bWas = SampleJolt(JoltT).bOn;
		JoltT += FMath::Clamp(InDeltaTime, 0.f, .1f);
		if (bWas || SampleJolt(JoltT).bOn) Invalidate(EInvalidateWidgetReason::Paint);
	}
 if(!bHeld && GetVisibility().IsVisible() && FSlateApplication::IsInitialized())
 {
  auto& App=FSlateApplication::Get();const auto Window=App.FindWidgetWindow(SharedThis(this));
  if(App.IsActive() && Window.IsValid() && !Window->IsWindowMinimized())
  {
   const bool WasVisible=SampleTitlePass(PassT).bVisible;
   PassT+=FMath::Clamp(InDeltaTime,0.f,.1f);
   // Custom OnPaint geometry must invalidate Slate's otherwise-static title cache.
   if(WasVisible || SampleTitlePass(PassT).bVisible)Invalidate(EInvalidateWidgetReason::Paint);
  }
 }
	if(O.bErase47 && !O.bHide47 && !bEraseDone && !bHeld && GetVisibility().IsVisible() && FSlateApplication::IsInitialized())
	{
		auto& App=FSlateApplication::Get(); const auto Window=App.FindWidgetWindow(SharedThis(this));
		if(App.IsActive() && Window.IsValid() && !Window->IsWindowMinimized())
		{
			// Presentation time only: hidden menus, inactive/minimized apps and a
			// slow frame cannot consume the entire one-time signal loss offscreen.
			EraseT=FMath::Min(2.7f,EraseT+FMath::Clamp(InDeltaTime,0.f,.1f));
			if(!bEraseStarted && EraseT>=1.f){bEraseStarted=true;if(O.OnErase47Start)O.OnErase47Start();}
			if(!bEraseDone && EraseT>=2.7f){bEraseDone=true;if(O.OnErase47Done)O.OnErase47Done();}
		}
	}
	// (focus() as the title is shown: Slate can only focus a widget that is on the screen)
	if (bFocusPending) { bFocusPending = false; FocusMenu(); }
}

int32 SS47Title::OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	S47_USING_THEME
	// .shade: linear-gradient(90deg, rgba(5,7,13,.94) 0%, .82 34%, .35 58%, 0 75%) and from the foot, .85 to 0 at 30%; .vig
	const FVector2f S = FVector2f(G.GetLocalSize());
	if (bV2)
	{
		// MENU-V2-20261127 (Tom: «Behold mørket bak menyen», and SARO the subject): the dark kept behind the left column, ending sooner so
		// the dishes and the lit SARO sign on the right are clear; the foot lighter so the road's lamps lead in
		Gradient(Out, Layer, G, FVector2f::ZeroVector, S, { { 0.f, Night(0.93f) }, { 0.27f, Night(0.80f) }, { 0.43f, Night(0.32f) }, { 0.57f, Night(0.f) }, { 1.f, Night(0.f) } }, true);
		Gradient(Out, Layer, G, FVector2f::ZeroVector, S, { { 0.f, Night(0.f) }, { 0.8f, Night(0.f) }, { 1.f, Night(0.6f) } }, false);
		Vignette(Out, Layer, G, 0.66f);
		// a rare small tracking catch in the picture, right of the words (none with calm flashes or a still tape)
		const FJolt J = SampleJolt(JoltT);
		if (J.bOn && !O.bCalm && S47Theme::TapeMoves())
		{
			const float X0 = S.X * .46f, Y0 = J.Y * S.Y, Row = FMath::Max(1.f, S.Y / 540.f);
			Fill(Out, Layer, G, FVector2f(X0, Y0 - 3.f * Row), FVector2f(S.X - X0, 7.f * Row), Night(.22f * J.K));
			for (int32 I = 0; I < 4; ++I)
			{
				const float Shift = FMath::Sin(float(J.Frame * 5 + I * 11)) * 9.f * Row * J.K;
				const float Y = Y0 + (I - 1.5f) * 2.f * Row;
				Fill(Out, Layer, G, FVector2f(X0 + FMath::Max(0.f, Shift), Y), FVector2f(S.X - X0 - FMath::Abs(Shift), Row), Css(0xbdb7a6, .10f * J.K));
				Fill(Out, Layer, G, FVector2f(X0 + S.X * .05f + Shift, Y + Row), FVector2f((S.X - X0) * .7f, Row), Css(I % 2 ? 0x7eb7bc : 0xc38b69, .07f * J.K));
			}
		}
	}
	else
	{
	Gradient(Out, Layer, G, FVector2f::ZeroVector, S, { { 0.f, Night(0.94f) }, { 0.34f, Night(0.82f) }, { 0.58f, Night(0.35f) }, { 0.75f, Night(0.f) }, { 1.f, Night(0.f) } }, true);
	Gradient(Out, Layer, G, FVector2f::ZeroVector, S, { { 0.f, Night(0.f) }, { 0.7f, Night(0.f) }, { 1.f, Night(0.85f) } }, false);
	Vignette(Out, Layer, G, 0.6f);
	}
 const auto Pass=SampleTitlePass(PassT);
 if(Pass.bVisible)
 {
  // One lit object, clearly larger than any star: a soft glow and a white core, no craft shape.
  // A brush radius larger than the box draws a diamond, or nothing at the size of a star (Tom, 6 November).
  const FVector2f At(Pass.Position.X*S.X,Pass.Position.Y*S.Y);
  const float Scale=FMath::Clamp(S.X/1920.f,.65f,1.5f);
  static TMap<int32,TUniquePtr<FSlateRoundedBoxBrush>> Discs;
  const auto Dot=[&](float Radius,float Alpha,const FLinearColor& C)
  {
   const float R=FMath::Max(1.f,FMath::RoundToFloat(Radius*Scale*2.f)*.5f);
   TUniquePtr<FSlateRoundedBoxBrush>& Disc=Discs.FindOrAdd(FMath::RoundToInt32(R*2.f));
   if(!Disc)Disc=MakeUnique<FSlateRoundedBoxBrush>(FLinearColor::White,R);
   FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(FVector2f(2*R,2*R),FSlateLayoutTransform(At-FVector2f(R,R))),Disc.Get(),ESlateDrawEffect::None,C.CopyWithNewOpacity(Pass.Opacity*Alpha));
  };
  // Many faint discs add up to a falloff without a visible edge.
  for(int32 I=0;I<14;++I)Dot(FMath::Lerp(22.f,3.5f,FMath::Sqrt(I/13.f)),.04f,FLinearColor(1.f,.86f,.68f));
  Dot(3.5f,.8f,FLinearColor(1.f,.93f,.82f));Dot(2.5f,1.f,FLinearColor::White);
 }
	return SCompoundWidget::OnPaint(Args, G, Cull, Out, Layer + 1, Style, bParentEnabled);
}

void SS47Title::Move(int32 Dir)
{
	// UI-TV-20261115: the DEV line (last) is outside the loop; from it, up is QUIT and down the first line
	// PT159-INPUT-20261121 (playtest of 0.9.159): up and down stop at the first and the last usable line. They wrapped: from NEW GAME
	// with no CONTINUE, Up went past the grey CONTINUE round to QUIT, and Enter there quit the game.
	const int32 N = DevSel >= 0 ? DevSel : Items.Num();
	if (N <= 0 || Dir == 0) return;
	const int32 From = Sel >= N ? (Dir > 0 ? -1 : N) : Sel;
	for (int32 J = From + Dir; J >= 0 && J < N; J += Dir)
		if (Items[J].bUsable) { Sel = J; return; }
}

void SS47Title::CycleLook(int32 Dir)
{
	const TArray<FString>& Ids = S47Picture::Ids();
	if (Ids.IsEmpty()) return;
	const int32 At = FMath::Max(0, Ids.IndexOfByKey(InvasionLook));
	InvasionLook = Ids[((At + Dir) % Ids.Num() + Ids.Num()) % Ids.Num()];
	if (O.OnInvasionLook) O.OnInvasionLook(InvasionLook);
}

void SS47Title::Choose()
{
	if (bHeld) return;
	if (bInvPage) { ChooseInv(); return; } // MENU-V2-20261127
	if (bAskQuit) { AnswerQuit(false); return; } // (a click on another line puts the question away)
	if (!Items.IsValidIndex(Sel) || !Items[Sel].bUsable) return;
	// PT159-INPUT-20261121: QUIT asks first, NO chosen
	if (Sel == QuitSel) { bAskQuit = true; bQuitYes = false; return; }
	// (a copy: choosing may take the title away)
	const TFunction<void()> Fn = Items[Sel].Fn;
	if (Fn) Fn();
}

void SS47Title::AnswerQuit(bool bYes)
{
	if (!bAskQuit) return;
	bAskQuit = false;
	bQuitYes = false;
	if (!bYes || !Items.IsValidIndex(QuitSel)) return;
	// (a copy: quitting may take the title away)
	const TFunction<void()> Fn = Items[QuitSel].Fn;
	if (Fn) Fn();
}

FReply SS47Title::OnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
	if (bHeld) return FReply::Handled(); // (S47Bumper swallows the keys while the tape is up; this is the title's own guard)
	const FKey K = E.GetKey();
	if (bInvPage) return InvKeyDown(K, E.IsRepeat()); // MENU-V2-20261127: INVASION's own screen has the keys
	if (bAskQuit)
	{
		// PT159-INPUT-20261121: the question has the keys; a held key's repeat answers nothing
		if (K == EKeys::Up || K == EKeys::W || K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_DPad_Left) bQuitYes = false;
		else if (K == EKeys::Down || K == EKeys::S || K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_DPad_Right) bQuitYes = true;
		else if (K == EKeys::Tab) bQuitYes = !bQuitYes;
		else if ((K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) && !E.IsRepeat()) AnswerQuit(bQuitYes);
		else if ((K == EKeys::Escape || K == EKeys::BackSpace || K == EKeys::Gamepad_FaceButton_Right) && !E.IsRepeat()) AnswerQuit(false);
		return FReply::Handled();
	}
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up) { Move(-1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down) { Move(1); return FReply::Handled(); }
	if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) { if (!E.IsRepeat()) Choose(); return FReply::Handled(); }
	// INVASION-20261116: left and right change INVASION's look on its two lines
	if (Sel == ArenaSel && ArenaSel >= 0 && (K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left)) { S47InvasionArenas::Cycle(-1); return FReply::Handled(); }
	if (Sel == ArenaSel && ArenaSel >= 0 && (K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right)) { S47InvasionArenas::Cycle(1); return FReply::Handled(); }
	if ((Sel == LookSel || Sel == InvasionSel) && LookSel >= 0 && (K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left)) { CycleLook(-1); return FReply::Handled(); }
	if ((Sel == LookSel || Sel == InvasionSel) && LookSel >= 0 && (K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right)) { CycleLook(1); return FReply::Handled(); }
	// Escape: to Quit (a second Escape does not quit by itself). UI-TV-20261115: the controller's B does nothing on the
	// title, so B then A (back, back on every other screen) can never quit the game.
	if (K == EKeys::Escape) { Sel = BackSel; return FReply::Handled(); }
	if (K == EKeys::Gamepad_FaceButton_Right) return FReply::Handled();
	return FReply::Unhandled();
}

FNavigationReply SS47Title::OnNavigation(const FGeometry& G, const FNavigationEvent& E)
{
	// a gamepad's stick (the d-pad and the keys are OnKeyDown's)
	if (bHeld) return FNavigationReply::Stop();
	if (bInvPage) // MENU-V2-20261127: the stick on INVASION's own screen: up and down, left and right change LOOK and ARENA
	{
		const EUINavigation N = E.GetNavigationType();
		if (N == EUINavigation::Up) MoveInv(-1);
		else if (N == EUINavigation::Down) MoveInv(1);
		else if ((N == EUINavigation::Left || N == EUINavigation::Right) && InvSel == InvLookSel) CycleLook(N == EUINavigation::Left ? -1 : 1);
		else if ((N == EUINavigation::Left || N == EUINavigation::Right) && InvSel == InvArenaSel) S47InvasionArenas::Cycle(N == EUINavigation::Left ? -1 : 1);
		return FNavigationReply::Stop();
	}
	if (bAskQuit) // (PT159-INPUT-20261121: the stick chooses NO or YES)
	{
		const EUINavigation N = E.GetNavigationType();
		if (N == EUINavigation::Up || N == EUINavigation::Left) bQuitYes = false;
		else if (N == EUINavigation::Down || N == EUINavigation::Right) bQuitYes = true;
		return FNavigationReply::Stop();
	}
	if (E.GetNavigationType() == EUINavigation::Up) Move(-1);
	else if (E.GetNavigationType() == EUINavigation::Down) Move(1);
	return FNavigationReply::Stop();
}

FReply SS47Title::OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
	return bHeld ? FReply::Handled() : FReply::Unhandled();
}

void SS47Title::FocusMenu()
{
	S47MenusLocal::Focus(SharedThis(this));
}

void SS47Title::FocusStart()
{
	if (bHeld) return;
	if (bV2) { bInvPage = false; Sel = NewSel >= 0 ? NewSel : 0; } // MENU-V2-20261127: NEW GAME's own line (CONTINUE may be hidden)
	else Sel = 1;
	S47MenusLocal::Focus(SharedThis(this));
}

bool SS47Title::ChooseLineForTest(const FString& Label)
{
	if (IsHeld() || bInvPage || bAskQuit) return false;
	const int32 Target = Items.IndexOfByPredicate([&](const FItem& Item){ return Item.bUsable && Item.Label == Label; });
	if (Target == INDEX_NONE) return false;
	const auto Press = [this](const FKey& K) { OnKeyDown(GetCachedGeometry(), FKeyEvent(K, FModifierKeysState(), 0, false, 0, 0)); };
	for (int32 Remaining = Items.Num(); Sel != Target && Remaining > 0; --Remaining) Press(Sel < Target ? EKeys::Gamepad_DPad_Down : EKeys::Gamepad_DPad_Up);
	if (Sel != Target) return false;
	Press(EKeys::Gamepad_FaceButton_Bottom);
	return true;
}

bool SS47Title::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* What) { Lines.Add(FString(bPass ? TEXT("ok   title keys: ") : TEXT("FAIL title keys: ")) + What); bOk &= bPass; };
	const auto Key = [](const FKey& K, bool bRepeat = false) { return FKeyEvent(K, FModifierKeysState(), 0, bRepeat, 0, 0); };
	// a first start: no CONTINUE (grey), NEW GAME, LOAD CASE (grey), SETTINGS, QUIT
	int32 Quit = 0, New = 0, Shifts = 0, Broadcasts = 0;
	FS47TitleOpts O;
	O.OnMidnight = [&Shifts] { ++Shifts; };
	O.OnLastBroadcast = [&Broadcasts] { ++Broadcasts; };
	O.OnFreeform = [&New] { ++New; };
	O.OnQuit = [&Quit] { ++Quit; };
	O.bCanLoad = false;
	const TSharedRef<SS47Title> T = SNew(SS47Title).Opts(O);
	if (T->IsHeld()) { Lines.Add(TEXT("INFO title keys: the start tape is up, the title's keys were not tried")); return true; }
	const FGeometry G;
	const int32 First = T->Sel;
	Check(T->Items.IsValidIndex(First) && T->Items[First].Label == TEXT("NEW GAME"), TEXT("a first start begins on NEW GAME"));
	T->OnKeyDown(G, Key(EKeys::Up));
	T->OnKeyDown(G, Key(EKeys::Up));
	Check(T->Sel == First, TEXT("Up from the first usable line stays there (it wrapped round to QUIT)"));
	for (int32 I = 0; I < 12; ++I) T->OnKeyDown(G, Key(EKeys::Down));
	Check(T->Sel == T->QuitSel && T->QuitSel >= 0, TEXT("Down stops on the last line, QUIT"));
	T->OnKeyDown(G, Key(EKeys::Down));
	Check(T->Sel == T->QuitSel, TEXT("Down on QUIT does not wrap to the top"));
	T->OnKeyDown(G, Key(EKeys::Enter));
	Check(T->AskingQuit() && !T->bQuitYes && Quit == 0, TEXT("Enter on QUIT asks QUIT TO DESKTOP? with NO chosen, and does not quit"));
	T->OnKeyDown(G, Key(EKeys::Enter, true));
	Check(T->AskingQuit() && Quit == 0, TEXT("a held Enter's repeat answers nothing"));
	T->OnKeyDown(G, Key(EKeys::Enter));
	Check(!T->AskingQuit() && Quit == 0, TEXT("Enter on NO puts the question away and the game stays"));
	T->OnKeyDown(G, Key(EKeys::Enter));
	T->OnKeyDown(G, Key(EKeys::Escape));
	Check(!T->AskingQuit() && Quit == 0, TEXT("Esc answers NO"));
	T->OnKeyDown(G, Key(EKeys::Gamepad_FaceButton_Bottom));
	T->OnKeyDown(G, Key(EKeys::Gamepad_FaceButton_Right));
	Check(!T->AskingQuit() && Quit == 0, TEXT("B answers NO"));
	T->OnKeyDown(G, Key(EKeys::Enter));
	T->OnKeyDown(G, Key(EKeys::Down));
	T->OnKeyDown(G, Key(EKeys::Enter));
	Check(Quit == 1 && !T->AskingQuit(), TEXT("YES quits, once"));
	T->Sel = First;
	T->OnKeyDown(G, Key(EKeys::Enter));
	Check(New == 1 && Quit == 1, TEXT("NEW GAME still starts with one Enter"));
	Check(T->ChooseLineForTest(TEXT("CALICHE NIGHT SHIFT")) && Shifts == 1 && New == 1, TEXT("D-pad and A open Caliche once"));
	T->OnKeyDown(G, Key(EKeys::Gamepad_FaceButton_Bottom,true));
	Check(Shifts == 1,TEXT("holding A does not reopen Caliche"));
	Check(T->ChooseLineForTest(TEXT("DEAD AIR COUNTY")) && Broadcasts == 1 && Shifts == 1, TEXT("D-pad and A open the radio studio independently"));
	// MENU-V2-20261127 (Tom 27 Nov): the shorter menu's rows, its start line, INVASION's own screen and DEVELOPER's place
	if (T->bV2)
	{
		const auto Labels = [](const TSharedRef<SS47Title>& W) { TArray<FString> L; for (const FItem& It : W->Items) L.Add(It.Label); return L; };
		TArray<FString> L = Labels(T);
		Check(!L.Contains(TEXT("CONTINUE")) && !L.Contains(TEXT("LOAD CASE")), TEXT("V2: with no save, CONTINUE and LOAD CASE are not shown"));
		int32 Waves = 0, Dev = 0, Cont = 0;
		FS47TitleOpts O2 = O;
		O2.Cont = TEXT("CASE 1 \u00B7 FREEFORM \u00B7 23:50 \u00B7 SARO");
		O2.OnContinue = [&Cont] { ++Cont; };
		O2.bCanLoad = true;
		O2.OnLoad = [] {};
		O2.OnSettings = [] {};
		O2.OnDevWaves = [&Waves] { ++Waves; };
		O2.bInvasionLocked = false;
		O2.OnDev = [&Dev] { ++Dev; };
		const TSharedRef<SS47Title> V = SNew(SS47Title).Opts(O2);
		L = Labels(V);
		Check(V->Items.IsValidIndex(V->Sel) && V->Items[V->Sel].Label == TEXT("CONTINUE"), TEXT("V2: with a save the menu starts on CONTINUE"));
		Check(L.Contains(TEXT("LOAD CASE")), TEXT("V2: with a save LOAD CASE is shown"));
		Check(L.IndexOfByKey(TEXT("INVASION")) >= 0 && L.IndexOfByKey(TEXT("INVASION")) + 1 == L.IndexOfByKey(TEXT("SETTINGS")), TEXT("V2: INVASION is the line above SETTINGS"));
		Check(!L.Contains(TEXT("LOOK")) && !L.Contains(TEXT("ARENA")), TEXT("V2: LOOK and ARENA are not on the main menu"));
		Check(PlayerBuild() ? !L.Contains(TEXT("DEVELOPER")) : L.Num() > 0 && L.Last() == TEXT("DEVELOPER"), TEXT("V2: DEVELOPER is the last line in a development build and absent in a player's"));
		V->Sel = L.IndexOfByKey(TEXT("INVASION"));
		V->OnKeyDown(G, Key(EKeys::Enter));
		Check(V->OnInvasionPage() && Waves == 0, TEXT("V2: Enter on INVASION opens its own screen and starts nothing"));
		V->OnKeyDown(G, Key(EKeys::Down));
		V->OnKeyDown(G, Key(EKeys::Down));
		Check(V->InvSel == V->InvArenaSel, TEXT("V2: down on INVASION's screen goes START, LOOK, ARENA"));
		V->OnKeyDown(G, Key(EKeys::Escape));
		Check(!V->OnInvasionPage() && V->Items[V->Sel].Label == TEXT("INVASION") && Waves == 0, TEXT("V2: Esc goes back to the menu, on INVASION"));
		V->OnKeyDown(G, Key(EKeys::Enter));
		V->OnKeyDown(G, Key(EKeys::Gamepad_FaceButton_Right));
		Check(!V->OnInvasionPage(), TEXT("V2: the pad's B goes back from INVASION's screen"));
		V->OnKeyDown(G, Key(EKeys::Enter));
		V->OnKeyDown(G, Key(EKeys::Enter));
		Check(Waves == 1, TEXT("V2: START on INVASION's screen starts it, once"));
		Check(Cont == 0 && Dev == 0, TEXT("V2: nothing else was chosen on the way"));
	}
	return bOk;
}

// ---------- the pause menu (UI.pause) ----------

namespace S47MenusLocal
{
	// .card: tonight's paper, a little crooked, ruled every 32 px, its shadow under it
	class SS47Card : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47Card) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { ChildSlot.Padding(S47Theme::Pad(26, 22, 26, 24))[InArgs._Content.Widget]; }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			S47_USING_THEME
			const FVector2f S = FVector2f(G.GetLocalSize());
			// box-shadow: 0 18px 40px rgba(0,0,0,.55)
			Shadow(Out, Layer, G, FVector2f::ZeroVector, S, 18 * U, 30 * U, 0.55f);
			Fill(Out, Layer + 1, G, FVector2f::ZeroVector, S, Paper());
			// repeating-linear-gradient(180deg, transparent 0 31px, rgba(35,58,122,.18) 31px 32px)
			for (float Y = 31 * U; Y < S.Y; Y += 32 * U) Fill(Out, Layer + 1, G, FVector2f(0, Y), FVector2f(S.X, 1 * U), Css(0x233a7a, 0.18f));
			return SCompoundWidget::OnPaint(Args, G, Cull, Out, Layer + 2, Style, bParentEnabled);
		}
	};

	// TONIGHT-NOTE-20261109: the mark before a line of the note: a typed box, ticked by hand when it is done, and the supervisor's red
	// pencil arrow before the next step
	class SS47NoteMark : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47NoteMark) {}
			SLATE_ARGUMENT(S47TonightNote::EMark, Mark)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { Mark = InArgs._Mark; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(40, 22) * S47Theme::U; }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			S47_USING_THEME
			const auto Line = [&](TArray<FVector2f> P, const FLinearColor& C, float Th) { FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), MoveTemp(P), ESlateDrawEffect::None, C, true, Th); };
			const float X = 22 * U, Y = 5 * U, B = 12 * U;
			Line({ { X, Y }, { X + B, Y }, { X + B, Y + B }, { X, Y + B }, { X, Y } }, Ink(Mark == S47TonightNote::EMark::Done ? 0.35f : 0.6f), 1.2f * U);
			if (Mark == S47TonightNote::EMark::Done)
				Line({ { X + 1.5f * U, Y + 5.5f * U }, { X + 5.f * U, Y + 10.5f * U }, { X + 15.f * U, Y - 4.f * U } }, Css(0x233a7a, 0.95f), 2.2f * U);
			if (Mark == S47TonightNote::EMark::Next)
			{
				const float M = Y + B * 0.5f;
				Line({ { 1.f * U, M + 0.5f * U }, { 17.f * U, M } }, Css(0x8a3b2c), 2.f * U);
				Line({ { 11.5f * U, M - 4.5f * U }, { 17.f * U, M }, { 11.f * U, M + 4.5f * U } }, Css(0x8a3b2c), 2.f * U);
			}
			return Layer;
		}
	private:
		S47TonightNote::EMark Mark = S47TonightNote::EMark::Open;
	};

	// the strip on the left: rgba(5,7,13,.96) to .86, with a thin amber line on its right
	class SS47Strip : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47Strip) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { ChildSlot[InArgs._Content.Widget]; }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			S47_USING_THEME
			const FVector2f S = FVector2f(G.GetLocalSize());
			Gradient(Out, Layer, G, FVector2f::ZeroVector, S, { { 0.f, Night(0.96f) }, { 1.f, Night(0.86f) } }, true);
			Fill(Out, Layer, G, FVector2f(S.X - 1, 0), FVector2f(1, S.Y), Amber(0.25f));
			return SCompoundWidget::OnPaint(Args, G, Cull, Out, Layer + 1, Style, bParentEnabled);
		}
	};
}

void SS47Pause::Construct(const FArguments& InArgs)
{
	S47_USING_THEME
	O = InArgs._Opts.IsValid() ? InArgs._Opts : MakeShared<FS47PauseOpts>();
	OnClose = InArgs._OnClose;
	OnSettings = InArgs._OnSettings;
	OnSub = InArgs._OnSub;
	const TSharedPtr<FS47PauseOpts> P = O;
	// RESUME, SAVE CASE and LOAD CASE (when offered), SETTINGS, CONTROLS, QUIT TO TITLE
	Items.Add({ TEXT("RESUME"), [this] { if (OnClose) OnClose(false); } });
	if (O->OnRestartShift) Items.Add({ TEXT("RESTART SHIFT"), [this] { if (OnSub) OnSub(O->OnRestartShift); } });
	if (O->OnSave) Items.Add({ TEXT("SAVE CASE"), [this] { if (OnSub) OnSub(O->OnSave); } });
	if (O->OnLoad) Items.Add({ TEXT("LOAD CASE"), [this] { if (OnSub) OnSub(O->OnLoad); } });
	Items.Add({ TEXT("SETTINGS"), [this] { if (OnSettings) OnSettings(O->Tab, Sel); } });
	Items.Add({ TEXT("CONTROLS"), [this] { if (OnSettings) OnSettings(TEXT("controls"), Sel); } });
	Items.Add({ TEXT("QUIT TO TITLE"), [this] { if (OnSub) OnSub(O->OnTitle); else if (O->OnTitle) O->OnTitle(); }, true });
	Sel = FMath::Clamp(InArgs._Selected, 0, Items.Num() - 1);

	TSharedRef<SVerticalBox> Menu = SNew(SVerticalBox);
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		Menu->AddSlot().AutoHeight().Padding(0, Items[i].bQuit ? 20 * U : 0.f, 0, 6 * U)
		[
			SNew(SS47MenuItem).Label(Items[i].Label).Px(38).Spacing(2).Pad(FMargin(14, 3, 14, 3))
			.Color(Items[i].bQuit ? Mute() : Paper(0.84f))
			.Selected_Lambda([this, i] { return Sel == i; })
			.OnHover([this, i] { Sel = i; })
			.OnClick([this, i] { Sel = i; S47UiSound::Play(nullptr, S47UiSound::EKind::MenuOk); const TFunction<void()> Fn = Items[i].Fn; if (Fn) Fn(); })
		];
	}

	// .st: the chapter (its number in amber), the clock and the place, the case and when it was saved
	const TPair<FString, FString> Ch = ChapterLine(P->Chapter);
	const FSlateFontInfo St = Term(25, 1);
	TSharedRef<SVerticalBox> Status = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(Ch.Key)).Font(St).ColorAndOpacity(Amber())]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(Ch.Value.IsEmpty() ? FString() : TEXT(" · ") + Ch.Value)).Font(St).ColorAndOpacity(Mute())]
		];
	FString Where = P->Place.ToUpper();
	if (P->Clock >= 0) Where = S47Text::ClockText(P->Clock, false) + (Where.IsEmpty() ? FString() : TEXT(" · ") + Where);
	if (!Where.IsEmpty()) Status->AddSlot().AutoHeight().Padding(0, 8.75f * U, 0, 0)[SNew(STextBlock).Text(FText::FromString(Where)).Font(St).ColorAndOpacity(Mute())];
	if (!P->CaseLine.IsEmpty()) Status->AddSlot().AutoHeight().Padding(0, 8.75f * U, 0, 0)[SNew(STextBlock).Text(FText::FromString(P->CaseLine)).Font(St).ColorAndOpacity(Mute())];

	// .card: TONIGHT, the objective (the place before its //, what to do after it), the latest note in hand
	FString Place, Doing = P->Objective;
	if (P->Objective.Split(TEXT(" // "), &Place, &Doing)) Place = Place.TrimStartAndEnd();
	if (Doing.IsEmpty() && P->OpenTasks.Num()) Doing = P->OpenTasks[0];
	// TONIGHT-NOTE-20261109: the night's plan as the supervisor types it (S47TonightNote): each line's room and window, done ticked
	// and struck, the next step under the red arrow; then what else is open, and what the clock allows now in red pencil. The
	// objective alone, as before, only when there is no plan to show.
	const S47TonightNote::FNote& Note = P->Note;
	const bool bPlan = !Note.Lines.IsEmpty();
	const bool bCard = bPlan || !Note.IsEmpty() || !Doing.IsEmpty() || !P->LastNote.IsEmpty();
	TSharedRef<SVerticalBox> Card = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Text(FText::FromString(bPlan || Place.IsEmpty() ? TEXT("TONIGHT") : TEXT("TONIGHT · ") + Place)).Font(Term(20, 2)).ColorAndOpacity(Css(0x8a3b2c))
		];
	// TASKS-TEN-20261113 (change 6): in Freeform by group, WORK, FOLLOW-UP, YOUR OWN TIME (a head where the group changes), four lines
	// at most, each with its giver, window and worth under it (change 9), and one "+N open matters" for the notebook
	int32 LastKind = -1;
	for (const S47TonightNote::FLine& L : Note.Lines)
	{
		const bool bDone = L.Mark == S47TonightNote::EMark::Done, bNext = L.Mark == S47TonightNote::EMark::Next;
		const FString Tag = S47TonightNote::TagText(L);
		if (!Tag.IsEmpty() && !bDone && int32(L.Kind) != LastKind)
		{
			LastKind = L.Kind;
			Card->AddSlot().AutoHeight().Padding(0, 7 * U, 0, 0)[SNew(STextBlock).Text(FText::FromString(S47TonightNote::KindHead(L.Kind))).Font(Term(15, 2)).ColorAndOpacity(Css(0x8a3b2c, 0.85f))];
		}
		const FLinearColor Color = bDone ? Css(0x6d7895) : bNext ? Ink() : Ink(0.82f);
		FTextBlockStyle LineStyle = FTextBlockStyle().SetFont(Type(16)).SetColorAndOpacity(Color);
		if (bDone)
		{
			FSlateBrush Strike = *FCoreStyle::Get().GetBrush("GenericWhiteBox");
			Strike.TintColor = Color;
			LineStyle.SetStrikeBrush(Strike);
		}
		Card->AddSlot().AutoHeight().Padding(0, (bNext ? 6 : 5) * U, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[SNew(S47MenusLocal::SS47NoteMark).Mark(L.Mark)]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Top).Padding(4 * U, 0, 0, 0)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString((L.bPinned ? TEXT("* ") : TEXT("")) + S47TonightNote::LineText(L))).TextStyle(&LineStyle).AutoWrapText(true).LineHeightPercentage(1.1f)]
				// D69-20261113: the tag one step larger, with a little air under the line (more under NEXT); four rows still fit the card
				+ SVerticalBox::Slot().AutoHeight().Padding(0, (bNext ? 3 : 2) * U, 0, 0)[SNew(STextBlock).Visibility(Tag.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible).Text(FText::FromString(Tag)).Font(Term(14, 1)).ColorAndOpacity(Css(0x6d7895))]
			]
		];
	}
	if (Note.More > 0)
	{
		const bool bMatters = LastKind >= 0 || Note.Matters.Num() > 0;
		Card->AddSlot().AutoHeight().Padding(44 * U, 2 * U, 0, 0)
		[
			SNew(STextBlock).Text(FText::FromString(bMatters ? FString::Printf(TEXT("+%d open %s in the notebook"), Note.More, Note.More == 1 ? TEXT("matter") : TEXT("matters")) : FString::Printf(TEXT("+%d more in the notebook"), Note.More))).Font(Hand(26)).ColorAndOpacity(Css(0x233a7a))
		];
	}
	if (Note.Also.Num())
	{
		Card->AddSlot().AutoHeight().Padding(0, 10 * U, 0, 0)[SNew(STextBlock).Text(FText::FromString(TEXT("ALSO OPEN"))).Font(Term(17, 2)).ColorAndOpacity(Css(0x8a3b2c, 0.85f))];
		for (const FString& A : Note.Also)
			Card->AddSlot().AutoHeight().Padding(0, 2 * U, 0, 0)[SNew(STextBlock).Text(FText::FromString(A)).Font(Type(14)).ColorAndOpacity(Ink(0.78f)).AutoWrapText(true).LineHeightPercentage(1.1f)];
	}
	if (!Note.Clock.IsEmpty())
	{
		Card->AddSlot().AutoHeight().Padding(0, 8 * U, 0, 0)
		[
			SNew(STextBlock).Text(FText::FromString(Note.Clock)).Font(Hand(28)).ColorAndOpacity(Css(0x8a3b2c)).AutoWrapText(true).LineHeightPercentage(0.8f)
		];
	}
	if (!bPlan && !Doing.IsEmpty())
	{
		Card->AddSlot().AutoHeight().Padding(0, 6 * U, 0, 0)
		[
			SNew(STextBlock).Text(FText::FromString(Doing)).Font(Type(19)).ColorAndOpacity(Ink()).AutoWrapText(true).LineHeightPercentage(1.2f)
		];
	}
	if (!P->LastNote.IsEmpty())
	{
		Card->AddSlot().AutoHeight().Padding(0, 10 * U, 0, 0)
		[
			SNew(STextBlock).Text(FText::FromString(P->LastNote)).Font(Hand(30)).ColorAndOpacity(Css(0x233a7a)).AutoWrapText(true).LineHeightPercentage(0.8f)
		];
	}

	ChildSlot
	[
		SNew(SOverlay)
		// .bg { filter: blur(3px) brightness(.55) saturate(.8) }, .vig
		+ SOverlay::Slot()[Backdrop(3.f, FLinearColor(0, 0, 0, 0.45f), true, 0.6f)]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Pad(0, 40, 56, 0))[SNew(SS47Osd).Text(FString(TEXT("PAUSE"))).bPause(true)]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Pad(0, 0, 56, 40))
		[
			SNew(SS47Osd).Px(30).Text([&P] { FString D, Clock; return P->Clock >= 0 && Stamp(P->Clock).Split(TEXT("  "), &D, &Clock) ? Clock : FString(); }()) // D46: no date in the menu
		]
		// .card, bottom right, turned 1.4 degrees
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Pad(0, 0, 120, 150))
		[
			SNew(SBox).WidthOverride((bPlan ? 480 : 430) * U).Visibility(bCard ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
			.RenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(-1.4f)))).RenderTransformPivot(FVector2D(0.5f, 0.5f))
			[
				SNew(S47MenusLocal::SS47Card)[Card]
			]
		]
		// .strip
		+ SOverlay::Slot().HAlign(HAlign_Left)
		[
			SNew(SBox).WidthOverride(560 * U)
			[
				SNew(S47MenusLocal::SS47Strip)
				[
					SNew(SOverlay)
					+ SOverlay::Slot().VAlign(VAlign_Top).Padding(Pad(96, 110, 0, 0))
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("PAUSED"))).Font(Heading(72, 3)).ColorAndOpacity(Head())
					]
					+ SOverlay::Slot().VAlign(VAlign_Top).Padding(Pad(98, 214, 0, 0))[Status]
					+ SOverlay::Slot().VAlign(VAlign_Top).Padding(Pad(84, 350, 56, 0))[Menu]
					+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(Pad(98, 0, 0, 26))
					[
						S47MenusLocal::InputHints(
							{ { TEXT("ENTER"), TEXT("CHOOSE"), [this] { if (Items.IsValidIndex(Sel)) { S47UiSound::Play(nullptr, S47UiSound::EKind::MenuOk); const TFunction<void()> Fn = Items[Sel].Fn; if (Fn) Fn(); } } },
							  { TEXT("ESC"), TEXT("RESUME"), [this] { if (OnClose) OnClose(false); } } },
							{ { TEXT("D-PAD"), TEXT("SELECT"), nullptr }, { TEXT("A"), TEXT("CHOOSE"), [this] { if (Items.IsValidIndex(Sel)) { S47UiSound::Play(nullptr, S47UiSound::EKind::MenuOk); const TFunction<void()> Fn = Items[Sel].Fn; if (Fn) Fn(); } } },
							  { TEXT("B / MENU"), TEXT("RESUME"), [this] { if (OnClose) OnClose(false); } } })
					]
				]
			]
		]
		+ SOverlay::Slot()[Scanlines()]
	];
}

void SS47Pause::Tick(const FGeometry& G, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(G, InCurrentTime, InDeltaTime);
	S47Theme::KeepFocus(SharedThis(this));
}

void SS47Pause::Move(int32 Dir)
{
	if (Items.Num() > 1) S47UiSound::Play(nullptr, S47UiSound::EKind::MenuMove); // FIX10-7: the pause menu moves and chooses with a soft key
	Sel = (Sel + Dir + Items.Num()) % Items.Num();
}

FReply SS47Pause::OnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
	const FKey K = E.GetKey();
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up) { Move(-1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down) { Move(1); return FReply::Handled(); }
	if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (Items.IsValidIndex(Sel)) { S47UiSound::Play(nullptr, S47UiSound::EKind::MenuOk); const TFunction<void()> Fn = Items[Sel].Fn; if (Fn) Fn(); }
		return FReply::Handled();
	}
	// main.ts: Escape or P with the menu open closes it (and resumes); P is the pause's key as bound
	if (K == EKeys::Escape || S47Keys::Is(TEXT("pause"), K) || K == EKeys::Gamepad_FaceButton_Right || K == EKeys::Gamepad_Special_Right)
	{
		if (OnClose) OnClose(false);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FNavigationReply SS47Pause::OnNavigation(const FGeometry& G, const FNavigationEvent& E)
{
	if (E.GetNavigationType() == EUINavigation::Up) Move(-1);
	else if (E.GetNavigationType() == EUINavigation::Down) Move(1);
	return FNavigationReply::Stop();
}

