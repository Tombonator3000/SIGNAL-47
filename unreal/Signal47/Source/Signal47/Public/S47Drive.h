#pragma once

#include "CoreMinimal.h"

struct FS47Truck;

// drive/Drive.ts: how the pieces fit together.
//
//   FS47Truck (S47Truck.h)        the SARO 07 pickup as the export has it: the exterior, the cab,
//                                 the lights, the dash and the wheels. It knows nothing about roads.
//   FS47DriveController (here)    arcade physics (kinematic bicycle), collisions, the first-person
//                                 camera at the truck's driverEye. Each Update() it places the
//                                 truck's group, calls its Update(), SetSteer(), SetBrake() and
//                                 SetDriving(true).
//   the areas (S47Legs.h)         SARO's ground, the road (RoadArea), STATION 01, the old road:
//                                 each answers Surface(x, z), Height(x, z), Obstacles, EndZone and
//                                 Blocked (IS47DriveArea below), with its headlight flood slots.
//   FS47EngineSound               the engine, tyres, cattle guard rattle and stall.
//
// Input: throttle 1 accelerates, -1 brakes and, once stopped, reverses (up to 5 m/s); positive
// steer turns right. Look: the mouse turns the head (yaw within 110 degrees of straight ahead,
// pitch clamped); driving forward eases the view back to the road. The camera is written to
// CamPos and CamQuat (three.js world terms), where Drive.ts writes camera.position and
// camera.quaternion; the walker shows it (AS47Walker::CameraOverride, set by US47World).

enum class ES47SurfaceKind : uint8 { Asphalt, Gravel, Dirt };
SIGNAL47_API const TCHAR* S47SurfaceName(ES47SurfaceKind K); // 'asphalt' | 'gravel' | 'dirt'

/** grip 0..1 scales acceleration, braking and cornering; top is the top speed in m/s; rough 0..1
 *  drives bumps and vibration (negative: unset, a default follows the kind). */
struct FS47Surface
{
	ES47SurfaceKind Kind = ES47SurfaceKind::Asphalt;
	double Grip = 1, Top = 30, Rough = -1;
};

struct FS47Box2
{
	double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0;
	bool Contains(double X, double Z) const { return X >= MinX && X <= MaxX && Z >= MinZ && Z <= MaxZ; }
};

/** A circle (posts, poles, rocks) or a box (walls, fences), world terms. */
struct FS47Obstacle
{
	bool bCircle = false;
	double X = 0, Z = 0, R = 0;
	double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0;
	static FS47Obstacle Circle(double X, double Z, double R) { FS47Obstacle O; O.bCircle = true; O.X = X; O.Z = Z; O.R = R; return O; }
	static FS47Obstacle Box(double MinX, double MaxX, double MinZ, double MaxZ) { FS47Obstacle O; O.MinX = MinX; O.MaxX = MaxX; O.MinZ = MinZ; O.MaxZ = MaxZ; return O; }
};

struct FS47DriveIn { double Steer = 0, Throttle = 0; };

/** Drive.ts DriveArea, with legs.ts TripArea's park and routes. */
class SIGNAL47_API IS47DriveArea
{
public:
	virtual ~IS47DriveArea() = default;
	virtual FS47Surface Surface(double X, double Z) const = 0;
	/** World height of the ground; flat ground at y = 0 if left out (HasHeight false). */
	virtual bool HasHeight() const { return false; }
	virtual double Height(double X, double Z) const { (void)X; (void)Z; return 0; }
	TArray<FS47Obstacle> Obstacles;
	FS47Box2 EndZone;
	/** true where the truck's centre may not go (a curved right of way; the old road). */
	virtual bool Blocked(double X, double Z) { (void)X; (void)Z; return false; }
	/** SLOPE-STOP-20261123: true where the truck's centre may not go because a bank is too steep or too high to climb (Freeform's
	 *  hills: the part of Blocked that is S47Relief::HillStops). The controller feels ahead for it (bSlopeFeel) so the truck bogs
	 *  down on the bank instead of meeting Blocked there as a wall; Blocked stays the limit. */
	virtual bool TooSteep(double X, double Z) const { (void)X; (void)Z; return false; }
	/** Flood slots for the headlight pools; the controller hands them to the truck. */
	struct FHeadlights { int32 Set = -1; TArray<int32> Slots; };
	TOptional<FHeadlights> Headlights;
	/** legs.ts TripArea: where the truck is left when it arrives here (world), and waypoints for
	 *  the autopilot towards a place (world). */
	TOptional<FS47Box2> Park;
	TMap<FString, TArray<FVector>> Routes;
};

class SIGNAL47_API FS47DriveController
{
public:
	FS47DriveController(FS47Truck* InTruck, IS47DriveArea* InArea);

