#pragma once

#include "CoreMinimal.h"
#include "S47Gaze.h"
#include "S47Json.h"

class US47Main;

// ANCHOR-ACTS-20261204 (Docs/Design/World/NattForNatt/PLAN.md item 8; ANKERPUNKTER.md 3.1 and 3.3; NETTENE.md nights 2, 6, 10, 13, 14,
// 16-19, 21-23, 25-29). The station's and the road's anchors that were data only (S47SaroAnchors.h: seven of ten; S47RoadAnchors.h: four
// of six) each get their own small act, made as Caliche's were (S47TownAnchors.h): a placeholder built in code from engine shapes
// (FS47Group; Tom 3 Dec: procedural placeholders) and the game's own lamps and sounds; no asset is new. The anchor's Seat and Stage stay
// the anchor's own (S47SaroAnchors::Get, S47RoadAnchors::Get: the table, or marks with its id); this list adds only the act: its nights,
// its hours, its wait, its cost, and whether it is a body.
//
// Every act (as the town's):
//   waits for the player (Tom 26 Nov): it begins only with the player on its Seat (indoors or out as the Seat is; the hides only while
//   hidden there, S47Hide; the road's from the highway, in the truck or on foot), on one of its nights, in its hours, the anchor free of
//   its rest (the anchor's own cap: S47SaroAnchors::Free/Use, S47RoadAnchors::Free/Use) and the night's loud book saying yes
//   (S47LoudSlots::May, ESys::Glimpse, its Key: the cost S47NightBudget::CostOf reads from this list; S47NightShape's Peak begins when the
//   player reaches the Seat); shows only on a frame its Stage is out of the view (HiddenDeg, or no clear line; a far light also after 6 s
//   on the Seat, coming up slowly; the phone's sound at once), and is counted then (S47LoudSlots::Took); waits up to WaitS for the gaze
//   (S47Gaze: 1 s within 15 degrees, clear); seen, ShowS more; then goes as its kind goes. One gaze line ("S47: gaze <id> ..."), and it
//   stands for the camera (S47PhotoGaze::Stands) while shown. Logged "S47: anchor <id>: ...".
//   Near contact as Tom ruled: no body before 22:00 nor before night 5 (OpenOn), none nearer its Seat than the anchor's SeeMin; no touch,
//   no chase, no taking. SARO is safer, not safe: the two hide acts stand inside the building, in the doorway of the room the player hides
//   in, and go; they never come nearer than that doorway (N-41: but CheckInM past it at a hide used before), never touch, never take.
//
//   saro:ctrl_glass_high  night 14, 05:30-08:00 (the morning): a handprint high on the outside of the control room's north glass, in the
//                         dew; seen, it dries away.
//   saro:roof_west        nights 2 and 13, 22:00-03:00, the player on the roof (AS47Walker::OnRoof): three small lights stand low in the west past the
//                         windmill, a triangle; seen, the third falls and the others go out.
//   saro:archive_window   night 23, 01:00-04:00, the player at the archive table: a low dark thing with many legs crosses between the
//                         dish pedestals 80 m out, under a dim lamp; seen, it stops, then goes on and down out of sight.
//   saro:desk_hide        nights 17, 21 and 25, 23:00-04:00, the player hidden under the desk: the tall one stands in the control
//                         room's doorway, turned in; seen a moment, it steps back and is gone the first frame the player looks away.
//   saro:records_nook     nights 18, 22 and 26, 23:00-04:00, the player hidden behind the card index: the tall one stands in the
//                         records room's way in, turned along the corridor; seen, it walks on past.
//   N-41 (s47.hide.Checked, 1): the hide that saved the player is checked. The second time (and after) the tall one stands at the same
//                         hide (desk or nook, counted apart, saved with the acts), it does not only stand in the way in: once its
//                         time there is over it comes CheckInM into the room toward the hide (never nearer the hide than CheckClearM,
//                         short of what the room's collision says; and never nearer than the anchor's SeeMin), lowers itself (its head CheckLowM down: it bends and folds, the
//                         feet stay on the floor, the doorway's light behind it), and stands CheckHoldS facing the hide; then it goes
//                         as before (out the way it came; GoesUnseen still for the desk). No text; the lamp in the hand sags through
//                         S47OneNear/FS47GearFlicker, which read where it is drawn. Out of hiding while it comes: it goes as before.
//                         The other hide's count is its own: the player who changes hides gets the old act. No touch, no taking.
//   saro:array_gap        nights 16 and 26, 22:00-03:00, the player out in the array: a work lamp on a stand flickers between the
//                         dishes, and at the edge of its light the pale one stands; seen, the lamp gutters out and it is gone.
//   saro:phone_hall       nights 19 and 27, 03:00-04:30, the player in the corridor: the wall phone's handset hangs off its hook,
//                         swinging, a faint hiss from it; seen, it stops swinging, the hiss stops, and it is drawn up onto its hook.
//                         Not a second phone: the room's own wall phone model is stood in for (hidden while a dim body of its size
//                         and the hanging handset are up), swapped only out of view both ways.
//   road:windmill_view    nights 2 and 6, 22:00-03:00, the player on the highway past the Baca lease: a cold glow rises from the land
//                         behind the windmill, so the windmill stands black against it; seen, the glow dies down.
//   road:wagon23          night 25, 23:00-03:00: a small dark craft circles low over wagon 23, a lamp under it searching the ground
//                         round the wagon; seen, it rises away. Night 29, 23:00-04:00 (Key road:wagon23:lights): two headlights come
//                         on at the wagon by themselves, and the tall one walks out of the dark into them; seen, the lights go out with
//                         it the first frame the player looks away. N-53: on 25 the inspector's car stands by the wagon, its
//                         door open and its radio on, and the light circles both (see InspectorCarOn below).
//   road:mesa_notch       night 10, 22:00-02:00: a light rises from behind the land toward the notch in the west mesa, holds low
//                         (under 30 degrees), and once seen, slides west and sinks.
//   road:cairn_rise       night 28, 02:00-05:00: the tall pale one stands on the rise by the cairn, turned away, edged by a cold light
//                         behind it; gone the first frame the player looks away after seeing it. N-60: afterwards, at the cairn
//                         itself, the pale one from the south (see CairnSouthOn below).
//
// Cap and rest: once a night each row, the anchor's own rest after; by the game's seed, saved with the Director ("anchorActs"). The act
// in progress is not saved: after a Continue it may come again that night only if it never showed.
// s47.anchor.Saro (1) gates the station's rows, s47.anchor.Road (1) the road's: 0 gives nothing of this (exactly as before).
namespace S47AnchorActs
{
	enum class EAct : uint8 { Handprint, MarkInSky, CrabCross, DoorStand, NookPass, WorkLamp, Handset, GlowBehind, WagonSearch, WagonLights, LightRises, RiseFigure, Num };
	SIGNAL47_API const TCHAR* ActName(EAct A);

