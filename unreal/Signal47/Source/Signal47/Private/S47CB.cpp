// core/cb.ts (and from core/radio.ts the syllables the voices mumble in)
#include "S47CB.h"

#include "S47Audio.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	constexpr double LEAD = 0.45, GAP = 0.55;
	/** The speaker's clipping: narrow and overdriven. SHAPE */
	const TArray<float>& SHAPE()
	{
		static const TArray<float> C = []
		{
			TArray<float> A;
			A.SetNum(256);
			for (int32 I = 0; I < 256; ++I) { const double X = I / 127.5 - 1; A[I] = float(FMath::Tanh(X * 2.4) / FMath::Tanh(2.4)); }
			return A;
		}();
		return C;
	}
	/** The engine on the channel's level (a few dB over the cab at 55 mph: tools/f_last_mile.py measures
	 *  it), how much slower it runs than the truck's own idle, the recording's make-up, and the hiss under it. */
	// CB-SOUND-20261115: the hiss under the engine was .035 and went on for as long as the channel was open; now only a breath of
	// it while that over lasts, and the bursts round it soft (.55 and .5 before)
	constexpr double CB_LEVEL = 0.6, CB_RATE = 0.9, CB_REC = 3.2, HISS = 0.01, CB_ENGINE_OPEN = 0.15, CB_ENGINE_TAIL = 0.15;
	/** CB-SOUND-20261115, an over's levels (Level 1: a call to the truck): the recorded voice (the clips are -27 to -29 LUFS, so
	 *  through the dash speaker a call comes out about -24 dB and the channel by itself, CB_AMBIENT, about -29), the recorded tail,
	 *  the static voice standing in without the clips (a third of what it was), and the made squelch's opening and closing breath
	 *  (times the bed's make-up to white noise's level). */
	constexpr double CB_VOICE = 1.2, CB_TAIL = 1.2, CB_FALLBACK = 0.35, CB_OPEN = 0.10, CB_TAIL_BREATH = 0.12, CB_AMBIENT = 0.55;
	/** What the static voice says in its rhythm when the channel is on by itself without the clips (never shown). */
	const TCHAR* CB_AMBIENT_WORDS[] = { TEXT("Breaker one nine, you got your ears on, come back."), TEXT("Ten four, good buddy, we're clean and green."), TEXT("Copy that. Mercy. Keep the shiny side up."), TEXT("Northbound, you got a bear at the forty mile.") };

	// ---------- core/radio.ts ----------
	/** A number from text, the same every time (a line mumbles the same way each time it is said). seed */
	uint32 Seed(const FString& Text)
	{
		uint32 H = 2166136261u;
		for (const TCHAR C : Text) H = (H ^ uint32(C)) * 16777619u; // Math.imul(h ^ text.charCodeAt(i), 16777619)
		return H;
	}
	/** rng(n): mulberry32, in 32-bit arithmetic as JavaScript's Math.imul and >>> do it */
	struct FRng
	{
		uint32 N;
		double operator()()
		{
			N = N + 0x6d2b79f5u;
			uint32 T = (N ^ (N >> 15)) * (1u | N);
			T ^= T + (T ^ (T >> 7)) * (61u | T);
			return double(T ^ (T >> 14)) / 4294967296.0;
		}
	};
	bool IsSpace(TCHAR C) { return FChar::IsWhitespace(C); }
	// text.split(/\s+/)
	TArray<FString> SplitWs(const FString& Text)
	{
		TArray<FString> Out;
		FString Cur;
		bool bInWs = false;
		for (const TCHAR C : Text)
		{
			if (IsSpace(C)) { if (!bInWs) { Out.Add(Cur); Cur.Reset(); bInWs = true; } }
			else { Cur.AppendChar(C); bInWs = false; }
		}
		Out.Add(Cur);
		return Out;
	}
	// /[,.;:!?]$/
	bool EndsPause(const FString& W) { return W.Len() > 0 && FString(TEXT(",.;:!?")).Contains(FString::Chr(W[W.Len() - 1])); }
	// Math.round for the non-negative numbers it is given here
	int32 JsRound(double X) { return int32(FMath::FloorToDouble(X + 0.5)); }
}

double S47CB::Pitch(const FString& Voice)
{
	// PITCH: Record<Voice, number>
	if (Voice == TEXT("host")) return 116;
	if (Voice == TEXT("woman")) return 212;
	if (Voice == TEXT("man")) return 138;
	if (Voice == TEXT("roswell")) return 126;
	if (Voice == TEXT("boy")) return 262;
	if (Voice == TEXT("news")) return 150;
	if (Voice == TEXT("old")) return 104;
	return 116;
}

