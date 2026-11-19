#include "S47Atmos.h"

#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "S47Sky.h"
#include "S47Web.h"
#include "UObject/WeakObjectPtrTemplates.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Atmos, Log, All);

namespace S47AtmosLocal
{
	// ---- night haze (the fog's second layer) ----
	// Off by default (pictures 19 Nov, ~/scratch-bm/atmos-pairs): the zenith and the open horizon stay within the pictures' own noise
	// (+0.5 %), but where the yard's lamps light the haze near the eye (SARO's entrance) the lit air lies over the lower sky above the
	// roofs, about +10-15 % in the sky's level. Tom's rule on the star sky decides: 1 to try it.
	TAutoConsoleVariable<float> CvHaze(TEXT("s47.nighthaze"), 0.f,
		TEXT("ATMOS-20261119 night haze: strength of the ground-hugging haze at night (the height fog's second layer, lit by the volumetric fog). 0, the default: none, as before; 1 to try it."));
	TAutoConsoleVariable<float> CvHazeDensity(TEXT("s47.nighthaze.Density"), .05f,
		TEXT("Night haze: fog density at the ground under the eye (F10's light mist is .04, about 100 m)."));
	TAutoConsoleVariable<float> CvHazeFalloff(TEXT("s47.nighthaze.Falloff"), 2.f,
		TEXT("Night haze: height falloff (Unreal's, at most 2: the haze halves about every 5 m up). What reaches the sky above the eye goes as Density / Falloff (pictures 19 Nov: .06 / .9 lifted the zenith 0.5 of 255)."));
	TAutoConsoleVariable<float> CvHazeLift(TEXT("s47.nighthaze.Lift"), 0.f,
		TEXT("Night haze: metres the haze's floor stands over the ground under the eye."));
	TAutoConsoleVariable<float> CvHazeIndoor(TEXT("s47.nighthaze.Indoor"), .3f,
		TEXT("Night haze: share kept while the player is indoors (the fog is the whole world's; the windows still show it)."));
	TAutoConsoleVariable<float> CvHeadScatter(TEXT("s47.nighthaze.HeadScatter"), .4f,
		TEXT("Night haze: the truck's headlights' volumetric scattering with the haze on (0, .4, .8). Without the haze .8, as before."));
	TAutoConsoleVariable<float> CvLampScatter(TEXT("s47.nighthaze.LampScatter"), 0.f,
		TEXT("Night haze: the exterior lamps' volumetric scattering is multiplied by this while the haze is on (1: as before; 0, the default: CinematicFog/OPPSKRIFT.md, one beam per place; at .5 and 1 the lit air rose over the stars, pictures 19 Nov)."));
	TAutoConsoleVariable<float> CvHazePhase(TEXT("s47.nighthaze.Phase"), -1.f,
		TEXT("Night haze: the volumetric fog's scattering distribution (g, -.9 to .9) while the haze is on. Negative: the lookdev's own (.35), as before."));
	TAutoConsoleVariable<float> CvMoonScatter(TEXT("s47.nighthaze.MoonScatter"), 1.f,
		TEXT("Night haze: the moon's volumetric scattering is multiplied by this while the haze is on (1: as before; the moonlit haze is the faint blue)."));
	TAutoConsoleVariable<float> CvHazeReach(TEXT("s47.nighthaze.Reach"), 260.f,
		TEXT("Night haze: metres of the volumetric fog (its lit froxels) with the haze on, at least the fog's own. 0: the fog's own."));

	// ---- heat haze ----
	TAutoConsoleVariable<float> CvHeat(TEXT("s47.heathaze"), 1.f,
		TEXT("ATMOS-20261119 heat haze: strength of the shimmer near the ground at distance on a hot afternoon. 0: none."));
	TAutoConsoleVariable<float> CvHeatForce(TEXT("s47.heathaze.Force"), -1.f,
		TEXT("Heat haze: the afternoon's heat held at this value (0 to 1) for pictures; negative: the day's own."));
	TAutoConsoleVariable<float> CvHeatPixels(TEXT("s47.heathaze.Pixels"), 1.6f,
		TEXT("Heat haze: the shimmer's largest displacement in pixels at 1080 lines (scaled with the view)."));

	// ---- the longer dusk ----
	TAutoConsoleVariable<float> CvStretch(TEXT("s47.dusk.Stretch"), 15.f,
		TEXT("ATMOS-20261119: minutes the light runs ahead at 17:45 so the low sun and the rose after sunset last longer (FS47Sky::LightClock). 0: as before. Stars and game clock untouched."));

