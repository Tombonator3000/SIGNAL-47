// SARO V2 architectural trim, exterior details, hero consoles, corridor ceiling hatch & 1986 vending machine.
#pragma once

#include "CoreMinimal.h"

class US47Main;

namespace S47SaroV2
{
	void Update(US47Main* Main, double Dt);
	void SetDeskLampShotOverride(TOptional<bool> bForcedOn);
}
