// core/decoder.ts
#include "S47Decoder.h"

#include "S47Reel047.h"
#include "S47SignalVoice.h"

namespace
{
	// the 4-group rises through a minor seventh chord, the 7-group falls back down
	const double DEG_A[4] = { 0, 3, 7, 10 };
	const double DEG_B[7] = { 12, 10, 7, 5, 3, 2, 0 };
	const double F0 = 220;

	// (Unreal only, on Tom's request, 22.10: "vannvittig high-pitched piping" when the processor plays
	// the signal. The playback departs from the web version here to be warm and listenable: RAW plays
	// the tape at 1/TIME speed, so a slowed tape drops in pitch as a real deck's does, and at about
	// 0.35 rather than 0.9, to sit with the room; a tape tone, two gentle low-passes at 3.4 kHz, on the
	// processor's output; the bells lose their thin partial at 3.004 times the note, and the whistle on
	// TAPE A is an octave lower. FS47DecoderPlayer::bWebSound gives the web version's sound back, for
	// the audio tour's before and after.)
	const double RAW_LEVEL = 0.35, WEB_RAW_LEVEL = 0.9;
	const double TONE_HZ = 3400;
}

bool FS47DecoderPlayer::bWebSound = false;

double FS47DecoderPlayer::RawLevel() const { return bWebSound ? WEB_RAW_LEVEL : RAW_LEVEL; }
double FS47DecoderPlayer::RawRate() const
{
	if (bWebSound) return 1.0;
	const double PitchFactor = FMath::Pow(2.0, Params.Pitch / 12.0);
	const double TimeRate = 1.0 / FMath::Max(0.25, Params.Stretch);
	return FMath::Clamp(PitchFactor * TimeRate, 0.1, 4.0);
}
double FS47DecoderPlayer::WetGain() const { return bWebSound ? (0.15 + 1.1 * Params.Space) : (1.35 * Params.Space); }
double FS47DecoderPlayer::DryGain() const { return bWebSound ? (1.0 - 0.45 * Params.Space) : (1.0 - 0.62 * Params.Space); }

double FS47DecoderPlayer::FourDegree(int32 I) { return DEG_A[FMath::Clamp(I, 0, 3)]; }
double FS47DecoderPlayer::SevenDegree(int32 I) { return DEG_B[FMath::Clamp(I, 0, 6)]; }

// ---------- (Unreal) the level the VU meters read ----------

void FS47LevelMeter::Process(int64 Quantum)
{
	PullInputs(Quantum, In);
	Out = In;
	double S = 0;
	for (int32 C = 0; C < In.Channels; ++C) for (int32 J = 0; J < S47Quantum; ++J) S += double(In.D[C][J]) * In.D[C][J];
	Sum += S / FMath::Max(1, In.Channels);
	Frames += S47Quantum;
}

double FS47LevelMeter::Take()
{
	FScopeLock L(&Ctx->Lock);
	// (the audio thread renders in blocks, not once a frame: a frame that no block came through keeps
	// the last block's level, else the meters would read silence between the blocks)
	if (Frames > 0) Held = FMath::Sqrt(Sum / double(Frames));
	Sum = 0; Frames = 0;
	return Held;
}

FS47DecoderPlayer::FS47DecoderPlayer(const TSharedRef<FS47AudioContext>& InCtx, const TSharedPtr<FS47AudioNode>& Dest, const FVector& At, const TSharedPtr<FS47AudioBuffer>& InNoise)
	: Ctx(InCtx), Noise(InNoise)
{
	FS47AudioContext::FBatch B(*Ctx);
	const TSharedRef<FS47PannerNode> Pan = Ctx->CreatePanner();
	Pan->PanningModel = TEXT("equalpower"); Pan->SetDistanceModel(TEXT("inverse")); Pan->RefDistance = 1.6; Pan->RolloffFactor = 1.1; Pan->MaxDistance = 40;
	Pan->PositionX.SetValue(At.X); Pan->PositionY.SetValue(At.Y); Pan->PositionZ.SetValue(At.Z);
	Pan->Connect(Dest);
	// (Unreal: the meter between the output and the panner, for the VU unit; it passes everything on)
	Meter = MakeShared<FS47LevelMeter>(Ctx);
	Meter->Connect(Pan);
	Out = Ctx->CreateGain(); Out->Gain.SetValue(0);
	// (Unreal only: the tape tone, see above; open wide for the web version's sound)
	TSharedPtr<FS47AudioNode> Last = Out;
	for (int32 I = 0; I < 2; ++I)
	{
		const TSharedRef<FS47BiquadFilterNode> Tone = Ctx->CreateBiquadFilter(); Tone->SetType(TEXT("lowpass"));
		Tone->Frequency.SetValue(bWebSound ? 22000 : TONE_HZ); Tone->Q.SetValue(-3);
		Last->Connect(Tone); Last = Tone;
	}
	if (!bWebSound)
	{
		// Soft ceiling limiter: transparent linear pass-through up to |x| <= 0.85,
		// C1-smooth saturation up to +-0.95 so stacked notes/reverb never clip [-1, 1].
		const TSharedRef<FS47WaveShaperNode> Limiter = Ctx->CreateWaveShaper();
		constexpr int32 LimiterSamples = 2049;
		Limiter->Curve.SetNumUninitialized(LimiterSamples);
		for (int32 I = 0; I < LimiterSamples; ++I)
		{
			const double X = (2.0 * double(I) / double(LimiterSamples - 1)) - 1.0;
			const double Ax = FMath::Abs(X);
			double Y = X;
			if (Ax > 0.85)
			{
				const double T = (Ax - 0.85) / 0.15;
				const double S = 0.85 + 0.15 * (T - (T * T * T) / 3.0);
				Y = X >= 0.0 ? S : -S;
			}
			Limiter->Curve[I] = float(Y);
		}
		Last->Connect(Limiter);
		Last = Limiter;
	}
	Last->Connect(Meter);
	Dry = Ctx->CreateGain(); Dry->Gain.SetValue(DryGain()); Dry->Connect(Out);
	Wet = Ctx->CreateGain(); Wet->Gain.SetValue(WetGain()); Verb = MakeVerb(3.6);
	Verb->Connect(Out);
}

FS47DecoderPlayer::~FS47DecoderPlayer()
{
	// (Unreal: the reverb's feedback loops hold each other; they are let go once its tail is out)
	const TArray<TSharedPtr<FS47AudioNode>> Loops = VerbLoops;
	Ctx->SetTimeout(5.0, [Loops] { for (const TSharedPtr<FS47AudioNode>& L : Loops) L->Disconnect(); });
}

