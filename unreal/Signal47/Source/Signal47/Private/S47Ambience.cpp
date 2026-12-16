// web/src/core/ambience.ts
#include "S47Ambience.h"
#include "HAL/IConsoleManager.h"
#include "S47DogReal.h"
#include "S47Weather.h"
#include "S47IndoorAudio.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"

namespace S47AmbienceLocal
{
	TAutoConsoleVariable<int32> CvWindReal(TEXT("s47.audio.WindReal"), 1,
		TEXT("WIND-REAL-20261127 (Tom 27 Nov: the wind's hiss too loud and too constant): 1 the wind as a desert night has it, long lulls, a low "
			 "breeze and the hiss in gusts that swell and die; 0 the old steady wind bed."), ECVF_Default);
}

namespace
{
	double Rnd(double A, double B) { return A + FMath::FRand() * (B - A); }
	template <typename T> const T& Pick(const TArray<T>& A) { return A[FMath::Min(A.Num() - 1, int32(FMath::FRand() * A.Num()))]; }
	constexpr double Pi = 3.14159265358979323846;
	struct FTimeOfDay { double Hour, Temp, Dawn, Night; };
	FTimeOfDay TimeOfDay(double Clock)
	{
		const double Hour = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0) / 3600;
		// Unreal's extended evening starts before 21:00. The old modulo treated
		// 17:20 as twenty hours into a freezing night, then jumped warm at 21:00.
		// Keep the established 21:00-to-dawn cooling, with a continuous evening.
		const double CoolingHours = Hour < 12 ? Hour + 3 : FMath::Max(Hour - 21, 0.0);
		const double Dawn = FMath::Clamp((Hour - 4.9) / 0.6, 0.0, 1.0) * (Hour < 12 ? 1 : 0);
		const double Evening = FMath::Clamp(Hour - 18, 0.0, 1.0);
		const double Night = Hour < 12 ? 1 - Dawn : Evening * Evening * (3 - 2 * Evening);
		return { Hour, 16 - 1.2 * CoolingHours, Dawn, Night };
	}
}

// ---------- Drift ----------

FS47Ambience::FDrift::FDrift(FS47AudioParam& InParam, double InLo, double InHi, double Every0, double Every1, double Tau0, double Tau1)
	: Param(&InParam), Lo(InLo), Hi(InHi)
{
	Every[0] = Every0; Every[1] = Every1; Tau[0] = Tau0; Tau[1] = Tau1;
	Value = Rnd(Lo, Hi); Param->SetValue(Value);
}

void FS47Ambience::FDrift::Step(double Dt, double Now, double Scale)
{
	Next -= Dt;
	if (Next > 0) return;
	Next = Rnd(Every[0], Every[1]);
	Value = Rnd(Lo, Hi) * Scale;
	Param->SetTargetAtTime(Value, Now, Rnd(Tau[0], Tau[1]));
}

// ---------- Cricket ----------

FS47Ambience::FCricket::FCricket(const TSharedRef<FS47AudioContext>& InCtx, const TSharedPtr<FS47AudioNode>& Dest, const FVector& At)
	: Ctx(InCtx)
{
	Pulses = 3 + int32(FMath::FRand() * 2); Pace = Rnd(0.85, 1.15); Level = Rnd(0.5, 1);
	Osc = Ctx->CreateOscillator(); Osc->Frequency.SetValue(Rnd(4200, 5200));
	Env = Ctx->CreateGain(); Env->Gain.SetValue(0);
	Vol = Ctx->CreateGain(); Vol->Gain.SetValue(0);
	Pan = Ctx->CreatePanner();
	Pan->PanningModel = TEXT("equalpower"); Pan->DistanceModel = ES47DistanceModel::Inverse; Pan->RefDistance = 6; Pan->RolloffFactor = 1; Pan->MaxDistance = 80;
	const double A = FMath::FRand() * Pi * 2, D = Rnd(5, 22);
	Pos = FVector(At.X + FMath::Cos(A) * D, At.Y, At.Z + FMath::Sin(A) * D);
	Pan->SetPosition(Pos.X, Pos.Y, Pos.Z);
	Osc->Connect(Env); Env->Connect(Vol); Vol->Connect(Pan); Pan->Connect(Dest);
	Osc->Start();
	Next = Ctx->CurrentTime() + Rnd(0.2, 2);
	Vol->Gain.SetTargetAtTime(0.022 * Level, Ctx->CurrentTime(), Rnd(3, 8));
}

void FS47Ambience::FCricket::Schedule(double Rate)
{
	const double Now = Ctx->CurrentTime();
	FS47AudioParam& G = Env->Gain;
	if (Next < Now) Next = Now + 0.05;
	while (!bDying && Next < Now + 0.5)
	{
		for (int32 K = 0; K < Pulses; ++K)
		{
			const double At = Next + K * 0.034;
			G.SetValueAtTime(0, At); G.LinearRampToValueAtTime(1, At + 0.005); G.SetValueAtTime(1, At + 0.015); G.LinearRampToValueAtTime(0, At + 0.022);
		}
		// now and then a pause, as if it had heard something
		Next += FMath::FRand() < 0.04 ? Rnd(2, 6) : (1 / FMath::Max(0.15, Rate * Pace)) * Rnd(0.92, 1.08);
	}
}

void FS47Ambience::FCricket::Fade(double Secs)
{
	bDying = true;
	const double Now = Ctx->CurrentTime();
	Vol->Gain.SetTargetAtTime(0, Now, Secs / 3);
	TSharedPtr<FS47OscillatorNode> O = Osc;
	TSharedPtr<FS47PannerNode> P = Pan;
	TSharedRef<bool> Gone = bGone;
	Ctx->SetTimeout(Secs + 0.5, [O, P, Gone] { O->Stop(); P->Disconnect(); *Gone = true; });
}

// ---------- Ambience ----------

FS47Ambience::FS47Ambience(const TSharedRef<FS47AudioContext>& InCtx, const TSharedPtr<FS47AudioNode>& Dest, const TMap<FString, TSharedPtr<FS47AudioBuffer>>& InBuf,
	const TSharedPtr<FS47AudioBuffer>& InNoise, const TSharedPtr<FS47AudioBuffer>& InBrown)
	: Ctx(InCtx), Buf(&InBuf), Noise(InNoise), Brown(InBrown)
{
	T = { Rnd(15, 40), Rnd(20, 50), Rnd(60, 180), Rnd(150, 420), Rnd(240, 900), Rnd(120, 400), Rnd(10, 40), Rnd(60, 150), 0 };
	FS47AudioContext::FBatch Batch(*Ctx);
	FS47AudioContext& C = *Ctx;
	Out = C.CreateGain(); Out->Gain.SetValue(0);
	Lp = C.CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(900);
	Quiet = C.CreateGain(); Quiet->Gain.SetValue(1);
	Gate = C.CreateGain(); Gate->Gain.SetValue(1);
	// INDOOR-QUIET-20261120: past the wall's low-pass, the building the listener is in (S47IndoorAudio): its level and its own low-pass
	IndoorG = C.CreateGain(); IndoorG->Gain.SetValue(1);
	IndoorLp = C.CreateBiquadFilter(); IndoorLp->SetType(TEXT("lowpass")); IndoorLp->Frequency.SetValue(20000);
	Out->Connect(Quiet); Quiet->Connect(Lp); Lp->Connect(IndoorG); IndoorG->Connect(IndoorLp); IndoorLp->Connect(Gate); Gate->Connect(Dest);
	BirdBus = C.CreateGain(); BirdBus->Connect(Out);
	auto Glass = C.CreateBiquadFilter(); Glass->SetType(TEXT("lowpass")); Glass->Frequency.SetValue(3800);
	Win = C.CreateGain(); Win->Gain.SetValue(0);
	BirdBus->Connect(Win); Win->Connect(Glass); Glass->Connect(Gate);
	WindIn = C.CreateGain(); WindIn->Connect(Out);
	// WIND-REAL-20261127: the recorded and the made wind through the spells' bus (1: as before; StepSpell moves it)
	Breeze = C.CreateGain(); Breeze->Gain.SetValue(1); Breeze->Connect(WindIn);
	// PASS-CURVE-20261203: the crickets' bed and the single crickets through the insects' own gain (1: as before) into Out
	Insects = C.CreateGain(); Insects->Gain.SetValue(1); Insects->Connect(Out);
	BedIn = C.CreateGain(); BedIn->Connect(Insects);
	const double Now = C.CurrentTime();
	// the wind as recorded
	if (const TSharedPtr<FS47AudioBuffer>* W = Buf->Find(TEXT("wind")))
	{
		auto Src = C.CreateBufferSource(); Src->Buffer = *W; Src->bLoop = true;
		auto Gain = C.CreateGain(); Src->Connect(Gain); Gain->Connect(Breeze); Src->Start(Now, Rnd(0, (*W)->Duration()));
		FWindRec R; R.Src = Src; R.Gain = Gain; R.Level = MakeUnique<FDrift>(Gain->Gain, 0.14, 0.4, 8, 26, 3, 7); R.Rate = 1; R.RateNext = 0;
		WindRec = MoveTemp(R);
	}
	// a wind made of noise under it, its colour wandering
	auto N = C.CreateBufferSource(); N->Buffer = Brown; N->bLoop = true;
	auto Bp = C.CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Q.SetValue(0.7); Bp->Frequency.SetValue(420);
	auto Wg = C.CreateGain(); N->Connect(Bp); Bp->Connect(Wg); Wg->Connect(Breeze); N->Start(Now, Rnd(0, 2));
	Wind.Gain = Wg; Wind.Bp = Bp; Wind.Level = MakeUnique<FDrift>(Wg->Gain, 0.02, 0.16, 6, 20, 2.5, 6); Wind.Colour = MakeUnique<FDrift>(Bp->Frequency, 260, 720, 5, 16, 2, 5);
	// WEATHER-20261108: a strong wind's low roar and the sand's hiss in it, silent until the day has them (StepWeather)
	{
		auto Roar = C.CreateBufferSource(); Roar->Buffer = Brown; Roar->bLoop = true;
		auto RoarLp = C.CreateBiquadFilter(); RoarLp->SetType(TEXT("lowpass")); RoarLp->Frequency.SetValue(340);
		StormGain = C.CreateGain(); StormGain->Gain.SetValue(0);
		Roar->Connect(RoarLp); RoarLp->Connect(StormGain); StormGain->Connect(WindIn); Roar->Start(Now, Rnd(0, 2));
		if (Noise.IsValid())
		{
			auto Hiss = C.CreateBufferSource(); Hiss->Buffer = Noise; Hiss->bLoop = true;
			auto HissBp = C.CreateBiquadFilter(); HissBp->SetType(TEXT("bandpass")); HissBp->Q.SetValue(0.6); HissBp->Frequency.SetValue(2600);
			SandGain = C.CreateGain(); SandGain->Gain.SetValue(0);
			Hiss->Connect(HissBp); HissBp->Connect(SandGain); SandGain->Connect(WindIn); Hiss->Start(Now, Rnd(0, 1));
		}
		// M5 critic 3: the shelter bus, indoors and in the cab only, past the wall's low-pass (SetSpace opens it)
		Shelter = C.CreateGain(); Shelter->Gain.SetValue(0); Shelter->Connect(Gate);
		auto Hall = C.CreateBufferSource(); Hall->Buffer = Brown; Hall->bLoop = true;
		auto HallLp = C.CreateBiquadFilter(); HallLp->SetType(TEXT("lowpass")); HallLp->Frequency.SetValue(170);
		ShelterRoar = C.CreateGain(); ShelterRoar->Gain.SetValue(0);
		// INDOOR-QUIET-20261120: the storm's wind on the building (roar and rush, not the rattles and drops) under the building's own level
		ShelterWind = C.CreateGain(); ShelterWind->Gain.SetValue(1); ShelterWind->Connect(Shelter);
		Hall->Connect(HallLp); HallLp->Connect(ShelterRoar); ShelterRoar->Connect(ShelterWind); Hall->Start(Now, Rnd(0, 2));
		if (Noise.IsValid())
		{
			auto Body = C.CreateBufferSource(); Body->Buffer = Noise; Body->bLoop = true;
			auto BodyBp = C.CreateBiquadFilter(); BodyBp->SetType(TEXT("bandpass")); BodyBp->Q.SetValue(0.8); BodyBp->Frequency.SetValue(850);
			ShelterRush = C.CreateGain(); ShelterRush->Gain.SetValue(0);
			Body->Connect(BodyBp); BodyBp->Connect(ShelterRush); ShelterRush->Connect(ShelterWind); Body->Start(Now, Rnd(0, 1));
		}
	}
	// the crickets as recorded: faint, under the single ones
	if (const TSharedPtr<FS47AudioBuffer>* Cr = Buf->Find(TEXT("crickets")))
	{
		auto Src = C.CreateBufferSource(); Src->Buffer = *Cr; Src->bLoop = true;
		auto Gain = C.CreateGain(); Src->Connect(Gain); Gain->Connect(BedIn); Src->Start(Now, Rnd(0, (*Cr)->Duration()));
		FBugRec R; R.Src = Src; R.Gain = Gain; R.Level = MakeUnique<FDrift>(Gain->Gain, 0.02, 0.07, 10, 30, 3, 8);
		BugRec = MoveTemp(R);
	}
}

