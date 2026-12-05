#include "S47StrangeLight.h"
#include "S47Fx.h"
#include "S47FxPass.h"
#include "S47Web.h"
#include "S47Main.h"
#include "S47Walker.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "S47Ambience.h"
#include "S47Flow.h"
#include "S47Aftermath.h"
#include "S47Freeform.h"
#include "S47Three.h"
#include "S47SkyVisitors.h"
#include "S47Sky.h"
#include "S47SkyFlicker.h"
#include "HAL/IConsoleManager.h"
#include "NiagaraComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47StrangeLight, Log, All);

namespace S47StrangeLocal
{
 const TCHAR* const OrbSystem = TEXT("/Game/Signal47/FX/NS_S47_Orb.NS_S47_Orb");
 // NS_S47_Orb's fixed bounds are 1200 cm each way and its halo is 6.5 times User.Size across: past this the halo is culled whole.
 constexpr double MaxSizeCm = 360;
 double Smooth(double E0, double E1, double X)
 {
  if (!FMath::IsFinite(X)) return 0;
  const double K = FMath::Clamp((X - E0) / (E1 - E0), 0.0, 1.0);
  return K * K * (3 - 2 * K);
 }
 double Hash(double X) { return FMath::Frac(FMath::Sin(X * 12.9898 + 78.233) * 43758.5453); }
 bool Live(const UObject* O) { return IsValid(O) && !O->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed); }
 bool CanTouch(const AS47Web* W)
 {
  return !IsEngineExitRequested() && !IsGarbageCollecting() && Live(W) && !W->IsActorBeingDestroyed() && IsValid(W->GetWorld()) && !W->GetWorld()->bIsTearingDown;
 }
 // Warm white, pale amber, a cold blue: the three a light is about. Never more than 1.6 between the strongest and weakest channel.
 const FLinearColor Palette[3] = { FLinearColor(1.f, .93f, .82f), FLinearColor(1.f, .81f, .64f), FLinearColor(.70f, .82f, 1.f) };
}

namespace S47StrangeLocal
{
 TAutoConsoleVariable<int32> CVarSeen(TEXT("s47.ufo.Seen"), 1, TEXT("UFO-SEEN: 1 draws the strange lights and the sky lights several times bigger with a slow colour twinkle, 0 the old look."));
 TAutoConsoleVariable<float> CVarSeenScale(TEXT("s47.ufo.SeenScale"), 2.f, TEXT("UFO-SEEN: the size factor with s47.ufo.Seen on, 1 to 5 (2: Tom 9 Nov \"litt større\"; 4 read as a second sun over the diner in the d179 pictures)."));
}

bool S47StrangeLook::SeenOn() { return S47StrangeLocal::CVarSeen.GetValueOnAnyThread(true) != 0; }
double S47StrangeLook::SeenScale()
{
 const double K = double(S47StrangeLocal::CVarSeenScale.GetValueOnAnyThread(true));
 return SeenOn() ? FMath::Clamp(FMath::IsFinite(K) ? K : 4., 1., 5.) : 1.;
}
double S47StrangeLook::SeenRate(int32 Seed) { return .25 + .35 * S47StrangeLocal::Hash(Seed * 1.91 + 5.); }
FLinearColor S47StrangeLook::SeenColour(const FLinearColor& Base, int32 Seed, double Time, double& Swell)
{
 Swell = 1.;
 if (!SeenOn() || !FMath::IsFinite(Time)) return Base;
 const double Wave = FMath::Sin(Time * UE_DOUBLE_TWO_PI * SeenRate(Seed) + Seed * 2.399); // -1 to 1, one swell a period
 const bool bWarm = Base.R >= Base.B;
 const FLinearColor Partner = bWarm ? FLinearColor(.62f, .78f, 1.f) : FLinearColor(1.f, .78f, .5f);
 Swell = 1. + .15 * Wave;
 return FMath::Lerp(Base, Partner, float(.5 + .5 * Wave) * .75f);
}

const S47StrangeLook::FTune& S47StrangeLook::Tune(ES47StrangeKind Kind)
{
 //                                   core  cd     radius scatter see   light  max sh shadowM haze near drone  gain  react
 static const FTune Low   = { 260, 2600,  75, 1.2, 3500, 2200, 6, 2, 900, 4, 170, 1100, .07, 220 };
 static const FTune Orb   = {  90,   80,  17, 1.0,  450,  300, 3, 1,  60, 1,  26,  260, .045, 60 };
 static const FTune Craft = { 120,    0,   0, 0.0, 2500,    0, 0, 0,   0, 0, 120,    0, 0.0, 200 };
 static const FTune Sky   = {   0,    0,   0, 0.0,    0,    0, 0, 0,   0, 0,   0, 2600, .03,   0 };
 switch (Kind)
 {
 case ES47StrangeKind::Orb: return Orb;
 case ES47StrangeKind::Craft: return Craft;
 case ES47StrangeKind::Sky: return Sky;
 default: return Low;
 }
}
const TCHAR* S47StrangeLook::Name(ES47StrangeKind Kind)
{
 static const TCHAR* const Names[] = { TEXT("low"), TEXT("orb"), TEXT("craft"), TEXT("sky") };
 return Names[FMath::Clamp(int32(Kind), 0, 3)];
}

FLinearColor S47StrangeLook::Tint(int32 Seed, double Time)
{
 using namespace S47StrangeLocal;
 const int32 Base = int32(uint32(Seed * 2654435761u) % 3u);
 const int32 Next = Base == 0 ? 1 : 0; // warm towards amber; amber and blue towards warm
 const double Period = 22 + 18 * Hash(Seed * .37);
 const double Toward = .18 * (.5 + .5 * FMath::Sin((FMath::IsFinite(Time) ? Time : 0) * UE_DOUBLE_TWO_PI / Period + Seed));
 return FMath::Lerp(Palette[Base], Palette[Next], float(Toward));
}

double S47StrangeLook::Pulse(double Time, int32 Seed)
{
 const double T = FMath::IsFinite(Time) ? Time : 0;
 const double A = 4 + 3 * S47StrangeLocal::Hash(Seed * 1.13), B = 7 + 4 * S47StrangeLocal::Hash(Seed * 2.71);
 const double V = .95 + .11 * FMath::Sin(T * UE_DOUBLE_TWO_PI / A + Seed) + .06 * FMath::Sin(T * UE_DOUBLE_TWO_PI / B + Seed * .5);
 return FMath::Clamp(V, .78, 1.12);
}

