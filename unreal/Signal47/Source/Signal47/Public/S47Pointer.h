#pragma once

#include "CoreMinimal.h"
#include "GenericPlatform/GenericWindow.h"

class SWidget;
class UGameUserSettings;

// FULLSCREEN-MOUSE-20261123 (Tom, 23 Nov, the installed 0.9.185 on KDE, Wayland and Vulkan, the game on the right monitor at 2560,0):
// after FULLSCREEN was applied in the settings the pointer pointed at nothing, first in the menus and then in the game; the arrow
// keys and Enter still worked.
//
// Read in the engine (UE 5.8.4): on Linux Fullscreen and WindowedFullscreen are the same SDL desktop fullscreen
// (FLinuxWindow::SetWindowMode), but Fullscreen alone takes FSceneViewport::ResizeFrame's turn for "exclusive fullscreen on a
// different monitor". It compares the window's display (2560,0) with the one GameUserSettings names (display0 at 0,0 in Tom's file)
// and moves the window there; on Wayland FLinuxWindow::MoveWindowTo sets Slate's window origin to 0,0 whatever the compositor does.
// Nothing changes on the screen, so no native move comes to put it right, while the pointer's positions are the SDL window's origin
// plus the local position: one monitor to the right of the window Slate hit-tests. Keys go by focus and keep working. (The engine's
// own guard, FullscreenSameAsWindowedFullscreen, is asked of the generic FPlatformMisc; Linux answers true only on
// FPlatformApplicationMisc.) Exclusive mode also locks a UI-only pointer to the viewport (LockInFullscreen), which on Linux hands
// SDL_SetWindowMouseRect a desktop rectangle where SDL wants one in window coordinates.
namespace S47Pointer
{
	// The settings' display choices: 0 FULLSCREEN, 1 BORDERLESS, 2 WINDOWED. On Linux FULLSCREEN applies WindowedFullscreen (borderless
	// at the monitor's size) unless s47.display.LinuxExclusive is 1 (true exclusive, as up to 0.9.185).
	EWindowMode::Type ModeFor(int32 Choice, bool bLinux, bool bExclusive);
	EWindowMode::Type ModeFor(int32 Choice);
	// A saved FullscreenMode read the same way: an older build's FullscreenMode=0 is borderless on Linux.
	EWindowMode::Type SavedMode(int32 Saved, bool bLinux, bool bExclusive);
	// The choice the menu shows for a window mode. Where FULLSCREEN and BORDERLESS are one mode, the one chosen last (Remembered).
	int32 ChoiceFor(EWindowMode::Type Mode, int32 Remembered, bool bLinux, bool bExclusive);
	int32 ChoiceFor(EWindowMode::Type Mode);
	void RememberChoice(int32 Choice);
	bool LinuxExclusive();
	// At the module's start, before the engine makes the game window: a saved FullscreenMode=0 on Linux is read as borderless (the file
	// itself follows at its next save).
	void HealSavedMode();
	// Before a display change: Slate's window origin set to the native one when they are a monitor apart, and the display GameUserSettings
	// names set to the monitor the window is on (as the engine's own Alt+Enter does), so ResizeFrame starts from where the window is.
	// Linux only, both. The origin is not taken in the first 0.3 s after a new window mode, when SDL may still give the old one (Resync's
	// later passes take it).
	bool SyncOrigin(FString* Did = nullptr);
	void PinDisplay(UGameUserSettings* GS);

	// After a window mode change, a size or (covering the screen) origin change that has held for 0.3 s, and when the window has the
	// focus again: the input the game's state wants, set again now and at 0.3, 1 and 2.5 s, whatever order the engine's events come in.
	// A menu: the pointer shown, UI input, no capture, the keys on the menu. Play: game input, the pointer captured and locked to the game,
	// the keys on the game. Where the window covers its monitor, a menu's pointer brought into it where the platform can move it. One line
	// for a pass that set something: "S47: pointer re-synced after <reason>: ...". Nothing while nothing watches (the editor, and the
	// automated runs, which keep their own input state: US47Flow::Init does not watch there).
	void Resync(const TCHAR* Reason);
	enum class EWants : uint8 { Leave, Menu, Play };
	// Where a menu's keys go: the widget, and how it takes them (the title's own FocusMenu, as US47Flow::Step gives them back); with no
	// Give, Slate's focus is set on the widget.
	struct FKeys
	{
		TSharedPtr<SWidget> Widget;
		TFunction<void()> Give;
	};
	// US47Flow says what the game shows and where a menu's keys go; from then on the window is watched for mode, size and origin changes.
	void Watch(TFunction<EWants(FKeys& OutKeys)> WhatWants);
	void Unwatch();

	// The decisions without a window (the self test).
	struct FSeen
	{
		bool bShown = false, bViewportCaptures = false, bPrecise = false, bNoCapture = true, bPermanentCapture = false;
		bool bIgnoreInput = false, bKeysOnViewport = false, bKeysNone = false, bActive = true;
	};
	enum EFix : uint8 { FixNone = 0, FixMenuInput = 1, FixMenuKeys = 2, FixPlayInput = 4, FixPlayRefocus = 8 };
	uint8 InputFix(EWants Wants, const FSeen& S);
	bool OriginWrong(const FVector2D& Slate, const FIntPoint& Native);
	FVector2D ClampInto(const FVector2D& Cursor, const FVector2D& Origin, const FVector2D& Size);
	// A menu's pointer outside the window is brought in only where the window covers its monitor (exclusive or borderless): a window's
	// pointer may be on its title bar or border (a drag, a resize) or anywhere on the desktop, and is the player's.
	bool ClampWanted(EWindowMode::Type Mode, const FVector2D& Cursor, const FVector2D& Origin, const FVector2D& Size);
	bool SelfTest(TArray<FString>& Lines);
}