	inline constexpr int32 MaxNights = 3;
	struct FDef
	{
		EAct Act;
		const TCHAR* Id;          // the anchor's id (its gaze line, the camera)
		const TCHAR* Key;         // its key in the night's loud book and budget (the id, or the id and a suffix)
		bool bRoad;               // a road anchor (S47RoadAnchors), else the station's (S47SaroAnchors)
		int32 Anchor;             // the anchor's EAnchor, as an int
		int32 Nights[MaxNights];  // the nights it plays on (NETTENE), 0 ends the list
		double FromHour, UntilHour; // night hours (00-08 counted 24-32)
		double WaitS, ShowS, GoS; // the longest wait for the gaze; held after it was seen; its going
		int32 Cost;               // its points in the night's budget
		bool bFigure;             // a body: never before 22:00 nor night 5
		bool bHide;               // begins only with the player hidden at the Seat (S47Hide)
		double Up;                // its Stage's height over what is under it (<0: the anchor's own StageUp)
		const TCHAR* Text;        // what it is (NETTENE)
	};
	SIGNAL47_API TArrayView<const FDef> All();
	SIGNAL47_API const FDef& Def(EAct A);
	SIGNAL47_API const FDef* FindKey(const FString& Key);

	SIGNAL47_API bool On(const FDef& D); // s47.anchor.Saro or s47.anchor.Road (and not held off by a test)
	SIGNAL47_API void TestOff(bool bOff);

