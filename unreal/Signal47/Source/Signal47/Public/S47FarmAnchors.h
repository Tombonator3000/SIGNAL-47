#pragma once

#include "CoreMinimal.h"
#include "S47Gaze.h"

class US47Main;
struct FS47DirectorMark;

// ANCHOR-FARM-20261203 (Docs/Design/World/NattForNatt/PLAN.md, item 2; ANKERPUNKTER.md 2.1 and 3.2). An anchor is a Stage (where the
// thing appears) and a Seat (where the player should stand to see it), with a cap (one act a night), a rest after use (two nights) and
// a longest wait. The first two, both at the Alderete place:
//
//   farm:mesa_light  the lights over the farm (the director's farm_lights act, through its own gates and the LoudSlots claim it already
//                    makes) stand low in front of the mesa while the player is on the Seat: re-placed about once a second on the line
//                    from the player towards the Stage, always MesaKeepM off, so they never come nearer and cannot be reached. They
//                    wait up to MesaWaitS for the player's gaze (S47Gaze); seen (1 s within 15 degrees), they hang MesaShowS more, then
//                    go straight up as the act always ended. Not seen within the wait, they go up all the same. One gaze line each.
//   farm:lamp_edge   the Pale One of a site visit at the farm (FS47FarmSite, kind 1; the visit's own gates, so never earlier than they
//                    allow: near contact rare before 22:00 and before night 5) first stands at the edge of the lamp's light, LampEdgeM
//                    from the player (or on its Stage): it only closes in, and only turns its head toward the player, while the player
//                    is NOT looking (S47Gaze, 35 degrees, clear line); looked at, it is still, its head too. After LampWaitS (and only
//                    in a moment the player is not looking) the visit goes on as it always did. One gaze line each.
// The anchor changes where and how an act plays, never when: it only takes an act the existing gates already started.
//
// Where they are: director marks (S47DirectorMarks.h, marks.json) whose note is the anchor's id (a "place" mark: the Stage, at its
// crosshair point, else its camera; a "view" mark: the Seat, at its camera). Without such marks, the fallback, from the farm's geometry in
// the code (S47EventPlaces.cpp, road-local metres): the Seat is the farm yard (the house front, 98, 213) with a radius that takes in the
// yard and the pasture (FarmSeatM); the mesa light's Stage is the flat-top rock (saucer_rock, -760, 2240), the mesa the yard looks at to
// the south-south-west; the lamp edge has no fixed Stage (LampEdgeM toward the player from where its body came out).
//
// Cap and rest live in memory for the game being played (by its seed): a Continue may give an anchor once more. Nothing is saved.
// s47.anchor.Farm (1): as above. 0: farm_lights and the farm visit's Pale One exactly as before.
namespace S47FarmAnchors
{
	SIGNAL47_API bool On(); // s47.anchor.Farm

	enum class EAnchor : uint8 { MesaLight, LampEdge, Num };
	SIGNAL47_API const TCHAR* IdOf(EAnchor A); // "farm:mesa_light", "farm:lamp_edge"

	// ---- the numbers ----
	inline constexpr double FarmSeatX = 98, FarmSeatZ = 213, FarmSeatM = 260;  // road-local: the yard, out over the pasture
	inline constexpr double MesaX = -760, MesaZ = 2240;                        // road-local: the flat-top rock (saucer_rock)
	inline constexpr double MesaKeepM = 320, MesaUpM = 30;                     // how far off the lights keep, how high over the player's ground
	inline constexpr double MesaEveryS = 1, MesaGlideMps = 45;                 // re-placed once a second, glided to there
	inline constexpr double MesaWaitS = 20, MesaShowS = 4;                     // the longest wait for the gaze; held after being seen
	inline constexpr double LampEdgeM = 16, LampWaitS = 40, LampCloseMps = 1.2; // the lamp's edge; how long it stands there; its pace closing in
	inline constexpr double LampHeadRate = 1.4;                                // radians a second its head turns, unwatched
	inline constexpr int32 RestNights = 2;                                     // after a night it was used, two nights without

