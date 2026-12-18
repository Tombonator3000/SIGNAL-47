#include "S47InvasionStage.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47InvasionChip.h"
#include "S47FxPass.h"
#include "S47Main.h"
#include "S47Score.h"
#include "S47Sky.h"
#include "S47Three.h"
#include "S47Weather.h"
#include "S47WeatherLive.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Invasion, Log, All);

// INVASION-20261116: see S47InvasionStage.h.
namespace S47InvasionLocal
{
 const TCHAR* const SaucerPath = TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer");
 constexpr double CraftWidthM = 18, CraftLowM = 34, CraftHighM = 140, CraftAsideM = 160;
 inline double Rnd(double A, double B) { return A + (B - A) * double(FMath::FRand()); }
 inline double Smooth(double X) { const double T = FMath::Clamp(X, 0., 1.); return T * T * (3. - 2. * T); }
}

FS47InvasionStage::~FS47InvasionStage() { Stop(); }

bool FS47InvasionStage::ChipClearJingle() const { return Chip && Chip->ClearJingleOn(); }

uint8 FS47InvasionStage::DevWeatherOf(S47DevWaves::EWeather W)
{
 using EDev = FS47WeatherLive::EDev;
 switch (W)
 {
 case S47DevWaves::EWeather::Dust: return uint8(EDev::Sand);
 case S47DevWaves::EWeather::Storm: return uint8(EDev::Shower);
 case S47DevWaves::EWeather::Fog: return uint8(EDev::Haze);
 default: return uint8(EDev::Calm);
 }
}

double FS47InvasionStage::ScoreLevel(S47DevWaves::EPhase Phase, double BannerLeft, double Progress)
{
 using S47DevWaves::EPhase;
 if (Phase == EPhase::Banner)
 {
  // INVASION-MUSIC-20261116: the bed between the waves is heard (it is still by itself), then held back in the last second and a
  // half: the breath before the wave, which comes in with its own blow
  const double Left = FMath::Clamp(BannerLeft, 0., S47DevWaves::BannerSeconds);
  return Left > 1.5 ? .85 : .3 + .55 * S47InvasionLocal::Smooth((Left - .3) / 1.2);
 }
 if (Phase == EPhase::Fight) return FMath::Lerp(.75, 1., S47InvasionLocal::Smooth(Progress));
 return 1.;
}

FString FS47InvasionStage::CueFor(S47DevWaves::EPhase Phase, int32 Wave)
{
 using S47DevWaves::EPhase;
 switch (Phase)
 {
 case EPhase::Banner: return S47Score::InvBetween;
 case EPhase::Dead: return S47Score::InvTaken;
 case EPhase::Fight: return S47DevWaves::WaveDef(Wave).bBoss ? S47Score::InvBoss : FMath::Max(1, Wave) <= 3 ? S47Score::InvWavesLow : S47Score::InvWavesHigh;
 default: return FString();
 }
}

double FS47InvasionStage::CueFade(const FString& Cue)
{
 return Cue == S47Score::InvBetween ? 2.5 : Cue == S47Score::InvMenu ? 3. : .05;
}

double FS47InvasionStage::CraftDown(S47DevWaves::EPhase Phase, double BannerLeft)
{
 using S47DevWaves::EPhase;
 if (Phase != EPhase::Banner) return 0.;
 // it comes down as the wave is cleared, hangs there, and goes up again in the last two seconds before the next
 const double Into = S47DevWaves::BannerSeconds - FMath::Clamp(BannerLeft, 0., S47DevWaves::BannerSeconds);
 return S47InvasionLocal::Smooth(Into / 1.6) * (1. - S47InvasionLocal::Smooth((Into - (S47DevWaves::BannerSeconds - 2.)) / 2.));
}

