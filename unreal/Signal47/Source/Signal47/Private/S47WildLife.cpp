#include "S47WildLife.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47EarlyJN.h"
#include "S47EventPlaces.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Grade.h"
#include "S47Haulroad.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightLife.h"
#include "S47Omen.h"
#include "S47OpenLand.h"
#include "S47Pump.h"
#include "S47RedHill.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47Seen.h"
#include "S47Siege.h"
#include "S47Soundscape.h"
#include "S47Stress.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLife.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WildLife, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47WildLifeLocal
{
 TAutoConsoleVariable<int32> CVarLife(TEXT("s47.world.Life"), 1,
  TEXT("WORLD-LIFE-20261114 (Tom 14 Nov): 1 the land's small animals by the hour (jackrabbits on the highway's shoulder and birds on the power line at dusk, bats at the lit lamps in the early night, ")
  TEXT("coyotes' eyes out where they are heard at night; never near a place an active scenario holds tonight) and Caliche's cars standing in new places from day to day with their people (S47TownCars). ")
  TEXT("0 as before: none of the animals, and the town's cars where Config/Props/town.json has them."));

 const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const BallPath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
 const TCHAR* const LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 const FName PColor(TEXT("Color")), PRough(TEXT("Roughness")), PNative(TEXT("NativeLighting")), PEmissive(TEXT("Emissive")), PEmPower(TEXT("EmissivePower"));

 // ---- the rules' numbers ----
 constexpr double HareRate = 3.1, HareLift = .34, HareSpeed = 9.;     // the animals_flee event's bound (S47Happenings)
 constexpr double HareShoulderIn = 6.6, HareShoulderOut = 8.8;      // road-local |x|: just past the gravel shoulder (S47RoadShape HWY_W 6)
 constexpr double HareBoltS = 3.2, HareGoneM = 140;
 constexpr double LineX = 15, WireTop = 9.75, WireSag = .85;        // AS47Web::BuildHighwayPower
 const double WireAcross[4] = { -1.95, -.95, .95, 1.95 };
 constexpr double BirdFlyS = 4.5, BirdGoneM = 220;
 constexpr double HeldM = 220, BatHeldM = 150, TownM = 120;
 constexpr double BatLampM = 32, BatGoneM = 42;
 constexpr double EyesWindowS = 30;

 // ---- the parts: (forward, side, up) metres from the animal's feet, (length, width, height), pitch (degrees, nose up) ----
 struct FPart { double F, S, U, L, W, H, P; };
 constexpr int32 HarePieces = 7, HareMax = 3;
 // 0 body, 1 haunch, 2 head, 3 4 the ears, 5 the scut, 6 the forelegs. Sitting up, ears up; and bounding, ears laid back (RabbitParts).
 const FPart HareSit[HarePieces] = {
  { .02, 0, .21, .36, .17, .22, 30 }, { -.08, 0, .14, .24, .22, .22, 0 }, { .17, 0, .36, .15, .10, .11, 5 },
  { .14, -.03, .52, .05, .025, .22, -12 }, { .14, .03, .52, .05, .025, .22, -12 }, { -.21, 0, .14, .07, .07, .07, 0 }, { .13, 0, .07, .06, .05, .12, 0 } };
 const FPart HareRun[HarePieces] = {
  { .02, 0, .20, .44, .19, .20, -6 }, { -.13, 0, .18, .25, .23, .22, 0 }, { .25, 0, .29, .16, .11, .12, -8 },
  { .18, -.03, .38, .20, .025, .05, -30 }, { .18, .03, .38, .20, .025, .05, -30 }, { -.27, 0, .25, .08, .08, .08, 0 }, { .17, 0, .10, .12, .06, .06, 0 } };
 constexpr int32 BirdMax = 12;
 constexpr int32 BatMax = 3;
 constexpr int32 PairMax = 3;

 enum class EMode : uint8 { None, Out, Away, Gone };

 struct FHare
 {
  FVector At = FVector::ZeroVector;           // three-space, the feet
  double Yaw = 0, Phase = 0, NibIn = 1, Nib = 0, ZigIn = .6, Ground = 0, GroundIn = 0;
  TWeakObjectPtr<UStaticMeshComponent> P[HarePieces];
 };
 struct FHares
 {
  EMode Mode = EMode::None;
  int32 N = 0, Groups = 0, Bolts = 0;
  double Wait = 12, Age = 0, AheadIn = 0;
  bool bAhead = false;
  FVector Out = FVector::ZeroVector, Along = FVector::ZeroVector; // UE directions: off the road on their side, along it away from the player
  FHare H[HareMax];
 };
 struct FBird
 {
  FVector Perch = FVector::ZeroVector, Dir = FVector::ZeroVector; // three-space perch; UE flight direction
  double Yaw = 0, HeadYaw = 0, HeadIn = 1, Phase = 0, Speed = 7, Lift = 3, Delay = 0;
  TWeakObjectPtr<UStaticMeshComponent> Body, Head, Tail, WingL, WingR;
 };
 struct FBirds
 {
  EMode Mode = EMode::None;
  int32 N = 0, Rows = 0, Flushes = 0;
  double Wait = 15, Age = 0;
  FVector Mid = FVector::ZeroVector; // three-space
  FBird B[BirdMax];
 };
 struct FBat
 {
  double Angle = 0, Speed = 3, Radius = 2.4, Phase = 0, DartIn = 2, Dart = 0;
  TWeakObjectPtr<UStaticMeshComponent> Body, WingL, WingR;
 };
 struct FBats
 {
  bool bOn = false, bBig = true;
  FVector Lamp = FVector::ZeroVector; // three-space, the bowl
  double T = 0, In = 0, Look = 0;
  int32 Shown = 0;
  FBat B[BatMax];
 };
 struct FPair
 {
  FVector At = FVector::ZeroVector; // three-space, between the eyes
  double Blink = 1, Off = 0, Lit = 0, Leave = 4;
  bool bGone = false;
  TWeakObjectPtr<UStaticMeshComponent> L, R;
  TWeakObjectPtr<UMaterialInstanceDynamic> Glow;
 };
 struct FEyes
 {
  bool bArmed = false, bThought = false;
  int32 N = 0, LastHeard = 0, Glimpses = 0, ThoughtNight = -1;
  double Left = 0, Seen = 0;
  FPair P[PairMax];
 };
 struct FHeld
 {
  int32 Seed = INT32_MIN, Night = -1;
  double Next = 0;
  TArray<FVector2D> At;
  TArray<double> R;
 };
 struct FState
 {
  TWeakObjectPtr<AS47Web> Web;
  TWeakObjectPtr<USceneComponent> Root;
  bool bBuilt = false, bShown = false;
  int32 Serial = 0;
  FString LastArea;
  double Real = 0, DevHold = 0, FeetSpeed = 0;
  FVector LastFeet = FVector::ZeroVector;
  FHares Hares;
  FBirds Birds;
  FBats Bats;
  FEyes Eyes;
  FHeld Held;
 };
 FState S;

 // ---- small things ----
 double Flat(const FVector& A, const FVector& B) { return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z)); }
 double HourOf(US47Main* M) { return M && M->Freeform ? FMath::Fmod(M->Freeform->Clock(), 86400.) / 3600. : 12.; }
 bool Outdoors(US47Main* M) { return M && M->Space == TEXT("yard") && !(M->World && M->World->bDriving); }
 bool Driving(US47Main* M) { return M && M->World && M->World->bDriving; }
 bool Quiet(US47Main* M)
 {
  if (!M) return true;
  if (M->Soundscape && M->Soundscape->Hushed()) return true;
  if (M->Life && M->Life->Hooks.LifeQuiet && M->Life->Hooks.LifeQuiet()) return true;
  return false;
 }
 FVector EyeOf(US47Main* M) { return M && M->Player ? S47Three::ToThree(M->Player->EyeUE()) : FVector::ZeroVector; }
 // the area shown (the world's own name of it: read, not copied)
 const FString& AreaOf(US47Main* M) { static const FString Road(TEXT("road")); return M && M->World ? M->World->Area : Road; }
 bool RoadOf(US47Main* M, const FVector& At, FVector2D& Out)
 {
  double Rx = 0, Rz = 0;
  if (!M || !S47OpenLand::RoadOf(AreaOf(M), At.X, At.Z, Rx, Rz)) return false;
  Out = FVector2D(Rx, Rz);
  return true;
 }
 FVector FromRoad(US47Main* M, double Rx, double Rz) { return S47OpenLand::FromRoad(AreaOf(M), Rx, Rz); }
 double GroundAt(US47Main* M, const FVector& At)
 {
  if (M && M->Player && M->Player->Floor)
  {
   const double Fl = M->Player->Floor(At.X, At.Z);
   if (FMath::IsFinite(Fl)) return Fl;
  }
  if (M && M->Web && M->Web->GetWorld())
  {
   FHitResult Hit;
   FCollisionQueryParams Query(SCENE_QUERY_STAT(S47WildLifeGround), false);
   const FVector Above = S47Three::ToUE(FVector(At.X, At.Y + 30, At.Z)), Below = S47Three::ToUE(FVector(At.X, At.Y - 60, At.Z));
   if (M->Web->GetWorld()->LineTraceSingleByChannel(Hit, Above, Below, ECC_Visibility, Query)) return S47Three::ToThree(Hit.ImpactPoint).Y;
  }
  return At.Y;
 }
 bool InTown(US47Main* M, const FVector2D& Road)
 {
  const FS47EventPlaces* P = M && M->Freeform ? M->Freeform->EventPlaces.Get() : nullptr;
  return P && (P->NearestTo(Road, TownM, ES47PlaceTrait::Town) || P->NearestTo(Road, 30, ES47PlaceTrait::Indoors));
 }
 // A road-local direction (x across, z along) as a flat Unreal direction where the player is.
 FVector RoadDirUE(US47Main* M, const FVector2D& At, const FVector2D& Way)
 {
  const FVector A = FromRoad(M, At.X, At.Y), B = FromRoad(M, At.X + Way.X, At.Y + Way.Y);
  return S47Three::DirToUE(FVector(B.X - A.X, 0, B.Z - A.Z)).GetSafeNormal2D();
 }
 double YawDegUE(const FVector& DirUE) { return FMath::RadiansToDegrees(FMath::Atan2(DirUE.Y, DirUE.X)); }

 void Show(UStaticMeshComponent* C, bool bOn)
 {
  if (!C) return;
  if (C->IsVisible() != bOn) C->SetVisibility(bOn);
  C->SetHiddenInGame(!bOn);
 }
 // F10 puts them out at any hour: for a short while the hours do not send them away.
 bool Hours(bool bRule) { return bRule || S.DevHold > 0; }
 void PutPart(UStaticMeshComponent* C, const FVector& FeetUE, double YawDeg, const FPart& P, double Up, double PitchAdd, double RollDeg = 0)
 {
  if (!C) return;
  const double Y = FMath::DegreesToRadians(YawDeg);
  const FVector Fw(FMath::Cos(Y), FMath::Sin(Y), 0), Rt(-FMath::Sin(Y), FMath::Cos(Y), 0);
  const FVector At = FeetUE + (Fw * P.F + Rt * P.S) * 100. + FVector(0, 0, (P.U + Up) * 100.);
  C->SetWorldLocationAndRotation(At, FRotator(P.P + PitchAdd, YawDeg, RollDeg));
  C->SetWorldScale3D(FVector(P.L, P.W, P.H));
 }
 // Whether a light is on a point now: the headlights (within 15 degrees, 130 m) from the cab, the lamp (20 degrees, 70 m) on foot.
 // As FS47Animals::ShineOf has it for the coyote's eyes, toward the viewer.
 double LightOn(US47Main* M, const FS47Cam& Cam, const FVector& At)
 {
  if (!M || !M->Player) return 0;
  const FVector To = At - Cam.Pos;
  const double D = To.Size();
  if (D < .5) return 0;
  const double Aligned = FVector::DotProduct(Cam.Forward, To / D);
  if (Driving(M)) return FMath::SmoothStep(FMath::Cos(FMath::DegreesToRadians(15.0)), FMath::Cos(FMath::DegreesToRadians(4.0)), Aligned) * FMath::Clamp(1.0 - D / 130.0, 0.0, 1.0);
  const FS47Flashlight* Lamp = M->Night && M->Night->Flashlight ? M->Night->Flashlight.Get() : nullptr;
  if (!Lamp || Lamp->Intensity() <= 1) return 0;
  return FMath::SmoothStep(FMath::Cos(FMath::DegreesToRadians(20.0)), FMath::Cos(FMath::DegreesToRadians(5.0)), Aligned) * FMath::Clamp(1.0 - D / 70.0, 0.0, 1.0)
   * FMath::Clamp(Lamp->Intensity() / 64.0, 0.2, 1.0);
 }

 // ---- built once a world ----
 UMaterialInstanceDynamic* Tint(UMaterialInterface* Lit, AS47Web* W, uint32 Hex, float Rough)
 {
  UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Lit, W);
  Mat->SetVectorParameterValue(PColor, S47Three::Hex(Hex)); Mat->SetScalarParameterValue(PRough, Rough); Mat->SetScalarParameterValue(PNative, 1);
  return Mat;
 }
 bool Build(US47Main* M)
 {
  if (!M || !IsValid(M->Web)) return false;
  if (S.bBuilt && S.Web.Get() == M->Web) return S.Root.IsValid();
  AS47Web* W = M->Web.Get();
  // a new world: what the old one had is gone with it
  const int32 Serial = S.Serial;
  S = FState();
  S.Serial = Serial; S.bBuilt = true; S.Web = W;
  UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubePath);
  UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, BallPath);
  UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, LitPath);
  if (!Cube || !Ball || !Lit) { UE_LOG(LogS47WildLife, Warning, TEXT("S47: wild life: no engine shapes or lit material; none of it this run")); return false; }
  USceneComponent* Holder = NewObject<USceneComponent>(W, TEXT("S47WildLife"));
  Holder->SetupAttachment(W->GetRootComponent()); Holder->SetMobility(EComponentMobility::Movable); Holder->RegisterComponent();
  S.Root = Holder;
  // the jackrabbits' coat, belly and ears (RabbitParts); a dark small bird; a bat; the eyes dark until a light finds them
  UMaterialInstanceDynamic* Coat = Tint(Lit, W, 0x6e604c, .9f), *Pale = Tint(Lit, W, 0xcfc6b4, .9f), *Ear = Tint(Lit, W, 0x5a4c3c, .9f);
  UMaterialInstanceDynamic* Feather = Tint(Lit, W, 0x1e1b19, .85f), *Leather = Tint(Lit, W, 0x16120f, .9f);
  const auto Make = [W, Holder](UStaticMesh* Mesh, UMaterialInterface* Mat, bool bShadow)
  {
   UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47WildLife_%d"), S.Serial++));
   Part->SetupAttachment(Holder); Part->SetMobility(EComponentMobility::Movable); Part->SetStaticMesh(Mesh); Part->SetMaterial(0, Mat);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); Part->SetCastShadow(bShadow);
   Part->SetVisibility(false); Part->SetHiddenInGame(true); Part->RegisterComponent();
   return Part;
  };
  for (FHare& H : S.Hares.H)
   for (int32 I = 0; I < HarePieces; ++I)
    H.P[I] = Make(I == 3 || I == 4 ? Cube : Ball, I == 5 ? Pale : I == 3 || I == 4 ? Ear : Coat, I < 3);
  for (FBird& B : S.Birds.B)
  {
   B.Body = Make(Cube, Feather, false); B.Head = Make(Ball, Feather, false); B.Tail = Make(Cube, Feather, false);
   B.WingL = Make(Cube, Feather, false); B.WingR = Make(Cube, Feather, false);
  }
  for (FBat& B : S.Bats.B) { B.Body = Make(Ball, Leather, false); B.WingL = Make(Cube, Leather, false); B.WingR = Make(Cube, Leather, false); }
  for (FPair& P : S.Eyes.P)
  {
   UMaterialInstanceDynamic* Glow = Tint(Lit, W, 0x0a0a08, .3f);
   Glow->SetVectorParameterValue(PEmissive, FLinearColor::Black); Glow->SetScalarParameterValue(PEmPower, 0.f);
   P.Glow = Glow; P.L = Make(Ball, Glow, false); P.R = Make(Ball, Glow, false);
  }
  UE_LOG(LogS47WildLife, Display, TEXT("S47: wild life built (%d parts): rabbits, birds on the wire, bats, coyotes' eyes"), S.Serial);
  return true;
 }

 // ---------------------------------------------------------------- the held places
 void HeldRefresh(US47Main* M)
 {
  FHeld& H = S.Held;
  if (!M || !M->Freeform) { H.At.Reset(); H.R.Reset(); return; }
  FS47FreeformSession& F = *M->Freeform;
  const int32 Seed = F.Seed(), Night = FS47FreeformSession::NightOf(F.Clock());
  if (H.Seed == Seed && H.Night == Night && S.Real < H.Next) return;
  H.Seed = Seed; H.Night = Night; H.Next = S.Real + 10;
  H.At.Reset(); H.R.Reset();
  const FS47EventPlaces* Places = F.EventPlaces.Get();
  if (!Places) return;
  // the missions' own places tonight (the player's pace: asked again every ten seconds), and J to N on their open and early nights
  const TArray<FString> Mission = Places->MissionHeld(Night);
  struct FJn { ES47Jn Which; int32 First, Last; };
  const FJn Jn[] = { { ES47Jn::Grade, FS47Grade::FirstNight, FS47Grade::LastNight }, { ES47Jn::Pump, FS47Pump::FirstNight, FS47Pump::LastNight },
   { ES47Jn::Siege, FS47Siege::FirstNight, FS47Siege::LastNight }, { ES47Jn::RedHill, FS47RedHill::FirstNight, FS47RedHill::LastNight },
   { ES47Jn::Haulroad, FS47Haulroad::FirstNight, FS47Haulroad::LastNight } };
  TArray<FString, TInlineAllocator<5>> JnAt;
  for (const FJn& J : Jn)
   if ((Night >= J.First && Night <= J.Last) || (S47EarlyJN::Early() && S47EarlyJN::EarlyNight(J.Which, Seed, Night))) JnAt.Add(S47EarlyJN::PlaceOf(J.Which, Seed));
  for (const FS47EventPlace& P : Places->All())
  {
   // A to I and the Alderete chain: S47EarlyJN's own rule (the place itself, or within its 350 m of the scenario's)
   bool bHeld = S47EarlyJN::Clash(Seed, Night, P.Id) != nullptr || Mission.Contains(P.Id);
   for (const FString& At : JnAt) if (!bHeld && S47EarlyJN::Near(P.Id, At)) bHeld = true;
   if (bHeld) { H.At.Add(FVector2D(P.X, P.Z)); H.R.Add(P.Radius); }
  }
 }

 // ---------------------------------------------------------------- the jackrabbits
 void HaresHide()
 {
  for (FHare& H : S.Hares.H) for (const TWeakObjectPtr<UStaticMeshComponent>& P : H.P) Show(P.Get(), false);
 }
 void HaresPose(double Dt)
 {
  FHares& Hs = S.Hares;
  const bool bRun = Hs.Mode == EMode::Away;
  for (int32 K = 0; K < HareMax; ++K)
  {
   FHare& H = Hs.H[K];
   const bool bOn = K < Hs.N && (Hs.Mode == EMode::Out || (bRun && Hs.Age < HareBoltS));
   for (const TWeakObjectPtr<UStaticMeshComponent>& P : H.P) Show(P.Get(), bOn);
   if (!bOn) continue;
   const FVector Feet = S47Three::ToUE(H.At);
   double Up = 0, Tilt = 0;
   if (bRun) { Up = S47WildLife::HareHop(Hs.Age, K); Tilt = FMath::RadiansToDegrees(S47WildLife::HareTilt(Hs.Age, K)); }
   else
   {
    // nibbling now and then: the head down to the grass, the ears with it
    H.NibIn -= Dt;
    if (H.NibIn <= 0) { H.Nib = H.Nib > 0 ? 0 : 1; H.NibIn = H.Nib > 0 ? FMath::FRandRange(.6f, 1.6f) : FMath::FRandRange(1.5f, 4.f); }
   }
   for (int32 I = 0; I < HarePieces; ++I)
   {
    FPart P = bRun ? HareRun[I] : HareSit[I];
    if (!bRun && H.Nib > 0 && (I == 2 || I == 3 || I == 4)) { P.U -= .09; P.F += .03; P.P -= 25; }
    PutPart(H.P[I].Get(), Feet, H.Yaw, P, Up, I < 3 ? Tilt : 0.);
   }
  }
 }
 bool HaresPlace(US47Main* M, bool bForce, FString* Why)
 {
  FHares& Hs = S.Hares;
  const FVector Eye = EyeOf(M);
  FVector2D Me;
  if (!RoadOf(M, Eye, Me)) { if (Why) *Why = TEXT("not on the land's map here"); return false; }
  if (FMath::Abs(Me.X) > 45) { if (Why) *Why = TEXT("too far from the highway (they sit just off its shoulder)"); return false; }
  // which way along the road the player is going (or looking), and how far ahead: in the truck further, in its lights
  const FS47Cam Cam = FS47Cam::Of(M->Player);
  FVector2D Ahead;
  if (!RoadOf(M, Eye + FVector(Cam.Forward.X, 0, Cam.Forward.Z).GetSafeNormal() * 10., Ahead)) return false;
  const FVector2D Way = Ahead - Me;
  const double Along = FMath::Abs(Way.Y) < 1e-3 ? 1. : FMath::Sign(Way.Y);
  const bool bCab = Driving(M);
  const double Dist = bCab ? FMath::FRandRange(55.f, 90.f) : FMath::FRandRange(22.f, 38.f);
  const double Side = bCab ? (FMath::RandBool() ? 1. : -1.) : (FMath::Abs(Way.X) > .5 ? FMath::Sign(Way.X) : (FMath::RandBool() ? 1. : -1.));
  const FVector2D Spot(Side * FMath::FRandRange(float(HareShoulderIn), float(HareShoulderOut)), Me.Y + Along * Dist);
  if (InTown(M, Spot)) { if (Why) *Why = TEXT("in town (none on Main Street)"); return false; }
  if (S47WildLife::HeldNear(M, Spot, HeldM)) { if (Why) *Why = TEXT("near a place a scenario holds tonight"); return false; }
  (void)bForce;
  Hs.N = 1 + FMath::RandRange(0, 2);
  Hs.Out = RoadDirUE(M, Spot, FVector2D(Side, 0));
  Hs.Along = RoadDirUE(M, Spot, FVector2D(0, Along));
  for (int32 K = 0; K < Hs.N; ++K)
  {
   FHare& H = Hs.H[K];
   const FVector2D Mine = Spot + FVector2D(FMath::FRandRange(-.6f, .6f) + (K ? Side * .4 * K : 0.), K * FMath::FRandRange(1.2f, 3.f) * (FMath::RandBool() ? 1. : -1.));
   FVector At = FromRoad(M, Mine.X, Mine.Y);
   At.Y = Eye.Y;
   At.Y = GroundAt(M, At);
   H.At = At; H.Ground = At.Y; H.GroundIn = .2;
   // sat facing the road or along it, each its own way a little
   H.Yaw = YawDegUE(FMath::RandBool() ? -Hs.Out : Hs.Along) + FMath::FRandRange(-50.f, 50.f);
   H.Nib = 0; H.NibIn = FMath::FRandRange(.5f, 3.f); H.ZigIn = FMath::FRandRange(.4f, .8f);
  }
  Hs.Mode = EMode::Out; Hs.Age = 0; ++Hs.Groups;
  HaresPose(0);
  return true;
 }
 void HaresBolt(US47Main* M, const FVector& From)
 {
  FHares& Hs = S.Hares;
  Hs.Mode = EMode::Away; Hs.Age = 0; ++Hs.Bolts;
  // off the shoulder and away from what put them up; now and then one runs on ahead in the lights first
  const FVector Away = S47Three::DirToUE(FVector(Hs.H[0].At.X - From.X, 0, Hs.H[0].At.Z - From.Z)).GetSafeNormal2D();
  const FVector AlongAway = FVector::DotProduct(Hs.Along, Away) >= 0 ? Hs.Along : -Hs.Along;
  Hs.bAhead = Driving(M) && FMath::FRand() < .4f; Hs.AheadIn = FMath::FRandRange(.9f, 1.5f);
  for (int32 K = 0; K < Hs.N; ++K)
  {
   const double A = FMath::DegreesToRadians(FMath::FRandRange(20.f, 55.f));
   const FVector Dir = (Hs.bAhead && K == 0) ? AlongAway : (Hs.Out * FMath::Cos(A) + AlongAway * FMath::Sin(A)).GetSafeNormal2D();
   Hs.H[K].Yaw = YawDegUE(Dir);
  }
  if (Outdoors(M) && Flat(EyeOf(M), Hs.H[0].At) < 7 && M->Stress) M->Stress->Startle(.15);
 }
 void HaresStep(US47Main* M, double Dt, double Hour)
 {
  FHares& Hs = S.Hares;
  const bool bAbout = Outdoors(M) || Driving(M);
  switch (Hs.Mode)
  {
  case EMode::None:
   if (!bAbout || !Hours(S47WildLife::HareHour(Hour)) || Quiet(M)) return;
   if ((Hs.Wait -= Dt) > 0) return;
   Hs.Wait = FMath::FRandRange(8.f, 20.f); // (tried again soon when this place had none)
   if (HaresPlace(M, false, nullptr)) Hs.Wait = FMath::FRandRange(35.f, 90.f);
   return;
  case EMode::Out:
  {
   Hs.Age += Dt;
   const FVector Eye = EyeOf(M);
   double Near = 1e9;
   for (int32 K = 0; K < Hs.N; ++K) Near = FMath::Min(Near, Flat(Eye, Hs.H[K].At));
   if (Near > HareGoneM || !bAbout || !Hours(S47WildLife::HareHour(Hour))) { Hs.Mode = EMode::None; HaresHide(); return; }
   // what animals feel before the lamp does (FS47Omen), as the quail do
   FVector From = FVector::ZeroVector;
   const double Felt = M->Omen ? M->Omen->SenseAt(Hs.H[0].At, 2.0, &From, nullptr, ES47OmenChannel::Animals) : 0;
   if (Felt >= .06) { HaresBolt(M, From); return; }
   if (Near < S47WildLife::HareFlushM(M->Player ? M->Player->Sneak() : 0, S.FeetSpeed > 3.2, Driving(M))) { HaresBolt(M, Eye); return; }
   HaresPose(Dt);
   return;
  }
  case EMode::Away:
  {
   const double Prev = Hs.Age;
   Hs.Age += Dt;
   const FVector Eye = EyeOf(M);
   for (int32 K = 0; K < Hs.N; ++K)
   {
    FHare& H = Hs.H[K];
    // the one ahead in the lights cuts off the road after a second or so
    if (Hs.bAhead && K == 0 && Prev < Hs.AheadIn && Hs.Age >= Hs.AheadIn) H.Yaw = YawDegUE(Hs.Out) + FMath::FRandRange(-25.f, 25.f);
    // a jink every half second or so
    if ((H.ZigIn -= Dt) <= 0) { H.ZigIn = FMath::FRandRange(.45f, .8f); H.Yaw += FMath::FRandRange(-28.f, 28.f); }
    const double Y = FMath::DegreesToRadians(H.Yaw);
    const FVector Move = S47Three::ToThree(FVector(FMath::Cos(Y), FMath::Sin(Y), 0) * 100.) * (HareSpeed * Dt);
    H.At += FVector(Move.X, 0, Move.Z);
    if ((H.GroundIn -= Dt) <= 0) { H.GroundIn = .2; H.Ground = GroundAt(M, FVector(H.At.X, H.Ground, H.At.Z)); }
    H.At.Y = H.Ground;
    // each lands with a soft thump, heard near (as the animals_flee event's)
    if (M->Audio && S47WildLife::HareLanded(Prev, Hs.Age, K) && Flat(Eye, H.At) < 28)
    {
     FS47Sound O; O.At = H.At; O.Gain = .16f; O.Lp = 750; O.Rate = FMath::FRandRange(.9f, 1.2f); O.Dest = TEXT("outdoor");
     M->Audio->Sfx(TEXT("thudSoft"), O);
    }
   }
   HaresPose(Dt);
   if (Hs.Age > HareBoltS) { Hs.Mode = EMode::None; HaresHide(); }
   return;
  }
  default: Hs.Mode = EMode::None; return;
  }
 }

 // ---------------------------------------------------------------- the birds on the wire
 void BirdsHide()
 {
  for (FBird& B : S.Birds.B) { Show(B.Body.Get(), false); Show(B.Head.Get(), false); Show(B.Tail.Get(), false); Show(B.WingL.Get(), false); Show(B.WingR.Get(), false); }
 }
 void BirdsPose(double Dt)
 {
  FBirds& Bs = S.Birds;
  for (int32 K = 0; K < BirdMax; ++K)
  {
   FBird& B = Bs.B[K];
   const double T = Bs.Mode == EMode::Away ? Bs.Age - B.Delay : -1;
   const bool bSit = K < Bs.N && (Bs.Mode == EMode::Out || (Bs.Mode == EMode::Away && T < 0));
   const bool bFly = K < Bs.N && Bs.Mode == EMode::Away && T >= 0 && T < BirdFlyS;
   Show(B.Body.Get(), bSit || bFly); Show(B.Head.Get(), bSit || bFly); Show(B.Tail.Get(), bSit || bFly);
   Show(B.WingL.Get(), bFly); Show(B.WingR.Get(), bFly);
   if (!bSit && !bFly) continue;
   if (bSit)
   {
    // a turn of the head now and then
    if ((B.HeadIn -= Dt) <= 0) { B.HeadIn = FMath::FRandRange(.5f, 2.5f); B.HeadYaw = FMath::FRandRange(-60.f, 60.f); }
    const FVector Feet = S47Three::ToUE(B.Perch) + FVector(0, 0, 1.1); // (on the wire's top, the wire 2.2 cm across)
    PutPart(B.Body.Get(), Feet, B.Yaw, { 0, 0, .045, .13, .065, .065, 12 }, 0, 0);
    PutPart(B.Tail.Get(), Feet, B.Yaw, { -.085, 0, .03, .07, .035, .008, 25 }, 0, 0);
    PutPart(B.Head.Get(), Feet, B.Yaw + B.HeadYaw, { .065, 0, .085, .05, .045, .045, 0 }, 0, 0);
    continue;
   }
   // up and away: a climb, then on, flapping hard, then held out in a glide
   const double Climb = B.Lift * FMath::Sin(FMath::Min(1.0, T / .8) * UE_DOUBLE_PI * .5);
   const FVector AtUE = S47Three::ToUE(B.Perch) + B.Dir * (B.Speed * T * 100.) + FVector(0, 0, Climb * 100.);
   PutPart(B.Body.Get(), AtUE, B.Yaw, { 0, 0, 0, .13, .06, .055, 0 }, 0, 0);
   PutPart(B.Head.Get(), AtUE, B.Yaw, { .07, 0, .01, .05, .045, .045, 0 }, 0, 0);
   PutPart(B.Tail.Get(), AtUE, B.Yaw, { -.085, 0, 0, .06, .04, .006, 0 }, 0, 0);
   const double Flap = T < 2.5 ? 55.0 * FMath::Sin(B.Phase + T * 70.0) : 10.0 * FMath::Sin(B.Phase + T * 8.0);
   const double R = FMath::DegreesToRadians(Flap);
   for (int32 Hand = -1; Hand <= 1; Hand += 2)
    PutPart((Hand < 0 ? B.WingL : B.WingR).Get(), AtUE, B.Yaw, { 0, Hand * .065 * FMath::Cos(R), .065 * FMath::Sin(R), .07, .12, .008, 0 }, 0, 0, -Hand * Flap);
  }
 }
 bool BirdsPlace(US47Main* M, FString* Why)
 {
  FBirds& Bs = S.Birds;
  const FString& Area = AreaOf(M);
  // the line stands in the road's own frame (the highway's areas): not on SARO's or the station's ground
  if (Area == TEXT("saro") || Area == TEXT("station01") || Area == TEXT("motel")) { if (Why) *Why = TEXT("not on the highway's ground (SARO's and the station's own areas have none)"); return false; }
  const FVector Eye = EyeOf(M);
  FVector2D Me;
  if (!RoadOf(M, Eye, Me)) { if (Why) *Why = TEXT("not on the land's map here"); return false; }
  if (FMath::Abs(Me.X - LineX) > 70) { if (Why) *Why = TEXT("too far from the power line (x 15, east of the highway)"); return false; }
  const FS47Cam Cam = FS47Cam::Of(M->Player);
  FVector2D Ahead;
  if (!RoadOf(M, Eye + FVector(Cam.Forward.X, 0, Cam.Forward.Z).GetSafeNormal() * 10., Ahead)) return false;
  const double Along = FMath::Abs(Ahead.Y - Me.Y) < 1e-3 ? 1. : FMath::Sign(Ahead.Y - Me.Y);
  const double Want = Me.Y + Along * (Driving(M) ? 75. : 30.);
  const TArray<double>& Z = S47WildLife::PoleZ();
  int32 Best = INDEX_NONE; double Gap = 1e9;
  for (int32 K = 0; K + 1 < Z.Num(); ++K) { const double D = FMath::Abs((Z[K] + Z[K + 1]) * .5 - Want); if (D < Gap) { Gap = D; Best = K; } }
  if (Best == INDEX_NONE || Gap > 60) { if (Why) *Why = TEXT("no span of the line near here"); return false; }
  const FVector2D MidRoad(LineX, (Z[Best] + Z[Best + 1]) * .5);
  if (S47WildLife::HeldNear(M, MidRoad, HeldM)) { if (Why) *Why = TEXT("near a place a scenario holds tonight"); return false; }
  const double Across = WireAcross[FMath::RandRange(0, 3)];
  const double Len = FMath::Max(1., Z[Best + 1] - Z[Best]);
  Bs.N = 5 + FMath::RandRange(0, BirdMax - 5);
  double T = FMath::FRandRange(.25f, .55f);
  // all one way across the line (into the evening's air), give or take
  const FVector Facing = RoadDirUE(M, MidRoad, FVector2D(FMath::RandBool() ? 1. : -1., 0));
  const double Yaw0 = YawDegUE(Facing);
  for (int32 K = 0; K < Bs.N; ++K)
  {
   FBird& B = Bs.B[K];
   T = FMath::Min(.95, T + FMath::FRandRange(.22f, .6f) / Len);
   const FVector R = S47WildLife::WireAt(Best, Across, T);
   const FVector W3 = FromRoad(M, R.X, R.Z);
   B.Perch = FVector(W3.X, R.Y, W3.Z);
   B.Yaw = Yaw0 + FMath::FRandRange(-14.f, 14.f); B.HeadYaw = 0; B.HeadIn = FMath::FRandRange(.2f, 2.f);
  }
  Bs.Mid = Bs.B[Bs.N / 2].Perch;
  Bs.Mode = EMode::Out; Bs.Age = 0; ++Bs.Rows;
  BirdsPose(0);
  return true;
 }
 void BirdsFlush(US47Main* M, const FVector& From)
 {
  FBirds& Bs = S.Birds;
  Bs.Mode = EMode::Away; Bs.Age = 0; ++Bs.Flushes;
  const FVector Away = S47Three::DirToUE(FVector(Bs.Mid.X - From.X, 0, Bs.Mid.Z - From.Z)).GetSafeNormal2D();
  for (int32 K = 0; K < Bs.N; ++K)
  {
   FBird& B = Bs.B[K];
   const double A = FMath::DegreesToRadians(FMath::FRandRange(-40.f, 40.f));
   B.Dir = FVector(Away.X * FMath::Cos(A) - Away.Y * FMath::Sin(A), Away.X * FMath::Sin(A) + Away.Y * FMath::Cos(A), 0).GetSafeNormal2D();
   if (B.Dir.IsNearlyZero()) B.Dir = FVector(1, 0, 0);
   B.Yaw = YawDegUE(B.Dir); B.Speed = FMath::FRandRange(6.f, 9.f); B.Lift = FMath::FRandRange(2.f, 4.5f);
   B.Delay = FMath::FRandRange(0.f, .35f); B.Phase = FMath::FRandRange(0.f, 6.28f);
  }
  if (M->Audio && M->Audio->Night) M->Audio->Night->Whirr(EyeOf(M), Bs.Mid, .45);
 }
 void BirdsStep(US47Main* M, double Dt, double Hour)
 {
  FBirds& Bs = S.Birds;
  const bool bAbout = Outdoors(M) || Driving(M);
  switch (Bs.Mode)
  {
  case EMode::None:
   if (!bAbout || !Hours(S47WildLife::BirdHour(Hour)) || Quiet(M)) return;
   if ((Bs.Wait -= Dt) > 0) return;
   Bs.Wait = FMath::FRandRange(10.f, 25.f);
   if (BirdsPlace(M, nullptr)) Bs.Wait = FMath::FRandRange(50.f, 120.f);
   return;
  case EMode::Out:
  {
   Bs.Age += Dt;
   const FVector Eye = EyeOf(M);
   const double Near = Flat(Eye, Bs.Mid);
   if (Near > BirdGoneM || !bAbout || !Hours(S47WildLife::BirdHour(Hour))) { Bs.Mode = EMode::None; BirdsHide(); return; }
   FVector From = FVector::ZeroVector;
   const double Felt = M->Omen ? M->Omen->SenseAt(Bs.Mid, 2.2, &From, nullptr, ES47OmenChannel::Animals) : 0;
   double GustFrom = 0;
   const double Gust = M->Omen ? M->Omen->Ordinary(ES47Ordinary::Gust, &GustFrom) : 0;
   if (Felt >= .06) { BirdsFlush(M, From); return; }
   if (Gust > .6 && Near < 60) { BirdsFlush(M, Bs.Mid + FVector(FMath::Sin(GustFrom), 0, -FMath::Cos(GustFrom)) * 30.); return; }
   if (Near < S47WildLife::BirdFlushM(M->Player ? M->Player->Sneak() : 0, Driving(M))) { BirdsFlush(M, Eye); return; }
   BirdsPose(Dt);
   return;
  }
  case EMode::Away:
   Bs.Age += Dt;
   BirdsPose(Dt);
   if (Bs.Age > BirdFlyS + .5) { Bs.Mode = EMode::None; BirdsHide(); }
   return;
  default: Bs.Mode = EMode::None; return;
  }
 }

 // ---------------------------------------------------------------- the bats at the lamp
 void BatsHide()
 {
  for (FBat& B : S.Bats.B) { Show(B.Body.Get(), false); Show(B.WingL.Get(), false); Show(B.WingR.Get(), false); }
  S.Bats.bOn = false; S.Bats.Shown = 0;
 }
 void BatsStep(US47Main* M, double Dt, double Hour)
 {
  FBats& Bt = S.Bats;
  FS47NightLife* Life = M->Life && M->Life->Life.IsValid() ? M->Life->Life.Get() : nullptr;
  const double Active = S.DevHold > 0 ? 1. : Life ? Life->Activity().Bat : 0;
  const bool bNight = Hours(Hour >= 19.3 || Hour < 5.3);
  const FVector Eye = EyeOf(M);
  // which lamp: the nearest lit one the player is out under, looked for twice a second
  if ((Bt.Look -= Dt) <= 0)
  {
   Bt.Look = .5;
   FVector Lamp; bool bBig = false;
   const bool bCan = Life && Outdoors(M) && bNight && Active > .05 && !Quiet(M) && Life->NearestLit(Eye, BatLampM, Lamp, bBig);
   FVector2D Road;
   const bool bFree = bCan && (!RoadOf(M, Lamp, Road) || !S47WildLife::HeldNear(M, Road, BatHeldM));
   if (!bFree) { if (Bt.bOn) BatsHide(); return; }
   if (!Bt.bOn || FVector::Dist(Lamp, Bt.Lamp) > .5)
   {
    Bt.bOn = true; Bt.bBig = bBig; Bt.Lamp = Lamp; Bt.In = 0; Bt.Shown = 2 + FMath::RandRange(0, BatMax - 2);
    for (FBat& B : Bt.B)
    {
     B.Angle = FMath::FRandRange(0.f, 6.28f); B.Speed = FMath::FRandRange(2.4f, 3.6f) * (FMath::RandBool() ? 1. : -1.);
     B.Radius = bBig ? FMath::FRandRange(1.8f, 3.2f) : FMath::FRandRange(1.f, 1.8f); B.Phase = FMath::FRandRange(0.f, 6.28f);
     B.DartIn = FMath::FRandRange(.8f, 2.5f); B.Dart = 0;
    }
   }
  }
  if (!Bt.bOn) return;
  if (FVector::Dist(Eye, Bt.Lamp) > BatGoneM) { BatsHide(); return; }
  Bt.T += Dt; Bt.In = FMath::Min(1.0, Bt.In + Dt / 2.5);
  for (int32 K = 0; K < BatMax; ++K)
  {
   FBat& B = Bt.B[K];
   const bool bOn = K < Bt.Shown;
   Show(B.Body.Get(), bOn); Show(B.WingL.Get(), bOn); Show(B.WingR.Get(), bOn);
   if (!bOn) continue;
   // loops through the light, and now and then a dart out of it into the dark and back (they come in from the dark at first)
   if ((B.DartIn -= Dt) <= 0) { B.DartIn = FMath::FRandRange(1.6f, 3.2f); B.Dart = 1; }
   B.Dart = FMath::Max(0.0, B.Dart - Dt * 1.8);
   const double Swoop = FMath::Sin(B.Dart * UE_DOUBLE_PI);
   B.Angle += B.Speed * Dt * (1 + .6 * Swoop);
   const double R = (B.Radius + .5 * FMath::Sin(Bt.T * 1.3 + B.Phase) + 3.5 * Swoop) * (1 + 2.5 * (1 - Bt.In));
   // under a street lamp's bowl, eight metres up; round a porch light, close over the door
   const double Y = Bt.Lamp.Y - (Bt.bBig ? 1.3 : .2) + (Bt.bBig ? .6 : .3) * FMath::Sin(Bt.T * 2.1 + B.Phase) - (Bt.bBig ? .8 : .2) * Swoop;
   const FVector At(Bt.Lamp.X + FMath::Cos(B.Angle) * R, Y, Bt.Lamp.Z + FMath::Sin(B.Angle) * R);
   // facing the way it flies round
   const FVector Tangent = S47Three::DirToUE(FVector(-FMath::Sin(B.Angle), 0, FMath::Cos(B.Angle)) * FMath::Sign(B.Speed));
   const double Yaw = YawDegUE(Tangent);
   const FVector AtUE = S47Three::ToUE(At);
   PutPart(B.Body.Get(), AtUE, Yaw, { 0, 0, 0, .06, .035, .03, 0 }, 0, 0);
   const double Flap = 55.0 * FMath::Sin(B.Phase + Bt.T * 80.0);
   const double Rad = FMath::DegreesToRadians(Flap);
   for (int32 Hand = -1; Hand <= 1; Hand += 2)
    PutPart((Hand < 0 ? B.WingL : B.WingR).Get(), AtUE, Yaw, { -.005, Hand * .06 * FMath::Cos(Rad), .06 * FMath::Sin(Rad), .07, .11, .005, 0 }, 0, 0, -Hand * Flap);
  }
 }

 // ---------------------------------------------------------------- the coyotes' eyes
 void EyesHide()
 {
  for (FPair& P : S.Eyes.P) { Show(P.L.Get(), false); Show(P.R.Get(), false); }
 }
 bool EyesArm(US47Main* M, const FVector& Toward, FString* Why)
 {
  FEyes& E = S.Eyes;
  const FVector Eye = EyeOf(M);
  const bool bCab = Driving(M);
  FVector Way(Toward.X - Eye.X, 0, Toward.Z - Eye.Z);
  if (Way.SizeSquared() < 1) { if (Why) *Why = TEXT("nowhere to look"); return false; }
  Way = Way.GetSafeNormal();
  // from the cab: out ahead in the lights on the side they were heard (the headlights find them, not the dark beside the road)
  if (bCab)
  {
   const FS47Cam Cam = FS47Cam::Of(M->Player);
   const FVector Fw = FVector(Cam.Forward.X, 0, Cam.Forward.Z).GetSafeNormal();
   const double Side = FVector::CrossProduct(Fw, Way).Y >= 0 ? 1. : -1.;
   const double A = FMath::DegreesToRadians(FMath::FRandRange(4.f, 11.f)) * Side;
   Way = FVector(Fw.X * FMath::Cos(A) - Fw.Z * FMath::Sin(A), 0, Fw.X * FMath::Sin(A) + Fw.Z * FMath::Cos(A));
  }
  const double Heard = Flat(Eye, Toward);
  const double Dist = FMath::Min(bCab ? FMath::FRandRange(70.f, 105.f) : FMath::FRandRange(40.f, 60.f), FMath::Max(25., Heard - 20.));
  const FVector Middle = Eye + Way * Dist;
  FVector2D Road;
  if (RoadOf(M, Middle, Road))
  {
   if (InTown(M, Road)) { if (Why) *Why = TEXT("in town"); return false; }
   if (S47WildLife::HeldNear(M, Road, HeldM)) { if (Why) *Why = TEXT("out toward a place a scenario holds tonight"); return false; }
  }
  E.N = 2 + FMath::RandRange(0, PairMax - 2);
  const FVector Across(-Way.Z, 0, Way.X);
  for (int32 K = 0; K < PairMax; ++K)
  {
   FPair& P = E.P[K];
   FVector At = Middle + Across * (K == 0 ? 0. : (K % 2 ? 1. : -1.) * FMath::FRandRange(1.5f, 4.f)) + Way * FMath::FRandRange(-3.f, 3.f);
   At.Y = Eye.Y; At.Y = GroundAt(M, At) + .45;
   P.At = At; P.Blink = FMath::FRandRange(.8f, 2.2f); P.Off = 0; P.Lit = 0; P.Leave = FMath::FRandRange(2.5f, 5.5f); P.bGone = K >= E.N;
  }
  E.bArmed = true; E.Left = EyesWindowS; E.Seen = 0;
  return true;
 }
 void EyesStep(US47Main* M, double Dt, double Hour)
 {
  FEyes& E = S.Eyes;
  static const FString Coyote(TEXT("coyote"));
  const int32 Heard = M->Audio && M->Audio->Night ? M->Audio->Night->FarHeard(Coyote) : 0;
  if (Heard < E.LastHeard) E.LastHeard = Heard; // (a new night's counts)
  if (Heard > E.LastHeard)
  {
   E.LastHeard = Heard;
   const bool bAbout = Outdoors(M) || Driving(M);
   if (bAbout && Hours(S47WildLife::CoyoteHour(Hour)) && !Quiet(M) && M->Audio && M->Audio->Night && !M->Audio->Night->CoyotesLastAt.IsZero()) EyesArm(M, M->Audio->Night->CoyotesLastAt, nullptr);
  }
  if (!E.bArmed) return;
  E.Left -= Dt;
  const FS47Cam Cam = FS47Cam::Of(M->Player);
  const FVector Eye = Cam.Pos;
  bool bAny = false;
  for (int32 K = 0; K < PairMax; ++K)
  {
   FPair& P = E.P[K];
   double Shine = 0;
   if (!P.bGone)
   {
    if (Flat(Eye, P.At) < 28) P.bGone = true; // too near: it has gone
    else Shine = LightOn(M, Cam, P.At);
   }
   if (Shine > .02)
   {
    P.Lit += Dt;
    if (P.Lit > P.Leave) { P.bGone = true; Shine = 0; } // turned away
    if ((P.Blink -= Dt) <= 0) { P.Blink = FMath::FRandRange(.8f, 2.2f); P.Off = FMath::FRandRange(.1f, .2f); }
   }
   P.Off = FMath::Max(0.0, P.Off - Dt);
   const bool bOn = Shine > .02 && P.Off <= 0 && !P.bGone;
   bAny |= bOn;
   Show(P.L.Get(), bOn); Show(P.R.Get(), bOn);
   if (UMaterialInstanceDynamic* G = P.Glow.Get())
   {
    G->SetVectorParameterValue(PEmissive, bOn ? FLinearColor(.75f, .95f, .4f) * float(90.0 * Shine) : FLinearColor::Black);
    G->SetScalarParameterValue(PEmPower, bOn ? 1.f : 0.f);
   }
   if (!bOn) continue;
   // a pair a hand's width apart, low to the ground, looking back at the light
   const FVector To = S47Three::DirToUE(FVector(Eye.X - P.At.X, 0, Eye.Z - P.At.Z)).GetSafeNormal2D();
   const FVector Side(-To.Y, To.X, 0);
   const FVector Mid = S47Three::ToUE(P.At);
   if (UStaticMeshComponent* L = P.L.Get()) { L->SetWorldLocation(Mid + Side * 3.2); L->SetWorldScale3D(FVector(.07)); }
   if (UStaticMeshComponent* R = P.R.Get()) { R->SetWorldLocation(Mid - Side * 3.2); R->SetWorldScale3D(FVector(.07)); }
  }
  if (bAny) E.Seen += Dt;
  if (bAny && E.Seen > .3 && E.Seen - Dt <= .3)
  {
   ++E.Glimpses;
   const int32 Night = M->Freeform ? FS47FreeformSession::NightOf(M->Freeform->Clock()) : 0;
   if (E.ThoughtNight != Night && M->UI) { E.ThoughtNight = Night; M->UI->Thought(TEXT("Eyes out there, low down. Coyotes."), 3.5f); }
  }
  if (E.Left <= 0 || (!Outdoors(M) && !Driving(M))) { E.bArmed = false; EyesHide(); }
 }
}
namespace SWL = S47WildLifeLocal;

