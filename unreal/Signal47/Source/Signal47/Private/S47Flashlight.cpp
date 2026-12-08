// core/Flashlight.ts
#include "S47Flashlight.h"
#include "S47Body.h"
#include "S47Atmos.h"

#include "CollisionQueryParams.h"
#include "Components/SpotLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/TextureLightProfile.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/Actor.h"
#include "S47Three.h"
#include "S47HeldView.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TextureResource.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Flashlight, Log, All);

namespace
{
	// core/cookies.ts: the cone (the spot light's angle) and how much the light is raised with its cookie
	const double FLASH_ANGLE = 0.4, FLASH_GAIN = 1.6;
	// A reflector torch: 420 cd gives about 26 lux at four metres before surface response.
	constexpr double PEAK_CANDELAS = 420;
	constexpr double NEAR_METRES = 3.5, MIN_NEAR_GAIN = .0025;

	// The beam (critic 8 November: a hard half disc cut flat at the top). The flat top was the end of its reach, 30 m, where a beam held level
	// still met the ground; and the edge was hard because the whole cone was lit alike. Now a reflector torch's own profile: a bright core
	// that falls off gradually, a faint ring from the reflector, a dim wide spill and a little unevenness round it, with a reach long enough
	// for the ground far out to fade by distance alone. The peak is the axis's; 420 cd lit the whole old cone, so the core is set higher.
	TAutoConsoleVariable<float> CvLampHours(TEXT("s47.gear.LampHours"), 9.5f,
		TEXT("CRIT-D254: a full flashlight cell lasts this many game hours lit (9.5: from dusk at 19:00 to about 04:30; d255 had 9, the old cell was 5.5 hours and the ground went black at 00:36), with a flicker and a toast about one game hour before it is empty. 0 as before."));
	// NIGHT1-VISIBLE-20261204 (blind critic d255: "flickering, about an hour left" showed only as the red battery stroke, no flicker in the picture):
	// the one-hour mark gives a long, plain stutter of the beam (WarnFlickerSeconds, deep cuts), and it stutters again now and then through the last hour.
	TAutoConsoleVariable<int32> CvLampWarnFlicker(TEXT("s47.gear.LampWarnFlicker"), 1,
		TEXT("NIGHT1-VISIBLE-20261204: 1 (default) at about an hour of light left the beam stutters plainly for about 3 s (cut out, back, cut out), and again every 40 lit seconds or so until it is empty. ")
		TEXT("0 as before: one 0.9 s sputter of three short dips. Read live."));
	TAutoConsoleVariable<int32> CvFlashProfile(TEXT("s47.flash.Profile"), 1, TEXT("Flashlight: 1 the reflector's profile (core, ring, spill), 0 the even cone with a soft edge."));
	TAutoConsoleVariable<int32> CvUvFlashlight(TEXT("s47.caliche.UvFlashlight"), 1,
		TEXT("D325: 1 allows toggling a 365 nm UV filter cap on the flashlight (U in Night Shift, synced with fuel card UV check); 0 disables the UV cap."));
	// ATMOS-20261119 (CinematicFog/OPPSKRIFT.md): the beam in the haze, 0, .4 or .8 (as before); the surface light is not touched. If it
	// streaks as the player turns (the volumetric fog's temporal reprojection), compare .4 and 0.
	TAutoConsoleVariable<float> CvFlashScatter(TEXT("s47.flash.Scatter"), .8f, TEXT("Flashlight: volumetric scattering of the beam (0, .4, .8). .8: as before."));
	TAutoConsoleVariable<float> CvFlashCd(TEXT("s47.flash.Cd"), 700.f, TEXT("Flashlight: candelas on the axis."));
	TAutoConsoleVariable<float> CvFlashRange(TEXT("s47.flash.Range"), 80.f, TEXT("Flashlight: reach in metres (where the light is cut off)."));
	TAutoConsoleVariable<float> CvFlashCone(TEXT("s47.flash.Cone"), 30.f, TEXT("Flashlight: outer half angle in degrees, the spill's edge."));
	// Held level with the eyes, the core went to the horizon and the near ground had only the spill, which then ended in a line where the
	// distance took it (the d^-3 of grazing light). Held as one walks with it, a little down, the core lies on the ground some ten metres on
	// and the light thins out gradually beyond it.
	TAutoConsoleVariable<float> CvFlashTilt(TEXT("s47.flash.Tilt"), 7.f, TEXT("Flashlight: degrees under the line of sight it points."));

	// FLASHLIGHT-20261124 (S47Flashlight.h): the two-cell flashlight and the six-volt hand lamp. The reflector's profile below is drawn for a
	// 30 degree spill; a lamp with another cone has it scaled to its own (the core, the ring and the spill all narrower or wider together).
	TAutoConsoleVariable<int32> CvLightFlashlight(TEXT("s47.light.Flashlight"), 1,
		TEXT("FLASHLIGHT-20261124 (Tom: the flashlight, not a lantern): 1 (default) the hand light is a two-cell flashlight, a narrow warm beam drawn as a torch; ")
		TEXT("the six-volt hand lamp (the register in Caliche) and its bench-built second cell pack make it reach farther and wider and burn longer. ")
		TEXT("0 exactly as before: the s47.flash.* beam, the lantern model in the hand, one battery time, neither lamp on any list. Read live."));
	TAutoConsoleVariable<float> CvBasicCd(TEXT("s47.light.BasicCd"), 520.f, TEXT("FLASHLIGHT-20261124: the two-cell flashlight's candelas on the axis."));
	TAutoConsoleVariable<float> CvBasicRange(TEXT("s47.light.BasicRange"), 45.f, TEXT("FLASHLIGHT-20261124: the two-cell flashlight's reach in metres."));
	TAutoConsoleVariable<float> CvBasicCone(TEXT("s47.light.BasicCone"), 22.f, TEXT("FLASHLIGHT-20261124: the two-cell flashlight's spill, half angle in degrees (the hotspot scales with it)."));
	TAutoConsoleVariable<float> CvSixCd(TEXT("s47.light.SixVoltCd"), 1100.f, TEXT("FLASHLIGHT-20261124: the six-volt hand lamp's candelas on the axis."));
	TAutoConsoleVariable<float> CvSixRange(TEXT("s47.light.SixVoltRange"), 100.f, TEXT("FLASHLIGHT-20261124: the six-volt hand lamp's reach in metres."));
	TAutoConsoleVariable<float> CvSixCone(TEXT("s47.light.SixVoltCone"), 30.f, TEXT("FLASHLIGHT-20261124: the six-volt hand lamp's spill, half angle in degrees."));
	constexpr float ProfileCone = 30.f;

	// LIGHT-EYE-20261203 (S47Flashlight.h, FSway): the lamp held in a hand, its shadows swinging as the player turns
	TAutoConsoleVariable<int32> CvFlashSway(TEXT("s47.flash.Sway"), 1,
		TEXT("LIGHT-EYE-20261203 (light/shadow audit item 1): 1 (default) the flashlight's aim lags the view on a damped spring (about 0.1 s), bobs a little with the walk and shakes a little ")
		TEXT("when something is near, never more than s47.flash.SwayMax degrees off the view's centre, back on the centre at rest: its shadows swing over the walls as you turn. 0: fixed to the view exactly as before. Read live."));
	TAutoConsoleVariable<float> CvFlashSwayMax(TEXT("s47.flash.SwayMax"), 6.f, TEXT("LIGHT-EYE-20261203: the most the flashlight's beam may be off the view's centre, degrees (2 to 10)."));
	TAutoConsoleVariable<float> CvFlashSwayLag(TEXT("s47.flash.SwayLag"), .1f, TEXT("LIGHT-EYE-20261203: the flashlight's lag behind the view, seconds (the spring's time; .05 to .25)."));
	// the bulb's colour: today's, the two cells' warmer one, the sealed beam's
	constexpr uint32 HexToday = 0xffe6c0, HexTwoCell = 0xffd8a8, HexSixVolt = 0xffe2b8;

	// The profile over the angle off the axis (degrees) and round it (radians), 1 on the axis.
	float TorchProfile(float Deg, float Round)
	{
		const float Core = .78f * FMath::Exp(-FMath::Square(Deg / 4.5f)) * (1.f - .08f * FMath::Exp(-FMath::Square(Deg / 1.2f)));
		const float Ring = .10f * FMath::Exp(-FMath::Square((Deg - 7.5f) / 1.2f));
		const float Spill = .22f * (1.f - FMath::SmoothStep(10.f, 30.f, Deg));
		// the reflector's dents and the lens's dust: a few per cent, out of the core
		const float Uneven = 1.f + FMath::SmoothStep(2.f, 6.f, Deg) * (.035f * FMath::Sin(5.f * Round + Deg * .9f) + .025f * FMath::Sin(11.f * Round - Deg * 1.7f) + .02f * FMath::Sin(Deg * 2.3f));
		return FMath::Max(0.f, (Core + Ring + Spill) * Uneven);
	}
	// FLASHLIGHT-20261124: the same profile for a cone Scale times today's 30 degrees (1: as it was)
	float ScaledProfile(float Deg, float Round, float Scale) { return TorchProfile(Deg / FMath::Max(.2f, Scale), Round); }