void FS47InvasionStage::Begin(const FVector& ArenaThree)
{
 Stop();
 Arena = ArenaThree;
 RainCover = S47RainCover::FState();
 bBegun = true; Age = 0; NextBolt = 4; CraftK = 0; Spin = 0; WaveNow = 0; CueNow.Empty(); WeatherNow = S47DevWaves::EWeather::Num;
 Build();
 // INVASION-CHIP-20261126: the SID music and the 8-bit layers, read now (nothing with s47.invasion.Chip 0)
 Chip = MakeShared<FS47InvasionChip>();
 if (M && M->Audio) Chip->Load(M->Audio.Get());
 UE_LOG(LogS47Invasion, Display, TEXT("S47: invasion stage: begun at %.1f %.1f (craft %s, the craft's system %s, rain %s)"), Arena.X, Arena.Z,
  Hull.IsValid() ? TEXT("on") : TEXT("off"), UfoFx.IsValid() ? TEXT("NS_S47_Ufo") : TEXT("lights only"), RainFx.IsValid() ? TEXT("NS_S47_Rain") : TEXT("the weather's own"));
}

void FS47InvasionStage::Build()
{
 using namespace S47InvasionLocal;
 AS47Web* W = M ? M->Web.Get() : nullptr;
 USceneComponent* Root = W ? W->GetRootComponent() : nullptr;
 if (!W || !Root) return;
 // the craft: the saucer (or a dark flat drum standing in), its rim lights and the beam
 UStaticMesh* Saucer = LoadObject<UStaticMesh>(nullptr, SaucerPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
 UStaticMesh* Drum = Saucer ? Saucer : LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 if (Drum)
 {
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
  C->SetupAttachment(Root); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Drum);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(true); C->SetCanEverAffectNavigation(false);
  if (!Saucer)
   if (UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")))
   {
    UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Lit, W);
    Mi->SetVectorParameterValue(TEXT("Color"), FLinearColor(.024f, .029f, .035f)); Mi->SetScalarParameterValue(TEXT("Roughness"), .35f); Mi->SetScalarParameterValue(TEXT("NativeLighting"), 1);
    C->SetMaterial(0, Mi);
   }
  const FBoxSphereBounds B = Drum->GetBounds();
  const double Width = FMath::Max(1., double(FMath::Max(B.BoxExtent.X, B.BoxExtent.Y)) * 2.);
  const double Scale = CraftWidthM * 100. / Width;
  C->SetWorldScale3D(Saucer ? FVector(Scale) : FVector(Scale, Scale, Scale * .06));
  C->SetVisibility(false);
  C->RegisterComponent();
  Hull = C; Parts.Add(C);
 }
 for (int32 I = 0; I < 4; ++I)
 {
  UPointLightComponent* L = NewObject<UPointLightComponent>(W);
  L->SetupAttachment(Root); L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f);
  L->SetLightColor(I % 2 ? FLinearColor(1.f, .08f, .05f) : FLinearColor(.6f, .85f, 1.f));
  L->SetAttenuationRadius(6000.f); L->SetCastShadows(false);
  L->RegisterComponent();
  RimLights.Add(L); Parts.Add(L);
 }
 {
  // the beam: straight down onto the arena, cold, and it throws shadows (the bodies' and the trucks' across the yard)
  USpotLightComponent* L = NewObject<USpotLightComponent>(W);
  L->SetupAttachment(Root); L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f);
  L->SetLightColor(FLinearColor(.72f, .86f, 1.f));
  L->SetAttenuationRadius(9000.f); L->SetOuterConeAngle(24.f); L->SetInnerConeAngle(8.f);
  L->SetCastShadows(true); L->SetVolumetricScatteringIntensity(2.5f);
  L->SetWorldRotation(FRotator(-90, 0, 0));
  L->RegisterComponent();
  Beam = L; Parts.Add(L);
 }
 {
  // the lightning's light on the land: one, far, bright, shadowed, on only while a bolt flickers
  UPointLightComponent* L = NewObject<UPointLightComponent>(W);
  L->SetupAttachment(Root); L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f);
  L->SetLightColor(FLinearColor(.78f, .82f, 1.f));
  L->SetAttenuationRadius(60000.f); L->SetCastShadows(true);
  L->RegisterComponent();
  BoltLight = L; Parts.Add(L);
 }
 if (UNiagaraComponent* C = S47FxPass::Make(W, Root, S47FxPass::Ufo, TEXT("S47InvasionUfoFx"))) { UfoFx = C; Parts.Add(C); }
 if (UNiagaraComponent* C = S47FxPass::Make(W, Root, S47FxPass::Rain, TEXT("S47InvasionRainFx"))) { RainFx = C; Parts.Add(C); }
 for (int32 I = 0; I < 3; ++I) if (UNiagaraComponent* C = S47FxPass::Make(W, Root, S47FxPass::Strike, *FString::Printf(TEXT("S47InvasionBolt%d"), I))) { BoltFx.Add(C); Parts.Add(C); }
 for (int32 I = 0; I < 4; ++I) if (UNiagaraComponent* C = S47FxPass::Make(W, Root, S47FxPass::Smoke, *FString::Printf(TEXT("S47InvasionMist%d"), I))) { MistFx.Add(C); Parts.Add(C); }
}

