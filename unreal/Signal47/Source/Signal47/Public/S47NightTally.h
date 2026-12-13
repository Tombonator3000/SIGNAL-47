#pragma once
#include "CoreMinimal.h"
#include "S47LoudSlots.h"

// NIGHT-TALLY-20261203 (NattForNatt/PLAN.md del 1, punkt 3; KRITIKK.md 6: «Nattryggradens rader og beats teller ikke i LoudSlots», «Regissørens
// valg mellom lys over gården og lys over byen bruker FMath::RandBool»). Two switches, each 0 = the game exactly as before:
//
// s47.night.OneTally (1; needs s47.hive.LoudSlots and the Hive, S47LoudSlots::On):
//   Counted   the night spine's rows (FS47Happenings' spine lead on its night, S47SpineWeek1) and its loud beats (S47SpineBeats: the low
//             lights on 10, the light over the truck and 1420 drowned on 19, the lights over the rock on 21) claim through LoudSlots as
//             ESys::Spine, the night's own act (S47LoudSlots::TookOwn, review 2): as the story nights' rule, it counts one and the night
//             gets one slot more, so the Hive keeps its own; all the spine's claims of a night share that one claim, and on a night that
//             already has its own act (a week case, a big night, the story's) they share it. Never refused. One act, one claim: a cryptid
//             scene that is the spine's act, or any on a story night, shares that claim instead of counting again (review 3).
//             The text-only beats (the attendant on 21, the desk on 25) are quiet and never claim. The cryptid scenes (every S47Cryptid
//             hold that is not a gentle one: Red Hill, the grade, the pump, the siege, the haul road, the Shadow Man, figure_near and the
//             woman by the road when they are cryptids) claim as ESys::Cryptid when they are out, exempt (they have already shown; their own
//             plans asked before). An early night of J to N is claimed by its letter, the same claim the Hive author makes when it plans
//             it (S47HiveAuthor::OnPlan), so it is never counted twice. With s47.cryptid.Arc 0 the S47EarlyJN nights stay exempt and never
//             yield (Tom's decision, 22 Nov and 3 Dec): this only makes them counted, so the readout is honest. Only while
//             s47.cryptid.Quiet is on: with it off the cryptids keep no holds, and nothing of theirs is seen here.
//   In progress  one counter of loud acts that have started and not ended (Active). While one is on, a new loud act is refused by
//             S47LoudSlots::May (its live asks, with an hour; a plan's ask has none and is never refused for it) unless it is exempt
//             or the same act. Acts whose end the code knows say so (the spine's lead while it holds the ground, a spine visit while the
//             Director has it up, a cryptid while it is held); the others (dread, trope, light, craft, flood, hook, glimpse) are in
//             progress for HoldS(system) game seconds from their start (S47LoudSlots::Took), then lapse. Nothing of it is saved: after a
//             Continue nothing is in progress. Busy() is read by the field wait and the first night's rest offer (FS47FreeformSession);
//             TODO(NIGHT-TALLY): the Director's RestBlock and S47SaroSave::Danger could read it too (not done: other owners).
//   Logged    "S47: tally: night N start <sys> <what> (k in progress)", "... end <sys> <what> (why)", "... refused <sys> <what>: <sys> <what>
//             in progress", and S47LoudSlots' own "loud slots: ... spine ..." claim lines.
//
// s47.night.Seeded (1): the draws that decide what or where a night does (the Director's farm or town lights, its car light, the night
// events' pick, the curve's sign; not when: the small things' pace and the timers stay FMath's) draw from the Hive mind's seed (S47HiveCore::Roll(Seed, Night, Salt),
// one salt a call site), so a Continue gives the same night and a test of one night can be run again. 0: FMath's random, as before.
namespace S47NightTally
{
 SIGNAL47_API bool OneTallyOn(); // s47.night.OneTally and S47LoudSlots::On()
 SIGNAL47_API bool SeededOn();   // s47.night.Seeded
 SIGNAL47_API void SetForTest(int32 InOneTally,int32 InSeeded); // -1 gives a switch back