TArray<S47CB::FSyllable> S47CB::Syllables(const FString& Text, double Secs)
{
	FRng R{ Seed(Text) };
	TArray<FString> Words;
	for (const FString& W : SplitWs(Text)) if (!W.IsEmpty()) Words.Add(W); // .filter(Boolean)
	TArray<int32> Per;
	int32 Pauses = 0, Total = 0;
	for (const FString& W : Words)
	{
		int32 Letters = 0;
		for (const TCHAR C : W) if ((C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z')) ++Letters; // w.replace(/[^a-z]/gi, '').length
		Per.Add(FMath::Clamp(JsRound(Letters / 3.0), 1, 4));
		Total += Per.Last();
		if (EndsPause(W)) ++Pauses;
	}
	const double D = FMath::Max(0.12, (Secs - Pauses * 0.16) / FMath::Max(1, Total));
	TArray<FSyllable> Out;
	double At = 0, F = 1;
	for (int32 I = 0; I < Words.Num(); ++I)
	{
		const FString& W = Words[I];
		for (int32 K = 0; K < Per[I]; ++K)
		{
			F = FMath::Clamp(F + (R() - 0.5) * 0.22, 0.86, 1.22);
			const bool bEnd = I == Words.Num() - 1 && K == Per[I] - 1;
			const double Pitch = bEnd ? (W.EndsWith(TEXT("?")) ? 1.25 : 0.8) : F * (K == 0 ? 1.07 : 1);
			FSyllable S;
			S.At = At; S.D = D * (0.7 + R() * 0.25); S.F = Pitch;
			Out.Add(S);
			At += D;
		}
		if (EndsPause(W)) At += 0.16;
	}
	return Out;
}

double S47CB::SecsOf(const FString& Text)
{
	return FMath::Clamp(1.1 + SplitWs(Text).Num() * 0.32, 2.4, 7.5);
}

// ---------- D45-20261110: the static voice ----------
// Tom (10 November, d45): the mumbled horn on the CB and the radio ("wah wah wah") is gone; static that says something is on
// the channel instead. The "wah" was a saw through a sharp low-pass swept on every syllable; here nothing is pitched and nothing
// sweeps: the set's static, in a speech band that steps per syllable, is pushed up and pulled down in the words' own rhythm,
// with dry pops and a slow fade. Random every time (FMath, not the line's seed). The caption carries the words.

S47CB::FStaticBed S47CB::StaticBed(const US47Audio* Audio)
{
	// the bought static when the build has it, the context's white noise when not, each brought to white noise's level
	// (rms .577), so one set of gains serves both
	FStaticBed Bed;
	if (!Audio) return Bed;
	const TSharedPtr<FS47AudioBuffer> Bought = Audio->Lic(TEXT("radio_static"));
	Bed.Buffer = Bought.IsValid() && Bought->Length() > 0 ? Bought : Audio->NoiseBuffer();
	if ((!Bed.Buffer.IsValid() || Bed.Buffer->Length() <= 0) && Audio->Ctx.IsValid())
	{
		// a context that never made its noise (a test's own context): two seconds of white noise of its own
		const TSharedRef<FS47AudioBuffer> Own = Audio->Ctx->CreateBuffer(1, int32(Audio->Ctx->SampleRate * 2), Audio->Ctx->SampleRate);
		float* W = Own->GetChannelData(0);
		for (int32 I = 0; I < Own->Length(); ++I) W[I] = FMath::FRandRange(-1.f, 1.f);
		Bed.Buffer = Own;
	}
	if (!Bed.Buffer.IsValid() || Bed.Buffer->Length() <= 0) { Bed.Buffer.Reset(); return Bed; }
	const float* P = Bed.Buffer->GetChannelData(0);
	const int32 Frames = FMath::Min(Bed.Buffer->Length(), int32(Bed.Buffer->SampleRate() * 4));
	double Sum = 0;
	for (int32 I = 0; I < Frames; ++I) Sum += double(P[I]) * P[I];
	Bed.Makeup = FMath::Clamp(0.577 / FMath::Max(1e-4, FMath::Sqrt(Sum / FMath::Max(1, Frames))), 0.25, 16.0);
	return Bed;
}

void S47CB::StaticLine(const TSharedRef<FS47AudioContext>& Ctx, const TSharedPtr<FS47AudioNode>& Dest, const FStaticBed& Bed, const TSharedPtr<FS47AudioBuffer>& Pop, const FString& Text, double Secs, double LineAt, double Skip, double Level, TArray<TSharedPtr<FS47BufferSourceNode>>& Sources)
{
	if (!Bed.Buffer.IsValid() || !Dest.IsValid() || Secs <= Skip) return;
	constexpr double Peak = 0.30, Under = 0.07; // over the squelch's hiss (.035); the horn peaked at .5
	auto Src = Ctx->CreateBufferSource(); Src->Buffer = Bed.Buffer; Src->bLoop = true;
	auto Band = Ctx->CreateBiquadFilter(); Band->SetType(TEXT("bandpass")); Band->Frequency.SetValue(1500); Band->Q.SetValue(0.7);
	auto Gate = Ctx->CreateGain(); Gate->Gain.SetValue(0);
	auto Drift = Ctx->CreateGain(); Drift->Gain.SetValue(1); // the far set drifting up and down (QSB)
	Src->Connect(Band); Band->Connect(Gate); Gate->Connect(Drift); Drift->Connect(Dest);
	const double From = LineAt + Skip, Near = Peak * Level * Bed.Makeup * FMath::FRandRange(0.75f, 1.f), Low = Under * Level * Bed.Makeup; // each speaker a little nearer or farther
	FS47AudioParam& G = Gate->Gain;
	FS47AudioParam& Bf = Band->Frequency;
	for (double D = Skip; D < Secs + 0.7; D += 0.7) Drift->Gain.LinearRampToValueAtTime(FMath::FRandRange(0.7f, 1.15f), LineAt + D);
	for (const S47CB::FSyllable& Y : S47CB::Syllables(Text, Secs))
	{
		if (Y.At < Skip) continue;
		const double Ts = LineAt + Y.At, K = FMath::FRandRange(0.5f, 1.f);
		Bf.SetValueAtTime(FMath::FRandRange(1150.f, 1900.f), Ts); // a step per syllable, never a ramp
		G.SetValueAtTime(Low, Ts); G.LinearRampToValueAtTime(Near * K, Ts + 0.02); G.SetValueAtTime(Near * K, Ts + Y.D * 0.6); G.LinearRampToValueAtTime(Low, Ts + Y.D);
		if (FMath::FRand() < 0.2f)
		{
			// a dry pop: the bought short crackle when it is there, else six milliseconds of the bed
			const double Pt = Ts + FMath::FRand() * Y.D, Pl = (Pop.IsValid() ? 0.25 : 0.35 * Bed.Makeup) * Level * FMath::FRandRange(0.4f, 1.f), Pd = Pop.IsValid() ? FMath::Min(0.4, Pop->Duration()) : 0.006;
			auto P = Ctx->CreateBufferSource(); P->Buffer = Pop.IsValid() ? Pop : Bed.Buffer; P->PlaybackRate.SetValue(FMath::FRandRange(0.8f, 1.3f));
			auto Ph = Ctx->CreateBiquadFilter(); Ph->SetType(TEXT("highpass")); Ph->Frequency.SetValue(1800);
			auto Pg = Ctx->CreateGain(); Pg->Gain.SetValue(0); Pg->Gain.SetValueAtTime(Pl, Pt); Pg->Gain.LinearRampToValueAtTime(0, Pt + Pd);
			P->Connect(Ph); Ph->Connect(Pg); Pg->Connect(Dest);
			P->Start(Pt, Pop.IsValid() ? 0.0 : FMath::FRand() * FMath::Max(0.0, Bed.Buffer->Duration() - 0.1)); P->Stop(Pt + Pd + 0.05); Sources.Add(P);
		}
	}
	G.SetValueAtTime(Low, LineAt + Secs); G.LinearRampToValueAtTime(0, LineAt + Secs + 0.06);
	Src->Start(From, FMath::FRand() * FMath::Max(0.1, Bed.Buffer->Duration() - 1.0)); Src->Stop(LineAt + Secs + 0.15); Sources.Add(Src);
}

// ---------- CB-SOUND-20261115: recorded chatter, and overs with silence round them ----------
// Tom (15 November): «CB-lyd ja, vi prøver.» Real low radio mumble in place of the hiss that annoyed: a short soft squelch, a
// mumble (or the open channel's bed) at random, the squelch tail as the carrier drops, and then nothing. The clips are a real CB
// channel (archive.org, Public Domain Mark; Tools/cbsounds/KILDER.md); without them the made sounds stand in, much lower.

namespace
{
	TArray<TSharedPtr<FS47AudioBuffer>>& CbLoaded(const FString& Prefix)
	{
		// read once per kind, on first asking: sixteen small files
		static TMap<FString, TArray<TSharedPtr<FS47AudioBuffer>>> Kept;
		if (TArray<TSharedPtr<FS47AudioBuffer>>* Have = Kept.Find(Prefix)) return *Have;
		TArray<TSharedPtr<FS47AudioBuffer>>& Into = Kept.Add(Prefix);
		for (int32 I = 0; I < 16; ++I)
		{
			TArray<uint8> Bytes;
			if (!FFileHelper::LoadFileToArray(Bytes, *(FPaths::ProjectContentDir() / FString::Printf(TEXT("Audio/Raw/cb/%s%d.wav"), *Prefix, I)), FILEREAD_Silent)) break;
			if (TSharedPtr<FS47AudioBuffer> Rec = S47Wa::DecodeWav(Bytes); Rec.IsValid() && Rec->Length() > 0) Into.Add(Rec);
		}
		if (Into.Num()) UE_LOG(LogTemp, Display, TEXT("S47: cb: %d recorded %s clips"), Into.Num(), *Prefix);
		return Into;
	}
}

TSharedPtr<FS47AudioBuffer> S47CB::Clip(const FString& Prefix)
{
	const TArray<TSharedPtr<FS47AudioBuffer>>& All = CbLoaded(Prefix);
	if (All.IsEmpty()) return nullptr;
	static TMap<FString, int32> Last;
	int32& Was = Last.FindOrAdd(Prefix, -1);
	int32 Pick = FMath::RandRange(0, All.Num() - 1);
	if (All.Num() > 1 && Pick == Was) Pick = (Pick + 1 + FMath::RandRange(0, All.Num() - 2)) % All.Num(); // never the same twice running
	Was = Pick;
	return All[Pick];
}

int32 S47CB::Clips(const FString& Prefix) { return CbLoaded(Prefix).Num(); }

S47CB::FOverSound S47CB::Recorded(bool bBed)
{
	FOverSound Sound;
	const FString Kind = bBed ? TEXT("cbbed") : TEXT("cbmumble");
	// three pieces at most: enough for the longest line (7.5 s) from 2-6 s clips
	for (int32 I = 0; I < 3; ++I) if (const TSharedPtr<FS47AudioBuffer> B = Clip(Kind)) Sound.Voice.Add(B);
	Sound.Tail = Clip(TEXT("cbtail"));
	return Sound;
}

double S47CB::Over(const TSharedRef<FS47AudioContext>& Ctx, const TSharedPtr<FS47AudioNode>& Dest, const FOverSound& Sound, const FStaticBed& Bed, const FString& Text, double Secs, double At, double Level, TArray<TSharedPtr<FS47BufferSourceNode>>& Sources)
{
	if (!Dest.IsValid() || Secs <= 0) return At;
	// the made squelch: a short breath of the bed in a soft band (500 Hz-2.8 kHz, not the old 700 Hz high-pass alone), up and gone
	auto Breath = [&](double From, double Gain, double Up, double Down)
	{
		if (!Bed.Buffer.IsValid() || Gain <= 0) return;
		auto N = Ctx->CreateBufferSource(); N->Buffer = Bed.Buffer;
		auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(500);
		auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(2800);
		auto G = Ctx->CreateGain(); G->Gain.SetValue(0);
		G->Gain.SetValueAtTime(0, From); G->Gain.LinearRampToValueAtTime(Gain, From + Up); G->Gain.LinearRampToValueAtTime(0, From + Up + Down);
		N->Connect(Hp); Hp->Connect(Lp); Lp->Connect(G); G->Connect(Dest);
		N->Start(From, FMath::FRand() * FMath::Max(0.0, Bed.Buffer->Duration() - Up - Down - 0.1)); N->Stop(From + Up + Down + 0.02); Sources.Add(N);
	};
	Breath(At, CB_OPEN * Level * Bed.Makeup, 0.02, 0.06);
	const double V0 = At + 0.05, VEnd = V0 + Secs;
	bool bVoice = false;
	for (const TSharedPtr<FS47AudioBuffer>& B : Sound.Voice) bVoice |= B.IsValid() && B->Duration() >= 0.2;
	if (bVoice)
	{
		// the pieces one after another under one fader (in 30 ms, out 40 ms); the first starts somewhere inside its clip when the
		// over is shorter than it, so that the same clip is not the same words from the top each time
		auto G = Ctx->CreateGain(); G->Gain.SetValue(0); G->Connect(Dest);
		const double L = Level * CB_VOICE;
		G->Gain.SetValueAtTime(0, V0); G->Gain.LinearRampToValueAtTime(L, V0 + 0.03); G->Gain.SetValueAtTime(L, FMath::Max(V0 + 0.03, VEnd - 0.04)); G->Gain.LinearRampToValueAtTime(0, VEnd);
		double T = V0;
		for (int32 I = 0, Played = 0; T < VEnd - 0.05 && I < 16; ++I)
		{
			const TSharedPtr<FS47AudioBuffer>& B = Sound.Voice[I % Sound.Voice.Num()];
			if (!B.IsValid() || B->Duration() < 0.2) continue;
			const double Len = FMath::Min(B->Duration(), VEnd - T);
			const double Off = Played == 0 && B->Duration() > Len + 0.1 ? FMath::FRand() * (B->Duration() - Len) : 0.0;
			auto S = Ctx->CreateBufferSource(); S->Buffer = B; S->Connect(G);
			S->Start(T, Off, Len); S->Stop(T + Len + 0.02); Sources.Add(S);
			T += Len; ++Played;
		}
	}
	else if (Bed.Buffer.IsValid() && !Text.IsEmpty()) StaticLine(Ctx, Dest, Bed, nullptr, Text, Secs, V0, 0, Level * CB_FALLBACK, Sources);
	if (Sound.Tail.IsValid() && Sound.Tail->Duration() > 0)
	{
		auto G = Ctx->CreateGain(); G->Gain.SetValue(Level * CB_TAIL); G->Connect(Dest);
		auto S = Ctx->CreateBufferSource(); S->Buffer = Sound.Tail; S->Connect(G);
		S->Start(VEnd); Sources.Add(S);
		return VEnd + Sound.Tail->Duration();
	}
	Breath(VEnd, CB_TAIL_BREATH * Level * Bed.Makeup, 0.03, 0.15);
	return VEnd + 0.2;
}

bool S47CB::AmbientStep(double& In, double Dt, bool bInCab, bool bBusy, double& Secs)
{
	if (!bInCab) { In = -1; return false; }
	if (In < 0) In = AmbientGap(FMath::FRand()) * 0.5;
	// a call or the engine has the channel; after it, the channel keeps quiet a while
	if (bBusy) { In = FMath::Max(In, AmbientGap(0)); return false; }
	In -= Dt;
	if (In > 0) return false;
	Secs = AmbientSecs(FMath::FRand());
	In = Secs + 0.9 + AmbientGap(FMath::FRand()); // the over, its tail, and the silence after it
	return true;
}

const S47CB::FEngineTimes& S47CB::ENGINE()
{
	static const FEngineTimes E;
	return E;
}

TFunction<void()> S47CB::EngineOnChannel(const TSharedRef<FS47AudioContext>& Ctx, const TSharedPtr<FS47AudioNode>& Dest, const TSharedPtr<FS47AudioBuffer>& Noise, const TSharedPtr<FS47AudioBuffer>& Idle, double T0)
{
	const FEngineTimes& E = ENGINE();
	FS47AudioContext::FBatch B(*Ctx);
	TArray<TSharedPtr<FS47ScheduledSourceNode>> Srcs;
	// the speaker: as for a call, with a little more of the low middle left in for an engine
	auto Out = Ctx->CreateGain(); Out->Gain.SetValue(0.85);
	auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(300); Hp->Q.SetValue(0.7);
	auto Pk = Ctx->CreateBiquadFilter(); Pk->SetType(TEXT("peaking")); Pk->Frequency.SetValue(1500); Pk->Q.SetValue(1.1); Pk->Gain.SetValue(5);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(2900);
	auto Sh = Ctx->CreateWaveShaper(); Sh->Curve = SHAPE();
	Out->Connect(Hp); Hp->Connect(Pk); Pk->Connect(Lp); Lp->Connect(Sh); Sh->Connect(Dest);
	// the squelch: a burst as it opens, the hiss low under the engine and gone with it (an open carrier
	// with nothing on it), and the tail as the carrier drops
	auto N = Ctx->CreateBufferSource(); N->Buffer = Noise; N->bLoop = true; Srcs.Add(N);
	auto Nh = Ctx->CreateBiquadFilter(); Nh->SetType(TEXT("highpass")); Nh->Frequency.SetValue(700);
	auto Sq = Ctx->CreateGain(); Sq->Gain.SetValue(0);
	N->Connect(Nh); Nh->Connect(Sq); Sq->Connect(Out);
	FS47AudioParam& S = Sq->Gain;
	S.SetValueAtTime(0, T0); S.LinearRampToValueAtTime(CB_ENGINE_OPEN, T0 + 0.03); S.SetTargetAtTime(HISS, T0 + 0.12, 0.05);
	S.SetValueAtTime(HISS, T0 + E.Die + 0.3); S.LinearRampToValueAtTime(0, T0 + E.Dead);
	S.SetValueAtTime(0, T0 + E.Tail); S.LinearRampToValueAtTime(CB_ENGINE_TAIL, T0 + E.Tail + 0.03); S.SetTargetAtTime(0, T0 + E.Tail + 0.15, 0.04);
	N->Start(T0); N->Stop(T0 + E.End + 0.2);
	// the engine
	auto Eng = Ctx->CreateGain(); Eng->Gain.SetValue(0); Eng->Connect(Out);
	FS47AudioParam& G = Eng->Gain;
	const double L = CB_LEVEL;
	G.SetValueAtTime(0, T0 + E.In); G.LinearRampToValueAtTime(L, T0 + E.Up);
	for (const double C : E.Cough)
	{
		G.SetValueAtTime(L, T0 + C); G.LinearRampToValueAtTime(L * 0.08, T0 + C + 0.08); G.LinearRampToValueAtTime(L * 1.1, T0 + C + 0.24); G.LinearRampToValueAtTime(L, T0 + C + 0.4);
	}
	// it dies as the truck's does (drive/engineSound.ts, stall): chugs, and a wind-down
	G.SetValueAtTime(L, T0 + E.Die);
	const double Chugs[6][2] = { { 0.08, 1.25 }, { 0.3, 0.45 }, { 0.42, 0.85 }, { 0.72, 0.25 }, { 0.84, 0.45 }, { 1.3, 0 } };
	for (const auto& Ch : Chugs) G.LinearRampToValueAtTime(L * Ch[1], T0 + E.Die + Ch[0]);
	const double StopAt = T0 + E.Dead + 0.1;
	if (Idle.IsValid())
	{
		auto Src = Ctx->CreateBufferSource(); Src->Buffer = Idle; Src->bLoop = true; Srcs.Add(Src);
		auto Rg = Ctx->CreateGain(); Rg->Gain.SetValue(CB_REC); Src->Connect(Rg); Rg->Connect(Eng);
		FS47AudioParam& R = Src->PlaybackRate;
		R.SetValueAtTime(CB_RATE, T0);
		for (const double C : E.Cough) { R.SetValueAtTime(CB_RATE, T0 + C); R.LinearRampToValueAtTime(CB_RATE * 0.72, T0 + C + 0.12); R.LinearRampToValueAtTime(CB_RATE, T0 + C + 0.38); }
		R.SetValueAtTime(CB_RATE, T0 + E.Die); R.ExponentialRampToValueAtTime(0.22, T0 + E.Die + 1.25);
		Src->Start(T0 + E.In, FMath::Fmod(T0 * 3.7, FMath::Max(0.1, Idle->Duration() - 0.1))); Src->Stop(StopAt);
	}
	else
	{
		// (the field radio's engine: a low saw beating at the firing rate, through a muffled exhaust; the beat
		// is round here, so on the channel's band it is a lope and not a train of clicks)
		auto Osc = Ctx->CreateOscillator(); Osc->SetType(TEXT("sawtooth"));
		auto Elp = Ctx->CreateBiquadFilter(); Elp->SetType(TEXT("lowpass")); Elp->Frequency.SetValue(520);
		auto Elp2 = Ctx->CreateBiquadFilter(); Elp2->SetType(TEXT("lowpass")); Elp2->Frequency.SetValue(520); Elp->Connect(Elp2);
		auto Fire = Ctx->CreateOscillator(); Fire->SetType(TEXT("sine")); Fire->Frequency.SetValue(17);
		auto Fg = Ctx->CreateGain(); Fg->Gain.SetValue(0.45); Fire->Connect(Fg);
		auto Chop = Ctx->CreateGain(); Chop->Gain.SetValue(0.55); Fg->Connect(Chop->Gain);
		auto Lift = Ctx->CreateGain(); Lift->Gain.SetValue(2.2);
		Osc->Connect(Elp); Elp2->Connect(Lift); Lift->Connect(Chop); Chop->Connect(Eng);
		FS47AudioParam& F = Osc->Frequency;
		FS47AudioParam& Ff = Fire->Frequency;
		F.SetValueAtTime(31, T0); Ff.SetValueAtTime(15.5, T0);
		for (const double C : E.Cough)
		{
			F.SetValueAtTime(31, T0 + C); F.LinearRampToValueAtTime(22, T0 + C + 0.12); F.LinearRampToValueAtTime(31, T0 + C + 0.38);
			Ff.SetValueAtTime(15.5, T0 + C); Ff.LinearRampToValueAtTime(10, T0 + C + 0.12); Ff.LinearRampToValueAtTime(15.5, T0 + C + 0.38);
		}
		F.SetValueAtTime(31, T0 + E.Die); F.ExponentialRampToValueAtTime(8, T0 + E.Die + 1.25);
		Ff.SetValueAtTime(15.5, T0 + E.Die); Ff.ExponentialRampToValueAtTime(4, T0 + E.Die + 1.25);
		for (const TSharedRef<FS47OscillatorNode>& O : { Osc, Fire }) { O->Start(T0 + E.In); O->Stop(StopAt); Srcs.Add(O); }
	}
	// a dull pop in the exhaust with each cough
	for (const double C : E.Cough)
	{
		auto P = Ctx->CreateBufferSource(); P->Buffer = Noise; Srcs.Add(P);
		auto Pb = Ctx->CreateBiquadFilter(); Pb->SetType(TEXT("bandpass")); Pb->Frequency.SetValue(420); Pb->Q.SetValue(1.4);
		auto Pg = Ctx->CreateGain(); Pg->Gain.SetValueAtTime(0, T0 + C + 0.02); Pg->Gain.LinearRampToValueAtTime(0.5, T0 + C + 0.03); Pg->Gain.ExponentialRampToValueAtTime(0.001, T0 + C + 0.18);
		P->Connect(Pb); Pb->Connect(Pg); Pg->Connect(Eng);
		P->Start(T0 + C + 0.02, FMath::Fmod(C * 0.37, FMath::Max(0.1, (Noise.IsValid() ? Noise->Duration() : 1.0) - 0.3))); P->Stop(T0 + C + 0.22);
	}
	TSharedRef<FS47AudioContext> C = Ctx;
	return [C, Srcs, Out]
	{
		FS47AudioContext::FBatch Bt(*C);
		for (const TSharedPtr<FS47ScheduledSourceNode>& X : Srcs) X->Stop(); // (stopped: nothing)
		Out->Disconnect();
	};
}

// ---------- CB ----------

FS47CB::FS47CB(US47Audio* InAudio) : Audio(InAudio) {}

TSharedRef<FS47GainNode> FS47CB::Speaker(const TSharedRef<FS47AudioContext>& Ctx, const TSharedPtr<FS47AudioNode>& Pan)
{
	// the speaker: narrow, overdriven, from the dash
	auto Out0 = Ctx->CreateGain(); Out0->Gain.SetValue(0.85);
	auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(1500); Bp->Q.SetValue(1.1);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(2900);
	auto Sh = Ctx->CreateWaveShaper(); Sh->Curve = SHAPE();
	Out0->Connect(Bp); Bp->Connect(Lp); Lp->Connect(Sh); Sh->Connect(Pan);
	return Out0;
}

void FS47CB::Ambient(double Dt, bool bInCab)
{
	US47Audio* A = Audio.Get();
	const bool bCan = bInCab && A && A->Ctx.IsValid() && A->RadioBus.IsValid();
	double Secs = 0;
	const bool bGo = S47CB::AmbientStep(AmbientIn, Dt, bCan, bBusy, Secs);
	if (!bCan || bBusy) { StopAmbient(); return; }
	if (!bGo) return;
	StopAmbient(); // (the last one, long done: its speaker goes)
	if (AmbientOut.IsValid()) return; // (still fading: the next time)
	const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
	FS47AudioContext::FBatch B(*Ctx);
	AmbientOut = Speaker(Ctx, A->RadioBus);
	// mostly a voice; now and then only the channel opening on its own bed
	const bool bBed = FMath::FRand() < 0.25f;
	S47CB::FOverSound Sound = S47CB::Recorded(bBed);
	if (Sound.Voice.IsEmpty() && bBed) Sound = S47CB::Recorded(false);
	const FString Words = Sound.Voice.IsEmpty() ? FString(CB_AMBIENT_WORDS[FMath::RandRange(0, int32(UE_ARRAY_COUNT(CB_AMBIENT_WORDS)) - 1)]) : FString();
	S47CB::Over(Ctx, AmbientOut, Sound, S47CB::StaticBed(A), Words, Secs, Ctx->CurrentTime() + 0.05, CB_AMBIENT, AmbientSources);
	++AmbientCount;
	UE_LOG(LogTemp, Display, TEXT("S47: cb: the channel by itself, %.1f s (%s), next in %.0f s"), Secs, Sound.Voice.IsEmpty() ? TEXT("made") : bBed ? TEXT("bed") : TEXT("mumble"), AmbientIn);
}

void FS47CB::StopAmbient()
{
	if (!AmbientOut.IsValid()) { AmbientSources.Reset(); AmbientFadeAt = -1; return; }
	US47Audio* A = Audio.Get();
	if (!A || !A->Ctx.IsValid()) { AmbientOut.Reset(); AmbientSources.Reset(); AmbientFadeAt = -1; return; }
	FS47AudioContext::FBatch B(*A->Ctx);
	const double Now = A->Ctx->CurrentTime();
	if (AmbientFadeAt < 0)
	{
		bool bLive = false;
		for (const TSharedPtr<FS47BufferSourceNode>& S : AmbientSources) bLive |= S.IsValid() && !S->Ended();
		if (bLive)
		{
			// out of the cab, or a call: what is on goes in 60 ms, not cut
			AmbientFadeAt = Now;
			AmbientOut->Gain.CancelAndHoldAtTime(Now); AmbientOut->Gain.LinearRampToValueAtTime(0, Now + 0.06);
			for (const TSharedPtr<FS47BufferSourceNode>& S : AmbientSources) if (S.IsValid() && !S->Ended()) S->Stop(Now + 0.08);
			return;
		}
	}
	else if (Now < AmbientFadeAt + 0.1) return;
	AmbientOut->Disconnect(); AmbientOut.Reset(); AmbientSources.Reset(); AmbientFadeAt = -1;
}

double FS47CB::Call(const TArray<FS47CBLine>& Lines, const TOptional<FVector>& At, TFunction<void(const FS47CBLine&, double)> OnLine, TFunction<void()> OnEnd)
{
	US47Audio* A = Audio.Get();
	if (!A || !A->Ctx.IsValid()) return 0;
	const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
	const TSharedPtr<FS47AudioBuffer> Noise = A->NoiseBuffer();
	if (!Noise.IsValid() || bBusy || !Lines.Num()) return 0;
	A->StopPhoneCalls();
	if (A->OnPhoneCall) A->OnPhoneCall();
	bBusy = true;
	FS47AudioContext::FBatch B(*Ctx);
	// VOICE-OUT-3 (Tom 9 November 2026): N. Vega's recorded CB words were the bacall clone, now gone; every
	// CB line is the static voice under its caption (D45-20261110, StaticLine) until a speaker has a recording of her own
	TArray<TSharedPtr<FS47AudioBuffer>> Selected;
	Selected.Init(nullptr, Lines.Num());
	bool bRecorded = false;
	TArray<TSharedPtr<FS47BufferSourceNode>> Sources;
	const double T0 = Ctx->CurrentTime() + 0.05;
	// CB-SOUND-20261115: a call takes the channel from whatever was on it by itself
	StopAmbient();
	const TSharedPtr<FS47AudioNode> RadioBus = A->RadioBus;
	const TSharedPtr<FS47AudioNode> Pan = At ? A->Spatial(FVector(At->X, At->Y + 1.1, At->Z), 1.0f, RadioBus) : RadioBus;
	if (!Pan.IsValid()) { bBusy = false; return 0; }
	const TSharedRef<FS47GainNode> Out0 = Speaker(Ctx, Pan);
	// the voice: each line its own over (CB-SOUND-20261115, S47CB::Over): a soft squelch, a recorded mumble at random under the
	// caption (without the clips the static voice of D45-20261110, much lower), the squelch tail, and nothing between the lines
	// (the hiss that sat under them at .035 for the whole call is gone)
	const S47CB::FStaticBed Bed = S47CB::StaticBed(A);
	// the lines, one after the other
	double At0 = LEAD;
	TArray<double> Starts, Durations;
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		const FS47CBLine& L = Lines[I];
		const double Secs = bRecorded ? Selected[I]->Duration() : S47CB::SecsOf(L.Text);
		Durations.Add(Secs);
		Starts.Add(At0);
		if (bRecorded)
		{
			auto Source = Ctx->CreateBufferSource(); Source->Buffer = Selected[I]; Source->Connect(Out0);
			Source->Start(T0 + At0); Sources.Add(Source); At0 += Secs + GAP; continue;
		}
		const double Done = S47CB::Over(Ctx, Out0, S47CB::Recorded(), Bed, L.Text, Secs, T0 + At0, 1, Sources);
		// the next speaker keys up after this one's tail, never into it
		At0 = FMath::Max(At0 + Secs + GAP, Done - T0 + 0.25);
	}
	const double End = At0;
	// Silent source-end markers use the same pausable clock as the speaker.
	// No wall timer can caption the next sentence or finish the call during Pause.
	TSharedRef<TArray<TSharedPtr<FS47BufferSourceNode>>> All = MakeShared<TArray<TSharedPtr<FS47BufferSourceNode>>>(Sources);
	auto Marker = [&Ctx, Out0, All, T0](double Seconds, TFunction<void()> Callback)
	{
		auto Source = Ctx->CreateBufferSource(); Source->Buffer = Ctx->CreateBuffer(1, 1, Ctx->SampleRate);
		Source->Connect(Out0);
		TWeakPtr<FS47BufferSourceNode> W = Source;
		Source->OnEnded = [W, Callback] { if (const TSharedPtr<FS47BufferSourceNode> P = W.Pin()) P->Disconnect(); Callback(); };
		All->Add(Source); Source->Start(T0 + Seconds);
	};
	const TWeakPtr<FS47CB> Self = AsShared();
	const uint32 Id = ++Calls;
	const bool bOwnPan = Pan != RadioBus;
	TSharedRef<FS47AudioContext> C = Ctx;
	TFunction<void()> StopFn = [Self, Id, C, All, Out0, Pan, bOwnPan]
	{
		FS47AudioContext::FBatch Bt(*C);
		for (const TSharedPtr<FS47BufferSourceNode>& Source : *All) { Source->OnEnded = nullptr; Source->Stop(); Source->Disconnect(); }
		Out0->Disconnect();
		if (bOwnPan) Pan->Disconnect();
		if (const TSharedPtr<FS47CB> P = Self.Pin(); P.IsValid() && P->StopId == Id) { P->bBusy = false; P->StopAll = nullptr; }
	};
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		const FS47CBLine L = Lines[I];
		const double D = Durations[I];
		Marker(Starts[I], [OnLine, L, D] { if (OnLine) OnLine(L, D); });
	}
	StopAll = StopFn; StopId = Id;
	Marker(End + 0.8, [StopFn, OnEnd] { StopFn(); if (OnEnd) OnEnd(); });
	return End + 0.5;
}

