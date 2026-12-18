#pragma once

#include "CoreMinimal.h"
#include "S47Docs.h"
#include "S47Story.h"
#include "S47UI.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SScrollBox;
class UTexture2D;
struct FSlateBrush;
struct FS47NbArt; // FIELDNOTEBOOK-ART-20261118: the notebook's pictures (SS47Notebook.cpp), or none
class SS47FieldMap;
struct FS47ReadingAction;
namespace S47NbUnease { struct FLook; } // NOTEBOOK-NOW-20261122 (S47NotebookUnease.h)

// The journal (ui/UI.ts notebook) as the approved mockup has it (mock/notebook.html): a leather
// notebook open over the blurred game, two lined pages on a spiral, and coloured paper tabs down
// the right-hand edge: TASKS, NOTES, FINDINGS, PAPERS, ALBUM, MAP, KIT, PEOPLE and CONTROLS, and the
// case BOARD, which opens its own screen. The left page lists a tab's entries, the right page shows
// the chosen one (a drawing of the kit, a paper, a finding, a face); the map lies across the spread.
// Q and E turn the tabs, the arrows choose, Enter opens, V reads aloud, Tab or Esc closes; the mouse
// clicks the tabs and the entries and the wheel scrolls. The last tab used is kept (UI.NbTab). The
// hand in Reenie Beanie, the typed in Special Elite, as style.css .notebook has them.
class SS47Notebook : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47Notebook) : _UI(nullptr) {}
		SLATE_ARGUMENT(US47UI*, UI)
		SLATE_ARGUMENT(TArray<FS47Task>, Tasks)
		SLATE_ARGUMENT(TArray<FString>, Notes)
		SLATE_ARGUMENT(TArray<FS47Doc>, Docs)
		SLATE_ARGUMENT(TFunction<void(const FS47Doc&)>, OnDoc)
		SLATE_ARGUMENT(FString, Heading)
		SLATE_ARGUMENT(TFunction<void()>, OnBoard)
		SLATE_ARGUMENT(FS47NbExtras, Extras)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual ~SS47Notebook() override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override;
	// the CONTROLS page built again when a key is bound anew (S47Keys::Changes)
	virtual void Tick(const FGeometry& G, const double Now, const float Dt) override;
	// The survey sheet on the MAP tab (Freeform): the left stick moves it, the wheel and LT/RT zoom it.
	virtual FReply OnAnalogValueChanged(const FGeometry& G, const FAnalogInputEvent& E) override;
	virtual FReply OnMouseWheel(const FGeometry& G, const FPointerEvent& E) override;
	void Show(const FString& T);

	// the excerpt a finding shows on its line (UI.ts excerpt), for the tests too
	static FString Excerpt(const FS47Doc& D);
	// the keys on a notebook made of sample pages (Q and E, the arrows, Enter)
	static bool SelfTest(TArray<FString>& Lines);
	// M7-HUD-20261109: how many notebooks opened in the game have closed since it started, so that the HUD can bring the task's card in
	// again (SS47Hud). A notebook made for a test has no UI and is not counted.
	static uint32 Shut();
	// D45-20261110 (Tom: open on a plain to-do list): the page a notebook opens on: NOW when Freeform's NOW has a line not shown before
	// (FS47NbNowLine::bNew), otherwise Last (the page used last, if this notebook has it). And the head over a group of NOW's lines:
	// DO FIRST, TONIGHT, WHEN YOU CAN, DONE TONIGHT (empty for the next step, which has the red arrow).
	static FString OpenOn(const FS47NbExtras& Ex, const FString& Last);
	static FString NowHead(const FString& Group);
	// NOTEBOOK-R2-20261119 (critic round 2, «new since last look»): an EVENTS line's key among S47TonightNote::Seen()'s keys (session
	// only, like NOW's NEW: the night log saves no read state). A game begun or loaded counts its events seen at first (US47Flow).
	static FString EventKey(const FS47NbEvent& E);

