#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47WeekCase.h"
class US47Main;
struct FS47PaleBody;
class USpotLightComponent;
class UPointLightComponent;

// WEEK4-CASE-20261202 (UKESAKER_2026-11-09.md §2, week four; DECISIONS 27 Nov: «ukesak 4 i antennefeltet: ja»; UFOHistorie30/07, night 26):
// the week's case in week four, on SARO's own antenna field. Freeform only, s47.week.Case4 (1; 0 = as before: week four has no case).
// Nothing new to learn: it is the shed's machine (FS47WeekCase::StepState, its phases, its ways out A to E, its save rules) with the
// church's hours by the tiers (FS47WeekCaseChurch), and its own place, power, figure and words, woven into what SARO already has (the
// feeder fault and its sag, FS47FreeformSession::SetPowerFault; the standby generator; the dishes' red lamps and the field's floods,
// FS47DishArray; the drive cabinets, FS47FreeformWorld::CabinetPoint; the Tall One's body, FS47PaleBody).
//   Night   26 when it is free (the story's night), else one of nights FirstNight to LastNight (23 to 28) from the seed: never on week
//           four's big night (round 3, fixed on 25), off the story spine's nights where it can be, and never on the church's or the
//           post's night. Checked again until it begins (Recheck), as the church's.
//   Hook    the morning before, a typed line in the night log at SARO: the field post's noise logger and the array chart jumped in the
//           same minute after one. Where and when, never what. (Tom's voice rule: on the set in Dale's name only his recorded takes.)
//   Day     its evening, a card at SARO: the antenna field after one.
//   Night   half an hour before its hour (01:00, or the tiers' glimpse hour), Dale's recorded "It's there again. Same bearing." From then
//           the station's night events hold off (HoldsPlace). The case waits for the player at SARO, at most until 04:00 (A).
//   Phase1  at SARO after its hour: the array's red lamps die one dish after another from the far end toward the station, each with a
//           relay's clack out in the field, the field's floods go, and then the station itself (the feeder fault's sag, dips and cut, its
//           hum dying). A green pilot comes up at the far drive cabinet (GoalDish, on its own battery). Between the dishes something
//           tall stands still and faces the station. Kept: a field record of the field going dark.
//   Phase2  only when the tiers let the breach be a full meeting: it walks, slowly, toward the buildings, its light sweeping.
//   Phase3  it looks through the field: the near dishes and the far cabinet in the seed's order (LookOrder), one look every LookGap.
//           Low and dark (S47Sneak) is the rule out in the open; a lamp is seen from further. Inside the station's walls it never finds
//           anyone. Seen, the player has SeenGrace seconds to get inside or away, or is taken (FS47Taken::TakeNow, the tall one's).
//           After the last look it gives up (C, settled by how the player leaves, as at the church).
//   Power   in phases one to three (and after, at the field): held at the far cabinet for WorkNeeded seconds, the power comes back
//           (the relays back across the field, the station up), and a few seconds later one dish does not come back with the rest: it
//           stands on 026, pointing high (kept, a field record, paid). The generator behind the control room is the other way to light
//           (the existing one). Not mended: the county's crew restores the feeder three hours on (SetPowerFaultUntil).
//   Out     its morning: his recorded take where one fits, else a note by the phone; B to E leave a record; the case closes in the
//           field's own words (EndingFor, through FS47WeekCase::CloseCase "field"). On its morning the dish stands on 026 whatever way out.
// Saved as "weekField" (ListedSaveKeys); an older save has none, and a game already past LastNight never gets it.
namespace S47FieldCase
{
	SIGNAL47_API bool On(); // s47.week.Case4
	// The far drive cabinet (the field's own battery: the green light), the two dishes the tall one stands between, the looks' dishes.
	inline constexpr const TCHAR* GoalDish = TEXT("S-08");
	inline constexpr const TCHAR* StandA = TEXT("S-04");
	inline constexpr const TCHAR* StandB = TEXT("S-05");
	SIGNAL47_API TConstArrayView<const TCHAR*> LookDishes();
	// The looks of phase three: each look dish once, in the seed's order (the goal's cabinet among them).
	SIGNAL47_API TArray<int32> LookOrder(int32 Seed);
	inline constexpr double FirstLook = 12., LookGap = 22., GiveUpAfter = 14., SeenGrace = 6.;
	inline constexpr double LookReach = 16., LampReach = 40., EscapeM = 45., CabinetReach = 3.2;
	SIGNAL47_API double LookTime(int32 I);
	SIGNAL47_API double GiveUpTime();
	// Whether a look finds the player Dist metres from where it looks: never inside the walls; a lamp within LampReach; else low and
	// dark is never found, and standing within LookReach is.
	SIGNAL47_API bool LookFinds(double Dist, bool bOutdoors, bool bLowDark, bool bLamp);
	// The truck at SARO is no hiding place (review 2 Dec): a look finds it within LookReach, and with its engine running from LampReach.
	// Found in the cab, the truck rocks and the light floods it; after the grace, in week four the cab may take (FS47WeekCase::MayTakeInCab).
	SIGNAL47_API bool LookFindsCab(double Dist, bool bRunning);
	SIGNAL47_API bool CabTakes();
	// Seconds held at the cabinet to bring the power back (in the dark it takes longer: the lamp off, by feel).
	SIGNAL47_API double WorkNeeded(bool bLamp);
	// The far end of the field first: the order the dishes' lamps die in, by their distance from the station (X, Z: the dishes'). Pure.
	SIGNAL47_API TArray<int32> DarkOrder(const TArray<FVector2D>& Dishes);
	inline constexpr double DarkStep = .24, CutAfter = 1.2;
	// The thoughts.
	SIGNAL47_API const TCHAR* ThoughtLampsGo();
	SIGNAL47_API const TCHAR* ThoughtStation();
	SIGNAL47_API const TCHAR* ThoughtGreen();
	SIGNAL47_API const TCHAR* ThoughtFigure();
	SIGNAL47_API const TCHAR* ThoughtTurns();
	SIGNAL47_API const TCHAR* ThoughtWalks();
	SIGNAL47_API const TCHAR* ThoughtSearch();
	SIGNAL47_API const TCHAR* ThoughtCabinet();
	SIGNAL47_API const TCHAR* ThoughtPowerBack();
	SIGNAL47_API const TCHAR* ThoughtDish();
	SIGNAL47_API const TCHAR* ThoughtSeen();
	SIGNAL47_API const TCHAR* ThoughtSeenCab();
	SIGNAL47_API const TCHAR* ThoughtPassed();
	SIGNAL47_API const TCHAR* ThoughtGaveUp();
	// HORROR-SETS-20261202 (the horror critique of FELT-0212, 9): s47.week.Case4Pace (1): no metronome. The looks come after seeded
	// gaps of GapLo to GapHi seconds (the first still at FirstLook; the whole within PaceSpread of LookTime's), the array dies at DarkLo
	// to DarkHi seconds a dish, unevenly, with a relay's clack at every dish, so the clacks walk in toward the player; the figure's breath
	// stops HushBefore seconds before each look; a thought about what happens only when the player is not facing it and has not seen it
	// (the figure seen, it turning, are not said at all), and the search's thought only at the first look. 0: as WEEK4-CASE.
	SIGNAL47_API bool Pace();
	inline constexpr double GapLo = 14., GapHi = 34., PaceSpread = .1, GapSpreadMin = 6., HushBefore = 2., DarkLo = .5, DarkHi = 1.1;
	// Pure: the looks' times (seconds into phase three), one per look dish: seeded with Pace, LookTime(I) without.
	SIGNAL47_API TArray<double> LookTimes(int32 Seed);
	SIGNAL47_API TArray<double> LookTimesFor(int32 Seed, bool bPace);
	// Pure: when each dish of N goes dark (seconds from the first), and one more entry: when the last step is over (the cut CutAfter on).
	SIGNAL47_API TArray<double> DarkTimes(int32 Seed, int32 N, bool bPace);
	// Pure: the figure may breathe now (Age into phase three, NextLookAt the next look's time, below 0 none left).
	SIGNAL47_API bool BreathMay(double Age, double NextLookAt, bool bPace);
	// Pure: a thought about something happening may be said (the player facing it, or having seen it already: not with Pace).
	SIGNAL47_API bool SayThought(bool bPace, bool bFacing, bool bSeen);
	// HORROR-SETS-20261202 (critique 10): s47.week.Case4Felt (1): week four through the felt layer (S47Rumble, S47Felt): a tick on the pad
	// with each relay's clack, stronger the nearer it is; a long low rumble (1.2 s) as the station's power is cut; found: a thump, the view
	// shaken (.35) and a start (FS47Stress::Startle .6); passed over: one held heartbeat. 0: none of it.
	SIGNAL47_API bool Felt();
	// Pure: the clack's tick on the pad for a relay Dist metres off (0 past ClackReach).
	inline constexpr double ClackReach = 260.;
	SIGNAL47_API float ClackTick(double Dist);
}

