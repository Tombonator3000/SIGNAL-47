#include "S47TownHumour.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "S47Animals.h"
#include "S47Audio.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47RoadTerrain.h"
#include "S47Seen.h"
#include "S47Three.h"
#include "S47Town.h"
#include "S47TownCars.h"
#include "S47TownDay.h"
#include "S47TownLayer.h"
#include "S47Townsfolk.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownHumour, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47TownHumourLocal
{
 using EGag = S47TownHumour::EGag;
 TAutoConsoleVariable<int32> CVarHumour(TEXT("s47.town.Humour"), 1,
  TEXT("TOWN-HUMOUR-20261122 (M4): 1 Caliche's small funny things by day (a lawn flamingo in a new yard every day, the patrol car on a flat one weekday a week, ")
  TEXT("a kid's pie-tin flying saucer kite over the trailer park, the cook arguing with the jukebox, the dog that runs off with the souvenir man's hat), never at night. 0 as before: none."));

 const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const BallPath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
 const TCHAR* const CylPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
 const TCHAR* const LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 const FName PColor(TEXT("Color")), PRough(TEXT("Roughness")), PNative(TEXT("NativeLighting"));
 constexpr double RoadX = 8000;
 constexpr int32 GagCount = int32(EGag::Count);

 // ---- the flamingo's yards (three-space metres), checked once in the running world ----
 struct FYard { const TCHAR* Id; double X, Z; };
 const FYard Yards[] = {
  { TEXT("H05 front yard"), 8021.8, 2110.0 }, { TEXT("H06, Earl's front yard"), 8021.5, 2203.0 }, { TEXT("H07 front yard"), 7984.0, 2219.5 },
  { TEXT("by the trailer"), 7975.5, 2251.8 }, { TEXT("the souvenir shop's corner"), 8018.2, 2061.0 }, { TEXT("by the Mesa's door"), 7983.0, 2005.5 },
  { TEXT("the substation's front"), 7985.0, 2097.8 }, { TEXT("the laundromat's bench"), 7986.0, 2133.4 }, { TEXT("H02, the deputy's front yard"), 8021.5, 2151.5 },
  { TEXT("H03 front yard"), 8021.0, 2188.5 } };
 constexpr int32 YardCount = UE_ARRAY_COUNT(Yards);
 const TCHAR* const FlamingoSay[] = {
  TEXT("That plastic flamingo was somewhere else yesterday."),
  TEXT("The flamingo has moved again. Somebody in this town has a lot of time on their hands."),
  TEXT("The flamingo. New yard. Nobody here will say it is theirs."),
  TEXT("The flamingo again, in another yard. It gets around better than I do.") };

 // ---- the parts: (forward, side, up) metres from the feet, (length, width, height), pitch (degrees, nose up) ----
 struct FPart { double F, S, U, L, W, H, P; };
 constexpr int32 FlamingoParts = 10;
 // two wire legs, the body, the tail, the neck in three, the head, the beak and its black tip
 const FPart Flamingo[FlamingoParts] = {
  { 0, -.035, .27, .012, .012, .54, 0 }, { 0, .035, .27, .012, .012, .54, 0 }, { 0, 0, .62, .34, .17, .19, 8 }, { -.17, 0, .66, .12, .09, .07, 20 },
  { .13, 0, .76, .05, .05, .16, -25 }, { .15, 0, .9, .045, .045, .14, 20 }, { .12, 0, 1.0, .04, .04, .1, -10 }, { .14, 0, 1.06, .09, .06, .06, 0 },
  { .2, 0, 1.04, .07, .025, .025, -35 }, { .235, 0, 1.02, .03, .022, .022, -35 } };
 constexpr int32 FlatParts = 4, KiteParts = 12, KiteDots = 4, KiteTail = 4;
 // the kite's anchor: a kid on the trailer court's lane (S47TownSites: the court at road -72, 1905; the lane along its middle)
 const FVector2D KiteAnchor(-62, 1905);

 struct FFlamingo
 {
  bool bShown = false;
  int32 Day = INT32_MIN, Spot = INDEX_NONE, SeenDay = -1, SeenSpot = -1, ThoughtDay = -1, Said = 0;
  double Yaw = 0, Ground = 0, Look = 0;
  TWeakObjectPtr<UStaticMeshComponent> P[FlamingoParts];
 };
 struct FFlat
 {
  bool bOn = false;
  int32 ThoughtDay = -1, FailDay = INT32_MIN;
  double Look = 0;
  TWeakObjectPtr<UStaticMeshComponent> P[FlatParts];
 };
 struct FKite
 {
  bool bShown = false;
  int32 ThoughtDay = -1;
  double T = 0, Look = 0, Ground = 0;
  FString Area;
  TWeakObjectPtr<UStaticMeshComponent> P[KiteParts];
 };
 struct FJuke { int32 DoneDay = -1; double In = 0, T = -1, Ask = 0; FVector Hatch = FVector::ZeroVector; };
 struct FHatGag { int32 DoneDay = -1; double T = -1, Ask = 0; };
 // FS47Townsfolk's and S47TownDay's names, made once (no string is made in a frame)
 const FString& Named(int32 I)
 {
  static const FString Names[] = { TEXT("deputy"), TEXT("cook"), TEXT("souvenir_man"), TEXT("diner.kitchen"), TEXT("diner.range"), TEXT("souv.counter"), TEXT("souv.stoop"), TEXT("cook") };
  return Names[I];
 }
 enum ENamed : int32 { NDeputy, NCook, NSouvenir, NKitchen, NRange, NSouvCounter, NSouvStoop, NCookDay };
 struct FState
 {
  TWeakObjectPtr<AS47Web> Web;
  bool bBuilt = false, bShown = false;
  int32 Serial = 0;
  int8 YardOk[YardCount];
  double YardY[YardCount];
  double Force[GagCount] = {};
  FFlamingo Fl;
  FFlat Ft;
  FKite Kt;
  FJuke Jk;
  FHatGag Ht;
  const S47TownDay::FSpot* Counter = nullptr; // the Mesa's counter (S47TownDay's spots stay where they are in memory)
  const S47TownDay::FSpot* OffCar = nullptr;  // where the deputy stands by his car
 };
 FState S;

 uint32 Hash(uint32 A, uint32 B) { uint32 H = A * 0x9e3779b1u ^ (B + 0x7f4a7c15u) * 0x85ebca6bu; H ^= H >> 15; H *= 0x2c1b3c6du; H ^= H >> 12; return H; }
 double Unit(uint32 A, uint32 B) { return double(Hash(A, B) & 0xffffff) / double(0xffffff); }
 bool Forced(EGag G) { return S.Force[int32(G)] > 0; }
 // the area shown (the world's own name of it: read, not copied)
 const FString& AreaOf(US47Main* M) { static const FString None; return M && M->World ? M->World->Area : None; }

 void Show(UStaticMeshComponent* C, bool bOn)
 {
  if (!C) return;
  if (C->IsVisible() != bOn) C->SetVisibility(bOn);
  C->SetHiddenInGame(!bOn);
 }
 void PutPart(UStaticMeshComponent* C, const FVector& FeetUE, double YawDeg, const FPart& P)
 {
  if (!C) return;
  const double Y = FMath::DegreesToRadians(YawDeg);
  const FVector Fw(FMath::Cos(Y), FMath::Sin(Y), 0), Rt(-FMath::Sin(Y), FMath::Cos(Y), 0);
  C->SetWorldLocationAndRotation(FeetUE + (Fw * P.F + Rt * P.S) * 100. + FVector(0, 0, P.U * 100.), FRotator(P.P, YawDeg, 0));
  C->SetWorldScale3D(FVector(P.L, P.W, P.H));
 }
 // A part along a segment (Unreal centimetres): its middle, its length along the part's up.
 void PutAlong(UStaticMeshComponent* C, const FVector& A, const FVector& B, double Thick, double Wide)
 {
  if (!C) return;
  const FVector D = B - A;
  const double L = D.Size();
  if (L < .1) return;
  C->SetWorldLocationAndRotation((A + B) * .5, FRotationMatrix::MakeFromZ(D / L).Rotator());
  C->SetWorldScale3D(FVector(Wide, Thick, L / 100.));
 }

 // ---- where the player is and what they could see ----
 struct FEye { FVector Pos = FVector::ZeroVector, Fwd = FVector(0, 0, -1); bool bTown = false; };
 FEye EyeOf(US47Main* M)
 {
  FEye E;
  if (!M || !M->Player || !M->Web) return E;
  const FS47Cam Cam = FS47Cam::Of(M->Player);
  E.Pos = Cam.Pos; E.Fwd = Cam.Forward;
  const FString& Area = AreaOf(M);
  E.bTown = Area == TEXT("diner") || Area == TEXT("road");
  return E;
 }
 // S47TownDay's rule for a thing that comes or goes: not while it could be seen (near, or roughly that way and in range).
 bool Seen(const FEye& E, const FVector& At, double Range, double Dot)
 {
  if (!E.bTown) return false;
  const FVector D = At - E.Pos;
  const double L = D.Size();
  return L < 8 || (L < Range && FVector::DotProduct(D / L, E.Fwd) > Dot);
 }
 bool LookingAt(const FEye& E, const FVector& At, double Range, double Dot)
 {
  const FVector D = At - E.Pos;
  const double L = D.Size();
  return E.bTown && L > .5 && L < Range && FVector::DotProduct(D / L, E.Fwd) > Dot;
 }
 double HourNow(US47Main* M) { return M && M->Freeform ? FMath::Fmod(M->Freeform->Clock(), 86400.) / 3600. : 12.; }
 double Ground(US47Main* M, double X, double Z)
 {
  AS47Web* W = M->Web.Get();
  FVector O(RoadX, 0, 0);
  if (const FS47Obj G = W->Obj(TEXT("world.town.group"))) O = G.WorldPosition();
  const double Y = O.Y + S47RoadTerrain::SurfaceY(X - O.X, Z - O.Z);
  if (M->Player && M->Player->Floor) { const double Fl = M->Player->Floor(X, Z); if (FMath::IsFinite(Fl) && FMath::Abs(Fl - Y) < 1.5) return Fl; }
  if (UWorld* World = W->GetWorld())
  {
   FHitResult Hit;
   FCollisionQueryParams Query(SCENE_QUERY_STAT(S47TownHumourGround), false);
   if (World->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(X, Y + 2, Z)), S47Three::ToUE(FVector(X, Y - 3, Z)), ECC_Visibility, Query))
   {
    const double Hy = S47Three::ToThree(Hit.ImpactPoint).Y;
    if (FMath::Abs(Hy - Y) < 1.0) return Hy;
   }
  }
  return Y;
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
  if (S.bBuilt && S.Web.Get() == M->Web) return true;
  AS47Web* W = M->Web.Get();
  const int32 Serial = S.Serial;
  S = FState();
  S.Serial = Serial; S.bBuilt = true; S.Web = W;
  for (int32 I = 0; I < YardCount; ++I) { S.YardOk[I] = -1; S.YardY[I] = 0; }
  UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubePath);
  UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, BallPath);
  UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, CylPath);
  UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, LitPath);
  if (!Cube || !Ball || !Cyl || !Lit) { UE_LOG(LogS47TownHumour, Warning, TEXT("S47: town humour: no engine shapes or lit material; none of it this run")); S.Web.Reset(); return false; }
  USceneComponent* Holder = NewObject<USceneComponent>(W, TEXT("S47TownHumour"));
  Holder->SetupAttachment(W->GetRootComponent()); Holder->SetMobility(EComponentMobility::Movable); Holder->RegisterComponent();
  const auto Make = [W, Holder](UStaticMesh* Mesh, UMaterialInterface* Mat)
  {
   UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47TownHumour_%d"), S.Serial++));
   Part->SetupAttachment(Holder); Part->SetMobility(EComponentMobility::Movable); Part->SetStaticMesh(Mesh); Part->SetMaterial(0, Mat);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); Part->SetCastShadow(true);
   Part->SetVisibility(false); Part->SetHiddenInGame(true); Part->RegisterComponent();
   return Part;
  };
  // the flamingo: sun-faded pink plastic, steel wire legs, a black beak tip
  UMaterialInstanceDynamic* Pink = Tint(Lit, W, 0xe8669a, .35f), *Steel = Tint(Lit, W, 0x2c2c2a, .5f), *Black = Tint(Lit, W, 0x111111, .4f);
  for (int32 I = 0; I < FlamingoParts; ++I)
   S.Fl.P[I] = Make(I < 2 ? Cyl : I == 8 || I == 9 ? Cube : I >= 4 && I <= 6 ? Cyl : Ball, I < 2 ? Steel : I == 9 ? Black : Pink);
  // the flat: the spare on the ground, its rim, the jack, the wrench
  UMaterialInstanceDynamic* Rubber = Tint(Lit, W, 0x151515, .92f), *Rim = Tint(Lit, W, 0xa3a3a0, .3f), *Jack = Tint(Lit, W, 0x6e2a1a, .6f), *Iron = Tint(Lit, W, 0x555552, .45f);
  S.Ft.P[0] = Make(Cyl, Rubber); S.Ft.P[1] = Make(Cyl, Rim); S.Ft.P[2] = Make(Cube, Jack); S.Ft.P[3] = Make(Cube, Iron);
  // the kite: two pie tins rim to rim, a dome, red dots painted round the rim, a trash-bag tail, the string
  UMaterialInstanceDynamic* Tin = Tint(Lit, W, 0xb9bdc0, .25f), *Red = Tint(Lit, W, 0xa8231b, .5f), *Bag = Tint(Lit, W, 0x121212, .6f), *Twine = Tint(Lit, W, 0x2b2824, .9f);
  S.Kt.P[0] = Make(Cyl, Tin); S.Kt.P[1] = Make(Cyl, Tin); S.Kt.P[2] = Make(Ball, Tin);
  for (int32 I = 0; I < KiteDots; ++I) S.Kt.P[3 + I] = Make(Ball, Red);
  for (int32 I = 0; I < KiteTail; ++I) S.Kt.P[3 + KiteDots + I] = Make(Cube, Bag);
  S.Kt.P[KiteParts - 1] = Make(Cyl, Twine);
  S.Counter = S47TownDay::Spot(TEXT("diner.counter")); S.OffCar = S47TownDay::Spot(TEXT("off.car"));
  UE_LOG(LogS47TownHumour, Display, TEXT("S47: town humour built (%d parts): the flamingo, the flat, the kite; the jukebox and the hat use what the town has"), S.Serial);
  return true;
 }

 // ---------------------------------------------------------------- the flamingo
 bool YardOk(US47Main* M, int32 I)
 {
  if (S.YardOk[I] >= 0) return S.YardOk[I] > 0;
  const FYard& Y = Yards[I];
  const FBox2D Box(FVector2D(Y.X - .35, Y.Z - .35), FVector2D(Y.X + .35, Y.Z + .35));
  FString Why;
  if (FMath::Abs(Y.X - RoadX) < 6.2) Why = TEXT("on the road");
  for (const TCHAR* Walk : { TEXT("diner"), TEXT("road") })
   for (const FS47Rect& R : M->Web->CollidersMutable(Walk))
   {
    if (!Why.IsEmpty()) break;
    if (!R.bEnabled || S47OpenLand::IsBoundaryLine(R.MinX, R.MaxX, R.MinZ, R.MaxZ) || R.MaxX - R.MinX > 400 || R.MaxZ - R.MinZ > 400) continue;
    if (Box.Min.X < R.MaxX + .2 && Box.Max.X > R.MinX - .2 && Box.Min.Y < R.MaxZ + .2 && Box.Max.Y > R.MinZ - .2) Why = FString::Printf(TEXT("in %s's collider %s"), Walk, *R.Id);
   }
  if (Why.IsEmpty() && S47TownDay::InTheWay(Box, .5, M->Web.Get())) Why = TEXT("on a path or a spot of the town's people");
  if (Why.IsEmpty())
   for (const S47TownCars::FSpot& Sp : S47TownCars::Spots())
    if (FVector2D::Distance(FVector2D(Sp.X, Sp.Z), FVector2D(Y.X, Y.Z)) < 3.6) { Why = FString::Printf(TEXT("by the car spot %s"), Sp.Id); break; }
  if (Why.IsEmpty())
   if (const FS47EventPlaces* Places = M->Freeform ? M->Freeform->EventPlaces.Get() : nullptr)
    for (const FS47EventPlace& P : Places->All())
     if (FVector2D::Distance(FVector2D(P.EntryX + RoadX, P.EntryZ), FVector2D(Y.X, Y.Z)) < 1.5) { Why = FString::Printf(TEXT("in the way of %s"), *P.Id); break; }
  S.YardOk[I] = Why.IsEmpty() ? 1 : 0;
  if (S.YardOk[I] > 0) S.YardY[I] = Ground(M, Y.X, Y.Z);
  UE_LOG(LogS47TownHumour, Display, TEXT("S47: town humour: the flamingo's yard %s %s%s"), Y.Id, Why.IsEmpty() ? TEXT("usable") : TEXT("left out: "), *Why);
  return S.YardOk[I] > 0;
 }
 void FlamingoStep(US47Main* M, const FEye& E, int32 Day, int32 CalDay, int32 WeekDay, double Hour, double Dt)
 {
  FFlamingo& F = S.Fl;
  const int32 Seed = M->Freeform->Seed();
  const bool bWant = Forced(EGag::Flamingo) || (S47TownHumour::DayOf(EGag::Flamingo, Seed, Day, CalDay, WeekDay) && S47TownHumour::HourOf(EGag::Flamingo, Hour));
  // a new day's yard, while it is out of sight
  if (F.Day != CalDay && !(F.bShown && F.Spot != INDEX_NONE && Seen(E, FVector(Yards[F.Spot].X, S.YardY[F.Spot] + .6, Yards[F.Spot].Z), 60, .3)))
  {
   int32 Usable[YardCount]; int32 N = 0;
   for (int32 I = 0; I < YardCount; ++I) if (YardOk(M, I)) Usable[N++] = I;
   const int32 Pick = S47TownHumour::FlamingoSpot(Seed, CalDay, N);
   const int32 New = Pick == INDEX_NONE ? INDEX_NONE : Usable[Pick];
   if (F.bShown && New != F.Spot) { for (const TWeakObjectPtr<UStaticMeshComponent>& P : F.P) Show(P.Get(), false); F.bShown = false; }
   F.Day = CalDay; F.Spot = New; F.Yaw = Unit(uint32(Seed), uint32(CalDay) * 11u + 5u) * 360.;
  }
  if (F.Spot == INDEX_NONE) return;
  const FVector Feet(Yards[F.Spot].X, S.YardY[F.Spot], Yards[F.Spot].Z);
  const FVector Middle = Feet + FVector(0, .6, 0);
  const bool bNow = Forced(EGag::Flamingo) ? bWant : (Seen(E, Middle, 60, .3) ? F.bShown : bWant);
  if (bNow != F.bShown)
  {
   F.bShown = bNow;
   for (int32 I = 0; I < FlamingoParts; ++I) { Show(F.P[I].Get(), bNow); if (bNow) PutPart(F.P[I].Get(), S47Three::ToUE(Feet), F.Yaw, Flamingo[I]); }
  }
  if (!F.bShown) return;
  // seen again somewhere new: the notebook voice says so (once a day, at most)
  if ((F.Look -= Dt) > 0) return;
  F.Look = .5;
  if (!LookingAt(E, Middle, 35, .9)) return;
  if (F.SeenDay >= 0 && F.SeenDay < CalDay && F.SeenSpot != F.Spot && F.ThoughtDay != CalDay && M->UI)
  {
   F.ThoughtDay = CalDay;
   M->UI->Thought(FlamingoSay[F.Said++ % UE_ARRAY_COUNT(FlamingoSay)], 4.f);
  }
  F.SeenDay = CalDay; F.SeenSpot = F.Spot;
 }

 // ---------------------------------------------------------------- the flat
 void FlatOff(US47Main* M)
 {
  FFlat& F = S.Ft;
  for (const TWeakObjectPtr<UStaticMeshComponent>& P : F.P) Show(P.Get(), false);
  if (F.bOn && M && M->TownLayer && M->TownLayer->Town)
  {
   FS47Obj Car = M->TownLayer->Town->CarObject();
   if (Car) Car.SetRotation(FVector(0, Car.Rotation().Y, 0));
  }
  F.bOn = false;
 }
 bool FlatOn(US47Main* M, int32 Seed, int32 CalDay)
 {
  FFlat& F = S.Ft;
  FS47Obj Car = M->TownLayer && M->TownLayer->Town ? M->TownLayer->Town->CarObject() : FS47Obj();
  if (!Car || !M->Web) return false;
  const FS47Obj Native = Car.Find(TEXT("prop:patrolCar"));
  const FS47WebNode* N = Native ? M->Web->Node(Native.I) : nullptr;
  const UStaticMeshComponent* Body = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
  if (!Body || !Body->GetStaticMesh()) return false;
  // which corner went down: one of the body's four at the foot of its bounds, the day's of the two away from where he stands by it
  const FBox Local = Body->GetStaticMesh()->GetBoundingBox();
  const FVector Ext = Local.GetExtent() * .82, Mid = Local.GetCenter();
  const FTransform& T = Body->GetComponentTransform();
  FVector Corners[4];
  for (int32 I = 0; I < 4; ++I) Corners[I] = T.TransformPosition(FVector(Mid.X + (I & 1 ? Ext.X : -Ext.X), Mid.Y + (I & 2 ? Ext.Y : -Ext.Y), Local.Min.Z));
  const FVector Stands = S.OffCar ? S47Three::ToUE(FVector(S.OffCar->X, 0, S.OffCar->Z)) : Corners[0];
  int32 Order[4] = { 0, 1, 2, 3 };
  const auto Away = [&Corners, &Stands](int32 I) { return FVector::DistSquared2D(Corners[I], Stands); };
  for (int32 I = 0; I < 4; ++I) for (int32 J = I + 1; J < 4; ++J) if (Away(Order[J]) > Away(Order[I])) Swap(Order[I], Order[J]);
  const FVector CornerUE = Corners[Order[Hash(uint32(Seed), uint32(CalDay) * 13u + 7u) % 2u]], CentreUE = T.TransformPosition(FVector(Mid.X, Mid.Y, Local.Min.Z));
  // lean the car (its node: the body, the door and the beacon with it) down at that corner, some six centimetres
  const FVector Lc = Car.WorldToLocal(S47Three::ToThree(CornerUE));
  const double A = FMath::Abs(Lc.Z) > .3 ? .03 / Lc.Z : 0, B = FMath::Abs(Lc.X) > .3 ? -.03 / Lc.X : 0;
  Car.SetRotation(FVector(FMath::Clamp(A, -.05, .05), Car.Rotation().Y, FMath::Clamp(B, -.06, .06)));
  F.bOn = true;
  // the spare flat on the ground out from the wheel, its rim up; the jack under the sill; the wrench by the spare
  FVector Out = CornerUE - CentreUE; Out.Z = 0; Out = Out.GetSafeNormal();
  if (Out.IsNearlyZero()) Out = FVector(1, 0, 0);
  const FVector Side(-Out.Y, Out.X, 0);
  const auto OnGround = [M](const FVector& AtUE, double Up) { const FVector Th = S47Three::ToThree(AtUE); return S47Three::ToUE(FVector(Th.X, Ground(M, Th.X, Th.Z) + Up, Th.Z)); };
  const FVector Spare = OnGround(CornerUE + Out * 95., .1);
  const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Out.Y, Out.X));
  if (UStaticMeshComponent* C = F.P[0].Get()) { C->SetWorldLocationAndRotation(Spare, FRotator(0, Yaw, 4)); C->SetWorldScale3D(FVector(.66, .66, .2)); }
  if (UStaticMeshComponent* C = F.P[1].Get()) { C->SetWorldLocationAndRotation(Spare + FVector(0, 0, 10.5), FRotator(0, Yaw, 4)); C->SetWorldScale3D(FVector(.36, .36, .02)); }
  if (UStaticMeshComponent* C = F.P[2].Get()) { C->SetWorldLocationAndRotation(OnGround(CornerUE - Out * 20. + Side * 35., .08), FRotator(0, Yaw, 0)); C->SetWorldScale3D(FVector(.28, .12, .16)); }
  if (UStaticMeshComponent* C = F.P[3].Get()) { C->SetWorldLocationAndRotation(OnGround(Spare + Side * 55. + Out * 10., .012), FRotator(0, Yaw + 65, 0)); C->SetWorldScale3D(FVector(.42, .025, .02)); }
  for (const TWeakObjectPtr<UStaticMeshComponent>& P : F.P) Show(P.Get(), true);
  return true;
 }
 void FlatStep(US47Main* M, const FEye& E, int32 Day, int32 CalDay, int32 WeekDay, double Hour, double Dt)
 {
  FFlat& F = S.Ft;
  FS47Town* Town = M->TownLayer && M->TownLayer->Town ? M->TownLayer->Town.Get() : nullptr;
  if (!Town) return;
  const FS47Obj Car = Town->CarObject();
  // only while it stands at the substation (never out on the shoulder or on patrol, never with him gone)
  const bool bParked = Car && Car.Shown() && !Town->bCarOut && (Town->bDeputyIn || Town->bCarHeld) && !FS47Townsfolk::AwayNow(Named(NDeputy));
  const bool bWant = bParked && (Forced(EGag::Flat) || (S47TownHumour::DayOf(EGag::Flat, M->Freeform->Seed(), Day, CalDay, WeekDay) && S47TownHumour::HourOf(EGag::Flat, Hour)));
  const FVector At = Car ? Car.WorldPosition() + FVector(0, .8, 0) : FVector::ZeroVector;
  const bool bSeen = Seen(E, At, 90, .3) && !Forced(EGag::Flat);
  if (bWant && !F.bOn && !bSeen && F.FailDay != CalDay && !FlatOn(M, M->Freeform->Seed(), CalDay)) F.FailDay = CalDay;
  else if (!bWant && F.bOn && (!bSeen || !bParked))
  {
   // (taken out on patrol, it was seen to: no second flat that day)
   if (!bParked && !Forced(EGag::Flat)) F.FailDay = CalDay;
   FlatOff(M);
  }
  if (!F.bOn || (F.Look -= Dt) > 0) return;
  F.Look = .5;
  if (F.ThoughtDay != CalDay && LookingAt(E, At, 20, .85) && M->UI)
  {
   F.ThoughtDay = CalDay;
   M->UI->Thought(TEXT("The deputy's car is down at one corner on a flat. Even the law gets flats out here."), 4.f);
  }
 }

 // ---------------------------------------------------------------- the kite
 void KiteHide() { for (const TWeakObjectPtr<UStaticMeshComponent>& P : S.Kt.P) Show(P.Get(), false); S.Kt.bShown = false; }
 void KitePose(US47Main* M, const FVector& Anchor, double DirX, double DirZ)
 {
  FKite& K = S.Kt;
  const FVector Off = S47TownHumour::KiteAt(K.T, DirX, DirZ);
  const FVector KiteUE = S47Three::ToUE(Anchor + Off), HandUE = S47Three::ToUE(Anchor + FVector(0, 1.0, 0));
  FVector2D Way(DirX, DirZ); Way = Way.GetSafeNormal(); if (Way.IsNearlyZero()) Way = FVector2D(.6, -.8);
  const FVector WayUE = S47Three::DirToUE(FVector(Way.X, 0, Way.Y)).GetSafeNormal2D();
  const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(WayUE.Y, WayUE.X));
  // the saucer leans back on the wind toward the string, and rocks
  const FRotator Rot(28 + 9 * FMath::Sin(K.T * 1.1), Yaw, 10 * FMath::Sin(K.T * 1.3));
  const FVector Up = Rot.RotateVector(FVector(0, 0, 1)), Fw = Rot.RotateVector(FVector(1, 0, 0)), Rt = Rot.RotateVector(FVector(0, 1, 0));
  const auto Put = [](UStaticMeshComponent* C, const FVector& At, const FRotator& R, const FVector& Size) { if (C) { C->SetWorldLocationAndRotation(At, R); C->SetWorldScale3D(Size); } };
  Put(K.P[0].Get(), KiteUE + Up * 2.5, Rot, FVector(.84, .84, .05));
  Put(K.P[1].Get(), KiteUE - Up * 2.5, Rot, FVector(.84, .84, .05));
  Put(K.P[2].Get(), KiteUE + Up * 7., Rot, FVector(.28, .28, .14));
  for (int32 I = 0; I < KiteDots; ++I)
  {
   const double A = I * UE_DOUBLE_PI * .5 + .4;
   Put(K.P[3 + I].Get(), KiteUE + (Fw * FMath::Cos(A) + Rt * FMath::Sin(A)) * 36. + Up * 3., Rot, FVector(.05));
  }
  // the tail, downwind and down off the bottom, flapping
  FVector Prev = KiteUE - Up * 4.;
  for (int32 I = 0; I < KiteTail; ++I)
  {
   const FVector Dir = (FVector(0, 0, -.75) + WayUE * .5 + Rt * (.35 * FMath::Sin(K.T * 7. + I * 1.3))).GetSafeNormal();
   const FVector Next = Prev + Dir * 21.;
   PutAlong(K.P[3 + KiteDots + I].Get(), Prev, Next, .005, .05);
   Prev = Next;
  }
  PutAlong(K.P[KiteParts - 1].Get(), HandUE, KiteUE - Up * 3., .008, .008);
  (void)M;
 }
 void KiteStep(US47Main* M, const FEye& E, int32 Day, int32 CalDay, int32 WeekDay, double Hour, double Dt)
 {
  FKite& K = S.Kt;
  const FString& Area = AreaOf(M);
  // the court is on the road's own ground (the highway's areas)
  if (Area != TEXT("diner") && Area != TEXT("road")) { if (K.bShown) KiteHide(); return; }
  if (K.Area != Area) { K.Area = Area; const FVector A = S47OpenLand::FromRoad(Area, KiteAnchor.X, KiteAnchor.Y); K.Ground = Ground(M, A.X, A.Z); }
  const FVector A0 = S47OpenLand::FromRoad(Area, KiteAnchor.X, KiteAnchor.Y);
  const FVector Anchor(A0.X, K.Ground, A0.Z);
  const S47Weather::FLive& Live = S47Weather::Live();
  const double DirX = Live.bOn ? Live.DirX : .6, DirZ = Live.bOn ? Live.DirZ : -.8;
  // a breeze to fly it in, and no rain or blowing sand
  const bool bWeather = !Live.bOn || (Live.Wind >= .12 && Live.Wind <= .85 && Live.Rain < .1 && Live.Storm < .3 && Live.Dust < .4);
  const bool bWant = Forced(EGag::Kite) || (bWeather && S47TownHumour::DayOf(EGag::Kite, M->Freeform->Seed(), Day, CalDay, WeekDay) && S47TownHumour::HourOf(EGag::Kite, Hour));
  const FVector KiteNow = Anchor + S47TownHumour::KiteAt(K.T, DirX, DirZ);
  const bool bNow = Forced(EGag::Kite) ? bWant : (Seen(E, KiteNow, 600, .5) ? K.bShown : bWant);
  if (!bNow) { if (K.bShown) KiteHide(); return; }
  K.T += Dt;
  if (!K.bShown) { K.bShown = true; for (const TWeakObjectPtr<UStaticMeshComponent>& P : K.P) Show(P.Get(), true); }
  KitePose(M, Anchor, DirX, DirZ);
  // a long look at it: the notebook voice, once a day
  if ((K.Look -= Dt) > 0) return;
  K.Look = .4;
  if (K.ThoughtDay != CalDay && LookingAt(E, KiteNow, 260, .985) && M->UI)
  {
   K.ThoughtDay = CalDay;
   M->UI->Thought(TEXT("Something round and silver over the trailer park. On a string. Somebody's kid made a flying saucer out of pie tins."), 5.f);
  }
 }

 // ---------------------------------------------------------------- the cook and the jukebox
 bool Dramatic(US47Main* M)
 {
  const FS47FreeformDirector* D = M->Freeform ? M->Freeform->Director.Get() : nullptr;
  return D && (D->OwnDramatic() || D->OtherDramaticHere());
 }
 void JukeStep(US47Main* M, int32 Day, int32 CalDay, int32 WeekDay, double Hour, double Dt)
 {
  FJuke& J = S.Jk;
  if (J.T >= 0)
  {
   // the argument, as it goes: her line, the spatula on the ledge, the jukebox's clunk and its lights, her last word
   const double Was = J.T;
   J.T += Dt;
   const auto At = [&J, Was](double Mark) { return Was < Mark && J.T >= Mark; };
   FS47Sound O; O.At = J.Hatch;
   if (At(3.4) && M->Audio) { O.Gain = .6f; O.Rate = .92f; M->Audio->Sfx(TEXT("metalTap"), O); }
   if (At(3.75) && M->Audio) { O.Gain = .55f; O.Rate = .85f; M->Audio->Sfx(TEXT("metalTap"), O); }
   if (At(3.8) && M->UI) M->UI->Toast(TEXT("A spatula comes down on the ledge of the hatch, twice, hard."), 2.6f);
   if (At(5.6) && M->Audio) { FS47Sound C; C.Gain = .5f; C.Rate = .7f; M->Audio->Sfx(TEXT("click"), C); }
   if (At(5.7) && M->UI) M->UI->Toast(TEXT("Across the room the jukebox clunks. Its lights come up behind OUT OF ORDER, flicker, and go out again."), 4.f);
   if (At(9.6) && M->UI) M->UI->Toast(TEXT("THE COOK: Thank you. Was that so hard?"), 3.f);
   if (J.T > 10) J.T = -1;
   return;
  }
  if (J.DoneDay == CalDay) return;
  // (asked twice a second: what the day has the cook doing is a string)
  if ((J.Ask -= Dt) > 0) return;
  const double Since = .5 - J.Ask; J.Ask = .5;
  const bool bDay = Forced(EGag::Jukebox) || (S47TownHumour::DayOf(EGag::Jukebox, M->Freeform->Seed(), Day, CalDay, WeekDay) && S47TownHumour::HourOf(EGag::Jukebox, Hour));
  const FString Cook = S47TownDay::SpotNow(Named(NCookDay));
  const bool bAtHatch = Cook == Named(NKitchen) || Cook == Named(NRange);
  const S47TownDay::FSpot* Hatch = S47TownDay::Spot(bAtHatch ? Cook : Named(NKitchen));
  const bool bCookIn = Forced(EGag::Jukebox) || (bAtHatch && !FS47Townsfolk::AwayNow(Named(NCook)));
  const FVector Eye = M->Player ? M->Player->Pos : FVector::ZeroVector;
  const double DinerDZ = S47TownDay::MesaShiftZ(M->Web.Get());
  const bool bInside = M->World && M->World->Area == TEXT("diner") && M->Space != TEXT("yard") && S.Counter && FVector2D::Distance(FVector2D(Eye.X, Eye.Z), FVector2D(S.Counter->X, S.Counter->Z + DinerDZ)) < 9;
  if (!bDay || !bCookIn || !bInside || !Hatch || (Dramatic(M) && !Forced(EGag::Jukebox))) { J.In = 0; return; }
  if ((J.In += Since) < (Forced(EGag::Jukebox) ? .2 : 5.)) return;
  J.DoneDay = CalDay; J.T = 0; J.In = 0;
  J.Hatch = FVector(Hatch->X, 4.309 + 1.1, Hatch->Z + DinerDZ);
  S.Force[int32(EGag::Jukebox)] = 0;
  if (M->UI) M->UI->Toast(TEXT("THE COOK, through the hatch, to the jukebox: Don't you look at me like that. Don't you dare."), 4.f);
  UE_LOG(LogS47TownHumour, Display, TEXT("S47: town humour: the cook argues with the jukebox (day %d, %.2f h)"), Day, Hour);
 }

 // ---------------------------------------------------------------- the dog and the hat
 const FVector2D HatFrom(17.5, 2069.5);   // road-local: off the souvenir shop's stoop, on the east side's walk
 const FVector DogHomeAt(8016, 0, 2141); // three-space x and z: FS47Animals' east-side dog
 void HatStep(US47Main* M, const FEye& E, int32 Day, int32 CalDay, int32 WeekDay, double Hour, double Dt)
 {
  FHatGag& H = S.Ht;
  if (H.T >= 0)
  {
   const double Was = H.T;
   H.T += Dt;
   if (Was < 6.5 && H.T >= 6.5 && M->UI) M->UI->Thought(TEXT("That dog has the souvenir man's hat. He is not getting it back today."), 4.f);
   if (H.T > 7) H.T = -1;
   return;
  }
  if (H.DoneDay == CalDay || !M->Animals.IsValid()) return;
  // (asked twice a second: where the day has the souvenir man is a string)
  if ((H.Ask -= Dt) > 0) return;
  H.Ask = .5;
  const bool bDay = Forced(EGag::Hat) || (S47TownHumour::DayOf(EGag::Hat, M->Freeform->Seed(), Day, CalDay, WeekDay) && S47TownHumour::HourOf(EGag::Hat, Hour));
  if (!bDay || !E.bTown) return;
  const FString Man = S47TownDay::SpotNow(Named(NSouvenir));
  const bool bShop = Forced(EGag::Hat) || ((Man == Named(NSouvCounter) || Man == Named(NSouvStoop)) && !FS47Townsfolk::AwayNow(Named(NSouvenir)));
  const bool bOut = M->Space == TEXT("yard") && !(M->World && M->World->bDriving);
  const FVector From3 = S47OpenLand::FromRoad(AreaOf(M), HatFrom.X, HatFrom.Y);
  const double Near = FMath::Min(FVector2D::Distance(FVector2D(E.Pos.X, E.Pos.Z), FVector2D(DogHomeAt.X, DogHomeAt.Z)), FVector2D::Distance(FVector2D(E.Pos.X, E.Pos.Z), FVector2D(From3.X, From3.Z)));
  if (!bDay || !bShop || !E.bTown || !(bOut || Forced(EGag::Hat)) || (Near > 75 && !Forced(EGag::Hat)) || (Dramatic(M) && !Forced(EGag::Hat))) return;
  FString Why;
  if (!M->Animals->HatRun(HatFrom, 18.5, Why))
  {
   H.DoneDay = CalDay; // (no rigged dog in this build: not today)
   UE_LOG(LogS47TownHumour, Display, TEXT("S47: town humour: no dog with a hat today: %s"), *Why);
   return;
  }
  H.DoneDay = CalDay; H.T = 0;
  S.Force[int32(EGag::Hat)] = 0;
  if (M->UI) M->UI->Toast(TEXT("THE SOUVENIR MAN, from his door: Hey! HEY! You bring that back here!"), 4.5f);
  UE_LOG(LogS47TownHumour, Display, TEXT("S47: town humour: the dog runs off with the souvenir man's hat (day %d, %.2f h)"), Day, Hour);
 }
}
namespace STH = S47TownHumourLocal;

