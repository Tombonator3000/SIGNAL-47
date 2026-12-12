#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

class FS47FreeformSession;

// DREAD-LEDGER-20261202 (FELT-0212 slice D, horror master plan beat 12, s47.dread.Ledger): the one memory the night's signature scares are
// drawn through, so that none comes twice in the same form and the player cannot learn the rules.
//
//   * At most one signature beat a night before week 4 (nights 1-21), two from night 22; never two nights running in weeks 1-2. Which beats a night may have is drawn once, when
//     the first beat asks that night (Tonight), from the beats this build has (a beat is "in the build" when its switch s47.dread.<Beat>
//     exists and is above 0), and kept: a Continue draws the same night again.
//   * Each beat has a fixed set of variants (Defs). A variant is drawn without replacement and saved; a beat with none left is never
//     planned again (except its one lie, below).
//   * Never: before night 5, with ONE exception: WrongCall's Opening on night 3 (the week-1 empty ring: a harmless false alarm, no voice,
//     no contact, only the sheet's INCOMING line). Never before
//     22:00 (Tom 17 Nov: near contact rare before 22 and from night 5), on the night of or after a taking (FS47Aftermath::TakenOn), on the
//     authored nights 25 and 27; WrongCall not on 26 either (night 27's eve). Per-beat caps a week (WrongCall: once).
//   * Cue inversion: a beat that has really happened (not a lie) in one week may be asked once in a later week as a lie: the learned cue
//     comes and the thing does not, or the thing comes without its cue. Want says so with bOutLie; the caller decides what the lie is.
//
// API for the beats (every slice calls these; nothing else is needed):
//   bool S47Dread30::Want(const FS47FreeformSession& F, FName Beat, int32& OutVariant, bool* bOutLie = nullptr)
//      True: Beat may happen now, as OutVariant (0 .. Variants-1, or Opening / Lie). Asking does not spend anything: ask as often as you
//      like, and only call Did when it really happened.
//   void S47Dread30::Did(FName Beat, int32 Variant, bool bLie = false)
//      It happened (on the night last asked). Spends the variant, counts the night's budget and the week's cap, and is saved.
//   S47Dread30::Week(Night)  1..4 (nights 22-30 are all week 4).
// The beats' names (FName, case does not matter): WrongCall, GapTape, ArrayFaces, QuietGap, NightOperator, LightsFail, EmptyChair,
// WalkieEcho, TruckPulse, FalseRelief, AheadNote, NearGap, LampsDie (LIGHT-ROOMS-20261203: switch s47.lamps.ApproachDie, S47NightLights),
// Blink (BLACK-MOMENT-20261204: S47DreadBlink, s47.dread.Blink; in play only with FIn::bBlink), SleepTape (SLEEP-TAPE-20261205, N-35:
// FS47Tape::AfterSleep, s47.dread.SleepTape; in play only with FIn::bSleep, which only AfterSleep sets: never in a night's own plan).
// PlaceGap (N-83: S47Aftermath, s47.dread.PlaceGap; a consequence of a taking, Record on its night in the three after it, never planned).
// BodyWake, BodyWalk, BodyHair, BodyNose, BodyWatch, BodySleep, BodyGlimpse (N-91 BODY-BUDGET-20261205, s47.body.Budget, S47Body.h): a
// body beat told on night T+1 to T+3 after a taking (the echo with N-82, N-86, N-88, N-73, N-87, N-84, the glimpse). Consequences, as
// PlaceGap: Record only, never planned, saved; BodyOn counts them with PlaceGap (the body's budget). They fill the night for the free
// signature beats; a beat the week is written for (Due) does not count them, so the week's press keeps its nights.
// A new beat adds a row to Defs (S47Dread30.cpp) and its switch.
// DREAD-WIRE-20261202: every beat keeps its own gates (week, night, place) and ANDs them with Want (S47Dread30::Allow); with
// s47.dread.Ledger 0 the own gates alone decide, as before the ledger. Week-bound beats (NightOperator: logon w2, take w3, window w4;
// FalseRelief w3/w4; EmptyChair first/second) pass their own form to Did, not Want's OutVariant. QuietGap and GapTape are
// consequences of a taking: Record, no Want.
//
// Saved in the Freeform save under the predecessor's object, key "dread" (optional: an older save starts with an empty ledger). A ledger
// with content is saved as it is even with s47.dread.Ledger 0, so switching it on later never repeats a variant.
// s47.dread.Ledger 0: Want is always false; beats that had their own gates before the ledger (all but WrongCall and WalkieEcho) then
// come by those alone, as before (S47Dread30::Allow), and nothing is recorded.
//
// DREAD-QUIET-20261202 (horror critique round 2, weaknesses 1-4 and 7; scratch-bm/felt-20261202/horror-critique2.md): the player is to
// be frightened, not informed. Three switches here, each 1 by default and 0 = exactly as before:
//   s47.dread.Quiet      the beats do not explain themselves and never pay (the beats' own files read Quiet()); ArrayFaces at most
//                        three times a game (GameCap).
//   s47.dread.Rhythm     no metronome: week 2 a seed-drawn silence of one to three nights after each signature night, never the same
//                        one-night gap twice running (no 8, 10, 12, 14); week 3 at most QuietWeekNights nights, never three running and
//                        never 1-night gaps twice running, with a planned dead-quiet night (DeadNight); weeks 2 and 3 at most four
//                        signature nights; week 3 written for three beats only (the truck pulse and the empty chair to the free pool,
//                        MustMask). The press stays (the beats written for a week still land unless a taking blocks the week).
//   s47.dread.BigNights  the ledger knows the rest of the game: nothing on a week case's night (the shed's, the church's, the post's,
//                        the field's), on a big night (S47Happenings' rounds), or on the finale's nights 28 to 30 (FinaleFrom).
namespace S47Dread30
{
	constexpr int32 Opening = 90; // WrongCall's week-1 ring (night 3): nobody on the line
	constexpr int32 Lie = 91;     // the learned cue used once as a lie
	constexpr int32 FirstNight = 5, LateHour = 22, AuthoredA = 25, AuthoredB = 27;
	// DREAD-WIRE-20261202: the night's plan keeps two spares after its Cap first choices; a spare may come only from 01:00 (25), when no
	// first choice has had its moment yet (a night drawn for the logon while the player never left SARO is not lost whole).
	constexpr int32 Spares = 2, SpareHour = 25;
	// A beat due in its week (MustWeeks) is drawn before the others, and the week's chance is skipped when the open nights left in the
	// week (by the caps) are within PressSlack of the beats still due: each beat lands in the week it is written for.
	constexpr int32 PressSlack = 2;

