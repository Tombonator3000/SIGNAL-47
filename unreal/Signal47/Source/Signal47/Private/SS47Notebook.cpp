#include "SS47Notebook.h"
#include "S47KnowledgePic.h"
#include "S47Keys.h"
#include "S47NotebookUnease.h"
#include "S47Body.h"
#include "S47UiSound.h"
#include "S47Truck.h"
#include "S47Gamepad.h"
#include "S47DarkroomWall.h"

#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Internationalization/Regex.h"
#include "Fonts/FontMeasure.h"
#include "HAL/IConsoleManager.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "S47GameStyle.h"
#include "S47Freeform.h"
#include "S47FieldSamples.h"
#include "S47Holdings.h"
#include "S47FreeformCases.h"
#include "S47Script.h"
#include "S47StationFiles.h"
#include "S47Marginalia.h"
#include "S47Image.h"
#include "S47Kit.h"
#include "S47ShopClear.h"
#include "S47Main.h"
#include "SS47AreaMap.h"
#include "SS47FieldMap.h"
namespace S47NbNewFix { bool Pending(const FS47NbExtras& Ex); void MarkSeen(const FS47NbExtras& Ex); } // CRIT-D254
#include "SS47Widgets.h"
#include "Styling/CoreStyle.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Flashlight.h"
#include "S47FreeformWorld.h"
#include "S47Night.h"

// FIELDNOTEBOOK-ART-20261118 (Docs/Design/World/FieldNotebook/DESIGN.md, INVENTAR.md, TIL_CLAUDE.md): the notebook's pictures as
// Tools/webexport/fieldnotebook_art.py stages them into Content/WebData/art (ignored by Git, staged as UFS like the kit drawings), read
// once a session as textures (S47Image::FromFile, kept for the session) with their brushes made once here. Each picture that is not
// there leaves the flat drawing it would replace; the book needs both halves in the staged proportions.
// NOTEBOOK-2-20261123 (the TODO's larger suggestions, «skarpere bokoppslag for 1440p og 4K»): the book's pictures are drawn at up to
// 2.4 times their pixels at 4K. Left at the engine's default filter and wrap they soften and bleed at the sheet's edges; set to a plain
// bilinear filter, clamped, with the picture kept at full detail (never streamed down), they stay as clean as their pixels allow.
// 0: the pictures as made (default filter and wrap).
static TAutoConsoleVariable<int32> CVarNbSharpArt(TEXT("s47.notebook.SharpArt"), 1,
	TEXT("NOTEBOOK-2-20261123: the notebook's pictures (book, paper, tabs, sheets, kit drawings) get a clamped bilinear filter and no down-streaming, so the spread reads clean at 1440p and 4K. 0: as before."));
