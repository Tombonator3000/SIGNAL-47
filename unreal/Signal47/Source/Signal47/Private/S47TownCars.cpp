#include "S47TownCars.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Props.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Town.h"
#include "S47TownDay.h"
#include "S47TownLayer.h"
#include "S47Townsfolk.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WildLife.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownCars, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47TownCarsLocal
{
 using FSpot = S47TownCars::FSpot;
 using FCar = S47TownCars::FCar;
 constexpr int32 CarCount = S47TownCars::CarCount;
 // ---- THE TABLES (three-space metres; town.json's yaw: 90 on the east kerb faces north with the lane, 270 on the west kerb south) ----
 // The six of town.json first (their own places, trusted), then the kerbs and the third bay, checked in the running world (Usable).
 enum ESpot : int32 { Diner1, Diner2, Gas, Laundry, Street, EarlYard, Diner3, Radio, GasKerb, H05Kerb, H06Kerb, H07Kerb, H04Kerb, TrailerKerb, SpotCount };
 const TArray<FSpot> SpotTable = {
  { TEXT("diner1"), 7986.2, 1990.4, 180, true }, { TEXT("diner2"), 7986.2, 1993.4, 180, true }, { TEXT("gas"), 8013.0, 2063.0, 0, true },
  { TEXT("laundry"), 7991.6, 2158.0, 0, true }, { TEXT("street"), 8006.6, 2122.0, 90, true }, { TEXT("earlYard"), 8027.0, 2194.6, 180, true },
  // the Mesa's third bay, beside the two
  { TEXT("diner3"), 7986.2, 1996.4, 180, false },
  // the east kerb (as the wagon's): by 1420, by the souvenir shop, in front of H05 and H06
  { TEXT("radio"), 8006.6, 2040.0, 90, false }, { TEXT("gasKerb"), 8006.6, 2072.0, 90, false }, { TEXT("h05Kerb"), 8006.6, 2104.0, 90, false },
  { TEXT("h06Kerb"), 8006.6, 2201.0, 90, false },
  // the west kerb, south of the laundromat: in front of H07, H04 and the trailer
  { TEXT("h07Kerb"), 7993.4, 2224.0, 270, false }, { TEXT("h04Kerb"), 7993.4, 2242.0, 270, false }, { TEXT("trailerKerb"), 7993.4, 2256.0, 270, false },
 };
 // In the order they are given their places (the first has the first pick of a kind).
 const TArray<FCar> CarTable = {
  { TEXT("gasPickup"), TEXT("attendant"), TEXT("gas"), TEXT("gas"), TEXT("gasKerb") },
  { TEXT("earlPickup"), TEXT("earl"), TEXT("earlYard"), TEXT("earlYard"), TEXT("h06Kerb") },
  { TEXT("streetWagon"), TEXT("mesa_waitress"), TEXT("street"), TEXT("street"), TEXT("h05Kerb") },
  { TEXT("laundryPickup"), TEXT("bench_woman"), TEXT("laundry"), TEXT("h07Kerb"), nullptr },
  { TEXT("dinerCar2"), TEXT("cook"), TEXT("diner2"), TEXT("h04Kerb"), nullptr },
  { TEXT("dinerCar1"), TEXT("regular"), TEXT("diner1"), TEXT("trailerKerb"), nullptr },
 };
 const int32 DinerBays[3] = { Diner1, Diner2, Diner3 };
 // The dogs' places in Caliche (FS47Animals DogHomes, road-local): no car on them.
 const FVector2D DogsRoad[2] = { FVector2D(16, 2141), FVector2D(-11, 2231) };
 constexpr double RoadX = 8000, LaneEdge = 4.85, FootL = 5.3, FootW = 2.25;

 int32 SpotIndex(const TCHAR* Id)
 {
  if (!Id) return INDEX_NONE;
  for (int32 I = 0; I < SpotTable.Num(); ++I) if (FCString::Strcmp(SpotTable[I].Id, Id) == 0) return I;
  return INDEX_NONE;
 }
 uint32 Hash(uint32 A, uint32 B) { uint32 H = A * 0x9e3779b1u ^ (B + 0x7f4a7c15u) * 0x85ebca6bu; H ^= H >> 15; H *= 0x2c1b3c6du; H ^= H >> 12; return H; }
 double Unit(uint32 A, uint32 B) { return double(Hash(A, B) & 0xffffff) / double(0xffffff); }

 // ---- the owners' days ----
 enum class EPlace : uint8 { None, Home, Diner, Radio, Bench, Gas };
 EPlace PlaceCode(const FString& Place)
 {
  if (Place == TEXT("home")) return EPlace::Home;
  if (Place == TEXT("diner")) return EPlace::Diner;
  if (Place == TEXT("radio")) return EPlace::Radio;
  if (Place == TEXT("bench")) return EPlace::Bench;
  if (Place == TEXT("gas")) return EPlace::Gas;
  return EPlace::None;
 }
 // bAwake: a home row they are up in (S47TownDay::HomeAwake, the lamp lit), not asleep in the house.
 struct FRowC { double From = 0, To = 0; EPlace Place = EPlace::None; bool bAwake = false; };
 struct FPlanC { TArray<FRowC> Rows; S47TownCars::FDay Day; };
 void BuildPlans(int32 Seed, int32 Day, int32 WeekDay, FPlanC (&Out)[CarCount])
 {
  for (int32 C = 0; C < CarCount; ++C)
  {
   FPlanC& P = Out[C];
   P.Rows.Reset();
   for (const S47TownDay::FRow& R : S47TownDay::Plan(Seed, Day, WeekDay, CarTable[C].Who))
    P.Rows.Add({ R.From, R.To, PlaceCode(S47TownDay::PlaceOf(R.Spot)), S47TownDay::HomeAwake(R.Spot) });
   P.Day = S47TownCars::DayOf(Seed, Day, C);
  }
 }
 const FRowC* RowIn(const FPlanC& P, double Hour)
 {
  for (const FRowC& R : P.Rows) if (Hour >= R.From && Hour < R.To) return &R;
  return nullptr;
 }
 // The spots a car may take now, best first (none: it is not in town).
 int32 Candidates(int32 C, const FPlanC& P, double Hour, int32 (&Out)[4])
 {
  int32 N = 0;
  const auto Push = [&Out, &N](int32 S) { if (S != INDEX_NONE && N < 4) { for (int32 I = 0; I < N; ++I) if (Out[I] == S) return; Out[N++] = S; } };
  const FCar& Car = CarTable[C];
  const int32 H0 = SpotIndex(Car.Home0), H1 = SpotIndex(Car.Home1);
  const int32 Pick = P.Day.Home == 1 && H1 != INDEX_NONE ? H1 : H0, Other = Pick == H0 ? H1 : H0;
  const FRowC* Row = C == 0 ? nullptr : RowIn(P, Hour);
  const EPlace Where = C == 0 ? EPlace::Gas : Row ? Row->Place : EPlace::None;
  switch (Where)
  {
  case EPlace::Gas: Push(Pick); Push(Other); break;
  case EPlace::Home:
   // an errand out of town in the hours they would be up at home (never while they sleep in the house, the lamp out: the car stays)
   if (Row && Row->bAwake && P.Day.AwayFrom >= 0 && Hour >= P.Day.AwayFrom && Hour < P.Day.AwayTo) break;
   Push(Pick); Push(Other); break;
  case EPlace::Diner:
  {
   // the waitress on a night she walks to the counter (WaitressDrives): her car stays at home (before noon it is last night's walk)
   if (!(Hour < 12 ? P.Day.bDroveLastNight : P.Day.bDrivesTonight)) { Push(Pick); Push(Other); break; }
   const int32 Order[3] = { P.Day.DinerOrder / 100 % 10, P.Day.DinerOrder / 10 % 10, P.Day.DinerOrder % 10 };
   for (const int32 O : Order) if (O >= 0 && O < 3) Push(DinerBays[O]);
   break;
  }
  case EPlace::Radio: Push(Radio); Push(Pick); break;
  case EPlace::Bench: Push(Laundry); Push(Pick); break;
  default: break;
  }
  return N;
 }
 void WantCore(const FPlanC (&Plans)[CarCount], double Hour, TFunctionRef<bool(int32)> Usable, TFunctionRef<bool(int32)> Gone, TFunctionRef<int32(int32)> Current, int32 (&Out)[CarCount])
 {
  bool Taken[SpotCount] = {};
  int32 Cand[CarCount][4]; int32 N[CarCount];
  for (int32 C = 0; C < CarCount; ++C)
  {
   Out[C] = INDEX_NONE;
   N[C] = Gone(C) ? 0 : Candidates(C, Plans[C], Hour, Cand[C]);
   // the usable ones only
   int32 K = 0;
   for (int32 I = 0; I < N[C]; ++I) if (Usable(Cand[C][I])) Cand[C][K++] = Cand[C][I];
   N[C] = K;
  }
  // a car already at a spot of the kind it wants keeps it
  for (int32 C = 0; C < CarCount; ++C)
  {
   const int32 Cur = Current(C);
   for (int32 I = 0; I < N[C]; ++I) if (Cand[C][I] == Cur && Cur >= 0 && Cur < SpotCount && !Taken[Cur]) { Out[C] = Cur; Taken[Cur] = true; break; }
  }
  for (int32 C = 0; C < CarCount; ++C)
  {
   if (Out[C] != INDEX_NONE) continue;
   for (int32 I = 0; I < N[C]; ++I) if (!Taken[Cand[C][I]]) { Out[C] = Cand[C][I]; Taken[Out[C]] = true; break; }
  }
 }

 // ---- the running game ----
 struct FCarRt
 {
  TWeakObjectPtr<UStaticMeshComponent> C;
  int32 Node = -1, Parent = -1;
  FTransform Rel0 = FTransform::Identity;
  FVector P0 = FVector::ZeroVector, S0 = FVector::OneVector;
  FQuat Q0 = FQuat::Identity;
  // the three-space height it stood at on its own place when the world was found (town.json's, grounded by AS47Props)
  double Y0 = 0;
  FS47Rect Rect0;
  bool bRect = false, bShown = true, bTold = false;
  int32 Own = INDEX_NONE, Cur = INDEX_NONE;
  IS47DriveArea* Legs[2] = { nullptr, nullptr };
  int32 Obs[2] = { INDEX_NONE, INDEX_NONE };
 };
 struct FState
 {
  TWeakObjectPtr<AS47Web> Web;
  bool bReady = false, bMoved = false, bPlants = false;
  int32 PlantTries = 0, PlantsHidden = 0;
  FCarRt Cars[CarCount];
  int8 Usable[SpotCount];
  double GroundY[SpotCount];
  FPlanC Plans[CarCount];
  int32 PlanDay = INT32_MIN, PlanSeed = 0;
  double Tick = 0, LastClock = -1;
  int32 Moves = 0;
 };
 FState S;

 // The box a spot's car stands on, three-space x and z (the biggest of the six, a C10, turned as it stands).
 FBox2D Footprint(const FSpot& Sp, double Grow)
 {
  const double Y = FMath::DegreesToRadians(Sp.Yaw), C = FMath::Abs(FMath::Cos(Y)), Sn = FMath::Abs(FMath::Sin(Y));
  const double Hx = (FootL * C + FootW * Sn) * .5 + Grow, Hz = (FootL * Sn + FootW * C) * .5 + Grow;
  return FBox2D(FVector2D(Sp.X - Hx, Sp.Z - Hz), FVector2D(Sp.X + Hx, Sp.Z + Hz));
 }
 bool IsCarRect(const FS47Rect& R)
 {
  for (const FCar& Car : CarTable) if (R.Id == FString(TEXT("prop:")) + Car.Prop) return true;
  return false;
 }
 // Checked once a world: a kerb or a bay that is not a car's own place must be clear of what is there.
 bool CheckSpot(US47Main* M, int32 I, FString& Why)
 {
  const FSpot& Sp = SpotTable[I];
  if (Sp.bOwn) return true;
  const FBox2D Box = Footprint(Sp, .3);
  if (FMath::Min(FMath::Abs(Box.Min.X - RoadX), FMath::Abs(Box.Max.X - RoadX)) < LaneEdge || (Box.Min.X < RoadX && Box.Max.X > RoadX)) { Why = TEXT("on the lane"); return false; }
  for (const TCHAR* Walk : { TEXT("diner"), TEXT("road") })
   for (const FS47Rect& R : M->Web->CollidersMutable(Walk))
   {
    if (!R.bEnabled || IsCarRect(R) || S47OpenLand::IsBoundaryLine(R.MinX, R.MaxX, R.MinZ, R.MaxZ)) continue;
    if (R.MaxX - R.MinX > 400 || R.MaxZ - R.MinZ > 400) continue; // (an area's own bounds)
    if (Box.Min.X < R.MaxX && Box.Max.X > R.MinX && Box.Min.Y < R.MaxZ && Box.Max.Y > R.MinZ) { Why = FString::Printf(TEXT("in %s's collider (%s)"), Walk, *R.Id); return false; }
   }
  if (S47TownDay::InTheWay(Box, .8, M->Web.Get())) { Why = TEXT("on a path or a spot of the town's people"); return false; }
  for (const FVector2D& D : DogsRoad) if (FVector2D::Distance(FVector2D(Sp.X - RoadX, Sp.Z), D) < 4.5) { Why = TEXT("on a dog's place"); return false; }
  if (const FS47EventPlaces* Places = M->Freeform ? M->Freeform->EventPlaces.Get() : nullptr)
   for (const FS47EventPlace& P : Places->All())
   {
    if (!P.HasAny(ES47PlaceTrait::Town | ES47PlaceTrait::Lot)) continue;
    for (const FVector2D At : { FVector2D(P.X + RoadX, P.Z), FVector2D(P.EntryX + RoadX, P.EntryZ) })
     if (Box.ExpandBy(FVector2D(2.5, 2.5)).IsInside(At)) { Why = FString::Printf(TEXT("on the event place %s"), *P.Id); return false; }
   }
  for (int32 J = 0; J < SpotTable.Num(); ++J)
   if (J != I && Footprint(SpotTable[J], .2).Intersect(Footprint(Sp, .2))) { Why = FString::Printf(TEXT("on the spot %s"), SpotTable[J].Id); return false; }
  return true;
 }
 // The ground a spot's car stands on: the land's surface there, the drawn ground under it (traced, the cars out of it).
 double Ground(US47Main* M, const FSpot& Sp)
 {
  AS47Web* W = M->Web.Get();
  FVector O(RoadX, 0, 0);
  if (const FS47Obj G = W->Obj(TEXT("world.town.group"))) O = G.WorldPosition();
  const double Y = O.Y + S47RoadTerrain::SurfaceY(Sp.X - O.X, Sp.Z - O.Z);
  if (UWorld* World = W->GetWorld())
  {
   FCollisionQueryParams Query(SCENE_QUERY_STAT(S47TownCarsGround), false);
   for (const FCarRt& R : S.Cars) if (const UStaticMeshComponent* C = R.C.Get()) Query.AddIgnoredComponent(C);
   FHitResult Hit;
   if (World->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(Sp.X, Y + 2.5, Sp.Z)), S47Three::ToUE(FVector(Sp.X, Y - 4, Sp.Z)), ECC_Visibility, Query))
   {
    const double Hy = S47Three::ToThree(Hit.ImpactPoint).Y;
    if (FMath::Abs(Hy - Y) < 1.2) return Hy;
   }
  }
  return Y;
 }
 // The ground of one of the cars' own places (the Mesa's two are taken by the other diner cars too): as high as its owner's car stands
 // there, so another car taking it stands on the lot, not under it; traced as the kerbs are if that car never came.
 double OwnGround(US47Main* M, int32 I)
 {
  for (const FCarRt& R : S.Cars) if (R.Own == I && R.C.IsValid()) return R.Y0;
  return Ground(M, SpotTable[I]);
 }
 void FindObstacles(US47Main* M, FCarRt& R)
 {
  if (!M->World || !R.bRect) return;
  const TCHAR* LegIds[2] = { TEXT("road"), TEXT("roswell") };
  for (int32 L = 0; L < 2; ++L)
  {
   IS47DriveArea* A = M->World->LegArea(LegIds[L]);
   if (A == R.Legs[L]) continue;
   R.Legs[L] = A; R.Obs[L] = INDEX_NONE;
   if (!A) continue;
   R.Obs[L] = A->Obstacles.IndexOfByPredicate([&R](const FS47Obstacle& O)
   { return !O.bCircle && FMath::Abs(O.MinX - R.Rect0.MinX) < .01 && FMath::Abs(O.MaxX - R.Rect0.MaxX) < .01 && FMath::Abs(O.MinZ - R.Rect0.MinZ) < .01 && FMath::Abs(O.MaxZ - R.Rect0.MaxZ) < .01; });
  }
 }
 void SetWay(US47Main* M, FCarRt& R, int32 CarIndex, const FS47Rect& Rect, bool bOn)
 {
  // the walk's collider and the truck's obstacle, where it stands now (a car that is gone is out of the way of both)
  const FString Id = FString(TEXT("prop:")) + CarTable[CarIndex].Prop;
  for (const TCHAR* Walk : { TEXT("diner"), TEXT("road") })
   for (FS47Rect& W : M->Web->CollidersMutable(Walk))
    if (W.Id == Id) { W.MinX = Rect.MinX; W.MaxX = Rect.MaxX; W.MinZ = Rect.MinZ; W.MaxZ = Rect.MaxZ; W.bEnabled = bOn; }
  FindObstacles(M, R);
  for (int32 L = 0; L < 2; ++L)
  {
   IS47DriveArea* A = R.Legs[L];
   if (A && A->Obstacles.IsValidIndex(R.Obs[L])) A->Obstacles[R.Obs[L]] = bOn ? FS47Obstacle::Box(Rect.MinX, Rect.MaxX, Rect.MinZ, Rect.MaxZ) : FS47Obstacle::Box(1e9, 1e9, 1e9, 1e9);
  }
 }
 void ShowCar(US47Main* M, FCarRt& R, bool bOn)
 {
  UStaticMeshComponent* C = R.C.Get();
  if (!C) return;
  if (R.Node >= 0) M->Web->SetVisible(R.Node, bOn); else C->SetVisibility(bOn);
  // (hidden, nothing stands on it: not the floor, the eye or the use trace)
  C->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
  R.bShown = bOn;
 }
 // Stood at spot I (its own place: exactly as town.json put it), shown; or gone.
 void Place(US47Main* M, int32 CarIndex, int32 I)
 {
  FCarRt& R = S.Cars[CarIndex];
  UStaticMeshComponent* C = R.C.Get();
  AS47Web* W = M->Web.Get();
  if (!C || !W) return;
  if (I == INDEX_NONE) { ShowCar(M, R, false); SetWay(M, R, CarIndex, R.Rect0, false); R.Cur = INDEX_NONE; S.bMoved = true; ++S.Moves; return; }
  if (I == R.Own)
  {
   if (R.Node >= 0) W->SetLocal(R.Node, R.P0, R.Q0, R.S0);
   C->SetRelativeTransform(R.Rel0);
  }
  else
  {
   const FSpot& Sp = SpotTable[I];
   const FVector Th(Sp.X, S.GroundY[I], Sp.Z);
   const FQuat Yaw = S47Three::Euler(0, FMath::DegreesToRadians(Sp.Yaw), 0);
   double E[16]; S47Three::Compose(Th, Yaw, FVector::OneVector, E);
   const FTransform Want = S47Three::MatToUE(E);
   if (R.Node >= 0 && R.Parent >= 0)
   {
    const FTransform ParentT = W->NodeWorldThree(R.Parent);
    W->SetLocal(R.Node, ParentT.InverseTransformPosition(Th), ParentT.GetRotation().Inverse() * Yaw, R.S0);
   }
   // (where the node and the component disagree on the frame, the component is put where it must stand)
   if (!C->GetComponentLocation().Equals(Want.GetLocation(), 2.) || !C->GetComponentQuat().Equals(Want.GetRotation(), 1e-3))
   {
    C->SetWorldTransform(Want);
    if (!R.bTold) { R.bTold = true; UE_LOG(LogS47TownCars, Display, TEXT("S47: town cars: %s placed by its component (its node's frame differs)"), CarTable[CarIndex].Prop); }
   }
  }
  FS47Rect Rect = R.Rect0;
  if (I != R.Own && C->GetStaticMesh())
  {
   const FBox B = C->GetStaticMesh()->GetBoundingBox().TransformBy(C->GetComponentTransform());
   Rect.MinX = B.Min.X / 100. + .05; Rect.MaxX = B.Max.X / 100. - .05; Rect.MinZ = B.Min.Y / 100. + .05; Rect.MaxZ = B.Max.Y / 100. - .05;
  }
  ShowCar(M, R, true);
  SetWay(M, R, CarIndex, Rect, true);
  if (I != R.Cur) { S.bMoved |= I != R.Own; ++S.Moves; }
  R.Cur = I;
 }
 // A world whose props never came (-S47PropsOff): looked for a while, then left as it is.
 TWeakObjectPtr<AS47Web> TriedWeb;
 int32 Tries = 0;
 bool Ready(US47Main* M)
 {
  AS47Web* W = M->Web.Get();
  if (S.bReady && S.Web.Get() == W) return true;
  if (TriedWeb.Get() != W) { TriedWeb = W; Tries = 0; }
  if (++Tries > 120) return false;
  S = FState();
  S.Web = W;
  for (int32 I = 0; I < SpotCount; ++I) { S.Usable[I] = -1; S.GroundY[I] = 0; }
  int32 Found = 0;
  for (int32 C = 0; C < CarCount; ++C)
  {
   FCarRt& R = S.Cars[C];
   UStaticMeshComponent* Comp = AS47Props::PlacedMesh(CarTable[C].Prop);
   R.Own = SpotIndex(CarTable[C].Own); R.Cur = R.Own;
   if (!Comp) continue;
   R.C = Comp; R.Node = AS47Props::PlacedNode(CarTable[C].Prop);
   if (const FS47WebNode* N = W->Node(R.Node)) { R.Parent = N->Parent; R.P0 = N->P; R.Q0 = N->Q; R.S0 = N->S; }
   R.Rel0 = Comp->GetRelativeTransform();
   R.Y0 = S47Three::ToThree(Comp->GetComponentLocation()).Y;
   const FString Id = FString(TEXT("prop:")) + CarTable[C].Prop;
   for (const FS47Rect& Rc : W->CollidersMutable(TEXT("diner"))) if (Rc.Id == Id) { R.Rect0 = Rc; R.bRect = true; break; }
   ++Found;
  }
  // (the props not placed yet: asked again next time)
  S.bReady = Found > 0;
  if (S.bReady) UE_LOG(LogS47TownCars, Display, TEXT("S47: town cars: %d of %d of town.json's cars found"), Found, CarCount);
  return S.bReady;
 }
 bool UsableSpot(US47Main* M, int32 I)
 {
  if (I < 0 || I >= SpotCount) return false;
  if (S.Usable[I] < 0)
  {
   FString Why;
   const bool bOk = CheckSpot(M, I, Why);
   S.Usable[I] = bOk ? 1 : 0;
   // (every usable spot's: another car than its owner's stands on an own place at this height, Place)
   if (bOk) S.GroundY[I] = SpotTable[I].bOwn ? OwnGround(M, I) : Ground(M, SpotTable[I]);
   UE_LOG(LogS47TownCars, Display, TEXT("S47: town cars: spot %s %s%s"), SpotTable[I].Id, bOk ? TEXT("usable") : TEXT("left out: "), *Why);
  }
  return S.Usable[I] > 0;
 }
 // The plants on the kerbs and the bay a car may stand on: shrunk to nothing, never removed (as S47CalicheNewHomes does).
 void HidePlants(US47Main* M)
 {
  if (S.bPlants) return;
  AS47Web* W = M->Web.Get();
  TArray<FBox2D> Under;
  for (int32 I = 0; I < SpotCount; ++I) if (!SpotTable[I].bOwn && S.Usable[I] > 0) Under.Add(Footprint(SpotTable[I], .4));
  TArray<UInstancedStaticMeshComponent*> All; W->GetComponents<UInstancedStaticMeshComponent>(All);
  int32 Kinds = 0;
  for (UInstancedStaticMeshComponent* C : All)
  {
   const FString Name = C ? C->GetName() : FString();
   if (!C || !(Name.StartsWith(TEXT("Nature_")) || Name.StartsWith(TEXT("RouteNature_")))) continue;
   ++Kinds; bool bAny = false;
   for (int32 I = 0; I < C->GetInstanceCount(); ++I)
   {
    FTransform T; if (!C->GetInstanceTransform(I, T, true)) continue;
    const FVector2D At(T.GetLocation().X / 100., T.GetLocation().Y / 100.);
    if (!Under.ContainsByPredicate([&At](const FBox2D& B) { return B.IsInside(At); })) continue;
    if (T.GetScale3D().GetMax() < .001) continue;
    T.SetScale3D(FVector(.0001)); C->UpdateInstanceTransform(I, T, true, false, true); bAny = true; ++S.PlantsHidden;
   }
   if (bAny) { C->MarkRenderStateDirty(); if (auto* Tree = Cast<UHierarchicalInstancedStaticMeshComponent>(C)) Tree->BuildTreeIfOutdated(false, true); }
  }
  S.bPlants = Kinds > 0 || ++S.PlantTries > 30;
  if (S.bPlants) UE_LOG(LogS47TownCars, Display, TEXT("S47: town cars: %d plants on the kerbs shrunk away"), S.PlantsHidden);
 }
}
namespace STC = S47TownCarsLocal;

