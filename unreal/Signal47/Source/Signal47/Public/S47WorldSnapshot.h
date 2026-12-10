#pragma once

#include "CoreMinimal.h"

class US47Main;

namespace S47WorldSnapshot
{
	/**
	 * Exports the active Freeform world (with Freeform relief enabled and HighwayLandscapeRoot
	 * placed in the canonical road frame (8000,0,0)) into 4 deterministic sublevel JSON files
	 * plus manifest_summary.json under OutDir.
	 *
	 * Returns true if all 5 files were written cleanly.
	 */
	SIGNAL47_API bool Dump(US47Main* Main, const FString& OutDir);
}
