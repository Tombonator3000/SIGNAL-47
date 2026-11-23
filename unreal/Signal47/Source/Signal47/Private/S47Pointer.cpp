#include "S47Pointer.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "S47Startup.h"
#include "UnrealClient.h"
#include "UnrealEngine.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"
#if PLATFORM_LINUX
#include "Linux/LinuxPlatformApplicationMisc.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogS47Pointer, Log, All);

static TAutoConsoleVariable<int32> CVarS47DisplayLinuxExclusive(TEXT("s47.display.LinuxExclusive"), 0,
	TEXT("Display, Linux only (FULLSCREEN-MOUSE-20261123): 0 (default) the settings' FULLSCREEN is a borderless window at the monitor's size, ")
	TEXT("the steady choice under KDE, Wayland and Vulkan; 1 true exclusive fullscreen, as up to 0.9.185."));

namespace S47PointerLocal
{
	const TCHAR* ChoiceSection = TEXT("S47Display");
	const TCHAR* ChoiceKey = TEXT("FullscreenChoice");
	const TCHAR* UserSection = TEXT("/Script/Engine.GameUserSettings");
	// the passes of one re-sync, in seconds after it was asked for (Wayland's configure and the window's activation come late)
	const double PassAt[] = { 0.0, 0.3, 1.0, 2.5 };
	constexpr int32 PassCount = UE_ARRAY_COUNT(PassAt);
	// more than any window border, less than any monitor
	constexpr double OriginSlack = 64.0;

	struct FPointerWatch
	{
		FTSTicker::FDelegateHandle Ticker;
		TFunction<S47Pointer::EWants(TSharedPtr<SWidget>&)> WhatWants;
		FString Reason;
		double StartedAt = 0;
		int32 Pass = 0;
		bool bPending = false, bSeen = false;
		EWindowMode::Type SeenMode = EWindowMode::Windowed;
		FVector2D SeenSize = FVector2D::ZeroVector, SeenOrigin = FVector2D::ZeroVector;
	};
	FPointerWatch GWatch;

	const TCHAR* WindowModeName(EWindowMode::Type M)
	{
		return M == EWindowMode::Fullscreen ? TEXT("exclusive fullscreen") : M == EWindowMode::WindowedFullscreen ? TEXT("borderless window") : TEXT("windowed");
	}

	bool PointerCanBeMoved()
	{
#if PLATFORM_LINUX
		// (S47HUD::SetModal: on Wayland a warp landed a monitor off, and a pointer outside the window cannot be warped at all)
		return !FLinuxPlatformApplicationMisc::IsUsingWayland();
#else
		return true;
#endif
	}

	int32 RememberedChoice()
	{
		int32 Choice = 1;
		if (GConfig) GConfig->GetInt(ChoiceSection, ChoiceKey, Choice, GGameUserSettingsIni);
		return Choice == 0 ? 0 : 1;
	}

	TSharedPtr<SWindow> GameWindow()
	{
		const TSharedPtr<SWindow> Window = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		return Window.IsValid() && Window->GetNativeWindow().IsValid() ? Window : nullptr;
	}

	bool RunPass(int32 Pass);

	// The window as Slate has it, each frame: a new mode, size or (covering the screen) origin is a reason to set the input again.
	void Observe()
	{
		const TSharedPtr<SWindow> Window = GameWindow();
		if (!Window.IsValid()) return;
		const EWindowMode::Type Mode = Window->GetWindowMode();
		const FVector2D Size = Window->GetSizeInScreen(), Origin = Window->GetPositionInScreen();
		const TCHAR* Why = nullptr;
		if (GWatch.bSeen)
		{
			if (Mode != GWatch.SeenMode) Why = TEXT("window mode change");
			else if (!Size.Equals(GWatch.SeenSize, 1.0)) Why = TEXT("window size change");
			else if (Mode != EWindowMode::Windowed && !Origin.Equals(GWatch.SeenOrigin, 1.0)) Why = TEXT("window origin change");
		}
		GWatch.bSeen = true;
		GWatch.SeenMode = Mode;
		GWatch.SeenSize = Size;
		GWatch.SeenOrigin = Origin;
		if (Why) S47Pointer::Resync(Why);
	}

