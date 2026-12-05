#pragma once
#include "CoreMinimal.h"

class US47Main;
class UWorld;

// PASS-CURVE-20261203 (Docs/Design/World/NattForNatt/PLAN.md item 6, LAERDOM_ANDRE_SPILL «Lys og lyd på samme kurve», after They Are
// Here: the lamps dim and the sound drops together as the craft passes). One curve per pass, K 0..1, from the craft's horizontal
// distance to the player (0 at FarM, 1 at NearM, smoothstep), rising over AttackS and falling over ReleaseS. The same K drives
//  (a) the exterior lamps near the player (full within TaperFromM, tapering to nothing at TaperToM; S47LampLift's street heads and wall
//      lamps: SARO's yard heads and wall packs, the highway's and Caliche's heads, the motel lot, the farm's yard lamp, the town's porch
//      and door lamps, the cemetery's lamp; not the barn's bulb, the old house's room, the gas canopy, rooms, headlights or the craft's
//      own lamps) down to about LampFloor of what their owners set, with a slight brownout flicker above FlickerFrom. The exterior lamps
//      (AS47Web::UpdateExteriorLighting) and the farm's yard lamp (S47FarmLights) take LampFactor into their own level, so the light, its
//      lens or bowl, its glint and its halo go down together; the few others (IsGenericLamp) have only their light's intensity held from
//      after every actor's tick and given back, and

//  (b) the insects in the night's ambience (FS47Ambience::SetInsects: the crickets' bed and the single crickets, not the wind) down to
//      silence; the farm's own one-off cricket (FS47FarmNight) is not picked while a pass is on,
// and both come back together. Only the real crafts the omen carries (IsCraftSource): the weekly pass ("ufo:craft"), the Director's close
// pass over the station ("director:close_pass"), the highway's craft ("highway") and the craft over the dying truck ("ufo:car"); nothing
// the dread or a script posts, no far lights, no landing. Each lamp is given back exactly what its owner last set when the pass is over,
// it leaves the reach, the switch goes to 0 or the session ends. The star sky and the global fog are never touched. One log line per pass
// ("S47: pass curve <id> ... peak K"). s47.night.PassCurve 0: exactly as before (nothing read, nothing written).
namespace S47PassCurve
{
	SIGNAL47_API bool On(); // s47.night.PassCurve

	constexpr double FarM = 400., NearM = 60., AttackS = 1., ReleaseS = 3.;
	constexpr double LampReachM = 150., TaperFromM = 120., TaperToM = 180., LampFloor = .2, FlickerFrom = .7, FlickerDepth = .3;
	constexpr double MinChange = .005; // a held light is written only when it moves more than this share (always while it flickers, and to give it back)

