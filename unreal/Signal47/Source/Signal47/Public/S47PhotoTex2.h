#pragma once
#include "CoreMinimal.h"
class AS47Web;

// TEXTURES-PHOTO-20261112, the second round (s47.look.PhotoTex2, default 1): Tom's ChatGPT base-colour pictures for the farm's barn boards, the
// substation's pad and gravel and the motel's pool deck, as material instances of the web's lit master (/Game/PhotoTex2/Materials/MI_PT2_<Name>,
// made by ArtSource/photo_tex2_import.py from photo_tex.py pt2's bake). The instance goes on each slot where the old material stands (or an
// instance of it), and the old material goes back when the cvar is 0, so that the before and after are one switch. An instance that is not in
// the build leaves its old material alone; a slot the instance's master cannot be used on (instanced or Nanite meshes it is not marked for) is
// left too. Called often (S47RoadEdge::Reconcile beside S47Fab1116::DressSurfaces); it looks every few seconds, at once when the cvar changes.
// Returns the slots changed by this call.
namespace S47PhotoTex2
{
	SIGNAL47_API int32 Dress(AS47Web* W);
	// The old material path and the instance that replaces it (the table, for the self-test and the report).
	SIGNAL47_API int32 RowCount();
	SIGNAL47_API const TCHAR* OldPath(int32 Row);
	SIGNAL47_API const TCHAR* NewPath(int32 Row);
}
