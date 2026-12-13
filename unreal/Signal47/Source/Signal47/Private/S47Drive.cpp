#include "S47Drive.h"
#include "S47Relief.h"

#include "S47Legs.h"
#include "S47StationSeam.h"
#include "S47OpenLand.h"
#include "S47OldRoad.h"
#include "S47RoadArea.h"
#include "S47RoadShape.h"
#include "S47Three.h"
#include "S47Truck.h"
#include "S47JeepHubs.h"

#include "HAL/IConsoleManager.h"

namespace
{
	constexpr double WHEELBASE = 3.3;
	constexpr double MAX_STEER = 32 * UE_DOUBLE_PI / 180;
	constexpr double LF = 1.8, LR = WHEELBASE - LF;          // centre of the truck to the front and rear axles
	constexpr double HALF_W = 1.0, HALF_L = 2.65, TRACK = 0.84;
	// Only the suspension follows the installed Jeep. Keep the bicycle model and slope force unchanged.
	struct FContactAxles { double Front, Rear, HalfTrack; };
	FContactAxles ContactAxles(const FS47Truck* Vehicle)
	{
		if (!Vehicle || !Vehicle->Jeep2Cab() || Vehicle->IsPersonalVehicle()) return { LF, LR, TRACK };
		const auto& Hubs = S47Jeep::Hubs;
		return { -Hubs[0].Z, Hubs[2].Z, Hubs[1].X };
	}
	constexpr double ACCEL = 3.5, BRAKE = 8, REVERSE = 5, LAT = 7.5;
	constexpr double RATIOS[3] = { 2.48, 1.48, 1.0 }, FINAL = 3.08, IDLE = FS47DriveController::IDLE;
	constexpr double YAW_MAX = 110 * UE_DOUBLE_PI / 180, PITCH0 = -0.08;

	double RoughOf(const FS47Surface& S)
	{
		if (S.Rough >= 0) return S.Rough;
		return S.Kind == ES47SurfaceKind::Asphalt ? 0.05 : S.Kind == ES47SurfaceKind::Gravel ? 0.4 : 0.8;
	}
	double Sign(double V) { return V > 0 ? 1.0 : V < 0 ? -1.0 : 0.0; }

	// ---------- the fuller handling (bHandling; not in Drive.ts) ----------
	// Ideas and formulas after SergeyMakeev/ArcadeCarPhysics and Jolt's WheeledVehicleController
	// (both MIT); no code taken. Per surface kind: asphalt, gravel, dirt.
	constexpr double TAU[3] = { 0.07, 0.12, 0.16 };   // s, the yaw rate following the wheels
	constexpr double RELAX[3] = { 9, 4, 2.5 };        // 1/s, how fast a sideways slide is caught
	constexpr double GRIP_K[3] = { 1.4, 1.05, 0.9 };  // the tyres' sideways limit against LockAt's
	constexpr double SLIDE = 0.25;                    // sideways speed at most this x forward
	constexpr double SLIDE_DRAG = 0.35;               // 1/s, speed lost to a slide
	constexpr double PLAYER_LOCK = 1.25;              // x LockAt for the player: room to slide
	constexpr double SLOPE_G = 0.55 * 9.81;           // m/s^2 x sin(pitch)
	constexpr double GLANCE = 0.7;                    // cos of the angle to a wall still glanced along
	constexpr double BODY_GIVE = 0.05;                // m, the body from its ground (the wheels are in the mesh)
	constexpr double KNOCK_STEP = 1.5;                // m between chances of a single knock
	uint32 KnockHash(uint32 X) { X ^= X >> 16; X *= 0x7feb352dU; X ^= X >> 15; X *= 0x846ca68bU; X ^= X >> 16; return X; }
	double U01(uint32 X) { return double(KnockHash(X) & 0xffffffU) / double(0x1000000); }
	TAutoConsoleVariable<int32> CVarHandling(TEXT("s47.Handling"), 1,
		TEXT("1: the fuller handling for the player's own driving (slides, slopes, softer springs). 0: as the web version drives."));

	// ---------- SLOPE-STOP-20261123: a bank too steep to climb (bSlopeFeel; not in Drive.ts) ----------
	// REACH-HUMAN-20261109 (T16-01): the truck stopped dead at the foot of Freeform's hills, as against an unseen wall. Where it may not
	// go stays the area's Blocked; only the way it gets there changes.
	constexpr double BANK_NONE = 1e9;                  // no bank within reach
	constexpr double BANK_MARGIN = 0.3;                // m, the truck comes to rest this far short of where Blocked would stop it
	constexpr double BANK_FEEL_M = 5;                  // m, from this far the wheels begin to spin and the engine to labour
	constexpr double BANK_GRAB = 0.8;                  // of the pull lost to the spinning wheels at the line
	constexpr double BANK_AMIN = 2.5, BANK_AMAX = 10;  // m/s^2, the bog-down's deceleration, at least and at most (about 1 g)
	constexpr double BANK_JERK = 60, BANK_EASE = 40;   // m/s^3, how fast it bites, and lets go at a crawl
	constexpr double BANK_ONSET = 0.12;                // s of the way given to the bite
	constexpr double BANK_CREEP_V = 0.3;               // m/s, slower than this it creeps on to the line
	constexpr double BANK_CLAMP_V = 0.6;               // m/s, at most this fast it is held at the line (faster: Blocked's knock, as ever)
	constexpr double BANK_REST = 0.12;                 // m, at the line
	constexpr double BANK_SLIDE_V = 0.9, BANK_SLIDE_S = 1.3; // m/s at most, and seconds, of the slide back (2 V S / pi: about 0.75 m)
	constexpr double BANK_SPIN_MS = 8;                 // m/s the tread runs at, spinning freely
	constexpr double BANK_SPIN_RPM = 2300;             // revs over idle the engine runs up to with the wheels spinning
	constexpr double BANK_SHUDDER = 0.012;             // m, the body's shudder at full spin
	constexpr double BANK_SHAKE = 0.7;                 // the road vibration in the eye at full spin, as at this much of full speed
	constexpr double BANK_STEP = 1, BANK_REACH_MAX = 36; // m between the probes ahead (then narrowed), and the furthest
	// on foot (FS47WalkBank): the last metres slow to this pace; a slip back of 2 V S / pi (about 0.21 m), then a while before the next
	constexpr double WALKBANK_FEEL_M = 2.5, WALKBANK_MIN = 0.3, WALKBANK_TOUCH = 0.03;
	constexpr double WALKBANK_SLIP_V = 0.75, WALKBANK_SLIP_S = 0.45, WALKBANK_COOL = 1.3;
	double BankEase01(double X) { X = FMath::Clamp(X, 0.0, 1.0); return X * X * (3 - 2 * X); }
	TAutoConsoleVariable<int32> CVarSlopeFeel(TEXT("s47.drive.SlopeFeel"), 3,
		TEXT("SLOPE-STOP-20261123, a bank too steep to climb at the foot of Freeform's hills. 3 (default): the truck bogs down (wheels spin, ")
		TEXT("the engine labours, it slows over a second or two and slides back a little) and the walk slows and slips; 1: only the truck; ")
		TEXT("2: only on foot; 0: both stop dead against its foot as before. The limit itself is the same."));
}

bool S47Drive::HandlingOn() { return CVarHandling.GetValueOnGameThread() != 0; }
bool S47Drive::SlopeFeelTruck() { return (CVarSlopeFeel.GetValueOnGameThread() & 1) != 0; }
bool S47Drive::SlopeFeelOnFoot() { return (CVarSlopeFeel.GetValueOnGameThread() & 2) != 0; }

double S47Drive::BankDecel(double Speed)
{
	// a firm, even bog-down: from walking pace in a little over a second, from 40 mph in about two
	const double V = FMath::Abs(Speed);
	return FMath::Clamp(V / FMath::Clamp(0.9 + 0.06 * V, 1.0, 2.0), BANK_AMIN, BANK_AMAX);
}

double S47Drive::BankLook(double Speed)
{
	const double V = FMath::Abs(Speed);
	return V * V / (2 * BankDecel(V)) + V * BANK_ONSET + BANK_REST;
}

double S47Drive::FirstAlong(TFunctionRef<bool(double)> Hits, double Reach, double Step)
{
	if (!(Reach > 0) || !(Step > 0) || Hits(0)) return BANK_NONE;
	double Clear = 0;
	for (int32 I = 1; I <= 400; ++I)
	{
		const double At = FMath::Min(I * Step, Reach);
		if (Hits(At))
		{
			double Hi = At;
			for (int32 K = 0; K < 6; ++K) { const double Mid = (Clear + Hi) / 2; if (Hits(Mid)) Hi = Mid; else Clear = Mid; }
			return Hi;
		}
		Clear = At;
		if (At >= Reach) break;
	}
	return BANK_NONE;
}

double FS47WalkBank::Pace(double Dist) const
{
	if (T >= 0) return 0;
	if (!(Dist < WALKBANK_FEEL_M)) return 1;
	return WALKBANK_MIN + (1 - WALKBANK_MIN) * BankEase01(Dist / WALKBANK_FEEL_M);
}

bool FS47WalkBank::Stepped(double Dist, double Asked, double Moved)
{
	if (T >= 0 || Cool > 0 || !(Asked > 1e-6) || !(Dist <= Asked + WALKBANK_TOUCH) || Moved >= 0.6 * Asked) return false;
	T = 0;
	return true;
}

double FS47WalkBank::Slip(double Dt)
{
	if (T < 0) { Cool = FMath::Max(0.0, Cool - Dt); return 0; }
	// v = V sin(pi t / S): from standing, back, and still again; the metres of this frame are its integral
	const double T0 = T, W = UE_DOUBLE_PI / WALKBANK_SLIP_S;
	T = FMath::Min(T + FMath::Max(0.0, Dt), WALKBANK_SLIP_S);
	const double Back = WALKBANK_SLIP_V / W * (FMath::Cos(W * T0) - FMath::Cos(W * T));
	if (T >= WALKBANK_SLIP_S) { T = -1; Cool = WALKBANK_COOL; }
	return Back;
}

const TCHAR* S47SurfaceName(ES47SurfaceKind K)
{
	return K == ES47SurfaceKind::Asphalt ? TEXT("asphalt") : K == ES47SurfaceKind::Gravel ? TEXT("gravel") : TEXT("dirt");
}

/** Full lock at a speed on ground of this grip: less as the speed rises, so the truck holds to
 *  about LAT m/s² sideways, and less again on loose ground. Physics, the drawn wheels and the
 *  autopilot (SteerFor) all turn the wheel through this one limit (with bHandling the player's
 *  wheel goes PLAYER_LOCK past it: WheelLock below). */
double FS47DriveController::LockAt(double InSpeed, double Grip)
{
	const double V = FMath::Max(1.0, FMath::Abs(InSpeed));
	return FMath::Min(MAX_STEER, FMath::Atan(WHEELBASE * LAT * (0.45 + 0.55 * Grip) / (V * V)));
}

/** The lock the wheels turn to: LockAt, and with bHandling a little more for the player, so the
 *  truck can be pushed past its grip on loose ground (not in Drive.ts). SteerFor stays on LockAt. */
double FS47DriveController::WheelLock(double InSpeed, double Grip) const
{
	return bHandling ? FMath::Min(MAX_STEER, PLAYER_LOCK * LockAt(InSpeed, Grip)) : LockAt(InSpeed, Grip);
}

double FS47DriveController::Slip() const
{
	return FMath::Clamp(FMath::Abs(Lat) / (SLIDE * FMath::Max(1.0, FMath::Abs(Speed))), 0.0, 1.0);
}

double FS47DriveController::WheelSpeed() const
{
	return FMath::Abs(Speed + BankDir * BankSpin * BANK_SPIN_MS);
}

double FS47DriveController::BankAhead(double Toward, double Reach) const
{
	if (!Area) return BANK_NONE;
	const double Fx = -FMath::Sin(Heading) * Toward, Fz = -FMath::Cos(Heading) * Toward, Px = Pos.X, Pz = Pos.Z;
	const IS47DriveArea* Ar = Area;
	return S47Drive::FirstAlong([Ar, Fx, Fz, Px, Pz](double At) { return Ar->TooSteep(Px + Fx * At, Pz + Fz * At); }, Reach, BANK_STEP);
}

FS47DriveController::FS47DriveController(FS47Truck* InTruck, IS47DriveArea* InArea)
	: Rpm(IDLE), Truck(InTruck), Area(InArea), Pitch(PITCH0)
{
	if (Area && Area->Headlights && Truck) Truck->HeadlightFloods(Area->Headlights->Set, Area->Headlights->Slots);
}

void FS47DriveController::SetLook(double InYaw, double InPitch)
{
	Yaw = InYaw; Pitch = InPitch; Idle = 0;
	Pose(0, Steer * WheelLock(Speed, Surface.Grip), false);
}

double FS47DriveController::SteerFor(double Kappa) const
{
	const double Beta = FMath::Asin(FMath::Clamp(LR * Kappa, -1.0, 1.0));
	const double Wheel = FMath::Atan(WHEELBASE / LR * FMath::Tan(Beta));
	return FMath::Clamp(Wheel / LockAt(Speed, Surface.Grip), -1.0, 1.0);
}

