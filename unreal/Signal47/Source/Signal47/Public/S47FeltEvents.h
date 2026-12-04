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
//              then comes back (FS47Ambience::Hush, level 0). At most once per HushGap seconds.
//   observer   (S47FreeformDirector) a figure (the painted card, FS47CardSilhouette) stands at the edge of a yard lamp's light 40-60 m
//              off in the view band for a few seconds, between the player and the light; before near contact is allowed
//              (NearContactAllowed: night 5 and 22:00) that is all there is, no body comes near. The red edge of the strain is not
//              touched by this file; with no body near it stays faint.
namespace S47FeltEvents
{
	SIGNAL47_API bool On(); // s47.events.Felt

	// ---------- the pure rules (self-tested) ----------
	constexpr double OrbNearM = 28, OrbFarM = 42, OrbPullShare = .6, OrbLiftTan = .16, OrbDriftM = 3.5;
	constexpr double OrbSizeK = 2.2, OrbBrightK = 1.8, OrbLightK = 2.5, OrbLampReach = 24;
	/** Where a low light is drawn: Drawn as its flight has it, pulled in toward Eye (three-space) and lifted into the view band. */
	SIGNAL47_API FVector OrbPull(const FVector& Drawn, const FVector& Eye, double Age, int32 Index);
	/** Near contact (a figure or body close) only from night 5 and from 22:00 (NightHour: 8..32, as FS47Happenings::NightHour). */
	SIGNAL47_API bool NearContactAllowed(int32 Night, double NightHour);
	constexpr double FigNearM = 40, FigFarM = 60, FigHalfDeg = 28, FigLampBack = 5;
	/** Where the observer stands: 40-60 m from Eye within FigHalfDeg of Fwd (level), FigLampBack metres in front of a lit lamp when one
	 *  is there (the edge of its light, the light behind it), else 50 m straight ahead. Out: the ground point (its Y is Eye's less 1.6;
	 *  the caller seats it). False: Fwd has no level part. */
	SIGNAL47_API bool FigureSpot(const FVector& Eye, const FVector& Fwd, const TArray<FVector>& Lamps, FVector& Out, bool* bOutAtLamp = nullptr);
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
	SIGNAL47_API void Release(US47Main* M);         // everything given back (session end, switch 0)
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
