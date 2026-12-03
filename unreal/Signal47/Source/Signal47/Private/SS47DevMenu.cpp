#include "SS47DevMenu.h"
#include "S47Theme.h"
#include "S47Saves.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47DevMenu, Log, All);

namespace S47DevMenuLocal
{
	// The main page, in its order: each category takes the groups whose names start with one of its words (the first category that
	// has one wins, so a narrower word stands in an earlier category: "Farm lights" before "Farm", "Station 01" before "Station").
	// A group nobody listed stands under the last, More, and is logged when the panel opens.
	// DEV-MENU2: a big category has parts, each taking its groups by the same rule; a part with no words (the last) takes the rest.
	struct FSub { const TCHAR* Name; TArray<const TCHAR*> Starts; };
	struct FCat { const TCHAR* Name; int32 Icon; TArray<const TCHAR*> Starts; TArray<FSub> Subs; };
	const TArray<FCat>& Cats()
	{
		static const TArray<FCat> All = {
			{ TEXT("Time & Night"), SS47DevIcon::Clock, { TEXT("Run the night"), TEXT("Time"), TEXT("First hour"), TEXT("Moon") } },
			{ TEXT("Tonight & Pages"), SS47DevIcon::Page, { TEXT("Tonight"), TEXT("Map and night log"), TEXT("Ward"), TEXT("Evidence dossier"), TEXT("Answer"), TEXT("Tape"), TEXT("Enlarger"),
				TEXT("No pinboard"), TEXT("Case board"), TEXT("Economy"), TEXT("Reyes:") } },
			{ TEXT("Events & Visits"), SS47DevIcon::Event, { TEXT("Night events"), TEXT("Unease"), TEXT("First big night"), TEXT("Week case"), TEXT("Late cases"), TEXT("Marks and visits"),
				TEXT("Indoors:"), TEXT("Taken:"), TEXT("Afterwards"), TEXT("Highway"), TEXT("UFO encounters"), TEXT("Anywhere:"), TEXT("Scenario"), TEXT("Event scripts"), TEXT("Door loop"),
				TEXT("Photo moments"), TEXT("Massive light"), TEXT("Director:"), TEXT("No line of their own") },
				{ { TEXT("Night events"), { TEXT("Night events"), TEXT("First big night"), TEXT("Unease") } },
				  { TEXT("Visits & marks"), { TEXT("Marks and visits"), TEXT("Afterwards"), TEXT("Anywhere:"), TEXT("Photo moments"), TEXT("Massive light") } },
				  { TEXT("Highway & encounters"), { TEXT("Highway"), TEXT("UFO encounters") } },
				  { TEXT("Indoors & taken"), { TEXT("Indoors:"), TEXT("Taken:") } },
				  { TEXT("Cases & weeks"), { TEXT("Week case"), TEXT("Late cases"), TEXT("Scenario") } },
				  { TEXT("Scripts & director"), { TEXT("Event scripts"), TEXT("Director:"), TEXT("Door loop"), TEXT("No line of their own") } },
				  { TEXT("Other events"), {} } } },
			{ TEXT("Anchors & Gaze"), SS47DevIcon::Eye, { TEXT("Farm lights"), TEXT("Farm gate"), TEXT("Attention"), TEXT("Eye glint") } },
			{ TEXT("Hive & Lures"), SS47DevIcon::Hive, { TEXT("Hive"), TEXT("Low lights"), TEXT("Lights over") } },
			{ TEXT("Figures & Sky"), SS47DevIcon::Star, { TEXT("Aliens"), TEXT("Roswell"), TEXT("Tripo new"), TEXT("Tripo 5"), TEXT("Sky"), TEXT("UFO formations"), TEXT("Reach and skies") },
			{ { TEXT("Figures"), { TEXT("Aliens"), TEXT("Roswell"), TEXT("Tripo") } }, { TEXT("Sky & lights"), { TEXT("Sky"), TEXT("UFO formations"), TEXT("Reach and skies") } },
			  { TEXT("Other"), {} } } },
			{ TEXT("Player & Gear"), SS47DevIcon::Player, { TEXT("Gear near"), TEXT("Visible gear"), TEXT("Physics"), TEXT("Truck"), TEXT("SARO SEC-7"), TEXT("INVASION"), TEXT("Wave shooter") } },
			{ TEXT("Graphics & Look"), SS47DevIcon::Look, { TEXT("Look"), TEXT("Caliche ground"), TEXT("Gas"), TEXT("FAB"), TEXT("Photo textures"), TEXT("Lamps"), TEXT("Weather"), TEXT("Station 01") },
			{ { TEXT("Look & grade"), { TEXT("Look"), TEXT("Gas") } }, { TEXT("Lamps & light"), { TEXT("Lamps") } },
			  { TEXT("Ground & textures"), { TEXT("Caliche ground"), TEXT("FAB"), TEXT("Photo textures"), TEXT("Station 01") } }, { TEXT("Weather"), { TEXT("Weather") } },
			  { TEXT("Other"), {} } } },
			{ TEXT("Audio & Radio"), SS47DevIcon::Speaker, { TEXT("Night sounds"), TEXT("Sideband"), TEXT("Dread sound"), TEXT("Indoor quiet"), TEXT("Animals"), TEXT("Television"), TEXT("Signal") } },
			{ TEXT("Places & Teleport"), SS47DevIcon::Pin, { TEXT("Places out"), TEXT("Town"), TEXT("Cemetery"), TEXT("Grange"), TEXT("School"), TEXT("Townsfolk"), TEXT("Visitors"),
				TEXT("Motel"), TEXT("Farm"), TEXT("Mail:"), TEXT("Station"), TEXT("SARO"), TEXT("Generator"), TEXT("First start"), TEXT("Screens"), TEXT("What the shops"), TEXT("World"),
				TEXT("Array work") },
				{ { TEXT("SARO"), { TEXT("SARO"), TEXT("Station"), TEXT("Generator"), TEXT("First start"), TEXT("Screens"), TEXT("Array work") } }, { TEXT("Farm"), { TEXT("Farm"), TEXT("Mail:") } },
				  { TEXT("Town"), { TEXT("Town"), TEXT("Cemetery"), TEXT("Grange"), TEXT("School"), TEXT("Townsfolk"), TEXT("Visitors"), TEXT("Motel"), TEXT("What the shops") } },
				  { TEXT("Other places"), {} } } },
			{ TEXT("Tests & Shots"), SS47DevIcon::Camera, { TEXT("Director"), TEXT("Tripo craft") } },
			{ TEXT("More"), SS47DevIcon::More, {} },
		};
		return All;
	}

	// Where the panel was left (in this run), and what was started last (between runs: Saved/S47DevRecent.txt, as the old screen kept it).
	struct FWhere { int32 Level = 0, Cat = INDEX_NONE, Sub = INDEX_NONE; FString Group; bool bRecent = false; FString Key; bool bSet = false; };
	FWhere GWhere;
	TArray<FString> GRecent; bool bRecentRead = false;
	constexpr int32 MostRecent = 10, MostShown = 140;
	FString RecentFile() { return FPaths::ProjectSavedDir() / TEXT("S47DevRecent.txt"); }
	FString RecentKey(const FS47DevEntry& D) { return D.Group + TEXT("\t") + D.Label; }
	void ReadRecent()
	{
		if (bRecentRead) return;
		bRecentRead = true;
		FFileHelper::LoadFileToStringArray(GRecent, *RecentFile());
		GRecent.RemoveAll([](const FString& S) { return S.IsEmpty(); });
		if (GRecent.Num() > MostRecent) GRecent.SetNum(MostRecent);
	}
	void RememberRecent(const FS47DevEntry& D)
	{
		const FString Key = RecentKey(D);
		GRecent.Remove(Key); GRecent.Insert(Key, 0);
		if (GRecent.Num() > MostRecent) GRecent.SetNum(MostRecent);
		FFileHelper::SaveStringArrayToFile(GRecent, *RecentFile());
	}
	bool Matches(const FString& LowerHay, const FString& Search)
	{
		TArray<FString> Words;
		Search.ToLower().ParseIntoArrayWS(Words);
		for (const FString& W : Words) if (!LowerHay.Contains(W, ESearchCase::CaseSensitive)) return false;
		return true;
	}

