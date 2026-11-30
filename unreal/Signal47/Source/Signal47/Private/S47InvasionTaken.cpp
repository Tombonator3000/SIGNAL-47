// INVASION-ABDUCTION: taken at no health (S47InvasionTaken.h)
#include "S47InvasionTaken.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Rendering/DrawElements.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Main.h"
#include "S47UfoPresentation.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "SS47AwayOverlay.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47InvasionTaken, Log, All);

namespace S47InvasionTakenLocal
{
 double Smooth(double X, double Lo, double Hi) { if (X <= Lo) return 0; if (X >= Hi) return 1; const double K = (X - Lo) / (Hi - Lo); return K * K * (3 - 2 * K); }
 // over the INVASION screen (27) while it runs, under it once the card is up (so the card reads over the snow)
 constexpr int32 OverHud = 28, UnderHud = 26;
 uint32 Hash(uint32 A) { A ^= A >> 16; A *= 0x7feb352dU; A ^= A >> 15; A *= 0x846ca68bU; A ^= A >> 16; return A; }
}

// ---------- the tape coming apart ----------

class SS47InvasionTakenScreen : public SLeafWidget
{
public:
 SLATE_BEGIN_ARGS(SS47InvasionTakenScreen) {}
 SLATE_END_ARGS()
 void Construct(const FArguments&) { SetVisibility(EVisibility::HitTestInvisible); }
 virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1, 1); }
 double Tape = 0, White = 0, Dark = 0, Time = 0;
 bool bCalm = false;
 virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
 {
  using namespace S47InvasionTakenLocal;
  const FSlateBrush* Wb = FCoreStyle::Get().GetBrush("WhiteBrush");
  const FVector2f Sz = FVector2f(G.GetLocalSize());
  if (Sz.X < 2 || Sz.Y < 2) return Layer;
  const auto Box = [&](float X, float Y, float W, float H, const FLinearColor& C, int32 L)
  {
   if (C.A <= .002f) return;
   FSlateDrawElement::MakeBox(Out, Layer + L, G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))), Wb, ESlateDrawEffect::None, C);
  };
  // the dark the card stands on, once the white has gone
  Box(0, 0, Sz.X, Sz.Y, FLinearColor(.006f, .008f, .012f, float(Dark * .88)), 0);
  const double Snow = FMath::Clamp(Tape * .24 + Dark * .1, 0., .3);
  if (Snow > .004)
  {
   // snow: coarse cells of grey, a new field 24 times a second (with Calm flashes one field, drifting slowly: no flicker)
   const int32 Cols = 64, Rows = 36;
   const uint32 Field = bCalm ? 7u : uint32(FMath::FloorToInt(Time * 24.));
   const float Cw = Sz.X / Cols, Ch = Sz.Y / Rows, Drift = bCalm ? float(FMath::Frac(Time * .05)) * Sz.Y : 0.f;
   for (int32 Y = 0; Y < Rows; ++Y) for (int32 X = 0; X < Cols; ++X)
   {
    const uint32 H = Hash(uint32(X) * 73856093u ^ uint32(Y) * 19349663u ^ Field * 83492791u);
    const float V = float(H & 255u) / 255.f;
    if (V < .45f) continue;
    const float Py = FMath::Fmod(Y * Ch + Drift, Sz.Y);
    Box(X * Cw, Py, Cw + .5f, Ch + .5f, FLinearColor(V, V, V * 1.03f, float(Snow * (V - .45) / .55)), 1);
   }
  }
  if (Tape > .01)
  {
   // the bar that rolls down a tape out of true, and the tracking bands that tear across it
   const float Bar = float(FMath::Frac(Time * (bCalm ? .08 : .31))) * (Sz.Y * 1.2f) - Sz.Y * .1f;
   Box(0, Bar, Sz.X, Sz.Y * .11f, FLinearColor(0, 0, 0, float(.32 * Tape)), 2);
   const int32 Bands = 2 + int32(Tape * 4);
   const uint32 Beat = bCalm ? 3u : uint32(FMath::FloorToInt(Time * 9.));
   for (int32 I = 0; I < Bands; ++I)
   {
    const uint32 H = Hash(Beat * 2654435761u + uint32(I) * 40503u);
    const float Y = float(H % 1000u) / 1000.f * Sz.Y, Hh = 2.f + float((H >> 10) % 22u) * float(.4 + Tape);
    const float Shift = (float((H >> 20) % 200u) / 100.f - 1.f) * Sz.X * .04f * float(Tape);
    Box(Shift, Y, Sz.X, Hh, FLinearColor(.85f, .9f, .95f, float(.2 * Tape)), 3);
    Box(Shift + 3.f, Y + Hh, Sz.X, 1.5f, FLinearColor(.2f, .95f, 1.f, float(.18 * Tape)), 3);
    Box(Shift - 3.f, Y - 1.5f, Sz.X, 1.5f, FLinearColor(1.f, .25f, .8f, float(.16 * Tape)), 3);
   }
  }
  // the white, over everything
  Box(0, 0, Sz.X, Sz.Y, FLinearColor(.96f, .97f, 1.f, float(FMath::Clamp(White, 0., 1.))), 4);
  return Layer + 5;
 }
};

