// SOUND-MOOD-20261203: the player's own breathing. See S47Breath.h.
#include "S47Breath.h"

#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "S47Audio.h"
#include "S47Dread30.h"
#include "S47Stress.h"
#include "S47Fatigue.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Rumble.h"
#include "S47Taken.h"
#include "S47Walker.h"
#include "S47WebAudio.h"
#include "S47World.h"

namespace S47BreathLocal
{
	TAutoConsoleVariable<int32> CvPlayerBreath(TEXT("s47.audio.PlayerBreath"), 1,
		TEXT("SOUND-MOOD-20261203 (sound audit 4): 1 (default) the player's own breath: hard after a run and slow to calm (slower when strained); hidden and strained, held (silence: the stress and winded breaths stop and nothing is heard), a shaky exhale coming out; held too long, a gasp that carries a few metres. Never at rest, never a loop. 0: none of it (as before)."));
	S47Breath::FModel GModel;
	double GLastStep = -1e9, GHeardUntil = -1e9, GHeardReach = 0;
	FVector GLastFeet = FVector::ZeroVector;
	bool bGHaveFeet = false;
	int32 GCounts[5] = { 0, 0, 0, 0, 0 };
	int32 GStressBreaths = -1;
	double GStressBreathAt = -1e9;
	FRandomStream GRng(1986);
}

double S47Breath::HoldMax(double Strain) { return 16.0 - 6.0 * FMath::Clamp(FMath::IsFinite(Strain) ? Strain : 0.0, 0.0, 1.0); }
double S47Breath::GapAt(double Exert) { return FMath::Lerp(3.4, 1.0, FMath::Clamp(Exert, 0.0, 1.0)); }
double S47Breath::StrengthAt(double Exert) { return 0.3 + 0.6 * FMath::Clamp(Exert, 0.0, 1.0); }

S47Breath::FOut S47Breath::FModel::Step(const FIn& In, double Jitter)
{
	FOut O;
	const double Dt = FMath::IsFinite(In.Dt) ? FMath::Clamp(In.Dt, 0.0, 0.5) : 0.0;
	const double Strain = FMath::IsFinite(In.Strain) ? FMath::Clamp(In.Strain, 0.0, 1.0) : 0.0;
	if (In.bAway) { HoldFor = -1; Gap = 0.6; Exert = FMath::Max(0.0, Exert - Dt / RecoverSeconds); return O; }
	// the body: the run builds it, rest takes it back slowly, and slower under strain
	if (In.bRunning) Exert = FMath::Min(1.0, Exert + Dt / RunToFull);
	else Exert = FMath::Max(0.0, Exert - Dt * (1.0 - StressSlows * Strain) / RecoverSeconds);
	Rest = FMath::Max(0.0, Rest - Dt);
	const bool bWantHold = In.bHidden && !In.bRunning && (Strain >= HoldFrom || Exert >= HoldFrom) && Rest <= 0;
	if (Holding())
	{
		if (!bWantHold)
		{
			// let go: a shaky exhale, harder the longer it was held and the more there was to hold
			O.Kind = EKind::Exhale;
			O.K = FMath::Clamp(0.35 + 0.04 * HoldFor + 0.4 * FMath::Max(Exert, Strain), 0.3, 1.0);
			HoldFor = -1; Gap = 1.4; bWarned = false;
			return O;
		}
		HoldFor += Dt;
		if (HoldFor >= HoldMax(Strain))
		{
			// the body takes over
			O.Kind = EKind::Gasp; O.K = 0.9;
			HoldFor = -1; Rest = GaspRest; Gap = 1.0; Exert = FMath::Max(Exert, 0.6); bWarned = false;
		}
		else if (!bWarned && HoldFor >= HoldMax(Strain) - WarnBefore)
		{
			// the warning: the held breath begins to shake (faint, the player's alone)
			O.Kind = EKind::Tremble; O.K = 0.5; bWarned = true;
		}
		return O;
	}
	if (bWantHold) { HoldFor = 0; bWarned = false; return O; } // a breath taken in and held: from here, silence
	if (Exert < BreathFrom) { Gap = FMath::Min(Gap, 0.6); return O; } // at rest: nothing
	Gap -= Dt;
	if (Gap > 0) return O;
	Gap = GapAt(Exert) * FMath::Clamp(Jitter, 0.8, 1.2);
	if (In.bOtherBreathing) return O; // (the fatigue's winded breath is being drawn just now: one breath, not two)
	O.Kind = EKind::Breath; O.K = StrengthAt(Exert);
	return O;
}

