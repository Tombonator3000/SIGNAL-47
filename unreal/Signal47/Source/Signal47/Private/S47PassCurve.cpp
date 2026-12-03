// PASS-CURVE-20261203: the lamps and the insects on one curve as a craft passes (S47PassCurve.h).
#include "S47PassCurve.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47LampLift.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "Components/LocalLightComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "UObject/UObjectIterator.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47PassCurve, Log, All);

namespace S47PassCurveLocal
{
	TAutoConsoleVariable<int32> CvPassCurve(TEXT("s47.night.PassCurve"), 1,
		TEXT("PASS-CURVE-20261203 (NattForNatt PLAN item 6, «Lys og lyd på samme kurve»): 1 as a real craft passes (the weekly pass, the close pass over the station, the highway's craft, the craft over the dying truck), one curve K from its horizontal distance to the player (0 at 400 m, 1 at 60 m, up in 1 s, down in 3 s) takes the exterior lamps within 150 m down to about 20 % (a slight brownout flicker above K 0.7) and the crickets down to silence together, and gives both back exactly. One log line per pass. 0: exactly as before. Read each frame."));

	constexpr double DevSide = 30., DevSpeed = 18., DevHalf = 25.; // the F10 pass: 30 m to the side at 18 m/s, 450 m out at its start
	constexpr double ScanEvery = 2.;                               // seconds between looks for the lamps in the world while a pass is on

	struct FState
	{
		double K = 0, T = 0, Age = 0, Peak = 0, Scale = 1, LowestScale = 1, InsectMin = 1, LastGain = 1, DevT = -1, ScanAt = -1;
		bool bActive = false, bLampsOn = false, bInsectTouched = false;
		FString Id, LastLine;
		int32 LampsMax = 0, Passes = 0;
		FVector EyeUE = FVector::ZeroVector;
		TWeakObjectPtr<UWorld> World;
		TWeakPtr<FS47Ambience> Amb;
		TMap<TWeakObjectPtr<ULocalLightComponent>, S47PassCurve::FHeld> Held;
		TArray<TWeakObjectPtr<ULocalLightComponent>> Known;
		FDelegateHandle Hook;
	};
	FState& G() { static FState S; return S; }

	void GiveBackLamps()
	{
		FState& S = G();
		for (const TPair<TWeakObjectPtr<ULocalLightComponent>, S47PassCurve::FHeld>& Each : S.Held)
			if (ULocalLightComponent* L = Each.Key.Get())
			{
				const float Was = S47PassCurve::GiveBack(Each.Value, L->Intensity);
				if (Was != L->Intensity) L->SetIntensity(Was);
			}
		S.Held.Reset();
	}

	void GiveBackInsects()
	{
		FState& S = G();
		if (S.bInsectTouched) if (const TSharedPtr<FS47Ambience> A = S.Amb.Pin()) A->SetInsects(1., 0.);
		S.bInsectTouched = false; S.LastGain = 1; S.Amb.Reset();
	}

	void EndPass(bool bCut)
	{
		FState& S = G();
		if (S.bActive)
		{
			++S.Passes;
			S.LastLine = FString::Printf(TEXT("%s peak K %.2f, %.1f s, %d lamps within %.0f m (lowest %.0f %%), insects down to %.0f %%%s"),
				S.Id.IsEmpty() ? TEXT("?") : *S.Id, S.Peak, S.Age, S.LampsMax, S47PassCurve::LampReachM, 100. * S.LowestScale, 100. * S.InsectMin, bCut ? TEXT(", cut short") : TEXT(""));
			UE_LOG(LogS47PassCurve, Display, TEXT("S47: pass curve %s"), *S.LastLine);
		}
		GiveBackLamps();
		GiveBackInsects();
		S.bActive = false; S.bLampsOn = false; S.K = 0; S.Scale = 1; S.Known.Reset(); S.ScanAt = -1;
	}

