#pragma once

#include "CoreMinimal.h"

class AS47Web;

// A temporary Freeform mask on the visible, unprojected road map. No level or asset edits.
namespace S47TownPlantMask
{
	void Apply(AS47Web* Web, TFunctionRef<bool(const FVector&)> UnderSite);
	void Restore(AS47Web* Web);
}
