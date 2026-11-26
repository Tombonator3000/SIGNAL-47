#include "S47RoswellWorld.h"
#include "S47AlienPath.h"
#include "S47AlienPathWorld.h"
#include "S47FarmSite.h"
#include "S47RoswellBrain.h"
#include "S47Freeform.h"

#include "HAL/IConsoleManager.h"
#include "Components/PrimitiveComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "StaticMeshResources.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ScopeExit.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Props.h"
#include "S47ThreatNavigation.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"

namespace S47RoswellWorldDoor
{
 // s47.alien.DoorPass3 (FS47RoswellGroup's switch, S47RoswellGroup.cpp)
 bool Pass3()
 {
  static IConsoleVariable* Var=nullptr; // (looked up until found: never a null kept from before the switch is registered)
  if(!Var)Var=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.alien.DoorPass3"));
  return Var&&Var->GetInt()!=0;
 }
}

namespace
{
 // STALL-ROUTES-20261125: -S47InvasionPathTest asked 9 Roswell routes at SARO and found 0, with the shared way offered or without.
 TAutoConsoleVariable<int32> CVarLiftGround(TEXT("s47.alien.RoswellLiftGround"),1,
  TEXT("STALL-ROUTES-20261125: a Roswell route's point is planted on the floor near the start's height and, when there is none there, near the ")
  TEXT("previous point's and on the ground the place says is there (1); or only near the start's height, so a way that climbs or falls more ")
  TEXT("than 0.8 m over its length (SARO's yard to its floor) was never a route (0, as before)."));
 TAutoConsoleVariable<int32> CVarFirmWay(TEXT("s47.alien.RoswellFirmWay"),1,
  TEXT("STALL-ROUTES-20261125: the shared way offered to a Roswell body keeps to ground the walk may stand on (1); or the INVASION way, ")
  TEXT("which crosses ground the walk refuses (a bank, a fence line) at a cost, and which the body's own physical test then always refused (0, as before)."));
 TAutoConsoleVariable<int32> CVarSharedSampled(TEXT("s47.alien.RoswellSharedSampled"),1,
  TEXT("PATH-TEST2-20261125: the shared way offered to a Roswell body is proved by its physical test at points SharedSampleM apart (a step ")
  TEXT("that climbs more than a stair's worth between two is looked at every 0.2 m), the points so proved are the route, and the straight ")
  TEXT("attempt is not made when the grid says the straight line is no firm walk (1); or every 0.2 m of every leg, the route then planted ")
  TEXT("again every 0.2 m and the straight attempt always made first, so a way of 19-31 m spent the 1500 native queries and none was a route (0, as before)."));
 constexpr double SharedSampleM = .5;
 TAutoConsoleVariable<int32> CVarSweepFix(TEXT("s47.alien.RoswellSweepFix"),1,
  TEXT("ROSWELL-SWEEP-20261125: where the body's capsule finds something solid on a point of the shared way that the grid cannot see (the grid ")
  TEXT("is read off the walk's collider rects, the capsule meets every shown mesh: a stair's handrail post, a wall's plinth, a fence post, a ")
  TEXT("decal plate standing out past its rect), a side step of 0.15, 0.3 or 0.45 m across the leg is tried, away from what was hit first, each ")
  TEXT("proved by the same physical test and the grid's firm line from the point before, and carried on along the leg (1); or the whole shared ")
  TEXT("way is dropped at the first such point (0, as before: 9 of 9 Roswell routes at SARO refused)."));
 constexpr int32 SweepFixMaxSteps = 24;
 TAutoConsoleVariable<int32> CVarRampApron(TEXT("s47.alien.RampApron"),1,
  TEXT("SARO-RAMP-20261126 (the door test at the visitor entrance, 0.9.222: from the yard no body ever reached the ramp; leg 3 of the shared ")
  TEXT("way, (-10.83, 6.48) to (-10.67, 6.12), cut the west end of the ramp's north rail, collider rect x -10.55..-6.6, z 6.4..6.7, within a ")
  TEXT("body's radius at its 0.2 m mid step; then, with that seen to, the body stood for good on the rail's padded edge at -10.71 6.92, every small ")
  TEXT("step refused): the whole line from a point of the shared way to the next is kept a body's radius and 3 cm off every collider rect (a ")
  TEXT("planning margin only: the body's own rule is unchanged), and its 0.2 m steps on ground the walk allows, so the way comes round the rail's ")
  TEXT("end onto the ramp's apron and middle, or is not offered (1); or the sample points only, half a metre apart, so a way the body then ")
  TEXT("refused was offered and taken for proved (0, as before)."));
 TAutoConsoleVariable<int32> CVarGrassThrough(TEXT("s47.alien.RoswellGrassThrough"),1,
  TEXT("ROSWELL-HITS-20261125: at SARO a Roswell body's capsule goes through the weeds at a wall's foot (the grass cards and pebbles of the ")
  TEXT("merged site dressing, 'dress/site/props', in the 26 tufts measured from its export) as the player does: a hit on that mesh in a tuft, ")
  TEXT("under 0.9 m over the foot, is swept again without it (1); or the tufts are as solid as a wall to it (0, as before: path4, \"hit N660 ")
  TEXT("'dress/site/props' at 21.39 0.02 -6.31\", the tuft at the east wing's north-west corner)."));
 TAutoConsoleVariable<int32> CVarLiftNearFirst(TEXT("s47.alien.RoswellLiftNearFirst"),1,
  TEXT("ROSWELL-HITS-20261125: a point of a Roswell route is planted on the floor near the point before it first, then near the start's ")
  TEXT("height (1); or near the start's height first (0, as before: on a stair or a ramp the start's height is under the tread, the ray from ")
  TEXT("0.28 m over it begins inside the step and finds the yard under it, and the way was refused as 'a step too high' half-way up: path4 ")
  TEXT("at 7.6 -11.5 and 7.4 -11.4 on the array steps, -9.1 5.6 on the visitor ramp)."));
 // ROSWELL-HITS-20261125: the weed tufts of 'dress/site/props' (geo 454) at SARO, three.js x0 x1 z0 z1: its grass cards (6 vertices)
 // and pebbles (60, under 0.3 m) within 0.3 m of a walk zone that stand into a body's capsule, merged where 0.1 m apart (measured from
 // the export's geo_003.glb, 22 Oct 2026)
 constexpr double SaroTufts[][4] = {
  {-7.52,-5.75,-6.61,-4.39},{-7.36,-6.68,1.93,2.50},{-7.21,-6.65,-2.91,-2.31},{-7.20,-5.56,10.17,11.80},{-7.07,-6.68,0.38,0.87},
  {-4.69,-2.29,11.04,11.82},{-0.55,-0.02,11.07,11.67},{0.71,1.41,-6.41,-5.77},{3.78,4.90,-6.55,-5.87},{5.18,6.58,-6.60,-5.76},
  {12.68,13.38,-6.52,-5.89},{15.03,15.71,0.86,1.48},{15.70,16.64,-6.79,-5.88},{18.25,19.20,-6.51,-5.88},{20.24,20.88,5.84,6.35},
  {20.47,21.56,-6.72,-5.75},{25.40,26.20,-6.51,-5.85},{29.96,30.86,-6.48,-5.79},{31.14,32.10,-6.47,-5.81},{38.29,39.65,5.05,6.45},
  {38.92,39.42,1.68,2.09},{38.93,39.39,-1.99,-1.44},{38.93,39.36,-4.56,-4.09},{38.95,39.92,-5.94,-5.07},{38.97,39.62,-0.87,-0.37},
  {39.03,39.56,-3.20,-2.75},
 };
 bool InSaroTuft(const FVector& P)
 {
  for (const auto& T : SaroTufts) if (P.X >= T[0] - .05 && P.X <= T[1] + .05 && P.Z >= T[2] - .05 && P.Z <= T[3] + .05) return true;
  return false;
 }
 bool Finite(const FVector& P) { return FMath::IsFinite(P.X) && FMath::IsFinite(P.Y) && FMath::IsFinite(P.Z); }
 FVector2D Flat(const FVector& P) { return FVector2D(P.X, P.Z); }
 FIntVector Millimetres(const FVector& P) { return FIntVector(FMath::RoundToInt(P.X * 1000), FMath::RoundToInt(P.Y * 1000), FMath::RoundToInt(P.Z * 1000)); }
 bool RoofDiagnostics() { static const bool On = FParse::Param(FCommandLine::Get(), TEXT("S47RoswellRoofOnly")); return On; }
 bool GroundDiagnostics()
 {
  static const bool On = [] { FString Path; return FParse::Value(FCommandLine::Get(), TEXT("S47RoswellAIContract="), Path); }();
  return On;
 }
 FCollisionQueryParams Query(const TArray<TWeakObjectPtr<UPrimitiveComponent>>& Ignore)
 {
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47RoswellPhysical), true);
  Q.bFindInitialOverlaps = true;
  for (const auto& P : Ignore) if (const UPrimitiveComponent* C = P.Get()) Q.AddIgnoredComponent(C);
  return Q;
 }
 bool Inside(const FS47Rect& R, const FVector& P, double Pad)
 {
  return R.bEnabled && P.X >= R.MinX - Pad && P.X <= R.MaxX + Pad && P.Z >= R.MinZ - Pad && P.Z <= R.MaxZ + Pad;
 }
 // SARO-RAMP-20261126 (s47.alien.RampApron): whether the flat segment A..B runs more than a millimetre inside R padded by Pad (slabs),
 // as a body walking it in its small steps would stand within its radius of R somewhere on it
 bool SegmentInside(const FS47Rect& R, const FVector& A, const FVector& B, double Pad)
 {
  if (!R.bEnabled) return false;
  double T0 = 0, T1 = 1;
  const FVector2D From(A.X, A.Z), D(B.X - A.X, B.Z - A.Z);
  for (int32 Axis = 0; Axis < 2; ++Axis)
  {
   const double O = Axis ? From.Y : From.X, Dir = Axis ? D.Y : D.X;
   const double Lo = (Axis ? R.MinZ : R.MinX) - Pad, Hi = (Axis ? R.MaxZ : R.MaxX) + Pad;
   if (FMath::Abs(Dir) < 1e-9) { if (O < Lo || O > Hi) return false; continue; }
   double Ta = (Lo - O) / Dir, Tb = (Hi - O) / Dir;
   if (Ta > Tb) Swap(Ta, Tb);
   T0 = FMath::Max(T0, Ta); T1 = FMath::Min(T1, Tb);
   if (T0 > T1) return false;
  }
  return (T1 - T0) * D.Size() > .001;
 }
 constexpr double ApronMarginM = .03;
 FS47Rect RoswellRect(double X0, double X1, double Z0, double Z1)
 {
  FS47Rect R; R.MinX = X0; R.MaxX = X1; R.MinZ = Z0; R.MaxZ = Z1; return R;
 }
}