// ---------------------------------------------------------------- the pure days

bool S47TownHumour::On() { return STH::CVarHumour.GetValueOnGameThread() != 0; }

bool S47TownHumour::DayOf(EGag Gag, int32 Seed, int32 Day, int32 CalDay, int32 WeekDay)
{
 const uint32 K = uint32(Seed) * 0x2545f491u + uint32(Gag) * 0x9e37u;
 switch (Gag)
 {
 case EGag::Flamingo: return Day >= 2;
 // one weekday a week (the week's own day of seven; a Saturday or Sunday's draw is no flat that week)
 case EGag::Flat: return Day >= 3 && WeekDay >= 0 && WeekDay <= 4 && int32(STH::Hash(K, uint32(CalDay / 7)) % 7u) == CalDay % 7;
 case EGag::Kite: return Day >= 2 && STH::Unit(K, uint32(CalDay)) < .4;
 case EGag::Jukebox: return Day >= 2 && STH::Unit(K, uint32(CalDay)) < .45;
 case EGag::Hat: return Day >= 4 && int32(STH::Hash(K, uint32(CalDay / 7) + 101u) % 7u) == CalDay % 7;
 default: return false;
 }
}

bool S47TownHumour::HourOf(EGag Gag, double Hour)
{
 switch (Gag)
 {
 case EGag::Flamingo: return Hour >= 6.5 && Hour < 21.5;
 case EGag::Flat: return Hour >= 7.65 && Hour < 14.5;
 case EGag::Kite: return Hour >= 15.0 && Hour < 19.17;
 case EGag::Jukebox: return Hour >= 7.0 && Hour < 20.5;
 case EGag::Hat: return Hour >= 13.0 && Hour < 16.85;
 default: return false;
 }
}