	// ---------- the pure rules (self-tested) ----------
	SIGNAL47_API double TargetFor(double HorizontalM);                       // 0 at FarM and beyond, 1 at NearM and within, smoothstep between
	SIGNAL47_API double NextK(bool bOn, double K, double Target, double Dt); // up at 1/AttackS a second, down at 1/ReleaseS; off: 0
	SIGNAL47_API double LampScale(double K, double T, double Floor = LampFloor); // 1 at K 0 exactly; 1 - (1 - Floor) K, the brownout above FlickerFrom (never under Floor * (1 - FlickerDepth))
	// PASS-FLOOR-20261204 (Tom: effects theatrical enough to notice): the floor the lamps go down to. s47.near.PassFloor (0.06; 0.2 the old
	// floor), clamped to MinFloor..1, while s47.near.LampsCrickets is on; LampFloor (0.2) exactly with it 0. Above 0, so a lamp keeps its light.
	constexpr double MinFloor = .02;
	SIGNAL47_API double FloorFor(bool bLampsCrickets, double Wanted); // pure
	SIGNAL47_API double Floor();
	// PASS-INSIDE-20261205 (N-44, s47.saro.PassInside): with the player inside SARO's building a real pass dims the station's own lamps on the same
	// K: the room's tubes, desk lamps, CRT light, the lab's and annex's floods and the screens' glass, down to InsideFloor at the peak with the
	// brownout's flicker (calm-flash settings: none). Dimmed only (FS47SaroPower::Dim): never cut, never while a real power cut owns the lights
	// (s47.dread.LightsFail's and the big night's cut). Given back exactly (FS47SaroPower::Undim) when the pass is over, the player steps out, the
	// switch goes to 0, a game is continued or a cut comes first. The global fog and the star sky are never touched.
	// Only a real craft's pass (S47OneNear::Pass(), the craft sources), never Gear nearness. Its brownout dips at most 2.5 a second (S47SkyFlicker's
	// rule: never more than three flashes in any second), none with calm flashes.
	constexpr double InsideFloor = .35, InsideFlickerHz = 2.5;
	SIGNAL47_API bool InsideOn(); // s47.saro.PassInside
	SIGNAL47_API double InsideScale(double K, bool bInside, bool bOut, double T, bool bCalm = false); // pure: 1 at K 0, outside, and while a cut holds the lights
	SIGNAL47_API double InsectGain(double K);                                // 1 - K
	SIGNAL47_API bool IsCraftSource(const FString& OmenId);
	// A lamp's share of the curve at DistM from the eye: Scale within TaperFromM, 1 at TaperToM and beyond, smoothstep between.
	SIGNAL47_API double FactorAt(double Scale, double DistM);
	// A lamp the curve may take: its name, tags and whether it is a room's (S47LampLift::KindOf's street heads and wall lamps, less the
	// farm's barn bulb and house room).
	SIGNAL47_API bool IsDrivenLamp(const FString& Name, const TArray<FName>& Tags, bool bInterior);
	// Its owner reads LampFactor itself (S47Exterior_*, the farm's yard lamp): never held from outside.
	SIGNAL47_API bool IsOwnerDriven(const FString& Name);
	// Driven and not owner-driven (the cemetery's lamp, the trailer court's, the town's porch and door lamps): held from outside. A cheap
	// name and tag look first, S47LampLift::KindOf only for those.
	SIGNAL47_API bool IsGenericLamp(const FString& Name, const TArray<FName>& Tags, bool bInterior);
	// One lamp held: what its owner set (Base) and what is on the light now as the curve left it (Written). Drive takes a new Base
	// whenever the owner has written since (Current is not Written), and returns what the light should be at now: Base * Factor when
	// that moves it more than MinChange of Base (or bFlicker, or Factor 1: Base exactly), else Current as it is. GiveBack returns what
	// to leave it at when let go.
	struct FHeld { float Base = 0.f, Written = 0.f; };
	SIGNAL47_API float Drive(FHeld& H, bool bFirst, float Current, double Factor, bool bFlicker);
	SIGNAL47_API float GiveBack(const FHeld& H, float Current);
	// For the lamps' owners: the factor on a lamp at LampUE (Unreal) this frame; exactly 1 with the switch 0, with no pass on, or when the
	// curve's step has not run this frame or the last (a pause, a menu, the session gone).
	SIGNAL47_API float LampFactor(const FVector& LampUE);
	// FARM-PASS-LAMPS-20261204 (s47.near.LampsCrickets, PLAN item 6 «the farm lamps dim when the craft passes»): the same factor for the
	// farm's own lamps, each owner writing its own light (one owner per light per frame): the barn's bulb and the old house's lamp
	// (S47FarmLights) and the pole lamps at the turn-off, the trafo and the sign (S47FarmNight). Exactly 1 with s47.near.LampsCrickets 0
	// (as before: the curve left them alone). Each lamp it takes below 1 is counted in the pass's line.
	SIGNAL47_API float FarmLampFactor(const FVector& LampUE);

	// ---------- the game ----------
	SIGNAL47_API void Step(US47Main* M, double Dt); // every frame, after the night's sounds (S47Main)
	SIGNAL47_API void Release(US47Main* M);         // everything given back at once (session end, switch 0)
	SIGNAL47_API double CurrentK();                 // the curve now (0 with the switch 0)
	// F10: a made-up craft passing straight over the player (30 m to the side, PassSpeed), so the curve can be seen without a craft night.
	SIGNAL47_API void DevPass(US47Main* M);
	SIGNAL47_API FString DevState();
	// N-47 (s47.perf.ActStart): the lamp list kept for a world and area may stand in for the scan on a pass's first frame (pure): same world and area, and the area's one extra scan already taken
	SIGNAL47_API bool CacheUsable(bool bSameWorld, bool bSameArea, bool bRefreshedOnce);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