	bool TickWatch(float)
	{
		if (GIsEditor) return true;
		Observe();
		if (!GWatch.bPending) return true;
		const double Now = FPlatformTime::Seconds();
		// (a run that never has a player and a window: nothing to set)
		if (Now - GWatch.StartedAt > 30.0) { GWatch.bPending = false; GWatch.Reason.Reset(); return true; }
		if (GWatch.Pass < PassCount && Now - GWatch.StartedAt >= PassAt[GWatch.Pass] && RunPass(GWatch.Pass)) ++GWatch.Pass;
		if (GWatch.Pass >= PassCount) { GWatch.bPending = false; GWatch.Reason.Reset(); }
		return true;
	}

	void EnsureTicker()
	{
		if (!GWatch.Ticker.IsValid()) GWatch.Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&TickWatch), 0.f);
	}

	// One pass: what is wrong for the state the game is in is set right; false while there is nothing to set yet (no window, no player,
	// the loading screen still has the input).
	bool RunPass(int32 Pass)
	{
		using namespace S47Pointer;
		if (!FSlateApplication::IsInitialized() || !GEngine || !GEngine->GameViewport || !S47Startup::Ready()) return false;
		UGameViewportClient* Vp = GEngine->GameViewport;
		const TSharedPtr<SWindow> Window = GameWindow();
		const TSharedPtr<SViewport> ViewportWidget = Vp->GetGameViewportWidget();
		UWorld* World = Vp->GetWorld();
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!Window.IsValid() || !ViewportWidget.IsValid() || !PC) return false;
		FSlateApplication& App = FSlateApplication::Get();
		TArray<FString> Did;

		FString Origin;
		if (SyncOrigin(&Origin))
		{
			Did.Add(Origin);
			GWatch.SeenOrigin = Window->GetPositionInScreen(); // (not a change of its own for Observe)
		}

		TSharedPtr<SWidget> Keys;
		const EWants Wants = GWatch.WhatWants ? GWatch.WhatWants(Keys) : (PC->bShowMouseCursor ? EWants::Menu : EWants::Leave);
		const TSharedPtr<FSlateUser> User = App.GetCursorUser();
		const TSharedPtr<SWidget> Captor = User.IsValid() ? User->GetCursorCaptor() : nullptr;
		const TSharedPtr<SWidget> Focused = App.GetKeyboardFocusedWidget();
		const SWidget* const GameView = ViewportWidget.Get();
		const EMouseCaptureMode CaptureMode = Vp->GetMouseCaptureMode();
		const EMouseLockMode LockMode = Vp->GetMouseLockMode();
		FSeen Seen;
		Seen.bShown = PC->bShowMouseCursor;
		Seen.bViewportCaptures = Captor.Get() == GameView;
		Seen.bPrecise = App.GetPlatformApplication().IsValid() && App.GetPlatformApplication()->IsUsingHighPrecisionMouseMode();
		Seen.bNoCapture = CaptureMode == EMouseCaptureMode::NoCapture;
		Seen.bPermanentCapture = CaptureMode == EMouseCaptureMode::CapturePermanently || CaptureMode == EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown;
		Seen.bIgnoreInput = Vp->IgnoreInput();
		Seen.bKeysOnViewport = Focused.Get() == GameView;
		Seen.bKeysNone = !Focused.IsValid();
		Seen.bActive = App.IsActive();
		const uint8 Fix = InputFix(Wants, Seen);

		if (Fix & (FixMenuInput | FixMenuKeys))
		{
			// the menus' own input (the title's and the loading screen's): the pointer free over the window, no capture, the keys on the menu
			const bool bKeys = (Fix & FixMenuKeys) && Keys.IsValid() && Keys->SupportsKeyboardFocus();
			FInputModeUIOnly MenuInput;
			MenuInput.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			if (bKeys) MenuInput.SetWidgetToFocus(Keys);
			PC->SetInputMode(MenuInput);
			PC->bShowMouseCursor = true;
			if (bKeys) App.SetAllUserFocus(Keys, EFocusCause::SetDirectly);
			if (Fix & FixMenuInput) Did.Add(TEXT("menu input set again (pointer shown and free, no capture)"));
			if (Fix & FixMenuKeys) Did.Add(bKeys ? FString::Printf(TEXT("keys given back to %s"), *Keys->GetTypeAsString()) : FString(TEXT("keys lost and no menu key to give them to")));
		}
		if (Fix & FixPlayInput)
		{
			// the walk's own input (US47Flow::PlayInput, AS47HUD::CloseModal); with the focus taken off the game's view first, its focus is
			// received again and it takes the pointer (FSceneViewport::OnFocusReceived: captured, locked, raw motion)
			if (Fix & FixPlayRefocus) App.ClearAllUserFocus(EFocusCause::SetDirectly);
			FInputModeGameOnly PlayMode;
			PlayMode.SetConsumeCaptureMouseDown(false);
			PC->SetInputMode(PlayMode);
			PC->bShowMouseCursor = false;
			Did.Add(Fix & FixPlayRefocus ? TEXT("game input set again, the game's view focused again to take the pointer") : TEXT("game input set again"));
		}

		const FVector2D WinAt = Window->GetPositionInScreen(), WinSize = Window->GetSizeInScreen();
		const FVector2D Cursor = App.GetCursorPos();
		FString Where = TEXT("inside");
		if (Wants == EWants::Menu)
		{
			const FVector2D Inside = ClampInto(Cursor, WinAt, WinSize);
			if (!Inside.Equals(Cursor, 0.5))
			{
				if (PointerCanBeMoved() && Seen.bActive)
				{
					App.SetCursorPos(Inside);
					Where = FString::Printf(TEXT("moved in from %.0f,%.0f"), Cursor.X, Cursor.Y);
					Did.Add(TEXT("pointer moved into the window"));
				}
				else Where = TEXT("outside, left where it is (this platform cannot move it)");
			}
		}

		if (Pass == 0 || Did.Num() > 0)
		{
			const FVector2D Now = App.GetCursorPos();
			const TCHAR* State = Wants == EWants::Menu ? TEXT("menu") : Wants == EWants::Play ? TEXT("play") : TEXT("left as it is");
			const FString After = Pass == 0 ? FString() : FString::Printf(TEXT(" (+%.1f s)"), PassAt[Pass]);
			UE_LOG(LogS47Pointer, Display, TEXT("S47: pointer re-synced after %s%s: mode %s (%s), cursor %s at %.0f,%.0f (%s), capture %s (viewport %s, lock %s, keys %s), window at %.0f,%.0f size %.0fx%.0f, active %d; %s"),
				*GWatch.Reason, *After, State, WindowModeName(Window->GetWindowMode()), PC->bShowMouseCursor ? TEXT("shown") : TEXT("hidden"), Now.X, Now.Y, *Where,
				Captor.IsValid() ? *Captor->GetTypeAsString() : TEXT("none"), *StaticEnum<EMouseCaptureMode>()->GetNameStringByValue(int64(CaptureMode)),
				*StaticEnum<EMouseLockMode>()->GetNameStringByValue(int64(LockMode)), Focused.IsValid() ? *Focused->GetTypeAsString() : TEXT("none"),
				WinAt.X, WinAt.Y, WinSize.X, WinSize.Y, int32(Seen.bActive), Did.Num() ? *(FString(TEXT("fixed: ")) + FString::Join(Did, TEXT("; "))) : TEXT("nothing to fix"));
		}
		return true;
	}
}

