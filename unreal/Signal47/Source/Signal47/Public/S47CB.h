#pragma once

#include "CoreMinimal.h"
#include "S47WebAudio.h"

class US47Audio;

// core/cb.ts: the CB radio under the dash of the truck (Tom's improvements, 16 October: the CB is
// modelled but did nothing). Someone calls the truck: the squelch opens with a burst of hiss, a
// voice comes through as the channel's static breaking up in the rhythm of the words (D45-20261110, Tom:
// no more mumbled horn and its "wah wah"; the caption carries the words), each line captioned, and the squelch closes
// with a click of hiss. Through a narrower, harder speaker than the AM set, from the dash, at the
// radios' own level (AudioSys.radioBus). (N. Vega's recorded words, the bacall clone, are gone since
// VOICE-OUT-3, Tom 9 November 2026: her CB lines are captioned like the others.)

/** CBLine: the words, the voice that mumbles them (core/radio.ts Voice: 'host' | 'woman' | 'man' |
 *  'roswell' | 'boy' | 'news' | 'old') and who said it, for the caption. */
struct FS47CBLine { FString Text, Who, By; };

namespace S47CB
{
	// core/radio.ts, what the CB takes from it (here until the radio is ported): PITCH, syllables(), secsOf()
	SIGNAL47_API double Pitch(const FString& Voice);
	struct FSyllable { double At = 0, D = 0, F = 1; };
	/** The syllables of a line said in Secs: when each starts, how long it lasts, its pitch (times the
	 *  voice's own). A word gets one to four; the pitch wanders, the first of a word is a little higher,
	 *  a sentence falls at its end and a question rises. The same every time for the same line. */
	SIGNAL47_API TArray<FSyllable> Syllables(const FString& Text, double Secs);
	SIGNAL47_API double SecsOf(const FString& Text);
	/** D45-20261110: the bed a voice on a set is made of now: the bought lic:radio_static when the build has it, the
	 *  context's white noise when not (unset with no audio), and the gain that brings it to white noise's level. */
	struct FStaticBed { TSharedPtr<FS47AudioBuffer> Buffer; double Makeup = 1; };
	SIGNAL47_API FStaticBed StaticBed(const US47Audio* Audio);
	/** D45-20261110: one line said on a set as its static breaking up in the line's syllables (no pitch, no sweep), with dry
	 *  pops (Pop, or slices of the bed), into Dest from context time LineAt; Skip: seconds of the line already gone. Level
	 *  scales it (1: the CB). The sources it starts are added to Sources. Random each time. Call under the context's lock. */
	SIGNAL47_API void StaticLine(const TSharedRef<FS47AudioContext>& Ctx, const TSharedPtr<FS47AudioNode>& Dest, const FStaticBed& Bed, const TSharedPtr<FS47AudioBuffer>& Pop, const FString& Text, double Secs, double LineAt, double Skip, double Level, TArray<TSharedPtr<FS47BufferSourceNode>>& Sources);

	/** When the CB opens by itself on the old road (story/Chapter6.ts; FORSLAG.md, 20 October, punkt 6),
	 *  seconds from the squelch opening: nobody calls and nobody speaks. On the channel, small and a long
	 *  way off, an engine idling like the truck's own (its idle recording, a little slower and a long way
	 *  down; the field radio's made engine until that is in), which coughs twice and dies, as the engine
	 *  on Tomás' radio does (core/walkie.ts). The hiss goes with it and the channel stays open on nothing
	 *  for three seconds; then the squelch tail, and shut. CB_ENGINE */
	// ---------- CB-SOUND-20261115 (Tom 15 November: «CB-lyd ja, vi prøver»): real, low chatter in place of the white hiss ----------
	/** One of the recorded clips (Tools/cbsounds, staged as Content/Audio/Raw/cb/<Prefix><n>.wav): "cbmumble" (speech nobody makes
	 *  out, 2-6 s), "cbtail" (the squelch closing, under 1 s) or "cbbed" (the channel open on nothing, 4-8 s). Read once, at random,
	 *  never the one given last for that prefix; null when the build has none (the made sounds below stand in). */
	SIGNAL47_API TSharedPtr<FS47AudioBuffer> Clip(const FString& Prefix);
	SIGNAL47_API int32 Clips(const FString& Prefix);
	/** What an over is made of: the voice's pieces, played one after another until the over is done (empty: the static voice of
	 *  the line, StaticLine, at a third of the old level), and the squelch tail as the carrier drops (unset: a short soft breath of
	 *  the bed). */
	struct FOverSound { TArray<TSharedPtr<FS47AudioBuffer>> Voice; TSharedPtr<FS47AudioBuffer> Tail; };
	/** The recorded over when the build has the clips: mumble (or, bBed, the open channel's bed) and a tail. */
	SIGNAL47_API FOverSound Recorded(bool bBed = false);
	/** One over on the channel, into Dest from context time At, Secs long: a short soft squelch opening (20 ms up, gone in 80 ms:
	 *  no more .55 burst), the voice at Level (Sound.Voice, else Text as StaticLine much lower, else nothing), and the tail. Nothing
	 *  is left on after it: no hiss under the next line or after the last. Returns the context time its tail is done. The sources
	 *  it starts are added to Sources. Call under the context's lock. */
	SIGNAL47_API double Over(const TSharedRef<FS47AudioContext>& Ctx, const TSharedPtr<FS47AudioNode>& Dest, const FOverSound& Sound, const FStaticBed& Bed, const FString& Text, double Secs, double At, double Level, TArray<TSharedPtr<FS47BufferSourceNode>>& Sources);
	/** The channel by itself in the cab: overs of 1-4 s (Roll 0..1) with 15-60 s of nothing after each. */
	constexpr double AmbientSecs(double Roll) { return 1 + 3 * Roll; }
	constexpr double AmbientGap(double Roll) { return 15 + 45 * Roll; }
	/** The ambient scheduler, apart from the sound (the tests run it): In counts down while the player is in the cab and the CB is
	 *  free; true when an over starts now, Secs long, and In is then the over plus its silence. Out of the cab In is unset (-1);
	 *  the first over comes 7.5-30 s after getting in. */
	SIGNAL47_API bool AmbientStep(double& In, double Dt, bool bInCab, bool bBusy, double& Secs);