double S47StrangeLook::Flicker(double Time, int32 Seed)
{
 if (!FMath::IsFinite(Time)) return 1;
 // Time in slots of its own length (25 to 40 s); in each, one dip at a hashed moment.
 const double Slot = 25 + 15 * S47StrangeLocal::Hash(Seed * 3.3);
 const double N = FMath::FloorToDouble(Time / Slot), In = Time - N * Slot;
 const double At = 2 + (Slot - 4) * S47StrangeLocal::Hash(N * 7.1 + Seed * .91);
 const double Len = .08 + .1 * S47StrangeLocal::Hash(N * 3.7 + Seed);
 if (In < At || In > At + Len) return 1;
 const double Depth = .2 + .25 * S47StrangeLocal::Hash(N * 5.3 + Seed * 1.7);
 // a quick fall and a slower recovery, as a bad contact
 const double K = (In - At) / Len;
 return Depth + (1 - Depth) * FMath::Clamp(K < .25 ? 1 - K * 4 : (K - .25) / .75, 0.0, 1.0);
}

double S47StrangeLook::LeaveSize(double Show)
{
 const double S = FMath::IsFinite(Show) ? FMath::Clamp(Show, 0.0, 1.0) : 0;
 return S <= 0 ? 0 : FMath::Pow(S, .45);
}
double S47StrangeLook::LeaveGlow(double Show)
{
 const double S = FMath::IsFinite(Show) ? FMath::Clamp(Show, 0.0, 1.0) : 0;
 return S * S;
}

bool S47StrangeLook::LightWanted(double Dist, double Facing, double RadiusM, double RangeM)
{
 if (!FMath::IsFinite(Dist) || RadiusM <= 0 || Dist > RangeM) return false;
 return Facing > -.2 || Dist < RadiusM * 1.3;
}

void S47StrangeLook::PickShadows(const TArray<double>& Dist, int32 Budget, double RangeM, TArray<bool>& InOut)
{
 InOut.SetNumZeroed(Dist.Num());
 TArray<int32> Order;
 for (int32 I = 0; I < Dist.Num(); ++I) if (FMath::IsFinite(Dist[I]) && Dist[I] <= RangeM) Order.Add(I);
 // A light holding a shadow is counted a fifth nearer than it is, so two at nearly the same distance do not swap every pick.
 auto Key = [&](int32 I) { return Dist[I] * (InOut[I] ? .8 : 1.); };
 Order.Sort([&](int32 A, int32 B) { return Key(A) < Key(B); });
 for (bool& B : InOut) B = false;
 for (int32 K = 0; K < Order.Num() && K < Budget; ++K) InOut[Order[K]] = true;
}

FVector S47StrangeLook::Wander(double Time, int32 Seed, double Metres)
{
 const double T = FMath::IsFinite(Time) ? Time : 0;
 return FVector(FMath::Sin(T * .41 + Seed), .5 * FMath::Sin(T * .29 + Seed * 2.1), FMath::Cos(T * .35 + Seed * 1.3)) * Metres;
}

// ---------- the look ----------

FS47StrangeLights::~FS47StrangeLights()
{
 if (!S47StrangeLocal::CanTouch(Web.Get())) return;
 for (FRig& R : Slots)
 {
  if (S47StrangeLocal::Live(R.Core.Get())) R.Core->DestroyComponent();
  if (S47StrangeLocal::Live(R.Haze.Get())) R.Haze->DestroyComponent();
  if (S47StrangeLocal::Live(R.Light.Get())) R.Light->DestroyComponent();
 }
}

bool FS47StrangeLights::Build(AS47Web* W, int32 Count, ES47StrangeKind InKind, const TCHAR* Name, const S47StrangeLook::FTune* InOwn)
{
 if (bReady) return true;
 if (!S47StrangeLocal::CanTouch(W) || Count <= 0) return false;
 Web = W; Type = InKind;
 if (InOwn) Own = *InOwn; else Own.Reset();
 const S47StrangeLook::FTune& T = Tuned();
 USceneComponent* Root = W->GetRootComponent();
 Slots.SetNum(Count); Shadowed.Init(false, Count);
 int32 Made = 0;
 for (int32 I = 0; I < Count; ++I)
 {
  FRig& R = Slots[I];
  // NIAGARA-PASS-20261116: the core is NS_S47_Glow (rays and motes over the same core and halo) when it is in the build, else
  // NS_S47_Orb as before; the air-glow stays NS_S47_Orb, which is only a wide faint halo
  R.Core = S47FxPass::Make(W, Root, S47FxPass::Glow, *FString::Printf(TEXT("%sCore%d"), Name, I));
  R.bGlow = R.Core.IsValid();
  if (!R.bGlow) R.Core = S47Fx::Make(W, Root, S47StrangeLocal::OrbSystem, *FString::Printf(TEXT("%sCore%d"), Name, I));
  if (!R.Core.IsValid()) continue;
  ++Made;
  R.Core->SetWorldRotation(FRotator::ZeroRotator); R.Core->SetWorldScale3D(FVector::OneVector);
  if (I < T.HazeSlots)
  {
   R.Haze = S47Fx::Make(W, Root, S47StrangeLocal::OrbSystem, *FString::Printf(TEXT("%sAir%d"), Name, I));
   if (R.Haze.IsValid()) { R.Haze->SetWorldRotation(FRotator::ZeroRotator); R.Haze->SetWorldScale3D(FVector::OneVector); }
  }
  if (T.Candela > 0 && I < FMath::Max(T.MaxLights, 1) + 2)
  {
   auto* L = NewObject<UPointLightComponent>(W, *FString::Printf(TEXT("%sLight%d"), Name, I));
   L->SetupAttachment(Root); L->SetMobility(EComponentMobility::Movable);
   L->SetIntensityUnits(ELightUnits::Candelas); L->SetUseInverseSquaredFalloff(true); L->SetIntensity(0);
   L->SetAttenuationRadius(float(T.RadiusM * 100)); L->SetSourceRadius(40); L->SetSoftSourceRadius(90);
   L->SetCastShadows(false); L->SetCastVolumetricShadow(false); L->SetVolumetricScatteringIntensity(float(T.Scatter));
   L->SetIndirectLightingIntensity(.35f); L->SetSpecularScale(.4f); L->SetVisibility(false); L->RegisterComponent();
   R.Light = L;
  }
 }
 bReady = Made > 0;
 // SKY-FLICKER-20261125: the flare layer behind the loading screen too (absent asset or switch off: nothing)
 FlareName = Name;
 if (bReady) { Flare = MakeShared<FS47SkyFlare>(); Flare->Build(W, Count, Name); }
 UE_LOG(LogS47StrangeLight, Display, TEXT("S47: strange lights %s (%s): %d of %d glows ready, %d lights, behind the loading screen"), Name, S47StrangeLook::Name(InKind), Made, Count, T.Candela > 0 ? FMath::Min(Count, FMath::Max(T.MaxLights, 1) + 2) : 0);
 return bReady;
}