void FS47DriveController::Place(const FVector& P, double InHeading)
{
	Pos = FVector(P.X, 0, P.Z);
	Heading = InHeading;
	Speed = 0; Steer = 0; bReverse = false; Gear = 1; Accel = 0; YawRate = 0;
	Lat = 0; LatG = 0; YawSm = 0; Odo = 0; KnockCell = 0; ScrapeT = 1; HeadX = 0; HeadZ = 0; TurnLook = 0;
	BankState = EBank::Free; BankFrom = 0; BankA = 0; BankT = 0; BankSpin = 0; BankDir = 0; BankSlides = 0;
	Yaw = 0; Pitch = PITCH0; bArrived = false; bEngine = true; Power = 1; Held = 0; GripScale = 1; LookBox.Reset();
	const FGround G = Ground();
	Body = FBody();
	Body.Y = G.Y; Body.Pitch = G.Pitch; Body.Roll = G.Roll;
	Surface = Area->Surface(Pos.X, Pos.Z);
	if (Truck) Truck->SetDriving(true);
	Pose(0, 0);
}

void FS47DriveController::Adopt(const FS47DriveController& O, double X, double Z, double InHeading)
{
	Place(FVector(X, 0, Z), InHeading);
	Speed = O.Speed; Steer = O.Steer; bReverse = O.bReverse; Gear = O.Gear; Rpm = O.Rpm; Load = O.Load;
	Accel = O.Accel; YawRate = O.YawRate; Yaw = O.Yaw; Pitch = O.Pitch; Idle = O.Idle; T = O.T; bEngine = O.bEngine; Power = O.Power;
	bHandling = O.bHandling; bSlopeFeel = O.bSlopeFeel; Lat = O.Lat; LatG = O.LatG; YawSm = O.YawSm; Odo = O.Odo; KnockCell = O.KnockCell; ScrapeT = O.ScrapeT;
	HeadX = O.HeadX; HeadZ = O.HeadZ; TurnLook = O.TurnLook;
	// the body sits on its springs as it did: the same give over the new ground
	const FGround Og = O.Ground();
	FBody& B = Body;
	B.Y += O.Body.Y - Og.Y; B.Pitch += O.Body.Pitch - Og.Pitch; B.Roll += O.Body.Roll - Og.Roll;
	B.VY = O.Body.VY; B.VP = O.Body.VP; B.VR = O.Body.VR;
	Mph = O.Mph;
	Pose(0, 0, false);   // drawn as it is, the springs left as they were
}

FS47Surface FS47DriveController::Tuned(const FS47Surface& S, double TopScale, double LooseGripScale, double LooseTopScale)
{
	FS47Surface Out = S;
	const bool bLoose = S.Kind != ES47SurfaceKind::Asphalt;
	Out.Top *= FMath::Clamp(TopScale, 0.5, 1.5) * (bLoose ? FMath::Clamp(LooseTopScale, 0.5, 1.6) : 1.0);
	if (bLoose) Out.Grip = FMath::Min(1.0, Out.Grip * FMath::Clamp(LooseGripScale, 0.5, 1.6));
	return Out;
}

void FS47DriveController::StraightRun(const FS47Surface& In, double PullScale, double TopScale, double LooseGripScale, double LooseTopScale, double ToMps,
	double& OutTop, double& OutSeconds)
{
	// the same pull and drag as Update, pulling forward on level ground at full throttle with the engine sound and nothing holding it
	const FS47Surface S = Tuned(In, TopScale, LooseGripScale, LooseTopScale);
	const double Rough = RoughOf(S), Dt = 1.0 / 60;
	double V = 0, Tm = 0;
	OutSeconds = 1e9;
	for (int32 I = 0; I < 60 * 120; ++I)
	{
		const double Top = S.Top * 1.19;
		double A = ACCEL * FMath::Clamp(PullScale, 0.5, 2.0) * (0.55 + 0.45 * S.Grip) * FMath::Max(0.0, 1 - FMath::Square(V / Top));
		double Drag = 0.18 + 0.5 * Rough + 0.0009 * V * V;
		if (V > S.Top) Drag += (V - S.Top) * 0.45;
		A -= Drag;
		V = FMath::Max(0.0, V + A * Dt);
		Tm += Dt;
		if (OutSeconds > 1e8 && V >= ToMps) OutSeconds = Tm;
	}
	OutTop = V;
}

