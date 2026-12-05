#pragma once
#include "CoreMinimal.h"

class US47Main;
struct FS47Truck;

// UFO-CLOSE-20261203 (Tom 2 Dec, 22:42: «føler vi har lite UFOer (alle typer kontakter 1-5)», «Hive må være hjernen», «bruk gjerne klisjeer
// fra filmer», «du er ambisiøs skrekkmester»; ~/scratch-bm/night-20261202/aliens-horror.md, sections A, B, D). The audit: plenty of far,
// harmless lights, too little CRAFT up close; a landing 600 m off for 36 s; the big nights always far. This is the craft side: the craft
// itself, near, silent, and real (every one of them a REAL source on FS47Omen: the gear, the crickets, the animals, the screens and the
// floor under the bed answer it, and the pad hums in the chest). Nothing is said at the moment (round-2 critique): no toast, no thought.
// What it leaves is on paper afterwards, in the dry voice (a field record where it can be measured or photographed).
//
// 1 s47.ufo.CraftWeekly (1). From night 5, never before (Tom 17 Nov: near contact rare before 22:00 and before night 5): on a craft night,
//   between 22:00 and 05:00, a structured craft passes over the player low (60 to 110 m up, the nearest point always under 150 m), slow,
//   with no sound at all, its lamps turning and pulsing; before it the night goes still (a source only coming: the crickets stop and the
//   floor under the bed, S47UnderBed, drops to nothing), then while it is over the player the pad hums low in the chest (S47Rumble Low).
//   How many: week 2 about one, week 3 two, week 4 three (WeeklyQuota), on the nights the Hive plans a craft act (HivePlansCraft, read
//   only) or the seed's own (CraftNight) when the Hive has none; a week's last nights make up what the week still owes. Out on foot or at
//   the wheel, wherever the player is in the open; never while another event, a scene, a taking or the week's case holds the night.
//   Seen, it is a field record (CE-2: the gear died under it). The highway's own craft (FS47HighwayUfo) waits for their hours (02:00) on
//   other nights; on a craft night from night 5 it may come from 22:00 (RoadHoursWiden, its one gate).
//   For the Hive's author (another branch makes the Hive write the night): PlanCraft(Night, Hour) says "a craft tonight, at this hour";
//   with s47.ufo.CraftHiveWired 1 only those nights have one (0, the default until it is wired: the quota as above, the Hive's plan read).
// 2 s47.ufo.LandingStays (1). From night 15 a landing (FS47Happenings' "landing") does not go out after its 36 s: down, it waits, lamps
//   low, the ground lit under it, a REAL source posted there (the gear and the walkie go, the truck's compass turns, the insects and the
//   animals within its reach go still), up to StayMaxSeconds, until the player is within WaitRadiusM. Then it holds while the player looks
//   (HoldSeconds of looking, or HoldGiveUp seconds in all), and lifts straight up, fast and silent, gone in LiftSeconds. The ring it leaves
//   is the landing's own (scorched, cast, photographed: the existing ring site); the player close is a field record of it (CE-2). It
//   never takes the player (the brief allows week 4 on Hive nights through the existing path; that is left for the Hive's wiring).
// 3 s47.ufo.CarDiesCraft (1). From night 8, from 22:00, on about half of car_dies (CarCraftShare): instead of the light going over, the
//   craft hangs silent over the truck HoverLeast to HoverMost seconds, its beam pouring down through the windshield (the cab's own light
//   from above, FS47Truck::LightFromAbove), the compass card spins, the radio goes to a bare carrier and the engine dies under it; then it
//   is gone and the engine catches by itself (a stall without the key). Never in a stall a script owns (the week case's cab, a held cab)
//   and never with the dread ledger's truck pulse (S47DreadArray, s47.dread.TruckPulse): one or the other in one stall (MayCarCraft).
// 4 s47.ufo.SaroWindows (1). Week 3 on (night 15), rarely (SaroShare of nights, once a night, 22:00 to 05:00), inside SARO: light floods in
//   at every window of the control room from above (FS47OutsideLight, the massive light the door loop uses: one real shadowed source, so
//   the window frames' shadows sweep the floor), the array's screens roll (the REAL source pulls the screens' interference up), the room's
//   lamps go out with it; then dark a moment, and the lamps come back. No taking: SARO is safer. The star sky and the fog density are not
//   touched (the massive light holds only its own renderer values while it lasts and gives them back).
// Every switch 0: exactly as before. Freeform only. Nothing here is saved (the quota is the seed's; what was seen is in the findings).
namespace S47UfoClose
{
	SIGNAL47_API bool CraftWeeklyOn();   // s47.ufo.CraftWeekly
	SIGNAL47_API bool HiveWiredOn();     // s47.ufo.CraftHiveWired (1 since HIVE-MARK-20261203) and the author's s47.hive.LureHook
	SIGNAL47_API bool LandingStaysOn();  // s47.ufo.LandingStays
	SIGNAL47_API bool CarDiesCraftOn();  // s47.ufo.CarDiesCraft
	SIGNAL47_API bool SaroWindowsOn();   // s47.ufo.SaroWindows