// ---------- the display mode ----------

bool S47Pointer::LinuxExclusive() { return CVarS47DisplayLinuxExclusive.GetValueOnGameThread() != 0; }

EWindowMode::Type S47Pointer::ModeFor(int32 Choice, bool bLinux, bool bExclusive)
{
	if (Choice <= 0) return bLinux && !bExclusive ? EWindowMode::WindowedFullscreen : EWindowMode::Fullscreen;
	return Choice == 1 ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
}

EWindowMode::Type S47Pointer::ModeFor(int32 Choice) { return ModeFor(Choice, PLATFORM_LINUX != 0, LinuxExclusive()); }

EWindowMode::Type S47Pointer::SavedMode(int32 Saved, bool bLinux, bool bExclusive)
{
	const EWindowMode::Type Mode = EWindowMode::ConvertIntToWindowMode(Saved);
	return Mode == EWindowMode::Fullscreen ? ModeFor(0, bLinux, bExclusive) : Mode;
}

int32 S47Pointer::ChoiceFor(EWindowMode::Type Mode, int32 Remembered, bool bLinux, bool bExclusive)
{
	if (Mode == EWindowMode::Fullscreen) return 0;
	if (Mode == EWindowMode::WindowedFullscreen) return ModeFor(0, bLinux, bExclusive) == EWindowMode::WindowedFullscreen && Remembered == 0 ? 0 : 1;
	return 2;
}

