#pragma once

#include "CoreMinimal.h"
#include "S47Gaze.h"
#include "S47Json.h"

class US47Main;
struct FS47DirectorMark;

// ANCHOR-SARO-20261203 (Docs/Design/World/NattForNatt/PLAN.md item 8; ANKERPUNKTER.md 2.1 and 3.1). The station's ten anchors beside the
// farm's two (S47FarmAnchors.h), as data: id, type, Seat (where the player must be to see it), Stage (where it shows), the distance it
// is seen at, the week it opens (ANKERPUNKTER 2.4: a lamp edge from night 8 and never before 22:00, a doorway, a hide and a window with a
// figure from week 3), its rest after use, its longest wait, its way out and its cover, and the nights of NETTENE that use it.
// Positions are SARO's scene metres (three-space: x east, y up, z south; Up over the floor or ground there), taken from the station's own
// geometry in the code (the control room's glass, S47WindowWarn; its window eye, S47ArrayShot; the low lights' first spot, S47DuskOrb;
// the hides, S47Hide; the yard fence, S47SmallHints; the truck's pad, S47Legs). Director marks (S47DirectorMarks.h, marks.json) whose
// note begins with the anchor's id move them, as the farm's: a "place" mark its Stage, a "view" mark its Seat.
//
// Wired in play (both through the Director's low lights, dusk_orb, S47FreeformDirector.cpp; its own schedule, gates and LoudSlots/
// NightTally claims unchanged; the anchor changes where and how the visit plays, never when or how often):
//   saro:ctrl_window   only a visit at the station's own first spot (FS47DuskOrb::HomeX/HomeZ: not one the visit's seed or scenario A
//                      put elsewhere, OrbSite/ArrayOrbsSite), the player in the building, in the control room, on its Seat, and the
//                      first light still on its first leg (before its first hop) within ShiftMaxM of the Stage: while every light
//                      shown and the Stage are out of view (or before the first has faded in), the drawn lights are lifted by that
//                      small shift so the first hangs at the Stage over the dishes outside the north glass (30-60 m), and only its
//                      flight is held there (FlightAge; its flicker, phase, drone, presence and the visit's own clock run on) with a
//                      slow hover added to the drawn place (OrbDrawn), never to the Director's Anchor (EventAnchor, OrbPair, LogPick
//                      and WatchFirstHour stay as they were: the shift is a few metres, mostly up, over the same spot). Seen (1 s
//                      within 15 degrees, S47Gaze, the line through the glass) it hangs ShowS more; not seen within WaitS (20 s), or
//                      the player off the Seat or out of the control room, it plays on all the same: the flight goes on from where it
//                      was held and the shift and hover fade out over ReturnS, so every later stop is over its own equipment. One gaze line.
//   saro:yard_lamp_edge the light over the truck in the yard on night 19's spine visit (the only exterior station act that stands at a
//                      fixed place in the yard; the fence figures are AI bodies whose place their brain owns): the player outdoors on
//                      the yard's Seat, from night 8 and 22:00 (the lamp edge's week rule): nothing of the visit startles until the
//                      gaze (or WaitS, or the player off the Seat or indoors); seen, ShowS more, then its own rules again (so one come
//                      within 7 m sees it before it goes up). Its flight is not held. One gaze line.
// Scenario A's visits (bAOrbsVisit) are never anchored.
// ANCHOR-SARO-MORE-20261203: three more acts wired, each the act's own when and how often unchanged (only where it is watched from and a
// wait of at most 20 s for the gaze):
//   saro:ctrl_window   also the array's own moves, seen through the north glass: night 1's turn at 00:41 (FS47Happenings::TurnFirstArray's
//                      live turn, S47FirstDay.cpp) and night 4's drives at 02:14 (FS47WeekCase::NudgeArray, S47WeekCase.cpp). With the
//                      player in the control room on the Seat and the dishes out of the view (not within 35 degrees with a clear line),
//                      the move waits (HoldDishAct) until the view comes to them, WaitS (20 s), or the player leaves the Seat; then it
//                      plays as it always did (its GLANCE too). Watched for DishWatchS after it starts: one gaze line ("array turn" or
//                      "drives"; the id saro:ctrl_window, or saro:ctrl_window:dish while a dusk_orb hold owns the anchor), and it stands
//                      for the camera (S47PhotoGaze) while watched. A fixed beat of the night: not refused by the anchor's cap or rest (it
//                      is once a game), and it takes the anchor for that night only (no rest after it, not saved). A pause, a menu or a
//                      modal (FS47FreeformSession::Held, ModalOpen) stops the wait's clock; it never lets the move go.
//   saro:hall_service_door the small hint service_door_open (S47SmallHints::Play opens the door out of sight, as always): from the week rule's
//                      night 15, the first time that night the player stands in the corridor on the Seat with that door still open, the
//                      door is watched up to WaitS (seen: ShowS more); one gaze line ("door open"), and it stands for the camera.
//   The two dusk_orb anchors now stand for the camera as well (S47PhotoGaze::Stands) while they hold.
// The other seven are data here (Seat, Stage and rules); ANCHOR-ACTS-20261204 gives each its own act on its nights (S47AnchorActs.h).
// Cap and rest: by the game's seed, saved with the Director ("saroAnchors": the night each anchor was last used), so a Continue does not
// give an anchor twice a night.
// s47.anchor.Saro (1): as above. 0: the low lights exactly as before.
namespace S47SaroAnchors
{
	SIGNAL47_API bool On(); // s47.anchor.Saro