	// One row: the full-width amber bar when it is the one selected, a faint one under the pointer.
	class SS47DevRow : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47DevRow) : _Selected(false) {}
			SLATE_ATTRIBUTE(bool, Selected)
			SLATE_ARGUMENT(TFunction<void()>, OnHover)
			SLATE_ARGUMENT(TFunction<void()>, OnClick)
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs)
		{
			Selected = InArgs._Selected; OnHover = InArgs._OnHover; OnClick = InArgs._OnClick;
			ChildSlot[InArgs._Content.Widget];
		}
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			const FVector2f S = FVector2f(G.GetLocalSize());
			if (Selected.Get(false)) S47Theme::Fill(Out, Layer, G, FVector2f::ZeroVector, S, S47Theme::Amber(.92f));
			else if (IsHovered()) S47Theme::Fill(Out, Layer, G, FVector2f::ZeroVector, S, S47Theme::Amber(.10f));
			return SCompoundWidget::OnPaint(Args, G, Cull, Out, Layer + 1, Style, bParentEnabled);
		}
		virtual void OnMouseEnter(const FGeometry& G, const FPointerEvent& E) override { SCompoundWidget::OnMouseEnter(G, E); if (OnHover) OnHover(); }
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override
		{
			if (E.GetEffectingButton() != EKeys::LeftMouseButton || !OnClick) return FReply::Unhandled();
			OnClick();
			return FReply::Handled();
		}
		virtual FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override { return FCursorReply::Cursor(EMouseCursor::Hand); }

	private:
		TAttribute<bool> Selected;
		TFunction<void()> OnHover, OnClick;
	};

	// DEV-MENU2: the list's bar at its right edge, amber, 4 px: the track faint, the part shown bright; nothing when all rows fit.
	class SS47DevBar : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47DevBar) {}
			SLATE_ARGUMENT(TFunction<FVector3f()>, Span) // first shown, how many shown, how many in all
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { Span = InArgs._Span; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(4 * S47Theme::U, 8); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector3f S = Span ? Span() : FVector3f::ZeroVector;
			if (S.Z <= 0 || S.Y >= S.Z) return Layer;
			const FVector2f Size = FVector2f(G.GetLocalSize());
			S47Theme::Fill(Out, Layer, G, FVector2f::ZeroVector, Size, S47Theme::Amber(.16f));
			const float H = FMath::Max(Size.Y * S.Y / S.Z, 10.f * S47Theme::U), Y = (Size.Y - H) * FMath::Clamp(S.X / FMath::Max(1.f, S.Z - S.Y), 0.f, 1.f);
			S47Theme::Fill(Out, Layer + 1, G, FVector2f(0, Y), FVector2f(Size.X, H), S47Theme::Amber(.85f));
			return Layer + 1;
		}

	private:
		TFunction<FVector3f()> Span;
	};
}

// ---------- the icons ----------

FVector2D SS47DevIcon::ComputeDesiredSize(float) const { return FVector2D(Size * S47Theme::U, Size * S47Theme::U); }

int32 SS47DevIcon::OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	const FLinearColor C = Color.Get(S47Theme::Amber());
	// what is cut out of a shape (a pupil, a lens): the panel's night under a light icon, amber under a dark one (the selected bar)
	const FLinearColor Cut = C.R + C.G + C.B < .6f ? S47Theme::Amber(.92f) : S47Theme::Night(.95f);
	const float S = FMath::Min(G.GetLocalSize().X, G.GetLocalSize().Y);
	auto R = [&](float X, float Y, float W, float H, const FLinearColor& Col) { S47Theme::Fill(Out, Layer, G, FVector2f(X * S, Y * S), FVector2f(FMath::Max(1.f, W * S), FMath::Max(1.f, H * S)), Col); };
	auto F = [&](float X, float Y, float W, float H) { R(X, Y, W, H, C); };
	auto T = [&](float Ax, float Ay, float Bx, float By, float Cx, float Cy) { S47Theme::Triangle(Out, Layer, G, FVector2f(Ax * S, Ay * S), FVector2f(Bx * S, By * S), FVector2f(Cx * S, Cy * S), C); };
	auto Frame = [&](float X, float Y, float W, float H, float Th) { F(X, Y, W, Th); F(X, Y + H - Th, W, Th); F(X, Y, Th, H); F(X + W - Th, Y, Th, H); };
	switch (Kind)
	{
	case Clock: Frame(.1f, .1f, .8f, .8f, .12f); F(.45f, .24f, .1f, .3f); F(.45f, .46f, .26f, .1f); break;
	case Recent: Frame(.14f, .14f, .76f, .76f, .11f); F(.47f, .28f, .1f, .26f); F(.47f, .46f, .22f, .1f); T(0.f, .02f, .36f, .02f, 0.f, .38f); break;
	case Page: Frame(.18f, .05f, .64f, .9f, .1f); F(.32f, .27f, .36f, .08f); F(.32f, .45f, .36f, .08f); F(.32f, .63f, .24f, .08f); break;
	case Event: T(.5f, .04f, .96f, .5f, .04f, .5f); T(.04f, .5f, .96f, .5f, .5f, .96f); R(.45f, .26f, .1f, .3f, Cut); R(.45f, .63f, .1f, .1f, Cut); break;
	case Eye: T(.02f, .5f, .5f, .16f, .98f, .5f); T(.02f, .5f, .98f, .5f, .5f, .84f); R(.38f, .38f, .24f, .24f, Cut); break;
	case Hive: F(.06f, .54f, .4f, .38f); F(.54f, .54f, .4f, .38f); F(.3f, .1f, .4f, .38f); break;
	case Star: T(.5f, .02f, .93f, .74f, .07f, .74f); T(.07f, .26f, .93f, .26f, .5f, .98f); break;
	case Player: F(.35f, .04f, .3f, .3f); F(.2f, .42f, .6f, .54f); break;
	case Look: F(.32f, .32f, .36f, .36f); F(.45f, 0.f, .1f, .2f); F(.45f, .8f, .1f, .2f); F(0.f, .45f, .2f, .1f); F(.8f, .45f, .2f, .1f); break;
	case Speaker: F(.06f, .35f, .22f, .3f); T(.28f, .35f, .56f, .08f, .56f, .92f); T(.28f, .35f, .56f, .92f, .28f, .65f); F(.68f, .3f, .08f, .4f); F(.85f, .16f, .08f, .68f); break;
	case Pin: F(.24f, .04f, .52f, .46f); T(.24f, .5f, .76f, .5f, .5f, .98f); R(.42f, .18f, .16f, .16f, Cut); break;
	case Camera: F(.04f, .3f, .92f, .6f); F(.28f, .16f, .3f, .16f); R(.36f, .44f, .28f, .32f, Cut); break;
	case More: F(.06f, .44f, .18f, .18f); F(.41f, .44f, .18f, .18f); F(.76f, .44f, .18f, .18f); break;
	case Play: T(.3f, .18f, .82f, .5f, .3f, .82f); break;
	case Slider: F(.04f, .45f, .92f, .1f); F(.56f, .22f, .16f, .56f); break;
	case Lock: Frame(.3f, .06f, .4f, .46f, .1f); F(.18f, .44f, .64f, .5f); R(.45f, .58f, .1f, .2f, Cut); break;
	case Folder: F(.04f, .3f, .92f, .6f); F(.04f, .16f, .38f, .16f); break;
	case Signal: F(.04f, .66f, .17f, .3f); F(.29f, .46f, .17f, .5f); F(.54f, .26f, .17f, .7f); F(.79f, .04f, .17f, .92f); break;
	default: break;
	}
	return Layer;
}

