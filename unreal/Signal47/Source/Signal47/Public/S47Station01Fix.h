#pragma once

#include "CoreMinimal.h"

class AS47Web;

// SURVEY-01 (Tom, playtest 1 November, Bilde1: «dårligere grafikk og mulig gamle modeller» at Survey Station01). Traced 26 November:
// the hut, the instruments and the archive are the native FieldStation/FieldInstruments kit (S47FieldModels, 29 parts with three LODs,
// installed: "field models ready" in the installed log), but three things round them are still the web version's:
//  - the station's own sand (stationGround, node 1103, and stationCorridorGround, node 1120) keeps its exported MI_W484/MI_W496 with
//    a day-scaled colour (S47MesaRock UnderTable), where SARO's yard has M_S47_DesertGround with its gravel and crust;
//  - the web's low-poly scatter (scatter-block/slab/creo/yucca/grass, nodes 1105-1109: the faceted green blobs and pale lumps in
//    Tom's picture) still stands among Freeform's natural plants and rocks (S47Flora: /Game/DesertPlants, SM_CN_Sandstone_A);
//  - the native kit switches to LOD1/LOD2 by the meshes' own screen sizes, which at the hut's size come early (LOD2 is a third of LOD0).
// s47.look.Station01Fix 1 lays SARO's desert ground on the station's sand (the seam apron follows, S47StationSeam::Sync), hides the
// web scatter (and its line-of-sight collision) while Freeform's natural flora stands, and holds the station's native parts at LOD0. 0 (default): exactly as before;
// every change is given back when it goes to 0 again, so the F10 group "Station 01 (SURVEY-01)" can show before and after.
namespace S47Station01Fix
{
	/** From US47Station::Tick before S47StationSeam::Sync; cheap, it looks again twice a second. */
	SIGNAL47_API void Step(AS47Web* Web, double Dt);
	/** s47.look.Station01Fix is on (S47MesaRock then gives the shared desert ground the showers' wet term). */
	SIGNAL47_API bool On();
	/** What the switch has done now, for F10 and the log. */
	SIGNAL47_API FString Describe();
}
