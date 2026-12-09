#pragma once

#include "CoreMinimal.h"
#include "S47Observe.h"

// PLAN-CHECK-1 (TODO; UKESAKER_2026-11-09.md §3 point 5, §5 patch 4): the week case's searcher and the farm's hiding places. Phase
// three of the shed (S47WeekCase.h): the door has burst, and the tall thing that was in there goes looking. It goes to the last sound
// first (the truck's starter, else the door it came out of), then through the hiding places in turn: the first drawn from the seed
// between the two nearest that sound, then always the nearest one it has not looked at. At each it stands off to one side and its
// light goes over the place for a few seconds: a look. It gives up after GiveUpSeconds or MaxLooks looks, walks back into the shed's
// light, and the shed goes dark (way out C, settled by how the player then leaves).
//
// What it knows is the observation contract's (S47Observe.h, s47.alien.Contract): the player where it saw them, a sound where it heard
// it (a thrown thing, S47Noise, is a sound it cannot tell from the player and draws it away; so does the camera's flash, which is loud),
// a lamp held on it where the lamp shines from. Its brain (FS47FarmSearcher) is never given where the player truly is; its senses are
// FS47FieldChase's (Sees, Hears) with the Tall One's temper, measured by the case's world part (S47WeekCaseSearch.cpp). A lamp put on it
// holds it as at any visit (FS47VisitAttention). No new mechanic and no new key: low, dark and still is the rule (S47Sneak). A hiding
// place does for that player what the table at SARO does (S47Hide.h): crouched there with the lamp off, the player counts as hidden
// (lowness 2: seen from S47Sneak::HiddenSight, feet heard from HiddenSteps). Standing, lit or running there, it is just ground.
//
// Seen, it shows it (a thought, the sound) and comes; still in its sight after FS47FieldChase::TakeAfterSign seconds and within TakeReach,
// on foot, it takes the player (FS47Taken::TakeNow: way out E). Never in the cab in week one (FS47WeekCase::MayTakeInCab): there it
// rocks the truck and its light goes through the windshield (the cab's rules, S47WeekCaseCab.cpp). Lost from sight, it looks where it
// last saw the player (a look like any other).
//
// The hiding places are data, per place (Hides): the four of the Alderete farm are built from what already stands there (the farm's
// props, S47FarmDressing, the stock tank, S47FarmWindmill, and the roadside ditch + earthen berm, S47FarmDressing).
// s47.week.Searcher (1): 0 the old phase three (the plain reserve, FS47WeekCase::ReserveSearcher, and the search's 180 s cap).
// Pure here: no world, no allocation in a step. Positions are three-space metres (the area's), Y up; the data are road-local.
namespace S47FarmHides
{
	SIGNAL47_API bool On(); // s47.week.Searcher

	// WEEKPATCH5-20261202 (UKESAKER §1 phase 3, patch 4: «Står spilleren foran døra, blir hun slått bakover og får ca. 3 sekunder til å
	// løpe»). The shove itself is the door's (FS47FarmShedDoor::Breach, within 2.8 m of it); s47.week.BreachHold (1) adds the rest: on
	// foot within HoldReach of the door at the breach, the searcher stays in the shed HoldSeconds of play before it steps out (its brain
	// and its ninety seconds wait too), and the breach shakes the view (the walker's own Shake) with a heavier thud for the one thrown.
	// 0: as before (it steps out at once, no shake).
	SIGNAL47_API bool BreachHoldOn();
	constexpr double HoldSeconds = 3.0, HoldReach = 25.0, ShakeReach = 12.0;
	// Pure: the seconds it stays in, from the player's metres to the door at the breach (any value with bOn false: 0).
	SIGNAL47_API double HoldFor(bool bOn, double ToDoor, bool bDriving);
	// Pure: the view's shake at the breach (the walker's Shake, 0 none): thrown back, the most; near on foot, less with the metres.
	SIGNAL47_API double BreachShake(bool bOn, double ToDoor, bool bThrown, bool bDriving);

	// One hiding place. Prop: the thing it is behind (road-local middle, PropHalf its rough half-size); Label: its words in a thought.
	// Which: 0 a farm prop (S47FarmDressing), 1 the stock tank (S47FarmWindmill), 2 the roadside ditch (S47FarmDressing).
	struct FHide { const TCHAR* Id; const TCHAR* Label; double PropX, PropZ, PropHalf; int32 Which; };
	SIGNAL47_API TConstArrayView<FHide> Hides(const FString& Place);

