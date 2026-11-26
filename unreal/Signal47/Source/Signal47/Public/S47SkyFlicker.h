#pragma once

#include "CoreMinimal.h"

class AS47Web;
class UNiagaraComponent;
class UPrimitiveComponent;

// SKY-FLICKER-20261125 (Tom, 25 November, after 0.9.208: «Gjør mye mer ut av det, flimringen som når man ser lys fra fly om natta.
// Niagara skal jo være super vakkert med partikler osv og virkelig vise frem Unreal, men synes ikke det imponerer.» and a dark speck
// in the middle of every light). The strange lights and the sky lights get the character of lights on aircraft at night, all
// driven per frame from C++ on the systems already there, and one new layer (NS_S47_SkyFlare) when it is in the build:
//   the source     each light has a role: Steady (a nav light: its own colour, steady), Beacon (a red rotating beacon: a slow
//                  swell about once a second) or Strobe (the anti-collision strobe: a hard white double flash every 1.1 to 1.5 s).
//                  Only lights over the land have roles (FS47StrangeLights' Low kind without an owner's own tune, the sky
//                  formations); orbs, barn lights and mission lights stay Steady. The source also drives the point light.
//   the air        scintillation: a fast small twinkle of the brightness (and, low over the horizon, of the colour) that grows
//                  with distance and with the air mass (low elevation); a heat-shimmer wobble of a pixel or so. Neither touches
//                  the point light (the air is between the light and the eye, not between the light and the ground).
//   the flare      NS_S47_SkyFlare (Tools/atmos/import_skyflare.py): a soft breathing halo, a horizontal anamorphic streak and a
//                  short vertical one with a bloom pop on each flash, sparkles shed round the core (world space, so they stay
//                  in the air behind a moving light), and a faint ribbon trail when a light moves fast across the sky.
// The strobe rule (photosensitivity): never more than three flashes in any second; Calm flashes (bCalmFlash) takes the strobe and
// the beacon away (Steady), slows the twinkle under two swells a second and halves it. The star sky is never read or written.
//
// Switches, each 0 exactly the round-2 look (FX-LIFT-R2) for its part:
//   s47.fx.SkyFlicker   1 on: roles, scintillation and shimmer on every strange light and sky light; 0 none of this file's work.
//   s47.fx.SkyStrobe    strobe and beacon strength (0 to 2, 1).       s47.fx.SkyTwinkle  scintillation (0 to 2, 1).
//   s47.fx.SkyShimmer   heat-shimmer wobble (0 to 3, 1).              s47.fx.SkyFlare    1 the NS_S47_SkyFlare layer; 0 none.
//   s47.fx.SkyTrail     the trail's strength (0 to 2, 1).
//   s47.fx.FilmNoDepth  the dark speck: 1 a mesh kept only for the field camera's film (the low lights' spheres, the strike's
//                       segments) leaves the depth pass too while it is not drawn, so it no longer punches a hole of black sky
//                       through the glow in front of it; 0 as before (main pass off, depth pass on: the speck).
namespace S47SkyFlicker
{
	inline constexpr const TCHAR* FlarePath = TEXT("/Game/Signal47/FX/NS_S47_SkyFlare.NS_S47_SkyFlare");
	/** NS_S47_SkyFlare's User parameters (without "User."), as import_skyflare.py's FLARE_USERS. */
	SIGNAL47_API const TArray<FString>& FlareUsers();

	enum class ERole : uint8 { Steady, Beacon, Strobe };
	SIGNAL47_API const TCHAR* RoleName(ERole R);

	SIGNAL47_API bool On();
	SIGNAL47_API bool FlareOn();
	SIGNAL47_API bool FilmNoDepth();

	/** The gains, from the cvars (Knobs()) or set by hand in the self-test. All zero but On: Eval is the identity. */
	struct FKnobs { bool bOn = true; double Strobe = 1, Twinkle = 1, Shimmer = 1, Trail = 1; };
	SIGNAL47_API FKnobs Knobs();

	/** A light's role: Hint 0..2 when its owner knows (Steady, Beacon, Strobe), else from its colour (a red one is a beacon) and seed. */
	SIGNAL47_API ERole RoleOf(const FLinearColor& Color, int32 Seed, bool bAircraft, int32 Hint = -1);

