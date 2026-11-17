#pragma once

#include "CoreMinimal.h"

class SWidget;

// BUMPER-20261117: the start tape. A short VHS picture with its sound (Content/WebData/tv/bumper.s47tv and
// Content/Audio/Raw/tv/bumper.wav, both made apart and git-ignored) plays from the first map load while the game
// thread is still building the world, in place of the boot text and the old "PRESS ANY KEY" title gate.
//
// The picture runs on the wall clock: a small thread of its own decodes the JPEG for the time now and uploads it
// to one Slate texture by render commands, so it keeps moving while the game thread is blocked; both loading
// screens (MoviePlayer's and the live one, S47Startup) only draw it. The sound plays on the main audio device as a
// world-less UI sound, so the map load's flushes leave it alone. Any key, mouse button or pad button skips it once
// startup is READY; before that every input stays swallowed, as before.
namespace S47Bumper
{
	// ---------- pure parts (self-tested) ----------
	struct FPack
	{
		uint32 Fps = 0, Width = 0, Height = 0, Frames = 0;
		TArray<uint32> Offsets; // Frames + 1: frame I is the bytes [Offsets[I], Offsets[I+1])
	};
	constexpr int64 MaxPackBytes = 96ll * 1024 * 1024;
	// 'S47TV001', u32 fps (1..30), width, height (even, at most 1024 x 768), frames (1..18000), frames + 1 offsets
	// (the first 24 + 4 * (frames + 1), strictly increasing, the last the file's size), then the JPEGs. Little-endian.
	bool ParsePack(const uint8* Bytes, int64 Num, FPack& Out, FString& Error);
	// The frame on the screen Seconds after the start: floor(Seconds * Fps); Frames when the tape is over.
	int32 FrameAt(double Seconds, uint32 Fps, uint32 Frames);
	double Length(uint32 Fps, uint32 Frames);
	bool SelfTest(TArray<FString>& Out);

	// ---------- the running tape (game thread unless said) ----------
	void OnPreLoadMap();    // S47Startup's PreLoadMap: starts once per process, at the first map load only
	void StartupReady();    // S47Startup's READY: skipping is allowed from now on; the picture stays over the title
	void Shutdown();        // stops everything that is still running (module shutdown; engine exit stops it earlier)
	bool Playing();         // not over yet (the title's menu and its music wait for it)
	bool Showing();         // any thread: the picture is on the screen now (wall clock)
	void WhenOver(TFunction<void()> Fn); // at the end or the skip; at once when nothing plays (one waiting call: the last one)
	TSharedRef<SWidget> MakeLayer();     // the picture, 4:3 in the middle on black, collapsed when it is over
}
