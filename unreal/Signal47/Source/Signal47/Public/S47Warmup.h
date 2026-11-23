#pragma once

#include "CoreMinimal.h"

class US47Main;

// WARMUP-20261123 (Tom 23 Nov, 0.9.185: "a lot of lag" after Continue). The world's entry (NEW GAME, Continue, a load) builds the land in
// one frame and lifted the black 0.25 s later, so the first frames the player saw were the renderer's first use of the new world: 14 PSOs
// compiled on their first draw (a 707 ms frame), the ground's mips held resident (a 298 ms block) and 21-23 fps for some 40 s while it
// settled, against 44-55 fps after. Now the entry plays as the tape tracking: the black stays, a VCR's AUTO TRACKING bar fills in the
// corner while the world renders unseen behind it, then PLAY and the picture fades in as before. The game takes its first step after the
// build as before (what its systems make on it is drawn under the cover too) and is then held as by the pause: its step, its clock and its
// actors stand. It ends as soon as the PSO queues are empty and the least time has run, never after the cap.
// While covered, Lumen captures its surface cache faster and the texture streamer makes its full pass every frame (each set back after).
// After the entry, one line every 5 s for a minute says what the frames cost and where the video memory stands, so the next test
// shows which of PSO, streaming, Lumen or video memory the slow first 40 s are.
//
// s47.startup.Warmup      1 in a player's game (not in a test or tool run); 0 as before (the black lifts 0.25 s after the build); 2 in
//                         test and tool runs too
// s47.startup.WarmupMin   the least time the tape tracks, s (1.5)
// s47.startup.WarmupMax   the cap, s (3.5; 0.5..6; 0 off as Warmup 0)
// s47.startup.WarmupBoost 1 the boosts while covered; 0 the engine's rates as they were
// s47.startup.WarmupLog   seconds of 5 s lines after the entry (60; in a test or tool run only with Warmup 2); 0 none
//
// Log: "S47: warmup: begin ...", "S47: warmup: done after ...", "S47: warmup: play +5s ...", "S47: warmup: off (...)".
namespace S47Warmup
{
	// At the end of the world's entry (US47Flow::StartGame). True: the warmup holds the black and calls OnDone when the picture may
	// fade in. False: off (the caller fades in as before). The minute's log is armed either way.
	bool Begin(US47Main* M, TFunction<void()> OnDone);
	// Every frame, from AS47HUD::Tick (which ticks in a pause), before the game's step.
	void Tick();
	// While the tape tracks, and on the frame it ends: AS47HUD::Tick skips the game's step, as for S47Startup.
	bool Blocking();

	// ---------- the pure parts (self-tested) ----------
	struct FGate
	{
		double MinSeconds = 1.5, MaxSeconds = 3.5;
		double QuietSeconds = 0.35;   // the PSO queues empty this long, over at least QuietFrames frames
		int32 QuietFrames = 10;
		double HitchSeconds = 0.2;    // a frame longer than this is not a quiet one (a PSO compiled on its draw)
		double LockSeconds = 0.35;    // PLAY on the screen before the picture comes
	};
	enum class EEnd : uint8 { None, Quiet, Cap };
	struct FRun
	{
		double Elapsed = 0, Shown = 0, QuietFor = 0, LockAt = -1; // Shown: the frames that were not hitches (the tape on the screen)
		int32 Frames = 0, QuietCount = 0;
		float Progress = 0;
		bool bLocked = false, bDone = false;
		EEnd End = EEnd::None;
	};
	FGate MakeGate(float MinCvar, float MaxCvar);
	// one frame of Dt seconds, the PSO and shader queues empty or not
	void Advance(FRun& R, const FGate& G, double Dt, bool bQueuesEmpty);
	bool ShouldRun(int32 Mode, float MaxCvar, bool bToolRun, bool bCanRender, bool bNoStartup);
	// a cvar may be boosted when nothing above the game's own code has set it (an ini's [ConsoleVariables], a hotfix, the command line
	// or the console keep theirs)
	bool MayBoost(uint32 SetBy);
	int32 BoostedCaptures(int32 Was);
	int32 BoostedFactor(int32 Was, bool bRoom);
	bool RoomForTexels(uint64 BudgetBytes, uint64 UsedBytes);
	int32 LogLinesFor(float Seconds);
	bool SelfTest(TArray<FString>& Out);
}
