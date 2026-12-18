#include "S47InvasionExtras.h"
#include "S47InvasionHud.h"
#include "S47InvasionSneak.h"
#include "SS47Widgets.h"
#include "S47Audio.h"
#include "S47DevEvents.h"
#include "S47Dossier.h"
#include "S47EncounterSound.h"
#include "S47FieldCamera.h"
#include "S47Freeform.h"
#include "S47Flow.h"
#include "S47FxPass.h"
#include "S47Gamepad.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47Sky.h"
#include "S47Story.h"
#include "S47StrikeField.h"
#include "S47Theme.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "NiagaraComponent.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Widgets/SLeafWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47InvasionExtras, Log, All);

// INVASION-EXTRAS-20261116: see S47InvasionExtras.h.

// What the extras' own screen reads (written each step, read by the widget).
struct FS47InvasionExtrasHud
{
 bool bOn = false, bPost = false, bSaro = false, bPower = true, bNearGen = false, bFight = false, bCalm = false, bBoltNear = false, bInBeam = false;
 float FlashReady = 1, Crank = 0, Blind = 0, Burn = 0, Shot = 0, Bolt = 0, Boss = 0, Pulse = 0, Fade = 0;
 // the card of a round lost: the arena's list (its lines), and the three letters being put in
 bool bDead = false, bEntering = false;
 int32 Slot = 0, Place = 0;
 FString Letters, List;
 // INVASION-R3: the walkie's words, in their place under REC (not the game's toast over the corners)
 FString Radio; float RadioK = 0;
};

namespace S47InvasionExtrasLocal
{
 const TCHAR* const SaucerPath = TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer");
 const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const PolePath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
 const TCHAR* const LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 constexpr double CraftWidthM = 26, GenCandela = 120;
 inline double Smooth(double X) { const double T = FMath::Clamp(X, 0., 1.); return T * T * (3. - 2. * T); }
 inline double Rnd(double A, double B) { return A + (B - A) * double(FMath::FRand()); }
 inline FVector2D Flat(const FVector& V) { return FVector2D(V.X, V.Z); }
 // The walkie's words: SARO's voice over channel 1, as the set's captions read.
 inline FString Walkie(const FString& Said) { return TEXT("WALKIE 1, SARO: ") + Said; }

 const TCHAR* const HudFlashReady = TEXT("FLASH READY  /  CAMERA KEY");
 const TCHAR* const HudFlash = TEXT("FLASH");
 const TCHAR* const HudPowerOn = TEXT("POST  /  POWER ON");
 const TCHAR* const HudPowerOff = TEXT("POST  /  POWER OFF");
 const TCHAR* const HudRestart = TEXT("THE POWER IS OUT  /  HOLD USE AT THE GENERATOR");
 const TCHAR* const HudCrank = TEXT("STARTING THE GENERATOR");
 const TCHAR* const HudBeam = TEXT("KEEP OUT OF THE LIGHT");
 const TCHAR* const HudBolt = TEXT("THE GROUND HUMS  /  MOVE");
 const TCHAR* const SayPowerOut = TEXT("We lost power at the post, the lamps are out. Get the generator going.");
 const TCHAR* const SayPowerBack = TEXT("Power is back at the post.");
 // INVASION-SARO-POWER-20261116: at the SARO yard it is the station's own power and its standby generator behind the control room
 const TCHAR* const HudSaroOn = TEXT("SARO  /  POWER ON");
 const TCHAR* const HudSaroOff = TEXT("SARO  /  POWER OFF");
 const TCHAR* const HudSaroRestart = TEXT("SARO IS DARK  /  USE AT THE GENERATOR BEHIND THE CONTROL ROOM");
 const TCHAR* const SaySaroOut = TEXT("They got to the generator, the whole station is dark. Get it going again, behind the control room.");
 const TCHAR* const SaySaroBack = TEXT("We have lights again.");
 // INVASION-R4: a Dark wave at SARO: the feeder goes as it is called
 const TCHAR* const SaySaroDark = TEXT("The feeder just went. We are blind out here. The generator is behind the control room.");
 const TCHAR* const SayCraftUp = TEXT("It is going up. Stay sharp.");
 const TCHAR* const HudInitials = TEXT("UP DOWN: LETTER  /  LEFT RIGHT: MOVE  /  USE: DONE");
 const TCHAR* const MoodDark = TEXT(" Lights are going down all over.");
 const TCHAR* const MoodFlicker = TEXT(" The power is not holding.");
 const TCHAR* const MoodRed = TEXT(" We are on the emergency lights.");
 // INVASION-R4 (Tom: «ALT for lyse»): the craft's flood through the windows was 220000 cd (some 280 lux in the room: a white
 // screen); now some 90 lux in its narrow sweep, the room round it dark. The flash (was 60000 cd, 22 m) and the boss's beam (was 42000)
 constexpr double FloodCandela = 70000, FloodConeDeg = 7, FloodReachCm = 4500;
 constexpr double FlashCandela = 30000, FlashCalmCandela = 8000, FlashReachCm = 1600, BossBeamCandela = 26000;
 // The words the radio adds for a wave's light.
 inline FString MoodWords(const S47InvasionArenas::FArenaDef& A, S47InvasionArenas::ELight L)
 {
  using S47InvasionArenas::ELight;
  switch (L) { case ELight::Dark: return MoodDark; case ELight::Flicker: return MoodFlicker; case ELight::Red: return MoodRed; case ELight::Indoor: return FString(TEXT(" ")) + A.InWhat; default: return FString(); }
 }

 class SS47InvasionExtrasHud : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SS47InvasionExtrasHud) {}
   SLATE_ARGUMENT(TSharedPtr<FS47InvasionExtrasHud>, Source)
  SLATE_END_ARGS()
  void Construct(const FArguments& InArgs) { Source = InArgs._Source; SetVisibility(EVisibility::HitTestInvisible); }
  virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920, 1080); }
  virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& InStyle, bool bParentEnabled) const override
  {
   using namespace S47Theme;
   const FS47InvasionExtrasHud* H = Source.Get();
   if (!H || !H->bOn || !FSlateApplication::IsInitialized()) return Layer;
   const FVector2f Sz = FVector2f(G.GetLocalSize());
   // the light: the beam's glare, the camera's flash, a strike (softer with Calm flashes)
   const float White = FMath::Clamp(H->Blind * .82f + H->Shot * (H->bCalm ? .1f : .35f) + H->Bolt * (H->bCalm ? .12f : .4f), 0.f, .92f);
   if (White > .005f) Fill(Out, Layer + 1, G, FVector2f(0, 0), Sz, FLinearColor(.93f, .96f, 1.f, White));
   if (H->Burn > .01f)
   {
    const float E = Px(70), A = H->Burn * .45f;
    Fill(Out, Layer + 1, G, FVector2f(0, 0), FVector2f(Sz.X, E), Neon(A)); Fill(Out, Layer + 1, G, FVector2f(0, Sz.Y - E), FVector2f(Sz.X, E), Neon(A));
    Fill(Out, Layer + 1, G, FVector2f(0, 0), FVector2f(E, Sz.Y), Neon(A)); Fill(Out, Layer + 1, G, FVector2f(Sz.X - E, 0), FVector2f(E, Sz.Y), Neon(A));
   }
   // INVASION-R3: every word in the INVASION screen's own places (S47InvasionHud's zones, measured with its corners, card and
   // sights) and in its 5x7 dot font
   namespace IH = S47InvasionHud;
   const IH::FLayout L = IH::Layout(Sz, S47Style::UiScale(), S47Style::ScreenEdge());
   const float K = L.K;
   const auto Line = [&](const FString& S, FVector2f At, float Dot, float Align, const FLinearColor& Col) { return IH::Text(Out, Layer + 3, G, S, At, Dot * K, Align, Col); };
   const auto Fit = [&](const FString& S, const IH::FZone& Z, float Dot) { const int32 N = FMath::Max(1, int32((Z.Max.X - Z.Min.X + Dot * K) / (6.f * Dot * K))); return S.Left(N); };
   const float SmallH = (7.f * L.SmallDot + 6.f) * K;
   // top right under REC: the post's lights, then the walkie (right aligned, fading out)
   {
    float Y = L.Radio.Min.Y;
    if (H->bPost)
    {
     Line(Fit(H->bSaro ? (H->bPower ? HudSaroOn : HudSaroOff) : (H->bPower ? HudPowerOn : HudPowerOff), L.Radio, L.SmallDot), FVector2f(L.Radio.Max.X, Y), L.SmallDot, 1.f, H->bPower ? Phos(.75f) : Neon(.6f + .35f * H->Pulse));
     Y += SmallH;
    }
    if (H->RadioK > .01f && !H->Radio.IsEmpty())
     for (const FString& R : IH::Wrap(H->Radio, L.Radio.Max.X - L.Radio.Min.X, L.SmallDot * K, L.RadioLines - 1))
     {
      if (Y + 7.f * L.SmallDot * K > L.Radio.Max.Y) break;
      Line(R, FVector2f(L.Radio.Max.X, Y), L.SmallDot, 1.f, Amber(.95f * FMath::Min(1.f, H->RadioK)));
      Y += SmallH;
     }
   }
   // bottom middle: the flash, ready, or its rest as a bar
   {
    const FVector2f At((L.Foot.Min.X + L.Foot.Max.X) * .5f, L.Foot.Min.Y);
    const float Bw = FMath::Min(120.f * K, L.Foot.Max.X - L.Foot.Min.X), By = At.Y + (7.f * L.SmallDot + 5.f) * K;
    if (H->FlashReady >= 1.f) Line(Fit(HudFlashReady, L.Foot, L.SmallDot), At, L.SmallDot, .5f, Phos(.8f));
    else
    {
     Line(HudFlash, At, L.SmallDot, .5f, Mute(.85f));
     Fill(Out, Layer + 2, G, FVector2f(At.X - Bw * .5f, By), FVector2f(Bw, 3.f * K), Rule(.6f));
     Fill(Out, Layer + 3, G, FVector2f(At.X - Bw * .5f, By), FVector2f(Bw * FMath::Clamp(H->FlashReady, 0.f, 1.f), 3.f * K), Amber(.9f));
    }
   }
   // under the sights: what is wrong now (one or two lines, the generator's bar under them)
   if (H->bFight)
   {
    const float Mx = (L.Warn.Min.X + L.Warn.Max.X) * .5f, Step = (7.f * L.CardDot + 8.f) * K;
    float Y = L.Warn.Min.Y;
    int32 Said = 0;
    const auto Warn = [&](const TCHAR* S, const FLinearColor& Col) { if (Said++ >= 2) return; Line(Fit(S, L.Warn, L.CardDot), FVector2f(Mx, Y), L.CardDot, .5f, Col); Y += Step; };
    if (H->Boss > .5f && H->bInBeam) Warn(HudBeam, Neon(.7f + .3f * H->Pulse));
    if (H->bBoltNear) Warn(HudBolt, Neon(.7f + .3f * H->Pulse));
    if (H->bPost && !H->bPower)
    {
     Warn(H->Crank > .01f ? HudCrank : H->bSaro ? HudSaroRestart : HudRestart, H->Crank > .01f ? Amber(.95f) : Neon(.65f + .3f * H->Pulse));
     if (!H->bSaro && (H->Crank > .01f || H->bNearGen))
     {
      const float Bw = 220.f * K;
      Fill(Out, Layer + 2, G, FVector2f(Mx - Bw * .5f, Y), FVector2f(Bw, 4.f * K), Rule(.6f));
      Fill(Out, Layer + 3, G, FVector2f(Mx - Bw * .5f, Y), FVector2f(Bw * FMath::Clamp(H->Crank, 0.f, 1.f), 4.f * K), Amber(.95f));
     }
    }
   }
   // the round lost (after the player was taken: S47InvasionTaken holds this back): the three letters for a place on the list,
   // and the list, right of the sights under the card
   if (H->bDead)
   {
    const float Mx = (L.List.Min.X + L.List.Max.X) * .5f;
    float Y = L.List.Min.Y;
    if (H->bEntering)
    {
     const float Step = 6.f * L.TitleDot * K * 1.6f, X0 = Mx - Step;
     for (int32 I = 0; I < 3 && I < H->Letters.Len(); ++I)
     {
      const bool bOn = I == H->Slot;
      Line(H->Letters.Mid(I, 1), FVector2f(X0 + Step * I, Y), L.TitleDot, .5f, bOn ? Amber(.75f + .25f * H->Pulse) : Osd(.95f));
      Fill(Out, Layer + 2, G, FVector2f(X0 + Step * I - 3.f * L.TitleDot * K, Y + (7.f * L.TitleDot + 6.f) * K), FVector2f(5.f * L.TitleDot * K, 2.f * K), bOn ? Amber(.95f) : Rule(.7f));
     }
     Y += (7.f * L.TitleDot + 12.f) * K;
     Line(Fit(HudInitials, L.List, L.SmallDot), FVector2f(Mx, Y), L.SmallDot, .5f, Mute(.95f));
     Y += (7.f * L.SmallDot + 14.f) * K;
    }
    TArray<FString> Rows;
    H->List.ParseIntoArray(Rows, TEXT("\n"), false);
    float Widest = 0;
    for (const FString& R : Rows) Widest = FMath::Max(Widest, IH::Measure(R, L.SmallDot * K).X);
    const float X = FMath::Max(L.List.Min.X, Mx - Widest * .5f);
    for (int32 I = 0; I < Rows.Num(); ++I)
    {
     if (Y + 7.f * L.SmallDot * K > L.List.Max.Y) break; // (what does not fit is left out: the list never reaches the gun)
     const bool bMark = Rows[I].StartsWith(TEXT(">"));
     Line(Fit(Rows[I], L.List, L.SmallDot), FVector2f(X, Y), L.SmallDot, 0.f, I == 0 ? Amber(.9f) : bMark ? Phos(.95f) : Osd(.8f));
     Y += SmallH;
    }
   }
   if (H->Fade > .005f) Fill(Out, Layer + 4, G, FVector2f(0, 0), Sz, FLinearColor(0, 0, 0, FMath::Clamp(H->Fade, 0.f, 1.f)));
   return Layer + 6;
  }
 private:
  TSharedPtr<FS47InvasionExtrasHud> Source;
 };
}

