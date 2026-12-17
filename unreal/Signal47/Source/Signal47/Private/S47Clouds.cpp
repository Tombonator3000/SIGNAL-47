#include "S47Web.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialRenderProxy.h"
#include "MaterialShared.h"
#include "SceneInterface.h"
#include "RenderingThread.h"
#include <atomic>
#include "Misc/CommandLine.h"
#include "S47Three.h"

namespace
{
	TAutoConsoleVariable<float> CvDuskCloudAmb(TEXT("s47.dusk.CloudAmb"), .7f, TEXT("Twilight: the sky's mauve light on the clouds' bodies, times. 0: as before (dark blots with lit rims)."));
	// CLOUD-DOTS-20261203 (Tom 2 Dec 22:20 «Volumetric Clouds er prikkete innimellom»; night-20261202/clouds.md): on High the rays took
	// half the samples over up to 15 km, so a thin cloud's edge was hit or missed per traced pixel (quarter resolution, a dot every ~7
	// screen pixels). 1: High traces with the full sample count (Ultra twice), over at most 5 km per ray; the field camera's and the save
	// picture's captures and the start menu's shot changes are camera cuts, so no old cloud history fills the checkerboard. 0: as 0.9.237.
	TAutoConsoleVariable<int32> CvCloudQuality(TEXT("s47.clouds.Quality"), 1, TEXT("CLOUD-DOTS-20261203: fuller cloud sampling (High 1.0, Ultra 2.0, at most 5 km a ray) and camera cuts on captures and menu shot changes, against dotted thin clouds. 0: as 0.9.237 (High .5, 15 km, no cuts)."));
	// DUSK-SKY-20261204 (Tom: «Fix the overexposed sky at dusk», d255 r4.s.png at 19:35: a white sheet of blobby cloud over the dark land).
	// The exposure is fixed, so it is not the camera: the evening's broad cloud deck (cover about .45 until it thins toward 21:00) is lit
	// by the cloud-only moon light at its full night strength (0.3, whatever the moon's phase), and the clouds' strong forward scattering
	// (phase g .62) burns everything round the moon white. At full night the cover is .07-.15 and only a few clouds catch silver edges.
	// 1: while the deck is still up (cover over the night's, SmoothStep .16-.36) the cloud moon is s47.look.DuskSkyMoon as strong and
	// follows the moon's phase (never above a half moon's), and after the glow the deck is thinner (softer, less cut edges). The day,
	// the rose of the dusk itself and the full night keep their values; the stars, the dome, the fog and the exposure are not touched.
	TAutoConsoleVariable<int32> CvDuskSkyLook(TEXT("s47.look.DuskSky"), 1, TEXT("DUSK-SKY-20261204: the evening's cloud deck after the glow no longer burns white in the moon: its moon light is s47.look.DuskSkyMoon as strong (with the moon's phase) and its edges softer while the cover is over the night's. 0: as before."));
	TAutoConsoleVariable<float> CvDuskSkyMoon(TEXT("s47.look.DuskSkyMoon"), .25f, TEXT("DUSK-SKY-20261204: the cloud moon light on the evening deck, times (with s47.look.DuskSky 1)."));
	TAutoConsoleVariable<float> CvDuskSkyThin(TEXT("s47.look.DuskSkyThin"), .6f, TEXT("DUSK-SKY-20261204: the evening deck's extinction after the glow, times (with s47.look.DuskSky 1; softer edges)."));
	// How much of the evening's deck is still up over the night's own few clouds (0 at full night and by day's clear skies under .16).
	float DuskDeck(float Cover) { return CvDuskSkyLook.GetValueOnGameThread() != 0 ? FMath::SmoothStep(.16f, .36f, Cover) : 0.f; }
	// N51-CLOUD-NIGHT-20261205 (clouds-ref-20261205/PLAN.md step A; pics-269/01-craft-horizon-hold.png at 22:30: flat orange blots). The
	// cloud-only light's glow looked only at the sun's height, and the sky's sun came back to just under the horizon at 22:08 (the morning's
	// line wrapping; s47.sky.NightSunFix fixes that at the root): the clouds were lit orange at up to 18 times the moon from 22:05 to 22:55.
	// 1: no glow while there is no daylight, no evening and no sun (19:07 to 04:40); the dusk and the dawn keep theirs exactly. 0: as before.
	TAutoConsoleVariable<int32> CvNightGlowFix(TEXT("s47.clouds.NightGlowFix"), 1, TEXT("N51-CLOUD-NIGHT-20261205: no set-sun glow on the clouds at night (no daylight, evening or sun; no orange clouds round 22:30). 0: as before."));
	// N51-CLOUD-NIGHT-20261205 (PLAN.md step E, C++ only): at full night the cloud moon light (0.3 whatever the moon) follows the moon: a
	// half moon as before, a full one up to s47.clouds.MoonNightMax as strong, a thin crescent weaker and none with the moon down or new
	// (the clouds dark masses against the stars); the moon also gives the clouds' shadow side a faint blue-grey (at most s47.clouds.MoonAmb
	// times the night's own ambient, in the Ambient the material has). The evening's deck keeps s47.look.DuskSky's own moon. 0: as before.
	TAutoConsoleVariable<int32> CvMoonNight(TEXT("s47.clouds.MoonNight"), 1, TEXT("N51-CLOUD-NIGHT-20261205: the clouds' moon light at full night follows the moon's phase and height (none with no moon) and gives the shadow side a faint blue-grey. 0: as before (0.3 always, no moon ambient)."));
	TAutoConsoleVariable<float> CvMoonNightMax(TEXT("s47.clouds.MoonNightMax"), 1.3f, TEXT("N51-CLOUD-NIGHT-20261205: the full moon's cloud light against the half moon's (with s47.clouds.MoonNight 1)."));
	TAutoConsoleVariable<float> CvMoonAmb(TEXT("s47.clouds.MoonAmb"), 1.5f, TEXT("N51-CLOUD-NIGHT-20261205: the moon's blue-grey on the clouds' shadow side at a full moon high, times the night's own cloud ambient (with s47.clouds.MoonNight 1; a half moon its share, no moon none)."));
	// N92-NIGHT-CLOUD-LIGHT-20261205 (pics-277 night-clouds-*: with the false glow gone the night's clouds were black, edgeless holes in the
	// stars, and a full moon at 01:00 changed nothing). Why: the clouds' only night light was the cloud light from the area's own moon light
	// (its authored rest direction, not the moon's disc in the sky), so the forward-scattered silver round the disc fell somewhere else, and
	// the night's emissive ambient ((.0035, .0045, .008) x .55, at most 2.5 times that with a full moon) is about a twelfth of the sky
	// behind them. 1: (a) a floor of s47.clouds.NightFloor times the night's ambient, the airglow and skyglow on them (dark blue-grey, never
	// warm); (b) the cloud moon light comes from the disc itself (the sky group's turn included; under 2 degrees held at 2 degrees, PLAN.md
	// GlowEl note), its strength by phase and height as s47.clouds.MoonNight has it; (c) a moon-lit body, s47.clouds.NightMoonBody times the
	// night's ambient at a full moon high, in the moon's cool colour, by phase and height, none with no moon; (d) the night's extinction
	// s47.clouds.NightThin times (softer, fading fringes; the material has no edge parameter). All fade out as the daylight comes (D .2), as
	// N-51's moon does. The stars, the dome, the fog and the exposure are not touched. 0: as d277.
	TAutoConsoleVariable<int32> CvNightLit(TEXT("s47.clouds.NightLit"), 1, TEXT("N92-NIGHT-CLOUD-LIGHT-20261205: the night's clouds faint blue-grey (a skyglow floor), lit from the moon's disc itself with silver toward it and a faint moon-lit body by phase and height, softer fringes. 0: as d277 (black holes in the stars)."));
	TAutoConsoleVariable<float> CvNightFloor(TEXT("s47.clouds.NightFloor"), 10.f, TEXT("N92-NIGHT-CLOUD-LIGHT-20261205: the clouds' night floor (airglow, skyglow), times the night's own cloud ambient (.0035 .0045 .008) (with s47.clouds.NightLit 1)."));
	TAutoConsoleVariable<float> CvNightMoonBody(TEXT("s47.clouds.NightMoonBody"), 6.f, TEXT("N92-NIGHT-CLOUD-LIGHT-20261205: a full moon high's light on the clouds' bodies, times the night's blue ambient .008, in the moon's cool colour (a half moon its share, none with no moon; with s47.clouds.NightLit 1)."));
	TAutoConsoleVariable<float> CvNightThin(TEXT("s47.clouds.NightThin"), .76f, TEXT("N92-NIGHT-CLOUD-LIGHT-20261205: the night's cloud extinction, times (softer fringes; with s47.clouds.NightLit 1, not on the evening's deck)."));
	TAutoConsoleVariable<float> CvCloudShadowStrength(TEXT("s47.clouds.ShadowStrength"), 0.90f, TEXT("Etappe 7 (7C): daylight cloud shadow strength over terrain and Caliche."));
	TAutoConsoleVariable<float> CvCloudShadowExtent(TEXT("s47.clouds.ShadowExtent"), 24.f, TEXT("Etappe 7 (7C): directional light cloud shadow extent in km (sharper ground shadows around the player without extra GPU samples)."));
	TAutoConsoleVariable<int32> CvCloudFlashSmooth(TEXT("s47.clouds.FlashSmooth"), 1, TEXT("Etappe 7 (Bolke 11): smooth dry-lightning flash envelope for volumetric clouds to prevent quarter-res temporal checkerboard artifacts. 0: raw Flash."));
	// The way to the moon's disc (Unreal, world), handed over by the life each frame after the sky is drawn (S47SetCloudMoonDir).
	FVector GCloudMoonDir = FVector::ZeroVector;
	bool bGCloudMoonUp = false;
}