TSharedPtr<FS47AudioNode> FS47DecoderPlayer::MakeVerb(double Secs)
{
	// impulse(ctx, 3.6): decaying noise, a little darker at the end. (Unreal: no ConvolverNode in
	// S47WebAudio: four feedback combs, low-passed in the loop, falling off over the same seconds, at
	// about the level the browser's normalized convolver gives a noise.)
	const TSharedRef<FS47GainNode> In = Ctx->CreateGain(), Sum = Ctx->CreateGain();
	Sum->Gain.SetValue(bWebSound ? 0.1 : 0.34);
	if (!bWebSound)
	{
		// Distinct early reflections (11-26 ms) give SPACE an immediate bunker/room sense
		// before the darker late tail blooms. Feedforward only, so they release cleanly.
		const TSharedRef<FS47BiquadFilterNode> EarlyLp = Ctx->CreateBiquadFilter();
		EarlyLp->SetType(TEXT("lowpass")); EarlyLp->Frequency.SetValue(2800); EarlyLp->Q.SetValue(-6);
		In->Connect(EarlyLp);
		const struct { double Delay, Gain, Pan; } Taps[3] = {
			{ 0.0113, 0.30, -0.55 },
			{ 0.0191, 0.24,  0.55 },
			{ 0.0257, 0.18, -0.25 },
		};
		for (const auto& Tap : Taps)
		{
			const TSharedRef<FS47DelayNode> Ed = Ctx->CreateDelay(0.05); Ed->DelayTime.SetValue(Tap.Delay);
			const TSharedRef<FS47GainNode> Eg = Ctx->CreateGain(); Eg->Gain.SetValue(Tap.Gain);
			const TSharedRef<FS47StereoPannerNode> Ep = Ctx->CreateStereoPanner(); Ep->Pan.SetValue(Tap.Pan);
			EarlyLp->Connect(Ed); Ed->Connect(Eg); Eg->Connect(Ep); Ep->Connect(Sum);
		}
	}
	const double Delays[4] = { 0.0297, 0.0371, 0.0411, 0.0437 };
	const double Pans[4] = { -0.45, 0.45, -0.20, 0.20 };
	const double T60 = Secs * (bWebSound ? 0.7 : 0.78);
	const double LpFreq = bWebSound ? 4200.0 : 3600.0;
	for (int32 I = 0; I < 4; ++I)
	{
		const double Dl = Delays[I];
		const TSharedRef<FS47GainNode> Node = Ctx->CreateGain();
		const TSharedRef<FS47DelayNode> Dn = Ctx->CreateDelay(0.1); Dn->DelayTime.SetValue(Dl);
		// (the lowpass's Q is in dB, as the specification has it: at 0 dB its peak just under 4.2 kHz took
		// the loop's gain over one with the feedback, and the tail grew without end, minutes into a
		// playback or seconds into a key's tail, as the VU meters showed. At -6 dB it has no peak and the
		// loop stays under one at every frequency.)
		const TSharedRef<FS47BiquadFilterNode> Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(LpFreq); Lp->Q.SetValue(-6);
		const TSharedRef<FS47GainNode> Fb = Ctx->CreateGain(); Fb->Gain.SetValue(FMath::Pow(10.0, -3 * Dl / T60));
		In->Connect(Node); Node->Connect(Dn); Dn->Connect(Lp); Lp->Connect(Fb); Fb->Connect(Node);
		if (bWebSound)
		{
			Lp->Connect(Sum);
		}
		else
		{
			const TSharedRef<FS47StereoPannerNode> Sp = Ctx->CreateStereoPanner();
			Sp->Pan.SetValue(Pans[I]);
			Lp->Connect(Sp); Sp->Connect(Sum);
		}
		VerbLoops.Add(Fb);
	}
	// (the output: the sum; its input: In)
	Wet->Connect(In);
	return Sum;
}

void FS47DecoderPlayer::Apply(const FS47DecoderSet& P)
{
	if (P.Mode) Params.Mode = *P.Mode;
	if (P.Pitch && FMath::IsFinite(*P.Pitch)) Params.Pitch = FMath::Clamp(*P.Pitch, -24.0, 24.0);
	if (P.Stretch && FMath::IsFinite(*P.Stretch)) Params.Stretch = FMath::Max(0.25, *P.Stretch);
	if (P.Space && FMath::IsFinite(*P.Space)) Params.Space = FMath::Clamp(*P.Space, 0.0, 1.0);
}

void FS47DecoderPlayer::Start(const FS47DecoderSet& P)
{
	Apply(P);
	StopVoices();
	FS47AudioContext::FBatch B(*Ctx);
	const double Now = Ctx->CurrentTime();
	bPlaying = true;
	bPhrase = false; KeyAt = -1; // (Unreal: the tape over the answer, if it was still playing by itself; a key's light)
	T0 = Now + 0.15; Next = 0; Cycle = 0; Started = Now; Marks.Reset();
	Out->Gain.CancelScheduledValues(Now);
	Ducked = 1;
	Out->Gain.SetTargetAtTime(0.9, Now, 0.2);
	Wet->Gain.CancelScheduledValues(Now); Wet->Gain.SetValue(WetGain());
	Dry->Gain.CancelScheduledValues(Now); Dry->Gain.SetValue(DryGain());
	if (Params.Mode == TEXT("raw"))
	{
		TSharedPtr<FS47AudioNode> RawDest = Dry;
		if (!bWebSound)
		{
			RawBus = Ctx->CreateGain(); RawBus->Gain.SetValue(1.25);
			RawWet = Ctx->CreateGain(); RawWet->Gain.SetValue(0.38);
			RawBus->Connect(Dry); RawBus->Connect(RawWet); RawWet->Connect(Wet);
			RawDest = RawBus;
		}
		Raw = MakeShared<FS47SignalVoice>(Ctx, RawDest, Noise, RawRate(), ContactTexture, NebulaTexture);
		Raw->Frame(1, RawLevel(), 0);
	}
	else StartPad();
}

void FS47DecoderPlayer::Set(const FS47DecoderSet& P)
{
	const FString Mode = Params.Mode;
	const double K0 = Params.Stretch;
	const double P0 = Params.Pitch;
	Apply(P);
	if (!bPlaying)
	{
		if (!bPhrase)
		{
			FS47AudioContext::FBatch B(*Ctx);
			const double Now = Ctx->CurrentTime();
			Wet->Gain.CancelScheduledValues(Now); Wet->Gain.SetValue(WetGain());
			Dry->Gain.CancelScheduledValues(Now); Dry->Gain.SetValue(DryGain());
		}
		return;
	}
	if (P.Mode && *P.Mode != Mode) { Start(); return; }
	ApplySpace();
	if (Pad) TunePad();
	const bool bStretchChanged = !FMath::IsNearlyEqual(K0, Params.Stretch);
	const bool bPitchChanged = !FMath::IsNearlyEqual(P0, Params.Pitch);
	if (bStretchChanged && !bWebSound && !Raw.IsValid())
	{
		// keep harmonized phase aligned when TIME changes mid-playback
		const double Now = Ctx->CurrentTime();
		T0 = Now - (Now - T0) * Params.Stretch / K0;
	}
	if (Raw.IsValid())
	{
		if (bStretchChanged)
		{
			// (Unreal only) the tape changes speed where it is, and its pitch with it
			const double Now = Ctx->CurrentTime();
			Started = Now - (Now - Started) * Params.Stretch / K0;
		}
		if (bStretchChanged || bPitchChanged) Raw->SetRate(RawRate());
	}
}

void FS47DecoderPlayer::Stop()
{
	if (!bPlaying && !bPhrase) return;
	bPlaying = false;
	bPhrase = false; // (Unreal: the answer stopped with it; what is scheduled of it plays on silent)
	Current = -1;
	FS47AudioContext::FBatch B(*Ctx);
	Out->Gain.SetTargetAtTime(0, Ctx->CurrentTime(), 0.25);
	const TSharedPtr<FS47SignalVoice> R = Raw;
	const TSharedPtr<FS47GainNode> Rb = RawBus, Rw = RawWet;
	const TOptional<FPad> P = Pad;
	Raw.Reset(); RawBus.Reset(); RawWet.Reset(); Pad.Reset();
	Ctx->SetTimeout(1.2, [R, Rb, Rw, P] { if (R.IsValid()) R->Stop(); if (Rb.IsValid()) Rb->Disconnect(); if (Rw.IsValid()) Rw->Disconnect(); if (P) for (const TSharedPtr<FS47OscillatorNode>& O : P->Oscs) O->Stop(); });
}

void FS47DecoderPlayer::StopVoices()
{
	if (Raw.IsValid()) { Raw->Stop(); Raw.Reset(); }
	RawBus.Reset(); RawWet.Reset();
	if (Pad)
	{
		const FPad P = *Pad;
		Pad.Reset();
		FS47AudioContext::FBatch B(*Ctx);
		P.Gain->Gain.SetTargetAtTime(0, Ctx->CurrentTime(), 0.1);
		Ctx->SetTimeout(0.6, [P] { for (const TSharedPtr<FS47OscillatorNode>& O : P.Oscs) O->Stop(); });
	}
}

void FS47DecoderPlayer::ApplySpace()
{
	const double Now = Ctx->CurrentTime();
	Wet->Gain.SetTargetAtTime(WetGain(), Now, 0.1);
	Dry->Gain.SetTargetAtTime(DryGain(), Now, 0.1);
}

