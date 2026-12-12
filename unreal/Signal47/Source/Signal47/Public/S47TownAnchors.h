#pragma once

#include "CoreMinimal.h"
#include "S47Gaze.h"
#include "S47Json.h"

class US47Main;
class FS47FreeformSession;
struct FS47DirectorMark;

// ANCHOR-TOWN-20261204 (Docs/Design/World/NattForNatt/PLAN.md item 8, the last part; ANKERPUNKTER.md 2.1-2.4 and 3.4; NETTENE.md nights 11,
// 12, 17, 18, 21, 22, 24 and 29). Caliche's six anchors beside the farm's (S47FarmAnchors.h), the station's (S47SaroAnchors.h) and the
// road's (S47RoadAnchors.h), as data: id, type, Seat (where the player must be to see it), Stage (where it shows), the distance it is seen
// at, the nights it plays on, its hours, its rest after use, its longest wait for the gaze, its way out and its cover.
// Positions are road-local metres (x east, z south: S47OpenLand; the town is shown in the "road" and "diner" areas, x + 8000; the motel in
// SARO's, x - 24, z + 300), taken from the town's own geometry in the code: the event places (S47EventPlaces.cpp: the diner, the gas
// station, the church, the Plaza cinema), the gas station's frame (S47FabFactory.cpp, its origin 7983.34, 2064.91; the shop's front x 7983.5),
// the diner's plan (S47MesaDinerV2.h: the root 7979.95, 1999.95, the front windows at plan x 1.30-7.40, sill .90, head 2.35), the church's
// own metres (S47WeekCaseChurch.h: the front door at 21, 2095.5, the back door 15 m east of it; the bell under the gable 5.65 m up, its
// Toll), and the motel's walk (S47MotelV2RouteTest.cpp: room 6's door at SARO's -43.15, 705; the walk x -41.9). Director marks (marks.json)
// whose note begins with the anchor's id move them, as the others': a "place" mark its Stage, a "view" mark its Seat.
//
// None of NETTENE's town acts existed in the code, so each anchor brings its own small act, a placeholder made in code from engine shapes
// (FS47Group, as S47Figures; Tom 3 Dec: procedural placeholders) and the game's own lamps and sounds; no asset is new. Every act:
//   waits for the player (Tom 26 Nov): it begins only with the player on its Seat (indoors or out as the Seat is), on one of its nights,
//   in its hours, free of its rest, and with the night's loud book saying yes (S47LoudSlots::May, ESys::Glimpse, its own key the id: the
//   cost S47NightBudget::CostOf reads from this list; the night shape's Peak begins when the player reaches the Seat, S47NightShape.cpp);
//   shows only on a frame its Stage is out of the view (HiddenDeg off, or no clear line), so nothing pops in where the player looks, and is
//   counted then (S47LoudSlots::Took); waits up to WaitS for the gaze (S47Gaze: 1 s within 15 degrees, clear); seen, ShowS more; then
//   goes as its kind goes (GoS); leaving the Seat by more than LeaveM ends it. One gaze line ("S47: gaze <id> seen|glimpsed|missed"),
//   and it stands for the camera (S47PhotoGaze::Stands) while shown. Logged "S47: anchor <id>: ...".
//   Near contact stays as Tom ruled: nothing of a body before 22:00 or before night 5 (OpenOn; the figures' hours start at 22), and no
//   body ever nearer the Seat than its SeeMin; no touch, no chase, no taking; nothing counted as met.
//
//   town:gas_forecourt  night 17 (and 18, 21), 22:00-02:00: a small dark craft hangs low over the gas station's pump canopy (the game's own
//                       procedural body, S47CraftBody, 9 m, its dim lamps and underside glow; without s47.craft.Bodies a small dark body
//                       of shapes with four dim lamps), seen from the diner's lot across the street; seen, it hangs ShowS more and goes
//                       straight up and out.
//   town:diner_window   night 17, 22:00-02:00, the player inside the diner by the front windows (the booths): a cold light holds 11 m out
//                       on the lot at the Seat's eye height through the glass, a small dark body with dim cold lamps and one dim lamp under it
//                       (no bloom); seen, it slides on
//                       south toward the gas station and up.
//   town:church_side_door nights 11 and 12, 22:00-03:00, the player in the nave's aisle by the altar: the tall one stands in the front
//                       door's arch behind them (the back door is behind the altar screen, not seen from the nave), black against the
//                       arch lit low and warm behind it, facing the player, still; seen a moment, it is gone the first frame the player
//                       looks away (or after GoS). The way out is the sacristy's back door. Not while the week-two case holds the church.
//   town:church_tower   night 11, 23:00-02:00, the player on the street before the church: the bell under the gable, three uneven strokes
//                       (the case's own Toll: metalTap pitched down), again every BellEveryS while it waits, and a small dark shape (1.8 m)
//                       sits in the opening under the gable, just in front of the bell, backlit cold; seen, it drops out of sight. Not
//                       while the week-two case holds the church.
//   town:plaza_marquee  nights 22, 24 and 29, 22:00-04:00, the player on Main Street before the Plaza: three small dark bodies with a few dim
//                       lamps each go round the cinema
//                       in a slow arc at the edge of its marquee's light, behind it, never within RefugeM of the marquee nor of the player
//                       standing in its light; seen, they finish the arc and rise. On night 29 (the cinema is the refuge) the marquee's
//                       own warm light is up from that moment to the night's end, and the lights keep RefugeM off it: nothing comes in.
//   town:room6_window   night 22, 23:00-04:00, the player on the highway before the motel: a shadow too tall for the window glides across
//                       room 6's window (its head out of the frame): from when the player looks that way (or half the wait gone) it
//                       stands over the lit window ShadowStandS, then glides on past its edge; the
//                       room is lit behind it while it stands (US47Motel::SetRoom6Light, its glow raised), then left as it was.
// Room 6's window is found in the world by its own material (world.motel.m.room6Window); else measured by a trace from the eye toward the
// Stage; else the table's point.
//
// Cap and rest: once a night each, then RestNights; by the game's seed, saved with the Director ("townAnchors"), so a Continue does not
// give an anchor twice a night. The act in progress is not saved: after a Continue it may come again that night only if it never showed.
// s47.anchor.Town (1): as above. 0: nothing of this (the town exactly as before).
namespace S47TownAnchors
{
	SIGNAL47_API bool On(); // s47.anchor.Town (and not held off by a test)
	SIGNAL47_API void TestOff(bool bOff);

