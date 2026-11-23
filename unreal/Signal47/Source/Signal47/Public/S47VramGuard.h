#pragma once

#include "CoreMinimal.h"
#include "S47Graphics.h"

// VRAM-GUARD-20261123 (Tom 23 Nov, 0.9.185: "the game crashed when I changed the graphics to High"). The preset row had stepped on to
// Ultra, and its first frame died in VulkanMemory.cpp:3114, Out Of Memory in an RDG transient heap (the one allocation with no fallback
// to host memory). The game gets only the driver's budget (VK_EXT_memory_budget: 6.2 GB of the RTX 3080's 10 GB with the desktop and
// a browser open), and High alone sat at that ceiling. So each level's big GPU users have caps that bite only when the level would not
// fit (a card with room keeps the level exactly as it was), and a level that still does not fit runs as the next preset that does,
// with a line in the log and a notice on the Graphics tab. The player's own choice is kept and saved as chosen.
// s47.display.VramGuard: 1 on (automated runs only log it, so tests and tours stay as they were), 0 off (the 0.9.185 values),
// 2 on in automated runs too. It is read at the start and at each graphics or display change.
struct FS47VramPlan
{
	int32 TexturePoolMB = 1000;       // r.Streaming.PoolSize
	int32 RayGeometryPoolMB = 400;    // r.RayTracing.ResidentGeometryMemoryPoolSizeInMB
	int32 ShadowPages = 2048;         // r.Shadow.Virtual.MaxPhysicalPages
	int32 LumenAtlas = 3584;          // r.LumenScene.SurfaceCache.AtlasSize
	int32 TsrHistoryPercent = 100;    // r.TSR.History.ScreenPercentage
	int32 EstimateMB = 0;             // the whole game's expected use of video memory at this level and output size
	int32 SwitchMB = 0;               // what the level before keeps for a few frames while this one's resized parts are made
	int32 UsableMB = 0;               // the budget less the margin; 0: unknown, nothing planned
	int32 Caps = 0;                   // how many caps had to bite (0: the level exactly as it was)
	bool bFits = true;
	bool bLegacy = true;              // the 0.9.185 values (guard off, an automated run, or no budget known)
	int32 NeedMB() const { return EstimateMB + SwitchMB; }
	FString CapText() const;
};

// what runs now, for the next change's switch share
struct FS47VramRunning
{
	FS47GraphicsSettings Settings;
	FIntPoint Output = FIntPoint(0, 0);
	FS47VramPlan Plan;
};

struct FS47VramDecision
{
	FS47GraphicsSettings Chosen, Applied;
	FS47VramPlan Plan;                // the applied level's
	FS47VramPlan ChosenPlan;          // the chosen level's, with every cap it could take
	FIntPoint Output = FIntPoint(0, 0);
	int32 BudgetMB = 0;
	bool bClamped = false;
	bool bSwitchOnly = false;         // the chosen level fits from a cold start, not while switching to it
};

namespace S47VramGuard
{
	// the model and the decision (pure, self-tested)
	int32 UsableMB(int32 BudgetMB);
	int32 EstimateMB(const FS47GraphicsSettings& G, FIntPoint Output, const FS47VramPlan& P);
	FS47VramPlan Legacy(const FS47GraphicsSettings& G, bool bWideRayPool, int32 TextureGroup = 3);
	FS47VramPlan Plan(const FS47GraphicsSettings& G, FIntPoint Output, int32 UsableMB, const FS47VramRunning* Before);
	FS47VramDecision Decide(const FS47GraphicsSettings& Chosen, FIntPoint Output, int32 BudgetMB, const FS47VramRunning* Before);
	FString NoticeText(const FS47VramDecision& D);
	FString LevelName(const FS47GraphicsSettings& G);

	// the engine: the budget and the output size from the RHI and the viewport, the log, the notice
	FS47GraphicsSettings Choose(const FS47GraphicsSettings& Chosen, bool bAutomatedRun);
	FS47VramPlan PlanForApply(const FS47GraphicsSettings& Applied); // what AS47Web::ApplyGraphicsSettings sets
	const FString& Notice();                                         // empty unless the chosen level is not the one running
	bool SelfTest(TArray<FString>& Out);
}
