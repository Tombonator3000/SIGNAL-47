#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"

class US47Main;

// GATE-LIGHT-20261205 (night 4-5 Dec RANKING-2 N-16; NETTENE night 15, KRITIKK 3.1: «Ikke funnet i koden: at lyset følger bilen hjem natt
// 9-14 og snur ved porten. Uten det har natt 15 ingenting å bryte.»). A rule the player learns, and the night it is broken.
//
//   Learn   two or three of nights 9, 10, 11 and 14 (the seed's; at least one of 9-11, so it is learned before the week's case on 12 and
//           the big night on 13, never on those two), from 22:00: when the player drives home toward SARO from out in the county (the truck
//           driven, not moved by F10, toward the gate for ApproachS from StartFromM to StartToM out), one light takes its place
//           BackMin-BackMax m behind and above the truck, off to one side, so it is in the side window and the mirrors. It keeps that
//           place as the truck goes. When the truck comes within TurnAtM of the gate it stops over the road outside the gate, stands
//           HoldMin-HoldMax s, and goes straight up and out.
//   Break   night 15: the same light, the same way home, but at the gate it does not stop. It glides over the gate, the building and the
//           array fence and stands outside the control room's north glass (N-49, s47.night.GateLightGlass 1: StandOutM outside the glass,
//           centred on the console desk's view, at the desk's eye height; 0: saro:ctrl_window's Stage over the dishes) until the player has
//           seen it from inside, from the console desk (the anchor's Seat: 1 s within the seen cone, clear through the glass), then
//           ShowS more, and it goes out where it is, without rising. It waits until dawn (UntilHour) at most. It takes the window anchor for
//           the night (S47SaroAnchors::Use), so the low lights' own window hold is not given the same night.
//
// SARO's gate: there is no gate in the world's door data at SARO (the web's door "gate" is the field case's, S47CaseFieldTests). The
// gate here is where the service road leaves the highway into SARO's ground, beside the visitors' lot "by the gate" (S47Visitors,
// S47SaroKnows: SARO x -18.2 to -7.8, z 10.5 to 20.5), on the truck's own way in (S47Legs' SARO route: the arc at -19.8, 30.5 onto the
// straight run west at z 24.5): GateSiteX, GateSiteZ in SARO's metres.
//
// Only a light (with the game's craft body round it, s47.craft.Bodies, as every sky light has since UFO-BODIES-20261203); never a figure, no
// near contact, no sound. No text on the screen; a dry line in the night's sheet only when the player has seen it (the silence rule).
// Waits for the player (it begins only on the drive home; night 15 stands until seen). Not on a night something big holds: a week's case's
// night (FS47WeekCase::WeekCaseNightHolds), the big night's (FS47Happenings::BigOwns), an event on the ground (EventOn), nor while another
// loud act is in progress or the night's book says no (S47LoudSlots::May, ESys::Glimpse, its key Key/KeyBreak: CostFor 1 a light far off,
// 2 the one over SARO; the night shape lets both through in its Home phase). Logged "S47: gate light: ...", and one gaze line (Key).
// What it has done lives in memory for the game being played (by its seed), as the road anchors' rests: a Continue may give a night's
// light again (not night 15's window once it was used: that rest is saved with the Director).
// s47.night.GateLight (1): as above. 0: nothing of it.
namespace S47GateLight
{
	SIGNAL47_API bool On(); // s47.night.GateLight
	// N-48 (s47.save.NightCaps): the nights the light was given are saved with the game and loaded by a Continue (so a learning night is not
	// given twice). Save is invalid when nothing was given or the switch is off; Load without the key leaves things as they were.
	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& O);

	enum class EForm : uint8 { None, Learn, Break };
	SIGNAL47_API const TCHAR* FormName(EForm F);

	inline constexpr int32 FirstNight = 9, LastLearnNight = 14, BreakNight = 15;
	inline constexpr int32 LearnedBy = 11;              // at least one learning night no later than this
	inline constexpr double FromHour = 22, UntilHour = 29.5; // night hours (00-08 as 24-32): 22:00 to 05:30
	inline constexpr double GateSiteX = -17.5, GateSiteZ = 25.0; // SARO's metres (see above)
	inline constexpr double StartFromM = 450, StartToM = 4000;   // the truck this far from the gate (road-local, flat) when it may begin
	inline constexpr double ApproachS = 6;               // driven toward the gate this long first
	inline constexpr double MinSpeed = 6;                // m/s: driving, not creeping
	inline constexpr double TurnAtM = 90;                // the truck this near the gate: the light stops (or, night 15, goes on)
	inline constexpr double BackMinM = 150, BackMaxM = 250, SideMinM = 35, SideMaxM = 70, UpMinM = 35, UpMaxM = 55;
	inline constexpr double HaltOutM = 55, HaltUpM = 42; // where it stops: over the road this far out from the gate, this high
	inline constexpr double HoldMinS = 3, HoldMaxS = 5;
	inline constexpr double RiseS = 7, CrossS = 16, ShowS = 3, OutS = 1.2;
	inline constexpr double HiddenDeg = 55;              // it takes its place only this far off the view (or after ShowAnywayS)
	inline constexpr double ShowAnywayS = 20;
	inline constexpr double LostAfterS = 45;             // the truck stopped this long away from the gate: it goes up
	// (the keys say "follow": S47NightShape::Chase; and S47NightShape::Permits lets them through on the way home, IsKey)
	inline const TCHAR* const Key = TEXT("night:gate_light_follow");
	inline const TCHAR* const KeyBreak = TEXT("night:gate_light_follow_break");
	SIGNAL47_API bool IsKey(const FString& What);

	// ---- the pure rules ----
	// The learning nights for a game's seed: two or three of 9, 10, 11 and 14, ascending, at least one no later than LearnedBy.
	SIGNAL47_API TArray<int32> LearnNights(int32 Seed);
	SIGNAL47_API EForm FormFor(int32 Seed, int32 Night);
	SIGNAL47_API bool HourOpen(double NightHour);
	// Its place behind the truck, its stand at the gate (seconds), from the seed and the night.
	SIGNAL47_API void Place(int32 Seed, int32 Night, double& OutBack, double& OutSide, double& OutUp);
	SIGNAL47_API double HoldSecs(int32 Seed, int32 Night);
	// The gate in road-local metres (S47OpenLand: SARO's own + S47Geo::SARO_IN_ROAD).
	SIGNAL47_API FVector2D GateRoad();
	// The trail point (road-local x, z): Back behind the truck along Dir (unit, the way it goes), Side to its right (+) or left (-).
	SIGNAL47_API FVector2D TrailAt(const FVector2D& Truck, const FVector2D& Dir, double Back, double Side);
	// Every reason it may not begin now, in order; empty: it may. (The night's book is asked after, live.)
	struct FAsk
	{
		bool bOn = true;
		EForm Form = EForm::None;
		bool bDoneTonight = false;
		double NightHour = 23;
		bool bDriving = true;
		double Speed = 15;
		double GateM = 1500;
		double ApproachFor = 10;
		bool bWeekCase = false, bBigNight = false, bEventOn = false;
		bool bWindowFree = true; // night 15: saro:ctrl_window free tonight
	};
	SIGNAL47_API const TCHAR* WhyNot(const FAsk& A);
	// N-49 (s47.night.GateLightGlass, 1): night 15 stands close outside the north glass at eye height, centred in the desk's view (d269's
	// picture: from the desk it was nowhere in the window; its stand was saro:ctrl_window's Stage 43 m out over the dishes, 5 m up, and F10's
	// picture came 4 s into its 16 s way over, while it was still behind the building). 0: the anchor's Stage, as before.
	SIGNAL47_API bool GlassOn();
	inline constexpr double GlassZ = -4.75;      // the north glass (S47WindowWarn: between the panes inside, -4.535, and the peek spots, -5.25)
	inline constexpr double StandOutM = 8;       // this far out from it, over the open ground before the array's fence
	inline constexpr double StandEyeM = 1.66;    // the desk's eye over the floor (FS47ArrayShot::WINDOW_EYE0)
	// Pure: the stand in SARO's scene metres (x east, y up, z south). bGlass: (SeatX, floor + StandEyeM, GlassZ - StandOutM), the floor
	// SARO's (S47Legs::SaroFloorAt); else (StageX, the ground there + StageUp, StageZ), the anchor's Stage as before.
	SIGNAL47_API FVector StandAt(bool bGlass, double SeatX, double StageX, double StageUp, double StageZ);
	// The stand now, from saro:ctrl_window (its marks too) and the cvar: the real night-15 path and F10 both use this.
	SIGNAL47_API FVector StandScene();
	// Night 15's stand: over when it has been seen from inside ShowS (SeenFor, -1 not yet), or at dawn unseen.
	SIGNAL47_API bool StandOver(double SeenFor, double NightHour);
	// A light far off costs 1, the one over SARO 2 (S47NightBudget::CostOf); earliest night 9 and 15.
	SIGNAL47_API bool CostFor(const FString& What, int32& OutPoints, int32& OutEarliest);

	// ---- in play ----
	// The game's frame (FS47WeekCase::Step).
	SIGNAL47_API void StepFrame(US47Main* M, double Dt);
	// "follow", "halt", "hold", "rise", "cross", "stand", "out"; nullptr: none (F10, tests).
	SIGNAL47_API const TCHAR* PhaseNow();
	// F10: the form given now, whatever the night, the hour and the book: driving, it begins behind the truck at once; on foot at SARO it
	// comes up the highway from the south (Learn: stops over the gate and goes up; Break: on over the gate to the control room's glass).
	SIGNAL47_API bool DevForce(US47Main* M, EForm Form, FString& OutWhy);

	// Lines "ok/FAIL gate light: ..." (the nights, the hours, the guards, the place behind the truck, the stand, the cost).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