int32 S47Pointer::ChoiceFor(EWindowMode::Type Mode) { return ChoiceFor(Mode, S47PointerLocal::RememberedChoice(), PLATFORM_LINUX != 0, LinuxExclusive()); }

void S47Pointer::RememberChoice(int32 Choice)
{
	// (beside the engine's own in GameUserSettings.ini, written with it: UGameUserSettings::SaveSettings flushes the file)
	if (GConfig && (Choice == 0 || Choice == 1)) GConfig->SetInt(S47PointerLocal::ChoiceSection, S47PointerLocal::ChoiceKey, Choice, GGameUserSettingsIni);
}

void S47Pointer::HealSavedMode()
{
#if PLATFORM_LINUX
	using namespace S47PointerLocal;
	if (GIsEditor || !FApp::CanEverRender() || !GConfig || LinuxExclusive()) return;
	int32 Saved = -1;
	if (!GConfig->GetInt(UserSection, TEXT("FullscreenMode"), Saved, GGameUserSettingsIni) || Saved != int32(EWindowMode::Fullscreen)) return;
	const int32 Borderless = int32(SavedMode(Saved, true, false));
	// (the object UGameEngine::Init loads reads these from the config cache; PreferredFullscreenMode counts 0 and 1 the same way)
	for (const TCHAR* Key : { TEXT("FullscreenMode"), TEXT("LastConfirmedFullscreenMode"), TEXT("PreferredFullscreenMode") })
	{
		int32 Value = -1;
		if (GConfig->GetInt(UserSection, Key, Value, GGameUserSettingsIni) && Value == int32(EWindowMode::Fullscreen)) GConfig->SetInt(UserSection, Key, Borderless, GGameUserSettingsIni);
	}
	RememberChoice(0); // (the menu still says FULLSCREEN)
	// PreloadResolutionSettings asked for the saved mode before this module loaded, and UGameEngine::CreateGameWindow makes the window
	// from GSystemResolution: the same size, borderless (r.setres and GSystemResolution agree, so the sink has nothing more to do)
	if (GSystemResolution.WindowMode == EWindowMode::Fullscreen && GSystemResolution.ResX > 0 && GSystemResolution.ResY > 0)
	{
		FSystemResolution::RequestResolutionChange(GSystemResolution.ResX, GSystemResolution.ResY, EWindowMode::WindowedFullscreen);
		GSystemResolution.WindowMode = EWindowMode::WindowedFullscreen;
	}
	UE_LOG(LogS47Pointer, Display, TEXT("S47: saved FULLSCREEN read as a borderless window on Linux (s47.display.LinuxExclusive 0): FullscreenMode 0 -> %d, start mode %d %dx%d"),
		Borderless, int32(GSystemResolution.WindowMode), GSystemResolution.ResX, GSystemResolution.ResY);
#endif
}

bool S47Pointer::OriginWrong(const FVector2D& Slate, const FIntPoint& Native)
{
	return FMath::Abs(Slate.X - double(Native.X)) > S47PointerLocal::OriginSlack || FMath::Abs(Slate.Y - double(Native.Y)) > S47PointerLocal::OriginSlack;
}