FS47RoswellWorld::~FS47RoswellWorld()
{
 if (RoofQuery.IsValid()) RoofQuery->DestroyComponent();
}

void FS47RoswellWorld::Init(US47Main* Main)
{
 if (RoofQuery.IsValid()) RoofQuery->DestroyComponent();
 RoofQuery.Reset(); VerifiedRoofMesh.Reset(); M = Main;
}

bool FS47RoswellWorld::EnsureRoofSupport() const
{
 if (!M || !M->Web || !M->Web->GetWorld()) return false;
 AS47Web* W = M->Web;
 const int32 Id = W->Handle(TEXT("annex.outside"));
 const auto* N = W->Node(Id);
 auto* C = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
 UStaticMesh* Mesh = C ? C->GetStaticMesh() : nullptr;
 const bool Visible = N && N->Geo == 313 && N->Name == TEXT("house:annex") && C && C->IsVisible() && W->ObjAt(Id).Shown();
 if (!Visible || !Mesh)
 {
  if (RoofQuery.IsValid()) RoofQuery->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  return false;
 }
 const FTransform Transform = C->GetComponentTransform();
 if (RoofQuery.IsValid() && VerifiedRoofMesh.Get() == Mesh && Transform.Equals(VerifiedRoofTransform, .001))
 {
  RoofQuery->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  return true;
 }
 if (RoofQuery.IsValid()) RoofQuery->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 // The rear-window renderer replaces g313 with a transient cut mesh with no
 // BodySetup. Verify its CURRENT visible top triangles before restoring only
 // the actual slab's query volume; never restore the cut rear wall/window.
 if (!Mesh->bAllowCPUAccess || !Mesh->GetRenderData() || Mesh->GetRenderData()->LODResources.IsEmpty()) return false;
 const auto& LOD = Mesh->GetRenderData()->LODResources[0];
 const auto& Positions = LOD.VertexBuffers.PositionVertexBuffer;
 if (!Positions.GetVertexData() || !LOD.IndexBuffer.GetIndexDataSize()) return false;
 TArray<uint32> Indices; LOD.IndexBuffer.GetCopy(Indices);
 struct FTop { FVector2D A, B, C; };
 TArray<FTop> Top;
 auto Point = [&](uint32 I) { return S47Three::ToThree(Transform.TransformPosition(FVector(Positions.VertexPosition(I)))); };
 for (int32 I = 0; I + 2 < Indices.Num(); I += 3)
 {
  if (FMath::Max3(Indices[I], Indices[I + 1], Indices[I + 2]) >= Positions.GetNumVertices()) return false;
  const FVector A = Point(Indices[I]), B = Point(Indices[I + 1]), D = Point(Indices[I + 2]);
  if (FMath::Abs(A.Y - 3.2) <= .003 && FMath::Abs(B.Y - 3.2) <= .003 && FMath::Abs(D.Y - 3.2) <= .003)
   Top.Add({Flat(A), Flat(B), Flat(D)});
 }
 auto Covered = [&Top](double X, double Z)
 {
  const FVector2D P(X, Z);
  auto Cross = [](const FVector2D& A, const FVector2D& B) { return A.X * B.Y - A.Y * B.X; };
  for (const FTop& T : Top)
  {
   const double D = Cross(T.B - T.A, T.C - T.A);
   if (FMath::Abs(D) < 1e-10) continue;
   const double U = Cross(P - T.A, T.C - T.A) / D, V = Cross(T.B - T.A, P - T.A) / D;
   if (U >= -1e-6 && V >= -1e-6 && U + V <= 1.000001) return true;
  }
  return false;
 };
 // Full footprint including each inset edge, not merely one surviving corner.
 for (double X : {-6.29, -5.7, -2., 1.65, 2.29})
  for (double Z : {4.81, 5.4, 7.6, 10.2, 10.79}) if (!Covered(X, Z)) return false;
 if (!RoofQuery.IsValid())
 {
  auto* Box = NewObject<UBoxComponent>(W, TEXT("RoswellAnnexRoofQuery"));
  W->AddInstanceComponent(Box); Box->SetMobility(EComponentMobility::Movable);
  Box->SetupAttachment(W->GetRootComponent()); Box->SetCanEverAffectNavigation(false);
  Box->SetGenerateOverlapEvents(false); Box->SetCollisionResponseToAllChannels(ECR_Ignore);
  Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); Box->SetHiddenInGame(true);
  Box->SetBoxExtent(S47Three::ToUE(4.3, .2, 3.)); Box->RegisterComponent();
  Box->SetWorldLocation(S47Three::ToUE(-2., 3., 7.8)); RoofQuery = Box;
 }
 VerifiedRoofMesh = Mesh; VerifiedRoofTransform = Transform;
 RoofQuery->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 UE_LOG(LogTemp, Display, TEXT("S47: Roswell Annex roof query restored only for verified visible g313 deck: %s; 25 render-support samples, slab [-6.3,2.3]x[4.8,10.8], Y2.8..3.2"), *Mesh->GetName());
 return true;
}

bool FS47RoswellWorld::NativeQueryAllowed() const
{
 // Count only actual traces/sweeps, not cached support. Movement outside Path
 // is deliberately unlimited and must always query the current doors/geometry.
 if (!bPlanning) return true;
 if (PlanningQueries >= 1500) { bPlanningExhausted = true; return false; }
 ++PlanningQueries;
 return true;
}

bool FS47RoswellWorld::RoofLayer(const FVector& P) const
{
 return M && M->Web && M->Web->Area() == TEXT("saro") && P.Y > 2.6;
}

bool FS47RoswellWorld::InRoof(const FVector& P) const
{
 // Annex.ts / S47RoofSteps: actual slab -6.3..2.3, 4.8..10.8, top 3.2.
 // Keep the entire capsule and its support samples away from the open lip.
 return P.X >= -6.3 + Radius + .06 && P.X <= 2.3 - Radius - .06 &&
  P.Z >= 4.8 + Radius + .06 && P.Z <= 10.8 - Radius - .06 && FMath::Abs(P.Y - 3.2) <= .16;
}