	// ---- rules (pure) ----
	SIGNAL47_API double NightHourOf(double HourOfDay); // 00-08 as 24-32
	SIGNAL47_API bool ItsNight(const FDef& D, int32 Night);
	SIGNAL47_API bool OpenOn(const FDef& D, int32 Night, double HourOfDay); // its night, its hours; a body never before 22:00 nor night 5
	SIGNAL47_API bool Free(EAct A, int32 Seed, int32 Night);   // this row once a night, and the anchor's own cap and rest
	SIGNAL47_API void Use(EAct A, int32 Seed, int32 Night);    // this row's, and the anchor's
	SIGNAL47_API bool CostFor(const FString& What, int32& OutPoints, int32& OutEarliest);
	// The anchor's own numbers (S47SaroAnchors / S47RoadAnchors): SeeMin, SeeMax, RestNights, whether the Seat is indoors.
	SIGNAL47_API void AnchorNumbers(const FDef& D, double& OutSeeMin, double& OutSeeMax, int32& OutRest, bool& bOutIndoors);

	inline constexpr double HiddenDeg = 55;   // shown only on a frame its Stage is this far off the view (or not in a clear line)
	inline constexpr double LeaveSaroM = 12;  // off the Seat by more than this ends a shown act at SARO
	inline constexpr double LeaveRoadM = 300; // on the road (the truck is quick)
	inline constexpr double HideNearM = 1.5;  // hidden this near a hide's Seat counts as hidden there
	inline constexpr double DebounceS = 2;    // on the Seat this long before an act is built; off it this long before a pending one is dropped
	inline constexpr double FarLightS = 6;    // a far light comes up slowly after this long on the Seat even in view
	inline constexpr double CrabSpeed = .55;  // m/s across the line from the Seat
	inline constexpr double CrabHalfM = 7;    // it starts this far to one side of the Stage
	inline constexpr double LampEdgeM = 5;    // the pale one stands this much farther than the work lamp
	inline constexpr double GlowBehindM = 80; // the glow this far past the windmill, on the line from the Seat
	inline constexpr double CircleM = 10, CircleUpM = 18; // the craft round wagon 23
	inline constexpr double RiseS = 8;        // the light over the mesa rises over this long

	// The wagon's walker (pure): where the tall one is T seconds after it begins, from Side metres to the side of Front into Front.
	SIGNAL47_API FVector WalkIn(const FVector& Front, const FVector& Along, double SideM, double T, double WalkS);
	// The handset's swing (pure): its angle (radians, about the hook) T seconds after it shows.
	SIGNAL47_API double SwingAt(double T);

