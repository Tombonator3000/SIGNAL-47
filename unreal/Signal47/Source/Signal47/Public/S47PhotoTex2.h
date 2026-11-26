#pragma once
#include "CoreMinimal.h"
class AS47Web;
class UWorld;

// TEXTURES-PHOTO-20261112, the second round (s47.look.PhotoTex2, default 1): Tom's ChatGPT base-colour pictures for the farm's barn boards, the
// substation's pad and gravel, the motel's pool deck, the school's VCT floor and chalkboards, the Alderete house's plank floors (V2) and the
// one-storey house's planks, linoleum and inside plaster (V1, s47.FarmV2 0), as material instances of the web's lit master (/Game/PhotoTex2/Materials/MI_PT2_<Name>,
// made by ArtSource/photo_tex2_import.py from photo_tex.py pt2's bake). The instance goes on each slot where the old material stands (or an
// instance of it), and the old material goes back when the cvar is 0, so that the before and after are one switch. An instance that is not in
// the build leaves its old material alone; a slot the instance's master cannot be used on (instanced or Nanite meshes it is not marked for) is
// left too. Called often (S47RoadEdge::Reconcile beside S47Fab1116::DressSurfaces); it looks every few seconds, at once when the cvar changes.
// Returns the slots changed by this call.
namespace S47PhotoTex2
{
	SIGNAL47_API int32 Dress(AS47Web* W);
	// The next Dress looks at once (an F10 line that has just put the player somewhere new), not in 4 or 30 s.
	SIGNAL47_API void Kick();
	// The old material path and the instance that replaces it (the table, for the self-test and the report).
	SIGNAL47_API int32 RowCount();
	// One line per row for the F10 lines and the log: how many slots in this world wear the old material and how many the picture.
	SIGNAL47_API void Report(UWorld* World, TArray<FString>& Lines);
}