// NOTEBOOK-2-20261123 («samme fakta i NOW, Events og Knowledge ryddes»): an EVENTS line that KNOWLEDGE already holds in full is set small, in
// one clipped line of the typed hand with the blue ALSO IN KNOWLEDGE under it, not written out a second time in the big hand. 0: the line in full.
// NOTEBOOK-ICONS-20261123: the Kit drawings and the flashlight as graphite pencil sketches (pencil_<name>.png beside the old files in
// WebData/art); 1 uses a sketch where one is staged and the old drawing otherwise, 0 is the old look
static TAutoConsoleVariable<int32> CVarNbPencilIcons(TEXT("s47.notebook.PencilIcons"), 1,
	TEXT("1 draws the notebook's Kit items and flashlight as pencil sketches where pencil_*.png is staged, 0 keeps the clean drawings."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarNbOneFact(TEXT("s47.notebook.OneFact"), 1,
	TEXT("NOTEBOOK-2-20261123: an EVENTS line that KNOWLEDGE holds as well is shown as one short typed line plus ALSO IN KNOWLEDGE, not in full in the big hand. 0: in full as before."));
// KNOWLEDGE-TIDY-20261127 (Tom, PLAY-1126-12): a Knowledge sheet said its stamp twice ("IN THE FIELD / DAY 6" in the red line and again as the
// first typed line of the paper) and, when the title was only the record's first sentence cut short, said that again above the full text.
// 1: the stamp and OBSERVATION lead-in are removed from the paper whatever its kind/mode, and a title that is the paper's own first words is not set
// twice (also on the plain sheet). 0: as before.
static TAutoConsoleVariable<int32> CVarKnowledgeTidy(TEXT("s47.ui.KnowledgeTidy"), 1,
	TEXT("KNOWLEDGE-TIDY-20261127: a Knowledge sheet shows its stamp and its opening sentence once. 0: as before."), ECVF_Default);
static UTexture2D* NbSharpen(UTexture2D* T)
{
	if (!T || CVarNbSharpArt.GetValueOnGameThread() == 0) return T;
	T->Filter = TF_Bilinear;
	T->AddressX = TA_Clamp;
	T->AddressY = TA_Clamp;
	T->NeverStream = true;
	T->UpdateResource();
	return T;
}

struct FS47NbArt
{
	// bokoppslag.png cut to the book, 1475 x 993 px, halved at the spine (x 737). Its pages' light fields: x 53..724 and 744..1423,
	// y 31..947. The book is drawn so that those fields lie under the notebook's page fields (172..792 and 808..1428, 88..822 at
	// 1600 x 900) at one scale K; the halves are nine-sliced only across the pages' plain middles (the cover, the edges and the rings
	// keep their proportions).
	static constexpr float PxW = 1475.f, PxH = 993.f, Cut = 737.f, PageL = 53.f, PageT = 31.f, PageB = 947.f, PageR = 1423.f;
	static constexpr float K = 734.f / (PageB - PageT);
	static constexpr float X = 172.f - PageL * K, Y = 88.f - PageT * K, H = PxH * K;
	static constexpr float LeftW = 792.f + (Cut - 724.f) * K - X;
	static constexpr float W = 1428.f + (PxW - PageR) * K - X;
	// NOTEBOOK-FIX-20261118: the rings and their punched holes lie across x 702..769 of the book (measured in bokoppslag.png),
	// inside the halves' unscaled spine slices; the pages' paper, lines and margin stop 2 px short of them
	static constexpr float RingL = 702.f, RingR = 769.f;
	static constexpr float SpineInL = 792.f - (X + LeftW - (Cut - RingL) * K) + 2.f, SpineInR = (X + LeftW + (RingR - Cut) * K) - 808.f + 2.f;
	static_assert(RingL > Cut - 70.f && RingR < Cut + 70.f, "the rings must lie in the halves' unscaled spine slices (BookLB/BookRB margins)");
	UTexture2D *BookL = nullptr, *BookR = nullptr, *Paper = nullptr, *Tab = nullptr, *TabOn = nullptr, *Evidence = nullptr, *Note = nullptr,
		*PostIt = nullptr, *Tape = nullptr, *Clip = nullptr, *Flashlight = nullptr, *FlashlightPencil = nullptr;
	FSlateBrush BookLB, BookRB, PaperB, TabB, TabOnB, EvidenceB, NoteB, PostItB, TapeB, ClipB;
	FString Dir;
	bool Book() const { return BookL && BookR; }
	// a Kit item's drawing by its stable id (field_notebook_<id>.png, ':' as '_'), loaded the first time it is asked for; a miss is kept too
	UTexture2D* Icon(const FString& Id) const
	{
		if (Id.IsEmpty()) return nullptr;
		// NOTEBOOK-ICONS-20261123: the pencil sketch first when the cvar is on (own cache, so a switch at runtime is honoured)
		if (CVarNbPencilIcons.GetValueOnGameThread() != 0)
			if (UTexture2D* P = Cached(Id, true)) return P;
		return Cached(Id, false);
	}
	// the flashlight drawn large: the pencil sketch when it is wanted and staged, else the old drawing
	UTexture2D* Lamp() const { return FlashlightPencil && CVarNbPencilIcons.GetValueOnGameThread() != 0 ? FlashlightPencil : Flashlight; }
	static TSharedRef<const FS47NbArt> Load(const FString& InDir)
	{
		using S47Game::P;
		using S47Game::P2;
		TSharedRef<FS47NbArt> A = MakeShared<FS47NbArt>();
		A->Dir = InDir;
		auto Get = [&InDir](const TCHAR* Name) { return NbSharpen(S47Image::FromFile(InDir / (FString(Name) + TEXT(".png")))); };
		auto Ratio = [](const UTexture2D* T) { return T ? float(T->GetSizeX()) / float(FMath::Max(1, T->GetSizeY())) : 0.f; };
		auto Brush = [](FSlateBrush& B, UTexture2D* T, ESlateBrushDrawType::Type As, const FMargin& M, const FVector2D& Size)
		{
			if (!T) return;
			B.SetResourceObject(T);
			B.DrawAs = As;
			B.Margin = M;
			B.ImageSize = Size;
			B.Tiling = ESlateBrushTileType::NoTile;
		};
		A->BookL = Get(TEXT("nb_book_left")); A->BookR = Get(TEXT("nb_book_right"));
		if (FMath::Abs(Ratio(A->BookL) - Cut / PxH) > 0.01f || FMath::Abs(Ratio(A->BookR) - (PxW - Cut) / PxH) > 0.01f) A->BookL = A->BookR = nullptr;
		Brush(A->BookLB, A->BookL, ESlateBrushDrawType::Box, FMargin(110.f / Cut, 0, 70.f / Cut, 0), P2(Cut * K, H));
		Brush(A->BookRB, A->BookR, ESlateBrushDrawType::Box, FMargin(70.f / (PxW - Cut), 0, 98.f / (PxW - Cut), 0), P2((PxW - Cut) * K, H));
		A->Paper = Get(TEXT("nb_paper"));
		Brush(A->PaperB, A->Paper, ESlateBrushDrawType::Image, FMargin(0), P2(620, 734));
		A->Tab = Get(TEXT("nb_tab")); A->TabOn = Get(TEXT("nb_tab_on"));
		Brush(A->TabB, A->Tab, ESlateBrushDrawType::Box, FMargin(0.02f, 0.12f, 0.06f, 0.12f), P2(45 * Ratio(A->Tab), 45));
		Brush(A->TabOnB, A->TabOn, ESlateBrushDrawType::Box, FMargin(0.02f, 0.12f, 0.06f, 0.12f), P2(45 * Ratio(A->TabOn), 45));
		A->Evidence = Get(TEXT("nb_evidence"));
		Brush(A->EvidenceB, A->Evidence, ESlateBrushDrawType::Box, FMargin(0.05f, 0.17f, 0.05f, 0.07f), P2(524, 524 / FMath::Max(0.1f, Ratio(A->Evidence))));
		A->Note = Get(TEXT("nb_note"));
		Brush(A->NoteB, A->Note, ESlateBrushDrawType::Image, FMargin(0), P2(400, 400 / FMath::Max(0.1f, Ratio(A->Note))));
		A->PostIt = Get(TEXT("nb_postit"));
		Brush(A->PostItB, A->PostIt, ESlateBrushDrawType::Box, FMargin(0.08f), P2(250, 250));
		A->Tape = Get(TEXT("nb_tape"));
		Brush(A->TapeB, A->Tape, ESlateBrushDrawType::Image, FMargin(0), P2(54, 16));
		A->Clip = Get(TEXT("nb_clip"));
		Brush(A->ClipB, A->Clip, ESlateBrushDrawType::Image, FMargin(0), P2(24, 24 / FMath::Max(0.1f, Ratio(A->Clip))));
		A->Flashlight = Get(TEXT("nb_flashlight"));
		A->FlashlightPencil = Get(TEXT("pencil_nb_flashlight"));
		return A;
	}
	// the build's pictures, loaded the first time a notebook opens
	static TSharedRef<const FS47NbArt> Shared()
	{
		static TSharedPtr<const FS47NbArt> One;
		if (!One.IsValid()) One = Load(FPaths::ProjectContentDir() / TEXT("WebData/art"));
		return One.ToSharedRef();
	}
private:
	UTexture2D* Cached(const FString& Id, bool bPencil) const
	{
		const FString Key = bPencil ? TEXT("pencil/") + Id : Id;
		if (NoIcon.Contains(Key)) return nullptr;
		if (const TWeakObjectPtr<UTexture2D>* Have = Icons.Find(Key); Have && Have->IsValid()) return Have->Get();
		UTexture2D* T = NbSharpen(S47Image::FromFile(Dir / (FString(bPencil ? TEXT("pencil_") : TEXT("")) + TEXT("field_notebook_") + Id.Replace(TEXT(":"), TEXT("_")) + TEXT(".png"))));
		if (T) Icons.Add(Key, T); else NoIcon.Add(Key);
		return T;
	}
	mutable TMap<FString, TWeakObjectPtr<UTexture2D>> Icons;
	mutable TSet<FString> NoIcon;
};
TSharedPtr<const FS47NbArt> SS47Notebook::ArtOverride;

namespace
{
	using S47Game::P;
	using S47Game::P2;
	using S47Game::C;

	// the page's own colours (notebook.html)
	FLinearColor Ph2Red() { return C(0x8a3b2c); }       // .ph2: the line under a heading
	FLinearColor UseInk() { return C(0x5d4f3a); }       // .use: the actions at a page's foot
	FLinearColor TypedInk() { return C(0x25211a); }     // .desc
	const FButtonStyle* Flat() { return &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"); }

	// A search field printed on the notebook paper, with a stronger rule while editing.
	const FEditableTextBoxStyle* PaperSearch()
	{
		using namespace S47Game;
		static const FEditableTextBoxStyle Style = []
		{
			FEditableTextBoxStyle Search = FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
			Search.SetBackgroundImageNormal(*Box(C(0xf5edd8), C(0x85755c), 1.f, 3.f))
				.SetBackgroundImageHovered(*Box(C(0xfcf4df), C(0x85755c), 1.f, 3.f))
				.SetBackgroundImageFocused(*Box(C(0xfcf4df), C(0x273653), 1.5f, 3.f))
				.SetForegroundColor(TypedInk()).SetFocusedForegroundColor(C(0x273653))
				.SetPadding(FMargin(P(8), P(3)));
			return Search;
		}();
		return &Style;
	}

	// a button that is only its content (not focusable: the notebook keeps the keys)
	TSharedRef<SButton> Click(const TSharedRef<SWidget>& Content, TFunction<void()> Fn)
	{
		return SNew(SButton).ButtonStyle(Flat()).ContentPadding(0).IsFocusable(false)
			.OnClicked_Lambda([Fn] { if (Fn) Fn(); return FReply::Handled(); })[Content];
	}

	TSharedRef<SWidget> NotebookCap(const FString& Keyboard, const FString& Pad, S47Game::EKey Style, float Size)
	{
		using namespace S47Game;
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Keyboard] { return !S47Gamepad::UsingGamepad() && !Keyboard.IsEmpty() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })[Keycap(Keyboard, Style, Size)]]
			+ SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Pad] { return S47Gamepad::UsingGamepad() && !Pad.IsEmpty() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })[Keycap(Pad, Style, Size)]];
	}

	// the spiral down the gutter (.rings: a bar of wire every 46px)
	class SRings : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SRings) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(8, 8); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f S = FVector2f(G.GetLocalSize());
			const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
			for (float Y = P(22); Y + P(10) <= S.Y; Y += P(46))
			{
				FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(S.X, P(8)), FSlateLayoutTransform(FVector2f(0, Y))), White, ESlateDrawEffect::None, C(0xa69d86));
				FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(S.X, P(2)), FSlateLayoutTransform(FVector2f(0, Y + P(8)))), White, ESlateDrawEffect::None, C(0x504b41));
			}
			return Layer + 1;
		}
	};

	// FIELDNOTEBOOK-ART-20261118: the drawn book (bokoppslag.png) in its two halves, over the whole of FS47NbArt's book box
	class SNbBook : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SNbBook) {}
			SLATE_ARGUMENT(TSharedPtr<const FS47NbArt>, Art)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Art = A._Art; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(8, 8); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			if (!Art.IsValid() || !Art->Book()) return Layer;
			const FVector2f S = FVector2f(G.GetLocalSize());
			const float Lw = S.X * (FS47NbArt::LeftW / FS47NbArt::W);
			FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(Lw, S.Y), FSlateLayoutTransform()), &Art->BookLB, ESlateDrawEffect::None, FLinearColor::White);
			FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(S.X - Lw, S.Y), FSlateLayoutTransform(FVector2f(Lw, 0.f))), &Art->BookRB, ESlateDrawEffect::None, FLinearColor::White);
			return Layer + 1;
		}
	private:
		TSharedPtr<const FS47NbArt> Art;
	};

	// FIELDNOTEBOOK-ART-20261118: the flashlight as the game has it now (its switch and battery; the battery only where it drains,
	// Freeform); false with no lamp taken (a test, the title screen)
	struct FLampNow { bool bOn = false, bBattery = false, bCharging = false; int32 Pct = 0; };
	bool LampNow(FLampNow& L)
	{
		const US47Main* M = US47Main::Get(nullptr);
		if (!M || !M->Night || !M->Night->Flashlight.IsValid() || !M->Night->Flashlight->bHave) return false;
		const FS47Flashlight& F = *M->Night->Flashlight;
		L.bOn = F.bOn;
		L.bBattery = F.bDrains;
		L.Pct = FMath::RoundToInt32(100 * F.BatteryLevel());
		L.bCharging = !F.bOn && M->IsFreeform() && M->Freeform.IsValid() && M->Freeform->Field.IsValid() && M->Freeform->Field->LampCharging();
		return true;
	}
	// NOTEBOOK-FIX-20261118: a 1986 lamp has no battery gauge: the notebook says how the battery feels, not a percentage (the game's
	// battery itself is unchanged)
	const TCHAR* BatteryWord(int32 Pct) { return Pct >= 70 ? TEXT("Fresh") : Pct >= 40 ? TEXT("Good") : Pct >= 15 ? TEXT("Weak") : TEXT("Dying"); }
	// a lamp's given words with each "NN%" as its word (US47Flow::KitItems writes "Off / 80%" and "Battery 80%.")
	FString NoPercent(const FString& S)
	{
		FString Out;
		for (int32 I = 0; I < S.Len(); ++I)
		{
			int32 E = I;
			while (E < S.Len() && FChar::IsDigit(S[E])) ++E;
			if (E > I && E < S.Len() && S[E] == TEXT('%') && (I == 0 || !FChar::IsDigit(S[I - 1])))
			{
				FString Word = BatteryWord(FCString::Atoi(*S.Mid(I, E - I)));
				if (I > 0 && S[I - 1] == TEXT(' ') && Out.Len() > 1 && Out[Out.Len() - 2] != TEXT('/')) Word = Word.ToLower(); // within a sentence
				Out += Word;
				I = E;
				continue;
			}
			Out.AppendChar(S[I]);
		}
		return Out;
	}
	bool IsLamp(const FS47KitItem& K) { return K.Id == TEXT("flashlight") || (K.Id.IsEmpty() && K.Art == TEXT("flashlight")); }
	// the lamp's line on the kit page, live (US47Flow::KitItems' words); the line the page was given while there is no lamp
	FString LampLine(const FS47KitItem& K)
	{
		FLampNow L;
		if (!LampNow(L)) return NoPercent(K.State);
		const TCHAR* Word = L.bOn ? TEXT("On") : L.bCharging ? TEXT("Charging") : TEXT("Off");
		return L.bBattery ? FString::Printf(TEXT("%s / %s"), Word, BatteryWord(L.Pct)) : FString(Word);
	}
	// a kit item's note as the notebook writes it (the lamp's without a percentage)
	FString KitNote(const FS47KitItem& K) { return IsLamp(K) ? NoPercent(K.Note) : K.Note; }
	// NOTEBOOK-R2-20261119 (critic round 2: the kit by «needs you now»): a line that wants the player now: the lamp's battery weak or
	// dying, a thing run out («No plaster», «Compatible relays: none»), a tank at a quarter or less. Only from the words already on it.
	bool KitNeedsYou(const FS47KitItem& K)
	{
		if (IsLamp(K)) { FLampNow L; if (LampNow(L)) return L.bBattery && L.Pct < 40; }
		const FString S = NoPercent(K.State).TrimStartAndEnd();
		if (S.StartsWith(TEXT("No "), ESearchCase::CaseSensitive) || S.EndsWith(TEXT(": none")) || S.Contains(TEXT("Weak"), ESearchCase::CaseSensitive) || S.Contains(TEXT("Dying"), ESearchCase::CaseSensitive)) return true;
		FString Have, Of;
		if (K.Name.Contains(TEXT("fuel")) && S.Split(TEXT(" / "), &Have, &Of) && FCString::Atof(*Of) > 0.f && FCString::Atof(*Have) <= 0.25f * FCString::Atof(*Of)) return true;
		return false;
	}
	// NOTEBOOK-R2-20261119 (critic round 2: small grey and red print): the dark ink of the small lines under an entry (16 px or more)
	FLinearColor DarkInk() { return C(0x3a3026); }
	// NOTEBOOK-R2-20261119 (critic round 2: «new since last look»): the red NEW stamp on a row not yet looked at, and the red count on a
	// tab; each shown while Count/bShown says so
	TSharedRef<SWidget> NewStamp(TAttribute<EVisibility> Shown)
	{
		using namespace S47Game;
		return SNew(SBox).Visibility(Shown).VAlign(VAlign_Top)
			[SNew(SBorder).BorderImage(Box(C(0xf6efe0, 0.6f), StampRed(), 1.5f, 2.f)).Padding(FMargin(P(5), 0, P(5), P(1)))
				[SNew(STextBlock).Text(FText::FromString(TEXT("NEW"))).Font(Term(18, 2)).ColorAndOpacity(StampRed())]];
	}
	TSharedRef<SWidget> CountDot(TFunction<int32()> Count)
	{
		using namespace S47Game;
		return SNew(SBox).VAlign(VAlign_Center).Visibility_Lambda([Count] { return Count && Count() > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[SNew(SBox).MinDesiredWidth(P(24)).HeightOverride(P(24))
				[SNew(SBorder).BorderImage(Box(C(0xa3271c), C(0x5a140c), 1.f, 12.f)).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(P(5), 0))
					[SNew(STextBlock).Font(Term(18, 1)).ColorAndOpacity(C(0xfff4e0)).Text_Lambda([Count] { const int32 N = Count ? Count() : 0; return FText::FromString(N > 9 ? FString(TEXT("9+")) : FString::FromInt(N)); })]]];
	}
	// NOTEBOOK-R2-20261119 (critic round 2: a list cut off mid-section): «MORE BELOW» at the foot of a scrolling page while it has more
	TSharedRef<SWidget> MoreCue(const TSharedPtr<SScrollBox>& Scroll)
	{
		using namespace S47Game;
		const TWeakPtr<SScrollBox> Weak = Scroll;
		return SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Bottom).Visibility_Lambda([Weak]
			{
				const TSharedPtr<SScrollBox> S = Weak.Pin();
				return S && S->GetScrollOffsetOfEnd() - S->GetScrollOffset() > 2.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
			[SNew(SBorder).BorderImage(Box(C(0xf3ead2, 0.94f), C(0x273653, 0.5f), 1.f, 3.f)).Padding(FMargin(P(8), P(1)))
				[SNew(STextBlock).Text(FText::FromString(TEXT("MORE BELOW  v"))).Font(Term(18, 1)).ColorAndOpacity(InkBlue())]];
	}
	// NOTEBOOK-R2-20261119 (critic round 2: the same facts three times): a line's words as letters and digits only, lower case, single
	// spaced; Echoes: the shorter one's words stand in the longer one (an EVENTS line and the field record it came from)
	FString Flatten(const FString& S)
	{
		FString Out;
		bool bSpace = false;
		for (const TCHAR Ch : S)
		{
			if (FChar::IsAlnum(Ch)) { if (bSpace && Out.Len()) Out.AppendChar(TEXT(' ')); Out.AppendChar(FChar::ToLower(Ch)); bSpace = false; }
			else bSpace = true;
		}
		return Out;
	}
	bool Echoes(const FString& FlatShort, const FString& FlatLong) { return FlatShort.Len() >= 14 && FlatLong.Contains(FlatShort, ESearchCase::CaseSensitive); }

	// the four arrow keys' arrows, drawn (VT323 has none)
	class SArrows : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SArrows) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(P(4 * 14 + 3 * 8), P(22)); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FLinearColor Col = S47Game::Paper();
			const float Y = P(11), H = P(5), Wd = FMath::Max(1.f, P(1.4f));
			auto Arrow = [&](float Cx, FVector2f Dir)
			{
				const FVector2f Cn(Cx, Y), Tip = Cn + Dir * P(6), Tail = Cn - Dir * P(6), Side(-Dir.Y, Dir.X);
				FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ Tail, Tip }, ESlateDrawEffect::None, Col, true, Wd);
				FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ Tip - Dir * H + Side * H * 0.8f, Tip, Tip - Dir * H - Side * H * 0.8f }, ESlateDrawEffect::None, Col, true, Wd);
			};
			Arrow(P(7), FVector2f(-1, 0)); Arrow(P(29), FVector2f(1, 0)); Arrow(P(51), FVector2f(0, -1)); Arrow(P(73), FVector2f(0, 1));
			return Layer + 1;
		}
	};

	// NOTEBOOK-NOW-20261122 (A16 b, s47.notebook.Unease): how unsteady the hand is on the pages being built (S47NbUnease::FLook::Shake,
	// set by Build and BuildRight from the book's look): each line of the hand tilted and slanted a hair by its own words
	// (S47NbUnease::ShakeOf, about its left end), set once as the line is made; the layout keeps the line's own box
	float GNbHandShake = 0.f;
	TSharedRef<STextBlock> NbShaken(const TSharedRef<STextBlock>& T, const FString& Words, float Part = 1.f)
	{
		if (GNbHandShake * Part <= 0.f) return T;
		T->SetRenderTransformPivot(FVector2D(0.f, .5f));
		T->SetRenderTransform(TOptional<FSlateRenderTransform>(S47NbUnease::ShakeOf(GNbHandShake * Part, Words)));
		return T;
	}

	// a page's heading in the hand and the line under it (.ph, .ph2)
	TSharedRef<SWidget> Head(const FString& Title, const FString& Line)
	{
		using namespace S47Game;
		TSharedRef<SVerticalBox> B = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).MinDesiredHeight(P(56))[NbShaken(SNew(STextBlock).Text(FText::FromString(Title)).Font(Hand(48)).ColorAndOpacity(InkBlue()), Title, .6f)]];
		// NOTEBOOK-R2-20261119: the line under the heading in dark ink at 18 (was a small red 16)
		if (!Line.IsEmpty()) B->AddSlot().AutoHeight().Padding(P(2), 0, 0, 0)[SNew(STextBlock).Text(FText::FromString(Line)).Font(Term(18, 1)).AutoWrapText(true).ColorAndOpacity(DarkInk())];
		return B;
	}

	// a text in the hand on the page's lines (34px apart)
	TSharedRef<STextBlock> Inked(const FString& S, float Px = 30.f, const FLinearColor& Col = S47Game::InkBlue())
	{
		using namespace S47Game;
		return NbShaken(SNew(STextBlock).Text(FText::FromString(S)).Font(Hand(Px)).ColorAndOpacity(Col).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(Px), 34)), S);
	}
	TSharedRef<STextBlock> Typed(const FString& S, float Px = 19.f, const FLinearColor& Col = TypedInk(), float Pitch = 34.f)
	{
		using namespace S47Game;
		return SNew(STextBlock).Text(FText::FromString(S)).Font(Type(Px)).ColorAndOpacity(Col).AutoWrapText(true).LineHeightPercentage(LinePercent(Type(Px), Pitch));
	}
	TSharedRef<SWidget> Empty(const FString& S)
	{
		// (.empty: read as a description, UI.notebook's descriptionReadings)
		return SNew(SBox).Padding(FMargin(0, P(10), 0, 0))[Typed(S, 18.f, C(0x4a4136))]; // NOTEBOOK-R2-20261119: dark, not grey
	}

	// a picture by its data URL or its art name (core/art.ts)
	UTexture2D* Picture(const FString& Src)
	{
		if (Src.IsEmpty()) return nullptr;
		return Src.StartsWith(TEXT("data:")) ? S47Image::FromDataUrl(Src) : S47Image::Art(Src);
	}

	// CONTROLS: every control, keyboard and mouse, and a phone or tablet (the hints about them are
	// said only once on a device, core/hints.ts, so they are all kept here). The keyboard's page shows
	// the keys as bound (S47Keys, Settings > Controls), where the web version's are fixed; with the
	// keys the game came with it reads as the web's table.
	struct FCtlGroup { FString Head; TArray<TPair<FString, FString>> Rows; };
	struct FCtlPage { FString Title; TArray<FCtlGroup> Groups; };

	// The keyboard table describes the two rebound keyboard/mouse slots. KeysOf also contains
	// fixed Xbox gameplay aliases, which belong to the controller hints rather than this table.
	TArray<FKey, TInlineAllocator<2>> KeyboardKeys(FName Action)
	{
		TArray<FKey, TInlineAllocator<2>> Out;
		for (int32 Slot = 0; Slot < 2; ++Slot)
		{
			const FKey K = S47Keys::Key(Action, Slot);
			if (K.IsValid() && !K.IsGamepadKey()) Out.Add(K);
		}
		return Out;
	}

	// an action's keys for the key column: "Tab, N", "E, Enter" ("(no key)" when it has none)
	FString KeysSaid(FName Action, bool bFirstOnly = false)
	{
		TArray<FString> W;
		for (const FKey& K : KeyboardKeys(Action))
		{
			FString N = K == EKeys::Escape ? FString(TEXT("Esc")) : S47Keys::Name(K);
			if (N.StartsWith(TEXT("a "))) N.RightChopInline(2);
			if (N.StartsWith(TEXT("the "))) N.RightChopInline(4);
			if (!N.IsEmpty()) N[0] = FChar::ToUpper(N[0]);
			W.Add(N);
			if (bFirstOnly) break;
		}
		return W.IsEmpty() ? FString(TEXT("(no key)")) : FString::Join(W, TEXT(", "));
	}
	// an action's key in a sentence ("Shift: run."), "(no key)" when it has none
	FString KeySaid(FName Action)
	{
		const TArray<FKey, TInlineAllocator<2>> Keys = KeyboardKeys(Action);
		const FString S = Keys.Num() ? S47Keys::Name(Keys[0]) : FString();
		return S.IsEmpty() ? FString(TEXT("(no key)")) : S;
	}

	// the four walk keys: "W A S D, arrows" (each slot's keys in the order forward, left, back, right)
	FString WalkKeys()
	{
		static const FName Move[4] = { TEXT("forward"), TEXT("left"), TEXT("back"), TEXT("right") };
		const FKey Arrows[4] = { EKeys::Up, EKeys::Left, EKeys::Down, EKeys::Right };
		TArray<FString> Out;
		for (int32 Slot = 0; Slot < 2; ++Slot)
		{
			TArray<FString> W;
			bool bAny = false, bArrows = true;
			for (int32 i = 0; i < 4; ++i)
			{
				const FKey K = S47Keys::Key(Move[i], Slot);
				bAny |= K.IsValid();
				bArrows &= K == Arrows[i];
				W.Add(K.IsValid() ? S47Keys::Short(K) : FString(TEXT("-")));
			}
			if (bAny) Out.Add(bArrows ? FString(TEXT("arrows")) : FString::Join(W, TEXT(" ")));
		}
		return Out.IsEmpty() ? FString(TEXT("(no key)")) : FString::Join(Out, TEXT(", "));
	}

	FCtlPage Controls(bool bPhone, bool bPad = false)
	{
		if (bPad)
		{
		FCtlPage PadPage = { TEXT("Controller"), {
			{ TEXT("On foot"), {
				{ TEXT("LS / L3"), TEXT("Walk / run.") },
				{ TEXT("RS"), TEXT("Look around.") },
				{ TEXT("A / B"), TEXT("Use / the other choice, or the takeout bag.") },
				{ TEXT("X / RT"), TEXT("Raise or lower the camera / shutter while raised.") },
				{ TEXT("LT / Y"), TEXT("Hold to look closer / jump.") },
				{ TEXT("D-pad Up / Down"), TEXT("Flashlight / the walkie: call Dale, or answer him. In the truck, Down is the radio.") },
				{ TEXT("RS click"), TEXT("Keep low, or stand up again.") },
				{ TEXT("D-pad Left / Right"), TEXT("Map / spoken description.") },
				{ TEXT("LB / View"), S47Gamepad::PadAll() ? TEXT("The notebook (View: the two-squares button, at once; LB: when you let go).") : TEXT("The notebook (View: the two-squares button).") },
				{ TEXT("RB / Menu"), TEXT("The case board / pause, settings, save and load.") } } },
			{ TEXT("In the truck"), {
				{ TEXT("LS / RS"), TEXT("Steer / look around the cab.") },
				{ TEXT("RT / LT"), TEXT("Throttle / brake or reverse.") },
				{ TEXT("A, stopped"), TEXT("Get out, or turn the key when the engine has died.") },
				{ TEXT("D-pad Down"), TEXT("The radio: on, the next station, off.") } } },
			{ TEXT("Menus and the case board"), {
				{ TEXT("D-pad / A / B"), TEXT("Select / confirm / go back.") },
				{ TEXT("LB / RB"), TEXT("Turn tabs. On the case board: zoom out / in.") },
				{ TEXT("RS / A held"), TEXT("Move a pointer / click or drag a card, tracing or thread.") } } }
		} };
		// PADALL-20261201: the kit on the LB layer, and the board's pin jump (s47.input.PadAll)
		if (S47Gamepad::PadAll())
		{
			PadPage.Groups.Add({ TEXT("LB held (the kit)"), {
				{ TEXT("LB + A / B"), TEXT("Field recorder: record, stop / the sample kit: one jar.") },
				{ TEXT("LB + X"), TEXT("Hold to throw what you carry; tap to set it down or pocket a stone.") },
				{ TEXT("LB + Y"), TEXT("Walkie channel: 1 Dale, 2 service band, 3 nobody.") },
				{ TEXT("LB + D-pad Up / Down"), TEXT("Geiger counter / talk on the walkie, in the truck too.") },
				{ TEXT("LB alone"), TEXT("The notebook, when you let go of LB (no longer on the press). View opens it at once.") } } });
			PadPage.Groups.Add({ TEXT("Papers and the case board"), {
				{ TEXT("D-pad Left / Right, LB / RB"), TEXT("Turn a page back / on.") },
				{ TEXT("RS / LS click"), TEXT("Case board: the pointer to the next / previous pin.") },
				{ TEXT("X held + D-pad"), TEXT("On a slider or knob: ten steps at a time.") } } });
		}
		return PadPage;
		}
		if (!bPhone)
		{
			auto First = [](const TCHAR* A) { return KeysSaid(A, true); };
			// (Space is both the jump and the shutter until one of them is given another key)
			const FKey Jump = S47Keys::Key(TEXT("jump"), 0);
			const TArray<FKey, TInlineAllocator<2>> Shutter = KeyboardKeys(TEXT("shutter"));
			const bool bShared = Jump.IsValid() && Shutter.Num() == 1 && Shutter[0] == Jump;
			FCtlGroup Foot = { TEXT("On foot"), {
				{ WalkKeys(), FString::Printf(TEXT("Walk. %s: run."), *KeySaid(TEXT("run"))) },
				{ TEXT("Mouse"), TEXT("Look. Click once to take the mouse.") },
				{ KeysSaid(TEXT("use")) + TEXT(", click"), TEXT("Use what you aim at. Put a paper back.") },
				{ KeysSaid(TEXT("zoom")) + TEXT(", held"), TEXT("A closer look at what the crosshair is on.") },
				{ KeysSaid(TEXT("light")), TEXT("The flashlight, once you have it.") },
				{ KeysSaid(TEXT("camera")), TEXT("Raise or lower the field camera.") } } };
			if (bShared) Foot.Rows.Add({ KeysSaid(TEXT("jump")), TEXT("Jump. With the camera raised: the shutter.") });
			else
			{
				Foot.Rows.Add({ KeysSaid(TEXT("jump")), TEXT("Jump.") });
				Foot.Rows.Add({ KeysSaid(TEXT("shutter")), TEXT("The shutter, with the camera raised.") });
			}
			// (the second choice and the case board have rows of their own here; the web's table has neither)
			Foot.Rows.Add({ KeysSaid(TEXT("alt")), TEXT("Takeout bag: set down, stow, take out, throw. At a prompt: the other choice.") });
			// M7-HUD-20261109: loose things in the hand, and the stones (PHYSICS-20261108, STONE-POCKET-20261109)
			Foot.Rows.Add({ KeysSaid(TEXT("throw")), TEXT("Hold to throw what you carry. Tap: set it down, or pocket a stone (three fit) or take one out.") });
			Foot.Rows.Add({ KeysSaid(TEXT("notebook")), FString::Printf(TEXT("The notebook. %s: its map. %s: the kit. %s: these controls."), *KeySaid(TEXT("map")), *KeySaid(TEXT("kit")), *KeySaid(TEXT("controls"))) });
			Foot.Rows.Add({ KeysSaid(TEXT("board")), TEXT("The case board, once there is one.") });
			Foot.Rows.Add({ KeysSaid(TEXT("pause")), TEXT("Pause: settings, save and load.") });
			Foot.Rows.Add({ KeysSaid(TEXT("mark")), TEXT("Mark this moment in the play log (screenshot).") }); // PLAYLOG-20261115 (S47PlayLog.h)
			FCtlGroup Truck = { TEXT("In the truck"), {
				{ First(TEXT("forward")) + TEXT(", ") + First(TEXT("back")), FString::Printf(TEXT("Throttle and brake. %s at a stop: reverse."), *KeySaid(TEXT("back"))) },
				{ First(TEXT("left")) + TEXT(", ") + First(TEXT("right")), TEXT("Steer.") },
				{ TEXT("Mouse"), TEXT("Look around the cab.") },
				{ KeysSaid(TEXT("radio")) + TEXT(", or click the radio"), TEXT("The radio: on, the next station, off.") },
				{ First(TEXT("use")) + TEXT(", stopped"), TEXT("Get out. Engine dead: turn the key.") } } };
			// HEADLIGHT-BLINK-20261122 (s47.truck.Blink): F in the cab flashes the headlights, or works the spotlight once it is fitted
			Truck.Rows.Add({ KeysSaid(TEXT("light")), FS47Truck::BlinkEnabled() ? TEXT("Flash the headlights. The roof spotlight, once fitted.") : TEXT("The roof spotlight, once fitted.") });
			// SNEAK-20261108 and WALKIE-USE-20261108
			FCtlGroup Low = { TEXT("Walkie and keeping low"), {
				{ KeysSaid(TEXT("crouch")), TEXT("Keep low or stand: slower, quieter, harder to see.") },
				{ KeysSaid(TEXT("walkie")), TEXT("Walkie (once carried): call Dale, or answer him.") },
				{ KeysSaid(TEXT("channel")), TEXT("Walkie channel: 1 Dale, 2 service band, 3 nobody.") },
				// M7-HUD-20261109: the field recorder and the counter, carried as the walkie is (TAPE-20261108, GEIGER-20261108)
				{ KeysSaid(TEXT("tape")), TEXT("The field recorder (once carried): record / stop.") },
				{ KeysSaid(TEXT("counter")), TEXT("The Geiger counter (once built): up / away.") },
				// DISCOVER-20261114: the sample kit's key was on no page; NOTEBOOK-FIX2-20261118: a short row here, the full words in Settings' key list
				{ KeysSaid(TEXT("sample")), TEXT("The sample kit: one jar of what is there.") } } };
			return { TEXT("Keyboard and mouse"), { Foot, Truck, Low } };
		}
		static const FCtlPage Phone = { TEXT("Phone and tablet"), {
			{ TEXT("On foot"), {
				{ TEXT("Left thumb"), TEXT("Walk.") },
				{ TEXT("Right thumb"), TEXT("Look.") },
				{ TEXT("Tap, or Use"), TEXT("Use a thing. Tap a paper to put it back.") },
				{ TEXT("Zoom, held"), TEXT("A closer look.") },
				{ TEXT("Light"), TEXT("The flashlight, once you have it.") },
				{ TEXT("Camera"), TEXT("Raise or lower the field camera. Shutter: take the picture.") },
				{ TEXT("Notes"), TEXT("The notebook.") },
				{ TEXT("II"), TEXT("Pause: settings, save and load.") } } },
			{ TEXT("In the truck"), {
				{ TEXT("Left stick"), TEXT("Throttle, brake and steering.") },
				{ TEXT("Radio, or tap it"), TEXT("The radio: on, the next station, off.") },
				{ TEXT("Get out"), TEXT("Stopped: out of the truck. Turn the key: when the engine has died.") } } } } };
		return Phone;
	}

	TSharedRef<SWidget> ControlsBlock(const FCtlPage& Pg)
	{
		using namespace S47Game;
		TSharedRef<SVerticalBox> B = SNew(SVerticalBox);
		B->AddSlot().AutoHeight()[Head(Pg.Title, FString())];
		// NOTEBOOK-FIX2-20261118: the rows' words shortened so the keyboard page's last group (walkie and keeping low) stands too.
		// NOTEBOOK-FIX-20261118: a little tighter than the other pages (key 18, words 14, 2 px between rows, a narrower key column) so
		// that each page's groups through the truck and the menus stand without scrolling at 1600 x 900
		for (const FCtlGroup& G : Pg.Groups)
		{
			B->AddSlot().AutoHeight().Padding(0, P(6), 0, P(2))[SNew(STextBlock).Text(FText::FromString(G.Head.ToUpper())).Font(Term(18, 2)).ColorAndOpacity(Ph2Red())];
			for (const TPair<FString, FString>& R : G.Rows)
			{
				B->AddSlot().AutoHeight().Padding(0, 0, 0, P(2))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(P(156))[SNew(STextBlock).Text(FText::FromString(R.Key)).Font(Term(18)).ColorAndOpacity(C(0x2e2a22)).AutoWrapText(true)]]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(P(10), P(1), 0, 0)[SNew(STextBlock).Text(FText::FromString(R.Value)).Font(Type(14)).ColorAndOpacity(C(0x4c463a)).AutoWrapText(true)]
				];
			}
		}
		return B;
	}

	/** Initials for an empty frame: first and last name, without a title or "the". */
	FString Initials(const FString& Name)
	{
		TArray<FString> W;
		Name.ParseIntoArrayWS(W);
		W.RemoveAll([](const FString& Xw) { const FString L = Xw.ToLower(); return L == TEXT("dr") || L == TEXT("dr.") || L == TEXT("the"); });
		FString S;
		if (W.Num()) S += W[0].Left(1);
		if (W.Num() > 1) S += W.Last().Left(1);
		return S.ToUpper();
	}

	// ui/kitArt.ts KIT_ART: the drawings beside the things in the Kit tab (Content/WebData/art)
	FString KitArt(const FString& Art)
	{
		return Art == TEXT("nickel") ? TEXT("kit_nickel_1947") : TEXT("kit_") + Art;
	}

	const float TILT[8] = { -1.4f, 0.9f, -0.5f, 1.3f, -1.f, 0.4f, 1.1f, -0.7f };

	// ui/album.ts developing(k): a print still coming up, pale, flat and cold at first, and soft, the
	// shapes before the detail: brightness(1 + .9 (1 - k)) contrast(.25 + .75 k) saturate(k), and
	// while k < .85 blur(var(--w) * .012 (1 - k / .85)^1.5). Worked into the picture's pixels (each
	// function clamped, as a filter is); the blur three box blurs as wide as the gaussian.
	UTexture2D* Developing(const FString& Id, const FString& Url, double K)
	{
		if (K >= 1) return Picture(Url);
		static TMap<FString, TPair<int32, TStrongObjectPtr<UTexture2D>>> Cache;
		const int32 Q = FMath::RoundToInt(K * 100);
		if (const TPair<int32, TStrongObjectPtr<UTexture2D>>* Have = Cache.Find(Id); Have && Have->Key == Q && Have->Value.IsValid()) return Have->Value.Get();
		TArray<FColor> Px;
		int32 W = 0, H = 0;
		if (!S47Image::DecodePixels(Url, Px, W, H)) return nullptr;
		const double Br = 1 + 0.9 * (1 - K), Co = 0.25 + 0.75 * K, Sa = K;
		auto Cl = [](double V) { return FMath::Clamp(V, 0.0, 1.0); };
		for (FColor& Pc : Px)
		{
			double R = Cl(Pc.R / 255.0 * Br), G = Cl(Pc.G / 255.0 * Br), B = Cl(Pc.B / 255.0 * Br);
			R = Cl((R - 0.5) * Co + 0.5); G = Cl((G - 0.5) * Co + 0.5); B = Cl((B - 0.5) * Co + 0.5);
			const double R2 = (0.213 + 0.787 * Sa) * R + (0.715 - 0.715 * Sa) * G + (0.072 - 0.072 * Sa) * B;
			const double G2 = (0.213 - 0.213 * Sa) * R + (0.715 + 0.285 * Sa) * G + (0.072 - 0.072 * Sa) * B;
			const double B2 = (0.213 - 0.213 * Sa) * R + (0.715 - 0.715 * Sa) * G + (0.072 + 0.928 * Sa) * B;
			Pc.R = uint8(FMath::RoundToInt(Cl(R2) * 255)); Pc.G = uint8(FMath::RoundToInt(Cl(G2) * 255)); Pc.B = uint8(FMath::RoundToInt(Cl(B2) * 255)); Pc.A = 255;
		}
		if (K < 0.85)
		{
			// (--w is the print's width, 236 px; the picture is .875 of it)
			const double Sigma = 236 * 0.012 * FMath::Pow(1 - K / 0.85, 1.5) * W / (0.875 * 236);
			const int32 Rad = FMath::RoundToInt(FMath::Sqrt(Sigma * Sigma + 0.25) - 0.5);
			if (Rad > 0)
			{
				TArray<FColor> Tmp = Px;
				auto Pass = [&](bool bRows)
				{
					const int32 Len = bRows ? W : H, Count = bRows ? H : W;
					for (int32 N = 0; N < Count; ++N)
					{
						auto At = [&](int32 I) -> FColor& { const int32 Ci = FMath::Clamp(I, 0, Len - 1); return bRows ? Px[N * W + Ci] : Px[Ci * W + N]; };
						int32 S[3] = { 0, 0, 0 };
						for (int32 I = -Rad; I <= Rad; ++I) { const FColor& Cc = At(I); S[0] += Cc.R; S[1] += Cc.G; S[2] += Cc.B; }
						for (int32 I = 0; I < Len; ++I)
						{
							FColor& O = bRows ? Tmp[N * W + I] : Tmp[I * W + N];
							O.R = uint8(S[0] / (2 * Rad + 1)); O.G = uint8(S[1] / (2 * Rad + 1)); O.B = uint8(S[2] / (2 * Rad + 1));
							const FColor& In = At(I + Rad + 1); const FColor& Out = At(I - Rad);
							S[0] += In.R - Out.R; S[1] += In.G - Out.G; S[2] += In.B - Out.B;
						}
					}
					Px = Tmp;
				};
				for (int32 Pi = 0; Pi < 3; ++Pi) { Pass(true); Pass(false); }
			}
		}
		UTexture2D* T = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8);
		if (!T) return nullptr;
		T->SRGB = true;
		void* Data = T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(Data, Px.GetData(), W * H * sizeof(FColor));
		T->GetPlatformData()->Mips[0].BulkData.Unlock();
		T->UpdateResource();
		Cache.Add(Id, TPair<int32, TStrongObjectPtr<UTexture2D>>(Q, TStrongObjectPtr<UTexture2D>(T)));
		return T;
	}


	// ---------- PT-NOTEBOOK-20261109: Freeform's papers as the notebook shows them (the saved ones are not changed) ----------
	// what a paper is, as its card says it ("Field note", "Telex"), and the same in capitals on the open page
	FString KindWord(const FS47Doc& D, bool bFreeform = true)
	{
		// (Story's book as it was: its own four, the rest a print)
		if (!bFreeform && D.Kind != TEXT("hand") && D.Kind != TEXT("printout") && D.Kind != TEXT("typed") && D.Kind != TEXT("map")) return TEXT("Print");
		static const TMap<FString, FString> Words = { { TEXT("hand"), TEXT("Handwritten") }, { TEXT("printout"), TEXT("Printout") }, { TEXT("typed"), TEXT("Typed") }, { TEXT("map"), TEXT("Map") },
			{ TEXT("fieldnote"), TEXT("Field note") }, { TEXT("telex"), TEXT("Telex") }, { TEXT("comparison"), TEXT("Comparison") }, { TEXT("photo"), TEXT("Photograph") } };
		const FString* W = Words.Find(D.Kind);
		return W ? *W : FString(TEXT("Print"));
	}
	// KNOWLEDGE-TIDY-20261127: is a title only the paper's own opening, said again? A title cut with "..." repeats it when its stem is a prefix of the
	// text; an uncut one only when the stem ends at a word boundary in the text ("Tank" over "Tanker truck" is a real title and stays).
	bool TitleRepeatsText(const FString& Title, const FString& FirstLine)
	{
		FString Stem = Title.TrimStartAndEnd();
		const bool bCut = Stem.EndsWith(TEXT("...")) || Stem.EndsWith(TEXT("\u2026"));
		Stem.RemoveFromEnd(TEXT("...")); Stem.RemoveFromEnd(TEXT("\u2026")); Stem.TrimEndInline();
		const FString Text = FirstLine.TrimStart();
		if (Stem.Len() < 4 || !Text.StartsWith(Stem, ESearchCase::IgnoreCase)) return false;
		return bCut || Text.Len() == Stem.Len() || !FChar::IsAlnum(Text[Stem.Len()]);
	}
	// a field record's own words: no stamp and OBSERVATION before them, and no standing sentences after (FS47FreeformSession::RecordEvidence)
	const TCHAR* const FieldTail = TEXT("Interpretation remains separate from the retained observation. Compare independent sources before assigning an origin.");
	FString ShownPage(const FS47Doc& D, bool bFreeform)
	{
		const bool bTidy = CVarKnowledgeTidy.GetValueOnGameThread() != 0 && D.Kind == TEXT("fieldnote") && !D.Stamp.IsEmpty();
		if (!bFreeform && !bTidy) return D.Page;
		FString T = D.Page;
		if (bTidy)
		{
			// the lead-in the record was written with: stamp line, then OBSERVATION; looked for line by line, so spacing or case never keeps it
			TArray<FString> Ls; T.ParseIntoArray(Ls, TEXT("\n"), false);
			int32 K = 0; while (K < Ls.Num() && Ls[K].TrimStartAndEnd().IsEmpty()) ++K;
			if (K < Ls.Num() && Ls[K].TrimStartAndEnd().Equals(D.Stamp.TrimStartAndEnd(), ESearchCase::IgnoreCase))
			{
				++K; while (K < Ls.Num() && Ls[K].TrimStartAndEnd().IsEmpty()) ++K;
				if (K < Ls.Num() && Ls[K].TrimStartAndEnd().Equals(TEXT("OBSERVATION"), ESearchCase::IgnoreCase)) ++K;
				T = FString::Join(TArray<FString>(Ls.GetData() + K, Ls.Num() - K), TEXT("\n"));
			}
			if (bFreeform) T.ReplaceInline(FieldTail, TEXT(""), ESearchCase::CaseSensitive);
			return T.TrimStartAndEnd();
		}
		const FString HeadLine = D.Stamp + TEXT("\n\nOBSERVATION\n");
		if (D.Kind == TEXT("fieldnote") && !D.Stamp.IsEmpty() && T.StartsWith(HeadLine, ESearchCase::CaseSensitive)) T.RightChopInline(HeadLine.Len());
		T.ReplaceInline(FieldTail, TEXT(""), ESearchCase::CaseSensitive);
		return T.TrimStartAndEnd();
	}
	// a field record's title without the "Field record: " every one of them starts with
	FString ShownTitle(const FS47Doc& D, bool bFreeform)
	{
		static const FString Lead = TEXT("Field record: ");
		if (!bFreeform || !D.Title.StartsWith(Lead, ESearchCase::CaseSensitive)) return D.Title;
		const FString Title = D.Title.Mid(Lead.Len());
		// Old notes cut the heading at the period in an honorific. Use the original
		// transcript for these records so the index remains meaningful after loading.
		if (D.Kind == TEXT("fieldnote") && (Title == TEXT("Dr") || Title == TEXT("Mr") || Title == TEXT("Mrs") || Title == TEXT("Ms")))
		{
			FString Full = D.Page.IsEmpty() ? D.Transcript.TrimStartAndEnd() : ShownPage(D, true);
			if (Full.StartsWith(Title + TEXT(".")))
			{
				const int32 End = Full.Find(TEXT("."), ESearchCase::CaseSensitive, ESearchDir::FromStart, Title.Len() + 1);
				if (End != INDEX_NONE) Full.LeftInline(End);
				if (Full.Len() <= 72) return Full;
				int32 Cut = 69;
				while (Cut > 0 && !FChar::IsWhitespace(Full[Cut])) --Cut;
				return Full.Left(Cut > 0 ? Cut : 69) + TEXT("...");
			}
		}
		return Title;
	}
	// the night a paper belongs to by what is stamped on it: "DAY 2", a job's "FF-D0002", a log's "nightlog-2"; 0: it does not say
	int32 NightSaid(const FS47Doc& D)
	{
		const FString Stamp = D.Stamp.ToUpper(), Both = D.Id + TEXT(" ") + D.Stamp;
		static const FRegexPattern DayN(TEXT("DAY (\\d+)")), Job(TEXT("FF-D(\\d{4})")), Log(TEXT("^(?:nightlog|shiftlog)-(\\d+)$"));
		{ FRegexMatcher Mt(DayN, Stamp); if (Mt.FindNext()) return FCString::Atoi(*Mt.GetCaptureGroup(1)); }
		{ FRegexMatcher Mt(Job, Both); if (Mt.FindNext()) return FCString::Atoi(*Mt.GetCaptureGroup(1)); }
		{ FRegexMatcher Mt(Log, D.Id); if (Mt.FindNext()) return FCString::Atoi(*Mt.GetCaptureGroup(1)); }
		return 0;
	}
	// the next step's red arrow on NOW (the fonts have none)
	class SNextArrow : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SNextArrow) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(P(24), P(24)); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FLinearColor Col = S47Game::StampRed();
			const float Wd = FMath::Max(1.f, P(2.2f));
			FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(P(2), P(13)), FVector2f(P(20), P(13)) }, ESlateDrawEffect::None, Col, true, Wd);
			FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(P(13), P(6)), FVector2f(P(21), P(13)), FVector2f(P(13), P(20)) }, ESlateDrawEffect::None, Col, true, Wd);
			return Layer + 1;
		}
	};

	// MARGINALIA-20261109: WHO & WHAT's squared paper, faint blue lines under the pencil
	class SGraphPaper : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SGraphPaper) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(8, 8); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Sz = FVector2f(G.GetLocalSize());
			const float Step = FMath::Max(6.f, P(24.f));
			const FLinearColor Col = C(0x233a7a, 0.09f);
			for (float X = Step; X < Sz.X; X += Step) FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(X, 0), FVector2f(X, Sz.Y) }, ESlateDrawEffect::None, Col, false, 1.f);
			for (float Y = Step; Y < Sz.Y; Y += Step) FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(0, Y), FVector2f(Sz.X, Y) }, ESlateDrawEffect::None, Col, false, 1.f);
			return Layer + 1;
		}
	};
	// MARGINALIA-20261109: a line through struck text. Slate draws a text block's strike only when its brush names a resource (the
	// plain-text marshaller tests GetResourceName), and the colour brush "WhiteBrush" names none: an image brush, the engine's white.
	FSlateBrush StrikeBrush(const FLinearColor& Ink)
	{
		FSlateBrush Strike = *FCoreStyle::Get().GetBrush("GenericWhiteBox");
		Strike.TintColor = Ink;
		return Strike;
	}
	// A scribble's pencil: soft grey lead, and a line through it when the guess was proved wrong.
	FTextBlockStyle PencilStyle(float Px, bool bStruck)
	{
		const FLinearColor Lead = bStruck ? C(0x3a3a40, 0.55f) : C(0x3a3a40);
		FTextBlockStyle St = FTextBlockStyle().SetFont(S47Game::Hand(Px)).SetColorAndOpacity(Lead);
		if (bStruck) St.SetStrikeBrush(StrikeBrush(Lead));
		return St;
	}
	// One scribble: the pencil, struck through when proved wrong, and in red pencil where it points on to ([MAP], [BOARD]).
	TSharedRef<SWidget> ScribbleLine(const FS47NbScribble& S, float Px, TFunction<void()> OnFollow)
	{
		using namespace S47Game;
		const FTextBlockStyle St = PencilStyle(Px, S.bStruck);
		TSharedRef<SVerticalBox> L = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(S.Text)).TextStyle(&St).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(Px), 30))];
		if (!S.FollowText.IsEmpty())
		{
			const FString Tag = S.Follow == TEXT("map") ? TEXT("  [MAP]") : TEXT("");
			const TSharedRef<SWidget> F = SNew(STextBlock).Text(FText::FromString(TEXT("-> ") + S.FollowText + Tag)).Font(Hand(Px - 2.f)).ColorAndOpacity(StampRed()).AutoWrapText(true);
			L->AddSlot().AutoHeight().Padding(P(18), 0, 0, 0)[OnFollow ? StaticCastSharedRef<SWidget>(Click(F, OnFollow)) : F];
		}
		return L;
	}
	// EVIDENCE-DOSSIER-20261113: one evidence box of a file on THEM: a square drawn in pencil, shaded with pencil strokes once
	// something is in it. No tick and no count (the design's rule: a file is not a checklist).
	class SS47NbEvidenceBox : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47NbEvidenceBox) : _Filled(false) {}
			SLATE_ARGUMENT(bool, Filled)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { bShaded = A._Filled; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(P(30), P(30)); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Sz = FVector2f(G.GetLocalSize());
			const float Wd = FMath::Max(1.f, P(1.4f)), Edge = P(2), Wide = Sz.X - 2 * Edge, High = Sz.Y - 2 * Edge;
			// the square by hand: its corners do not quite meet
			FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(Edge, Edge), FVector2f(Edge + Wide, Edge + P(1)), FVector2f(Edge + Wide - P(1), Edge + High), FVector2f(Edge + P(1), Edge + High - P(1)), FVector2f(Edge, Edge) },
				ESlateDrawEffect::None, C(0x3a3a40, bShaded ? 0.9f : 0.5f), true, Wd);
			if (!bShaded) return Layer + 1;
			// shaded with the side of the lead: strokes from the lower left to the upper right, each the line x + y = Sum inside the square
			const float Step = FMath::Max(2.f, P(4.5f));
			for (float Sum = Step; Sum < Wide + High; Sum += Step)
			{
				const float From = FMath::Clamp(Sum - High, 0.f, Wide), To = FMath::Clamp(Sum, 0.f, Wide);
				if (To - From < 1.f) continue;
				FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(Edge + From, Edge + Sum - From), FVector2f(Edge + To, Edge + Sum - To) }, ESlateDrawEffect::None, C(0x3a3a40, 0.55f), true, Wd);
			}
			return Layer + 1;
		}
	private:
		bool bShaded = false;
	};
	// EVIDENCE-DOSSIER slice 3: one small pencil sketch for each stage a file has reached, in the lead of the evidence boxes: OUTLINE a
	// rough build from the SHAPE box (S47Dossier::ESketch: small with a big head, low on four limbs, tall; the far two a point of light
	// and a bright outline; a dashed ring while nothing was seen), MARKS the prints from the GROUND box, HABITS a clock face with the
	// hours it was logged at shaded. Schematic: no detail, nothing that explains. Each point a hair off true, the same every frame.
	class SS47NbSketch : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47NbSketch) : _Kind(0), _Shape(0), _Prints(0) {}
			SLATE_ARGUMENT(int32, Kind)   // 0 the build, 1 the prints, 2 the clock
			SLATE_ARGUMENT(int32, Shape)  // S47Dossier::ESketch
			SLATE_ARGUMENT(int32, Prints) // S47Dossier::PrintsOf
			SLATE_ARGUMENT(TArray<int32>, Hours)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Kind = A._Kind; Shape = A._Shape; Prints = A._Prints; Hours = A._Hours; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(P(66), P(66)); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Sz = FVector2f(G.GetLocalSize());
			const float Wd = FMath::Max(1.f, P(1.3f)), Off = P(0.7f);
			const FLinearColor Lead = C(0x3a3a40, 0.85f), Soft = C(0x3a3a40, 0.42f);
			const auto Draw = [&](const TArray<FVector2f>& Unit, const FLinearColor& Ink)
			{
				TArray<FVector2f> Pts;
				for (int32 I = 0; I < Unit.Num(); ++I)
				{
					const float H = FMath::Frac(FMath::Sin(Unit[I].X * 91.7f + Unit[I].Y * 37.3f + I * 3.1f) * 4375.85f) - 0.5f;
					Pts.Add(FVector2f(Unit[I].X * Sz.X + H * Off, Unit[I].Y * Sz.Y - H * Off));
				}
				FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None, Ink, true, Wd);
			};
			const auto Ring = [&](float Cx, float Cy, float Rx, float Ry, const FLinearColor& Ink, bool bDashed)
			{
				constexpr int32 Steps = 16;
				for (int32 S = 0; S < Steps; ++S)
				{
					if (bDashed && (S % 2) == 1) continue;
					const float A0 = 2.f * PI * S / Steps, A1 = 2.f * PI * (S + 1) / Steps;
					Draw({ FVector2f(Cx + Rx * FMath::Cos(A0), Cy + Ry * FMath::Sin(A0)), FVector2f(Cx + Rx * FMath::Cos(A1), Cy + Ry * FMath::Sin(A1)) }, Ink);
				}
			};
			const auto Ground = [&] { Draw({ FVector2f(.12f, .92f), FVector2f(.88f, .91f) }, Soft); };
			if (Kind == 0)
			{
				switch (Shape)
				{
				case 1: // small, the head too big for it
					Ring(.5f, .3f, .17f, .19f, Lead, false);
					Draw({ FVector2f(.5f, .49f), FVector2f(.5f, .7f) }, Lead);
					Draw({ FVector2f(.37f, .6f), FVector2f(.5f, .56f), FVector2f(.63f, .6f) }, Lead);
					Draw({ FVector2f(.42f, .9f), FVector2f(.5f, .7f), FVector2f(.58f, .9f) }, Lead);
					Ground();
					break;
				case 2: // low, on four limbs
					Draw({ FVector2f(.12f, .74f), FVector2f(.3f, .6f), FVector2f(.55f, .58f), FVector2f(.78f, .63f), FVector2f(.9f, .71f) }, Lead);
					Draw({ FVector2f(.2f, .76f), FVector2f(.8f, .74f) }, Lead);
					for (const float X : { .22f, .36f, .62f, .76f }) Draw({ FVector2f(X, .75f), FVector2f(X - .04f, .83f), FVector2f(X, .91f) }, Lead);
					Ground();
					break;
				case 3: // tall and long
					Ring(.5f, .1f, .05f, .06f, Lead, false);
					Draw({ FVector2f(.5f, .16f), FVector2f(.49f, .6f) }, Lead);
					Draw({ FVector2f(.5f, .22f), FVector2f(.41f, .45f), FVector2f(.39f, .7f) }, Lead);
					Draw({ FVector2f(.5f, .22f), FVector2f(.59f, .45f), FVector2f(.61f, .7f) }, Lead);
					Draw({ FVector2f(.49f, .6f), FVector2f(.44f, .91f) }, Lead);
					Draw({ FVector2f(.49f, .6f), FVector2f(.55f, .91f) }, Lead);
					Ground();
					break;
				case 4: // a point of light, far off
					Ring(.5f, .38f, .045f, .045f, Lead, false);
					for (int32 R = 0; R < 8; ++R)
					{
						const float A = 2.f * PI * R / 8.f;
						Draw({ FVector2f(.5f + .09f * FMath::Cos(A), .38f + .09f * FMath::Sin(A)), FVector2f(.5f + .16f * FMath::Cos(A), .38f + .16f * FMath::Sin(A)) }, Soft);
					}
					Ground();
					break;
				case 5: // a bright outline: the shape gone over twice
					for (const float D : { 0.f, .025f })
					{
						const FLinearColor Ink = D == 0.f ? Lead : Soft;
						Ring(.5f, .2f + D, .08f + D, .09f + D, Ink, false);
						Draw({ FVector2f(.38f - D, .33f), FVector2f(.62f + D, .33f), FVector2f(.6f + D, .6f), FVector2f(.56f + D, .9f), FVector2f(.44f - D, .9f), FVector2f(.4f - D, .6f), FVector2f(.38f - D, .33f) }, Ink);
					}
					break;
				default: // nothing seen yet
					Ring(.5f, .5f, .2f, .26f, Soft, true);
					break;
				}
			}
			else if (Kind == 1)
			{
				switch (Prints)
				{
				case 1: // small and bare, one foot then the other
					for (int32 I = 0; I < 4; ++I) Ring(.2f + .2f * I + ((I % 2) ? .05f : -.05f), .78f - .17f * I, .035f, .055f, Lead, false);
					break;
				case 2: // in fours, close together
					for (int32 I = 0; I < 3; ++I)
						for (const FVector2f D : { FVector2f(-.04f, -.04f), FVector2f(.04f, -.04f), FVector2f(-.04f, .04f), FVector2f(.04f, .04f) })
							Ring(.22f + .28f * I + D.X, .74f - .2f * I + D.Y, .018f, .018f, Lead, false);
					break;
				case 3: // long and narrow, a long stride apart
					Ring(.28f, .72f, .03f, .1f, Lead, false);
					Ring(.72f, .3f, .03f, .1f, Lead, false);
					break;
				default: break;
				}
			}
			else
			{
				// the clock face, the hours it was logged at shaded with the side of the lead
				Ring(.5f, .5f, .42f, .42f, Lead, false);
				for (int32 T = 0; T < 12; ++T)
				{
					const float A = 2.f * PI * T / 12.f;
					Draw({ FVector2f(.5f + .35f * FMath::Cos(A), .5f + .35f * FMath::Sin(A)), FVector2f(.5f + .41f * FMath::Cos(A), .5f + .41f * FMath::Sin(A)) }, Soft);
				}
				for (const int32 Hour : Hours)
				{
					const float From = 2.f * PI * (Hour % 12) / 12.f - .5f * PI;
					for (int32 K = 0; K <= 4; ++K)
					{
						const float A = From + (PI / 6.f) * K / 4.f;
						Draw({ FVector2f(.5f + .06f * FMath::Cos(A), .5f + .06f * FMath::Sin(A)), FVector2f(.5f + .34f * FMath::Cos(A), .5f + .34f * FMath::Sin(A)) }, Lead);
					}
				}
				Ring(.5f, .5f, .02f, .02f, Lead, false);
			}
			return Layer + 1;
		}
	private:
		int32 Kind = 0, Shape = 0, Prints = 0;
		TArray<int32> Hours;
	};
	// One file of the unknown on THEM: its number in the pen and its stage typed, the six boxes in a row with what each is and how it
	// was got, the pencil for what is in the filled ones, and how the file is kept from here. Said: what is read aloud of it.
	TSharedRef<SWidget> UnknownFileBox(const FS47NbUnknown& File, TArray<FString>& Said)
	{
		using namespace S47Game;
		const FLinearColor Lead = C(0x3a3a40);
		TSharedRef<SHorizontalBox> BoxRow = SNew(SHorizontalBox);
		FString Held;
		for (const FS47NbUnknown::FBox& One : File.Boxes)
		{
			BoxRow->AddSlot().FillWidth(1.f).HAlign(HAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SS47NbEvidenceBox).Filled(One.bFilled)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, P(2), 0, 0)[SNew(STextBlock).Text(FText::FromString(One.Label)).Font(Term(15, 1)).ColorAndOpacity(One.bFilled ? Lead : C(0x3a3a40, 0.55f))]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Text(FText::FromString(One.How)).Font(Hand(18)).ColorAndOpacity(C(0x3a3a40, 0.8f))]
			];
			if (One.bFilled) Held += (Held.IsEmpty() ? FString() : FString(TEXT(", "))) + One.Label.ToLower();
		}
		TSharedRef<SVerticalBox> Sheet = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				// slice 3: the player's own name in the pen, its number small beside it; the number alone while it has none
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[SNew(STextBlock).Text(FText::FromString(File.Name.IsEmpty() ? File.Title : File.Name)).Font(Hand(30)).ColorAndOpacity(InkBlue())]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom).Padding(P(8), 0, 0, P(5))[SNew(STextBlock).Text(FText::FromString(File.Name.IsEmpty() ? FString() : File.Title)).Font(Term(15, 1)).ColorAndOpacity(C(0x3a3a40, 0.7f))]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(P(8), 0, 0, P(4))[SNew(STextBlock).Text(FText::FromString(File.bFiled ? File.Stage + TEXT(" / FILED") : File.Stage)).Font(Term(19, 1)).ColorAndOpacity(Ph2Red())]
			];
		// LOOP-DOSSIER-GIVES-20261113: what reaching the stage gave, one line under it, in the stage's red
		if (!File.Gave.IsEmpty())
			Sheet->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0, P(1), 0, 0)[SNew(STextBlock).Text(FText::FromString(File.Gave)).Font(Hand(20)).ColorAndOpacity(Ph2Red()).AutoWrapText(true)];
		// slice 3: a pencil sketch for each stage reached
		if (File.StageN >= 1)
		{
			TSharedRef<SHorizontalBox> Sketches = SNew(SHorizontalBox);
			Sketches->AddSlot().AutoWidth().Padding(0, 0, P(10), 0)[SNew(SS47NbSketch).Kind(0).Shape(File.Build)];
			if (File.StageN >= 2 && File.Prints > 0) Sketches->AddSlot().AutoWidth().Padding(0, 0, P(10), 0)[SNew(SS47NbSketch).Kind(1).Prints(File.Prints)];
			if (File.StageN >= 3) Sketches->AddSlot().AutoWidth()[SNew(SS47NbSketch).Kind(2).Hours(File.Hours)];
			Sheet->AddSlot().AutoHeight().Padding(0, P(4), 0, 0)[Sketches];
		}
		Sheet->AddSlot().AutoHeight().Padding(0, P(4), 0, P(2))[BoxRow];
		for (const FS47NbUnknown::FBox& One : File.Boxes)
			if (One.bFilled && !One.Note.IsEmpty())
			{
				// EVIDENCE-DOSSIER slice 2: what a later find contradicted, struck through in pencil above what stands now
				for (const FString& Was : One.Struck)
				{
					FS47NbScribble Gone; Gone.Text = Was; Gone.bStruck = true;
					Sheet->AddSlot().AutoHeight().Padding(0, P(3), 0, 0)[ScribbleLine(Gone, 23.f, nullptr)];
					Held += TEXT(". Struck: ") + Was.LeftChop(Was.EndsWith(TEXT(".")) ? 1 : 0).ToLower();
				}
				Sheet->AddSlot().AutoHeight().Padding(0, P(3), 0, 0)[SNew(STextBlock).Text(FText::FromString(One.Note)).Font(Hand(23)).ColorAndOpacity(Lead).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(23), 28))];
			}
		if (!File.Next.IsEmpty())
			Sheet->AddSlot().AutoHeight().Padding(0, P(5), 0, 0)[SNew(STextBlock).Text(FText::FromString(File.Next)).Font(Hand(20)).ColorAndOpacity(C(0x3a3a40, 0.6f)).AutoWrapText(true)];
		if (!File.Merged.IsEmpty()) // slice 3: what was filed in it as one
			Sheet->AddSlot().AutoHeight().Padding(0, P(3), 0, 0)[SNew(STextBlock).Text(FText::FromString(File.Merged)).Font(Hand(20)).ColorAndOpacity(C(0x3a3a40, 0.6f)).AutoWrapText(true)];
		const FString Called = File.Name.IsEmpty() ? File.Title : File.Name + TEXT(", ") + File.Title;
		Said.Add(Called + TEXT(". ") + File.Stage + TEXT(".") + (File.Gave.IsEmpty() ? FString() : TEXT(" ") + File.Gave) + (Held.IsEmpty() ? FString() : TEXT(" Kept: ") + Held + TEXT(".")) + (File.Merged.IsEmpty() ? FString() : TEXT(" ") + File.Merged));
		return SNew(SBorder).BorderImage(Box(C(0xf7f3e6, 0.55f), C(0x3a3a40, 0.55f), 1.5f, 2.f)).Padding(FMargin(P(12), P(6)))[Sheet];
	}
	// EVIDENCE-DOSSIER slice 2: two files a find showed to be one thing, side by side and never merged: the six boxes of the one over the
	// other's, and between them an equals sign in red pencil where the two hold the same. No word for what it means.
	TSharedRef<SWidget> UnknownPairBox(const FS47NbUnknownPair& Two, TArray<FString>& Said)
	{
		using namespace S47Game;
		TSharedRef<SHorizontalBox> BoxColumns = SNew(SHorizontalBox);
		for (int32 At = 0; At < Two.Labels.Num(); ++At)
		{
			const bool bAlike = Two.Marks.IsValidIndex(At) && Two.Marks[At] == 1;
			BoxColumns->AddSlot().FillWidth(1.f).HAlign(HAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SS47NbEvidenceBox).Filled(Two.LeftFilled.IsValidIndex(At) && Two.LeftFilled[At])]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Text(FText::FromString(bAlike ? TEXT("=") : TEXT(" "))).Font(Hand(26)).ColorAndOpacity(Ph2Red())]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SS47NbEvidenceBox).Filled(Two.RightFilled.IsValidIndex(At) && Two.RightFilled[At])]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, P(2), 0, 0)[SNew(STextBlock).Text(FText::FromString(Two.Labels[At])).Font(Term(15, 1)).ColorAndOpacity(C(0x3a3a40, 0.7f))]
			];
		}
		TSharedRef<SVerticalBox> Sheet = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Two.Left)).Font(Hand(24)).ColorAndOpacity(InkBlue())]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, P(2), 0, P(2))[BoxColumns]
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Two.Right)).Font(Hand(24)).ColorAndOpacity(InkBlue())];
		Said.Add(Two.Said);
		return SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, C(0x3a3a40, 0.45f), 1.2f, 2.f)).Padding(FMargin(P(12), P(6)))[Sheet];
	}
}

FString SS47Notebook::Excerpt(const FS47Doc& D)
{
	// one line of a finding: its page (P01 and the rest) or its transcript, without the
	// "P01  SUPPORTED / " that starts it, at most 150 characters
	static const FRegexPattern Pnn(TEXT("^p\\d\\d$"));
	FRegexMatcher IsP(Pnn, D.Id);
	FString One = IsP.FindNext() ? D.Page : D.Transcript;
	{
		static const FRegexPattern Lead(TEXT("^\\S*\\s*SUPPORTED / "));
		FRegexMatcher M(Lead, One);
		if (M.FindNext()) One = One.Mid(M.GetMatchEnding());
	}
	// .replace(/\s+/g, ' ')
	FString Flat;
	bool bSpace = false;
	for (const TCHAR Ch : One)
	{
		if (FChar::IsWhitespace(Ch)) { if (!bSpace) Flat.AppendChar(TEXT(' ')); bSpace = true; }
		else { Flat.AppendChar(Ch); bSpace = false; }
	}
	if (Flat.Len() <= 150) return Flat;
	FString Cut = Flat.Left(147);
	static const FRegexPattern Tail(TEXT("[\\s.,;:]+\\S*$"));
	FRegexMatcher M(Tail, Cut);
	if (M.FindNext()) Cut = Cut.Left(M.GetMatchBeginning());
	return Cut + TEXT("...");
}