	// An IES-like light profile made here, so there is no asset to import: 256 steps from the axis (U = angle / 180) by 64 round it.
	UTextureLightProfile* MakeTorchProfile(float Scale = 1.f)
	{
		constexpr int32 W = 256, H = 64;
		UTextureLightProfile* T = NewObject<UTextureLightProfile>(GetTransientPackage(), NAME_None, RF_Transient);
		FTexturePlatformData* Data = new FTexturePlatformData();
		Data->SizeX = W; Data->SizeY = H; Data->SetNumSlices(1); Data->PixelFormat = PF_R32_FLOAT;
		T->SetPlatformData(Data);
		T->bNotOfflineProcessed = true;
		FTexture2DMipMap* Mip = new FTexture2DMipMap(W, H, 1);
		Data->Mips.Add(Mip);
		Mip->BulkData.Lock(LOCK_READ_WRITE);
		float* Px = reinterpret_cast<float*>(Mip->BulkData.Realloc(int64(W) * H * sizeof(float)));
		for (int32 Y = 0; Y < H; ++Y)
			for (int32 X = 0; X < W; ++X)
				Px[Y * W + X] = ScaledProfile((X + .5f) / W * 180.f, ((Y + .5f) / H - .5f) * 2.f * UE_PI, Scale);
		Mip->BulkData.Unlock();
		T->SRGB = false;
		T->Filter = TF_Bilinear;
		T->AddressX = TA_Clamp; T->AddressY = TA_Wrap;
		T->TextureMultiplier = 1.f;
		T->Brightness = -1.f;
		T->UpdateResource();
		return T;
	}

	// Perceptual near-field compensation for the fixed-exposure picture, not an electrical effect.
	double NearGain(double Distance)
	{
		if (!FMath::IsFinite(Distance) || Distance < 0 || Distance >= NEAR_METRES) return 1;
		return FMath::Clamp(FMath::Square(Distance / NEAR_METRES), MIN_NEAR_GAIN, 1.0);
	}

	double FilterGain(double Current, double Target, double Dt)
	{
		if (!FMath::IsFinite(Dt) || Dt <= 0) return Current;
		const double Value = Target + (Current - Target) * FMath::Exp(-12.0 * Dt);
		return FMath::IsNearlyEqual(Value, Target, .00001) ? Target : Value;
	}

	// Hidden old areas and collision helpers remain traceable for other systems.
	// Ignore those components individually, never Owner (which owns the whole Web world).
	double BeamSurface(UWorld* World, const FVector& From, const FVector& Direction,
		double RangeCm, UPrimitiveComponent*& Surface)
	{
		Surface = nullptr;
		if (!World) return -1;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(S47FlashlightNear), true);
		const FVector To = From + Direction * RangeCm;
		for (int32 Try = 0; Try < 24; ++Try)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Query)) return -1;
			UPrimitiveComponent* C = Hit.GetComponent();
			bool Visible = C && C->IsVisible() && !C->bHiddenInGame && C->bRenderInMainPass
				&& (!C->GetOwner() || !C->GetOwner()->IsHidden());
			if (Visible)
			{
				if (const UMaterialInterface* Material = C->GetMaterial(FMath::Max<int32>(0, Hit.ElementIndex)))
				{
					float Opacity = 1.f;
					Material->GetScalarParameterValue(FName(TEXT("Opacity")), Opacity);
					if (Material->GetBlendMode() == BLEND_Additive
						|| (Material->GetBlendMode() == BLEND_Translucent && Opacity < .5f)) Visible = false;
				}
			}
			if (Visible) { Surface = C; return Hit.Distance / 100.0; }
			if (!C) return -1;
			Query.AddIgnoredComponent(C);
		}
		return -1;
	}
}

FS47Flashlight::FS47Flashlight(AActor* Owner)
{
	// a warm incandescent bulb behind a reflector: new SpotLight(0xffe6c0, 0, 30, FLASH_ANGLE, 0.12, FLASH_DECAY)
	bLogNear = FParse::Param(FCommandLine::Get(), TEXT("S47FlashlightLog"));
	if (!Owner) return;
	USpotLightComponent* L = NewObject<USpotLightComponent>(Owner, TEXT("S47Flashlight"));
	L->SetupAttachment(Owner->GetRootComponent());
	L->SetMobility(EComponentMobility::Movable);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(0.f);
	L->SetLightColor(S47Three::Hex(0xffe6c0));
	// (three's cone was FLASH_ANGLE with a 0.12 penumbra and 30 m; the beam's shape is now set in Update, ApplyBeam)
	L->SetAttenuationRadius(30.f * 100.f);
	L->SetOuterConeAngle(float(FMath::RadiansToDegrees(FLASH_ANGLE)));
	L->SetInnerConeAngle(float(FMath::RadiansToDegrees(FLASH_ANGLE * (1 - 0.12))));
	L->SetSourceRadius(1.4f);
	L->SetSoftSourceRadius(2.5f);
	L->SetCastShadows(true);
	L->SetCastVolumetricShadow(true);
	// Small foreground cables and handles need a short trace beside the shadow map.
	L->ContactShadowLengthInWS = true; L->ContactShadowLength = 8.f;
	L->ContactShadowCastingIntensity = 0.75f;
	L->SetVolumetricScatteringIntensity(0.8f);
	L->ComponentTags.Add(S47Atmos::BeamTag); // ATMOS2: a beam in the night haze
	L->RegisterComponent();
	Spot = L;
	ApplyBeam();
}

double FS47Flashlight::LampScale()
{
	const double H = CvLampHours.GetValueOnAnyThread();
	if (!FMath::IsFinite(H) || H <= 0) return 1.0;
	return FMath::Clamp(H, 1.0, 24.0) * 2700.0 / 11.0 / RunSeconds; // night: 11 game hours in 2700 s
}

double FS47Flashlight::WarnLevel() const
{
	if (LampScale() == 1.0) return 0.0;
	const double W = (2700.0 / 11.0) / RunNow(); // one game hour of light, as a share of the cell
	return W < LowLevel ? W : 0.0;
}

bool FS47Flashlight::FlashlightOn() { return CvLightFlashlight.GetValueOnAnyThread() != 0; }

double FS47Flashlight::RunFor(bool bFlashlight, int32 Which, bool bWithPack)
{
	if (!bFlashlight || Which <= 0) return RunSeconds;
	return RunSeconds * (SixVoltRunK + (bWithPack ? PackRunK : 0.0));
}

void FS47Flashlight::BeamFor(bool bFlashlight, int32 Which, float& Cd, float& Range, float& Cone)
{
	const bool bSix = bFlashlight && Which >= 1;
	Cd = FMath::Max(0.f, (!bFlashlight ? CvFlashCd : bSix ? CvSixCd : CvBasicCd).GetValueOnAnyThread());
	Range = FMath::Clamp((!bFlashlight ? CvFlashRange : bSix ? CvSixRange : CvBasicRange).GetValueOnAnyThread(), 10.f, 200.f);
	Cone = FMath::Clamp((!bFlashlight ? CvFlashCone : bSix ? CvSixCone : CvBasicCone).GetValueOnAnyThread(), 10.f, 60.f);
}

void FS47Flashlight::ApplyBeam()
{
	USpotLightComponent* L = Spot.Get();
	if (!L) return;
	if (const float Scatter = FMath::Clamp(CvFlashScatter.GetValueOnGameThread(), 0.f, 4.f); !FMath::IsNearlyEqual(L->VolumetricScatteringIntensity, Scatter)) L->SetVolumetricScatteringIntensity(Scatter);
	const bool bProfile = CvFlashProfile.GetValueOnGameThread() != 0;
	const bool bFlashlight = FlashlightOn();
	float Cd = 0, Range = 0, Cone = 0;
	BeamFor(bFlashlight, Grade, Cd, Range, Cone);
	// FLASHLIGHT-20261124: the reflector's profile drawn for this lamp's cone (the switch off: the profile as it was)
	const float Scale = bFlashlight ? Cone / ProfileCone : 1.f;
	if (bProfile == bBeamProfile && Cone == BeamCone && Range == BeamRange && Scale == ProfileScale && (!bProfile || Profile.IsValid())) return;
	bBeamProfile = bProfile; BeamCone = Cone; BeamRange = Range;
	if (bProfile && (!Profile.IsValid() || Scale != ProfileScale)) Profile = MakeTorchProfile(Scale);
	ProfileScale = Scale;
	L->SetIESTexture(bProfile ? Profile.Get() : nullptr);
	L->SetAttenuationRadius(Range * 100.f);
	L->SetOuterConeAngle(Cone);
	// with the profile the cone only closes the spill; without it the edge is soft over most of the cone
	L->SetInnerConeAngle(Cone * (bProfile ? .85f : .3f));
}

