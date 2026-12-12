// PASS-CURVE-20261203: the lamps and the insects on one curve as a craft passes (S47PassCurve.h).
#include "S47PassCurve.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47LampLift.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47OneNear.h"
#include "S47FieldRadio.h"
#include "S47Gaze.h"
#include "S47Flow.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47Web.h"
#include "S47TownLevel.h"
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
		TEXT("PASS-CURVE-20261203 (NattForNatt PLAN item 6, «Lys og lyd på samme kurve»): 1 as a real craft passes (the weekly pass, the close pass over the station, the highway's craft, the craft over the dying truck), one curve K from its horizontal distance to the player (0 at 400 m, 1 at 60 m, up in 1 s, down in 3 s) takes the exterior lamps near the player (full within 120 m, none past 180 m) down to s47.near.PassFloor (.06 with s47.near.LampsCrickets 1, else about 20 %) (a slight brownout flicker above K 0.7) and the crickets down to silence together, and gives both back exactly. One log line per pass. 0: exactly as before. Read each frame."));

	TAutoConsoleVariable<float> CvPassFloor(TEXT("s47.near.PassFloor"), .06f,
		TEXT("PASS-FLOOR-20261204 (Tom: theatrical enough to notice): while s47.near.LampsCrickets is 1, the share of their light the lamps keep at a pass's peak ")
		TEXT("(0.06; 0.2 the old floor; clamped to 0.02..1), the brownout dipping at most 30 % under it, never to black. With s47.near.LampsCrickets 0 the old 0.2. Read each frame."), ECVF_Default);

	TAutoConsoleVariable<int32> CvPassInside(TEXT("s47.saro.PassInside"), 1,
		TEXT("PASS-INSIDE-20261205 (N-44): 1 while the player is inside SARO's building and a real craft passes over, the station's own lamps (the room's tubes, desk lamps, CRT light, the lab's and annex's floods, the screens' glass) dim on the pass curve to about 35 % at the peak with the brownout's flicker (none with calm flashes), and come back exactly with the crickets. Dimmed only: the power is never cut (s47.dread.LightsFail owns that) and nothing is done while a cut holds the lights. 0: exactly as before. Read each frame."));

	constexpr double DevSide = 30., DevSpeed = 18., DevHalf = 25.; // the F10 pass: 30 m to the side at 18 m/s, 450 m out at its start

	struct FState
	{
		double K = 0, KPass = 0, KIns = 0, T = 0, Age = 0, Peak = 0, Scale = 1, LowestScale = 1, InsectMin = 1, LastGain = 1, DevT = -1;
		double InsideLast = 1, InsideMin = 1;
		bool bInsideDim = false;
		TWeakPtr<FS47SaroPower> InsidePower;
		bool bActive = false, bLampsOn = false, bInsectTouched = false, bScanned = false, bHeadsLogged = false;
		uint64 StepFrame = 0; // GFrameCounter when Step last ran with a pass on
		FString Id, LastLine;
		int32 LampsMax = 0, Passes = 0;
		TSet<FIntVector> OwnerDimmed; // FARM-PASS-LAMPS-20261204: the lamps their owners dimmed by LampFactor this pass (by place, half a metre)
		FVector EyeUE = FVector::ZeroVector;
		FString PassArea; // the player's area this frame (N-47: what the lamp list is kept for)
		TWeakObjectPtr<UWorld> World;
		TWeakPtr<FS47Ambience> Amb;
		TMap<TWeakObjectPtr<ULocalLightComponent>, S47PassCurve::FHeld> Held;
		TArray<TWeakObjectPtr<ULocalLightComponent>> Known;
		// N-47 (s47.perf.ActStart): the generic lamps of this world and area, scanned while no pass runs, and the buffers ApplyLamps reuses
		TArray<TWeakObjectPtr<ULocalLightComponent>> Cache;
		TArray<FString> CacheNames;
		TWeakObjectPtr<UWorld> CacheWorld;
		FString CacheArea;
		bool bCacheRefreshed = false; // the one extra scan of this area (a lamp built after the area scan), taken on its first pass
		TSet<TWeakObjectPtr<ULocalLightComponent>> HereBuf;
		TArray<TWeakObjectPtr<ULocalLightComponent>> OutBuf;
		FDelegateHandle Hook;
	};
	FState& G() { static FState S; return S; }

	// the world's generic lamps (the object scan of the pass's first frame, N-47: also run alone while no pass is on)
	void ScanLamps(UWorld* World, TArray<TWeakObjectPtr<ULocalLightComponent>>& Into, TArray<FString>& Names)
	{
		const double T0 = FPlatformTime::Seconds();
		Into.Reset(); Names.Reset();
		for (TObjectIterator<ULocalLightComponent> It; It; ++It)
		{
			if (It->GetWorld() != World || It->IsTemplate() || !It->IsRegistered()) continue;
			const FString Name = It->GetName();
			if (!S47PassCurve::IsGenericLamp(Name, It->ComponentTags, It->MaxDrawDistance > 0.f)) continue;
			Into.Add(*It);
			Names.Add(Name);
		}
		S47Gaze::LogActStart(TEXT("passcurve lamp scan"), (FPlatformTime::Seconds() - T0) * 1000.);
	}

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

	// PASS-INSIDE-20261205: the station's lamps back exactly (only if the dim still holds them: a real cut has taken them over otherwise)
	void GiveBackInside()
	{
		FState& S = G();
		if (const TSharedPtr<FS47SaroPower> P = S.InsidePower.Pin()) P->Undim();
		S.InsidePower.Reset(); S.bInsideDim = false; S.InsideLast = 1;
	}

	void EndPass(bool bCut)
	{
		FState& S = G();
		if (S.bActive)
		{
			++S.Passes;
			// FARM-PASS-LAMPS-20261204: the count is every lamp the curve took down within its reach: those held by their light (at most at once)
			// and those their owners dimmed (the exterior lamps, the farm's); it said "0 lamps" while the owners' lamps were dimmed
			S.LastLine = FString::Printf(TEXT("%s peak K %.2f, %.1f s, %d lamps dimmed within %.0f m (%d held by their light, %d by their owners; lowest %.0f %%), insects down to %.0f %%%s%s"),
				S.Id.IsEmpty() ? TEXT("?") : *S.Id, S.Peak, S.Age, S.LampsMax + S.OwnerDimmed.Num(), S47PassCurve::TaperToM, S.LampsMax, S.OwnerDimmed.Num(), 100. * S.LowestScale, 100. * S.InsectMin, bCut ? TEXT(", cut short") : TEXT(""),
				S.InsideMin < 1. ? *FString::Printf(TEXT(", inside SARO dimmed to %.2f"), S.InsideMin) : TEXT(""));
			UE_LOG(LogS47PassCurve, Display, TEXT("S47: pass curve %s"), *S.LastLine);
		}
		GiveBackLamps();
		GiveBackInsects();
		GiveBackInside();
		S.InsideMin = 1;
		S.OwnerDimmed.Reset();
		S.bActive = false; S.bLampsOn = false; S.K = 0; S.KPass = 0; S.KIns = 0; S.Scale = 1; S.Known.Reset(); S.bScanned = false;
	}

	// The curve's step ran this frame or the last: the lamps may follow it (else they are given back).
	bool Live()
	{
		const FState& S = G();
		return S.bLampsOn && GFrameCounter - S.StepFrame <= 1 && S47PassCurve::On();
	}

	// After every actor has ticked (the lamps' owners set them in their own ticks): the generic lamps near the eye at the curve, the rest
	// given back. The exterior lamps and the farm's yard lamp are not here: their owners read LampFactor.
	void ApplyLamps(UWorld* World, ELevelTick, float)
	{
		FState& S = G();
		if (!S.bLampsOn || !World || World != S.World.Get()) return;
		if (!Live())
		{
			// the step stopped mid-pass (a pause, a menu, the session gone): everything back at once, held again if it comes back
			GiveBackLamps(); S.bLampsOn = false;
			return;
		}
		if (!S.bScanned)
		{
			// once a pass: the world's own lights first, then the cheap name and tag look, then the kind
			S.bScanned = true;
			S.Known.Reset();
			TArray<FString> NoHead;
			// N-47: the area's list from its scan when it is for this world and area and has had its one extra scan; else the full scan now
			// (the first pass of an area takes that extra scan, as before: a lamp built after the area scan is found)
			const bool bCached = S47Gaze::ActStartOn() && S47PassCurve::CacheUsable(S.CacheWorld.Get() == World, S.CacheArea == S.PassArea, S.bCacheRefreshed);
			if (bCached) { S.Known = S.Cache; NoHead = S.CacheNames; }
			else
			{
				ScanLamps(World, S.Known, NoHead);
				if (S47Gaze::ActStartOn() && S.CacheWorld.Get() == World && S.CacheArea == S.PassArea) { S.Cache = S.Known; S.CacheNames = NoHead; S.bCacheRefreshed = true; }
			}
			// (their fittings' glow is their owners' and is not dimmed: said once)
			if (!S.bHeadsLogged && NoHead.Num())
			{
				S.bHeadsLogged = true;
				UE_LOG(LogS47PassCurve, Display, TEXT("S47: pass curve: %d lamps it may hold by their light only (when within %.0f m), their fittings' glow left as it is: %s"), NoHead.Num(), S47PassCurve::TaperToM, *FString::Join(NoHead, TEXT(", ")));
			}
		}
		const bool bFlicker = S.K > S47PassCurve::FlickerFrom;
		const double Reach = S47PassCurve::TaperToM * 100.;
		TSet<TWeakObjectPtr<ULocalLightComponent>>& Here = S.HereBuf; // N-47: reused, not built each frame
		Here.Reset();
		for (const TWeakObjectPtr<ULocalLightComponent>& W : S.Known)
		{
			ULocalLightComponent* L = W.Get();
			if (!L || FS47TownLevel::ReturnedLight(W)) continue;
			const double D = FVector::Dist(L->GetComponentLocation(), S.EyeUE);
			if (D >= Reach) continue;
			Here.Add(W);
			const bool bFirst = !S.Held.Contains(W);
			S47PassCurve::FHeld& H = S.Held.FindOrAdd(W);
			const float Want = S47PassCurve::Drive(H, bFirst, L->Intensity, S47PassCurve::FactorAt(S.Scale, D / 100.), bFlicker);
			if (Want != L->Intensity) L->SetIntensity(Want);
		}
		// out of the reach (the player drove on) or gone: given back
		TArray<TWeakObjectPtr<ULocalLightComponent>>& Out = S.OutBuf;
		Out.Reset();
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

bool S47PassCurve::InsideOn() { return S47PassCurveLocal::CvPassInside.GetValueOnGameThread() != 0; }

double S47PassCurve::InsideScale(double K, bool bInside, bool bOut, double T, bool bCalm)
{
	if (!bInside || bOut || !(K > 0) || !FMath::IsFinite(K)) return 1;
	K = FMath::Min(K, 1.);
	const double Level = 1. - (1. - InsideFloor) * K;
	if (bCalm) return Level;
	const double X = FMath::Clamp((K - FlickerFrom) / (1. - FlickerFrom), 0., 1.);
	const double Depth = FlickerDepth * X * X * (3. - 2. * X);
	if (!FMath::IsFinite(T)) T = 0;
	// one dip per positive half of a 2.5 Hz wave, some of them skipped by a slower one: never more than three in any second
	const double Dip = FMath::Max(0., FMath::Sin(2. * UE_DOUBLE_PI * InsideFlickerHz * T)) * FMath::Max(0., FMath::Sin(2. * UE_DOUBLE_PI * .9 * T + 1.7));
	return Level * (1. - Depth * Dip);
}

bool S47PassCurve::CacheUsable(bool bSameWorld, bool bSameArea, bool bRefreshedOnce)
{
	return bSameWorld && bSameArea && bRefreshedOnce;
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

double S47PassCurve::FloorFor(bool bLampsCrickets, double Wanted)
{
	if (!bLampsCrickets) return LampFloor;
	return FMath::Clamp(FMath::IsFinite(Wanted) ? Wanted : LampFloor, MinFloor, 1.);
}

double S47PassCurve::Floor() { return FloorFor(S47OneNear::LampsCrickets(), S47PassCurveLocal::CvPassFloor.GetValueOnGameThread()); }

double S47PassCurve::LampScale(double K, double T, double Floor)
{
	Floor = FMath::Clamp(FMath::IsFinite(Floor) ? Floor : LampFloor, MinFloor, 1.);
	if (!(K > 0)) return 1;
	K = FMath::Min(K, 1.);
	const double Level = 1. - (1. - Floor) * K;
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

double S47PassCurve::FactorAt(double Scale, double DistM)
{
	if (!(Scale < 1.)) return 1;
	if (!FMath::IsFinite(DistM)) return 1;
	const double X = FMath::Clamp((DistM - TaperFromM) / (TaperToM - TaperFromM), 0., 1.);
	const double Share = 1. - X * X * (3. - 2. * X);
	return 1. - Share * (1. - FMath::Max(0., Scale));
}

bool S47PassCurve::IsOwnerDriven(const FString& Name)
{
	return Name.StartsWith(TEXT("S47Exterior_")) || Name.StartsWith(TEXT("S47FarmLightYard"));
}

bool S47PassCurve::IsGenericLamp(const FString& Name, const TArray<FName>& Tags, bool bInterior)
{
	bool bMaybe = Name.StartsWith(TEXT("S47CemeteryLampSpot")) || Name.StartsWith(TEXT("S47TempLamp_"));
	if (!bMaybe && !bInterior) for (const FName& T : Tags) if (T.ToString().StartsWith(TEXT("S47TownLight_"))) { bMaybe = true; break; }
	return bMaybe && !IsOwnerDriven(Name) && IsDrivenLamp(Name, Tags, bInterior);
}

float S47PassCurve::Drive(FHeld& H, bool bFirst, float Current, double Factor, bool bFlicker)
{
	if (bFirst || Current != H.Written) H.Base = Current;
	const float Want = Factor >= 1. ? H.Base : float(double(H.Base) * FMath::Max(0., Factor));
	// (a small step is left for later, so the light is not made dirty every frame for nothing; the flicker and the way back always go)
	const bool bWrite = Factor >= 1. || bFlicker || FMath::Abs(double(Want) - double(Current)) > MinChange * FMath::Max(1e-4, FMath::Abs(double(H.Base)));
	H.Written = bWrite ? Want : Current;
	return H.Written;
}

float S47PassCurve::LampFactor(const FVector& LampUE)
{
	if (!S47PassCurveLocal::Live()) return 1.f;
	S47PassCurveLocal::FState& S = S47PassCurveLocal::G();
	const float F = float(FactorAt(S.Scale, FVector::Dist(LampUE, S.EyeUE) / 100.));
	if (F < .999f && S.bActive) S.OwnerDimmed.Add(FIntVector(FMath::RoundToInt(LampUE.X / 50.), FMath::RoundToInt(LampUE.Y / 50.), FMath::RoundToInt(LampUE.Z / 50.)));
	return F;
}

float S47PassCurve::FarmLampFactor(const FVector& LampUE)
{
	return S47OneNear::LampsCrickets() ? LampFactor(LampUE) : 1.f;
}

float S47PassCurve::GiveBack(const FHeld& H, float Current) { return Current == H.Written ? H.Base : Current; }

void S47PassCurve::ForgetTownLight(ULocalLightComponent* C)
{
 // TownLevel restores authored intensity next. Do not end the pass for unrelated lamps.
 S47PassCurveLocal::G().Held.Remove(C);
}

void S47PassCurve::Release(US47Main*)
{
	S47PassCurveLocal::EndPass(true);
	S47PassCurveLocal::G().DevT = -1;
}

double S47PassCurve::CurrentK() { return On() ? FMath::Max(S47PassCurveLocal::G().K, S47PassCurveLocal::G().KIns) : 0.; }

void S47PassCurve::DevPass(US47Main*) { S47PassCurveLocal::G().DevT = 0; }

void S47PassCurve::Step(US47Main* M, double Dt)
{
	using namespace S47PassCurveLocal;
	FState& S = G();
	if (!On() || !M || !M->IsFreeform() || !M->Player || !M->Omen)
	{
		// the switch 0 or out of Freeform: given back once if anything was taken, then nothing read and nothing written
		if (S.bActive || S.Held.Num() || S.bInsectTouched || S.bInsideDim) EndPass(true);
		S.DevT = -1;
		return;
	}
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	const FVector EyeUE = M->Player->EyeUE();
	const FVector Eye = S47Three::ToThree(EyeUE);
	double Target = 0, TargetIns = -1, TargetPass = 0; // (TargetPass: a real craft's pass only, for the station's own lamps) // (the insects' own target only from the one provider; else the lamps')
	FString Best;
	if (S47OneNear::LampsCrickets() && S47OneNear::Live())
	{
		// NEAR-ONE-20261204 (s47.near.LampsCrickets): the one nearness value's provider, not a look of our own: a craft passing over a
		// place on our 400 m to 60 m (a coming one too), or what is near, the larger: for the lamps as the gear reads it (steady in a
		// cryptid's quiet), for the crickets as it is; our own easing and lamps' scale as before
		const double PassNow = S47OneNear::Pass(), NearNow = S47OneNear::Value(), GearNow = S47OneNear::Gear();
		Target = S47OneNear::LampsTarget(PassNow, GearNow);
		TargetIns = S47OneNear::LampsTarget(PassNow, NearNow);
		TargetPass = S47OneNear::LampsTarget(PassNow, 0.);
		if (TargetIns > 0) Best = PassNow >= NearNow ? S47OneNear::PassSource() : S47OneNear::Source();
	}
	else
	{
		for (const FS47OmenSource& Src : M->Omen->Sources())
		{
			if (!IsCraftSource(Src.Id)) continue;
			const double Flat = FVector2D(Src.At.X - Eye.X, Src.At.Z - Eye.Z).Size();
			const double Tk = TargetFor(Flat);
			if (Tk > Target || (Best.IsEmpty() && Tk >= Target)) { Target = Tk; Best = Src.Id; }
		}
		TargetPass = Target;
	}
	if (S.DevT >= 0)
	{
		S.DevT += Dt;
		if (S.DevT > 2. * DevHalf) S.DevT = -1;
		else
		{
			const double Along = DevSpeed * (S.DevT - DevHalf);
			const double Tk = TargetFor(FMath::Sqrt(DevSide * DevSide + Along * Along));
			TargetPass = FMath::Max(TargetPass, Tk);
			if (Tk >= Target) { Target = Tk; Best = TEXT("dev:pass"); }
			if (TargetIns >= 0) TargetIns = FMath::Max(TargetIns, Tk);
		}
	}
	if (TargetIns < 0) TargetIns = Target;
	// N-47 (s47.perf.ActStart): the lamp list scanned once when the world or area changes, not on a pass's first frame
	if (S47Gaze::ActStartOn())
	{
		S.PassArea = M->Web ? M->Web->Area() : FString();
		UWorld* Wd = M->Player->GetWorld();
		if (!S.bActive && Target <= 0 && TargetIns <= 0 && Wd && (S.CacheWorld.Get() != Wd || S.CacheArea != S.PassArea))
		{
			ScanLamps(Wd, S.Cache, S.CacheNames);
			S.CacheWorld = Wd; S.CacheArea = S.PassArea; S.bCacheRefreshed = false;
		}
	}
	const double NewK = NextK(true, S.K, Target, Dt), NewKIns = NextK(true, S.KIns, TargetIns, Dt);
	if (!S.bActive && (NewK > 0 || NewKIns > 0))
	{
		S.bActive = true; S.Id = Best; S.Age = 0; S.Peak = 0; S.LampsMax = 0; S.LowestScale = 1; S.InsectMin = 1; S.OwnerDimmed.Reset();
		S.Held.Reset(); S.Known.Reset(); S.bScanned = false;
		if (!S.Hook.IsValid()) S.Hook = FWorldDelegates::OnWorldPostActorTick.AddStatic(&ApplyLamps);
	}
	S.K = NewK; S.KIns = NewKIns; S.KPass = NextK(true, S.KPass, TargetPass, Dt);
	S.T += Dt;
	if (!S.bActive) return;
	S.Age += Dt;
	if (FMath::Max(NewK, NewKIns) > S.Peak) { S.Peak = FMath::Max(NewK, NewKIns); if (!Best.IsEmpty()) S.Id = Best; }
	if (S.K <= 0 && S.KIns <= 0) { EndPass(false); return; }
	// (a): the lamps, applied after every actor's tick (ApplyLamps)
	S.Scale = LampScale(S.K, S.T, Floor()); // PASS-FLOOR-20261204
	S.LowestScale = FMath::Min(S.LowestScale, S.Scale);
	S.EyeUE = EyeUE; S.World = M->Player->GetWorld(); S.bLampsOn = true; S.StepFrame = GFrameCounter;
	// (c): PASS-INSIDE-20261205 (s47.saro.PassInside): the station's own lamps, dimmed (never cut), while the player is inside its building
	{
		FS47SaroPower* Pw = IsValid(M->SaroNight) ? M->SaroNight->Power.Get() : nullptr;
		const bool bInside = InsideOn() && Pw && FS47FieldRadio::InSaroBuilding(M);
		const bool bOutNow = Pw && Pw->Out();
		if (S.bInsideDim)
		{
			// a new world: the old power object's channels are given back (or are gone with it)
			const TSharedPtr<FS47SaroPower> Was = S.InsidePower.Pin();
			if (!Was.IsValid() || Was.Get() != Pw) { if (Was.IsValid()) Was->Undim(); S.InsidePower.Reset(); S.bInsideDim = false; S.InsideLast = 1; }
		}
		const bool bCalm = M->Flow && M->Flow->bCalmFlash;
		const double Inner = InsideScale(S.KPass, bInside, bOutNow, S.T, bCalm);
		if (Inner < 1.)
		{
			// every frame: an owner that writes the same lamp each frame (a flicker, the sky sag) is taken as the new base and dimmed again
			if (Pw->Dim(Inner))
			{
				S.bInsideDim = true; S.InsidePower = M->SaroNight->Power; S.InsideLast = Inner;
				S.InsideMin = FMath::Min(S.InsideMin, Inner);
			}
		}
		else if (S.bInsideDim) GiveBackInside();
	}
	// (b): the insects, on the same K (NEAR-ONE: their own, KIns, the same as K unless a cryptid's quiet holds the lamps)
	if (M->Audio && M->Audio->Night.IsValid())
	{
		const TSharedPtr<FS47Ambience> Was = S.Amb.Pin();
		if (Was.IsValid() && Was != M->Audio->Night) { Was->SetInsects(1., 0.); S.bInsectTouched = false; S.LastGain = 1; }
		S.Amb = M->Audio->Night;
		const double Gain = InsectGain(S.KIns);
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
	if (S.bInsideDim) Line += FString::Printf(TEXT(", inside SARO dimmed to %.2f"), S.InsideLast);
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
		// PASS-FLOOR-20261204: the new floor (0.06) the same way, never black; the switch 0 keeps the old 0.2; the cvar clamped
		bool bNew = true, bLight = true;
		for (double T = 0; T < 20; T += .013)
		{
			const double Lo = LampScale(1, T, .06);
			bNew &= Lo <= .06 + 1e-9 && Lo >= .06 * (1 - FlickerDepth) - 1e-9 && LampScale(0, T, .06) == 1;
			bLight &= LampScale(1, T, MinFloor) >= MinFloor * (1 - FlickerDepth) - 1e-12 && LampScale(1, T, MinFloor) > 0 && LampScale(1, T, 0) > 0;
		}
		Check(bNew && bLight && FloorFor(false, .06) == LampFloor && FloorFor(false, .5) == LampFloor && FloorFor(true, .06) == .06 && FloorFor(true, 0) == MinFloor
			&& FloorFor(true, 3) == 1 && FloorFor(true, std::numeric_limits<double>::quiet_NaN()) == LampFloor && FMath::IsNearlyEqual(LampScale(.5, 3.3, .06), 1 - .94 * .5, 1e-12),
			TEXT("s47.near.PassFloor: about 6 % at K 1 with the brownout under it but never black (0.02 at the least); s47.near.LampsCrickets 0: the old 20 %"));
		Check(bOne && bFloor && bSteady && FMath::IsNearlyEqual(LampScale(.5, 3.3), 1 - (1 - LampFloor) * .5, 1e-12),
			TEXT("lamps: exactly as set at K 0, about 20 % at K 1 with a slight brownout, steady below K 0.7"));
		Check(InsectGain(0) == 1 && InsectGain(1) == 0 && FMath::IsNearlyEqual(InsectGain(.25), .75, 1e-12), TEXT("insects: full at K 0, silent at K 1, on the same K"));
	}
	// N-47 (s47.perf.ActStart): the area's lamp list stands in for the scan only for the same world and area after its one extra scan
	Check(CacheUsable(true, true, true) && !CacheUsable(false, true, true) && !CacheUsable(true, false, true) && !CacheUsable(true, true, false), TEXT("act start: the cached lamp list is used only for the same world and area after the area's one extra scan, else the full scan is run"));
	// the lamps held and given back exactly
	{
		FHeld H;
		const float A = Drive(H, true, 950.f, .5, false);
		const bool bHalf = A == 475.f && GiveBack(H, A) == 950.f;
		// the owner writes a new level mid-pass: that is the new base
		const float B = Drive(H, false, 900.f, .5, false);
		const bool bOwner = B == 450.f && GiveBack(H, B) == 900.f && GiveBack(H, 123.f) == 123.f;
		// not written since: the base stays (no compounding)
		const float C = Drive(H, false, B, .25, false);
		const bool bKeep = C == 225.f && GiveBack(H, C) == 900.f;
		// a step under half a per cent is left (the light not made dirty), unless it flickers; the way back is always exact
		const float Small = Drive(H, false, C, .251, false);
		const bool bSmall = Small == C && GiveBack(H, Small) == 900.f;
		const float Flick = Drive(H, false, Small, .251, true);
		const bool bFlickGoes = Flick != C && GiveBack(H, Flick) == 900.f;
		const bool bBack = Drive(H, false, Flick, 1., false) == 900.f;
		// a lamp an owner keeps writing to its own value every frame
		FHeld F; bool bEvery = true; for (int32 I = 0; I < 30; ++I) { const float W = Drive(F, I == 0, 1234.5f, LampScale(1, I * .1), true); bEvery &= W <= 1234.5f * LampFloor + 1e-3f; }
		bEvery &= GiveBack(F, F.Written) == 1234.5f;
		FHeld O; const bool bOff = Drive(O, true, 777.7f, 1., false) == 777.7f && GiveBack(O, 777.7f) == 777.7f;
		Check(bHalf && bOwner && bKeep && bEvery && bOff, TEXT("each lamp given back exactly what its owner last set; an owner's new level taken as the base; factor 1 writes nothing new"));
		Check(bSmall && bFlickGoes && bBack, TEXT("a step under 0.5 % is not written, the flicker always is, and the way back is exact"));
	}
	// the taper with distance: no pop at an edge
	{
		bool bMono = true;
		for (double D = 100; D < 200; D += 1) bMono &= FactorAt(.2, D + 1) >= FactorAt(.2, D);
		Check(FMath::IsNearlyEqual(FactorAt(.2, 0), .2, 1e-9) && FMath::IsNearlyEqual(FactorAt(.2, TaperFromM), .2, 1e-9) && FMath::IsNearlyEqual(FactorAt(.2, 150), .6, 1e-9)
			&& FactorAt(.2, TaperToM) == 1 && FactorAt(.2, 1000) == 1 && FactorAt(1, 30) == 1 && bMono,
			TEXT("full within 120 m, half way at 150 m, nothing from 180 m, smooth between"));
		// with no pass on (or its step not run this frame or the last) the owners' factor is exactly 1
		if (!S47PassCurveLocal::G().bLampsOn) Check(LampFactor(FVector::ZeroVector) == 1.f && LampFactor(FVector(1e5, 0, 0)) == 1.f, TEXT("no pass on: every lamp's factor exactly 1"));
	}
	// PASS-INSIDE-20261205 (N-44): the pure rules, the flicker rate, and each channel's own give-back (an outside write survives)
	{
		bool bOne = true, bPeak = true, bCalmSteady = true;
		TArray<double> Dips; bool bIn = false;
		for (double T = 0; T < 40; T += .002)
		{
			bOne &= InsideScale(0, true, false, T) == 1 && InsideScale(1, false, false, T) == 1 && InsideScale(1, true, true, T) == 1;
			const double Lo = InsideScale(1, true, false, T);
			bPeak &= Lo <= InsideFloor + 1e-9 && Lo >= InsideFloor * (1 - FlickerDepth) - 1e-9 && Lo > 0;
			bCalmSteady &= InsideScale(1, true, false, T, true) == InsideFloor && InsideScale(.5, true, false, T, true) == InsideScale(.5, true, false, 0., true);
			const bool bDip = Lo < InsideFloor - 1e-6;
			if (bDip && !bIn) Dips.Add(T);
			bIn = bDip;
		}
		bool bRate = Dips.Num() > 10;
		for (int32 I = 0; I + 3 < Dips.Num(); ++I) bRate &= Dips[I + 3] - Dips[I] >= .99; // never more than three dips in any second (the .01 is the sampling)
		Check(bOne && bPeak && bCalmSteady && bRate && FMath::IsNearlyEqual(InsideScale(.5, true, false, 3.3), 1 - (1 - InsideFloor) * .5, 1e-12) && InsideScale(std::numeric_limits<double>::quiet_NaN(), true, false, 0) == 1,
			TEXT("inside SARO: exactly 1 at K 0, outside and while a cut holds the lights; about 35 % at the peak (25 % at the least in the brownout, never black); at most three brownout dips in any second; steady with calm flashes"));
		// a light channel: dim, somebody else writes in the middle, undim: the outside write survives; untouched, the base comes back exactly
		FHeld L; float Lamp = 800.f;
		Lamp = Drive(L, true, Lamp, .4, true);
		const bool bDimmed = Lamp == 320.f;
		Lamp = 555.f; // (the sky sag, the generator's flicker or LightsFail writes mid-pass)
		Lamp = Drive(L, false, Lamp, .4, true); // the dim is laid over the new base
		const bool bBase = Lamp == 222.f;
		Lamp = 777.f; // and writes again, and the pass ends before the dim has seen it
		const bool bSurvives = GiveBack(L, Lamp) == 777.f;
		FHeld U; float Quiet = Drive(U, true, 800.f, .4, true);
		const bool bExact = GiveBack(U, Quiet) == 800.f;
		// a point light's real round trip (SetIntensity stores V * 1.5, Intensity() reads / 1.5: not exact for about one value in seven): 120 frames at
		// levels .245 to .35, the held value taken from the read-back as FS47SaroPower::Dim does; it must end at level * base and give back the base exactly
		bool bRound = true;
		for (int32 N = 1; N <= 400; ++N)
		{
			float Store = (37.3f + N * 1.37f) * 1.5f;
			const auto Read = [&Store] { return Store / 1.5f; };
			const float Base0 = Read();
			FHeld R; double Level = .35;
			for (int32 F = 0; F < 120; ++F)
			{
				Level = .245 + .105 * (.5 + .5 * FMath::Sin(F * .9));
				const float Now = Read(), Want = Drive(R, F == 0, Now, Level, true);
				if (Want != Now) { Store = Want * 1.5f; R.Written = Read(); }
			}
			bRound &= R.Base == Base0 && FMath::Abs(double(Read()) - Level * Base0) <= 1e-5 * Base0 && GiveBack(R, Read()) == Base0;
		}
		Check(bRound, TEXT("inside SARO: a lamp whose write reads back inexactly (point light x 1.5) does not ratchet down over 120 frames, ends at level * base, and gives back the base exactly"));
		FS47SaroPower::FHeldColor G; FLinearColor Glass(.5f, .4f, .3f, 1.f);
		Glass = FS47SaroPower::DriveColor(G, true, Glass, .5);
		const bool bGlassDim = Glass == FLinearColor(.25f, .2f, .15f, 1.f);
		const FLinearColor Theirs(.9f, .9f, .9f, 1.f);
		const bool bGlassKeeps = FS47SaroPower::GiveBackColor(G, Theirs) == Theirs && FS47SaroPower::GiveBackColor(G, Glass) == FLinearColor(.5f, .4f, .3f, 1.f);
		Check(bDimmed && bBase && bSurvives && bExact && bGlassDim && bGlassKeeps, TEXT("inside SARO: a dim on a channel, an outside write in the middle taken as the new base, and the outside write survives the give-back; untouched, the base comes back exactly"));
		FS47SaroPower Pw{FS47PowerParts{}};
		const bool bStart = !Pw.Out() && !Pw.IsDimmed();
		const bool bDim = Pw.Dim(.5) && Pw.IsDimmed() && !Pw.Out() && Pw.Dim(.36) && Pw.IsDimmed() && !Pw.Out();
		Pw.Undim();
		const bool bBack = !Pw.IsDimmed() && !Pw.Out() && Pw.Inner == 1. && Pw.Sodium == 1.;
		Pw.Undim(); // nothing held: nothing done
		Check(bStart && bDim && bBack, TEXT("inside SARO: a dim is never a cut (Out stays false) and is given back by Undim; with nothing held Undim does nothing"));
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
		Check(IsOwnerDriven(TEXT("S47Exterior_Yard02")) && IsOwnerDriven(TEXT("S47FarmLightYardLight")) && !IsGenericLamp(TEXT("S47Exterior_Yard02"), None, false)
			&& !IsGenericLamp(TEXT("S47FarmLightYardLight"), None, false) && IsGenericLamp(TEXT("S47CemeteryLampSpot"), None, false) && IsGenericLamp(TEXT("S47TempLamp_trailers_3"), None, false)
			&& IsGenericLamp(TEXT("RectLightComponent_2"), { FName(TEXT("S47TownLight_feed_porch_door")) }, false) && !IsGenericLamp(TEXT("RectLightComponent_2"), { FName(TEXT("S47TownLight_feed_office_a")) }, true)
			&& !IsGenericLamp(TEXT("PointLightComponent_9"), None, false),
			TEXT("the exterior lamps and the farm's yard lamp dim through their owners; the cemetery's, the trailer court's and the town's door lamps are held from outside"));
	}
	return bOk;
}
