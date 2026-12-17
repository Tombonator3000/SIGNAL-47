#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "S47Docs.h"
#include "S47MessageQueue.h"
#include "S47PhotoLoop.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

struct FSlateBrush;
struct FS47ReadingAction;
class AS47Story;
class SScrollBox;
class SEditableTextBox;
class SVerticalBox;

// The game's fonts and colours, read from Content/Fonts (VT323 for screens, OFL; a mono
// fallback when it is not there).
namespace S47Style
{
	FSlateFontInfo Font(const TCHAR* File, float Px);
	// UI-TV-20261115 (game-ui-ux): every screen font goes through TextPx: the player's text size
	// (Settings > Accessibility > Text size, 100/125/150/200 %) and a floor, 18 px at 1080p on a
	// computer, 26 px while the controller is in use (the TV across the room). FontRaw and an
	// FFixedText scope leave a font as asked: text painted into the world's textures (the dash, the
	// CRTs, a printed sheet) and on drawn, zoomed surfaces (the case board, the maps).
	FSlateFontInfo FontRaw(const TCHAR* File, float Px);
	float UiScale();                      // 1, 1.25, 1.5 or 2
	void SetUiScale(float Scale);         // snapped to the four steps
	float TextFloor();                    // 18, or 26 with the controller
	float TextPx(float Px);               // Px as it is drawn now
	float TextPx(float Px, float Scale, bool bPad); // the same, given the state (the tests)
	// the HUD's distance from the screen's edges, a share of the short side (0 to .05; TV title safe is .05)
	float ScreenEdge();
	void SetScreenEdge(float Frac);
	struct FFixedText { FFixedText(); ~FFixedText(); FFixedText(const FFixedText&) = delete; FFixedText& operator=(const FFixedText&) = delete; };
	FSlateFontInfo Mono(float Px);
	FSlateFontInfo Body(float Px);    // Special Elite: the web version's --type (body text, toasts, papers)
	FSlateFontInfo Hand(float Px);    // Reenie Beanie: --hand (handwriting, notebook, pencil)
	FSlateFontInfo Display(float Px); // Oswald: --display (titles, chapter cards)
	const FLinearColor Amber(1.0f, 0.68f, 0.22f);
	const FLinearColor Green(0.55f, 1.0f, 0.64f);
	const FLinearColor GreenDim(0.35f, 0.7f, 0.42f);
	const FLinearColor Paper(0.93f, 0.9f, 0.84f);
	const FLinearColor Ink(0.12f, 0.1f, 0.08f);
	const FLinearColor Pencil(0.3f, 0.28f, 0.3f);
	const FLinearColor Screen(0.008f, 0.06f, 0.025f);
	const FLinearColor Overlay(0.02f, 0.02f, 0.02f, 0.92f);
	// style.css
	const FLinearColor InkBlue = FLinearColor::FromSRGBColor(FColor(0x23, 0x3a, 0x7a));
	const FLinearColor Phosphor = FLinearColor::FromSRGBColor(FColor(0x8c, 0xff, 0xa4));
}

