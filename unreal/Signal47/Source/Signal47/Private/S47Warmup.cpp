#include "S47Warmup.h"

#include "Containers/Ticker.h"
#include "ContentStreaming.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "PipelineStateCache.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "RenderTimer.h"
#include "RHIStats.h"
#include "S47Bumper.h"
#include "S47HUD.h"
#include "S47Main.h"
#include "S47Startup.h"
#include "S47Theme.h"
#include "S47Walker.h"
#include "ShaderCompiler.h"
#include "ShaderPipelineCache.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Warmup, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarWarmup(TEXT("s47.startup.Warmup"), 1,
		TEXT("WARMUP-20261123: the world's entry (NEW GAME, Continue, a load) plays as the tape tracking: the black stays and an AUTO TRACKING bar fills "
			"while the new world's first frames render unseen and the game is held, then PLAY and the picture fades in. 1 in a player's game; "
			"0 as before (the black lifts 0.25 s after the build); 2 in test and tool runs too. Read at each entry."));
	TAutoConsoleVariable<float> CVarWarmupMin(TEXT("s47.startup.WarmupMin"), 1.5f,
		TEXT("WARMUP-20261123: the least time the tape tracks, in seconds of frames that are not hitches (0: as soon as the PSO queues are empty)."));
	TAutoConsoleVariable<float> CVarWarmupMax(TEXT("s47.startup.WarmupMax"), 3.5f,
		TEXT("WARMUP-20261123: the warmup never lasts longer, in seconds (0.5..6; 0: off, as s47.startup.Warmup 0)."));
	TAutoConsoleVariable<int32> CVarWarmupBoost(TEXT("s47.startup.WarmupBoost"), 1,
		TEXT("WARMUP-20261123: while the tape tracks, 1: Lumen captures four times the surface cache cards a frame (and four times the texels when "
			"384 MB of the video memory budget are free) and the texture streamer makes its full pass every frame, each set back after; "
			"0: the engine's rates as they were."));
	TAutoConsoleVariable<float> CVarWarmupLog(TEXT("s47.startup.WarmupLog"), 60.f,
		TEXT("WARMUP-20261123: seconds of play after the world's entry with one line every 5 s (fps, frame, game, draw and GPU ms, video memory used, "
			"budget and demoted, the texture pool wanted, the PSO queues); 0: none. In a test or tool run only with s47.startup.Warmup 2."));

	constexpr int32 BarCells = 16;
	constexpr double LogEvery = 5.0;
	constexpr uint64 TexelRoomBytes = 384ull << 20;
	constexpr int32 CoverZ = 9000; // over the game's HUD (20) and its panels (30), under the start's loading screen (10000) and tape (10001)

	struct FBoost
	{
		IConsoleVariable* Var = nullptr;
		int32 Was = 0, Set = 0;
		bool bOn = false;
	};

	struct FWarm
	{
		TWeakObjectPtr<US47Main> Main;
		TWeakPtr<SWidget> Cover, Paint;   // the viewport owns the cover
		TFunction<void()> OnDone;
		S47Warmup::FGate Gate;
		S47Warmup::FRun Run;
		double EntryAt = 0, BeginAt = 0, LastAt = 0;
		float WorstMs = 0;
		uint32 Rhi = 0, Left = 0, Jobs = 0;
		uint32 Serial = 0;
		uint64 BeginFrame = 0, DoneFrame = MAX_uint64;
		bool bActive = false, bHeld = false, bPausedByUs = false, bFastBatch = false, bWalkerHeld = false, bWalkerWasActive = false;
		FBoost Boosts[3];                 // Lumen captures a frame, Lumen's capture factor, the streamer's frames for a full pass
	};
	FWarm GWarm;

	struct FMonitor
	{
		TWeakObjectPtr<US47Main> Main;
		double StartAt = 0, WindowAt = 0, LastAt = 0;
		double SumMs = 0, SumGame = 0, SumDraw = 0, SumGpu = 0;
		float WorstMs = 0;
		int32 Lines = 0, Logged = 0, Frames = 0, Menu = 0;
		bool bOn = false;
	};
	FMonitor GMonitor;
	bool GExitHooked = false;

	uint32 SetByOf(const IConsoleVariable* V) { return V ? uint32(V->GetFlags()) & uint32(ECVF_SetByMask) : 0u; }

	IConsoleVariable* Boostable(const TCHAR* Name)
	{
		IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
		return V && S47Warmup::MayBoost(SetByOf(V)) ? V : nullptr;
	}

	void Boost(FBoost& B, IConsoleVariable* V, int32 Want)
	{
		B = FBoost();
		if (!V) return;
		B.Var = V; B.Was = B.Set = V->GetInt();
		if (Want == B.Was) return;
		V->Set(Want, ECVF_SetByCode);
		B.Set = V->GetInt();
		B.bOn = B.Set != B.Was;
	}

	void Restore(FBoost& B)
	{
		// (only when it still holds what the warmup set: a setting changed meanwhile is the newer one)
		if (B.bOn && B.Var && B.Var->GetInt() == B.Set) B.Var->Set(B.Was, ECVF_SetByCode);
		B.bOn = false;
	}

	int32 Mb(uint64 Bytes) { return int32(Bytes >> 20); }
	int32 Mb(int64 Bytes) { return Bytes > 0 ? int32(Bytes >> 20) : 0; }

	void ReadQueues(uint32& Rhi, uint32& Left, uint32& Jobs)
	{
		Rhi = PipelineStateCache::NumActivePrecacheRequests();
		Left = FShaderPipelineCache::NumPrecompilesRemaining();
		Jobs = GShaderCompilingManager ? uint32(FMath::Max(0, GShaderCompilingManager->GetNumRemainingJobs())) : 0u;
	}

	FRHIMemoryStats ReadMemory()
	{
		FRHIMemoryStats Mem;
		if (GDynamicRHI) RHIGetMemoryStats(Mem);
		return Mem;
	}

	void StartMonitor(US47Main* M, double Now)
	{
		GMonitor = FMonitor();
		GMonitor.Lines = S47Warmup::LogLinesFor(CVarWarmupLog.GetValueOnGameThread());
		if (!GMonitor.Lines) return;
		GMonitor.bOn = true;
		GMonitor.Main = M;
		GMonitor.StartAt = GMonitor.WindowAt = GMonitor.LastAt = Now;
	}

	void StepMonitor(double Now)
	{
		FMonitor& Mo = GMonitor;
		if (!Mo.bOn || GWarm.bActive) return;
		const double Dt = FMath::Max(0.0, Now - Mo.LastAt);
		Mo.LastAt = Now;
		++Mo.Frames;
		Mo.SumMs += Dt * 1000.0;
		Mo.WorstMs = FMath::Max(Mo.WorstMs, float(Dt * 1000.0));
		Mo.SumGame += FPlatformTime::ToMilliseconds(GGameThreadTime);
		Mo.SumDraw += FPlatformTime::ToMilliseconds(GRenderThreadTime);
		Mo.SumGpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
		const US47Main* M = Mo.Main.Get();
		if (M && M->bPausedByMenu) ++Mo.Menu;
		const double Span = Now - Mo.WindowAt;
		if (Span < LogEvery) return;
		const double N = FMath::Max(1, Mo.Frames);
		const FRHIMemoryStats Mem = ReadMemory();
		IRenderAssetStreamingManager& Tex = IStreamingManager::Get().GetRenderAssetStreamingManager();
		uint32 Rhi = 0, Left = 0, Jobs = 0;
		ReadQueues(Rhi, Left, Jobs);
		UE_LOG(LogS47Warmup, Display, TEXT("S47: warmup: play +%.0fs: %d frames, %.1f fps (frame %.1f ms, worst %.0f ms; game %.1f, draw %.1f, gpu %.1f ms), %d in a menu; video memory %d of %d MB, %d MB demoted; texture pool %d MB, wanted %d MB, %d MB over; pso queued %u, precompiles %u, shader jobs %u"),
			Now - Mo.StartAt, Mo.Frames, Mo.Frames / FMath::Max(0.001, Span), Mo.SumMs / N, Mo.WorstMs, Mo.SumGame / N, Mo.SumDraw / N, Mo.SumGpu / N, Mo.Menu,
			Mb(Mem.UsedLocal), Mb(Mem.BudgetLocal), Mb(Mem.DemotedLocal), Mb(Tex.GetPoolSize()), Mb(Tex.GetRequiredPoolSize()), Mb(Tex.GetMemoryOverBudget()), Rhi, Left, Jobs);
		Mo.WindowAt = Now;
		Mo.Frames = Mo.Menu = 0;
		Mo.SumMs = Mo.SumGame = Mo.SumDraw = Mo.SumGpu = 0;
		Mo.WorstMs = 0;
		if (++Mo.Logged >= Mo.Lines) Mo.bOn = false;
	}

	void Finish(const TCHAR* Why, bool bCallDone)
	{
		FWarm& W = GWarm;
		if (!W.bActive) return;
		W.bActive = false;
		W.DoneFrame = GFrameCounter;
		for (FBoost& B : W.Boosts) Restore(B);
		if (W.bFastBatch) FShaderPipelineCache::SetBatchMode(FShaderPipelineCache::BatchMode::Background);
		W.bFastBatch = false;
		US47Main* M = W.Main.Get();
		// Losing the window's focus may have opened the pause menu meanwhile: it owns that pause, and its keys
		const bool bMenu = M && M->bPausedByMenu;
		if (W.bPausedByUs && !bMenu && M && M->Hud) UGameplayStatics::SetGamePaused(M->Hud, false);
		W.bPausedByUs = false;
		if (W.bWalkerHeld && M && M->Player) M->Player->SetActive(W.bWalkerWasActive && !bMenu);
		W.bWalkerHeld = false;
		if (!bMenu && M && M->Hud) if (APlayerController* PC = M->Hud->GetOwningPlayerController()) PC->FlushPressedKeys();
		if (const TSharedPtr<SWidget> Cover = W.Cover.Pin()) if (GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Cover.ToSharedRef());
		W.Cover.Reset(); W.Paint.Reset();
		const FRHIMemoryStats Mem = ReadMemory();
		const TCHAR* Reason = Why ? Why : W.Run.End == S47Warmup::EEnd::Quiet ? TEXT("the PSO queues empty") : TEXT("the cap");
		UE_LOG(LogS47Warmup, Display, TEXT("S47: warmup: done after %.2f s (%d frames, %.2f s of them not hitches, worst %.0f ms): %s; pso queued %u, precompiles %u, shader jobs %u; video memory %d of %d MB, %d MB demoted; %s"),
			W.Run.Elapsed, W.Run.Frames, W.Run.Shown, W.WorstMs, Reason, W.Rhi, W.Left, W.Jobs, Mb(Mem.UsedLocal), Mb(Mem.BudgetLocal), Mb(Mem.DemotedLocal),
			bMenu ? TEXT("the pause menu kept, the picture fades in under it") : TEXT("PLAY: the picture fades in"));
		StartMonitor(M, FPlatformTime::Seconds());
		TFunction<void()> Done = MoveTemp(W.OnDone);
		W.OnDone = nullptr;
		if (bCallDone && Done) Done();
	}

	void OnEnginePreExit()
	{
		Finish(TEXT("the game closing"), false);
		GWarm = FWarm();
		GMonitor = FMonitor();
	}

	// The black, the tape's tracking noise rolling down it, the bar under AUTO TRACKING and, at the end, the play sign after PLAY
	// (the words are STextBlocks over this, made once). Drawn from the warmup's state; nothing is allocated per frame.
	class SS47WarmupPaint : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47WarmupPaint) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&)
		{
			SetCanTick(false);
			if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer())
			{
				const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
				const FVector2D Play = Measure->Measure(FString(TEXT("PLAY")), S47Theme::Term(34.f, 2.f));
				if (Play.X > 0 && Play.Y > 0) { PlayW = float(Play.X); LineH = float(Play.Y); }
			}
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(8.0, 8.0); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FSlateBrush* Brush = S47Theme::White();
			const FVector2f Size(G.GetLocalSize());
			auto Rect = [&Out, &G, Brush](int32 OnLayer, float Left, float Top, float Wide, float Tall, const FLinearColor& Tint)
			{
				if (Wide > 0.f && Tall > 0.f && Tint.A > 0.f)
					FSlateDrawElement::MakeBox(Out, OnLayer, G.ToPaintGeometry(FVector2f(Wide, Tall), FSlateLayoutTransform(FVector2f(Left, Top))), Brush, ESlateDrawEffect::None, Tint);
			};
			const S47Warmup::FRun& R = GWarm.Run;
			Rect(Layer, 0.f, 0.f, Size.X, Size.Y, FLinearColor::Black);
			if (!R.bLocked)
			{
				const double Clock = FPlatformTime::Seconds() - GWarm.EntryAt;
				const float Band = Size.Y * 0.07f;
				for (int32 B = 0; B < 2; ++B)
				{
					const float BandY = float(FMath::Frac(Clock * (B ? 0.23 : 0.41) + (B ? 0.55 : 0.0))) * (Size.Y + Band) - Band;
					const float A = B ? 0.035f : 0.06f;
					Rect(Layer + 1, 0.f, BandY, Size.X, Band, FLinearColor(0.62f, 0.62f, 0.6f, A));
					Rect(Layer + 1, 0.f, BandY + Band * 0.42f, Size.X, FMath::Max(1.f, Band * 0.12f), FLinearColor(0.8f, 0.8f, 0.78f, A * 1.8f));
				}
			}
			// the tape's display: its red and cyan edges (SS47Osd), at the words' corner (the label's padding in OsdLabel)
			const float Unit = S47Theme::U, X0 = 96.f * Unit, Y0 = 72.f * Unit;
			const FLinearColor Inks[3] = { FLinearColor(1.f, 0.045f, 0.045f, 0.55f), FLinearColor(0.045f, 0.58f, 1.f, 0.45f), S47Theme::Osd() };
			const float Shift[3] = { 2.f * Unit, -2.f * Unit, 0.f };
			for (int32 I = 0; I < 3; ++I)
			{
				if (R.bLocked)
				{
					// the play sign in rows, as the VT323 pixel draws it
					const float SignH = LineH * 0.56f, SignW = SignH * 0.86f, SignX = X0 + Shift[I] + PlayW + LineH * 0.42f, SignY = Y0 + (LineH - SignH) * 0.5f;
					constexpr int32 Rows = 9;
					for (int32 Row = 0; Row < Rows; ++Row)
					{
						const float Across = 1.f - FMath::Abs(float(Row) - (Rows - 1) * 0.5f) / (Rows * 0.5f);
						Rect(Layer + 2 + I, SignX, SignY + SignH * Row / Rows, SignW * Across, SignH / Rows + 0.5f, Inks[I]);
					}
					continue;
				}
				const int32 Lit = FMath::Clamp(FMath::RoundToInt(R.Progress * BarCells), 0, BarCells);
				const float CellW = 14.f * Unit, CellH = 18.f * Unit, Gap = 5.f * Unit, BarY = Y0 + LineH + 8.f * Unit;
				for (int32 Cell = 0; Cell < BarCells; ++Cell)
				{
					if (Cell >= Lit && I < 2) continue;
					Rect(Layer + 2 + I, X0 + Shift[I] + Cell * (CellW + Gap), BarY, CellW, CellH, Cell < Lit ? Inks[I] : S47Theme::Osd(0.14f));
				}
			}
			return Layer + 5;
		}
	private:
		float LineH = 40.f, PlayW = 80.f;
	};

	// AUTO TRACKING, or PLAY at the end: the tape's display (VT323 in near white with its red and cyan edges)
	TSharedRef<SWidget> OsdLabel(const TCHAR* Words, bool bPlay)
	{
		const FSlateFontInfo Font = S47Theme::Term(34.f, 2.f);
		const FText Text = FText::FromString(Words);
		auto Ink = [&Font, &Text](const FLinearColor& Tint, float Dx) -> TSharedRef<SWidget>
		{
			return SNew(SBox).RenderTransform(FSlateRenderTransform(FVector2f(Dx * S47Theme::U, 0.f)))[SNew(STextBlock).Text(Text).Font(Font).ColorAndOpacity(Tint)];
		};
		return SNew(SOverlay)
			.Visibility_Lambda([bPlay] { return GWarm.Run.bLocked == bPlay ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			+ SOverlay::Slot()[Ink(FLinearColor(1.f, 0.045f, 0.045f, 0.55f), 2.f)]
			+ SOverlay::Slot()[Ink(FLinearColor(0.045f, 0.58f, 1.f, 0.45f), -2.f)]
			+ SOverlay::Slot()[Ink(S47Theme::Osd(), 0.f)];
	}
}

// ---------- the pure parts ----------

S47Warmup::FGate S47Warmup::MakeGate(float MinCvar, float MaxCvar)
{
	FGate G;
	G.MaxSeconds = FMath::Clamp(double(MaxCvar), 0.5, 6.0);
	G.LockSeconds = FMath::Min(G.LockSeconds, G.MaxSeconds * 0.25);
	G.MinSeconds = FMath::Clamp(double(MinCvar), 0.0, G.MaxSeconds - G.LockSeconds);
	return G;
}

void S47Warmup::Advance(FRun& R, const FGate& G, double Dt, bool bQueuesEmpty)
{
	if (R.bDone) return;
	Dt = FMath::Max(0.0, Dt);
	R.Elapsed += Dt;
	++R.Frames;
	const bool bHitch = Dt > G.HitchSeconds;
	if (!bHitch) R.Shown += Dt;
	if (bQueuesEmpty && !bHitch) { R.QuietFor += Dt; ++R.QuietCount; }
	else { R.QuietFor = 0; R.QuietCount = 0; }
	const bool bSettled = R.QuietFor >= G.QuietSeconds && R.QuietCount >= G.QuietFrames;
	// never longer than the cap, PLAY shown or not
	if (R.Elapsed >= G.MaxSeconds)
	{
		if (!R.bLocked) R.End = bSettled ? EEnd::Quiet : EEnd::Cap;
		R.bLocked = R.bDone = true;
		R.Progress = 1.f;
		return;
	}
	if (R.bLocked)
	{
		if (R.Elapsed - R.LockAt >= G.LockSeconds) R.bDone = true;
		return;
	}
	if ((bSettled && R.Shown >= G.MinSeconds) || R.Elapsed >= G.MaxSeconds - G.LockSeconds)
	{
		R.bLocked = true;
		R.LockAt = R.Elapsed;
		R.Progress = 1.f;
		R.End = bSettled ? EEnd::Quiet : EEnd::Cap;
		return;
	}
	// the bar: toward the least time once the queues are quiet, toward the cap while they are not; it never goes back, and fills at PLAY
	const double Toward = bSettled ? G.MinSeconds : G.MaxSeconds - G.LockSeconds;
	const double Clock = bSettled ? R.Shown : R.Elapsed;
	R.Progress = FMath::Max(R.Progress, float(FMath::Min(0.94, Clock / FMath::Max(0.05, Toward))));
}

bool S47Warmup::ShouldRun(int32 Mode, float MaxCvar, bool bToolRun, bool bCanRender, bool bNoStartup)
{
	return Mode != 0 && MaxCvar > 0.f && bCanRender && !bNoStartup && (Mode >= 2 || !bToolRun);
}

bool S47Warmup::MayBoost(uint32 SetBy)
{
	return SetBy < uint32(ECVF_SetByConsoleVariablesIni) || SetBy == uint32(ECVF_SetByCode);
}

int32 S47Warmup::BoostedCaptures(int32 Was) { return Was <= 0 ? Was : FMath::Max(Was, FMath::Min(Was * 4, 2400)); }
int32 S47Warmup::BoostedFactor(int32 Was, bool bRoom) { return !bRoom || Was <= 16 ? Was : FMath::Max(16, Was / 4); }
bool S47Warmup::RoomForTexels(uint64 BudgetBytes, uint64 UsedBytes) { return BudgetBytes > 0 && BudgetBytes > UsedBytes && BudgetBytes - UsedBytes >= TexelRoomBytes; }
int32 S47Warmup::LogLinesFor(float Seconds) { return Seconds <= 0.f ? 0 : FMath::Clamp(FMath::CeilToInt(Seconds / float(LogEvery)), 1, 120); }

// ---------- the game ----------

bool S47Warmup::Begin(US47Main* M, TFunction<void()> OnDone)
{
	const double Now = FPlatformTime::Seconds();
	// (a second entry while one tracks: the first is set back first; the new one keeps the black the entry has just put up)
	Finish(TEXT("a new entry"), false);
	if (!GExitHooked) { GExitHooked = true; FCoreDelegates::OnEnginePreExit.AddStatic(&OnEnginePreExit); }
	const int32 Mode = CVarWarmup.GetValueOnGameThread();
	const float MaxCvar = CVarWarmupMax.GetValueOnGameThread();
	const bool bToolRun = S47Bumper::IsToolRun(FCommandLine::Get(), FApp::IsUnattended());
	const bool bNoStartup = FParse::Param(FCommandLine::Get(), TEXT("S47NoStartup"));
	const TCHAR* Off = !ShouldRun(Mode, MaxCvar, bToolRun, FApp::CanEverRender(), bNoStartup)
		? (Mode == 0 || MaxCvar <= 0.f ? TEXT("s47.startup.Warmup 0") : bToolRun && Mode < 2 ? TEXT("a test or tool run") : TEXT("no rendering or -S47NoStartup"))
		: !M || !M->Hud || !GEngine || !GEngine->GameViewport ? TEXT("no game viewport") : S47Startup::Blocking() ? TEXT("the start's loading screen is up") : nullptr;
	if (Off)
	{
		UE_LOG(LogS47Warmup, Display, TEXT("S47: warmup: off (%s); the black lifts 0.25 s after the build, as before"), Off);
		if (!bToolRun || Mode >= 2) StartMonitor(M, Now); // (a test's log stays as it was)
		return false;
	}
	FWarm& W = GWarm;
	const uint32 Serial = W.Serial + 1;
	W = FWarm();
	W.Serial = Serial;
	W.Main = M;
	W.OnDone = MoveTemp(OnDone);
	W.Gate = MakeGate(CVarWarmupMin.GetValueOnGameThread(), MaxCvar);
	W.EntryAt = W.BeginAt = W.LastAt = Now;
	W.BeginFrame = GFrameCounter;
	W.bActive = true;
	GMonitor = FMonitor(); // (it begins when the picture does)
	// (the game is held from the frame after next on, in Tick: until then it runs as before, under the cover)
	ReadQueues(W.Rhi, W.Left, W.Jobs);
	if (W.Left) { FShaderPipelineCache::SetBatchMode(FShaderPipelineCache::BatchMode::Fast); W.bFastBatch = true; }
	const FRHIMemoryStats Mem = ReadMemory();
	const bool bRoom = RoomForTexels(Mem.BudgetLocal, Mem.UsedLocal);
	if (CVarWarmupBoost.GetValueOnGameThread() != 0)
	{
		if (IConsoleVariable* V = Boostable(TEXT("r.LumenScene.SurfaceCache.CardCapturesPerFrame"))) Boost(W.Boosts[0], V, BoostedCaptures(V->GetInt()));
		if (IConsoleVariable* V = Boostable(TEXT("r.LumenScene.SurfaceCache.CardCaptureFactor"))) Boost(W.Boosts[1], V, BoostedFactor(V->GetInt(), bRoom));
		if (IConsoleVariable* V = Boostable(TEXT("r.Streaming.FramesForFullUpdate"))) Boost(W.Boosts[2], V, FMath::Min(V->GetInt(), 1));
	}
	const TSharedRef<SS47WarmupPaint> Paint = SNew(SS47WarmupPaint);
	// (the black takes the pointer, so a click meant for the game does not reach a pause menu the window's focus may open under it)
	const TSharedRef<SWidget> Cover = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot()[Paint]
		+ SOverlay::Slot()[S47Theme::Scanlines(0.1f)]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(S47Theme::Pad(96.f, 72.f, 0.f, 0.f))[OsdLabel(TEXT("AUTO TRACKING"), false)]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(S47Theme::Pad(96.f, 72.f, 0.f, 0.f))[OsdLabel(TEXT("PLAY"), true)];
	GEngine->GameViewport->AddViewportWidgetContent(Cover, CoverZ);
	W.Cover = Cover;
	W.Paint = Paint;
	// a safety: whatever stops the HUD's tick, the picture comes a few seconds after the cap at the latest
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Serial](float)
	{
		if (GWarm.bActive && GWarm.Serial == Serial) Finish(TEXT("the safety timer"), true);
		return false;
	}), float(W.Gate.MaxSeconds + 3.0));
	auto Rate = [](const FBoost& B) { return B.Var ? FString::Printf(TEXT("%d->%d"), B.Was, B.Set) : FString(TEXT("as set")); };
	UE_LOG(LogS47Warmup, Display, TEXT("S47: warmup: begin at the world's entry: the tape tracks %.1f..%.1f s, the game held after its first step; pso queued %u, precompiles %u, shader jobs %u; Lumen cards a frame %s, capture factor %s (%d MB of %d free), the streamer's frames for a full pass %s"),
		W.Gate.MinSeconds, W.Gate.MaxSeconds, W.Rhi, W.Left, W.Jobs, *Rate(W.Boosts[0]), *Rate(W.Boosts[1]),
		Mem.BudgetLocal > Mem.UsedLocal ? Mb(Mem.BudgetLocal - Mem.UsedLocal) : 0, Mb(Mem.BudgetLocal), *Rate(W.Boosts[2]));
	return true;
}