void FS47Ambience::Hush(double Secs, double Level, double Tau, double BackTau)
{
	FS47AudioContext::FBatch Batch(*Ctx);
	FS47AudioParam& G = Quiet->Gain;
	const double Now = Ctx->CurrentTime();
	// N1110 (pace): a call that lets go (no time, full level: the scenes' own release) ends the held hush; any other only extends it
	if (Secs <= 0 && Level >= 1) { HushUntil = 0; HushLevel = 1; }
	else
	{
		double S = Secs, L = Level;
		MergeHush(HushUntil - Now, HushLevel, Secs, Level, S, L);
		HushUntil = Now + S; HushLevel = L; Secs = S; Level = L;
	}
	G.CancelScheduledValues(Now); G.SetTargetAtTime(Level, Now, Tau); G.SetTargetAtTime(1, Now + Secs, BackTau);
	if (OnHush) OnHush(Secs, Level, Tau, BackTau); // SOUND-SPACE-20261202: the indoor safety bed with it
}

void FS47Ambience::SetInsects(double Level, double Tau)
{
	if (!Insects.IsValid() || !FMath::IsFinite(Level)) return;
	FS47AudioContext::FBatch Batch(*Ctx);
	FS47AudioParam& G = Insects->Gain;
	const double Now = Ctx->CurrentTime();
	Level = FMath::Clamp(Level, 0.0, 1.0);
	G.CancelScheduledValues(Now);
	if (Tau <= 0) G.SetValueAtTime(Level, Now);
	else { G.SetValueAtTime(G.Value(), Now); G.SetTargetAtTime(Level, Now, Tau); }
}

double FS47Ambience::InsectLevel() const
{
	return Insects.IsValid() ? double(Insects->Gain.Value()) : 1.0;
}

void FS47Ambience::MergeHush(double Remaining, double HeldLevel, double Secs, double Level, double& OutSecs, double& OutLevel)
{
	if (Remaining <= 0) { OutSecs = Secs; OutLevel = Level; return; }
	OutSecs = FMath::Max(Remaining, Secs); OutLevel = FMath::Min(HeldLevel, Level);
}

void FS47Ambience::Breath(double Secs)
{
	FS47AudioContext::FBatch Batch(*Ctx);
	const double Now = Ctx->CurrentTime();
	for (const TSharedPtr<FCricket>& C : Crickets) if (!C->bDying) C->Fade(0.4);
	const TPair<FS47GainNode*, double> Gates[2] = { { WindIn.Get(), 0.3 }, { BedIn.Get(), 0.6 } };
	for (const TPair<FS47GainNode*, double>& G : Gates)
	{
		G.Key->Gain.CancelScheduledValues(Now); G.Key->Gain.SetValueAtTime(0, Now);
		G.Key->Gain.SetValueAtTime(0, Now + Secs * G.Value); G.Key->Gain.LinearRampToValueAtTime(1, Now + Secs);
	}
	// when each single cricket starts again: the first after a long beat, the others closer
	const int32 N = FMath::Max(2, int32(FMath::RoundHalfFromZero(FMath::Clamp(1 - Thin, 0.4, 1.0) * 4)));
	FHeld H;
	for (int32 I = 0; I < N; ++I) H.Cues.Add(Secs * (0.15 + 0.68 * FMath::Pow(double(I) / FMath::Max(1, N - 1), 0.85)) + Rnd(-1.2, 1.2));
	H.Len = Secs;
	Held = MoveTemp(H);
	// nothing far off comes in it either
	for (double* K : { &T.Life, &T.Poorwill, &T.Coyote, &T.Truck, &T.Gust }) *K = FMath::Max(*K, Secs + Rnd(5, 25));
}

void FS47Ambience::Still()
{
	FS47AudioContext::FBatch Batch(*Ctx);
	FS47AudioParam& G = Gate->Gain;
	const double Now = Ctx->CurrentTime();
	G.CancelScheduledValues(Now); G.SetValueAtTime(G.Value(), Now); G.SetTargetAtTime(0, Now, 0.015);
	bStilled = true;
}

void FS47Ambience::Back(double Bird)
{
	FS47AudioContext::FBatch Batch(*Ctx);
	FS47AudioParam& G = Gate->Gain;
	const double Now = Ctx->CurrentTime();
	G.CancelScheduledValues(Now); G.SetValueAtTime(G.Value(), Now); G.SetTargetAtTime(1, Now, 1.4);
	bStilled = false;
	T.Birds = Bird;
	for (double* K : { &T.Life, &T.Poorwill, &T.Coyote, &T.Truck, &T.Gust }) *K = FMath::Max(*K, Rnd(20, 50));
}

TOptional<FS47Ambience::FBreathing> FS47Ambience::Breathing() const
{
	if (!Held) return {};
	FBreathing B; B.T = Held->T; B.Len = Held->Len; B.Back = Held->N; B.Of = Held->Cues.Num();
	return B;
}

bool FS47Ambience::SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	auto Check = [&](bool bPass, const TCHAR* Why)
	{
		Lines.Add(FString::Printf(TEXT("%s ambience %s"), bPass ? TEXT("OK") : TEXT("FAIL"), Why));
		bAll &= bPass;
	};
	const FTimeOfDay Afternoon = TimeOfDay((17 + 20.0 / 60) * 3600);
	Check(Afternoon.Temp > 6.3 && Afternoon.Night == 0, TEXT("17:20 is a warm afternoon without nocturnal insects"));
	const FTimeOfDay Dusk = TimeOfDay(18.5 * 3600);
	Check(Dusk.Night > 0 && Dusk.Night < 1, TEXT("insects fade in during dusk instead of waiting for 21:00"));
	Check(TimeOfDay(19 * 3600).Night == 1, TEXT("night ambience is available after dusk"));
	// M5 critic 3: a storm heard indoors and in the cab through the shelter bus, not only at about -28 dB through the wall
	Check(ShelterStorm(1, false) > 0.05 * (0.22 + 0.06) * 4 && ShelterStorm(1, true) > ShelterStorm(1, false) && ShelterStorm(0, true) == 0 && ShelterStorm(1, false) < 0.22 + 0.06,
		TEXT("a storm is heard indoors and in the cab (its own roar, the rush against the body), quieter than out in the open, nothing on a still day"));
	const FTimeOfDay Before = TimeOfDay(21 * 3600 - .01), After = TimeOfDay(21 * 3600 + .01);
	Check(FMath::Abs(Before.Temp - After.Temp) < .001 && Before.Night == After.Night,
		TEXT("temperature and nocturnal envelope stay continuous across 21:00"));
	bool bNightUnchanged = true;
	for (double Hour = 21; Hour <= 29.5; Hour += .25)
	{
		const FTimeOfDay P = TimeOfDay(Hour * 3600);
		const double ExpectedDawn = Hour < 24 ? 0 : FMath::Clamp((Hour - 24 - 4.9) / .6, 0.0, 1.0);
		bNightUnchanged &= FMath::IsNearlyEqual(P.Temp, 16 - 1.2 * (Hour - 21), 1e-9) &&
			FMath::IsNearlyEqual(P.Dawn, ExpectedDawn, 1e-9) && FMath::IsNearlyEqual(P.Night, 1 - ExpectedDawn, 1e-9);
	}
	Check(bNightUnchanged, TEXT("established full-night cooling and dawn envelope are preserved"));
	const FTimeOfDay Yesterday = TimeOfDay(-2 * 3600), Today = TimeOfDay(22 * 3600), Tomorrow = TimeOfDay(46 * 3600);
	Check(Yesterday.Temp == Today.Temp && Today.Temp == Tomorrow.Temp && Yesterday.Night == Today.Night && Today.Night == Tomorrow.Night,
		TEXT("negative and next-day restored clocks use the same daily phase"));
	Check(FMath::IsNearlyZero(TimeOfDay(5.5 * 3600).Night, 1e-9) && TimeOfDay(12 * 3600).Night == 0,
		TEXT("the nocturnal envelope is silent after dawn and at noon"));
	{
		// N1110 (pace): a short hush never cuts a long one short, and never lifts its level
		double S = 0, L = 0;
		MergeHush(100, 0.02, 10, 0.08, S, L);
		const bool bLong = S == 100 && L == 0.02;
		MergeHush(5, 0.3, 20, 0.08, S, L);
		const bool bExtend = S == 20 && L == 0.08;
		MergeHush(0, 0.02, 10, 0.5, S, L);
		Check(bLong && bExtend && S == 10 && L == 0.5, TEXT("a new hush only extends the held one: the later end, the lower level; none held, it is its own"));
	}
	{
		// WIND-REAL-20261127 (Tom 27 Nov): the still night's wind well under the old steady bed, lulls all but silent, the gusts back up
		// at the old level; a windy day keeps its wind and has no lulls
		auto Db = [](double G) { return 20 * FMath::LogX(10.0, FMath::Max(G, 1e-9)); };
		const double Lull = WindSpellLevel(EWindSpell::Lull, 0), Calm = WindSpellLevel(EWindSpell::Breeze, 0), Crest = WindSpellLevel(EWindSpell::Gust, 0);
		Check(Db(Calm) <= -6 && Db(Calm) >= -9.5 && Db(Lull) <= -24 && Crest >= 1 && Crest <= 1.2,
			TEXT("a still night's breeze is 6 to 9.5 dB under the old steady wind, a lull 24 dB or more, a gust's crest back at the old level"));
		bool bRising = true;
		for (int32 I = 0; I < 10; ++I)
		{
			const double S = I * 0.1, S1 = (I + 1) * 0.1;
			bRising &= WindSpellLevel(EWindSpell::Lull, S1) > WindSpellLevel(EWindSpell::Lull, S) && WindSpellLevel(EWindSpell::Breeze, S1) > WindSpellLevel(EWindSpell::Breeze, S)
				&& LullChance(S1) < LullChance(S) && WindSpellLevel(EWindSpell::Gust, S) > WindSpellLevel(EWindSpell::Breeze, S);
		}
		Check(bRising && LullChance(0) > 0.4 && LullChance(0.6) < 0.05 && LullChance(1) == 0 && WindSpellLevel(EWindSpell::Breeze, 1) >= 1,
			TEXT("the wind rises with the day's storm: the lulls and the breeze come up, lulls grow rare and are gone in a strong wind, its breeze at the old level or more"));
	}
	return bAll;
}

