#pragma once
#include "CoreMinimal.h"
class AS47Web;
class UDecalComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class UStaticMesh;

// FAB-1123 (Tom, 23 November 2026, of his new Fab download: «bruk dem»): list A of USE_PLAN (scratch-bm/fab-20261123), for M6. Licensed:
// under /Game/Licensed/Fab20261123, never in Git (Content/Licensed is ignored; /Game/Licensed is cooked whole); prepared by
// Tools/fab20261123/prepare.py and imported by its run_import.sh. Where each goes:
//  - three layered cliffs (XL 02, 14 and the long low ledge XL 06) at the range's foot: rows of S47TerrainOwned's own, placed after the
//    old ones so nothing old moves;
//  - the dry cracked mud over the playa east of the Baca lease (land:playa): S47TerrainOwned's 30 m ground tiles, in a soft region;
//  - the coarse mud scan, darker and wet, on the churned mud round the stock tank and the trough (FS47TruckCare's "ff:mud" patches:
//    the same patches as the mud the truck sinks in, only their material);
//  - the gravel dirt road scan on Caliche's gravel lots (S47Lived's and the town sites' M_Lived_LotGravel decals), under the old outline;
//  - the KEEP OUT sign at SARO's walk gate and the HIGH VOLTAGE sign on the substation's fence, catalogue rows (Config/Props) placed by
//    S47Props (load-if-present: without the pack there is no sign);
//  - cactus medium 11 again (the 16 Nov mesh never came in) and the large branch cactus round RouteNature's seven outcrops.
// s47.look.Fab1123: 1 (default) all of it, 0 as before, at once either way. -S47Fab1123Off: as if nothing were imported (no mesh or
// material of it is loaded here; a sign S47Props stood from the catalogue is hidden). Whatever is not in the build leaves what stood
// there. The star sky is not touched.
namespace S47Fab1123
{
	enum class EMesh : uint8 { CliffXL02, CliffXL06, CliffXL14, Cactus11, BranchCactus, SignKeepOut, SignHighVoltage, Count };
	enum class EMat : uint8 { StockMud, Playa, LotGravel, Count };
	SIGNAL47_API const TCHAR* MeshPath(EMesh Mesh);
	SIGNAL47_API const TCHAR* MaterialPath(EMat Mat);
	/** The mesh when this build has it whole (a triangle, a material in every slot usable on instances, and marked for Nanite when the
	 *  mesh is Nanite); nullptr otherwise, and always with -S47Fab1123Off. Asked again it costs nothing. */
	SIGNAL47_API UStaticMesh* Mesh(EMesh Mesh);
	/** The material when it is here and right (the mud a surface marked for instanced meshes, the playa and the lots decals). */
	SIGNAL47_API UMaterialInterface* Material(EMat Mat);
	/** -S47Fab1123Off. */
	SIGNAL47_API bool Off();
	/** The new look is wanted now: not Off, s47.look.Fab1123 1, and no F10 before picture being taken. Cheap: asked every frame. */
	SIGNAL47_API bool On();
	/** F10 before pictures: as with s47.look.Fab1123 0, whatever the cvar says. Not saved. */
	SIGNAL47_API void DevBefore(bool bBefore);
	/** Every frame (S47RoadEdge::Reconcile): the stock tank's mud, the gravel lots, the signs and the cacti follow On(), at once when it
	 *  changes. No object scan: the mud is found by its name on W, the lots are given by DressLot as they are made, the signs are asked
	 *  of S47Props' own list (AS47Props::PlacedMesh) every 4 s for a young world's first ten minutes until both are held. No allocation
	 *  per frame. */
	SIGNAL47_API void Reconcile(AS47Web* W);
	/** A gravel lot just made (S47Lived's and S47TownSites' M_Lived_LotGravel decals): it wears the gravel road scan while On(), the old
	 *  gravel otherwise, and follows the look from then on. Nothing with -S47Fab1123Off or without the pack, or for another decal. */
	SIGNAL47_API void DressLot(AS47Web* W, UDecalComponent* Lot);
	/** A component drawn only with the new look (RouteNature's cacti; the signs are found by their placement). Hidden in game otherwise. */
	SIGNAL47_API void Hold(UPrimitiveComponent* C);
	/** The cliffs S47TerrainOwned stood at the range's foot (road-local foot, height in metres, which mesh), for F10 and the report. */
	struct FCliff { FVector Road = FVector::ZeroVector; double Height = 0; int32 Mesh = 0; };
	SIGNAL47_API void NoteCliffs(const TArray<FCliff>& Cliffs);
	SIGNAL47_API bool NearestCliff(double RoadX, double RoadZ, FCliff& Out);
	/** The playa's cracked mud, road-local metres: its middle (the event place land:playa), its radii and turn, how soft and how torn
	 *  its edge is. */
	struct FPlaya { double X = 900, Z = 500, RadiusX = 64, RadiusZ = 42, TurnDeg = 24, FadeM = 14, TearM = 16, TearSpanM = 60; };
	SIGNAL47_API FPlaya Playa();
	/** The middles of the Tile-metre ground tiles that the playa reaches (pure: S47TerrainOwned lays a decal on each). */
	SIGNAL47_API TArray<FVector2D> PlayaTiles(double Tile);
	SIGNAL47_API void Report(TArray<FString>& Lines);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