	// MustWeeks: bit (w-1) set = the beat is written for week w and is drawn first there until it has come once that week.
	// bLies: the caller has a lie for it (Want may answer Lie); without one the ledger never offers it as a lie.
	// bConsequence: a consequence of a taking (QuietGap, GapTape): it happens AT the taking, by its own gates, never planned, never
	// held back by the ledger (cap, nights, hours); recorded with Record so it fills the night (nothing else after it that night).
	struct FDef { const TCHAR* Beat; int32 MinNight; int32 Variants; int32 PerWeek; uint8 MustWeeks = 0; bool bLies = true; bool bConsequence = false; };
	SIGNAL47_API TArrayView<const FDef> Defs();
	// DREAD-QUIET-20261202 (see above)
	constexpr int32 FinaleFrom = 28, QuietWeekNights = 4;
	SIGNAL47_API bool Quiet();     // s47.dread.Quiet
	SIGNAL47_API bool Rhythm();    // s47.dread.Rhythm
	SIGNAL47_API bool BigNights(); // s47.dread.BigNights
	// The weeks a beat is written for (MustWeeks), with the rhythm on: week 3 has three only.
	SIGNAL47_API uint8 MustMask(const FDef& D, bool bRhythm);
	// At most this many times a game with s47.dread.Quiet (0: no cap): ArrayFaces three (the lie counted).
	SIGNAL47_API int32 GameCap(FName Beat, bool bQuiet);
	// REVIEW-QUIET-20261202: with the rhythm, one signature beat a night in every week (Cap's two from night 22 otherwise); and the near
	// gap is only a candidate with one of the new switches on (all at 0: the ledger exactly as before)
	struct FIn;
	SIGNAL47_API int32 CapFor(const FIn& In, int32 Night);
	SIGNAL47_API bool InPlay(const FIn& In, FName Beat);
	// Week 3's planned dead-quiet night (16 to 20) for a seed.
	SIGNAL47_API int32 DeadNight(int32 Seed);
	// The rhythm's silence after a signature night (Gap: nights between it and the next one; PrevGap the one before, -1 none) may
	// end on a night of week Week: week 2 at least one night between, week 3 none needed but never three running; never a one-night
	// gap twice running; Least: the seed's drawn least (0 when the week presses).
	SIGNAL47_API bool GapOk(int32 Week, int32 Gap, int32 PrevGap, int32 Least);
	// A trace a dread beat leaves (dread_, gap-, gaptape-, ahead-): with s47.dread.Quiet it is kept quietly (no find sound).
	SIGNAL47_API bool QuietTrace(const FString& Id);
	// The game's ledger: the night before Night had no signature beat (true with the ledger or the rhythm off): the 47-minute gap
	// comes after a quiet night (S47Taken), unless week 3 is nearly out.
	SIGNAL47_API bool CalmEve(int32 Night);
	SIGNAL47_API const FDef* DefOf(FName Beat);
	SIGNAL47_API bool IsBodyRow(FName Beat); // N-91: BodyWake .. BodyGlimpse (not PlaceGap)
	SIGNAL47_API int32 Week(int32 Night);
	SIGNAL47_API int32 Cap(int32 Night);