void FS47DecoderPlayer::StartPad()
{
	// a slow pad under the harmonized playback: two detuned saws through a low filter
	FS47AudioContext::FBatch B(*Ctx);
	FPad P;
	P.Gain = Ctx->CreateGain(); P.Gain->Gain.SetValue(0);
	P.Filter = Ctx->CreateBiquadFilter(); P.Filter->SetType(TEXT("lowpass")); P.Filter->Frequency.SetValue(650); P.Filter->Q.SetValue(0.7);
	P.Filter->Connect(P.Gain); P.Gain->Connect(Dry); P.Gain->Connect(Wet);
	for (const double Cents : { 0.0, 7.0, -5.0 })
	{
		const TSharedRef<FS47OscillatorNode> O = Ctx->CreateOscillator(); O->SetType(TEXT("sawtooth")); O->Detune.SetValue(Cents); O->Connect(P.Filter); O->Start();
		P.Oscs.Add(O);
	}
	const TSharedRef<FS47OscillatorNode> Lfo = Ctx->CreateOscillator(); Lfo->Frequency.SetValue(0.07);
	const TSharedRef<FS47GainNode> Ld = Ctx->CreateGain(); Ld->Gain.SetValue(260);
	Lfo->Connect(Ld); Ld->Connect(P.Filter->Frequency); Lfo->Start();
	P.Oscs.Add(Lfo);
	Pad = P;
	TunePad();
}

void FS47DecoderPlayer::TunePad()
{
	const double F = F0 / 2 * FMath::Pow(2.0, Params.Pitch / 12);
	const double Now = Ctx->CurrentTime();
	const double Tau = bWebSound ? 0.3 : 0.06;
	for (int32 I = 0; I < 3 && I < Pad->Oscs.Num(); ++I) Pad->Oscs[I]->Frequency.SetTargetAtTime(I == 2 ? F * 1.5 : F, Now, Tau);
	if (!bWebSound && Pad->Filter.IsValid())
	{
		const double Cut = FMath::Clamp(650.0 * FMath::Pow(2.0, Params.Pitch / 20.0), 420.0, 1100.0);
		Pad->Filter->Frequency.SetTargetAtTime(Cut, Now, Tau);
	}
}

void FS47DecoderPlayer::Note(double At, double Deg, double Len, bool bFirst, double Kx)
{
	// one note of the harmonized playback: a soft bell (sine, octave and a slightly sharp twelfth),
	// the harmonizer's fifth and octave a few milliseconds late, a bass under the first note of a group
	// (Unreal: Kx, the clock of the answer when it plays by itself; else the panel's TIME)
	const double Stretch = Kx > 0 ? Kx : Params.Stretch;
	const double F = F0 * FMath::Pow(2.0, (Deg + Params.Pitch) / 12);
	auto Voice = [&](double Freq, double Gain, double Delay, double Dur)
	{
		const double T = At + Delay;
		const TSharedRef<FS47GainNode> Env = Ctx->CreateGain(); Env->Gain.SetValueAtTime(0, T);
		const double Attack = FMath::Min(0.04, 0.01 * Stretch);
		Env->Gain.LinearRampToValueAtTime(Gain, T + Attack);
		if (!bWebSound)
		{
			// hold the body of the pulse clearly, then decay cleanly so fast and slow TIME values stay distinct
			const double Hold = FMath::Clamp(0.45 * Len, 0.03, 0.28);
			if (Attack + Hold < Dur * 0.9) Env->Gain.LinearRampToValueAtTime(Gain * 0.72, T + Attack + Hold);
		}
		Env->Gain.ExponentialRampToValueAtTime(0.0008, T + Dur);
		Env->Connect(Dry); Env->Connect(Wet);
		const struct { double Mul, G; const TCHAR* Type; } Parts[3] = { { 1, 1, TEXT("sine") }, { 2, 0.28, TEXT("triangle") }, { 3.004, 0.07, TEXT("sine") } };
		for (const auto& Pt : Parts)
		{
			if (Pt.Mul > 3 && !bWebSound) continue; // (Unreal: no thin partial, see above)
			const TSharedRef<FS47OscillatorNode> O = Ctx->CreateOscillator(); O->SetType(Pt.Type); O->Frequency.SetValue(Freq * Pt.Mul);
			const TSharedRef<FS47GainNode> Og = Ctx->CreateGain(); Og->Gain.SetValue(Pt.G); O->Connect(Og); Og->Connect(Env);
			O->Start(T); O->Stop(T + Dur + 0.05);
		}
	};
	const double Dur = bWebSound ? (0.35 + Len * 2.2) : (0.11 + Len * 1.05);
	const double Stagger = bWebSound ? 0.012 : FMath::Clamp(0.009 + 0.003 * Stretch, 0.010, 0.028);
	Voice(F, 0.11, 0, Dur);
	Voice(F * FMath::Pow(2.0, 7.0 / 12), 0.045, Stagger, Dur * 0.9);
	Voice(F * 2, 0.03, bWebSound ? 0.019 : Stagger * 1.6, Dur * 0.8);
	if (bFirst)
	{
		const double T = At;
		const double BassDur = (bWebSound ? 1.2 : 0.95) * Stretch;
		const TSharedRef<FS47OscillatorNode> O = Ctx->CreateOscillator();
		if (!bWebSound) O->SetType(TEXT("triangle"));
		O->Frequency.SetValue(F0 / 4 * FMath::Pow(2.0, Params.Pitch / 12));
		const TSharedRef<FS47GainNode> G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(0.16, T + 0.02); G->Gain.ExponentialRampToValueAtTime(0.0008, T + BassDur);
		O->Connect(G); G->Connect(Dry); G->Connect(Wet); O->Start(T); O->Stop(T + BassDur + 0.1);
	}
	if (Pad) Pad->Gain->Gain.SetTargetAtTime(bFirst ? (bWebSound ? 0.05 : 0.042) : (bWebSound ? 0.035 : 0.020), At, (bWebSound ? 0.4 : 0.3) * Stretch);
}

void FS47DecoderPlayer::Duck(double K)
{
	if ((!bPlaying && !bPhrase) || FMath::IsNearlyEqual(K, Ducked)) return;
	Ducked = K;
	Out->Gain.SetTargetAtTime(0.9 * K, Ctx->CurrentTime(), 0.3);
}

// ---------- (Unreal only, on Tom's request) the ANSWER row's keys, and the answer by itself ----------

void FS47DecoderPlayer::Key(int32 I)
{
	FS47AudioContext::FBatch B(*Ctx);
	const double Now = Ctx->CurrentTime();
	I = FMath::Clamp(I, 0, 6);
	if (!bPlaying && !bPhrase)
	{
		// the output is shut while nothing plays: open for the note and its tail in the reverb, shut after
		Out->Gain.CancelScheduledValues(Now);
		Out->Gain.SetValueAtTime(Out->Gain.Value(), Now);
		Out->Gain.SetTargetAtTime(0.9, Now, 0.01);
		Out->Gain.SetTargetAtTime(0, Now + 0.35 + 0.11 * Params.Stretch * 2.2 + 3.6, 0.5);
		ApplySpace();
		// its bar on the displays while it sounds (the playback lights its own when it plays)
		KeyAt = Now + 0.02; KeyI = 4 + I;
	}
	Note(Now + 0.02, DEG_B[I], 0.11 * Params.Stretch, false);
}

void FS47DecoderPlayer::Phrase(const TArray<double>& Seven, const FS47AnswerTimes& Tm, const TSharedPtr<FS47AudioBuffer>& Voice)
{
	// whatever plays stops where it is (the pad and the raw voice let go), and the processor gives the
	// answer back by itself: the four, the gap, the seven as they were keyed, on a slower clock, with
	// the bass under the first of each group; the reverb opens up to all of it by the last note
	StopVoices();
	bPlaying = false; Current = -1; KeyAt = -1;
	FS47AudioContext::FBatch B(*Ctx);
	const double Now = Ctx->CurrentTime(), K = Tm.K;
	bPhrase = true; Marks.Reset(); Ducked = 1;
	PhraseEnd = Now + Tm.End(); PhraseK = K;
	Out->Gain.CancelScheduledValues(Now);
	Out->Gain.SetValueAtTime(Out->Gain.Value(), Now);
	Out->Gain.SetTargetAtTime(0.9, Now, 0.2);
	const double W0 = WetGain(), D0 = DryGain();
	Wet->Gain.CancelScheduledValues(Now); Wet->Gain.SetValueAtTime(W0, Now); Wet->Gain.LinearRampToValueAtTime(1.6, Now + Tm.Last());
	Dry->Gain.CancelScheduledValues(Now); Dry->Gain.SetValueAtTime(D0, Now); Dry->Gain.LinearRampToValueAtTime(0.45, Now + Tm.Last());
	for (int32 I = 0; I < 4; ++I) { Note(Now + Tm.Four(I), DEG_A[I], 0.11 * K, I == 0, K); Marks.Add({ Now + Tm.Four(I), I }); }
	for (int32 J = 0; J < 7 && J < Seven.Num(); ++J) { Note(Now + Tm.Seven(J), Seven[J], 0.11 * K, J == 0, K); Marks.Add({ Now + Tm.Seven(J), 4 + J }); }
	// the room's reverb back as the panel has it once the wire comes (a small sound, close)
	Wet->Gain.SetValueAtTime(1.6, Now + Tm.Wire()); Wet->Gain.LinearRampToValueAtTime(W0 * 0.5, Now + Tm.Wire() + 0.8);
	Dry->Gain.SetValueAtTime(0.45, Now + Tm.Wire()); Dry->Gain.LinearRampToValueAtTime(1, Now + Tm.Wire() + 0.8);
	Wire(Now + Tm.Wire(), Seven, Tm, Voice);
	Out->Gain.SetTargetAtTime(0, Now + Tm.End(), 0.3);
}

