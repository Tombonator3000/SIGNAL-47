#include "S47SkyVisitors.h"
#include "S47AlienAgenda.h"
#include "S47UfoTropes.h"
#include "S47Dossier.h"
#include "S47Places.h"
#include "S47Audio.h"
#include "S47OrbPhoto.h"
#include "S47Attention.h"
#include "S47DuskOrb.h"
#include "S47Predecessor.h"
#include "S47EventPlaces.h"
#include "S47FarmWorld.h"
#include "S47Happenings.h"
#include "S47OpenLand.h"
#include "S47NightTiers.h"
#include "S47Taken.h"
#include "S47Rhythm.h"

#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformObservation.h"
#include "S47FarmSite.h"
#include "S47HighwayUfo.h"
#include "S47Hive.h"
#include "S47HiveMark.h"
#include "S47HiveAuthor.h"
#include "S47LightAct.h"
#include "S47IndoorDread.h"
#include "S47Sky.h"
#include "S47Taken.h"
#include "S47WorldLife.h"
#include "S47Evening.h"
#include "S47FieldCamera.h"
#include "S47Flow.h"
#include "S47Geo.h"
#include "S47Image.h"
#include "S47Main.h"
#include "S47StrangeLight.h"
#include "S47FxLift.h"
#include "S47FxPass.h"
#include "Misc/ScopeExit.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47Timeline.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47FieldRadio.h"
#include "S47Glance.h"
#include "S47DreadArray.h"
#include "S47Tension.h"
#include "S47Startup.h"
#include "S47World.h"
#include "Components/MaterialBillboardComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Base64.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SkyVisitors, Log, All);

namespace
{
 bool StrictBool(const S47J::FObj& O, const TCHAR* K, bool& Out)
 {
  const auto V = O.IsValid() ? O->TryGetField(K) : nullptr;
  return V.IsValid() && V->Type == EJson::Boolean && V->TryGetBool(Out);
 }
 bool StrictNumber(const S47J::FObj& O, const TCHAR* K, double& Out)
 {
  const auto V = O.IsValid() ? O->TryGetField(K) : nullptr;
  return V.IsValid() && V->Type == EJson::Number && V->TryGetNumber(Out) && FMath::IsFinite(Out);
 }
 bool TraceSkySight(US47Main* M, const FVector& Eye, const FVector& At, FString* Detail = nullptr)
 {
  if (!M || !M->Web || !M->Web->GetWorld()) { if (Detail) *Detail = TEXT("no live world"); return false; }
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SkyVisitorSight), true);
  const FVector From = S47Three::ToUE(Eye), End = S47Three::ToUE(At);
  for (int32 I = 0; I < 32; ++I)
  {
   FHitResult H;
   if (!M->Web->GetWorld()->LineTraceSingleByChannel(H, From, End, ECC_Visibility, Q))
   { if (Detail) *Detail = FString::Printf(TEXT("clear after %d ignored components"), I); return true; }
   const auto* C = H.GetComponent();
   if (!C) { if (Detail) *Detail = TEXT("blocking hit has no component"); return false; }
   const int32 NodeIndex = M->Web->NodeOf(C);
   const auto* Node = M->Web->Node(NodeIndex);
   bool Solid = C->IsVisible();
   if (Solid && M->Web->ItemOf(C) && Node && Node->Name.StartsWith(TEXT("proxy"))) Solid = false;
   const auto* Mat = C->GetMaterial(FMath::Max<int32>(0, H.ElementIndex));
   float Opacity = 1;
   if (Mat)
   {
    const auto Blend = Mat->GetBlendMode();
    Mat->GetScalarParameterValue(TEXT("Opacity"), Opacity);
    if (Blend == BLEND_Additive || (Blend == BLEND_Translucent && Opacity < .5f)) Solid = false;
   }
   if (Solid)
   {
    if (Detail) *Detail = FString::Printf(TEXT("actor=%s component=%s hiddenInGame=%d node=%d:%s material=%s blend=%d opacity=%.3f hit=%s distance=%.3fm ignored=%d"),
     *GetNameSafe(H.GetActor()), *C->GetPathName(), C->bHiddenInGame, NodeIndex, Node ? *Node->Name : TEXT("none"), *GetNameSafe(Mat),
     Mat ? int32(Mat->GetBlendMode()) : -1, Opacity, *S47Three::ToThree(H.ImpactPoint).ToString(), H.Distance / 100., I);
    return false;
   }
   Q.AddIgnoredComponent(C);
  }
  if (Detail) *Detail = TEXT("32 ignored components exhausted the sight trace");
  return false;
 }
 // The glint's randomness: a fixed hash of a whole step and a salt, -1 to 1, and a smooth wave through those values.
 double GlintHash(int64 N, uint32 Salt)
 {
  uint32 H = uint32(N) * 0x9E3779B1u ^ uint32(uint64(N) >> 32) * 0x85EBCA77u ^ Salt * 0xC2B2AE3Du;
  H ^= H >> 15; H *= 0x2C1B3C6Du; H ^= H >> 12; H *= 0x297A2D39u; H ^= H >> 15;
  return double(H) / 4294967295. * 2. - 1.;
 }
 double GlintWave(double T, uint32 Salt)
 {
  const double F = FMath::FloorToDouble(T), U = T - F, S = U * U * (3. - 2. * U);
  return FMath::Lerp(GlintHash(int64(F), Salt), GlintHash(int64(F) + 1, Salt), S);
 }
 // A light's height above the eye's horizontal, in radians (three's metres, y up).
 double GlintElevation(const FVector& Eye, const FVector& At)
 {
  const FVector D = At - Eye;
  return FMath::Atan2(D.Y, FVector2D(D.X, D.Z).Size());
 }
 double GlintTime(const US47Main* M)
 {
  return M && M->Web && M->Web->GetWorld() ? double(M->Web->GetWorld()->GetTimeSeconds()) : FPlatformTime::Seconds();
 }
 // The sprite's colour with the glint on it.
 FLinearColor Glinted(const FLinearColor& Base, const FVector& Gains)
 {
  return FLinearColor(Base.R * float(Gains.X), Base.G * float(Gains.Y), Base.B * float(Gains.Z), Base.A);
 }
 // What one light's sprite gets now, seen from Eye: its colour gains, and Swell, the whole size factor on its old size.
 FVector DrawGlint(const US47Main* M, int32 Light, const FVector& Eye, const FVector& At, double& Swell)
 {
  Swell = 1;
  if (FS47SkyGlint::Plain()) return FVector::OneVector;
  double Flicker = 1;
  const FVector G = FS47SkyGlint::Gains(GlintTime(M), Light, GlintElevation(Eye, At), &Flicker);
  Swell = FS47SkyGlint::SizeScale * Flicker;
  return G * FMath::Pow(FS47SkyGlint::SizeScale, -FS47SkyGlint::Core);
 }
 // D48-20261110 (D46-26): one light's four sprites, from what its track decided (At, the core's half-size with the glint's swell
 // in it, its hue and power and the glint's gains): the core small and hot, the halo wide and dim, the streaks on the brightest,
 // the breath, the tint and the wander. Nothing here changes At for the observation: only where the sprites are drawn.
 void DressLight(UMaterialBillboardComponent* B, int32 Light, double Time, const FS47Cam& Cam, const FVector& At, double Half, const FLinearColor& Hue, double Power, const FVector& Gains)
 {
  using G = FS47SkyGlint;
  if (!B || B->Elements.Num() < G::Sprites) return;
  const bool bPlain = G::Plain();
  const double Breath = bPlain ? 1. : G::Breath(Time, Light);
  // UFO-SEEN-20261122: a slow colour twinkle (at most .6 swells a second) and its own swell in the power, with s47.ufo.Seen on.
  double SeenSwell = 1.;
  const FLinearColor Tint = bPlain ? Hue : S47StrangeLook::SeenColour(G::Tint(Time, Light, Hue), Light, Time, SeenSwell);
  Power *= SeenSwell;
  const double Haze = G::Strength(GlintElevation(Cam.Pos, At));
  double HaloK = 0, HaloGain = 0, StreakK = 0, StreakGain = 0;
  G::Looks(Haze, Power * Breath, HaloK, HaloGain, StreakK, StreakGain);
  // Where it is drawn: a slow wander and the odd jump, across and up in the view, as a share of the distance.
  FVector Drawn = At;
  if (!bPlain)
  {
   const FVector2D W = G::Wander(Time, Light);
   Drawn += (Cam.Right * W.X + Cam.Up * W.Y) * FVector::Dist(Cam.Pos, At);
  }
  B->SetWorldLocation(S47Three::ToUE(Drawn));
  const float Core = float(bPlain ? Half : Half * G::CoreK);
  const float HaloHalf = float(Half * HaloK), AcrossX = float(Half * StreakK), AcrossY = float(Half * .45), UpX = float(Half * .4), UpY = float(Half * StreakK * .7);
  const float Sizes[G::Sprites][2] = { { Core, Core }, { HaloHalf, HaloHalf }, { AcrossX, AcrossY }, { UpX, UpY } };
  const FLinearColor CoreCol = Glinted(Tint * float(Power * Breath), Gains);
  const FLinearColor Colors[G::Sprites] = {
   CoreCol,
   bPlain ? FLinearColor::Black : Tint * float(HaloGain * Power * Breath),
   bPlain ? FLinearColor::Black : Tint * float(StreakGain),
   bPlain ? FLinearColor::Black : Tint * float(StreakGain * .55) };
  for (int32 E = 0; E < G::Sprites; ++E)
  {
   B->Elements[E].BaseSizeX = Sizes[E][0]; B->Elements[E].BaseSizeY = Sizes[E][1];
   if (auto* D = Cast<UMaterialInstanceDynamic>(B->Elements[E].Material)) D->SetVectorParameterValue(TEXT("Color"), Colors[E]);
  }
  B->MarkRenderStateDirty();
 }
}

double FS47SkyGlint::SizeScale = FS47SkyGlint::DefaultSize;
double FS47SkyGlint::Twinkle = FS47SkyGlint::DefaultTwinkle;
double FS47SkyGlint::Chroma = FS47SkyGlint::DefaultChroma;
double FS47SkyGlint::Core = FS47SkyGlint::DefaultCore;
double FS47SkyGlint::PlainUntil = -1;
void FS47SkyGlint::ShowPlain(double Seconds) { PlainUntil = FPlatformTime::Seconds() + FMath::Clamp(Seconds, 0., 30.); }
bool FS47SkyGlint::Plain() { return PlainUntil >= 0 && FPlatformTime::Seconds() < PlainUntil; }
double FS47SkyGlint::Strength(double Elevation)
{
 if (!FMath::IsFinite(Elevation)) return 0;
 // The most air at the horizon; above fifty degrees only the faintest unrest is left.
 const double Deg = FMath::Clamp(FMath::RadiansToDegrees(Elevation), 0., 90.);
 return .08 + .92 * FMath::Pow(FMath::Clamp(1. - Deg / 50., 0., 1.), 1.6);
}
FVector FS47SkyGlint::Gains(double Time, int32 Light, double Elevation, double* Size)
{
 if (Size) *Size = 1;
 if (!FMath::IsFinite(Time)) return FVector::OneVector;
 const double S = Strength(Elevation);
 const uint32 Salt = uint32(Light) * 7919u + 17u;
 // Strength: two quick waves that have nothing to do with each other, so it never settles into a beat.
 const double Flicker = .62 * GlintWave(Time * 7.3, Salt) + .38 * GlintWave(Time * 16.9 + 3.7, Salt ^ 0xA511E9B3u);
 const double Bright = FMath::Max(.2, 1. + Twinkle * S * .45 * Flicker);
 // Colour: short spells of about a seventh of a second, each red, green or blue at its own small strength (mostly hardly any),
 // rising and falling within the spell, so it is white in between and never a steady tint.
 const double Spell = Time * 7. + (GlintHash(Light, 0x5BD1E995u) + 1.) * 2.;
 const int64 N = int64(FMath::FloorToDouble(Spell));
 const double U = Spell - FMath::FloorToDouble(Spell);
 const int32 K = FMath::Clamp(int32((GlintHash(N, Salt ^ 0x27D4EB2Fu) + 1.) * 1.5), 0, 2);
 const double Amount = FMath::Square((GlintHash(N, Salt ^ 0x165667B1u) + 1.) * .5);
 const double C = Chroma * S * .6 * Amount * FMath::Sin(UE_DOUBLE_PI * U);
 FVector G(1. - .5 * C);
 G[K] = 1. + C;
 if (Size) *Size = FMath::Clamp(1. + .25 * (Bright - 1.), .8, 1.2);
 return G * Bright;
}
void FS47SkyGlint::ReadCommandLine()
{
 FString Text;
 if (!FParse::Value(FCommandLine::Get(), TEXT("S47SkyGlint="), Text)) return;
 TArray<FString> Parts;
 Text.ParseIntoArray(Parts, TEXT(","));
 if (Parts.Num() > 0) SizeScale = FMath::Clamp(FCString::Atod(*Parts[0]), .5, 4.);
 if (Parts.Num() > 1) Twinkle = FMath::Clamp(FCString::Atod(*Parts[1]), 0., 3.);
 if (Parts.Num() > 2) Chroma = FMath::Clamp(FCString::Atod(*Parts[2]), 0., 3.);
 if (Parts.Num() > 3) Core = FMath::Clamp(FCString::Atod(*Parts[3]), 0., 2.);
 UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky glint from the command line: size %.2f, twinkle %.2f, colour %.2f, core %.2f"), SizeScale, Twinkle, Chroma, Core);
}
// D48-20261110 (D46-26): the look beyond the glint, every function fixed by time and the light's number.
double FS47SkyGlint::Breath(double Time, int32 Light)
{
 if (!FMath::IsFinite(Time)) return 1.;
 const uint32 Salt = uint32(Light) * 2654435761u + 977u;
 // Two slow waves of their own rates (periods of three to nine seconds), so it never settles into a pulse; -1 to 1 about nought.
 const double Rate = .11 + .07 * (GlintHash(Light, 0x7F4A7C15u) + 1.), Other = Rate * 1.73;
 const double W = .65 * GlintWave(Time * Rate, Salt) + .35 * GlintWave(Time * Other + 1.3, Salt ^ 0x3C6EF372u);
 return FMath::Clamp(1. + .22 * W, .75, 1.2);
}
FLinearColor FS47SkyGlint::Tint(double Time, int32 Light, const FLinearColor& Base)
{
 if (!FMath::IsFinite(Time)) return Base;
 // One slow cycle (twenty to forty seconds), its phase the light's own: warmer on one side of it (a little red, less blue), cooler
 // on the other (less red, a little blue, a touch of green). Base itself in the middle, and on average.
 const double Period = 20. + 20. * (GlintHash(Light, 0x1B873593u) + 1.) * .5;
 const double Phase = (GlintHash(Light, 0xCC9E2D51u) + 1.) * UE_DOUBLE_PI;
 const double S = FMath::Sin(Time * 2. * UE_DOUBLE_PI / Period + Phase);
 const double Warm = .09 * S;
 return FLinearColor(FMath::Clamp(Base.R * float(1. + Warm), 0.f, 4.f), FMath::Clamp(Base.G * float(1. - .25 * Warm), 0.f, 4.f), FMath::Clamp(Base.B * float(1. - 1.3 * Warm), 0.f, 4.f), Base.A);
}
FVector2D FS47SkyGlint::Wander(double Time, int32 Light, bool* bJump)
{
 if (bJump) *bJump = false;
 if (!FMath::IsFinite(Time)) return FVector2D::ZeroVector;
 const uint32 Salt = uint32(Light) * 40503u + 7u;
 // The slow wander: two waves of a period near half a minute, within a tenth of a degree.
 const double Rate = .025 + .015 * (GlintHash(Light, 0xE6546B64u) + 1.);
 FVector2D W(.0015 * GlintWave(Time * Rate, Salt), .0015 * GlintWave(Time * Rate * 1.31 + 2.1, Salt ^ 0x85EBCA6Bu));
 // The jump: the clock is cut into spells of 24 to 48 s, each the light's own; in a spell with a jump in it the light sits a third
 // of a degree off for .4 s from a moment of the spell's own, then is back.
 const double Spell = 24. + 24. * (GlintHash(Light, 0x27D4EB2Fu) + 1.) * .5;
 const double U = Time / Spell + (GlintHash(Light, 0x165667B1u) + 1.) * .5;
 const int64 N = int64(FMath::FloorToDouble(U));
 const double In = (U - FMath::FloorToDouble(U)) * Spell;
 const bool bHas = GlintHash(N, Salt ^ 0xD3A2646Cu) > -.2; // three spells in five
 const double From = 2. + (GlintHash(N, Salt ^ 0xFD7046C5u) + 1.) * .5 * (Spell - 4.);
 if (bHas && In >= From && In < From + .4)
 {
  const double A = GlintHash(N, Salt ^ 0xB55A4F09u) * UE_DOUBLE_PI;
  W += FVector2D(FMath::Cos(A), FMath::Sin(A)) * .005;
  if (bJump) *bJump = true;
 }
 return W;
}
void FS47SkyGlint::Looks(double Haze, double Power, double& HaloK, double& HaloGain, double& StreakK, double& StreakGain)
{
 Haze = FMath::Clamp(FMath::IsFinite(Haze) ? Haze : 0., 0., 1.);
 Power = FMath::Clamp(FMath::IsFinite(Power) ? Power : 0., 0., 64.);
 // The halo: wider and a little stronger low over the horizon, where the air spreads a light; its peak (gain times power, the
 // sprite's centre) stays under one, so its whole gradient survives, with or without bloom.
 HaloK = HaloBase + HaloHaze * Haze;
 HaloGain = (HaloGainBase + HaloGainHaze * Haze) * FMath::Min(1., 4. / FMath::Max(Power, 1e-6));
 // The streaks: nothing on a faint light, full on one at four times its colour and over; longer low down.
 const double Bright = FMath::Clamp((Power - StreakFrom) / StreakOver, 0., 1.);
 StreakK = 5. + 3. * Haze;
 StreakGain = Bright * (.3 + .2 * Haze);
}

double FS47SkyVisitorState::Duration(int32 S)
{
 const double Durations[5] = {80, 120, 150, 160, 240};
 return S >= 1 && S <= 5 ? Durations[S - 1] : 0;
}
int32 FS47SkyVisitorState::Count(int32 S) { const int32 N[5] = {1, 2, 4, 6, 9}; return S >= 1 && S <= 5 ? N[S - 1] : 0; }
int32 FS47SkyVisitorState::RequiredVisible(int32 S) { const int32 N[5] = {1, 2, 2, 3, 4}; return S >= 1 && S <= 5 ? N[S - 1] : MAX_int32; }
int32 FS47SkyVisitorState::ScheduledStage(double Clock, int32 Chapter, bool bHandoverDone)
{
 if (!FMath::IsFinite(Clock)) return 0;
 const double Night = S47Timeline::Night(Clock);
 // The evening has one light only, first due at 21:30. Observing's short clock
 // jumps past that time may start the opportunity, but cannot replace it with
 // the old 20:00/22:00 multi-light tracks. Later groups follow actual chapters.
 if (Night < 0) return bHandoverDone && Night >= S47Timeline::Sky01 ? 1 : 0;
 if (Chapter >= 5) return 5;
 if (Chapter >= 3) return 4;
 if (Chapter >= 2) return 3;
 if (Chapter >= 1) return 2;
 return bHandoverDone ? 1 : 0;
}

void FS47SkyVisitorState::Begin(const S47J::FObj& Saved, bool bNewNight)
{
 *this = FS47SkyVisitorState();
 if (!Saved.IsValid()) { bEnabled = bNewNight; return; }
 double Version = 0, Phase = 0, Time = 0;
 bool Enabled = false, Second = false;
 if (!StrictNumber(Saved, TEXT("v"), Version) || Version != 1 ||
  !StrictNumber(Saved, TEXT("stage"), Phase) || Phase < 0 || Phase > 5 || Phase != FMath::FloorToDouble(Phase) ||
  !StrictNumber(Saved, TEXT("elapsed"), Time) || Time < 0 || Time > Duration(int32(Phase)) ||
  !StrictBool(Saved, TEXT("enabled"), Enabled) || !StrictBool(Saved, TEXT("secondEarlyPass"), Second)) return;
 const auto Stages = S47J::Arr(Saved, TEXT("stages"));
 if (Stages.Num() != 5) return;
 FS47SkyVisitorState Restored;
 Restored.bEnabled = Enabled; Restored.Stage = int32(Phase); Restored.Elapsed = Time; Restored.bSecondEarlyPass = Second;
 for (int32 I = 0; I < 5; ++I)
 {
  if (!Stages[I].IsValid() || Stages[I]->Type != EJson::Object) return;
  const auto O = Stages[I]->AsObject();
  if (!StrictBool(O, TEXT("occurred"), Restored.Occurred[I]) ||
   !StrictBool(O, TEXT("observed"), Restored.Observed[I]) ||
   !StrictBool(O, TEXT("completed"), Restored.Completed[I])) return;
  if ((Restored.Observed[I] || Restored.Completed[I]) && !Restored.Occurred[I]) return;
  if (I + 1 > Restored.Stage && Restored.Occurred[I]) return;
 }
 if (Restored.Stage && (!Restored.Occurred[Restored.Stage - 1] ||
   (Restored.Completed[Restored.Stage - 1] != (Time >= Duration(Restored.Stage))))) return;
 if (Second && !Restored.Occurred[0]) return;
 *this = Restored; // Pending gaze dwell is deliberately not a saved observation.
}

bool FS47SkyVisitorState::Advance(int32 Requested, double Dt, bool bHeld)
{
 if (!bEnabled || bHeld || !FMath::IsFinite(Dt) || Dt <= 0) return false;
 Requested = FMath::Clamp(Requested, 0, 5);
 bool Changed = false;
 if (Requested > Stage)
 {
  // Optional sky opportunities can be missed. A later chapter never replays all
  // old tracks, nor marks them observed, after a clock jump or a time away.
  Stage = Requested; Elapsed = 0; Looking = 0; Occurred[Stage - 1] = true; Changed = true;
 }
 if (!Stage || Completed[Stage - 1]) return Changed;
 Elapsed = FMath::Min(Duration(Stage), Elapsed + Dt);
 if (Elapsed >= Duration(Stage)) { Completed[Stage - 1] = true; Looking = 0; Changed = true; }
 return Changed;
}
bool FS47SkyVisitorState::Observe(int32 Visible, double Dt)
{
 if (!bEnabled || Stage < 1 || Completed[Stage - 1] || Observed[Stage - 1] || !FMath::IsFinite(Dt) || Dt <= 0) return false;
 Looking = Visible >= RequiredVisible(Stage) ? Looking + Dt : 0;
 if (Looking < .65) return false;
 Observed[Stage - 1] = true; Looking = 0; return true;
}
bool FS47SkyVisitorState::OfferEarlyPass()
{
 if (!bEnabled || Stage != 1 || !Completed[0] || Observed[0] || bSecondEarlyPass) return false;
 bSecondEarlyPass = true; Completed[0] = false; Elapsed = Looking = 0; return true;
}
S47J::FObj FS47SkyVisitorState::Save() const
{
 const auto O = S47J::New();
 S47J::Set(O, TEXT("v"), 1); S47J::Set(O, TEXT("enabled"), bEnabled);
 S47J::Set(O, TEXT("stage"), Stage); S47J::Set(O, TEXT("elapsed"), Elapsed);
 S47J::Set(O, TEXT("secondEarlyPass"), bSecondEarlyPass);
 TArray<TSharedPtr<FJsonValue>> Stages;
 for (int32 I = 0; I < 5; ++I)
 {
  const auto P = S47J::New(); S47J::Set(P, TEXT("occurred"), Occurred[I]);
  S47J::Set(P, TEXT("observed"), Observed[I]); S47J::Set(P, TEXT("completed"), Completed[I]);
  Stages.Add(MakeShared<FJsonValueObject>(P));
 }
 O->SetArrayField(TEXT("stages"), Stages); return O;
}