// ---------- the rules ----------

S47InvasionExtras::FBossPlan S47InvasionExtras::BossPlan(int32 Wave)
{
 FBossPlan P;
 P.bBoss = IsBoss(Wave);
 if (P.bBoss) for (int32 I = 0; I < S47DevWaves::WaveSize(Wave); ++I) P.Under += UnderBeam(P, I);
 return P;
}

double S47InvasionExtras::BossDown(const FBossPlan& P, double Fight, double Cleared)
{
 if (!P.bBoss) return 0;
 if (Cleared >= 0) return 1. - S47InvasionExtrasLocal::Smooth(Cleared / P.UpS);
 return S47InvasionExtrasLocal::Smooth(Fight / P.DownS);
}

FVector2D S47InvasionExtras::BossOver(const FBossPlan& P, double T)
{
 const double A = 2. * UE_DOUBLE_PI * T / FMath::Max(1., P.OrbitS);
 return FVector2D(FMath::Cos(A), FMath::Sin(A)) * P.OrbitM;
}

FString S47InvasionExtras::RadioLine(const S47InvasionArenas::FArenaDef& A, int32 Wave, int32 Count)
{
 using namespace S47InvasionArenas;
 const EEdge E = WaveEdge(A, Wave);
 TArray<int32> On;
 GatesOn(A, E, On);
 const TCHAR* How = On.Num() ? A.Gates[On[0]].What : TEXT("coming in");
 if (IsBoss(Wave))
  return S47InvasionExtrasLocal::Walkie(FString::Printf(TEXT("Something big is coming down over you. Keep out of its light. The rest from the %s, %s."), EdgeWord(E), How));
 return S47InvasionExtrasLocal::Walkie(FString::Printf(TEXT("Contact %s. %d of them, %s."), EdgeWord(E), FMath::Max(1, Count), How) + S47InvasionExtrasLocal::MoodWords(A, LightOf(A, Wave)));
}

double S47InvasionExtras::FlashDaze(const FVector2D& Eye, double Yaw, const FVector2D& At)
{
 const FVector2D Ahead(-FMath::Sin(Yaw), -FMath::Cos(Yaw)), To = At - Eye;
 const double D = To.Size();
 if (D > FlashRangeM) return 0;
 if (D < .3) return FlashDazeNear;
 if (FVector2D::DotProduct(Ahead, To / D) < FMath::Cos(FMath::DegreesToRadians(FlashHalfDeg))) return 0;
 return FMath::Lerp(FlashDazeNear, FlashDazeFar, D / FlashRangeM);
}

double S47InvasionExtras::SlowK(double RealT)
{
 if (RealT < 0) return 1;
 if (RealT < SlowHold) return SlowLow;
 const double U = (RealT - SlowHold) / SlowRamp;
 return U >= 1 ? 1. : SlowLow + (1. - SlowLow) * S47InvasionExtrasLocal::Smooth(U);
}

int32 S47InvasionExtras::FPower::Step(double Dt, bool bFoeAtGen, bool bPlayerAtGen, bool bHoldingUse)
{
 if (bOn)
 {
  Crank = 0;
  if (bFoeAtGen) { Sabotage += Dt; if (Sabotage >= SabotageS) { Cut(); return -1; } }
  else Sabotage = FMath::Max(0., Sabotage - Dt * .5);
  return 0;
 }
 // one standing at it holds it down: nothing is started with them there
 if (bPlayerAtGen && bHoldingUse && !bFoeAtGen) { Crank += Dt; if (Crank >= RestartS) { bOn = true; Crank = 0; Sabotage = 0; return 1; } }
 else Crank = FMath::Max(0., Crank - Dt * 2.);
 return 0;
}

int32 S47InvasionExtras::FSaroPower::Step(double Dt, bool bOn, bool bFoeAtGen, bool bPlayerAtGen, bool bUsePressed)
{
 if (bOn)
 {
  if (bFoeAtGen) { Sabotage += Dt; if (Sabotage >= SabotageS) { Sabotage = 0; return -1; } }
  else Sabotage = FMath::Max(0., Sabotage - Dt * .5);
  return 0;
 }
 Sabotage = 0;
 // the generator's own Use, as in an ordinary night; one of them standing at it keeps it from being started
 return bPlayerAtGen && bUsePressed && !bFoeAtGen ? 1 : 0;
}

// INVASION-R4-20261116: the waves' light on SARO's own lamps (see the header).
S47InvasionExtras::FSaroMood S47InvasionExtras::SaroMood(S47InvasionArenas::ELight L, double MoodK, bool bPowered)
{
 using S47InvasionArenas::ELight;
 const double K = FMath::Clamp(MoodK, 0., 1.);
 FSaroMood O;
 switch (L)
 {
 case ELight::Dark:    O.Inner = bPowered ? .3 : 0.; O.Sodium = bPowered ? .1 : 0.; break;
 case ELight::Flicker: O.Inner = (bPowered ? 1. : SaroBattery) * K; O.Sodium = bPowered ? SaroMostSodium * K : 0.; break;
 case ELight::Red:     O.Inner = (bPowered ? .42 : SaroBattery) * K; O.Sodium = bPowered ? .1 * K : 0.; O.bRed = true; break;
 case ELight::Indoor:  O.Inner = bPowered ? .22 : 0.; O.Sodium = bPowered ? .06 : 0.; break;
 default:              O.Inner = bPowered ? 1. : SaroBattery; O.Sodium = bPowered ? SaroMostSodium : 0.; break;
 }
 return O;
}

S47InvasionExtras::FSaroLights::FDo S47InvasionExtras::FSaroLights::Step(const FSaroMood& Want, bool bOut)
{
 FDo D;
 // taken the first step, and again whenever they have been given back under it (the feeder's return restores them): a fresh
 // snapshot, of the station as lit
 if (!bTaken || !bOut) { D.bCut = !bOut; bTaken = true; if (D.bCut) Inner = Sodium = -1; }
 // set when it changes (a flicker's step, the red's turn), and always after a cut
 if (D.bCut || FMath::Abs(Want.Inner - Inner) > .004 || FMath::Abs(Want.Sodium - Sodium) > .004 || Want.bRed != bRed)
 {
  D.bSet = true; D.Inner = Inner = Want.Inner; D.Sodium = Sodium = Want.Sodium; D.bRed = bRed = Want.bRed;
 }
 return D;
}

S47InvasionExtras::FSaroLights::FDo S47InvasionExtras::FSaroLights::End(bool bFeederHeld)
{
 FDo D;
 if (!bTaken) return D;
 bTaken = false; Inner = Sodium = -1; bRed = false;
 if (bFeederHeld) { D.bSet = true; D.Inner = SaroBattery; D.Sodium = 0; } // the feeder's own level, its snapshot kept for its return
 else D.bRestore = true;
 return D;
}

double S47InvasionExtras::BoltGap(double Rand01, bool bCalm)
{
 const double R = FMath::Clamp(Rand01, 0., 1.);
 return bCalm ? 9. + 5. * R : 4. + 4. * R;
}

TArray<FString> S47InvasionExtras::Words()
{
 using namespace S47InvasionExtrasLocal;
 TArray<FString> W = { HudFlashReady, HudFlash, HudPowerOn, HudPowerOff, HudRestart, HudCrank, HudBeam, HudBolt, Walkie(SayPowerOut), Walkie(SayPowerBack), Walkie(SayCraftUp),
  HudSaroOn, HudSaroOff, HudSaroRestart, Walkie(SaySaroOut), Walkie(SaySaroBack), Walkie(SaySaroDark),
  HudInitials, TEXT("   /   NEW BEST AT SARO YARD"), TEXT("   /   BEST HERE: WAVE 7, 12000"), TEXT("   /   NUMBER 3 AT SARO YARD: YOUR LETTERS BELOW"), TEXT("   /   NUMBER 3 AT SARO YARD") };
 for (const S47InvasionArenas::FArenaDef& A : S47InvasionArenas::All()) for (int32 Wave = 1; Wave <= 10; ++Wave) W.Add(RadioLine(A, Wave, S47DevWaves::WaveSize(Wave)));
 return W;
}

// ---------- the round ----------

FS47InvasionExtras::FS47InvasionExtras(US47Main* InM, int32 InArena) : M(InM), Arena(InArena) {}
FS47InvasionExtras::~FS47InvasionExtras() { Stop(); }

double FS47InvasionExtras::GroundY(double X, double Z, double Near) const
{
 UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr;
 FHitResult Hit;
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47InvasionExtrasGround), true, M ? M->Player.Get() : nullptr);
 if (World && World->LineTraceSingleByChannel(Hit, S47Three::ToUE(X, Near + 12., Z), S47Three::ToUE(X, Near - 12., Z), ECC_Visibility, Q)) return S47Three::ToThree(Hit.ImpactPoint).Y;
 return Near;
}

