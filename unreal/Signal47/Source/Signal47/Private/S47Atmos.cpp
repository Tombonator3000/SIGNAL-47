#include "S47Atmos.h"

#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "UObject/UObjectIterator.h"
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
	// Off by default (ATMOS2 pictures 19 Nov, ~/scratch-bm/atmos2-pairs): with only the beams scattering (the flashlight, the headlights,
	// the chosen lamps) and the rest at a share, the open star sky stays within about 1 % (zenith +1.3, horizon +0.6), but where a beam
	// lights the haze in front of the stars (the headlights through the windscreen +36 %, the flashlight in the desert +6 %) or the lamps'
	// own glow of before is less (the array -8 %, the farm -8 %) the sky changes more than 2 %. Tom's rule on the star sky decides: 1 to try it.
	TAutoConsoleVariable<float> CvHaze(TEXT("s47.nighthaze"), 0.f,
		TEXT("ATMOS-20261119 night haze: strength of the ground-hugging haze at night (the height fog's second layer, lit by the volumetric fog). 0, the default: none, as before; 1 to try it."));
	TAutoConsoleVariable<float> CvHazeDensity(TEXT("s47.nighthaze.Density"), .10f,
		TEXT("Night haze: fog density at the ground under the eye (F10's light mist is .04, about 100 m)."));
	TAutoConsoleVariable<float> CvHazeFalloff(TEXT("s47.nighthaze.Falloff"), 4.f,
		TEXT("Night haze: height falloff (Unreal's; 4 halves the haze about every 2.5 m up, 5 at most). What reaches the sky above the eye goes as Density / Falloff (pictures 19 Nov: .06 / .9 lifted the zenith 0.5 of 255)."));
	TAutoConsoleVariable<float> CvHazeLift(TEXT("s47.nighthaze.Lift"), 0.f,
		TEXT("Night haze: metres the haze's floor stands over the ground under the eye."));
	TAutoConsoleVariable<float> CvHazeIndoor(TEXT("s47.nighthaze.Indoor"), .3f,
		TEXT("Night haze: share kept while the player is indoors (the fog is the whole world's; the windows still show it)."));
	TAutoConsoleVariable<float> CvHeadScatter(TEXT("s47.nighthaze.HeadScatter"), .5f,
		TEXT("Night haze: the truck's headlights' volumetric scattering with the haze on (0, .4, .8). Without the haze .8, as before."));
	TAutoConsoleVariable<float> CvLampScatter(TEXT("s47.nighthaze.LampScatter"), .4f,
		TEXT("Night haze: every light but the beams keeps this share of its volumetric scattering while the haze is on (the haze is denser: about as much lit air round them as before). 1: all of it; 0: only the beams (OPPSKRIFT.md, one beam per place)."));
	TAutoConsoleVariable<float> CvHazePhase(TEXT("s47.nighthaze.Phase"), -1.f,
		TEXT("Night haze: the volumetric fog's scattering distribution (g, -.9 to .9) while the haze is on. Negative: the lookdev's own (.35), as before."));
	TAutoConsoleVariable<float> CvMoonScatter(TEXT("s47.nighthaze.MoonScatter"), 1.f,
		TEXT("Night haze: the moon's volumetric scattering is multiplied by this while the haze is on (1: as before; the moonlit haze is the faint blue)."));
	// ATMOS2: only the chosen beam lights scatter in the haze (OPPSKRIFT.md: one beam per place, the rest at 0). A light is a beam when it
	// carries the component tag S47Beam (the flashlight, the truck's headlights) or its name holds one of these words (comma list).
	TAutoConsoleVariable<FString> CvBeams(TEXT("s47.nighthaze.Beams"), TEXT("EastWingBeam,S47Exterior_Yard02,S47Exterior_WestSouth,S47FarmLightYardLight,S47TownLight_feed_porch_door,S47TownLight_sheriff_lamp_e1"),
		TEXT("Night haze: names (parts of) of the lamps that keep a beam in the haze besides the flashlight and the headlights; every other light scatters 0 while the haze is on."));
	TAutoConsoleVariable<float> CvLampBeam(TEXT("s47.nighthaze.LampBeam"), 1.2f,
		TEXT("Night haze: the volumetric scattering of a chosen beam lamp (s47.nighthaze.Beams) while the haze is on."));
	TAutoConsoleVariable<int32> CvBeamPass(TEXT("s47.nighthaze.BeamPass"), 1,
		TEXT("Night haze: 1 puts every light but the beams at 0 scattering while the haze is on (and back after); 0 leaves them as they are."));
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
	TAutoConsoleVariable<float> CvStretch(TEXT("s47.dusk.Stretch"), 0.f,
		TEXT("ATMOS2-20261119: minutes the light lags at 18:50 so the gold and the rose after sunset last longer and the deep blue less (FS47Sky::LightClock; 12 suggested, 15 at most). 0: as before. The stars' fade-in follows the light; the star field and the game clock are untouched, the night the same from 18:58."));

	// ---- the rose afterglow (ATMOS2) ----
	TAutoConsoleVariable<float> CvRose(TEXT("s47.dusk.Rose"), 1.f,
		TEXT("ATMOS2-20261119: the rose afterglow after sunset (Tom's target): a rose veil over the sky and rose in the sky's light on the land. 0: none, as before."));
	TAutoConsoleVariable<float> CvRoseVeil(TEXT("s47.dusk.RoseVeil"), .38f, TEXT("Rose afterglow: the veil's opacity over the sky at its fullest."));
	TAutoConsoleVariable<float> CvRoseGain(TEXT("s47.dusk.RoseGain"), 2.2f, TEXT("Rose afterglow: the veil's brightness (times the sky's own at that light)."));
	TAutoConsoleVariable<float> CvRoseSat(TEXT("s47.dusk.RoseSat"), .3f, TEXT("Rose afterglow: 0 a soft dusty rose, 1 a saturated salmon pink (Tom's target)."));
	TAutoConsoleVariable<float> CvRoseSky(TEXT("s47.dusk.RoseSky"), .6f, TEXT("Rose afterglow: how far the sky's light on the land turns rose at its fullest."));
	float RoseK = 0.f;
	TWeakObjectPtr<UStaticMeshComponent> RoseVeil;
	TWeakObjectPtr<UMaterialInstanceDynamic> RoseMid;
	bool bRoseTried = false;

	constexpr const TCHAR* HeatMaterialPath = TEXT("/Game/Signal47/Look/M_S47HeatHaze.M_S47HeatHaze");

	S47Atmos::FState GState;
	// the lights the beam pass has put at 0 (or raised to a beam), with what they had
	TMap<TWeakObjectPtr<ULightComponent>, float> Saved;
	TArray<TWeakObjectPtr<ULocalLightComponent>> Known;
	double KnownAt = -100; int32 Fights = 0;
	bool IsBeam(const ULightComponent* L, const TArray<FString>& Words)
	{
		if (!L) return false;
		if (L->ComponentHasTag(S47Atmos::BeamTag)) return true;
		const FString Name = L->GetName();
		for (const FString& W : Words) if (!W.IsEmpty() && Name.Contains(W)) return true;
		// (the town's rebuilt buildings tag theirs S47TownLight_<building>_<id>)
		for (const FName& T : L->ComponentTags) { const FString Tag = T.ToString(); for (const FString& W : Words) if (!W.IsEmpty() && Tag.Contains(W)) return true; }
		return false;
	}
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
double S47Atmos::RoseAt(double El, double Clock)
{
	using namespace S47AtmosLocal;
	const double S = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0);
	// in as the sun's limb goes under the mesas (+3 to 0 degrees), whole to -3.5, out by -6.5 (civil dusk), the first faint stars
	// coming through its end; an evening thing only, and nothing on the game's clock from 19:10 whatever the light does
	// (Tom 19 Nov, his arrow on the dusk series: the rose until about 18:45, then a glide of a quarter of an hour or more through the
	// blue hour, the lamps on, to the night by about 19:05: out from -3.5 to -6.5 degrees is 18:46 to 19:03 on an unstretched clock)
	const double In = Smooth(3.0, 0.0, El), Out = 1.0 - Smooth(-3.5, -6.5, El);
	const double Before = S > 12 * 3600 ? 1.0 - Smooth(19 * 3600 + 5 * 60, 19 * 3600 + 10 * 60, S) : 0.0;
	return FMath::Clamp(In * Out * Before, 0.0, 1.0);
}
float S47Atmos::RoseNow() { return S47AtmosLocal::RoseK; }
FLinearColor S47Atmos::RoseColor() { return FMath::Lerp(FLinearColor(1.f, .62f, .66f), FLinearColor(1.f, .38f, .45f), FMath::Clamp(S47AtmosLocal::CvRoseSat.GetValueOnGameThread(), 0.f, 1.f)); }
float S47Atmos::RoseSkyShare() { return FMath::Clamp(S47AtmosLocal::CvRoseSky.GetValueOnGameThread(), 0.f, 1.f); }

