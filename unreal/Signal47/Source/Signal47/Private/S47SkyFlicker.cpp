#include "S47SkyFlicker.h"
#include "S47FxPass.h"
#include "S47Web.h"
#include "Components/PrimitiveComponent.h"
#include "NiagaraComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SkyFlicker, Log, All);

// SKY-FLICKER-20261125 (S47SkyFlicker.h).
namespace S47SkyFlickerLocal
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.fx.SkyFlicker"), 1, TEXT("SKY-FLICKER: 1 gives the strange lights and the sky lights the character of aircraft lights at night (steady nav lights, a red beacon's swell, a white strobe's double flash; scintillation and heat shimmer that grow with distance and low elevation); 0 the round-2 look."));
	TAutoConsoleVariable<float> CvStrobe(TEXT("s47.fx.SkyStrobe"), 1.f, TEXT("SKY-FLICKER: the strobe's and the beacon's strength, 0 to 2 (never more than three flashes a second; none with Calm flashes)."));
	TAutoConsoleVariable<float> CvTwinkle(TEXT("s47.fx.SkyTwinkle"), 1.f, TEXT("SKY-FLICKER: the scintillation (the air's twinkle of brightness and, low down, of colour), 0 to 2."));
	TAutoConsoleVariable<float> CvShimmer(TEXT("s47.fx.SkyShimmer"), 1.f, TEXT("SKY-FLICKER: the heat-shimmer wobble, 0 to 3 (1: about a pixel far off)."));
	TAutoConsoleVariable<int32> CvFlareFar(TEXT("s47.look.SkyFlareFar"), 1, TEXT("TOMTEST-20261126 (Tom, \"23: ja\"): 1 the sky lights read at 1 to 3 km: the flare layer's size grows with distance (3.5 mrad under 300 m, up to 14 mrad from 2 km, capped at 60 m), and the barn, mission and case lights, which do not strobe, get a faint steady flare so the layer shows on them too. 0 = as before (3.5 mrad, no steady flare). Never touches the star sky."));
	TAutoConsoleVariable<int32> CvFlare(TEXT("s47.fx.SkyFlare"), 1, TEXT("SKY-FLICKER: 1 adds NS_S47_SkyFlare to each light when it is in the build (breathing halo, anamorphic flare and bloom pop on each flash, sparkles shed round the core, a faint trail when it moves); 0 none."));
	TAutoConsoleVariable<float> CvTrail(TEXT("s47.fx.SkyTrail"), 1.f, TEXT("SKY-FLICKER: the trail a fast light leaves across the sky, 0 to 2."));
	TAutoConsoleVariable<int32> CvFilmNoDepth(TEXT("s47.fx.FilmNoDepth"), 1, TEXT("SKY-FLICKER: 1 a mesh kept only for the field camera's film (the low lights' spheres, the strike's segments) leaves the depth pass too while it is not drawn (it punched a black speck through each light's glow); 0 as before."));

	double Smooth(double E0, double E1, double X)
	{
		if (!FMath::IsFinite(X)) return 0;
		const double K = FMath::Clamp((X - E0) / FMath::Max(1e-9, E1 - E0), 0.0, 1.0);
		return K * K * (3 - 2 * K);
	}
	double Hash(double X) { return FMath::Frac(FMath::Sin(X * 12.9898 + 78.233) * 43758.5453); }
	/** Smooth value noise, -1 to 1, one new value per unit of T. */
	double Noise(double T, double Seed)
	{
		const double I = FMath::FloorToDouble(T), F = T - I;
		const double A = Hash(I * 1.37 + Seed * .731), B = Hash((I + 1) * 1.37 + Seed * .731);
		const double U = F * F * (3 - 2 * F);
		return (A + (B - A) * U) * 2 - 1;
	}
	/** One flash dT seconds after it fires: up in 12 ms, gone in about a fifth of a second. */
	double Flash(double DT)
	{
		if (DT < 0 || DT > .6) return 0;
		return DT < .012 ? DT / .012 : FMath::Exp(-(DT - .012) / .05);
	}
	double PosMod(double X, double P) { const double R = FMath::Fmod(X, P); return R < 0 ? R + P : R; }
	double Wrap(double Time) { return FMath::IsFinite(Time) ? PosMod(Time, 7200.0) : 0.0; } // float precision through a long night
	bool Live(const UObject* O) { return IsValid(O) && !O->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed); }
	bool CanTouch(const AS47Web* W)
	{
		return !IsEngineExitRequested() && !IsGarbageCollecting() && Live(W) && !W->IsActorBeingDestroyed() && IsValid(W->GetWorld()) && !W->GetWorld()->bIsTearingDown;
	}
	void Off(UNiagaraComponent* C) { if (C && C->IsActive()) C->DeactivateImmediate(); }
}
namespace SSF = S47SkyFlickerLocal;

