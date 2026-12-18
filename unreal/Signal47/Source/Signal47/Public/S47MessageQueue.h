#pragma once
#include "CoreMinimal.h"

// MSG-ONE-20261109 (Tom, d37: «Når det kommer beskjeder, må det bare være én om gangen. Nå kom Dale og CB-radiotekst samtidig, så hele
// skjermen ble fylt med tekst.»): every line that goes on the screen goes through one queue (SS47Hud::Toast, US47UI::Toast and Alert).
// Two lanes. The speech lane is the caption at the foot: one speaker at a time (Dale on the walkie, the CB, the 1420 and the car radio,
// the telephone), the rest waiting their turn by priority: danger first, then Dale, then the CB and the radio. The hint lane is the
// plain toast without a speaker, also one at a time; while a caption is up it stands small and dimmed in a corner, never over it.
// A line already on screen or waiting is not added again. The next line of the speaker on screen (a CB call's second line) takes
// the place of the one before at once, once that has been up MinShow, so that the words keep with the voice. A line waits at most MaxWait seconds of play, and goes when it no longer
// holds (Valid: the CB once the player is out of the truck); a line timed by its sound (Clock) goes when that sound is over, and when
// it is shown late it is shown only for what is left of its sound. What a line says is never changed, only when it is shown.
// Pure: the HUD gives it the time; no engine, no widgets (the self test runs it).
//
// TEXT-CALM-20261115 (Tom, d74: «For mye tekst og informasjon på skjermen samtidig»): besides the caption (the speech lane) at most
// two short lines at once (the short lane has two slots, ShortSlots), one queue by priority: danger, then speech (Dale, the CB, the
// radio), then an instrument's reading (the counter, the needle), then the player's thoughts, then small information. The same line
// again within MergeWithin seconds of the last time it was up is one with it (not shown twice). A thought waits while anybody speaks
// (a walkie line, the CB, the radio) and stands alone: one thought at a time. The prompts for what can be used are not in the queue
// and stand as before.
//
// TOAST-PACING-20261124 (Tom, 24 Nov: «kommer det doble pop-ups med informasjonen? jeg sjekker om det kommer for mye informasjon samtidig»;
// his 0.9.203 logs: 26 bursts of 3+ lines within 3 s in one session, 20 identical lines again within a minute). With bPacing (the HUD sets
// it from s47.ui.ToastPacing, default 1; off, everything above holds exactly as it was) the queue paces as well as orders:
//  - four tiers (TierOf): 0 danger and Dale, 1 the NEXT-step instruction, 2 results and pay, 3 flavour (thoughts, catalog news, radio
//    chatter). At most MaxOnScreen (two) lines on screen in all, caption included: a caption coming in sends the lowest short line back
//    to wait with the time it had left. Flavour that has waited FlavourStale is let go; a thought that has waited ThoughtStale is let go.
//  - a newer NEXT-step instruction takes the place of an older one still waiting.
//  - results that belong together become one block (JoinWithin of each other, at most JoinParts lines; the NEXT line last); a line on
//    the same subject as a line in a block (its first two words: "Backup generator running" / "... stopped") takes its place there.
//  - continuous readouts ("TRACKING: NORTH / LEVEL 35%") are one updating line: each reading is added to the line already up.
//  - the same words again within DupWithin are not shown, unless the subject's state changed in between (LOW, HIGH, LOW again).
//    REVIEW2-20261124: the time runs from when the words were last SHOWN (a NEXT step replaced while waiting, or a line let go stale,
//    was never seen and does not count), and a short line (under DupShortLen characters: "Closer to the wall.", "NO POWER ...") has
//    DupShort, as the old MergeWithin, so that repeated feedback to a use is not silent for a minute (DupWindow).
//  - a thought waits for a quiet moment: nothing short up, nobody speaking, no NEXT line for QuietAfterNext; up to ThoughtStale (60 s,
//    MaxWait, as before the pacing).
//  - a line pushed bOnce (a one-time line whose caller sets its once-flag as it sends it: the walkie noise thought, a first-time hint)
//    is never let go for its age; only its own Valid test or a clear (load, NEW GAME) removes it unseen.
// The words are never changed, only joined (a line break; "; " between readings). The play log keeps every line as it came; the
// queue says what it did with one through OnNote ("TOAST(merged)", "TOAST(suppressed dup)", "TOAST(dropped stale)", "TOAST(replaced)").
//
// TOM-1127-19 (Tom 27 Nov, 21:02 day 2: «for mye tekst samtidig»: the case board line, OPS on the Geiger tube and the printer in the
// left log, and Dale's walkie caption over it, saying the same as OPS). With bOneVoice (the HUD sets it from s47.ui.OneVoice, default
// 1; off, everything above holds exactly as it was) one channel speaks at a time:
//  - the short lane (the left log) never stands beside a caption: it waits while a caption is up or a line of Dale's or of danger
//    waits, and while Speaking() says his voice is on the set; a caption coming in sends every short line up back to wait with the
//    time it had left. One short line at a time (its first slot only), and a block of at most OneVoiceJoin lines.
//  - Dale's word goes before the log's: a plain line that says what Dale said within SameMeaningWithin seconds (SameMeaning: the
//    words that carry it, at least SameMeaningMin of them and SameMeaningShare of the shorter line's) is let go, waiting or pushed
//    after; a line already up stays up. "TOAST(dropped, Dale said it)".
//  - bursts are spread: a short line starts at most every OneVoiceSpacing seconds after the last line of any kind came up, so no
//    three come within ten seconds. An Important line (one-time, tier 0, money, a warning) is not spaced, and is let go as Dale's
//    only when it is Identical to what he said.
class SIGNAL47_API FS47MessageQueue
{
public:
	// FELT-0212 (Tom 2 Dec: «mye skjer, men merkes ikke»; a hunt's first sign waited behind other lines and was let go after a minute):
	// Cue, before all, is a danger cue (a hunt beginning, being found, something near the hidden player). It comes in as a danger line
	// that is the player's thought (US47UI::Alert of S47Thought::Line, S47Felt::DangerThought) while s47.ui.DangerPriority is 1 (IsCue),
	// and it is shown at once: a caption of less weight steps back to wait, nothing holds it (Dale's voice, the burst's spacing, the
	// pacing's merging, the quiet a thought waits for), and it is never let go for its age, only past CueStale (a moment that is over).
	// With 0, the same line is a plain danger line as Alert always gave. The numbers below Cue are the order they always had.
	enum class EPri : uint8 { Cue = 0, Danger = 1, Dale = 2, Radio = 3, Instrument = 4, Thought = 5, Hint = 6 };
	enum class EPurpose : uint8 { Auto = 0, Speech, Danger, ActionResult, Task, Log, Advice };
	static constexpr double CueStale = 15.;
	// DangerOn: s47.ui.DangerPriority (-1: read it; the self test gives 0 or 1)
	static bool IsCue(const FString& Text, EPri Pri, int32 DangerOn = -1);
	int32 DangerFirst = -1; // the self test's hold on s47.ui.DangerPriority (-1: the cvar)
	enum class ELane : uint8 { Speech = 0, Hint = 1 };
	static constexpr int32 ShortSlots = 2;     // TEXT-CALM-20261115: short lines on screen at once besides the caption
	static constexpr int32 Slots = 1 + ShortSlots;
	static constexpr double MergeWithin = 10.; // TEXT-CALM-20261115: the same line again within this of its last showing is one
	static constexpr double MaxWait = 60.;   // seconds of play a line may wait before it is let go
	static constexpr double Gap = .35;       // between one line and the next in a lane: the old one fades out first
	static constexpr double MinShow = 1.2;   // a line timed by its sound with less than this left is let go, not flashed up
	// TOAST-PACING-20261124 (bPacing)
	static constexpr int32 MaxOnScreen = 2;
	static constexpr double JoinWithin = 1.5, DupWithin = 60., FlavourStale = 20., ThoughtStale = 60., QuietAfterNext = 2.5;
	static constexpr double DupShort = 10.; // REVIEW2-20261124: the dup window of a short line (under DupShortLen characters)
	static constexpr int32 DupShortLen = 40;
	static double DupWindow(const FString& Text) { return Text.Len() < DupShortLen ? DupShort : DupWithin; }
	static constexpr double ReadoutWithin = 15., ReadoutHold = 9., BlockMost = 14.;
	static constexpr int32 JoinParts = 3;
	// TOM-1127-19 (bOneVoice)
	static constexpr double OneVoiceSpacing = 5., SameMeaningWithin = 60., SameMeaningShare = .4;
	static constexpr int32 SameMeaningMin = 5, OneVoiceJoin = 2;
	// PLAY-1127-B (7, bBurst): an Important line starts at least ImportantSpacing after the last line of any kind came up, and an exact
	// duplicate of one (not Dale's walkie line, which is only delayed) within MergeWithin is dropped. Danger still goes first.
	static constexpr double ImportantSpacing = 1.5;
	bool bBurst = false;