// The overlay while walking (mock/hud.html; HUD D, HUD-D-20261109): the task on a cassette card top left for a few seconds when
// it changes, the segment clock top right, the ring at the centre with the use prompt under it (a keycap, the label,
// the second thing on a line of its own), the captions at the foot on a dark band (the speaker in
// amber over the line), the slip that says a line went into the notebook, the key hints, and a fade
// to black with a word on it. The viewfinder and the shutter are drawn over it.
class SS47Hud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47Hud) {}
		SLATE_ATTRIBUTE(FText, Prompt)       // what E does here (UI.prompt's label), empty for nothing
		SLATE_ATTRIBUTE(FText, PromptAlt)    // the second thing (Q), empty for none
		SLATE_ATTRIBUTE(bool, ShowPrompt)
		SLATE_ATTRIBUTE(FText, Clock)
		SLATE_ATTRIBUTE(bool, ShowAim)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual ~SS47Hud();
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	// MSG-ONE-20261109: every line goes through one queue (FS47MessageQueue): one caption at a time at the foot, a plain line beside it
	// small in the corner. Pri: an FS47MessageQueue::EPri, or -1 to tell it from the words (FS47MessageQueue::Classify).
	void Toast(const FString& Text, float Secs, TFunction<double()> Clock = {}, int32 Pri = -1, bool bOnce = false, FName EventId = NAME_None, FS47MessageQueue::EPurpose Purpose = FS47MessageQueue::EPurpose::Auto); // bOnce: FS47MessageQueue::Push's (REVIEW2-20261124)
	void ClearToasts();
	void LogTextAuditSummary(const TCHAR* Reason = TEXT("end"));
	// UI-20261112 (Tom): the location card, typed out bottom left (S47LocationCards). False while one is still up.
	bool LocationCard(const FString& Line1, const FString& Line2, const FString& Line3);
	void Fade(bool bOn, const FString& Text);
	bool IsFaded() const { return bFadeOn; }
	// The trip can release input before the last visible fade frame.
	bool IsClearForRoutePhoto() const { return !bFadeOn && FadeAlpha == 0.f && FlashT == 0.f; }
	// UI.ts: the objective line (top left), a closer look's words (under the crosshair), the
	// amber seconds clock, the field camera's viewfinder and its shutter
	void Objective(const FString& Text);
	void Examine(const FString& Text) { ExamineText = Text; }
	void ClockSeconds(const FString& Text) { SecondsText = Text; }
	struct FViewfinder { bool bOn = false; FSlateRect Rect; FString Frame, Status, Free, Hint; bool bOk = false, bFreeOk = false; FS47LiveFinder Live; };
	void Viewfinder(const FViewfinder& V) { Vf = V; }
	const FViewfinder& ViewfinderNow() const { return Vf; } // FELT-SHOTS-20261204 (-S47FeltShots): what the finder draws now, read only
	// FELT-0212 (s47.photo.ShutterFeel): Kind 1 a frame that caught something, 2 a hot one: a longer hold that goes white; 0 the black
	// third of a second as before
	void ShutterFlash(int32 Kind = 0) { FlashKind = Kind; FlashDur = Kind > 0 ? (Kind > 1 ? 0.5f : 0.42f) : 0.28f; FlashT = FlashDur; }
	/** A line written into the notebook (AS47Story::Note): the NOTED slip, bottom left, in turn. */
	void Noted(const FString& Text);
	/** SAVE-SARO-20261108: LOG FILED, a small stamp over the gauges for a few seconds (S47HudGauges::FiledAlpha). */
	void Filed(const FString& Line) { Gauges.Filed = Line; Gauges.FiledT = 0.f; }
	/** UI.ts lastDescription: the last toast that was not a caption (radio, telephone, the CB). */
	FString LastToast;
	/** .description-read (UI.ts descriptionButton): Read description [V] at the top right, while the
	 *  description reader is on and there is something to read (US47UI sets it). */
	struct FDescButton { bool bShown = false; FString Text; bool bDisabled = false; };
	FDescButton DescButton;
	/** html.at-line (main.ts, during THE EVENT): the prompt sits lower (.at-line .prompt { top: 64% }). */
	bool bAtLine = false;
	// LOOP-R7A-20261117: the clock the toasts and the location card run on (US47UI's held toasts count the same time)
	bool ToastsRun() const { return Playing() && !ModalOpen(); }
	// TOM-1127-22: no plain line on screen or waiting: a one-time slip put up now is seen, not paced away behind another
	bool ToastsQuiet() const { return ToastsRun() && Queue.Waiting() == 0 && Queue.ShowingCount(FS47MessageQueue::ELane::Hint) == 0; }

