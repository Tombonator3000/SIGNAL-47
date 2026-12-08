#pragma once
// STAFF ROOM (8 Dec 2026, the owner's answer: the staff room in the parts room, a physical time clock where the shift starts and ends,
// a small window to the rear yard; "info about Caliche and the world, the visitors are normal to them and they have started taking
// precautions... a bit of dark humour"). s47.caliche.StaffRoom, default 1; 0 is today's parts room and today's shift start exactly.
//
// Night Shift only (FS47MidnightStation builds it, nothing else does): the station keeps every placement and look in SARO, Dead Air
// and every other mode. The parts room (X 7965.76..7972.975, Z 2078.04..2087.855, floor 6.158, web metres) is divided by a row of
// lockers into the staff room (west) and the parts store (east), with a loop round the row: the stair, the staff room, the north
// passage, the parts store, door 6 to the bay. Everything here is code-built placeholders with named anchors, so the modelled
// lockers, time clock and EXIT light (caliche_lift: lockers, time_clock, exit_light; paths in Config/NightShift/staffroom.json
// "models") drop in where the cubes stand.
//
//  - The time clock: with the switch on the night opens in the staff room at the clock, not on the timecard. The same card opens at
//    the clock ("Punch in at the time clock"), "Clock in" punches it. At the close the day driver waits for the punch out.
//  - The readable items (Config/NightShift/staffroom.json): notices, poster, swap sheet, coffee fund, lost and found, the chart of
//    how to tell, calendar, insurance rider, the radio's flyer, the observatory's notice and card, a clipping, postcards, the
//    previous night clerk's note. They change over the contract (by night, by the locals' county death notices, by the audit).
//  - The end locker: a hiding place by FS47MidnightHide's rules without a latch: the hunter that reaches its front tries it with
//    TryChance (still for a while inside counts as quiet, seen going in is no hiding); tried, it is opened and the clerk found.
//  - The window to the rear yard: a call point for S6 glimpses (WindowGlimpseSpot) and S3 (WindowSees).
//
// Hooks (all marked "STAFF ROOM"): S47MidnightStation.cpp (member, start, teardown, power, prompt and use, sight, the hunt step,
// self-test), S47MidnightShift.cpp (night start, objective, prompt and use, clock in, the ride), S47MidnightBackrooms.cpp (the west
// wall with the window, the parts dressing), S47MidnightGlimpse.cpp (the window spot), S47MidnightTest.cpp (the route),
// Signal47.Build.cs (stages Config/NightShift), Scripts/caliche-shift-test.py (route staff-room).
#include "CoreMinimal.h"

class US47Main;
class UStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;
struct FS47Rect;

namespace S47MidnightStaffRoom
{
	// The switch. Older scripted routes (any -S47Midnight* or -S47CountyPair* flag) see 0 unless the route is this one
	// (-S47MidnightStaffRoomTest), night-all (-S47MidnightNightAllTest) or -S47StaffRoom is given.
	bool On();

	// Web metres. Floor is the service-bay floor the parts room shares.
	inline constexpr double Floor = 6.158, West = 7965.76, East = 7972.975, South = 2078.04, North = 2087.855;
	inline constexpr double WallOut = 7965.60, Divide = 2077.975;
	// The locker row (the divider): the time-clock board at its south end, six single lockers, the double (the hiding place) at the
	// north end. Fronts face west into the staff room.
	inline constexpr double RowX0 = 7969.30, RowX1 = 7969.75, BoardZ0 = 2081.00, LockersZ0 = 2081.90, LockerW = .45, DoubleZ0 = 2084.60, RowZ1 = 2085.50;
	inline constexpr int32 SingleLockers = 6;
	// The window in the west wall: wire glass 0.9 x 0.6 m, sill 1.55 m over the floor.
	inline constexpr double WindowZ0 = 2083.60, WindowZ1 = 2084.50, WindowSill = 1.55, WindowHead = 2.15;
	// Where a figure stands outside to be seen through it: the sill is about 2.3 m over the yard, so it stands back in the yard.
	inline const FVector2D WindowOutside(7961.70, 2084.05);
	// Reach and facing for the room's things (horizontal), and how long still inside the locker counts as quiet.
	inline constexpr double Reach = 1.70, FacingDot = .93, LockerQuietAfter = 2.0, HunterAtLocker = .60;

