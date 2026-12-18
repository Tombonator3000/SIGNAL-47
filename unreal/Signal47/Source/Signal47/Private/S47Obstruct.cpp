// SOUND-MOOD-20261203 (sound audit items 1, 5, 10; owner, 2 Dec night: "sound, light and shadows must carry the horror mood"):
// walls between the ears and a placed sound (s47.audio.Obstruct), the dead air's gates (s47.audio.DeadAir; the plan is
// FS47Soundscape's), the ambience ducked under loud effects and speech (s47.audio.DynMix), and their self test. See S47Audio.h.
#include "S47Audio.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Actor.h"
#include "Engine/Brush.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "S47Breath.h"
#include "S47Soundscape.h"
#include "S47Three.h"
#include <limits>

namespace S47ObstructLocal
{
	TAutoConsoleVariable<int32> CvObstruct(TEXT("s47.audio.Obstruct"), 1,
		TEXT("SOUND-MOOD-20261203 (sound audit 1): 1 (default) a placed sound behind a wall or a shut door is dark and quiet (800 Hz, -8 dB), one with furniture in the way a little duller (3.5 kHz, -3 dB): two line traces from the ears, re-tested every 0.2 s, at most 8 a frame, glided. 0: no chain, every placed sound as clear as in the open (as before)."));
	TAutoConsoleVariable<int32> CvDeadAir(TEXT("s47.audio.DeadAir"), 1,
		TEXT("SOUND-MOOD-20261203 (sound audit 5): 1 (default) once or twice a week from week 2 everything drops to nothing for 6-15 s, the room tone, the fridge, the tubes and the night with it, for no reason and with nothing after it (never in danger, under speech, while driving or on a barred night). 0: never (as before)."));
	TAutoConsoleVariable<int32> CvDynMix(TEXT("s47.audio.DynMix"), 1,
		TEXT("SOUND-MOOD-20261203 (sound audit 10): 1 (default) loud effects and the low booms duck the ambience up to 6 dB under them (a sidechain from the levels the game already knows, released over 0.6 s), and speech holds it 3 dB down: the scares stand out of the night. 0: no ducking (as before). (The beds' compressor, -12 dB 8:1 with a 30 dB knee, is nearly transparent and is left as it is.)"));
	// a hit that walls a sound off: something seen (not an invisible blocker or a trigger), not foliage, not a vehicle (the truck,
	// the cars: a sound behind the truck is not behind a wall), not a brush volume
	bool IsWall(const FHitResult& H)
	{
		const UPrimitiveComponent* C = H.GetComponent();
		if (!C || !C->IsVisible() || C->bHiddenInGame) return false;
		if (C->IsA<UInstancedStaticMeshComponent>() && C->GetClass()->GetName().Contains(TEXT("Foliage"))) return false;
		if (const AActor* Act = C->GetOwner())
		{
			if (Act->IsA<ABrush>() || Act->IsHidden()) return false;
			const FString N = Act->GetClass()->GetName();
			for (const TCHAR* V : { TEXT("Truck"), TEXT("Vehicle"), TEXT("Car"), TEXT("Jeep"), TEXT("Van"), TEXT("Foliage") }) if (N.Contains(V)) return false;
		}
		return true;
	}
	double DbToLin(double Db) { return FMath::Pow(10.0, Db / 20.0); }
	constexpr double WallCut = 800.0, WallDb = -8.0, PartCut = 3500.0, PartDb = -3.0, Open = 24000.0;
}

bool US47Audio::ObstructOn() { return S47ObstructLocal::CvObstruct.GetValueOnGameThread() != 0; }
bool US47Audio::DeadAirOn() { return S47ObstructLocal::CvDeadAir.GetValueOnGameThread() != 0; }
bool US47Audio::DynMixOn() { return S47ObstructLocal::CvDynMix.GetValueOnGameThread() != 0; }

// ---------- the walls ----------