void FS47InvasionStage::SetWeather(S47DevWaves::EWeather W)
{
 if (W == WeatherNow) return;
 WeatherNow = W;
 if (M && M->Freeform && M->Freeform->Weather) M->Freeform->Weather->Dev(FS47WeatherLive::EDev(DevWeatherOf(W)), 1e6);
 UE_LOG(LogS47Invasion, Display, TEXT("S47: invasion stage: the weather turns: %s"), S47DevWaves::WeatherName(W));
}

void FS47InvasionStage::WaveBegins(int32 Wave)
{
 if (!M || !M->Audio) return;
 // the blow as it begins: low and heavy, the craft's sound under it
 M->Audio->Thunder(.45f);
 M->Audio->Sfx(TEXT("alienRadio"), FS47Sound{ .Gain = .45f, .Rate = .55f, .Dur = 1.6f });
 UE_LOG(LogS47Invasion, Display, TEXT("S47: invasion stage: wave %d begins"), Wave);
}

void FS47InvasionStage::Step(double Dt, int32 Wave, S47DevWaves::EPhase Phase, double BannerLeft, double Progress, const FVector& FeetThree)
{
 if (!bBegun || !M) return;
 Age += Dt;
 // the night: lifted to a blue dark, never under the minimum (the moon's own light is read each frame: a full moon needs little)
 const double MoonK = M->Web ? double(M->Web->MoonLightNow()) : 1.;
 FS47Sky::InvasionLift = S47DevWaves::NightLift(MoonK);
 // the weather of the wave (it turns as the banner of the next one is up)
 SetWeather(S47DevWaves::WeatherOf(FMath::Max(1, Wave)));
 WaveNow = Wave;
 StepCraft(Dt, Phase, BannerLeft);
 StepStorm(Dt, FeetThree);
 StepMist(FeetThree);
 if (Chip) Chip->Step(Dt, Phase, Wave, BannerLeft, Progress);
 StepScore(Phase, BannerLeft, Progress, Wave);
}