	// After every actor has ticked (the lamps' owners set them in their own ticks): the lamps in the reach at the curve, the rest given back.
	void ApplyLamps(UWorld* World, ELevelTick, float)
	{
		FState& S = G();
		if (!S.bLampsOn || !World || World != S.World.Get()) return;
		const double Now = FPlatformTime::Seconds();
		if (S.ScanAt < 0 || Now - S.ScanAt >= ScanEvery)
		{
			S.ScanAt = Now;
			S.Known.Reset();
			for (TObjectIterator<ULocalLightComponent> It; It; ++It)
				if (It->GetWorld() == World && !It->IsTemplate() && It->IsRegistered() && S47PassCurve::IsDrivenLamp(It->GetName(), It->ComponentTags, It->MaxDrawDistance > 0.f))
					S.Known.Add(*It);
		}
		const double Reach = S47PassCurve::LampReachM * 100.;
		TSet<TWeakObjectPtr<ULocalLightComponent>> Here;
		for (const TWeakObjectPtr<ULocalLightComponent>& W : S.Known)
		{
			ULocalLightComponent* L = W.Get();
			if (!L || FVector::Dist(L->GetComponentLocation(), S.EyeUE) >= Reach) continue;
			Here.Add(W);
			const bool bFirst = !S.Held.Contains(W);
			S47PassCurve::FHeld& H = S.Held.FindOrAdd(W);
			const float Want = S47PassCurve::Drive(H, bFirst, L->Intensity, S.Scale);
			if (Want != L->Intensity) L->SetIntensity(Want);
		}
		// out of the reach (the player drove on) or gone: given back
		TArray<TWeakObjectPtr<ULocalLightComponent>> Out;
		for (const TPair<TWeakObjectPtr<ULocalLightComponent>, S47PassCurve::FHeld>& Each : S.Held) if (!Here.Contains(Each.Key)) Out.Add(Each.Key);
		for (const TWeakObjectPtr<ULocalLightComponent>& W : Out)
		{
			if (ULocalLightComponent* L = W.Get())
			{
				const float Was = S47PassCurve::GiveBack(S.Held[W], L->Intensity);
				if (Was != L->Intensity) L->SetIntensity(Was);
			}
			S.Held.Remove(W);
		}
		S.LampsMax = FMath::Max(S.LampsMax, S.Held.Num());
	}
}

bool S47PassCurve::On() { return S47PassCurveLocal::CvPassCurve.GetValueOnGameThread() != 0; }

double S47PassCurve::TargetFor(double HorizontalM)
{
	if (!FMath::IsFinite(HorizontalM)) return 0;
	const double X = FMath::Clamp((FarM - HorizontalM) / (FarM - NearM), 0., 1.);
	return X * X * (3. - 2. * X);
}

double S47PassCurve::NextK(bool bOn, double K, double Target, double Dt)
{
	if (!bOn) return 0;
	if (!FMath::IsFinite(K)) K = 0;
	if (!FMath::IsFinite(Target)) Target = 0;
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	Target = FMath::Clamp(Target, 0., 1.);
	K = Target > K ? FMath::Min(Target, K + Dt / AttackS) : FMath::Max(Target, K - Dt / ReleaseS);
	return FMath::Clamp(K, 0., 1.);
}

double S47PassCurve::LampScale(double K, double T)
{
	if (!(K > 0)) return 1;
	K = FMath::Min(K, 1.);
	const double Level = 1. - (1. - LampFloor) * K;
	// the brownout: the supply sags in short irregular dips, the same for every lamp on the line
	const double X = FMath::Clamp((K - FlickerFrom) / (1. - FlickerFrom), 0., 1.);
	const double Depth = FlickerDepth * X * X * (3. - 2. * X);
	const double Dip = FMath::Max(0., FMath::Sin(2. * UE_DOUBLE_PI * 7.3 * T)) * FMath::Max(0., FMath::Sin(2. * UE_DOUBLE_PI * 1.13 * T + 1.7));
	return Level * (1. - Depth * Dip);
}

double S47PassCurve::InsectGain(double K) { return 1. - FMath::Clamp(FMath::IsFinite(K) ? K : 0., 0., 1.); }

bool S47PassCurve::IsCraftSource(const FString& OmenId)
{
	return OmenId == TEXT("ufo:craft") || OmenId == TEXT("director:close_pass") || OmenId == TEXT("highway") || OmenId == TEXT("ufo:car");
}