void S47Atmos::StepRose(UWorld* World, double LightSunElevDeg, double GameClockOfDay, double Daylight)
{
	using namespace S47AtmosLocal;
	RoseK = float(FMath::Max(0.0, double(CvRose.GetValueOnGameThread())) * RoseAt(LightSunElevDeg, GameClockOfDay));
	if (!World) return;
	const float A = FMath::Clamp(CvRoseVeil.GetValueOnGameThread(), 0.f, 1.f) * FMath::Min(RoseK, 1.f);
	UStaticMeshComponent* C = RoseVeil.Get();
	if (C && C->GetWorld() != World) C = nullptr;
	if (A < .005f) { if (C && C->IsVisible()) C->SetVisibility(false); return; }
	if (!C)
	{
		bRoseTried = true;
		UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Trans_2S.M_Web_Unlit_Trans_2S"));
		AActor* Owner = nullptr;
		if (TActorIterator<AS47Web> It(World); It) Owner = *It;
		if (!Ball || !Base || !Owner) return;
		// as the weather's veil (FS47Sky::DrawVeil): a sphere 18 km round the eye, inside the dome (30 km), past the land's mesas
		C = NewObject<UStaticMeshComponent>(Owner, TEXT("S47RoseVeil"));
		C->SetupAttachment(Owner->GetRootComponent());
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Ball);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->bAffectDistanceFieldLighting = false;
		C->bVisibleInReflectionCaptures = false;
		C->bVisibleInRealTimeSkyCaptures = false;
		C->SetVisibleInRayTracing(false);
		C->SetWorldScale3D(FVector(35000.f));
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base, C);
		C->SetMaterial(0, D);
		C->RegisterComponent();
		RoseVeil = C; RoseMid = D;
		UE_LOG(LogS47Atmos, Display, TEXT("S47: rose afterglow veil built"));
	}
	if (APlayerController* PC = World->GetFirstPlayerController()) if (PC->PlayerCameraManager) C->SetWorldLocation(PC->PlayerCameraManager->GetCameraLocation());
	if (UMaterialInstanceDynamic* D = RoseMid.Get())
	{
		// as bright as the sky it lies over is at that light (the dusk's Daylight about .1 to .5), salmon low, rose higher by the dome's own gradient
		const float Gain = FMath::Max(0.f, CvRoseGain.GetValueOnGameThread()) * float(FMath::Lerp(.06, .5, FMath::Clamp(Daylight, 0.0, 1.0)));
		D->SetVectorParameterValue(TEXT("Color"), RoseColor() * Gain);
		D->SetScalarParameterValue(TEXT("Opacity"), A);
	}
	if (!C->IsVisible()) C->SetVisibility(true);
}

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
	const float Falloff = FMath::Clamp(CvHazeFalloff.GetValueOnGameThread(), .05f, 5.f);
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