void FS47InvasionStage::StepCraft(double Dt, S47DevWaves::EPhase Phase, double BannerLeft)
{
 using namespace S47InvasionLocal;
 const double Want = CraftDown(Phase, BannerLeft);
 CraftK += (Want - CraftK) * FMath::Min(1., Dt * 2.5);
 Spin += Dt * (.25 + .9 * CraftK);
 // where it is: over the arena when down, high and off to the north-east when up, drifting a little
 const FVector High = Arena + FVector(CraftAsideM * .7, CraftHighM, -CraftAsideM * .7);
 const FVector Low = Arena + FVector(FMath::Sin(Age * .21) * 3., CraftLowM + FMath::Sin(Age * .7) * .6, FMath::Cos(Age * .17) * 3.);
 const FVector At = FMath::Lerp(High, Low, CraftK);
 const FVector AtUE = S47Three::ToUE(At);
 const bool bCalm = M->Flow && M->Flow->bCalmFlash;
 if (UStaticMeshComponent* H = Hull.Get())
 {
  H->SetVisibility(true);
  H->SetWorldLocationAndRotation(AtUE, FRotator(FMath::Sin(Age * .5) * 3. * CraftK, FMath::RadiansToDegrees(Spin) * .2, FMath::Cos(Age * .4) * 3. * CraftK));
 }
 for (int32 I = 0; I < RimLights.Num(); ++I) if (UPointLightComponent* L = RimLights[I].Get())
 {
  const double A = Spin + I * HALF_PI;
  L->SetWorldLocation(AtUE + FVector(FMath::Cos(A), FMath::Sin(A), -.05) * CraftWidthM * 50.);
  // slow, never a flash: each comes and goes over a second
  const double Pulse = .55 + .45 * FMath::Sin(Age * 1.4 + I * 1.7);
  L->SetIntensity(float((I % 2 ? 900. : 1400.) * (.25 + .75 * CraftK) * Pulse * (bCalm ? .6 : 1.)));
 }
 const double Ground = Arena.Y;
 const double BeamLen = FMath::Max(1., At.Y - Ground);
 if (USpotLightComponent* B = Beam.Get())
 {
  B->SetWorldLocation(AtUE - FVector(0, 0, 60));
  B->SetIntensity(float(26000. * Smooth((CraftK - .35) / .5)));
  B->SetAttenuationRadius(float(BeamLen * 100. + 1500.));
 }
 if (UNiagaraComponent* U = UfoFx.Get())
 {
  if (!U->IsActive()) U->Activate(true);
  U->SetWorldLocation(AtUE - FVector(0, 0, 80));
  S47FxPass::Apply(U, S47FxPass::UfoFrame(CraftWidthM * 45., BeamLen * 100., Smooth((CraftK - .35) / .5), Spin, .4 + .6 * CraftK, S47FxPass::Tier(M), bCalm));
 }
}

void FS47InvasionStage::Bolt(const FVector& FeetThree)
{
 using namespace S47InvasionLocal;
 // a strike round the arena, near enough to light it and never on the player: 45 to 160 m off
 const double A = Rnd(0, 2 * PI), R = Rnd(45, 160);
 FVector Base = FeetThree + FVector(FMath::Cos(A) * R, 0, FMath::Sin(A) * R);
 if (UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr)
 {
  FHitResult Hit;
  if (World->LineTraceSingleByChannel(Hit, S47Three::ToUE(Base + FVector(0, 80, 0)), S47Three::ToUE(Base - FVector(0, 80, 0)), ECC_Visibility)) Base.Y = S47Three::ToThree(Hit.ImpactPoint).Y;
 }
 FBolt B; B.Base = Base; B.Top = Base + FVector(Rnd(-60, 60), 900, Rnd(-60, 60)); B.Power = Rnd(.7, 1.2); B.Life = .55 + .35 * B.Power;
 for (const TWeakObjectPtr<UNiagaraComponent>& W : BoltFx)
 {
  UNiagaraComponent* C = W.Get();
  if (!C || Bolts.ContainsByPredicate([C](const FBolt& O) { return O.Fx.Get() == C; })) continue;
  C->SetWorldLocation(S47Three::ToUE(Base));
  S47FxPass::Apply(C, S47FxPass::StrikeStart(S47Three::ToUE(B.Top) - S47Three::ToUE(Base), FMath::Rand(), 3, B.Power, S47FxPass::Tier(M), M->Flow && M->Flow->bCalmFlash));
  S47FxPass::Apply(C, S47FxPass::StrikeFrame(1, S47FxPass::StrikeWidthCm(R, 1)));
  C->Activate(true);
  B.Fx = C;
  break;
 }
 Bolts.Add(B);
 // the thunder after the light: one second for every 343 metres
 if (M->Audio && M->Audio->Ctx.IsValid())
 {
  TWeakObjectPtr<US47Audio> Au = M->Audio.Get();
  const float Strength = float(FMath::Clamp(1.2 - R / 200., .35, 1.));
  M->Audio->Ctx->SetTimeout(R / 343. + .1, [Au, Strength] { if (Au.IsValid()) Au->Thunder(Strength); });
 }
}

bool FS47InvasionStage::RainFxActive() const
{
 const UNiagaraComponent* C = RainFx.Get();
 return C && C->IsActive();
}