void FS47StrangeLights::Frame(const TArray<FSlot>& In, const FVector& EyeUE, const FVector& ForwardUE, double Time, bool bLowFx, bool bCalm)
{
 if (!bReady || !S47StrangeLocal::CanTouch(Web.Get())) return;
 using namespace S47StrangeLook;
 const FTune& T = Tuned();
 const double SeenK = SeenScale();
 const int32 MaxLit = bLowFx ? FMath::Max(1, T.MaxLights / 2) : T.MaxLights;
 const int32 Budget = bLowFx ? FMath::Min(1, T.ShadowBudget) : T.ShadowBudget;
 TArray<double> Dists; Dists.Init(TNumericLimits<double>::Max(), Slots.Num());
 TArray<int32> Want;
 // SKY-FLICKER-20261125 (S47SkyFlicker.h): the aircraft character. Roles only for lights over the land (the Low kind without an
 // owner's own tune); the air's twinkle and shimmer for all (they grow with distance, so a near orb barely moves). Off: all ones.
 const S47SkyFlicker::FKnobs FK = S47SkyFlicker::Knobs();
 const bool bAircraft = FK.bOn && Type == ES47StrangeKind::Low && !Own.IsSet();
 TArray<double> SourceK; SourceK.Init(1., Slots.Num());
 if (FK.bOn && S47SkyFlicker::FlareOn() && Flare && !Flare->Ready()) Flare->Build(Web.Get(), Slots.Num(), *FlareName);
 const bool bFlare = FK.bOn && S47SkyFlicker::FlareOn() && Flare && Flare->Ready();
 if (Flare && Flare->Ready()) Flare->Begin(EyeUE);
 for (int32 I = 0; I < Slots.Num(); ++I)
 {
  FRig& R = Slots[I];
  const bool bHas = In.IsValidIndex(I) && In[I].Show > 0 && FMath::IsFinite(In[I].Show) && !In[I].At.ContainsNaN();
  const FVector AtUE = bHas ? S47Three::ToUE(In[I].At) : FVector::ZeroVector;
  const double Dist = bHas ? FVector::Distance(AtUE, EyeUE) / 100 : TNumericLimits<double>::Max();
  const bool bSee = bHas && Dist < T.SeeM;
  if (!bSee)
  {
   if (UNiagaraComponent* C = R.Core.Get()) if (C->IsActive()) C->DeactivateImmediate();
   if (UNiagaraComponent* C = R.Haze.Get()) if (C->IsActive()) C->DeactivateImmediate();
  }
  if (!bHas) continue;
  const FSlot& S = In[I];
  double SeenSwell = 1.;
  const FLinearColor Color = SeenColour(S.Color.IsSet() ? S.Color.GetValue() : Tint(S.Seed, Time), S.Seed, bCalm ? 0. : Time, SeenSwell); // Calm flashes: the colour is held
  const double Breath = bCalm ? 1. : Pulse(Time, S.Seed), Flick = bCalm ? 1. : Flicker(Time, S.Seed);
  const double Glow = LeaveGlow(S.Show) * Breath * Flick * FMath::Max(0.0, S.Boost), Grow = LeaveSize(S.Show);
  const S47SkyFlicker::FFlick FL = FK.bOn ? S47SkyFlicker::Eval(S47SkyFlicker::RoleOf(Color, S.Seed, bAircraft, S.Role), S.Seed, Time, Dist, S47SkyFlicker::ElevationDeg(EyeUE, AtUE), bCalm, FK) : S47SkyFlicker::FFlick();
  SourceK[I] = FL.Source;
  const double FlashK = FMath::Min(FL.Flare, 1.0);
  const FVector DrawUE = AtUE + S47SkyFlicker::WobbleOffset(FL.Wobble, Dist * 100, EyeUE, AtUE);
  if (bSee)
  {
   if (UNiagaraComponent* C = R.Core.Get())
   {
    if (!C->IsActive()) C->Activate(true);
    C->SetWorldLocation(DrawUE);
    C->SetVariableLinearColor(TEXT("User.OrbColor"), Color * FL.Tint);
    // UFO-SEEN-20261122: the size wanted is SeenScale times the old; User.Size stays under the system's culling cap and the rest goes
    // to the component's scale (its bounds grow with it, so the halo is not culled whole).
    const double SeenWant = T.CoreCm * S.Size * Grow * (.9 + .1 * Breath) * SeenK * (1. + .3 * FlashK); // (SKY-FLICKER: a flash swells the core)
    const double Used = FMath::Min(S47StrangeLocal::MaxSizeCm, SeenWant);
    if (SeenK > 1.) C->SetWorldScale3D(FVector(Used > 1. ? SeenWant / Used : 1.)); else if (!C->GetComponentScale().Equals(FVector::OneVector)) C->SetWorldScale3D(FVector::OneVector);
    C->SetVariableFloat(TEXT("User.Size"), float(Used));
    C->SetVariableFloat(TEXT("User.Brightness"), float(T.CoreGlow * Glow * (SeenK > 1. ? SeenSwell : 1.) * FL.Bright));
    C->SetVariableFloat(TEXT("User.Phase"), float(S.Seed * 1.7)); // the system's own breath held still: this one breathes for it
    if (R.bGlow)
    {
     // the glow's rays turn and swell on their own slow clock (held with Calm flashes); C++ still does the breath and the flicker
     C->SetVariableFloat(TEXT("User.Phase"), float(S.Seed * 1.7 + (bCalm ? 0.0 : FMath::Fmod(Time, 3600.0) * .35)));
     const double KRays = Type == ES47StrangeKind::Low ? 4 : Type == ES47StrangeKind::Orb ? 3 : Type == ES47StrangeKind::Craft ? 2 : 0;
     const double KMotes = Type == ES47StrangeKind::Low ? 10 : Type == ES47StrangeKind::Orb ? 6 : 0;
     // SKY-FLICKER: a flash throws out two more rays and a cold glint in the motes
     S47FxPass::Apply(C, S47FxPass::GlowExtra(FMath::Min(6.0, (T.Rays >= 0 ? T.Rays : KRays) + 2.0 * FlashK), (T.Motes >= 0 ? T.Motes : KMotes) * FMath::Clamp(Glow, 0.0, 1.0), FMath::Min(1.0, T.Glint + .5 * FlashK), bLowFx, bCalm));
    }
    if (bFlare)
    {
     // SKY-FLARE-FAR-20261126: a light that never strobes (the barn's, the missions' and the case lights') still shows the layer, faintly
     S47SkyFlicker::FFlick FLP = FL;
     if (!bCalm) FLP.Flare = FMath::Max(FLP.Flare, S47SkyFlicker::SteadyFlare(Dist));
     Flare->Put(I, DrawUE, Color, SeenWant, FLP, Dist, Time, bLowFx, bCalm);
    }
   }
   if (UNiagaraComponent* C = R.Haze.Get())
   {
    if (bLowFx) { if (C->IsActive()) C->DeactivateImmediate(); }
    else
    {
     if (!C->IsActive()) C->Activate(true);
     C->SetWorldLocation(DrawUE);
     C->SetVariableLinearColor(TEXT("User.OrbColor"), Color);
     const double HazeWant = T.CoreCm * S.Size * 3.2 * Grow * SeenK, HazeUsed = FMath::Min(S47StrangeLocal::MaxSizeCm, HazeWant);
     if (SeenK > 1.) C->SetWorldScale3D(FVector(HazeUsed > 1. ? HazeWant / HazeUsed : 1.)); else if (!C->GetComponentScale().Equals(FVector::OneVector)) C->SetWorldScale3D(FVector::OneVector);
     C->SetVariableFloat(TEXT("User.Size"), float(HazeUsed));
     C->SetVariableFloat(TEXT("User.Brightness"), float(T.HazeGlow * Glow * (FK.bOn ? (.6 + .4 * FL.Bright) * FL.Halo : 1.)));
    }
   }
  }
  if (R.Light.IsValid())
  {
   const FVector To = (AtUE - EyeUE).GetSafeNormal();
   if (LightWanted(Dist, FVector::DotProduct(To, ForwardUE.GetSafeNormal()), T.RadiusM, T.LightM)) { Want.Add(I); Dists[I] = Dist; }
  }
 }
 if (Flare && Flare->Ready()) Flare->End();
 // The nearest MaxLit of those that may matter, lit; the rest dark.
 Want.Sort([&](int32 A, int32 B) { return Dists[A] < Dists[B]; });
 TArray<bool> Lit; Lit.Init(false, Slots.Num());
 for (int32 K = 0; K < Want.Num() && K < MaxLit; ++K) Lit[Want[K]] = true;
 if ((ShadowPickIn -= FMath::Clamp(FApp::GetDeltaTime(), 0.0, .25)) <= 0 || Shadowed.Num() != Slots.Num())
 {
  ShadowPickIn = .5;
  TArray<double> ForShadow = Dists;
  for (int32 I = 0; I < ForShadow.Num(); ++I) if (!Lit[I]) ForShadow[I] = TNumericLimits<double>::Max();
  PickShadows(ForShadow, Budget, T.ShadowM, Shadowed);
 }
 for (int32 I = 0; I < Slots.Num(); ++I)
 {
  FRig& R = Slots[I]; UPointLightComponent* L = R.Light.Get(); if (!L) continue;
  if (!Lit[I])
  {
   if (R.bOn) { L->SetIntensity(0); L->SetVisibility(false); R.bOn = false; }
   if (R.bShadow) { L->SetCastShadows(false); R.bShadow = false; }
   continue;
  }
  const FSlot& S = In[I];
  const double Breath = bCalm ? 1. : Pulse(Time, S.Seed), Flick = bCalm ? 1. : Flicker(Time, S.Seed);
  const double Glow = LeaveGlow(S.Show) * Breath * Flick * FMath::Max(0.0, S.Boost);
  const double Drift = T.DriftM >= 0 ? T.DriftM : Type == ES47StrangeKind::Low ? 1.5 : .3;
  L->SetWorldLocation(S47Three::ToUE(S.At + Wander(Time, S.Seed, Drift)));
  double LightSwell = 1.;
  L->SetLightColor(SeenColour(S.Color.IsSet() ? S.Color.GetValue() : Tint(S.Seed, Time), S.Seed, bCalm ? 0. : Time, LightSwell));
  const double SeenLight = SeenK > 1. ? 1.5 : 1., SeenReach = SeenK > 1. ? 1.25 : 1.; // a bigger light lights more of what is round it
  L->SetIntensity(float(T.Candela * Glow * SeenLight * (SeenK > 1. ? LightSwell : 1.) * SourceK[I])); // (SKY-FLICKER: the strobe lights the ground; the air's twinkle does not)
  L->SetAttenuationRadius(float(T.RadiusM * 100 * SeenReach * (.6 + .4 * LeaveSize(S.Show))));
  const bool bShadow = Shadowed.IsValidIndex(I) && Shadowed[I];
  if (bShadow != R.bShadow) { L->SetCastShadows(bShadow); R.bShadow = bShadow; }
  if (!R.bOn) { L->SetVisibility(true); R.bOn = true; }
 }
}