private:
	TWeakObjectPtr<US47UI> UI;
	// FIELDNOTEBOOK-ART-20261118 (Docs/Design/World/FieldNotebook): the book, paper, tabs, sheets and Kit drawings when they are
	// staged (Tools/webexport/fieldnotebook_art.py), loaded once a session; each one missing leaves its flat drawing. The tests set
	// ArtOverride to pictures of their own.
	TSharedPtr<const FS47NbArt> Art;
	static TSharedPtr<const FS47NbArt> ArtOverride;
	// NOTEBOOK-NOW-20261122 (Tom 22 November, A16 b; S47NotebookUnease.h): the book's unease as it opened: the coffee rings and the
	// margin's pencil under the pages, the hand's tremor, the false starts on NOW. Clean in week 1, in Story and with
	// s47.notebook.Unease 0. (A16 a, the note to self at the top of NOW, is drawn in Build from NOW's next row.)
	TSharedPtr<const S47NbUnease::FLook> Unease;
	const FSlateBrush* TabBrush(const FString& Id, const FLinearColor& Paper) const; // the tab's sheet: dark blue when it is the open one
	FLinearColor TabTint(const FString& Id) const;
	UTexture2D* KitPicture(const FS47KitItem& K, bool* bIcon = nullptr) const;     // its drawing by stable id, else the old kit drawing
	TSharedRef<SWidget> NbTape(float W, float H, float Deg) const;                  // a strip of tape (the picture, or the flat strip)
	FString Tab = TEXT("tasks");
	TArray<FString> Order;       // the tabs this notebook has, top to bottom
	TFunction<void()> OnBoard;
	TFunction<void(const FS47Doc&)> OnDoc;
	FString Heading;
	TArray<FS47Task> Tasks;
	TArray<FString> Notes;
	TArray<FS47Doc> Photos, Findings, Papers, AllPapers;
	TArray<FS47NbWorkItem> AllWorkItems;
	FString PaperQuery;
	int32 EvKind = INDEX_NONE, EvPhrase = INDEX_NONE; // D48-20261110 (D46-19): the entry being made on the EVENTS page
	FString EvDone;
	bool bShowHistory = false;
	int32 WhatShown = 0; // NOTEBOOK-20261118: the lines of WHAT the THEM page drew last (the kinds and places met), for the tests
	void FilterDocuments(const FString& Query);
	void FilterWork();
	// PT-NOTEBOOK-20261109 (Freeform): NOW's rows, each a line of the note (X.Now) or, under an open fold, one of the work items (the job
	// cards, the cases waiting); the night each paper belongs to (its "DAY n" stamp, or the one before it), newest night first.
	// TOM-DONE-20261117 (Tom, d98: DONE TONIGHT shrunk): Done > 0 is the one struck line «Done tonight: N» standing for the night's done
	// lines while the history is hidden (Show history lists them in full)
	// NOTEBOOK-R2-20261119 (critic round 2: NOW one instruction): More > 0 is the one line «+N more» standing for YOUR OWN TIME and the
	// OPEN MATTERS while they are folded (OpenFolds "more"); Enter opens them under it
	struct FNowRow { int32 Line = INDEX_NONE, Item = INDEX_NONE, Done = 0, More = 0; };
	TArray<FNowRow> NowRows;
	TSet<FString> OpenFolds;
	TMap<FString, int32> DocNight;
	void FilterNow();
	static bool Foldable(const FS47NbNowLine& N); // NOTEBOOK-R2-20261119: a NOW line folded under «+N more» (not pinned, not new)
	// NOTEBOOK-R2-20261119: what a tab has that has not been looked at: papers and findings unread (the saved read marks, X.EntryRead),
	// EVENTS lines not seen this session; the side tab KNOWLEDGE counts its findings and events
	int32 Unread(const FString& TabId) const;
	bool EventSeen(const FS47NbEvent& E) const;
	void MarkEventsSeen();
	bool bEvForm = false;        // NOTEBOOK-R2-20261119: EVENTS' record form open on the right page (+ LOG / Enter); otherwise the log
	TArray<bool> KitNeeds;       // NOTEBOOK-R2-20261119: the grouped kit's lines that need the player now, sorted first
	bool IsNow() const { return X.bNow && Tab == TEXT("tasks"); }
	const FS47NbWorkItem* ChosenWork() const; // NOW: the work item of the chosen row, if it has one
	FS47NbExtras X;
	TMap<FString, int32> Sel;    // the chosen entry on each tab
	uint32 KeysShown = 0;        // S47Keys::Changes() when the CONTROLS page was built
	uint32 PadShown = 0;         // active input when the control pages were built

	// the spread: the left page, the right page, a sheet across both (the map), the actions at the foot
	TSharedPtr<SBox> LeftSlot, RightSlot, SpreadSlot, UseSlot, SectionSlot;
	TSharedPtr<SScrollBox> LeftScroll, RightScroll;
	TArray<TSharedPtr<SWidget>> Entries;   // the entries that can be chosen, in order (scrolled into view)
	TSharedPtr<FS47ReadingAction> Reading; // V: what this spread reads aloud
	bool bRightIsEntries = false;          // the album's right page holds entries too
	TSharedPtr<SS47FieldMap> FieldMap;     // Freeform's survey sheet, while the MAP tab shows it

	void Close();
	void Build();                // the spread for Tab
	void BuildRight();           // the right page for the chosen entry, and the actions
	int32 Count() const;         // how many entries the tab has to choose from
	int32 Columns() const;       // and how many to a row
	bool KitGrouped() const;     // INVENTORY-VIEW-20261114: the kit page as Freeform's groups (a line each), not the drawings
	int32 Chosen() const { const int32* S = Sel.Find(Tab); return S ? *S : 0; }
	void Choose(int32 I);
	void ScrollToChosen(bool bAnimate);
	void Activate();             // Enter: what the chosen entry opens
	FString MainTab() const;
	TArray<TPair<FString, const TCHAR*>> Sections() const;
	void Section(int32 Dir);
	void RevealHint();
	bool PinChosen();            // TASKS-TEN-20261113 (change 10): F2 / RS on a NOW row: pin it ("this is what I am doing"), again to take it off
	void Turn(int32 Dir);        // Q and E: the tab before or after
	void Press(const FKey& Key); // the notebook closed, the game's own key (C raises the camera, F the light)
	void Scroll(float By);
	TSharedRef<SWidget> Entry(int32 I, const TSharedRef<SWidget>& Content, bool bCard = false);
	TSharedRef<SWidget> TabStack();
	TSharedRef<SWidget> UseRow(const TArray<TTuple<FString, FString, TFunction<void()>>>& Acts);

	// ui/album.ts: the free prints, and one of them opened big over the notebook (big()), with the
	// previous and the next beside it; putting it back leaves the album open
	TOptional<FS47AlbumView> Album;
	int32 Big = INDEX_NONE;
	TSharedPtr<SBox> BigSlot;
	TSharedRef<SWidget> Print(int32 I, float W, bool bBig);
	void ShowBig(int32 I);
	void CloseBig();
	FString DiscardLabel() const;
	void DiscardBig();
	bool PinBig(); // PHOTO-WALL-20261124
	bool bDiscardArmed = false;
};
