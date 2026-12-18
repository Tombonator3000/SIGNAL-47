#pragma once

#include "CoreMinimal.h"
#include "S47Saves.h"
#include "Widgets/SCompoundWidget.h"

class US47UI;
class SOverlay;
struct FSlateBrush;

// ui/SaveMenu.ts: the case menus. Load a save, save to one of the case's manual slots, or pick a
// case slot for a new night. Overwriting and deleting ask first.
//
// In the approved look (load.png): three case cards side by side, each with its picture, the
// play time, the chapter, the place and when it was saved, and the case's saves listed under it
// to choose from; an empty case shows NO TAPE. Saving shows the case's three manual saves the
// same way. Left and right go between the cards, up and down between a case's saves, Enter
// loads (or saves, or starts the night), Delete erases, Escape goes back; the mouse chooses by
// hovering and clicking.
struct FS47SaveMenuOpts
{
	bool bNewFreeform = false;
	FString Mode;                                    // 'load' | 'save' | 'new'
	TArray<FS47SaveMeta> Metas;
	int32 ActiveCase = 0;                            // 0: null
	FString Block;                                   // save mode: why saving is not possible right now
	// SAVE-SARO-20261108: a Freeform save menu. Blocked, it offers no save at all (the station rule, S47SaroSave.h); Note is the line
	// under the cards when it can save (empty: the Story's own line)
	bool bFreeform = false;
	FString Note;
	bool bFallback = false;                          // the photo store could not be used
	TFunction<void(const FS47SaveMeta&)> OnLoad;
	// PT159-INPUT-20261121 (playtest of 0.9.159: a save was loaded on one click): a game is in progress, so a load asks first
	// ("Load SAVE n? Unsaved progress since the last save is lost.", LOAD / CANCEL with CANCEL chosen)
	bool bConfirmLoad = false;
	TFunction<TOptional<FS47SaveMeta>(int32 Slot, FString& OutError)> OnSave;
	TFunction<bool(const FS47SaveMeta&, FString& OutError)> OnDelete;
	TFunction<void(int32 CaseId)> OnNewCase;
	TFunction<void()> OnBack;
	// SAVE-SAFETY-20261117: 'new': the case to ask about at once (its saves are archived, the question says so); 0: none
	int32 AskCase = 0;
	// 'load': LOAD CASE -> ARCHIVE, the cases put away and how one is moved back (OutCase: where it went); Refresh reads the lists again
	TArray<FS47ArchivedCase> Archive;
	TFunction<bool(const FS47ArchivedCase& A, int32& OutCase, FString& OutError)> OnRestore;
	TFunction<void(TArray<FS47SaveMeta>& OutMetas, TArray<FS47ArchivedCase>& OutArchive)> OnRefresh;
};

namespace S47SaveMenu
{
	// saveMenu(ui, o): opens the menu as the UI's modal
	void Open(US47UI* UI, const FS47SaveMenuOpts& O);
	FString When(double Ms);                          // "Oct 22, 14:05" (en-US, 24 hours, local time)
	FString KindName(const FS47SaveMeta& M);          // AUTOSAVE 1, SAVE 2
	// SAVE-SAFETY-20261117: "CASE 2 (DAY 4)" (the newest save's day, else its chapter), and the question NEW GAME asks over a case
	FString CaseLabel(int32 CaseId, const TArray<FS47SaveMeta>& Metas);
	FString ArchiveQuestion(int32 CaseId, const TArray<FS47SaveMeta>& Metas);
	// SAVE-VHS-20261122: the tape rack's words. The spine's label ("NIGHT 4 · SARO · 02:14"; the chapter for an old save), the sleeve's
	// synopsis (the save's own, else a line from its chapter and date), the tape counter ("0:42:17": the play time, else the clock),
	// and whether a save reads as a chewed tape (nothing in it is readable: it cannot be played).
	FString TapeLabel(const FS47SaveMeta& M, bool bCasePrefix = false);
	FString SynopsisOf(const FS47SaveMeta& M);
	FString Counter(const FS47SaveMeta& M);
	bool Chewed(const FS47SaveMeta& M);
	bool Vhs();                                       // s47.ui.SaveVhs (0: the old cards exactly)
	// SAVE-VHS-POLISH-20261123: s47.ui.SaveVhsPolish (1: the tape rack made to read at 1080p: white spine labels in marker, the chosen
	// tape pulled out with its shadow, green VCR OSD and scan lines, the synopsis in the notebook's pen, a red AUTO sticker, a chewed tape
	// with its tape spilling out and snow on the screen; 0: the rack exactly as d174)
	bool VhsPolish();
	// the polished spine label's room for words in mockup pixels at 16:9: the rack's 724 (1600 less the margins, the CRT and the gap) less
	// its frame (2 x 12), the slide's room (56), the ribs (2 x 16), the sticker with its gaps (88), the label's padding (18) and its tilt (5)
	constexpr float PolishLabelW = 490.f;
	constexpr float PolishLabelPx = 40.f;             // the spine's marker hand
}

