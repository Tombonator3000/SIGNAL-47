#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47WeekCase.h"
class US47Main;

// PLAN-CHECK-3 (TODO; UKESAKER_2026-11-09.md §2, first slice: week two): the week's case in week two, at the church in Caliche.
// Freeform only, s47.week.Case2 (1; 0 = as before: week two has no case). Nothing new to learn: it is the shed's machine
// (FS47WeekCase::StepState, its phases, its ways out A to E, its save rules) with the week-three case's hours by the tiers
// (as FS47WeekCasePost), and its own place, sounds and words, woven into what the church already has (S47Convent: the bell under
// the gable, the altar's lamp, the sacristy's back door; S47CalicheAccess: the room's lamps).
//   Night   one of nights FirstNight to LastNight (9 to 12) from the seed: never on week two's big night and two clear of it where
//           the window lets it, not on a night the story spine has a beat (S47SpineBeats), not on the shed's own night. Checked
//           again until it begins (Recheck): a big night moved onto it shifts it; the church held tonight by a spine beat
//           (SpineHeldPlaces, s47.spine.HoldPlace) or a recovery team (S47CaseTokens::HeldTonight) shifts it a night, or lets it go.
//   Hook    the morning before, a typed line in the night log at SARO: the array's bearing on the church after midnight. (Review 2 Dec,
//           Tom's voice rule: on the set in Dale's name only his recorded takes, word for word; the rest is paper. See TakeTexts.)
//   Day     its evening, the night's one bearing slip points at the church (FS47Places::PointAt).
//   Night   half an hour before its arrival hour, Dale's recorded "It's there again. Same bearing." The church stands dark (its lamps out); within
//           earshot, now and then, the bell, with nobody at the rope. The night's events hold off (HoldsPlace).
//   Phase1  on arrival: the bell, three strokes, uneven; the altar's lamp comes up (candles lit, nobody seen to light them); a
//           carrier in the nave. Inside with the lamp on: somebody sitting in the back pew, and then nobody. Kept: a field record.
//   Phase2  knocking, then blows, at the sacristy's back door, from outside (only when the tiers let the breach be a full meeting).
//   Phase3  the back door goes in (S47Convent::SetBackOpen), the altar's lamp goes out, and it looks through the church: the nave,
//           then the three places to hide (ChurchHides) in an order from the seed, one look every LookGap. Low and dark (S47Sneak) is
//           the rule, as at the shed: caught in a look standing or lit, inside the walls, the player has SeenGrace seconds to be out
//           of a door, or is taken (FS47Taken::TakeNow, the dark one's taking). After the last look it gives up (C, settled by how the
//           player leaves). Staying through it (C or D) finds the back pew: what sat there, and the bell's rope. Close work pays.
//           Without the mission church (the white board church stands) there are no hiding places: it only breathes and gives up at
//           the cap, as at the empty post.
//   Out     its morning: a note by the phone for each way out (C and E also a take of his on the set); B to E leave a record; the case
//           closes in the church's own words (EndingFor, through FS47WeekCase::CloseCase). The back door is shut again the morning after
//           (A: the day after it is found broken in). Found in phase three, the taking is the case's own (FS47Taken::CaseTakeHere).
// Saved as "weekChurch" (ListedSaveKeys); an older save has none, and a game already past LastNight never gets it.
namespace S47ChurchCase
{
	SIGNAL47_API bool On(); // s47.week.Case2