double FS47RoswellWorld::ExpectedGround(double X, double Z, double Fallback) const
{
 if (!M || !M->Player || !M->Web) return Fallback;
 double Y = AS47Props::FloorAt(X, Z);
 if (FMath::IsFinite(Y)) return Y;
 if (M->Player->LandFloor) { Y = M->Player->LandFloor(X, Z); if (FMath::IsFinite(Y)) return Y; }
 if (M->Player->Floor) { Y = M->Player->Floor(X, Z); if (FMath::IsFinite(Y)) return Y; }
 if (M->Web->Area() == TEXT("saro")) return US47Night::SaroFloorAt(M->Web, X, Z);
 return Fallback;
}

TOptional<double> FS47RoswellWorld::Support(const FVector& P) const
{
 if (!Finite(P) || !M || !M->Web || !M->Web->GetWorld()) return {};
 const FIntVector Key = Millimetres(P);
 if (bPlanning) if (const auto* Existing = PlanningSupport.Find(Key)) return *Existing;
 if (!NativeQueryAllowed()) return {};
 FHitResult H;
 auto Q = Query(IgnoredComponents);
 // These three named interaction boxes describe a look target, never a floor.
 for (const TCHAR* Handle : {TEXT("annex.frost.hit.unit"), TEXT("annex.frost.hit.sw"), TEXT("annex.frost.hit.se")})
  if (const auto* N = M->Web->Node(M->Web->Handle(Handle)))
   if (const auto* C = Cast<UPrimitiveComponent>(N->Comp.Get())) Q.AddIgnoredComponent(C);
 TOptional<double> Result;
 // No long trace to a lower storey: a missing roof/floor is a rejected point.
 if (M->Web->GetWorld()->LineTraceSingleByChannel(H, S47Three::ToUE(P + FVector(0, .28, 0)),
  S47Three::ToUE(P - FVector(0, .34, 0)), ECC_Visibility, Q) && H.ImpactNormal.Z >= .68)
  Result = S47Three::ToThree(H.ImpactPoint).Y;
 if (bPlanning) PlanningSupport.Add(Key, Result);
 return Result;
}

TOptional<double> FS47RoswellWorld::Floor(const FVector& NearFoot) const
{
 if (!Finite(NearFoot)) return {};
 const bool bRoof = RoofLayer(NearFoot);
 if (bRoof && !InRoof(NearFoot)) return {};
 if (bRoof && !EnsureRoofSupport()) return {};
 // A native sidewalk/ramp may differ from the legacy area height. Prefer the
 // nearby physical surface; the authored height is a second measured query,
 // never a returned floor when native support is absent.
 auto Y = Support(NearFoot);
 if (!Y.IsSet() && !bRoof)
 {
  FVector P = NearFoot; P.Y = ExpectedGround(P.X, P.Z, P.Y);
  if (FMath::Abs(P.Y - NearFoot.Y) <= .8) Y = Support(P);
 }
 if (!Y.IsSet()) return {};
 if (bRoof && FMath::Abs(Y.GetValue() - 3.2) > .16) return {};
 return Y;
}

TOptional<double> FS47RoswellWorld::FloorOrGround(const FVector& NearFoot) const
{
 // STALL-ROUTES-20261125: the floor near this height, else (s47.alien.RoswellLiftGround) near the ground the place says is here
 const auto Y = Floor(NearFoot);
 if (Y.IsSet() || CVarLiftGround.GetValueOnGameThread() == 0 || !Finite(NearFoot) || RoofLayer(NearFoot)) return Y;
 const double G = ExpectedGround(NearFoot.X, NearFoot.Z, NearFoot.Y);
 if (!FMath::IsFinite(G) || FMath::Abs(G - NearFoot.Y) < .01) return Y;
 FVector P = NearFoot; P.Y = G;
 if (RoofLayer(P)) return Y;
 return Floor(P);
}

TOptional<FVector> FS47RoswellWorld::GroundedStep(const FVector& From, const FVector& Desired) const
{
 LastStepWhy = nullptr; LastStepAt = Desired; // (SARO-RAMP-20261126: each refusal named, StepWhy)
 if (!Finite(From) || !Finite(Desired) || RoofLayer(From) != RoofLayer(Desired)) { LastStepWhy = TEXT("not a place, or another layer"); return {}; }
 FVector Planted = Desired;
 const auto Y = Floor(Planted);
 if (!Y.IsSet()) { LastStepWhy = TEXT("no floor there"); return {}; }
 if (FMath::Abs(Y.GetValue() - From.Y) > MaxStep) { LastStepWhy = TEXT("a step over MaxStep"); return {}; }
 Planted.Y = Y.GetValue(); LastStepAt = Planted;
 if (const TCHAR* Why = StandWhy(Planted)) { LastStepWhy = Why; return {}; }
 if (!MoveAllowed(From, Planted)) { LastStepWhy = TEXT("the walk refused"); return {}; }
 return Planted;
}

FString FS47RoswellWorld::StepWhy() const
{
 if (!LastStepWhy) return TEXT("allowed");
 const bool bMove = FCString::Strcmp(LastStepWhy, TEXT("the walk refused")) == 0;
 const bool bCapsule = FCString::Strcmp(LastStepWhy, TEXT("something solid in the body's capsule")) == 0;
 return FString::Printf(TEXT("%s at %.2f %.2f %.2f%s%s"), LastStepWhy, LastStepAt.X, LastStepAt.Y, LastStepAt.Z,
  bMove ? *(TEXT(": ") + MoveWhy()) : TEXT(""), bCapsule ? *(TEXT(": ") + DescribeBlock()) : TEXT(""));
}

TArray<FS47Rect> FS47RoswellWorld::Blocks(bool bRoof) const
{
 // Roof equipment is .86m above the slab and cannot be stepped onto.
 if (bRoof) return {RoswellRect(-5.0, -3.4, 8.05, 9.15)};
 if (M && M->Web) return M->Web->Colliders();
 return {};
}

bool FS47RoswellWorld::GroundAllowed(const FVector& P) const
{
 if (!M || !M->Web || !M->Player) return false;
 if (RoofLayer(P)) return InRoof(P);
 // Walkable includes the current area's open terrain, with its real world origin.
 // It is deliberately slightly more conservative than this smaller actor's radius.
 return M->Player->Walkable(P.X, P.Z);
}