FVector FS47SkyVisitorState::MapPosition(int32 S, int32 I, double Seconds)
{
 const double P = FMath::Clamp(Seconds / FMath::Max(1., Duration(S)), 0., 1.);
 // Road-map coordinates: the middle of this slow crossing is due north of
 // SARO's walk gate (site x=-1, z=-20). It is a distant light, never a figure.
 if (S == 1) return FVector(23 - 520 + 1040 * P, 330 + 22 * FMath::Sin(P * PI), -1180 + 80 * P);
 if (S == 2) return I == 0 ? FVector(-510 - 650 * P, 650 + 70 * P, 1410 + 360 * P)
  : FVector(-430 + 1100 * P, 760 + 70 * P, 1320 - 520 * P);
 if (S == 3)
 {
  static const FVector Starts[] = {{-760,800,-1000},{220,950,-1300},{-950,760,900},{900,900,1200}};
  const FVector A = Starts[FMath::Clamp(I, 0, 3)];
  return I % 2 ? A + FVector(650 * P, -40 * P, 310 * P) : A;
 }
 if (S == 4) return FVector(-700 + I * 105 + 800 * P, 670 + (I % 2) * 55, -1050 - I * 90 - 410 * P);
 const int32 Group = FMath::Clamp(I / 3, 0, 2), Member = I % 3;
 return FVector(-1000 + Group * 900 + Member * 75 + (Group - 1) * 440 * P,
  750 + Group * 80 + Member * 22, -850 - Member * 130 - 800 * P);
}

namespace
{
 // Minutes of the clock to the next pass, and the order they come in. At night the clock runs about 15 to 1: a pass every six minutes or so.
 double FormationGap(int32 Pass){static const double Minutes[7]={95,80,105,75,100,85,110};return Minutes[FMath::Abs(Pass)%7]*60.;}
 ES47SkyForm FormationAt(int32 Pass,bool bEvening)
 {
  // The evening is a normal job first: a row or a loose handful that could still be something else. The rest after midnight.
  static const ES47SkyForm Late[10]={ES47SkyForm::V,ES47SkyForm::Scatter,ES47SkyForm::Triangle,ES47SkyForm::Line,ES47SkyForm::Circle,ES47SkyForm::V,ES47SkyForm::Triangle,ES47SkyForm::Scatter,ES47SkyForm::Circle,ES47SkyForm::Line};
  return bEvening?(FMath::Abs(Pass)%2?ES47SkyForm::Scatter:ES47SkyForm::Line):Late[FMath::Abs(Pass)%10];
 }
 int32 FormationLights(ES47SkyForm Form,bool bEvening)
 {
  switch(Form)
  {
   case ES47SkyForm::V: return 7;
   case ES47SkyForm::Line: return bEvening?3:5;
   case ES47SkyForm::Triangle: return 6;
   case ES47SkyForm::Circle: return 8;
   default: return bEvening?4:6;
  }
 }
 double FormationHour(double Clock){const double Hour=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return Hour;}
}
const TCHAR* FS47SkyFormationState::Name(ES47SkyForm InForm)
{
 switch(InForm)
 {
  case ES47SkyForm::V: return TEXT("V");
  case ES47SkyForm::Line: return TEXT("line");
  case ES47SkyForm::Triangle: return TEXT("triangle");
  case ES47SkyForm::Circle: return TEXT("circle");
  default: return TEXT("scattered");
 }
}
bool FS47SkyFormationState::Open(double Clock)
{
 if(!FMath::IsFinite(Clock)||Clock<0)return false;
 const double Hour=FormationHour(Clock);
 // Saved clocks start on day one at eight: the first evening is all "normal job", so its first possible pass is after midnight.
 if(Clock<86400.+.5*3600.)return false;
 return Hour>=21.5||Hour<5.5;
}
double FS47SkyFormationState::NextOpening(double Clock)
{
 if(Open(Clock))return Clock;
 const double Start=FMath::FloorToDouble(Clock/86400.)*86400.;
 // First night: half past midnight. Afterwards today's half past nine, or tomorrow's if it has gone by.
 if(Clock<86400.+.5*3600.)return 86400.+.5*3600.;
 return Start+21.5*3600.;
}
bool FS47SkyFormationState::Update(double Clock)
{
 if(!FMath::IsFinite(Clock)||Clock<0)return false;
 if(NextClock<0||Clock>NextClock+LateBy){NextClock=NextOpening(Clock);return true;}
 return false;
}
void FS47SkyFormationState::StartNatural(double Clock,double X,double Z)
{
 const double Hour=FormationHour(Clock);const bool bEvening=Hour>=12;
 const int32 N=Passes;Passes=FMath::Min(1000000,Passes+1);
 Form=FormationAt(N,bEvening);Lights=FormationLights(Form,bEvening);
 bActive=true;bDev=false;bFinale=false;Show=0;Age=From=0;LeaveAt=-1;Looking=0;MarkStage=-1;
 bFast=!bEvening&&N%3==2;bVanish=!bEvening&&!bFast&&N%4==1;
 // Each from another quarter and at its own distance: round the sky by the golden angle, off to either side of whoever is out there.
 Heading=FMath::Fmod(N*2.399963,2.*UE_DOUBLE_PI);AnchorX=X;AnchorZ=Z;
 Lateral=(N%2?-1.:1.)*(2000.+175.*((N*37)%5));Height=1500.+150.*((N*11)%5);
 const double After=Clock+FormationGap(N);
 NextClock=Open(After)?After:NextOpening(After)+((N*7)%4)*600.;
}
void FS47SkyFormationState::StartDev(ES47SkyForm InForm,int32 Pace,double X,double Z,double InHeading,double InLateral,double InHeight)
{
 Form=InForm;Lights=FormationLights(InForm,false);bActive=bDev=true;bFinale=false;Show=0;bFast=Pace==1;bVanish=Pace==2;LeaveAt=-1;Looking=0;MarkStage=-1;
 // Already in the view: a slow pass starts part of the way along its crossing, and comes up from nothing where it is.
 Age=From=Seconds()*(bFast?.33:.25);
 AnchorX=X;AnchorZ=Z;Heading=InHeading;Lateral=InLateral;Height=InHeight;
}
void FS47SkyFormationState::StartShow(int32 InShow,double X,double Y,double Z,double BearingDeg)
{
 Show=FMath::Clamp(InShow,1,2);Form=Show==1?ES47SkyForm::Line:ES47SkyForm::V;Lights=ShowLights;MarkStage=-1;
 bActive=bDev=true;bFinale=false;bFast=Show==1;bVanish=false;LeaveAt=-1;Looking=0;Age=From=0;ShowHold=0;
 AnchorX=X;AnchorZ=Z;Height=Y;Heading=HeadingOf(BearingDeg);Lateral=0;
}
// AGENDA-LEAVE-20261125: the leaving: in over the array from nothing, scattered loose, drawn together into the line, a hang and a flare,
// then off along the bearing faster and faster, each a beat behind the one ahead so the line draws out, climbing a little, and out one
// after another from the front, far off and low. The coming back is the same the other way round, slower and as a V nose first: they
// wink in far out on the bearing from the last to the first, come in slowing over the array, hang, spread loose and fade.
FVector FS47SkyFormationState::ShowAt(int32 InShow,int32 Light,int32 Count,double T,double X,double Y,double Z,double InHeading)
{
 const FVector Ahead(FMath::Sin(InHeading),0,FMath::Cos(InHeading)),Side(FMath::Cos(InHeading),0,-FMath::Sin(InHeading));
 const auto Smooth=[](double A){const double C=FMath::Clamp(A,0.,1.);return C*C*(3.-2.*C);};
 const FVector2D Loose=Slot(ES47SkyForm::Scatter,Light,FMath::Max(1,Count),T)*1.8;
 FVector2D O;double Out=0,Rise=0;
 if(InShow==2)
 {
  FVector2D V=Slot(ES47SkyForm::V,Light,Count,T);V.X=-V.X; // nose first, toward the array
  O=FMath::Lerp(V,Loose,Smooth((T-BackHold)/(ShowBackSeconds-BackHold-4.)));
  const double U=1.-FMath::Clamp((T-BackWinked)/(BackHere-BackWinked),0.,1.);
  Out=ShowFar*U*U;Rise=ShowRise*U;
 }
 else
 {
  O=FMath::Lerp(Loose,Slot(ES47SkyForm::Line,Light,Count,0.),Smooth((T-1.)/(LeaveGathered-1.)));
  const double U=FMath::Clamp((T-LeaveGo-Light*.3)/(ShowLeaveSeconds-LeaveGo),0.,1.);
  Out=ShowFar*FMath::Pow(U,2.2);Rise=ShowRise*U;
 }
 // a slow bob while they hang, each its own
 const double Bob=18.*FMath::Sin(T*.7+Light*1.3);
 return FVector(X,Y+Rise+Bob,Z)+Ahead*(ShowOut+Out+O.X)+Side*O.Y;
}
double FS47SkyFormationState::ShowLevel(int32 InShow,int32 Light,int32 Count,double T)
{
 if(!(T>=0))return 0.;
 if(InShow==2)
 {
  const double In=2.+(Count-1-Light)*2.6; // the last to go out on night 30 is the first back
  const double L=FMath::Clamp((T-In)/.6,0.,1.)*FMath::Clamp((ShowBackSeconds-T)/12.,0.,1.);
  // a brief swell as they come to hang over the array
  return L*(1.+.45*FMath::Clamp(1.-FMath::Abs(T-BackHere)/3.,0.,1.));
 }
 const double Wink=LeaveWink+Light*.9; // the front one first
 const double L=FMath::Clamp(T/LeaveIn,0.,1.)*FMath::Clamp((Wink-T)/.2,0.,1.);
 // the flare before they go
 return L*(1.+.6*FMath::Clamp(1.-FMath::Abs(T-(LeaveGo-.4))/1.4,0.,1.));
}
bool FS47SkyFormationState::Finished()const
{
 if(!bActive)return false;
 if(LeaveAt>=0&&Age>=LeaveAt+1.6)return true;
 if(bVanish&&Age>=Seconds()*.6+Lights*.4+.3)return true;
 return Age>=Seconds();
}
FVector2D FS47SkyFormationState::Slot(ES47SkyForm InForm,int32 Light,int32 Count,double T)
{
 // Metres ahead along its way, and to its side. Wide enough to read as a shape from below at three or four kilometres.
 const double Mid=(Count-1)*.5;
 switch(InForm)
 {
  case ES47SkyForm::V:
  {
   if(Light==0)return FVector2D(0,0);
   const int32 Back=(Light+1)/2;
   return FVector2D(-Back*135.,(Light%2?1.:-1.)*Back*105.);
  }
  case ES47SkyForm::Line: return FVector2D(-(Light-Mid)*170.,(Light-Mid)*120.);
  case ES47SkyForm::Triangle:
  {
   static const double Rows[6][2]={{0,0},{-180,-125},{-180,125},{-360,-250},{-360,0},{-360,250}};
   return FVector2D(Rows[Light%6][0]+180.,Rows[Light%6][1]);
  }
  case ES47SkyForm::Circle:
  {
   const double A=2.*UE_DOUBLE_PI*Light/FMath::Max(1,Count)+.2*T;
   return FVector2D(290.*FMath::Cos(A),290.*FMath::Sin(A));
  }
  default:
  {
   static const double Loose[8][2]={{120,-340},{-260,-90},{310,160},{-90,330},{-380,260},{40,60},{230,-120},{-210,-300}};
   const double* L=Loose[Light%8];
   return FVector2D(L[0]+45.*FMath::Sin(T*.11+Light*1.7),L[1]+45.*FMath::Cos(T*.09+Light*2.3));
  }
 }
}
FVector FS47SkyFormationState::MapPosition(int32 Light)const
{
 if(Show)return ShowAt(Show,Light,Lights,ShowAge(),AnchorX,Height,AnchorZ,Heading);
 const double P=FMath::Clamp(Age/Seconds(),0.,1.),Along=bFast?22000.:7000.;
 const FVector Ahead(FMath::Sin(Heading),0,FMath::Cos(Heading)),Side(FMath::Cos(Heading),0,-FMath::Sin(Heading));
 if(MarkStage>=0&&Form==ES47SkyForm::Line&&Light<4)
 {
  // HIVE-MARK2-20261203: the row as the mark (the fourth over the player in week 4: it does not pass, it stays)
  const S47HiveMark::EStage MkSt=S47HiveMark::EStage(MarkStage);
  FVector2D Pt;bool bHole=false;
  if(S47HiveMark::FormationSlot(MkSt,Light,Pt,bHole))
  {
   if(MkSt==S47HiveMark::EStage::FourthIsYou&&Light==3)return FVector(AnchorX,Height*.55,AnchorZ);
   constexpr double Spacing=210.;
   return FVector(AnchorX,Height+Pt.Y*Spacing,AnchorZ)+Ahead*((P-.5)*Along+Pt.X*Spacing)+Side*Lateral;
  }
 }
 const FVector2D O=Slot(Form,Light,Lights,Age);
 // The plane of it leans towards whoever is under it, so a shape is a shape from the ground and not a line along the horizon.
 const double Lift=O.Y*(Lateral>=0?1.:-1.)*1.1+(Form==ES47SkyForm::Scatter?80.*FMath::Sin(Light*2.1):0.);
 return FVector(AnchorX,Height+Lift,AnchorZ)+Ahead*((P-.5)*Along+O.X)+Side*(Lateral+O.Y);
}
double FS47SkyFormationState::Level(int32 Light)const
{
 if(Show)
 {
  double L=ShowLevel(Show,Light,Lights,ShowAge());
  if(LeaveAt>=0)L*=FMath::Clamp(1.-(Age-LeaveAt)/1.5,0.,1.);
  return L*(.86+.14*FMath::Sin(Age*(2.1+Light*.37)+Light*1.9));
 }
 double L=FMath::Clamp((Age-From)/3.,0.,1.)*FMath::Clamp((Seconds()-Age)/4.,0.,1.);
 // HIVE-MARK2-20261203: week 3 the fourth (the first of the mark's row) comes alone and the three join it after
 if(MarkStage>=0&&Form==ES47SkyForm::Line&&Light>0&&Light<4)L*=FMath::Clamp((Age-From-S47HiveMark::FormationLead(S47HiveMark::EStage(MarkStage)))/3.,0.,1.);
 // Going out where they are, one after another and quickly.
 if(bVanish)L*=FMath::Clamp((Seconds()*.6+Light*.4-Age)/.25,0.,1.);
 if(LeaveAt>=0)L*=FMath::Clamp(1.-(Age-LeaveAt)/1.5,0.,1.);
 return L*(.82+.18*FMath::Sin(Age*(2.1+Light*.37)+Light*1.9));
}
void FS47SkyFormationState::Begin(const S47J::FObj& O)
{
 *this={};
 if(!O)return;
 const double Next=S47J::Num(O,TEXT("next"),-1);if(FMath::IsFinite(Next)&&Next>=0)NextClock=Next;
 Passes=FMath::Clamp(S47J::Int(O,TEXT("passes")),0,1000000);
 TonightNight=FMath::Max(0,S47J::Int(O,TEXT("tonight")));TonightShown=FMath::Clamp(S47J::Int(O,TEXT("shown")),0,10);
 const auto Pass=S47J::Obj(O,TEXT("pass"));if(!Pass)return;
 const int32 SavedForm=S47J::Int(Pass,TEXT("form"),-1),SavedLights=S47J::Int(Pass,TEXT("lights"));
 const double Numbers[7]={S47J::Num(Pass,TEXT("age")),S47J::Num(Pass,TEXT("leave"),-1),S47J::Num(Pass,TEXT("heading")),S47J::Num(Pass,TEXT("x")),S47J::Num(Pass,TEXT("z")),S47J::Num(Pass,TEXT("side")),S47J::Num(Pass,TEXT("up"))};
 for(const double V:Numbers)if(!FMath::IsFinite(V)||FMath::Abs(V)>1e6)return;
 if(SavedForm<0||SavedForm>=int32(ES47SkyForm::Num)||SavedLights<1||SavedLights>MaxLights||Numbers[0]<0)return;
 Form=ES47SkyForm(SavedForm);Lights=SavedLights;bFast=S47J::Bool(Pass,TEXT("fast"));bVanish=S47J::Bool(Pass,TEXT("vanish"));
 Age=Numbers[0];LeaveAt=Numbers[1];Heading=Numbers[2];AnchorX=Numbers[3];AnchorZ=Numbers[4];Lateral=Numbers[5];Height=Numbers[6];
 if(S47J::Bool(Pass,TEXT("finale"))&&Form==ES47SkyForm::Line&&Lights==ShowLights)
 {
  Show=1;bFinale=bDev=true;
  ShowHold=FMath::Clamp(S47J::Num(Pass,TEXT("showHold")),0.,S47Tension::FinaleHoldS);
 }
 bActive=Age<Seconds();
}
S47J::FObj FS47SkyFormationState::Save()const
{
 auto O=S47J::New();S47J::Set(O,TEXT("next"),NextClock);S47J::Set(O,TEXT("passes"),Passes);
 if(TonightNight>0){S47J::Set(O,TEXT("tonight"),TonightNight);S47J::Set(O,TEXT("shown"),TonightShown);}
 // The finale shares the show's display behavior. Actual developer previews still stay out of saves.
 if(bActive&&(!bDev||bFinale))
 {
  auto Pass=S47J::New();S47J::Set(Pass,TEXT("form"),int32(Form));S47J::Set(Pass,TEXT("lights"),Lights);S47J::Set(Pass,TEXT("fast"),bFast);S47J::Set(Pass,TEXT("vanish"),bVanish);
  S47J::Set(Pass,TEXT("age"),Age);S47J::Set(Pass,TEXT("leave"),LeaveAt);S47J::Set(Pass,TEXT("heading"),Heading);S47J::Set(Pass,TEXT("x"),AnchorX);S47J::Set(Pass,TEXT("z"),AnchorZ);S47J::Set(Pass,TEXT("side"),Lateral);S47J::Set(Pass,TEXT("up"),Height);
  if(bFinale){S47J::Set(Pass,TEXT("finale"),true);S47J::Set(Pass,TEXT("showHold"),ShowHold);}
  S47J::Set(O,TEXT("pass"),Pass);
 }
 return O;
}
void FS47FreeformSkyState::Begin(const S47J::FObj& O,int32 NewSeed)
{
 *this={};Seed=NewSeed;
 if(!O||S47J::Int(O,TEXT("v"))!=1)return;
 const double SavedStart=S47J::Num(O,TEXT("start")),SavedElapsed=S47J::Num(O,TEXT("elapsed"));
 const int32 SavedDay=S47J::Int(O,TEXT("day")),SavedPattern=S47J::Int(O,TEXT("pattern"));
 if(!FMath::IsFinite(SavedStart)||!FMath::IsFinite(SavedElapsed)||SavedStart<0||SavedDay<0||SavedDay>1000000||SavedPattern<0||SavedPattern>3)return;
 Day=SavedDay;Pattern=SavedPattern;Start=SavedStart;Elapsed=FMath::Clamp(SavedElapsed,-86400.,Duration);
 Seed=S47J::Int(O,TEXT("seed"),NewSeed);bChosen=S47J::Bool(O,TEXT("chosen"));
 for(const auto& Place:S47J::Strs(O,TEXT("observedPlaces")))
  if(Place==TEXT("saro")||Place==TEXT("road")||Place==TEXT("station01")||Place==TEXT("diner")||Place==TEXT("roswell"))ObservedPlaces.AddUnique(Place);
}
bool FS47FreeformSkyState::Advance(int32 CurrentDay,double Clock)
{
 if(CurrentDay<1||!FMath::IsFinite(Clock)||Clock<0)return false;
 bool Changed=false;
 if(CurrentDay>Day)
 {
  Day=CurrentDay;FRandomStream R(Seed);
  bChosen=Day>=2&&R.FRand()<.22f;
  Pattern=R.RandRange(0,3);Start=(Day-1)*86400.+21*3600.+R.FRand()*6*3600.;Seed=R.GetCurrentSeed();
  ObservedPlaces.Reset();Looking=0;Changed=true;
 }
 const bool Was=Active();
 // At night 11 in-world hours take 45 active minutes. No camera-relative time.
 Elapsed=FMath::Clamp((Clock-Start)/(11.*3600./2700.),-86400.,Duration);
 return Changed||Was!=Active();
}
FVector FS47FreeformSkyState::Position(int32 Light)const
{
 double P=FMath::Clamp(Elapsed/Duration,0.,1.);
 // Four restrained tracks: crossing, a pause, separating points, return arc.
 if(Pattern==1)P=P<.35?P:P<.65?.35:.35+(P-.65)*(.65/.35);
 if(Pattern==3)P=.5-.5*FMath::Cos(P*2*PI);
 const double Split=Pattern==2&&Light==1?FMath::Max(0.,Elapsed-100)*9.:0;
 return FVector(-5800.+11600.*P,5600.+400.*FMath::Sin(P*PI)+Split,-6500.+700.*P+Split);
}
S47J::FObj FS47FreeformSkyState::Save()const
{
 auto O=S47J::New();S47J::Set(O,TEXT("v"),1);S47J::Set(O,TEXT("day"),Day);S47J::Set(O,TEXT("pattern"),Pattern);
 S47J::Set(O,TEXT("seed"),Seed);S47J::Set(O,TEXT("start"),Start);S47J::Set(O,TEXT("elapsed"),Elapsed);
 S47J::Set(O,TEXT("chosen"),bChosen);S47J::Set(O,TEXT("observedPlaces"),ObservedPlaces);return O;
}
void FS47SkyVisitors::BeginFreeform(const S47J::FObj& Saved)
{
 bFreeform=true;ClearPreview();Hide();
 Sign=FSign(); // TURN-LIGHT-20261201 (review): a light of the last game never hangs on into this one
 FreeformState.Begin(Saved,M&&M->Flow&&M->Flow->bDevRun?4701986:int32(FDateTime::UtcNow().GetTicks()^FPlatformTime::Cycles64()));
 Formation.Begin(Saved?S47J::Obj(Saved,TEXT("formation")):S47J::FObj());
 Away=FAway();Away.ShownNight=S47J::Int(Saved,TEXT("eyesShown"));Away.OwedNight=S47J::Int(Saved,TEXT("eyesOwed")); // (AGENDA2-EYES-AWAY-20261124)
 // AGENDA-LEAVE-20261125: the nights the crew was seen leave and come back, so each is once a save (an old save: neither, 0)
 LeftNight=FMath::Max(0,S47J::Int(Saved,TEXT("agendaLeft")));ReturnedNight=FMath::Max(0,S47J::Int(Saved,TEXT("agendaBack")));
 bRestoreFinaleDishes=Formation.bActive&&Formation.bFinale;
 bShowBurst=Formation.DepartureStarted();
 // N-79: the bearing frozen at the first leaving (an old save has none: 305 as before). The follows come from the study log (N-74), saved in the
 // route book; an older save's own "follows"/"followPlaces" keys (N-79's first log) are ignored.
 {
  const double D=S47J::Num(Saved,TEXT("leaveDeg"),-1.);LeaveDeg=D>=0.&&D<360.?D:-1.;
 }
}
S47J::FObj FS47SkyVisitors::SaveFreeform()const
{
 auto O=FreeformState.Save();S47J::Set(O,TEXT("formation"),Formation.Save());
 if(Away.ShownNight>0)S47J::Set(O,TEXT("eyesShown"),Away.ShownNight);
 if(Away.OwedNight>0)S47J::Set(O,TEXT("eyesOwed"),Away.OwedNight);
 if(LeftNight>0)S47J::Set(O,TEXT("agendaLeft"),LeftNight);
 if(ReturnedNight>0)S47J::Set(O,TEXT("agendaBack"),ReturnedNight);
 if(LeaveDeg>=0.)S47J::Set(O,TEXT("leaveDeg"),LeaveDeg);
 return O;
}
// Run only in a fresh development launch with an isolated UserDir. The ordinary finale
// clock, formation, power cut, log, manual save and disk Continue all run through game code.
bool FS47SkyVisitors::StepFinaleTest()
{
 static const bool bRun=FParse::Param(FCommandLine::Get(),TEXT("S47FinaleTest"));
 if(!bRun||!M)return false;
 struct FTest
 {
  int32 Stage=0;
  double Began=-1,Age=0,Heading=0,PowerBack=0,MeasuredHold=0,LastAge=0,FinishedAt=0;
  double WallGathered=-1,WallBeforeSave=0,WallResume=0,WallHold=0;
  FVector SavedLight=FVector::ZeroVector;
  FString Output;
 };
 static FTest Test;
 if(Test.Stage<0)return false;
 const double Now=FPlatformTime::Seconds();
 const auto Finish=[&](bool bOk,const FString& Why)
 {
  auto O=S47J::New();
  S47J::Set(O,TEXT("status"),bOk?TEXT("PASS"):TEXT("FAIL"));
  S47J::Set(O,TEXT("detail"),Why);
  S47J::Set(O,TEXT("savedAge"),Test.Age);
  S47J::Set(O,TEXT("heading"),Test.Heading);
  S47J::Set(O,TEXT("measuredHold"),Test.MeasuredHold);
  S47J::Set(O,TEXT("wallHoldExcludingContinue"),Test.WallHold);
  S47J::Set(O,TEXT("powerBack"),Test.PowerBack);
  if(!Test.Output.IsEmpty()&&!FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Test.Output/TEXT("result.json"))))bOk=false;
  UE_LOG(LogS47SkyVisitors,Display,TEXT("S47 finale test %s stage %d: %s"),bOk?TEXT("PASS"):TEXT("FAIL"),Test.Stage,*Why);
  Test.Stage=-1;
  FPlatformMisc::RequestExitWithStatus(false,bOk?0:1);
 };
 if(Test.Began>=0&&Now-Test.Began>180){Finish(false,TEXT("timed out waiting for the real finale or Continue"));return false;}
 if(!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->World||M->World->bBusy||!M->Web||!M->Web->IsLoaded()
    ||!M->Player||M->Mode!=US47Main::EMode::Play||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active())return false;
 auto& F=*M->Freeform;
 const FString HeldLine=S47HiveMark::HeldLine(47);
 const auto HasOneLine=[&]
 {
  int32 Count=0;
  for(const auto& L:F.OpsConsole())
   if(L.Text.StartsWith(TEXT("HELD OVER ARRAY")))
   {
    if(L.Text!=HeldLine||L.Night!=30)return false;
    ++Count;
   }
  return Count==1;
 };
 if(Test.Stage==0)
 {
  FString User;
  FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  User=FPaths::ConvertRelativePathToFull(User);
  const FString Saved=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
  if(!User.StartsWith(TEXT("/tmp/"))||!FPaths::IsUnderDirectory(Saved,User)||!M->Flow->bDevRun
     ||M->Flow->CaseId!=0||F.InTutorial()||M->World->Area!=TEXT("saro")||M->World->bDriving||F.PowerFault())
  {Finish(false,TEXT("start a fresh powered Freeform case0 with an isolated /tmp UserDir"));return false;}
  Test.Output=Saved/TEXT("FinaleTest");
  const FString Slots=Test.Output/TEXT("SaveGames");
  if(IFileManager::Get().DirectoryExists(*Slots)||!IFileManager::Get().MakeDirectory(*Test.Output,true))
  {Finish(false,TEXT("the test save directory must be fresh"));return false;}
  Test.Began=Now;
  M->Flow->Saves=FS47SaveStore(Slots);
  M->Flow->Saves.Init();
  M->Flow->CaseId=1;
  M->Flow->bDevRun=false;
  M->Flow->Saves.SetActive(1);
  M->Player->Place(7,19,UE_DOUBLE_PI);
  const double BeforeDeparture=29*86400.+S47AlienAgenda::LeaveFromH*3600.-2.;
  if(!F.TestAdvance(BeforeDeparture-F.Clock())){Finish(false,TEXT("could not seed the clock immediately before night 30's departure"));return false;}
  Test.Stage=1;
  UE_LOG(LogS47SkyVisitors,Display,TEXT("S47 finale test: seeded the ordinary departure clock; watching from SARO's yard"));
  return false;
 }
 if(Test.Stage==1)
 {
  if(!Formation.bFinale||!Formation.bActive||Formation.Age<FS47SkyFormationState::LeaveGathered)return false;
  if(Test.WallGathered<0)Test.WallGathered=Now;
  if(Formation.Age<FS47SkyFormationState::LeaveGathered+12.)return false;
  Test.WallBeforeSave=Now-Test.WallGathered;
  if(Formation.DepartureStarted()||!F.PowerFault()||F.SkyFaultClock()<=0||!HasOneLine())
  {Finish(false,TEXT("mid-hold did not have one OPS line and the original power fault"));return false;}
  M->Player->Place(-4.2,2.49,0);
  const FString Block=M->Flow->ManualSaveBlock();
  if(!Block.IsEmpty()){Finish(false,TEXT("ordinary SARO manual save is blocked: ")+Block);return false;}
  Test.Age=Formation.Age;
  Test.Heading=Formation.Heading;
  Test.SavedLight=Formation.MapPosition(0);
  Test.PowerBack=F.SkyFaultClock();
  FString Error;
  const auto Written=M->Flow->WriteSave(TEXT("manual"),0,Error);
  FS47SaveStore Reader(M->Flow->Saves.Dir);
  Reader.Init();
  const auto Continue=Reader.ContinueSave();
  if(!Written||!Continue||Written->Id!=Continue->Id)
  {Finish(false,TEXT("the ordinary disk Continue could not find the mid-hold manual save: ")+Error);return false;}
  Test.Stage=2;
  M->Flow->OpenSave(*Continue);
  return true;
 }
 if(Test.Stage==2)
 {
  if(LeftNight!=30||!Formation.bActive||!Formation.bFinale||Formation.DepartureStarted()
     ||!FMath::IsNearlyEqual(Formation.Age,Test.Age,1e-6)||!FMath::IsNearlyEqual(Formation.Heading,Test.Heading,1e-9)
     ||!Formation.MapPosition(0).Equals(Test.SavedLight,.001)||!F.PowerFault()||!FMath::IsNearlyEqual(F.SkyFaultClock(),Test.PowerBack,1e-6)||!HasOneLine())
  {Finish(false,TEXT("Continue did not retain the exact formation phase, position, heading, power deadline and single OPS line"));return false;}
  Test.Stage=3;
  Test.WallResume=Now;
  Test.LastAge=Formation.Age;
  M->Player->Place(7,19,UE_DOUBLE_PI);
  UE_LOG(LogS47SkyVisitors,Display,TEXT("S47 finale test: disk Continue restored age %.3fs, heading %.9f, one OPS line and the original power deadline"),Test.Age,Test.Heading);
  return false;
 }
 if(Test.Stage==3)
 {
  if(!Formation.DepartureStarted()){Test.LastAge=Formation.Age;return false;}
  Test.MeasuredHold=Formation.Age-FS47SkyFormationState::LeaveGathered;
  Test.WallHold=Test.WallBeforeSave+(Now-Test.WallResume);
  const double Boundary=FS47SkyFormationState::LeaveGathered+47.;
  if(!Formation.bActive||!bShowBurst||Formation.GatheredHold()!=47.||Test.LastAge>=Boundary||Formation.Age<Boundary)
  {Finish(false,TEXT("the resumed departure did not begin at the 47-second boundary"));return false;}
  Test.Stage=4;
 }
 if(Test.Stage==4&&!Formation.bActive){Test.Stage=5;Test.FinishedAt=Now;}
 if(Test.Stage==5&&Now-Test.FinishedAt>=2.)
 {
  const bool bOnce=LeftNight==30&&HasOneLine()&&F.PowerFault()&&FMath::IsNearlyEqual(F.SkyFaultClock(),Test.PowerBack,1e-6)&&!Formation.bActive;
  Finish(bOnce,bOnce?TEXT("one departure completed after a 47-second hold; the OPS line and original power cut remained single")
                    :TEXT("the departure, OPS line or power deadline changed again after completing"));
 }
 return false;
}