// ---------- the sound ----------

struct FS47InvasionTakenSound
{
 FS47Pressure Bed;
 TSharedPtr<FS47GainNode> ToneG, WhineG, NoiseG;
 TArray<TSharedPtr<FS47OscillatorNode>> Osc;
 TSharedPtr<FS47OscillatorNode> Whine;
 TSharedPtr<FS47BufferSourceNode> Noise;
};

// ---------- the plan ----------

FS47InvasionTaken::FPlan FS47InvasionTaken::PlanAt(double At)
{
 using S47InvasionTakenLocal::Smooth;
 FPlan P;
 const double T = FMath::Clamp(At, 0., Seconds);
 P.TimeK = FMath::Lerp(1., SlowTo, Smooth(T, 0, .45));
 P.CraftK = Smooth(T, 0, 1.4);
 P.Beam = Smooth(T, .35, 1.);
 P.NearWhite = Smooth(T, 2.5, WhiteFull);
 P.Light = FMath::Clamp(.35 * Smooth(T, .5, 1.2) + .65 * Smooth(T, 3.8, WhiteFull), 0., 1.);
 P.Rise = RiseM * FMath::Pow(Smooth(T, FallEnd, LiftEnd + .6), 1.5);
 // the eyes go up into the light; then down, at the ground falling away and them on it; up again into the white
 P.Pitch = 1.15 * Smooth(T, .15, FallEnd) - 2.05 * Smooth(T, 1.9, 3.9) + 1.6 * Smooth(T, 4.4, 5.9) + .06 * FMath::Sin(T * 2.3) * Smooth(T, FallEnd, 2.);
 P.Spin = .085 * T * T;
 P.FovK = 1. + .09 * FMath::Sin(T * 1.7) * Smooth(T, 1., 2.) + .2 * Smooth(T, 4., 5.9);
 P.Tape = Smooth(T, 1.2, 5.4);
 P.White = Smooth(T, WhiteFrom, WhiteFull);
 P.Sound = .25 + .75 * Smooth(T, .3, 5.4);
 P.Whine = Smooth(T, 2., 5.8);
 P.LookUp = 16. * Smooth(T, .4, 1.6);
 P.bCard = T >= Seconds;
 return P;
}

FS47InvasionTaken::~FS47InvasionTaken() { End(); }

bool FS47InvasionTaken::Step(double Dt, bool bDead, AS47Walker* W)
{
 if (!bDead) { if (bBegun) End(); return false; }
 if (!bBegun) { if (!W) return false; Begin(W); }
 AS47Walker* Wk = Walker.Get();
 if (!Wk) { End(); return false; }
 const double D = FMath::Clamp(Dt, 0., .1);
 if (T < Seconds) T = FMath::Min(Seconds, T + D); else After += D;
 Plan = PlanAt(T);
 if (Plan.bCard && !bCardSaid)
 {
  bCardSaid = true;
  SoundCut();
  // under the INVASION screen now, so the card reads over the snow
  if (Screen && GEngine && GEngine->GameViewport && !bUnderHud)
  {
   GEngine->GameViewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
   GEngine->GameViewport->AddViewportWidgetContent(Screen.ToSharedRef(), S47InvasionTakenLocal::UnderHud);
   bUnderHud = true;
  }
  UE_LOG(LogS47InvasionTaken, Display, TEXT("S47: INVASION: taken, %.1f s; the card"), T);
 }
 Apply(D, Wk);
 if (!bCardSaid) SoundStep();
 return !bCardSaid;
}

