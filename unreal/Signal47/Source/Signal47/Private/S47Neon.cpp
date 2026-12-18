// NEON-20261119: see S47Neon.h.
#include "S47Neon.h"
#include "S47Audio.h"
#include "S47Main.h"
#include "S47SoundMixer.h"
#include "S47Three.h"
#include "S47WebAudio.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Neon, Log, All);

namespace S47NeonLocal
{
 // S47: s47.neon og s47.neon.* brent inn til standardverdier (Gain .35, Sat .5, Core .12, Halo 0, HaloShare .13, Spill/Shimmer/Flicker/Buzz 1, BuzzReach 12, Demo 0)
 bool bTestOff = false;
 constexpr float NeonGain = .35f, NeonSat = .5f, NeonCore = .12f, NeonBuzzReach = 12.f;

 double Hash(double X) { return FMath::Frac(FMath::Sin(X * 12.9898) * 43758.5453); }
 double Hash2(double X, uint32 Seed) { return Hash(X + double(Seed % 977) * 1.618 + 0.5); }
 // A stutter: on and off at about 14 to 18 Hz, unevenly, never quite out.
 double Stutter(double T, uint32 Seed, double Rate) { const double H = Hash2(FMath::FloorToDouble(T * Rate), Seed + 31); return H > .45 ? 1. : .08 + .25 * H; }

 // The buzz: one sign at a time, the nearest lit one in reach, chosen over each frame's drives and played on the next.
 struct FBuzz
 {
  uint64 Frame = 0;
  FString Best, Playing;
  FVector BestAt = FVector::ZeroVector; double BestDist = 1e9, BestLevel = 0, PlayLevel = 0;
  TWeakObjectPtr<AActor> Owner;
 };
 FBuzz Buzz;
 const TCHAR* BuzzKey = TEXT("equipment:neon_buzz");
 void CommitBuzz()
 {
  AActor* Owner = Buzz.Owner.Get();
  US47Main* M = Owner ? US47Main::Get(Owner) : nullptr;
  US47Audio* A = M ? M->Audio.Get() : nullptr;
  if (!A || !A->Ctx.IsValid()) return;
  const bool bWant = !Buzz.Best.IsEmpty() && !bTestOff;
  if (!bWant || Buzz.Best != Buzz.Playing)
  {
   if (!Buzz.Playing.IsEmpty()) A->StopSoundMix(BuzzKey, .15f);
   Buzz.Playing.Empty();
  }
  if (!bWant) return;
  if (Buzz.Playing.IsEmpty())
  {
   TArray<FString> Errors;
   if (!A->PlaySoundMix(BuzzKey, TEXT("fluorescent_hum"), ES47SoundUse::Equipment, Errors, A->Spatial(Buzz.BestAt, 1.f))) return;
   Buzz.Playing = Buzz.Best;
  }
  // (quiet: a neon transformer's hum under the street's own sound; it follows the tubes, so a dropout is heard)
  A->SoundMixFrame(BuzzKey, 0, 0, .3 * Buzz.BestLevel, A->Ctx->CurrentTime());
 }
 void OfferBuzz(const FString& Name, const FVector& AtThree, double Dist, double Level, AActor* Owner)
 {
  if (GFrameCounter != Buzz.Frame)
  {
   if (Buzz.Frame != 0) CommitBuzz();
   Buzz.Frame = GFrameCounter; Buzz.Best.Empty(); Buzz.BestDist = 1e9; Buzz.BestLevel = 0;
  }
  if (Owner) Buzz.Owner = Owner;
  if (Level > .02 && Dist < NeonBuzzReach && Dist < Buzz.BestDist) { Buzz.Best = Name; Buzz.BestAt = AtThree; Buzz.BestDist = Dist; Buzz.BestLevel = Level; }
 }
 bool CameraAt(const UWorld* World, FVector& Out)
 {
  const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
  if (!PC || !PC->PlayerCameraManager) return false;
  Out = PC->PlayerCameraManager->GetCameraLocation();
  return true;
 }
}
namespace SNL = S47NeonLocal;