// ---------------------------------------------------------------- the pure rules

bool S47WildLife::LifeOn() { return SWL::CVarLife.GetValueOnGameThread() != 0; }

const TArray<double>& S47WildLife::PoleZ()
{
 static const TArray<double> Z = []
 {
  // AS47Web::BuildHighwayPower, as it stands them: every 65 m from -1900 to 3400 a little uneven, the SARO source and the three junctions
  // where they are, sorted, and the line begun at the SARO source.
  TArray<double> Zs;
  const double SaroSourceZ = -280 + (S47RoadShape::Hash(-280, 1) - .5) * 4;
  for (int32 K = -1900; K <= 3400; K += 65) Zs.Add(double(K) + (S47RoadShape::Hash(double(K), 1) - .5) * 4);
  for (const double Fix : { SaroSourceZ, 190.0, 380.0, 622.0 })
  {
   int32 Closest = 0;
   for (int32 K = 1; K < Zs.Num(); ++K) if (FMath::Abs(Zs[K] - Fix) < FMath::Abs(Zs[Closest] - Fix)) Closest = K;
   Zs[Closest] = Fix;
  }
  Zs.Sort();
  int32 Source = 0;
  for (int32 K = 1; K < Zs.Num(); ++K) if (FMath::Abs(Zs[K] + 281.4) < FMath::Abs(Zs[Source] + 281.4)) Source = K;
  Zs.RemoveAt(0, Source);
  return Zs;
 }();
 return Z;
}