// ---------- the categories, and a line that holds a setting ----------

int32 SS47DevMenu::CategoryCount() { return S47DevMenuLocal::Cats().Num(); }

FString SS47DevMenu::CategoryName(int32 Cat) { return S47DevMenuLocal::Cats().IsValidIndex(Cat) ? FString(S47DevMenuLocal::Cats()[Cat].Name) : FString(); }

int32 SS47DevMenu::CategoryOf(const FString& Group)
{
	const auto& All = S47DevMenuLocal::Cats();
	for (int32 i = 0; i < All.Num(); ++i) for (const TCHAR* Start : All[i].Starts) if (Group.StartsWith(Start, ESearchCase::CaseSensitive)) return i;
	return All.Num() - 1;
}

float SS47DevMenu::RowHeight() { return 36.f * S47Theme::U; }

int32 SS47DevMenu::SubOf(int32 Cat, const FString& Group)
{
	const auto& All = S47DevMenuLocal::Cats();
	if (!All.IsValidIndex(Cat) || All[Cat].Subs.IsEmpty()) return INDEX_NONE;
	const auto& Subs = All[Cat].Subs;
	for (int32 i = 0; i < Subs.Num(); ++i) for (const TCHAR* Start : Subs[i].Starts) if (Group.StartsWith(Start, ESearchCase::CaseSensitive)) return i;
	return Subs.Num() - 1;
}

FString SS47DevMenu::SubName(int32 Cat, int32 Sub)
{
	const auto& All = S47DevMenuLocal::Cats();
	return All.IsValidIndex(Cat) && All[Cat].Subs.IsValidIndex(Sub) ? FString(All[Cat].Subs[Sub].Name) : FString();
}

bool SS47DevMenu::IsSetting(const FString& Label, const FString& Note, FString* Name, FString* Value)
{
	// "Speed: x15", "Natural rhythm: ON", "Place: random": the words after the last ": " are what it is set to, when the line turns
	// a thing on and off or says that it cycles. "Fog: light" (it sets the fog, it does not hold a value of its own) is a line.
	const int32 At = Label.Find(TEXT(": "), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
	if (At <= 0) return false;
	const FString K = Label.Left(At).TrimStartAndEnd(), V = Label.Mid(At + 2).TrimStartAndEnd();
	if (K.IsEmpty() || V.IsEmpty() || V.Len() > 24) return false;
	// the value itself says so (on, off, x15, 3), or the note says the line cycles ("cycle ...", "cycles ...", as a word)
	const bool bOnOff = V.Equals(TEXT("on"), ESearchCase::IgnoreCase) || V.Equals(TEXT("off"), ESearchCase::IgnoreCase);
	const bool bNumber = V.IsNumeric() || ((V[0] == TEXT('x') || V[0] == TEXT('X')) && V.Len() > 1 && V.Mid(1).IsNumeric());
	bool bCycles = false;
	{
		const FString L = TEXT(" ") + Note.ToLower();
		for (const TCHAR* W : { TEXT(" cycle "), TEXT(" cycles "), TEXT(" cycle,"), TEXT(" cycles,"), TEXT(" cycles:") }) bCycles |= L.Contains(W, ESearchCase::CaseSensitive);
	}
	if (!bOnOff && !bNumber && !bCycles) return false;
	if (Name) *Name = K;
	if (Value) *Value = V.ToUpper();
	return true;
}

// ---------- the panel ----------

void SS47DevMenu::Construct(const FArguments& InArgs)
{
	S47_USING_THEME
	Entries = InArgs._Entries;
	OnBack = InArgs._OnBack;
	NoteText = InArgs._Note;
	Build = S47Saves::BuildVersion();
	S47DevMenuLocal::ReadRecent();
	Hay.Reserve(Entries.Num()); EntryCat.Reserve(Entries.Num()); EntrySub.Reserve(Entries.Num());
	for (const FS47DevEntry& D : Entries)
	{
		Hay.Add((D.Group + TEXT(" ") + D.Label + TEXT(" ") + D.Note).ToLower());
		EntryCat.Add(CategoryOf(D.Group)); EntrySub.Add(SubOf(EntryCat.Last(), D.Group));
	}
	SAssignNew(List, SVerticalBox);

	TArray<S47Theme::FHint> Keys1 = { { TEXT("UP DOWN"), TEXT("MOVE") }, { TEXT("ENTER"), TEXT("SELECT"), [this] { Enter(); } }, { TEXT("LEFT RIGHT"), TEXT("NEXT VALUE") } };
	TArray<S47Theme::FHint> Keys2 = { { TEXT("ESC"), TEXT("BACK"), [this] { Back(); } }, { TEXT("A-Z"), TEXT("SEARCH") } };

	ChildSlot
	[
		// The night stays in view: nothing covers the screen but the panel at the right edge.
		SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(Pad(0, 40, 36, 40))
		[
			// one height for every page (the tallest it may be), so the panel does not jump as pages change
			SAssignNew(PanelBox, SBox).WidthOverride(560 * U).HeightOverride(780 * U)
			[
				SNew(SBorder).BorderImage(Box(Night(.84f), Rule(.9f), 1 * U)).Padding(0)
				[
					SNew(SVerticalBox)
					// the header band: the menu's name
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBorder).BorderImage(Box(Amber(.92f))).Padding(Pad(16, 8, 16, 7))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Pad(0, 0, 12, 0))[SNew(SS47DevIcon).Kind(SS47DevIcon::Signal).Size(22).Color(Night())]
							+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(TEXT("DEVELOPER MENU"))).Font(Heading(30, 3)).ColorAndOpacity(Night())]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(TEXT("F10"))).Font(Term(24, 2)).ColorAndOpacity(Night(.8f))]
						]
					]
					// the build, the page, the place in the page
					+ SVerticalBox::Slot().AutoHeight().Padding(Pad(16, 7, 16, 5))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Font(Term(20, 1)).ColorAndOpacity(Mute()).Text(FText::FromString(Build.IsEmpty() ? FString(TEXT("DEV")) : TEXT("v") + Build))]
						// the page's name between them, cut with "..." rather than run under the build or the count
						+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(Pad(14, 0, 14, 0))
						[
							SNew(STextBlock).Font(Term(24, 2)).ColorAndOpacity(Head()).Justification(ETextJustify::Center).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
							.Text_Lambda([this] { return FText::FromString(PageTitle()); })
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Font(Term(20, 1)).ColorAndOpacity(Mute())
							.Text_Lambda([this] { const int32 N = Selectable(); return FText::FromString(N ? FString::Printf(TEXT("%d/%d"), SelPos() + 1, N + Hidden) : FString(TEXT("0/0"))); })]
					]
					+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1 * U)[SNew(SBorder).BorderImage(Box(Rule(.9f)))]]
					// where this page is (or the search, where it is typed)
					+ SVerticalBox::Slot().AutoHeight().Padding(Pad(16, 5, 16, 5))
					[
						SNew(STextBlock).Font(Term(19, 1)).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
						.ColorAndOpacity_Lambda([this] { return FSlateColor(Search.IsEmpty() ? S47Theme::AmberDim() : S47Theme::Amber()); })
						.Text_Lambda([this] { return FText::FromString(Crumbs()); })
					]
					// the session's own line, on the main page only
					+ SVerticalBox::Slot().AutoHeight().Padding(Pad(16, 0, 16, 6))
					[
						SNew(STextBlock).Font(Term(18)).ColorAndOpacity(Mute()).AutoWrapText(true).Text(FText::FromString(NoteText))
						.Visibility_Lambda([this] { return Search.IsEmpty() && Page.Level == LMain && !NoteText.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
					]
					// the rows
					+ SVerticalBox::Slot().FillHeight(1).Padding(Pad(6, 0, 6, 0))
					[
						SAssignNew(ListArea, SBox).VAlign(VAlign_Top)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Top)[List.ToSharedRef()]
							+ SHorizontalBox::Slot().AutoWidth().Padding(Pad(4, 2, 0, 2))
							[
								SNew(S47DevMenuLocal::SS47DevBar).Span([this] { return FVector3f(float(Top), float(Shown), float(Rows.Num())); })
								.Visibility_Lambda([this] { return bMoreUp || bMoreDown ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
							]
						]
					]
					// what the selected row does
					+ SVerticalBox::Slot().AutoHeight().Padding(Pad(10, 6, 10, 6))
					[
						SNew(SBox).MinDesiredHeight(54 * U)
						[
							SNew(SBorder).BorderImage(Box(Night(.6f), Rule(.7f), 1 * U)).Padding(Pad(10, 5, 10, 5))
							[
								SNew(STextBlock).AutoWrapText(true).Font(Term(19)).ColorAndOpacity(Body()).Text_Lambda([this] { return FText::FromString(NoteLine()); })
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1 * U)[SNew(SBorder).BorderImage(Box(Rule(.9f)))]]
					// the keys
					+ SVerticalBox::Slot().AutoHeight().Padding(Pad(14, 7, 14, 3))[KeyHints(Keys1, 16)]
					+ SVerticalBox::Slot().AutoHeight().Padding(Pad(14, 3, 14, 8))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[KeyHints(Keys2, 16)]
						+ SHorizontalBox::Slot().FillWidth(1)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Font(Term(16, 1)).ColorAndOpacity(Mute()).Text(FText::FromString(TEXT("PAD  D-PAD / A / B")))]
					]
				]
			]
		]
	];

	// Where to open: a setting that reopened the panel comes back on its own line; otherwise where the panel was left.
	const FString& Initial = InArgs._InitialGroup;
	FPage To;
	if (!Initial.IsEmpty() && Entries.ContainsByPredicate([&Initial](const FS47DevEntry& D) { return D.Group == Initial; }))
	{
		To.Level = LGroup; To.Cat = CategoryOf(Initial); To.Group = Initial;
		if (S47DevMenuLocal::GWhere.bSet && S47DevMenuLocal::GWhere.Group == Initial) To.Key = S47DevMenuLocal::GWhere.Key;
	}
	else if (S47DevMenuLocal::GWhere.bSet) { To.Level = S47DevMenuLocal::GWhere.Level; To.Cat = S47DevMenuLocal::GWhere.Cat; To.Sub = S47DevMenuLocal::GWhere.Sub; To.Group = S47DevMenuLocal::GWhere.Group; To.bRecent = S47DevMenuLocal::GWhere.bRecent; To.Key = S47DevMenuLocal::GWhere.Key; }
	Show(To);

	TArray<FString> Loose;
	for (int32 i = 0; i < Entries.Num(); ++i) if (EntryCat[i] == CategoryCount() - 1) Loose.AddUnique(Entries[i].Group);
	if (!Loose.IsEmpty()) UE_LOG(LogS47DevMenu, Display, TEXT("S47: F10 groups under More: %s"), *FString::Join(Loose, TEXT("; ")));
}

