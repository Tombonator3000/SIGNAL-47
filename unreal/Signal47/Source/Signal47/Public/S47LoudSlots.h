#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// LOUD-SLOTS-20261203 (horror critique 3, change 10, scratch-bm/night-20261202/horror-critique3.md: «Ett felles natt-tak»): one shared
// budget a night for everything the player can see or hear that is loud. Each module kept its own cap (the ledger's, the light act's,
// the weekly craft's, the tropes', the cryptids' nights), and nothing counted across them: a night of weeks 3-4 could have the lure's act,
// a pacer, the dog wave, the landing, a ledger beat, the light act and the craft at once. When everything happens nothing is frightening.
//
//   Slots(Night)  week 1: 1, week 2: 1, week 3: 2, week 4 (22-27): 3; the finale as TOTAL-PAKKE.md part 3 has it: 28 and 29 two
//                 (the story's own night counts one: one more for the Hive), 30 one (only the story's departure). After the month 3.
//   Who claims    the dread ledger's beats (S47Dread30 Want), the tropes' event starts (S47UfoTropes), the light act (S47LightAct), the
//                 weekly close craft and the window flood (S47UfoClose), a cryptid's early night (S47EarlyJN, asked when the Hive plans),
//                 the lure's hook act (S47HiveAuthor) and the big glimpse: the tall one at the PC screen (S47ScreenTall).
//                 Quiet things never claim: ambience, the mark's small channels, the Omen, the small figures far off, week one's
//                 background formations. NIGHT-TALLY-20261203 (s47.night.OneTally, S47NightTally.h): also the night spine's rows and
//                 loud beats (ESys::Spine, exempt) and the cryptid scenes while they are out (ESys::Cryptid, exempt; an early night of
//                 J to N by its letter, the Hive author's own claim), and one counter of loud acts in progress refuses a live ask while
//                 another is on (S47NightTally::Stacks, from May; exempt asks pass).
//   Exempt        a ledger beat the week must still land, a week case's night, a big night and the owner's fixed story nights (25, 27,
//                 28-30), the weekly craft on its make-up night (the week owes as many crafts as it has nights left). They count, and
//                 they are never refused. Such a night begins with its own act counted (the night's own).
//   Order         after the exempt, the Hive's plan order: tonight's tactic orders the systems (S47LoudSlots::OrderFor), and a system the
//                 plan expects tonight (Expect: the hook, the craft, the trope, the ledger's list) holds its slot against those after it
//                 only within HoldWindow of its planned hour (45 game minutes either side), and not once it came or was let go (Release:
//                 dropped, refused, the lure ignored, the player indoors at the craft's hour).
//   May / Took    (review of 2aaa3c118) a gate asks May (nothing spent); the slot is spent by Took only when the act really starts or
//                 shows. Nothing is spent on an act that does not happen.
//   Cryptids      S47EarlyJN's early nights are the owner's (22 Nov): with s47.cryptid.Arc 0 they count as exempt fixed acts and never
//                 yield. With Arc 1 the night's cryptid asks as the others do; refused it yields (S47EarlyJN::Yield), granted and the
//                 player never near it by 03:30, its slot is given back (Untake).
//   Continue      the night's state is saved in the Hive author's book ("loud"): a Continue never resets the budget.
//   Refused       an act the system can bring another night of the week comes then (the craft's quota is owed still, the window flood is
//                 once a game, a ledger beat's week goes on, a trope is asked again later tonight once the holds lapse); else it is dropped
//                 (the hook falls back to the plan's own act; a cryptid's early night is given up: S47EarlyJN::Yield).
//   Gates         nothing here opens anything: Tom's 22:00 and night-5 rule for near contact, the weekly rise and every module's own caps
//                 stay as they were; this only says no.
// Logged: one line a claim and one a refusal (S47: loud slots: ...); F10 "Hive: loud slots tonight" reads Readout().
//   s47.hive.LoudSlots 1 (default) as above; 0: as before (every claim granted, nothing counted).
namespace S47LoudSlots
{
 // NIGHT-TALLY-20261203 (S47NightTally.h, s47.night.OneTally): Spine, the night spine's rows and loud beats, always exempt (the night's
 // fixed act). Added last: the saved book's arrays ("rank", "expect") of an older save have eight entries and load as they were.
 enum class ESys : uint8 { Dread, Trope, Light, Craft, Flood, Cryptid, Hook, Glimpse, Spine, Count };
 SIGNAL47_API const TCHAR* SysName(ESys S);
 inline constexpr int32 SysN=int32(ESys::Count);
 inline constexpr double HoldWindow=.75; // hours either side of an expected act's planned hour in which its hold counts
 inline constexpr double DefaultPlanned=23.;

