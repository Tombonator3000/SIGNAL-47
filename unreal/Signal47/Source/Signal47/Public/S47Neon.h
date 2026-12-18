#pragma once
#include "CoreMinimal.h"
class AS47Web;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;
class USceneComponent;
class UWorld;
class AActor;

// NEON-20261119 (Tom 19 Nov: «neon skilt må se mer neon ut med litt blinking effekter etc»). The town's neon at night as real 1980s
// neon: a saturated tube (less of the white core the tone curve made pink), a soft halo round the sign (the picture pass replaces
// Unreal's tonemapper and its bloom: a halo card of M_WebGlow, the street lamps' way), a faint unshadowed coloured spill on the wall
// and the ground, a 60 Hz shimmer, now and then a worn tube that stutters, and one letter that drops out and comes back.
// The owner of each sign keeps deciding whether it burns (its hours, the town's power, the horror hooks SetGroupLevel / SetGroupFlicker
// / Blackout, the lamp wave): this module only multiplies what the owner gives. s47.neon 0 is the game as before, glow for glow.
//   signs  the Plaza's PLAZA blade and marquee tubes, 1420 AM's ON AIR boxes (S47TownRemodel), the Mesa diner's red and cyan
//          (S47Diner), the motel's SIERRA MOTOR COURT (S47MotelV2). The gas station has no neon (its price sign and canopy tubes are
//          lit boxes and fluorescents): it is left as Tom approved it.
//   buzz   the nearest lit sign within s47.neon.BuzzReach metres hums with the bank's fluorescent_hum, by its level.
namespace S47Neon
{
 // How a tube behaves. Steady: the shimmer only. Worn: now and then a stutter of a second or so. Drop: a letter that now and then
 // stutters out, stays dark a few seconds and strikes again. Box: a lit box (ON AIR): the shimmer at a third.
 enum class ETube : uint8 { Steady, Worn, Drop, Box };

 // s47.neon > 0.
 SIGNAL47_API bool On();
 // A tube's level at time T (the game's own running seconds; a paused game holds it), 0..1, deterministic from its seed.
 SIGNAL47_API double TubeAt(ETube Kind, double T, uint32 Seed);
 // The emissive a neon tube shows for the owner's colour C (already times its level): the colour's hue held, the channels under
 // its strongest cut by s47.neon.Sat, times s47.neon.Gain (bGain: the Plaza's 18-nit tubes, which the tone curve burnt white; the
 // diner's and the motel's are lower and keep their level). C itself when s47.neon is 0.
 SIGNAL47_API FLinearColor Tone(const FLinearColor& C, bool bGain = true);
 // The white core of M_TR_Neon (its Core parameter): s47.neon.Core, or Fallback (the imported value) when off.
 SIGNAL47_API float Core(float Fallback);
 // The kind of a TownRemodel glow slot by its name (NeonA1: Drop, NeonZ: Worn, other Neon*: Steady, OnAir*: Box); false: not neon.
 SIGNAL47_API bool SlotKind(const FString& Slot, ETube& Out);

 // One sign's dressing: halo cards facing the eye and one unshadowed point light in front of it. Made by the owner where the sign
 // stands (UE world cm), driven each frame with the sign's level (0..1, the owner's hours, power, hooks and the tubes' own flicker).
 struct SIGNAL47_API FSign
 {
  FString Name;
  FVector Centre = FVector::ZeroVector, Normal = FVector::ForwardVector; // UE world cm; the way the face looks
  FVector2D Size = FVector2D(100, 100);                                 // halo width and height, cm
  FLinearColor Colour = FLinearColor::Red;                              // the tubes' hue (peak 1)
  double HaloShare = 1, SpillLumens = 0, SpillOut = 60, Reach = 600;    // per sign (halo: times s47.neon.HaloShare); times the CVars
  bool bTwoSided = false;                                               // seen from behind too (a blade)
  bool bBillboard = true;                                               // the card faces the eye (a narrow blade); else it lies on the face
  TWeakObjectPtr<AActor> Owner;
  TWeakObjectPtr<UStaticMeshComponent> Halo;
  TWeakObjectPtr<UMaterialInstanceDynamic> HaloMid;
  TWeakObjectPtr<UPointLightComponent> Spill;
  double Level = 0;
  // Makes the components (once); Outer: the actor that owns them.
  bool Make(AActor* Outer);
  // Level 0..1 now (with the flicker in it); Dark: how dark it is round the sign (1 night; the halo and spill fade out by day, the
  // tubes are the owner's).
  void Drive(double InLevel, double Dark = 1);
  void Destroy();
 };

 // In the self-test: the curves stay in 0..1, are deterministic, a steady tube never dips under 0.9, a dropping letter is dark a few
 // per cent of the time and never for long, the hue survives Tone, and the off switch gives the colour back.
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

 // -S47NeonViews -S47NeonDir=<dir>: off/on pairs of every neon sign at night and a short frame sequence of a flicker and of the
 // letter dropping out (S47NeonViews.cpp). Freeform developer session (-S47Freeform -S47Relaunched) on an isolated -UserDir.
 SIGNAL47_API void BeginViews(AS47Web* W);
}
