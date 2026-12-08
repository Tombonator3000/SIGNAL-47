#pragma once

#include "CoreMinimal.h"
#include "S47Seen.h"

class AActor;
class USpotLightComponent;
class UTextureLightProfile;

// web/src/core/Flashlight.ts. In the Story the flashlight has no battery; in Freeform it has one (bDrains,
// set by the night layer): it runs down while lit, is filled again at SARO and by a dry cell from the store.
// It is taken from the truck's passenger seat. F switches it; story events may make its electrical contact flicker. Its warm
// reflector beam is a movable Unreal spot with a finite source, shadows and volumetric scattering
// on every quality tier. The light is kept at zero intensity when off. The story-facing intensity
// retains its original range so saves and deterministic behavioural tests remain compatible.
// The native spot alone compensates close surfaces for the fixed-exposure picture.
class SIGNAL47_API FS47Flashlight
{
public:
	/** The light, in the scene from the start (Owner: the actor that holds it, the web world). */
	explicit FS47Flashlight(AActor* Owner);

	/** Taken off the truck's seat (saved with the case). */
	bool bHave = false;
	bool bOn = false;
	/** D325 UV lens filter (s47.caliche.UvFlashlight): flips a 365 nm band-pass cap over the reflector lens. */
	bool bUvFilter = false;
	/** N-33: after the lamp was used in the sleep, the SARO charger charges it even lit, until it is first switched off. */
	bool bChargeLit = false;

	/** F (and on a phone the Light button). False when there is none yet. */
	bool Toggle();
	static bool UvFilterEnabled();
	bool ToggleUvFilter();
	void SetUvFilter(bool bEnable) { bUvFilter = bHave && UvFilterEnabled() && bEnable; }
	bool IsUvLit() const { return bOn && bUvFilter && UvFilterEnabled() && ThreeIntensity > 0.; }
	static void NextUvState(bool bHaveLamp, bool bEnabled, bool& bInOutOn, bool& bInOutFilter);
	/** How much it flickers, 0 to 1, near the strange events. Each event says so for itself (From: the
	 *  sounds out in the dark and the silence, a figure at the edge of the view, the town's events,
	 *  the time away, the curve's sign), and the strongest of them counts. */
	void Flicker(double K, const FString& From = TEXT("event"));
	/** While it flickers (Flicker above zero): the contact gives way altogether for this long. No battery in it. */
	void FlickerOut(double Seconds) { Dark = FMath::Max(Dark, Seconds); }
	/** GEAR-FLICKER-20261108: the share of the beam lost near something (0 to 1), by source as Flicker, the strongest counting.
	 *  A steady weakening that comes and goes with distance; it spends no battery (FS47GearFlicker). */
	void Sag(double Share, const FString& From = TEXT("event"));
	double SagNow() const { return SagK; }
	double FlickerNow() const { return Flick; }
	/** Every frame: held a little right of and below the eyes, pointing where they look. Off: in the
	 *  truck, in a cinematic, on the title screen (it goes out, and comes back on after). bHeld: the game
	 *  is held (the pause menu, a panel open): the lamp stays as it is, lit or not, and its battery is not used. */
	void Update(double Dt, double T, const FS47Cam& Cam, bool bOff, bool bHeld = false);