	enum class EAnchor : uint8 { CtrlWindow, CtrlGlassHigh, RoofWest, YardLampEdge, HallServiceDoor, ArchiveWindow, DeskHide, RecordsNook, ArrayGap, PhoneHall, Num };
	enum class EType : uint8 { Window, Horizon, LampEdge, Doorway, Hide, Sound };
	SIGNAL47_API const TCHAR* TypeName(EType T);

	// ---- the list (ANKERPUNKTER 3.1) ----
	struct FDef
	{
		EAnchor Kind;
		const TCHAR* Id;
		EType Type;
		double SeatX, SeatZ, SeatM;       // scene metres; the Seat's radius
		bool bSeatIndoors;                // the Seat is in the building (else out of doors)
		double StageX, StageUp, StageZ;   // scene metres, Up over the floor or ground there
		double SeeMin, SeeMax;            // from the Seat to the Stage
		int32 FromNight;                  // the week rule (ANKERPUNKTER 2.4): not before this night
		double NotBeforeHour;             // and not before this hour of the night (0: any; 22: from 22:00 to dawn)
		int32 RestNights;                 // nights without, after a night it was used
		double WaitS;                     // the longest it waits for the gaze
		const TCHAR* Exit;                // the way out from the Seat (never across the Stage)
		const TCHAR* Cover;               // the nearest break of the line of sight
		const TCHAR* Nights;              // who uses it (NETTENE)
		bool bWired;                      // an act uses it in play now
	};
	SIGNAL47_API TArrayView<const FDef> All();
	SIGNAL47_API const FDef& Def(EAnchor A);
	SIGNAL47_API const FDef* Find(const FString& Id);

	// ---- one anchor, as placed ----
	struct FAnchor
	{
		EAnchor Kind = EAnchor::CtrlWindow;
		bool bFromMarks = false;
		bool bSeatFromMarks = false, bStageFromMarks = false;
		bool bLiveSeat = false, bLiveStage = false;
		double LiveStageY = 0; // absolute scene metres, while StageUp remains relative to the exported ground
		double SeatX = 0, SeatZ = 0, SeatM = 0;
		double StageX = 0, StageUp = 0, StageZ = 0;
	};
	// From marks first (the note begins with the id; the last of each kind wins), else the list. Pure.
	SIGNAL47_API FAnchor Resolve(EAnchor A, TArrayView<const FS47DirectorMark> Marks);
	// Live seat and stage independently override the session marks and defaults.
	SIGNAL47_API const FAnchor& Get(EAnchor A);
	SIGNAL47_API bool OnSeat(const FAnchor& A, double X, double Z);
	// Marks place an indoor Seat this close, an outdoor one this close.
	inline constexpr double MarkSeatInM = 3, MarkSeatOutM = 8;

	// ---- rules ----
	// The week rule: Night >= FromNight and, with NotBeforeHour, the hour of the night (00-08 counted as 24-32) at or past it. Pure.
	SIGNAL47_API bool OpenOn(const FDef& D, int32 Night, double HourOfDay);
	inline bool FreeOn(int32 Night, int32 LastNight, int32 Rest) { return LastNight <= 0 || Night - LastNight > Rest; }
	SIGNAL47_API bool Free(EAnchor A, int32 Seed, int32 Night);
	SIGNAL47_API void Use(EAnchor A, int32 Seed, int32 Night);
	// N-40: the use given back (the act that took it never came to its point); only when the last use is this Night. Returns whether it was.
	SIGNAL47_API bool Release(EAnchor A, int32 Seed, int32 Night);

