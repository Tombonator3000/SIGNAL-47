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
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Neon, Log, All);

namespace S47NeonLocal
{
 TAutoConsoleVariable<int32> CvNeon(TEXT("s47.neon"), 1,
  TEXT("NEON-20261119: 1 (default) the town's neon signs as neon: saturated tubes, halo, coloured spill, shimmer, a rare stutter and a letter that drops out, a buzz near them; 0 the signs exactly as before."));
 TAutoConsoleVariable<float> CvGain(TEXT("s47.neon.Gain"), .35f, TEXT("NEON-20261119: the neon tubes' emissive, times this (with s47.neon 1)."));
 TAutoConsoleVariable<float> CvSat(TEXT("s47.neon.Sat"), .5f,
  TEXT("NEON-20261119: how far the channels under a tube's strongest are cut (0: the imported colour; 1: the hue alone), so the tone curve keeps a red tube red."));
 TAutoConsoleVariable<float> CvCore(TEXT("s47.neon.Core"), .12f, TEXT("NEON-20261119: M_TR_Neon's white core seen face on (imported .55, which the tone curve turned pink)."));
 TAutoConsoleVariable<float> CvHalo(TEXT("s47.neon.Halo"), 0.f, TEXT("NEON-20261119: the halo cards round the signs, times this (0: retired in favor of native BM_SOG bloom)."));
 TAutoConsoleVariable<float> CvHaloShare(TEXT("s47.neon.HaloShare"), .13f, TEXT("NEON-20261119: the halo's centre brightness at a sign's full level (scene units, before the tone curve; each sign scales it)."));
 TAutoConsoleVariable<float> CvSpill(TEXT("s47.neon.Spill"), 1.f, TEXT("NEON-20261119: the coloured spill lights in front of the signs (unshadowed), times this (0: none)."));
 TAutoConsoleVariable<float> CvShimmer(TEXT("s47.neon.Shimmer"), 1.f, TEXT("NEON-20261119: the 60 Hz shimmer's depth, times this (0: steady)."));
 TAutoConsoleVariable<float> CvFlicker(TEXT("s47.neon.Flicker"), 1.f, TEXT("NEON-20261119: how often a worn tube stutters and the letter drops out, times this (0: never)."));
 TAutoConsoleVariable<float> CvBuzz(TEXT("s47.neon.Buzz"), 1.f, TEXT("NEON-20261119: the buzz of the nearest lit sign, times this (0: none)."));
 TAutoConsoleVariable<float> CvBuzzReach(TEXT("s47.neon.BuzzReach"), 12.f, TEXT("NEON-20261119: the buzz is heard from the nearest lit sign within this many metres."));
 TAutoConsoleVariable<int32> CvDemo(TEXT("s47.neon.Demo"), 0,
  TEXT("NEON-20261119: 1 every eight seconds: the dropping letter goes out (1.0-3.5 s) and the worn tubes stutter (5.0-6.2 s), for the picture sequence; 0 the game's own rare times."));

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
  const bool bWant = !Buzz.Best.IsEmpty() && CvNeon.GetValueOnGameThread() > 0 && CvBuzz.GetValueOnGameThread() > 0;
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
  A->SoundMixFrame(BuzzKey, 0, 0, .3 * Buzz.BestLevel * CvBuzz.GetValueOnGameThread(), A->Ctx->CurrentTime());
 }
 void OfferBuzz(const FString& Name, const FVector& AtThree, double Dist, double Level, AActor* Owner)
 {
  if (GFrameCounter != Buzz.Frame)
  {
   if (Buzz.Frame != 0) CommitBuzz();
   Buzz.Frame = GFrameCounter; Buzz.Best.Empty(); Buzz.BestDist = 1e9; Buzz.BestLevel = 0;
  }
  if (Owner) Buzz.Owner = Owner;
  if (Level > .02 && Dist < CvBuzzReach.GetValueOnGameThread() && Dist < Buzz.BestDist) { Buzz.Best = Name; Buzz.BestAt = AtThree; Buzz.BestDist = Dist; Buzz.BestLevel = Level; }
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
bool On() { return SNL::CvNeon.GetValueOnGameThread() > 0; }

double TubeAt(ETube Kind, double T, uint32 Seed)
{
 if (!On() || !FMath::IsFinite(T)) return 1;
 // the shimmer: the mains' flicker sampled by the frame (a little, unevenly) and a slow breath of the gas, about a third of a hertz
 const double Sh = FMath::Clamp(double(SNL::CvShimmer.GetValueOnGameThread()), 0., 4.) * (Kind == ETube::Box ? 1. / 3 : 1.);
 double K = 1 - Sh * (.022 * SNL::Hash2(FMath::FloorToDouble(T * 60), Seed) + .014 * (.5 + .5 * FMath::Sin(2 * UE_DOUBLE_PI * .37 * T + Seed)));
 const double Rate = FMath::Max(0., double(SNL::CvFlicker.GetValueOnGameThread()));
 if (Rate <= 0 || Kind == ETube::Steady || Kind == ETube::Box) return FMath::Clamp(K, 0., 1.);
 if (SNL::CvDemo.GetValueOnGameThread() > 0)
 {
  // the picture sequence: the same events, every eight seconds
  const double P = FMath::Fmod(T, 8.);
  if (Kind == ETube::Drop) { if (P >= 1 && P < 1.35) K *= SNL::Stutter(T, Seed, 18); else if (P >= 1.35 && P < 3.5) K *= .02; else if (P >= 3.5 && P < 4.0) K *= SNL::Stutter(T, Seed + 5, 15); }
  else if (P >= 5 && P < 6.2) K *= SNL::Stutter(T, Seed, 14);
  return FMath::Clamp(K, 0., 1.);
 }
 if (Kind == ETube::Worn)
 {
  // a window of 23 s; in about three of ten a stutter of 0.4 to 1.5 s somewhere in it
  constexpr double W = 23;
  const double N = FMath::FloorToDouble((T + Seed % 23) / W), P = T + Seed % 23 - N * W;
  if (SNL::Hash2(N, Seed) < .3 * Rate)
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
  if (SNL::Hash2(N, Seed) < .35 * Rate)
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
 const float E = 1.f + 2.f * FMath::Clamp(SNL::CvSat.GetValueOnGameThread(), 0.f, 1.f), G = bGain ? FMath::Max(0.f, SNL::CvGain.GetValueOnGameThread()) : 1.f;
 const auto Ch = [P, E, G](float V) { return P * FMath::Pow(FMath::Clamp(V / P, 0.f, 1.f), E) * G; };
 return FLinearColor(Ch(C.R), Ch(C.G), Ch(C.B), C.A);
}

float Core(float Fallback) { return On() ? FMath::Max(0.f, SNL::CvCore.GetValueOnGameThread()) : Fallback; }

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
 if (UStaticMeshComponent* C = Halo.Get())
 {
  double K = bOn && bCam ? Level * Night * SNL::CvHaloShare.GetValueOnGameThread() * SNL::CvHalo.GetValueOnGameThread() * HaloShare : 0;
  if (K > 1e-4)
  {
   FVector To = Cam - Centre; const double Dist = To.Size(); To = Dist > 1 ? To / Dist : Normal;
   // (one face: nothing from behind, little edge on; close up the card would fill the view)
   if (!bTwoSided) K *= FMath::Clamp(FVector::DotProduct(To, Normal) * 3, 0., 1.);
   K *= FMath::Clamp((Dist - 150) / 250, 0., 1.);
   if (K > 1e-4)
   {
    if (bBillboard) C->SetWorldLocationAndRotation(Centre + To * FMath::Min(80., Dist * .3), FRotationMatrix::MakeFromZY(To, FVector::UpVector).Rotator());
    else C->SetWorldLocationAndRotation(Centre + Normal * 12., FRotationMatrix::MakeFromZY(Normal, FVector::UpVector).Rotator());
    C->SetWorldScale3D(FVector(Size.X / 100, Size.Y / 100, 1));
    if (UMaterialInstanceDynamic* Mid = HaloMid.Get()) Mid->SetScalarParameterValue(TEXT("Brightness"), float(K));
   }
  }
  if (C->IsVisible() != (K > 1e-4)) C->SetVisibility(K > 1e-4);
 }
 if (UPointLightComponent* L = Spill.Get())
 {
  const double Lm = bOn ? Level * Night * SpillLumens * SNL::CvSpill.GetValueOnGameThread() : 0;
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
 IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.neon"));
 IConsoleVariable* Demo = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.neon.Demo"));
 const int32 Was = Cv ? Cv->GetInt() : 1, WasDemo = Demo ? Demo->GetInt() : 0;
 if (Cv) Cv->Set(1, ECVF_SetByCode);
 if (Demo) Demo->Set(0, ECVF_SetByCode);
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
 const bool bHue = Toned.R > Toned.G && Toned.G < Red.G && Toned.B < Red.B && FMath::IsNearlyEqual(Toned.R, Red.R * SNL::CvGain.GetValueOnGameThread(), .01f) && FMath::IsNearlyEqual(Tone(Red, false).R, Red.R, .01f);
 ETube K = ETube::Steady; bool bSlots = SlotKind(TEXT("M_TR_Cinema_NeonA1"), K) && K == ETube::Drop && SlotKind(TEXT("M_TR_Cinema_NeonZ"), K) && K == ETube::Worn
  && SlotKind(TEXT("M_TR_Radio_OnAirGlow"), K) && K == ETube::Box && !SlotKind(TEXT("M_TR_Cinema_BulbA"), K);
 if (Cv) Cv->Set(0, ECVF_SetByCode);
 const bool bOff = Tone(Red) == Red && TubeAt(ETube::Drop, 1.2, 11) == 1 && Core(.55f) == .55f;
 if (Cv) Cv->Set(Was, ECVF_SetByCode);
 if (Demo) Demo->Set(WasDemo, ECVF_SetByCode);
 const bool bOk = bRange && bSame && bSteady && bRare && bHue && bSlots && bOff;
 Lines.Add(FString::Printf(TEXT("%s Neon: tubes in 0..1 %d, deterministic %d, steady over .9 %d, letter dark %.2f%% of an hour (longest %.1f s), worn stutter %.2f%%, hue kept %d, slots %d, off is as before %d"),
  bOk ? TEXT("PASS") : TEXT("FAIL"), bRange, bSame, bSteady, DropShare * 100, LongestDark, WornShare * 100, bHue, bSlots, bOff));
 return bOk;
}
}
