#pragma once

#include "CoreMinimal.h"

class US47Audio;
class FS47GainNode;
class FS47PannerNode;
class FS47BiquadFilterNode;
class FS47OscillatorNode;
class FS47BufferSourceNode;

// PLAYTEST-D74-20261115 (Tom, d74: «lys droner ... når spilleren er i nærheten skal de lage lyd: svak elektrisk summing og knitring som
// øker med nærhet»). The dusk orbs over the array (FS47FreeformDirector, the dusk_orb visit) were silent. Each lit orb now carries a faint
// electrical hum and a crackle, placed at the orb and moved with it (its own panner, inverse falloff), heard only within Reach. The hum is
// the sound workshop's "electrical_hum" recipe where the bank has it (the cabinets' hum, US47Audio::Hum), else the cabinets' own mains
// harmonics; the crackle is the licensed "radio_crackle_long" where it is, else the shared noise, gated into pops. Nothing new on disk.
// Close in the crackle grows faster than the hum: far off a hum you might be imagining, near it a spitting.
// ORB-HUM-20261127 (s47.audio.OrbHum 1, FS47OrbAscent::HumOn): the hum is the orb's own slow beating one (Raw/night/orbhum0, each orb a
// little off in pitch) in place of the electrical recipe, and the crackle is down to FS47OrbAscent::BuzzCrackleK: a little air.
// Without the recording, or 0: as before. Read when an orb's sound is built.
class SIGNAL47_API FS47OrbBuzz
{
public:
	static constexpr double Reach = 26.0, Close = 1.5, PanRef = 3.0;
	// Pure: the hum's and the crackle's level (before the panner's falloff) for an orb Dist metres off, shown at Show (0..1).
	static double HumLevel(double Dist, double Show = 1.0);
	static double CrackleLevel(double Dist, double Show = 1.0);
	// Pure: what reaches the ear of each, with the panner's falloff.
	static double HeardHum(double Dist);
	static double HeardCrackle(double Dist);
	// Pure: chance per second of a loud pop in the gated crackle (no recording), for Dist.
	static double PopsPerSecond(double Dist);
	// Pure: the chance of one in a frame of Dt seconds (Poisson, never above 1; Dt held to 0.1 s).
	static double PopChance(double Dist, double Dt);

	~FS47OrbBuzz();
	// Every frame for each orb: on (lit and in this area), where it is and where the ear is (three-space), how bright it shows.
	void Frame(US47Audio* Audio, bool bOn, const FVector& At, const FVector& Ear, double Show, double Dt);
	void Stop(double Fade = 0.25);
	bool Playing() const { return bBuilt; }
	double LastHum() const { return Hum; }
	double LastCrackle() const { return Crack; }
	static bool SelfTest(TArray<FString>& Lines);

private:
	bool Build(US47Audio* Audio);
	TWeakObjectPtr<US47Audio> Owner;
	FString MixKey;
	bool bBuilt = false, bMix = false, bOrbHum = false;
	double Hum = 0, Crack = 0, OffFor = 0;
	TSharedPtr<FS47GainNode> HumGain, CrackleGain, Gate;
	TSharedPtr<FS47PannerNode> Pan;
	TArray<TSharedPtr<FS47OscillatorNode>> Tones;
	TSharedPtr<FS47BufferSourceNode> Crackle, HumSrc;
	FRandomStream Rng;
};