void FS47SkyVisitors::StopFreeform()
{
 bFreeform=false;FreeformState.Looking=0;Formation.bActive=false;
 Sign=FSign(); // TURN-LIGHT-20261201 (review): the self-turn sign ends with the game (its points go with Hide below)
 if(!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed))Hide();
}
void FS47SkyVisitors::StepFreeform(double Dt)
{
 auto* Session=M?M->Freeform.Get():nullptr;
 if(!bFreeform||!Session||!Session->Active()||!M->World||!M->Player||!M->Web||M->Mode!=US47Main::EMode::Play){Hide();return;}
 if(Session->Held()){FreeformState.Looking=0;return;}
 if(FreeformState.Advance(Session->Day(),Session->Clock()))M->RequestAutosave();
 const FString Area=M->World->Area;
 const bool Outdoor=Area==TEXT("saro")||Area==TEXT("road")||Area==TEXT("station01")||Area==TEXT("diner")||Area==TEXT("roswell");
 StepFormation(Dt);
 // F10's preview draws over everything here: this branch used to return before ever reading it, so in Freeform it showed nothing.
 if(Preview.bEnabled&&Area!=PreviewArea)ClearPreview();
 if(Preview.bEnabled)
 {
  Preview.Advance(Preview.Stage,Dt,false);
  if(Preview.Completed[Preview.Stage-1])ClearPreview();
  else if(Outdoor){double Fade=0;int32 Count=0;Build();DrawTrack(Preview,PreviewShift,DevBoost(),Fade,Count);FreeformState.Looking=0;return;}
 }
 // These nine points are one set: while a formation is up the single high track keeps its time and is not drawn.
 if(Formation.bActive&&!Sign.bOn){if(Outdoor)DrawFormation(Dt,Area);else{HidePoints();Formation.Looking=0;}FreeformState.Looking=0;return;}
 // SELF-TURN-SIGN-20261124: the light answering the array's own turn has the sky to itself while it is up (half a minute)
 if(StepSign(Dt,Area,Outdoor)){FreeformState.Looking=0;return;}
 // AGENDA2-EYES-AWAY-20261124: one of their eyes out on the land holds the first point while it is there (the high track waits).
 if(StepEyesAway(Dt,Area,Outdoor)){FreeformState.Looking=0;return;}
 // Its time keeps going, and when the rules say it does not go under something else it is simply not drawn for that part.
 if(!FreeformState.Active()||!Outdoor||(M->Rhythm&&!M->Rhythm->Allow(TEXT("sky_high")))){Hide();FreeformState.Looking=0;return;}
 Build();if(!bBuilt){FreeformState.Looking=0;return;}
 const auto Cam=FS47Cam::Of(M->Player,30000);
 const double Fade=FMath::Clamp(FreeformState.Elapsed/4.,0.,1.)*FMath::Clamp((FS47FreeformSkyState::Duration-FreeformState.Elapsed)/8.,0.,1.);
 int32 Seen=0;FVector SeenAt=FVector::ZeroVector;
 for(int32 I=0;I<Points.Num();++I)
 {
  auto* B=Points[I].Get();if(!B)continue;
  const bool Live=I<FreeformState.Count()&&Fade>0;
  B->SetVisibility(Live);if(!Live||B->Elements.IsEmpty())continue;
  const FVector At=WorldPosition(FreeformState.Position(I),Area);
  const bool ClearWeather=M->Web->CloudSightClear(S47Three::ToUE(Cam.Pos),S47Three::ToUE(At));
  B->SetVisibility(ClearWeather);
  double Swell=1;const FVector Glint=DrawGlint(M,I+32,Cam.Pos,At,Swell);
  const float Half=float(5.*Swell*FMath::Tan(FMath::DegreesToRadians(Cam.Fov)/2)*FVector::Dist(Cam.Pos,At)/900.*100.);
  DressLight(B,I+32,GlintTime(M),Cam,At,Half,S47Three::Hex(0xe3eeed),Fade*3.,Glint); // D48-20261110: core, halo, streaks (was one disc)
  const FVector P=Cam.Project(At);
  if(ClearWeather&&Fade>=.6&&P.Z<1&&FMath::Abs(P.X)<.94&&FMath::Abs(P.Y)<.94&&ClearLine(Cam.Pos,At))
  {++Seen;SeenAt=At;}
 }
 if(FreeformState.ObservedPlaces.Contains(Area)||!FMath::IsFinite(Dt)||Dt<=0)return;
 FreeformState.Looking=Seen>0?FreeformState.Looking+FMath::Min(Dt,.2):0;
 if(FreeformState.Looking<.8||!Session->Director)return;
 FreeformState.ObservedPlaces.Add(Area);FreeformState.Looking=0;
 FS47FreeformObservation O;
 O.Id=FString::Printf(TEXT("high-sky.%d.%s"),FreeformState.Day,*Area);O.Event=TEXT("high_sky_track");O.Day=Session->Day();
 O.Clock=Session->Clock();
 FVector CompassDelta=SeenAt-Cam.Pos;
 if(Area==TEXT("station01"))CompassDelta=FVector(CompassDelta.Z,CompassDelta.Y,-CompassDelta.X);
 O.Bearing=FS47FreeformObservation::Direction(FVector::ZeroVector,CompassDelta);
 O.Place=Area==TEXT("saro")?TEXT("SARO / above the distant mesa"):Area==TEXT("road")?TEXT("Highway / distant horizon"):Area==TEXT("station01")?TEXT("Station 01 / distant horizon"):TEXT("Caliche / distant horizon");
 Session->Director->RetainObservation(O);M->RequestAutosave();
}