	// ---- play ----
	SIGNAL47_API void StepFrame(US47Main* M, double Dt);   // once a frame of Freeform play (FS47WeekCase::Step)
	// The night shape's arrival (S47NightShape.cpp): the player on its Seat as it wants, its night and hours, the anchor free, the book willing.
	SIGNAL47_API bool MayArrive(US47Main* M, EAct A, int32 Night, double HourOfDay);
	SIGNAL47_API const TCHAR* HoldingNow();                // the id of the act up now (nullptr: none)
	SIGNAL47_API bool ShownAt(FVector& Out);                // where the act up now is drawn (scene), once it has shown
	SIGNAL47_API bool ShownAct(EAct& OutAct, FVector& OutAt); // the same, and which row it is (NEAR-ONE-20261204: S47OneNear reads it)
	SIGNAL47_API bool StageScene(US47Main* M, EAct A, FVector& Out); // its Stage in the area shown (false without a world or out of it)
	SIGNAL47_API void ResetSession();
	// N-41 (s47.hide.Checked): the hides counted apart (the desk 0, the nook 1; -1 not a hide act), and whether the tall one comes in to
	// check the hide (pure): only from night 17, only where it has stood for the player before (UsedBefore[SpotNow] at least 1).
	inline constexpr int32 HideSlots = 2;
	inline constexpr double CheckInM = 1.2;    // into the room toward the hide
	inline constexpr double CheckClearM = 1.0; // never nearer the hide's Seat than this (the desk, the card index)
	inline constexpr double CheckBodyM = .35;  // kept off what the room's collision has in the way
	inline constexpr double CheckLowM = .5;    // its head this far down
	inline constexpr double CheckWalkS = 2.6, CheckLowS = .9, CheckHoldS = 2.0; // coming in, lowering, standing
	SIGNAL47_API bool CheckedOn();             // s47.hide.Checked
	SIGNAL47_API int32 HideSlot(EAct A);
	SIGNAL47_API bool ChecksHide(TArrayView<const int32> UsedBefore, int32 SpotNow, int32 Night);
	SIGNAL47_API double CheckInOf(const FVector2D& Stage, const FVector2D& Seat, double SeeMin); // how far in, by the table alone: kept Max(CheckClearM, SeeMin) off the hide
	SIGNAL47_API int32 HidCount(int32 Slot);    // the times the tall one has stood at this hide in this game
	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& O);

	// N-53 (s47.anchor.InspectorCar, 1; NETTENE night 25, road:wagon23's row "25 the inspector's car at the wagon"): the county
	// inspector's car stands by wagon 23, CarSideM toward the highway from the anchor's Stage, nose to the wagon. Night 25: it comes with
	// the act (the moment the light searching round the wagon shows, out of view as the act shows), the driver's door open, the cab lit
	// (one point light, no shadow), the set's static from the car placed in 3D (radio_static, in earshot) and now and then a breath of
	// voice through it (alienRadio, short, low); nobody there; the searching light circles both cars. Nights 26-28 (only if the act
	// showed on 25 in this game: the act's own saved night, nothing new saved): the car still there, its door shut, dark and silent.
	// Night 29 on: gone. His notebook lies open on the ground by the driver's door, 25-28: his two lines, and under them four in another
	// hand about him, the last pointing at the player (InspectorNote). The same district model as the wagon (fairheaven_sw84, body and
	// door), painted dark; a walk collider "ff:inspector23" while it stands. 0: nothing of it (exactly as before).
	enum ECarPart : uint32 { CarBody = 1, CarDoorOpen = 2, CarDoorShut = 4, CarCabin = 8, CarRadio = 16, CarNote = 32 };
	inline constexpr int32 InspectorNight = 25, InspectorLastNight = 28;
	inline constexpr double CarSideM = 7, CarAlongM = 2.5, CarSlant = .35; // road-local offset from the Stage; turned off square
	inline constexpr double CarRadioM = 55, CarVoiceM = 35;                // the static heard within, the voice within
	SIGNAL47_API bool InspectorCarOn();                                     // s47.anchor.InspectorCar
	SIGNAL47_API bool CarShown(int32 Night, bool bAct25Shown);              // 25 only with the act, 26-28 standing; never 24 nor 29
	SIGNAL47_API bool CarDoorIsOpen(int32 Night);                           // only night 25
	SIGNAL47_API uint32 CarParts(bool bOn, int32 Night, bool bAct25Shown);  // ECarPart flags; 0 with the switch off
	SIGNAL47_API bool Act25Shown(int32 Seed);                               // the wagon's searching light showed on night 25 in this game
	SIGNAL47_API void InspectorNote(FString& OutHis, FString& OutOther);    // the notebook's two hands (player text)
	SIGNAL47_API bool InspectorCarRoad(double& OutX, double& OutZ);         // where it stands, road-local
	SIGNAL47_API void MarkAct25Shown(int32 Seed);                           // (F10) as if the act had shown on 25 in this game

	// N-60 (s47.anchor.CairnSouth, 1; NETTENE night 28: "the choice: stand where he stood, or keep away. The price: the pale one from the
	// south"). Night 28, once road:cairn_rise is over (whatever its verdict), the player on foot walks right up to the
	// cairn (within SouthReachM of the anchor's Stage, where Reyes stood): the pale one stands SouthNearM to SouthFarM south of the cairn
	// on the slope (road-local +z; its feet traced down to the ground), turned to the player, two glints, a faint cold rim behind it. It
	// comes only on a frame its spot is out of the view (HiddenDeg), and stands only while it is not looked at: looked away, its head
	// turns after the player. After SouthSeenS in the player's gaze (within GlanceDeg, a clear line) it is gone, and the lamp flickers
	// (the flashlight's own Flicker/FlickerOut, and the nearness it gave S47OneNear while it stood, which FS47GearFlicker reads). Never
	// nearer the player than SouthMinM (placed so, and gone the moment the player comes nearer); no touch, no taking, no text. Its gaze
	// line "road:cairn_south" is a figure's (Kind "figure", within 40 m), so N-42's mirror at the engine start counts the night a near
	// one. Once a game: the night it stood is saved with the acts (Continue keeps it); the player who walks off (SouthLeaveM from the
	// cairn), or whose play stops (out of play, the switch 0), before ever glancing at it gets it back for later, and no gaze line is
	// written for it then (the watcher ends quietly). 0: nothing of it (exactly as before).
	enum class ESouth : uint8 { None, Stands, Gone };
	inline constexpr int32 SouthNight = 28;
	inline constexpr double SouthReachM = 4, SouthNearM = 10, SouthFarM = 14, SouthMinM = 8, SouthSeenS = 1.5, SouthLeaveM = 30;
	SIGNAL47_API bool CairnSouthOn();                                         // s47.anchor.CairnSouth
	// Pure: due on night 28 only, only once the act on the rise is over, only within SouthReachM of the cairn's Stage.
	SIGNAL47_API bool SouthDue(int32 Night, bool bRiseOver, double DistToStage);
	// Pure: how far south of the Stage it stands (SouthNearM + Pick01 of the span, pushed farther, up to SouthFarM, until it is at least
	// SouthMinM from the player; both points road-local x, z).
	SIGNAL47_API double SouthAlong(const FVector2D& Stage, const FVector2D& Player, double Pick01);
	// Pure: the next phase. None -> Stands only when due, not yet had this game and out of view; Stands -> Gone after SouthSeenS looked
	// at, or the player nearer than SouthMinM, or the night over, or the player gone off (bLeft: off the land or SouthLeaveM from the
	// cairn); Gone stays Gone (once a game). Walked off never having glanced at it (bLeft, !bGlanced): Stands -> None, given back.
	SIGNAL47_API ESouth SouthNext(ESouth Now, bool bDue, bool bHad, bool bOutOfView, double LookedS, double PlayerM, bool bNightOver, bool bLeft, bool bGlanced);
	SIGNAL47_API bool SouthHasBody(ESouth Now);                                // only while it stands
	SIGNAL47_API bool SouthHad(int32 Seed);                                    // it has stood in this game (saved)
	SIGNAL47_API void MarkRiseShown(int32 Seed, bool bForgetSouth);             // (F10) as if the act on the rise had shown on 28 in this game
	// Lines "ok/FAIL cairn south: ..." (its night, the act over, the reach, the place south and never under 8 m, the phases, save/load).
	SIGNAL47_API bool CairnSouthSelfTest(TArray<FString>& Lines);

	// Lines "ok/FAIL anchor acts: ..." (the list, the nights and hours, near contact, cap and rest, cost, the walk, the swing, save/load, N-41's check).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
	// Lines "ok/FAIL inspector car: ..." (N-53: its nights, its door, its parts, the switch, the note's words, the circle round both, save/load).
	SIGNAL47_API bool InspectorCarSelfTest(TArray<FString>& Lines);
}
