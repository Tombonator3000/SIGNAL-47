#pragma once
#include "CoreMinimal.h"

// SCEN-JN-EARLY-20261122 (Tom 22 November: «Er det greit å flette inn Romvesenscenariene J–N tidligere? Fra uke to feks»). The five Tripo
// figures' scenarios (ALIEN_SCENARIOS_20261121 part 4) woven into the month as well as after it, on the seed's few nights of one week each:
//   week two   (nights 8 to 14)   M the red light on the ridge (FS47RedHill) and J the grade (FS47Grade: the held legs its dangerous meeting)
//   week three (nights 15 to 21)  K the pump at the water (FS47Pump), never on the water tank's nights (F, FS47MissionTank, at the tank)
//   week four  (nights 22 to 30)  L the siege at Baca (FS47Siege) and N the haul road (FS47Haulroad), when two dangerous meetings a night may be
// After night 30 each runs on its own nights as it did before (FirstNight to LastNight, its own draw). Within its week the order is the
// seed's (Tom: shuffled within the week's danger level, as A to I are): each has EarlyMin to EarlyMax of the week's nights, never two of J to N
// on one night, and never a night when one of A to I is on (by its own pure draw: its nights, its open mission window, its place for the
// seed) at the same place or within ClashM of it (the stock tank and the salt lick's trough are the same water). The dangers stay what the
// weeks allow (one dangerous meeting a night before 22, near contact rare before 22:00, nothing near before night 5: the scenarios' own
// hours are from 22:00 and their meetings ask the night's count and the tiers as before), and none of J to N takes anybody before night
// TakeFromNight, whatever FS47Taken::Gate would allow. s47.scen.EarlyJN (1): 0 exactly the windows before (nights 31 and on only).
// Pure: no world. The plan is the seed's and is built once a seed (allocation then only); every question after it is a bit test.
enum class ES47Jn : uint8 { Grade, Pump, Siege, RedHill, Haulroad, Num };

namespace S47EarlyJN
{
 inline constexpr int32 TakeFromNight=22;  // no taking by any of J to N before this night (FS47Taken::Gate or not)
 inline constexpr int32 EarlyMin=2,EarlyMax=3; // how many of its week's nights each has (the seed's), fewer only where the others hold them
 inline constexpr int32 ChainNights=4;      // the Alderete chain's missions (Esperanza, Saucer Rock) hold their places this many nights from their own first night
 inline constexpr double ClashM=350;       // two places this near (road metres, as planned in FS47EventPlaces) are one place to the rule
 // CRYPTID-QUIET-20261203 (s47.cryptid.Arc 1, S47Cryptid.h): the grade's week is week three (night 21 first); the plan (EarlyMask) keeps one
 // night each for Red Hill (10 first) and the grade, and none in the month for the pump, the siege and the haul road. 0: as before.
 SIGNAL47_API bool ArcOn();
 inline constexpr int32 ArcRedHill=10,ArcGrade=21,ArcGradeFrom=15;
 inline int32 WeekFrom(ES47Jn S){return S==ES47Jn::Grade&&ArcOn()?ArcGradeFrom:S==ES47Jn::Grade||S==ES47Jn::RedHill?8:S==ES47Jn::Pump?15:22;}
 inline int32 WeekTo(ES47Jn S){return S==ES47Jn::Grade&&ArcOn()?ArcGrade:S==ES47Jn::Grade||S==ES47Jn::RedHill?14:S==ES47Jn::Pump?21:30;}
 inline bool InWeek(ES47Jn S,int32 Night){return Night>=WeekFrom(S)&&Night<=WeekTo(S);}
 SIGNAL47_API bool Early(); // s47.scen.EarlyJN
 SIGNAL47_API bool Chain(); // s47.scen.EarlyJNChain
 // HORROR-MORE-20261130 (s47.horror.JnAvoidBig 1): never on a fixed big night (BigNight: 13, 16, 25), while s47.story.BigNightFixed is 1;
 // their nights from the rest of the week. EarlyMaskWith: the plan for that answer, built fresh (self-test).
 SIGNAL47_API bool AvoidBig();
 SIGNAL47_API bool BigNight(int32 Night);
 SIGNAL47_API uint32 EarlyMaskWith(ES47Jn S,int32 Seed,bool bAvoidBig);
 inline bool EarlyOpen(ES47Jn S,int32 Night){return InWeek(S,Night)&&Early();}
 inline bool MayTake(int32 Night){return Night>=TakeFromNight;}
 // Its own nights in its early week (the seed's, whatever the cvar: the callers ask Early() or pass it), as a mask (bit 0 = WeekFrom),
 // and the first of them (0: none this game).
 SIGNAL47_API bool EarlyNight(ES47Jn S,int32 Seed,int32 Night);
 // LOUD-SLOTS-20261203 (s47.hive.LoudSlots): the Hive's night budget had no slot left for its early night: it gives that one night up
 // (EarlyNight false for it from now, this game's seed only; its other nights stay). Only with s47.cryptid.Arc 1: without it the early
 // nights are the owner's (22 Nov) and never yield. Saved in the Hive author's block. ClearYields: a new session.
 SIGNAL47_API void Yield(ES47Jn S,int32 Seed,int32 Night);
 SIGNAL47_API void ClearYields();
 SIGNAL47_API TArray<int32> YieldsOf(int32 Seed); // scenario*100+night, for the Hive author's save (review B: a Continue keeps them)
 SIGNAL47_API uint32 EarlyMask(ES47Jn S,int32 Seed);
 SIGNAL47_API int32 FirstEarly(ES47Jn S,int32 Seed);
 // The first night it can be on at all (the dossier's pacing): its week's first with the cvar, else its own first after the month.
 inline int32 FirstOpen(ES47Jn S,int32 LateFirst,bool bEarly){return bEarly&&(S==ES47Jn::Grade||S==ES47Jn::RedHill||!ArcOn())?WeekFrom(S):LateFirst;} // (the Arc: K, L and N after the month)
 inline int32 FirstOpen(ES47Jn S,int32 LateFirst){return FirstOpen(S,LateFirst,Early());}
 // The rule itself: which of A to I is on this night at Place or near it (its letter), nullptr for none. And the nearness it uses.
 // D1, 22 Nov: and which of the Alderete chain's missions (Esperanza "Esp", Saucer Rock "Rock") holds a place within ClashM of Place
 // that night: their opening depends on the player's reports, so the pure rule holds their places from their own first night (Esperanza's
 // seed draw OpenNight, Rock's FirstNight 9) for ChainNights nights, as long as s47.scen.EarlyJNChain is on. A to I come first.
 SIGNAL47_API const TCHAR* Clash(int32 Seed,int32 Night,const FString& Place);
 SIGNAL47_API const TCHAR* ChainClash(int32 Seed,int32 Night,const FString& Place);
 SIGNAL47_API bool Near(const FString& A,const FString& B);
 // Its place for the seed (its own PlaceFor), and its letter.
 SIGNAL47_API FString PlaceOf(ES47Jn S,int32 Seed);
 SIGNAL47_API const TCHAR* Letter(ES47Jn S);
 // The seed's plan in one line ("J 9 12, M 8 11 13, K 16 19, L 24 27, N 22 25 29"), for the log and the self-test.
 SIGNAL47_API FString Plan(int32 Seed);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
