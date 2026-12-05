#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

class US47Main;

// FORCED-GLANCE-20261203 (Docs/Design/World/NattForNatt/PLAN.md item 13, LAERDOM_ANDRE_SPILL.md: "Tvunget blikk, sjelden og kort", They
// Are Here). At most once an in-game week, right after an anchor's own sound cue where the thing it shows will stand for a while, the
// view is drawn toward the source: a smooth ease (the camera moment's smoothstep, S47CameraMoment::Curve; never a snap) of Reach (0.6 to
// 0.8, drawn per night from the Hive's seed) of the angle, at most MaxTurnDeg, all in at most s47.gaze.ForcedGlanceMaxSec (1 s), then
// the view eases back onto the player's own look. Nothing of the player's input is locked: the camera moment only layers the rendered
// view (AS47Walker::ViewLayer); the mouse turns the look underneath all along. No push of the field of view.
// The thing is then judged by the anchor's own gaze watcher (S47Gaze) as always: the turn only brings it nearer the middle of the view
// (seen, glimpsed or missed by the same rule; with Reach under 1 it is still the player who must look the rest of the way).
//
// Given only when all hold (Decide, pure):
//   the switch on; "Camera moments" on and "Head motion and bumps" on (the motion comfort option: off, never a glance);
//   not driving, no menu, modal or held night, Dale not speaking, the camera not held or layered by anything else (the cab, a screen,
//   a shot, an abduction's own layer), no cinematic, nobody being taken (FS47Taken, the abduction), the field camera not raised;
//   the source more than InViewDeg (15) off the view (already in view: no need), and the thing standing at least MinStandS more;
//   a close-contact anchor (bClose) only from CloseFromNight (5) and from CloseFromHour (22:00) on (the near-contact rule; the anchor's
//   own gates already hold it, this never lets one come earlier);
//   not yet this week (weeks of seven nights: nights 1-7 week 1 ...), for the game's seed; and tonight's draw allows it (ChanceTonight,
//   S47NightTally::Draw with this module's own salt: seeded per night with s47.night.Seeded, so a Continue gives the same night).
// Offer is asked the frame the anchor plays its cue: true means the glance is promised DelayS later (the caller then plays its cue; with
// the switch 0 or a refusal it plays nothing new). Step (once a frame, FS47WeekCase::Step) gives it when due, asking the passing
// refusals again (a menu opened, the source come into view: dropped, the week not spent). Cancel drops a pending one (the thing gone).
// The week's use is saved with the Director ("forcedGlance": seed, week, night), so a Continue does not give a second one that week.
// Log: "S47: forced glance <anchor> <deg> deg <sec> s" (deg: the turn given, sec: the whole move), refusals at Display as
// "S47: forced glance <anchor>: not given: <why>".
// s47.gaze.ForcedGlance (1): as above. 0: nothing is offered (the anchors exactly as before, no new cue).
// s47.gaze.ForcedGlanceMaxSec (1.0): the whole move's length, clamped to MinSec..1.
// Wired: farm:lamp_edge (S47FarmSite.cpp: the Pale One set down at the edge of the lamp's light, standing S47FarmAnchors::LampWaitS;
// its cue one step of its own feet there, as the visit's searching step). Other anchors call Offer the same way.
namespace S47ForcedGlance
{
	SIGNAL47_API bool On();       // s47.gaze.ForcedGlance
	SIGNAL47_API double MaxSec(); // s47.gaze.ForcedGlanceMaxSec, clamped

	inline constexpr double InViewDeg = 15, MaxTurnDeg = 90, ReachMin = .6, ReachMax = .8;
	inline constexpr double MinSec = .3, MostSec = 1, DelayS = .3, MinStandS = 3, ChanceTonight = .65;
	inline constexpr int32 CloseFromNight = 5, NightsAWeek = 7;
	// A promised glance not given within StaleS of its due time (the game paused: Step is not called while it is held; or nothing stepped
	// it) is dropped, never given late; a new Offer replaces a stale one. Pure:
	inline constexpr double StaleS = .5;
	inline bool Stale(double Due, double Now) { return Now - Due > StaleS; }
	inline constexpr double CloseFromHour = 22;
	inline constexpr uint32 SaltTonight = 0x46474c4eu, SaltReach = 0x4647524bu; // (this module's own: never reused)