void FS47DecoderPlayer::Wire(double At, const TArray<double>& Seven, const FS47AnswerTimes& Tm, const TSharedPtr<FS47AudioBuffer>& Voice)
{
	// TAPE A: a wire recording from 1947, small and close, the field line from C into the hut. Its hiss;
	// someone out on the line whistling the four and the seven as they were keyed; the seven coming back,
	// slow, as the processor has just played them, in the hut and close to its microphone (1947 took in
	// this night: HISTORIE.md); the field telephone rung by its handle
	// (the crank bell reel 047 has, S47Reel047.h); T. Vega's correction, the line's own recording; the
	// cutters, and then nothing on the wire at all, not even the hiss
	auto Off = [&Tm](double T) { return T - Tm.Wire(); };
	const double Crank = Off(Tm.Crank()), Cut = Off(Tm.Cut());
	const TSharedRef<FS47GainNode> Wg = Ctx->CreateGain(); Wg->Gain.SetValue(1);
	const TSharedRef<FS47BiquadFilterNode> Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(320);
	const TSharedRef<FS47BiquadFilterNode> Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(3400);
	Wg->Connect(Hp); Hp->Connect(Lp); Lp->Connect(Dry); Lp->Connect(Wet);
	// the cut: everything on the wire stops at once
	Wg->Gain.SetValueAtTime(1, At + Cut + 0.05); Wg->Gain.LinearRampToValueAtTime(0, At + Cut + 0.056);
	if (Noise.IsValid())
	{
		const TSharedRef<FS47BufferSourceNode> N = Ctx->CreateBufferSource(); N->Buffer = Noise; N->bLoop = true;
		const TSharedRef<FS47BiquadFilterNode> Nb = Ctx->CreateBiquadFilter(); Nb->SetType(TEXT("bandpass")); Nb->Frequency.SetValue(2200); Nb->Q.SetValue(0.6);
		const TSharedRef<FS47GainNode> Ng = Ctx->CreateGain(); Ng->Gain.SetValueAtTime(0, At); Ng->Gain.LinearRampToValueAtTime(0.06, At + 0.5);
		N->Connect(Nb); Nb->Connect(Ng); Ng->Connect(Wg); N->Start(At); N->Stop(At + Cut + 0.2);
		// the cutters through copper, close to the microphone: a click and a bright crunch, then the end
		const TSharedRef<FS47BufferSourceNode> C = Ctx->CreateBufferSource(); C->Buffer = Noise;
		const TSharedRef<FS47BiquadFilterNode> Cb = Ctx->CreateBiquadFilter(); Cb->SetType(TEXT("bandpass")); Cb->Frequency.SetValue(3800); Cb->Q.SetValue(1.4);
		const TSharedRef<FS47GainNode> Cg = Ctx->CreateGain(); Cg->Gain.SetValueAtTime(0, At + Cut - 0.04); Cg->Gain.LinearRampToValueAtTime(0.5, At + Cut - 0.035); Cg->Gain.ExponentialRampToValueAtTime(0.001, At + Cut + 0.04);
		C->Connect(Cb); Cb->Connect(Cg); Cg->Connect(Wg); C->Start(At + Cut - 0.04); C->Stop(At + Cut + 0.06);
	}
	// the whistle: a sine with a breath of vibrato and the wire's wow, each note pushed in and let go
	const double W0 = Off(Tm.Whistle(0)) - 0.05, W1 = Off(Tm.Whistle(10)) + 0.35;
	const TSharedRef<FS47OscillatorNode> Wo = Ctx->CreateOscillator(); Wo->SetType(TEXT("sine"));
	const TSharedRef<FS47OscillatorNode> Vib = Ctx->CreateOscillator(); Vib->Frequency.SetValue(5.3);
	const TSharedRef<FS47GainNode> Vd = Ctx->CreateGain(); Vd->Gain.SetValue(14); Vib->Connect(Vd); Vd->Connect(Wo->Detune);
	const TSharedRef<FS47OscillatorNode> Wow = Ctx->CreateOscillator(); Wow->Frequency.SetValue(0.7);
	const TSharedRef<FS47GainNode> Wd = Ctx->CreateGain(); Wd->Gain.SetValue(9); Wow->Connect(Wd); Wd->Connect(Wo->Detune);
	const TSharedRef<FS47GainNode> We = Ctx->CreateGain(); We->Gain.SetValue(0);
	Wo->Connect(We); We->Connect(Wg);
	for (int32 J = 0; J < 11; ++J)
	{
		const double Deg = J < 4 ? DEG_A[J] : Seven.IsValidIndex(J - 4) ? Seven[J - 4] : DEG_B[J - 4];
		const double T = At + Off(Tm.Whistle(J));
		Wo->Frequency.SetValueAtTime(F0 * (bWebSound ? 4 : 2) * FMath::Pow(2.0, (Deg + Params.Pitch) / 12), T); // (Unreal: an octave down, see above)
		We->Gain.SetValueAtTime(0, T); We->Gain.LinearRampToValueAtTime(0.05, T + 0.04);
		We->Gain.SetValueAtTime(0.05, T + 0.22); We->Gain.LinearRampToValueAtTime(0, T + 0.27);
	}
	Wo->Start(At + W0); Wo->Stop(At + W1);
	Vib->Start(At + W0); Vib->Stop(At + W1);
	Wow->Start(At + W0); // (on through the seven back: stopped after them)
	// the seven back: the processor's bells as the wire took them down in the hut, an octave up, thin and
	// louder than the line, with the same wow in them (the wire's speed, not the notes')
	for (int32 J = 0; J < 7; ++J)
	{
		const double Deg = Seven.IsValidIndex(J) ? Seven[J] : DEG_B[J];
		const double T = At + Off(Tm.Back(J)), F = F0 * 2 * FMath::Pow(2.0, (Deg + Params.Pitch) / 12);
		const TSharedRef<FS47GainNode> Env = Ctx->CreateGain(); Env->Gain.SetValueAtTime(0, T);
		Env->Gain.LinearRampToValueAtTime(0.14, T + 0.03); Env->Gain.ExponentialRampToValueAtTime(0.0008, T + 1.6);
		Env->Connect(Wg);
		for (const double Mul : { 1.0, 1.5, 2.0 })
		{
			const TSharedRef<FS47OscillatorNode> O = Ctx->CreateOscillator(); O->Frequency.SetValue(F * Mul);
			const TSharedRef<FS47GainNode> G = Ctx->CreateGain(); G->Gain.SetValue(Mul == 1.0 ? 1.0 : 0.3);
			const TSharedRef<FS47GainNode> Wn = Ctx->CreateGain(); Wn->Gain.SetValue(6); Wow->Connect(Wn); Wn->Connect(O->Detune);
			O->Connect(G); G->Connect(Env); O->Start(T); O->Stop(T + 1.7);
		}
	}
	Wow->Stop(At + Off(Tm.Back(6)) + 1.8);
	// the field telephone, rung by its handle a little way off: two turns of the crank bell
	const TSharedRef<FS47BufferSourceNode> Bell = Ctx->CreateBufferSource(); Bell->Buffer = S47Reel047::CrankBell(*Ctx);
	const TSharedRef<FS47BiquadFilterNode> Bb = Ctx->CreateBiquadFilter(); Bb->SetType(TEXT("bandpass")); Bb->Frequency.SetValue(1300); Bb->Q.SetValue(0.7);
	const TSharedRef<FS47GainNode> Bg = Ctx->CreateGain(); Bg->Gain.SetValue(0.22);
	Bell->Connect(Bb); Bb->Connect(Bg); Bg->Connect(Wg); Bell->Start(At + Crank, 0, 3.0);
	// his correction, the line's own recording (the receiver in the hut has it; E10: the recorded voice
	// at 02:17:00, as the carrier ceased), far down the line; the cutters come in on its last word
	if (Voice.IsValid())
	{
		const TSharedRef<FS47BufferSourceNode> V = Ctx->CreateBufferSource(); V->Buffer = Voice;
		const TSharedRef<FS47GainNode> Vg = Ctx->CreateGain(); Vg->Gain.SetValue(0.55);
		V->Connect(Vg); Vg->Connect(Wg); V->Start(At + Off(Tm.Voice()));
	}
}