void SS47Notebook::Construct(const FArguments& InArgs)
{
	using namespace S47Game;
	UI = InArgs._UI;
	OnBoard = InArgs._OnBoard;
	OnDoc = InArgs._OnDoc;
	Heading = InArgs._Heading.IsEmpty() ? FString(TEXT("Tonight")) : InArgs._Heading;
	Tasks = InArgs._Tasks;
	Notes = InArgs._Notes;
	X = InArgs._Extras;
	// NOTEBOOK-NOW-20261122 (A16 b): the book's unease as it opens (clean outside Freeform, in week 1, or with s47.notebook.Unease 0)
	Unease = MakeShared<const S47NbUnease::FLook>(S47NbUnease::Make(X));
	if (X.bFreeform) OnBoard = nullptr; // D46-20261110: no pinboard in Freeform: no B key, tab or action for it
	Album = X.Album;
	static const FRegexPattern Pnn(TEXT("^p\\d\\d$"));
	auto IsFinding = [](const FS47Doc& D) { FRegexMatcher M(Pnn, D.Id); return D.Kind == TEXT("fieldnote") || D.Kind == TEXT("comparison") || M.FindNext() || D.Id == TEXT("finding") || (D.Id == TEXT("anomaly:n01") || D.Id == TEXT("anomaly:n02") || D.Id == TEXT("anomaly:a02") || D.Id == TEXT("anomaly:p01")); };
	for (const FS47Doc& D : InArgs._Docs) if (D.Kind == TEXT("photo") && !D.Image.IsEmpty()) Photos.Add(D);
	if (!X.bFreeform)
	{
		for (const FS47Doc& D : InArgs._Docs) if (IsFinding(D)) Findings.Add(D);
		for (const FS47Doc& D : InArgs._Docs) if (!(D.Kind == TEXT("photo") && !D.Image.IsEmpty())) Papers.Add(D);
	}
	else
	{
		// PT-NOTEBOOK-20261109 (Tom, 9 November: knowledge and documents hard to find things in). Only how it is shown: the field records
		// under Knowledge and only there, DOCUMENTS the papers as the pinboard's tray has them (FS47PinBoard::Papers), the photographs in
		// the ALBUM only; each thing once (a Reyes tag's or a monitor printout's field record is its paper's twin); an older save's case
		// records hidden as the case file now keeps them (FS47FreeformCases::IsCaseRecord); newest first, by the night stamped on each.
		int32 Carry = 1;
		for (const FS47Doc& D : InArgs._Docs) { const int32 N = NightSaid(D); Carry = N > 0 ? N : Carry; DocNight.Add(D.Id, Carry); }
		TSet<FString> Ids, Answers;
		for (const FS47Doc& D : InArgs._Docs)
		{
			Ids.Add(D.Id);
			if (D.Id.StartsWith(TEXT("answer-printout-"))) Answers.Add(FString::FromInt(FCString::Atoi(*D.Id.Mid(16)) % 100000));
		}
		const auto OldCase = [](const FS47Doc& D) { return D.Id.StartsWith(TEXT("freeform-")) && D.Kind == TEXT("fieldnote") && FS47FreeformCases::IsCaseRecord(D.Id.Mid(9)); };
		const auto Twin = [&Ids, &Answers](const FS47Doc& D)
		{
			if (!D.Id.StartsWith(TEXT("freeform-"))) return false;
			const FString Base = D.Id.Mid(9);
			FString Left, Num;
			return Ids.Contains(Base) || (Base.StartsWith(TEXT("answer_d")) && Base.Split(TEXT("_"), &Left, &Num, ESearchCase::CaseSensitive, ESearchDir::FromEnd) && Answers.Contains(Num));
		};
		for (const FS47Doc& D : InArgs._Docs) if (IsFinding(D) && !OldCase(D) && !Twin(D)) Findings.Add(D);
		TSet<FString> Shown;
		for (const FS47Doc& D : X.Papers ? *X.Papers : InArgs._Docs)
		{
			if (D.Kind == TEXT("photo") || IsFinding(D) || OldCase(D) || Shown.Contains(D.Id)) continue;
			Shown.Add(D.Id);
			if (!DocNight.Contains(D.Id)) DocNight.Add(D.Id, NightSaid(D) > 0 ? NightSaid(D) : Carry);
			Papers.Add(D);
		}
		const auto NewestFirst = [this](TArray<FS47Doc>& A)
		{
			for (int32 I = 0, J = A.Num() - 1; I < J; ++I, --J) A.Swap(I, J);
			A.StableSort([this](const FS47Doc& L, const FS47Doc& R) { return DocNight.FindRef(L.Id) > DocNight.FindRef(R.Id); });
		};
		NewestFirst(Findings); NewestFirst(Papers);
	}

	Order = { TEXT("tasks"), TEXT("findings"), TEXT("papers"), TEXT("photos"), TEXT("kit"), TEXT("map"), TEXT("guide") };
	// PT-NOTEBOOK-20261109: Freeform's NOW has the list's lines (X.Now, S47TonightNote::Gather); otherwise every task not among the
	// work items is a line of its own (no longer skipped once there is structured work: the post, Reyes and the truck were lost)
	if (!X.bNow) for (int32 I = 0; I < Tasks.Num(); ++I)
	{
		if (X.WorkItems.ContainsByPredicate([&](const FS47NbWorkItem& W) { return W.Title == Tasks[I].Text; })) continue;
		FS47NbWorkItem W; W.Title = Tasks[I].Text; W.bDone = Tasks[I].bDone;
		W.Status = W.bDone ? TEXT("Complete") : TEXT("Open"); W.NextAction = W.bDone ? TEXT("Already completed.") : Tasks[I].Text;
		X.WorkItems.Add(W);
	}

	AllPapers = Papers;
	AllWorkItems = X.WorkItems;
	FilterWork();
	// NOTEBOOK-R2-20261119 (critic round 2: the kit by «needs you now»): Freeform's grouped kit with what needs the player first, under
	// NEEDS YOU NOW; each line keeps its own group as where it is kept (the right page's LOCATION)
	if (KitGrouped())
	{
		TArray<FS47KitItem> Need, Rest;
		for (const FS47KitItem& K : *X.Kit) (KitNeedsYou(K) ? Need : Rest).Add(K);
		KitNeeds.Init(true, Need.Num());
		KitNeeds.AddZeroed(Rest.Num());
		Need.Append(Rest);
		X.Kit = Need;
	}
	// Keep global navigation together and show section cycling only where it works.
	auto Bar = [](const TSharedRef<SWidget>& Cap, const TCHAR* Word)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, P(7), 0)[Cap]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Word)).Font(Term(24, 1)).ColorAndOpacity(PaperDim())]; // NOTEBOOK-R2-20261119: 21 -> 24
	};
	const TSharedRef<SWidget> Arrows = SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SBorder).Visibility_Lambda([] { return S47Gamepad::UsingGamepad() ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
			.BorderImage(Box(FLinearColor::Transparent, C(0x5d584e), 1.f, 2.f)).Padding(FMargin(P(6), P(1)))[SNew(SArrows)]]
		+ SOverlay::Slot()[NotebookCap(FString(), TEXT("D-PAD"), EKey::Outline, 23.f)];
	const TSharedRef<SHorizontalBox> Keys = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, P(28), 0)[Bar(NotebookCap(TEXT("Q / E"), TEXT("LB / RB"), EKey::Outline, 23.f), TEXT("TABS"))]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, P(28), 0)[SNew(SBox).Visibility_Lambda([this]
			{ return MainTab() == TEXT("tasks") || Sections().Num() > 1 ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
			[Bar(NotebookCap(TEXT(","), TEXT("LS CLICK"), EKey::Outline, 23.f), TEXT("SECTIONS"))]]
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility_Lambda([this] { return Count() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })[Bar(Arrows, TEXT("SELECT"))]];

	const FVector2D Book(150, 70);
	const FVector2D LeftAt = Book + FVector2D(22, 18), RightAt = Book + FVector2D(658, 18);
	// FIELDNOTEBOOK-ART-20261118: the drawn book where it is staged (its own leather, rings and pages, the paper picture in the page
	// fields, the keys a little lower under its foot, the tabs at its edge); the page fields themselves stay where they were
	Art = ArtOverride.IsValid() ? ArtOverride : TSharedPtr<const FS47NbArt>(FS47NbArt::Shared());
	const bool bBookArt = Art->Book();
	const FSlateBrush* PagePaper = bBookArt && Art->Paper ? &Art->PaperB : nullptr;
	const TSharedRef<SWidget> Cover = bBookArt
		? Shadowed(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0)
			.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })[SNew(SNbBook).Art(Art)], 70.f, FVector2D(0, 26), 0.6f)
		: Shadowed(SNew(SBorder).BorderImage(Box(Leather(), C(0x2a190f), 3.f, 14.f))
			.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); }), 80.f, FVector2D(0, 30), 0.75f);
	const FVector2D CoverAt = bBookArt ? FVector2D(FS47NbArt::X, FS47NbArt::Y) : Book, CoverSize = bBookArt ? FVector2D(FS47NbArt::W, FS47NbArt::H) : FVector2D(1300, 770);
	const float KeysY = bBookArt ? 862.f : 846.f, TabsX = bBookArt ? 1439.f : 1424.f;
	auto Pass = [](const TSharedRef<SWidget>& W) { W->SetVisibility(EVisibility::SelfHitTestInvisible); return W; };
	// SHOP-CLEAR-20261125 (s47.ui.TabCash, S47ShopClear.h; Tom: "money must be easy to check in TAB"): CASH and what is owed across the
	// top of the book, live, and the week so far once as it opens; Freeform only, nothing with the switch off
	FString WeekMoney;
	if (X.bFreeform && S47ShopClear::TabCash())
		if (const US47Main* Mn = US47Main::Get(nullptr); Mn && Mn->IsFreeform() && Mn->Freeform) WeekMoney = S47ShopClear::WeekText(*Mn->Freeform);
	const bool bTabCash = X.bFreeform;
	const TSharedRef<SWidget> CashTop = SNew(SHorizontalBox)
		.Visibility_Lambda([bTabCash] { return bTabCash && S47ShopClear::TabCash() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			Osd(TAttribute<FText>::CreateLambda([]
			{
				const US47Main* Mn = US47Main::Get(nullptr);
				if (!Mn || !Mn->IsFreeform() || !Mn->Freeform) return FText::GetEmpty();
				const FString Owed = S47ShopClear::OwedText(Mn->Freeform->Debt());
				return FText::FromString(S47ShopClear::CashText(Mn->Freeform->Budget()) + (Owed.IsEmpty() ? FString() : TEXT("   ") + Owed));
			}), 30.f)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(P(28), 0, 0, 0)
		[
			SNew(STextBlock).Text(FText::FromString(WeekMoney)).Font(Term(22, 1)).ColorAndOpacity(PaperDim())
		];
	ChildSlot
	[
		SNew(SOverlay)
		// the game behind, blurred and darkened (.bg { filter: blur(5px) brightness(.38) }); a click on it closes
		+ SOverlay::Slot()[SNew(SBackgroundBlur).BlurStrength(6.f)]
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(Box(FLinearColor(0, 0, 0, 0.6f)))
			.OnMouseButtonDown_Lambda([this](const FGeometry&, const FPointerEvent&) { Close(); return FReply::Handled(); })
		]
		+ SOverlay::Slot()
		[
			Pass(SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
			[
				Pass(SNew(SBox).WidthOverride(P(1600)).HeightOverride(P(900))
				[
					Pass(SNew(SCanvas)
					// .book: the leather, its shadow under it
					+ SCanvas::Slot().Position(P2(CoverAt.X, CoverAt.Y)).Size(P2(CoverSize.X, CoverSize.Y))[Cover]
					+ SCanvas::Slot().Position(P2(LeftAt.X, LeftAt.Y)).Size(P2(620, 734))
					[
						SNew(SOverlay)
						+ SOverlay::Slot()[SNew(SS47GamePage).bLeft(true).Paper(PagePaper).SpineInset(bBookArt ? FS47NbArt::SpineInL : 0.f)]
						// NOTEBOOK-NOW-20261122 (A16 b): the coffee rings and the margin's pencil, on the paper and under the words
						+ SOverlay::Slot()[S47NbUnease::PageLayer(Unease, true, bBookArt ? FS47NbArt::SpineInL : 0.f)]
						+ SOverlay::Slot()[SNew(SOverlay) + SOverlay::Slot()[SAssignNew(LeftSlot, SBox)] + SOverlay::Slot().VAlign(VAlign_Top).Padding(P(84), P(10), P(20), 0)[SAssignNew(SectionSlot, SBox)]]
					]
					+ SCanvas::Slot().Position(P2(RightAt.X, RightAt.Y)).Size(P2(620, 734))
					[
						SNew(SOverlay)
						+ SOverlay::Slot()[SNew(SS47GamePage).bLeft(false).Margin(0).Paper(PagePaper).SpineInset(bBookArt ? FS47NbArt::SpineInR : 0.f)]
						+ SOverlay::Slot()[S47NbUnease::PageLayer(Unease, false, bBookArt ? FS47NbArt::SpineInR : 0.f)]
						+ SOverlay::Slot()[SAssignNew(RightSlot, SBox)]
					]
					+ SCanvas::Slot().Position(P2(Book.X + 638, Book.Y + 40)).Size(P2(24, 690))[SNew(SRings).Visibility(bBookArt ? EVisibility::Collapsed : EVisibility::HitTestInvisible)]
					// a sheet across the spread (the map)
					+ SCanvas::Slot().Position(P2(LeftAt.X, LeftAt.Y)).Size(P2(1256, 734))[Pass(SAssignNew(SpreadSlot, SBox))]
					// .use: the actions at the foot of the right page
					+ SCanvas::Slot().Position(P2(RightAt.X + 60, RightAt.Y + 734 - 40 - 34)).Size(P2(540, 34))[Pass(SAssignNew(UseSlot, SBox).VAlign(VAlign_Center))]
					// Paper index tabs along the outer edge
					// (NOTEBOOK-R2-20261119: wider to the left for the red count beside a tab, the tabs themselves where they were)
					+ SCanvas::Slot().Position(P2(TabsX - 34, RightAt.Y + 48)).Size(P2(174, 640))[TabStack()]
					// SHOP-CLEAR-20261125: CASH across the top, left of CLOSE
					+ SCanvas::Slot().Position(P2(150, 22)).Size(P2(1130, 42))[CashTop]
					// .close
					+ SCanvas::Slot().Position(P2(1300, 26)).Size(P2(264, 34))
					[
						SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Center)
						[
							Click(SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, P(6), 0)[SNew(STextBlock).Text(FText::FromString(TEXT("CLOSE"))).Font(Term(22, 2)).ColorAndOpacity(PaperDim())]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[NotebookCap(S47Keys::Label(TEXT("notebook")).ToUpper(), TEXT("B"), EKey::Outline, 22.f)], [this] { Close(); })
						]
					]
					+ SCanvas::Slot().Position(P2(150, KeysY - 2)).Size(P2(940, 36))[Keys]
					+ SCanvas::Slot().Position(P2(1100, KeysY - 4)).Size(P2(444, 36))
					[
						SNew(SBox).HAlign(HAlign_Right)[Osd(TAttribute<FText>::CreateLambda([] { const US47Main* M = US47Main::Get(nullptr); if (M && M->IsFreeform() && M->Freeform) return FText::FromString(S47Game::OsdLine(M->Freeform->Date(), M->Freeform->Clock())); return FText::FromString(M && M->Story ? OsdLine(M->Story->Clock()) : FString()); }), 26.f)]
					])
				])
			])
		]
		// .al-view: one free print big, over the notebook
		+ SOverlay::Slot()[SAssignNew(BigSlot, SBox).Visibility_Lambda([this] { return Big != INDEX_NONE ? EVisibility::Visible : EVisibility::Collapsed; })]
	];
	// show(): the tab used last, if this notebook has it; D45-20261110: opened with its own key (not at a page asked for), NOW when
	// something new is on it
	const FString Last = UI.IsValid() && (Order.Contains(UI->NbTab) || (UI->NbTab == TEXT("events") && X.bEvents) || UI->NbTab == TEXT("notes") || (UI->NbTab == TEXT("talks") && X.Talks.Num()) || UI->NbTab == TEXT("people") || UI->NbTab == TEXT("photos") || UI->NbTab == TEXT("controls")) ? UI->NbTab : FString(TEXT("tasks"));
	const bool bPlain = S47TonightNote::Seen().bPlain; S47TonightNote::Seen().bPlain = false;
	// CRIT-D254 (s47.ui.NotebookOnFix): a bearing or fix that has come in and not been looked at on the map opens the book on MAP
	FString Open = bPlain ? OpenOn(X, Last) : Last;
	if (S47NbNewFix::Pending(X) && Order.Contains(TEXT("map"))) Open = TEXT("map");
	Show(Open);
}

namespace S47NbNewFix
{
	TAutoConsoleVariable<int32> CvOnFix(TEXT("s47.ui.NotebookOnFix"), 1,
		TEXT("CRIT-D254: the notebook opens on MAP when a new bearing or fix (SARO LOG: \"the fix points on to ...\", a burst circle) has arrived and not yet been seen on the map; otherwise on the tab used last. 0 as before."));
	TSet<FString>& Seen() { static TSet<FString> S; return S; }
	bool Fresh(const S47FieldMap::FSlipCircle& C) { return !C.bChecked && !C.bEmpty && !C.bMissed && (C.Label.StartsWith(TEXT("Fix")) || S47FieldMap::IsBurstCircle(C)); }
	FString Key(const S47FieldMap::FSlipCircle& C) { return FString::Printf(TEXT("%s@%.0f,%.0f"), *C.Label, C.X, C.Z); }
	bool Pending(const FS47NbExtras& Ex)
	{
		if (CvOnFix.GetValueOnGameThread() == 0 || !Ex.Map.IsSet()) return false;
		for (const S47FieldMap::FSlipCircle& C : S47FieldMap::SlipCircles(*Ex.Map)) if (Fresh(C) && !Seen().Contains(Key(C))) return true;
		return false;
	}
	void MarkSeen(const FS47NbExtras& Ex)
	{
		if (!Ex.Map.IsSet()) return;
		for (const S47FieldMap::FSlipCircle& C : S47FieldMap::SlipCircles(*Ex.Map)) if (Fresh(C)) Seen().Add(Key(C));
	}
}

FString SS47Notebook::OpenOn(const FS47NbExtras& Ex, const FString& Last)
{
	return Ex.bFreeform && Ex.bNow && Ex.Now.ContainsByPredicate([](const FS47NbNowLine& N) { return N.bNew && !N.bDone; }) ? FString(TEXT("tasks")) : Last;
}

FString SS47Notebook::NowHead(const FString& Group)
{
	// D45-20261110: by importance (S47TonightNote::RankOf); the older groups' words for a list made the old way
	// TASKS-TEN-20261113 (changes 6 and 9): tonight's WORK, FOLLOW-UP, YOUR OWN TIME, and the second section, OPEN MATTERS by group
	static const TMap<FString, FString> Heads = { { TEXT("first"), TEXT("DO FIRST") }, { TEXT("tonight"), TEXT("TONIGHT") }, { TEXT("later"), TEXT("WHEN YOU CAN") }, { TEXT("done"), TEXT("DONE TONIGHT") },
		{ TEXT("clock"), TEXT("BY THE CLOCK") }, { TEXT("todo"), TEXT("TO DO") }, { TEXT("also"), TEXT("ALSO OPEN") },
		{ TEXT("work"), TEXT("WORK") }, { TEXT("follow"), TEXT("FOLLOW-UP") }, { TEXT("own"), TEXT("YOUR OWN TIME") },
		{ TEXT("met"), TEXT("SEEN AND HEARD TONIGHT") } }; // NOTEBOOK-20261118: what has been met tonight (S47TonightNote::MetTonight)
	if (Group.StartsWith(TEXT("matter:"))) return TEXT("OPEN MATTERS / ") + Group.Mid(7).ToUpper();
	const FString* Hd = Heads.Find(Group);
	return Hd ? *Hd : FString();
}

namespace { uint32 NotebooksShut = 0; }
uint32 SS47Notebook::Shut() { return NotebooksShut; }

SS47Notebook::~SS47Notebook()
{
	if (Reading.IsValid() && Reading->bActive) Reading->Stop();
	if (UI.IsValid()) ++NotebooksShut;
}

TSharedRef<SWidget> SS47Notebook::TabStack()
{
	using namespace S47Game;
	static const TPair<const TCHAR*, uint32> Tabs[] = {
		{ TEXT("NOW"), 0xd7c7a0 }, { TEXT("KNOWLEDGE"), 0xbfc7a6 }, { TEXT("DOCUMENTS"), 0xd3b3a0 },
		{ TEXT("ALBUM"), 0xc3c9cf }, { TEXT("KIT"), 0xcfbfa9 }, { TEXT("MAP"), 0xe0c27a },
		{ TEXT("GUIDE"), 0xd9d0bf }
	};
	const TSharedRef<SVerticalBox> Col = SNew(SVerticalBox);
	const FSlateFontInfo Font = Term(UI.IsValid() && UI->bLargeText ? 22.f : 20.f, 1);
	auto AddTab = [&](const FString& Id, const TCHAR* Label, const FLinearColor& Paper, TFunction<void()> Action)
	{
		Col->AddSlot().AutoHeight().Padding(0, 0, 0, P(7))
		[
			SNew(SBox).HAlign(HAlign_Right)
			[
				SNew(SHorizontalBox)
				// NOTEBOOK-R2-20261119 (critic round 2: «new since last look»): the red count beside the tab while it has something unread
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, P(4), 0)[CountDot([this, Id] { return Unread(Id == TEXT("findings") ? FString(TEXT("knowledge")) : Id); })]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					Click(SNew(SBox).HeightOverride(P(45)).WidthOverride_Lambda([this, Id] { return FOptionalSize(P(MainTab() == Id ? 140.f : 121.f)); })
					[
						SNew(SBorder).BorderImage_Lambda([this, Id, Paper] { return TabBrush(Id, Paper); })
						.BorderBackgroundColor_Lambda([this, Id] { return FSlateColor(TabTint(Id)); })
						.Padding(FMargin(P(10), 0)).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(Label)).Font(Font)
							.ColorAndOpacity_Lambda([this, Id] { return FSlateColor(MainTab() == Id ? C(0xfff0cf) : C(0x2c2418)); })
						]
					], MoveTemp(Action))
				]
			]
		];
	};
	for (int32 I = 0; I < Order.Num(); ++I)
	{
		const FString Id = Order[I];
		AddTab(Id, Tabs[I].Key, C(Tabs[I].Value), [this, Id]
		{
			if (Tab == Id) return;
			S47UiSound::Play(nullptr, S47UiSound::EKind::Page);
			Show(Id);
		});
	}
	if (OnBoard) AddTab(TEXT("board"), TEXT("CASE BOARD"), C(0xc89d7b), [this] { auto Fn = OnBoard; Close(); Fn(); });
	return Col;
}

const FSlateBrush* SS47Notebook::TabBrush(const FString& Id, const FLinearColor& Paper) const
{
	using namespace S47Game;
	// FIELDNOTEBOOK-ART-20261118: the manila sheet (faneark.png) for every tab, the dark blue one (fane-aktiv.png) for the open one;
	// without the pictures the flat coloured tabs as before. The text, its colour and the open tab's extra width stay Slate's.
	const bool bOn = MainTab() == Id;
	if (Art.IsValid() && Art->Tab) return bOn && Art->TabOn ? &Art->TabOnB : &Art->TabB;
	return Box(bOn ? C(0x273653) : Paper, C(0x281d15, 0.46f), 1.f, 4.f);
}

FLinearColor SS47Notebook::TabTint(const FString& Id) const
{
	// (only the manila sheet with no dark one staged: it is inked dark blue for the open tab)
	if (Art.IsValid() && Art->Tab && !Art->TabOn && MainTab() == Id) return FLinearColor(0.13f, 0.17f, 0.36f);
	return FLinearColor::White;
}

UTexture2D* SS47Notebook::KitPicture(const FS47KitItem& K, bool* bIcon) const
{
	// FIELDNOTEBOOK-ART-20261118 (INVENTAR.md): the field notebook's drawing by the thing's stable id, the same wherever it is kept
	// and whatever its state; else the old kit drawing (ui/kitArt.ts); else none (the initials)
	UTexture2D* T = Art.IsValid() ? Art->Icon(K.Id) : nullptr;
	if (bIcon) *bIcon = T != nullptr;
	return T ? T : K.Art.IsEmpty() ? nullptr : S47Image::Art(KitArt(K.Art));
}

TSharedRef<SWidget> SS47Notebook::NbTape(float W, float H, float Deg) const
{
	using namespace S47Game;
	if (!Art.IsValid() || !Art->Tape) return Tape(W, H, Deg);
	return Turned(SNew(SBox).WidthOverride(P(W)).HeightOverride(P(H))[SNew(SImage).Image(&Art->TapeB)], Deg);
}

TSharedRef<SWidget> SS47Notebook::Entry(int32 I, const TSharedRef<SWidget>& Content, bool bCard)
{
	using namespace S47Game;
	// Draw focus over opaque cards too, with a left rule that is distinct from checked boxes.
	const auto Selected = [this, I] { return Chosen() == I ? EVisibility::HitTestInvisible : EVisibility::Hidden; };
	const TSharedRef<SWidget> W = Click(
		SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SBorder).BorderImage(Box(C(0xdba24b, 0.18f), FLinearColor::Transparent, 0.f, 3.f)).Visibility_Lambda([Selected, bCard]
			{ return bCard ? EVisibility::Collapsed : Selected(); })]
		+ SOverlay::Slot()[Content]
		+ SOverlay::Slot()[SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, C(0x815832, 0.60f), 1.f, 3.f)).Visibility_Lambda(Selected)]
		+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(P(3)).Visibility_Lambda(Selected)
			[SNew(SBorder).BorderImage(Box(C(0x273653)))]],
		[this, I]
		{
			if (Tab == TEXT("events")) { Choose(I); Activate(); }
			else if (Chosen() == I) Activate();
			else Choose(I);
		});
	Entries.Add(W);
	return W;
}

TSharedRef<SWidget> SS47Notebook::UseRow(const TArray<TTuple<FString, FString, TFunction<void()>>>& Acts)
{
	using namespace S47Game;
	// .use: a keycap in the page's brown and the word; V reads aloud when the reader has it, its state beside
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (const TTuple<FString, FString, TFunction<void()>>& A : Acts)
	{
		const FString& Key = A.Get<0>();
		FString Pad;
		if (Key == TEXT("ENTER")) Pad = TEXT("A");
		else if (Key == TEXT("BKSP")) Pad = TEXT("B"); // (NOTEBOOK-R2-20261119: B leaves the form, OnKeyDown)
		else if (Key == TEXT("F2")) Pad = TEXT("RS CLICK");
		else if ((Key == TEXT("F1") && !OnBoard) || (OnBoard && A.Get<1>() == TEXT("BOARD"))) Pad = TEXT("Y");
		else if (Key == TEXT("CLICK")) Pad = TEXT("Y");
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, P(16), 0)
		[
			Click(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, P(6), 0)
				[
					NotebookCap(Key, Pad, EKey::Ink, 22.f)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(A.Get<1>())).Font(Term(22, 1)).ColorAndOpacity(DarkInk())], // NOTEBOOK-R2-20261119: 20 -> 22, darker
				A.Get<2>())
		];
	}
	if (Reading.IsValid())
	{
		const TSharedPtr<FS47ReadingAction> R = Reading;
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, P(12), 0)
		[
			SNew(SBorder).BorderImage(Box(FLinearColor::Transparent)).Padding(0)
			.ColorAndOpacity_Lambda([R] { return FLinearColor(1, 1, 1, R->bAvailable || R->bActive ? 1.f : 0.45f); })
			[
				Click(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, P(6), 0)[NotebookCap(S47Keys::Label(TEXT("describe")), TEXT("X"), EKey::Ink, 20.f)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(Term(22, 1)).ColorAndOpacity(UseInk()).Text_Lambda([R] { return FText::FromString(R->bActive ? TEXT("STOP READING") : TEXT("READ ALOUD")); })
					], [R] { R->Toggle(); })
			]
		];
		Row->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Type(13)).ColorAndOpacity(C(0x7d7563)).AutoWrapText(true).Text_Lambda([R] { return FText::FromString(R->Status()); })
		];
	}
	return Row;
}

int32 SS47Notebook::Count() const
{
	if (Tab == TEXT("tasks")) return X.bNow ? NowRows.Num() : X.WorkItems.Num();
	if (Tab == TEXT("guide")) return X.GuideEntries.Num();
	if (Tab == TEXT("findings")) return Findings.Num();
	if (Tab == TEXT("papers")) return Papers.Num();
	if (Tab == TEXT("photos")) return Photos.Num() + (Album ? Album->Shots.Num() : 0);
	if (Tab == TEXT("kit")) return X.Kit ? X.Kit->Num() : 0;
	if (Tab == TEXT("people")) return X.People ? X.People->Num() : 0;
	if (Tab == TEXT("events")) return X.bEvents && bEvForm ? X.EventKinds.Num() + X.EventPhrases.Num() + 1 : 0; // D48-20261110: the kinds, the notes, and the line that writes it down (NOTEBOOK-R2-20261119: once + LOG has opened the form)
	return 0;
}

bool SS47Notebook::KitGrouped() const
{
	return X.Kit && X.Kit->ContainsByPredicate([](const FS47KitItem& K) { return !K.Group.IsEmpty(); });
}

int32 SS47Notebook::Columns() const
{
	if (Tab == TEXT("kit") && KitGrouped()) return 1;
	if (Tab == TEXT("kit") || (Tab == TEXT("people") && !X.bFreeform)) return 3;
	if ((Tab == TEXT("papers") && !X.bFreeform) || Tab == TEXT("photos")) return 2;
	return 1;
}