const TArray<FString>& S47SkyFlicker::FlareUsers()
{
	// The same names, in the same order, as Tools/atmos/import_skyflare.py's FLARE_USERS.
	static const TArray<FString> Names = { TEXT("Color"), TEXT("Size"), TEXT("Bright"), TEXT("Flare"), TEXT("Halo"), TEXT("Sparkle"), TEXT("Trail"), TEXT("Phase") };
	return Names;
}

const TCHAR* S47SkyFlicker::RoleName(ERole R)
{
	return R == ERole::Beacon ? TEXT("beacon") : R == ERole::Strobe ? TEXT("strobe") : TEXT("steady");
}

bool S47SkyFlicker::On() { return SSF::CvOn.GetValueOnGameThread() != 0; }
bool S47SkyFlicker::FlareOn() { return On() && SSF::CvFlare.GetValueOnGameThread() != 0; }
bool S47SkyFlicker::FlareFar() { return SSF::CvFlareFar.GetValueOnGameThread() != 0; }
bool S47SkyFlicker::FilmNoDepth() { return SSF::CvFilmNoDepth.GetValueOnGameThread() != 0; }

S47SkyFlicker::FKnobs S47SkyFlicker::Knobs()
{
	FKnobs K;
	K.bOn = On();
	const auto G = [](float V, double Hi) { return FMath::IsFinite(V) ? FMath::Clamp(double(V), 0.0, Hi) : 1.0; };
	K.Strobe = G(SSF::CvStrobe.GetValueOnGameThread(), 2.0);
	K.Twinkle = G(SSF::CvTwinkle.GetValueOnGameThread(), 2.0);
	K.Shimmer = G(SSF::CvShimmer.GetValueOnGameThread(), 3.0);
	K.Trail = G(SSF::CvTrail.GetValueOnGameThread(), 2.0);
	return K;
}

S47SkyFlicker::ERole S47SkyFlicker::RoleOf(const FLinearColor& C, int32 Seed, bool bAircraft, int32 Hint)
{
	if (!bAircraft) return ERole::Steady;
	if (Hint >= 0 && Hint <= 2) return ERole(Hint);
	// a red light is a beacon; of the pale ones about a third strobe, the rest are steady nav lights
	if (C.R > 1.6f * C.G && C.R > 1.6f * C.B) return ERole::Beacon;
	return SSF::Hash(Seed * .618 + 2.2) < .35 ? ERole::Strobe : ERole::Steady;
}

double S47SkyFlicker::SourcePulse(ERole Role, int32 Seed, double Time)
{
	const double T = SSF::Wrap(Time);
	if (Role == ERole::Strobe)
	{
		// the anti-collision strobe: a double flash 130 ms apart, every 1.1 to 1.5 s (two flashes in any second at most)
		const double P = 1.1 + .4 * SSF::Hash(Seed * .77 + 3.1), O = P * SSF::Hash(Seed * 1.31 + .5);
		const double In = SSF::PosMod(T + O, P);
		return SSF::Flash(In) + .8 * SSF::Flash(In - .13);
	}
	if (Role == ERole::Beacon)
	{
		// the rotating beacon: one narrow swell every .95 to 1.3 s
		const double P = .95 + .35 * SSF::Hash(Seed * .53 + 7.7), O = P * SSF::Hash(Seed * 2.17 + 1.1);
		const double W = .5 + .5 * FMath::Cos(UE_DOUBLE_TWO_PI * SSF::PosMod(T + O, P) / P);
		return FMath::Pow(W, 6.0);
	}
	return 0;
}