double FS47CB::Engine(const TSharedPtr<FS47AudioBuffer>& Idle, const TSharedPtr<FS47AudioNode>& Dest)
{
	US47Audio* A = Audio.Get();
	if (!A || !A->Ctx.IsValid()) return 0;
	const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
	const TSharedPtr<FS47AudioBuffer> Noise = A->NoiseBuffer();
	if (!Noise.IsValid() || bBusy) return 0;
	bBusy = true;
	FS47AudioContext::FBatch B(*Ctx);
	auto Pan = Ctx->CreateStereoPanner(); Pan->Pan.SetValue(0.35); Pan->Connect(Dest);
	const double T0 = Ctx->CurrentTime() + 0.05;
	const TFunction<void()> H = S47CB::EngineOnChannel(Ctx, Pan, Noise, Idle, T0);
	// (and gone by itself at the end, on the same clock, if nothing has stopped it first)
	auto EndSrc = Ctx->CreateBufferSource(); EndSrc->Buffer = Ctx->CreateBuffer(1, 1, Ctx->SampleRate); EndSrc->Connect(Pan);
	const TWeakPtr<FS47CB> Self = AsShared();
	const uint32 Id = ++Calls;
	const TSharedPtr<FS47BufferSourceNode> EndP = EndSrc;
	const TSharedPtr<FS47StereoPannerNode> PanP = Pan;
	TSharedRef<FS47AudioContext> C = Ctx;
	TFunction<void()> StopFn = [Self, Id, C, EndP, H, PanP]
	{
		FS47AudioContext::FBatch Bt(*C);
		EndP->OnEnded = nullptr; EndP->Stop();
		H();
		PanP->Disconnect();
		if (const TSharedPtr<FS47CB> P = Self.Pin(); P.IsValid() && P->StopId == Id) { P->bBusy = false; P->StopAll = nullptr; P->Out.Reset(); }
	};
	EndSrc->OnEnded = [Self, Id, StopFn] { if (const TSharedPtr<FS47CB> P = Self.Pin(); P.IsValid() && P->StopId == Id && P->StopAll) StopFn(); };
	EndSrc->Start(T0 + S47CB::ENGINE().End + 0.4);
	StopAll = StopFn; StopId = Id; Out = Pan;
	return S47CB::ENGINE().End;
}