	constexpr const TCHAR* HeatMaterialPath = TEXT("/Game/Signal47/Look/M_S47HeatHaze.M_S47HeatHaze");

	S47Atmos::FState GState;
	float HazeNow = 0.f, HeatNow = 0.f;
	TWeakObjectPtr<APostProcessVolume> HeatVolume;
	TWeakObjectPtr<UMaterialInstanceDynamic> HeatMid;
	bool bHeatMissingSaid = false, bHeatOnSaid = false, bHazeSaid = false;

	double Smooth(double A, double B, double X) { const double K = FMath::Clamp((X - A) / (B - A), 0.0, 1.0); return K * K * (3 - 2 * K); }
}

S47Atmos::FState& S47Atmos::State() { return S47AtmosLocal::GState; }

double S47Atmos::HeatAt(int32 HighF, double Clock, double Cloud, double Rain, double Dust)
{
	using namespace S47AtmosLocal;
	const double H = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0) / 3600.0;
	// A 72 F day has none, an 86 F day all of it; the ground is hottest from early afternoon, gone as the sun gets low (sunset 18:27).
	const double Warm = Smooth(72.0, 86.0, double(HighF));
	const double Hour = Smooth(11.5, 13.5, H) * (1.0 - Smooth(16.75, 18.25, H));
	return FMath::Clamp(Warm * Hour * (1.0 - .7 * FMath::Clamp(Cloud, 0.0, 1.0)) * (1.0 - FMath::Clamp(Rain, 0.0, 1.0)) * (1.0 - .6 * FMath::Clamp(Dust, 0.0, 1.0)), 0.0, 1.0);
}

double S47Atmos::DuskStretchMinutes() { return FMath::Clamp(double(S47AtmosLocal::CvStretch.GetValueOnGameThread()), 0.0, 30.0); }
float S47Atmos::HeadlightScatter() { return S47AtmosLocal::HazeNow > .01f ? FMath::Clamp(S47AtmosLocal::CvHeadScatter.GetValueOnGameThread(), 0.f, 4.f) : .8f; }
float S47Atmos::LampScatter(float Unscaled) { using namespace S47AtmosLocal; return Unscaled * FMath::Lerp(1.f, FMath::Max(0.f, CvLampScatter.GetValueOnGameThread()), FMath::Clamp(HazeNow, 0.f, 1.f)); }
float S47Atmos::NightHazePhase(float Otherwise)
{
	using namespace S47AtmosLocal;
	const float G = CvHazePhase.GetValueOnGameThread();
	return HazeNow > .01f && G >= 0.f ? FMath::Lerp(Otherwise, FMath::Min(G, .9f), FMath::Clamp(HazeNow, 0.f, 1.f)) : Otherwise;
}
float S47Atmos::MoonScatter(float Unscaled) { using namespace S47AtmosLocal; return Unscaled * FMath::Lerp(1.f, FMath::Max(0.f, CvMoonScatter.GetValueOnGameThread()), FMath::Clamp(HazeNow, 0.f, 1.f)); }
float S47Atmos::NightHazeNow() { return S47AtmosLocal::HazeNow; }
float S47Atmos::HeatHazeNow() { return S47AtmosLocal::HeatNow; }

float S47Atmos::NightHazeVolumetricDistance(float Otherwise)
{
	using namespace S47AtmosLocal;
	const float Reach = FMath::Max(0.f, CvHazeReach.GetValueOnGameThread()) * 100.f;
	return HazeNow > .001f && Reach > Otherwise ? FMath::Lerp(Otherwise, Reach, FMath::Clamp(HazeNow * 4.f, 0.f, 1.f)) : Otherwise;
}