bool FS47Flashlight::Toggle()
{
	if (!bHave) return false;
	if (SwapT > 0) { CancelSwap(); return true; }
	bOn = !bOn;
	return true;
}

bool FS47Flashlight::UvFilterEnabled() { return CvUvFlashlight.GetValueOnAnyThread() != 0; }

void FS47Flashlight::NextUvState(bool bHaveLamp, bool bEnabled, bool& bInOutOn, bool& bInOutFilter)
{
	if (!bHaveLamp || !bEnabled) return;
	bInOutFilter = !bInOutFilter;
	if (bInOutFilter && !bInOutOn) bInOutOn = true;
}

bool FS47Flashlight::ToggleUvFilter()
{
	if (!bHave || !UvFilterEnabled()) return false;
	if (SwapT > 0) CancelSwap();
	NextUvState(bHave, UvFilterEnabled(), bOn, bUvFilter);
	return true;
}

void FS47Flashlight::Flicker(double K, const FString& From)
{
	Flicks.Add(From, FMath::Clamp(K, 0.0, 1.0));
	double M = 0;
	for (const TPair<FString, double>& V : Flicks) M = FMath::Max(M, V.Value);
	Flick = M;
}

void FS47Flashlight::Sag(double Share, const FString& From)
{
	Sags.Add(From, FMath::Clamp(Share, 0.0, 1.0));
	double Most = 0;
	for (const TPair<FString, double>& V : Sags) Most = FMath::Max(Most, V.Value);
	SagK = Most;
}

double FS47Flashlight::CellDropRate(double Full)
{
	// a good cell never; from about a third left, once in a minute and a half, to every ten seconds near the end
	if (!FMath::IsFinite(Full) || Full >= 0.35 || Full <= 0) return 0;
	return FMath::Lerp(1.0 / 90.0, 1.0 / 10.0, FMath::Clamp((0.35 - Full) / 0.3, 0.0, 1.0));
}

double FS47Flashlight::BatteryGain(double Full)
{
	if (Full >= LowLevel) return 1;
	if (Full <= 0) return 0;
	return FMath::Lerp(0.18, 1.0, FMath::SmoothStep(0.0, LowLevel, Full));
}

double FS47Flashlight::WarmShare(double Full)
{
	if (!FMath::IsFinite(Full) || Full >= LowLevel) return 0;
	return FMath::Clamp(1.0 - Full / LowLevel, 0.0, 1.0);
}

bool FS47Flashlight::WarnFlickerOn() { return CvLampWarnFlicker.GetValueOnAnyThread() != 0; }

double FS47Flashlight::WarnFlickerGain(double Seconds)
{
	// a contact giving up: two real cut-outs, a brownout and quick dips between, over about 3 s; 1 outside it
	static constexpr double Cuts[][3] = { { 0.00, 0.10, 0.10 }, { 0.22, 0.55, 0.0 }, { 0.70, 0.78, 0.15 }, { 0.95, 1.40, 0.0 }, { 1.60, 1.68, 0.12 },
		{ 1.85, 2.40, 0.35 }, { 2.55, 2.62, 0.08 }, { 2.75, 2.82, 0.10 } };
	if (!FMath::IsFinite(Seconds) || Seconds < 0 || Seconds >= WarnFlickerSeconds) return 1;
	for (const auto& C : Cuts) if (Seconds >= C[0] && Seconds < C[1]) return C[2];
	return 1;
}

double FS47Flashlight::SputterGain(double Seconds)
{
	// dips at 0.00-0.06, 0.24-0.29 and 0.46-0.49 (a tired stutter), then steady
	static constexpr double Dips[3][2] = { { 0.00, 0.06 }, { 0.24, 0.29 }, { 0.46, 0.49 } };
	if (!FMath::IsFinite(Seconds) || Seconds < 0 || Seconds >= SputterSeconds) return 1;
	for (const auto& Dip : Dips) if (Seconds >= Dip[0] && Seconds < Dip[1]) return 0.12;
	return 1;
}

int32 FS47Flashlight::TakeNotice()
{
	if (!bDrains) return 0;
	if (Battery <= 0 && !bSaidDead) { bSaidDead = bSaidLow = true; return 2; }
	if (bWarnPending && Battery > 0) { bWarnPending = false; return 3; }
	if (Battery < LowLevel && Battery > 0 && !bSaidLow) { bSaidLow = true; return 1; }
	return 0;
}

bool FS47Flashlight::SwayOn()
{
	return CvFlashSway.GetValueOnAnyThread() != 0;
}

void FS47Flashlight::SwayStep(FSway& S, double CamYaw, double CamPitch, double Speed, double Stress, double Dt, double T, double MaxDeg, double LagS,
	double& OutYaw, double& OutPitch)
{
	OutYaw = OutPitch = 0;
	MaxDeg = FMath::Clamp(FMath::IsFinite(MaxDeg) ? MaxDeg : 6.0, 0.0, 10.0);
	if (!FMath::IsFinite(CamYaw) || !FMath::IsFinite(CamPitch)) return;
	// a cut or a teleport (the view turned more than CutDeg in one frame): taken as it is, never swung through
	const bool bCut = S.bInit && (FMath::Abs(FMath::UnwindDegrees(CamYaw - S.CamYaw)) > CutDeg || FMath::Abs(CamPitch - S.CamPitch) > CutDeg);
	if (!S.bInit || !FMath::IsFinite(Dt) || Dt > .5 || bCut)
	{
		// the first look, a jump or a load: the view is taken as it is and the lamp on its centre
		S = FSway(); S.CamYaw = CamYaw; S.CamPitch = CamPitch; S.bInit = true;
		return;
	}
	if (Dt <= 0) { OutYaw = S.Yaw; OutPitch = S.Pitch; return; }
	// the view moved: the lamp, held in the world, stays behind by as much. The turn is spread over the spring's sub-steps (as the view
	// turned through the frame), not taken whole at the frame's start: taken whole, the spring relaxed for the whole frame after it and
	// the lag read at the frame's end depended on the frame rate (the gate's self test, 2 Dec: -5.1 degrees at 60 fps, -4.4 at 30).
	const double TurnYaw = FMath::UnwindDegrees(CamYaw - S.CamYaw), TurnPitch = CamPitch - S.CamPitch;
	S.CamYaw = CamYaw; S.CamPitch = CamPitch;
	// a damped spring back to the centre (a slight over-swing: the shadows rock once), in steps short enough to stay stable
	const double W = 1.0 / FMath::Clamp(FMath::IsFinite(LagS) ? LagS : .1, .05, .25), Zeta = .55;
	const int32 N = FMath::Clamp(FMath::CeilToInt(Dt * 240.0), 1, 120);
	const double H = Dt / N;
	auto Bound = [&S, MaxDeg]()
	{
		const double R = FMath::Sqrt(S.Yaw * S.Yaw + S.Pitch * S.Pitch);
		if (R <= MaxDeg || R <= 0) return;
		const double Ux = S.Yaw / R, Uy = S.Pitch / R;
		S.Yaw = Ux * MaxDeg; S.Pitch = Uy * MaxDeg;
		const double Out = S.VYaw * Ux + S.VPitch * Uy;   // the speed outward is stopped at the edge (the arm's reach)
		if (Out > 0) { S.VYaw -= Out * Ux; S.VPitch -= Out * Uy; }
	};
	for (int32 I = 0; I < N; ++I)
	{
		S.Yaw -= TurnYaw / N; S.Pitch -= TurnPitch / N;
		Bound();
		S.VYaw += (-W * W * S.Yaw - 2 * Zeta * W * S.VYaw) * H;
		S.VPitch += (-W * W * S.Pitch - 2 * Zeta * W * S.VPitch) * H;
		S.Yaw += S.VYaw * H; S.Pitch += S.VPitch * H;
		Bound();
	}
	// the walk: a dip each step and a sway each stride, from nothing standing still to about a degree at a run
	const double V = FMath::Clamp(FMath::IsFinite(Speed) ? Speed : 0.0, 0.0, 8.0);
	S.BobPhase = FMath::Fmod(S.BobPhase + Dt * 2 * UE_DOUBLE_PI * V / .75, 4 * UE_DOUBLE_PI);
	const double Amp = .7 * FMath::Min(V / 2.0, 1.5);
	double Yaw = S.Yaw + Amp * .6 * FMath::Sin(S.BobPhase * .5), Pitch = S.Pitch + Amp * .5 * FMath::Sin(S.BobPhase);
	// stress: a small tremor of the hand (something near), uneven, never a buzz
	const double St = FMath::Clamp(FMath::IsFinite(Stress) ? Stress : 0.0, 0.0, 1.0);
	if (St > 0 && FMath::IsFinite(T))
	{
		Yaw += St * .6 * FMath::Sin(T * 17.3) * FMath::Sin(T * 5.9 + 1.3);
		Pitch += St * .5 * FMath::Sin(T * 13.7 + .4) * FMath::Sin(T * 7.1);
	}
	const double R = FMath::Sqrt(Yaw * Yaw + Pitch * Pitch);
	if (R > MaxDeg && R > 0) { Yaw *= MaxDeg / R; Pitch *= MaxDeg / R; }
	OutYaw = Yaw; OutPitch = Pitch;
}

