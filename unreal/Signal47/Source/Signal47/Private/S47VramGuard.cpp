#include "S47VramGuard.h"

#include "ContentStreaming.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "RenderTimer.h"
#include "RHIStats.h"
#include "UnrealClient.h"
#include <atomic>

DEFINE_LOG_CATEGORY_STATIC(LogS47Vram, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CvVramGuard(TEXT("s47.display.VramGuard"), 1,
		TEXT("VRAM-GUARD-20261123: 1 on: each graphics level's big GPU users are capped only when it would not fit the driver's video memory budget, ")
		TEXT("and a level that still does not fit runs as the next preset that does (logged, and said on the Graphics tab; the choice is kept). ")
		TEXT("Automated runs only log it. 0 off: the 0.9.185 values. 2 on in automated runs too. Read at the start and at each graphics or display change."));

	TAutoConsoleVariable<int32> CvSessionReserve(TEXT("s47.display.VramSessionReserve"), 800,
		TEXT("VRAM-GUARD-20261124: MB a graphics level heavier than High must have in hand, beside the 7 % margin, for what a session adds after ")
		TEXT("the start (24 Nov: Ultra with every cap stood at 6236 MB five seconds into play and met the 7017 MB budget 25 minutes later). ")
		TEXT("Default 800: on a 10 GB card at 2560x1440 Ultra runs as High, said in the log and on the Graphics tab. 0: as before (a level that ")
		TEXT("fits with caps and nothing in hand runs). High and lighter levels are judged as before either way. Read at each graphics or display change."));
	TAutoConsoleVariable<int32> CvPressure(TEXT("s47.display.VramPressure"), 1,
		TEXT("VRAM-GUARD-20261124: 1: while playing, when the driver refuses a device-memory allocation, memory falls back to the host, or under ")
		TEXT("256 MB of the budget are free, the texture pool follows the streamer's measured demand (x1.3 + 64 MB, at least 400 MB, never over the ")
		TEXT("level's pool) and the ray geometry pool goes to 400 MB, until the next graphics change. Checked with each s47.display.VramLog line. 0: as before."));
	TAutoConsoleVariable<int32> CvVramLog(TEXT("s47.display.VramLog"), 60,
		TEXT("VRAM-GUARD-20261124: seconds of play between two 'S47: vram:' lines (fps, GPU ms, video memory used and budget, texture pool and demand, ")
		TEXT("shadow page pool and its overflows, allocation failures since the last line). 0: off (and with it the pressure step)."));
	TAutoConsoleVariable<int32> CvEarly(TEXT("s47.display.VramEarly"), 640,
		TEXT("TOWN-VRAM-20261124: MB of the video memory budget. Every two seconds of play, and at once when the area changes, the free part is read; ")
		TEXT("under this the texture pool goes to the streamer's measured demand (mips it only kept go, none it wants) and the ray geometry pool to ")
		TEXT("400 MB, then the texture pool steps down 50 MB a check to the level's floor while memory stays short; the minute's line gives it back ")
		TEXT("once this and 200 MB more are free. Default 640 (24 Nov: 537 MB free at the gas station, 11 MB 17 s later, 15 allocations refused). ")
		TEXT("0: as before (looked at with each line only, under 256 MB). Needs s47.display.VramPressure 1 and VramLog over 0."));
	TAutoConsoleVariable<int32> CvLogArea(TEXT("s47.display.VramLogArea"), 1,
		TEXT("TOWN-VRAM-20261124: 1: the 'S47: vram:' line names the area (saro, road, diner...), the place and the share of the line spent in the ")
		TEXT("truck, and an area change closes the line after 5 s at least, so a line is one place. 0: the line as in 0.9.201."));

	// The model, in MB, anchored to the Vulkan memory dump at Tom's crash (23 Nov, 0.9.185, SARO, 2560x1440). Every term is an upper
	// estimate: the guard is there so the game never meets the budget's wall.
	// The dump came at the heap's peak of the whole session (Peak = Total, 6094 MB with 526 MB of it free inside UE's own blocks), after
	// 14 minutes of High at its 0.9.185 values with no failed allocation and with Ultra's first parts on top: 5568 MB in use, 1850 MB of
	// buffers and 3718 MB of images, and the driver counted 5573 MB for the game against its 6243 MB budget. (Review of 4137b6d55: the
	// first model put High alone at 6272 MB, above that whole peak, and capped High on Tom's card although it fits.) So:
	// - every buffer the game had, the ray-tracing geometry with them, came to 1850 MB: the scene's buffers (vertex, index, storage,
	//   Nanite's 512 MB page pool and root pages, uniform and descriptor buffers) are those 1850 less the 470 MB of referenced ray
	//   geometry, which the ray term counts with its pool (the first model's per-kind sum, 1736 MB beside the ray pool, counted it twice);
	// - textures that are not streamed or are made at run time 800 (the dump's images other than render targets, 2017 MB, less the
	//   1229 MB the streamer held);
	// - nothing on top for the driver: its own count for the game was the dump's in-use memory to 5 MB (the first model added 250).
	constexpr int32 SceneMB = (1850 - 470) + 800;
	constexpr double RefPixels = 2560. * 1440.;
	constexpr double StreamedDemandMB = 1229.;   // streamed textures wanted at 2560x1440 without a mip bias (the probe at 08:16:13)
	constexpr double PoolOvershoot = 1.23;       // the streamer held 1229 MiB against its 1000 MB pool
	constexpr int32 RayGeometryReferencedMB = 470; // geometry in the ray-tracing scene, resident whatever the pool (471 MB measured)
	constexpr int32 HitLightingMB = 200;         // Lumen Ultra reflections' hit-lighting pipelines (driver memory)
	constexpr double ShadowPageMB = 0.125 + 85.34 / 2048.; // two 64 KiB slices a page, and the HZB (85.34 MiB at 2048 pages)
	constexpr int32 MarginMinMB = 300;           // the budget less 7 %, at least 300 MB: estimate error, growth over a session
	constexpr int32 MarginPercent = 7;

	double MB(double Pixels, double Bytes) { return Pixels * Bytes / (1024. * 1024.); }

	bool HardwareRays(const FS47GraphicsSettings& G) { return G.bHardwareRayTracing && G.IndirectLighting > 0; }

	int32 TextureFloor(int32 Textures) { return Textures >= 3 ? 700 : Textures == 2 ? 600 : Textures == 1 ? 500 : 400; }

	double StreamedDemand(const FS47GraphicsSettings& G, FIntPoint Output)
	{
		// the mip bias (S47Lighting: 2, 1, 0, 0) takes the top mips away: about .45 of the demand at bias 1, .2 at bias 2
		const double Bias = G.Textures >= 2 ? 1. : G.Textures == 1 ? .45 : .2;
		return StreamedDemandMB * Bias * FMath::Sqrt(FMath::Max(1., double(Output.X) * Output.Y) / RefPixels);
	}
	double TextureTerm(const FS47GraphicsSettings& G, FIntPoint Output, int32 PoolMB)
	{
		return FMath::Min(StreamedDemand(G, Output), PoolOvershoot * PoolMB);
	}

	struct FParts
	{
		double Scene = 0, Textures = 0, Rays = 0, Shadows = 0, Lumen = 0, Reflections = 0, Tsr = 0, Internal = 0, Output = 0, Transient = 0, Fog = 0, Clouds = 0;
		double Total() const { return Scene + Textures + Rays + Shadows + Lumen + Reflections + Tsr + Internal + Output + Transient + Fog + Clouds; }
	};

	FParts Parts(const FS47GraphicsSettings& G, FIntPoint OutputSize, const FS47VramPlan& P)
	{
		FParts R;
		const double Out = FMath::Max(1., double(OutputSize.X) * OutputSize.Y);
		const double Scale = G.RenderScale / 100.;
		const double In = Out * Scale * Scale;
		const int32 Reflection = G.ResolvedReflections();
		R.Scene = SceneMB;
		R.Textures = TextureTerm(G, OutputSize, P.TexturePoolMB);
		// the ray-tracing geometry: the referenced set is resident whatever the pool; with no hardware tracing the pool still keeps up to 400 MB
		R.Rays = HardwareRays(G) ? FMath::Max(P.RayGeometryPoolMB, RayGeometryReferencedMB) + (Reflection >= 3 ? HitLightingMB : 0) : 400.;
		R.Shadows = G.Shadows > 0 ? P.ShadowPages * ShadowPageMB : 0.;
		// the surface cache's layers, about 19 bytes a texel (3584: about 240 MB in the dump), the radiance cache (probe 16: 20 MiB,
		// probe 32: 72 MiB) and the rest of the Lumen scene
		R.Lumen = G.IndirectLighting > 0 ? MB(double(P.LumenAtlas) * P.LumenAtlas, 19.) + (G.IndirectLighting >= 2 ? 72. : 20.) + 60. : 0.;
		// GRAPHICS-MAX-20261203, indirect lighting MAX (the cinematic group): screen probes every 8 pixels with 16x16 octahedra (four times
		// Epic's probes, each four times the texels: about 48 bytes an internal pixel for radiance, hit distance and history), a larger
		// radiance cache budget, and the Lumen scene at detail 2 and 400 m (more cards and their pages): upper estimates
		if (G.IndirectLighting >= 3) R.Lumen += MB(In, 48.) + 60. + 120.;
		// (reflections MAX: full-resolution traces like Ultra, with rough surfaces traced as well and the Epic group's reconstruction)
		R.Reflections = Reflection >= 2 ? MB(In, 8. * 3. * (Reflection == 4 ? 1.5 : Reflection == 3 ? 1. : .25)) : Reflection == 1 ? MB(In, 16.) : 0.;
		// TSR's history is at the output size times its own percentage, about 20 bytes a pixel (230 + 60 MB at 200 % in the dump)
		R.Tsr = MB(Out * (P.TsrHistoryPercent / 100.) * (P.TsrHistoryPercent / 100.), 20.);
		R.Internal = MB(In, G.IndirectLighting > 0 ? 60. : 35.);
		R.Output = MB(Out, 30.);
		// RDG's transient heaps, 128 MB each: five at High 60 % (640 MB), about nine at Ultra 100 %
		// (GRAPHICS-MAX-20261203: the MAX tiers' finer probes, shadow and fog passes take about 40 bytes an internal pixel more; MegaLights,
		// the experimental switch, its sample and resolve targets about 48)
		const double Transient = (G.IndirectLighting > 0 ? 380. + MB(In, 190.) : 300. + MB(In, 150.))
			+ (G.Shadows >= 4 || G.IndirectLighting >= 3 || Reflection >= 4 ? MB(In, 40.) : 0.) + (G.bMegaLights ? MB(In, 48.) : 0.);
		R.Transient = FMath::CeilToDouble(Transient / 128.) * 128.;
		if (G.Fog > 0)
		{
			// (GRAPHICS-MAX-20261203: shadows MAX makes the grid finer, as S47Lighting sets it: 6 px and 128 slices at High, 12 and 96 at Standard)
			const bool bMax = G.Shadows >= 4;
			const double Px = G.Fog == 2 ? (bMax ? 6. : 8.) : (bMax ? 12. : 16.), Z = G.Fog == 2 ? (bMax ? 128. : 96.) : (bMax ? 96. : 64.);
			R.Fog = MB(FMath::CeilToDouble(OutputSize.X * Scale / Px) * FMath::CeilToDouble(OutputSize.Y * Scale / Px) * Z, 40.);
		}
		R.Clouds = G.Clouds > 0 ? 50. : 0.;
		return R;
	}

	// The parts a change makes again at a new size: the old ones stay resident for a few frames while the new are made (the 08:17:45
	// crash had High's VSM pool, Lumen atlases and targets still in memory). Parts that only appear or go cost nothing extra.
	// (Plan counts it only for a move to a heavier level: a level that ran fit, and a lighter one is no reason to hold back.)
	int32 SwitchShare(const FS47VramRunning& Before, const FS47GraphicsSettings& G, FIntPoint Output, const FS47VramPlan& P)
	{
		FS47GraphicsSettings B = Before.Settings; B.Normalize();
		const FParts Old = Parts(B, Before.Output, Before.Plan);
		const auto Pixels = [](FIntPoint O, int32 Scale) { return int64(O.X) * O.Y * Scale * Scale; };
		double Share = 0;
		if (B.Shadows > 0 && G.Shadows > 0 && Before.Plan.ShadowPages != P.ShadowPages) Share += Old.Shadows;
		if (B.IndirectLighting > 0 && G.IndirectLighting > 0 && (Before.Plan.LumenAtlas != P.LumenAtlas || B.IndirectLighting != G.IndirectLighting)) Share += Old.Lumen;
		if (Before.Output != Output || Before.Plan.TsrHistoryPercent != P.TsrHistoryPercent) Share += Old.Tsr;
		if (Pixels(Before.Output, B.RenderScale) != Pixels(Output, G.RenderScale)) Share += Old.Internal + Old.Reflections + Old.Fog;
		else if (B.Fog > 0 && G.Fog > 0 && B.Fog != G.Fog) Share += Old.Fog;
		if (Before.Output != Output) Share += Old.Output;
		return FMath::CeilToInt32(Share);
	}

	int32 RunningMB(const FS47VramRunning& R) { return S47VramGuard::EstimateMB(R.Settings, R.Output, R.Plan); }

	// the decision from the switch's point of view (Before: what runs now; null: steady state, a cold start)
	FS47VramDecision DecideFrom(const FS47GraphicsSettings& InChosen, FIntPoint Output, int32 BudgetMB, const FS47VramRunning* Before, int32 Reserve)
	{
		using namespace S47VramGuard;
		FS47VramDecision D;
		D.Chosen = InChosen; D.Chosen.Normalize();
		D.Applied = D.Chosen; D.Output = Output; D.BudgetMB = BudgetMB;
		const int32 Usable = UsableMB(BudgetMB);
		D.Plan = D.ChosenPlan = Plan(D.Chosen, Output, Usable, Before, Reserve);
		if (D.Plan.bFits) return D;
		// the presets no heavier than the chosen level at its lightest, from the top down: the first that fits runs
		const int32 Lightest = Plan(D.Chosen, Output, 1, nullptr).EstimateMB;
		// (GRAPHICS-MAX-20261203: MAX first, so a MAX that does not fit runs as Ultra where Ultra fits: "MAX, RUNS AS ULTRA"; the
		// experimental MegaLights switch goes with the choice to the preset that runs, and the estimate counts it. The 1986 film look
		// goes with it too: a taste, not a cost (it never makes a preset Custom); before, the lighter preset ran without it. Mirror
		// quality is a cost the presets set, so the lighter preset's own runs.)
		for (const TCHAR* Id : { TEXT("max"), TEXT("ultra"), TEXT("high"), TEXT("medium"), TEXT("low"), TEXT("verylow") })
		{
			FS47GraphicsSettings Next = FS47GraphicsSettings::ForPreset(Id); Next.bMegaLights = D.Chosen.bMegaLights; Next.Look86 = D.Chosen.Look86;
			if (Next == D.Chosen || Plan(Next, Output, 1, nullptr).EstimateMB > Lightest) continue;
			const FS47VramPlan P = Plan(Next, Output, Usable, Before, Reserve);
			if (P.bFits) { D.Applied = Next; D.Plan = P; D.bClamped = true; return D; }
		}
		// nothing fits: the lightest preset with every cap, if it is lighter than the choice
		FS47GraphicsSettings VeryLow = FS47GraphicsSettings::ForPreset(TEXT("verylow")); VeryLow.bMegaLights = D.Chosen.bMegaLights; VeryLow.Look86 = D.Chosen.Look86;
		if (VeryLow != D.Chosen && Plan(VeryLow, Output, 1, nullptr).EstimateMB < Lightest)
		{
			D.Applied = VeryLow; D.Plan = Plan(VeryLow, Output, Usable, Before, Reserve); D.bClamped = true;
		}
		return D;
	}
}