void SS47Notebook::Build()
{
	using namespace S47Game;
	GNbHandShake = Unease.IsValid() ? Unease->Shake : 0.f; // NOTEBOOK-NOW-20261122 (A16 b): the hand as unsteady as the week has made it
	if (X.bFreeform) GNbHandShake = FMath::Max(GNbHandShake, S47Body::NotebookShake(S47Body::Shake())); // N-62 (s47.body.Aftershake): and as unsteady as a meeting has left it
	if (Reading.IsValid() && Reading->bActive) Reading->Stop();
	Reading.Reset();
	Entries.Reset();
	LeftScroll.Reset(); RightScroll.Reset();
	FieldMap.Reset();
	bRightIsEntries = false;
	if (!LeftSlot.IsValid()) return;
	LeftSlot->SetContent(SNullWidget::NullWidget);
	SpreadSlot->SetContent(SNullWidget::NullWidget);
	RightSlot->SetContent(SNullWidget::NullWidget);
	UseSlot->SetContent(SNullWidget::NullWidget);
	if (SectionSlot)
	{
		TSharedRef<SHorizontalBox> Links = SNew(SHorizontalBox);
		// NOTEBOOK-R2-20261119 (critic round 2): larger (18 -> 22), and a red count on a section with something unread
		auto Link = [&](const TCHAR* Label, bool bActive, TFunction<void()> Action, const FString& CountOf = FString())
		{
			TSharedRef<SHorizontalBox> Words = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Label)).Font(Term(22, 1)).ColorAndOpacity(bActive ? C(0xfff0cf) : TypedInk())];
			if (!CountOf.IsEmpty()) Words->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(P(6), 0, 0, 0)[CountDot([this, CountOf] { return Unread(CountOf); })];
			Links->AddSlot().AutoWidth().Padding(0, 0, P(8), 0)
			[
				Click(SNew(SBorder).BorderImage(Box(bActive ? C(0x273653) : C(0xf0e8d2), C(0x7a7668, 0.55f), 1.f, 3.f))
					.Padding(FMargin(P(11), P(3)))[Words],
					MoveTemp(Action))
			];
		};
		if (MainTab() == TEXT("tasks"))
			Link(bShowHistory ? TEXT("HIDE HISTORY") : TEXT("SHOW HISTORY"), bShowHistory, [this] { Section(1); });
		for (const auto& Item : Sections())
			Link(Item.Value, Tab == Item.Key, [this, Id = Item.Key] { if (Tab != Id) Show(Id); }, Item.Key);
		if (Tab == TEXT("papers")) Links->AddSlot().FillWidth(1.f)[SNew(SEditableTextBox).Style(PaperSearch()).Text(FText::FromString(PaperQuery)).HintText(FText::FromString(TEXT("Search job, day or type · Enter"))).Font(Type(13))
			.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type Commit) { if (Commit == ETextCommit::OnEnter) { FilterDocuments(Text.ToString()); Build(); FSlateApplication::Get().SetKeyboardFocus(SharedThis(this)); } })];
		SectionSlot->SetContent(Links);
	}
	Sel.FindOrAdd(Tab) = FMath::Clamp(Chosen(), 0, FMath::Max(0, Count() - 1));
	const bool bLarge = UI.IsValid() && UI->bLargeText;
	const float Li = bLarge ? 34.f : 30.f;
	TArray<FString> Read;   // what V reads on this spread (UI.notebook's descriptionReadings)

	// a page: the heading at 84, 40, then what it holds from 146 down, scrolling when it is long
	// (the right page keeps its foot for the actions, .use)
	auto Lay = [](const TSharedRef<SWidget>& Top, const TSharedRef<SWidget>& Body, TSharedPtr<SScrollBox>& Scroll, float From = 146.f, bool bRight = false) -> TSharedRef<SWidget>
	{
		const float High = 734 - From - (bRight ? 92 : 30);
		TSharedRef<SCanvas> Page = SNew(SCanvas)
			+ SCanvas::Slot().Position(P2(bRight ? 60 : 84, 47)).Size(P2(506, 96))[Top]
			+ SCanvas::Slot().Position(P2(bRight ? 46 : 70, From)).Size(P2(536, High))
			[
				// NOTEBOOK-R2-20261119: the bar darker and wider, so a page that scrolls says so
				SAssignNew(Scroll, SScrollBox).Style(S47Game::QuietScroll()).ScrollBarStyle(S47Game::QuietBar(C(0x273653, 0.75f))).ScrollBarThickness(P2(6, 6))
				+ SScrollBox::Slot().Padding(FMargin(P(14), 0, P(16), P(10)))[Body]
			];
		// NOTEBOOK-R2-20261119 (critic round 2: the kit cut off mid-section): «MORE BELOW» over the page's foot while there is more
		Page->AddSlot().Position(P2(bRight ? 46 : 70, From + High - 26)).Size(P2(526, 26))[MoreCue(Scroll)];
		return Page;
	};
	auto Lines = [&](const TArray<FString>& Items, int32 From, int32 To, bool bTasks) -> TSharedRef<SWidget>
	{
		TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
		for (int32 I = From; I < To; ++I)
		{
			const bool bDone = bTasks && Tasks.IsValidIndex(I) && Tasks[I].bDone;
			// li.done: struck through, the ink paler
			const FLinearColor Ink = bDone ? C(0x6d7895) : InkBlue();
			FTextBlockStyle St = FTextBlockStyle().SetFont(Hand(Li)).SetColorAndOpacity(Ink);
			if (bDone) St.SetStrikeBrush(StrikeBrush(Ink)); // (MARGINALIA-20261109: a brush Slate draws the strike with)
			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
			if (bTasks) Row->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(P(28))[SNew(STextBlock).Text(FText::FromString(bDone ? TEXT("x") : TEXT("-"))).Font(Hand(Li)).ColorAndOpacity(Ink)]];
			Row->AddSlot().FillWidth(1.f)[SNew(STextBlock).Text(FText::FromString(Items[I])).TextStyle(&St).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(Li), 34))];
			L->AddSlot().AutoHeight()[Row];
		}
		return L;
	};

	// PT-NOTEBOOK-20261109 (Freeform): a heading over each night's papers, newest night first
	auto NightHead = [&](int32 Night, bool bFirst) -> TSharedRef<SWidget>
	{
		return SNew(SBox).Padding(FMargin(0, P(bFirst ? 0 : 10), 0, P(4)))[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("DAY %d"), Night))).Font(Term(20, 2)).ColorAndOpacity(Ph2Red())];
	};
	if (IsNow())
	{
		// PT-NOTEBOOK-20261109: NOW as the pause menu's note at full length, in its words: the next step with the red arrow, then
		// (D45-20261110) DO FIRST, TONIGHT, WHEN YOU CAN (the job cards on one line that opens), DONE TONIGHT struck through; NEW in red
		// before a line not shown before
		TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
		FString Group;
		const float Px = bLarge ? 30.f : 27.f;
		// NOTEBOOK-NOW-20261122 (Tom 22 November, A16 a; s47.notebook.DoThis): the next step as the page's one "do this", over the week's
		// goal and the list (Top: drawn first, chosen and followed as its row; S47NbUnease::DoThisLine)
		const bool bDoThis = X.bFreeform && S47NbUnease::DoThisOn();
		TSharedRef<SVerticalBox> Top = SNew(SVerticalBox);
		L->AddSlot().AutoHeight()[Top];
		// NOTEBOOK-NOW-20261122 (A16 b): the week's false starts, struck out before the same few of NOW's lines each time the book opens
		// (never the next step, a line done, or one of what was met)
		TSet<int32> Struck;
		if (Unease.IsValid() && Unease->Struck > 0)
		{
			TArray<FString> Keys;
			TArray<int32> Rows;
			for (int32 I = 0; I < NowRows.Num(); ++I)
			{
				if (!X.Now.IsValidIndex(NowRows[I].Line)) continue;
				const FS47NbNowLine& N = X.Now[NowRows[I].Line];
				if (N.bDone || N.Group == TEXT("next") || N.Group == TEXT("met") || N.Group == TEXT("done") || S47NbUnease::FalseStart(N.Text).IsEmpty()) continue;
				Keys.Add(N.Key.IsEmpty() ? N.Text : N.Key);
				Rows.Add(I);
			}
			for (const int32 K : S47NbUnease::StruckRows(*Unease, Keys)) Struck.Add(Rows[K]);
		}
		// N1110 (N1110-9): the three goals over the list, tonight, this week, the question (S47GoalLine.h; Freeform fills X.Goals)
		for (const FString& Goal : X.Goals)
		{
			L->AddSlot().AutoHeight().Padding(0, 0, 0, P(4))[NbShaken(SNew(STextBlock).Text(FText::FromString(Goal)).Font(Hand(Px - 2.f)).ColorAndOpacity(InkBlue()).AutoWrapText(true), Goal)];
			Read.Add(Goal);
		}
		for (int32 I = 0; I < NowRows.Num(); ++I)
		{
			const FNowRow& R = NowRows[I];
			if (R.Done > 0)
			{
				// TOM-DONE-20261117: the night's done lines as one struck count (Enter, or Show history, lists them)
				const FLinearColor DoneInk = C(0x6d7895);
				FTextBlockStyle DoneSt = FTextBlockStyle().SetFont(Hand(Px)).SetColorAndOpacity(DoneInk);
				DoneSt.SetStrikeBrush(StrikeBrush(DoneInk));
				const FString DoneLine = FString::Printf(TEXT("Done tonight: %d"), R.Done);
				L->AddSlot().AutoHeight().Padding(0, P(I ? 10 : 0), 0, P(6))[Entry(I, SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, P(8), P(10), 0)[SNew(SBox).WidthOverride(P(26))
						[SNew(SBox).WidthOverride(P(16)).HeightOverride(P(16))[SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, DoneInk, 1.5f)).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0)
							[SNew(STextBlock).Text(FText::FromString(TEXT("x"))).Font(Term(16)).ColorAndOpacity(DoneInk)]]]]
					+ SHorizontalBox::Slot().FillWidth(1.f)[NbShaken(SNew(STextBlock).Text(FText::FromString(DoneLine)).TextStyle(&DoneSt).LineHeightPercentage(LinePercent(Hand(Px), 32)), DoneLine)])];
				Group = TEXT("done");
				Read.Add(DoneLine);
				continue;
			}
			if (R.More > 0)
			{
				// NOTEBOOK-R2-20261119 (critic round 2: NOW one instruction): YOUR OWN TIME and the OPEN MATTERS as one line, «+N more», that
				// Enter opens under it (and folds away again)
				TArray<FString> Heads;
				for (const FS47NbNowLine& Each : X.Now) if (Foldable(Each)) Heads.AddUnique(Each.Group.StartsWith(TEXT("matter:")) ? FString(TEXT("open matters")) : NowHead(Each.Group).ToLower());
				const bool bOpen = OpenFolds.Contains(TEXT("more"));
				const FString MoreLine = bOpen ? FString::Printf(TEXT("- %d more, open below"), R.More) : FString::Printf(TEXT("+ %d more: %s"), R.More, *FString::Join(Heads, TEXT(", ")));
				L->AddSlot().AutoHeight().Padding(0, P(I ? 12 : 0), 0, P(6))[Entry(I, SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, P(4), P(10), 0)[SNew(SBox).WidthOverride(P(26))[SNew(STextBlock).Text(FText::FromString(bOpen ? TEXT("v") : TEXT(">"))).Font(Term(22)).ColorAndOpacity(InkBlue())]]
					+ SHorizontalBox::Slot().FillWidth(1.f)[NbShaken(SNew(STextBlock).Text(FText::FromString(MoreLine)).Font(Hand(Px)).ColorAndOpacity(InkBlue()).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(Px), 32)), MoreLine)])];
				Group = FString();
				Read.Add(MoreLine);
				continue;
			}
			if (R.Line == INDEX_NONE)
			{
				if (!AllWorkItems.IsValidIndex(R.Item)) continue;
				const FS47NbWorkItem& W = AllWorkItems[R.Item];
				L->AddSlot().AutoHeight().Padding(P(40), 0, 0, P(6))[Entry(I, SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Inked(W.Title, Px - 3.f, W.bDone ? C(0x6d7895) : InkBlue())]
					+ SVerticalBox::Slot().AutoHeight()[Typed(W.Status, bLarge ? 18.f : 16.f, DarkInk())])];
				continue;
			}
			const FS47NbNowLine& N = X.Now[R.Line];
			if (N.Group != Group)
			{
				Group = N.Group;
				if (const FString Hd = NowHead(Group); !Hd.IsEmpty()) L->AddSlot().AutoHeight().Padding(0, P(I ? 12 : 2), 0, P(2))[SNew(STextBlock).Text(FText::FromString(Hd)).Font(Term(19, 2)).ColorAndOpacity(Ph2Red())];
			}
			const bool bDone = N.bDone, bNext = N.Group == TEXT("next");
			const bool bFresh = N.bNew && !bDone;
			// NOTEBOOK-NOW-20261122 (A16 a): the next step written large at the top as a note to self in the hand, from its own words, and
			// underlined twice in red pencil; who gives it, its window and its worth under it. It is the row (Entry I): chosen first, Enter
			// follows it and F2 pins it as before. A row with no words for a note stays as it was.
			if (bNext && !bDone && bDoThis)
			{
				const FString Note = S47NbUnease::DoThisLine(N);
				if (!Note.IsEmpty())
				{
					const float NotePx = Px * 1.75f, Indent = N.bPinned ? 26.f : 2.f;
					// the underline as long as the words, a line of the page at most
					float LineW = P(470.f - Indent);
					if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer())
						LineW = FMath::Clamp(float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Note, Hand(NotePx)).X), P(60.f), LineW);
					TSharedRef<SHorizontalBox> Words = SNew(SHorizontalBox);
					if (N.bPinned) Words->AddSlot().AutoWidth().VAlign(VAlign_Top).Padding(0, P(6), P(8), 0)[SNew(STextBlock).Text(FText::FromString(TEXT("*"))).Font(Term(30)).ColorAndOpacity(Ph2Red())];
					Words->AddSlot().FillWidth(1.f)[NbShaken(SNew(STextBlock).Text(FText::FromString(Note)).Font(Hand(NotePx)).ColorAndOpacity(InkBlue()).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(NotePx), 48.f)), Note, .5f)];
					const TSharedRef<SWidget> Block = SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[Words]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(P(Indent), 0, 0, 0)[SNew(SBox).WidthOverride(LineW)[S47NbUnease::Underline(GetTypeHash(Note), StampRed())]]
						+ SVerticalBox::Slot().AutoHeight().Padding(P(Indent), P(4), 0, 0)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, bFresh ? P(8) : 0.f, 0)[NewStamp(bFresh ? EVisibility::Visible : EVisibility::Collapsed)]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[SNew(STextBlock).Visibility(N.Tag.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible).Text(FText::FromString(N.Tag)).Font(Term(20.f, 1)).AutoWrapText(true).ColorAndOpacity(DarkInk())]
						];
					Top->AddSlot().AutoHeight().Padding(0, 0, 0, P(12))[Entry(I, SNew(SBox).Padding(FMargin(P(10), P(2), P(4), P(6)))[Block])];
					Read.Insert((bFresh ? TEXT("New. ") + Note : Note) + (N.Tag.IsEmpty() ? FString() : TEXT(". ") + N.Tag), 0);
					continue;
				}
			}
			const FLinearColor Ink = bDone ? C(0x6d7895) : InkBlue();
			// NOTEBOOK-R2-20261119 (critic round 2: NOW one instruction): the next step about twice the size of the rest
			const float RowPx = bNext ? Px * 1.7f : Px;
			FTextBlockStyle St = FTextBlockStyle().SetFont(Hand(RowPx)).SetColorAndOpacity(Ink);
			if (bDone) St.SetStrikeBrush(StrikeBrush(Ink)); // (MARGINALIA-20261109: a brush Slate draws the strike with)
			TSharedRef<SWidget> Mark = SNullWidget::NullWidget;
			// D69-20261113: the pinned row that is also the next one keeps its star beside the arrow
			if (bNext && N.bPinned) Mark = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SNextArrow)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(P(1), 0, 0, 0)[SNew(STextBlock).Text(FText::FromString(TEXT("*"))).Font(Term(22)).ColorAndOpacity(Ph2Red())];
			else if (bNext) Mark = SNew(SNextArrow);
			// TASKS-TEN-20261113 (change 10): the pinned row has the due tabs' star
			else if (N.bPinned) Mark = SNew(STextBlock).Text(FText::FromString(TEXT("*"))).Font(Term(26)).ColorAndOpacity(Ph2Red());
			else if (N.Group == TEXT("also") || N.bSummary) Mark = SNew(STextBlock).Text(FText::FromString(N.Fold.IsEmpty() ? TEXT("-") : OpenFolds.Contains(N.Fold) ? TEXT("v") : TEXT(">"))).Font(Term(22)).ColorAndOpacity(Ink);
			else Mark = SNew(SBox).WidthOverride(P(16)).HeightOverride(P(16))[SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, Ink, 1.5f)).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0)
				[SNew(STextBlock).Text(FText::FromString(bDone ? TEXT("x") : N.Group == TEXT("first") || (N.Rank == 0 && N.Group != TEXT("next")) ? TEXT("!") : TEXT(" "))).Font(Term(16)).ColorAndOpacity(bDone ? Ink : N.Group == TEXT("first") || N.Rank == 0 ? Ph2Red() : Ink)]];
			TSharedRef<SWidget> Words = NbShaken(SNew(STextBlock).Text(FText::FromString(N.Text)).TextStyle(&St).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(RowPx), bNext ? 50.f : 32.f)), N.Text);
			// NOTEBOOK-NOW-20261122 (A16 b): the week's false start, begun and struck out before the line
			if (Struck.Contains(I)) Words = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, 0, P(8), 0)[S47NbUnease::StruckWord(S47NbUnease::FalseStart(N.Text), Hand(RowPx), Ink, GetTypeHash(N.Text), LinePercent(Hand(RowPx), 32.f))]
				+ SHorizontalBox::Slot().FillWidth(1.f)[Words];
			L->AddSlot().AutoHeight().Padding(0, 0, 0, P(6))[Entry(I, SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, P(8), P(10), 0)[SNew(SBox).WidthOverride(P(bNext && N.bPinned ? 40 : 26))[Mark]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, P(9), bFresh ? P(8) : 0.f, 0)[NewStamp(bFresh ? EVisibility::Visible : EVisibility::Collapsed)]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Words]
					// TASKS-TEN-20261113 (change 9): who gives it, its window, what it is worth, in the fixed short form (NOTEBOOK-R2-20261119: dark
					// ink at 18, 20 under the next step; was a small red 16)
					+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Visibility(N.Tag.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible).Text(FText::FromString(N.Tag)).Font(Term(bNext ? 20.f : 18.f, 1)).AutoWrapText(true).ColorAndOpacity(bDone ? Ink : DarkInk())]
				])];
			Read.Add((bFresh ? TEXT("New. ") + N.Text : N.Text) + (N.Tag.IsEmpty() ? FString() : TEXT(". ") + N.Tag));
		}
		// D45-20261110: what has been shown is no longer new the next time the notebook opens
		if (X.bFreeform) for (const FS47NbNowLine& N : X.Now) if (N.bNew && !N.Key.IsEmpty()) S47TonightNote::Seen().Keys.Add(N.Key);
		LeftSlot->SetContent(Lay(Head(TEXT("Now"), Heading), NowRows.Num() || X.Goals.Num() ? StaticCastSharedRef<SWidget>(L) : Empty(TEXT("Nothing on tonight's list. The clock and OPS will bring the next thing.")), LeftScroll));
	}
	else if (Tab == TEXT("tasks") || Tab == TEXT("guide"))
	{
		const bool Work = Tab == TEXT("tasks");
		TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
		for (int32 I = 0; I < Count(); ++I)
		{
			const FString Title = Work ? X.WorkItems[I].Title : X.GuideEntries[I].Title;
			const FString State = Work ? X.WorkItems[I].Status : (X.EntryRead && !X.EntryRead(X.GuideEntries[I].Id) ? TEXT("NEW / Reference") : TEXT("Reference / no case conclusions"));
			// (NOTEBOOK-R2-20261119: the line under in dark ink at 16 or more)
			// NOTEBOOK-FIX2-20261118: the words stand clear of the selection's blue left rule (Entry), which covered their first letter
			L->AddSlot().AutoHeight().Padding(0, 0, 0, P(12))[Entry(I, SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(P(10), 0, 0, 0)[Inked(Title, bLarge ? 31.f : 27.f)]
				+ SVerticalBox::Slot().AutoHeight().Padding(P(10), 0, 0, 0)[Typed(State, bLarge ? 18.f : 16.f, DarkInk())])];
		}
		LeftSlot->SetContent(Lay(Head(Work ? TEXT("Now") : TEXT("Field guide"), Work ? Heading : TEXT("PROCEDURES · CONTROLS IN SECTION ABOVE")), Count() ? StaticCastSharedRef<SWidget>(L) : Empty(TEXT("No open work recorded.")), LeftScroll));
	}
	else if (Tab == TEXT("events") && X.bEvents)
	{
		// D48-20261110 (D46-19): EVENTS. On the left what has happened, newest first: the note in the hand and under it the date, the time,
		// the place and the kind word. On the right "Log something you saw": the kind, one short note, and the line that writes it down.
		const int32 NK = X.EventKinds.Num(), NP = X.EventPhrases.Num();
		const int32 Shown = FMath::Min(X.Events.Num(), 40);
		// NOTEBOOK-R2-20261119 (critic round 2): the log across both pages (the newest on the left, the older on the right) and the
		// form only after + LOG (Enter); a line not seen before has the red NEW stamp (session only, EventSeen), one the field records
		// hold as well says so (the same facts three times)
		TArray<FString> FlatFindings;
		for (const FS47Doc& D : Findings) FlatFindings.Add(Flatten(ShownTitle(D, X.bFreeform) + TEXT(" ") + ShownPage(D, X.bFreeform)));
		const int32 Half = bEvForm ? Shown : Shown <= 6 ? Shown : (Shown + 1) / 2;
		TSharedRef<SVerticalBox> L = SNew(SVerticalBox), Older = SNew(SVerticalBox);
		for (int32 I = 0; I < Shown; ++I)
		{
			const FS47NbEvent& E = X.Events[I];
			const FString FlatText = Flatten(E.Text);
			const bool bInKnowledge = !E.bOwn && FlatFindings.ContainsByPredicate([&FlatText](const FString& F) { return Echoes(FlatText, F); });
			const bool bFresh = X.bFreeform && !EventSeen(E);
			(I < Half ? L : Older)->AddSlot().AutoHeight().Padding(0, 0, 0, P(12))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, P(8), 0)[NewStamp(bFresh ? EVisibility::Visible : EVisibility::Collapsed)]
					+ SHorizontalBox::Slot().FillWidth(1.f)[Typed(E.When + TEXT(" · ") + E.Place + TEXT(" · ") + E.Kind + (E.bOwn ? TEXT(" · Yours") : TEXT("")), bLarge ? 18.f : 16.f, DarkInk(), 23.f)]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, P(3), 0, 0)[bInKnowledge && CVarNbOneFact.GetValueOnGameThread() != 0 ? Typed(E.Text.Len() > 64 ? E.Text.Left(61).TrimEnd() + TEXT("...") : E.Text, bLarge ? 19.f : 17.f, DarkInk()) : Inked(E.Text, bLarge ? 30.f : 26.f)]
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Visibility(bInKnowledge ? EVisibility::Visible : EVisibility::Collapsed).Text(FText::FromString(TEXT("ALSO IN KNOWLEDGE"))).Font(Term(17, 1)).ColorAndOpacity(InkBlue())]
			];
			Read.Add((bFresh ? TEXT("New. ") : TEXT("")) + E.When + TEXT(". ") + E.Place + TEXT(". ") + E.Kind + TEXT(". ") + E.Text);
		}
		if (X.Events.Num() > Shown) (bEvForm ? L : Older)->AddSlot().AutoHeight()[Typed(FString::Printf(TEXT("And %d older."), X.Events.Num() - Shown), 16.f, DarkInk())];
		const FString NoEvents = TEXT("Nothing written down yet. What you see and hear out here goes on this page, and you can add your own.");
		if (X.Events.IsEmpty()) Read.Add(NoEvents);
		LeftSlot->SetContent(Lay(Head(TEXT("Events"), X.Events.Num() ? FString::Printf(TEXT("NEWEST FIRST · %d"), X.Events.Num()) : FString(TEXT("NEWEST FIRST"))), X.Events.Num() ? StaticCastSharedRef<SWidget>(L) : Empty(NoEvents), LeftScroll));
		MarkEventsSeen();
		if (!bEvForm)
		{
			// the right page: the older lines of the log, and how to add one (+ LOG at the foot, Enter)
			const FString Add = TEXT("Seen or heard something? + LOG (Enter) writes it down here, with the place and the time.");
			TSharedRef<SVerticalBox> R = SNew(SVerticalBox);
			if (!EvDone.IsEmpty()) R->AddSlot().AutoHeight().Padding(0, 0, 0, P(10))[Typed(EvDone, 18.f, InkBlue())];
			R->AddSlot().AutoHeight()[Older];
			if (Shown <= Half) R->AddSlot().AutoHeight().Padding(0, P(6), 0, 0)[Empty(Add)];
			RightSlot->SetContent(Lay(Head(Shown > Half ? TEXT("Earlier") : TEXT("Log"), Shown > Half ? FString::Printf(TEXT("OLDER · %d"), Shown - Half) : X.EventPlace.ToUpper() + TEXT(" · ") + X.EventNow), R, RightScroll, 146.f, true));
			if (Shown <= Half) Read.Add(Add);
		}
		else
		{
			const float Px = bLarge ? 18.f : 16.f;
			// NOTEBOOK-FIX3-20261118 (Konsepter/events.png): a drawn box, not typed "[ ]"; chosen, the box is inked and a white tick is drawn in it
			const auto Tick = [&](bool bOn) -> TSharedRef<SWidget>
			{
				const float S = 22.f;
				TSharedRef<SCanvas> Marks = SNew(SCanvas);
				if (bOn)
				{
					const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
					// two strokes, each laid along its line and turned about its middle
					const auto Stroke = [&](float Cx, float Cy, float Len, float Deg)
					{
						Marks->AddSlot().Position(P2(Cx - Len * 0.5f, Cy - 1.4f)).Size(P2(Len, 2.8f))
						[SNew(SImage).Image(White).ColorAndOpacity(FLinearColor(0.96f, 0.94f, 0.88f)).RenderTransformPivot(FVector2D(0.5f, 0.5f)).RenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Deg))))];
					};
					Stroke(7.3f, 13.2f, 6.6f, 45.f);
					Stroke(13.f, 10.6f, 12.4f, -52.f);
				}
				return SNew(SBox).WidthOverride(P(S)).HeightOverride(P(S))
					[SNew(SBorder).BorderImage(Box(bOn ? InkBlue() : C(0xf1e8d2, 0.35f), bOn ? InkBlue() : C(0x4a4438, 0.85f), 1.6f, 2.f)).Padding(0)[Marks]];
			};
			const auto Option = [&](int32 I, const FString& Label, bool bOn) -> TSharedRef<SWidget>
			{
				return Entry(I, SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(P(8), 0, P(12), 0)[Tick(bOn)]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0, P(3), P(6), P(3))[Typed(Label, Px, TypedInk(), 25.f)]);
			};
			// the type words as the concept writes them: Lights, Sounds
			const auto Capital = [](const FString& W) { return W.IsEmpty() ? W : W.Left(1).ToUpper() + W.Mid(1); };
			TSharedRef<SUniformGridPanel> Kinds = SNew(SUniformGridPanel).SlotPadding(FMargin(0, P(1)));
			for (int32 I = 0; I < NK; ++I) Kinds->AddSlot(I % 2, I / 2)[Option(I, Capital(X.EventKinds[I]), EvKind == I)];
			TSharedRef<SVerticalBox> R = SNew(SVerticalBox);
			R->AddSlot().AutoHeight()[Typed(TEXT("Choose a type"), 18.f, Ph2Red())];
			R->AddSlot().AutoHeight().Padding(0, 0, 0, P(6))[Kinds];
			R->AddSlot().AutoHeight()[Typed(TEXT("Choose a note"), 18.f, Ph2Red())];
			for (int32 I = 0; I < NP; ++I) R->AddSlot().AutoHeight()[Option(NK + I, X.EventPhrases[I], EvPhrase == I)];
			const bool bReady = EvKind != INDEX_NONE && EvPhrase != INDEX_NONE;
			// NOTEBOOK-FIX3-20261118 (Konsepter/events.png): the record line is the ink-blue button «RECORD OBSERVATION [ENTER]»; until a type and a
			// note are chosen it stays the pale line that says so
			const FLinearColor Paper = FLinearColor(0.96f, 0.94f, 0.88f);
			TSharedRef<SWidget> RecordWords = bReady
				? StaticCastSharedRef<SWidget>(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(TEXT("RECORD OBSERVATION"))).Font(Term(24, 2)).ColorAndOpacity(Paper)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(P(14), 0, P(4), 0)[SNew(STextBlock).Text(FText::FromString(TEXT("[ENTER]"))).Font(Term(20, 2)).ColorAndOpacity(Paper * FLinearColor(1, 1, 1, 0.82f))])
				: Typed(TEXT("Choose a type and a note to record"), Px, C(0x5a5144), 24.f);
			R->AddSlot().AutoHeight().Padding(0, P(10), 0, 0)[Entry(NK + NP, SNew(SBorder).BorderImage(bReady ? Box(InkBlue(), C(0xe8e0cc, 0.9f), 1.6f, 2.f) : Box(C(0xe5dcc6), C(0x7a7668, 0.55f), 1.f, 3.f))
				.Padding(bReady ? FMargin(P(16), P(10)) : FMargin(P(10), P(7)))[RecordWords])];
			if (!EvDone.IsEmpty()) R->AddSlot().AutoHeight().Padding(0, P(6), 0, 0)[Typed(EvDone, 17.f)];
			bRightIsEntries = true;
			RightSlot->SetContent(Lay(Head(TEXT("Log an observation"), X.EventPlace.ToUpper() + TEXT(" · ") + X.EventNow), R, RightScroll, 146.f, true));
			Read.Add(TEXT("Log something you saw. Pick what it was and a note. The place is where you stand and the time is now."));
		}
	}
	else if (Tab == TEXT("talks"))
	{
		// NPC-TALK-C-20261124 (Tom: "B + C"): every talk with the town's people, in pencil as the observations are, newest first: the date
		// and time, the place, who; what was said, and what you chose ("> ..."). The last hundred, kept with the game.
		const FString Line = FString::Printf(TEXT("TALKS · %d"), X.Talks.Num());
		const int32 Half = (X.Talks.Num() + 1) / 2;
		LeftSlot->SetContent(Lay(Head(TEXT("Talks"), Line), X.Talks.Num() ? Lines(X.Talks, 0, Half, false) : Empty(TEXT("Nobody in town has said a word to you yet.")), LeftScroll));
		if (X.Talks.Num() > Half) RightSlot->SetContent(Lay(SNullWidget::NullWidget, Lines(X.Talks, Half, X.Talks.Num(), false), RightScroll, 146.f, true));
		if (X.Talks.Num()) Read = X.Talks; else Read.Add(TEXT("Nobody in town has said a word to you yet."));
	}
	else if (Tab == TEXT("notes"))
	{
		TArray<FString> TaskText;
		int32 Open = 0;
		for (const FS47Task& T : Tasks) { TaskText.Add(T.Text); Open += !T.bDone; }
		const FString NoteLine = Notes.Num() ? FString::Printf(TEXT("NOTES · %d"), Notes.Num()) : FString(TEXT("NOTES"));
		if (Tab == TEXT("tasks"))
		{
			// tonight's tasks on the left, the observations so far on the right
			const FString Line = !Tasks.Num() ? FString(TEXT("TASKS")) : Open ? FString::Printf(TEXT("TASKS · %d OPEN"), Open) : FString(TEXT("TASKS · ALL DONE"));
			LeftSlot->SetContent(Lay(Head(Heading, Line), Tasks.Num() ? Lines(TaskText, 0, TaskText.Num(), true) : Empty(TEXT("Nothing yet. Dale left the shift log on the desk.")), LeftScroll));
			RightSlot->SetContent(Lay(Head(TEXT("Observations"), NoteLine), Notes.Num() ? Lines(Notes, 0, Notes.Num(), false) : Empty(TEXT("Nothing worth writing down so far.")), RightScroll, 146.f, true)); // D45-20261110: no one-word sentence
			if (Tasks.Num()) Read = TaskText; else Read.Add(TEXT("Nothing yet. Dale left the shift log on the desk."));
		}
		else
		{
			// the observations across the spread: the first half on the left, the rest on the right
			const int32 Half = (Notes.Num() + 1) / 2;
			LeftSlot->SetContent(Lay(Head(TEXT("Observations"), NoteLine), Notes.Num() ? Lines(Notes, 0, Half, false) : Empty(TEXT("Nothing worth writing down so far.")), LeftScroll));
			if (Notes.Num() > Half) RightSlot->SetContent(Lay(SNullWidget::NullWidget, Lines(Notes, Half, Notes.Num(), false), RightScroll, 146.f, true));
			if (Notes.Num()) Read = Notes; else Read.Add(TEXT("Nothing worth writing down so far."));
		}
	}
	else if (Tab == TEXT("findings"))
	{
		// index cards on the left (P01 in green, the title and its line), the chosen one on the right
		TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
		// NOTEBOOK-R2-20261119 (critic round 2: the same facts three times): a field record that an EVENTS line repeats says so
		TArray<FString> FlatEvents;
		if (X.bEvents) for (const FS47NbEvent& E : X.Events) if (!E.bOwn) FlatEvents.Add(Flatten(E.Text));
		for (int32 I = 0; I < Findings.Num(); ++I)
		{
			const FS47Doc& D = Findings[I];
			TArray<FString> Parts = S47Text::Split(D.Title, TEXT(" / "));
			FString Rest = Parts.Num() > 1 ? FString::Join(TArray<FString>(Parts.GetData() + 1, Parts.Num() - 1), TEXT(" / ")) : FString();
			if (Rest.IsEmpty()) Rest = D.Title;
			FString Label = !D.Stamp.IsEmpty() && D.Stamp.Len() <= 6 ? D.Stamp : Parts.Num() ? Parts[0] : D.Title;
			FString Under = (D.Kind == TEXT("fieldnote") ? FString(TEXT("Observation / retained source\n")) : FString(TEXT("Interpretation / retained comparison\n"))) + Excerpt(D);
			if (X.bFreeform)
			{
				// The index gives the location, heading and kind. The facing page carries the record.
				const int32 Night = DocNight.FindRef(D.Id);
				if (I == 0 || DocNight.FindRef(Findings[I - 1].Id) != Night) L->AddSlot().AutoHeight()[NightHead(Night, I == 0)];
				Rest = ShownTitle(D, true);
				Label = D.Stamp.StartsWith(TEXT("IN THE FIELD")) ? FString(TEXT("FIELD")) : D.Stamp.Contains(TEXT("TELEX")) ? FString(TEXT("TELEX")) : FString(TEXT("SARO"));
				Under = KindWord(D, true);
			}
			// NOTEBOOK-R2-20261119 (critic round 2: «new since last look»): the red NEW stamp while it is unread (the saved read marks), in
			// place of the grey «Unread ·»; it goes once the card is chosen or opened
			const FString Id = D.Id;
			const TAttribute<EVisibility> Fresh = TAttribute<EVisibility>::CreateLambda([this, Id] { return X.EntryRead && !X.EntryRead(Id) ? EVisibility::Visible : EVisibility::Collapsed; });
			const FString FlatPage = Flatten(ShownTitle(D, X.bFreeform) + TEXT(" ") + ShownPage(D, X.bFreeform));
			const bool bInEvents = FlatEvents.ContainsByPredicate([&FlatPage](const FString& F) { return Echoes(F, FlatPage); });
			L->AddSlot().AutoHeight().Padding(0, 0, 0, P(10))
			[
				Entry(I, Shadowed(SNew(SBorder).BorderImage(Box(C(0xf6f1e3))).Padding(FMargin(P(12), P(8)))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[SNew(SBox).WidthOverride(P(X.bFreeform ? 72 : 100))[SNew(STextBlock).Text(FText::FromString(Label)).Font(Term(X.bFreeform ? 22 : 26)).ColorAndOpacity(C(0x2f6a3c)).AutoWrapText(true)]]
						+ SHorizontalBox::Slot().FillWidth(1.f).Padding(P(10), 0, 0, 0)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Rest)).Font(Type(bLarge ? 20 : 17)).ColorAndOpacity(Ink()).AutoWrapText(true)]
							+ SVerticalBox::Slot().AutoHeight().Padding(0, P(4), 0, 0)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, P(8), 0)[NewStamp(Fresh)]
								+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Under + (bInEvents ? TEXT(" · also in Events") : TEXT("")))).Font(Type(bLarge ? 18 : 16)).ColorAndOpacity(DarkInk()).AutoWrapText(true)]
							]
						]
					], 6.f, FVector2D(0, 2), 0.18f), true)
			];
		}
		const FString Line = Findings.Num() ? FString::Printf(TEXT("FINDINGS · %d"), Findings.Num()) : FString(TEXT("FINDINGS"));
		LeftSlot->SetContent(Lay(Head(TEXT("Knowledge"), Line), Findings.Num() ? StaticCastSharedRef<SWidget>(L) : Empty(TEXT("Nothing recorded yet. A finding goes here once the records support it.")), LeftScroll));
		if (!Findings.Num())
		{
			Read.Add(TEXT("Nothing recorded yet. A finding goes here once the records support it."));
			// Departs from the web version: with nothing recorded, the right page says how a finding
			// is made (Tom: the clues should be better explained to a new player).
			const FString Key = S47Keys::Label(TEXT("board")).ToUpper();
			const TArray<FString> How = X.bFreeform ? TArray<FString>{ TEXT("Observation: no field evidence has been retained yet."), TEXT("Interpretation: none recorded. An unexplained signal does not by itself identify a cause."), TEXT("Open question: what survives a repeat observation or an independent control?"), TEXT("Follow an assigned work order in Now. Collect the original, complete its requested comparison, then register the result at OPS.") } : TArray<FString>{
				FString::Printf(TEXT("Open the case board (%s). Every paper I pick up is pinned there."), *Key),
				TEXT("Pull a red thread from a pin to the record it agrees with. A wrong one falls slack."),
				TEXT("A question card fills its lines when the right threads hold."),
				TEXT("Every line filled: RECORD. The finding comes here."),
				TEXT("Stuck: the Hint on the card."),
			};
			RightSlot->SetContent(Lay(Head(X.bFreeform ? TEXT("What is known") : TEXT("How a finding is made"), X.bFreeform ? TEXT("OBSERVE · COMPARE · RETAIN") : TEXT("ON THE CASE BOARD")), Lines(How, 0, How.Num(), false), RightScroll, 146.f, true));
			Read.Append(How);
		}
	}
	else if (Tab == TEXT("papers"))
	{
		// Freeform originals use a full-width register by day; Story keeps its card grid.
		TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(P(5), P(6)));
		TSharedRef<SVerticalBox> Nights = SNew(SVerticalBox);
		auto Card = [&](int32 I) -> TSharedRef<SWidget>
		{
			const FS47Doc& D = Papers[I];
			const bool bHand = D.Kind == TEXT("hand");
			return Entry(I, Shadowed(SNew(SBorder).BorderImage(Box(D.Kind == TEXT("printout") ? C(0xeef2e6) : C(0xf6f1e3))).Padding(FMargin(P(12), P(9)))
					[
						SNew(SBox).MinDesiredHeight(P(X.bFreeform ? 0.f : 58.f)).VAlign(VAlign_Top)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(ShownTitle(D, X.bFreeform))).Font(bHand ? Hand(bLarge ? 28 : 25) : Type(bLarge ? 19 : 16)).ColorAndOpacity(bHand ? InkBlue() : Ink()).AutoWrapText(true)]
							+ SVerticalBox::Slot().AutoHeight().Padding(0, P(4), 0, 0)
							[
								// NOTEBOOK-R2-20261119 (critic round 2): the red NEW stamp while unread, the kind in dark ink at 16; a night log says
								// that it sums up the EVENTS page (the same facts three times)
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, P(8), 0)[NewStamp(TAttribute<EVisibility>::CreateLambda([this, Id = D.Id] { return X.EntryRead && !X.EntryRead(Id) ? EVisibility::Visible : EVisibility::Collapsed; }))]
								+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
								[
									SNew(STextBlock).Text(FText::FromString(KindWord(D, X.bFreeform) + (D.Stamp.IsEmpty() ? FString() : TEXT(" · ") + D.Stamp)
										+ (X.bEvents && D.Stamp.Contains(TEXT("NIGHT LOG")) ? TEXT(" · sums up Events") : TEXT("")))).Font(Type(bLarge ? 18 : 16)).ColorAndOpacity(DarkInk()).AutoWrapText(true)
								]
							]
						]
					], 6.f, FVector2D(0, 2), 0.18f), true);
		};
		for (int32 I = 0; I < Papers.Num(); ++I)
		{
			if (!X.bFreeform) { Grid->AddSlot(I % 2, I / 2)[Card(I)]; continue; }
			const int32 Night = DocNight.FindRef(Papers[I].Id);
			if (I == 0 || DocNight.FindRef(Papers[I - 1].Id) != Night) Nights->AddSlot().AutoHeight()[NightHead(Night, I == 0)];
			Nights->AddSlot().AutoHeight().Padding(0, 0, 0, P(8))[Card(I)];
		}
		if (Papers.Num() == 1 && !X.bFreeform) Grid->AddSlot(1, 0)[SNew(SSpacer)];
		const FString Line = Papers.Num() ? FString::Printf(TEXT("PAPERS · %d"), Papers.Num()) : FString(TEXT("PAPERS"));
		LeftSlot->SetContent(Lay(Head(TEXT("Documents"), Line), Papers.Num() ? (X.bFreeform ? StaticCastSharedRef<SWidget>(Nights) : StaticCastSharedRef<SWidget>(Grid)) : Empty(PaperQuery.IsEmpty() ? TEXT("None collected.") : TEXT("No owned document matches. Clear the search and press Enter.")), LeftScroll));
		if (!Papers.Num()) Read.Add(TEXT("None collected."));
	}
	else if (Tab == TEXT("photos"))
	{
		// the album (ui/album.ts albumPage) on the pages: the case prints on the left, the free frames
		// (core/album.ts) on the right as instant prints, in the order they were taken
		const int32 NShots = Album ? Album->Shots.Num() : 0;
		const FString Roll = Album ? FString::Printf(TEXT("%d of %d free frames left"), Album->Left, Album->Roll).ToUpper() : FString(TEXT("THE CASE"));
		TSharedRef<SWrapBox> Thumbs = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(P(26), P(24)));
		for (int32 I = 0; I < Photos.Num(); ++I)
		{
			const FS47Doc& D = Photos[I];
			UTexture2D* Tex = Picture(D.Image);
			const float W = 210.f, Hh = Tex ? W * Tex->GetSizeY() / FMath::Max(1, Tex->GetSizeX()) : 140.f;
			Thumbs->AddSlot()
			[
				Entry(I, SNew(SBox).WidthOverride(P(W + 20)).Padding(P(10))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							Turned(Shadowed(SNew(SBorder).BorderImage(Box(C(0xf4f1e8))).Padding(P(7))
								[SNew(SBox).WidthOverride(P(W - 14)).HeightOverride(P(Hh - 14))[SNew(SImage).Image(Picture(Tex))]], 10.f, FVector2D(0, 5), 0.4f), TILT[I % 8])
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, P(10), 0, 0)[SNew(STextBlock).Text(FText::FromString(D.Title)).Font(Hand(23)).ColorAndOpacity(InkBlue()).AutoWrapText(true)]
					])
			];
		}
		TSharedRef<SWidget> AlbumLeft = Photos.Num() ? StaticCastSharedRef<SWidget>(Thumbs)
			: NShots ? SNullWidget::NullWidget : Empty(FString::Printf(TEXT("No exposures yet. The field camera lies on the archive bench in the SARO photo lab; take it, and %s raises it anywhere."), *S47Keys::Said(TEXT("camera"))));
		// WALL-PINS-20261202 (s47.room.WallPins): the posters had, rolled up at SARO, each to pin on a wall (no frames to hang them in)
		if (Album && Album->OnPosters && Album->HasPosters && Album->HasPosters())
		{
			TFunction<void()> Posters = Album->OnPosters;
			AlbumLeft = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, P(18))
				[Click(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(TEXT("YOUR POSTERS  /  PIN ONE TO A WALL"))).Font(Term(24, 2)).ColorAndOpacity(InkBlue())]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(P(10), 0, 0, 0)[NotebookCap(FString(), TEXT("Y"), EKey::Ink, 22.f)], [Posters] { Posters(); })]
				+ SVerticalBox::Slot().AutoHeight()[AlbumLeft];
			Read.Add(TEXT("Your posters: pin one to a wall."));
		}
		LeftSlot->SetContent(Lay(Head(TEXT("Album"), Roll), AlbumLeft, LeftScroll));
		if (!Photos.Num() && !NShots) Read.Add(FString::Printf(TEXT("No exposures yet. The field camera lies on the archive bench in the SARO photo lab; take it, and %s raises it anywhere."), *S47Keys::Said(TEXT("camera"))));
		TSharedRef<SWrapBox> Prints = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(P(22), P(24)));
		for (int32 I = 0; I < NShots; ++I) Prints->AddSlot()[Entry(Photos.Num() + I, SNew(SBox).Padding(P(8))[Print(I, 214.f, false)])];
		bRightIsEntries = NShots > 0;
		if (!Photos.Num() && !NShots)
		{
			// NOTEBOOK-R2-20261119 (critic round 2: the album's empty right page): one empty print's frame, pencilled, and where the camera is
			const FString Where = TEXT("[MAP] SARO photo bench");
			RightSlot->SetContent(SNew(SCanvas)
				+ SCanvas::Slot().Position(P2(150, 120)).Size(P2(300, 350))
				[
					Turned(SNew(SBorder).BorderImage(Box(C(0xf7f3e6, 0.35f), C(0x3a3a40, 0.6f), 2.f, 2.f)).Padding(P(22))
						[SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, C(0x3a3a40, 0.45f), 1.5f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
							[SNew(STextBlock).Text(FText::FromString(TEXT("the first one goes here"))).Font(Hand(30)).ColorAndOpacity(C(0x3a3a40, 0.75f)).Justification(ETextJustify::Center).AutoWrapText(true)]], -2.f)
				]
				+ SCanvas::Slot().Position(P2(150, 500)).Size(P2(320, 40))
				[
					SNew(SBox).HAlign(HAlign_Center)[Click(SNew(STextBlock).Text(FText::FromString(Where)).Font(Term(24, 2)).ColorAndOpacity(InkBlue()), [this] { Show(TEXT("map")); })]
				]);
			Read.Add(TEXT("The camera: SARO photo bench."));
		}
		if (NShots) RightSlot->SetContent(Lay((Album && Album->OnDiscard ? Head(TEXT("Your photographs"), FString::Printf(TEXT("%d KEPT"), NShots)) : Head(TEXT("Tonight"), FString::Printf(TEXT("FREE FRAMES · %d"), NShots))), Prints, RightScroll, 146.f, true));
	}
	else if (Tab == TEXT("map") && X.Map && X.Map->bField)
	{
		// Freeform (MAP-20261108): the survey sheet, to scale, with zoom and the player exactly where they are. Laid flat, so a
		// mouse on it means what it points at; taped down, how to work it pencilled under it.
		TSharedRef<SS47FieldMap> Sheet = SNew(SS47FieldMap).View(*X.Map).Width(P(960)).OnNote(X.OnMapNote);
		FieldMap = Sheet;
		TSharedRef<SCanvas> Spread = SNew(SCanvas)
			+ SCanvas::Slot().Position(P2(148, 16)).Size(P2(960, 640))[Shadowed(Sheet, 16.f, FVector2D(0, 8), 0.4f)]
			+ SCanvas::Slot().Position(P2(118, 6)).Size(P2(74, 26))[Tape(70, 20, -32)]
			+ SCanvas::Slot().Position(P2(1066, 6)).Size(P2(74, 26))[Tape(70, 20, 34)]
			+ SCanvas::Slot().Position(P2(118, 632)).Size(P2(74, 26))[Tape(70, 20, 30)]
			+ SCanvas::Slot().Position(P2(1066, 632)).Size(P2(74, 26))[Tape(70, 20, -28)];
		// NOTEBOOK-FIX2-20261118: pencilled in two halves, one on each page, so no word runs under the rings (canvas x ~600..660)
		Spread->AddSlot().Position(P2(170, 668)).Size(P2(420, 44))[SNew(STextBlock).Font(Hand(26)).ColorAndOpacity(InkBlue()).Text_Lambda([]
		{
			return FText::FromString(S47Gamepad::UsingGamepad() ? TEXT("LT / RT zoom   left stick or D-pad move") : TEXT("wheel or + / - zoom   drag or arrows move"));
		})];
		Spread->AddSlot().Position(P2(672, 668)).Size(P2(420, 44))[SNew(STextBlock).Font(Hand(26)).ColorAndOpacity(InkBlue()).Text_Lambda([]
		{
			return FText::FromString(S47Gamepad::UsingGamepad() ? TEXT("A back to me   R3 mark it") : TEXT("Home back to me   X or right click: mark it"));
		})];
		// The index card tucked under the sheet's corner: what the pencil and the ink on it mean (Tom, 8 November: "my marks").
		{
			TSharedRef<SVerticalBox> Card = SNew(SVerticalBox);
			const FLinearColor Lead = C(0x3a3a40);
			// A ruled index card: a red rule under its heading, pale blue ones under each line.
			const auto CardLine = [&Card](const TCHAR* Words, const FLinearColor& Col, float Size, const FLinearColor& Rule)
			{
				Card->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Words)).Font(Hand(Size)).ColorAndOpacity(Col)];
				Card->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, P(3)))[SNew(SBox).HeightOverride(P(1.5f))[SNew(SBorder).BorderImage(Box(Rule))]];
			};
			const FLinearColor BlueRule = C(0x9fb6d3), RedRule = C(0xc0504d);
			CardLine(TEXT("my marks"), InkBlue(), 28, RedRule);
			CardLine(TEXT("x 1    marked it myself"), Lead, 21, BlueRule);
			CardLine(TEXT("(?)    heard of, not found"), Lead, 21, BlueRule);
			CardLine(TEXT("struck out: looked into"), Lead, 21, BlueRule);
			CardLine(TEXT("- - -  bearing from SARO"), Lead, 21, BlueRule);
			CardLine(TEXT("blue ink: work to do"), InkBlue(), 21, BlueRule);
			Spread->AddSlot().Position(P2(-74, 428)).Size(P2(256, 228))[Turned(Shadowed(SNew(SBorder).BorderImage(Box(C(0xf7f3e6))).Padding(FMargin(P(12), P(8)))[Card], 8.f, FVector2D(0, 3), 0.3f), -3.f)];
		}
		SpreadSlot->SetContent(Spread);
		Read = X.MapDescription;
	}
	else if (Tab == TEXT("map") && X.Map)
	{
		// the pencil map across the spread, taped down at its corners, the pencilled line under it
		const TSharedRef<SWidget> Sheet = Shadowed(SNew(SS47AreaMap).View(*X.Map).Width(P(960)), 16.f, FVector2D(0, 8), 0.4f);
		TSharedRef<SCanvas> Spread = SNew(SCanvas)
			+ SCanvas::Slot().Position(P2(148, 16)).Size(P2(960, 640))[Turned(Sheet, -0.4f)]
			+ SCanvas::Slot().Position(P2(118, 6)).Size(P2(74, 26))[Tape(70, 20, -32)]
			+ SCanvas::Slot().Position(P2(1066, 6)).Size(P2(74, 26))[Tape(70, 20, 34)]
			+ SCanvas::Slot().Position(P2(118, 632)).Size(P2(74, 26))[Tape(70, 20, 30)]
			+ SCanvas::Slot().Position(P2(1066, 632)).Size(P2(74, 26))[Tape(70, 20, -28)];
		if (!X.MapNote.IsEmpty()) Spread->AddSlot().Position(P2(170, 668)).Size(P2(920, 44))[Turned(Inked(X.MapNote, 30.f), -0.6f)];
		SpreadSlot->SetContent(Spread);
		Read = X.MapDescription;
	}
	else if (Tab == TEXT("kit") && X.Kit && KitGrouped())
	{
		// Grouped holdings share an aligned name column; readiness is marked at the right margin.
		TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
		FString Group;
		for (int32 I = 0; I < X.Kit->Num(); ++I)
		{
			const FS47KitItem& K = (*X.Kit)[I];
			// NOTEBOOK-R2-20261119 (critic round 2): what needs the player now first, under its own head
			const FString Under = KitNeeds.IsValidIndex(I) && KitNeeds[I] ? FString(TEXT("NEEDS YOU NOW")) : K.Group;
			if (Under != Group)
			{
				Group = Under;
				L->AddSlot().AutoHeight().Padding(0, P(I ? 14 : 2), 0, P(3))[SNew(STextBlock).Text(FText::FromString(Group)).Font(Term(20, 2)).ColorAndOpacity(Ph2Red())];
			}
			L->AddSlot().AutoHeight().Padding(0, 0, 0, P(5))[Entry(I,
				SNew(SBox).Padding(FMargin(P(10), P(5), P(8), P(5)))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f)[Typed(K.Name, bLarge ? 21.f : 18.f, Ink(), 25.f)]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(P(8), 0, 0, 0)
						[
							SNew(STextBlock).Visibility(K.bNow ? EVisibility::Visible : EVisibility::Collapsed)
							.Text(FText::FromString(TEXT("READY"))).Font(Term(18, 1)).ColorAndOpacity(InkBlue())
						]
					]
					+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Visibility(K.State.IsEmpty() && !IsLamp(K) ? EVisibility::Collapsed : EVisibility::Visible)
						.Text(IsLamp(K) ? TAttribute<FText>::CreateLambda([K] { return FText::FromString(LampLine(K)); }) : TAttribute<FText>(FText::FromString(K.State)))
						.Font(Type(bLarge ? 18 : 16)).ColorAndOpacity(DarkInk()).AutoWrapText(true)]
				])];
			Read.Add((KitNeeds.IsValidIndex(I) && KitNeeds[I] ? TEXT("Needs you now. ") : K.bNow ? TEXT("Now. ") : TEXT("")) + K.Name + (K.State.IsEmpty() ? FString() : TEXT(". ") + (IsLamp(K) ? NoPercent(K.State) : K.State)));
		}
		LeftSlot->SetContent(Lay(Head(TEXT("Equipment and supplies"), FString::Printf(TEXT("%d %s"), X.Kit->Num(), X.Kit->Num() == 1 ? TEXT("ITEM") : TEXT("ITEMS"))), L, LeftScroll));
	}
	else if (Tab == TEXT("kit") && X.Kit)
	{
		// the drawings taped to the page, three to a row, the name in the hand under each (.grid .it)
		TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(P(8), P(9))).MinDesiredSlotHeight(P(150));
		for (int32 I = 0; I < X.Kit->Num(); ++I)
		{
			const FS47KitItem& K = (*X.Kit)[I];
			UTexture2D* Pic = KitPicture(K);
			Grid->AddSlot(I % 3, I / 3)
			[
				Entry(I, SNew(SBox).HeightOverride(P(150))
					[
						SNew(SOverlay)
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, P(2), 0, 0)[NbTape(54, 16, -6)]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, P(6))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								Pic ? Drawing(Pic, 120, 100, 5.f) : StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(P(100)).HeightOverride(P(96)).HAlign(HAlign_Center).VAlign(VAlign_Center)
									[SNew(STextBlock).Text(FText::FromString(Initials(K.Name))).Font(Type(34)).ColorAndOpacity(C(0x6d6656, 0.7f))])
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, P(4), 0, 0)
							[
								SNew(STextBlock).Text(FText::FromString(K.Name)).Font(Hand(27)).ColorAndOpacity(InkBlue()).Justification(ETextJustify::Center)
							]
						]
					])
			];
		}
		for (int32 I = X.Kit->Num(); I < 3; ++I) Grid->AddSlot(I, 0)[SNew(SSpacer)];
		LeftSlot->SetContent(Lay(Head(TEXT("Equipment and supplies"), FString::Printf(TEXT("KIT · %d %s"), X.Kit->Num(), X.Kit->Num() == 1 ? TEXT("THING") : TEXT("THINGS"))), Grid, LeftScroll));
	}
	else if (Tab == TEXT("people") && X.People && X.bFreeform)
	{
		// PT-NOTEBOOK-20261109: WHO & WHAT, the minimal one: a pencilled box for each of Caliche's regulars the player has met or missed,
		// who they are and one plain line from what they have told (FS47Townsfolk::Cards). MARGINALIA-20261109: on squared paper, with
		// the player's own scribbles under each (X.Scribbles' PEOPLE), and a box for each one met only there (Dale, Earl, Baca, Ward).
		const auto Follow = [this](const FS47NbScribble& S) -> TFunction<void()>
		{
			if (S.Follow == TEXT("map") || S.Follow == TEXT("board")) return [this] { Show(TEXT("map")); }; // D46-20261110: what pointed at the pinboard points at the map
			return nullptr;
		};
		TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
		TSet<FString> Boxed;
		const auto Pencil = [&](const TSharedRef<SVerticalBox>& Bx, const FString& Name)
		{
			Boxed.Add(Name);
			for (const FS47NbScribble& S : X.Scribbles)
				if (S.Side == TEXT("people") && S.Box == Name) { Bx->AddSlot().AutoHeight().Padding(0, P(4), 0, 0)[ScribbleLine(S, 24.f, Follow(S))]; Read.Add(S.Text); }
		};
		const auto Framed = [&](const TSharedRef<SVerticalBox>& Bx) { return SNew(SBorder).BorderImage(Box(C(0xf7f3e6, 0.55f), C(0x3a3a40, 0.55f), 1.5f, 2.f)).Padding(FMargin(P(14), P(8)))[Bx]; };
		const auto Named = [&](const FString& Name, const FString& Role) -> TSharedRef<SVerticalBox>
		{
			return SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Name)).Font(Hand(32)).ColorAndOpacity(InkBlue())]
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Role.ToUpper())).Font(Term(17, 1)).ColorAndOpacity(Ph2Red()).AutoWrapText(true)];
		};
		for (int32 I = 0; I < X.People->Num(); ++I)
		{
			const FS47PersonCard& Pc = (*X.People)[I];
			TSharedRef<SVerticalBox> Bx = Named(Pc.Name, Pc.Role);
			if (!Pc.Note.IsEmpty()) Bx->AddSlot().AutoHeight().Padding(0, P(4), 0, 0)[Inked(Pc.Note, 26.f, C(0x3a3a40))];
			Read.Add(Pc.Name + TEXT(". ") + Pc.Role + TEXT(". ") + Pc.Note);
			Pencil(Bx, Pc.Name);
			L->AddSlot().AutoHeight().Padding(0, 0, 0, P(12))[Entry(I, Framed(Bx))];
		}
		int32 Extra = 0;
		for (const FS47NbScribble& S : X.Scribbles)
		{
			if (S.Side != TEXT("people") || Boxed.Contains(S.Box)) continue;
			TSharedRef<SVerticalBox> Bx = Named(S.Box, S.Role);
			Read.Add(S.Box + TEXT(". ") + S.Role + TEXT("."));
			Pencil(Bx, S.Box);
			L->AddSlot().AutoHeight().Padding(0, 0, 0, P(12))[Framed(Bx)];
			++Extra;
		}
		const FString None = TEXT("Nobody in town has said much to me yet. The gas station and the Mesa are open late.");
		const int32 N = X.People->Num() + Extra;
		LeftSlot->SetContent(SNew(SOverlay) + SOverlay::Slot()[SNew(SGraphPaper)]
			+ SOverlay::Slot()[Lay(Head(TEXT("Who & what"), FString::Printf(TEXT("PEOPLE · %d"), N)), N ? StaticCastSharedRef<SWidget>(L) : Empty(None), LeftScroll)]);
		if (!N) Read.Add(None);
	}
	else if (Tab == TEXT("people") && X.People)
	{
		// the faces as photographs clipped to the page, the name under each
		TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(P(8), P(10)));
		for (int32 I = 0; I < X.People->Num(); ++I)
		{
			const FS47PersonCard& Pc = (*X.People)[I];
			UTexture2D* Face = Pc.Portrait.IsEmpty() ? nullptr : S47Image::Art(Pc.Portrait);
			const float Fw = 124.f;
			const TSharedRef<SWidget> Frame = Face ? StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(P(Fw)).HeightOverride(P(Fw * 5 / 4))[SNew(SImage).Image(Picture(Face))])
				: StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(P(Fw)).HeightOverride(P(Fw * 5 / 4))
					[SNew(SBorder).BorderImage(Box(C(0xe9e2cf), C(0x3c3228, 0.25f), 1.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Initials(Pc.Name))).Font(Type(34)).ColorAndOpacity(C(0x6d6656))]]);
			Grid->AddSlot(I % 3, I / 3)
			[
				Entry(I, SNew(SBox).Padding(FMargin(P(8), P(8), P(8), P(6)))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(SOverlay)
							+ SOverlay::Slot()[Turned(Shadowed(SNew(SBorder).BorderImage(Box(C(0xf4f1e8))).Padding(P(6))[Frame], 8.f, FVector2D(0, 4), 0.35f), TILT[(I + 2) % 8])]
							+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, P(-8), 0, 0)[NbTape(46, 14, TILT[I % 8] * 3)]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, P(8), 0, 0)
						[
							SNew(STextBlock).Text(FText::FromString(Pc.Name)).Font(Hand(25)).ColorAndOpacity(InkBlue()).Justification(ETextJustify::Center).AutoWrapText(true)
						]
					])
			];
		}
		for (int32 I = X.People->Num(); I < 3; ++I) Grid->AddSlot(I, 0)[SNew(SSpacer)];
		LeftSlot->SetContent(Lay(Head(TEXT("People in the case"), FString::Printf(TEXT("PEOPLE · %d"), X.People->Num())), Grid, LeftScroll));
	}
	else if (Tab == TEXT("controls"))
	{
		// Unreal desktop: the active controls first, with the other supported input on the facing page.
		auto Page = [](const FCtlPage& Pg, TSharedPtr<SScrollBox>& Scroll)
		{
			return SNew(SBox).Padding(FMargin(P(84), P(24), P(30), P(16)))[SAssignNew(Scroll, SScrollBox).Style(S47Game::QuietScroll()).ScrollBarStyle(S47Game::QuietBar(C(0x233a7a, 0.22f))).ScrollBarThickness(FVector2D(P(3), P(3))) + SScrollBox::Slot()[ControlsBlock(Pg)]];
		};
		const bool bPad = S47Gamepad::UsingGamepad();
		LeftSlot->SetContent(Page(Controls(X.bTouch, bPad), LeftScroll));
		RightSlot->SetContent(Page(Controls(false, !bPad), RightScroll));
		KeysShown = S47Keys::Changes();
		PadShown = S47Gamepad::Changes();
	}
	if (!Read.IsEmpty() && UI.IsValid()) Reading = UI->ReadingAction(Read, TEXT("notebook-description"));
	BuildRight();
	ScrollToChosen(false);
}