bool S47Pointer::SyncOrigin(FString* Did)
{
#if PLATFORM_LINUX
	// FLinuxApplication places the pointer at the SDL window's origin plus the local position; Slate hit-tests against its own cached
	// origin. They must be the same; FLinuxWindow::GetRestoredDimensions is SDL_GetWindowPosition.
	if (GIsEditor || !FSlateApplication::IsInitialized()) return false;
	const TSharedPtr<SWindow> Window = S47PointerLocal::GameWindow();
	const TSharedPtr<FGenericWindow> Native = Window.IsValid() ? Window->GetNativeWindow() : nullptr;
	if (!Native.IsValid() || Native->IsMinimized()) return false;
	int32 X = 0, Y = 0, W = 0, H = 0;
	if (!Native->GetRestoredDimensions(X, Y, W, H) || W <= 0 || H <= 0) return false;
	const FVector2D Was = Window->GetPositionInScreen();
	if (!OriginWrong(Was, FIntPoint(X, Y))) return false;
	// (the platform's own message, as a native move would send it)
	FSlateApplication::Get().OnMovedWindow(Native.ToSharedRef(), X, Y);
	if (Did) *Did = FString::Printf(TEXT("window origin %.0f,%.0f -> %d,%d (the native window's)"), Was.X, Was.Y, X, Y);
	return true;
#else
	if (Did) Did->Reset();
	return false;
#endif
}

void S47Pointer::PinDisplay(UGameUserSettings* GS)
{
	if (!GS || !GEngine || !GEngine->GameViewport || !GEngine->GameViewport->Viewport || !FSlateApplication::IsInitialized()) return;
	// (FSceneViewport::GetCurrentMonitorIndex: the monitor whose origin is the window's display's, as SDL knows it)
	const int32 Index = GEngine->GameViewport->Viewport->GetCurrentMonitorIndex();
	const FDisplayMetrics& Metrics = FSlateApplication::Get().GetCachedDisplayMetricsByRef();
	if (!Metrics.MonitorInfo.IsValidIndex(Index)) return;
	const FString& Id = Metrics.MonitorInfo[Index].ID;
	if (GS->GetDisplayID() == Id && GS->GetDisplayIndex() == Index) return;
	UE_LOG(LogS47Pointer, Display, TEXT("S47: display set to the monitor the window is on: %s (%d), was %s (%d)"), *Id, Index, *GS->GetDisplayID(), GS->GetDisplayIndex());
	GS->SetDisplayProperties(Id, Index);
}

// ---------- the input after a change ----------

void S47Pointer::Resync(const TCHAR* Reason)
{
	using namespace S47PointerLocal;
	if (GIsEditor || !FApp::CanEverRender() || !Reason) return;
	if (!GWatch.bPending || GWatch.Reason.IsEmpty()) GWatch.Reason = Reason;
	else if (!GWatch.Reason.Contains(Reason)) GWatch.Reason += FString(TEXT(" and ")) + Reason;
	GWatch.bPending = true;
	GWatch.Pass = 0;
	GWatch.StartedAt = FPlatformTime::Seconds();
	EnsureTicker();
}

void S47Pointer::Watch(TFunction<EWants(TSharedPtr<SWidget>& OutKeys)> WhatWants)
{
	using namespace S47PointerLocal;
	GWatch.WhatWants = MoveTemp(WhatWants);
	GWatch.bSeen = false;
	if (!GIsEditor) EnsureTicker();
}

