#pragma once

#include "CoreMinimal.h"
#include "S47Drive.h"
#include "S47EngineSound.h"
#include "S47Json.h"
#include "S47Legs.h"
#include "S47Trouble.h"
#include "S47Truck.h"
#include "S47TripRadio.h"
#include "S47Walker.h"
#include "UObject/Object.h"
#include "S47World.generated.h"

class US47Main;
class FS47RoadArea;
class FS47OldRoad;
struct FS47Rect;

/** World.startTrip's options: perMetre (the clock's skip per metre driven), onArrive, onStart, at
 *  (start there, not where the truck stands), legs and places (what the trip may pass through),
 *  free (the developer menu: the trucks go back after it), hint (said once on coming into the area
 *  where the truck is to be left), leg (start in this leg's area). */
struct FS47TripOpts
{
	double PerMetre = 0;
	TFunction<void()> OnArrive, OnStart;
	TOptional<FVector> AtPos;
	double AtHeading = 0;
	TArray<FString> Legs;
	bool bFree = false;
	FString Hint;
	FString Leg;
	TArray<FString> Places;
};

// world/World.ts: the areas and the trips between them. The areas are SARO (with the motel and
// the antenna field), the road (with the diner and the town), STATION 01, room 6 and the old road
// to Roswell; each lies far from the others in the one scene (AS47Web holds them all). Entering
// an area shows it, hides the others and gives the player its walk zones.
//
// The trips: the truck is driven from one place to another the whole way (drive/legs.ts). Each
// area it passes through is a leg with its own copy of the truck and its own controller; where
// two areas meet on a road the truck is handed from one to the next between two frames. The
// drive runs where the camera is placed, in the walker's tick (Frame, through the walker's
// CameraOverride), so the cab and the view move in the same frame.
UCLASS()
class SIGNAL47_API US47World : public UObject
{
	GENERATED_BODY()

public:
	/** The deps (main.ts); also wires the truck into the game: its keys in the cab, the yard's
	 *  'truck' and the station's 's1truck', the walker's camera and the test flags. */
	void Init(US47Main* InM);
	/** Native garage corridor/floor/footprint check; does not move the player or owned vehicles. */
	bool AuditEastWingDrive(TArray<FString>& Lines);
	virtual void BeginDestroy() override;

	FString Area = TEXT("saro");
	bool bDriving = false;
	// Personal arrival vehicle borrows the drive/cab, never the service odometer or body.
	bool bCommuteVehicle = false;
	void BeginCommute(const S47J::FObj& SavedCar = nullptr);
	void FinishCommute();
	/** STORY-DRIVE-OWN-CAR-20261113: a Story night's wagon let go without parking anything (the night stopped, or the drive could not
	 *  start): the cab and rigs are the truck's again and no second vehicle is kept. SARO 07's own pose is not touched. */
	void EndPersonalVehicle();
	void SetArrivalServiceWaiting(bool bVisible);
	void SetPersonalPark(const FVector& Position, double Heading, bool bVisible, const FString& WalkArea = TEXT("saro"), bool bService = false);
	bool PersonalTransport() const { return bPersonalTransport; }
	bool PersonalUnlocked() const;
	FString PersonalPlace() const;
	FVector PersonalPosition() const;
	double PersonalHeading() const;
	FString ServicePlace() const;
	FVector ServicePosition() const;
	double ServiceHeading() const;
	FString ServiceDescription(const FString& Place)const;
	S47J::FObj TransportSave() const;
	void RestoreTransport(const S47J::FObj& Saved);
	bool SelectTransport(bool bPersonal);
	/** The final courier journey uses the service truck; fetch it first if it was left elsewhere. */
	bool PrepareCourierTruck();
	/** Where the truck stands when nobody drives it ('saro', 'station01', 'motel', 'diner', or
	 *  'roswell': left on the old road); empty while it is out on a trip. */
	FString TruckAt = TEXT("saro");
	/** The area being driven in on a trip, or empty. */
	FString Leg;
	bool bBusy = false;