US47Audio::FObstructLook US47Audio::ObstructFor(int32 RaysBlocked)
{
	using namespace S47ObstructLocal;
	FObstructLook L;
	if (RaysBlocked >= 2) { L.Cut = float(WallCut); L.Gain = float(DbToLin(WallDb)); }
	else if (RaysBlocked == 1) { L.Cut = float(PartCut); L.Gain = float(DbToLin(PartDb)); }
	else { L.Cut = float(Open); L.Gain = 1.f; }
	return L;
}

int32 US47Audio::ProbeRays(const FVector& At)
{
	const double D = FVector::Dist(At, Ear);
	if (!FMath::IsFinite(D) || D < ObstructNear || D > ObstructReach) return -1;
	if (ObstructProbe) return FMath::Clamp(ObstructProbe(Ear, At), 0, 2);
	UWorld* W = World.Get();
	if (!W) return -1;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Obstruct), true);
	if (APlayerController* PC = W->GetFirstPlayerController()) if (APawn* Pawn = PC->GetPawn()) Q.AddIgnoredActor(Pawn);
	// the building only: static and dynamic world geometry (a shut door is a moving mesh), every hit along the ray, and the first that
	// is a wall counts (S47ObstructLocal::IsWall: not hidden blockers, foliage, the truck or another vehicle)
	const FCollisionObjectQueryParams Types(ECC_TO_BITFIELD(ECC_WorldStatic) | ECC_TO_BITFIELD(ECC_WorldDynamic));
	const FVector Dir = (At - Ear) / D;
	// (from a little in front of the head to a little short of the source: a sound sitting in its own prop is not walled by it)
	const double From = 0.15, To = FMath::Max(From + 0.1, D - ObstructEndSlack);
	int32 N = 0;
	TArray<FHitResult> Hits;
	for (int32 R = 0; R < 2; ++R)
	{
		const FVector Up(0, R ? ObstructRise : 0.0, 0);
		Hits.Reset();
		W->LineTraceMultiByObjectType(Hits, S47Three::ToUE(Ear + Up + Dir * From), S47Three::ToUE(Ear + Up + Dir * To), Types, Q);
		for (const FHitResult& H : Hits) if (S47ObstructLocal::IsWall(H)) { ++N; break; }
	}
	return N;
}

void US47Audio::AttachObstruct(const TSharedRef<FS47PannerNode>& P, const FVector& At, TSharedPtr<FS47AudioNode>& Dest)
{
	if (!Ctx.IsValid() || !Dest.IsValid()) return;
	// (the caller holds the context's lock: the graph is built in one piece)
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Q.SetValue(-3.0); // (Q in dB: -3 is the flat Butterworth, no bump at the cut)
	auto G = Ctx->CreateGain();
	Lp->Connect(G); G->Connect(Dest);
	FObs O; O.P = P; O.Lp = Lp; O.G = G; O.At = At; O.Next = ObsClock + ObstructRetest;
	// the first look: traced now while the frame's budget lasts; else the nearest known source's, tested again soon
	int32 Rays = -1;
	if (Space == TEXT("cab")) Rays = 0; // (in the truck the cab muffles; nothing traced)
	else if (ObsBudget >= 2) { Rays = ProbeRays(At); if (Rays >= 0) ObsBudget -= 2; } // (the frame's one budget, shared with the re-tests)
	if (Rays < 0 && Space != TEXT("cab") && FVector::Dist(At, Ear) >= ObstructNear)
	{
		double Best = 2.0;
		for (const FObs& K : Obs) if (const double Dk = FVector::Dist(K.At, At); Dk < Best) { Best = Dk; Rays = K.Rays; }
		O.Next = ObsClock;
	}
	ApplyObstruct(O, FMath::Max(0, Rays), true);
	Obs.Add(O);
	Dest = Lp;
}