void S47Pointer::Unwatch()
{
	using namespace S47PointerLocal;
	if (GWatch.Ticker.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(GWatch.Ticker);
	GWatch = FPointerWatch();
}

uint8 S47Pointer::InputFix(EWants Wants, const FSeen& S)
{
	uint8 Fix = FixNone;
	if (Wants == EWants::Menu)
	{
		// (FSceneViewport::OnViewportActivated takes the pointer back on the window's return, under the pause the focus loss opened)
		if (!S.bShown || S.bViewportCaptures || S.bPrecise || !S.bNoCapture || !S.bIgnoreInput) Fix |= FixMenuInput;
		if (S.bKeysNone || S.bKeysOnViewport) Fix |= FixMenuKeys;
	}
	else if (Wants == EWants::Play)
	{
		// (a window in the background takes the pointer itself when it is back: FSceneViewport::OnViewportActivated)
		const bool bTaken = !S.bActive || S.bViewportCaptures;
		if (S.bShown || !S.bPermanentCapture || S.bIgnoreInput || !S.bKeysOnViewport || !bTaken) Fix |= FixPlayInput;
		if (S.bKeysOnViewport && !bTaken) Fix |= FixPlayRefocus;
	}
	return Fix;
}

FVector2D S47Pointer::ClampInto(const FVector2D& Cursor, const FVector2D& Origin, const FVector2D& Size)
{
	if (Size.X < 1 || Size.Y < 1) return Cursor;
	return FVector2D(FMath::Clamp(Cursor.X, Origin.X, Origin.X + Size.X - 1), FMath::Clamp(Cursor.Y, Origin.Y, Origin.Y + Size.Y - 1));
}

// ---------- held by -S47SelfTest ----------

bool S47Pointer::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* What) { Lines.Add(FString(bPass ? TEXT("ok   pointer: ") : TEXT("FAIL pointer: ")) + What); bOk &= bPass; };
	using EW = EWindowMode::Type;
	// the choice to the mode applied, per platform and cvar
	Check(ModeFor(0, true, false) == EWindowMode::WindowedFullscreen, TEXT("Linux, LinuxExclusive 0: FULLSCREEN applies a borderless window"));
	Check(ModeFor(0, true, true) == EWindowMode::Fullscreen, TEXT("Linux, LinuxExclusive 1: FULLSCREEN applies exclusive fullscreen, as before"));
	Check(ModeFor(0, false, false) == EWindowMode::Fullscreen && ModeFor(0, false, true) == EWindowMode::Fullscreen, TEXT("elsewhere FULLSCREEN stays exclusive, whatever the cvar"));
	bool bSame = true;
	for (const bool bLinux : { false, true })
		for (const bool bExcl : { false, true })
			bSame &= ModeFor(1, bLinux, bExcl) == EWindowMode::WindowedFullscreen && ModeFor(2, bLinux, bExcl) == EWindowMode::Windowed && ModeFor(7, bLinux, bExcl) == EWindowMode::Windowed;
	Check(bSame, TEXT("BORDERLESS and WINDOWED apply the same mode on every platform; an unknown choice is a window"));
	Check(ModeFor(0, true, false) == ModeFor(1, true, false) && ModeFor(0, true, true) != ModeFor(1, true, true),
		TEXT("on Linux FULLSCREEN and BORDERLESS are one mode unless exclusive (no keep-or-go-back question between them)"));
	// an older settings file
	Check(SavedMode(0, true, false) == EWindowMode::WindowedFullscreen, TEXT("a saved FullscreenMode=0 from 0.9.185 starts borderless on Linux"));
	Check(SavedMode(0, true, true) == EWindowMode::Fullscreen && SavedMode(0, false, false) == EWindowMode::Fullscreen, TEXT("it stays exclusive with LinuxExclusive 1 and elsewhere"));
	Check(SavedMode(1, true, false) == EWindowMode::WindowedFullscreen && SavedMode(2, true, false) == EWindowMode::Windowed && SavedMode(9, true, false) == EWindowMode::Windowed
		&& SavedMode(-1, false, false) == EWindowMode::Windowed, TEXT("saved 1 and 2 load as they are; a broken value loads as a window (the engine's own reading)"));
	// the choice shown for a mode, and back
	bool bRound = true;
	for (const bool bLinux : { false, true })
		for (const bool bExcl : { false, true })
			for (int32 Choice = 0; Choice < 3; ++Choice)
				bRound &= ChoiceFor(ModeFor(Choice, bLinux, bExcl), Choice == 2 ? 1 : Choice, bLinux, bExcl) == Choice;
	Check(bRound, TEXT("each choice applied reads back as the same choice, on every platform and cvar"));
	Check(ChoiceFor(EWindowMode::WindowedFullscreen, 0, false, false) == 1 && ChoiceFor(EWindowMode::WindowedFullscreen, 0, true, true) == 1,
		TEXT("where FULLSCREEN is exclusive a borderless window always reads as BORDERLESS"));
	Check(ChoiceFor(SavedMode(0, true, false), 0, true, false) == 0, TEXT("Tom's old FULLSCREEN, healed to borderless, still reads FULLSCREEN in the menu"));
	Check(ChoiceFor(EWindowMode::Fullscreen, 1, true, false) == 0, TEXT("an exclusive window (a -fullscreen start) reads FULLSCREEN"));
	// the window's origin
	Check(OriginWrong(FVector2D(0, 0), FIntPoint(2560, 0)), TEXT("Slate at 0,0 with the window at 2560,0 (23 Nov) is a monitor apart"));
	Check(!OriginWrong(FVector2D(2560, 0), FIntPoint(2560, 0)) && !OriginWrong(FVector2D(2562, 24), FIntPoint(2560, 0)), TEXT("the same origin, or one a border apart, is left alone"));
	Check(OriginWrong(FVector2D(0, 0), FIntPoint(0, 1440)), TEXT("a monitor below is apart too"));
	// the input for the state
	FSeen MenuOk; MenuOk.bShown = true; MenuOk.bNoCapture = true; MenuOk.bIgnoreInput = true;
	Check(InputFix(EWants::Menu, MenuOk) == FixNone, TEXT("a menu with the pointer shown, UI input and its keys is left alone"));
	FSeen MenuTaken = MenuOk; MenuTaken.bViewportCaptures = true; MenuTaken.bPrecise = true; MenuTaken.bNoCapture = false; MenuTaken.bIgnoreInput = false; MenuTaken.bKeysOnViewport = true;
	Check(InputFix(EWants::Menu, MenuTaken) == (FixMenuInput | FixMenuKeys), TEXT("the pause menu under a game view that took the pointer back: menu input and its keys again"));
	FSeen MenuHidden = MenuOk; MenuHidden.bShown = false;
	Check(InputFix(EWants::Menu, MenuHidden) == FixMenuInput, TEXT("a menu without the pointer shows it again"));
	FSeen MenuNoKeys = MenuOk; MenuNoKeys.bKeysNone = true;
	Check(InputFix(EWants::Menu, MenuNoKeys) == FixMenuKeys, TEXT("a menu whose keys went nowhere gets them back, its input untouched"));
	FSeen PlayOk; PlayOk.bPermanentCapture = true; PlayOk.bNoCapture = false; PlayOk.bKeysOnViewport = true; PlayOk.bViewportCaptures = true; PlayOk.bPrecise = true;
	Check(InputFix(EWants::Play, PlayOk) == FixNone, TEXT("play with game input, the pointer captured and the keys on the game is left alone"));
	FSeen PlayLoose = PlayOk; PlayLoose.bViewportCaptures = false; PlayLoose.bPrecise = false;
	Check(InputFix(EWants::Play, PlayLoose) == (FixPlayInput | FixPlayRefocus), TEXT("play with the pointer let go: game input, the view focused again so it takes the pointer"));
	FSeen PlayAway = PlayLoose; PlayAway.bActive = false;
	Check(InputFix(EWants::Play, PlayAway) == FixNone, TEXT("play in a window in the background waits for the window to take the pointer itself"));
	FSeen PlayMenuLeft = MenuOk; PlayMenuLeft.bKeysOnViewport = true;
	Check(InputFix(EWants::Play, PlayMenuLeft) == (FixPlayInput | FixPlayRefocus), TEXT("play left with a menu's input and pointer: game input again"));
	Check(InputFix(EWants::Leave, MenuTaken) == FixNone && InputFix(EWants::Leave, PlayLoose) == FixNone, TEXT("a state the game does not name (loading, credits) is left alone"));
	// the pointer into the window
	const FVector2D Clamped = ClampInto(FVector2D(4983.1, 601.4), FVector2D(0, 0), FVector2D(2560, 1440));
	Check(FMath::IsNearlyEqual(Clamped.X, 2559.0) && FMath::IsNearlyEqual(Clamped.Y, 601.4), TEXT("a pointer a monitor to the right comes in at the window's edge"));
	Check(ClampInto(FVector2D(3911, 700), FVector2D(2560, 0), FVector2D(2560, 1440)).Equals(FVector2D(3911, 700)) && ClampInto(FVector2D(-5, 2000), FVector2D(0, 0), FVector2D(2560, 1440)).Equals(FVector2D(0, 1439)),
		TEXT("one inside stays; one off two edges comes to the corner"));
	// this build
	const EW Here = ModeFor(0);
	Check(Here == (PLATFORM_LINUX && !LinuxExclusive() ? EWindowMode::WindowedFullscreen : EWindowMode::Fullscreen), TEXT("this build's FULLSCREEN follows its platform and s47.display.LinuxExclusive"));
	Lines.Add(FString::Printf(TEXT("INFO pointer: FULLSCREEN here applies %s (s47.display.LinuxExclusive %d)"), S47PointerLocal::WindowModeName(Here), LinuxExclusive() ? 1 : 0));
	return bOk;
}