bool S47PassCurve::IsDrivenLamp(const FString& Name, const TArray<FName>& Tags, bool bInterior)
{
	const S47LampLift::EKind Kind = S47LampLift::KindOf(Name, Tags, false, bInterior);
	if (Kind != S47LampLift::EKind::Street && Kind != S47LampLift::EKind::Wall) return false;
	// the barn's bulb and the old house's room are indoors; the farm's yard lamp is the farm's one exterior lamp
	if (Name.StartsWith(TEXT("S47FarmLight")) && !Name.StartsWith(TEXT("S47FarmLightYard"))) return false;
	return true;
}

float S47PassCurve::Drive(FHeld& H, bool bFirst, float Current, double Scale)
{
	if (bFirst || Current != H.Written) H.Base = Current;
	H.Written = Scale >= 1. ? H.Base : float(double(H.Base) * FMath::Max(0., Scale));
	return H.Written;
}

float S47PassCurve::GiveBack(const FHeld& H, float Current) { return Current == H.Written ? H.Base : Current; }

void S47PassCurve::Release(US47Main*)
{
	S47PassCurveLocal::EndPass(true);
	S47PassCurveLocal::G().DevT = -1;
}

double S47PassCurve::CurrentK() { return On() ? S47PassCurveLocal::G().K : 0.; }

void S47PassCurve::DevPass(US47Main*) { S47PassCurveLocal::G().DevT = 0; }

void S47PassCurve::Step(US47Main* M, double Dt)
{
	using namespace S47PassCurveLocal;
	FState& S = G();
	if (!On() || !M || !M->IsFreeform() || !M->Player || !M->Omen)
	{
		// the switch 0 or out of Freeform: given back once if anything was taken, then nothing read and nothing written
		if (S.bActive || S.Held.Num() || S.bInsectTouched) EndPass(true);
		S.DevT = -1;
		return;
	}
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	const FVector EyeUE = M->Player->EyeUE();
	const FVector Eye = S47Three::ToThree(EyeUE);
	double Target = 0;
	FString Best;
	for (const FS47OmenSource& Src : M->Omen->Sources())
	{
		if (!IsCraftSource(Src.Id)) continue;
		const double Flat = FVector2D(Src.At.X - Eye.X, Src.At.Z - Eye.Z).Size();
		const double Tk = TargetFor(Flat);
		if (Tk > Target || (Best.IsEmpty() && Tk >= Target)) { Target = Tk; Best = Src.Id; }
	}
	if (S.DevT >= 0)
	{
		S.DevT += Dt;
		if (S.DevT > 2. * DevHalf) S.DevT = -1;
		else
		{
			const double Along = DevSpeed * (S.DevT - DevHalf);
			const double Tk = TargetFor(FMath::Sqrt(DevSide * DevSide + Along * Along));
			if (Tk >= Target) { Target = Tk; Best = TEXT("dev:pass"); }
		}
	}
	const double NewK = NextK(true, S.K, Target, Dt);
	if (!S.bActive && NewK > 0)
	{
		S.bActive = true; S.Id = Best; S.Age = 0; S.Peak = 0; S.LampsMax = 0; S.LowestScale = 1; S.InsectMin = 1;
		S.Held.Reset(); S.Known.Reset(); S.ScanAt = -1;
		if (!S.Hook.IsValid()) S.Hook = FWorldDelegates::OnWorldPostActorTick.AddStatic(&ApplyLamps);
	}
	S.K = NewK;
	S.T += Dt;
	if (!S.bActive) return;
	S.Age += Dt;
	if (NewK > S.Peak) { S.Peak = NewK; if (!Best.IsEmpty()) S.Id = Best; }
	if (S.K <= 0) { EndPass(false); return; }
	// (a): the lamps, applied after every actor's tick (ApplyLamps)
	S.Scale = LampScale(S.K, S.T);
	S.LowestScale = FMath::Min(S.LowestScale, S.Scale);
	S.EyeUE = EyeUE; S.World = M->Player->GetWorld(); S.bLampsOn = true;
	// (b): the insects, on the same K
	if (M->Audio && M->Audio->Night.IsValid())
	{
		const TSharedPtr<FS47Ambience> Was = S.Amb.Pin();
		if (Was.IsValid() && Was != M->Audio->Night) { Was->SetInsects(1., 0.); S.bInsectTouched = false; S.LastGain = 1; }
		S.Amb = M->Audio->Night;
		const double Gain = InsectGain(S.K);
		if (!S.bInsectTouched || FMath::Abs(Gain - S.LastGain) > .002 || (Gain <= 0 && S.LastGain > 0))
		{
			M->Audio->Night->SetInsects(Gain, .05);
			S.LastGain = Gain; S.bInsectTouched = true;
		}
		S.InsectMin = FMath::Min(S.InsectMin, Gain);
	}
}

