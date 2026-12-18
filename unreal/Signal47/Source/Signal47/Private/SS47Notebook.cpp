#include "SS47Notebook.h"
#include "SS47NotebookInternal.h"


// FIELDNOTEBOOK-ART-20261118 (Docs/Design/World/FieldNotebook/DESIGN.md, INVENTAR.md, TIL_CLAUDE.md): the notebook's pictures as
// Tools/webexport/fieldnotebook_art.py stages them into Content/WebData/art (ignored by Git, staged as UFS like the kit drawings), read
// once a session as textures (S47Image::FromFile, kept for the session) with their brushes made once here. Each picture that is not
// there leaves the flat drawing it would replace; the book needs both halves in the staged proportions.
// NOTEBOOK-2-20261123 (the TODO's larger suggestions, «skarpere bokoppslag for 1440p og 4K»): the book's pictures are drawn at up to
namespace S47NotebookLocal
{
bool bForcePencilIcons = true;
UTexture2D* NbSharpen(UTexture2D* T)
{
	if (!T) return T;
	T->Filter = TF_Bilinear;
	T->AddressX = TA_Clamp;
	T->AddressY = TA_Clamp;
	T->NeverStream = true;
	T->UpdateResource();
	return T;
}

}
TSharedPtr<const FS47NbArt> SS47Notebook::ArtOverride;

namespace S47NotebookLocal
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
	TSharedRef<STextBlock> NbShaken(const TSharedRef<STextBlock>& T, const FString& Words, float Part)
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
	TSharedRef<STextBlock> Inked(const FString& S, float Px, const FLinearColor& Col)
	{
		using namespace S47Game;
		return NbShaken(SNew(STextBlock).Text(FText::FromString(S)).Font(Hand(Px)).ColorAndOpacity(Col).AutoWrapText(true).LineHeightPercentage(LinePercent(Hand(Px), 34)), S);
	}
	TSharedRef<STextBlock> Typed(const FString& S, float Px, const FLinearColor& Col, float Pitch)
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

	FCtlPage Controls(bool bPhone, bool bPad)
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
	FString KindWord(const FS47Doc& D, bool bFreeform)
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
	FString ShownPage(const FS47Doc& D, bool bFreeform)
	{
		const bool bTidy = D.Kind == TEXT("fieldnote") && !D.Stamp.IsEmpty();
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

using namespace S47NotebookLocal;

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
	TSet<FString>& Seen() { static TSet<FString> S; return S; }
	bool Fresh(const S47FieldMap::FSlipCircle& C) { return !C.bChecked && !C.bEmpty && !C.bMissed && (C.Label.StartsWith(TEXT("Fix")) || S47FieldMap::IsBurstCircle(C)); }
	FString Key(const S47FieldMap::FSlipCircle& C) { return FString::Printf(TEXT("%s@%.0f,%.0f"), *C.Label, C.X, C.Z); }
	bool Pending(const FS47NbExtras& Ex)
	{
		if (!Ex.Map.IsSet()) return false;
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

