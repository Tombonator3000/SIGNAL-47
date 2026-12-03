#pragma once
#include "CoreMinimal.h"
#include "S47Hive.h"
#include "S47Json.h"

class US47Main;
class FS47FreeformSession;

// LURES-20261203 (owner, 3 December: «more traps from the aliens over time, if they want to try to lure the player / kidnapping»).
// s47.hive.MoreLures (1; needs s47.alien.Hive). No new mechanic: the Hive's lure (S47HiveCore's bLure, its emission, S47HiveAuthor's hook,
// LoudSlots, HookWaits, RetreatDebt) is the trap; this only makes it come more often as the month goes, and gives it other faces made of
// what the game already has.
//
//   Share     S47HiveCore::MoreLure*: week 1 no lure at all (as before), week 2 some nights, weeks 3-4 clearly more; a lure act's worth
//             rises by the week and takes the place of another act in the same plan (2 to 6 acts as before). The hook asks the night's
//             loud slots as before: refused, the lure leads to the plan's own act. Nothing from night 28 (the finale, the cinema on 29).
//   Faces     a lure night of week 2 on may carry its bait another way (VariantFor; the seed's, the week's, the hook's place):
//     Report       the lure's dry OPS console line is a relayed field report instead ("FIELD RPT  LIGHTS LOW  BRG 212  1.3 MI  OBS SARO").
//                  Tell: the observer is the station itself, which reported nothing, and the line is stamped at the minute its act is
//                  due, still ahead of the clock. Going: the uncaught lure's wide circle and its waiting hook (HookWaits) as before.
//     TruckWakes   weeks 3-4, from 22:00, with the player at SARO and the truck parked there: the headlights come on by themselves and
//                  beat once a second (the lure's own key: too regular), the CB's switch clicks in the cab. Tell: that beat. Going: at
//                  the truck or in it while it beats (the lure taken: Caught, its hook comes as a planned beat would, by its own gates).
//                  Staying: the lamps burn out their time and the battery is low: the next key turn stalls once (US47World::bKeyStall,
//                  armed by this module's own owed flag only at the truck with nothing else on, never over another owner's; it lapses
//                  at 08:00). Never with the truck idling, its lamps on, the player in or near it, or the truck away from SARO.
//     OpenChannel  from 22:00, the player in the SARO building with the walkie on channel 1 (in hand, or on the desk near): the channel
//                  opens three times on nobody (FS47FieldRadio::EmptyHiss), exactly OpenGapS apart, with no two-tone call before it.
//                  Tell: no call first, and the gaps never vary. Going: walking out of the building through a door into the yard
//                  while its window is open (on foot, the same area, no jump: not the roof, a load or a taking) counts Caught.
//                  Never with a panel open or the set already busy (another hiss, a message).
//                  Staying: let go (Ignored: the retreat debt the next night, S47HiveDebt).
//   Never     an abduction forced: only the hook's chance moves, within BoostMax / DangerMax; FS47Taken::Gate, Tom's 22:00 / night-5 rule
//             (HookLure, HookAct), SARO safer and the cinema's night 29 are untouched. No new spoken line: the faces have no voice.
// Logged "S47: lures: ...", journal "t":"lure", F10 "Tonight (N)" one line (TonightLine). Saved (FState): a Continue neither shows a face
// again nor loses what came of it; a lure already let go (Ignored) is never made Caught by a face.
// 0: exactly as before (the planner's numbers, the OPS line, nothing in the world).
namespace S47HiveLures
{
	SIGNAL47_API bool On();
	SIGNAL47_API void SetForTest(int32 InOn); // -1 gives the switch back

	enum class EVariant : uint8 { Carrier, Report, TruckWakes, OpenChannel };
	SIGNAL47_API const TCHAR* VariantName(EVariant V);
	SIGNAL47_API const TCHAR* TellOf(EVariant V); // for the log: what the attentive player can learn
	inline constexpr int32 FirstNight = 8, LastNight = 27;
	inline constexpr double FaceFromH = 22.0, FaceUntilH = 27.5; // the world faces: never before 22:00, nothing after 03:30
	inline constexpr double TruckBeatS = 30. * 60., TruckNearM = 6.;  // game seconds the lamps beat; metres from the truck that count
	inline constexpr double OpenGapS = 7.0, OpenWindowS = 45. * 60.; // real seconds between the opens; game seconds the window stays

	// ---- pure ----
	// Tonight's face. bLure: tonight has a lure (the planner's or the author's own); HookWhere: its hook's FAct::Where (0: none).
	SIGNAL47_API EVariant VariantFor(bool bOn, int32 Seed, int32 Night, int32 Week, bool bLure, uint8 HookWhere);
	// The night hour (24 and over past midnight) a world face starts: the lure's own start, never before FaceFromH.
	SIGNAL47_API double FaceHour(int32 Seed, int32 Night, double LureStartH);
	// The report line. Deg/Miles only with bBearing; 47 is never printed.
	SIGNAL47_API FString ReportLine(bool bBearing, double Deg, double Metres);

	// ---- the game ----
	SIGNAL47_API void OnPlan(int32 Night);           // after S47HiveAuthor::OnPlan: tonight's face (logged)
	SIGNAL47_API EVariant Tonight(int32 Night);       // Carrier when off or none planned
	// CROSSTALK's OPS line for an emission (S47Crosstalk): the report's words instead of the dry line's, with the bearing and distance the
	// line would have carried (HiveMark's week four: the player's own). Only the text: the mark's stage, stamp and NoteShown stay the
	// caller's. False: as before.
	SIGNAL47_API bool ReportFor(const FS47HiveEmission& E, int32 Night, bool bBearing, double Deg, double Metres, FString& OutLine);
	// The report's display stamp: the act's due minute (seconds 44, never a 47), ahead of the clock; ActClock 0 or less: Fallback.
	SIGNAL47_API double ReportStamp(double ActClock, double Fallback);
	// ---- saved (in the Hive author's block as "lures"; an older save has none: a fresh night) ----
	struct FState
	{
		int32 Night = 0;          // the face's night
		uint8 Variant = 0;        // EVariant
		bool bStarted = false, bDone = false, bWent = false, bReported = false;
		int32 Opens = 0;
		double StartClock = 0;
		FString Status;
		int32 StallNight = 0;     // the truck's low battery owed on this night (0: none); it lapses at 08:00
	};
	SIGNAL47_API S47J::FObj SaveState(const FState& S); // null: nothing to keep
	SIGNAL47_API FState LoadState(const S47J::FObj& O);
	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& O);
	// The stall is armed only while nothing else is on: no loud act, happening, visit, taking or near contact (pure)
	SIGNAL47_API bool StallMay(bool bBusy, bool bDriving, bool bInCab, bool bAtSaro, double TruckM, bool bKeyStallSet);
	SIGNAL47_API void Step(US47Main* M, FS47FreeformSession& S, double Dt);
	SIGNAL47_API void Stop();
	SIGNAL47_API FString TonightLine(int32 Night);    // F10: "lure: report (tell: ...) shown / went / stayed"; empty: none
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