	// ---------- the battery (Freeform only; Unreal addition, HUD-20261108) ----------
	/** Freeform: the lamp runs down. Story: it never does (the web version's lamp has no battery). */
	bool bDrains = false;
	/** NIGHT-20261110 FLASHLIGHT-BATTERY-03: reduced flicker (the Calm flashes setting): a weak cell dips smoothly instead of cutting out and stuttering. */
	bool bCalm = false;
	/** Lit time from full to empty, and from empty to full when charged at SARO (seconds). M7 (C): about half a night lit (the
	 *  night is FS47FreeformSession's 2700 s), and a quarter of an hour on the charger, which needs station power (S47Night). */
	static constexpr double RunSeconds = 1350, ChargeSeconds = 900;
	/** Below this the beam is weak and the HUD shows the last stroke. */
	static constexpr double LowLevel = 0.2;
	/** 0 (empty) to 1 (full). */
	double BatteryLevel() const { return Battery; }
	bool Dead() const { return bDrains && Battery <= 0; }
	bool Low() const { return bDrains && Battery < LowLevel; }
	/** N1110 FLASHLIGHT-BATTERY: changing the cell takes SwapSeconds, can be done on the move, and the lamp is dark meanwhile. The spare
	 *  is spent only when the swap is finished (TakeSwapDone), so a swap that is cut short costs nothing. F cancels it. */
	static constexpr double SwapSeconds = 2.5;
	bool Swapping() const { return SwapT > 0; }
	void BeginSwap() { if (bHave && bDrains) { SwapT = SwapSeconds; bSwapDone = false; bOn = false; } }
	void CancelSwap() { SwapT = 0; bSwapDone = false; }
	/** True once, when the swap has run its time; the caller then spends the spare and calls Refill. */
	bool TakeSwapDone() { const bool bDone = bSwapDone; bSwapDone = false; return bDone; }
	/** A fresh dry cell. */
	void Refill() { Battery = 1; SputterT = WarnFlickT = 0; bSaidLow = bSaidDead = bWarnPending = false; }
	/** SARO's charger: K is a share of a full charge. */
	void Charge(double K) { Battery = FMath::Clamp(Battery + K, 0.0, 1.0); if (Battery >= LowLevel) bSaidLow = false; if (Battery > 0) bSaidDead = false; }
	void SetBattery(double Full) { Battery = FMath::Clamp(Full, 0.0, 1.0); SputterT = WarnFlickT = 0; WarnAgainT = WarnAgainSeconds; bWarnPending = false; bSaidLow = Battery < LowLevel; bSaidDead = Battery <= 0; }
	/** A weak cell (Freeform, M2): now and then the bulb drops out for a moment, oftener the lower it is, like a loose contact or
	 *  something near (FS47GearFlicker). Times a second; 0 for a good cell. */
	static double CellDropRate(double Full);
	/** How many times the lit lamp has gone out for a moment, for whatever reason (a contact, a weak cell, something near). */
	int32 CutOuts() const { return Cuts; }
	/** 0 nothing new, 1 it has just grown weak, 2 it has just gone out: each once (for the caption). */
	int32 TakeNotice();
	/** The beam's share of full for this battery level: 1 down to LowLevel, then falling to a faint glow. */
	static double BatteryGain(double Full);
	/** N1110 FLASHLIGHT-BATTERY-03: a weak cell goes warmer and amber (0 at the low mark, 1 empty). Alien interference never changes the colour. */
	static double WarmShare(double Full);
	/** N1110: the one short sputter when the cell falls under the low mark: three quick dips of falling spacing (a slow, tired rhythm,
	 *  not the fast uneven flutter of something near). Seconds since it began; the share of the beam kept, 1 outside it. */
	static constexpr double SputterSeconds = 0.9;
	static double SputterGain(double Seconds);
	bool Sputtering() const { return SputterT > 0; }
	/** NIGHT1-VISIBLE-20261204 s47.gear.LampWarnFlicker: the one-hour warning is a plain stutter of WarnFlickerSeconds (two real cut-outs, a
	 *  brownout, quick dips), and a shorter one every WarnAgainSeconds of lit time after it until the cell is empty. Off: the 0.9 s sputter. */
	static constexpr double WarnFlickerSeconds = 3.0, WarnAgainSeconds = 40.0;
	static bool WarnFlickerOn();
	/** The share of the beam kept that many seconds into the warning stutter (1 outside it). */
	static double WarnFlickerGain(double Seconds);
	bool WarnFlickering() const { return WarnFlickT > 0; }

	/** VISIBLE-GEAR-20261114 (Tom: no hands, the things themselves show): Freeform tells the lamp each frame that it is held in the
	 *  picture's lower left (S47HeldView), and whether it is drawn there (bShow: lit, and the walkie not in that hand). The beam then
	 *  comes from its lens there. Not told for a second (Story, the title): held a little right of the eyes and not drawn, as before. */
	void HoldInView(bool bShow, bool bClear = true);
	/** The lamp is drawn in the picture now. */
	bool InView() const { return bLampShown; }

	/** three's intensity now (the tests): 0 when off. */
	double Intensity() const { return ThreeIntensity; }
	USpotLightComponent* Light() const { return Spot.Get(); }

	// ---------- FLASHLIGHT-20261124 (Tom, 24 November, after 0.9.198: "did not like that the flashlight has been replaced by a lantern; make it so
	// you buy/make a better flashlight"). s47.light.Flashlight 1 (default): the hand light is an ordinary two-cell flashlight again, a
	// narrower warm beam with a small hotspot and a modest reach, drawn as the torch of basic shapes (the Gear20261122 lantern model is not
	// used for it). Better ones by the existing ways: the six-volt hand lamp at the register in Caliche ("lamp_6v", FS47Openings, paid over
	// the counter), and its second cell pack built at SARO's bench from its parts ("lamp_parts", FS47Workshop "lamp_pack"). 0: exactly as
	// before (the s47.flash.* beam, the lantern model, the one battery time, neither on any list).
	static bool FlashlightOn();
	/** Which lamp it is now, told each frame by Freeform (S47Night::FlashlightStep): 0 the two-cell flashlight, 1 the six-volt hand lamp;
	 *  bPack: the bench's second cell pack is fitted (counts only on the six-volt lamp). Not saved: read from the kit and the bench. */
	int32 Grade = 0;
	bool bPack = false;
	/** Lit seconds from full to empty for this lamp (RunSeconds with the switch off, or for the two-cell flashlight). */
	static constexpr double SixVoltRunK = 1.6, PackRunK = .5;
	static double RunFor(bool bFlashlight, int32 Which, bool bWithPack);
	/** CRIT-D254 s47.gear.LampHours: a full cell lasts this many game hours lit (0: RunFor as before). Night runs 11 game hours in 2700 s. */
	static double LampScale();
	double RunNow() const { return RunFor(FlashlightOn(), Grade, bPack) * LampScale(); }
	/** The level where about one game hour of light is left (0 when LampHours is off or the cell is too short to give an hour). */
	double WarnLevel() const;
	/** The beam for this lamp: candelas on the axis, reach in metres, the spill's half angle in degrees; with the switch off the s47.flash.* settings. */
	static void BeamFor(bool bFlashlight, int32 Which, float& Cd, float& Range, float& Cone);

