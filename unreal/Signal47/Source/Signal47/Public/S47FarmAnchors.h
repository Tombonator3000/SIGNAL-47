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
//                    from the player towards the Stage, always MesaKeepM off, so they never come nearer and cannot be reached. Once
//                    they have arrived there (snapped there when they were more than MesaSnapM off) they wait up to MesaWaitS for the
//                    player's gaze (S47Gaze); seen (1 s within 15 degrees), they hang MesaShowS more, then go straight up as the act
//                    always ended. Not seen within the wait, they go up all the same (and the record stays the old one). One gaze line.
//   farm:lamp_edge   the Pale One of a site visit at the farm (FS47FarmSite, kind 1; the visit's own gates, so never earlier than they
//                    allow: near contact rare before 22:00 and before night 5) is put, as its body comes out, at the edge of the lamp's
//                    light: LampEdgeM from the player on the line to where it came out (or on its marked Stage, unless that is in view
//                    now). There it stands still for LampWaitS, watched or not; only its head turns, and only while the player is NOT
//                    looking (S47Gaze, 35 degrees, clear line), and only toward what it perceives (its chase's goal, its owner's
//                    reading: never the player's true place). Then, in a moment it is not looked at, the visit goes on with its own pace
//                    untouched, the head blending back over LampHeadBlendS. Chosen at the visit's start; dropped, not begun mid-chase,
//                    when the body has been out more than LampLateS or the stillness rule's break is on. One gaze line each.
// The anchor changes where and how an act plays, never when: it only takes an act the existing gates already started.
//
// Where they are: director marks (S47DirectorMarks.h, marks.json) whose note is the anchor's id (a "place" mark: the Stage, at its
// crosshair point, else its camera; a "view" mark: the Seat, at its camera). Without such marks, the fallback, from the farm's geometry in
// the code (S47EventPlaces.cpp, road-local metres): the Seat is the farm yard (the house front, 98, 213) with a radius that takes in the
// yard and the pasture (FarmSeatM); the mesa light's Stage gives only the direction: toward the mesa face over the arroyo below the old mine
// (land:wash_mine, -650, 1650), south-west of the yard; the lamp edge has no fixed Stage (LampEdgeM from the player toward its body).
//
// Cap and rest live in memory for the game being played (by its seed): a Continue may give an anchor once more. Nothing is saved.
// The mesa light's act is kept by incident, seed and night, and dropped (its gaze line written) at session start and Continue
// (ResetSession, from FS47FreeformDirector::Begin) and when the director's act finishes (EndMesaLight).
// s47.anchor.Farm (1): as above. 0: farm_lights and the farm visit's Pale One exactly as before.
namespace S47FarmAnchors
{
	SIGNAL47_API bool On(); // s47.anchor.Farm

	enum class EAnchor : uint8 { MesaLight, LampEdge, Num };
	SIGNAL47_API const TCHAR* IdOf(EAnchor A); // "farm:mesa_light", "farm:lamp_edge"

	// ---- the numbers ----
	inline constexpr double FarmSeatX = 98, FarmSeatZ = 213, FarmSeatM = 260;  // road-local: the yard, out over the pasture
	inline constexpr double MesaX = -650, MesaZ = 1650;                        // road-local: toward the mesa face (land:wash_mine)
	inline constexpr double MesaKeepM = 320, MesaUpM = 30;                     // how far off the lights keep, how high over the player's ground
	inline constexpr double MesaEveryS = 1, MesaGlideMps = 45;                 // re-placed once a second, glided to there
	inline constexpr double MesaWaitS = 20, MesaShowS = 4;                     // the longest wait for the gaze (from arriving); held after being seen
	inline constexpr double MesaSnapM = 300, MesaArriveM = 2;                  // further off than this on engaging: put there at once; arrived within
	inline constexpr double LampEdgeM = 16, LampWaitS = 40, LampLateS = 3;     // the lamp's edge; how long it stands there; too late to begin
	inline constexpr double LampHeadRate = 1.4, LampHeadBlendS = .5;           // radians a second its head turns, unwatched; the blend back after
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
	// Free on Night when it was last used on LastNight (0: never): never twice a night, and RestNights between (earlier-night reload treats LastNight as stale).
	inline bool FreeOn(int32 Night, int32 LastNight) { return LastNight <= 0 || Night < LastNight || Night - LastNight > RestNights; }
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
	// ANCHOR-YARD-20261203: the mesa light's anchor as last read (cached until ResetSession), for callers asked every tick.
	SIGNAL47_API const FAnchor& MesaCached();
	// Where the lights hold for the player now (StepMesaLight's own target: MesaKeepM toward the Stage, its StageUp over the player's
	// ground), in the scene's terms. False without a player or a world.
	SIGNAL47_API bool MesaHoldTarget(US47Main* M, FVector& Out);
	// ANCHOR-FIX5-20261203 (run 4: the hold point was StageUp over the player's feet, inside the rising ground toward the mesa): StageUp
	// over the ground at the hold point, never under StageUp over the player's eye. Pure.
	SIGNAL47_API double MesaHoldY(double GroundY, double EyeY, double UpM);
	// The act of this incident came from the yard's own draw (PickLightPlace on the Seat): engaging, its lights are put on the hold point
	// whatever the distance (never seen gliding out from the yard).
	SIGNAL47_API void MesaFromYard(int32 Incident);
	// True when the act went up under the anchor after it was seen (the record says "while I watched"); a timeout keeps the old record.
	SIGNAL47_API bool MesaSeenOut(int32 Incident);
	// The director's act is over (Finish): the mesa act's gaze line, if it is still open. Its state stays for MesaSeenOut until the next.
	SIGNAL47_API void EndMesaLight();
	// N-42: the mesa light's act open now (its gaze line not yet written): its id, else nullptr (S47RoadAnchors' start mirror waits).
	SIGNAL47_API const TCHAR* HoldingNow();
	// Session start and Continue (FS47FreeformDirector::Begin): the mesa act dropped (its line written), the anchors' places read again.
	SIGNAL47_API void ResetSession();

