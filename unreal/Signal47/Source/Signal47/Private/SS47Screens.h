#pragma once

#include "CoreMinimal.h"
#include "S47UI.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class SButton;
class SVerticalBox;
struct FSlateBrush;

// The web version's CSS as Slate pieces for the screens of ui/UI.ts and ui/SaveMenu.ts (style.css:
// .title-screen, .opening-card, .panel, .savemenu, .notebook, .chapter-card). Sizes are the CSS
// pixels times PX, as the lab panels (S47Kit) have them.
namespace S47Css
{
	constexpr float PX = 1.25f;
	FLinearColor C(uint32 Rgb, float A = 1.f);           // a CSS colour (sRGB) as Slate's
	FSlateFontInfo Term(float Px);                        // --term: VT323
	FSlateFontInfo Type(float Px);                        // --type: Special Elite
	FSlateFontInfo Hand(float Px);                        // --hand: Reenie Beanie
	FSlateFontInfo Display(float Px);                     // --display: Oswald
	const FSlateBrush* Box(const FLinearColor& Fill, const FLinearColor& Line = FLinearColor::Transparent, float LineW = 0.f, float Radius = 0.f);
	const FButtonStyle* Flat();                           // a button that draws nothing of its own (button { background: none })
	// a button that is its text: Color, Hover (and keyboard focus), Off when disabled; Arrow: the
	// title's '>' in front while hovered or focused
	TSharedRef<SButton> TextButton(const FString& Label, const FSlateFontInfo& Font, const FLinearColor& Color, const FLinearColor& Hover,
		TFunction<void()> OnClick, TAttribute<bool> Enabled = true, const FLinearColor& Off = FLinearColor(0.15f, 0.15f, 0.15f), bool bArrow = false, const FMargin& Pad = FMargin(0, 6 * PX));
	// a button with a label that can change (the settings' On / Off)
	TSharedRef<SButton> TextButton(TAttribute<FText> Label, const FSlateFontInfo& Font, const FLinearColor& Color, const FLinearColor& Hover,
		TFunction<void()> OnClick, const FMargin& Pad = FMargin(0, 6 * PX));
	// a framed button (.save-btns button: amber, or .quiet: outlined)
	TSharedRef<SButton> BoxButton(const FString& Label, const FSlateFontInfo& Font, const FLinearColor& Text, const FLinearColor& Fill, const FLinearColor& Line, TFunction<void()> OnClick, const FMargin& Pad);
	FString Played(double Sec);                           // SaveMenu.ts played()
}

// The title (the approved mockup, title.png): over the title camera drifting behind it, the shade
// on the left, the tape's display (PLAY, SP, the date and the night's clock from 23:41:07), the
// name with its red and cyan edges, the menu (Continue with where it would take you, New night,
// Load case, Settings, Quit) and the keys. BUMPER-20261117: no "press any key" gate; while the
// start tape (S47Bumper) still plays the menu is held, without the keys, and comes in when it is over.
class SS47Title : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47Title) {}
		SLATE_ARGUMENT(FS47TitleOpts, Opts)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& G, const double InCurrentTime, const float InDeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override;
	virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override;
	virtual FNavigationReply OnNavigation(const FGeometry& G, const FNavigationEvent& E) override;
	bool IsHeld() const { return bHeld; }
	void FocusMenu();
	void FocusStart();
	bool ChooseLineForTest(const FString& Label);
	struct FErase47Sample { float Opacity=1.f; FVector2f Offset=FVector2f::ZeroVector; FVector2f Scale=FVector2f(1,1); };
	static FErase47Sample SampleErase47(float Seconds, bool bCalm);
	float Erase47Elapsed() const { return EraseT; }
	bool Erase47Started() const { return bEraseStarted; }
	bool Erase47Done() const { return bEraseDone; }
	float Number47Opacity() const;
	struct FTitlePassSample { bool bVisible=false; FVector2f Position=FVector2f::ZeroVector; float Opacity=0.f; };
	static FTitlePassSample SampleTitlePass(float Seconds);
	float TitlePassElapsed() const { return PassT; }
	// PT159-INPUT-20261121: QUIT asks "QUIT TO DESKTOP?" (NO chosen first) before it quits
	bool AskingQuit() const { return bAskQuit; }
	// the title's keys without the game (-S47SelfTest): up and down stop at the ends, QUIT asks, NO is first
	static bool SelfTest(TArray<FString>& Lines);
	// MENU-V2-20261127 (Tom 27 Nov): the shorter main menu (s47.ui.MenuV2, 1; 0 the menu as before, exactly), read as the title is built
	static bool V2();
	// MENU-V2-20261127: a player build hides DEVELOPER (UE_BUILD_SHIPPING, or -S47PlayerMenu to see it in a development build)
	static bool PlayerBuild();
	// MENU-V2-20261127: INVASION's own screen is up (START, LOOK, ARENA, the top ten, ESC BACK)
	bool OnInvasionPage() const { return bInvPage; }