void FS47DecoderPlayer::Update()
{
	if (bPhrase)
	{
		// (Unreal) the answer playing by itself: which of its notes sounds now, and its end
		FS47AudioContext::FBatch B(*Ctx);
		const double Now = Ctx->CurrentTime(), K = PhraseK;
		while (Marks.Num() > 1 && Marks[1].At <= Now) Marks.RemoveAt(0);
		const FMark* M = Marks.Num() ? &Marks[0] : nullptr;
		Current = M && M->At <= Now && Now - M->At < 0.22 * K ? M->I : -1;
		if (Now >= PhraseEnd + 0.6) { bPhrase = false; Current = -1; ApplySpace(); }
		return;
	}
	if (!bPlaying)
	{
		// (Unreal) a key's note alone: its bar lit while it sounds
		if (KeyAt >= 0)
		{
			const double Now = Ctx->CurrentTime();
			Current = Now >= KeyAt && Now - KeyAt < 0.22 * Params.Stretch ? KeyI : -1;
			if (Now - KeyAt >= 0.22 * Params.Stretch) KeyAt = -1;
		}
		return;
	}
	FS47AudioContext::FBatch B(*Ctx);
	const double Now = Ctx->CurrentTime(), K = Params.Stretch;
	if (Raw.IsValid())
	{
		// the tape, slowed down: the same signal on a slower clock
		const double T = (Now - Started) / K;
		const S47SignalVoice::FPulse P = S47SignalVoice::PulseAt(T);
		if (bWebSound)
		{
			Raw->Frame(1, RawLevel(), T);
		}
		else
		{
			// Keep FS47SignalVoice's internal output steady at RawLevel() so its 120 ms gain smoothing
			// does not swallow Thump attacks, and articulate individual pulses/pauses on RawBus.
			const double PulseClarity = P.bOn ? 1.0 : (P.bGroup ? 0.55 : 0.25);
			Raw->Frame(PulseClarity, RawLevel(), T);
			if (RawBus.IsValid())
			{
				const double GateGain = P.bOn ? 1.25 : (P.bGroup ? 0.16 : 0.08);
				const double GateTau = P.bOn ? 0.012 : (P.bGroup ? 0.032 : 0.055);
				RawBus->Gain.SetTargetAtTime(GateGain, Now, GateTau);
			}
		}
		Current = P.bGroup ? 0 : -1;
		return;
	}
	const double Period = 5.2 * K;
	while (true)
	{
		const int32 I = Next;
		const double Local = I < 4 ? I * 0.22 : 2.1 + (I - 4) * 0.22;
		const double At = T0 + Local * K;
		if (At > Now + 0.25) break;
		if (At >= Now - 0.05)
		{
			Note(At, I < 4 ? DEG_A[I] : DEG_B[I - 4], 0.11 * K, I == 0 || I == 4);
			Marks.Add({ At, I });
		}
		Next++;
		if (Next > 10) { Next = 0; Cycle++; T0 += Period; }
	}
	while (Marks.Num() > 1 && Marks[1].At <= Now) Marks.RemoveAt(0);
	const FMark* M = Marks.Num() ? &Marks[0] : nullptr;
	Current = M && M->At <= Now && Now - M->At < 0.22 * K ? M->I : -1;
}

