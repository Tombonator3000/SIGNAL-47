#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

class US47Main;
struct FS47MapView;

// DREAD-SETS-20261202 (horror critique 2: "frighten, don't inform"). Three things of the round-2 horror critique that are not the ledger's:
//
// s47.horror.SetsQuiet (1), weakness 6: the set pieces no longer say what the creature is doing or thinking. The farm's hiding places, the
//   week cases (the Alderete search, the church, the dish field), the open-land chase and the pump said «It's seen me. Get out of its
//   light.», «It has me. Out. Out of a door, now.», «It has lost me. It is going.» every time. Now a line of that kind is said in what
//   the player can perceive («The light stopped. On me.», «The breathing stopped.»), and only the first time in a session; after that
//   nothing: the sound already played there (the heavy breath in the church, the radio burst in the field, the steps) carries it, as
//   INVASION does since round 1 (s47.inv.SneakQuiet). Some lines become nothing at all even the first time. 0: every line as before.
//
// s47.dread.WaitsThere (1), missing 3: it waits where the player usually is. Out of doors on foot at night, standing still, the player's
//   time is counted on a 6 m grid per area (saved; the busiest 24 cells kept). Once in a game, in week 4 (nights 22 to 28) from 22:00,
//   when the player comes back toward their most used spot (at least SpotLeast seconds stood there) and is still 40 to 140 m off with
//   the spot out of the middle of the view, a small still figure is standing on it (FS47Happenings' figure, the one in the barn's hay
//   door), facing them, and the night's sounds near it are still (an omen source, "script:": not counted as real danger). It never moves.
//   Looked at for a while and then looked away from, or come nearer than 16 m (30 m at SARO: SARO stays safer), it is not there. It
//   counts on the night (FS47Attention +1). 0: nothing counted, nothing stands.
//
// s47.dread.UiLie (1), missing 2: the notebook's survey sheet lies once. In week 4 (nights 22 to 28) from 22:00, the first time the map
//   is drawn, it carries one more numbered pencil mark than the player made: at the place of tonight's first act out there (the hive's
//   plan, FS47Aftermath::AheadPick), else at the player's own most used spot. For LieSeconds it is there; the next time the sheet is
//   drawn it is gone. Never explained. 0: the sheet as the player made it.
//
// The printer at nights 29 and 30 (S47DreadPrinter) lists both among the month's rows. Saved under the predecessor's object, key
// "haunt" (optional: an older save starts with nothing counted).
namespace S47SetsQuiet
{
	SIGNAL47_API bool On(); // s47.horror.SetsQuiet
	struct FLine { const TCHAR* Old; const TCHAR* Felt; }; // Felt empty: nothing at all
	SIGNAL47_API TArrayView<const FLine> Lines();
	SIGNAL47_API const FLine* Find(const FString& Old);
	// pure: quiet off: Old. Quiet on: a line of the table: its Felt the first time (bSaidBefore false), else nothing; any other line: Old.
	SIGNAL47_API FString Pick(const FString& Old, bool bQuiet, bool bSaidBefore);
	// the game's: the same, once a session per line
	SIGNAL47_API FString Say(const FString& Old);
	SIGNAL47_API void ResetSession();
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

namespace S47DreadHaunt
{
	SIGNAL47_API bool WaitsOn(); // s47.dread.WaitsThere
	SIGNAL47_API bool UiLieOn(); // s47.dread.UiLie

	constexpr int32 FirstNight = 22, LastNight = 28, MaxSpots = 24;
	constexpr double FromHour = 22, CountFromHour = 19, CellM = 6, StillMps = .6, SpotLeast = 90;
	constexpr double ShowNearM = 40, ShowFarM = 140, GoneM = 16, GoneSaroM = 30, LookedFor = 1.6, ShownMost = 150;
	constexpr double LieSeconds = 25;

	struct FSpot { FString Area; int32 CX = 0, CZ = 0; double Secs = 0, Y = 0; };

	// ---------- pure ----------
	SIGNAL47_API FIntPoint CellOf(double X, double Z);
	SIGNAL47_API FVector Middle(const FSpot& S); // its cell's middle, three-space of its area, at its ground
	SIGNAL47_API void Count(TArray<FSpot>& Spots, const FString& Area, double X, double Y, double Z, double Secs);
	SIGNAL47_API int32 Habit(const TArray<FSpot>& Spots, const FString& Area); // the most used in this area (at least SpotLeast); INDEX_NONE
	SIGNAL47_API bool WeekFour(int32 Night, double Hour);
	SIGNAL47_API bool WaitMay(bool bOn, bool bDone, int32 Night, double Hour, bool bOnFoot, bool bOutdoors, bool bHeld);
	SIGNAL47_API bool ShowNow(double Dist, bool bInView);
	SIGNAL47_API bool GoneNow(double Dist, bool bSaro, double LookedSecs, bool bInView, double ShownSecs);
	SIGNAL47_API bool LieMay(bool bOn, bool bDone, int32 Night, double Hour);

	// ---------- the game ----------
	SIGNAL47_API void Step(US47Main* M, double Dt);      // from FS47Predecessor::Step
	SIGNAL47_API void FillMap(US47Main* M, FS47MapView& V); // from US47Flow's survey sheet, after the player's own marks
	SIGNAL47_API S47J::FObj Save();                       // invalid: nothing to keep
	SIGNAL47_API void Load(US47Main* M, const S47J::FObj& O);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);   // with S47SetsQuiet's and S47DreadPrinter's
}
