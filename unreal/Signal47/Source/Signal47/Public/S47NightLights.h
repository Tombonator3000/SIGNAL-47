#pragma once
#include "CoreMinimal.h"

// LIGHT-ROOMS-20261203 (light and shadow audit 2 Dec, items 3, 4, 5, 7 and 10; scratch-bm/night-20261202/light-shadow.md): light and
// shadow carry the night's fear. Five switches, each 1 by default and 0 = exactly as before:
//
//   s47.look.NightPools     indoors at night the ceiling lights make pools under their fittings and leave the corners and doorways dark:
//                           a shorter reach, a tighter barn door and less Lumen bounce, eased in with the dusk (AS47Web::UpdateNativeLighting,
//                           UpdateFixtureLighting, SyncFloodLights). Desk lamps and screens are left as they are: papers, the notebook and
//                           the screens stay readable. The east wing's own LabMood (s47.eastwing.LabMood, off) is not reused: it is the lab's
//                           beam-in-haze look and goes through the fog; the lab's lights keep their bounce here so the two never fight.
//   s47.look.TiredTubes     one fluorescent tube in each room is tired: now and then it stutters (one to three dips, never faster than three
//                           a second), sometimes sags, and strikes slowly after a switch-on; more often as something comes near (FS47Omen).
//                           Its room's ballast hum swells while it stutters (FS47RoomLights). With Settings / Flashing images: SLOW FADES
//                           (US47Flow::bCalmFlash) it never blinks: a slow sag and a slow strike instead.
//   s47.look.DoorLeak       a line of light under a shut door when the room behind it is lit (a thin glowing strip at the threshold and a
//                           small rect light fanned over the floor on the player's side), up to six doors within 12 m of the eye; the line
//                           breaks when something stands or passes on the other side (FS47Omen's sources: a visit, a door tried, a body).
//   s47.alien.ShadowFirst   a pale body moving toward the player out of their view casts its shadow a step ahead of itself (a shadow-only
//                           twin on the body's own pose, FS47PaleBody), so the shadow comes round the corner first.
//   s47.lamps.ApproachDie   a rare beat of the dread ledger (S47Dread30 row "LampsDie"): the yard's lamps go out one by one toward the
//                           player, the farthest first, then nothing for half a minute, then they strike again, slowly, as they were.
//                           Never at the gas station (only SARO's site lamps and the field station's), never on a barred night.
namespace S47NightLights
{
	SIGNAL47_API bool PoolsOn();
	SIGNAL47_API bool TiredOn();
	SIGNAL47_API bool DoorLeakOn();
	SIGNAL47_API bool ShadowFirstOn();
	SIGNAL47_API bool LampsDieOn();

	// ---------- NightPools (pure) ----------
	// How much night it is for the pools, 0 by day to 1 from dusk (SkyDawn is the world's 0 night .. 1 day); 0 with the switch off.
	SIGNAL47_API float PoolNight(float SkyDawn, bool bOn);
	// Multipliers at that much night: on the Lumen bounce of ceiling and indoor pool lights, on their reach; the barn door's angle.
	constexpr float BounceAtNight = .48f;  // 0.52 -> 0.25 at night (the audit's figure)
	constexpr float ReachAtNight = .7f;    // a 6 m tube reaches 4.2 m, a 7 m indoor pool 4.9 m
	constexpr float BarnAtNight = 50.f;    // degrees (70 by day)
	SIGNAL47_API float PoolBounce(float Night);
	SIGNAL47_API float PoolReach(float Night);
	SIGNAL47_API float PoolBarn(float Base, float Night);