void SS47DevMenu::Show(const FPage& To)
{
	Page = To;
	Top = 0;
	Rebuild();
}

void SS47DevMenu::ToMain()
{
	Search.Empty();
	Show(FPage());
}

FString SS47DevMenu::KeyOf(int32 Row) const
{
	if (!Rows.IsValidIndex(Row)) return FString();
	const FRow& R = Rows[Row];
	switch (R.Kind)
	{
	case RCategory: return FString::Printf(TEXT("c:%d"), R.Index);
	case RSub: return FString::Printf(TEXT("s:%d"), R.Index);
	case RGroup: return TEXT("g:") + R.Label;
	case RRecent: return TEXT("r");
	case REntry: return FString::Printf(TEXT("e:%d"), R.Index);
	default: return FString();
	}
}

bool SS47DevMenu::CanPick(int32 Row) const { return Rows.IsValidIndex(Row) && Rows[Row].Kind != RHeader && Rows[Row].Kind != RInfo; }

void SS47DevMenu::Rebuild()
{
	Rows.Reset(); Hidden = 0;
	const auto AddEntry = [this](int32 i)
	{
		const FS47DevEntry& D = Entries[i];
		FRow R; R.Kind = REntry; R.Index = i; R.bLocked = D.bLocked;
		FString Name, Value;
		if (IsSetting(D.Label, D.Note, &Name, &Value)) { R.bSetting = true; R.Label = Name; R.Value = Value; }
		else R.Label = D.Label;
		if (R.bLocked) R.Value = TEXT("LOCKED");
		R.Icon = R.bLocked ? SS47DevIcon::Lock : R.bSetting ? SS47DevIcon::Slider : SS47DevIcon::Play;
		Rows.Add(R);
	};
	// "12 groups · 385": how many groups and lines a category or a part holds
	const auto Holds = [this](int32 Cat, int32 Sub)
	{
		TSet<FString> Groups; int32 Lines = 0;
		for (int32 i = 0; i < Entries.Num(); ++i)
			if (EntryCat[i] == Cat && (Sub == INDEX_NONE || EntrySub[i] == Sub)) { Groups.Add(Entries[i].Group); ++Lines; }
		return FString::Printf(TEXT("%d %s · %d"), Groups.Num(), Groups.Num() == 1 ? TEXT("group") : TEXT("groups"), Lines);
	};
	// the groups of a category or of one of its parts, in the order they were registered, each with its count of lines
	const auto AddGroups = [this](int32 Cat, int32 Sub)
	{
		for (int32 i = 0; i < Entries.Num(); ++i)
		{
			if (EntryCat[i] != Cat || (Sub != INDEX_NONE && EntrySub[i] != Sub)) continue;
			const FString& G = Entries[i].Group;
			FRow* Have = Rows.FindByPredicate([&G](const FRow& R) { return R.Kind == RGroup && R.Label == G; });
			if (Have) { Have->Index++; continue; }
			FRow R; R.Kind = RGroup; R.Label = G; R.Index = 1; R.Icon = SS47DevIcon::Folder; Rows.Add(R);
		}
		for (FRow& R : Rows) if (R.Kind == RGroup) R.Value = FString::FromInt(R.Index);
	};
	if (!Search.TrimStartAndEnd().IsEmpty())
	{
		// Every match, under its group's name; a very wide search shows the first lines and how many more there are.
		FString Group; int32 Found = 0;
		for (int32 i = 0; i < Entries.Num(); ++i)
		{
			if (!S47DevMenuLocal::Matches(Hay[i], Search)) continue;
			if (Found >= S47DevMenuLocal::MostShown) { ++Hidden; continue; }
			if (Entries[i].Group != Group) { Group = Entries[i].Group; FRow H; H.Kind = RHeader; H.Label = Group.ToUpper(); Rows.Add(H); }
			AddEntry(i); ++Found;
		}
		if (Hidden) { FRow I; I.Kind = RInfo; I.Label = FString::Printf(TEXT("... and %d more. Another word narrows it."), Hidden); Rows.Add(I); }
	}
	else if (Page.Level == LGroup)
	{
		if (Page.bRecent)
		{
			for (const FString& Key : S47DevMenuLocal::GRecent)
			{
				const int32 At = Entries.IndexOfByPredicate([&Key](const FS47DevEntry& D) { return S47DevMenuLocal::RecentKey(D) == Key; });
				if (At != INDEX_NONE) AddEntry(At);
			}
		}
		else for (int32 i = 0; i < Entries.Num(); ++i) if (Entries[i].Group == Page.Group) AddEntry(i);
		// a group that has gone (a Story night has no Freeform lines): the main page
		if (Rows.IsEmpty()) { Page = FPage(); Rebuild(); return; }
	}
	else if (Page.Level == LCategory)
	{
		if (!S47DevMenuLocal::Cats().IsValidIndex(Page.Cat)) { Page = FPage(); Rebuild(); return; }
		const auto& Subs = S47DevMenuLocal::Cats()[Page.Cat].Subs;
		if (Subs.IsEmpty()) AddGroups(Page.Cat, INDEX_NONE);
		else for (int32 S = 0; S < Subs.Num(); ++S)
		{
			bool bAny = false;
			for (int32 i = 0; i < Entries.Num() && !bAny; ++i) bAny = EntryCat[i] == Page.Cat && EntrySub[i] == S;
			if (!bAny) continue;
			FRow R; R.Kind = RSub; R.Index = S; R.Label = Subs[S].Name; R.Value = Holds(Page.Cat, S); R.Icon = SS47DevIcon::Folder; Rows.Add(R);
		}
		if (Rows.IsEmpty()) { Page = FPage(); Rebuild(); return; }
	}
	else if (Page.Level == LSub)
	{
		AddGroups(Page.Cat, Page.Sub);
		if (Rows.IsEmpty()) { Page = FPage(); Rebuild(); return; }
	}
	else
	{
		Page.Level = LMain;
		int32 Live = 0;
		for (const FString& Key : S47DevMenuLocal::GRecent) if (Entries.ContainsByPredicate([&Key](const FS47DevEntry& D) { return S47DevMenuLocal::RecentKey(D) == Key; })) ++Live;
		if (Live) { FRow R; R.Kind = RRecent; R.Label = TEXT("Used last"); R.Value = FString::FromInt(Live); R.Icon = SS47DevIcon::Recent; Rows.Add(R); }
		TArray<int32> Count; Count.SetNumZeroed(CategoryCount());
		for (const int32 C : EntryCat) ++Count[C];
		for (int32 C = 0; C < CategoryCount(); ++C)
		{
			if (!Count[C]) continue;
			FRow R; R.Kind = RCategory; R.Index = C; R.Label = CategoryName(C); R.Value = Holds(C, INDEX_NONE); R.Icon = S47DevMenuLocal::Cats()[C].Icon; Rows.Add(R);
		}
	}
	if (Rows.IsEmpty() && Search.IsEmpty()) { FRow I; I.Kind = RInfo; I.Label = TEXT("Nothing here."); Rows.Add(I); }

	// the cursor: on the row asked for, else on the first that can be chosen
	Sel = INDEX_NONE;
	for (int32 i = 0; i < Rows.Num() && Sel == INDEX_NONE; ++i) if (CanPick(i) && !Page.Key.IsEmpty() && KeyOf(i) == Page.Key) Sel = i;
	for (int32 i = 0; i < Rows.Num() && Sel == INDEX_NONE; ++i) if (CanPick(i)) Sel = i;
	Layout();
	Remember();
}