FVector S47WildLife::WireAt(int32 K, double Across, double T)
{
 const TArray<double>& Z = PoleZ();
 if (!Z.IsValidIndex(K) || !Z.IsValidIndex(K + 1)) return FVector::ZeroVector;
 const auto Top = [&Z](int32 I) { return FVector(SWL::LineX, (I == 0 ? -.6 : S47RoadTerrain::SurfaceY(SWL::LineX, Z[I])) + SWL::WireTop, Z[I]); };
 const double U = FMath::Clamp(T, 0.0, 1.0);
 FVector P = FMath::Lerp(Top(K), Top(K + 1), U);
 P.X += Across;
 P.Y -= 4 * SWL::WireSag * U * (1 - U);
 return P;
}

double S47WildLife::HareHop(double Age, int32 H) { const double F = FMath::Frac(FMath::Max(0., Age) * SWL::HareRate + H * .37); return SWL::HareLift * FMath::Sin(UE_DOUBLE_PI * F); }
double S47WildLife::HareTilt(double Age, int32 H) { const double F = FMath::Frac(FMath::Max(0., Age) * SWL::HareRate + H * .37); return .3 * FMath::Cos(UE_DOUBLE_PI * F); }
bool S47WildLife::HareLanded(double Prev, double Age, int32 H)
{
 return Age > Prev && Prev >= 0 && FMath::FloorToDouble(Prev * SWL::HareRate + H * .37) != FMath::FloorToDouble(Age * SWL::HareRate + H * .37);
}
// The sky's sunset is 18:27 (S47Weather::SunsetClock): the rabbits from just before it into the first dark, the birds round it.
bool S47WildLife::HareHour(double Hour) { return Hour >= 18.0 && Hour < 20.35; }
bool S47WildLife::BirdHour(double Hour) { return Hour >= 17.35 && Hour < 19.35; }
bool S47WildLife::CoyoteHour(double Hour) { return Hour >= 20.0 || Hour < 5.0; }
double S47WildLife::HareFlushM(double Sneak, bool bRunning, bool bDriving)
{
 if (bDriving) return 26;
 return bRunning ? 13.0 : FMath::Lerp(9.0, 4.5, FMath::Clamp(Sneak, 0.0, 1.0));
}
double S47WildLife::BirdFlushM(double Sneak, bool bDriving)
{
 if (bDriving) return 24;
 return FMath::Lerp(16.0, 11.0, FMath::Clamp(Sneak, 0.0, 1.0));
}

