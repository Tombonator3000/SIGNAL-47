#pragma once
// TAKE-FX (8 Dec 2026; s47.caliche.TakeFx, default 1; 0 is today exactly: nothing here is made, lit, heard or moved).
//
// Tom, 8 Dec: «Når den er bak og noe prøver å ta spilleren, må det komme ubehagelig UFO-lys og effekter (ekte Niagara FX, Unreal) slik vi
// har brukt før på SARO.» The Night Shift's existing take moments in the back rooms (the back hall, stockroom, parts room and staff room,
// janitor closet, both washrooms, the service bay and the rear yards) get the SARO abduction's look and sound. No new take and no new
// mechanic: the hunt, the hide rooms and the staff-room locker decide exactly as before; this only dresses what they already do.
//
// Three weights, one timeline (S47MidnightTakeFx::LookAt, pure):
//   Near   the hunter stops at the clerk's door, listens and moves on, or a latch holds: the tubes sag and buzz, a pale wash comes
//          through the ceiling for a breath and goes (2.2 s).
//   Grab   it finds the clerk (a hide room opened, the locker torn open) or strikes the clerk in the back: brownout, the battery lamps,
//          three-flash strobe with sparks from the tube, then the pillar: the craft's beam through the ceiling onto the clerk, dust and
//          loose things lifting, heavy hand-held shake, a slow push in, a fringe and grain spike and a white kick; then back (3.0 s).
//   Taken  the clerk goes down for good (Caught): the same, longer, and at the top the picture bleaches to white, the sound is cut
//          with the click K3 made at SARO, and the closing sheet follows (4.8 s; the shift waits for it, HoldsReport).
//
// What it reuses (nothing new authored): FS47FxUfoLift (S47FxLift.h: NS_S47_Ufo's beam column, rim sparks and rising dust,
// NS_S47_BeamDust in the cone, NS_S47_Smoke kicked at the feet, the shadowless volumetric cone in its own local fog pocket, the Lumen
// bounce), NS_S47_ArcSparks from the nearest tube (as S1 TrueForm's), FS47CameraMoment (field of view only, bNoTurn), the walker's
// own shake, the back rooms' lamps, tube glass and battery emergency heads (FS47MidnightBackrooms::TakeLights), and SARO's sounds:
// the abduction's pressure bed (US47Audio::Pressure), its 37/52.5/74 Hz tone, its :16 beep and :40 click, the station's Contactor,
// PowerDown and PowerUp, metalTap for rattling dressing, Gasp.
//
// Photosensitivity (S47SkyFlicker.h's rule): never more than three flashes in any second; with Calm flashes the lights only sag, the
// white comes slower and the white kick is gone. Reduced motion and Camera moments are FS47CameraMoment's and the walker's own.
// Co-op: the host's snapshot carries the last take (FS47MidnightStation::TakeFxView, S47MidnightLink "takeFx"); each side plays it,
// the clerk it happens to in full, the other from outside (light, beam, dust, sparks and placed sounds; no camera, no screen).
// Bounded: at most six loose things, one key light, one doorway light, one spark system and the lift's rig; idle it does nothing.
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "Templates/SharedPointer.h"
#include "S47Audio.h"

class US47Main;
class FS47MidnightBackrooms;
class FS47FxUfoLift;
class FS47CameraMoment;
class UNiagaraComponent;
class USpotLightComponent;
class UPointLightComponent;
class UStaticMeshComponent;

namespace S47MidnightTakeFx
{
	bool On();
	/** s47.caliche.TakeFx.Scale, 0 to 2 (1): the light, the lift, the shake and the screen; the white of a taking always reaches white. */
	double Scale();
	enum class EKind : uint8 { Near, Grab, Taken };
	inline constexpr int32 KindCount = 3;
	const TCHAR* KindId(EKind Kind);
	double Length(EKind Kind);
	/** When the strobe, the pillar, the release (Grab, Near) or the white (Taken) begin, seconds from the start. */
	double StrobeAt(EKind Kind);
	double PillarAt(EKind Kind);
	double EndAt(EKind Kind);
	/** The field of view the push closes to (degrees), and when it starts; 0: none. */
	double PushFov(EKind Kind);
	struct FLook
	{
		double Lights = 1;   // the back rooms' lamps, a share of their own (1 as they are)
		double Beam = 0;     // the craft's beam and cone through the ceiling, 0..1
		double Key = 0;      // the key light under the ceiling onto the clerk, 0..~1.6
		double Door = 0;     // the light pouring through the doorway behind the hunter, 0..1
		double Lift = 0;     // the loose things lifting and rattling, 0..1
		double Shake = 0;    // the walker's shake held at least at this, 0..1
		double Fringe = 0;   // chromatic fringe added (the camera's SceneFringeIntensity)
		double Grain = 0;    // film grain at least this
		double Bleach = 0;   // the white (colour offset), 0..1
		double Drone = 0;    // the abduction's tone, 0..1
		double Bed = 0;      // the abduction's pressure bed, 0..1
		bool bBattery = false; // the battery emergency heads on
		const TCHAR* Stage = TEXT("calm");
	};
	FLook LookAt(EKind Kind, double T, double Scale, bool bCalm);
	/** The lamps' share in a strobe at S seconds into it: three short blips in every 1.4 s (never more than three flashes a second). */
	double StrobeLights(double S, bool bCalm);
	/** How many times the lamps flash up (cross .5 rising) between From and To seconds of a timeline (pure; the photosensitivity check). */
	int32 Flashes(EKind Kind, double From, double To, bool bCalm);
	/** A flash: the lamps up over half, or the white over a fifth. */
	bool FlashLit(const FLook& L);
	/** The most flashes in any (closed) second of From's timeline raised to To at RaiseT (pure; the self-test's proof across raises). */
	int32 WorstRaised(EKind From, EKind To, double RaiseT, bool bCalm);
	/** The back of the station (the back rooms west of the shop, the service bay, the rear yards); the shop and the forecourt are not. */
	bool InBack(const FVector2D& P);
	/** Where the light comes from over P: just over the ceiling indoors (scene metres), high over the yards (a craft over you). */
	double CeilingAt(const FVector2D& P, double Floor, bool& bOpenSky);
	/** A take already running is raised to Kind (Near -> Grab -> Taken) at this time into the new timeline; From == To: the same again. */
	double RaiseAt(EKind From, EKind To, double T);
	void SelfTest(TFunctionRef<void(bool, const FString&)> Check);
}