void FS47InvasionExtras::Begin()
{
 using namespace S47InvasionExtras;
 if (bBegun || !M || !M->Web || !M->Player) return;
 bBegun = true;
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 const double Floor = M->Player->FloorY;
 Middle = FVector(A.X, GroundY(A.X, A.Z, Floor), A.Z);
 PostAt = FVector(A.X + A.PostDX, GroundY(A.X + A.PostDX, A.Z + A.PostDZ, Floor), A.Z + A.PostDZ);
 // INVASION-SARO-POWER-20261116: at the SARO yard the station's own generator, and its supply taken as it stands (given back at
 // Stop); the round begins with SARO lit (a fault left from the night is lifted for it, quietly)
 FS47FreeformSession* F = M->Freeform.Get();
 FS47FreeformWorld* Fw = F ? F->Field.Get() : nullptr;
 bSaro = A.bSaroPower && Fw && M->Web->Area() == TEXT("saro");
 if (bSaro)
 {
  SaroWas = Fw->InvasionTake(); bSaroFaultWas = F->PowerFault(); SaroSkyWas = F->SkyFaultClock(); bSaroTaken = true;
  const FVector G = Fw->GeneratorPoint();
  PostAt = FVector(G.X, GroundY(G.X, G.Z, Floor), G.Z);
  if (!F->HasPowerForReactiveLight()) F->SetPowerFaultQuietly(false);
  SaroPower = FSaroPower();
 }
 const S47InvasionArenas::FRecord R = S47InvasionArenas::Records().Of(A.Id);
 BestWaveWas = R.BestWave; BestScoreWas = R.BestScore;
 Power = FPower(); Flash = FFlash(); Boss = BossPlan(1);
 Set = MakeShared<FS47EncounterSound>();
 SneakRunPtr = MakeShared<FS47InvasionSneakRun>(M); SneakRunPtr->Begin(); // INV-SNEAK-20261202
 Build();
 HudData = MakeShared<FS47InvasionExtrasHud>();
 if (GEngine && GEngine->GameViewport)
 {
  Hud = SNew(S47InvasionExtrasLocal::SS47InvasionExtrasHud).Source(HudData);
  GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(), 28);
 }
 if (A.bPost && !bSaro && M->Audio) { FS47Sound O; O.At = PostAt + FVector(0, .5, 0); O.Gain = .32f; O.bLoop = true; M->Audio->LoopSfx(TEXT("invasionGen"), M->Audio->Or(TEXT("obsGenerator"), M->Audio->Recorded(TEXT("generator"), TEXT("engineIdle"))), O); bGenSound = true; }
 UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION extras: %s (middle %.1f %.1f, power %s, lightning %s, best wave %d score %d)"), A.Label, A.X, A.Z, bSaro ? TEXT("SARO's own") : A.bPost ? TEXT("a stand-in generator") : TEXT("none"), A.bStrikes ? TEXT("yes") : TEXT("no"), BestWaveWas, BestScoreWas);
}

UStaticMeshComponent* FS47InvasionExtras::Shape(const TCHAR* Mesh, const FVector& AtUE, const FVector& Scale, const FLinearColor& Colour, const FRotator& Rot)
{
 AS47Web* W = M ? M->Web.Get() : nullptr;
 UStaticMesh* S = LoadObject<UStaticMesh>(nullptr, Mesh, nullptr, LOAD_NoWarn | LOAD_Quiet);
 if (!W || !W->GetRootComponent() || !S) return nullptr;
 UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
 C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(S);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->SetCastShadow(true);
 if (UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, S47InvasionExtrasLocal::LitPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
 {
  UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Lit, W);
  Mi->SetVectorParameterValue(TEXT("Color"), Colour); Mi->SetScalarParameterValue(TEXT("Roughness"), .7f); Mi->SetScalarParameterValue(TEXT("NativeLighting"), 1);
  C->SetMaterial(0, Mi);
 }
 C->SetWorldLocationAndRotation(AtUE, Rot);
 C->SetWorldScale3D(Scale);
 C->RegisterComponent();
 Parts.Add(C);
 return C;
}

UPointLightComponent* FS47InvasionExtras::Lamp(const FVector& AtUE, double Candela, const FLinearColor& Colour, double Reach, bool bShadow)
{
 AS47Web* W = M ? M->Web.Get() : nullptr;
 if (!W || !W->GetRootComponent()) return nullptr;
 UPointLightComponent* L = NewObject<UPointLightComponent>(W);
 L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
 L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(float(Candela)); L->SetLightColor(Colour);
 L->SetAttenuationRadius(float(Reach)); L->SetCastShadows(bShadow);
 L->SetWorldLocation(AtUE);
 L->RegisterComponent();
 Parts.Add(L);
 return L;
}

void FS47InvasionExtras::Build()
{
 using namespace S47InvasionExtras;
 using namespace S47InvasionExtrasLocal;
 AS47Web* W = M->Web.Get();
 USceneComponent* Root = W ? W->GetRootComponent() : nullptr;
 if (!Root) return;
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 // the arena's own lamps (stand-ins where the place's own stand)
 for (const S47InvasionArenas::FLamp& L : A.Lamps)
 {
  const double G = GroundY(A.X + L.DX, A.Z + L.DZ, Middle.Y);
  if (UPointLightComponent* P = Lamp(S47Three::ToUE(A.X + L.DX, G + L.Height, A.Z + L.DZ), FMath::Min(L.Candela, S47InvasionArenas::LampMostCandela), FLinearColor(L.R, L.G, L.B), S47InvasionArenas::LampReachM * 100., true)) ArenaLamps.Add({ P, FMath::Min(L.Candela, S47InvasionArenas::LampMostCandela), FLinearColor(L.R, L.G, L.B) });
 }
 if (A.bPost && !bSaro)
 {
  // the stand-in generator (a dark green box), its small amber lamp and its smoke (no fence: Tom 16 Nov; at SARO the station's own)
  Shape(CubePath, S47Three::ToUE(PostAt + FVector(0, .45, 0)), FVector(1.3, .8, .9), FLinearColor(.06f, .09f, .055f));
  GenLamp = Lamp(S47Three::ToUE(PostAt + FVector(0, 1.1, 0)), GenCandela, FLinearColor(1.f, .6f, .2f), 450, false);
  if (UNiagaraComponent* C = S47FxPass::Make(W, Root, S47FxPass::Smoke, TEXT("S47InvasionGenSmoke"))) { GenSmoke = C; Parts.Add(C); C->SetWorldLocation(S47Three::ToUE(PostAt + FVector(.5, 1., 0))); }
 }
 // the camera's flash, and the strikes' light on the land
 // the craft's flood for a wave inside: a hard narrow spot that throws the window frames' shadows in, dust in its beam
 if (A.bIndoor)
 {
  USpotLightComponent* L = NewObject<USpotLightComponent>(W);
  L->SetupAttachment(Root); L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetLightColor(FLinearColor(.82f, .92f, 1.f));
  L->SetAttenuationRadius(float(FloodReachCm)); L->SetOuterConeAngle(float(FloodConeDeg)); L->SetInnerConeAngle(float(FloodConeDeg * .6)); L->SetCastShadows(true); L->SetVolumetricScatteringIntensity(4.f);
  L->RegisterComponent();
  Flood = L; Parts.Add(L);
  if (UNiagaraComponent* N = S47FxPass::Make(W, Root, S47FxPass::BeamDust, TEXT("S47InvasionFloodDust"))) { FloodDust = N; Parts.Add(N); }
 }
 FlashLight = Lamp(FVector::ZeroVector, 0, FLinearColor(.95f, .97f, 1.f), FlashReachCm, false);
 BoltLight = Lamp(FVector::ZeroVector, 0, FLinearColor(.78f, .82f, 1.f), 60000, true);
 if (A.bStrikes) for (int32 I = 0; I < 3; ++I) if (UNiagaraComponent* C = S47FxPass::Make(W, Root, S47FxPass::Strike, *FString::Printf(TEXT("S47InvasionXBolt%d"), I))) { BoltPool.Add(C); Parts.Add(C); }
 // the boss craft: the saucer when this build has it, else a dark drum; its rim lights, its beam, NS_S47_Ufo
 {
  UStaticMesh* Saucer = LoadObject<UStaticMesh>(nullptr, SaucerPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
  UStaticMeshComponent* C = Shape(Saucer ? SaucerPath : PolePath, FVector::ZeroVector, FVector::OneVector, FLinearColor(.024f, .029f, .035f));
  if (C)
  {
   if (Saucer) C->SetMaterial(0, nullptr);
   const FBoxSphereBounds B = C->GetStaticMesh()->GetBounds();
   const double Scale = CraftWidthM * 100. / FMath::Max(1., double(FMath::Max(B.BoxExtent.X, B.BoxExtent.Y)) * 2.);
   C->SetWorldScale3D(Saucer ? FVector(Scale) : FVector(Scale, Scale, Scale * .06));
   C->SetVisibility(false);
   Hull = C;
  }
  for (int32 I = 0; I < 6; ++I) if (UPointLightComponent* L = Lamp(FVector::ZeroVector, 0, I % 3 == 0 ? FLinearColor(1.f, .1f, .06f) : FLinearColor(.6f, .85f, 1.f), 6000, false)) Rim.Add(L);
  USpotLightComponent* L = NewObject<USpotLightComponent>(W);
  L->SetupAttachment(Root); L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetLightColor(FLinearColor(.74f, .88f, 1.f));
  L->SetAttenuationRadius(6000.f); L->SetOuterConeAngle(12.f); L->SetInnerConeAngle(8.f); L->SetCastShadows(true); L->SetVolumetricScatteringIntensity(3.f);
  L->SetWorldRotation(FRotator(-90, 0, 0));
  L->RegisterComponent();
  Beam = L; Parts.Add(L);
  if (UNiagaraComponent* N = S47FxPass::Make(W, Root, S47FxPass::Ufo, TEXT("S47InvasionBossFx"))) { BeamFx = N; Parts.Add(N); }
 }
}

void FS47InvasionExtras::Say(const FString& Words, float Seconds)
{
 if (!M) return;
 // the set's own sound (click, squelch, its static in speech's rhythm), else a chirp; the words as the walkie's caption
 if (M->Audio && !(Set && Set->Message(M->Audio))) { M->Audio->Beep(1400.f, .06f, .06f); M->Audio->Beep(1100.f, .08f, .05f, 2.4f); }
 // INVASION-R3: the words under the REC dot, in the INVASION screen's font (the game's toast sits over its corners)
 if (HudData) { RadioText = Words; RadioLeft = Seconds; }
 else if (M->UI) { const FS47DevWaves::FSpeaks Mine; M->UI->Toast(Words, Seconds); } // (INVASION-TOAST-20261124: its own line)
 UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION radio: %s"), *Words);
}

void FS47InvasionExtras::Hurt(S47DevWaves::FRound& Round, int32 Damage)
{
 using namespace S47DevWaves;
 if (Round.Phase != EPhase::Fight || Damage <= 0) return;
 Round.Health = S47DevWaves::Hurt(Round.Health, Damage); Round.Streak = 0; Round.StreakLeft = 0;
 BurnK = 1;
 if (Round.Health <= 0) { Round.Phase = EPhase::Dead; Round.Wait = CardSeconds; UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: the player went down to the light in wave %d"), Round.Wave); }
}

void FS47InvasionExtras::SetDilation(double K)
{
 UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr;
 if (!World) return;
 UGameplayStatics::SetGlobalTimeDilation(World, float(FMath::Clamp(K, .05, 1.)));
 bDilated = K < 1.;
}

double FS47InvasionExtras::DazeAt(const FVector& Feet, double Height)
{
 using namespace S47InvasionExtras;
 if (!bBegun) return 0;
 const FVector2D At(Feet.X, Feet.Z);
 if (S47InvasionArenas::At(Arena).bPost && FVector2D::Distance(At, FVector2D(PostAt.X, PostAt.Z)) <= GenReachM) bFoeAtGenNext = true;
 double Daze = 0;
 if (bFlashNow) Daze = FMath::Max(Daze, FlashDaze(FlashEye, FlashYaw, At));
 for (const FVector& S : StruckNow) if (FVector2D::Distance(At, FVector2D(S.X, S.Z)) <= BoltDazeM) Daze = FMath::Max(Daze, BoltDazeS);
 return Daze;
}


bool FS47InvasionExtras::SpawnPoint(int32 Serial, const FVector& PlayerFeet, FVector& Out)
{
 using namespace S47InvasionExtras;
 using namespace S47InvasionExtrasLocal;
 if (!bBegun) return false;
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 // under the craft, once it is down
 if (UnderBeam(Boss, Serial) && Cleared < 0 && BossDown(Boss, Fight, Cleared) > .9)
 {
  const FVector2D C = Flat(Middle) + BossOver(Boss, Fight) + FVector2D(Rnd(-1.8, 1.8), Rnd(-1.8, 1.8));
  Out = FVector(C.X, GroundY(C.X, C.Y, PlayerFeet.Y), C.Y);
  return true;
 }
 // over the wave's edge, through one of its ways in
 const S47InvasionArenas::EEdge E = S47InvasionArenas::WaveEdge(A, FMath::Max(1, LastWave));
 for (int32 Try = 0; Try < 5; ++Try)
 {
  const FVector2D C = S47InvasionArenas::GatePoint(A, E, Serial + Try * 2) + FVector2D(Rnd(-1.5, 1.5), Rnd(-1.5, 1.5));
  const double G = GroundY(C.X, C.Y, PlayerFeet.Y);
  if (G - PlayerFeet.Y > 2.5 || FVector2D::Distance(C, Flat(PlayerFeet)) < 10.) continue; // a roof; or on top of the player
  if (M->Player && !M->Player->Walkable(C.X, C.Y) && Try < 4) continue;
  Out = FVector(C.X, G, C.Y);
  return true;
 }
 return false;
}

void FS47InvasionExtras::StepWave(S47DevWaves::FRound& Round)
{
 using namespace S47DevWaves;
 using namespace S47InvasionExtras;
 const EPhase Now = Round.Phase;
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 // the last one of a wave down: slow motion, and the craft goes up
 if (LastPhase == EPhase::Fight && Now == EPhase::Banner && Round.Wave == LastWave + 1)
 {
  SlowT = 0;
  if (Boss.bBoss) { Cleared = 0; Say(S47InvasionExtrasLocal::Walkie(S47InvasionExtrasLocal::SayCraftUp), 4); }
  UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: wave %d down: slow motion%s"), LastWave, Boss.bBoss ? TEXT(", the craft goes up") : TEXT(""));
 }
 // a new round after the card: the round's record may be kept again, the post as it was
 if (LastPhase == EPhase::Dead && Now == EPhase::Banner)
 {
  bRecorded = false; bNewBest = false; Fight = 0; Cleared = -1; Boss = BossPlan(1); RadioWave = 0; Bolts.Reset();
  const S47InvasionArenas::FRecord R = S47InvasionArenas::Records().Of(A.Id);
  BestWaveWas = R.BestWave; BestScoreWas = R.BestScore;
  if (!Power.bOn) { Power = FPower(); }
  if (bSaro && M->Freeform && !M->Freeform->HasPowerForReactiveLight()) M->Freeform->SetPowerFaultQuietly(false); // SARO lit again for the new round
  bInside = false; FadeT = -1; Place = 0; bEntering = false;
 }
 if (LastPhase == EPhase::Banner && Now == EPhase::Fight)
 {
  Fight = 0; Cleared = -1; Boss = BossPlan(Round.Wave); BoltWait = BoltGap(FMath::FRand(), M->Flow && M->Flow->bCalmFlash) * .6;
  // the craft comes down: everything with a wire in it dies
  if (Boss.bBoss && bSaro && Power.bOn && M->Freeform && M->Freeform->Field) { M->Freeform->Field->InvasionCut(); Power.Cut(); }
  else if (Boss.bBoss && A.bPost && Power.bOn)
  {
   Power.Cut();
   if (M->Audio) M->Audio->Sfx(TEXT("rack_switch"), FS47Sound{ .Gain = .6f, .Rate = .7f, .At = PostAt + FVector(0, .6, 0) });
  }
 }
 // the walkie calls the wave's edge, a moment into its banner
 if (Now == EPhase::Banner && RadioWave != Round.Wave && Round.Wait <= BannerSeconds - RadioIntoBanner)
 {
  RadioWave = Round.Wave;
  Say(RadioLine(A, Round.Wave, WaveSize(Round.Wave)), 5.5f);
 }
 // INVASION-R4 (Tom: «mørk bølge = feeder ute fra start»): a Dark wave at SARO: the feeder goes a moment after the call, so the
 // wave comes in on a dark station (the generator behind the control room is the way back to a weak light)
 // LOOP-R3C-20261116: once a wave, and again in a new round (FDarkCut forgets the last round's wave at Dead to Banner)
 if (DarkCut.Step(LastPhase, Now, bSaro, Round.Wave, RadioWave, Round.Wait, S47InvasionArenas::LightOf(A, Round.Wave) == S47InvasionArenas::ELight::Dark))
 {
  if (Power.bOn && M->Freeform && M->Freeform->Field)
  {
   M->Freeform->Field->InvasionCut();
   if (M->Audio) M->Audio->Sfx(TEXT("rack_switch"), FS47Sound{ .Gain = .7f, .Rate = .7f });
   Say(S47InvasionExtrasLocal::Walkie(S47InvasionExtrasLocal::SaySaroDark), 5);
   UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: wave %d is a dark one: SARO's feeder out from its start"), Round.Wave);
  }
 }
 if (Now == EPhase::Dead && LastPhase != EPhase::Dead) BeginEntry(Round.Wave, Round.Score);
 // inside for a wave of its own, out again after: the screen goes dark a moment as the player is put there
 if (Now == EPhase::Banner && FadeT < 0 && Round.Wait <= BannerSeconds - RadioIntoBanner && Round.Wait > 1.)
 {
  const bool bIn = S47InvasionArenas::LightOf(A, Round.Wave) == S47InvasionArenas::ELight::Indoor;
  if (bIn != bInside)
  {
   bInside = bIn; FadeT = 0; bMoved = false;
   FadeTo = bIn ? FVector2D(A.InX, A.InZ) : FVector2D(A.X + A.StartDX, A.Z + A.StartDZ); FadeYaw = bIn ? A.InYaw : A.Yaw;
  }
 }
 LastPhase = Now; LastWave = Round.Wave;
}

void FS47InvasionExtras::StepFlash(double Dt)
{
 using namespace S47InvasionExtras;
 Flash.Step(Dt);
 AS47Walker* W = M->Player.Get();
 const APlayerController* PC = W ? Cast<APlayerController>(W->GetController()) : nullptr;
 if (!W || !PC) return;
 // the field camera's own keys (on the pad: the left shoulder; the pad's camera button reloads here)
 bool bPressed = S47Gamepad::Pressed(EKeys::Gamepad_LeftShoulder);
 for (const FKey& K : S47Keys::KeysOf(TEXT("camera"))) if (K.IsValid() && !K.IsGamepadKey() && PC->WasInputKeyJustPressed(K)) bPressed = true;
 // the camera is not raised in INVASION: its key is the flash
 if (M->FieldCamera && M->FieldCamera->bRaised) M->FieldCamera->Raise(false);
 if (!bPressed || LastPhase == S47DevWaves::EPhase::Dead) return;
 if (!Flash.Fire()) { if (M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .2f, .Rate = .8f }); return; }
 bFlashNow = true; FlashEye = FVector2D(W->Pos.X, W->Pos.Z); FlashYaw = W->Yaw; ShotFlash = 1;
 if (M->Audio) { M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .55f, .Rate = 1.3f }); M->Audio->Beep(2600.f, .22f, .025f, 0.f, TEXT("sine")); }
 UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: the flash fired"));
}