bool S47WildLife::HeldNear(US47Main* M, const FVector2D& Road, double Within)
{
 if (!M || !M->Freeform || !M->Freeform->Active()) return false;
 SWL::HeldRefresh(M);
 const SWL::FHeld& H = SWL::S.Held;
 for (int32 I = 0; I < H.At.Num(); ++I) if (FVector2D::Distance(H.At[I], Road) < Within + H.R[I]) return true;
 return false;
}

// ---------------------------------------------------------------- in play

void S47WildLife::Reset()
{
 SWL::HaresHide(); SWL::BirdsHide(); SWL::BatsHide(); SWL::EyesHide();
 SWL::S.Hares.Mode = SWL::EMode::None; SWL::S.Birds.Mode = SWL::EMode::None; SWL::S.Eyes.bArmed = false;
 SWL::S.bShown = false;
}

void S47WildLife::Step(US47Main* M, double Dt)
{
 const bool bPlay = LifeOn() && M && M->IsFreeform() && M->Mode == US47Main::EMode::Play && M->Player && M->Web && M->Freeform && M->Freeform->Active();
 if (!bPlay) { if (SWL::S.bShown) Reset(); return; }
 if (M->bPausedByMenu || M->ModalOpen() || !FMath::IsFinite(Dt) || Dt <= 0) return;
 if (!SWL::Build(M)) return;
 SWL::FState& St = SWL::S;
 St.Real += Dt; St.DevHold = FMath::Max(0.0, St.DevHold - Dt);
 const FString& Area = SWL::AreaOf(M);
 if (Area != St.LastArea) { if (!St.LastArea.IsEmpty()) Reset(); St.LastArea = Area; }
 St.bShown = true;
 // how fast the player goes on foot (a runner puts them up from further off)
 const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
 St.FeetSpeed = St.LastFeet.IsZero() ? 0 : FMath::Lerp(St.FeetSpeed, SWL::Flat(St.LastFeet, Feet) / Dt, FMath::Min(1.0, Dt * 4));
 St.LastFeet = Feet;
 const double Hour = SWL::HourOf(M);
 SWL::HaresStep(M, Dt, Hour);
 SWL::BirdsStep(M, Dt, Hour);
 SWL::BatsStep(M, Dt, Hour);
 SWL::EyesStep(M, Dt, Hour);
}

