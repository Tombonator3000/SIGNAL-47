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
class SIGNAL47_API FS47MessageQueue
{
public:
	enum class EPri : uint8 { Danger = 0, Dale = 1, Radio = 2, Instrument = 3, Thought = 4, Hint = 5 };
	enum class ELane : uint8 { Speech = 0, Hint = 1 };
	static constexpr int32 ShortSlots = 2;     // TEXT-CALM-20261115: short lines on screen at once besides the caption
	static constexpr int32 Slots = 1 + ShortSlots;
	static constexpr double MergeWithin = 10.; // TEXT-CALM-20261115: the same line again within this of its last showing is one
	static constexpr double MaxWait = 60.;   // seconds of play a line may wait before it is let go
	static constexpr double Gap = .35;       // between one line and the next in a lane: the old one fades out first
	static constexpr double MinShow = 1.2;   // a line timed by its sound with less than this left is let go, not flashed up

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
	int32 Push(const FString& Text, float Secs, EPri Pri, TFunction<double()> Clock = {}, TFunction<bool()> Valid = {});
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