	enum class EAnchor : uint8 { GasForecourt, DinerWindow, ChurchSideDoor, ChurchTower, PlazaMarquee, Room6Window, Num };
	enum class EType : uint8 { Horizon, Window, Doorway, Sound, LampEdge };
	enum class EAct : uint8 { LightOver, LightSweep, DoorFigure, Bell, MarqueeRound, WindowShadow };
	SIGNAL47_API const TCHAR* TypeName(EType T);
	SIGNAL47_API const TCHAR* ActName(EAct A);

	inline constexpr int32 MaxNights = 4;
	// ---- the list (ANKERPUNKTER 3.4) ----
	struct FDef
	{
		EAnchor Kind;
		const TCHAR* Id;
		EType Type;
		EAct Act;
		double SeatX, SeatZ, SeatM;       // road-local; the Seat's radius
		bool bSeatIndoors;                // the Seat is in a building (else out of doors)
		double StageX, StageUp, StageZ;   // road-local; Up over what is under it there (the ground, a roof, a floor)
		double SeeMin, SeeMax;            // from the Seat to the Stage
		int32 FromNight;                  // the week rule (ANKERPUNKTER 2.4)
		int32 Nights[MaxNights];          // the nights it plays on (NETTENE), 0 ends the list
		double FromHour, UntilHour;       // night hours (00-08 counted 24-32): from, until
		int32 RestNights;                 // nights without after a night it was used
		double WaitS;                     // the longest it waits for the gaze
		double ShowS;                     // held after it was seen
		int32 Cost;                       // its points in the night's budget (S47NightBudget::CostOf)
		bool bFigure;                     // a body: near contact's rule (never before 22:00 nor night 5)
		const TCHAR* Exit;                // the way out from the Seat (never across the Stage)
		const TCHAR* Cover;               // the nearest break of the line of sight
		const TCHAR* NightsText;          // who uses it (NETTENE)
	};
	SIGNAL47_API TArrayView<const FDef> All();
	SIGNAL47_API const FDef& Def(EAnchor A);
	SIGNAL47_API const FDef* Find(const FString& Id);
	// The area the anchor is shown in: room 6's in SARO's ("saro", the motel's court is kept there), the rest in the town's ("road", "diner").
	SIGNAL47_API bool InArea(EAnchor A, const FString& Area);

