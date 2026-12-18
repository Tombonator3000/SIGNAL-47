#pragma once

#include "CoreMinimal.h"

class AS47Web;
class US47Main;
class USceneComponent;
class UNiagaraComponent;
class UNiagaraSystem;

// NIAGARA-PASS-20261116 (Tom 16 November: «Vi må ha skikkelige Unreal Niagara-effekter»). Seven systems made by Tools/fx
// (import_storm.py, import_glow.py, import_ground.py; README there), in the S47Fx pattern: C++ owns state, time, light, counts
// and seeds, the system only draws. Every owner keeps what it drew before when the asset is absent or -S47FxOff is given.
//
// What each owner writes is built here as a list of User parameters (pure, so the self-test reads exactly what goes to the
// component) and applied with Apply. Users() is each system's contract, the same lists as the import scripts; check_contract.py
// in Tools/fx compares the two without the engine.
namespace S47FxPass
{
#if WITH_EDITOR && WITH_EDITORONLY_DATA
	void AuditRain(bool bFirst, UNiagaraSystem* Loaded);
#endif
	inline constexpr const TCHAR* Strike = TEXT("/Game/Signal47/FX/NS_S47_Strike.NS_S47_Strike");
	inline constexpr const TCHAR* Rain = TEXT("/Game/Signal47/FX/NS_S47_Rain.NS_S47_Rain");
	inline constexpr const TCHAR* Glow = TEXT("/Game/Signal47/FX/NS_S47_Glow.NS_S47_Glow");
	inline constexpr const TCHAR* BeamDust = TEXT("/Game/Signal47/FX/NS_S47_BeamDust.NS_S47_BeamDust");
	inline constexpr const TCHAR* Rift = TEXT("/Game/Signal47/FX/NS_S47_Rift.NS_S47_Rift");
	inline constexpr const TCHAR* DustDevil = TEXT("/Game/Signal47/FX/NS_S47_DustDevil.NS_S47_DustDevil");
	inline constexpr const TCHAR* Smoke = TEXT("/Game/Signal47/FX/NS_S47_Smoke.NS_S47_Smoke");
	// INVASION-20261116 (Tools/fx/import_invasion.py): the Cosmic one's light, and the craft over the arena between the waves.
	inline constexpr const TCHAR* Cosmic = TEXT("/Game/Signal47/FX/NS_S47_Cosmic.NS_S47_Cosmic");
	inline constexpr const TCHAR* Ufo = TEXT("/Game/Signal47/FX/NS_S47_Ufo.NS_S47_Ufo");

	// ---------- quality ----------
	// Low: the Low preset or reduced detail; Medium: reduced effects (the Medium preset); High: full effects.
	enum class ETier : uint8 { Low, Medium, High };
	SIGNAL47_API ETier TierOf(const FString& Quality, int32 Effects, int32 Detail);
	SIGNAL47_API ETier Tier(const US47Main* M);
	/** The share of a system's particles a tier draws: .35, .65, 1. */
	SIGNAL47_API double Share(ETier T);

	// ---------- making ----------
	/** The asset is there and ready (asked quietly once, then remembered); false with -S47FxOff. */
	SIGNAL47_API bool Has(const TCHAR* Path);
	/** Has, then S47Fx::Make (warmed, precached, deactivated), set to world rotation identity and scale one. Null otherwise. */
	SIGNAL47_API UNiagaraComponent* Make(AS47Web* W, USceneComponent* Parent, const TCHAR* Path, const TCHAR* Name);
	/** Each system's User parameters (without "User."), as the import script makes them. Empty for an unknown path. */
	SIGNAL47_API const TArray<FString>& Users(const TCHAR* Path);

	// ---------- the parameters ----------
	struct FParam
	{
		enum class EKind : uint8 { Float, Int, Vec3, Color };
		FName Name; EKind Kind = EKind::Float; FVector4 V = FVector4(0, 0, 0, 0);
	};
	using FParams = TArray<FParam>;
	SIGNAL47_API void Apply(UNiagaraComponent* C, const FParams& P);

