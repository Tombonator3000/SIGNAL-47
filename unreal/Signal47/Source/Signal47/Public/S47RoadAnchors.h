#pragma once

#include "CoreMinimal.h"
#include "S47Gaze.h"

class US47Main;
struct FS47DirectorMark;

// ANCHOR-ROAD-20261203 (Docs/Design/World/NattForNatt/ANKERPUNKTER.md 2.1-2.4 and 3.3; NETTENE.md nights 6, 7, 10, 24, 25, 28, 29). The
// road's six anchors beside the farm's (S47FarmAnchors.h) and the station's (S47SaroAnchors.h), as data: id, type, Seat, Stage, the
// distance it is seen at, the night it opens, its rest, its longest wait, its way out, its cover and the nights of NETTENE that use it.
// Road anchors are seen from the truck: the Seat is a stretch of the highway (road-local metres: x across, |x| under HwyHalfM as
// FS47Happenings::OnHighway; z along it, south), the gaze is the driver's view (the walker's camera, which sits in the cab while driving:
// FS47Cam::Of, AS47Walker::EyeUE/ForwardUE). Director marks (marks.json) whose note begins with the anchor's id move it, as the farm's
// and the station's: a "place" mark its Stage (the crosshair's point, else the camera, road-local), a "view" mark its Seat's middle.
//
// Wired in play (the act's own gates, rhythm, LoudSlots and NightTally unchanged; the anchor changes where and how, never when or how
// often; never nearer than the act already comes):
//   road:county_bend  the road glimpse (FS47Happenings, road_glimpse; night 7's spine row): when it starts (its own gates) with the
//                     truck on the approach to the bend where the county road leaves the highway (road:turnoff) and the bend ahead
//                     farther than the crossing's own distance (the seed's 60-120 m) but reachable within WaitS at the truck's speed
//                     (and BendFarM), the crossing is put at the bend: its body stays out of sight and its clock still until the truck
//                     is the crossing's own distance off, then it crosses as it always did. If it stood still on the crown (bLooks), it
//                     keeps that stop until the driver has seen it (1 s within 15 degrees, S47Gaze) or BendStandMaxS; the truck comes on
//                     regardless, and it is gone within 45 m as ever (S47RoadGlimpse::GoneWithinM). Not when forced (F10), at the cattle
//                     guard's own crossing (its place is its own) or pacing. Off the highway or out of the cab it keeps waiting, hidden;
//                     the truck turned or past the bend, or WaitS over: the crossing is put back AheadM ahead of the truck (or the player)
//                     where it is now, by its heading now, and plays as it always did. Its thought and its record's clock are the moment
//                     it shows, not its start. One gaze line, counted only while it is shown and lit as the act's own "seen" asks
//                     (FS47Happenings::SeenLit).
//   road:rearview     the woman by the road, passed (FS47Happenings, hitchhiker, stage 4: "in the mirror a moment, and then not"): from
//                     night 8, with the Jeep's mirrors live (S47Mirrors; none on another vehicle or with Settings > Vehicle mirrors off),
//                     she stays on the shoulder behind, turned to the truck, while she is in the mirrors' field (MirrorConeDeg off the
//                     truck's back, MirrorNearM to the anchor's SeeMax), until the driver has looked at her in a mirror (the view within
//                     15 degrees of a mirror's glass for 1 s, the line from the tailgate to her clear) or straight at her, then
//                     MirrorShowS more, then she is gone as she always was. At most WaitS; the truck stopped near her, out of the cab,
//                     or off the highway: gone at once. One gaze line.
//   road:start_mirror N-42 (RANKING-5; NETTENE night 10, «the price»: the anchor farm:truck_mirror the plan named, never in the code):
//                     from night 10, after 22:00, on a night the player has been near (a figure's gaze line seen or glimpsed within
//                     StartNearGazeM, or S47OneNear's band 3, close), the first time the engine starts after that (the rising edge of
//                     the cab's bEngine at the wheel: getting in, which starts it, or the key, US47World::CabIgnition) the Pale One stands
//                     StartBackMinM to StartBackMaxM behind the truck (by the game's seed), turned to it, in the mirrors' cone, lit only
//                     by the tail lights' red glow (a light on lighting channel 1, which only its body takes). Only in the mirror: gone the
//                     first frame the view turns within StartTurnDeg of it (turning round), the truck StartGoneM from where it started,
//                     out of the cab, after MirrorShowS once seen in a mirror and the view off the glass, or after the row's WaitS. No text,
//                     no sound but the engine. Once a game (by the seed); never looked at in a mirror at all, it is given back (events
//                     wait for the player). Not with the mirrors off or another vehicle, the truck in trouble, the week's case holding the
//                     ground, being taken, another anchor's act up (the road's, the station's,
//                     the town's, the farm's mesa light, S47AnchorActs), a happening (FS47Happenings::EventOn) or an encounter
//                     (S47AlienInPlay::Live) under way, anything real near (S47OneNear band faint or more: never two Pale Ones), or
//                     the night's loud book saying no (S47LoudSlots::May, ESys::Glimpse, key road:start_mirror; Took when it stands).
//                     While it stands its body is on lighting channel 1 alone (channel 0 back when it goes). One gaze line ("figure"); stands for the camera while shown.
//                     s47.road.MirrorStart (1; and s47.anchor.Road): 0 gives nothing of it (exactly as before).
// The other four are data here; ANCHOR-ACTS-20261204 gives each its own act on its nights (S47AnchorActs.h).
// Cap and rest live in memory for the game being played (by its seed), as the farm's: a Continue may give an anchor once more.
// s47.anchor.Road (1): as above. 0: the road glimpse and the woman by the road exactly as before.
namespace S47RoadAnchors
{
	SIGNAL47_API bool On(); // s47.anchor.Road (and not held off by a test)
	// Tests written for the acts as they were hold the road's anchors off while they run (S47CattleGuardTest).
	SIGNAL47_API void TestOff(bool bOff);