void FS47InvasionTaken::Begin(AS47Walker* W)
{
 End();
 Walker = W; bBegun = true; bCardSaid = false; bCutDone = false; T = 0; After = 0; bUnderHud = false;
 Eye0 = W->Eye; Move0 = W->MoveScale; Yaw0 = W->Yaw; Pitch0 = W->Pitch;
 ViewYaw = Yaw0; ViewPitch = Pitch0; ViewFov = 1.f;
 Feet = FVector(W->Pos.X, W->FloorY, W->Pos.Z);
 Plan = PlanAt(0);
 // the view: the eyes are the sequence's now (the look the player had is given back at the end)
 PrevLayer = W->ViewLayer; PrevLayerOwner = W->ViewLayerOwner; bLayer = true;
 W->ViewLayerOwner = this;
 W->ViewLayer = [this](double LayerDt, double& Yaw, double& Pitch, float& FovK)
 {
  if (!bBegun) return PrevLayer ? PrevLayer(LayerDt, Yaw, Pitch, FovK) : false;
  Yaw = ViewYaw; Pitch = ViewPitch; FovK = ViewFov;
  return true;
 };
 if (M && M->Web) Craft = MakeUnique<FS47UfoPresentation>(M->Web.Get());
 if (GEngine && GEngine->GameViewport)
 {
  SAssignNew(Light, SS47AwayOverlay);
  SAssignNew(Tape, SS47InvasionTakenScreen);
  Screen = SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
   + SOverlay::Slot()[Light.ToSharedRef()]
   + SOverlay::Slot()[Tape.ToSharedRef()];
  GEngine->GameViewport->AddViewportWidgetContent(Screen.ToSharedRef(), S47InvasionTakenLocal::OverHud);
 }
 SoundOn();
 UE_LOG(LogS47InvasionTaken, Display, TEXT("S47: INVASION: taken at %.1f %.1f (%.1f s, then the card)"), Feet.X, Feet.Z, Seconds);
}

void FS47InvasionTaken::Apply(double Dt, AS47Walker* W)
{
 using S47InvasionTakenLocal::Smooth;
 (void)Dt;
 const bool bCalm = M && M->Flow && M->Flow->bCalmFlash;
 // no legs and no look of their own: carried up
 W->MoveScale = 0; W->Yaw = Yaw0; W->Pitch = Pitch0;
 W->Eye = Eye0 + Plan.Rise + .25 * Smooth(After, 0., 6.); // (still drifting up behind the card)
 ViewYaw = Yaw0 + Plan.Spin + .03 * FMath::Sin(T * 1.3) + .05 * After;
 ViewPitch = FMath::Clamp(FMath::Lerp(Pitch0, Plan.Pitch, Smooth(T, 0., .7)), -1.45, 1.45);
 ViewFov = float(Plan.FovK);
 if (Craft)
 {
  FS47UfoPresentation::FFrame F;
  F.Position = Feet + FVector(FMath::Sin(T * .4) * .6, FMath::Lerp(CraftHighM, CraftLowM, Plan.CraftK), FMath::Cos(T * .33) * .6);
  F.GroundTarget = Feet; F.Width = CraftWidthM; F.Seconds = T + After;
  F.Opacity = Smooth(T, 0., .5); F.Beam = Plan.Beam; F.NearWhite = Plan.NearWhite;
  F.bSlowBeam = true; F.bCalm = bCalm;
  Craft->Show(F);
 }
 const double Fade = Smooth(After, 0., .8);
 if (Light) Light->SetLight(Plan.Light * (1. - Fade));
 if (Tape)
 {
  Tape->Tape = Plan.Tape * (1. - Fade); Tape->White = Plan.White * (1. - Fade); Tape->Dark = Fade;
  Tape->Time = T + After; Tape->bCalm = bCalm;
 }
}

