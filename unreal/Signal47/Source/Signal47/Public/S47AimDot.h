#pragma once

#include "CoreMinimal.h"

class FSlateWindowElementList;
struct FGeometry;

// AIM-DOT-20261124 (Tom: «spillet trenger et siktepunkt, så det er lettere å se hvor man peker, spesielt i bilen når man skal
// trykke på ting»): a small, period-neutral aim point at the screen's centre, which is where both use rays start from: the walker's
// pick (AS47Walker::Tick, US47Inter::Update from the camera along its forward) and the cab's (US47World::RadioAimed, IgnitionAimed,
// CbAimed, from the cab view's eye along its centre). Idle: a light dot with a thin dark edge, low. On something a press would use:
// a small open ring round a smaller dot. Nothing for "usable but out of reach" (the pick has no such answer; the dot stays idle).
// s47.hud.AimDot 0: exactly the HUD as before (the old 12 px ring on foot, nothing in the cab); 1 (default): the dot instead of the
// old ring, also in the cab, hidden in picture runs; 2: as 1 and also in picture runs (to look at the dot itself in a shot).
namespace S47AimDot
{
	enum class EState : uint8 { Hidden, Idle, Ready };

	// What decides it, read by SS47Hud each paint (pure so the self test can walk it).
	struct FFacts
	{
		int32 Mode = 1;              // s47.hud.AimDot
		bool bPictureRun = false;    // a -S47…Shot… / …Views… / …Stills… run (PictureRun)
		bool bPlaying = true;        // US47Main play mode, not while the warmup tape tracks
		bool bStartup = false;       // the startup tape / bumper holds the screen (S47Startup::Blocking)
		bool bModal = false;         // a panel, a paper, a menu (US47UI::Modal, AS47HUD's modal)
		bool bWorldScreen = false;   // a screen in the world in use (SS47ScreenView::AnyWorldScreenActive)
		bool bViewfinder = false;    // the field camera raised
		bool bInvasion = false;      // INVASION's own screen
		bool bHeldScene = false;     // the director's camera, the wave shooter, a held Freeform scene (SS47Hud::NoteHeld)
		bool bBlack = false;         // the fade or the shutter over the picture
		bool bCinematic = false;     // the story's cinematic
		bool bWalkerOff = false;     // the walker takes no input (cinematic, a meal, the end card)
		bool bCursor = false;        // the mouse cursor is shown
		bool bDriving = false;       // in the cab: the cab's aim decides
		bool bCabReady = false;      // US47World::CabAimReady: the press lands on the radio, the key or the CB
		bool bWalkerReady = false;   // ReadyId(AS47Walker::FocusedId())
	};
	SIGNAL47_API EState Judge(const FFacts& F);

	// The walker's pick as the dot reads it: something there to use. ff:carry and phys:put (a parcel or a loose thing in the hand,
	// put down wherever one looks) are no thing aimed at, so the dot stays idle for them.
	SIGNAL47_API bool ReadyId(const FString& FocusedId);
	// Whether a command line is a picture run (a -S47 flag naming Shot, Views or Stills): pictures stay clean unless AimDot is 2.
	SIGNAL47_API bool PictureRun(const FString& CommandLine);
	SIGNAL47_API bool PictureRun();   // this process's command line, read once

	// The settings (the saved Settings > Picture > Aim point is read once, at the first ask).
	SIGNAL47_API int32 Mode();
	SIGNAL47_API float Size();        // s47.hud.AimDotSize, 0.25..4
	SIGNAL47_API float Alpha();       // s47.hud.AimDotAlpha, 0..1
	SIGNAL47_API void SetOn(bool bOn); // Settings: 1 or 0, kept in GameUserSettings.ini

	// The shape at the screen's middle (Slate units, about 1080p pixels): K 0 idle to 1 ready.
	struct FShape { float DotR = 0, EdgeR = 0, RingR = 0, RingW = 0, DotA = 0, EdgeA = 0, RingA = 0; };
	SIGNAL47_API FShape Shape(float K, float InSize, float InAlpha);

	// SS47Hud::OnPaint: eases toward the state (in fast, gone at once when hidden) and draws it at G's centre.
	SIGNAL47_API void Paint(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer, EState State, float Dt);

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
