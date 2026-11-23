#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class AS47Web;
class FS47TownPlan;

// PCG-CALICHE-20261123 (Docs/Design/World/PCG_Caliche/PLAN.md), the stairs tool (stage S47TownMap::Stairs, after lots and terraces).
// Each map "stairs" entry runs from From to To; each end stands on what its from_on / to_on names: a road (its height at the nearest
// point of its centreline), a lot or a terrace (its LevelY), or the ground when empty. Between the two heights: risers of at most
// 18 cm (S47TownMap::STEP_RISE), a landing after every 12th (STEPS_PER_FLIGHT), both sides railed when it rises half a metre or more.
// A flight steeper than 40 degrees (MAX_STAIR_DEG) is a loud "S47 TOWNMAP FAIL: <place> <id> ..." (FS47TownPlan::Fail) and the tool
// returns false; it is still laid where it can be, so the mistake is seen and walked, and fixed in the map.
// Walk data: the flights as sloped floors and the landings flat (FS47PlanFloor, and AS47Props::AddFloor in world terms, tag
// "tm:<place>:stairs"); a stair not square to x or z is cut into small cells, each sloped along its main axis. Its rails are colliders
// in short pieces along each side, one zone round it, a hide beside it where it stands high over the ground, a link from end to end.
// Drawn: solid steps and landings down to the ground, posts and sloped handrails, as instances of the engine cube. Nothing with
// s47.townmap.Enable 0 (BuildPlace never runs a tool then); nothing in any save.
namespace S47TownStairs
{
	/** A stair's numbers. Heights relative to its low end; T runs from the low end, metres along the stair. */
	struct FSolve
	{
		double Rise = 0, Run = 0, Width = 1.4;
		int32 Risers = 0;            // 0: under 9 cm of rise, a sloped walk with no steps
		double Riser = 0;            // Rise / Risers, never over STEP_RISE
		int32 Landings = 0;          // (Risers - 1) / STEPS_PER_FLIGHT
		double LandingLen = 0;       // max(1.2, Width)
		double Going = 0;            // tread depth: (Run - Landings * LandingLen) / Risers
		double PitchDeg = 0;         // atan(Riser / Going) (of the whole walk with no steps)
		bool bOk = false;
		FString Why;                 // why not, empty when bOk
		/** Risers in flight K (0-based): 12 each, the last the rest. */
		int32 FlightRisers(int32 K) const;
		int32 Flights() const { return Risers > 0 ? Landings + 1 : 1; }
	};

	/** The maths alone (pure): a stair from a point at YFrom to a point at YTo, Run metres apart on the ground plan. */
	SIGNAL47_API FSolve Solve(double YFrom, double YTo, double Run, double Width);
	/** The walking height over the low end at T (clamped): each flight one even slope, each landing flat. */
	SIGNAL47_API double HeightAt(const FSolve& S, double T);
	/** Where the flights and landings meet, from 0 to Run (both ends included). */
	SIGNAL47_API void Breaks(const FSolve& S, TArray<double>& Out);

	/** The height an end stands at: On a road, a lot or a terrace (else the ground); bKnown false when On names none of them. */
	SIGNAL47_API double EndY(const FS47TownPlan& Plan, const FString& On, const FVector2D& At, bool& bKnown);

	/** One walking floor of a ramp: an axis-aligned box sloped along x (bAxisZ false) or z, Y0 at the box's low end of that axis. */
	struct FCell { FBox2D Box = FBox2D(ForceInit); double Y0 = 0, Y1 = 0; bool bAxisZ = false; };
	/** A walkway Width wide and Length long from Low along Dir (unit), its height Height(T) (T 0 at Low), as floors. Square to x or z:
	 *  one cell for each piece between the Breaks (sorted T values, ends included). Turned: cells of at most 0.5 m along its main axis
	 *  and 0.3 m across it, each sloped along the main axis, the heights taken on the walkway's centre line. */
	SIGNAL47_API void RampCells(const FVector2D& Low, const FVector2D& Dir, double Width, double Length, TFunctionRef<double(double)> Height, const TArray<double>& BreakTs, TArray<FCell>& Out);
	/** What AS47Props::FloorAt answers on one cell at (X, Z) (the self-tests check the cells against the profile with it). */
	SIGNAL47_API double CellY(const FCell& C, double X, double Z);

	/** The tool (registered at S47TownMap::Stairs). Web null: walk data only (self-tests). */
	SIGNAL47_API bool Run(FS47TownPlan& Plan, AS47Web* Web);
	/** The stair maths and the ramp cells: lines "PASS townmap stairs: ..." / "FAIL townmap stairs: ...". Pure; no map, no meshes. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