S47SkyFlicker::FFlick S47SkyFlicker::Eval(ERole InRole, int32 Seed, double Time, double DistM, double ElevDeg, bool bCalm, const FKnobs& K)
{
	FFlick F;
	if (!K.bOn) return F;
	const double T = SSF::Wrap(Time), S = double(Seed % 9973);
	const double Dist = FMath::IsFinite(DistM) ? FMath::Max(0.0, DistM) : 0.0;
	const double Elev = FMath::IsFinite(ElevDeg) ? FMath::Clamp(ElevDeg, -10.0, 90.0) : 30.0;
	// Calm flashes: no strobe, no beacon
	const ERole Role = bCalm ? ERole::Steady : InRole;
	// ---- the source ----
	const double P = SourcePulse(Role, Seed, Time);
	double Source = 1, Flare = 0;
	if (Role == ERole::Strobe) { Source = 1 + K.Strobe * (-.4 + 2.6 * P); Flare = K.Strobe * FMath::Min(1.5, P); }
	else if (Role == ERole::Beacon) { Source = 1 + K.Strobe * (-.5 + 1.5 * P); Flare = K.Strobe * .6 * FMath::Pow(P, 1.5); }
	F.Source = FMath::Clamp(Source, .1, 5.0);
	F.Flare = FMath::Clamp(Flare, 0.0, 3.0);
	// ---- the air ----
	const double Df = SSF::Smooth(60.0, 2500.0, Dist);
	const double Am = FMath::Clamp(1.0 / FMath::Max(FMath::Sin(FMath::DegreesToRadians(Elev)), .1), 1.0, 6.0); // air mass
	double A = K.Twinkle * (.05 + .22 * Df) * FMath::Clamp(.75 + .12 * Am, .75, 1.45);
	A = FMath::Min(A, .5) * (bCalm ? .45 : 1.0);
	// Calm: slowed under two swells a second, its fast part dropped
	const double R = bCalm ? 1.0 / 7.0 : 1.0;
	const double N = .55 * SSF::Noise(T * 11.0 * R, S) + .25 * FMath::Sin(UE_DOUBLE_TWO_PI * 3.7 * R * T + S) + (bCalm ? 0.0 : .2 * SSF::Noise(T * 23.0, S + 17.0));
	F.Bright = F.Source * FMath::Max(.2, 1.0 + A * N);
	// colour scintillation only low over the horizon, where the air is thickest
	const double Ac = A * .7 * (1.0 - SSF::Smooth(4.0, 25.0, Elev));
	F.Tint = FLinearColor(float(1.0 + Ac * SSF::Noise(T * 7.0 * R, S + 31.0)), float(1.0 + .6 * Ac * SSF::Noise(T * 7.0 * R, S + 37.0)), float(1.0 + Ac * SSF::Noise(T * 7.0 * R, S + 41.0)), 1.f);
	// the heat shimmer: about a pixel (1600 wide, 90 degrees: a pixel is about a milliradian) far off and low; less near and high
	double Ash = K.Shimmer * .0007 * (.35 + .65 * Df) * FMath::Clamp(.6 + .2 * Am, .6, 1.8) * (bCalm ? .5 : 1.0);
	Ash = FMath::Min(Ash, .003);
	const double Rs = bCalm ? 1.0 / 3.0 : 1.0;
	F.Wobble = FVector2D(.65 * FMath::Sin(UE_DOUBLE_TWO_PI * 1.3 * Rs * T + S) + .35 * SSF::Noise(T * 6.0 * Rs, S + 5.0),
		.65 * FMath::Sin(UE_DOUBLE_TWO_PI * 1.1 * Rs * T + 1.7 * S) + .35 * SSF::Noise(T * 5.0 * Rs, S + 9.0)) * Ash;
	// the halo breathes slowly and blooms with each flash
	F.Halo = FMath::Clamp(1.0 + .15 * FMath::Sin(UE_DOUBLE_TWO_PI * T / 3.4 + S * .37) + .3 * FMath::Min(F.Flare, 1.0), .8, 1.5);
	return F;
}

double S47SkyFlicker::ElevationDeg(const FVector& EyeUE, const FVector& AtUE)
{
	const FVector D = AtUE - EyeUE;
	if (D.ContainsNaN() || D.IsNearlyZero()) return 0;
	return FMath::RadiansToDegrees(FMath::Atan2(D.Z, FVector2D(D.X, D.Y).Size()));
}

FVector S47SkyFlicker::WobbleOffset(const FVector2D& W, double DistCm, const FVector& EyeUE, const FVector& AtUE)
{
	if (W.ContainsNaN() || !FMath::IsFinite(DistCm) || W.IsNearlyZero()) return FVector::ZeroVector;
	const FVector Dir = (AtUE - EyeUE).GetSafeNormal();
	if (Dir.IsNearlyZero()) return FVector::ZeroVector;
	FVector Right = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal();
	if (Right.IsNearlyZero()) Right = FVector::RightVector;
	const FVector Up = FVector::CrossProduct(Right, Dir).GetSafeNormal();
	return (Right * W.X + Up * W.Y) * FMath::Max(0.0, DistCm);
}