FString FS47VramPlan::CapText() const
{
	// the retention pool keeps unreferenced geometry only: what the frame references stays resident above it (RayTracingGeometryManager
	// evicts only unreferenced geometry), so a 400 MB pool holds about 470 MB in SARO; the line says what it holds in effect
	const FString Ray = RayResidentMB > RayGeometryPoolMB ? FString::Printf(TEXT("ray geometry %d MB (about %d MB resident: the referenced geometry stays)"), RayGeometryPoolMB, RayResidentMB)
		: FString::Printf(TEXT("ray geometry %d MB"), RayGeometryPoolMB);
	return FString::Printf(TEXT("texture pool %d MB, %s, shadow pages %d, Lumen atlas %d, TSR history %d%%"),
		TexturePoolMB, *Ray, ShadowPages, LumenAtlas, TsrHistoryPercent);
}

int32 S47VramGuard::UsableMB(int32 BudgetMB)
{
	return BudgetMB <= 0 ? 0 : FMath::Max(1, BudgetMB - FMath::Max(MarginMinMB, BudgetMB * MarginPercent / 100));
}

int32 S47VramGuard::EstimateMB(const FS47GraphicsSettings& In, FIntPoint Output, const FS47VramPlan& P)
{
	FS47GraphicsSettings G = In; G.Normalize();
	return FMath::CeilToInt32(Parts(G, Output, P).Total());
}

FS47VramPlan S47VramGuard::Legacy(const FS47GraphicsSettings& In, bool bWideRayPool, int32 TextureGroup)
{
	// 0.9.185: the engine's texture group (BaseScalability: 400, 600, 800, 1000, cinematic 3000), the wide ray pool on a card of 8 GB
	// or more at High with hardware tracing, 4096 shadow pages for Ultra shadows and 2048 otherwise, the GI group's surface cache
	// (sg.GlobalIlluminationQuality = indirect + 1: 2048, 3584, 4096) and the AA group's TSR history (200 % only at 3)
	FS47GraphicsSettings G = In; G.Normalize();
	FS47VramPlan P;
	P.TexturePoolMB = TextureGroup <= 0 ? 400 : TextureGroup == 1 ? 600 : TextureGroup == 2 ? 800 : TextureGroup == 3 ? 1000 : 3000;
	P.RayGeometryPoolMB = bWideRayPool ? 640 : 400;
	// (GRAPHICS-MAX-20261203: shadows MAX 6144 pages, for local lights half a level finer than Ultra's; the cinematic group's own 8192
	// would take 1.3 GB; indirect lighting MAX keeps Ultra's 4096 atlas)
	P.ShadowPages = G.Shadows >= 4 ? 6144 : G.Shadows == 3 ? 4096 : 2048;
	P.LumenAtlas = G.IndirectLighting >= 2 ? 4096 : G.IndirectLighting == 1 ? 3584 : 2048;
	P.TsrHistoryPercent = G.AntiAliasing >= 3 ? 200 : 100;
	P.bLegacy = true;
	return P;
}

FS47VramPlan S47VramGuard::Plan(const FS47GraphicsSettings& In, FIntPoint Output, int32 Usable, const FS47VramRunning* Before, int32 SessionReserveMB)
{
	FS47GraphicsSettings G = In; G.Normalize();
	// the level as it was, with the wide ray pool wherever High's hardware tracing runs: the budget decides it now, not the card's size
	FS47VramPlan P = Legacy(G, G.Detail >= 1 && HardwareRays(G));
	P.UsableMB = FMath::Max(0, Usable);
	P.bLegacy = P.UsableMB <= 0;
	// VRAM-GUARD-20261124: a level heavier than High (at its 0.9.185 values, at this size) must fit with the session reserve in hand as
	// well. The last cap below sizes the texture pool to what is left, so a capped level "fits" with nothing to spare by construction:
	// on 24 Nov Ultra ran so at 6609 of 6617 MB usable and met the budget 25 minutes into the session. High and lighter levels are
	// judged as before: the log has no failure under them (14 minutes of High on 23 Nov, none).
	if (SessionReserveMB > 0 && !P.bLegacy)
	{
		const FS47GraphicsSettings High = FS47GraphicsSettings::ForPreset(TEXT("high"));
		if (EstimateMB(G, Output, P) > EstimateMB(High, Output, Legacy(High, true))) P.ReserveMB = SessionReserveMB;
	}
	// Review of 4137b6d55: the switch share only for a move to a heavier level than the one running (at its values, at this size).
	// The level that runs fit; a lighter one keeps less of everything, and counting the old level's parts against it pushed a move
	// down (Ultra to High) further down still.
	if (Before && EstimateMB(G, Output, P) <= RunningMB(*Before)) Before = nullptr;
	auto Measure = [&]
	{
		P.RayResidentMB = HardwareRays(G) ? FMath::Max(P.RayGeometryPoolMB, RayGeometryReferencedMB) : 0;
		P.EstimateMB = EstimateMB(G, Output, P);
		P.SwitchMB = Before ? SwitchShare(*Before, G, Output, P) : 0;
		P.bFits = P.UsableMB <= 0 || P.NeedMB() + P.ReserveMB <= P.UsableMB;
	};
	Measure();
	if (P.bLegacy) return P;
	// the caps, the least visible first, each only while the level is still over
	if (!P.bFits && P.RayGeometryPoolMB > 400) { P.RayGeometryPoolMB = 400; ++P.Caps; Measure(); }        // only unreferenced geometry goes
	if (!P.bFits && P.TsrHistoryPercent > 150) { P.TsrHistoryPercent = 150; ++P.Caps; Measure(); }      // Ultra AA: 150 % of 200 %
	if (!P.bFits && G.IndirectLighting > 0 && P.LumenAtlas > 3072) { P.LumenAtlas -= 512; ++P.Caps; Measure(); } // 4096 -> 3584, 3584 -> 3072
	if (!P.bFits && G.Shadows > 0 && P.ShadowPages > 4096) { P.ShadowPages = 4096; ++P.Caps; Measure(); }  // GRAPHICS-MAX-20261203: MAX shadows 4096 of 6144 first
	if (!P.bFits && G.Shadows > 0 && P.ShadowPages > 3072) { P.ShadowPages = 3072; ++P.Caps; Measure(); }  // Ultra shadows: 3072 of 4096
	if (!P.bFits)
	{
		// the streamed textures take what is left, down to the level's floor (textures soften a mip on the far side of the pool)
		const double Room = P.UsableMB - P.ReserveMB - (P.NeedMB() - TextureTerm(G, Output, P.TexturePoolMB));
		const int32 Pool = FMath::Clamp(int32(Room / PoolOvershoot) / 10 * 10, TextureFloor(G.Textures), P.TexturePoolMB);
		if (Pool < P.TexturePoolMB) { P.TexturePoolMB = Pool; ++P.Caps; Measure(); }
	}
	return P;
}