	inline int32 WeekOf(int32 Night) { return (FMath::Max(1, Night) - 1) / NightsAWeek + 1; }
	// The hour of the night: 00-08 counted as 24-32 (the night runs to 08:00, as FS47FreeformSession::NightOf). Pure.
	inline double NightHour(double HourOfDay) { return HourOfDay < 8 ? HourOfDay + 24 : HourOfDay; }
	SIGNAL47_API bool CloseOpen(int32 Night, double HourOfDay);
	// Tonight's draw (0..1) into the share of the angle: ReachMin..ReachMax. Pure.
	SIGNAL47_API double ReachOf(double Draw01);
	// The share actually turned: Reach, made smaller so the turn is never more than MaxTurnDeg. Pure.
	SIGNAL47_API double ReachFor(double OffDeg, double Reach);
	// The move: in, hold, out (seconds), the whole Whole (clamped MinSec..MostSec): in .35, hold .25, out .4 of it. Pure.
	SIGNAL47_API void Shape(double Whole, double& In, double& Hold, double& Out);

	// What has been given: by the game's seed, the week and the night it was given in (0: none).
	struct FBook
	{
		int32 Seed = 0, Week = 0, Night = 0;
	};
	// Free in Night's week for Seed. Pure.
	inline bool FreeIn(const FBook& B, int32 Seed, int32 Night) { return B.Week <= 0 || B.Seed != Seed || B.Week != WeekOf(Night); }
	SIGNAL47_API void Use(FBook& B, int32 Seed, int32 Night);

	struct FIn
	{
		bool bOn = true, bMoments = true, bHeadMotion = true;
		bool bDriving = false, bMenu = false, bDialogue = false, bHeld = false, bCinematic = false, bTaken = false, bLens = false;
		bool bClose = false;          // a close-contact anchor (the near-contact rule)
		double OffDeg = 90;           // the source off the view, degrees (-1: unknown)
		double StandS = 10;           // how long the thing stands there from now
		int32 Night = 1, Seed = 0;
		double HourOfDay = 23;
		double Tonight = 0;           // tonight's draw, 0..1 (under ChanceTonight: allowed)
		bool bNoDraw = false;         // GLANCE-PEAK-20261205: an anchor exempt from tonight's draw (the Peak's lights, nights 1-2); the book and the rest hold
	};
	// Pure: whether the glance is given now (Why: the refusal, static text).
	SIGNAL47_API bool Decide(const FIn& In, const FBook& B, const TCHAR*& Why);
	// Pure: only the refusals that pass (asked again when due): the comfort options, driving, menus, the held camera, the lens, the view.
	SIGNAL47_API bool StillFree(const FIn& In, const TCHAR*& Why);

	// ---- the game ----
	// AtScene: the source in scene metres (three-space, as FS47CameraSnap::At). StandS: how long the thing stands there from now.
	// GLANCE-PEAK-20261205: bNoDraw skips tonight's draw (FIn::bNoDraw); OnGiven, when set, is called the moment the glance really starts
	// (the camera moment began and the week's book is used), never when it is refused, dropped or cancelled.
	SIGNAL47_API bool Offer(US47Main* M, const TCHAR* Anchor, const FVector& AtScene, double StandS, bool bClose, bool bNoDraw = false, TFunction<void(US47Main*)> OnGiven = nullptr);
	SIGNAL47_API void Cancel(const TCHAR* Anchor);
	SIGNAL47_API void Step(US47Main* M);
	// The Director's save (nullptr-valid when never used) and its load (Load(nullptr): none used); a pending one dropped on load.
	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& O);

	// Lines "PASS/FAIL forced glance: ..." (the ease and its clamps, the reach, the once-a-week rule, the near-contact rule, refusals).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