double S47SkyFlicker::FlareSizeCm(double CoreCm, double DistM)
{
	const double C = FMath::IsFinite(CoreCm) ? FMath::Max(1.0, CoreCm) : 1.0;
	const double D = FMath::IsFinite(DistM) ? FMath::Max(0.0, DistM) : 0.0;
	// at least 3.5 milliradians across (about three and a half pixels at 1600 wide, 90 degrees): the streaks then reach well out
	if (!FlareFar()) return FMath::Clamp(FMath::Max(C, D * 100.0 * .0035), 1.0, 3000.0);
	// SKY-FLARE-FAR-20261126: the angle grows with distance, 3.5 mrad under 300 m up to 14 mrad from 2 km, so a light at 1 to 3 km still reads
	const double Mrad = .0035 * (1.0 + 3.0 * SSF::Smooth(300.0, 2000.0, D));
	return FMath::Clamp(FMath::Max(C, D * 100.0 * Mrad), 1.0, 6000.0);
}

double S47SkyFlicker::SteadyFlare(double DistM)
{
	if (!FlareFar()) return 0.0;
	const double D = FMath::IsFinite(DistM) ? FMath::Max(0.0, DistM) : 0.0;
	return .15 + .3 * SSF::Smooth(30.0, 800.0, D); // faint, steady: the layer reads on lights that never flash
}

double S47SkyFlicker::SparkleRate(const FFlick& F, bool bLowFx, bool bCalm)
{
	double R = 8.0 + 40.0 * FMath::Min(FMath::Max(F.Flare, 0.0), 1.2);
	if (bLowFx) R *= .35;
	if (bCalm) R *= .5;
	return FMath::Clamp(R, 0.0, 60.0);
}

double S47SkyFlicker::TrailRate(double AngRadS, double Gain, bool bLowFx)
{
	if (!FMath::IsFinite(AngRadS) || !FMath::IsFinite(Gain)) return 0;
	const double K = SSF::Smooth(.015, .08, AngRadS) * FMath::Clamp(Gain, 0.0, 2.0);
	return K > .02 ? (bLowFx ? 12.0 : 30.0) * FMath::Min(K, 1.0) : 0.0;
}

void S47SkyFlicker::FilmOnly(UPrimitiveComponent* C, bool bShown)
{
	if (!C) return;
	C->SetRenderInMainPass(bShown);
	// (UE: a component out of the main pass still writes depth by default; over the sky that is a hole the glow behind it cannot fill)
	const bool bDepth = FilmNoDepth() ? bShown : true;
	if (C->bRenderInDepthPass != bDepth) C->SetRenderInDepthPass(bDepth);
}

