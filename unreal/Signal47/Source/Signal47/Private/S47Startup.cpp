#include "S47Startup.h"
#if PLATFORM_LINUX && !WITH_EDITOR
#include "Misc/DelayedAutoRegister.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "MoviePlayer.h"
#include "PipelineStateCache.h"
#include "PipelineFileCache.h"
#include "S47Audio.h"
#if WITH_EDITOR
#include "NiagaraSystem.h"
#include "S47Fx.h"
#include "S47FxPass.h"
#include "S47SkyFlicker.h"
#endif
#include "S47Bumper.h"
#include "S47Main.h"
#include "S47Pointer.h"
#include "S47Theme.h"
#include "S47TownRemodel.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Serialization/Archive.h"
#include "ShaderCompiler.h"
#include "ShaderPipelineCache.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Startup, Log, All);

// LAG-STARTUP-20261126
static TAutoConsoleVariable<int32> CVarStartupStepLog(TEXT("s47.startup.StepLog"), 1,
	TEXT("LAG-STARTUP-20261126: 1 a log line for each startup step of 50 ms or more (S47Startup::Mark: what the long first frames spent); 0 none. Log only."));
static TAutoConsoleVariable<int32> CVarStartupQuickReady(TEXT("s47.startup.QuickReady"), 1,
	TEXT("LAG-STARTUP-20261126: 0 enforces a 3 s floor after title preparation; "
		"1 (default) drops the 3 s floor to 1.25 s so READY triggers as soon as the queues have been quiet for 1.25 s and 45 rendered frames. Read each frame."));

