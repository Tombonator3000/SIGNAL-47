#pragma once

#include "CoreMinimal.h"
#include "S47Obj.h"
#include "S47Fleet.h"
#include "S47Mirrors.h"
#include "S47Bobblehead.h"

namespace S47Drive { SIGNAL47_API bool SelfTest(TArray<FString>& Lines); }
class US47Main;
class AS47Web;
class SS47Dash;
class FWidgetRenderer;
class UTextureRenderTarget2D;
class USpotLightComponent;

// drive/Truck.ts, its behaviour: SARO 07, the observatory's service truck. Its meshes are in the
// exported scene (one copy per area: world.saroTruck on SARO's
// pad, world.legs.road.drive.truck on the road and at the diner, world.legs.station01.drive.truck
// at STATION 01, world.oldTruck on the old road); this moves them as Truck.ts does. Origin on the
// ground at the centre of the truck, forward is -Z, the driver sits left (-X).
//
//   Group   everything. Inside it:
//   Body    stays visible while driving: hood and fenders, bed, mirrors, wheels.
//   Shell   the cab from outside: hidden while driving (it would sit in front of the eye).
//   Cab     the interior. Shown only while driving.
//
// The group's rotation is three's Euler in the YXZ order (pitch, heading, roll), as the
// controller sets it (Drive.ts pose) and World.ts reads rotation.y as the heading.
struct SIGNAL47_API FS47Truck
{
	FS47Truck() = default;
	~FS47Truck();
	FS47Truck(const FS47Truck&) = delete;
	FS47Truck& operator=(const FS47Truck&) = delete;
	FS47Truck(FS47Truck&&) = delete;

	/** The truck's exported nodes and materials by its TypeScript path ("world.saroTruck"), its
	 *  cab's own flood set (an index of AS47Web's sets, -1 when unknown). Outer keeps its dash. */
	void Bind(US47Main* InM, const FString& InPath, int32 InCabSet, UObject* Outer);
	bool IsValid() const { return Group.IsValid(); }
	FString Path;

	FS47Obj Group, Body, Shell, Cab;
	/** The driver's eye, truck-local (left seat). */
	FVector DriverEye = FVector(-0.42, 1.48, 0.2);
	bool bDriving = false;

	// the group's pose: position, and rotation as three's Euler YXZ (x pitch, y heading, z roll)
	FVector Position = FVector::ZeroVector;
	FVector Rotation = FVector::ZeroVector;
	void SetPose(const FVector& P, const FVector& R);
	void SetParkPose(const FVector& P, double Heading);
	FQuat Quat() const;
	FVector LocalToWorld(const FVector& L) const;
	FVector WorldToLocal(const FVector& W) const;

	/** Where north is for the compass on the dash: the sky's turn in this area (World.skyYaw). */
	double CompassNorth = 0;
	/** Something pulls the compass card off north (story/truckOnB.ts): towards Deg, by K (0..1). */
	struct FPull { double Deg = 0, K = 0; };
	TOptional<FPull> CompassPull;
	/** The heading the compass on the dash shows now, under its lubber line (0 to 360). */
	/** Where the compass ball is, in the world. */
	FVector CompassAt() const;
	/** The truck's heading on the map, degrees from north, clockwise. */
	double Bearing() const;