void FS47InvasionExtras::StepPost(double Dt)
{
 using namespace S47InvasionExtras;
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 if (bSaro) { StepSaroPower(Dt); return; }
 if (!A.bPost) return;
 AS47Walker* W = M->Player.Get();
 const APlayerController* PC = W ? Cast<APlayerController>(W->GetController()) : nullptr;
 const bool bAt = W && FVector2D::Distance(FVector2D(W->Pos.X, W->Pos.Z), FVector2D(PostAt.X, PostAt.Z)) <= GenReachM + .6;
 const bool bHold = PC && S47Keys::Down(PC, TEXT("use"));
 const double CrankWas = Power.Crank;
 const int32 Turn = Power.Step(Dt, bFoeAtGen, bAt, bHold);
 if (Power.Crank > 0 && CrankWas <= 0 && M->Audio) M->Audio->Sfx(TEXT("engineStart"), FS47Sound{ .Gain = .35f, .Rate = .8f, .At = PostAt + FVector(0, .5, 0), .Dur = float(RestartS) });
 if (Turn < 0)
 {
  if (M->Audio) { M->Audio->Stop(TEXT("invasionGen"), .4f); M->Audio->Sfx(TEXT("thudSoft"), FS47Sound{ .Gain = .6f, .At = PostAt + FVector(0, .5, 0) }); }
  bGenSound = false;
  Say(S47InvasionExtrasLocal::Walkie(S47InvasionExtrasLocal::SayPowerOut), 5);
 }
 else if (Turn > 0)
 {
  Say(S47InvasionExtrasLocal::Walkie(S47InvasionExtrasLocal::SayPowerBack), 4);
 }
 if (Power.bOn && !bGenSound && M->Audio) { FS47Sound O; O.At = PostAt + FVector(0, .5, 0); O.Gain = .32f; O.bLoop = true; M->Audio->LoopSfx(TEXT("invasionGen"), M->Audio->Or(TEXT("obsGenerator"), M->Audio->Recorded(TEXT("generator"), TEXT("engineIdle"))), O); bGenSound = true; }
 if (!Power.bOn && bGenSound && M->Audio) { M->Audio->Stop(TEXT("invasionGen"), .4f); bGenSound = false; }
 // the arena's lamps follow the power (out the step it goes, a stutter as it comes back: StepBoss), the generator's lamp and its smoke
 if (Turn > 0) LampPower = .4;
 else LampPower = Power.bOn ? FMath::Min(1., LampPower + Dt * 1.5) : 0.;
 if (UPointLightComponent* L = GenLamp.Get()) L->SetIntensity(float(Power.bOn ? S47InvasionExtrasLocal::GenCandela : (Power.Crank > 0 ? 40. * (.5 + .5 * FMath::Sin(Fight * 30.)) : 0.)));
 if (UNiagaraComponent* C = GenSmoke.Get())
 {
  S47FxPass::FSmoke S = S47FxPass::Exhaust(Power.bOn ? 1. : 0., S47FxPass::Tier(M));
  if (!Power.bOn) S.Rate = 0;
  if (!C->IsActive() && Power.bOn) C->Activate(true);
  S47FxPass::Apply(C, S47FxPass::SmokeFrame(S));
 }
}

// INVASION-SARO-POWER-20261116: SARO's own power. What the station has is read from the session (HasPower: the mains, or the
// generator carrying it); the sabotage is FS47FreeformWorld::InvasionCut and the start the generator's own Use; the lights, the hum
// and the generator's engine follow through Freeform's own power step as they do in an ordinary night.
void FS47InvasionExtras::StepSaroPower(double Dt)
{
 using namespace S47InvasionExtras;
 FS47FreeformSession* F = M->Freeform.Get();
 FS47FreeformWorld* Fw = F ? F->Field.Get() : nullptr;
 if (!Fw) return;
 AS47Walker* W = M->Player.Get();
 const APlayerController* PC = W ? Cast<APlayerController>(W->GetController()) : nullptr;
 const bool bAt = W && FVector2D::Distance(FVector2D(W->Pos.X, W->Pos.Z), FVector2D(PostAt.X, PostAt.Z)) <= GenReachM + .6;
 const bool bUse = PC && (S47Keys::Pressed(PC, TEXT("use")) || S47Gamepad::Pressed(EKeys::Gamepad_FaceButton_Bottom));
 const bool bWas = Power.bOn;
 switch (SaroPower.Step(Dt, F->HasPowerForReactiveLight(), bFoeAtGen, bAt, bUse))
 {
 case -1:
  Fw->InvasionCut();
  Say(S47InvasionExtrasLocal::Walkie(S47InvasionExtrasLocal::SaySaroOut), 5);
  UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: SARO's generator sabotaged, the station dark"));
  break;
 case 1:
  if (!Fw->InvasionStart() && M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .25f, .Rate = .8f });
  break;
 default:
  if (bUse && bAt && bFoeAtGen && !F->HasPowerForReactiveLight() && M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .25f, .Rate = .8f }); // one of them at it
  break;
 }
 Power.bOn = F->HasPowerForReactiveLight(); Power.Sabotage = SaroPower.Sabotage; Power.Crank = 0;
 if (Power.bOn && !bWas) Say(S47InvasionExtrasLocal::Walkie(S47InvasionExtrasLocal::SaySaroBack), 4);
}