void FS47StrangeLights::Hide()
{
 if (!S47StrangeLocal::CanTouch(Web.Get())) return;
 for (FRig& R : Slots)
 {
  if (UNiagaraComponent* C = R.Core.Get()) if (C->IsActive()) C->DeactivateImmediate();
  if (UNiagaraComponent* C = R.Haze.Get()) if (C->IsActive()) C->DeactivateImmediate();
  if (UPointLightComponent* L = R.Light.Get())
  {
   if (R.bOn) { L->SetIntensity(0); L->SetVisibility(false); }
   if (R.bShadow) L->SetCastShadows(false);
  }
  R.bOn = R.bShadow = false;
 }
 for (bool& B : Shadowed) B = false;
 if (Flare) Flare->Hide();
}

int32 FS47StrangeLights::LitLights() const { int32 N = 0; for (const FRig& R : Slots) N += R.bOn && R.Light.IsValid(); return N; }
int32 FS47StrangeLights::ShadowLights() const { int32 N = 0; for (const FRig& R : Slots) N += R.bOn && R.bShadow; return N; }
int32 FS47StrangeLights::ActiveFx() const { int32 N = 0; for (const FRig& R : Slots) { N += R.Core.IsValid() && R.Core->IsActive(); N += R.Haze.IsValid() && R.Haze->IsActive(); } return N; }
UPointLightComponent* FS47StrangeLights::Light(int32 I) const { return Slots.IsValidIndex(I) ? Slots[I].Light.Get() : nullptr; }
UNiagaraComponent* FS47StrangeLights::Fx(int32 I) const { return Slots.IsValidIndex(I) ? Slots[I].Core.Get() : nullptr; }

// ---------- the sound ----------

double FS47StrangeSound::DroneLevel(ES47StrangeKind InKind, double Dist, double Show)
{
 const S47StrangeLook::FTune& T = S47StrangeLook::Tune(InKind);
 if (T.DroneReachM <= 0 || !FMath::IsFinite(Dist)) return 0;
 const double S = FMath::IsFinite(Show) ? FMath::Clamp(Show, 0.0, 1.0) : 0;
 // full within a sixth of its reach, nothing at it; slow in between, so it is hard to say when it began
 return T.DroneGain * S * (1 - S47StrangeLocal::Smooth(T.DroneReachM / 6, T.DroneReachM, Dist));
}
double FS47StrangeSound::NearScale(ES47StrangeKind InKind)
{
 const double R = S47StrangeLook::Tune(InKind).NearReachM;
 return R > 0 ? FS47OrbBuzz::Reach / R : 0;
}
double FS47StrangeSound::NearHeard(ES47StrangeKind InKind, double Dist)
{
 const double K = NearScale(InKind);
 return K > 0 && FMath::IsFinite(Dist) ? FS47OrbBuzz::HeardHum(Dist * K) : 0;
}