const FName S47Atmos::BeamTag(TEXT("S47Beam"));

float S47Atmos::LampScatterFor(const ULightComponent* L, float Unscaled)
{
	using namespace S47AtmosLocal;
	if (HazeNow <= .01f) return Unscaled;
	TArray<FString> Words; CvBeams.GetValueOnGameThread().ParseIntoArray(Words, TEXT(","));
	return IsBeam(L, Words) ? FMath::Max(0.f, CvLampBeam.GetValueOnGameThread()) : LampScatter(Unscaled);
}

void S47Atmos::StepBeams(UWorld* World, const FVector& EyeUE)
{
	using namespace S47AtmosLocal;
	if (!World) return;
	const bool bOn = HazeNow > .01f && CvBeamPass.GetValueOnGameThread() != 0;
	if (!bOn)
	{
		if (Saved.Num())
		{
			for (const auto& P : Saved) if (ULightComponent* L = P.Key.Get()) L->SetVolumetricScatteringIntensity(P.Value);
			UE_LOG(LogS47Atmos, Display, TEXT("S47: night haze beams: %d lights given back their scattering"), Saved.Num());
			Saved.Reset();
		}
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (Now - KnownAt > 1.0 || Now < KnownAt)
	{
		KnownAt = Now; Known.Reset();
		for (TObjectIterator<ULocalLightComponent> It; It; ++It) if (It->GetWorld() == World && !It->IsTemplate()) Known.Add(*It);
	}
	TArray<FString> Words; CvBeams.GetValueOnGameThread().ParseIntoArray(Words, TEXT(","));
	const float Lamp = FMath::Max(0.f, CvLampBeam.GetValueOnGameThread());
	const float Other = FMath::Max(0.f, CvLampScatter.GetValueOnGameThread());
	for (const TWeakObjectPtr<ULocalLightComponent>& W : Known)
	{
		ULocalLightComponent* L = W.Get();
		if (!L || L->ComponentHasTag(BeamTag)) continue; // (the flashlight and the headlights set their own each frame)
		// (a light made to scatter more than Unreal's default 1 is an effect of its own: the shed's shafts, the massive light, the
		// UFOs' beams, the invasion's floods. They keep theirs; so does one this pass has already taken down)
		if (L->VolumetricScatteringIntensity > 1.01f && !Saved.Contains(L)) continue;
		const bool bBeam = IsBeam(L, Words);
		const float Cur = L->VolumetricScatteringIntensity;
		float* Was = Saved.Find(L);
		float Orig = Was ? *Was : Cur;
		// the others keep a share of what they had (s47.nighthaze.LampScatter): the haze is denser, so the air round them is about as
		// lit as it was without it, not more (the star sky over the lamps as before) and not less
		float Want = bBeam ? Lamp : Orig * Other;
		if (FMath::IsNearlyEqual(Cur, Want)) continue;
		if (Was) { Orig = *Was = Cur; Want = bBeam ? Lamp : Orig * Other; ++Fights; if (FMath::IsNearlyEqual(Cur, Want)) continue; } // its owner set it again since
		else Saved.Add(L, Cur);
		L->SetVolumetricScatteringIntensity(Want);
		// (a beam is shaped by what stands in its way: its volumetric shadow on, OPPSKRIFT.md after Faucher)
		if (bBeam && !L->bCastVolumetricShadow) L->SetCastVolumetricShadow(true);
	}
}

void S47Atmos::LogLights(UWorld* World, const FVector& EyeUE, float RadiusM, const FString& Label)
{
	using namespace S47AtmosLocal;
	if (!World) return;
	int32 N = 0;
	for (TObjectIterator<ULocalLightComponent> It; It; ++It)
	{
		ULocalLightComponent* L = *It;
		if (L->GetWorld() != World || L->IsTemplate() || !L->IsVisible() || L->Intensity <= 0.f) continue;
		const double D = FVector::Dist(L->GetComponentLocation(), EyeUE) / 100.0;
		if (D > RadiusM) continue;
		const float* Was = Saved.Find(L);
		UE_LOG(LogS47Atmos, Display, TEXT("S47: light %s: %s%s (%s, owner %s) %.0f m, intensity %.1f, scatter %.2f%s, shadow %d volshadow %d%s"),
			*Label, *L->GetName(), L->ComponentTags.Num() ? *(TEXT(" [") + L->ComponentTags[0].ToString() + TEXT("]")) : TEXT(""), *L->GetClass()->GetName(), L->GetOwner() ? *L->GetOwner()->GetName() : TEXT("-"), D, L->Intensity,
			L->VolumetricScatteringIntensity, Was ? *FString::Printf(TEXT(" (was %.2f)"), *Was) : TEXT(""), L->CastShadows ? 1 : 0, L->bCastVolumetricShadow ? 1 : 0,
			L->ComponentHasTag(S47Atmos::BeamTag) ? TEXT(" BEAM") : TEXT(""));
		++N;
	}
	UE_LOG(LogS47Atmos, Display, TEXT("S47: lights %s: %d lit within %.0f m (beam pass: %d saved, %d set again by their owners)"), *Label, N, RadiusM, Saved.Num(), Fights);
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
	// ---- the light's clock (ATMOS2): the game's own outside 18:20-19:20, monotonic, slower through the rose, faster in the blue ----
	{
		bool bMono = true, bSame = true;
		double Last = -1, Slowest = 9, Fastest = 0;
		for (int32 Sec = 0; Sec < 86400; Sec += 30)
		{
			const double L = FS47Sky::LightClock(Sec, 12);
			bMono &= L > Last;
			if (Last >= 0 && Sec > 18 * 3600 + 20 * 60 && Sec <= 19 * 3600 + 20 * 60) { Slowest = FMath::Min(Slowest, (L - Last) / 30); Fastest = FMath::Max(Fastest, (L - Last) / 30); }
			Last = L;
			if (Sec <= 18 * 3600 + 20 * 60 || Sec >= 19 * 3600 + 20 * 60) bSame &= L == Sec;
			bSame &= FS47Sky::LightClock(Sec, 0) == Sec;
		}
		Check(bMono && bSame && Slowest < .7 && Fastest < 1.9, TEXT("light clock: the game's own outside 18:20-19:20 (and with no stretch), monotonic, slower through the rose, under twice as fast after"),
			FString::Printf(TEXT("slowest %.2f fastest %.2f"), Slowest, Fastest));
		// the rose: the light's sun from +.6 to -5 degrees (light 18:21 to 18:52), 32 game minutes without the stretch
		double In = -1, Out = -1;
		for (int32 Sec = 17 * 3600; Sec < 20 * 3600; Sec += 10)
		{
			const double L = FS47Sky::LightClock(Sec, 12);
			if (In < 0 && L >= 18 * 3600 + 21 * 60) In = Sec;
			if (Out < 0 && L >= 18 * 3600 + 52 * 60) Out = Sec;
		}
		Check((Out - In) / 60 > 40, TEXT("light clock: the rose afterglow (light 18:21-18:52, 31 min before) lasts about 42 game minutes"), FString::Printf(TEXT("%.0f min"), (Out - In) / 60));
	}
	// ---- the night sky the same from 19:20, the game's dark never moved ----
	{
		FS47Sky A, B; B.DuskStretchMin = 12;
		bool bStars = true, bNight = true, bGameDark = true;
		double DarkA = -1, DarkB = -1;
		FString Where;
		for (int32 Min = 12 * 60; Min < 36 * 60; ++Min)
		{
			A.SetClock(Min * 60.0); B.SetClock(Min * 60.0);
			const bool bS = Min < 19 * 60 + 20 || Min >= 24 * 60 || A.StarDimming() == B.StarDimming(); // (the fade-in follows the light; the night is the same)
			const bool bN = Min < 19 * 60 + 20 || Min >= 24 * 60 || (A.Daylight() == B.Daylight() && A.Twilight == B.Twilight && A.SunDir == B.SunDir && A.FogColor == B.FogColor);
			bGameDark &= A.DaylightGame == B.DaylightGame && A.DaylightGame == A.Daylight();
			if (DarkA < 0 && Min > 18 * 60 && A.Daylight() < .1) DarkA = Min;
			if (DarkB < 0 && Min > 18 * 60 && B.Daylight() < .1) DarkB = Min;
			if ((!bS || !bN || !bGameDark) && Where.IsEmpty()) Where = FString::Printf(TEXT("first at %02d:%02d (stars %d night %d game dark %d)"), (Min / 60) % 24, Min % 60, bS, bN, bGameDark ? 1 : 0);
			bStars &= bS; bNight &= bN;
		}
		Check(bStars && bNight, TEXT("dusk stretch: the stars' fade-in follows the light, and from 19:20 the sky, the stars and the light are exactly as before"), Where);
		Check(bGameDark, TEXT("dusk stretch: the game's dark (DaylightGame, for the rules) is the clock's, stretch or not"), FString::Printf(TEXT("%s; the light's dark %02d:%02d, stretched %02d:%02d"), *Where, int32(DarkA) / 60, int32(DarkA) % 60, int32(DarkB) / 60, int32(DarkB) % 60));
		A.SetClock(18 * 3600 + 45 * 60); B.SetClock(18 * 3600 + 45 * 60);
		Check(B.Daylight() >= A.Daylight() && B.SunDir.Y > A.SunDir.Y, TEXT("dusk stretch: at 18:45 the light is behind (the rose still on)"));
	}
	// ---- the rose afterglow: only around sunset and after it, none by day or at night ----
	Check(S47Atmos::RoseAt(-2, 18 * 3600 + 40 * 60) > .99 && S47Atmos::RoseAt(5, 18 * 3600) == 0 && S47Atmos::RoseAt(-8, 19 * 3600) == 0 && S47Atmos::RoseAt(-2, 19 * 3600 + 20 * 60) == 0
		&& S47Atmos::RoseAt(-2, 5 * 3600) == 0, TEXT("rose afterglow: whole with the sun 2 degrees under in the evening, none in the day, the night or the morning"));
	// ---- the heat ----
	Check(S47Atmos::HeatAt(90, 15 * 3600, 0, 0, 0) == 1 && S47Atmos::HeatAt(90, 9 * 3600, 0, 0, 0) == 0 && S47Atmos::HeatAt(90, 20 * 3600, 0, 0, 0) == 0
		&& S47Atmos::HeatAt(70, 15 * 3600, 0, 0, 0) == 0 && S47Atmos::HeatAt(80, 15 * 3600, .5, 0, 0) < S47Atmos::HeatAt(80, 15 * 3600, 0, 0, 0)
		&& S47Atmos::HeatAt(90, 15 * 3600, 0, 1, 0) == 0,
		TEXT("heat: a hot afternoon only (none in the morning, at night, on a cool day or in the rain; less under cloud)"));
	return bOk;
}