bool FS47RoswellWorld::BodyClear(const FVector& From, const FVector& To) const
{
 if (!M || !M->Web || !M->Web->GetWorld()) return false;
 const auto Q = Query(IgnoredComponents);
 FHitResult H;
 // Sole clearance prevents a supporting slab's triangle from becoming a body wall.
 const FVector Lift(0, Height * .5 + .035, 0);
 const auto Capsule = FCollisionShape::MakeCapsule(Radius * 100, Height * 50);
 const bool bGroundQuery = !RoofLayer(From);
 auto Clear = [this, &Q, &H, &Capsule, &Lift, bGroundQuery](const FVector& A, const FVector& B)
 {
  if (!NativeQueryAllowed()) return false;
  bool Clear = !M->Web->GetWorld()->SweepSingleByChannel(H, S47Three::ToUE(A), S47Three::ToUE(B),
   FQuat::Identity, ECC_Visibility, Capsule, Q);
  // ROSWELL-HITS-20261125 (s47.alien.RoswellGrassThrough): a weed tuft of the site dressing is no wall; swept again without that mesh
  if (!Clear && bGroundQuery && CVarGrassThrough.GetValueOnGameThread() != 0 && M->Web->Area() == TEXT("saro"))
  {
   UPrimitiveComponent* C = H.GetComponent();
   const auto* N = C ? M->Web->Node(M->Web->NodeOf(C)) : nullptr;
   const FVector At = S47Three::ToThree(H.ImpactPoint);
   if (N && N->Geo == 454 && N->Name == TEXT("dress/site/props") && At.Y - (A - Lift).Y <= .9 && InSaroTuft(At) && NativeQueryAllowed())
   {
    FCollisionQueryParams Q2 = Q; Q2.AddIgnoredComponent(C);
    Clear = !M->Web->GetWorld()->SweepSingleByChannel(H, S47Three::ToUE(A), S47Three::ToUE(B), FQuat::Identity, ECC_Visibility, Capsule, Q2);
   }
  }
  // PLAY-31-19 (s47.alien.DoorPass3, the door test on 0.9.221: a body in the corridor by the south door, its capsule a few millimetres
  // into the wall it stood against, may stand there by IsStandable's still test but had no move out: every leg "began inside it", no
  // route, it stood there for good). A capsule that begins at most 10 cm inside something may move away from it: swept again from
  // just outside along the push-out, when the move does not go into it. Into it, or deeper, it is refused as before.
  // (review: at most 10 cm into it, and never for a body standing still: no standing in a table's or a bed's top)
  UPrimitiveComponent* const Under = !Clear && H.bStartPenetrating && H.Normal.Z > .7 && H.PenetrationDepth < 10. && !A.Equals(B, .001) ? H.GetComponent() : nullptr;
  if (!Clear && H.bStartPenetrating && S47RoswellWorldDoor::Pass3() && H.PenetrationDepth < 10. && NativeQueryAllowed())
  {
   const FVector AU = S47Three::ToUE(A), BU = S47Three::ToUE(B);
   const FVector Dir = (BU - AU).GetSafeNormal();
   // (the door test, exit door, 0.9.221+: in the yard by the ramp a leg the shared way had proved at 0.5 m was refused at 0.2 m, its
   // capsule's foot a few cm into the sloping ground; ground under it, the normal up: the whole leg swept that much higher, as a body
   // riding the slope, never more than 10 cm, under a step)
   const bool bGround = H.Normal.Z > .7;
   if (!Dir.IsNearlyZero() && (bGround || FVector::DotProduct(Dir, H.Normal) >= -.05))
   {
    const FVector Push = bGround ? FVector(0, 0, H.PenetrationDepth + .5) : H.Normal * (H.PenetrationDepth + .5);
    FHitResult H2;
    Clear = !M->Web->GetWorld()->SweepSingleByChannel(H2, AU + Push, BU + (bGround ? Push : FVector::ZeroVector), FQuat::Identity, ECC_Visibility, Capsule, Q);
    if (!Clear) H = H2;
   }
  }
  // PLAY-31-19 (s47.alien.DoorPass3, the door test at the visitor entrance: the yard by the ramp's foot, every leg up it refused, the
  // capsule "began inside" a merged piece of the station, pushed out upward, deeper than 10 cm): ground the capsule's foot is in, under
  // it (the push-out up), is the floor checks' to judge (MoveAllowed: the floor every 0.2 m, a step at most MaxStep, the sole's
  // supports). That piece is looked past for this leg's sweep, when lines along the leg at four heights (0.3 to 1.15 m over the feet)
  // and at the capsule's sides as well as its middle meet nothing of it: a wall, a rail or a desk edge of the same merged piece still
  // stands in the way.
  if (!Clear && Under && S47RoswellWorldDoor::Pass3() && NativeQueryAllowed())
  {
   FCollisionQueryParams Past = Q; Past.AddIgnoredComponent(Under);
   FHitResult H3;
   bool bPast = !M->Web->GetWorld()->SweepSingleByChannel(H3, S47Three::ToUE(A), S47Three::ToUE(B), FQuat::Identity, ECC_Visibility, Capsule, Past);
   const FCollisionQueryParams Line(SCENE_QUERY_STAT(S47RoswellUnderLine), true);
   const FVector Side = FVector(-(B.Z - A.Z), 0, B.X - A.X).GetSafeNormal() * Radius;
   for (const double Up : {.3, .6, .9, 1.15})
    for (const double K : {0., 1., -1.})
    {
     if (!bPast) break;
     FHitResult HL;
     const FVector Raise = FVector(0, Up, 0) + Side * K;
     bPast = !Under->LineTraceComponent(HL, S47Three::ToUE(A - Lift + Raise), S47Three::ToUE(B - Lift + Raise), Line) &&
      !Under->LineTraceComponent(HL, S47Three::ToUE(B - Lift + Raise), S47Three::ToUE(A - Lift + Raise), Line);
    }
   if (bPast) Clear = true;
  }
  // ROSWELL-SWEEP-20261125: what was hit, for the shared way's "leg refused" line (DescribeBlock)
  if (!Clear)
  {
   BlockComp = H.GetComponent(); BlockAt = S47Three::ToThree(H.ImpactPoint); BlockNormal = H.ImpactNormal;
   bBlockPenetrating = H.bStartPenetrating; BlockDepth = H.PenetrationDepth; BlockFoot = A - Lift; ++BlockSerial;
  }
  if (!Clear && RoofDiagnostics() && A.Y > 3)
  {
   static int32 Logged = 0;
   if (Logged++ < 30)
   {
    const auto* C = H.GetComponent(); const auto* N = M->Web->Node(M->Web->NodeOf(C));
    UE_LOG(LogTemp, Display, TEXT("S47: Roswell roof capsule blocked A=%s B=%s component=%s node=%s hit=%s normal=%s penetrating=%d"),
     *A.ToCompactString(), *B.ToCompactString(), *GetNameSafe(C), N ? *N->Name : TEXT("none"),
     *S47Three::ToThree(H.ImpactPoint).ToCompactString(), *H.ImpactNormal.ToCompactString(), H.bStartPenetrating ? 1 : 0);
   }
  }
  if (!Clear && bGroundQuery && GroundDiagnostics())
  {
   static int32 Logged = 0;
   if (Logged++ < 64)
   {
    const auto* C = H.GetComponent(); const auto* N = M->Web->Node(M->Web->NodeOf(C));
    UE_LOG(LogTemp, Display, TEXT("S47: Roswell ground capsule blocked planning=%d A=%s B=%s component=%s node=%s hit=%s normal=%s penetrating=%d"),
     bPlanning ? 1 : 0, *A.ToCompactString(), *B.ToCompactString(), *GetNameSafe(C), N ? *N->Name : TEXT("none"),
     *S47Three::ToThree(H.ImpactPoint).ToCompactString(), *H.ImpactNormal.ToCompactString(), H.bStartPenetrating ? 1 : 0);
   }
  }
  return Clear;
 };
 const FVector A = From + Lift, B = To + Lift;
 if (Clear(A, B)) return true;
 if (From.Equals(To, .001) || FMath::Abs(From.Y - To.Y) > MaxStep) return false;
 // A genuine bounded stair step checks the upward, across, and downward legs.
 // The full capsule clears each leg; a wall/door cannot be ignored as a floor hit.
 const FVector Step(0, MaxStep, 0);
 return Clear(A, A + Step) && Clear(A + Step, B + Step) && Clear(B + Step, B);
}

bool FS47RoswellWorld::IsStandable(const FVector& Foot) const
{
 if (!Finite(Foot)) return false;
 const FIntVector Key = Millimetres(Foot);
 if (bPlanning) if (const bool* Existing = PlanningStand.Find(Key)) return *Existing;
 const bool bClear = StandWhy(Foot) == nullptr;
 if (bPlanning) PlanningStand.Add(Key, bClear);
 return bClear;
}

const TCHAR* FS47RoswellWorld::StandWhy(const FVector& Foot) const
{
 // (IsStandable's own tests, ROSWELL-HITS2-20261125: each refusal named)
 if (!Finite(Foot)) return TEXT("not a place");
 if (!GroundAllowed(Foot)) return RoofLayer(Foot) ? TEXT("off the roof's slab") : TEXT("ground the walk refuses");
 const auto Y = Floor(Foot);
 if (!Y.IsSet()) return TEXT("no floor under the foot");
 if (FMath::Abs(Y.GetValue() - Foot.Y) > .10) return TEXT("the floor more than 0.1 m from the foot");
 for (const FS47Rect& R : Blocks(RoofLayer(Foot))) if (Inside(R, Foot, Radius)) return TEXT("within a body's radius of a collider rect");
 // Centre plus four sole samples rejects cracks and unsupported roof/terrain edges.
 for (const FVector& Offset : {FVector(.16, 0, 0), FVector(-.16, 0, 0), FVector(0, 0, .16), FVector(0, 0, -.16)})
 {
  const auto Edge = Support(Foot + Offset);
  if (!Edge.IsSet()) return TEXT("the sole unsupported (no floor 0.16 m off)");
  if (FMath::Abs(Edge.GetValue() - Foot.Y) > MaxStep) return TEXT("the sole unsupported (a step 0.16 m off)");
 }
 if (!BodyClear(Foot, Foot)) return bPlanningExhausted ? TEXT("native query budget") : TEXT("something solid in the body's capsule");
 return nullptr;
}

