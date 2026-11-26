#pragma once

#include "CoreMinimal.h"
#include "S47Graphics.h"

// GPU-FPS-20261126 (TODO GPU-FPS-20261123, PLAYLOG-20261124 (1), (4), (10)): renderer cuts measured on the installed game at 2560x1440
// (~/scratch-bm/gpu-fps-20261126/REPORT.md: the passes per place and tier, and a before/after picture for each cut).
// Every cut is its own console variable s47.perf.<Name>: 0 is today's picture and cost exactly (the default), 1 the cut.
// The cuts are applied at the end of AS47Web::ApplyGraphicsSettings, after the tier has set its own values, and again when an
// s47.perf variable changes at runtime (the graphics are applied again, so 0 brings the tier's own values back).
// An engine variable the tier does not set is given back as it was before the first cut touched it.
namespace S47Perf
{
	// Set the active cuts for this tier. Returns the log text ("" when none is on).
	FString Apply(const FS47GraphicsSettings& Graphics);
	// The function that applies the graphics again (AS47Web sets it): an s47.perf change at runtime calls it.
	void SetReapply(TFunction<void()> Reapply);
	bool SelfTest(TArray<FString>& Out);
}