void FS47InvasionStage::StepStorm(double Dt, const FVector& FeetThree)
{
 using namespace S47InvasionLocal;
 const bool bStorm = WeatherNow == S47DevWaves::EWeather::Storm;
 const bool bCalm = M->Flow && M->Flow->bCalmFlash;
 // the rain round the player (SHOWER-RAIN-20261125: Claim, so the weather's shower rain stands aside while the storm rains)
 if (bStorm) S47RainCover::Claim();
 if (UNiagaraComponent* C = RainFx.Get())
 {
  const S47FxPass::FRain R = S47FxPass::RainRates(bStorm ? .85 : 0., S47FxPass::Tier(M));
  if (bStorm && !C->IsActive()) C->Activate(true);
  if (C->IsActive())
  {
   // RAIN-INDOOR-20261124: in the sky-open columns round the player only, faded out in SARO's rooms (S47RainCover)
   const S47Weather::FLive& L = S47Weather::Live();
   S47RainCover::Drive(RainCover, M, C, FeetThree, Dt, R.Cpu, R.Gpu, R.Splash, FVector(L.DirX, L.DirZ, 0) * 260. * FMath::Max(.3, L.Wind), FMath::Max(FMath::Max(Flash, .1), TestRainLit));
   if (!bStorm && R.Cpu == 0 && R.Gpu == 0) C->DeactivateImmediate();
  }
 }
 // D209-TESTFIX: with NS_S47_Rain not loaded (S47FxPass::Has false: "fx pass ... NS_S47_Rain absent", seen in -game runs of the
 // editor build) there is no component to drive, but the cover is still measured in a storm, so the state -S47RainShots reads (and
 // the rain as soon as the system loads) follows the roofs and the rooms. Nothing is drawn; with RainOcclusion 0 Step only sets alpha 1.
 else if (bStorm && M->Player) S47RainCover::Step(RainCover, M, FeetThree, Dt);
 // the lightning: a strike every few seconds (with Calm flashes rarer, and its light softer)
 if (bStorm)
 {
  NextBolt -= Dt;
  if (NextBolt <= 0) { NextBolt = bCalm ? Rnd(9, 15) : Rnd(3.5, 8.); Bolt(FeetThree); }
 }
 double Lit = 0; FVector LitAt = FeetThree;
 for (int32 I = Bolts.Num() - 1; I >= 0; --I)
 {
  FBolt& B = Bolts[I];
  B.Age += Dt;
  const double T = B.Age / B.Life;
  // a return stroke or two, as the strike field's: lit, out, back, gone
  const double Flick = T < .12 ? 1. : T < .22 ? .25 : T < .34 ? .9 : T < .45 ? .2 : T < .6 ? .6 * (1. - (T - .45) / .15) : 0.;
  const double K = Flick * B.Power;
  if (UNiagaraComponent* C = B.Fx.Get()) S47FxPass::Apply(C, S47FxPass::StrikeFrame(K, S47FxPass::StrikeWidthCm(FVector::Dist(B.Base, FeetThree), K)));
  if (K > Lit) { Lit = K; LitAt = (B.Base + B.Top) * .5; }
  if (B.Age >= B.Life) { if (UNiagaraComponent* C = B.Fx.Get()) C->Deactivate(); Bolts.RemoveAt(I); }
 }
 Flash = Lit * (bCalm ? .35 : 1.);
 FS47Sky::InvasionFlash = Flash * .8;
 FS47Sky::InvasionFlashDir = (LitAt - FeetThree).GetSafeNormal();
 if (UPointLightComponent* L = BoltLight.Get())
 {
  L->SetWorldLocation(S47Three::ToUE(LitAt));
  L->SetIntensity(float(3.0e7 * Flash));
 }
}