// N51-CLOUD-NIGHT-20261205: the set (or rising) sun's glow on the clouds, 0..1 (UpdateCloudLight; the self test reads it). bNightGate
// is s47.clouds.NightGlowFix: no glow with no daylight, no evening and no sun.
float S47CloudGlowAt(const FVector& SunDirection, float Daylight, float Evening, float Sun, bool bNightGate)
{
	const float El = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(float(SunDirection.Y), -1.f, 1.f)));
	// The set (or rising) sun keeps lighting the cloud bases from below the horizon: warm orange
	// just after sunset, deep red toward the end of civil twilight, gone by about -8 degrees.
	float Glow = FMath::SmoothStep(-8.f, -0.8f, El) * (1.f - FMath::SmoothStep(-0.4f, 1.4f, El));
	// Catch the low sun before the disk sets, rather than leaving the clouds grey
	// through the 18:20 arrival. The existing dawn and full-night endpoints stay exact.
	const float Golden = FMath::Clamp(Evening * 4.f, 0.f, 1.f) * (1.f - FMath::SmoothStep(1.5f, 6.f, El));
	Glow = FMath::Max(Glow, Golden * .85f);
	if (bNightGate && Daylight <= 0.f && Evening <= 0.f && Sun <= 0.f) Glow = 0.f;
	return Glow;
}

namespace
{
	// N51-CLOUD-NIGHT-20261205: the moon's own strength on the clouds from its light on the land (S47Weather::MoonLight: .4 with the moon
	// down or new, 1 a half moon, 2.4 a full one high): 0, 1 and s47.clouds.MoonNightMax, straight between.
	float CloudMoonRaw(float SkyMoon)
	{
		const float Max = FMath::Max(1.f, CvMoonNightMax.GetValueOnAnyThread());
		return SkyMoon <= 1.f ? FMath::Clamp((SkyMoon - .4f) / .6f, 0.f, 1.f) : FMath::Lerp(1.f, Max, FMath::Clamp((SkyMoon - 1.f) / 1.4f, 0.f, 1.f));
	}
}