FS47StrangeSound::~FS47StrangeSound() { Stop(.05); }

bool FS47StrangeSound::BuildDrone(US47Audio* A)
{
 if (bDroneBuilt) return true;
 if (!IsValid(A) || !A->Ctx.IsValid() || !A->SfxBus.IsValid()) return false;
 const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
 Owner = A; Rng.Initialize(0x5ca7 + int32(Kind) * 31 + ReactCount);
 FS47AudioContext::FBatch B(*Ctx);
 // The panner only places it: the level is DroneLevel's, so that it carries as far as the kind says.
 const TSharedRef<FS47PannerNode> P = Ctx->CreatePanner();
 P->PanningModel = TEXT("equalpower"); P->SetDistanceModel(TEXT("inverse")); P->RefDistance = 1; P->RolloffFactor = 0; P->MaxDistance = 100000;
 P->Connect(A->SfxBus); DronePan = P;
 DroneGain = Ctx->CreateGain(); DroneGain->Gain.SetValue(0);
 const TSharedRef<FS47BiquadFilterNode> Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(150);
 DroneGain->Connect(Lp); Lp->Connect(P);
 // the workshop's electrical hum an octave down, when the bank is there
 // NOYT-HUM-20261127 (s47.audio.NoYtHum 1): the CC0 orbhum0 (Freesound 534846) in place of the bank's YouTube-made electrical_hum; none of it: the made tones below
 if (const TSharedPtr<FS47AudioBuffer> Buf = FS47Ambience::NoYtHum() ? FS47Ambience::NightClipAt(TEXT("orbhum"), 0) : A->SoundSource(TEXT("electrical_hum")))
 {
  const TSharedRef<FS47BufferSourceNode> S = Ctx->CreateBufferSource();
  S->Buffer = Buf; S->bLoop = true; S->PlaybackRate.SetValue(.5);
  S->Connect(DroneGain); S->Start(Ctx->CurrentTime(), Rng.FRandRange(0.f, 4.f));
  DroneSrc = S;
 }
 else
 {
  // without it: the mains an octave and a half under the cabinets', two a little apart so they beat slowly
  struct FPart { double F, G; const TCHAR* Type; };
  for (const FPart& Pt : { FPart{ 40.0, 1, TEXT("sine") }, FPart{ 40.7, .8, TEXT("sine") }, FPart{ 80.3, .3, TEXT("sine") }, FPart{ 121, .08, TEXT("triangle") } })
  {
   auto O = Ctx->CreateOscillator(); O->SetType(Pt.Type); O->Frequency.SetValue(Pt.F);
   auto G = Ctx->CreateGain(); G->Gain.SetValue(Pt.G); O->Connect(G); G->Connect(DroneGain); O->Start();
   Tones.Add(O);
  }
 }
 bDroneBuilt = true;
 return true;
}

void FS47StrangeSound::React(US47Main* M, const FVector& At, const FVector& Ear)
{
 US47Audio* A = M ? M->Audio.Get() : nullptr;
 if (!IsValid(A) || !A->Ctx.IsValid() || !A->SfxBus.IsValid()) return;
 ++ReactCount;
 const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
 {
  FS47AudioContext::FBatch B(*Ctx);
  const double T = Ctx->CurrentTime();
  // what is wired nearby takes it up: the mains swells, wavers and spits, eight seconds, then settles
  const TSharedRef<FS47PannerNode> P = Ctx->CreatePanner();
  P->PanningModel = TEXT("equalpower"); P->SetDistanceModel(TEXT("inverse")); P->RefDistance = 6; P->RolloffFactor = 1; P->MaxDistance = 400;
  P->SetPosition(At.X, At.Y, At.Z); P->Connect(A->SfxBus);
  const TSharedRef<FS47GainNode> Env = Ctx->CreateGain(); Env->Gain.SetValueAtTime(0, T);
  Env->Gain.LinearRampToValueAtTime(.075, T + 1.6); Env->Gain.SetValueAtTime(.075, T + 5.5); Env->Gain.LinearRampToValueAtTime(0, T + 8.5);
  const TSharedRef<FS47BiquadFilterNode> Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(1300);
  Env->Connect(Lp); Lp->Connect(P);
  struct FPart { double F, G; const TCHAR* Type; };
  for (const FPart& Pt : { FPart{ 60, 1, TEXT("sine") }, FPart{ 120, .6, TEXT("sine") }, FPart{ 180, .22, TEXT("square") } })
  {
   auto O = Ctx->CreateOscillator(); O->SetType(Pt.Type); O->Frequency.SetValueAtTime(Pt.F * .985, T); O->Frequency.LinearRampToValueAtTime(Pt.F * 1.01, T + 3); O->Frequency.LinearRampToValueAtTime(Pt.F, T + 8);
   auto G = Ctx->CreateGain(); G->Gain.SetValue(Pt.G); O->Connect(G); G->Connect(Env); O->Start(T); O->Stop(T + 9);
  }
  // the spitting: the shared noise through a high-pass, opened in short pops
  const TSharedRef<FS47GainNode> Gate = Ctx->CreateGain(); Gate->Gain.SetValueAtTime(0, T);
  const TSharedRef<FS47BiquadFilterNode> Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(2200);
  const TSharedRef<FS47BufferSourceNode> N = A->NoiseSrc(false, true);
  N->Connect(Gate); Gate->Connect(Hp); Hp->Connect(P); N->Start(T); N->Stop(T + 9);
  for (int32 I = 0, Pops = 10 + Rng.RandRange(0, 8); I < Pops; ++I)
  {
   const double At0 = T + .8 + Rng.FRandRange(0.f, 6.5f), Len = Rng.FRandRange(.003f, .02f);
   Gate->Gain.SetValueAtTime(Rng.FRandRange(.15f, .5f), At0); Gate->Gain.SetValueAtTime(0, At0 + Len);
  }
  const TSharedPtr<FS47PannerNode> Keep = P;
  Ctx->SetTimeout(10, [Keep] { if (Keep) Keep->Disconnect(); });
 }
 // the dogs on the place, a long way off the other side, a few barks and then they stop
 if (A->Night.IsValid())
 {
  const FVector Away = FVector(Ear.X - At.X, 0, Ear.Z - At.Z).GetSafeNormal();
  const FVector Side = Away.IsNearlyZero() ? FVector(1, 0, 0) : Away;
  BarkFrom = Ear + Side.RotateAngleAxis(Rng.FRandRange(-50.f, 50.f), FVector::UpVector) * Rng.FRandRange(220.f, 380.f) + FVector(0, 2, 0);
  BarksLeft = 3 + Rng.RandRange(0, 3); BarkIn = Rng.FRandRange(1.5f, 3.f);
 }
 UE_LOG(LogS47StrangeLight, Display, TEXT("S47: strange lights (%s) near: the wiring at %.0f %.0f %.0f answers, %d barks far off"), S47StrangeLook::Name(Kind), At.X, At.Y, At.Z, BarksLeft);
}