	// ---- one anchor, as placed ----
	struct FAnchor
	{
		EAnchor Kind = EAnchor::MesaLight;
		bool bStage = false, bSeat = false, bFromMarks = false;
		double StageX = 0, StageZ = 0, StageUp = 0; // road-local, metres over the ground
		double SeatX = 0, SeatZ = 0, SeatM = 0;     // road-local, and the radius of the Seat
	};
	// From marks first (the note is the id), else the fallback above. Pure.
	SIGNAL47_API FAnchor Resolve(EAnchor A, TArrayView<const FS47DirectorMark> Marks);
	// The same from the marks file the director camera keeps (S47DirectorMarks::Known).
	SIGNAL47_API FAnchor Get(EAnchor A);
	SIGNAL47_API bool OnSeat(const FAnchor& A, double RoadX, double RoadZ);

	// ---- cap and rest ----
	// Free on Night when it was last used on LastNight (0: never): never twice a night, and RestNights between.
	inline bool FreeOn(int32 Night, int32 LastNight) { return LastNight <= 0 || Night - LastNight > RestNights; }
	SIGNAL47_API bool Free(EAnchor A, int32 Seed, int32 Night);
	SIGNAL47_API void Use(EAnchor A, int32 Seed, int32 Night);

	// ---- farm:mesa_light ----
	// Where the lights stand: MesaKeepM from the player toward the Stage (the scene's terms, x and z flat, y up), UpM over the player's
	// ground. Pure.
	SIGNAL47_API FVector MesaStage(const FVector& PlayerFeet, const FVector& StageScene, double KeepM, double UpM);
	// The act's own clock: waits for the gaze (or MesaWaitS), then MesaShowS seen; Rise true once it is time to go up.
	struct SIGNAL47_API FMesaAct
	{
		bool bOn = false, bRise = false;
		double Wait = 0, Shown = -1, Every = 0;
		void Begin() { bOn = true; bRise = false; Wait = 0; Shown = -1; Every = 0; }
		// Dt, and the gaze's seconds so far within 15 degrees (S47Gaze::FWatcher::Secs). True the frame it should go up.
		bool Step(double Dt, double SeenSecs);
	};
	// The director's farm_lights, once a frame while they are in the scene and not going up (S47FreeformDirector.cpp). Engages the anchor
	// when it may (on, the place in the farm's region, the player on the Seat, free tonight), keeps the lights' Anchor where it stands
	// and, when the act should play out, sets FleeAge to 0 (they go up as they always went). Age is held under AgeCap while it waits.
	// True while the anchor holds the lights (the director then skips its own "come near and they go" check).
	SIGNAL47_API bool StepMesaLight(US47Main* M, double Dt, int32 Incident, const FString& LightPlace, FVector& Anchor, double& FleeAge, double& Age, double AgeCap);
	// True when the act that just ended went up under the anchor (the record says "while I watched", not "as I came near").
	SIGNAL47_API bool MesaPlayedOut(int32 Incident);

	// ---- farm:lamp_edge ----
	struct FLampIn
	{
		bool bWatched = false;   // the player looks at it now (S47Gaze, GlanceDeg, clear)
		double ToGoal = 0;       // metres to where it should stand: LampEdgeM short of the player, or its Stage
		double Legs = 0;         // what its legs would do now (its chase)
	};
	struct FLampDo
	{
		double Speed = 0;        // its pace now: never toward the player while watched
		bool bHeadFollows = false; // its head turns toward the player (only while not watched)
		bool bBodyTurns = false;   // its body may turn to where it goes (only while it moves)
	};
	SIGNAL47_API FLampDo LampStep(const FLampIn& In);

	// Lines "ok/FAIL farm anchors: ..." (marks and fallback, cap and rest, the mesa light's distance and wait, the lamp edge's rules).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
