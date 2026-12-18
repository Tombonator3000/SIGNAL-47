#pragma once
#include "CoreMinimal.h"

// SIGNAL-EXT-02 (TODO «felles signalgrunnlag og identitet per kilde», plan item 14, 23 November): one signal basis for the four card
// sources (FS47Observing::Runs() order: 0 3C 286, 1 PSR B1133+16, 2 HI strip 12, 3 Virgo A), so that a source is known again when the
// player finds it again, by ear, on the trace and on the tape alike. Each source has its own
//   rhythm     its beats: a period, one beat or a pair, and the beat's own small sound (pitch, wave, length);
//   timbre     the beat's sound, and the receiver texture its id already seeds (S47ReceiverTexture, "freeform-source-N"), which the
//              texture swells with on each beat (Swell);
//   deviation  what is a little off in it (the pulsar's bright and faint pulses, the hydrogen line creeping up in pitch, Virgo A's
//              second beat never quite on time; 3C 286 is the one that never wavers), and how an extra tick looks and sounds on it
//              (Tick, TickTrace, TickSpectro): every extra tick stays ONE tick at its own time, only its colour is the source's.
// Poor reception hides it (Clarity): beats drop out and go quiet, the texture stops swelling, the trace and the spectrogram fill with
// noise, and an extra tick is the plain old click. Good reception shows all of it. The pulsar keeps perfect time: on any take that
// reads it loses no pulse (they only go quiet, and its second strike fades); only a recording that does not read breaks it up.
//
// Pure: no world, no audio, no Slate, no allocation. The receiver monitor and the take (S47Freeform.cpp StepWork, Step), the reel deck
// (StepAudio, AudioLevel), the captured pulsar tape (S47CaptureSound.cpp), the trace and the reels (SS47TapeScope) and the DATA page's
// spectrogram all ask this one place. Nothing is saved: everything follows from the card's source, a take's saved quality
// (RecordingQuality) and its time. The periods and the evidence ticks (FJob::TraceTicks) are untouched: the pulsar keeps 1.1879 s,
// and an extra tick is never moved, added or taken away. s47.signal.SharedBasis 1 (the default) on, 0 everything as before.
namespace S47SignalBasis
{
	SIGNAL47_API bool On();
	constexpr int32 Count = 4;
	constexpr double PulsarPeriod = 1.1879; // the pulsar's own period, as S47Freeform.cpp and S47CaptureSound.cpp have it
	inline bool Known(int32 Source) { return Source >= 0 && Source < Count; }
	// "freeform-source-N" (the receiver texture's id) -> N; anything else -1.
	SIGNAL47_API int32 SourceOfId(const FString& Id);

	// One sound: its onset (seconds of the take; for an extra tick, after the tick), pitch, length, level and wave (US47Audio::Beep's).
	struct FSound { double At = 0; float Hz = 0, Len = 0, Gain = 0; const TCHAR* Wave = TEXT("sine"); };
	struct FIdentity
	{
		const TCHAR* Rhythm;    // in words, for the DATA page
		const TCHAR* OddWords;  // how an extra tick shows on it, in words
		double Period;          // seconds from one beat (or pair) to the next; the first at one period
		double Second;          // the pair's second beat after the first (0: single beats)
		float SecondShare;      // its level against the first
		float Hz, Len, Gain;    // the beat's sound
		const TCHAR* Wave;
		float SecondHz, SecondLen;
		float Drift;            // Hz a beat (the hydrogen line creeping up)
		float Wander;           // how much one beat's level differs from the next (0 steady)
		float Jitter;           // seconds the second beat wanders off its time
		float Breath;           // how deep the receiver texture swells with the beats (0 not at all)
		float Hump, HumpWide;   // the trace: a beat's height (1: the old pulsar pulse's, the tape's own PulseH) and half-width (s)
		float Pitch;            // the spectrogram: the source's line, 0..1 up
	};
	SIGNAL47_API const FIdentity& Of(int32 Source);

