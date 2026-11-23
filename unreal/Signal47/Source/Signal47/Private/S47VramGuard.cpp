#include "S47VramGuard.h"

#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "RHIStats.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Vram, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CvVramGuard(TEXT("s47.display.VramGuard"), 1,
		TEXT("VRAM-GUARD-20261123: 1 on: each graphics level's big GPU users are capped only when it would not fit the driver's video memory budget, ")
		TEXT("and a level that still does not fit runs as the next preset that does (logged, and said on the Graphics tab; the choice is kept). ")
		TEXT("Automated runs only log it. 0 off: the 0.9.185 values. 2 on in automated runs too. Read at the start and at each graphics or display change."));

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
		R.Rays = HardwareRays(G) ? FMath::Max(P.RayGeometryPoolMB, RayGeometryReferencedMB) + (Reflection == 3 ? HitLightingMB : 0) : 400.;
		R.Shadows = G.Shadows > 0 ? P.ShadowPages * ShadowPageMB : 0.;
		// the surface cache's layers, about 19 bytes a texel (3584: about 240 MB in the dump), the radiance cache (probe 16: 20 MiB,
		// probe 32: 72 MiB) and the rest of the Lumen scene
		R.Lumen = G.IndirectLighting > 0 ? MB(double(P.LumenAtlas) * P.LumenAtlas, 19.) + (G.IndirectLighting == 2 ? 72. : 20.) + 60. : 0.;
		R.Reflections = Reflection >= 2 ? MB(In, 8. * 3. * (Reflection == 3 ? 1. : .25)) : Reflection == 1 ? MB(In, 16.) : 0.;
		// TSR's history is at the output size times its own percentage, about 20 bytes a pixel (230 + 60 MB at 200 % in the dump)
		R.Tsr = MB(Out * (P.TsrHistoryPercent / 100.) * (P.TsrHistoryPercent / 100.), 20.);
		R.Internal = MB(In, G.IndirectLighting > 0 ? 60. : 35.);
		R.Output = MB(Out, 30.);
		// RDG's transient heaps, 128 MB each: five at High 60 % (640 MB), about nine at Ultra 100 %
		const double Transient = G.IndirectLighting > 0 ? 380. + MB(In, 190.) : 300. + MB(In, 150.);
		R.Transient = FMath::CeilToDouble(Transient / 128.) * 128.;
		if (G.Fog > 0)
		{
			const double Px = G.Fog == 2 ? 8. : 16., Z = G.Fog == 2 ? 96. : 64.;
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
	FS47VramDecision DecideFrom(const FS47GraphicsSettings& InChosen, FIntPoint Output, int32 BudgetMB, const FS47VramRunning* Before)
	{
		using namespace S47VramGuard;
		FS47VramDecision D;
		D.Chosen = InChosen; D.Chosen.Normalize();
		D.Applied = D.Chosen; D.Output = Output; D.BudgetMB = BudgetMB;
		const int32 Usable = UsableMB(BudgetMB);
		D.Plan = D.ChosenPlan = Plan(D.Chosen, Output, Usable, Before);
		if (D.Plan.bFits) return D;
		// the presets no heavier than the chosen level at its lightest, from the top down: the first that fits runs
		const int32 Lightest = Plan(D.Chosen, Output, 1, nullptr).EstimateMB;
		for (const TCHAR* Id : { TEXT("ultra"), TEXT("high"), TEXT("medium"), TEXT("low"), TEXT("verylow") })
		{
			const FS47GraphicsSettings Next = FS47GraphicsSettings::ForPreset(Id);
			if (Next == D.Chosen || Plan(Next, Output, 1, nullptr).EstimateMB > Lightest) continue;
			const FS47VramPlan P = Plan(Next, Output, Usable, Before);
			if (P.bFits) { D.Applied = Next; D.Plan = P; D.bClamped = true; return D; }
		}
		// nothing fits: the lightest preset with every cap, if it is lighter than the choice
		const FS47GraphicsSettings VeryLow = FS47GraphicsSettings::ForPreset(TEXT("verylow"));
		if (VeryLow != D.Chosen && Plan(VeryLow, Output, 1, nullptr).EstimateMB < Lightest)
		{
			D.Applied = VeryLow; D.Plan = Plan(VeryLow, Output, Usable, Before); D.bClamped = true;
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
	P.ShadowPages = G.Shadows == 3 ? 4096 : 2048;
	P.LumenAtlas = G.IndirectLighting == 2 ? 4096 : G.IndirectLighting == 1 ? 3584 : 2048;
	P.TsrHistoryPercent = G.AntiAliasing >= 3 ? 200 : 100;
	P.bLegacy = true;
	return P;
}

FS47VramPlan S47VramGuard::Plan(const FS47GraphicsSettings& In, FIntPoint Output, int32 Usable, const FS47VramRunning* Before)
{
	FS47GraphicsSettings G = In; G.Normalize();
	// the level as it was, with the wide ray pool wherever High's hardware tracing runs: the budget decides it now, not the card's size
	FS47VramPlan P = Legacy(G, G.Detail >= 1 && HardwareRays(G));
	P.UsableMB = FMath::Max(0, Usable);
	P.bLegacy = P.UsableMB <= 0;
	// Review of 4137b6d55: the switch share only for a move to a heavier level than the one running (at its values, at this size).
	// The level that runs fit; a lighter one keeps less of everything, and counting the old level's parts against it pushed a move
	// down (Ultra to High) further down still.
	if (Before && EstimateMB(G, Output, P) <= RunningMB(*Before)) Before = nullptr;
	auto Measure = [&]
	{
		P.RayResidentMB = HardwareRays(G) ? FMath::Max(P.RayGeometryPoolMB, RayGeometryReferencedMB) : 0;
		P.EstimateMB = EstimateMB(G, Output, P);
		P.SwitchMB = Before ? SwitchShare(*Before, G, Output, P) : 0;
		P.bFits = P.UsableMB <= 0 || P.NeedMB() <= P.UsableMB;
	};
	Measure();
	if (P.bLegacy) return P;
	// the caps, the least visible first, each only while the level is still over
	if (!P.bFits && P.RayGeometryPoolMB > 400) { P.RayGeometryPoolMB = 400; ++P.Caps; Measure(); }        // only unreferenced geometry goes
	if (!P.bFits && P.TsrHistoryPercent > 150) { P.TsrHistoryPercent = 150; ++P.Caps; Measure(); }      // Ultra AA: 150 % of 200 %
	if (!P.bFits && G.IndirectLighting > 0 && P.LumenAtlas > 3072) { P.LumenAtlas -= 512; ++P.Caps; Measure(); } // 4096 -> 3584, 3584 -> 3072
	if (!P.bFits && G.Shadows > 0 && P.ShadowPages > 3072) { P.ShadowPages = 3072; ++P.Caps; Measure(); }  // Ultra shadows: 3072 of 4096
	if (!P.bFits)
	{
		// the streamed textures take what is left, down to the level's floor (textures soften a mip on the far side of the pool)
		const double Room = P.UsableMB - (P.NeedMB() - TextureTerm(G, Output, P.TexturePoolMB));
		const int32 Pool = FMath::Clamp(int32(Room / PoolOvershoot) / 10 * 10, TextureFloor(G.Textures), P.TexturePoolMB);
		if (Pool < P.TexturePoolMB) { P.TexturePoolMB = Pool; ++P.Caps; Measure(); }
	}
	return P;
}

FS47VramDecision S47VramGuard::Decide(const FS47GraphicsSettings& InChosen, FIntPoint Output, int32 BudgetMB, const FS47VramRunning* Before)
{
	FS47VramDecision D = DecideFrom(InChosen, Output, BudgetMB, Before);
	// held lighter (a lighter preset, or caps) only because of the switch's share: in steady state the choice runs fuller, and the
	// guard checks it again once the old level's parts are gone (Settle)
	if (Before && (D.bClamped || D.Plan.Caps > 0 || !D.Plan.bFits))
	{
		const FS47VramDecision Steady = DecideFrom(InChosen, Output, BudgetMB, nullptr);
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

FString S47VramGuard::NoticeText(const FS47VramDecision& D)
{
	const double Margin = FMath::Max(0, D.BudgetMB - UsableMB(D.BudgetMB));
	if (!D.bClamped && !D.Plan.bLegacy && !D.Plan.bFits)
		return FString::Printf(TEXT("Video memory: %s needs about %.1f GB at %dx%d, and the graphics card has %.1f GB free for the game. Closing other programs or a lower resolution may help."),
			*LevelName(D.Applied), (D.Plan.NeedMB() + Margin) / 1024., D.Output.X, D.Output.Y, D.BudgetMB / 1024.);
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
	const double Need = (D.ChosenPlan.NeedMB() + Margin) / 1024.;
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
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.TextureQuality"))) Group = V->GetInt();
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
	if (Mode <= 0 || Mach.BudgetMB <= 0)
	{
		GActive = false;
		UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard: %d MB, level %s at %dx%d as chosen (%s)"), Mach.BudgetMB, *Level, O.X, O.Y,
			Mode <= 0 ? TEXT("s47.display.VramGuard 0: the 0.9.185 values") : TEXT("no memory budget from the RHI"));
		GRunning = FS47VramRunning{ Chosen, O, LegacyForEngine(Chosen) };
		return Chosen;
	}
	FS47VramDecision D = Decide(Chosen, O, Mach.BudgetMB, Before);
	KeepUnderLegacy(D.Plan, D.Applied);
	if (Mode == 1 && bAutomatedRun)
	{
		GActive = false;
		UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard: %d MB, level %s at %dx%d %s (need %d of %d MB usable); automated run: level and 0.9.185 values kept"),
			Mach.BudgetMB, *Level, O.X, O.Y, *Verdict(D), D.Plan.NeedMB(), D.Plan.UsableMB);
		GRunning = FS47VramRunning{ Chosen, O, LegacyForEngine(Chosen) };
		return Chosen;
	}
	GActive = true;
	GNotice = NoticeText(D);
	UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard: %d MB, level %s at %dx%d %s (need %d MB = %d + %d switching, of %d MB usable; %s; %s, dedicated %d MB, in use %d MB; %d caps: %s)"),
		Mach.BudgetMB, *Level, O.X, O.Y, *Verdict(D), D.Plan.NeedMB(), D.Plan.EstimateMB, D.Plan.SwitchMB, D.Plan.UsableMB,
		D.bClamped ? *FString::Printf(TEXT("%s would need %d MB"), *Level, D.ChosenPlan.NeedMB()) : TEXT("as chosen"),
		Mach.Source, Mach.DedicatedMB, Mach.UsedMB, D.Plan.Caps, *D.Plan.CapText());
	if (!GNotice.IsEmpty()) UE_LOG(LogS47Vram, Display, TEXT("S47: vram guard notice: %s"), *GNotice);
	GRunning = FS47VramRunning{ D.Applied, O, D.Plan };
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
	FS47VramDecision D = Decide(GLast.Chosen, O, Mach.BudgetMB, &Held);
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
	GRunning = FS47VramRunning{ D.Applied, O, D.Plan };
	// still short of the choice, but higher: one more check (each step runs fuller, so this ends)
	if (D.bSwitchOnly) { GLast = D; GSettleAt = FPlatformTime::Seconds() + SettleSeconds; }
	OutApplied = D.Applied;
	return true;
}

FS47VramPlan S47VramGuard::PlanForApply(const FS47GraphicsSettings& InApplied)
{
	FS47GraphicsSettings A = InApplied; A.Normalize();
	if (GActive && GRunning.IsSet() && GRunning->Settings == A && !GRunning->Plan.bLegacy) return GRunning->Plan;
	// a direct caller (the native lighting's first High, the review tours) with the guard planning: the same caps, from a cold start
	if (GActive)
	{
		const FMachine Mach = ReadMachine();
		FS47VramPlan P = Plan(A, Mach.Output, UsableMB(Mach.BudgetMB), nullptr);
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
	for (const auto& G : { VeryLow, Low, Medium, High, Ultra })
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
		for (const auto& G : { VeryLow, Low, Medium, High, Ultra, TomCustom })
		{
			const FS47VramPlan P = Plan(G, Q, UsableMB(Budget), nullptr), Old = Legacy(G, G.Detail >= 1 && G.IndirectLighting > 0 && G.bHardwareRayTracing);
			if (P.TexturePoolMB > Old.TexturePoolMB || P.TexturePoolMB < FMath::Min(Old.TexturePoolMB, TextureFloor(G.Textures)) || P.ShadowPages > Old.ShadowPages || P.LumenAtlas > Old.LumenAtlas
				|| P.TsrHistoryPercent > Old.TsrHistoryPercent || P.RayGeometryPoolMB > Old.RayGeometryPoolMB || (P.bFits && P.NeedMB() > P.UsableMB))
			{
				bCapsDown = false;
				Out.Add(FString::Printf(TEXT("     %s at a %d MB budget: %s"), *G.PresetId(), Budget, *P.CapText()));
			}
		}
	Check(bCapsDown, TEXT("caps never rise above 0.9.185 nor the texture pool under its floor, at seven budgets and six levels"));
	return Ok;
}
