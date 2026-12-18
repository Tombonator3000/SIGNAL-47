#pragma once

#include "CoreMinimal.h"

class US47Main;

// G2-20261119: the Mesa Diner's own things (diner:waitress, diner:coffee, ... diner:rig), bound for Freeform. Chapter five bound them
// while Story code existed; what they say here is what they said with chapter five not running (Freeform's waitress is FS47Townsfolk's,
// which wins in US47Freeform::Use). Their examine lines are S47Looks'.
namespace S47DinerProps
{
	// Binds them on the next frame (the town layer's diner is made after the HUD's setup); once per diner.
	SIGNAL47_API void Bind(US47Main* M);
	// The cup on the counter, the regular's cup put away and the sign lit (as chapter five's reset left them).
	SIGNAL47_API void ApplyWorld(US47Main* M);
}
