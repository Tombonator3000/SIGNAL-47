#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Types/ISlateMetaData.h"
#include "Widgets/SWidget.h"

class US47UI;
class UTexture2D;
struct FSlateBrush;

// UI.ts descriptionReadings finds a panel's descriptions by their classes (.lp-text, .lp-small, .lp-q,
// .lp-paper p, .lp-steps span, .lp-card span); here the pieces carry this mark instead. bRead: a text to
// read; not: nothing under it is read (.read-aloud, [data-character-quote]).
class FS47ReadingMark : public ISlateMetaData
{
public:
	SLATE_METADATA_TYPE(FS47ReadingMark, ISlateMetaData)
	explicit FS47ReadingMark(bool bInRead) : bRead(bInRead) {}
	bool bRead = true;
};

// The pieces the web version's panels are made of (style.css .labpanel, .lp-*), so a panel in
// ui/Panels.ts ports to Slate piece for piece. A panel is Shell(title, body) opened with
// UI->Open(...); its close button and a click outside close it.
//
//   UI->Open(S47Kit::Shell(UI, TEXT("WET BENCH"), S47Kit::Col({
//       S47Kit::Sub(Frame),
//       S47Kit::Steps(StepList, Active),
//       S47Kit::Button(TEXT("LOAD SEALED FILM INTO TANK"), [=] { UI->Close(); OnAct(); }, true) })));
// Wrapped text learns how wide it is only when it is first painted (Slate caches the allotted width in OnPaint), so on the first
// frame a column of paragraphs is laid out as if each were one line, and the rows below sit over the lines still to come. Text
// that wraps carries this mark; S47Kit::FirstFrameWrap gives it, as a WrapTextAt, the widest it can be where it stands. Slate
// takes the smaller of that and the width it later paints at, so the settled look is exactly as before: only the first frame is
// right now, where its text has the panel's full width (FS47WidthShare narrows it in known columns, and never below the truth).
class FS47WrapMark : public ISlateMetaData
{
public:
	SLATE_METADATA_TYPE(FS47WrapMark, ISlateMetaData)
	FS47WrapMark() {}
};
// This share of the width of the parent's area at most: set on the columns of S47Kit::Two and the terminal's Columns and Split.
class FS47WidthShare : public ISlateMetaData
{
public:
	SLATE_METADATA_TYPE(FS47WidthShare, ISlateMetaData)
	explicit FS47WidthShare(float InShare) : Share(InShare) {}
	float Share = 1.f;
};

// PT159-INPUT-20261121 (playtest of 0.9.159: a Kit panel opened with no key focus, so Enter, Space, A, B, Tab and the arrows did
// nothing until the right stick moved the pointer): the key a panel's keys and pad start on. Set on a primary Button, on Action and
// on the workstation's primary keys (S47FreeformTerminal); S47Kit::DefaultFocus prefers the first enabled one of these. bLast: the
// Shell's own Close, taken only when the panel has no other key.
class FS47DefaultMark : public ISlateMetaData
{
public:
	SLATE_METADATA_TYPE(FS47DefaultMark, ISlateMetaData)
	explicit FS47DefaultMark(bool bInLast = false) : bLast(bInLast) {}
	bool bLast = false;
};

namespace S47Kit
{
	using FW = TSharedRef<SWidget>;
	struct FResult { bool bOk = false; FString Text; };