// ---------------------------------------------------------------- F10

namespace S47WildLifeLocal
{
 bool DevReady(US47Main* M, bool bOutside, FString& Why)
 {
  if (!S47WildLife::LifeOn()) { Why = TEXT("s47.world.Life is 0"); return false; }
  if (!M || !M->IsFreeform() || !M->Player || !Build(M)) { Why = TEXT("Freeform only"); return false; }
  if (bOutside && !Outdoors(M) && !Driving(M)) { Why = TEXT("outdoors or in the truck only"); return false; }
  S.DevHold = 45;
  return true;
 }
}

bool S47WildLife::DevHares(US47Main* M, FString& Why)
{
 if (!SWL::DevReady(M, true, Why)) return false;
 if (!SWL::HaresPlace(M, true, &Why)) return false;
 Why = FString::Printf(TEXT("%d jackrabbit%s on the shoulder ahead; walk up to them (or drive at them) and they bolt"), SWL::S.Hares.N, SWL::S.Hares.N == 1 ? TEXT("") : TEXT("s"));
 return true;
}

bool S47WildLife::DevBirds(US47Main* M, FString& Why)
{
 if (!SWL::DevReady(M, true, Why)) return false;
 if (!SWL::BirdsPlace(M, &Why)) return false;
 Why = FString::Printf(TEXT("%d birds on the power line's wire ahead; walk under them and they go up all at once"), SWL::S.Birds.N);
 return true;
}