FS47SkyVisitors::FS47SkyVisitors(US47Main* InM) : M(InM)
{
 FParse::Value(FCommandLine::Get(), TEXT("S47SkyVisit="), TestStage);
 TestStage = FMath::Clamp(TestStage, 0, 5);
 bContract = FParse::Param(FCommandLine::Get(), TEXT("S47SkyVisitContract"));
 FParse::Value(FCommandLine::Get(), TEXT("S47SkyVisitProof="), ContractRoot);
 FS47SkyGlint::ReadCommandLine();
}
FS47SkyVisitors::~FS47SkyVisitors()
{
 for (auto& W : Points) if (W.IsValid()) W->DestroyComponent();
}
void FS47SkyVisitors::Begin(const S47J::FObj& Saved, bool bNewNight)
{
 ClearPreview();
 State.Begin(Saved, bNewNight); ObservationStep = 0; Hide();
 if (TestStage && !Saved.IsValid()) State.Begin(nullptr, true);
 if (State.bEnabled) Build();
}
void FS47SkyVisitors::Build()
{
 if (bBuilt || !M || !M->Web) return;
 auto* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
 if (!Glow) return;
 for (int32 I = 0; I < 9; ++I)
 {
  auto* B = NewObject<UMaterialBillboardComponent>(M->Web, *FString::Printf(TEXT("SkyVisitor%d"), I));
  B->SetupAttachment(M->Web->GetRootComponent()); B->SetMobility(EComponentMobility::Movable);
  // D48-20261110 (D46-26): four sprites a light (FS47SkyGlint::Sprites), each its own copy of the glow: the core first, as before.
  for (int32 E = 0; E < FS47SkyGlint::Sprites; ++E)
  {
   auto* D = UMaterialInstanceDynamic::Create(Glow, M->Web);
   D->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black);
   B->AddElement(D, nullptr, false, 50, 50, nullptr);
  }
  B->SetCollisionEnabled(ECollisionEnabled::NoCollision); B->SetCastShadow(false);
  B->RegisterComponent(); B->SetVisibility(false); Points.Add(B);
 }
 bBuilt = true;
}
// AGENDA2-EYES-AWAY-20261124 (S47AlienAgenda.h, «the eyes away from SARO»): now and then one of the low lights out on the land, low,
// sweeping a line and turning, searching; from week to week nearer the save's trail place. Lights only, the strange light's own look
// and the orbs' sound; it flees as the orbs do (FS47DuskOrb::FleeRange, FleeRise) and a player it flees from adds to the attention (as
// at SARO). Seen, it leaves the unknown's trace where it searched for the next days' counter (FS47FieldSources, cause unknown, the
// geiger's CauseDose). Never in the tutorial, on a calm night, on the big night's night; s47.alien.Agenda 0: never.
bool FS47SkyVisitors::StartEyesAway(bool bDev)
{
 auto* Session=M?M->Freeform.Get():nullptr;
 if(!Session||!Session->EventPlaces||!M->World||!M->Player)return false;
 const double Clock=Session->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock),Seed=Session->Seed();
 FVector2D Me;if(!Session->EventPlaces->PlayerRoad(Me))return false;
 const bool bFoot=!M->World->bDriving;
 FVector2D At;FString Id;
 const S47AlienAgenda::ETrail Trail=S47AlienAgenda::TrailOf(Seed);
 if(!S47AlienAgenda::EyesAwayPick(Session->EventPlaces->All(),Trail,Seed,Night,&Me,bFoot,At,Id))
 {
  if(!bDev)return false;
  // F10: the nearest place that fits and can be seen from here, else a little way off the way the player faces
  double Best=1e18;
  for(const FS47EventPlace& P:Session->EventPlaces->All())
  {
   if(!S47AlienAgenda::EyesAwayFits(P))continue;
   const double D=FVector2D::Distance(Me,FVector2D(P.X,P.Z));
   if(D>=S47AlienAgenda::EyesAwaySeeMinM&&D<=S47AlienAgenda::EyesAwaySeeMaxM&&D<Best){Best=D;At=FVector2D(P.X,P.Z);Id=P.Id;}
  }
  if(Id.IsEmpty()){At=Me+FVector2D(-FMath::Sin(M->Player->Yaw),-FMath::Cos(M->Player->Yaw))*250.;Id=TEXT("ahead");}
 }
 Away=FAway{.bOn=true,.bDev=bDev,.bSeen=false,.Age=0,.Flee=-1,.Looking=0,.Wait=0,.X=At.X,.Z=At.Y,
  .Heading=double(FS47NightRhythm::Roll(Seed,Night,0x45594844u))*2.*UE_DOUBLE_PI,.Night=Night,.ShownNight=Away.ShownNight,.OwedNight=Away.OwedNight,.CheckedNight=Away.CheckedNight,.Place=Id};
 bAwayAscending=false; // ORB-ASCENT-20261124
 Away.StartClock=Clock; // ORB-PHOTO-20261125
 if(!bDev){Away.ShownNight=Night;if(Away.OwedNight==Night)Away.OwedNight=0;M->RequestAutosave();}
 const FVector2D T=S47AlienAgenda::TrailAt(Trail);
 UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: agenda eyes away: place %s, distance to trail %.0f m (%s), phase %s, %.0f m from the player%s%s"),*Id,FVector2D::Distance(At,T),S47AlienAgenda::TrailName(Trail),
  S47AlienAgenda::PhaseName(S47AlienAgenda::Phase(Night)),FVector2D::Distance(At,Me),bFoot?TEXT(", on foot"):TEXT(", at the wheel"),bDev?TEXT(", F10"):TEXT(""));
 return true;
}
void FS47SkyVisitors::EndEyesAway()
{
 auto* Session=M?M->Freeform.Get():nullptr;
 if(Away.bSeen&&!Away.bDev&&Session&&Session->RulesLive())
 {
  bool bNew=false;
  const FString Src=Session->FieldSources.Ensure(Away.Night,TEXT("eyes_away"),Away.Place,Away.X,Away.Z,Session->Clock(),-1,&bNew);
  if(!Src.IsEmpty()&&bNew){Session->FieldSources.SetCause(Src,FS47FieldSources::ECause::Unknown);M->RequestAutosave();}
  UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: agenda eyes away: seen at %s, the ground there keeps it (%s)"),*Away.Place,*Src);
 }
 Away.bOn=false;Away.bDev=false;
 HidePoints();
 if(AwaySound)AwaySound->Stop(.4);
}
bool FS47SkyVisitors::DevEyesAway()
{
 auto* Session=M?M->Freeform.Get():nullptr;
 if(!bFreeform||!Session||!Session->Active()||!M->World)return false;
 const FString Area=M->World->Area;
 if(Area!=TEXT("saro")&&Area!=TEXT("road")&&Area!=TEXT("station01")&&Area!=TEXT("diner")&&Area!=TEXT("roswell"))return false;
 if(Away.bOn)EndEyesAway();
 ClearPreview();DevFormationStop();
 return StartEyesAway(true);
}
bool FS47SkyVisitors::DevEyesAwayLeave()
{
 if(!DevEyesAway())return false;
 // past its fade-in, three seconds before the end's climb
 Away.Age=FMath::Max(4.,S47AlienAgenda::EyesAwaySeconds-4.-3.);
 return true;
}
bool FS47SkyVisitors::StepEyesAway(double Dt,const FString& Area,bool bOutdoor)
{
 auto* Session=M?M->Freeform.Get():nullptr;
 if(!Session)return false;
 const double Clock=Session->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock),Seed=Session->Seed();
 const double H=S47NightTiers::NightHour(FMath::Fmod(Clock,86400.)/3600.);
 const bool bSees=bOutdoor&&!(Session->Taken&&Session->Taken->Indoors());
 const double Step=FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.;
 if(!Away.bOn)
 {
  // A night's that was never shown is owed to the next, once (one owed is not owed again).
  if(H>=S47AlienAgenda::EyesAwayToH&&Away.CheckedNight!=Night)
  {
   Away.CheckedNight=Night;
   if(Away.ShownNight!=Night&&Away.OwedNight!=Night&&S47AlienAgenda::EyesAwayNight(Seed,Night)&&!S47AlienAgenda::CrewAway(Night+1))
   {Away.OwedNight=Night+1;M->RequestAutosave();UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: agenda eyes away: night %d's not seen, owed to %d"),Night,Night+1);}
  }
  if(!Session->RulesLive()||Session->InTutorial()||!bSees||FreeformState.Active()||Preview.bEnabled||H<S47AlienAgenda::EyesAwayFromH||H>=S47AlienAgenda::EyesAwayToH)return false;
  if(!S47AlienAgenda::EyesAwayDue(Seed,Night,Away.ShownNight,Away.OwedNight)||Session->QuietNight(Night))return false;
  if(Session->Happenings&&Session->Happenings->BigPlan().Night==Night)return false;
  Away.Wait-=Step;if(Away.Wait>0)return false;
  Away.Wait=2.; // asked every two seconds: the player may come within sight of a place that fits
  if(!StartEyesAway(false))return false;
 }
 Away.Age+=Step;if(Away.Flee>=0)Away.Flee+=Step;
 if(Away.Age>=S47AlienAgenda::EyesAwaySeconds||Away.Flee>=FS47DuskOrb::FleeSeconds+.3){EndEyesAway();return false;}
 Build();
 if(!bBuilt||!bSees||!M->Player||!M->Web||Points.IsEmpty()){Away.bDrawn=false;HidePoints();if(AwaySound)AwaySound->Stop(.4);return true;}
 const FVector Q=S47AlienAgenda::EyesAwayAt(FVector2D(Away.X,Away.Z),Away.Heading,Away.Age);
 FVector W=S47OpenLand::FromRoad(Area,Q.X,Q.Y);
 // ORB-ASCENT-20261124 (s47.orb.AscentSound): at its end it goes straight up where it used to fade out (from where the fade began)
 const bool bAscent=FS47OrbAscent::On();
 const double Leave=bAscent&&Away.Flee<0&&Away.Age>=S47AlienAgenda::EyesAwaySeconds-4.?Away.Age-(S47AlienAgenda::EyesAwaySeconds-4.):-1;
 W.Y=S47FarmWorld::FloorRoad(Q.X,Q.Y)+Q.Z+(Area==TEXT("station01")?S47Geo::STATION_DY():0.);
 const FVector Base=W;
 W.Y+=Away.Flee>=0?FS47DuskOrb::FleeRise(Away.Flee):Leave>=0?FS47OrbAscent::Rise(Leave,FS47OrbAscent::LeavePace):0.;
 const double Level=Leave>=0?FS47OrbAscent::Shown(Leave,FS47OrbAscent::LeaveSeconds):S47AlienAgenda::EyesAwayLevel(Away.Age)*(Away.Flee>=0?FMath::Clamp(1.-Away.Flee/FS47DuskOrb::FleeSeconds,0.,1.):1.);
 const FS47Cam Cam=FS47Cam::Of(M->Player,30000);
 if(bAscent&&(Away.Flee>=0||Leave>=0)&&!bAwayAscending)
 {
  bAwayAscending=true;
  AwayAscent.Begin(M->Audio,Base,Cam.Pos,Away.Flee>=0?FS47DuskOrb::FleeSeconds:FS47OrbAscent::LeaveSeconds,Away.Flee>=0?1.:FS47OrbAscent::LeavePace,Away.Flee>=0?Away.Flee:Leave,uint32(Seed*13+Night*7));
 }
 for(int32 I=1;I<Points.Num();++I)if(auto* B=Points[I].Get())B->SetVisibility(false);
 auto* B=Points[0].Get();
 const bool bClear=Level>0&&B&&!B->Elements.IsEmpty()&&M->Web->CloudSightClear(S47Three::ToUE(Cam.Pos),S47Three::ToUE(W));
 if(B)B->SetVisibility(bClear);
 if(bClear)
 {
  double Swell=1;const FVector Glint=DrawGlint(M,48,Cam.Pos,W,Swell);
  const float Half=float(4.*Swell*FMath::Tan(FMath::DegreesToRadians(Cam.Fov)/2)*FVector::Dist(Cam.Pos,W)/900.*100.);
  DressLight(B,48,GlintTime(M),Cam,W,Half,S47Three::Hex(0xfff1d8),Level*3.,Glint);
 }
 // ORB-PHOTO-20261125: drawn now, and how fast it closes on the player, for the camera (AwayPhoto)
 {
  const double Dist=FVector::Dist(M->Player->Pos,W);
  if(Away.PrevDist>=0&&Step>0)Away.Closing=FMath::Lerp(Away.Closing,(Away.PrevDist-Dist)/Step,FMath::Clamp(Step*2.,0.,1.));
  Away.PrevDist=Dist;Away.bLeaving=Leave>=0;Away.bDrawn=bClear;
 }
 if(!AwaySound)AwaySound=MakeUnique<FS47StrangeSound>(ES47StrangeKind::Orb,true,true);
 AwaySound->Frame(M,true,{W},{Level},Cam.Pos,Step);
 // Seen: in the view a second with clear sight. It keeps that for its trace.
 const FVector P=Cam.Project(W);
 const bool bInView=bClear&&Level>=.5&&P.Z<1&&FMath::Abs(P.X)<.94&&FMath::Abs(P.Y)<.94&&ClearLine(Cam.Pos,W);
 Away.Looking=bInView?Away.Looking+FMath::Min(Step,.2):0;
 // DALE-ORBHINT-20261124: seen, it is Dale's to have a word about if he is called soon after (each second it stays in view)
 if(Away.Looking>=1.&&!Away.bDev&&Session->Predecessor)Session->Predecessor->LightsSeen(Clock,true);
 if(!Away.bSeen&&Away.Looking>=1.){Away.bSeen=true;UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: agenda eyes away: seen over %s at %.0f m"),*Away.Place,FVector::Dist(Cam.Pos,W));}
 // Too near, and it is gone straight up, as at SARO; they saw the player (the attention, S47AlienAgenda::EyesSeen).
 if(Away.Flee<0&&Level>.5&&FVector::Dist(M->Player->Pos,W)<FS47DuskOrb::FleeRange)
 {
  Away.Flee=0;
  const double Points2=S47AlienAgenda::EyesSeen(Night);
  if(!Away.bDev&&Points2>0&&Session->RulesLive()&&Session->Attention)Session->Attention->Add(Points2,TEXT("seen close by a low light"),FS47Attention::EKind::Lights);
  UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: agenda eyes away: startled at %.1f s"),Away.Age);
 }
 return true;
}
// SELF-TURN-SIGN-20261124 (S47SkyVisitors.h)
static TAutoConsoleVariable<int32> CVarSelfTurnSign(TEXT("s47.array.SelfTurnSign"),1,
 TEXT("SELF-TURN-SIGN-20261124: 1 (default): when the array turns by itself (00:41 on night 1) the dishes turn visibly at SARO and a light answers low in the sky on the same bearing for about half a minute, then goes straight up with the low lights' whoosh and boom; seen from SARO and the road south of it. 0: as before (toasts only)."));
bool S47SelfTurnSign::On(){return CVarSelfTurnSign.GetValueOnAnyThread()!=0;}
// TURN-LIGHT-20261201 (S47SkyVisitors.h)
static TAutoConsoleVariable<int32> CVarTurnLightShow(TEXT("s47.array.TurnLightShow"),1,
 TEXT("TURN-LIGHT-20261201 (Tom: only luck that he saw the light go up when the array turned on night 1): 1 (default): the light that answers the array's own turn keeps hanging after its half minute until it can be seen from where the player is (the yard, or a window facing it; at most two minutes more), then the camera glance takes the view to it as the second half of the turn (no extra take counted) and it climbs twice as long and high. 0: exactly as before (the climb at 30 s, 2.2 s, no glance)."));
bool S47SelfTurnSign::ShowOn(){return CVarTurnLightShow.GetValueOnAnyThread()!=0;}
bool FS47SkyVisitors::StartSelfTurnSign(double Az,double El,bool bIndoors)
{
 auto* Session=M?M->Freeform.Get():nullptr;
 if(!S47SelfTurnSign::On()||!bFreeform||!Session||!Session->Active()||!M->World||!M->Player||!FMath::IsFinite(Az))return false;
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 FVector2D Me(SaroX,SaroZ);const bool bMe=Session->EventPlaces&&Session->EventPlaces->PlayerRoad(Me);
 const FVector2D At=S47SelfTurnSign::At(SaroX,SaroZ,Az);
 const FString Area=M->World->Area;
 const bool bDrawn=Area==TEXT("saro")||Area==TEXT("road")||Area==TEXT("station01")||Area==TEXT("diner")||Area==TEXT("roswell");
 const double FromSaro=bMe?FVector2D::Distance(Me,FVector2D(SaroX,SaroZ)):-1.;
 if(!bDrawn)
 {
  UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: self-turn sign: bearing %03.0f, elevation %.1f, player %.0f m from SARO, indoors %d, seen 0 (in %s: nothing of the sky from there; the printer's strip and Dale keep it)"),
   Az,S47SelfTurnSign::SkyEl(El),FromSaro,bIndoors?1:0,*Area);
  return false;
 }
 if(Away.bOn)EndEyesAway();
 ClearPreview();
 Sign=FSign();Sign.bOn=true;Sign.bIndoors=bIndoors;Sign.X=At.X;Sign.Z=At.Y;Sign.Az=Az;Sign.El=S47SelfTurnSign::SkyEl(El);Sign.FromSaro=FromSaro;
 // as high over the land as it stands SkyEl up from SARO's eye
 Sign.Y=S47FarmWorld::FloorRoad(SaroX,SaroZ)+1.6+S47SelfTurnSign::Height(El);
 UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: self-turn sign: up at %03.0f, %.1f up from SARO, %.0f m out (the player in %s)"),Az,Sign.El,S47SelfTurnSign::Range,*Area);
 return true;
}
void FS47SkyVisitors::EndSign()
{
 if(!Sign.bOn)return;
 UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: self-turn sign: bearing %03.0f, elevation %.1f, player %.0f m from SARO, indoors %d, seen %d"),Sign.Az,Sign.El,Sign.FromSaro,Sign.bIndoors?1:0,Sign.bSeen?1:0);
 Sign.bOn=false;
 HidePoints();
}
bool FS47SkyVisitors::StepSign(double Dt,const FString& Area,bool bOutdoor)
{
 if(!Sign.bOn)return false;
 const double Step=FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.;
 Sign.Age+=Step;
 const bool bAscent=FS47OrbAscent::On();
 // TURN-LIGHT-20261201 (s47.array.TurnLightShow): the climb waits for the player (ClimbAt, set below where he can see it), and is longer
 const bool bShow=S47SelfTurnSign::ShowOn();
 const double Hang=S47SelfTurnSign::HangSeconds,Climb=FS47OrbAscent::LeaveSeconds*(bShow?S47SelfTurnSign::ClimbK:1.),Out=bAscent?Climb:3.;
 if(!bShow&&Sign.ClimbAt<0&&S47SelfTurnSign::ClimbNow(false,Sign.Age,false))Sign.ClimbAt=Hang; // (as before: at the hang's end)
 if(Sign.ClimbAt>=0&&Sign.Age>=Sign.ClimbAt+Out+.3){EndSign();return false;}
 Build();
 // (a building's walls hide it by themselves: the window path carries it; nothing of it in an area with no sky of the land. Inside SARO's
 // building the area is "saro", an outdoor one: the light is drawn there and the sight below is traced through the windows' glass.)
 if(!bBuilt||!bOutdoor||!M->Player||!M->Web||Points.IsEmpty())
 {
  HidePoints();Sign.Looking=0;Sign.bSight=false;Sign.SightAt=-1;
  // (nothing of it to be seen from here: the wait only runs out, ClimbNext with no sight)
  if(bShow&&Sign.ClimbAt<0&&S47SelfTurnSign::ClimbNext(true,Sign.Age,false,false,ES47GlanceReady::Free)==S47SelfTurnSign::EClimb::Go)
  {
   Sign.ClimbAt=Sign.Age;
   UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: self-turn sign: climb at %.0f s (%s)"),Sign.Age,TEXT("the wait for the player is spent, out of its sight"));
  }
  return true;
 }
 FVector W=S47OpenLand::FromRoad(Area,Sign.X,Sign.Z);
 W.Y=Sign.Y+(Area==TEXT("station01")?S47Geo::STATION_DY():0.);
 const FVector Base=W;
 const FS47Cam Cam=FS47Cam::Of(M->Player,30000);
 // TURN-LIGHT-20261201: the hang over, the climb starts once the light can be seen from here (the yard, a window that faces it) and the
 // glance is free; not in the picture now, the glance takes the view to it first (the array's turn, its second half) and the climb
 // starts as the view arrives (S47SelfTurnSign::ClimbNext). The sight is traced every SightEvery seconds, not each frame.
 // (looked at each SightEvery: the trace, the glance's readiness and a glance that would not start are not asked each frame)
 if(bShow&&Sign.ClimbAt<0&&Sign.Age>=Hang&&(Sign.SightAt<0||Sign.Age-Sign.SightAt>=S47SelfTurnSign::SightEvery))
 {
  Sign.SightAt=Sign.Age;
  Sign.bSight=ClearLine(Cam.Pos,Base);
  const FVector OnScreen=Cam.Project(Base);
  const bool bInPicture=Sign.bSight&&OnScreen.Z<1&&FMath::Abs(OnScreen.X)<.94&&FMath::Abs(OnScreen.Y)<.94;
  const TCHAR* NotYet=TEXT("");
  FS47Glance& Gl=FS47Glance::Of(M);
  const ES47GlanceReady Ready=Gl.Ready(ES47GlanceKind::ArrayTurn,true,NotYet);
  const S47SelfTurnSign::EClimb Next=S47SelfTurnSign::ClimbNext(true,Sign.Age,Sign.bSight,bInPicture,Ready);
  const bool bSpent=Sign.Age>=Hang+S47SelfTurnSign::WaitMax;
  ES47GlanceDo Did=ES47GlanceDo::None;
  double Lead=-1;
  if(Next==S47SelfTurnSign::EClimb::Go)Lead=0;
  else if(Next==S47SelfTurnSign::EClimb::Glance)
  {
   FVector Aim=Base;Aim.Y+=FS47OrbAscent::Rise(S47SelfTurnSign::AimAt,FS47OrbAscent::LeavePace);
   Did=Gl.Request(Aim,ES47GlanceKind::ArrayTurn,TEXT("the light on the array's line goes up"),true,true);
   if(Did==ES47GlanceDo::Take){double TIn=0,THold=0,TOut=0,TFov=1;S47Glance::FollowShape(ES47GlanceKind::ArrayTurn,TIn,THold,TOut,TFov);Lead=TIn;}
   else if(Did==ES47GlanceDo::Cue||bSpent)Lead=0; // (the camera would not start: tried again at the next look, until the wait is spent)
  }
  if(Lead>=0)
  {
   Sign.ClimbAt=Sign.Age+Lead;
   UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: self-turn sign: climb at %.1f s, seen from here %d, in the picture %d, glance %s (%s)"),
    Sign.ClimbAt,Sign.bSight?1:0,bInPicture?1:0,S47Glance::DoName(Did),Ready==ES47GlanceReady::Free?TEXT("free"):NotYet);
  }
 }
 const double Leave=Sign.ClimbAt>=0&&Sign.Age>=Sign.ClimbAt?Sign.Age-Sign.ClimbAt:-1.;
 if(Leave>=0&&bAscent)W.Y+=FS47OrbAscent::Rise(Leave,FS47OrbAscent::LeavePace);
 const double Level=Leave<0?S47SelfTurnSign::Level(Sign.Age):bAscent?FS47OrbAscent::Shown(Leave,Climb)*.8:FMath::Clamp(1.-Leave/Out,0.,1.)*.8;
 if(bAscent&&Leave>=0&&!Sign.bAscending)
 {
  Sign.bAscending=true;
  SignAscent.Begin(M->Audio,Base,Cam.Pos,Climb,FS47OrbAscent::LeavePace,Leave,uint32(FMath::RoundToInt(Sign.Az)*31+17));
 }
 for(int32 I=1;I<Points.Num();++I)if(auto* P=Points[I].Get())P->SetVisibility(false);
 auto* B=Points[0].Get();
 const bool bClear=Level>0&&B&&!B->Elements.IsEmpty()&&M->Web->CloudSightClear(S47Three::ToUE(Cam.Pos),S47Three::ToUE(W));
 if(B)B->SetVisibility(bClear);
 if(bClear)
 {
  double Swell=1;const FVector Glint=DrawGlint(M,49,Cam.Pos,W,Swell);
  const float Half=float(4.*Swell*FMath::Tan(FMath::DegreesToRadians(Cam.Fov)/2)*FVector::Dist(Cam.Pos,W)/900.*100.);
  DressLight(B,49,GlintTime(M),Cam,W,Half,S47Three::Hex(0xe3f2ff),Level*3.,Glint);
 }
 const FVector P=Cam.Project(W);
 const bool bInView=bClear&&Level>=.4&&P.Z<1&&FMath::Abs(P.X)<.94&&FMath::Abs(P.Y)<.94&&ClearLine(Cam.Pos,W);
 Sign.Looking=bInView?Sign.Looking+FMath::Min(Step,.2):0;
 if(!Sign.bSeen&&Sign.Looking>=1.){Sign.bSeen=true;UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: self-turn sign: in view at %.0f m"),FVector::Dist(Cam.Pos,W));}
 return true;
}
bool S47SelfTurnSign::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool bGood,const TCHAR* What){bOk&=bGood;Lines.Add(FString::Printf(TEXT("%s self-turn sign: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),What));};
 // (a, b) where it hangs: on the bearing, low in the south for 173, four to eight degrees up from SARO, higher from nearer
 const FVector2D A=At(0,0,173.);
 const double Up=FMath::RadiansToDegrees(FMath::Atan2(Height(4.),Range));
 const double FromRoad=FMath::RadiansToDegrees(FMath::Atan2(Height(4.),Range-1500.));
 const double Az=FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(A.X,-A.Y))+360.,360.);
 Check(FMath::IsNearlyEqual(Az,173.,.01)&&A.Y>2900.&&FMath::IsNearlyEqual(Up,6.,.01)&&SkyEl(0.)==4.&&SkyEl(30.)==8.&&SkyEl(4.)==6.&&FromRoad>Up&&FromRoad<20.,
  TEXT("(b) the light hangs on the turn's bearing, 6 degrees up from SARO (4 to 8), a little higher from the road south of it"));
 // (b) its look: in over three seconds, a faint pulse, never out while it hangs
 bool bPulse=Level(-1.)==0.&&Level(0.)==0.;double Lo=1,Hi=0;
 for(double T=FadeIn;T<HangSeconds;T+=.1){const double L=Level(T);Lo=FMath::Min(Lo,L);Hi=FMath::Max(Hi,L);}
 bPulse&=Lo>=.59&&Hi<=1.&&Hi-Lo>.3&&Level(1.5)<Level(FadeIn+.6)+.01;
 Check(bPulse&&HangSeconds>=20.&&HangSeconds<=40.,TEXT("(b) it hangs 20 to 40 s, comes in over three seconds and pulses faintly (0.6 to 1), never out"));
 // (a, d) once: due from the turn's hour for a quarter of an hour, not again, not slept through, not over a danger, never switched off
 const double T=24.+41./60.;
 Check(Due(true,T,T,false,false,false)&&Due(true,T+.2,T,false,false,false)&&!Due(true,T-.01,T,false,false,false)&&!Due(true,T+LateHours,T,false,false,false)
  &&!Due(true,T,T,true,false,false)&&!Due(true,T,T,false,true,false)&&!Due(true,T,T,false,false,true)&&!Due(false,T,T,false,false,false),
  TEXT("(a, d) due once, from the turn's hour for a quarter of an hour; not when shown, slept through, busy with a danger, or switched off"));
 // TURN-LIGHT-20261201: off, the climb at the hang's end as before; on, it waits there until the light can be seen, at most WaitMax
 Check(!ClimbNow(false,HangSeconds-.1,false)&&ClimbNow(false,HangSeconds,false)&&!ClimbNow(true,HangSeconds-.1,true)&&ClimbNow(true,HangSeconds,true)
  &&!ClimbNow(true,HangSeconds+WaitMax-.1,false)&&ClimbNow(true,HangSeconds+WaitMax,false)&&ClimbK>=1.&&FS47OrbAscent::Rise(FS47OrbAscent::LeaveSeconds*ClimbK,FS47OrbAscent::LeavePace)>400.,
  TEXT("(TURN-LIGHT) the climb waits for the light to be seen from where the player is, at most two minutes; off, at the hang's end; on, it goes some 500 m up"));
 // TURN-LIGHT-20261201 (review): the decision StepSign takes each look, a passing refusal of the glance deferring the climb
 {
  using EC=EClimb;using ER=ES47GlanceReady;
  const double H=HangSeconds,Late=HangSeconds+WaitMax;
  Check(ClimbNext(true,H-.1,true,false,ER::Free)==EC::Wait&&ClimbNext(false,H,false,false,ER::Wait)==EC::Go
   &&ClimbNext(true,H+5,false,false,ER::Free)==EC::Wait&&ClimbNext(true,Late,false,false,ER::Free)==EC::Go
   &&ClimbNext(true,H+5,true,false,ER::Free)==EC::Glance&&ClimbNext(true,Late+3,true,false,ER::Free)==EC::Glance
   &&ClimbNext(true,H+5,true,false,ER::Wait)==EC::Wait&&ClimbNext(true,Late,true,false,ER::Wait)==EC::Go
   &&ClimbNext(true,H+5,true,true,ER::Wait)==EC::Go&&ClimbNext(true,H+5,true,false,ER::Never)==EC::Go&&ClimbNext(true,FMath::Sqrt(-1.),true,false,ER::Free)==EC::Wait,
   TEXT("(TURN-LIGHT) after the hang: hidden from here it waits; seen and the glance free, the view is taken; a menu, Dale or a held camera defers it; already in the picture or no glance here, it climbs; the wait spent, it climbs anyway; off, at the hang's end"));
 }
 return bOk;
}
// FX-LIFT-SKY-20261125 (s47.fx.SkyGlow; S47FxLift.h). Every way the nine points are drawn ends in DressLight, which places the billboard
// and colours its four sprites; this reads that back once a frame (where it is, the core's size and colour) and puts an NS_S47_Glow
// there in the drone lights' look: core, halo and slow rays, motes only within 400 m, and a weak hazed point light under 300 m. The
// sprite keeps its core (the field camera's picture and the depth test have it as before), its halo is lowered to a third and its glare
// streaks go (the glow's rays take their place). Off, absent (or -S47FxOff), or F10's plain comparison: nothing here is touched.
void FS47SkyVisitors::LiftSync()
{
 using namespace S47FxLift;
 const bool bWant=SkyGlowOn()&&!FS47SkyGlint::Plain()&&bBuilt&&M&&M->Web&&M->Player&&!Points.IsEmpty();
 if(!bWant){if(Lift)Lift->Hide();LiftWrote.Reset();return;}
 if(!Lift)Lift=MakeUnique<FS47FxGlowPool>();
 if(!Lift->Build(M->Web,Points.Num(),MaxNearLights,TEXT("S47SkyGlow"))){LiftWrote.Reset();return;}
 const FVector EyeUE=M->Player->EyeUE();
 const bool bLowFx=S47FxPass::Tier(M)==S47FxPass::ETier::Low||(M->Flow&&M->Flow->Graphics.Effects==0);
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const double Time=GlintTime(M);
 if(LiftWrote.Num()!=Points.Num()*(FS47SkyGlint::Sprites-1))LiftWrote.Init(FLinearColor(-1,-1,-1,-1),Points.Num()*(FS47SkyGlint::Sprites-1));
 Lift->SetFlicker(true,Time,EyeUE); // SKY-FLICKER-20261125 (S47SkyFlicker.h): the aircraft character and the flare layer (s47.fx.SkyFlicker 0: as before)
 Lift->Begin();
 for(int32 I=0;I<Points.Num()&&I<Lift->Num();++I)
 {
  UMaterialBillboardComponent* B=Points[I].Get();
  if(!B||!B->IsVisible()||B->Elements.Num()<FS47SkyGlint::Sprites)continue;
  auto* Core=Cast<UMaterialInstanceDynamic>(B->Elements[0].Material);if(!Core)continue;
  FLinearColor C=FLinearColor::Black;Core->GetVectorParameterValue(TEXT("Color"),C);
  const double Lum=FMath::Max3(C.R,C.G,C.B);if(!(Lum>1e-4))continue;
  const FVector AtUE=B->GetComponentLocation();
  const double Dist=FVector::Dist(AtUE,EyeUE)/100.;
  // FX-LIFT-R2: sized on the halo sprite (round 1 used the core's, and the glow's halo and rays hid inside the core)
  const FGlow G=SkyGlow(FMath::Max(B->Elements[0].BaseSizeX,B->Elements[1].BaseSizeX),Lum,Dist,bLowFx,bCalm);
  // FX-LIFT-R2: drawn on the same line of sight but no further than 300 m, its size scaled to match (round 2's log: a glow 4 to 10 km out
  // wanted 110 to 180 m but was drawn at the system's 3.6 m: a speck)
  // (and near enough that it fits the system's own sprite size, MaxCoreCm: the sprites do not grow with the component's scale)
  const double Near=FMath::Min3(1.,30000./FMath::Max(1.,FVector::Dist(AtUE,EyeUE)),MaxCoreCm*.95/FMath::Max(1.,G.SizeCm));
  const FVector GlowAt=EyeUE+(AtUE-EyeUE)*Near;
  FGlow GNear=G;GNear.SizeCm=FMath::Max(20.,G.SizeCm*Near);
  Lift->Put(I,GlowAt,FLinearColor(float(C.R/Lum),float(C.G/Lum),float(C.B/Lum),1.f),GNear,I*1.7+(bCalm?0.:FMath::Fmod(Time,3600.)*.35),Dist,NearK(Dist),bLowFx,bCalm);
  // the sprite: its halo to a third, its streaks gone; each lowered once from what DressLight wrote (not again while it stands)
  if(!SkyGlowKeepsSprite())for(int32 E=1;E<FS47SkyGlint::Sprites;++E)
  {
   auto* D=Cast<UMaterialInstanceDynamic>(B->Elements[E].Material);if(!D)continue;
   FLinearColor Was=FLinearColor::Black;D->GetVectorParameterValue(TEXT("Color"),Was);
   FLinearColor& Wrote=LiftWrote[I*(FS47SkyGlint::Sprites-1)+E-1];
   if(Was.Equals(Wrote,1e-6f))continue;
   Wrote=E==1?Was*.33f:FLinearColor::Black;Wrote.A=Was.A;
   D->SetVectorParameterValue(TEXT("Color"),Wrote);
  }
  B->MarkRenderStateDirty();
 }
 Lift->End();
}
void FS47SkyVisitors::HidePoints()
{
 for (auto& B : Points) if (B.IsValid()) B->SetVisibility(false);
 if (FormationSound) FormationSound->Stop(1.5);
}
void FS47SkyVisitors::Hide()
{
 State.Looking = 0; ObservationStep = 0;
 HidePoints();
}
void FS47SkyVisitors::ClearPreview()
{
 if (!Preview.bEnabled) return;
 Preview = {}; PreviewArea.Reset();
 HidePoints();
}
void FS47SkyVisitors::DevStage(int32 Stage)
{
 ClearPreview();
 Stage = FMath::Clamp(Stage, 0, 5);
 if (!Stage || !M || !M->World || M->Mode != US47Main::EMode::Play) return;
 DevFormationStop();
 Preview.Begin(nullptr, true);
 Preview.Stage = Stage; Preview.Occurred[Stage - 1] = true;
 PreviewArea = M->World->Area;
 // The natural light is no longer on screen: a partial gaze cannot bridge a preview.
 State.Looking = 0; ObservationStep = 0;
 PreviewShift = FVector::ZeroVector;
 // Story's tracks are over SARO's north, where its nights are watched from and its contract holds them. Freeform can be anywhere:
 // there the middle of the track is brought to high up ahead of the player, or asking for it from elsewhere would show empty sky.
 if (bFreeform && M->Player)
 {
  const int32 N = FS47SkyVisitorState::Count(Stage);
  FVector Mean = FVector::ZeroVector;
  for (int32 I = 0; I < N; ++I) Mean += WorldPosition(FS47SkyVisitorState::MapPosition(Stage, I, FS47SkyVisitorState::Duration(Stage) * .25), PreviewArea);
  // The view's own direction: at the wheel the walker's yaw is not where the driver looks.
  const FS47Cam Cam = FS47Cam::Of(M->Player, 30000);
  const FVector Flat = FVector(Cam.Forward.X, 0, Cam.Forward.Z).GetSafeNormal();
  const FVector Ahead = Flat.IsNearlyZero() ? FVector(-FMath::Sin(M->Player->Yaw), 0, -FMath::Cos(M->Player->Yaw)) : Flat;
  PreviewShift = Cam.Pos + Ahead * 1500. + FVector(0, 420, 0) - Mean / FMath::Max(1, N);
 }
 HidePoints();
 UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky preview stage %d in %s, freeform %d, %d lights, moved %s"), Stage, *PreviewArea, bFreeform ? 1 : 0, FS47SkyVisitorState::Count(Stage), *PreviewShift.ToCompactString());
}
double FS47SkyVisitors::DevBoost() const
{
 // Asked for in the day: a point of light against the bright sky would look as if nothing happened.
 const double Day = M && M->Life && M->Life->Sky ? FMath::Clamp(M->Life->Sky->Daylight(), 0., 1.) : 0.;
 return 1. + 14. * Day;
}
bool FS47SkyVisitors::DevFormation(ES47SkyForm InForm, int32 Pace, double InLateral, double InHeight)
{
 if (!M || !M->World || !M->Player || !M->Web || M->Mode != US47Main::EMode::Play) return false;
 const FString Area = M->World->Area;
 if (Area != TEXT("saro") && Area != TEXT("road") && Area != TEXT("station01") && Area != TEXT("diner") && Area != TEXT("roswell")) return false;
 ClearPreview();
 // Across the view, in the map's own terms, so it reads the same from the station's turned ground.
 const FS47Cam Cam = FS47Cam::Of(M->Player, 30000);
 const FVector Flat = FVector(Cam.Forward.X, 0, Cam.Forward.Z).GetSafeNormal();
 const FVector Ahead = Flat.IsNearlyZero() ? FVector(-FMath::Sin(M->Player->Yaw), 0, -FMath::Cos(M->Player->Yaw)) : Flat;
 const FVector Here = MapPoint(Cam.Pos, Area);
 const FVector Out = (MapPoint(Cam.Pos + Ahead * 100., Area) - Here).GetSafeNormal();
 // Side (cos h, -sin h) is out in front of the player, and the way along it crosses from one hand to the other.
 Formation.StartDev(InForm, Pace, Here.X, Here.Z, FMath::Atan2(-Out.Z, Out.X), FMath::Clamp(InLateral, 800., 12000.), FMath::Clamp(InHeight, 150., 4000.));
 UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky formation %s, developer, %s%s, %d lights, in %s"), FS47SkyFormationState::Name(InForm), Formation.bFast ? TEXT("fast") : TEXT("slow"), Formation.bVanish ? TEXT(", goes out") : TEXT(""), Formation.Lights, *Area);
 return true;
}
// N-79: the leaving's bearing. With s47.tension.LeaveYours 0 or fewer than three follows on record it is the fixed 305 (and nothing is
// frozen, so a later follow can still count); otherwise the place they followed most, kept from the first use on.
// The follows from the shared study log: the entries with a known position, each as bearing and distance from SARO and the place's name.
static TArray<S47AlienAgenda::FFollow> FollowsFromStudy(const TArray<S47Dossier::FStudy>& Log)
{
 TArray<S47AlienAgenda::FFollow> Out;
 for (const S47Dossier::FStudy& S : Log)
 {
  if (!S.bAt) continue;
  if (FVector2D::Distance(FVector2D(S47Geo::SARO_IN_ROAD.X, S47Geo::SARO_IN_ROAD.Z), FVector2D(S.RoadX, S.RoadZ)) < 400.) continue; // at SARO itself is no place to leave over
  S47AlienAgenda::FFollow F; F.Night = S.Night; F.Clock = S.Clock; F.Place = S.Place;
  F.Deg = FS47Places::AzimuthOf(S47Geo::SARO_IN_ROAD.X, S47Geo::SARO_IN_ROAD.Z, S.RoadX, S.RoadZ);
  F.DistM = FVector2D::Distance(FVector2D(S47Geo::SARO_IN_ROAD.X, S47Geo::SARO_IN_ROAD.Z), FVector2D(S.RoadX, S.RoadZ));
  Out.Add(F);
 }
 return Out;
}
double FS47SkyVisitors::LeaveBearingNow(bool bFreeze)
{
 if (!S47Tension::LeaveYoursOn()) return S47AlienAgenda::LeaveBearing;
 if (LeaveDeg >= 0.) return LeaveDeg;
 const TArray<S47AlienAgenda::FFollow> Fs = FollowsFromStudy(S47UfoTropes::Routes().Study);
 const double Deg = S47AlienAgenda::LeaveBearingFor(Fs, S47AlienAgenda::LeaveBearing);
 if (bFreeze) LeaveDeg = Deg; // frozen even when it is the 305 fallback
 return Deg;
}
bool FS47SkyVisitors::StartAgendaShow(int32 InShow, bool bDev, FVector* OutAim)
{
 if (InShow < 1 || InShow > 2 || !M || !M->World || !M->Player || !M->Web || M->Mode != US47Main::EMode::Play) return false;
 const FString Area = M->World->Area;
 // Over the array: seen from SARO's yard and from the road (and, for a developer's picture, from STATION 01's ground).
 if (Area != TEXT("saro") && Area != TEXT("road") && !(bDev && Area == TEXT("station01"))) return false;
 if (!bDev && Formation.bActive) return false;
 ClearPreview();
 double X = 0, Z = 0; S47OpenLand::RoadOf(TEXT("saro"), 9, 0, X, Z);
 const double Y = S47FarmWorld::FloorRoad(X, Z) + FS47SkyFormationState::ShowUp;
 const double Brg = LeaveBearingNow(!bDev); // (F10 never freezes the real leaving's bearing)
 Formation.StartShow(InShow, X, Y, Z, Brg);
 bShowBurst = false;
 if (OutAim) *OutAim = WorldPosition(Formation.ShowAt(InShow, 0, Formation.Lights, InShow == 1 ? FS47SkyFormationState::LeaveGathered : FS47SkyFormationState::BackWinked + 20., X, Y, Z, Formation.Heading), Area);
 UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: agenda show: the lights %s over the array, bearing %03d, %d lights, in %s%s"), InShow == 1 ? TEXT("leave") : TEXT("come back"), S47AlienAgenda::NoFortySevenDeg(Brg), Formation.Lights, *Area, bDev ? TEXT(" (developer)") : TEXT(""));
 return true;
}
void FS47SkyVisitors::DevFormationStop()
{
 if (Formation.bActive && Formation.bDev) { Formation.bActive = false; HidePoints(); }
}

bool FS47SkyVisitors::DevHighTrack()
{
 auto* Session = M ? M->Freeform.Get() : nullptr;
 if (!bFreeform || !Session || !Session->Active()) return false;
 ClearPreview(); DevFormationStop();
 // Its day first, so that the next Advance does not draw over what is set here; Elapsed follows from Start on the next step.
 FreeformState.Advance(Session->Day(), Session->Clock());
 FreeformState.bChosen = true; FreeformState.Start = Session->Clock(); FreeformState.Elapsed = 0; FreeformState.ObservedPlaces.Reset();
 return true;
}
bool FS47SkyVisitors::AwayPhoto(FVector& OutAt, bool& bOutComing, double& OutStart) const
{
 if (!Away.bOn || Away.bDev || !Away.bDrawn || Points.IsEmpty()) return false;
 const auto* B = Points[0].Get();
 if (!B || !B->IsRegistered() || !B->IsVisible()) return false;
 OutAt = S47Three::ToThree(B->GetComponentLocation());
 bOutComing = S47OrbPhoto::Coming(Away.Closing, Away.Flee >= 0, Away.bLeaving);
 OutStart = Away.StartClock;
 return true;
}
TArray<FVector> FS47SkyVisitors::ShownPoints() const
{
 TArray<FVector> Out;
 for (const auto& W : Points) if (const auto* B = W.Get()) if (B->IsRegistered() && B->IsVisible()) Out.Add(S47Three::ToThree(B->GetComponentLocation()));
 return Out;
}
TArray<FLinearColor> FS47SkyVisitors::ShownColors() const
{
 TArray<FLinearColor> Out;
 for (const auto& W : Points) if (const auto* B = W.Get()) if (B->IsRegistered() && B->IsVisible())
 {
  FLinearColor C = FLinearColor::Black;
  if (!B->Elements.IsEmpty() && B->Elements[0].Material) B->Elements[0].Material->GetVectorParameterValue(TEXT("Color"), C);
  Out.Add(C);
 }
 return Out;
}
FVector FS47SkyVisitors::MapPoint(const FVector& W, const FString& Area)
{
 if (Area == TEXT("saro")) return W + FVector(S47Geo::SARO_IN_ROAD.X, 0, S47Geo::SARO_IN_ROAD.Z);
 if (Area == TEXT("station01")) { const auto R = S47Geo::StationToRoad(W.X, W.Z - 8000); return FVector(R.X, W.Y - S47Geo::STATION_DY(), R.Z); }
 return W - FVector(8000, 0, 0);
}
bool FS47SkyVisitors::FormationQuiet() const
{
 const auto* Session = M ? M->Freeform.Get() : nullptr;
 if (!Session) return false;
 // The sky is the background slot (director.json): it runs under a ground event with nothing up there. Held to every
 // Director event, a parked car or a fragment in the yard took the night's formations with it (krit9, 8 November).
 if (Session->Director && !Session->Director->LeavesSkyFree()) return false;
 if (M->HighwayUfo && M->HighwayUfo->Busy()) return false;
 if (Session->Taken && Session->Taken->Busy()) return false;
 if (Session->FarmSite && Session->FarmSite->VisitWantsGround()) return false;
 if (Session->IndoorDread && Session->IndoorDread->PeekActive()) return false;
 if (M->Rhythm && !M->Rhythm->Allow(TEXT("sky_formation"))) return false;
 return true;
}
// The sky is no clock (Tom's critics, 8 November): in a real game's rules a night shows none to two of the schedule's passes, drawn from
// the seed, none on a calm night, and only to a player who can see the sky; one not shown is gone when its time is (LateBy). A
// developer's fixed rules keep the schedule as it is, for the proofs.
// LIGHTS-ONE-20261203 (s47.lights.NoOverlap): a Hive formation night: the Hive has acts tonight and its mark is shown in the lights (a row
// laid as the mark, StepFormation); the same question StepFormation asks, before it is noted as shown.
namespace S47SkyVisitorsLight
{
 bool HiveMarkNight(int32 Night, int32 Seed)
 {
  if (!S47HiveMark::WorldOn() || !S47Hive::On()) return false;
  bool bHiveNight = false, bLureNight = false;
  for (const FS47HiveEmission& E : S47Hive::TonightEmissions()) if (E.Night == Night) { bHiveNight = true; bLureNight |= E.bLure; }
  if (!bHiveNight) return false;
  const S47HiveMark::FMark Mk = S47HiveMark::For(S47HiveMark::EChannel::Lights, Night, Seed, true, bLureNight);
  return Mk.bShow && Mk.Stage != S47HiveMark::EStage::Three;
 }
}
bool FS47SkyVisitors::FormationTonight(double Clock)
{
 auto* Session = M ? M->Freeform.Get() : nullptr;
 if (!Session || !Session->RulesLive()) return true;
 const int32 Night = FS47FreeformSession::NightOf(Clock);
 if (Formation.TonightNight != Night) { Formation.TonightNight = Night; Formation.TonightShown = 0; }
 if (Session->QuietNight(Night)) return false;
 // LIGHTS-ONE-20261203 (s47.lights.NoOverlap): never after another light act of the night (week one's background yields too, without
 // holding the night); after week one only on the Hive's formation nights (at least one pass then), as the night's one light act
 const bool bLateLights = S47LightAct::NoOverlap() && Night > S47LightAct::BackgroundNights;
 if (S47LightAct::NoOverlap())
 {
  const double FormHour = FMath::Fmod(Clock, 86400.) / 3600.;
  if (!S47LightAct::May(TEXT("sky_formation"), Night, FormHour < 12 ? FormHour + 24 : FormHour)) return false;
 }
 if (bLateLights && !S47LightAct::FormationWith(true, Night, S47SkyVisitorsLight::HiveMarkNight(Night, Session->Seed()))) return false;
 const float Dice = FS47NightRhythm::Roll(Session->Seed(), Night, 0x464f524du);
 const int32 Want = FMath::Max(bLateLights ? 1 : 0, Dice < .25f ? 0 : Dice < .7f ? 1 : 2);
 if (Formation.TonightShown >= Want) return false;
 // Which of the night's passes: about half of them, from the seed, so that the first is not always at half past nine.
 if (FS47NightRhythm::Roll(Session->Seed(), Night, 0x50415353u + uint32(FMath::Max(0., Formation.NextClock) / 60.)) >= .5f) return false;
 // Only over a player who can see it: outside, or at the wheel.
 return !(Session->Taken && Session->Taken->Indoors());
}
void FS47SkyVisitors::StepFormation(double Dt)
{
 auto* Session = M->Freeform.Get();
 const double Clock = Session->Clock();
 const bool bWasWaiting = Formation.NextClock >= 0 && Clock > Formation.NextClock;
 if (Formation.Update(Clock))
 {
  if (bWasWaiting) UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky formation not shown: the night had other things at its hour; next at %.2f h"), FMath::Fmod(Formation.NextClock, 86400.) / 3600.);
  M->RequestAutosave();
 }
 if (bRestoreFinaleDishes)
 {
  bRestoreFinaleDishes = false;
  const double Bearing = FMath::Fmod(540. - FMath::RadiansToDegrees(Formation.Heading), 360.);
  for (int32 I = 0; I < M->Web->DishCount(); ++I)
   if (FMath::IsNearlyEqual(M->Web->DishTargetAz(I), Bearing, .01) && FMath::IsNearlyEqual(M->Web->DishTargetEl(I), 30., .01))
    M->Web->PointDish(I, Bearing, 30., 6.);
 }
 const bool bQuiet = FormationQuiet();
 if (Formation.Due(Clock) && bQuiet && !Session->InTutorial() && !Preview.bEnabled && FormationTonight(Clock))
 {
  const FVector Here = MapPoint(M->Player->Pos, M->World->Area);
  Formation.StartNatural(Clock, Here.X, Here.Z);
  if (Session->RulesLive()) { ++Formation.TonightShown; if (M->Rhythm) M->Rhythm->Began(TEXT("sky_formation")); }
  // LIGHTS-ONE-20261203: after week one a formation is the Hive's, laid as its mark (slow, so that the mark is drawn), and the night's light act
  if (Session->RulesLive() && S47LightAct::NoOverlap() && FS47FreeformSession::NightOf(Clock) > S47LightAct::BackgroundNights)
  {
   Formation.bFast = false;
   S47LightAct::Note(TEXT("sky_formation"), FS47FreeformSession::NightOf(Clock));
  }
  // HIVE-MARK2-20261203 (s47.hive.MarkWorld, 2.4 H): on a Hive night a row of lights is laid as the mark (week 2 a lure's night)
  if (Session->RulesLive() && S47HiveMark::WorldOn() && S47Hive::On() && !Formation.bFast)
  {
   const int32 MkNight = FS47FreeformSession::NightOf(Clock);
   bool bHiveNight = false, bLureNight = false;
   for (const FS47HiveEmission& E : S47Hive::TonightEmissions()) if (E.Night == MkNight) { bHiveNight = true; bLureNight |= E.bLure; }
   const S47HiveMark::FMark Mk = S47HiveMark::For(S47HiveMark::EChannel::Lights, MkNight, Session->Seed(), bHiveNight, bLureNight);
   if (Mk.bShow && Mk.Stage != S47HiveMark::EStage::Three)
   {
    Formation.Form = ES47SkyForm::Line; Formation.bVanish = false; Formation.MarkStage = int32(Mk.Stage);
    Formation.Lights = Mk.Stage == S47HiveMark::EStage::Missing ? 3 : 4;
    if (Mk.Stage != S47HiveMark::EStage::Missing) S47HiveMark::NoteShown(S47HiveMark::EChannel::Lights, MkNight);
    UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky formation laid as the Hive's mark (night %d, %s)"), MkNight, S47HiveMark::StageName(Mk.Stage));
   }
  }
  UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky formation %d: %s, %d lights, %s%s, from the schedule at %.2f h on day %d; next at %.2f h"), Formation.Passes, FS47SkyFormationState::Name(Formation.Form), Formation.Lights, Formation.bFast ? TEXT("fast") : TEXT("slow"), Formation.bVanish ? TEXT(", goes out") : TEXT(""), FMath::Fmod(Clock, 86400.) / 3600., Session->Day(), FMath::Fmod(Formation.NextClock, 86400.) / 3600.);
  M->RequestAutosave();
 }
 // ALIEN-AGENDA-20261124 (S47AlienAgenda.h): three beats of the lights that are already here, never a word. The light that answers: after
 // a taking or an anomaly on tape, once, a few lights for a short while over a player out of doors in the dark, and gone (the Cosmic
 // one's card: show its light and go). And on night 30 (a later cycle's last night) the leaving: from 01:30 a line that goes fast and
 // goes out (AGENDA-LEAVE-20261125: a show over the array, below). Shown as the F10 formation is (no observation, nothing saved, the night's own schedule untouched). s47.alien.Agenda 0: neither.
 if (!Formation.bActive && bQuiet && !Session->InTutorial() && !Preview.bEnabled && Session->RulesLive() && !(Session->Taken && Session->Taken->Indoors()) && S47AlienAgenda::On())
 {
  const int32 Night = FS47FreeformSession::NightOf(Clock);
  const double H = S47NightTiers::NightHour(FMath::Fmod(Clock, 86400.) / 3600.);
  if (S47NightTiers::Dark(FMath::Fmod(Clock, 86400.) / 3600.) && S47AlienAgenda::AnswerOpen(Clock, Night) && DevFormation(ES47SkyForm::Circle, 2))
  {
   S47AlienAgenda::TakeAnswer();
   UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: agenda: a light answers (night %d, %.2f h)"), Night, H);
  }
  // AGENDA-LEAVE-20261125 (s47.alien.AgendaLeaveShow): the leaving of night 30 (a later cycle's last) from 01:30 and the coming back
  // (36, 64, ...) from half past midnight, as a show over the array (FS47SkyFormationState::StartShow), once a save each, in the dark.
  // 0: AGENDA2-20261124's plain passes across the view exactly as before (a fast line from 03:30, a slow V from 00:30, once a session).
  else if (!S47AlienAgenda::LeaveShowOn())
  {
   const S47AlienAgenda::EShow Plain = S47AlienAgenda::ShowDue(Night, H, PlainLeftNight, PlainReturnedNight);
   if (Plain == S47AlienAgenda::EShow::Leave && DevFormation(ES47SkyForm::Line, 1, S47AlienAgenda::LeaveLateral, S47AlienAgenda::LeaveHeight))
   {
    PlainLeftNight = Night;
    UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: agenda: the lights leave (night %d, %.2f h)"), Night, H);
   }
   else if (Plain == S47AlienAgenda::EShow::Back && DevFormation(ES47SkyForm::V, 0, S47AlienAgenda::ArriveLateral, S47AlienAgenda::ArriveHeight))
   {
    PlainReturnedNight = Night;
    UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: agenda: the lights come back (night %d, %.2f h)"), Night, H);
   }
  }
  else if (S47NightTiers::Dark(FMath::Fmod(Clock, 86400.) / 3600.))
  {
   const S47AlienAgenda::EShow Show = S47AlienAgenda::ShowDue(Night, H, LeftNight, ReturnedNight);
   // FINALE-20261201 (s47.tension.Finale, FORSLAG 3.4): the leaving waits for the player out at SARO (the yard, the roof) until 04:00
   const bool bFinale = Show == S47AlienAgenda::EShow::Leave && S47Tension::FinaleOn();
   const bool bAtSaroOut = M->World->Area == TEXT("saro") && !FS47FieldRadio::InSaroBuilding(M);
   // (review 1 Dec: never on top of a scenario or a taking; it waits for them as for the player)
   const bool bFinaleBusy = bFinale && ((Session->Happenings && Session->Happenings->ScenarioHolds()) || (Session->Taken && Session->Taken->Busy()));
   const bool bFinaleMay = !bFinale || (!bFinaleBusy && S47Tension::FinaleMayStart(true, H, bAtSaroOut));
   if (!bFinaleMay && FinaleWaitSaid != Night)
   {
    FinaleWaitSaid = Night;
    UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: tension night %d: finale waits for the player out at SARO (from %.2f h, until %.2f h at the latest)"), Night, H, S47Tension::FinaleLatestH);
   }
   if (Show != S47AlienAgenda::EShow::None && bFinaleMay && StartAgendaShow(int32(Show), false))
   {
    (Show == S47AlienAgenda::EShow::Leave ? LeftNight : ReturnedNight) = Night;
    Formation.bFinale = bFinale && Night == 30;
    if (bFinale) Formation.ShowHold = S47Tension::FinaleHold(true, S47Tension::Finale47On());
    // HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md 2.4 D): night 30, as the carrier holds over the array, the OPS log's foreign
    // line once more in its own form (seconds, no sender, -0 LY, all four): the one time the number stands. Never said, never explained.
    if (Show == S47AlienAgenda::EShow::Leave && Night >= 30 && S47HiveMark::WorldOn() && M->Story)
    {
     S47HiveMark::FMark Held; Held.Stage = S47HiveMark::EStage::Complete; Held.bShow = true;
     const double Now30 = FMath::Fmod(FMath::Max(0., Session->Clock()), 86400.);
     M->Story->ConsoleLog(S47HiveMark::HeldLine(FMath::RoundToInt(Formation.GatheredHold())), Now30, S47HiveAuthor::OpsStamp(Held, Now30, 0., false));
     S47HiveMark::NoteShown(S47HiveMark::EChannel::OpsLine, Night);
    }
    UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: agenda: the lights %s (night %d, %.2f h)"), Show == S47AlienAgenda::EShow::Leave ? TEXT("leave") : TEXT("come back"), Night, H);
    if (bFinale)
    {
     // FINALE-20261201: the climax: the power goes and the array turns by itself toward the bearing they leave on (night 1's turn again);
     // The feeder stays the ordinary fault, mended as ever.
     S47DreadArray::FinaleNow(M); // N-10: the dishes the month left, at once if not yet put
     const bool bCut = !Session->PowerFault();
     Session->SetPowerFault(true);
     // (review 1 Dec: the county gives it back as after the sky cut, at dawn at the latest; a fault that was out already keeps its own)
     if (bCut) Session->SetPowerFaultUntil(S47Tension::FinalePowerBack(Session->Clock()));
     const double LeaveDegNow = LeaveBearingNow(); // (N-79: frozen by StartAgendaShow just above)
     M->Web->PointDishes(LeaveDegNow, 30., 6.);
     UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: tension night %d: finale at %.2f h, player %s; the power %s, the array turns by itself to %03d%s, hold %.0f s"), Night, H,
      bAtSaroOut ? TEXT("out at SARO") : *FString::Printf(TEXT("in %s"), *M->World->Area), bCut ? TEXT("goes") : TEXT("was out already"), S47AlienAgenda::NoFortySevenDeg(LeaveDegNow),
      (S47Tension::LeaveYoursOn() && FollowsFromStudy(S47UfoTropes::Routes().Study).Num() >= S47AlienAgenda::LeaveMinFollows) ? *FString::Printf(TEXT(" (the place they followed most, %d follows)"), FollowsFromStudy(S47UfoTropes::Routes().Study).Num()) : TEXT(""), Formation.GatheredHold());
    }
    M->RequestAutosave();
   }
  }
 }
 if (!Formation.bActive) return;
 Formation.Age += FMath::Max(0., Dt);
 // AGENDA-LEAVE-20261125: a faint burst on the receiver as the line goes, or as the V comes to hang over the array; once a show
 if (Formation.Show && !bShowBurst && (Formation.Show == 1 ? Formation.DepartureStarted() : Formation.ShowAge() >= FS47SkyFormationState::BackHere - 4.))
 {
  bShowBurst = true;
  if (M->Audio)
  {
   const FString Burst = M->Audio->Or(TEXT("radio_crackle_short"), TEXT("alienRadio"));
   FS47Sound First; First.Gain = .3f; First.Lp = 2600.f; M->Audio->Sfx(Burst, First);
   FS47Sound Again; Again.Gain = .2f; Again.Rate = .82f; Again.When = .4f; Again.Lp = 2200.f; M->Audio->Sfx(Burst, Again);
  }
  if (Formation.bFinale)
  {
   UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: finale: held %.3f s from gathered to departure (OPS %.0f s)"),
    Formation.Age - FS47SkyFormationState::LeaveGathered, Formation.GatheredHold());
   M->RequestAutosave();
  }
  UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: agenda: the receiver bursts as the lights %s"), Formation.Show == 1 ? TEXT("go") : TEXT("come in"));
 }
 // Whatever begins out here has the night to itself: they go, and do not stand over it.
 if (!Formation.bDev && !bQuiet && Formation.LeaveAt < 0)
 {
  Formation.LeaveAt = Formation.Age;
  UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky formation leaves at %.1f s: something else has started"), Formation.Age);
 }
 if (Formation.Finished())
 {
  UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky formation %s over after %.1f s%s"), FS47SkyFormationState::Name(Formation.Form), Formation.Age, Formation.bDev && !Formation.bFinale ? TEXT(" (developer)") : TEXT(""));
  const bool bWasDev = Formation.bDev && !Formation.bFinale;
  Formation.bActive = Formation.bDev = false; HidePoints();
  if (!bWasDev) M->RequestAutosave();
 }
}
void FS47SkyVisitors::DrawFormation(double Dt, const FString& Area)
{
 Build();
 if (!bBuilt || !M->Web) return;
 const FS47Cam Cam = FS47Cam::Of(M->Player, 30000);
 FVector2D Size(1600, 900);
 if (M->Web->GetWorld() && M->Web->GetWorld()->GetGameViewport()) M->Web->GetWorld()->GetGameViewport()->GetViewportSize(Size);
 // AGENDA-LEAVE-20261125: the crew's leaving and coming back a little larger and brighter than any pass, to be noticed
 const double DiscPixels = (Formation.Show ? 12.5 : Formation.bDev ? 10. : 8.5) * FMath::Max(1., Size.Y) / 900.;
 const double Boost = (Formation.bDev ? DevBoost() : 1.) * (Formation.Show ? 1.35 : 1.);
 int32 Seen = 0; FVector SeenAt = FVector::ZeroVector;
 TArray<FVector> Heard; TArray<double> HeardShow;
 for (int32 I = 0; I < Points.Num(); ++I)
 {
  auto* B = Points[I].Get(); if (!B) continue;
  const double Level = I < Formation.Lights ? Formation.Level(I) : 0.;
  if (Level > 0) { Heard.Add(WorldPosition(Formation.MapPosition(I), Area)); HeardShow.Add(FMath::Min(1., Level)); }
  if (Level <= 0 || B->Elements.IsEmpty()) { B->SetVisibility(false); continue; }
  const FVector At = WorldPosition(Formation.MapPosition(I), Area);
  // A developer asked to see it; the night's own stay behind the weather as the single track does.
  const bool bClearWeather = Formation.bDev || M->Web->CloudSightClear(S47Three::ToUE(Cam.Pos), S47Three::ToUE(At));
  B->SetVisibility(bClearWeather); if (!bClearWeather) continue;
  double Swell = 1; const FVector Glint = DrawGlint(M, I, Cam.Pos, At, Swell);
  // SKY-FX-20261115: going out (or coming) a light shrinks with its level, it does not only dim.
  const float Half = float(S47StrangeLook::SeenScale() * S47StrangeLook::LeaveSize(FMath::Min(1., Level)) * DiscPixels * Swell * FMath::Tan(FMath::DegreesToRadians(Cam.Fov) / 2) * FVector::Dist(Cam.Pos, At) / FMath::Max(1., Size.Y) * 100);
  // D48-20261110 (D46-26): a core with a halo and glare, not a disc; the third light of each three pale amber, the rest blue-white.
  DressLight(B, I, GlintTime(M), Cam, At, Half, S47Three::Hex(I % 3 == 2 ? 0xffdfb4 : 0xe3f2ff), Level * 4. * Boost, Glint);
  const FVector P = Cam.Project(At);
  if (Level >= .5 && P.Z < 1 && FMath::Abs(P.X) < .94 && FMath::Abs(P.Y) < .94 && ClearLine(Cam.Pos, At)) { ++Seen; SeenAt = At; }
 }
 if (!FormationSound) FormationSound = MakeUnique<FS47StrangeSound>(ES47StrangeKind::Sky, false, true);
 FormationSound->Frame(M, true, Heard, HeardShow, Cam.Pos, FMath::IsFinite(Dt) ? Dt : 0.);
 // As the high track's: one retained observation a night from each place, however many pass. The same event, the same place words.
 if (Formation.bDev || !FMath::IsFinite(Dt) || Dt <= 0) { Formation.Looking = 0; return; }
 auto* Session = M->Freeform.Get();
 Formation.Looking = Seen >= 2 ? Formation.Looking + FMath::Min(Dt, .2) : 0;
 if (Formation.Looking < .8 || !Session || !Session->Director) return;
 Formation.Looking = -1e9; // once for this pass
 FS47FreeformObservation O;
 O.Id = FString::Printf(TEXT("high-sky-form.%d.%s"), Session->Day(), *Area); O.Event = TEXT("high_sky_track"); O.Day = Session->Day(); O.Clock = Session->Clock();
 FVector CompassDelta = SeenAt - Cam.Pos;
 if (Area == TEXT("station01")) CompassDelta = FVector(CompassDelta.Z, CompassDelta.Y, -CompassDelta.X);
 O.Bearing = FS47FreeformObservation::Direction(FVector::ZeroVector, CompassDelta);
 O.Place = Area == TEXT("saro") ? TEXT("SARO / above the distant mesa") : Area == TEXT("road") ? TEXT("Highway / distant horizon") : Area == TEXT("station01") ? TEXT("Station 01 / distant horizon") : TEXT("Caliche / distant horizon");
 Session->Director->RetainObservation(O); M->RequestAutosave();
 UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky formation seen: %d lights in view with clear sight, bearing %s"), Seen, *O.Bearing);
}

