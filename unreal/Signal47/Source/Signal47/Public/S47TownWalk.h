#pragma once

#include "CoreMinimal.h"
#include "S47TownMap.h"
#include "S47TownWalls.h"

class AS47Web;

// PCG-CALICHE-20261123, the walk tool (Docs/Design/World/PCG_Caliche/PLAN.md, "Gangdata, skjul og dører følger geometrien").
// The last of the five town tools (S47TownMap::Walk). Registered once at that stage; it runs only when the map lane runs a place, so
// nothing here happens with s47.townmap.Enable 0 (the town as in 0.9.193).
//
//   1. hides      the map's "hides" of each building become plan hides (kind "map"), and three kinds are added by themselves: behind wall
//                 corners (wall_corner), under stairs that rise high enough (under_stair), beside gates inside the wall (gate).
//   2. gather     the zones, colliders, floors of ALL tools of the place go into the walk area of the place (Map.Area, "road" by default):
//                 AS47Web::ZonesMutable/CollidersMutable and AS47Props::AddFloor (tag "tm:<place>"). Ids are the plan's ("tm:<place>:<element>:<n>").
//                 Running again for the same place first takes out what an earlier run laid (anything with that id prefix, the tag's
//                 floors), so a regenerate leaves nothing twice. The player is never moved.
//   3. check      the building rule (unreal/AGENTS.md, modelled on S47TownRemodelPlan.cpp 445-470) over the whole map. Each broken rule is
//                 a Plan.Fail with the element id (it logs "S47 TOWNMAP FAIL: <place> <id> walk/<rule>: <why>"); the place still goes on.
//
// The rules (names are stable, F10 "Check place (M4)" lists PASS or FAIL for each):
//   ids        every walk box and floor has an id "tm:<place>:..." that is unique, and finite numbers
//   tools      the tools before the walk tool reported nothing (Plan.Fails)
//   escapes    every building without a remodel contract has at least two exterior doors (style "min_exits", default 2) at different places
//   door_width every door is at least S47TownMap::MIN_DOOR_W wide, and has an outward direction
//   door_reach every exterior door of a building has a ground link (Plan.Links with Via = the door), or else its outside is within
//              S47TownMap::DOOR_REACH of a road's edge, or in a lot or a terrace
//   door_clear nothing of another element stands in front of an exterior door (0.7 m out)
//   lit        every building without a contract has a light: its style's "lit" (default 1) is a lamp at the door, so it needs an exterior door
//   hides      every building has a hide of its own or one within 25 m
//   wall_exit  a closed wall has an opening; every wall opening has its walk door or gap
//   connected  every lot, terrace and building is on the walk graph from the roads (links, stairs, lots on their road, doors on their front)
//
//   4. lamps      (PCG-LOOK-20261123) with a web: PlanLamps, their fixtures drawn (S47TownKit owner "lamps") and their lights made
//                 (S47TownKit::MakeLamps: warm, dim, no shadows, at most s47.townmap.LampBudget point lights, lit by the clock).
namespace S47TownWalk
{
	struct FRuleResult
	{
		FString Rule;
		int32 Checked = 0;
		TArray<FString> Ids, Whys;      // one pair per broken element
		bool Ok() const { return Whys.IsEmpty(); }
	};

	/** The ids' prefix of a place: "tm:<place>:". */
	SIGNAL47_API FString Prefix(const FString& Place);
	/** Step 1: map hides and the three automatic kinds into Plan.Hides (replaces what an earlier call added). Returns the number of hides. */
	SIGNAL47_API int32 AddHides(FS47TownPlan& Plan);
	/** Step 2: the plan's zones, colliders and floors into the walk area. A null Web only counts (nothing is laid). Returns the number of boxes laid. */
	SIGNAL47_API int32 Gather(const FS47TownPlan& Plan, AS47Web* Web);
	/** What Gather laid for a place taken out again (the id prefix in the area's lists, the tag's floors). Returns the number of rects removed. */
	SIGNAL47_API int32 Remove(AS47Web* Web, const FString& Place, const FString& Area);
	/** Step 3: the rules over the plan, in the fixed order above. Pure: changes nothing, logs nothing. */
	SIGNAL47_API TArray<FRuleResult> Check(const FS47TownPlan& Plan);
	/** The tool: hides, gather, check; each broken rule a Plan.Fail. False when any rule failed. Registered at S47TownMap::Walk as "walk". */
	SIGNAL47_API bool Run(FS47TownPlan& Plan, AS47Web* Web);
	/** A door shut or open: the plan door's collider is switched (an always-open gap has none). False: no such door, or no walk area. */
	SIGNAL47_API bool SetDoorOpen(const FS47TownPlan& Plan, AS47Web* Web, const FString& DoorId, bool bOpen);

	/** PCG-LOOK-20261123, the "lit" rule made real: the place's lamps, in this order of need: a porch lamp over each building's front
	 *  door (its style's "lit" 0: none), a post lamp at each stair end on a terrace or lot (the plaza and the benches), one beside each
	 *  gate in a solid wall, then a smaller lamp over each back door. A lamp within 4.5 m of an earlier one is left out (one pool, not
	 *  two). The first Budget have a point light; the others only their bulb's glow. Their fixtures (a housing and a bulb, a post) go
	 *  into Draw (may be null). Pure: the walk tool makes them (S47TownKit::MakeLamps) when it has a web. */
	SIGNAL47_API TArray<S47TownKit::FKitLamp> PlanLamps(const FS47TownPlan& Plan, int32 Budget, S47TownKit::FKitDraw* Draw);

	/** Self-tests (pure, no engine objects: rules, hides, gather with no web, a feature-off run). Lines "PASS/FAIL TOWNWALK: ...". Console s47.townmap.WalkTest. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