// N51-CLOUD-NIGHT-20261205: the cloud moon light at night against the old 0.3 (CloudMoonRaw), given over to 1 as the daylight comes
// (dusk or dawn; Daylight .2, where the cloud moon light itself is gone), so there is no step at 19:07 with s47.look.DuskSky 0 either.
// (Evening is kept for the callers; in the evening Daylight is the Evening, so the same ramp covers it.)
float S47CloudMoonPhase(float SkyMoon, float Daylight, float Evening, bool bOn)
{
	if (!bOn) return 1.f;
	return FMath::Lerp(CloudMoonRaw(SkyMoon), 1.f, FMath::Clamp(FMath::Max(Daylight, Evening) / 0.2f, 0.f, 1.f));
}

// N92-NIGHT-CLOUD-LIGHT-20261205: the pure mapping (the self test reads it). How far into the night (Dawn is the sky's daylight, SkyDawn; 1 at
// full night, 0 from .2), the floor and the moon-lit body as multiples of the night's own ambient, and the way the moon's light travels.
float S47NightCloudNightK(float Dawn) { return 1.f - FMath::Clamp(Dawn / 0.2f, 0.f, 1.f); }
float S47NightCloudFloorK(float Dawn, bool bOn)
{
	return bOn ? S47NightCloudNightK(Dawn) * FMath::Max(0.f, CvNightFloor.GetValueOnAnyThread()) : 0.f;
}
float S47NightCloudMoonBodyK(float SkyMoon, float Dawn, float Deck, bool bOn)
{
	if (!bOn) return 0.f;
	const float Full = FMath::Max(1.f, CvMoonNightMax.GetValueOnAnyThread());
	return S47NightCloudNightK(Dawn) * (CloudMoonRaw(SkyMoon) / Full) * (1.f - FMath::Clamp(Deck, 0.f, 1.f)) * FMath::Max(0.f, CvNightMoonBody.GetValueOnAnyThread());
}
// From the way to the moon (Unreal, unit) to the way its light travels, never from under 2 degrees (a light under the cloud planet's
// horizon turns to speckle). Zero in, zero out.
FVector S47NightCloudMoonTravel(const FVector& ToMoon)
{
	if (ToMoon.IsNearlyZero()) return FVector::ZeroVector;
	FVector To = ToMoon.GetSafeNormal();
	const float MinZ = FMath::Sin(FMath::DegreesToRadians(2.f));
	if (To.Z < MinZ)
	{
		const FVector Flat = FVector(To.X, To.Y, 0.f).GetSafeNormal();
		if (Flat.IsNearlyZero()) return FVector::ZeroVector;
		To = Flat * FMath::Sqrt(1.f - MinZ * MinZ) + FVector(0.f, 0.f, MinZ);
	}
	return -To;
}
void S47SetCloudMoonDir(const FVector& ToMoon, bool bUp)
{
	bGCloudMoonUp = bUp && !ToMoon.IsNearlyZero();
	GCloudMoonDir = bGCloudMoonUp ? ToMoon.GetSafeNormal() : FVector::ZeroVector;
}

bool S47CloudsQualityOn() { return CvCloudQuality.GetValueOnGameThread() != 0; }

// SKY.md: one VolumetricCloud layer over every outdoor area, without a SkyAtmosphere. The living
// sky (S47Sky, the painted dome at 30 km) stays the sky; the clouds are composited in front of it.
// Coverage comes from the story clock (FS47Sky::SetClock), the cloud-only light gives the set sun's
// warm undersides after sunset and the moon's silver edges at night, and DawnSun (atmosphere light 0)
// lights them by day and casts their shadows on the desert.
namespace
{
	constexpr float LayerBottomKm = 2.9f, LayerHeightKm = 1.6f, PlanetKm = 6360.f;
	bool CloudsOff() { return FParse::Param(FCommandLine::Get(), TEXT("S47NoClouds")); }
	// Review-only tuning (-S47CloudExt=, -S47CloudGlow=, -S47CloudGlowEl=, -S47CloudAmb=, -S47CloudCover=).
	float Tune(const TCHAR* Key, float Default) { float V = Default; FParse::Value(FCommandLine::Get(), Key, V); return V; }
	FLinearColor Dir4(const FVector& V, double W) { return FLinearColor(float(V.X), float(V.Y), float(V.Z), float(W)); }
}