void S47Warmup::Tick()
{
	const double Now = FPlatformTime::Seconds();
	StepMonitor(Now);
	FWarm& W = GWarm;
	if (!W.bActive) return;
	US47Main* M = W.Main.Get();
	if (!M || M->Mode != US47Main::EMode::Play) { Finish(TEXT("the game left play"), true); return; }
	// The entry's frame and the next stay the game's, as they were: Linux delivers the click or key that starts the game after the
	// world's tick, so the game's first step after the build (the systems that make their parts on it) is on the next frame's
	// HUD tick, and runs there under the cover with that frame's time, as before.
	if (GFrameCounter <= W.BeginFrame + 1) return;
	if (!W.bHeld)
	{
		// the game held as by the pause: its actors stand, and AS47HUD::Tick skips its step while Blocking; the tape's clock starts
		// on the first frame it is on the screen (the entry's frame, the land's build and its first draw, are not counted)
		W.bHeld = true;
		if (M->Hud && !UGameplayStatics::IsGamePaused(M->Hud)) W.bPausedByUs = UGameplayStatics::SetGamePaused(M->Hud, true);
		// (and the walker's keys and look, should the pause not take, as S47Startup holds them)
		if (M->Player) { W.bWalkerHeld = true; W.bWalkerWasActive = M->Player->IsActive(); M->Player->SetActive(false); }
		W.BeginAt = W.LastAt = Now;
		UE_LOG(LogS47Warmup, Display, TEXT("S47: warmup: the tape tracks (paused here %d, %.2f s after the entry)"), W.bPausedByUs ? 1 : 0, Now - W.EntryAt);
		return;
	}
	const double Dt = Now - W.LastAt;
	W.LastAt = Now;
	W.WorstMs = FMath::Max(W.WorstMs, float(Dt * 1000.0));
	ReadQueues(W.Rhi, W.Left, W.Jobs);
	Advance(W.Run, W.Gate, Dt, !W.Rhi && !W.Left && !W.Jobs);
	if (const TSharedPtr<SWidget> Paint = W.Paint.Pin()) Paint->Invalidate(EInvalidateWidgetReason::Paint);
	if (W.Run.bDone) Finish(nullptr, true);
}