void FS47StrangeSound::StepBarks(US47Main* M, const FVector& Ear, double Dt)
{
 if (BarksLeft <= 0) return;
 US47Audio* A = M ? M->Audio.Get() : nullptr;
 if (!IsValid(A) || !A->Night.IsValid()) { BarksLeft = 0; return; }
 if ((BarkIn -= FMath::Max(0.0, Dt)) > 0) return;
 A->Far(Rng.FRand() < .5f ? TEXT("dog0") : TEXT("dog1"), BarkFrom + FVector(Rng.FRandRange(-15.f, 15.f), 0, Rng.FRandRange(-15.f, 15.f)), .26f, Rng.FRandRange(.9f, 1.08f));
 BarkIn = Rng.FRandRange(.35f, .9f);
 // and then all at once nothing: the crickets go too (the ambience's hush, as the dogs' own event)
 if (--BarksLeft == 0) A->Night->Hush(20, .04, .2, 4.);
 (void)Ear;
}

void FS47StrangeSound::Frame(US47Main* M, bool bOn, const TArray<FVector>& Lights, const TArray<double>& Shows, const FVector& Ear, double Dt, TOptional<FVector> ReactAt, double Ground)
{
 US47Audio* A = M ? M->Audio.Get() : nullptr;
 const S47StrangeLook::FTune& T = S47StrangeLook::Tune(Kind);
 // the nearest two lit
 int32 Best[2] = { -1, -1 }; double BestD[2] = { TNumericLimits<double>::Max(), TNumericLimits<double>::Max() };
 double MaxShow = 0;
 if (bOn) for (int32 I = 0; I < Lights.Num(); ++I)
 {
  const double S = Shows.IsValidIndex(I) ? Shows[I] : 0;
  if (!(S > 0) || Lights[I].ContainsNaN()) continue;
  MaxShow = FMath::Max(MaxShow, S);
  const double D = FVector::Distance(Lights[I], Ear);
  if (D < BestD[0]) { Best[1] = Best[0]; BestD[1] = BestD[0]; Best[0] = I; BestD[0] = D; }
  else if (D < BestD[1]) { Best[1] = I; BestD[1] = D; }
 }
 const bool bAny = Best[0] >= 0;
 // the near layer: FS47OrbBuzz with the light brought nearer along its own line, so its 26 m becomes this kind's reach
 const double K = NearScale(Kind);
 for (int32 V = 0; V < 2; ++V)
 {
  if (!bNear || K <= 0) { Near[V].Frame(nullptr, false, FVector::ZeroVector, FVector::ZeroVector, 0, Dt); continue; }
  // keep the voice on its light unless another is a fifth nearer
  int32 Want = Best[V];
  if (NearIdx[V] >= 0 && Lights.IsValidIndex(NearIdx[V]) && Shows.IsValidIndex(NearIdx[V]) && Shows[NearIdx[V]] > 0 && NearIdx[V] != Best[1 - V])
  {
   const double Held = FVector::Distance(Lights[NearIdx[V]], Ear);
   if (Want < 0 || Held * .8 < BestD[V]) Want = NearIdx[V];
  }
  NearIdx[V] = Want;
  if (Want < 0) { Near[V].Frame(A, false, FVector::ZeroVector, FVector::ZeroVector, 0, Dt); continue; }
  const FVector Placed = Ear + (Lights[Want] - Ear) * K;
  Near[V].Frame(A, true, Placed, Ear, Shows[Want] * (V == 0 ? 1. : .7), Dt);
 }
 // the drone
 Drone = bAny && bDrone ? DroneLevel(Kind, BestD[0], MaxShow) : 0;
 if (Drone > 0)
 {
  OffFor = 0;
  if (BuildDrone(A))
  {
   US47Audio* Au = Owner.Get();
   if (Au && Au->Ctx.IsValid())
   {
    FS47AudioContext::FBatch B(*Au->Ctx);
    const double Now = Au->Ctx->CurrentTime();
    const FVector& L = Lights[Best[0]];
    DronePan->PositionX.SetTargetAtTime(L.X, Now, .2); DronePan->PositionY.SetTargetAtTime(L.Y, Now, .2); DronePan->PositionZ.SetTargetAtTime(L.Z, Now, .2);
    // a slow swell, as pressure more than as sound
    DroneGain->Gain.SetTargetAtTime(Drone * (.8 + .2 * FMath::Sin(Now * .37)), Now, .8);
   }
  }
 }
 else if (bDroneBuilt)
 {
  if ((OffFor += FMath::Max(0.0, Dt)) > 6) { Stop(.6); }
  else if (US47Audio* Au = Owner.Get()) if (Au->Ctx.IsValid()) { FS47AudioContext::FBatch B(*Au->Ctx); DroneGain->Gain.SetTargetAtTime(0, Au->Ctx->CurrentTime(), .8); }
 }
 // the world, once
 if (bAny && T.ReactM > 0 && !bReacted && BestD[0] < T.ReactM && MaxShow > .5)
 {
  bReacted = true;
  const FVector Under = ReactAt.IsSet() ? ReactAt.GetValue() : Lights[Best[0]] - FVector(0, FMath::Max(0.0, Ground), 0);
  React(M, Under, Ear);
  if (M && M->Freeform && M->Freeform->Aftermath) M->Freeform->Aftermath->NoseLight(); // N-73 (s47.body.Nosebleed): the lights are within reach
 }
 StepBarks(M, Ear, Dt);
 if (!bOn) { FarFor += FMath::Max(0.0, Dt); if (FarFor > 60) { bReacted = false; FarFor = 0; } }
 else FarFor = 0;
}

void FS47StrangeSound::Stop(double Fade)
{
 for (FS47OrbBuzz& B : Near) B.Stop(Fade);
 NearIdx[0] = NearIdx[1] = -1;
 Drone = 0; OffFor = 0;
 if (!bDroneBuilt) return;
 bDroneBuilt = false;
 US47Audio* A = Owner.Get();
 if (!A || !A->Ctx.IsValid()) { DroneGain.Reset(); DronePan.Reset(); Tones.Empty(); DroneSrc.Reset(); return; }
 FS47AudioContext::FBatch B(*A->Ctx);
 const double T = A->Ctx->CurrentTime();
 DroneGain->Gain.SetTargetAtTime(0, T, Fade * .4);
 for (const TSharedPtr<FS47OscillatorNode>& O : Tones) O->Stop(T + Fade + .5);
 if (DroneSrc) DroneSrc->Stop(T + Fade + .5);
 const TSharedPtr<FS47PannerNode> P = DronePan;
 A->Ctx->SetTimeout(Fade + .8, [P] { if (P) P->Disconnect(); });
 DroneGain.Reset(); DronePan.Reset(); Tones.Empty(); DroneSrc.Reset();
}

