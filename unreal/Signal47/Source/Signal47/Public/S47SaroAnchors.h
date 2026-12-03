#pragma once

#include "CoreMinimal.h"
#include "S47Gaze.h"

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
//   saro:ctrl_window   the player in the building, in the control room, on its Seat as a visit of the low lights is up: while every light
//                      of it and the Stage are out of view (or before the first has faded in), the lights are moved together so the
//                      first hangs at the Stage over the dishes outside the north glass (30-60 m), and the visit's clock is held there
//                      (a slow hover) until the gaze: seen (1 s within 15 degrees, S47Gaze, the line through the glass) it hangs ShowS
//                      more, then plays on as it always did; not seen within WaitS (20 s), it plays on all the same. One gaze line.
//   saro:yard_lamp_edge the light over the truck in the yard (scenario A's third evening and night 19's spine visit, the only exterior
//                      station act that stands at a fixed place in the yard; the fence figures are AI bodies whose place their brain
//                      owns): the player outdoors on the yard's Seat, from night 8 and 22:00 (the lamp edge's week rule): the visit's
//                      clock is held and nothing of it startles until the gaze (or WaitS); seen, ShowS more, then its own rules again
//                      (so one come within 7 m sees it before it goes up). One gaze line.
// The other eight are data only (Seat, Stage and rules for the acts that will use them, NETTENE).
// Cap and rest live in memory for the game being played (its seed), as the farm's; nothing is saved.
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
		double SeatX = 0, SeatZ = 0, SeatM = 0;
		double StageX = 0, StageUp = 0, StageZ = 0;
	};
	// From marks first (the note begins with the id; the last of each kind wins), else the list. Pure.
	SIGNAL47_API FAnchor Resolve(EAnchor A, TArrayView<const FS47DirectorMark> Marks);
	// The same from the marks file, read once a session (ResetSession reads again).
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

	inline constexpr double ShowS = 3;        // held after it was seen, before it plays on
	inline constexpr double HoldFromS = 3.2;  // the visit's clock is held no earlier than this (its lights have faded in: FS47DuskOrb::Visibility)
	inline constexpr double LateS = 40;       // not engaged in the visit's last seconds
	inline constexpr double HiddenDeg = 55;   // moved only while this far off the view (as the farm's lamp edge)
	inline constexpr double YardSeeMaxM = 45; // the yard: the light over the truck no further than this from the player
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
		bool bTruck = false;      // the light over the truck is shown now
		FVector TruckAt = FVector::ZeroVector; // where (scene)
	};
	// Once a frame while the visit is up and nothing has startled it (OrbFleeAge < 0). May move Anchor (saro:ctrl_window) and holds Age
	// while an anchor waits. True while held: the Director then skips its startle checks for this frame.
	SIGNAL47_API bool StepDuskOrb(US47Main* M, double Dt, const FOrbFrame& In, FVector& Anchor, double& Age);
	// The visit is over (Finish): the open gaze line, if any.
	SIGNAL47_API void EndDuskOrb();
	// Session start and Continue (FS47FreeformDirector::Begin): the held act dropped (its line written), the marks read again.
	SIGNAL47_API void ResetSession();
	// The id of the anchor holding the visit now (nullptr: none), for tests and F10.
	SIGNAL47_API const TCHAR* HoldingNow();
	// The ctrl_window Stage in the scene (its ground there, US47Night::SaroFloorAt). False without a world.
	SIGNAL47_API bool StageScene(US47Main* M, EAnchor A, FVector& Out);

	// Lines "ok/FAIL saro anchors: ..." (the list, marks, the week rule, cap and rest, the wait, the window's line through a pane).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
