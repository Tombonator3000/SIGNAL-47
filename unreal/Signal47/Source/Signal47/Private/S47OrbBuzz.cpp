#include "S47OrbBuzz.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "S47SoundMixer.h"
#include "S47Ambience.h"
#include "S47OrbAscent.h"

namespace S47OrbBuzzLocal
{
	// 0 at Reach, 1 at Close and in, smooth both ends.
	double Near(double Dist)
	{
		if (!FMath::IsFinite(Dist)) return 0;
		const double K = FMath::Clamp((FS47OrbBuzz::Reach - Dist) / (FS47OrbBuzz::Reach - FS47OrbBuzz::Close), 0.0, 1.0);
		return K * K * (3 - 2 * K);
	}
	double Fall(double Dist) { return FS47PannerNode::DistanceGain(ES47DistanceModel::Inverse, FMath::Max(0.0, Dist), FS47OrbBuzz::PanRef, 80, 1.0); }
	int32 Serial = 0;
}

double FS47OrbBuzz::HumLevel(double Dist, double Show)
{
	const double S = FMath::IsFinite(Show) ? FMath::Clamp(Show, 0.0, 1.0) : 0;
	return .16 * S47OrbBuzzLocal::Near(Dist) * S;
}
double FS47OrbBuzz::CrackleLevel(double Dist, double Show)
{
	const double S = FMath::IsFinite(Show) ? FMath::Clamp(Show, 0.0, 1.0) : 0;
	return .22 * FMath::Pow(S47OrbBuzzLocal::Near(Dist), 2.4) * S;
}
double FS47OrbBuzz::HeardHum(double Dist) { return HumLevel(Dist) * S47OrbBuzzLocal::Fall(Dist); }
double FS47OrbBuzz::HeardCrackle(double Dist) { return CrackleLevel(Dist) * S47OrbBuzzLocal::Fall(Dist); }
// SELFTEST-FIX-20261115: the cube (was ^1.6) so that the pops thin out quickly away from the orb: at 15 m about 3 a second, beside it 23.5
// (with ^1.6 still 7 at 15 m, so «faster close to», over four times, never held).
double FS47OrbBuzz::PopsPerSecond(double Dist) { return 1.5 + 22 * FMath::Pow(S47OrbBuzzLocal::Near(Dist), 3.0); }
double FS47OrbBuzz::PopChance(double Dist, double Dt) { return 1 - FMath::Exp(-PopsPerSecond(Dist) * FMath::Clamp(FMath::IsFinite(Dt) ? Dt : 0.0, 0.0, .1)); }

FS47OrbBuzz::~FS47OrbBuzz() { Stop(0.05); }