bool S47WildLife::DevBats(US47Main* M, FString& Why)
{
 if (!SWL::DevReady(M, false, Why)) return false;
 FS47NightLife* Life = M->Life && M->Life->Life.IsValid() ? M->Life->Life.Get() : nullptr;
 FVector Lamp; bool bBig = false;
 if (!Life || !Life->NearestLit(SWL::EyeOf(M), SWL::BatLampM, Lamp, bBig))
 {
  Why = TEXT("no lit lamp within 32 m: stand outdoors under a street lamp or a porch light after dark");
  return false;
 }
 SWL::S.Bats.Look = 0;
 Why = FString::Printf(TEXT("bats at the %s %.0f m off for the next 45 s (in play: 19:20 to 05:20, by the night life's bat hours)"), bBig ? TEXT("street lamp") : TEXT("porch light"), FVector::Dist(Lamp, SWL::EyeOf(M)));
 return true;
}

bool S47WildLife::DevCoyotes(US47Main* M, FString& Why)
{
 if (!SWL::DevReady(M, true, Why)) return false;
 const FS47Cam Cam = FS47Cam::Of(M->Player);
 const FVector Eye = SWL::EyeOf(M);
 const FVector Toward = Eye + FVector(Cam.Forward.X, 0, Cam.Forward.Z).GetSafeNormal() * 400.;
 if (M->Audio && M->Audio->Night) M->Audio->Night->CoyotesFrom(Eye, Toward);
 SWL::S.Eyes.LastHeard = M->Audio && M->Audio->Night ? M->Audio->Night->FarHeard(TEXT("coyote")) : 0;
 if (!SWL::EyesArm(M, Toward, &Why)) return false;
 Why = TEXT("coyotes heard straight ahead; put the lamp (or the headlights) that way: two or three pairs of eyes, low down, for half a minute");
 return true;
}