	// ---- one anchor, as placed ----
	struct FAnchor
	{
		EAnchor Kind = EAnchor::GasForecourt;
		bool bFromMarks = false;
		bool bLiveSeat = false, bLiveStage = false;
		double SeatX = 0, SeatZ = 0, SeatM = 0;
		double StageX = 0, StageUp = 0, StageZ = 0;
	};
	// From marks first (the note begins with the id, the next character not a letter, digit or '_'; the last of each kind wins), else the
	// list. Pure.
	SIGNAL47_API FAnchor Resolve(EAnchor A, TArrayView<const FS47DirectorMark> Marks);
	SIGNAL47_API const FAnchor& Get(EAnchor A); // each live actor overrides its own part of the session marks / definition
	SIGNAL47_API bool OnSeat(const FAnchor& A, double RoadX, double RoadZ);
	inline constexpr double MarkSeatInM = 3, MarkSeatOutM = 10; // a Seat a mark has placed: this radius indoors, out of doors

	// ---- rules (pure) ----
	SIGNAL47_API double NightHourOf(double HourOfDay); // 00-08 as 24-32
	SIGNAL47_API bool ItsNight(const FDef& D, int32 Night);
	// One of its nights (and FromNight), in its hours; a figure never before 22:00 nor night 5.
	SIGNAL47_API bool OpenOn(const FDef& D, int32 Night, double HourOfDay);
	inline bool FreeOn(int32 Night, int32 LastNight, int32 Rest) { return LastNight <= 0 || Night - LastNight > Rest; }
	SIGNAL47_API bool Free(EAnchor A, int32 Seed, int32 Night);
	SIGNAL47_API void Use(EAnchor A, int32 Seed, int32 Night);
	// The cost the night's budget reads (S47NightBudget::CostOf, ESys::Glimpse with the id as its key); false: not a town anchor's key.
	SIGNAL47_API bool CostFor(const FString& What, int32& OutPoints, int32& OutEarliest);

	inline constexpr double HiddenDeg = 55;   // shown only on a frame its Stage is this far off the view (or not in a clear line)
	inline constexpr double LeaveM = 12;      // off the Seat by more than this ends a shown act
	inline constexpr double GoS = 3;          // how long its going takes
	inline constexpr double BellEveryS = 9;   // the bell again while it waits
	inline constexpr int32 BellSets = 3;
	inline constexpr double GlideS = 2.8;     // the shadow across the window
	inline constexpr double ShadowStandS = 3.5; // ROUND3: the shadow stands over the window this long from the look, then glides
	inline constexpr double GlideM = .9;      // from this far one side of the window's middle to as far the other
	inline constexpr double RingM = 26;       // the marquee's lights go round this far from it
	inline constexpr double RingUpM = 14;     // this high over the ground there (over the Plaza's roof)
	inline constexpr double RefugeM = 18;     // never nearer the marquee than this, nor the player in its light
	inline constexpr double RefugeLightM = 10;// the player within this of the marquee is in its light
	inline constexpr double ArcDegPerS = 7;   // how fast the marquee's lights go round
	inline constexpr int32 RefugeNight = 29;

	// The wait (pure): the gaze's seconds within 15 degrees so far; true the frame it should go (seen, then ShowS; or WaitS unseen).
	struct SIGNAL47_API FWait
	{
		bool bOn = false, bDone = false;
		double Wait = 0, Shown = -1;
		void Begin() { bOn = true; bDone = false; Wait = 0; Shown = -1; }
		bool Step(double Dt, double SeenSecs, double WaitS, double ShowS);
	};
	// Where the marquee's lights are (pure): Index of Count, Angle the arc's progress (degrees), round Centre (the marquee) RingM off,
	// on the side away from Away (the Seat), at UpY. The arc runs from AwayDeg - 70 to AwayDeg + 70 behind the marquee.
	SIGNAL47_API FVector RingAt(const FVector& Centre, const FVector& Away, double ArcDeg, int32 Index, int32 Count, double RadiusM, double UpY);
	// True when a point keeps RefugeM off the marquee, and off the player when the player stands in its light. Pure.
	SIGNAL47_API bool KeepsRefuge(const FVector& At, const FVector& Marquee, const FVector& PlayerFeet, double RefugeMetres, double LightMetres);