void FS47DriveController::Update(double Dt, const FS47DriveIn& Input, const FVector2D& LookIn)
{
	T += Dt;
	const double Throttle = FMath::Clamp(Input.Throttle, -1.0, 1.0);
	// ---------- steering: the wheel turns at a limited rate, less lock at speed ----------
	const double Want = FMath::Clamp(Input.Steer, -1.0, 1.0);
	double Rate = FMath::Abs(Want) > FMath::Abs(Steer) && Sign(Want) == Sign(Steer != 0 ? Steer : Want) ? 2.2 : 3.6;
	// (bHandling, not in Drive.ts: a quicker wheel when slow, a calmer one at speed)
	if (bHandling) Rate *= 1.35 - 0.6 * FMath::Clamp(FMath::Abs(Speed) / 22, 0.0, 1.0);
	Steer += FMath::Clamp(Want - Steer, -Rate * Dt, Rate * Dt);
	// ---------- longitudinal ----------
	FS47Surface Under = Area->Surface(Pos.X, Pos.Z);
	Under.Grip *= FMath::Clamp(GripScale, 0.3, 1.0); // (WEATHER-20261108: wet dirt; 1 normally)
	Under = Tuned(Under, TopScale, LooseGripScale, LooseTopScale); // (M7: the truck's own upgrades; 1 normally)
	const FS47Surface S = Surface = Under;
	const double V = Speed, Dir = bReverse ? -1 : 1;
	const double Go = Throttle * Dir;                 // > 0: pull in the selected direction (D or R)
	const bool bPulling = bEngine && Go > 0;
	const bool bBraking = bEngine ? Go < 0 : Throttle < 0;
	// SLOPE-STOP-20261123 (bSlopeFeel): a bank too steep to climb (the area's TooSteep), felt ahead the way the truck goes, or standing
	// the way it pulls. BankLeft is the metres to the line it comes to rest at, BANK_MARGIN short of where Blocked would stop it.
	const double Toward = !bSlopeFeel ? 0.0 : FMath::Abs(V) > 0.05 ? Sign(V) : bPulling ? Dir : 0.0;
	double BankLeft = BANK_NONE;
	if (!bSlopeFeel) { BankState = EBank::Free; BankA = 0; BankSpin = 0; BankDir = 0; }
	else if (Toward != 0 && BankState != EBank::Sliding)
	{
		const double Reach = FMath::Min(BANK_REACH_MAX, FMath::Max3(S47Drive::BankLook(V), BANK_FEEL_M, BankState == EBank::Bogging ? BankFrom + 1 : 0.0) + BANK_MARGIN);
		const double Ahead = BankAhead(Toward, Reach);
		if (Ahead < BANK_NONE) BankLeft = Ahead - BANK_MARGIN;
	}
	const bool bPushing = bPulling && BankLeft < BANK_NONE && Dir == Toward;
	// how near: 0 far off, 1 at the line (over the bog-down's whole length once it has bitten)
	const double BankNear = BankLeft < BANK_NONE ? BankEase01(1 - BankLeft / FMath::Max(BANK_FEEL_M, BankState == EBank::Bogging ? BankFrom : 0.0)) : 0.0;
	if (bPushing) BankDir = int32(Toward);
	double A = 0;
	if (bPulling)
	{
		// the pull fades towards 1.19 x top, where it just matches drag at `top`
		const double Top = (bReverse ? REVERSE : S.Top) * 1.19;
		A = Dir * ACCEL * FMath::Clamp(PullScale, 0.5, 2.0) * Go * Power * (0.55 + 0.45 * S.Grip) * FMath::Max(0.0, 1 - FMath::Square(FMath::Abs(V) / Top));
		// (SLOPE-STOP-20261123: on the bank the pull goes into spinning wheels)
		if (bPushing) A *= 1 - BANK_GRAB * BankNear;
	}
	else if (bBraking)
	{
		A = -Sign(V) * BRAKE * FMath::Abs(Throttle) * (0.5 + 0.5 * S.Grip);
	}
	// a stopped truck held on the brake for a moment changes direction (D to R and back)
	if (bEngine && bBraking && FMath::Abs(V) < 0.3)
	{
		ShiftHold += Dt;
		if (ShiftHold > 0.3) { bReverse = !bReverse; ShiftHold = 0; }
	}
	else ShiftHold = 0;
	// rolling resistance (more on loose ground), air, engine braking, soft ground above its top speed
	const double Rough = RoughOf(S);
	double Drag = 0.18 + 0.5 * Rough + 0.0009 * V * V + (!bPulling && bEngine ? 0.25 : 0) + Held;
	if (FMath::Abs(V) > S.Top) Drag += (FMath::Abs(V) - S.Top) * 0.45;
	A -= Sign(V) * Drag;
	// (bHandling, not in Drive.ts: a slope pulls the truck back uphill and on downhill; a truck at
	// a stop with no throttle stays where it is, as on its brake. SLOPE-STOP-20261123: one pushed at a bank digs in rather than wallows)
	if (bHandling && (bPulling || FMath::Abs(V) > 0.5) && !(bPushing && BankNear > 0) && BankState != EBank::Sliding && BankState != EBank::Dug)
		A -= SLOPE_G * FMath::Sin(Ground(false).Pitch);
	// ---------- SLOPE-STOP-20261123: the bog-down, the slide back, dug in (bSlopeFeel) ----------
	bool bBankHeld = false;          // the bank's deceleration holds it this frame: it stops the truck and never pushes it back
	bool bBankSlide = false;         // sliding back: the speed is the slide's, and the wheels do not steer it
	double BankRoom = BANK_NONE;     // metres it may still crawl before the line
	if (bSlopeFeel)
	{
		const double Along = V * Toward; // m/s towards the bank
		// at the line, at a crawl: it slides back a little, as off a bank of loose dirt
		if (BankState != EBank::Sliding && BankLeft <= BANK_REST && FMath::Abs(V) <= BANK_CREEP_V + 0.05 && (Along >= 0 || bPushing))
		{
			BankState = EBank::Sliding; BankT = 0; BankA = 0; BankDir = int32(Toward); ++BankSlides;
			UE_LOG(LogTemp, Display, TEXT("S47: truck at a bank too steep to climb at %.1f %.1f (heading %.2f): slides back (%d)"), Pos.X, Pos.Z, Heading, BankSlides);
		}
		if (BankState == EBank::Free && BankLeft < BANK_NONE && Along > 0.02 && BankLeft <= S47Drive::BankLook(V))
		{
			BankState = EBank::Bogging; BankFrom = FMath::Max(BankLeft, BANK_REST); BankDir = int32(Toward); BankA = -BANK_AMAX;
		}
		else if (BankState == EBank::Bogging && (BankLeft >= BANK_NONE || Along < -0.02 || int32(Toward) != BankDir)) { BankState = EBank::Free; BankA = 0; }
		else if (BankState == EBank::Dug && (!(bPulling && Dir == BankDir) || FMath::Abs(Want) >= 0.3)) BankState = EBank::Free;
		if (BankState == EBank::Bogging)
		{
			// a firm, even deceleration to rest at the line (v^2 / 2s): BankA caps what the truck does towards the bank, starting from
			// what it does now, biting in at BANK_JERK and letting go at BANK_EASE (and at a crawl, to creep on to the line)
			const double Free = A * Toward;
			BankA = FMath::Max(BankA, -FMath::Max(Free, 0.0));
			if (Along > BANK_CREEP_V) BankA = FMath::Clamp(FMath::Min(BANK_AMAX, Along * Along / (2 * FMath::Max(BankLeft, 0.05))), BankA - BANK_EASE * Dt, BankA + BANK_JERK * Dt);
			else BankA = FMath::Max(-BANK_AMAX, BankA - BANK_EASE * Dt);
			if (Free > -BankA) A = -Toward * BankA;
			bBankHeld = BankA > 0;
		}
		else if (BankState == EBank::Sliding)
		{
			// v = V sin(pi t / S), as this frame's mean: from where it stopped, back down the bank and still again
			const double T0 = BankT, W = UE_DOUBLE_PI / BANK_SLIDE_S;
			BankT = FMath::Min(BankT + FMath::Max(0.0, Dt), BANK_SLIDE_S);
			const double Mean = Dt > 0 ? BANK_SLIDE_V / W * (FMath::Cos(W * T0) - FMath::Cos(W * BankT)) / Dt : 0.0;
			Speed = -BankDir * Mean; A = 0; Lat = 0; bBankSlide = true;
		}
		else if (BankState == EBank::Dug) { Speed = 0; A = 0; } // it sits there, pushed at the bank, the wheels spinning
		if (BankLeft < BANK_NONE && BankState != EBank::Sliding) BankRoom = FMath::Max(0.0, BankLeft);
		// the wheels spin as the pull goes into the bank: more over the bog-down, all out sliding back under throttle and dug in
		const bool bAtBank = bPulling && Dir == BankDir && (BankState == EBank::Sliding || BankState == EBank::Dug);
		const double SpinWant = bAtBank ? Go : bPushing ? Go * BankNear : 0.0;
		BankSpin += (SpinWant - BankSpin) * (1 - FMath::Exp(-Dt * (SpinWant > BankSpin ? 5.0 : 3.0)));
		if (SpinWant == 0 && BankSpin < 1e-3) BankSpin = 0;
	}
	Accel = A;
	const int32 Ki = FMath::Clamp(int32(S.Kind), 0, 2);
	const double Tau = TAU[Ki], Relax = RELAX[Ki];
	const double GripLimit = GRIP_K[Ki] * LAT * (0.45 + 0.55 * S.Grip); // the tyres' sideways limit, m/s^2
	bool bTouch = false;
	// ---------- move in small steps, so nothing is skipped at speed ----------
	const int32 N = FMath::Min(8, FMath::Max(1, int32(FMath::CeilToDouble(FMath::Abs(V) * Dt / 0.25))));
	const double H = Dt / N;
	for (int32 i = 0; i < N; ++i)
	{
		const double Before = Speed;
		Speed += A * H;
		// brakes and drag stop the truck; they never push it the other way
		if (!bPulling && Before != 0 && Sign(Speed) != Sign(Before)) { Speed = 0; A = 0; }
		// (SLOPE-STOP-20261123: nor does the bank, the slide back does that; at a crawl the truck is held at the line, and faster than
		// that it goes on to Blocked's knock, the limit as ever)
		if (bBankHeld && Before != 0 && Sign(Speed) != Sign(Before)) { Speed = 0; A = 0; }
		bool bAtLine = false;
		if (BankRoom < BANK_NONE && Speed * Toward > 0 && FMath::Abs(Speed) <= BANK_CLAMP_V && Speed * Toward * H >= BankRoom)
		{
			Speed = Toward * BankRoom / H; bAtLine = true;
		}
		const double Beta = FMath::Atan(LR / WHEELBASE * FMath::Tan(Steer * WheelLock(Speed, S.Grip)));
		const double Ox = Pos.X, Oz = Pos.Z, Oh = Heading;
		if (!bHandling) YawRate = -Speed / LR * FMath::Sin(Beta);
		else
		{
			// (not in Drive.ts) The heading follows the wheels with a little lag (Tau). The tyres pull
			// sideways up to GripLimit: what the turn asks beyond it becomes a slide outwards (Lat),
			// caught again at Relax; at SLIDE x speed the heading turns no faster than the path.
			const double Kin = -Speed / LR * FMath::Sin(Beta);
			YawRate += (Kin - YawRate) * (1 - FMath::Exp(-H / Tau));
			const double R = -YawRate, U = Speed;                 // right-turn rate, forward speed
			const double Ask = U * R - Relax * Lat, Fy = FMath::Clamp(Ask, -GripLimit, GripLimit);
			// within grip the slide dies away exactly (stable through a long frame); past it the
			// tyres pull at their limit, and never catch it faster than within grip
			const double Caught = Lat * FMath::Exp(-Relax * H);
			double NewLat = Fy == Ask ? Caught : Lat + (Fy - U * R) * H;
			if (Fy != Ask && Sign(Fy - U * R) == -Sign(Lat) && FMath::Abs(NewLat) < FMath::Abs(Caught)) NewLat = Caught;
			const double Cap = SLIDE * FMath::Max(1.0, FMath::Abs(U));
			if (FMath::Abs(NewLat) > Cap)
			{
				NewLat = FMath::Clamp(NewLat, -Cap, Cap);
				if (FMath::Abs(U) > 0.5) YawRate = -FMath::Clamp((Fy - (NewLat - Lat) / H) / U, FMath::Min(0.0, R), FMath::Max(0.0, R));
			}
			Lat = NewLat; LatG = Fy;
			Speed -= Sign(Speed) * FMath::Min(FMath::Abs(Speed), SLIDE_DRAG * FMath::Abs(Lat) * H);
		}
		if (bBankSlide) { YawRate = 0; Lat = 0; } // (SLOPE-STOP-20261123: sliding back, not rolling: the wheel does not turn it)
		Heading += YawRate * H;
		// the centre moves a little to the inside of the heading (the slip angle beta)
		Pos.X -= FMath::Sin(Heading - Beta) * Speed * H;
		Pos.Z -= FMath::Cos(Heading - Beta) * Speed * H;
		if (bHandling) { Pos.X += FMath::Cos(Heading) * Lat * H; Pos.Z -= FMath::Sin(Heading) * Lat * H; }
		if (BankRoom < BANK_NONE) BankRoom = FMath::Max(0.0, BankRoom - Speed * Toward * H);
		if (bAtLine) { Speed = 0; Lat = 0; }
		if (bHandling && Hit())
		{
			// (not in Drive.ts) A glancing knock slides along the wall: the move is kept along
			// whichever world axis is free (the walls are boxes along the axes), the speed cut by the
			// angle once and then by the scrape. A head-on knock stops the truck as below.
			const double Dx = Pos.X - Ox, Dz = Pos.Z - Oz, Len = FMath::Sqrt(Dx * Dx + Dz * Dz);
			double Along = -1;
			if (Len > 1e-9)
			{
				const double Fx = FMath::Abs(Dx) / Len, Fz = FMath::Abs(Dz) / Len;
				const bool bXFirst = Fx >= Fz;
				for (int32 Try = 0; Try < 2 && Along < 0; ++Try)
				{
					const bool bX = (Try == 0) == bXFirst;
					const double F = bX ? Fx : Fz;
					if (F < GLANCE) continue;
					Pos.X = bX ? Ox + Dx : Ox; Pos.Z = bX ? Oz : Oz + Dz;
					if (!Hit()) Along = F;
				}
			}
			if (Along >= 0)
			{
				const double Impact = FMath::Abs(Speed) * FMath::Sqrt(FMath::Max(0.0, 1 - Along * Along));
				if (ScrapeT > 0.3 && !bTouch)
				{
					Speed *= 0.3 + 0.7 * Along;
					if (Impact > 0.8 && BumpT <= 0) { BumpT = 0.6; if (OnBump) OnBump(Impact); }
				}
				Speed -= Sign(Speed) * FMath::Min(FMath::Abs(Speed), (2 + 6 * (1 - Along)) * H);
				Lat *= 0.5;
				bTouch = true;
				continue;
			}
			Pos.X = Ox + Dx; Pos.Z = Oz + Dz; // back to the blocked move, for the head-on knock below
		}
		if (Hit())
		{
			Lat = 0;
			const double Impact = FMath::Abs(Speed);
			// HWY-WALL-20261113 (Tom, d68: the truck stopped against nothing off the highway): what stopped it goes in the log, so that
			// an unseen wall met in play names itself (world terms; road-local is x - 8000 in the road's leg).
			if (Impact > 0.8 && BumpT <= 0) { LastStop = FString::Printf(TEXT("stopped at %.1f %.1f (heading %.2f, %.1f m/s) by %s"), Pos.X, Pos.Z, Heading, Impact, *HitWhy()); UE_LOG(LogTemp, Display, TEXT("S47: truck %s"), *LastStop); }
			Pos.X = Ox; Pos.Z = Oz; Heading = Oh;
			Speed = -Sign(Speed) * FMath::Min(1.2, Impact * 0.15);
			if (Impact > 0.8 && BumpT <= 0) { BumpT = 0.6; if (OnBump) OnBump(Impact); }
			break;
		}
	}
	// (SLOPE-STOP-20261123: the slide over, it sits dug in while pushed at the bank, else free)
	if (bBankSlide && BankT >= BANK_SLIDE_S) { Speed = 0; BankState = bPulling && Dir == BankDir ? EBank::Dug : EBank::Free; }
	BumpT -= Dt;
	ScrapeT = bTouch ? 0 : ScrapeT + Dt;
	if (bHandling)
	{
		Odo += FMath::Abs(Speed) * Dt;
		YawSm += (YawRate - YawSm) * (1 - FMath::Exp(-Dt * 4));
	}
	Mph = FMath::Abs(Speed) * 2.23694;
	// ---------- a three-speed automatic, for the sound and the dash ----------
	const double Fwd = FMath::Max(0.0, Speed);
	const double Pull = bPulling ? Go : 0;
	const double Up[2] = { 4.5 + 8 * Pull, 10 + 12 * Pull };
	if (bReverse) Gear = 1;
	else if (Gear < 3 && Fwd > Up[Gear - 1]) Gear++;
	else if (Gear > 1 && Fwd < Up[Gear - 2] - 3.5) Gear--;
	const double WheelRpm = FMath::Abs(Speed) * 60 / (2 * UE_DOUBLE_PI * 0.37);
	const double Coupled = WheelRpm * (bReverse ? 2.08 : RATIOS[Gear - 1]) * FINAL;
	const double SlipRpm = (IDLE + Pull * 1500) * FMath::Max(0.0, 1 - FMath::Abs(Speed) / 7); // the converter slipping
	// (SLOPE-STOP-20261123: the wheels spinning on a bank, the engine runs up and labours, the revs hunting as the tyres catch and lose)
	const double SpinRpm = BankSpin > 0 ? (IDLE + Pull * BANK_SPIN_RPM * BankSpin) * (1 + 0.05 * BankSpin * FMath::Sin(T * 7.3)) : 0.0;
	// a misfire drags the revs down with the pull
	const double Target = bEngine ? FMath::Max(FMath::Max3(IDLE * (0.55 + 0.45 * Power), Coupled, SlipRpm * Power), SpinRpm * Power) : 0;
	Rpm += (Target - Rpm) * (1 - FMath::Exp(-Dt * (bEngine ? 6 : 1.6)));
	Load = bEngine ? Pull * Power : 0;
	// ---------- arrival ----------
	const FS47Box2& Z = Area->EndZone;
	if (!bArrived && Pos.X >= Z.MinX && Pos.X <= Z.MaxX && Pos.Z >= Z.MinZ && Pos.Z <= Z.MaxZ && FMath::Abs(Speed) < 6)
	{
		bArrived = true;
		if (OnArrive) OnArrive();
	}
	// ---------- look: free head within limits, eased back to the road when driving on ----------
	if (LookIn.X != 0 || LookIn.Y != 0) Idle = 0; else Idle += Dt;
	Yaw = FMath::Clamp(Yaw - LookIn.X, -YAW_MAX, YAW_MAX);
	Pitch = FMath::Clamp(Pitch - LookIn.Y, -0.9, 0.6);
	if (LookBox) { Yaw = FMath::Clamp(Yaw, LookBox->Yaw0, LookBox->Yaw1); Pitch = FMath::Clamp(Pitch, LookBox->Pitch0, LookBox->Pitch1); }
	if (Speed > 2 && Idle > 0.8)
	{
		const double K = 1 - FMath::Exp(-Dt * 1.4 * FMath::Min(1.0, Speed / 8));
		Yaw += (0 - Yaw) * K; Pitch += (PITCH0 - Pitch) * K;
	}
	if (Truck) Truck->SetBrake(bBraking);
	Pose(Dt, Steer * WheelLock(Speed, S.Grip));
}

// Heights under the four wheels give the body its height, pitch and roll.
FS47DriveController::FGround FS47DriveController::Ground(bool bForSuspension) const
{
	FGround G;
	if (!Area || !Area->HasHeight()) return G;
	const double Sx = -FMath::Sin(Heading), Sz = -FMath::Cos(Heading); // forward
	const double Rx = FMath::Cos(Heading), Rz = -FMath::Sin(Heading);  // right
	auto At = [&](double F, double R) { return Area->Height(Pos.X + Sx * F + Rx * R, Pos.Z + Sz * F + Rz * R); };
	const FContactAxles Ax = ContactAxles(bForSuspension ? Truck : nullptr);
	const double Span = Ax.Front + Ax.Rear;
	const double Fl = At(Ax.Front, -Ax.HalfTrack), Fr = At(Ax.Front, Ax.HalfTrack);
	const double Rl = At(-Ax.Rear, -Ax.HalfTrack), Rr = At(-Ax.Rear, Ax.HalfTrack);
	const double Front = (Fl + Fr) / 2, Rear = (Rl + Rr) / 2;
	G.Y = Rear + (Front - Rear) * Ax.Rear / Span;
	G.Pitch = FMath::Atan2(Front - Rear, Span);
	G.Roll = FMath::Atan2((Fr + Rr - Fl - Rl) / 2, 2 * Ax.HalfTrack);
	G.At[0] = Fl; G.At[1] = Fr; G.At[2] = Rl; G.At[3] = Rr;
	return G;
}