	struct FEngineTimes { double In = 0.5, Up = 1.4, Cough[2] = { 5.6, 6.9 }, Die = 8.0, Dead = 9.3, Tail = 12.3, End = 12.8; };
	SIGNAL47_API const FEngineTimes& ENGINE();
	/** The CB_ENGINE sequence from T0 (context time) into Dest, on any context (the tests render it
	 *  offline): the CB's own speaker (band-limited, a little clipping), its squelch, the engine.
	 *  Returns stop(), which silences it at once. engineOnChannel */
	SIGNAL47_API TFunction<void()> EngineOnChannel(const TSharedRef<FS47AudioContext>& Ctx, const TSharedPtr<FS47AudioNode>& Dest, const TSharedPtr<FS47AudioBuffer>& Noise, const TSharedPtr<FS47AudioBuffer>& Idle, double T0);
}

// CB
class SIGNAL47_API FS47CB : public TSharedFromThis<FS47CB>
{
public:
	explicit FS47CB(US47Audio* InAudio);

	/** A call is going on. */
	bool bBusy = false;
	/** While the engine is on the channel, where it comes out (the tests measure it there). */
	TSharedPtr<FS47AudioNode> Out;

	/** Plays a call from the truck at At (three.js terms), or in the cab with the player (unset).
	 *  OnLine is called as each line begins (for the caption, with how long it is), OnEnd when the
	 *  squelch has closed. Returns how long it takes, in seconds (0 if there is no sound yet or a
	 *  call is going on). */
	double Call(const TArray<FS47CBLine>& Lines, const TOptional<FVector>& At, TFunction<void(const FS47CBLine&, double)> OnLine, TFunction<void()> OnEnd = nullptr);
	/** The channel opens by itself with an engine on it (CB_ENGINE, EngineOnChannel): in the cab, a
	 *  little to the passenger side where the set hangs, into Dest (story/Chapter6.ts: the game's own
	 *  sounds, so the radios' level does not take it away). Idle: the truck's idle recording, or null.
	 *  Busy until Stop() or the end. Returns how long it takes (0 if there is no sound yet or a call is
	 *  going on). */
	double Engine(const TSharedPtr<FS47AudioBuffer>& Idle, const TSharedPtr<FS47AudioNode>& Dest);
	/** At once: a new night, the title, a save opened. */
	void Stop() { StopAmbient(); if (StopAll) { const TFunction<void()> F = StopAll; F(); } }
	/** CB-SOUND-20261115: the channel by itself while the player sits in the truck (S47CB::AmbientStep): now and then somebody else's
	 *  short over, low (about -28 dB), from the dash. Never over a call or the engine; out of the cab what is on goes at once.
	 *  Dt: seconds of play (not while paused). */
	void Ambient(double Dt, bool bInCab);
	/** Overs the channel has had by itself (the tests and the log). */
	int32 AmbientOvers() const { return AmbientCount; }

	static bool SelfTest(TArray<FString>& Lines);

private:
	void StopAmbient();
	/** The dash speaker: narrow, overdriven, into Pan; returns its input. */
	static TSharedRef<FS47GainNode> Speaker(const TSharedRef<FS47AudioContext>& Ctx, const TSharedPtr<FS47AudioNode>& Pan);
	TWeakObjectPtr<US47Audio> Audio;
	double AmbientIn = -1, AmbientFadeAt = -1;
	int32 AmbientCount = 0;
	TSharedPtr<FS47GainNode> AmbientOut;
	TArray<TSharedPtr<FS47BufferSourceNode>> AmbientSources;
	TFunction<void()> StopAll;
	uint32 StopId = 0, Calls = 0; // which stop() is the current one (cb.ts compares the functions)
};