void US47Audio::ApplyObstruct(FObs& O, int32 Rays, bool bNow)
{
	if (!bNow && Rays == O.Rays) return;
	O.Rays = int8(Rays);
	const TSharedPtr<FS47BiquadFilterNode> Lp = O.Lp.Pin();
	const TSharedPtr<FS47GainNode> G = O.G.Pin();
	if (!Lp.IsValid() || !G.IsValid() || !Ctx.IsValid()) return;
	const FObstructLook L = ObstructFor(Rays);
	FS47AudioContext::FBatch Batch(*Ctx);
	if (bNow) { Lp->Frequency.SetValue(L.Cut); G->Gain.SetValue(L.Gain); return; }
	// glided (the coefficients follow per frame while it moves), and set exactly once it has arrived: never a click, open is open
	const double T = Ctx->CurrentTime(), Done = T + 10.0 * ObstructTau;
	Lp->Frequency.CancelAndHoldAtTime(T); Lp->Frequency.SetTargetAtTime(L.Cut, T, ObstructTau); Lp->Frequency.SetValueAtTime(L.Cut, Done);
	G->Gain.CancelAndHoldAtTime(T); G->Gain.SetTargetAtTime(L.Gain, T, ObstructTau); G->Gain.SetValueAtTime(L.Gain, Done);
}

void US47Audio::StepObstruct(double Dt)
{
	ObsBudget = ObstructTracesPerTick;
	if (!Ctx.IsValid() || !FMath::IsFinite(Dt) || Dt < 0) return;
	ObsClock += FMath::Min(Dt, 1.0);
	// DynMix: the ambience a little under speech (renewed while it lasts)
	if (DynMixOn() && (SpeechDuckIn -= Dt) <= 0) { SpeechDuckIn = 0.25; if (SpeechNow()) DuckAmb(DuckSpeechDb, 0.5); }
	Obs.RemoveAllSwap([](const FObs& O) { return !O.P.IsValid() || !O.Lp.IsValid() || !O.G.IsValid(); });
	if (Obs.IsEmpty()) return;
	const bool bOn = ObstructTest >= 0 ? ObstructTest != 0 : ObstructOn();
	// round robin from where the last frame stopped; each source again after ObstructRetest, as the budget allows
	for (int32 Seen = 0; Seen < Obs.Num() && ObsBudget >= 2; ++Seen)
	{
		ObsCursor = ObsCursor % Obs.Num();
		FObs& O = Obs[ObsCursor++];
		if (O.Next > ObsClock) continue;
		O.Next = ObsClock + ObstructRetest;
		if (!bOn || Space == TEXT("cab")) { ApplyObstruct(O, 0, false); continue; } // (switched off live, or in the truck: the cab's own muffling)
		if (const TSharedPtr<FS47PannerNode> P = O.P.Pin()) // (a moving source: traced from where it is now)
		{
			const FVector Now(P->PositionX.Value(), P->PositionY.Value(), P->PositionZ.Value());
			if (Now.ContainsNaN() == false) O.At = Now;
		}
		const int32 Rays = ProbeRays(O.At);
		if (Rays >= 0) ObsBudget -= 2;
		ApplyObstruct(O, FMath::Max(0, Rays), false);
	}
}

// ---------- the dead air ----------

void US47Audio::DeadAir(double Seconds)
{
	if (!Ctx.IsValid() || !AirAmb.IsValid() || !AirSfx.IsValid()) return;
	const double S = FMath::Clamp(FMath::IsFinite(Seconds) ? Seconds : 8.0, DeadAirMin, DeadAirMax);
	FS47AudioContext::FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	for (FS47GainNode* G : { AirAmb.Get(), AirSfx.Get() })
	{
		// to nothing at once (50 ms: the ear hears a cut, not a click), held, then back as a room comes back: slowly
		G->Gain.CancelAndHoldAtTime(T);
		G->Gain.SetTargetAtTime(0.0, T, DeadAirDown);
		G->Gain.SetTargetAtTime(1.0, T + S, DeadAirBack);
		G->Gain.SetValueAtTime(1.0, T + S + 10.0 * DeadAirBack);
	}
	DeadUntil = T + S;
}

void US47Audio::EndDeadAir(double Tau)
{
	if (!InDeadAir()) return;
	FS47AudioContext::FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime(), K = FMath::Clamp(FMath::IsFinite(Tau) ? Tau : 0.4, 0.02, 3.0);
	for (FS47GainNode* G : { AirAmb.Get(), AirSfx.Get() })
	{
		G->Gain.CancelAndHoldAtTime(T); G->Gain.SetTargetAtTime(1.0, T, K); G->Gain.SetValueAtTime(1.0, T + 10.0 * K);
	}
	DeadUntil = -1.0;
}