void FS47InvasionTaken::SoundOn()
{
 US47Audio* A = M ? M->Audio.Get() : nullptr;
 if (!A || !A->Ctx || !A->SfxBus) return;
 Sound = MakeShared<FS47InvasionTakenSound>();
 FS47InvasionTakenSound& S = *Sound;
 // the light strikes: the blow, the beep of 02:13 (as Freeform's time away has them)
 A->Sfx(TEXT("thudSoft"), FS47Sound{.Gain = .8f, .Rate = .6f});
 A->Beep(52, 2.8f, .09f, 0, TEXT("sine"));
 S.Bed = A->Pressure();
 FS47AudioContext::FBatch Bt(*A->Ctx);
 // the low tone of the time away (37, 52.5, 74 Hz under a low-pass), and its upper partials a hair off
 const TSharedRef<FS47GainNode> G = A->Ctx->CreateGain(); G->Gain.SetValue(0);
 const TSharedRef<FS47BiquadFilterNode> Lp = A->Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(160);
 for (const double F : { 37.0, 52.5, 74.0 }) { const TSharedRef<FS47OscillatorNode> X = A->Ctx->CreateOscillator(); X->Frequency.SetValue(F); X->Connect(Lp); X->Start(); S.Osc.Add(X); }
 Lp->Connect(G);
 const TSharedRef<FS47GainNode> Up = A->Ctx->CreateGain(); Up->Gain.SetValue(.16); Up->Connect(G);
 for (const double F : { 222.3, 296.5, 369.4 }) { const TSharedRef<FS47OscillatorNode> X = A->Ctx->CreateOscillator(); X->Frequency.SetValue(F); X->Connect(Up); X->Start(); S.Osc.Add(X); }
 G->Connect(A->SfxBus); S.ToneG = G;
 // the whine that climbs
 const TSharedRef<FS47GainNode> Wg = A->Ctx->CreateGain(); Wg->Gain.SetValue(0); Wg->Connect(A->SfxBus);
 const TSharedRef<FS47OscillatorNode> Wo = A->Ctx->CreateOscillator(); Wo->SetType(TEXT("sine")); Wo->Frequency.SetValue(180); Wo->Connect(Wg); Wo->Start();
 S.WhineG = Wg; S.Whine = Wo;
 // the tape's hiss
 const TSharedRef<FS47GainNode> Ng = A->Ctx->CreateGain(); Ng->Gain.SetValue(0); Ng->Connect(A->SfxBus);
 const TSharedRef<FS47BiquadFilterNode> Hp = A->Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(1800); Hp->Connect(Ng);
 const TSharedRef<FS47BufferSourceNode> N = A->NoiseSrc(); N->Connect(Hp); N->Start();
 S.NoiseG = Ng; S.Noise = N;
}

void FS47InvasionTaken::SoundStep()
{
 if (!Sound) return;
 FS47InvasionTakenSound& S = *Sound;
 if (S.Bed) S.Bed.Gain->Gain.SetValue(.5 * Plan.Sound);
 if (S.ToneG) S.ToneG->Gain.SetValue(.08 + .25 * Plan.Sound);
 if (S.Whine) S.Whine->Frequency.SetValue(180. + 1500. * Plan.Whine * Plan.Whine);
 if (S.WhineG) S.WhineG->Gain.SetValue(.015 + .05 * Plan.Whine);
 if (S.NoiseG) S.NoiseG->Gain.SetValue(.1 * Plan.Tape * Plan.Tape);
}

void FS47InvasionTaken::SoundCut()
{
 if (!Sound) return;
 US47Audio* A = M ? M->Audio.Get() : nullptr;
 FS47InvasionTakenSound& S = *Sound;
 S.Bed.Stop();
 if (A && A->Ctx)
 {
  FS47AudioContext::FBatch Bt(*A->Ctx);
  for (const TSharedPtr<FS47OscillatorNode>& X : S.Osc) if (X) X->Stop();
  if (S.Whine) S.Whine->Stop();
  if (S.Noise) S.Noise->Stop();
  for (const TSharedPtr<FS47GainNode>& G : { S.ToneG, S.WhineG, S.NoiseG }) if (G) G->Disconnect();
 }
 Sound.Reset();
}

