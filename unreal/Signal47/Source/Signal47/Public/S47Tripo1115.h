#pragma once
#include "CoreMinimal.h"
class UObject;
class UStaticMesh;
class UStaticMeshComponent;

// TRIPO-1115: Tom's Tripo export of 15 November 2026 (Docs/Design/World/CattleMutilation/TRIPO_OPPSETT.md and
// Docs/Design/World/TrailerPark/TRIPO_TRAILERHUS.md), made on his paid Tripo plan: private, under /Game/Licensed/Tripo20261115,
// never in Git (Content/Licensed is ignored; /Game/Licensed is cooked whole). Prepared with Tools/tripo20261115/prepare.py and
// imported by Tom with its import_assets.py (README there). Static meshes, pivots on the ground, Unreal centimetres.
//  - Three dead cows: the Hereford takes the Alderete find (S47NinthModel: the same component, in SM_Cow_Abducted's own frame, so
//    the frost, the head and flank proxies, the photograph subjects and the box stay as they were); Angus and Charolais are the cow
//    of the other finds (S47Happenings' "carcass" site), one or the other by the site's own seed. A cow's head is the mesh's -Y.
//  - One single-wide shell for the eight trailer lots (S47TownSites, "trailers"), in the lots' four lengths: the lane end at the
//    mesh's +Y, the door side +X, two door openings 3.2-4.2 and 12.2-13.2 m from the lane end (shut: the lot's box still holds the
//    walker and the truck), a panel slot tinted with the lot's own colour.
// Whatever is missing or incomplete falls back to what stood there before (the old cows, the boxes). -S47Tripo1115Off: as if none.
namespace S47Tripo1115
{
 enum class ECow : uint8 { Hereford, Angus, Charolais };
 SIGNAL47_API const TCHAR* CowPath(ECow Cow);
 // The prop kind S47Happenings draws a dead cow of the other finds with ("deadcow_angus", "deadcow_charolais").
 SIGNAL47_API const TCHAR* DeadCowKind(ECow Cow);
 // Angus or Charolais for a find, from the site's own seed (its place, serial and night): the same cow every time it is drawn.
 SIGNAL47_API ECow CowForSite(const FString& Place, int32 Serial, int32 Night);
 // The single-wide shell for a lot this long (16.5, 18.3, 19.2, 20.1 m), nullptr for any other length.
 SIGNAL47_API const TCHAR* SingleWidePath(double LengthM);
 SIGNAL47_API const TArray<double>& SingleWideLengths();
 // The model when this build has it whole (its package there, loaded, a triangle in LOD 0, a material in every slot); nullptr
 // otherwise. Remembered: asking again each frame costs nothing.
 SIGNAL47_API UStaticMesh* Load(const TCHAR* Path);
 // The shell's panel slot in the lot's colour: the lot's paint over the light grey the lots had (0xc9c5bb gives the panel as
 // Tripo painted it, the darker grey a little darker), as TextureTint on that slot. False: no panel slot to tint.
 SIGNAL47_API FLinearColor PanelTint(uint32 LotColour);
 SIGNAL47_API bool TintPanel(UStaticMeshComponent* Shell, uint32 LotColour, UObject* Outer);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