	// the hooks main.ts sets
	TFunction<void()> OnArriveStation, OnArriveSaro, OnGetIn, OnEnterRoom6, OnLeaveRoom6;
	/** The truck has been left on a place (any trip, the chapters' and the player's own). */
	TFunction<void(const FString&)> OnParked, OnEnter;
	struct FChoice { FString Label; TFunction<void()> Use; };
	/** What the truck where it stands offers (main.ts asks the chapters): the chapter's drive, or
	 *  one of the player's own. Init sets main.ts's when nothing else has. */
	TFunction<FChoice(const FString& Place)> TruckChoice;
	/** Whether random trouble may come now (main.ts: the night, no cinematic). */
	TFunction<bool()> TroubleOk;
	/** The truck's radio (main.ts turnRadio: R, or Use while looking at it in the cab). Set by main.ts when the airwaves are made. */
	TFunction<void()> OnRadio;
	/** TRUCK-SWITCHES-20261118: a click on the radio's faceplate: on or off, the station kept (US47Main::RadioPower). */
	TFunction<void()> OnRadioPower;
	/** TRUCK-SWITCHES-20261118 (Tom: «radio OG CB må kunne slås av og på i bilen»): the CB under the dash is on (the default). Off,
	 *  nothing on 19 is heard in the cab (FS47FieldRadio::CbAtHand is false): the callers wait and try again, as when it is busy.
	 *  Not saved, as the truck's radio is not. CabCb: the click on the set, on or off, the squelch heard as it comes on. */
	bool bCbOn = true;
	bool CabCb();
	/** A new game or a Continue (US47Flow::StartGame): the CB back on; within a session it stays as the player left it. */
	void ResetCabSwitches() { bCbOn = true; }
	/** The night's own claims on Use in the cab before the trouble's key and getting out (main.ts
	 *  useCurrent: Chapter6.turnKey, truckTaken.useKey, the abduction's hold): true takes the press. */
	TFunction<bool()> OnCabUse;
	/** The night's other holds on the cab (main.ts): no getting out by Use (the truck on B's count,
	 *  the truck's warning on B: story/truckOnB.ts, truckTaken.ts); the way out offered with Q (in that
	 *  warning, and chapter six's door); held at the wheel on waking (the key not offered). */
	TFunction<bool()> CabStay, CabRunOffered, CabHeld;
	/** FATIGUE-COFFEE-20261114: a second choice in the cab (the alt key, its prompt's second slot) when nothing of the night has it:
	 *  Freeform's thermos (FS47Fatigue). Empty label: nothing offered. CabSecondUse: true when it took the press. */
	TFunction<FString()> CabSecondLabel;
	TFunction<bool()> CabSecondUse;
	/** Chapter six takes over on the old road: the pedals and wheel (Input), or the camera (the
	 *  pull-out at the end, while the truck stands). Cleared when the drive stops. */
	struct FOldControl { TFunction<FS47DriveIn(double)> Input; TFunction<void(double, FS47View&)> Camera; };
	TOptional<FOldControl> OldControl;
	/** Tests steer the truck through this instead of the keys: fixed input, or asked every step. */
	TFunction<FS47DriveIn()> TestInput;
	/** Drive by itself along the way at about this speed in m/s (tests, the developer menu), or unset. */
	TOptional<double> Autopilot;
	/** Trouble with the truck on a trip: misfires, a dead engine, flickering lights (drive/trouble.ts). */
	FS47TruckTrouble Trouble;
	/** The next time the truck is got into, its engine is dead and wants the key (story/abduction.ts). */
	bool bKeyStall = false;
	/** WEEKLY-CASE-20261109: something at the cab rocking the truck, 0 to 1 (the eye in the cab jolts with it, unevenly; none with
	 *  head motion off in Comfort). Set by whoever does it every frame it goes on; it dies away by itself in about a second. */
	double CabShake = 0;