void SS47DevMenu::Layout(bool bFollowSel)
{
	S47_USING_THEME
	// DEV-MENU2 (the list's last row was cut in half behind the note box): whole rows only, as many as the list's height holds;
	// a "more" line above or below takes a row of its own, and the window follows the cursor.
	const int32 N = Rows.Num();
	const auto Caps = [this, N](int32 T, int32& Cap, bool& bUp, bool& bDown)
	{
		bUp = T > 0; Cap = Fit - (bUp ? 1 : 0);
		bDown = T + Cap < N; if (bDown) Cap = FMath::Max(1, Cap - 1);
	};
	int32 Cap = Fit; bool bUp = false, bDown = false;
	Top = FMath::Clamp(Top, 0, FMath::Max(0, N - 1));
	for (int32 Pass = 0; Pass < 4; ++Pass)
	{
		Caps(Top, Cap, bUp, bDown);
		if (!bFollowSel || Sel == INDEX_NONE) break;
		if (Sel < Top) Top = Sel;
		else if (Sel >= Top + Cap) Top = Sel - Cap + 1;
		else break;
	}
	// no empty room at the foot while rows are hidden above
	if (N <= Fit) Top = 0;
	else if (Top > 0 && N - Top < Fit - 1) Top = N - (Fit - 1);
	Caps(Top, Cap, bUp, bDown);
	bMoreUp = bUp; bMoreDown = bDown; Shown = FMath::Min(Cap, N - Top);

	List->ClearChildren();
	const float RowH = RowHeight();
	const auto MoreLine = [this, RowH](bool bAbove, int32 Count)
	{
		const TSharedRef<SWidget> Body = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(S47Theme::Pad(16, 0, 10, 0))
			[SNew(SS47Glyph).Kind(bAbove ? SS47Glyph::EKind::Up : SS47Glyph::EKind::Down).Size(FVector2D(12, 14)).Color(S47Theme::Amber(.85f))]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
			[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d more"), Count))).Font(S47Theme::Term(21, 1)).ColorAndOpacity(S47Theme::Amber(.85f))];
		List->AddSlot().AutoHeight()
		[
			SNew(S47DevMenuLocal::SS47DevRow).OnClick([this, bAbove] { Scroll(bAbove ? -FMath::Max(1, Fit - 2) : FMath::Max(1, Fit - 2)); })
			[SNew(SBox).HeightOverride(RowH).VAlign(VAlign_Center)[Body]]
		];
	};
	if (bUp) MoreLine(true, Top);
	for (int32 i = Top; i < Top + Shown; ++i)
	{
		const FRow& R = Rows[i];
		if (R.Kind == RHeader || R.Kind == RInfo)
		{
			List->AddSlot().AutoHeight()
			[
				SNew(SBox).HeightOverride(RowH).VAlign(R.Kind == RHeader ? VAlign_Bottom : VAlign_Center).Padding(Pad(10, 0, 10, R.Kind == RHeader ? 3 : 0))
				[SNew(STextBlock).Text(FText::FromString(R.Label)).Font(Term(R.Kind == RHeader ? 18 : 20, R.Kind == RHeader ? 2 : 0)).ColorAndOpacity(R.Kind == RHeader ? AmberDim() : Mute()).OverflowPolicy(ETextOverflowPolicy::Ellipsis)]
			];
			continue;
		}
		const bool bSub = R.Kind != REntry, bSetting = R.bSetting, bLocked = R.bLocked;
		auto IsSel = [this, i] { return Sel == i; };
		auto Ink = [IsSel, bLocked](float A) { return FSlateColor(IsSel() ? S47Theme::Night(.95f) : bLocked ? S47Theme::Paper(.34f) : S47Theme::Paper(A)); };
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Pad(10, 0, 12, 0))
			[
				SNew(SS47DevIcon).Kind(R.Icon).Size(18)
				.Color_Lambda([IsSel, bLocked, bSub] { return IsSel() ? S47Theme::Night(.95f) : bLocked ? S47Theme::Paper(.3f) : bSub ? S47Theme::Amber(.9f) : S47Theme::AmberDim(); })
			]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(R.Label)).Font(Term(25, 1)).OverflowPolicy(ETextOverflowPolicy::Ellipsis).ColorAndOpacity_Lambda([Ink] { return Ink(.9f); })
			];
		if (bSetting)
		{
			// VALUE ▶ while selected (the lines only step on, so one arrow: Left, Right and Enter all step it), the value alone at rest;
			// a long value is cut so the name keeps its room
			Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Pad(8, 0, 0, 0))
				[SNew(SBox).MaxDesiredWidth(180 * U)[SNew(STextBlock).Text(FText::FromString(R.Value)).Font(Term(25, 1)).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					.ColorAndOpacity_Lambda([IsSel] { return FSlateColor(IsSel() ? S47Theme::Night() : S47Theme::Amber()); })]];
			Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Pad(6, 0, 12, 0))
				[SNew(SS47Glyph).Kind(SS47Glyph::EKind::TriRight).Size(FVector2D(9, 13)).Color_Lambda([IsSel] { return IsSel() ? S47Theme::Night(.9f) : FLinearColor::Transparent; })];
		}
		else if (!R.Value.IsEmpty())
		{
			// a category's or a part's "12 groups · 385" is wider than a group's count of lines
			const bool bWide = R.Kind == RCategory || R.Kind == RSub;
			Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Pad(8, 0, bSub ? 8 : 12, 0))
				[SNew(SBox).MaxDesiredWidth((bWide ? 220 : 110) * U)[SNew(STextBlock).Text(FText::FromString(R.Value)).Font(Term(21, 1)).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					.ColorAndOpacity_Lambda([IsSel, bLocked] { return FSlateColor(IsSel() ? S47Theme::Night(.8f) : bLocked ? S47Theme::Paper(.34f) : S47Theme::Mute()); })]];
		}
		if (bSub)
			Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Pad(0, 0, 12, 0))
				[SNew(SS47Glyph).Kind(SS47Glyph::EKind::TriRight).Size(FVector2D(10, 14)).Color_Lambda([IsSel] { return IsSel() ? S47Theme::Night(.9f) : S47Theme::Amber(.8f); })];
		List->AddSlot().AutoHeight()
		[
			SNew(S47DevMenuLocal::SS47DevRow).Selected_Lambda(IsSel)
			.OnHover([this, i] { if (CanPick(i)) Sel = i; })
			.OnClick([this, i] { if (!CanPick(i)) return; Sel = i; Enter(); })
			[
				SNew(SBox).HeightOverride(RowH).VAlign(VAlign_Center)[Line]
			]
		];
	}
	if (bDown) MoreLine(false, N - Top - Shown);
}

