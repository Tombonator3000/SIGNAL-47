#pragma once
#include "S47Gaze.h"
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Hive.h"
#include "S47HiveCore.h"
#include "S47HiveMark.h"

class US47Main;
class FS47FreeformSession;

// HIVE-AUTHOR-20261203 (Tom, 2 December night: «Hive må være hjernen. Skal jo være ufo skrekk.» and «Husk at vi lagde hive systemet der
// de sender ut signaler for å lokke spiller.»; scratch-bm/night-20261202/aliens-horror.md C, D and Tillegg 2 E). Until now the hive only
// weighted chances: the dread ledger, the glimpses, the tall one on the PC screen, the cow lift and the dusk lights drew on their own, and
// the lure's bait worked while its hook almost never landed. Here the hive authors the night: it opens and closes, it chooses the hook,
// it learns which bait bites. Every switch is 1 by default; 0 is exactly the game before it. Nothing here opens a gate: the ledger's
// pacing (caps, barred nights, rhythm, quiet nights), the rhythm's rules, Tom's 22:00 / night-5 rule for near contact and
// FS47Taken::Gate stay the outer limits.
//
//   s47.hive.Author     the dread ledger fires only the beats tonight's plan lists (DreadPlan: by the tactic, the mood, what worked);
//                       the glimpses, the tall one at the PC screen, the cow lift and the dusk lights' night are opened or closed by
//                       the plan (DrawOpen); what the player did after each beat (followed, photographed, fled, hid, ignored) is learned.
//   s47.hive.LureHook   the lure always has an act, by the week: week 2 a low land act (and the other agent's close craft once a week,
//                       SetCloseCraft), week 3 a site visit or the light over the truck, week 4 the waiting landing or the light.
//   s47.hive.LureAway   a lure followed out: tonight's list gains the station's wrongness (something visits SARO while you were away).
//   s47.signal.LureMask from week 3 the lure keys like the act it imitates; once in week 4 a real act keys as a lure.
//   s47.hive.LureLearn  what the lure learned is kept per pattern and per place (land, road, town), and it is aimed at the player's
//                       habit spot (S47DreadHaunt's cells, read only).
//   s47.signal.LureHook2 weeks 3-4: arrived where a lure pointed and nothing comes for 3 to 6 minutes of the clock: a craft passes over,
//                       silent, then the whoosh (CE1, no danger); at most once a week.
//   s47.hive.AnswerBack a CE5 answer (the take sent back, the lamp, the walkie on channel 3) brings the next lure to that bearing; in week
//                       4 to SARO itself (the craft over the yard: close_pass).
//   s47.hive.LureOps    from week 2 a carrier on the air leaves a dry line in the OPS console log, caught or not.
//   s47.hive.FakeJob    once a game, in week 3 or 4, the lure is a job card on OPS / DAILY WORK, with one wrong detail (tomorrow's day in
//                       its id, an issue time still to come, no sign-off); taking it circles the lure's place on the map.
// Saved in the hive's block as "author" (optional: an older save starts fresh).
namespace S47HiveAuthor
{
 SIGNAL47_API bool AuthorOn();
 SIGNAL47_API bool LureHookOn();
 SIGNAL47_API bool LureAwayOn();
 SIGNAL47_API bool LureMaskOn();
 SIGNAL47_API bool LureLearnOn();
 SIGNAL47_API bool LureHook2On();
 SIGNAL47_API bool AnswerBackOn();
 SIGNAL47_API bool LureOpsOn();
 SIGNAL47_API bool FakeJobOn();
 SIGNAL47_API bool WiredOn(); // HIVE-MARK-20261203 s47.hive.Wired: the plan reaches the tropes, the lamps' beat, the dead air (TOTAL-PAKKE.md W1, W2, W8)
 // HIVE-NEXT-20261203 (s47.hive.CryptidQuiet, TOTAL-PAKKE.md 7.3 and 7.5): the Hive keeps off a cryptid's night, only with s47.cryptid.Arc 1
 // (then Red Hill's night 10 and the grade's 21, or the nights near them the Arc gave). On such a night of weeks 2 and 3 the
 // Hive plans a quiet night (the calm night's cap, no lure), sends no craft, no job card and no answer's lure, and holds the five pointers;
 // its places the quiet itself keeps (S47Cryptid::Refuses). Week 4 and after: the place only, as before. Needs s47.cryptid.Quiet. 0: as before.
 SIGNAL47_API bool CryptidQuietOn();
 inline constexpr int32 CryptidQuietLast=21;
 // Pure of the switches: a cryptid's night by the scenarios' own rules (S47Hive::FixedOn), weeks 2-3 only; OutWho its catalog id.
 SIGNAL47_API bool CryptidNightOf(int32 Seed,int32 Night,const TCHAR** OutWho=nullptr);
 SIGNAL47_API bool CryptidNight(int32 Seed,int32 Night); // with the switches
 // How many of the nights after Night up to WeekEnd are cryptid nights (CryptidNight; bPure: CryptidNightOf, the switches not asked).
 SIGNAL47_API int32 CryptidAhead(int32 Seed,int32 Night,int32 WeekEnd,bool bPure=false);