	void Enter(const FString& NewArea);
	void PlaceAtStation();
	void PlaceAtDiner(const FString& At = TEXT("arrive"));
	void GoDiner(const FString& At = TEXT("arrive"));
	void GoRoom6();
	void LeaveRoom6();
	/** ROOM6-FREEFORM-20261122: out of room 6 another way than its door (FS47Predecessor: the bathroom window, onto the court's back
	 *  road), the same fade as LeaveRoom6, to SARO's x and z facing Yaw (the walker's: forward is (-sin, -cos)). */
	void LeaveRoom6To(double X, double Z, double Yaw);
	/** How the sky is turned in the current area (the station's terms are the road's turned a quarter round). */
	double SkyYaw() const;
	/** The places the truck any time can reach, as the story stands (main.ts, every frame). */
	void SetStoryPlaces(bool bStationOpen, bool bOldRoadOpen);

	// ---------- the drives ----------
	/** From the truck at SARO to STATION 01, driven the whole way; parked on the pad, the player gets out. */
	void DriveOut(bool bOnTheRoad = false);
	/** From the truck at the station (or wherever it was left) back to SARO, onto the pad. */
	void DriveBack();
	/** From the truck to Sierra Motor Court's lot, 650 m down the highway (chapter four). */
	void DriveToMotel(TFunction<void()> OnArrive);
	/** From the truck on SARO's pad to Mesa Diner (chapter five): the clock goes on faster per metre. */
	void DriveToDiner(TFunction<void()> OnArrive);
	/** Get in where the truck stands and drive anywhere (Tom 15 October: the truck any time). */
	void Roam(const FString& From);
	/** From the diner's lot out onto the old road (chapter six). Ready() runs behind the black. */
	void DriveOldRoad(TFunction<void()> Ready);

	/** Get in and drive from where the truck stands to another place, the whole way (to empty:
	 *  drive anywhere). */
	void StartTrip(const FString& From, const FString& To, const FS47TripOpts& O = FS47TripOpts());

	/** Seconds the truck has been driven on this trip (not on a free drive), or unset. */
	TOptional<double> TripSecs() const;
	TOptional<FS47TripNow> TripNow() const; // World.ts tripNow, for the radio
	bool AtMotel(const FVector& P) const; // Crossing.ts atMotel
	bool RoadStopAt(const FVector& P) const; // World.ts roadStopAt: whether it finds a stop
	/** The speed of the truck being driven (m/s, negative backing up); 0 when nobody drives. */
	double DrivingSpeed() const;
	/** Whether the player can get out now: stopped, on a trip, wherever it stands (Tom 22 October
	 *  2026; the web version only with walk zones by a door), not while chapter six has the truck. */
	bool CanGetOut(bool bDead = false) const;
	/** Out of the truck where it stands; the trip ends as if it had been left on a lot (on the old
	 *  road the truck stays there, 'roswell', and is got into again where it stands). */
	bool GetOutHere(bool bDead = false);
	/** Stop driving without arriving: a trip given up puts the trucks back where they stood. */
	void StopDriving();

	/** Where a save finds the truck: {at, area, pose: {at, x, y, z, h, p, r}} (story/state.ts truckPose), or null. */
	S47J::FObj TruckSave() const;
	/** The truck stands where the story has left it; with a pose from a save, exactly there. */
	void PlaceTruck(const FString& At, const S47J::FObj& Pose = nullptr);
	S47J::FObj OdoSave() const;
	void OdoRestore(const S47J::FObj& O);
	/** The miles on the odometer since the shift began (the work order's MILES OUT is 84,217). */
	double Odometer() const { return OdoM / 1609.344 + OdoX; }
	/** Miles on the odometer that nobody drove (story/truckTaken.ts). */
	void AddMiles(double Miles);
	/** It read this when the truck last set out from SARO's ground (unset: not yet tonight). */
	TOptional<double> OdoAtSaro;
	/** Whether the truck stands on its place's own lot or pad (within 2 m of where it is left there). */
	bool TruckOnLot() const;