int32 S47TownHumour::FlamingoSpot(int32 Seed, int32 CalDay, int32 Count)
{
 if (Count <= 0) return INDEX_NONE;
 if (Count == 1) return 0;
 // from the first day's yard, each day one to Count-1 yards on round the list: never the same yard two days running
 const uint32 K = uint32(Seed) * 0x68e31da4u;
 int32 Pick = int32(STH::Hash(K, 0x51u) % uint32(Count));
 for (int32 D = 1; D <= CalDay; ++D) Pick = (Pick + 1 + int32(STH::Hash(K, uint32(D) * 0x1b56c4e9u) % uint32(Count - 1))) % Count;
 return Pick;
}

FVector S47TownHumour::KiteAt(double T, double DirX, double DirZ)
{
 // thirty metres of string at about fifty degrees, climbing and dropping a little, wandering either side of the wind
 FVector2D Way(DirX, DirZ); Way = Way.GetSafeNormal(); if (Way.IsNearlyZero()) Way = FVector2D(.6, -.8);
 const double El = FMath::DegreesToRadians(48 + 7 * FMath::Sin(T * .6) + 3 * FMath::Sin(T * 1.7 + 1));
 const double Az = FMath::DegreesToRadians(6 * FMath::Sin(T * .45));
 const FVector2D D(Way.X * FMath::Cos(Az) - Way.Y * FMath::Sin(Az), Way.X * FMath::Sin(Az) + Way.Y * FMath::Cos(Az));
 constexpr double Len = 30;
 return FVector(D.X * Len * FMath::Cos(El), 1.0 + Len * FMath::Sin(El), D.Y * Len * FMath::Cos(El));
}