// ---------- the preview ----------

bool S47StrangeLight::PreviewWanted() { return FParse::Param(FCommandLine::Get(), TEXT("S47StrangeLightPreview")); }

void S47StrangeLight::PreviewTick(US47Main* M, double Dt)
{
 struct FPreview { TWeakObjectPtr<AS47Web> W; TUniquePtr<FS47StrangeLights> Rig; FS47StrangeSound Sound{ ES47StrangeKind::Low }; double T = 0; double FormIn = 2; bool bLogged = false; };
 static FPreview& P = *new FPreview(); // never destroyed: nothing of it may run after the engine has gone
 if (!M || !M->Web || !M->Player || M->Mode != US47Main::EMode::Play || !M->Web->IsLoaded()) return;
 if (P.W != M->Web) { P.Rig.Reset(); P.W = M->Web; P.T = 0; P.FormIn = 2; P.bLogged = false; }
 if (!P.Rig) { P.Rig = MakeUnique<FS47StrangeLights>(); P.Rig->Build(M->Web, 7, ES47StrangeKind::Low, TEXT("StrangePreview")); }
 P.T += FMath::Max(0.0, Dt);
 const bool bHere = M->Web->Area() == TEXT("saro");
 // Over the Sierra Motor Court: the lights site Tom met (d74, «armed in saro at -28.8 -2.1 661.2»), 18 to 30 m up.
 const FVector Middle(-28.8, -2.1, 661.2);
 TArray<FS47StrangeLights::FSlot> Slots; TArray<FVector> Ats; TArray<double> Shows;
 for (int32 I = 0; I < 7; ++I)
 {
  FS47StrangeLights::FSlot S; S.Seed = 4700 + I * 13;
  const double Ph = P.T * .05 + I * 1.7;
  S.At = Middle + FVector((I - 3) * 9. + FMath::Sin(Ph) * 4, 18 + (I % 3) * 5. + FMath::Sin(P.T * .13 + I) * 2, FMath::Cos(Ph * .7) * 8 + (I % 2 ? 6 : -6));
  S.Show = bHere ? FMath::Clamp(P.T / 4, 0.0, 1.0) : 0; S.Size = I == 3 ? 1.2 : .8;
  Slots.Add(S); Ats.Add(S.At); Shows.Add(S.Show);
 }
 const bool bLow = M->Flow && M->Flow->Graphics.Effects == 0, bCalm = M->Flow && M->Flow->bCalmFlash;
 if (P.Rig->Ready()) P.Rig->Frame(Slots, M->Player->EyeUE(), M->Player->ForwardUE(), P.T, bLow, bCalm);
 P.Sound.Frame(M, bHere, Ats, Shows, S47Three::ToThree(M->Player->EyeUE()), Dt);
 // and a V overhead, held at the middle of its pass for the picture
 if (M->SkyVisitors && (P.FormIn -= FMath::Max(0.0, Dt)) <= 0 && !M->SkyVisitors->FormationData().bActive)
 {
  P.FormIn = 5;
  if (M->SkyVisitors->DevFormation(ES47SkyForm::V, 0, 2600., 700.)) M->SkyVisitors->TestFormationAge(M->SkyVisitors->FormationData().Seconds() * .35);
 }
 if (!P.bLogged && P.T > 6)
 {
  P.bLogged = true;
  UE_LOG(LogS47StrangeLight, Display, TEXT("S47: strange light preview: %d glows, %d lights, %d with shadow, drone %.3f, formation %s"), P.Rig->ActiveFx(), P.Rig->LitLights(), P.Rig->ShadowLights(), P.Sound.LastDrone(), M->SkyVisitors && M->SkyVisitors->FormationData().bActive ? TEXT("up") : TEXT("none"));
 }
}

// ---------- self test ----------