class SIGNAL47_API FS47WeekCaseField
{
public:
	using EPhase = FS47WeekCase::EPhase;
	using EOutcome = FS47WeekCase::EOutcome;
	static constexpr int32 FirstNight = 23, LastNight = 28, PreferNight = 26, BigRound = 3, BigClear = 2, BigFixed = 25;
	static constexpr const TCHAR* PlaceId = TEXT("saro");
	// The case's night from the seed: week four's big night (0 or less: not known; the fixed 25 is kept off always), nights to keep off
	// (the church's or the post's, 0 none), and the first night it may still be (a shift, MinNight). 0: none fits.
	static int32 PlanNight(int32 Seed, int32 BigNight, int32 AvoidNight = 0, int32 MinNight = 0);
	static bool SpineNight(int32 Night);
	static constexpr double UsualRate = 14.67, FieldHour = 25.;
	static FS47WeekCase::FPlan PlanFor(int32 Seed, int32 Night);
	static int32 AnchorFor(int32 PlannedNight, int32 Night);
	static bool TierLets(double NightHour, double Rate, const FS47WeekCase::FPlan& P, int32 Night);

	static S47J::FObj SaveState(const FS47WeekCase::FState& St, int32 Planned);
	static void LoadState(const S47J::FObj& O, FS47WeekCase::FState& St, int32& Planned);