	// Focus and back-navigation for a diegetic panel with its own visual frame.
	SIGNAL47_API FW ModalContent(US47UI* UI, FW Body, TFunction<void()> OnBack = {});
	// the dark panel with its heading (h3) and Close
	// bLow: a dialogue line, at the lower middle so it covers less of the world (Tom 28.10.2026).
	SIGNAL47_API FW Shell(US47UI* UI, const FString& Title, FW Body, float Width = 1040.f, bool bLow = false);
	// Shell with the page's own scrolling and a footer that never scrolls away: Content gets the height (it scrolls itself, if
	// it must), Footer sits under it.
	SIGNAL47_API FW ShellFixed(US47UI* UI, const FString& Title, FW Content, FW Footer, float Width = 1040.f, bool bLow = false);
	// SHOP-CLEAR-20261125 (S47ShopClear.h): Shell with Right at the right of its heading, before Close (the counter's CASH), and a
	// Footer under the scrolling Body that never scrolls away (the selected row's words).
	SIGNAL47_API FW ShellTop(US47UI* UI, const FString& Title, FW Right, FW Body, FW Footer, float Width = 1040.f);
	// a money chip: Cash large in amber ("CASH $3"), Second under it in red-orange ("OWED $10") while it is not empty; both read live
	SIGNAL47_API FW Money(TAttribute<FString> Cash, TAttribute<FString> Second);
	// one compact table row as a key: Name | Price | Tag. TagTone: 1 green (can be had now), -1 orange (money short), 0 dim (blocked).
	// bLive false: dim, still focusable (so the panel's foot can say why), pressing it does nothing.
	SIGNAL47_API FW TableKey(const FString& Name, const FString& Price, const FString& Tag, int32 TagTone, bool bLive, TFunction<void()> OnClick);
	// the line at the foot of a panel under a thin rule (the selected row's words), read live, two lines high at least
	SIGNAL47_API FW Footnote(TAttribute<FString> S);
	// The one thing to do on a panel: filled, so it cannot be read as a heading.
	SIGNAL47_API FW Action(const FString& Label, TFunction<void()> OnClick);

	// text (.lp-text, .lp-sub, .lp-small, .lp-q); Tone: 0 plain, 1 good, -1 bad
	SIGNAL47_API FW Text(const FString& S, int32 Tone = 0);
	SIGNAL47_API FW Text(TAttribute<FString> S, TAttribute<int32> Tone);
	SIGNAL47_API FW Sub(const FString& S);
	// a list row with its state in a right-hand column; Tone: 0 plain, 1 good, -1 bad
	// Detail: a small second line under the name; bBadge: the state as a filled chip; bSelected: the row lit light green
	SIGNAL47_API FW Status(const FString& Name, const FString& State, int32 Tone = 0, const FString& Detail = FString(), bool bBadge = false, bool bSelected = false);
	// a filled chip for a state; Tone: 1 green (ready), -1 amber (fault), 0 plain outline
	SIGNAL47_API FW Badge(const FString& S, int32 Tone = 0);
	// a section heading: amber, with a thin rule under it and an optional note on the right (PARTS / 7 OF 8)
	SIGNAL47_API FW Section(const FString& Title, const FString& Right = FString());
	// the light information strip at the top of a panel: kicker, headline, a line, and a state chip on the right
	SIGNAL47_API FW Banner(const FString& Kicker, const FString& Headline, const FString& Detail, const FString& BadgeText, int32 Tone = 0);
	// a small two-column table with a header row (CONTENTS / QTY): the second column is right-aligned
	SIGNAL47_API FW Table(const FString& Head1, const FString& Head2, const TArray<TPair<FString, FString>>& Lines);
	SIGNAL47_API FW Small(const FString& S);
	SIGNAL47_API FW Question(const FString& S);
	// a paper inside a panel (.lp-paper): typed paragraphs on paper colour
	SIGNAL47_API FW Paper(const FString& S, bool bReport = false);

	// the steps of a procedure (.lp-steps): done ones struck through, the current one lit
	SIGNAL47_API FW Steps(const TArray<TPair<FString, FString>>& Items, int32 Active);

	// buttons (.lp-btn, .lp-btn.primary) and a choice card (.lp-card: a title and a line)
	// WHY-GREY-20261115: Why, when given, is the reason line under the key while it is grey (S47Kit::Why)
	SIGNAL47_API FW Button(const FString& Label, TFunction<void()> OnClick, bool bPrimary = false, TAttribute<bool> Enabled = true, TAttribute<FString> Why = TAttribute<FString>());
	// WHY-GREY-20261115 (Tom, d74 playtest 15 November, notes 17 and 31: keys grey again and again with no reason): a grey key always
	// says why, and what can be done now. Under Key, a small dimmed line with Reason while Enabled is false and Reason is not empty;
	// keyboard and gamepad focus can land on it (it reads, it does nothing when pressed), so a pad never skips the grey key's reason.
	// The line's widget type is "SS47WhyLine" (not an SButton: the tests that press keys by their text never find it).
	SIGNAL47_API FW Why(FW Key, TAttribute<bool> Enabled, TAttribute<FString> Reason);
	// the same in another look (the workstation's mono phosphor); Focus: the frame drawn round the line while it has focus
	SIGNAL47_API FW WhyStyled(FW Key, TAttribute<bool> Enabled, TAttribute<FString> Reason, const FSlateFontInfo& Font, const FLinearColor& Colour, const FLinearColor& Focus);
	// the shown reason under a key built with Why (its first visible SS47WhyLine under Root); empty: none shown. For the self-tests.
	SIGNAL47_API FString WhyShown(const FW& Root);
	SIGNAL47_API FW Card(const FString& Title, const FString& Line, TFunction<void()> OnClick, TAttribute<bool> Enabled = true);