bool AS47Web::CloudsActive() const
{
	if (!Clouds || !CloudMid || Graphics.Clouds == 0 || CloudsOff()) return false;
#if !WITH_EDITOR
	return true; // cooked shader maps are complete
#else
	// Editor -game: on-demand shader maps can still miss a cloud pass and the renderer then
	// asserts on the surface fallback. Clouds are a packaged-build feature unless asked for.
	static const bool bEditorClouds = FParse::Param(FCommandLine::Get(), TEXT("S47EditorClouds"));
	if (!bEditorClouds) return false;
	// The editor compiles shaders on demand; a volume material must never fall back to the
	// default (surface) material inside the cloud renderer. Cooked builds are ready at once.
	static uint64 ReadyFrom = 0; // frame of the last render-thread query
	static bool bReady = false, bReported = false;
	if (bReady) return true;
	UMaterial* Base = CloudMid->GetMaterial();
	if (!Base || !GetWorld()) return false;
	const EShaderPlatform Platform = GetWorld()->Scene ? GetWorld()->Scene->GetShaderPlatform() : GMaxRHIShaderPlatform;
	const FMaterialResource* R = Base->GetMaterialResource(Platform);
	static std::atomic<int32> RtState{ -1 };
	if (GFrameCounter % 120 == 0) UE_LOG(LogTemp, Display, TEXT("S47: cloud material wait: resource %d map %d complete %d compiling %d errors %d rt %d"),
		R != nullptr, R && R->GetGameThreadShaderMap(), R && R->GetGameThreadShaderMap() && R->IsGameThreadShaderMapComplete(), Base->IsCompilingOrHadCompileError(Platform),
		R ? R->GetCompileErrors().Num() : -1, RtState.load());
	if (R && R->GetGameThreadShaderMap() && R->IsGameThreadShaderMapComplete() && !Base->IsCompilingOrHadCompileError(Platform) && GFrameCounter > 600)
	{
		// The render thread receives the shader map later than the game thread: ask it directly.
		static std::atomic<int32> RenderReady{ 0 };
		if (RenderReady.load() > 0 && GFrameCounter > ReadyFrom + 10)
		{
			bReady = true;
			UE_LOG(LogTemp, Display, TEXT("S47: cloud material ready on the render thread, frame %llu"), static_cast<unsigned long long>(GFrameCounter));
			return true;
		}
		if (RenderReady.load() == 0 && GFrameCounter > ReadyFrom + 2)
		{
			ReadyFrom = GFrameCounter;
			const FMaterialRenderProxy* Proxy = CloudMid->GetRenderProxy();
			const ERHIFeatureLevel::Type Level = GetWorld()->GetFeatureLevel();
			ENQUEUE_RENDER_COMMAND(S47CloudReady)([Proxy, Level](FRHICommandListImmediate&)
			{
				const FMaterial* Material = Proxy ? Proxy->GetMaterialNoFallback(Level) : nullptr;
				RtState.store(!Material ? 0 : Material->GetMaterialDomain() != MD_Volume ? 1 : !Material->GetRenderingThreadShaderMap() ? 2 : 3);
				if (Material && Material->GetMaterialDomain() == MD_Volume && Material->GetRenderingThreadShaderMap()) RenderReady.store(1);
			});
		}
		return false;
	}
	// An editor shader map loaded from the DDC can lack the cloud passes; compile them once.
	static bool bRequested = false;
	if (!bRequested && R && !Base->IsCompilingOrHadCompileError(Platform)) { bRequested = true; Base->CacheShaders(EMaterialShaderPrecompileMode::Background); }
	if (!bReported && R && R->IsCompilationFinished() && R->GetCompileErrors().Num())
	{
		bReported = true;
		for (const FString& Error : R->GetCompileErrors()) UE_LOG(LogTemp, Error, TEXT("S47: cloud material: %s"), *Error);
	}
	return false;
#endif
}

void AS47Web::BuildClouds()
{
	PureSkyCaptureWeight = 0;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Sky/M_S47_Clouds.M_S47_Clouds"));
	if (!Base)
	{
		UE_LOG(LogTemp, Warning, TEXT("S47: cloud material missing (Tools/sky/import.sh); painted sky clouds remain"));
		return;
	}
	Clouds = NewObject<UVolumetricCloudComponent>(this);
	Clouds->SetupAttachment(GetRootComponent());
	Clouds->SetLayerBottomAltitude(LayerBottomKm);
	Clouds->SetLayerHeight(LayerHeightKm);
	Clouds->SetPlanetRadius(PlanetKm);
	Clouds->SetTracingStartMaxDistance(350.f);
	// The dome is 30 km out; nothing behind it is visible, so no ray needs to go much further.
	Clouds->SetTracingMaxDistance(36.f);
	Clouds->SetGroundAlbedo(FColor(156, 128, 104)); // caliche and dry grass bounce under the bases
	Clouds->SetSkyLightCloudBottomOcclusion(0.3f);
	Clouds->SetStopTracingTransmittanceThreshold(0.01f);
	CloudMid = UMaterialInstanceDynamic::Create(Base, this);
	Clouds->SetMaterial(CloudMid);
	Clouds->RegisterComponent();

	// Atmosphere light 1 lights only the clouds: no lighting channel, no shadow, no bounce or fog.
	CloudLight = NewObject<UDirectionalLightComponent>(this);
	CloudLight->SetupAttachment(GetRootComponent());
	CloudLight->SetMobility(EComponentMobility::Movable);
	CloudLight->LightingChannels.bChannel0 = false;
	CloudLight->LightingChannels.bChannel1 = false;
	CloudLight->LightingChannels.bChannel2 = false;
	CloudLight->SetCastShadows(false);
	CloudLight->SetVolumetricScatteringIntensity(0.f);
	CloudLight->SetIndirectLightingIntensity(0.f);
	CloudLight->SetAffectTranslucentLighting(false);
	CloudLight->SetSpecularScale(0.f);
	CloudLight->SetForwardShadingPriority(-1);
	CloudLight->SetAtmosphereSunLight(true);
	CloudLight->SetAtmosphereSunLightIndex(1);
	CloudLight->bCastCloudShadows = false;
	CloudLight->bCastShadowsOnClouds = false;
	CloudLight->SetIntensity(0.f);
	CloudLight->RegisterComponent();

	if (DawnSun)
	{
		DawnSun->SetAtmosphereSunLight(true);
		DawnSun->SetAtmosphereSunLightIndex(0);
		DawnSun->bCastCloudShadows = true;
		DawnSun->CloudShadowStrength = FMath::Clamp(CvCloudShadowStrength.GetValueOnGameThread(), 0.f, 1.f);
		DawnSun->CloudShadowOnSurfaceStrength = 1.f;
		DawnSun->CloudShadowExtent = FMath::Clamp(CvCloudShadowExtent.GetValueOnGameThread(), 12.f, 60.f);
		DawnSun->CloudShadowMapResolutionScale = 1.5f;
		DawnSun->MarkRenderStateDirty();
	}
	UE_LOG(LogTemp, Display, TEXT("S47: volumetric clouds %.1f-%.1f km, cloud-only light index 1, sun casts cloud shadows"), LayerBottomKm, LayerBottomKm + LayerHeightKm);
}