// ---------------------------------------------------------------- the tables and the pure day

const TArray<S47TownCars::FSpot>& S47TownCars::Spots() { return STC::SpotTable; }
const TArray<S47TownCars::FCar>& S47TownCars::Cars() { return STC::CarTable; }

FString S47TownCars::PlaceAt(int32 Seed, int32 Day, int32 WeekDay, const FString& Who, double Hour)
{
 return S47TownDay::PlaceOf(S47TownDay::SpotIn(S47TownDay::Plan(Seed, Day, WeekDay, Who), Hour));
}

S47TownCars::FDay S47TownCars::DayOf(int32 Seed, int32 Day, int32 CarIndex)
{
 FDay D;
 const uint32 K = uint32(Seed) * 31u + uint32(CarIndex) * 0x51u;
 D.Home = STC::Unit(K, uint32(Day) * 3u + 1u) < .4 ? 1 : 0;
 static const int32 Orders[6] = { 12, 21, 102, 120, 201, 210 };
 // (the bays' order is the town's, the same for every car on the day)
 D.DinerOrder = Orders[int32(STC::Hash(uint32(Seed), uint32(Day) * 7u + 3u) % 6u)];
 // now and then a few hours out of town in the middle of their day at home (never the attendant: the station is never left)
 if (CarIndex > 0 && STC::Unit(K, uint32(Day) * 3u + 2u) < .18)
 {
  D.AwayFrom = 9 + int32(STC::Hash(K, uint32(Day) * 5u) % 5u);
  D.AwayTo = D.AwayFrom + 3 + int32(STC::Hash(K, uint32(Day) * 5u + 1u) % 3u);
 }
 // the night counter's car: on her walk nights it stays at home (the draws above are as they were)
 if (STC::CarTable.IsValidIndex(CarIndex) && FCString::Strcmp(STC::CarTable[CarIndex].Who, TEXT("mesa_waitress")) == 0)
 {
  D.bDroveLastNight = WaitressDrives(Seed, Day - 1);
  D.bDrivesTonight = WaitressDrives(Seed, Day);
 }
 return D;
}

