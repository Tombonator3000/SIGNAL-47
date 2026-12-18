#pragma once
#include "CoreMinimal.h"
#include "S47NightShape.h"

class US47Main;

// PEAK-COMES-20261204 (blind critic d254, crit-playtest-20261203/RAPPORT-d254.md: «Peak at 22:11 (the clock, 22:00: the night comes to the
// player out there)», and from 20:08 to 04:24 nothing at all came; fear 3/10, night pacing 2/10). The night shape's Peak only opened a
// gate: nothing was sent. Now, when the Peak has begun (by the clock or by an arrival) and WaitS (20 game minutes) have gone with no act
// granted (S47NightShape's bPeakSpent) and nothing loud in progress, the director brings the night's act to where the player is, with what
// there is (no new art):
//   out (the road, the land, SARO's yard)  the lights over the land (the director's town_lights act: eight drifting lights, at the farm's
//                                          size), held NearM to FarM ahead of the player within ConeDeg of the view, Lift over the ground,
//                                          named after the nearest place of the list; their marks are left under them (the farm site), no
//                                          radio tip (the player is looking at them)
//   in SARO's building, or (seed) its yard SARO's own: response_lights over the station
// Which, how far, how far off the view's middle and how high: the Hive's per-night seed (S47NightTally::Seed). The act asks the loud book
// as every light act does (S47LoudSlots::May, ESys::Light: a distant light 1 point, over SARO 2; never near contact, never nearer than
// MinM), and is refused when the book refuses it (the budget, the count, another act in progress). Then the gaze (S47Gaze) watches it up to
// GazeS real seconds: "S47: gaze peak:N <seen|glimpsed|missed> ...". Missed: one follow-up, FollowMinS to FollowMaxS later, sound and light
// (the coyotes from that way, and the lights again in the view), at most one a night.
// Logged "S47: peak comes <act> at <place> <dist> m (...)"; a start the director could not make is logged once a night with why, and tried
// again every RetryS of the clock while the Peak lasts. Nothing saved: a Continue keeps the shape (its act came, or not) and the book.
// s47.night.PeakComes 1 (default; needs s47.night.Shape). 0: the Peak only opens the gate, as before.
namespace S47PeakComes
{
	SIGNAL47_API bool On();
	SIGNAL47_API void SetForTest(int32 InOn); // -1 gives the switch back

	inline constexpr double WaitS = 20 * 60.;                       // game seconds into the Peak with nothing granted
	inline constexpr double MinM = 150., MaxM = 600.;               // the band an act is ever placed in
	inline constexpr double NearM = 200., FarM = 450.;              // the band drawn from the seed (inside MinM..MaxM)
	inline constexpr double ConeDeg = 8.;                           // at most this far off the middle of the view (S47Gaze::SeenDeg 15)
	inline constexpr double GazeS = 20.;                            // real seconds the gaze waits
	inline constexpr double FollowMinS = 10 * 60., FollowMaxS = 15 * 60.; // game seconds after a missed one
	inline constexpr double RetryS = 60.;                           // game seconds between tries when it could not start

	enum class EAct : uint8 { None, Lights, SaroLights };
	SIGNAL47_API const TCHAR* ActId(EAct A); // "town_lights", "response_lights"
	enum class EStep : uint8 { Wait, Deliver, FollowUp };

	// NIGHT1-VISIBLE-20261204 (blind critic d255: the Peak's lights came at 20:41 and were glimpsed, then 21:06 to 04:00 was black desert with
	// only toasts; night pacing 4/10). s47.night.SecondSign 1: an act that was seen or glimpsed (not missed) gets the same one follow-up as a
	// missed one (the same act again, ahead in the view, with the coyotes from that way: the book has it already, it is not paid twice and
	// takes no second slot), timed as an echo between EchoFrom and EchoUntil (23:00 to 02:00), at least EchoGapS after the first, while the
	// night is the Peak's or on the way home (never in the Afterglow: the player back on SARO's ground has SARO's own small sign). The
	// lights are 150 m and more off: never near contact. 0: a follow-up only after a missed one, as before.
	SIGNAL47_API bool SecondSignOn();
	inline constexpr double EchoFrom = 23., EchoUntil = 26., EchoGapS = 60 * 60., EchoSpreadH = .75; // night hours; game seconds; hours
	// The echo's night hour for an act that came at DeliveredHour (night hours, 24 and over past midnight): EchoFrom or EchoGapS after it,
	// whichever is later, plus up to EchoSpreadH from the seed; -1 when that is past EchoUntil - .25 (no echo tonight).
	SIGNAL47_API double EchoHour(int32 Seed, int32 Night, double DeliveredHour);

