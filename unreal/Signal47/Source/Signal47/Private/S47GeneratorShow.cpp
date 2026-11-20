// GENERATOR-20261120 (FIX10-2, Tom: the standby generator gets a real part in a power cut, and a bit theatrical so players notice):
// the start, the smoke, the lights coming back and the pilots of SARO's standby diesel (S47FreeformWorld.h has the rules). The set's
// state (running, its tank, the fuel cans) is the old one and saved as before; nothing here is saved.
#include "S47FreeformWorld.h"
#include "S47FabFactory.h"
#include "S47Freeform.h"
#include "S47FxPass.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Web.h"
#include "S47Three.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "NiagaraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "HAL/IConsoleManager.h"

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47GeneratorShowLocal
{
 TAutoConsoleVariable<int32> CvGenShow(TEXT("s47.gen.Show"), 1,
  TEXT("GENERATOR-20261120: the standby generator's start as a show: it cranks, fires once and dies, cranks again and catches with a black puff off its stack; it hazes while it runs; the station's lights flicker back as it takes the load and the disconnect clunks; pilots on its control box and on the disconnect panel. 0: the old start exactly."));
 // Grounds.ts: the old housing's stack (a 0.7 m pipe at x gx - 0.2, its middle at G + 1.8, z gz - 0.9): its top, where the old housing stands.
 const FVector OldStack(4.1, 1.55, 7.5);
 const FLinearColor PilotRed(1.f, .16f, .1f), PilotAmber(1.f, .55f, .16f), PilotGreen(.42f, 1.f, .52f);
 // the flicker after the catch: (until, level) steps, then a ramp to full from the last step's end to GenFlickerFor
 struct FStep { double Until; float Level; };
 const FStep Flicker[] = { { .08, .9f }, { .2, .08f }, { .3, .75f }, { .5, .04f }, { .62, 1.f }, { .7, .3f }, { .95, .85f }, { 1.05, .4f } };
 constexpr float CrankDark = .05f;
}

bool FS47FreeformWorld::GenShowOn() { return S47GeneratorShowLocal::CvGenShow.GetValueOnGameThread() != 0; }

float FS47FreeformWorld::GenFlickerLevel(double T)
{
 using namespace S47GeneratorShowLocal;
 if (!FMath::IsFinite(T)) return 1.f;
 if (T < 0) return CrankDark; // still cranking: only the emergency lamps' dark
 for (const FStep& St : Flicker) if (T < St.Until) return St.Level;
 const double From = Flicker[UE_ARRAY_COUNT(Flicker) - 1].Until;
 if (T >= GenFlickerFor) return 1.f;
 return float(FMath::Lerp(.8, 1., (T - From) / (GenFlickerFor - From)));
}

int32 FS47FreeformWorld::GenPilotFor(bool bRunning, bool bCranking, bool bMainsOut)
{
 if (bCranking) return 2;
 if (bRunning) return bMainsOut ? 3 : 2;
 return bMainsOut ? 1 : 0;
}