 // ---- what the author keeps of a game ----
 enum : uint8 { PLand, PRoad, PTown, PlaceN };
 inline constexpr int32 PatternN=5;
 inline constexpr int32 MarkNights=32,MarkChannels=16; // HIVE-MARK-20261203 (S47HiveMark: what was shown a night, what the player noticed)
 struct FBook
 {
  float DreadReact[S47HiveCore::DreadN]={};uint8 DreadTrials[S47HiveCore::DreadN]={};
  float LureReact[PatternN][PlaceN]={};uint8 LureTrials[PatternN][PlaceN]={};
  int32 LuredNight=0;                    // a lure followed out on this night (LureAway)
  int32 AnswerNight=0,AnswerUsed=0;      // a CE5 answer, and the night its lure was sent (AnswerBack)
  int32 AnswerTonight=0;                 // the night whose lure goes where the player answered from
  double AnswerDeg=0,AnswerM=0;
  int32 FakeNight=0;bool bFakeDone=false;// the night the job card is planned for, and whether it was shown
  int32 CraftPlanNight=0;double CraftPlanHour=0; // the close craft said for this night (said again after a Continue)
  uint8 Hook2Weeks=0,CraftWeeks=0;       // bit w-1: the craft over a lure site, the close craft called, that week
  int32 HookNight=0;int16 HookAct=-1;    // tonight's hook, fixed when the night is planned
  bool bHookForced=false;                // tonight's lure is the author's own (an answer, the job card)
  uint8 CraftDone[5]={};                 // HIVE-MARK-20261203 (W3): close craft nights asked for, by week (one quota with S47UfoClose)
  uint16 MarkShown[MarkNights]={};       // HIVE-MARK-20261203: bits of S47HiveMark::EChannel shown each night (the printer's margin reads it)
  uint8 MarkNoticed[MarkChannels]={};    // ... and how often the player looked at it there (the Hive leans on that channel)
  int32 TropeNight=0;uint8 TropeKind=0;  // HIVE-MARK-20261203 (W1): tonight's wanted trope (ETrope), said again after a Continue
  // RETREAT-DEBT-20261203 (s47.hive.RetreatDebt): the hidden debt and what it was for (saved as "debt...", absent in an older save)
  float Debt=0;int32 DebtNight=0;uint8 DebtKind=0; // 0 to DebtCap, as of DebtNight; DebtKind: what was added on DebtNight (EDebt bits)
  int16 DebtAct=-1;double DebtDeg=0,DebtM=0;      // the act and the place avoided (DebtM 0: no place, the bearing unknown)
  int32 DebtSpent=0;float DebtAmt=0;bool bDebtSaro=false; // tonight's spend (cleared the next night): how much, at the station itself
  double DebtSpentDeg=0,DebtSpentM=0;                      // ... and the place tonight's lure points at (kept while new debt moves the aim)
  uint32 DebtSpends=0;                                     // bit n: spent on night n (kept only for yesterday and this week)
  uint8 DebtWhyAll=0,DebtSpentWhy=0;                       // LURE-DEBT-20261204: the kinds behind the live debt, and behind tonight's spend (saved only with s47.hive.LureDebt)
 };
 SIGNAL47_API void Reset(FBook& B);

 // ---- pure: the dread ledger's list ----
 // Tonight's beats as bits of DreadNotes and each one's rank (higher first), from the plan's tactic and mood, the seed, and what the
 // player did after each beat before (bLearn). bLuredAway: the station's wrongness is added, first. False: no plan for Night (the
 // ledger as before).
 SIGNAL47_API bool DreadPlan(const S47HiveCore::FMind& M,const FBook& B,int32 Night,bool bLuredAway,bool bLearn,uint16& OutMask,float* OutRank);
 SIGNAL47_API int32 DreadRow(const TCHAR* Beat); // -1: not one of the plan's (the consequences)
 SIGNAL47_API int32 DreadRowOf(FName Beat);
 // What came of a beat: 0 ignored, 1 it worked. True when what they believe of it changed.
 SIGNAL47_API bool NoteDread(FBook& B,int32 Row,float Score);
 SIGNAL47_API float OutcomeScore(const TCHAR* Word); // "photographed" 1, "followed" .9, "fled" .8, "hid" .6, "ignored" 0

