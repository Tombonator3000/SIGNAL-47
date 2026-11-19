#pragma once
class AS47Web;
// ALDERETE-V2-20261115, byggeplanens trinn 3 (Docs/Design/World/AldereteFarmV2/UNREAL_BYGGEPLAN.md): opt-in
// -S47Freeform -S47FarmV2RouteTest (V2 is the default since ALDERETE-V2-20261119). The walker's own gait (TestMove through its collision and its floor lookup; no
// teleport between points) walks every route of the plan both ways, with D01 shut, T1 blocked and both, crouched through D03 and
// under T2's landing, stops halfway up T1 and T2, saves in plan 02 and loads, and walks back to the parked car. One line per route,
// PASS/FAIL with where the player stopped (plan x, y, h) and what held it, a screenshot at every stop, and at the end
// "S47 FarmV2 routes PASS/FAIL n/m". Isolated /tmp UserDir, developer case 0. API-driven input, not a human playtest.
namespace S47FarmV2RouteTest { void Update(AS47Web* Web); }
