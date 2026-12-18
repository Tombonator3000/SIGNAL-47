#pragma once
#include "CoreMinimal.h"
#include "Math/RandomStream.h"

class US47Main;
class FJsonObject;

// FATIGUE-20261108: sleep and tiredness in Freeform, with no number on the screen. The hours awake count with the game's clock (time
// lost while taken counts too: you were not asleep); a rest at the station, a room at the motel or the cot out on the land takes them
// off, the cot least. Tired shows and has its cost: now and then the eyelids grow heavy for a few seconds (SS47Hud paints them from the
// top and the bottom of the view, apart from the strain's ring, which always reads), with a yawn; near the end of the night a short blink
// inside such a spell (FATIGUE-COFFEE-20261114 below: it used to shut the eyes); the strain comes on faster (FS47Stress); a tired run winds you sooner and eases off, heavy breathing
// with it (AS47Walker::RunScale), but it stays a run. Coffee from the pot in the control room, or the Mesa Diner's, helps for a few hours
// and does not stand in for sleep: it takes off how tired you feel, not the hours. Held by FS47FreeformSession::Fatigue and saved with it.
// A developer run feels none of it unless F10 sets it, so that the fixtures run as they did.
// M5 critic round 3 (9 November): sleep pays off the hours awake in proportion (the first hours of it most), so that the game's own rhythm
// (up through the evening and the small hours, a rest until morning) holds steady instead of running into a debt from the second evening;
// the bed says what kind of sleep it will be, and waking from a short one is heavy-eyed for a while, with a yawn.
// FATIGUE-COFFEE-20261114 (Tom, 14 November: no involuntary dozes in the field; a doze is always warned of and always chosen): the eyes
// never close on their own now, out on the land, in the truck or at the receiver. What was the eyes shutting for a moment near the end of
// the night is a short blink (never more than BlinkLids of the view), and it comes only WarnLead seconds or more after a clear warning:
// a full yawn and a long heavy spell the first time the tiredness reaches WarnFrom. Nothing here takes the input or moves the clock;
// sleep is only the beds the player picks (OPS, the motel, the cot). Coffee: free at SARO (the pot and the mug), DinerCupCents at the
// Mesa Diner (from loose change, a dollar of the budget broken when it runs out), and the truck's thermos: filled free at the SARO pot,
// ThermosHolds cups, poured in the cab when the truck stands (the alt key), each a cup as the mug's.
class SIGNAL47_API FS47Fatigue
{
public:
	explicit FS47Fatigue(US47Main* Main) : M(Main) {}

	void Begin(const TSharedPtr<FJsonObject>& Saved);
	TSharedRef<FJsonObject> Save() const;
	void Stop();
	/** Every frame after the session (game time). */
	void Step(double Dt);
	/** A rest the session has just given (FS47FreeformSession::WaitUntil, after the clock moved): how long and where. */
	enum class EBed : uint8 { Station, Motel, Cot };
	// N-91 (s47.body.Budget): bQuietWake, the waking already speaks (the echo's minute, the sleepwalk): no wake toast at all; else the
	// thin sleep's own words (N-84) only with room in the body's budget, the plain line in their place. The sums are the same either way.
	void Slept(double Seconds, EBed Where, bool bQuietWake = false);
	/** Time lost while taken (FS47FreeformSession::TakenAway, after the clock moved): awake, every hour of it. */
	void Lost(double Seconds);
	/** M7 (Tom, 9 November): screen work tires more than the clock alone: a card registered at OPS (FS47FreeformSession::DeskWork) adds
	 *  these hours awake on top of the time it took. Felt in a developer run only when F10 set the fatigue. */
	void Desk(double Hours);
	/** The coffee machine and the mug in the control room ("coffeePot", "mug"). */
	bool Use(const FString& Id);
	/** RT-DRINK-20261115: a mouthful from the mug in the hand, wherever the player stands (Use("mug") is the mug on the desk in SARO only). False when empty. */
	bool Sip();
	/** VISIBLE-GEAR-20261114: the SARO mug's coffee gone (spilt: S47Handling, run or thrown with it). No caffeine; the mug is empty. */
	void SpillMug() { Mug = 0; ShowMug(); }
	/** N-36: the SARO mug full (poured while the player was away; FS47SaroMoved's Mug kind). */
	void FillMug() { Mug = 1; ShowMug(); }
	/** VISIBLE-GEAR-20261114: the SARO mug's coffee now: 0 empty, 1 full, 2 half. */
	int32 MugLevel() const { return Mug; }
	FString Label(const FString& Id) const;
	/** The Mesa's waitress pours a cup (FS47FreeformSession::Use, as her table opens): drunk, unless she is away. FATIGUE-COFFEE-20261114:
	 *  bCharge (Freeform's own counter, rules live) pays DinerCupCents for it; the Story drive's supper (S47StoryScene) has it in the meal. */
	void AtDiner(bool bCharge = false);
	/** FATIGUE-COFFEE-20261114: the truck's thermos. Cups left in it (0 to ThermosHolds); what the cab offers for it (empty when nothing:
	 *  not driving, moving, the night holding the cab, or empty) and the pour itself (true when it took the press). */
	int32 ThermosCups() const { return Thermos; }
	bool CanCabPour() const;
	FString CabLabel() const;
	bool CabPour();
	/** Fill the thermos (the SARO pot, and F10). */
	void FillThermos() { Thermos = ThermosHolds; }
	/** The Mesa's price paid from loose change (cents), breaking a dollar when short: the dollars to take off the budget now (0 or 1). */
	static int32 DinerDollarsOf(int32 ChangeCents, int32& OutChangeAfter);
	/** TIP-TRUE-20261124: a tip of Want cents left at the Mesa, the coffee's way: from the change, a dollar broken (OutDollars 1) when it is
	 *  short and the budget has one, else what change there is (never below nothing). Returns the cents left. */
	static int32 TipOf(int32 Want, int32 ChangeCents, int32 BudgetDollars, int32& OutDollars, int32& OutChangeAfter);
	/** The change in hand (cents) and the tip as it would be now (0 when the counter's rules do not charge: no tip is taken then). */
	int32 ChangeCents() const { return Change; }
	int32 TipNow(int32 Want) const;
	/** Leaves it: the budget's dollar spent if broken, the change down; the cents left. */
	int32 LeaveTip(int32 Want);
	/** What a wait of this long here will be as sleep, in words and no numbers (FS47FreeformSession::WaitConsequences).
	 *  PT160: InBed names the bed in the line ("On the field cot in the east wing test lab"); empty, the bed of Where. */
	FString BedLine(double Seconds, EBed Where, const FString& InBed = FString()) const;