	// The church's own metres (S47Convent: x east from the front wall's middle plane, z south of the axis). Road metres: Origin + (x, z).
	inline constexpr double OriginX = 21.0, OriginZ = 2095.5;
	// One place to hide: where the player crouches, its words, and the two doors it can be left by (the building rule: two ways out).
	struct FHide { const TCHAR* Id; const TCHAR* Label; double X, Z; const TCHAR* WayA; const TCHAR* WayB; };
	SIGNAL47_API TConstArrayView<FHide> Hides();
	inline constexpr double InReach = 1.4;   // within this of a hide's point the player is in it
	// Inside the church's walls (the nave and the sacristy), church metres.
	SIGNAL47_API bool Inside(double X, double Z);
	// Which hide (X, Z) is in; -1 none.
	SIGNAL47_API int32 HideAt(double X, double Z);
	// The looks of phase three: first the nave (-1), then each hide once in the seed's order.
	SIGNAL47_API TArray<int32> LookOrder(int32 Seed);
	inline constexpr double FirstLook = 12., LookGap = 24., GiveUpAfter = 14., SeenGrace = 6.;
	// Seconds into phase three of look I (0 the nave); and when it gives up after the last one.
	SIGNAL47_API double LookTime(int32 I);
	SIGNAL47_API double GiveUpTime();
	// Whether a look at Looked (-1 the nave) finds a player in PlayerHide (-1 none), inside the walls or not, low and dark or not.
	// Low and dark is never found; standing or lit, found in the open, or in the very place it looks at.
	SIGNAL47_API bool LookFinds(int32 Looked, int32 PlayerHide, bool bInside, bool bLowDark);
	// The thoughts.
	SIGNAL47_API FString BreachThought();
	SIGNAL47_API const TCHAR* ThoughtPew();
	SIGNAL47_API const TCHAR* ThoughtPewGone();
	SIGNAL47_API const TCHAR* ThoughtKnock();
	SIGNAL47_API const TCHAR* ThoughtPassed();
	SIGNAL47_API const TCHAR* ThoughtSeen();
	SIGNAL47_API const TCHAR* ThoughtGaveUp();
	SIGNAL47_API const TCHAR* ThoughtDoorNow(); // halfway through the grace after being seen
	// Of the two doors (front 0,0 and back 15,0, church metres), the nearer to (X, Z): true the front.
	SIGNAL47_API bool FrontNearer(double X, double Z);
	// The banned words of happenings and week-case texts (whole words and parts); true: clean.
	SIGNAL47_API bool WordsClean(const FString& Text, FString* OutWhich = nullptr);
}

class SIGNAL47_API FS47WeekCaseChurch
{
public:
	using EPhase = FS47WeekCase::EPhase;
	using EOutcome = FS47WeekCase::EOutcome;
	static constexpr int32 FirstNight = 9, LastNight = 12, BigRound = 1, BigClear = 2;
	static constexpr double Reach = 40., Leave = 70.;
	static constexpr const TCHAR* PlaceId = TEXT("church");
	// The case's night from the seed: week two's big night (0 or less: not known), nights to keep off (the shed's, 0 none), and the
	// first night it may still be (a shift, MinNight). 0: none fits.
	static int32 PlanNight(int32 Seed, int32 BigNight, int32 AvoidNight = 0, int32 MinNight = 0);
	// A night of the story spine's own beats (S47SpineBeats::All): kept off where the window allows.
	static bool SpineNight(int32 Night);
	static constexpr double UsualRate = 14.67;
	// As the week-three case's (FS47WeekCasePost::PlanFor), with its own rolls.
	static FS47WeekCase::FPlan PlanFor(int32 Seed, int32 Night);
	// Two nights before the case (its hook falls the morning before). -1: no case in this game.
	static int32 AnchorFor(int32 PlannedNight, int32 Night);
	static bool TierLets(double NightHour, double Rate, const FS47WeekCase::FPlan& P, int32 Night);

	static S47J::FObj SaveState(const FS47WeekCase::FState& St, int32 Planned);
	static void LoadState(const S47J::FObj& O, FS47WeekCase::FState& St, int32& Planned);

	bool HoldsGround() const { return S47ChurchCase::On() && (S.Phase == EPhase::Phase1 || S.Phase == EPhase::Phase2 || S.Phase == EPhase::Phase3); }
	bool HoldsPlace() const { return S47ChurchCase::On() && S.Phase == EPhase::Night; }
	bool NightHolds(int32 Night, double Hour) const { return S47ChurchCase::On() && FS47WeekCase::NightHoldsState(S, Night, Hour); }
	static bool Holds(const US47Main* M);
	static bool HoldsPlace(const US47Main* M);
	static bool NightHolds(const US47Main* M);

	explicit FS47WeekCaseChurch(US47Main* Main) : M(Main) {}
	~FS47WeekCaseChurch();
	void Begin(const S47J::FObj& Saved);
	void Stop();
	void Step(double Dt);
	S47J::FObj Save() const;
	EPhase Phase() const { return S.Phase; }
	EOutcome Outcome() const { return S.Outcome; }
	int32 PlannedNight() const { return Planned; }
	FString StateText() const;
	FString HidesText() const;