	// ---- indoors (ANCHOR-FIX4-20261203: anchor shots run 3 stood the player in the farmhouse and the mesa light was "seen" through it) ----
	// Feet (the scene's terms) within the farmhouse's walls (V2's house box, else the old house's, S47FarmHouse::Inside; the SARO area
	// only), or with a roof over them: a visible part within 9 m straight up from the eye (as FS47Taken::Indoors), by triangles or by simple shapes (the
	// farmhouse's UCX walls and slabs have no triangles; FS47Taken::Indoors traces only triangles). Outdoor anchors neither engage nor
	// count the gaze then.
	SIGNAL47_API bool IndoorsAt(US47Main* M, const FVector& FeetScene);
	SIGNAL47_API bool PlayerIndoors(US47Main* M);
	// ---- farm:lamp_edge ----
	// Where it is put: LampEdgeM from the player on the line to where its body came out (flat), on that ground height. Pure.
	SIGNAL47_API FVector LampEdgeSpot(const FVector& PlayerFeet, const FVector& BodyAt, double EdgeM);
	// ANCHOR-FIX2-20261203 (the playtest's pictures: at 16 m it was a dark shape past the pool, not at the edge of the lamp's light). Where
	// the pool really ends: the distance at which the lamp's axis light (Cd / d^2) falls to LampPoolLux, clamped to LampPoolMinM..MaxM
	// (the two-cell flashlight: about 10 m; the six-volt lamp: about 14 m); LampPoolFallbackM when the lamp is off or unknown. The body
	// is put at that distance out of view (LampOffViewDir below), its body turned LampBodyOffDeg off facing the player (the head, turning
	// toward what it perceives while unwatched, then reads). LampPoolSideM: what LampPoolSpot may shift across (0 in play now).
	inline constexpr double LampPoolLux = 5.2, LampPoolMinM = 8, LampPoolMaxM = 14, LampPoolFallbackM = 10, LampPoolSideM = 1.1, LampBodyOffDeg = 80;
	SIGNAL47_API double LampPoolEdgeM(double Cd); // pure
	// EdgeM along AimFlat (x, z; need not be unit) from the player's feet, SideM across it (positive: to the aim's right, x/z turned a
	// quarter), at GroundY. Pure.
	SIGNAL47_API FVector LampPoolSpot(const FVector& PlayerFeet, const FVector& AimFlat, double EdgeM, double SideM, double GroundY);
	// The player's lamp now: the pool's edge distance (LampPoolEdgeM, or the fallback when it is off), and its aim (three-space; the view
	// when the lamp has no light). bLit: the lamp is on.
	SIGNAL47_API double LampEdgeNow(US47Main* M, FVector& OutAim, bool& bLit);
	// The body's yaw (atan2 of z, x, as FS47FarmSite) LampBodyOffDeg off facing PlayerFeet, to Sign's side. Pure.
	SIGNAL47_API double LampBodyYaw(const FVector& BodyAt, const FVector& PlayerFeet, double Sign);
	// ANCHOR-FIX2-20261203 (no pop in sight): the spot is LampOffViewDeg off the view (flat), on the side it came out on, and is taken only
	// on a frame it lies more than LampHiddenDeg off the view (S47Gaze's 35-degree glance and a margin for the screen's own width).
	inline constexpr double LampOffViewDeg = 70, LampHiddenDeg = 55;
	// ViewFlat (x, z) turned Deg toward Sign's side (positive: toward the view's right, x/z turned a quarter), flat and unit. Pure.
	SIGNAL47_API FVector LampOffViewDir(const FVector& ViewFlat, double Sign, double Deg);
	struct FLampIn
	{
		bool bWatched = false;   // the player looks at it now (S47Gaze, GlanceDeg, clear)
		bool bPerceives = false; // it sees or hears the player (or what it heard): something for its head to turn to
	};
	struct FLampDo
	{
		double Speed = 0;          // always 0: it stands
		bool bHeadFollows = false; // its head turns toward what it perceives (only while not watched)
	};
	SIGNAL47_API FLampDo LampStep(const FLampIn& In);

	// Lines "ok/FAIL farm anchors: ..." (marks and fallback, cap and rest, the mesa light's distance and wait, the lamp edge's rules).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