 // ---- pure: the other draws the plan opens and closes ----
 enum EDraw : uint8 { DGlimpse, DScreenTall, DCowLift, DDuskOrb, DrawN };
 SIGNAL47_API const TCHAR* DrawName(uint8 Draw);
 SIGNAL47_API bool DrawOpen(uint8 Draw,const S47HiveCore::FPlan& P,int32 Seed,int32 Night);

 // ---- pure: the lure's hook ----
 SIGNAL47_API uint8 PlaceOf(uint8 Where); // PLand, PRoad, PTown
 // The act the lure leads to on the plan's night: week 2 a low land or road act, week 3 the site visit or the light over the truck,
 // week 4 the landing or the light; -1 none fits (week 1, gone). bLearn: weighted by what bit before (pattern and place).
 // Prefer (RETREAT-DEBT-20261203): that act when it is one of the week's and fits tonight; -1 (default) as before.
 SIGNAL47_API int32 HookAct(const S47HiveCore::FAct* A,int32 N,const S47HiveCore::FMind& M,const FBook& B,int32 Night,bool bLearn,int32 Prefer=-1);
 // The lure's emission led to its hook: its act, tier and hours (near contact never before 22:00 nor night 5).
 SIGNAL47_API void HookLure(S47HiveCore::FEmission& E,const S47HiveCore::FAct* A,int32 N,int32 Act,int32 Night);
 // A lure of the author's own (an answer, the job card) for the plan's night: as Emissions' own lure.
 SIGNAL47_API S47HiveCore::FEmission MakeLure(const S47HiveCore::FMind& M);
 // The lure's learning per pattern and place.
 SIGNAL47_API void NoteLure(FBook& B,uint8 Pattern,uint8 Place,float Score);
 SIGNAL47_API float LureWeight(const FBook& B,uint8 Pattern,uint8 Place); // .5 to 1.5; 1 untried

 // ---- pure: the mask ----
 // The pattern the lure keys in: its own up to week 2, its hook act's from week 3 (never the lure's own beat).
 SIGNAL47_API uint8 MaskedPattern(bool bOn,int32 Week,uint8 Pattern,bool bLure,uint8 HookIntents,uint8 Phase);
 SIGNAL47_API int32 MaskLieNight(int32 Seed); // 22 to 26: a real act keys as a lure, once
 // An emission as the receiver keys it: the regular beat (the "too regular" tell) or not.
 SIGNAL47_API bool KeysAsLure(const FS47HiveEmission& E);

 // ---- pure: the answer ----
 // Night's lure goes where the player answered from (AnswerNight's), once, within a week after it.
 SIGNAL47_API bool AnswerAims(bool bOn,int32 Night,int32 AnswerNight,int32 AnswerUsed);

 // ---- pure: the job card ----
 SIGNAL47_API int32 FakeJobFirst(int32 Seed); // 15 to 26: the first night it may be
 // May the card be tonight: once a game, weeks 3-4 (nights 15-27), from its first night, not on a barred night (a big night, a week
 // case's, the rhythm's quiet night).
 SIGNAL47_API bool FakeJobMay(bool bOn,int32 Night,bool bDone,int32 FirstNight,bool bBarred);
 SIGNAL47_API FString FakeJobId(int32 Day,int32 Cards);       // tomorrow's day in the id: the one wrong detail at a glance
 SIGNAL47_API FString FakeJobSource(double BearingDeg,double Metres);
 SIGNAL47_API FString FakeJobPage(int32 Day,int32 Cards,double BearingDeg,double Metres,const FString& IssuedClock);