void FS47Ambience::SetSpace(const FString& InSpace)
{
	FS47AudioContext::FBatch Batch(*Ctx);
	Space = InSpace;
	const double Now = Ctx->CurrentTime();
	// indoors the desert is barely there (Tom, 16 October): about -26 dB and only what comes
	// through a wall, the low part of the wind; the crickets are gone. The cab and the photo
	// lab are closed too.
	double Level = 1, Cut = 9000;
	Through(Space, Shut, Level, Cut);
	Out->Gain.SetTargetAtTime(Level, Now, 0.8);
	Lp->Frequency.SetTargetAtTime(Cut, Now, 0.5);
	// the weather's own sounds in here (M5 critic 3): the shelter bus opens indoors and in the cab
	// (EASTWING-SOUND-20261120: and in the east wing by how far its doors are shut)
	if (Shelter.IsValid()) Shelter->Gain.SetTargetAtTime(ShelterWant(), Now, 0.8);
}

bool FS47Ambience::FarLifeIn(const FString& InSpace)
{
	// driving ("lab" before SOUND-SPACE-20261202, "cab" with s47.audio.CabSpace): the engine covers the far-off things
	return InSpace != TEXT("lab") && InSpace != TEXT("cab");
}

void FS47Ambience::Through(const FString& InSpace, double InShut, double& Level, double& Cut)
{
	Level = InSpace == TEXT("yard") ? 1 : InSpace == TEXT("room") ? 0.05 : 0.04;
	Cut = InSpace == TEXT("yard") ? 9000 : InSpace == TEXT("room") ? 420 : 380;
	// SOUND-SPACE-20261202 (s47.audio.CabSpace): the truck's cab is not a building: the desert comes through the doors and the glass,
	// dull (about -14 dB, under 1 kHz), where the photo lab's space had it all but gone. (Main names the space "cab" only with the cvar.)
	if (InSpace == TEXT("cab")) { Level = 0.2; Cut = 1000; }
	if (InSpace != TEXT("yard")) return;
	// EASTWING-SOUND-20261120: in a building out in the yard, from the open air (0) to SARO's room behind its walls (1); the level
	// and the cut-off both fall by ratio, so half shut is heard as half way (-13 dB, 1.9 kHz)
	const double K = FMath::Clamp(FMath::IsFinite(InShut) ? InShut : 0.0, 0.0, 1.0);
	Level = FMath::Pow(0.05, K); Cut = 9000 * FMath::Pow(420.0 / 9000.0, K);
}

void FS47Ambience::SetEnclosure(double InShut, double Tau)
{
	InShut = FMath::Clamp(FMath::IsFinite(InShut) ? InShut : 0.0, 0.0, 1.0);
	if (FMath::Abs(InShut - Shut) < 0.01 && !(InShut != Shut && (InShut == 0 || InShut == 1))) return; // only a change worth hearing
	Shut = InShut;
	if (Space != TEXT("yard")) return; // indoors and in the cab the space's own values hold; back in the yard SetSpace reads Shut
	FS47AudioContext::FBatch Batch(*Ctx);
	const double Now = Ctx->CurrentTime();
	double Level = 1, Cut = 9000;
	Through(Space, Shut, Level, Cut);
	Out->Gain.SetTargetAtTime(Level, Now, Tau);
	Lp->Frequency.SetTargetAtTime(Cut, Now, Tau);
	if (Shelter.IsValid()) Shelter->Gain.SetTargetAtTime(ShelterWant(), Now, Tau);
}

double FS47Ambience::ShelterStorm(double Storm, bool bCab)
{
	const double S = FMath::Clamp(FMath::IsFinite(Storm) ? Storm : 0.0, 0.0, 1.0);
	return 0.09 * S * S + 0.025 * S + (bCab ? 0.05 : 0.012) * S;
}

void FS47Ambience::Update(double Dt, const FVector& At, double Clock)
{
	FS47AudioContext::FBatch Batch(*Ctx);
	const double Now = Ctx->CurrentTime();
	LastAt = At;
	const double Wk = Space == TEXT("room") ? FMath::Clamp(Window, 0.0, 1.0) : 0;
	if (Wk != WinK)
	{
		// (in through the door at dawn: the first of them soon)
		if (Wk > 0 && WinK <= 0) T.Birds = FMath::Min(T.Birds, Rnd(2, 6));
		WinK = Wk; Win->Gain.SetTargetAtTime(WinLevel() * Wk, Now, 0.6);
	}
	const FTimeOfDay Day = TimeOfDay(Clock);
	const double Hour = Day.Hour, Temp = Day.Temp, Dawn = Day.Dawn;
	// ---------- how much is going on ----------
	if ((T.Mood -= Dt) <= 0)
	{
		T.Mood = Rnd(60, 180);
		// now and then the night goes quiet (not in Freeform: there a silence is a warning, FS47Soundscape)
		Mood = bQuietSpells && FMath::FRand() < 0.15 ? 0.08 : Rnd(0.35, 1);
	}
	const double M = Mood;
	// ---------- wind ----------
	if (WindRec)
	{
		WindRec->Level->Step(Dt, Now, 0.4 + 0.6 * M);
		if ((WindRec->RateNext -= Dt) <= 0)
		{
			WindRec->RateNext = Rnd(10, 30);
			WindRec->Rate = Rnd(0.88, 1.06);
			WindRec->Src->PlaybackRate.SetTargetAtTime(WindRec->Rate, Now, 6);
		}
	}
	Wind.Level->Step(Dt, Now, 0.3 + 0.7 * M);
	Wind.Colour->Step(Dt, Now);
	// (a windy day gusts far more often: S47Weather::Live)
	StepWeather(Dt, Now);
	StepSpell(Dt, Now); // WIND-REAL-20261127: lulls, breeze and gusts (holds T.Gust off in a lull)
	// (WIND-REAL-20261127: a still night's gusts come less often, so it is mostly calm between them)
	if ((T.Gust -= Dt) <= 0) { T.Gust = (bWindReal ? Rnd(25, 80) : Rnd(14, 55)) / (0.4 + M) / (1 + 4 * StormWant); Gust(); }
	// ---------- crickets: fewer and slower as it cools, gone by dawn; and under a strong wind ----------
	const double Active = FMath::Clamp((Temp - 6.3) / 5, 0.0, 1.0) * Day.Night * (1 - FMath::Clamp(Thin, 0.0, 1.0)) * (1 - 0.85 * StormWant);
	const double Rate = FMath::Max(0.2, (Temp - 4) / 7.5);
	if (BugRec) BugRec->Level->Step(Dt, Now, Active * (0.5 + 0.5 * M));
	if (Held)
	{
		// the breath: one cricket at each cue, close by; the night's own count takes over at the end
		Held->T += Dt;
		while (Held->N < Held->Cues.Num() && Held->T >= Held->Cues[Held->N])
		{
			TSharedPtr<FCricket> C = MakeShared<FCricket>(Ctx, Insects, At);
			C->Vol->Gain.CancelScheduledValues(Now); C->Vol->Gain.SetTargetAtTime(0.022 * C->Level, Now, 0.6);
			Crickets.Add(C); Held->N++;
		}
		if (Held->T >= Held->Len) { Held.Reset(); T.Bugs = Rnd(6, 12); }
	}
	else if ((T.Bugs -= Dt) <= 0)
	{
		T.Bugs = Rnd(4, 12);
		const int32 Want = int32(FMath::RoundHalfFromZero(Active * (1 + 4 * M)));
		TArray<TSharedPtr<FCricket>> Live = Crickets.FilterByPredicate([](const TSharedPtr<FCricket>& C) { return !C->bDying; });
		for (const TSharedPtr<FCricket>& C : Live) if (FVector::Dist(C->Pos, At) > 32) C->Fade(4);  // left behind
		TArray<TSharedPtr<FCricket>> Near = Live.FilterByPredicate([&At](const TSharedPtr<FCricket>& C) { return FVector::Dist(C->Pos, At) <= 32; });
		if (Near.Num() < Want) Crickets.Add(MakeShared<FCricket>(Ctx, Insects, At));
		else if (Near.Num() > Want && Near.Num()) Pick(Near)->Fade(Rnd(4, 12));
		Crickets.RemoveAll([](const TSharedPtr<FCricket>& C) { return *C->bGone; });
	}
	for (const TSharedPtr<FCricket>& C : Crickets) C->Schedule(Rate);
	// ---------- far off ----------
	if (!FarLifeIn(Space) || bStilled) return;                       // the engine covers it; held still, nothing
	const double Busy = (0.3 + M) * (1 - 0.7 * FMath::Clamp(Thin, 0.0, 1.0)) * (1 - 0.6 * StormWant);
	if ((T.Life -= Dt) <= 0)
	{
		T.Life = Rnd(25, 70) / Busy;
		const double R = FMath::FRand();
		const FString Name = R < 0.35 ? TEXT("owl") : R < 0.6 ? Pick(TArray<FString>{ TEXT("dog0"), TEXT("dog1") }) : TEXT("gust");
		const double FarGain = Name == TEXT("gust") ? 0.3 : Name == TEXT("owl") ? 0.26 : 0.18, FarRate = Name == TEXT("owl") ? Rnd(0.9, 1.05) : Rnd(0.95, 1.05);
		if (Name != TEXT("owl") || Day.Night >= 0.4)
		{
			// Freeform: an owl where there are trees and barns, a dog where somebody keeps one; the wind anywhere.
			const FString Kind = Name == TEXT("owl") ? TEXT("owl") : Name == TEXT("gust") ? TEXT("gust") : TEXT("dog");
			FVector Where;
			if (!PlaceFor || Kind == TEXT("gust")) Far(Name, At, FarGain, FarRate);
			else if (PlaceFor(Kind, At, Where)) { PlayAt(Name, At, Where, FarGain * 2.2, FarRate, 60); FarCounts.FindOrAdd(Kind)++; }
		}
	}
	if ((T.Poorwill -= Dt) <= 0)
	{
		// they call most in the grey before dawn
		const double Keen = Hour >= 3.5 && Hour < 5.3 ? 1 : 0.35;
		T.Poorwill = Rnd(90, 260) / (Keen * Busy);
		if (Temp > 5 && Day.Night > 0.1) Poorwill(At);
	}
	if ((T.Coyote -= Dt) <= 0)
	{
		T.Coyote = Rnd(240, 600) / Busy;
		FVector Where;
		if (M > 0.2 && !PlaceFor) Coyotes(At);
		else if (M > 0.2 && PlaceFor(TEXT("coyote"), At, Where)) CoyotesFrom(At, Where);
	}
	if ((T.Train -= Dt) <= 0)
	{
		T.Train = Rnd(700, 1500);
		FVector Where;
		if (!PlaceFor) Train(At);
		else if (PlaceFor(TEXT("train"), At, Where)) TrainAt(At, Where);
	}
	if ((T.Truck -= Dt) <= 0) { T.Truck = Rnd(200, 520) / Busy; Truck(); }
	if (Dawn > 0 && (T.Birds -= Dt) <= 0)
	{
		// (through the diner's glass the dawn is more of them: it is all there is to hear of outside)
		T.Birds = Rnd(12, 40) / (0.3 + Dawn) / (1 + 4 * Wk);
		Birds++;
		if (FMath::FRand() < 0.55) Meadowlark(At); else Lark(At);
	}
}