	// GLANCE-PEAK-20261205 (N-24; both blind critics logged the Peak's lights on night 1 as "glimpsed 0.0 s"). The week's one forced glance
	// (S47ForcedGlance: farm:lamp_edge, close contact from night 5, is its only other anchor) is offered by the Peak's own act on nights 1 to
	// GlanceLastNight: while the gaze watches the lights the director brought (the far lights, town_lights over the land or SARO's
	// response_lights; their middle, PcPoints[0]) and the player looks more than S47ForcedGlance::InViewDeg off them, at least GlanceLeadS
	// into the watch and with MinStandS of it left, S47ForcedGlance::Offer(M, "peak", ..., bClose false) is asked once for that watch (on
	// nights 1-2 without tonight's draw: bNoDraw). Only when the glance really starts (OnGiven) is the night marked and the cue played from
	// that way GlanceCueM out (existing sounds: at SARO the rack's relay, US47Audio::RelayClack through a wall; out on the land a distant
	// "metalTap" knock, low-passed), as the view is drawn 60-80% of the way toward them for under a second. ForcedGlance's own Decide keeps the camera rules (Camera moments,
	// Head motion off = reduced motion, driving, menus, a held or layered camera such as the case shot, the lens) and the once-a-week book:
	// whichever comes first spends it. Here also never during a chase (the door loop's, the farm's field chase, a taking, the set hunting)
	// or while hidden; at most one given a night (FState::bGlanced). Log "S47: peak comes: glance offered ...", then ForcedGlance's
	// "S47: forced glance peak <deg> deg <s> s", "S47: peak comes: glance given ..." and the gaze's "S47: gaze peak:N ...". F10 Tonight: Line() under the shape.
	// s47.gaze.GlancePeak 1 (default); 0: nothing offered, as before.
	SIGNAL47_API bool GlancePeakOn();
	inline constexpr int32 GlanceLastNight = 4;
	inline constexpr int32 GlanceNoDrawLastNight = 2; // nights 1-2: ForcedGlance's tonight draw is skipped (the book and camera rules hold)
	inline constexpr double GlanceLeadS = 1.5;  // real seconds into the watch before the offer (the lights up and lit)
	inline constexpr double GlanceCueM = 30.;   // the relay's clack this far out along the line to the lights
	struct FGlanceIn
	{
		bool bOn = true, bWatching = true, bActUp = true, bSeen = false, bDone = false, bTried = false;
		bool bChase = false, bHidden = false;
		int32 Night = 1;
		double OffDeg = 90, Watched = 5;
	};
	// Pure: whether the Peak asks ForcedGlance now (Why: the reason it does not, static text).
	SIGNAL47_API bool GlanceMay(const FGlanceIn& In, const TCHAR*& Why);
	// Pure: how long the lights stand under the gaze from now (GazeS - Watched).
	SIGNAL47_API double GlanceStandS(double Watched);

	struct FState
	{
		int32 Night = 0;
		bool bDelivered = false, bMissed = false, bFollowed = false;
		bool bEcho = false;      // NIGHT1-VISIBLE-20261204: the follow-up is the echo of a seen act (s47.night.SecondSign)
		double EchoBy = -1;      // ... and the clock it must start by (EchoUntil)
		double DeliveredAt = -1, FollowAt = -1, NextTry = -1;
		EAct Act = EAct::None; // (review 5) the first act's: the follow-up is the same act
		bool bGlanced = false;    // GLANCE-PEAK-20261205: the forced glance offered and promised tonight (one a night at most)
	};

	// ---- pure ----
	// What to do now. PeakSince: the clock the Peak began (S47NightShape's Since in the Peak); bPeakSpent: an act came in it.
	SIGNAL47_API EStep Next(bool bOn, const FState& S, S47NightShape::EPhase Phase, double PeakSince, double Clock, bool bPeakSpent, bool bLoudOn);
	SIGNAL47_API double FollowDelay(int32 Seed, int32 Night); // FollowMinS..FollowMaxS
	// The point (scene x, z) Dist metres from Eye along Fwd turned OffDeg (both from the seed, Salt the try): NearM..FarM, within ConeDeg.
	SIGNAL47_API FVector2D PlaceInView(const FVector2D& Eye, const FVector2D& Fwd, int32 Seed, int32 Night, uint32 Salt, double* OutDist = nullptr, double* OutOffDeg = nullptr);
	SIGNAL47_API double LiftFor(int32 Seed, int32 Night);    // 18..32 m over the ground
	SIGNAL47_API EAct ActFor(bool bAtSaro, bool bIndoors, int32 Seed, int32 Night);

	// ---- the game ----
	SIGNAL47_API void Frame(US47Main* M); // each frame of Freeform play with the night's rules live (S47NightShape::Frame; not a developer night)
	SIGNAL47_API FString Line();          // F10 / tests: tonight's state in words
	SIGNAL47_API void Reset();
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