FVector FS47SkyVisitors::WorldPosition(const FVector& P, const FString& Area)
{
 if (Area == TEXT("saro")) return P - FVector(S47Geo::SARO_IN_ROAD.X, 0, S47Geo::SARO_IN_ROAD.Z);
 if (Area == TEXT("station01"))
 {
  const auto Q = S47Geo::RoadToStation(P.X, P.Z); return FVector(Q.X, P.Y + S47Geo::STATION_DY(), Q.Z + 8000);
 }
 return P + FVector(8000, 0, 0); // road, diner and Roswell share the same geographic frame.
}
bool FS47SkyVisitors::ClearLine(const FVector& Eye, const FVector& At) const
{
 return TraceSkySight(M, Eye, At);
}
int32 FS47SkyVisitors::RequestedStage() const
{
 if (TestStage) return TestStage;
 if (!M || !M->Story || !M->Story->bEveningTimeline) return 0;
 // (chapter 0: the old Story night's prologue; the chapters went in G2-20261119)
 return FS47SkyVisitorState::ScheduledStage(M->Story->Clock(), 0,
  M->Evening && M->Evening->Pack.Flag(TEXT("handover_done")));
}
void FS47SkyVisitors::RecordObservation(int32 Visible)
{
 static const TCHAR* Notes[] = {
  TEXT("One pale light above the mesa."),
  TEXT("Two lights visible together in the sky."),
  TEXT("More than one light in the sky, in separate parts of the view."),
  TEXT("A row of lights above the field."),
  TEXT("Separate groups of lights over the horizon.")};
 FString Text = Notes[State.Stage - 1];
 if (State.Stage == 5 && State.Observed[0]) Text += TEXT(" More lights than the first one I saw.");
 if (M->Story) M->Story->Note(Text);
 UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: SKY%02d observed: %d world lights in view with clear sight"), State.Stage, Visible);
 M->RequestAutosave();
}
void FS47SkyVisitors::Step(double Dt)
{
 ON_SCOPE_EXIT { LiftSync(); }; // FX-LIFT-SKY-20261125: whichever way this frame drew the points
 if(bFreeform&&M&&M->Freeform&&M->Freeform->Active()){StepFreeform(Dt);return;}
 ControlTest(Dt);
 if (!M || !M->Story || !M->Player || !M->World || M->Mode != US47Main::EMode::Play)
 { ClearPreview(); Hide(); return; }
 if (Preview.bEnabled && (M->World->Area != PreviewArea || M->World->Area == TEXT("room6"))) ClearPreview();
 // F10's formation in a Story night: nothing natural comes in formation there.
 if (Formation.bActive && Formation.bDev)
 {
  const bool bHoldDev = M->bPausedByMenu || M->ModalOpen() || M->Story->IsCinematic();
  if (!bHoldDev) Formation.Age += FMath::Max(0., Dt);
  if (Formation.Finished()) DevFormationStop(); else { DrawFormation(Dt, M->World->Area); return; }
 }
 if (!State.bEnabled && !Preview.bEnabled) { Hide(); return; }
 const bool Held = M->bPausedByMenu || M->ModalOpen() || M->Story->IsCinematic();
 if (State.Advance(RequestedStage(), Dt, Held)) M->RequestAutosave();
 // (STORY-OUT 29: the early pass's second chance came on the Story's T01 service drive, which is gone; OfferEarlyPass and its saved
 // secondEarlyPass stay for older saves and its self test.)
 // Natural time follows its existing rules even while an F10 preview is drawn.
 // Preview time has the same holds, but cannot autosave or grant observation credit.
 if (Preview.bEnabled)
 {
  Preview.Advance(Preview.Stage, Dt, Held);
  if (Preview.Completed[Preview.Stage - 1]) ClearPreview();
 }
 const FS47SkyVisitorState& VisibleState = ActiveState();
 if (!VisibleState.Stage || VisibleState.Completed[VisibleState.Stage - 1] || M->World->Area == TEXT("room6")) { Hide(); return; }
 Build();
 if (!bBuilt || Points.Num() != 9) { Hide(); return; }
 const FS47Cam Cam = FS47Cam::Of(M->Player, 12000);
 double Fade = 0; int32 Count = 0;
 DrawTrack(VisibleState, FVector::ZeroVector, 1., Fade, Count);
 if (Preview.bEnabled || Held || Dt <= 0) { State.Looking = 0; ObservationStep = 0; return; }
 ObservationStep += Dt;
 if (ObservationStep < .12) return;
 const double Sample = FMath::Min(ObservationStep, .2); ObservationStep = 0;
 int32 Visible = 0;
 if (Fade >= .6)
  for (int32 I = 0; I < Count; ++I)
  {
   const auto* B = Points[I].Get();
   if (!B || !B->IsRegistered() || !B->IsVisible() || B->Elements.IsEmpty() || !B->Elements[0].Material) continue;
   const FVector At = WorldPosition(FS47SkyVisitorState::MapPosition(State.Stage, I, State.Elapsed), M->World->Area);
   const FVector P = Cam.Project(At);
   if (P.Z < 1 && FMath::Abs(P.X) < .94 && FMath::Abs(P.Y) < .94 && ClearLine(Cam.Pos, At)) ++Visible;
  }
 if (State.Observe(Visible, Sample)) RecordObservation(Visible);
}