void S47Atmos::ApplyNightHaze(UExponentialHeightFogComponent* Fog, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed)
{
	using namespace S47AtmosLocal;
	if (!Fog) return;
	// Night only: in as the dusk deepens (the sky's Daylight under .45), whole by full dark; less indoors.
	const float Night = 1.f - float(Smooth(.05, .45, FMath::Clamp(double(Daylight), 0.0, 1.0)));
	const float Open = float(FMath::Lerp(double(FMath::Clamp(CvHazeIndoor.GetValueOnGameThread(), 0.f, 1.f)), 1.0, FMath::Clamp(GState.Outdoors, 0.0, 1.0)));
	const float K = bAllowed && FogTier > 0 ? FMath::Max(0.f, CvHaze.GetValueOnGameThread()) * Night * Open : 0.f;
	HazeNow = K;
	const float Density = K * FMath::Max(0.f, CvHazeDensity.GetValueOnGameThread());
	// The layer's floor: the ground under the eye (the eye stands 1.7 m over it on foot, about 2 in the cab), relative to the fog's own
	// height. Out in the land the ground is never far from that; on a mesa top the haze lies on the mesa, which is what one sees there.
	const float Floor = float(EyeUE.Z) - 170.f + CvHazeLift.GetValueOnGameThread() * 100.f - float(Fog->GetComponentLocation().Z);
	const float Falloff = FMath::Clamp(CvHazeFalloff.GetValueOnGameThread(), .05f, 2.f);
	FExponentialHeightFogData Second = Fog->SecondFogData;
	// (half a metre of movement or a thousandth of the density: the fog's render state is not rebuilt every frame for nothing)
	if (!FMath::IsNearlyEqual(Second.FogDensity, Density, .00002f) || !FMath::IsNearlyEqual(Second.FogHeightOffset, Floor, 50.f) || !FMath::IsNearlyEqual(Second.FogHeightFalloff, Falloff, .001f))
	{
		Second.FogDensity = Density; Second.FogHeightOffset = Floor; Second.FogHeightFalloff = Falloff;
		Fog->SetSecondFogData(Second);
	}
	if (!bHazeSaid && K > .5f)
	{
		bHazeSaid = true;
		UE_LOG(LogS47Atmos, Display, TEXT("S47: night haze on: density %.4f, falloff %.2f, floor %.1f m under the fog's height, volumetric reach %.0f m"),
			Density, Falloff, -Floor / 100.f, Fog->VolumetricFogDistance / 100.f);
	}
}

void S47Atmos::StepHeatHaze(AS47Web* W, float Daylight)
{
	using namespace S47AtmosLocal;
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	const float Force = CvHeatForce.GetValueOnGameThread();
	const double Heat = Force >= 0.f ? FMath::Clamp(double(Force), 0.0, 1.0) : GState.Heat;
	// by day, out in the open: none at night or in the morning (HeatAt's hours), none under a roof, none in the finale's sky
	const float K = W->Area() == TEXT("roswell") ? 0.f : FMath::Max(0.f, CvHeat.GetValueOnGameThread()) * float(Heat) * float(Smooth(.6, .95, double(Daylight))) * float(FMath::Clamp(GState.Outdoors, 0.0, 1.0));
	HeatNow = K;
	APostProcessVolume* V = HeatVolume.Get();
	if (V && V->GetWorld() != World) V = nullptr;
	if (K <= .002f)
	{
		if (V && V->bEnabled) { V->Settings.WeightedBlendables.Array.Reset(); V->bEnabled = false; }
		return;
	}
	UMaterialInterface* Mat = HeatMid.IsValid() ? nullptr : LoadObject<UMaterialInterface>(nullptr, HeatMaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!HeatMid.IsValid() && !Mat)
	{
		if (!bHeatMissingSaid) { bHeatMissingSaid = true; UE_LOG(LogS47Atmos, Warning, TEXT("S47: heat haze asked for but %s is missing: nothing drawn (Tools/atmos/make_heathaze.sh)"), HeatMaterialPath); }
		return;
	}
	if (!V)
	{
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		V = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, SP);
		if (!V) return;
		V->bUnbound = true;
		V->Priority = .5f; // over the game's global volume (0), under Look86 (1) and the gas station's shop (10); it sets no field of its own
		V->BlendWeight = 1.f;
		HeatVolume = V;
		HeatMid.Reset();
	}
	UMaterialInstanceDynamic* D = HeatMid.Get();
	if (!D || D->GetOuter() != V)
	{
		if (!Mat) Mat = LoadObject<UMaterialInterface>(nullptr, HeatMaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mat) return;
		D = UMaterialInstanceDynamic::Create(Mat, V);
		HeatMid = D;
	}
	D->SetScalarParameterValue(TEXT("Strength"), K);
	D->SetScalarParameterValue(TEXT("Pixels"), FMath::Max(0.f, CvHeatPixels.GetValueOnGameThread()));
	TArray<FWeightedBlendable>& A = V->Settings.WeightedBlendables.Array;
	if (A.Num() != 1 || A[0].Object != D) { A.Reset(); A.Add(FWeightedBlendable(1.f, D)); }
	V->bEnabled = true;
	if (!bHeatOnSaid) { bHeatOnSaid = true; UE_LOG(LogS47Atmos, Display, TEXT("S47: heat haze drawn (strength %.2f, heat %.2f)"), K, Heat); }
}