FString S47WildLife::DevState(US47Main* M)
{
 const SWL::FState& St = SWL::S;
 int32 Held = 0;
 if (M && M->Freeform) { SWL::HeldRefresh(M); Held = St.Held.At.Num(); }
 static const TCHAR* const Modes[] = { TEXT("none"), TEXT("out"), TEXT("away"), TEXT("gone") };
 return FString::Printf(TEXT("life %s; rabbits %s (%d groups, %d bolts), birds %s (%d rows, %d flushes), bats %s, coyote eyes %s (%d glimpses); %d places held tonight"),
  LifeOn() ? TEXT("on") : TEXT("off"), Modes[int32(St.Hares.Mode)], St.Hares.Groups, St.Hares.Bolts, Modes[int32(St.Birds.Mode)], St.Birds.Rows, St.Birds.Flushes,
  St.Bats.bOn ? TEXT("out") : TEXT("none"), St.Eyes.bArmed ? TEXT("armed") : TEXT("none"), St.Eyes.Glimpses, Held);
}

bool S47WildLife::SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s wild life: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bCond; };
 // the line: poles every 65 m or so from the SARO source south past Caliche, the wires over the ground with their sag
 const TArray<double>& Z = PoleZ();
 // (82 every 65 m from -1900 to 3365, less the 25 north of the SARO source: 57)
 bool bSpaced = Z.Num() > 50;
 for (int32 K = 0; K + 1 < Z.Num(); ++K) bSpaced &= Z[K + 1] > Z[K] + 20 && Z[K + 1] < Z[K] + 110;
 Check(bSpaced && FMath::Abs(Z[0] + 281.4) < 4 && Z.Last() > 3300, FString::Printf(TEXT("the power line's %d poles from the SARO source (z %.0f) to %.0f, 20 to 110 m apart"), Z.Num(), Z.Num() ? Z[0] : 0., Z.Num() ? Z.Last() : 0.));
 {
  const int32 K = Z.IndexOfByPredicate([](double V) { return V > 2100; });
  const FVector A = WireAt(K, 1.95, 0), Mid = WireAt(K, 1.95, .5), B = WireAt(K, 1.95, 1);
  const double Ground = S47RoadTerrain::SurfaceY(16.95, Mid.Z);
  // The sag is under the straight line between the two pole tops (AS47Web::BuildHighwayPower's span: the chord less 4 sag t (1 - t)).
  // On a grade the middle is then above the lower pole's top, as on a real line: here the pole tops differ by more than twice the sag
  // (d179: 0.85 m under the chord, 9.1 m over the ground, and only the old "lower than both ends" failed).
  const double Sag = (A.Y + B.Y) * .5 - Mid.Y;
  Check(K > 0 && FMath::IsNearlyEqual(A.X, 16.95) && FMath::IsNearlyEqual(Sag, SWL::WireSag, 1e-6) && Mid.Y < FMath::Max(A.Y, B.Y) && Mid.Y > Ground + 8 && Mid.Y < Ground + 10,
   FString::Printf(TEXT("a wire over Caliche sags %.2f m at its middle under the line between the pole tops (they stand %.2f m apart in height), %.1f m over the ground"), Sag, FMath::Abs(A.Y - B.Y), Mid.Y - Ground));
 }
 // the rabbits' bound: about three landings a second, never under the ground, never higher than the event's
 int32 Lands = 0; bool bUp = true;
 for (double T = 0; T < 2.; T += 1. / 60) { Lands += HareLanded(T, T + 1. / 60, 0) ? 1 : 0; bUp &= HareHop(T, 1) >= 0 && HareHop(T, 1) <= SWL::HareLift + 1e-9; }
 Check(Lands >= 5 && Lands <= 7 && bUp, FString::Printf(TEXT("a jackrabbit bounds %d times in two seconds, .34 m at most"), Lands));
 bool bParts = true;
 for (const SWL::FPart& P : SWL::HareSit) bParts &= P.U - P.H * .5 >= -.02;
 for (const SWL::FPart& P : SWL::HareRun) bParts &= P.U - P.H * .5 >= -.02;
 Check(bParts, TEXT("sitting or running, no part of a jackrabbit is under the ground"));
 // the hours: dusk for the rabbits and the birds, none at noon or at three in the morning; the coyotes' night
 Check(HareHour(18.6) && HareHour(20.2) && !HareHour(12) && !HareHour(3) && BirdHour(18.4) && !BirdHour(21) && !BirdHour(9) && CoyoteHour(23) && CoyoteHour(2) && !CoyoteHour(18.5),
  TEXT("rabbits 18:00 to 20:20, birds 17:20 to 19:20, coyotes' eyes 20:00 to 05:00"));
 Check(HareFlushM(0, false, false) > HareFlushM(1, false, false) && HareFlushM(0, true, false) > HareFlushM(0, false, false) && HareFlushM(0, false, true) > HareFlushM(0, true, false)
  && BirdFlushM(0, false) > BirdFlushM(1, false) && BirdFlushM(0, true) > BirdFlushM(0, false), TEXT("they let a careful walker nearer, a runner less near, the truck least"));
 Check(SWL::CVarLife.GetValueOnGameThread() == 0 || SWL::CVarLife.GetValueOnGameThread() == 1, TEXT("s47.world.Life is 0 or 1"));
 return bOk;
}