namespace
{
	struct FStartupState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APlayerController> PC;
		TWeakObjectPtr<US47Main> Main;
		TSharedPtr<SWidget> Screen;
		TWeakPtr<SWidget> PreviousFocus;
		TFunction<void()> OnReady;
		TUniquePtr<FArchive> Trace;
		double BeginAt = 0, PreparedAt = 0, ReadyAt = 0, LastFrameAt = 0, QuietAt = 0, LastScanAt = 0, LastLogAt = 0;
		uint32 Remaining = 0, RhiRequests = 0, MaterialJobs = 0, ShaderJobs = 0, Components = 0;
		uint32 QuietFrames = 0;
		uint64 ReadyFrame = 0;
		bool bStarted = false, bPrepared = false, bReady = false, bBypass = false, bPausedByUs = false, bMenuPausedAtPrepare = false;
		bool bCursor = false, bWebTickWhenPaused = false, bPlayerActive = false, bAudioSuspended = false, bShotRequested = false;
		int32 VisibleSecond = -1, VisibleFrames = 0;
		double VisibleMaxMs = 0;
		TArray<TWeakObjectPtr<UPrimitiveComponent>> Primitives;
	};
	FStartupState GStartup;
	FDelegateHandle GPreLoadMap;
	TOptional<FIntPoint> GRequestedWindowSize;

	void PreserveWindowedStartupSize()
	{
#if PLATFORM_LINUX
		if (GIsEditor || !FApp::CanEverRender()) return;
		const TCHAR* Cmd = FCommandLine::Get();
		for (const TCHAR* Flag : { TEXT("windowed"), TEXT("fullscreen"), TEXT("borderless"), TEXT("windowedfullscreen"), TEXT("forceres"), TEXT("simmobile"), TEXT("RenderOffscreen"), TEXT("S47NoStartup") })
			if (FParse::Param(Cmd, Flag)) return;
		FString Override;
		for (const TCHAR* Key : { TEXT("Res="), TEXT("ResX="), TEXT("ResY="), TEXT("WinX="), TEXT("WinY="), TEXT("Monitor="), TEXT("MonitorIndex="), TEXT("Display="), TEXT("DisplayIndex="), TEXT("SaveWinPos=") })
			if (FParse::Value(Cmd, Key, Override)) return;
		// Default-phase modules load after config/path setup but before UGameEngine::Init.
		// Capture the physical saved client size before the initial native configure can
		// call OnViewportResized and replace GameUserSettings with the decorated size.
		FConfigFile Saved;
		const FString Path = FConfigCacheIni::GetDestIniFilename(TEXT("GameUserSettings"), nullptr, *FPaths::GeneratedConfigDir());
		Saved.Read(Path);
		const TCHAR* Section = TEXT("/Script/Engine.GameUserSettings");
		FIntPoint Requested = FIntPoint::ZeroValue; int32 Mode = -1;
		const bool Valid = Saved.GetInt(Section, TEXT("FullscreenMode"), Mode)
			&& Saved.GetInt(Section, TEXT("ResolutionSizeX"), Requested.X) && Saved.GetInt(Section, TEXT("ResolutionSizeY"), Requested.Y);
		if (!Valid || Mode != int32(EWindowMode::Windowed) || Requested.X <= 0 || Requested.Y <= 0) return;
		GRequestedWindowSize = Requested;

#endif
	}

	void RestoreWindowedStartupSize()
	{
		if (!GRequestedWindowSize.IsSet()) return;
		const FIntPoint Requested = GRequestedWindowSize.GetValue();
		GRequestedWindowSize.Reset(); // one attempt before gameplay; never fight subsequent user resizing
		if (!GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) return;
		const auto Window = GEngine->GameViewport->GetWindow();
		auto* GS = GEngine->GetGameUserSettings();
		if (!Window || !GS) return;
		const FVector2D Client = Window->GetClientSizeInScreen();

		if (Window->GetWindowMode() != EWindowMode::Windowed || GS->GetFullscreenMode() != EWindowMode::Windowed) return;
		if (FMath::IsNearlyEqual(Client.X, double(Requested.X), .5) && FMath::IsNearlyEqual(Client.Y, double(Requested.Y), .5)) return;
		const FSlateRect Work = FSlateApplication::Get().GetWorkArea(Window->GetRectInScreen());
		if (Requested.X > Work.GetSize().X || Requested.Y > Work.GetSize().Y) return;
		UE_LOG(LogS47Startup, Display, TEXT("S47: restoring saved window client %dx%d after initial native configure %.0fx%.0f"), Requested.X, Requested.Y, Client.X, Client.Y);
		GS->SetScreenResolution(Requested);
		// Resolution only: no ApplySettings/scalability reset, frame cap or V-sync mutation.
		GS->ApplyResolutionSettings(false);
		S47Startup::LogPointerState(TEXT("after the windowed resize"));
	}

	void WriteTrace(const FString& Line)
	{
		if (!GStartup.Trace) return;
		FTCHARToUTF8 Bytes(*Line);
		GStartup.Trace->Serialize(const_cast<ANSICHAR*>(Bytes.Get()), Bytes.Length());
	}

	class SS47Loading : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47Loading) : _bLive(false) {}
			SLATE_ARGUMENT(bool, bLive)
		SLATE_END_ARGS()
		void Construct(const FArguments& Args)
		{
			const bool bLive = Args._bLive;
			ChildSlot
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBorder).BorderImage(S47Theme::White()).BorderBackgroundColor(S47Theme::Night()).Padding(0)
					[
						SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(S47Theme::Pad(0, 0, 0, S47Theme::TitleSub().IsEmpty() ? 22.f : 6.f))
						[ SNew(SS47Osd).Text(FString(TEXT("SIGNAL / 47"))).Px(48) ]
						// TOM-0112-20261201 (s47.ui.TitleSaro): SARO a smaller line of its own under the title, never one long line
						+ SVerticalBox::Slot().AutoHeight().Padding(S47Theme::Pad(0, 0, 0, 16))
						[ SNew(SS47Osd).Visibility(S47Theme::TitleSub().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible).Text(S47Theme::TitleSub()).Px(28) ]
						+ SVerticalBox::Slot().AutoHeight()
						[ SNew(STextBlock).Text(FText::FromString(TEXT("SARO  /  SYSTEM INITIALIZATION"))).Font(S47Theme::Term(22, 1)).ColorAndOpacity(S47Theme::Amber()) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(S47Theme::Pad(0, 16, 0, 0))
						[
							SNew(STextBlock).Text_Lambda([bLive]
							{
								if (!bLive || !GStartup.bPrepared) return FText::FromString(TEXT("CONNECTING RECEIVER..."));
								return FText::FromString(GStartup.Remaining || GStartup.MaterialJobs || GStartup.ShaderJobs
									? TEXT("WARMING RECEIVER...  PLEASE STAND BY") : TEXT("ACQUIRING SIGNAL..."));
							}).Font(S47Theme::Term(22)).ColorAndOpacity(S47Theme::Phos())
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(S47Theme::Pad(0, 30, 0, 0))
						[ SNew(STextBlock).Text(FText::FromString(TEXT("NEW MEXICO     /     APR.13 1986"))).Font(S47Theme::Term(18)).ColorAndOpacity(S47Theme::Mute()) ]
					]
					]
				]
				+ SOverlay::Slot()[S47Theme::Scanlines(0.1f)]
				// BUMPER-20261117: the start tape over the text while it plays (collapsed after: the text shows again)
				+ SOverlay::Slot()[S47Bumper::MakeLayer()]
			];
		}
		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override { return FReply::Handled(); }
		virtual FReply OnKeyUp(const FGeometry&, const FKeyEvent&) override { return FReply::Handled(); }
		virtual FReply OnKeyChar(const FGeometry&, const FCharacterEvent&) override { return FReply::Handled(); }
		virtual FReply OnAnalogValueChanged(const FGeometry&, const FAnalogInputEvent&) override { return FReply::Handled(); }
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
		virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
		virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
	};

	void ShowScreen()
	{
		if (!GStartup.Screen.IsValid() && GEngine && GEngine->GameViewport)
		{
			GStartup.Screen = SNew(SS47Loading).bLive(true);
			GEngine->GameViewport->AddViewportWidgetContent(GStartup.Screen.ToSharedRef(), 10000);
		}
	}

	void ScanComponents(bool bPrecache = true)
	{
		GStartup.Primitives.Reset();
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			UPrimitiveComponent* C = *It;
			if (C->IsTemplate() || C->GetWorld() != GStartup.World.Get() || !C->IsRegistered()) continue;
			// Runtime-created meshes and material instances do not pass through PostLoad.
			if (bPrecache && !C->GetPSOPrecacheComponentData().IsPSOPrecacheCalled()) C->PrecachePSOs();
			GStartup.Primitives.Add(C);
		}
		GStartup.Components = GStartup.Primitives.Num();
	}

	void SampleQueues()
	{
		GStartup.MaterialJobs = 0;
		for (const TWeakObjectPtr<UPrimitiveComponent>& C : GStartup.Primitives) if (C.IsValid() && C->IsPSOPrecaching()) ++GStartup.MaterialJobs;
		GStartup.RhiRequests = PipelineStateCache::NumActivePrecacheRequests();
		GStartup.Remaining = FShaderPipelineCache::NumPrecompilesRemaining();
		GStartup.ShaderJobs = GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0;
	}

	void Finish()
	{
		GStartup.bReady = true;
		GStartup.ReadyFrame = GFrameCounter;
		GStartup.ReadyAt = FPlatformTime::Seconds();
		FShaderPipelineCache::SetBatchMode(FShaderPipelineCache::BatchMode::Background);
		// Losing application focus can open the pause menu during loading. It owns that pause
		// and its input focus, so finishing warmup must not silently resume it.
		const bool bMenuPaused = GStartup.Main.IsValid() && GStartup.Main->bPausedByMenu;
		const bool bNewMenuPause = bMenuPaused && !GStartup.bMenuPausedAtPrepare;
		if (!GStartup.bBypass)
		{
			if (GStartup.Main.IsValid())
			{
				if (GStartup.Main->Web) GStartup.Main->Web->PrimaryActorTick.bTickEvenWhenPaused = GStartup.bWebTickWhenPaused;
				if (GStartup.Main->Player) GStartup.Main->Player->SetActive(GStartup.bPlayerActive && !bMenuPaused);
				if (GStartup.Main->Audio) GStartup.Main->Audio->Suspend(GStartup.bAudioSuspended || bMenuPaused);
			}
			if (GStartup.bPausedByUs && !bMenuPaused && GStartup.World.IsValid()) UGameplayStatics::SetGamePaused(GStartup.World.Get(), false);
			if (GStartup.PC.IsValid() && !bNewMenuPause)
			{
				APlayerController* PC = GStartup.PC.Get();
				PC->FlushPressedKeys();
				PC->bShowMouseCursor = GStartup.bCursor;
				if (GStartup.bCursor)
				{
					FInputModeUIOnly Mode;
					Mode.SetWidgetToFocus(GStartup.PreviousFocus.Pin());
					Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
					PC->SetInputMode(Mode);
				}
				else
				{
					FInputModeGameOnly Mode;
					Mode.SetConsumeCaptureMouseDown(false);
					PC->SetInputMode(Mode);
				}
			}
		}
		S47Bumper::StartupReady(); // (the tape, if it still plays, goes on over the title; keys may skip it from now)
		if (GStartup.Screen.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(GStartup.Screen.ToSharedRef());
		GStartup.Screen.Reset();
		if (!GStartup.bBypass && !bNewMenuPause && FSlateApplication::IsInitialized())
		{
			if (TSharedPtr<SWidget> Focus = GStartup.PreviousFocus.Pin()) FSlateApplication::Get().SetAllUserFocus(Focus, EFocusCause::SetDirectly);
			else FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
		UE_LOG(LogS47Startup, Display, TEXT("S47: startup READY after %.3fs; remaining=%u rhi=%u material=%u shader=%u components=%u quietFrames=%u bypass=%d; gameplay and test clocks begin now"),
			GStartup.ReadyAt - GStartup.BeginAt, GStartup.Remaining, GStartup.RhiRequests, GStartup.MaterialJobs, GStartup.ShaderJobs, GStartup.Components, GStartup.QuietFrames, GStartup.bBypass);
		if (GStartup.Trace) GStartup.Trace->Flush();
		TFunction<void()> Fn = MoveTemp(GStartup.OnReady);
		if (Fn) Fn();
	}
}

#if PLATFORM_LINUX && !WITH_EDITOR
namespace
{
	// A double click started two games on one profile. Both asked for all the video memory, and twice the machine
	// froze with them (28 October, 5 November). One game per Saved folder; a test with its own -UserDir has its own.
	bool SecondInstance()
	{
		const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
		IFileManager::Get().MakeDirectory(*Dir, true);
		const FString Path = Dir / TEXT("s47-instance.lock");
		const int Handle = open(TCHAR_TO_UTF8(*Path), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
		if (Handle < 0) return false; // Never refuse a game over a file that cannot be opened.
		// A developer start from the title menu (US47Flow::DevRelaunch) is begun while the game that started it is still closing
		// and still holds the lock: wait for it (up to 20 s) instead of taking the new game for a double click.
		const bool bRelaunched = FParse::Param(FCommandLine::Get(), TEXT("S47Relaunched"));
		for (int32 Try = 0;; ++Try)
		{
			if (flock(Handle, LOCK_EX | LOCK_NB) == 0) return false; // Held until the process ends.
			if (errno != EWOULDBLOCK) return false;
			if (!bRelaunched || Try >= 200) return true;
			FPlatformProcess::Sleep(0.1f);
		}
	}

	// Linux game targets link this module into the executable. StartupModule runs after
	// Vulkan has already claimed memory. A direct desktop launch also bypasses q.py.
	void CheckBeforeGraphics()
	{
		if (IsRunningCommandlet() || IsRunningDedicatedServer()) return;
		if (SecondInstance())
		{
			UE_LOG(LogS47Startup, Warning, TEXT("S47: this profile already has a running game; the second start closes"));
			FPlatformMisc::RequestExitWithStatus(true, 75, TEXT("S47SecondInstance"));
			return;
		}

		for (FPlatformProcess::FProcEnumerator Processes; Processes.MoveNext();)
		{
			const auto Info = Processes.GetCurrent();
			if (Info.GetPID() == FPlatformProcess::GetCurrentProcessId()) continue;
			const FString Name = Info.GetName();
			if (Name == TEXT("UnrealEditor") || Name == TEXT("UnrealEditor-Cmd") || Name == TEXT("Signal47"))
			{
				UE_LOG(LogS47Startup, Warning, TEXT("S47: %s is still running. Close it before starting SIGNAL / 47."), *Name);
				FPlatformMisc::RequestExitWithStatus(true, 75, TEXT("S47GraphicsBusy"));
				return;
			}
		}
		UE_LOG(LogS47Startup, Display, TEXT("S47: Linux launch check passed before RHI"));
	}
#if IS_MONOLITHIC
	FDelayedAutoRegisterHelper LaunchCheck(EDelayedRegisterRunPhase::PreRHIInit, &CheckBeforeGraphics);
#endif
}
#endif

void S47Startup::Initialize()
{
	if (IsRunningCommandlet() || IsRunningDedicatedServer()) return;
#if PLATFORM_LINUX && !WITH_EDITOR && !IS_MONOLITHIC
	CheckBeforeGraphics();
#endif
	PreserveWindowedStartupSize();
	// FULLSCREEN-MOUSE-20261123: a saved FULLSCREEN from 0.9.185 or before is read as a borderless window on Linux, before the engine
	// makes the game window from it (S47Pointer.h; s47.display.LinuxExclusive 1 keeps it exclusive)
	S47Pointer::HealSavedMode();
	AllowPointerCaptureWhileInactive();
	// MoviePlayer keeps the same terminal visible during synchronous world construction. The
	// viewport copy then covers the rendered warmup, so no unfinished world frame is exposed.
	GPreLoadMap = FCoreUObjectDelegates::PreLoadMap.AddLambda([](const FString&)
	{
		S47Bumper::OnPreLoadMap(); // BUMPER-20261117: the first map load only; before the loading screen, which shows it
		S47Web::StartEarlyManifest(); // LAG-STARTUP-20261126 (s47.startup.EarlyManifest)
		S47TownRemodel::ArmPreload(); // ASYNC-TOWN-20261123: the town's parts start loading when this map's world is initialised (s47.startup.AsyncTown)
		if (GIsEditor || FParse::Param(FCommandLine::Get(), TEXT("S47NoStartup")) || !IsMoviePlayerEnabled()) return;
		FLoadingScreenAttributes Loading;
		Loading.bMoviesAreSkippable = false;
		Loading.bAutoCompleteWhenLoadingCompletes = true;
		Loading.WidgetLoadingScreen = SNew(SS47Loading).bLive(false);
		GetMoviePlayer()->SetupLoadingScreen(Loading);
	});
}

void S47Startup::Shutdown()
{
	S47Bumper::Shutdown();
	S47Web::EndEarlyManifest();
	S47TownRemodel::EndPreload();
	S47Pointer::Unwatch();
	GRequestedWindowSize.Reset();
	if (GPreLoadMap.IsValid()) FCoreUObjectDelegates::PreLoadMap.Remove(GPreLoadMap);
	GPreLoadMap.Reset();
	if (GStartup.Screen.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(GStartup.Screen.ToSharedRef());
	GStartup = FStartupState();
}

void S47Startup::Begin(UWorld* World)
{
	if (GStartup.Screen.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(GStartup.Screen.ToSharedRef());
	GStartup = FStartupState();
	GStartup.World = World;
	AllowPointerCaptureWhileInactive();
	GStartup.BeginAt = GStartup.LastFrameAt = FPlatformTime::Seconds();
	GStartup.bStarted = true;
	GStartup.bBypass = FParse::Param(FCommandLine::Get(), TEXT("S47NoStartup")) || !FApp::CanEverRender();
	FString TracePath;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47StartupTrace="), TracePath))
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(TracePath), true);
		GStartup.Trace.Reset(IFileManager::Get().CreateFileWriter(*TracePath));
		WriteTrace(TEXT("frame,wall_s,visible_s,covered,frame_ms,pso_remaining,rhi_requests,material_jobs,shader_jobs,components\n"));
	}
	if (!GStartup.bBypass)
	{
		FShaderPipelineCache::SetBatchMode(FShaderPipelineCache::BatchMode::Fast);
		if (FShaderPipelineCache::IsBatchingPaused()) FShaderPipelineCache::ResumeBatching();
		ShowScreen();
	}
#if WITH_EDITOR
	// Queue the uncooked systems before world construction. Has still checks
	// the asset when requested, including an early first use or a reload.
	if (World && World->IsGameWorld() && !IsRunningCommandlet() && FApp::CanEverRender() && !S47Fx::Off())
	{
		const double Start = FPlatformTime::Seconds();
		int32 Requested = 0;
		for (const TCHAR* Path : { S47FxPass::BeamDust, S47FxPass::Smoke, S47FxPass::Glow, S47SkyFlicker::FlarePath })
		{
			UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (System && System->NeedsRequestCompile())
			{
				System->RequestCompile(false);
				++Requested;
			}
		}
		UE_LOG(LogS47Startup, Display, TEXT("S47: Niagara startup requests=%d loadMs=%.2f"),
			Requested, (FPlatformTime::Seconds() - Start) * 1000.0);
	}
#endif
	UE_LOG(LogS47Startup, Display, TEXT("S47: startup BEGIN; precache=%d filecache=%d bypass=%d bundle_open=%d bundle_psos=%d"),
		int32(GRHISupportsPSOPrecaching), int32(GRHISupportsPipelineFileCache), GStartup.bBypass,
		int32(FPipelineFileCacheManager::HasPipelineFileCache(FApp::GetProjectName())),
		FPipelineFileCacheManager::GetTotalPSOCount(FApp::GetProjectName()));
}

void S47Startup::Prepare(APlayerController* PC, US47Main* Main, TFunction<void()> OnReady)
{
	if (GStartup.bPrepared) return;
	if (Main && Main->Web) Main->Web->ReleaseManifest(); // LAG-STARTUP-20261126 (s47.startup.SharedManifest: the first frame's readers are done)
	GStartup.PC = PC;
	GStartup.Main = Main;
	GStartup.OnReady = MoveTemp(OnReady);
	GStartup.bPrepared = true;
	GStartup.PreparedAt = FPlatformTime::Seconds();
	GStartup.bCursor = PC && PC->bShowMouseCursor;
	GStartup.bMenuPausedAtPrepare = Main && Main->bPausedByMenu;
	if (GStartup.bBypass) { ScanComponents(false); SampleQueues(); Finish(); return; }
	ShowScreen();
	if (Main && Main->Player)
	{
		GStartup.bPlayerActive = Main->Player->IsActive();
		Main->Player->SetActive(false);
		Main->Player->Tick(0);
	}
	if (Main && Main->Audio)
	{
		GStartup.bAudioSuspended = Main->Audio->Ctx.IsValid() && Main->Audio->Ctx->State() == TEXT("suspended");
		Main->Audio->Suspend(true);
	}
	if (Main && Main->Web)
	{
		GStartup.bWebTickWhenPaused = Main->Web->PrimaryActorTick.bTickEvenWhenPaused;
		Main->Web->PrimaryActorTick.bTickEvenWhenPaused = true;
	}
	// World timers stand still too, including test input and chapter timers created during Init.
	if (GStartup.World.IsValid() && !UGameplayStatics::IsGamePaused(GStartup.World.Get()))
	{
		GStartup.bPausedByUs = UGameplayStatics::SetGamePaused(GStartup.World.Get(), true);
		if (!GStartup.bPausedByUs) UE_LOG(LogS47Startup, Error, TEXT("S47: startup could not pause the world's test timers"));
	}
	if (GStartup.Screen.IsValid() && FSlateApplication::IsInitialized())
	{
		GStartup.PreviousFocus = FSlateApplication::Get().GetKeyboardFocusedWidget();
		if (PC)
		{
			// Focus alone does not suppress the viewport's GameOnly input path.
			PC->FlushPressedKeys();
			PC->bShowMouseCursor = false;
			FInputModeUIOnly Mode;
			Mode.SetWidgetToFocus(GStartup.Screen);
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(Mode);
		}
		FSlateApplication::Get().SetAllUserFocus(GStartup.Screen, EFocusCause::SetDirectly);
	}
	ScanComponents();
}

void S47Startup::Tick()
{
	if (!GStartup.bStarted) return;
	const double Now = FPlatformTime::Seconds();
	// The standalone viewport can appear after OnPostEngineInit; Wayland configures it asynchronously.
	// Resolve the captured size only after the prepared window has rendered warmup frames.
	if (GStartup.bPrepared && !GStartup.bReady && Now - GStartup.PreparedAt >= .5) RestoreWindowedStartupSize();
	const bool bWasReady = GStartup.bReady;
	const double FrameSeconds = Now - GStartup.LastFrameAt;
	GStartup.LastFrameAt = Now;
	// Keep the measurement columns live during the first visible seconds, including the
	// -S47NoStartup baseline. A READY flag must not turn later compile work into false zeroes.
	if (bWasReady && GStartup.Trace) SampleQueues();
	if (!GStartup.bReady && GStartup.bPrepared)
	{
		if (!GStartup.bShotRequested && Now - GStartup.PreparedAt >= 0.5)
		{
			GStartup.bShotRequested = true;
			FString Shot;
			if (FParse::Value(FCommandLine::Get(), TEXT("S47StartupShot="), Shot)) FScreenshotRequest::RequestScreenshot(Shot, true, false);
		}
		if (Now - GStartup.LastScanAt >= 0.25)
		{
			const uint32 Before = GStartup.Components;
			ScanComponents();
			if (Before != GStartup.Components) { GStartup.QuietAt = 0; GStartup.QuietFrames = 0; }
			GStartup.LastScanAt = Now;
		}
		SampleQueues();
		// Counting only the file cache can return zero before material collectors have queued their
		// RHI jobs. Require both, then sustained rendered frames for RT, VSM, TSR and sky captures.
		// A frame cap or a slow GPU must not create an endless loading screen. Queue completion
		// followed by 45 frames and a wall-time quiet period is independent of the chosen cap.
		const bool bQuiet = !GStartup.Remaining && !GStartup.RhiRequests && !GStartup.MaterialJobs && !GStartup.ShaderJobs;
		if (bQuiet)
		{
			if (!GStartup.QuietAt) GStartup.QuietAt = Now;
			++GStartup.QuietFrames;
		}
		else { GStartup.QuietAt = 0; GStartup.QuietFrames = 0; }
		if (Now - GStartup.LastLogAt >= 1)
		{
			UE_LOG(LogS47Startup, Display, TEXT("S47: startup WAIT t=%.3f remaining=%u rhi=%u material=%u shader=%u frame=%.3fms quiet=%u"),
				Now - GStartup.BeginAt, GStartup.Remaining, GStartup.RhiRequests, GStartup.MaterialJobs, GStartup.ShaderJobs, FrameSeconds * 1000, GStartup.QuietFrames);
			GStartup.LastLogAt = Now;
		}
		const double Floor = CVarStartupQuickReady.GetValueOnGameThread() != 0 ? 1.25 : 3.0; // LAG-STARTUP-20261126 (s47.startup.QuickReady)
		if (Now - GStartup.PreparedAt >= Floor && GStartup.QuietAt && Now - GStartup.QuietAt >= 1.25 && GStartup.QuietFrames >= 45) Finish();
	}
	const double Visible = bWasReady ? Now - GStartup.ReadyAt : -1;
	// Include the first sample at or beyond 10 s so the analyser can prove a complete window.
	if (!bWasReady || Visible < 10 || GStartup.Trace)
	{
		WriteTrace(FString::Printf(TEXT("%llu,%.6f,%.6f,%d,%.6f,%u,%u,%u,%u,%u\n"), static_cast<unsigned long long>(GFrameCounter),
			Now - GStartup.BeginAt, Visible, bWasReady ? 0 : 1, FrameSeconds * 1000,
			GStartup.Remaining, GStartup.RhiRequests, GStartup.MaterialJobs, GStartup.ShaderJobs, GStartup.Components));
	}
	if (bWasReady && Visible >= 10 && GStartup.Trace) { GStartup.Trace->Flush(); GStartup.Trace.Reset(); }
	if (GStartup.bReady && Visible >= 0 && Visible < 11)
	{
		const int32 Second = FMath::FloorToInt(Visible);
		if (Second != GStartup.VisibleSecond)
		{
			if (GStartup.VisibleSecond >= 0) UE_LOG(LogS47Startup, Display, TEXT("S47: startup VISIBLE second=%d frames=%d max=%.3fms"), GStartup.VisibleSecond, GStartup.VisibleFrames, GStartup.VisibleMaxMs);
			GStartup.VisibleSecond = Second;
			GStartup.VisibleFrames = 0;
			GStartup.VisibleMaxMs = 0;
		}
		++GStartup.VisibleFrames;
		GStartup.VisibleMaxMs = FMath::Max(GStartup.VisibleMaxMs, FrameSeconds * 1000);
	}
}

// Pause ticks have no actor ordering. The web actor must still use its warmup branch if the
// HUD releases the gate earlier in the same frame, otherwise its gameplay clock gets that delta.
void S47Startup::Mark(const TCHAR* Name)
{
	static double Last = 0;
	const double Now = FPlatformTime::Seconds();
	const double Since = Last > 0 ? Now - Last : Now - GStartTime;
	Last = Now;
	if (!IsInGameThread() || CVarStartupStepLog.GetValueOnGameThread() == 0 || Since < .05) return;
	UE_LOG(LogS47Startup, Display, TEXT("S47: startup step %s %.3f s (process %.2f s)"), Name, Since, Now - GStartTime);
}

bool S47Startup::Blocking() { return GStartup.bStarted && !GStartup.bBypass && (!GStartup.bReady || GFrameCounter == GStartup.ReadyFrame); }
bool S47Startup::Ready() { return !GStartup.bStarted || GStartup.bReady; }
double S47Startup::Elapsed() { return GStartup.bStarted ? FPlatformTime::Seconds() - GStartup.BeginAt : 0; }
void S47Startup::AllowPointerCaptureWhileInactive()
{
	if (GIsEditor || !FSlateApplication::IsInitialized()) return;
	FSlateApplication& App = FSlateApplication::Get();
	if (App.GetHandleDeviceInputWhenApplicationNotActive()) return;
	// The only other effect (SlateApplication.cpp, synthetic moves) is that Slate keeps its hover current from the
	// OS cursor while inactive; SDL delivers real buttons and keys to the focused/hovered window only.
	App.SetHandleDeviceInputWhenApplicationNotActive(true);
	UE_LOG(LogS47Startup, Display, TEXT("S47: pointer capture allowed while the application is inactive (windowed clicks); active now %d"), int32(App.IsActive()));
}

void S47Startup::LogPointerState(const TCHAR* Where)
{
	if (!FSlateApplication::IsInitialized()) return;
	FSlateApplication& App = FSlateApplication::Get();
	const TSharedPtr<SWindow> Window = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
	FString Win = TEXT("no game window");
	if (Window.IsValid())
	{
		const FVector2D Pos = Window->GetPositionInScreen(), Size = Window->GetSizeInScreen(), Client = Window->GetClientSizeInScreen();
		Win = FString::Printf(TEXT("window at %.0f,%.0f size %.0fx%.0f client %.0fx%.0f mode %d dpi %.3f"),
			Pos.X, Pos.Y, Size.X, Size.Y, Client.X, Client.Y, int32(Window->GetWindowMode()), Window->GetDPIScaleFactor());
	}
	FString Capture = TEXT("no viewport");
	if (GEngine && GEngine->GameViewport)
		Capture = FString::Printf(TEXT("viewport capture %d lock %d"), int32(GEngine->GameViewport->GetMouseCaptureMode()), int32(GEngine->GameViewport->GetMouseLockMode()));
	const TSharedPtr<FSlateUser> User = App.GetCursorUser();
	const TSharedPtr<SWidget> Captor = User.IsValid() ? User->GetCursorCaptor() : nullptr;
	const FVector2D Cursor = App.GetCursorPos();
	UE_LOG(LogS47Startup, Display, TEXT("S47 pointer state (%s): %s, app scale %.3f, active %d, capture when inactive %d, %s, captor %s, cursor %.1f,%.1f, buttons held %d"),
		Where, *Win, App.GetApplicationScale(), int32(App.IsActive()), int32(App.GetHandleDeviceInputWhenApplicationNotActive()), *Capture,
		Captor.IsValid() ? *Captor->GetTypeAsString() : TEXT("none"), Cursor.X, Cursor.Y, App.GetPressedMouseButtons().Num());
}