	// ---------- LIGHT-EYE-20261203 s47.flash.Sway (light/shadow audit 2 Dec, item 1): the lamp is held, not bolted to the eyes ----------
	// The beam's aim lags the view on a spring with damping (about 0.1 s, a little over-swing), bobs a little with the walk and
	// shakes a little under stress (something near: the flicker and the sag), so the lamp's own shadows swing over the walls as the
	// player turns. Never more than SwayMax (6 degrees) off the view's centre; at rest it settles back to the centre. 0: bolted, as before.
	struct FSway
	{
		double Yaw = 0, Pitch = 0, VYaw = 0, VPitch = 0;   // the spring's offset from the view (degrees) and its speed (degrees a second)
		double CamYaw = 0, CamPitch = 0;                   // the view last frame (degrees)
		double BobPhase = 0;                               // the walk's phase (radians)
		bool bInit = false;
	};
	/** One step of the sway (pure): the view's yaw and pitch now (degrees; yaw grows turning right, pitch looking up), the walking speed
	 *  (m/s), the stress (0 to 1), the step Dt and the clock T (s). Out: the beam's offset from the view's centre (degrees, right, up),
	 *  bounded by MaxDeg. A first step, a jump (Dt over half a second) or a bad Dt only takes the view and returns 0, 0. */
	static void SwayStep(FSway& S, double CamYaw, double CamPitch, double Speed, double Stress, double Dt, double T, double MaxDeg, double LagS,
		double& OutYaw, double& OutPitch);
	static bool SwayOn();
	/** A view change over this in one frame is a cut (a cinematic, a teleport, a camera handed back): no swing through it. */
	static constexpr double CutDeg = 25;

	static bool SelfTest(TArray<FString>& Lines);

private:
	FSway Sway;
	FVector SwayPrevPos = FVector::ZeroVector;
	bool bSwayPrev = false, bHeldBefore = false;
	/** The beam's shape from the s47.flash.* settings (profile, cone, reach), set again only when they change. */
	void ApplyBeam();
	TWeakObjectPtr<USpotLightComponent> Spot;
	TWeakObjectPtr<UTextureLightProfile> Profile;   // held by the light while it is used
	bool bBeamProfile = false;
	float BeamCone = 0, BeamRange = 0, ProfileScale = 1.f;
	uint32 BaseHex = 0xffe6c0;   // FLASHLIGHT-20261124: the bulb's colour for this lamp (warmer for the two cells)
	double Level = 0;
	double Flick = 0;
	double Dark = 0;
	double ThreeIntensity = 0;
	double NativeNearGain = 1, NextNearLog = 0;
	bool bNativeNearReady = false, bLogNear = false;
	TMap<FString, double> Flicks, Sags;
	double SagK = 0;
	double Battery = 1, CellDark = 0, SputterT = 0, WarmNow = -1;
	bool bUvColor = false;
	double WarnFlickT = 0, WarnAgainT = WarnAgainSeconds;   // NIGHT1-VISIBLE-20261204: the warning stutter's time left, and lit time to the next one
	int32 Cuts = 0;
	double SwapT = 0;
	bool bSwapDone = false;
	bool bSaidLow = false, bSaidDead = false, bWarnPending = false;
	// VISIBLE-GEAR-20261114: the lamp in the picture (body, head, lens), made the first time it is wanted. GEAR-MODELS-20261115: or the
	// Gear20261122 lantern (s47.gear.Models), one part, its globe and bulb glowing with the beam (Lens, Bulb); GlowSet the glow last set.
	TArray<TWeakObjectPtr<class UStaticMeshComponent>> Lamp;
	TWeakObjectPtr<class UMaterialInstanceDynamic> Lens, Bulb;
	bool bLantern = false, bLampForFlashlight = false;
	int32 LampGrade = -1;
	float GlowSet = -1.f;
	double InViewAt = -1e9;
	bool bInView = false, bShowInView = false, bViewNow = false, bLampShown = false, bClearInView = true;
	void MakeLamp();
	void PoseLamp(const FVector& LensUE, const FVector& Dir, bool bShow, double Glow);
};
