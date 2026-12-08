#pragma once

#include "CoreMinimal.h"
#include "S47FxPass.h"

class AS47Web;
class UNiagaraComponent;
class UPointLightComponent;
class USpotLightComponent;
class FS47SkyFlare;

// FX-LIFT-SKY-20261125 (Tom, 25 November: «the drone lights look good, but all other UFOs and effects look lacking. Do we use Niagara
// and Lumen?»). The drone lights he likes are FS47StrangeLights: NS_S47_Glow (core, halo, slow rays, motes) and a real point light with
// volumetric scattering. The same building blocks, from the systems already in the build (S47FxPass; no new Niagara asset), on what
// drew only sprites, planes and emissive meshes until now. Each behind its own switch, 1 on, 0 exactly the old look:
//   s47.fx.SkyGlow       every sky light and formation light (FS47SkyVisitors: the high track, the formations and the crew's leaving and
//                        coming back, the eyes away, the sign): an NS_S47_Glow on each drawn point, sized from its sprite's core so it
//                        reads as the drone lights do at any distance, the sprite's core kept (and the whole sprite when the system is
//                        absent); near ones (under NearM) a weak shadowless point light with volumetric scattering. The star sky is not
//                        read or written.
//   s47.fx.UfoLift       the craft (FS47UfoPresentation: the highway UFO, the close passes, the abduction, the cow lift, the taken
//                        scene): NS_S47_Ufo at its belly (rim lights, the beam's column, sparks, dust), NS_S47_BeamDust in its cone, a
//                        light cone that shows in the volumetric fog (no shadow), a fill on the ground and the car for Lumen to bounce,
//                        and a kick of dust and sparks on arrival and leaving. The presentation's own shadowed ground light is the one
//                        shadow; with the lift Lumen bounces it.
//   s47.fx.BigNightLift  the big night's lights (S47BigNight DrawBig): NS_S47_Glow on its head, points, foot and flash, a hazed lamp at
//                        its foot when near, ground dust (NS_S47_Smoke) at its foot within sight.
// Volumetric fog is on in the game whenever the player's Fog setting is (S47Lighting: r.VolumetricFog follows Graphics.Fog, and the
// height fog is made with it on); a lifted effect never turns it on against that setting. While one is up and near it asks the fog
// owner to reach out to it (AskFogReach, read by AS47Web::UpdateNativeFog; s47.fx.FogReach 0 never asks).
namespace S47FxLift
{
	SIGNAL47_API bool SkyGlowOn();
	SIGNAL47_API bool UfoLiftOn();
	SIGNAL47_API bool BigNightLiftOn();
	/** F10's before/after: flips one of the three switches (by its name) and returns the new value; -1 for an unknown name. */
	SIGNAL47_API int32 Flip(const TCHAR* Cvar);

	inline constexpr double NearM = 300., NearFullM = 150., MotesM = 400.;
	/** NS_S47_Glow's User.Size kept under its fixed bounds (as FS47StrangeLights); the rest of a wanted size goes to the component's scale. */
	inline constexpr double MaxCoreCm = 360.;
	inline constexpr int32 MaxGlows = 12, MaxNearLights = 2;
	inline constexpr double NearCandela = 3000., MaxFogReachM = 320.;

	/** 1 within NearFullM, falling to 0 at NearM (and beyond). */
	SIGNAL47_API double NearK(double DistM);
	struct FGlow { double SizeCm = 0, Brightness = 0, Rays = 0, Motes = 0, Glint = 0; };
	/** A sky light's glow from its sprite: the core sprite's size (cm, at its distance), its brightest channel, its distance. */
	SIGNAL47_API bool SkyGlowKeepsSprite();
	SIGNAL47_API FGlow SkyGlow(double CoreSizeCm, double Lum, double DistM, bool bLowFx, bool bCalm);
	/** A wanted glow size split into User.Size (at most MaxCoreCm) and the component's scale (at least one). */
	SIGNAL47_API void SplitSize(double WantCm, double& OutSizeCm, double& OutScale);

	// The craft's cone: the volumetric light that makes the beam stand in the air. Fast craft give the temporal fog nothing to smear.
	struct FCone { double Candela = 0, Scatter = 0; };
	SIGNAL47_API FCone UfoCone(double BeamDistM, double Opacity, double Beam, double NearWhite, double SpeedMs, bool bLowFx, bool bFog);
	/** The arrival's and the leaving's kick, Since seconds after: 1 at once, gone in about four seconds; 0 before. */
	SIGNAL47_API double Kick(double Since);
	/** The dust under the craft: a little while the beam is down, a ring of it thrown up on a kick. */
	SIGNAL47_API S47FxPass::FSmoke UfoDust(double RadiusM, double KickK, double Beam, S47FxPass::ETier T, const FLinearColor& Light);
	/** The dust at the big night's foot, Near 0..1 (how near the eye is), FootK its ground light. */
	SIGNAL47_API S47FxPass::FSmoke BigDust(double Near, double FootK, S47FxPass::ETier T, const FLinearColor& Light);