	struct FFlick
	{
		double Bright = 1;   // on the glow's brightness: the source times the air
		double Source = 1;   // the source alone: on the point light
		double Flare = 0;    // 0 .. about 1.5: the flash (streaks, rays, bloom pop, sparkles)
		double Halo = 1;     // the halo's breath, .8 .. 1.5
		FLinearColor Tint = FLinearColor::White; // the colour's scintillation, each channel about one
		FVector2D Wobble = FVector2D::ZeroVector; // the heat shimmer, radians across (x) and up (y) the view
	};
	/** Pure. Time in seconds (held with the game), DistM from the eye, ElevDeg above the horizon. */
	SIGNAL47_API FFlick Eval(ERole Role, int32 Seed, double Time, double DistM, double ElevDeg, bool bCalm, const FKnobs& K);
	/** The strobe's and the beacon's pulse alone (0 .. ~1.5), for the self-test's flash count. */
	SIGNAL47_API double SourcePulse(ERole Role, int32 Seed, double Time);
	/** Degrees above the horizon of AtUE from EyeUE. */
	SIGNAL47_API double ElevationDeg(const FVector& EyeUE, const FVector& AtUE);
	/** The wobble as an offset in world cm at DistCm, across and up the view from the eye. */
	SIGNAL47_API FVector WobbleOffset(const FVector2D& Wobble, double DistCm, const FVector& EyeUE, const FVector& AtUE);

	/** The flare layer's size (cm) for a core of CoreCm at DistM: never under a few pixels' worth, so the streaks read far off. */
	SIGNAL47_API double FlareSizeCm(double CoreCm, double DistM);
	/** s47.look.SkyFlareFar (1): the flare reads at 1 to 3 km (size grows with distance) and shows faintly on lights that do not flash. */
	SIGNAL47_API bool FlareFar();
	/** The faint steady flare (0 with SkyFlareFar 0) for a light that never strobes, by distance. */
	SIGNAL47_API double SteadyFlare(double DistM);
	/** Sparkles a second for a flick, by quality (Low a third), none with Calm flashes' flashes (half). */
	SIGNAL47_API double SparkleRate(const FFlick& F, bool bLowFx, bool bCalm);
	/** The trail's ribbon spawn rate (per second) for a light crossing the sky at AngRadS (radians a second as seen from the eye),
	 *  0 below a slow drift (a hanging light leaves no trail). */
	SIGNAL47_API double TrailRate(double AngRadS, double Gain, bool bLowFx);

	/** A film-only mesh (drawn for the field camera only): its main pass and, with FilmNoDepth, its depth pass, to bShown. */
	SIGNAL47_API void FilmOnly(UPrimitiveComponent* C, bool bShown);

	/** -S47SelfTest (pure): the strobe rule, Calm, the roles, the twinkle's growth with distance, bounds, the identity when off. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// A pool of NS_S47_SkyFlare, one per light of its owner: Begin, Put for each light shown, End (what was not put goes off).
class SIGNAL47_API FS47SkyFlare
{
public:
	~FS47SkyFlare();
	/** False without the asset, -S47FxOff or s47.fx.SkyFlare 0 at the time (tried once per web). */
	bool Build(AS47Web* W, int32 Count, const TCHAR* Name);
	bool Ready() const { return bReady; }
	/** EyeUE: the camera this frame (the trail reads how fast each light crosses the sky from it). */
	void Begin(const FVector& EyeUE);
	/** AtUE: where the glow is drawn; SizeCm: the glow core's size there; DistM: the light's real distance; Time: the owner's clock. */
	void Put(int32 Slot, const FVector& AtUE, const FLinearColor& Color, double SizeCm, const S47SkyFlicker::FFlick& F, double DistM, double Time, bool bLowFx, bool bCalm);
	void End();
	void Hide();
	int32 ActiveFx() const;
private:
	struct FRig { TWeakObjectPtr<UNiagaraComponent> Fx; bool bUsed = false, bHad = false; FVector LastDir = FVector::ZeroVector; double LastT = 0, Ang = 0; };
	TArray<FRig> Rigs;
	TWeakObjectPtr<AS47Web> Web;
	FVector Eye = FVector::ZeroVector;
	bool bReady = false, bTried = false;
};
