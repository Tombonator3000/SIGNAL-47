#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// LIGHTS-ONE-20261203 (Tom 3 Dec approved the cuts in scratch-bm/night-20261202/TOTAL-PAKKE.md section 5, 10 to 14, «For mye lys»):
// the lights that overlap are one family, and a night has one act of it at most.
//   - the sky formations on the schedule are week one's background (as before); after it they come only on the Hive's formation nights,
//     laid as its mark (S47SkyVisitors::FormationTonight), and then they are the night's light act;
//   - flyover and response_lights over SARO are one act with two forms: one or the other a night, never both;
//   - farm_lights and town_lights are one act, lights over a place, the place its parameter: never both in a night;
//   - the light at SARO's windows (S47UfoClose, s47.ufo.SaroWindows) once a game, and the night's light act when it comes;
//   - the Story's LineLights do not come (S47SaroNight::StepLights), and its star hole is never noticed, printed or examined
//     (US47Away::StepHole and its hooks). The sky renderer is not touched: the hole's patch in the stars is the Story's only
//     (US47WorldLife::SignalHoleFrom gives none in Freeform) and is left as it was.
// Week one's scheduled formations are background: they never come after another light act of the night (they yield), but they do not
// hold the night either, so the director's lights in week one keep their dice (Tom's cut 10: «bare uke 1 som bakgrunn»).
// The Hive picks which: a light act in tonight's plan (its lure's hook first, then the plan's order) holds the night, and the others
// of the family yield to it, while it can still come: until PickCutoff (02:30), and not after the director has found it refused for a
// reason that holds all night (DropPick: not drawn tonight, the big night's, its cooldown, the player in another area).
// Never refused by the lock: a start forced by F10 or a test, the story's spine visit, the array orbs' flat visit and anything on the
// big night's night (FS47FreeformDirector: as LightsMayCome exempts it). Each of these is noted as the night's act when it comes.
//   s47.lights.NoOverlap 1: as above. 0: as before (every light on its own dice, the formations every night, LineLights, StarHole).
namespace S47LightAct
{
	SIGNAL47_API bool NoOverlap();
	// For a developer fixture that starts and cancels many of the night's events in a row (S47MenuPointerTest's night, chain and
	// planner runs): 0 or 1 overrides the switch for the run, -1 gives it back.
	SIGNAL47_API void SetForTest(int32 On);
	inline constexpr int32 BackgroundNights = 7; // week one: the scheduled formations are the sky's background, as before
	enum class EForm : uint8 { None, OverSaro, OverPlace, Formation, Windows };
	SIGNAL47_API EForm FormOf(const FString& Id); // flyover/response_lights, farm_lights/town_lights, sky_formation, saro_windows
	SIGNAL47_API bool IsLight(const FString& Id);
	SIGNAL47_API const TCHAR* FormName(EForm F);

	// ---- pure ----
	// Whether Id may come on Night: ClaimNight/ClaimId the light act that came first tonight (ClaimNight != Night: none); HivePick the
	// light act tonight's plan picked (empty: none). The same act may come again (a formation's second pass); another never.
	SIGNAL47_API bool MayWith(bool bOn, const FString& Id, int32 Night, int32 ClaimNight, const FString& ClaimId, const FString& HivePick);
	SIGNAL47_API FString PickOf(const TArray<FString>& PlanOrder); // the first light act in the plan's order, empty none
	// A scheduled sky formation: week one always; after it only on a Hive formation night (its mark shown in the lights). bOn false: always.
	SIGNAL47_API bool FormationWith(bool bOn, int32 Night, bool bHiveMarkNight);
	// The light at SARO's windows: once a game (bHadBefore: it came, or was broken off, on an earlier night).
	SIGNAL47_API bool WindowsWith(bool bOn, bool bHadBefore);
	inline constexpr double PickCutoff = 26.5; // night hours (24 and over past midnight): the Hive's pick holds the night until 02:30
	// Whether the Hive's pick still holds the night at NightHour (below 0: not known, it holds) unless it was dropped.
	SIGNAL47_API bool PickHolds(double NightHour, bool bDropped);

	// ---- the game ----
	SIGNAL47_API FString HivePick(int32 Night); // from S47Hive's live plan and its author's hook (empty: no Hive, no plan, none of these)
	SIGNAL47_API bool May(const FString& Id, int32 Night, double NightHour = -1.);
	SIGNAL47_API void DropPick(int32 Night, const FString& Pick); // the pick was refused for good tonight: the others may come
	SIGNAL47_API bool PickDropped(int32 Night);
	SIGNAL47_API void Note(const FString& Id, int32 Night);
	SIGNAL47_API int32 ClaimedNight();
	SIGNAL47_API FString ClaimedId();
	SIGNAL47_API void Load(const S47J::FObj& Saved); // the director's save block "lightAct" (null: fresh)
	SIGNAL47_API S47J::FObj Save();                  // null: nothing to keep
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