private:
	struct FItem { FString Label; bool bUsable = true; TFunction<void()> Fn; };
	FS47TitleOpts O;
	TArray<FItem> Items;
	int32 Sel = 0;
	int32 BackSel = 0;         // the QUIT line (the dev line below it is not the way out)
	int32 DevSel = -1;         // UI-TV-20261115: the DEV line, outside the up/down loop; -1: none (INVASION-20261116: INVASION is in the loop)
	int32 InvasionSel = -1, LookSel = -1; // INVASION-20261116: the INVASION line and its LOOK line under it; -1: none
	int32 ArenaSel = -1; // INVASION-EXTRAS-20261116: its ARENA line (S47InvasionArenas), its top ten beside the menu
	FString InvasionLook = TEXT("bodycam");
	void CycleLook(int32 Dir);
	bool bHeld = false;        // behind the start tape (S47Bumper::Playing)
	float T = 0.f, InT = 1.f;  // the clock, the menu's coming in
	bool bFocusPending = true; // the menu is focused once the title is on the screen
	float EraseT=0.f, PassT=0.f;
	bool bEraseStarted=false, bEraseDone=false;
	void Move(int32 Dir);
	void Choose();
	// PT159-INPUT-20261121: the question over QUIT; its YES (false: NO, chosen first)
	int32 QuitSel = -1;
	bool bAskQuit = false, bQuitYes = false;
	void AnswerQuit(bool bYes);
	// MENU-V2-20261127: the layout chosen at Construct; CONTINUE's and NEW GAME's lines (-1: none); INVASION's own screen and its lines
	bool bV2 = false;
	void BuildV2(); // Construct's V2 layout (Tom's mockup, ~/scratch-bm/menu-v2-20261127/tom-mockup.png)
	int32 ContSel = -1, NewSel = -1;
	bool bInvPage = false;
	TArray<FItem> InvItems;
	int32 InvSel = 0, InvStartSel = -1, InvLookSel = -1, InvArenaSel = -1;
	void OpenInvasionPage(bool bOpen);
	void MoveInv(int32 Dir);
	void ChooseInv();
	FReply InvKeyDown(const FKey& K, bool bRepeat);
	// MENU-V2-20261127: a rare small tracking catch in the picture (not over the words): its clock
	float JoltT = 0.f;
	struct FJolt { bool bOn = false; float Y = 0.f, K = 0.f; int32 Frame = 0; };
	static FJolt SampleJolt(float Seconds);
};

// .opening-card: the five paragraphs on the black, Begin night and Back to title (UI.openingCard)
class SS47Opening : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47Opening) {}
		SLATE_ARGUMENT(FS47OpeningActions, Actions)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override;
	void SetState(const FString& State);
	void FocusBegin();
	virtual FNavigationReply OnNavigation(const FGeometry& G, const FNavigationEvent& E) override;

private:
	FS47OpeningActions A;
	FString Status;
	TSharedPtr<SButton> BeginButton, BackButton;
};

// The pause menu (the approved mockup, pause.png): the game blurred behind, the strip on the left
// with PAUSED, the chapter, the clock and the place, the case and when it was saved, the menu
// (Resume, Save case, Load case, Settings, Controls, Quit to title), tonight's card with the
// current objective and the latest note in hand, and the tape's PAUSE with the date. The
// settings are SS47Settings, opened from here (UI.pause's shared settings).
class SS47Pause : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47Pause) : _Selected(0) {}
		SLATE_ARGUMENT(TSharedPtr<FS47PauseOpts>, Opts)
		SLATE_ARGUMENT(int32, Selected)
		SLATE_ARGUMENT(TFunction<void(bool)>, OnClose)                      // the UI's close (silent or not)
		SLATE_ARGUMENT(TFunction<void(const FString&, int32)>, OnSettings)  // the settings at a tab; back to this line
		SLATE_ARGUMENT(TFunction<void(TFunction<void()>)>, OnSub)          // a case menu over the pause (the game stays paused)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override;
	virtual FNavigationReply OnNavigation(const FGeometry& G, const FNavigationEvent& E) override;
	virtual void Tick(const FGeometry& G, const double InCurrentTime, const float InDeltaTime) override;

private:
	struct FItem { FString Label; TFunction<void()> Fn; bool bQuit = false; };
	TSharedPtr<FS47PauseOpts> O;
	TFunction<void(bool)> OnClose;
	TFunction<void(const FString&, int32)> OnSettings;
	TFunction<void(TFunction<void()>)> OnSub;
	TArray<FItem> Items;
	int32 Sel = 0;
	void Move(int32 Dir);
};