bool FS47RoswellWorld::MoveAllowed(const FVector& From, const FVector& To) const
{
 // SARO-RAMP-20261126: each refusal named (MoveWhy), the same tests in the same order
 const int32 Serial = BlockSerial;
 LastMoveWhy = nullptr; LastMoveAt = From; LastMoveFloor = From.Y; LastMoveStep = 0; LastMoveSteps = 0; LastMoveSerial = -1;
 auto Refuse = [this, Serial](const TCHAR* Why, const FVector& At, int32 Step, double FloorY)
 {
  LastMoveWhy = Why; LastMoveAt = At; LastMoveStep = Step; LastMoveFloor = FloorY; LastMoveSerial = BlockSerial != Serial ? BlockSerial : -1;
  return false;
 };
 if (!Finite(From) || !Finite(To) || RoofLayer(From) != RoofLayer(To)) return Refuse(TEXT("not a place, or another layer"), From, 0, From.Y);
 if (!IsStandable(From)) return Refuse(TEXT("the start is no place to stand"), From, 0, From.Y);
 if (!IsStandable(To)) return Refuse(TEXT("the end is no place to stand"), To, 0, To.Y);
 const double Distance = FVector2D::Distance(Flat(From), Flat(To));
 if (Distance > 45) return Refuse(TEXT("over 45 m"), To, 0, To.Y);
 const int32 Steps = FMath::Max(1, FMath::CeilToInt(Distance / .20));
 LastMoveSteps = Steps;
 FVector Previous = From;
 const auto Obstacles = Blocks(RoofLayer(From));
 for (int32 I = 1; I <= Steps; ++I)
 {
  FVector Next = FMath::Lerp(From, To, double(I) / Steps);
  const auto Y = Floor(Next);
  if (!Y.IsSet()) return Refuse(TEXT("no floor at a step"), Next, I, Next.Y);
  Next.Y = Y.GetValue();
  if (FMath::Abs(Next.Y - Previous.Y) > MaxStep) return Refuse(TEXT("a step over MaxStep"), Next, I, Previous.Y);
  if (!GroundAllowed(Next)) return Refuse(TEXT("ground the walk refuses"), Next, I, Next.Y);
  for (const FS47Rect& R : Obstacles) if (Inside(R, Next, Radius)) return Refuse(TEXT("within a body's radius of a collider rect"), Next, I, Next.Y);
  if (!BodyClear(Previous, Next)) return Refuse(TEXT("the capsule's sweep met something"), Next, I, Previous.Y);
  // Support across the whole sole also matters between waypoints, especially at roof lips.
  for (const FVector& Offset : {FVector(.16, 0, 0), FVector(-.16, 0, 0), FVector(0, 0, .16), FVector(0, 0, -.16)})
  {
   const auto Edge = Support(Next + Offset);
   if (!Edge.IsSet()) return Refuse(TEXT("the sole unsupported (no floor 0.16 m off)"), Next + Offset, I, Next.Y);
   if (FMath::Abs(Edge.GetValue() - Next.Y) > MaxStep) return Refuse(TEXT("the sole unsupported (a step 0.16 m off)"), Next + Offset, I, Edge.GetValue());
  }
  Previous = Next;
 }
 return true;
}

FString FS47RoswellWorld::MoveWhy() const
{
 if (!LastMoveWhy) return TEXT("allowed");
 return FString::Printf(TEXT("%s, step %d of %d at %.2f %.2f %.2f (floor %.2f); %s"), LastMoveWhy, LastMoveStep, LastMoveSteps,
  LastMoveAt.X, LastMoveAt.Y, LastMoveAt.Z, LastMoveFloor, LastMoveSerial == BlockSerial && LastMoveSerial >= 0 ? *DescribeBlock() : TEXT("no capsule hit in this call"));
}

TOptional<FVector> FS47RoswellWorld::FreeFrom(const FVector& At, double BackYaw, double Reach, TFunctionRef<bool(const FVector&)> Extra) const
{
 if (!M || !M->Web || !M->Web->GetWorld() || !Finite(At)) return {};
 // The same bounded scope as a route: its caches and its query budget (a body walled in asks a few hundred places, once a second).
 PlanningSupport.Reset(); PlanningStand.Reset(); PlanningQueries = 0; bPlanningExhausted = false;
 TGuardValue<bool> PlanningScope(bPlanning, true);
 const TArray<FS47Rect> Obstacles = Blocks(RoofLayer(At));
 const auto Planted = [this, &At, &Extra](const FVector& P) -> TOptional<FVector>
 {
  if (bPlanningExhausted) return {};
  FVector Feet = P; Feet.Y = At.Y;
  const auto Y = Floor(Feet);
  if (!Y.IsSet() || FMath::Abs(Y.GetValue() - At.Y) > MaxStep) return {};
  Feet.Y = Y.GetValue();
  if (!IsStandable(Feet) || !Extra(Feet)) return {};
  return Feet;
 };
 const auto ClearWay = [this, &Obstacles](const FVector& From, const FVector& To)
 {
  // No walk box crossed on the way out but the ones it stands in now (the leaf it is caught in).
  const FVector2D A = Flat(From), B = Flat(To);
  const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(A, B) / .04));
  for (const FS47Rect& R : Obstacles)
  {
   if (Inside(R, From, Radius)) continue;
   for (int32 I = 1; I <= Steps; ++I) { const FVector2D P = FMath::Lerp(A, B, double(I) / Steps); if (Inside(R, FVector(P.X, From.Y, P.Y), 0)) return false; }
  }
  // Nothing solid between, short of what touches it where it stands (a shut leaf across it lies within its radius).
  if (!NativeQueryAllowed()) return false;
  FHitResult H;
  const FVector Lift(0, Height * .5, 0);
  if (M->Web->GetWorld()->LineTraceSingleByChannel(H, S47Three::ToUE(To + Lift), S47Three::ToUE(From + Lift), ECC_Visibility, Query(IgnoredComponents)))
   if (FVector2D::Distance(Flat(S47Three::ToThree(H.ImpactPoint)), A) > Radius + .05) return false;
  return true;
 };
 return FS47RoswellBrain::NearestFree(At, BackYaw, Reach, Planted, ClearWay);
}

FString FS47RoswellWorld::LastPathShared() const
{
 // ROSWELL-SWEEP-20261125: and what the capsule hit (when that refused it), and the side steps taken round what the grid cannot see
 return FString::Printf(TEXT("%s at %.1f %.1f%s%s, %d queries%s"), LastShared, LastSharedAt.X, LastSharedAt.Y,
  LastSharedHit.IsEmpty() ? TEXT("") : TEXT(" ("), LastSharedHit.IsEmpty() ? TEXT("") : *(LastSharedHit + TEXT(")")), LastSharedQueries,
  LastSharedSteps > 0 ? *FString::Printf(TEXT(", %d side steps"), LastSharedSteps) : TEXT(""));
}

FString FS47RoswellWorld::DescribeBlock() const
{
 // ROSWELL-SWEEP-20261125: the component, its actor, the web node it is (merged groups have no name: their index), where and how
 const UPrimitiveComponent* C = BlockComp.Get();
 FString Node = TEXT("none");
 if (C && M && M->Web)
 {
  const int32 Id = M->Web->NodeOf(C);
  if (const auto* N = M->Web->Node(Id)) Node = N->Name.IsEmpty() ? FString::Printf(TEXT("#%d (unnamed, geo %d)"), Id, N->Geo) : FString::Printf(TEXT("'%s' #%d"), *N->Name, Id);
 }
 return FString::Printf(TEXT("hit %s of %s, node %s, at %.2f %.2f %.2f (%.2f m above the foot), normal %.2f %.2f %.2f%s"),
  *GetNameSafe(C), C ? *GetNameSafe(C->GetOwner()) : TEXT("none"), *Node, BlockAt.X, BlockAt.Y, BlockAt.Z, BlockAt.Y - BlockFoot.Y,
  BlockNormal.X, BlockNormal.Y, BlockNormal.Z, bBlockPenetrating ? *FString::Printf(TEXT(", the capsule began %.1f cm inside it"), BlockDepth) : TEXT(""));
}