	struct FDone { int32 Night = 0; FName Beat; int32 Variant = 0; bool bLie = false; };

	// What the ledger needs to know of the game now (pure: the tests make their own).
	struct FIn
	{
		bool bOn = true;
		int32 Seed = 0, Night = 1, TakenOn = 0;
		double Hour = 22; // FS47Happenings::NightHour: 8 to 32 (01:00 is 25)
		// DREAD-WIRE-20261202: the earliest hour the beat may be had (LateHour; lower only for beats that are not near contact)
		double MinHour = LateHour;
		TFunction<bool(FName)> Available; // unset: every beat in Defs
		// DREAD-QUIET-20261202: the three switches (all false: as before), and the game's big nights (week cases, big-night rounds)
		bool bQuiet = false, bRhythm = false, bBig = false;
		// BLACK-MOMENT-20261204 (s47.dread.Blink, S47DreadBlink.h): the black moment is a candidate only with this (false: as before)
		bool bBlink = false;
		// SLEEP-TAPE-20261205 (N-35, FS47Tape::AfterSleep): the sleep tape is a candidate only when asked from the rest (false: every other
		// night's plan exactly as without the row)
		bool bSleep = false;
		TFunction<bool(int32)> BigNight;
		// HIVE-AUTHOR-20261203 (s47.hive.Author; S47HiveAuthor): the hive's list tonight (unset: every beat, as before), each beat's rank
		// in it (higher first, after what the week is written for; unset: the seed's order, as before), and a key that moves when the
		// list does (tonight is drawn again while nothing of it has come or is under way: a lure followed out adds the station's beats)
		TFunction<bool(FName)> HiveLists;
		TFunction<float(FName)> HiveRank;
		uint32 HiveKey = 0;
	};

	// The pure ledger: the tests run thirty nights on one; the game keeps one (Live).
	class SIGNAL47_API FLedger
	{
	public:
		TArray<FDone> Done;
		int32 PlanNight = 0;
		uint32 PlanKey = 0; // HIVE-AUTHOR-20261203: the hive's key the plan was drawn under (not saved)
		TArray<FName> Plan;
		// DREAD-WIRE-20261202: slots held tonight by beats that have begun and are recorded later (the window, the lights); not saved
		TArray<FDone> Holds;
		int32 AskedNight = 0;

