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
//   is drawn, it carries one more numbered pencil mark than the player made: a plausible spot 30 to 60 m from their own most used spot
//   (else from where they are), where nothing is planned tonight (clear of every place the hive has an act at: a lie, not a lead). For
//   LieSeconds it is there; the next time the sheet is drawn it is gone. Never explained. 0: the sheet as the player made it.
//
// The printer at nights 29 and 30 (S47DreadPrinter) lists both among the month's rows. Saved under the predecessor's object, key
// "haunt" (optional: an older save starts with nothing counted).
namespace S47SetsQuiet
{
	SIGNAL47_API bool On(); // s47.horror.SetsQuiet
	// First: said the first time in a session (what the player perceives, and the instruction if the old line had one); After: every
	// time after (the instruction alone: «Stay down, lamp off.», «Out of a door, now.»; empty: nothing). Empty First: nothing at all.
	struct FLine { const TCHAR* Old; const TCHAR* First; const TCHAR* After; };
	SIGNAL47_API TArrayView<const FLine> Lines();
	SIGNAL47_API const FLine* Find(const FString& Old);
	// pure: quiet off: Old. Quiet on: a line of the table: First the first time (bSaidBefore false), else After; any other line: Old.
	SIGNAL47_API FString Pick(const FString& Old, bool bQuiet, bool bSaidBefore);
	// the game's: the same, once a session per line
	SIGNAL47_API FString Say(const FString& Old);
	SIGNAL47_API void ResetSession();

	// The all-clear, heard, not said, where a line that said "it has gone" is gone: its steps going off from From, away from the player,
	// slower and fainter until they stop; with bDoor a door shut far off after them; out of doors the night's sounds (the crickets)
	// held still while it goes and then swelling back in. Nothing with the switch off (the old line says it).
	struct FStep { float When = 0; double Out = 0; float Gain = 0; };
	SIGNAL47_API TArray<FStep> RecedeSteps(); // pure: when each step falls, how far past From, how loud
	SIGNAL47_API float AllClearSeconds();     // pure: the last step, and the door after it
	SIGNAL47_API void AllClear(US47Main* M, const FVector& From, bool bIndoors, bool bDoor);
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
	// N-78: the best spot (most seconds, at least SpotLeast) whose ToRoad gives a road-local point; ToRoad false skips it (the next best is tried)
	SIGNAL47_API bool PickHabit(const TArray<FSpot>& Spots, TFunctionRef<bool(const FSpot&, FVector2D&)> ToRoad, FVector2D& OutRoad);
	SIGNAL47_API bool HabitRoadSpot(FVector2D& OutRoad); // N-78: the player's most used spot overall (at least SpotLeast), road-local; false with none
	SIGNAL47_API int32 Habit(const TArray<FSpot>& Spots, const FString& Area); // the most used in this area (at least SpotLeast); INDEX_NONE
	SIGNAL47_API bool WeekFour(int32 Night, double Hour);
	SIGNAL47_API bool WaitMay(bool bOn, bool bDone, int32 Night, double Hour, bool bOnFoot, bool bOutdoors, bool bHeld);
	SIGNAL47_API bool ShowNow(double Dist, bool bInView);
	SIGNAL47_API bool GoneNow(double Dist, bool bSaro, double LookedSecs, bool bInView, double ShownSecs);
	SIGNAL47_API bool LieMay(bool bOn, bool bDone, int32 Night, double Hour);
	// The lie's place (road-local): a plausible spot 30 to 60 m from Near (the player's own most used spot, else where they are), on a
	// bearing from the seed, kept at least LieClearM from every place something is planned tonight (Planned); none clear: the clearest.
	constexpr double LieNearM = 30, LieFarM = 60, LieClearM = 40;
	SIGNAL47_API FVector2D LieSpot(const FVector2D& Near, uint32 Seed, TConstArrayView<FVector2D> Planned);

	// ---------- the game ----------
	SIGNAL47_API void Step(US47Main* M, double Dt);      // from FS47Predecessor::Step
	// The figure standing on the player's spot is FS47Happenings' first-hour figure, borrowed: while it is up, the first hour's photo claim
	// (the barn's hay door, FS47FreeformDirector) must not take it for the barn's.
	SIGNAL47_API bool FigureShown();
	SIGNAL47_API void FillMap(US47Main* M, FS47MapView& V); // from US47Flow's survey sheet, after the player's own marks
	SIGNAL47_API S47J::FObj Save();                       // invalid: nothing to keep
	SIGNAL47_API void Load(US47Main* M, const S47J::FObj& O);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);   // with S47SetsQuiet's and S47DreadPrinter's
}