void FS47SkyVisitors::DrawTrack(const FS47SkyVisitorState& Track, const FVector& Shift, double Boost, double& Fade, int32& Count)
{
 Fade = 0; Count = 0;
 if (!bBuilt || Points.Num() != 9) return;
 const FS47Cam Cam = FS47Cam::Of(M->Player, 12000);
 FVector2D Size(1600, 900);
 if (M->Web && M->Web->GetWorld() && M->Web->GetWorld()->GetGameViewport()) M->Web->GetWorld()->GetGameViewport()->GetViewportSize(Size);
 Fade = FMath::Clamp(Track.Elapsed / 3, 0., 1.) * FMath::Clamp((FS47SkyVisitorState::Duration(Track.Stage) - Track.Elapsed) / 8, 0., 1.);
 Count = FS47SkyVisitorState::Count(Track.Stage);
 // Keep SKY01's original six-pixel introduction. Later groups get a larger
 // angular footprint, referenced to 900p so higher resolutions do not hide them.
 // Only the sprite changes: the world paths, sight and observation rules remain. Since 9 November all of them are FS47SkyGlint's
 // size larger than these numbers, SKY01 too (Tom: the lights a little larger than the stars), and they twinkle.
 static const double LaterDiscPixels[] = {10., 11., 12., 14.};
 const double DiscPixels = Track.Stage == 1 ? 6.4
  : LaterDiscPixels[FMath::Clamp(Track.Stage - 2, 0, 3)] * FMath::Max(1., Size.Y) / 900.;
 for (int32 I = 0; I < Points.Num(); ++I)
 {
  auto* B = Points[I].Get(); if (!B) continue;
  B->SetVisibility(I < Count && Fade > 0);
  if (I >= Count || B->Elements.IsEmpty()) continue;
  const FVector At = WorldPosition(FS47SkyVisitorState::MapPosition(Track.Stage, I, Track.Elapsed), M->World->Area) + Shift;
  // World location and depth remain physical; only the distant glow keeps size.
  double Swell = 1; const FVector Glint = DrawGlint(M, I + 16, Cam.Pos, At, Swell);
  const float Half = float(S47StrangeLook::SeenScale() * DiscPixels * Swell * FMath::Tan(FMath::DegreesToRadians(Cam.Fov) / 2) * FVector::Dist(Cam.Pos, At) / FMath::Max(1., Size.Y) * 100);
  // D48-20261110 (D46-26): the same four sprites as the formation's; the wander is drawn, the observation keeps At.
  DressLight(B, I + 16, GlintTime(M), Cam, At, Half, S47Three::Hex(I % 3 == 2 ? 0xffdfb4 : 0xe3f2ff), Fade * 4.0 * Boost, Glint);
 }
}