	// ---------- Tom's gate (pure). Night hours count past midnight on past 24 (S47NightTiers::NightHour) ----------
	constexpr int32 FromNight = 5;
	constexpr double FromHour = 22., UntilHour = 29.; // 22:00 to 05:00
	SIGNAL47_API bool HoursOk(int32 Night, double NightHour);

	// ---------- 1 the weekly craft (pure) ----------
	SIGNAL47_API int32 WeeklyQuota(int32 Night);           // week 1: 0, week 2: 1, week 3: 2, week 4 (to night 30): 3, after: 0
	SIGNAL47_API void WeekSpan(int32 Night, int32& OutFirst, int32& OutLast); // the nights of Night's week a craft may come on (from FromNight)
	SIGNAL47_API bool CraftNight(int32 Seed, int32 Night);   // the seed's own craft nights: WeeklyQuota of the week's nights
	SIGNAL47_API double CraftHour(int32 Seed, int32 Night);  // when it is due: 22:15 to 03:15 (night hours)
	// Whether tonight has one: bOn false never; bWired: only a night PlanCraft named; else the week still owes one (ShownThisWeek under the
	// quota) and the Hive plans a craft act tonight, or it is one of the seed's nights, or the week's nights left are no more than it owes.
	struct FTonightIn { int32 Seed = 0, Night = 1, ShownThisWeek = 0; bool bHivePlan = false, bPlanCraft = false; };
	SIGNAL47_API bool PlannedWith(bool bOn, bool bWired, const FTonightIn& In);
	// A craft's line over the player: Origin the player's feet when it begins (three-space metres, y up), Dir level, Side metres off to the
	// side, Alt metres up, T seconds of PassSeconds. Nearest at the middle.
	constexpr double PassSeconds = 20., PassSpeed = 18., BeforeSeconds = 4.;
	SIGNAL47_API FVector PassAt(const FVector& Origin, const FVector& Dir, double Side, double Alt, double T);
	SIGNAL47_API void PassShape(int32 Seed, int32 Night, double& OutSide, double& OutAlt); // 20 to 60 m off, 60 to 100 m up
	SIGNAL47_API double PassOpacity(double T);
	constexpr double NearM = 150.;

