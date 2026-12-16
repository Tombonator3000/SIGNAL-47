#include "S47Web.h"
#include "S47NightLights.h"
#include "S47SaroHero.h"
#include "S47SaroBeacon.h"
#include "S47DevEvents.h"
#include "S47OutsideLight.h"
#include "S47TexCap.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "S47Atmos.h"
#include "S47ExteriorFixtures.h"
#include "S47LampLift.h"
#include "S47SaroLight.h"
#include "S47FxLift.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Engine.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "S47Three.h"
#include "S47Sky.h"
#include "S47CountyMap.h"
#include "S47Wind.h"
#include "S47Weather.h"
#include "S47Geo.h"
#include "S47Json.h"
#include "S47Lookdev.h"
#include "S47Look86.h"
#include "S47Photo86.h"
#include "S47StreetLamps.h"
#include "S47VramGuard.h"
#include "S47Perf.h"
#include "S47Mirrors.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
	// Dusk and dawn with the sun down (critic 8 November: the land read blue-white like snow, and the houses black). After sunset the land is
	// lit by the whole sky: a warm, rosy glow from the low sky over the sun, and the deep blue of the rest in everything turned from it.
	// The glow goes through the moons (UpdateNativeLighting), the blue through the sky light (SetSkyLighting). Night is as it was from 19:30.
	TAutoConsoleVariable<float> CvDuskFill(TEXT("s47.dusk.Fill"), 2.2f, TEXT("Twilight: strength of the glow from the low sky over the set sun. 0: none."));
	TAutoConsoleVariable<float> CvDuskSky(TEXT("s47.dusk.Sky"), 2.f, TEXT("Twilight: extra sky light, times the twilight (the blue in what is turned from the glow). 0: as before."));
	TAutoConsoleVariable<float> CvDuskEl(TEXT("s47.dusk.El"), 16.f, TEXT("Twilight: height in degrees of the glow's light over the horizon."));
	TAutoConsoleVariable<float> CvDuskSoft(TEXT("s47.dusk.Soft"), 10.f, TEXT("Twilight: source angle in degrees of the glow's light (its shadows' softness)."));
	TAutoConsoleVariable<float> CvDuskWarm(TEXT("s47.dusk.Warm"), 1.f, TEXT("Twilight: 1 the glow's warm rose to violet colour, 0 the moon's cold blue as before."));
	TAutoConsoleVariable<float> CvDuskBlue(TEXT("s47.dusk.Blue"), .9f, TEXT("Twilight: the soft blue from high over the other side, on what is turned from the glow. 0: none."));
	TAutoConsoleVariable<float> CvDuskBlueEl(TEXT("s47.dusk.BlueEl"), 40.f, TEXT("Twilight: height in degrees of the blue light."));
	// 8 November: with the approved 0.055 the land past the lamp is black, sRGB 1 (a-farm-23). 1.8 leaves it about 2-4: the hills and the
	// ground can just be made out against the stars. 1, the default, is the night Tom approved on 7 November; 1.8 waits for his word.
	// FOG4-20261119: the volumetric fog's reach in Caliche, metres (blended from SARO's 140 m by the town's weight). Its depth slices
	// spread exponentially over the reach, so 1200 m gives slices 4 to 9 m thick right by the eye (FILMLOOK_OPPSKRIFT.md); past the
	// reach the analytic height fog draws the air.
	TAutoConsoleVariable<float> CvCalicheVolReach(TEXT("s47.fog.CalicheVolReach"), 1200.f, TEXT("FOG4: the volumetric fog's reach in Caliche in metres (1200: as approved; at least 140, SARO's)."));
	// FOG-MORE-20261204 (Tom 4 Dec: «hvis FSSS koster lite, bruk mer av det, ikke bare på Epic/Cinematic»): Fog Screen Space Scattering
	// everywhere at dusk and night, not only at SARO on High. What it costs (UE 5.8.4 FogSeparateComposition.cpp, HeightFogPixelShader.usf):
	// on or off, never by its amount. With it on the height fog, the volumetric fog and the local fog volumes are drawn into their own
	// full-resolution RGBA16F + RG16F pair (the half-resolution path is "not fully implemented" there), a mip chain is built from mip 1
	// down (about a third of the screen's pixels in all), a 9-tap blur runs over each mip and is blended back, and one full-screen pass
	// composes it over the scene: about two to three full-screen RGBA16F passes, some 0.1-0.25 ms at 1080p internal on a desktop GPU
	// (0.3-0.5 at 4K). It has no resolution cvar of its own; r.Fog.ScreenSpaceScattering 0 turns it off for every view (scalability),
	// r.Fog.ScreenSpaceScattering.MaxExposedLuminance (10) bounds what bright points feed the blur. Only opaque scene colour is blurred:
	// the stars are additive translucency drawn after it, so they are not touched; the opaque sky dome gets at most pow(coverage*amount,1.5)
	// of its own blur, about 1 % at the horizon at .05 and nothing overhead. The log line "S47: fog FSSS" names the settings per area.
	TAutoConsoleVariable<int32> CvScatterWide(TEXT("s47.fog.ScatterWide"), 1,
		TEXT("FOG-MORE-20261204: 1 (default) Fog Screen Space Scattering at every place at dusk and night with the graphics menu's Fog Standard or High (SARO's authored High value kept where it applies); 0 only SARO on High, as before. Fog Off: never."));
	TAutoConsoleVariable<float> CvScatterWideStd(TEXT("s47.fog.ScatterWide.Standard"), .06f, TEXT("FOG-MORE-20261204: FSSS scene-colour scattering amount with Fog Standard (FOG-MORE2: .06; was .045)."));
	TAutoConsoleVariable<float> CvScatterWideHigh(TEXT("s47.fog.ScatterWide.High"), .09f, TEXT("FOG-MORE-20261204: FSSS scene-colour scattering amount with Fog High (FOG-MORE2: .09; was .065)."));
	TAutoConsoleVariable<float> CvNightBase(TEXT("s47.night.Base"), 1.f, TEXT("Night: the moon and sky fill out in the land, times the approved 0.055. 1: as approved 7 November."));
	// The glow's colour with the sun's depth under the horizon: peach and rose at sunset, mauve at 4-6 degrees, violet-blue at the end of civil twilight.
	FLinearColor DuskGlowColor(float Depth)
	{
		const FLinearColor Peach(1.f, .60f, .44f), Rose(.92f, .56f, .60f), Violet(.50f, .50f, .88f);
		const float D = FMath::Clamp(Depth, 0.f, 12.f);
		return D < 4.f ? FMath::Lerp(Peach, Rose, FMath::SmoothStep(0.f, 4.f, D)) : FMath::Lerp(Rose, Violet, FMath::SmoothStep(4.f, 10.f, D));
	}
	uint64 PoolId(int32 Set, int32 Index) { return (uint64(uint32(Set)) << 32) | uint32(Index); }
	// Exterior.ts's five sodium floods share their posts with ext.glow points 0..4.
	// The old y=3 coordinates describe material pools, not the 6.5 m fixture heads.
	constexpr int32 ArrayDishes[5] = { 2, 1, 0, 3, 4 }; // S-03, S-02, S-01, S-04, S-05
	constexpr float ArrayWidths[5] = { 46.f, 40.f, 34.f, 30.f, 28.f };
	constexpr float ArrayCandelas[5] = { 1800.f, 540.f, 500.f, 500.f, 500.f };
	constexpr float ArrayCones[5] = { 30.f, 44.f, 42.f, 44.f, 46.f };
	constexpr float ArrayRadii[5] = { 44.f, 32.f, 32.f, 32.f, 32.f };
	FVector DishBowlTarget(const AS47Web& W, int32 I)
	{
		const double Az = FMath::DegreesToRadians(W.DishAz(I)), El = FMath::DegreesToRadians(W.DishEl(I)), Scale = W.DishScale(I);
		// Dish.ts: elevation pivot at 7.8+4.6; the 9 m reflector's circular rim lies at
		// local y=1.1+9^2/(4*7.2). Transform its centre through the actual pointing pose.
		const FVector Normal(FMath::Cos(El) * FMath::Sin(Az), FMath::Sin(El), -FMath::Cos(El) * FMath::Cos(Az));
		// (AS47Web::DishRig: 12.4 and 1.1 + 81/28.8 for the authored array; the AnyMachine dish's with s47.look.AnyDish)
		return FVector(W.DishX(I), W.DishAxle(I), W.DishZ(I)) + Normal * (W.DishRig().Bowl * Scale);
	}
	FVector ArrayBowlTarget(const AS47Web& W, int32 Slot) { return DishBowlTarget(W, ArrayDishes[Slot]); }
	void Cvar(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			// User overrides must outrank renderer project settings (notably Lumen HWRT),
			// but still yield to explicit command-line/console experiments. Do not recreate
			// every component for an unchanged HWRT value while moving a different slider.
			if (V->GetInt() != Value || (V->GetFlags() & ECVF_SetByMask) < ECVF_SetByGameOverride)
				V->Set(Value, ECVF_SetByGameOverride);
		}
		else UE_LOG(LogTemp, Warning, TEXT("S47: graphics CVar missing: %s"), Name);
	}
	// GRAPHICS-MAX-20261203: the same for a fractional value (the MAX tier's -0.5 local shadow resolution bias)
	void CvarF(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			if (!FMath::IsNearlyEqual(V->GetFloat(), Value) || (V->GetFlags() & ECVF_SetByMask) < ECVF_SetByGameOverride)
				V->Set(*FString::SanitizeFloat(Value), ECVF_SetByGameOverride);
		}
		else UE_LOG(LogTemp, Warning, TEXT("S47: graphics CVar missing: %s"), Name);
	}
	float NightBase() { return FMath::Max(0.f, CvNightBase.GetValueOnGameThread()) * float(FMath::Clamp(FS47Sky::InvasionLift, 1.0, 12.0)); } // INVASION-20261116
	// INVASION-HUD-20261116: Freeform's milder night minimum on the moon's lights only (FS47Sky::FreeformLift); INVASION's lift rules while it runs
	float MoonFloor() { return FS47Sky::InvasionLift > 1.0 ? 1.f : float(FMath::Clamp(FS47Sky::FreeformLift, 1.0, FS47Sky::FreeMostLift)); }
	float NightSkyIntensity(float Dawn) { return FMath::Lerp(0.055f * NightBase(), 1.98f, FMath::Clamp(Dawn, 0.f, 1.f)); }
}

void AS47Web::LoadLookdevEnvironment()
{
	bLookdevEnvironment = false;
	if (FParse::Param(FCommandLine::Get(), TEXT("S47LookdevOff"))) return;
	FString Text;
	const FString Path = FPaths::ProjectConfigDir() / TEXT("Props/lookdev-environment.json");
	const auto Root = FFileHelper::LoadFileToString(Text, *Path) ? S47J::Read(Text) : S47J::FObj();
	if (!Root || S47J::Int(Root, TEXT("schema_version"), -1) != 1)
	{
		UE_LOG(LogTemp, Warning, TEXT("S47: lookdev environment missing or invalid, existing lighting retained: %s"), *Path);
		return;
	}
	auto Read = [](const S47J::FObj& Json, FLookdevEnvironmentValues& Out)
	{
		if (!Json) return false;
		bool bOk = true;
		auto Value = [&](const TCHAR* Key, float& Target, double Low, double High)
		{
			double Number = 0;
			if (!Json->TryGetNumberField(Key, Number) || !FMath::IsFinite(Number) || Number < Low || Number > High) bOk = false;
			else Target = float(Number);
		};
		// Deliberately bounded art controls, not an alternate physical daylight renderer.
		Value(TEXT("sky_gain"), Out.SkyGain, .75, 1.25);
		Value(TEXT("sun_gain"), Out.SunGain, .75, 1.25);
		Value(TEXT("moon_gain"), Out.MoonGain, .75, 1.25);
		Value(TEXT("indirect_gain"), Out.IndirectGain, .75, 1.25);
		Value(TEXT("exposure_ev"), Out.ExposureEV, -.15, .15);
		Value(TEXT("fog_density_gain"), Out.FogDensityGain, .8, 1.2);
		Value(TEXT("scattering_distribution"), Out.Scattering, 0, .6);
		Value(TEXT("exterior_scattering"), Out.ExteriorScattering, 0, .65);
		Value(TEXT("fsss_scene_color"), Out.Fsss, 0, .07);
		const TArray<double> Albedo = S47J::Nums(Json, TEXT("fog_albedo"));
		if (Albedo.Num() != 3) return false;
		for (double Channel : Albedo) if (!FMath::IsFinite(Channel) || Channel < 0 || Channel > 255) bOk = false;
		if (bOk) Out.FogAlbedo = FLinearColor(float(Albedo[0] / 255), float(Albedo[1] / 255), float(Albedo[2] / 255));
		return bOk;
	};
	FLookdevEnvironmentValues Day, Night;
	if (!Read(S47J::Obj(Root, TEXT("day")), Day) || !Read(S47J::Obj(Root, TEXT("night")), Night))
	{
		UE_LOG(LogTemp, Warning, TEXT("S47: lookdev environment profile outside bounded ranges; existing lighting retained"));
		return;
	}
	LookdevDay = Day; LookdevNight = Night; bLookdevEnvironment = true;
	UE_LOG(LogTemp, Display, TEXT("S47: authored lookdev day/night profiles connected to existing SARO/motel sky, exposure and fog; sun direction remains clock-driven"));
}

