#pragma once
// STAFF ROOM (8 Dec 2026, the owner's answer: the staff room in the parts room, a physical time clock where the shift starts and ends,
// a small window to the rear yard; "info about Caliche and the world, the visitors are normal to them and they have started taking
// precautions... a bit of dark humour"). Owner rule, later the same day: models and look are the same in every mode, only gameplay
// differs. So two layers:
//
//  A. THE ROOM (look, s47.look.StaffRoom, default 1; 0 is today's parts room and solid west wall exactly, in every mode).
//     FS47MidnightBackrooms::BuildRear builds it with its own Box, parts list, tag and light circuit (BuildRoom below), wherever the
//     back rooms are built (the Night Shift station, the county desk, the Dead Air County errand). The parts room (X 7965.76..7972.975,
//     Z 2078.04..2087.855, floor 6.158, web metres) is divided by a row of lockers into the staff room (west) and the parts store
//     (east), with a loop round the row. Placeholders with named anchors; the modelled lockers, time clock and EXIT light
//     (caliche_lift: lockers, time_clock, exit_light; paths in Config/NightShift/staffroom.json "models") drop in where the cubes stand.
//     The readable items (Config/NightShift/staffroom.json) are read through the back rooms' fixture hooks (SpotBase and up), in every
//     mode; outside a Night Shift night the room reads as after the contract (night 15, no audit, no death notices).
//  B. NIGHT SHIFT GAMEPLAY (s47.caliche.StaffRoom, default 1, and the look on; older scripted routes see 0), FS47MidnightStaffRoom:
//     the shift opens at the time clock and the day driver waits for the punch out; the end locker hides the clerk by the hide rooms'
//     rules (no latch); S6's window glimpse stands outside the staff window.
//
// Hooks (all marked "STAFF ROOM"): S47MidnightBackrooms.cpp (the west wall, BuildRoom in place of DressParts, the fixture hooks,
// anchors), S47MidnightStation.cpp (member, start, teardown, locker prompt and use, sight, the hunt step, the leaper, hide switch,
// self-test, the guest's fixtures), S47MidnightShift.cpp (night start, objective, prompt and use, clock in, the ride, hands),
// S47MidnightLink.cpp (the guest reads locally), S47MidnightGlimpse.cpp (the window spot), S47MidnightTest.cpp (routes, waypoints round
// the row, night-all punches), Signal47.Build.cs (stages Config/NightShift), Scripts/caliche-shift-test.py (routes).
#include "CoreMinimal.h"

class US47Main;
class UStaticMeshComponent;
struct FS47Rect;

namespace S47MidnightStaffRoom
{
	// The look (every mode, no command-line rule) and the Night Shift gameplay (the look, the switch, and not an older route: any
	// -S47Midnight* or -S47CountyPair* flag sees 0 unless the route is -S47MidnightStaffRoomTest, -S47MidnightNightAllTest or
	// -S47StaffRoom is given).
	bool LookOn();
	bool On();

	// Web metres. Floor is the service-bay floor the parts room shares.
	inline constexpr double Floor = 6.158, West = 7965.76, East = 7972.975, South = 2078.04, North = 2087.855;
	inline constexpr double WallOut = 7965.60, Divide = 2077.975;
	// The locker row (the divider): the time-clock board at its south end, six single lockers, the double (the hiding place) at the
	// north end. Fronts face west into the staff room. The double has its own back and sides so the clerk fits inside it.
	inline constexpr double RowX0 = 7969.30, RowX1 = 7969.75, BoardZ0 = 2081.00, LockersZ0 = 2081.90, LockerW = .45, DoubleZ0 = 2084.60, RowZ1 = 2085.50;
	inline constexpr double DoubleBack = .06, DoubleSide = .02;
	inline constexpr int32 SingleLockers = 6;
	// The window in the west wall: wire glass 0.9 x 1.0 m, sill 1.10 m over the floor (an eye at 1.62 m sees down into the yard).
	inline constexpr double WindowZ0 = 2083.60, WindowZ1 = 2084.50, WindowSill = 1.10, WindowHead = 2.10;
	// Where a figure stands outside to be seen through it: 1.8 m out from the wall, in line with the window's middle.
	inline const FVector2D WindowOutside(7963.80, 2084.05);
	// Reach and facing for the room's things (horizontal), and how long still inside the locker counts as quiet.
	inline constexpr double Reach = 1.70, FacingDot = .93, LockerQuietAfter = 2.0, HunterAtLocker = .60;
	// The back rooms' fixture index of the first readable spot (washroom fixtures are 0..3).
	inline constexpr int32 SpotBase = 100;
	// INTEGRATOR (wave 3A): the parts store's racks east of the row and their blocks. False (D320): 3A's shelving owns them
	// (FS47MidnightBackrooms::DressPartsShared); the core-returns cage is the staff room's either way.
	inline constexpr bool OwnPartsStore = false;