void SS47Notebook::BuildRight()
{
	using namespace S47Game;
	GNbHandShake = Unease.IsValid() ? Unease->Shake : 0.f; // NOTEBOOK-NOW-20261122 (A16 b)
	if (X.bFreeform) GNbHandShake = FMath::Max(GNbHandShake, S47Body::NotebookShake(S47Body::Shake())); // N-62 (s47.body.Aftershake): and as unsteady as a meeting has left it
	const bool bLarge = UI.IsValid() && UI->bLargeText;
	const int32 I = Chosen();
	TArray<TTuple<FString, FString, TFunction<void()>>> Acts;
	auto Readings = [this](const TArray<FString>& Texts)
	{
		if (Reading.IsValid() && Reading->bActive) Reading->Stop();
		Reading.Reset();
		TArray<FString> T = Texts;
		T.RemoveAll([](const FString& S) { return S.TrimStartAndEnd().IsEmpty(); });
		if (T.Num() && UI.IsValid()) Reading = UI->ReadingAction(T, TEXT("notebook-description"));
	};
	if (IsNow() && NowRows.IsValidIndex(I))
	{
		// PT-NOTEBOOK-20261109: the chosen line: WHAT, WHERE (and the map), WHY in the list's own words, the work item's details and hints,
		// and what the clock allows in red pencil
		const FNowRow& R = NowRows[I];
		const FS47NbNowLine* N = X.Now.IsValidIndex(R.Line) ? &X.Now[R.Line] : nullptr;
		const FS47NbWorkItem* W = ChosenWork();
		const FString Title = N ? N->What : W ? W->Title : R.Done > 0 ? FString(TEXT("Done tonight")) : R.More > 0 ? FString(TEXT("More on the list")) : FString(); // TOM-DONE-20261117
		TSharedRef<SVerticalBox> Pg = SNew(SVerticalBox);
		TArray<FString> Said = { Title };
		auto Row = [&](const TCHAR* Word, const FString& Text, TFunction<void()> Link = nullptr, const TCHAR* LinkWord = nullptr)
		{
			if (Text.TrimStartAndEnd().IsEmpty()) return;
			TSharedRef<SHorizontalBox> H = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, P(2), P(10), 0)[SNew(SBox).MinDesiredWidth(P(74))[SNew(STextBlock).Text(FText::FromString(Word)).Font(Term(20, 2)).ColorAndOpacity(StampRed())]]
				+ SHorizontalBox::Slot().FillWidth(1.f)[Typed(Text, bLarge ? 21.f : 18.f)];
			if (Link) H->AddSlot().AutoWidth().Padding(P(8), P(2), 0, 0)[Click(SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("[%s]"), LinkWord))).Font(Term(20, 2)).ColorAndOpacity(InkBlue()), Link)];
			Pg->AddSlot().AutoHeight().Padding(0, P(10), 0, 0)[H];
			Said.Add(FString(Word) + TEXT(". ") + Text);
		};
		// NOTEBOOK-R2-20261119 (critic round 2: NOW one instruction): the next step is the page's one directive, «DO THIS NOW», larger
		const bool bDirective = N && N->Group == TEXT("next") && !N->bDone;
		if (bDirective)
		{
			Pg->AddSlot().AutoHeight().Padding(0, 0, 0, P(2))[SNew(STextBlock).Text(FText::FromString(TEXT("DO THIS NOW"))).Font(Term(24, 2)).ColorAndOpacity(StampRed())];
			Said.Insert(FString(TEXT("Do this now.")), 0);
		}
		Pg->AddSlot().AutoHeight().Padding(0, 0, 0, P(12))[Typed(Title, bDirective ? (bLarge ? 36.f : 32.f) : (bLarge ? 28.f : 24.f), Ink(), bDirective ? 40.f : 30.f)];
		if (R.More > 0)
		{
			// NOTEBOOK-R2-20261119: the folded line: how many, and that Enter opens them (they stay on the HUD's note as they were)
			const bool bOpen = OpenFolds.Contains(TEXT("more"));
			Row(TEXT("NOTES"), FString::Printf(TEXT("Your own time and the open matters: %d %s, folded so the next step stands alone. %s"), R.More, R.More == 1 ? TEXT("line") : TEXT("lines"),
				bOpen ? TEXT("Open below; Enter folds them away again.") : TEXT("Enter opens them here.")));
			Acts.Add(MakeTuple(FString(TEXT("ENTER")), FString(bOpen ? TEXT("FOLD AWAY") : TEXT("OPEN")), TFunction<void()>([this] { Activate(); })));
		}
		if (N && !N->Tag.IsEmpty()) Row(TEXT("DETAILS"), N->Tag); // TASKS-TEN-20261113 (change 9)
		if (N && !N->When.IsEmpty()) Row(TEXT("WHEN"), N->When);
		FString Where = N ? N->Where : FString();
		// NOTEBOOK-FIX2-20261118: a SARO room's sign alone ("TRACKING") read as a kind of work; said as the place it is
		static const TMap<FString, FString> SaroRooms = { { TEXT("TRACKING"), TEXT("SARO / TRACKING (right PC)") }, { TEXT("OPS"), TEXT("SARO / OPS") },
			{ TEXT("CASE BOARD"), TEXT("SARO / CASE BOARD") }, { TEXT("ARRAY STATUS"), TEXT("SARO / ARRAY STATUS") } };
		if (const FString* Room = SaroRooms.Find(Where.TrimStartAndEnd().ToUpper())) Where = *Room;
		if (W && !W->Location.IsEmpty()) Where = Where.IsEmpty() ? W->Location : Where + TEXT(" / ") + W->Location;
		Row(TEXT("WHERE"), Where, X.Map ? TFunction<void()>([this] { Show(TEXT("map")); }) : TFunction<void()>(), TEXT("MAP"));
		FString Why = N ? N->Why : FString();
		// FIELDNOTEBOOK-ART-20261118 (TIL_CLAUDE.md 1): the next step on a yellow note (post-it.png) when it is staged, not in the notes
		// NOTEBOOK-FIX-20261118: not when it is the chosen line's own step (the red-arrow line on the left and the title here say it already;
		// the line stays on the left, where it is chosen); without the post-it picture NOTES keeps NEXT / as before
		const FString Step = W ? W->NextAction.TrimStartAndEnd() : FString();
		const bool bSameStep = N && !Step.IsEmpty() && ((N->What.TrimStartAndEnd().Len() >= 8 && Step.Contains(N->What.TrimStartAndEnd())) || N->Text.TrimStartAndEnd().Contains(Step));
		const bool bPostIt = Art->PostIt && W && !W->bDone && !Step.IsEmpty() && !bSameStep;
		const bool bNextNote = !(Art->PostIt && bSameStep); // (the post-it picture staged: the same step is not written a third time in NOTES)
		if (W) Why = (Why.IsEmpty() || Why == Title ? FString() : Why + TEXT("\n\n")) + W->Status + (bPostIt || !bNextNote ? FString() : TEXT("\nNEXT / ") + W->NextAction);
		if (N && !N->Fold.IsEmpty())
		{
			// CRIT9: the key as the player has it (the pad's A with a gamepad; the notebook's Enter on the keyboard), never a fixed one.
			const FString Opens = S47Gamepad::UsingGamepad() && !S47Gamepad::Label(TEXT("use")).IsEmpty() ? S47Gamepad::Label(TEXT("use")) : FString(TEXT("Enter"));
			Why = (N->Why.IsEmpty() ? FString() : N->Why + TEXT("\n\n")) + (OpenFolds.Contains(N->Fold) ? FString::Printf(TEXT("Open below. %s folds them away again."), *Opens) : (Opens + (N->Fold == TEXT("cards") ? TEXT(" opens the job cards.") : TEXT(" opens the cases."))));
		}
		Row(TEXT("NOTES"), Why);
		if (W)
		{
			const int32 Level = X.HintLevel ? X.HintLevel(W->Id) : 0;
			for (int32 Hn = 0; Hn < FMath::Min(Level, W->Hints.Num()); ++Hn) Row(TEXT("HINT"), W->Hints[Hn]);
			if (!W->bDone && !W->Hints.IsEmpty() && X.RevealHint && Level < W->Hints.Num()) Acts.Add(MakeTuple(FString(TEXT("F1")), FString(TEXT("REVEAL HINT")), TFunction<void()>([this] { RevealHint(); })));
			if (!W->bDone && W->bCanFollow && X.OnFollow && !W->Id.IsEmpty()) Acts.Add(MakeTuple(FString(TEXT("ENTER")), FString(TEXT("FOLLOW")), TFunction<void()>([this] { Activate(); })));
			if (OnBoard && (W->Id.StartsWith(TEXT("case/")) || W->Id.StartsWith(TEXT("field-plan/")))) Acts.Add(MakeTuple(S47Keys::Label(TEXT("board")), FString(TEXT("BOARD")), TFunction<void()>([this] { TFunction<void()> Fn = OnBoard; Close(); if (Fn) Fn(); })));
		}
		if (N && !N->Fold.IsEmpty()) Acts.Add(MakeTuple(FString(TEXT("ENTER")), FString(OpenFolds.Contains(N->Fold) ? TEXT("FOLD AWAY") : TEXT("OPEN")), TFunction<void()>([this] { Activate(); })));
		// TASKS-TEN-20261113 (change 10): "this is what I am doing": the HUD then shows its next step
		if (N && N->Group == TEXT("met") && X.bEvents) Acts.Add(MakeTuple(FString(TEXT("ENTER")), FString(TEXT("EVENTS")), TFunction<void()>([this] { Activate(); }))); // NOTEBOOK-20261118
		if (N && X.OnPin && !N->bDone && !N->Key.IsEmpty() && N->Group != TEXT("done") && N->Group != TEXT("met")) Acts.Add(MakeTuple(FString(TEXT("F2")), FString(N->bPinned ? TEXT("UNPIN") : TEXT("PIN")), TFunction<void()>([this] { PinChosen(); })));
		if (bPostIt)
		{
			Pg->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(P(4), P(24), 0, P(6))
			[
				Turned(SNew(SBox).WidthOverride(P(bLarge ? 300 : 260)).MinDesiredHeight(P(bLarge ? 200 : 170))
				[
					SNew(SBorder).BorderImage(&Art->PostItB).Padding(FMargin(P(22), P(18), P(22), P(30)))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("NEXT"))).Font(Term(19, 2)).ColorAndOpacity(StampRed())]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, P(4), 0, 0)[SNew(STextBlock).Text(FText::FromString(W->NextAction)).Font(Hand(bLarge ? 32 : 28)).ColorAndOpacity(InkBlue()).AutoWrapText(true)]
					]
				], -1.6f)
			];
			Said.Add(TEXT("NEXT. ") + W->NextAction);
		}
		if (!X.NowClock.IsEmpty())
		{
			Pg->AddSlot().AutoHeight().Padding(0, P(26), 0, 0)[Turned(Inked(X.NowClock, bLarge ? 30.f : 27.f, StampRed()), -1.2f)];
			Said.Add(X.NowClock);
		}
		RightSlot->SetContent(SNew(SBox).Padding(FMargin(P(60), P(48), P(30), P(95)))[SAssignNew(RightScroll, SScrollBox) + SScrollBox::Slot()[Pg]]);
		Readings(Said);
	}
	else if ((Tab == TEXT("tasks") && X.WorkItems.IsValidIndex(I)) || (Tab == TEXT("guide") && X.GuideEntries.IsValidIndex(I)))
	{
		const bool Work = Tab == TEXT("tasks");
		const FString Id = Work ? X.WorkItems[I].Id : X.GuideEntries[I].Id;
		const FString Title = Work ? X.WorkItems[I].Title : X.GuideEntries[I].Title;
		FString Body = Work ? X.WorkItems[I].Status + TEXT("\n\nNEXT / ") + X.WorkItems[I].NextAction : X.GuideEntries[I].Text;
		if (Work)
		{
			const FS47NbWorkItem& W = X.WorkItems[I];
			if (!W.Location.IsEmpty()) Body += TEXT("\n\nWHERE / ") + W.Location;
			const int32 Level = X.HintLevel ? X.HintLevel(Id) : 0;
			for (int32 H = 0; H < FMath::Min(Level, W.Hints.Num()); ++H) Body += TEXT("\n\nHINT / ") + W.Hints[H];
			if (!W.bDone && !W.Hints.IsEmpty() && X.RevealHint && Level < W.Hints.Num()) Acts.Add(MakeTuple(FString(TEXT("F1")), FString(TEXT("REVEAL HINT")), TFunction<void()>([this] { RevealHint(); })));
			if (!W.bDone && W.bCanFollow && X.OnFollow && !Id.IsEmpty()) Acts.Add(MakeTuple(FString(TEXT("ENTER")), FString(TEXT("FOLLOW")), TFunction<void()>([this] { Activate(); })));
		}
		else if (X.MarkRead) Acts.Add(MakeTuple(FString(TEXT("ENTER")), FString(X.EntryRead && X.EntryRead(Id) ? TEXT("READ") : TEXT("MARK READ")), TFunction<void()>([this] { Activate(); })));
		RightSlot->SetContent(SNew(SBox).Padding(FMargin(P(60), P(48), P(30), P(95)))
			[SAssignNew(RightScroll, SScrollBox) + SScrollBox::Slot()[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Inked(Title, bLarge ? 34.f : 30.f)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, P(22), 0, 0)[Typed(Body, bLarge ? 23.f : 19.f)]]]);
		Readings({ Title, Body });
	}
	else if (Tab == TEXT("kit") && X.Kit && X.Kit->IsValidIndex(I))
	{
		// .big, .rt, .desc: the drawing large, its name, its state, the first of its note in the hand and the
		// rest typed on the lines; what can be done with it at the foot
		const FS47KitItem& K = (*X.Kit)[I];
		bool bIcon = false;
		UTexture2D* Pic = KitPicture(K, &bIcon);
		FString Lead, Rest;
		SplitNote(KitNote(K), Lead, Rest);
		if (IsLamp(K) && Art->Lamp())
		{
			// FIELDNOTEBOOK-ART-20261118 (DESIGN.md, Konsepter/kit.png): the flashlight drawn large (lommelykt.png), its name, where it is,
			// its switch and its battery as the game has them while the page is open, the note's first sentence in the hand and the
			// rest typed under the drawing
			auto Field = [](const TCHAR* Word, const TAttribute<FText>& Value, const TAttribute<EVisibility>& Shown = EVisibility::Visible)
			{
				return SNew(SHorizontalBox).Visibility(Shown)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).MinDesiredWidth(P(118))[SNew(STextBlock).Text(FText::FromString(Word)).Font(Term(20, 2)).ColorAndOpacity(StampRed())]]
					+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(STextBlock).Text(Value).Font(Term(22, 2)).ColorAndOpacity(Ink())];
			};
			const FS47KitItem Lamp = K;
			TSharedRef<SVerticalBox> Rt = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, P(8))[SNew(STextBlock).Text(FText::FromString(K.Name)).Font(Type(30)).ColorAndOpacity(Ink()).ShadowOffset(FVector2D(P(0.8f), 0)).ShadowColorAndOpacity(Ink())];
			if (!K.Group.IsEmpty()) Rt->AddSlot().AutoHeight()[Field(TEXT("LOCATION"), FText::FromString(K.bNow ? K.Group + TEXT(" · READY") : K.Group))];
			Rt->AddSlot().AutoHeight()[Field(TEXT("STATE"), TAttribute<FText>::CreateLambda([Lamp]
			{
				FLampNow L;
				if (!LampNow(L)) { FString Word, Tail; return FText::FromString((Lamp.State.Split(TEXT(" / "), &Word, &Tail) ? Word : Lamp.State).ToUpper()); }
				return FText::FromString(L.bOn ? TEXT("ON") : L.bCharging ? TEXT("CHARGING") : TEXT("OFF"));
			}))];
			Rt->AddSlot().AutoHeight()[Field(TEXT("BATTERY"), TAttribute<FText>::CreateLambda([] { FLampNow L; return FText::FromString(LampNow(L) ? FString(BatteryWord(L.Pct)).ToUpper() : FString()); }),
				TAttribute<EVisibility>::CreateLambda([] { FLampNow L; return LampNow(L) && L.bBattery ? EVisibility::Visible : EVisibility::Collapsed; }))];
			Rt->AddSlot().AutoHeight().Padding(0, P(10), 0, 0)[SNew(STextBlock).Text(FText::FromString(Lead)).Font(Hand(28)).ColorAndOpacity(InkBlue()).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(28), 30))];
			RightSlot->SetContent(SNew(SCanvas)
				+ SCanvas::Slot().Position(P2(60, 50)).Size(P2(520, 230))[Rt]
				+ SCanvas::Slot().Position(P2(60, 282)).Size(P2(520, 206))[SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[Drawing(Art->Lamp(), 470, 196, 8.f, 0.3f)]]
				+ SCanvas::Slot().Position(P2(60, 494)).Size(P2(516, 158))[SNew(SScrollBox).Style(QuietScroll()).ScrollBarStyle(QuietBar(C(0x273653, 0.52f))) + SScrollBox::Slot()[Typed(Rest)]]);
		}
		else
		{
			// NOTEBOOK-FIX3-20261118 (Konsepter/kit.png): the drawing large across the page (contain in 500 x 270, aspect kept) under the
			// name, state and the note's first line; the rest of the note typed under the drawing. Was a 240 box with the name pushed right.
			const float DrawW = 500.f, DrawH = 270.f;
			float Dw = DrawH;
			if (Pic) { const float Iw = float(Pic->GetSizeX()), Ih = float(FMath::Max(1, Pic->GetSizeY())); Dw = Iw * FMath::Min(DrawW / Iw, DrawH / Ih); }
			TSharedRef<SOverlay> Large = SNew(SOverlay) + SOverlay::Slot()[Drawing(Pic, DrawW, DrawH, 10.f, 0.38f)];
			if (!K.Tag.IsEmpty() && Pic && !bIcon)
			{
				// the keys' leather tag is blank in the drawing; the page writes SERVICE on it (placed as on the 240 drawing, scaled)
				const float Ts = Dw / 240.f;
				Large->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(P(0.8f * Dw - 36 * Ts), P(0.62f * Dw - 14 * Ts), 0, 0)
				[
					Turned(SNew(STextBlock).Text(FText::FromString(K.Tag)).Font(Type(Dw * 0.095f)).ColorAndOpacity(FLinearColor::FromSRGBColor(FColor(52, 26, 10)) * FLinearColor(1, 1, 1, 0.78f)), 58.f)
				];
			}
			TSharedRef<SVerticalBox> Rt = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(K.Name)).Font(Type(30)).ColorAndOpacity(Ink()).AutoWrapText(true).ShadowOffset(FVector2D(P(0.8f), 0)).ShadowColorAndOpacity(Ink())];
			if (!K.State.IsEmpty() || IsLamp(K))
				Rt->AddSlot().AutoHeight().Padding(0, P(6), 0, 0)[SNew(STextBlock).Text(IsLamp(K) ? TAttribute<FText>::CreateLambda([K] { return FText::FromString(LampLine(K).ToUpper()); }) : TAttribute<FText>(FText::FromString(K.State.ToUpper())))
					.Font(Term(22, 2)).ColorAndOpacity(StampRed()).AutoWrapText(true)];
			// INVENTORY-VIEW-20261114: where it is kept, and whether it can be used now (Freeform)
			if (!K.Group.IsEmpty()) Rt->AddSlot().AutoHeight().Padding(0, P(4), 0, 0)[SNew(STextBlock).Text(FText::FromString(K.bNow ? K.Group + TEXT(" · READY") : K.Group)).Font(Term(17, 2)).ColorAndOpacity(Ph2Red())];
			Rt->AddSlot().AutoHeight().Padding(0, P(10), 0, 0)[SNew(STextBlock).Text(FText::FromString(Lead)).Font(Hand(30)).ColorAndOpacity(InkBlue()).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(30), 31))];
			if (Pic) Rt->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, P(14), 0, P(8))[Large];
			Rt->AddSlot().FillHeight(1.f).Padding(0, P(6), 0, 0)[SNew(SScrollBox).Style(QuietScroll()).ScrollBarStyle(QuietBar(C(0x273653, 0.52f))) + SScrollBox::Slot()[Typed(Rest)]];
			RightSlot->SetContent(SNew(SCanvas) + SCanvas::Slot().Position(P2(60, 50)).Size(P2(520, 602))[Rt]);
		}
		Readings({ K.Name, IsLamp(K) ? LampLine(K) : K.State, KitNote(K) });
		// (the kit's own keys, as they work in play: the notebook closes and the key is pressed)
		if (K.Art == TEXT("camera")) Acts.Add({ S47Keys::Label(TEXT("camera")), TEXT("RAISE"), [this] { Press(S47Keys::Key(TEXT("camera"), 0)); } });
		// (the switch as it is now: Freeform's line is «On / 80%», so the word, not the whole line)
		FLampNow LampIs;
		const bool bLit = LampNow(LampIs) ? LampIs.bOn : K.State.StartsWith(TEXT("On"));
		if (K.Art == TEXT("flashlight")) Acts.Add({ S47Keys::Label(TEXT("light")), bLit ? TEXT("SWITCH OFF") : TEXT("SWITCH ON"), [this] { Press(S47Keys::Key(TEXT("light"), 0)); } });
		if (K.Art == TEXT("papers")) Acts.Add({ TEXT("ENTER"), TEXT("PAPERS"), [this] { Show(TEXT("papers")); } });
	}
	else if (Tab == TEXT("people") && X.bFreeform)
	{
		// MARGINALIA-20261109: THEM, on the facing page of squared paper: a box for each thing out there the player has a name for (only
		// their own names, never what it is), the scribbles under it as they grew, the wrong guesses struck through.
		const auto Follow = [this](const FS47NbScribble& S) -> TFunction<void()>
		{
			if (S.Follow == TEXT("map") || S.Follow == TEXT("board")) return [this] { Show(TEXT("map")); }; // D46-20261110: what pointed at the pinboard points at the map
			return nullptr;
		};
		TArray<FString> Boxes, Said;
		for (const FS47NbScribble& S : X.Scribbles) if (S.Side == TEXT("them")) Boxes.AddUnique(S.Box);
		TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
		// EVIDENCE-DOSSIER-20261113: first the files of the unknown, one for each thing the player has logged evidence of, numbered in the
		// order they were first logged (S47Dossier): six boxes and a stage each, to be read at a glance, out in the field as anywhere.
		for (const FS47NbUnknown& UnknownOne : X.Unknowns) L->AddSlot().AutoHeight().Padding(0, 0, 0, P(12))[UnknownFileBox(UnknownOne, Said)];
		for (const FS47NbUnknownPair& UnknownTwo : X.UnknownPairs) L->AddSlot().AutoHeight().Padding(0, 0, 0, P(12))[UnknownPairBox(UnknownTwo, Said)]; // slice 2
		// NOTEBOOK-20261118: WHAT, from the player's own records: the kinds of close encounter they are classified as (CE-1 to CE-5, only
		// those met), then the places where something was seen or heard; the player's own boxes for them follow
		const auto WhatHead = [&](const TCHAR* Word) { L->AddSlot().AutoHeight().Padding(0, P(2), 0, P(4))[SNew(STextBlock).Text(FText::FromString(Word)).Font(Term(19, 2)).ColorAndOpacity(Ph2Red())]; Said.Add(Word); };
		bool bKindsHead = false, bPlacesHead = false;
		WhatShown = 0;
		for (const FS47NbWhat& Wt : X.What)
		{
			if (Wt.Section == TEXT("kinds"))
			{
				if (!bKindsHead) { WhatHead(TEXT("KINDS ON MY RECORDS")); bKindsHead = true; }
				TSharedRef<SVerticalBox> Bx = SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, P(10), 0)[SNew(STextBlock).Text(FText::FromString(Wt.Name)).Font(Hand(30)).ColorAndOpacity(InkBlue())]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom).Padding(0, 0, 0, P(4))[SNew(STextBlock).Text(FText::FromString(Wt.Note.ToUpper())).Font(Term(16, 1)).ColorAndOpacity(StampRed()).AutoWrapText(true)]
					];
				if (!Wt.Line.IsEmpty()) Bx->AddSlot().AutoHeight().Padding(0, P(2), 0, 0)[Inked(Wt.Line, 23.f, C(0x3a3a40))];
				L->AddSlot().AutoHeight().Padding(0, 0, 0, P(10))[SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, C(0x3a3a40, 0.45f), 1.2f, 2.f)).Padding(FMargin(P(12), P(6)))[Bx]];
				Said.Add(Wt.Name + TEXT(". ") + Wt.Note + (Wt.Line.IsEmpty() ? FString() : TEXT(" ") + Wt.Line));
				++WhatShown;
			}
		}
		for (const FS47NbWhat& Wt : X.What)
		{
			if (Wt.Section != TEXT("places")) continue;
			if (!bPlacesHead) { WhatHead(TEXT("WHERE THINGS HAPPENED")); bPlacesHead = true; }
			L->AddSlot().AutoHeight().Padding(P(4), 0, 0, P(4))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Inked(Wt.Name, 25.f, InkBlue())]
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Wt.Note.ToUpper())).Font(Term(16, 1)).ColorAndOpacity(StampRed()).AutoWrapText(true)]
			];
			Said.Add(Wt.Name + TEXT(". ") + Wt.Note);
			++WhatShown;
		}
		if (bPlacesHead) L->AddSlot().AutoHeight().Padding(0, 0, 0, P(10))[SNew(SSpacer)];
		const bool bAnyOfThem = Boxes.Num() > 0 || X.Unknowns.Num() > 0 || X.What.Num() > 0;
		for (const FString& Name : Boxes)
		{
			TSharedRef<SVerticalBox> Bx = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Name)).Font(Hand(30)).ColorAndOpacity(InkBlue()).AutoWrapText(true)];
			Said.Add(Name);
			for (const FS47NbScribble& S : X.Scribbles)
				if (S.Side == TEXT("them") && S.Box == Name) { Bx->AddSlot().AutoHeight().Padding(0, P(4), 0, 0)[ScribbleLine(S, 24.f, Follow(S))]; Said.Add(S.Text); }
			L->AddSlot().AutoHeight().Padding(0, 0, 0, P(12))[SNew(SBorder).BorderImage(Box(FLinearColor::Transparent, C(0x3a3a40, 0.45f), 1.2f, 2.f)).Padding(FMargin(P(12), P(6)))[Bx]];
		}
		const FString None = TEXT("Nothing out there I could put a name to so far."); // D45-20261110: no one-word sentence
		RightSlot->SetContent(SNew(SOverlay) + SOverlay::Slot()[SNew(SGraphPaper)]
			+ SOverlay::Slot()
			[
				SNew(SCanvas)
				+ SCanvas::Slot().Position(P2(60, 40)).Size(P2(506, 100))[Head(TEXT("Them"), X.Unknowns.Num() ? FString::Printf(TEXT("THEM · %d · ON FILE · %d"), Boxes.Num(), X.Unknowns.Num()) : FString::Printf(TEXT("THEM · %d"), Boxes.Num()))]
				+ SCanvas::Slot().Position(P2(46, 146)).Size(P2(536, 734 - 146 - 92))
				[
					SAssignNew(RightScroll, SScrollBox).Style(S47Game::QuietScroll()).ScrollBarStyle(S47Game::QuietBar(C(0x233a7a, 0.22f))).ScrollBarThickness(FVector2D(P(3), P(3)))
					+ SScrollBox::Slot().Padding(FMargin(P(14), 0, P(16), P(10)))[bAnyOfThem ? StaticCastSharedRef<SWidget>(L) : Empty(None)]
				]
			]);
		Readings(bAnyOfThem ? Said : TArray<FString>{ None });
	}
	else if (Tab == TEXT("people") && X.People && X.People->IsValidIndex(I))
	{
		// the face large, clipped to the page; the name, the role, and the note in the hand on the lines
		const FS47PersonCard& Pc = (*X.People)[I];
		UTexture2D* Face = Pc.Portrait.IsEmpty() ? nullptr : S47Image::Art(Pc.Portrait);
		const float Fw = 200.f;
		const TSharedRef<SWidget> Frame = Face ? StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(P(Fw)).HeightOverride(P(Fw * 5 / 4))[SNew(SImage).Image(Picture(Face))])
			: StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(P(Fw)).HeightOverride(P(Fw * 5 / 4))
				[SNew(SBorder).BorderImage(Box(C(0xe9e2cf), C(0x3c3228, 0.25f), 1.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Initials(Pc.Name))).Font(Type(54)).ColorAndOpacity(C(0x6d6656))]]);
		RightSlot->SetContent(SNew(SCanvas)
			+ SCanvas::Slot().Position(P2(60, 44)).Size(P2(Fw + 20, Fw * 5 / 4 + 20))
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[Turned(Shadowed(SNew(SBorder).BorderImage(Box(C(0xf4f1e8))).Padding(P(10))[Frame], 14.f, FVector2D(0, 8), 0.4f), 1.6f)]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, P(-10), 0, 0)[NbTape(70, 20, -4)]
			]
			+ SCanvas::Slot().Position(P2(310, 58)).Size(P2(270, 260))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Pc.Name)).Font(Type(30)).ColorAndOpacity(Ink()).AutoWrapText(true).ShadowOffset(FVector2D(P(0.8f), 0)).ShadowColorAndOpacity(Ink())]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, P(6), 0, 0)[SNew(STextBlock).Text(FText::FromString(Pc.Role.ToUpper())).Font(Term(22, 2)).ColorAndOpacity(StampRed()).AutoWrapText(true)]
			]
			+ SCanvas::Slot().Position(P2(60, 364)).Size(P2(516, 300))[Inked(Pc.Note, 32.f)]);
		Readings({ Pc.Name, Pc.Role, Pc.Note });
	}
	else if ((Tab == TEXT("findings") && Findings.IsValidIndex(I)) || (Tab == TEXT("papers") && Papers.IsValidIndex(I)))
	{
		// the chosen paper: what it is, its title, and the paper itself, as far as the page shows it
		const bool bFinding = Tab == TEXT("findings");
		const FS47Doc& D = bFinding ? Findings[I] : Papers[I];
		const bool bHand = D.Kind == TEXT("hand"), bPrint = D.Kind == TEXT("printout");
		const FString Kind = KindWord(D, X.bFreeform).ToUpper();
		const FString Line = (bFinding ? (D.Kind == TEXT("fieldnote") ? FString(TEXT("OBSERVATION · ")) : FString(TEXT("INTERPRETATION · "))) : FString()) + Kind + (D.Stamp.IsEmpty() ? FString() : TEXT(" · ") + D.Stamp);
		UTexture2D* Image = Picture(D.Image);
		TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
		TArray<FString> PageLines;
		ShownPage(D, X.bFreeform).ParseIntoArray(PageLines, TEXT("\n"), false);
		const FSlateFontInfo Font = bHand ? Hand(bLarge ? 30 : 26) : bPrint ? Term(bLarge ? 22 : 18) : Type(bLarge ? 20 : 17);
		for (const FString& L : PageLines)
		{
			const bool bPencil = L.StartsWith(TEXT("~ "));
			Lines->AddSlot().AutoHeight()
			[
				SNew(STextBlock).Text(FText::FromString(bPencil ? L.Mid(2) : (L.IsEmpty() ? TEXT(" ") : L))).Font(bPencil ? Hand(22) : Font)
				.ColorAndOpacity(bPencil ? C(0x4a4a52) : bHand ? InkBlue() : Ink()).AutoWrapText(true)
			];
		}
		if (bFinding && !X.bFreeform) { Lines->AddSlot().AutoHeight().Padding(0, P(12), 0, 0)[Typed((D.Id.StartsWith(TEXT("freeform-")) ? FString() : TEXT("SOURCE / ") + D.Id + TEXT("\n")) + (D.Kind == TEXT("fieldnote") ? TEXT("OPEN QUESTION / What does an independent record support or contradict?") : TEXT("INTERPRETATION / This is the retained comparison, not a new notebook conclusion.")), 13)]; }
		// KNOWLEDGE-PIC-20261201 (Tom, PLAY-1126-12; s47.ui.KnowledgePic): under a field record's text the best print taken of its subject, else the pencil
		// sketch its unknown's file holds, else nothing. The record's text and the print are on the sheet together (the sheet scrolls).
		if (bFinding && X.bFreeform && X.KnowledgePic && !Image && D.Kind == TEXT("fieldnote"))
		{
			int32 SketchShape = 0;
			const FString PrintUrl = X.KnowledgePic(D.Id, SketchShape);
			if (UTexture2D* Print = Picture(PrintUrl))
				Lines->AddSlot().AutoHeight().Padding(0, P(12), 0, 0)[SNew(SBox).HeightOverride(P(230))[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(Picture(Print))]]];
			else if (SketchShape > 0)
				Lines->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, P(12), 0, 0)[SNew(SBox).WidthOverride(P(150)).HeightOverride(P(150))[SNew(SS47NbSketch).Kind(0).Shape(SketchShape)]];
		}
		if (Image && D.Kind == TEXT("map")) { Lines->ClearChildren(); Lines->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(P(300))[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(Picture(Image))]]]; }
		// FIELDNOTEBOOK-ART-20261118 (DESIGN.md, TIL_CLAUDE.md 3): the original on a taped evidence sheet (bevisark.png), a handwritten one on a
		// torn notepad leaf (notatark.png); the papers of DOCUMENTS held by a clip (binders.png). The sheet is as long as the document up to
		// 1.3 times its drawn height, the tape stays at its top and the text scrolls inside it. Without the pictures the paper as before.
		const bool bLeaf = bHand && Art->Note, bEvidence = !bLeaf && Art->Evidence;
		if (bLeaf || bEvidence)
		{
			// NOTEBOOK-FIX2-20261118: a title that is only the first line cut short ("...") is not said twice
			const FString Shown = ShownTitle(D, X.bFreeform);
			const bool bTidyT = CVarKnowledgeTidy.GetValueOnGameThread() != 0;
			FString Stem = Shown.TrimStartAndEnd();
			Stem.RemoveFromEnd(TEXT("...")); Stem.RemoveFromEnd(TEXT("\u2026")); Stem.TrimEndInline();
			const bool bRepeat = bTidyT ? (PageLines.Num() && TitleRepeatsText(Shown, PageLines[0]))
				: (Stem.Len() >= 12 && PageLines.Num() && PageLines[0].TrimStart().StartsWith(Stem));
			const TSharedRef<SWidget> Inside = SAssignNew(RightScroll, SScrollBox).Style(QuietScroll()).ScrollBarStyle(QuietBar(C(0x273653, 0.8f))).ScrollBarThickness(P2(6, 6))
				+ SScrollBox::Slot().Padding(0, 0, P(10), P(8))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Line)).Font(Term(18, 1)).ColorAndOpacity(StampRed()).AutoWrapText(true)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, P(6), 0, P(bRepeat ? 6 : 16))[SNew(STextBlock).Visibility(bRepeat ? EVisibility::Collapsed : EVisibility::Visible).Text(FText::FromString(Shown))
						.Font(bHand ? Hand(36) : Type(bLarge ? 26 : 22)).ColorAndOpacity(bHand ? InkBlue() : Ink()).AutoWrapText(true)]
					+ SVerticalBox::Slot().AutoHeight()[Lines]
				];
			const TSharedRef<SWidget> Original = bEvidence
				// NOTEBOOK-FIX-20261118: the sheet grows to 1.3 times its drawn height at most (up to the page's 596), the rest scrolls inside
				// NOTEBOOK-R2-20261119 (critic round 2: the body clipped at the page's foot): the sheet grows with the paper to the whole page (596),
				// only then it scrolls inside, with a darker bar and «MORE BELOW» while there is more
				? StaticCastSharedRef<SWidget>(SNew(SBox).MinDesiredHeight(P(250)).MaxDesiredHeight(P(596))
					[SNew(SBorder).BorderImage(&Art->EvidenceB).Padding(FMargin(P(48), P(74), P(40), P(30)))
						[SNew(SOverlay) + SOverlay::Slot()[Inside] + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, P(12), 0)[MoreCue(RightScroll)]]]) // NOTEBOOK-FIX2-20261118: off the sheet's edge, under its tape
				: StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(P(400)).HeightOverride(P(593))
					[SNew(SBorder).BorderImage(&Art->NoteB).Padding(FMargin(P(46), P(58), P(22), P(22)))[Inside]]);
			TSharedRef<SOverlay> Held = SNew(SOverlay) + SOverlay::Slot()[Original];
			if (!bFinding && Art->Clip)
				Held->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(P(bEvidence ? 92 : 70), P(-18), 0, 0)
					[Turned(SNew(SBox).WidthOverride(P(24)).HeightOverride(P(24.f * float(Art->ClipB.ImageSize.Y / FMath::Max(1.0, Art->ClipB.ImageSize.X))))[SNew(SImage).Image(&Art->ClipB)], -6.f)];
			RightSlot->SetContent(SNew(SBox).Padding(FMargin(P(56), P(42), P(36), P(96))).HAlign(bLeaf ? HAlign_Center : HAlign_Fill).VAlign(VAlign_Top)[Held]);
		}
		else
		{
			const bool PlainRepeat = CVarKnowledgeTidy.GetValueOnGameThread() != 0 && PageLines.Num() && TitleRepeatsText(ShownTitle(D, X.bFreeform), PageLines[0]);
			const TSharedRef<SWidget> Sheet = Shadowed(SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SS47GameSheet).Color(bPrint ? C(0xeef0e4) : C(0xf3ecdb)).bTorn(bHand)]
				+ SOverlay::Slot().Padding(FMargin(P(24), P(20), P(20), P(20)))[Lines],
				10.f, FVector2D(0, 5), 0.22f);
			RightSlot->SetContent(SNew(SBox).Padding(FMargin(P(60), P(46), P(36), P(96)))
			[
				SAssignNew(RightScroll, SScrollBox).Style(QuietScroll()).ScrollBarStyle(QuietBar(C(0x273653, 0.52f))).ScrollBarThickness(P2(5, 5))
				+ SScrollBox::Slot().Padding(0, 0, P(12), P(12))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Line)).Font(Term(18, 1)).ColorAndOpacity(StampRed()).AutoWrapText(true)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, P(PlainRepeat ? 0 : 8), 0, P(PlainRepeat ? 8 : 22))[SNew(STextBlock).Visibility(PlainRepeat ? EVisibility::Collapsed : EVisibility::Visible).Text(FText::FromString(ShownTitle(D, X.bFreeform)))
						.Font(bHand ? Hand(38) : Type(bLarge ? 28 : 24)).ColorAndOpacity(bHand ? InkBlue() : Ink()).AutoWrapText(true)]
					+ SVerticalBox::Slot().AutoHeight()[Sheet]
				]
			]);
		}
		Acts.Add({ TEXT("ENTER"), X.EntryRead && X.EntryRead(D.Id) ? TEXT("OPEN ORIGINAL") : TEXT("READ ORIGINAL"), [this] { Activate(); } });
		if (bFinding && OnBoard) Acts.Add({ S47Keys::Label(TEXT("board")), TEXT("BOARD"), [this] { TFunction<void()> Fn = OnBoard; Close(); if (Fn) Fn(); } });
	}
	else if (Tab == TEXT("events") && X.bEvents)
	{
		// NOTEBOOK-R2-20261119 (critic round 2): + LOG opens the form; in it, CHOOSE and RECORD, and Backspace back to the log
		if (!bEvForm) Acts.Add({ TEXT("ENTER"), TEXT("+ LOG"), [this] { Activate(); } });
		else
		{
			Acts.Add({ TEXT("ENTER"), I >= X.EventKinds.Num() + X.EventPhrases.Num() ? TEXT("RECORD") : TEXT("CHOOSE"), [this] { Activate(); } });
			Acts.Add({ TEXT("BKSP"), TEXT("BACK TO LOG"), [this] { bEvForm = false; Build(); } });
		}
	}
	else if (Tab == TEXT("photos"))
	{
		if (Count()) Acts.Add({ TEXT("ENTER"), TEXT("LOOK CLOSER"), [this] { Activate(); } });
		if (!OnBoard && Album && Album->OnPosters && Album->HasPosters && Album->HasPosters())
			Acts.Add({ TEXT("CLICK"), TEXT("YOUR POSTERS"), [Posters = Album->OnPosters] { if (Posters) Posters(); } });
	}
	else if (Tab == TEXT("findings") && OnBoard) Acts.Add({ S47Keys::Label(TEXT("board")), TEXT("BOARD"), [this] { TFunction<void()> Fn = OnBoard; Close(); if (Fn) Fn(); } });
	UseSlot->SetContent(UseRow(Acts));
}