void AS47Web::ApplyCloudQuality()
{
	if (!Clouds) return;
	const bool bUltra = Graphics.Clouds == 2;
	// High keeps the 60 fps profile: half the view/shadow samples, short shadow rays, cheap reflections.
	static const float Samples = Tune(TEXT("S47CloudSamples="), 0.f);
	const bool bFull = S47CloudsQualityOn(); // CLOUD-DOTS-20261203
	const float Base = bFull ? (bUltra ? 2.f : 1.f) : (bUltra ? 1.f : 0.5f);
	Clouds->SetViewSampleCountScale(Samples > 0.f ? Samples : Base);
	Clouds->SetShadowViewSampleCountScale(Samples > 0.f ? Samples : Base);
	{
		// (the ray's sampled length: 5 km with the fuller sampling, the engine's own 15 km otherwise; set only when it differs)
		static IConsoleVariable* Dist = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricCloud.DistanceToSampleMaxCount"));
		static float EngineDist = Dist ? Dist->GetFloat() : 15.f;
		const float Want = bFull ? 5.f : EngineDist;
		if (Dist && !FMath::IsNearlyEqual(Dist->GetFloat(), Want)) Dist->Set(Want, ECVF_SetByCode);
	}
	Clouds->SetReflectionViewSampleCountScale(bUltra ? 0.3f : 0.15f);
	Clouds->SetShadowReflectionViewSampleCountScale(0.15f);
	// Shadow rays only need to cross one cloud: long ones put their first step past the cloud and
	// light from below (the set sun) turned into speckle.
	static const float ShadowKm = Tune(TEXT("S47CloudShadowKm="), 0.f);
	Clouds->SetShadowTracingDistance(ShadowKm > 0.f ? ShadowKm : bUltra ? 2.f : 1.2f);
	Clouds->SetVisibility(CloudsActive() && CloudFinaleWeatherWeight > 0.f);
	if (DawnSun && DawnSun->bCastCloudShadows != (Graphics.Clouds > 0 && Graphics.Shadows > 0))
	{
		DawnSun->bCastCloudShadows = Graphics.Clouds > 0 && Graphics.Shadows > 0;
		DawnSun->MarkRenderStateDirty();
	}
	// The ambient follows visible native weather. The cleared finale uses on-change capture.
	const bool bCaptureRealtime = CloudsActive() && CloudFinaleWeatherWeight > 0.f;
	if (NightSky && NightSky->bRealTimeCapture != bCaptureRealtime)
	{
		NightSky->SetRealTimeCapture(bCaptureRealtime);
		bSkyCaptured = false;
	}
	UE_LOG(LogTemp, Display, TEXT("S47: clouds %s, view samples %.2f, sky capture %s"), CloudsActive() ? TEXT("on") : TEXT("off"),
		Clouds->ViewSampleCountScale, NightSky && NightSky->bRealTimeCapture ? TEXT("real-time") : TEXT("on change"));
}

