#pragma once

#include "CoreMinimal.h"

class AS47Web;

// WORLD-01 (Tom's playtest 1 November, Bilde2: "store svarte felter ved veien"): STATION 01's own land (Station01.ts Terrain) is sunk
// 0.7 m under the road's piece of ground it shows round the last of the track (corridors.ts stationCorridorGround, STATION_PATCH),
// in a rectangle grown 2 m past it, so the two never fight. The piece itself ends on the road's grid lines inside that rectangle
// (road x -590 and -190, z 430 and 610), and the station's grid sinks at its own next line out. Between the two lies an open trench
// up to 0.7 m deep: from the pad by the gate it is a black band across the ground 5 to 10 m down the track, the lip of the road's
// piece with the shadowed sunk land under it, and the same along the piece's other three edges (85 to 100 m north and south of the
// hut, 440 m east). Measured in the exported meshes (geo_006 g773, g783): at the gate the station's land goes from -0.15 at its line
// z 40 to -0.84 at z 44, and the road's piece starts at z 44.4 at -0.14.
//
// The apron: one mesh made at run time over the trench all round, from the road's piece (tucked 4 cm under it) to the first line of
// the station's grid that was not sunk (tucked under it again), with the station ground's own material. Its heights are read off the
// two drawn meshes themselves (a ray down each), so it meets them exactly; under the track's gravel it keeps 3 cm below. Walking and
// driving over it go by what is drawn: FloorAt, the higher of the apron and the station's land. s47.StationSeam 0: the trench as before.
namespace S47StationSeam
{
	/** Once per world (US47World::EnsureLegs): reads the station's ground, the road's piece and the track's gravel, makes the apron
	 *  under STATION 01's group. Without any of them nothing is made and the floor stays as it was, with one line in the log. */
	SIGNAL47_API void Ensure(AS47Web* Web);
	/** Cheap, every frame from US47Station::Tick: the apron follows the station ground's material (S47MesaRock gives it its own
	 *  instance for the day's tone a moment after the start) and s47.StationSeam. Allocates nothing. */
	SIGNAL47_API void Sync(AS47Web* Web);
	/** The ground drawn over the trench at a world (three) point, in metres, for the walker and the truck (FS47StationDrive::Height).
	 *  False off the apron, before it is made, or with s47.StationSeam 0. */
	SIGNAL47_API bool FloorAt(double X, double Z, double& OutY);
	/** One line: whether it is made, its size and where it ends, for F10 and the log. */
	SIGNAL47_API FString Describe();
	/** Off for as long as this lives (FloorAt says no), for a check that compares against the web version's numbers while a game may
	 *  be running (S47Drive::SelfTest), as S47Relief::FSuspend. */
	struct SIGNAL47_API FSuspend
	{
		FSuspend();
		~FSuspend();
		FSuspend(const FSuspend&) = delete;
		FSuspend& operator=(const FSuspend&) = delete;
	private:
		bool bWas;
	};
}