void FS47Flashlight::Update(double Dt, double T, const FS47Cam& Cam, bool bOff, bool bHeld)
{
	// The battery runs down only while the lamp is lit (Freeform); when it is empty the lamp goes out and stays out until it is filled.
	// Not while the game is held: the pause menu or a panel open stops the clock, and the battery with it.
	if (bDrains && bHave && bOn && !bOff && !bHeld && FMath::IsFinite(Dt) && Dt > 0)
	{
		const double Was = Battery;
		Battery = FMath::Max(0.0, Battery - Dt / RunNow()); // FLASHLIGHT-20261124: the six-volt lamp and its pack burn longer (RunSeconds with the switch off)
		if (Was >= LowLevel && Battery < LowLevel && Battery > 0) SputterT = SputterSeconds; // N1110: one short sputter as it goes weak
		const double Warn = WarnLevel(); // CRIT-D254: about an hour of light left: a longer flicker and a toast (TakeNotice 3)
		if (Warn > 0 && Was >= Warn && Battery < Warn && Battery > 0)
		{
			SputterT = SputterSeconds; bWarnPending = true;
			// NIGHT1-VISIBLE-20261204 s47.gear.LampWarnFlicker: the warning is a plain stutter, not three dips under half a second
			if (WarnFlickerOn()) { SputterT = 0; WarnFlickT = WarnFlickerSeconds; WarnAgainT = WarnAgainSeconds; }
		}
		// and again now and then through the last hour (lit time only), so a player who missed the first sees it
		else if (Warn > 0 && Battery < Warn && Battery > 0 && WarnFlickerOn() && WarnFlickT <= 0 && (WarnAgainT -= Dt) <= 0)
		{
			WarnFlickT = WarnFlickerSeconds * 0.6; WarnAgainT = WarnAgainSeconds;
		}
		if (Battery <= 0) bOn = false;
	}
	// N1110: the cell is being changed: the clock runs only while the game is not held
	if (SwapT > 0 && !bHeld && FMath::IsFinite(Dt) && Dt > 0 && (SwapT -= Dt) <= 0) { SwapT = 0; bSwapDone = true; }
	const double Want = bHave && bOn && !bOff ? 1 : 0;
	Level += (Want - Level) * FMath::Min(1.0, Dt * 14);
	// a weak contact now and then when something is near: a dip, sometimes out for a moment
	double K = 1;
	if (Flick > 0)
	{
		Dark -= Dt;
		if (Dark <= 0 && FMath::FRand() < Flick * Dt * 1.2)
		{
			Dark = 0.05 + FMath::FRand() * 0.25 * Flick;
			if (Want > 0) ++Cuts;
		}
		K = Dark > 0 ? 0.08 : 1 - Flick * 0.25 * (0.5 + 0.5 * FMath::Sin(T * 37) * FMath::Sin(T * 11.3));
	}
	// A moment out belongs to the flicker that asked for it: it does not wait for the next one.
	else Dark = 0;
	// A weak cell (Freeform): the bulb drops out a moment now and then by itself, the way a contact does near something.
	const double CellRate = bDrains && Want > 0 && !bHeld ? CellDropRate(Battery) : 0.0;
	if (CellDark > 0) CellDark -= FMath::Max(0.0, Dt);
	else if (CellRate > 0 && FMath::IsFinite(Dt) && Dt > 0 && FMath::FRand() < CellRate * Dt) { CellDark = 0.06 + FMath::FRand() * 0.22; ++Cuts; }
	if (CellDark > 0) K = FMath::Min(K, bCalm ? 0.6 : 0.1); // NIGHT-20261110: calm = a dip, not a cut-out
	// something near takes the beam down steadily (GEAR-FLICKER), with no battery spent on it
	if (SagK > 0) K *= 1 - SagK;
	// N1110: the sputter at the low mark, with the game running only; reduced flicker makes it one soft dip
	double SputterElapsed = -1;
	if (SputterT > 0)
	{
		if (!bHeld && FMath::IsFinite(Dt) && Dt > 0) SputterT -= Dt;
		SputterElapsed = SputterT > 0 ? SputterSeconds - SputterT : -1;
	}
	if (SputterElapsed >= 0) K *= bCalm ? FMath::Lerp(1.0, 0.6, SputterGain(SputterElapsed) < 1 ? 1.0 : 0.0) : SputterGain(SputterElapsed);
	// NIGHT1-VISIBLE-20261204: the one-hour warning's stutter, with the game running only; reduced flicker makes its cuts soft dips
	if (WarnFlickT > 0)
	{
		const double Elapsed = WarnFlickerSeconds - WarnFlickT;
		if (!bHeld && FMath::IsFinite(Dt) && Dt > 0) WarnFlickT -= Dt;
		const double G = WarnFlickerGain(Elapsed);
		K *= bCalm ? (G < 1 ? 0.6 : 1.0) : G;
	}
	// a weak battery: the beam thins, and near the end the contact stutters
	if (bDrains && Battery < LowLevel)
	{
		K *= BatteryGain(Battery);
		if (Battery < LowLevel * 0.4) K *= bCalm ? 0.9 : 0.75 + 0.25 * FMath::Sin(T * 23) * FMath::Sin(T * 7.1);
	}
	ThreeIntensity = Level < 0.01 ? 0 : 40 * FLASH_GAIN * Level * K;
	USpotLightComponent* L = Spot.Get();
	if (!L) return;
	// (three keeps the light at intensity 0 so no shader is rebuilt; Unreal's is simply not drawn while off)
	if (L->IsVisible() != (ThreeIntensity > 0)) L->SetVisibility(ThreeIntensity > 0);
	// N1110: a weak cell turns the beam warmer and amber (a steady colour change; interference flicker leaves the colour alone)
	// D325 UV lens filter: 365 nm violet beam when UV cap is snapped over the lens.
	const bool bUv = bUvFilter && UvFilterEnabled();
	const double Warm = bDrains ? WarmShare(Battery) : 0.0;
	const uint32 Hex = !FlashlightOn() ? HexToday : Grade >= 1 ? HexSixVolt : HexTwoCell; // FLASHLIGHT-20261124
	if (Warm != WarmNow || Hex != BaseHex || bUv != bUvColor)
	{
		WarmNow = Warm; BaseHex = Hex; bUvColor = bUv;
		L->SetLightColor(bUv ? FLinearColor(0.42f, 0.16f, 1.0f) : FMath::Lerp(S47Three::Hex(Hex), S47Three::Hex(0xff9a4a), float(Warm)));
	}
	// held a little right of and below the eyes, pointing 10 m out where they look. VISIBLE-GEAR-20261114: in Freeform it is held in the
	// lower left of the picture (S47HeldView) and drawn there while lit, the beam from its lens
	if (!bHeld) bViewNow = bInView && FPlatformTime::Seconds() - InViewAt < 1.0;
	FVector P = Cam.Pos + Cam.Right * 0.22; P.Y -= 0.18;
	// (with a wall between the eye and its place, the light is at the eye and the lamp not drawn: never inside the wall)
	if (bViewNow) P = bClearInView ? S47HeldView::At(Cam, S47HeldView::EGear::Lamp, S47HeldView::ESlot::Left) : Cam.Pos;
	FVector Target = Cam.Pos + Cam.Forward * 10;
	Target.Y -= 10 * FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(double(CvFlashTilt.GetValueOnGameThread()), 0.0, 30.0)));
	// LIGHT-EYE-20261203 s47.flash.Sway: the aim held in a hand (lags, bobs, trembles); off, out, or the switch 0: fixed as before
	// (not while off, which covers the cab: no sway or bob while driving; and after a hold the view is taken afresh: no swing from the
	// pause menu's or a panel's camera)
	if (bHeldBefore && !bHeld) { Sway = FSway(); bSwayPrev = false; }
	bHeldBefore = bHeld;
	if (SwayOn() && ThreeIntensity > 0 && !bOff)
	{
		const FVector F = Cam.Forward.GetSafeNormal();
		const double CamYaw = FMath::RadiansToDegrees(FMath::Atan2(F.X, -F.Z)), CamPitch = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(F.Y, -1.0, 1.0)));
		double Speed = 0;
		if (bSwayPrev && FMath::IsFinite(Dt) && Dt > 0)
		{
			const double Step = FVector::Dist2D(FVector(Cam.Pos.X, Cam.Pos.Z, 0), FVector(SwayPrevPos.X, SwayPrevPos.Z, 0));
			Speed = Step < 2.0 ? Step / Dt : 0.0;   // (a jump is not a walk)
		}
		SwayPrevPos = Cam.Pos; bSwayPrev = true;
		double OffYaw = 0, OffPitch = 0;
		// N-62 (s47.body.Aftershake): the hands that remember a meeting keep a floor under the stress tremor (0 with the switch 0)
		if (!bHeld) SwayStep(Sway, CamYaw, CamPitch, Speed, FMath::Max3(Flick, SagK, S47Body::BeamStress(S47Body::Shake())), Dt, T, CvFlashSwayMax.GetValueOnGameThread(), CvFlashSwayLag.GetValueOnGameThread(), OffYaw, OffPitch);
		else { OffYaw = Sway.Yaw; OffPitch = Sway.Pitch; }
		const FVector Aim = (Target - P).GetSafeNormal();
		const FVector Turned = (Aim + Cam.Right * FMath::Tan(FMath::DegreesToRadians(OffYaw)) + Cam.Up * FMath::Tan(FMath::DegreesToRadians(OffPitch))).GetSafeNormal();
		if (!Turned.IsNearlyZero()) Target = P + Turned * 10;
	}
	else { Sway = FSway(); bSwayPrev = false; }
	FVector From = S47Three::ToUE(P);
	const FVector Direction = (S47Three::ToUE(Target) - From).GetSafeNormal();
	PoseLamp(From, Direction, bViewNow && bClearInView && bShowInView && bHave && bOn && !bOff, Level * K);
	// (out of the lens, a few centimetres in front of it, so that the lamp's own glass neither shades it nor is burnt white by it)
	if (bLampShown) From += Direction * 4.0;
	L->SetWorldLocationAndRotation(From, Direction.Rotation());
	UPrimitiveComponent* Surface = nullptr;
	const double HitMetres = ThreeIntensity > 0 ? BeamSurface(L->GetWorld(), From, Direction, L->AttenuationRadius, Surface) : -1;
	const double TargetGain = NearGain(HitMetres);
	if (ThreeIntensity <= 0) { NativeNearGain = 1; bNativeNearReady = false; }
	else if (!bNativeNearReady) { NativeNearGain = TargetGain; bNativeNearReady = true; }
	else NativeNearGain = FilterGain(NativeNearGain, TargetGain, Dt);
	if (ThreeIntensity > 0) ApplyBeam();
	float BeamCd = 0, BeamM = 0, BeamDeg = 0;
	BeamFor(FlashlightOn(), Grade, BeamCd, BeamM, BeamDeg); // FLASHLIGHT-20261124 (the switch off: s47.flash.Cd as before)
	const float UvGain = (bUvFilter && UvFilterEnabled()) ? 0.68f : 1.0f;
	L->SetIntensity(ThreeIntensity > 0 ? float(BeamCd * UvGain * Level * K * NativeNearGain) : 0.f);
	if (bLogNear)
	{
		const double Now = FPlatformTime::Seconds();
		if (Now >= NextNearLog)
		{
			NextNearLog = Now + .25;
			UE_LOG(LogS47Flashlight, Display, TEXT("S47: flashlight near hit_m=%.3f target_gain=%.5f gain=%.5f spot_cd=%.3f three=%.3f surface=%s"),
				HitMetres, TargetGain, NativeNearGain, L->Intensity, ThreeIntensity, *GetNameSafe(Surface));
		}
	}
}