FS47VramDecision S47VramGuard::Decide(const FS47GraphicsSettings& InChosen, FIntPoint Output, int32 BudgetMB, const FS47VramRunning* Before, int32 SessionReserveMB)
{
	FS47VramDecision D = DecideFrom(InChosen, Output, BudgetMB, Before, SessionReserveMB);
	// held lighter (a lighter preset, or caps) only because of the switch's share: in steady state the choice runs fuller, and the
	// guard checks it again once the old level's parts are gone (Settle)
	if (Before && (D.bClamped || D.Plan.Caps > 0 || !D.Plan.bFits))
	{
		const FS47VramDecision Steady = DecideFrom(InChosen, Output, BudgetMB, nullptr, SessionReserveMB);
		D.bSwitchOnly = Steady.Plan.bFits && EstimateMB(Steady.Applied, Output, Steady.Plan) > EstimateMB(D.Applied, Output, D.Plan);
	}
	return D;
}

bool S47VramGuard::MovesUp(const FS47VramDecision& D, const FS47VramRunning& Running)
{
	return D.Plan.bFits && !D.Plan.bLegacy && EstimateMB(D.Applied, D.Output, D.Plan) > RunningMB(Running);
}

FString S47VramGuard::LevelName(const FS47GraphicsSettings& G)
{
	const FString Id = G.PresetId();
	return Id == TEXT("verylow") ? FString(TEXT("VERY LOW")) : Id.ToUpper();
}

FString S47VramGuard::AppliedPreset(const FString& Asked, int32 FreeMB, int32 TotalMB, FIntPoint Output, int32 SessionReserveMB)
{
	// (the budget as the engine part reads it: what the driver has free for the game, never over the card's own memory)
	const int32 Budget = TotalMB > 0 ? FMath::Min(FreeMB, TotalMB) : FreeMB;
	return Decide(FS47GraphicsSettings::ForPreset(Asked), Output, Budget, nullptr, SessionReserveMB).Applied.PresetId();
}

FString S47VramGuard::QualityLine(const FS47VramDecision& D, int32 TotalMB)
{
	return FString::Printf(TEXT("S47: quality: %s asked, %s applied: %.1f GB free of %.1f"), *LevelName(D.Chosen), *LevelName(D.Applied), D.BudgetMB / 1024., TotalMB / 1024.);
}

bool S47VramGuard::Pressure(int32 UsedMB, int32 BudgetMB, int32 Failures, int32 DemotedGrowthMB)
{
	// 256 MB: two of RDG's 128 MB transient heaps, the size 88 of 24 Nov's 405 refused allocations asked for
	return Failures > 0 || DemotedGrowthMB > 0 || (BudgetMB > 0 && BudgetMB - UsedMB < 256);
}

int32 S47VramGuard::PressurePoolMB(int32 WantedMB, int32 PlanPoolMB)
{
	const int32 Want = (FMath::Max(0, WantedMB) * 13 / 10 + 64 + 9) / 10 * 10;
	return FMath::Min(PlanPoolMB, FMath::Max(400, Want));
}

bool S47VramGuard::Early(int32 UsedMB, int32 BudgetMB, int32 EarlyMB)
{
	return EarlyMB > 0 && BudgetMB > 0 && BudgetMB - UsedMB < EarlyMB;
}

int32 S47VramGuard::EarlyPoolMB(int32 PoolMB, int32 WantedMB, int32 PlanPoolMB, int32 FloorMB)
{
	// what the demand asks is free of cost in the picture: the streamer only kept the rest (TryKeepMips). Below it the far and the
	// hidden textures lose a mip first (TryDropMips drops from the lowest priority), so that part goes a step at a time.
	const int32 Demand = PressurePoolMB(WantedMB, PlanPoolMB);
	if (Demand < PoolMB) return Demand;
	const int32 Floor = FMath::Min(FloorMB, PlanPoolMB);
	return PoolMB <= Floor ? PoolMB : FMath::Max(Floor, PoolMB - 50);
}

int32 S47VramGuard::LinePoolMB(int32 PoolMB, int32 WantedMB, int32 PlanPoolMB, int32 FreeMB, int32 EarlyMB)
{
	const int32 Demand = PressurePoolMB(WantedMB, PlanPoolMB);
	return EarlyMB > 0 && FreeMB < EarlyMB + 200 ? FMath::Min(Demand, PoolMB) : Demand;
}

int32 S47VramGuard::GrowPoolMB(int32 PoolMB, int32 WantedMB, int32 PlanPoolMB, int32 FreeMB)
{
	if (FreeMB <= 700 || WantedMB * 100 <= PoolMB * 85) return PoolMB;
	return FMath::Max(PoolMB, PressurePoolMB(WantedMB, PlanPoolMB));
}

FString S47VramGuard::WatchHead(double Seconds, bool bArea, const FString& Area, double X, double Z, int32 Frames, int32 DrivingFrames)
{
	if (!bArea) return FString::Printf(TEXT("S47: vram: %.0f s:"), Seconds);
	return FString::Printf(TEXT("S47: vram: %.0f s at %s (%.0f %.0f), %d %% driving:"), Seconds, Area.IsEmpty() ? TEXT("?") : *Area, X, Z,
		Frames > 0 ? FMath::RoundToInt32(100. * DrivingFrames / Frames) : 0);
}

FString S47VramGuard::NoticeText(const FS47VramDecision& D)
{
	const double Margin = FMath::Max(0, D.BudgetMB - UsableMB(D.BudgetMB));
	if (!D.bClamped && !D.Plan.bLegacy && !D.Plan.bFits)
		return FString::Printf(TEXT("Video memory: %s needs about %.1f GB at %dx%d, and the graphics card has %.1f GB free for the game. Closing other programs or a lower resolution may help."),
			*LevelName(D.Applied), (D.Plan.NeedMB() + D.Plan.ReserveMB + Margin) / 1024., D.Output.X, D.Output.Y, D.BudgetMB / 1024.);
	if (!D.bClamped)
	{
		// the level runs as chosen; say so when a cap that shows bit (the ray pool's does not)
		const FS47VramPlan Old = Legacy(D.Applied, true);
		TArray<FString> Smaller;
		if (D.Plan.TexturePoolMB < Old.TexturePoolMB) Smaller.Add(TEXT("texture pool"));
		if (D.Plan.LumenAtlas < Old.LumenAtlas) Smaller.Add(TEXT("Lumen surface cache"));
		if (D.Plan.ShadowPages < Old.ShadowPages) Smaller.Add(TEXT("shadow page pool"));
		if (D.Plan.TsrHistoryPercent < Old.TsrHistoryPercent) Smaller.Add(TEXT("TSR history"));
		if (D.Plan.bLegacy || Smaller.IsEmpty()) return FString();
		const FString Last = Smaller.Pop();
		const FString What = Smaller.IsEmpty() ? Last : FString::Join(Smaller, TEXT(", ")) + TEXT(" and ") + Last;
		const TCHAR* While = !D.bSwitchOnly ? TEXT("") : D.bSettled ? TEXT(" until the next start") : TEXT(" while the switch settles");
		return FString::Printf(TEXT("Video memory: %s runs at %dx%d with a smaller %s%s, to fit the %.1f GB the graphics card has free for the game."),
			*LevelName(D.Applied), D.Output.X, D.Output.Y, *What, While, D.BudgetMB / 1024.);
	}
	// what the chosen level needs with every cap, and the margin, against what the driver gives the game
	const double Need = (D.ChosenPlan.NeedMB() + D.ChosenPlan.ReserveMB + Margin) / 1024.; // (with the session reserve, 24 Nov)
	const double Free = D.BudgetMB / 1024.;
	const FString Chosen = LevelName(D.Chosen), Running = LevelName(D.Applied);
	if (D.bSwitchOnly && D.bSettled)
		return FString::Printf(TEXT("Video memory: switching to %s during play needs about %.1f GB at %dx%d, and the graphics card has %.1f GB free for the game. %s runs for now. Your choice is kept and applies at the next start."),
			*Chosen, Need, D.Output.X, D.Output.Y, Free, *Running);
	if (D.bSwitchOnly)
		return FString::Printf(TEXT("Video memory: switching to %s during play needs about %.1f GB at %dx%d for a moment, and the graphics card has %.1f GB free for the game. %s runs while the switch settles, and %s follows in a few seconds if it fits. Your choice is kept."),
			*Chosen, Need, D.Output.X, D.Output.Y, Free, *Running, *Chosen);
	return FString::Printf(TEXT("Video memory: %s needs about %.1f GB at %dx%d, and the graphics card has %.1f GB free for the game. %s runs instead. Your choice is kept and returns when it fits."),
		*Chosen, Need, D.Output.X, D.Output.Y, Free, *Running);
}

// ---------- the engine ----------

namespace
{
	TOptional<FS47VramRunning> GRunning; // what the last Choose sent to the renderer
	FString GNotice;
	bool GActive = false;                // the last Choose planned (on, not an automated run, a budget known)
	// a level held lighter only by a switch: checked again this long after (the old level's targets, pools and transient heaps are
	// released a few frames after the switch; the RHI's deferred deletion and the render target pool's unused-frame trim)
	constexpr double SettleSeconds = 3.;
	double GSettleAt = 0.;               // 0: nothing waits
	FS47VramDecision GLast;              // the decision that holds the level lighter, for the notice once it is checked
	// VRAM-GUARD-20261124: the level asked for (the menu's row says what runs), and the pressure step's state: the plan's own pools are
	// the ceiling the trimmed ones return to, and a new plan (any graphics or display change) starts untrimmed
	FS47GraphicsSettings GAsked;
	bool GTight = false;
	int32 GCeilingPoolMB = 0;
	void SetRunning(const FS47VramRunning& R)
	{
		GRunning = R;
		GTight = false;
		GCeilingPoolMB = R.Plan.TexturePoolMB;
	}
	int32 SessionReserve() { return FMath::Max(0, CvSessionReserve.GetValueOnGameThread()); }

	struct FMachine { int32 BudgetMB = 0, DedicatedMB = 0, UsedMB = 0; FIntPoint Output = FIntPoint(1920, 1080); const TCHAR* Source = TEXT("unknown"); };

