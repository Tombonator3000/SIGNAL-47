#pragma once
#include "CoreMinimal.h"

class US47Main;

// ROCK-LANDING-20261205 (RANKING-5 N-45; NETTENE night 9 «three figures by the craft», the last NETTENE night not in the code).
// s47.ufo.RockLanding (1). Night 9, from 22:00 to 05:00 (Tom: near contact rare before 22:00 and never before night 5), out at the flat-top
// rock west of Caliche (S47EventPlaces "saucer_rock", road -760, 2240): the craft stands down in the wash past the rock, a hard white light
// under it pouring across the sand toward the player, and three dark figures stand in that light between it and him, a little apart, their
// shadows running long across the lit ground at him. Seen from far off (it is set when the player is ShowMinM to ShowMaxM from the rock and
// the rock is out of his view or far), it waits for him (events wait for the player): nothing ends it until he comes. Reused, nothing new
// drawn: the weekly craft's presentation (FS47UfoPresentation: its lamps, its core, its shadowed ground beam, its fill), the procedural
// craft body (FS47CraftBody, without its own near lights: the light budget is the beam and one shadowless fill), the painted outline cards
// (FS47CardSilhouette, as S47WindowWarn and N-21: standing, head bent, turned; their edge lit by the craft), and for each a long shadow
// painted on the ground (the same outline, black, laid flat from its feet away from the craft and pitched to the ground at its end).
//
//   Looked at SeenS seconds (S47Gaze, the watcher "road:saucer_wash"; a far light judged by its size): the light goes out and the three
//   are gone in the same frame; the lamps glow low DarkS seconds, then it lifts straight up, fast and silent (S47UfoClose::LiftUp).
//   Within WaitStageM of it and not looked at for WaitS seconds: it goes the same way (missed).
//   The player nearer than NearM to any of it: everything gone at once, the same frame. It never comes to him (no near contact).
//   Left behind: the landing's own ring site where it sat (FS47Happenings::LeaveRingAt: the burned ring, its coals, its four pressed feet to
//   cast), a field record (CE-3, "lights_trace_rock_d<n>") when it was seen or he came close, else a quiet mark ("ufo_close_rock_d<n>").
//   A photograph of it while it stands is a seen frame (S47PhotoGaze). Once a game; not set on night 9 (another event, a craft pass that
//   night, the week's case): night 10, then 11. It counts as week 2's craft once it was set (S47UfoClose's week count reads HadNight);
//   never set, the week's quota is unchanged. The star sky and the fog are never touched. Nothing here is saved: what came is in the
//   findings. 0: nothing of it, exactly as before.
namespace S47RockLanding
{
	SIGNAL47_API bool On(); // s47.ufo.RockLanding

	constexpr int32 FirstNight = 9, LastNight = 11;
	constexpr double FromHour = 22., UntilHour = 29.; // night hours (S47NightTiers::NightHour): 22:00 to 05:00
	constexpr double ShowMinM = 200., ShowMaxM = 1500., ShowHiddenDeg = 40., ShowFarM = 700., LeaveM = 1900.;
	constexpr double NearM = 50., WaitStageM = 320., WaitS = 20., SeenS = 3., DarkS = 1.2, LiftS = 3.;
	constexpr double CraftPastRockM = 34., CraftTurnDeg = 35., FiguresFromCraftM = 12., CraftWidthM = 16., LampUpM = 2.6;
	constexpr double GapMinM = 1.1, GapMaxM = 1.6, ShadowMaxM = 16.;