bool S47TownCars::WaitressDrives(int32 Seed, int32 Night)
{
 // (S47CalicheNewHomes' draw for her yard car as it was written there: the same nights)
 return STC::Unit(uint32(Seed) ^ 0x434152u, uint32(Night + 1000)) < .67;
}

void S47TownCars::Want(int32 Seed, int32 Day, int32 WeekDay, double Hour, TFunctionRef<bool(int32)> Usable, TFunctionRef<bool(int32)> Gone,
 TFunctionRef<int32(int32)> Current, int32 (&Out)[CarCount])
{
 STC::FPlanC Plans[CarCount];
 STC::BuildPlans(Seed, Day, WeekDay, Plans);
 STC::WantCore(Plans, Hour, Usable, Gone, Current, Out);
}

// ---------------------------------------------------------------- in play

void S47TownCars::Restore(US47Main* M)
{
 STC::FState& St = STC::S;
 if (!M || !M->Web || St.Web.Get() != M->Web.Get() || !St.bReady) { St.bMoved = false; return; }
 for (int32 C = 0; C < CarCount; ++C) if (St.Cars[C].C.IsValid() && (St.Cars[C].Cur != St.Cars[C].Own || !St.Cars[C].bShown)) STC::Place(M, C, St.Cars[C].Own);
 St.bMoved = false;
}