void AS47Web::SetClouds(float Cover, float Cirrus, const FVector4& Clear0, const FVector4& Clear1, float Flash, const FVector& FlashDir, double Time, float PureSkyWeight, float FinaleWeatherWeight)
{
	CloudCover = Cover; CloudCirrus = Cirrus;
	CloudFinaleWeatherWeight = FMath::Clamp(FinaleWeatherWeight, 0.f, 1.f);
	const float PureWeight = FMath::Clamp(PureSkyWeight, 0.f, 1.f);
	const float CloudWeight = 1.f - PureWeight;
	// Low captures on change. Dawn is already constant through the 06:00-07:00 photograph
	// fade, so track its own visual weight while retaining the existing two-second throttle.
	const bool bPureBoundary = (PureWeight == 0.f && PureSkyCaptureWeight > 0.f) || (PureWeight == 1.f && PureSkyCaptureWeight < 1.f);
	if (FMath::Abs(PureWeight - PureSkyCaptureWeight) > 0.08f || bPureBoundary)
	{
		bSkyCaptured = false;
		PureSkyCaptureWeight = PureWeight;
	}
	// The photograph replaces the daytime clouds. Night takes the original exact values;
	// keep the wind evolving and sky capture active throughout the visual transition.
	if (PureSkyWeight > 0.f) { CloudCover *= CloudWeight; CloudCirrus *= CloudWeight; }
	if (!Clouds || !CloudMid) return;
	const bool bOn = CloudsActive();
	// Hidden native weather uses the existing eye-following, on-change sky capture.
	// Keep the same local sky capture during the cleared finale's pullout, even as
	// editor cloud capability becomes ready. Restore realtime with visible weather.
	const bool bVisible = bOn && CloudFinaleWeatherWeight > 0.f;
	if (Clouds->IsVisible() != bVisible) Clouds->SetVisibility(bVisible);
	if (NightSky && NightSky->bRealTimeCapture != bVisible)
	{
		NightSky->SetRealTimeCapture(bVisible); bSkyCaptured = false;
		UE_LOG(LogTemp, Display, TEXT("S47: sky capture realtime=%d native-weather-capable=%d visible=%d finale-weather=%.3f"),
			bVisible, bOn, bVisible, CloudFinaleWeatherWeight);
	}
	const double Dt = CloudTime < 0 ? 0.0 : FMath::Clamp(Time - CloudTime, 0.0, 0.5);
	CloudTime = Time;
	// About 9 m/s at altitude from the west-southwest (UE +X east, +Y south), and a slow change of shape.
	CloudWind.X -= 0.0085 * Dt;
	CloudWind.Y -= -0.0032 * Dt;
	CloudWind.Z += 0.0007 * Dt;
	if (DawnSun)
	{
		const float DayShadow = FMath::SmoothStep(0.06f, 0.30f, FMath::Clamp(SkyDawn, 0.f, 1.f)) * CloudFinaleWeatherWeight * CloudWeight;
		const float WantStrength = bVisible ? FMath::Clamp(CvCloudShadowStrength.GetValueOnGameThread(), 0.f, 1.f) * DayShadow : 0.f;
		const float WantExtent = FMath::Clamp(CvCloudShadowExtent.GetValueOnGameThread(), 12.f, 60.f);
		if (FMath::Abs(DawnSun->CloudShadowStrength - WantStrength) > 0.02f || FMath::Abs(DawnSun->CloudShadowExtent - WantExtent) > 0.5f)
		{
			DawnSun->CloudShadowStrength = WantStrength;
			DawnSun->CloudShadowExtent = WantExtent;
			DawnSun->MarkRenderStateDirty();
		}
	}
	if (!bOn) return;
	static const float CoverOverride = Tune(TEXT("S47CloudCover="), -1.f), Ext = Tune(TEXT("S47CloudExt="), 0.010f), AmbScale = Tune(TEXT("S47CloudAmb="), .55f);
	if (CoverOverride >= 0.f) Cover = CoverOverride;
	// The sky's light on the clouds: cool blue by day, dusty violet-grey through dusk, nearly
	// nothing at night (the moon's edge light is the cloud light's job).
	const float D = FMath::Clamp(SkyDawn, 0.f, 1.f);
	// DUSK-SKY-20261204: after the glow (Daylight under .25) the evening's deck thins, so its edges fade instead of cutting (1 by day and in the rose)
	const float Thin = FMath::Lerp(1.f, FMath::Clamp(CvDuskSkyThin.GetValueOnGameThread(), .2f, 1.f), DuskDeck(Cover) * (1.f - FMath::Clamp(D * 4.f, 0.f, 1.f)));
	// N92-NIGHT-CLOUD-LIGHT-20261205 (s47.clouds.NightLit): the night's own clouds a little thinner (softer fringes), not the evening's deck
	const bool bNightLit = CvNightLit.GetValueOnGameThread() != 0;
	const float NightThin = bNightLit ? FMath::Lerp(1.f, FMath::Clamp(CvNightThin.GetValueOnGameThread(), .3f, 1.f), S47NightCloudNightK(D) * (1.f - DuskDeck(Cover))) : 1.f;
	CloudMid->SetScalarParameterValue(TEXT("Ext"), (PureSkyWeight > 0.f ? Ext * CloudWeight : Ext) * CloudFinaleWeatherWeight * Thin * NightThin);
	FLinearColor Amb = FMath::Lerp(FLinearColor(.0035f, .0045f, .008f), FLinearColor(.40f, .45f, .56f), FMath::Pow(D, 1.4f));
	const float Dusk = FMath::Clamp(SkyEvening * 2.f, 0.f, 1.f) * (1.f - D) * 4.f * D;
	Amb *= FMath::Lerp(FLinearColor::White, FLinearColor(.95f, .78f, 1.05f), FMath::Clamp(Dusk, 0.f, 1.f));
	const float Amber = 4.f * FMath::Clamp(SkyEvening, 0.f, 1.f) * (1.f - FMath::Clamp(SkyEvening, 0.f, 1.f));
	Amb = FMath::Lerp(Amb, FLinearColor(.46f, .17f, .055f) * FMath::Pow(D, .8f), Amber * .75f);
	// Critic 8 November: through the twilight the clouds read as dark blots with hard bright rims, only their edges lit by the glow (ambient
	// about .06 .03 .03 at 18:40). After sunset the sky round them still lights them: a soft mauve-grey on their bodies while the twilight
	// lasts (the land's own curve), so they are lit through and the glow on their edges reads as colour, not a cut. s47.dusk.CloudAmb, 0 as before.
	// (w2r3: with 0 the bodies were still teal-grey; .20 .14 .19 only lifted that grey. Red and blue with little green turns them lilac.)
	Amb += FLinearColor(.22f, .05f, .20f) * (FMath::Clamp(SkyTwilight, 0.f, 1.f) * FMath::Max(0.f, CvDuskCloudAmb.GetValueOnGameThread()));
	// N51-CLOUD-NIGHT-20261205 (s47.clouds.MoonNight, PLAN.md step E): the moon's faint blue-grey on the shadow side at night: the night's own
	// ambient again, s47.clouds.MoonAmb times at a full moon high (1.5), a half moon's share of that, none with no moon; fading out as the
	// daylight comes (as the cloud moon light does) and off the evening's deck
	if (CvMoonNight.GetValueOnGameThread() != 0)
	{
		const float NightK = 1.f - FMath::Clamp(D / 0.2f, 0.f, 1.f);
		const float Full = FMath::Max(1.f, CvMoonNightMax.GetValueOnGameThread());
		const float MoonK = NightK * (CloudMoonRaw(SkyMoon) / Full) * (1.f - DuskDeck(CloudCover)) * FMath::Max(0.f, CvMoonAmb.GetValueOnGameThread());
		Amb += FLinearColor(.0035f, .0045f, .008f) * MoonK;
	}
	// N92-NIGHT-CLOUD-LIGHT-20261205 (s47.clouds.NightLit): the skyglow floor (the night's own blue-grey, s47.clouds.NightFloor times) and the
	// moon-lit body (the moon's cool colour, s47.clouds.NightMoonBody times the night's blue at a full moon high, by phase and height)
	if (bNightLit)
	{
		const float FloorK = S47NightCloudFloorK(D, true), BodyK = S47NightCloudMoonBodyK(SkyMoon, D, DuskDeck(CloudCover), true);
		Amb += FLinearColor(.0035f, .0045f, .008f) * FloorK + FLinearColor(.62f, .72f, 1.f) * (.008f * BodyK);
		static int32 LoggedLit = -1;
		const int32 LitState = FMath::RoundToInt(FloorK) * 1000 + FMath::RoundToInt(BodyK * 10.f);
		if (LitState != LoggedLit)
		{
			LoggedLit = LitState;
			UE_LOG(LogTemp, Display, TEXT("S47: night clouds lit: floor x%.1f, moon body x%.2f (moon %.2f, dawn %.2f), ambient %.4f %.4f %.4f, extinction x%.2f (s47.clouds.NightLit 1)"),
				FloorK, BodyK, SkyMoon, D, Amb.R * AmbScale, Amb.G * AmbScale, Amb.B * AmbScale, NightThin);
		}
	}
	CloudMid->SetVectorParameterValue(TEXT("Ambient"), Amb * AmbScale);
	CloudMid->SetScalarParameterValue(TEXT("Cover"), Cover);
	CloudMid->SetScalarParameterValue(TEXT("Cirrus"), Cirrus);
	CloudMid->SetVectorParameterValue(TEXT("Wind"), FLinearColor(float(CloudWind.X), float(CloudWind.Y), float(CloudWind.Z), 0.f));
	CloudMid->SetVectorParameterValue(TEXT("Clear0"), Dir4(S47Three::DirToUE(FVector(Clear0.X, Clear0.Y, Clear0.Z)).GetSafeNormal(), Clear0.W));
	CloudMid->SetVectorParameterValue(TEXT("Clear1"), Dir4(S47Three::DirToUE(FVector(Clear1.X, Clear1.Y, Clear1.Z)).GetSafeNormal(), Clear1.W));
	const float TargetFlash = FMath::Clamp(Flash, 0.f, 1.f);
	if (CvCloudFlashSmooth.GetValueOnGameThread() != 0)
	{
		if (Dt <= 0.0 || (TargetFlash < 1e-4f && CloudFlash < 1e-4f)) CloudFlash = 0.f;
		else
		{
			const float Goal = TargetFlash * 0.65f;
			CloudFlash = FMath::FInterpTo(CloudFlash, Goal, float(Dt), Goal > CloudFlash ? 5.5f : 4.0f);
		}
	}
	else CloudFlash = TargetFlash;
	CloudMid->SetScalarParameterValue(TEXT("Flash"), CloudFlash);
	CloudMid->SetVectorParameterValue(TEXT("FlashDir"), Dir4(S47Three::DirToUE(FlashDir).GetSafeNormal(), 0));
	// No SkyAtmosphere: the cloud planet's top is the world origin. The story's areas lie up to
	// 80 km from it, where that sphere has dropped by d^2/2R; lift the layer back over the eye.
	const double Km = Eye.Size2D() / 100000.0;
	const float Bottom = LayerBottomKm + float(Km * Km / (2.0 * PlanetKm));
	if (FMath::Abs(Clouds->LayerBottomAltitude - Bottom) > 0.03f) Clouds->SetLayerBottomAltitude(Bottom);
}