bool FS47OrbBuzz::Build(US47Audio* A)
{
	if (bBuilt) return true;
	if (!IsValid(A) || !A->Ctx.IsValid() || !A->SfxBus.IsValid()) return false;
	const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
	Owner = A; Rng.Initialize(0x0b2b + S47OrbBuzzLocal::Serial);
	{
		FS47AudioContext::FBatch B(*Ctx);
		const TSharedRef<FS47PannerNode> P = Ctx->CreatePanner();
		P->PanningModel = TEXT("equalpower"); P->SetDistanceModel(TEXT("inverse")); P->RefDistance = PanRef; P->RolloffFactor = 1; P->MaxDistance = 80;
		P->Connect(A->SfxBus); Pan = P;
		// the hum: dull, low, as the cabinets'
		HumGain = Ctx->CreateGain(); HumGain->Gain.SetValue(0);
		const TSharedRef<FS47BiquadFilterNode> Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(1100);
		HumGain->Connect(Lp); Lp->Connect(P);
		// the crackle: thin, high
		CrackleGain = Ctx->CreateGain(); CrackleGain->Gain.SetValue(0);
		const TSharedRef<FS47BiquadFilterNode> Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(1800);
		CrackleGain->Connect(Hp); Hp->Connect(P);
	}
	MixKey = FString::Printf(TEXT("equipment:orbbuzz:%d"), ++S47OrbBuzzLocal::Serial);
	// ORB-HUM-20261127: the orb's own hum, a little off in pitch for each, from anywhere in the loop
	const TSharedPtr<FS47AudioBuffer> OrbHum = FS47OrbAscent::HumOn() ? FS47Ambience::NightClipAt(TEXT("orbhum"), 0) : TSharedPtr<FS47AudioBuffer>();
	bOrbHum = OrbHum.IsValid();
	TArray<FString> Errors;
	bMix = !bOrbHum && !FS47Ambience::NoYtHum() && A->PlaySoundMix(MixKey, TEXT("electrical_hum"), ES47SoundUse::Equipment, Errors, HumGain);
	if (bOrbHum)
	{
		FS47AudioContext::FBatch B(*Ctx);
		HumSrc = Ctx->CreateBufferSource(); HumSrc->Buffer = OrbHum; HumSrc->bLoop = true; HumSrc->PlaybackRate.SetValue(Rng.FRandRange(.96f, 1.04f));
		const TSharedRef<FS47GainNode> G = Ctx->CreateGain(); G->Gain.SetValue(FS47OrbAscent::BuzzHum);
		HumSrc->Connect(G); G->Connect(HumGain); HumSrc->Start(Ctx->CurrentTime(), Rng.FRandRange(0.f, float(FMath::Max(0., OrbHum->Duration() - 1.))));
	}
	else if (bMix) A->SoundMixFrame(MixKey, 0, 0, 1, Ctx->CurrentTime());
	else
	{
		// as US47Audio::Hum without the bank: mains and its harmonics, a little off so it is not the cabinets'
		FS47AudioContext::FBatch B(*Ctx);
		struct FPart { double F, G; const TCHAR* Type; };
		for (const FPart& Pt : { FPart{ 61.5, 1, TEXT("sine") }, FPart{ 123, .5, TEXT("sine") }, FPart{ 184.5, .14, TEXT("square") } })
		{
			auto O = Ctx->CreateOscillator(); O->SetType(Pt.Type); O->Frequency.SetValue(Pt.F);
			auto G = Ctx->CreateGain(); G->Gain.SetValue(Pt.G); O->Connect(G); G->Connect(HumGain); O->Start();
			Tones.Add(O);
		}
	}
	const FString Rec = A->Or(TEXT("radio_crackle_long"), A->Or(TEXT("radio_crackle_short")));
	if (!Rec.IsEmpty())
	{
		FS47Sound O; O.Gain = 1.f; O.bLoop = true; O.DestNode = CrackleGain; O.Rate = .8f;
		O.From = Rng.FRandRange(0.f, 1.f);
		const FS47Play H = A->Sfx(Rec, O);
		Crackle = H.Src;
	}
	if (!Crackle.IsValid())
	{
		// no recording: the shared noise, gated into pops every frame
		FS47AudioContext::FBatch B(*Ctx);
		Gate = Ctx->CreateGain(); Gate->Gain.SetValue(0);
		const TSharedRef<FS47BufferSourceNode> N = A->NoiseSrc(false, true);
		N->Connect(Gate); Gate->Connect(CrackleGain); N->Start();
		Crackle = N;
	}
	bBuilt = true;
	return true;
}

void FS47OrbBuzz::Frame(US47Audio* A, bool bOn, const FVector& At, const FVector& Ear, double Show, double Dt)
{
	const double Dist = FVector::Distance(At, Ear);
	const bool bWant = bOn && FMath::IsFinite(Dist) && Dist < Reach + 4;
	if (!bWant)
	{
		Hum = Crack = 0;
		if (bBuilt && (OffFor += FMath::Max(0.0, Dt)) > 3) Stop();
		else if (bBuilt && HumGain && Owner.IsValid() && Owner->Ctx.IsValid())
		{
			FS47AudioContext::FBatch B(*Owner->Ctx);
			const double T = Owner->Ctx->CurrentTime();
			HumGain->Gain.SetTargetAtTime(0, T, .25); CrackleGain->Gain.SetTargetAtTime(0, T, .2);
		}
		return;
	}
	OffFor = 0;
	if (!Build(A)) return;
	US47Audio* Au = Owner.Get(); if (!Au || !Au->Ctx.IsValid()) return;
	Hum = HumLevel(Dist, Show); Crack = CrackleLevel(Dist, Show);
	FS47AudioContext::FBatch B(*Au->Ctx);
	const double T = Au->Ctx->CurrentTime();
	Pan->PositionX.SetTargetAtTime(At.X, T, .03); Pan->PositionY.SetTargetAtTime(At.Y, T, .03); Pan->PositionZ.SetTargetAtTime(At.Z, T, .03);
	// the hum wavers a little, as a bad transformer does
	HumGain->Gain.SetTargetAtTime(Hum * (.85 + .15 * FMath::Sin(T * 2.3)), T, .12);
	CrackleGain->Gain.SetTargetAtTime(Crack * (bOrbHum ? FS47OrbAscent::BuzzCrackleK : 1.), T, .08);
	if (bMix) Au->SoundMixFrame(MixKey, 0, 0, 1, T);
	if (Gate)
	{
		// pops at random, more and louder the nearer
		if (Rng.FRand() < PopChance(Dist, Dt))
		{
			const double Amp = .4 + .6 * FMath::Pow(double(Rng.FRand()), 3.0), Len = Rng.FRandRange(.002f, .012f);
			Gate->Gain.CancelScheduledValues(T); Gate->Gain.SetValueAtTime(Amp, T); Gate->Gain.SetTargetAtTime(0, T + Len, Len * .5);
		}
	}
}

