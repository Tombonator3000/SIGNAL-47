#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

namespace S47SignalBasis { struct FSound; }
namespace S47SignalInstrument { struct FHeard; }

// SIGNAL-EXT-04 (TODO «samme hendelse fra live mottak til beholdt opptak», 23 November): the same event from the live receiver to the
// kept recording, for every card source. The first night's pulsar is captured frame by frame (S47CaptureSound, 5 November) and plays
// back as it was received; every other take (the other three sources, the other pulsar cards, a capture that broke off) kept only its
// first second's gain, band and quality, so the reel deck played a clean, even take whatever the receiver had made of it then.
//
// Now each take keeps what the receiver heard of it, stretch by stretch (Bins stretches over the take, each the mean of the frames
// written in it): how much of the source's pattern came through (the instrument's clarity on the shared basis, S47SignalBasis, with the
// source's own bearing and the dishes' stillness, S47SignalInstrument), what the dials did to its beats (pitch, smear, flood, clipping,
// sinking, level: the take level's drift and GAIN at the time, LOOP-DESK) and the texture's levels (quality, gain, the band as the
// monitor's filter opened to it, the source's and the static's share). The reel deck plays it back so (its beats shaped as they were,
// the texture as it was), the trace, the needles, the band display and the DATA spectrogram draw it so, and the marks the operator keeps
// say what their stretch held as it was heard (the packet, the original page, the deck's readout). Later tuning, Save and Continue
// never touch it: nothing here reads the receiver; it is written while the take is written and only read afterwards.
//
// The periods and the evidence ticks (FJob::TraceTicks) are untouched: the kept stretches only colour the same beats at the same times
// (S47SignalBasis::Sounds), an extra tick stays one tick at its time. A take from before, or a stretch with nothing kept (a Continue in
// the middle of a take from an older save, the switch off while it was written), plays as before (its saved quality, unshaped).
//
// Pure: no world, no audio, no Slate, no allocation, apart from Save/Load and the words. s47.signal.KeptAsHeard 1 (the default) on,
// 0 everything as before (nothing kept, nothing of it read; a record already kept stays in the save).
namespace S47SignalKept
{
	SIGNAL47_API bool On();
	struct SIGNAL47_API FTestHold
	{
		bool bPrev = true;
		explicit FTestHold(bool bOn);
		~FTestHold();
	};
	constexpr int32 Bins = 24;

	// One stretch of the take as it was heard, the mean of the frames written in it.
	struct FBin
	{
		float Seconds = 0.f;   // how much of the take this stretch holds (none: nothing kept here)
		float Clarity = 0.f;   // how much of the source's pattern came through, as the receiver heard it then
		float Quality = 0.f;   // the reception the texture had (the monitor's quality)
		float Gain = 0.f, Bandwidth = 0.f; // the dials (the band as the monitor's filter opened to it)
		// the dials' shaping (S47SignalInstrument::FHeard): the beats' pitch slide (Hz) and level; what was wrong, each 0..1; the source
		// texture's and the static's share
		float Pitch = 0.f, Level = 1.f, Smear = 0.f, Flood = 0.f, Overload = 0.f, Under = 0.f, Signal = 1.f, Noise = 1.f;
	};

	// A take's record. Written frame by frame while the take is written (Add), read as it was kept (Get: exactly as Save writes it, so
	// that the same take sounds and looks the same before and after a Continue).
	struct FTake
	{
		int32 Source = -1;   // the card source (S47SignalBasis), -1 none
		double Length = 0.;  // the take's seconds
		FBin Raw[Bins];

		void Reset() { *this = FTake(); }
		void Begin(int32 InSource, double InLength);
		bool Begun(int32 InSource, double InLength) const;
		// What was heard over (From, To] of the take, spread over the stretches it covers by how much of each it covers.
		void Add(double From, double To, float Clarity, double Quality, double Gain, double Bandwidth, const S47SignalInstrument::FHeard& H);
		bool Kept() const;
		int32 BinOf(double T) const;           // the stretch T lies in (-1 outside the take)
		double BinStart(int32 I) const;
		bool Get(int32 I, FBin& Out) const;    // false: nothing kept there
		bool Has(int32 I) const;               // as Get says it
		bool At(double T, FBin& Out) const;
		float ClarityAt(double T, float Fallback) const;
		float Mean(float Fallback) const;      // the whole take's clarity as it was heard (by seconds), Fallback with nothing kept
		int32 KeptCount() const;
		S47J::FObj Save() const;               // nullptr when nothing is kept
		bool Load(const S47J::FObj& O, int32 JobSource); // false (and nothing kept) for anything that does not fit the job
	};

	// The dials' shaping of a kept stretch, as the instrument gave it then.
	SIGNAL47_API void Heard(const FBin& B, S47SignalInstrument::FHeard& Out);
	// What was wrong in it by ear (S47SignalInstrument::EFault, as an int), 0 none.
	SIGNAL47_API int32 FaultOf(const FBin& B);

	// ---- listening (the reel deck) ----
	// Every sound of the take's source over (From, To], before Length, stretch by stretch as it was heard: each kept stretch at its own
	// clarity and shaped by its own dials (S47SignalInstrument::Shape); where nothing is kept at Fallback and unshaped, as before.
	SIGNAL47_API void Sounds(const FTake& K, double From, double To, double Length, float Fallback, TFunctionRef<void(const S47SignalBasis::FSound&)> Out);
	// An extra tick at At: its own colour as clearly as it was heard there (the dials never shape a tick; it is always there).
	SIGNAL47_API void Tick(const FTake& K, double At, float Fallback, TFunctionRef<void(const S47SignalBasis::FSound&)> Out);
	// The texture's frame for the tape at T (US47Audio::MonitorReceiverRecording): false where nothing is kept (the take's saved levels).
	struct FTexture { double Gain = 0, Bandwidth = 0, Quality = 0, SignalMul = 1, NoiseMul = 1; };
	SIGNAL47_API bool Texture(const FTake& K, double T, FTexture& Out);
	// The tape's one-frame shape: the session sets it, MonitorReceiverRecording takes it the same frame (and clears it).
	SIGNAL47_API void SetTape(double SignalMul, double NoiseMul);
	SIGNAL47_API bool TakeTape(double& SignalMul, double& NoiseMul);

	// ---- the graph (the trace, the needles and band display, the DATA spectrogram) ----
	SIGNAL47_API float Trace(const FTake& K, double T, double Length, float Fallback);
	SIGNAL47_API float NoiseLift(const FTake& K, double T, float Fallback);
	SIGNAL47_API float TickTrace(const FTake& K, double Tick, double D, float Fallback);
	SIGNAL47_API float Level(const FTake& K, double T, float Fallback);
	SIGNAL47_API float Spectro(const FTake& K, double T, double Length, float Pitch, double HalfCol, float Fallback);
	SIGNAL47_API float TickSpectro(const FTake& K, double Tick, double D, float Pitch, double HalfCol, float Fallback);

	// ---- words ----
	// The deck's readout while a stretch plays (CLIPPING, FADING, SMEARING, NOISY, DETUNED, UNDER NOISE): nullptr clean or not kept.
	SIGNAL47_API const TCHAR* WordAt(const FTake& K, double T);
	// What the stretch From..To held as it was heard: its longest run of one fault and where, or that it was clean (empty: not kept).
	SIGNAL47_API FString Stretch(const FTake& K, double From, double To);
	// The first faulted stretch's start in From..To (-1 none).
	SIGNAL47_API double FirstFault(const FTake& K, double From, double To);

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