TArray<FVector> FS47RoswellWorld::Path(const FVector& From, const FVector& To) const
{
 LastShared = TEXT("not offered"); LastSharedAt = Flat(From); LastSharedQueries = 0; LastSharedHit.Reset(); LastSharedSteps = 0;
 int32 ReturnedPoints = 0;
 bool bCounted = false;
 const TCHAR* Outcome = TEXT("invalid request");
 const TCHAR* Method = TEXT("none");
 ON_SCOPE_EXIT
 {
  LastOutcome = Outcome; LastMethod = Method; LastQueries = bCounted ? PlanningQueries : 0; // STALL-ROUTES-20261125: for the path test
  if (GroundDiagnostics())
  {
   static int32 Logged = 0;
   if (Logged++ < 96)
    UE_LOG(LogTemp, Display, TEXT("S47: Roswell native path from=%s to=%s roof=%d method=%s outcome=%s points=%d queries=%d exhausted=%d"),
     *From.ToCompactString(), *To.ToCompactString(), RoofLayer(From) ? 1 : 0, Method, Outcome,
     ReturnedPoints, bCounted ? PlanningQueries : 0, bCounted && bPlanningExhausted ? 1 : 0);
  }
 };
 if (!M || !M->Web || !Finite(From) || !Finite(To) || RoofLayer(From) != RoofLayer(To) ||
  FVector2D::Distance(Flat(From), Flat(To)) > 35) return {};
 PlanningSupport.Reset(); PlanningStand.Reset(); PlanningQueries = 0; bPlanningExhausted = false;
 bCounted = true; Outcome = TEXT("endpoint not standable");
 TGuardValue<bool> PlanningScope(bPlanning, true);
 if (!IsStandable(From) || !IsStandable(To)) return {};
 const bool bRoof = RoofLayer(From);
 // STALL-ROUTES-20261125 (s47.alien.RoswellLiftGround): a point is planted near the start's height, as before; when nothing is there,
 // near NearY (the previous point's, where the route has one) and then on the ground the place says is there. Before, a route whose
 // ground rose or fell more than 0.8 m from its start (Floor's own fallback) lost its support part way and was no route at all.
 const bool bLiftGround = !bRoof && CVarLiftGround.GetValueOnGameThread() != 0;
 auto LiftNear = [this, &From, bLiftGround](const FVector2D& P, double NearY) -> TOptional<FVector>
 {
  FVector V(P.X, From.Y, P.Y);
  // ROSWELL-HITS-20261125 (s47.alien.RoswellLiftNearFirst): near the point before first (a stair's tread, a ramp's), then near the start's
  const bool bNear = bLiftGround && FMath::IsFinite(NearY) && FMath::Abs(NearY - From.Y) > .01;
  const bool bNearFirst = bNear && CVarLiftNearFirst.GetValueOnGameThread() != 0;
  TOptional<double> Y;
  if (bNearFirst) { FVector N = V; N.Y = NearY; if (!RoofLayer(N)) Y = Floor(N); }
  if (!Y.IsSet()) Y = Floor(V);
  if (!Y.IsSet() && bLiftGround)
  {
   if (bNear && !bNearFirst) { FVector N = V; N.Y = NearY; if (!RoofLayer(N)) Y = Floor(N); }
   if (!Y.IsSet()) Y = FloorOrGround(V);
  }
  if (!Y.IsSet()) return {};
  V.Y = Y.GetValue(); return V;
 };
 auto Lift = [&LiftNear, &From](const FVector2D& P) -> TOptional<FVector> { return LiftNear(P, From.Y); };
 TArray<FVector2D> Route;
 // PATH-TEST2-20261125 (s47.alien.RoswellSharedSampled): the grid asked first; where its straight line is no firm walk the straight
 // physical attempt (every 0.2 m until it is refused, up to ~30 queries a metre) is not made
 const bool bSampled = !bRoof && S47AlienPath::SharedOn() && CVarSharedSampled.GetValueOnGameThread() != 0;
 const S47AlienPath::FGrid* SampledGrid = bSampled ? FS47AlienPathWorld::Use(M) : nullptr;
 const bool bSkipDirect = SampledGrid && SampledGrid->In(Flat(From)) && SampledGrid->In(Flat(To)) && !SampledGrid->Line(Flat(From), Flat(To), nullptr, true);
 TArray<FVector> SharedFeet; // (the shared way's proved points, when sampled: the route itself)
 // The common open-ground/roof case needs no graph or candidate collision pass.
 Method = TEXT("direct");
 if (!bSkipDirect && MoveAllowed(From, To)) Route.Add(Flat(To));
 else
 {
 Outcome = TEXT("native query budget");
 if (bPlanningExhausted) return {};
 // ALIEN-PATH-20261124 (s47.alien.SharedPathing; S47AlienPath.h): the shared way over the grid of the place is offered first: the
 // whole way round by the doors, where the graph below looks only a local detour far. Every leg of it is still proved by this
 // body's own physical test (MoveAllowed), so it can go nowhere it could not go before; a way that fails it, or that does not end
 // where it is going, is dropped and the graph is asked as before, with its query budget as it stood.
 bool bShared = false;
 if (!bRoof && S47AlienPath::SharedOn())
 {
  LastShared = TEXT("no grid here");
  if (const S47AlienPath::FGrid* Grid = bSampled ? SampledGrid : FS47AlienPathWorld::Use(M))
  {
   TArray<FVector2D> Way;
   // STALL-ROUTES-20261125 (s47.alien.RoswellFirmWay): only over ground the walk may stand on (GroundAllowed refuses the rest)
   const bool bFirm = CVarFirmWay.GetValueOnGameThread() != 0;
   LastShared = !Grid->In(Flat(From)) || !Grid->In(Flat(To)) ? TEXT("an end outside the grid") : TEXT("no firm way on the grid");
   if (Grid->In(Flat(From)) && Grid->In(Flat(To)) && Grid->Path(Flat(From), Flat(To), Way, nullptr, bFirm) && Way.Num() > 0 && FVector2D::Distance(Way.Last(), Flat(To)) < .05)
   {
    const int32 QueriesWere = PlanningQueries;
    bShared = true;
    if (bSampled)
    {
     // PATH-TEST2-20261125: the same physical test as MoveAllowed's, at points SharedSampleM apart along each leg (the capsule is swept
     // the whole way between two, so nothing solid is passed over; a climb of more than MaxStep between two is looked at every 0.2 m),
     // each point planted where the route will stand; so ~14 queries a metre, not ~30, and the points are the route
     const TArray<FS47Rect> Obstacles = Blocks(false);
     const bool bApron = CVarRampApron.GetValueOnGameThread() != 0;
     FVector Prev = From;
     // the physical test of one point from Prev: null when it may stand there and step there, else why not
     const auto Check = [&](const FVector2D& Q, FVector& Out) -> const TCHAR*
     {
      const auto Next = LiftNear(Q, Prev.Y);
      if (!Next.IsSet()) return TEXT("a leg refused: no floor");
      const FVector N = Next.GetValue();
      if (FMath::Abs(N.Y - Prev.Y) > MaxStep) return TEXT("a leg refused: a step too high");
      if (!GroundAllowed(N)) return TEXT("a leg refused: ground the walk refuses");
      for (const FS47Rect& R : Obstacles) if (Inside(R, N, Radius)) return TEXT("a leg refused: a collider");
      // SARO-RAMP-20261126 (s47.alien.RampApron): the whole line between the two kept a body's radius and a few cm off every collider
      // rect (a body walks it in small steps, each refused within its radius of one: the door test's body stood for good on the padded
      // edge of the ramp's north rail at -10.71 6.92), and the walk's own 0.2 m steps on ground it allows (no native query either)
      // (on the yard's level only, either end under the floor's -0.3 m: the ramp's foot, its rails; SARO's doorways at its floor are
      // proved as before; the south door's runs were 3 of 3 with 0 and 2 of 5 with this everywhere, each refused at the threshold)
      if (bApron && !Prev.Equals(N, .001) && (Prev.Y < -.3 || N.Y < -.3))
      {
       for (const FS47Rect& R : Obstacles)
        if (SegmentInside(R, Prev, N, Radius + (Inside(R, Prev, Radius + ApronMarginM) ? 0. : ApronMarginM))) return TEXT("a leg refused: the line between runs by a collider");
       const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(Flat(Prev), Flat(N)) / .20));
       for (int32 S = 1; S < Steps; ++S)
        if (!GroundAllowed(FMath::Lerp(Prev, N, double(S) / Steps))) return TEXT("a leg refused: ground the walk refuses at a 0.2 m step");
      }
      if (!BodyClear(Prev, N)) return TEXT("a leg refused: something solid in the sweep");
      // REVIEW5-20261125: half-way between two points too (one trace, the planning cache's): a ditch or a gap narrower than the
      // half-metre step, or a strip of ground the walk refuses, is not stepped over
      if (!Prev.Equals(N, .001))
      {
       const FVector Half = (Prev + N) * .5;
       if (!GroundAllowed(Half)) return TEXT("a leg refused: ground the walk refuses half-way");
       const auto Mid = Support(Half);
       if (!Mid.IsSet() || FMath::Abs(Mid.GetValue() - Half.Y) > MaxStep) return TEXT("a leg refused: no ground half-way");
      }
      for (const FVector& Offset : {FVector(.16, 0, 0), FVector(-.16, 0, 0), FVector(0, 0, .16), FVector(0, 0, -.16)})
      {
       const auto Edge = Support(N + Offset);
       if (!Edge.IsSet() || FMath::Abs(Edge.GetValue() - N.Y) > MaxStep) return TEXT("a leg refused: the sole unsupported");
      }
      Out = N; return nullptr;
     };
     // ROSWELL-SWEEP-20261125 (s47.alien.RoswellSweepFix): the grid knows only the walk's collider rects; the capsule meets every shown
     // mesh, and some stand out past their rects (a handrail post at SARO's steps, the wing's plinth, a fence post). Where a point is
     // refused, a side step across the leg (away from what was hit first) is tried, proved the same way and by the grid's firm line
     // from the point before, and kept (Bias) for the leg's next points; the way's last point (To) is never moved.
     const bool bSweepFix = CVarSweepFix.GetValueOnGameThread() != 0;
     FVector2D Perp(0, 1);
     double Bias = 0;
     const auto Sample = [&](const FVector2D& Q, bool bEnd) -> bool
     {
      LastSharedAt = Q;
      FVector N;
      if (bSweepFix && !bEnd && Bias != 0)
      {
       const FVector2D B = Q + Perp * Bias;
       if (SampledGrid->Line(Flat(Prev), B, nullptr, true) && !Check(B, N)) { SharedFeet.Add(N); Prev = N; return true; }
      }
      const TCHAR* Why = Check(Q, N);
      if (!Why) { Bias = 0; SharedFeet.Add(N); Prev = N; return true; }
      const bool bSolid = FCString::Strcmp(Why, TEXT("a leg refused: something solid in the sweep")) == 0;
      const FVector BlockWas = BlockAt;
      if (bSolid) LastSharedHit = DescribeBlock();
      if (bSweepFix && !bEnd && LastSharedSteps < SweepFixMaxSteps && !bPlanningExhausted)
      {
       // away from what the capsule hit first (when it hit something), else either way
       const double Away = bSolid && FVector2D::DotProduct(Perp, Q - Flat(BlockWas)) < 0 ? -1. : 1.;
       for (const double Side : {.15 * Away, -.15 * Away, .30 * Away, -.30 * Away, .45 * Away, -.45 * Away})
       {
        if (bPlanningExhausted) break;
        if (FMath::IsNearlyEqual(Side, Bias)) continue; // (tried above)
        const FVector2D B = Q + Perp * Side;
        if (!SampledGrid->Line(Flat(Prev), B, nullptr, true) || Check(B, N)) continue;
        Bias = Side; ++LastSharedSteps; LastSharedHit.Reset();
        SharedFeet.Add(N); Prev = N; return true;
       }
      }
      LastShared = Why;
      if (bSweepFix && !bEnd && LastSharedSteps < SweepFixMaxSteps) LastSharedHit += LastSharedHit.IsEmpty() ? TEXT("no side step within 0.45 m") : TEXT("; no side step within 0.45 m");
      return false;
     };
     FVector2D LegFrom = Flat(From);
     for (int32 Leg = 0; bShared && Leg < Way.Num(); ++Leg)
     {
      const FVector2D P = Way[Leg];
      const int32 Count = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(LegFrom, P) / SharedSampleM));
      const FVector2D Dir = (P - LegFrom).GetSafeNormal();
      if (!Dir.IsNearlyZero()) Perp = FVector2D(-Dir.Y, Dir.X);
      Bias = 0;
      const bool bLastLeg = Leg == Way.Num() - 1;
      for (int32 I = 1; bShared && I <= Count && !bPlanningExhausted; ++I)
      {
       const FVector2D A = FMath::Lerp(LegFrom, P, double(I - 1) / Count), Q = FMath::Lerp(LegFrom, P, double(I) / Count);
       const bool bEnd = bLastLeg && I == Count;
       // a climb between the two: the finer way (0.2 m), as before
       const auto Probe = LiftNear(Q, Prev.Y);
       if (Probe.IsSet() && FMath::Abs(Probe.GetValue().Y - Prev.Y) > MaxStep)
       {
        const int32 Fine = FMath::Max(2, FMath::CeilToInt(FVector2D::Distance(A, Q) / .20));
        for (int32 F = 1; bShared && F <= Fine && !bPlanningExhausted; ++F) bShared = Sample(FMath::Lerp(A, Q, double(F) / Fine), bEnd && F == Fine);
       }
       else bShared = Sample(Q, bEnd);
      }
      LegFrom = P;
     }
     if (bPlanningExhausted) LastShared = TEXT("native query budget");
     else if (bShared) LastShared = TEXT("proved, sampled");
    }
    else
    {
    FVector2D At = Flat(From);
    double AtY = From.Y;
    for (const FVector2D& P : Way)
    {
     const auto X = LiftNear(At, AtY), Y = LiftNear(P, AtY);
     if (!X.IsSet() || !Y.IsSet() || !MoveAllowed(X.GetValue(), Y.GetValue())) { bShared = false; LastSharedAt = P; LastShared = bPlanningExhausted ? TEXT("native query budget") : TEXT("a leg refused"); break; }
     At = P; AtY = Y.GetValue().Y;
    }
    if (bShared) LastShared = bPlanningExhausted ? TEXT("native query budget") : TEXT("proved, every 0.2 m");
    }
    LastSharedQueries = PlanningQueries - QueriesWere;
    if (bShared && !bPlanningExhausted) { Method = TEXT("shared"); Route = MoveTemp(Way); }
    else { bShared = false; SharedFeet.Reset(); PlanningQueries = QueriesWere; bPlanningExhausted = false; }
   }
  }
 }
 if (!bShared)
 {
 Method = TEXT("graph");
 TArray<FVector2D> Seeds;
 for (const FPoint& P : Candidates((From + To) * .5, M->Web->Area(), bRoof)) Seeds.Add(Flat(P.Pos));
 if (bPlanningExhausted) return {};
 Route = FS47ThreatNavigation::FindPath(Flat(From), Flat(To), Seeds, Blocks(bRoof), Radius,
  [this, &Lift](const FVector2D& A, const FVector2D& B)
  {
   const auto X = Lift(A), Y = Lift(B);
   return X.IsSet() && Y.IsSet() && MoveAllowed(X.GetValue(), Y.GetValue());
  });
 }
 }
 Outcome = bPlanningExhausted ? TEXT("native query budget") : TEXT("no complete graph route");
 if (bPlanningExhausted || Route.IsEmpty()) return {};
 Outcome = TEXT("support lost while lifting route");
 TArray<FVector> Result;
 FVector Previous = From;
 // PATH-TEST2-20261125: a shared way proved by samples is its proved points (each planted where it stands)
 if (SharedFeet.Num() > 0) Result = MoveTemp(SharedFeet);
 // Densify returned 3D path so a raised strip/ramp's height is not interpolated as flat.
 else for (const FVector2D& P : Route)
 {
  const auto End = LiftNear(P, Previous.Y);
  if (!End.IsSet()) return {};
  const FVector Begin = Previous;
  const int32 Count = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(Flat(Begin), P) / .20));
  for (int32 I = 1; I <= Count; ++I)
  {
   const auto Next = LiftNear(FMath::Lerp(Flat(Begin), P, double(I) / Count), Previous.Y);
   if (!Next.IsSet() || FMath::Abs(Next.GetValue().Y - Previous.Y) > MaxStep) return {};
   Result.Add(Next.GetValue()); Previous = Next.GetValue();
  }
 }
 // Keep measured ramps/height transitions but collapse truly linear runs. The brain
 // accepts <=96 points; a 35m flat path must not fail merely because it was sampled.
 TArray<FVector> Compact;
 FVector Anchor = From;
 int32 Begin = 0;
 while (Begin < Result.Num())
 {
  int32 End = Begin;
  for (int32 Candidate = Begin + 1; Candidate < Result.Num(); ++Candidate)
  {
   const FVector D = Result[Candidate] - Anchor;
   const double LengthSq = D.SizeSquared();
   bool bLinear = LengthSq > 1e-9;
   for (int32 J = Begin; bLinear && J < Candidate; ++J)
   {
    const double T = FVector::DotProduct(Result[J] - Anchor, D) / LengthSq;
    bLinear = T >= 0 && T <= 1 && FVector::DistSquared(Result[J], Anchor + D * T) <= .008 * .008;
   }
   if (!bLinear) break;
   End = Candidate;
  }
  Compact.Add(Result[End]); Anchor = Result[End]; Begin = End + 1;
 }
 if (bPlanningExhausted) { Outcome = TEXT("native query budget"); return {}; }
 if (Compact.Num() > 96) { Outcome = TEXT("too many compact waypoints"); return {}; }
 Outcome = TEXT("complete native route"); ReturnedPoints = Compact.Num();
 return Compact;
}