void SS47DevMenu::Scroll(int32 By)
{
	// the wheel and the "more" lines move the window; the cursor stays on a row that is still shown
	const int32 N = Rows.Num();
	if (N <= Fit) return;
	Top = FMath::Clamp(Top + By, 0, FMath::Max(0, N - (Fit - 1)));
	Layout(false);
	if (Sel < Top || Sel >= Top + Shown)
	{
		const int32 From = Sel < Top ? Top : Top + Shown - 1, Step = Sel < Top ? 1 : -1;
		for (int32 i = From; i >= Top && i < Top + Shown; i += Step) if (CanPick(i)) { Sel = i; break; }
	}
	Remember();
}

void SS47DevMenu::Remember() const
{
	// (a search is not a place to come back to: the page it was typed on is)
	if (!Search.IsEmpty()) return;
	S47DevMenuLocal::FWhere& W = S47DevMenuLocal::GWhere;
	W.bSet = true; W.Level = Page.Level; W.Cat = Page.Cat; W.Sub = Page.Sub; W.Group = Page.Group; W.bRecent = Page.bRecent; W.Key = KeyOf(Sel);
}

int32 SS47DevMenu::Selectable() const
{
	int32 N = 0;
	for (int32 i = 0; i < Rows.Num(); ++i) if (CanPick(i)) ++N;
	return N;
}

int32 SS47DevMenu::SelPos() const
{
	int32 N = 0;
	for (int32 i = 0; i < Rows.Num() && i < Sel; ++i) if (CanPick(i)) ++N;
	return N;
}

void SS47DevMenu::Move(int32 Dir)
{
	TArray<int32> Can;
	for (int32 i = 0; i < Rows.Num(); ++i) if (CanPick(i)) Can.Add(i);
	if (Can.IsEmpty()) return;
	const int32 At = FMath::Max(0, Can.IndexOfByKey(Sel));
	const int32 To = FMath::Abs(Dir) > 1 ? FMath::Clamp(At + Dir, 0, Can.Num() - 1) : (At + Dir + Can.Num()) % Can.Num();
	Sel = Can[To];
	// a header just above the cursor comes into view with it
	if (Sel > 0 && Rows[Sel - 1].Kind == RHeader && Sel - 1 < Top) Top = Sel - 1;
	Layout();
	Remember();
}

void SS47DevMenu::Enter()
{
	if (!CanPick(Sel)) return;
	const FRow R = Rows[Sel];
	FPage To;
	switch (R.Kind)
	{
	case RCategory: To.Level = LCategory; To.Cat = R.Index; Show(To); return;
	case RSub: To.Level = LSub; To.Cat = Page.Cat; To.Sub = R.Index; Show(To); return;
	case RGroup: To.Level = LGroup; To.Cat = Page.Cat; To.Sub = Page.Sub; To.Group = R.Label; Show(To); return;
	case RRecent: To.Level = LGroup; To.bRecent = true; Show(To); return;
	case REntry: Choose(Sel); return;
	default: return;
	}
}

void SS47DevMenu::Back()
{
	if (!Search.IsEmpty()) { Search.Empty(); Show(BeforeSearch); return; }
	FPage To;
	if (Page.Level == LGroup)
	{
		if (Page.bRecent) To.Key = TEXT("r");
		else
		{
			To.Cat = CategoryOf(Page.Group); To.Sub = SubOf(To.Cat, Page.Group);
			To.Level = To.Sub == INDEX_NONE ? LCategory : LSub; To.Key = TEXT("g:") + Page.Group;
		}
		Show(To); return;
	}
	if (Page.Level == LSub) { To.Level = LCategory; To.Cat = Page.Cat; To.Key = FString::Printf(TEXT("s:%d"), Page.Sub); Show(To); return; }
	if (Page.Level == LCategory) { To.Key = FString::Printf(TEXT("c:%d"), Page.Cat); Show(To); return; }
	Remember();
	if (OnBack) OnBack();
}