void FS47InvasionStage::StepMist(const FVector& FeetThree)
{
 // the fog wave: mist lying on the ground round the player (the haze is the weather's)
 const bool bFog = WeatherNow == S47DevWaves::EWeather::Fog;
 for (int32 I = 0; I < MistFx.Num(); ++I) if (UNiagaraComponent* C = MistFx[I].Get())
 {
  if (!bFog) { if (C->IsActive()) { S47FxPass::FSmoke S; S.Rate = 0; S47FxPass::Apply(C, S47FxPass::SmokeFrame(S)); C->Deactivate(); } continue; }
  if (!C->IsActive()) C->Activate(true);
  const double A = I * HALF_PI + Age * .02;
  C->SetWorldLocation(S47Three::ToUE(FeetThree + FVector(FMath::Cos(A) * 14., .2, FMath::Sin(A) * 14.)));
  S47FxPass::FSmoke S;
  S.Rate = float(S47FxPass::Share(S47FxPass::Tier(M)) * 6.); S.Velocity = FVector(30, 10, 0); S.Rise = 4; S.Spread = 900; S.Size = 380; S.Grow = 600; S.Life = 9;
  S.Color = FLinearColor(.36f, .42f, .52f, .16f);
  S47FxPass::Apply(C, S47FxPass::SmokeFrame(S));
 }
}

void FS47InvasionStage::StepScore(S47DevWaves::EPhase Phase, double BannerLeft, double Progress, int32 Wave)
{
 // INVASION-CHIP-20261126: while the SID music plays, the old score stands back to nothing (still owned, so the night's own
 // score does not come in under it)
 FS47Score::InvasionDuck = Chip && Chip->MusicOn() ? 0. : ScoreLevel(Phase, BannerLeft, Progress);
 if (!M || !M->Score) return;
 // INVASION-MUSIC-20261116: the cue of the moment, from INVASION's own pool (its piece when staged, else one of the night's)
 const FString Want = CueFor(Phase, Wave);
 if (Want == CueNow) return;
 CueNow = Want;
 const FString Piece = Want.IsEmpty() ? FString() : M->Score->PickInvasion(Want);
 if (!Piece.IsEmpty() && M->Score->Own(Piece, CueFade(Want)))
 {
  bOwned = true;
  UE_LOG(LogS47Invasion, Display, TEXT("S47: invasion stage: the score plays %s (%s) for wave %d"), *Piece, *Want, Wave);
 }
}

void FS47InvasionStage::Stop()
{
 if (!bBegun) return;
 bBegun = false;
 FS47Sky::InvasionLift = 1; FS47Sky::InvasionFlash = 0;
 FS47Score::InvasionDuck = 1;
 const bool bLive = !IsEngineExitRequested() && !IsGarbageCollecting() && IsValid(M) && !M->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed);
 if (bLive)
 {
  if (bOwned && M->Score.IsValid()) M->Score->Own(FString());
  if (M->Freeform && M->Freeform->Weather) M->Freeform->Weather->Dev(FS47WeatherLive::EDev::None, 0);
  for (int32 I = Parts.Num() - 1; I >= 0; --I) if (USceneComponent* C = Parts[I].Get(); IsValid(C)) C->DestroyComponent();
 }
 bOwned = false;
 Chip.Reset();
 Parts.Reset(); RimLights.Reset(); BoltFx.Reset(); MistFx.Reset(); Bolts.Reset();
 Hull.Reset(); Beam.Reset(); BoltLight.Reset(); UfoFx.Reset(); RainFx.Reset();
 UE_LOG(LogS47Invasion, Display, TEXT("S47: invasion stage: over, the night and the weather as they were"));
}