// INVASION-R4-20261116: the wave's light on the station's own lights (FS47SaroPower, as the 02:29 dark and the feeder's outage use
// them): the levels of S47InvasionExtras::SaroMood, the red tint in the emergency light. Every light as it was at the round's end.
void FS47InvasionExtras::StepSaroLight(S47InvasionArenas::ELight L)
{
 using namespace S47InvasionExtras;
 FS47SaroPower* P = IsValid(M->SaroNight) ? M->SaroNight->Power.Get() : nullptr;
 if (!P || !M->Freeform || !M->Web || M->Web->Area() != TEXT("saro")) return;
 const FSaroMood Want = SaroMood(L, MoodK, M->Freeform->HasPowerForReactiveLight());
 const FSaroLights::FDo D = SaroLights.Step(Want, P->Out());
 if (D.bCut) P->Cut();
 if (D.bSet)
 {
  P->SetTint(D.bRed ? SaroRedTint : FLinearColor::White);
  P->Set(D.Inner, D.Sodium);
 }
}

void FS47InvasionExtras::GiveSaroLightsBack()
{
 FS47SaroPower* P = IsValid(M->SaroNight) ? M->SaroNight->Power.Get() : nullptr;
 const bool bHeld = M->Story && M->Story->FeederPowerHeld();
 const S47InvasionExtras::FSaroLights::FDo D = SaroLights.End(bHeld);
 if (!P) return;
 P->SetTint(FLinearColor::White);
 if (D.bRestore) P->Restore();
 else if (D.bSet && P->Out()) P->Set(D.Inner, D.Sodium);
 if (D.bRestore || D.bSet) UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: SARO's lights given back (%s)"), D.bRestore ? TEXT("as they were") : TEXT("to the feeder's emergency level"));
}

// The station's supply back as it stood before the round (the generator, its tank, the feeder's stage and fault), quietly.
bool S47InvasionExtras::FDarkCut::Step(S47DevWaves::EPhase Last, S47DevWaves::EPhase Now, bool bSaro, int32 RoundWave, int32 RadioWave, double Wait, bool bDark)
{
 using S47DevWaves::EPhase;
 if (Last == EPhase::Dead && Now == EPhase::Banner) Wave = 0;
 if (!bSaro || !bDark || Now != EPhase::Banner || RadioWave != RoundWave || Wave == RoundWave || Wait > S47DevWaves::BannerSeconds - RadioIntoBanner - 2.6) return false;
 Wave = RoundWave;
 return true;
}

TArray<S47InvasionExtras::EGiveBack> S47InvasionExtras::GiveBackPlan(bool bTaken, bool bClosing)
{
 if (!bTaken || bClosing) return {};
 return { EGiveBack::Lights, EGiveBack::Supply, EGiveBack::Fault };
}

void FS47InvasionExtras::GiveSaroBack()
{
 const bool bTaken = bSaroTaken;
 bSaroTaken = false;
 using S47InvasionExtras::EGiveBack;
 const TArray<EGiveBack> Plan = S47InvasionExtras::GiveBackPlan(bTaken, IsEngineExitRequested() || !IsValid(M) || !M->Freeform);
 for (const EGiveBack Do : Plan)
 {
  if (Do == EGiveBack::Lights) GiveSaroLightsBack();
  else if (Do == EGiveBack::Supply) { if (FS47FreeformWorld* Fw = M->Freeform->Field.Get()) Fw->InvasionGive(SaroWas); }
  else M->Freeform->SetPowerFaultQuietly(bSaroFaultWas, SaroSkyWas);
 }
 if (Plan.IsEmpty()) return;
 UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: SARO's supply given back as it stood (fault %s, generator %s)"), bSaroFaultWas ? TEXT("yes") : TEXT("no"), SaroWas.bGenerator ? TEXT("running") : TEXT("off"));
}

bool FS47InvasionExtras::Goal(int32 Serial, FVector2D& Out) const
{
 if (!bBegun || !bSaro || !Power.bOn || !S47InvasionExtras::Saboteur(Serial)) return false;
 Out = FVector2D(PostAt.X, PostAt.Z);
 return true;
}

void FS47InvasionExtras::StepBoss(double Dt, S47DevWaves::FRound& Round)
{
 using namespace S47InvasionExtras;
 using namespace S47InvasionExtrasLocal;
 const double K = Boss.bBoss && (Round.Phase == S47DevWaves::EPhase::Fight || Cleared >= 0) ? BossDown(Boss, Fight, Cleared) : 0.;
 if (HudData) HudData->Boss = float(K);
 const bool bCalm = M->Flow && M->Flow->bCalmFlash;
 const FVector2D Over = Flat(Middle) + BossOver(Boss, Fight);
 // high and off to the side when up; at its hover over the arena when down
 const FVector At = FVector(Over.X + 70. * (1. - K), Middle.Y + FMath::Lerp(Boss.HighM, Boss.HoverM, K) + FMath::Sin(Fight * .7) * .5, Over.Y - 70. * (1. - K));
 const FVector AtUE = S47Three::ToUE(At);
 const double BeamK = Smooth((K - .7) / .3);
 if (UStaticMeshComponent* H = Hull.Get())
 {
  H->SetVisibility(K > .002);
  H->SetWorldLocationAndRotation(AtUE, FRotator(FMath::Sin(Fight * .5) * 2. * K, Fight * 9., FMath::Cos(Fight * .4) * 2. * K));
 }
 for (int32 I = 0; I < Rim.Num(); ++I) if (UPointLightComponent* L = Rim[I].Get())
 {
  const double A = Fight * .8 + I * (2. * UE_DOUBLE_PI / Rim.Num());
  L->SetWorldLocation(AtUE + FVector(FMath::Cos(A), FMath::Sin(A), -.05) * CraftWidthM * 48.);
  L->SetIntensity(float((I % 3 == 0 ? 1100. : 1600.) * K * (.55 + .45 * FMath::Sin(Fight * 1.3 + I)) * (bCalm ? .6 : 1.)));
 }
 const double Len = FMath::Max(1., At.Y - Middle.Y);
 if (USpotLightComponent* B = Beam.Get())
 {
  B->SetWorldLocation(AtUE - FVector(0, 0, 80));
  B->SetIntensity(float(S47InvasionExtrasLocal::BossBeamCandela * BeamK));
  B->SetAttenuationRadius(float(Len * 100. + 1500.));
  const float Cone = float(FMath::RadiansToDegrees(FMath::Atan2(Boss.BeamM, Len)));
  B->SetOuterConeAngle(FMath::Max(2.f, Cone * 1.08f)); B->SetInnerConeAngle(FMath::Max(1.f, Cone * .8f));
 }
 if (UNiagaraComponent* U = BeamFx.Get())
 {
  if (K > .002 && !U->IsActive()) U->Activate(true);
  if (U->IsActive())
  {
   U->SetWorldLocation(AtUE - FVector(0, 0, 100));
   S47FxPass::Apply(U, S47FxPass::UfoFrame(CraftWidthM * 45., Len * 100., BeamK, Fight * .9, K, S47FxPass::Tier(M), bCalm));
   if (K <= .002) U->Deactivate();
  }
 }
 // its sound over the arena
 if (M->Audio)
 {
  if (K > .05 && !bCraftSound) { FS47Sound O; O.At = At; O.Gain = .3f; O.Rate = .42f; O.Lp = 700; O.bLoop = true; M->Audio->LoopSfx(TEXT("invasionCraft"), TEXT("alienRadio"), O); bCraftSound = true; }
  else if (K <= .05 && bCraftSound) { M->Audio->Stop(TEXT("invasionCraft"), 1.f); bCraftSound = false; }
 }
 // the beam: it burns and blinds one standing in it
 const AS47Walker* W = M->Player.Get();
 const bool bIn = W && BeamK > .5 && Round.Phase == S47DevWaves::EPhase::Fight && InBeam(FVector2D(W->Pos.X, W->Pos.Z), Over, Boss.BeamM);
 if (HudData) HudData->bInBeam = bIn || (W && BeamK > .5 && InBeam(FVector2D(W->Pos.X, W->Pos.Z), Over, Boss.BeamM + 3.));
 if (bIn)
 {
  if (HurtLeft <= 0 && M->Audio) M->Audio->Gasp();
  HurtLeft += Boss.BurnPerS * Dt;
  const int32 Whole = FMath::FloorToInt(HurtLeft);
  if (Whole > 0) { HurtLeft -= Whole; Hurt(Round, Whole); }
  BlindK = FMath::Min(1., BlindK + Boss.BlindPerS * Dt);
 }
 else { HurtLeft = 0; BlindK = FMath::Max(0., BlindK - Dt / Boss.BlindBackS); }
}

void FS47InvasionExtras::StepBolts(double Dt, S47DevWaves::FRound& Round)
{
 using namespace S47InvasionExtras;
 using namespace S47InvasionExtrasLocal;
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 AS47Walker* W = M->Player.Get();
 if (!A.bStrikes || !W) return;
 const bool bCalm = M->Flow && M->Flow->bCalmFlash;
 const FVector Feet(W->Pos.X, W->FloorY, W->Pos.Z);
 if (Round.Phase == S47DevWaves::EPhase::Fight)
 {
  BoltWait -= Dt;
  if (BoltWait <= 0 && Bolts.Num() < 3)
  {
   BoltWait = BoltGap(FMath::FRand(), bCalm);
   FVector2D C;
   if (FMath::FRand() < BoltNearShare) { const double Ang = Rnd(0, 2 * UE_DOUBLE_PI), R = Rnd(4., 10.); C = Flat(Feet) + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * R; }
   else { const double Ang = Rnd(0, 2 * UE_DOUBLE_PI), R = Rnd(0., 28.); C = Flat(Middle) + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * R; }
   FBolt B; B.At = FVector(C.X, GroundY(C.X, C.Y, Feet.Y), C.Y); B.Warn = BoltWarnS;
   // the warning: a cold glow on the ground there, and a buzz that rises
   B.Glow = Lamp(S47Three::ToUE(B.At + FVector(0, .3, 0)), 0, FLinearColor(.5f, .7f, 1.f), 700, false);
   if (M->Audio) M->Audio->Beep(110.f, float(BoltWarnS), .035f, 0.f, TEXT("sawtooth"));
   Bolts.Add(B);
  }
 }
 double Lit = 0; FVector LitAt = Feet; bool bNear = false;
 for (int32 I = Bolts.Num() - 1; I >= 0; --I)
 {
  FBolt& B = Bolts[I];
  if (!B.bStruck)
  {
   B.Warn -= Dt;
   const double Into = 1. - FMath::Clamp(B.Warn / BoltWarnS, 0., 1.);
   if (UPointLightComponent* G = B.Glow.Get()) G->SetIntensity(float(900. * Into * Into));
   if (FVector2D::Distance(Flat(B.At), Flat(Feet)) <= BoltHurtM + 1.) bNear = true;
   if (B.Warn > 0) continue;
   // the strike
   B.bStruck = true; B.Life = .75;
   const double Dist = FVector::Dist(B.At, Feet);
   for (const TWeakObjectPtr<UNiagaraComponent>& P : BoltPool)
   {
    UNiagaraComponent* C = P.Get();
    if (!C || Bolts.ContainsByPredicate([C](const FBolt& O) { return O.Fx.Get() == C; })) continue;
    const FVector Top = B.At + FVector(Rnd(-50, 50), 900, Rnd(-50, 50));
    C->SetWorldLocation(S47Three::ToUE(B.At));
    S47FxPass::Apply(C, S47FxPass::StrikeStart(S47Three::ToUE(Top) - S47Three::ToUE(B.At), FMath::Rand(), 3, 1.1, S47FxPass::Tier(M), bCalm));
    S47FxPass::Apply(C, S47FxPass::StrikeFrame(1, S47FxPass::StrikeWidthCm(Dist, 1)));
    C->Activate(true);
    B.Fx = C;
    break;
   }
   if (M->Audio && M->Audio->Ctx.IsValid())
   {
    TWeakObjectPtr<US47Audio> Au = M->Audio.Get();
    const float Strength = float(FMath::Clamp(S47StrikeField::ThunderLoud(Dist), .35, 1.));
    M->Audio->Ctx->SetTimeout(S47StrikeField::ThunderDelay(Dist) + .03, [Au, Strength] { if (Au.IsValid()) Au->Thunder(Strength); });
   }
   StruckNow.Add(B.At);
   if (FVector2D::Distance(Flat(B.At), Flat(Feet)) <= BoltHurtM)
   {
    Hurt(Round, BoltDamage);
    if (W->bHeadMotion) W->Shake = FMath::Max(W->Shake, 1.);
    if (M->Audio) M->Audio->Gasp();
   }
   BoltFlash = 1;
   if (UPointLightComponent* G = B.Glow.Get()) G->SetIntensity(0);
   UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: a strike %.1f m from the player"), Dist);
  }
  B.Life -= Dt;
  const double T = 1. - FMath::Clamp(B.Life / .75, 0., 1.);
  const double Flick = T < .12 ? 1. : T < .22 ? .25 : T < .34 ? .9 : T < .45 ? .2 : T < .6 ? .6 * (1. - (T - .45) / .15) : 0.;
  if (UNiagaraComponent* C = B.Fx.Get()) S47FxPass::Apply(C, S47FxPass::StrikeFrame(Flick, S47FxPass::StrikeWidthCm(FVector::Dist(B.At, Feet), Flick)));
  if (Flick > Lit) { Lit = Flick; LitAt = B.At + FVector(0, 30, 0); }
  if (B.Life <= 0)
  {
   if (UNiagaraComponent* C = B.Fx.Get()) C->Deactivate();
   if (UPointLightComponent* G = B.Glow.Get()) { Parts.Remove(G); G->DestroyComponent(); }
   Bolts.RemoveAt(I);
  }
 }
 const double Shown = Lit * (bCalm ? .35 : 1.);
 if (UPointLightComponent* L = BoltLight.Get()) { L->SetWorldLocation(S47Three::ToUE(LitAt)); L->SetIntensity(float(3.0e7 * Shown)); }
 if (Shown > FS47Sky::InvasionFlash) { FS47Sky::InvasionFlash = Shown * .8; FS47Sky::InvasionFlashDir = (LitAt - Feet).GetSafeNormal(); }
 if (HudData) HudData->bBoltNear = bNear;
}