 // ---- pure ----
 SIGNAL47_API int32 Slots(int32 Night);
 SIGNAL47_API bool StoryNight(int32 Night); // the owner's fixed story nights: 25 and 27 authored, 28-30 the finale
 // The Hive's order of the loud systems by tonight's tactic (S47HiveCore's T*; anything else: the watching order). Out: SysN entries.
 SIGNAL47_API void OrderFor(uint8 Tactic,ESys* Out);
 // The weekly craft's make-up night: the week owes Owed crafts and has no more nights than that left (LastNight its last craft night).
 SIGNAL47_API bool CraftMakeUp(int32 Night,int32 LastNight,int32 Owed);

 // One night's budget (pure: the self-test runs many; the game keeps one, Live).
 struct SIGNAL47_API FNight
 {
  int32 Night=0,SlotsN=0,Used=0,Exempt=0;
  static constexpr const TCHAR* OwnSpineKey=TEXT("own:spine"); // the spine made the night's own act and its extra slot
  uint8 Rank[SysN]={};          // the system's place in tonight's order (0 first)
  bool bExpect[SysN]={};        // the plan expects it tonight and it has not come (nor been let go)
  double Planned[SysN]={};      // ... at this night hour (its hold counts within HoldWindow of it)
  TArray<FString> Granted;      // "sys:what" granted tonight (a claim again is free)
  TSet<FString> PendingSight;   // temporary capacity claims, committed to the night shape only when seen
  TArray<FString> Refused;      // "sys:what" refused tonight (the log says so once)
  TArray<FString> Said;         // what came, for the readout
  TArray<FString> ExemptKeys;   // the granted keys that were exempt
  // NIGHT-BUDGET-20261203 (S47NightBudget.h, s47.night.Budget): what was spent is kept always (the log and the page); only with bPoints
  // does May ask the points (Spent + held + cost <= Budget, and the kind's earliest night) instead of the slots.
  bool bPoints=false;
  bool bAfterOwn=false; // (review) the night before this one was the one before it and had its own act (recorded when it ended; saved)
  bool bSaid=false;     // the night's budget line is logged (at dawn, or when the next night begins)
  int32 Budget=0,Spent=0;
  int32 PlannedCost[SysN]={};   // an expected system's cost (0: its kind's default), held near its planned hour
  TArray<FString> SpentKeys;    // "sys:what" (or "own") spent tonight, in order
  TArray<int32> SpentPts;       // ... and what each cost
  TArray<FString> ReportKeys;   // (review) of SpentKeys, those only reported: the cryptid Arc's scenes on their nights, never in Spent
  void UseBudget(int32 InBudget); // after Begin: spend points (the spine's own act, when it came, adds its cost as its extra slot does)
  int32 HeldPointsAbove(ESys S,double NightHour) const;
  void Begin(int32 InNight,int32 InSlots,const ESys* Order,bool bOwnAct);
  void Expect(ESys S,bool bOn=true,double PlannedHour=DefaultPlanned,const FString& What=FString());
  int32 HeldAbove(ESys S,double NightHour) const;
  // May: would a claim be granted now (nothing spent). Claim: granted, it counts (once per sys and what a night). bExempt: always.
  bool May(ESys S,const FString& What,double NightHour,bool bExempt) const;
  bool Claim(ESys S,const FString& What,double NightHour,bool bExempt);
  // Took: it came (counted, never refused: a big night's light, an act noted after its own gate let it).
  // bReportOnly (NIGHT-BUDGET review): an Arc cryptid scene on its night: its cost written down, not spent (0 on a night with its own act)
  void Took(ESys S,const FString& What,bool bExempt,bool bReportOnly=false);
  bool Had(ESys S,const FString& What) const;
  void Untake(ESys S,const FString& What); // a counted act given back (a cryptid's night the player never came near)
  // NIGHT-TALLY-20261203 (review 2): the night spine's act is the night's own: the first spine claim of a night with no own act yet takes
  // the "own" claim (counted, exempt) and gives the night one slot more (marker OwnSpineKey, kept by Begin and the save), so the Hive keeps
  // its slots; every later spine claim of the night, or one on a night that already has its own act, shares that one claim (not counted).
  void TookOwn(ESys S,const FString& What);
  // Shares the night's own claim when there is one (true; not counted), else false (nothing done).
  bool TookShared(ESys S,const FString& What);
  S47J::FObj Save() const;
  void Load(const S47J::FObj& O);
  void Spend(const FString& Key,int32 Pts,bool bReportOnly=false); // (kept with the book: SpentKeys, SpentPts, Spent, ReportKeys)
 private:
  bool RemoveClaim(const FString& Key);
 };

