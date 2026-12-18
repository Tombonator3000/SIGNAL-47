#pragma once

#include "CoreMinimal.h"
#include "S47Graphics.h"

// VRAM-GUARD-20261123 (Tom 23 Nov, 0.9.185: "the game crashed when I changed the graphics to High"). The preset row had stepped on to
// Ultra, and its first frame died in VulkanMemory.cpp:3114, Out Of Memory in an RDG transient heap (the one allocation with no fallback
// to host memory). The game gets only the driver's budget (VK_EXT_memory_budget: 6.2 GB of the RTX 3080's 10 GB with the desktop and
// a browser open). High had run 14 minutes in that budget; Ultra needs well over it. So each level's big GPU users have caps that bite
// only when the level would not fit in steady state with the 7 % reserve (a level that fits keeps its 0.9.185 values exactly, High on
// Tom's card among them), and a level that still does not fit runs as the next preset that does, with a line in the log and a notice on
// the Graphics tab. The player's own choice is kept and saved as chosen. A level held lighter only for a switch's few frames (the old
// level's parts still resident) is checked again a few seconds later and returns when the move up fits.
// s47.display.VramGuard: 1 on (automated runs only log it, so tests and tours stay as they were), 0 off (the 0.9.185 values),
// 2 on in automated runs too. It is read at the start and at each graphics or display change.
// VRAM-GUARD-20261124 (Tom 24 Nov, 0.9.198: ULTRA at 19-21 fps and 405 failed device-memory allocations on the 10 GB card). The guard
// did act: with a 7115 MB budget it took all five caps and sized the texture pool to what was left, so Ultra "fit" at 6609 of 6617 MB
// usable, with nothing in hand but the 7 % margin; the game stood at 6236 MB five seconds into play and met the budget (7017 MB by
// then) 25 minutes later, in SARO, before the town. So:
// - s47.display.VramSessionReserve (MB, default 800; 0: as before): a level heavier than High must fit with that much in hand for what
//   a session adds after the start (the 781 MB between the +5 s reading and the budget on 24 Nov). High and lighter are judged as before.
// - s47.display.VramPressure (default 1; 0: as before): while playing, when the driver refuses an allocation or less than 256 MB of the
//   budget is free, the texture pool follows the streamer's measured demand and the ray geometry pool goes to 400 MB (neither makes a
//   render target again), until the next graphics change.
// - s47.display.VramLog (seconds, default 60; 0: off): one line while playing with fps, GPU ms, video memory, the shadow page pool and
//   its overflows, and the allocation failures since the last line.
// TOWN-VRAM-20261124 (Tom 24 Nov, 0.9.201, High on the 10 GB card): 537 MB of the budget were free at the gas station in Caliche, 11 MB
// seventeen seconds later when he got into the truck, and the driver refused 15 allocations; the pressure step looked only with each
// minute's line and under 256 MB. The engine's streamer keeps mips nobody wants while its pool has room (TryKeepMips), so a pool of
// 1000 MB stays full of the last place's textures. So:
// - s47.display.VramEarly (MB, default 640; 0: as before): every two seconds of play, and at once when the area changes, the free part
//   of the budget is read; under that many MB the texture pool first goes to the streamer's measured demand (what it only kept goes,
//   nothing wanted does) and the ray geometry pool to 400 MB, then the texture pool steps down 50 MB a check to the level's own floor
//   while memory stays short. The minute's line gives the pool back once that much and 200 MB more are free.
// - s47.display.VramLogArea (default 1; 0: the line as before): the line names the area, the place and the share of it in the truck,
//   and an area change closes the line (after 5 s at least), so that a line is one place.
// - the pool under pressure grows back within two seconds when memory allows (GrowPoolMB): it followed the demand once a minute only.
struct FS47VramPlan
{
	int32 TexturePoolMB = 1000;       // r.Streaming.PoolSize
	int32 RayGeometryPoolMB = 400;    // r.RayTracing.ResidentGeometryMemoryPoolSizeInMB
	int32 RayResidentMB = 0;          // what the ray geometry holds in effect: the pool, or the referenced set when larger (0: not planned)
	int32 ShadowPages = 2048;         // r.Shadow.Virtual.MaxPhysicalPages
	int32 LumenAtlas = 3584;          // r.LumenScene.SurfaceCache.AtlasSize
	int32 TsrHistoryPercent = 100;    // r.TSR.History.ScreenPercentage
	int32 EstimateMB = 0;             // the whole game's expected use of video memory at this level and output size
	int32 SwitchMB = 0;               // what the level before keeps for a few frames while this one's resized parts are made
	int32 UsableMB = 0;               // the budget less the margin; 0: unknown, nothing planned
	int32 ReserveMB = 0;              // VRAM-GUARD-20261124: kept in hand for the session's growth (a level heavier than High; 0: none)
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
	bool bSwitchOnly = false;         // held lighter (another level, or caps) only by the switch: in steady state the choice runs fuller
	bool bSettled = false;            // checked again after the switch, and the move up did not fit: the choice applies at the next start
};

// TOWN-VRAM-20261124: where the player is, for the watch's line (Area null: not said)
struct FS47VramWhere
{
	const FString* Area = nullptr;
	double X = 0., Z = 0.;
	bool bDriving = false;
};