 // ---- pure: the console line and the pass ----
 SIGNAL47_API FString OpsLine(double Mhz,bool bBearing,double Deg); // "RX UNSCHED  CARRIER 1420.37 MHz  BRG 212"
 // HIVE-MARK-20261203 (W6, s47.hive.Mark): the line that does not belong in the OPS log: no subsystem word, a frequency, a bearing (or
 // ---), a distance in light years creeping from -31 toward -0, the mark when it is shown: "1420.37  212  -31 LY  .  .  . .". Its stamp
 // (OpsStamp, shown in the log's own column through FS47LogLine::DisplayClock) has seconds: now in week 2; from week 3 the act's due
 // time with 44 for its seconds; once in week 4 02:14:44. Never 47 anywhere in it.
 SIGNAL47_API FString OpsMarkLine(const S47HiveMark::FMark& Mk,double Mhz,bool bBearing,double Deg,int32 RangeLy);
 SIGNAL47_API double OpsStamp(const S47HiveMark::FMark& Mk,double Now,double DueClock,bool bTheMinute);
 // N-43 (s47.hive.OpsYou, default 1): week 4 (the mark's FourthIsYou) the OPS line's bearing is from SARO to where the player stood on
 // the row's own hour if that hour has passed, otherwise where the player is now (a small ring, one place per hour of the clock, kept per night), whole degrees, 000 at SARO, never 47 (as AuWhole).
 // 0: as before (the bearing only while the player is out, else ---).
 SIGNAL47_API int32 OpsYouWhole(double Deg); // the bearing as written (never 47)
 SIGNAL47_API bool OpsYouOn();
 // N-58 (s47.hive.LightReports, default 1): night 10's light at the mesa notch seen or glimpsed (S47Gaze record road:mesa_notch) leaves one
 // foreign OPS row within 20 s: the light logging the player, "SUBJECT LOGGED  22:41  BRG 254  HELD" (the minute, the bearing from SARO to
 // where the player stood; never 47). Missed: none. Pure: false for missed, other nights, non-finite input.
 SIGNAL47_API bool LightReportOn();
 SIGNAL47_API bool LightReportFor(S47Gaze::EVerdict V,int32 Night,double ClockSec,bool bPlace,double X,double Z,FString& OutLine); // bPlace false: "BRG ---"
 SIGNAL47_API void OpsYouNote(int32 Night,double Clock,double X,double Z);                        // the player's place now
 SIGNAL47_API bool OpsYouAt(int32 Night,double Clock,double& OutX,double& OutZ);                  // the place on that hour of that night
 SIGNAL47_API bool OpsYouBearing(bool bOn,double X,double Z,double& OutDeg,double& OutMetres);    // false with the switch off
 SIGNAL47_API double Hook2Wait(int32 Seed,int32 Night);              // 180 to 360 s of the clock
 // Due: weeks 3-4, not yet this week, its act not come, Wait seconds of the clock after both the arrival and the act's own due time
 // (ActClock), never before 22:00 (NightHour: 24 and over past midnight) nor after 05:00, and nothing else on (bBusy: a taking under
 // way, a director's or a happening's event, another craft).
 SIGNAL47_API bool Hook2Due(bool bOn,int32 Week,uint8 WeeksDone,double Now,double ArriveAt,double ActClock,double Wait,bool bActCame,double NightHour,bool bBusy);
 SIGNAL47_API bool CraftBusy(); // another craft is shown now (S47UfoClose, when it is in the build)