void FS47OrbBuzz::Stop(double Fade)
{
	if (!bBuilt) return;
	bBuilt = false; Hum = Crack = 0; OffFor = 0;
	US47Audio* A = Owner.Get();
	if (!A || !A->Ctx.IsValid()) { HumGain.Reset(); CrackleGain.Reset(); Gate.Reset(); Pan.Reset(); Tones.Empty(); Crackle.Reset(); HumSrc.Reset(); bOrbHum = false; return; }
	if (bMix) A->StopSoundMix(MixKey, float(Fade));
	bMix = false;
	FS47AudioContext::FBatch B(*A->Ctx);
	const double T = A->Ctx->CurrentTime();
	HumGain->Gain.SetTargetAtTime(0, T, Fade * .4); CrackleGain->Gain.SetTargetAtTime(0, T, Fade * .4);
	for (const TSharedPtr<FS47OscillatorNode>& O : Tones) O->Stop(T + Fade + .5);
	if (Crackle) Crackle->Stop(T + Fade + .5);
	if (HumSrc) HumSrc->Stop(T + Fade + .5);
	const TSharedPtr<FS47PannerNode> P = Pan;
	A->Ctx->SetTimeout(Fade + .8, [P] { if (P) P->Disconnect(); });
	HumGain.Reset(); CrackleGain.Reset(); Gate.Reset(); Pan.Reset(); Tones.Empty(); Crackle.Reset(); HumSrc.Reset(); bOrbHum = false;
}

bool FS47OrbBuzz::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s orb buzz: %s"), b ? TEXT("ok  ") : TEXT("FAIL"), What)); bOk &= b; };
	const double Ds[] = { .5, 1.5, 3, 6, 10, 15, 20, 25 };
	bool bDown = true, bRatio = true;
	for (int32 I = 1; I < UE_ARRAY_COUNT(Ds); ++I)
	{
		bDown &= HeardHum(Ds[I]) < HeardHum(Ds[I - 1]) || Ds[I - 1] < Close;
		bDown &= HeardCrackle(Ds[I]) < HeardCrackle(Ds[I - 1]) || Ds[I - 1] < Close;
		bRatio &= CrackleLevel(Ds[I]) / FMath::Max(1e-9, HumLevel(Ds[I])) <= CrackleLevel(Ds[I - 1]) / FMath::Max(1e-9, HumLevel(Ds[I - 1])) + 1e-9;
	}
	Check(bDown, TEXT("hum and crackle are louder the nearer the orb, at every step from 25 m in"));
	Check(bRatio, TEXT("close in the crackle grows faster than the hum"));
	Check(HeardHum(Reach) == 0 && HeardCrackle(Reach + 5) == 0 && HumLevel(TNumericLimits<double>::Max()) == 0, TEXT("nothing at all from the reach (26 m) out"));
	Check(HumLevel(2) <= .16 && CrackleLevel(2) <= .22 && HeardHum(2) > .1, TEXT("faint: under the cabinets' hum even beside it, but there at arm's length"));
	Check(HeardHum(20) < HeardHum(3) * .05, TEXT("at 20 m a twentieth of what it is at 3 m"));
	Check(HumLevel(3, 0) == 0 && HumLevel(3, .5) == HumLevel(3) * .5, TEXT("a dimmed orb hums less; an unlit one not at all"));
	bool bPops = true;
	for (int32 I = 1; I < UE_ARRAY_COUNT(Ds); ++I) bPops &= PopsPerSecond(Ds[I]) <= PopsPerSecond(Ds[I - 1]) && PopChance(Ds[I], .016) <= PopChance(Ds[I - 1], .016);
	Check(bPops && PopsPerSecond(1) > PopsPerSecond(15) * 4 && PopChance(1, .016) > PopChance(15, .016) * 4 && PopChance(1, 1) < 1, TEXT("pops come faster close to"));
	FS47OrbBuzz Bare; Bare.Frame(nullptr, true, FVector::ZeroVector, FVector(2, 0, 0), 1, .016);
	Check(!Bare.Playing(), TEXT("without audio nothing is built"));
	Lines.Add(FString::Printf(TEXT("     orb buzz heard: hum %.3f/%.3f/%.3f, crackle %.3f/%.3f/%.3f at 2/8/18 m"), HeardHum(2), HeardHum(8), HeardHum(18), HeardCrackle(2), HeardCrackle(8), HeardCrackle(18)));
	return bOk;
}