void S47TownCars::Step(US47Main* M, double Dt)
{
 STC::FState& St = STC::S;
 const bool bOn = S47WildLife::LifeOn() && M && M->IsFreeform() && M->Mode == US47Main::EMode::Play && M->Web && M->Player && M->Freeform && M->Freeform->Active();
 if (!bOn) { if (St.bMoved) Restore(M); return; }
 if (!FMath::IsFinite(Dt) || Dt < 0) return;
 if (!STC::Ready(M)) return;
 FS47FreeformSession& F = *M->Freeform;
 const double Clock = F.Clock();
 const bool bJump = St.LastClock < 0 || FMath::Abs(Clock - St.LastClock) > 600;
 St.Tick -= Dt;
 if (St.Tick > 0 && !bJump) return;
 St.Tick = .25; St.LastClock = Clock;
 const int32 CalDay = FMath::FloorToInt(Clock / 86400.);
 if (CalDay != St.PlanDay || F.Seed() != St.PlanSeed)
 {
  St.PlanDay = CalDay; St.PlanSeed = F.Seed();
  STC::BuildPlans(F.Seed(), CalDay, int32(F.DateOfDay(CalDay + 1).GetDayOfWeek()), St.Plans);
 }
 const double Hour = FMath::Fmod(Clock, 86400.) / 3600.;
 int32 Want[CarCount];
 STC::WantCore(St.Plans, Hour, [M](int32 I) { return STC::UsableSpot(M, I); },
  [](int32 C)
  {
   // FS47Townsfolk's names for the owners who can be gone (the waitress at the counter is its "waitress"); made once
   static const FString Folk[CarCount] = { TEXT("attendant"), TEXT("earl"), TEXT("waitress"), TEXT("bench_woman"), TEXT("cook"), TEXT("regular") };
   return FS47Townsfolk::AwayNow(Folk[C]);
  },
  [](int32 C) { return STC::S.Cars[C].Cur; }, Want);
 // every spot checked (once a world), then the plants on the usable ones shrunk away
 if (!St.bPlants) { for (int32 I = 0; I < STC::SpotCount; ++I) STC::UsableSpot(M, I); STC::HidePlants(M); }
 // Where the eye is, and what it could be watching: near enough and roughly that way (or right by it), in town.
 static const FString NoArea;
 const FString& Area = M->World ? M->World->Area : NoArea; // (the world's own name of it: read, not copied)
 const bool bTown = Area == TEXT("diner") || Area == TEXT("road");
 const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
 const FVector Look = M->Player->ForwardUE();
 const FVector2D Fwd = FVector2D(Look.X, Look.Y).GetSafeNormal();
 const auto Seen = [&](int32 I)
 {
  if (!bTown || I < 0 || I >= STC::SpotCount) return false;
  const FVector2D D = FVector2D(STC::SpotTable[I].X - Eye.X, STC::SpotTable[I].Z - Eye.Z);
  const double L = D.Size();
  return L < 10 || (L < 160 && FVector2D::DotProduct(D / L, Fwd) > .2);
 };
 // never onto the player, their truck or the patrol car
 const auto Clear = [&](int32 I)
 {
  if (I < 0 || I >= STC::SpotCount) return true;
  const FVector2D At(STC::SpotTable[I].X, STC::SpotTable[I].Z);
  if (FVector2D::Distance(At, FVector2D(Eye.X, Eye.Z)) < 6) return false;
  if (M->World) if (const FS47Truck* T = M->World->TruckHere()) if (FVector2D::Distance(At, FVector2D(T->Position.X, T->Position.Z)) < 7) return false;
  if (M->TownLayer && M->TownLayer->Town && M->TownLayer->Town->CarObject().Shown())
  {
   const FVector P = M->TownLayer->Town->CarObject().WorldPosition();
   if (FVector2D::Distance(At, FVector2D(P.X, P.Z)) < 7) return false;
  }
  return true;
 };
 for (int32 C = 0; C < CarCount; ++C)
 {
  STC::FCarRt& R = St.Cars[C];
  if (!R.C.IsValid() || Want[C] == R.Cur) continue;
  // another car still stands there: it goes first
  bool bBusy = false;
  for (int32 O = 0; O < CarCount; ++O) if (O != C && St.Cars[O].C.IsValid() && St.Cars[O].Cur == Want[C] && Want[C] != INDEX_NONE) bBusy = true;
  if (bBusy || !Clear(Want[C])) continue;
  if (!bJump && (Seen(R.Cur) || Seen(Want[C]))) continue;
  STC::Place(M, C, Want[C]);
 }
}

