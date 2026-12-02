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
// WalkieEcho, TruckPulse, FalseRelief, AheadNote. A new beat adds a row to Defs (S47Dread30.cpp) and its switch.
// DREAD-WIRE-20261202: every beat keeps its own gates (week, night, place) and ANDs them with Want (S47Dread30::Allow); with
// s47.dread.Ledger 0 the own gates alone decide, as before the ledger. Week-bound beats (NightOperator: logon w2, take w3, window w4;
// FalseRelief w3/w4; EmptyChair first/second) pass their own form to Did, not Want's OutVariant. QuietGap and GapTape are
// consequences of a taking: Record, no Want.
//
// Saved in the Freeform save under the predecessor's object, key "dread" (optional: an older save starts with an empty ledger). A ledger
// with content is saved as it is even with s47.dread.Ledger 0, so switching it on later never repeats a variant.
// s47.dread.Ledger 0: Want is always false; beats that had their own gates before the ledger (all but WrongCall and WalkieEcho) then
// come by those alone, as before (S47Dread30::Allow), and nothing is recorded.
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
	SIGNAL47_API const FDef* DefOf(FName Beat);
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
	};

	// The pure ledger: the tests run thirty nights on one; the game keeps one (Live).
	class SIGNAL47_API FLedger
	{
	public:
		TArray<FDone> Done;
		int32 PlanNight = 0;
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
		// Written for this week and not yet had in it (and still something left to give).
		bool Due(const FDef& D, int32 Night) const;
		int32 DoneInWeek(FName Beat, int32 Week) const;
		bool Used(FName Beat, int32 Variant) const;
		bool LieDue(FName Beat, int32 Night) const;
		static bool NightBarred(int32 Night, int32 TakenOn, FName Beat);
		S47J::FObj Save() const;
		void Load(const S47J::FObj& O);
		void Reserve(int32 Night, FName Beat);
		void Release(FName Beat);
		int32 HeldOn(int32 Night, FName Except) const;
		void Reset() { Done.Reset(); Plan.Reset(); Holds.Reset(); PlanNight = 0; AskedNight = 0; }
	};

	SIGNAL47_API bool On(); // s47.dread.Ledger
	// The beat's own switch, s47.dread.<Beat>: false when it does not exist or is 0.
	SIGNAL47_API bool BeatOn(FName Beat);
	// The game's ledger (one per process; Load/Reset at a game's start).
	SIGNAL47_API FLedger& Live();
	SIGNAL47_API FIn InFor(const FS47FreeformSession& F);
	SIGNAL47_API bool Want(const FS47FreeformSession& F, FName Beat, int32& OutVariant, bool* bOutLie = nullptr);
	SIGNAL47_API void Did(FName Beat, int32 Variant, bool bLie = false);
	// DREAD-WIRE-20261202: Want judged at another hour (Hour < 0: now) with another earliest hour: the night operator's logon and take
	// by the hour the player LEFT SARO, the lights at any dark hour (neither is near contact: Tom's 22:00 gate is for that).
	SIGNAL47_API bool WantAt(const FS47FreeformSession& F, FName Beat, int32& OutVariant, double Hour, double MinHour);
	// Hold the night's slot from the moment a beat begins until it is recorded (Did/Record) or Released (broken off), so a beat that
	// plays out over time never takes the night over its cap. Not saved; nothing with s47.dread.Ledger 0.
	SIGNAL47_API void Reserve(FName Beat);
	SIGNAL47_API void Release(FName Beat);
	// DREAD-WIRE-20261202: a beat that happened on a given night (a consequence at the taking, or a beat finished later than asked, as
	// the lights coming back). Nothing with s47.dread.Ledger 0 (the save stays as before).
	SIGNAL47_API void Record(int32 Night, FName Beat, int32 Variant, bool bLie = false);
	// The call sites' rule (pure): the beat's own gates AND the ledger; with the ledger off the own gates alone, and Ask (which draws the
	// night's plan) is only called when the own gates already hold and the ledger is on.
	inline bool Allow(bool bOwn, bool bLedger, TFunctionRef<bool()> Ask) { return bOwn && (!bLedger || Ask()); }
	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& O);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