class SS47SaveMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47SaveMenu) : _UI(nullptr) {}
		SLATE_ARGUMENT(US47UI*, UI)
		SLATE_ARGUMENT(FS47SaveMenuOpts, Opts)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override;
	virtual FNavigationReply OnNavigation(const FGeometry& G, const FNavigationEvent& E) override;
	virtual void Tick(const FGeometry& G, const double InCurrentTime, const float InDeltaTime) override;

private:
	TWeakObjectPtr<US47UI> UI;
	FS47SaveMenuOpts O;
	TArray<FS47SaveMeta> Metas;
	int32 Card = 0, Row = 0;           // the card chosen (0..2) and the save in it
	bool bArchive = false;             // SAVE-SAFETY-20261117: LOAD CASE -> ARCHIVE is shown
	int32 ArcRow = 0;
	TArray<FS47ArchivedCase> Archive;
	TSharedRef<SWidget> ArchiveWidget();
	void ToggleArchive();
	void Restore();
	FString Status;
	bool bStatusWarn = false;
	// a question over the cards (confirmIn), so nothing is overwritten or deleted by one stray key
	struct FAsk { FString Text, Yes; TFunction<void()> Act; };
	TOptional<FAsk> Ask;
	// PT159-INPUT-20261121: the question's chosen answer (its yes, or CANCEL); left, right, up, down and Tab choose, Enter answers
	bool bAskYes = true;
	void AnswerAsk();

	bool Saving() const { return O.Mode == TEXT("save"); }
	int32 SaveCase() const { return O.ActiveCase ? O.ActiveCase : 1; }
	// what a card holds: a case's saves, newest first (load, new), or the save in a manual slot (save)
	TArray<FS47SaveMeta> CardMetas(int32 C) const;
	const FS47SaveMeta* Shown(int32 C) const;          // the save the card shows: the one chosen in it, else its newest
	void Render();
	// SAVE-VHS-20261122: the tape rack. RackIdx: the rack's rows as indexes into Metas (INDEX_NONE: a blank tape), rebuilt when a card or the
	// saves change (never per frame); Slide: each tape's eased offset out of the rack; NoiseT: seconds since the selection moved (-1: still).
	bool bVhs = false;
	TArray<int32> RackIdx;
	TArray<float> Slide;
	double NoiseT = -1;
	double PlayT = -1;                 // SAVE-VHS2-20261122: seconds since a tape was chosen, for the blue PLAY screen (-1: over)
	TArray<FText> RowLabelT, RowNumT;  // the rack's words, made when the selection or the saves change (never per frame)
	FText SleeveT, SleeveHeadT, ScreenNoteT;
	FString CounterS;
	const FSlateBrush* ThumbBrush = nullptr;
	bool StackNav() const { return bVhs && O.Mode != TEXT("load"); } // save and new: the rack is the slots (the cases), up and down choose
	void Rebuild();
	int32 SelIdx() const;
	const FS47SaveMeta* TapeMeta(int32 I) const;
	const FS47SaveMeta* SelMeta() const { return TapeMeta(SelIdx()); }
	TSharedRef<SWidget> VhsBody();
	TSharedRef<SWidget> TapeRow(int32 I);
	// SAVE-VHS-POLISH-20261123: the polished rack (s47.ui.SaveVhsPolish, read when the menu is drawn). The rack is an overlay of fixed rows so
	// the chosen tape can be painted last, its shadow over the tape under it (RaiseTape moves its row to the top when the choice moves, not per
	// frame); CounterT: the counter's words, made with the others
	bool bPolish = false, bRaise = false;
	FText CounterT;
	TSharedPtr<SOverlay> RackOv;
	TArray<TSharedPtr<SWidget>> RowW;
	TSharedRef<SWidget> PolishBody(const TSharedRef<SWidget>& HeadW);
	TSharedRef<SWidget> PolishTape(int32 I);
	void RaiseTape();
	void PlayTape(const TCHAR* Name, float Gain, float Rate);
	TSharedRef<SWidget> CardWidget(int32 C);
	void Pick(int32 C, int32 R);
	void Activate();
	void Erase();
	void Confirm(const FString& Text, const FString& Yes, TFunction<void()> Act, bool bYesFirst = true);
	void Close(bool bSilent = false);
public:
	// the load's question without the game (-S47SelfTest): CANCEL first, then LOAD loads once
	static bool SelfTest(TArray<FString>& Lines);
};
