#pragma once
#include "CoreMinimal.h"
class AS47Web;
class UStaticMesh;

// FAB-1123B (Tom, 23 November 2026, of his Fab download: «bruk dem»; list B of USE_PLAN in scratch-bm/fab-20261123, M6): the office kit
// and the dressing, and the gas station's pump. Licensed: under /Game/Licensed/Fab20261123/Meshes (SM_Fab1123_<Role>), never in Git;
// prepared by Tools/fab20261123/prepare.py B and imported by its run_import.sh B.
//  - every piece but the pump is a catalogue row fab1123b<Role> (Config/Props/catalogue.json) and stands where S47Props places it from
//    Config/Props/fab1123b_town.json, fab1123b_road.json and fab1123b_saro.json (cat:<row>, load-if-present: without the pack nothing
//    stands): the sheriff's dispatch (a spare chair, a fan on the credenza, a coiled radio cable by the rack), its lobby (a jointed lamp
//    and files on the clerk desk, a map roll and a calendar block on the file cabinets), its corridor (a felt pinboard, a radiator under
//    the street window), its front stoop (a trash can), the sidewalk (a fire alarm call box) and its back yard (a tarp); the Feed &
//    Seed's office (a radiator under the window, a visitor's chair), packing table (toolbox, hand tools, wire spool), bay (a power cable
//    on the pallets), store (cement sacks by the drums), veranda (a newspaper, a crushed can), street (a collection mailbox) and back wall (an
//    electrical box); an electrical cabinet inside the substation's fence; a rusty wheel behind the gas station; a pinboard in SARO's
//    corridor. Each spot was checked against the building's contract (no door's way, loop, furniture, hide, use or NPC spot), and
//    SelfTest checks the same. The filing cabinet and the drawer unit wait for Tom's try of the records room's hide; the desk, the
//    shelf and the metal table are imported and catalogued but not placed (README in Tools/fab20261123).
//  - the pump: s47.look.Fab1123Pump 1 draws the FAB pump on Tom's Tripo pump's foot, turned to the same side and scaled to its height,
//    the Tripo pump hidden from sight (its collision and the meters, the use and the sale stay as they are); 0 (the default, Tom's
//    choice) leaves the Tripo pump.
// s47.look.Fab1123B: 1 (default) every piece shows and its walk box blocks, 0 hidden and out of the walk, at once either way.
// The B list's pictures from 0.9.189 (23 November), each behind its own switch, 0 as in 0.9.189: s47.look.Fab1123BSaroOff 1 (default)
// hangs no pinboard in SARO's corridor (its felt stood behind the corridor's paint at z 4.835); s47.look.Fab1123BCementLit 1 (default)
// stands the cement sacks against the store's east wall by the drums, under its lamp, not in the dark corner by the shop door.
// -S47Fab1123Off (list A's flag): as if nothing of the batch were imported. Old saves load: nothing here is saved. The star sky is not
// touched.
namespace S47Fab1123B
{
	/** The gas station's pump (no catalogue row: swapped here, never placed by S47Props). */
	SIGNAL47_API const TCHAR* PumpPath();
	/** The mesh of a role (SM_Fab1123_<Role>), or of the catalogue row fab1123b<Role>. */
	SIGNAL47_API FString MeshPath(const TCHAR* Role);
	/** -S47Fab1123Off. */
	SIGNAL47_API bool Off();
	/** s47.look.Fab1123B 1, not Off, no F10 before picture. Cheap. */
	SIGNAL47_API bool On();
	/** s47.look.Fab1123Pump 1 (0 by default: Tom's Tripo pump), or an F10 picture of the FAB pump; not with Off. Cheap. */
	SIGNAL47_API bool PumpOn();
	/** F10: list B as with s47.look.Fab1123B 0 (bBefore), and the FAB pump whatever its cvar says (bPump). Not saved. */
	SIGNAL47_API void DevBefore(bool bBefore);
	SIGNAL47_API void DevPump(bool bPump);
	/** Every frame (from S47Fab1123::Reconcile): the placed pieces follow On() at once, their walk boxes with them; the pump follows
	 *  PumpOn(). The placements are asked of S47Props' own list (AS47Props::PlacedMesh) every 4 s for a young world's first ten
	 *  minutes until all are held, the Tripo pump by its component's name on W every 4 s until found. No object scan, no allocation
	 *  per frame. */
	SIGNAL47_API void Reconcile(AS47Web* W);
	/** The Tripo pump's top middle, three-space (F10's aim); false until it is found. */
	SIGNAL47_API bool PumpPoint(FVector& OutThree);
	/** Pure: the FAB pump on the Tripo pump's foot (its world box), turned so its front (+Y) looks along Unreal's +X as the Tripo pump's
	 *  meters do, scaled to the Tripo pump's height but no deeper than MaxFrontX (world X, cm: just behind the meter plates, so they and
	 *  their figures stay on its face), within 0.9 and 1.45. */
	SIGNAL47_API FTransform PumpFit(const FBox& Tripo, const FBox& FabLocal, double MaxFrontX, double& OutScale);
	SIGNAL47_API void Report(TArray<FString>& Lines);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
