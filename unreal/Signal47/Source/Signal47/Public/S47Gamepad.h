#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
class APlayerController;

// Unreal-only Xbox layout. Keyboard rebinding remains independent. Raw SDL/Slate input is also
// observed while UI-only panels own focus; a right-stick pointer makes every mouse panel usable.
namespace S47Gamepad
{
 SIGNAL47_API void Init(APlayerController* PC);
 SIGNAL47_API void Shutdown();
 SIGNAL47_API bool UsingGamepad();
 SIGNAL47_API uint32 Changes();
 SIGNAL47_API FKey Key(FName Action);
 SIGNAL47_API FString Label(FName Action);
 SIGNAL47_API bool Down(const FKey& Key);
 SIGNAL47_API bool Pressed(const FKey& Key);
 SIGNAL47_API FVector2D Move(); // x right, y backwards, radial dead zone with proportional travel
 SIGNAL47_API FVector2D Look(double Dt, double Speed, bool bInvertY); // radians, not mouse pixels
 SIGNAL47_API FVector2D Drive(); // x steering; y throttle (RT minus LT)
 SIGNAL47_API FVector2D DeadZone(FVector2D Value, double Zone = .18);
 // PADALL-20261201 (Kontakt og gamepad, ALDERETE-GAMEPAD-20261129): s47.input.PadAll (1). 0 is exactly the pad as it was.
 SIGNAL47_API bool PadAll();
 // The kit layer: with LB held, A records (tape), B takes a sample, X throws, Y turns the walkie channel, D-pad Up the counter and
 // D-pad Down talks on the walkie (in the truck too, where D-pad Down alone is the radio). LB let go without one of them opens the
 // notebook, as LB alone always did. Each pair is a key of its own (Chord), pressed and held as any pad key is.
 SIGNAL47_API FKey Chord(FName Action);          // Invalid without PadAll or for an action not on the layer
 SIGNAL47_API FKey ChordOf(const FKey& Button);  // the layer's key for a button held with LB (Invalid: not on the layer)
 SIGNAL47_API FName ChordAction(const FKey& Button);
 // Panels: -1 or +1 for the D-pad's left/right and LB/RB (a page back or on), 0 otherwise or without PadAll.
 SIGNAL47_API int32 PageStep(const FKey& K);
 // The pad's words when a controller is in use (and PadAll), else the keyboard's.
 SIGNAL47_API FString Hint(const FString& Keyboard, const FString& Pad);
 // The pad's right-stick pointer, put on a point (screen pixels): the case board's pin-to-pin jump. False without a pad pointer.
 SIGNAL47_API bool PointerTo(const FVector2D& Screen);
 SIGNAL47_API FVector2D PointerAt();
 // The next point in reading order (rows of 40 px, then left to right), Dir +1 or -1; INDEX_NONE for none. From Current (an
 // index into Points) when it is one, so that points close together still take their turn; else the first one past From.
 SIGNAL47_API int32 NextPoint(const TArray<FVector2D>& Points, const FVector2D& From, int32 Dir, int32 Current = INDEX_NONE);
 // PAD-ALDERETE-20261202 (FELT-0212): with the field camera raised, D-pad Down steps the long lens (the mouse wheel's step, Step of
 // MaxZoom/2 a press) and from the longest back to the plain lens; the walkie stays on LB + D-pad Down, the flash on D-pad Up.
 SIGNAL47_API double PadZoomNext(double Set, double MaxZoom, double Step);
 // ... whether D-pad Down is the lens's now: PadAll, the camera raised with the long lens, in play, and LB not held (LB + D-pad Down is the walkie).
 SIGNAL47_API bool LensStepTakes(bool bPadAll, bool bRaised, bool bLens, bool bPlay, bool bLBHeld);
 SIGNAL47_API bool SelfTest(TArray<FString>& Out);
}