// ---------- helpers ----------

TSharedRef<FS47GainNode> FS47Ambience::Distant(const FVector& At, double D, double Gain, double Cut, TOptional<double> Bearing, TSharedPtr<FS47AudioNode> Dest)
{
	// A panner some way off in a random direction (or a given bearing), heard at about `gain`.
	FS47AudioContext& C = *Ctx;
	const double A = Bearing ? *Bearing : FMath::FRand() * Pi * 2;
	auto P = C.CreatePanner();
	P->PanningModel = TEXT("equalpower"); P->DistanceModel = ES47DistanceModel::Inverse; P->RefDistance = D; P->RolloffFactor = 1; P->MaxDistance = D * 4;
	const double X = At.X + FMath::Cos(A) * D, Y = At.Y + 2, Z = At.Z + FMath::Sin(A) * D;
	P->SetPosition(X, Y, Z);
	auto L = C.CreateBiquadFilter(); L->SetType(TEXT("lowpass")); L->Frequency.SetValue(Cut);
	auto G = C.CreateGain(); G->Gain.SetValue(Gain);
	G->Connect(L); L->Connect(P); P->Connect(Dest.IsValid() ? Dest : TSharedPtr<FS47AudioNode>(Out));
	Ctx->SetTimeout(40, [P] { P->Disconnect(); });
	return G;
}

TSharedRef<FS47GainNode> FS47Ambience::Echo(const TSharedPtr<FS47AudioNode>& Into, double Delay, double FbGain)
{
	// A short echo off the mesas, for things a long way away.
	FS47AudioContext& C = *Ctx;
	auto D = C.CreateDelay(1); D->DelayTime.SetValue(Delay);
	auto F = C.CreateGain(); F->Gain.SetValue(FbGain);
	auto L = C.CreateBiquadFilter(); L->SetType(TEXT("lowpass")); L->Frequency.SetValue(900);
	auto Inp = C.CreateGain();
	Inp->Connect(Into); Inp->Connect(D); D->Connect(L); L->Connect(F); F->Connect(D); L->Connect(Into);
	Ctx->SetTimeout(30, [Inp, D] { Inp->Disconnect(); D->Disconnect(); });
	return Inp;
}

void FS47Ambience::Far(const FString& Name, const FVector& At, double Gain, double Rate)
{
	const TSharedPtr<FS47AudioBuffer>* B = Buf->Find(Name);
	// DOG-REAL-20261123: the far dog is a real recording (s47.audio.DogReal 0: the old dog0 and dog1)
	TSharedPtr<FS47AudioBuffer> Real; if (Name.Len() == 4 && Name.StartsWith(TEXT("dog"))) { Real = S47DogReal::For(*Buf, Name); if (Real.IsValid()) B = &Real; }
	if (!B || !B->IsValid()) return;
	FS47AudioContext::FBatch Batch(*Ctx);
	const double D = Rnd(30, 60);
	auto G = Distant(At, D, Gain, 2600 - D * 20);
	auto Src = Ctx->CreateBufferSource(); Src->Buffer = *B; Src->PlaybackRate.SetValue(Rate);
	Src->Connect(G); Src->Start();
}

void FS47Ambience::Note(const TSharedPtr<FS47AudioNode>& Dest, double At, double Len, double F0, double F1, double Peak, double Harm)
{
	// A whistled note: a sine (and a little of its octave) gliding from f0 to f1.
	FS47AudioContext& C = *Ctx;
	auto O = C.CreateOscillator(); O->Frequency.SetValueAtTime(F0, At); O->Frequency.ExponentialRampToValueAtTime(F1, At + Len);
	auto O2 = C.CreateOscillator(); O2->Frequency.SetValueAtTime(F0 * 2, At); O2->Frequency.ExponentialRampToValueAtTime(F1 * 2, At + Len);
	auto H = C.CreateGain(); H->Gain.SetValue(Harm);
	auto G = C.CreateGain(); G->Gain.SetValueAtTime(0, At); G->Gain.LinearRampToValueAtTime(Peak, At + FMath::Min(0.03, Len * 0.3));
	G->Gain.SetValueAtTime(Peak, At + Len * 0.7); G->Gain.LinearRampToValueAtTime(0, At + Len);
	O->Connect(G); O2->Connect(H); H->Connect(G); G->Connect(Dest);
	O->Start(At); O2->Start(At); O->Stop(At + Len + 0.02); O2->Stop(At + Len + 0.02);
}

// ---------- the wind gusts ----------

void FS47Ambience::StepWeather(double Dt, double Now)
{
	// WEATHER-20261108: what the day's weather is doing (S47Weather::Live; nothing outside a live Freeform game)
	const S47Weather::FLive& L = S47Weather::Live();
	const double Storm = L.bOn ? FMath::Clamp(L.Wind, 0.0, 1.0) : 0.0, Sand = L.bOn ? FMath::Clamp(L.Dust, 0.0, 1.0) : 0.0;
	const double Rain = L.bOn ? FMath::Clamp(L.Rain, 0.0, 1.0) : 0.0;
	if (FMath::Abs(Storm - StormWant) > 0.01 || (Storm == 0 && StormWant != 0) || ShelterSpace != Space)
	{
		StormWant = Storm; ShelterSpace = Space;
		if (StormGain.IsValid()) StormGain->Gain.SetTargetAtTime(0.22 * Storm * Storm + 0.06 * Storm, Now, 1.5);
		// indoors: the building's roar; in the cab (and the lab) the rush against the body as well (ShelterStorm's parts)
		const bool bCab = Space != TEXT("yard") && Space != TEXT("room");
		if (ShelterRoar.IsValid()) ShelterRoar->Gain.SetTargetAtTime(0.09 * Storm * Storm + 0.025 * Storm, Now, 1.5);
		if (ShelterRush.IsValid()) ShelterRush->Gain.SetTargetAtTime((bCab ? 0.05 : 0.012) * Storm, Now, 1.5);
	}
	// indoors a pane rattles in the gusts, and the sand ticks on the glass
	const bool bIn = UnderRoof(); // (INDOOR-QUIET-20261120: and in any building the listener is in)
	if (bIn && Storm > 0.3 && (RattleIn -= Dt) <= 0) { RattleIn = Rnd(4, 14) / Storm; Rattle(Now, Storm); }
	if (bIn && Sand > 0.25 && (GrainIn -= Dt) <= 0) { GrainIn = Rnd(0.03, 0.3) / (0.3 + Sand); Grain(Now, Sand); }
	if (FMath::Abs(Sand - SandWant) > 0.01 || (Sand == 0 && SandWant != 0))
	{
		SandWant = Sand;
		if (SandGain.IsValid()) SandGain->Gain.SetTargetAtTime(0.035 * Sand, Now, 1.5);
	}
	// a shower: a drop here and there, then a few more, never a downpour (most of it dries before it gets down); indoors on the roof
	if (Rain > 0.02 && (DropIn -= Dt) <= 0)
	{
		DropIn = Rnd(0.08, 0.6) / (0.25 + Rain) / (bIn ? 1.6 : 1.0);
		Drop(Now);
	}
}

void FS47Ambience::Rattle(double Now, double K)
{
	// a loose pane or the cab's door in a gust: a few quick knocks of glass in its frame, dying away
	if (!Noise.IsValid() || !Shelter.IsValid()) return;
	FS47AudioContext& C = *Ctx;
	// FREE-SFX-20261117: a wooden window rattling in the wind, recorded (Freesound 583058, CC0: Raw/night/rattle<n>), at the made one's level
	if (const TSharedPtr<FS47AudioBuffer> Rec = NightClip(TEXT("rattle")))
	{
		auto Src = C.CreateBufferSource(); Src->Buffer = Rec; Src->PlaybackRate.SetValue(Rnd(0.94, 1.06));
		auto G = C.CreateGain(); G->Gain.SetValue(0.017 * K * Rnd(0.7, 1.0));
		auto P = C.CreateStereoPanner(); P->Pan.SetValue(Rnd(-0.7, 0.7));
		Src->Connect(G); G->Connect(P); P->Connect(Shelter); Src->Start(Now + 0.02);
		Ctx->SetTimeout(Rec->Duration() + 0.5, [P] { P->Disconnect(); });
		++Rattles;
		return;
	}
	const int32 N = FMath::RoundToInt(Rnd(4, 9));
	const double Freq = Rnd(900, 1500), Pan = Rnd(-0.7, 0.7);
	double At = Now + 0.02;
	for (int32 I = 0; I < N; ++I)
	{
		auto Src = C.CreateBufferSource(); Src->Buffer = Noise;
		auto Bp = C.CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Q.SetValue(5); Bp->Frequency.SetValue(Freq * Rnd(0.92, 1.08));
		auto G = C.CreateGain(); G->Gain.SetValue(0);
		auto P = C.CreateStereoPanner(); P->Pan.SetValue(Pan);
		Src->Connect(Bp); Bp->Connect(G); G->Connect(P); P->Connect(Shelter);
		const double Peak = 0.07 * K * (1.0 - 0.75 * I / FMath::Max(1, N - 1)) * Rnd(0.7, 1.0);
		G->Gain.SetValueAtTime(0, At); G->Gain.LinearRampToValueAtTime(Peak, At + 0.002); G->Gain.SetTargetAtTime(0, At + 0.004, 0.01);
		Src->Start(At, Rnd(0, 0.5)); Src->Stop(At + 0.06);
		At += Rnd(0.025, 0.05);
	}
	++Rattles;
}