void SS47Notebook::Choose(int32 I)
{
	const int32 N = Count();
	if (!N) return;
	I = FMath::Clamp(I, 0, N - 1);
	if (I == Chosen()) return;
	// (another entry: what was being read of the last one stops)
	if (UI.IsValid()) UI->StopSpeech();
	Sel.FindOrAdd(Tab) = I;
	// NOTEBOOK-R2-20261119 (critic round 2: «new since last look»): a paper or a finding chosen is read (its whole text is on the right
	// page now), in the read marks the game already saves (X.MarkRead); opening the notebook alone still marks nothing
	if (X.MarkRead && X.EntryRead)
	{
		const FS47Doc* D = Tab == TEXT("findings") && Findings.IsValidIndex(I) ? &Findings[I] : Tab == TEXT("papers") && Papers.IsValidIndex(I) ? &Papers[I] : nullptr;
		if (D && !X.EntryRead(D->Id)) X.MarkRead(D->Id);
	}
	BuildRight();
	ScrollToChosen(true);
}

void SS47Notebook::ScrollToChosen(bool bAnimate)
{
	const int32 I = Chosen();
	if (!Entries.IsValidIndex(I) || !Entries[I]) return;
	const bool bRight = bRightIsEntries && I >= (Tab == TEXT("events") ? 0 : Photos.Num());
	const TSharedPtr<SScrollBox>& Scroll = bRight ? RightScroll : LeftScroll;
	if (Scroll) Scroll->ScrollDescendantIntoView(Entries[I], bAnimate, EDescendantScrollDestination::IntoView, S47Game::P(8));
}

void SS47Notebook::Activate()
{
	const int32 I = Chosen();
	if (IsNow())
	{
		// NOW: a fold opens or closes; a line with a work item follows it, as the work item does
		if (!NowRows.IsValidIndex(I)) return;
		const FNowRow R = NowRows[I];
		if (R.Done > 0) { Section(1); return; } // TOM-DONE-20261117: the count opens the history (the night's done lines in full)
		if (R.More > 0)
		{
			// NOTEBOOK-R2-20261119: «+N more» opens YOUR OWN TIME and the OPEN MATTERS under it, and folds them away again
			if (OpenFolds.Contains(TEXT("more"))) OpenFolds.Remove(TEXT("more")); else OpenFolds.Add(TEXT("more"));
			FilterNow(); Sel.FindOrAdd(TEXT("tasks")) = I; Build(); return;
		}
		if (X.Now.IsValidIndex(R.Line) && !X.Now[R.Line].Fold.IsEmpty())
		{
			const FString Fold = X.Now[R.Line].Fold;
			if (OpenFolds.Contains(Fold)) OpenFolds.Remove(Fold); else OpenFolds.Add(Fold);
			FilterNow(); Sel.FindOrAdd(TEXT("tasks")) = I; Build(); return;
		}
		// NOTEBOOK-20261118: a line of what was met tonight opens the EVENTS page, where it stands with the rest
		if (X.Now.IsValidIndex(R.Line) && X.Now[R.Line].Group == TEXT("met")) { if (X.bEvents) Show(TEXT("events")); return; }
		const FS47NbWorkItem* W = ChosenWork();
		if (W && X.OnFollow && W->bCanFollow && !W->bDone) { auto Fn = X.OnFollow; const FString Id = W->Id; Close(); Fn(Id); return; }
		// TASKS-TEN-20261113 (change 10): a row with nothing to follow or fold is pinned with Enter too
		PinChosen();
		return;
	}
	if (Tab == TEXT("events") && X.bEvents)
	{
		// D48-20261110 (D46-19): a kind, a note, then the line that writes it down (place: where the player stands, time: now)
		const int32 NK = X.EventKinds.Num(), NP = X.EventPhrases.Num();
		// NOTEBOOK-R2-20261119 (critic round 2): the log first; Enter (+ LOG) opens the form on the right page, on its first type
		if (!bEvForm) { bEvForm = true; EvDone.Empty(); Sel.FindOrAdd(TEXT("events")) = 0; Build(); return; }
		const float LogScroll = LeftScroll ? LeftScroll->GetScrollOffset() : 0.f;
		const float FormScroll = RightScroll ? RightScroll->GetScrollOffset() : 0.f;
		bool bRecorded = false;
		if (I < NK) { EvKind = I; EvDone.Empty(); }
		else if (I < NK + NP) { EvPhrase = I - NK; EvDone.Empty(); }
		else if (EvKind == INDEX_NONE || EvPhrase == INDEX_NONE) EvDone = TEXT("Pick what it was and a note first.");
		else if (X.OnLogEvent && X.OnLogEvent(EvKind, EvPhrase))
		{
			bRecorded = true;
			EvDone = TEXT("Observation recorded.");
			EvKind = EvPhrase = INDEX_NONE;
			if (X.GetEvents) X.Events = X.GetEvents();
			bEvForm = false; // NOTEBOOK-R2-20261119: back to the log, with the new line on it
		}
		else EvDone = TEXT("That is already on the page.");
		Build();
		if (LeftScroll && !bRecorded) LeftScroll->SetScrollOffset(LogScroll);
		if (RightScroll && !bRecorded) RightScroll->SetScrollOffset(FormScroll);
		return;
	}
	if (Tab == TEXT("tasks") && X.WorkItems.IsValidIndex(I)) { if (X.OnFollow && X.WorkItems[I].bCanFollow && !X.WorkItems[I].bDone) { auto Fn = X.OnFollow; const FString Id = X.WorkItems[I].Id; Close(); Fn(Id); } return; }
	if (Tab == TEXT("guide") && X.GuideEntries.IsValidIndex(I))
	{
		if (X.MarkRead) X.MarkRead(X.GuideEntries[I].Id);
		// (TASKS-TEN-20261113, change 5: the field guide has no "Tonight's list" of its own any more; NOW is the list)
		Build(); return;
	}

	if ((Tab == TEXT("findings") && Findings.IsValidIndex(I)) || (Tab == TEXT("papers") && Papers.IsValidIndex(I)))
	{
		// (as a click on it did: the paper opens over the game, game.openDoc)
		const FS47Doc D = Tab == TEXT("findings") ? Findings[I] : Papers[I];
		if (X.MarkRead) X.MarkRead(D.Id);
		if (OnDoc) OnDoc(D);
		return;
	}
	if (Tab == TEXT("photos"))
	{
		if (Photos.IsValidIndex(I)) { const FS47Doc D = Photos[I]; if (OnDoc) OnDoc(D); }
		else if (Album && Album->Shots.IsValidIndex(I - Photos.Num())) ShowBig(I - Photos.Num());
		return;
	}
	if (Tab == TEXT("kit") && X.Kit && X.Kit->IsValidIndex(I))
	{
		const FString What = (*X.Kit)[I].Art;
		if (What == TEXT("papers")) Show(TEXT("papers"));
		else if (What == TEXT("camera")) Press(S47Keys::Key(TEXT("camera"), 0));
		else if (What == TEXT("flashlight")) Press(S47Keys::Key(TEXT("light"), 0));
	}
}

FString SS47Notebook::MainTab() const
{
	if (Tab == TEXT("notes") || Tab == TEXT("people") || Tab == TEXT("events") || Tab == TEXT("talks")) return TEXT("findings");
	if (Tab == TEXT("controls")) return TEXT("guide");
	return Tab;
}

void SS47Notebook::FilterDocuments(const FString& Query)
{
	PaperQuery = Query.TrimStartAndEnd(); Papers.Reset();
	TArray<FString> Terms; PaperQuery.ParseIntoArrayWS(Terms);
	for (const FS47Doc& D : AllPapers)
	{
		const FString Hay = D.Id + TEXT(" ") + D.Title + TEXT(" ") + D.Kind + TEXT(" ") + D.Stamp + TEXT(" ") + D.Page;
		bool Match = true; for (const FString& Term : Terms) if (!Hay.Contains(Term, ESearchCase::IgnoreCase)) { Match = false; break; }
		if (Match) Papers.Add(D);
	}
	Sel.FindOrAdd(TEXT("papers")) = 0;
}

void SS47Notebook::FilterWork()
{
	X.WorkItems.Reset();
	for (const FS47NbWorkItem& W : AllWorkItems) if (bShowHistory || W.bFollowed || (!W.bDone && !W.bEarlier)) X.WorkItems.Add(W);
	Sel.FindOrAdd(TEXT("tasks")) = 0;
	if (X.bNow) FilterNow();
}

void SS47Notebook::FilterNow()
{
	// PT-NOTEBOOK-20261109: every line of the note, and under an open fold its work items (with history: the filed cards too)
	NowRows.Reset();
	// TOM-DONE-20261117 (Tom, d98, after the critic: «Done tonight: N», the list under Show history): without the history the night's
	// done lines are one struck count where the first of them stood
	int32 DoneCount = 0, DoneAt = INDEX_NONE;
	// NOTEBOOK-R2-20261119 (critic round 2: NOW one instruction): YOUR OWN TIME and the OPEN MATTERS as one «+N more» line where the first
	// of them stood, open under it while OpenFolds has "more"
	int32 MoreCount = 0, MoreAt = INDEX_NONE;
	const bool bMoreOpen = OpenFolds.Contains(TEXT("more"));
	for (int32 L = 0; L < X.Now.Num(); ++L)
	{
		if (!bShowHistory && X.Now[L].Group == TEXT("done")) { if (DoneAt == INDEX_NONE) DoneAt = NowRows.Num(); ++DoneCount; continue; }
		if (Foldable(X.Now[L]))
		{
			if (MoreAt == INDEX_NONE) { MoreAt = NowRows.Num(); NowRows.Add({ INDEX_NONE, INDEX_NONE }); }
			++MoreCount;
			if (!bMoreOpen) continue;
		}
		NowRows.Add({ L, INDEX_NONE });
		const FString& Fold = X.Now[L].Fold;
		if (Fold.IsEmpty() || !OpenFolds.Contains(Fold)) continue;
		for (int32 W = 0; W < AllWorkItems.Num(); ++W)
		{
			const FS47NbWorkItem& It = AllWorkItems[W];
			const bool bIn = Fold == TEXT("cards") ? It.bCard : It.Id.StartsWith(TEXT("case/")) && !X.Now.ContainsByPredicate([&It](const FS47NbNowLine& N) { return N.Item == It.Id; });
			if (bIn && (bShowHistory || It.bFollowed || (!It.bDone && !It.bEarlier))) NowRows.Add({ INDEX_NONE, W });
		}
	}
	if (MoreCount > 0) NowRows[MoreAt].More = MoreCount;
	if (DoneCount > 0) NowRows.Insert({ INDEX_NONE, INDEX_NONE, DoneCount }, DoneAt);
}

bool SS47Notebook::Foldable(const FS47NbNowLine& N)
{
	// (the pinned line and a line not shown before stay out: what the player is doing, and what NEW opened NOW for)
	return !N.bPinned && !N.bNew && !N.bDone && (N.Group == TEXT("own") || N.Group.StartsWith(TEXT("matter:")));
}

FString SS47Notebook::EventKey(const FS47NbEvent& E)
{
	return TEXT("event:") + E.When + TEXT("|") + E.Place + TEXT("|") + E.Kind + TEXT("|") + E.Text;
}

bool SS47Notebook::EventSeen(const FS47NbEvent& E) const
{
	return S47TonightNote::Seen().Keys.Contains(EventKey(E));
}

void SS47Notebook::MarkEventsSeen()
{
	// (Freeform only: Story has no EVENTS page; the tests' notebooks without a session mark their own lines)
	if (!X.bFreeform) return;
	for (const FS47NbEvent& E : X.Events) S47TonightNote::Seen().Keys.Add(EventKey(E));
}

int32 SS47Notebook::Unread(const FString& TabId) const
{
	int32 N = 0;
	if (TabId == TEXT("findings") || TabId == TEXT("papers"))
	{
		if (X.EntryRead) for (const FS47Doc& D : TabId == TEXT("findings") ? Findings : AllPapers) N += !X.EntryRead(D.Id);
		return N;
	}
	if (TabId == TEXT("knowledge")) return Unread(TEXT("findings")) + Unread(TEXT("events")); // the side tab: its sections together
	if (TabId == TEXT("events") && X.bEvents && X.bFreeform) for (const FS47NbEvent& E : X.Events) N += !EventSeen(E);
	return N;
}

const FS47NbWorkItem* SS47Notebook::ChosenWork() const
{
	const int32 I = Chosen();
	if (!NowRows.IsValidIndex(I)) return nullptr;
	const FNowRow& R = NowRows[I];
	if (AllWorkItems.IsValidIndex(R.Item)) return &AllWorkItems[R.Item];
	if (!X.Now.IsValidIndex(R.Line) || X.Now[R.Line].Item.IsEmpty()) return nullptr;
	const FString& Id = X.Now[R.Line].Item;
	return AllWorkItems.FindByPredicate([&Id](const FS47NbWorkItem& W) { return W.Id == Id; });
}

TArray<TPair<FString, const TCHAR*>> SS47Notebook::Sections() const
{
	const FString Main = MainTab();
	if (Main == TEXT("findings"))
	{
		if (!X.bFreeform) return { { TEXT("findings"), TEXT("EVIDENCE") }, { TEXT("notes"), TEXT("NOTES") }, { TEXT("people"), TEXT("PEOPLE") } };
		TArray<TPair<FString, const TCHAR*>> Tabs = { { TEXT("findings"), TEXT("EVIDENCE") }, { TEXT("people"), TEXT("WHO & WHAT") } };
		if (X.bEvents) Tabs.Emplace(TEXT("events"), TEXT("EVENTS"));
		if (Notes.Num()) Tabs.Emplace(TEXT("notes"), TEXT("NOTES"));
		if (X.Talks.Num()) Tabs.Emplace(TEXT("talks"), TEXT("TALKS")); // NPC-TALK-C-20261124: every talk in pencil, newest first
		return Tabs;
	}
	if (Main == TEXT("papers")) return X.bFreeform ? TArray<TPair<FString, const TCHAR*>>{} : TArray<TPair<FString, const TCHAR*>>{ { TEXT("papers"), TEXT("ORIGINALS") }, { TEXT("photos"), TEXT("PHOTOS") } };
	if (Main == TEXT("guide")) return { { TEXT("guide"), TEXT("PROCEDURES") }, { TEXT("controls"), TEXT("CONTROLS") } };
	return {};
}

void SS47Notebook::Section(int32 Dir)
{
	if (MainTab() == TEXT("tasks")) { bShowHistory = !bShowHistory; FilterWork(); Build(); return; }
	const auto Tabs = Sections();
	if (Tabs.Num() < 2) return;
	const int32 At = Tabs.IndexOfByPredicate([this](const auto& Item) { return Item.Key == Tab; });
	S47UiSound::Play(nullptr, S47UiSound::EKind::Page);
	Show(Tabs[(FMath::Max(0, At) + Dir + Tabs.Num()) % Tabs.Num()].Key);
}

bool SS47Notebook::PinChosen()
{
	if (!IsNow() || !X.OnPin) return false;
	const int32 I = Chosen();
	if (!NowRows.IsValidIndex(I) || !X.Now.IsValidIndex(NowRows[I].Line)) return false;
	FS47NbNowLine& N = X.Now[NowRows[I].Line];
	if (N.bDone || N.Key.IsEmpty() || N.Group == TEXT("done") || N.Group == TEXT("met")) return false; // NOTEBOOK-20261118: what was met is no work
	X.OnPin(N.Key, N.Why);
	const bool bWas = N.bPinned;
	for (FS47NbNowLine& Each : X.Now) Each.bPinned = false;
	N.bPinned = !bWas;
	Build();
	return true;
}

void SS47Notebook::RevealHint()
{
	if (Tab != TEXT("tasks") || !X.RevealHint) return;
	const FS47NbWorkItem* Work = IsNow() ? ChosenWork() : X.WorkItems.IsValidIndex(Chosen()) ? &X.WorkItems[Chosen()] : nullptr;
	if (!Work) return;
	const FS47NbWorkItem& W = *Work;
	if (!W.bDone && !W.Hints.IsEmpty()) { X.RevealHint(W.Id); BuildRight(); }
}

void SS47Notebook::Turn(int32 Dir)
{
	const int32 At = FMath::Max(0, Order.IndexOfByKey(MainTab()));
	if (Order.Num() > 1) S47UiSound::Play(nullptr, S47UiSound::EKind::Page); // FIX10-7: a page turned
	Show(Order[(At + Dir + Order.Num()) % Order.Num()]);
}

void SS47Notebook::Press(const FKey& Key)
{
	// the notebook closes, then the key does what it does in play (main.ts input.onKey's handlers)
	Close();
	if (US47Main* M = US47Main::Get(nullptr))
		for (const US47Main::FKeyHandler& K : TArray<US47Main::FKeyHandler>(M->Keys))
			if ((K.Action.IsNone() ? K.Key == Key : S47Keys::Is(K.Action, Key)) && K.Fn && K.Fn()) break;
}

void SS47Notebook::Scroll(float By)
{
	for (const TSharedPtr<SScrollBox>& S : { LeftScroll, RightScroll })
		if (S.IsValid()) S->SetScrollOffset(FMath::Clamp(S->GetScrollOffset() + By, 0.f, S->GetScrollOffsetOfEnd()));
}

void SS47Notebook::Show(const FString& T)
{
	// show(t): a page turned stops what was being read
	if (UI.IsValid()) UI->StopSpeech();
	if (T == TEXT("map")) S47NbNewFix::MarkSeen(X); // CRIT-D254
	if (T == TEXT("map") && Tab != T) ++S47TonightNote::MapLooks(); // TASKS-TEN-20261113 (change 7): what Dale's "put it on your map" waits for
	if (T != Tab) bEvForm = false; // NOTEBOOK-R2-20261119: EVENTS opens on its log
	Tab = T;
	if (UI.IsValid())
	{
		UI->NbTab = T;
		if (UI->OnNotebookTab) UI->OnNotebookTab(T);
	}
	Build();
}

void SS47Notebook::Close()
{
	if (UI.IsValid()) UI->Close();
}

void SS47Notebook::Tick(const FGeometry& G, const double Now, const float Dt)
{
	SCompoundWidget::Tick(G, Now, Dt);
	if (Tab == TEXT("controls") && (KeysShown != S47Keys::Changes() || PadShown != S47Gamepad::Changes())) Build();
	if (Tab == TEXT("map") && FieldMap.IsValid()) FieldMap->Step(Dt);
}

FReply SS47Notebook::OnAnalogValueChanged(const FGeometry& G, const FAnalogInputEvent& E)
{
	// The survey sheet moves under the left stick.
	if (Tab == TEXT("map") && FieldMap.IsValid() && Big == INDEX_NONE && (E.GetKey() == EKeys::Gamepad_LeftX || E.GetKey() == EKeys::Gamepad_LeftY))
	{
		FieldMap->Stick(E.GetKey(), E.GetAnalogValue());
		return FReply::Handled();
	}
	return SCompoundWidget::OnAnalogValueChanged(G, E);
}

FReply SS47Notebook::OnMouseWheel(const FGeometry& G, const FPointerEvent& E)
{
	// The wheel off the sheet, and LT and RT (the pad turns them into the wheel), zoom it about its middle.
	if (Tab == TEXT("map") && FieldMap.IsValid() && Big == INDEX_NONE) { FieldMap->Wheel(E.GetWheelDelta()); return FReply::Handled(); }
	return SCompoundWidget::OnMouseWheel(G, E);
}