void FS47InvasionTaken::End()
{
 SoundCut();
 if (Craft) { Craft->Hide(); Craft.Reset(); }
 if (Screen && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
 Screen.Reset(); Light.Reset(); Tape.Reset();
 if (AS47Walker* W = Walker.Get())
 {
  if (bBegun) { W->Eye = Eye0; W->MoveScale = Move0; W->Yaw = Yaw0; W->Pitch = Pitch0; }
  if (bLayer) { W->ViewLayer = PrevLayer; W->ViewLayerOwner = PrevLayerOwner; }
 }
 if (bBegun) UE_LOG(LogS47InvasionTaken, Display, TEXT("S47: INVASION: taken, over (%.1f s, %.1f s behind the card)"), T, After);
 PrevLayer = nullptr; PrevLayerOwner = nullptr; bLayer = false;
 Walker.Reset(); bBegun = false; bCardSaid = false; T = 0; After = 0;
}

// ---------- held by -S47SelfTest ----------

bool FS47InvasionTaken::SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 const auto Check = [&](bool bGood, const FString& What) { Lines.Add(FString::Printf(TEXT("%s invasionTaken: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
 // MENU-CLICK-20261116: the taken screen and its white light lie over the viewport (over the HUD, later under it); no clicks
 if (FSlateApplication::IsInitialized())
 {
  const TSharedRef<SS47InvasionTakenScreen> Tp = SNew(SS47InvasionTakenScreen);
  const TSharedRef<SS47AwayOverlay> Lt = SNew(SS47AwayOverlay);
  Check(!Tp->GetVisibility().IsHitTestVisible() && !Lt->GetVisibility().IsHitTestVisible(), TEXT("the taken screen and its light take no clicks (HitTestInvisible)"));
 }
 const FPlan A = PlanAt(0), Mid = PlanAt(3.5), Last = PlanAt(Seconds), Before = PlanAt(Seconds - .05);
 Check(Seconds >= 5. && Seconds <= 7. && FallEnd < LiftEnd && WhiteFrom < WhiteFull && WhiteFull <= Seconds,
  FString::Printf(TEXT("the sequence runs %.1f s (5 to 7): the fall, the lift, the white, then the card"), Seconds));
 Check(A.TimeK == 1. && Mid.TimeK < .3 && A.Rise == 0. && A.White == 0. && !A.bCard, TEXT("at no health the world is at its own pace, then slows to under a third; the eye is still on the ground"));
 bool bUp = true, bWhite = true, bFov = true;
 for (double Tt = 0; Tt < Seconds; Tt += .05)
 {
  const FPlan P = PlanAt(Tt), Q = PlanAt(Tt + .05);
  bUp &= Q.Rise >= P.Rise - 1e-9; bWhite &= Q.White >= P.White - 1e-9;
  bFov &= P.FovK > .7 && P.FovK < 1.4 && FMath::Abs(P.Pitch) < 1.6;
 }
 Check(bUp && bWhite && Last.Rise > RiseM * .9 && Last.Rise + 1.62 < CraftLowM - 3., TEXT("the eye only rises, to near the craft and never into it; the white only grows"));
 Check(bFov && Mid.Pitch < 0. && PlanAt(FallEnd).Pitch > .9 && Mid.Tape > .2 && Mid.Beam == 1., TEXT("the eyes go up into the light, then down at the ground below; the view breathes within bounds; the tape comes apart"));
 Check(Last.bCard && !Before.bCard && Last.White == 1. && Mid.LookUp > 10., TEXT("the card comes only after the white is whole; they look up the while"));
 {
  // a held step (ESC's pause: INVASION is not stepped) moves nothing; leaving INVASION gives everything back
  FS47InvasionTaken Tk(nullptr);
  const bool bOff = !Tk.Step(.1, true, nullptr) && !Tk.Busy() && Tk.TimeK() == 1. && Tk.LookUp() == 0.;
  Tk.End();
  Check(bOff && !Tk.Busy(), TEXT("without a player it does not begin, and End leaves nothing held"));
 }
 {
  // the timeline as FS47DevWaves steps it: begun at no health, the card held its time, then let go; paused steps are not taken
  double Tt = 0; int32 Steps = 0; bool bHeld = true;
  while (bHeld && Steps < 1000) { Tt = FMath::Min(Seconds, Tt + 1. / 60.); bHeld = !PlanAt(Tt).bCard; ++Steps; }
  Check(Steps >= int32(Seconds * 60) - 1 && Steps <= int32(Seconds * 60) + 1, FString::Printf(TEXT("at 60 steps a second the card waits %d steps (%.2f s); the pause takes none"), Steps, Steps / 60.));
 }
 return bOk;
}