// ---------- self test ----------

bool FS47CB::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s cb: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// core/radio.ts: the numbers the browser gives for these lines (node, the same functions)
	Check(FMath::IsNearlyEqual(S47CB::SecsOf(TEXT("SARO seven, this is Sierra. You hear me?")), 3.66) && S47CB::SecsOf(TEXT("Hi")) == 2.4 && S47CB::SecsOf(FString::ChrN(40, 'a').Replace(TEXT("a"), TEXT("a "))) == 7.5, TEXT("secsOf"));
	const TArray<S47CB::FSyllable> Y = S47CB::Syllables(TEXT("SARO seven, this is Sierra. You hear me?"), 3.66);
	// words: SARO(1) seven,(2) this(1) is(1) Sierra.(2) You(1) hear(1) me?(1) = 10 syllables, three pauses
	Check(Y.Num() == 10 && FMath::IsNearlyEqual(Y[1].At, (3.66 - 3 * 0.16) / 10) && Y.Last().F == 1.25 && FMath::IsNearlyEqual(Y[3].At - Y[2].At, 0.16 + (3.66 - 0.48) / 10), TEXT("syllables: count, pauses and the rising question"));
	FRng R{ Seed(TEXT("abc")) };
	const double R0 = R();
	Check(Seed(TEXT("abc")) == 440920331u && FMath::IsNearlyEqual(R0, 0.5166419988963753, 1e-12), FString::Printf(TEXT("the line's own random numbers (seed %u, first %.17g)"), Seed(TEXT("abc")), R0));
	Check(S47CB::Pitch(TEXT("woman")) == 212 && S47CB::Pitch(TEXT("old")) == 104, TEXT("PITCH"));
	// the engine on the channel, rendered offline: it is there, then the channel is quiet before its tail
	TSharedRef<FS47AudioContext> Ctx = FS47AudioContext::Make(48000.f);
	TSharedRef<FS47AudioBuffer> Noise = Ctx->CreateBuffer(1, 48000 * 2, 48000.f);
	FRandomStream Rs(47);
	for (int32 I = 0; I < Noise->Length(); ++I) Noise->GetChannelData(0)[I] = Rs.FRand() * 2 - 1;
	const TFunction<void()> Halt = S47CB::EngineOnChannel(Ctx, Ctx->Destination, Noise, nullptr, 0.0);
	auto Rms = [&](double From, double To)
	{
		TArray<float> Buf;
		const int32 Frames = int32((To - From) * 48000);
		Buf.SetNumZeroed(Frames * 2);
		Ctx->Render(Buf.GetData(), Frames, 2);
		double S = 0;
		for (float V : Buf) S += V * V;
		return FMath::Sqrt(S / FMath::Max(1, Buf.Num()));
	};
	Rms(0, 2.0);
	const double Up = Rms(2.0, 5.0);
	Rms(5.0, 9.6);
	const double Dead = Rms(9.6, 12.2), Tail = Rms(12.2, 12.6);
	Check(Up > Dead * 5 && Tail > Dead * 2, FString::Printf(TEXT("the engine on the channel %.4f, dead %.5f, the tail %.4f"), Up, Dead, Tail));
	Halt();
	Ctx->Close();
	// D45-20261110: a line on the channel is the set's static in the words' rhythm: there while the line lasts and gone after it,
	// noise and not a pitched horn (many zero crossings), pushed up and pulled down per syllable, and never the same twice
	auto RenderLine = [&](TArray<float>& Mono)
	{
		TSharedRef<FS47AudioContext> Lc = FS47AudioContext::Make(48000.f);
		S47CB::FStaticBed Bed; Bed.Buffer = Noise; Bed.Makeup = 1;
		TArray<TSharedPtr<FS47BufferSourceNode>> Made;
		{ FS47AudioContext::FBatch Bt(*Lc); S47CB::StaticLine(Lc, Lc->Destination, Bed, nullptr, TEXT("SARO seven, this is Sierra. You hear me?"), 3.66, 0.1, 0, 1, Made); }
		TArray<float> Two; Two.SetNumZeroed(int32(4.4 * 48000) * 2); Lc->Render(Two.GetData(), int32(4.4 * 48000), 2);
		Mono.SetNumZeroed(Two.Num() / 2); for (int32 I = 0; I < Mono.Num(); ++I) Mono[I] = Two[I * 2];
		Lc->Close();
		return Made.Num();
	};
	TArray<float> First, Second;
	const int32 Started = RenderLine(First); RenderLine(Second);
	auto Span = [&](double From, double To) { double Sum = 0; int32 Count = 0; for (int32 I = int32(From * 48000); I < FMath::Min(First.Num(), int32(To * 48000)); ++I, ++Count) Sum += double(First[I]) * First[I]; return FMath::Sqrt(Sum / FMath::Max(1, Count)); };
	const double On = Span(0.15, 3.7), After = Span(4.0, 4.4);
	int32 Crossings = 0; for (int32 I = int32(0.15 * 48000) + 1; I < int32(3.7 * 48000); ++I) if ((First[I] >= 0) != (First[I - 1] >= 0)) ++Crossings;
	double Loud = 0, Quiet = 1e9; for (double W = 0.2; W < 3.6; W += 0.05) { const double V = Span(W, W + 0.05); Loud = FMath::Max(Loud, V); Quiet = FMath::Min(Quiet, V); }
	double Apart = 0; for (int32 I = 0; I < FMath::Min(First.Num(), Second.Num()); ++I) Apart += FMath::Abs(First[I] - Second[I]);
	const double PerSec = Crossings / 3.55;
	Check(Started >= 1 && On > 0.01 && After < On * 0.05 && PerSec > 1000 && Loud > Quiet * 2 && Apart > 1, FString::Printf(TEXT("D45: the static voice: line %.4f, after it %.5f, %.0f crossings a second, syllables %.4f over %.4f, two takes apart by %.1f"), On, After, PerSec, Loud, Quiet, Apart));
	// CB-SOUND-20261115: an over through the dash speaker, rendered offline, with made "clips" (the recorded path) and with none (the
	// stand-in): heard while it lasts, its tail, and then silence: no hiss left on after the line
	auto RenderOver = [&](const S47CB::FOverSound& Sound, double Secs, double& During, double& Silence, double& Done)
	{
		TSharedRef<FS47AudioContext> Oc = FS47AudioContext::Make(48000.f);
		TArray<TSharedPtr<FS47BufferSourceNode>> Made;
		S47CB::FStaticBed Bed; Bed.Buffer = Noise; Bed.Makeup = 1;
		{
			FS47AudioContext::FBatch Bt(*Oc);
			const TSharedRef<FS47GainNode> Spk = Speaker(Oc, Oc->Destination);
			Done = S47CB::Over(Oc, Spk, Sound, Bed, TEXT("SARO seven, this is Sierra. You hear me?"), Secs, 0.1, 1, Made);
		}
		const int32 Frames = int32((Done + 1.5) * 48000);
		TArray<float> Two; Two.SetNumZeroed(Frames * 2); Oc->Render(Two.GetData(), Frames, 2);
		auto Part = [&](double From, double To) { double Sum = 0; int32 Count = 0; for (int32 I = int32(From * 48000); I < FMath::Min(Frames, int32(To * 48000)); ++I, ++Count) Sum += double(Two[I * 2]) * Two[I * 2]; return FMath::Sqrt(Sum / FMath::Max(1, Count)); };
		During = Part(0.3, 0.1 + Secs); Silence = Part(Done + 0.1, Done + 1.4);
		Oc->Close();
	};
	{
		// a made mumble: noise pulsed at syllable rate, two seconds (so a 3.5 s over chains two), and a made tail
		S47CB::FOverSound Rec;
		TSharedRef<FS47AudioContext> Mk = FS47AudioContext::Make(48000.f);
		TSharedRef<FS47AudioBuffer> Mum = Mk->CreateBuffer(1, 48000 * 2, 48000.f), Tl = Mk->CreateBuffer(1, 48000 * 6 / 10, 48000.f);
		for (int32 I = 0; I < Mum->Length(); ++I) Mum->GetChannelData(0)[I] = float((Rs.FRand() * 2 - 1) * 0.05 * (0.6 + 0.4 * FMath::Sin(I / 48000.0 * 2 * PI * 4)));
		for (int32 I = 0; I < Tl->Length(); ++I) Tl->GetChannelData(0)[I] = float((Rs.FRand() * 2 - 1) * 0.03 * (1 - I / double(Tl->Length())));
		Mk->Close();
		Rec.Voice = { Mum, Mum }; Rec.Tail = Tl;
		double During = 0, Silence = 0, Done = 0;
		RenderOver(Rec, 3.5, During, Silence, Done);
		Check(During > 0.005 && Silence < 1e-5 && FMath::IsNearlyEqual(Done, 0.1 + 0.05 + 3.5 + 0.6, 1e-6), FString::Printf(TEXT("CB-SOUND: a recorded over: %.4f while it lasts, %.6f after its tail (done at %.2f s): no hiss left on"), During, Silence, Done));
		double FDuring = 0, FSilence = 0, FDone = 0;
		RenderOver(S47CB::FOverSound(), 3.0, FDuring, FSilence, FDone);
		Check(FDuring > 0.001 && FSilence < 1e-5 && FDone < 0.1 + 0.05 + 3.0 + 0.25, FString::Printf(TEXT("CB-SOUND: without the clips the static voice stands in: %.4f while it lasts, %.6f after it"), FDuring, FSilence));
	}
	{
		// the channel by itself: 1-4 s overs, 15-60 s of nothing after each, the first a while after getting in, none out of the
		// cab or over a call, and a quiet spell after a call
		double In = -1, Secs = 0, Clock = 0, LastEnd = -1, FirstAt = -1, MinGap = 1e9, MaxGap = 0, MinSecs = 1e9, MaxSecs = 0;
		int32 Overs = 0;
		for (; Clock < 1800; Clock += 0.1)
			if (S47CB::AmbientStep(In, 0.1, true, false, Secs))
			{
				if (FirstAt < 0) FirstAt = Clock;
				if (LastEnd >= 0) { MinGap = FMath::Min(MinGap, Clock - LastEnd); MaxGap = FMath::Max(MaxGap, Clock - LastEnd); }
				MinSecs = FMath::Min(MinSecs, Secs); MaxSecs = FMath::Max(MaxSecs, Secs);
				LastEnd = Clock + Secs; ++Overs;
			}
		Check(Overs >= 20 && FirstAt >= 7.4 && FirstAt <= 30.1 && MinGap >= 15 && MaxGap <= 61.1 && MinSecs >= 1 && MaxSecs <= 4, FString::Printf(TEXT("CB-SOUND: the channel by itself in the cab: %d overs in 30 min, the first at %.1f s, %.1f-%.1f s each, %.1f-%.1f s of silence between"), Overs, FirstAt, MinSecs, MaxSecs, MinGap, MaxGap));
		bool bAny = false;
		for (int32 I = 0; I < 3000; ++I) bAny |= S47CB::AmbientStep(In, 0.1, false, false, Secs);
		const bool bOut = !bAny && In < 0;
		In = 0.05;
		for (int32 I = 0; I < 600; ++I) bAny |= S47CB::AmbientStep(In, 0.1, true, true, Secs);
		double Hush = 0;
		while (!S47CB::AmbientStep(In, 0.1, true, false, Secs) && Hush < 100) Hush += 0.1;
		Check(bOut && !bAny && Hush >= 14.8, FString::Printf(TEXT("CB-SOUND: nothing out of the cab or over a call, and %.1f s of quiet after the call"), Hush));
		Check(!S47CB::Clip(TEXT("cbnothing")).IsValid() && S47CB::Clips(TEXT("cbnothing")) == 0 && S47CB::Recorded(false).Voice.Num() == (S47CB::Clips(TEXT("cbmumble")) > 0 ? 3 : 0),
			FString::Printf(TEXT("CB-SOUND: clips found when the build has them (%d mumble, %d tail, %d bed), none asked for that is not there"), S47CB::Clips(TEXT("cbmumble")), S47CB::Clips(TEXT("cbtail")), S47CB::Clips(TEXT("cbbed"))));
	}
	return bOk;
}
