#pragma once
#include "CoreMinimal.h"

class US47Main;
enum class ES47OmenChannel : uint8;

// FELT-EVENTS-20261204 (blind critic, d254: SARO's scene events fired and were not noticed; the owner's rule «felt, not fired»: an event
// counts only when the player notices it, and it is made theatrical so that they do). One switch, s47.events.Felt (1 default; 0: every
// event exactly as before, nothing here read or written). Existing systems only; this file holds the pure rules and the few lamp and
// room effects the events ask for, each logged once as "S47: felt <id> ...".
//
//   dusk_orb   (S47FreeformDirector) the lights are pulled in toward where the player stood when they came (to 28-42 m, never pushed
//              away), lifted into the view band (about 9 degrees over the eye), drift slowly side to side; bigger and brighter (the glow
//              OrbSizeK, its light OrbLightK); a SARO yard lamp within OrbLampReach of one flickers as it passes (LampFactor). The toast
//              says where the camera is when the player has not got it.
//   roof_steps (S47FreeformDirector) each step is placed on the roof right over the player (or at the roof's edge nearest them) and is
//              louder and less muffled; dust trickles from there (US47Annex::SiftOpen); the nearest yard lamp swings (LampSway) or,
//              indoors, the room's light jumps twice (FS47RoomLights::SetDark).
//   lamp       (FS47Omen::Felt "the lamp cut out") the light the player is near goes out for LampOutSecs: the room's light indoors, the
//              nearest SARO yard lamp within LampNearM outside. At most once per LampGap seconds.
//   crickets   (FS47Omen::Felt "the crickets stopped all at once") the night's bed drops to nothing at once and stays gone HushSecs,
//              then comes back (FS47Ambience::Hush, level 0): every time something real stills them, an ordinary gust only once a night
//              (not every yard gust). At most once per HushGap seconds; Release lets a held one go.
//   observer   (S47FreeformDirector) before night 5 only (ObserverKeptFar, any hour), natural starts only (a forced one: the old visit): a figure (the painted card, FS47CardSilhouette)
//              stands 40-60 m off in the view band for a few seconds, at the edge of a yard lamp's light when one is there with a clear
//              line, on ground found by a trace, never while the player is indoors and counted seen only with a clear line; that is the
//              whole visit, no body comes near. From night 5 the old visit exactly. With no body near the strain's red edge stays faint.
//
// FELT-OUT-20261204 (night item N-04; the d255 critic: service_door_open, radio_crackle, night_hush and «the lamp cut out» fired out in the
// county and nobody noticed them). One switch, s47.events.FeltOut (1 default; 0: the four exactly as before, FitsOut unset, PlayOut false):
//   service_door_open  waits until the door can be noticed: shut, and the player within DoorHeardM of it (heard), or within the Director's
//                      sight test (InView, 120 m) of it; then a slow creak with it. Never 500 m off across the land any more.
//   radio_crackle      the carried set (away from the rack): held up into the picture (FS47FieldRadio::DevHoldUp) with its receive lamp
//                      lit (a small red point light at the held set, WalkieLampLevel), the crackle louder and twice; it waits while the
//                      player is at the wheel (the set is not drawn there); F10's forced one in the cab is heard only.
//   night_hush         only on foot out of doors (in the cab the engine covers the crickets); then the full silence at once for HushSecs.
//   the lamp cut out   (s47.events.Felt's lamp, with no SARO yard lamp within LampNearM) the flashlight itself goes out for TorchOutSecs
//                      (Sag "felt_out", OutLevel), not a blink of a fifth of a second; never during a hunt,
//                      a chase, a taking or while hidden (TorchOutFair).
// Each is watched (S47Gaze, key "felt:<id>", the night's list) and ends with "S47: felt <id> out: <how>, <heard|...> (<verdict> <s>s)".
namespace S47FeltEvents
{
	SIGNAL47_API bool On(); // s47.events.Felt
	SIGNAL47_API bool OutOn(); // s47.events.FeltOut

	// ---------- FELT-OUT: the pure rules (self-tested) ----------
	constexpr double DoorHeardM = 60, DoorSeenM = 120, CrackleHoldSecs = 4.0, TorchOutSecs = 1.6, OutWatchSecs = 8;
	/** The service door may come open now: shut, and heard (within DoorHeardM) or seen (bInView, within DoorSeenM). */
	SIGNAL47_API bool DoorMayOpen(bool bShut, double DistM, bool bInView);
	/** The crickets' stopping is heard: out of doors and not at the wheel. */
	SIGNAL47_API bool HushHeard(bool bOutdoors, bool bDriving);
	/** The crackle may come: at the rack (bNearRack, the old way), or on the carried set when on foot (at the wheel it is not drawn: it waits). */
	SIGNAL47_API bool CrackleMay(bool bNearRack, bool bCarried, bool bDriving);
	/** The flashlight may be put out (REVIEW N-04): never while something hunts or chases the player, nor while they are hidden. */
	SIGNAL47_API bool TorchOutFair(bool bHunted, bool bChased, bool bHidden);
	/** The held set's receive lamp T seconds into Secs, 0..1 (stutters with the two crackles, a steady glow, out over the last half second). */
	SIGNAL47_API float WalkieLampLevel(double T, double Secs, bool bCalm);
	/** For S47SmallHints::Fits: unset with the switch 0 or for an id not ours (the old rule then); else the answer. */
	SIGNAL47_API TOptional<bool> FitsOut(US47Main* M, const FString& Id, const FVector& PlayerAt, const FVector& Anchor, TFunctionRef<bool(const FVector&)> InView);
	/** For S47SmallHints::Play, first: true when it has played the whole event itself (the old play then skipped). */
	SIGNAL47_API bool PlayOut(US47Main* M, const FString& Id, const FVector& Anchor);

