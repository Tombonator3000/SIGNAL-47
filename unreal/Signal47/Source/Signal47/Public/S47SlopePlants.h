#pragma once
#include "CoreMinimal.h"

class AS47Web;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// SLOPEPLANTS-20261201 (Tom's Desert Cliffs pictures: dark junipers dotted over every slope and bench). One-seed juniper, creosote,
// mormon tea, banana yucca and grama on the range's hills and far slopes (SM_FF_Range) and on the mesas (S47Mesas), where the slopes
// were bare. Our own procedural models (Tools/slopeplants/build_plants.py: opaque, vertex-coloured, three authored LODs, a few hundred
// triangles near and 6-40 far), in /Game/FreeformTerrain/SlopePlants. Where each stands was baked offline from the two meshes' own
// triangles (Tools/slopeplants/bake_slopeplants.py: slope, aspect, height over the plain, the range material's shrub and rock masks):
// Content/FreeformTerrain/slope_plants.bin and .json, in the range's own frame. Nothing on the plain, on the land anyone walks or
// drives (S47OpenLand's rim; inside it only higher up a hill than the player gets), on cliffs or under a mesa.
// One HISM per model on the range's parent with the range's transform, as the mesas, no collision, no navigation, no ray tracing,
// no distance field, no shadow by default (s47.look.SlopePlantsShadow 1: the junipers cast), culled per instance at each kind's
// distance (juniper 9.5 km, creosote 3.2, mormon tea 2.2, yucca 1.7, grama 0.8). The material takes the range's haze from its MID.
// Built a model a frame the first time the range is shown; then only shown, hidden, moved with the range and toned.
// s47.look.SlopePlants 1 (default); 0, -S47SlopePlantsOff on the command line, or low graphics (S47Megaplants::Low): as before (hidden;
// nothing is made while it was never wanted).
namespace S47SlopePlants
{
	bool On();
	/** Every frame from S47FreeformTerrain::Reconcile: Range is the component holding SM_FF_Range (null: no range), RangeMid what it
	 *  draws with (its haze is copied). */
	void Reconcile(AS47Web* W, UStaticMeshComponent* Range, UMaterialInstanceDynamic* RangeMid);
	void Report(const AS47Web* W, TArray<FString>& Lines);
}