	// ---------- 1b the craft from the horizon (pure; CRAFT-HORIZON-20261204, RANKING N-03, KRITIKK 9.4 and threshold 2.3 «awe») ----------
	// s47.ufo.CraftHorizon (1): on foot, the weekly craft no longer begins out of sight to one side. It first shows low over a known outline
	// (the mesa south-west of the Alderete place, farm:mesa_light; the land west of the station, saro:roof_west; not the dish row, only
	// 70 m from the building) HorizonMinM to HorizonMaxM off and within HorizonConeDeg of the player's view (the one nearest the middle of
	// the view), raised until the line from the eye clears the ground's edge, HorizonUpM over it; with no outline there, no ground met or
	// no clear line, straight ahead HorizonFallbackM off the same way, else HorizonSkyDeg over the eye (clearly over the skyline). Far off
	// it is drawn larger (HorizonWidth: about HorizonPx at 1080p, its lights a 14 m craft's), its own 14 m again as it comes in. There it
	// stands, gliding a little sideways, until the player has looked at it HorizonSeenS (within S47Gaze::SeenDeg, a clear line, counted as
	// S47Gaze counts), then comes in over ApproachSeconds to where the pass begins (a coming source on the omen: the pass curve dims the
	// lamps and stops the crickets as it nears, S47OneNear's Pass rises with it) and passes over the player exactly as before (nearest under
	// 150 m), only without fading in. Not looked at for HorizonWaitS, or the player at the wheel: it goes, and the pass comes as before.
	// Broken off before it came in (the player left the area, the session ended): not counted as shown or seen, no record; it may come
	// again that night. The record's first sentence (it stood over the outline) only when it was seen there and the pass went over.
	// One log line when it comes in or gives up ("S47: ufo close: horizon over <anchor>, gaze seen 3.4s, then over") and a gaze line
	// ("ufo:horizon"). 0: exactly as before.
	SIGNAL47_API bool CraftHorizonOn(); // s47.ufo.CraftHorizon
	// N-47 (s47.perf.ActStart): the outline's rise scan (up to 21 lines, 15 cm steps from Y) as steps that can be spread over frames. RiseStep
	// asks Clear at most Budget times (the rest the next call) and returns how many it asked; any Budget gives the same Y and bFound as one
	// call with a large one. Pure.
	struct FRiseScan { int32 K = 0; double Y = 0; bool bDone = false, bFound = false; };
	SIGNAL47_API int32 RiseStep(FRiseScan& S, int32 Budget, TFunctionRef<bool(double)> Clear);
	// s47.ufo.CraftHorizonGlow (1, N-50): the craft on the horizon reads: drawn about HorizonGlowPx wide (to HorizonGlowMax), lamps sized to it,
	// a slow pulse in the ground beam and the white fill. 0: HorizonPx, a 14 m craft's lamps, no pulse (as before).
	SIGNAL47_API bool HorizonGlowOn();
	constexpr double HorizonGlowPx = 58., HorizonGlowMax = 200., HorizonGlowBeam = .55;
	SIGNAL47_API double HorizonLightWidth(double WidthM); // the lamps' width for a drawn width: 14, up to half the width (60 at most) with the glow
	SIGNAL47_API double HorizonPulse(double Age); // 1 +- .3 over about 6 s with the glow, 1 without
	constexpr double HorizonMinM = 700., HorizonMaxM = 2600., HorizonConeDeg = 60., HorizonFallbackM = 1500., HorizonUpM = 30.;
	constexpr double HorizonSeenS = 3., HorizonWaitS = 90., ApproachSeconds = 9., HorizonGlideM = 30., HorizonGlideRate = .1;
	constexpr double HorizonPx = 32., PxPerRadian = 771., HorizonWidthMax = 120., HorizonSkyDeg = 7.; // 1080p, 70 degrees high: 540 / tan 35
	SIGNAL47_API double HorizonWidth(double DistM); // the drawn width: 14 m, or HorizonPx on the screen when that is larger (to HorizonWidthMax)
	SIGNAL47_API double HorizonSkyY(double EyeY);   // the last fallback's height: HorizonSkyDeg over the eye at HorizonFallbackM
	struct FHorizonCand { FVector At = FVector::ZeroVector; const TCHAR* Id = nullptr; const TCHAR* Name = nullptr; };
	// The candidate the craft shows over: within the distances and the cone of the flat view, nearest the middle of it. INDEX_NONE: none.
	SIGNAL47_API int32 HorizonPick(const FVector& Feet, const FVector& ViewForward, TArrayView<const FHorizonCand> Cands);
	// Straight ahead on the flat view, HorizonFallbackM off (at the feet's height; the caller raises it over the ground)
	SIGNAL47_API FVector HorizonAhead(const FVector& Feet, const FVector& ViewForward);
	enum class EHorizon : uint8 { Hold, Approach, Over, GiveUp };
	struct FHorizon { EHorizon Phase = EHorizon::Hold; double Held = 0, Seen = 0, In = 0; };
	// Hold: Dt on, Seen on while bLooking (each step at most S47Gaze::MaxStep); seen HorizonSeenS: Approach; HorizonWaitS or bQuit: GiveUp.
	// Approach: In on; after ApproachSeconds: Over (the pass runs). Over and GiveUp stay.
	SIGNAL47_API void HorizonStep(FHorizon& H, double Dt, bool bLooking, bool bQuit);
	// Where it stands while it holds: From, gliding sideways (across the line to Feet) and a slow lift and fall
	SIGNAL47_API FVector HorizonHold(const FVector& From, const FVector& Feet, double Held);
	// Coming in: From to To over ApproachSeconds (eased in and out; T past the end: To)
	SIGNAL47_API FVector ApproachAt(const FVector& From, const FVector& To, double T);
	// The pass's opacity once it came from the horizon: already there, faded out only at its end
	SIGNAL47_API double HorizonPassOpacity(double T);
	// F10 (S47FarmLightsDev.cpp, "Craft horizon (T)"): a weekly craft now, from the horizon (no night, hour or slot asked; the switch is
	// read as in play); where it is now (false: none); its state in one line.
	SIGNAL47_API bool DevHorizon(US47Main* M);
	SIGNAL47_API bool DevCraftAt(FVector& Out);
	SIGNAL47_API FString DevState();