void AS47Web::UpdateCloudLight(const FVector& SunDirection, float Daylight)
{
	if (!CloudLight) return;
	const float El = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(float(SunDirection.Y), -1.f, 1.f)));
	// (the glow itself: S47CloudGlowAt, above; N51-CLOUD-NIGHT-20261205 s47.clouds.NightGlowFix)
	const bool bNightGate = CvNightGlowFix.GetValueOnGameThread() != 0;
	SkyGlow = S47CloudGlowAt(SunDirection, Daylight, SkyEvening, SkySun, bNightGate);
	{
		static int32 LoggedGate = -1;
		const int32 Gate = bNightGate && Daylight <= 0.f && SkyEvening <= 0.f && SkySun <= 0.f ? 1 : 0;
		if (Gate != LoggedGate)
		{
			LoggedGate = Gate;
			static IConsoleVariable* const NightSunFixCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.sky.NightSunFix"));
			UE_LOG(LogTemp, Display, TEXT("S47: night clouds: set-sun glow %s (sun %.1f deg, daylight %.3f; s47.clouds.NightGlowFix %d, s47.sky.NightSunFix %d, s47.clouds.MoonNight %d, moon %.2f)"),
				Gate ? TEXT("held off at night") : TEXT("free"), El, Daylight, CvNightGlowFix.GetValueOnGameThread(),
				NightSunFixCv ? NightSunFixCv->GetInt() : -1,
				CvMoonNight.GetValueOnGameThread(), SkyMoon);
		}
	}
	const FLinearColor GlowColor = FMath::Lerp(FLinearColor(1.f, .20f, .07f), FLinearColor(1.f, .42f, .15f), FMath::SmoothStep(-6.f, -1.f, El));
	FVector MoonDir = FVector::ZeroVector;
	for (const FLightRef& R : Lights) if (const UDirectionalLightComponent* Moon = Cast<UDirectionalLightComponent>(R.L.Get()))
		if (R.Base > 0 && (MoonDir.IsZero() || Moon->IsVisible())) { MoonDir = R.Rest.GetForwardVector(); if (Moon->IsVisible()) break; }   // its own direction, not the dusk's it lends
	// N92-NIGHT-CLOUD-LIGHT-20261205 (s47.clouds.NightLit): the light from the moon's disc in the sky (the area's moon light keeps its own
	// authored way for the land); with no disc drawn, the area's as before
	if (CvNightLit.GetValueOnGameThread() != 0 && bGCloudMoonUp)
	{
		const FVector FromDisc = S47NightCloudMoonTravel(GCloudMoonDir);
		if (!FromDisc.IsZero())
		{
			static bool bLoggedDisc = false;
			if (!bLoggedDisc)
			{
				bLoggedDisc = true;
				UE_LOG(LogTemp, Display, TEXT("S47: night clouds lit: cloud moon light from the disc (%.2f %.2f %.2f), was the area's (%.2f %.2f %.2f) (s47.clouds.NightLit 1)"),
					FromDisc.X, FromDisc.Y, FromDisc.Z, MoonDir.X, MoonDir.Y, MoonDir.Z);
			}
			MoonDir = FromDisc;
		}
	}
	const float Night = 1.f - FMath::Clamp(Daylight / 0.2f, 0.f, 1.f);
	// DUSK-SKY-20261204: on the evening's deck the moon lights the clouds s47.look.DuskSkyMoon as strongly, with its phase (1 at full night)
	const float Deck = DuskDeck(CloudCover);
	// (N51-CLOUD-NIGHT-20261205, s47.clouds.MoonNight: at full night the moon's own phase and height, S47CloudMoonPhase; 1 with it off)
	const float DeckMoon = FMath::Lerp(S47CloudMoonPhase(SkyMoon, Daylight, SkyEvening, CvMoonNight.GetValueOnGameThread() != 0), FMath::Max(0.f, CvDuskSkyMoon.GetValueOnGameThread()) * FMath::Clamp(SkyMoon, .2f, 1.f), Deck);
	const float MoonI = MoonDir.IsZero() ? 0.f : 0.3f * Night * DeckMoon;
	{
		static int32 LoggedDeck = -1;
		const int32 DeckState = Deck > .5f ? 1 : 0;
		if (DeckState != LoggedDeck)
		{
			LoggedDeck = DeckState;
			UE_LOG(LogTemp, Display, TEXT("S47: dusk sky: evening deck %s (cover %.2f, deck %.2f), cloud moon %.3f of 0.3 x night (phase %.2f, s47.look.DuskSky %d)"),
				DeckState ? TEXT("up") : TEXT("gone"), CloudCover, Deck, DeckMoon, SkyMoon, CvDuskSkyLook.GetValueOnGameThread());
		}
	}
	static const float GlowScale = Tune(TEXT("S47CloudGlow="), 1.8f), GlowEl = Tune(TEXT("S47CloudGlowEl="), 1.5f);
	const float GlowI = 5.f * SkyGlow * GlowScale;
	const float Total = GlowI + MoonI;
	if (!CloudsActive() || CloudFinaleWeatherWeight <= 0.f || Total < 1e-4f)
	{
		if (CloudLight->Intensity != 0.f) CloudLight->SetIntensity(0.f);
		return;
	}
	// Art direction: the glow comes from just above the horizon at the sun's azimuth. A direction
	// under the cloud planet's horizon is shadowed by the planet per sample and turns into speckle
	// (no SkyAtmosphere here to soften it); level light gives the warm rims and lit edges instead.
	const FVector Flat = FVector(SunDirection.X, 0, SunDirection.Z).GetSafeNormal();
	const float Below = FMath::DegreesToRadians(GlowEl);
	const FVector GlowDir = S47Three::DirToUE(-(Flat * FMath::Cos(Below) + FVector(0, FMath::Sin(Below), 0))).GetSafeNormal();
	CloudLight->SetWorldRotation((GlowDir * GlowI + MoonDir * MoonI).GetSafeNormal().Rotation());
	CloudLight->SetLightColor((GlowColor * GlowI + FLinearColor(.62f, .72f, 1.f) * MoonI) / Total);
	CloudLight->SetIntensity(Total * CloudFinaleWeatherWeight);
}

