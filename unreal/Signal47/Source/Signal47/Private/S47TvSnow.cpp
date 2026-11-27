#include "S47TvSnow.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "HAL/IConsoleManager.h"

// TV-SNOW-20261127: see the header.
namespace S47TvSnowLocal
{
	TAutoConsoleVariable<int32> CvSnow(TEXT("s47.audio.TvSnow"), 1, TEXT("TV-SNOW-20261127 (Tom 27 Nov: «tv forstyrrelse gir blip blip blop lyder som ikke passer, finn static snow gratis lyder eller lignende»): 1 the television sets' snow and interference sound as an analogue set's snow: a broad hiss (darker when faint, brighter when full), a little mains hum and soft crackle, following how much of the picture is snow within 50 ms; the test card's tone no longer slides or wavers, it ducks under the snow. 0 the sets' sound exactly as before. Read when a set's sound is built and every frame."));
	constexpr double WhiteRms = .577, Nyquist = 24000., Low = 180.;
	double Sat(double A) { return FMath::IsFinite(A) ? FMath::Clamp(A, 0., 1.) : 0.; }
}

bool FS47TvSnow::On() { return S47TvSnowLocal::CvSnow.GetValueOnGameThread() != 0; }
double FS47TvSnow::Hiss(double Amount) { const double A = S47TvSnowLocal::Sat(Amount); return A > 0 ? FMath::Pow(A, .8) : 0.; }
double FS47TvSnow::Colour(double Amount) { return 3500. + 6000. * S47TvSnowLocal::Sat(Amount); }
double FS47TvSnow::Pops(double Amount) { const double A = S47TvSnowLocal::Sat(Amount); return A > 0 ? 2. + 22. * A : 0.; }
double FS47TvSnow::Hum(double Amount) { const double A = S47TvSnowLocal::Sat(Amount); return A > 0 ? HumK * (.4 + .6 * A) : 0.; }
double FS47TvSnow::HissRms(double Amount, double Base)
{
	using namespace S47TvSnowLocal;
	return Base * Hiss(Amount) * WhiteRms * FMath::Sqrt(FMath::Max(0., Colour(Amount) - Low) / Nyquist);
}

bool FS47TvSnow::Build(US47Audio* A, const TSharedPtr<FS47AudioNode>& Out)
{
	if (Built()) return true;
	if (!A || !A->Ctx.IsValid() || !Out.IsValid() || !A->NoiseBuffer().IsValid()) return false;
	const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
	Owner = A;
	FS47AudioContext::FBatch B(*Ctx);
	const double T = Ctx->CurrentTime();
	auto Gain = [&] { const TSharedRef<FS47GainNode> G = Ctx->CreateGain(); G->Gain.SetValue(0); G->Connect(Out); return G; };
	{ // the hiss: the white noise, its bottom cut, its top closed with the amount (always well under the line whine)
		const TSharedRef<FS47BufferSourceNode> N = A->NoiseSrc(false, true);
		const TSharedRef<FS47BiquadFilterNode> Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(S47TvSnowLocal::Low);
		const TSharedRef<FS47BiquadFilterNode> Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(Colour(0)); Lp->Q.SetValue(.5);
		HissG = Gain(); ColourF = Lp;
		N->Connect(Hp); Hp->Connect(Lp); Lp->Connect(HissG); N->Start(T, 3. * Rng.FRand());
		Sources.Add(N);
	}
	{ // the hum: the mains and its second, low
		HumG = Gain();
		for (const double F : { 60., 120. })
		{
			const TSharedRef<FS47OscillatorNode> O = Ctx->CreateOscillator(); O->Frequency.SetValue(F);
			const TSharedRef<FS47GainNode> G = Ctx->CreateGain(); G->Gain.SetValue(F < 100 ? .7 : .3);
			O->Connect(G); G->Connect(HumG); O->Start(T);
			Sources.Add(O);
		}
	}
	{ // the crackle: the noise gated into short pops, high
		const TSharedRef<FS47BufferSourceNode> N = A->NoiseSrc(false, true);
		GateG = Ctx->CreateGain(); GateG->Gain.SetValue(0);
		const TSharedRef<FS47BiquadFilterNode> Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(2500);
		CrackleG = Gain();
		N->Connect(GateG); GateG->Connect(Hp); Hp->Connect(CrackleG); N->Start(T, 3. * Rng.FRand());
		Sources.Add(N);
	}
	return true;
}