void FS47FreeformWorld::MakeGenPilots(int32 Parent, const FVector& At)
{
 // Small lamps of their own, out of Parts: Apply shows every part, and the disconnect's waits for the FAB panel.
 GenPilot = Box(TEXT("FreeformGeneratorPilot"), At, FVector(.012, .04, .04), 0x1a1a1a, Parent);
 GenDisconnectPilot = Box(TEXT("FreeformGeneratorDisconnectPilot"), At, FVector(.012, .045, .045), 0x1a1a1a, Parent);
 for (FS47Obj* O : { &GenPilot, &GenDisconnectPilot })
 {
  if (!*O) continue;
  const FS47Obj Mine = *O;
  Parts.RemoveAll([&Mine](const FS47Obj& Part) { return Part == Mine; });
  if (const FS47WebNode* N = O->W->Node(O->I)) if (auto* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  O->SetVisible(false);
 }
 GenPilotShown = GenDisconnectShown = -1;
}

void FS47FreeformWorld::GenPuff(double K, double After)
{
 if (!GenShowOn()) return;
 if (After <= 0) GenPuffK = FMath::Max(GenPuffK, K);
 else GenPuffs.Add(FVector2D(After, K));
}

void FS47FreeformWorld::GenShowStart()
{
 // the first crank fires once and dies (a small puff), the second catches (the big one), and the disconnect takes the load after it
 GenCrankLeft = GenCatchAt;
 GenPuff(.4, GenCoughDur / GenCoughRate);
 GenPuff(1., GenCatchAt);
 GenClunkIn = GenCatchAt + .45;
 UE_LOG(LogTemp, Display, TEXT("S47: generator start: cranks, coughs, catches at %.2f s"), GenCatchAt);
}

void FS47FreeformWorld::GenFlickerBegin()
{
 if (!GenShowOn() || !bActive || !M || !M->Web || !M->Freeform || M->Web->Area() != TEXT("saro") || !GeneratorRunning()) return;
 if (!M->Freeform->PowerFault() && !M->Freeform->SkyMainsOut()) return; // the mains brought it back: no generator in it
 GenFlickerEnd();
 GenFlickerTubes.Reset();
 for (int32 K = 0; K < M->Web->TubeCount(); ++K) if (M->Web->TubeLit(K)) GenFlickerTubes.Add(K);
 GenFlicker = -FMath::Max(0., GenCrankLeft); // dark through what is left of the cranking, then the flicker from the catch
 const float L = GenFlickerLevel(GenFlicker);
 M->Web->SetLightsScale(L, L);
 for (const int32 K : GenFlickerTubes) M->Web->SetTube(K, L > .5f);
 UE_LOG(LogTemp, Display, TEXT("S47: generator takes the load: the lights flicker back (%d tubes, %.2f s to the catch)"), GenFlickerTubes.Num(), -GenFlicker);
}

void FS47FreeformWorld::GenFlickerEnd()
{
 if (GenFlicker <= -100) return;
 GenFlicker = -1000;
 if (M && IsValid(M->Web))
 {
  M->Web->SetLightsScale(1.f, 1.f);
  for (const int32 K : GenFlickerTubes) M->Web->SetTube(K, true);
 }
 GenFlickerTubes.Reset();
}

void FS47FreeformWorld::StepGeneratorShow(double Dt)
{
 using namespace S47GeneratorShowLocal;
 if (!M || !IsValid(M->Web) || !M->Freeform) return;
 const bool bShow = GenShowOn() && bActive;
 const bool bHere = M->Web->Area() == TEXT("saro");
 const bool bMainsOut = M->Freeform->PowerFault() || M->Freeform->SkyMainsOut();
 const double D = FMath::Clamp(Dt, 0., .25);
 GenCrankLeft = FMath::Max(0., GenCrankLeft - D);
 for (int32 I = GenPuffs.Num() - 1; I >= 0; --I)
 {
  GenPuffs[I].X -= D;
  if (GenPuffs[I].X <= 0) { if (GeneratorRunning()) GenPuffK = FMath::Max(GenPuffK, GenPuffs[I].Y); GenPuffs.RemoveAt(I); }
 }
 GenPuffK = FMath::Max(0., GenPuffK - D / 2.4);
 // the disconnect clunks over as the set takes the load (on the FAB panel if it stands, else at the control box)
 FVector Exhaust = FVector::ZeroVector, PanelLamp = FVector::ZeroVector; bool bPanel = false;
 const bool bFab = S47FabFactory::GeneratorPoints(M, Exhaust, PanelLamp, bPanel);
 if (!bFab) Exhaust = OldStack;
 if (GenClunkIn >= 0 && (GenClunkIn -= D) < 0)
 {
  GenClunkIn = -1;
  if (bShow && bHere && GeneratorRunning() && M->Audio)
  {
   FS47Sound O; O.At = bPanel ? PanelLamp : GeneratorPoint(); O.Gain = .75f; O.Rate = .82f;
   M->Audio->Sfx(TEXT("rack_switch"), O);
  }
 }
 // the stack: a black puff, the haze while it runs, nothing standing
 const bool bSmoke = bShow && bHere;
 if (bSmoke && !GenSmoke.IsValid())
  if (USceneComponent* Root = M->Web->GetRootComponent())
   if (UNiagaraComponent* C = S47FxPass::Make(M->Web.Get(), Root, S47FxPass::Smoke, TEXT("FreeformGeneratorSmoke"))) GenSmoke = C;
 if (UNiagaraComponent* C = GenSmoke.Get())
 {
  const S47FxPass::FSmoke Sm = bSmoke ? S47FxPass::Diesel(GenPuffK, GeneratorRunning() && GenCrankLeft <= 0, S47FxPass::Tier(M)) : S47FxPass::FSmoke{ .Rate = 0 };
  if (Sm.Rate > 0)
  {
   C->SetWorldLocation(S47Three::ToUE(Exhaust));
   if (!C->IsActive()) C->Activate(true);
   S47FxPass::Apply(C, S47FxPass::SmokeFrame(Sm));
  }
  else if (C->IsActive()) { S47FxPass::Apply(C, S47FxPass::SmokeFrame(Sm)); C->Deactivate(); } // what is in the air drifts off
 }
 // the lights coming back
 if (GenFlicker > -100)
 {
  const FS47SaroPower* P = IsValid(M->SaroNight) ? M->SaroNight->Power.Get() : nullptr;
  if (P && P->Out()) { GenFlicker = -1000; GenFlickerTubes.Reset(); } // SARO's own power has them now (a dark, a cut): left to it
  else if (!bShow || !bHere || !M->Freeform->HasPowerForReactiveLight()) GenFlickerEnd();
  else
  {
   GenFlicker += D;
   if (GenFlicker >= GenFlickerFor) GenFlickerEnd();
   else
   {
    const float L = GenFlickerLevel(GenFlicker);
    M->Web->SetLightsScale(L, L);
    for (const int32 K : GenFlickerTubes) M->Web->SetTube(K, L > .5f);
   }
  }
 }
 // the pilots: blinking amber while it cranks
 GenBlink += D;
 const int32 Want = bShow ? GenPilotFor(GeneratorRunning(), GenCrankLeft > 0, bMainsOut) : -2;
 const int32 Key = Want == 2 && GenCrankLeft > 0 ? (FMath::Fmod(GenBlink, .5) < .25 ? 2 : 4) : Want;
 auto Show = [&](FS47Obj& O, int32& Shown, bool bThere, int32 State)
 {
  if (!O) return;
  const int32 K = bThere ? State : -2;
  if (K == Shown) return;
  Shown = K;
  O.SetVisible(K != -2);
  const FLinearColor Col = K == 1 ? PilotRed : K == 2 ? PilotAmber : K == 3 ? PilotGreen : FLinearColor(.02f, .02f, .02f);
  O.SetColor(Col);
  O.SetEmissive(Col, K == 1 ? .9f : K == 2 || K == 3 ? 2.2f : 0.f);
 };
 Show(GenPilot, GenPilotShown, true, Key);
 if (GenDisconnectPilot && bPanel && bShow)
  if (const FS47WebNode* N = GenDisconnectPilot.W->Node(GenDisconnectPilot.I))
   if (auto* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetWorldLocation(S47Three::ToUE(PanelLamp));
 Show(GenDisconnectPilot, GenDisconnectShown, bPanel, Key);
}

void FS47FreeformWorld::HideGeneratorShow()
{
 GenFlickerEnd();
 GenPuffs.Reset(); GenPuffK = GenCrankLeft = 0; GenClunkIn = -1;
 if (UNiagaraComponent* C = GenSmoke.Get()) C->DeactivateImmediate();
 for (FS47Obj* O : { &GenPilot, &GenDisconnectPilot }) if (*O) O->SetVisible(false);
 GenPilotShown = GenDisconnectShown = -1;
}