 // ---- the game ----
 SIGNAL47_API FBook& Live();
 SIGNAL47_API uint32 Version(); // moves when what the emissions read changes
 SIGNAL47_API void Begin(const S47J::FObj& Saved); // from S47Hive::Begin (null: fresh)
 SIGNAL47_API S47J::FObj Save();
 SIGNAL47_API void LoadBook(FBook& B,const S47J::FObj& Saved); // pure: a book from a save (null: fresh)
 SIGNAL47_API S47J::FObj SaveBook(const FBook& B);            // null: nothing to keep
 // A new night, before the hive plans it (S47Hive's step): whether tonight is the job card's, the habit spot, last night closed.
 SIGNAL47_API void PrepareNight(US47Main* M,FS47FreeformSession& S,int32 Night);
 // S47Hive::Plan's evening plan: tonight's hook and whether tonight's lure is the author's own.
 SIGNAL47_API void OnPlan(int32 Night);
 // S47Hive::TonightEmissions: the author's changes to the planner's emissions (a lure of its own, the hook, no lure from night 28).
 SIGNAL47_API int32 Shape(const TArray<S47HiveCore::FAct>& A,const S47HiveCore::FMind& M,S47HiveCore::FEmission* Em,int32 EmN);
 // ... and to the game's (the mask, the answer's bearing).
 SIGNAL47_API void ShapeGame(TArray<FS47HiveEmission>& Out,const S47HiveCore::FMind& M,int32 GameSeed);
 // S47Hive::EventBoost: a hook act whose lure was caught or followed comes as a planned beat would (danger never past DangerMax).
 SIGNAL47_API bool HookBoost(FName Id,int32 Night,float& Out);
 SIGNAL47_API FName HookActName(int32 Night); // None: no hook tonight
 // LOUD-SLOTS-20261203 (review A): may this happening start now as tonight's hook act (S47Happenings::StartEvent's gate): true for any
 // other act, a light act (S47LightAct asks for it), or with room in the night's loud budget; refused, the hook's hold is let go.
 SIGNAL47_API bool HookMay(const FString& Id,int32 Night,double NightHour);
 SIGNAL47_API void NoteHeard(const FS47HiveEmission& E,ES47HiveHeard Heard);
 SIGNAL47_API void NoteShownId(FName Id,int32 Night);
 SIGNAL47_API bool ShownTonight(FName Id,int32 Night);
 SIGNAL47_API void NoteAnswer(); // a CE5 answer was counted (S47Hive::NoteDeed): its bearing is taken at the next step
 SIGNAL47_API void NoteDreadBeat(FName Beat,int32 Night); // S47Dread30's Did and Record
 // The ledger's list tonight (S47Dread30::InFor). False: as before.
 SIGNAL47_API bool DreadTonight(int32 Night,uint16& OutMask,TArray<float>& OutRank);
 // Glimpses, the tall one, the cow lift, the dusk lights: may it tonight. True when off or with no plan.
 SIGNAL47_API bool Opens(uint8 Draw,int32 Night);
 // The close craft (claude/ufo-close-20261203: S47UfoClose::PlanCraft(Night, NightHour), refused before night 5 or outside 22:00-05:00;
 // with s47.ufo.CraftHiveWired 1 the weekly craft comes only on nights passed to it). OnPlan calls it once a week from week 2 on the
 // night the hive draws the operator out (a lure, or the tactic draw out / work the land / test), at the hour the lure's act is due.
 // Wired by itself when S47UfoClose.h is in the build (__has_include in S47HiveAuthor.cpp); SetCloseCraft overrides it (tests, merge).
 using FCloseCraft=bool(*)(int32 Night,double NightHour);
 // BarredAhead (HIVE-NEXT-20261203): the week's nights after this one the Hive keeps quiet (CryptidNight): the make-up comes earlier.
 SIGNAL47_API bool CraftNight(const S47HiveCore::FPlan& P,bool bLure,uint8 CraftWeeks,int32 Night,int32 BarredAhead=0); // pure
 SIGNAL47_API double CraftHour(int32 Seed,int32 Night); // 22.5 to 26 (night hours: 24 and over past midnight)
 // HIVE-MARK-20261203 (W3, with s47.ufo.CraftHiveWired 1): one quota with S47UfoClose. Tonight is a craft night while the week owes one
 // (Done of Quota), on a lure night or the tactics that draw out, work the land or test, else the week's last nights make it up; week 4
 // only nights 22-24. Pure.
 SIGNAL47_API bool CraftQuotaNight(const S47HiveCore::FPlan& P,bool bLure,int32 Done,int32 Quota,int32 Night,int32 BarredAhead=0);
 // HIVE-MARK-20261203 (W8, s47.hive.Wired): a dread beat outside the plan's table the Hive still owns: the yard's lamps dying (LampsDie)
 // only on the nights it draws out, works the land or tests. True for every other beat, and when off.
 SIGNAL47_API bool ListsOther(FName Beat,int32 Night);
 // ... and the planned dead air: 30 to 90 s before tonight's first planned act (not the lure) due 23:00-03:30; Fallback otherwise.
 SIGNAL47_API double DeadAirHour(int32 Night,double Fallback);
 // ---- MERGE POINT for claude/ufo-tropes-20261203 (S47UfoTropes Want/Start): the trope kinds the hive can use as bait or hook ----
 // TropeFor: tonight's one trope by the tactic and the week (pure; None before week 2). OnPlan logs it and, when SetTropes has been
 // called, asks Want(kind, night) and then Start(kind, night). Nothing happens until the tropes branch registers its two functions.
 enum class ETrope : uint8 { None, PacerLights, RadioSweep, DevicesPoint, CompassChannel, DogWave, ShadowBand, OdometerMiles, SleepVisit, AnswerBearing };
 SIGNAL47_API const TCHAR* TropeName(ETrope T);
 SIGNAL47_API ETrope TropeFor(const S47HiveCore::FPlan& P,int32 Seed,int32 Night,bool bAnswered);
 using FTropeCall=bool(*)(const TCHAR* Kind,int32 Night);
 SIGNAL47_API void SetTropes(FTropeCall Want,FTropeCall Start);
 SIGNAL47_API void SetCloseCraft(FCloseCraft Fn);
 // The job card: tonight's row for OPS / DAILY WORK (false: none), and taking it.
 SIGNAL47_API bool FakeJobRow(FS47FreeformSession& F,FString& OutId,FString& OutSource,FString& OutState);
 SIGNAL47_API void StepGame(US47Main* M,FS47FreeformSession& S,double Dt);
 SIGNAL47_API void StopGame();
 // The craft over a lure's site (s47.signal.LureHook2): from the CROSSTALK step.
 SIGNAL47_API bool StartPass(US47Main* M,int32 Night,int32 Week);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