float AS47Web::LookdevEnvironmentWeight() const
{
	if (!bLookdevEnvironment || CurrentArea != TEXT("saro")) return 0;
	// Motel exterior shares SARO's scene; do not spread this small lens/air adjustment
	// along the whole highway, into Caliche, or into the finale's atmosphere.
	const FVector At = S47Three::ToThree(Eye);
	const S47Geo::FRect Site = { -65, 60, -70, 110 };
	const double Outside = FMath::Min(S47Geo::Outside(Site, At.X, At.Z), S47Geo::Outside(S47Geo::MOTEL_RECT(), At.X, At.Z));
	return 1.f - float(FMath::SmoothStep(10.0, 50.0, Outside));
}

AS47Web::FLookdevEnvironmentValues AS47Web::LookdevEnvironmentNow() const
{
	FLookdevEnvironmentValues Result;
	const float Weight = LookdevEnvironmentWeight(), Day = FMath::Clamp(SkyDawn, 0.f, 1.f);
	if (Weight <= 0) return Result;
	auto Blend = [&](float FLookdevEnvironmentValues::*Field)
	{
		Result.*Field = FMath::Lerp(Result.*Field, FMath::Lerp(LookdevNight.*Field, LookdevDay.*Field, Day), Weight);
	};
	Blend(&FLookdevEnvironmentValues::SkyGain); Blend(&FLookdevEnvironmentValues::SunGain);
	Blend(&FLookdevEnvironmentValues::MoonGain); Blend(&FLookdevEnvironmentValues::IndirectGain);
	Blend(&FLookdevEnvironmentValues::ExposureEV); Blend(&FLookdevEnvironmentValues::FogDensityGain);
	Blend(&FLookdevEnvironmentValues::Scattering); Blend(&FLookdevEnvironmentValues::ExteriorScattering);
	Blend(&FLookdevEnvironmentValues::Fsss);
	Result.FogAlbedo = FMath::Lerp(Result.FogAlbedo, FMath::Lerp(LookdevNight.FogAlbedo, LookdevDay.FogAlbedo, Day), Weight);
	return Result;
}

float AS47Web::LightIntensity(const FString& Uuid) const
{
	const ULightComponent* L = LightByUuid(Uuid);
	return L ? L->Intensity / (L->IsA<UPointLightComponent>() ? 1.5f : 1.f) : 0.f;
}

void AS47Web::SetLightIntensity(const FString& Uuid, float Value)
{
	if (ULightComponent* L = LightByUuid(Uuid)) L->SetIntensity(Value * (L->IsA<UPointLightComponent>() ? 1.5f : 1.f));
}

void AS47Web::SuppressFloodLight(int32 Set, int32 Index)
{
	SuppressedPools.Add(PoolId(Set, Index));
}

void AS47Web::BuildArrayLighting()
{
	for (FArrayLight& P : ArrayLights) if (P.Light.IsValid()) P.Light->DestroyComponent();
	ArrayLights.Reset();
	FS47GlowPoints* G = Glow(TEXT("ext.glow.points"));
	if (!G) return;
	// Exterior.ts's remaining six field posts have real heads but no material-flood slots.
	// Their exported glows supply source positions; each beam covers its nearest reflector.
	constexpr int32 Targets[6] = { 6, 5, 8, 9, 10, 11 }; // S-07, S-06, S-09, S-10, S-11, S-12
	constexpr float Cones[6] = { 38.f, 35.f, 42.f, 43.f, 43.f, 42.f };
	const FTransform Transform = NodeWorldThree(G->Node);
	for (int32 I = 0; I < UE_ARRAY_COUNT(Targets); ++I)
	{
		const int32 Point = I + 5, Dish = Targets[I];
		if (!G->Pos.IsValidIndex(Point) || Dish >= DishCount()) continue;
		FVector At = Transform.TransformPosition(G->Pos[Point]);
		if (At.Y < -900) continue;
		// ARRAY-LAMPS: with a cobra head on the post (S47StreetLamps) the source is in its bowl, thrown down and out over the antenna
		FVector Spot, Aim;
		const bool bHead = S47StreetLamps::FieldHead(this, At.X, At.Z, Spot, Aim);
		if (bHead) At = Spot;
		USpotLightComponent* L = NewObject<USpotLightComponent>(this);
		L->SetupAttachment(GetRootComponent());
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0);
		L->SetLightColor(S47Three::Hex(0xff9a45));
		L->SetWorldLocationAndRotation(S47Three::ToUE(At), S47Three::DirToUE((bHead ? Aim : DishBowlTarget(*this, Dish)) - At).Rotation());
		if (bHead) { L->SetInnerConeAngle(S47StreetLamps::FieldCone * 0.4f); L->SetOuterConeAngle(S47StreetLamps::FieldCone); }
		else { L->SetInnerConeAngle(Cones[I] * 0.68f); L->SetOuterConeAngle(Cones[I]); }
		L->SetAttenuationRadius(3200.f);
		L->SetSourceRadius(18.f); L->SetSoftSourceRadius(12.f);
		L->SetCastShadows(true); L->SetCastVolumetricShadow(true);
		L->ContactShadowLengthInWS = true; L->ContactShadowLength = 20.f;
		L->ContactShadowCastingIntensity = 0.65f;
		L->SetVolumetricScatteringIntensity(0.6f);
		L->SetIndirectLightingIntensity(1.f);
		L->SetVisibility(false);
		L->RegisterComponent();
		ArrayLights.Add({ Dish, Point, At, L });
	}
	UE_LOG(LogTemp, Display, TEXT("S47: array lighting %d sources fitted to the exported field lamp heads"), ArrayLights.Num());
}

float AS47Web::ExteriorDaylightMask(int32 Set, int32 Slot) const
{
 if (!FloodSets.IsValidIndex(Set)) return 1.f;
 const FString& Key = FloodSets[Set].Key;
 const bool Ordinary = (Key == TEXT("site") && ((Slot >= 0 && Slot <= 9) || (Slot >= 12 && Slot <= 15) || (Slot >= 17 && Slot <= 19)))
  || (Key == TEXT("court") && ((Slot >= 2 && Slot <= 8) || Slot == 10 || Slot == 11))
  || (Key == TEXT("town") && Slot >= 1 && Slot <= 8) // street, facade and gas canopy/sign; not shop/radio interiors
  || (Key == TEXT("field") && (Slot == 2 || Slot == 3 || Slot == 5));
 if (!Ordinary) return 1.f; // headlights, B12, survey work light, indicators and indoor circuits
 if (Key == TEXT("site") && Slot < 5)
 {
  const FLinearColor C = FloodCol(Set, Slot);
  if (C.R > C.G * 4.f && C.R > C.B * 8.f) return 1.f; // authored ArrayBack red event
 }
 // SkyDawn is assigned the full Daylight() value by SetSkyLighting, including evening.
 const float T = FMath::Clamp(SkyDawn / .35f, 0.f, 1.f);
 return 1.f - T * T * (3.f - 2.f * T);
}

void AS47Web::UpdateArrayLighting()
{
	FS47GlowPoints* G = Glow(TEXT("ext.glow.points"));
	const int32 Site = FloodSet(TEXT("site"));
	if (!G || Site < 0) return;
	const FVector Camera = S47Three::ToThree(Eye);
	const FTransform Transform = NodeWorldThree(G->Node);
	const bool bArea = ObjAt(G->Node).Shown();
	const FLinearColor C = FloodCol(Site, 0);
	const float ColorGain = FMath::Max(1.f, FMath::Max3(C.R, C.G, C.B));
	const float DayMask = ExteriorDaylightMask(Site, 0);
	for (int32 I = 0; I < 11; ++I) G->SetOutputScale(I, ExteriorDaylightMask(Site, I < 5 ? I : 0));
	const float K = FMath::Max(0.f, FloodPos(Site, 0).A / 46.f) * FMath::Max(0.f, FloodScaleOf(Site) / 0.07f) * DayMask;
	// ArrayBack hides the post glows even during its red flashes. The shared red pool state
	// overrides that ordinary off switch, while the cached source stays on the actual post.
	const bool bRed = C.R > C.G * 4.f && C.R > C.B * 8.f;
	for (FArrayLight& P : ArrayLights)
	{
		USpotLightComponent* L = P.Light.Get();
		if (!L || !G->Pos.IsValidIndex(P.Glow) || !G->Col.IsValidIndex(P.Glow)) continue;
		const float Dist = FVector::Distance(Camera, P.At);
		const FLinearColor GlowColor = G->Col[P.Glow];
		const bool bGlow = Transform.TransformPosition(G->Pos[P.Glow]).Y > -900 && FMath::Max3(GlowColor.R, GlowColor.G, GlowColor.B) > 0.0001f;
		const bool bOn = bArea && Dist < 200.f && K > 0.001f && (bGlow || bRed);
		if (L->IsVisible() != bOn) L->SetVisibility(bOn);
		// ARRAY-LAMPS: a cobra head's bowl and halo carry the same feed at any distance (the light on the ground only near)
		FVector Spot, Aim;
		const bool bHead = S47StreetLamps::FieldHead(this, P.At.X, P.At.Z, Spot, Aim);
		const float Feed = bArea && K > 0.001f && (bGlow || bRed) ? K * (bRed ? 1.f : FMath::Max3(GlowColor.R, GlowColor.G, GlowColor.B)) : 0.f;
		// SARO-LIGHT-20261203 (s47.look.SaroLight): the field's posts colour-corrected mercury, each a little different (C / ColorGain and 1 with the switch 0)
		const int32 Post = int32(&P - ArrayLights.GetData());
		const FLinearColor PostColour = FS47SaroLight::ArrayColour(Post, C / ColorGain, bRed);
		const float PostVary = bRed ? 1.f : FS47SaroLight::ArrayVary(Post);
		FS47SaroLight::NoteFeed(bRed ? 0.f : Feed); // (the control room's window spill: the lamps, never the alarm's red flashes)
		// (SARO-LIGHT-20261203: by budget, never more than built: on Medium/High within 80 m, none on Low, no volumetric shadow; as built with
		// the switch 0; asked lit or not, so its kept values stay kept while the post is dark)
		const bool bPostShadow = FS47SaroLight::ArrayShadow(L, Graphics.Shadows > 0 && (LightingQuality > 0 || Dist < 37.f) && (!bHead || (L->CastShadows ? Dist < 130.f : Dist < 110.f)),
			bOn, Graphics.Shadows, Graphics.Detail, Dist);
		if (!bOn)
		{
			if (bHead) S47StreetLamps::ShineField(this, P.At.X, P.At.Z, PostColour * (6.f * Feed * PostVary), L, Feed); // (LAMPS-ALL2: its feed for the bowl and cone)
			continue;
		}
		L->SetWorldRotation(S47Three::DirToUE((bHead ? Aim : DishBowlTarget(*this, P.Dish)) - P.At).Rotation());
		L->SetLightColor(PostColour);
		L->SetIntensity(480.f * K * ColorGain * PostVary * (bRed ? 1.f : FMath::Max3(GlowColor.R, GlowColor.G, GlowColor.B)));
		// (a head keeps the exterior lamps' shadow reach, critics round 8: drawn within 110 m, dropped past 130 m)
		L->SetCastShadows(bPostShadow);
		if (bHead) S47StreetLamps::ShineField(this, P.At.X, P.At.Z, PostColour * (6.f * Feed * PostVary), L, Feed); // (LAMPS-ALL2: its feed for the bowl and cone)
	}
}