	constexpr double InReach = 1.4;    // within this of the place's point (the far side of its prop) the player is in it
	constexpr double Behind = 0.9;     // the point stands this far past the prop's edge, away from the shed
	// The searcher looks from this far to one side of the point. Review (2 Dec): the near edge of a place (LookSide - InReach, 4.2 m) is
	// past the most a hidden player can be seen from (S47Sneak::HiddenSight 3 m, times FS47FieldChase::SightReach's brightest night
	// 1.35: 4.05 m), and its far edge (7 m) well inside a standing player's reach on the darkest night (16 m).
	constexpr double LookSide = 5.6;
	// The hiding place's point (behind the prop, seen from From, the shed) and where a searcher stands to look at it (Side +1 or -1).
	// 2D in x, z; Y is the caller's.
	SIGNAL47_API FVector2D PointOf(const FHide& H, const FVector2D& From);
	SIGNAL47_API FVector2D LookOf(const FHide& H, const FVector2D& From, double Side);
	// Which of these points (x, z) a player at (X, Z) is in; -1 none.
	SIGNAL47_API int32 In(TConstArrayView<FVector2D> Points, double X, double Z);
	// What a searcher's senses take the player's lowness for: in a hiding place, crouched (S47Sneak::LowAndDark), the lamp off: hidden (2).
	SIGNAL47_API double SenseLowness(double Lowness, bool bLampOn, bool bInHide);
	// The order the places are looked at from From: the first drawn by Seed between the two nearest, then always the nearest not yet looked at.
	SIGNAL47_API TArray<int32> Order(TConstArrayView<FVector> Points, const FVector& From, int32 Seed);
	// The thought at the breach: where to go (the nearest place's label); empty with none.
	SIGNAL47_API FString BreachThought(const FString& Label);
	SIGNAL47_API const TCHAR* ThoughtIn();      // first time in a place, low and dark
	SIGNAL47_API const TCHAR* ThoughtPassed();  // it looked at the place the player is in, and went on
	SIGNAL47_API const TCHAR* ThoughtSeen();    // it has the player in sight
	SIGNAL47_API const TCHAR* ThoughtGaveUp();  // it goes back
	SIGNAL47_API const TCHAR* ThoughtLetGo();
	SIGNAL47_API const TCHAR* ThoughtGetDown(); // in a place, but standing or lit   // it had the player, and the taking was refused (the night's gates)
	// Its words for the record a flash gives (the better find), at the clock's words.
	SIGNAL47_API FString FlashRecord(const FString& ClockWords);

	// Camera flash freeze state on the week-case searcher (once per case visit, pure).
	struct FFlashFreezeState
	{
		double Left = 0.0;
		bool bHeld = false;
		FVector LookAt = FVector::ZeroVector;
		void Reset() { Left = 0.0; bHeld = false; LookAt = FVector::ZeroVector; }
	};
	SIGNAL47_API double ActivateFlashFreeze(FFlashFreezeState& State, double Seconds, const FVector& FlashEye);
	SIGNAL47_API bool StepFlashFreeze(FFlashFreezeState& State, double Dt);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

class SIGNAL47_API FS47FarmSearcher
{
public:
	enum class EDo : uint8 { ToSound, ToHide, Look, Hunt, Back, Gone };
	static const TCHAR* DoName(EDo Do);
	static constexpr double GiveUpSeconds = 90, HardCap = 150, LookSeconds = 4.5, ReachM = 1.4, TakeReach = 1.7;
	static constexpr double WalkMps = 1.7, HuntMps = 2.6, BlindMps = 2.0, MemorySeconds = 6, BackSeconds = 25;
	static constexpr int32 MaxLooks = 4;
	static constexpr double NewSoundM = 3; // a sound this far from where it is going is a new one

	struct FIn
	{
		double Dt = 0;
		FVector Body = FVector::ZeroVector; // its feet
		FS47Observed Obs;                   // what it knows this step: the contract's clues, nothing else
		bool bHeld = false;                 // its attention holds it now (a lamp on it, a sound it turned to)
		FVector HeldLook = FVector::ZeroVector;
		bool bMayTake = false;              // the player on foot (the scene's rule, never a place)
		bool bStuck = false;                // its legs got nowhere toward its goal for a while
	};
	struct FOut
	{
		EDo Do = EDo::ToSound;
		FVector Goal = FVector::ZeroVector, Look = FVector::ZeroVector;
		double Pace = 0;
		int32 Hide = -1;       // the place it is going to or looking at; -1 a sound or a sighting
		bool bLooked = false;  // finished a look this step
		bool bSign = false;    // it saw the player: a hunt began this step
		bool bLost = false;    // lost the player from sight this step
		bool bTake = false;    // reached the player it sees, after its sign, on foot
		bool bGaveUp = false;  // gave up this step (it goes back)
		bool bHome = false;    // back at the shed this step: gone
		const TCHAR* Why = TEXT("");
	};
	// Points: the hiding places' points; Looks: where it stands to look at each (same order). Home: the shed's door, where it came out.
	// Sound: the last sound the player made here, if any (it goes there first; else it looks round the door).
	void Begin(TConstArrayView<FVector> Points, TConstArrayView<FVector> Looks, const FVector& Home, const TOptional<FVector>& Sound, int32 Seed);
	FOut Step(const FIn& In);
	// The taking refused (the night's gates): it goes back now.
	void SendBack();
	EDo Doing() const { return Do; }
	int32 Looks() const { return LooksDone; }
	double Age() const { return Clock; }
	bool Out() const { return Do != EDo::Gone; }
	bool Began() const { return bBegan; }
	const TArray<int32>& OrderNow() const { return Order; }
	static bool SelfTest(TArray<FString>& Lines);

private:
	TArray<FVector, TInlineAllocator<6>> P, L;
	TArray<int32> Order;
	FVector HomeAt = FVector::ZeroVector, Target = FVector::ZeroVector, TargetLook = FVector::ZeroVector, LastSeen = FVector::ZeroVector;
	EDo Do = EDo::Gone;
	int32 Seed = 0, Next = 0, Hide = -1, LooksDone = 0;
	double Clock = 0, LookLeft = 0, SignAge = 0, Unseen = 0, BackAge = 0;
	bool bBegan = false, bOrdered = false;
	void NextHide(const FVector& From);
	void StartLook(FVector At, int32 InHide);
};
