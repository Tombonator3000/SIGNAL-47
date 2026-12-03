#pragma once
#include "CoreMinimal.h"
#include "S47LoudSlots.h"

// NIGHT-BUDGET-20261203 (NattForNatt/PLAN.md item 9: «Poengbudsjett per vesen med tidligste natt, i stedet for et tak på antall»;
// LAERDOM_ANDRE_SPILL.md, Shift at Midnight). The loud slots (S47LoudSlots.h) count acts: one a night in weeks 1-2, two in week 3, three in
// week 4. A slot does not care whether it holds a distant light or a body in the doorway. With s47.night.Budget each act costs points by
// how close it comes, each kind has an earliest night, and each night has a budget that rises over the month; the loud slots' book spends
// it (S47LoudSlots::FNight: bPoints, Budget, Spent).
//
//   Cost        by intensity: a distant light 1, a light over SARO or a glimpse 2, a close craft or a hook of tier 3 3, near contact 4
//               (CostOf: the tropes, the light forms, the dread beats, the Hive catalog's tier for a hook, the cryptids, the flood).
//   Earliest    a kind's earliest night (CostOf.Earliest): never before it, and near contact (cost 4) never before night 5 nor before 22:00
//               (Tom 17 and 22 Nov). Only says no: every module's own gate stays (SARO safer, the cinema refuge, events wait for the
//               player, the craft quota, the ledger's musts). Exempt acts (a must beat, a week case, a big night, the story's nights, the
//               craft's make-up) count their cost and are never refused, as before.
//   Budget      Curve(N): 2 + 8(N-1)/26 on nights 1-27 (2,2,2,2,3,3,3,4,4,4,5,5,5,6,6,6,6,7,7,7,8,8,8,9,9,9,10), the finale 28-29 six,
//               30 three (the departure alone), after the month ten. The rhythm: a calm night (FS47NightRhythm::Quiet) or the night after
//               a big one (a night with its own act: week case, big night, the story's; S47HiveAuthor::PrepareNight) has half, at least
//               one; a night that has its own act, and the finale 28-30, is never made calm by the night before it.
//   Spend       the Hive's plan order is drawn from its seed per night (DrawOrder: the tactic's order, each system moved by a seeded draw
//               of up to three places; the spine last): the expected acts hold their cost near their planned hour in that order, and a
//               live ask is granted while Spent + held + its cost <= Budget. LoudSlots' no-stacking (S47NightTally) is unchanged.
//   Continue    the budget and what was spent are in the loud slots' saved book (the Hive author's "loud").
//   Logged      when a night ends (the next one begins): "S47: night budget N: spent X of Y (kind:cost, ...)"; F10 "Tonight" and the Hive's
//               loud-slots readout show the same line.
// s47.night.Budget 1 (default; needs s47.hive.LoudSlots and the Hive); 0: the slot caps exactly as before (the order the tactic's own).
namespace S47NightBudget
{
 SIGNAL47_API bool On();                 // s47.night.Budget and S47LoudSlots::On()
 SIGNAL47_API void SetForTest(int32 On); // -1 gives the switch back

 inline constexpr int32 OwnCost=3;  // a night's own act (a week case, a big night, the story's, the spine's row)
 inline constexpr int32 NearCost=4; // near contact
 inline constexpr int32 NearNight=5;
 inline constexpr double NearHour=22.;
 inline constexpr float OrderSpread=3.f; // how far the seeded draw may move a system in the tactic's order
 inline constexpr uint32 SaltOrder=0x4e42444fu;

 struct FCost{int32 Points=2;int32 Earliest=1;};
 // An act's cost and earliest night (pure, but a hook reads the Hive catalog's tier and first night).
 SIGNAL47_API FCost CostOf(S47LoudSlots::ESys S,const FString& What);
 SIGNAL47_API bool Near(const FCost& C);
 // Too early: before its earliest night, or near contact before night 5 or (a live ask, NightHour >= 0) before 22:00.
 SIGNAL47_API bool TooEarly(const FCost& C,int32 Night,double NightHour);
 SIGNAL47_API int32 Curve(int32 Night);
 SIGNAL47_API int32 BudgetFor(int32 Night,bool bCalm);
 // The Hive's order tonight: with bOn the tactic's order moved by a seeded draw (the spine last), without it OrderFor exactly.
 SIGNAL47_API void OrderTonight(bool bOn,uint8 Tactic,int32 Seed,int32 Night,S47LoudSlots::ESys* Out);
 // "night budget N: spent X of Y (kind:cost, ...)"
 SIGNAL47_API FString Line(const S47LoudSlots::FNight& N);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