	bool HoldsGround() const { return S47FieldCase::On() && (S.Phase == EPhase::Phase1 || S.Phase == EPhase::Phase2 || S.Phase == EPhase::Phase3); }
	bool HoldsPlace() const { return S47FieldCase::On() && S.Phase == EPhase::Night; }
	bool NightHolds(int32 Night, double Hour) const { return S47FieldCase::On() && FS47WeekCase::NightHoldsState(S, Night, Hour); }
	static bool Holds(const US47Main* M);
	static bool HoldsPlace(const US47Main* M);
	static bool NightHolds(const US47Main* M);

	explicit FS47WeekCaseField(US47Main* Main) : M(Main) {}
	~FS47WeekCaseField();
	void Begin(const S47J::FObj& Saved);
	void Stop();
	void Step(double Dt);
	S47J::FObj Save() const;
	EPhase Phase() const { return S.Phase; }
	EOutcome Outcome() const { return S.Outcome; }
	int32 PlannedNight() const { return Planned; }
	bool PowerBack() const { return bRestored; }
	FString StateText() const;

	// Tom's voice rule (as the church's): on the set in his name only his recorded takes, word for word (TakeTexts).
	static TArray<FString> MorningLines(EOutcome O);
	static FString MorningNote(EOutcome O);
	static TArray<FString> HelpLines();
	static TArray<FString> DaleWords();
	static TArray<FString> TakeTexts();
	static TArray<FString> TakeIds();
	static FS47WeekCase::FEnding EndingFor(EOutcome O);
	// FS47Taken::CaseTakeHere: phase three on, and the player out in the open at SARO (s47.week.Case4).
	static bool TakeHereState(bool bOn, EPhase Phase, bool bOutdoorsAtField) { return bOn && Phase == EPhase::Phase3 && bOutdoorsAtField; }
	// The hooks elsewhere ask through these (so that s47.week.Case4 0 gives the old answers, checked in the self-test).
	static bool TakeHook(const FS47WeekCaseField* C) { return S47FieldCase::On() && C && C->TakeHere(); }
	static bool PlaceHook(const FS47WeekCaseField* C) { return C && C->HoldsPlace(); }
	static bool CrosstalkHook(const FS47WeekCaseField* C, int32 Night) { return S47FieldCase::On() && C && C->PlannedNight() == Night; }
	bool TakeHere() const;
	static FString TraceText(EOutcome O);
	static FString TraceKey(EOutcome O, int32 Night);
	static TArray<FString> AllWords();