FString FS47DriveController::HitWhy() const
{
	// (as Hit, one obstacle at a time)
	if (!Area) return TEXT("no area");
	if (Area->Blocked(Pos.X, Pos.Z)) return TEXT("the area's Blocked (a hill, the rim, or the way)");
	const double HalfW=Truck?Truck->HalfWidth()-.05:HALF_W, HalfL=Truck?Truck->HalfLength()-.10:HALF_L;
	const double C = FMath::Cos(Heading), Sn = FMath::Sin(Heading), X = Pos.X, Z = Pos.Z;
	for (int32 I = 0; I < Area->Obstacles.Num(); ++I)
	{
		const FS47Obstacle& O = Area->Obstacles[I];
		bool bHit = false;
		if (O.bCircle)
		{
			const double Dx = O.X - X, Dz = O.Z - Z;
			const double Lx = Dx * C - Dz * Sn, Lz = Dx * Sn + Dz * C;
			const double Qx = Lx - FMath::Clamp(Lx, -HalfW, HalfW), Qz = Lz - FMath::Clamp(Lz, -HalfL, HalfL);
			bHit = Qx * Qx + Qz * Qz < O.R * O.R;
		}
		else
		{
			const double Bx = (O.MinX + O.MaxX) / 2, Bz = (O.MinZ + O.MaxZ) / 2, Hx = (O.MaxX - O.MinX) / 2, Hz = (O.MaxZ - O.MinZ) / 2;
			const double Ac = FMath::Abs(C), As = FMath::Abs(Sn), Dx = Bx - X, Dz = Bz - Z;
			bHit = FMath::Abs(Dx) <= Hx + HalfW * Ac + HalfL * As && FMath::Abs(Dz) <= Hz + HalfW * As + HalfL * Ac
				&& FMath::Abs(Dx * C - Dz * Sn) <= HalfW + Hx * Ac + Hz * As && FMath::Abs(Dx * Sn + Dz * C) <= HalfL + Hx * As + Hz * Ac;
		}
		if (bHit) return O.bCircle ? FString::Printf(TEXT("obstacle %d, a circle r %.2f at %.1f %.1f"), I, O.R, O.X, O.Z)
			: FString::Printf(TEXT("obstacle %d, a box x %.2f..%.2f z %.2f..%.2f"), I, O.MinX, O.MaxX, O.MinZ, O.MaxZ);
	}
	return TEXT("nothing found again");
}

// Overlap of the truck's footprint (an oriented rectangle) with any obstacle.
bool FS47DriveController::Hit() const
{
	const double HalfW=Truck?Truck->HalfWidth()-.05:HALF_W, HalfL=Truck?Truck->HalfLength()-.10:HALF_L;
	const double C = FMath::Cos(Heading), Sn = FMath::Sin(Heading), X = Pos.X, Z = Pos.Z;
	if (Area->Blocked(X, Z)) return true;
	for (const FS47Obstacle& O : Area->Obstacles)
	{
		if (O.bCircle)
		{
			const double Dx = O.X - X, Dz = O.Z - Z;
			if (Dx * Dx + Dz * Dz > FMath::Square(O.R + FMath::Sqrt(HalfW*HalfW+HalfL*HalfL))) continue;
			const double Lx = Dx * C - Dz * Sn, Lz = Dx * Sn + Dz * C;
			const double Qx = Lx - FMath::Clamp(Lx, -HalfW, HalfW), Qz = Lz - FMath::Clamp(Lz, -HalfL, HalfL);
			if (Qx * Qx + Qz * Qz < O.R * O.R) return true;
		}
		else
		{
			const double Bx = (O.MinX + O.MaxX) / 2, Bz = (O.MinZ + O.MaxZ) / 2, Hx = (O.MaxX - O.MinX) / 2, Hz = (O.MaxZ - O.MinZ) / 2;
			const double Ac = FMath::Abs(C), As = FMath::Abs(Sn), Dx = Bx - X, Dz = Bz - Z;
			if (FMath::Abs(Dx) > Hx + HalfW * Ac + HalfL * As) continue;
			if (FMath::Abs(Dz) > Hz + HalfW * As + HalfL * Ac) continue;
			if (FMath::Abs(Dx * C - Dz * Sn) > HalfW + Hx * Ac + Hz * As) continue;
			if (FMath::Abs(Dx * Sn + Dz * C) > HalfL + Hx * As + Hz * Ac) continue;
			return true;
		}
	}
	return false;
}

// Body on its springs, then the camera at the driver's eye. With dt 0 the body settles on
// its springs (Place()), unless settle is false (Adopt(): it keeps its give and speed).
void FS47DriveController::Pose(double Dt, double WheelAngle, bool bSettle)
{
	const FGround G = Ground();
	FBody& B = Body;
	const double Rough = RoughOf(Surface);
	const double Fast = FMath::Min(1.0, FMath::Abs(Speed) / 12);
	const double Tt = T;
	// bumps: a few unrelated sines, scaled by surface and speed (bHandling, not in Drive.ts: by the
	// metres rolled rather than the clock, so a stopped truck is still and the ground sets the beat)
	const double Bump = (!bHandling
		? Rough * Fast * 0.025 * (FMath::Sin(Tt * 13.1) * 0.5 + FMath::Sin(Tt * 21.7 + 1.1) * 0.3 + FMath::Sin(Tt * 34.3 + 2.3) * 0.2)
		: Rough * Fast * 0.025 * (FMath::Sin(Odo * 1.7) * 0.5 + FMath::Sin(Odo * 2.9 + 1.1) * 0.3 + FMath::Sin(Odo * 4.6 + 2.3) * 0.2))
		// (SLOPE-STOP-20261123: the body shudders while the wheels spin on a bank; nothing when they do not)
		+ (BankSpin > 0 ? BankSpin * BANK_SHUDDER * (FMath::Sin(Tt * 29.0) * 0.6 + FMath::Sin(Tt * 41.3 + 0.4) * 0.4) : 0.0);
	// positive in a right turn: the body leans left (bHandling: what the tyres actually pull)
	const double LatAcc = bHandling ? LatG : -Speed * YawRate;
	// (bHandling, not in Drive.ts: a high CJ-7 squats, dives and leans a little more)
	const double Tp = !bHandling ? G.Pitch + FMath::Clamp(Accel * 0.0025, -0.03, 0.015) + Bump * 0.6
		: G.Pitch + FMath::Clamp(Accel * 0.004, -0.05, 0.03) + Bump * 0.6;
	const double Tr = !bHandling ? G.Roll + FMath::Clamp(LatAcc * 0.005, -0.05, 0.05)
		: G.Roll + FMath::Clamp(LatAcc * 0.009, -0.075, 0.075);
	const double H = FMath::Max(0., Dt);
	auto Spring = [&](double& X, double& Vx, double Target, double K, double C)
	{
		if (Dt <= 0) { if (bSettle) { X = Target; Vx = 0; } return; }
		// Exact damped spring for this frame's target: the same stiffness and damping stay
		// stable through a hitch, without shortening the driving step or the game clock.
		// (Underdamped: K > (C/2)^2 on every axis.)
		const double Damping = C / 2, W = FMath::Sqrt(K - Damping * Damping);
		const double Decay = FMath::Exp(-Damping * H);
		const double Cos = FMath::Cos(W * H), SinOverW = FMath::Sin(W * H) / W;
		const double Offset = X - Target, BeforeV = Vx;
		X = Target + Decay * (Offset * Cos + (BeforeV + Damping * Offset) * SinOverW);
		Vx = Decay * (BeforeV * Cos - (Damping * BeforeV + K * Offset) * SinOverW);
	};
	if (!bHandling)
	{
		Spring(B.Y, B.VY, G.Y + Bump, 140, 18);
		Spring(B.Pitch, B.VP, Tp, 140, 18);
		Spring(B.Roll, B.VR, Tr, 140, 18);
	}
	else
	{
		// (not in Drive.ts) single knocks on rough ground: one chance every KNOCK_STEP metres,
		// the same stones on every drive over the same stretch of the same length
		if (Dt > 0)
		{
			const int64 Cell = int64(FMath::FloorToDouble(Odo / KNOCK_STEP));
			if (Cell != KnockCell)
			{
				KnockCell = Cell;
				const uint32 Seed = uint32(Cell) * 3u;
				if (U01(Seed) < Rough * 0.15)
				{
					const double J = Rough * (0.3 + 0.7 * Fast);
					B.VY -= 0.3 * J;
					B.VP += (U01(Seed + 1) - 0.5) * 0.3 * J;
					B.VR += (U01(Seed + 2) - 0.5) * 0.4 * J;
				}
			}
		}
		// softer springs, each axis its own: lift, pitch, roll
		Spring(B.Y, B.VY, G.Y + Bump, 110, 14);
		Spring(B.Pitch, B.VP, Tp, 70, 10);
		Spring(B.Roll, B.VR, Tr, 55, 8);
		// the wheels are part of the body's mesh: it may not sink into or float off its ground
		if (Dt > 0)
		{
			if (B.Y < G.Y - BODY_GIVE) { B.Y = G.Y - BODY_GIVE; B.VY = FMath::Max(0.0, B.VY); }
			else if (B.Y > G.Y + BODY_GIVE) { B.Y = G.Y + BODY_GIVE; B.VY = FMath::Min(0.0, B.VY); }
		}
	}
	const FQuat Qb = S47Three::Euler(B.Pitch, Heading, B.Roll, TEXT("YXZ"));
	if (Truck)
	{
		Truck->SetPose(FVector(Pos.X, B.Y, Pos.Z), FVector(B.Pitch, Heading, B.Roll));
		Truck->SetDriving(true);
		Truck->SetSteer(Steer);
		// the wheels stay on the ground while the body rides its springs: each one hangs as far
		// below its place on the body as the ground is (fl, fr, rl, rr)
		const double Sr = FMath::Sin(B.Roll) * FMath::Cos(B.Pitch), Sp = FMath::Sin(B.Pitch);
		const FContactAxles Ax = ContactAxles(Truck);
		double Drops[4];
		for (int32 i = 0; i < 4; ++i) Drops[i] = G.At[i] - (B.Y + ((i % 2) ? Ax.HalfTrack : -Ax.HalfTrack) * Sr - (i < 2 ? -Ax.Front : Ax.Rear) * Sp);
		Truck->SetWheelDrops(Drops);
		// (SLOPE-STOP-20261123: the wheels turn at the tread's speed, spinning on a bank while the truck stands or slides back)
		Truck->Update(Dt, BankSpin > 0 ? Speed + BankDir * BankSpin * BANK_SPIN_MS : Speed, WheelAngle);
	}
	// camera: the eye, a little engine shake and road vibration (SLOPE-STOP-20261123: and the shudder of wheels spinning on a bank)
	const double Eng = bCameraMotion && Rpm > 50 ? (0.0004 + 0.0008 * FMath::Min(1.0, Rpm / 3000)) * (0.5 + Load) : 0;
	const double Road = bCameraMotion ? (Rough * 0.01 + 0.001) * (BankSpin > 0 ? FMath::Max(Fast, BANK_SHAKE * BankSpin) : Fast) : 0;
	FVector V = Truck ? Truck->DriverEye : FVector(-0.42, 1.48, 0.2);
	V.Y += FMath::Sin(Tt * 47.3) * Eng + FMath::Sin(Tt * 17.9 + 0.7) * Road * 0.5;
	V.X += FMath::Sin(Tt * 23.1 + 2.1) * Road * 0.3;
	// (bHandling, not in Drive.ts) the head lags a little: back as the truck pulls, forward as it
	// brakes, out of a turn; and looks a little into the turn when the player leaves the view be
	const bool bHead = bHandling && bCameraMotion;
	if (!bHead) { HeadX = 0; HeadZ = 0; TurnLook = 0; }
	else if (Dt > 0)
	{
		const double Kh = 1 - FMath::Exp(-Dt * 6);
		HeadZ += (FMath::Clamp(Accel * 0.008, -0.04, 0.04) - HeadZ) * Kh;
		HeadX += (FMath::Clamp(-LatAcc * 0.005, -0.03, 0.03) - HeadX) * Kh;
		const double WantLook = Idle > 0.8 && Speed > 2 ? FMath::Clamp(YawSm * 0.3, -0.07, 0.07) : 0;
		TurnLook += (WantLook - TurnLook) * (1 - FMath::Exp(-Dt * 2.5));
	}
	if (bHead) { V.X += HeadX; V.Z += HeadZ; }
	// Keep the physical truck on its springs; the comfort view follows the ground without sway.
	const FQuat EyeBody = bCameraMotion ? Qb : S47Three::Euler(0, Heading, 0, TEXT("YXZ"));
	CamPos = EyeBody.RotateVector(V) + FVector(Pos.X, bCameraMotion ? B.Y : G.Y, Pos.Z);
	const double Jitter = (FMath::Sin(Tt * 19.3) * 0.6 + FMath::Sin(Tt * 29.9 + 1.7) * 0.4) * Road * 0.5;
	const FQuat Qh = S47Three::Euler(Pitch + Jitter, bHead ? Yaw + TurnLook : Yaw, 0, TEXT("YXZ"));
	CamQuat = EyeBody * Qh;
}

// ---------- the self tests ----------