void FS47InvasionExtras::StepSlow(double RealDt)
{
 using namespace S47InvasionExtras;
 if (SlowT < 0) return;
 SlowT += RealDt;
 if (SlowT >= SlowSeconds()) { SlowT = -1; SetDilation(1.); return; }
 SetDilation(SlowK(SlowT));
}

void FS47InvasionExtras::WriteHud(double Dt)
{
 using namespace S47InvasionExtras;
 const float D = float(Dt);
 ShotFlash = FMath::Max(0., ShotFlash - Dt / (M->Flow && M->Flow->bCalmFlash ? .5 : .18));
 BoltFlash = FMath::Max(0., BoltFlash - Dt / .5);
 BurnK = FMath::Max(0., BurnK - Dt / .6);
 if (UPointLightComponent* L = FlashLight.Get(); L && M->Player)
 {
  const FVector Ahead = FVector(-FMath::Sin(M->Player->Yaw), 0, -FMath::Cos(M->Player->Yaw));
  L->SetWorldLocation(M->Player->EyeUE() + S47Three::DirToUE(Ahead) * 60.);
  L->SetIntensity(float((M->Flow && M->Flow->bCalmFlash ? S47InvasionExtrasLocal::FlashCalmCandela : S47InvasionExtrasLocal::FlashCandela) * ShotFlash * ShotFlash));
 }
 if (!HudData) return;
 FS47InvasionExtrasHud& H = *HudData;
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 const AS47Walker* W = M->Player.Get();
 H.bOn = true; H.bPost = A.bPost; H.bSaro = bSaro; H.bPower = Power.bOn; H.bFight = LastPhase == S47DevWaves::EPhase::Fight; H.bCalm = M->Flow && M->Flow->bCalmFlash;
 H.bNearGen = W && FVector2D::Distance(FVector2D(W->Pos.X, W->Pos.Z), FVector2D(PostAt.X, PostAt.Z)) <= GenReachM + .6;
 H.FlashReady = float(Flash.Ready()); H.Crank = float(Power.Crank / RestartS); H.Blind = float(BlindK); H.Burn = float(BurnK); H.Shot = float(ShotFlash); H.Bolt = float(BoltFlash);
 H.Pulse = .5f + .5f * FMath::Sin(float(FPlatformTime::Seconds()) * 5.f);
 RadioLeft = FMath::Max(0., RadioLeft - Dt);
 H.Radio = RadioText; H.RadioK = float(FMath::Clamp(RadioLeft / .6, 0., 1.));
 // INVASION-R3: the list and the letters wait while the player is taken (the card comes after it)
 H.bDead = LastPhase == S47DevWaves::EPhase::Dead && !bHoldCard; H.bEntering = bEntering; H.Slot = Initials.Slot; H.Place = Place; H.Letters = Initials.Text();
 H.List = H.bDead ? S47InvasionArenas::TopText(Arena, bEntering ? 0 : Place) : FString();
 (void)D;
}

void FS47InvasionExtras::Step(double Dt, S47DevWaves::FRound& Round)
{
 if (!bBegun || !M || !M->Player) return;
 const double Real = FMath::Clamp(double(FApp::GetDeltaTime()), 0., .1);
 bFlashNow = false; StruckNow.Reset();
 bFoeAtGen = bFoeAtGenNext; bFoeAtGenNext = false;
 StepWave(Round);
 if (Round.Phase == S47DevWaves::EPhase::Fight) Fight += Dt;
 if (Cleared >= 0) { Cleared += Dt; if (Cleared > Boss.UpS + .5) { Cleared = -1; Boss = S47InvasionExtras::FBossPlan(); } }
 StepFlash(Dt);
 if (SneakRunPtr) SneakRunPtr->Step(Dt); // INV-SNEAK-20261202: the player's feet, the heartbeat
 StepPost(Dt);
 StepBoss(Dt, Round);
 StepBolts(Dt, Round);
 StepLight(Dt, Round);
 StepEntry(Round, Real);
 StepFade(Real);
 StepSlow(Real);
 WriteHud(Real);
}

FString FS47InvasionExtras::CardTail() const
{
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 if (bEntering && Place > 0) return FString::Printf(TEXT("   /   NUMBER %d AT %s: YOUR LETTERS BELOW"), Place, A.Label);
 if (Place > 0) return FString::Printf(TEXT("   /   NUMBER %d AT %s"), Place, A.Label);
 if (bNewBest) return FString::Printf(TEXT("   /   NEW BEST AT %s"), A.Label);
 if (BestWaveWas > 0) return FString::Printf(TEXT("   /   BEST HERE: WAVE %d, %d"), BestWaveWas, BestScoreWas);
 return FString();
}

void FS47InvasionExtras::End(int32 Wave, int32 Score)
{
 if (bRecorded || Wave <= 0) return;
 bRecorded = true;
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 S47InvasionArenas::FRecords& R = S47InvasionArenas::Records();
 bool bWave = false, bScore = false;
 Place = R.Add(A.Id, Wave, Score, bEntering ? Initials.Text() : R.LastWho, S47InvasionArenas::Stamp(FDateTime::Now()), bWave, bScore);
 R.Chosen = A.Id;
 bNewBest = bWave || bScore;
 S47InvasionArenas::SaveRecords(R);
 UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION record at %s: wave %d, score %d, place %d%s"), A.Label, Wave, Score, Place, bNewBest ? TEXT(" (a new best)") : TEXT(""));
}

void FS47InvasionExtras::BeginEntry(int32 Wave, int32 Score)
{
 const S47InvasionArenas::FArenaDef& A = S47InvasionArenas::At(Arena);
 S47InvasionArenas::FRecords& R = S47InvasionArenas::Records();
 const int32 At = bRecorded ? 0 : R.PlaceFor(A.Id, Score);
 if (At <= 0) { End(Wave, Score); return; }
 // on the list: the card waits for three letters (the last ones used to begin with)
 bEntering = true; Place = At; PendingWave = Wave; PendingScore = Score; EnterLeft = 40;
 Initials.From(R.LastWho);
 if (M && M->Audio) M->Audio->Sfx(TEXT("switch"), FS47Sound{ .Gain = .5f });
}

void FS47InvasionExtras::Confirm()
{
 if (!bEntering) return;
 End(PendingWave, PendingScore);
 bEntering = false;
 if (M && M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .5f });
}

void FS47InvasionExtras::StepEntry(S47DevWaves::FRound& Round, double RealDt)
{
 if (!bEntering || bHoldCard) return; // (INVASION-R3: not while the player is being taken; the letters come with the card)
 // the card waits while the letters are put in (a long while left alone keeps what is there)
 if (Round.Phase == S47DevWaves::EPhase::Dead) Round.Wait = FMath::Max(Round.Wait, 1.5);
 EnterLeft -= RealDt;
 if (EnterLeft <= 0) { Confirm(); return; }
 AS47Walker* W = M ? M->Player.Get() : nullptr;
 const APlayerController* PC = W ? Cast<APlayerController>(W->GetController()) : nullptr;
 if (!PC) return;
 const auto Hit = [PC](std::initializer_list<FKey> Keys) { for (const FKey& K : Keys) if (K.IsGamepadKey() ? S47Gamepad::Pressed(K) : PC->WasInputKeyJustPressed(K)) return true; return false; };
 int32 Turn = 0, Move = 0;
 if (Hit({ EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up })) Turn = 1;
 if (Hit({ EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down })) Turn = -1;
 if (Hit({ EKeys::Right, EKeys::D, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right })) Move = 1;
 if (Hit({ EKeys::Left, EKeys::A, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left })) Move = -1;
 // a letter key types itself where the mark is, and moves on
 for (TCHAR C = 'A'; C <= 'Z'; ++C)
 {
  if (C == 'W' || C == 'A' || C == 'S' || C == 'D' || C == 'E') continue; // (those turn, move and keep)
  const FKey K(FName(*FString::Chr(C)));
  if (PC->WasInputKeyJustPressed(K)) { Initials.L[Initials.Slot] = C; Initials.Move(1); EnterLeft = 40; }
 }
 if (Turn) { Initials.Turn(Turn); EnterLeft = 40; if (M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .25f, .Rate = 1.4f }); }
 if (Move) { Initials.Move(Move); EnterLeft = 40; }
 bool bDone = Hit({ EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom });
 for (const FKey& K : S47Keys::KeysOf(TEXT("use"))) if (K.IsValid() && !K.IsGamepadKey() && PC->WasInputKeyJustPressed(K)) bDone = true;
 if (bDone) Confirm();
}