void SS47DevMenu::Change()
{
	if (Rows.IsValidIndex(Sel) && Rows[Sel].Kind == REntry && Rows[Sel].bSetting) Choose(Sel);
}

void SS47DevMenu::Choose(int32 Row)
{
	if (!Rows.IsValidIndex(Row) || Rows[Row].Kind != REntry || !Entries.IsValidIndex(Rows[Row].Index)) return;
	const int32 Index = Rows[Row].Index;
	const FS47DevEntry& D = Entries[Index];
	// a locked line only says why (its toast): it is not a place to come back to, nor something used
	if (D.bLocked) { const TFunction<void()> Locked = D.Fn; if (Locked) Locked(); return; }
	// Where to come back to: the line's own group, with the cursor on the line (a setting reopens the panel there at once).
	S47DevMenuLocal::FWhere& W = S47DevMenuLocal::GWhere;
	W.bSet = true; W.Level = LGroup; W.Cat = CategoryOf(D.Group); W.Sub = SubOf(W.Cat, D.Group); W.Group = D.Group; W.bRecent = false; W.Key = FString::Printf(TEXT("e:%d"), Index);
	S47DevMenuLocal::RememberRecent(D);
	// (a copy: choosing closes this panel)
	const TFunction<void()> Fn = D.Fn;
	if (Fn) Fn();
}

FString SS47DevMenu::PageTitle() const
{
	if (!Search.IsEmpty()) return TEXT("SEARCH");
	if (Page.Level == LGroup) return Page.bRecent ? FString(TEXT("USED LAST")) : Page.Group.ToUpper();
	if (Page.Level == LSub) return SubName(Page.Cat, Page.Sub).ToUpper();
	if (Page.Level == LCategory) return CategoryName(Page.Cat).ToUpper();
	return TEXT("MAIN");
}

FString SS47DevMenu::Crumbs() const
{
	if (!Search.IsEmpty())
		return FString::Printf(TEXT("SEARCH  %s%s   %d found"), *Search, FMath::Fmod(FPlatformTime::Seconds(), 1.0) < .55 ? TEXT("_") : TEXT(" "), Selectable() + Hidden);
	FString C = TEXT("MAIN");
	if (Page.Level == LGroup && Page.bRecent) return C + TEXT("  /  USED LAST");
	if (Page.Level == LMain) return C;
	const int32 Cat = Page.Level == LGroup ? CategoryOf(Page.Group) : Page.Cat;
	const int32 Sub = Page.Level == LGroup ? SubOf(Cat, Page.Group) : Page.Level == LSub ? Page.Sub : INDEX_NONE;
	C += TEXT("  /  ") + CategoryName(Cat).ToUpper();
	if (Sub != INDEX_NONE) C += TEXT("  /  ") + SubName(Cat, Sub).ToUpper();
	if (Page.Level == LGroup) C += TEXT("  /  ") + Page.Group.ToUpper();
	return C;
}

FString SS47DevMenu::NoteLine() const
{
	if (!CanPick(Sel)) return Search.IsEmpty() ? FString(TEXT("Nothing here. Escape goes back.")) : FString(TEXT("Nothing matches. Backspace widens the search, Escape clears it."));
	const FRow& R = Rows[Sel];
	if (R.Kind == RRecent) return TEXT("The last lines you started, newest first.");
	if (R.Kind == RCategory || R.Kind == RSub || R.Kind == RGroup)
	{
		// what is in it: the first few names (a category with parts: its parts)
		TArray<FString> Names;
		const int32 Cat = R.Kind == RCategory ? R.Index : Page.Cat;
		if (R.Kind == RCategory && !S47DevMenuLocal::Cats()[Cat].Subs.IsEmpty())
		{
			for (int32 i = 0; i < Entries.Num(); ++i) if (EntryCat[i] == Cat) Names.AddUnique(SubName(Cat, EntrySub[i]));
		}
		else for (int32 i = 0; i < Entries.Num(); ++i)
		{
			const bool bIn = R.Kind == RGroup ? Entries[i].Group == R.Label : EntryCat[i] == Cat && (R.Kind == RCategory || EntrySub[i] == R.Index);
			if (bIn) Names.AddUnique(R.Kind == RGroup ? Entries[i].Label : Entries[i].Group);
		}
		const int32 Most = 5;
		FString T;
		for (int32 i = 0; i < Names.Num() && i < Most; ++i) T += (i ? TEXT(", ") : TEXT("")) + Names[i];
		if (Names.Num() > Most) T += FString::Printf(TEXT(" and %d more"), Names.Num() - Most);
		return T + TEXT(".");
	}
	const FS47DevEntry& D = Entries[R.Index];
	FString T = D.Note.IsEmpty() ? D.Label : D.Label + TEXT(":  ") + D.Note;
	if (!Search.IsEmpty()) T = D.Group + TEXT(" / ") + T;
	// what the keys do with it, on a line of its own
	if (R.bLocked) T += TEXT("\nNeeds a test run: Time & Night, Run the night, Go to a test run.");
	else if (R.bSetting) T += TEXT("\nEnter, Left or Right: the next value.");
	return T;
}

// ---------- keys and the mouse ----------

FReply SS47DevMenu::OnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
	const FKey K = E.GetKey();
	const bool bSetting = Rows.IsValidIndex(Sel) && Rows[Sel].Kind == REntry && Rows[Sel].bSetting;
	const bool bSub = Rows.IsValidIndex(Sel) && (Rows[Sel].Kind == RCategory || Rows[Sel].Kind == RSub || Rows[Sel].Kind == RGroup || Rows[Sel].Kind == RRecent);
	if (K == EKeys::Up || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftStick_Up) { Move(-1); return FReply::Handled(); }
	if (K == EKeys::Down || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_LeftStick_Down) { Move(1); return FReply::Handled(); }
	if (K == EKeys::PageUp || K == EKeys::Gamepad_LeftShoulder) { Move(-8); return FReply::Handled(); }
	if (K == EKeys::PageDown || K == EKeys::Gamepad_RightShoulder) { Move(8); return FReply::Handled(); }
	if (K == EKeys::Home) { Move(-100000); return FReply::Handled(); }
	if (K == EKeys::End) { Move(100000); return FReply::Handled(); }
	if (K == EKeys::Right || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_LeftStick_Right)
	{
		if (bSetting) Change(); else if (bSub) Enter();
		return FReply::Handled();
	}
	if (K == EKeys::Left || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftStick_Left)
	{
		// Left changes a setting, and otherwise goes back one page (never out of the panel: Escape does that)
		if (bSetting) Change(); else if (Search.IsEmpty() && Page.Level != LMain) Back();
		return FReply::Handled();
	}
	if (K == EKeys::Enter || K == EKeys::Gamepad_FaceButton_Bottom || (K == EKeys::SpaceBar && Search.IsEmpty())) { Enter(); return FReply::Handled(); }
	if (K == EKeys::BackSpace)
	{
		if (Search.IsEmpty()) { if (Page.Level != LMain) Back(); return FReply::Handled(); }
		Search.LeftChopInline(1);
		if (Search.IsEmpty()) Show(BeforeSearch); else { Top = 0; Rebuild(); }
		return FReply::Handled();
	}
	if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right) { Back(); return FReply::Handled(); }
	return FReply::Unhandled(); // the letters come through OnKeyChar
}