	// ---- N-17, the witness on night 17 (s47.town.Witness17) ----
	// On night 17, while town:gas_forecourt's act is up, the attendant walks out from his counter and stands at the pumps (S47TownDay
	// gas.pumps), and the light hangs over him (its Stage moved over his spot, lower). Once the player has looked at it WitnessSeenS from
	// the diner's lot and he stands there, it is taken in front of them: the audio's vacuum (US47Audio::Vacuum), the light sinks, the
	// craft's beam (FS47FxUfoLift, the craft's own cone, dust and kick) comes down on him, and he is hidden the frame the beam is full
	// (FS47Townsfolk::Vanish, gone day 17, back on day 19: the week-three case picks the empty post for night 18 by itself, and he is at
	// pump 2 for the spine's beat on night 21); then it goes straight up. Not seen: only the light, as before, and he walks back to his
	// day (Tom 22 Nov: no forced disappearance). Vanish refuses while anyone else in town is gone: then only the light (logged why).
	// No text, no voice. The day after, his counter's line is a note on the door (FS47Townsfolk::WitnessNote). 0: the act as before.
	SIGNAL47_API bool Witness17On();
	enum class EWitness : uint8 { Off, NotTonight, HeGone, OtherGone, NoCase, Ready };
	SIGNAL47_API const TCHAR* WitnessName(EWitness W);
	// Pure: whether the act tonight is the witness (Ready), else why not. BigNight: week three's big night (FS47WeekCasePost's own reading
	// of FS47Happenings); NoCase when gone day 17 and back day 19 would leave the week-three case no night (PlanNight 0: the big night on 18).
	SIGNAL47_API EWitness WitnessFor(bool bOn, EAnchor A, int32 Night, bool bHeGone, bool bOtherGone, int32 BigNight = 0);
	// Week three's big night as FS47WeekCasePost::BigWeekThree reads it (0: none known).
	SIGNAL47_API int32 BigWeekThreeOf(const FS47FreeformSession& F);
	inline constexpr int32 WitnessNight = 17, WitnessBack = 19;
	inline constexpr double WitnessSeenS = 2;      // looked at this long before it takes him
	inline constexpr double WitnessUpM = 10;       // the light this far over the pump canopy (the act's own 16 m is over the canopy)
	inline constexpr double WitnessSinkS = 1.3;    // the light sinks this long; the beam is full and he is gone at its end
	inline constexpr double WitnessSinkM = 5;      // this far down
	inline constexpr double WitnessTakeS = 2.4;    // then the beam is off and it goes straight up
	inline constexpr double WitnessWalkS = 30;     // seen, it waits this much longer than WaitS for him to reach the pumps
	// Pure: the beam's strength over the taking (0 until the sink is half way, up to full at WitnessSinkS - .3, full to WitnessSinkS + .5, 0 at WitnessTakeS).
	SIGNAL47_API double WitnessBeam(double TakeAge);
	// N-49 (s47.town.Witness17Lit, 1; d269 picture 05: dark spheres by a lamp post, nothing lit on the ground): the witness lit for the eye.
	// The craft is the disc (WitnessCraftSeed), WitnessCraftM, its lamps full, a warm light under its belly (WitnessBellyLm); from the moment it
	// shows, its cone (FS47FxUfoLift) stands down onto the pumps at WitnessHoldBeam and a cold, shadowed pool (WitnessPoolLm at the taking, half
	// before) lies round the man under the canopy, WitnessPoolUpM over his feet. 0: the look as before.
	SIGNAL47_API bool Witness17LitOn();
	inline constexpr double WitnessCraftM = 13, WitnessHoldBeam = .5, WitnessPoolUpM = 2.6, WitnessPoolReachM = 9, WitnessPoolLm = 16000, WitnessBellyLm = 6000;
	inline constexpr double WitnessBellyReachM = 6;  // the belly light: a spot straight up at the hull, this short (never down into the canopy or the shop)
	inline constexpr double WitnessLitRiseS = .8;    // lit: the beam goes from its hold to full this fast once the taking begins
	inline constexpr double WitnessPictureS = .85;   // F10's picture this far into the taking (the beam near full, .45 s before he is gone)
	// Pure, lit: the beam's strength (the cone and the pool): WitnessHoldBeam before the taking (TakeAge < 0), up to full by WitnessLitRiseS
	// (never under WitnessBeam), then WitnessBeam's own fall to 0 at WitnessTakeS.
	SIGNAL47_API double WitnessLitBeam(double TakeAge);
	// The craft body's seed for the witness: the first from the night's own that picks the disc (S47CraftBody::Pick).
	SIGNAL47_API uint32 WitnessCraftSeed(uint32 Night);
	// N-49, F10 only ("Witness: the attendant under the light (night 17)"): on night 17 in its hours, the night's own act becomes F10's if it is
	// the witness not yet taking (it shows at once); else whatever is up is ended, the forecourt's use tonight given back, anyone gone brought
	// back (FS47Townsfolk::DevReturnAll), and the next act on the Seat begins whatever the rest and the loud book (not spent). The night's own
	// act stays once a night. False with why.
	SIGNAL47_API bool DevWitness(US47Main* M, FString& OutWhy);
	// The witness act up now: its light (the Stage until shown), the man's feet, the taking's age (-1 not yet). False: none.
	SIGNAL47_API bool WitnessView(FVector& OutLight, FVector& OutFeet, double& OutTakeAge);