	// How much of the pattern a reception lets through: 0 below HiddenBelow (the recording that does not read, PoorRecordQuality), 1
	// from ClearFrom, smooth between. Quality is the monitor's (the carrier times the array's reception), a captured frame's, or a take's.
	constexpr double HiddenBelow = .3, ClearFrom = .8;
	SIGNAL47_API float Clarity(double Quality);
	// A retained take's clarity from what it saved: a legacy take (sound version 0, no quality kept) shows its whole pattern.
	SIGNAL47_API float TakeClarity(int32 SoundVersion, double RecordingQuality);

	// The K-th beat (K from 1) of the source's rhythm, and its pair's second; its level 0..1 at clarity C (0: not heard: it is under the
	// noise; never the pulsar's above C 0). The same for the same source, K and C everywhere.
	SIGNAL47_API double BeatAt(int32 Source, int32 K);
	SIGNAL47_API double SecondAt(int32 Source, int32 K);
	SIGNAL47_API float BeatLevel(int32 Source, int32 K, float C);

	// ---- listening ----
	// Every sound of the rhythm whose onset is in (From, To], before Length (0: no end, the receiver's open monitor). For the live
	// receiver, the reel deck and the captured tape alike.
	SIGNAL47_API void Sounds(int32 Source, double From, double To, double Length, float C, TFunctionRef<void(const FSound&)> Out);
	// An extra tick's sound on this source (At after the tick). The tick itself is always there; below half clarity it is the plain
	// old click (1240 Hz square, 8 ms, .1), above it the source's own colour, all of it within 20 ms so it stays one tick.
	SIGNAL47_API void Tick(int32 Source, float C, TFunctionRef<void(const FSound&)> Out);
	// The receiver texture's swell on the beats: a factor on the reception, 1 - Breath*C between beats, 1 on them (1 everywhere at C 0).
	SIGNAL47_API double Swell(int32 Source, double T, float C);
	// What passes the head at T, 0..1 (the deck's needles and band display, AudioLevel): the beat's kick, falling off after it.
	SIGNAL47_API float Level(int32 Source, double T, float C);

	// ---- the graph ----
	// The rhythm's rise on the tape trace at T of a take Length long, in the old pulse's height (1 at most); the trace's hiss is the
	// widget's own, raised by NoiseLift as the clarity falls.
	SIGNAL47_API float Trace(int32 Source, double T, double Length, float C);
	inline float NoiseLift(float C) { return 1.f + 1.2f * (1.f - FMath::Clamp(C, 0.f, 1.f)); }
	// An extra tick's rise on the trace, D seconds from it (its tick height 1 at most).
	SIGNAL47_API float TickTrace(int32 Source, double D, float C);
	// The DATA page's spectrogram, 0..1: the source at T of the take, Pitch 0..1 up; HalfCol half a column in seconds (a beat always
	// lights its column). And an extra tick D seconds away.
	SIGNAL47_API float Spectro(int32 Source, double T, double Length, float Pitch, float C, double HalfCol);
	SIGNAL47_API float TickSpectro(int32 Source, double D, float Pitch, float C, double HalfCol);

	// ---- the recording ----
	// The rhythm as samples at T (the captured pulsar tape adds this to its texture): the Sounds rendered as short bursts, a square
	// one exactly as the capture's old pulse (1 ms edges).
	SIGNAL47_API float Sample(int32 Source, double T, double Length, float C);
	// One sound's burst at Time.
	SIGNAL47_API float Burst(const FSound& S, double Time);

	// The source's pattern in words, or that it is lost in the noise (F10's listening line, the self-test); and the DATA page's short
	// word for how much of it a take shows, over its spectrogram.
	SIGNAL47_API FString Words(int32 Source, float C, bool bTicks);
	SIGNAL47_API const TCHAR* State(float C);

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
