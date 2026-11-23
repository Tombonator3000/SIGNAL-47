#pragma once

#include "CoreMinimal.h"

class AS47Web;

// ANYMACHINE-20261120 (object 2) and TOM-ANSWERS-20261123 (Tom 23 Nov, question 3: «15m»): the AnyMachine dish
// (unreal/ArtSource/AnyMachineDish) drawn for the array's 27 antennas (AS47Web::BuildAuthoredArray, S47AuthoredArray.cpp).
//
//   s47.look.AnyDish        1 (default since Tom's answer): the AnyMachine dish, once its four meshes are imported under
//                           /Game/RadioArray/AnyDish; until then the authored VLA-style array stays, said once in the log. 0: the
//                           authored array, as before. Read when the world is built.
//   s47.look.AnyDishMetres  the reflector's diameter at the export's scale 0.85, in metres: 15 (default, about the authored
//                           array's 15.3 m), clamped 4..18; 0: the sheet's 4 m (the dish as it was built on 22 Nov). The whole
//                           model is scaled (drives, ladder and junction box too): a large variant with hand-height details
//                           at human size needs its own Blender round (README "Størrelsen må Tom avgjøre").
namespace S47AuthoredArray
{
	/** The reflector's diameter in metres a value of s47.look.AnyDishMetres gives: 0 (or less, or not finite) the sheet's 4 m, else
	 *  clamped to 4..18. */
	SIGNAL47_API double MetresFor(double CvarValue);
	/** The same for the switch as it stands now. */
	SIGNAL47_API double AnyMetres();
	/** The meshes' own scale for a diameter at the export's scale 0.85 (1/0.85 for the sheet's 4 m). */
	SIGNAL47_API double AnySize(double Metres);
	/** Pure: the sizes (15 m, and 4 m at 0), the foot inside the export's walk box round each antenna, the reflector's lowest rim
	 *  over a head where one can stand. With a world (Web, its dishes and SARO's walk): each dish clear of the others at any
	 *  pointing, the AnyMachine foot inside its own walk box, and seated on the land under it. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines, AS47Web* Web);
}