	FIntPoint OutputSize()
	{
		// the larger of the viewport and what the display settings put in force (a resolution change is read before the window follows)
		FIntPoint Best(0, 0);
		auto Take = [&Best](const FIntPoint& P) { if (P.X > 0 && P.Y > 0 && int64(P.X) * P.Y > int64(Best.X) * Best.Y) Best = P; };
		if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport) Take(GEngine->GameViewport->Viewport->GetSizeXY());
		if (UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr)
			Take(S->GetFullscreenMode() == EWindowMode::WindowedFullscreen ? S->GetDesktopResolution() : S->GetScreenResolution());
		return Best.X > 0 ? Best : FIntPoint(1920, 1080);
	}

	FMachine ReadMachine()
	{
		FMachine Out;
		Out.Output = OutputSize();
		if (!GDynamicRHI) return Out;
		// the RHI's memory stats: the driver's budget for this process (Vulkan VK_EXT_memory_budget, D3D12 DXGI), which counts what
		// the desktop and other programs hold, and the adapter's dedicated memory
		FRHIMemoryStats Memory;
		RHIGetMemoryStats(Memory);
		FTextureMemoryStats Texture;
		RHIGetTextureMemoryStats(Texture);
		Out.DedicatedMB = Texture.DedicatedVideoMemory > 0 ? int32(Texture.DedicatedVideoMemory >> 20) : 0;
		Out.UsedMB = int32(Memory.UsedLocal >> 20);
		if (Memory.BudgetLocal > 0)
		{
			Out.BudgetMB = int32(Memory.BudgetLocal >> 20); Out.Source = TEXT("driver budget");
			if (Out.DedicatedMB > 0) Out.BudgetMB = FMath::Min(Out.BudgetMB, Out.DedicatedMB);
		}
		else if (Out.DedicatedMB > 0) { Out.BudgetMB = Out.DedicatedMB * 80 / 100; Out.Source = TEXT("dedicated less 20 % for the desktop"); }
		return Out;
	}

	FS47VramPlan LegacyForEngine(const FS47GraphicsSettings& A)
	{
		FTextureMemoryStats Texture;
		if (GDynamicRHI) RHIGetTextureMemoryStats(Texture);
		int32 Group = 3;
		static IConsoleVariable* const V = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.TextureQuality"));
		if (V) Group = V->GetInt();
		const bool bHighHardware = A.Detail >= 1 && A.IndirectLighting > 0 && A.bHardwareRayTracing;
		return S47VramGuard::Legacy(A, bHighHardware && Texture.DedicatedVideoMemory >= 8ll * 1024 * 1024 * 1024, Group);
	}

	// a plan never above what 0.9.185 set on this machine: the wide ray pool only on a card of 8 GB or more, the texture pool no larger
	// than the engine's texture group gives (the estimate stays on the safe side)
	void KeepUnderLegacy(FS47VramPlan& P, const FS47GraphicsSettings& A)
	{
		const FS47VramPlan Old = LegacyForEngine(A);
		P.TexturePoolMB = FMath::Min(P.TexturePoolMB, Old.TexturePoolMB);
		P.RayGeometryPoolMB = FMath::Min(P.RayGeometryPoolMB, Old.RayGeometryPoolMB);
		if (P.RayResidentMB > 0) P.RayResidentMB = FMath::Max(P.RayGeometryPoolMB, RayGeometryReferencedMB);
	}

	FString Verdict(const FS47VramDecision& D)
	{
		const TCHAR* Again = D.bSwitchOnly ? TEXT(" while switching, checked again in 3 s") : TEXT("");
		return D.bClamped ? FString::Printf(TEXT("clamped to %s%s"), *D.Applied.PresetId(), Again)
			: D.Plan.bFits ? (D.bSwitchOnly ? FString(TEXT("fits with caps")) + Again : FString(TEXT("fits"))) : FString(TEXT("does not fit, nothing lighter"));
	}
}

const FString& S47VramGuard::Notice() { return GNotice; }

FS47GraphicsSettings S47VramGuard::Choose(const FS47GraphicsSettings& InChosen, bool bAutomatedRun)
{
	FS47GraphicsSettings Chosen = InChosen; Chosen.Normalize();
	const int32 Mode = CvVramGuard.GetValueOnGameThread();
	const FMachine Mach = ReadMachine();
	const FS47VramRunning* Before = GRunning.IsSet() ? &GRunning.GetValue() : nullptr;
	const FString Level = Chosen.PresetId();
	const FIntPoint O = Mach.Output;
	GNotice.Reset();
	GSettleAt = 0.;
	GAsked = Chosen;
	if (Mode <= 0 || Mach.BudgetMB <= 0)
	{
		GActive = false;
		UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard: %d MB, level %s at %dx%d as chosen (%s)"), Mach.BudgetMB, *Level, O.X, O.Y,
			Mode <= 0 ? TEXT("s47.display.VramGuard 0: the 0.9.185 values") : TEXT("no memory budget from the RHI"));
		SetRunning(FS47VramRunning{ Chosen, O, LegacyForEngine(Chosen) });
		return Chosen;
	}
	const int32 Reserve = SessionReserve();
	FS47VramDecision D = Decide(Chosen, O, Mach.BudgetMB, Before, Reserve);
	KeepUnderLegacy(D.Plan, D.Applied);
	if (Mode == 1 && bAutomatedRun)
	{
		GActive = false;
		UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard: %d MB, level %s at %dx%d %s (need %d of %d MB usable); automated run: level and 0.9.185 values kept"),
			Mach.BudgetMB, *Level, O.X, O.Y, *Verdict(D), D.Plan.NeedMB(), D.Plan.UsableMB);
		SetRunning(FS47VramRunning{ Chosen, O, LegacyForEngine(Chosen) });
		return Chosen;
	}
	GActive = true;
	GNotice = NoticeText(D);
	UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard: %d MB, level %s at %dx%d %s (need %d MB = %d + %d switching, of %d MB usable; %s; %s, dedicated %d MB, in use %d MB; %d caps: %s)"),
		Mach.BudgetMB, *Level, O.X, O.Y, *Verdict(D), D.Plan.NeedMB(), D.Plan.EstimateMB, D.Plan.SwitchMB, D.Plan.UsableMB,
		D.bClamped ? *FString::Printf(TEXT("%s would need %d MB"), *Level, D.ChosenPlan.NeedMB()) : TEXT("as chosen"),
		Mach.Source, Mach.DedicatedMB, Mach.UsedMB, D.Plan.Caps, *D.Plan.CapText());
	if (!GNotice.IsEmpty()) UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard notice: %s"), *GNotice);
	// VRAM-GUARD-20261124: what was asked for and what runs, in one line (with the reserve on; 0 keeps the log of 23 Nov)
	if (Reserve > 0)
		UE_LOG(LogS47Vram, Display, TEXT("%s (%s at %dx%d needs %d MB with every cap and %d MB in hand for the session, of %d MB usable)"), *QualityLine(D, Mach.DedicatedMB),
			*LevelName(D.Chosen), O.X, O.Y, D.ChosenPlan.NeedMB(), D.ChosenPlan.ReserveMB, D.ChosenPlan.UsableMB);
	SetRunning(FS47VramRunning{ D.Applied, O, D.Plan });
	// review of 4137b6d55: a level held lighter only by the switch does not stay so for the session; it is checked again shortly
	if (D.bSwitchOnly) { GLast = D; GSettleAt = FPlatformTime::Seconds() + SettleSeconds; }
	return D.Applied;
}

bool S47VramGuard::SettleDue(double NowSeconds) { return GSettleAt > 0. && NowSeconds >= GSettleAt; }

bool S47VramGuard::Settle(FS47GraphicsSettings& OutApplied)
{
	GSettleAt = 0.;
	if (!GActive || !GRunning.IsSet()) return false;
	const FMachine Mach = ReadMachine();
	if (Mach.BudgetMB <= 0) return false;
	const FS47VramRunning Held = GRunning.GetValue();
	const FIntPoint O = Mach.Output;
	// The old level's parts have gone; the switch share from them with it. The chosen level is planned again from what runs now: a move
	// up counts what it resizes from here, so it never repeats a switch that did not fit (High to Ultra on a card where only a cold
	// start has room), and goes up as soon as it fits (High with a ray-pool cap to High as chosen: nothing is made again).
	FS47VramDecision D = Decide(GLast.Chosen, O, Mach.BudgetMB, &Held, SessionReserve());
	KeepUnderLegacy(D.Plan, D.Applied);
	if (!MovesUp(D, Held))
	{
		GLast.bSettled = true;
		GNotice = NoticeText(GLast);
		UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard settle: %d MB, level %s at %dx%d stays %s (%s from it needs %d MB of %d usable; the choice applies at the next start)"),
			Mach.BudgetMB, *GLast.Chosen.PresetId(), O.X, O.Y, *Held.Settings.PresetId(), *GLast.Chosen.PresetId(), D.ChosenPlan.NeedMB(), D.Plan.UsableMB);
		if (!GNotice.IsEmpty()) UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard notice: %s"), *GNotice);
		return false;
	}
	GNotice = NoticeText(D);
	UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard settle: %d MB, level %s at %dx%d up from %s to %s (need %d MB = %d + %d switching, of %d MB usable; %d caps: %s)"),
		Mach.BudgetMB, *GLast.Chosen.PresetId(), O.X, O.Y, *Held.Settings.PresetId(), *Verdict(D), D.Plan.NeedMB(), D.Plan.EstimateMB, D.Plan.SwitchMB,
		D.Plan.UsableMB, D.Plan.Caps, *D.Plan.CapText());
	if (!GNotice.IsEmpty()) UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard notice: %s"), *GNotice);
	SetRunning(FS47VramRunning{ D.Applied, O, D.Plan });
	// still short of the choice, but higher: one more check (each step runs fuller, so this ends)
	if (D.bSwitchOnly) { GLast = D; GSettleAt = FPlatformTime::Seconds() + SettleSeconds; }
	OutApplied = D.Applied;
	return true;
}

// ---------- the watch (VRAM-GUARD-20261124) ----------

namespace
{
	// Counts two of the engine's own warnings as they are written (any thread): the Vulkan RHI's refused device-memory allocation and
	// the renderer's shadow page pool overflow. Two name compares a log line; nothing is kept but three numbers. (Other RHIs word a
	// refused allocation differently: there the count stays 0 and the pressure step goes by the free memory alone.)
	class FVramListen : public FOutputDevice
	{
	public:
		std::atomic<int32> Failures{ 0 }, Overflows{ 0 }, Unserved{ 0 };
		virtual bool CanBeUsedOnAnyThread() const override { return true; }
		virtual bool CanBeUsedOnMultipleThreads() const override { return true; }
		virtual void Serialize(const TCHAR* V, ELogVerbosity::Type, const FName& Category) override
		{
			static const FName Vulkan(TEXT("LogVulkanRHI")), Renderer(TEXT("LogRenderer"));
			static const TCHAR Refused[] = TEXT("Failed to allocate Device Memory");
			static const TCHAR Overflow[] = TEXT("Virtual Shadow Map Page Pool overflow (");
			if (!V) return;
			if (Category == Vulkan)
			{
				if (FCString::Strncmp(V, Refused, UE_ARRAY_COUNT(Refused) - 1) == 0) Failures.fetch_add(1, std::memory_order_relaxed);
			}
			else if (Category == Renderer && FCString::Strncmp(V, Overflow, UE_ARRAY_COUNT(Overflow) - 1) == 0)
			{
				Overflows.fetch_add(1, std::memory_order_relaxed);
				// "(1050 page allocations were not served)": the most in the window
				const int32 N = FCString::Atoi(V + UE_ARRAY_COUNT(Overflow) - 1);
				int32 Seen = Unserved.load(std::memory_order_relaxed);
				while (N > Seen && !Unserved.compare_exchange_weak(Seen, N, std::memory_order_relaxed)) {}
			}
		}
	};

	struct FWatch
	{
		FVramListen* Listen = nullptr;
		double WindowAt = 0., LastAt = 0., Away = 0.; // Away: gaps of over a second between two steps (a pause that stops the flow, a long stall)
		int32 Frames = 0;
		double SumGpu = 0.;
		int32 SessionFailures = 0, DemotedMB = -1;
		// TOWN-VRAM-20261124: the line's area (the areas in turn when a stay was under 5 s: "diner>road"), the frames of it in the
		// truck, and when the free memory is read next
		FString Area, Path;
		int32 DriveFrames = 0, Hops = 0;
		double CheckAt = 0.;
	};
	FWatch GWatch;