	// ---------- 2 the landing that waits (pure) ----------
	constexpr int32 StaysFromNight = 15;
	constexpr double WaitRadiusM = 150., HoldSeconds = 3.5, HoldGiveUp = 9., LiftSeconds = 2.5, StayMaxSeconds = 240.;
	SIGNAL47_API bool StaysWith(bool bOn, int32 Night, bool bForced, bool bSpine);
	enum class EStay : uint8 { Waiting, Holding, Lifting, Gone };
	struct FStay { EStay Phase = EStay::Waiting; double Sat = 0, Held = 0, Looked = 0, Lift = 0; };
	// Step from touchdown on: Dist metres to the player, bLooking: it is in the player's view.
	SIGNAL47_API void StayStep(FStay& S, double Dt, double DistM, bool bLooking);
	SIGNAL47_API double LiftUp(double LiftT); // metres above the ground it rises to, LiftT seconds into the lift: 5 m, then fast

	// ---------- 3 the craft over the dying truck (pure) ----------
	constexpr int32 CarFromNight = 8;
	constexpr float CarCraftShare = .5f;
	constexpr double HoverLeast = 2., HoverMost = 4., CarCraftAt = 2.7, CarCraftAlt = 18.;
	SIGNAL47_API bool MayCarCraft(bool bOn, int32 Night, double NightHour, float Roll, bool bPulse, bool bScripted);
	SIGNAL47_API double HoverFor(float Roll);

	// ---------- 4 the light through every window (pure) ----------
	constexpr int32 SaroFromNight = 15;
	constexpr float SaroShare = .16f;
	constexpr double SaroBefore = 2.5, SaroFlood = 9.5, SaroDark = 2.5;
	SIGNAL47_API bool SaroTonight(int32 Seed, int32 Night);
	enum class ESaro : uint8 { Before, Flood, Dark, Done };
	SIGNAL47_API ESaro SaroPhase(double T);
	SIGNAL47_API double SaroK(double T); // the massive light's strength: up in a second, a pulse in it, 0 in the dark and after