void FS47InvasionExtras::StepLight(double Dt, const S47DevWaves::FRound& Round)
{
 using namespace S47InvasionArenas;
 using namespace S47InvasionExtrasLocal;
 const FArenaDef& A = At(Arena);
 const ELight L = LightOf(A, FMath::Max(1, Round.Wave));
 const bool bCalm = M->Flow && M->Flow->bCalmFlash;
 if (L != LightNow) { LightNow = L; MoodT = 0; UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: wave %d's light: %s"), Round.Wave, LightName(L)); }
 MoodT += Dt;
 // the lamps (and the power's say over them: no power, no lamp): out in the dark, failing in the flicker, a slow red turn in the emergency light
 MoodK = L == ELight::Dark ? 0. : L == ELight::Flicker ? FlickerK(MoodT, uint32(Round.Wave * 31 + Arena), bCalm) : L == ELight::Red ? .55 + .45 * FMath::Sin(MoodT * 2.2) : 1.;
 bMoodRed = L == ELight::Red;
 for (const FLampRef& R : ArenaLamps) if (UPointLightComponent* P = R.L.Get())
 {
  P->SetIntensity(float(R.Candela * MoodK * (A.bPost ? LampPower : 1.)));
  P->SetLightColor(bMoodRed ? FLinearColor(1.f, .06f, .03f) : R.Colour);
 }
 // INVASION-R4: at the SARO yard the station's own lights carry the wave's light
 if (bSaro) StepSaroLight(L);
 // the night: not lifted at all in the dark one, less in the red
 if (L == ELight::Dark) FS47Sky::InvasionLift = 1;
 else if (L == ELight::Red) FS47Sky::InvasionLift = FMath::Max(1., FS47Sky::InvasionLift * .6);
 // inside: the craft's flood stands out over the yard and sweeps through the windows
 USpotLightComponent* F = Flood.Get();
 if (!F) return;
 const bool bFlood = L == ELight::Indoor && bInside && FadeT < 0 && Round.Phase != S47DevWaves::EPhase::Dead && Round.Phase != S47DevWaves::EPhase::Off;
 const FVector In(A.InX, GroundY(A.InX, A.InZ, Middle.Y), A.InZ);
 const FVector From = In + FVector(A.FloodDX, A.FloodUp, A.FloodDZ);
 const FVector Aim = In + FVector(FMath::Sin(MoodT * .45) * 5., 1.1 + FMath::Sin(MoodT * .23) * .6, FMath::Sin(MoodT * .31 + 1.) * 3.);
 const FVector DirUE = (S47Three::ToUE(Aim) - S47Three::ToUE(From)).GetSafeNormal();
 const double K = bFlood ? Smooth(MoodT / 2.) : 0.;
 F->SetWorldLocationAndRotation(S47Three::ToUE(From), DirUE.Rotation());
 F->SetIntensity(float(FloodCandela * K));
 if (UNiagaraComponent* D = FloodDust.Get())
 {
  if (K > .01)
  {
   const double Len = FVector::Dist(From, Aim) * 100. + 600.;
   D->SetWorldLocationAndRotation(S47Three::ToUE(From), DirUE.Rotation());
   S47FxPass::Apply(D, S47FxPass::BeamFrame(Len, Len * FMath::Tan(FMath::DegreesToRadians(FloodConeDeg)), K, 0., FVector(20, 10, 0), S47FxPass::Tier(M), FLinearColor(.82f, .92f, 1.f)));
   if (!D->IsActive()) D->Activate(true);
  }
  else if (D->IsActive()) { S47FxPass::Apply(D, S47FxPass::BeamFrame(1400, 500, 0, 0, FVector::ZeroVector, S47FxPass::ETier::High, FLinearColor::Black)); D->Deactivate(); }
 }
 // the craft itself out there (not in a boss wave: that one is its own)
 if (UStaticMeshComponent* H = Hull.Get(); H && !Boss.bBoss)
 {
  H->SetVisibility(K > .01);
  if (K > .01) H->SetWorldLocationAndRotation(S47Three::ToUE(From + FVector(0, 2.5, 0)), FRotator(0, MoodT * 9., 0));
 }
 // looking into it blinds a little
 if (K > .5 && M->Player)
 {
  const FVector ToEye = (M->Player->EyeUE() - S47Three::ToUE(From)).GetSafeNormal();
  if (FVector::DotProduct(ToEye, DirUE) > FMath::Cos(FMath::DegreesToRadians(FloodConeDeg))) BlindK = FMath::Min(.7, BlindK + Dt * .9);
 }
}

void FS47InvasionExtras::StepFade(double RealDt)
{
 if (FadeT < 0) { if (HudData) HudData->Fade = 0; return; }
 FadeT += RealDt;
 const double K = FadeT < .35 ? FadeT / .35 : FadeT < .6 ? 1. : 1. - (FadeT - .6) / .35;
 if (FadeT >= .35 && !bMoved && M->Player)
 {
  bMoved = true;
  M->Player->Place(FadeTo.X, FadeTo.Y, FadeYaw);
  UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION: the player put %s (%.1f %.1f)"), bInside ? TEXT("inside") : TEXT("out at the start"), FadeTo.X, FadeTo.Y);
 }
 if (HudData) HudData->Fade = float(FMath::Clamp(K, 0., 1.));
 if (FadeT >= .95) FadeT = -1;
}

void FS47InvasionExtras::Stop()
{
 if (!bBegun) return;
 if (bEntering) Confirm();
 bBegun = false;
 if (bDilated && !IsEngineExitRequested()) SetDilation(1.);
 bDilated = false; SlowT = -1;
 GiveSaroBack();
 if (M && IsValid(M->Audio) && !IsEngineExitRequested()) { M->Audio->Stop(TEXT("invasionGen"), .3f); M->Audio->Stop(TEXT("invasionCraft"), .3f); }
 for (int32 I = Parts.Num() - 1; I >= 0; --I) if (USceneComponent* C = Parts[I].Get()) C->DestroyComponent();
 Parts.Reset(); Rim.Reset(); BoltPool.Reset(); Bolts.Reset();
 if (Hud && !IsEngineExitRequested() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
 Hud.Reset(); HudData.Reset(); Set.Reset(); SneakRunPtr.Reset();
 UE_LOG(LogS47InvasionExtras, Display, TEXT("S47: INVASION extras: over"));
}

void FS47InvasionExtras::AddEntries(FS47DevEvents& E, const TCHAR* Group, US47Main* InM)
{
 TWeakObjectPtr<US47Main> Main = InM;
 E.AddFreeform(Group, TEXT("INVASION: next arena"),
  TEXT("Turns to the next arena for the next round (SARO yard, Caliche street, the Alderete farm, Tafoya Flat with its lightning); the title's ARENA line does the same. Kept with INVASION's records."),
  [Main]
  {
   S47InvasionArenas::Cycle(1);
   if (Main.IsValid() && Main->UI) Main->UI->Toast(TEXT("INVASION arena: ") + S47InvasionArenas::MenuLine().Replace(TEXT("   ‹ ›"), TEXT("")), 3);
  });
}

// ---------- the rules, held by -S47SelfTest ----------

bool FS47InvasionExtras::SelfTest(TArray<FString>& Lines)
{
 using namespace S47InvasionExtras;
 bool bOk = S47InvasionArenas::SelfTest(Lines);
 bOk &= S47InvasionSneak::SelfTest(Lines); // INV-SNEAK-20261202
 const auto Check = [&](bool bGood, const FString& What) { Lines.Add(FString::Printf(TEXT("%s invasionExtras: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
 // MENU-CLICK-20261116: its HUD covers the viewport; it must let every click through to what is under it
 if (FSlateApplication::IsInitialized())
 {
  const TSharedRef<S47InvasionExtrasLocal::SS47InvasionExtrasHud> H = SNew(S47InvasionExtrasLocal::SS47InvasionExtrasHud).Source(MakeShared<FS47InvasionExtrasHud>());
  Check(!H->GetVisibility().IsHitTestVisible(), TEXT("the extras' HUD over the viewport takes no clicks (HitTestInvisible)"));
 }
 // the boss wave: every fifth, the craft down over some seconds and up again once the wave is down, part of the wave under the beam
 {
  const FBossPlan P = BossPlan(5), No = BossPlan(4);
  bool bDown = true; double Was = -1;
  for (double T = 0; T <= P.DownS + 1; T += .25) { const double K = BossDown(P, T, -1); bDown &= K >= Was - 1e-9; Was = K; }
  const bool bEnds = BossDown(P, 0, -1) == 0 && FMath::IsNearlyEqual(BossDown(P, P.DownS, -1), 1.) && FMath::IsNearlyEqual(BossDown(P, 30, 0), 1.) && BossDown(P, 30, P.UpS) == 0 && BossDown(No, 10, -1) == 0;
  bool bOrbit = true;
  for (double T = 0; T < P.OrbitS; T += 3) bOrbit &= FMath::IsNearlyEqual(BossOver(P, T).Size(), P.OrbitM, 1e-6);
  Check(IsBoss(5) && IsBoss(10) && !IsBoss(4) && !IsBoss(6) && !IsBoss(0) && P.bBoss && !No.bBoss && bDown && bEnds && bOrbit && P.Under > 0 && P.Under < S47DevWaves::WaveSize(5) && No.Under == 0
   && P.BeamM * 2 < P.OrbitM && P.BurnPerS > 0 && P.BlindPerS > 0,
   FString::Printf(TEXT("every fifth wave a craft comes down over %.1f s, its beam (%.1f m) moves round the middle so it can be kept out of, %d of the wave come out under it, and it goes up once the wave is down"), P.DownS, P.BeamM, P.Under));
 }
 // the radio says the edge the wave comes over
 {
  bool bSaid = true;
  for (const S47InvasionArenas::FArenaDef& A : S47InvasionArenas::All()) for (int32 Wave = 1; Wave <= 10; ++Wave)
  {
   const S47InvasionArenas::EEdge E = S47InvasionArenas::WaveEdge(A, Wave);
   const FString Line = RadioLine(A, Wave, S47DevWaves::WaveSize(Wave));
   const FVector2D P = S47InvasionArenas::GatePoint(A, E, Wave);
   bSaid &= Line.StartsWith(TEXT("WALKIE 1, SARO: ")) && Line.Contains(FString(S47InvasionArenas::EdgeWord(E)) + (IsBoss(Wave) ? TEXT(",") : TEXT(".")))
    && S47InvasionArenas::EdgeOf(P.X - A.X, P.Y - A.Z) == E && (IsBoss(Wave) ? Line.Contains(TEXT("light")) : Line.Contains(FString::Printf(TEXT("%d of them"), S47DevWaves::WaveSize(Wave))));
  }
  const S47InvasionArenas::FArenaDef& Saro = S47InvasionArenas::At(0);
  Check(bSaid && RadioLine(Saro, 1, 6).Contains(TEXT("Contact")), TEXT("the walkie names the edge each wave comes over (and the wave does come over it), how many, and the light in a boss wave"));
 }
 // the flash: a cone ahead, longer when near, a rest between
 {
  const FVector2D Eye(0, 0);
  const auto Off = [](double Deg, double R) { const double A = FMath::DegreesToRadians(Deg); return FVector2D(FMath::Sin(A) * R, -FMath::Cos(A) * R); }; // Deg clockwise from north
  FFlash F;
  const bool bFire = F.Fire() && !F.Fire() && F.Ready() < .01;
  F.Step(FlashCoolS * .5); const bool bHalf = FMath::IsNearlyEqual(F.Ready(), .5) && !F.Fire();
  F.Step(FlashCoolS * .5 + .01); const bool bAgain = F.Fire();
  Check(FlashDaze(Eye, 0, FVector2D(0, -8)) > 0 && FlashDaze(Eye, 0, FVector2D(0, 8)) == 0 && FlashDaze(Eye, 0, Off(FlashHalfDeg - 3, 8)) > 0 && FlashDaze(Eye, 0, Off(FlashHalfDeg + 3, 8)) == 0
   && FlashDaze(Eye, 0, FVector2D(0, -(FlashRangeM + .5))) == 0 && FlashDaze(Eye, 0, FVector2D(0, -2)) > FlashDaze(Eye, 0, FVector2D(0, -14))
   && FlashDaze(Eye, UE_DOUBLE_PI * .5, FVector2D(-8, 0)) > 0 && FlashDaze(Eye, UE_DOUBLE_PI * .5, FVector2D(8, 0)) == 0 && bFire && bHalf && bAgain,
   FString::Printf(TEXT("the flash holds what stands in a %.0f-degree cone ahead out to %.0f m (longer when near), then rests %.0f s"), FlashHalfDeg * 2, FlashRangeM, FlashCoolS));
 }
 // slow motion: .3 at once, back to whole over about a second, never faster than whole
 {
  bool bUp = true; double Was = 0;
  for (double T = 0; T <= SlowSeconds() + .2; T += .02) { const double K = SlowK(T); bUp &= K >= Was - 1e-9 && K >= SlowLow - 1e-9 && K <= 1.; Was = K; }
  Check(bUp && FMath::IsNearlyEqual(SlowK(0), SlowLow) && FMath::IsNearlyEqual(SlowK(SlowHold * .5), SlowLow) && SlowK(SlowHold + SlowRamp * .5) > .5 && SlowK(SlowHold + SlowRamp * .5) < .8
   && SlowK(SlowSeconds()) == 1 && SlowK(-1) == 1 && SlowSeconds() > .9 && SlowSeconds() < 1.4,
   TEXT("the last one of a wave down: the world at .3 of its pace, back to whole over about a second"));
 }
 // the post: one at the generator puts the lights out; Use held there starts it again, never with one of them at it
 {
  FPower P;
  int32 Turn = 0;
  for (double T = 0; T < SabotageS * .5; T += .1) Turn += P.Step(.1, true, false, false);
  const bool bHolds = P.bOn && Turn == 0;
  for (double T = 0; T < SabotageS; T += .1) Turn += P.Step(.1, true, false, false);
  const bool bOut = !P.bOn && Turn == -1;
  for (double T = 0; T < RestartS + 1; T += .1) P.Step(.1, true, true, true);
  const bool bHeld = !P.bOn;
  for (double T = 0; T < RestartS * .5; T += .1) P.Step(.1, false, true, true);
  P.Step(1., false, true, false);
  const bool bLetGo = !P.bOn && P.Crank < RestartS * .5;
  Turn = 0; for (double T = 0; T < RestartS + .2; T += .1) Turn += P.Step(.1, false, true, true);
  Check(bHolds && bOut && bHeld && bLetGo && P.bOn && Turn == 1,
   FString::Printf(TEXT("away from SARO: one at the stand-in generator %.1f s puts the arena's lights out; Use held there %.1f s starts it again, not while one of them stands at it; the arena's lamps follow the power"), SabotageS, RestartS));
 }
 // INVASION-SARO-POWER: at SARO the station's own power: one at the real generator takes it, the generator's own Use (a press) asks
 // for it back, never with one of them at it; a quarter of each wave makes for the generator
 {
  FSaroPower P;
  int32 Cut = 0, Ask = 0;
  for (double T = 0; T < SabotageS * .5; T += .1) Cut += P.Step(.1, true, true, false, false);
  const bool bHolds = Cut == 0;
  for (double T = 0; T < SabotageS; T += .1) Cut += P.Step(.1, true, true, false, false);
  const bool bTaken = Cut == -1;
  Ask += P.Step(.1, false, true, true, true);
  const bool bBlocked = Ask == 0;
  Ask += P.Step(.1, false, false, true, false);
  const bool bNeedsUse = Ask == 0;
  Ask += P.Step(.1, false, false, true, true);
  const bool bStarts = Ask == 1 && P.Step(.1, true, false, true, true) == 0;
  int32 Sab = 0; for (int32 I = 0; I < 40; ++I) Sab += Saboteur(I);
  const S47InvasionArenas::FArenaDef& Saro = S47InvasionArenas::At(0);
  Check(bHolds && bTaken && bBlocked && bNeedsUse && bStarts && Sab == 10 && Saro.bSaroPower && Saro.Lamps.Num() == 0,
   TEXT("at the SARO yard: one at SARO's own generator puts the station's power out; the generator's Use there starts it again, not while one of them stands at it; a quarter of each wave makes for it; no stand-in lamps or post"));
 }
 // INVASION-R4-20261116: the waves' light on SARO's own lamps (FS47SaroPower), and every one of them given back at the end
 {
  using S47InvasionArenas::ELight;
  bool bRange = true, bMasts = true;
  for (int32 Li = 0; Li < int32(ELight::Num); ++Li) for (int32 Pw = 0; Pw < 2; ++Pw) for (int32 Ki = 0; Ki <= 4; ++Ki)
  {
   const FSaroMood O = SaroMood(ELight(Li), Ki * .25, Pw == 1);
   bRange &= O.Inner >= 0 && O.Inner <= 1 && O.Sodium >= 0; bMasts &= O.Sodium <= SaroMostSodium + 1e-9;
  }
  const FSaroMood Night = SaroMood(ELight::Night, 1, true), NightOut = SaroMood(ELight::Night, 1, false), Dark = SaroMood(ELight::Dark, 0, false),
   DarkGen = SaroMood(ELight::Dark, 0, true), Red = SaroMood(ELight::Red, 1, true), RedOut = SaroMood(ELight::Red, 1, false), In = SaroMood(ELight::Indoor, 1, true);
  const bool bLevels = Night.Inner == 1 && !Night.bRed && Night.Sodium < 1 && FMath::IsNearlyEqual(NightOut.Inner, SaroBattery) && NightOut.Sodium == 0
   && Dark.Inner == 0 && Dark.Sodium == 0 && DarkGen.Inner > 0 && DarkGen.Inner < .5 && Red.bRed && RedOut.bRed && Red.Inner > 0 && Red.Inner < .5
   && In.Inner < .5 && In.Sodium < .1 && !In.bRed && SaroRedTint.R > .9f && SaroRedTint.G < .1f && SaroRedTint.B < .1f;
  // the flicker on the real lamps: the tubes go out and strike again, set only on a change and never more than three times a second
  FSaroLights Lights; int32 Sets = 0, Changes = 0; bool bOut = false, bLit = false, bTubeOut = false, bTubeOn = false; double Was = -1;
  for (int32 F = 0; F < 600; ++F)
  {
   const double T = F / 60.;
   const FSaroMood O = SaroMood(ELight::Flicker, S47InvasionArenas::FlickerK(T, 7, false), true);
   const FSaroLights::FDo D = Lights.Step(O, F > 0);
   Sets += D.bSet && F > 0; Changes += Was >= 0 && O.Inner != Was; Was = O.Inner;
   bOut |= O.Inner == 0; bLit |= O.Inner == 1; bTubeOut |= O.Inner <= .5; bTubeOn |= O.Inner > .5;
  }
  // taken (a snapshot of the station as lit) the first step only; cut afresh when the feeder's return gave them back under it; at
  // the end restored, or left at the feeder's own emergency level, untinted, when the feeder holds them (its return restores them)
  FSaroLights Run;
  const FSaroLights::FDo First = Run.Step(Night, false), Again = Run.Step(Night, true), Back = Run.Step(Night, false);
  const FSaroLights::FDo EndFree = Run.End(false), EndTwice = Run.End(false);
  FSaroLights Held; const FSaroLights::FDo HeldFirst = Held.Step(RedOut, true); const FSaroLights::FDo EndHeld = Held.End(true);
  const bool bGive = First.bCut && First.bSet && !Again.bCut && !Again.bSet && Back.bCut && Back.bSet && EndFree.bRestore && !EndTwice.bRestore && !EndTwice.bSet
   && !HeldFirst.bCut && HeldFirst.bSet && HeldFirst.bRed && !EndHeld.bRestore && EndHeld.bSet && FMath::IsNearlyEqual(EndHeld.Inner, SaroBattery) && EndHeld.Sodium == 0 && !EndHeld.bRed;
  Check(bRange && bMasts && bLevels && Sets <= 30 && Changes <= 30 && bOut && bLit && bTubeOut && bTubeOn && bGive,
   FString::Printf(TEXT("at the SARO yard the waves' light is on SARO's own lamps: the dark one with the feeder out (%.2f inside on the generator), the flicker's tubes out and back (%d changes in 10 s), the emergency light red (%.2f), inside the room near dark (%.2f), the yard's sodium never over %.2f; given back as they were at the end, or to the feeder's %.2f while it holds them"),
    DarkGen.Inner, Changes, Red.Inner, In.Inner, SaroMostSodium, SaroBattery));
 }
 // LOOP-R3C-20261116: the dark wave's feeder cut in a second round too, once a wave, and SARO given back lights first
 {
  using S47DevWaves::EPhase;
  const double Called = S47DevWaves::BannerSeconds - RadioIntoBanner, After = Called - 3.;
  FDarkCut Cut; int32 Cuts = 0;
  // round one: wave 3 dark, called, and the moment after the call; twice in a wave would be one cut
  const bool bEarly = Cut.Step(EPhase::Fight, EPhase::Banner, true, 3, 3, Called, true);
  Cuts += Cut.Step(EPhase::Banner, EPhase::Banner, true, 3, 3, After, true);
  Cuts += Cut.Step(EPhase::Banner, EPhase::Banner, true, 3, 3, After - .1, true);
  Cut.Step(EPhase::Banner, EPhase::Fight, true, 3, 3, 0, true); Cut.Step(EPhase::Fight, EPhase::Dead, true, 3, 3, 0, true);
  // a new round after the card: up to wave 3 again, which is dark again
  Cut.Step(EPhase::Dead, EPhase::Banner, true, 1, 0, S47DevWaves::BannerSeconds, false);
  const bool bNotCalled = Cut.Step(EPhase::Banner, EPhase::Banner, true, 3, 2, After, true);
  const int32 Before = Cuts;
  Cuts += Cut.Step(EPhase::Banner, EPhase::Banner, true, 3, 3, After, true);
  FDarkCut Elsewhere; const bool bOff = Elsewhere.Step(EPhase::Fight, EPhase::Banner, false, 3, 3, After, true) || Elsewhere.Step(EPhase::Fight, EPhase::Banner, true, 2, 2, After, false);
  const TArray<EGiveBack> Plan = GiveBackPlan(true, false);
  const bool bOrder = Plan.Num() == 3 && Plan[0] == EGiveBack::Lights && Plan[1] == EGiveBack::Supply && Plan[2] == EGiveBack::Fault
   && GiveBackPlan(false, false).IsEmpty() && GiveBackPlan(true, true).IsEmpty();
  Check(!bEarly && Before == 1 && !bNotCalled && Cuts == 2 && !bOff && bOrder,
   FString::Printf(TEXT("a dark wave at SARO cuts the feeder once, a moment after its call, and again in a new round (%d cuts in two rounds); elsewhere or on another light, not; at the end the lights, then the supply, then the fault are given back, once"), Cuts));
 }
 // INVASION-R4 (Tom: «ALT for lyse»): no light of INVASION's own washes the night out
 {
  using namespace S47InvasionExtrasLocal;
  bool bLamps = true; double Most = 0;
  for (const S47InvasionArenas::FArenaDef& A : S47InvasionArenas::All()) for (const S47InvasionArenas::FLamp& L : A.Lamps) { bLamps &= L.Candela <= S47InvasionArenas::LampMostCandela; Most = FMath::Max(Most, L.Candela); }
  Check(bLamps && S47InvasionArenas::LampReachM <= 25 && FloodCandela <= 80000 && FloodReachCm <= 5000 && FlashCandela <= 30000 && FlashCalmCandela < FlashCandela && BossBeamCandela <= 30000,
   FString::Printf(TEXT("no light of INVASION's washes the night out: arena lamps at most %.0f cd reaching %.0f m, the craft's flood %.0f cd, the flash %.0f cd, the boss's beam %.0f cd"),
    Most, S47InvasionArenas::LampReachM, FloodCandela, FlashCandela, BossBeamCandela));
 }
 // the lightning: warned first, rarer with Calm flashes, hurts only the one standing near
 Check(BoltWarnS >= 1. && BoltHurtM < BoltDazeM && BoltGap(0, false) >= 3.5 && BoltGap(1, false) <= 8.5 && BoltGap(0, true) > BoltGap(1, false) && BoltDamage < S47DevWaves::StartHealth / 2
  && S47StrikeField::ThunderDelay(343) > .99 && S47StrikeField::ThunderDelay(343) < 1.01,
  TEXT("at Tafoya Flat each strike is warned of on the ground first, comes every few seconds (rarer with Calm flashes), hurts the one who stays and stuns what stands near"));
 const FString Bad = S47Dossier::LintWords(Words());
 Check(Bad.IsEmpty(), FString(TEXT("the extras' words pass the word check")) + (Bad.IsEmpty() ? FString() : TEXT(": ") + Bad));
 return bOk;
}