	bool InRoom(const FVector2D& P);
	bool StaffSide(const FVector2D& P);
	// The floor obstacles this room adds (web metres, walk and hunter blocks).
	struct FBlock { double X0, X1, Z0, Z1; const TCHAR* Id; };
	TArray<FBlock> Blocks();
	TArray<FS47Rect> Rects();
	// Named anchors: Stand (where the clerk stands, Y the floor) and Aim (the thing, three metres). False for an unknown name.
	bool Anchor(FName Key, FVector& Stand, FVector& Aim);
	const TArray<FName>& AnchorNames();
	// The parts room's west wall with the window cut out: pieces (Z0, Z1, Bottom, Top), from the footing to the coping.
	struct FWallPiece { double Z0, Z1, Bottom, Top; };
	TArray<FWallPiece> WestWallPieces(double Footing, double Top);
	// S6 call point: with the clerk on the staff side, a window glimpse stands outside the staff window instead (true, InOut set).
	bool WindowGlimpseSpot(const FVector2D& Clerk, FVector2D& InOut);
	bool IsWindowSpot(const FVector2D& P);
	// S3 call point: whether a figure standing at P (outside) shows through the staff window from the room.
	bool WindowSees(const FVector2D& P);
	// The ride waits for the punch out: only with the room built and punched in.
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
	struct FNight { int32 Night = 1; TArray<FString> Dead; bool bAudit = false; };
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
	// -S47MidnightStaffRoomTest: punch in at the clock, read the board, hide in the locker and come out, look out of the window.
	// True while the route owns the test step.
	bool RouteStep(US47Main* M, double Dt);
#endif
}

class FS47MidnightStaffRoom
{
public:
	FS47MidnightStaffRoom() = default;
	~FS47MidnightStaffRoom();
	FS47MidnightStaffRoom(const FS47MidnightStaffRoom&) = delete;
	FS47MidnightStaffRoom& operator=(const FS47MidnightStaffRoom&) = delete;

	// Built at the station's start when the switch is on; Current() is the built room (null otherwise).
	void Start(US47Main* Main);
	void Stop();
	static FS47MidnightStaffRoom* Current();
	bool Active() const { return bBuilt; }
	void Power(bool bOn);

	// The shift's start: with the room built (not the guest's county floor), the clerk is put at the clock, the card waits in the
	// rack and true is returned (the shift does not open the card). Also records tonight's night, dead locals and audit for the notes.
	static bool SendToClock(US47Main* Main, int32 Night, const TArray<FString>& ClosedAccounts, bool bAudit, bool bCountyFloor);
	bool ClockInReach() const;
	void PunchIn();
	void PunchOut();
	bool PunchedIn() const { return bPunchedIn; }
	bool PunchedOut() const { return bPunchedOut; }
	static bool HoldsRide();
	// The objective for the timecard stage and the close (empty: the shift's own).
	static FString Objective(bool bTimecard, bool bClose);

	// The room's other things: read, hide, look out. bThreats: a hunt is on (only the locker); bHideOk: the locker may be used.
	FString Prompt(bool bThreats, bool bHideOk) const;
	bool Use(bool bThreats, bool bHideOk);
	bool InLocker() const { return bInLocker; }
	void LeaveLocker(bool bQuiet);

	// The hunter at the end locker (called each hunt step). Busy: it stands at the locker (it does not walk); Found: it opened the
	// locker with the clerk inside (the clerk is out; the station strikes). OutYaw: where it faces while busy (degrees, web x/z).
	enum class EHunter : uint8 { None, Busy, Found };
	EHunter StepHunter(double Dt, const FVector2D& Hunter, double SinceSeen, const FVector2D& SeenAt, double& OutYaw);
	void HuntEnds();
#if !UE_BUILD_SHIPPING
	TOptional<double> TryRollForTest;
	int32 ReadsForTest = 0;
#endif

private:
	enum class ESpot : uint8 { Board, Calendar, Clock, Fridge, Coffee, Radio, Table, LostFound, Kit, Window, Locker, Count };
	static const TCHAR* SpotId(ESpot Spot);
	static FName SpotAnchor(ESpot Spot);
	ESpot Facing() const;
	void OpenSpot(ESpot Spot);
	void OpenNote(ESpot Spot, int32 Index);
	void EnterLocker();
	UStaticMeshComponent* Box(const FVector& Centre, const FVector& Size, const TCHAR* Material, bool bTrace = false, int32 Group = INDEX_NONE);
	void Label(const TCHAR* Words, const FVector& At, double Yaw, float Cm);
	void Build();
	void BuildPartsStore();
	void DropInModels();
	void PoseLockerDoor(double Open);
	void PoseCard(bool bIn);
	void Sound(const TCHAR* Name, float Gain, float Rate, const FVector& At) const;

	TWeakObjectPtr<US47Main> M;
	bool bBuilt = false, bPunchedIn = false, bPunchedOut = false, bInLocker = false, bAwaitingPunch = false;
	TArray<TWeakObjectPtr<USceneComponent>> Parts;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Groups[3]; // placeholders a model replaces: lockers, time clock, EXIT lights
	TWeakObjectPtr<UStaticMeshComponent> LockerDoor, Card;
	TWeakObjectPtr<UPointLightComponent> Lamp;
	double InLockerFor = 0.;
	// The hunter at the locker this visit: 0 away, 1 listening, 2 opened; checks this hunt (at most FS47MidnightHide::MaxChecksPerRoom).
	int32 HunterPhase = 0, HunterChecks = 0;
	double HunterClock = 0.;
	bool bHunterTried = false, bHunterSeen = false;
};