	/** The truck being driven and its controller, or null (on the old road too). */
	FS47Truck* CabTruck() const;
	FS47DriveController* CabDrive() const;
	/** Something holds the truck being driven back, m/s² (0: let go). */
	void HoldTruck(double K) { if (FS47DriveController* D = CabDrive()) D->Held = K; }
	/** IGNITION-20261111: the truck left running with the player out of it: idling, headlights on. */
	bool EngineIdling() const { return bIdleOut; }
	/** IDLE-LURE-20261112: the truck idling in the area the player is in, on foot (what a visit's body may be drawn to), or null. */
	FS47Truck* IdleTruckNow() const { return bIdleOut && !bDriving && Area == IdleArea ? IdleTruck : nullptr; }
	/** The idling truck goes quiet and dark: switched off, or (bDied) its tank ran dry. */
	void EndIdle(bool bDied = false);
	/** The key, stopped in the cab (the ignition action; F10's check). */
	bool CabIgnition();
	/** AIM-DOT-20261124: in the cab, whether Use or a click now lands on something aimed at (the radio, the key, the CB), by the
	 *  same rules as the cab's prompt (Frame) and CabUse: not while the key is wanted or in a cinematic. */
	bool CabAimReady() const;
	/** Getting out by hand, as Use does in the cab (the engine left as it is). */
	bool CabGetOut();
	/** The idling truck's headlights, 0..1 (0 when none idles). */
	double IdleBeam() const;
	/** The truck being driven, put down somewhere else on its area's ground, standing, the engine off
	 *  and quiet (story/truckTaken.ts: where the player wakes in it). The trip goes on from there; it is
	 *  where the truck stands now, for a save made in it (TruckSave) and for the player's body. */
	bool MoveDriven(double X, double Z, double Heading);
	/** The truck standing on SARO's ground, put down somewhere else on it (no one in it). */
	bool MoveParked(double X, double Z, double Heading, double Y = 0);
	/** Every sound of the truck gone (the engine, the starter, the tyres), or back. */
	void HushTruck(bool bOn) { if (Engine) Engine->Hush(bOn); }
	/** The engine sound, for the chapter that stops it. */
	FS47EngineSound* EngineSound() const { return Engine.Get(); }
	/** The truck the player has, if it is in this area, or null (not on the old road). */
	FS47Truck* TruckHere() const;
	/** Critic 12 Nov: whether a truck kept from earlier is still one of this world's (a leg's, SARO's, the station's, the diner's, the old road's). */
	bool OwnsTruck(const FS47Truck* T) const;
	/** The copies of the truck: on SARO's pad, on the road and the diner's lot, at the station, on the old road. */
	FS47Truck* SaroTruck() const { return SaroTruckP.Get(); }
	FS47Truck* OldTruck() const { return OldTruckP.Get(); }
	FS47OldRoad* OldRoad() const;
	FS47DriveController* OldDrive() const;

	// ---------- free drive (the developer menu) ----------
	/** Which road the truck is out on in a free drive ('road', 'oldroad'), or empty. */
	FString Free;
	void FreeDrive(const FString& Which);

	/** The frame while the truck is driven (World.update's drivingStep, with the road's cattle
	 *  guard and the engine's sound): the walker asks it for the view each tick. True: the cab's
	 *  view is in Out. */
	bool Frame(double Dt, const FVector2D& Move, const FVector2D& LookIn, FS47View& Out);
	void Update(double Dt, double T);
 void ReconcileFarm(bool bEnabled);
 static bool CopiesToTruck(const FS47Rect& C); // LAND-PLACES-FIXES-20261114: ReconcileFarm copies this walk row into the truck's list (not the ones that put their own in: landplace:, temp:, townuse:, door:, eastwing:)
 /** Freeform's open land (S47OpenLand): the player on foot past the line of the area's land goes on in the next area. Every frame. */
 void WalkOver();
 /** A leg's drive area and what OnLand refuses here in the current area, by name: for S47ReliefProbe's measure of how far one gets. */
 IS47DriveArea* LegArea(const FString& Id) const;
 /** What the open land of an area keeps out (FLand::Out), for S47Blockers' list of what stops one with nothing drawn. Null: no land. */
 const TArray<FS47Box2>* LandOut(const FString& InArea) const;
 FString WhyNotLand(double X, double Z);
 // An old save can leave the parked service truck inside a new farm wall: put it on the nearest clear ground, same heading. No save field changes.
 void KeepParkedOutOfFarmWalls();
	void TownCarMoved(const FS47Area& Box); // Town.ts carCol is also the road drive obstacle
	void MoveHerdObstacle(const FString& HerdArea, const FVector& Old, const FVector& New, double Radius);
	bool HasHerdObstacle(const FString& HerdArea, const FVector& At, double Radius) const;
	bool Indoors(const FVector& P) const; // World.indoors: under a roof in the area the player is in
	/** Whether a point is on the open land of an area (the current one by default), the player's
	 *  whole width (AS47Walker::OpenLand). */
	bool OnLand(double X, double Z, const FString& InArea = FString());