	bool InRoom(const FVector2D& P);
	bool StaffSide(const FVector2D& P);
	// The floor obstacles this room adds (web metres, walk and hunter blocks).
	struct FBlock { double X0, X1, Z0, Z1; const TCHAR* Id; };
	TArray<FBlock> Blocks();
	TArray<FS47Rect> Rects();
	// Named anchors: Stand (where the clerk stands, Y the floor) and Aim (the thing, three metres). False for an unknown name.
	bool Anchor(FName Key, FVector& Stand, FVector& Aim);
	// MODELS5 (s47.look.GasModels.Lockers / .TimeClock, every mode): the same anchors for a given look (pure): with the modelled row the
	// end locker is the single hero unit (its front and inside stand at HeroZ), with the modelled clock the clock and its racks sit on the
	// board's west face (ClockZ, RackInZ, RackOutZ). Anchor() asks this with what shows now (0: today's anchors exactly).
	bool AnchorFor(FName Key, bool bLockerModel, bool bClockModel, FVector& Stand, FVector& Aim);
	bool LockersModelShows();
	bool ClockModelShows();
	// The modelled row (ten units of 0.36 m from LockersZ0 to RowZ1, the hero unit at the north end) and its hide: the clerk (radius
	// 0.27) does not fit the hero's 0.357 m, so while inside its walk radius is HeroRadius and its eye the modeller's camera point.
	inline constexpr double UnitW = .36, UnitPivotX = RowX0 + .225, HeroZ0 = RowZ1 - UnitW, HeroZ = RowZ1 - UnitW * .5;
	inline constexpr double HeroInsideX = RowX0 + .15, HeroRadius = .12, HeroEye = 1.50, HeroWall = .02, HeroDoorOpenDeg = 105.;
	// The modelled clock on the board's west face (RowX0), between BoardZ0 and LockersZ0: the clock's dial centre, the IN rack south
	// of it, the OUT rack north (0.30 m either side, as the modeller's rack offset), the racks' foot over the floor.
	inline constexpr double ClockZ = 2081.40, ClockUp = 1.45, RackInZ = ClockZ - .30, RackOutZ = ClockZ + .30, RackUp = 1.02;
	inline constexpr double ClockPlateW = .284, RackW = .112;
	// The walk blocks for a look: Blocks() (today's row and the double) or, with the modelled row, one block for the board and nine units
	// and the hero unit's back and two sides (each HeroWall thick)
	TArray<FBlock> BlocksFor(bool bLockerModel);
	TArray<FS47Rect> RectsFor(bool bLockerModel);
	// The clock's hands (pure): clockwise degrees from twelve for a time in hours (0..24), and the hand's turn in the clock's Unreal frame
	// (about local Y, the axis out of the dial: the tip from straight up to (sin v, 0, cos v)); the lever's turn about local X for the
	// modeller's Blender angle (rest -25, pulled 30); the punch's legs (0 rack to throat, 1 down into the slot, 2 up out of it, 3 to the
	// other rack, 4 done) and the lever (degrees, Blender) at T seconds after the punch.
	void ClockHandAngles(double Hours, double& HourDeg, double& MinuteDeg);
	FQuat ClockHandQuat(double ClockwiseDeg);
	FQuat ClockLeverQuat(double BlenderDeg);
	void PunchPose(double T, int32& Leg, double& K, double& LeverDeg);
	inline constexpr double PunchSeconds = 1.60;
	// The hands (every mode: the game's time; called from the reading hook and the Night Shift step) and the punch's motion
	void StepClock(class US47Main* M);
	// SIGNS-20261208: the game's time in hours as the hands show it (Night Shift's shift clock, 9:57 PM before the punch in; Freeform's
	// world clock; else ten at night): the shop's neon clock keeps the same time
	double GameClockHours(class US47Main* M);
	void StartPunch(bool bToIn);
	const TArray<FName>& AnchorNames();
	// The parts room's west wall with the window cut out: pieces (Z0, Z1, Bottom, Top), from the footing to the coping.
	struct FWallPiece { double Z0, Z1, Bottom, Top; };
	TArray<FWallPiece> WestWallPieces(double Footing, double Top);
	// Sight through the window, standing (eye 1.62 m) at EyeX, to a figure at FigureX (on the window's line) on ground GroundY with its
	// head HeadHeight up: how far above the sill the lines to its head and to its shoulders (0.28 m lower) pass in the wall's outer face
	// (metres; negative: hidden by the wall).
	void SightOverSill(double EyeX, double FigureX, double GroundY, double HeadHeight, double& HeadOver, double& ShoulderOver);