	/** World position of the truck's centre on the ground. */
	FVector Pos = FVector::ZeroVector;
	/** Radians, like rotation.y: 0 faces -Z (north), PI/2 faces -X. */
	double Heading = 0;
	/** m/s along the heading, negative in reverse. */
	double Speed = 0;
	double Mph = 0;
	double Rpm;
	int32 Gear = 1;
	/** 0..1, how hard the engine works (throttle); for the engine sound. */
	double Load = 0;
	/** The surface under the truck now. */
	FS47Surface Surface;
	/** false: the engine has died. The truck coasts, brakes and steers, and rpm falls to 0. */
	bool bEngine = true;
	/** 0..1, how much of its pull the engine gives (a misfire, drive/trouble.ts); 1 normally. */
	double Power = 1;
	/** m/s² of something holding the truck back (story/truckTaken.ts); 0 normally. */
	double Held = 0;
	/** JOURNEY-FAIL-FAST-20261117: the last head-on stop in words (HitWhy at the knock, where, when); empty until one. */
	FString LastStop;
	/** WEATHER-20261108: the surface's grip times this (wet dirt after a shower: FS47TruckCare); 1 normally. */
	double GripScale = 1;
	/** M7 (Tom, 9 November): what has been done to the player's own truck (FS47Outfit, bought at OPS): the engine's pull and its top
	 *  speed, and the tires' grip and top on loose ground (gravel and dirt). 1 normally. */
	double PullScale = 1, TopScale = 1, LooseGripScale = 1, LooseTopScale = 1;
	/** The surface as this truck has it: its top by the engine (and on loose ground the tires), its grip on loose ground by the tires. */
	static FS47Surface Tuned(const FS47Surface& S, double TopScale, double LooseGripScale, double LooseTopScale);
	/** The pure straight-line run of Update on level ground, full throttle from a stand: the speed it settles at (m/s) and the seconds
	 *  to ToMps (a large number when it never gets there). For F10 and the self-test: what an upgrade does, in numbers. */
	static void StraightRun(const FS47Surface& S, double PullScale, double TopScale, double LooseGripScale, double LooseTopScale, double ToMps,
		double& OutTop, double& OutSeconds);
	/** The head's look kept within this (radians; the waking in the cab, story/abduction.ts), or unset. */
	struct FLookBox { double Yaw0, Yaw1, Pitch0, Pitch1; };
	TOptional<FLookBox> LookBox;
	/** The head's look now, from straight ahead (yaw, left positive) and level (pitch, up positive). */
	FVector2D Look() const { return FVector2D(Yaw, Pitch); }
	/** Turn the head to this look at once, the camera with it in this frame. */
	void SetLook(double InYaw, double InPitch);
	TFunction<void()> OnArrive;
	TFunction<void(double)> OnBump;
	/** In reverse gear (S held at a stop). */
	bool Reversing() const { return bReverse; }

	/** The camera: where Drive.ts puts camera.position and camera.quaternion (three.js world). */
	FVector CamPos = FVector::ZeroVector;
	FQuat CamQuat = FQuat::Identity;
	bool bCameraMotion = true; // Comfort: no suspension sway or engine/road vibration in the eye.
	/** Not in Drive.ts: the fuller handling for the player's own driving (US47World sets it, with
	 *  s47.Handling): a quicker wheel at low speed, slopes, a little sideways slide that depends on
	 *  the ground, glancing along walls, softer springs, bumps by the metre and some head inertia.
	 *  false (the default; the autopilot, tests and chapter input) drives exactly as Drive.ts does. */
	bool bHandling = false;
	/** 0..1, how far the truck slides sideways now (0 with bHandling false); for the tyres. */
	double Slip() const;
	/** SLOPE-STOP-20261123 (US47World sets it with bHandling, s47.drive.SlopeFeel): a bank the area says is too steep to climb
	 *  (TooSteep) is felt ahead. Over its last metres the pull goes into spinning wheels and the engine labours, the truck slows over a
	 *  second or two to rest just short of the limit, slides back a little, and sits dug in with its wheels spinning for as long as it is
	 *  pushed at the bank (reverse, or turn the wheel, to get off it). false: Blocked stops it there as before. */
	bool bSlopeFeel = false;
	/** 0..1, how hard the wheels spin on a bank they cannot climb (0 without bSlopeFeel); for the tyres, the dust and the drawn wheels. */
	double Spin() const { return BankSpin; }
	/** m/s at the tyres' tread: the truck's speed and the spin; |Speed| when nothing spins. For the drawn wheels, tyres and dust. */
	double WheelSpeed() const;
	/** How many times the truck has slid back off a bank since it was placed. */
	int32 BankSlides = 0;
	/** m/s^2 along the heading the last Update drove with (pull, brake, drag, slope, a bank), forward positive. */
	double LongAccel() const { return Accel; }

	FS47Truck* Truck = nullptr;
	IS47DriveArea* Area = nullptr;

	/** The steer input (-1 to 1) that bends the centre's path to curvature kappa (1/m, positive to
	 *  the right, as steer is) at the speed and on the ground the truck has now; clamped at full lock. */
	double SteerFor(double Kappa) const;
	/** Put the truck at a world position and heading, standing still, view straight ahead. */
	void Place(const FVector& P, double InHeading);
	/** Go on from another controller's truck in another area (the hand-over between two areas on a
	 *  drive): this truck at (x, z, heading), moving and steering as that one was. */
	void Adopt(const FS47DriveController& O, double X, double Z, double InHeading);
	void Update(double Dt, const FS47DriveIn& Input, const FVector2D& LookIn);