	/** A lifted effect up and DistM from the eye: the volumetric fog should reach it (bounded by MaxFogReachM). Each frame while wanted. */
	SIGNAL47_API void AskFogReach(double DistM);
	/** The reach asked in the last few frames, cm; 0 when nobody asked (or s47.fx.FogReach 0). */
	SIGNAL47_API float FogReachCm();

	/** -S47SelfTest: the pure rules. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// A pool of NS_S47_Glow and a few near point lights, put each frame: Begin, Put for each light shown, End (what was not put goes dark).
class SIGNAL47_API FS47FxGlowPool
{
public:
	~FS47FxGlowPool();
	/** False without NS_S47_Glow (or with -S47FxOff): the owner draws as before. Tried once per web. */
	bool Build(AS47Web* W, int32 Count, int32 Lights, const TCHAR* Name);
	bool Ready() const { return bReady; }
	int32 Num() const { return Rigs.Num(); }
	void Begin();
	/** SKY-FLICKER-20261125 (S47SkyFlicker.h): before Begin, each frame, by an owner whose lights are lights in the sky (the sky
	 *  formations; not the big night). On: each Put gets its role (from its colour and slot), the air's twinkle and shimmer, and the
	 *  NS_S47_SkyFlare layer when it is in the build. Off (or s47.fx.SkyFlicker 0): Put as before. */
	void SetFlicker(bool bOn, double Time, const FVector& EyeUE);
	/** LampK: the near point light's strength (times NearCandela), 0 for none; it is lit only for the nearest few. */
	void Put(int32 Slot, const FVector& AtUE, const FLinearColor& Color, const S47FxLift::FGlow& G, double Phase, double DistM, double LampK, bool bLowFx, bool bCalm);
	void End();
	void Hide();
	int32 ActiveFx() const;
	int32 LitLights() const;
private:
	struct FRig { TWeakObjectPtr<UNiagaraComponent> Fx; bool bUsed = false; };
	struct FWant { FVector At = FVector::ZeroVector; FLinearColor Color = FLinearColor::White; double Dist = 0, K = 0; };
	TArray<FRig> Rigs;
	TArray<TWeakObjectPtr<UPointLightComponent>> Lamps;
	TSharedPtr<FS47SkyFlare> Flare; // SKY-FLICKER-20261125
	bool bFlicker = false;
	double FlickTime = 0;
	FVector FlickEye = FVector::ZeroVector;
	TArray<FWant> Wants;
	TWeakObjectPtr<AS47Web> Web;
	bool bReady = false, bTried = false;
};

// The craft's lift (s47.fx.UfoLift), driven by FS47UfoPresentation::Show with what it already decided.
class SIGNAL47_API FS47FxUfoLift
{
public:
	struct FFrame
	{
		FVector BellyUE = FVector::ZeroVector, GroundUE = FVector::ZeroVector, EyeUE = FVector::ZeroVector;
		double WidthM = 8, RadiusM = 4, OuterDeg = 10, Opacity = 0, Beam = 0, NearWhite = 0, Seconds = 0;
		FLinearColor Light = FLinearColor::White, Lamp = FLinearColor::White;
		bool bLowFx = false, bCalm = false, bFog = true;
		// TAKE-FX (S47MidnightTakeFx.h): a beam inside a room: no rim lights on the craft, and none of the shadowless lights or the fog
		// pocket that would reach through the walls (the cone, the bounce, the air); the column, its sparks and dust stay. False: as before.
		bool bIndoor = false;
		S47FxPass::ETier Tier = S47FxPass::ETier::High;
	};
	~FS47FxUfoLift();
	/** Suffix (TAKE-FX): appended to the component names, so a second rig on the same web never takes another's; null: the old names. */
	bool Build(AS47Web* W, const TCHAR* Suffix = nullptr);
	void Frame(const FFrame& F);
	void Hide();
	bool Shown() const { return bShown; }
	int32 ActiveFx() const;
	double ConeScatter() const { return LastScatter; }
private:
	TWeakObjectPtr<AS47Web> Web;
	TWeakObjectPtr<UNiagaraComponent> Craft, Dust, Kicked;
	TWeakObjectPtr<USpotLightComponent> Cone;
	TWeakObjectPtr<UPointLightComponent> Bounce;
	TWeakObjectPtr<class ULocalFogVolumeComponent> Air; // FX-LIFT-R2: the air the cone shows in
	bool bReady = false, bTried = false, bCraftUfo = false, bShown = false, bHad = false;
	double LastOpacity = 0, LastBeam = 0, KickAt = -1e9, Speed = 0, LastScatter = 0, LastSeconds = -1;
	FVector LastBelly = FVector::ZeroVector;
};