void S47Breath::Play(FS47AudioContext& Ctx, const TSharedPtr<FS47AudioNode>& Dest, const TSharedPtr<FS47AudioBuffer>& Noise, EKind Kind, double K, double At)
{
	if (!Dest.IsValid() || !Noise.IsValid() || Kind == EKind::None) return;
	K = FMath::Clamp(FMath::IsFinite(K) ? K : 0.5, 0.0, 1.0);
	FS47AudioContext::FBatch B(Ctx);
	// one noisy band through a gain shaped by Env (pairs of seconds after At and levels); Hz glides from F0 to F1 over it
	struct FPt { double T, V; };
	const auto Band = [&](double F0, double F1, double Q, double Start, double Len, const TArray<FPt>& Env)
	{
		auto N = Ctx.CreateBufferSource(); N->Buffer = Noise; N->bLoop = true;
		auto Bp = Ctx.CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Q.SetValue(Q);
		Bp->Frequency.SetValueAtTime(F0, At + Start); Bp->Frequency.LinearRampToValueAtTime(F1, At + Start + Len);
		auto G = Ctx.CreateGain(); FS47AudioParam& V = G->Gain;
		V.SetValueAtTime(0, At + Start);
		for (const FPt& E : Env) V.LinearRampToValueAtTime(E.V, At + Start + E.T);
		V.LinearRampToValueAtTime(0, At + Start + Len);
		N->Connect(Bp); Bp->Connect(G); G->Connect(Dest);
		N->Start(At + Start, FMath::FRand() * Noise->Duration()); N->Stop(At + Start + Len + 0.05);
		return G;
	};
	// a tremor on an exhale (a voice that will not stay steady): a slow wobble added into the gain
	const auto Shake = [&](const TSharedPtr<FS47GainNode>& G, double Start, double Len, double Depth)
	{
		auto O = Ctx.CreateOscillator(); O->Frequency.SetValueAtTime(6.5 + FMath::FRand() * 2.0, At + Start);
		O->Frequency.LinearRampToValueAtTime(5.0 + FMath::FRand() * 2.0, At + Start + Len);
		auto D = Ctx.CreateGain(); D->Gain.SetValueAtTime(Depth, At + Start); D->Gain.LinearRampToValueAtTime(0, At + Start + Len);
		O->Connect(D); D->Connect(G->Gain); O->Start(At + Start); O->Stop(At + Start + Len + 0.05);
	};
	const double Mouth = FMath::FRandRange(0.92f, 1.08f);
	switch (Kind)
	{
	case EKind::Breath:
	{
		// in through the mouth (higher, airy), out lower and longer; harder: quicker and louder
		const double In = FMath::Lerp(0.5, 0.32, K), Out = FMath::Lerp(0.85, 0.55, K);
		Band(1700 * Mouth, 2100 * Mouth, 0.7, 0.0, In, { { In * 0.7, 0.30 * K } });
		Band(1250 * Mouth, 1050 * Mouth, 0.9, In + 0.04, Out, { { 0.08, 0.26 * K }, { Out * 0.5, 0.18 * K } });
		Band(650 * Mouth, 520 * Mouth, 0.8, In + 0.04, Out, { { 0.1, 0.32 * K }, { Out * 0.55, 0.2 * K } });
		break;
	}
	case EKind::Exhale:
	{
		// let out after holding: long, wavering, a catch in the middle
		const double Len = FMath::Lerp(1.4, 2.2, K);
		const TSharedPtr<FS47GainNode> G = Band(700 * Mouth, 520 * Mouth, 0.8, 0.0, Len, { { 0.15, 0.34 * K }, { Len * 0.4, 0.24 * K }, { Len * 0.46, 0.08 * K }, { Len * 0.55, 0.22 * K } });
		Shake(G, 0.1, Len - 0.1, 0.12 * K);
		const TSharedPtr<FS47GainNode> H = Band(1400 * Mouth, 1100 * Mouth, 1.0, 0.02, Len * 0.8, { { 0.12, 0.16 * K }, { Len * 0.4, 0.1 * K } });
		Shake(H, 0.1, Len * 0.7, 0.06 * K);
		break;
	}
	case EKind::Gasp:
	{
		// a sharp pull of air, then a ragged release
		Band(2300 * Mouth, 1500 * Mouth, 1.2, 0.0, 0.42, { { 0.1, 0.45 * K }, { 0.25, 0.2 * K } });
		Band(900 * Mouth, 1200 * Mouth, 0.9, 0.0, 0.4, { { 0.1, 0.22 * K } });
		const TSharedPtr<FS47GainNode> G = Band(720 * Mouth, 540 * Mouth, 0.8, 0.5, 1.1, { { 0.1, 0.32 * K }, { 0.6, 0.18 * K } });
		Shake(G, 0.55, 1.0, 0.12 * K);
		break;
	}
	case EKind::Tremble:
	{
		// air leaking past held lips, shaking: quiet, through the nose, for the warning's two seconds
		const TSharedPtr<FS47GainNode> G = Band(500 * Mouth, 460 * Mouth, 1.4, 0.0, WarnBefore, { { 0.4, 0.07 * K }, { WarnBefore * 0.8, 0.11 * K } });
		Shake(G, 0.05, WarnBefore - 0.05, 0.07 * K);
		break;
	}
	default: break;
	}
}