	enum class EAnchor : uint8 { CountyBend, WindmillView, Wagon23, MesaNotch, CairnRise, Rearview, StartMirror, Num };
	enum class EType : uint8 { Roadside, Horizon, Mirror };
	SIGNAL47_API const TCHAR* TypeName(EType T);

	inline constexpr double HwyHalfM = 9;      // the highway, across (FS47Happenings::OnHighway)
	inline constexpr double MarkSeatM = 150;   // a Seat a mark has placed: this far along the highway each way

	// ---- the list (ANKERPUNKTER 3.3) ----
	struct FDef
	{
		EAnchor Kind;
		const TCHAR* Id;
		EType Type;
		double SeatX, SeatZ, SeatM;     // road-local: the stretch's middle, and how far along the highway each way it reaches
		double StageX, StageUp, StageZ; // road-local, Up over the ground; a mirror's: in the truck's frame (StageZ metres behind it)
		double SeeMin, SeeMax;          // from the Seat to the Stage (the mirror's: from the truck)
		int32 FromNight;                // the week rule (ANKERPUNKTER 2.4)
		double NotBeforeHour;           // and not before this hour of the night (0: any)
		int32 RestNights;
		double WaitS;                   // the longest it waits
		const TCHAR* Exit;
		const TCHAR* Cover;
		const TCHAR* Nights;            // who uses it (NETTENE)
		bool bWired;
	};
	SIGNAL47_API TArrayView<const FDef> All();
	SIGNAL47_API const FDef& Def(EAnchor A);
	SIGNAL47_API const FDef* Find(const FString& Id);

