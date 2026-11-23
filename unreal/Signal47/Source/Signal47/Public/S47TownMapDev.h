#pragma once

#include "CoreMinimal.h"
#include "S47TownMap.h"

class US47Main;
class FS47DevEvents;

// PCG-CALICHE-20261123, the F10 group "Town map (M4)" (Docs/Design/World/PCG_Caliche/PLAN.md, "Slik redigerer Tom"). Dev only: nothing
// here runs on its own, and every line says "off" while s47.townmap.Enable is 0. Nothing is saved with the game.
//
//   markers          the map's points as magenta crosses with their ids (the look of S47DirectorMarks::Draw), the picked one yellow
//   pick nearest     the point nearest the player (road, lot, terrace, stair end, wall, footprint corner) becomes the one the next lines move
//   move             the picked point 0.5 m or 0.1 m forward, back, left or right of where the player looks (map axes: x east, z south)
//   raise / lower    the level of the picked point: a terrace point moves its terrace's top, a road or wall point its own height
//   regenerate       s47.townmap.Regen <place>: the place built again from its JSON (the tools run again), the player stays where she stands
//   write map        the edits back into Config/TownMap/<place>.json, a developer run only (the first write of a session keeps a backup in
//                    Saved/TownMap/backup); the file is patched, so everything the editor does not know stays as it was
//   check place      S47TownWalk::Check: PASS or FAIL for each rule, the failing ids in the log ("S47 TOWNMAP FAIL: ...")
//   shots            the place's first road up and down, terrace, stair, building and wall, each by day and by night, for the pictures
//                    (-S47DevSweep=<dir> takes a picture of each as it is shown)
//
// An edit lives in the plan until it is written; "Regenerate place" in a developer run writes it first (with the backup), because the
// map lane's loader reads the file. A run that is not a developer run edits nothing and Regenerate only reloads the file.
namespace S47TownMapDev
{
	enum class EKind : uint8 { Road, Lot, Terrace, StairFrom, StairTo, Wall, Building };

	/** One editable point of the map. Index is its place in the element's list (a stair's two ends are StairFrom and StairTo, index 0). */
	struct FPoint
	{
		EKind Kind = EKind::Road;
		FString Id, Label;                   // Label "road:main#3"
		int32 Index = 0;
		double X = 0, Z = 0, Y = 0;          // road-local metres; Y the height it stands at (given, or the ground's)
		bool bHasY = false;                  // the map gives it a height (roads, walls)
	};

	// ---- pure (tested) ----
	/** Every point of the map, in a fixed order (roads, lots, terraces, stairs, walls, buildings). */
	SIGNAL47_API void ListPoints(const FS47TownMapData& Map, TArray<FPoint>& Out);
	/** The index of the point nearest (X, Z), or -1 when there is none (or farther than MaxDist). */
	SIGNAL47_API int32 Nearest(const TArray<FPoint>& Points, double X, double Z, double MaxDist = 1.0e9);
	/** Moves the point by (DX, DZ). False: no such point. */
	SIGNAL47_API bool MovePoint(FS47TownMapData& Map, const FPoint& P, double DX, double DZ);
	/** Raises the point's level by DY (negative lowers). Said: what moved, or why not. */
	SIGNAL47_API bool RaiseLevel(FS47TownMapData& Map, const FPoint& P, double DY, FString& Said);
	/** The map's JSON text with the coordinates of the edited map put in (points, polygons, stairs' ends, terraces' tops, by element id). Everything else stays. */
	SIGNAL47_API bool PatchJson(const FString& Text, const FS47TownMapData& Map, FString& OutText, FString& Err);

	// ---- the F10 group; one call in FS47DevFreeform::AddEntries ----
	SIGNAL47_API void Add(FS47DevEvents& E, US47Main* M);
	/** How a shot line walks the player to the road's land first (set by FS47DevFreeform with its Go): the road-local eye and look point, then Then. Unset: the shot asks to be there first. */
	using FStager = TFunction<void(const FVector2D& Eye, const FVector2D& Look, TFunction<void()> Then)>;
	SIGNAL47_API void SetStager(FStager In);

	/** s47.townmap.Regen <place>: build the place again. Said: the line for the log. False: not done (Said says why). */
	SIGNAL47_API bool Regen(US47Main* M, const FString& Place, FString& Said);
	/** Writes the plan's map back to its JSON (a developer run only). */
	SIGNAL47_API bool WriteMap(US47Main* M, const FString& Place, FString& Said);

	/** Lines "PASS/FAIL TOWNMAPDEV: ...". Console s47.townmap.DevTest. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