bool US47Audio::InDeadAir() const { return Ctx.IsValid() && DeadUntil > Ctx->CurrentTime(); }

bool US47Audio::SpeechNow() const
{
	if (PhonePlaying()) return true;
	if (Cab.Talk.IsValid() && Cab.Talk->Gain.Value() > 0.05) return true;
	if (RadioNodes.Voice.IsValid() && RadioNodes.Voice->Gain.Value() > 0.02) return true;
	return false;
}

// ---------- the mix ----------

double US47Audio::DuckDbFor(double PeakAtEar)
{
	if (!FMath::IsFinite(PeakAtEar) || PeakAtEar <= DuckFrom) return 0.0;
	return -FMath::Min(DuckMost, 0.75 * 20.0 * FMath::LogX(10.0, PeakAtEar / DuckFrom));
}

void US47Audio::DuckAmb(double Db, double Hold)
{
	if (!Ctx.IsValid() || !AmbDuck.IsValid() || !FMath::IsFinite(Db) || !FMath::IsFinite(Hold)) return;
	Db = FMath::Clamp(Db, -DuckMost, 0.0);
	if (Db > -0.1) return;
	const double T = Ctx->CurrentTime();
	const bool bActive = AmbDuckUntil > T;
	if (bActive && Db >= AmbDuckDb && T + Hold <= AmbDuckUntil) return; // (a deeper, longer one is on)
	const double Deep = bActive ? FMath::Min(Db, AmbDuckDb) : Db, Until = FMath::Max(AmbDuckUntil, T + FMath::Clamp(Hold, 0.05, 10.0));
	FS47AudioContext::FBatch Batch(*Ctx);
	FS47AudioParam& G = AmbDuck->Gain;
	G.CancelAndHoldAtTime(T);
	G.SetTargetAtTime(S47ObstructLocal::DbToLin(Deep), T, 0.03);
	G.SetTargetAtTime(1.0, Until, 0.6);
	G.SetValueAtTime(1.0, Until + 6.0);
	AmbDuckDb = Deep; AmbDuckUntil = Until;
}

float US47Audio::BufferPeak(const TSharedPtr<FS47AudioBuffer>& B)
{
	if (!B.IsValid()) return 0.f;
	if (const FPeak* P = PeakOf.Find(B.Get()); P && P->Buf.Pin() == B) return P->Peak; // (a freed buffer's address reused: measured again)
	float Peak = 0.f;
	const int32 N = B->Length(), Stride = FMath::Max(1, N / 200000); // (a long recording read sparsely: its loudness, not its exact peak)
	for (int32 C = 0; C < B->NumberOfChannels(); ++C)
	{
		const float* D = B->GetChannelData(C);
		for (int32 I = 0; I < N; I += Stride) Peak = FMath::Max(Peak, FMath::Abs(D[I]));
	}
	if (PeakOf.Num() > 4096) PeakOf.Reset();
	PeakOf.Add(B.Get(), FPeak{ B, Peak });
	return Peak;
}

void US47Audio::DuckForSfx(const TSharedPtr<FS47AudioBuffer>& B, const FS47Sound& O)
{
	// effects only (not the music, the radios or the ambience's own), and not the beds that loop
	if (O.bLoop || O.DestNode.IsValid() || !(O.Dest.IsEmpty() || O.Dest == TEXT("sfx") || O.Dest == TEXT("outdoor")) || !B.IsValid()) return;
	double Peak = BufferPeak(B) * FMath::Max(0.f, O.Gain);
	if (O.At) Peak *= FS47PannerNode::DistanceGain(ES47DistanceModel::Inverse, FVector::Dist(*O.At, Ear), 1.2, 60, 1.2);
	if (O.Dest == TEXT("outdoor")) Peak *= 0.5;
	const double Db = DuckDbFor(Peak);
	if (Db >= 0) return;
	DuckAmb(Db, FMath::Max(0.f, O.When) + FMath::Min(2.5, (O.Dur ? double(*O.Dur) : B->Duration()) / FMath::Max(0.1, double(O.Rate))));
}