bool FS47RoswellWorld::ClearSight(const FVector& Eye, const FVector& Target) const
{
 if (!Finite(Eye) || !Finite(Target) || !M || !M->Web || !M->Web->GetWorld()) return false;
 auto Q = Query(IgnoredComponents);
 for (int32 I = 0; I < 16; ++I)
 {
  FHitResult H;
  if (!M->Web->GetWorld()->LineTraceSingleByChannel(H, S47Three::ToUE(Eye), S47Three::ToUE(Target), ECC_Visibility, Q)) return true;
  UPrimitiveComponent* C = H.GetComponent();
  if (!C) return false;
  bool bTransparent = false;
  if (const UMaterialInterface* Mat = C->GetMaterial(FMath::Max<int32>(0, H.ElementIndex)))
  {
   float Opacity = 1; Mat->GetScalarParameterValue(TEXT("Opacity"), Opacity);
   bTransparent = Mat->GetBlendMode() == BLEND_Additive || (Mat->GetBlendMode() == BLEND_Translucent && Opacity < .5f);
  }
  // Hidden source/proxy walls remain solid unless deliberately collision-disabled by their owner. Not so the parts of an area that
  // is not shown (SCEN-K-FIX3-20261122, AS47Web::OutOfArea: the old road's land by the trough, a metre over the road's ground).
  if (!bTransparent && !M->Web->OutOfArea(C)) return false;
  Q.AddIgnoredComponent(C);
 }
 return false;
}