	/** A native building that replaces an exported one opens its footprint to walking (S47EastWing). Returns how many exclusion boxes were removed. */
	int32 RemoveLandOut(const FString& InArea, double MinX, double MaxX, double MinZ, double MaxZ);
	/** T16-10: the SARO drive leg keeps a copy of the east wing's enabled colliders as obstacles (OnLand reads it on foot) and
	 *  refreshed it only when something drove. A door leaf that opens afterwards must refresh it (S47EastWing::Step). */
	void RefreshWingObstacles();
	bool EngineOn() const; // public for the script condition engine_off (TOM-1127-03 slice 5)
private:
	UPROPERTY() TObjectPtr<US47Main> M;
	UPROPERTY() TArray<TObjectPtr<UObject>> Keep;
	double OdoM = 0, OdoX = 0;

	// ---------- the legs ----------
	struct FLegRec
	{
		TUniquePtr<IS47DriveArea> Area;
		TUniquePtr<FS47DriveController> Drive;
		FS47Truck* Truck = nullptr;
	};
	TMap<FString, FLegRec> Legs;
 bool bFarmMode=false,bFarmObstaclesReady=false;
 TMap<FString,TArray<TPair<int32,FS47Obstacle>>> FarmControlledObstacles;
 TSet<FString> LowRocksMeasured; // HWY-WALL-20261113: the legs whose low roadside rocks have been measured (ReconcileFarm)
	TUniquePtr<FS47Truck> SaroTruckP, TruckP, ParkedP, OldTruckP;
	FS47RoadArea* Road = nullptr;
	TUniquePtr<FS47EngineSound> Engine;
	bool bLegsMade = false;
	void EnsureLegs();
	FS47Truck* TruckOf(const FString& Id) const;
	FS47Box2 DinerPark;
	/** The walk zones and colliders AS47Web keeps per area, and where the trucks' own colliders are
	 *  in them (World.parkAt moves them). */
	int32 SaroCol = -1, StationCol = -1, DinerCol = -1;
	int32 PersonalCol = -1;
	bool bPersonalTransport = false;
	S47J::FObj PersonalVehicle, ServiceVehicle;
	TWeakObjectPtr<class UBoxComponent> PersonalUseBox, ServiceUseBox;
	void VehicleChoices();
	S47J::FObj ParkedVehicle(bool bPersonal) const;
	int32 ArrivalServiceObstacle = -1;
	int32 OldCol = -1; // (the old road has no walk of its own in the export: its truck's collider is added here)
	int32 TownCarObstacle = -1;
	/** The ground round the truck where it is left with no walk zones by a door (Tom 22 October 2026):
	 *  the leg it stands in and where; the walker asks OnGround. */
	FString GroundLeg;
	FVector GroundAt = FVector::ZeroVector;
	/** The open land of each outdoor area (Tom 22 October 2026: walk round freely once out there): where
	 *  the area has ground (In), what is kept out of it (Out: buildings and raised slabs, fenced
	 *  compounds, fences as lines; their own zones and gates lead in, as before), the story's limits on
	 *  it now (Closed), the drive leg whose posts, poles, rocks, fences and walls stand on it, and the
	 *  ground's height there where the area's floor for the zones is not it (Y). */
	struct FLand
	{
		FString Leg;
		TFunction<bool(double X, double Z)> In, Closed;
		TArray<FS47Box2> Out;
		TFunction<double(double X, double Z)> Y;
	};
	TMap<FString, FLand> Lands;
	void MakeLands();
	/** The void guard: whether the area's ground meshes are under a half-metre cell, as found (by area). */
	TMap<FString, TMap<FIntPoint, bool>> Under;
	bool GroundUnder(const FString& InArea, const FLand& L, double X, double Z);
	/** In one of the walk zones of the area the player is in now. */
	bool InZone(double X, double Z) const;
	/** The ground's height on the open land of the area the player is in (NaN in a zone or off it). */
	double LandY(double X, double Z);
	void SetGround(const FString& Place);
	bool OnGround(double X, double Z);
	FString WalkOf(const FString& Place) const;
	FS47Truck* TruckAtPlace(const FString& Place) const;
	TOptional<FVector> RoomBy(const FS47Truck& T) const;
	void DriveOnOldRoad();
	void TestGetOut(double At);
	FS47Obj SaroProxy, StationProxy, DinerProxy; // (DinerProxy: World.dinerTruckProxy, the box round the truck on the diner's lot)