void FS47Ambience::Grain(double Now, double K)
{
	// a grain of sand on the window or the windscreen: the faintest high tick
	if (!Noise.IsValid() || !Shelter.IsValid()) return;
	FS47AudioContext& C = *Ctx;
	auto Src = C.CreateBufferSource(); Src->Buffer = Noise;
	auto Bp = C.CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Q.SetValue(3); Bp->Frequency.SetValue(Rnd(3000, 5200));
	auto G = C.CreateGain(); G->Gain.SetValue(0);
	auto P = C.CreateStereoPanner(); P->Pan.SetValue(Rnd(-0.8, 0.8));
	Src->Connect(Bp); Bp->Connect(G); G->Connect(P); P->Connect(Shelter);
	const double Peak = Rnd(0.012, 0.035) * K;
	G->Gain.SetValueAtTime(0, Now); G->Gain.LinearRampToValueAtTime(Peak, Now + 0.001); G->Gain.SetTargetAtTime(0, Now + 0.002, 0.006);
	Src->Start(Now, Rnd(0, 0.5)); Src->Stop(Now + 0.04);
	++Grains;
}

void FS47Ambience::Drop(double Now)
{
	// a big single drop on the dry ground or a leaf: a short tick of noise, high and bright, somewhere about the listener
	if (!Noise.IsValid()) return;
	FS47AudioContext& C = *Ctx;
	auto Src = C.CreateBufferSource(); Src->Buffer = Noise;
	auto Bp = C.CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Q.SetValue(2.5); Bp->Frequency.SetValue(Rnd(1800, 5200));
	auto G = C.CreateGain(); G->Gain.SetValue(0);
	auto Pan = C.CreatePanner(); Pan->PanningModel = TEXT("equalpower"); Pan->DistanceModel = ES47DistanceModel::Inverse; Pan->RefDistance = 2; Pan->RolloffFactor = 1; Pan->MaxDistance = 30;
	const double A = FMath::FRand() * Pi * 2, D = Rnd(0.5, 6);
	Pan->SetPosition(LastAt.X + FMath::Cos(A) * D, LastAt.Y - 1.2, LastAt.Z + FMath::Sin(A) * D);
	// indoors on the roof over the listener, duller, past the wall's low-pass (the shelter bus); out in the open on the ground
	const bool bRoof = UnderRoof() && Shelter.IsValid();
	if (bRoof) { Bp->Frequency.SetValue(Rnd(700, 1900)); Pan->SetPosition(LastAt.X + FMath::Cos(A) * D, LastAt.Y + 3, LastAt.Z + FMath::Sin(A) * D); }
	Src->Connect(Bp); Bp->Connect(G); G->Connect(Pan); Pan->Connect(bRoof ? Shelter : Out);
	const double Peak = bRoof ? Rnd(0.04, 0.1) : Rnd(0.05, 0.14);
	G->Gain.SetValueAtTime(0, Now); G->Gain.LinearRampToValueAtTime(Peak, Now + 0.003); G->Gain.SetTargetAtTime(0, Now + 0.006, 0.012);
	Src->Start(Now, Rnd(0, 0.5)); Src->Stop(Now + 0.09);
	++Drops;
}

double FS47Ambience::WindSpellLevel(EWindSpell InSpell, double Storm)
{
	const double S = FMath::Clamp(FMath::IsFinite(Storm) ? Storm : 0.0, 0.0, 1.0);
	// a still night: a lull about -29 dB under the old steady wind (all but gone; the crickets and the far-off carry), the breeze
	// about -8 dB, a gust's crest back at the old level; a strong wind lifts the lull and the breeze to it (windy days stay windy)
	switch (InSpell)
	{
	case EWindSpell::Lull: return 0.035 + (0.75 - 0.035) * S;
	case EWindSpell::Gust: return 1.0 + 0.15 * S;
	default: return 0.4 + 0.6 * S;
	}
}

double FS47Ambience::LullChance(double Storm)
{
	const double S = FMath::Clamp(FMath::IsFinite(Storm) ? Storm : 0.0, 0.0, 1.0);
	return 0.55 * (1 - S) * (1 - S) * (1 - S);
}

double FS47Ambience::WindBreeze() const
{
	return Breeze.IsValid() ? Breeze->Gain.Value() : 1.0;
}

void FS47Ambience::SetSpell(EWindSpell InSpell, double Now, double Tau)
{
	Spell = InSpell; SpellStorm = StormWant;
	FS47AudioParam& G = Breeze->Gain;
	G.CancelScheduledValues(Now); G.SetValueAtTime(G.Value(), Now); G.SetTargetAtTime(WindSpellLevel(InSpell, StormWant), Now, Tau);
}

void FS47Ambience::StepSpell(double Dt, double Now)
{
	if (!Breeze.IsValid()) return;
	const bool bOn = S47AmbienceLocal::CvWindReal.GetValueOnGameThread() != 0;
	if (bOn != bWindReal)
	{
		bWindReal = bOn;
		if (!bOn)
		{
			// back to the old steady wind: the bus at 1, the spells left alone
			Spell = EWindSpell::Breeze;
			FS47AudioParam& G = Breeze->Gain;
			G.CancelScheduledValues(Now); G.SetValueAtTime(G.Value(), Now); G.SetTargetAtTime(1, Now, 2);
			return;
		}
		SetSpell(EWindSpell::Breeze, Now, 2); SpellLeft = Rnd(20, 60);
	}
	if (!bOn) return;
	// the day's wind rising or falling under a lull or a breeze (a gust's own fall goes to the breeze for the storm it began in)
	if (Spell != EWindSpell::Gust && FMath::Abs(StormWant - SpellStorm) > 0.05) SetSpell(Spell, Now, 3);
	SpellLeft -= Dt;
	if (Spell == EWindSpell::Lull)
	{
		// nothing gusts in a lull; it ends as the wind comes back, in a gust (a rising wind ends it at once)
		if (StormWant > 0.5) SpellLeft = FMath::Min(SpellLeft, 0.0);
		if (SpellLeft > 0) { T.Gust = FMath::Max(T.Gust, SpellLeft); return; }
		Gust();
		T.Gust = FMath::Max(T.Gust, SpellLeft + Rnd(10, 30));
		return;
	}
	if (SpellLeft > 0) return;
	// a gust has died (its own fall took the bus back to the breeze): the breeze holds a little while, then may die away to a lull
	if (Spell == EWindSpell::Gust) { Spell = EWindSpell::Breeze; SpellLeft = Rnd(8, 35); return; }
	// a breeze ends: it dies away to a lull of 20 to 90 s, or it goes on
	if (FMath::FRand() < LullChance(StormWant)) { SetSpell(EWindSpell::Lull, Now, Rnd(1.8, 3.5)); SpellLeft = Rnd(20, 90); }
	else SpellLeft = Rnd(25, 80);
}

void FS47Ambience::Gust()
{
	const double Now = Ctx->CurrentTime();
	FWind& W = Wind;
	if (bWindReal && Breeze.IsValid())
	{
		// WIND-REAL-20261127: a gust that swells and dies over 5 to 20 s, the whole wind with it (the Breeze bus up to its crest and
		// back to the breeze), the made wind's hiss brighter in it, the recording a little higher as it blows
		const double Up = Rnd(2, 6), Hold = Rnd(1, 4), Down = Rnd(4, 10), Peak = Rnd(0.12, 0.3) * (1 + 1.6 * StormWant);
		const double Crest = WindSpellLevel(EWindSpell::Gust, StormWant) * Rnd(0.75, 1.0);
		FS47AudioParam& B = Breeze->Gain;
		B.CancelScheduledValues(Now); B.SetValueAtTime(B.Value(), Now);
		B.LinearRampToValueAtTime(Crest, Now + Up); B.SetValueAtTime(Crest, Now + Up + Hold);
		B.SetTargetAtTime(WindSpellLevel(EWindSpell::Breeze, StormWant), Now + Up + Hold, Down / 3);
		FS47AudioParam& G = W.Gain->Gain;
		G.CancelScheduledValues(Now); G.SetValueAtTime(G.Value(), Now);
		G.LinearRampToValueAtTime(Peak, Now + Up); G.SetValueAtTime(Peak, Now + Up + Hold);
		G.SetTargetAtTime(W.Level->Value, Now + Up + Hold, Down / 3);
		FS47AudioParam& F = W.Bp->Frequency;
		F.CancelScheduledValues(Now); F.SetValueAtTime(F.Value(), Now);
		F.LinearRampToValueAtTime(Rnd(800, 1300), Now + Up);
		F.SetTargetAtTime(W.Colour->Value, Now + Up + Hold, Down / 3);
		W.Level->Next = Up + Hold + Down; W.Colour->Next = Up + Hold + Down;
		if (WindRec)
		{
			FS47AudioParam& R = WindRec->Src->PlaybackRate;
			R.CancelScheduledValues(Now); R.SetValueAtTime(R.Value(), Now);
			R.SetTargetAtTime(WindRec->Rate * Rnd(1.04, 1.08), Now, Up / 2);
			R.SetTargetAtTime(WindRec->Rate, Now + Up + Hold, Down / 3);
			WindRec->RateNext = FMath::Max(WindRec->RateNext, Up + Hold + Down);
		}
		Spell = EWindSpell::Gust; SpellStorm = StormWant; SpellLeft = Up + Hold + Down;
		return;
	}
	const double Up = Rnd(1.2, 3), Hold = Rnd(0.5, 2.5), Down = Rnd(3, 7), Peak = Rnd(0.12, 0.3) * (1 + 1.6 * StormWant);
	FS47AudioParam& G = W.Gain->Gain;
	G.CancelScheduledValues(Now); G.SetValueAtTime(G.Value(), Now);
	G.LinearRampToValueAtTime(Peak, Now + Up); G.SetValueAtTime(Peak, Now + Up + Hold);
	G.SetTargetAtTime(W.Level->Value, Now + Up + Hold, Down / 3);
	FS47AudioParam& F = W.Bp->Frequency;
	F.CancelScheduledValues(Now); F.SetValueAtTime(F.Value(), Now);
	F.LinearRampToValueAtTime(Rnd(800, 1300), Now + Up);
	F.SetTargetAtTime(W.Colour->Value, Now + Up + Hold, Down / 3);
	W.Level->Next = Up + Hold + Down; W.Colour->Next = Up + Hold + Down;
}