// ---------- the self test (offline renders) ----------

bool US47Audio::MoodSelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check = [&](bool bPass, const FString& Why) { Lines.Add(FString::Printf(TEXT("%s sound mood: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), *Why)); bAll &= bPass; };
	const auto Db = [](double A, double B) { return 20.0 * FMath::LogX(10.0, FMath::Max(A, 1e-12) / FMath::Max(B, 1e-12)); };

	// ---- 10: the compressor's curve, pure. The audit read the beds' compressor (FS47SoundMixer, -12 dB 8:1) as what flattens the
	// mix; with the node's 30 dB knee it hardly works under 0 dBFS, so it is left as it is and the dynamics come from the duck ----
	{
		const auto Out = [](double InDb)
		{
			const double X = FMath::Pow(10.0, InDb / 20.0);
			return 20.0 * FMath::LogX(10.0, FS47DynamicsCompressorNode::Curve(X, -12.0, 30.0, 8.0) * FS47DynamicsCompressorNode::Makeup(-12.0, 30.0, 8.0));
		};
		double Worst = 0;
		for (double In = -40; In <= -2; In += 2) Worst = FMath::Max(Worst, FMath::Abs((Out(In) - Out(-40)) - (In + 40)));
		Check(Worst < 1.5, FString::Printf(TEXT("dyn mix: the beds' compressor keeps quiet to loud (-40 to -2 dBFS) within %.2f dB of the input's swing: nothing flattened there"), Worst));
		Check(DuckDbFor(0.1) == 0.0 && DuckDbFor(DuckFrom) == 0.0 && DuckDbFor(0.5) < -3.0 && DuckDbFor(4.0) == -DuckMost && DuckDbFor(std::numeric_limits<double>::quiet_NaN()) == 0.0,
			TEXT("dyn mix: only an effect louder than a quarter at the ears ducks the ambience, at most 6 dB"));
	}
	// ---- 1: the walls, pure ----
	{
		const FObstructLook O = ObstructFor(0), P = ObstructFor(1), W = ObstructFor(2);
		Check(O.Gain == 1.f && O.Cut >= 24000.f && W.Cut <= 900.f && Db(1.0, W.Gain) >= 7.5 && P.Cut > W.Cut && P.Gain > W.Gain && P.Gain < 1.f,
			TEXT("obstruct: open untouched; furniture in the way a little dull; behind a wall 800 Hz and -8 dB"));
	}
	US47Audio* A = NewObject<US47Audio>(GetTransientPackage());
	A->Unlock(false, false);
	if (!A->Ctx.IsValid()) { Check(false, TEXT("an offline audio")); return bAll; }
	FS47AudioContext& C = *A->Ctx;
	TArray<float> Pcm; Pcm.SetNumZeroed(4800 * 2);
	const auto Run = [&](double Secs, TArray<float>* Keep)
	{
		for (double T = 0; T < Secs - 1e-9; T += 0.1)
		{
			C.Render(Pcm.GetData(), 4800, 2); C.Tick(0.1);
			if (Keep) for (int32 J = 0; J < 4800; ++J) Keep->Add(Pcm[J * 2] + Pcm[J * 2 + 1]);
		}
	};
	const auto RmsOf = [](const TArray<float>& K) { double E = 0; for (float V : K) E += double(V) * V; return FMath::Sqrt(E / FMath::Max(1, K.Num())); };
	const auto HfOf = [](const TArray<float>& K) { double E = 0; for (int32 J = 1; J < K.Num(); ++J) { const double D = double(K[J]) - K[J - 1]; E += D * D; } return FMath::Sqrt(E / FMath::Max(1, K.Num())); };
	{
		TSharedRef<FS47AudioBuffer> W = C.CreateBuffer(1, 48000, C.SampleRate);
		FRandomStream R(4711);
		for (int32 I = 0; I < W->Length(); ++I) W->GetChannelData(0)[I] = R.FRandRange(-1.f, 1.f);
		A->Buf.Add(TEXT("t:white"), W);
	}
	A->Listener(FVector::ZeroVector, FVector(0, 0, -1), FVector(0, 1, 0));
	// ---- 1: the walls, rendered: the same noise 3 m ahead, open, behind a wall, and with the switch off ----
	{
		int32 Walls = 0, Probes = 0;
		A->ObstructProbe = [&Walls, &Probes](const FVector&, const FVector&) { ++Probes; return Walls; };
		const auto Heard = [&](int32 InWalls, int8 Switch, double& OutHf)
		{
			Walls = InWalls; A->ObstructTest = Switch; A->ObsBudget = ObstructTracesPerTick;
			FS47Sound O; O.At = FVector(0, 0, -3); O.Gain = 0.4f; O.Dur = 0.5f;
			A->Sfx(TEXT("t:white"), O);
			TArray<float> K; Run(0.5, &K);
			K.RemoveAt(0, 2400); // (the filter's start)
			OutHf = HfOf(K);
			return RmsOf(K);
		};
		double HfOpen = 0, HfWall = 0, HfOff = 0;
		const int32 Before = A->ObstructLive();
		const double Open = Heard(0, 1, HfOpen), Wall = Heard(2, 1, HfWall);
		const int32 Tracked = A->ObstructLive() - Before;
		const double Off = Heard(2, 0, HfOff);
		Check(Tracked == 2 && Db(HfOpen, HfWall) >= 12.0 && Db(Open, Wall) >= 6.0,
			FString::Printf(TEXT("obstruct: behind a wall the noise loses %.1f dB of its top (at least 12) and %.1f dB of level (at least 6)"), Db(HfOpen, HfWall), Db(Open, Wall)));
		Check(FMath::Abs(Db(Open, Off)) < 0.1 && FMath::Abs(Db(HfOpen, HfOff)) < 0.1, TEXT("obstruct: open sounds as with the switch off (the chain is transparent); off, a wall changes nothing (as before)"));
		// a bed that keeps playing: the wall comes between (a door shut), it glides down; the budget holds the traces a frame
		A->ObstructTest = 1; Walls = 0;
		FS47Sound L; L.At = FVector(2, 0, -4); L.Gain = 0.3f; L.bLoop = true;
		FS47Play Bed = A->Sfx(TEXT("t:white"), L);
		TArray<FS47Play> Many;
		for (int32 I = 0; I < 20; ++I) { FS47Sound M2 = L; M2.At = FVector(-6 + I * 0.6, 0, -5); M2.Gain = 0.f; Many.Add(A->Sfx(TEXT("t:white"), M2)); }
		Run(0.3, nullptr);
		TArray<float> K0; Run(0.3, &K0);
		Walls = 2; Probes = 0;
		A->StepObstruct(0.25);
		const int32 OneFrame = Probes;
		TArray<float> Glide; Run(0.1, &Glide);
		for (int32 F = 0; F < 12; ++F) { A->StepObstruct(0.05); Run(0.05, nullptr); }
		TArray<float> K1; Run(0.3, &K1);
		double Jump = 0; for (int32 J = 1; J < Glide.Num(); ++J) Jump = FMath::Max(Jump, FMath::Abs(double(Glide[J]) - Glide[J - 1]));
		double Ref = 0; for (int32 J = 1; J < K0.Num(); ++J) Ref = FMath::Max(Ref, FMath::Abs(double(K0[J]) - K0[J - 1]));
		Check(OneFrame <= ObstructTracesPerTick / 2 && OneFrame > 0, FString::Printf(TEXT("obstruct: %d sources tested in one frame (at most %d: the trace budget)"), OneFrame, ObstructTracesPerTick / 2));
		Check(Db(RmsOf(K0), RmsOf(K1)) >= 6.0 && Jump <= Ref * 1.05, FString::Printf(TEXT("obstruct: a door shut on a playing bed takes %.1f dB off it, gliding (no step larger than the noise's own)"), Db(RmsOf(K0), RmsOf(K1))));
		{ FS47AudioContext::FBatch Batch(C); if (Bed) Bed.Src->Stop(C.CurrentTime()); for (const FS47Play& P : Many) if (P) P.Src->Stop(C.CurrentTime()); }
		Bed = FS47Play(); Many.Reset();
		Run(0.3, nullptr);
		A->StepObstruct(0.1);
		Check(A->ObstructLive() == 0, TEXT("obstruct: a source that has ended is forgotten"));
		A->ObstructProbe = nullptr; A->ObstructTest = -1;
	}
	// ---- 10: the duck, rendered ----
	{
		auto O = A->NoiseSrc(); auto G = C.CreateGain();
		{ FS47AudioContext::FBatch Batch(C); G->Gain.SetValue(0.1); O->Connect(G); G->Connect(A->Amb); O->Start(C.CurrentTime()); }
		Run(0.3, nullptr);
		TArray<float> K; Run(0.3, &K); const double Bed = RmsOf(K);
		A->DuckAmb(DuckDbFor(1.0), 0.6);
		Run(0.2, nullptr); K.Reset(); Run(0.3, &K); const double Under = RmsOf(K);
		Run(4.0, nullptr); K.Reset(); Run(0.3, &K); const double Back = RmsOf(K);
		Check(Db(Bed, Under) >= 4.0 && FMath::Abs(Db(Bed, Back)) < 0.5, FString::Printf(TEXT("dyn mix: a loud effect ducks the ambience %.1f dB, and it comes back"), Db(Bed, Under)));
		{ FS47AudioContext::FBatch Batch(C); O->Stop(C.CurrentTime()); }
		Check(!A->SpeechNow(), TEXT("dyn mix: no speech in an offline audio"));
	}
	// ---- 5: the dead air, rendered: the beds go, the player's own effects stay ----
	{
		A->StartRoomTone();
		auto Hum = A->NoiseSrc(); auto Hg = C.CreateGain();
		TSharedPtr<FS47AudioNode> Tube = A->Spatial(FVector(1, 0, -2), 1.f);
		{ FS47AudioContext::FBatch Batch(C); Hg->Gain.SetValue(0.15); Hum->Connect(Hg); Hg->Connect(Tube); Hum->Start(C.CurrentTime()); }
		auto Mo = C.CreateOscillator(); { FS47AudioContext::FBatch Batch(C); Mo->Frequency.SetValue(110); Mo->Connect(A->Music); Mo->Start(C.CurrentTime()); }
		Run(5.0, nullptr);
		TArray<float> K; Run(0.5, &K); const double Bed = RmsOf(K);
		A->DeadAir(8.0);
		Run(0.6, nullptr); K.Reset(); Run(0.5, &K); const double Dead = RmsOf(K);
		const bool bIn = A->InDeadAir();
		// a step of the player's own (unplaced, the effects bus) is still heard in it
		FS47Sound S; S.Gain = 0.3f; S.Dur = 0.2f; A->Sfx(TEXT("t:white"), S);
		K.Reset(); Run(0.2, &K); const double Step = RmsOf(K);
		Run(14.0, nullptr); K.Reset(); Run(0.5, &K); const double Back = RmsOf(K);
		Check(Bed > 1e-3 && Db(Bed, Dead) >= 30.0 && bIn, FString::Printf(TEXT("dead air: room tone, a tube's hum and the music drop %.1f dB (at least 30)"), Db(Bed, Dead)));
		Check(Db(Step, Dead) >= 20.0 && !A->InDeadAir() && FMath::Abs(Db(Bed, Back)) < 1.0, TEXT("dead air: the player's own step is heard in it; afterwards everything is back"));
		A->DeadAir(30.0); Run(0.5, nullptr); A->EndDeadAir(0.1); Run(1.5, nullptr);
		Check(!A->InDeadAir() && A->AirAmb->Gain.Value() > 0.99 && A->AirSfx->Gain.Value() > 0.99, TEXT("dead air: held to 15 s at most, and broken off at once when something real comes"));
		{ FS47AudioContext::FBatch Batch(C); Hum->Stop(C.CurrentTime()); Mo->Stop(C.CurrentTime()); }
	}
	A->StopHums();
	A->Ctx->Close();
	bAll &= FS47Soundscape::DeadAirSelfTest(Lines);
	bAll &= S47Breath::SelfTest(Lines);
	return bAll;
}