	// Review (2 Dec, Tom's voice rule): what goes over the set in his name is only his recorded takes, word for word (TakeTexts, from
	// Narrative/DaleVoice/catalog.json); MorningLines is empty where no take fits, and the note by the phone (MorningNote) says it.
	static TArray<FString> MorningLines(EOutcome O);
	static FString MorningNote(EOutcome O);
	static TArray<FString> HelpLines();
	static TArray<FString> DaleWords();  // every line the case sends with his head or as his hail
	static TArray<FString> TakeTexts();  // the takes they are, and their ids
	static TArray<FString> TakeIds();
	// The church's own closing words (FS47WeekCase::CloseCase asks for key "church"): the shed's pay, attention and telex.
	static FS47WeekCase::FEnding EndingFor(EOutcome O);
	// FS47Taken::CaseTakeHere: phase three on, and the player inside the church's walls (s47.week.Case2).
	static bool TakeHereState(bool bOn, EPhase Phase, bool bInside) { return bOn && Phase == EPhase::Phase3 && bInside; }
	bool TakeHere() const;
	// The back door shut again after the case: B to E from the morning after the night; A (found broken in) the day after that.
	static bool ShutBackState(const FS47WeekCase::FState& St, int32 Night);
	static FString TraceText(EOutcome O);
	static FString TraceKey(EOutcome O, int32 Night);
	static TArray<FString> AllWords();

	// ---- F10 (S47WeekCaseDev.cpp) ----
	bool DevStart(FString& Why);       // tonight, now, past its hours: waiting for the player at the church
	bool DevPhase3(FString& Why);      // on the ground: the back door goes now
	// WEEKPATCH5-20261202 (UKESAKER patch 5): a way out, settled as a real one leaves it (FS47WeekCase::DevOutState), its morning by
	// the machine's own rule (B to E back at SARO, A the next morning), so the traces, his morning and the close can be checked.
	bool DevForce(EOutcome O, FString& Why);
	void DevStop();
	static bool SelfTest(TArray<FString>& Lines);
private:
	US47Main* M = nullptr;
	FS47WeekCase::FState S;
	int32 Planned = 0;
	S47J::FObj Loaded; // kept as it came while s47.week.Case2 is 0, so that nothing is lost
	FS47WeekCase::FState DevBefore; int32 DevPlanned = 0; bool bDevBefore = false;
	TSharedPtr<uint8> Alive = MakeShared<uint8>(0);
	double LastClock = -1, Rate = 14.67, TryIn = 0, Paced = 0, HookSince = -1, SaidIn = 0, DaleUntil = 0;
	double KnockIn = 0, BreathIn = 0, BellIn = 0, PewAt = -1, SeenFor = -1;
	int32 BellLeft = 0, NextLook = 0;
	TArray<int32> Order;
	TArray<FString> DaleLines;
	enum class EDale : uint8 { None, Hook, Night, Morning, Help };
	EDale DaleOwns = EDale::None;
	bool bRhythmBegan = false, bScriptsHeld = false, bLoop = false, bOmen = false, bHailed = false, bOnGround = false;
	bool bDark = false, bPewSaid = false, bGaveUp = false, bTakeTried = false, bSaidIn = false, bDoorNowSaid = false, bBackShut = false;
	void StepBackDoor();
	bool Recheck(int32 Night);
	int32 BigWeekTwo() const;
	int32 ShedNight() const;
	bool HeldTonight(int32 Night) const;
	bool PlaceAt(FVector& Door, double& Dist) const;
	bool PlayerLocal(double& X, double& Z) const;
	FVector ChurchAt(double X, double Up, double Z) const;
	FS47WeekCase::FIn ReadIn(double Dt, const FS47WeekCase::FPlan& P);
	void Apply(const FS47WeekCase::FOut& O, EPhase Was);
	void StepGround(double Dt);
	void StepNightBell(double Dt);
	void StepLooks(double Dt);
	void Lamps(double Altar, double Rest);
	void Toll(int32 Var);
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
