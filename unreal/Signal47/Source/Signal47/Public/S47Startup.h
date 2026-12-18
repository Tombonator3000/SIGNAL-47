#pragma once

#include "CoreMinimal.h"

class APlayerController;
class UWorld;
class US47Main;

// Unreal only: a real loading phase, not a delay on the night or its test timers. The world
// renders behind the terminal while async PSOs finish and the first rendered passes settle.
namespace S47Startup
{
	void Initialize();
	void Shutdown();
	void Begin(UWorld* World);
	void Prepare(APlayerController* PC, US47Main* Main, TFunction<void()> OnReady);
	void Tick();
	bool Blocking();
	bool Ready();
	double Elapsed();
	// WINDOWED-CLICK-20261116: Slate grants a mouse capture only while it believes the application is active
	// (FSlateApplication::ProcessReply). A button clicks on the up only while it holds that capture, so with a stale
	// «inactive» (SDL/Wayland focus out with three monitors, a window remap after the windowed resize, or the gate's
	// injected events, which never pass FLinuxApplication's click activation) the pointer hovers and nothing clicks.
	// Called once Slate is up: lets the game window take the capture while Slate thinks it is in the background.
	void AllowPointerCaptureWhileInactive();
	// One line: window position, size, client size, DPI, application scale, active, viewport capture and lock
	// mode, the cursor's captor and position. At the title, after the windowed resize and at each test click.
	void LogPointerState(const TCHAR* Where);
	// LAG-STARTUP-20261126 (s47.startup.StepLog, log only): one line for a startup step that took at least 50 ms since the last
	// mark, "S47: startup step <Name> 1.234 s (process 12.34 s)". Game thread; nothing runs differently.
	void Mark(const TCHAR* Name);
}