FString S47PassCurve::DevState()
{
	const S47PassCurveLocal::FState& S = S47PassCurveLocal::G();
	FString Line = FString::Printf(TEXT("pass curve %s: K %.2f%s, lamps %d held at %.0f %%, insects %.0f %%, %d passes"), On() ? TEXT("on") : TEXT("off (s47.night.PassCurve 0)"),
		S.K, S.bActive ? *FString::Printf(TEXT(" (%s, %.1f s, peak %.2f)"), *S.Id, S.Age, S.Peak) : TEXT(""), S.Held.Num(), 100. * S.Scale, 100. * S.LastGain, S.Passes);
	if (!S.LastLine.IsEmpty()) Line += TEXT("; last: ") + S.LastLine;
	return Line;
}

bool S47PassCurve::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&Lines, &bOk](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s pass curve: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	// the curve's ends
	{
		bool bMono = true;
		for (double D = 0; D < 500; D += 5) bMono &= TargetFor(D + 5) <= TargetFor(D);
		Check(TargetFor(FarM) == 0 && TargetFor(1000) == 0 && TargetFor(NearM) == 1 && TargetFor(0) == 1 && bMono && FMath::IsNearlyEqual(TargetFor((FarM + NearM) / 2), .5, 1e-9)
			&& TargetFor(TNumericLimits<double>::Max()) == 0, TEXT("0 at 400 m and beyond, 1 at 60 m and within, smoothstep between, never rising with distance"));
	}
	// attack and release
	{
		auto Run = [](double K0, double Target, double Secs) { double K = K0; for (int32 I = 0; I < FMath::RoundToInt(Secs * 60); ++I) K = NextK(true, K, Target, 1. / 60.); return K; };
		Check(FMath::IsNearlyEqual(Run(0, 1, .5), .5, 1e-6) && Run(0, 1, .95) < 1 && Run(0, 1, 1.02) == 1 && Run(0, .4, 2.) == .4, TEXT("up in about 1 s, and no further than the target"));
		Check(FMath::IsNearlyEqual(Run(1, 0, 1.5), .5, 1e-6) && Run(1, 0, 2.9) > 0 && Run(1, 0, 3.05) == 0 && Run(1, .3, 9) == .3, TEXT("down in about 3 s, to the target"));
		Check(NextK(false, .8, 1, .1) == 0 && NextK(true, .5, std::numeric_limits<double>::quiet_NaN(), .1) < .5 && NextK(true, .5, 1, -1) == .5, TEXT("off is 0 at once; bad numbers neither raise it nor run it backwards"));
	}
	// the lamps and the insects on the one K
	{
		bool bOne = true, bFloor = true, bSteady = true;
		for (double T = 0; T < 20; T += .013)
		{
			bOne &= LampScale(0, T) == 1;
			const double Lo = LampScale(1, T);
			bFloor &= Lo <= LampFloor + 1e-9 && Lo >= LampFloor * (1 - FlickerDepth) - 1e-9;
			bSteady &= LampScale(.6, T) == LampScale(.6, 0);
		}
		Check(bOne && bFloor && bSteady && FMath::IsNearlyEqual(LampScale(.5, 3.3), 1 - (1 - LampFloor) * .5, 1e-12),
			TEXT("lamps: exactly as set at K 0, about 20 % at K 1 with a slight brownout, steady below K 0.7"));
		Check(InsectGain(0) == 1 && InsectGain(1) == 0 && FMath::IsNearlyEqual(InsectGain(.25), .75, 1e-12), TEXT("insects: full at K 0, silent at K 1, on the same K"));
	}
	// the lamps held and given back exactly
	{
		FHeld H;
		const float A = Drive(H, true, 950.f, .5);
		const bool bHalf = A == 475.f && GiveBack(H, A) == 950.f;
		// the owner writes a new level mid-pass: that is the new base
		const float B = Drive(H, false, 900.f, .5);
		const bool bOwner = B == 450.f && GiveBack(H, B) == 900.f && GiveBack(H, 123.f) == 123.f;
		// not written since: the base stays (no compounding)
		const float C = Drive(H, false, B, .25);
		const bool bKeep = C == 225.f && GiveBack(H, C) == 900.f;
		// a lamp an owner keeps writing to its own value every frame
		FHeld F; bool bEvery = true; for (int32 I = 0; I < 30; ++I) { const float W = Drive(F, I == 0, 1234.5f, LampScale(1, I * .1)); bEvery &= W <= 1234.5f * LampFloor + 1e-3f; }
		bEvery &= GiveBack(F, F.Written) == 1234.5f;
		FHeld O; const bool bOff = Drive(O, true, 777.7f, 1.) == 777.7f && GiveBack(O, 777.7f) == 777.7f;
		Check(bHalf && bOwner && bKeep && bEvery && bOff, TEXT("each lamp given back exactly what its owner last set; an owner's new level taken as the base; scale 1 writes nothing new"));
	}
	// with nothing under way, a step without a session touches nothing (the switch 0 takes the same early way out)
	{
		const S47PassCurveLocal::FState& S = S47PassCurveLocal::G();
		if (!S.bActive && !S.bInsectTouched && S.Held.Num() == 0)
		{
			const int32 Passes = S.Passes; const FString Last = S.LastLine;
			Step(nullptr, 1.);
			Check(!S.bActive && S.Held.Num() == 0 && !S.bInsectTouched && S.Passes == Passes && S.LastLine == Last && S.K == 0, TEXT("off or out of a session: nothing read, nothing written"));
		}
	}
	// which sources and which lamps
	{
		Check(IsCraftSource(TEXT("ufo:craft")) && IsCraftSource(TEXT("director:close_pass")) && IsCraftSource(TEXT("highway")) && IsCraftSource(TEXT("ufo:car"))
			&& !IsCraftSource(TEXT("script:attention")) && !IsCraftSource(TEXT("dread:echo")) && !IsCraftSource(TEXT("dev")) && !IsCraftSource(TEXT("ufo:landing"))
			&& !IsCraftSource(TEXT("night:car_dies")) && !IsCraftSource(TEXT("director:farm_lights")) && !IsCraftSource(TEXT("director:flyover")) && !IsCraftSource(TEXT("ufo:saro")),
			TEXT("only the real crafts that pass: never a script's or the dread's cue, a far light, a landing or the window flood"));
		const TArray<FName> None;
		Check(IsDrivenLamp(TEXT("S47Exterior_Yard02"), None, false) && IsDrivenLamp(TEXT("S47Exterior_WestSouth"), None, false) && IsDrivenLamp(TEXT("S47FarmLightYardLight"), None, false)
			&& IsDrivenLamp(TEXT("S47Exterior_Caliche04"), None, false) && !IsDrivenLamp(TEXT("S47FarmLightBarnLight"), None, false) && !IsDrivenLamp(TEXT("S47FarmLightHouseLight"), None, false)
			&& !IsDrivenLamp(TEXT("PropLit3_0"), None, false) && !IsDrivenLamp(TEXT("SpotLightComponent_7"), { S47LampLift::HeadTag }, false)
			&& !IsDrivenLamp(TEXT("RectLightComponent_2"), { FName(TEXT("S47TownLight_feed_office_a")) }, true) && !IsDrivenLamp(TEXT("PointLightComponent_9"), None, false),
			TEXT("SARO's yard heads and wall packs, the farm's yard lamp, the town's heads; not the barn, the house, the gas canopy, rooms or headlights"));
	}
	return bOk;
}
