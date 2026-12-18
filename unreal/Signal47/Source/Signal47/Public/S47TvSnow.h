#pragma once

#include "CoreMinimal.h"

class US47Audio;
class FS47AudioNode;
class FS47GainNode;
class FS47BiquadFilterNode;
class FS47ScheduledSourceNode;

// TV-SNOW-20261127 (Tom 27 Nov: «tv forstyrrelse gir blip blip blop lyder som ikke passer, finn static snow gratis lyder eller lignende»).
// The sets' interference was heard as their test-card tone sliding about (the office's "odd" slides) or stepping in level (the motel's
// waver): blips. With s47.audio.TvSnow 1 (default) the sets sound as an analogue set does with no signal or a jammed one: snow. Made in
// the graph from the shared white noise (no recording): a broad hiss (high-passed at 180 Hz, its top closed further the weaker the snow,
// so faint snow is darker and full snow bright, and always below the 15.734 kHz line whine, which stays very faint), a little mains
// hum (60 and 120 Hz) and soft crackle (gated noise pops, more of them the stronger). Amount 0..1 is how much of the picture is snow,
// the same value the picture is drawn from; the levels follow it with a 12 ms time constant (there within 50 ms, gone with it). The
// card's tone does not slide or waver any more: it ducks under the snow. 0: the sets' sound exactly as before. Read when a set's
// sound is built and every frame.
class SIGNAL47_API FS47TvSnow
{
public:
	static bool On();
	static constexpr double Tau = .012;                     // seconds: the levels' time constant
	static constexpr double HumK = .1, CrackleK = .9;       // the hum and the crackle beside the hiss, before Amount
	// Pure, for Amount 0..1: the hiss's gain (times the set's Base), its low-pass, the pops a second, the hum's gain (times Base).
	static double Hiss(double Amount);
	static double Colour(double Amount);
	static double Pops(double Amount);
	static double Hum(double Amount);
	/** Estimated RMS of the hiss at Amount for Base (white noise .577 through the band 180 Hz..Colour). */
	static double HissRms(double Amount, double Base);

	/** Build into Out (the set's speaker, or its wall filter). False: no audio or no noise. */
	bool Build(US47Audio* Audio, const TSharedPtr<FS47AudioNode>& Out);
	bool Built() const { return HissG.IsValid(); }
	/** Every frame: how much of the picture is snow (0..1), the set's level for full snow (Base, its old SNOW_HISS-like gain into
	 *  the same output), the frame's Dt. */
	void Frame(double Amount, double Base, double Dt);
	/** Fade to nothing and stop the sources a moment later. */
	void Stop(double Fade = .03);
	static bool SelfTest(TArray<FString>& Lines);

private:
	TWeakObjectPtr<US47Audio> Owner;
	TSharedPtr<FS47GainNode> HissG, HumG, CrackleG, GateG;
	TSharedPtr<FS47BiquadFilterNode> ColourF;
	TArray<TSharedPtr<FS47ScheduledSourceNode>> Sources;
	FRandomStream Rng = FRandomStream(0x5e0f);
};