bool FS47SkyVisitors::Check(bool Good, const FString& What)
{
 ++ContractChecks;
 UE_LOG(LogS47SkyVisitors, Display, TEXT("S47: sky contract %s: %s"), Good ? TEXT("PASS") : TEXT("FAIL"), *What);
 if (Good) return true;
 bContractDone = true;
 auto O = S47J::New(); S47J::Set(O,TEXT("status"),TEXT("FAIL")); S47J::Set(O,TEXT("reason"),What);
 S47J::Set(O,TEXT("phase"),ContractPhase); S47J::Set(O,TEXT("checks"),ContractChecks);
 if (!ContractRoot.IsEmpty()) FFileHelper::SaveStringToFile(S47J::Write(O,true), *(ContractRoot / TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false, 1); return false;
}
void FS47SkyVisitors::ControlTest(double Dt)
{
 if (!bContract || bContractDone || !M || !M->Flow || !M->World || !M->Player || !M->Story) return;
 ContractTime += Dt;
 if (ContractTime > 100) { Check(false,TEXT("world sight/save contract timed out")); return; }
 if (!ContractPhase)
 {
  FString User;
  FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  if (ContractRoot.IsEmpty() || !ContractRoot.StartsWith(TEXT("/tmp/")) || !User.StartsWith(TEXT("/tmp/")) || M->Flow->CaseId != 0)
  { bContractDone = true; UE_LOG(LogS47SkyVisitors,Error,TEXT("S47: sky contract requires developer case zero and /tmp proof/UserDir")); FPlatformMisc::RequestExitWithStatus(false,1); return; }
  IFileManager::Get().MakeDirectory(*ContractRoot,true);
  M->World->Enter(TEXT("saro")); M->Player->Place(-1,-18.5,0); M->Player->Pitch = -.5;
  State.Begin(nullptr,true); TestStage = 1; ContractPhase = 1; ContractSince = ContractTime;
  return;
 }
 const double Since = ContractTime - ContractSince;
 if (ContractPhase == 1)
 {
  if (Since < 4) return;
  if (!Check(State.Occurred[0] && !State.Observed[0],TEXT("early light moves in the world while looking down without journal credit"))) return;
  const FVector Target = WorldPosition(FS47SkyVisitorState::MapPosition(1,0,State.Elapsed),TEXT("saro"));
  if (!Check(!ClearLine(FVector(0,1.6,0),Target),TEXT("actual control-room roof or wall occludes the sky sight ray"))) return;
  HeldTime = State.Elapsed; M->bPausedByMenu = true; ContractPhase = 2; ContractSince = ContractTime; return;
 }
 if (ContractPhase == 2)
 {
  if (Since < .8) return;
  if (!Check(State.Elapsed == HeldTime && !State.Observed[0],TEXT("menu pause freezes actual world trajectory and observation"))) return;
  M->bPausedByMenu = false;
  const auto Full = M->Flow->GameState();
  if (!Check(FFileHelper::SaveStringToFile(S47J::Write(Full,true),*(ContractRoot/TEXT("midpass.json"))),TEXT("write real full-case snapshot before seeing the light"))) return;
  FString Bytes; FFileHelper::LoadFileToString(Bytes,*(ContractRoot/TEXT("midpass.json")));
  const auto Saved = S47J::Read(Bytes);
  if (!Check(Saved.IsValid(),TEXT("fresh reader parses the on-disk case"))) return;
  US47Flow::FStart Start; Start.State = Saved; Start.bDev = true; Start.CaseId = 0;
  M->Flow->StartGame(Start);
  if (!Check(State.Elapsed == HeldTime && State.Occurred[0] && !State.Observed[0],TEXT("full Flow restore retains midpass time and unseen status"))) return;
  M->World->Enter(TEXT("saro")); M->Player->Place(-1,-18.5,0);
  ContractPhase = 3; ContractSince = ContractTime;
 }
 // This test follows the physical targets using the ordinary Walker view. Production
 // code never changes the camera or follows player position with the light path.
 FVector Center = FVector::ZeroVector;
 const int32 N = FS47SkyVisitorState::Count(TestStage);
 const int32 AimN = TestStage == 3 ? 2 : N;
 for (int32 I = 0; I < AimN; ++I) Center += WorldPosition(FS47SkyVisitorState::MapPosition(TestStage,I,State.Elapsed),TEXT("saro"));
 Center /= FMath::Max(1,AimN);
 const FVector D = Center - S47Three::ToThree(M->Player->EyeUE());
 M->Player->Yaw = FMath::Atan2(-D.X,-D.Z); M->Player->Pitch = FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 if (ContractPhase == 3 && Since >= 2)
 {
  // One diagnostic sample after the ordinary Walker has applied the test aim.
  // The close gate fixture deliberately catches the opaque crossrail. Give its
  // screenshot a frame before moving the positive camera fixture farther back.
  ContractPhase = 4;
  const FS47Cam Cam = FS47Cam::Of(M->Player,12000);
  const FVector At = WorldPosition(FS47SkyVisitorState::MapPosition(TestStage,0,State.Elapsed),M->World->Area);
  const FVector Projected = Cam.Project(At);
  FString Sight; const bool Clear = TraceSkySight(M,Cam.Pos,At,&Sight);
  const bool Modal = M->ModalOpen(), Cinematic = M->Story->IsCinematic();
  const auto* Point = Points.IsValidIndex(0) ? Points[0].Get() : nullptr;
  const bool PointVisible = Point && Point->IsVisible(), Registered = Point && Point->IsRegistered();
  const bool Material = Point && !Point->Elements.IsEmpty() && Point->Elements[0].Material;
  const FString ActualPoint = Point ? S47Three::ToThree(Point->GetComponentLocation()).ToString() : TEXT("none");
  UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: sky phase3 diagnostic stage=%d requested=%d elapsed=%.6f looking=%.6f observed=%d completed=%d held=%d modal=%d menu=%d storyPaused=%d cinematic=%d driving=%d area=%s eye=%s forward=%s target=%s projection=%s actorRotation=%s yaw=%.6f pitch=%.6f built=%d pointVisible=%d registered=%d material=%d actualPoint=%s clear=%d trace=%s"),
   State.Stage,RequestedStage(),State.Elapsed,State.Looking,State.Stage > 0 && State.Observed[State.Stage-1],State.Stage > 0 && State.Completed[State.Stage-1],
   M->bPausedByMenu || Modal || Cinematic,Modal,M->bPausedByMenu,M->Story->IsPaused(),Cinematic,M->World->bDriving,*M->World->Area,
   *Cam.Pos.ToString(),*Cam.Forward.ToString(),*At.ToString(),*Projected.ToString(),*M->Player->GetActorRotation().ToString(),
   M->Player->Yaw,M->Player->Pitch,bBuilt,PointVisible,Registered,Material,*ActualPoint,Clear,*Sight);
  auto Diagnostic = S47J::New();
  S47J::Set(Diagnostic,TEXT("stage"),State.Stage); S47J::Set(Diagnostic,TEXT("elapsed"),State.Elapsed);
  S47J::Set(Diagnostic,TEXT("held"),M->bPausedByMenu || Modal || Cinematic); S47J::Set(Diagnostic,TEXT("modal"),Modal);
  S47J::Set(Diagnostic,TEXT("menuPaused"),M->bPausedByMenu); S47J::Set(Diagnostic,TEXT("storyPaused"),M->Story->IsPaused());
  S47J::Set(Diagnostic,TEXT("cinematic"),Cinematic); S47J::Set(Diagnostic,TEXT("area"),M->World->Area);
  S47J::Set(Diagnostic,TEXT("eye"),Cam.Pos.ToString()); S47J::Set(Diagnostic,TEXT("forward"),Cam.Forward.ToString());
  S47J::Set(Diagnostic,TEXT("target"),At.ToString()); S47J::Set(Diagnostic,TEXT("projection"),Projected.ToString());
  S47J::Set(Diagnostic,TEXT("pointVisible"),PointVisible); S47J::Set(Diagnostic,TEXT("registered"),Registered);
  S47J::Set(Diagnostic,TEXT("material"),Material); S47J::Set(Diagnostic,TEXT("actualPoint"),ActualPoint);
  S47J::Set(Diagnostic,TEXT("clearLine"),Clear); S47J::Set(Diagnostic,TEXT("trace"),Sight);
  S47J::Set(Diagnostic,TEXT("skyVisitors"),State.Save());
  FFileHelper::SaveStringToFile(S47J::Write(Diagnostic,true),*(ContractRoot/TEXT("phase3-diagnostic.json")));
  FScreenshotRequest::RequestScreenshot(ContractRoot/TEXT("phase3-diagnostic.png"),false,false);
  if (!Check(FVector2D(Cam.Pos.X+1,Cam.Pos.Z+18.5).Size() < .03,
   TEXT("near-gate negative fixture uses the actual Walker eye after the restore has settled"))) return;
  if (!Check(!Clear && !State.Observed[0],TEXT("actual opaque gate rail occludes the near-gate sky fixture without observation credit"))) return;
  return;
 }
 if (ContractPhase == 4)
 {
  if (Since < 2.15) return;
  if (!Check(M->Player->Walkable(-1,-15),TEXT("positive sky camera-position fixture is a walkable five-metre setback from the gate"))) return;
  M->Player->Place(-1,-15,0);
  UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: sky positive sight camera-position fixture at x=-1 z=-15; authored light path and physical occlusion unchanged"));
  ContractPhase = 5; ContractSince = ContractTime;
  return; // The ordinary Walker tick applies this eye position and the subsequent aim.
 }
 if (State.Stage == TestStage && State.Observed[TestStage - 1] && Since > 4)
 {
  if (!Check(true,FString::Printf(TEXT("SKY%02d seen through actual projected and unoccluded sight"),TestStage))) return;
  if (TestStage == 1)
  {
   // Compare two real film captures at the same pose/seed. Only the world light
   // is hidden for the reference. Journal state is never used as pixel proof.
   if (!Check(M->FieldCamera != nullptr,TEXT("field camera exists for the optional gate photograph"))) return;
   M->FieldCamera->Sync();
   const FVector At = WorldPosition(FS47SkyVisitorState::MapPosition(1,0,State.Elapsed),TEXT("saro"));
   const FS47Projection P = M->FieldCamera->Project(At);
   if (!Check(P.bFront && P.U > .03 && P.U < .97 && P.V > .03 && P.V < .97,TEXT("SKY01 projects inside the actual field camera from the gate"))) return;
   FS47SnapOptions O; O.W = 960; O.Seed = 47;
   const FS47Snap With = M->FieldCamera->Snap(O);
   TArray<bool> Visible;
   for (auto& B : Points) { Visible.Add(B.IsValid() && B->IsVisible()); if (B.IsValid()) B->SetVisibility(false); }
   const FS47Snap Without = M->FieldCamera->Snap(O);
   for (int32 I = 0; I < Points.Num(); ++I) if (Points[I].IsValid()) Points[I]->SetVisibility(Visible[I]);
   if (!Check(With.bRendered && Without.bRendered && With.Px.Num() == Without.Px.Num(),TEXT("two native scene captures render for the photograph comparison"))) return;
   const int32 X = FMath::RoundToInt(P.U * With.W), Y = FMath::RoundToInt(P.V * With.H);
   int32 Pixels = 0, Peak = 0;
   for (int32 V = FMath::Max(0,Y-12); V <= FMath::Min(With.H-1,Y+12); ++V)
    for (int32 U = FMath::Max(0,X-12); U <= FMath::Min(With.W-1,X+12); ++U)
    {
     const FColor A = With.Px[V*With.W+U], B = Without.Px[V*With.W+U];
     const int32 Delta = int32(A.R)+A.G+A.B-int32(B.R)-B.G-B.B;
     Peak = FMath::Max(Peak,Delta); if (Delta >= 20) ++Pixels;
    }
   if (!Check(Pixels >= 2,FString::Printf(TEXT("SKY01 contributes actual photograph pixels near its projection (%d pixels, peak delta %d)"),Pixels,Peak))) return;
   const FString Url = S47Image::ToDataUrl(With.Px,With.W,With.H,false);
   int32 Comma = INDEX_NONE; TArray<uint8> Png;
   if (!Check(Url.FindChar(TEXT(','),Comma) && FBase64::Decode(Url.Mid(Comma+1),Png) &&
    FFileHelper::SaveArrayToFile(Png,*(ContractRoot/TEXT("sky01-field-photo.png"))),TEXT("preserve the native field-camera photograph as PNG"))) return;
  }
  FScreenshotRequest::RequestScreenshot(ContractRoot/FString::Printf(TEXT("sky%02d.png"),TestStage),false,false);
  const auto Snapshot = S47J::Clone(State.Save()); FS47SkyVisitorState Restored; Restored.Begin(Snapshot,false);
  if (!Check(Restored.Observed[TestStage-1] && Restored.Stage == TestStage && Restored.Elapsed == State.Elapsed,TEXT("phase position and actual observation survive serialization"))) return;
  if (TestStage < 5)
  {
   ++TestStage; ContractSince = ContractTime; return;
  }
  bContractDone = true;
  auto O = S47J::New(); S47J::Set(O,TEXT("status"),TEXT("PASS")); S47J::Set(O,TEXT("checks"),ContractChecks);
  S47J::Set(O,TEXT("elapsed"),ContractTime); S47J::Set(O,TEXT("skyVisitors"),State.Save());
  FFileHelper::SaveStringToFile(S47J::Write(O,true),*(ContractRoot/TEXT("result.json")));
  UE_LOG(LogS47SkyVisitors,Display,TEXT("S47: sky contract PASS complete (%d checks)"),ContractChecks);
  M->Story->After(1., [] { FPlatformMisc::RequestExit(false); });
 }
}