FReply SS47Notebook::OnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
	// main.ts input.onKey with the notebook open: Tab, N, M, I, H, Escape and P close it; B lays
	// the case out on the board (the board's own key processor takes B first)
	const FKey K = E.GetKey();
	// one print open big: these only page through the album and put the print back (ui/album.ts)
	if (Big != INDEX_NONE)
	{
		if (K == EKeys::X || K == EKeys::Delete || K == EKeys::Gamepad_FaceButton_Left) { DiscardBig(); return FReply::Handled(); }
		if (K == EKeys::T) { if (PinBig()) return FReply::Handled(); } // PHOTO-WALL-20261124 (the pad's Y stays the board's)
		if (K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftShoulder) { ShowBig(Big - 1); return FReply::Handled(); }
		if (K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_RightShoulder) { ShowBig(Big + 1); return FReply::Handled(); }
		if (K == EKeys::Escape || K == EKeys::E || K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom || K == EKeys::Gamepad_FaceButton_Right) { CloseBig(); return FReply::Handled(); }
	}
	// Gameplay pad bindings share these keys (LB notebook, RB board, D-pad map/light).
	// This modal owns its raw pad layout; rebound keyboard shortcuts still work as before.
	const bool bKeyboard = !K.IsGamepadKey();
	// NOTEBOOK-R2-20261119: in EVENTS' record form, Backspace or B goes back to the log (Esc still closes the notebook)
	if (Tab == TEXT("events") && bEvForm && (K == EKeys::BackSpace || K == EKeys::Gamepad_FaceButton_Right)) { bEvForm = false; Build(); return FReply::Handled(); }
	if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right || K == EKeys::Gamepad_Special_Left || K == EKeys::Gamepad_Special_Right || (bKeyboard && (S47Keys::Is(TEXT("notebook"), K) || S47Keys::Is(TEXT("map"), K) || S47Keys::Is(TEXT("kit"), K) || S47Keys::Is(TEXT("controls"), K) || S47Keys::Is(TEXT("pause"), K)))) { Close(); return FReply::Handled(); }
	if (((bKeyboard && S47Keys::Is(TEXT("board"), K)) || K == EKeys::Gamepad_FaceButton_Top) && OnBoard) { TFunction<void()> Fn = OnBoard; Close(); Fn(); return FReply::Handled(); }
	if (K == EKeys::F1 || (K == EKeys::Gamepad_FaceButton_Top && !OnBoard && Tab == TEXT("tasks"))) { RevealHint(); return FReply::Handled(); }
	if (K == EKeys::Gamepad_FaceButton_Top && !OnBoard && Tab == TEXT("photos") && Album && Album->OnPosters && Album->HasPosters && Album->HasPosters())
	{
		TFunction<void()> Posters = Album->OnPosters;
		Posters();
		return FReply::Handled();
	}
	if ((K == EKeys::F2 || K == EKeys::Gamepad_RightThumbstick) && PinChosen()) return FReply::Handled(); // TASKS-TEN-20261113 (change 10)
	if ((K == EKeys::Comma || K == EKeys::Gamepad_LeftThumbstick) && (MainTab() == TEXT("tasks") || Sections().Num() > 1))
	{
		if (!E.IsRepeat()) Section(1);
		return FReply::Handled();
	}
	// Q and E turn the tabs; the arrows (or W A S D) choose on a page of entries, else scroll it
	if (K == EKeys::Q || K == EKeys::Gamepad_LeftShoulder) { Turn(-1); return FReply::Handled(); }
	if (K == EKeys::E || K == EKeys::Gamepad_RightShoulder) { Turn(1); return FReply::Handled(); }
	// The survey sheet's own: move, zoom, back to me, a mark (SS47FieldMap::Key).
	if (Tab == TEXT("map") && FieldMap.IsValid() && FieldMap->Key(K)) return FReply::Handled();
	const bool bUp = K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up, bDown = K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down, bLeft = K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left, bRight = K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right;
	if (bUp || bDown || bLeft || bRight)
	{
		if (Tab == TEXT("events") && Count() && (bUp || bDown))
		{
			const int32 I = Chosen(), Kinds = X.EventKinds.Num();
			// The first group is a two-column grid. The notes and record button are full width.
			if (I < Kinds) Choose(bUp ? (I >= 2 ? I - 2 : I) : FMath::Min(I + 2, Kinds));
			else Choose(I + (bUp ? -1 : 1));
		}
		else if (Count()) Choose(Chosen() + (bUp ? -Columns() : bDown ? Columns() : bLeft ? -1 : 1));
		else if (bUp || bDown) Scroll(S47Game::P(bUp ? -102.f : 102.f));
		return FReply::Handled();
	}
	if (K == EKeys::PageUp || K == EKeys::PageDown) { Scroll(S47Game::P(K == EKeys::PageUp ? -400.f : 400.f)); return FReply::Handled(); }
	if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) { Activate(); return FReply::Handled(); }
	if ((bKeyboard && S47Keys::Is(TEXT("describe"), K)) || K == EKeys::Gamepad_FaceButton_Left) { if (Reading.IsValid()) Reading->Toggle(); return FReply::Handled(); }
	// the kit's own keys on its page (C raises the camera, F the light)
	if (bKeyboard && (S47Keys::Is(TEXT("camera"), K) || S47Keys::Is(TEXT("light"), K)) && Tab == TEXT("kit") && X.Kit)
	{
		const FString Want = S47Keys::Is(TEXT("camera"), K) ? TEXT("camera") : TEXT("flashlight");
		if (X.Kit->ContainsByPredicate([&](const FS47KitItem& It) { return It.Art == Want; })) { Press(K); return FReply::Handled(); }
	}
	return FReply::Unhandled();
}

// ---------- the free prints (ui/album.ts) ----------

TSharedRef<SWidget> SS47Notebook::Print(int32 I, float W, bool bBig)
{
	using namespace S47Game;
	// .al-print: the instant print, its picture 16:10 on the paper's frame, the caption in the player's
	// hand on its wide bottom edge (b: two lines, three on a big one; small: where and when). W is
	// --w in CSS pixels; the picture is still coming up for 90 s of the night (developing)
	const FS47AlbumView::FShot& S = Album->Shots[I];
	UTexture2D* Tex = Developing(S.Id, S.Url, S.Dev);
	const float Iw = 0.875f * W, Ih = Iw * 10.f / 16.f, Edge = 0.0625f * W, Bottom = 0.234f * W;
	const float Bf = (bBig ? 0.056f : 0.074f) * W, Sf = (bBig ? 0.04f : 0.058f) * W;
	// (.al-cap b and small: the big print's caption is read as its description, bindAlbum's show)
	auto Cap = [bBig](TSharedRef<SWidget> T) { return bBig ? S47Kit::Readable(T) : T; };
	TSharedRef<SWidget> Img = Tex ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Picture(Tex))) : StaticCastSharedRef<SWidget>(SNew(SBorder).BorderImage(Box(C(0x0c0c0d))));
	// A contact print has room to grow. Keep the large print within the screen.
	TSharedRef<SWidget> Meta = Cap(SNew(STextBlock).Text(FText::FromString(S.Meta)).Font(Hand(Sf)).ColorAndOpacity(C(0x4b4a58))
		.WrapTextAt(bBig ? 0.f : P(Iw)));
	if (bBig) Meta = SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[Meta];
	TSharedRef<SWidget> Paper = SNew(SBorder).BorderImage(Box(C(0xebe5d4))).Padding(FMargin(P(Edge), P(Edge), P(Edge), 0))
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).WidthOverride(P(Iw)).HeightOverride(P(Ih))[Img]]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).WidthOverride(P(Iw)).MinDesiredHeight(P(Bottom)).HeightOverride(bBig ? FOptionalSize(P(Bottom)) : FOptionalSize()).Padding(FMargin(0, P(0.024f * W), 0, 0)).Clipping(EWidgetClipping::ClipToBounds)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).MaxDesiredHeight(P(Bf * 0.98f * (bBig ? 3 : 2) * 1.25f)).Clipping(EWidgetClipping::ClipToBounds)
					[Cap(SNew(STextBlock).Text(FText::FromString(S.Text)).Font(Hand(Bf)).ColorAndOpacity(C(0x22305a)).AutoWrapText(true).LineHeightPercentage(0.98f))]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, P(2), 0, 0)[Meta]
			]
		]
	];
	// a dark shadow under it (box-shadow: 0 7px 16px rgba(0,0,0,.6))
	const TSharedRef<SWidget> Shadow = Turned(Shadowed(Paper, 16.f, FVector2D(0, 7), 0.6f), bBig ? -0.5f : TILT[(I + 3) % 8]);
	// (a click or a tap opens it big: the entry round it, SS47Notebook::Entry)
	return Shadow;
}

FString SS47Notebook::DiscardLabel() const
{
	if (!Album || !Album->Shots.IsValidIndex(Big)) return FString();
	if (Album->CanDiscard && !Album->CanDiscard(Album->Shots[Big].Id)) return TEXT("KEPT: USED IN YOUR WORK");
	return bDiscardArmed ? TEXT("X  AGAIN TO THROW IT AWAY") : TEXT("X  THROW AWAY PHOTO");
}

void SS47Notebook::DiscardBig()
{
	if (!Album || !Album->OnDiscard || !Album->Shots.IsValidIndex(Big)) return;
	const FString Id = Album->Shots[Big].Id;
	if (Album->CanDiscard && !Album->CanDiscard(Id)) return;
	if (!bDiscardArmed) { bDiscardArmed = true; return; }
	bDiscardArmed = false;
	TFunction<void(const FString&)> Fn = Album->OnDiscard;
	Fn(Id); // Rebuilds the notebook: this widget is gone afterwards.
}

// PHOTO-WALL-20261124 (S47DarkroomWall.h): the print open big taken to the darkroom's walls; the notebook closes.
bool SS47Notebook::PinBig()
{
	if (!Album || !Album->OnPin || !Album->Shots.IsValidIndex(Big)) return false;
	const FString Id = Album->Shots[Big].Id;
	if (Album->CanPin && !Album->CanPin(Id)) return false;
	TFunction<void(const FString&)> Fn = Album->OnPin;
	Fn(Id); // Closes the notebook: this widget is gone afterwards.
	return true;
}

void SS47Notebook::ShowBig(int32 I)
{
	using namespace S47Game;
	if (!Album || !Album->Shots.IsValidIndex(I) || !BigSlot.IsValid()) return;
	// (reading.change(): another print, or none, stops what was being read)
	if (UI.IsValid()) UI->StopSpeech();
	Big = I; bDiscardArmed = false;
	Sel.FindOrAdd(TEXT("photos")) = Photos.Num() + I;
	// --w: min(100vw - 150px, (100vh - 48px) / .844, 920px), in the mockup's pixels
	const FVector2D View = FVector2D(GetCachedGeometry().GetLocalSize()) / U;
	const float W = float(FMath::Max(200.0, FMath::Min3(View.X - 150, (View.Y - 48) / 0.844, 920.0)));
	const int32 N = Album->Shots.Num();
	auto Nav = [this](const TCHAR* Label, int32 To, bool bOn) -> TSharedRef<SWidget>
	{
		return SNew(SBox).WidthOverride(P(50)).HeightOverride(P(96))
		[
			SNew(SButton).ButtonStyle(Flat()).ContentPadding(0).IsEnabled(bOn).IsFocusable(false).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
			.OnClicked_Lambda([this, To] { ShowBig(To); return FReply::Handled(); })
			[
				SNew(SBorder).BorderImage(Box(C(0xffffff, 0.06f), FLinearColor::Transparent, 0.f, 4.f)).HAlign(HAlign_Center).VAlign(VAlign_Center).ColorAndOpacity(FLinearColor(1, 1, 1, bOn ? 1.f : 0.18f))
				[SNew(STextBlock).Text(FText::FromString(Label)).Font(Term(58)).ColorAndOpacity(C(0xe8e2d2))]
			]
		];
	};
	const TSharedRef<SWidget> BigPrint = Print(I, W, true);
	const TSharedRef<SWidget> Readings = UI.IsValid() ? UI->DescriptionReadings(BigPrint, TEXT("photo-description")) : SNullWidget::NullWidget;
	BigSlot->SetContent(
		SNew(SBorder).BorderImage(Box(C(0x030509, 0.93f))).Padding(0)
		// a tap outside the print puts it back
		.OnMouseButtonDown_Lambda([this](const FGeometry&, const FPointerEvent&) { CloseBig(); return FReply::Handled(); })
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0)
				.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
				[BigPrint]
			]
			// .al-view > .read-aloud: under the print, in the middle, on dark (photo-description)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, P(65))
			[
				SNew(SBorder).BorderImage(Box(C(0x111417))).Padding(FMargin(P(10), P(4)))
				.Visibility_Lambda([Readings] { return Readings->GetDesiredSize().X > 0 ? EVisibility::Visible : EVisibility::Collapsed; })
				.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
				[Readings]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(P(6), 0, 0, 0)[Nav(TEXT("‹"), I - 1, I > 0)]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, P(6), 0)[Nav(TEXT("›"), I + 1, I < N - 1)]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, P(12), P(14))
			[
				SNew(SButton).ButtonStyle(Flat()).ContentPadding(FMargin(P(10), P(6))).IsFocusable(false)
				.Visibility_Lambda([this] { return Album && Album->OnDiscard ? EVisibility::Visible : EVisibility::Collapsed; })
				.OnClicked_Lambda([this] { DiscardBig(); return FReply::Handled(); })
				[
					SNew(STextBlock).Font(Term(22)).ColorAndOpacity_Lambda([this] { return bDiscardArmed ? C(0xff8a5c) : C(0xcfc8b5); })
					.Text_Lambda([this] { return FText::FromString(DiscardLabel()); })
				]
			]
			// PHOTO-WALL-20261124: up on the darkroom's walls
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(P(12), 0, 0, P(14))
			[
				SNew(SButton).ButtonStyle(Flat()).ContentPadding(FMargin(P(10), P(6))).IsFocusable(false)
				.Visibility_Lambda([this] { return Album && Album->OnPin && Album->Shots.IsValidIndex(Big) && (!Album->CanPin || Album->CanPin(Album->Shots[Big].Id)) ? EVisibility::Visible : EVisibility::Collapsed; })
				.OnClicked_Lambda([this] { PinBig(); return FReply::Handled(); })
				[
					SNew(STextBlock).Font(Term(22)).ColorAndOpacity(C(0xcfc8b5))
					// SARO-WALLS-20261127 (s47.saro.PinAnywhere): any wall inside SARO
					.Text_Lambda([] { const bool bAny = FS47DarkroomWall::Anywhere(); return FText::FromString(S47Gamepad::UsingGamepad() ? (bAny ? TEXT("PIN TO A WALL AT SARO") : TEXT("PIN TO THE DARKROOM WALL")) : (bAny ? TEXT("T  PIN TO A WALL AT SARO") : TEXT("T  PIN TO THE DARKROOM WALL"))); })
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, P(8), P(12), 0)
			[
				SNew(SButton).ButtonStyle(Flat()).ContentPadding(FMargin(0, P(6))).IsFocusable(false).OnClicked_Lambda([this] { CloseBig(); return FReply::Handled(); })
				[
					SNew(STextBlock).Font(Term(22)).ColorAndOpacity(C(0xcfc8b5)).Text_Lambda([] { return FText::FromString(S47Gamepad::UsingGamepad() ? TEXT("B  Back to the album     LB/RB  Previous / next") : TEXT("E  Back to the album")); })
				]
			]
		]);
	// the album is told which print is being looked at (core/album.ts, the face)
	if (Album->Look) Album->Look(Album->Shots[I].Id);
}

void SS47Notebook::CloseBig()
{
	// (reading.change(); the box goes with the view)
	if (Big != INDEX_NONE && UI.IsValid()) UI->StopSpeech();
	Big = INDEX_NONE;
	if (BigSlot.IsValid()) BigSlot->SetContent(SNullWidget::NullWidget);
}

// ---------- self test ----------