bool S47SkyFlicker::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s sky flicker: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), What)); bOk &= bCond; };
	FKnobs K; // all at one
	// the strobe rule: in any second at most three flashes (rising through .3), on a dozen seeds and both roles, over half a minute
	bool bRule = true, bFlashes = true;
	for (int32 Seed = 0; Seed < 12 && bRule; ++Seed)
		for (const ERole R : { ERole::Strobe, ERole::Beacon })
		{
			TArray<double> Ups;
			double Was = 0;
			for (int32 I = 0; I < 30000; ++I)
			{
				const double T = I * .001;
				const double Now = Eval(R, Seed, T, 1500, 10, false, K).Flare;
				if (Now > .3 && Was <= .3) Ups.Add(T);
				Was = Now;
			}
			for (int32 I = 3; I < Ups.Num(); ++I) bRule &= Ups[I] - Ups[I - 3] > 1.0;
			if (R == ERole::Strobe) bFlashes &= Ups.Num() >= 36 && Ups.Num() <= 58; // a double flash every 1.1 to 1.5 s
			else bFlashes &= Ups.Num() >= 20 && Ups.Num() <= 33;
		}
	Check(bRule && bFlashes, TEXT("the strobe rule: never more than three flashes in any second; the strobe double-flashes every 1.1 to 1.5 s, the beacon swells about once a second"));
	// Calm flashes: no flare at all, the brightness held near one, and the twinkle slow
	bool bCalm = true; int32 Swells = 0; double WasB = 1, Lo = 9, Hi = 0, PrevDir = 0;
	for (int32 I = 0; I < 20000; ++I)
	{
		const FFlick F = Eval(ERole::Strobe, 7, I * .001, 3000, 5, true, K);
		bCalm &= F.Flare == 0 && F.Source == 1;
		Lo = FMath::Min(Lo, F.Bright); Hi = FMath::Max(Hi, F.Bright);
		const double Dir = FMath::Sign(F.Bright - WasB);
		if (Dir < 0 && PrevDir > 0) ++Swells;
		if (Dir != 0) PrevDir = Dir;
		WasB = F.Bright;
	}
	Check(bCalm && Lo > .7 && Hi < 1.3 && Swells <= 2 * 20, TEXT("Calm flashes: no strobe and no beacon, the twinkle under a third and under two swells a second"));
	// roles: red is a beacon, the hint wins, nothing has a role off the land
	const FLinearColor Red(1.f, .07f, .04f), White(1.f, .93f, .9f);
	int32 Strobes = 0;
	for (int32 S = 0; S < 300; ++S) Strobes += RoleOf(White, S, true) == ERole::Strobe;
	Check(RoleOf(Red, 3, true) == ERole::Beacon && RoleOf(White, 3, true, 2) == ERole::Strobe && RoleOf(Red, 3, false, 2) == ERole::Steady && Strobes > 60 && Strobes < 160,
		TEXT("roles: a red light is a beacon, an owner's hint wins, about a third of the pale ones strobe, none for orbs and lights in buildings"));
	// the air: the twinkle grows with distance and low down; the steady light is never dark, the shimmer bounded
	auto Spread = [&](double Dist, double Elev) { double L = 9, H = 0; for (int32 I = 0; I < 4000; ++I) { const double B = Eval(ERole::Steady, 11, I * .005, Dist, Elev, false, K).Bright; L = FMath::Min(L, B); H = FMath::Max(H, B); } return H - L; };
	const double Near = Spread(40, 40), Far = Spread(3000, 40), FarLow = Spread(3000, 3);
	double MaxW = 0, MinB = 9, MaxB = 0;
	for (int32 I = 0; I < 20000; ++I)
	{
		const FFlick F = Eval(ERole::Strobe, I % 13, I * .003, 4000, 2, false, K);
		MaxW = FMath::Max(MaxW, F.Wobble.Size()); MinB = FMath::Min(MinB, F.Bright); MaxB = FMath::Max(MaxB, F.Bright);
	}
	Check(Near < Far && Far < FarLow && Far > .2 && MaxW > 2e-4 && MaxW < .005 && MinB > .05 && MaxB < 8,
		TEXT("the air: the twinkle grows with distance and air mass, the light never goes dark, the shimmer about a pixel and bounded"));
	// off: exactly the old look
	FKnobs Off; Off.bOn = false;
	const FFlick Z = Eval(ERole::Strobe, 5, 12.34, 3000, 3, false, Off);
	Check(Z.Bright == 1 && Z.Source == 1 && Z.Flare == 0 && Z.Halo == 1 && Z.Wobble.IsZero() && Z.Tint.Equals(FLinearColor::White), TEXT("s47.fx.SkyFlicker 0: nothing changes (the round-2 look)"));
	// sizes and rates
	FFlick Flash; Flash.Flare = 1.4;
	Check(FlareSizeCm(100, 1000) >= 340 && FlareSizeCm(500, 10) == 500 && FlareSizeCm(1e9, 1e9) <= 6000 && (!FlareFar() || (FlareSizeCm(100, 2000) >= 2 * 100 * 2000 * .0035 && FlareSizeCm(100, 1000) > FlareSizeCm(100, 300) * 3.3 && SteadyFlare(1000) > SteadyFlare(10) && SteadyFlare(1e9) <= .5)) && SparkleRate(Flash, false, false) <= 60 && SparkleRate(Flash, true, false) < SparkleRate(Flash, false, false)
		&& TrailRate(0, 1, false) == 0 && TrailRate(.2, 1, false) > 0 && TrailRate(.2, 1, true) < TrailRate(.2, 1, false) && TrailRate(.2, 0, false) == 0,
		TEXT("the flare's size reads far off and stays bounded; sparkles bounded and fewer on Low; a trail only when a light crosses the sky"));
	Check(FlareUsers().Num() == 8 && FMath::Abs(ElevationDeg(FVector::ZeroVector, FVector(100, 0, 100)) - 45.0) < 1e-6, TEXT("the flare's parameters; elevation"));
	return bOk;
}

// ---------- the flare layer ----------

FS47SkyFlare::~FS47SkyFlare()
{
	if (!SSF::CanTouch(Web.Get())) return;
	for (FRig& R : Rigs) if (UNiagaraComponent* C = R.Fx.Get()) C->DestroyComponent();
}

