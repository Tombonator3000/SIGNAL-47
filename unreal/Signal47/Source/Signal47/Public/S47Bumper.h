#pragma once

#include "CoreMinimal.h"

class SWidget;

// BUMPER-20261117: the start tape. A VHS picture with its sound (Content/WebData/tv/bumper.s47tv and
// Content/Audio/Raw/tv/bumper.wav, both made apart and git-ignored) plays from the first map load while the game
// thread is still building the world, in place of the boot text and the old "PRESS ANY KEY" title gate.
//
// The picture runs on the wall clock: a small thread of its own decodes the JPEG for the time now and uploads it
// to one Slate texture by render commands, so it keeps moving while the game thread is blocked; both loading
// screens (MoviePlayer's and the live one, S47Startup) only draw it. The sound plays on the main audio device as a
// world-less UI sound, so the map load's flushes leave it alone. Any key, mouse button or pad button skips it once
// startup is READY; before that every input stays swallowed, as before. An S47TV002 tape plays its intro, holds on its loop
// until READY (at most MaxHold seconds), then plays its outro and gives way to the menu; the decoder thread feeds the sound
// to match, piece by piece, so the picture and the sound turn the loop and switch together.
namespace S47Bumper
{
	// ---------- pure parts (self-tested) ----------
	struct FPack
	{
		uint32 Fps = 0, Width = 0, Height = 0, Frames = 0;
		uint32 LoopStart = 0, LoopFrames = 0; // S47TV002: intro [0, LoopStart), loop [LoopStart, +LoopFrames), outro to Frames; 0 for 001
		TArray<uint32> Offsets; // Frames + 1: frame I is the bytes [Offsets[I], Offsets[I+1])
		bool HasLoop() const { return LoopFrames > 0; }
		uint32 OutroStart() const { return LoopStart + LoopFrames; }
		double IntroLen() const { return Fps ? double(HasLoop() ? LoopStart : Frames) / Fps : 0; }
	};
	constexpr int64 MaxPackBytes = 96ll * 1024 * 1024;
	constexpr double MaxHold = 45; // the loop gives way to the outro after this long even without READY (a first run compiling shaders)
	// 'S47TV001': u32 fps (1..30), width, height (even, at most 1024 x 768), frames (1..18000), frames + 1 offsets (the first
	// 24 + 4 * (frames + 1), strictly increasing, the last the file's size), then the JPEGs. Little-endian.
	// 'S47TV002': the same with u32 LoopStart and LoopFrames after the frames (offsets from byte 32); LoopStart >= 1,
	// LoopFrames >= 1 and LoopStart + LoopFrames < frames (an outro of at least one frame).
	bool ParsePack(const uint8* Bytes, int64 Num, FPack& Out, FString& Error);
	// 001's clock: floor(Seconds * Fps); Frames when the tape is over.
	int32 FrameAt(double Seconds, uint32 Fps, uint32 Frames);
	// The tape's frame Seconds after the start: the intro, then the loop over and over, from SwitchAt (wall time, >= the intro's
	// length; < 0: not decided) the outro; Frames when it is over. A pack without a loop runs FrameAt and ignores SwitchAt.
	int32 FrameAt(const FPack& P, double Seconds, double SwitchAt);
	// When the outro starts once READY (or the hold's end) is seen: not before the sound already queued, never inside the intro.
	inline double SwitchTime(const FPack& P, double FedUntil) { return FMath::Max(FedUntil, P.IntroLen()); }
	double Length(uint32 Fps, uint32 Frames);