	// ---------- TiredTubes (pure but for the state it carries) ----------
	// Level (0..1, of the tube's output) of a tired tube's stutter T seconds into its life, for a seed and how near danger is (0..1).
	// Dips are at least MinDipGap apart: never more than three a second. With bCalm: no dip, only a slow sag (at most 40 % down over
	// half a second and back).
	constexpr double SlotSecs = 1.2, MinDipGap = .34;
	SIGNAL47_API float StutterLevel(double T, uint32 Seed, double Danger, bool bCalm);
	// A tired tube's strike T seconds after it was switched on (1 when done). Len: how long it takes for this seed and danger.
	SIGNAL47_API double IgniteSecs(uint32 Seed, double Danger);
	SIGNAL47_API float IgniteLevel(double T, uint32 Seed, double Danger, bool bCalm);
	// HORROR-CRIT3-20261203 (s47.lamps.TubesLie, default 1; horror critique 3 change 6): the tubes are no meter. The "danger" a tired tube
	// stutters with is its own spell, not FS47Omen: in LieWindow-second windows (per tube), about one in four a bad spell (0.65 to 1, eased in
	// and out), otherwise 0; so it stutters hard when nothing is there and may stand still when something is. 0: FS47Omen, as before.
	SIGNAL47_API bool TubesLieOn();
	constexpr double LieWindow = 40.0;
	SIGNAL47_API double LieDanger(double T, uint32 Seed);
	// What a tube's stutter is fed: Real (FS47Omen) as before, or its own spell with bLie (Real never read).
	SIGNAL47_API double TubeDanger(bool bLie, double T, uint32 Seed, double Real);
	struct SIGNAL47_API FTiredTube
	{
		// RawK: the tube's target level before the ordinary strike/die-off; ShownK: after it (FS47TubeFlicker). Returns the level shown.
		float Apply(double Now, float RawK, float ShownK, uint32 Seed, double Danger, bool bCalm);
		float Buzz = 0.f; // 0..1: how hard the ballast buzzes this frame (the hum reads it)
	private:
		bool bInit = false, bOn = false;
		double Changed = 0, IgniteAt = -100.0;
	};
	// The hum of a room (FS47RoomLights' "control", "corridor", "records") swells while its tired tube stutters.
	SIGNAL47_API void NoteBuzz(const TCHAR* Room, float Buzz, double Now);
	SIGNAL47_API float RoomBuzz(const FString& Room, double Now);

	// ---------- DoorLeak (pure) ----------
	// How bright the strip is from how lit the far side and the near side are (each 0..1).
	SIGNAL47_API float LeakLevel(float LitFar, float LitNear);
	// What is left of the line with something DistM metres from the door's far side (1: nothing near), T seconds of world time (the legs
	// passing make it waver).
	constexpr double BreakReach = 1.8;
	// With calm flashes (bCalm) no waver: a slow dim by the distance alone.
	SIGNAL47_API float LeakBreak(double DistM, double T, bool bCalm = false);
	constexpr int32 MaxDoors = 6;
	constexpr double DoorNear = 12.0; // metres from the eye

	// ---------- ShadowFirst (pure) ----------
	// How far ahead of the body its shadow twin stands (metres along its way): Speed m/s, Toward the player (cos of the way against the
	// line to the player), InView 0 (well out of view) .. 1 (in the middle of it).
	constexpr double LeadMetres = .75;
	SIGNAL47_API double LeadFor(double Speed, double Toward, double InView, double DistM);
	// 0..1 from the cosine between the camera's forward and the line to the body.
	SIGNAL47_API double InViewWeight(double Cos);

	// ---------- LampsDie (pure) ----------
	constexpr int32 MinLamps = 3;
	constexpr double LampReach = 80.0, NearestWithin = 25.0, SettleSecs = 15.0;
	struct FLampsPlan
	{
		int32 Count = 0;
		double Gap = 1.2;     // seconds between one lamp and the next going out
		double Hold = 30.0;   // seconds of nothing after the last
		double BackGap = 1.6; // seconds between their strikes on the way back
		int32 Variant = 0;    // 0 all of them come back nearest first; 1 the nearest comes back alone first, the rest after a pause
	};
	SIGNAL47_API FLampsPlan PlanFor(int32 Count, int32 Seed, int32 Night, int32 Variant);
	// The level of the Rank-th lamp (0: the farthest, goes first) T seconds into the beat; 1 before and after.
	SIGNAL47_API float LampLevel(const FLampsPlan& P, int32 Rank, double T, bool bCalm);
	SIGNAL47_API double LampsSecs(const FLampsPlan& P);
	// When the last lamp is out (the beat has happened).
	SIGNAL47_API double LampsOutAt(const FLampsPlan& P);
	// The beat's own gates (with the ledger off they alone decide; with it on, AND the ledger): Freeform night from MinNight, 22:00 to
	// 05:00, not a barred night (S47Dread30::FLedger::NightBarred), not had tonight, not a night the lights failed toward the player
	// (s47.dread.LightsFail: bLightsTonight); with the ledger off a seed-drawn one night in six.
	constexpr int32 MinNight = 12;
	constexpr double AskEvery = 1.0; // seconds between asks of the ledger while waiting in the yard
	SIGNAL47_API bool OwnGate(int32 Seed, int32 Night, double Hour, int32 TakenOn, int32 LastNight, bool bLedger, bool bLightsTonight = false);

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