bool S47Breath::On() { return S47BreathLocal::CvPlayerBreath.GetValueOnGameThread() != 0; }

bool S47Breath::Holding()
{
	using namespace S47BreathLocal;
	return On() && GModel.Holding() && FPlatformTime::Seconds() - GLastStep < 0.5;
}

double S47Breath::HeardWithin()
{
	using namespace S47BreathLocal;
	return On() && FPlatformTime::Seconds() < GHeardUntil ? GHeardReach : 0.0;
}

double S47BreathHeard() { return S47Breath::HeardWithin(); }

int32 S47Breath::Count(EKind Kind) { return S47BreathLocal::GCounts[FMath::Clamp(int32(Kind), 0, 4)]; }

void S47Breath::Step(US47Main* M, double Dt, double Strain)
{
	using namespace S47BreathLocal;
	if (!On() || !M || !M->Player || !FMath::IsFinite(Dt) || Dt <= 0) { GModel.Reset(); bGHaveFeet = false; return; }
	GLastStep = FPlatformTime::Seconds();
	FIn In;
	In.Dt = Dt; In.Strain = Strain;
	const bool bCab = M->World && M->World->bDriving;
	const FVector Feet = M->Player->Pos;
	if (bGHaveFeet && !bCab)
	{
		const double Pace = FVector2D::Distance(FVector2D(Feet.X, Feet.Z), FVector2D(GLastFeet.X, GLastFeet.Z)) / Dt;
		In.bRunning = Pace > M->Player->Speed * 1.25 && Pace < 12.0;
	}
	GLastFeet = Feet; bGHaveFeet = !bCab;
	In.bHidden = M->Player->Sneak() >= 1.5;
	In.bAway = bCab || (M->IsFreeform() && M->Freeform && M->Freeform->Taken && M->Freeform->Taken->Busy());
	// one breath at a time: the fatigue's winded breath, or FS47Stress's own drawn in the last second
	if (M->Stress) { const int32 Nb = M->Stress->Breaths(); if (GStressBreaths >= 0 && Nb != GStressBreaths) GStressBreathAt = GLastStep; GStressBreaths = Nb; }
	In.bOtherBreathing = (M->IsFreeform() && M->Freeform && M->Freeform->Fatigue && M->Freeform->Fatigue->HeardWithin() > 0) || GLastStep - GStressBreathAt < 1.0;
	const FOut O = GModel.Step(In, GRng.FRandRange(0.88f, 1.12f));
	if (O.Kind == EKind::None) return;
	++GCounts[int32(O.Kind)];
	US47Audio* A = M->Audio.Get();
	if (A && A->Ctx.IsValid() && A->SfxBus.IsValid() && A->NoiseBuffer().IsValid())
		Play(*A->Ctx, A->SfxBus, A->NoiseBuffer(), O.Kind, O.K, A->Ctx->CurrentTime() + 0.02);
	// heard a little way off: the gasp, and a hard breath near spent (as FS47Stress::BreathReach is)
	// (week 1 nothing hears it: the gasp is the player's lesson before it costs anything)
	const bool bWeek1 = M->IsFreeform() && M->Freeform && S47Dread30::Week(FS47FreeformSession::NightOf(M->Freeform->Clock())) < GaspHeardFromWeek;
	const double Reach = bWeek1 ? 0.0 : O.Kind == EKind::Gasp ? 3.5 : O.Kind == EKind::Breath && O.K > 0.75 ? 2.0 : 0.0;
	if (Reach > 0) { GHeardReach = Reach; GHeardUntil = GLastStep + 1.2; }
	if (O.Kind == EKind::Gasp) S47Rumble::Pulse(M, 0.3f, 0.18f, S47Rumble::Thump);
}

