#pragma once
#include "CoreMinimal.h"

class US47Main;
class UWorld;

// PASS-CURVE-20261203 (Docs/Design/World/NattForNatt/PLAN.md item 6, LAERDOM_ANDRE_SPILL «Lys og lyd på samme kurve», after They Are
// Here: the lamps dim and the sound drops together as the craft passes). One curve per pass, K 0..1, from the craft's horizontal
// distance to the player (0 at FarM, 1 at NearM, smoothstep), rising over AttackS and falling over ReleaseS. The same K drives
//  (a) the exterior lamps within LampReachM of the player (S47LampLift's street heads and wall lamps: SARO's yard heads and wall packs,
//      the highway's and Caliche's heads, the motel lot, the farm's yard lamp, the town's porch and door lamps, the cemetery's lamp; not
//      the barn's bulb, the old house's room, the gas canopy, rooms, headlights or the craft's own lamps) down to about LampFloor of what
//      their owners set, with a slight brownout flicker above FlickerFrom, and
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
	constexpr double LampReachM = 150., LampFloor = .2, FlickerFrom = .7, FlickerDepth = .3;

	// ---------- the pure rules (self-tested) ----------
	SIGNAL47_API double TargetFor(double HorizontalM);                       // 0 at FarM and beyond, 1 at NearM and within, smoothstep between
	SIGNAL47_API double NextK(bool bOn, double K, double Target, double Dt); // up at 1/AttackS a second, down at 1/ReleaseS; off: 0
	SIGNAL47_API double LampScale(double K, double T);                       // 1 at K 0 exactly; 1 - (1 - LampFloor) K, the brownout above FlickerFrom
	SIGNAL47_API double InsectGain(double K);                                // 1 - K
	SIGNAL47_API bool IsCraftSource(const FString& OmenId);
	// A lamp the curve may take: its name, tags and whether it is a room's (S47LampLift::KindOf's street heads and wall lamps, less the
	// farm's barn bulb and house room), within LampReachM of the eye.
	SIGNAL47_API bool IsDrivenLamp(const FString& Name, const TArray<FName>& Tags, bool bInterior);
	// One lamp held: what its owner set (Base) and what the curve wrote (Written). Drive takes a new Base whenever the owner has written
	// since (Current is not what the curve wrote), and returns what to write now; GiveBack returns what to leave it at when let go.
	struct FHeld { float Base = 0.f, Written = 0.f; };
	SIGNAL47_API float Drive(FHeld& H, bool bFirst, float Current, double Scale);
	SIGNAL47_API float GiveBack(const FHeld& H, float Current);

	// ---------- the game ----------
	SIGNAL47_API void Step(US47Main* M, double Dt); // every frame, after the night's sounds (S47Main)
	SIGNAL47_API void Release(US47Main* M);         // everything given back at once (session end, switch 0)
	SIGNAL47_API double CurrentK();                 // the curve now (0 with the switch 0)
	// F10: a made-up craft passing straight over the player (30 m to the side, PassSpeed), so the curve can be seen without a craft night.
	SIGNAL47_API void DevPass(US47Main* M);
	SIGNAL47_API FString DevState();
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