	// ---------- the pure rules (self-tested) ----------
	constexpr double OrbNearM = 28, OrbFarM = 42, OrbPullShare = .6, OrbLiftTan = .16, OrbDriftM = 3.5;
	constexpr double OrbSizeK = 2.2, OrbBrightK = 1.8, OrbLightK = 2.5, OrbLampReach = 24;
	/** Where a low light is drawn: Drawn as its flight has it, pulled in toward Eye (three-space) and lifted into the view band. */
	SIGNAL47_API FVector OrbPull(const FVector& Drawn, const FVector& Eye, double Age, int32 Index);
	/** Near contact (a figure or body close) only from night 5 and from 22:00 (NightHour: 8..32, as FS47Happenings::NightHour). */
	SIGNAL47_API bool NearContactAllowed(int32 Night, double NightHour);
	/** The observer is kept far (the far figure is the whole visit) before night 5, at any hour; from night 5 the old visit, untouched. */
	SIGNAL47_API bool ObserverKeptFar(int32 Night);
	constexpr double FigNearM = 40, FigFarM = 60, FigHalfDeg = 28, FigLampBack = 5;
	/** Where the observer stands: 40-60 m from Eye within FigHalfDeg of Fwd (level), FigLampBack metres in front of a lit lamp when one
	 *  is there (the edge of its light, the light behind it), else 50 m straight ahead. Out: the ground point (its Y is Eye's less 1.6;
	 *  the caller seats it). False: Fwd has no level part. */
	SIGNAL47_API bool FigureSpot(const FVector& Eye, const FVector& Fwd, const TArray<FVector>& Lamps, FVector& Out, bool* bOutAtLamp = nullptr);
	/** Every place it may stand, best first: in front of each lit lamp in the band (the nearest to the view's middle first), then 50 m
	 *  out straight ahead and 12 and 24 degrees either side; the caller takes the first with a clear line (REVIEW F2). */
	SIGNAL47_API void FigureSpots(const FVector& Eye, const FVector& Fwd, const TArray<FVector>& Lamps, TArray<FVector>& Out, TArray<bool>& OutAtLamp);
	/** Within HalfDeg of the level view direction (Fwd need not be level). */
	SIGNAL47_API bool InViewBand(const FVector& Eye, const FVector& Fwd, const FVector& At, double HalfDeg);
	/** The nearest of Lamps to At within MaxM (level distance), or INDEX_NONE. */
	SIGNAL47_API int32 NearestLamp(const FVector& At, const TArray<FVector>& Lamps, double MaxM);
	/** A lamp's level while a light passes over it, T seconds: 0.15..1, never more than three dips a second; bCalm: a slow sag to 0.55. */
	SIGNAL47_API float PassFlicker(double T, uint32 Seed, bool bCalm);
	/** A lamp put out: its level T seconds into Secs (a stutter in, dark, a slow strike back over the last 0.8 s). */
	SIGNAL47_API float OutLevel(double T, double Secs, bool bCalm);
	/** A lamp shaken: degrees of swing T seconds in, dying away over Secs. */
	SIGNAL47_API double SwayDeg(double T, double Secs, double Deg);
	constexpr double LampOutSecs = 3.5, LampNearM = 35, LampGap = 90, HushSecs = 20, HushGap = 150;

	// ---------- the game ----------
	/** For S47ExteriorLighting: the factor on the lamp at LampUE now (exactly 1 with the switch 0 or nothing on it). */
	SIGNAL47_API float LampFactor(const FVector& LampUE);
	/** For S47ExteriorLighting: the swing on the lamp at LampUE now (zero with nothing on it). */
	SIGNAL47_API FRotator LampSway(const FVector& LampUE);
	/** A low light at At (three-space) this frame: the lamps within OrbLampReach flicker while it stays near. */
	SIGNAL47_API void OrbOver(const FVector& At);
	/** The lamp at LampThree out for Secs; swung for Secs. */
	SIGNAL47_API void LampOut(const FVector& LampThree, double Secs);
	SIGNAL47_API void LampSwing(const FVector& LampThree, double Secs, double Deg);
	/** A SARO room's light out for Secs (FS47RoomLights::SetDark), or two quick jumps (bJump). False: no such room lit. */
	SIGNAL47_API bool RoomOut(US47Main* M, const FString& Room, double Secs, bool bJump);
	/** The SARO room the player is in (control, corridor, records, office), or empty. */
	SIGNAL47_API FString RoomHere(US47Main* M);
	/** The lit SARO yard lamps (three-space), from the web. */
	SIGNAL47_API void Lamps(US47Main* M, TArray<FVector>& Out);
	/** FS47Omen::Felt tells it what the player could notice (the lamp, the crickets). */
	SIGNAL47_API void OnOmen(US47Main* M, ES47OmenChannel Channel, const TCHAR* What, bool bReal);
	SIGNAL47_API void Step(US47Main* M, double Dt); // every frame (S47Main), after the omen's readers
	SIGNAL47_API void Release(US47Main* M);         // everything given back (session end, switch 0): rooms relit that are still ours, a held hush let go, the Director's far figure
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