	/** How tired, 0 rested to 1 dead on your feet: what the others read (0 in a developer run unless F10 set it). */
	double Level() const;
	double AwakeHours() const { return Awake; }
	double Caffeine() const { return Caf; }
	/** The edge's faint darkness and how far in it reaches, for SS47Hud (0 when rested): always lighter than a moderate strain's. */
	double EdgeAlpha() const;
	double EdgeReach() const;
	/** How far the eyelids are down, 0 open to 1 shut, for SS47Hud: a heavy spell now and then, a short blink near the end; never shut. */
	double Lids() const;
	/** How far off a winded breath can be heard just now, metres (0 most of the time), for FS47RoswellGroup's ears. */
	double HeardWithin() const { return HeardFor > 0 ? HeardReach : 0.0; }
	/** F10: this many hours awake now, felt in a developer run too (negative: as the game has it again). */
	void DevSet(double Hours);
	/** D46-20261110: the notebook's one short line ("Tired", "Wide awake, coffee 2 cups"), empty when there is nothing to say. */
	/** Cups drunk since six this morning (a half-full mug counts half). */
	double CupsToday() const { return Cups; }
	FString Describe() const;

	// ---------- the pure rules (tested) ----------
	/** Tiredness from the hours awake, the coffee in you and the hour (the small hours are the worst). */
	static double LevelOf(double AwakeHours, double Caffeine, double ClockOfDay);
	/** The hours awake left after SleptHours in this bed: sleep pays off a share of them, the first hours most; under half an hour is
	 *  no sleep, and a doze under a couple of hours counts for less. The motel bed best, the cot least. M7 (C): lying down with more
	 *  than WiredCaffeine in you (three cups close together) is a thin sleep: it pays off less of them. */
	static double AfterSleep(double AwakeHours, double SleptHours, EBed Where, double CaffeineAtBed = 0, double Scar = 0);
	/** N-84 (s47.body.ThinSleep): how thin the sleep at SARO (the chair, the field cot) is for what the body carries, 0 to 1. TakenOn: the night of the last taking
	 *  (0 none); Night: the night of lying down; bNear: a figure seen near and no sleep since. The taking's own night 1, then .6, .3, and 0 from the third night after;
	 *  a near meeting .6. The larger of them. The motel is never touched (AfterSleep leaves Motel alone). */
	static double ScarFor(int32 TakenOn, int32 Night, bool bNear);
	static constexpr double ThinK = 0.8;
	/** N-84: ScarFor as the game stands at this clock (0 with the switch 0, in a world-less test, and for the motel). */
	double ScarAt(double AtClock, EBed Where) const;
	/** N-84 F10: the scar now and what a six-hour sleep in each bed would leave. */
	FString ThinReadout() const;
	/** How much of the run is left (AS47Walker: the run is 1 + 0.6 times this as fast as the walk), by how tired and how much wind is
	 *  left (1 fresh, 0 winded). Never under RunFloor: a tired run is still a run, heard as one, faster than a figure hunting. */
	static double RunScaleOf(double Tired, double Wind = 1);
	/** The wind a second of running takes, by how tired (none when rested). */
	static double WindDrainOf(double Tired);
	/** How much faster the strain comes on (FS47Stress::Advance). */
	static double StressRateOf(double Tired);
	/** The faint ring (alpha, reach) by how tired and how far into a heavy spell (0 to 1). */
	static double EdgeAlphaOf(double Tired, double Spell);
	static double EdgeReachOf(double Tired, double Spell);
	/** The lids by how tired, a heavy spell (0 to 1), a short blink (0 to 1) and the heaviness of waking (0 to 1); never over MostLids. */
	static double LidsOf(double Tired, double Spell, double Droop, double Waking);
	/** Seconds from one heavy spell to the next (U a draw 0 to 1): never under MinSpellGap, rarer when only a little tired. */
	static double SpellGapOf(double Tired, double U);
	/** D46-20261110: the next cup of the day (CupsBefore drunk already) gives less: each takes 0.7 of the one before, never under a fifth. */
	static double CupStrengthOf(double CupsBefore);
	/** A tired walk: up to 12 percent slower, nothing until properly tired. */
	static double WalkScaleOf(double Tired);
	static FString KitLineOf(double Tired, double CupsToday, double Caffeine);
	static int32 CoffeeDayOf(double Clock) { return int32(FMath::FloorToDouble((Clock - 6 * 3600.0) / 86400.0)); }
	static constexpr double CupCaffeine = 0.6, MostCaffeine = 1.5, CaffeineHalfLife = 3 * 3600.0, RestedAfterArrival = 2, WiredCaffeine = 1.0;
	static constexpr double RunFloor = 0.9, MinSpellGap = 20, WakeSeconds = 22;
	// FATIGUE-COFFEE-20261114: the warning (a full yawn and a long heavy spell) at WarnFrom; the short blinks from BlinkFrom (where the eyes
	// used to shut), never before WarnLead seconds after the warning, and never more than BlinkLids of the view; at most MostLids in all.
	static constexpr double WarnFrom = 0.6, BlinkFrom = 0.7, WarnLead = 20, BlinkLids = 0.5, BlinkSeconds = 0.4, MostLids = 0.6;
	static constexpr int32 ThermosHolds = 3, DinerCupCents = 35;
	static bool SelfTest(TArray<FString>& Lines);

private:
	US47Main* M = nullptr;
	double Awake = RestedAfterArrival, Caf = 0, LastClock = -1, T = 0, Droop = 0, DroopAge = -1;
	// the heavy spells: seconds to the next, how far into this one (-1 none) and how long it lasts; whether the eyes close in it
	double SpellIn = 30, SpellAge = -1, SpellLen = 4, Spell = 0;
	bool bSpellDroop = false;
	// FATIGUE-COFFEE-20261114: seconds since the clear warning (-1 none given at this tiredness), and whether the yawn due is its full one
	double SinceWarn = -1;
	bool bWarnYawn = false, bWarnSpell = false, bWarnDue = false;
	// the thermos (cups in it), the loose change from the Mesa's register (cents), and whether the cab's hooks are bound
	int32 Thermos = 0, Change = 0;
	bool bCabBound = false;
	mutable bool bCabThermosShown = false;
	mutable double CabThermosShownAt = -1.0;
	void BindCab();
	void Drink(double Part);
	int32 Spells = 0;
	// waking from a short sleep: seconds into it (-1 not), and a yawn due in this many seconds (-1 none)
	double WakeAge = -1, YawnIn = -1;
	// the run's wind (1 fresh), where the feet were, a winded breath due and how long it can still be heard, and how far
	double Wind = 1, BreathIn = 0, HeardFor = 0, HeardReach = 0, SinceRun = 1e9;
	FVector LastFeet = FVector::ZeroVector;
	bool bHaveFeet = false;
	// D46-20261110: cups today (the day turns at six), the day they were counted on, and when the last tired thought was given
	double Cups = 0, ThoughtAt = -1e9;
	int32 CupDay = -100000, ThoughtNo = 0;
	void RollDay();
	void TiredThought();
	double DinerAt = -1e9; // the clock when the Mesa's cup was last drunk
	int32 Mug = 0; // the mug: 0 empty, 1 full, 2 half
	bool bDev = false;
	FRandomStream Rng = FRandomStream(4711);
	bool Live() const;
	void ShowMug() const;
	/** The spells, the eyes closing and the waking: game time Dt at this tiredness (no world needed: tested). */
	void StepLids(double Dt, double Tired, bool bPlay);
	void Yawn(double K) const;
	void WindedBreath(double K) const;
};