bool FS47DecoderPlayer::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&Lines, &bOk](bool bCond, const FString& What)
	{
		Lines.Add(FString::Printf(TEXT("%s decoder player: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *What));
		bOk &= bCond;
	};
	const bool bSavedWeb = bWebSound;
	bWebSound = false;

	// 1. Canon 4+7 degrees and bWebSound parity
	const bool bFourAsc = FourDegree(0) < FourDegree(1) && FourDegree(1) < FourDegree(2) && FourDegree(2) < FourDegree(3);
	const bool bSevenDesc = SevenDegree(0) > SevenDegree(1) && SevenDegree(1) > SevenDegree(2) && SevenDegree(2) > SevenDegree(3)
		&& SevenDegree(3) > SevenDegree(4) && SevenDegree(4) > SevenDegree(5) && SevenDegree(5) > SevenDegree(6);
	Check(bFourAsc && bSevenDesc && FourDegree(0) == 0 && SevenDegree(0) == 12 && SevenDegree(6) == 0,
		TEXT("canon 4+7 degrees preserve ascending 4-group and descending 7-group"));

	auto MakeNoise = [](const TSharedRef<FS47AudioContext>& InCtx)
	{
		const TSharedRef<FS47AudioBuffer> Nb = InCtx->CreateBuffer(1, 48000 * 2, 48000.f);
		FRandomStream Rng(47);
		for (int32 J = 0; J < Nb->Length(); ++J) Nb->GetChannelData(0)[J] = Rng.FRand() * 2 - 1;
		return Nb;
	};

	struct FMetrics
	{
		double Rms = 0, Peak = 0, MinSample = 0, MaxSample = 0, ZcrHz = 0, CentroidHz = 0, StereoDiff = 0;
		bool bFinite = true;
	};
	auto InUnitBounds = [](const FMetrics& M)
	{
		return M.bFinite && M.MinSample >= -1.0 && M.MaxSample <= 1.0 && M.Peak <= 1.0;
	};
	auto Analyze = [](const TArray<float>& Samples, int32 FromFrame, int32 ToFrame, float SampleRate) -> FMetrics
	{
		FMetrics OutM;
		const int32 TotalFrames = Samples.Num() / 2;
		const int32 FrameA = FMath::Clamp(FromFrame, 0, TotalFrames);
		const int32 FrameB = FMath::Clamp(ToFrame, FrameA, TotalFrames);
		if (FrameB <= FrameA) return OutM;
		double SumSq = 0, SumDiff = 0;
		int64 Crossings = 0;
		double Prev = 0.0;
		bool bHasPrev = false;
		for (int32 Fr = FrameA; Fr < FrameB; ++Fr)
		{
			const double L = Samples[Fr * 2], R = Samples[Fr * 2 + 1];
			if (!FMath::IsFinite(L) || !FMath::IsFinite(R)) { OutM.bFinite = false; return OutM; }
			const double Mono = 0.5 * (L + R);
			SumSq += 0.5 * (L * L + R * R);
			SumDiff += FMath::Abs(L - R);
			OutM.MinSample = FMath::Min(OutM.MinSample, FMath::Min(L, R));
			OutM.MaxSample = FMath::Max(OutM.MaxSample, FMath::Max(L, R));
			OutM.Peak = FMath::Max(OutM.Peak, FMath::Max(FMath::Abs(L), FMath::Abs(R)));
			if (bHasPrev && ((Prev <= 0.0 && Mono > 0.0) || (Prev >= 0.0 && Mono < 0.0))) ++Crossings;
			Prev = Mono;
			bHasPrev = true;
		}
		const int32 Count = FrameB - FrameA;
		OutM.Rms = FMath::Sqrt(SumSq / double(Count));
		OutM.StereoDiff = SumDiff / double(Count);
		OutM.ZcrHz = double(Crossings) * double(SampleRate) / (2.0 * double(Count));

		// Hann-windowed 4096-pt radix-2 FFT spectral centroid
		constexpr int32 FftN = 4096;
		if (Count >= FftN)
		{
			double TotalPow = 0.0, MomentPow = 0.0;
			TArray<double> Re, Im;
			Re.SetNumZeroed(FftN);
			Im.SetNumZeroed(FftN);
			for (int32 W0 = FrameA; W0 + FftN <= FrameB; W0 += FftN)
			{
				for (int32 J = 0; J < FftN; ++J)
				{
					const double Mono = 0.5 * (Samples[(W0 + J) * 2] + Samples[(W0 + J) * 2 + 1]);
					const double Hann = 0.5 - 0.5 * FMath::Cos(2.0 * PI * double(J) / double(FftN));
					Re[J] = Mono * Hann;
					Im[J] = 0.0;
				}
				for (int32 J = 1, KBit = 0; J < FftN; ++J)
				{
					int32 Bit = FftN >> 1;
					for (; KBit & Bit; Bit >>= 1) KBit ^= Bit;
					KBit ^= Bit;
					if (J < KBit) { Swap(Re[J], Re[KBit]); Swap(Im[J], Im[KBit]); }
				}
				for (int32 Len = 2; Len <= FftN; Len <<= 1)
				{
					const double Ang = -2.0 * PI / double(Len);
					const double WLenR = FMath::Cos(Ang), WLenI = FMath::Sin(Ang);
					for (int32 J = 0; J < FftN; J += Len)
					{
						double Wr = 1.0, Wi = 0.0;
						for (int32 M = 0; M < Len / 2; ++M)
						{
							const double Ur = Re[J + M], Ui = Im[J + M];
							const double Vr = Re[J + M + Len / 2] * Wr - Im[J + M + Len / 2] * Wi;
							const double Vi = Re[J + M + Len / 2] * Wi + Im[J + M + Len / 2] * Wr;
							Re[J + M] = Ur + Vr; Im[J + M] = Ui + Vi;
							Re[J + M + Len / 2] = Ur - Vr; Im[J + M + Len / 2] = Ui - Vi;
							const double NextWr = Wr * WLenR - Wi * WLenI;
							Wi = Wr * WLenI + Wi * WLenR;
							Wr = NextWr;
						}
					}
				}
				for (int32 KBin = 1; KBin < FftN / 2; ++KBin)
				{
					const double Freq = double(KBin) * double(SampleRate) / double(FftN);
					const double Pow = Re[KBin] * Re[KBin] + Im[KBin] * Im[KBin];
					TotalPow += Pow;
					MomentPow += Pow * Freq;
				}
			}
			OutM.CentroidHz = TotalPow > 0.0 ? MomentPow / TotalPow : 0.0;
		}
		return OutM;
	};

	struct FPulseTiming
	{
		double PeriodSecs = 0, Sharpness = 0, MaxEnv = 0, MinEnv = 0;
		int32 PulseCount = 0;
	};
	auto MeasurePulses = [](const TArray<float>& Samples, int32 FromFrame, int32 ToFrame, float SampleRate, bool bHighPass) -> FPulseTiming
	{
		FPulseTiming OutP;
		const int32 TotalFrames = Samples.Num() / 2;
		const int32 FrameA = FMath::Clamp(FromFrame, 0, TotalFrames);
		const int32 FrameB = FMath::Clamp(ToFrame, FrameA, TotalFrames);
		const int32 WinFrames = FMath::Max(1, FMath::RoundToInt(0.01f * SampleRate));
		const double WinSecs = double(WinFrames) / double(SampleRate);
		TArray<double> Env;
		double HpX = 0.0, HpY = 0.0;
		constexpr double HpAlpha = 0.975;
		for (int32 W0 = FrameA; W0 + WinFrames <= FrameB; W0 += WinFrames)
		{
			double Sq = 0.0;
			for (int32 J = 0; J < WinFrames; ++J)
			{
				const double Mono = 0.5 * (Samples[(W0 + J) * 2] + Samples[(W0 + J) * 2 + 1]);
				double V = Mono;
				if (bHighPass)
				{
					V = Mono - HpX + HpAlpha * HpY;
					HpX = Mono;
					HpY = V;
				}
				Sq += V * V;
			}
			Env.Add(FMath::Sqrt(Sq / double(WinFrames)));
		}
		if (Env.Num() < 3) return OutP;
		TArray<double> Sm;
		Sm.SetNumUninitialized(Env.Num());
		double SumEnv = 0.0;
		OutP.MinEnv = 1e9;
		for (int32 J = 0; J < Env.Num(); ++J)
		{
			const double A0 = Env[FMath::Max(0, J - 1)];
			const double A1 = Env[J];
			const double A2 = Env[FMath::Min(Env.Num() - 1, J + 1)];
			Sm[J] = (A0 + A1 + A2) / 3.0;
			OutP.MaxEnv = FMath::Max(OutP.MaxEnv, Sm[J]);
			OutP.MinEnv = FMath::Min(OutP.MinEnv, Sm[J]);
			SumEnv += Sm[J];
		}
		if (OutP.MaxEnv <= 0.0) return OutP;
		const double MeanEnv = SumEnv / double(Sm.Num());
		OutP.Sharpness = OutP.MaxEnv / FMath::Max(1e-6, MeanEnv);
		TArray<int32> Edges;
		bool bArmed = Sm[0] < 0.30 * OutP.MaxEnv;
		if (Sm[0] >= 0.55 * OutP.MaxEnv) Edges.Add(0);
		for (int32 J = 1; J < Sm.Num(); ++J)
		{
			if (!bArmed && Sm[J] < 0.30 * OutP.MaxEnv) bArmed = true;
			else if (bArmed && Sm[J] >= 0.55 * OutP.MaxEnv)
			{
				Edges.Add(J);
				bArmed = false;
			}
		}
		OutP.PulseCount = Edges.Num();
		if (Edges.Num() >= 2) OutP.PeriodSecs = double(Edges.Last() - Edges[0]) * WinSecs / double(Edges.Num() - 1);
		return OutP;
	};

	auto RenderPlayer = [&MakeNoise](double Secs, TFunctionRef<void(FS47DecoderPlayer&, const TSharedRef<FS47AudioContext>&, int32 StepIdx)> OnStep,
		TArray<int32>* OutCurrents = nullptr) -> TArray<float>
	{
		constexpr float Sr = 48000.f;
		constexpr int32 StepFrames = 480; // 0.01 s
		const int32 Steps = FMath::Max(1, FMath::RoundToInt(Secs / 0.01));
		const TSharedRef<FS47AudioContext> TestCtx = FS47AudioContext::Make(Sr);
		const TSharedRef<FS47AudioBuffer> Nb = MakeNoise(TestCtx);
		FS47DecoderPlayer Pl(TestCtx, TestCtx->Destination, FVector::ZeroVector, Nb);
		TArray<float> All;
		All.SetNumZeroed(Steps * StepFrames * 2);
		for (int32 S = 0; S < Steps; ++S)
		{
			OnStep(Pl, TestCtx, S);
			TestCtx->Render(All.GetData() + S * StepFrames * 2, StepFrames, 2);
			Pl.Update();
			if (OutCurrents) OutCurrents->Add(Pl.Current);
		}
		Pl.Stop();
		TestCtx->Close();
		return All;
	};

	// Check bWebSound == true parity for RawRate and Wet/Dry
	{
		bWebSound = true;
		const TSharedRef<FS47AudioContext> WebCtx = FS47AudioContext::Make(48000.f);
		const TSharedRef<FS47AudioBuffer> Nb = MakeNoise(WebCtx);
		FS47DecoderPlayer WebPl(WebCtx, WebCtx->Destination, FVector::ZeroVector, Nb);
		FS47DecoderSet WebSet; WebSet.Mode = TEXT("raw"); WebSet.Pitch = -12; WebSet.Stretch = 4; WebSet.Space = 0;
		WebPl.Start(WebSet);
		const bool bWebRateOk = FMath::IsNearlyEqual(WebPl.RawRate(), 1.0) && FMath::IsNearlyEqual(WebPl.WetGain(), 0.15) && FMath::IsNearlyEqual(WebPl.DryGain(), 1.0);
		WebPl.Stop();
		WebCtx->Close();
		bWebSound = false;
		Check(bWebRateOk, TEXT("bWebSound == true preserves RawRate 1.0 and web wet/dry levels"));
	}

	// 2. PITCH shifts tone range (centroid + ZCR) across BOTH raw and harmonized modes, preserving relative tone order
	{
		auto RunPitch = [&RenderPlayer](const TCHAR* ModeStr, double PitchVal, double StretchVal, double Secs, bool bLiveSet)
		{
			return RenderPlayer(Secs, [ModeStr, PitchVal, StretchVal, bLiveSet](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
			{
				if (StepIdx == 0)
				{
					FS47DecoderSet S; S.Mode = ModeStr; S.Pitch = bLiveSet ? 0.0 : PitchVal; S.Stretch = StretchVal; S.Space = 0.0;
					Pl.Start(S);
				}
				else if (bLiveSet && StepIdx == 20)
				{
					FS47DecoderSet S; S.Pitch = PitchVal;
					Pl.Set(S);
				}
			});
		};
		const TArray<float> RawLow = RunPitch(TEXT("raw"), -12.0, 2.0, 1.8, false);
		const TArray<float> RawHigh = RunPitch(TEXT("raw"), 12.0, 2.0, 1.8, false);
		const TArray<float> RawLiveHigh = RunPitch(TEXT("raw"), 12.0, 2.0, 1.8, true);
		const FMetrics MRL = Analyze(RawLow, 24000, RawLow.Num() / 2, 48000.f);
		const FMetrics MRH = Analyze(RawHigh, 24000, RawHigh.Num() / 2, 48000.f);
		const FMetrics MRLive = Analyze(RawLiveHigh, 48000, RawLiveHigh.Num() / 2, 48000.f);
		Check(InUnitBounds(MRL) && InUnitBounds(MRH) && InUnitBounds(MRLive) && MRL.Rms > 0.005 && MRH.Rms > 0.005
			&& MRH.CentroidHz > MRL.CentroidHz * 1.5 && MRLive.CentroidHz > MRL.CentroidHz * 1.5
			&& MRH.ZcrHz > MRL.ZcrHz * 1.5 && MRLive.ZcrHz > MRL.ZcrHz * 1.5,
			FString::Printf(TEXT("raw PITCH shifts centroid (-12st %.0f Hz, +12st %.0f Hz, live %.0f Hz; zcr %.0f -> %.0f Hz)"),
				MRL.CentroidHz, MRH.CentroidHz, MRLive.CentroidHz, MRL.ZcrHz, MRH.ZcrHz));

		// At Stretch = 1.0: analyze 2.25..3.57 s (the 7-group) so live Set at t=0.20 s is past the initial 4-group note
		const TArray<float> HarmLow = RunPitch(TEXT("harmonized"), -12.0, 1.0, 3.6, false);
		const TArray<float> HarmHigh = RunPitch(TEXT("harmonized"), 12.0, 1.0, 3.6, false);
		const TArray<float> HarmLiveHigh = RunPitch(TEXT("harmonized"), 12.0, 1.0, 3.6, true);
		const FMetrics MHL = Analyze(HarmLow, 108000, HarmLow.Num() / 2, 48000.f);
		const FMetrics MHH = Analyze(HarmHigh, 108000, HarmHigh.Num() / 2, 48000.f);
		const FMetrics MHLive = Analyze(HarmLiveHigh, 108000, HarmLiveHigh.Num() / 2, 48000.f);
		Check(InUnitBounds(MHL) && InUnitBounds(MHH) && InUnitBounds(MHLive) && MHL.Rms > 0.005 && MHH.Rms > 0.005
			&& MHH.CentroidHz > MHL.CentroidHz * 1.5 && MHLive.CentroidHz > MHL.CentroidHz * 1.5
			&& MHH.ZcrHz > MHL.ZcrHz * 1.5 && MHLive.ZcrHz > MHL.ZcrHz * 1.5,
			FString::Printf(TEXT("harmonized PITCH shifts centroid (-12st %.0f Hz, +12st %.0f Hz, live %.0f Hz; zcr %.0f -> %.0f Hz)"),
				MHL.CentroidHz, MHH.CentroidHz, MHLive.CentroidHz, MHL.ZcrHz, MHH.ZcrHz));

		// Relative note order: Key(0) (DEG_B[0] = 12, high) stays above Key(6) (DEG_B[6] = 0, low) at both -12st and +12st
		auto RunKeyPitch = [&RenderPlayer](int32 KeyIdx, double PitchVal)
		{
			return RenderPlayer(0.5, [KeyIdx, PitchVal](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
			{
				if (StepIdx == 0)
				{
					FS47DecoderSet S; S.Pitch = PitchVal; S.Stretch = 2.0; S.Space = 0.0;
					Pl.Set(S);
					Pl.Key(KeyIdx);
				}
			});
		};
		const FMetrics MK0Low = Analyze(RunKeyPitch(0, -12.0), 1920, 16800, 48000.f);
		const FMetrics MK6Low = Analyze(RunKeyPitch(6, -12.0), 1920, 16800, 48000.f);
		const FMetrics MK0High = Analyze(RunKeyPitch(0, 12.0), 1920, 16800, 48000.f);
		const FMetrics MK6High = Analyze(RunKeyPitch(6, 12.0), 1920, 16800, 48000.f);
		Check(InUnitBounds(MK0Low) && InUnitBounds(MK6Low) && InUnitBounds(MK0High) && InUnitBounds(MK6High)
			&& MK0Low.CentroidHz > MK6Low.CentroidHz * 1.4 && MK0High.CentroidHz > MK6High.CentroidHz * 1.4
			&& MK0High.CentroidHz > MK0Low.CentroidHz * 2.0 && MK6High.CentroidHz > MK6Low.CentroidHz * 2.0,
			FString::Printf(TEXT("PITCH preserves relative tone order (-12st: %.0f vs %.0f Hz; +12st: %.0f vs %.0f Hz)"),
				MK0Low.CentroidHz, MK6Low.CentroidHz, MK0High.CentroidHz, MK6High.CentroidHz));
	}

	// 3. TIME separates pulses/pauses (period + sharpness) in BOTH raw and harmonized modes + live Set phase alignment
	{
		const TArray<float> RawFast = RenderPlayer(2.5, [](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
		{
			if (StepIdx == 0) { FS47DecoderSet S; S.Mode = TEXT("raw"); S.Pitch = 0.0; S.Stretch = 1.0; S.Space = 0.0; Pl.Start(S); }
		});
		const TArray<float> RawSlow = RenderPlayer(7.2, [](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
		{
			if (StepIdx == 0) { FS47DecoderSet S; S.Mode = TEXT("raw"); S.Pitch = 0.0; S.Stretch = 4.0; S.Space = 0.0; Pl.Start(S); }
		});
		const FPulseTiming RawFastTiming = MeasurePulses(RawFast, 8640, 45600, 48000.f, false);
		const FPulseTiming RawSlowTiming = MeasurePulses(RawSlow, 38400, 158400, 48000.f, false);
		// At Stretch = 4.0 (past t=0 fade-in): pulse 1 is 0.88..1.32 s (42240..63360), off-half is 1.50..1.76 s (72000..84480), inter-group gap is 4.0..6.8 s (192000..326400)
		const FMetrics RawOn = Analyze(RawSlow, 42240, 63360, 48000.f);
		const FMetrics RawBetween = Analyze(RawSlow, 72000, 84480, 48000.f);
		const FMetrics RawGap = Analyze(RawSlow, 192000, 326400, 48000.f);
		Check(InUnitBounds(RawOn) && RawFastTiming.PulseCount >= 3 && RawSlowTiming.PulseCount >= 3
			&& RawSlowTiming.PeriodSecs > RawFastTiming.PeriodSecs * 2.8 && RawSlowTiming.PeriodSecs < RawFastTiming.PeriodSecs * 5.2
			&& RawOn.Rms > RawBetween.Rms * 1.8 && RawOn.Rms > RawGap.Rms * 2.5,
			FString::Printf(TEXT("raw TIME x1 vs x4 scales pulse period (%.3fs -> %.3fs, sharpness %.2f/%.2f) & separates dip (%.4f -> %.4f -> %.4f)"),
				RawFastTiming.PeriodSecs, RawSlowTiming.PeriodSecs, RawFastTiming.Sharpness, RawSlowTiming.Sharpness, RawOn.Rms, RawBetween.Rms, RawGap.Rms));

		const TArray<float> HarmFast = RenderPlayer(2.2, [](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
		{
			if (StepIdx == 0) { FS47DecoderSet S; S.Mode = TEXT("harmonized"); S.Pitch = 0.0; S.Stretch = 1.0; S.Space = 0.0; Pl.Start(S); }
		});
		const TArray<float> HarmSlow = RenderPlayer(4.0, [](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
		{
			if (StepIdx == 0) { FS47DecoderSet S; S.Mode = TEXT("harmonized"); S.Pitch = 0.0; S.Stretch = 4.0; S.Space = 0.0; Pl.Start(S); }
		});
		const FPulseTiming HarmFastTiming = MeasurePulses(HarmFast, 4800, 55200, 48000.f, true);
		const FPulseTiming HarmSlowTiming = MeasurePulses(HarmSlow, 4800, 163200, 48000.f, true);
		// At Stretch = 1.0: 4-group spans 0.15..1.05 s (7200..50400), gap spans 1.25..2.05 s (60000..98400)
		const FMetrics HarmFastGroup = Analyze(HarmFast, 7200, 50400, 48000.f);
		const FMetrics HarmFastGap = Analyze(HarmFast, 60000, 98400, 48000.f);
		Check(InUnitBounds(HarmFastGroup) && HarmFastTiming.PulseCount >= 3 && HarmSlowTiming.PulseCount >= 3
			&& HarmSlowTiming.PeriodSecs > HarmFastTiming.PeriodSecs * 2.8 && HarmSlowTiming.PeriodSecs < HarmFastTiming.PeriodSecs * 5.2
			&& HarmFastGroup.Rms > HarmFastGap.Rms * 1.8,
			FString::Printf(TEXT("harmonized TIME x1 vs x4 scales pulse period (%.3fs -> %.3fs, sharpness %.2f/%.2f) & separates pause (%.4f vs %.4f)"),
				HarmFastTiming.PeriodSecs, HarmSlowTiming.PeriodSecs, HarmFastTiming.Sharpness, HarmSlowTiming.Sharpness, HarmFastGroup.Rms, HarmFastGap.Rms));

		TArray<int32> LiveCur;
		RenderPlayer(5.0, [](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
		{
			if (StepIdx == 0) { FS47DecoderSet S; S.Mode = TEXT("harmonized"); S.Stretch = 6.0; S.Space = 0.0; Pl.Start(S); }
			else if (StepIdx == 100) { FS47DecoderSet S; S.Stretch = 1.0; Pl.Set(S); }
		}, &LiveCur);
		int32 Transitions = 0;
		for (int32 J = 101; J < LiveCur.Num(); ++J) if (LiveCur[J] >= 0 && LiveCur[J] != LiveCur[J - 1]) ++Transitions;
		Check(Transitions >= 4, FString::Printf(TEXT("harmonized live TIME change keeps pulses advancing (%d transitions)"), Transitions));
	}

	// 4. SPACE contrasts close/dry (0) vs eerie early reflections + reverb tail (1) and guards [-1, 1]
	{
		auto RunKeySpace = [&RenderPlayer](double SpaceVal)
		{
			return RenderPlayer(4.0, [SpaceVal](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
			{
				if (StepIdx == 0)
				{
					FS47DecoderSet S; S.Space = SpaceVal;
					Pl.Set(S);
					Pl.Key(0);
				}
			});
		};
		const TArray<float> DryKey = RunKeySpace(0.0);
		const TArray<float> WetKey = RunKeySpace(1.0);
		const FMetrics MDryFull = Analyze(DryKey, 0, DryKey.Num() / 2, 48000.f);
		const FMetrics MWetFull = Analyze(WetKey, 0, WetKey.Num() / 2, 48000.f);
		// Early post-note reflection window 0.42..0.75 s (20160..36000), reverb tail window 0.55..2.20 s (26400..105600), late decay 3.60..4.00 s
		const FMetrics MDryEarly = Analyze(DryKey, 20160, 36000, 48000.f);
		const FMetrics MWetEarly = Analyze(WetKey, 20160, 36000, 48000.f);
		const FMetrics MDryTail = Analyze(DryKey, 26400, 105600, 48000.f);
		const FMetrics MWetTail = Analyze(WetKey, 26400, 105600, 48000.f);
		const FMetrics MWetLate = Analyze(WetKey, 172800, 192000, 48000.f);
		Check(InUnitBounds(MDryFull) && InUnitBounds(MWetFull)
			&& MWetEarly.Rms > 0.004 && MWetEarly.Rms > MDryEarly.Rms * 8.0
			&& MWetTail.Rms > 0.002 && MWetTail.Rms > MDryTail.Rms * 8.0
			&& MWetLate.Rms < MWetTail.Rms * 0.5,
			FString::Printf(TEXT("SPACE 0 vs 1 contrasts dry (early %.5f, tail %.5f) vs spatial response (early %.5f, tail %.5f, late %.5f, peak %.3f)"),
				MDryEarly.Rms, MDryTail.Rms, MWetEarly.Rms, MWetTail.Rms, MWetLate.Rms, MWetFull.Peak));

		auto RunModeSpace = [&RenderPlayer](const TCHAR* ModeStr, double SpaceVal)
		{
			return RenderPlayer(2.2, [ModeStr, SpaceVal](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
			{
				if (StepIdx == 0) { FS47DecoderSet S; S.Mode = ModeStr; S.Pitch = 0.0; S.Stretch = 1.0; S.Space = SpaceVal; Pl.Start(S); }
			});
		};
		const TArray<float> HarmDry = RunModeSpace(TEXT("harmonized"), 0.0);
		const TArray<float> HarmWet = RunModeSpace(TEXT("harmonized"), 1.0);
		const FMetrics MHarmDryFull = Analyze(HarmDry, 7200, 98400, 48000.f);
		const FMetrics MHarmWetFull = Analyze(HarmWet, 7200, 98400, 48000.f);
		const TArray<float> RawDry = RunModeSpace(TEXT("raw"), 0.0);
		const TArray<float> RawWet = RunModeSpace(TEXT("raw"), 1.0);
		const FMetrics MRawDryPause = Analyze(RawDry, 52800, 93600, 48000.f);
		const FMetrics MRawWetPause = Analyze(RawWet, 52800, 93600, 48000.f);
		Check(InUnitBounds(MHarmDryFull) && InUnitBounds(MHarmWetFull) && InUnitBounds(MRawDryPause) && InUnitBounds(MRawWetPause)
			&& MHarmDryFull.StereoDiff < 1e-5 && MHarmWetFull.StereoDiff > 0.002
			&& MRawWetPause.Rms > MRawDryPause.Rms * 1.4 && MRawWetPause.StereoDiff > 0.001,
			FString::Printf(TEXT("SPACE 0 vs 1 adds spatial width & raw pause tail (harm |L-R| %.5f -> %.5f; raw pause %.4f -> %.4f, |L-R| %.5f)"),
				MHarmDryFull.StereoDiff, MHarmWetFull.StereoDiff, MRawDryPause.Rms, MRawWetPause.Rms, MRawWetPause.StereoDiff));

		// Clipping stress test: stacked chord keys over +12st x1 SPACE 1.0 playback must stay strictly inside [-1, 1]
		const TArray<float> Stress = RenderPlayer(2.0, [](FS47DecoderPlayer& Pl, const TSharedRef<FS47AudioContext>&, int32 StepIdx)
		{
			if (StepIdx == 0) { FS47DecoderSet S; S.Mode = TEXT("harmonized"); S.Pitch = 12.0; S.Stretch = 1.0; S.Space = 1.0; Pl.Start(S); }
			else if (StepIdx == 25) { Pl.Key(0); Pl.Key(1); Pl.Key(2); Pl.Key(3); }
		});
		const FMetrics MStress = Analyze(Stress, 0, Stress.Num() / 2, 48000.f);
		Check(InUnitBounds(MStress) && MStress.Rms > 0.01 && MStress.Peak <= 0.96,
			FString::Printf(TEXT("clipping guard keeps stacked output in [-1, 1] (min %.3f, max %.3f, rms %.4f)"),
				MStress.MinSample, MStress.MaxSample, MStress.Rms));
	}

	bWebSound = bSavedWeb;
	return bOk;
}