 // ---- RETREAT-DEBT-20261203 (NattForNatt/PLAN.md del 2 punkt 4; LAERDOM_ANDRE_SPILL.md «Valg og pris»: Shift at Midnight's late, summed
 // punishment). s47.hive.RetreatDebt (1; needs s47.hive.Author): what the player turns away from adds a hidden debt to the Hive's book,
 // and the Hive spends it the night after, so the price is felt then, not in the moment. S47HiveDebt.cpp.
 //   Added     (nights 8-26, never on the Hive's quiet cryptid night; one behaviour one kind; at most DebtNightMax a night, never over
 //             DebtCap) a lure let go by the receiver (its slot "ignored" when the night ends, its hook never reached, nothing caught
 //             or followed: DebtIgnored, aimed at the lure's act and bearing); or else a night watched from its start with an act out
 //             away from SARO that was shown or announced (its carrier reached the player, or the lure's) and under DebtHomeAwayS out
 //             of the station, not taken (DebtHome, aimed at that act); and the player on foot within DebtNearM of a Hive act's place
 //             (or in its bearing cone when it has none; a dread beat out on the land or the craft over a lure site: where they stand)
 //             while it is on, who leaves it while it is still on, does not drive toward it, and is inside the station within
 //             DebtLeaveS (DebtLeft, aimed where it was).
 //   Decays    unspent it keeps in full the next night, then halves each night (DebtKeep); under DebtDrop it is gone.
 //   Spent     a night of weeks 2-4 up to 27 the Hive plans with at least DebtSpendFrom, never the night after a spend (debt may grow
 //             then), at most DebtWeekMax a week, and never on a barred night (a cryptid's quiet night, an answer's or the job card's,
 //             the rhythm's quiet night or a calm plan, a big night, a week case's, the post's, the church's, the field case's, the
 //             story's own): tonight has a lure (the author's own, if the plan had none), its hook the act avoided when it is one of
 //             the week's hooks and fits tonight, its bearing the place avoided; from DebtSaroFrom in weeks 3-4 the hook is the craft
 //             over the yard (close_pass, as AnswerBack's week 4): SARO safer, not safe. The hook comes even when the lure is let go
 //             again (HookBoost by the amount; danger never past DangerMax). Only when the hook keeps its loud slot (S47LoudSlots::May,
 //             and S47HiveAuthor::HookMay with S47NightTally as before): refused, the debt waits (and decays).
 //             Tom's 22:00 / night-5 rule (HookLure, nights >= 9), no lures from 28 and the cinema's night 29 stay untouched.
 //   Saved     only with the switch on and only while there is debt, tonight's spend or a spend that still counts this week.
 //   Logged    "S47: debt: night N +x (why) ..." when added, "S47: debt: night N spends x ..." when spent; journal "t":"debt".
 //   0: exactly as before (nothing read, nothing written).
 enum EDebt : uint8 { DebtIgnoredBit=1,DebtLeftBit=2,DebtHomeBit=4 };
 inline constexpr float DebtCap=3.f,DebtIgnored=1.f,DebtLeft=1.f,DebtHome=.75f,DebtNightMax=1.f,DebtKeep=.5f,DebtDrop=.25f;
 inline constexpr float DebtSpendFrom=.75f,DebtSaroFrom=2.f,DebtBoostK=.2f;
 inline constexpr int32 DebtFirstNight=8,DebtLastNight=26,DebtSpendLast=27,DebtWeekMax=3;
 inline constexpr double DebtLeaveS=3600.,DebtOnHoldS=900.,DebtHomeAwayS=600.; // game seconds (the clock runs about 16 a real one)
 inline constexpr double DebtNearM=150.,DebtConeDeg=25.,DebtTowardM=75.;       // the field watch: near it, its cone, driving back toward it
 SIGNAL47_API bool RetreatDebtOn();
 SIGNAL47_API void SetDebtForTest(int32 On); // -1 gives the switch back
 // pure
 SIGNAL47_API const TCHAR* DebtWhy(uint8 Kind); // "lure ignored", "left the field", "stayed home" (LureDebt: "all missed"; SpineDebt: "a place never gone to")
 SIGNAL47_API int32 DebtWeekStart(int32 Night);  // 1, 8, 15, 22
 SIGNAL47_API int32 DebtSpendsInWeek(const FBook& B,int32 Night);
 SIGNAL47_API float DebtDue(const FBook& B,int32 Night); // the debt as it stands on Night (decayed; 0 under DebtDrop)
 SIGNAL47_API void DecayDebt(FBook& B,int32 Night);     // a new night: the debt as DebtDue says; last night's spend cleared
 // Adds one kind's debt on Night (Act -1 and Metres 0: the place unknown, the last known kept). Out: what was added (0: nothing).
 SIGNAL47_API float AddDebt(FBook& B,int32 Night,uint8 Kind,int32 Act,double Deg,double Metres);
 // What the night that ended says of retreat (one EDebt bit or 0): bHookShown the lure's hook act came; bWatched from its start; bQuiet
 // a cryptid's quiet night; OutAct the act avoided.
 SIGNAL47_API uint8 RetreatOf(const S47HiveCore::FMind& M,const S47HiveCore::FAct* A,int32 N,bool bLureNight,bool bHookShown,bool bWatched,bool bQuiet,int32& OutAct);
 // May the debt be spent on Night (Week its week, bBarred: see Spent above): OutAmt, bOutSaro.
 SIGNAL47_API bool DebtSpend(const FBook& B,int32 Night,int32 Week,bool bBarred,float& OutAmt,bool& bOutSaro);
 SIGNAL47_API void SpendDebt(FBook& B,int32 Night,float Amount,bool bSaro); // it is spent tonight
 // The hook's boost on the debt's night with its lure let go: 1 none.
 SIGNAL47_API float DebtBoost(float Amount,bool bDanger);
 SIGNAL47_API void LoadDebt(FBook& B,const S47J::FObj& Saved); // (LoadBook; absent keys: no debt)
 SIGNAL47_API void SaveDebt(const FBook& B,const S47J::FObj& O,bool& bAny); // (SaveBook, only with the switch on)
 // LURE-DEBT-20261204: the same, with the kinds behind the debt written or not (bWhy; SaveDebt: LureDebtOn()). Pure.
 SIGNAL47_API void SaveDebtWith(const FBook& B,const S47J::FObj& O,bool& bAny,bool bWhy);
 // the game
 SIGNAL47_API void DebtNightBegins(int32 Night,bool bBarred);    // PrepareNight: decay, the night watched from its start, barred or not
 SIGNAL47_API bool DebtBarred(int32 Night);                      // ... what PrepareNight said of tonight
 SIGNAL47_API void DebtNightOver(const S47HiveCore::FMind& M);  // S47Hive's EndOf, before EndNight: the night that ended
 SIGNAL47_API void DebtNoteOn(FName Id);                         // a Hive act shown (NoteShownId; None: a dread beat out on the land)
 SIGNAL47_API void DebtStep(US47Main* M,FS47FreeformSession& S,int32 Night,double Clock,bool bPass); // StepGame: the field watch
 SIGNAL47_API void DebtStop();
 SIGNAL47_API void NoteDebtSpent(int32 Night,float Amount,bool bSaro,int32 Act); // OnPlan: SpendDebt on the live book, logged, journal
 SIGNAL47_API bool DebtSelfTest(TArray<FString>& Lines);