	struct FAnchor
	{
		EAnchor Kind = EAnchor::CountyBend;
		bool bFromMarks = false;
		double SeatX = 0, SeatZ = 0, SeatM = 0;
		double StageX = 0, StageUp = 0, StageZ = 0;
	};
	// From marks first (the note begins with the id; the last of each kind wins), else the list. A mirror's Stage is never a mark's. Pure.
	SIGNAL47_API FAnchor Resolve(EAnchor A, TArrayView<const FS47DirectorMark> Marks);
	SIGNAL47_API const FAnchor& Get(EAnchor A); // from the marks file, read once a session
	SIGNAL47_API bool OnSeat(const FAnchor& A, double RoadX, double RoadZ);

	// ---- rules ----
	SIGNAL47_API bool OpenOn(const FDef& D, int32 Night, double HourOfDay); // as S47SaroAnchors::OpenOn
	inline bool FreeOn(int32 Night, int32 LastNight, int32 Rest) { return LastNight <= 0 || Night - LastNight > Rest; }
	SIGNAL47_API bool Free(EAnchor A, int32 Seed, int32 Night);
	SIGNAL47_API void Use(EAnchor A, int32 Seed, int32 Night);

	// ---- road:county_bend ----
	inline constexpr double BendFarM = 600;     // the bend no farther ahead than this when the crossing is put there
	inline constexpr double BendStandMaxS = 4;  // its stop on the crown held for the gaze at most this
	// The bend fits a crossing planned AheadM ahead of a truck at TruckZ going Dir (+1 south, -1 north) at Speed: the bend ahead, at
	// least AheadM, and reached within WaitS (at no less than 8 m/s) and BendFarM. OutAway: how far ahead it is. Pure.
	SIGNAL47_API bool BendFits(double TruckZ, double Dir, double Speed, double AheadM, double StageZ, double WaitS, double& OutAway);
	// At the glimpse's start (its own gates passed; Serial the happening's): true when the bend takes it, OutStageZ where it crosses.
	// bOwnPlace: a crossing with its own place (the cattle guard's) or pacing the truck: never taken.
	SIGNAL47_API bool BeginGlimpse(US47Main* M, int32 Serial, double TruckX, double TruckZ, double Dir, double Speed, double AheadM, bool bForced, bool bOwnPlace, double& OutStageZ);
	struct FGlimpseDo
	{
		bool bHold = false; // its clock does not run this frame
		bool bHide = false; // its body is not shown (on the approach)
		bool bBack = false; // given up before it crossed: put it back AheadM ahead of the truck (or the player) now, by its heading now
		bool bShows = false; // this frame it begins to show (it crosses at the bend, or was put back): its thought, its clock
	};
	// Once a frame while the glimpse runs (after its clock has moved): bOnHwy and TruckZ as OnHighway says (at the wheel), DirNow the
	// truck's way along the highway now (+1 south, -1 north), bStanding: in its stop on the crown now.
	SIGNAL47_API FGlimpseDo StepGlimpse(US47Main* M, double Dt, int32 Serial, bool bOnHwy, double TruckZ, double DirNow, bool bStanding);
	// After its body is posed, once a frame while it crosses: bShown (its place here and its body shown this frame), AtScene its feet,
	// Head its height, bLit: the act's own light rule says it can be seen now (SeenLit). The gaze and the photograph's stand only then.
	SIGNAL47_API void WatchGlimpse(US47Main* M, double Dt, int32 Serial, bool bShown, const FVector& AtScene, double Head, bool bLit);
	// Held at the bend, not yet shown (StartEvent then keeps its thought for bShows).
	SIGNAL47_API bool GlimpseWaiting(int32 Serial);
	// The bend takes this crossing now (approach or crossing): the caller asks the light rule every frame for the gaze.
	SIGNAL47_API bool GlimpseWatching(int32 Serial);
	// Its crossing is over (seen or not): the gaze line.
	SIGNAL47_API void EndGlimpse(int32 Serial);
	// Any end of an act (FS47HappeningsEndEvent, DevClear: empty Id closes both): the bend's or the mirror's hold dropped, its line written.
	SIGNAL47_API void CloseAct(const FString& Id);