namespace S47Neon
{
bool On() { return !SNL::bTestOff; }

double TubeAt(ETube Kind, double T, uint32 Seed)
{
 if (!On() || !FMath::IsFinite(T)) return 1;
 // the shimmer: the mains' flicker sampled by the frame (a little, unevenly) and a slow breath of the gas, about a third of a hertz
 const double Sh = Kind == ETube::Box ? 1. / 3 : 1.;
 double K = 1 - Sh * (.022 * SNL::Hash2(FMath::FloorToDouble(T * 60), Seed) + .014 * (.5 + .5 * FMath::Sin(2 * UE_DOUBLE_PI * .37 * T + Seed)));
 if (Kind == ETube::Steady || Kind == ETube::Box) return FMath::Clamp(K, 0., 1.);
 if (Kind == ETube::Worn)
 {
  // a window of 23 s; in about three of ten a stutter of 0.4 to 1.5 s somewhere in it
  constexpr double W = 23;
  const double N = FMath::FloorToDouble((T + Seed % 23) / W), P = T + Seed % 23 - N * W;
  if (SNL::Hash2(N, Seed) < .3)
  {
   const double Start = SNL::Hash2(N + .37, Seed) * (W - 2), Len = .4 + 1.1 * SNL::Hash2(N + .71, Seed);
   if (P >= Start && P < Start + Len) K *= SNL::Stutter(T, Seed, 14);
  }
 }
 else // Drop
 {
  // a window of 41 s; in about a third: out with a stutter (0.35 s), dark 1.2 to 4.2 s, strikes again with a stutter (0.5 s)
  constexpr double W = 41;
  const double N = FMath::FloorToDouble((T + Seed % 41) / W), P = T + Seed % 41 - N * W;
  if (SNL::Hash2(N, Seed) < .35)
  {
   const double Start = SNL::Hash2(N + .37, Seed) * (W - 6), Dark = 1.2 + 3 * SNL::Hash2(N + .71, Seed);
   const double Q = P - Start;
   if (Q >= 0 && Q < .35) K *= SNL::Stutter(T, Seed, 18);
   else if (Q >= .35 && Q < .35 + Dark) K *= .02;
   else if (Q >= .35 + Dark && Q < .85 + Dark) K *= SNL::Stutter(T, Seed + 5, 15);
  }
 }
 return FMath::Clamp(K, 0., 1.);
}

FLinearColor Tone(const FLinearColor& C, bool bGain)
{
 if (!On()) return C;
 const float P = FMath::Max3(C.R, C.G, C.B);
 if (P <= 1e-6f) return FLinearColor(0, 0, 0, C.A);
 constexpr float E = 1.f + 2.f * SNL::NeonSat;
 const float G = bGain ? SNL::NeonGain : 1.f;
 const auto Ch = [P, E, G](float V) { return P * FMath::Pow(FMath::Clamp(V / P, 0.f, 1.f), E) * G; };
 return FLinearColor(Ch(C.R), Ch(C.G), Ch(C.B), C.A);
}

float Core(float Fallback) { return On() ? SNL::NeonCore : Fallback; }

bool SlotKind(const FString& Slot, ETube& Out)
{
 if (Slot.Contains(TEXT("OnAir"))) { Out = ETube::Box; return true; }
 if (!Slot.Contains(TEXT("Neon"))) return false;
 // PLAZA: the first A drops out now and then; the Z is a worn tube; the rest and the marquee's red hold
 Out = Slot.EndsWith(TEXT("NeonA1")) ? ETube::Drop : Slot.EndsWith(TEXT("NeonZ")) ? ETube::Worn : ETube::Steady;
 return true;
}

bool FSign::Make(AActor* Outer)
{
 if (!Outer || Halo.IsValid()) return Halo.IsValid();
 Owner = Outer;
 UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
 UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
 if (Glow && Plane)
 {
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Outer, *FString::Printf(TEXT("S47NeonHalo_%s"), *Name));
  C->SetupAttachment(Outer->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Plane);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
  C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false;
  C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false; C->bVisibleInRayTracing = false; C->SetReceivesDecals(false);
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Glow, Outer);
  Mid->SetVectorParameterValue(TEXT("Color"), Colour); Mid->SetScalarParameterValue(TEXT("Brightness"), 0.f);
  C->SetMaterial(0, Mid); C->RegisterComponent(); C->SetVisibility(false);
  Halo = C; HaloMid = Mid;
 }
 UPointLightComponent* L = NewObject<UPointLightComponent>(Outer, *FString::Printf(TEXT("S47NeonSpill_%s"), *Name));
 L->SetupAttachment(Outer->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
 L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(0); L->SetLightColor(Colour); L->SetAttenuationRadius(float(Reach));
 L->SetSourceRadius(float(FMath::Min(Size.X, Size.Y) * .25)); L->SetSoftSourceRadius(float(FMath::Max(Size.X, Size.Y) * .25));
 L->SetCastShadows(false); L->SetCastVolumetricShadow(false); L->SetVolumetricScatteringIntensity(0.f); L->SetSpecularScale(.4f);
 L->RegisterComponent(); L->SetWorldLocation(Centre + Normal * SpillOut); L->SetVisibility(false);
 Spill = L;
 UE_LOG(LogS47Neon, Display, TEXT("S47: neon %s: halo %.0f x %.0f cm at %s, spill %.0f lm"), *Name, Size.X, Size.Y, *Centre.ToCompactString(), SpillLumens);
 return Halo.IsValid();
}