private:
	// what is on screen of the queue's lines: the one each lane shows, and the ones fading out (Id: the queue's; bCorner: a plain line
	// beside a caption, small in the corner)
	// UI-20261112 (Tom): GoSecs: how long it takes to go (a thought longer, as it drifts off); Way: the way a thought drifts as it
	// goes, degrees (S47Thoughts::DriftAngle), a new one each time (LastWay: the last one given)
	struct FToast { FString Text, Who, Line; int32 Id = 0, Slot = 0, Rev = 0; bool bHint = false, bCorner = false, bThought = false; float In = 0.f, Out = -1.f, GoSecs = 0.6f, Way = 0.f; FName EventId = NAME_None; FS47MessageQueue::EPurpose Purpose = FS47MessageQueue::EPurpose::Auto; FS47MessageQueue::EPri Pri = FS47MessageQueue::EPri::Hint; double CreatedAt = 0., ShownFrom = -1.; };
	TArray<TSharedRef<FToast>> Toasts;
	struct FTextAudit
	{
		int32 AutoWords = 0, SpeechWords = 0, DangerWords = 0;
		double AutoVisSecs = 0., SpeechVisSecs = 0., DangerVisSecs = 0.;
		int32 ObjectiveChanges = 0, LocationCards = 0, NotedSlips = 0, PromptChanges = 0;
		int32 SameBoxOverlaps = 0, FadeOverlaps = 0, MaxConcurrent = 0;
		FString LastPrompt, LastAlt;
		bool bSummaryLogged = false;
	} TextAudit;
	bool bWasModalOpen = false;
	void AuditEvent(const TCHAR* Kind, FName EventId, FS47MessageQueue::EPurpose Purpose, int32 Pri, double CreatedAt, double VisFrom, double VisTo, const FString& Where, const FString& Text, int32 Overlaps);
	TSharedPtr<SVerticalBox> ToastBox, CornerBox, ThoughtBox;
	double LastWay = 200.;
	// UI-20261112 (Tom): the location card bottom left (S47LocationCards): its lines, seconds since it began (-1: none), the letters
	// and lines already ticked, and how far off the foot it stands (over the NOTED slip or a plain line when one is there)
	struct FPlaceCard { TArray<FString> L; double T = -1; int32 Ticked = 0, Returned = 0; float Lift = 0.f; } PlaceCard;
	float PlaceCardLift() const;
	void StepPlaceCard(float Dt);
	void PaintPlaceCard(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer) const;
	FS47MessageQueue Queue;
	void SyncToasts();
	// TOAST-PACING-20261124: seconds of play since the last "S47: toasts: ..." summary (every ten minutes)
	double ToastSummaryPlay = 0;
	void StepToastPacing(float Dt);
	TUniquePtr<FSlateBrush> WhiteBrush;
	TAttribute<FText> PromptAttr, AltAttr, ClockAttr;
	TAttribute<bool> ShowPromptAttr, ShowAimAttr;
	bool bFadeOn = false;
	float FadeAlpha = 0.f;
	FString FadeText;
	double Now = 0;
	FString ObjectiveText, ObjectiveHead, ObjectiveBody, ExamineText, SecondsText;
	bool NoteHeld() const;             // TASKS-TEN-20261113: a held scene hides the resting card
	float NoteT = -1.f;               // HUD-D-20261109: the task's card, seconds since the task changed (-1: not showing)
	uint32 NotebooksShut = 0;         // M7-HUD-20261109: SS47Notebook::Shut() when last looked at; the card comes in again once one closes
	bool bNoteAgain = false;          // a notebook (or its map) closed: bring the card in again as soon as nothing covers it
	FString Place;                    // where the player is (placeName), for the objective's tag
	float PlaceT = 0.f;
	FString HintKey;                  // the key hints shown, to rebuild them when they change
	FVector2D HintStillAt = FVector2D::ZeroVector; double HintStill = 0; // FEEL-TIERS-20261117: how long the player has stood still
	TSharedPtr<class SHorizontalBox> HintRow;
	FViewfinder Vf;
	float FlashT = 0.f;
	float FlashDur = 0.28f; int32 FlashKind = 0; // FELT-0212
	void PaintLiveFinder(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer, const FSlateRect& R) const; // FELT-0212
	// the NOTED slips: the one showing (its time on screen) and the ones waiting
	TArray<FString> Slips;
	float SlipT = -1.f;
	TSharedPtr<class SBox> SlipSlot;
	// HUD-20261108: the small gauges bottom right, the flashlight's battery as five strokes and the radio line with its wave, each
	// fading in and out; read from the game a few times a frame, painted over everything but the fade (S47HudGauges.h)
	struct FGauges { float BatteryA = 0.f, RadioA = 0.f; int32 Strokes = 0, Radio = 0, Channel = 1; bool bLow = false, bCalling = false; float Strength = 0.f;
		// HUD-D-20261109: the walkie line only while somebody sends: who is named on it, and how long the words of the last walkie
		// caption still come (its speaker from the caption's head, "WALKIE 1, DALE")
		FString Who, Speaker; float SpeechLeft = 0.f;
		// SAVE-SARO-20261108: the LOG FILED stamp, seconds since it was filed (-1: none), and whether the gauges may show now
		FString Filed; float FiledT = -1.f; bool bShown = false; } Gauges;
	void ReadGauges(float Dt);
	void PaintGauges(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer) const;
	// HUD-D-20261109: the segment clock top right (12 hours, AM and PM, the day under it), in the chosen HUD colour; no box
	FString WatchWords() const;
	FString DayWords() const;
	void PaintClock(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer) const;
	// STRESS-20261108: the darker edge, painted under the rest of the HUD (S47Stress.h)
	void PaintEdge(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer) const;
	void Rebuild();
	void ShowSlip();
	bool Playing() const;
	bool ModalOpen() const;
	static FVector2f EdgeInset(const FGeometry& G); // UI-TV-20261115: Settings > Picture > Screen edge, in G's units
};