void FS47Ambience::GustNow()
{
	// N-59 DUSK-TRAIL-20261205: only once the wind is made (StartNight)
	if (!Wind.Gain.IsValid() || !Wind.Bp.IsValid() || !Wind.Level.IsValid() || !Wind.Colour.IsValid()) return;
	if (bWindReal && !Breeze.IsValid()) return;
	Gust();
}

// ---------- made here ----------

void FS47Ambience::Poorwill(const FVector& At)
{
	// The common poorwill: "poor-will", a soft low note and a rising one, three to eight times.
	auto G = Distant(At, Rnd(40, 110), 1, 3200);
	const double T0 = Ctx->CurrentTime() + 0.1;
	const int32 N = 3 + int32(FMath::FRand() * 6);
	const double F = Rnd(0.95, 1.06);
	for (int32 I = 0; I < N; ++I)
	{
		const double At2 = T0 + I * Rnd(1.05, 1.3);
		Note(G, At2, 0.11, 1900 * F, 1820 * F, 0.03);
		Note(G, At2 + 0.17, 0.2, 1980 * F, 2650 * F, 0.04);
	}
}

void FS47Ambience::Coyotes(const FVector& At, TOptional<double> Bearing, TOptional<double> Dist)
{
	// Coyotes a long way off: a few voices, yips and a howl or two, with the mesas answering. From a place (Freeform): as far as
	// it is, louder and brighter nearer.
	FS47AudioContext& C = *Ctx;
	const double D = Dist.IsSet() ? FMath::Clamp(Dist.GetValue(), 120.0, 1600.0) : Rnd(250, 700);
	const double Loud = Dist.IsSet() ? FMath::Clamp(450.0 / D, 0.45, 1.6) : 1.0, Cut = Dist.IsSet() ? FMath::Clamp(2600.0 - D * 1.2, 900.0, 2400.0) : 1700.0;
	auto Out2 = Echo(Distant(At, D, Loud, Cut, Bearing), Rnd(0.18, 0.3), 0.32);
	const double T0 = C.CurrentTime() + 0.2;
	const int32 Voices = 2 + int32(FMath::FRand() * 3);
	for (int32 V = 0; V < Voices; ++V)
	{
		auto O = C.CreateOscillator(); O->SetType(TEXT("sawtooth"));
		auto Bp = C.CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(Rnd(900, 1300)); Bp->Q.SetValue(1.4);
		auto G = C.CreateGain(); G->Gain.SetValue(0);
		O->Connect(Bp); Bp->Connect(G); G->Connect(Out2);
		auto Vib = C.CreateOscillator(); Vib->Frequency.SetValue(Rnd(5, 6.5)); auto Vg = C.CreateGain(); Vg->Gain.SetValue(0);
		Vib->Connect(Vg); Vg->Connect(O->Frequency); Vib->Start(T0); O->Start(T0);
		double Tt = T0 + Rnd(0, 1.2);
		const double End = T0 + Rnd(4, 7);
		const double K = Rnd(0.9, 1.15);
		while (Tt < End)
		{
			if (FMath::FRand() < 0.3)
			{
				// a howl
				const double Len = Rnd(0.9, 1.7);
				O->Frequency.SetValueAtTime(430 * K, Tt); O->Frequency.ExponentialRampToValueAtTime(880 * K, Tt + 0.3);
				O->Frequency.SetValueAtTime(880 * K, Tt + Len - 0.45); O->Frequency.ExponentialRampToValueAtTime(520 * K, Tt + Len);
				Vg->Gain.SetValueAtTime(0, Tt + 0.3); Vg->Gain.LinearRampToValueAtTime(22, Tt + 0.5); Vg->Gain.SetValueAtTime(22, Tt + Len - 0.4); Vg->Gain.LinearRampToValueAtTime(0, Tt + Len);
				G->Gain.SetValueAtTime(0, Tt); G->Gain.LinearRampToValueAtTime(0.022, Tt + 0.25); G->Gain.SetValueAtTime(0.022, Tt + Len - 0.3); G->Gain.LinearRampToValueAtTime(0, Tt + Len);
				Tt += Len + Rnd(0.1, 0.5);
			}
			else
			{
				// a run of yips
				for (int32 Y = 0, N = 2 + int32(FMath::FRand() * 4); Y < N; ++Y)
				{
					const double Len = Rnd(0.06, 0.11);
					O->Frequency.SetValueAtTime(700 * K, Tt); O->Frequency.ExponentialRampToValueAtTime(1250 * K, Tt + Len * 0.5); O->Frequency.ExponentialRampToValueAtTime(820 * K, Tt + Len);
					G->Gain.SetValueAtTime(0, Tt); G->Gain.LinearRampToValueAtTime(0.02, Tt + 0.012); G->Gain.LinearRampToValueAtTime(0, Tt + Len);
					Tt += Len + Rnd(0.05, 0.16);
				}
				Tt += Rnd(0.1, 0.4);
			}
		}
		O->Stop(End + 2); Vib->Stop(End + 2);
	}
}

void FS47Ambience::Train(const FVector& At, TOptional<double> Bearing)
{
	// A freight train's horn on the line to Roswell, miles off: long, long, short, long. Freeform gives the line's own bearing.
	FS47AudioContext& C = *Ctx;
	auto Out2 = Echo(Distant(At, 1500, 1, 700, Bearing.IsSet() ? Bearing : TOptional<double>(Rnd(0, Pi * 2))), 0.32, 0.45);
	double Tt = C.CurrentTime() + 0.3;
	for (const double Len : { 1.8, 1.8, 0.7, 2.8 })
	{
		auto G = C.CreateGain(); G->Gain.SetValueAtTime(0, Tt); G->Gain.LinearRampToValueAtTime(0.012, Tt + 0.18); G->Gain.SetValueAtTime(0.012, Tt + Len - 0.3); G->Gain.LinearRampToValueAtTime(0, Tt + Len);
		G->Connect(Out2);
		for (const double F : { 311.0, 370.0, 494.0 })
		{
			auto O = C.CreateOscillator(); O->SetType(TEXT("sawtooth")); O->Frequency.SetValue(F * Rnd(0.995, 1.005));
			O->Connect(G); O->Start(Tt); O->Stop(Tt + Len + 0.05);
		}
		Tt += Len + (Len < 1 ? 0.35 : 0.55);
	}
	// and the rumble of the train itself, rising and going
	auto N = C.CreateBufferSource(); N->Buffer = Brown; N->bLoop = true;
	auto L = C.CreateBiquadFilter(); L->SetType(TEXT("lowpass")); L->Frequency.SetValue(110);
	auto G = C.CreateGain();
	const double T0 = C.CurrentTime();
	G->Gain.SetValueAtTime(0, T0); G->Gain.LinearRampToValueAtTime(0.05, T0 + 8); G->Gain.LinearRampToValueAtTime(0, T0 + 24);
	N->Connect(L); L->Connect(G); G->Connect(Out2); N->Start(T0); N->Stop(T0 + 25);
}

void FS47Ambience::Truck()
{
	// A truck on the highway: tyres and a diesel coming up out of nothing and going away.
	FS47AudioContext& C = *Ctx;
	// FREE-SFX-20261117: a truck passing far off in the middle of the night, recorded (Freesound 567745, CC0: Raw/night/truck0), at the made
	// pass's level, panned across as it goes
	const TSharedPtr<FS47AudioBuffer> Rec = NightClip(TEXT("truck"));
	const double T0 = C.CurrentTime(), Len = Rec.IsValid() ? Rec->Duration() : Rnd(14, 22), Mid = T0 + Len * 0.5;
	auto Pan = C.CreateStereoPanner();
	const double Dir = FMath::FRand() < 0.5 ? -1 : 1;
	Pan->Pan.SetValueAtTime(-0.9 * Dir, T0); Pan->Pan.LinearRampToValueAtTime(0.9 * Dir, T0 + Len);
	auto L = C.CreateBiquadFilter(); L->SetType(TEXT("lowpass")); L->Frequency.SetValue(900);
	Pan->Connect(L); L->Connect(Out);
	if (Rec.IsValid())
	{
		auto Src = C.CreateBufferSource(); Src->Buffer = Rec;
		auto G = C.CreateGain(); G->Gain.SetValue(0.049); // peak 0.035, as the made pass's
		Src->Connect(G); G->Connect(Pan); Src->Start(T0);
		Ctx->SetTimeout(Len + 1, [Pan] { Pan->Disconnect(); });
		return;
	}
	auto Env = [&](const TSharedRef<FS47GainNode>& G, double Peak) { G->Gain.SetValueAtTime(0, T0); G->Gain.LinearRampToValueAtTime(Peak, Mid); G->Gain.LinearRampToValueAtTime(0, T0 + Len); G->Connect(Pan); };
	auto N = C.CreateBufferSource(); N->Buffer = Noise; N->bLoop = true;
	auto Bp = C.CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(700); Bp->Q.SetValue(0.6);
	auto Ng = C.CreateGain(); N->Connect(Bp); Bp->Connect(Ng); Env(Ng, 0.018);
	auto O = C.CreateOscillator(); O->SetType(TEXT("sawtooth"));
	O->Frequency.SetValueAtTime(78, T0); O->Frequency.SetValueAtTime(78, Mid - 1); O->Frequency.LinearRampToValueAtTime(66, Mid + 1);  // the Doppler drop
	auto Ol = C.CreateBiquadFilter(); Ol->SetType(TEXT("lowpass")); Ol->Frequency.SetValue(240);
	auto Og = C.CreateGain(); O->Connect(Ol); Ol->Connect(Og); Env(Og, 0.025);
	N->Start(T0); O->Start(T0); N->Stop(T0 + Len + 0.1); O->Stop(T0 + Len + 0.1);
	Ctx->SetTimeout(Len + 1, [Pan] { Pan->Disconnect(); });
}

void FS47Ambience::Meadowlark(const FVector& At)
{
	// A meadowlark when the sky greys: a few clear slurred whistles, then a quick jumble.
	auto G = Distant(At, Rnd(40, 90), 1, 5000, {}, BirdBus);
	double Tt = Ctx->CurrentTime() + 0.1;
	const double F = Rnd(0.93, 1.07);
	const double Parts[3][3] = { { 0.28, 2650, 2400 }, { 0.22, 2950, 2700 }, { 0.12, 2150, 2350 } };
	for (const auto& P : Parts) { Note(G, Tt, P[0], P[1] * F, P[2] * F, 0.022, 0.2); Tt += P[0] + 0.04; }
	for (int32 I = 0, N = 4 + int32(FMath::FRand() * 4); I < N; ++I) { const double A = Rnd(1900, 3300) * F; Note(G, Tt, 0.06, A, A * Rnd(0.85, 1.15), 0.016, 0.25); Tt += 0.075; }
}

void FS47Ambience::Lark(const FVector& At)
{
	// Horned larks: high, quick, tinkling notes from the open ground.
	auto G = Distant(At, Rnd(30, 70), 1, 7000, {}, BirdBus);
	double Tt = Ctx->CurrentTime() + 0.1;
	for (int32 I = 0, N = 10 + int32(FMath::FRand() * 12); I < N; ++I) { const double A = Rnd(3600, 6000); Note(G, Tt, Rnd(0.03, 0.05), A, A * Rnd(0.9, 1.12), 0.009, 0.05); Tt += Rnd(0.05, 0.13); }
}