void AS47Web::BuildNativeLighting()
{
	LoadLookdevEnvironment();
	PoolRoots.SetNum(FloodSets.Num());
	for (const FS47WebNode& N : Nodes) for (const int32 MatId : N.Mats)
		if (const int32* Set = MatFloodSet.Find(MatId)) PoolRoots[*Set].AddUnique(N.Root);
	for (int32 S = 0; S < FloodSets.Num(); ++S)
	{
		const FFloodSet& F = FloodSets[S];
		for (int32 I = 0; I < F.W; ++I)
		{
			const bool bArray = F.Key == TEXT("site") && I < UE_ARRAY_COUNT(ArrayDishes) && DishCount() > ArrayDishes[I];
			const bool bDown = (F.Key == TEXT("site") && I < 8) || (F.Key == TEXT("field") && I == 2) || (F.Key == TEXT("court") && I >= 10 && I <= 11) || (F.Key == TEXT("town") && I >= 1 && I <= 7);
			UPointLightComponent* L = bDown ? NewObject<USpotLightComponent>(this) : NewObject<UPointLightComponent>(this);
			if (USpotLightComponent* Spot = Cast<USpotLightComponent>(L))
			{
				Spot->SetInnerConeAngle(bArray ? ArrayCones[I] * 0.68f : 42.f); Spot->SetOuterConeAngle(bArray ? ArrayCones[I] : 78.f);
				Spot->SetWorldRotation(FRotator(-90, 0, 0));
			}
			L->SetupAttachment(GetRootComponent());
			L->SetMobility(EComponentMobility::Movable);
			L->SetIntensityUnits(ELightUnits::Candelas);
			L->SetIntensity(0);
			const bool bCab = F.Key == TEXT("cab"), bDial = F.Key == TEXT("hut") && I == 0;
			L->SetSourceRadius(bArray ? 18.f : bCab || bDial ? 1.5f : F.Key == TEXT("annex") || F.Key == TEXT("diner") ? 12.f : 7.f);
			L->SetSoftSourceRadius(bArray ? 12.f : bCab || bDial ? 1.f : 4.f);
			// The dashboard and valve receiver emit over narrow instrument faces, not a bulb.
			if (bCab || bDial) L->SetSourceLength(bCab ? 24.f : 16.f);
			L->SetCastShadows(true);
			L->SetCastVolumetricShadow(true);
			L->ContactShadowLengthInWS = true; L->ContactShadowLength = bCab || bDial ? 6.f : 16.f;
			L->ContactShadowCastingIntensity = 0.75f;
			L->SetVolumetricScatteringIntensity(bCab || bDial ? 0.f : 0.6f);
			L->SetIndirectLightingIntensity(1.f);
			L->RegisterComponent();
			PoolLights.Add({ S, I, FMath::Max(F.Pos[I].A, 1.f), L });
		}
	}
	BuildFixtureLighting();
	BuildScreenLighting();
	BuildArrayLighting();
	BuildExteriorLighting();
	BuildLabLighting();
	AExponentialHeightFog* Fog = GetWorld()->SpawnActor<AExponentialHeightFog>();
	Fog->SetOwner(this);
	LightingFog = Fog->GetComponent();
	LightingFog->SetVolumetricFog(true);
	LightingFog->SetFogHeightFalloff(0.18f);
	LightingFog->SetVolumetricFogScatteringDistribution(0.35f);
	LightingFog->SetVolumetricFogAlbedo(FColor(210, 220, 235));
	LightingFog->SetVolumetricFogDistance(14000.f);
	LightingFog->SetFogMaxOpacity(0.92f);
	// Bounded experimental comparison only. Keep the approved atmosphere by default.
	LightingFog->FSSSSceneColorScatteringAmountScale = .07f;
	LightingFog->FSSSSceneColorScatteringAmountPower = 1.5f;
	LightingFog->FSSSSpreadScale = .3f;
	LightingFog->FSSSBlurControl = .15f;
	NightSky = NewObject<USkyLightComponent>(this);
	NightSky->SetupAttachment(GetRootComponent());
	NightSky->SetMobility(EComponentMobility::Movable);
	NightSky->CubemapResolution = 64;
	NightSky->SkyDistanceThreshold = 1500000.f;
	NightSky->SetIntensity(NightSkyIntensity(0.f));
	NightSky->SetLightColor(FLinearColor(0.42f, 0.57f, 1.f));
	NightSky->RegisterComponent();
	// Several area moons can be visible together (road/diner). Give them stable distinct
	// priorities; hidden areas remain excluded by Enter(). The active sun takes precedence.
	int32 MoonPriority = 0;
	for (FLightRef& R : Lights) if (UDirectionalLightComponent* Moon = Cast<UDirectionalLightComponent>(R.L.Get()))
		Moon->SetForwardShadingPriority(++MoonPriority);
	DawnSun = NewObject<UDirectionalLightComponent>(this);
	DawnSun->SetupAttachment(GetRootComponent());
	DawnSun->SetMobility(EComponentMobility::Movable);
	DawnSun->SetLightColor(FLinearColor(1.f, 0.55f, 0.28f));
	DawnSun->SetIntensity(0);
	DawnSun->SetForwardShadingPriority(0);
	DawnSun->SetCastShadows(true);
	DawnSun->LightSourceAngle = 0.545f;
	DawnSun->LightSourceSoftAngle = 0.08f;
	DawnSun->ContactShadowLengthInWS = true; DawnSun->ContactShadowLength = 20.f;
	DawnSun->ContactShadowCastingIntensity = 0.65f;
	DawnSun->RegisterComponent();
	BuildClouds();
	SetLightingQuality(TEXT("high"));
	UpdateNativeFog();
	UE_LOG(LogTemp, Display, TEXT("S47: native lighting, %d lamp slots, Lumen (hardware when available), fixed exposure, no material floods or hemisphere"), PoolLights.Num());
	UE_LOG(LogTemp, Display, TEXT("S47: night contrast sky=%.3f moon=%.3f indirect=%.2f; direct lamp pools unchanged"), NightSkyIntensity(0.f), 0.055f, 0.52f);
}

void AS47Web::SetLightingQuality(const FString& Quality)
{
	ApplyGraphicsSettings(FS47GraphicsSettings::ForPreset(Quality));
}

const FPostProcessSettings* AS47Web::GetGraphicsPostProcess() const
{
	return LightingPost ? &LightingPost->Settings : nullptr;
}

TSharedPtr<FJsonObject> AS47Web::GraphicsReadback() const
{
	auto O = MakeShared<FJsonObject>();
	for (const TCHAR* Name : { TEXT("r.ScreenPercentage"), TEXT("sg.ShadowQuality"), TEXT("sg.AntiAliasingQuality"),
		TEXT("sg.GlobalIlluminationQuality"), TEXT("sg.ReflectionQuality"), TEXT("r.Lumen.HardwareRayTracing"),
		TEXT("r.RayTracing.ResidentGeometryMemoryPoolSizeInMB"),
		TEXT("r.ShadowQuality"), TEXT("r.ContactShadows"), TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO"),
		TEXT("r.VolumetricFog"), TEXT("r.VolumetricFog.GridPixelSize"), TEXT("r.VolumetricFog.GridSizeZ"),
		TEXT("r.Streaming.MipBias"), TEXT("r.MaxAnisotropy"), TEXT("r.Streaming.PoolSize"),
		TEXT("r.Shadow.Virtual.MaxPhysicalPages"), TEXT("r.LumenScene.SurfaceCache.AtlasSize"), TEXT("r.TSR.History.ScreenPercentage"),
		TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"), TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),
		TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"), TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),
		TEXT("r.Shadow.Virtual.MarkPixelPagesMipModeLocal"), TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),
		TEXT("r.SSR.Quality"), TEXT("r.Lumen.Reflections.Allow"), TEXT("r.MaterialQualityLevel"),
		TEXT("r.PSOPrecache.Components"), TEXT("r.PSOPrecache.GlobalShaders"),
		// GRAPHICS-MAX-20261203: what the MAX tiers move (some through the engine's cinematic groups)
		TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), TEXT("r.Shadow.Virtual.ResolutionLodBiasLocalMoving"),
		TEXT("r.VolumetricFog.HistoryMissSupersampleCount"),
		TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution"),
		TEXT("r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget"), TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.DownsampleFactor"),
		TEXT("r.Lumen.HardwareRayTracing.HitLighting.Allowed"), TEXT("r.Lumen.Reflections.DownsampleFactor"),
		TEXT("r.MegaLights.EnableForProject"), TEXT("r.MegaLights.Allowed") })
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name)) O->SetNumberField(Name, V->GetFloat());
	if (const FPostProcessSettings* P = GetGraphicsPostProcess())
	{
		O->SetNumberField(TEXT("giMethod"), int32(P->DynamicGlobalIlluminationMethod));
		O->SetNumberField(TEXT("reflectionMethod"), int32(P->ReflectionMethod));
		O->SetNumberField(TEXT("lumenSceneQuality"), P->LumenSceneLightingQuality);
		O->SetNumberField(TEXT("lumenGatherQuality"), P->LumenFinalGatherQuality);
		O->SetNumberField(TEXT("lumenReflectionQuality"), P->LumenReflectionQuality);
		O->SetNumberField(TEXT("lumenRayLightingMode"), int32(P->LumenRayLightingMode));
		O->SetNumberField(TEXT("aoIntensity"), P->AmbientOcclusionIntensity);
		O->SetNumberField(TEXT("ssrQuality"), P->ScreenSpaceReflectionQuality);
		O->SetNumberField(TEXT("lumenSceneDetail"), P->LumenSceneDetail);
		O->SetNumberField(TEXT("lumenSceneViewDistance"), P->LumenSceneViewDistance);
		O->SetNumberField(TEXT("lumenMaxTraceDistance"), P->LumenMaxTraceDistance);
		O->SetNumberField(TEXT("lumenMaxRoughnessToTraceReflections"), P->LumenMaxRoughnessToTraceReflections);
		O->SetBoolField(TEXT("megaLights"), P->bOverride_bMegaLights && P->bMegaLights);
	}
	O->SetNumberField(TEXT("requestedReflectionTier"), Graphics.Reflections);
	O->SetNumberField(TEXT("resolvedReflectionTier"), Graphics.ResolvedReflections());
	O->SetBoolField(TEXT("reflectionFallback"), Graphics.Reflections != Graphics.ResolvedReflections());
	O->SetNumberField(TEXT("fogTier"), Graphics.Fog);
	O->SetNumberField(TEXT("cloudTier"), Graphics.Clouds);
	O->SetBoolField(TEXT("cloudVisible"), Clouds && Clouds->IsVisible());
	O->SetNumberField(TEXT("cloudSamples"), Clouds ? Clouds->ViewSampleCountScale : 0.f);
	O->SetBoolField(TEXT("skyRealtimeCapture"), NightSky && NightSky->bRealTimeCapture);
	const auto Look = LookdevEnvironmentNow();
	auto Environment = MakeShared<FJsonObject>();
	Environment->SetBoolField(TEXT("enabled"), bLookdevEnvironment);
	Environment->SetNumberField(TEXT("spatialWeight"), LookdevEnvironmentWeight());
	Environment->SetNumberField(TEXT("dayWeight"), FMath::Clamp(SkyDawn, 0.f, 1.f));
	Environment->SetNumberField(TEXT("skyGain"), Look.SkyGain);
	Environment->SetNumberField(TEXT("sunGain"), Look.SunGain);
	Environment->SetNumberField(TEXT("moonGain"), Look.MoonGain);
	Environment->SetNumberField(TEXT("indirectGain"), Look.IndirectGain);
	Environment->SetNumberField(TEXT("sceneExposureEV"), Look.ExposureEV);
	Environment->SetNumberField(TEXT("userExposureEV"), ExposureOffset);
	Environment->SetNumberField(TEXT("actualExposureEV"), LightingPost ? LightingPost->Settings.AutoExposureBias : 0.f);
	Environment->SetNumberField(TEXT("actualSkyIntensity"), NightSky ? NightSky->Intensity : 0.f);
	Environment->SetNumberField(TEXT("actualSunIntensity"), DawnSun ? DawnSun->Intensity : 0.f);
	if (DawnSun)
	{
		const FVector SunDirection = S47Three::ToThree(-DawnSun->GetForwardVector()).GetSafeNormal();
		S47J::Set(Environment, TEXT("actualSunDirectionThree"), TArray<double>{ SunDirection.X, SunDirection.Y, SunDirection.Z });
	}
	Environment->SetNumberField(TEXT("actualFogDensity"), LightingFog ? LightingFog->FogDensity : 0.f);
	Environment->SetNumberField(TEXT("actualScatteringDistribution"), LightingFog ? LightingFog->VolumetricFogScatteringDistribution : 0.f);
	Environment->SetBoolField(TEXT("actualFSSS"), LightingFog && LightingFog->bEnableFSSS);
	Environment->SetNumberField(TEXT("actualFSSSSceneColor"), LightingFog ? LightingFog->FSSSSceneColorScatteringAmountScale : 0.f);
	O->SetObjectField(TEXT("lookdevEnvironment"), Environment);
	O->SetObjectField(TEXT("lookdevMaterials"), S47Lookdev::Readback(this));
	return O;
}