	// The sound in the same sections, fed piece by piece: frame I's sound starts at sample round(I * Rate / Fps).
	struct FSoundFeed
	{
		uint32 Fps = 0, Rate = 0, Frames = 0, LoopStart = 0, LoopFrames = 0;
		int64 Pos = 0;   // the next sample (per channel) of the WAV
		int64 Fed = 0;   // samples queued so far: the wall time covered is Fed / Rate
		uint8 Section = 0; // 0 intro (or the whole 001 tape), 1 loop, 2 outro, 3 over
		void Init(const FPack& P, uint32 InRate) { *this = FSoundFeed(); Fps = P.Fps; Rate = InRate; Frames = P.Frames; LoopStart = P.LoopStart; LoopFrames = P.LoopFrames; }
		int64 SampleOf(uint32 Frame) const { return Fps ? int64(FMath::RoundToDouble(double(Frame) * Rate / Fps)) : 0; }
		double FedUntil() const { return Rate ? double(Fed) / Rate : 0; }
		// The next piece, at most Max samples and never across a section's edge: false when the tape's sound is over.
		bool Next(double SwitchAt, int64 Max, int64& From, int64& Count);
	};
	// The saved master volume (the settings file's "vol", 0..1, default 0.8 as US47Flow reads it; music is a separate gain under it).
	float MasterVolumeFrom(const FString& SettingsJson);
	// A test or tool run gets no tape: unattended, a relaunch (the tape was seen already), or a switch that names a test or a tool
	// (Test, Shot, Views, Review, Audit, Journey, Smoke, Seconds, Export, Capture, Sweep, Contract, Tour, Probe, Bench, Relaunched).
	// Every other -S47 switch starts the game for a player (Tom's launchers: -S47Title, -S47FarmV2, -S47Quality, ...).
	bool IsToolRun(const FString& CommandLine, bool bUnattended);
	// BUMPER-COVER-20261123: why a long game-thread block is not covered by MoviePlayer (nullptr: it is), checked in this order.
	const TCHAR* CoverOff(bool bSwitchOff, int32 CVar, bool bShowing, bool bEditor, bool bMoviePlayer, bool bMoviePlaying, bool bSlate);
	// The tape's paints by a loading thread (MoviePlayer's): how many, and the longest wait between two (from Begin; the gap
	// still open at the end counts too). The proof in the log that the tape moved, and how smoothly.
	struct FPaintClock
	{
		int32 Paints = 0;
		double From = 0, Last = 0, Longest = 0;
		void Begin(double T) { *this = FPaintClock(); From = Last = T; }
		void Note(double T) { ++Paints; Longest = FMath::Max(Longest, T - Last); Last = T; }
		double LongestTo(double T) const { return FMath::Max(Longest, T - Last); }
		double Rate(double T) const { return T > From ? Paints / (T - From) : 0; }
	};
	bool SelfTest(TArray<FString>& Out);

	// ---------- the running tape (game thread unless said) ----------
	void OnPreLoadMap();    // S47Startup's PreLoadMap: starts once per process, at the first map load only
	void StartupReady();    // S47Startup's READY: skipping is allowed from now on; the picture stays over the title
	void Shutdown();        // stops everything that is still running (module shutdown; engine exit stops it earlier)
	bool Playing();         // not over yet (the title's menu and its music wait for it)
	bool Showing();         // any thread: the picture is on the screen now (the decoder says when it is over)
	void WhenOver(TFunction<void()> Fn); // at the end or the skip; at once when nothing plays (one waiting call: the last one)
	TSharedRef<SWidget> MakeLayer();     // the picture, 4:3 in the middle on black, collapsed when it is over

	// BUMPER-COVER-20261123 (Tom 23 Nov: "the intro film lags a lot and stops for 10 seconds"): after the map load all of
	// AS47HUD::Start (the world's modules, the saves, the town's four rebuilt buildings: 12 s in Tom's 0.9.185 log) runs in one
	// game-thread frame, and nothing drew the tape; the picture stood still while the sound went on. While an FCover lives,
	// MoviePlayer's loading thread paints the tape layer alone (black and the 4:3 picture: no text, no UObjects), as it does
	// during the map load. What runs and its order are unchanged. Nothing is covered when the tape is not on the screen (test
	// and tool runs never get it), in the editor, when a loading screen already plays, with -S47NoBumperCover or with
	// s47.startup.BumperCover 0 (exactly as before). Game thread only; it must end in the same frame (a scope in one function).
	// Ending gives the keyboard focus back to the widget that had it (MoviePlayer's end moves it to the game viewport).
	class FCover
	{
	public:
		explicit FCover(const TCHAR* InWhere);
		~FCover() { End(); }
		FCover(const FCover&) = delete;
		FCover& operator=(const FCover&) = delete;
		void End();
	private:
		const TCHAR* Where = TEXT("");
		bool bOn = false;
		double At = 0;
	};
}