bool S47Breath::SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check = [&](bool bPass, const FString& Why) { Lines.Add(FString::Printf(TEXT("%s player breath: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), *Why)); bAll &= bPass; };
	// runs the model for Secs at 0.05 s steps; counts what it gives
	struct FTally { int32 N[5] = { 0, 0, 0, 0, 0 }; double Last = -1; double FirstGap = -1, LastGap = -1, Prev = -1; };
	const auto Run = [](FModel& Md, double Secs, const FIn& Base, FTally& T, double Clock0)
	{
		for (double S = 0; S < Secs - 1e-9; S += 0.05)
		{
			FIn In = Base; In.Dt = 0.05;
			const FOut O = Md.Step(In);
			if (O.Kind == EKind::None) continue;
			++T.N[int32(O.Kind)];
			const double Now = Clock0 + S;
			if (O.Kind == EKind::Breath) { if (T.Prev >= 0) { if (T.FirstGap < 0) T.FirstGap = Now - T.Prev; T.LastGap = Now - T.Prev; } T.Prev = Now; T.Last = Now; }
		}
	};
	{
		FModel Md; FTally T; FIn Walk; Walk.Strain = 0.2;
		Run(Md, 180, Walk, T, 0);
		FIn Stressed; Stressed.Strain = 0.8; Run(Md, 60, Stressed, T, 180);
		Check(T.N[1] + T.N[2] + T.N[3] + T.N[4] == 0, TEXT("never at rest: three minutes walking and a minute strained, no breath of its own (the strain's own breathing is FS47Stress's)"));
	}
	double CalmLast = 0;
	{
		FModel Md; FTally Running, After; FIn Run20; Run20.bRunning = true; FIn Rest;
		Run(Md, 20, Run20, Running, 0);
		Run(Md, 90, Rest, After, 20);
		CalmLast = After.Last - 20;
		Check(Running.N[1] >= 6, FString::Printf(TEXT("a 20 s run: %d breaths on the way"), Running.N[1]));
		Check(After.N[1] >= 6 && CalmLast >= 12 && CalmLast <= 30 && After.LastGap > After.FirstGap, FString::Printf(TEXT("after it the breath goes on %.0f s and slows (%.1f s between to %.1f s), then stops"), CalmLast, After.FirstGap, After.LastGap));
	}
	{
		FModel Md; FTally Running, After; FIn Run20; Run20.bRunning = true; FIn Rest; Rest.Strain = 0.7;
		Run(Md, 20, Run20, Running, 0);
		Run(Md, 90, Rest, After, 20);
		Check(After.Last - 20 > CalmLast + 5, FString::Printf(TEXT("strained, it takes longer to calm (%.0f s against %.0f)"), After.Last - 20, CalmLast));
	}
	{
		// a run, then into hiding while strained: held (silence), then out: one shaky exhale
		FModel Md; FTally Running, Held, Out; FIn Run10; Run10.bRunning = true; FIn Hide; Hide.bHidden = true; Hide.Strain = 0.6; FIn Leave; Leave.Strain = 0.6;
		Run(Md, 10, Run10, Running, 0);
		Run(Md, 8, Hide, Held, 10);
		const bool bHeld = Md.Holding();
		Run(Md, 0.1, Leave, Out, 18);
		Check(bHeld && Held.N[1] + Held.N[2] + Held.N[3] == 0 && Out.N[int32(EKind::Exhale)] == 1, TEXT("hidden and strained the breath is held (8 s, nothing); out, one shaky exhale"));
		// hidden, but calm and rested: nothing to hold
		FModel Calm; FTally C; FIn Hid; Hid.bHidden = true; Hid.Strain = 0.1;
		Run(Calm, 30, Hid, C, 0);
		Check(!Calm.Holding() && C.N[1] + C.N[2] + C.N[3] == 0, TEXT("hidden and calm: no hold, no sound"));
	}
	{
		// held too long: a gasp, then a rest before it can hold again
		FModel Md; FTally T; FIn Hide; Hide.bHidden = true; Hide.Strain = 0.9;
		Run(Md, HoldMax(0.9) + 0.5, Hide, T, 0);
		const bool bGasped = T.N[int32(EKind::Gasp)] == 1 && T.N[int32(EKind::Tremble)] == 1 && !Md.Holding() && Md.Rest > 0;
		FTally T2; Run(Md, 12, Hide, T2, 0);
		const bool bRested = !Md.Holding() && T2.N[int32(EKind::Breath)] >= 3;
		FTally T3; Run(Md, 4, Hide, T3, 0);
		Check(bGasped && bRested && Md.Holding() && HoldMax(0.9) < HoldMax(0.1), FString::Printf(TEXT("held %.1f s at full strain (%.1f calm): it trembles %.0f s before, then a gasp; breathing %.0f s before it can hold again"), HoldMax(0.9), HoldMax(0.1), WarnBefore, GaspRest));
	}
	{
		// in the truck or taken: nothing
		FModel Md; FTally T; FIn Away; Away.bAway = true; Away.bRunning = true; Away.bHidden = true; Away.Strain = 1;
		Run(Md, 30, Away, T, 0);
		Check(T.N[1] + T.N[2] + T.N[3] == 0 && !Md.Holding(), TEXT("in the truck or taken: no breath of its own"));
	}
	{
		// the sound: each kind rendered, heard at a modest level, never loud; silent outside it
		TSharedRef<FS47AudioContext> C = FS47AudioContext::Make(48000.f);
		TSharedRef<FS47AudioBuffer> Nz = C->CreateBuffer(1, 48000 * 2, 48000.f);
		FRandomStream R(47);
		for (int32 I = 0; I < Nz->Length(); ++I) Nz->GetChannelData(0)[I] = R.FRandRange(-1.f, 1.f);
		bool bOk = true;
		FString Says;
		for (EKind Kind : { EKind::Breath, EKind::Exhale, EKind::Gasp, EKind::Tremble })
		{
			TSharedPtr<FS47AudioNode> Dest = C->CreateGain(); Dest->Connect(C->Destination);
			Play(*C, Dest, Nz, Kind, 0.8, C->CurrentTime() + 0.05);
			TArray<float> Pcm; Pcm.SetNumZeroed(48000 * 3 * 2);
			C->Render(Pcm.GetData(), 48000 * 3, 2); C->Tick(3.0);
			double E = 0, Peak = 0; int32 Loud = -200; // (the loudest window's level; it starts below anything, not at 0 dB)
			for (int32 J = 0; J < 48000 * 3; ++J) { const double V = Pcm[J * 2]; E += V * V; Peak = FMath::Max(Peak, FMath::Abs(V)); }
			// the loudest 100 ms window
			for (int32 W = 0; W + 4800 <= 48000 * 3; W += 2400)
			{
				double Ew = 0; for (int32 J = W; J < W + 4800; ++J) Ew += double(Pcm[J * 2]) * Pcm[J * 2];
				Loud = FMath::Max(Loud, int32(10.0 * FMath::LogX(10.0, FMath::Max(Ew / 4800, 1e-20))));
			}
			TArray<float> Tail; Tail.SetNumZeroed(4800 * 2); C->Render(Tail.GetData(), 4800, 2); C->Tick(0.1);
			double TailE = 0; for (float V : Tail) TailE += double(V) * V;
			bOk &= FMath::IsFinite(E) && Peak < 0.5 && Loud >= (Kind == EKind::Tremble ? -55 : -40) && Loud <= (Kind == EKind::Tremble ? -28 : -16) && TailE == 0;
			Says += FString::Printf(TEXT(" %d dB (peak %.2f%s)"), Loud, Peak, TailE == 0 ? TEXT("") : TEXT(", tail not silent"));
			Dest->Disconnect();
		}
		Check(bOk, FString::Printf(TEXT("the made breath, exhale and gasp peak between -40 and -16 dBFS, the warning's tremble far under them (loudest 100 ms:%s), then silence"), *Says));
		C->Close();
	}
	return bAll;
}