// ---------- Freeform: from real places (SOUNDSCAPE-20261108) ----------

void FS47Ambience::Toward(const FVector& Listener, const FVector& Where, double& OutBearing, double& OutDist)
{
	const double Dx = Where.X - Listener.X, Dz = Where.Z - Listener.Z;
	OutDist = FMath::Sqrt(Dx * Dx + Dz * Dz);
	OutBearing = FMath::Atan2(Dz, Dx);
}

TSharedRef<FS47GainNode> FS47Ambience::Placed(const FVector& Listener, const FVector& Where, double Gain, double Near, double Life)
{
	// A panner that stays where the thing is, so it turns and fades as the player moves; duller the further it carries.
	FS47AudioContext& Ac = *Ctx;
	const double Dist = FVector::Dist(Listener, Where);
	const double MaxHear = FMath::Clamp(Near * 12.0, 120.0, 900.0);
	const double TailFade = Dist >= MaxHear ? 0.0 : (1.0 - FMath::SmoothStep(MaxHear * 0.65, MaxHear, Dist));
	auto Pan = Ac.CreatePanner();
	Pan->PanningModel = TEXT("equalpower"); Pan->DistanceModel = ES47DistanceModel::Inverse; Pan->RefDistance = FMath::Max(1.0, Near); Pan->RolloffFactor = 1.25; Pan->MaxDistance = MaxHear;
	Pan->SetPosition(Where.X, Where.Y, Where.Z);
	auto Lpf = Ac.CreateBiquadFilter(); Lpf->SetType(TEXT("lowpass")); Lpf->Frequency.SetValue(FMath::Clamp(9000.0 - Dist * 9.0, 700.0, 9000.0));
	auto Gn = Ac.CreateGain(); Gn->Gain.SetValue(Gain * TailFade);
	Gn->Connect(Lpf); Lpf->Connect(Pan); Pan->Connect(Out);
	Ctx->SetTimeout(FMath::Max(1.0, Life), [Pan] { Pan->Disconnect(); });
	return Gn;
}

TSharedPtr<FS47BufferSourceNode> FS47Ambience::PlayAt(const FString& Name, const FVector& Listener, const FVector& Where, double Gain, double Pitch, double Near, double When)
{
	const TSharedPtr<FS47AudioBuffer>* Rec = Buf->Find(Name);
	// DOG-REAL-20261123: the dog at a window or a ranch is a real recording (s47.audio.DogReal 0: the old dog0 and dog1)
	TSharedPtr<FS47AudioBuffer> Real; if (Name.Len() == 4 && Name.StartsWith(TEXT("dog"))) { Real = S47DogReal::For(*Buf, Name); if (Real.IsValid()) Rec = &Real; }
	if (!Rec || !Rec->IsValid()) return nullptr;
	return PlayBufferAt(*Rec, Listener, Where, Gain, Pitch, Near, When);
}

TSharedPtr<FS47BufferSourceNode> FS47Ambience::PlayBufferAt(const TSharedPtr<FS47AudioBuffer>& Rec, const FVector& Listener, const FVector& Where, double Gain, double Pitch, double Near, double When)
{
	if (!Rec.IsValid() || Where.ContainsNaN()) return nullptr;
	FS47AudioContext::FBatch Batch(*Ctx);
	const double Speed2 = FMath::Clamp(Pitch, 0.1, 4.0), Delay = FMath::Max(0.0, When);
	auto Into = Placed(Listener, Where, Gain, Near, Rec->Duration() / Speed2 + Delay + 2);
	auto Src = Ctx->CreateBufferSource(); Src->Buffer = Rec; Src->PlaybackRate.SetValue(Speed2);
	Src->Connect(Into); Src->Start(Ctx->CurrentTime() + Delay);
	return Src;
}

static TAutoConsoleVariable<int32> CVarNoYtHum(TEXT("s47.audio.NoYtHum"),1,TEXT("NOYT-HUM-20261127: 1 (default): the bank sound electrical_hum (made from a YouTube reference) is never played; the equipment hum and the strange light's drone use CC0 clips (hum0, orbhum0) or a made tone. 0 = the old bank hum."));
bool FS47Ambience::NoYtHum(){return CVarNoYtHum.GetValueOnAnyThread()!=0;}
TSharedPtr<FS47AudioBuffer> FS47Ambience::NightClip(const FString& Prefix)
{
	return NightClipAt(Prefix, INDEX_NONE);
}

TSharedPtr<FS47AudioBuffer> FS47Ambience::NightClipAt(const FString& Prefix, int32 Index)
{
	// Read once per kind, on first asking: the files are small, a few seconds each.
	static TMap<FString, TArray<TSharedPtr<FS47AudioBuffer>>> Loaded;
	TArray<TSharedPtr<FS47AudioBuffer>>* Kept = Loaded.Find(Prefix);
	if (!Kept)
	{
		Kept = &Loaded.Add(Prefix);
		for (int32 I = 0; I < 16; ++I)
		{
			TArray<uint8> Bytes;
			if (!FFileHelper::LoadFileToArray(Bytes, *(FPaths::ProjectContentDir() / FString::Printf(TEXT("Audio/Raw/night/%s%d.wav"), *Prefix, I)), FILEREAD_Silent)) break;
			if (TSharedPtr<FS47AudioBuffer> Rec = S47Wa::DecodeWav(Bytes)) Kept->Add(Rec);
		}
	}
	if (Kept->IsEmpty()) return nullptr;
	return (*Kept)[Index < 0 ? FMath::RandRange(0, Kept->Num() - 1) : Index % Kept->Num()];
}

void FS47Ambience::CoyotesFrom(const FVector& Listener, const FVector& Where)
{
	CoyotesLastAt = Where; // WORLD-LIFE-20261114
	double Bearing = 0, Dist = 0;
	Toward(Listener, Where, Bearing, Dist);
	FS47AudioContext::FBatch Batch(*Ctx);
	// recorded coyotes (Santa Fe and elsewhere) from where they are; louder nearer; made here when there are none
	if (const TSharedPtr<FS47AudioBuffer> Clip = NightClip(TEXT("coyote")))
		PlayBufferAt(Clip, Listener, Where, FMath::Clamp(380.0 / FMath::Max(Dist, 120.0), 0.3, 1.2), Rnd(0.95, 1.04), 120);
	else Coyotes(Listener, Bearing, Dist);
	FarCounts.FindOrAdd(TEXT("coyote"))++;
}

void FS47Ambience::TrainAt(const FVector& Listener, const FVector& Where)
{
	double Bearing = 0, Dist = 0;
	Toward(Listener, Where, Bearing, Dist);
	FS47AudioContext::FBatch Batch(*Ctx);
	// a freight's horn, recorded, miles off on the line: dull with the distance
	if (const TSharedPtr<FS47AudioBuffer> Clip = NightClip(TEXT("train")))
		PlayBufferAt(Clip, Listener, Where, 0.55, Rnd(0.97, 1.02), 700);
	else Train(Listener, Bearing);
	FarCounts.FindOrAdd(TEXT("train"))++;
}

void FS47Ambience::MillCreak(const FVector& Listener, const FVector& Where, double Strength)
{
	FS47AudioContext::FBatch Batch(*Ctx);
	const double Sk = FMath::Clamp(Strength, 0.03, 1.0);
	// a desert windmill squeaking as its head turns (recorded in Arizona); else the old door's creak slowed to a long dry groan,
	// or one made here
	if (const TSharedPtr<FS47AudioBuffer> Clip = NightClip(TEXT("mill")))
	{
		PlayBufferAt(Clip, Listener, Where, 0.38 * Sk, Rnd(0.93, 1.05), 30); // Tom 13 November: it was very loud at the windmill itself
		FarCounts.FindOrAdd(TEXT("windmill"))++;
		return;
	}
	if (!PlayAt(FMath::FRand() < 0.5 ? TEXT("doorCreak0") : TEXT("doorCreak1"), Listener, Where, 0.28 * Sk, Rnd(0.38, 0.52), 30).IsValid())
	{
		FS47AudioContext& Ac = *Ctx;
		const double Start0 = Ac.CurrentTime() + 0.05, Len = Rnd(0.7, 1.3);
		auto Into = Placed(Listener, Where, 1, 30, Len + 2);
		auto Osc = Ac.CreateOscillator(); Osc->SetType(TEXT("sawtooth"));
		Osc->Frequency.SetValueAtTime(Rnd(560, 660), Start0); Osc->Frequency.LinearRampToValueAtTime(Rnd(470, 540), Start0 + Len);
		auto Band = Ac.CreateBiquadFilter(); Band->SetType(TEXT("bandpass")); Band->Frequency.SetValue(900); Band->Q.SetValue(6);
		auto Env = Ac.CreateGain(); Env->Gain.SetValueAtTime(0, Start0); Env->Gain.LinearRampToValueAtTime(0.05 * Sk, Start0 + 0.15);
		Env->Gain.SetValueAtTime(0.05 * Sk, Start0 + Len - 0.2); Env->Gain.LinearRampToValueAtTime(0, Start0 + Len);
		Osc->Connect(Band); Band->Connect(Env); Env->Connect(Into); Osc->Start(Start0); Osc->Stop(Start0 + Len + 0.05);
	}
	// and now and then the pump rod knocking in the tower
	if (FMath::FRand() < 0.55) PlayAt(TEXT("doorMetal"), Listener, Where + FVector(0, -6, 0), 0.13 * Sk, Rnd(0.45, 0.62), 30, Rnd(0.5, 1.4));
	FarCounts.FindOrAdd(TEXT("windmill"))++;
}

void FS47Ambience::Whirr(const FVector& Listener, const FVector& Where, double Strength)
{
	// A covey of quail going up all at once: stiff wings in a burst that falls away, and a few sharp calls as they go.
	FS47AudioContext::FBatch Batch(*Ctx);
	FS47AudioContext& Ac = *Ctx;
	const double Sk = FMath::Clamp(Strength, 0.2, 1.0), Start0 = Ac.CurrentTime() + 0.02;
	// recorded wings (doves and pigeons going up all at once) when there are; made here otherwise
	if (const TSharedPtr<FS47AudioBuffer> Clip = NightClip(TEXT("flush")))
	{
		PlayBufferAt(Clip, Listener, Where, 1.1 * Sk, Rnd(0.95, 1.1), 15);
		FarCounts.FindOrAdd(TEXT("whirr"))++;
		return;
	}
	auto Into = Placed(Listener, Where, 1, 25, 5);
	auto Src = Ac.CreateBufferSource(); Src->Buffer = Noise; Src->bLoop = true;
	auto Band = Ac.CreateBiquadFilter(); Band->SetType(TEXT("bandpass")); Band->Frequency.SetValue(Rnd(1500, 2200)); Band->Q.SetValue(0.9);
	auto Flap = Ac.CreateGain(); Flap->Gain.SetValue(0);
	Src->Connect(Band); Band->Connect(Flap); Flap->Connect(Into);
	const int32 Wings = 24 + int32(FMath::FRand() * 14);
	double Tw = Start0;
	for (int32 I = 0; I < Wings; ++I)
	{
		const double Peak = 0.09 * Sk * FMath::Exp(-I / 14.0) * Rnd(0.6, 1.0);
		Flap->Gain.SetValueAtTime(0, Tw); Flap->Gain.LinearRampToValueAtTime(Peak, Tw + 0.006); Flap->Gain.LinearRampToValueAtTime(0, Tw + 0.024);
		Tw += Rnd(0.028, 0.042);
	}
	Src->Start(Start0); Src->Stop(Tw + 0.3);
	for (int32 I = 0, Calls = 2 + int32(FMath::FRand() * 3); I < Calls; ++I)
	{
		const double Ta = Start0 + 0.25 + I * Rnd(0.18, 0.4), F0 = Rnd(2400, 3000);
		Note(Into, Ta, 0.07, F0, F0 * 0.82, 0.02 * Sk, 0.15);
	}
	FarCounts.FindOrAdd(TEXT("whirr"))++;
}