bool S47Warmup::Blocking() { return (GWarm.bActive && GFrameCounter > GWarm.BeginFrame + 1) || GFrameCounter == GWarm.DoneFrame; }

// ---------- self test ----------

bool S47Warmup::SelfTest(TArray<FString>& Out)
{
	bool bOk = true;
	auto Check = [&Out, &bOk](const TCHAR* Name, bool bPass, const FString& Got = FString())
	{
		Out.Add(bPass ? FString::Printf(TEXT("ok  warmup: %s"), Name) : FString::Printf(TEXT("FAIL warmup: %s %s"), Name, *Got));
		bOk &= bPass;
	};
	// a run of frames: Dt for the frame, the queues empty from QuietFrom on; up to 10000 frames
	struct FSim { FRun R; double MaxProgressDrop = 0; double ShownAtLock = -1; int32 Frames = 0; };
	auto Sim = [](const FGate& G, TFunctionRef<double(int32)> Dt, TFunctionRef<bool(int32)> Quiet)
	{
		FSim S;
		float Last = 0.f;
		for (int32 F = 0; F < 10000 && !S.R.bDone; ++F)
		{
			const bool bWasLocked = S.R.bLocked;
			Advance(S.R, G, Dt(F), Quiet(F));
			S.MaxProgressDrop = FMath::Max(S.MaxProgressDrop, double(Last - S.R.Progress));
			Last = S.R.Progress;
			if (!bWasLocked && S.R.bLocked) S.ShownAtLock = S.R.Shown;
			S.Frames = F + 1;
		}
		return S;
	};
	const FGate G = MakeGate(1.5f, 3.5f);
	Check(TEXT("the defaults: 1.5 s least, 3.5 s cap, PLAY 0.35 s"), FMath::IsNearlyEqual(G.MinSeconds, 1.5) && FMath::IsNearlyEqual(G.MaxSeconds, 3.5) && FMath::IsNearlyEqual(G.LockSeconds, 0.35),
		FString::Printf(TEXT("%.2f %.2f %.2f"), G.MinSeconds, G.MaxSeconds, G.LockSeconds));
	{
		const FGate Big = MakeGate(9.f, 20.f), Small = MakeGate(-1.f, 0.1f);
		Check(TEXT("the cap never past 6 s, the least time inside it"), FMath::IsNearlyEqual(Big.MaxSeconds, 6.0) && Big.MinSeconds <= Big.MaxSeconds - Big.LockSeconds + 1e-9,
			FString::Printf(TEXT("%.2f %.2f"), Big.MinSeconds, Big.MaxSeconds));
		Check(TEXT("a cap under 0.5 s is 0.5 s, no least time below 0, PLAY a quarter of it"), FMath::IsNearlyEqual(Small.MaxSeconds, 0.5) && Small.MinSeconds == 0.0 && Small.LockSeconds <= 0.125 + 1e-9,
			FString::Printf(TEXT("%.2f %.2f %.3f"), Small.MinSeconds, Small.MaxSeconds, Small.LockSeconds));
	}
	{
		// quiet queues at 60 fps: PLAY after the least time, the picture 0.35 s later
		const FSim S = Sim(G, [](int32) { return 1.0 / 60.0; }, [](int32) { return true; });
		Check(TEXT("quiet queues: done at the least time and PLAY, by the queues"), S.R.bDone && S.R.End == EEnd::Quiet && S.R.Elapsed >= 1.5 + 0.35 - 1e-6 && S.R.Elapsed <= 1.5 + 0.35 + 3.0 / 60.0,
			FString::Printf(TEXT("done %d end %d after %.3f"), S.R.bDone, int32(S.R.End), S.R.Elapsed));
		Check(TEXT("the bar never goes back and is full at the end"), S.MaxProgressDrop <= 0.0 && S.R.Progress >= 1.f, FString::Printf(TEXT("drop %.3f last %.2f"), S.MaxProgressDrop, S.R.Progress));
	}
	{
		// the queues never empty at 22 fps: the cap, never past it by more than a frame
		const FSim S = Sim(G, [](int32) { return 0.045; }, [](int32) { return false; });
		Check(TEXT("busy queues: done at the cap"), S.R.bDone && S.R.End == EEnd::Cap && S.R.Elapsed >= 3.5 - 1e-6 && S.R.Elapsed <= 3.5 + 0.045 + 1e-6,
			FString::Printf(TEXT("done %d end %d after %.3f"), S.R.bDone, int32(S.R.End), S.R.Elapsed));
		Check(TEXT("busy queues: PLAY on the screen before the cap"), S.R.LockAt >= 3.5 - 0.35 - 1e-6 && S.R.LockAt <= 3.5 - 0.35 + 0.045 + 1e-6, FString::Printf(TEXT("lock at %.3f"), S.R.LockAt));
	}
	{
		// a PSO compiled on the first draw (a 0.9 s frame), then 45 ms frames and quiet queues: the tape still shows its least time
		const FSim S = Sim(G, [](int32 F) { return F == 0 ? 0.9 : 0.045; }, [](int32 F) { return F > 0; });
		Check(TEXT("a first-draw hitch does not count as time the tape was seen"), S.R.End == EEnd::Quiet && S.ShownAtLock >= 1.5 - 1e-6 && S.R.Elapsed <= 3.5 + 1e-6,
			FString::Printf(TEXT("end %d shown at lock %.3f after %.3f"), int32(S.R.End), S.ShownAtLock, S.R.Elapsed));
	}
	{
		// one frame of 5 s (a stall): over at once, never waiting on past the cap
		const FSim S = Sim(G, [](int32 F) { return F == 2 ? 5.0 : 0.016; }, [](int32) { return true; });
		Check(TEXT("a stall longer than the cap ends it on that frame"), S.R.bDone && S.Frames == 3, FString::Printf(TEXT("frames %d"), S.Frames));
	}
	{
		// every frame a hitch (a slow machine at 4 fps): the cap
		const FSim S = Sim(G, [](int32) { return 0.25; }, [](int32) { return true; });
		Check(TEXT("only hitches: the cap"), S.R.bDone && S.R.End == EEnd::Cap && S.R.Elapsed <= 3.5 + 0.25 + 1e-6, FString::Printf(TEXT("end %d after %.3f"), int32(S.R.End), S.R.Elapsed));
	}
	{
		// no least time: PLAY as soon as the queues have been quiet 0.35 s over 10 frames
		const FGate Fast = MakeGate(0.f, 3.5f);
		const FSim S = Sim(Fast, [](int32) { return 1.0 / 60.0; }, [](int32) { return true; });
		Check(TEXT("WarmupMin 0: done once the queues are quiet"), S.R.End == EEnd::Quiet && S.R.Elapsed <= 0.35 + 0.35 + 3.0 / 60.0, FString::Printf(TEXT("after %.3f"), S.R.Elapsed));
	}
	{
		// queues that empty and fill again: the quiet time starts over
		const FSim S = Sim(G, [](int32) { return 1.0 / 60.0; }, [](int32 F) { return F % 15 != 0; });
		Check(TEXT("a queue that refills restarts the quiet time (the cap)"), S.R.End == EEnd::Cap, FString::Printf(TEXT("end %d"), int32(S.R.End)));
	}
	Check(TEXT("on in a player's game"), ShouldRun(1, 3.5f, false, true, false));
	Check(TEXT("off in a test or tool run unless 2"), !ShouldRun(1, 3.5f, true, true, false) && ShouldRun(2, 3.5f, true, true, false));
	Check(TEXT("0 off, WarmupMax 0 off, no rendering off, -S47NoStartup off"), !ShouldRun(0, 3.5f, false, true, false) && !ShouldRun(1, 0.f, false, true, false) && !ShouldRun(1, 3.5f, false, false, false) && !ShouldRun(1, 3.5f, false, true, true));
	Check(TEXT("boost only what the game's code, a profile, an ini's settings or the engine set"), MayBoost(uint32(ECVF_SetByConstructor)) && MayBoost(uint32(ECVF_SetByScalability)) && MayBoost(uint32(ECVF_SetByDeviceProfile)) && MayBoost(uint32(ECVF_SetByCode)));
	Check(TEXT("never what an ini's [ConsoleVariables], a hotfix, the command line or the console set"), !MayBoost(uint32(ECVF_SetByConsoleVariablesIni)) && !MayBoost(uint32(ECVF_SetByHotfix)) && !MayBoost(uint32(ECVF_SetByCommandline)) && !MayBoost(uint32(ECVF_SetByConsole)));
	Check(TEXT("Lumen cards a frame: 300 -> 1200, at most 2400, never lowered"), BoostedCaptures(300) == 1200 && BoostedCaptures(1000) == 2400 && BoostedCaptures(3000) == 3000 && BoostedCaptures(0) == 0,
		FString::Printf(TEXT("%d %d %d"), BoostedCaptures(300), BoostedCaptures(1000), BoostedCaptures(3000)));
	Check(TEXT("Lumen texels: 1/64 -> 1/16 only with room, never past 1/16"), BoostedFactor(64, true) == 16 && BoostedFactor(64, false) == 64 && BoostedFactor(16, true) == 16 && BoostedFactor(12, true) == 12 && BoostedFactor(128, true) == 32);
	Check(TEXT("room for the texels: 384 MB of the budget free (Tom's 6243 MB card at 5600 MB yes, at 5900 MB no, no budget no)"),
		RoomForTexels(6243ull << 20, 5600ull << 20) && !RoomForTexels(6243ull << 20, 5900ull << 20) && !RoomForTexels(0, 0) && !RoomForTexels(6243ull << 20, 7000ull << 20));
	Check(TEXT("the log: a line every 5 s for 60 s is 12 lines; 0 none; at most 120"), LogLinesFor(60.f) == 12 && LogLinesFor(0.f) == 0 && LogLinesFor(3.f) == 1 && LogLinesFor(10000.f) == 120);
	return bOk;
}