	// layout (.lp-row, .lp-col, .lp-two, .lp-cards)
	SIGNAL47_API FW Row(const TArray<FW>& Children);
	SIGNAL47_API FW Col(const TArray<FW>& Children, float Gap = 8.f);
	SIGNAL47_API FW Two(FW Left, FW Right, float LeftShare = 1.f, float RightShare = 1.f);
	SIGNAL47_API FW Cards(const TArray<FW>& Children);

	// a labelled slider (.lp-zoom label + input range)
	SIGNAL47_API FW Slider(const FString& Label, float Min, float Max, float Step, TAttribute<float> Value, TFunction<void(float)> OnChange);
	// a knob (.dsp-knobs label: the name and its value in amber over the range under it)
	SIGNAL47_API FW Knob(const FString& Label, TAttribute<FString> Shown, float Min, float Max, float Step, TAttribute<float> Value, TFunction<void(float)> OnChange);
	// a button whose label follows the state (.lp-btn whose textContent sync() sets)
	SIGNAL47_API FW ButtonLive(TAttribute<FString> Label, TFunction<void()> OnClick, bool bPrimary = false, TAttribute<bool> Enabled = true);
	// a choice that stays pressed (.lp-choice[aria-pressed]); bAuto: as wide as its label (.dsp-mode)
	SIGNAL47_API FW Choice(const FString& Label, TAttribute<bool> Pressed, TFunction<void()> OnClick, bool bAuto = false, const FString& Right = FString());

	// a picture at a width (its height from the picture), and the brush it needs kept alive
	SIGNAL47_API FW Image(UTexture2D* T, float Width);
	SIGNAL47_API TSharedPtr<FSlateBrush> BrushFor(UTexture2D* T);

	// colours and fonts of the lab panels (style.css)
	SIGNAL47_API FLinearColor Css(uint32 Rgb, float A = 1.f);

	// the reading marks (FS47ReadingMark): a text the description reader reads, a part it leaves alone
	SIGNAL47_API FW Readable(FW W);
	SIGNAL47_API FW Unread(FW W);

	// See FS47WrapMark. Width: the inner width of the area Root is laid out in, in its own units. Safe to call on any widget tree.
	SIGNAL47_API void FirstFrameWrap(const FW& Root, float Width);
	SIGNAL47_API FW Share(FW W, float Fraction);

	// PT159-INPUT-20261121: the keys of a panel.
	// Default: marks W as the key a panel starts on (FS47DefaultMark).
	SIGNAL47_API FW Default(FW W);
	// The key under Root that the keyboard and the pad start on: the first enabled, shown, focusable key marked Default, else the
	// first enabled, shown, focusable key (a grey key's reason line is not one), else the Shell's Close; null when there is none.
	SIGNAL47_API TSharedPtr<SWidget> DefaultFocus(const FW& Root);
	// Every key under Root the keys can stand on, in reading order (the enabled, shown, focusable ones; a reason line is not one).
	SIGNAL47_API TArray<FW> KeysIn(const FW& Root);
	// What a modal gives its keys to when it opens: the modal itself when it takes them (a screen, a menu with its own keys), else
	// its DefaultFocus, else the modal (as before).
	SIGNAL47_API FW FocusTargetIn(const FW& Modal);
	// The self-test lines (-S47SelfTest): the key chosen, Enter on it, Esc closing, a held key's repeat.
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