bool S47TownHumour::FlatNow() { return STH::S.Ft.bOn; }

// ---------------------------------------------------------------- in play

void S47TownHumour::Reset(US47Main* M)
{
 for (const TWeakObjectPtr<UStaticMeshComponent>& P : STH::S.Fl.P) STH::Show(P.Get(), false);
 STH::S.Fl.bShown = false; STH::S.Fl.Day = INT32_MIN;
 STH::FlatOff(M);
 STH::KiteHide();
 STH::S.Jk.T = -1; STH::S.Ht.T = -1;
 STH::S.bShown = false;
}

void S47TownHumour::Step(US47Main* M, double Dt)
{
 const bool bPlay = On() && M && M->IsFreeform() && M->Mode == US47Main::EMode::Play && M->Player && M->Web && M->Freeform && M->Freeform->Active();
 if (!bPlay) { if (STH::S.bShown) Reset(M); return; }
 if (M->bPausedByMenu || M->ModalOpen() || !FMath::IsFinite(Dt) || Dt <= 0) return;
 if (!STH::Build(M)) return;
 STH::S.bShown = true;
 for (double& F : STH::S.Force) F = FMath::Max(0.0, F - Dt);
 FS47FreeformSession& F = *M->Freeform;
 const double Clock = F.Clock();
 const int32 CalDay = FMath::FloorToInt(Clock / 86400.), Day = F.Day();
 const int32 WeekDay = int32(F.DateOfDay(CalDay + 1).GetDayOfWeek());
 const double Hour = FMath::Fmod(Clock, 86400.) / 3600.;
 const STH::FEye E = STH::EyeOf(M);
 STH::FlamingoStep(M, E, Day, CalDay, WeekDay, Hour, Dt);
 STH::FlatStep(M, E, Day, CalDay, WeekDay, Hour, Dt);
 STH::KiteStep(M, E, Day, CalDay, WeekDay, Hour, Dt);
 if (!F.Held())
 {
  STH::JukeStep(M, Day, CalDay, WeekDay, Hour, Dt);
  STH::HatStep(M, E, Day, CalDay, WeekDay, Hour, Dt);
 }
}