FReply SS47DevMenu::OnKeyChar(const FGeometry& G, const FCharacterEvent& E)
{
	const TCHAR C = E.GetCharacter();
	if (C < 32 || C == 127) return FReply::Unhandled();
	// ("/" still starts a search, and is not part of it; a space only between words)
	if (Search.IsEmpty() && (C == TEXT('/') || C == TEXT(' '))) return FReply::Handled();
	if (Search.Len() >= 40) return FReply::Handled();
	if (Search.IsEmpty()) { BeforeSearch = Page; BeforeSearch.Key = KeyOf(Sel); }
	Search.AppendChar(C);
	Top = 0; Rebuild();
	return FReply::Handled();
}

FReply SS47DevMenu::OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
	// the right button goes back one page, as Escape does
	if (E.GetEffectingButton() == EKeys::RightMouseButton && PanelBox.IsValid() && PanelBox->GetCachedGeometry().IsUnderLocation(E.GetScreenSpacePosition())) { Back(); return FReply::Handled(); }
	return FReply::Unhandled();
}

FReply SS47DevMenu::OnMouseWheel(const FGeometry& G, const FPointerEvent& E)
{
	Scroll(E.GetWheelDelta() > 0 ? -3 : 3);
	return FReply::Handled();
}

void SS47DevMenu::Tick(const FGeometry& G, const double Time, const float Dt)
{
	SCompoundWidget::Tick(G, Time, Dt);
	if (!ListArea.IsValid()) return;
	const float H = ListArea->GetTickSpaceGeometry().GetLocalSize().Y;
	if (H <= 1.f) return;
	const int32 Now = FMath::Max(3, FMath::FloorToInt32(H / RowHeight()));
	if (Now != Fit) { Fit = Now; Layout(); }
}

// ---------- tests ----------

FString SS47DevMenu::State() const
{
	const int32 Level = Search.IsEmpty() ? Page.Level : LSearch;
	const FString PageName = !Search.IsEmpty() ? FString(TEXT("Search")) : Page.Level == LGroup ? (Page.bRecent ? FString(TEXT("Used last")) : Page.Group) : Page.Level == LCategory ? CategoryName(Page.Cat)
		: Page.Level == LSub ? SubName(Page.Cat, Page.Sub) : FString(TEXT("Main"));
	FString First;
	for (int32 i = 0; i < Rows.Num(); ++i) if (CanPick(i)) { First = Rows[i].Kind == REntry ? Entries[Rows[i].Index].Label : Rows[i].Label; break; }
	const FString Row = Rows.IsValidIndex(Sel) ? (Rows[Sel].Kind == REntry ? Entries[Rows[Sel].Index].Label : Rows[Sel].Label) : FString();
	return FString::Printf(TEXT("level %d; %d rows; first '%s'; page '%s'; row '%s'; search '%s'; entries %d"), Level, Selectable() + Hidden, *First, *PageName, *Row, *Search, Entries.Num());
}

void SS47DevMenu::TestKey(const FKey& K) { OnKeyDown(FGeometry(), FKeyEvent(K, FModifierKeysState(), 0, false, 0, 0)); }

void SS47DevMenu::TestType(const FString& Text) { for (const TCHAR C : Text) OnKeyChar(FGeometry(), FCharacterEvent(C, FModifierKeysState(), 0, false)); }

bool SS47DevMenu::SelfTest(TArray<FString>& Out)
{
	bool bOk = true;
	auto Check = [&](bool bGood, const TCHAR* What) { Out.Add(FString::Printf(TEXT("%s devMenuPanel: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bGood; };
	auto In = [](const TCHAR* Group) { return CategoryName(CategoryOf(Group)); };
	Check(In(TEXT("Run the night")) == TEXT("Time & Night") && In(TEXT("Time and place")) == TEXT("Time & Night") && In(TEXT("Tonight (N)")) == TEXT("Tonight & Pages"),
		TEXT("the night's own groups stand under Time & Night, the night page under Tonight & Pages"));
	Check(In(TEXT("Farm lights (T)")) == TEXT("Anchors & Gaze") && In(TEXT("Farm (M4)")) == TEXT("Places & Teleport") && In(TEXT("Station 01 (WORLD-01)")) == TEXT("Graphics & Look")
		&& In(TEXT("Station")) == TEXT("Places & Teleport") && In(TEXT("SARO SEC-7 CARBINE")) == TEXT("Player & Gear") && In(TEXT("SARO fixes (T)")) == TEXT("Places & Teleport"),
		TEXT("a narrower start wins: farm lights before the farm, Station 01 before the station, the carbine before SARO"));
	Check(In(TEXT("Director mode")) == TEXT("Tests & Shots") && In(TEXT("Director: figures")) == TEXT("Events & Visits") && In(TEXT("Hive journal (HIVE-20261125)")) == TEXT("Hive & Lures")
		&& In(TEXT("Television (T)")) == TEXT("Audio & Radio"), TEXT("the director's camera is a test, its figures an event; the hive and the television have their own"));
	Check(CategoryOf(TEXT("Something nobody listed")) == CategoryCount() - 1, TEXT("a group nobody listed still has a place (More)"));
	const auto PartOf = [](const TCHAR* Group) { const int32 C = CategoryOf(Group); return SubName(C, SubOf(C, Group)); };
	Check(PartOf(TEXT("Night events: places")) == TEXT("Night events") && PartOf(TEXT("Farm (M4)")) == TEXT("Farm") && PartOf(TEXT("Lamps (lift)")) == TEXT("Lamps & light")
		&& PartOf(TEXT("Places out on the land")) == TEXT("Other places") && PartOf(TEXT("Highway (lift)")) == TEXT("Highway & encounters")
		&& SubOf(CategoryOf(TEXT("Television (T)")), TEXT("Television (T)")) == INDEX_NONE,
		TEXT("a big category is split in parts (night events, the farm, lamps, the rest under its last part), a small one is not"));
	FString N, V;
	Check(IsSetting(TEXT("Speed: x15"), TEXT("the clock, cycles x1, x5"), &N, &V) && N == TEXT("Speed") && V == TEXT("X15"), TEXT("a cycling line shows its value at the right"));
	Check(IsSetting(TEXT("Natural rhythm: ON"), TEXT("the rules of a real game"), &N, &V) && V == TEXT("ON") && IsSetting(TEXT("Back to x1 for events: off"), FString()),
		TEXT("an on/off line is a setting whatever its note says"));
	Check(!IsSetting(TEXT("Fog: light"), TEXT("about 100 m")) && !IsSetting(TEXT("Meteor"), TEXT("one, now")) && !IsSetting(TEXT("Formation: V"), TEXT("high lights crossing")),
		TEXT("a line that only does something is not a setting"));
	Check(!IsSetting(TEXT("TV: next station"), TEXT("changes the channel now")) && !IsSetting(TEXT("Place: the farm"), TEXT("a bicycle in the yard"))
		&& IsSetting(TEXT("Number: 3"), FString(), &N, &V) && V == TEXT("3") && IsSetting(TEXT("Speed: x5"), FString()) && IsSetting(TEXT("Place: random"), TEXT("cycles through the list")),
		TEXT("a value needs on/off, a number, x and a number, or a note that says it cycles"));
	const FString H = FString(TEXT("Television (T) TV: the station signs off now The flag and the anthem")).ToLower();
	Check(S47DevMenuLocal::Matches(H, TEXT("ANTHEM tv")) && !S47DevMenuLocal::Matches(H, TEXT("sign cow")), TEXT("a search finds every word in any case and order"));
	return bOk;
}