	struct FItem
	{
		int32 Id = 0;
		FString Text;
		float Secs = 3.2f;
		EPri Pri = EPri::Hint;
		TFunction<double()> Clock;   // the line's own clock (a recording's): it runs out on that
		TFunction<bool()> Valid;     // unset: always
		double Arrived = 0;          // the queue's time it came in (the order among equals)
		double Age = 0;              // seconds of play it has waited
		double SoundEnd = -1;        // on Clock: when its sound is over (-1: no clock)
		double Until = 0;            // shown: when it goes, on Clock if it has one, else on the queue's time
		double ShownAt = -1;         // shown: the queue's time it came up
		// TOAST-PACING-20261124: what a block is made of (one part for a plain line), its tier, the last time a part was added, and its
		// revision (the HUD puts the new words up in the same place when it changes)
		TArray<FString> Parts;
		int32 Tier = 2;
		bool bNext = false;
		FString ReadKey;
		double LastJoin = 0;
		int32 Rev = 0;
		bool bBack = false;          // sent back to wait by a caption (counted once as shown)
		bool bOnce = false;          // REVIEW2-20261124: a one-time line: never let go for its age (see the header's note)
		FName EventId = NAME_None;   // ATMOS-01: stable event id for HUD diagnostics
		EPurpose Purpose = EPurpose::Auto; // ATMOS-01: category (speech, danger, action result, task, log, advice)
		ELane Lane() const { return LaneOf(Pri); }
	};

