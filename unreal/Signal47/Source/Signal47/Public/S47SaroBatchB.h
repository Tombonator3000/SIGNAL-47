#pragma once
#include "CoreMinimal.h"

class AS47Web;

// SARO-BATCHB-20261126 (Docs/Design/WEB_MODEL_AUDIT.md section 1, S3/S4/S7): the web models round SARO's lots and yard replaced
// with imported FAB and free assets, all of it visual and without collision (movement stays with the web's colliders, the arrival's
// floor boxes at -0.600 and the yard's flights).
//  - Ground (s47.saro.BatchB.Ground): oil, patches and debris (FAB 16 Nov decals) on the asphalt only, more than 3 m in from its edge
//    and outside SARO-HERO's two foreground boxes; the truck pad's flat top skinned in the FAB concrete slab (MI_Fab1126_ConcreteSlab).
//  - Kerbs (s47.saro.BatchB.Kerbs): the arrival's kerbs (widened from 10 to 16 cm, never onto the walk; the ramp's openings kept) and its
//    wheel stops in the concrete slab with metre-true UVs, the bay lines 10 cm wide instead of 6.5, and the yard's pad railings and
//    the entrance ramp's handrails in galvanised steel (SubstationDetail).
//  - Flora (s47.saro.BatchB.Flora): SARO's ground cover (flora:saro) draws real models in place of the web cards: grass and stalks
//    SM_CN_Grass_A/B, sage SM_CN_Sage_A, stones the FAB rock pile, each scaled to the card's height; the stain cards go.
// s47.saro.BatchB 0 (or a sub-switch 0) puts that part back exactly as it was, live. Whatever is not imported keeps the old part.
// The roof's AC unit (S2) is not here: the unit is part of the annex's metal batch (geo 314), which has no CPU data to cut from.
class UStaticMesh;
namespace S47SaroBatchB
{
 /** DOCK-CONCRETE-20261204: a box in the FAB concrete slab with metre-true UVs (the kerbs' own material and tile), half sizes in cm (UE axes);
  *  nullptr when the slab asset is not there. Its material is the mesh's slot 0. */
 UStaticMesh* ConcreteBox(AS47Web* W, const FVector& HalfCm);
 /** After S47SaroYard::Build (the arrival and the yard are there). Licensed assets are looked for, never assumed. */
 void Build(AS47Web* W);
 /** Per frame after S47SaroYard::Update: the cvars and the area; the railings and the flora are taken once they exist. */
 void Update(AS47Web* W);
 /** Pure: the decal plan stays on the asphalt and out of the hero boxes; the kerbs keep their openings and stay off the walk. */
 bool SelfTest(TArray<FString>& Lines);
}
