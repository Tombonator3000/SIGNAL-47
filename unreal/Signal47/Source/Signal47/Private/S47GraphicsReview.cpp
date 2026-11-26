#include "S47GraphicsReview.h"
#include "S47StrangeLight.h"
#include "S47Web.h"
#include "S47Main.h"
#include "S47Story.h"
#include "S47Timeline.h"
#include "S47Walker.h"
#include "S47World.h"
#include "S47Legs.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Station.h"
#include "S47Night.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47Flashlight.h"
#include "S47Truck.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47UI.h"
#include "S47Keys.h"
#include "S47PlaylogFixes.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace S47GraphicsReview
{
enum class EState { World, RackOnline, RackDark, IndicatorsOnline, IndicatorsDark, ReceiverOnline, ReceiverDark,
 FlashlightOff, FlashlightOn, HeadlightsOff, HeadlightsOn, MenuTitle, MenuPause, MenuSettings, MenuSave, MenuLoad, MenuNotebook,
 ExteriorOnline, ExteriorCut, ExteriorRestored };
static bool ExteriorPowerState(EState State)
{ return State == EState::ExteriorOnline || State == EState::ExteriorCut || State == EState::ExteriorRestored; }
// Eye: metres above the floor (-1: the player's own). Drop > 0: a close-up of a lamp (LampX, LampH above the floor, LampZ): the lens
// stands Drop metres under it, the yaw, pitch and eye height are worked out to look at it, and the shot waits longer for the moths.
struct FCamera { const TCHAR* Name; const TCHAR* Area; double X, Z, Yaw, Pitch; int32 Lab = -1; EState State = EState::World;
 double Eye = -1, LampX = 0, LampZ = 0, LampH = 0, Drop = 0; };
static bool ReviewExteriorSources(AS47Web* W, const TCHAR* State, bool Online)
{
 // Read the actual native emitters and lens material, not a computed desired feed.
 // This runs only for the three opt-in fixture review cameras below.
 TArray<USpotLightComponent*> Lights; W->GetComponents(Lights);
 TArray<UStaticMeshComponent*> Meshes; W->GetComponents(Meshes);
 const bool Lookdev = !FParse::Param(FCommandLine::Get(), TEXT("S47LookdevOff"));
 bool Pass = true;
 for (const TCHAR* Role : { TEXT("WestSouth"), TEXT("WestNorth"), TEXT("WingWest"), TEXT("WingEast"), TEXT("LabDoor"), TEXT("AnnexSouth"), TEXT("FireExit") })
 {
  const FString LightName = FString(TEXT("S47Exterior_")) + Role;
  const FString MeshName = FString(TEXT("S47Fixture_")) + (FString(Role) == TEXT("FireExit") ? TEXT("EntranceCanopy") : Role);
  USpotLightComponent* Light = nullptr; UStaticMeshComponent* Fixture = nullptr;
  for (USpotLightComponent* L : Lights) if (L && L->GetName() == LightName) Light = L;
  for (UStaticMeshComponent* Mesh : Meshes) if (Mesh && Mesh->GetName() == MeshName) Fixture = Mesh;
  const int32 Slot = Fixture ? Fixture->GetMaterialIndex(TEXT("M_ExteriorFixtures_Lens")) : -1;
  UMaterialInterface* Lens = Fixture && Slot >= 0 ? Fixture->GetMaterial(Slot) : nullptr;
  FLinearColor Emission = FLinearColor::Black;
  const bool LensValue = Lens && Lens->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")), Emission);
  const float E = FMath::Max3(Emission.R, Emission.G, Emission.B);
  const bool LightState = Light && (Online ? Light->IsVisible() && Light->Intensity > .001f : !Light->IsVisible() && Light->Intensity < .001f);
  const bool LensState = LensValue && (Online ? E > .001f : E < .001f);
  double FacadeAngle = -1;
  bool Beam = true;
  if (Light && Fixture && FString(Role) != TEXT("FireExit"))
  {
   // One metre below the actual mounting plate is the wall surface, not an
   // invented floating target. New optics must place it inside the useful cone.
   const FVector WallPoint = Fixture->GetComponentLocation() + FVector(0, 0, -100);
   const FVector ToWall = (WallPoint - Light->GetComponentLocation()).GetSafeNormal();
   FacadeAngle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Light->GetForwardVector(), ToWall), -1., 1.)));
   Beam = !Lookdev || FacadeAngle < Light->InnerConeAngle;
  }
  Pass &= LightState && LensState && Beam;
  UE_LOG(LogTemp, Display, TEXT("S47: fixture readback %s %s visible=%d cd=%.4f lens=%.4f facadeAngle=%.3f inner=%.3f outer=%.3f sourceRadiusCm=%.3f lookdev=%d pass=%d"),
   State, Role, Light && Light->IsVisible() ? 1 : 0, Light ? Light->Intensity : -1.f, E, FacadeAngle,
   Light ? Light->InnerConeAngle : -1.f, Light ? Light->OuterConeAngle : -1.f,
   Light ? Light->SourceRadius : -1.f, Lookdev ? 1 : 0, LightState && LensState && Beam ? 1 : 0);
 }
 return Pass;
}
static constexpr int32 WorldCameraCount = 20;
// -S47GraphicsCam=<name>:<area>:<x>:<z>:<yaw deg>:<pitch deg>[:<eye m>]: the review's own cameras, after the built-in ones in the selection.
struct FCustomCamera { FString Name, Area; double X = 0, Z = 0, Yaw = 0, Pitch = 0, Eye = -1; };
// three.js metres, yaw and pitch in radians. Kept identical for baseline, candidate and PSO recording.
static const FCamera Cameras[] = {
 { TEXT("control"), TEXT("saro"), 2.8, 3.5, 0.22, -0.10 },
 { TEXT("crt"), TEXT("saro"), 1.8, -0.8, 0, -0.10 },
 { TEXT("annex"), TEXT("saro"), -2.5, 8.0, -1.2, -0.15 },
 { TEXT("corridor"), TEXT("saro"), 3.2, 4.5, -1.5708, -0.06 },
 { TEXT("lab-normal"), TEXT("saro"), 15.5, -1, 0, -0.12, 0 },
 { TEXT("lab-safe"), TEXT("saro"), 15.5, -1, 0, -0.12, 1 },
 { TEXT("lab-print"), TEXT("saro"), 15.5, -1, 0, -0.12, 2 },
 { TEXT("yard"), TEXT("saro"), 9, -8, 0, -0.04 },
 { TEXT("service-yard"), TEXT("saro"), 11.2, -11, -1.5708, -0.2 },
 { TEXT("lot"), TEXT("saro"), 7, 19, 0.08, 0.02 },
 { TEXT("motel"), TEXT("saro"), -39, 684, 0.7, -0.05 },
 { TEXT("room6"), TEXT("room6"), -1.1, -7997.7, -0.15, -0.12 },
 { TEXT("station"), TEXT("station01"), -21.4, 8030.2, -0.5227048, -0.03 },
 { TEXT("hut"), TEXT("station01"), -10.6, 8004.2, 0.35, -0.12 },
 { TEXT("highway"), TEXT("road"), 8002, 1978, -0.05, -0.03 },
 { TEXT("diner-outside"), TEXT("diner"), 7990, 2013, 0.85, -0.03 },
 // (REFACTOR-C-20261119: V2's front aisle at plan (10.50, 2.60) facing the counter, S47MesaDinerV2::ReviewCamera; the old kit's view
 // at 7977.15, 1999.95 would stand in a mid booth)
 { TEXT("diner"), TEXT("diner"), 7979.35, 1998.45, 1.5708, -0.10 },
 { TEXT("caliche"), TEXT("diner"), 7998.5, 2040, 3.14159, -0.02 },
 { TEXT("old-road"), TEXT("roswell"), 19080.25, -4575.53, 0.1, -0.02 },
 { TEXT("cab"), TEXT("saro"), 0, 0, 0, 0 },
 { TEXT("cab-controls"), TEXT("saro"), 0, 0, 0, 0 },
 // Opt-in lookdev view of the actual parked service vehicle, at its production anchor.
 { TEXT("jeep-exterior"), TEXT("saro"), 12.5, 13.5, 0.58, -0.05 },
 // Opt-in: the driver's seat, looking between the left door mirror and the inside mirror (S47Mirrors).
 { TEXT("cab-mirrors"), TEXT("saro"), 0, 0, 0, 0 },
 { TEXT("cab-right"), TEXT("saro"), 0, 0, 0, 0 },
 { TEXT("cab-seat"), TEXT("saro"), 0, 0, 0, 0 },
 // Extra state coverage is opt-in; the original twenty cameras retain their baseline views.
 { TEXT("motel-lobby"), TEXT("saro"), -46, 675.7, -0.64, -0.12 },
 // Identical physical lens across the road/SARO area handover:
 // roadThree = saroThree + (8024,0,-300); the large sign centre is
 // (-32.9,3.7014316154,680.2) / (7991.1,3.7014316154,380.2).
 { TEXT("motel-sign-road"), TEXT("road"), 7998, 410, 0.22753, 0.12 },
 { TEXT("motel-sign-near"), TEXT("saro"), -26, 710, 0.22753, 0.12 },
 { TEXT("motel-neon-front"), TEXT("saro"), -30, 655, 2.471, 0.10 },
 // Stand on the new pool's north-west deck and look across the water toward
 // the room row's rear wall, keeping the pool/room relationship readable.
 { TEXT("motel-rear"), TEXT("saro"), -63, 692.5, -2.50, -0.12 },
 { TEXT("rack-online"), TEXT("saro"), 0, 0, 0, 0, -1, EState::RackOnline },
 { TEXT("rack-dark"), TEXT("saro"), 0, 0, 0, 0, -1, EState::RackDark },
 { TEXT("indicators-online"), TEXT("saro"), -0.4, 2.2, UE_DOUBLE_PI, -0.35, -1, EState::IndicatorsOnline },
 { TEXT("indicators-dark"), TEXT("saro"), -0.4, 2.2, UE_DOUBLE_PI, -0.35, -1, EState::IndicatorsDark },
 { TEXT("receiver-online"), TEXT("station01"), -11.85, 8003.3, 0, -0.4, -1, EState::ReceiverOnline },
 { TEXT("receiver-dark"), TEXT("station01"), -11.85, 8003.3, 0, -0.4, -1, EState::ReceiverDark },
 { TEXT("flashlight-off"), TEXT("saro"), 11.2, -11, -1.5708, -0.2, -1, EState::FlashlightOff },
 { TEXT("flashlight-on"), TEXT("saro"), 11.2, -11, -1.5708, -0.2, -1, EState::FlashlightOn },
 { TEXT("headlights-off"), TEXT("saro"), 0, 0, 0, 0, -1, EState::HeadlightsOff },
 { TEXT("headlights-on"), TEXT("saro"), 0, 0, 0, 0, -1, EState::HeadlightsOn },
 { TEXT("menu-title"), TEXT("saro"), 2.8, 3.5, 0.22, -0.10, -1, EState::MenuTitle },
 { TEXT("menu-pause"), TEXT("saro"), 2.8, 3.5, 0.22, -0.10, -1, EState::MenuPause },
 { TEXT("menu-settings"), TEXT("saro"), 2.8, 3.5, 0.22, -0.10, -1, EState::MenuSettings },
 { TEXT("menu-save"), TEXT("saro"), 2.8, 3.5, 0.22, -0.10, -1, EState::MenuSave },
 { TEXT("menu-load"), TEXT("saro"), 2.8, 3.5, 0.22, -0.10, -1, EState::MenuLoad },
 { TEXT("menu-notebook"), TEXT("saro"), 2.8, 3.5, 0.22, -0.10, -1, EState::MenuNotebook },
 { TEXT("terminal-online"), TEXT("saro"), -0.05, 3.4, 2.5, -0.1, -1, EState::IndicatorsOnline },
 { TEXT("terminal-dark"), TEXT("saro"), -0.05, 3.4, 2.5, -0.1, -1, EState::IndicatorsDark },
 // The real SARO outage feed drives both new fixture glass and native emitters.
 { TEXT("fixtures-online"), TEXT("saro"), -4.8, 17.8, -0.38, 0.12, -1, EState::ExteriorOnline },
 { TEXT("fixtures-cut"), TEXT("saro"), -4.8, 17.8, -0.38, 0.12, -1, EState::ExteriorCut },
 { TEXT("fixtures-restored"), TEXT("saro"), -4.8, 17.8, -0.38, 0.12, -1, EState::ExteriorRestored },
 // Original Blender asset review cameras; opt-in so historical review routes retain their views.
 { TEXT("array-front"), TEXT("saro"), 22, -68, 2.72, 0.38 },
 { TEXT("array-rear"), TEXT("saro"), -2, -20, -0.48, 0.42 },
 { TEXT("array-field"), TEXT("saro"), 38, 8, 0.14, 0.12 },
 { TEXT("radio-exterior"), TEXT("diner"), 8011.5, 2040, -1.20, 0.06 },
 { TEXT("radio-lobby"), TEXT("diner"), 8021.5, 2031.4, -1.57, -0.05 },
 { TEXT("radio-studio"), TEXT("diner"), 8026.6, 2040, 0.95, -0.15 },
 // Continuous Caliche street: ordinary eye height and actual walk floor; no shop-entry teleport.
 { TEXT("street-west-front"), TEXT("diner"), 7997, 2062, 1.55, -0.08 },
 { TEXT("street-east-front"), TEXT("diner"), 8000, 2052, -UE_DOUBLE_HALF_PI, -0.06 },
 { TEXT("street-north-route"), TEXT("diner"), 8007, 2080, 0.12, -0.10 },
 { TEXT("street-souvenir-window"), TEXT("diner"), 8018.6, 2062.3, -UE_DOUBLE_HALF_PI, -0.06 },
 { TEXT("street-radio-detail"), TEXT("diner"), 8015.4, 2038.7, -1.20, 0.07 },
 { TEXT("street-souvenir-detail"), TEXT("diner"), 8015.0, 2066.5, -1.20, 0.07 },
 { TEXT("street-feed-front"), TEXT("diner"), 7997, 2202, UE_DOUBLE_HALF_PI, 0.10 },
 { TEXT("street-church-front"), TEXT("diner"), 8010, 2095.5, -UE_DOUBLE_HALF_PI, 0.14 },
 // Sky and cloud review (SKY.md): the evening commute's start south of town, looking north up the
 // road toward Caliche as in the dusk concept; the same spot toward the western sunset and up.
 { TEXT("sky-commute"), TEXT("road"), 8001.8, 2335, 0, 0.04 },
 { TEXT("sky-west"), TEXT("road"), 8001.8, 2335, 1.25, 0.10 },
 { TEXT("sky-up"), TEXT("road"), 8001.8, 2335, 0.35, 0.62 },
 { TEXT("sky-saro"), TEXT("saro"), 7, 19, 0.08, 0.16 },
 // Moth close-ups (the lamp swarms of S47NightLife, pool within 45 m of the camera): the lens 0.9 m under the lamp, looking at it.
 // moth-yard: SARO service yard, the cobra head of the post at (11.25, -6.0) turned to -x (S47StreetLamps Yard: arm root 4.18 m up,
 // slipfitter 1.8 m out, emitter at +0.42 / -0.173) = (9.03, 4.457, -6.0); the camera 0.6 m south of it.
 { TEXT("moth-yard"), TEXT("saro"), 9.03, -5.4, 0, 0, -1, EState::World, -1, 9.03, -6.0, 4.457, 0.9 },
 // moth-gas: Caliche gas station, gasCanopyTubes at (7983.3441, 3.94, 2064.9075), the tubes' light at (6.406, 4.68, -9.907) in its model
 // = (7989.75, 4.68 above the prop's floor, 2054.99); the camera 0.95 m west of the tube line's centre.
 { TEXT("moth-gas"), TEXT("diner"), 7988.8, 2054.99, 0, 0, -1, EState::World, -1, 7989.75, 2054.99, 4.68, 0.9 },
 // D45-20261115: Bodycam light bleed (with -S47Picture=bodycam): night, the flashlight on, 8 m south of the service yard's
 // cobra head (9.03, 4.457 up, -6.0) looking north at it, the lamp in the upper third: halo and bokeh ghosts across the frame.
 { TEXT("bodycam-bleed"), TEXT("saro"), 9.6, -14.0, UE_DOUBLE_PI, 0.22, -1, EState::FlashlightOn }
};
static constexpr int32 BuiltInCount = int32(UE_ARRAY_COUNT(Cameras));
// The review's own cameras from the command line: -S47GraphicsCam= may be repeated and each value may be a comma separated list.
static bool ParseCustom(TArray<FCustomCamera>& Out)
{
 const TCHAR* Cmd = FCommandLine::Get();
 const TCHAR* Key = TEXT("-S47GraphicsCam=");
 TSet<FString> Areas; for (const FCamera& C : Cameras) Areas.Add(C.Area);
 while ((Cmd = FCString::Stristr(Cmd, Key)) != nullptr)
 {
  FString Value; FParse::Value(Cmd, TEXT("S47GraphicsCam="), Value, false);
  Cmd += FCString::Strlen(Key);
  TArray<FString> Entries; Value.ParseIntoArray(Entries, TEXT(","));
  for (const FString& E : Entries)
  {
   TArray<FString> P; E.ParseIntoArray(P, TEXT(":"), false);
   FCustomCamera C;
   bool bOk = P.Num() == 6 || P.Num() == 7;
   for (int32 I = 2; bOk && I < P.Num(); ++I) bOk = P[I].IsNumeric();
   if (bOk)
   {
    C.Name = P[0]; C.Area = P[1]; C.X = FCString::Atod(*P[2]); C.Z = FCString::Atod(*P[3]);
    C.Yaw = FMath::DegreesToRadians(FCString::Atod(*P[4])); C.Pitch = FMath::DegreesToRadians(FCString::Atod(*P[5]));
    if (P.Num() == 7) C.Eye = FCString::Atod(*P[6]);
    bOk = !C.Name.IsEmpty() && Areas.Contains(C.Area) && (P.Num() == 6 || C.Eye > 0) && FMath::Abs(C.Pitch) < UE_DOUBLE_HALF_PI;
    for (TCHAR Ch : C.Name) bOk &= FChar::IsAlnum(Ch) || Ch == TEXT('-') || Ch == TEXT('_');
    for (const FCamera& B : Cameras) bOk &= C.Name != B.Name;
    for (const FCustomCamera& O : Out) bOk &= C.Name != O.Name;
   }
   if (!bOk) { UE_LOG(LogTemp, Error, TEXT("S47: invalid/duplicate -S47GraphicsCam entry '%s' (name:area:x:z:yaw:pitch[:eye], degrees, known area)"), *E); return false; }
   Out.Add(C);
  }
 }
 return true;
}
void Tick(AS47Web* W, float Dt)
{
 // SKY-FX-20261115: -S47StrangeLightPreview, with this review or alone: lights low over the motel and a V overhead.
 if (S47StrangeLight::PreviewWanted()) if (US47Main* PM = US47Main::Get(W)) S47StrangeLight::PreviewTick(PM, Dt);
 FString Directory;
 if (!FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsReview="), Directory) || UGameplayStatics::IsGamePaused(W)) return;
 US47Main* M = US47Main::Get(W);
 if (!M || !M->World || !M->Player || !M->Story) return;
 struct FState {
  TWeakObjectPtr<AS47Web> World;
  double BeginAt = 0, CameraAt = 0, LastAt = 0, FirstSampleAt = 0, LastSampleAt = 0, InitialEye = 1.62;
  uint64 FirstFrame = 0, LastFrame = 0;
  int32 Step = -1, Slot = 0;
  bool Failed = false; double ExitAt = 0;
  bool Shot = false, Done = false, CabReady = false, StaticWorld = false;
  FString Clock, Timeline;
  double ReviewClock = 0, DayClock = 0;
  bool bFreeformClock = false;
  TArray<int32> Selection;
  TArray<FCustomCamera> Custom;
  TArray<float> MotelFeeds;
  float MotelScale = -1;
  TSharedPtr<SWidget> Title;
  TArray<float> Frames, Game, Draw, Gpu;
 };
 static FState S;
 const double Now = FPlatformTime::Seconds();
 if (S.World != W) {
  S = FState(); S.World = W; S.BeginAt = S.LastAt = Now; S.InitialEye = M->Player->Eye;
  S.Clock = TEXT("02:15"); FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsClock="), S.Clock);
  TArray<FString> ClockParts; S.Clock.ParseIntoArray(ClockParts, TEXT(":"));
  if (ClockParts.Num() != 2 || ClockParts[0].Len() != 2 || ClockParts[1].Len() != 2 ||
      !ClockParts[0].IsNumeric() || !ClockParts[1].IsNumeric() ||
      FCString::Atoi(*ClockParts[0]) < 0 || FCString::Atoi(*ClockParts[0]) >= 24 ||
      FCString::Atoi(*ClockParts[1]) < 0 || FCString::Atoi(*ClockParts[1]) >= 60) {
   UE_LOG(LogTemp, Error, TEXT("S47: graphics clock must be HH:MM")); S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return;
  }
  const double DayClock = FCString::Atoi(*ClockParts[0]) * 3600 + FCString::Atoi(*ClockParts[1]) * 60;
  S.DayClock = DayClock;
  S.Timeline = M->Story->bEveningTimeline ? TEXT("evening") : TEXT("legacy");
  FString RequestedTimeline = S.Timeline;
  FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsTimeline="), RequestedTimeline);
  if ((RequestedTimeline != TEXT("evening") && RequestedTimeline != TEXT("legacy")) || RequestedTimeline != S.Timeline) {
   UE_LOG(LogTemp, Error, TEXT("S47: graphics timeline %s does not match bootstrapped story %s"), *RequestedTimeline, *S.Timeline);
   S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return;
  }
  // The evening axis represents the preceding afternoon/evening as negative seconds. Only
  // this diagnostic setter converts the requested wall clock; runtime SetClock stays untouched.
  S.ReviewClock = S.Timeline == TEXT("evening") ? S47Timeline::Night(DayClock) : DayClock;
  S.StaticWorld = FParse::Param(FCommandLine::Get(), TEXT("S47GraphicsStatic"));
  UE_LOG(LogTemp, Display, TEXT("S47: graphics clock request=%s timeline=%s seconds=%.0f static=%d"),
   *S.Clock, *S.Timeline, S.ReviewClock, S.StaticWorld ? 1 : 0);
  IFileManager::Get().MakeDirectory(*Directory, true);
  FString Selected;
  if (!FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsViews="), Selected, false))
   FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsView="), Selected);
  if (!ParseCustom(S.Custom)) { S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return; }
  if (Selected.IsEmpty() && S.Custom.IsEmpty()) {
   for (int32 I = 0; I < WorldCameraCount; ++I) S.Selection.Add(I);
  } else if (!Selected.IsEmpty()) {
   TArray<FString> Names; Selected.ParseIntoArray(Names, TEXT(","));
   for (const FString& Name : Names) {
    int32 Found = INDEX_NONE;
    for (int32 I = 0; I < int32(UE_ARRAY_COUNT(Cameras)); ++I) if (Name == Cameras[I].Name) { Found = I; break; }
    if (Found == INDEX_NONE || S.Selection.Contains(Found)) {
     UE_LOG(LogTemp, Error, TEXT("S47: invalid/duplicate graphics camera %s"), *Name);
     S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return;
    }
    S.Selection.Add(Found);
   }
  }
  for (int32 I = 0; I < S.Custom.Num(); ++I) S.Selection.Add(BuiltInCount + I);
  const FString Header = TEXT("view,clock,samples,sample_seconds,first_frame,last_frame,frame_sum_ms,mean_ms,p95_ms,game_ms,draw_ms,gpu_ms\n");
  if (!FFileHelper::SaveStringToFile(Header, *(Directory / TEXT("frames.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) {
   UE_LOG(LogTemp, Error, TEXT("S47: could not write graphics frames.csv")); S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return;
  }
 }
 if (S.Done) {
  // Exit only because -S47GraphicsReview was given (the whole Tick is gated on it). Delay so the last screenshot is written.
  if (S.ExitAt > 0 && Now >= S.ExitAt) {
   S.ExitAt = 0;
   UE_LOG(LogTemp, Display, TEXT("S47: graphics review exit status=%d"), S.Failed ? 1 : 0);
   FPlatformMisc::RequestExitWithStatus(false, S.Failed ? 1 : 0);
  }
  return;
 }
 const double FrameMs = (Now - S.LastAt) * 1000;
 S.LastAt = Now;
 float Warmup = 8.f, Hold = 7.f;
 FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsWarmup="), Warmup);
 FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsHold="), Hold);
 Hold = FMath::Max(4.f, Hold);
 M->Story->SetPaused(true);
 const FString& Clock = S.Clock;
 M->Story->SetClock(S.ReviewClock);
 // Story pause freezes its timers; the cinematic guard additionally holds autonomous town/
 // cutout/anomaly events. Normal clock-driven windows, lamps and scheduled presence still draw.
 if (S.StaticWorld) M->Story->SetCinematic(true);
 // MESA-DINER-V2-20261119: a Freeform session keeps its own day (the Story clock above does not move it; d143's diner pictures all came
 // out at the session's 08:00): moved forward to the asked hour once (as S47NeonViews does), then held with the menu pause
 if (M->IsFreeform() && M->Freeform && M->Freeform->Active())
 {
  if (!S.bFreeformClock)
  {
   S.bFreeformClock = true;
   double Ahead = S.DayClock - FMath::Fmod(M->Freeform->Clock(), 86400.);
   if (Ahead < -30 * 60.) Ahead += 86400;
   if (Ahead > 0) M->Freeform->TestAdvance(Ahead);
   UE_LOG(LogTemp, Display, TEXT("S47: graphics clock: Freeform day moved %.0f s to %s, held"), FMath::Max(0.0, Ahead), *S.Clock);
   S.BeginAt = Now; // (the warm-up again from here: the lamps, the sky and the streaming of the new hour)
  }
  M->bPausedByMenu = true;
 }
 if (Now - S.BeginAt < Warmup) return;
 if (S.Slot >= S.Selection.Num()) {
  M->Player->Eye = S.InitialEye;
  // Static review keeps the narrative guard through the final smoke capture and process exit.
  // The review's static state must not retain Slate resources past renderer shutdown.
  // Normally the next camera releases the title; a title-last batch has no next camera.
  if (M->UI) { M->UI->Close(true); if (S.Title) M->UI->RemoveScreen(S.Title); }
  S.Title.Reset();
  S.Done = true; S.ExitAt = Now + 1.5;
  UE_LOG(LogTemp, Display, TEXT("S47: graphics review COMPLETE (%d views)"), S.Selection.Num());
  UE_LOG(LogTemp, Display, TEXT("S47: graphics review complete; captured=%d clock=%s"), S.Selection.Num(), *Clock);
  return;
 }
 const int32 Next = S.Selection[S.Slot];
 FCamera CustomV;
 if (Next >= BuiltInCount) {
  const FCustomCamera& C = S.Custom[Next - BuiltInCount];
  CustomV = FCamera{ *C.Name, *C.Area, C.X, C.Z, C.Yaw, C.Pitch }; CustomV.Eye = C.Eye;
 }
 const FCamera& V = Next >= BuiltInCount ? CustomV : Cameras[Next];
 const bool bMoth = V.Drop > 0;
 if (bMoth) Hold = FMath::Max(Hold, 10.f); // Niagara needs seconds to spawn the swarm after the area and camera are set
 auto StateOf = [](int32 Index) { return Index >= 0 && Index < BuiltInCount ? Cameras[Index].State : EState::World; };
 const bool TerminalFront = FString(V.Name) == TEXT("terminal-online") || FString(V.Name) == TEXT("terminal-dark");
 M->Player->Eye = TerminalFront ? 1.0 : V.Eye > 0 ? V.Eye : S.InitialEye;
 const bool InCab = FString(V.Name) == TEXT("cab") || FString(V.Name) == TEXT("cab-controls") || FString(V.Name) == TEXT("cab-mirrors") || FString(V.Name) == TEXT("cab-right") || FString(V.Name) == TEXT("cab-seat") || V.State == EState::HeadlightsOff || V.State == EState::HeadlightsOn;
 if (Next != S.Step) {
  if (S.Step >= 0 && ExteriorPowerState(StateOf(S.Step)) && !ExteriorPowerState(V.State)
      && M->SaroNight && M->SaroNight->Power) M->SaroNight->Power->Restore();
  auto SaroPowerState = [](EState State) { return State == EState::RackOnline || State == EState::RackDark || State == EState::IndicatorsOnline || State == EState::IndicatorsDark; };
  if (S.Step >= 0 && SaroPowerState(StateOf(S.Step)) && !SaroPowerState(V.State)) {
   M->Story->bPowered = true; M->Story->Rx.bPowered = true; M->Story->Rx.Stage = 3; M->Story->PowerOut(false);
   W->SetLightsScale(1.f, 1.f); W->SetTubes(true); W->SetLever(true); W->SetLeds(true);
   for (int32 I = 0; I < 4; ++I) W->SetCrtPowered(I, true);
  }
  S.Step = Next; S.CameraAt = Now; S.Shot = false; S.CabReady = false;
  S.Frames.Reset(); S.Game.Reset(); S.Draw.Reset(); S.Gpu.Reset();
  S.FirstFrame = S.LastFrame = 0;
  if (M->UI) { M->UI->Close(true); if (S.Title) M->UI->RemoveScreen(S.Title); S.Title.Reset(); }
  if (M->Night && M->Night->Flashlight) M->Night->Flashlight->bOn = false;
  // StopDriving is synchronous (unlike Park); consecutive cab-light states reuse the cab.
  if (M->World->bDriving && !InCab) M->World->StopDriving();
  M->World->Enter(V.Area);
  if (FString(V.Name) == TEXT("jeep-exterior")) M->World->PlaceTruck(TEXT("saro"));
  if (ExteriorPowerState(V.State) && M->SaroNight && M->SaroNight->Power) {
   if (V.State == EState::ExteriorCut) M->SaroNight->Power->Cut();
   else M->SaroNight->Power->Restore();
   UE_LOG(LogTemp, Display, TEXT("S47: fixture review power %s inner=%.3f sodium=%.3f"),
    V.Name, M->SaroNight->Power->Inner, M->SaroNight->Power->Sodium);
  }
  if (InCab) {
   if (!M->World->bDriving) { M->World->PlaceTruck(TEXT("saro")); M->World->Roam(TEXT("saro")); }
   M->World->HoldTruck(1);
   if (FS47Truck* Truck = M->World->CabTruck()) { Truck->SetLightLevel(1); Truck->SetHeadlights(V.State != EState::HeadlightsOff); }
  }
  if (V.State == EState::RackOnline || V.State == EState::RackDark || V.State == EState::IndicatorsOnline || V.State == EState::IndicatorsDark) {
   const bool Online = V.State == EState::RackOnline || V.State == EState::IndicatorsOnline;
   M->Story->bPowered = Online; M->Story->Rx.bPowered = Online; M->Story->Rx.Stage = Online ? 3 : 0; M->Story->PowerOut(!Online);
   // Story is paused during a tour, so drive its real lamp inputs here as well.
   // These uniform power changes preserve the recorded shader/PSO permutations.
   W->SetLightsScale(Online ? 1.f : 0.f, Online ? 1.f : 0.f);
   W->SetTubes(Online);
   W->SetLever(Online); W->SetLeds(Online);
   for (int32 I = 0; I < 4; ++I) W->SetCrtPowered(I, Online);
  }
  if (V.State == EState::ReceiverOnline || V.State == EState::ReceiverDark) {
   if (!M->Station) { UE_LOG(LogTemp, Error, TEXT("S47: graphics receiver hook unavailable")); S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return; }
   M->Station->SetReceiver(V.State == EState::ReceiverOnline);
  }
  if (V.State == EState::FlashlightOn && M->Night && M->Night->Flashlight) {
   M->Night->Flashlight->bHave = true; M->Night->Flashlight->bOn = true;
  }
  // FAB-FACTORY2-20261120: a -S47GraphicsCam view named torch-... is taken by the player's own flashlight.
  if (Next >= BuiltInCount && FString(V.Name).StartsWith(TEXT("torch-")) && M->Night && M->Night->Flashlight) {
   M->Night->Flashlight->bHave = true; M->Night->Flashlight->bOn = true;
  }
  if (M->UI && M->Flow) {
   if (V.State == EState::MenuTitle) { FS47TitleOpts O; S.Title = M->UI->Title(O); }
   if (V.State == EState::MenuPause) M->UI->Pause(M->Flow->Settings());
   if (V.State == EState::MenuSettings) M->Flow->OpenTestView(TEXT("settings:picture"));
   if (V.State == EState::MenuSave) M->Flow->OpenTestView(TEXT("save"));
   if (V.State == EState::MenuLoad) M->Flow->OpenTestView(TEXT("load"));
   if (V.State == EState::MenuNotebook) M->Flow->OpenTestView(TEXT("notebook:findings"));
  }
  if (V.Lab >= 0) {
   W->SetDoorOpen(TEXT("lab"), V.Lab == 0, true);
   W->Light(TEXT("lab.normal")).SetIntensity(V.Lab == 0 ? 1 : 0);
   W->Light(TEXT("lab.safelight")).SetIntensity(V.Lab != 0 ? 1 : 0);
   W->Light(TEXT("lab.enlarger")).SetIntensity(V.Lab == 2 ? 1 : 0);
  }
  UE_LOG(LogTemp, Display, TEXT("S47: graphics camera %s area=%s x=%.5f z=%.5f yaw=%.7f pitch=%.5f clock=%s"), V.Name, V.Area, V.X, V.Z, V.Yaw, V.Pitch, *Clock);
 }
 if (InCab) {
  // Roam schedules the real cab entry and Fade(false) on Story::After(0.4).
  // Let just that transition run before freezing the review clock again.
  if (!M->World->bDriving) { M->Story->SetPaused(false); return; }
  if (!S.CabReady) {
   S.CabReady = true; S.CameraAt = Now;
   UE_LOG(LogTemp, Display, TEXT("S47: graphics cab ready; transition complete, sample window restarted"));
  }
  M->Story->SetPaused(true);
  // StartTrip turns its lamps on after its transition; hold the requested state throughout.
  M->World->HoldTruck(1);
  if (FString(V.Name)==TEXT("cab-controls")) if(auto* Driver=M->World->CabDrive())Driver->SetLook(.12,-.52);
  // Left door mirror ~32 degrees left, inside mirror ~39 degrees right and above: both in one frame.
  if (FString(V.Name)==TEXT("cab-mirrors")) if(auto* Driver=M->World->CabDrive())Driver->SetLook(.05,.08);
  if (FString(V.Name)==TEXT("cab-right")) if(auto* Driver=M->World->CabDrive())Driver->SetLook(-.95,0);
  if (FString(V.Name)==TEXT("cab-seat")) if(auto* Driver=M->World->CabDrive())Driver->SetLook(-.95,-.85);
  if (FS47Truck* Truck = M->World->CabTruck()) {
   Truck->SetHeadlights(V.State != EState::HeadlightsOff);
   double CabSteer=0; if(FParse::Value(FCommandLine::Get(),TEXT("S47GraphicsCabSteer="),CabSteer))Truck->SetSteer(CabSteer);
  }
 }
 if (!InCab) {
  double X = V.X, Z = V.Z, Yaw = V.Yaw, Pitch = V.Pitch;
  if (V.State == EState::RackOnline || V.State == EState::RackDark) {
   const FVector Rack = M->Story->RackAt();
   // The receiver's button/front panels face west. Keep the lens on their front side.
   X = Rack.X - 0.95; Z = Rack.Z; Yaw = -UE_DOUBLE_HALF_PI; Pitch = -0.26;
  }
  // Auxiliary CB and terminal-front states use their authored diagnostic camera values.
  // Diagnostic teleports must start above the authored room floor, not the previous motel terrain.
  if (FString(V.Area) == TEXT("room6")) M->Player->FloorY = 0;
  if (FString(V.Area) == TEXT("road")) {
   const FVector Origin = S47Legs::ORIGINS(TEXT("road"));
   M->Player->FloorY = Origin.Y + S47RoadTerrain::SurfaceY(V.X - Origin.X, V.Z - Origin.Z);
  }
  // SURVEY-01: STATION 01 gives the walker no floor of its own (World.enter sets none): on its pad and in its hut the floor is found
  // by a short ray down from the last one, and the last one was the previous view's. After motel-rear (2 m lower) the eye stood
  // 1.9 m under the pad (fab-world-pairs, 19 Nov: station floor -2.039, the same as motel-rear's): the picture was two dark planes.
  if (FString(V.Area) == TEXT("station01")) M->Player->FloorY = S47Legs::StationGroundAt(X, Z) + .5;
  M->Player->Place(X, Z, Yaw); M->Player->Pitch = Pitch;
  if (bMoth) {
   // The lens Drop metres under the lamp's centre, looking straight at it.
   M->Player->Eye = V.LampH - V.Drop;
   const double Dx = V.LampX - X, Dz = V.LampZ - Z, Hor = FMath::Sqrt(Dx * Dx + Dz * Dz);
   M->Player->Yaw = FMath::Atan2(-Dx, -Dz); M->Player->Pitch = FMath::Atan2(V.Drop, FMath::Max(Hor, .01));
  }
 }
 const double Since = Now - S.CameraAt;
 const FString ShotPath = Directory / (FString(V.Name) + TEXT(".png"));
 if (S.Shot) {
  // A request alone is not a completed capture. Keep this camera until the file exists;
  // the Python proof validates its PNG chunks, resolution and matching CSV sample.
  if (IFileManager::Get().FileSize(*ShotPath) > 32 && Since >= Hold) {
   UE_LOG(LogTemp, Display, TEXT("S47: graphics captured %s"), V.Name);
   ++S.Slot;
  }
  return;
 }
 if (Since >= Hold * 0.5 && Since < Hold - 0.3) {
  if (S.Frames.IsEmpty()) { S.FirstFrame = GFrameCounter; S.FirstSampleAt = Now - FrameMs / 1000; }
  S.LastFrame = GFrameCounter; S.LastSampleAt = Now;
  // Raw wall time includes hitches; world DeltaTime may be clamped by the engine.
  S.Frames.Add(float(FrameMs)); S.Game.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
  S.Draw.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime)); S.Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
 }
 if (Since < Hold - 0.3 || S.Frames.IsEmpty()) return;
 {
  // -S47GraphicsViewExec=<cmd>[;<cmd>...]: console commands once per view right after its sample window (e.g. ProfileGPU).
  FString ViewExec;
  if (FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsViewExec="), ViewExec, false)) {
   TArray<FString> Cmds; ViewExec.ParseIntoArray(Cmds, TEXT(";"));
   for (const FString& Cmd : Cmds) { UE_LOG(LogTemp, Display, TEXT("S47: graphics view %s exec %s"), V.Name, *Cmd); GEngine->Exec(W->GetWorld(), *Cmd); }
  }
 }
 if (ExteriorPowerState(V.State)) {
  bool Pass = ReviewExteriorSources(W, V.Name, V.State != EState::ExteriorCut);
  const int32 Court = W->FloodSet(TEXT("court"));
  TArray<float> Feeds;
  for (int32 I = 2; Court >= 0 && I <= 7 && I < W->FloodSlots(Court); ++I) Feeds.Add(W->FloodPos(Court, I).A * W->FloodScaleOf(Court));
  if (S.MotelFeeds.IsEmpty()) { S.MotelFeeds = Feeds; S.MotelScale = W->FloodScaleOf(Court); }
  bool MotelUnchanged = Feeds.Num() == 6 && Feeds.Num() == S.MotelFeeds.Num();
  // Motel::Update legitimately flickers court slot4 on run-time T, even with
  // the story clock held. Keep the stable feeds unchanged and check that this
  // lamp remains inside its existing 4.6..5.0 width envelope during SARO's cut.
  for (int32 I = 0; I < Feeds.Num() && I < S.MotelFeeds.Num(); ++I)
   if (I != 2) MotelUnchanged &= FMath::IsNearlyEqual(Feeds[I], S.MotelFeeds[I], .00001f);
  const float R34 = W->FloodPos(Court, 4).A;
  const bool MotelFlicker = R34 >= 4.5999f && R34 <= 5.0001f && FMath::IsNearlyEqual(W->FloodScaleOf(Court), S.MotelScale, .00001f);
  MotelUnchanged &= MotelFlicker;
  Pass &= MotelUnchanged;
  UE_LOG(LogTemp, Display, TEXT("S47: fixture review native sources/lenses %s motelFeedsUnchanged=%d motelR34Width=%.5f motelFlickerInRange=%d %s"),
   V.Name, MotelUnchanged ? 1 : 0, R34, MotelFlicker ? 1 : 0, Pass ? TEXT("PASS") : TEXT("FAIL"));
  if (!Pass) { UE_LOG(LogTemp, Error, TEXT("S47: fixture source, cone or power readback failed")); S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return; }
 }
 const FVector ActualEye = S47Three::ToThree(M->Player->EyeUE());
 UE_LOG(LogTemp, Display, TEXT("S47: graphics actual pose %s area=%s floor=%.5f eyeThree=(%.5f,%.5f,%.5f)"),
  V.Name, V.Area, M->Player->FloorY, ActualEye.X, ActualEye.Y, ActualEye.Z);
 {
  // The camera the screenshot is taken with, not what was asked for.
  FVector CamAt = FVector::ZeroVector; FRotator CamRot = FRotator::ZeroRotator;
  if (const APlayerController* Pc = W->GetWorld() ? W->GetWorld()->GetFirstPlayerController() : nullptr)
   if (Pc->PlayerCameraManager) { CamAt = Pc->PlayerCameraManager->GetCameraLocation(); CamRot = Pc->PlayerCameraManager->GetCameraRotation(); }
  const FVector CamThree = S47Three::ToThree(CamAt);
  UE_LOG(LogTemp, Display, TEXT("S47: graphics view %s area=%s camThree=(%.3f,%.3f,%.3f) eyeAboveFloor=%.3f yawDeg=%.2f pitchDeg=%.2f camRotUE(pitch=%.2f yaw=%.2f)"),
   V.Name, V.Area, CamThree.X, CamThree.Y, CamThree.Z, M->Player->Eye, FMath::RadiansToDegrees(M->Player->Yaw), FMath::RadiansToDegrees(M->Player->Pitch), CamRot.Pitch, CamRot.Yaw);
 }
 if (FString(V.Name).StartsWith(TEXT("street-"))) {
  const bool bWalkable = M->Player->Walkable(V.X, V.Z);
  const double EyeHeight = ActualEye.Y - M->Player->FloorY;
  UE_LOG(LogTemp, Display, TEXT("S47: graphics street pose %s walkable=%d eyeHeight=%.5f clockSeconds=%.0f timeline=%s cinematic=%d"),
   V.Name, bWalkable ? 1 : 0, EyeHeight, M->Story->Clock(), *S.Timeline, M->Story->IsCinematic() ? 1 : 0);
  if (!bWalkable || FMath::Abs(EyeHeight - S.InitialEye) > .08 || FMath::Abs(M->Story->Clock() - S.ReviewClock) > .01) {
   UE_LOG(LogTemp, Error, TEXT("S47: graphics street camera is not at the requested player floor/clock")); S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return;
  }
 }
 if (FString(V.Area) == TEXT("room6") && FMath::Abs(M->Player->FloorY) > 0.3) {
  UE_LOG(LogTemp, Error, TEXT("S47: graphics room6 camera is outside authored floor height")); S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return;
 }
 S.Shot = true;
 auto Mean = [](const TArray<float>& A) { double N = 0; for (float X : A) N += X; return N / A.Num(); };
 TArray<float> Ordered = S.Frames; Ordered.Sort();
 const float P95 = Ordered[FMath::Clamp(FMath::CeilToInt(Ordered.Num() * .95) - 1, 0, Ordered.Num() - 1)];
 const double Average = Mean(S.Frames);
 const FString Row = FString::Printf(TEXT("%s,%s,%d,%.6f,%llu,%llu,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n"),
  V.Name, *Clock, S.Frames.Num(), S.LastSampleAt - S.FirstSampleAt,
  static_cast<unsigned long long>(S.FirstFrame), static_cast<unsigned long long>(S.LastFrame),
  Average * S.Frames.Num(), Average, P95, Mean(S.Game), Mean(S.Draw), Mean(S.Gpu));
 if (!FFileHelper::SaveStringToFile(Row, *(Directory / TEXT("frames.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append)) {
  UE_LOG(LogTemp, Error, TEXT("S47: could not append graphics sample")); S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return;
 }
 FString Readback;
 const auto Writer = TJsonWriterFactory<>::Create(&Readback);
 if (!FJsonSerializer::Serialize(W->GraphicsReadback().ToSharedRef(), Writer)
     || !FFileHelper::SaveStringToFile(Readback, *(Directory / (FString(V.Name) + TEXT(".json"))))) {
  UE_LOG(LogTemp, Error, TEXT("S47: could not save graphics readback %s"), V.Name); S.Done = true; S.Failed = true; S.ExitAt = Now + 1.5; return;
 }
 FScreenshotRequest::RequestScreenshot(ShotPath, true, false);
 UE_LOG(LogTemp, Display, TEXT("S47: graphics sample %s"), *Row.TrimEnd());
}
}

// Does touching a setting leave the game slower after it is put back? Same place, same walk,
// one process: measure, change one control, measure, restore, measure.
// -S47GraphicsTouchContinue presses Continue on the title and measures where the save stands.
void S47GraphicsTouch::Tick(AS47Web* W)
{
 FString Directory;
 if (!FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsTouch="), Directory)) return;
 US47Main* M = US47Main::Get(W);
 if (!M || !M->World || !M->Player || !M->Story || !M->Flow) return;
 const bool bContinue = FParse::Param(FCommandLine::Get(), TEXT("S47GraphicsTouchContinue"));
 static double TitleAt = 0; static bool bPressed = false;
 const double Now = FPlatformTime::Seconds();
 if (bContinue && M->Mode == US47Main::EMode::Title)
 {
  if (TitleAt == 0) TitleAt = Now;
  if (!bPressed && Now - TitleAt > 10) { bPressed = true; S47Keys::TestPresses(TEXT("Enter"), .5f); }
  return;
 }
 if (UGameplayStatics::IsGamePaused(W) || (bContinue && (M->Mode != US47Main::EMode::Play || M->Flow->bStarting || M->Flow->bRestoringNow))) return;
 struct FStep { const TCHAR* Name; int32 FS47GraphicsSettings::*Field; int32 Value, Alternate; };
 static const FStep Steps[] = {
  { TEXT("baseline"), nullptr, 0, 0 },
  { TEXT("shadows-low"), &FS47GraphicsSettings::Shadows, 1, 2 }, { TEXT("restore-after-shadows-low"), nullptr, 0, 0 },
  { TEXT("shadows-ultra"), &FS47GraphicsSettings::Shadows, 3, 2 }, { TEXT("restore-after-shadows-ultra"), nullptr, 0, 0 },
  { TEXT("indirect-change"), &FS47GraphicsSettings::IndirectLighting, 2, 1 }, { TEXT("restore-after-indirect"), nullptr, 0, 0 },
  { TEXT("detail-change"), &FS47GraphicsSettings::Detail, 0, 1 }, { TEXT("restore-after-detail"), nullptr, 0, 0 },
 };
 static constexpr double Warmup = 30, Settle = 15, Measure = 20;
 static TWeakObjectPtr<AS47Web> World; static FS47GraphicsSettings Base;
 static double BeginAt = 0, LastAt = 0, StepAt = 0; static int32 Step = -1; static bool bDone = false; static double X = 0, Z = 0;
 static TArray<float> Frames, Game, Draw, Gpu;
 if (bDone) return;
 if (World != W)
 {
  World = W; BeginAt = LastAt = Now; Step = -1;
  Base = FS47GraphicsSettings::ForPreset(TEXT("high"));
  FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsTouchScale="), Base.RenderScale);
  FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsTouchShadows="), Base.Shadows);
  FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsTouchIndirect="), Base.IndirectLighting);
  FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsTouchDetail="), Base.Detail);
  IFileManager::Get().MakeDirectory(*Directory, true);
  FFileHelper::SaveStringToFile(FString(TEXT("step,phase,samples,mean_ms,p95_ms,p99_ms,max_ms,over50,over100,game_ms,draw_ms,gpu_ms\n")), *(Directory / TEXT("touch.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  X = 2.8; Z = 16.0; FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsTouchX="), X); FParse::Value(FCommandLine::Get(), TEXT("S47GraphicsTouchZ="), Z);
 }
 const float FrameMs = float((Now - LastAt) * 1000); LastAt = Now;
 if (!bContinue) { M->Story->SetPaused(true); M->Story->SetCinematic(true); }
 // Let the first room finish before moving anywhere, as a player's start does.
 if (Now - BeginAt < Warmup) return;
 static bool bEntered = false; static double EnteredAt = 0;
 if (!bEntered) { bEntered = true; EnteredAt = Now; if (!bContinue) M->World->Enter(TEXT("saro")); W->ApplyGraphicsSettings(Base); }
 // A walking pace back and forth, so new shadow pages are asked for as they are in play.
 const double Walk = 3 * FMath::Sin((Now - BeginAt) * .25);
 M->Player->Place(X + Walk, Z + Walk * .5, .6 * FMath::Sin((Now - BeginAt) * .5)); M->Player->Pitch = -.05;
 if (Now - EnteredAt < Warmup) return;
 // -S47GraphicsTouchReplay: Tom's own changes from the 6 November log, at their original spacing.
 if (FParse::Param(FCommandLine::Get(), TEXT("S47GraphicsTouchReplay")))
 {
  struct FChange { double At; int32 Shadows, Indirect; };
  static const FChange Changes[] = { {30, 1, 2}, {31.4, 0, 2}, {32.2, 3, 2}, {33.9, 2, 2}, {34.9, 1, 2}, {36.1, 2, 2}, {62.8, 1, 2}, {79.4, 2, 2}, {80.6, 3, 2},
   {114.0, 3, 1}, {119.2, 3, 2}, {124.5, 3, 1}, {128.2, 3, 2} };
  static constexpr double End = 190;
  static double ReplayAt = 0, SecondAt = 0; static int32 Next = 0, Count = 0; static float Worst = 0;
  if (ReplayAt == 0)
  {
   ReplayAt = SecondAt = Now;
   FFileHelper::SaveStringToFile(FString(TEXT("second,shadows,indirect,fps,worst_ms,game_ms,draw_ms,gpu_ms\n")), *(Directory / TEXT("replay.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  }
  const double Elapsed = Now - ReplayAt;
  ++Count; Worst = FMath::Max(Worst, FrameMs);
  if (Now - SecondAt >= 1)
  {
   const FS47GraphicsSettings& G = W->GetGraphicsSettings();
   const FString Row = FString::Printf(TEXT("%.1f,%d,%d,%.1f,%.1f,%.2f,%.2f,%.2f\n"), Elapsed, G.Shadows, G.IndirectLighting, Count / (Now - SecondAt), Worst, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
   FFileHelper::SaveStringToFile(Row, *(Directory / TEXT("replay.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
   SecondAt = Now; Count = 0; Worst = 0;
  }
  if (Next < int32(UE_ARRAY_COUNT(Changes)) && Elapsed >= Changes[Next].At)
  {
   FS47GraphicsSettings G = Base; G.Shadows = Changes[Next].Shadows; G.IndirectLighting = Changes[Next].Indirect;
   W->ApplyGraphicsSettings(G); ++Next;
  }
  if (Elapsed >= End) { bDone = true; UE_LOG(LogTemp, Display, TEXT("S47: graphics touch complete")); FPlatformMisc::RequestExit(false, TEXT("S47GraphicsTouch")); }
  return;
 }
 auto Flush = [&](const TCHAR* Phase)
 {
  if (Frames.IsEmpty()) return;
  TArray<float> Ordered = Frames; Ordered.Sort();
  auto Pct = [&](double K) { return Ordered[FMath::Clamp(FMath::CeilToInt(Ordered.Num() * K) - 1, 0, Ordered.Num() - 1)]; };
  auto Mean = [](const TArray<float>& A) { double N = 0; for (float V : A) N += V; return N / FMath::Max(1, A.Num()); };
  int32 Over50 = 0, Over100 = 0; for (float V : Frames) { Over50 += V > 50; Over100 += V > 100; }
  const FString Row = FString::Printf(TEXT("%s,%s,%d,%.2f,%.2f,%.2f,%.2f,%d,%d,%.2f,%.2f,%.2f\n"), Steps[Step].Name, Phase, Frames.Num(), Mean(Frames), Pct(.95), Pct(.99), Ordered.Last(), Over50, Over100, Mean(Game), Mean(Draw), Mean(Gpu));
  FFileHelper::SaveStringToFile(Row, *(Directory / TEXT("touch.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
  UE_LOG(LogTemp, Display, TEXT("S47: graphics touch %s"), *Row.TrimEnd());
  Frames.Reset(); Game.Reset(); Draw.Reset(); Gpu.Reset();
 };
 const bool bStarted = Step >= 0;
 const double Since = bStarted ? Now - StepAt : Settle + Measure;
 if (!bStarted || Since >= Settle + Measure)
 {
  if (bStarted) Flush(TEXT("steady"));
  if (++Step >= int32(UE_ARRAY_COUNT(Steps))) { bDone = true; UE_LOG(LogTemp, Display, TEXT("S47: graphics touch complete")); FPlatformMisc::RequestExit(false, TEXT("S47GraphicsTouch")); return; }
  FS47GraphicsSettings G = Base; if (Steps[Step].Field) G.*Steps[Step].Field = G.*Steps[Step].Field == Steps[Step].Value ? Steps[Step].Alternate : Steps[Step].Value;
  W->ApplyGraphicsSettings(G);
  StepAt = Now;
  return;
 }
 static int32 FlushedStep = -1;
 if (Since >= Settle && FlushedStep != Step) { Flush(TEXT("settle")); FlushedStep = Step; }
 Frames.Add(FrameMs); Game.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
 Draw.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime)); Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
}

void S47SlowFrames::Tick(AS47Web* W)
{
 static constexpr double SlowFps = 10, RepeatAfter = 30;
 static constexpr int32 SlowSeconds = 3;
 static double SecondAt = 0, LastAt = 0, LoggedAt = -RepeatAfter; static int32 Count = 0, Slow = 0; static float Worst = 0;
 static uint64 LastFrame = 0;
 const double Now = FPlatformTime::Seconds();
 if (SecondAt == 0) SecondAt = LastAt = Now;
 // STALL-ROUTES-20261125 (s47.pause.ResumeCap): AS47Web, whose tick this is, does not tick while the game is paused. The first tick
 // after a pause saw the whole pause as one frame of one second, and two pauses in a row (Tom 24 Nov: 4 s, then 4 minutes) made
 // the "slow frames ... seconds=3" line at the 2 s stall after the second. A pause it sat out starts a new second (0: as before).
 const uint64 FramesBetween = GFrameCounter - LastFrame;
 LastFrame = GFrameCounter;
 if (S47PlaylogFix::PausedGap(FramesBetween, Now - LastAt, S47PlaylogFix::ResumeCap())) { SecondAt = LastAt = Now; Count = 0; Worst = 0; Slow = 0; return; }
 Worst = FMath::Max(Worst, float((Now - LastAt) * 1000)); LastAt = Now; ++Count;
 if (Now - SecondAt < 1) return;
 const double Fps = Count / (Now - SecondAt);
 const float WorstMs = Worst;
 SecondAt = Now; Count = 0; Worst = 0;
 US47Main* M = US47Main::Get(W);
 // Loading and starting a game are allowed to be slow.
 const bool bPlaying = M && M->Flow && M->Mode == US47Main::EMode::Play && !M->Flow->bStarting && !M->Flow->bRestoringNow;
 Slow = bPlaying && Fps < SlowFps ? Slow + 1 : 0;
 if (Slow < SlowSeconds || Now - LoggedAt < RepeatAfter) return;
 LoggedAt = Now;
 const FS47GraphicsSettings& G = W->GetGraphicsSettings();
 FTextureMemoryStats Memory; if (GDynamicRHI) RHIGetTextureMemoryStats(Memory);
 const FPlatformMemoryStats Ram = FPlatformMemory::GetStats();
 UE_LOG(LogTemp, Warning, TEXT("S47: slow frames fps=%.1f worst=%.0fms game=%.1f draw=%.1f gpu=%.1f seconds=%d foreground=%d paused=%d scale=%d shadows=%d indirect=%d reflections=%d detail=%d clouds=%d gpuStreaming=%lldMiB gpuTotal=%lldMiB ramFree=%lluMiB"),
  Fps, WorstMs, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), Slow,
  FPlatformApplicationMisc::IsThisApplicationForeground() ? 1 : 0, UGameplayStatics::IsGamePaused(W) ? 1 : 0, G.RenderScale, G.Shadows, G.IndirectLighting, G.Reflections, G.Detail, G.Clouds,
  static_cast<long long>(Memory.StreamingMemorySize / (1024 * 1024)), static_cast<long long>(Memory.DedicatedVideoMemory / (1024 * 1024)), static_cast<unsigned long long>(Ram.AvailablePhysical / (1024 * 1024)));
}
