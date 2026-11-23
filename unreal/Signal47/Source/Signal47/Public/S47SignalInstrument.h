#pragma once
#include "CoreMinimal.h"
#include "S47SignalBasis.h"

struct FS47Profile;
class FS47Rx;

// SIGNAL-EXT-03 (TODO «hørbart instrumentarbeid på tracking og receiver», 23 November): the receiver's three dials and the array are
// heard, each in its own way, on the shared signal basis (S47SignalBasis.h). Within the card's windows nothing changes: the card is the
// right setting, and the take, its gate (FS47Rx::Pass) and its saved quality are as they were. Off them each dial says what is wrong:
//   FREQUENCY  past the card's tolerance the beats slide in pitch (the beat note), more the further off; tuned back they sit still.
//   BANDWIDTH  the band's own hiss follows its width (narrower is quieter); below the card's window it cuts the source's own band and
//              the beats smear into each other; above it the hiss floods in and the pattern sinks in it. Narrower is not always better.
//   GAIN       the level of the beats; past the card's top the front end clips (the beats flatten, bright and faint alike, the hiss
//              turns to grit), sooner with a wide band; under its bottom the source sinks under the receiver's own floor. The take
//              level's drift (LOOP-DESK) is heard the same way: HIGH crunches, LOW sinks. Higher gain is not always better.
//   THE ARRAY  the source's own bearing, not only the card's: an off-source control and a source that is not where the card says
//              are heard as what they are (no perfect lock while the array points past the source); the dishes moving are heard as
//              fringes that slow and stop as they settle. Fewer dishes and the settle are the reception's own (ReceiverReception).
// The monitor is heard at TRACKING too, a little further off, so that a sweep of the array away and back is heard where it is made.
//
// SIGNAL-EXT-05 (TODO «lyd og visning må være enige om bevisene»): what is heard and what is shown build on the same events. The TUNE
// zoom and the waterfall kick on the beats the monitor plays, on its clock and as clearly as it hears them (Heard, Kick). The neighbour
// station's key, which the monitor used to let in now and then at random, is a neighbour at its own frequency, past every card's window:
// drawn on the zoom and the waterfall whenever it keys, heard only when the band reaches it, never on a take. The reel deck's ghost
// knocks fall on the take's own extra ticks, never at a time of their own. A retained take shows its source as clearly as the array was
// on the source's own bearing (TapeShare): pointed off it, the source's pattern sinks and whatever stays (the ticks) was not the sky's.
//
// Pure apart from two one-frame records (the session writes them, the receiver's monitor and displays read them the same frame;
// nothing is saved). No world, no audio, no Slate, no allocation. s47.signal.Instrument 1 (the default) on, 0 everything as before.
namespace S47SignalInstrument
{
	SIGNAL47_API bool On();

	// ---- the dials ----
	struct FHeard
	{
		float Through = 1.f;    // how much of the source's pattern the dials let through (a factor on the shared basis's clarity)
		float Signal = 1.f;     // the source texture's level (the monitor's source layer)
		float Noise = 1.f;      // the static's level (the band's own hiss, the clipping's grit)
		double Bandwidth = -1;  // what the monitor's filter opens to, kHz (-1: the dial's own)
		float Pitch = 0.f;      // Hz the beats slide by (the dial off the card's frequency)
		float Level = 1.f;      // the beats' loudness from GAIN (1 at the card's middle)
		float Smear = 0.f, Flood = 0.f, Overload = 0.f, Under = 0.f; // each 0..1: what is wrong, by ear
	};
	enum class EFault : uint8 { None, Smear, Flood, Overload, Under, Detuned };
	// Drift: the take level's needle past its tolerance (NeedleDrift), -1 LOW .. 1 HIGH; 0 when no take drifts.
	SIGNAL47_API FHeard Dials(const FS47Rx& Rx, const FS47Profile& Card, double Drift = 0.);
	SIGNAL47_API double NeedleDrift(double Needle, double Tolerance, double Range);
	SIGNAL47_API EFault Fault(const FHeard& H);
	// The CARRIER LOCK readout's word (nullptr: the old one), and the toast that says it once a job.
	SIGNAL47_API const TCHAR* Word(EFault F, bool bLocked);
	SIGNAL47_API FString Toast(EFault F, const FS47Profile& Card);
	// One beat of the rhythm as the dials shape it: pitch, smear, clipping and level. Never adds or moves a sound.
	SIGNAL47_API void Shape(S47SignalBasis::FSound& S, int32 Source, const FHeard& H);