	int32 WatchMb(int64 Bytes) { return Bytes > 0 ? int32(Bytes >> 20) : 0; }
	// (as AS47Web's own Cvar: over the project's settings, under a console or command-line experiment)
	void SetByGame(const TCHAR* Name, int32 Value)
	{
		IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
		if (V && V->GetInt() != Value) V->Set(Value, ECVF_SetByGameOverride);
	}
}

FString S47VramGuard::RunsAs(const FS47GraphicsSettings& InChosen)
{
	FS47GraphicsSettings C = InChosen; C.Normalize();
	if (!GActive || !GRunning.IsSet() || SessionReserve() <= 0 || C != GAsked || GRunning->Settings == GAsked) return FString();
	return LevelName(GRunning->Settings);
}

void S47VramGuard::Watch(double NowSeconds, bool bPlaying, const FS47VramWhere& Where)
{
	// NullRHI has no render asset streaming manager to sample.
	if (!FApp::CanEverRender()) return;
	FWatch& W = GWatch;
	const int32 Every = CvVramLog.GetValueOnGameThread();
	if (Every <= 0) { W.WindowAt = 0.; return; }
	if (!W.Listen && GLog)
	{
		W.Listen = new FVramListen();
		GLog->AddOutputDevice(W.Listen);
		FCoreDelegates::OnEnginePreExit.AddLambda([] { if (GWatch.Listen && GLog) GLog->RemoveOutputDevice(GWatch.Listen); });
	}
	if (!bPlaying) { W.WindowAt = 0.; return; }
	const bool bArea = CvLogArea.GetValueOnGameThread() > 0 && Where.Area;
	if (W.WindowAt <= 0.)
	{
		W.WindowAt = W.LastAt = NowSeconds; W.Away = 0.; W.Frames = 0; W.SumGpu = 0.;
		W.DriveFrames = 0; W.Hops = 0; W.CheckAt = 0.;
		if (bArea) W.Area = W.Path = *Where.Area; else { W.Area.Reset(); W.Path.Reset(); }
		return;
	}
	if (NowSeconds - W.LastAt > 1.) W.Away += NowSeconds - W.LastAt;
	W.LastAt = NowSeconds;
	++W.Frames;
	if (Where.bDriving) ++W.DriveFrames;
	W.SumGpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
	const double Span = NowSeconds - W.WindowAt - W.Away;
	// TOWN-VRAM-20261124: an area change closes the line when it has 5 s; a shorter stay goes on in the same line, named in turn
	const bool bMoved = bArea && *Where.Area != W.Area;
	const bool bClose = bMoved && Span >= 5.;
	if (bMoved && !bClose)
	{
		W.Area = *Where.Area;
		if (++W.Hops <= 3) W.Path += TEXT(">") + W.Area;
	}
	// TOWN-VRAM-20261124: the early step, every two seconds and at once on an area change (s47.display.VramEarly)
	const int32 EarlyMB = CvPressure.GetValueOnGameThread() > 0 && GActive && GRunning.IsSet() ? FMath::Max(0, CvEarly.GetValueOnGameThread()) : 0;
	const bool bWatchPool = CvPressure.GetValueOnGameThread() > 0 && GActive && GRunning.IsSet() && (EarlyMB > 0 || GTight);
	if (bWatchPool && (bMoved || NowSeconds >= W.CheckAt))
	{
		W.CheckAt = NowSeconds + 2.;
		FRHIMemoryStats Now;
		if (GDynamicRHI) RHIGetMemoryStats(Now);
		const int32 UsedNow = WatchMb(int64(Now.UsedLocal)), BudgetNow = WatchMb(int64(Now.BudgetLocal));
		// (15:28 on 24 Nov: the trimmed pool stood under a demand that had risen since the minute's line, with 1481 MB free)
		if (const int32 Grown = GTight && BudgetNow > 0 && BudgetNow - UsedNow >= (EarlyMB > 0 ? EarlyMB + 200 : 0) ? GrowPoolMB(GRunning->Plan.TexturePoolMB, WatchMb(int64(IStreamingManager::Get().GetRenderAssetStreamingManager().GetRequiredPoolSize())), GCeilingPoolMB, BudgetNow - UsedNow) : 0;
			Grown > GRunning->Plan.TexturePoolMB)
		{
			UE_LOG(LogS47Vram, Display, TEXT("S47: vram: texture pool %d -> %d: demand %d, free %d"), GRunning->Plan.TexturePoolMB, Grown,
				WatchMb(int64(IStreamingManager::Get().GetRenderAssetStreamingManager().GetRequiredPoolSize())), BudgetNow - UsedNow);
			GRunning->Plan.TexturePoolMB = Grown; SetByGame(TEXT("r.Streaming.PoolSize"), Grown);
		}
		else if (Early(UsedNow, BudgetNow, EarlyMB))
		{
			FS47VramPlan& P = GRunning->Plan;
			const int32 WantedNow = WatchMb(int64(IStreamingManager::Get().GetRenderAssetStreamingManager().GetRequiredPoolSize()));
			const int32 Floor = TextureFloor(GRunning->Settings.Textures);
			const int32 NewPool = EarlyPoolMB(P.TexturePoolMB, WantedNow, GCeilingPoolMB, Floor), NewRay = FMath::Min(P.RayGeometryPoolMB, 400);
			GTight = true; // from here the minute's line lets the pool follow the demand, as after a refusal
			if (NewPool != P.TexturePoolMB || NewRay != P.RayGeometryPoolMB)
			{
				UE_LOG(LogS47Vram, Display, TEXT("S47: vram early: %d MB free of %d (under %d) at %s: texture pool %d -> %d MB (the streamer wants %d, floor %d), ray geometry pool %d -> %d MB"),
					FMath::Max(0, BudgetNow - UsedNow), BudgetNow, EarlyMB, Where.Area && !Where.Area->IsEmpty() ? **Where.Area : TEXT("?"),
					P.TexturePoolMB, NewPool, WantedNow, FMath::Min(Floor, GCeilingPoolMB), P.RayGeometryPoolMB, NewRay);
				if (NewPool != P.TexturePoolMB) { P.TexturePoolMB = NewPool; SetByGame(TEXT("r.Streaming.PoolSize"), NewPool); }
				if (NewRay != P.RayGeometryPoolMB)
				{
					P.RayGeometryPoolMB = NewRay;
					if (P.RayResidentMB > 0) P.RayResidentMB = FMath::Max(NewRay, RayGeometryReferencedMB);
					SetByGame(TEXT("r.RayTracing.ResidentGeometryMemoryPoolSizeInMB"), NewRay);
				}
			}
		}
	}
	// the line is due after its seconds of play, or 5 s after the last when the driver has refused an allocation since (a storm in the
	// town on 24 Nov was 35 in 30 s: the pressure step should not wait a minute for it)
	const bool bRefused = Span >= 5. && W.Listen && W.Listen->Failures.load(std::memory_order_relaxed) > 0;
	if (Span < double(Every) && !bRefused && !bClose) return;

	FRHIMemoryStats Mem;
	if (GDynamicRHI) RHIGetMemoryStats(Mem);
	const int32 Used = WatchMb(int64(Mem.UsedLocal)), Budget = WatchMb(int64(Mem.BudgetLocal)), Demoted = WatchMb(int64(Mem.DemotedLocal));
	IRenderAssetStreamingManager& Tex = IStreamingManager::Get().GetRenderAssetStreamingManager();
	const int32 Pool = WatchMb(int64(Tex.GetPoolSize())), Wanted = WatchMb(int64(Tex.GetRequiredPoolSize()));
	const int32 Failures = W.Listen ? W.Listen->Failures.exchange(0, std::memory_order_relaxed) : 0;
	const int32 Overflows = W.Listen ? W.Listen->Overflows.exchange(0, std::memory_order_relaxed) : 0;
	const int32 Unserved = W.Listen ? W.Listen->Unserved.exchange(0, std::memory_order_relaxed) : 0;
	const int32 DemotedGrowth = W.DemotedMB >= 0 ? FMath::Max(0, Demoted - W.DemotedMB) : 0;
	W.DemotedMB = Demoted;
	W.SessionFailures += Failures;
	const int32 N = FMath::Max(1, W.Frames);
	static IConsoleVariable* const VsmMaxPagesCv = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.MaxPhysicalPages"));
	// (the renderer keeps the shadow pages in use to itself: the line has the pool and what the pool refused; no overflow, the pool held)
	UE_LOG(LogS47Vram, Display, TEXT("%s %.1f fps, gpu %.1f ms; video memory %d of %d MB (%d free, %d demoted); texture pool %d MB, wanted %d; shadow page pool %d, %d overflows (most %d pages not served); allocations refused %d (%d this session); level %s, asked %s"),
		*WatchHead(Span, bArea, W.Path, Where.X, Where.Z, W.Frames, W.DriveFrames), W.Frames / FMath::Max(0.001, Span), W.SumGpu / N, Used, Budget, FMath::Max(0, Budget - Used), Demoted, Pool, Wanted,
		VsmMaxPagesCv ? VsmMaxPagesCv->GetInt() : 0, Overflows, Unserved, Failures, W.SessionFailures,
		GRunning.IsSet() ? *GRunning->Settings.PresetId() : TEXT("-"), *GAsked.PresetId());
	W.WindowAt = NowSeconds; W.Away = 0.; W.Frames = 0; W.SumGpu = 0.;
	W.DriveFrames = 0; W.Hops = 0;
	if (bArea) W.Area = W.Path = *Where.Area; else { W.Area.Reset(); W.Path.Reset(); }

	// The pressure step: only what frees memory without making a render target, a shadow pool or a Lumen atlas again (those take both
	// the old and the new for some frames, the worst thing to ask of a full card).
	if (CvPressure.GetValueOnGameThread() <= 0 || !GActive || !GRunning.IsSet()) return;
	if (Pressure(Used, Budget, Failures, DemotedGrowth)) GTight = true;
	if (!GTight) return;
	FS47VramPlan& P = GRunning->Plan;
	// (TOWN-VRAM-20261124: with the early step on, the line does not give back what that step took while memory is still short)
	const int32 NewPool = LinePoolMB(P.TexturePoolMB, Wanted, GCeilingPoolMB, FMath::Max(0, Budget - Used), EarlyMB), NewRay = FMath::Min(P.RayGeometryPoolMB, 400);
	const bool bPool = NewPool != P.TexturePoolMB && (FMath::Abs(NewPool - P.TexturePoolMB) >= 50 || NewPool == GCeilingPoolMB);
	if (!bPool && NewRay == P.RayGeometryPoolMB) return;
	UE_LOG(LogS47Vram, Display, TEXT("S47: vram pressure: %d MB free of %d, %d allocations refused, %d MB newly demoted: texture pool %d -> %d MB (the streamer wants %d), ray geometry pool %d -> %d MB; until the next graphics change"),
		FMath::Max(0, Budget - Used), Budget, Failures, DemotedGrowth, P.TexturePoolMB, bPool ? NewPool : P.TexturePoolMB, Wanted, P.RayGeometryPoolMB, NewRay);
	if (bPool) { P.TexturePoolMB = NewPool; SetByGame(TEXT("r.Streaming.PoolSize"), NewPool); }
	if (NewRay != P.RayGeometryPoolMB)
	{
		P.RayGeometryPoolMB = NewRay;
		if (P.RayResidentMB > 0) P.RayResidentMB = FMath::Max(NewRay, RayGeometryReferencedMB);
		SetByGame(TEXT("r.RayTracing.ResidentGeometryMemoryPoolSizeInMB"), NewRay);
	}
}