TArray<FS47RoswellWorld::FPoint> FS47RoswellWorld::Candidates(const FVector& Near, const FString& Scene, bool bRoof) const
{
 TArray<FPoint> Out;
 if (!M || !M->Web || Scene != M->Web->Area() || !Finite(Near)) return Out;
 auto Add = [this, &Out, bRoof](const TCHAR* Id, double X, double Y, double Z, bool bCover, bool bWindow)
 {
  FVector P(X, Y, Z);
  const auto FloorY = Floor(P);
  if (bRoof && RoofDiagnostics())
  {
   static TSet<FString> Logged;
   if (!Logged.Contains(Id))
   {
    Logged.Add(Id);
    FHitResult H; const auto Q = Query(IgnoredComponents);
    const bool Hit = M->Web->GetWorld()->LineTraceSingleByChannel(H, S47Three::ToUE(X, 4.6, Z), S47Three::ToUE(X, 2.7, Z), ECC_Visibility, Q);
    const auto* C = H.GetComponent(); const auto* N = M->Web->Node(M->Web->NodeOf(C));
    UE_LOG(LogTemp, Display, TEXT("S47: Roswell roof support id=%s narrow=%d y=%.3f broad=%d broadY=%.3f component=%s node=%s visible=%d normal=%s"),
     Id, FloorY.IsSet() ? 1 : 0, FloorY.Get(0.), Hit ? 1 : 0, S47Three::ToThree(H.ImpactPoint).Y,
     *GetNameSafe(C), N ? *N->Name : TEXT("none"), C && C->IsVisible() ? 1 : 0, *H.ImpactNormal.ToCompactString());
   }
  }
  if (!FloorY.IsSet()) return;
  P.Y = FloorY.GetValue();
  if (IsStandable(P)) Out.Add({Id, P, bCover, bRoof, bWindow});
 };
 // A visit at a site out in the world: the open ground round the player, wherever that is.
 if (!bRoof && M->Freeform && M->Freeform->FarmSite && M->Freeform->FarmSite->VisitWantsGround())
 {
  for (double R : {12., 16., 20., 24.}) for (int32 I = 0; I < 12; ++I)
  {
   const double A = I * PI / 6 + R;
   Add(TEXT("site-ground"), Near.X + FMath::Cos(A) * R, Near.Y + .3, Near.Z + FMath::Sin(A) * R, true, false);
  }
  return Out;
 }
 if (bRoof)
 {
  if (Scene != TEXT("saro")) return Out;
  // Paths stay on the actual Annex slab, around its raised equipment, above the occupied rooms.
  Add(TEXT("roof-west-north"), -5.7, 3.2, 5.4, true, false);
  Add(TEXT("roof-mid-north"), -2.2, 3.2, 5.4, false, false);
  Add(TEXT("roof-east-north"), 1.65, 3.2, 5.4, true, false);
  Add(TEXT("roof-east-middle"), 1.65, 3.2, 7.6, false, false);
  Add(TEXT("roof-east-south"), 1.65, 3.2, 10.2, true, false);
  Add(TEXT("roof-mid-south"), -2.2, 3.2, 10.2, false, false);
  Add(TEXT("roof-west-south"), -5.7, 3.2, 10.2, true, false);
  Add(TEXT("roof-west-middle"), -5.7, 3.2, 7.5, true, false);
  Add(TEXT("roof-middle"), -1.4, 3.2, 7.6, false, false);
  return Out;
 }
 if (Scene == TEXT("saro") && FMath::Abs(Near.X) < 50 && FMath::Abs(Near.Z) < 40)
 {
  // Native support validates these approaches to the three authored changes
  // between desert (-.6) and the plinth (0). Collider corners alone cannot
  // discover the middle of a ramp; jumping straight over its .6m curb is invalid.
  Add(TEXT("visitor-ramp-low"), -10.95, -.6, 5.7, false, false);
  Add(TEXT("visitor-ramp-mid"), -9.1, -.3, 5.7, false, false);
  Add(TEXT("visitor-ramp-high"), -7.3, 0, 5.7, false, false);
  Add(TEXT("yard-ramp-low"), 9.8, -.6, 16.95, false, false);
  Add(TEXT("yard-ramp-mid"), 9.8, -.3, 14.5, false, false);
  Add(TEXT("yard-ramp-high"), 9.8, 0, 12.1, false, false);
  Add(TEXT("array-steps-low"), 6.7, -.6, -12, false, false);
  Add(TEXT("array-steps-mid"), 7.55, -.3, -12, false, false);
  Add(TEXT("array-steps-high"), 8.4, 0, -12, false, false);
  Add(TEXT("window-west"), -4.5, 0, -5.25, false, true);
  Add(TEXT("window-east"), .9, 0, -5.25, false, true);
  Add(TEXT("control-corner"), 6.95, -.6, -5.25, true, false);
  Add(TEXT("control-east"), 7.3, -.6, -3, false, false);
  Add(TEXT("control-west"), -7.2, -.6, -3.5, true, false);
  Add(TEXT("yard-west"), -7.3, -.6, 8, true, false);
  Add(TEXT("yard-south"), -2.7, -.6, 11.9, true, false);
  Add(TEXT("yard-east"), 4.3, -.6, 8, true, false);
  Add(TEXT("annex-side"), 3.1, -.6, 6.5, true, false);
  Add(TEXT("passing-bay"), 8.3, 0, 5.4, false, false);
  Add(TEXT("wing-corner"), 19.75, -.6, -6.35, true, false);
 }
 // These points use Near's world frame, not SARO-local anchors copied into the road/diner.
 // Native floors, the active walk zones and colliders reject scenery and inaccessible interiors.
 for (int32 Ring = 0; Ring < 3; ++Ring)
  for (int32 I = 0; I < 8; ++I)
  {
   const double Angle = I * UE_PI / 4, R = 2.6 + Ring * 2.9;
   const FString Id = FString::Printf(TEXT("local-%d-%d"), Ring, I);
   Add(*Id, Near.X + FMath::Cos(Angle) * R, Near.Y, Near.Z + FMath::Sin(Angle) * R, false, false);
  }
 return Out;
}
