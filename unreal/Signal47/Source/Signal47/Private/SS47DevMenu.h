#pragma once

#include "CoreMinimal.h"
#include "Input/Reply.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "SS47Dev.h" // FS47DevEntry

// DEV-MENU-20261203 (Tom: "the dev menu should look more like the attached picture: clearer, easier to see what you are doing"):
// F10 as a compact panel docked at the right edge, the night going on visibly behind it. A header band with the menu's name; a line
// with the build (left), the page (centre) and the place in the page ("8/16", right); one row per line, each with a small drawn icon,
// its words, and ">" for a page under it or the value a setting holds now (ON / OFF, x15, ...); the selected row is a full-width amber
// bar; the keys at the foot. Three levels: the main page (categories), a category's groups, a group's lines. Typing searches every
// line from any page. The registry (FS47DevEvents) is untouched: every line runs the same function as before, and the tests that find
// lines by group and label find them as before.
class SS47DevMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47DevMenu) {}
		SLATE_ARGUMENT(TArray<FS47DevEntry>, Entries)
		SLATE_ARGUMENT(TFunction<void()>, OnBack)
		SLATE_ARGUMENT(FString, Note)
		// A setting that opened this panel again comes back on its own group, with the cursor on itself.
		SLATE_ARGUMENT(FString, InitialGroup)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override;
	virtual FReply OnKeyChar(const FGeometry& G, const FCharacterEvent& E) override;
	virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override;
	virtual FReply OnMouseWheel(const FGeometry& G, const FPointerEvent& E) override;
	// the list shows whole rows only: how many fit is read from its height each frame
	virtual void Tick(const FGeometry& G, const double Time, const float Dt) override;

	// The category a group stands under (by the start of its name; one not listed: the last, MORE).
	static int32 CategoryOf(const FString& Group);
	static int32 CategoryCount();
	static FString CategoryName(int32 Cat);
	// DEV-MENU2: a big category is split once more (Events, Places, Graphics, Figures); INDEX_NONE where a category has no parts.
	static int32 SubOf(int32 Cat, const FString& Group);
	static FString SubName(int32 Cat, int32 Sub);
	// A line that says what it is set to ("Speed: x15", "Natural rhythm: ON"): its name and its value apart.
	static bool IsSetting(const FString& Label, const FString& Note, FString* Name = nullptr, FString* Value = nullptr);
	static bool SelfTest(TArray<FString>& Out);
	// For -S47DevMenuTest and -S47DevMenuShot: what the panel holds now, the keys as the keyboard gives them, and the main page.
	FString State() const;
	void TestKey(const FKey& K);
	void TestType(const FString& Text);
	void ToMain();

private:
	enum ELevel : int32 { LMain = 0, LCategory = 1, LGroup = 2, LSearch = 3, LSub = 4 };
	enum ERow : int32 { RCategory, RGroup, RRecent, REntry, RHeader, RSub, RInfo }; // RHeader and RInfo cannot be chosen
	struct FRow { int32 Kind = REntry; FString Label, Value; int32 Index = INDEX_NONE; int32 Icon = 0; bool bSetting = false, bLocked = false; };
	struct FPage { int32 Level = LMain, Cat = INDEX_NONE, Sub = INDEX_NONE; FString Group; bool bRecent = false; FString Key; };

	TArray<FS47DevEntry> Entries;
	TArray<FString> Hay; // lower case, one per entry
	TArray<int32> EntryCat, EntrySub;
	TFunction<void()> OnBack;
	FString NoteText, Build;
	FPage Page, BeforeSearch;
	FString Search;
	TArray<FRow> Rows;
	int32 Sel = INDEX_NONE, Hidden = 0;
	// the rows shown: from Top, as many whole rows as fit (Fit, with a "more" line above or below taking a row of its own)
	int32 Top = 0, Fit = 14, Shown = 0;
	bool bMoreUp = false, bMoreDown = false;
	TSharedPtr<class SVerticalBox> List;
	TSharedPtr<class SBox> ListArea;
	TSharedPtr<class SBox> PanelBox; // the panel itself (a right click goes back only over it)

	void Show(const FPage& To);
	void Rebuild();
	void Layout(bool bFollowSel = true);
	bool CanPick(int32 Row) const;
	static float RowHeight(); // one row, every kind, in Slate units
	void Scroll(int32 By);
	FString KeyOf(int32 Row) const;
	void Move(int32 Dir);
	void Enter();
	void Back();
	void Change();
	void Choose(int32 Row);
	int32 Selectable() const;
	int32 SelPos() const;
	FString PageTitle() const;
	FString Crumbs() const;
	FString NoteLine() const;
	void Remember() const;
};

// The small icons at the left of the rows, drawn here (no image files).
class SS47DevIcon : public SLeafWidget
{
public:
	enum EKind : int32 { Clock, Page, Event, Eye, Hive, Star, Player, Look, Speaker, Pin, Camera, More, Recent, Play, Slider, Lock, Folder, Signal };
	SLATE_BEGIN_ARGS(SS47DevIcon) : _Kind(Play), _Size(20.f) {}
		SLATE_ARGUMENT(int32, Kind)
		SLATE_ARGUMENT(float, Size) // mockup pixels
		SLATE_ATTRIBUTE(FLinearColor, Color)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs) { Kind = InArgs._Kind; Size = InArgs._Size; Color = InArgs._Color; }
	virtual FVector2D ComputeDesiredSize(float) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	int32 Kind = Play;
	float Size = 20.f;
	TAttribute<FLinearColor> Color;
};