namespace S47WidgetInput { bool SelfTest(TArray<FString>& Lines); }

// A paper (mock/document.html): the sheet large and a little turned over the blurred game, as it is
// written (typed, hand or printout; a photograph or a map is the picture), with the side panel: what
// it is, its title, its description (the transcript) and the actions (READ ALOUD with V when a reader
// has it, PUT IT DOWN with Esc). Lines that start with "~ " are pencil. Esc, E, Tab or the action
// puts it down; long papers scroll.
class SS47Document : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47Document) : _UI(nullptr) {}
		SLATE_ARGUMENT(FS47Doc, Doc)
		SLATE_ARGUMENT(TFunction<void()>, OnClose)
		SLATE_ARGUMENT(class US47UI*, UI) // the readers (Read document, Read description); none: no reading
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual ~SS47Document() override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

	static bool SelfTest(TArray<FString>& Lines);
	float DocumentTextScale() const { return TextScale; }

private:
	TFunction<void()> OnClose;
	struct FAction { FString Label, Key; TFunction<void()> Fn; TFunction<FString()> Live; TSharedPtr<FS47ReadingAction> Reading; };
	TArray<FAction> Actions;
	int32 Chosen = 0;
	float TextScale = 1.f;
	TSharedPtr<FS47ReadingAction> ReadDoc, ReadDesc;
	TSharedPtr<class SScrollBox> PageScroll;
	TSharedRef<SWidget> PageWidget(const FS47Doc& Doc);
	void Act(int32 I);
};

// (the notebook is SS47Notebook.h, ported from ui/UI.ts notebook)

// The receiver console (SARO / RX CONTROL 03, ui/RxConsole.ts): the spectrum, the four controls,
// the card and the action button, as the web version's .crt has them, drawn for the CRT's 4:3
// glass (SS47ScreenView puts it on the centre screen and sends it the mouse and the keys; without
// the room it stands over the game in a beige bezel). Edits the story's receiver directly.
class SS47Console : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47Console) : _Story(nullptr) {}
		SLATE_ARGUMENT(AS47Story*, Story)
		SLATE_ARGUMENT(TFunction<void()>, OnClose)
		SLATE_ARGUMENT(TFunction<void()>, OnClick)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	AS47Story* Story = nullptr;
	TFunction<void()> OnClose, OnClick;
	TSharedRef<SWidget> Control(const TCHAR* Label, TFunction<double()> Get, TFunction<void(double)> Set, double Min, double Max, TFunction<FString(double)> Fmt, bool bFine);
	bool Usable() const;
};