	// ---------- the Hive (read only) and its author's hook ----------
	SIGNAL47_API bool HivePlansCraft(int32 Night); // tonight's plan holds close_pass, highway_ufo, car_light, landing or flyover
	SIGNAL47_API bool IsCraftAct(const TCHAR* Id);
	// For the Hive's author: a craft tonight at NightHour (below 0: the seed's hour). Kept for that night only, not saved (said again each
	// evening by the planner). Before night 5 or outside 22:00 to 05:00 it is refused (false): Tom's gate holds whatever asks.
	SIGNAL47_API bool PlanCraft(int32 Night, double NightHour = -1.);
	// HIVE-MARK-20261203 (W3): crafts that really came on the nights of Night's week before it (seen or not; kept through Continue in
	// the findings), for the author's quota
	SIGNAL47_API int32 CameThisWeek(const US47Main* M, int32 Night);
	SIGNAL47_API void ClearPlans();

	// ---------- the game ----------
	SIGNAL47_API bool Planned(US47Main* M, int32 Night);   // tonight has a craft (CraftWeekly on)
	SIGNAL47_API bool RoadHoursWiden(US47Main* M);         // FS47HighwayUfo may come before 02:00 now (a craft night, 22:00 on)
	SIGNAL47_API void Step(US47Main* M, double Dt);         // every frame (S47Main, after the omen)
	// FS47Happenings' car_dies: whether this one has the craft (at its start), then every frame of it (Age seconds; Truck at, level Dir);
	// true while the craft owns the truck's light (the car_dies passer light stays hidden).
	SIGNAL47_API bool CarCraftBegin(US47Main* M, int32 Serial);
	SIGNAL47_API bool CarCraftStep(US47Main* M, double Age, const FVector& TruckAt, const FVector& Dir);
	SIGNAL47_API void CarCraftEnd(US47Main* M);
	SIGNAL47_API bool CarCraftNow(); // a craft over the truck now (the truck pulse must not begin)
	SIGNAL47_API bool CarCraftHad(int32 Serial); // this car_dies had the craft (its record says so)
	// FS47Happenings' landing: whether this one waits (at its start); then every frame after touchdown: where its lamps are (Out), shown or
	// not (bOutShown); true when it has gone (the event may end).
	SIGNAL47_API bool LandingStayBegin(US47Main* M, int32 Serial, bool bForced, bool bSpine);
	SIGNAL47_API bool LandingStayIs(int32 Serial);
	// bHere false (the player in another area): the wait still runs out (StayMaxSeconds), nothing shown or posted.
	SIGNAL47_API bool LandingStayStep(US47Main* M, double Dt, const FVector& Ground, bool bHere, double SinceDown, FVector& Out, bool& bOutShown);
	SIGNAL47_API bool CraftNow(); // a craft pass, the window flood or the craft at the rock (S47RockLanding) is under way: it holds the night (happenings, the highway's craft)
	// MARK-WORLD-SHOTS-20261203 (the picture test -S47MarkWorldShots=): the night the weekly pass's own lamps last pulsed in the Hive's
	// mark (S47HiveMark's Lights channel asked by the pass itself; 0: none in this run). Read only; nothing in play changes by it.
	SIGNAL47_API int32 PassMarkedNight();
	// Kept through Continue as quiet findings (FS47Aftermath::QuietFind: no find sound): a pass nobody saw, "ufo_close_pass_d<n>"; a window
	// flood broken off, "ufo_close_saro_d<n>". A seen pass is its field record "lights_trace_craft_d<n>", a whole flood "lights_trace_saro_d<n>".
	SIGNAL47_API FString PassKey(int32 Night);
	SIGNAL47_API FString SaroKey(int32 Night);
	SIGNAL47_API void Hide(US47Main* M); // the session ends: every craft out, the lamps back
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