 // ---- the game ----
 SIGNAL47_API bool On(); // s47.hive.LoudSlots and the Hive
 SIGNAL47_API void SetForTest(int32 On); // -1 gives the switch back
 // From S47HiveAuthor::PrepareNight: tonight's slots, and whether the night is a week case's, a big night's or the story's own.
 // NIGHT-BUDGET-20261203: bQuiet (the rhythm's calm night) halves tonight's points with s47.night.Budget, as does the night after one
 // that had its own act (FNight::bAfterOwn, recorded when it ended) unless tonight has its own or is the finale's (S47NightBudget::Calm).
 SIGNAL47_API void BeginNight(int32 Night,bool bOwnAct,bool bQuiet=false);
 // NIGHT-BUDGET-20261203: each frame's world clock (S47NightTally::Tick): at dawn (06:00) the night's budget line is logged once.
 SIGNAL47_API void Dawn(double Clock);
 // From S47HiveAuthor::OnPlan: tonight's order by the plan's tactic, and what the plan expects.
 SIGNAL47_API void SetOrder(int32 Night,uint8 Tactic);
 SIGNAL47_API void Expect(ESys S,int32 Night,double PlannedHour=DefaultPlanned,const FString& What=FString()); // What: for its cost (NIGHT-BUDGET)
 SIGNAL47_API void Release(ESys S,int32 Night);
 SIGNAL47_API bool May(ESys S,int32 Night,double NightHour,bool bExempt,const FString& What);
 SIGNAL47_API bool Claim(ESys S,int32 Night,double NightHour,bool bExempt,const FString& What);
 SIGNAL47_API void Took(ESys S,int32 Night,bool bExempt,const FString& What,bool bAwaitSight=false);
 SIGNAL47_API void ConfirmSight(ESys S,int32 Night,const FString& What);
 SIGNAL47_API bool Had(ESys S,int32 Night,const FString& What);
 SIGNAL47_API void Untake(ESys S,int32 Night,const FString& What);
 // NIGHT-TALLY-20261203 (review 2 and 3): FNight::TookOwn and TookShared on the live night (logged). TookOwn gives back a cryptid claim of
 // the same act (one act, one claim).
 SIGNAL47_API void TookOwn(ESys S,int32 Night,const FString& What);
 SIGNAL47_API bool TookShared(ESys S,int32 Night,const FString& What);
 SIGNAL47_API S47J::FObj Save(); // the night's state (null: none), in the author's book
 SIGNAL47_API void Load(const S47J::FObj& O);
 SIGNAL47_API const FNight& Tonight(); // NIGHT-PAGE-20261203: the live night's book (read only; Night 0: none begun)
 SIGNAL47_API FNight SwapForTest(const FNight& In); // NIGHT-SHAPE-20261203: a self-test runs the live path on its own book; the live one back
 SIGNAL47_API FString Readout(); // F10 and the log: "night 17: 1 of 2 slots (dread WrongCall); held: craft; refused: trope pacer"
 SIGNAL47_API void Reset();      // a new game (a Continue loads instead)
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
