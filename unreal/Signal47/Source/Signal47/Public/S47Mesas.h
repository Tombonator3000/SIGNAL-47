#pragma once
#include "CoreMinimal.h"

class AS47Web;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// MESAS-20261201 (Tom 1 Dec: «i alle fall få inn noen mesaer, og ikke bare runde fjellhauger»; his pictures were RealBiomes' Desert
// Cliffs, which we do not buy). Five mesas, a butte and a spire round Freeform's land, 4 to 11 km out, where they stand clear of the
// near hills from SARO, the highway and Caliche: basalt-capped to the north and west of the road, pale sandstone over red beds to the
// south and west. One Nanite mesh (SM_S47_Mesas, Tools/mesas/build_mesas.py, all of it made there) in the range's own frame, on the
// range's parent with the range's transform, its material (M_S47_Mesa, Tools/mesas/import_mesas.py) taking the range's haze, tint and
// shrubs from the range's MID, so the apron is the same land as the range round it. Every part of it stands at least 0.9 km outside
// the open land's rim (S47OpenLand), so nothing of it is walked or driven to and it needs neither collision nor a height table.
// No shadow (a kilometre's mesa would shade the plain), no ray tracing, no distance field, as the range.
// s47.look.Mesas 1 (default) shows them with the range; 0, or -S47MesasOff on the command line, is exactly as before (nothing made).
namespace S47Mesas
{
	bool On();
	/** Every frame from S47FreeformTerrain::Reconcile: Range is the component holding SM_FF_Range (null: no range), RangeMid what it
	 *  draws with. Made once, the first time it is wanted; then shown, hidden and toned. */
	void Reconcile(AS47Web* W, UStaticMeshComponent* Range, UMaterialInstanceDynamic* RangeMid);
	void Report(const AS47Web* W, TArray<FString>& Lines);
	/** NATURE-20261201 (S47Nature): the mesas' component and their own MID once made (null before or without them). */
	UStaticMeshComponent* Component();
	UMaterialInstanceDynamic* OwnMid();
}