	// The strike (S47StrikeField): Top is the cloud end in the component's frame (cm; the component at the foot, rotation identity).
	SIGNAL47_API int32 StrikeEmbers(ETier T, double Power, bool bCalm);
	SIGNAL47_API int32 StrikeSmoke(ETier T);
	SIGNAL47_API int32 StrikeBranches(ETier T, int32 Planned);
	/** The channel's ribbon width: a line of light a pixel or two wide at any distance (the old cylinders' rule, times the sheath). */
	SIGNAL47_API double StrikeWidthCm(double DistM, double Lit);
	SIGNAL47_API FParams StrikeStart(const FVector& TopLocalCm, uint32 Shape, int32 Branches, double Power, ETier T, bool bCalm);
	SIGNAL47_API FParams StrikeFrame(double Lit, double WidthCm);

	// The rain over the field round the player: streaks per second on the CPU (Low, Medium) or the GPU (High), and splashes.
	struct FRain { float Cpu = 0, Gpu = 0, Splash = 0; };
	SIGNAL47_API FRain RainRates(double RainK, ETier T);
	/** Fade (RAIN-INDOOR-20261124, S47RainCover): the streaks' tint times this, 0 gone .. 1 as before. */
	SIGNAL47_API FParams RainFrame(const FRain& R, const FVector& WindCmS, double Lit, double Fade = 1.0);
	/** RAIN-INDOOR-20261124: the box the streaks spawn in (half sizes, cm; the asset's default 2200, 2200, 1400), bounded. */
	SIGNAL47_API FParams RainBox(const FVector& ExtentCm);

	// A strange light's glow (NS_S47_Glow, FS47StrangeLights): the rays and motes on top of NS_S47_Orb's four parameters.
	SIGNAL47_API FParams GlowExtra(double Rays, double Motes, double Glint, bool bLowFx, bool bCalm);

	// Dust in a beam (the flashlight): K the lamp's strength 0..1, Sand the blowing sand 0..1.
	SIGNAL47_API FParams BeamFrame(double LengthCm, double RadiusCm, double K, double Sand, const FVector& WindCmS, ETier T, const FLinearColor& Light);

	// A figure coming or going (Happenings' shade and glimpse bodies).
	SIGNAL47_API FParams RiftFire(bool bAppear, double HeightCm, ETier T, bool bCalm);

	// The dust devil: Show 0..1 (its life), Spin rad/s.
	SIGNAL47_API FParams DevilFrame(double Show, double Spin, const FVector& LeanCm, ETier T);

	// Smoke and dust: the truck's exhaust and the dust it raises on dirt; a hurt transformer.
	struct FSmoke { float Rate = 0; FVector Velocity = FVector::ZeroVector; float Rise = 40, Spread = 30, Size = 30, Grow = 180, Life = 2.5f; FLinearColor Color = FLinearColor(.12f, .12f, .12f, .25f); };
	SIGNAL47_API FSmoke Exhaust(double SpeedMs, ETier T);
	SIGNAL47_API FSmoke Gravel(double SpeedMs, bool bLoose, const FVector& BackUE, ETier T);
	SIGNAL47_API FSmoke Transformer(bool bFault, ETier T);
	/** GENERATOR-20261120 (Tom: a little theatrical): SARO's standby diesel at its stack. Puff 0..1, a thick black puff (the catch, a
	 *  cough, the stall) fading as it falls; Running, the thin grey haze of a set at work; neither, none. */
	SIGNAL47_API FSmoke Diesel(double Puff, bool bRunning, ETier T);
	SIGNAL47_API FParams SmokeFrame(const FSmoke& S);

	// INVASION-20261116: the Cosmic one (Size its height in cm, Pulse 0..1 its breath, Strength 0 gone .. 1) and the craft (Radius
	// its rim in cm, Beam the beam's length to the ground in cm, BeamK 0..1, Spin radians, Sparks a second, Lights on the rim).
	SIGNAL47_API FParams CosmicFrame(double SizeCm, double Pulse, double Strength, ETier T, bool bCalm);
	SIGNAL47_API FParams UfoFrame(double RadiusCm, double BeamCm, double BeamK, double Spin, double Strength, ETier T, bool bCalm);

	/** -S47SelfTest: every list goes only to its system's parameters, the counts scale Low < Medium < High, zero is off. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
