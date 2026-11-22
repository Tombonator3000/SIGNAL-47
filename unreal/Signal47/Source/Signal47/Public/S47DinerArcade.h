#pragma once

#include "CoreMinimal.h"

class US47Main;
class FS47Diner;

// DINER-ARCADE-20261122 (Tom, 22 Nov: "utenfor Mesa Diner mot trailer park la det stå et Arcade kabinett"): one upright arcade cabinet on the
// diner's east walk, back to the wall (plan x 18.04, y 1.65 to 2.35, the walk the lot leads to and the trailer park lies off the end of),
// its screen turned out north. Built from code (basic shapes in the web's lit material, an original attract loop as runtime textures on
// the web's additive unlit material, no new assets); at night the screen and marquee light the ground in front a little. A use on it gives
// a short thought and a coin-drop. Behind s47.town.DinerArcade (1; 0 adds nothing), read once when the diner is bound.
namespace S47DinerArcade
{
	SIGNAL47_API void Build(US47Main* M, FS47Diner& Dn);
}