FS47VramPlan S47VramGuard::PlanForApply(const FS47GraphicsSettings& InApplied)
{
	FS47GraphicsSettings A = InApplied; A.Normalize();
	if (GActive && GRunning.IsSet() && GRunning->Settings == A && !GRunning->Plan.bLegacy) return GRunning->Plan;
	// a direct caller (the native lighting's first High, the review tours) with the guard planning: the same caps, from a cold start
	if (GActive)
	{
		const FMachine Mach = ReadMachine();
		FS47VramPlan P = Plan(A, Mach.Output, UsableMB(Mach.BudgetMB), nullptr, SessionReserve());
		KeepUnderLegacy(P, A);
		if (!P.bLegacy) return P;
	}
	return LegacyForEngine(A);
}

bool S47VramGuard::SelfTest(TArray<FString>& Out)
{
	bool Ok = true;
	auto Check = [&](bool Pass, const FString& Name) { Ok &= Pass; Out.Add((Pass ? TEXT("ok  vram guard: ") : TEXT("FAIL vram guard: ")) + Name); };
	const FIntPoint Q(2560, 1440), Hd(1920, 1080);
	const auto VeryLow = FS47GraphicsSettings::ForPreset(TEXT("verylow")), Low = FS47GraphicsSettings::ForPreset(TEXT("low")), Medium = FS47GraphicsSettings::ForPreset(TEXT("medium"));
	const auto High = FS47GraphicsSettings::ForPreset(TEXT("high")), Ultra = FS47GraphicsSettings::ForPreset(TEXT("ultra"));
	const auto Max = FS47GraphicsSettings::ForPreset(TEXT("max")); // GRAPHICS-MAX-20261203
	auto TomCustom = High; TomCustom.Clouds = 2; // Tom's "custom" on 23 Nov: High with finer clouds
	const int32 Tom = 6243;                      // the 3080's heap-0 budget at the crash (6334.7 MB at launch)
	auto Est = [&](const FS47GraphicsSettings& G, const FS47VramPlan& P) { return EstimateMB(G, Q, P); };

	// the model against the dump: High at 2560x1440 at or over what the driver counted at the session's peak (5573 MB, after 14 minutes
	// of High and with Ultra's first parts on top) and under Tom's budget with the reserve; Ultra over it by more than a GB
	const int32 HighMB = Est(High, Legacy(High, true)), UltraMB = Est(Ultra, Legacy(Ultra, true)), MediumMB = Est(Medium, Legacy(Medium, false));
	Check(HighMB >= 5573 && HighMB <= UsableMB(Tom) && HighMB < 6094, FString::Printf(TEXT("High's 0.9.185 estimate at 2560x1440 is %d MB: over the 5573 MB the driver counted at 23 Nov's peak, under the heap's 6094 MB there and Tom's %d MB usable"), HighMB, UsableMB(Tom)));
	Check(UltraMB > Tom + 1000 && UltraMB <= 8400, FString::Printf(TEXT("Ultra's 0.9.185 estimate is %d MB, over Tom's 6243 MB budget by more than a GB"), UltraMB));
	Check(MediumMB < HighMB - 1000 && Est(VeryLow, Legacy(VeryLow, false)) < MediumMB, FString::Printf(TEXT("Medium (%d MB) and Very Low sit well under High"), MediumMB));
	Check(EstimateMB(High, Hd, Legacy(High, true)) < HighMB - 300 && EstimateMB(High, FIntPoint(3840, 2160), Legacy(High, true)) > HighMB + 500, TEXT("the output size moves the estimate both ways"));
	auto Scaled = High; Scaled.RenderScale = 100;
	Check(Est(Scaled, Legacy(Scaled, true)) > HighMB + 500, TEXT("render scale 100 costs High at least half a GB"));

	// the margin
	Check(UsableMB(0) == 0 && UsableMB(Tom) == Tom - Tom * 7 / 100 && UsableMB(3000) == 2700, TEXT("usable is the budget less 7 %, at least 300 MB; no budget, nothing usable"));

	// no budget known, or a big card: the levels exactly as they were
	for (const auto& G : { VeryLow, Low, Medium, High, Ultra, Max })
	{
		const FS47VramPlan Unknown = Plan(G, Q, 0, nullptr), Big = Plan(G, Q, 20000, nullptr), Old = Legacy(G, G.Detail >= 1 && G.IndirectLighting > 0 && G.bHardwareRayTracing);
		Check(Unknown.bLegacy && Unknown.bFits && !Big.bLegacy && Big.bFits && Big.Caps == 0 && Big.CapText() == Old.CapText() && Unknown.CapText() == Old.CapText(),
			FString::Printf(TEXT("%s keeps its 0.9.185 values with no budget and with a 20 GB budget"), *G.PresetId()));
	}
	Check(Legacy(High, false).RayGeometryPoolMB == 400 && Legacy(High, true).RayGeometryPoolMB == 640 && Legacy(Ultra, true).ShadowPages == 4096 && Legacy(High, true).ShadowPages == 2048
		&& Legacy(Ultra, true).LumenAtlas == 4096 && Legacy(High, true).LumenAtlas == 3584 && Legacy(Ultra, true).TsrHistoryPercent == 200 && Legacy(High, true).TsrHistoryPercent == 100
		&& Legacy(High, true, 3).TexturePoolMB == 1000 && Legacy(High, true, 2).TexturePoolMB == 800, TEXT("the 0.9.185 values: ray pool, shadow pages, surface cache, TSR history, texture group"));

	// Tom's machine (6243 MB budget, 5806 usable, 2560x1440): High and his custom fit as they were, every 0.9.185 value kept; Medium
	// unchanged; Ultra runs as that same High with a notice, his choice kept
	const FS47VramPlan HighOld = Legacy(High, true);
	auto AsBefore = [&](const FS47VramPlan& P) { return P.Caps == 0 && P.TexturePoolMB == 1000 && P.LumenAtlas == 3584 && P.RayGeometryPoolMB == 640 && P.CapText() == HighOld.CapText(); };
	const FS47VramDecision H = Decide(High, Q, Tom, nullptr), C = Decide(TomCustom, Q, Tom, nullptr), Md = Decide(Medium, Q, Tom, nullptr), U = Decide(Ultra, Q, Tom, nullptr);
	Check(!H.bClamped && H.Plan.bFits && H.Applied == High && AsBefore(H.Plan) && H.Plan.NeedMB() <= UsableMB(Tom),
		FString::Printf(TEXT("High on Tom's card runs exactly as before: %d MB of %d usable (6243 MB budget), %s"), H.Plan.NeedMB(), UsableMB(Tom), *H.Plan.CapText()));
	Check(!C.bClamped && C.Applied == TomCustom && C.Plan.Caps == 0, TEXT("Tom's custom High with finer clouds runs as chosen, nothing capped"));
	Check(!Md.bClamped && Md.Plan.Caps == 0 && Md.Plan.CapText() == Legacy(Medium, false).CapText(), TEXT("Medium is under Tom's budget and keeps its look exactly"));
	Check(U.bClamped && U.Applied == High && U.Chosen == Ultra && !U.bSwitchOnly && AsBefore(U.Plan) && U.ChosenPlan.NeedMB() > UsableMB(Tom),
		FString::Printf(TEXT("Ultra on Tom's card is clamped to High with High's 0.9.185 values (Ultra needs %d MB with every cap, %d without; %d usable)"), U.ChosenPlan.NeedMB(), UltraMB, UsableMB(Tom)));
	const FString Note = NoticeText(U);
	Check(Note.Contains(TEXT("ULTRA")) && Note.Contains(TEXT("HIGH")) && Note.Contains(TEXT("2560x1440")) && Note.Contains(TEXT("6.1 GB free")) && Note.Contains(TEXT("kept")),
		TEXT("the clamp's notice names the choice, what runs, the size and the free memory"));
	// caps that show are said (a 5.8 GB budget: High keeps its level with a smaller texture pool and surface cache)
	const FS47VramDecision Tight = Decide(High, Q, 5800, nullptr);
	const FString CapNote = NoticeText(Tight);
	Check(!Tight.bClamped && Tight.Plan.Caps > 0 && CapNote.Contains(TEXT("HIGH runs at 2560x1440 with a smaller texture pool and Lumen surface cache")) && !CapNote.Contains(TEXT("instead"))
		&& NoticeText(H).IsEmpty() && NoticeText(Md).IsEmpty() && NoticeText(Decide(High, Q, 20000, nullptr)).IsEmpty(),
		FString::Printf(TEXT("caps that show are said (High at a 5.8 GB budget: %s); nothing is said on Tom's card at High"), *Tight.Plan.CapText()));
	Check(Tight.Plan.CapText().Contains(TEXT("ray geometry 400 MB (about 470 MB resident")), TEXT("a capped ray pool is logged with what it holds in effect (the referenced geometry stays above the pool)"));

	// 23 Nov's clicks with the guard (VERY LOW, LOW, MEDIUM, HIGH, ULTRA from the custom High), each switch from the last: never over
	{
		FS47VramRunning Run{ TomCustom, Q, C.Plan };
		bool bUnder = true, bHighRuns = false, bUltraHeld = false, bDownFree = true;
		for (const auto& Step : { VeryLow, Low, Medium, High, Ultra })
		{
			const FS47VramDecision S = Decide(Step, Q, Tom, &Run);
			bUnder &= S.Plan.bFits && S.Plan.NeedMB() <= UsableMB(Tom);
			if (Step == VeryLow || Step == Medium) bDownFree &= S.Plan.SwitchMB == 0 && !S.bClamped;
			if (Step == High) bHighRuns = !S.bClamped && AsBefore(S.Plan);
			if (Step == Ultra) bUltraHeld = S.bClamped && S.Applied == High && S.Plan.SwitchMB == 0 && !S.bSwitchOnly && AsBefore(S.Plan);
			Run = FS47VramRunning{ S.Applied, Q, S.Plan };
		}
		Check(bUnder && bDownFree && bHighRuns && bUltraHeld, TEXT("23 Nov's preset clicks stay under the budget: the moves down count no switch, High runs exactly as before, Ultra stays that High"));
	}

	// review of 4137b6d55, A: High windowed at 1920x1080 to full screen at 2560x1440 on Tom's card. The old size's targets count for a
	// few frames; once they are gone High returns exactly as before, not held lighter for the session.
	{
		const FS47VramDecision Win = Decide(High, Hd, Tom, nullptr);
		const FS47VramRunning Windowed{ High, Hd, Win.Plan };
		const FS47VramDecision Full = Decide(High, Q, Tom, &Windowed);
		const FS47VramRunning Held{ Full.Applied, Q, Full.Plan };
		const FS47VramDecision Settled = Decide(High, Q, Tom, &Held);
		const bool bAlready = !Full.bClamped && AsBefore(Full.Plan);
		Check(Win.Plan.Caps == 0 && Full.Plan.bFits && Full.Plan.NeedMB() <= UsableMB(Tom)
			&& (bAlready || (Full.bSwitchOnly && MovesUp(Settled, Held) && !Settled.bClamped && Settled.Applied == High && AsBefore(Settled.Plan) && !Settled.bSwitchOnly)),
			FString::Printf(TEXT("High 1920x1080 to 2560x1440 on Tom's card: %s while switching (%d MB = %d + %d of %d), then High exactly as before (%d MB)"),
				*(Full.Applied.PresetId() + (Full.Plan.Caps ? FString::Printf(TEXT(" with %d cap"), Full.Plan.Caps) : FString())), Full.Plan.NeedMB(), Full.Plan.EstimateMB, Full.Plan.SwitchMB,
				UsableMB(Tom), Settled.Plan.NeedMB()));
		Check(NoticeText(Full).IsEmpty() || NoticeText(Full).Contains(TEXT("settles")), TEXT("a switch that holds the level lighter says it settles, never that it waits for the next start"));
	}

	// review of 4137b6d55, B: Ultra running (as 0.9.185 set it), High chosen: a lighter move counts none of Ultra's parts and runs as chosen
	{
		const FS47VramRunning UltraRuns{ Ultra, Q, Legacy(Ultra, true) };
		const FS47VramDecision Down = Decide(High, Q, Tom, &UltraRuns);
		Check(!Down.bClamped && Down.Applied == High && Down.Plan.SwitchMB == 0 && AsBefore(Down.Plan),
			TEXT("Ultra to High on Tom's card: no switch share for a move down; High exactly as before"));
	}

	// a 10 GB card with a light desktop (7.8 GB budget): Ultra from a cold start fits with caps; switching to it from High does not,
	// and the check after the switch does not repeat that switch (High to Ultra resizes the same parts): Ultra applies at the next start
	{
		const int32 Lean = 7800;
		const FS47VramDecision Cold = Decide(Ultra, Q, Lean, nullptr);
		Check(!Cold.bClamped && Cold.Plan.Caps > 0 && Cold.Plan.NeedMB() <= UsableMB(Lean) && Cold.Plan.ShadowPages >= 3072 && Cold.Plan.LumenAtlas >= 3584,
			FString::Printf(TEXT("Ultra fits a 7.8 GB budget from a cold start (%d MB; %s)"), Cold.Plan.NeedMB(), *Cold.Plan.CapText()));
		const FS47VramDecision HighThere = Decide(High, Q, Lean, nullptr);
		const FS47VramRunning Run{ High, Q, HighThere.Plan };
		const FS47VramDecision Hot = Decide(Ultra, Q, Lean, &Run);
		Check(Hot.Plan.bFits && Hot.Plan.NeedMB() <= UsableMB(Lean) && (Hot.bClamped ? Hot.bSwitchOnly && Hot.Applied == High && NoticeText(Hot).Contains(TEXT("follows in a few seconds if it fits")) : Hot.Plan.SwitchMB > 0),
			FString::Printf(TEXT("switching High to Ultra counts what High keeps a moment (%d MB) and never plans past the budget"), Hot.ChosenPlan.SwitchMB));
		const FS47VramRunning HeldHigh{ Hot.Applied, Q, Hot.Plan };
		FS47VramDecision Stays = Hot; Stays.bSettled = true;
		Check(!Hot.bClamped || (!MovesUp(Decide(Ultra, Q, Lean, &HeldHigh), HeldHigh) && NoticeText(Stays).Contains(TEXT("next start"))),
			TEXT("the check after the switch never repeats a move up that did not fit: Ultra waits for the next start there"));
		Check(HighThere.Plan.Caps == 0 && HighThere.Plan.RayGeometryPoolMB == 640, TEXT("High on the 10 GB card keeps every 0.9.185 value"));
	}

	// an 8 GB card: with a light desktop High fits and Ultra runs as High; with Tom's desktop on it the lower levels take over
	{
		const FS47VramDecision H8 = Decide(High, Q, 6500, nullptr), U8 = Decide(Ultra, Q, 6500, nullptr), Busy = Decide(High, Q, 4500, nullptr);
		Check(!H8.bClamped && U8.bClamped && U8.Applied == High, TEXT("8 GB card with a light desktop: High fits, Ultra runs as High"));
		Check(Busy.bClamped && Busy.Plan.bFits && Busy.Plan.NeedMB() <= UsableMB(4500) && Busy.Applied != High && Busy.Applied != Ultra,
			FString::Printf(TEXT("8 GB card with 3.7 GB held by others: High runs as %s"), *Busy.Applied.PresetId()));
		const FS47VramDecision Tiny = Decide(VeryLow, Q, 2000, nullptr);
		Check(!Tiny.bClamped && !Tiny.Plan.bFits && Tiny.Applied == VeryLow && NoticeText(Tiny).Contains(TEXT("Closing other programs")),
			TEXT("nothing lighter than Very Low: it runs as chosen, and the tab says the card is short"));
	}

	// caps only ever go down, and the texture pool never under its floor
	bool bCapsDown = true;
	for (const int32 Budget : { 3000, 4500, 5200, 6243, 7000, 8300, 9500 })
		for (const auto& G : { VeryLow, Low, Medium, High, Ultra, Max, TomCustom })
		{
			const FS47VramPlan P = Plan(G, Q, UsableMB(Budget), nullptr), Old = Legacy(G, G.Detail >= 1 && G.IndirectLighting > 0 && G.bHardwareRayTracing);
			if (P.TexturePoolMB > Old.TexturePoolMB || P.TexturePoolMB < FMath::Min(Old.TexturePoolMB, TextureFloor(G.Textures)) || P.ShadowPages > Old.ShadowPages || P.LumenAtlas > Old.LumenAtlas
				|| P.TsrHistoryPercent > Old.TsrHistoryPercent || P.RayGeometryPoolMB > Old.RayGeometryPoolMB || (P.bFits && P.NeedMB() > P.UsableMB))
			{
				bCapsDown = false;
				Out.Add(FString::Printf(TEXT("     %s at a %d MB budget: %s"), *G.PresetId(), Budget, *P.CapText()));
			}
		}
	Check(bCapsDown, TEXT("caps never rise above 0.9.185 nor the texture pool under its floor, at seven budgets and seven levels"));

	// GRAPHICS-MAX-20261203: MAX is planned heavier than Ultra (6144 shadow pages, the cinematic gather, the finer fog grid), takes the
	// same caps and one more (shadow pages 6144 -> 4096 first), and where it does not fit runs as the first preset that does: Ultra
	// where Ultra fits ("MAX, RUNS AS ULTRA"), else High (Tom's 10 GB card).
	{
		const int32 R = 800, Nov24 = 7115;
		const FS47VramPlan MaxOld = Legacy(Max, true);
		const int32 MaxMB = Est(Max, MaxOld);
		Check(MaxOld.ShadowPages == 6144 && MaxOld.LumenAtlas == 4096 && MaxOld.TsrHistoryPercent == 200 && MaxMB > UltraMB + 500,
			FString::Printf(TEXT("max: 6144 shadow pages, Ultra's atlas and TSR history; estimate %d MB at 2560x1440, over Ultra's %d"), MaxMB, UltraMB));
		const FS47VramDecision OnTom = Decide(Max, Q, Nov24, nullptr, R), Huge = Decide(Max, Q, 20000, nullptr, R);
		Check(OnTom.bClamped && OnTom.Chosen == Max && OnTom.Applied == High && AsBefore(OnTom.Plan) && LevelName(OnTom.Chosen) == TEXT("MAX"),
			TEXT("max on Tom's card (7115 MB, reserve 800): runs as High with High's 0.9.185 values, as Ultra does there"));
		Check(!Huge.bClamped && Huge.Applied == Max && Huge.Plan.Caps == 0, TEXT("max on a 20 GB budget: as chosen, no caps"));
		int32 AsUltra = 0;
		bool bOrder = true;
		for (int32 Budget = 6000; Budget <= 16000; Budget += 100)
		{
			const FS47VramDecision AtMax = Decide(Max, Q, Budget, nullptr, R), AtUltra = Decide(Ultra, Q, Budget, nullptr, R);
			if (AtMax.Applied == Ultra && AtMax.bClamped && !AsUltra) AsUltra = Budget;
			// where Ultra fits MAX runs as MAX or Ultra; where Ultra itself is held lighter MAX runs as that same level
			bOrder &= AtUltra.Applied == Ultra ? (AtMax.Applied == Max || AtMax.Applied == Ultra) : AtMax.Applied == AtUltra.Applied;
		}
		Check(AsUltra > 0 && Decide(Max, Q, AsUltra, nullptr, R).Plan.NeedMB() + R <= UsableMB(AsUltra) && QualityLine(Decide(Max, Q, AsUltra, nullptr, R), 12288).Contains(TEXT("MAX asked, ULTRA applied")),
			FString::Printf(TEXT("max runs as Ultra where Ultra fits and MAX does not (first at a %d MB budget)"), AsUltra));
		Check(bOrder, TEXT("max falls back no higher than Ultra would at the same budget (6 to 16 GB)"));
		const FS47VramPlan Capped = Plan(Max, Q, UsableMB(AsUltra > 0 ? AsUltra : 8600), nullptr, R);
		Check(Capped.ShadowPages <= 4096 && Capped.Caps >= 4, FString::Printf(TEXT("max short of memory gives up its extra shadow pages with the other caps (%s)"), *Capped.CapText()));
		auto Mega = High; Mega.bMegaLights = true;
		const FS47VramDecision MegaTom = Decide(Mega, Q, Nov24, nullptr, R);
		// the film look survives the fallback: Ultra with it on Tom's card runs as High with it, and so does the last resort Very Low
		auto Film = Ultra; Film.Look86 = 2; auto FilmLow = High; FilmLow.Look86 = 1;
		const FS47VramDecision FilmTom = Decide(Film, Q, Nov24, nullptr, R), FilmShort = Decide(FilmLow, Q, 2000, nullptr, R);
		auto HighFilm = High; HighFilm.Look86 = 2;
		Check(FilmTom.bClamped && FilmTom.Applied == HighFilm && FilmTom.Applied.PresetId() == TEXT("high") && FilmShort.bClamped && FilmShort.Applied.Look86 == 1 && FilmShort.Applied.PresetId() == TEXT("verylow"),
			TEXT("look86: the film look goes with the choice to the lighter level that runs (Ultra to High; High to Very Low on a 2 GB budget)"));
		Check(Est(Mega, Legacy(Mega, true)) > HighMB && MegaTom.Applied.bMegaLights,
			FString::Printf(TEXT("megaLights: counted in the estimate and carried to the level that runs (High with it on Tom's card runs as %s)"), *MegaTom.Applied.PresetId()));
	}

	// VRAM-GUARD-20261124: Tom's session on 0.9.198 (7115 MB budget of the 10 GB card, 2560x1440). As it ran, Ultra was kept with all
	// five caps and the texture pool sized to what was left; with the session reserve it runs as High, High itself exactly as before.
	{
		const int32 R = 800, Nov24 = 7115;
		const FS47VramDecision Was = Decide(Ultra, Q, Nov24, nullptr), Held = Decide(Ultra, Q, Nov24, nullptr, R);
		Check(!Was.bClamped && Was.Plan.bFits && Was.Plan.Caps == 5 && Was.Plan.TexturePoolMB == 740 && Was.Plan.ReserveMB == 0 && Was.Plan.UsableMB - Was.Plan.NeedMB() < 50,
			FString::Printf(TEXT("24 Nov as it ran (reserve 0): Ultra kept with five caps at %d of %d MB usable, texture pool %d MB"), Was.Plan.NeedMB(), Was.Plan.UsableMB, Was.Plan.TexturePoolMB));
		Check(Held.bClamped && Held.Applied == High && Held.Chosen == Ultra && AsBefore(Held.Plan) && Held.Plan.ReserveMB == 0 && Held.ChosenPlan.ReserveMB == R && !Held.ChosenPlan.bFits && !Held.bSwitchOnly,
			FString::Printf(TEXT("24 Nov with the 800 MB session reserve: Ultra runs as High with High's 0.9.185 values (Ultra needs %d + %d of %d MB usable)"), Held.ChosenPlan.NeedMB(), R, Held.ChosenPlan.UsableMB));
		const FString Line = QualityLine(Held, 10240), Said = NoticeText(Held);
		Check(Line == TEXT("S47: quality: ULTRA asked, HIGH applied: 6.9 GB free of 10.0") && Said.Contains(TEXT("ULTRA needs about")) && Said.Contains(TEXT("HIGH runs instead")) && Said.Contains(TEXT("6.9 GB free")) && Said.Contains(TEXT("kept")),
			FString::Printf(TEXT("the log line and the Graphics tab say it: %s"), *Line));

		// the decision as one pure step: asked preset, free MB, the card's MB, output size -> the preset that runs
		const FIntPoint Uhd(3840, 2160);
		struct FCase { const TCHAR* Asked; int32 Free, Total; FIntPoint Size; int32 Reserve; const TCHAR* Expect; };
		const FCase Cases[] = {
			{ TEXT("ultra"), 7115, 10240, Q, R, TEXT("high") },   // Tom, 24 Nov
			{ TEXT("ultra"), 7115, 10240, Q, 0, TEXT("ultra") },  // the same with the reserve off: as 0.9.198 ran
			{ TEXT("ultra"), 7231, 10240, Q, R, TEXT("high") },   // the budget at the RHI's start that day
			{ TEXT("ultra"), 7017, 10240, Q, R, TEXT("high") },   // and a minute into play
			{ TEXT("ultra"), 6243, 10240, Q, R, TEXT("high") },   // 23 Nov
			{ TEXT("ultra"), 7800, 10240, Q, R, TEXT("high") },   // the 10 GB card with a light desktop
			{ TEXT("ultra"), 9000, 12288, Q, R, TEXT("ultra") },  // a 12 GB card: Ultra with the reserve in hand
			{ TEXT("ultra"), 20000, 7115, Q, R, TEXT("high") },   // free never counts over the card's own memory
			{ TEXT("ultra"), 0, 0, Q, R, TEXT("ultra") },         // no budget known: as chosen
			{ TEXT("ultra"), 7115, 10240, Hd, R, TEXT("high") },  // 1920x1080 on Tom's card
			{ TEXT("ultra"), 7800, 10240, Hd, R, TEXT("ultra") }, // and with a light desktop there
			{ TEXT("ultra"), 9500, 10240, Uhd, R, TEXT("high") }, // 3840x2160
			{ TEXT("ultra"), 9500, 10240, Uhd, 0, TEXT("ultra") },
			{ TEXT("high"), 7115, 10240, Q, R, TEXT("high") },
			{ TEXT("high"), 6243, 10240, Q, R, TEXT("high") },
			{ TEXT("high"), 4500, 8192, Q, R, TEXT("verylow") },  // as before the reserve: the reserve does not touch High and lighter
			{ TEXT("medium"), 6243, 10240, Q, R, TEXT("medium") },
			{ TEXT("verylow"), 2000, 4096, Q, R, TEXT("verylow") } };
		bool bCases = true;
		for (const FCase& Case : Cases)
		{
			const FString Runs = AppliedPreset(Case.Asked, Case.Free, Case.Total, Case.Size, Case.Reserve);
			if (Runs != Case.Expect)
			{
				bCases = false;
				Out.Add(FString::Printf(TEXT("     %s asked, %d MB free of %d, %dx%d, reserve %d: %s runs, %s expected"), Case.Asked, Case.Free, Case.Total, Case.Size.X, Case.Size.Y, Case.Reserve, *Runs, Case.Expect));
			}
		}
		Check(bCases, TEXT("asked preset, free and total memory, output size and reserve give the preset that runs (18 cases)"));
		Check(AppliedPreset(TEXT("high"), 4500, 8192, Q, 0) == AppliedPreset(TEXT("high"), 4500, 8192, Q, R), TEXT("High on a short card runs as the same lighter level with and without the reserve"));

		// the reserve only ever weighs on levels heavier than High
		bool bLightSame = true;
		for (const int32 Budget : { 3000, 4500, 5800, 6243, 7115, 9500 })
			for (const FIntPoint& Size : { Q, Hd })
				for (const auto& G : { VeryLow, Low, Medium, High, TomCustom })
				{
					const FS47VramDecision A = Decide(G, Size, Budget, nullptr), B = Decide(G, Size, Budget, nullptr, R);
					bLightSame &= A.Applied == B.Applied && A.Plan.CapText() == B.Plan.CapText() && B.Plan.ReserveMB == 0 && B.ChosenPlan.ReserveMB == 0 && A.bClamped == B.bClamped;
				}
		Check(bLightSame, TEXT("High, Tom's custom High and the lighter levels are decided exactly as before with the reserve on (six budgets, two sizes)"));
		const FS47VramDecision Wide = Decide(Ultra, Q, 8600, nullptr, R), Big = Decide(Ultra, Q, 11000, nullptr, R), Custom = Decide(Scaled, Q, Nov24, nullptr, R);
		Check(!Wide.bClamped && Wide.Plan.Caps > 0 && Wide.Plan.ReserveMB == R && Wide.Plan.NeedMB() + R <= Wide.Plan.UsableMB && !Big.bClamped && Big.Plan.Caps == 0 && Big.Plan.ReserveMB == R,
			FString::Printf(TEXT("Ultra runs where the reserve is in hand: with caps at an 8.6 GB budget (%d + %d of %d MB), untouched at 11 GB"), Wide.Plan.NeedMB(), R, Wide.Plan.UsableMB));
		Check(Custom.Plan.ReserveMB == R && Custom.Plan.bFits && Custom.Plan.NeedMB() + R <= Custom.Plan.UsableMB && Custom.Applied == Scaled,
			FString::Printf(TEXT("a custom level over High (render scale 100) keeps the reserve too: %d + %d of %d MB, %d caps"), Custom.Plan.NeedMB(), R, Custom.Plan.UsableMB, Custom.Plan.Caps));
		// the click from High to Ultra in the menu on Tom's card: High stays, nothing is made again, nothing waits for a settle
		const FS47VramRunning HighRuns{ High, Q, Decide(High, Q, Nov24, nullptr, R).Plan };
		const FS47VramDecision Click = Decide(Ultra, Q, Nov24, &HighRuns, R);
		Check(Click.bClamped && Click.Applied == High && AsBefore(Click.Plan) && Click.Plan.SwitchMB == 0 && !Click.bSwitchOnly && !MovesUp(Click, HighRuns),
			TEXT("High to Ultra in the menu on Tom's card: High stays as it runs, no switch share, no settle"));
	}

	// the pressure step's two pure parts
	Check(!Pressure(6236, 7017, 0, 0) && Pressure(6851, 7024, 0, 0) && Pressure(5000, 7000, 1, 0) && Pressure(5000, 7000, 0, 12) && !Pressure(5000, 0, 0, 0),
		TEXT("pressure: an allocation refused, memory newly demoted or under 256 MB free (24 Nov: not at +5 s with 781 MB free, yes at the end with 173)"));
	Check(PressurePoolMB(401, 1000) == 590 && PressurePoolMB(401, 740) == 590 && PressurePoolMB(100, 1000) == 400 && PressurePoolMB(900, 1000) == 1000 && PressurePoolMB(900, 740) == 740 && PressurePoolMB(0, 400) == 400,
		TEXT("under pressure the texture pool follows the measured demand (401 MB wanted: 590 MB), at least 400 MB, never over the level's pool"));

	// TOWN-VRAM-20261124: the early step's pure parts, on the numbers of Tom's town visit (0.9.201, High, pool 1000, floor 700)
	Check(!Early(5972, 7021, 640) && !Early(6312, 7023, 640) && Early(6484, 7021, 640) && Early(7013, 7024, 640) && !Early(7013, 7024, 0) && !Early(7013, 0, 640),
		TEXT("early: under 640 MB free (24 Nov: not with 1049 or 711 MB free on the way in, yes with 537 at the gas station, 17 s before the first refusal); never with 0 or no budget"));
	Check(EarlyPoolMB(1000, 465, 1000, 700) == 670 && EarlyPoolMB(670, 465, 1000, 700) == 670 && EarlyPoolMB(1000, 840, 1000, 700) == 950 && EarlyPoolMB(950, 840, 1000, 700) == 900
		&& EarlyPoolMB(720, 840, 1000, 700) == 700 && EarlyPoolMB(700, 840, 1000, 700) == 700 && EarlyPoolMB(560, 380, 1000, 700) == 560 && EarlyPoolMB(600, 900, 600, 700) == 600,
		TEXT("early: the texture pool first goes to the demand's (465 MB wanted: 1000 to 670 and stays), then 50 MB a step to the level's floor (840 wanted: 950, 900 ... 700), never up, never over the plan's pool"));
	Check(LinePoolMB(700, 840, 1000, 537, 640) == 700 && LinePoolMB(700, 840, 1000, 839, 640) == 700 && LinePoolMB(700, 840, 1000, 840, 640) == 1000 && LinePoolMB(1000, 465, 1000, 300, 640) == 670
		&& LinePoolMB(700, 840, 1000, 100, 0) == PressurePoolMB(840, 1000),
		TEXT("early: the minute's line gives the pool back only with 840 MB free (640 + 200), still follows a falling demand down, and is the 0.9.201 rule with s47.display.VramEarly 0"));
	Check(WatchHead(60., false, TEXT("diner"), 7981., 2069., 2700, 600) == TEXT("S47: vram: 60 s:") && WatchHead(17.2, true, TEXT("diner>road"), 7991.4, 2067., 660, 152) == TEXT("S47: vram: 17 s at diner>road (7991 2067), 23 % driving:")
		&& WatchHead(5., true, FString(), 0., 0., 0, 0) == TEXT("S47: vram: 5 s at ? (0 0), 0 % driving:"),
		TEXT("the line's head names the area, the place and the share in the truck; with s47.display.VramLogArea 0 it is the line of 0.9.201"));
	Check(GrowPoolMB(630, 671, 1000, 1481) == 940 && GrowPoolMB(630, 671, 1000, 700) == 630 && GrowPoolMB(760, 434, 1000, 1477) == 760 && GrowPoolMB(630, 536, 1000, 1481) == 760
		&& GrowPoolMB(940, 900, 1000, 1481) == 1000 && GrowPoolMB(1000, 914, 1000, 1481) == 1000 && GrowPoolMB(630, 671, 600, 1481) == 630,
		TEXT("the trimmed pool grows back when memory allows (24 Nov 15:28: 1481 MB free, 671 wanted, pool 630: to 940), not at 700 MB free or less, not while the demand is under 85 % of it, never over the plan's pool"));
	return Ok;
}