	// What kind of line it is from its words: a speaker head ("WALKIE 1, DALE: ", "CB: ", "RADIO, a boy: ", "N. VEGA: ", "YOU: ") is
	// speech, Dale's above the rest; "COUNTER / " (the Geiger counter) is danger; anything else is a hint. bSound: it came with its
	// sound's clock, so it is speech whatever its head.
	static EPri Classify(const FString& Text, bool bSound = false);
	static ELane LaneOf(EPri P) { return P <= EPri::Radio ? ELane::Speech : ELane::Hint; }
	// The speaker head of a caption, or empty: S47Game::SplitCaption's rule, but only the heads somebody speaks under.
	static FString Speaker(const FString& Text);

	// A line in. Returns its id (the one it was merged into, if it was already there).
	int32 Push(const FString& Text, float Secs, EPri Pri, TFunction<double()> Clock = {}, TFunction<bool()> Valid = {}, bool bOnce = false, FName EventId = NAME_None, EPurpose Purpose = EPurpose::Auto);
	// Now: the HUD's time (it always runs); PlayDt: how much of it was play (no pause, no panel), the time lines wait by.
	// True when what either lane shows has changed.
	bool Step(double Now, double PlayDt);
	// The line a lane shows now, or none (the short lane: the first of its slots that shows one).
	const FItem* Showing(ELane L) const { return L == ELane::Speech ? ShowingSlot(0) : ShowingSlot(1) ? ShowingSlot(1) : ShowingSlot(2); }
	// TEXT-CALM-20261115: a slot's line (0 the caption; 1 and 2 the short lane), or none; and how many lines a lane shows.
	const FItem* ShowingSlot(int32 S) const { return S >= 0 && S < Slots && Current[S].IsSet() ? &Current[S].GetValue() : nullptr; }
	int32 ShowingCount(ELane L) const;
	static ELane LaneOfSlot(int32 S) { return S == 0 ? ELane::Speech : ELane::Hint; }
	int32 Waiting(ELane L) const;
	int32 Waiting() const { return Queue.Num(); }
	void Clear();
	// A line of the speech lane that must not start yet although the lane is free (Dale's voice still on the set for anyone else's).
	TFunction<bool(const FItem&)> Hold;
	int32 Dropped = 0, Merged = 0;
	// TOAST-PACING-20261124: pacing on (the HUD sets it from s47.ui.ToastPacing); the counts for the play summary; what it did with a line
	bool bPacing = false;
	// ATMOS-01: quiet route active (do not merge unrelated topics into one block; drop stale advice on context shift)
	bool bQuietRoute = false;
	int32 UnrelatedMerges = 0;
	int32 DropStaleAdvice();
	int32 Shown = 0, Suppressed = 0, MostOnScreen = 0;
	TFunction<void(const FString& Kind, const FString& Text)> OnNote;
	// TOAST-PACING-20261124, pure: a line's tier (0 danger and Dale, 1 NEXT step, 2 results, 3 flavour); whether it is a NEXT-step
	// instruction; its subject (the first two words, numbers as #); a continuous readout's head ("TRACKING") or empty; a block's words.
	static int32 TierOf(const FString& Text, EPri Pri);
	static bool IsNext(const FString& Text);
	static FString Subject(const FString& Text);
	static FString ReadoutKey(const FString& Text);
	static FString Compose(const TArray<FString>& Parts, const FString& ReadKey = FString());
	int32 OnScreen() const;
	// TOM-1127-19: one voice at a time (see the header's note); Speaking: Dale's voice on the set now (unset: never)
	bool bOneVoice = false;
	TFunction<bool()> Speaking;
	int32 SameAsDale = 0;
	// TOM-1127-19, pure: the words that carry a line's meaning (its speaker head left out, small, plain words dropped, a plural's s
	// off), and whether two lines say the same thing.
	static TSet<FString> MeaningWords(const FString& Text);
	static bool SameMeaning(const FString& A, const FString& B);
	// Review 27 Nov: a line that must be seen (a one-time line, tier 0, money, a warning) is never let go as Dale's unless its words are
	// his to the letter (Identical: the same words under any head), and is never held by the burst's spacing.
	static bool Important(const FString& Text, EPri Pri, bool bOnce);
	static bool Identical(const FString& A, const FString& B);
	static bool SelfTest(TArray<FString>& Lines);

private:
	TArray<FItem> Queue;
	TOptional<FItem> Current[Slots];
	double FreeAt[Slots] = { 0, 0, 0 };
	TMap<FString, double> Recent; // TEXT-CALM-20261115: a line's words and when they last went off the screen
	double T = 0;
	int32 NextId = 1;
	bool bChanged = false;
	bool Over(const FItem& I) const;
	bool Stale(const FItem& I) const;
	// TOAST-PACING-20261124
	struct FSeen { double At = 0; int32 Epoch = 0; };
	TMap<FString, FSeen> Seen;          // a line's words: when they were last shown, and the subject's state then (REVIEW2-20261124)
	TMap<FString, int32> SubjectEpoch;  // a subject: how often what it says has changed
	TMap<FString, FString> SubjectLast; // a subject: what it last said
	double LastNextAt = -1e9;
	struct FReadMem { TArray<FString> Parts; double At = 0; };
	TMap<FString, FReadMem> ReadMem;    // a readout's readings of the scan so far
	int32 PacedPush(const FString& Text, float Secs, EPri Pri, TFunction<double()>& Clock, TFunction<bool()>& Valid, bool& bDone);
	void Note(EPri Pri, const TCHAR* What, const FString& Text) const;
	void Recompose(FItem& I, float Secs);
	void StampShown(const FItem& I);
	// TOM-1127-19 (bOneVoice): what Dale said lately and when; the last time any line came up
	struct FSaid { FString Text; double At = 0; };
	TArray<FSaid> DaleSaid;
	double LastStartAt = -1e9;
	bool Spaced(const FItem& I) const; // PLAY-1127-B (7)
	bool DaleSaidIt(const FString& Text, bool bImportant = false) const;
	void DropSaidByDale();
};