 // LURE-DEBT-20261204 (s47.hive.LureDebt, NattForNatt/PLAN.md 4; needs s47.hive.RetreatDebt): the debt made felt. 1:
 //   Missed    a night watched from its start where an act out on the land came or was announced, and the gaze log has lines for
 //             tonight's things away from the station but every one "missed" (none seen or glimpsed): DebtMissed (only when RetreatOf
 //             found no other kind; at most 1 a night as ever; two such nights running reach a spend).
 //   Aimed     a stayed-home or missed night takes the bearing and distance of the act avoided from tonight's emissions (before: no
 //             place, the last aim kept), so the next lure points where the player did not go.
 //   Nearer    the debt's lure (a place, not the yard) points DebtPullM in: 1 - DebtPullK x the amount of what it was, at least
 //             DebtPullMinF of it, never nearer than DebtPullFloorM (or the old distance, if that was nearer). The circle, the arrival
 //             and its trace are there. Every hook rule as before: the act's own hours, 22:00 and night 5, the loud slots, no lure from 28.
 //             The pulled point must still be a leak's place (S47Crosstalk::LeakFits), else the old distance.
 //   Told      the debt's lure on the air leaves one more dry OPS console line: "RX UNSCHED  BRG 140  RETURNED  2.1 KM, WAS 3.4"
 //             (no WAS when it was not brought DebtPulledM nearer; the yard: "RX UNSCHED  BRG ---  RETURNED  OVERHEAD"), and its CROSSTALK
 //             record says it came back, by what made the debt (a lure let go, a field turned back from, a place never gone to), and
 //             "nearer" only when it was pulled. Both read only the emission's own stamp (FS47HiveEmission::DebtWhy), never the live book.
 //   Logged    "S47: hive debt: ..." lines; journal "t":"debt" with "pulled".
 // 0: exactly as RetreatDebt alone (no missed kind, no aim from the emissions, the old distance, no extra line or words).
 inline constexpr uint8 DebtMissedBit=8;
 inline constexpr float DebtMissed=.5f,DebtPullK=.25f,DebtPullMinF=.35f;
 inline constexpr double DebtPullFloorM=600.,DebtPulledM=100.;
 SIGNAL47_API bool LureDebtOn();
 SIGNAL47_API void SetLureDebtForTest(int32 On); // -1 gives the switch back
 // pure: the missed kind (bOn the switch; Kind what RetreatOf said; Act the land act it found; Seen and Missed tonight's gaze lines away from SARO)
 SIGNAL47_API uint8 MissedOf(bool bOn,uint8 Kind,int32 Act,bool bWatched,int32 Seen,int32 Missed);
 // pure: where the debt's lure points (Metres the place avoided; Amount the debt spent); bOn false: Metres as it was
 SIGNAL47_API double DebtPullM(bool bOn,float Amount,double Metres);
 // ... and as the game points it: the pulled point a leak's place (LeakFits), else Metres
 SIGNAL47_API double DebtAimM(bool bOn,float Amount,double Deg,double Metres);
 SIGNAL47_API bool DebtPulled(double NowM,double WasM); // brought at least DebtPulledM nearer
 // pure: the OPS console line (bSaro the yard; bPulled: with WAS) and the record's words (Why: EDebt bits) for the debt's lure
 SIGNAL47_API FString DebtOpsLine(bool bSaro,double Deg,double NowM,double WasM,bool bPulled);
 SIGNAL47_API FString DebtRecordWords(bool bSaro,uint8 Why,bool bPulled);
 // pure: E is the debt's lure (its stamp): its line and its words; false otherwise (never stamped with the switch 0)
 SIGNAL47_API bool DebtToldFor(const FS47HiveEmission& E,FString* OutOps,FString* OutWords);