	// ---- N-52, the cinema keeps you on night 29 (s47.town.Refuge29) ----
	// NETTENE night 29 («a refuge with a reason»): while the marquee's light is up (RefugeUp: town:plaza_marquee has shown tonight) and the
	// player is inside the Plaza cinema (InRefuge: under its roof, in its footprint or the room probe's Cinema), nobody is taken
	// (FS47Taken::Gate and CrewAwayRefuses refuse, FS47Taken::RefugeRefuses) and the marquee's three lights hold outside its doors: the ring
	// comes round from behind the building (HoldTurnDegPerS) to the street side, away from the player, low (HoldUpM), slow, never nearer
	// the marquee than HoldNearRingM (outside its light). They attend to the player inside: each pass lingers before the doors
	// (HoldLingerDeg), and as the player comes toward the glass (RefugeLean: HoldNearM to HoldGlassM from the doors) they stop in front of
	// the doors, come in to HoldNearRingM, sink to eye height and brighten (HoldBrightK); back from the glass, they draw off and go round
	// again. The ring follows the player's bearing through the doors. The player steps out before 04:00: the refuge is gone at once (normal
	// rules), and the ring closes CloseInM in toward the doors (CloseRadius) for CloseS, then rises. 04:00 inside: they rise and go.
	// If the act was over when the player went in, it comes back for the hold (the night's book not asked again: it is the same act).
	// No text. 0: the act and the gate exactly as before.
	SIGNAL47_API bool Refuge29On();
	inline constexpr double CinemaMinX = -29.5, CinemaMaxX = -14.5, CinemaMinZ = 2151.5, CinemaMaxZ = 2172.5; // road metres (S47TownRemodelPlan: 7971-7985, 2152-2172)
	inline constexpr double HoldUpM = 3.5, HoldUpNearM = 2.;   // the ring this high over the street; at the glass, eye height
	inline constexpr double HoldArcDeg = 55, HoldArcDegPerS = 4, HoldLingerDeg = 18; // the arc in front of the doors, its speed, the slow band before the doors
	inline constexpr double HoldNearM = 9, HoldGlassM = 2.5;   // the player this far from the doors: the lights begin to attend; this near: full
	inline constexpr double HoldNearRingM = 20;                // at full attention, this far from the marquee (still RefugeM + 2 off it)
	inline constexpr double HoldBrightK = 1.3;                 // at full attention their glow is 1 + this
	inline constexpr double HoldTurnDegPerS = 25;              // how fast the ring comes round to the player's side
	inline constexpr double CloseInM = 20, CloseMinM = 5, CloseUpM = 3, CloseS = 12; // stepped out: this much nearer the doors, for this long
	// Pure: the player's road position within the cinema's footprint.
	SIGNAL47_API bool InCinemaBox(double RoadX, double RoadZ);
	// Review (doorway hysteresis): in when within the footprint shrunk RefugeEdgeM (x <= RefugeEnterX), or the room probe says Cinema with
	// a roof over the player; out only once x > RefugeLeaveX (or off the footprint grown RefugeEdgeM), or, outside the shrunk footprint,
	// the probe or the roof says out, has held RefugeLeaveS. Inside the shrunk footprint the box alone counts: the hall's ceiling may be
	// above the roof trace's 9 m (S47FarmAnchors::IndoorsAt). Pure: bWas the state so far, OutFor the seconds the out has held (kept by the caller).
	inline constexpr double RefugeEdgeM = .75, RefugeEnterX = CinemaMaxX - RefugeEdgeM, RefugeLeaveX = -14., RefugeLeaveS = .75;
	SIGNAL47_API bool RefugeInside(bool bWas, double RoadX, double RoadZ, bool bProbeCinema, bool bRoof, double Dt, double& OutFor);
	inline constexpr int32 RefugeReturnsMax = 3; // review: the act comes back for the hold at most this often a night
	// Pure: the refuge's attention (0..1) with the player this far (flat) from the doors.
	SIGNAL47_API double RefugeLean(double ToDoorM);
	// Pure: the ring's distance from the marquee while held at this attention; and stepped out, from the held distance.
	SIGNAL47_API double HoldRadius(double Lean);
	SIGNAL47_API double CloseRadius(double HeldRadius);
	// Pure: as RingAt, round Centre at BaseDeg (degrees, the bearing from the marquee to the arc's middle) instead of away from a point.
	SIGNAL47_API FVector RingAtBearing(const FVector& Centre, double BaseDeg, double ArcDeg, int32 Index, int32 Count, double RadiusM, double UpY);
	// Live: the marquee's refuge light is up (night 29, town:plaza_marquee shown tonight, the town shown).
	SIGNAL47_API bool RefugeUp(US47Main* M);
	// Live: the refuge holds now, as StepFrame last found it (s47.town.Refuge29, night 29, 22:00-04:00, the marquee's light up, the player
	// inside by RefugeInside). FS47Taken's gate reads this same state, so the gate and the lights always agree.
	SIGNAL47_API bool InRefuge(US47Main* M);
	// F10 ("Refuge: the cinema on night 29"): on night 29 22:00-04:00, the marquee's act counted as shown tonight (its light up), whatever
	// was up ended; the hold begins once the player is inside. False with why.
	SIGNAL47_API bool DevRefuge(US47Main* M, FString& OutWhy);
	// The hold now: its first light and its attention. False: no hold up.
	SIGNAL47_API bool RefugeView(FVector& OutLight, double& OutLean);