bool FS47InvasionStage::SelfTest(TArray<FString>& Lines)
{
 using namespace S47DevWaves;
 bool bOk = true;
 const auto Check = [&](bool bGood, const FString& What) { Lines.Add(FString::Printf(TEXT("%s invasion: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
 // the weathers in turn
 Check(WeatherOf(1) == EWeather::Clear && WeatherOf(2) == EWeather::Dust && WeatherOf(3) == EWeather::Storm && WeatherOf(4) == EWeather::Fog && WeatherOf(5) == EWeather::Clear && WeatherOf(0) == EWeather::Clear,
  TEXT("the waves' weather: a clear night, wind and dust, rain and lightning, fog, and round again"));
 Check(DevWeatherOf(EWeather::Clear) == uint8(FS47WeatherLive::EDev::Calm) && DevWeatherOf(EWeather::Dust) == uint8(FS47WeatherLive::EDev::Sand)
  && DevWeatherOf(EWeather::Storm) == uint8(FS47WeatherLive::EDev::Shower) && DevWeatherOf(EWeather::Fog) == uint8(FS47WeatherLive::EDev::Haze),
  TEXT("each wave's weather is the live weather's own (calm, sand, shower, haze)"));
 // the night is never under the minimum, whatever the moon
 {
  bool bFloor = true, bNoDay = true;
  for (double Moon = .2; Moon <= 2.5; Moon += .05) { const double L = NightLift(Moon); bFloor &= Moon * L >= MinNight - 1e-6 || L >= MostLift; bNoDay &= L >= 1 && L <= MostLift; }
  Check(bFloor && bNoDay && NightLift(.4) * .4 >= MinNight - 1e-6 && NightLift(2.5) >= 1., FString::Printf(TEXT("INVASION's night is at least %.1f times the approved half-moon night, moon or none (a moonless night lifted %.1f times)"), MinNight, NightLift(.4)));
  Check(IsDeepNight(NightClock) && IsDeepNight(23 * 3600.) && !IsDeepNight(20 * 3600.) && !IsDeepNight(12 * 3600.), TEXT("INVASION is fought at night: the clock goes to 00:40 unless it is deep night already"));
 }
 // the score (INVASION-MUSIC-20261116): the bed between, the breath before, the build in the fight, and the cue for each moment
 {
  const double Early = ScoreLevel(EPhase::Banner, BannerSeconds - .5, 0), Late = ScoreLevel(EPhase::Banner, .2, 0);
  const double Start = ScoreLevel(EPhase::Fight, 0, 0), End = ScoreLevel(EPhase::Fight, 0, 1);
  Check(Early > .7 && Late < .35 && Start > Late && End > Start && FMath::IsNearlyEqual(End, 1.) && ScoreLevel(EPhase::Dead, 0, 0) == 1. && ScoreLevel(EPhase::Off, 0, 0) == 1.,
   TEXT("the bed is heard between the waves, held back in the banner's last second and a half, and the wave builds; off, as it was"));
  Check(CueFor(EPhase::Banner, 2) == S47Score::InvBetween && CueFor(EPhase::Fight, 1) == S47Score::InvWavesLow && CueFor(EPhase::Fight, 3) == S47Score::InvWavesLow
   && CueFor(EPhase::Fight, 4) == S47Score::InvWavesHigh && CueFor(EPhase::Fight, 5) == S47Score::InvBoss && CueFor(EPhase::Fight, 6) == S47Score::InvWavesHigh
   && CueFor(EPhase::Fight, 10) == S47Score::InvBoss && CueFor(EPhase::Dead, 7) == S47Score::InvTaken && CueFor(EPhase::Off, 3).IsEmpty(),
   TEXT("the score's cue: the bed between the waves, the low pulse for waves 1-3, the pressure from 4, the boss every fifth, the cold way out after going down"));
  bool bPool = true;
  for (const FString& Cue : { CueFor(EPhase::Banner, 1), CueFor(EPhase::Fight, 1), CueFor(EPhase::Fight, 4), CueFor(EPhase::Fight, 5), CueFor(EPhase::Dead, 1) })
   bPool &= S47Score::INVASION.Contains(Cue);
  Check(bPool && CueFade(S47Score::InvBetween) > 1. && CueFade(S47Score::InvWavesLow) <= .05 && CueFade(S47Score::InvBoss) <= .05 && CueFade(S47Score::InvTaken) <= .05,
   TEXT("every cue is in INVASION's pool; a wave and the way out begin at once (their own blow), the bed between comes in over seconds"));
 }
 // the craft comes down between the waves only
 Check(CraftDown(EPhase::Fight, 0) == 0 && CraftDown(EPhase::Banner, BannerSeconds * .5) > .9 && CraftDown(EPhase::Banner, .05) < .1 && CraftDown(EPhase::Banner, BannerSeconds) < .05,
  TEXT("the craft comes down over the arena between the waves, and is up and away before the next one comes"));
 bOk &= FS47InvasionChip::SelfTest(Lines); // INVASION-CHIP-20261126
 return bOk;
}