// ---------------------------------------------------------------- F10

FString S47TownHumour::DevState(US47Main* M)
{
 if (!M || !M->Freeform) return TEXT("town humour: Freeform only");
 const FS47FreeformSession& F = *M->Freeform;
 const double Clock = F.Clock();
 const int32 CalDay = FMath::FloorToInt(Clock / 86400.), Day = F.Day();
 const int32 WeekDay = int32(F.DateOfDay(CalDay + 1).GetDayOfWeek());
 const STH::FState& St = STH::S;
 static const TCHAR* const Names[] = { TEXT("flamingo"), TEXT("flat"), TEXT("kite"), TEXT("jukebox"), TEXT("hat") };
 FString Today;
 for (int32 G = 0; G < STH::GagCount; ++G) if (DayOf(EGag(G), F.Seed(), Day, CalDay, WeekDay)) Today += FString::Printf(TEXT("%s%s"), Today.IsEmpty() ? TEXT("") : TEXT(", "), Names[G]);
 return FString::Printf(TEXT("town humour %s; today (day %d): %s; flamingo %s at %s; flat %s; kite %s; jukebox %s; hat %s"), On() ? TEXT("on") : TEXT("off"), Day,
  Today.IsEmpty() ? TEXT("nothing") : *Today, St.Fl.bShown ? TEXT("out") : TEXT("in"), St.Fl.Spot == INDEX_NONE ? TEXT("-") : STH::Yards[St.Fl.Spot].Id,
  St.Ft.bOn ? TEXT("on") : TEXT("no"), St.Kt.bShown ? TEXT("up") : TEXT("down"), St.Jk.DoneDay == CalDay ? TEXT("done today") : TEXT("not yet"), St.Ht.DoneDay == CalDay ? TEXT("done today") : TEXT("not yet"));
}

