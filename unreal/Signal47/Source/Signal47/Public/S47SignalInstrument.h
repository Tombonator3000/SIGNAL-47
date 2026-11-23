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
// Pure apart from one one-frame record (the session writes it, the receiver's monitor reads it the same frame; nothing is saved). No
// world, no audio, no Slate, no allocation. s47.signal.Instrument 1 (the default) on, 0 everything as before.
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

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