bool FS47SkyFlare::Build(AS47Web* W, int32 Count, const TCHAR* Name)
{
	if (bReady && Web.Get() == W) return true;
	if (!S47SkyFlicker::FlareOn()) return false; // (not tried: it can still come when the switch goes on)
	if (bTried && Web.Get() == W) return false;
	bTried = true; bReady = false; Rigs.Reset(); Web = W;
	if (!SSF::CanTouch(W) || !S47FxPass::Has(S47SkyFlicker::FlarePath)) return false;
	USceneComponent* Root = W->GetRootComponent();
	for (int32 I = 0; I < FMath::Clamp(Count, 0, 16); ++I)
	{
		FRig R; R.Fx = S47FxPass::Make(W, Root, S47SkyFlicker::FlarePath, *FString::Printf(TEXT("%sFlare%d"), Name, I));
		if (R.Fx.IsValid()) Rigs.Add(R);
	}
	bReady = Rigs.Num() > 0;
	UE_LOG(LogS47SkyFlicker, Display, TEXT("S47: sky flare %s: %d"), Name, Rigs.Num());
	return bReady;
}

void FS47SkyFlare::Begin(const FVector& EyeUE) { Eye = EyeUE; for (FRig& R : Rigs) R.bUsed = false; }

void FS47SkyFlare::Put(int32 Slot, const FVector& AtUE, const FLinearColor& Color, double SizeCm, const S47SkyFlicker::FFlick& F, double DistM, double Time, bool bLowFx, bool bCalm)
{
	if (!bReady || !Rigs.IsValidIndex(Slot) || AtUE.ContainsNaN() || !S47SkyFlicker::FlareOn()) return;
	FRig& R = Rigs[Slot];
	UNiagaraComponent* C = R.Fx.Get(); if (!C) return;
	// how fast it crosses the sky from the eye (radians a second), for the trail
	const FVector Dir = (AtUE - Eye).GetSafeNormal();
	const double Dt = Time - R.LastT;
	if (!R.bHad || Dt < 0 || Dt > .5 || Dir.IsNearlyZero()) R.Ang = 0;
	else if (Dt > 1e-3)
	{
		const double A = FMath::Acos(FMath::Clamp(FVector::DotProduct(Dir, R.LastDir), -1.0, 1.0)) / Dt;
		R.Ang = FMath::Lerp(R.Ang, A, FMath::Clamp(Dt * 4.0, 0.0, 1.0));
	}
	if (!R.bHad || Dt < 0 || Dt > 1e-3) { R.LastDir = Dir; R.LastT = Time; }
	R.bHad = true; R.bUsed = true;
	if (!C->IsActive()) C->Activate(true);
	C->SetWorldLocation(AtUE);
	const double Drawn = FVector::Dist(AtUE, Eye) / 100.0;
	const S47SkyFlicker::FKnobs K = S47SkyFlicker::Knobs();
	C->SetVariableLinearColor(TEXT("User.Color"), Color * F.Tint);
	C->SetVariableFloat(TEXT("User.Size"), float(S47SkyFlicker::FlareSizeCm(SizeCm, Drawn)));
	C->SetVariableFloat(TEXT("User.Bright"), float(FMath::Clamp(F.Bright, 0.0, 6.0)));
	C->SetVariableFloat(TEXT("User.Flare"), float(F.Flare));
	C->SetVariableFloat(TEXT("User.Halo"), float(F.Halo));
	C->SetVariableFloat(TEXT("User.Sparkle"), float(S47SkyFlicker::SparkleRate(F, bLowFx, bCalm)));
	C->SetVariableFloat(TEXT("User.Trail"), float(S47SkyFlicker::TrailRate(R.Ang, K.Trail, bLowFx)));
	C->SetVariableFloat(TEXT("User.Phase"), float(bCalm ? 0.0 : SSF::Wrap(Time)));
	(void)DistM;
}

void FS47SkyFlare::End()
{
	if (!bReady || !SSF::CanTouch(Web.Get())) return;
	for (FRig& R : Rigs) if (!R.bUsed) { SSF::Off(R.Fx.Get()); R.bHad = false; }
}

void FS47SkyFlare::Hide()
{
	if (!SSF::CanTouch(Web.Get())) return;
	for (FRig& R : Rigs) { R.bUsed = R.bHad = false; SSF::Off(R.Fx.Get()); }
}

int32 FS47SkyFlare::ActiveFx() const { int32 N = 0; for (const FRig& R : Rigs) N += R.Fx.IsValid() && R.Fx->IsActive(); return N; }