	// ---- play ----
	// Once a frame of Freeform play (FS47WeekCase::Step, as S47SaroAnchors::StepFrame): the Seats, the act in progress, the refuge light.
	SIGNAL47_API void StepFrame(US47Main* M, double Dt);
	// The night shape's arrival (S47NightShape.cpp): its night and hours, the player on its Seat (indoors as it is) and not nearer its
	// Stage than SeeMin, the church's two not while the week-two case holds the church, and the night's book would grant it.
	SIGNAL47_API bool MayArrive(US47Main* M, EAnchor A, int32 Night, double HourOfDay, double RoadX, double RoadZ);
	// The id of the anchor whose act is up now (nullptr: none), for tests and F10.
	SIGNAL47_API const TCHAR* HoldingNow();
	// Where the act up now is drawn (its body's feet, its light, the marquee's first light, the shadow's middle), once it has shown.
	SIGNAL47_API bool ShownAt(FVector& Out);
	// The Stage in the area shown, its ground measured (false without a world or out of the anchor's area).
	SIGNAL47_API bool StageScene(US47Main* M, EAnchor A, FVector& Out);
	// Session start and Continue (FS47FreeformDirector::Begin): the act dropped (its line written), the marks read again.
	SIGNAL47_API void ResetSession();
	// The night each anchor was last used, for the game's seed (nullptr: none used); Load(nullptr): none.
	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& O);

	// Lines "ok/FAIL town anchors: ..." (the list, marks, the nights and hours, near contact, cap and rest, the wait, the ring, save and load).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
	// N-52: "PASS/FAIL town refuge29: ..." (the footprint, the attention, the held ring outside the light and away from the player, the
	// stepping out, the bearing ring as RingAt). Pure.
	SIGNAL47_API bool RefugeSelfTest(TArray<FString>& Lines);
}