// The spectrum trace as a widget: the receiver console's and the centre CRT's picture. The trace
// is worked out on the web version's canvas (Canvas: 900 x 300 on the console, the CRT's 512 x 384)
// and stretched to the widget, as the browser stretches the canvas to its box.
class SS47Spectrum : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SS47Spectrum) : _Story(nullptr), _Canvas(FVector2D::ZeroVector) {}
		SLATE_ARGUMENT(AS47Story*, Story)
		SLATE_ARGUMENT(FVector2D, Size)
		SLATE_ARGUMENT(FVector2D, Canvas)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return Size; }
	static void Paint(const AS47Story* Story, const FGeometry& G, FSlateWindowElementList& Out, int32 Layer, const FSlateBrush* White, FVector2D Canvas = FVector2D::ZeroVector);

private:
	AS47Story* Story = nullptr;
	FVector2D Size = FVector2D(900, 300), Canvas = FVector2D::ZeroVector;
	TUniquePtr<FSlateBrush> WhiteBrush;
};

// The operations terminal (SARO OPERATIONS SYSTEM V4.2, ui/Terminal.ts): the output with the
// command line under it, the commands as buttons, LOG OUT. Esc or LOGOUT closes. On the west desk's
// CRT through SS47ScreenView, the line taking the keys.
class SS47Ops : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47Ops) : _Story(nullptr) {}
		SLATE_ARGUMENT(AS47Story*, Story)
		SLATE_ARGUMENT(TFunction<void()>, OnClose)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	/** The command line (the screen view gives it the keys). */
	TSharedPtr<SWidget> Line() const;
	/** TUNE-SHOTS-20261203: a command run as if typed and entered (AS47HUD::OpenOps's RunFirst, the picture test's SHOW LOG). */
	void RunCommand(const FString& Cmd) { Exec(Cmd); }

	virtual FReply OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	static bool SelfTest(TArray<FString>& Lines);

private:
	AS47Story* Story = nullptr;
	TFunction<void()> OnClose;
	FString Text;
	TSharedPtr<SScrollBox> Scroll;
	TSharedPtr<class SEditableText> Input;
	TSharedPtr<class SWrapBox> Buttons;
	TArray<FString> PadCommands;
	int32 PadCommand = INDEX_NONE;
	void Exec(const FString& Cmd);
	void RebuildButtons();
};

// A CRT's picture for SS47Console and SS47Ops: the phosphor's dark green, the tube darker at its
// edges with a faint green rim, the scan lines over everything and the glass's round corners.
// Without the room (bBezel) it also has the web version's beige bezel and its shadow.
class SS47CrtGlass : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47CrtGlass) : _bBezel(false), _Radius(22.f), _Ring(14.f), _Edge(2.f), _Scan(0.22f) {}
		SLATE_ARGUMENT(bool, bBezel)
		SLATE_ARGUMENT(float, Radius)   // the glass's corners, mockup px
		SLATE_ARGUMENT(float, Ring)     // the bezel: its beige ring and the darker edge round it
		SLATE_ARGUMENT(float, Edge)
		SLATE_ARGUMENT(float, Scan)     // the scan lines' darkness
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	// the glass keeps its clicks (over the game, a click beside it closes the screen)
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }

private:
	bool bBezel = false;
	float Radius = 22.f, Ring = 14.f, Edge = 2.f, Scan = 0.22f;
	FSlateRect Glass(const FGeometry& G) const;
};

// The card at the end of the prologue.
class SS47EndCard : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47EndCard) {}
		SLATE_ARGUMENT(TArray<FString>, Lines)
		SLATE_ARGUMENT(TFunction<void()>, OnAgain)
		SLATE_ARGUMENT(TFunction<void()>, OnQuit)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
};
