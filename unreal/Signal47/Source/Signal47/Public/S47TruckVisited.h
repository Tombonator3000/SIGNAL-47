#pragma once
#include "CoreMinimal.h"

class US47Main;
struct FS47Obstacle;

// TRUCK-VISITED-20261205 (N-20, scratch-bm/night-20261204/RANKING-2.md; KRITIKK 4.1-4.2, horror master C: "nothing the player made is
// turned toward them"). The truck is the player's safe room out on the land. From night 15, after 22:00, at most once a week (weeks 3
// and 4: twice a game), when the parked truck has been out of the player's view for at least UnseenS game seconds while they are more
// than AwayM from it, it is found changed when they come back: the headlights on, the radio up on an empty carrier (FS47Receiver::Carrier,
// the dial lit, no programme), and, when there is clear room to turn it in place, the nose turned toward tonight's Hive act (the hook
// act's place first, else the next act still to come; S47Hive::TonightEmissions with FS47FreeformSession::CrosstalkTarget). No text.
// The first turn of the key does not catch (the lamps ran the battery down): the world's own key stall (US47World::bKeyStall, which
// starts FS47TruckTrouble's Stall with the key) is armed, and the stall is set to catch on the second turn with CatchOn(2) (a stall
// someone else started: Start(Stall, key, found dead) and CatchOn(2)). A failed turn is what the truck pulse answers (S47DreadArray).
// When the player gets in, a dry line goes in the notes (RecordEvidence "dread_truck_visited_n<night>", kept quietly).
//
// Never: before night 15, before 22:00 or from 05:00, on nights 25 and 27, on a big night or a week case's night (S47Dread30::BigNightsOf),
// during a hunt or a chase (the farm visit wanting the ground or its body out, the presence hunting, the door loop's chase), a taking or an
// abduction (FS47Taken, FS47Abduction), the truck taken or on B (FS47TruckTaken, FS47TruckOnB), a loud act on (S47NightTally::Busy), with
// the player in the truck or driving, an idling truck, lamps already lit, or another key stall waiting. Tonight's draw must allow it
// (S47NightTally::Draw with this module's own salt, ChanceTonight).
// The turn: only the truck on SARO's land (TruckAt saro; at the motel lights and radio only, as MoveParked would relabel it saro; US47World::MoveParked keeps the collider and the walker's box with it),
// standing level (pitch and roll under LevelRad), the sweep from the old heading to the new one free of the leg's obstacles
// (S47FarmWorld::TruckHits, the pattern of S47FarmWorld.cpp's parked-truck check), the new footprint grown by FootGrowM off Blocked and
// TooSteep ground, its corners within MaxStepM of the ground under the middle, and at least MinClearM clear all round. Otherwise no turn.
// A visit not found by 05:00 (or by the night's change; a forced one only then) is put back: lamps off, carrier released, its stall disarmed.
// Not saved: the lamps and the carrier are not saved in the game (the truck's yaw is, by US47World::TruckSave). The week's and the game's
// use are read back from the notes' lines after a Continue (and kept for the session by the seed).
// Log: "S47: truck visited: lights on, radio on a carrier, turned to 212 (cleared 4.1 m)" (or "not turned (<why>)"), "S47: truck visited:
// found at 38 m", "S47: truck visited: the first turn did not catch".
// s47.dread.TruckVisited (1): as above. 0: nothing (and a visit under way is put back: lamps off, the carrier released, its stall disarmed).
namespace S47TruckVisited
{
	SIGNAL47_API bool On(); // s47.dread.TruckVisited

	inline constexpr int32 FromNight = 15, BarredA = 25, BarredB = 27, PerGame = 2;
	inline constexpr double FromHour = 22, UntilHour = 29;          // FS47Happenings::NightHour: 22:00 to 05:00
	inline constexpr double AwayM = 80, FoundM = 40, UnseenS = 8 * 60;  // metres, metres, game seconds
	inline constexpr double SeenDeg = 55, SeenWithinM = 500;          // the truck in view: within this cone and distance
	inline constexpr double ChanceTonight = .6;
	inline constexpr uint32 SaltTonight = 0x54525649u;                 // (this module's own: never reused)
	inline constexpr double LevelRad = .06, FootGrowM = .3, MaxStepM = .25, MinClearM = .5, MostClearM = 6, SweepStepRad = .17;
	inline constexpr double CarrierHoldS = 3, CarrierAfterS = 6;       // the carrier refreshed while it waits; kept this long in the cab

	// ---- pure ----
	struct FIn
	{
		bool bOn = true;
		int32 Night = 15;
		double Hour = 23;          // FS47Happenings::NightHour (8 to 32)
		bool bBig = false;         // a big night or a week case's night
		bool bWeekUsed = false;    // already this week
		int32 GameUsed = 0;
		float Tonight = 0;         // tonight's draw, 0..1
		bool bBusy = false;        // a hunt, a chase, a taking, an abduction, the truck taken or on B, a loud act
		bool bDriving = false, bTruck = true, bIdle = false, bLit = false, bKeyBusy = false;
	};
	// Whether a visit may be staged tonight now (the distance and the unseen time aside). Why: the refusal, static text.
	SIGNAL47_API bool Gate(const FIn& In, const TCHAR*& Why);
	// The unseen time after a step of DtGame game seconds: back to 0 while the player is within AwayM or has the truck in view.
	SIGNAL47_API double StepUnseen(double Unseen, double DtGame, double Dist, bool bSeen);
	// The truck's heading (rotation.y, 0 faces -Z) that points its nose along (Dx, Dz), and the map azimuth (north 0, east 90) of one.
	SIGNAL47_API double HeadingAlong(double Dx, double Dz);
	SIGNAL47_API double AzimuthOfHeading(double Heading);
	// The bearing as written for the player (%03d): 0..359, never with 47 in it (047, 147, 247, 347 go one on).
	SIGNAL47_API int32 SaidBearing(double Az);
	// The turn in place from Old to New at (X, Z): the metres clear round the new footprint (MinClearM..MostClearM), or under 0 with Why
	// when it may not be done. Blocked: where the truck may not stand (Blocked or TooSteep); Height: the ground (null: flat).
	SIGNAL47_API double TurnClear(const TArray<FS47Obstacle>& Obstacles, double X, double Z, double Old, double New, double HalfW, double HalfL,
		TFunctionRef<bool(double, double)> Blocked, const TFunction<double(double, double)>& Height, const TCHAR*& Why);

	// ---- the game ----
	SIGNAL47_API void Step(US47Main* M); // once a frame (FS47WeekCase::Step)
	// F10: staged now on the truck where it stands (the night, the hour, the draw, the distance and the unseen time aside; the rest holds).
	SIGNAL47_API bool Force(US47Main* M, FString& Out);
	SIGNAL47_API FString StatusLine();

	// Lines "ok/FAIL truck visited: ..." (the gates, the unseen time, the heading, the turn's clearance, the second turn catches).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