FString S47TownCars::DevState()
{
 const STC::FState& St = STC::S;
 FString Out = FString::Printf(TEXT("town cars %s, %d moves:"), S47WildLife::LifeOn() ? TEXT("on") : TEXT("off (town.json)"), St.Moves);
 for (int32 C = 0; C < CarCount; ++C)
 {
  const STC::FCarRt& R = St.Cars[C];
  Out += FString::Printf(TEXT(" %s (%s) %s;"), STC::CarTable[C].Prop, STC::CarTable[C].Who, !R.C.IsValid() ? TEXT("not placed") : R.Cur == INDEX_NONE ? TEXT("gone") : STC::SpotTable[R.Cur].Id);
 }
 int32 Usable = 0, Checked = 0;
 for (int32 I = 0; I < STC::SpotCount; ++I) { Checked += St.Usable[I] >= 0; Usable += St.Usable[I] > 0; }
 return Out + FString::Printf(TEXT(" spots %d usable of %d checked"), Usable, Checked);
}

bool S47TownCars::SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s town cars: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bCond; };
 // the tables: every car's own and home spots are in the spot table; the spots apart; the kerbs off the lane
 bool bNamed = STC::SpotTable.Num() == STC::SpotCount && STC::CarTable.Num() == CarCount;
 for (const FCar& Car : STC::CarTable) bNamed &= STC::SpotIndex(Car.Own) != INDEX_NONE && STC::SpotIndex(Car.Home0) != INDEX_NONE && (!Car.Home1 || STC::SpotIndex(Car.Home1) != INDEX_NONE);
 bool bApart = true, bOffLane = true;
 for (int32 I = 0; I < STC::SpotCount; ++I)
 {
  const FBox2D B = STC::Footprint(STC::SpotTable[I], 0);
  bOffLane &= FMath::Min(FMath::Abs(B.Min.X - STC::RoadX), FMath::Abs(B.Max.X - STC::RoadX)) >= STC::LaneEdge && !(B.Min.X < STC::RoadX && B.Max.X > STC::RoadX);
  for (int32 J = I + 1; J < STC::SpotCount; ++J) bApart &= !B.Intersect(STC::Footprint(STC::SpotTable[J], 0));
 }
 Check(bNamed && bApart && bOffLane, TEXT("fourteen spots, none on another or on the lane; every car's own and home spots among them"));
 // the day: same seed and day, same draws; days differ
 bool bSame = true; int32 Homes = 0, Orders = 0, Aways = 0;
 for (int32 Day = 0; Day < 30; ++Day)
 {
  const FDay A = DayOf(1234, Day, 1), B = DayOf(1234, Day, 1);
  bSame &= A.Home == B.Home && A.DinerOrder == B.DinerOrder && A.AwayFrom == B.AwayFrom;
  Homes += A.Home; Orders += A.DinerOrder == DayOf(1234, 0, 1).DinerOrder ? 0 : 1; Aways += A.AwayFrom >= 0;
  bSame &= DayOf(1234, Day, 0).AwayFrom < 0;
 }
 Check(bSame && Homes > 3 && Homes < 27 && Orders > 5 && Aways > 0 && Aways < 15, FString::Printf(TEXT("the day's draws are the seed's: over 30 days Earl's car is at its other home spot %d times, the bays' order changes %d times, %d errands"), Homes, Orders, Aways));
 // a weekday in the running game's terms: where each is at 02:00, 12:00 and 20:00 (every spot usable, nobody gone)
 const auto All = [](int32) { return true; };
 const auto Nobody = [](int32) { return false; };
 int32 Cur[CarCount];
 for (int32 C = 0; C < CarCount; ++C) Cur[C] = INDEX_NONE;
 const auto Now = [&Cur](int32 C) { return Cur[C]; };
 int32 At2[CarCount], At12[CarCount], At20[CarCount];
 Want(1234, 3, 3, 2.0, All, Nobody, Now, At2);
 Want(1234, 3, 3, 12.0, All, Nobody, Now, At12);
 Want(1234, 3, 3, 20.3, All, Nobody, Now, At20);
 const auto IsBay = [](int32 I) { return I == STC::Diner1 || I == STC::Diner2 || I == STC::Diner3; };
 const auto AtHome2 = [](int32 I) { return I == STC::Street || I == STC::H05Kerb; }; // the waitress's two home spots
 // (02:00 on day 3 is the night that began on day 2: whether she drove to the counter that night)
 Check(At2[1] == STC::Radio && At2[0] >= 0 && (At2[3] == STC::Laundry || At2[3] == STC::H07Kerb) && (WaitressDrives(1234, 2) ? IsBay(At2[2]) : AtHome2(At2[2])) && At2[4] == STC::H04Kerb,
  TEXT("at 02:00 Earl's car is at 1420, the waitress's at the Mesa (at home on a night she walked), the cook's at home, the attendant's at the station"));
 Check(IsBay(At12[4]) && (At12[2] == STC::Street || At12[2] == STC::H05Kerb || At12[2] == INDEX_NONE),
  TEXT("at noon the cook's car is at the Mesa and the waitress's at home (or on an errand)"));
 const auto Distinct = [](const int32 (&Set)[CarCount])
 {
  for (int32 A = 0; A < CarCount; ++A) for (int32 B = A + 1; B < CarCount; ++B) if (Set[A] != INDEX_NONE && Set[A] == Set[B]) return false;
  return true;
 };
 // CALICHE-HOMELIFE (s47.town.WalkHome, 1): the cook leaves the kitchen at dusk, 19:21 to 20:00, so by 20:18 her car is home by H04
 // (d179 self-test: this wanted her at the Mesa until 21, the day before WalkHome; the regular comes in at 19:54 to 20:12)
 const bool bWalkHome = S47TownDay::LifeNow().bWalkHome;
 const bool bCook20 = bWalkHome ? At20[4] == STC::H04Kerb : IsBay(At20[4]);
 Check(Distinct(At2) && Distinct(At12) && Distinct(At20) && (WaitressDrives(1234, 3) ? IsBay(At20[2]) : AtHome2(At20[2])) && IsBay(At20[5]) && bCook20,
  FString::Printf(TEXT("at 20:18 the waitress (on a night she drives) and the regular are in the Mesa's bays, the cook's car %s, never two cars in one"),
   bWalkHome ? TEXT("home by H04 after her walk home") : TEXT("in the third bay until 21")));
 // her nights: she drives two in three (the draw S47CalicheNewHomes shares), her car in a bay at 20:18 on those and at home on the others
 {
  int32 Drives = 0; bool bHers = true;
  for (int32 Day = 0; Day < 30; ++Day)
  {
   int32 At[CarCount];
   Want(1234, Day, Day % 7, 20.3, All, Nobody, Now, At);
   const bool bDrives = WaitressDrives(1234, Day);
   Drives += bDrives ? 1 : 0;
   bHers &= bDrives ? IsBay(At[2]) : AtHome2(At[2]);
  }
  Check(bHers && Drives > 10 && Drives < 30, FString::Printf(TEXT("the waitress drives to the counter on %d nights of 30 (her car in a Mesa bay), walks on the others (her car stays home)"), Drives));
 }
 // a car at a spot of the kind it wants keeps it; gone is gone; a spot that cannot be used is not taken
 {
  int32 Keep[CarCount];
  int32 Was[CarCount]; for (int32 C = 0; C < CarCount; ++C) Was[C] = At20[C];
  const auto Then = [&Was](int32 C) { return Was[C]; };
  Want(1234, 3, 3, 20.45, All, Nobody, Then, Keep);
  int32 Gone[CarCount];
  Want(1234, 3, 3, 20.45, All, [](int32 C) { return C == 0; }, Then, Gone);
  int32 NoBay3[CarCount];
  Want(1234, 3, 3, 20.45, [](int32 I) { return I != STC::Diner3; }, Nobody, Now, NoBay3);
  bool bNoBay3 = true; for (int32 C = 0; C < CarCount; ++C) bNoBay3 &= NoBay3[C] != STC::Diner3;
  Check(Keep[2] == At20[2] && Keep[4] == At20[4] && Gone[0] == INDEX_NONE && bNoBay3, TEXT("a car keeps its bay, the attendant's is gone while he is, an unusable bay is never taken"));
 }
 // an errand only while the owner is up at home: at 10:30 Earl, the waitress and the bench woman sleep in their houses and their cars
 // stay, every day; at 14:00 Earl is up, and on the days of his errand his car is out of town
 {
  bool bAsleepStays = true; int32 Errands = 0;
  for (int32 Day = 0; Day < 30; ++Day)
  {
   int32 At10[CarCount], At14[CarCount];
   Want(1234, Day, Day % 7, 10.5, All, Nobody, Now, At10);
   Want(1234, Day, Day % 7, 14.0, All, Nobody, Now, At14);
   for (int32 C = 1; C <= 3; ++C) bAsleepStays &= At10[C] != INDEX_NONE;
   Errands += At14[1] == INDEX_NONE ? 1 : 0;
  }
  Check(bAsleepStays && Errands > 0, FString::Printf(TEXT("an errand only while the owner is up: no car gone at 10:30 while its owner sleeps; Earl's out of town at 14:00 on %d days of 30"), Errands));
 }
 return bOk;
}
