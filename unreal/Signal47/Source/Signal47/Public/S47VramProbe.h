#pragma once

#include "CoreMinimal.h"

class AS47Web;

// GRAPHICS-MAX-20261203: a measurement for calibrating S47VramGuard's model from real use. Only with -S47VramProbe=<out.json>:
// at two fixed SARO views at night (the control room's window Seat looking out, and the east wing's yard door) the presets High,
// Ultra and MAX are applied in turn with the guard off for the probe (s47.display.VramGuard 0, put back after), each held ~8 s for
// streaming, then 3 s sampled: the RHI's video memory (the driver budget's used/budget/demoted, the texture stats), the frame and GPU
// times averaged, the guard's own estimate for the same level and output beside it; a picture per preset and view goes to
// <dir of out.json>/vram_<preset>_<view>.png. Then the game quits. Needs an isolated developer profile like the view tours:
//   -S47Freeform -S47VramProbe=/tmp/s47-vram/probe.json -UserDir=<isolated dir> -unattended
namespace S47VramProbe
{
	SIGNAL47_API void Begin(AS47Web* W);
}