	// ---- road:rearview ----
	inline constexpr double MirrorHoldAge = 1.0; // her stage-4 clock held here: turned to the truck, shown (she turns at .4 s, is gone at 1.3 s)
	inline constexpr double MirrorNearM = 12, MirrorConeDeg = 22, MirrorShowS = 1.5;
	// The Jeep's mirrors, truck-local (S47Mirrors.cpp's table: x right, y up, +z behind): left, right, the inside one; and a point out
	// past the tailgate the line to what is behind is traced from (the Jeep's own body is not in the inside mirror).
	SIGNAL47_API TArrayView<const FVector> MirrorGlass();
	inline const FVector TailOut = FVector(0, 1.4, 4.2); // (assumed a metre or so past the tailgate: the mirror table gives no length)
	// Pure: Her within ConeDeg of the truck's back (BackFlat, flat) seen from From, and MinM to MaxM off.
	SIGNAL47_API bool InMirror(const FVector& BackFlat, const FVector& From, const FVector& Her, double ConeDeg, double MinM, double MaxM);
	// Once a frame in her stage 4 (passed): true while she is held (the caller keeps her clock at MirrorHoldAge, shown). Serial the
	// happening's; bHere: her place is in this area; HerScene: her feet.
	SIGNAL47_API bool StepRearview(US47Main* M, double Dt, int32 Serial, bool bForced, bool bHere, const FVector& HerScene);

	// ---- road:start_mirror (N-42) ----
	inline constexpr double StartBackMinM = 6, StartBackMaxM = 9, StartTooNearM = 4.5; // behind the truck (from the inside mirror)
	inline constexpr double StartNearGazeM = 40;  // a figure's gaze line this near (seen or glimpsed) makes the night a near one
	inline constexpr double StartTurnDeg = 60;    // the view this near the body straight on: turned round, it is gone
	inline constexpr double StartGoneM = 15;      // the truck moved this far from where the engine started: gone
	SIGNAL47_API bool StartMirrorOn(); // s47.road.MirrorStart and s47.anchor.Road (and not held off by a test)
	// Pure: due at an engine start on Night at HourOfDay (00-08 is the night's end), bNear tonight, LastNight its use in this game (0 never).
	SIGNAL47_API bool StartMirrorDue(int32 Night, double HourOfDay, bool bNear, int32 LastNight);
	// Pure: a gaze line that makes the night near (Kind "figure", seen or glimpsed, within StartNearGazeM, on Night).
	SIGNAL47_API bool NearRecord(const S47Gaze::FRecord& R, int32 Night);
	// Pure: how far behind the truck and how far to one side (truck-local metres) it stands, by the game's seed.
	SIGNAL47_API void StartMirrorSpot(int32 Seed, double& OutBack, double& OutSide);
	// Once a frame in Freeform (S47AnchorActs::StepFrame): the engine's start watched, the body held and let go.
	SIGNAL47_API void StepStartMirror(US47Main* M, double Dt);
	// Freeform stops (FS47FreeformSession::Stop: the game ends or goes back to the menu): the body and its light put away, its line written.
	SIGNAL47_API void StopStartMirror(const TCHAR* Why = nullptr);
	// F10: the next engine start brings it whatever the night, the hour, the nearness or the cap say (the mirror, the truck and the rest
	// still as above). False and why when it cannot be armed.
	SIGNAL47_API bool DevStartMirror(US47Main* M, FString& OutWhy);
	// Lines "ok/FAIL start mirror: ..." (the week rule, nearness, once a game, the spot in the mirrors' cone, the switch).
	SIGNAL47_API bool StartMirrorSelfTest(TArray<FString>& Lines);

	// Session start and Continue (FS47FreeformDirector::Begin): what is held dropped (its line written), the marks read again.
	SIGNAL47_API void ResetSession();
	SIGNAL47_API const TCHAR* HoldingNow(); // the id holding an act now, or nullptr

	// Lines "ok/FAIL road anchors: ..." (the list, marks, the week rule, cap and rest, the bend's fit, the mirror's field).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