void FS47Ambience::Whine(const FVector& Listener, const FVector& Where)
{
	// A dog that has stopped barking, once, low, from where it is.
	FS47AudioContext::FBatch Batch(*Ctx);
	FS47AudioContext& Ac = *Ctx;
	const double Start0 = Ac.CurrentTime() + 0.05, Len = Rnd(0.55, 0.9);
	auto Into = Placed(Listener, Where, 1, 20, Len + 2);
	auto Osc = Ac.CreateOscillator(); Osc->Frequency.SetValueAtTime(Rnd(880, 1000), Start0); Osc->Frequency.ExponentialRampToValueAtTime(Rnd(620, 720), Start0 + Len);
	auto Vib = Ac.CreateOscillator(); Vib->Frequency.SetValue(Rnd(5.5, 7));
	auto Wobble = Ac.CreateGain(); Wobble->Gain.SetValue(18);
	Vib->Connect(Wobble); Wobble->Connect(Osc->Frequency);
	auto Env = Ac.CreateGain(); Env->Gain.SetValueAtTime(0, Start0); Env->Gain.LinearRampToValueAtTime(0.035, Start0 + 0.08);
	Env->Gain.SetValueAtTime(0.035, Start0 + Len * 0.6); Env->Gain.LinearRampToValueAtTime(0, Start0 + Len);
	Osc->Connect(Env); Env->Connect(Into);
	Osc->Start(Start0); Vib->Start(Start0); Osc->Stop(Start0 + Len + 0.05); Vib->Stop(Start0 + Len + 0.05);
	FarCounts.FindOrAdd(TEXT("whine"))++;
}

void FS47Ambience::Wires(const FVector& Where, double Level)
{
	WireWant = FMath::Clamp(Level, 0.0, 1.0);
	if (WireWant <= 0 && !WireLoop.IsSet()) return;
	FS47AudioContext::FBatch Batch(*Ctx);
	FS47AudioContext& Ac = *Ctx;
	const double Clock0 = Ac.CurrentTime();
	// recorded wind in overhead lines (made to loop by Tools/nightsounds) when there is
	TSharedPtr<FS47AudioBuffer> WireClip;
	if (!WireLoop.IsSet()) WireClip = NightClip(TEXT("wires"));
	if (!WireLoop.IsSet() && WireClip.IsValid())
	{
		FWireLoop Loop;
		Loop.Gain = Ac.CreateGain(); Loop.Gain->Gain.SetValue(0);
		Loop.Pan = Ac.CreatePanner();
		Loop.Pan->PanningModel = TEXT("equalpower"); Loop.Pan->DistanceModel = ES47DistanceModel::Inverse; Loop.Pan->RefDistance = 6; Loop.Pan->RolloffFactor = 1; Loop.Pan->MaxDistance = 200;
		auto Lpf = Ac.CreateBiquadFilter(); Lpf->SetType(TEXT("lowpass")); Lpf->Frequency.SetValue(6000);
		Loop.Gain->Connect(Lpf); Lpf->Connect(Loop.Pan); Loop.Pan->Connect(Out);
		Loop.Hiss = Ac.CreateBufferSource(); Loop.Hiss->Buffer = WireClip; Loop.Hiss->bLoop = true;
		auto Rg = Ac.CreateGain(); Rg->Gain.SetValue(15.0);
		Loop.Hiss->Connect(Rg); Rg->Connect(Loop.Gain); Loop.Hiss->Start(Clock0, Rnd(0, WireClip->Duration()));
		WireLoop = MoveTemp(Loop);
	}
	if (!WireLoop.IsSet())
	{
		// Made here: the wind across a span of wire, a low moan of a few tones together, and a thin whistle over it.
		FWireLoop Loop;
		Loop.Gain = Ac.CreateGain(); Loop.Gain->Gain.SetValue(0);
		Loop.Pan = Ac.CreatePanner();
		Loop.Pan->PanningModel = TEXT("equalpower"); Loop.Pan->DistanceModel = ES47DistanceModel::Inverse; Loop.Pan->RefDistance = 6; Loop.Pan->RolloffFactor = 1; Loop.Pan->MaxDistance = 200;
		auto Lpf = Ac.CreateBiquadFilter(); Lpf->SetType(TEXT("lowpass")); Lpf->Frequency.SetValue(2400);
		Loop.Gain->Connect(Lpf); Lpf->Connect(Loop.Pan); Loop.Pan->Connect(Out);
		const double F0 = Rnd(150, 210);
		const double Partials[3][2] = { { 1.0, 0.5 }, { 2.01, 0.3 }, { 3.04, 0.16 } };
		for (const auto& Pt : Partials)
		{
			auto Osc = Ac.CreateOscillator(); Osc->Frequency.SetValue(F0 * Pt[0]);
			auto Gn = Ac.CreateGain(); Gn->Gain.SetValue(Pt[1]);
			Osc->Connect(Gn); Gn->Connect(Loop.Gain); Osc->Start(Clock0);
			Loop.Tones.Add(Osc); Loop.Base.Add(F0 * Pt[0]);
		}
		Loop.Hiss = Ac.CreateBufferSource(); Loop.Hiss->Buffer = Noise; Loop.Hiss->bLoop = true;
		Loop.Whistle = Ac.CreateBiquadFilter(); Loop.Whistle->SetType(TEXT("bandpass")); Loop.Whistle->Frequency.SetValue(Rnd(1000, 1400)); Loop.Whistle->Q.SetValue(18);
		auto Wg = Ac.CreateGain(); Wg->Gain.SetValue(2.2);
		Loop.Hiss->Connect(Loop.Whistle); Loop.Whistle->Connect(Wg); Wg->Connect(Loop.Gain); Loop.Hiss->Start(Clock0, Rnd(0, 2));
		WireLoop = MoveTemp(Loop);
	}
	FWireLoop& Live = WireLoop.GetValue();
	if (FMath::IsFinite(Where.X + Where.Y + Where.Z)) Live.Pan->SetPosition(Where.X, Where.Y, Where.Z);
	// it breathes with the wind: louder in a gust, and the tones slide a little as the wind changes
	// (WIND-REAL-20261127: and with the wind's spells, still in a lull; WindBreeze is 1 with s47.audio.WindReal 0)
	const double Breathe = 0.55 + 0.45 * (Wind.Level ? FMath::Clamp(Wind.Level->Value / 0.16 * WindBreeze(), 0.0, 1.0) : 0.5);
	Live.Gain->Gain.SetTargetAtTime(0.02 * WireWant * Breathe, Clock0, 1.2);
	if (Clock0 >= Live.Retune)
	{
		Live.Retune = Clock0 + Rnd(4, 11);
		const double Slide = Rnd(0.96, 1.04);
		for (int32 I = 0; I < Live.Tones.Num() && I < Live.Base.Num(); ++I) Live.Tones[I]->Frequency.SetTargetAtTime(Live.Base[I] * Slide, Clock0, 2.5);
		if (Live.Whistle) Live.Whistle->Frequency.SetTargetAtTime(Rnd(950, 1500), Clock0, 3);
	}
}

double FS47Ambience::WinLevel()
{
	// INDOOR-QUIET-20261120: the birds through the diner's glass at dawn, a designed leak: 8 % (-22 dB) and past the glass's 3.8 kHz
	// low-pass with the indoor quiet on, 20 % as before without it
	return S47IndoorAudio::Enabled() ? 0.08 : 0.2;
}

void FS47Ambience::SetIndoor(double InInterior, double Tau)
{
	const double I = FMath::Clamp(FMath::IsFinite(InInterior) ? InInterior : 0.0, 0.0, 1.0);
	const bool bOn = S47IndoorAudio::Enabled();
	if (FMath::Abs(I - Indoor) < 0.002 && bOn == bIndoorOn && !(I != Indoor && (I == 0 || I == 1))) return;
	Indoor = I; bIndoorOn = bOn;
	FS47AudioContext::FBatch Batch(*Ctx);
	const double Now = Ctx->CurrentTime();
	IndoorG->Gain.SetTargetAtTime(S47IndoorAudio::GainOf(I), Now, Tau);
	IndoorLp->Frequency.SetTargetAtTime(S47IndoorAudio::CutOf(I), Now, Tau);
	if (ShelterWind.IsValid()) ShelterWind->Gain.SetTargetAtTime(S47IndoorAudio::ShelterWindOf(I), Now, Tau);
	if (Shelter.IsValid()) Shelter->Gain.SetTargetAtTime(ShelterWant(), Now, FMath::Max(Tau, 0.3));
	if (WinK > 0) Win->Gain.SetTargetAtTime(WinLevel() * WinK, Now, 0.6);
}

double FS47Ambience::ShelterWant() const
{
	// the weather on the building (rain and sand on the roof, a rattling pane, the storm's own wind under ShelterWind): indoors and in
	// the cab as before, the east wing by its doors, and INDOOR-QUIET-20261120 any building the listener is in, by how far in
	if (Space != TEXT("yard")) return 1.0;
	return FMath::Max(Shut, bIndoorOn ? Indoor : 0.0);
}

bool FS47Ambience::UnderRoof() const
{
	return Space != TEXT("yard") || (bIndoorOn && Indoor > 0.5);
}

double FS47Ambience::IndoorGain() const
{
	return IndoorG.IsValid() ? double(IndoorG->Gain.Value()) : 1.0;
}

double FS47Ambience::ThroughLevel() const
{
	// what of the outdoor path reaches the bus now: the space's level, the hush, the building, the still
	return double(Out->Gain.Value()) * double(Quiet->Gain.Value()) * IndoorGain() * double(Gate->Gain.Value());
}

double FS47Ambience::Openness() const
{
	return Quiet.IsValid() ? FMath::Clamp(double(Quiet->Gain.Value()), 0.0, 1.0) : 1.0;
}