	// ---- A. the room, built by the back rooms ----
	struct FBuilder
	{
		TFunction<UStaticMeshComponent*(const FVector&, const FVector&, const TCHAR*, bool)> Box;   // centre, size (three metres), material, solid
		TFunction<USceneComponent*(const TCHAR*, const FVector&, double, float)> Label;           // words, at, yaw, size cm
		TFunction<void(double, double, double, double, const FString&)> Block;                     // walk block, id suffix
		TFunction<UStaticMeshComponent*()> Mesh;                                                   // an empty registered part
		TFunction<void(const FVector&, double, float)> Tube;                                       // a tube fitting on the parts-room circuit
	};
	void BuildRoom(const FBuilder& B);
	// The parts store's two code racks with their walk blocks (BuildRoom with OwnPartsStore; D320: else the back rooms' fallback when 3A's
	// shelving meshes are not in this copy, its blocks then named "fallback-" and not counted as the room's own), and the core-returns cage.
	void BuildPartsRacks(const FBuilder& B);
	void BuildCoreReturns(const FBuilder& B);
	// The room as the back rooms built it (its locker door, card and glass alive); Forget on the back rooms' Stop.
	bool Built();
	void Forget();
	// MODELS5 review: the room's EXIT sign I (0 over door 6, 1 over the stair head) for the back rooms' EmergencySwap (.Emergency): the
	// modelled sign's pivot (three metres) and yaw, and the cube and words it stands for. False when the room is not built.
	bool ExitSign(int32 I, FVector& Three, double& Yaw, TArray<USceneComponent*>& Olds);
	struct FHandles { TWeakObjectPtr<UStaticMeshComponent> LockerDoor, Card, Glass; };
	const FHandles& Handles();
	void PoseLockerDoor(double Open);
	void PoseCard(bool bIn);
	// Reading (the back rooms' fixture hooks): the spot looked at (SpotBase and up, INDEX_NONE), its prompt, opening it.
	int32 SpotAtView(const FVector& EyeUE, const FVector& ForwardUE);
	FString SpotPrompt(int32 Fixture);
	bool OpenSpot(US47Main* M, int32 Fixture);
	bool IsClockSpot(int32 Fixture);
	// Night Shift sets this: no reading while a hunt is on (a paper would pause it).
	void SetReadingBlocked(bool bBlocked);

	// S6 call point: with the gameplay on and the clerk on the staff side, a window glimpse stands outside the staff window instead:
	// the nearest of four spots 1.8 to 4.2 m out where a 1.55 m head shows over the sill from the table (the yard's ground at runtime).
	bool WindowGlimpseSpot(const FVector2D& Clerk, FVector2D& InOut);
	bool IsWindowSpot(const FVector2D& P);
	// The ride waits for the punch out: only with the gameplay on and punched in.
	bool RideHeld(bool bActive, bool bPunchedIn, bool bPunchedOut);

	// ---- the writing (Config/NightShift/staffroom.json) ----
	struct FPencil { int32 From = 1; FString IfDead; bool bAudit = false; FString Text; };
	struct FNote
	{
		FString Id, Spot, Title, Body;
		int32 From = 1, To = 15;
		FString IfDead, UnlessDead;
		bool bAudit = false;
		TArray<FPencil> Pencil;
	};
	// Tonight (Night Shift's own night) or, in every other mode, the room as after the contract: night 15, no audit, no death list.
	struct FNight { int32 Night = 15; TArray<FString> Dead; bool bAudit = false; };
	struct FData
	{
		TArray<FNote> Notes;
		TMap<FString, FString> Views, Models;
		FString Error;
	};
	const FData& Data();
	bool Shows(const FNote& Note, const FNight& Night);
	TArray<FString> PencilFor(const FNote& Note, const FNight& Night);
	TArray<const FNote*> NotesAt(const FString& Spot, const FNight& Night);
	// Player text rules: the banned words, the two digits, and a word limit. Empty: fine; else why not.
	FString TextFault(const FString& Text, int32 MaxWords);
	FNight& Tonight();