	// ---- the array ----
	// One dish's share of a source so far off its pointing (the receiver's narrow beam, as FS47FreeformSession::ReceiverReception).
	SIGNAL47_API double Beam(double AzOff, double ElOff);
	// The source's own share against the card's bearing, for the dishes Dish(I, Az, El) reports (false: not on remote): 1 when the
	// source is where the array is sent (Off 0) or while the array is far from both; less on target when it is not there, more on it.
	SIGNAL47_API double TrueShare(int32 Count, TFunctionRef<bool(int32, double&, double&)> Dish, double AimAz, double AimEl, double OffDeg);
	// The dishes moving: their mean speed (degrees a second) smoothed, and the fringes' phase. Fringe: the factor on what is heard.
	struct FMotion { double Speed = 0, Phase = 0; };
	SIGNAL47_API void Track(FMotion& M, double Speed, double Dt);
	SIGNAL47_API float Moving(const FMotion& M);
	SIGNAL47_API float Fringe(const FMotion& M);
	// The shared basis's clarity as the dials and the moving array let it through.
	SIGNAL47_API float Clear(float BasisClarity, const FHeard& H, const FMotion& M);
	// The monitor heard from the TRACKING desk.
	constexpr double TrackingFar = .55;

	// ---- the monitor's frame (the session, then US47Audio::MonitorReceiver, the same frame) ----
	struct FMonitor { bool bSet = false, bOwnNeighbour = false; double Far = 1, SignalMul = 1, NoiseMul = 1, Bandwidth = -1; };
	SIGNAL47_API void SetMonitor(const FMonitor& Shape);
	SIGNAL47_API FMonitor TakeMonitor(); // and clears it

	// ---- what the monitor heard this frame (EXT-05: the displays read it) ----
	struct FNow { int32 Source = -1; double Clock = 0, Audio = 0, NeighbourMhz = 0; float Clarity = 0.f; uint64 Frame = 0; bool bSet = false; };
	SIGNAL47_API void Heard(int32 Source, double Clock, float Clarity, double Audio, double NeighbourMhz);
	SIGNAL47_API void Unheard();
	SIGNAL47_API bool HeardNow(FNow& Out); // false: nothing heard in the last frames
	// The displays' lift on the beats: 1 on a beat, 1 - KickDepth * C between them (1 everywhere at C 0); the most of it over Span s back.
	constexpr double KickDepth = .45;
	SIGNAL47_API float Kick(int32 Source, double Clock, float C, double Span = 0.);

	// ---- the neighbour station (EXT-05) ----
	// Its frequency for a card: past the card's window (its widest band, its tolerance and a margin) on one side, inside the zoom's window.
	SIGNAL47_API double NeighbourMhz(const FS47Profile& Card);
	// Its key on the monitor's clock (seconds): the marks whose onset is in (From, To], and whether it is down at T or in [From, To].
	SIGNAL47_API void NeighbourMarks(double From, double To, TFunctionRef<void(const S47SignalBasis::FSound&)> Out);
	SIGNAL47_API float NeighbourKeyed(double T);
	SIGNAL47_API float NeighbourKeyedOver(double From, double To);
	// How much of it the dials' passband lets through (0 wherever a card's take may run).
	SIGNAL47_API float NeighbourInBand(const FS47Rx& Rx, double NeighbourAt);

	// ---- the tape (EXT-05) ----
	// A retained take's share of its source, pointed where it was sent with the source Off degrees from there: 1 for Off 0.
	SIGNAL47_API double TapeShare(double OffDeg);
	// The reel deck's ghost knocks on the take's own extra ticks (the first, the first of the next group, the last): how many (0 to 3).
	SIGNAL47_API int32 GhostKnocks(const TArray<double>& Ticks, double (&Out)[3]);

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