bool SS47Notebook::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](const TCHAR* Name, bool bPass, const FString& Got = FString())
	{
		Lines.Add(bPass ? FString::Printf(TEXT("ok  notebook: %s"), Name) : FString::Printf(TEXT("FAIL notebook: %s %s"), Name, *Got));
		bOk &= bPass;
	};
	bOk &= S47Holdings::SelfTest(Lines); // INVENTORY-VIEW-20261114: the kit page's groups (pure)
	bOk &= S47NbUnease::SelfTest(Lines); // NOTEBOOK-NOW-20261122 (A16): the note to self's words and the book's unease (pure)
	// (no Slate application, as in a run without a window: the widget checks are skipped, as the field map's and the HUDs' are)
	if (!FSlateApplication::IsInitialized()) { Lines.Add(TEXT("NOTE notebook: no Slate application here: the widget checks are skipped")); return bOk; }
	FS47Doc Log; Log.Id = TEXT("log"); Log.Title = TEXT("Dale's shift log"); Log.Kind = TEXT("hand"); Log.Page = TEXT("Kid,");
	FS47Doc Typed; Typed.Id = TEXT("s03log"); Typed.Title = TEXT("S-03 / No command recorded"); Typed.Kind = TEXT("typed"); Typed.Page = TEXT("SARO ARRAY");
	FS47Doc Find; Find.Id = TEXT("p01"); Find.Title = TEXT("P01 / One"); Find.Kind = TEXT("typed"); Find.Page = TEXT("P01  SUPPORTED / one");
	FS47NbExtras Ex;
	Ex.Map = FS47MapView();
	Ex.Kit = TArray<FS47KitItem>{ { TEXT("Notebook"), TEXT("Tab opens it."), FString(), TEXT("notebook"), FString() }, { TEXT("SARO jacket"), TEXT("From the hook."), TEXT("On"), TEXT("jacket"), FString() },
		{ TEXT("Truck keys"), TEXT("Service truck."), TEXT("On the pad"), TEXT("keys"), TEXT("SERVICE") }, { TEXT("Papers"), TEXT("Folded."), TEXT("2"), TEXT("papers"), FString() } };
	Ex.People = TArray<FS47PersonCard>{ { TEXT("Dale"), TEXT("SARO"), TEXT("Left."), FString() } };
	TArray<FS47Task> T; T.Add({ TEXT("Read the log"), true }); T.Add({ TEXT("Answer the line"), false });
	FString Opened;
	int32 Boards = 0;
	const TSharedRef<SS47Notebook> Nb = SNew(SS47Notebook).Tasks(T).Notes({ TEXT("One."), TEXT("Two.") }).Docs({ Log, Typed, Find })
		.OnDoc([&Opened](const FS47Doc& D) { Opened = D.Id; }).OnBoard([&Boards] { ++Boards; }).Extras(Ex);
	auto Key = [&](const FKey& K) { Nb->OnKeyDown(FGeometry(), FKeyEvent(K, FModifierKeysState(), 0, false, 0, 0)); };
	Check(TEXT("tabs in order"), FString::Join(Nb->Order, TEXT(" ")) == TEXT("tasks findings papers photos kit map guide"), FString::Join(Nb->Order, TEXT(" ")));
	Check(TEXT("opens on tasks"), Nb->Tab == TEXT("tasks"), Nb->Tab);
	Key(EKeys::E);
	Check(TEXT("E turns on"), Nb->Tab == TEXT("findings"), Nb->Tab);
	Key(EKeys::Q); Key(EKeys::Q);
	Check(TEXT("Q turns back, round to the last"), Nb->Tab == TEXT("guide"), Nb->Tab);
	Nb->Show(TEXT("kit"));
	Key(EKeys::Right);
	Check(TEXT("right chooses the next"), Nb->Chosen() == 1, FString::FromInt(Nb->Chosen()));
	Key(EKeys::Down);
	Check(TEXT("down goes a row, to the last"), Nb->Chosen() == 3, FString::FromInt(Nb->Chosen()));
	Key(EKeys::Enter);
	Check(TEXT("Enter on the papers turns to them"), Nb->Tab == TEXT("papers"), Nb->Tab);
	Check(TEXT("original documents include knowledge sources"), Nb->Papers.Num() == 3 && Nb->Findings.Num() == 1);
	Key(EKeys::Right); Key(EKeys::Enter);
	Check(TEXT("Enter opens the chosen paper"), Opened == TEXT("s03log"), Opened);
	Nb->Show(TEXT("kit"));
	Check(TEXT("each tab keeps its choice"), Nb->Chosen() == 3, FString::FromInt(Nb->Chosen()));
	Check(TEXT("Story's kit is the drawings, three to a row"), !Nb->KitGrouped() && Nb->Columns() == 3);
	{
		// INVENTORY-VIEW-20261114: Freeform's kit, a line each under where it is kept; down goes to the next line
		FS47NbExtras Gx; Gx.bFreeform = true;
		FS47KitItem Jars{ TEXT("Sample jars"), TEXT("The case."), TEXT("6 jars: 2 full (ring soil, the windmill, night 4), 4 empty"), FString(), FString() }; Jars.Group = TEXT("FIELD CASE"); Jars.bNow = true;
		FS47KitItem Fuses{ TEXT("Control fuses"), TEXT("Stock."), TEXT("3"), FString(), FString() }; Fuses.Group = TEXT("AT SARO");
		FS47KitItem Lamp{ TEXT("Flashlight"), TEXT("Lamp."), TEXT("Off / 80%"), TEXT("flashlight"), FString() }; Lamp.Group = TEXT("ON ME");
		Gx.Kit = TArray<FS47KitItem>{ Lamp, Jars, Fuses };
		const auto Gk = SNew(SS47Notebook).Tasks(T).Docs({ Log }).Extras(Gx);
		Gk->Show(TEXT("kit"));
		Gk->OnKeyDown(FGeometry(), FKeyEvent(EKeys::Down, FModifierKeysState(), 0, false, 0, 0));
		Check(TEXT("Freeform: the kit in groups, a line to a row"), Gk->KitGrouped() && Gk->Columns() == 1 && Gk->Count() == 3 && Gk->Chosen() == 1, FString::FromInt(Gk->Chosen()));
	}
	{
		int32 Reveals = 0, Reads = 0;
		FS47NbExtras Journal;
		FS47NbWorkItem Work; Work.Id = TEXT("test/0"); Work.Title = TEXT("Routine result"); Work.NextAction = TEXT("Register at OPS"); Work.Hints = { TEXT("Look at the current stage"), TEXT("OPS"), TEXT("Register") };
		Journal.WorkItems.Add(Work);
		FS47NbWorkItem Done = Work; Done.Id = TEXT("older/0"); Done.bDone = true; Done.bEarlier = true; Journal.WorkItems.Add(Done);
		Journal.GuideEntries.Add({ TEXT("guide:records"), TEXT("Records"), TEXT("Keep originals.") });
		Journal.HintLevel = [&Reveals](const FString&) { return Reveals; };
		Journal.RevealHint = [&Reveals](const FString&) { return ++Reveals; };
		Journal.MarkRead = [&Reads](const FString&) { ++Reads; };
		FS47Doc Evidence = Find; Evidence.Id = TEXT("freeform-control"); Evidence.Kind = TEXT("fieldnote");
		const auto Test = SNew(SS47Notebook).Extras(Journal).Docs({ Evidence });
		Test->Show(TEXT("tasks")); Test->BuildRight();
		Check(TEXT("opening and rendering journal is pure"), Reveals == 0 && Reads == 0);
		Check(TEXT("completed older work starts collapsed"), Test->Count() == 1);
		Test->Section(1); Check(TEXT("work history expands on request"), Test->Count() == 2); Test->Section(1);
		Test->RevealHint(); Check(TEXT("hint is explicitly requested"), Reveals == 1 && Reads == 0);
		Test->Show(TEXT("findings")); Check(TEXT("retained Freeform field note is knowledge and an original"), Test->Count() == 1 && Test->Papers.Num() == 1);
		Test->Activate(); Check(TEXT("opening original marks only explicit read"), Reads == 1);
		Test->FilterDocuments(TEXT("fieldnote freeform")); Check(TEXT("owned document search combines type and id"), Test->Papers.Num() == 1);
		Test->FilterDocuments(TEXT("unowned-secret")); Check(TEXT("search never invents unowned documents"), Test->Papers.IsEmpty()); Test->FilterDocuments(TEXT(""));
		Test->Section(1); Check(TEXT("knowledge keeps notes as section"), Test->Tab == TEXT("notes") && Test->MainTab() == TEXT("findings"));
		Test->Show(TEXT("photos")); Test->Turn(1); Check(TEXT("album belongs to Documents"), Test->Tab == TEXT("kit"));
		Test->Show(TEXT("guide")); Test->Section(1); Check(TEXT("controls remain in Field Guide"), Test->Tab == TEXT("controls") && Test->MainTab() == TEXT("guide"));
		Check(TEXT("browsing never reveals another hint"), Reveals == 1);
	}
	// PT-NOTEBOOK-20261109: Freeform's book: the field records only under Knowledge, each thing once, newest night first, the kinds
	// named, no "Field record:" and no standing sentences shown; NOW the note's lines, every one of them, the job cards on one line.
	{
		auto Doc = [](const TCHAR* Id, const TCHAR* Kind, const TCHAR* Title, const TCHAR* Stamp, const FString& Page = FString())
		{
			FS47Doc D; D.Id = Id; D.Kind = Kind; D.Title = Title; D.Stamp = Stamp; D.Page = Page.IsEmpty() ? FString(Stamp) + TEXT("\n\nOBSERVATION\nA corrugated stock tank, a third full. Tracks round it.\n\n") + FieldTail : Page; D.Transcript = D.Page; return D;
		};
		const FS47Doc Letter = Doc(TEXT("reyes_letter"), TEXT("typed"), TEXT("Letter from Dr. Ward"), TEXT("SARO / DUTY OFFICER"), TEXT("Dear"));
		const FS47Doc Tank = Doc(TEXT("freeform-place_tank"), TEXT("fieldnote"), TEXT("Field record: A corrugated stock tank, a third full"), TEXT("IN THE FIELD / DAY 1"));
		const FS47Doc OldCase = Doc(TEXT("freeform-case1-test1"), TEXT("fieldnote"), TEXT("Field record: CASE / THE REPEATED INTERVAL"), TEXT("SARO / DAY 1"));
		const FS47Doc TagNote = Doc(TEXT("freeform-reyes_tag_tank"), TEXT("fieldnote"), TEXT("Field record: Reyes at the tank, March 27"), TEXT("IN THE FIELD / DAY 2"));
		const FS47Doc Tag = Doc(TEXT("reyes_tag_tank"), TEXT("hand"), TEXT("Survey tag at the water tank"), TEXT("SARO RFI / 2"), TEXT("R."));
		const FS47Doc Telex = Doc(TEXT("freeform-case1-records"), TEXT("telex"), TEXT("Records reply: the repeated interval"), TEXT("SARO TELEX / DAY 2"), TEXT("REPLY"));
		const FS47Doc Print = Doc(TEXT("answer-printout-187654"), TEXT("printout"), TEXT("Printout, monitor channel, unscheduled"), TEXT("MONITOR"), TEXT("PULSES"));
		const FS47Doc Answer = Doc(TEXT("freeform-answer_d2_87654"), TEXT("fieldnote"), TEXT("Field record: An unscheduled printout from the monitor channel"), TEXT("SARO / DAY 2"));
		FS47Doc Photo = Doc(TEXT("frame1"), TEXT("photo"), TEXT("The orb"), TEXT("DAY 2"), TEXT("-")); Photo.Image = TEXT("art");
		const TArray<FS47Doc> All = { Letter, Tank, OldCase, TagNote, Tag, Telex, Print, Answer, Photo };
		FS47NbExtras Fx; Fx.bFreeform = true;
		Fx.Papers = TArray<FS47Doc>{ Letter, OldCase, Tag, Telex, Print, Photo }; // as FS47PinBoard::Papers leaves them: no field records but an old case's
		Fx.People = TArray<FS47PersonCard>{ { TEXT("THE DEPUTY"), TEXT("Deputy at the substation"), TEXT("Window dark 3 nights. Nobody asks."), FString() } };
		Fx.bNow = true; Fx.NowClock = TEXT("Too early: the window opens at 02:20. Do a job or rest until then.");
		auto Line = [](const TCHAR* Group, const TCHAR* Text, bool bDone = false, const TCHAR* Fold = TEXT(""), const TCHAR* Item = TEXT("")) { FS47NbNowLine N; N.Group = Group; N.Text = N.What = N.Why = Text; N.bDone = bDone; N.Fold = Fold; N.Item = Item; return N; };
		Fx.Now = { Line(TEXT("next"), TEXT("Remote feeder: lights reported. Go look.")), Line(TEXT("clock"), TEXT("02:20-02:40  Array window opens")), Line(TEXT("todo"), TEXT("PHOTO LAB: Film waiting.")),
			Line(TEXT("also"), TEXT("Job cards: 2 open at OPS."), false, TEXT("cards")), Line(TEXT("done"), TEXT("WORTH A LOOK: The remote feeder on the county road."), true) };
		for (int32 I = 0; I < 3; ++I) { FS47NbWorkItem W; W.Id = FString::Printf(TEXT("FF-D0002-J%d/0"), I); W.Title = W.Id; W.bCard = true; W.bCanFollow = true; W.bDone = I == 2; Fx.WorkItems.Add(W); }
		TArray<FS47Task> Ft; Ft.Add({ TEXT("MAILBOX / One paper you took out of the box is not read yet."), false });
		const auto Free = SNew(SS47Notebook).Tasks(Ft).Docs(All).Extras(Fx);
		// D46-20261110: Freeform has no pinboard: Y and B open nothing there even when a host passes OnBoard (Story's book still does, above)
		{
			int32 FreeBoards = 0;
			const auto FreeNb = SNew(SS47Notebook).Tasks(Ft).Docs(All).OnBoard([&FreeBoards] { ++FreeBoards; }).Extras(Fx);
			FreeNb->OnKeyDown(FGeometry(), FKeyEvent(EKeys::Gamepad_FaceButton_Top, FModifierKeysState(), 0, false, 0, 0));
			FreeNb->OnKeyDown(FGeometry(), FKeyEvent(EKeys::B, FModifierKeysState(), 0, false, 0, 0));
			Check(TEXT("Freeform: no pinboard, Y and B open no board"), FreeBoards == 0);
		}
		bool bNoNotes = true, bOnce = true, bNoOld = true, bNoPhoto = true;
		TSet<FString> Seen;
		for (const FS47Doc& D : Free->Papers) { bNoNotes &= D.Kind != TEXT("fieldnote"); bNoOld &= D.Id != OldCase.Id; bNoPhoto &= D.Kind != TEXT("photo"); }
		for (const TArray<FS47Doc>* List : { &Free->Findings, &Free->Papers }) for (const FS47Doc& D : *List) { bOnce &= !Seen.Contains(D.Id); Seen.Add(D.Id); }
		for (const FS47Doc& D : Free->Findings) bNoOld &= D.Id != OldCase.Id;
		Check(TEXT("Freeform: no field record among the documents, and no photograph"), bNoNotes && bNoPhoto && Free->Papers.Num() == 4, FString::FromInt(Free->Papers.Num()));
		Check(TEXT("Freeform: a paper's field-record twin and an old save's case record are not shown again"), bOnce && bNoOld && Free->Findings.Num() == 1 && Free->Findings[0].Id == Tank.Id, FString::FromInt(Free->Findings.Num()));
		Check(TEXT("Freeform: newest night first, by the DAY stamped on it or the paper before it"), Free->Papers.Num() == 4 && Free->DocNight.FindRef(Free->Papers[0].Id) == 2 && Free->DocNight.FindRef(Free->Papers.Last().Id) == 1 && Free->Papers.Last().Id == Letter.Id && Free->DocNight.FindRef(Tag.Id) == 2);
		Check(TEXT("Freeform: the kinds named, the field record's own words without its standing sentences"), KindWord(Tank) == TEXT("Field note") && KindWord(Telex) == TEXT("Telex") && KindWord(Telex, false) == TEXT("Print")
			&& ShownTitle(Tank, true) == TEXT("A corrugated stock tank, a third full") && ShownTitle(Tank, false) == Tank.Title && ShownPage(Tank, true) == TEXT("A corrugated stock tank, a third full. Tracks round it.") && !ShownPage(Tank, true).Contains(TEXT("Interpretation remains")));
		{
			// KNOWLEDGE-TIDY-20261127: a record whose paper carries its stamp (odd spacing/case, or read outside Freeform) shows it once
			FS47Doc Dup = Tank; Dup.Page = TEXT("\n in the field / day 1 \n\n\nObservation\nA corrugated stock tank, a third full. Tracks round it.\n\n") + FString(FieldTail);
			const bool bTidyOn = CVarKnowledgeTidy.GetValueOnGameThread() != 0;
			Check(TEXT("Knowledge: a real title \"Tank\" over \"Tanker truck\" stays, a cut title over its own text is hidden"),
				!TitleRepeatsText(TEXT("Tank"), TEXT("Tanker truck parked by the fence.")) && TitleRepeatsText(TEXT("Lights over the m..."), TEXT("Lights over the mesa")) && TitleRepeatsText(TEXT("Lights over the mesa"), TEXT("Lights over the mesa")));
			Check(TEXT("Knowledge: the stamp and OBSERVATION are not repeated at the top of the paper (s47.ui.KnowledgeTidy)"),
				!bTidyOn || (ShownPage(Dup, true) == TEXT("A corrugated stock tank, a third full. Tracks round it.") && ShownPage(Dup, false).StartsWith(TEXT("A corrugated stock tank"))), ShownPage(Dup, false));
		}
		{
			// KNOWLEDGE-PIC-20261201: the picture on a Knowledge sheet: the best print, else the sketch, else none
			using namespace S47KnowledgePic;
			const FPick Best = Pick({ { TEXT("a"), 1 }, { TEXT("b"), 3 }, { TEXT("c"), 2 } }, 2);
			const FPick Tie = Pick({ { TEXT("a"), 2 }, { TEXT("b"), 2 } }, 0);
			const FPick Ungraded = Pick({ { TEXT("a"), -1 } }, 3);
			const FPick Sketch = Pick({ { FString(), 3 } }, 2);
			const FPick Nothing = Pick({}, 0);
			Check(TEXT("Knowledge picture: the highest grade wins, the newest of equals, an ungraded print still beats a sketch"),
				Best.Url == TEXT("b") && Best.Sketch == 0 && Tie.Url == TEXT("b") && Ungraded.Url == TEXT("a") && Ungraded.Sketch == 0, Best.Url);
			Check(TEXT("Knowledge picture: no print gives the sketch, neither gives nothing"),
				Sketch.Url.IsEmpty() && Sketch.Sketch == 2 && Nothing.Url.IsEmpty() && Nothing.Sketch == 0);
		}
		FS47Doc Doctor = Tank;
		Doctor.Title = TEXT("Field record: Dr");
		Doctor.Page = Doctor.Stamp + TEXT("\n\nOBSERVATION\nDr. Ward phoned about the weekly sheet. She asked for a signature.");
		Check(TEXT("Freeform: old clipped field-note headings retain the name"), ShownTitle(Doctor, true) == TEXT("Dr. Ward phoned about the weekly sheet"), ShownTitle(Doctor, true));
		Free->Show(TEXT("papers")); Free->Section(1);
		Check(TEXT("Freeform: the photographs are the album's alone, not a section of the documents"), Free->Tab == TEXT("papers"), Free->Tab);
		Free->Show(TEXT("findings")); Free->Section(1);
		Check(TEXT("Freeform: WHO & WHAT in Knowledge, one box a person"), Free->Tab == TEXT("people") && Free->Count() == 1 && Free->Columns() == 1, Free->Tab);
		// MARGINALIA-20261109: the scribbles (S47Marginalia's own checks: nothing before it happened, the tiers, the limits, no word for
		// what they are), a struck guess with a line Slate really draws, and the scribbles changing nothing of what can be chosen
		{
			TArray<FString> Marg;
			const bool bMarg = S47Marginalia::SelfTest(Marg);
			Lines.Append(Marg);
			Check(TEXT("Freeform WHO & WHAT: the scribbles keep to what happened, the tiers and the spoiler limits (S47Marginalia)"), bMarg);
			Check(TEXT("Freeform station files: SARO's own history keeps to the spoiler limits and names nobody real (S47StationFiles)"), S47StationFiles::Lint().IsEmpty(), S47StationFiles::Lint());
			Check(TEXT("Freeform WHO & WHAT: a struck guess has a line through it that Slate draws, a standing one none"),
				!PencilStyle(24.f, true).StrikeBrush.GetResourceName().IsNone() && PencilStyle(24.f, false).StrikeBrush.GetResourceName().IsNone() && !StrikeBrush(S47Game::InkBlue()).GetResourceName().IsNone());
			FS47NbExtras Mx = Fx;
			const auto Scrib = [](const TCHAR* Side, const TCHAR* Box, const TCHAR* Text, bool bStruck) { FS47NbScribble S; S.Side = Side; S.Box = Box; S.Text = Text; S.bStruck = bStruck; return S; };
			Mx.Scribbles = { Scrib(TEXT("people"), TEXT("THE DEPUTY"), TEXT("Writes everything down."), false), Scrib(TEXT("people"), TEXT("DALE"), TEXT("Never seen him."), false),
				Scrib(TEXT("them"), TEXT("THE LOW ONE"), TEXT("Coyote. A big one."), true) };
			// EVIDENCE-DOSSIER-20261113: a file of the unknown on THEM, two of its six boxes filled
			{
				FS47NbUnknown Sheet; Sheet.Title = TEXT("UNKNOWN 1"); Sheet.Stage = TEXT("OUTLINE"); Sheet.Next = TEXT("Three kinds of evidence from two nights make MARKS.");
				for (const TCHAR* Label : { TEXT("SHAPE"), TEXT("TAPE"), TEXT("GROUND"), TEXT("LAMP"), TEXT("GEIGER"), TEXT("ANIMALS") }) Sheet.Boxes.Add({ Label, FString(), FString(), false });
				Sheet.Boxes[0] = { TEXT("SHAPE"), TEXT("on film"), TEXT("Low and folded. Pale. Quick."), true }; Sheet.Boxes[2] = { TEXT("GROUND"), TEXT("noted"), TEXT("Prints in fours, close together, off the edge at a run."), true };
				Mx.Unknowns.Add(Sheet);
				TArray<FString> Spoken;
				const TSharedRef<SWidget> Drawn = UnknownFileBox(Sheet, Spoken);
				Check(TEXT("Freeform THEM: a file of the unknown is its number, its stage and six boxes; what is read of it names only the kinds of evidence kept"),
					Drawn != SNullWidget::NullWidget && Spoken.Num() == 1 && Spoken[0] == TEXT("UNKNOWN 1. OUTLINE. Kept: shape, ground.") && S47Script::LintText(Spoken[0]).IsEmpty() && !S47Marginalia::NamesKind(Spoken[0]), Spoken.Num() ? Spoken[0] : FString());
				// EVIDENCE-DOSSIER slice 2: a struck pencil in a box, and two files side by side
				FS47NbUnknown Struck = Sheet; Struck.Boxes[2].Struck = { TEXT("Long narrow prints, a long stride apart.") };
				FS47NbUnknownPair Two; Two.Left = TEXT("UNKNOWN 1"); Two.Right = TEXT("UNKNOWN 3"); Two.Said = TEXT("UNKNOWN 1 and UNKNOWN 3 side by side. The same in: shape.");
				for (const FS47NbUnknown::FBox& One : Sheet.Boxes) { Two.Labels.Add(One.Label); Two.LeftFilled.Add(One.bFilled); Two.RightFilled.Add(One.Label == TEXT("SHAPE")); Two.Marks.Add(One.Label == TEXT("SHAPE") ? 1 : 0); }
				TArray<FString> SpokenTwo;
				const TSharedRef<SWidget> DrawnStruck = UnknownFileBox(Struck, SpokenTwo), DrawnPair = UnknownPairBox(Two, SpokenTwo);
				Check(TEXT("Freeform THEM (slice 2): a contradicted pencil is struck through above what stands, and two files kept side by side are read as such"),
					DrawnStruck != SNullWidget::NullWidget && DrawnPair != SNullWidget::NullWidget && SpokenTwo.Num() == 2 && SpokenTwo[0].Contains(TEXT("Struck: long narrow prints, a long stride apart")) && SpokenTwo[1] == Two.Said
					&& S47Script::LintText(SpokenTwo[0] + TEXT(" ") + SpokenTwo[1]).IsEmpty() && !S47Marginalia::NamesKind(SpokenTwo[0] + TEXT(" ") + SpokenTwo[1]), SpokenTwo.Num() ? SpokenTwo[0] : FString());
				Mx.UnknownPairs.Add(Two);
				// EVIDENCE-DOSSIER slice 3: a named file at HABITS with its sketches, and what is filed in it as one, read with its name first
				FS47NbUnknown Named = Sheet; Named.Name = TEXT("Folded one, in fours"); Named.Stage = TEXT("HABITS"); Named.bFiled = true; Named.StageN = 3; Named.Build = 2; Named.Prints = 2; Named.Hours = { 23, 2 };
				Named.Merged = S47Dossier::MergedLine({ 3 });
				TArray<FString> SpokenNamed;
				const TSharedRef<SWidget> DrawnNamed = UnknownFileBox(Named, SpokenNamed);
				Check(TEXT("Freeform THEM (slice 3): a named file shows its name with its number beside it, a sketch for each stage reached and what is filed in it as one"),
					DrawnNamed != SNullWidget::NullWidget && SpokenNamed.Num() == 1 && SpokenNamed[0].StartsWith(TEXT("Folded one, in fours, UNKNOWN 1. HABITS.")) && SpokenNamed[0].EndsWith(TEXT("Filed in it as one: UNKNOWN 3."))
					&& S47Script::LintText(SpokenNamed[0]).IsEmpty() && !S47Marginalia::NamesKind(SpokenNamed[0]), SpokenNamed.Num() ? SpokenNamed[0] : FString());
			}
			const auto Pencilled = SNew(SS47Notebook).Docs(All).Extras(Mx);
			Pencilled->Show(TEXT("findings")); Pencilled->Section(1);
			Check(TEXT("Freeform WHO & WHAT: PEOPLE and THEM on the two pages, and the scribbles change nothing of what can be chosen"),
				Pencilled->Tab == TEXT("people") && Pencilled->Count() == 1 && Pencilled->RightSlot->GetChildren()->GetChildAt(0) != SNullWidget::NullWidget, Pencilled->Tab);
		}
		Free->Show(TEXT("tasks"));
		Check(TEXT("Freeform NOW: every line of the note is on it (so the note's \"+N more\" are all here), the job cards folded on one line"), Free->Count() == Fx.Now.Num(), FString::FromInt(Free->Count()));
		// TOM-DONE-20261117: without the history the night's one done line is the struck count, last
		Check(TEXT("Freeform NOW: DONE TONIGHT is one struck \"Done tonight: N\" line until the history is shown"), Free->NowRows.Num() && Free->NowRows.Last().Done == 1 && Free->NowRows.Last().Line == INDEX_NONE);
		Free->Choose(3); Free->Activate();
		Check(TEXT("Freeform NOW: the job cards' line opens them under it (the filed one waits for the history)"), Free->Count() == Fx.Now.Num() + 2 && Free->NowRows[4].Item == 0, FString::FromInt(Free->Count()));
		Free->Section(1);
		Check(TEXT("Freeform NOW: with the history, the filed card too"), Free->Count() == Fx.Now.Num() + 3, FString::FromInt(Free->Count()));
		Free->Choose(0);
		Check(TEXT("Freeform NOW: the next step first, the night's done lines last, struck"), Free->X.Now[Free->NowRows[0].Line].Group == TEXT("next") && Free->X.Now[Free->NowRows.Last().Line].bDone);
		// D45-20261110 (Tom: a plain to-do list by importance): the heads in order, NOW first when something new is on it (also when the
		// field guide was the page used last), and the field guide's first entry, tonight's list, turns to NOW.
		Check(TEXT("Freeform NOW: the heads are DO FIRST, TONIGHT, WHEN YOU CAN and DONE TONIGHT"), NowHead(TEXT("first")) == TEXT("DO FIRST") && NowHead(TEXT("tonight")) == TEXT("TONIGHT")
			&& NowHead(TEXT("later")) == TEXT("WHEN YOU CAN") && NowHead(TEXT("done")) == TEXT("DONE TONIGHT") && NowHead(TEXT("next")).IsEmpty());
		{
			FS47NbExtras Nx = Fx;
			Nx.Now = { Line(TEXT("first"), TEXT("FEEDER: Power is out.")), Line(TEXT("tonight"), TEXT("BEARING SLIP: New circle on your map.")), Line(TEXT("later"), TEXT("STATION GOAL: Array 19 of 27.")),
				Line(TEXT("done"), TEXT("OPS: One job card registered and filed."), true) };
			Nx.Now[1].bNew = true; Nx.Now[1].Key = TEXT("d45-selftest:slip");
			Nx.GuideEntries = { { TEXT("guide:records"), TEXT("Records"), TEXT("Keep originals.") } };
			FS47NbExtras Looked = Nx; Looked.Now[1].bNew = false;
			Check(TEXT("Freeform: the notebook opens on NOW when something new is on it, even after the field guide; otherwise where it was left"),
				OpenOn(Nx, TEXT("guide")) == TEXT("tasks") && OpenOn(Looked, TEXT("guide")) == TEXT("guide") && OpenOn(FS47NbExtras(), TEXT("map")) == TEXT("map"));
			const auto Ranked = SNew(SS47Notebook).Docs(All).Extras(Nx);
			Ranked->Show(TEXT("guide")); Ranked->Choose(0); Ranked->Activate();
			Check(TEXT("Freeform field guide: no copy of tonight's list; its entries stay entries (TASKS-TEN change 5)"), Ranked->Tab == TEXT("guide"), Ranked->Tab);
		}
		// NOTEBOOK-20261118: NOW's SEEN AND HEARD TONIGHT under its own head, Enter opens EVENTS and never pins; WHAT on THEM's page
		{
			FS47NbExtras Mx = Fx;
			Mx.bEvents = true; Mx.EventKinds = { TEXT("lights"), TEXT("sounds"), TEXT("figure") }; Mx.EventPhrases = { TEXT("Low and slow.") };
			int32 RecordedKind = INDEX_NONE, RecordedPhrase = INDEX_NONE;
			Mx.OnLogEvent = [&](int32 Kind, int32 Phrase) { RecordedKind = Kind; RecordedPhrase = Phrase; return true; };
			Mx.Now = { Line(TEXT("next"), TEXT("OPS: 2 job cards up.")), Line(TEXT("met"), TEXT("00:30  SARO: Something heavy on the roof")) };
			Mx.Now[1].Key = TEXT("met:1"); Mx.Now[1].bSummary = true;
			bool bPinned = false; Mx.OnPin = [&bPinned](const FString&, const FString&) { bPinned = true; };
			Mx.What = { { TEXT("kinds"), TEXT("CE-2"), TEXT("A close encounter of the second kind."), TEXT("1 record, night 3.") }, { TEXT("places"), TEXT("Remote feeder"), FString(), TEXT("Once, night 3.") } };
			const auto Met = SNew(SS47Notebook).Docs(All).Extras(Mx);
			Met->Show(TEXT("tasks")); Met->Choose(1);
			const bool bPinRefused = !Met->PinChosen();
			Met->Activate();
			Check(TEXT("Freeform NOW: SEEN AND HEARD TONIGHT has its head; its line opens EVENTS and is never pinned"), NowHead(TEXT("met")) == TEXT("SEEN AND HEARD TONIGHT") && bPinRefused && !bPinned && Met->Tab == TEXT("events"), Met->Tab);
			Met->Show(TEXT("findings"));
			const auto MetKey = [&](const FKey& K) { Met->OnKeyDown(FGeometry(), FKeyEvent(K, FModifierKeysState(), 0, false, 0, 0)); };
			MetKey(EKeys::Comma);
			const bool bWho = Met->Tab == TEXT("people");
			MetKey(EKeys::Gamepad_LeftThumbstick);
			Check(TEXT("Freeform: keyboard and controller cycle through Who & what and Events"), bWho && Met->Tab == TEXT("events"), Met->Tab);
			// NOTEBOOK-R2-20261119: EVENTS opens on its log, nothing to choose; A (+ LOG) opens the form, B goes back, A again
			const bool bLogFirst = !Met->bEvForm && Met->Count() == 0;
			MetKey(EKeys::Gamepad_FaceButton_Bottom);
			const bool bFormOpens = Met->bEvForm && Met->Count() == 3 + 1 + 1;
			MetKey(EKeys::Gamepad_FaceButton_Right);
			const bool bBack = !Met->bEvForm && Met->Tab == TEXT("events");
			MetKey(EKeys::Gamepad_FaceButton_Bottom);
			Check(TEXT("Freeform EVENTS: the log first; + LOG (A) opens the form, B back to the log"), bLogFirst && bFormOpens && bBack && Met->bEvForm);
			MetKey(EKeys::Gamepad_DPad_Down);
			MetKey(EKeys::Gamepad_FaceButton_Bottom);
			MetKey(EKeys::Gamepad_DPad_Down);
			MetKey(EKeys::Gamepad_FaceButton_Bottom);
			MetKey(EKeys::Gamepad_DPad_Down);
			MetKey(EKeys::Gamepad_FaceButton_Bottom);
			Check(TEXT("Freeform: controller records an observation from its type and note"), RecordedKind == 2 && RecordedPhrase == 0 && Met->EvDone == TEXT("Observation recorded.") && !Met->bEvForm, Met->EvDone);
			Met->Show(TEXT("people"));
			Check(TEXT("Freeform WHO & WHAT: THEM's page holds WHAT (the kinds and places met) when no box is pencilled yet"), Met->WhatShown == 2, FString::FromInt(Met->WhatShown));
		}
		// NOTEBOOK-R2-20261119 (critic round 2): NOW one instruction: YOUR OWN TIME and the OPEN MATTERS one «+N more» line (a pinned or a new
		// one stays out), Enter opens and folds it; the kit with what needs the player first; NEW and the red counts from the read marks,
		// a paper chosen is read; the EVENTS lines new until shown
		{
			FS47NbExtras Ox = Fx;
			Ox.Now = { Line(TEXT("next"), TEXT("TRACKING: Point the array.")), Line(TEXT("work"), TEXT("ALDERETE PLACE: the fix points.")), Line(TEXT("own"), TEXT("S-05: Diagnose at ARRAY.")),
				Line(TEXT("own"), TEXT("STATION GOAL: Array 11 of 27.")), Line(TEXT("matter:cases"), TEXT("CASE: VISITORS AROUND THE BASE.")), Line(TEXT("matter:cases"), TEXT("CASE: OUT ON THE LAND.")) };
			Ox.Now[3].bPinned = true; Ox.Now[3].Key = TEXT("r2:goal");
			const auto Folded = SNew(SS47Notebook).Docs(All).Extras(Ox);
			Folded->Show(TEXT("tasks"));
			const bool bOne = Folded->Count() == 4 && Folded->NowRows[2].More == 3 && Folded->NowRows[3].Line == 3;
			Folded->Choose(2); Folded->Activate();
			const bool bOpened = Folded->Count() == 7 && Folded->NowRows[2].More == 3 && Folded->NowRows[3].Line == 2;
			Folded->Choose(2); Folded->Activate();
			Check(TEXT("Freeform NOW (R2): own time and open matters one «+N more» line, the pinned one out of it; Enter opens and folds"), bOne && bOpened && Folded->Count() == 4, FString::FromInt(Folded->Count()));
			Check(TEXT("Freeform NOW (R2): the more line is never pinned and follows nothing"), !Folded->PinChosen() && !Folded->ChosenWork());

			FS47NbExtras Kx; Kx.bFreeform = true;
			FS47KitItem Lamp{ TEXT("Flashlight"), TEXT("Lamp."), TEXT("Off / 80%"), TEXT("flashlight"), FString() }; Lamp.Group = TEXT("ON ME");
			FS47KitItem Plaster{ TEXT("Casting plaster"), TEXT("Bag."), TEXT("No plaster (Caliche Feed & Hardware, 7 AM to 6 PM)"), FString(), FString() }; Plaster.Group = TEXT("FIELD CASE");
			FS47KitItem Fuel{ TEXT("Vehicle fuel"), TEXT("Tank."), TEXT("0.5 / 4"), FString(), FString() }; Fuel.Group = TEXT("IN THE TRUCK");
			FS47KitItem Full = Fuel; Full.Name = TEXT("Vehicle fuel"); Full.State = TEXT("3.0 / 4");
			Kx.Kit = TArray<FS47KitItem>{ Lamp, Plaster, Fuel };
			const auto Kit = SNew(SS47Notebook).Docs(All).Extras(Kx);
			Check(TEXT("Freeform kit (R2): what needs you now first (run out, tank low), each keeping where it is kept"), Kit->KitNeeds.Num() == 3 && Kit->KitNeeds[0] && Kit->KitNeeds[1] && !Kit->KitNeeds[2]
				&& (*Kit->X.Kit)[0].Name == TEXT("Casting plaster") && (*Kit->X.Kit)[1].Group == TEXT("IN THE TRUCK") && (*Kit->X.Kit)[2].Name == TEXT("Flashlight") && !KitNeedsYou(Full));

			TSet<FString> ReadIds;
			FS47NbExtras Rx = Fx;
			Rx.EntryRead = [&ReadIds](const FString& Id) { return ReadIds.Contains(Id); };
			Rx.MarkRead = [&ReadIds](const FString& Id) { ReadIds.Add(Id); };
			Rx.bEvents = true;
			FS47NbEvent Ev; Ev.When = TEXT("SAT MAY 3 23:10"); Ev.Place = TEXT("Control room"); Ev.Kind = TEXT("signal"); Ev.Text = TEXT("R2 selftest: three short pulses, then the same three again.");
			Rx.Events = { Ev };
			S47TonightNote::Seen().Keys.Remove(EventKey(Ev));
			const auto Fresh = SNew(SS47Notebook).Docs(All).Extras(Rx);
			Fresh->Show(TEXT("papers"));
			const int32 PapersBefore = Fresh->Unread(TEXT("papers")), KnowBefore = Fresh->Unread(TEXT("knowledge"));
			Fresh->Choose(1);
			const bool bChosenRead = Fresh->Unread(TEXT("papers")) == PapersBefore - 1 && ReadIds.Contains(Fresh->Papers[1].Id) && !ReadIds.Contains(Fresh->Papers[0].Id);
			Fresh->Show(TEXT("events"));
			Check(TEXT("Freeform (R2): unread counts from the read marks, a paper chosen is read, the first one shown is not; EVENTS' lines new until shown"),
				PapersBefore == 4 && KnowBefore == 1 + 1 && bChosenRead && Fresh->Unread(TEXT("events")) == 0 && Fresh->Unread(TEXT("knowledge")) == 1,
				FString::Printf(TEXT("%d %d %d"), PapersBefore, KnowBefore, Fresh->Unread(TEXT("knowledge"))));
			S47TonightNote::Seen().Keys.Remove(EventKey(Ev));
			const FString FlatEvent = Flatten(TEXT("The east door was tried from outside, twice."));
			Check(TEXT("Freeform (R2): an EVENTS line found again in a field record (the same facts) is matched, another is not"),
				Echoes(FlatEvent, Flatten(TEXT("At 23:10 the east door was tried from outside, twice"))) && !Echoes(FlatEvent, Flatten(TEXT("Dr. Ward on the phone: the weekly sheet by Friday"))) && !Echoes(Flatten(TEXT("Off.")), Flatten(TEXT("Off watch 22:00"))));
		}
		// NOTEBOOK-NOW-20261122 (A16): NOW's next step as the note to self at the top is that row (chosen first, as many rows to choose as
		// before); the book worn to week 4 after a scare builds every page with its rings, its pencil and its false starts, and adds
		// nothing to choose; Story's book and week 1 stay clean
		{
			FS47NbExtras Ux = Fx;
			Ux.Now = { Line(TEXT("next"), TEXT("BEARING SLIP: New circle on your map.")), Line(TEXT("work"), TEXT("PHOTO LAB: Develop your exposed film.")),
				Line(TEXT("follow"), TEXT("WORTH A LOOK: The remote feeder on the county road.")), Line(TEXT("follow"), TEXT("REPORTED: Lights over the north ridge.")), Line(TEXT("done"), TEXT("OPS: One job card filed."), true) };
			Ux.Now[0].Why = TEXT("BEARING SLIP / New circle on your map, 1.2 miles south-southwest of SARO. Drive out and look before noon.");
			Ux.Now[0].Where = TEXT("1.2 miles south-southwest of SARO"); Ux.Now[0].Tag = TEXT("THE LAND / until noon / unknown"); Ux.Now[0].Key = TEXT("a16:slip");
			Ux.Now[1].Key = TEXT("a16:lab"); Ux.Now[2].Key = TEXT("a16:feeder"); Ux.Now[3].Key = TEXT("a16:ridge");
			FS47NbExtras Clean = Ux;
			Ux.UneaseDay = Ux.UneaseNight = 25; Ux.UneaseSeed = 47u;
			FS47NbScare Fright; Fright.Night = 25; Fright.Clock = 24 * 86400. + (26. + 14. / 60.) * 3600.; Fright.Kind = TEXT("figure");
			Ux.Scares = { Fright };
			const auto Worn = SNew(SS47Notebook).Docs(All).Extras(Ux);
			const auto Fresh = SNew(SS47Notebook).Docs(All).Extras(Clean);
			Worn->Show(TEXT("tasks")); Fresh->Show(TEXT("tasks"));
			Check(TEXT("NOW (A16): the note to self is the next step's own row, chosen first; nothing to choose added or lost"),
				Worn->Count() == Fresh->Count() && Worn->Entries.Num() == Worn->Count() && Fresh->Entries.Num() == Fresh->Count() && Worn->Chosen() == 0
				&& Worn->X.Now[Worn->NowRows[0].Line].Group == TEXT("next") && !S47NbUnease::DoThisLine(Worn->X.Now[Worn->NowRows[0].Line]).IsEmpty(),
				FString::Printf(TEXT("%d %d %d"), Worn->Count(), Fresh->Count(), Worn->Entries.Num()));
			const bool bWorn = !S47NbUnease::UneaseOn() || (Worn->Unease.IsValid() && Worn->Unease->Rings.Num() >= 1 && Worn->Unease->Marks.Num() >= 1 && Worn->Unease->Struck >= 1);
			const TSharedRef<SS47Notebook> StoryBook = SNew(SS47Notebook).Docs(All).Extras(FS47NbExtras());
			const bool bWeekOne = S47NbUnease::Make(5, 5, 47u, {}).IsClean();
			Check(TEXT("NOW (A16): week 4 after a scare: rings, the hour in the margin and false starts; week 1 and Story clean"),
				bWorn && bWeekOne && Fresh->Unease.IsValid() && StoryBook->Unease.IsValid() && StoryBook->Unease->IsClean());
			FString Last;
			for (const FString& Page : Worn->Order) { Worn->Show(Page); Worn->BuildRight(); Last = Worn->Tab; }
			Check(TEXT("NOW (A16): the worn book opens every page"), Last == Worn->Order.Last() && Worn->LeftSlot.IsValid(), Last);
			GNbHandShake = 0.f;
		}
		bool bLint = true;
		for (const FS47NbNowLine& N : Fx.Now) bLint &= S47Script::LintText(N.Text).IsEmpty();
		for (const FS47PersonCard& Pc : *Fx.People) bLint &= S47Script::LintText(Pc.Name + TEXT(" ") + Pc.Role + TEXT(" ") + Pc.Note).IsEmpty();
		for (const FS47Doc& D : Free->Findings) bLint &= S47Script::LintText(ShownTitle(D, true) + TEXT(" ") + ShownPage(D, true)).IsEmpty();
		Check(TEXT("Freeform: the lines NOW, WHO & WHAT and the field records show keep to the spoiler limits"), bLint);
		const auto Story = SNew(SS47Notebook).Docs(All).Extras(FS47NbExtras());
		Check(TEXT("Story's book is as it was: every paper, field records among them"), Story->Papers.Num() == All.Num() - 1 && Story->Findings.Num() == 4, FString::FromInt(Story->Papers.Num()));
	}
	Nb->Show(TEXT("kit")); Nb->Show(TEXT("map"));
	Check(TEXT("map clears the previous left page"), Nb->LeftSlot->GetChildren()->GetChildAt(0) == SNullWidget::NullWidget);
	// Xbox uses the same selected entries, tab state and callbacks as the keyboard.
	Nb->Show(TEXT("tasks")); Key(EKeys::Gamepad_RightShoulder);
	Check(TEXT("RB turns to the next tab without opening the board"), Nb->Tab == TEXT("findings") && Boards == 0);
	Key(EKeys::Gamepad_LeftShoulder);
	Check(TEXT("LB returns to the previous tab"), Nb->Tab == TEXT("tasks"));
	Nb->Show(TEXT("papers")); Nb->Choose(0); Key(EKeys::Gamepad_DPad_Right);
	Opened.Empty(); Key(EKeys::Gamepad_FaceButton_Bottom);
	Check(TEXT("D-pad and A open the selected paper"), Nb->Chosen() == 1 && Opened == TEXT("s03log"));
	Key(EKeys::Gamepad_DPad_Left);
	Check(TEXT("D-pad returns to the first paper"), Nb->Chosen() == 0);
	Nb->Album = FS47AlbumView(); Nb->Album->Shots = { { TEXT("one"), FString(), TEXT("One"), FString() }, { TEXT("two"), FString(), TEXT("Two"), FString() } };
	Nb->Show(TEXT("photos")); Nb->ShowBig(0); Key(EKeys::Gamepad_RightShoulder);
	Check(TEXT("RB pages a large print without turning notebook tabs"), Nb->Big == 1 && Nb->Tab == TEXT("photos"));
	Key(EKeys::Gamepad_FaceButton_Right);
	Check(TEXT("B puts a large print back in the album"), Nb->Big == INDEX_NONE && Nb->Tab == TEXT("photos"));
	Key(EKeys::Gamepad_FaceButton_Top);
	Check(TEXT("Y opens the board once"), Boards == 1);
	{
		int32 PostersOpened = 0;
		FS47NbExtras Px = Ex;
		Px.bFreeform = true;
		Px.Album = FS47AlbumView();
		Px.Album->HasPosters = [] { return true; };
		Px.Album->OnPosters = [&PostersOpened] { ++PostersOpened; };
		const auto FreeAlbum = SNew(SS47Notebook).Tasks(T).Docs({ Log }).Extras(Px);
		FreeAlbum->Show(TEXT("photos"));
		FreeAlbum->OnKeyDown(FGeometry(), FKeyEvent(EKeys::Gamepad_FaceButton_Top, FModifierKeysState(), 0, false, 0, 0));
		Check(TEXT("Xbox Y opens YOUR POSTERS from the Freeform album"), PostersOpened == 1);
	}
	// CONTROLS: the keys as bound, and the page built again when one changes
	{
		const TSharedPtr<FJsonObject> Keys = S47Keys::Save();
		S47Keys::ResetAll();
		auto Row = [](const FCtlPage& Pg, int32 G, int32 R) { return Pg.Groups.IsValidIndex(G) && Pg.Groups[G].Rows.IsValidIndex(R) ? Pg.Groups[G].Rows[R].Key + TEXT(" | ") + Pg.Groups[G].Rows[R].Value : FString(); };
		auto Has = [](const FCtlPage& Pg, const FString& Want) { for (const FCtlGroup& Gr : Pg.Groups) for (const TPair<FString, FString>& R : Gr.Rows) if (R.Key + TEXT(" | ") + R.Value == Want) return true; return false; };
		const FCtlPage Desk = Controls(false);
		const FCtlPage Pad = Controls(false, true);
		Check(TEXT("controls: Xbox has camera, trigger and driving help"), Pad.Title == TEXT("Controller") && Has(Pad, TEXT("X / RT | Raise or lower the camera / shutter while raised.")) && Has(Pad, TEXT("RT / LT | Throttle / brake or reverse.")));
		Check(TEXT("controls: the walk keys as the web has them"), Row(Desk, 0, 0) == TEXT("W A S D, arrows | Walk. Shift: run."), Row(Desk, 0, 0));
		Check(TEXT("controls: the notebook's keys as the web has them"), Has(Desk, TEXT("Tab, N | The notebook. M: its map. I: the kit. H: these controls.")));
		Check(TEXT("controls: Space both jump and shutter"), Has(Desk, TEXT("Space | Jump. With the camera raised: the shutter.")));
		// M7-HUD-20261109: X throws (and the stones), U the field recorder, Z the counter, as S47Keys binds them
		auto KeyOf = [](const FCtlPage& Pg, const TCHAR* Starts) { for (const FCtlGroup& Gr : Pg.Groups) for (const TPair<FString, FString>& R : Gr.Rows) if (R.Value.StartsWith(Starts)) return R.Key; return FString(); };
		Check(TEXT("controls: throw, the stones and the pocket"), KeyOf(Desk, TEXT("Hold to throw")).StartsWith(TEXT("X")) && KeyOf(Desk, TEXT("Hold to throw")).Contains(TEXT("Mouse")), KeyOf(Desk, TEXT("Hold to throw")));
		Check(TEXT("controls: the field recorder"), KeyOf(Desk, TEXT("The field recorder")) == TEXT("U") && S47Keys::Is(TEXT("tape"), EKeys::U), KeyOf(Desk, TEXT("The field recorder")));
		Check(TEXT("controls: the counter"), KeyOf(Desk, TEXT("The Geiger counter")) == TEXT("Z") && S47Keys::Is(TEXT("counter"), EKeys::Z), KeyOf(Desk, TEXT("The Geiger counter")));
		Nb->Show(TEXT("controls"));
		S47Keys::Bind(TEXT("forward"), 0, EKeys::I);
		S47Keys::Bind(TEXT("map"), 0, EKeys::K);
		S47Keys::Bind(TEXT("shutter"), 0, EKeys::G);
		const FCtlPage Now = Controls(false);
		Check(TEXT("controls: a walk key rebound"), Row(Now, 0, 0) == TEXT("I A S D, arrows | Walk. Shift: run."), Row(Now, 0, 0));
		Check(TEXT("controls: the kit's old key goes to the walk"), Has(Now, TEXT("Tab, N | The notebook. K: its map. W: the kit. H: these controls.")), Row(Now, 0, 9));
		Check(TEXT("controls: the shutter apart from the jump"), Has(Now, TEXT("G | The shutter, with the camera raised.")) && Has(Now, TEXT("Space | Jump.")));
		Check(TEXT("controls: keyboard rebinds preserve fixed Xbox aliases"), S47Keys::Is(TEXT("shutter"), EKeys::Gamepad_RightTrigger) && S47Keys::Is(TEXT("notebook"), EKeys::Gamepad_LeftShoulder) && S47Keys::KeysOf(TEXT("notebook")).Contains(EKeys::Gamepad_Special_Left));
		Check(TEXT("controls: the truck's throttle"), Row(Now, 1, 0) == TEXT("I, S | Throttle and brake. S at a stop: reverse."), Row(Now, 1, 0));
		Check(TEXT("controls: the page knows the keys moved"), Nb->KeysShown != S47Keys::Changes());
		S47Keys::Load(Keys);
	}
	{
		// FIELDNOTEBOOK-ART-20261118: the pictures resolve to brushes when they are staged, the flat look stays when they are not, a book
		// in other proportions is left out, the Kit drawings come by stable id, and the open tab (only it) gets the dark sheet
		const FString Root = FPaths::ProjectSavedDir() / TEXT("S47NotebookArtTest");
		const FString NoneDir = Root / TEXT("none"), HaveDir = Root / TEXT("have"), OddDir = Root / TEXT("odd");
		IFileManager::Get().DeleteDirectory(*Root, false, true);
		auto WritePng = [](const FString& Path, int32 Wd, int32 Ht)
		{
			TArray<FColor> Px;
			Px.Init(FColor(170, 210, 230, 255), Wd * Ht);
			TArray64<uint8> Png;
			FImageUtils::PNGCompressImageArray(Wd, Ht, Px, Png);
			return Png.Num() > 0 && FFileHelper::SaveArrayToFile(Png, *Path);
		};
		bool bWrote = true;
		for (const TCHAR* N : { TEXT("nb_paper"), TEXT("nb_tab"), TEXT("nb_tab_on"), TEXT("nb_evidence"), TEXT("nb_note"), TEXT("nb_postit"), TEXT("nb_tape"), TEXT("nb_clip"),
			TEXT("nb_flashlight"), TEXT("field_notebook_flashlight"), TEXT("field_notebook_kit_truck_tires"), TEXT("pencil_nb_flashlight"), TEXT("pencil_field_notebook_flashlight") })
			bWrote &= WritePng(HaveDir / N + TEXT(".png"), 16, 8);
		bWrote &= WritePng(HaveDir / TEXT("nb_book_left.png"), 74, 100) && WritePng(HaveDir / TEXT("nb_book_right.png"), 74, 100);
		bWrote &= WritePng(OddDir / TEXT("nb_book_left.png"), 50, 50) && WritePng(OddDir / TEXT("nb_book_right.png"), 50, 50);
		Check(TEXT("art: the test pictures written"), bWrote);
		const TSharedRef<const FS47NbArt> Absent = FS47NbArt::Load(NoneDir), Present = FS47NbArt::Load(HaveDir), OtherBook = FS47NbArt::Load(OddDir);
		Check(TEXT("art: none staged, nothing resolves"), !Absent->Book() && !Absent->Paper && !Absent->Tab && !Absent->TabOn && !Absent->Evidence && !Absent->Note && !Absent->PostIt
			&& !Absent->Tape && !Absent->Clip && !Absent->Flashlight && !Absent->Icon(TEXT("flashlight")));
		auto Resolves = [](const FSlateBrush& B, const UTexture2D* T) { return T && B.GetResourceObject() == T && B.ImageSize.X > 0 && B.ImageSize.Y > 0; };
		Check(TEXT("art: staged, every brush resolves"), Present->Book() && Resolves(Present->BookLB, Present->BookL) && Resolves(Present->BookRB, Present->BookR)
			&& Resolves(Present->PaperB, Present->Paper) && Resolves(Present->TabB, Present->Tab) && Resolves(Present->TabOnB, Present->TabOn) && Resolves(Present->EvidenceB, Present->Evidence)
			&& Resolves(Present->NoteB, Present->Note) && Resolves(Present->PostItB, Present->PostIt) && Resolves(Present->TapeB, Present->Tape) && Resolves(Present->ClipB, Present->Clip)
			&& Present->Flashlight && Present->BookLB.DrawAs == ESlateBrushDrawType::Box && Present->TabB.DrawAs == ESlateBrushDrawType::Box);
		Check(TEXT("art: the book's halves keep its height"), FMath::IsNearlyEqual(float(Present->BookLB.ImageSize.Y), S47Game::P(FS47NbArt::H), 0.5f) && FMath::IsNearlyEqual(float(Present->BookRB.ImageSize.Y), S47Game::P(FS47NbArt::H), 0.5f)
			&& FMath::IsNearlyEqual(FS47NbArt::X + FS47NbArt::PageL * FS47NbArt::K, 172.f, 0.01f) && FMath::IsNearlyEqual(FS47NbArt::X + FS47NbArt::W - (FS47NbArt::PxW - FS47NbArt::PageR) * FS47NbArt::K, 1428.f, 0.01f));
		Check(TEXT("art: the pages stop short of the rings"), FS47NbArt::SpineInL > 15.f && FS47NbArt::SpineInL < 25.f && FS47NbArt::SpineInR > 15.f && FS47NbArt::SpineInR < 25.f,
			FString::Printf(TEXT("%.1f / %.1f"), FS47NbArt::SpineInL, FS47NbArt::SpineInR));
		Check(TEXT("art: a book in other proportions is left out"), !OtherBook->Book());
		UTexture2D* Tires = Present->Icon(TEXT("kit:truck_tires"));
		Check(TEXT("art: Kit drawings by stable id, kept, a miss is none"), Tires && Present->Icon(TEXT("kit:truck_tires")) == Tires && Present->Icon(TEXT("flashlight")) && !Present->Icon(TEXT("no_such_thing")) && !Present->Icon(FString()));

		{
			// NOTEBOOK-ICONS-20261123: PencilIcons 1 picks the pencil sketch where one is staged, falls back to the old drawing where not; 0 is the old look
			IConsoleVariable* Pencil = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.notebook.PencilIcons"));
			const int32 Was = Pencil ? Pencil->GetInt() : 1;
			if (Pencil) Pencil->Set(1, ECVF_SetByCode);
			UTexture2D* LampOn = Present->Lamp(); UTexture2D* LampSketch = Present->FlashlightPencil;
			UTexture2D* IconOn = Present->Icon(TEXT("flashlight")); UTexture2D* IconTires = Present->Icon(TEXT("kit:truck_tires"));
			if (Pencil) Pencil->Set(0, ECVF_SetByCode);
			UTexture2D* LampOff = Present->Lamp(); UTexture2D* IconOff = Present->Icon(TEXT("flashlight"));
			if (Pencil) Pencil->Set(Was, ECVF_SetByCode);
			Check(TEXT("art: PencilIcons 1 draws the sketch where staged, the old drawing where not, 0 is the old look"), Pencil && LampSketch && LampOn == LampSketch && LampOff == Present->Flashlight
				&& IconOn && IconOff && IconOn != IconOff && IconTires == Tires && Absent->Lamp() == nullptr);
		}

		FS47NbExtras Ax; Ax.bFreeform = true;
		FS47KitItem Lamp{ TEXT("Flashlight"), TEXT("From the seat. F switches it."), TEXT("Off / 80%"), TEXT("flashlight"), FString() }; Lamp.Group = TEXT("ON ME"); Lamp.Id = TEXT("flashlight");
		FS47KitItem Fitted{ TEXT("Mud-and-sand tires"), TEXT("Fitted."), TEXT("Fitted"), FString(), FString() }; Fitted.Group = TEXT("IN THE TRUCK"); Fitted.Id = TEXT("kit:truck_tires");
		FS47KitItem Stranger{ TEXT("A thing"), TEXT("Unknown."), FString(), FString(), FString() }; Stranger.Group = TEXT("AT SARO"); Stranger.Id = TEXT("no_such_thing");
		Ax.Kit = TArray<FS47KitItem>{ Lamp, Fitted, Stranger };
		ArtOverride = Present;
		const TSharedRef<SS47Notebook> Drawn = SNew(SS47Notebook).Docs({ Log }).Extras(Ax);
		ArtOverride = Absent;
		const TSharedRef<SS47Notebook> Flat = SNew(SS47Notebook).Docs({ Log }).Extras(Ax);
		ArtOverride.Reset();
		Check(TEXT("art: each notebook keeps the pictures it opened with"), Drawn->Art == TSharedPtr<const FS47NbArt>(Present) && Flat->Art == TSharedPtr<const FS47NbArt>(Absent));
		auto OnTabs = [](const SS47Notebook& N, const FS47NbArt& A)
		{
			int32 On = 0; FString Which;
			for (const FString& Id : N.Order) if (N.TabBrush(Id, FLinearColor::White) == &A.TabOnB) { ++On; Which = Id; }
			return FString::Printf(TEXT("%d %s"), On, *Which);
		};
		Drawn->Show(TEXT("kit")); Flat->Show(TEXT("kit"));
		Check(TEXT("art: one dark tab, the open one"), OnTabs(*Drawn, *Present) == TEXT("1 kit"), OnTabs(*Drawn, *Present));
		Check(TEXT("art: the other tabs on the manila sheet, untinted"), Drawn->TabBrush(TEXT("map"), FLinearColor::White) == &Present->TabB && Drawn->TabTint(TEXT("map")) == FLinearColor::White && Drawn->TabTint(TEXT("kit")) == FLinearColor::White);
		Drawn->OnKeyDown(FGeometry(), FKeyEvent(EKeys::E, FModifierKeysState(), 0, false, 0, 0));
		Check(TEXT("art: the dark sheet follows E"), OnTabs(*Drawn, *Present) == TEXT("1 map"), OnTabs(*Drawn, *Present));
		Drawn->Show(TEXT("kit"));
		Check(TEXT("art: flat tabs without the pictures, the open one dark blue"), OnTabs(*Flat, *Absent) == TEXT("0 ")
			&& Flat->TabBrush(TEXT("kit"), C(0xcfbfa9)) == S47Game::Box(C(0x273653), C(0x281d15, 0.46f), 1.f, 4.f) && Flat->TabBrush(TEXT("map"), C(0xe0c27a)) == S47Game::Box(C(0xe0c27a), C(0x281d15, 0.46f), 1.f, 4.f));
		bool bIcon = false, bFlatIcon = true, bNoIcon = true;
		UTexture2D* Got = Drawn->KitPicture(Fitted, &bIcon);
		Flat->KitPicture(Fitted, &bFlatIcon);
		Drawn->KitPicture(Stranger, &bNoIcon);
		Check(TEXT("art: the Kit page draws by id, the old drawing otherwise"), bIcon && Got == Tires && !bFlatIcon && !bNoIcon && !Flat->KitPicture(Stranger));
		Drawn->Choose(0); Drawn->BuildRight(); Flat->Choose(0); Flat->BuildRight();
		Check(TEXT("art: the lamp's page is built either way"), Drawn->Chosen() == 0 && Flat->Chosen() == 0 && IsLamp(Lamp) && !IsLamp(Fitted));
		FLampNow L;
		if (!LampNow(L)) Check(TEXT("art: the lamp's line as given while no lamp is in hand"), LampLine(Lamp) == TEXT("Off / Fresh"), LampLine(Lamp));
		else Check(TEXT("art: the lamp's line live"), LampLine(Lamp).StartsWith(L.bOn ? TEXT("On") : L.bCharging ? TEXT("Charging") : TEXT("Off")), LampLine(Lamp));
		Check(TEXT("lamp: the battery in words, no percentage"), FString(BatteryWord(100)) == TEXT("Fresh") && FString(BatteryWord(55)) == TEXT("Good") && FString(BatteryWord(20)) == TEXT("Weak")
			&& FString(BatteryWord(3)) == TEXT("Dying") && NoPercent(TEXT("Charging / 39%")) == TEXT("Charging / Weak") && NoPercent(TEXT("It runs. Battery 80%. Dry cells: 2.")) == TEXT("It runs. Battery fresh. Dry cells: 2.")
			&& !LampLine(Lamp).Contains(TEXT("%")), NoPercent(TEXT("It runs. Battery 80%. Dry cells: 2.")));
		Drawn->Show(TEXT("papers")); Flat->Show(TEXT("papers"));
		Check(TEXT("art: the originals on the sheet or the paper, scrolling"), Drawn->Count() == 1 && Flat->Count() == 1 && Drawn->RightScroll.IsValid() && Flat->RightScroll.IsValid());
		IFileManager::Get().DeleteDirectory(*Root, false, true);
	}
	return bOk;
}