bool S47TownHumour::DevStart(US47Main* M, EGag Gag, FString& Why)
{
 if (!On()) { Why = TEXT("s47.town.Humour is 0"); return false; }
 if (!M || !M->IsFreeform() || !M->Freeform || !M->Player || !M->Web || !STH::Build(M)) { Why = TEXT("Freeform only"); return false; }
 const int32 CalDay = FMath::FloorToInt(M->Freeform->Clock() / 86400.);
 STH::S.Force[int32(Gag)] = 90;
 switch (Gag)
 {
 case EGag::Flamingo: Why = TEXT("the flamingo in today's yard for a minute and a half, whatever the hour (F10)"); return true;
 case EGag::Flat:
  if (!(M->TownLayer && M->TownLayer->Town && M->TownLayer->Town->CarObject().Shown())) { Why = TEXT("the patrol car is not at the substation now"); return false; }
  Why = TEXT("the patrol car down on a flat at the substation, the spare and the jack out"); return true;
 case EGag::Kite: Why = TEXT("the saucer kite over the trailer park (look north-west from the diner's lot)"); return true;
 case EGag::Jukebox: STH::S.Jk.DoneDay = CalDay - 1; Why = TEXT("inside the Mesa, near the counter: the cook and the jukebox"); return true;
 case EGag::Hat: STH::S.Ht.DoneDay = CalDay - 1; Why = TEXT("in Caliche, outside: the dog runs off with the souvenir man's hat (the rigged dog only)"); return true;
 default: Why = TEXT("no such thing"); return false;
 }
}