	// ---- F10 (S47WeekCaseDev.cpp) ----
	bool DevStart(FString& Why);       // tonight, now, past its hours: waiting for the player at SARO
	bool DevPhase3(FString& Why);      // on the ground: the search now
	bool DevRestore(FString& Why);     // the power back now, as if held at the far cabinet
	bool DevForce(EOutcome O, FString& Why);
	void DevStop();
	static bool SelfTest(TArray<FString>& Lines);
private:
	US47Main* M = nullptr;
	FS47WeekCase::FState S;
	int32 Planned = 0;
	S47J::FObj Loaded; // kept as it came while s47.week.Case4 is 0
	FS47WeekCase::FState DevBefore; int32 DevPlanned = 0; bool bDevBefore = false;
	TSharedPtr<uint8> Alive = MakeShared<uint8>(0);
	double LastClock = -1, Rate = 14.67, TryIn = 0, Paced = 0, HookSince = -1, SaidIn = 0, DaleUntil = 0;
	// the dark coming over the field, the cut, the green pilot, the work at the cabinet, the dish on 026
	double DarkT = -1, WorkT = 0, DishIn = -1, GreenIn = -1, SeenFor = -1, BreathIn = 0, TickIn = 0;
	TArray<int32> DarkSeq; TArray<FLinearColor> BeaconWas; int32 DarkDone = 0;
	bool bCut = false, bOurFault = false, bFieldDark = false, bRestored = false, bWorkSaid = false, bDishSaid = false;
	bool bFigureSaid = false, bTurnSaid = false, bGaveUp = false, bTakeTried = false, bSearchSaid = false;
	int32 NextLook = 0;
	TArray<int32> Order;
	// HORROR-SETS-20261202 (s47.week.Case4Pace): the looks' and the dark's times, drawn when it begins; the lamps' thought waiting
	TArray<double> LookAtT, DarkAtT;
	bool bLampsPending = false, bSawDark = false;
	double LookTimeOf(int32 I) const;
	double GiveUpAt() const;
	bool Facing(const FVector& AtThree, double Cos = .5) const;
	// the tall one between the dishes
	TSharedPtr<FS47PaleBody> Body;
	TWeakObjectPtr<USpotLightComponent> Lamp;
	TWeakObjectPtr<UPointLightComponent> Green;
	FVector FigAt = FVector::ZeroVector, FigLook = FVector::ZeroVector; double FigYaw = 0, FigClock = 0, FigSweep = 0; bool bFigPlaced = false, bFigShown = false;
	TArray<FString> DaleLines;
	enum class EDale : uint8 { None, Hook, Night, Morning, Help };
	EDale DaleOwns = EDale::None;
	bool bRhythmBegan = false, bScriptsHeld = false, bOmen = false, bHailed = false, bOnGround = false;
	bool Recheck(int32 Night);
	int32 BigWeekFour() const;
	int32 OtherCaseNight() const;
	bool HeldTonight(int32 Night) const;
	bool AtField(bool* bOutdoors = nullptr) const;
	int32 DishIndex(const TCHAR* Id) const;
	FVector DishGround(int32 I) const;
	FVector Ground(double X, double Z) const;
	FVector GoalCabinet() const;
	FS47WeekCase::FIn ReadIn(double Dt, const FS47WeekCase::FPlan& P);
	void Apply(const FS47WeekCase::FOut& O, EPhase Was);
	void StepGround(double Dt);
	void StepDark(double Dt);
	void StepPower(double Dt);
	void StepFigure(double Dt);
	void StepLooks(double Dt);
	void PlaceFigure();
	void ShowFigure(bool bShow, bool bLight);
	void RestorePower(const TCHAR* Why);
	void PointDishHigh();
	void GiveBeacons();
	void GiveBackPower();   // the station's power, if the case cut it and it is still out; the field's floods and the pilot
	void TurnOff();         // s47.week.Case4 flipped to 0 mid-case: everything of it in the world given back
	bool bCabShook = false;
	FVector CabAt() const;  // the truck while the player sits in it (zero otherwise)
	void Clean(const TCHAR* Why);
	void Keep(const FString& Id, const FString& Text, const FString& Toast);
	bool Dale(const TArray<FString>& Lines, EDale Who);
	void DaleHeard(EDale Who);
	void StepDale();
	void StepHail();
	void SayHook();
	void GiveSlip();
	void SayNightCall();
	void Morning();
	void MorningDone();
};