void FSign::Drive(double InLevel, double Dark)
{
 Level = FMath::Clamp(FMath::IsFinite(InLevel) ? InLevel : 0., 0., 1.);
 const double Night = FMath::Clamp(FMath::IsFinite(Dark) ? Dark : 1., 0., 1.);
 const bool bOn = On();
 FVector Cam = FVector::ZeroVector;
 AActor* Outer = Owner.Get();
 const bool bCam = Outer && SNL::CameraAt(Outer->GetWorld(), Cam);
 if (UStaticMeshComponent* C = Halo.Get()) if (C->IsVisible()) C->SetVisibility(false);
 if (UPointLightComponent* L = Spill.Get())
 {
  const double Lm = bOn ? Level * Night * SpillLumens : 0;
  L->SetIntensity(float(Lm));
  if (L->IsVisible() != (Lm > .5)) L->SetVisibility(Lm > .5);
 }
 if (bCam) SNL::OfferBuzz(Name, S47Three::ToThree(Centre), FVector::Dist(Cam, Centre) / 100, bOn ? Level : 0, Outer);
}

void FSign::Destroy()
{
 if (UStaticMeshComponent* C = Halo.Get()) C->DestroyComponent();
 if (UPointLightComponent* L = Spill.Get()) L->DestroyComponent();
 Halo.Reset(); HaloMid.Reset(); Spill.Reset();
}

bool SelfTest(TArray<FString>& Lines)
{
 const bool bWasOff = SNL::bTestOff;
 SNL::bTestOff = false;
 bool bRange = true, bSame = true, bSteady = true;
 int32 DropDark = 0, WornLow = 0, N = 0; double LongestDark = 0, Dark = 0;
 for (double T = 0; T < 3600; T += 1. / 30, ++N)
 {
  const double S = TubeAt(ETube::Steady, T, 3), W = TubeAt(ETube::Worn, T, 7), D = TubeAt(ETube::Drop, T, 11), B = TubeAt(ETube::Box, T, 5);
  bRange &= S >= 0 && S <= 1 && W >= 0 && W <= 1 && D >= 0 && D <= 1 && B >= 0 && B <= 1;
  bSame &= D == TubeAt(ETube::Drop, T, 11);
  bSteady &= S >= .9 && B >= .96;
  if (D < .1) { ++DropDark; Dark += 1. / 30; LongestDark = FMath::Max(LongestDark, Dark); } else Dark = 0;
  if (W < .5) ++WornLow;
 }
 const double DropShare = double(DropDark) / N, WornShare = double(WornLow) / N;
 // the letter is out a few per cent of the hour, never more than about five seconds at once; the worn tube's stutters are rarer still
 const bool bRare = DropShare > .003 && DropShare < .06 && LongestDark < 5.5 && WornShare > .0005 && WornShare < .03;
 const FLinearColor Red(18, 2.16f, 1.44f), Toned = Tone(Red);
 const bool bHue = Toned.R > Toned.G && Toned.G < Red.G && Toned.B < Red.B && FMath::IsNearlyEqual(Toned.R, Red.R * SNL::NeonGain, .01f) && FMath::IsNearlyEqual(Tone(Red, false).R, Red.R, .01f);
 ETube K = ETube::Steady; bool bSlots = SlotKind(TEXT("M_TR_Cinema_NeonA1"), K) && K == ETube::Drop && SlotKind(TEXT("M_TR_Cinema_NeonZ"), K) && K == ETube::Worn
  && SlotKind(TEXT("M_TR_Radio_OnAirGlow"), K) && K == ETube::Box && !SlotKind(TEXT("M_TR_Cinema_BulbA"), K);
 SNL::bTestOff = true;
 const bool bOff = Tone(Red) == Red && TubeAt(ETube::Drop, 1.2, 11) == 1 && Core(.55f) == .55f;
 SNL::bTestOff = bWasOff;
 const bool bOk = bRange && bSame && bSteady && bRare && bHue && bSlots && bOff;
 Lines.Add(FString::Printf(TEXT("%s Neon: tubes in 0..1 %d, deterministic %d, steady over .9 %d, letter dark %.2f%% of an hour (longest %.1f s), worn stutter %.2f%%, hue kept %d, slots %d, off is as before %d"),
  bOk ? TEXT("PASS") : TEXT("FAIL"), bRange, bSame, bSteady, DropShare * 100, LongestDark, WornShare * 100, bHue, bSlots, bOff));
 return bOk;
}
}
