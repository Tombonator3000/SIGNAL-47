#pragma once
#include "CoreMinimal.h"
class AS47Web;
class UMaterialInterface;
class UStaticMesh;
class USceneComponent;
class UTexture;
class UDecalComponent;

// FAB-1116: Tom's Fab/Megascans download of 16 November 2026 (Tools/fab20261116, README there). Licensed: under
// /Game/Licensed/Fab20261116, never in Git (Content/Licensed is ignored; /Game/Licensed is cooked whole). Tom: «spesielt asfalt og
// natur bør brukes». Prepared with Tools/fab20261116/prepare.py, imported by Tom with its import_assets.py. What it does when there:
//  - the ground: M_Fab1116_FreeformGround, the Freeform ground's own graph (freeformterrain/import_ground_relief.py) with the
//    Megascans scans in its layers (gravel coarse, mud eroded as the crust, sand fine as the grain, dirt coarse's height, roughness and
//    normal under the old sand colour), and M_Fab1116_RoadEdge, the road edge made from that copy. Both or neither.
//  - the asphalt: the highway's strips take the real asphalt scan as their surface detail (normal and roughness; the painted
//    highway, its lines and its colour stay), oil stains, an asphalt patch and road debris lie on it as decals, and the lots take
//    M_Fab1116_Asphalt (the whole scan, world-projected).
//  - nature: cluster rocks, rock piles, mud mounds and low cactus round RouteNature's seven outcrops, from their own seeds.
// Whatever is missing or incomplete falls back to what stood there before. -S47Fab1116Off: as if none of it were imported.
namespace S47Fab1116
{
 enum class EMesh : uint8 { ClusterRock, PileRock, Mound, Formation, Cactus, Count };
 SIGNAL47_API const TCHAR* MeshPath(EMesh Mesh);
 // The mesh when this build has it whole (a triangle, a material in every slot, each usable on instances); nullptr otherwise.
 SIGNAL47_API UStaticMesh* Mesh(EMesh Mesh);
 // The ground's copy, only when the road edge's copy is there too (so the edge stays the same soil as the ground under it).
 SIGNAL47_API UMaterialInterface* GroundMaterial();
 SIGNAL47_API UMaterialInterface* RoadEdgeMaterial();
 SIGNAL47_API UMaterialInterface* LotAsphalt();
 SIGNAL47_API UTexture* AsphaltDetail();
 // FAB-WORLD-20261119 (Tom 19 Nov: «bruk fab asfalt så det blir likt over alt med fab»): the decal copy of the lot asphalt
 // (M_Fab1116_AsphaltLot, import_assets.py part 'lot'), for the Caliche street lots, which are decals with a ragged edge.
 SIGNAL47_API UMaterialInterface* LotDecal();
 // A Caliche asphalt street lot (S47Lived's LivedLot_<Id>, old M_Lived_LotAsphalt or its worn copy) takes the scan, its outline from
 // the old lot picture, and FAB patches and oil on it, laid again for its present size and place (S47TownRemodel MoveLot moves
 // it). False, and nothing changed: not an asphalt lot, or the decal copy is not imported (the old lot asphalt stays).
 SIGNAL47_API bool DressLot(AS47Web* W, UDecalComponent* Lot);
 // The old asphalt surfaces on meshes (Caliche's street surface and its tar repairs, the diner's and the motel's lots, the old
 // parking asphalt, the web's lot and station road asphalt) take M_Fab1116_Asphalt, which is world-projected and fits any mesh.
 // Called often (S47RoadEdge::Reconcile); it looks every few seconds and only where an old material still stands. Slots changed.
 SIGNAL47_API int32 DressSurfaces(AS47Web* W);
 // The highway strips (S47RoadEdge's nodes) take the asphalt scan as SurfaceDetailTex. The number of material slots changed.
 SIGNAL47_API int32 DressHighway(AS47Web* W, const int32* Strips, int32 StripCount);
 // Oil, a patch, debris on the highway between Z0 and Z1 (road-local metres), under the road's own node. The number laid.
 SIGNAL47_API int32 AddRoadDecals(AS47Web* W, int32 Parent, double Z0, double Z1);
 // The road decals shown while the road edge is (S47RoadEdge::Reconcile) and the road's own node is visible.
 SIGNAL47_API void ShowRoadDecals(bool bOn);
 // Where a road decal goes (pure, for the self test): road-local x, z, the decal kind, its yaw. False: none at this slot.
 struct FRoadDecal { double X = 0, Z = 0, Yaw = 0, Length = 1, Width = 1; int32 Kind = 0; };
 SIGNAL47_API TArray<FRoadDecal> RoadDecalPlan(double Z0, double Z1);
 // Patches and oil on a lot (pure): X along the frontage, Z out to the road, metres from its centre, within the half sizes.
 SIGNAL47_API TArray<FRoadDecal> LotRepairPlan(double HalfAlong, double HalfOut, uint32 Seed);
 // ROAD-EDGE-20261107-02 (s47.look.RoadEdge2, S47RoadEdge): the decals of a plan made elsewhere (gravel where cars pull off the
 // highway and where a dirt road comes in, oil where a car stands), under Parent, on the highway's top (its shoulder and verge too).
 // Kind as RoadDecalPlan's: 0 oil, 1 large oil, 2 patch, 3 debris. Laid hidden and added to Out for the caller to show; ShowRoadDecals
 // leaves them alone. The number laid: 0 without the Megascans decals.
 SIGNAL47_API int32 LayRoadDecals(AS47Web* W, int32 Parent, const TArray<FRoadDecal>& Plan, TArray<TWeakObjectPtr<UDecalComponent>>& Out);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