	static double LockAt(double InSpeed, double Grip);
	static constexpr double IDLE = 650;

private:
#if WITH_EDITOR
	friend struct FS47StationBodyPair;
#endif
	double Steer = 0;
	bool bReverse = false;
	double ShiftHold = 0;
	double Yaw = 0, Pitch, Idle = 0;
	bool bArrived = false;
	double BumpT = 0;
	double T = 0;
	double Accel = 0;
	double YawRate = 0;
	// bHandling only (not in Drive.ts): sideways speed (m/s, right positive), the tyres' sideways
	// pull (m/s^2, right positive), the yaw rate smoothed for the eye, metres rolled (bumps), the
	// last metre cell that could knock, seconds since the last scrape along a wall, and the head's lag
	double Lat = 0, LatG = 0, YawSm = 0, Odo = 0;
	int64 KnockCell = 0;
	double ScrapeT = 1;
	double HeadX = 0, HeadZ = 0, TurnLook = 0;
	// SLOPE-STOP-20261123 (bSlopeFeel): free, bogging down, sliding back, dug in; where the bog-down began (m before the line), its
	// deceleration now (m/s^2), the slide's clock, the way the bank lies (1 ahead, -1 behind) and how hard the wheels spin
	enum class EBank : uint8 { Free, Bogging, Sliding, Dug };
	EBank BankState = EBank::Free;
	double BankFrom = 0, BankA = 0, BankT = 0, BankSpin = 0;
	int32 BankDir = 0;
	/** Metres from the centre straight ahead (Toward 1) or back (-1) to where the area's TooSteep begins, looking as far as Reach; a
	 *  large number when there is none (or the centre is in it already: one parked there drives out, as Blocked lets it). */
	double BankAhead(double Toward, double Reach) const;
	double WheelLock(double InSpeed, double Grip) const;
	struct FBody { double Y = 0, VY = 0, Pitch = 0, VP = 0, Roll = 0, VR = 0; } Body;
	struct FGround { double Y = 0, Pitch = 0, Roll = 0; double At[4] = { 0, 0, 0, 0 }; };
	FGround Ground(bool bForSuspension = true) const;
	bool Hit() const;
	/** HWY-WALL-20261113: what Hit() meets, in words (Blocked, or the obstacle's index and shape), for the log when a head-on knock stops the truck. */
	FString HitWhy() const;
	void Pose(double Dt, double WheelAngle, bool bSettle = true);
};

namespace S47Drive
{
	// the module's self tests (the -S47SelfTest block in S47HUD.cpp): the drive's maths against
	// numbers the web version gives for the same questions
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
	/** The console variable s47.Handling (1, the default: the fuller handling for the player's
	 *  own driving; 0: as Drive.ts, for comparing the two). */
	SIGNAL47_API bool HandlingOn();
	/** SLOPE-STOP-20261123, the console variable s47.drive.SlopeFeel: 3 (the default) the truck bogs down and the walk slips on a bank
	 *  too steep to climb, 1 only the truck, 2 only on foot, 0 both stop against its foot as before. */
	SIGNAL47_API bool SlopeFeelTruck();
	SIGNAL47_API bool SlopeFeelOnFoot();
	/** The bog-down's curve: the deceleration (m/s^2) a truck at this speed (m/s) is brought to rest with on a bank, and how far
	 *  before the place it rests at the bog-down begins (m). For the self-test and F10. */
	SIGNAL47_API double BankDecel(double Speed);
	SIGNAL47_API double BankLook(double Speed);
	/** The first distance along a line (0 < s <= Reach) at which Hits says yes, probed every Step metres and then narrowed to a few
	 *  centimetres; a large number (1e9) when none, or when the start itself already hits. */
	SIGNAL47_API double FirstAlong(TFunctionRef<bool(double)> Hits, double Reach, double Step);
}

/** SLOPE-STOP-20261123 on foot (AS47Walker, s47.drive.SlopeFeel): over the last couple of metres before a bank too steep to climb
 *  the walk slows, and where it cannot go on it slips back a little, with a dip of the eye and a scuffed step, and tries again. */
struct SIGNAL47_API FS47WalkBank
{
	/** The pace (0..1) for a step whose way is Dist metres clear before the bank stops it (large: none, exactly 1); 0 while slipping. */
	double Pace(double Dist) const;
	/** After the step: it asked for Asked metres, went Moved, the bank Dist away before it. True when a slip starts (once in a while). */
	bool Stepped(double Dist, double Asked, double Moved);
	/** Metres to slide back this frame (back the way the walk came), 0 when not slipping. */
	double Slip(double Dt);
	bool Slipping() const { return T >= 0; }
	double T = -1, Cool = 0;
};