	// ---------- pure ----------
	// Tonight it may be set: night 9 to 11, 22:00 to 05:00, never set before in this game, the week still owing its craft (QuotaLeft:
	// S47UfoClose::WeeklyQuota less CameThisWeek, more than 0: week 2 never gets two), the night free (no other event, no craft pass
	// tonight, the massive light, the week's case, a taking). Not free on night 9: night 10, then 11; then it lapses. The night's loud slot
	// (S47LoudSlots Craft) is asked and taken by the game when it is set.
	SIGNAL47_API bool RockDue(int32 Night, double NightHour, bool bHadBefore, int32 QuotaLeft, bool bNightFree);
	// The player DistM from the rock, the rock OffDeg off his view: set now (ShowMinM to ShowMaxM, and out of view or ShowFarM on).
	SIGNAL47_API bool SetsFrom(double DistM, double OffDeg);
	// Week 2's craft is kept for it: while it is still due (on, never set this game), the weekly pass does not start on nights PendFromNight
	// to LastNight (the Hive's or the seed's); from night 12 (it lapsed) the pass is free again, so week 2 still has exactly one craft.
	constexpr int32 PendFromNight = 8;
	SIGNAL47_API bool PendingWith(bool bOn, int32 Night, bool bHadBefore);
	// Pure; the game's: s47.ufo.RockLanding and this game's findings (S47UfoClose's weekly pass asks it)
	SIGNAL47_API bool Pending(const US47Main* M, int32 Night);
	// Where it stands, by the player's place when it is set (road-local x, z): the craft CraftPastRockM past the rock, turned CraftTurnDeg
	// off the line (the seed's side) so the rock does not hide it; the three FiguresFromCraftM toward him from it, GapMinM to GapMaxM apart.
	struct FLayout { FVector2D Craft = FVector2D::ZeroVector; FVector2D Fig[3]; double Scale[3] = { 1, 1, 1 }; };
	SIGNAL47_API FLayout Layout(const FVector2D& Rock, const FVector2D& From, int32 Seed);
	// A figure's shadow from a lamp LampUp metres over the ground Dist metres off (flat), the figure Height metres: Height * Dist /
	// (LampUp - Height), at most ShadowMaxM (and ShadowMaxM when the lamp is no higher than the head).
	SIGNAL47_API double ShadowLength(double Height, double Dist, double LampUp);
	enum class EPhase : uint8 { Idle, Shown, Dark, Lift, Gone };
	struct FRun { EPhase Phase = EPhase::Idle; double Wait = 0, PhaseAge = 0; bool bSeen = false, bNear = false, bMissed = false; };
	// One step while it is out: DistM the player's flat distance to the nearest of it, SeenSecs the watcher's seen seconds, bLooking he
	// glances at it now (clear, in the glance cone). Shown: nearer than NearM: Gone (bNear: he came near with its light up) at once; SeenSecs SeenS: Dark (bSeen); within
	// WaitStageM and not looking, Wait on: WaitS, Dark (bMissed). Dark: DarkS, Lift (nearer than NearM: Gone). Lift: LiftS, Gone.
	SIGNAL47_API void RunStep(FRun& R, double Dt, double DistM, double SeenSecs, bool bLooking);
	// What is drawn in a phase: the three and their shadows (Shown only), the craft (Shown, Dark, Lift), the beam (Shown only).
	SIGNAL47_API bool FiguresDrawn(EPhase P);
	SIGNAL47_API bool CraftDrawn(EPhase P);
	SIGNAL47_API bool BeamDrawn(EPhase P);

	// ---------- the game ----------
	SIGNAL47_API void Step(US47Main* M, double Dt); // every frame (S47Main, after S47UfoClose::Step)
	SIGNAL47_API bool Busy();                        // out now (Shown, Dark, Lift): a craft holds the night (S47UfoClose::CraftNow)
	SIGNAL47_API bool HadNight(const US47Main* M, int32 Night); // it was set that night (its record or its quiet mark)
	SIGNAL47_API FString FieldKey(int32 Night);     // "lights_trace_rock_d<n>"
	SIGNAL47_API FString QuietKey(int32 Night);     // "ufo_close_rock_d<n>"
	// F10 ("Craft horizon (T)"): set it now from where the player stands (no night, hour or once asked; the switch as in play). bHold: the
	// gaze does not end it for HoldS seconds (pictures); nearer than NearM still does.
	constexpr double HoldS = 30.;
	SIGNAL47_API bool DevArm(US47Main* M, bool bHold);
	SIGNAL47_API bool DevFiguresAt(FVector& Out); // the three's middle at chest height (three-space; false: not out)
	SIGNAL47_API FString DevState();
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