	inline constexpr double ShowS = 3;        // held after it was seen, before it plays on
	inline constexpr double HoldFromS = 3.2;  // the visit's clock is held no earlier than this (its lights have faded in: FS47DuskOrb::Visibility)
	inline constexpr double LateS = 40;       // not engaged in the visit's last seconds
	inline constexpr double HiddenDeg = 55;   // moved only while this far off the view (as the farm's lamp edge)
	inline constexpr double YardSeeMaxM = 45; // the yard: the light over the truck no further than this from the player
	inline constexpr double HomeNearM = .5;   // a visit at the station's own first spot: its Anchor this close to FS47DuskOrb's home
	inline constexpr double ShiftMaxM = 5;    // the most the drawn lights are lifted toward the Stage
	inline constexpr double ReturnS = 3;      // after the hold, the shift and the hover fade out over this
	// The wait: the gaze's seconds so far within 15 degrees; true the frame it plays on (seen, then ShowS; or WaitS unseen).
	struct SIGNAL47_API FWait
	{
		bool bOn = false, bDone = false;
		double Wait = 0, Shown = -1;
		void Begin() { bOn = true; bDone = false; Wait = 0; Shown = -1; }
		bool Step(double Dt, double SeenSecs, double WaitS, double HoldS);
	};

	// ---- the Director's low lights (dusk_orb) ----
	struct FOrbFrame
	{
		int32 Incident = -1;      // the Director's IncidentSerial
		double Visit = 300;       // the visit's length (FS47DuskOrb::VisitSeconds)
		int32 Lights = 1, Seed = 0;
		bool bScenario = false;   // scenario A's visit (bAOrbsVisit): never anchored
		bool bTruck = false;      // the light over the truck is shown now
		FVector TruckAt = FVector::ZeroVector; // where (scene)
	};
	// Once a frame while the visit is up and nothing has startled it (OrbFleeAge < 0). Never changes the Director's Anchor or Age.
	// True while held: the Director then skips its startle checks for this frame.
	SIGNAL47_API bool StepDuskOrb(US47Main* M, double Dt, const FOrbFrame& In, const FVector& Anchor, double Age);
	// The flight's own age for this incident: Age, less the seconds saro:ctrl_window held it (Age itself, for any other incident).
	SIGNAL47_API double FlightAge(int32 Incident, double Age);
	// Where one light of this incident is drawn: FS47DuskOrb::Position at FlightAge, plus the held shift and hover (fading out after).
	SIGNAL47_API FVector OrbDrawn(int32 Incident, const FVector& Anchor, double Age, int32 Index, int32 Seed);
	// Tests written for the low lights as they were (S47DuskOrbTest, S47ArrayOrbsTest) hold the anchors off while they run: as 0.
	SIGNAL47_API void TestOff(bool bOff);
	// The night each anchor was last used, for the game's seed (nullptr: none used); Load(nullptr): none.
	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& O);
	// The visit is over (Finish): the open gaze line, if any.
	SIGNAL47_API void EndDuskOrb();
	// Session start and Continue (FS47FreeformDirector::Begin): the held act dropped (its line written), the marks read again.
	SIGNAL47_API void ResetSession();
	// The id of the anchor holding the visit now (nullptr: none), for tests and F10.
	SIGNAL47_API const TCHAR* HoldingNow();
	// The ctrl_window Stage in the scene (its ground there, US47Night::SaroFloorAt). False without a world.
	SIGNAL47_API bool StageScene(US47Main* M, EAnchor A, FVector& Out);

	// ---- ANCHOR-SARO-MORE-20261203: the array's own moves (saro:ctrl_window) and the service door (saro:hall_service_door) ----
	enum class EDishAct : uint8 { FirstTurn, Drives0214 };
	SIGNAL47_API const TCHAR* DishActName(EDishAct A); // "array turn", "drives"
	inline constexpr double DishWatchS = 12;  // watched this long after the move starts (night 1's lamps blink as one 12 s)
	inline constexpr double DishRangeM = 450; // the dishes seen within this (GAZE-HIDDEN-20261203: the array runs 40 to 421 m from the Seat)
	// Asked the frame the move would start, and every frame after while it is held: true holds it this frame (ask again next frame);
	// false: start it now (and from then on false for this act tonight). s47.anchor.Saro 0 (or TestOffDish): always false.
	SIGNAL47_API bool HoldDishAct(US47Main* M, EDishAct Act);
	// The game's frame (FS47WeekCase::Step): the held move's wait, its gaze watch and the camera's stand; the service door's watch.
	SIGNAL47_API void StepFrame(US47Main* M, double Dt);
	// S47SmallHints::Play opened the service door (service_door_open), tonight.
	SIGNAL47_API void ServiceDoorOpened(US47Main* M);
	// The tests written for the night-1 turn as it was (S47FirstHourTest) hold only these two moves off while they run.
	SIGNAL47_API void TestOffDish(bool bOff);
	// Pure: the hold's rule. bOnSeat, bLooking (the dishes within GlanceDeg, clear), Waited seconds so far: true keeps holding.
	SIGNAL47_API bool DishHolds(bool bOnSeat, bool bLooking, double Waited, double WaitS);

	// Lines "ok/FAIL saro anchors: ..." (the list, marks, the week rule, cap and rest, the wait, the window's line through a pane).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