		bool Want(const FIn& In, FName Beat, int32& OutVariant, bool* bOutLie = nullptr);
		void Did(int32 Night, FName Beat, int32 Variant, bool bLie = false);
		// Tonight's beats (drawn once a night and kept).
		const TArray<FName>& Tonight(const FIn& In);
		int32 DoneOn(int32 Night) const;
		// Signature beats on Night (consequences not counted).
		int32 SignatureOn(int32 Night) const;
		// N-91: the body beats told on Night (the Body* rows and PlaceGap), and the Body* rows alone
		int32 BodyOn(int32 Night) const;
		int32 BodyRowsOn(int32 Night) const;
		bool HadOn(int32 Night, FName Beat) const;
		// Written for this week and not yet had in it (and still something left to give).
		bool Due(const FDef& D, int32 Night, bool bRhythm = false) const;
		int32 DoneInWeek(FName Beat, int32 Week) const;
		bool Used(FName Beat, int32 Variant) const;
		bool LieDue(FName Beat, int32 Night) const;
		static bool NightBarred(int32 Night, int32 TakenOn, FName Beat);
		// DREAD-QUIET-20261202: NightBarred, and with the switches the game's big nights, the finale and the dead-quiet night
		static bool Barred(const FIn& In, int32 Night, FName Beat);
		int32 CountOf(FName Beat) const; // times had in the game (the lie counted, the week-1 ring not)
		// The signature nights before Night, oldest first
		TArray<int32> SignatureNights(int32 Before) const;
		// How many nights' caps the week can still give under the rhythm from In.Night (the press reads it)
		int32 OpenUnderRhythm(const FIn& In) const;
		S47J::FObj Save() const;
		void Load(const S47J::FObj& O);
		void Reserve(int32 Night, FName Beat);
		void Release(FName Beat);
		int32 HeldOn(int32 Night, FName Except) const;
		void Reset() { Done.Reset(); Plan.Reset(); Holds.Reset(); PlanNight = 0; PlanKey = 0; AskedNight = 0; }
	};

	SIGNAL47_API bool On(); // s47.dread.Ledger
	// The beat's own switch, s47.dread.<Beat>: false when it does not exist or is 0.
	SIGNAL47_API bool BeatOn(FName Beat);
	SIGNAL47_API bool BeatOnSlow(FName Beat); // N-39: the lookup by string each call (s47.perf.LedgerCache 0)
	SIGNAL47_API bool LedgerCache(); // N-39 (s47.perf.LedgerCache)
	// The game's ledger (one per process; Load/Reset at a game's start).
	SIGNAL47_API FLedger& Live();
	// AtClock < 0: now; else the night and hour of that clock (SLEEP-TAPE-20261205: a sleep's own night, asked at the waking)
	SIGNAL47_API FIn InFor(const FS47FreeformSession& F, double AtClock = -1);
	// The game's big nights (the week cases' nights, the big night's rounds; from night 5), whatever s47.dread.BigNights says.
	SIGNAL47_API TArray<int32> BigNightsOf(const FS47FreeformSession& F);
	SIGNAL47_API bool Want(const FS47FreeformSession& F, FName Beat, int32& OutVariant, bool* bOutLie = nullptr);
	SIGNAL47_API void Did(FName Beat, int32 Variant, bool bLie = false);
	// DREAD-WIRE-20261202: Want judged at another hour (Hour < 0: now) with another earliest hour: the night operator's logon and take
	// by the hour the player LEFT SARO, the lights at any dark hour (neither is near contact: Tom's 22:00 gate is for that).
	SIGNAL47_API bool WantAt(const FS47FreeformSession& F, FName Beat, int32& OutVariant, double Hour, double MinHour);
	// Hold the night's slot from the moment a beat begins until it is recorded (Did/Record) or Released (broken off), so a beat that
	// plays out over time never takes the night over its cap. Not saved; nothing with s47.dread.Ledger 0.
	SIGNAL47_API void Reserve(FName Beat, bool bAwaitSight = false);
	SIGNAL47_API void Release(FName Beat);
	// DREAD-WIRE-20261202: a beat that happened on a given night (a consequence at the taking, or a beat finished later than asked, as
	// the lights coming back). Nothing with s47.dread.Ledger 0 (the save stays as before).
	SIGNAL47_API void Record(int32 Night, FName Beat, int32 Variant, bool bLie = false);
	SIGNAL47_API void End(FName Beat, const TCHAR* Why = TEXT("over"));
	// The call sites' rule (pure): the beat's own gates AND the ledger; with the ledger off the own gates alone, and Ask (which draws the
	// night's plan) is only called when the own gates already hold and the ledger is on.
	inline bool Allow(bool bOwn, bool bLedger, TFunctionRef<bool()> Ask) { return bOwn && (!bLedger || Ask()); }
	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& O);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