bool S47Drive::SelfTest(TArray<FString>& Lines)
{
	const S47Relief::FSuspend FlatLand;   // (the web version's numbers are for the land without Freeform's relief)
	const S47OpenLand::FSuspend WebRules; // (and for the areas' own limits)
	const S47StationSeam::FSuspend WebTrench; // (and for STATION 01's ground as the web version drew it, its trench too: WORLD-01)
	bool bOk = true;
	auto Check = [&](bool bPass, const FString& What) { Lines.Add(FString(bPass ? TEXT("ok   drive: ") : TEXT("FAIL drive: ")) + What); bOk &= bPass; };
	auto Near = [](double A, double B, double Tol = 1e-9) { return FMath::Abs(A - B) <= Tol; };
	auto Near3 = [&Near](const FVector& A, const FVector& B, double Tol) { return Near(A.X, B.X, Tol) && Near(A.Y, B.Y, Tol) && Near(A.Z, B.Z, Tol); };
	auto DinerOrigin = [] { const S47RoadShape::FDinerAt& D = S47RoadShape::DINER(); return FVector(8000 + D.X, D.Y + 0.1, D.Z); };
	Check(Near(FS47DriveController::LockAt(0, 1), 32 * UE_DOUBLE_PI / 180), TEXT("full lock at a standstill is 32 degrees"));
	{
		// A planar ramp cannot distinguish wheelbases. Test both a crest and a dip with crossfall.
		struct FTwistedRoad : IS47DriveArea
		{
			double Bend = 1;
			virtual FS47Surface Surface(double, double) const override { return {}; }
			virtual bool HasHeight() const override { return true; }
			virtual double Height(double X, double Z) const override { return Bend * (.03 * Z * Z + .018 * X * Z + .012 * X * X); }
		} Road;
		FS47Truck Vehicle;
		FS47DriveController Drive(&Vehicle, &Road);
		Drive.Place(FVector::ZeroVector, 0);
		const FVector OldPosition = Vehicle.Position, OldRotation = Vehicle.Rotation;
		Vehicle.bJeep2 = true;
		Vehicle.bPersonalVehicle = true;
		Drive.Place(FVector::ZeroVector, 0);
		Check(Vehicle.Position.Equals(OldPosition, 1e-9) && Vehicle.Rotation.Equals(OldRotation, 1e-9), TEXT("the personal vehicle keeps the original axle samples"));
		Vehicle.bPersonalVehicle = false;
		bool bContact = true;
		for (double SignOfBend : { -1., 1. })
		{
			Road.Bend = SignOfBend;
			Drive.Place(FVector::ZeroVector, 0);
			for (int32 I = 0; I < 4; ++I)
			{
				const FVector Hub = S47Jeep::Hubs[I];
				const FVector Foot = Vehicle.LocalToWorld(FVector(Hub.X, Vehicle.Drops[I], Hub.Z));
				bContact &= Near(Foot.Y, Road.Height(Foot.X, Foot.Z), .001);
			}
		}
		Check(bContact, TEXT("Jeep 2: all four contact points within 1 mm on a twisted crest and dip"));
	}
	{
		struct FComfortRoad : IS47DriveArea
		{
			virtual FS47Surface Surface(double, double) const override { return { ES47SurfaceKind::Gravel, 1, 30, .8 }; }
		} A;
		FS47DriveController Moving(nullptr, &A), Calm(nullptr, &A);
		Calm.bCameraMotion = false;
		Moving.Place(FVector::ZeroVector, 0); Calm.Place(FVector::ZeroVector, 0);
		for (int32 I = 0; I < 120; ++I) { Moving.Update(1. / 60., { .12, 1 }, FVector2D::ZeroVector); Calm.Update(1. / 60., { .12, 1 }, FVector2D::ZeroVector); }
		const FQuat LevelBody = S47Three::Euler(0, Calm.Heading, 0, TEXT("YXZ"));
		const FVector ExpectedEye = LevelBody.RotateVector(FVector(-.42, 1.48, .2)) + Calm.Pos;
		Check(Near3(Moving.Pos, Calm.Pos, 1e-12) && Near(Moving.Speed, Calm.Speed) && Near(Moving.Heading, Calm.Heading), TEXT("camera comfort preserves the vehicle's motion and handling"));
		Check(Near3(Calm.CamPos, ExpectedEye, 1e-9) && Calm.CamQuat.Equals(LevelBody * S47Three::Euler(Calm.Look().Y, Calm.Look().X, 0, TEXT("YXZ")), 1e-9), TEXT("comfort camera omits suspension sway, road vibration and engine shake"));
	}
	{
		// TRUCK-SWITCHES-20261118: the key turned off (US47World::CabIgnition: bEngine false) the truck does not drive on full throttle;
		// turned on again, it does
		struct FFlatRoad : IS47DriveArea
		{
			virtual FS47Surface Surface(double, double) const override { return { ES47SurfaceKind::Gravel, 1, 30, .8 }; }
		} A;
		for (const bool bHandling : { false, true })
		{
			FS47DriveController D(nullptr, &A);
			D.bHandling = bHandling;
			D.Place(FVector::ZeroVector, 0);
			D.bEngine = false;
			for (int32 I = 0; I < 180; ++I) D.Update(1. / 60., { 0, 1 }, FVector2D::ZeroVector);
			const double Off = FMath::Abs(D.Speed), Moved = FVector::Dist(D.Pos, FVector::ZeroVector);
			D.bEngine = true;
			for (int32 I = 0; I < 180; ++I) D.Update(1. / 60., { 0, 1 }, FVector2D::ZeroVector);
			Check(Off < .05 && Moved < .05 && D.Speed > 1, FString::Printf(TEXT("%s: with the key off full throttle does not move the truck (%.3f m/s, %.3f m); on, it drives (%.1f m/s)"), bHandling ? TEXT("handling") : TEXT("web handling"), Off, Moved, D.Speed));
		}
	}
	for (const bool bHandling : { false, true })
	{
		struct FHitchRoad : IS47DriveArea
		{
			virtual FS47Surface Surface(double, double) const override { return { ES47SurfaceKind::Gravel, 1, 30, .8 }; }
			virtual bool HasHeight() const override { return true; }
			virtual double Height(double X, double Z) const override { return .25 * FMath::Sin(X * .9) + .18 * FMath::Sin(Z * .47); }
		} A;
		// An unbound truck records the actual body pose without creating scene components.
		FS47Truck Truck;
		FS47DriveController D(&Truck, &A);
		D.bHandling = bHandling;
		D.Place(FVector::ZeroVector, 0);
		const double Steps[] = { .016, .2, .33 };
		bool bBounded = true;
		double LowGround = 1, HighGround = -1;
		for (int32 I = 0; I < 90; ++I)
		{
			D.Update(Steps[I % UE_ARRAY_COUNT(Steps)], { .13, .8 }, FVector2D::ZeroVector);
			const double GroundY = A.Height(D.Pos.X, D.Pos.Z);
			LowGround = FMath::Min(LowGround, GroundY); HighGround = FMath::Max(HighGround, GroundY);
			bBounded &= !Truck.Position.ContainsNaN() && !Truck.Rotation.ContainsNaN()
				&& FMath::Abs(Truck.Position.Y) < 1 && FMath::Abs(Truck.Rotation.X) < .8 && FMath::Abs(Truck.Rotation.Z) < .8
				&& !D.CamPos.ContainsNaN() && !D.CamQuat.ContainsNaN() && D.CamQuat.IsNormalized()
				&& FVector::Dist(D.CamPos, FVector(D.Pos.X, GroundY, D.Pos.Z)) < 3;
		}
		Check(bBounded && D.Pos.Size() > 10 && HighGround - LowGround > .1 && FMath::IsFinite(D.Slip()),
			bHandling ? FString(TEXT("with the fuller handling (bHandling): body and driver camera remain finite and bounded over uneven ground with alternating 16/200/330 ms frames"))
				: FString(TEXT("body and driver camera remain finite and bounded over uneven ground with alternating 16/200/330 ms frames")));
	}
	// ---------- the fuller handling (bHandling; not in Drive.ts) ----------
	{
		// full lock at 15 m/s: dirt lets the truck slide outwards, asphalt holds it
		struct FFlat : IS47DriveArea
		{
			FS47Surface S;
			virtual FS47Surface Surface(double, double) const override { return S; }
		} Dirt, Tar;
		Dirt.S = { ES47SurfaceKind::Dirt, 0.55, 10, 0.8 };
		Tar.S = { ES47SurfaceKind::Asphalt, 1, 30, 0.05 };
		auto PeakSlip = [](IS47DriveArea& A, bool bHandling, double& Turned)
		{
			FS47DriveController D(nullptr, &A);
			D.bHandling = bHandling;
			D.Place(FVector::ZeroVector, 0);
			D.Speed = 15;
			double Peak = 0;
			for (int32 I = 0; I < 120; ++I) { D.Update(1. / 60., { 1, 0 }, FVector2D::ZeroVector); Peak = FMath::Max(Peak, D.Slip()); }
			Turned = -D.Heading;
			return Peak;
		};
		double TurnDirt = 0, TurnTar = 0, TurnOff = 0;
		const double SlipDirt = PeakSlip(Dirt, true, TurnDirt), SlipTar = PeakSlip(Tar, true, TurnTar), SlipOff = PeakSlip(Dirt, false, TurnOff);
		Lines.Add(FString::Printf(TEXT("     handling: peak slip at full lock from 15 m/s, dirt %.3f, asphalt %.3f (turned %.2f / %.2f rad)"), SlipDirt, SlipTar, TurnDirt, TurnTar));
		Check(SlipDirt > 0.35 && SlipTar < 0.1 && SlipOff == 0 && TurnDirt > 0.3 && TurnDirt < 3 && TurnTar > 0.3 && TurnTar < 3,
			TEXT("handling: at full lock from 15 m/s the truck slides on dirt, hardly on asphalt, turns the way it is steered and never spins"));
	}
	{
		// downhill: only the fuller handling lets the slope pull
		struct FHill : IS47DriveArea
		{
			virtual FS47Surface Surface(double, double) const override { return { ES47SurfaceKind::Asphalt, 1, 30, 0.05 }; }
			virtual bool HasHeight() const override { return true; }
			virtual double Height(double, double Z) const override { return 0.15 * Z; } // heading 0 (towards -Z) runs downhill
		} A;
		FS47DriveController On(nullptr, &A), Off(nullptr, &A);
		On.bHandling = true;
		On.Place(FVector::ZeroVector, 0); Off.Place(FVector::ZeroVector, 0);
		On.Speed = Off.Speed = 8;
		for (int32 I = 0; I < 120; ++I) { On.Update(1. / 60., { 0, 0 }, FVector2D::ZeroVector); Off.Update(1. / 60., { 0, 0 }, FVector2D::ZeroVector); }
		FS47DriveController Parked(nullptr, &A);
		Parked.bHandling = true;
		Parked.Place(FVector::ZeroVector, 0);
		for (int32 I = 0; I < 120; ++I) Parked.Update(1. / 60., { 0, 0 }, FVector2D::ZeroVector);
		Lines.Add(FString::Printf(TEXT("     handling: 2 s coasting down 15%% from 8 m/s, %.3f m/s with it, %.3f m/s without"), On.Speed, Off.Speed));
		Check(On.Speed > 8 && Off.Speed < 8 && On.Speed > Off.Speed + 0.5 && Parked.Speed == 0 && Parked.Pos.Size() < 1e-9,
			TEXT("handling: a downhill gains speed only with the fuller handling, and a truck stopped on it stays put"));
	}
	{
		// a wall along the way, met at 20 degrees: the truck glances along it
		struct FWall : IS47DriveArea
		{
			FWall() { Obstacles.Add(FS47Obstacle::Box(3, 4, -1000, 1000)); }
			virtual FS47Surface Surface(double, double) const override { return { ES47SurfaceKind::Asphalt, 1, 30, 0.05 }; }
		} A;
		const double H0 = -20 * UE_DOUBLE_PI / 180; // turned 20 degrees right, towards the wall at x 3
		FS47DriveController On(nullptr, &A), Off(nullptr, &A);
		On.bHandling = true;
		int32 Bumps = 0;
		On.OnBump = [&Bumps](double) { Bumps++; };
		On.Place(FVector(0.5, 0, 0), H0); Off.Place(FVector(0.5, 0, 0), H0);
		On.Speed = Off.Speed = 12;
		for (int32 I = 0; I < 30; ++I) { On.Update(1. / 60., { 0, 0 }, FVector2D::ZeroVector); Off.Update(1. / 60., { 0, 0 }, FVector2D::ZeroVector); }
		Lines.Add(FString::Printf(TEXT("     handling: 0.5 s after a 20 degree knock at 12 m/s, %.3f m/s and %.2f m on with it, %.3f m/s without"), On.Speed, -On.Pos.Z, Off.Speed));
		Check(On.Speed >= 6 && -On.Pos.Z > 3 && On.Pos.X < 3 && Bumps == 1 && Off.Speed <= 1.2,
			TEXT("handling: a glancing knock slides along the wall and keeps at least half the speed (head-on still stops)"));
	}
	// ---------- SLOPE-STOP-20261123 (REACH-HUMAN-20261109): a bank too steep to climb (bSlopeFeel) ----------
	{
		// the curve: a firm, even bog-down of a second or two, never harder than about 1 g, bitten into over a little way
		bool bCurve = true;
		double LastDecel = 0;
		for (double V = 0; V <= 30; V += 0.5)
		{
			const double Dc = S47Drive::BankDecel(V), Secs = V / Dc;
			bCurve &= Dc >= BANK_AMIN && Dc <= BANK_AMAX && Dc >= LastDecel - 1e-9 && S47Drive::BankLook(V) >= V * V / (2 * Dc) + BANK_REST - 1e-9;
			if (V >= 4 && V <= 20) bCurve &= Secs >= 1.0 && Secs <= 2.2;
			LastDecel = Dc;
		}
		Lines.Add(FString::Printf(TEXT("     slope feel: bog-down %.1f m/s^2 over %.2f s from 6 m/s, %.1f over %.2f s from 12, %.1f over %.2f s from 18; it begins %.1f / %.1f / %.1f m out"),
			S47Drive::BankDecel(6), 6 / S47Drive::BankDecel(6), S47Drive::BankDecel(12), 12 / S47Drive::BankDecel(12), S47Drive::BankDecel(18), 18 / S47Drive::BankDecel(18),
			S47Drive::BankLook(6), S47Drive::BankLook(12), S47Drive::BankLook(18)));
		Check(bCurve, TEXT("slope feel: the bog-down's curve rises with the speed, stays within 2.5..10 m/s^2, stops from 4 to 20 m/s in 1 to 2.2 s, and begins far enough out for it"));
		const double Found = S47Drive::FirstAlong([](double At) { return At >= 7.3; }, 20, 1);
		Check(FMath::Abs(Found - 7.3) < 0.03 && S47Drive::FirstAlong([](double At) { return At >= 30; }, 20, 1) >= 1e8 && S47Drive::FirstAlong([](double) { return true; }, 20, 1) >= 1e8,
			FString::Printf(TEXT("slope feel: the probe finds a bank 7.3 m ahead at %.3f m, none past its reach, and none when it starts in one"), Found));
	}
	{
		// A bank whose line is z = -40 (heading 0 runs towards -Z): the centre may not pass it, Blocked there as Freeform's hills are
		// (FS47RoadArea::TooSteep), with a fan rising 1 in 5 over the last 12 m. Full throttle at it all the way, from three speeds.
		struct FBank : IS47DriveArea
		{
			virtual FS47Surface Surface(double, double) const override { return { ES47SurfaceKind::Gravel, 0.75, 20, 0.4 }; }
			virtual bool HasHeight() const override { return true; }
			virtual double Height(double, double Z) const override { return Z < -28 ? 0.2 * (-28 - Z) : 0; }
			virtual bool Blocked(double, double Z) override { return Z <= -40; }
			virtual bool TooSteep(double, double Z) const override { return Z <= -40; }
		} Bank;
		struct FBankRun { double Bite = -1, Rest = -1, PeakA = 0, Jerk = 0, Furthest = 0, Back = 0, Spin = 0, Rpm = 0, Load = 0, Wheels = 0, Away = 0; int32 Knocks = 0, Slides = 0; bool bStop = false; };
		auto RunAt = [&Bank](double V0, bool bFeel)
		{
			FBankRun R;
			FS47DriveController D(nullptr, &Bank);
			D.bHandling = true; D.bSlopeFeel = bFeel;
			D.OnBump = [&R](double) { R.Knocks++; };
			// four metres to run before the bog-down may begin at this speed
			D.Place(FVector(0, 0, -(40 - BANK_MARGIN - S47Drive::BankLook(V0) - 4)), 0);
			D.Speed = V0;
			const double Step = 1. / 60;
			double LastA = 0, Clock = 0;
			for (int32 I = 0; I < 60 * 7; ++I)
			{
				D.Update(Step, { 0, 1 }, FVector2D::ZeroVector);
				Clock += Step;
				R.Furthest = FMath::Max(R.Furthest, -D.Pos.Z);
				if (R.Bite < 0 && D.LongAccel() < -1) R.Bite = Clock;
				if (R.Bite >= 0 && R.Rest < 0 && D.Speed >= 0 && D.Speed < BANK_CREEP_V + .05) R.Rest = Clock;
				if (R.Bite >= 0 && R.Rest < 0) { R.PeakA = FMath::Max(R.PeakA, -D.LongAccel()); R.Jerk = FMath::Max(R.Jerk, FMath::Abs(D.LongAccel() - LastA)); }
				LastA = D.LongAccel();
			}
			R.Back = R.Furthest + D.Pos.Z;
			R.Spin = D.Spin(); R.Rpm = D.Rpm; R.Load = D.Load; R.Wheels = D.WheelSpeed(); R.Slides = D.BankSlides; R.bStop = !D.LastStop.IsEmpty();
			// and off it again: S held, it changes into reverse and backs away
			const double Was = -D.Pos.Z;
			for (int32 I = 0; I < 60 * 3; ++I) D.Update(Step, { 0, -1 }, FVector2D::ZeroVector);
			R.Away = Was + D.Pos.Z;
			return R;
		};
		const double Speeds[] = { 6, 12, 18 };
		bool bAll = true;
		for (const double V0 : Speeds)
		{
			const FBankRun On = RunAt(V0, true), Off = RunAt(V0, false);
			Lines.Add(FString::Printf(TEXT("     slope feel from %.0f m/s: bites at %.2f s, at rest %.2f s later, at most %.1f m/s^2 (%.2f a frame), %.2f m short of the limit, slid back %.2f m; ")
				TEXT("then spin %.2f, %.0f rpm, load %.2f, tread %.1f m/s; %d knocks; backed off %.1f m. Without it: %d knock(s), %.2f m short"),
				V0, On.Bite, On.Rest - On.Bite, On.PeakA, On.Jerk, 40 - On.Furthest, On.Back, On.Spin, On.Rpm, On.Load, On.Wheels, On.Knocks, On.Away, Off.Knocks, 40 - Off.Furthest));
			bAll &= On.Bite > 0 && On.Rest > On.Bite && On.Rest - On.Bite >= 0.8 && On.Rest - On.Bite <= 2.6 && On.PeakA <= BANK_AMAX + 0.05 && On.Jerk <= 1.5
				&& On.Furthest < 40 && On.Furthest > 40 - BANK_MARGIN - 0.15 && On.Back > 0.4 && On.Back < 1.1 && On.Knocks == 0 && !On.bStop && On.Slides == 1
				&& On.Spin > 0.8 && On.Rpm > 2400 && On.Load > 0.99 && On.Wheels > 5 && On.Away > 2
				&& Off.Knocks >= 1 && Off.bStop && Off.Furthest < 40 && Off.Furthest - On.Furthest >= -0.05 && Off.Furthest - On.Furthest < 0.5;
		}
		Check(bAll, TEXT("slope feel: at a bank too steep to climb the truck bogs down over a second or two, rests just short of the same limit Blocked keeps, slides back a little and sits with its wheels spinning and the engine labouring, then backs off; without it, it knocks"));
	}
	{
		// away from any bank the feel changes nothing: the same 5 s of throttle, steering and brake over uneven ground, with it and without
		struct FRough : IS47DriveArea
		{
			virtual FS47Surface Surface(double, double) const override { return { ES47SurfaceKind::Dirt, 0.55, 12, 0.8 }; }
			virtual bool HasHeight() const override { return true; }
			virtual double Height(double X, double Z) const override { return .25 * FMath::Sin(X * .9) + .18 * FMath::Sin(Z * .47); }
		} Rough;
		FS47DriveController With(nullptr, &Rough), Without(nullptr, &Rough);
		With.bHandling = Without.bHandling = true; With.bSlopeFeel = true;
		With.Place(FVector::ZeroVector, 0.3); Without.Place(FVector::ZeroVector, 0.3);
		bool bSame = true;
		for (int32 I = 1; I <= 300; ++I)
		{
			FS47DriveIn In; In.Throttle = I < 180 ? 1 : I < 240 ? 0 : -1; In.Steer = I > 60 && I < 150 ? 0.6 : I >= 150 && I < 200 ? -0.8 : 0;
			With.Update(1. / 60, In, FVector2D::ZeroVector); Without.Update(1. / 60, In, FVector2D::ZeroVector);
			bSame &= With.Pos == Without.Pos && With.Speed == Without.Speed && With.Heading == Without.Heading && With.Rpm == Without.Rpm && With.CamPos == Without.CamPos && With.Spin() == 0;
		}
		Check(bSame && With.Pos.Size() > 10, TEXT("slope feel: away from a bank the truck drives exactly as without it"));
	}
	{
		// on foot: walking (1.9 m/s) at a bank whose foot is 8 m ahead, where a step into the steep is not taken (US47World::OnLand)
		FS47WalkBank W;
		const double Foot = 8, Step = 1. / 60;
		double X = 0, Furthest = 0, Slowest = 1, Clock = 0, First = -1, LastSlip = -10, Gap = 1e9, SlipFrom = 0, SlipMost = 0, SlipLeast = 1e9;
		int32 Slips = 0;
		for (int32 I = 0; I < 60 * 10; ++I)
		{
			Clock += Step;
			const double Dist = Foot - X, Asked = 1.9 * Step, K = W.Pace(Dist), Go = Asked * K, Moved = Go < Dist ? Go : 0;
			X += Moved;
			if (Dist < 0.5 && K > 0) Slowest = FMath::Min(Slowest, K);
			if (W.Stepped(Dist, Go, Moved)) { ++Slips; if (First < 0) First = Clock; Gap = FMath::Min(Gap, Clock - LastSlip); LastSlip = Clock; SlipFrom = X; }
			const bool bWas = W.Slipping();
			X -= W.Slip(Step);
			if (bWas && !W.Slipping()) { SlipMost = FMath::Max(SlipMost, SlipFrom - X); SlipLeast = FMath::Min(SlipLeast, SlipFrom - X); }
			Furthest = FMath::Max(Furthest, X);
		}
		Lines.Add(FString::Printf(TEXT("     slope feel on foot: at the foot %.3f m short after %.2f s, %.0f%% of the pace in its last half metre, %d slips of %.2f..%.2f m at least %.2f s apart"),
			Foot - Furthest, First, Slowest * 100, Slips, SlipLeast, SlipMost, Gap));
		Check(Furthest < Foot && Furthest > Foot - 0.05 && Slowest < 0.5 && First > 0 && First < Foot / 1.9 + 2.5 && Slips >= 2 && Gap >= 1.2 && SlipLeast > 0.12 && SlipMost < 0.35
			&& W.Pace(1e9) == 1.0 && W.Pace(WALKBANK_FEEL_M) == 1.0,
			TEXT("slope feel on foot: the walk slows over its last metres to the foot of the steep, never past it, slips back a little there and, pushed on, again now and then; away from it the pace is as before"));
	}
	{
		// SteerFor is the inverse of the step: the curvature it asks for is the curvature driven
		FS47OldRoad A(FVector(8000, 0, 0));
		FS47DriveController D(nullptr, &A);
		D.Place(A.Start.Pos, A.Start.Heading);
		const double Kappa = 0.02, Steer = D.SteerFor(Kappa);
		const double Beta = FMath::Atan(1.5 / 3.3 * FMath::Tan(Steer * FS47DriveController::LockAt(D.Speed, D.Surface.Grip)));
		Check(Near(FMath::Sin(Beta) / 1.5, Kappa, 1e-9), TEXT("the autopilot's steer for a curvature (steerFor) is the bicycle step's inverse"));
	}
	// ---------- the web version's own answers to the same questions (the running game, 22 October 2026) ----------
	struct FPt { double X, Z, H; FS47Surface S; bool B; double G; };
	auto SameSurface = [&Near](const FS47Surface& A, const FS47Surface& B) { return A.Kind == B.Kind && Near(A.Grip, B.Grip) && Near(A.Top, B.Top) && Near(A.Rough, B.Rough); };
	{
		FS47RoadArea Road(FVector(8000, 0, 0));
		const FVector O = DinerOrigin();
		FS47Surface Lot; Lot.Kind = ES47SurfaceKind::Gravel; Lot.Grip = 0.75; Lot.Top = 20; Lot.Rough = 0.4;
		Road.Lots.Add({ { O.X + 3.6, O.X + 16, O.Z - 16, O.Z + 16 }, Lot, O.Y });
		const FPt Pts[] = {
			{ 8000.0, 300.0, -1.6472400840117127, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.05 }, false, 0 },
			{ 7998.2, 495.0, -2.385615930222659, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.05 }, false, 0 },
			{ 7990.0, 520.0, -2.360646990242021, { ES47SurfaceKind::Gravel, 0.75, 20.0, 0.4 }, false, 0 },
			{ 7900.0, 505.0, -1.5878383828281404, { ES47SurfaceKind::Dirt, 0.6, 12.0, 0.6 }, false, 0 },
			{ 7700.0, 497.0, -0.14529339589901952, { ES47SurfaceKind::Gravel, 0.75, 20.0, 0.4 }, false, 0 },
			{ 7520.0, 513.0, 0.3336661244091932, { ES47SurfaceKind::Dirt, 0.6, 12.0, 0.6 }, false, 0 },
			{ 7420.0, 530.0, -0.14877057566776877, { ES47SurfaceKind::Gravel, 0.75, 20.0, 0.4 }, false, 0 },
			{ 8030.0, 900.0, -2.58843731880188, { ES47SurfaceKind::Dirt, 0.55, 12.0, 0.8 }, false, 0 },
			{ 7985.0, 1999.0, 4.309006389843889, { ES47SurfaceKind::Gravel, 0.75, 20.0, 0.4 }, false, 0 },
			{ 8003.0, 2000.0, 4.305568889843889, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.05 }, false, 0 },
			{ 8100.0, 1990.0, 3.4740392169952394, { ES47SurfaceKind::Dirt, 0.55, 12.0, 0.8 }, false, 0 },
			{ 8000.0, -100.0, -0.22953429630662103, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.05 }, false, 0 },
			{ 8150.0, 1200.0, -0.34592832995414735, { ES47SurfaceKind::Dirt, 0.55, 12.0, 0.8 }, false, 0 },
			{ 7600.0, 300.0, -0.9422612190246582, { ES47SurfaceKind::Dirt, 0.55, 12.0, 0.8 }, false, 0 },
		};
		int32 Bad = 0;
		for (const FPt& P : Pts) { if (!Near(Road.Height(P.X, P.Z), P.H, 1e-4) || !SameSurface(Road.Surface(P.X, P.Z), P.S)) { Bad++; Lines.Add(FString::Printf(TEXT("     road at %.1f %.1f: %.5f (web %.5f)"), P.X, P.Z, Road.Height(P.X, P.Z), P.H)); } }
		Check(Bad == 0, TEXT("the road's height and surface at 14 points"));
		Check(Near3(Road.Start.Pos, FVector(7998.2, -2.3856159302226585, 495.0), 1e-4) && Near(Road.Start.Heading, 3.141592653589793), TEXT("the road's start"));
		Check(Near3(Road.End.Pos, FVector(7397.0, -0.29962555410858577, 532.0), 1e-4) && Near(Road.End.Heading, 1.5707963267948966), TEXT("the road's end"));
		Check(Road.Route.Num() == 104 && Near3(Road.Route[0], FVector(7998.2, 0.1115625, 0.0), 1e-4) && Near3(Road.Route[10], FVector(7998.2, 0.08261357274850199, 100.0), 1e-4) && Near3(Road.Route[60], FVector(7911.307499280659, -1.6287524630593568, 515.8608861396763), 1e-4) && Near3(Road.Route[103], FVector(7399.986887362203, -0.27753310583991136, 531.7724165523897), 1e-4), TEXT("the road's route to the gate (the survey track's points)"));
	}
	{
		const TArray<FVector>& R = S47Legs::RoadRoute(TEXT("station01"), -1e9);
		Check(R.Num() == 136 && Near3(R[0], FVector(7998.2, 0.0, -140.0), 1e-4) && Near3(R[33], FVector(7997.4, 0.0, 513.0), 1e-4) && Near3(R[40], FVector(7959.064000958715, 0.0, 519.6194725833084), 1e-4) && Near3(R[135], FVector(7394.0, 0.0, 531.9999999999999), 1e-4), TEXT("the autopilot's way to STATION 01"));
		const TArray<FVector>& D = S47Legs::RoadRoute(TEXT("diner"), -1e9);
		Check(D.Num() == 112 && Near(D.Last().X, 7991.0, 1e-4) && Near(D.Last().Z, 2005.95, 1e-4), TEXT("the autopilot's way to the diner"));
	}
	{
		FS47SaroDrive Saro({}, {});
		const FPt Pts[] = {
			{ 9.0, 8.0, 0.0, { ES47SurfaceKind::Asphalt, 1.0, 14.0, 0.08 }, false, 0 },
			{ 9.8, 14.0, -0.22857142857142848, { ES47SurfaceKind::Asphalt, 1.0, 14.0, 0.08 }, false, 0 },
			{ 10.0, 16.5, -0.5857142857142855, { ES47SurfaceKind::Asphalt, 1.0, 14.0, 0.08 }, false, 0 },
			{ -24.0, 30.0, -0.58, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.05 }, false, 0 },
			{ -26.0, 300.0, 0.10902928963687915, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.05 }, false, 0 },
			{ -26.0, 700.0, -2.068985051260685, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.05 }, false, 0 },
			{ -36.0, 660.0, -2.098568384594018, { ES47SurfaceKind::Asphalt, 1.0, 14.0, 0.08 }, false, 0 },
			{ 3.0, 24.5, -0.6, { ES47SurfaceKind::Asphalt, 1.0, 14.0, 0.08 }, false, 0 },
			{ 20.0, 20.0, -0.6, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, 0 },
			{ -10.0, 100.0, -0.574816591763249, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, false, 0 },
			{ -22.0, 760.0, -2.2218421751264468, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.05 }, false, 0 },
		};
		int32 Bad = 0;
		for (const FPt& P : Pts) { if (!Near(Saro.Height(P.X, P.Z), P.H, 1e-4) || !SameSurface(Saro.Surface(P.X, P.Z), P.S) || Saro.Blocked(P.X, P.Z) != P.B) { Bad++; Lines.Add(FString::Printf(TEXT("     saro at %.1f %.1f: %.5f (web %.5f)"), P.X, P.Z, Saro.Height(P.X, P.Z), P.H)); } }
		Check(Bad == 0, TEXT("SARO's ground: height, surface and the way at 11 points"));
		{ const TArray<FVector>* R = Saro.Routes.Find(TEXT("road")); Check(R && R->Num() == 68 && Near((*R)[0].X, 9.0, 1e-6) && Near((*R)[0].Z, 9.0, 1e-6) && Near((*R)[34].X, -25.8, 1e-6) && Near((*R)[34].Z, 140.0, 1e-6) && Near((*R)[67].X, -25.8, 1e-6) && Near((*R)[67].Z, 800.0, 1e-6), TEXT("SARO's route 'road'")); }
		{ const TArray<FVector>* R = Saro.Routes.Find(TEXT("park")); Check(R && R->Num() == 68 && Near((*R)[0].X, -22.2, 1e-6) && Near((*R)[0].Z, 800.0, 1e-6) && Near((*R)[34].X, -22.2, 1e-6) && Near((*R)[34].Z, 120.0, 1e-6) && Near((*R)[67].X, 9.0, 1e-6) && Near((*R)[67].Z, 8.4, 1e-6), TEXT("SARO's route 'park'")); }
		{ const TArray<FVector>* R = Saro.Routes.Find(TEXT("motel")); Check(R && R->Num() == 65 && Near((*R)[0].X, 9.0, 1e-6) && Near((*R)[0].Z, 9.0, 1e-6) && Near((*R)[32].X, -25.8, 1e-6) && Near((*R)[32].Z, 100.0, 1e-6) && Near((*R)[64].X, -37.3, 1e-6) && Near((*R)[64].Z, 660.2, 1e-6), TEXT("SARO's route 'motel'")); }
		{ const TArray<FVector>* R = Saro.Routes.Find(TEXT("motelS")); Check(R && R->Num() == 14 && Near((*R)[0].X, -22.2, 1e-6) && Near((*R)[0].Z, 794.8, 1e-6) && Near((*R)[7].X, -22.2, 1e-6) && Near((*R)[7].Z, 662.0, 1e-6) && Near((*R)[13].X, -37.3, 1e-6) && Near((*R)[13].Z, 660.2, 1e-6), TEXT("SARO's route 'motelS'")); }
		Check(Near(Saro.MotelPark.MinX, -43.0) && Near(Saro.MotelPark.MaxX, -31.0) && Near(Saro.MotelPark.MinZ, 653.0) && Near(Saro.MotelPark.MaxZ, 669.5), TEXT("where the truck is left at the motel"));
	}
	{
		FS47StationDrive St({}, {});
		const FPt Pts[] = {
			{ -19.0, 8031.0, -0.15000000596046448, { ES47SurfaceKind::Gravel, 0.75, 18.0, 0.4 }, false, -0.15000000596046448 },
			{ -19.0, 8060.0, -0.004341842514660327, { ES47SurfaceKind::Gravel, 0.75, 18.0, 0.4 }, false, -0.7109249383211136 },
			{ -10.0, 8130.0, 0.49369397734096176, { ES47SurfaceKind::Gravel, 0.75, 18.0, 0.4 }, false, -0.25756203573803566 },
			{ 10.0, 8250.0, 0.6302807603617392, { ES47SurfaceKind::Gravel, 0.75, 18.0, 0.4 }, false, -0.12010418076862994 },
			{ 17.0, 8350.0, 0.16694558260602813, { ES47SurfaceKind::Gravel, 0.75, 18.0, 0.4 }, false, -0.6036103420321013 },
			{ 12.0, 8440.0, -0.44943340513727237, { ES47SurfaceKind::Gravel, 0.75, 18.0, 0.4 }, false, -0.8895042948258576 },
			{ 40.0, 8200.0, 0.5668173338270658, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, -0.18586884565340558 },
			{ -5.0, 8010.0, -0.15000000596046448, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, -0.15000000596046448 },
			{ 0.0, 8100.0, 0.18993604803298703, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, -0.3865396991446989 },
			{ -100.0, 8300.0, -0.7845967346710645, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, -0.7845967346710645 },
		};
		int32 Bad = 0;
		for (const FPt& P : Pts) { if (!Near(St.Height(P.X, P.Z), P.H, 1e-4) || !Near(S47Legs::StationGroundAt(P.X, P.Z), P.G, 1e-4) || !SameSurface(St.Surface(P.X, P.Z), P.S) || St.Blocked(P.X, P.Z) != P.B) { Bad++; Lines.Add(FString::Printf(TEXT("     station at %.1f %.1f: %.5f (web %.5f), ground %.5f (web %.5f)"), P.X, P.Z, St.Height(P.X, P.Z), P.H, S47Legs::StationGroundAt(P.X, P.Z), P.G)); } }
		Check(Bad == 0, TEXT("STATION 01's ground: height, the station's terrain, surface and the way at 10 points"));
		{ const TArray<FVector>* R = St.Routes.Find(TEXT("road")); Check(R && R->Num() == 36 && Near((*R)[0].X, -19.25, 1e-6) && Near((*R)[0].Z, 8036.5, 1e-6) && Near((*R)[35].X, 11.7, 1e-6) && Near((*R)[35].Z, 8441.9, 1e-6), TEXT("STATION 01's route 'road'")); }
		{ const TArray<FVector>* R = St.Routes.Find(TEXT("park")); Check(R && R->Num() == 37 && Near((*R)[0].X, 11.7, 1e-6) && Near((*R)[0].Z, 8441.9, 1e-6) && Near((*R)[36].X, -19.25, 1e-6) && Near((*R)[36].Z, 8033.0, 1e-6), TEXT("STATION 01's route 'park'")); }
	}
	{
		FS47OldRoad Old(FVector(8000, 0, 0));
		const FVector O = DinerOrigin();
		Old.AddPlace({}, { O.X + 3.6, O.X + 16, O.Z - 16, O.Z + 16 }, O.Y);
		struct FOp { double X, Z, H; FS47Surface S; bool B; double Ws, Wo, Wd, Wmi, C; };
		const FOp Pts[] = {
			{ 8000.0, 2000.0, 4.329006389843889, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.08 }, false, -13116.0, 0.0500000000001819, 0.0500000000001819, 7.518610113521618e-05, -6575.531960120582 },
			{ 8010.0, 1998.0, 4.407356086337179, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.08 }, false, -13106.0, -1.949999999999818, 1.949999999999818, 0.006288913467631829, -6573.531960120582 },
			{ 8100.0, 1970.0, 3.6632661088144802, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, -13015.100476774742, -29.26395966230071, 29.263998349996438, 0.06277139897427375, -6545.531960120582 },
			{ 8500.0, 1880.0, 7.39511946583425, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.08 }, false, -12594.207255490797, 1.7776997393785756, 1.777699740011704, 0.3243029717208312, -6455.531960120582 },
			{ 9500.0, 1400.0, 6.983083609459189, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, -11485.386134364275, -29.045573753673757, 29.045573809746998, 1.0132941862103255, -5975.531960120582 },
			{ 11000.0, 400.0, 7.103916801388645, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, -13116.121, 0.0, -1.0, 0.0, -4975.531960120582 },
			{ 16000.0, -1800.0, 2.0537155312085194, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, -4199.3235383697365, 84.78562699401743, 84.78562699401745, 5.540654840885248, -2775.531960120582 },
			{ 8000.0, 2200.0, 9.44564863243246, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.08 }, false, -13116.121, 0.0, -1.0, 0.0, -6775.531960120582 },
			{ 8200.0, 1800.0, 1.0665980886840842, { ES47SurfaceKind::Dirt, 0.55, 10.0, 0.8 }, true, -13116.121, 0.0, -1.0, 0.0, -6375.531960120582 },
			{ 19080.0, -4575.0, 1.7994172506918036, { ES47SurfaceKind::Asphalt, 1.0, 30.0, 0.08 }, false, -0.5809079647832864, 0.09782161562098063, 0.09782161562098061, 8.149639039628182, -0.5319601205819708 },
		};
		int32 Bad = 0;
		for (const FOp& P : Pts)
		{
			const FS47OldRoad::FWhere Wh = Old.Where(P.X, P.Z);
			const bool bFar = !FMath::IsFinite(Wh.D);
			if (!Near(Old.Height(P.X, P.Z), P.H, 1e-4) || !SameSurface(Old.Surface(P.X, P.Z), P.S) || Old.Blocked(P.X, P.Z) != P.B || !Near(Wh.S, P.Ws, 1e-4) || !Near(Wh.O, P.Wo, 1e-4)
				|| (bFar ? P.Wd != -1 : !Near(Wh.D, P.Wd, 1e-4)) || !Near(Wh.Mi, P.Wmi, 1e-6) || !Near(Old.PastC(P.X, P.Z), P.C, 1e-6))
			{ Bad++; Lines.Add(FString::Printf(TEXT("     old road at %.1f %.1f: %.5f (web %.5f), s %.3f (web %.3f)"), P.X, P.Z, Old.Height(P.X, P.Z), P.H, Wh.S, P.Ws)); }
		}
		Check(Bad == 0, TEXT("the old road: height, surface, the right of way, where and C at 10 points"));
		Check(Near3(Old.Start.Pos, FVector(16477.61900810053, 2.085125250839815, -2136.7204515589765), 1e-4) && Near(Old.Start.Heading, -1.0995574287564276, 1e-9), TEXT("the old road's start, the right lane at 5.9 miles"));
		Check(Old.Route.Num() == 688 && Near3(Old.Route[0], FVector(7995.5, 4.276272014843889, 2003.9500000000007), 1e-4) && Near3(Old.Route[3], FVector(8010.0, 4.4122096019621715, 2001.5500000000002), 1e-4) && Near3(Old.Route[100], FVector(9540.863178952248, 7.379261120963141, 1415.9278529807152), 1e-4) && Near3(Old.Route[687], FVector(19245.606568411138, 2.649131772876429, -4808.891722489072), 1e-4), TEXT("the old road's route from the diner's lot"));
		Check(Near(Old.CrossY(), 1.6627402553836579, 1e-6), TEXT("the old road's height where C crosses it"));
		Check(Near3(Old.Lane(-5000), FVector(15255.385537073093, 2.4485562394431617, -1498.8500550984545), 1e-4), TEXT("the old road's right lane at s -5000"));
		Check(Near3(Old.Lane(0), FVector(19081.63311036354, 1.7934254741166158, -4574.713355219778), 1e-4), TEXT("the old road's right lane at s 0"));
		Check(Near3(Old.Lane(400), FVector(19311.063684903955, 2.346944780962859, -4902.374172935376), 1e-4), TEXT("the old road's right lane at s 400"));
		{ const FS47OldRoad::FPose Pa = Old.PoseAt(7.5); Check(Near3(Pa.Pos, FVector(18470.982626465535, 1.497996548647562, -3725.548528004757), 1e-4) && Near(Pa.Heading, -0.6974416566287168, 1e-9), TEXT("the truck's pose at mile 7.5")); }
	}
	{
		int32 Bad = 0;
		{ const TOptional<S47Legs::FExit> E = S47Legs::ExitFrom(TEXT("saro"), -24.0, 790.0, 3.141592653589793); if (!E || E->To != TEXT("road") || !Near(E->X, 8000.0) || !Near(E->Z, 490.0) || !Near(E->Heading, 3.141592653589793)) Bad++; }
		{ const TOptional<S47Legs::FExit> E = S47Legs::ExitFrom(TEXT("road"), 8001.0, 470.0, 0.0); if (!E || E->To != TEXT("saro") || !Near(E->X, -23.0) || !Near(E->Z, 770.0) || !Near(E->Heading, 0.0)) Bad++; }
		if (S47Legs::ExitFrom(TEXT("road"), 7700.0, 497.0, 1.3)) Bad++;
		if (S47Legs::ExitFrom(TEXT("station01"), 10.0, 8250.0, 3.0)) Bad++;
		if (S47Legs::ExitFrom(TEXT("station01"), 0.0, 8100.0, 0.0)) Bad++;
		if (S47Legs::ExitFrom(TEXT("saro"), -24.0, 700.0, 0.0)) Bad++;
		Check(Bad == 0, TEXT("the hand-overs between the areas (legs.exitFrom)"));
		Bad = 0;
		if (S47Legs::LegsBetween(TEXT("saro"), TEXT("station01")) != TArray<FString>{ TEXT("saro"), TEXT("road"), TEXT("station01") }) Bad++;
		if (S47Legs::LegsBetween(TEXT("station01"), TEXT("saro")) != TArray<FString>{ TEXT("station01"), TEXT("road"), TEXT("saro") }) Bad++;
		if (S47Legs::LegsBetween(TEXT("diner"), TEXT("saro")) != TArray<FString>{ TEXT("road"), TEXT("saro") }) Bad++;
		if (S47Legs::LegsBetween(TEXT("motel"), TEXT("diner")) != TArray<FString>{ TEXT("saro"), TEXT("road") }) Bad++;
		if (S47Legs::LegsBetween(TEXT("diner"), TEXT("roswell")) != TArray<FString>{ TEXT("diner"), TEXT("roswell") }) Bad++;
		Check(Bad == 0, TEXT("the legs a trip passes through (legs.legsBetween)"));
		Bad = 0;
		if (S47Legs::BoundOn(TEXT("road"), 7999.0, 300.0, 3.141592653589793, false) != TEXT("")) Bad++;
		if (S47Legs::BoundOn(TEXT("road"), 7999.0, 300.0, 0.0, false) != TEXT("saro")) Bad++;
		if (S47Legs::BoundOn(TEXT("road"), 7700.0, 497.0, 1.5707963267948966, false) != TEXT("station01")) Bad++;
		if (S47Legs::BoundOn(TEXT("saro"), -24.0, 300.0, 0.0, false) != TEXT("saro")) Bad++;
		if (S47Legs::BoundOn(TEXT("station01"), 0.0, 8200.0, 0.0, false) != TEXT("station01")) Bad++;
		if (S47Legs::BoundOn(TEXT("road"), 7999.0, 1000.0, 3.141592653589793, false) != TEXT("diner")) Bad++;
		Check(Bad == 0, TEXT("where a drive of one's own is bound (legs.boundOn)"));
	}
	{
		FS47RoadArea A(FVector(8000, 0, 0));
		const FVector O = DinerOrigin();
		FS47Surface Lot; Lot.Kind = ES47SurfaceKind::Gravel; Lot.Grip = 0.75; Lot.Top = 20; Lot.Rough = 0.4;
		A.Lots.Add({ { O.X + 3.6, O.X + 16, O.Z - 16, O.Z + 16 }, Lot, O.Y });
		const double StartX = A.Start.Pos.X, StartZ = A.Start.Pos.Z, StartH = A.Start.Heading;
		FS47DriveController D(nullptr, &A);
		const double Expect[][8] = {
			{ 60.0, 7998.2, 496.6750735101284, 3.141592653589793, 3.2855676428261207, 1295.768598924067, 1.0, 7.349617682943463 },
			{ 120.0, 7998.2, 501.59951807846625, 3.141592653589793, 6.490929665822339, 1184.6357487946204, 1.0, 14.519820206664624 },
			{ 180.0, 7996.553266899913, 509.4603952788047, 2.8534291990196707, 9.549175687314301, 1788.8889848594897, 1.0, 21.360933061980855 },
			{ 240.0, 7991.893369674154, 519.2660711222591, 2.631178532550834, 11.911500542360406, 2288.390660763846, 1.0, 26.64531202322769 },
			{ 300.0, 7986.9535693525095, 530.7017875685268, 2.821723693767574, 12.536231007389286, 1450.2490336112337, 3.0, 28.042796589669393 },
			{ 360.0, 7984.44781300375, 542.474822365204, 2.9512294292454677, 11.610386253928288, 934.8381058452288, 3.0, 25.971737426862347 },
			{ 420.0, 7982.332619505748, 553.4516343361563, 2.9512294292454677, 10.660879654373499, 865.670411675694, 3.0, 23.847748134054257 },
			{ 480.0, 7981.001008068153, 560.3620415318135, 2.9512294292454677, 3.562693204692563, 656.173744568154, 2.0, 7.969530937304982 },
			{ 540.0, 7980.84686857692, 561.1619495374729, 2.9512294292454677, -0.48752552107528363, 1670.3123218811324, 1.0, 1.090565339114145 },
		};
		D.Place(FVector(StartX, 0, StartZ), StartH);
		int32 Bad = 0, Row = 0;
		for (int32 i = 1; i <= 540; ++i)
		{
			FS47DriveIn In; In.Throttle = i < 300 ? 1 : i < 420 ? 0 : -1; In.Steer = i > 120 && i < 240 ? 0.35 : i >= 240 && i < 330 ? -0.5 : 0;
			D.Update(1.0 / 60, In, FVector2D::ZeroVector);
			if (i % 60 == 0 && Row < UE_ARRAY_COUNT(Expect))
			{
				const double* E = Expect[Row++];
				if (!Near(D.Pos.X, E[1], 1e-3) || !Near(D.Pos.Z, E[2], 1e-3) || !Near(D.Heading, E[3], 1e-5) || !Near(D.Speed, E[4], 1e-4) || !Near(D.Rpm, E[5], 0.05) || D.Gear != int32(E[6]))
				{ Bad++; Lines.Add(FString::Printf(TEXT("     road step %d: %.4f %.4f h %.5f v %.4f rpm %.1f gear %d (web %.4f %.4f h %.5f v %.4f rpm %.1f gear %d)"), i, D.Pos.X, D.Pos.Z, D.Heading, D.Speed, D.Rpm, D.Gear, E[1], E[2], E[3], E[4], E[5], int32(E[6]))); }
			}
		}
		Check(Bad == 0, TEXT("the controller on the road: 9 s of throttle, steering and brake, as the web version drives it"));
	}
	{
		FS47OldRoad A(FVector(8000, 0, 0));
		const FVector O = DinerOrigin();
		A.AddPlace({}, { O.X + 3.6, O.X + 16, O.Z - 16, O.Z + 16 }, O.Y);
		const double StartX = A.Start.Pos.X, StartZ = A.Start.Pos.Z, StartH = A.Start.Heading;
		FS47DriveController D(nullptr, &A);
		const double Expect[][8] = {
			{ 60.0, 16479.10496409286, -2137.4775839538943, -1.0995574287564276, 3.2709309925530494, 1299.548095023432, 1.0, 7.316876374481619 },
			{ 120.0, 16483.4731270608, -2139.7032741535986, -1.0995574287564276, 6.462089905230562, 1179.5092447505162, 1.0, 14.455307392606455 },
			{ 180.0, 16491.192487208762, -2141.7879076060813, -1.3887788623564892, 9.50741830946155, 1781.0444631452385, 1.0, 21.26752431316692 },
			{ 240.0, 16501.65600907228, -2142.159047581307, -1.5991018363545937, 10.977040265862211, 2142.5001031205384, 1.0, 24.554980452317817 },
			{ 300.0, 16512.65261785802, -2143.0648339264385, -1.3946832544050003, 10.83313340340182, 2075.4879642760798, 2.0, 24.23306943540567 },
			{ 360.0, 16522.43838626636, -2146.1184610891883, -1.249314972683433, 9.77223402908309, 791.5744613298427, 3.0, 21.85990118901713 },
			{ 420.0, 16527.94544110862, -2147.952498961329, -1.249314972683433, -0.8196556395936307, 661.1740669959792, 1.0, 1.8335204864325765 },
			{ 480.0, 16527.517002872082, -2147.8098143550937, -1.249314972683433, -1.3095392798065089, 1807.7166021475366, 1.0, 2.9293607965703723 },
			{ 540.0, 16525.361456287603, -2147.0919435177166, -1.249314972683433, -3.0983648849860312, 1274.628511129552, 1.0, 6.930856345820653 },
		};
		D.Place(FVector(StartX, 0, StartZ), StartH);
		int32 Bad = 0, Row = 0;
		for (int32 i = 1; i <= 540; ++i)
		{
			FS47DriveIn In; In.Throttle = i < 300 ? 1 : i < 420 ? 0 : -1; In.Steer = i > 120 && i < 240 ? 0.35 : i >= 240 && i < 330 ? -0.5 : 0;
			D.Update(1.0 / 60, In, FVector2D::ZeroVector);
			if (i % 60 == 0 && Row < UE_ARRAY_COUNT(Expect))
			{
				const double* E = Expect[Row++];
				if (!Near(D.Pos.X, E[1], 1e-3) || !Near(D.Pos.Z, E[2], 1e-3) || !Near(D.Heading, E[3], 1e-5) || !Near(D.Speed, E[4], 1e-4) || !Near(D.Rpm, E[5], 0.05) || D.Gear != int32(E[6]))
				{ Bad++; Lines.Add(FString::Printf(TEXT("     old road step %d: %.4f %.4f h %.5f v %.4f rpm %.1f gear %d (web %.4f %.4f h %.5f v %.4f rpm %.1f gear %d)"), i, D.Pos.X, D.Pos.Z, D.Heading, D.Speed, D.Rpm, D.Gear, E[1], E[2], E[3], E[4], E[5], int32(E[6]))); }
			}
		}
		Check(Bad == 0, TEXT("the controller on the old road, as the web version drives it"));
	}
	// STORY-OUT-20261123 (slice 3): FS47Evening::SelfTest's one check of shared code, here too so it outlives the Story evening: a truck
	// parked by World::PlaceTruck (Freeform's Jeep in its bays) stands level, whatever pitch and roll the ramp gave it (FS47Truck::SetParkPose).
	{
		FS47Truck Parked;
		Parked.SetPose(FVector(9, 0.2, 15), FVector(0.25, 0.7, -0.18));
		Parked.SetParkPose(FVector(8.9, 0, 8), UE_DOUBLE_PI);
		Check(Parked.Position.Equals(FVector(8.9, 0, 8)) && Parked.Rotation.Equals(FVector(0, UE_DOUBLE_PI, 0)), TEXT("a parked truck drops the ramp's pitch and roll and keeps its heading"));
	}

	return bOk;
}