void FS47TvSnow::Frame(double Amount, double Base, double Dt)
{
	US47Audio* A = Owner.Get();
	if (!Built() || !A || !A->Ctx.IsValid()) return;
	const double Am = S47TvSnowLocal::Sat(Amount), Lv = FMath::IsFinite(Base) ? FMath::Max(0., Base) : 0.;
	FS47AudioContext::FBatch B(*A->Ctx);
	const double T = A->Ctx->CurrentTime();
	HissG->Gain.SetTargetAtTime(Lv * Hiss(Am), T, Tau);
	ColourF->Frequency.SetTargetAtTime(Colour(Am), T, .05);
	HumG->Gain.SetTargetAtTime(Lv * Hum(Am), T, Tau);
	CrackleG->Gain.SetTargetAtTime(Lv * CrackleK * Am, T, Tau);
	// pops at random, more of them the stronger the snow
	const double P = 1. - FMath::Exp(-Pops(Am) * FMath::Clamp(FMath::IsFinite(Dt) ? Dt : 0., 0., .1));
	if (Am > 0 && Rng.FRand() < P)
	{
		const double Amp = .3 + .7 * FMath::Pow(double(Rng.FRand()), 2.), Len = Rng.FRandRange(.002f, .008f);
		GateG->Gain.CancelScheduledValues(T); GateG->Gain.SetValueAtTime(Amp, T); GateG->Gain.SetTargetAtTime(0, T + Len, Len * .5);
	}
}

void FS47TvSnow::Stop(double Fade)
{
	US47Audio* A = Owner.Get();
	if (Built() && A && A->Ctx.IsValid())
	{
		FS47AudioContext::FBatch B(*A->Ctx);
		const double T = A->Ctx->CurrentTime();
		for (const TSharedPtr<FS47GainNode>& G : { HissG, HumG, CrackleG }) G->Gain.SetTargetAtTime(0, T, FMath::Max(.005, Fade * .4));
		for (const TSharedPtr<FS47ScheduledSourceNode>& S : Sources) S->Stop(T + Fade + .3);
		const TSharedPtr<FS47GainNode> H = HissG, U = HumG, C = CrackleG;
		A->Ctx->SetTimeout(Fade + .5, [H, U, C] { if (H) H->Disconnect(); if (U) U->Disconnect(); if (C) C->Disconnect(); });
	}
	HissG.Reset(); HumG.Reset(); CrackleG.Reset(); GateG.Reset(); ColourF.Reset(); Sources.Empty();
}

bool FS47TvSnow::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s tv snow: %s"), b ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= b; };
	bool bUp = true;
	for (double X = .1; X <= 1.0001; X += .1) bUp &= Hiss(X) > Hiss(X - .1) && Colour(X) > Colour(X - .1) && Pops(X) > Pops(X - .1) && Hum(X) >= Hum(X - .1);
	Check(bUp && Hiss(0) == 0 && Pops(0) == 0 && Hum(0) == 0 && Hiss(1) == 1, TEXT("nothing without snow; hiss, brightness, crackle and hum all grow with it"));
	Check(Colour(1) < 15734. * .7 && Colour(0) >= 3000., FString::Printf(TEXT("the hiss is broad (180 Hz to %.0f-%.0f Hz) and stays well under the 15.734 kHz line whine"), Colour(0), Colour(1)));
	Check(Tau * 4 <= .05, FString::Printf(TEXT("it follows the picture's snow within 50 ms (time constant %.0f ms)"), Tau * 1000));
	Check(HissRms(1, .14) > .035 && HissRms(1, .14) < .065, FString::Printf(TEXT("full snow at the sets' level: %.3f est. RMS (the old noise about .05)"), HissRms(1, .14)));
	FS47TvSnow Bare; Check(!Bare.Build(nullptr, nullptr) && !Bare.Built(), TEXT("without audio nothing is built"));
	return bOk;
}
