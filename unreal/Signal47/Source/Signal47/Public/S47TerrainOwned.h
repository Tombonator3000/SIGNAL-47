#pragma once
#include "CoreMinimal.h"

class AS47Web;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
struct FS47TerrainOwnedState;

// T16-02 and T16-03 with what we already own (Tom 22 Nov: «Har vi ikke masse fjell og bakke texturer fra fab, Cosmos assets, og gratis
// Unreal assets?»). Freeform only: it lives in S47FreeformTerrain's state and is asked by its Reconcile, every frame, while the relief is on.
//  - The range (s47.look.RangeOwned). The owned 8K sandstone is a scan's own UV atlas (T_Huge_Canyon_Sandstone_Cliff_vcepbapga_8K_*,
//    made for SM_RN_Cliff_A), not a tiling surface: it is used where its UVs hold, on the scanned rocks themselves. A few dozen of them
//    (the sandstone cliff, Tom's FAB layered formation, the outcrop, a boulder, the FAB cluster rock) stand on the lower flanks of the near
//    range, seated on the land, each on ground the walker cannot climb (S47Relief::HillAbove over HillWalkTopM at every corner), so none
//    needs a collider. HISM, no collision, no ray tracing, no distance field, culled by distance. The range's own MID takes a 1986 palette
//    (a dustier, less blue haze that starts further out, warmer bare rock), for TERRAIN-20261107-01's purple ridge over the orange plain;
//    the aerial photograph's colours stay its colours. With Tools/freeformterrain/terrain_owned.py run, mode 3 also gives the range a skin
//    (M_S47_FreeformRangeOwned: the same graph, the sandstone's pattern in a mirrored window on its sides).
//  - The ground round the Alderete farm (s47.look.FarmGround): decals laid straight down over the flats round the yard (30 m tiles), the
//    FAB ground's own graph (M_S47_FarmGroundPatch, made by terrain_owned.py from M_Fab1116_FreeformGround) with much more crust and gravel,
//    in large patches of a 170 m field, so the flats read as crusted pans and gravel washes through the sand, with no tile to count. The
//    soil's tint, the day and the wet are the ground's own (copied from its MID), so the colour is the one soil Tom kept (d150d75d). Laid
//    down, not on a mesh, because under the farm the ground is a different mesh in SARO's terms than in the road's (the corridor's flat
//    piece, the yard's grid, the ring); a face that stands (a post, a stem) takes none of it (the material reads the surface's slope).
// Each falls back to what stood before when its assets are missing. 0 on either cvar gives the look of d179 at once.
namespace S47TerrainOwned
{
	/** s47.look.RangeOwned: 0 as before; 1 (default) the rocks and the palette; 2 the rocks alone; 3 as 1 and the owned skin when built. */
	int32 RangeMode();
	/** s47.look.FarmGround: 0 as before; 1 (default) the FAB gravel and crust patches round the farm (once terrain_owned.py has built them). */
	bool FarmGroundOn();
	/** Every frame from S47FreeformTerrain::Reconcile. Range: the mesas' component that holds SM_FF_Range (null: no range); RangeMid its MID;
	 *  GroundMid the relief's. Builds once, then only shows, hides and tones. No allocation after the build. */
	void Reconcile(AS47Web* W, TSharedPtr<FS47TerrainOwnedState>& State, bool bReliefOn, UStaticMeshComponent* Range, UMaterialInstanceDynamic* RangeMid, UMaterialInstanceDynamic* GroundMid);
	/** The area the world is in now (S47FarmWorld::Reconcile, on every change of area): the patches follow the farm into SARO's, the road's
	 *  and the diner's terms (not the station's quarter-turn). */
	void FollowArea(TSharedPtr<FS47TerrainOwnedState>& State, const FString& Area);
	/** The range's material while the owned skin is on it, else null (S47FreeformTerrain::RangeMid gives this to S47MesaRock's tone). */
	UMaterialInstanceDynamic* RangeSkin(const FS47TerrainOwnedState* State);
	/** The big rock at the range's foot nearest a road-local point: its road-local foot (x, ground y, z) and height in metres. */
	bool NearestFootRock(const FS47TerrainOwnedState* State, double RoadX, double RoadZ, FVector& OutRoad, double& OutHeightM);
	/** F10 before pictures: everything as it was in d179, whatever the cvars say. Not saved; off again when the line ends. */
	void DevBefore(bool bBefore);
	void Report(const FS47TerrainOwnedState* State, TArray<FString>& Lines);
}