class FS47MidnightTakeFx
{
public:
	FS47MidnightTakeFx();
	~FS47MidnightTakeFx();
	FS47MidnightTakeFx(const FS47MidnightTakeFx&) = delete;
	FS47MidnightTakeFx& operator=(const FS47MidnightTakeFx&) = delete;

	void Start(US47Main* Main, FS47MidnightBackrooms* Rooms);
	void Stop();
	/** A take moment at At (scene x, z) on Floor. bSelf: this machine's clerk (the camera, the screen and the sounds in the head); false:
	 *  seen from outside. Who: 0 the station clerk, 1 the relief (co-op). Door: the back door it came through, INDEX_NONE for none.
	 *  False (and nothing done): the switch off, not in the back, or a stronger take already running. */
	bool Play(S47MidnightTakeFx::EKind NewKind, const FVector2D& InAt, double InFloor, bool bInSelf, int32 InWho, int32 InDoor = INDEX_NONE);
	void Step(double Dt);
	/** Over at once, everything as it was (a paper over the shop, the closing sheet, the night's end). */
	void Settle();
	bool Busy() const { return bLive; }
	/** A taking still running (the shift's closing sheet waits for its white). */
	bool HoldsReport() const;
	S47MidnightTakeFx::EKind Kind() const { return Current; }
	double Age() const { return T; }
	// co-op: the last take this side started itself (the snapshot), and the other side's
	int32 Serial() const { return Played; }
	void Last(int32& OutKind, FVector2D& OutAt, double& OutFloor, int32& OutWho, int32& OutDoor) const;
	void Mirror(int32 Serial, int32 InKind, const FVector2D& InAt, double InFloor, int32 InWho, int32 InDoor, int32 Me);
	// the route: each stage as it began ("start@0.00 strobe@1.01 ..."), and whether the last taking reached its cut
	const FString& StagesForTest() const { return Stages; }
	bool CutForTest() const { return bCut; }
	double PeakBleachForTest() const { return PeakBleach; }
	int32 LooseForTest() const { return Loose.Num(); }
	bool LiftShownForTest() const;

private:
	US47Main* M = nullptr;
	FS47MidnightBackrooms* Rooms = nullptr;
	bool bLive = false, bSelf = false, bCut = false, bCalm = false, bOpenSky = false, bLiftReady = false, bMirroring = false, bBedTried = false;
	S47MidnightTakeFx::EKind Current = S47MidnightTakeFx::EKind::Near;
	double T = 0, Clock = 0, Floor = 0, Ceiling = 0, PeakBleach = 0, RattleIn = 0, PushTry = 0;
	// a taking's white: the shift waits HoldLeft past the cut for it, and gives the screen back after WhiteLeft if no sheet came
	double HoldLeft = 0, WhiteLeft = 0;
	FVector2D At = FVector2D::ZeroVector;
	int32 Who = 0, Door = INDEX_NONE, Played = 0, Mirrored = INDEX_NONE;
	// the last take this side started (for the co-op snapshot)
	S47MidnightTakeFx::EKind LastKind = S47MidnightTakeFx::EKind::Near;
	FVector2D LastAt = FVector2D::ZeroVector;
	double LastFloor = 0;
	int32 LastWho = 0, LastDoor = INDEX_NONE;
	FString Stages, StageNow;
	FVector TubeUE = FVector::ZeroVector;
	bool bHasTube = false;
	TUniquePtr<FS47FxUfoLift> Lift;
	TSharedPtr<FS47CameraMoment> Push;
	bool bPushed = false;
	TWeakObjectPtr<USpotLightComponent> KeyLight;
	TWeakObjectPtr<UPointLightComponent> DoorLight;
	TWeakObjectPtr<UNiagaraComponent> Sparks;
	struct FLoose { TWeakObjectPtr<UStaticMeshComponent> C; FTransform Was; double Up = 0, Freq = 0, Phase = 0; };
	TArray<FLoose> Loose;
	// the camera's post process as it was before the first touch
	bool bPost = false, bWasFringe = false, bWasGrain = false, bWasOffset = false;
	float WasFringe = 0.f, WasGrain = 0.f;
	FVector4 WasOffset = FVector4(0, 0, 0, 0);
	// the abduction's tone and bed (this clerk's only)
	TSharedPtr<FS47GainNode> ToneGain;
	TArray<TSharedPtr<FS47OscillatorNode>> ToneOsc;
	FS47Pressure Bed;

	void Beat(const TCHAR* Stage);
	void Build();
	void Apply(const S47MidnightTakeFx::FLook& L, double Dt);
	void Screen(const S47MidnightTakeFx::FLook& L);
	void RestoreScreen();
	void Sounds(const S47MidnightTakeFx::FLook& L, double Dt);
	void ToneOn();
	void ToneOff();
	void Release(bool bTaken);
	FVector Three(double Y) const;
};