	void SelfTest(TFunctionRef<void(bool, const FString&)> Check);
#if !UE_BUILD_SHIPPING
	// -S47MidnightStaffRoomTest (route staff-room): true while the route owns the test step. Close (passed from inside
	// S47MidnightTest::Step, a friend of the shift): Close(true) puts the shift at the close; Close(false) says whether it is there.
	bool RouteStep(US47Main* M, double Dt, TFunctionRef<bool(bool)> Close);
	// -S47Freeform -S47FreeformTest -S47StaffRoomFreeformTest (route staff-room-freeform), from FS47FreeformTest::Step.
	bool FreeformRouteStep(US47Main* M, double Dt, TFunctionRef<void(bool, const FString&)> Finish);
#endif
}

class FS47MidnightStaffRoom
{
public:
	FS47MidnightStaffRoom() = default;
	~FS47MidnightStaffRoom();
	FS47MidnightStaffRoom(const FS47MidnightStaffRoom&) = delete;
	FS47MidnightStaffRoom& operator=(const FS47MidnightStaffRoom&) = delete;

	// After the back rooms: active when the gameplay is on and the room is built. Current() is the active one (null otherwise).
	void Start(US47Main* Main);
	void Stop();
	static FS47MidnightStaffRoom* Current();
	bool Active() const { return bActive; }
	class AS47Walker* Clerk() const;

	// The shift's start: records tonight for the notes; with the gameplay active and not the guest's county floor, puts the clerk at
	// the clock (the card waits in the rack) and returns true (the shift does not open the card).
	static bool SendToClock(US47Main* Main, int32 Night, const TArray<FString>& ClosedAccounts, bool bAudit, bool bCountyFloor);
	bool ClockInReach() const;
	void PunchIn();
	void PunchOut();
	bool PunchedIn() const { return bPunchedIn; }
	bool PunchedOut() const { return bPunchedOut; }
	static bool HoldsRide();
	static FString Objective(bool bTimecard, bool bClose);
	// The shift's poster print or pest carrier is in the clerk's hands (set each step).
	static void SetHandsBusy(bool bBusy);

	// The end locker. bThreats: a hunt is on (reading is blocked meanwhile); bHideOk: the hide rooms are on and the hands are empty.
	FString Prompt(bool bThreats, bool bHideOk) const;
	bool Use(bool bThreats, bool bHideOk);
	bool InLocker() const { return bInLocker; }
	// bPlace: put the clerk at the locker front (false: the clerk walked out and stays where it is).
	void LeaveLocker(bool bQuiet, bool bPlace = true);
	// Each station step: out of the locker when the hide rooms go off (a partner, the switch) or the clerk walks out of it.
	// Dt: the time in the locker (quiet after LockerQuietAfter) counts here, every step, not only while the hunter is at it.
	void Step(bool bHideActive, double Dt);

	// The hunter at the end locker (called each hunt step). Busy: it stands at the locker (it does not walk); Found: it opened the
	// locker with the clerk inside (the clerk is out; the station strikes). OutYaw: where it faces while busy (degrees, web x/z).
	enum class EHunter : uint8 { None, Busy, Found };
	EHunter StepHunter(double Dt, const FVector2D& Hunter, double SinceSeen, const FVector2D& SeenAt, double& OutYaw);
	// TAKE-FX: the hunter stands at the clerk's locker listening (it chose not to try the door; it moves on when the listen is over)
	bool HunterListening() const { return bActive && bInLocker && HunterPhase == 1; }
	void HuntEnds();
#if !UE_BUILD_SHIPPING
	TOptional<double> TryRollForTest;
#endif
	double InLockerForTest() const { return InLockerFor; }

private:
	void Clear();
	bool FacingLocker() const;
	void EnterLocker();
	void Sound(const TCHAR* Name, float Gain, float Rate, const FVector& At) const;

	TWeakObjectPtr<US47Main> M;
	bool bActive = false, bPunchedIn = false, bPunchedOut = false, bInLocker = false, bAwaitingPunch = false;
	double InLockerFor = 0.;
	// The hunter at the locker this visit: 0 away, 1 listening, 2 opening; checks this hunt (at most FS47MidnightHide::MaxChecksPerRoom).
	int32 HunterPhase = 0, HunterChecks = 0;
	double HunterClock = 0.;
	bool bHunterTried = false, bHunterSeen = false;
	// MODELS5: in the modelled hero unit (the walk radius and eye given back on the way out)
	bool bInHero = false;
	double SavedRadius = .27, SavedEye = 1.62;
};