namespace
{
 // Tools/sky/clouds.hlsl weather field, evaluated using floats like the shader.
 // A conservative rejection deliberately ignores the cinematic clear holes and
 // density erosion: uncertain cloud-edge sight never grants observation credit.
 float SkyFrac(float V){return V-FMath::FloorToFloat(V);}
 float SkyHash(FVector3f P)
 {
  P=FVector3f(SkyFrac(P.X*.1031f),SkyFrac(P.Y*.1030f),SkyFrac(P.Z*.0973f));
  const float D=FVector3f::DotProduct(P,FVector3f(P.Y,P.X,P.Z)+FVector3f(33.33f));P+=FVector3f(D);
  return SkyFrac((P.X+P.Y)*P.Z);
 }
 float SkyNoise(FVector2f P)
 {
  const FVector2f I(FMath::FloorToFloat(P.X),FMath::FloorToFloat(P.Y));FVector2f F=P-I;
  F=F*F*(FVector2f(3)-2.f*F);
  auto H=[&](float X,float Y){return SkyHash(FVector3f(I.X+X,I.Y+Y,7));};
  return FMath::Lerp(FMath::Lerp(H(0,0),H(1,0),F.X),FMath::Lerp(H(0,1),H(1,1),F.X),F.Y);
 }
 float SkyBank(FVector2f P)
 {
  float A=0,W=.5f;for(int32 I=0;I<4;++I){A+=W*SkyNoise(P);P=P*2.03f+FVector2f(17.1f,9.7f);W*=.5f;}return A/.9375f;
 }
}
bool AS47Web::CloudSightClear(const FVector& EyeUE,const FVector& TargetUE)const
{
 if(!CloudsActive()||!CloudMid||CloudFinaleWeatherWeight<=0)return true;
 if(TargetUE.Z<=LayerBottomKm*100000.)return true;
 const FVector Delta=TargetUE-EyeUE;if(Delta.Z<=0)return false;
 float Cover=CloudCover;FLinearColor Wind;
 CloudMid->GetScalarParameterValue(TEXT("Cover"),Cover);CloudMid->GetVectorParameterValue(TEXT("Wind"),Wind);
 const float Threshold=.55f+.30f*(.5f-FMath::Clamp(Cover,0.f,1.f));
 for(int32 I=0;I<=16;++I)
 {
  const double Z=(LayerBottomKm+LayerHeightKm*I/16.)*100000.;
  const double T=(Z-EyeUE.Z)/Delta.Z;if(T<0||T>1)continue;
  const FVector At=EyeUE+Delta*T;
  const FVector2f P(float(At.X*1e-5)+Wind.R,float(At.Y*1e-5)+Wind.G);
  const float Weather=SkyBank(P*.10f+FVector2f(3.7f,1.9f))*.55f+SkyBank(P*.62f+FVector2f(.3f,8.1f))*.45f;
  if(Weather>Threshold-.09f)return false;
 }
 return true;
}
