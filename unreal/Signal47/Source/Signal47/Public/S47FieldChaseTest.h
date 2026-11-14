#pragma once

#include "CoreMinimal.h"

class US47Main;
class FS47FarmSite;

// FIELD-CHASE-20261114: -S47FieldChaseTest (with -S47Title -S47Freeform -UserDir=/tmp/<own profile>/). On the SARO grounds: a mound
// (a test box, 8 by 8 m, 4 m high, blocking ECC_Visibility) is put up nine metres ahead of the player, a visit of the low one comes
// with the player spotted, the scripted player runs round behind the mound and away from it, then crouches still with the lamp off.
// PASS if the low one searches the place it last saw the player and gives up without finding or taking them, and a second visit the
// same night looks at the player (lamp on, standing in the open) and does not hunt (one chase a night). The log says each step
// ("S47: field chase test ..."), and the game exits 0 on PASS, 1 on FAIL. Driven from FS47FarmSite::Step; nothing else runs it.
namespace S47FieldChaseTest
{
	void Step(US47Main* M, FS47FarmSite& Site, double Dt);
}