void FS47Flashlight::HoldInView(bool bShow, bool bClear)
{
	bInView = true; bShowInView = bShow; bClearInView = bClear; InViewAt = FPlatformTime::Seconds();
}

void FS47Flashlight::MakeLamp()
{
	USpotLightComponent* L = Spot.Get();
	AActor* Owner = L ? L->GetOwner() : nullptr;
	if (!Owner || !Lamp.IsEmpty()) return;
	// FLASHLIGHT-20261124: the flashlight is the torch of basic shapes below, never the lantern (s47.light.Flashlight 0: as before)
	bLampForFlashlight = FlashlightOn();
	// GEAR-MODELS-20261115: the lantern model when s47.gear.Models is on and this build has it; else the torch of basic shapes below
	if (UStaticMesh* Model = bLampForFlashlight ? nullptr : S47HeldView::Model(S47HeldView::EModel::Lantern))
	{
		auto* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Model);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCastShadow(false); C->SetCanEverAffectNavigation(false);
		C->SetLightingChannels(true, true, false);
		C->SetupAttachment(Owner->GetRootComponent()); C->SetVisibility(false); C->RegisterComponent();
		// the globe (its glass and the bulb's) and the filament glow with the beam: their own instances, dark until PoseLamp lights them
		const int32 GlobeAt = C->GetMaterialIndex(TEXT("Globe")), BulbAt = C->GetMaterialIndex(TEXT("Bulb"));
		if (GlobeAt != INDEX_NONE) Lens = C->CreateDynamicMaterialInstance(GlobeAt);
		if (BulbAt != INDEX_NONE) Bulb = C->CreateDynamicMaterialInstance(BulbAt);
		Lamp.Add(C); bLantern = true; GlowSet = -1.f;
		UE_LOG(LogS47Flashlight, Display, TEXT("S47: flashlight: the lamp in the picture is the lantern model %s (globe %d, bulb %d)"), S47HeldView::ModelPackage(S47HeldView::EModel::Lantern), GlobeAt, BulbAt);
		return;
	}
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (!Base || !Cyl) return;
	// GEAR-MESHES-20261114: a dark metal torch (no model of one in the build): the body, a slightly wider head, a pale glass in front
	// lit with the beam. GEAR-MODELS-20261115: lit by the scene as anything else (lighting channel 0, and the held view's fill on 1):
	// on channel 1 alone it was black in a dark night. The beam's own light stands 4 cm in front of the glass, turned away from it,
	// so it does not burn the lamp white.
	struct FPiece { uint32 Hex; float Rough; double Glow; };
	const FPiece Pieces[] = { { 0x2b2d30, .38f, 0 }, { 0x3a3c40, .3f, 0 }, { 0xd6dcd8, .06f, 1 } };
	for (const FPiece& Pc : Pieces)
	{
		auto* Mid = UMaterialInstanceDynamic::Create(Base, Owner);
		Mid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Pc.Hex));
		Mid->SetScalarParameterValue(TEXT("Roughness"), Pc.Rough);
		Mid->SetScalarParameterValue(TEXT("NativeLighting"), 1);
		if (Pc.Glow > 0) Mid->SetVectorParameterValue(TEXT("Emissive"), S47Three::Hex(0xffe6c0));
		Mid->SetScalarParameterValue(TEXT("EmissivePower"), 0);
		if (Pc.Glow > 0) Lens = Mid;
		auto* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Cyl); C->SetMaterial(0, Mid);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCastShadow(false); C->SetCanEverAffectNavigation(false);
		C->SetLightingChannels(true, true, false);
		C->SetupAttachment(Owner->GetRootComponent()); C->SetVisibility(false); C->RegisterComponent();
		Lamp.Add(C);
	}
}

void FS47Flashlight::PoseLamp(const FVector& LensUE, const FVector& Dir, bool bShow, double Glow)
{
	// FLASHLIGHT-20261124: the switch turned since the lamp was made: it is made again the next time it shows (lantern or torch)
	if (!Lamp.IsEmpty() && bLampForFlashlight != FlashlightOn())
	{
		for (const auto& C : Lamp) if (C.IsValid()) C->DestroyComponent();
		Lamp.Reset(); Lens = nullptr; Bulb = nullptr; bLantern = false; bLampShown = false; GlowSet = -1.f;
	}
	if (bShow && Lamp.IsEmpty()) MakeLamp();
	if (bShow != bLampShown)
	{
		bLampShown = bShow;
		for (const auto& C : Lamp) if (C.IsValid()) C->SetVisibility(bShow);
	}
	if (!bShow) return;
	if (bLantern)
	{
		// GEAR-MODELS-20261115: the lantern hangs upright from the hand, its front (+Y in Unreal) to the eye, its globe's middle 5 cm
		// behind where the torch's lens was: the beam's light, 4 cm in front of that point (Update), is then 9 cm out, outside the glass
		if (UStaticMeshComponent* C = Lamp.IsEmpty() ? nullptr : Lamp[0].Get())
		{
			const FVector Flat = FVector(Dir.X, Dir.Y, 0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
			const FVector Globe = LensUE - Dir * (S47HeldView::LanternGlobeHalf + .35);
			C->SetWorldLocationAndRotation(Globe - FVector(0, 0, S47HeldView::LanternGlobeUp), FRotationMatrix::MakeFromYZ(-Flat, FVector::UpVector).ToQuat());
		}
		// the master has no EmissivePower (read 22 Nov): the glow goes into the colour, set when it changes (the import rows' colours)
		const float G = float(FMath::Clamp(Glow, 0.0, 2.0));
		if (FMath::Abs(G - GlowSet) > 1e-3f)
		{
			GlowSet = G;
			if (UMaterialInstanceDynamic* Glass = Lens.Get()) Glass->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(1.f, .85f, .62f) * (3.f * G));
			if (UMaterialInstanceDynamic* Wire = Bulb.Get()) Wire->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(1.f, .9f, .75f) * (8.f * G));
		}
		return;
	}
	if (Lamp.Num() < 3) return;
	// the basic cylinder is a metre tall along its own Z, half a metre round: the body 3 cm across and 14 long, the head 3.6 and 4
	// (18 cm in all), the glass a disc at the front; all along the beam (UE centimetres)
	const FQuat Q = FQuat::FindBetweenNormals(FVector::UpVector, Dir);
	struct FAlong { double Back, Across, Long; };
	const FAlong Along[] = { { 11.0, .030, .14 }, { 2.1, .036, .04 }, { .12, .032, .003 } };
	// FLASHLIGHT-20261124: the six-volt hand lamp the same torch, shorter and stouter with a wide sealed-beam head (no model of one yet)
	const FAlong SixVolt[] = { { 10.0, .058, .10 }, { 2.5, .088, .05 }, { .12, .080, .003 } };
	const FAlong* Use = bLampForFlashlight && Grade >= 1 ? SixVolt : Along;
	for (int32 I = 0; I < 3; ++I)
		if (UStaticMeshComponent* C = Lamp[I].Get())
			C->SetWorldTransform(FTransform(Q, LensUE - Dir * Use[I].Back, FVector(Use[I].Across, Use[I].Across, Use[I].Long)));
	if (UMaterialInstanceDynamic* Glass = Lens.Get()) Glass->SetScalarParameterValue(TEXT("EmissivePower"), float(FMath::Clamp(Glow, 0.0, 2.0) * 3.0));
}