 // ---- seeded draws ----
 // The salts, one a call site (never reuse one: two sites with the same salt would move together).
 inline constexpr uint32 SaltDirLights=0x4e4c4954u;   // FS47FreeformDirector: farm_lights or town_lights first
 inline constexpr uint32 SaltDirCarLight=0x4e434152u; // FS47FreeformDirector::Start: the empty car with its light on
 inline constexpr uint32 SaltDirMinor=0x4e4d494eu;    // (reserved; review 5: the small things' pace decides when, it stays FMath's)
 inline constexpr uint32 SaltNightEvent=0x4e45564eu;  // FS47NightEvents: which of the night's events (with the minute)
 inline constexpr uint32 SaltCurveSign=0x4e534947u;   // US47Night::CurveSign: the radio's slide or the dash (with the minute)
 // The night a world clock is in (night N runs 08:00 on day N to 08:00 on day N+1, as FS47FreeformSession::NightOf).
 SIGNAL47_API int32 NightOfClock(double Clock);
 // The Hive mind's seed (S47Hive::LiveMind()->Seed; with the Hive off the game's seed S47Hive::GameSeed()); 0 from both: Fallback.
 SIGNAL47_API int32 Seed(int32 Fallback=0);
 // 0 to 1 (under 1): always the same for this seed, night and salt. Pure.
 SIGNAL47_API float DrawWith(int32 InSeed,int32 Night,uint32 Salt);
 // The game's draw: seeded with s47.night.Seeded, FMath::FRand() without it (the old path exactly).
 SIGNAL47_API float Draw(int32 Night,uint32 Salt,int32 FallbackSeed=0);
 // A salt and an occurrence (the minute, what is spent) folded into one salt.
 inline uint32 SaltOf(uint32 Salt,int32 Occurrence){return Salt^(uint32(Occurrence)*0x9e3779b1u+0x7f4a7c15u);}

 // ---- in progress (pure: the self-test runs many; the game keeps one) ----
 struct SIGNAL47_API FActive
 {
  S47LoudSlots::ESys Sys=S47LoudSlots::ESys::Count;
  FString What;
  int32 Night=0;
  double Until=0; // world clock it lapses at unless kept
  bool bExempt=false;
 };
 struct SIGNAL47_API FBook
 {
  TArray<FActive> Now;
  // Begin or keep: in progress until Clock+HoldSeconds (kept: never shortened). Returns true when it began now.
  bool Keep(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt,double Clock,double HoldSeconds);
  bool End(S47LoudSlots::ESys S,const FString& What,int32* OutNight=nullptr);
  // Drop what lapsed (past Until, or of another night): their names out (for the log).
  void Lapse(double Clock,int32 Night,TArray<FString>* Out=nullptr,TArray<FActive>* OutActs=nullptr);
  bool Has(S47LoudSlots::ESys S,const FString& What) const;
  int32 Count() const{return Now.Num();}
  // A new loud act may not start now (one is in progress that is not itself): the first in progress, or nullptr. Exempt: never.
  const FActive* Blocks(S47LoudSlots::ESys S,const FString& What,bool bExempt) const;
 };
 // How long an act whose end the code does not know is in progress (game seconds; the clock runs about 16 game seconds a real one).
 SIGNAL47_API double HoldS(S47LoudSlots::ESys S);

 // ---- the game ----
 // The world clock, each frame of play (S47Cryptid::Frame): Took's starts are stamped with it, and what lapsed ends here.
 SIGNAL47_API void Tick(double Clock);
 // An act began (S47LoudSlots::Took for the systems whose end is not known: HoldS); or is kept in progress (the spine, the cryptids).
 SIGNAL47_API void Begin(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt);
 SIGNAL47_API void Keep(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt,double HoldSeconds);
 SIGNAL47_API void End(S47LoudSlots::ESys S,const FString& What,const TCHAR* Why);
 // From S47LoudSlots::May (a live ask, NightHour >= 0): true when it must be refused now because another loud act is in progress.
 SIGNAL47_API bool Stacks(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What);
 // The same question, quiet (no log, nothing lapsed): a caller that was refused asks whether it was only for stacking, which passes, so
 // that it keeps its hold (S47HiveAuthor::HookMay: no Release for it).
 SIGNAL47_API bool Blocking(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What);
 SIGNAL47_API int32 Active();   // loud acts in progress now (0 with the switch off)
 SIGNAL47_API bool Busy();      // Active() > 0: for sleep, wait and save code
 SIGNAL47_API bool BusyNonLight(); // any non-light loud act in progress (consistent rest, wait and save lock)
 SIGNAL47_API bool Owns(S47LoudSlots::ESys S,const FString& What); // true while (S, What) holds the live tally
 SIGNAL47_API FString ActiveText(); // "trope pacer, spine drone10" (empty: none), for the readout
 SIGNAL47_API void Reset();
 // NIGHT-PAGE-20261203 (F10 "Tonight (N)", S47NightPage.h): tonight's loud acts with the world clock they began and ended at. Dev only, not saved,
 // cleared on a new night and a Reset; empty with s47.night.OneTally 0. End < 0: still in progress.
 struct SIGNAL47_API FEvent{S47LoudSlots::ESys Sys=S47LoudSlots::ESys::Count;FString What,Why;int32 Night=0;double Start=-1,End=-1;bool bExempt=false;FString GazeId;};
 // F10 only. The lure spends its slot under a variant name, but the camera records the actual anchor.
 SIGNAL47_API void NoteLureGaze(int32 Night,const FString& What,const FString& Subject);
 SIGNAL47_API const TArray<FEvent>& Events();
 SIGNAL47_API double Now(); // the world clock as last ticked (under 0: none yet)
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