void AS47Web::ApplyGraphicsSettings(const FS47GraphicsSettings& Settings)
{
	Graphics = Settings; Graphics.Normalize();
	S47TexCap::SetUltra(Graphics.PresetId() == TEXT("ultra") || Graphics.PresetId() == TEXT("max")); // D203-20261126 (s47.perf.Tex8kBias): 8192 imports at 4096 below Ultra (MAX as Ultra)
	LightingQuality = Graphics.Detail; // Existing local-lamp/decorative budgets keep their meaning.
	const int32 Shadow = Graphics.Shadows, GI = Graphics.IndirectLighting, Reflection = Graphics.ResolvedReflections();
	// Broad scalability groups come first: shadows also write volumetric-fog variables.
	// Independent controls below then restore the requested combinations. Effects/material
	// scalability and the project's PSO policy are deliberately never changed here.
	// GRAPHICS-MAX-20261203: the MAX tiers take the engine's cinematic groups (sg 4: shadows 4, indirect lighting 3) and the Epic
	// reflection group (sg 3: full-resolution Lumen reflections, finer screen-space reconstruction); the lower tiers are as they were.
	// What those groups set at scalability priority goes back by itself when the group steps down; what is set here below by Cvar
	// (game-override priority) is set for every tier.
	Cvar(TEXT("sg.ShadowQuality"), Shadow);
	Cvar(TEXT("sg.AntiAliasingQuality"), Graphics.AntiAliasing);
	Cvar(TEXT("sg.GlobalIlluminationQuality"), GI + 1);
	Cvar(TEXT("sg.ReflectionQuality"), Reflection >= 4 ? 3 : FMath::Min(Reflection, 2));
	// The engine gives Low only 512 pages, which overflowed at full scale in SARO (55 unserved pages in
	// a real session) and rebuilds the pool on every step. Low and High share one pool; Ultra keeps its own.
	// VRAM-GUARD-20261123: the level's memory caps (S47VramGuard). The 0.9.185 values (2048 and 4096 pages, the
	// wide ray pool on an 8 GB card, the engine groups' texture pool, surface cache and TSR history) unless the
	// guard found the level over the driver's budget: then Ultra's shadows may take 3072 pages, and so on.
	const FS47VramPlan Vram = S47VramGuard::PlanForApply(Graphics);
	Cvar(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), Vram.ShadowPages);
	Cvar(TEXT("r.Shadow.Virtual.OnePassProjection.MaxLightsPerPixel"), 32);
	Cvar(TEXT("r.ScreenPercentage"), Graphics.RenderScale);
	// (GRAPHICS-MAX-20261203, shadows MAX: the cinematic group's 16 rays of 8 samples for a soft, correct penumbra; local lights' pages
	// half a level finer than full resolution, moving or not (the group's LocalMoving 0); the directional light keeps the engine's
	// -1.5 from the group, already finer than full resolution)
	Cvar(TEXT("r.Shadow.Virtual.MarkPixelPagesMipModeLocal"), Shadow >= 3 ? 0 : 2);
	Cvar(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"), Shadow == 4 ? 16 : Shadow == 3 ? 8 : Shadow == 2 ? 4 : 2);
	Cvar(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"), Shadow == 4 ? 16 : Shadow == 3 ? 8 : Shadow == 2 ? 4 : 2);
	Cvar(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"), Shadow == 4 ? 8 : Shadow == 3 ? 4 : 2);
	Cvar(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"), Shadow == 4 ? 8 : Shadow == 3 ? 4 : 2);
	// On Ultra (Shadow == 3) under an 8 GB VRAM guard cap (ShadowPages <= 3072), step local VSM bias up to 0.5 to prevent page-pool overflows.
	CvarF(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"), Shadow == 4 ? -.5f : Shadow == 3 ? (Vram.ShadowPages <= 3072 ? .5f : 0.f) : 1.f);
	Cvar(TEXT("r.ContactShadows"), Shadow >= 2);
	Cvar(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO"), GI > 0);
	Cvar(TEXT("r.Lumen.HardwareRayTracing"), Graphics.bHardwareRayTracing ? 1 : 0);
	// UE5.8 RayTracingGeometryManager's real retention pool defaults to 400 MiB.
	// Its unchanged 20% resident warning needs modest headroom for this dense High scene.
	// Use the existing RHI's memory stats (Vulkan and D3D), never an external GPU probe.
	// (VRAM-GUARD-20261123: 640 MiB as before, unless the guard needs the room; the referenced geometry stays either way.)
	FTextureMemoryStats Memory;
	if (GDynamicRHI) RHIGetTextureMemoryStats(Memory);
	const bool HighHardware = Graphics.Detail >= 1 && GI > 0 && Graphics.bHardwareRayTracing;
	const int32 GeometryPool = Vram.RayGeometryPoolMB;
	Cvar(TEXT("r.RayTracing.ResidentGeometryMemoryPoolSizeInMB"), GeometryPool);
	// (a pool under the referenced set holds that set in effect: the manager evicts only unreferenced geometry; the line says so)
	UE_LOG(LogTemp, Display, TEXT("S47: ray geometry retention pool %d MiB%s, dedicated VRAM %lld MiB, High HWRT %d; warning threshold unchanged"),
		GeometryPool, Vram.RayResidentMB > GeometryPool ? *FString::Printf(TEXT(" (about %d MiB resident: the referenced geometry stays)"), Vram.RayResidentMB) : TEXT(""),
		static_cast<long long>(Memory.DedicatedVideoMemory >= 0 ? Memory.DedicatedVideoMemory / (1024 * 1024) : -1), HighHardware ? 1 : 0);
	// the engine's texture group would set 1000 MB, the GI group the surface cache and the AA group the TSR history; set them here,
	// after those groups, so the plan's values hold (a display ApplySettings resets the groups, and OnReapplyGraphics comes back here)
	Cvar(TEXT("r.Streaming.PoolSize"), Vram.TexturePoolMB);
	Cvar(TEXT("r.LumenScene.SurfaceCache.AtlasSize"), Vram.LumenAtlas);
	Cvar(TEXT("r.TSR.History.ScreenPercentage"), Vram.TsrHistoryPercent);
	UE_LOG(LogTemp, Display, TEXT("S47: graphics memory %s: %s"), Vram.bLegacy ? TEXT("as 0.9.185") : Vram.Caps ? TEXT("capped by the vram guard") : TEXT("planned, no cap needed"), *Vram.CapText());
	Cvar(TEXT("r.VolumetricFog"), Graphics.Fog > 0);
	// GRAPHICS-MAX-20261203: shadows MAX makes the fog volume finer (the shadow shafts in the lamp, headlight and flashlight cones come from
	// it; those lights already cast volumetric shadows); the fog's density and the sky are not touched. S47VramGuard counts the same grid.
	Cvar(TEXT("r.VolumetricFog.GridPixelSize"), Graphics.Fog == 2 ? (Shadow == 4 ? 6 : 8) : (Shadow == 4 ? 12 : 16));
	Cvar(TEXT("r.VolumetricFog.GridSizeZ"), Graphics.Fog == 2 ? (Shadow == 4 ? 128 : 96) : (Shadow == 4 ? 96 : 64));
	// Avoid the engine's low texture preset (bias16 and a fixed small pool). Keep the
	// current pool policy, allowing modest per-texture reductions under memory pressure.
	static const int32 TextureBias[] = { 2, 1, 0, 0 }, Anisotropy[] = { 2, 4, 4, 8 };
	Cvar(TEXT("r.Streaming.MipBias"), TextureBias[Graphics.Textures]);
	Cvar(TEXT("r.MaxAnisotropy"), Anisotropy[Graphics.Textures]);
	if (LightingPost)
	{
		FPostProcessSettings& P = LightingPost->Settings;
		P.bOverride_DynamicGlobalIlluminationMethod = true;
		P.DynamicGlobalIlluminationMethod = GI == 0 ? EDynamicGlobalIlluminationMethod::None : EDynamicGlobalIlluminationMethod::Lumen;
		// (GRAPHICS-MAX-20261203, indirect lighting MAX: twice Ultra's scene lighting and final gather quality, small objects in the
		// Lumen scene, and twice the engine's 200 m of scene and traces for the open desert; below MAX the engine's defaults as before)
		P.bOverride_LumenSceneLightingQuality = true; P.LumenSceneLightingQuality = GI == 3 ? 2.f : GI == 2 ? 1.f : 0.5f;
		P.bOverride_LumenFinalGatherQuality = true; P.LumenFinalGatherQuality = GI == 3 ? 2.f : GI == 2 ? 1.f : 0.5f;
		P.bOverride_LumenSceneDetail = true; P.LumenSceneDetail = GI == 3 ? 2.f : 1.f;
		P.bOverride_LumenSceneViewDistance = true; P.LumenSceneViewDistance = GI == 3 ? 40000.f : 20000.f;
		P.bOverride_LumenMaxTraceDistance = true; P.LumenMaxTraceDistance = GI == 3 ? 40000.f : 20000.f;
		P.bOverride_LumenAmbientOcclusionIntensity = true; P.LumenAmbientOcclusionIntensity = 0.7f;
		P.bOverride_LumenSkylightLeaking = true; P.LumenSkylightLeaking = 0.f;
		P.bOverride_AmbientOcclusionIntensity = true; P.AmbientOcclusionIntensity = GI == 0 ? 0.55f : 0.35f;
		P.bOverride_AmbientOcclusionRadius = true; P.AmbientOcclusionRadius = 45.f;
		P.bOverride_AmbientOcclusionRadiusInWS = true; P.AmbientOcclusionRadiusInWS = true;
		P.bOverride_AmbientOcclusionPower = true; P.AmbientOcclusionPower = 1.1f;
		P.bOverride_AmbientOcclusionQuality = true; P.AmbientOcclusionQuality = 40.f;
		P.bOverride_ReflectionMethod = true;
		P.ReflectionMethod = Reflection == 0 ? EReflectionMethod::None : Reflection == 1 ? EReflectionMethod::ScreenSpace : EReflectionMethod::Lumen;
		// (GRAPHICS-MAX-20261203, reflections MAX: twice Ultra's quality, rough surfaces up to 0.6 traced rather than taken from the GI)
		P.bOverride_LumenReflectionQuality = true; P.LumenReflectionQuality = Reflection == 4 ? 2.f : Reflection == 3 ? 1.f : 0.5f;
		P.bOverride_LumenReflectionsScreenTraces = true; P.LumenReflectionsScreenTraces = true;
		P.bOverride_LumenMaxReflectionBounces = true; P.LumenMaxReflectionBounces = 1;
		P.bOverride_LumenMaxRoughnessToTraceReflections = true; P.LumenMaxRoughnessToTraceReflections = Reflection == 4 ? 0.6f : 0.35f;
		P.bOverride_LumenRayLightingMode = true; P.LumenRayLightingMode = Reflection >= 3 ? ELumenRayLightingModeOverride::HitLightingForReflections : ELumenRayLightingModeOverride::SurfaceCache;
		// GRAPHICS-MAX-20261203: the experimental MegaLights switch (Options, off by default): every shadowed lamp sampled stochastically
		// with ray-traced shadows (needs SM6 and ray tracing; the engine leaves it off where it cannot run)
		P.bOverride_bMegaLights = true; P.bMegaLights = Graphics.bMegaLights;
	}
	ApplyCloudQuality();
	UpdateNativeFog(); // Apply the Fog Off/Low gate before the menu's immediate readback.
	// GPU-FPS-20261126: the s47.perf cuts last, over the tier's own values (all 0 by default: nothing changes); a change of one at runtime
	// applies the graphics again from here
	FS47Look86::SetOption(Graphics.Look86); // LOOK86-OPTION-20261126: the options row (OFF 0, SUBTLE half, FULL 1)
	S47Mirrors::SetQuality(Graphics.Mirrors); // MIRROR-OPTION-20261126: the truck mirrors' tier (s47.perf.MirrorLite / MirrorEveryOther 1 still force their cut)
	S47Perf::SetReapply([Web = TWeakObjectPtr<AS47Web>(this)] { if (Web.IsValid()) Web->ApplyGraphicsSettings(Web->GetGraphicsSettings()); });
	S47Perf::Apply(Graphics);
	if (Reflection != Graphics.Reflections)
		UE_LOG(LogTemp, Display, TEXT("S47: graphics reflections requested=%d resolved=screen-space because indirect lighting is off; Lumen preference retained"), Graphics.Reflections);
	UE_LOG(LogTemp, Display, TEXT("S47: lighting quality %s, Lumen %s, volumetrics %s"), *Graphics.LegacyQuality(), GI > 0 ? TEXT("on") : TEXT("off"), Graphics.Fog > 0 ? TEXT("on") : TEXT("off"));
	const auto Readback = GraphicsReadback();
	UE_LOG(LogTemp, Display, TEXT("S47: graphics %s actual scale=%.0f shadows=%.0f GI=%.0f reflection=%.0f HWRT=%.0f fog=%.0f texBias=%.0f anisotropy=%.0f clouds=%d samples=%.2f"),
		*Graphics.PresetId(), Readback->GetNumberField(TEXT("r.ScreenPercentage")), Readback->GetNumberField(TEXT("sg.ShadowQuality")),
		Readback->GetNumberField(TEXT("sg.GlobalIlluminationQuality")), Readback->GetNumberField(TEXT("sg.ReflectionQuality")),
		Readback->GetNumberField(TEXT("r.Lumen.HardwareRayTracing")), Readback->GetNumberField(TEXT("r.VolumetricFog")),
		Readback->GetNumberField(TEXT("r.Streaming.MipBias")), Readback->GetNumberField(TEXT("r.MaxAnisotropy")),
		Readback->GetBoolField(TEXT("cloudVisible")), Readback->GetNumberField(TEXT("cloudSamples")));
	// GRAPHICS-MAX-20261203: the values the MAX tiers move, as the engine holds them
	if (Shadow == 4 || GI == 3 || Reflection == 4 || Graphics.bMegaLights)
		UE_LOG(LogTemp, Display, TEXT("S47: graphics MAX tiers actual: shadows %d (sg %.0f, SMRT %.0f x %.0f, local bias %.1f, fog grid %.0f/%.0f), indirect %d (sg %.0f, probes 1/%.0f, octahedron %.0f), reflections %d (sg %.0f, hit lighting %.0f), MegaLights %d"),
			Shadow, Readback->GetNumberField(TEXT("sg.ShadowQuality")), Readback->GetNumberField(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal")),
			Readback->GetNumberField(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal")), Readback->GetNumberField(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal")),
			Readback->GetNumberField(TEXT("r.VolumetricFog.GridPixelSize")), Readback->GetNumberField(TEXT("r.VolumetricFog.GridSizeZ")),
			GI, Readback->GetNumberField(TEXT("sg.GlobalIlluminationQuality")), Readback->GetNumberField(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor")),
			Readback->GetNumberField(TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution")), Reflection, Readback->GetNumberField(TEXT("sg.ReflectionQuality")),
			Readback->GetNumberField(TEXT("r.Lumen.HardwareRayTracing.HitLighting.Allowed")), Graphics.bMegaLights ? 1 : 0);
}

void AS47Web::UpdateFinaleSkyCapture()
{
	if (!NightSky) return;
	if (CurrentArea == TEXT("roswell") && FinaleGroundShade > 0)
	{
		if (!FinaleSkyCaptureRestore.IsSet())
		{
			FinaleSkyCaptureRestore = NightSky->GetComponentLocation();
			NightSky->SetWorldLocation(Eye); bSkyCaptured = false;
		}
		else if (FVector::DistSquared(NightSky->GetComponentLocation(), Eye) >= 25000. * 25000.)
		{
			NightSky->SetWorldLocation(Eye); bSkyCaptured = false;
		}
	}
	else if (FinaleSkyCaptureRestore.IsSet())
	{
		NightSky->SetWorldLocation(*FinaleSkyCaptureRestore);
		FinaleSkyCaptureRestore.Reset(); bSkyCaptured = false;
	}
}

void AS47Web::SetSkyLighting(float Daylight, const FVector& SunDirection, float Sun, float Flash, float Evening, float Twilight)
{
	SkyDawn = Daylight; SkySun = Sun; SkyFlash = Flash; SkyEvening = Evening; SkyTwilight = Twilight;
	// LOOK86-20261117: the test look (off by default) follows the same sun factor; it never writes this world's own post-process volume
	FS47Look86::Step(this, Daylight, SunDirection.Y);
	// PHOTO86-20261120: the day grade (on by default, s47.look.Photo86): full by day, 0 from before sunset to after sunrise
	FS47Photo86::Step(this, Daylight);
	// SARO-HERO-20261126: SARO's yard at dusk and at night (on by default, s47.look.SaroHero); the sky and the exposure are not touched
	FS47SaroHero::Step(this, Daylight, Eye);
	// SARO-BEACON-20261204 (s47.look.SaroBeacon): the red obstruction lamps over the array, a landmark from the highway; dark while a craft is over SARO
	S47SaroBeacon::Step(this, Daylight, Eye);
	// ATMOS-20261119: the heat shimmer of a hot afternoon (S47Atmos.h; the sky is left as it came in)
	S47Atmos::StepHeatHaze(this, Daylight);
	const auto Look = LookdevEnvironmentNow();
	// Only the active Roswell view loses native ground fill; the living sky keeps its own curves.
	const float FinaleLight = CurrentArea == TEXT("roswell") ? 1.f - FinaleGroundShade : 1.f;
	const float Caliche = float(S47CountyMap::TownLightWeight(this, S47Three::ToThree(Eye)));
	// Golden hour belongs to the low western sun, with no grading applied to the night.
	const float Golden = FMath::Clamp(Evening * 4.f, 0.f, 1.f) *
		(1.f - FMath::SmoothStep(.035f, .18f, float(SunDirection.Y)));
	UpdateCloudLight(SunDirection, Daylight);
	// M5 critic 3: the day's weather on the light (S47Weather::Live, Freeform only). Blowing sand dims the sun, browns it and softens its
	// shadows, the sky's fill taking more of the work and the sand's colour; a shower's cloud darkens the land before and under it.
	const S47Weather::FLive& Wx = S47Weather::Live();
	const float SandK = Wx.bOn ? FMath::Clamp(float(Wx.Dust) * 1.2f, 0.f, 1.f) : 0.f;
	const float ShowerK = Wx.bOn ? FMath::Max(FMath::Clamp(float(Wx.CloudBias - .06) / .18f, 0.f, 1.f), float(FMath::Clamp(Wx.Rain, 0.0, 1.0))) : 0.f;
	// (M5 sweep 2: the first values, a sun .6 as strong, read as no change at all on a picture; the sand now takes most of the sun and the
	// shadows go soft and pale, a shower's overcast nearly half the light)
	// (M5 sweep 3: under the shower's cloud the land still read as sunny: a quarter of the sun, its shadows nearly gone)
	const float WeatherSun = (1.f - .62f * SandK) * (1.f - .75f * ShowerK);
	if (DawnSun)
	{
		// SKY.md, rendering only (FS47Sky::Sun keeps its story values): the dusk concept keeps a last
		// grazing light on west-facing cliffs a few minutes past sunset, never from below the ground.
		const float El = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(float(SunDirection.Y), -1.f, 1.f)));
		const float GroundSun = Evening > 0.f && El < -0.33f ? FMath::Max(Sun, 0.22f * FMath::SmoothStep(-2.8f, -0.33f, El)) : Sun;
		FVector GroundDir = SunDirection;
		if (El < 0.6f) GroundDir = FVector(SunDirection.X, 0, SunDirection.Z).GetSafeNormal() * FMath::Cos(FMath::DegreesToRadians(0.6f)) + FVector(0, FMath::Sin(FMath::DegreesToRadians(0.6f)), 0);
		DawnSun->SetWorldRotation(S47Three::DirToUE(-GroundDir).Rotation());
		// Forward translucency/water/fog get the live sun, or the area's moon at night.
		// Leaving the zero-intensity sun at highest priority would suppress moonlit fog.
		DawnSun->SetForwardShadingPriority(GroundSun > 0.f ? Lights.Num() + 1 : 0);
		// The existing fixed exposure is intentionally retained. These are calibrated game
		// light values, not a physical 120,000 lux daylight rig; avoid overexposing the cabin.
		DawnSun->SetIntensity(GroundSun * FMath::Lerp(8.f, 14.f, FMath::Clamp(Evening, 0.f, 1.f)) * FinaleLight * Look.SunGain * WeatherSun);
		// softer shadows in the sand (a wider source, and lighter); set only when it changes enough to matter
		const float Soft = FMath::Max(SandK, .9f * ShowerK);
		const float Angle = FMath::RoundToFloat(FMath::Max(FMath::Lerp(.545f, 6.f, Soft), FS47SaroHero::DuskSoft()) * 20.f) / 20.f, Shade = FMath::RoundToFloat(FMath::Lerp(1.f, .5f, Soft) * 50.f) / 50.f;
		if (!FMath::IsNearlyEqual(DawnSun->LightSourceAngle, Angle, .01f)) DawnSun->SetLightSourceAngle(Angle);
		if (!FMath::IsNearlyEqual(DawnSun->ShadowAmount, Shade, .005f)) DawnSun->SetShadowAmount(Shade);
		DawnSun->SetLightColor(Evening > 0.f
			? FMath::Lerp(FLinearColor(1.f, 0.36f, 0.14f), FLinearColor(1.f, 0.76f, 0.52f), FMath::Clamp(Evening, 0.f, 1.f))
			: FLinearColor(1.f, 0.55f, 0.28f));
		// The old dawn-only orange sun should not tint a whole noon street orange.
		const float HighSun = Caliche * FMath::Clamp(float((SunDirection.Y - 0.08) / 0.45), 0.f, 1.f);
		DawnSun->SetLightColor(FMath::Lerp(DawnSun->GetLightColor(), FLinearColor(1.f, 0.94f, 0.83f), HighSun));
		DawnSun->SetLightColor(FMath::Lerp(DawnSun->GetLightColor(), FLinearColor(1.f, .58f, .24f), Golden * .8f));
		// the sun through the sand: brown-orange, the blue gone out of it
		if (SandK > 0.f) DawnSun->SetLightColor(FMath::Lerp(DawnSun->GetLightColor(), FLinearColor(1.f, .7f, .42f), SandK * .7f));
		// and through the shower's cloud: cool and grey, the evening's gold gone out of it
		if (ShowerK > 0.f) DawnSun->SetLightColor(FMath::Lerp(DawnSun->GetLightColor(), FLinearColor(.82f, .86f, .94f), ShowerK * .6f));
	}
	if (NightSky)
	{
		const float D = FMath::Clamp(Daylight, 0.f, 1.f);
		// The concept's blue hour still has broad sky illumination after the disk sets.
		// Compensate the fixed-exposure cubemap at twilight; noon and full night keep
		// their endpoint values and all story clocks retain their original curves.
		const float LocalSky = FMath::Lerp(.72f, 1.98f, D) + 3.5f * 4.f * D * (1.f - D);
		// SKY.md: the real-time capture now sees the cloud layer, whose dark bases replace bright open
		// sky. Keep the old calibrated ambient on the ground for the same clock; the cover still
		// shapes its direction and colour, and night (few clouds) stays as dark as before.
		static const float Boost = [] { float V = 2.4f; FParse::Value(FCommandLine::Get(), TEXT("S47SkyBoost="), V); return V; }();
		// This compensates visible native cloud bases. The cleared finale needs no
		// extra fill when its own banks replace that weather, regardless of capability.
		const float CloudFill = CloudsActive() ? 1.f + (Boost - 1.f) * FMath::Clamp(CloudCover / 0.55f, 0.f, 1.2f) * FMath::Clamp(Daylight * 4.f, 0.f, 1.f) * CloudFinaleWeatherWeight : 1.f;
		// Twilight: the sky lights what the glow does not reach, blue and soft (CvDuskSky; Caliche's own sky is lit already).
		const float DuskSky = 1.f + FMath::Max(0.f, CvDuskSky.GetValueOnGameThread()) * (CurrentArea == TEXT("roswell") ? 0.f : FMath::Clamp(Twilight, 0.f, 1.f)) * (1.f - .6f * Caliche);
		// MOON-20261108: the night sky's own fill follows the moon as the moonlight does (1 at a half moon), the day not at all.
		// (the sand: the sky's fill does more of the work as the sun dims; under a shower's cloud it is darker too)
		const float WeatherFill = FMath::Lerp(1.f, 1.25f, SandK * D) * (1.f - .45f * ShowerK);
		NightSky->SetIntensity(FMath::Lerp(NightSkyIntensity(Daylight) * FMath::Lerp(SkyMoon, 1.f, FMath::Clamp(Daylight, 0.f, 1.f)), LocalSky, Caliche) * CloudFill * FinaleLight * Look.SkyGain * FMath::Lerp(1.f, .78f, Golden) * DuskSky * WeatherFill);
		// A permanently blue tint doubles the blue in the captured dawn sky. Desaturate
		// only with the existing dawn curve, preserving the cold low-level night fill.
		const FLinearColor NightTint = FMath::Lerp(FLinearColor(0.42f, 0.57f, 1.f), FLinearColor(0.64f, 0.75f, 1.f), Caliche);
		const FLinearColor SkyTint = FMath::Lerp(NightTint, FLinearColor(0.93f, 0.95f, 1.f), FMath::Clamp(Daylight, 0.f, 1.f));
		NightSky->SetLightColor(FMath::Lerp(FMath::Lerp(FMath::Lerp(SkyTint, FLinearColor(.72f, .82f, .94f), Golden * .55f), FLinearColor(.86f, .68f, .48f), SandK * D * .6f),
			S47Atmos::RoseColor(), S47Atmos::RoseNow() * S47Atmos::RoseSkyShare())); // ATMOS2: the rose afterglow lights the land from the sky
	}
}

float AS47Web::RefreshFog()
{
	UpdateNativeFog();
	return LightingFog ? LightingFog->FogDensity : -1.f;
}

void AS47Web::UpdateNativeFog()
{
	if (!LightingFog) return;
	const auto Look = LookdevEnvironmentNow();
	// High's existing fog alone receives a bounded screen-space multiple-scattering
	// approximation near the two authored locations. Low and Off never enable it.
	const bool bDiagnostic = FParse::Param(FCommandLine::Get(), TEXT("S47FogScattering"));
	const bool bAuthored = bLookdevEnvironment && LookdevEnvironmentWeight() > 0 && Look.Fsss > .001f && Graphics.Fog == 2;
	// FOG-MORE-20261204: with s47.fog.ScatterWide the dusk gate has hysteresis (on under .62, off over .68), so a sky that hovers at
	// the edge does not switch it each frame; 0: the old .65 edge
	static bool bFsssDusk = false;
	const bool bWideOn = CvScatterWide.GetValueOnGameThread() != 0;
	if (SkyDawn < .62f) bFsssDusk = true; else if (SkyDawn > .68f) bFsssDusk = false;
	const bool bDuskGate = bWideOn ? bFsssDusk : SkyDawn < .65f;
	const bool bSaroScattering = (bDiagnostic || bAuthored) &&
		Graphics.Fog > 0 && CurrentArea == TEXT("saro") && bDuskGate;
	// FOG-MORE-20261204 (s47.fog.ScatterWide): the same dusk and night gate everywhere but the finale's sky, Fog Standard or High; a
	// small amount on Standard, more on High. SARO's authored value (or the diagnostic's) stays where it applies.
	const bool bWide = bWideOn && Graphics.Fog > 0 && CurrentArea != TEXT("roswell") && bDuskGate;
	const bool bScattering = bSaroScattering || bWide;
	const float WideAmount = FMath::Clamp(Graphics.Fog >= 2 ? CvScatterWideHigh.GetValueOnGameThread() : CvScatterWideStd.GetValueOnGameThread(), 0.f, .2f);
	const float ScatteringAmount = bSaroScattering ? (bDiagnostic ? .07f : Look.Fsss) : bWide ? WideAmount : Look.Fsss;
	if (!bWideOn)
	{
		// as before: set at once
		if (LightingFog->bEnableFSSS != bScattering || !FMath::IsNearlyEqual(LightingFog->FSSSSceneColorScatteringAmountScale, ScatteringAmount, .0001f))
		{
			LightingFog->bEnableFSSS = bScattering;
			LightingFog->FSSSSceneColorScatteringAmountScale = ScatteringAmount;
			LightingFog->MarkRenderStateDirty();
		}
	}
	else
	{
		// FOG-MORE-20261204: the amount ramps (about .025 a second: on or off in some 2-3 s, no pop); the pass is on while any is left.
		// The engine has no setter for the FSSS fields, so a change needs the fog's render state rebuilt: at a flip at once, otherwise
		// at most four times a second (and once more when the ramp arrives).
		static float FsssNow = 0.f; static double FsssLast = -1, FsssDirtyAt = -100;
		const double T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		const double Dt = FsssLast < 0 || T < FsssLast ? 10.0 : FMath::Min(T - FsssLast, 1.0);
		FsssLast = T;
		const float Target = bScattering ? ScatteringAmount : 0.f;
		FsssNow = FMath::FInterpConstantTo(FsssNow, Target, float(Dt), .025f);
		const bool bEnable = bScattering || FsssNow > .0005f;
		if (LightingFog->bEnableFSSS != bEnable)
		{
			LightingFog->bEnableFSSS = bEnable;
			LightingFog->FSSSSceneColorScatteringAmountScale = FsssNow;
			LightingFog->MarkRenderStateDirty();
			FsssDirtyAt = T;
		}
		else if (bEnable && !FMath::IsNearlyEqual(LightingFog->FSSSSceneColorScatteringAmountScale, FsssNow, .0001f)
			&& (T - FsssDirtyAt >= .25 || T < FsssDirtyAt || FMath::IsNearlyEqual(FsssNow, Target, .0001f)))
		{
			LightingFog->FSSSSceneColorScatteringAmountScale = FsssNow;
			LightingFog->MarkRenderStateDirty();
			FsssDirtyAt = T;
		}
	}
	{
		// one line per area (and when it turns on or off): what is drawn, so the owner can read its cost with stat GPU / ProfileGPU
		// (the passes "Fog::RenderSeparateCompositionTextures", "FSSS::GenerateMipChain", "Fog::UpsampleFogSeparateCompositionTexture")
		static FString FsssSaidArea; static int32 FsssSaidOn = -1;
		if (FsssSaidArea != CurrentArea || FsssSaidOn != int32(bScattering))
		{
			FsssSaidArea = CurrentArea; FsssSaidOn = int32(bScattering);
			static IConsoleVariable* FsssCv = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Fog.ScreenSpaceScattering"));
			UE_LOG(LogTemp, Display, TEXT("S47: fog FSSS area=%s on=%d source=%s amount=%.3f power=%.2f spread=%.2f blur=%.2f fogTier=%d daylight=%.2f r.Fog.ScreenSpaceScattering=%d (s47.fog.ScatterWide %d)"),
				*CurrentArea, bScattering ? 1 : 0, bSaroScattering ? (bDiagnostic ? TEXT("diagnostic") : TEXT("saro-authored")) : bWide ? TEXT("wide") : TEXT("off"),
				bScattering ? ScatteringAmount : 0.f, LightingFog->FSSSSceneColorScatteringAmountPower, LightingFog->FSSSSpreadScale, LightingFog->FSSSBlurControl,
				Graphics.Fog, SkyDawn, FsssCv ? FsssCv->GetInt() : -1, CvScatterWide.GetValueOnGameThread());
		}
	}
	// The massive light (S47OutsideLight.h) holds these while it lasts.
	LightingFog->SetVolumetricFogScatteringDistribution(GS47FloodFogPhase >= 0.f ? GS47FloodFogPhase : S47Atmos::NightHazePhase(Look.Scattering));
	LightingFog->SetVolumetricFogAlbedo(Look.FogAlbedo.ToFColor(false));
	// FogExp2 is not a physical extinction coefficient. Match its thin night air near eye level,
	// with a long view distance; local lamps and beams now scatter through the actual volume.
	const float Caliche = float(S47CountyMap::TownLightWeight(this, S47Three::ToThree(Eye)));
	// a developer event's fog (S47DevEvents.h) holds over the night's own until it is set back
	// WEATHER-20261108: the day's sand, haze or shower where the player is (S47Weather::Live, Freeform only), over the night's own
	const S47Weather::FLive& Weather = S47Weather::Live();
	const float WeatherFog = Weather.bOn ? float(Weather.FogAdd) : 0.f;
	// (PHOTO86: the day's own far haze thinner with the day grade, never thicker: Haze() is 1 at night and with the grade off)
	LightingFog->SetFogDensity(GS47DevFogDensity >= 0.f ? GS47DevFogDensity : FMath::Clamp((FogDensity * 2.f + Caliche * .0012f) * Look.FogDensityGain, 0.0003f, 0.012f) * FS47Photo86::Haze() + WeatherFog);
	// SKY.md: aerial perspective of the concept. Through late afternoon and dusk the far mesas go
	// dusty blue-violet, with a warm glow in the haze toward the low (or just set) sun.
	const float D = FMath::Clamp(SkyDawn, 0.f, 1.f);
	const float Dusk = FMath::Clamp(SkyEvening * 3.f, 0.f, 1.f) * FMath::Clamp(D * 3.f, 0.f, 1.f);
	// The broad sky remains cool; amber is concentrated in the forward solar haze.
	const float Amber = 4.f * FMath::Clamp(SkyEvening, 0.f, 1.f) * (1.f - FMath::Clamp(SkyEvening, 0.f, 1.f));
	const FLinearColor Blue = FLinearColor(.16f, .19f, .30f) * FMath::Lerp(.25f, 1.f, D);
	LightingFog->SetFogInscatteringColor(FMath::Lerp(FogColor, Blue, Dusk * FMath::Lerp(.75f, .36f, Amber)) * FMath::Lerp(.12f, .32f, Caliche));
	// The weather's own colour: tan sand by day (a dark brown by night), the haze pale (FS47WeatherLive::Shown).
	if (Weather.bOn && Weather.TintK > 0.f && GS47DevFogDensity < 0.f)
		LightingFog->SetFogInscatteringColor(FMath::Lerp(LightingFog->FogInscatteringLuminance, Weather.Tint * .55f, float(Weather.TintK)));
	// A developer fog is a grey night mist, lit enough to be seen (the night's own inscatter is near black).
	if (GS47DevFogDensity >= 0.f) LightingFog->SetFogInscatteringColor(FLinearColor(.045f, .05f, .06f));
	// M5 critic 3: blowing sand by day glows brown toward the sun as well, broad (the inscatter was the dusk's alone)
	const float SandGlow = Weather.bOn && GS47DevFogDensity < 0.f ? FMath::Clamp(float(Weather.Dust) * 1.2f, 0.f, 1.f) * D * FMath::Clamp(SkySun, 0.f, 1.f) : 0.f;
	LightingFog->SetDirectionalInscatteringExponent(FMath::Lerp(FMath::Lerp(6.f, 3.f, Amber), 2.f, SandGlow));
	LightingFog->SetDirectionalInscatteringStartDistance(FMath::Lerp(3000.f, 800.f, SandGlow));
	LightingFog->SetDirectionalInscatteringColor(FMath::Lerp(FMath::Lerp(FLinearColor(.55f, .26f, .10f), FLinearColor(1.f, .43f, .12f), Amber) * (Dusk * FMath::Max(SkyGlow, FMath::Clamp(SkySun, 0.f, 1.f)) * (FMath::Lerp(.15f, .45f, Caliche) + .35f * Amber)),
		Weather.Tint * .8f, SandGlow * .8f));
	LightingFog->SetStartDistance(7000.f * Caliche);
	// ATMOS-20261119: the night's ground haze on the second layer (S47Atmos.h): none in the finale's sky, under a developer's fog or
	// the massive light's, nor with Fog Off; with it on, the volumetric fog reaches a little further so the moonlit haze is lit
	S47Atmos::ApplyNightHaze(LightingFog, SkyDawn, Eye, Graphics.Fog, CurrentArea != TEXT("roswell") && GS47DevFogDensity < 0.f && GS47FloodFogDistance <= 0.f);
	S47Atmos::StepBeams(GetWorld(), Eye); // ATMOS2: only the beams scatter in it
	// NIGHTHAZE3: the local fog pockets at the lamps (the same gate as the haze; the global fog is not touched)
	S47Atmos::StepPockets(GetWorld(), SkyDawn, Eye, Graphics.Fog, CurrentArea != TEXT("roswell") && GS47DevFogDensity < 0.f && GS47FloodFogDistance <= 0.f);
	// FOG-MORE-20261204 (s47.fog.GroundNight): the night's low ground fog round the player and in the hollows near by (local fog volumes; the global fog untouched)
	S47Atmos::StepGroundNight(GetWorld(), SkyDawn, Eye, Graphics.Fog,
		CurrentArea != TEXT("roswell") && GS47DevFogDensity < 0.f && GS47FloodFogDistance <= 0.f, CurrentArea);
	S47Atmos::StepStart();
	// LAMP-LIFT-20261125: the practical lamps near the eye scatter in the night air and get their halos (the global fog untouched; s47.look.LampLift 0: as before)
	S47LampLift::Step(GetWorld(), SkyDawn, Eye, Graphics.Fog, CurrentArea != TEXT("roswell"), Graphics.Effects);
	// FX-LIFT-SKY-20261125 (S47FxLift::AskFogReach): a lifted light near the eye (a craft's cone, a near sky light, the big night's foot)
	// has the volumetric fog reach out to it while it is up, at most 320 m; never over the massive light's own reach, never with Fog Off
	const float VolDist = GS47FloodFogDistance > 0.f ? GS47FloodFogDistance : FMath::Max(S47Atmos::NightHazeVolumetricDistance(FMath::Lerp(14000.f, FMath::Max(140.f, CvCalicheVolReach.GetValueOnGameThread()) * 100.f, Caliche)), S47FxLift::FogReachCm());
	LightingFog->SetVolumetricFogDistance(VolDist);
}

void AS47Web::SyncFloodLights()
{
	const FVector Camera = S47Three::ToThree(Eye);
	const float PoolNightK = S47NightLights::PoolNight(SkyDawn, S47NightLights::PoolsOn()); // LIGHT-ROOMS-20261203 (0: as before)
	TArray<FVector> Occupied;
	for (FPoolLight& P : PoolLights)
	{
		UPointLightComponent* L = P.Light.Get();
		if (!L) continue;
		const FFloodSet& F = FloodSets[P.Set];
		const FLinearColor V = F.Pos[P.Slot], C = F.Col[P.Slot];
		const float DayMask = ExteriorDaylightMask(P.Set, P.Slot);
		const bool bArray = F.Key == TEXT("site") && P.Slot < UE_ARRAY_COUNT(ArrayDishes) && DishCount() > ArrayDishes[P.Slot];
		FVector Pos(V.R, V.G, V.B);
		if (bArray && Pos.Y > -900) Pos.Y = 6.5;
		// ARRAY-LAMPS: with a cobra head on the flood's post (S47StreetLamps) the source is in its bowl, thrown down and out over the
		// antenna's apron and pedestal, and the bowl and halo carry the flood's feed at any distance (the light on the ground only near)
		FVector Spot, Aim;
		const bool bHead = bArray && Pos.Y > -900 && S47StreetLamps::FieldHead(this, Pos.X, Pos.Z, Spot, Aim);
		if (bHead) Pos = Spot;
		const float Dist = FVector::Distance(Pos, Camera);
		bool bArea = PoolRoots[P.Set].IsEmpty();
		for (const int32 Root : PoolRoots[P.Set]) if (Nodes.IsValidIndex(Root) && Nodes[Root].bVis) bArea = true;
		const bool bFed = DayMask > .0001f && bArea && V.A > 0.001f && F.Scale > 0 && Pos.Y > -900 && !SuppressedPools.Contains(PoolId(P.Set, P.Slot));
		bool bOn = bFed && Dist < 180;
		// Shared pools are copies for materials in the adjacent area, never extra fixtures.
		for (const FVector& O : Occupied) if (Pos.Equals(O, 0.12)) { bOn = false; break; }
		if (bOn) Occupied.Add(Pos);
		L->SetVisibility(bOn);
		const auto ShineHead = [&]
		{
			if (!bHead) return;
			const float ColorGain = FMath::Max(1.f, FMath::Max3(C.R, C.G, C.B));
			const float Feed = bFed ? DayMask * (V.A / ArrayWidths[P.Slot]) * (F.Scale / 0.07f) : 0.f;
			S47StreetLamps::ShineField(this, Pos.X, Pos.Z, (C / ColorGain) * (6.f * Feed), Cast<USpotLightComponent>(L), Feed); // (LAMPS-ALL2: its feed for the bowl and cone)
		};
		if (!bOn) { ShineHead(); continue; }
		P.Reach = FMath::Max(P.Reach, V.A);
		L->SetWorldLocation(S47Three::ToUE(Pos));
		if (bArray) L->SetWorldRotation(S47Three::DirToUE((bHead ? Aim : ArrayBowlTarget(*this, P.Slot)) - Pos).Rotation());
		if (USpotLightComponent* S = bArray ? Cast<USpotLightComponent>(L) : nullptr)
		{
			S->SetInnerConeAngle(bHead ? S47StreetLamps::FieldCone * 0.4f : ArrayCones[P.Slot] * 0.68f);
			S->SetOuterConeAngle(bHead ? S47StreetLamps::FieldCone : ArrayCones[P.Slot]);
		}
		const float ColorGain = FMath::Max(1.f, FMath::Max3(C.R, C.G, C.B));
		L->SetLightColor(C / ColorGain);
		const bool bInside = F.Key == TEXT("annex") || F.Key == TEXT("lab") || F.Key == TEXT("hut") || F.Key == TEXT("cab") || F.Key == TEXT("motel");
		const float Gain = F.Key == TEXT("cab") ? 0.3f : bInside ? 12.f : F.Key == TEXT("diner") ? 18.f : 50.f;
		// Keep the exact story dimming and red pulse state, but calibrate the real field floods
		// for their 12-25 m throw onto the reflector backs rather than a pool beneath the post.
		// (ARRAY-LAMPS: a head over the apron throws a few metres, not 24 m onto S-03's back: at most a highway head's 480 cd and some)
		const float Candela = bHead ? FMath::Min(ArrayCandelas[P.Slot], 600.f) : ArrayCandelas[P.Slot];
		L->SetIntensity(DayMask * (bArray ? Candela * (V.A / ArrayWidths[P.Slot]) * (F.Scale / 0.07f) * ColorGain : V.A * F.Scale * Gain * ColorGain));
		// LIGHT-ROOMS-20261203 (s47.look.NightPools): indoors at night the pools reach 70 % as far (7 m to 4.9 m): dark corners
		const float Limit = F.Key == TEXT("cab") ? 2.f : F.Key == TEXT("hut") ? 5.f : bInside ? 7.f * (F.Key == TEXT("lab") ? 1.f : S47NightLights::PoolReach(PoolNightK)) : F.Key == TEXT("diner") ? 8.f : 70.f;
		L->SetAttenuationRadius((bArray ? ArrayRadii[P.Slot] : FMath::Min(Limit, P.Reach * 1.6f + 8.f)) * 100.f);
		// A light that reaches the eye retains its occlusion, including walls behind the camera.
		const float Reach = L->AttenuationRadius * 0.01f;
		// (a head keeps the exterior lamps' shadow reach, critics round 8: drawn within 110 m, dropped past 130 m)
		L->SetCastShadows(Graphics.Shadows > 0 && (LightingQuality > 0 || Dist < Reach + 5.f) && (!bHead || (L->CastShadows ? Dist < 130.f : Dist < 110.f)));
		ShineHead();
	}
}

void AS47Web::UpdateNativeLighting()
{
	// The clock can keep an identical fog colour for hours. Position-dependent aerial
	// perspective must still follow a drive into/out of Caliche during that interval.
	UpdateNativeFog();
	SyncFloodLights();
	UpdateNightLights(); // LIGHT-ROOMS-20261203 (S47NightLights.h): the line under shut doors, the yard lamps dying toward the player
	UpdateFixtureLighting();
	UpdateScreenLighting();
	UpdateArrayLighting();
	UpdateExteriorLighting();
	S47ExteriorFixtures::UpdateLegacyLenses(this);
	UpdateLabLighting();
	const auto Look = LookdevEnvironmentNow();
	if (LightingPost)
	{
		const float Day = FMath::Clamp(SkyDawn, 0.f, 1.f);
		// User brightness still controls ToneK + BrightnessEV independently; retain the exact user EV
		// and add only the authored scene correction instead of writing over either.
		RefreshExposure();
		LightingPost->Settings.BloomThreshold = FMath::Lerp(1.14f, 1.26f, Day);
		LightingPost->Settings.BloomIntensity = FMath::Lerp(0.34f, 0.22f, Day);
	}
	for (FExteriorLight& P : ExteriorLights) if (ULightComponent* L = P.Light.Get())
	{
		// (FOG-TUNE2: SARO's lift eased back to the base as the ground fog comes in, S47Atmos::GroundLampTame)
		const float Base = S47Atmos::LampScatterFor(L, Look.ExteriorScattering);
		L->SetVolumetricScatteringIntensity(S47Atmos::GroundLampTame(FS47SaroLight::Haze(L, Base), Base));
	} // ATMOS: 0 with the night haze on, or a chosen beam (SARO-DOOR-20261203: SARO's packs and canopy keep a night-air glow)
	// Lumen's direct-light surface-cache pass applies each light's IndirectLightingScale.
	// PostProcess.IndirectLightingIntensity only scales precomputed GI in this UE version.
	// Lower bounce at night without dimming the actual lamp, screen or flashlight pools;
	// return to the existing daylight response along the world's dawn curve.
	const float Indirect = FMath::Lerp(0.52f, 1.f, FMath::Clamp(SkyDawn, 0.f, 1.f)) * Look.IndirectGain;
	auto Bounce = [Indirect](ULightComponent* Light) { if (Light) Light->SetIndirectLightingIntensity(Indirect); };
	// LIGHT-ROOMS-20261203 (s47.look.NightPools): at night the room lights bounce about half as much (0.52 to 0.25), so a room is lit in
	// pools under its fittings and not from corner to corner; desk lamps and screens bounce as before (the desk and its papers stay read)
	const float PoolIndirect = Indirect * S47NightLights::PoolBounce(S47NightLights::PoolNight(SkyDawn, S47NightLights::PoolsOn()));
	for (FPoolLight& P : PoolLights)
	{
		// (not the lab's: s47.eastwing.LabMood owns the lab's look)
		const FString* Key = FloodSets.IsValidIndex(P.Set) ? &FloodSets[P.Set].Key : nullptr;
		const bool bInside = Key && (*Key == TEXT("annex") || *Key == TEXT("hut") || *Key == TEXT("cab") || *Key == TEXT("motel"));
		if (ULightComponent* L = P.Light.Get()) L->SetIndirectLightingIntensity(bInside ? PoolIndirect : Indirect);
	}
	for (FFixtureLight& P : FixtureLights) if (ULightComponent* L = P.Light.Get()) L->SetIndirectLightingIntensity(P.bCeiling ? PoolIndirect : Indirect);
	for (FScreenLight& P : ScreenLights) Bounce(P.Light.Get());
	for (FArrayLight& P : ArrayLights) if (ULightComponent* L = P.Light.Get()) L->SetIndirectLightingIntensity(Indirect * FS47SaroLight::FieldBounce()); // (SARO-LIGHT-20261203: 1 with the switch 0)
	for (FExteriorLight& P : ExteriorLights) if (USpotLightComponent* L = P.Light.Get()) L->SetIndirectLightingIntensity(Indirect * FS47SaroHero::Bounce(L) * FS47SaroLight::Bounce(L)); // (SARO-HERO: SARO's lamps bounce more; SARO-LIGHT a little more again)
	for (FLabLight& P : LabLights) Bounce(P.Light.Get());
	if (NightSky) NightSky->SetIndirectLightingIntensity(Indirect);
	Bounce(DawnSun);
	// PHOTO86-20261120: by day more of the sun's and the sky's light bounces, and a little sky light reaches into the rooms (the
	// photographs' interiors are lit by their doors and windows; the game's were near black beside them). Both follow the day grade's
	// amount, so from before sunset to after sunrise they are exactly as before (s47.look.Photo86.Bounce / .Leak).
	{
		const float Gain = Indirect * FS47Photo86::Bounce();
		if (Gain != Indirect)
		{
			if (DawnSun) DawnSun->SetIndirectLightingIntensity(Gain);
			if (NightSky) NightSky->SetIndirectLightingIntensity(Gain);
		}
		const float Leak = FS47Photo86::Leak();
		if (LightingPost && LightingPost->Settings.LumenSkylightLeaking != Leak)
		{
			LightingPost->Settings.bOverride_LumenSkylightLeaking = true;
			LightingPost->Settings.LumenSkylightLeaking = Leak;
		}
	}
	const float FinaleLight = CurrentArea == TEXT("roswell") ? 1.f - FinaleGroundShade : 1.f;
	// Dusk and dawn with the sun down. At 18:37 the ground read sRGB 0 to 3 under a sky of 65: the sun's ground light is gone with its 0.6 degrees of
	// grazing, the sky light's capture gives next to nothing under the real-time clouds, and the moon's 0.055 falls in the tone curve's toe. The fill goes
	// through the moon's own lights, since they cast shadows already, stay out of the rooms and do not light the clouds. Blue and soft while it lasts.
	// The sky's curves are not touched, and it is exactly nothing from 19:30 (FS47Sky::TwilightAt). -S47TwilightFill= retunes it, 0 is as before.
	// (8 November: the fill is now the glow of the low sky over the set sun, warm and from there, and no longer the moon's cold blue from the moon's
	// side; see CvDuskFill. -S47TwilightFill= still sets its strength.)
	static const float TwilightGainLine = [] { float V = -1.f; FParse::Value(FCommandLine::Get(), TEXT("S47TwilightFill="), V); return V; }();
	const float TwilightGain = TwilightGainLine >= 0.f ? TwilightGainLine : FMath::Max(0.f, CvDuskFill.GetValueOnGameThread());
	const float Twilight = CurrentArea == TEXT("roswell") ? 0.f : FMath::Clamp(SkyTwilight, 0.f, 1.f);
	int32 MoonsUp = 0;   // (the road's and the diner's stand together: the fill must not count twice there)
	for (const FLightRef& R : Lights) if (const UDirectionalLightComponent* Moon = Cast<UDirectionalLightComponent>(R.L.Get())) MoonsUp += R.Base > 0 && Moon->IsVisible();
	const float TownWeight = float(S47CountyMap::TownLightWeight(this, S47Three::ToThree(Eye)));
	const float TwilightEach = Twilight * TwilightGain * FMath::Lerp(1.f, .4f, TownWeight) / float(FMath::Max(MoonsUp, 1));
	// County E: the dark desert falls below the tone curve after twilight. Reuse the
	// shadowed outdoor moons and FS47Sky's phase/threat floor. Never brighten the
	// dome, change the exposure, or double the extra fill at an area crossing.
	const float DesertNight = MoonsUp && S47CountyMap::IsCountyE(GetWorld()) && FS47Sky::InvasionLift <= 1.
		? (1.f - TownWeight) * (1.f - FMath::SmoothStep(0.f, .12f, FMath::Max(Twilight, SkyDawn))) / MoonsUp
		: 0.f;
	const float LandFill = DesertNight * .19f * SkyMoon * NightBase() * MoonFloor() * Look.MoonGain;
	// Where the glow comes from: over the set sun (azimuth 281 at dusk, 79 at dawn), CvDuskEl degrees up. In UE terms, the way its light travels.
	const FQuat GlowRot = S47Three::DirToUE(-S47SkyDir(bTwilightWest ? 281 : 79, FMath::Clamp(CvDuskEl.GetValueOnGameThread(), 2.f, 70.f))).Rotation().Quaternion();
	const FLinearColor MoonBlue(0.40f, 0.55f, 1.f);
	const FLinearColor DuskGlow = FMath::Lerp(MoonBlue, DuskGlowColor(TwilightDepth), FMath::Clamp(CvDuskWarm.GetValueOnGameThread(), 0.f, 1.f));
	for (FLightRef& R : Lights) if (UDirectionalLightComponent* Moon = Cast<UDirectionalLightComponent>(R.L.Get()))
	{
		// Keep each area's original moon direction; the sun is driven by the living sky above.
		// MOON-20261108: the moon's phase and height (SkyMoon, 1 at a half moon: the night as approved).
		const float LocalMoon = SkyMoon * FMath::Lerp(0.055f * NightBase() * MoonFloor(), 0.24f, TownWeight);
		// Lightning keeps its authored brightness; only the moon baseline receives the gain.
		const float MoonOwn = LocalMoon * (1.f - SkyDawn) * Look.MoonGain + SkyFlash * 0.8f;
		Moon->SetIntensity(R.Base > 0 ? (MoonOwn + TwilightEach + LandFill) * FinaleLight : 0.f);
		// The air and the volumetric fog see what they saw: the fill is for the land, and the sky stays as it was.
		Moon->SetVolumetricScatteringIntensity(S47Atmos::MoonScatter(TwilightEach + LandFill > 0.f ? MoonOwn / (MoonOwn + TwilightEach + LandFill) : 1.f)); // (ATMOS: times s47.nighthaze.MoonScatter with the haze on)
		// The glow's share of the light: its colour by that share, and its direction once it is most of it. The turn back to the moon's own is
		// made while the glow fades out, and it is the moon's own again, exactly, from 19:30. Turned only when it moves, which keeps the shadow cache.
		const float Share = TwilightEach > 0.f ? TwilightEach / FMath::Max(MoonOwn + TwilightEach, 1e-6f) : 0.f;
		const FLinearColor Own = MoonBlue;
		Moon->SetLightColor(Share > 0.f ? Own * (1.f - Share) + DuskGlow * Share : Own);
		const FQuat Want = Share > 0.f ? FQuat::Slerp(R.Rest, GlowRot, FMath::SmoothStep(.3f, .85f, Share)) : R.Rest;
		if (Moon->GetComponentQuat().AngularDistance(Want) > FMath::DegreesToRadians(.05f) || (Share <= 0.f && !Moon->GetComponentQuat().Equals(R.Rest, 1e-6f)))
			Moon->SetWorldRotation(Want);
		Bounce(Moon);
		// (SARO-HERO round 8: at SARO at dusk at least the hero look's soft angle)
		// (rounded as the sun's, and set only when it changes: the shadow cache is kept through the fade)
		{
			const float MoonAngle = FMath::RoundToFloat(FMath::Max(FMath::Lerp(0.52f, FMath::Max(.52f, CvDuskSoft.GetValueOnGameThread()), Twilight), FS47SaroHero::DuskSoft()) * 20.f) / 20.f;
			if (!FMath::IsNearlyEqual(Moon->LightSourceAngle, MoonAngle, .01f)) Moon->SetLightSourceAngle(MoonAngle);
		}
		Moon->SetLightSourceSoftAngle(0.08f);
		// A sky, not a lamp: no bright sheen down the ground toward the glow.
		Moon->SetSpecularScale(FMath::Lerp(1.f, .3f, Share));
	}
	// The blue of the rest of the sky: what is turned from the glow, the houses' shaded walls and the shadows of the bushes, gets a deep,
	// soft blue from high over the other side. Shadowed, so it stays out of the rooms as the moons do; there only while the twilight lasts.
	{
		const float BlueEach = Twilight * FMath::Max(0.f, CvDuskBlue.GetValueOnGameThread()) * FMath::Lerp(1.f, .4f, float(S47CountyMap::TownLightWeight(this, S47Three::ToThree(Eye))));
		const bool bBlue = BlueEach > .002f && MoonsUp > 0;
		UDirectionalLightComponent* B = DuskBlue.Get();
		if (bBlue && !B)
		{
			B = NewObject<UDirectionalLightComponent>(this, TEXT("S47DuskBlue"));
			B->SetupAttachment(GetRootComponent());
			B->SetMobility(EComponentMobility::Movable);
			B->SetCastShadows(true);
			B->SetAtmosphereSunLight(false);
			B->SetForwardShadingPriority(-1);
			B->SetVolumetricScatteringIntensity(0.f);
			B->SetSpecularScale(.25f);
			B->SetLightSourceSoftAngle(0.f);
			B->RegisterComponent();
			DuskBlue = B;
		}
		if (B)
		{
			if (B->IsVisible() != bBlue) B->SetVisibility(bBlue);
			if (bBlue)
			{
				const FQuat Want = S47Three::DirToUE(-S47SkyDir(bTwilightWest ? 101 : 259, FMath::Clamp(CvDuskBlueEl.GetValueOnGameThread(), 5.f, 85.f))).Rotation().Quaternion();
				if (B->GetComponentQuat().AngularDistance(Want) > FMath::DegreesToRadians(.05f)) B->SetWorldRotation(Want);
				B->SetIntensity(BlueEach * FinaleLight);
				B->SetLightColor(FLinearColor(.40f, .50f, 1.f));
				B->SetLightSourceAngle(FMath::Max(1.f, CvDuskSoft.GetValueOnGameThread() * 2.5f));
				Bounce(B);
			}
		}
	}
	// SARO-LIGHT-20261203: every light it changed but did not touch this frame (the switch 0, SARO left) given back exactly
	FS47SaroLight::Sweep();
	// Keep nearby C6 geometry inside the existing 15km exclusion. Recapture remains throttled below.
	UpdateFinaleSkyCapture();
	const float CalicheSky = float(S47CountyMap::TownLightWeight(this, S47Three::ToThree(Eye)));
	const bool bCalicheBoundary = (CalicheSky == 0.f && CapturedCaliche > 0.f) || (CalicheSky == 1.f && CapturedCaliche < 1.f);
	if (NightSky && !NightSky->bRealTimeCapture && LightingRunTime > 2 && LightingRunTime - SkyCaptureTime > 2 && (!bSkyCaptured || FMath::Abs(CapturedDawn - SkyDawn) > 0.08f || FMath::Abs(CapturedCaliche - CalicheSky) > 0.08f || bCalicheBoundary))
	{
		NightSky->RecaptureSky(); bSkyCaptured = true; CapturedDawn = SkyDawn; CapturedCaliche = CalicheSky; SkyCaptureTime = LightingRunTime;
		if (FParse::Param(FCommandLine::Get(), TEXT("S47LightLog"))) UE_LOG(LogTemp, Display, TEXT("S47: sky capture daylight=%.4f caliche=%.4f"), SkyDawn, CalicheSky);
	}
}

void AS47Web::SampleLightingPerformance(float Dt)
{
	LightingRunTime += Dt;
	ReviewLighting();
	FString AtmosphereDirectory;
	if (AtmosphereReviewShot < 2 && LightingRunTime > 8 + AtmosphereReviewShot * 2 &&
		FParse::Param(FCommandLine::Get(), TEXT("S47SmokeTest")) &&
		FParse::Value(FCommandLine::Get(), TEXT("S47AtmosphereReview="), AtmosphereDirectory))
	{
		IFileManager::Get().MakeDirectory(*AtmosphereDirectory, true);
		FScreenshotRequest::RequestScreenshot(FPaths::Combine(AtmosphereDirectory,
			FString::Printf(TEXT("wind-%d.png"), ++AtmosphereReviewShot)), false, false);
	}
	if (!bLightingProfiled && LightingRunTime > 7 && FParse::Param(FCommandLine::Get(), TEXT("S47GpuProfile")))
	{
		bLightingProfiled = true;
		if (GEngine) GEngine->Exec(GetWorld(), TEXT("ProfileGPU"));
	}
	if (!FParse::Param(FCommandLine::Get(), TEXT("S47LightPerf")) || LightingRunTime < 5) return;
	PerfFrames.Add(Dt * 1000.f);
	PerfGame.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
	PerfDraw.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
	PerfGpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
	if (LightingRunTime - LightingLogTime < 1) return;
	LightingLogTime = LightingRunTime;
	if (FParse::Param(FCommandLine::Get(), TEXT("S47AtmosphereLog")))
	{
		float WindTime = 0, WindAmp = 0;
		UMaterialParameterCollectionInstance* Collection = Env ? GetWorld()->GetParameterCollectionInstance(Env) : nullptr;
		const bool bWind = Collection && Collection->GetScalarParameterValue(TEXT("WindTime"), WindTime) &&
			Collection->GetScalarParameterValue(TEXT("WindAmp"), WindAmp);
		UE_LOG(LogTemp, Display, TEXT("S47: atmosphere MPCwind=%d time=%.3f amplitude_m=%.5f driver_m=%.5f FSSS=%d area=%s"),
			bWind, WindTime, WindAmp, S47Wind::Wind().Strength, LightingFog && LightingFog->bEnableFSSS, *CurrentArea);
	}
	auto Mean = [](const TArray<float>& V) { double Sum = 0; for (float X : V) Sum += X; return Sum / V.Num(); };
	TArray<float> Ordered = PerfFrames; Ordered.Sort();
	UE_LOG(LogTemp, Display, TEXT("S47: lightperf t=%.2f n=%d frame=%.3f p95=%.3f game=%.3f draw=%.3f gpu=%.3f ms quality=%d"), LightingRunTime, PerfFrames.Num(), Mean(PerfFrames), Ordered[FMath::Min(Ordered.Num() - 1, int32(Ordered.Num() * 0.95))], Mean(PerfGame), Mean(PerfDraw), Mean(PerfGpu), LightingQuality);
}