bool S47TownHumour::SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s town humour: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bCond; };
 // never at night: every gag's hours inside 06:30 to 21:30
 bool bDay = true;
 for (int32 G = 0; G < STH::GagCount; ++G) for (double H = 0; H < 24; H += .25) if (HourOf(EGag(G), H)) bDay &= H >= 6.5 && H < 21.5;
 Check(bDay && HourOf(EGag::Kite, 16) && !HourOf(EGag::Kite, 20) && HourOf(EGag::Flat, 9) && !HourOf(EGag::Flat, 16) && !HourOf(EGag::Hat, 22), TEXT("none of them before 06:30 or after 21:30"));
 // how often over sixty days: the flamingo every day from day 2, a flat about one weekday a week, the kite and the jukebox some days, the hat about weekly
 int32 Fl = 0, Ft = 0, Kt = 0, Jk = 0, Ht = 0; bool bWeekdays = true, bFirst = true;
 for (int32 CalDay = 0; CalDay < 60; ++CalDay)
 {
  const int32 Day = CalDay + 1, WeekDay = (CalDay + 0) % 7;
  Fl += DayOf(EGag::Flamingo, 77, Day, CalDay, WeekDay); Kt += DayOf(EGag::Kite, 77, Day, CalDay, WeekDay); Jk += DayOf(EGag::Jukebox, 77, Day, CalDay, WeekDay); Ht += DayOf(EGag::Hat, 77, Day, CalDay, WeekDay);
  const bool bFlat = DayOf(EGag::Flat, 77, Day, CalDay, WeekDay); Ft += bFlat; bWeekdays &= !bFlat || WeekDay <= 4;
  if (Day < 2) bFirst &= !DayOf(EGag::Flamingo, 77, Day, CalDay, WeekDay) && !DayOf(EGag::Kite, 77, Day, CalDay, WeekDay) && !DayOf(EGag::Jukebox, 77, Day, CalDay, WeekDay);
  if (Day < 4) bFirst &= !DayOf(EGag::Hat, 77, Day, CalDay, WeekDay) && (Day >= 3 || !bFlat);
 }
 Check(Fl == 59 && Ft >= 1 && Ft <= 9 && bWeekdays && Kt > 12 && Kt < 38 && Jk > 14 && Jk < 42 && Ht >= 3 && Ht <= 10 && bFirst,
  FString::Printf(TEXT("over sixty days: flamingo %d, flats %d (weekdays only), kite %d, jukebox %d, hat %d; nothing on the first day"), Fl, Ft, Kt, Jk, Ht));
 // the flamingo never stands in the same yard two days running, and goes round them all
 bool bMoves = true; TSet<int32> Seen;
 for (int32 CalDay = 1; CalDay < 80; ++CalDay) { const int32 A = FlamingoSpot(9, CalDay - 1, 8), B = FlamingoSpot(9, CalDay, 8); bMoves &= A != B && B >= 0 && B < 8; Seen.Add(B); }
 Check(bMoves && Seen.Num() >= 6 && FlamingoSpot(9, 3, 0) == INDEX_NONE && FlamingoSpot(9, 3, 1) == 0, FString::Printf(TEXT("the flamingo moves every day (%d of 8 yards in 80 days)"), Seen.Num()));
 // the kite: high over the court downwind of the kid, never under the ground or far off the string's length
 bool bKite = true;
 for (double T = 0; T < 60; T += .5)
 {
  const FVector K = KiteAt(T, 1, 0);
  bKite &= K.Y > 18 && K.Y < 30 && K.X > 15 && FMath::Abs(K.Z) < 6 && FMath::Abs(FVector(K.X, K.Y - 1, K.Z).Size() - 30) < .01;
 }
 Check(bKite, TEXT("the kite flies 18 to 30 m up on thirty metres of string, downwind of the kid"));
 Check(STH::CVarHumour.GetValueOnGameThread() == 0 || STH::CVarHumour.GetValueOnGameThread() == 1, TEXT("s47.town.Humour is 0 or 1"));
 return bOk;
}