	/** Interior on, view-blocking shell off. The controller calls this while it drives. */
	void SetDriving(bool bOn);
	// The evening car uses this controller, but none of SARO 07's exported geometry.
	void SetPersonalVehicle(bool bOn);
	bool IsPersonalVehicle() const { return bPersonalVehicle; }
	bool ProductionArtReady() const { return Fleet && Fleet->Ready(); }
	bool TripoJeep()const{return Fleet&&Fleet->IsTripoJeep();}
	/** Fit the authored Jeep dials to the original live needle/clock/radio signals. */
	void FitJeepCab(bool bNewJeep=false);
	/** JEEP2-20261117: the cab modelled to Tom's dashboard reference (Tools/tripofleet/jeep2_cab.py) is the one installed. */
	bool Jeep2Cab()const{return bJeep2;}
	bool JeepCabReady()const{return bJeepCab;}
	double HalfWidth()const{return TripoJeep()?1.02:1.05;}
	/** JEEP2-ROUND2: 2.12 for the Jeep; under s47.jeep.SpareFit (default 1) Jeep 2 reaches as far as its own mesh does when that is past 2.12 (r14's spare, 2.23), so nothing sticks out of the footprint. 0: 2.12 as before. */
	double HalfLength()const;
	bool AuditProductionArt(TArray<FString>& Lines)const;
	/** The camera has left the driver's seat (a cut): the whole truck again. */
	void ViewFrom(const FVector& CamThree);
	/** Take over another copy's needles and swinging keys (the truck goes on in another area). */
	void CopyCab(const FS47Truck& O);
	/** Dashboard values. Needles ease in Update(); the clock redraws at most 10 times a second. */
	void SetDash(double Mph, double Rpm, const FString& Clock, double Fuel);
	/** After SetDash: the engine's own temperature (FS47TruckCare::TempNeedle, .5 normal to 1 in the red) while it runs; cold when off. */
	void SetTempNeedle(double Needle);
	/** The radio's dial: the needle at x on the AM scale (canvas pixels), lit while it plays. */
	void SetRadio(double X, bool bOn);
	/** The odometer: the miles on it since the shift began (World.odometer), over MILES OUT. */
	void SetOdometer(double Tonight);
	/** The odometer as it reads now (miles, to the tenth). */
	double Odometer() const { return OdoShown / 10.0; }
	/** Frost on the windshield, 0..1 (story/truckTaken.ts): made the first time it is wanted (it is made at
	 *  run time in the web version and is not in the export: built here, S47Figures). */
	void SetFrost(double K);
	double Frosted() const { return Frost; }
	/** The frost with a hand pressed into it from inside (FS47Happenings' unease), or the plain rime again. */
	void SetFrostHand(bool bHand);
	/** A white light from straight over the truck, 0..1 (story/abduction.ts): the cab's sky slot. */
	void LightFromAbove(double K);
	/** -1 (full left) to 1 (full right). Turns the steering wheel. */
	void SetSteer(double V);
	void SetHeadlights(bool bOn);
	/** JEEP2-LAMPS-20261118 (Tom, 18 November): Jeep 2's roof bar and driving lamps are modelled parts fitted only when bought. This is
	 *  the hook, one set at a time (FS47Fleet::AuxRoofBar, AuxDriving): owned shows the set and it then burns with the headlights
	 *  (its lens slot and one beam: the driving lamps low and wide just ahead, the roof bar about twice the headlights' reach).
	 *  Bought at OPS as "truck_lamps" and "truck_lightbar" (FS47Outfit::LampsFor); -S47Jeep2Lamps fits both for a picture run. */
	void SetAuxLamps(int32 Set, bool bOwned);
	bool AuxLamps(int32 Set) const { return Set >= 0 && Set < 2 && bAuxLamps[Set]; }
	/** ECON-FOLLOW-20261122 (S47EconFollow.h): the four work lamps on the roll bar, switched in the cab once bought ("truck_worklights").
	 *  Lit, they throw the ground all round the truck into light, about nine metres out on each side, parked or driven, at the truck's
	 *  light level (its electrics). Made the first time they are lit; asked every frame (FS47WorkLights), cheap while nothing changes. */
	void SetWorkLamps(bool bOn);
	bool WorkLamps() const { return bWorkLamps; }
	/** Switched on and actually burning: the truck shown and its electrics up (PlaceWorkLamps' own test; a flat battery or a hidden copy is dark). */
	bool WorkLampsBurning() const { return bWorkLamps && Group.IsValid() && Group.Shown() && LightLevel > 0.01; }
	/** 0..1: headlights, tail lights and dash light together (0 is dark). */
	void SetLightLevel(double Level);
	/** How bright the headlights are now, 0..1 (dark through a blink). */
	double Beam() const { return HeadsLit() ? LightLevel : 0; }
	/** HEADLIGHT-BLINK-20261122 (Tom's question 18: a blink is the lamps out for a moment; s47.truck.Blink, 1 by default, 0 as before):
	 *  F in the cab without the bought spotlight flashes the headlights, dark for BlinkDark seconds and lit again. It is the CE-5 light
	 *  signal from the cab: S47CloseEncounter::SignalStep counts each blink once (Blinks), when the truck points at their lights (AimsAt).
	 *  Only a lit pair blinks: switched off, dimmed below half (a dying engine's flicker), the engine not running (bEngine), or the time
	 *  away holding the truck (bHeld) refuses, changing nothing. A blink only masks the lamps: the switch, the light level and whatever
	 *  the stall, the abduction or a scene set stay theirs, and come back as they are when it ends. Nothing of it is saved. */
	static constexpr double BlinkDark = 0.3;
	static bool BlinkEnabled();
	static bool BlinkMay(bool bEnabled, bool bHeadOn, double Level, bool bShown, bool bEngine, bool bHeld, bool bDark);
	bool Blink(bool bEngine, bool bHeld);
	bool Blinking() const { return bBlinkDark; }
	int32 Blinks() const { return BlinkCount; }
	/** Its heading points within S47CloseEncounter::SpotAimDeg of At across the ground (the spotlight's own test), At in the Three world. */
	bool AimsAt(const FVector& At) const;
	/** JEEP2-ROUND2-20261122: the round-15 body is the one installed (its own size says so: FS47Fleet::IsJeep2R15): its bonnet 1.385 m at
	 *  the screen and 1.285 at the nose, the tail 0.1 m shorter. The haul road's figure stands on that bonnet (S47HaulroadPlay HoodTop). */
	bool Jeep2R15() const { return Fleet && Fleet->IsJeep2R15(); }
	void SetBrake(bool bOn);
	/** The headlights' colour (white when unset): the lamps, their glow and the pools on the ground. */
	void SetHeadColor(TOptional<FLinearColor> C);
	/** The instrument lights on their own, 0..1 (unset: they follow SetLightLevel). */
	void SetDashLevel(TOptional<double> K);
	/** The warning lamps on the cluster (drive/trouble.ts). */
	struct FWarn { bool bOil = false, bVolts = false, bBrake = false, bBelts = false; };
	void SetWarnings(const FWarn& W);
	/** Power to the electric gauges, 0..1: below 0.5 the fuel and temperature needles fall back. */
	void SetGaugePower(double K) { GaugePower = K; }
	/** Retain the story's moving headlight slots; illumination comes from the native sealed beams. */
	void HeadlightFloods(int32 Set, const TArray<int32>& Slots);
	/** How far each wheel hangs below its place on the body (fl, fr, rl, rr), in metres. */
	void SetWheelDrops(const double D[4]);
	/** Once per frame while the truck moves: wheels, needles, keys and native headlights. */
	void Update(double Dt, double Speed, double WheelAngle = 0);
	/** Whether a ray (three.js world, from the eye) hits the radio's faceplate within Far metres
	 *  (main.ts radioAimed: truck.radioHit). */
	bool RadioHit(const FVector& From, const FVector& Dir, double Far = 1.6) const;
	/** CAB-CLICK-20261117 (Tom, d98): the same for the key in the ignition, so a click on it turns it. */
	bool IgnitionHit(const FVector& From, const FVector& Dir, double Far = 1.6) const;
	/** CB-IN-CAB-20261117 (Tom, d98): the same for the CB set hung under the Jeep's dash (false without it).
	 *  JEEP2-20261117: Jeep 2's cab has its CB modelled under the radio; that set is the one hit. */
	bool CbHit(const FVector& From, const FVector& Dir, double Far = 1.6) const;
	bool HasCbSet() const { return bJeep2 || CbSet.IsValid(); }
	/** TRUCK-SWITCHES-20261118: the CB's S-meter and red channel readout lit (on) or dark (off): a matte black card laid over them,
	 *  made the first time the set is switched off (Jeep 2: over the baked "19" and the meter; the old Jeep: over the Cobra's face).
	 *  CbDark: the card is up. (The radio's dial already goes dark with it off: SetRadio.) */
	void SetCbLit(bool bOn);
	bool CbDark() const { return bCbDark; }
	/** The render target its dash is drawn into (US47World keeps it). */
	UTextureRenderTarget2D* DashTarget() const { return DashRT.Get(); }
	/** The Jeep's live mirrors (S47Mirrors), null on any other vehicle; US47World::Frame steps them. */
	FS47Mirrors* Mirrors() const { return MirrorSet.Get(); }
	/** D45-20261110 (D45-29): the alien bobblehead on the Jeep's dash (S47Bobblehead), null when not imported or not the Jeep's cab. */
	FS47Bobblehead* Bobblehead() const { return Bobble.Get(); }

private:
#if WITH_EDITOR
	friend struct FS47StationBodyPair;
#endif
	friend bool S47Drive::SelfTest(TArray<FString>& Lines);
	US47Main* M = nullptr;
	AS47Web* Web = nullptr;
	FS47Obj Wheels, Needles, Keys, WheelSpin, CompassCard, GlowPoints;
	TUniquePtr<FS47Fleet> Fleet;
	TUniquePtr<FS47Mirrors> MirrorSet;
	TUniquePtr<FS47Bobblehead> Bobble;
	/** CB-IN-CAB-20261117: the Cobra 139 mobile CB (/Game/Free/Radio/cb_cobra_139) under the Jeep's dash. */
	FS47Obj CbSet;
	void InstallCbSet();
	bool BoxHit(const FVector& From, const FVector& Dir, double Far, const FVector& Centre, const FVector& Half, const FQuat& Tip, double* TAt = nullptr) const;
	/** The key's place, truck-local (the ring's pivot, the key a little below it). */
	FVector IgnitionAt() const;
	FS47Obj Lamps[4];
	FS47Mat MHead, MPark, MTail, MGauge, MNeedle, MCompass;
	TArray<TWeakObjectPtr<class UMaterialInstanceDynamic>> Glows; // the glow points' sprites, in their order
	TArray<int32> GiHead, GiPark, GiTail;
	double LightLevel = 1;
	bool bHeadOn = false, bBrakeOn = false;
	// HEADLIGHT-BLINK-20261122: dark until BlinkUntil (Now(), ms), the blinks so far (CopyCab carries it to the next copy)
	bool bBlinkDark = false;
	double BlinkUntil = 0;
	int32 BlinkCount = 0;
	bool HeadsLit() const { return bHeadOn && !bBlinkDark; }
	void StepBlink();
	bool bPersonalVehicle = false;
	bool bJeepCab = false;
	bool bJeep2 = false;
	FVector ServiceDriverEye;
	FLinearColor HeadColor;
	TOptional<double> DashLevel;
	TWeakObjectPtr<USpotLightComponent> Headlights[2];
	TWeakObjectPtr<USpotLightComponent> AuxLights[2]; // JEEP2-LAMPS-20261118: one beam per bought set, made when first lit
	bool bAuxLamps[2] = { false, false };
	bool bAuxForced = false; // -S47Jeep2Lamps
	TWeakObjectPtr<USpotLightComponent> WorkLights[4]; // ECON-FOLLOW-20261122: forward, back, left, right
	bool bWorkLamps = false;
	void PlaceWorkLamps();
	FDelegateHandle HeadlightTick;
	double Spin = 0, WheelAngle = 0;
	double Drops[4] = { 0, 0, 0, 0 };
	struct FSwing { double A = 0, V = 0, Last = 0; } Swing;
	int32 FloodSet = -1;
	TArray<int32> FloodSlots;
	int32 CabSet = -1;
	FString ClockShown, ClockWanted;
	double ClockAt = -1;
	struct FGauge { double Speed = 0, Fuel = 0.6, Temp = 0.15, TSpeed = 0, TFuel = 0.6, TTemp = 0.5; } Gauge;
	double GaugePower = 1;
	struct FCompass { double A = 0, V = 0; bool bSet = false; } Compass;
	FString RadioShown = TEXT("214:false");
	int32 OdoShown = 0;
	double Frost = 0, Above = 0;
	bool bFrostHand = false;
	/** The frost's decal on the windshield, made the first time it is wanted (story/truckTaken.ts). */
	TSharedPtr<class FS47Group> FrostDecal;
	TSharedPtr<class FS47Group> CbCover; // TRUCK-SWITCHES-20261118 (SetCbLit)
	bool bCbDark = false;
	class UMaterialInstanceDynamic* FrostMat = nullptr;
	FWarn WarnOn;

	// the dash canvas (truckTextures.ts dashAtlas): drawn with Slate into a render target
	TSharedPtr<SS47Dash> Dash;
	FWidgetRenderer* Renderer = nullptr;
	TWeakObjectPtr<UTextureRenderTarget2D> DashRT;
	bool bDashDirty = true;
	void DrawDash();

	double Now() const;
	void ApplyLights();
	void PlaceFloods();
	void PlaceHeadlights();
	void FlushClock();
	void CompassStep(double Dt);
};

/** truckTextures.ts: the odometer when the shift began (the work order has it as MILES OUT). */
inline constexpr double S47_ODOMETER_OUT = 84217;