bool FS47SkyVisitors::SelfTest(TArray<FString>& Lines)
{
 bool Good = true;
 auto Check = [&](bool B, const TCHAR* Text) { Lines.Add(FString::Printf(TEXT("%s sky visitors: %s"), B ? TEXT("ok") : TEXT("FAIL"), Text)); Good &= B; };
 Good &= S47OrbPhoto::SelfTest(Lines); // ORB-PHOTO-20261125
 Check(FS47SkyVisitorState::ScheduledStage(21*3600+29*60,0,true) == 0 &&
  FS47SkyVisitorState::ScheduledStage(21*3600+30*60,0,true) == 1 &&
  FS47SkyVisitorState::ScheduledStage(-2*3600-30*60,0,true) == 1,
  TEXT("first evening light starts at 21:30 on either clock representation"));
 Check(FS47SkyVisitorState::ScheduledStage(18*3600,0,true) == 0 &&
  FS47SkyVisitorState::ScheduledStage(21*3600+30*60,0,false) == 0,
  TEXT("handover alone cannot start a light and unfinished handover has none"));
 Check(FS47SkyVisitorState::ScheduledStage(22*3600+5*60,0,true) == 1 &&
  FS47SkyVisitorState::ScheduledStage(22*3600+50*60,2,true) == 1,
  TEXT("Observing clock jumps retain the first single-light opportunity without early groups"));
 Check(FS47SkyVisitorState::ScheduledStage(2*3600,1,true) == 2 &&
  FS47SkyVisitorState::ScheduledStage(2*3600+15*60,2,true) == 3 &&
  FS47SkyVisitorState::ScheduledStage(3*3600,3,true) == 4 &&
  FS47SkyVisitorState::ScheduledStage(4*3600,5,true) == 5,
  TEXT("later world formations follow actual night chapters"));
 FS47SkyVisitorState S; S.Begin(nullptr, false);
 Check(!S.bEnabled && !S.Advance(5, 2, false), TEXT("legacy cases gain no retroactive sky sequence"));
 S.Begin(nullptr,true);
 S.Advance(FS47SkyVisitorState::ScheduledStage(20*3600+45*60,0,true),1,false);
 Check(S.Stage == 0 && !S.Occurred[0],TEXT("the 20:45 observing run is too early for SKY01"));
 S.Advance(FS47SkyVisitorState::ScheduledStage(22*3600+5*60,0,true),1,false);
 Check(S.Stage == 1 && S.Occurred[0] && !S.Observed[0] && !S.Occurred[1],
  TEXT("a short clock jump across 21:30 starts one optional unseen light, not a later formation"));
 S.Begin(nullptr, true); S.Advance(1, 5, false);
 Check(S.Stage == 1 && S.Occurred[0] && !S.Observed[0] && !S.Completed[0], TEXT("occurrence does not imply observation or completion"));
 const double Before = S.Elapsed; S.Advance(5, 20, true);
 Check(S.Stage == 1 && S.Elapsed == Before, TEXT("pause and modal cannot advance the global phase"));
 S.Observe(0, 20); Check(!S.Observed[0], TEXT("offscreen and occluded light gives no observation"));
 S.Observe(1, .4); S.Observe(0, .1); S.Observe(1, .4);
 Check(!S.Observed[0], TEXT("discontinuous glimpses do not manufacture a sustained view"));
 S.Looking = 0; const auto Early = S.Save(); FS47SkyVisitorState R; R.Begin(S47J::Clone(Early), false);
 Check(R.bEnabled && R.Stage == 1 && R.Elapsed == Before && !R.Observed[0], TEXT("Continue retains the exact route time without resetting the pass"));
 R.Advance(1, 100, false); Check(R.Completed[0] && !R.Observed[0] && R.OfferEarlyPass(), TEXT("missed first pass gets one field-trip opportunity"));
 R.Advance(1, 100, false); Check(!R.OfferEarlyPass(), TEXT("second early pass cannot become a doorway replay"));
 S.Looking = 0; Check(S.Observe(1, .7) && !S.Observe(1, 1), TEXT("actual sustained sight records exactly once"));
 S.Advance(4, 1, false); Check(S.Stage == 4 && !S.Occurred[1] && !S.Observed[2], TEXT("time loss does not queue or fabricate missed stages"));
 Check(!S.Completed[0], TEXT("interrupted earlier trajectory is not marked naturally complete"));
 Check(!S.Observe(2, 1) && S.Observe(3, .7), TEXT("formation claim needs multiple simultaneous visible lights"));
 S.Advance(1, 2, false); Check(S.Stage == 4, TEXT("old clock or chapter cannot rewind the phase"));
 R.Begin(S47J::Clone(S.Save()), false); Check(R.bEnabled && R.Stage == 4 && R.Observed[3], TEXT("observed phase survives a serialized restore"));
 auto Bad = S47J::Clone(S.Save()); Bad->SetBoolField(TEXT("stage"), true); R.Begin(Bad, true);
 Check(!R.bEnabled, TEXT("corrupt bool-to-number phase is rejected atomically"));
 Bad = S47J::Clone(S.Save()); S47J::Set(Bad, TEXT("elapsed"), -1.); R.Begin(Bad, true);
 Check(!R.bEnabled, TEXT("negative or invalid track time grants no sequence"));
 for (int32 P = 1; P <= 5; ++P)
 {
  const FVector A = FS47SkyVisitorState::MapPosition(P, 0, 0), B = FS47SkyVisitorState::MapPosition(P, 0, 40);
  Check(!A.Equals(B, .1) || P == 3, TEXT("overflight is a world trajectory independent of player movement"));
  Check(FS47SkyVisitorState::Count(P) >= FS47SkyVisitorState::RequiredVisible(P), TEXT("each authored sight threshold is physically attainable"));
 }
 const FVector P(55, 700, 1200), Road = WorldPosition(P, TEXT("road")), Site = WorldPosition(P, TEXT("saro"));
 Check(Road.Equals(P + FVector(8000,0,0), 1e-9) && (Site + FVector(24,0,-300)).Equals(P,1e-9), TEXT("SARO and road draw the same geographic path in their distinct world frames"));
 const FVector GateLight = WorldPosition(FS47SkyVisitorState::MapPosition(1,0,FS47SkyVisitorState::Duration(1)/2),TEXT("saro"));
 Check(FMath::Abs(GateLight.X+1) < 1e-9 && GateLight.Y > 300 && GateLight.Z < -600,
  TEXT("single world light crosses the northern sky above the SARO gate sector"));
 FS47FreeformSkyState F;F.Begin(nullptr,4701986);F.Advance(1,8*3600.);
 Check(!F.bChosen&&!F.Active(),TEXT("Freeform first workday has no forced sky encounter"));
 const int32 SpentSeed=F.Seed;F.Advance(1,22*3600.);
 Check(F.Seed==SpentSeed&&!F.bChosen,TEXT("a quiet night cannot reroll while waiting or looking away"));
 F.Day=2;F.bChosen=true;F.Start=86400.+22*3600.;F.Pattern=2;
 F.Advance(2,F.Start+30.*(11.*3600./2700.));const FVector First=F.Position(0);
 FS47FreeformSkyState Copy;Copy.Begin(S47J::Read(S47J::Write(F.Save())),0);
 Check(Copy.Active()&&Copy.Position(0).Equals(First,1e-6)&&Copy.Seed==F.Seed,TEXT("Freeform midpass JSON restores exact world position and spent random draw"));
 Copy.Advance(2,Copy.Start+120.*(11.*3600./2700.));
 Check(!Copy.Position(0).Equals(First,.1)&&Copy.Count()==2&&!Copy.Position(1).Equals(Copy.Position(0),.1)&&Copy.ObservedPlaces.IsEmpty(),TEXT("unseen tracks continue and separate without inventing observations"));
 Copy.ObservedPlaces.Add(TEXT("saro"));F.Begin(Copy.Save(),0);
 Check(F.ObservedPlaces.Contains(TEXT("saro")),TEXT("a retained location cannot grant duplicate observation on Continue"));
 F.Advance(2,F.Start+6*3600.);
 Check(!F.Active(),TEXT("sleep or missed time expires a passage without a catch-up replay"));
 FS47FreeformSkyState Quiet;Quiet.Begin(nullptr,4701986);int32 Chosen=0;
 for(int32 Day=2;Day<102;++Day){Quiet.Advance(Day,(Day-1)*86400.+8*3600.);Chosen+=Quiet.bChosen;}
 Check(Chosen>0&&Chosen<40,TEXT("seeded Freeform opportunities remain sparse with many quiet nights"));
 // Formations: what each one is, when they come, what stops them.
 using FForm=FS47SkyFormationState;
 const auto Ahead=[](ES47SkyForm Form,int32 I,int32 N){return FForm::Slot(Form,I,N,0).X;};
 const auto Across=[](ES47SkyForm Form,int32 I,int32 N){return FForm::Slot(Form,I,N,0).Y;};
 bool Vee=true;for(int32 I=1;I<7;++I)Vee&=Ahead(ES47SkyForm::V,I,7)<Ahead(ES47SkyForm::V,0,7);
 Vee&=FMath::IsNearlyEqual(Across(ES47SkyForm::V,1,7),-Across(ES47SkyForm::V,2,7))&&FMath::IsNearlyEqual(Across(ES47SkyForm::V,5,7),-Across(ES47SkyForm::V,6,7))&&FMath::Abs(Across(ES47SkyForm::V,5,7))>FMath::Abs(Across(ES47SkyForm::V,1,7));
 Check(Vee,TEXT("the V has its point ahead and its two arms spreading back"));
 bool Row=true;for(int32 I=2;I<5;++I)Row&=FMath::IsNearlyEqual((Ahead(ES47SkyForm::Line,I,5)-Ahead(ES47SkyForm::Line,0,5))*(Across(ES47SkyForm::Line,1,5)-Across(ES47SkyForm::Line,0,5)),(Ahead(ES47SkyForm::Line,1,5)-Ahead(ES47SkyForm::Line,0,5))*(Across(ES47SkyForm::Line,I,5)-Across(ES47SkyForm::Line,0,5)),1.);
 Check(Row,TEXT("the line is straight"));
 bool Ring=true;for(int32 I=0;I<8;++I)Ring&=FMath::IsNearlyEqual(FForm::Slot(ES47SkyForm::Circle,I,8,40).Size(),290.,.01);
 Check(Ring&&!FForm::Slot(ES47SkyForm::Circle,0,8,0).Equals(FForm::Slot(ES47SkyForm::Circle,0,8,40),1.),TEXT("the circle holds its radius and turns"));
 Check(Ahead(ES47SkyForm::Triangle,0,6)>Ahead(ES47SkyForm::Triangle,1,6)&&Ahead(ES47SkyForm::Triangle,1,6)>Ahead(ES47SkyForm::Triangle,3,6)&&FMath::Abs(Across(ES47SkyForm::Triangle,5,6))>FMath::Abs(Across(ES47SkyForm::Triangle,2,6)),TEXT("the triangle widens row by row"));
 bool Apart=true;for(int32 I=0;I<8;++I)for(int32 J=I+1;J<8;++J)Apart&=FVector2D::Distance(FForm::Slot(ES47SkyForm::Scatter,I,8,0),FForm::Slot(ES47SkyForm::Scatter,J,8,0))>100;
 Check(Apart,TEXT("the scattered ones keep apart, no two reading as one"));
 FForm Fm;Fm.Begin(nullptr);
 Check(!FForm::Open(9*3600.)&&!FForm::Open(22*3600.)&&FForm::Open(25*3600.)&&!FForm::Open(32*3600.)&&FForm::Open(86400.+22*3600.)&&!FForm::Open(86400.+21*3600.),TEXT("formations keep to the night, and on the first night to after midnight"));
 // Three whole nights at the clock's own pace, nothing else going on.
 TArray<double> Starts;bool EveningQuiet=true,FitsPoints=true,High=true;TSet<int32> Forms;int32 Fast=0,Vanish=0;
 for(double Clock=9*3600.;Clock<3*86400.+7*3600.;Clock+=30)
 {
  Fm.Update(Clock);
  if(!Fm.Due(Clock))continue;
  const double Hour=FMath::Fmod(Clock,86400.)/3600.;
  Fm.StartNatural(Clock,0,0);Starts.Add(Clock);Forms.Add(int32(Fm.Form));Fast+=Fm.bFast?1:0;Vanish+=Fm.bVanish?1:0;FitsPoints&=Fm.Lights>=3&&Fm.Lights<=FForm::MaxLights;
  if(Hour>=12)EveningQuiet&=(Fm.Form==ES47SkyForm::Line||Fm.Form==ES47SkyForm::Scatter)&&!Fm.bFast&&!Fm.bVanish;
  Fm.Age=Fm.Seconds()*.5;for(int32 I=0;I<Fm.Lights;++I)High&=Fm.MapPosition(I).Y>1000&&Fm.MapPosition(I).Y<4000&&FVector2D(Fm.MapPosition(I).X,Fm.MapPosition(I).Z).Size()>1000;
  Fm.bActive=false;
 }
 bool Even=Starts.Num()>=10;for(int32 I=1;I<Starts.Num();++I){const double Gap=Starts[I]-Starts[I-1];Even&=Gap>=74*60.&&(Gap<=111*60.||Gap>6*3600.);}
 Lines.Add(FString::Printf(TEXT("sky visitors: %d formations in three nights, %d kinds, %d fast, %d going out"),Starts.Num(),Forms.Num(),Fast,Vanish));
 Check(Even&&Forms.Num()==5&&Fast>0&&Vanish>0&&FitsPoints,TEXT("formations come at regular intervals through the night, all five kinds, some fast and some going out"));
 Check(EveningQuiet&&High,TEXT("before midnight only a row or a loose handful; always high, never over the watcher's head"));
 FForm Late;Late.Begin(nullptr);Late.Update(25*3600.);const double Asked=Late.NextClock;
 Check(!Late.Due(Asked-1)&&Late.Due(Asked)&&Late.Due(Asked+FForm::LateBy)&&!Late.Update(Asked+FForm::LateBy)&&Late.Update(Asked+FForm::LateBy+1)&&!Late.bActive&&Late.Passes==0,TEXT("a pass missed or kept waiting too long is gone, never made up for"));
 Late.StartNatural(86400.+23*3600.,5,6);Late.Age=30;FForm Back;Back.Begin(S47J::Read(S47J::Write(Late.Save())));
 Check(Back.bActive&&Back.Form==Late.Form&&Back.Passes==1&&Back.NextClock==Late.NextClock&&Back.MapPosition(1).Equals(Late.MapPosition(1),.001),TEXT("a pass in the sky and the schedule survive Continue"));
 Late.bDev=true;Back.Begin(S47J::Read(S47J::Write(Late.Save())));Check(!Back.bActive&&Back.Passes==1,TEXT("a developer's pass is not saved"));
 FForm Gone;Gone.StartDev(ES47SkyForm::V,2,0,0,0,2600,950);Gone.Age=Gone.Seconds()*.6-1;const double LitAt=Gone.Level(0);Gone.Age=Gone.Seconds()*.6+7*.4;
 Check(LitAt>.5&&Gone.Level(0)==0&&Gone.Level(6)<=1&&!Gone.Finished(),TEXT("going out is one light after another, in place"));
 Gone.Age=Gone.Seconds()*.6+7*.4+.4;Check(Gone.Finished(),TEXT("and then the pass is over"));
 FForm Off;Off.StartDev(ES47SkyForm::Line,0,0,0,0,2600,950);Off.LeaveAt=Off.Age;const double Now=Off.Age;Off.Age=Now+1.7;
 Check(Off.Level(0)==0&&Off.Finished(),TEXT("something else starting sends them off within two seconds"));
 FForm Cross;Cross.StartDev(ES47SkyForm::V,0,0,0,0,2600,950);Cross.Age=Cross.Seconds()*.5;
 Check(Cross.MapPosition(0).X>2000&&FMath::Abs(Cross.MapPosition(0).Z)<1,TEXT("a developer's pass crosses in front of whoever asked"));
 Cross=FForm();Cross.StartDev(ES47SkyForm::Circle,1,0,0,0,2600,950);Check(Cross.bFast&&Cross.Lights==8&&Cross.Level(0)==0,TEXT("each formation and pace can be asked for, and it comes up from nothing"));
 for(const TCHAR* Area:{TEXT("saro"),TEXT("road"),TEXT("station01"),TEXT("diner")})
 {const FVector Map(300,1500,-700);Check(MapPoint(WorldPosition(Map,Area),Area).Equals(Map,1e-6),TEXT("the player's place goes back onto the map from any outdoor area"));}
 // The glint (Tom, 9 November), at its own defaults whatever the command line set.
 using FGlint=FS47SkyGlint;
 const double KeepSize=FGlint::SizeScale,KeepTwinkle=FGlint::Twinkle,KeepChroma=FGlint::Chroma;
 FGlint::SizeScale=FGlint::DefaultSize;FGlint::Twinkle=FGlint::DefaultTwinkle;FGlint::Chroma=FGlint::DefaultChroma;
 const double Deg=UE_DOUBLE_PI/180.;
 Check(FGlint::Strength(3*Deg)>.8&&FGlint::Strength(5*Deg)>FGlint::Strength(20*Deg)&&FGlint::Strength(20*Deg)>FGlint::Strength(40*Deg)&&FGlint::Strength(40*Deg)>=FGlint::Strength(70*Deg)&&FGlint::Strength(70*Deg)<.1,TEXT("the glint is strongest low over the horizon and faint high up"));
 Check(FGlint::DefaultSize>=1.5&&FGlint::DefaultSize<=2.,TEXT("the lights are drawn one and a half to two times their old size"));
 struct FRun{double Mean[3]={0,0,0},BrightDev=0,Tinted=0,Top=0,Low=9,Swing=0;int32 Turns=0,Kinds[3]={0,0,0};};
 const auto Watch=[](int32 Light,double Elev)
 {
  FRun Run;const int32 Frames=1200;double LastB=0;
  for(int32 Frame=0;Frame<Frames;++Frame)
  {
   double Swell=1;const FVector G=FGlint::Gains(100.+Frame/60.,Light,Elev,&Swell);
   const double Lum=(G.X+G.Y+G.Z)/3.;
   for(int32 C=0;C<3;++C){Run.Mean[C]+=G[C]/Frames;Run.Top=FMath::Max(Run.Top,G[C]);Run.Low=FMath::Min(Run.Low,G[C]);}
   Run.BrightDev+=FMath::Square(Lum-1.)/Frames;Run.Swing=FMath::Max(Run.Swing,FMath::Abs(Swell-1.));
   if(Frame>0&&(Lum-1.)*(LastB-1.)<0)++Run.Turns;LastB=Lum;
   const double Hi=G.GetMax(),Lo=G.GetMin();
   if(Hi>Lo*1.25){Run.Tinted+=1./Frames;++Run.Kinds[G.X>=Hi?0:G.Y>=Hi?1:2];}
  }
  Run.BrightDev=FMath::Sqrt(Run.BrightDev);return Run;
 };
 const FRun LowRun=Watch(3,5*Deg),HighRun=Watch(3,70*Deg),Other=Watch(4,5*Deg);
 Lines.Add(FString::Printf(TEXT("sky visitors: glint at 5 degrees: strength varies %.2f, %d turns in 20 s, tinted %.0f%% (red %d, green %d, blue %d frames), gains %.2f to %.2f; at 70 degrees varies %.2f, tinted %.0f%%"),
  LowRun.BrightDev,LowRun.Turns,LowRun.Tinted*100,LowRun.Kinds[0],LowRun.Kinds[1],LowRun.Kinds[2],LowRun.Low,LowRun.Top,HighRun.BrightDev,HighRun.Tinted*100));
 bool Balanced=true;for(int32 C=0;C<3;++C)Balanced&=FMath::Abs(LowRun.Mean[C]-1.)<.06&&FMath::Abs(HighRun.Mean[C]-1.)<.03;
 Check(Balanced,TEXT("on average the glint neither brightens, darkens nor tints a light"));
 Check(LowRun.BrightDev>.06&&LowRun.BrightDev<.3&&LowRun.Turns>=60&&LowRun.Turns<=600,TEXT("low down it flickers quickly and unevenly, not a slow pulse"));
 Check(LowRun.Tinted>.05&&LowRun.Tinted<.4&&LowRun.Kinds[0]>0&&LowRun.Kinds[1]>0&&LowRun.Kinds[2]>0,TEXT("low down it is white most of the time and now and then a touch red, green or blue"));
 Check(LowRun.Top<2.4&&LowRun.Low>.3&&LowRun.Swing<=.2,TEXT("never a disco lamp: no channel far off, the size moves a little"));
 Check(HighRun.BrightDev<LowRun.BrightDev*.3&&HighRun.Tinted<.03,TEXT("high up it hardly twinkles and keeps its colour"));
 Check(FGlint::Gains(123.4,3,5*Deg)==FGlint::Gains(123.4,3,5*Deg)&&FMath::Abs(Other.BrightDev-LowRun.BrightDev)<.1&&!FGlint::Gains(123.4,3,5*Deg).Equals(FGlint::Gains(123.4,4,5*Deg),1e-4),TEXT("the glint is fixed by time and light, and no two lights twinkle alike"));
 FGlint::Twinkle=0;FGlint::Chroma=0;double Plain=0;
 Check(FGlint::Gains(55.5,2,3*Deg,&Plain).Equals(FVector::OneVector,0.)&&Plain==1.,TEXT("with twinkle and colour at nought a light is drawn as before"));
 FGlint::SizeScale=KeepSize;FGlint::Twinkle=KeepTwinkle;FGlint::Chroma=KeepChroma;
 // D48-20261110 (D46-26): the look beyond the glint. Two lights watched for two minutes at sixty frames a second.
 {
  struct FWatch{double BreathLo=9,BreathHi=0,BreathMean=0,WanderMax=0,JumpShare=0,JumpMax=0,Cov=0,Var=0,VarOther=0;int32 BreathTurns=0;FLinearColor TintMean=FLinearColor::Black;float TintLo=9,TintHi=0;};
  const FLinearColor Amber=S47Three::Hex(0xffdfb4);
  const auto Look=[&Amber](int32 Light,int32 Other)
  {
   FWatch Wt;const int32 Frames=7200;double Prev=1;
   for(int32 Frame=0;Frame<Frames;++Frame)
   {
    const double Tm=300.+Frame/60.,Br=FGlint::Breath(Tm,Light);
    Wt.BreathLo=FMath::Min(Wt.BreathLo,Br);Wt.BreathHi=FMath::Max(Wt.BreathHi,Br);Wt.BreathMean+=Br/Frames;
    if(Frame>0&&(Br-1.)*(Prev-1.)<0)++Wt.BreathTurns;Prev=Br;
    const double Bo=FGlint::Breath(Tm,Other);Wt.Cov+=(Br-1.)*(Bo-1.);Wt.Var+=FMath::Square(Br-1.);Wt.VarOther+=FMath::Square(Bo-1.);
    bool bJump=false;const FVector2D Away=FGlint::Wander(Tm,Light,&bJump);
    if(bJump){Wt.JumpShare+=1./Frames;Wt.JumpMax=FMath::Max(Wt.JumpMax,Away.Size());}else Wt.WanderMax=FMath::Max(Wt.WanderMax,Away.Size());
    const FLinearColor Tc=FGlint::Tint(Tm,Light,Amber);
    Wt.TintMean+=Tc/float(Frames);Wt.TintLo=FMath::Min(Wt.TintLo,Tc.B/Tc.R);Wt.TintHi=FMath::Max(Wt.TintHi,Tc.B/Tc.R);
   }
   return Wt;
  };
  const FWatch WA=Look(2,5),WB=Look(5,2);
  const double InStep=WA.Var>0&&WA.VarOther>0?FMath::Abs(WA.Cov)/FMath::Sqrt(WA.Var*WA.VarOther):1.;
  Lines.Add(FString::Printf(TEXT("sky visitors: look: breath %.2f to %.2f (mean %.3f, %d turns in 120 s, correlation %.2f with another light); wander to %.4f, jumps %.2f%% of the time to %.4f; tint blue/red %.2f to %.2f"),
   WA.BreathLo,WA.BreathHi,WA.BreathMean,WA.BreathTurns,InStep,WA.WanderMax,WA.JumpShare*100,WA.JumpMax,WA.TintLo,WA.TintHi));
  Check(WA.BreathLo>=.75&&WA.BreathHi<=1.2&&WA.BreathHi-WA.BreathLo>.15&&FMath::Abs(WA.BreathMean-1.)<.08&&WA.BreathTurns>=8&&WA.BreathTurns<=120,TEXT("each light breathes slowly and unevenly, about its own brightness"));
  Check(InStep<.5&&FMath::Abs(WA.BreathMean-WB.BreathMean)<.1,TEXT("no two lights breathe in step"));
  Check(WA.WanderMax>.0005&&WA.WanderMax<=.0022&&WA.JumpShare>.001&&WA.JumpShare<.03&&WA.JumpMax>.0035&&WA.JumpMax<.008,TEXT("a light wanders within a tenth of a degree and now and then jumps a third of one for under half a second"));
  Check(FMath::Abs(WA.TintMean.R-Amber.R)<.01f&&FMath::Abs(WA.TintMean.B-Amber.B)<.01f&&WA.TintLo<Amber.B/Amber.R*.9f&&WA.TintHi>Amber.B/Amber.R*1.1f&&WA.TintHi<Amber.B/Amber.R*1.4f,TEXT("the colour drifts slowly warmer and cooler about the light's own, never far"));
  double HaloLow=0,HaloHigh=0,GainLow=0,GainHigh=0,StreakLow=0,StreakHigh=0,StreakGainFull=0,StreakGainFaint=0,GainBoost=0,HaloBoost=0;
  FGlint::Looks(FGlint::Strength(3*Deg),4.,HaloLow,GainLow,StreakLow,StreakGainFull);
  FGlint::Looks(FGlint::Strength(60*Deg),4.,HaloHigh,GainHigh,StreakHigh,StreakGainFull);
  FGlint::Looks(FGlint::Strength(3*Deg),1.,HaloLow,GainLow,StreakLow,StreakGainFaint);
  FGlint::Looks(.5,60.,HaloBoost,GainBoost,StreakLow,StreakGainFull);
  Check(HaloLow>HaloHigh&&HaloLow>=4.&&HaloHigh>=2.&&GainLow*4.<1.&&GainHigh*4.<1.&&GainLow>GainHigh&&GainBoost*60.<1.&&HaloBoost>HaloHigh,TEXT("the halo is wide and dim, wider low over the horizon, and never clips at any power"));
  Check(StreakGainFull>.25&&StreakGainFaint==0.&&StreakLow>StreakHigh&&FGlint::CoreK<.7,TEXT("glare streaks on the brightest only, longer low down; the hot core is small"));
  Check(FGlint::Sprites==4&&FGlint::Breath(12.,3)==FGlint::Breath(12.,3)&&FGlint::Wander(12.,3)==FGlint::Wander(12.,3)&&FGlint::Tint(12.,3,Amber)==FGlint::Tint(12.,3,Amber),TEXT("the look is fixed by time and light (nothing drawn at random, nothing saved)"));
 }
 // AGENDA-LEAVE-20261125: the crew's leaving and coming back over the array (FS47SkyFormationState::StartShow): quick out, slow in, on
 // the one bearing, gathered over the array between, every light out by the end; the other way round coming back
 {
  using AgF = FS47SkyFormationState;
  const double AgX = 33, AgY = 1200, AgZ = -300, AgHd = AgF::HeadingOf(S47AlienAgenda::LeaveBearing);
  const int32 AgN = AgF::ShowLights;
  const auto Flat = [&](const FVector& AgP) { return FVector2D(AgP.X - AgX, AgP.Z - AgZ); };
  const auto BearingOf = [&](const FVector& AgP) { const FVector2D AgD = Flat(AgP); return FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(AgD.X, -AgD.Y)) + 360., 360.); };
  bool bOut = true, bIn = true, bGathered = true, bLevels = true;
  // the leaving: each light farther out each second once it goes, never back; gathered within 900 m of the point over the array
  for (int32 AgL = 0; AgL < AgN; ++AgL)
  {
   double AgWas = -1;
   for (double AgT = AgF::LeaveGo; AgT < AgF::ShowLeaveSeconds; AgT += .5) { const double AgD = Flat(AgF::ShowAt(1, AgL, AgN, AgT, AgX, AgY, AgZ, AgHd)).Size(); bOut &= AgD >= AgWas - .01; AgWas = AgD; }
   bOut &= AgWas > AgF::ShowFar * .6 && FMath::Abs(BearingOf(AgF::ShowAt(1, AgL, AgN, AgF::ShowLeaveSeconds - 1., AgX, AgY, AgZ, AgHd)) - S47AlienAgenda::LeaveBearing) < 3.;
   bGathered &= FVector::Dist(AgF::ShowAt(1, AgL, AgN, AgF::LeaveGathered, AgX, AgY, AgZ, AgHd), FVector(AgX, AgY, AgZ) + FVector(FMath::Sin(AgHd), 0, FMath::Cos(AgHd)) * AgF::ShowOut) < 900.;
   // coming back: far out on the same bearing as they wink in, nearer each second, gathered over the array when they hang
   AgWas = 1e12;
   for (double AgT = AgF::BackWinked; AgT <= AgF::BackHere; AgT += .5) { const double AgD = Flat(AgF::ShowAt(2, AgL, AgN, AgT, AgX, AgY, AgZ, AgHd)).Size(); bIn &= AgD <= AgWas + .01; AgWas = AgD; }
   bIn &= Flat(AgF::ShowAt(2, AgL, AgN, AgF::BackWinked, AgX, AgY, AgZ, AgHd)).Size() > AgF::ShowFar * .9 && FMath::Abs(BearingOf(AgF::ShowAt(2, AgL, AgN, AgF::BackWinked, AgX, AgY, AgZ, AgHd)) - S47AlienAgenda::LeaveBearing) < 3.;
   bGathered &= FVector::Dist(AgF::ShowAt(2, AgL, AgN, AgF::BackHere + 2., AgX, AgY, AgZ, AgHd), FVector(AgX, AgY, AgZ) + FVector(FMath::Sin(AgHd), 0, FMath::Cos(AgHd)) * AgF::ShowOut) < 900.;
   // levels: nothing at the start, all up while gathered or hanging, all out at the end; out one after another from the front
   bLevels &= AgF::ShowLevel(1, AgL, AgN, 0.) == 0. && AgF::ShowLevel(1, AgL, AgN, AgF::LeaveGathered) > .5 && AgF::ShowLevel(1, AgL, AgN, AgF::ShowLeaveSeconds - .05) == 0.;
   bLevels &= AgF::ShowLevel(2, AgL, AgN, 0.) == 0. && AgF::ShowLevel(2, AgL, AgN, AgF::BackWinked) > .5 && AgF::ShowLevel(2, AgL, AgN, AgF::BackHold) > .5 && AgF::ShowLevel(2, AgL, AgN, AgF::ShowBackSeconds) == 0.;
  }
  bLevels &= AgF::ShowLevel(1, 0, AgN, AgF::LeaveWink + .3) == 0. && AgF::ShowLevel(1, AgN - 1, AgN, AgF::LeaveWink + .3) > .5 && AgF::ShowLevel(2, AgN - 1, AgN, 5.) > .5 && AgF::ShowLevel(2, 0, AgN, 5.) == 0.;
  AgF AgS; AgS.StartShow(1, AgX, AgY, AgZ, S47AlienAgenda::LeaveBearing);
  const bool bLeave = AgS.bActive && AgS.bDev && AgS.Show == 1 && AgS.Lights == AgN && AgS.Seconds() == AgF::ShowLeaveSeconds && !AgS.Finished() && !AgS.Save()->HasField(TEXT("pass"));
  AgS.Age = AgF::ShowLeaveSeconds; const bool bDone = AgS.Finished();
  AgS.StartShow(2, AgX, AgY, AgZ, S47AlienAgenda::LeaveBearing); const bool bBack = AgS.Show == 2 && AgS.Form == ES47SkyForm::V && AgS.Seconds() == AgF::ShowBackSeconds && AgF::ShowBackSeconds > 2. * AgF::ShowLeaveSeconds;
  AgS.StartDev(ES47SkyForm::V, 0, AgX, AgZ, 0., 2600., 950.); const bool bPlain = AgS.Show == 0 && AgS.Seconds() == 95.;
  // The real finale holds exactly 47 seconds from gathered to departure, including across Continue.
  AgS.StartShow(1, AgX, AgY, AgZ, S47AlienAgenda::LeaveBearing);
  AgS.bFinale = true;
  AgS.ShowHold = S47Tension::FinaleHoldS;
  AgS.Age = AgF::LeaveGathered + 30.;
  AgF Resumed; Resumed.Begin(S47J::Read(S47J::Write(AgS.Save())));
  bool bHold = Resumed.bActive && Resumed.bFinale && Resumed.Show == 1 && Resumed.Age == AgS.Age && Resumed.Heading == AgS.Heading
   && Resumed.ShowAge() == AgF::LeaveGathered && Resumed.MapPosition(0).Equals(AgS.MapPosition(0), .001)
   && Resumed.Seconds() == AgF::ShowLeaveSeconds + 47. - AgF::OrdinaryHold;
  Resumed.Age = AgF::LeaveGathered + 46.99;
  bHold &= !Resumed.DepartureStarted() && !Resumed.Finished();
  Resumed.Age = AgF::LeaveGathered + 47.;
  bHold &= Resumed.DepartureStarted() && Resumed.ShowAge() == AgF::LeaveGo
   && S47HiveMark::HeldLine(FMath::RoundToInt(Resumed.GatheredHold())).Contains(TEXT("47 SEC"));
  FS47SkyVisitors AfterBurst(nullptr); auto SavedAfter = S47J::New();
  S47J::Set(SavedAfter,TEXT("formation"),Resumed.Save());S47J::Set(SavedAfter,TEXT("agendaLeft"),30);
  AfterBurst.BeginFreeform(SavedAfter);
  bHold &= AfterBurst.bShowBurst && AfterBurst.LeftNight == 30 && AfterBurst.Formation.DepartureStarted()
   && S47AlienAgenda::ShowDue(30,26.,AfterBurst.LeftNight,AfterBurst.ReturnedNight) == S47AlienAgenda::EShow::None;
  Resumed.Age = Resumed.Seconds();
  bHold &= Resumed.Finished();
  AgS.StartShow(1, AgX, AgY, AgZ, S47AlienAgenda::LeaveBearing);
  bHold &= !AgS.bFinale && AgS.ShowHold == 0. && AgS.Seconds() == AgF::ShowLeaveSeconds;
  const double UpYard = FMath::RadiansToDegrees(FMath::Atan2(AgF::ShowUp, AgF::ShowOut)), UpFar = FMath::RadiansToDegrees(FMath::Atan2(AgF::ShowUp + AgF::ShowRise, AgF::ShowOut + AgF::ShowFar));
  Check(bOut && bIn && bGathered && bLevels && bLeave && bDone && bBack && bPlain && bHold && UpYard > 20. && UpYard < 35. && UpFar < 6.,
   *FString::Printf(TEXT("the crew's leaving: gathered over the array %.0f degrees up, a fast line out on %03.0f in %.0f s winking out from the front %.1f degrees up; the coming back the other way, a slow V in %.0f s; night 30 resumes its hold and bearing across Continue"),
    UpYard, S47AlienAgenda::LeaveBearing, AgF::ShowLeaveSeconds, UpFar, AgF::ShowBackSeconds));
 }
 // N-79 (s47.tension.LeaveYours): the leaving goes out over the place they followed most
 {
  namespace AgA = S47AlienAgenda; using AgF = FS47SkyFormationState;
  const auto MkF = [](int32 N, double Deg, const TCHAR* Place) { AgA::FFollow E; E.Night = N; E.Clock = N * 86400. + 80000.; E.Deg = Deg; E.DistM = 3200.; E.Place = Place; return E; };
  TArray<AgA::FFollow> Three; Three.Add(MkF(16, 254., TEXT("windmill"))); Three.Add(MkF(17, 253.6, TEXT("windmill"))); Three.Add(MkF(20, 90., TEXT("tank")));
  TArray<AgA::FFollow> Two; Two.Add(MkF(16, 254., TEXT("windmill"))); Two.Add(MkF(17, 254., TEXT("windmill")));
  TArray<AgA::FFollow> Tie; Tie.Add(MkF(16, 90., TEXT("tank"))); Tie.Add(MkF(17, 254., TEXT("windmill"))); Tie.Add(MkF(18, 90., TEXT("tank"))); Tie.Add(MkF(19, 120., TEXT("windmill")));
  TArray<AgA::FFollow> Bare; Bare.Add(MkF(16, 47.2, TEXT(""))); Bare.Add(MkF(17, 46.9, TEXT(""))); Bare.Add(MkF(18, 47.4, TEXT("")));
  const bool bPure = AgA::LeaveBearingFor(Three, 305.) == 254. && AgA::LeaveBearingFor(Two, 305.) == 305. && AgA::LeaveBearingFor(TArray<AgA::FFollow>(), 305.) == 305.
   && AgA::LeaveBearingFor(Tie, 305.) == 120. // two each: the newest place's newest entry
   && AgA::LeaveBearingFor(Bare, 305.) == 48.; // no place names: grouped by sector; 47 written 48
  bool bNo47 = true;
  for (int32 D = 0; D < 360; ++D) { const int32 Q = AgA::NoFortySevenDeg(D); bNo47 &= Q % 100 != 47 && Q >= 0 && Q < 360 && (D % 100 == 47 ? Q == D + 1 : Q == D); }
  bNo47 &= AgA::NoFortySevenDeg(47.) == 48 && AgA::NoFortySevenDeg(147.4) == 148 && AgA::NoFortySevenDeg(247.) == 248 && AgA::NoFortySevenDeg(347.) == 348 && AgA::NoFortySevenDeg(-13.) == 347 + 1 && AgA::NoFortySevenDeg(359.6) == 0;
  // the study log's entries with a position become follows (bearing and distance from SARO); those without one are left out
  const auto SaroPlus = [](double DegIn, double M) { const double Rd = FMath::DegreesToRadians(DegIn); return FVector2D(S47Geo::SARO_IN_ROAD.X + FMath::Sin(Rd) * M, S47Geo::SARO_IN_ROAD.Z - FMath::Cos(Rd) * M); };
  TArray<S47Dossier::FStudy> Log;
  for (int32 N = 16; N < 20; ++N) { S47Dossier::FStudy Se; Se.Night = N; Se.Clock = N * 86400. + 80000.; Se.Kind = S47Dossier::EStudy::Lamp; Se.bAt = N != 18; const FVector2D Pt = SaroPlus(254., 3200.); Se.RoadX = Pt.X; Se.RoadZ = Pt.Y; Se.Place = TEXT("windmill"); Log.Add(Se); }
  const TArray<AgA::FFollow> FromLog = FollowsFromStudy(Log);
  const bool bKept = FromLog.Num() == 3 && FMath::Abs(FromLog[0].Deg - 254.) < .5 && FMath::Abs(FromLog[0].DistM - 3200.) < 1. && FromLog[2].Night == 19;
  const bool bBack = AgA::LeaveBearingFor(FromLog, 305.) == 254. && AgA::LeaveBearingFor(FollowsFromStudy(TArray<S47Dossier::FStudy>()), 305.) == 305.
   && AgA::LeaveBearingFor(FollowsFromStudy(TArray<S47Dossier::FStudy>(Log.GetData(), 2)), 305.) == 305.; // fewer than three with a position: 305
  // the show goes out over 254, within 3 degrees, as the fixed one does over 305
  const double Hd = AgF::HeadingOf(254.);
  const auto Brg = [&](const FVector& P) { const double X = P.X, Zs = P.Z; return FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(X, -Zs)) + 360., 360.); };
  bool bShow = true;
  for (int32 L = 0; L < 6; ++L) bShow &= FMath::Abs(Brg(AgF::ShowAt(1, L, 6, AgF::ShowLeaveSeconds - 1., 33., 1200., -300., Hd) - FVector(33., 1200., -300.)) - 254.) < 3.;
  Check(bPure && bNo47 && bKept && bBack, TEXT("the leaving's bearing (N-79): three follows at a place on 254 give 254, two give 305, a tie the newest place, none 305; 47 is never shown (047, 147, 247, 347 become 048 and so on); the study log's entries with a position are the follows, fewer than three with one give 305"));
  Check(bShow, TEXT("the leaving show over a followed place goes out within 3 degrees of 254 (the fixed one over 305 is checked above)"));
 }
 Good &= S47SelfTurnSign::SelfTest(Lines); // SELF-TURN-SIGN-20261124
 return Good;
}