bool S47StrangeLight::SelfTest(TArray<FString>& Lines)
{
 using namespace S47StrangeLook;
 bool bOk = true;
 auto Check = [&](bool b, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s strange light: %s"), b ? TEXT("ok  ") : TEXT("FAIL"), What)); bOk &= b; };
 // colour: never disco
 bool bCalmColour = true, bVaries = false;
 FLinearColor First = Tint(0, 0);
 for (int32 Seed = 0; Seed < 40; ++Seed) for (double T = 0; T < 120; T += 7.3)
 {
  const FLinearColor C = Tint(Seed, T);
  const float Hi = FMath::Max3(C.R, C.G, C.B), Lo = FMath::Min3(C.R, C.G, C.B);
  bCalmColour &= Lo > 0 && Hi / Lo <= 1.6f && C.G >= FMath::Min(C.R, C.B) - .01f; // no green cast, no magenta
  bVaries |= !C.Equals(First, .05f);
 }
 Check(bCalmColour, TEXT("every light's colour is about warm white, pale amber or cold blue: the strongest channel at most 1.6 of the weakest"));
 Check(bVaries, TEXT("lights differ in colour, by seed and slowly in time"));
 // breath and flicker
 double Lo = 9, Hi = 0, Dips = 0, Samples = 0;
 for (double T = 0; T < 600; T += .01) { const double V = Pulse(T, 7); Lo = FMath::Min(Lo, V); Hi = FMath::Max(Hi, V); Dips += Flicker(T, 7) < .99; ++Samples; }
 Check(Lo >= .78 && Hi <= 1.12 && Hi - Lo > .15, TEXT("a slow breath of a few tenths, bounded"));
 Check(Dips > 0 && Dips / Samples < .012, TEXT("a flicker now and then, under one percent of the time"));
 double Deepest = 1; for (double T = 0; T < 600; T += .005) Deepest = FMath::Min(Deepest, Flicker(T, 3));
 Check(Deepest >= .2 && Deepest < .6, TEXT("a flicker dips, it never goes out"));
 // leaving
 Check(LeaveSize(1) == 1 && LeaveGlow(1) == 1 && LeaveSize(0) == 0 && LeaveGlow(0) == 0 && LeaveSize(.25) > LeaveGlow(.25) * 4 && LeaveSize(.5) < 1, TEXT("going, it shrinks and dims: the glow falls faster than the size"));
 // light culling and shadows
 const FTune& L = Tune(ES47StrangeKind::Low);
 Check(LightWanted(300, .9, L.RadiusM, L.LightM) && !LightWanted(300, -.8, L.RadiusM, L.LightM) && LightWanted(50, -.8, L.RadiusM, L.LightM) && !LightWanted(L.LightM + 1, 1, L.RadiusM, L.LightM), TEXT("the point light is off out of range, and behind the eye unless its pool reaches round it"));
 TArray<double> D = { 400, 120, 900, 130, 2000 }; TArray<bool> S;
 PickShadows(D, 2, L.ShadowM, S);
 Check(S.Num() == 5 && S[1] && S[3] && !S[0] && !S[2] && !S[4], TEXT("shadows go to the nearest two within range"));
 D[3] = 115; PickShadows(D, 2, L.ShadowM, S); D[0] = 110; PickShadows(D, 2, L.ShadowM, S);
 Check(S[1] && S[3] && !S[0], TEXT("a light keeps its shadow unless another is a fifth nearer (no swapping)"));
 D[0] = 50; PickShadows(D, 2, L.ShadowM, S);
 Check(S[0] && (S[1] != S[3]), TEXT("a much nearer light takes a shadow"));
 Check(L.Candela > 0 && L.RadiusM >= 40 && L.RadiusM <= 120 && L.ShadowBudget <= 2 && L.MaxLights <= 8, TEXT("low lights light the ground under them with a bounded radius, at most two shadows"));
 // UFO-SEEN-20261122: the twinkle is slow, bounded, and with Seen off the old colour (the star sky is not touched by this change: no sky file is edited)
 {
  double MaxRate = 0; bool bSlow = true, bBounded = true, bSwings = false;
  for (int32 Seed = 0; Seed < 200; ++Seed) MaxRate = FMath::Max(MaxRate, SeenRate(Seed));
  IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.ufo.Seen"));
  const int32 Keep = Var ? Var->GetInt() : 1;
  if (Var) Var->Set(1, ECVF_SetByConsole); // Console is the highest priority, so a value typed in the console cannot make this Set a no-op
  for (int32 Seed = 0; Seed < 20; ++Seed)
  {
   int32 Peaks = 0; double Prev2 = 0, Prev1 = 0, TwLo = 9, TwHi = 0;
   for (double T = 0; T < 20; T += .01)
   {
    double Sw = 1; const FLinearColor C = SeenColour(Tint(Seed, T), Seed, T, Sw);
    if (Prev1 > Prev2 && Prev1 > Sw) ++Peaks;
    Prev2 = Prev1; Prev1 = Sw; TwLo = FMath::Min(TwLo, Sw); TwHi = FMath::Max(TwHi, Sw);
    bBounded &= Sw >= .84 && Sw <= 1.16 && C.R >= 0 && C.G >= 0 && C.B >= 0 && C.R <= 1.01f && C.G <= 1.01f && C.B <= 1.01f;
   }
   bSlow &= Peaks <= 2 * 20 / 2 + 1 && Peaks >= 3; // at most two swells a second (the strobe rule), and it does swell
   bSwings |= TwHi - TwLo > .2;
  }
  Check(MaxRate <= .6 + 1e-9 && MaxRate < 2. && bSlow && bBounded && bSwings, TEXT("UFO-SEEN: the colour twinkle swells at most .6 times a second (the strobe rule is 2), stays in range and moves"));
  const double K1 = SeenScale();
  if (Var) Var->Set(0, ECVF_SetByConsole);
  double SwOff = 0; const FLinearColor Base = Tint(3, 10.);
  const FLinearColor Off = SeenColour(Base, 3, 10., SwOff);
  const double K0 = SeenScale();
  Check(K1 >= 1.5 && K1 <= 5. && K0 == 1. && Off.Equals(Base, 1e-6f) && SwOff == 1., *FString::Printf(TEXT("UFO-SEEN: on by default 1.5 to 5 times bigger; s47.ufo.Seen 0 gives the old size and the old colour (found %s, on %.2f, off %.2f, colour kept %d, swell off %.2f)"),Var?TEXT("yes"):TEXT("no"),K1,K0,Off.Equals(Base,1e-6f)?1:0,SwOff));
  if (Var) Var->Set(Keep, ECVF_SetByConsole);
 }
 // sound
 bool bDown = true; double Prev = 1e9;
 for (double Dd = 20; Dd < 1200; Dd += 20) { const double V = FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, Dd); bDown &= V <= Prev + 1e-12; Prev = V; }
 Check(bDown, TEXT("the drone falls off with distance"));
 Check(FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, 400) > 0 && FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, L.DroneReachM) == 0 && FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, 40) <= .08, TEXT("the low drone is the one thing heard past 200 m, faint, and gone at its reach"));
 Check(FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, 40, 0) == 0 && FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, 40, .5) < FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, 40), TEXT("a dimmed light drones less, an unlit one not at all"));
 bool bQuietFar = true;
 for (int32 Kd = 0; Kd < int32(ES47StrangeKind::Num); ++Kd) bQuietFar &= FS47StrangeSound::NearHeard(ES47StrangeKind(Kd), 200) == 0;
 Check(bQuietFar, TEXT("no hum or crackle from any kind at 200 m"));
 Check(FS47StrangeSound::NearHeard(ES47StrangeKind::Low, 60) > FS47StrangeSound::NearHeard(ES47StrangeKind::Low, 120) && FS47StrangeSound::NearHeard(ES47StrangeKind::Low, 120) > 0, TEXT("big low lights spit and hum from further than an orb, louder nearer"));
 Check(FMath::IsNearlyEqual(FS47StrangeSound::NearHeard(ES47StrangeKind::Orb, 8), FS47OrbBuzz::HeardHum(8)), TEXT("the orbs' near sound is FS47OrbBuzz's own"));
 // bare objects
 FS47StrangeLights Bare;
 Check(!Bare.Build(nullptr, 4, ES47StrangeKind::Low, TEXT("Bare")) && !Bare.Ready() && Bare.LitLights() == 0, TEXT("without a world nothing is built"));
 FS47StrangeSound Mute;
 Mute.Frame(nullptr, true, { FVector(0, 20, 0) }, { 1. }, FVector::ZeroVector, .016);
 Check(!Mute.DronePlaying() && Mute.LastDrone() > 0 && Mute.Reactions() == 0, TEXT("without audio the levels are worked out but nothing is built or played"));
 Mute.Frame(nullptr, false, {}, {}, FVector::ZeroVector, .016);
 Check(Mute.LastDrone() == 0, TEXT("switched off, the drone level is nothing"));
 Lines.Add(FString::Printf(TEXT("     strange light drone (low): %.3f/%.3f/%.3f/%.3f at 40/200/500/900 m; near hum %.3f/%.3f at 60/150 m"),
  FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, 40), FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, 200), FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, 500), FS47StrangeSound::DroneLevel(ES47StrangeKind::Low, 900),
  FS47StrangeSound::NearHeard(ES47StrangeKind::Low, 60), FS47StrangeSound::NearHeard(ES47StrangeKind::Low, 150)));
 return bOk;
}