// TEXT-CALM-20261115 (Tom, d74: «"Ticks come through" for ofte; bare når geigeren er oppe og brukes?»): an instrument's words come
// only while it is out and in use, and only when what it reads changes; its sound goes on as ever (that is its voice).
namespace S47TickText
{
	// The walkie near the rig: how near, 0 far, 1 between, 2 near (S47PulseLocal's reaches).
	SIGNAL47_API int32 WalkieBand(double Metres, double Near, double Mid);
	// Whether the walkie says the ticks now: the set up and in hand (FS47FieldRadio::UpInView), the band changed since the last time
	// it said them (LastBand; -1 none yet), and at least WalkieGap seconds since then (SinceSaid).
	static constexpr double WalkieGap = 30.;
	SIGNAL47_API bool WalkieSays(bool bUp, int32 Band, int32 LastBand, double SinceSaid);
	// The counter's level from what lifts it (0 nothing to say, 1 climbing, 2 pegged), with a little give so that it does not flicker
	// on a threshold: Prev is the level it stood at.
	SIGNAL47_API int32 CounterLevel(float Lifts, float Dose, int32 Prev);
	// Whether the counter says its level now: held up by the player, and a level higher than the one last said (Said; it follows
	// the level down unsaid, and is 0 while the counter is not held, so that raising it reads it once).
	SIGNAL47_API bool CounterSays(bool bHeld, int32 Level, int32& Said);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// TRUCK-HINT-20261109 (Tom, d37: «Hver gang man går inn i bilen, kommer det hjelpetekst som sier at man må kjøre til bensinstasjonen
// osv.»): the Freeform line about the Caliche gas station and GARAGE RECEIVING comes the first time in a run, and after that only when
// a situation it is about comes up that was not there the last time the player got in (the tank empty, a parcel on the rack, a fault
// waiting for a part), once for each. A situation that has passed can come again. The rest of the time it is in NOW/TONIGHT.
namespace S47TruckHint
{
	struct FState { bool bIntro = false; TSet<FString> Shown; };
	// Getting in now with these situations: whether the line is said. Shown becomes what holds now.
	SIGNAL47_API bool Due(FState& S, const TArray<FString>& Now);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

namespace S47UiQuiet
{
	// Reversible Freeform switch (CVar s47.ui.QuietRoute, default 1; override via -S47QuietRoute=0/1)
	SIGNAL47_API bool Enabled();
	// Diagnostic HUD text telemetry switch (CVar s47.ui.TextAudit or -S47UiTextAudit)
	SIGNAL47_API bool TextAuditEnabled();
}
