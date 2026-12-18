#pragma once

#include "CoreMinimal.h"

class US47Main;
class FS47Diner;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UTexture2D;

// DINER-ARCADE-20261122 (Tom, 22 Nov: "utenfor Mesa Diner mot trailer park la det stå et Arcade kabinett"): one upright arcade cabinet on the
// diner's east walk, back to the wall (plan x 18.04, y 1.65 to 2.35, the walk the lot leads to and the trailer park lies off the end of),
// its screen turned out north. Built from code (basic shapes in the web's lit material, an original attract loop as runtime textures on
// the web's additive unlit material, no new assets); at night the screen and marquee light the ground in front a little. A use on it gives
// a short thought and a coin-drop. Behind s47.town.DinerArcade (1; 0 adds nothing), read once when the diner is bound.
//
// ARCADE-WAKES-20261122 (S47ArcadeWakes.h, s47.town.ArcadeWakes, read when the diner is bound and at every look): from one until six the
// cabinet is switched off at the wall (screen, marquee and the pool on the walk dark; a use is a dead click), and a coin-door lamp sits on
// its coin return for the night happening "the cabinet wakes", which drives the parts below while it holds the cabinet. 0: as before.
struct FS47ArcadeLive
{
	FVector At = FVector::ZeroVector;      // Three metres: the cabinet's floor middle
	FVector Screen = FVector::ZeroVector;  // Three metres: the middle of its screen's face
	FVector Out = FVector::ZeroVector;     // Three, unit: the way the screen looks (north)
	TWeakObjectPtr<UMaterialInstanceDynamic> ScreenMid, MarqueeMid, CoinMid; // the additive screen, marquee and coin-door lamp
	TWeakObjectPtr<UPointLightComponent> Light;                              // the cool pool on the walk in front
	FLinearColor ScreenTint = FLinearColor::White, MarqueeTint = FLinearColor::White;
	float PoolLumens = 0.f;
};

namespace S47DinerArcade
{
	SIGNAL47_API void Build(US47Main* M, FS47Diner& Dn);
	// ARCADE-WAKES-20261122: the cabinet built in the scene now (null: none, or its screen went with its scene).
	SIGNAL47_API const FS47ArcadeLive* Live();
	// While held, the cabinet's own loop, power and light leave the screen, the marquee and the light alone; let go, it takes them
	// back at its next look (a third of a second) and the night's pictures are dropped.
	SIGNAL47_API void Hold(bool bHeld);
	SIGNAL47_API bool Held();
	// The night happening's pictures, kept with the cabinet's own while it holds it (made once as it wakes; nothing made while it runs).
	SIGNAL47_API void KeepFrames(const TArray<UTexture2D*>& Pics);
	SIGNAL47_API UTexture2D* Frame(int32 I);
	// Switched off at the wall now (s47.town.ArcadeWakes, after one), as its last look had it.
	SIGNAL47_API bool Off();
	// Three metres at the floor middle (night event) or back edge (M4). Without a V2 scene use the export.
	SIGNAL47_API FVector PlanAt(US47Main* M = nullptr, bool bBackEdge = false);
}