	struct FTrip
	{
		FString From, To;
		double PerMetre = 0;
		TFunction<void()> OnArrive;
		double Still = 0;
		FString Home, Hint;
		bool bFree = false;
		FVector StartPos = FVector::ZeroVector;
		bool bLeft = false;
		double Secs = 0, Metres = 0;
		int32 N = 0;
	};
	TOptional<FTrip> Trip;
	int32 TripNo = 0;
	struct FHome { FS47Truck* T; double X, Y, Z, H, P, R; };
	TArray<FHome> TrucksHome;
	double DashT = 0;
	struct FAuto { bool bRev = false; double Stall = 0, Back = 0, Stuck = 0; } Auto;
	struct FFreeBack { FString Area; double X, Z, Yaw, Pitch; };
	TOptional<FFreeBack> FreeBack;
	FS47View LastView;
	bool bHaveView = false;

	void ParkAt(FString Id);
	// Each truck shown where it stands or is being driven, in the area the player is in (Enter, and PlaceTruck: TOW-SHOW-20261109).
	void ShowTrucks();
	void BringTruckOver(const FString& ToLeg);
	void LightsOn(FS47Truck& T);
	void TripStep(double Dt);
	TOptional<FS47Box2> ParkBox(const FString& Place) const;
	void Transfer(const S47Legs::FExit& Ex);
	void Park(const FString& Place);
	void GetOut(FS47Truck& T);
	TOptional<FVector> DoorSpot(const FS47Truck& T, const FString& WalkArea = FString()) const;
	FString PlaceOfLeg(const FString& Id) const;
	bool AtDiner(const FVector& Q) const;
	FS47DriveIn AutoInput(double Dt = 0);
	void StartEngine();
	bool CabUse();
	bool CabRadio();
	void IdleStep();              // the idling truck heard by distance from the player
	bool bIdleOut = false, bLeaveRunning = false;
	FS47Truck* IdleTruck = nullptr;
	FString IdleArea;
	bool RadioAimed() const;
	/** CAB-CLICK-20261117 / CB-IN-CAB-20261117: the view's centre on the key in the ignition, or on the CB set under the dash. */
	bool IgnitionAimed() const;
	bool CbAimed() const;
	void Place(double X, double Z, double Yaw);
	void PlaceAnchor(const FString& Path);
	void Hold(bool bOn);
	void Fade(bool bOn);
	void Toast(const FString& Text, float Secs);
	bool FirstTime(const FString& Id);
	TSet<FString> Hints;
	// TRUCK-HINT-20261109: the Freeform line about the gas station and GARAGE RECEIVING: whether it has been said this run, and the
	// situations it was last said or held for (S47TruckHint::Due). For the run, as Hints.
	bool bTruckHintSaid = false;
	// the stopped-in-the-cab key hint (Frame): once per stop, the first few stops of a session
	bool bStopHintSaid = false; int32 StopHints = 0; double StoppedFor = 0;
	FVector StopHintAt = FVector::ZeroVector; double StopHintClock = -1e9; // PLAYLOG-20261124: where and when the stop hint was last said
	TSet<FString> TruckHintFor;
};