bool FS47Flashlight::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s flashlight: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	FS47Flashlight F(nullptr);
	FS47Cam Cam;
	Check(!F.Toggle() && !F.bOn, TEXT("none before the truck: F does nothing"));
	F.bHave = true;
	Check(F.Toggle() && F.bOn, TEXT("F switches it on"));
	for (int32 I = 0; I < 60; ++I) F.Update(1.0 / 60, I / 60.0, Cam, false);
	Check(FMath::IsNearlyEqual(F.Intensity(), 64, 0.01), TEXT("on: 40 times the cookie's 1.6"));
	for (int32 I = 0; I < 60; ++I) F.Update(1.0 / 60, I / 60.0, Cam, true);
	Check(F.Intensity() == 0, TEXT("off in the truck"));
	F.Flicker(0.3, TEXT("glimpse")); F.Flicker(0.85, TEXT("curve")); F.Flicker(0, TEXT("curve"));
	Check(FMath::IsNearlyEqual(F.Flick, 0.3), TEXT("the strongest flicker counts, each by its source"));
	F.Flicker(0, TEXT("glimpse")); F.FlickerOut(5); F.Update(1.0 / 60, 0, Cam, false);
	Check(F.Dark == 0, TEXT("a moment out ends with the flicker, and does not hang on for the next source"));
	{
		for (int32 I = 0; I < 60; ++I) F.Update(1.0 / 60, I / 60.0, Cam, false);
		const double Full = F.Intensity();
		F.Sag(0.4, TEXT("gear"));
		F.Update(1.0 / 60, 1, Cam, false);
		const double Sagged = F.Intensity();
		F.Sag(0, TEXT("gear"));
		F.Update(1.0 / 60, 1, Cam, false);
		Check(Sagged < Full * 0.7 && Sagged > Full * 0.5 && FMath::IsNearlyEqual(F.Intensity(), Full, 0.01) && F.BatteryLevel() == 1,
			TEXT("something near takes the beam down and gives it back, with no battery spent (GEAR-FLICKER)"));
	}
	// the battery (Freeform): none in the Story, runs down while lit, goes out, is filled again
	{
		FS47Flashlight B(nullptr);
		B.bHave = true; B.Toggle();
		for (int32 I = 0; I < 3000; ++I) B.Update(1.0, I, Cam, false);
		Check(B.BatteryLevel() == 1 && B.bOn && !B.Dead(), TEXT("Story: the lamp has no battery and never runs down"));
		B.bDrains = true;
		for (int32 I = 0, N = int32(B.RunNow() / 2); I < N; ++I) B.Update(1.0, I, Cam, false);
		Check(FMath::IsNearlyEqual(B.BatteryLevel(), 0.5, 0.001) && B.Intensity() > 60, TEXT("Freeform: half the lit time takes half the battery, the beam still full"));
		B.Update(1.0, 0, Cam, true);
		const double Held = B.BatteryLevel();
		for (int32 I = 0; I < 600; ++I) B.Update(1.0, I, Cam, true);
		Check(B.BatteryLevel() == Held, TEXT("Freeform: nothing is used while the lamp is off or held"));
		B.Update(1.0, 0, Cam, false);
		const double Paused = B.BatteryLevel();
		for (int32 I = 0; I < 600; ++I) B.Update(1.0, I, Cam, false, true);
		Check(B.BatteryLevel() == Paused && B.bOn && B.Intensity() > 0, TEXT("Freeform: lit, but with the game paused or a panel open, the battery is not used and the lamp stays lit"));
		B.SetBattery(0.1);
		Check(B.TakeNotice() == 0 && B.Low(), TEXT("a set battery level does not announce itself"));
		B.SetBattery(0.5); B.Update(1.0, 0, Cam, false);
		for (int32 I = 0, N = int32(B.RunNow() * 0.5) + 50; I < N; ++I) B.Update(1.0, I, Cam, false);
		Check(B.Dead() && !B.bOn && B.Intensity() == 0 && B.BatteryLevel() == 0, TEXT("an empty battery puts the lamp out"));
		Check(B.TakeNotice() == 2 && B.TakeNotice() == 0, TEXT("the empty lamp says so once"));
		B.bOn = false; B.Refill();
		Check(B.BatteryLevel() == 1 && !B.Dead() && B.TakeNotice() == 0, TEXT("a dry cell fills it"));
		B.SetBattery(0.1); B.BeginSwap(); B.Update(1.0, 0, Cam, false);
		Check(B.Swapping() && !B.bOn && B.Intensity() == 0 && !B.TakeSwapDone() && FMath::IsNearlyEqual(B.BatteryLevel(), 0.1, 0.0001), TEXT("a cell change takes time, the lamp is dark, nothing is spent yet (N1110)"));
		B.Update(1.0, 0, Cam, false, true);
		Check(B.Swapping(), TEXT("the swap clock waits while the game is held (N1110)"));
		B.Update(2.0, 0, Cam, false);
		Check(!B.Swapping() && B.TakeSwapDone() && !B.TakeSwapDone(), TEXT("the swap finishes once (N1110)"));
		B.BeginSwap(); B.Toggle();
		Check(!B.Swapping() && !B.TakeSwapDone() && !B.bOn, TEXT("F cancels a swap and nothing is lost (N1110)"));
		B.SetBattery(0); B.Charge(1.0 / 3.0); B.Charge(1.0 / 3.0);
		Check(FMath::IsNearlyEqual(B.BatteryLevel(), 2.0 / 3.0, 0.0001) && !B.Dead(), TEXT("SARO's charger fills it by degrees"));
		B.Charge(5); Check(B.BatteryLevel() == 1, TEXT("charging stops at full"));
		B.bOn = true;
		B.SetBattery(0.15); B.bSaidLow = false;
		Check(B.TakeNotice() == 1 && B.TakeNotice() == 0, TEXT("a weak battery says so once"));
		Check(CellDropRate(1) == 0 && CellDropRate(0.36) == 0 && CellDropRate(0.3) > 0 && CellDropRate(0.1) > CellDropRate(0.3) && CellDropRate(0.1) < 0.2 && CellDropRate(0) == 0,
			TEXT("a weak cell blinks the lamp by itself now and then, oftener near the end; a good one never"));
		{
			FS47Flashlight W(nullptr);
			W.bHave = true; W.bDrains = true; W.Toggle();
			// (the cut-outs are drawn by chance: one 100 s window of a weak cell misses them about once in 3000 runs. Up to five
			// windows, the cell set back to the same weak level at each, make that once in 10^17; a lamp that never cuts still fails)
			for (int32 Round = 0, I = 0; Round < 5 && W.CutOuts() == 0; ++Round)
			{
				W.SetBattery(0.12);
				for (const int32 End = I + 6000; I < End; ++I) W.Update(1.0 / 60, I / 60.0, Cam, false);
			}
			const int32 WeakCuts = W.CutOuts();
			FS47Flashlight G(nullptr);
			G.bHave = true; G.bDrains = true; G.Toggle();
			for (int32 I = 0; I < 6000; ++I) G.Update(1.0 / 60, I / 60.0, Cam, false);
			Check(WeakCuts > 0 && G.CutOuts() == 0, TEXT("with nothing near, a weak cell still makes the lamp cut out; a good one does not"));
			// NIGHT-20261110: with reduced flicker the same weak cell only dims; the lamp never falls below a fraction of its steady beam
			FS47Flashlight C(nullptr);
			C.bHave = true; C.bDrains = true; C.bCalm = true; C.Toggle();
			double CalmLeast = 1e9, NormalLeast = 1e9;
			FS47Flashlight N2(nullptr);
			N2.bHave = true; N2.bDrains = true; N2.Toggle();
			// (as above: windows of 100 s, the cells set back to the same weak level, until each lamp has had its chance drop)
			for (int32 Round = 0, I = 0; Round < 5 && (C.CutOuts() == 0 || N2.CutOuts() == 0); ++Round)
			{
				C.SetBattery(0.12); N2.SetBattery(0.12);
				for (const int32 End = I + 6000; I < End; ++I)
				{
					C.Update(1.0 / 60, I / 60.0, Cam, false); N2.Update(1.0 / 60, I / 60.0, Cam, false);
					if (I > 60) { CalmLeast = FMath::Min(CalmLeast, C.Intensity()); NormalLeast = FMath::Min(NormalLeast, N2.Intensity()); }
				}
			}
			Check(C.CutOuts() > 0 && CalmLeast > NormalLeast && CalmLeast > 0.25 * C.Intensity(), TEXT("reduced flicker: a weak cell dips smoothly and never cuts out"));
		}
		Check(FS47Flashlight::WarmShare(1) == 0 && FS47Flashlight::WarmShare(0.2) == 0 && FS47Flashlight::WarmShare(0.1) > 0 && FS47Flashlight::WarmShare(0.05) > FS47Flashlight::WarmShare(0.1) && FS47Flashlight::WarmShare(0) == 1,
			TEXT("a weak cell goes warmer by degrees, a good one keeps its colour (N1110)"));
		{
			// the sputter is three short dips, then steady, and not the same rhythm as the flutter near something
			int32 Dips = 0; bool bWas = false; double Last = 1;
			for (int32 I = 0; I < 900; ++I) { const double G = FS47Flashlight::SputterGain(I / 1000.0); const bool bDip = G < 0.5; if (bDip && !bWas) ++Dips; bWas = bDip; Last = G; }
			Check(Dips == 3 && Last == 1 && FS47Flashlight::SputterGain(0.95) == 1 && FS47Flashlight::SputterGain(-1) == 1, TEXT("the sputter is three quick dips then steady (N1110)"));
			FS47Flashlight S(nullptr);
			S.bHave = true; S.bDrains = true; S.Toggle(); S.SetBattery(FS47Flashlight::LowLevel + 0.1 / S.RunNow()); // (half of the 0.2 s step above the mark, whatever s47.gear.LampHours makes a cell last)
			S.Update(0.2, 0, Cam, false);
			Check(S.BatteryLevel() < FS47Flashlight::LowLevel && S.Sputtering(), TEXT("it sputters once as it falls under the low mark (N1110)"));
			S.Update(2.0, 1, Cam, false);
			Check(!S.Sputtering(), TEXT("and the sputter ends (N1110)"));
			FS47Flashlight Q(nullptr);
			Q.bHave = true; Q.bDrains = true; Q.Toggle(); Q.SetBattery(0.1);
			Q.Update(5.0, 0, Cam, false);
			Check(!Q.Sputtering(), TEXT("a lamp already weak does not sputter again (N1110)"));
		}
		// NIGHT1-VISIBLE-20261204 s47.gear.LampWarnFlicker: the one-hour mark is a plain stutter (cut out to nothing), and it comes again
		{
			int32 NCut = 0; bool bWas = false;
			for (int32 I = 0; I < 3100; ++I) { const bool bCut = FS47Flashlight::WarnFlickerGain(I / 1000.0) < .2; if (bCut && !bWas) ++NCut; bWas = bCut; }
			Check(NCut >= 4 && FS47Flashlight::WarnFlickerGain(.3) == 0 && FS47Flashlight::WarnFlickerGain(3.1) == 1 && FS47Flashlight::WarnFlickerGain(-1) == 1,
				TEXT("the warning stutter cuts the beam out several times over about 3 s, then steady (NIGHT1-VISIBLE)"));
			FS47Flashlight Wn(nullptr);
			Wn.bHave = true; Wn.bDrains = true; Wn.Toggle();
			const double Mark = Wn.WarnLevel();
			if (Mark > 0 && FS47Flashlight::WarnFlickerOn())
			{
				Wn.SetBattery(Mark + 0.1 / Wn.RunNow());
				for (int32 I = 0; I < 30; ++I) Wn.Update(1.0 / 60, I / 60.0, Cam, false);
				double Least = 1e9;
				for (int32 I = 30; I < 240; ++I) { Wn.Update(1.0 / 60, I / 60.0, Cam, false); Least = FMath::Min(Least, Wn.Intensity()); }
				const bool bFirst = Wn.TakeNotice() == 3 && Least < 6;
				for (int32 I = 240; I < 600; ++I) Wn.Update(1.0 / 60, I / 60.0, Cam, false);
				const bool bQuiet = !Wn.WarnFlickering();
				bool bAgain = false;
				for (int32 I = 600; I < 600 + 60 * int32(FS47Flashlight::WarnAgainSeconds + 5) && !bAgain; ++I) { Wn.Update(1.0 / 60, I / 60.0, Cam, false); bAgain = Wn.WarnFlickering(); }
				Check(bFirst && bQuiet && bAgain, FString::Printf(TEXT("about an hour left: the toast, the beam cut to %.1f (of 64) in a plain stutter, then steady, and it stutters again within %.0f lit seconds (NIGHT1-VISIBLE)"), Least, FS47Flashlight::WarnAgainSeconds));
			}
			// s47.gear.LampHours: a full cell from dusk (19:00) lasts to about 04:30 lit (the night: 11 game hours in 2700 s)
			if (LampScale() > 1.0) Check(FS47Flashlight::RunFor(true, 0, false) * LampScale() / (2700.0 / 11.0) >= 9.4, FString::Printf(TEXT("a full flashlight cell lasts %.1f game hours lit, 19:00 to past 04:20 (CRIT-D255)"), FS47Flashlight::RunFor(true, 0, false) * LampScale() / (2700.0 / 11.0)));
		}
		Check(FS47Flashlight::BatteryGain(1) == 1 && FS47Flashlight::BatteryGain(0.2) == 1 && FS47Flashlight::BatteryGain(0) == 0
			&& FS47Flashlight::BatteryGain(0.1) < 1 && FS47Flashlight::BatteryGain(0.1) > FS47Flashlight::BatteryGain(0.05), TEXT("the beam thins steadily below the low mark"));
	}
	// FLASHLIGHT-20261124: the flashlight, the six-volt lamp and its pack; the switch off is today's lamp
	{
		float Cd0 = 0, R0 = 0, C0 = 0, CdB = 0, RB = 0, CB = 0, CdS = 0, RS = 0, CS = 0;
		BeamFor(false, 1, Cd0, R0, C0); BeamFor(true, 0, CdB, RB, CB); BeamFor(true, 1, CdS, RS, CS);
		Check(Cd0 == FMath::Max(0.f, CvFlashCd.GetValueOnAnyThread()) && R0 == FMath::Clamp(CvFlashRange.GetValueOnAnyThread(), 10.f, 200.f) && C0 == FMath::Clamp(CvFlashCone.GetValueOnAnyThread(), 10.f, 60.f),
			TEXT("s47.light.Flashlight 0: the beam is the s47.flash.* one, whatever lamp is held (FLASHLIGHT-20261124)"));
		Check(CS > CB && RS > RB && CdS > CdB && CB >= 10 && RB >= 10, TEXT("the six-volt hand lamp throws wider, farther and brighter than the two-cell flashlight (FLASHLIGHT-20261124)"));
		Check(RunFor(false, 1, true) == RunSeconds && RunFor(true, 0, true) == RunSeconds && RunFor(true, 1, false) > RunSeconds * 1.5 && RunFor(true, 1, true) > RunFor(true, 1, false)
			&& RunFor(true, 1, true) <= 2700 * 1.1, TEXT("a cell burns longer in the six-volt lamp and longer again with its pack, about a night at most; the flashlight and the switch off as before (FLASHLIGHT-20261124)"));
		FS47Flashlight S6(nullptr);
		S6.bHave = true; S6.bDrains = true; S6.Grade = 1; S6.Toggle();
		const double Before = S6.RunNow();
		for (int32 I = 0, N = int32(Before / 2); I < N; ++I) S6.Update(1.0, I, Cam, false);
		Check(FMath::IsNearlyEqual(S6.BatteryLevel(), 0.5, 0.002) && FMath::IsNearlyEqual(S6.Intensity(), 64, 0.01),
			TEXT("the lamp in hand runs down over its own time, and its story intensity (what the rules read) is the same for every lamp (FLASHLIGHT-20261124)"));
		const float Sc = 22.f / ProfileCone;
		Check(ScaledProfile(0, 0, 1) == TorchProfile(0, 0) && ScaledProfile(12, 2, 1) == TorchProfile(12, 2) && ScaledProfile(0, 0, Sc) == TorchProfile(0, 0)
			&& ScaledProfile(22.f, 0, Sc) < .005f && ScaledProfile(4.5f * Sc, 1, Sc) < .6f && ScaledProfile(15.f, 0, Sc) < ScaledProfile(15.f, 0, 1),
			TEXT("the reflector's profile scaled to a narrower cone: the same on the axis, its hotspot and spill closer in, gone by the cone (FLASHLIGHT-20261124)"));
	}
	// LIGHT-EYE-20261203 s47.flash.Sway: the spring is bounded, lags a turn, settles on the centre at rest, bobs only when walking
	{
		const double Max = 6, Lag = .1, H = 1.0 / 60;
		double Y = 0, Pi = 0, Most = 0;
		FSway S;
		SwayStep(S, 0, 0, 0, 0, H, 0, Max, Lag, Y, Pi);
		const bool bFirst = Y == 0 && Pi == 0 && S.bInit;
		// a sudden 20 degree flick in one frame (under a cut), then still
		SwayStep(S, 20, 0, 0, 0, H, H, Max, Lag, Y, Pi);
		const bool bLagged = Y < -1;
		Most = FMath::Sqrt(Y * Y + Pi * Pi);
		for (int32 I = 2; I < 60; ++I) { SwayStep(S, 20, 0, 0, 0, H, I * H, Max, Lag, Y, Pi); Most = FMath::Max(Most, FMath::Sqrt(Y * Y + Pi * Pi)); }
		Check(bFirst && bLagged && Most <= Max + 1e-9 && FMath::Abs(Y) < .05 && FMath::Abs(Pi) < .05,
			TEXT("sway: a sudden turn leaves the beam behind, never more than 6 degrees off, and back on the centre within a second at rest (LIGHT-EYE)"));
		// a steady turn to the right at 180 degrees a second: the beam trails to the left, bounded
		FSway Turn; double TY = 0, TP = 0, TMost = 0;
		for (int32 I = 0; I < 90; ++I) { SwayStep(Turn, I * 3.0, 0, 0, 0, H, I * H, Max, Lag, TY, TP); TMost = FMath::Max(TMost, FMath::Abs(TY)); }
		Check(TY < -1 && TMost <= Max + 1e-9, TEXT("sway: turning, the beam trails the view (its shadows swing) and stays within 6 degrees (LIGHT-EYE)"));
		// the same at 30 frames a second: the spring is as stable
		FSway Turn30; double T3Y = 0, T3P = 0;
		for (int32 I = 0; I < 45; ++I) SwayStep(Turn30, I * 6.0, 0, 0, 0, 1.0 / 30, I / 30.0, Max, Lag, T3Y, T3P);
		// and a slow turn, 30 degrees a second, off the edge: the spring itself, not the bound, decides the lag
		FSway Slow60, Slow30; double S6Y = 0, S6P = 0, S3Y = 0, S3P = 0;
		for (int32 I = 0; I < 90; ++I) SwayStep(Slow60, I * .5, 0, 0, 0, H, I * H, Max, Lag, S6Y, S6P);
		for (int32 I = 0; I < 45; ++I) SwayStep(Slow30, I * 1.0, 0, 0, 0, 1.0 / 30, I / 30.0, Max, Lag, S3Y, S3P);
		Check(FMath::Abs(T3Y - TY) < .1 && S6Y < -1 && S6Y > -Max && FMath::Abs(S3Y - S6Y) < .1,
			TEXT("sway: the same lag at 30 and 60 frames a second, at the edge and inside it (LIGHT-EYE)"));
		// walking straight on: a small bob; standing: none
		FSway Walk; double WY = 0, WP = 0, WMost = 0;
		for (int32 I = 0; I < 120; ++I) { SwayStep(Walk, 0, 0, 1.6, 0, H, I * H, Max, Lag, WY, WP); WMost = FMath::Max(WMost, FMath::Sqrt(WY * WY + WP * WP)); }
		FSway Stand; double SY = 0, SP = 0, SMost = 0;
		for (int32 I = 0; I < 120; ++I) { SwayStep(Stand, 0, 0, 0, 0, H, I * H, Max, Lag, SY, SP); SMost = FMath::Max(SMost, FMath::Abs(SY) + FMath::Abs(SP)); }
		Check(WMost > .1 && WMost < 1.5 && SMost == 0, TEXT("sway: a little bob walking (under 1.5 degrees), none standing still (LIGHT-EYE)"));
		// stress: a small tremor at rest, bounded
		FSway Fear; double FY = 0, FP = 0, FMost = 0;
		for (int32 I = 0; I < 240; ++I) { SwayStep(Fear, 0, 0, 0, 1, H, I * H, Max, Lag, FY, FP); FMost = FMath::Max(FMost, FMath::Sqrt(FY * FY + FP * FP)); }
		Check(FMost > .1 && FMost < 1.2, TEXT("sway: something near makes the hand tremble a little (under 1.2 degrees) (LIGHT-EYE)"));
		// a jump (a load, a teleport) or a bad step: taken as it is, the beam on the centre
		SwayStep(S, -170, 20, 0, 0, 2.0, 2, Max, Lag, Y, Pi);
		Check(Y == 0 && Pi == 0 && S.CamYaw == -170, TEXT("sway: after a jump the beam starts on the centre (LIGHT-EYE)"));
		// a camera cut (over 25 degrees in one frame) at a normal step: taken as it is, no swing
		FSway Cut; double CY = 0, CP = 0;
		SwayStep(Cut, 0, 0, 0, 0, H, 0, Max, Lag, CY, CP);
		SwayStep(Cut, 0, 0, 0, 0, H, H, Max, Lag, CY, CP);
		SwayStep(Cut, 40, 0, 0, 0, H, 2 * H, Max, Lag, CY, CP);
		const bool bCutOk = CY == 0 && CP == 0 && Cut.CamYaw == 40;
		SwayStep(Cut, 40, -30, 0, 0, H, 3 * H, Max, Lag, CY, CP);
		Check(bCutOk && CY == 0 && CP == 0 && Cut.CamPitch == -30, TEXT("sway: a camera cut or teleport is taken as it is, not swung through (LIGHT-EYE)"));
	}
	Check(TorchProfile(0, 0) > .9f && TorchProfile(0, 0) < 1.01f && TorchProfile(4.5f, 1) < .6f && TorchProfile(12, 2) < .3f && TorchProfile(20, 3) < .15f && TorchProfile(30, 0) < .005f,
		TEXT("the reflector's profile: full on the axis, half by 4.5 degrees, a dim spill gone by 30"));
	Check(NearGain(-1) == 1 && NearGain(3.5) == 1 && NearGain(8) == 1, TEXT("no surface or ordinary range retains the full native beam"));
	bool bNearLux = true;
	for (double D : { .5, 1.0, 2.0 }) bNearLux &= FMath::IsNearlyEqual(PEAK_CANDELAS * NearGain(D) / (D * D), PEAK_CANDELAS / (NEAR_METRES * NEAR_METRES), .00001);
	Check(bNearLux, TEXT("close surfaces target about 34 lux without altering the story intensity"));
	Check(NearGain(0) == MIN_NEAR_GAIN && NearGain(.5) < NearGain(1) && NearGain(1) < NearGain(3.5), TEXT("near compensation stays positive and rises continuously to full range"));
	const double Close = NearGain(1), First = FilterGain(1, Close, 1.0 / 60);
	Check(First > Close && First < 1 && FilterGain(Close, 1, 1.0 / 60) > Close && FilterGain(1, Close, 0) == 1, TEXT("temporal filter changes smoothly without overshoot or a zero-time jump"));
	double At30 = 1, At60 = 1;
	for (int32 I = 0; I < 30; ++I) At30 = FilterGain(At30, Close, 1.0 / 30);
	for (int32 I = 0; I < 60; ++I) At60 = FilterGain(At60, Close, 1.0 / 60);
	Check(FMath::IsNearlyEqual(At30, At60, .00001) && FMath::IsNearlyEqual(At60, Close, .00001), TEXT("near filtering converges equally at 30 and 60 fps"));
	{
		bool OnState = false, UvState = false;
		NextUvState(false, true, OnState, UvState);
		const bool bNoLampRejected = !OnState && !UvState;
		NextUvState(true, false, OnState, UvState);
		const bool bSwitchOffRejected = !OnState && !UvState;
		NextUvState(true, true, OnState, UvState);
		const bool bSnappedOn = OnState && UvState;
		NextUvState(true, true, OnState, UvState);
		const bool bFlippedOff = OnState && !UvState;
		Check(bNoLampRejected && bSwitchOffRejected && bSnappedOn && bFlippedOff,
			TEXT("D325 UV filter: snapping UV on lights an unlit lamp, flipping UV off leaves normal beam lit, disabled switch/missing lamp stays unchanged"));
	}
	return bOk;
}