bool S47Atmos::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* What, const FString& Got = FString())
	{
		Lines.Add(FString::Printf(TEXT("%s atmos: %s%s%s"), bPass ? TEXT("ok  ") : TEXT("FAIL"), What, Got.IsEmpty() ? TEXT("") : TEXT(" "), *Got));
		bOk &= bPass;
	};
	// ---- the light's clock: the game's own outside 16:30-18:48, monotonic, slower over sunset ----
	{
		bool bMono = true, bSame = true;
		double Last = -1, Slowest = 9;
		for (int32 Sec = 0; Sec < 86400; Sec += 30)
		{
			const double L = FS47Sky::LightClock(Sec, 20);
			bMono &= L > Last;
			if (Last >= 0 && Sec >= 17 * 3600 + 50 * 60 && Sec <= 18 * 3600 + 45 * 60) Slowest = FMath::Min(Slowest, (L - Last) / 30);
			Last = L;
			if (Sec <= 16 * 3600 + 30 * 60 || Sec >= 18 * 3600 + 48 * 60) bSame &= L == Sec;
			bSame &= FS47Sky::LightClock(Sec, 0) == Sec;
		}
		Check(bMono && bSame && Slowest < .6 && Slowest > .4, TEXT("light clock: the game's own outside 16:30-18:48 (and with no stretch), monotonic, about half speed over sunset"),
			FString::Printf(TEXT("slowest %.2f"), Slowest));
		// the low-sun band (light 18:05 to 18:48) lasts longer on the game's clock
		double In = -1, Out = -1;
		for (int32 Sec = 16 * 3600; Sec < 19 * 3600; Sec += 10)
		{
			const double L = FS47Sky::LightClock(Sec, 20);
			if (In < 0 && L >= 18 * 3600 + 5 * 60) In = Sec;
			if (Out < 0 && L >= 18 * 3600 + 48 * 60) Out = Sec;
		}
		Check(Out - In > 55 * 60, TEXT("light clock: the light of 18:05 to 18:48 lasts about an hour of the game's clock"), FString::Printf(TEXT("%.0f min"), (Out - In) / 60));
	}
	// ---- the stars and the dark keep the game's clock ----
	{
		FS47Sky A, B; B.DuskStretchMin = 20;
		bool bStars = true, bDark = true, bNight = true;
		FString Where;
		for (int32 Min = 12 * 60; Min < 36 * 60; ++Min)
		{
			A.SetClock(Min * 60.0); B.SetClock(Min * 60.0);
			const bool bS = A.StarDimming() == B.StarDimming(), bD = (A.Daylight() < .1) == (B.Daylight() < .1);
			const bool bN = Min < 18 * 60 + 48 || (A.Daylight() == B.Daylight() && A.Twilight == B.Twilight && A.SunDir == B.SunDir && A.FogColor == B.FogColor);
			if ((!bS || !bD || !bN) && Where.IsEmpty()) Where = FString::Printf(TEXT("first at %02d:%02d (stars %d dark %d night %d; daylight %.4f / %.4f)"), (Min / 60) % 24, Min % 60, bS, bD, bN, A.Daylight(), B.Daylight());
			bStars &= bS; bDark &= bD; bNight &= bN;
		}
		Check(bStars, TEXT("dusk stretch: the stars come out on the game's clock exactly as before"), Where);
		Check(bDark && bNight, TEXT("dusk stretch: the dark (daylight under .1) at the same minute, and the night from 18:48 exactly as before"), Where);
		A.SetClock(18 * 3600 + 10 * 60); B.SetClock(18 * 3600 + 10 * 60);
		Check(B.Daylight() <= A.Daylight() && B.SunDir.Y < A.SunDir.Y, TEXT("dusk stretch: at 18:10 the light is a little further on (the low sun, not more day)"));
	}
	// ---- the heat ----
	Check(S47Atmos::HeatAt(90, 15 * 3600, 0, 0, 0) == 1 && S47Atmos::HeatAt(90, 9 * 3600, 0, 0, 0) == 0 && S47Atmos::HeatAt(90, 20 * 3600, 0, 0, 0) == 0
		&& S47Atmos::HeatAt(70, 15 * 3600, 0, 0, 0) == 0 && S47Atmos::HeatAt(80, 15 * 3600, .5, 0, 0) < S47Atmos::HeatAt(80, 15 * 3600, 0, 0, 0)
		&& S47Atmos::HeatAt(90, 15 * 3600, 0, 1, 0) == 0,
		TEXT("heat: a hot afternoon only (none in the morning, at night, on a cool day or in the rain; less under cloud)"));
	return bOk;
}