namespace S47VramGuard
{
	// the model and the decision (pure, self-tested)
	int32 UsableMB(int32 BudgetMB);
	int32 EstimateMB(const FS47GraphicsSettings& G, FIntPoint Output, const FS47VramPlan& P);
	FS47VramPlan Legacy(const FS47GraphicsSettings& G, bool bWideRayPool, int32 TextureGroup = 3);
	// (SessionReserveMB: VRAM-GUARD-20261124, what a level heavier than High must have in hand as well; 0: the rule of 23 Nov)
	FS47VramPlan Plan(const FS47GraphicsSettings& G, FIntPoint Output, int32 UsableMB, const FS47VramRunning* Before, int32 SessionReserveMB = 0);
	FS47VramDecision Decide(const FS47GraphicsSettings& Chosen, FIntPoint Output, int32 BudgetMB, const FS47VramRunning* Before, int32 SessionReserveMB = 0);
	// the whole decision as one pure step: the preset asked for, what the driver has free for the game and the card's own memory (MB; 0:
	// unknown), the output size and the session reserve give the preset that runs ("custom" when the level asked for is no preset and fits)
	FString AppliedPreset(const FString& Asked, int32 FreeMB, int32 TotalMB, FIntPoint Output, int32 SessionReserveMB);
	FString QualityLine(const FS47VramDecision& D, int32 TotalMB); // "S47: quality: ULTRA asked, HIGH applied: 6.9 GB free of 10.0"
	// while playing: is the card short (an allocation refused, memory fallen back to the host, or under 256 MB of the budget free)
	bool Pressure(int32 UsedMB, int32 BudgetMB, int32 Failures, int32 DemotedGrowthMB);
	// the texture pool under pressure: the streamer's measured demand with room to move, never over the plan's pool nor under 400 MB
	int32 PressurePoolMB(int32 WantedMB, int32 PlanPoolMB);
	// TOWN-VRAM-20261124: short before anything is refused: under EarlyMB of the budget free (0, or no budget known: never)
	bool Early(int32 UsedMB, int32 BudgetMB, int32 EarlyMB);
	// the texture pool's next early step: first down to what the demand asks (PressurePoolMB, never up), then 50 MB at a time to the
	// level's floor (FloorMB, never over the plan's pool); a pool already at or under the floor stays
	int32 EarlyPoolMB(int32 PoolMB, int32 WantedMB, int32 PlanPoolMB, int32 FloorMB);
	// the pool the minute's line sets under pressure: the demand's, but never above the pool that runs while under EarlyMB + 200 are free
	int32 LinePoolMB(int32 PoolMB, int32 WantedMB, int32 PlanPoolMB, int32 FreeMB, int32 EarlyMB);
	// TOWN-VRAM-20261124 (15:28 on 24 Nov: pool 630 MB with 671 wanted and 1481 MB free, for up to a minute): the pool under pressure
	// was set only with the minute's line, so a demand that rose inside the minute stood over it. Looked at every two seconds: with over
	// 700 MB free and the demand over 85 % of the pool, the pool grows to the demand's (x1.3 + 64, never over the plan's); else it stays.
	int32 GrowPoolMB(int32 PoolMB, int32 WantedMB, int32 PlanPoolMB, int32 FreeMB);
	// "S47: vram: 60 s at diner (7981 2069), 23 % driving:" (bArea false: "S47: vram: 60 s:", the line of 0.9.201)
	FString WatchHead(double Seconds, bool bArea, const FString& Area, double X, double Z, int32 Frames, int32 DrivingFrames);
	bool MovesUp(const FS47VramDecision& D, const FS47VramRunning& Running); // the decision fits and runs fuller than what runs now
	FString NoticeText(const FS47VramDecision& D);
	FString LevelName(const FS47GraphicsSettings& G);

	// the engine: the budget and the output size from the RHI and the viewport, the log, the notice
	FS47GraphicsSettings Choose(const FS47GraphicsSettings& Chosen, bool bAutomatedRun);
	FS47VramPlan PlanForApply(const FS47GraphicsSettings& Applied); // what AS47Web::ApplyGraphicsSettings sets
	const FString& Notice();                                         // empty unless the chosen level is not the one running
	// VRAM-GUARD-20261124: the level that runs ("HIGH") when Chosen is what was asked for and the guard runs another; else empty
	FString RunsAs(const FS47GraphicsSettings& Chosen);
	// VRAM-GUARD-20261124: once a frame from the flow; every s47.display.VramLog seconds of play one line, and the pressure step
	// (Where: TOWN-VRAM-20261124, the area for the line and the early step; s47.display.VramLogArea, VramEarly)
	void Watch(double NowSeconds, bool bPlaying, const FS47VramWhere& Where = FS47VramWhere());
	// after a switch that held the level lighter: true once its few seconds are over (a compare, for the flow's step)
	bool SettleDue(double NowSeconds);
	// checks the chosen level again from what runs now; true with the level to give the renderer when it moves up
	bool Settle(FS47GraphicsSettings& OutApplied);
	bool SelfTest(TArray<FString>& Out);
}