 // SPINE-DEBT-20261205 (s47.hive.SpineDebt, RANKING-3 N-25; needs s47.hive.LureDebt): a spine row or spine beat the player never met
 // (pencilled missed at its place: S47Happenings MissSpineRow, MissSpineBeat) is a place never gone to. 1:
 //   Added     nights 8-26 (week 1 never), DebtSpine (.75) of kind DebtSpineBit, aimed at the missed place's bearing and distance from
 //             SARO, the act none. A row with no place (the cow that never came down), or a place nearer SARO than a leak may be
 //             (LeakMinM: the array, the yard, room 6) adds nothing. At most DebtNightMax a night with every other kind, never over DebtCap.
 //   Spent     as every debt (the next night of weeks 2-4, the usual bars and weekly three); its lure on the missed place's bearing,
 //             pulled in by the amount (never under DebtPullFloorM), OPS "RETURNED", the record "the bearing I never went to".
 //   Not home  a debt that carries a spine miss is never spent as the craft over SARO's yard, however high the stacked debts stand:
 //             the place comes after the player, nearer on its own bearing, not to the door (DebtSpend).
 // 0: exactly as LureDebt alone (no spine kind added, the yard as before).
 inline constexpr uint8 DebtSpineBit=16;
 inline constexpr float DebtSpine=.75f;
 SIGNAL47_API bool SpineDebtOn();
 SIGNAL47_API void SetSpineDebtForTest(int32 On); // -1 gives the switch back
 // pure: the spine miss at road-local X,Z added to B (0: nothing, the place too near SARO or no place, the night out of range, the switch 0)
 SIGNAL47_API float AddSpineDebt(FBook& B,int32 Night,double X,double Z);
 // the game's: logged and in the journal (S47Happenings::MissSpineRow, MissSpineBeat)
 SIGNAL47_API void DebtNoteSpineMissed(int32 Night,double X,double Z);
}
