#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "UObject/WeakObjectPtr.h"

class US47Main;
class FS47DarkroomWall;
class UStaticMeshComponent;
struct FS47AlbumShot;

// PRINT-TAKEN-20261205 (night shift 4-5 Dec, N-18; KRITIKK 4.2: «something the player owned is moved or taken, and the player finds it
// out alone»; NETTENE nights 23 and 24). s47.dread.PrintTaken (1; 0 = never, exactly as before: nothing taken, no pale patch, nothing at
// the rock, and a print taken earlier may be pinned again from the album).
//
// Week 4 (nights FirstNight 23 to LastNight 27), from 01:00 to 05:30, while the player has been out of the SARO building (S47SaroSave::
// InStation) for at least AwayMinutes game minutes: one of the player's own prints pinned up at SARO is taken down. Which: one with SEEN
// on its back (PHOTO-GAZE, s47.photo.GazeProof) first, then one in the darkroom, then the newest (Pick). Where it hung the wall shows a
// paler square in the paint and the pin left in it (FS47DarkroomWall's patches). No text, no sound, no pay. Never without a print on
// the wall (no album is touched), never on the night of or after a taking (FS47Aftermath::TakenOn), never on a night the dread ledger
// has had a SARO scene (SaroScene: the night operator, the empty chair, the lights, the lamps, the wrong call). Once a game.
//
// The next night (FindNightFor: the night after, but never 25, 26 or 27, the big night, the week case and the told night: then 28), from
// 22:00, the print lies face down in the swept sand inside the ring of stones at Saucer Rock (the place "saucer_rock", FS47Places::Stand),
// RingOff metres from the pillar on the side toward SARO, paper-white in the lamp. E picks it up: it may be pinned again, and when looked
// at on the wall its back says where it was found (FoundLine). Not picked up, it lies there and the wall stays as it is.
//
// The player's photo evidence and pay are never touched: the print stays in the album the whole time (the album is not this file's;
// N-21's), only the wall's pin comes off. While it is away the album's PIN is not offered for it (FS47DarkroomWall::CanPin).
// Saved with the darkroom wall ("taken" and "patches" under the darkroom's "wall"; optional: an older save has neither).
//
// F10 "Dread sound (T)" > "Dread: a print off the wall now": forced (any night or hour, away or not), and it lies at the rock at once.
// Log: "S47: print taken: free14@84211 off the darkroom wall (seen back), laid at saucer_rock for night 24" and
//      "S47: print taken: found at saucer_rock, back in the album".
class SIGNAL47_API FS47TakenPrint
{
public:
	explicit FS47TakenPrint(US47Main* Main, FS47DarkroomWall* InWall) : M(Main), Wall(InWall) {}
	~FS47TakenPrint();

	static bool On(); // s47.dread.PrintTaken
	static constexpr int32 FirstNight = 23, LastNight = 27, FindBarFrom = 25, FindBarTo = 27;
	static constexpr double FromHour = 25., UntilHour = 29.5, LayHour = 22., AwayMinutes = 30., RingOff = 2.6, Reach = 2.4;
	static constexpr const TCHAR* Place = TEXT("saucer_rock");

	// What is kept (the darkroom wall's save, "taken").
	struct FState
	{
		FString Id;        // the print's frame id; empty: nothing taken yet
		int32 Night = 0;   // taken on
		int32 FindNight = 0;
		double LayFrom = -1; // the clock from which it lies at the rock
		int32 FoundNight = 0; // 0: not picked up
		bool bReleased = false; // REVIEW: given back quietly (ReleaseDue), not found: no line on its back
		bool Taken() const { return !Id.IsEmpty(); }
		bool Away() const { return Taken() && FoundNight <= 0; }
	};

	// ---- pure (tested) ----
	// The gates for the taking: the switch, nothing taken yet this game, a print on the wall, night 23 to 27, 01:00 to 05:30, away
	// AwayMinutes, not the night of or after a taking, no SARO scene from the ledger tonight.
	static bool Due(bool bOn, bool bDone, bool bHasPrint, int32 Night, double NightHour, double AwayMins, int32 TakenOn, bool bSaroScene);
	// The night it lies at the rock: the next, past 25 to 27.
	static int32 FindNightFor(int32 TakenNight);
	// 22:00 of a night (NightOf's: night N from 08:00 of its day).
	static double LayClock(int32 Night);
	// The dread ledger's beats that are scenes at SARO.
	static bool IsSaroBeat(FName Beat);
	struct FCand { FString Id; bool bSeen = false, bLab = false; };
	// SEEN first, then the darkroom's, then the newest (the last in the list); INDEX_NONE for none.
	static int32 Pick(const TArray<FCand>& Cands);
	// The line on its back once found (empty: not found).
	// (never the digits 47: as S47Text::ClockText, a 47 is written 48)
	static FString FoundLine(int32 FoundNight);
	// REVIEW-20261205: the safety release. While it is away, from the night ReleaseNights after its find night, or once it should lie at
	// the rock and has not shown for FailSecs seconds with the player out on the land, it is given back quietly: FoundNight set (Away
	// false, the album's PIN offered again), bReleased, no found line. Logged.
	static constexpr int32 ReleaseNights = 3;
	static constexpr double FailSecs = 30.;
	static bool ReleaseDue(int32 Night, int32 FindNight, double FailedFor);
	// REVIEW-20261205: the taking is recorded in the dread ledger as this beat, so the night's slot is spent (no SARO scene after it)
	static constexpr const TCHAR* LedgerBeat = TEXT("PrintTaken");
	static S47J::FObj SaveState(const FState& S);
	static FState ReadState(const S47J::FObj& O);
	static bool SelfTest(TArray<FString>& Lines);

	// ---- the game ----
	void Begin(const S47J::FObj& Saved);
	S47J::FObj Save() const { return SaveState(St); }
	const FState& State() const { return St; }
	FState& StateMutable() { return St; }
	bool Away(const FString& Id) const { return On() && St.Away() && St.Id == Id; }
	FString FoundLineFor(const FString& Id) const { return St.Taken() && St.Id == Id && !St.bReleased ? FoundLine(St.FoundNight) : FString(); }
	void Step(double Dt);
	void Stop();
	// F10: take one now and lay it at the rock at once (false: off, already taken, or nothing on the wall).
	bool Force();
	// The game's one (the darkroom wall's), or null.
	static FS47TakenPrint* Of(US47Main* M);
	// The aftermath's step calls this (S47Aftermath.cpp).
	static void StepFor(US47Main* M, double Dt);

private:
	US47Main* M = nullptr;
	FS47DarkroomWall* Wall = nullptr;
	TSharedPtr<uint8> Life = MakeShared<uint8>(0);
	FState St;
	double AwaySince = -1, PlacedAt = -1, FailFrom = -1;
	void Release(const TCHAR* Why);
	bool bItem = false, bShown = false;
	TWeakObjectPtr<UStaticMeshComponent> Paper, Box;
	bool Take(bool bForced);
	TArray<FCand> Candidates() const;
	bool SaroSceneTonight(int32 Night) const;
	bool Build();
	void Show(bool bOn);
	bool PlaceIt();
	void PickUp();
	bool Lying() const;
};
