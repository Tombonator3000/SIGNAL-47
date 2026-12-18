// MESA-DINER-V2: Tom's Tripo diner shell on the measured plan (S47MesaDinerV2.h, Tools/mesadinerv2).
#include "S47MesaDinerV2.h"
#include "S47FreeformTerrain.h"
#include "S47GroundEdits.h"
#include "S47Inter.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Obj.h"
#include "S47RoadTerrain.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47TownLevel.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Level.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "S47Relief.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Algo/Reverse.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MesaDinerV2, Log, All);

namespace S47MesaDinerV2Local
{
 using S47MesaDinerV2::FPlanRect;
 // plan.py's numbers (Tools/mesadinerv2/plan.py; `python3 plan.py` prints its side)
 constexpr double Wall = .20, Partition = .15, Clear = 2.85, KitchenY = 7.00, ToiletX = 15.55, Radius = .27;
 constexpr double MinAisle = 1.33, MinHead = 2.10, MinSideWalk = 1.35, DoorHead = 2.20;
 const FPlanRect Counter{3.15, 12.95, 6.39, 7.00, TEXT("counter")};
 const FPlanRect WindowWest{1.10, 7.60, .30, 1.77, TEXT("windowBooths:west")};
 const FPlanRect WindowEast{10.15, 15.85, .30, 1.77, TEXT("windowBooths:east")};
 const FPlanRect Mid{3.00, 14.80, 3.48, 5.06, TEXT("midBooths")};
 const FPlanRect Jukebox{16.87, 17.60, 2.59, 3.61, TEXT("jukebox")};
 const FPlanRect Payphone{.20, .53, 1.23, 1.96, TEXT("payphone")};
 const FPlanRect Apron{18.00, 20.75, 3.90, 7.00, TEXT("apron")};
 const FPlanRect Hatch{6.40, 11.40, 1.00, 2.10, TEXT("hatch")}; // x0, x1, sill, head (Y0/Y1 carry the heights)
 const TCHAR* const Dest = TEXT("/Game/Licensed/Tripo20261115/Diner/");
 const TCHAR* const Names[] = {TEXT("SM_MesaV2_Shell"), TEXT("SM_MesaV2_Walls"), TEXT("SM_MesaV2_Floor"), TEXT("SM_MesaV2_Counter"), TEXT("SM_MesaV2_Booths"),
  TEXT("SM_MesaV2_Kitchen"), TEXT("SM_MesaV2_DoorsStaff"), TEXT("SM_MesaV2_Glass"), TEXT("SM_MesaV2_DoorD02"), TEXT("SM_MesaV2_DoorD03")};
 constexpr int32 WallsPart = 1, GlassPart = 7, StaffDoorsPart = 6;
 // The hinged leaves' pivots (plan): D02 and D03, parts 8 and 9; every other part is pivoted at the site origin.
 const FVector2D Hinges[] = {FVector2D(18.0, 6.00), FVector2D(12.20, 10.0)};
 // Today's three fluorescent fittings (Tools/mesadiner/diner_geometry.py: steel box 0.59 x 2.75 at bx -2, by -5/0/5) again under V2's
 // ceiling: a chrome housing on the ceiling and a diffuser under it in the old kit's own materials; Three tz of each.
 const double TubeZ[] = {-5.0, 0.0, 5.0};
 const TCHAR* const TubeHousing = TEXT("/Game/MesaDiner/Materials/M_Mesa_Chrome.M_Mesa_Chrome");
 const TCHAR* const TubeDiffuser = TEXT("/Game/MesaDiner/Materials/M_Mesa_Fluorescent.M_Mesa_Fluorescent");
 // The web export's walk zones outside the diner (plan terms: the lot, the front walk, the way up to D01), which stay in the live
 // walk sets, for the plan-only route test. (REFACTOR-C-20261119: the old kit's "inside" zone is gone; V2's hall covers it.)
 TArray<FPlanRect> LotZones()
 {
  return {{-7.0, 25.0, -14.70, -.80, TEXT("lot")}, {-.40, 18.40, -1.70, .45, TEXT("walk")}, {8.40, 9.60, -1.30, 1.30, TEXT("door")}};
 }
 bool In(const FPlanRect& R, double X, double Y) { return X >= R.X0 && X <= R.X1 && Y >= R.Y0 && Y <= R.Y1; }
 FPlanRect P(double X0, double X1, double Y0, double Y1, const TCHAR* Id) { FPlanRect R; R.X0 = X0; R.X1 = X1; R.Y0 = Y0; R.Y1 = Y1; R.Id = Id; return R; }
 // MESA-DINER-V2-GROUND (audit 15 Nov: the land outside D02 was 0.21 m under the floor): a planed concrete walk outside D02 and D03 (the
 // east walk with the apron in it, and the rear landing D03 opens onto) with its top at WalkTop under the floor, down to WalkDepth, and
 // three 0.11 m steps of 0.40 m on its open sides down to the land: no step between the floor and the land over 0.15 m. The same
 // rectangles go to the land itself as a pad (S47GroundEdits, as the town's sites do): SurfaceY follows it while Freeform's relief is
 // on, plants keep off it, and Tools/freeformterrain/site_ground.py can cut it into the ground mesh.
 constexpr double WalkTop = -.03, WalkDepth = .60, StepRise = .11, StepRun = .40, PadUnder = .02, PadBank = 1.5;
 constexpr int32 WalkSteps = 3;
 const TCHAR* const GroundId = TEXT("mesaDinerV2");
 // a walk and the sides it steps down on (-x, +x, -y, +y; the east walk's -x side is the shell's east wall and the old porch walk)
 struct FOutWalk { FPlanRect R; bool Open[4]; };
 const FOutWalk OutWalks[] = {{{18.00, 20.75, -.80, 11.60, TEXT("walk:east")}, {false, true, true, true}},
  {{11.70, 18.00, 10.00, 11.60, TEXT("walk:landing")}, {true, false, false, true}}};
 // a walk grown by K steps on its open sides (K 0: the walk itself)
 FPlanRect Stepped(const FOutWalk& W, int32 K)
 {
  FPlanRect R = W.R; const double D = K * StepRun;
  R.X0 -= W.Open[0] ? D : 0; R.X1 += W.Open[1] ? D : 0; R.Y0 -= W.Open[2] ? D : 0; R.Y1 += W.Open[3] ? D : 0;
  return R;
 }
 TArray<FS47Rect> World(const TArray<FPlanRect>& Rs, const FVector& O) { TArray<FS47Rect> Out; for (const FPlanRect& R : Rs) Out.Add(S47MesaDinerV2::ToWorld(R, O)); return Out; }
 TArray<FVector2D> Reversed(TArray<FVector2D> Pts) { Algo::Reverse(Pts); return Pts; }
 TArray<FS47Rect> Join(TArray<FS47Rect> A, const TArray<FS47Rect>& B) { A.Append(B); return A; }
 bool Whole(const UStaticMesh* Mesh)
 {
  if (!Mesh || Mesh->GetNumLODs() < 1 || Mesh->GetNumTriangles(0) <= 0 || Mesh->GetStaticMaterials().Num() < 1) return false;
  for (int32 Slot = 0; Slot < Mesh->GetStaticMaterials().Num(); ++Slot) if (!Mesh->GetMaterial(Slot)) return false;
  return true;
 }
}


FVector S47MesaDinerV2::HatchLight()
{
 using namespace S47MesaDinerV2Local;
 return ThreeLocal((Hatch.X0 + Hatch.X1) / 2 - .01, KitchenY + .07, Hatch.Y1 - .05); // Y1: the hatch's head (see Hatch)
}

void S47MesaDinerV2::ReviewCamera(double& X, double& Z, double& Yaw, double& Pitch)
{
 // the root as BuildMesaDiner's (S47MesaDiner.cpp Origin)
 const FVector L = ThreeLocal(10.50, 2.60, 0);
 X = 7979.95 + L.X; Z = 1999.95 + L.Z; Yaw = UE_DOUBLE_HALF_PI; Pitch = -.10;
}

const TArray<S47MesaDinerV2::FOpening>& S47MesaDinerV2::Openings()
{
 static const TArray<FOpening> O = {
  {TEXT("D01"), TEXT("front"), 8.40, 9.60, 2.20}, {TEXT("D02"), TEXT("east"), 4.80, 6.00, 2.20}, {TEXT("D03"), TEXT("back"), 12.20, 13.35, 2.20},
  {TEXT("D04"), TEXT("kitchen"), 1.30, 2.35, 2.20}, {TEXT("D05"), TEXT("kitchen"), 14.15, 15.25, 2.20}, {TEXT("D06"), TEXT("kitchen"), 16.10, 17.15, 2.20}};
 return O;
}

TArray<S47MesaDinerV2::FPlanRect> S47MesaDinerV2::Walls()
{
 using namespace S47MesaDinerV2Local;
 TArray<FPlanRect> Out;
 auto Run = [&](const TCHAR* WallId, bool bAlongX, double F0, double F1, double A0, double A1)
 {
  TArray<TPair<double, double>> Cuts;
  for (const FOpening& O : Openings()) if (FCString::Strcmp(O.Wall, WallId) == 0) Cuts.Add({O.A0, O.A1});
  Cuts.Sort([](const TPair<double, double>& A, const TPair<double, double>& B) { return A.Key < B.Key; });
  double At = A0;
  auto Put = [&](double B0, double B1) { if (B1 - B0 > 1e-6) Out.Add(bAlongX ? P(B0, B1, F0, F1, WallId) : P(F0, F1, B0, B1, WallId)); };
  for (const auto& C : Cuts) { Put(At, C.Key); At = C.Value; }
  Put(At, A1);
 };
 Run(TEXT("front"), true, 0, Wall, 0, 18);
 Run(TEXT("back"), true, 10 - Wall, 10, 0, 18);
 Run(TEXT("west"), false, 0, Wall, 0, 10);
 Run(TEXT("east"), false, 18 - Wall, 18, 0, 10);
 Run(TEXT("kitchen"), true, KitchenY, KitchenY + Partition, Wall, 18 - Wall);
 Out.Add(P(ToiletX, ToiletX + Partition, KitchenY + Partition, 10 - Wall, TEXT("toilet")));
 return Out;
}

TArray<S47MesaDinerV2::FPlanRect> S47MesaDinerV2::Furniture()
{
 using namespace S47MesaDinerV2Local;
 return {Counter, WindowWest, WindowEast, Mid, Jukebox, Payphone,
  P(.20, 11.80, 9.15, 9.80, TEXT("kitchen:backCounter")), P(4.00, 7.00, 7.90, 8.60, TEXT("kitchen:range")),
  P(17.10, 17.80, 9.10, 9.80, TEXT("toilet:wc")), P(15.70, 16.25, 9.40, 9.80, TEXT("toilet:basin"))};
}

TArray<S47MesaDinerV2::FPlanRect> S47MesaDinerV2::Leaves()
{
 using namespace S47MesaDinerV2Local;
 // as prepare.py's leaf(): 4.5 cm leaves, 4 cm short of the opening, open 90 degrees
 return {P(18.00, 19.16, 6.00, 6.045, TEXT("leaf:D02")), P(12.155, 12.20, 10.00, 11.11, TEXT("leaf:D03")),
  P(1.255, 1.30, 7.15, 8.16, TEXT("leaf:D04")), P(15.25, 15.295, 7.15, 8.21, TEXT("leaf:D05")), P(17.15, 17.195, 7.15, 8.16, TEXT("leaf:D06"))};
}

TArray<S47MesaDinerV2::FPlanRect> S47MesaDinerV2::Zones()
{
 using namespace S47MesaDinerV2Local;
 return {P(.20, 17.80, .20, KitchenY, TEXT("hall")), P(.20, ToiletX, KitchenY, 10 - Wall, TEXT("kitchen")), P(ToiletX + Partition, 18 - Wall, KitchenY, 10 - Wall, TEXT("toilet")),
  // MESA-DINER-V2-20261119: the walker stands only where its whole radius (0.27) is inside a zone (AS47Walker::Inside), so a door's
  // zone reaches 0.65 m past each face of its wall: the 0.40 m D02 and D03 strips left no place to stand between the hall and the
  // apron or the kitchen and the landing, and D04-D06 had none (the walk audit stuck at x 17.53 / 18.27, y 6.73, 9.53 / 10.27); the
  // east walk reaches 0.6 m into the lot for the same reason
  P(17.15, 18.65, 4.80, 6.00, TEXT("D02")), Apron, P(18.00, 20.75, -1.40, 11.60, TEXT("eastWalk")), P(11.70, 20.75, 10.00, 11.60, TEXT("rearLanding")),
  P(12.20, 13.35, 9.15, 10.65, TEXT("D03")), P(1.30, 2.35, 6.35, 7.80, TEXT("D04")), P(14.15, 15.25, 6.35, 7.80, TEXT("D05")), P(16.10, 17.15, 6.35, 7.80, TEXT("D06"))};
}

const TArray<S47MesaDinerV2::FMove>& S47MesaDinerV2::Moves()
{
 static const TArray<FMove> M = {
  {TEXT("proxies.menu"), 12.20, 6.97, 1.85, TEXT("menu board on the kitchen wall's hall face, east of the hatch (Dressing's menu)")},
  {TEXT("proxies.counter"), 9.00, 6.70, .87, TEXT("counter front")},
  {TEXT("proxies.coffee"), 10.15, 6.52, 1.18, TEXT("coffee pot on the counter")},
  {TEXT("proxies.waitress"), 9.00, 7.45, 1.17, TEXT("behind the serving hatch")},
  {TEXT("proxies.driver"), 6.24, 4.55, .78, TEXT("mid booth bench")},
  {TEXT("objs.coffeePot"), 10.15, 6.50, 1.00, TEXT("counter top")},
  {TEXT("objs.cup"), 8.40, 6.52, 1.00, TEXT("counter top")},
  {TEXT("objs.regularCup"), 12.40, 6.52, 1.00, TEXT("counter top")},
  {TEXT("objs.waitress"), 9.00, 7.45, 0.00, TEXT("kitchen floor behind the hatch")},
  {TEXT("objs.driver"), 6.24, 4.55, -.30, TEXT("mid booth bench (seat 0.45; the stool was 0.75)")}};
 return M;
}

const TArray<S47MesaDinerV2::FAnchor>& S47MesaDinerV2::Anchors()
{
 // yaw: Three's (0 faces plan +x, pi/2 plan +y); "phone" faces the payphone proxy (0.41, 1.60) from (0.85, 2.15)
 static const TArray<FAnchor> A = {{TEXT("stool"), 9.00, 5.60, UE_DOUBLE_HALF_PI}, {TEXT("phone"), .85, 2.15, FMath::Atan2(1.60 - 2.15, .41 - .85)}};
 return A;
}

FVector S47MesaDinerV2::ThreeLocal(double X, double Y, double H) { return FVector(2.0 - Y, H, 9.0 - X); }

FVector2D S47MesaDinerV2::CounterSpot() { return FVector2D(9.60, 5.55); }

FS47Rect S47MesaDinerV2::ToWorld(const FPlanRect& R, const FVector& O)
{
 FS47Rect W; W.MinX = O.X + 2.0 - R.Y1; W.MaxX = O.X + 2.0 - R.Y0; W.MinZ = O.Z + 9.0 - R.X1; W.MaxZ = O.Z + 9.0 - R.X0; W.Id = TEXT("mesaDinerV2:") + R.Id; return W;
}

const TArray<const TCHAR*>& S47MesaDinerV2::PartPaths()
{
 static const TArray<const TCHAR*> Paths = [] {
  TArray<const TCHAR*> Out;
  static TArray<FString> Keep;
  for (const TCHAR* N : S47MesaDinerV2Local::Names) Keep.Add(FString(S47MesaDinerV2Local::Dest) + N + TEXT(".") + N);
  for (const FString& S : Keep) Out.Add(*S);
  return Out;
 }();
 return Paths;
}

TArray<UStaticMesh*> S47MesaDinerV2::LoadAll()
{
 TArray<UStaticMesh*> Out;
 for (const TCHAR* Path : PartPaths())
 {
  const FString Key(Path);
  UStaticMesh* Mesh = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Key)) ? LoadObject<UStaticMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
  // A redirect to a different model is not the measured kit. Reject before BuildMesaDiner hides the original.
  if (!S47MesaDinerV2Local::Whole(Mesh) || !Mesh->GetPathName().Equals(Key, ESearchCase::CaseSensitive))
  {
   if (Mesh || !Out.IsEmpty()) UE_LOG(LogS47MesaDinerV2, Warning, TEXT("S47: Mesa Diner V2: %s missing or incomplete; the web export's diner stays"), Path);
   return {};
  }
  Out.Add(Mesh);
 }
 return Out;
}

TArray<FString> S47MesaDinerV2::PlanProblems()
{
 using namespace S47MesaDinerV2Local;
 TArray<FString> Bad;
 for (const FOpening& O : Openings())
 {
  if (O.Head < MinHead) Bad.Add(FString::Printf(TEXT("%s clear height %.2f < %.2f"), O.Id, O.Head, MinHead));
  if (O.A1 - O.A0 < 1.0) Bad.Add(FString::Printf(TEXT("%s width %.2f < 1.00"), O.Id, O.A1 - O.A0));
  if (Clear < O.Head + .5) Bad.Add(FString::Printf(TEXT("%s: the ceiling %.2f is too low over it"), O.Id, Clear));
 }
 const TPair<const TCHAR*, double> Aisles[] = {{TEXT("front aisle"), Mid.Y0 - WindowWest.Y1}, {TEXT("counter aisle"), Counter.Y0 - Mid.Y1},
  {TEXT("west cross"), Mid.X0 - Wall}, {TEXT("east cross"), Jukebox.X0 - Mid.X1}};
 for (const auto& A : Aisles) if (A.Value < MinAisle - 1e-6) Bad.Add(FString::Printf(TEXT("%s %.2f < %.2f"), A.Key, A.Value, MinAisle));
 if (Apron.X1 < 20.75 - 1e-6 || Apron.Y0 > 3.90 + 1e-6 || Apron.Y1 < 7.00 - 1e-6 || Apron.X1 - Apron.X0 < MinSideWalk) Bad.Add(TEXT("the side apron is short of x 20.75 over y 3.90..7.00"));
 const FPlanRect Leaf = Leaves()[0];
 if (Apron.X1 - Leaf.X1 < 2 * Radius) Bad.Add(TEXT("no way round D02's open leaf"));
 for (const FOpening& O : Openings()) if (FCString::Strcmp(O.Wall, TEXT("kitchen")) == 0 && O.A0 < ToiletX + Partition && O.A1 > ToiletX) Bad.Add(FString::Printf(TEXT("%s is in the toilet partition"), O.Id));
 if (!(Counter.X0 <= Hatch.X0 && Hatch.X1 <= Counter.X1 && Hatch.Y1 <= Clear)) Bad.Add(TEXT("the hatch is not over the counter"));
 return Bad;
}

bool S47MesaDinerV2::RouteClear(const TArray<FS47Rect>& Colliders, const TArray<FS47Rect>& WalkZones, const TArray<FVector2D>& Pts, const FVector& O, double R, FString& Why)
{
 for (int32 I = 0; I + 1 < Pts.Num(); ++I)
 {
  const FVector2D A = Pts[I], B = Pts[I + 1];
  const int32 Steps = FMath::Max(1, FMath::CeilToInt((B - A).Size() / .1));
  for (int32 S = 0; S <= Steps; ++S)
  {
   const FVector2D Q = A + (B - A) * (double(S) / Steps);
   const FVector L = ThreeLocal(Q.X, Q.Y, 0);
   const double X = O.X + L.X, Z = O.Z + L.Z;
   bool bZone = false;
   // (inside a zone by the walker's whole radius, as AS47Walker::Inside has it; the plain point let the 0.40 m door strips pass)
   for (const FS47Rect& Zr : WalkZones) bZone |= Zr.bEnabled && X >= Zr.MinX + R - 1e-6 && X <= Zr.MaxX - R + 1e-6 && Z >= Zr.MinZ + R - 1e-6 && Z <= Zr.MaxZ - R + 1e-6;
   if (!bZone) { Why = FString::Printf(TEXT("plan (%.2f, %.2f) is in no walk zone"), Q.X, Q.Y); return false; }
   for (const FS47Rect& C : Colliders)
   {
    if (!C.bEnabled || C.MinY > .5 || C.MaxY < .5) continue;
    const double Dx = FMath::Max3(C.MinX - X, 0.0, X - C.MaxX), Dz = FMath::Max3(C.MinZ - Z, 0.0, Z - C.MaxZ);
    if (Dx * Dx + Dz * Dz < (R - 1e-6) * (R - 1e-6)) { Why = FString::Printf(TEXT("plan (%.2f, %.2f) within %.2f m of %s"), Q.X, Q.Y, R, C.Id.IsEmpty() ? TEXT("an unnamed box") : *C.Id); return false; }
   }
  }
 }
 return true;
}

const TArray<FVector2D>& S47MesaDinerV2::RouteGreen()
{
 static const TArray<FVector2D> R = {{9.0, -1.5}, {9.0, 2.6}, {15.8, 2.6}, {15.8, 5.4}, {19.6, 5.4}, {19.6, -1.5}, {9.0, -1.5}};
 return R;
}
const TArray<FVector2D>& S47MesaDinerV2::RouteRust()
{
 static const TArray<FVector2D> R = {{9.0, -1.5}, {9.0, 2.6}, {1.6, 2.6}, {1.6, 5.7}, {15.8, 5.7}, {15.8, 5.4}, {19.6, 5.4}, {19.6, -1.5}, {9.0, -1.5}};
 return R;
}
const TArray<FVector2D>& S47MesaDinerV2::RouteStaff()
{
 // (MESA-DINER-V2-20261119: past the range the line steps back to y 8.45, a metre behind the waitress at the hatch (9.00, 7.45), who has
 // no walk box of her own; the walker went through her on y 7.6)
 static const TArray<FVector2D> R = {{1.6, 5.7}, {1.8, 6.5}, {1.8, 7.6}, {7.45, 7.6}, {7.6, 8.45}, {12.775, 8.45}, {12.775, 10.8}, {19.6, 10.8}, {19.6, -1.5}};
 return R;
}

// MESA-DINER-V2-DRESSING: the dressing on V2's measured faces (S47MesaDinerV2.h, Tools/mesadinerv2/README, Docs/Design/World/MesaDinerV2/Mal).
TArray<S47MesaDinerV2::FPlanRect> S47MesaDinerV2::Tables()
{
 using namespace S47MesaDinerV2Local;
 TArray<FPlanRect> Out;
 // prepare.py's booth_row: a table in the middle of each bay, min(0.80, bay - 1.30) wide, 8 cm in from the row's long sides
 const struct { double X0, X1, Y0, Y1; int32 Bays; } Rows[] = {{WindowWest.X0, WindowWest.X1, WindowWest.Y0, WindowWest.Y1, 3},
  {WindowEast.X0, WindowEast.X1, WindowEast.Y0, WindowEast.Y1, 2}, {Mid.X0, Mid.X1, Mid.Y0, Mid.Y1, 4}};
 for (const auto& R : Rows)
 {
  const double W = (R.X1 - R.X0) / R.Bays, Tw = FMath::Min(.80, W - 1.30);
  for (int32 I = 0; I < R.Bays; ++I) { const double C = R.X0 + (I + .5) * W; Out.Add(P(C - Tw / 2, C + Tw / 2, R.Y0 + .08, R.Y1 - .08, TEXT("table"))); }
 }
 return Out;
}

namespace S47MesaDinerV2Local
{
 using S47MesaDinerV2::FDress;
 // six slim stools tucked to the counter's tile face (y 6.47, under its 8 cm overhang): the counter aisle keeps 1.20 m clear (5.06 .. 6.26)
 constexpr double TableTop = .765, KitchenTop = .92, CounterTop = 1.0, StoolR = .105, StoolY = 6.47 - StoolR;
 const double StoolX[] = {4.20, 5.80, 7.40, 9.00, 10.60, 12.20};
 struct FBox3 { double X0, X1, Y0, Y1, Z0, Z1; };
 FBox3 Foot(const FDress& D)
 {
  if (D.Shape == S47MesaDinerV2::DressText)
  {
   const double X0 = D.Align < 0 ? D.X : D.Align > 0 ? D.X - D.Sx : D.X - D.Sx / 2;
   return {X0, X0 + D.Sx, D.Y - D.Sy / 2, D.Y + D.Sy / 2, D.H - D.Sz / 2, D.H + D.Sz / 2};
  }
  return {D.X - D.Sx / 2, D.X + D.Sx / 2, D.Y - D.Sy / 2, D.Y + D.Sy / 2, D.H, D.H + D.Sz};
 }
 bool Over(const FBox3& A, const FPlanRect& B) { return A.X0 < B.X1 - 1e-6 && A.X1 > B.X0 + 1e-6 && A.Y0 < B.Y1 - 1e-6 && A.Y1 > B.Y0 + 1e-6; }
 bool Within(const FBox3& A, const FPlanRect& B, double Grow) { return A.X0 >= B.X0 - Grow - 1e-6 && A.X1 <= B.X1 + Grow + 1e-6 && A.Y0 >= B.Y0 - Grow - 1e-6 && A.Y1 <= B.Y1 + Grow + 1e-6; }
 bool Touch(const FBox3& A, const FBox3& B, double T) { return A.X0 <= B.X1 + T && A.X1 >= B.X0 - T && A.Y0 <= B.Y1 + T && A.Y1 >= B.Y0 - T && A.Z0 <= B.Z1 + T && A.Z1 >= B.Z0 - T; }
 // the walk lines: plan.py's AISLES 10 cm off the wall faces (the front aisle up to the jukebox), the counter aisle up to the stools'
 // 0.21 m strip at the counter face (1.20 m clear left), the staff route's 0.27 m either side
 TArray<FPlanRect> WalkLines()
 {
  return {P(.30, 16.87, 1.77, 3.48, TEXT("front aisle")), P(3.00, 14.80, 5.06, StoolY - StoolR - .005, TEXT("counter aisle")), P(.30, 3.00, 1.77, 6.90, TEXT("west cross")),
   P(14.80, 16.87, 1.77, 6.90, TEXT("east cross")), P(1.53, 7.72, 7.33, 7.87, TEXT("kitchen staff line")), P(7.18, 13.045, 8.18, 8.72, TEXT("kitchen staff line behind the waitress")),
   P(12.505, 13.045, 8.18, 9.80, TEXT("staff line to D03"))};
 }
 // the door swings: the opening, through the wall and a leaf's length (1.20) on each side
 TArray<FPlanRect> Swings()
 {
  return {P(8.40, 9.60, -1.20, 1.40, TEXT("D01")), P(16.60, 19.20, 4.80, 6.00, TEXT("D02")), P(12.20, 13.35, 8.60, 11.20, TEXT("D03")),
   P(1.30, 2.35, 5.80, 8.35, TEXT("D04")), P(14.15, 15.25, 5.80, 8.35, TEXT("D05")), P(16.10, 17.15, 5.80, 8.35, TEXT("D06"))};
 }
 // MESA-DINER-V2-FACADE (Mal/2): the red cornice on the roof's fascia (plan.py EAVE, ROOF_UNDER, OVERHANG) and the teal stripe round
 // the walls at about 1.1 m, Proud off their faces; the stripe stops at the openings (and the open leaves at their hinges) and the
 // front windows (plan.py WINDOWS, sill 0.90, head 2.35)
 constexpr double Eave = 3.60, RoofUnder = 3.20, Overhang = .25, Proud = .03, StripeLo = 1.05, StripeHi = 1.17, WindowSill = .90, WindowHead = 2.35;
 const double FrontWindows[][2] = {{1.30, 7.40}, {10.35, 15.65}};
 // the spans along a wall the stripe leaves open: (from, to, the bottom of the hole, its head)
 struct FCut { double A0, A1, Lo, Hi; };
 TArray<FCut> FacadeCuts(const TCHAR* WallId)
 {
  TArray<FCut> Cuts;
  for (const S47MesaDinerV2::FOpening& O : S47MesaDinerV2::Openings()) if (FCString::Strcmp(O.Wall, WallId) == 0) Cuts.Add({O.A0 - .05, O.A1 + .05, 0, O.Head});
  if (FCString::Strcmp(WallId, TEXT("front")) == 0) for (const auto& Wn : FrontWindows) Cuts.Add({Wn[0], Wn[1], WindowSill, WindowHead});
  Cuts.Sort([](const FCut& A, const FCut& B) { return A.A0 < B.A0; });
  return Cuts;
 }
 // the shell's outer faces grown by K (0: the wall faces)
 FPlanRect Ring(double K) { return P(-K, 18 + K, -K, 10 + K, TEXT("ring")); }
 const TCHAR* const Sides[] = {TEXT("front"), TEXT("back"), TEXT("west"), TEXT("east")};
 // a point K off the side's face, A along it (front/back: plan x, west/east: plan y)
 FVector2D OnSide(int32 Side, double K, double A)
 {
  return Side == 0 ? FVector2D(A, -K) : Side == 1 ? FVector2D(A, 10 + K) : Side == 2 ? FVector2D(-K, A) : FVector2D(18 + K, A);
 }
 // Only independent decoration. Keep whole light assemblies with FS47Diner's Web material scan,
 // door panes with the leaves, and fixtures with their own proxies, text or fixed walk boxes.
 FName DressKey(const S47MesaDinerV2::FDress& D)
 {
  if (D.Shape == S47MesaDinerV2::DressText || D.Axis || !D.Mat || !D.Surface || FCString::Stricmp(D.Surface, TEXT("door")) == 0) return NAME_None;
  const FString Mat(D.Mat);
  if (Mat.EndsWith(TEXT("Glow")) || Mat == TEXT("Fluorescent")) return NAME_None;
  static const TCHAR* const Decor[] = {
   TEXT("trim:"), TEXT("table"), TEXT("counterWest:"), TEXT("counterEast:"), TEXT("cups"), TEXT("hatchFrame:"),
   TEXT("paintingCounter:"), TEXT("paintingEast:"), TEXT("shelf:"), TEXT("hatchPlates"), TEXT("hatchPot"),
   TEXT("wainscot:"), TEXT("grid:"), TEXT("vent"), TEXT("backPlates"), TEXT("backPot"), TEXT("counterPot"),
   TEXT("rangePot"), TEXT("blinds"), TEXT("facade:")};
  for (const TCHAR* Prefix : Decor)
   if (D.Id.StartsWith(Prefix)) return FS47TownLevel::RemodelKey(TEXT("diner"), D.Id);
  return NAME_None;
 }
 // Only the three front stacks may slide toward the aisle (+UE X).
 // Keep UE Y tied to the building, including on the original-site trial.
 static int32 FrontCupSlot(const FString& Id)
 {
  static const TCHAR* const Slots[] = {TEXT("cups00:low"), TEXT("cups00:high"), TEXT("cups10:low"),
                                      TEXT("cups10:high"), TEXT("cups20:low"), TEXT("cups20:high")};
  for (int32 I = 0; I < int32(UE_ARRAY_COUNT(Slots)); ++I) if (Id.Equals(Slots[I], ESearchCase::CaseSensitive)) return I;
  return INDEX_NONE;
 }
 const TCHAR* const DressMeshes[] = {TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Engine/BasicShapes/Cone.Cone")};
}

const TArray<S47MesaDinerV2::FDress>& S47MesaDinerV2::Dressing()
{
 static const TArray<FDress> Built = [] {
  using namespace S47MesaDinerV2Local;
  TArray<FDress> Out;
  auto Add = [&Out](const FString& Id, uint8 Shape, double X, double Y, double H, double Sx, double Sy, double Sz, const TCHAR* Mat, const TCHAR* Surface)
  { FDress D; D.Id = Id; D.Shape = Shape; D.X = X; D.Y = Y; D.H = H; D.Sx = Sx; D.Sy = Sy; D.Sz = Sz; D.Mat = Mat; D.Surface = Surface; Out.Add(D); };
  auto Box = [&Add](const FString& Id, double X0, double X1, double Y0, double Y1, double H0, double H1, const TCHAR* Mat, const TCHAR* Surface)
  { Add(Id, DressCube, (X0 + X1) / 2, (Y0 + Y1) / 2, H0, X1 - X0, Y1 - Y0, H1 - H0, Mat, Surface); };
  auto Words = [&Out](const FString& Id, const TCHAR* Text, double X, double Y, double H, double Size, double Width, int32 Align)
  { FDress D; D.Id = Id; D.Shape = DressText; D.X = X; D.Y = Y; D.H = H; D.Sx = Width; D.Sy = .005; D.Sz = Size; D.Surface = TEXT("part"); D.Text = Text; D.Align = Align; Out.Add(D); };
  // salt, pepper, sugar and a napkin holder (Mal/1, 3: on the counter and on every table)
  auto Condiments = [&](const FString& Pre, double X, double Y, double H, const TCHAR* Surface)
  {
   for (const double Dx : {-.05, .05})
   {
    const FString S = Pre + (Dx < 0 ? TEXT("salt") : TEXT("pepper"));
    Add(S, DressCylinder, X + Dx, Y, H, .045, .045, .085, TEXT("Ceramic"), Surface);
    Add(S + TEXT("Cap"), DressCylinder, X + Dx, Y, H + .085, .04, .04, .02, Dx < 0 ? TEXT("Chrome") : TEXT("DarkMetal"), TEXT("stack"));
   }
   Add(Pre + TEXT("sugar"), DressCylinder, X - .20, Y, H, .08, .08, .11, TEXT("WindowGlass"), Surface);
   Add(Pre + TEXT("sugarTop"), DressCone, X - .20, Y, H + .11, .08, .08, .05, TEXT("Chrome"), TEXT("stack"));
   Box(Pre + TEXT("holder"), X + .15, X + .27, Y - .04, Y + .04, H, H + .13, TEXT("Chrome"), Surface);
  };
  // a school-house pendant in milk glass on a rod from the ceiling (Mal/1, 4): a chrome fitter, then the glass stepping out from a
  // narrow neck over a shoulder to a wide shallow bowl (0.36 m), not a ball
  auto Pendant = [&](const FString& Pre, double X, double Y, double Bottom)
  {
   Add(Pre + TEXT("rod"), DressCylinder, X, Y, Bottom + .30, .02, .02, Ceiling - (Bottom + .30), TEXT("DarkMetal"), TEXT("ceiling"));
   Add(Pre + TEXT("cap"), DressCone, X, Y, Bottom + .24, .12, .12, .06, TEXT("Chrome"), TEXT("part"));
   Add(Pre + TEXT("fitter"), DressCylinder, X, Y, Bottom + .21, .14, .14, .03, TEXT("Chrome"), TEXT("part"));
   Add(Pre + TEXT("shadeNeck"), DressCylinder, X, Y, Bottom + .16, .20, .20, .05, TEXT("PendantGlow"), TEXT("part"));
   Add(Pre + TEXT("shadeShoulder"), DressCylinder, X, Y, Bottom + .11, .30, .30, .05, TEXT("PendantGlow"), TEXT("part"));
   Add(Pre + TEXT("shadeBody"), DressCylinder, X, Y, Bottom + .05, .36, .36, .06, TEXT("PendantGlow"), TEXT("part"));
   Add(Pre + TEXT("shadeBowl"), DressSphere, X, Y, Bottom, .36, .36, .10, TEXT("PendantGlow"), TEXT("part"));
  };
  // a framed mesa painting (Mal/1, 4): frame, sky, mesa and ground, on the kitchen wall or the east wall, facing the hall
  auto Painting = [&](const FString& Pre, bool bEastWall, double A0, double A1, double H0, double H1)
  {
   const auto Layer = [&](const FString& Id, double B0, double B1, double Z0, double Z1, double D0, double D1, const TCHAR* Mat, const TCHAR* Surface)
   { if (bEastWall) Box(Id, 18 - Wall - D1, 18 - Wall - D0, B0, B1, Z0, Z1, Mat, Surface); else Box(Id, B0, B1, KitchenY - D1, KitchenY - D0, Z0, Z1, Mat, Surface); };
   const double W = A1 - A0, Hh = H1 - H0;
   Layer(Pre + TEXT("frame"), A0, A1, H0, H1, 0, .04, TEXT("Wood"), TEXT("wall"));
   Layer(Pre + TEXT("sky"), A0 + .05, A1 - .05, H0 + .05, H1 - .05, .04, .045, TEXT("Ceramic"), TEXT("part"));
   Layer(Pre + TEXT("mesa"), A0 + .25 * W, A0 + .75 * W, H0 + .20 * Hh, H0 + .55 * Hh, .045, .05, TEXT("PaintRed"), TEXT("part"));
   Layer(Pre + TEXT("ground"), A0 + .05, A1 - .05, H0 + .05, H0 + .22 * Hh, .045, .05, TEXT("Wood"), TEXT("part"));
  };
  // teal tile wainscot to the window sill (0.90) with a chrome cap round the hall (Mal/1, 4), cut at every door and behind the counter
  auto Wainscot = [&](const FString& Pre, const TCHAR* Wall_, double A0, double A1)
  {
   const FString Which(Wall_);
   for (int32 K = 0; K < 2; ++K)
   {
    const double D = K == 0 ? .015 : .025, Z0 = K == 0 ? 0 : .90, Z1 = K == 0 ? .90 : .925;
    const TCHAR* Mat = K == 0 ? TEXT("TealTile") : TEXT("Chrome");
    const FString Id = Pre + (K == 0 ? TEXT("tile") : TEXT("cap"));
    if (Which == TEXT("front")) Box(Id, A0, A1, Wall, Wall + D, Z0, Z1, Mat, TEXT("wall"));
    else if (Which == TEXT("kitchen")) Box(Id, A0, A1, KitchenY - D, KitchenY, Z0, Z1, Mat, TEXT("wall"));
    else if (Which == TEXT("west")) Box(Id, Wall, Wall + D, A0, A1, Z0, Z1, Mat, TEXT("wall"));
    else Box(Id, 18 - Wall - D, 18 - Wall, A0, A1, Z0, Z1, Mat, TEXT("wall"));
   }
  };

  // ---- the counter (Mal/1): a chrome lip, seven chrome stools with teal seats, the brewer by the pot, cups, condiments, the till
  Box(TEXT("trim:counterLip"), Counter.X0 - .01, Counter.X1 + .01, Counter.Y0 - .02, Counter.Y0 + .04, CounterTop - .06, CounterTop - .005, TEXT("Chrome"), TEXT("counter"));
  for (int32 I = 0; I < UE_ARRAY_COUNT(StoolX); ++I)
  {
   const double X = StoolX[I]; const FString S = FString::Printf(TEXT("stool%d:"), I + 1);
   Add(S + TEXT("base"), DressCylinder, X, StoolY, 0, 2 * StoolR, 2 * StoolR, .04, TEXT("Chrome"), TEXT("floor"));
   Add(S + TEXT("post"), DressCylinder, X, StoolY, .04, .08, .08, .62, TEXT("Chrome"), TEXT("stack"));
   Add(S + TEXT("ring"), DressCylinder, X, StoolY, .66, 2 * StoolR, 2 * StoolR, .05, TEXT("Chrome"), TEXT("stack"));
   Add(S + TEXT("seat"), DressCylinder, X, StoolY, .71, 2 * StoolR, 2 * StoolR, .07, TEXT("TealPaint"), TEXT("stack"));
  }
  // the brewer behind the game's coffee pot (objs.coffeePot at 10.15, 6.50) and its warmer under the pot, as today's kit's
  Box(TEXT("brewer:body"), 10.02, 10.48, 6.72, 6.98, CounterTop, 1.44, TEXT("Chrome"), TEXT("counter"));
  Box(TEXT("brewer:front"), 10.06, 10.44, 6.705, 6.72, 1.04, 1.36, TEXT("DarkMetal"), TEXT("part"));
  Box(TEXT("brewer:canopy"), 10.03, 10.47, 6.40, 6.72, 1.40, 1.45, TEXT("Rubber"), TEXT("part"));
  Add(TEXT("brewer:warmer"), DressCylinder, 10.15, 6.50, CounterTop, .24, .24, .012, TEXT("DarkMetal"), TEXT("counter"));
  // stacked white cups beside the brewer (Mal/1)
  for (int32 C = 0; C < 3; ++C) for (int32 R = 0; R < 2; ++R)
  {
   const double X = 9.40 + .14 * C, Y = 6.74 + .14 * R; const FString S = FString::Printf(TEXT("cups%d%d:"), C, R);
   Add(S + TEXT("low"), DressCylinder, X, Y, CounterTop, .10, .10, .09, TEXT("Ceramic"), TEXT("counter"));
   Add(S + TEXT("high"), DressCylinder, X, Y, CounterTop + .09, .10, .10, .09, TEXT("Ceramic"), TEXT("stack"));
  }
  Condiments(TEXT("counterWest:"), 6.20, 6.82, CounterTop, TEXT("counter"));
  Condiments(TEXT("counterEast:"), 11.00, 6.82, CounterTop, TEXT("counter"));
  // the cash register at the counter's east end under the menu board (Mal/1); objs.regularCup stays in front of it at (12.40, 6.52)
  Box(TEXT("till:body"), 12.25, 12.68, 6.62, 6.96, CounterTop, 1.18, TEXT("Ceramic"), TEXT("counter"));
  Box(TEXT("till:keys"), 12.28, 12.65, 6.62, 6.80, 1.18, 1.23, TEXT("DarkMetal"), TEXT("stack"));
  Box(TEXT("till:display"), 12.42, 12.62, 6.84, 6.92, 1.18, 1.34, TEXT("Ceramic"), TEXT("stack"));
  Box(TEXT("till:drawer"), 12.27, 12.66, 6.605, 6.62, 1.02, 1.10, TEXT("DarkMetal"), TEXT("part"));
  // today's pie display, at the counter's west end
  Box(TEXT("pies:base"), 3.55, 4.45, 6.55, 6.95, CounterTop, 1.04, TEXT("Chrome"), TEXT("counter"));
  for (int32 K = 0; K < 4; ++K) Add(FString::Printf(TEXT("pies:pie%d"), K + 1), DressCylinder, 3.70 + .20 * K, 6.75, 1.04, .15, .15, .05, TEXT("Formica"), TEXT("stack"));
  Box(TEXT("pies:cover"), 3.57, 4.43, 6.57, 6.93, 1.04, 1.30, TEXT("WindowGlass"), TEXT("stack"));

  // ---- the kitchen wall's hall face (Mal/1): the hatch's steel frame, the menu board east of it, a mesa painting west, RESTROOM on the wall piece between D05 and D06 (the opening has no wall to hang on)
  Box(TEXT("hatchFrame:head"), Hatch.X0 - .08, Hatch.X1 + .08, KitchenY - .03, KitchenY, Hatch.Y1, Hatch.Y1 + .06, TEXT("Chrome"), TEXT("wall"));
  Box(TEXT("hatchFrame:west"), Hatch.X0 - .08, Hatch.X0, KitchenY - .03, KitchenY, Hatch.Y0, Hatch.Y1, TEXT("Chrome"), TEXT("wall"));
  Box(TEXT("hatchFrame:east"), Hatch.X1, Hatch.X1 + .08, KitchenY - .03, KitchenY, Hatch.Y0, Hatch.Y1, TEXT("Chrome"), TEXT("wall"));
  Box(TEXT("menu:frame"), 11.50, 12.90, KitchenY - .05, KitchenY, 1.45, 2.25, TEXT("Wood"), TEXT("wall"));
  Box(TEXT("menu:board"), 11.56, 12.84, KitchenY - .055, KitchenY - .05, 1.50, 2.20, TEXT("Ceramic"), TEXT("part"));
  const double MenuY = KitchenY - .06;
  Words(TEXT("menu:title"), TEXT("MESA DINER"), 12.20, MenuY, 2.08, .11, .80, 0);
  const TCHAR* const Dishes[] = {TEXT("COFFEE  .35        PIE"), TEXT("HOTCAKES"), TEXT("GREEN CHILE STEW"), TEXT("TWO EGGS ANY STYLE")};
  const TCHAR* const Prices[] = {TEXT(".95"), TEXT("1.75"), TEXT("2.95"), TEXT("1.95")};
  for (int32 L = 0; L < 4; ++L)
  {
   Words(FString::Printf(TEXT("menu:dish%d"), L + 1), Dishes[L], 11.64, MenuY, 1.90 - .11 * L, .062, .90, -1);
   Words(FString::Printf(TEXT("menu:price%d"), L + 1), Prices[L], 12.76, MenuY, 1.90 - .11 * L, .062, .20, 1);
  }
  Painting(TEXT("paintingCounter:"), false, 3.55, 4.65, 1.70, 2.30);
  // (a small plate inside the 0.85 m wall piece 15.25..16.10, clear of both jambs, so it does not run past the wall's end)
  Box(TEXT("restroomSign:plate"), 15.40, 15.95, KitchenY - .02, KitchenY, 2.32, 2.45, TEXT("Ceramic"), TEXT("wall"));
  Words(TEXT("restroomSign:text"), TEXT("RESTROOM"), 15.675, KitchenY - .025, 2.385, .075, .45, 0);
  // the hatch's shelves (out to 7.28 on the kitchen side; the staff line starts at 7.33), plates and pots on them; open at the waitress (x 9)
  Box(TEXT("shelf:hatchWest"), 6.45, 8.25, KitchenY - .03, 7.28, 1.60, 1.63, TEXT("Chrome"), TEXT("wall"));
  Box(TEXT("shelf:hatchEast"), 9.75, 11.35, KitchenY - .03, 7.28, 1.60, 1.63, TEXT("Chrome"), TEXT("wall"));
  for (const double X : {6.75, 7.25, 7.80}) Add(FString::Printf(TEXT("hatchPlates%.0f"), X * 100), DressCylinder, X, 7.12, 1.63, .24, .24, .08, TEXT("Ceramic"), TEXT("shelf"));
  for (const double X : {10.05, 10.50}) Add(FString::Printf(TEXT("hatchPot%.0f"), X * 100), DressCylinder, X, 7.12, 1.63, .22, .22, .16, TEXT("Chrome"), TEXT("shelf"));
  Add(TEXT("hatchPlates1100"), DressCylinder, 11.00, 7.12, 1.63, .24, .24, .08, TEXT("Ceramic"), TEXT("shelf"));

  // ---- the walls round the hall: teal wainscot, a painting on the east wall between the jukebox and D02
  Wainscot(TEXT("wainscot:frontWest:"), TEXT("front"), Wall, 8.40);
  Wainscot(TEXT("wainscot:frontEast:"), TEXT("front"), 9.60, 18 - Wall);
  Wainscot(TEXT("wainscot:west:"), TEXT("west"), Wall, KitchenY);
  Wainscot(TEXT("wainscot:eastFront:"), TEXT("east"), Wall, 4.80);
  Wainscot(TEXT("wainscot:eastBack:"), TEXT("east"), 6.00, KitchenY);
  const double KitchenRuns[][2] = {{Wall, 1.30}, {2.35, Counter.X0}, {Counter.X1, 14.15}, {15.25, 16.10}, {17.15, 18 - Wall}};
  for (int32 I = 0; I < UE_ARRAY_COUNT(KitchenRuns); ++I) Wainscot(FString::Printf(TEXT("wainscot:kitchen%d:"), I + 1), TEXT("kitchen"), KitchenRuns[I][0], KitchenRuns[I][1]);
  Painting(TEXT("paintingEast:"), true, 3.75, 4.65, 1.65, 2.20);

  // ---- the booths (Mal/3, 4): a chrome band under every table top, condiments on every table
  const TArray<FPlanRect> Ts = S47MesaDinerV2::Tables();
  for (int32 I = 0; I < Ts.Num(); ++I)
  {
   const FPlanRect& T = Ts[I];
   Box(FString::Printf(TEXT("trim:table%d"), I + 1), T.X0 - .01, T.X1 + .01, T.Y0 - .01, T.Y1 + .01, TableTop - .04, TableTop - .005, TEXT("Chrome"), TEXT("table"));
   Condiments(FString::Printf(TEXT("table%d:"), I + 1), (T.X0 + T.X1) / 2, (T.Y0 + T.Y1) / 2, TableTop, TEXT("table"));
  }

  // ---- the ceiling (Mal/1, 4): a 1.2 m tile grid over the hall, vents, pendants over the counter and the mid booths, plafonds behind
  for (const double Y : {1.40, 2.60, 3.80, 5.00, 6.20}) Box(FString::Printf(TEXT("grid:y%.0f"), Y * 100), Wall, 18 - Wall, Y - .01, Y + .01, Ceiling - .02, Ceiling, TEXT("Chrome"), TEXT("ceiling"));
  for (int32 K = 0; K < 14; ++K) { const double X = 1.40 + 1.20 * K; Box(FString::Printf(TEXT("grid:x%.0f"), X * 100), X - .01, X + .01, Wall, KitchenY, Ceiling - .02, Ceiling, TEXT("Chrome"), TEXT("ceiling")); }
  const double Vents[][2] = {{2.0, 3.2}, {8.0, 3.2}, {14.0, 3.2}, {5.0, 5.6}, {11.0, 5.6}};
  for (const auto& V : Vents) Box(FString::Printf(TEXT("vent%.0f_%.0f"), V[0] * 10, V[1] * 10), V[0] - .25, V[0] + .25, V[1] - .25, V[1] + .25, Ceiling - .02, Ceiling, TEXT("DarkMetal"), TEXT("ceiling"));
  for (const double X : {4.70, 8.00, 11.30}) Pendant(FString::Printf(TEXT("pendantCounter%.0f:"), X * 100), X, 6.45, 2.05);
  const double MidW = (Mid.X1 - Mid.X0) / 4;
  for (int32 I = 0; I < 4; ++I) Pendant(FString::Printf(TEXT("pendantMid%d:"), I + 1), Mid.X0 + (I + .5) * MidW, (Mid.Y0 + Mid.Y1) / 2, 1.90);
  const double Plafonds[][2] = {{16.0, 5.8}, {2.5, 8.4}, {10.0, 8.4}, {16.7, 8.4}};
  for (const auto& Pf : Plafonds) Add(FString::Printf(TEXT("plafond%.0f_%.0f"), Pf[0] * 10, Pf[1] * 10), DressCylinder, Pf[0], Pf[1], Ceiling - .07, .36, .36, .07, TEXT("PendantGlow"), TEXT("ceiling"));
  // (MESA-DINER-V2-20261119: the four hanging plants are out: a ball of DryFoliage over a red pot read as a beach ball in the 08:00
  // pictures; a modelled plant can come back with the kit)

  // ---- the kitchen behind the hatch: shelves of plates and pots on the back wall, pots on the back counter and the range, a hood, the fridge
  Box(TEXT("shelf:backLow"), 6.80, 11.00, 9.50, 10 - Wall, 1.45, 1.48, TEXT("Chrome"), TEXT("wall"));
  Box(TEXT("shelf:backHigh"), 6.80, 11.00, 9.50, 10 - Wall, 1.90, 1.93, TEXT("Chrome"), TEXT("wall"));
  for (const double X : {7.2, 7.7, 8.2}) Add(FString::Printf(TEXT("backPlatesLow%.0f"), X * 10), DressCylinder, X, 9.65, 1.48, .24, .24, .10, TEXT("Ceramic"), TEXT("shelf"));
  for (const double X : {9.2, 9.8, 10.5}) Add(FString::Printf(TEXT("backPot%.0f"), X * 10), DressCylinder, X, 9.65, 1.48, .26, .26, .18, TEXT("Chrome"), TEXT("shelf"));
  for (const double X : {7.4, 8.0, 9.0, 10.0}) Add(FString::Printf(TEXT("backPlatesHigh%.0f"), X * 10), DressCylinder, X, 9.65, 1.93, .24, .24, .10, TEXT("Ceramic"), TEXT("shelf"));
  for (const double X : {2.0, 3.0}) Add(FString::Printf(TEXT("counterPot%.0f"), X * 10), DressCylinder, X, 9.47, KitchenTop, .30, .30, .22, TEXT("Chrome"), TEXT("counter"));
  for (const double X : {4.8, 6.2}) Add(FString::Printf(TEXT("rangePot%.0f"), X * 10), DressCylinder, X, 8.25, KitchenTop, .28, .28, .16, TEXT("Chrome"), TEXT("counter"));
  Box(TEXT("hood"), 4.00, 7.00, 7.85, 8.65, 2.45, Ceiling, TEXT("Chrome"), TEXT("ceiling"));
  Box(TEXT("hood:filters"), 4.05, 6.95, 7.90, 8.60, 2.435, 2.45, TEXT("DarkMetal"), TEXT("part"));
  Box(TEXT("fridge"), 13.45, 14.10, 8.95, 10 - Wall, 0, 1.90, TEXT("Chrome"), TEXT("floor"));
  Box(TEXT("fridge:handle"), 13.55, 13.60, 8.92, 8.95, .90, 1.50, TEXT("DarkMetal"), TEXT("part"));

  // ---- small wired-glass windows in the open staff, toilet and back leaves (Mal/1, 2)
  const struct { const TCHAR* Id; double X0, X1, Y0, Y1; } Panes[] = {{TEXT("door:D04Window"), 1.250, 1.305, 7.505, 7.805},
   {TEXT("door:D05Window"), 15.245, 15.300, 7.530, 7.830}, {TEXT("door:D06Window"), 17.145, 17.200, 7.505, 7.805}, {TEXT("out:door:D03Window"), 12.150, 12.205, 10.405, 10.705}};
  for (const auto& Pn : Panes) Box(Pn.Id, Pn.X0, Pn.X1, Pn.Y0, Pn.Y1, 1.45, 1.75, TEXT("WindowGlass"), TEXT("door"));

  // ---- today's SM_Mesa_Fixtures rebuilt on V2's faces (that merged mesh is hidden with V2): blinds in the front windows, pendants over
  // the window tables, the clock, the payphone, the jukebox, and the daily special moved off D02's jamb to the kitchen wall by D05
  for (int32 Wn = 0; Wn < 2; ++Wn)
  {
   const double A0 = Wn == 0 ? 1.30 : 10.35, A1 = Wn == 0 ? 7.40 : 15.65; const FString Pre = FString::Printf(TEXT("blinds%d:"), Wn + 1);
   Box(Pre + TEXT("header"), A0 - .05, A1 + .05, Wall, Wall + .10, 2.35, 2.44, TEXT("WallCream"), TEXT("wall"));
   for (int32 K = 0; K < 7; ++K) Box(Pre + FString::Printf(TEXT("slat%d"), K + 1), A0 + .02, A1 - .02, Wall, Wall + .09, 2.30 - .035 * K, 2.312 - .035 * K, TEXT("Wood"), TEXT("wall"));
  }
  for (int32 I = 0; I < 5; ++I)
  {
   const FPlanRect& T = Ts[I]; // the window tables (3 west, 2 east)
   Pendant(FString::Printf(TEXT("pendantWindow%d:"), I + 1), (T.X0 + T.X1) / 2, 1.30, 2.05);
  }
  Add(TEXT("clock:case"), DressCylinder, Wall + .0225, 3.70, 2.13, .045, .50, .50, TEXT("DarkMetal"), TEXT("wall")); Out.Last().Axis = 1;
  Add(TEXT("clock:face"), DressCylinder, Wall + .0475, 3.70, 2.155, .005, .45, .45, TEXT("Ceramic"), TEXT("part")); Out.Last().Axis = 1;
  Box(TEXT("clock:minute"), Wall + .05, Wall + .056, 3.69, 3.71, 2.38, 2.56, TEXT("DarkMetal"), TEXT("part"));
  Box(TEXT("clock:hour"), Wall + .05, Wall + .056, 3.70, 3.82, 2.37, 2.39, TEXT("DarkMetal"), TEXT("part"));
  // the payphone in its plan place (x 0.20 .. 0.53, y 1.23 .. 1.96), the game's handset (objs.payphoneHandset) hanging in front of it
  Box(TEXT("payphone:housing"), Wall, Wall + .22, 1.28, 1.92, 1.005, 1.875, TEXT("Chrome"), TEXT("wall"));
  Box(TEXT("payphone:face"), Wall + .22, Wall + .255, 1.335, 1.865, 1.08, 1.78, TEXT("Rubber"), TEXT("part"));
  Box(TEXT("payphone:coinSlot"), Wall + .255, Wall + .27, 1.40, 1.535, 1.61, 1.63, TEXT("Chrome"), TEXT("part"));
  Box(TEXT("payphone:header"), Wall, Wall + .035, 1.27, 1.93, 1.95, 2.07, TEXT("Ceramic"), TEXT("wall"));
  // the jukebox in its plan place (x 16.87 .. 17.60, y 2.59 .. 3.61), front to the hall (-x): wooden body, round top, glowing uprights
  Box(TEXT("jukebox:body"), 16.93, 17.57, 2.65, 3.55, 0, 1.20, TEXT("Wood"), TEXT("floor"));
  Add(TEXT("jukebox:arch"), DressCylinder, 17.25, 3.10, .75, .64, .90, .90, TEXT("Wood"), TEXT("part")); Out.Last().Axis = 1;
  for (const double Y : {2.72, 3.48}) Box(FString::Printf(TEXT("jukebox:glow%.0f"), Y * 100), 16.90, 16.93, Y - .035, Y + .035, .20, 1.20, TEXT("PendantGlow"), TEXT("part"));
  Box(TEXT("jukebox:grille"), 16.915, 16.93, 2.80, 3.40, .25, .86, TEXT("DarkMetal"), TEXT("part"));
  Box(TEXT("jukebox:card"), 16.915, 16.93, 2.82, 3.38, 1.06, 1.34, TEXT("Ceramic"), TEXT("part"));
  // the daily special, on the kitchen wall between the counter's end and D05 (today's kit had it over D02's jamb)
  Box(TEXT("special:frame"), 13.05, 14.05, KitchenY - .05, KitchenY, 1.55, 2.25, TEXT("Wood"), TEXT("wall"));
  Box(TEXT("special:board"), 13.10, 14.00, KitchenY - .055, KitchenY - .05, 1.60, 2.20, TEXT("Ceramic"), TEXT("part"));
  Words(TEXT("special:title"), TEXT("DAILY SPECIAL"), 13.55, MenuY, 2.08, .085, .80, 0);
  const TCHAR* const Special[] = {TEXT("GREEN CHILE STEW"), TEXT("COFFEE AND PIE"), TEXT("HOMEMADE EACH DAY"), TEXT("ASK YOUR SERVER")};
  for (int32 L = 0; L < 4; ++L) Words(FString::Printf(TEXT("special:line%d"), L + 1), Special[L], 13.55, MenuY, 1.94 - .095 * L, .055, .80, 0);

  // ---- outside D02 (Mal/2): a wall lamp on the jamb's north side over the open leaf, a planter on the apron behind the leaf
  Box(TEXT("out:lampArm"), 18.00, 18.20, 6.15, 6.23, 2.45, 2.49, TEXT("DarkMetal"), TEXT("wall"));
  Add(TEXT("out:lampShade"), DressSphere, 18.25, 6.19, 2.30, .26, .26, .18, TEXT("PendantGlow"), TEXT("part"));
  Add(TEXT("out:planter"), DressCylinder, 18.55, 6.60, WalkTop, .44, .44, .45, TEXT("PaintRed"), TEXT("apron"));
  Add(TEXT("out:planterLeaves"), DressSphere, 18.55, 6.60, .40, .60, .60, .55, TEXT("DryFoliage"), TEXT("part"));
  // ...and the same lamp over D03, on the back wall by the latch jamb (east of the opening; the open leaf stands at the west jamb).
  // Emissive PendantGlow as D02's: no light of its own
  Box(TEXT("out:d03LampArm"), 13.51, 13.59, 10.00, 10.20, 2.45, 2.49, TEXT("DarkMetal"), TEXT("wall"));
  Add(TEXT("out:d03LampShade"), DressSphere, 13.55, 10.25, 2.30, .26, .26, .18, TEXT("PendantGlow"), TEXT("part"));

  // ---- the facade (Mal/2): the red cornice on the fascia all round, the teal stripe round the walls at 1.1 m. The front and back
  // runs take the corners; each run is cut where FacadeCuts says
  const auto Band = [&Box](const TCHAR* Pre, double K0, double K1, double H0, double H1, const TCHAR* Mat, bool bCut)
  {
   for (int32 Side = 0; Side < 4; ++Side)
   {
    const bool bAlongX = Side < 2;
    const double End = bAlongX ? 18 + K1 : 10 + K0, Start = bAlongX ? -K1 : -K0;
    const FVector2D F0 = OnSide(Side, K0, 0), F1 = OnSide(Side, K1, 0);
    int32 N = 0; double At = Start;
    const auto Put = [&](double B0, double B1)
    {
     if (B1 - B0 <= .05) return;
     const FString Id = FString::Printf(TEXT("facade:%s:%s%d"), Pre, Sides[Side], ++N);
     if (bAlongX) Box(Id, B0, B1, FMath::Min(F0.Y, F1.Y), FMath::Max(F0.Y, F1.Y), H0, H1, Mat, TEXT("facade"));
     else Box(Id, FMath::Min(F0.X, F1.X), FMath::Max(F0.X, F1.X), B0, B1, H0, H1, Mat, TEXT("facade"));
    };
    if (bCut) for (const FCut& C : FacadeCuts(Sides[Side])) { Put(At, C.A0); At = FMath::Max(At, C.A1); }
    Put(At, End);
   }
  };
  Band(TEXT("cornice"), Overhang, Overhang + Proud, RoofUnder + .04, Eave - .02, TEXT("PaintRed"), false);
  Band(TEXT("stripe"), 0, Proud, StripeLo, StripeHi, TEXT("TealPaint"), true);
  return Out;
 }();
 return Built;
}

TArray<S47MesaDinerV2::FPlanRect> S47MesaDinerV2::DressColliders()
{
 using namespace S47MesaDinerV2Local;
 TArray<FPlanRect> Out;
 for (int32 I = 0; I < UE_ARRAY_COUNT(StoolX); ++I) Out.Add(P(StoolX[I] - StoolR, StoolX[I] + StoolR, StoolY - StoolR, StoolY + StoolR, TEXT("dress:stool")));
 Out.Add(P(13.45, 14.10, 8.92, 10 - Wall, TEXT("dress:fridge")));
 Out.Add(P(18.33, 18.77, 6.38, 6.82, TEXT("dress:planter")));
 return Out;
}

void S47MesaDinerV2::AisleDepths(double& CounterAisle, double& FrontAisle)
{
 using namespace S47MesaDinerV2Local;
 // between the two rows that bound each aisle, narrowed by anything standing on the floor between them along the aisle
 TArray<FPlanRect> Obstacles = Furniture(); Obstacles.Append(DressColliders()); Obstacles.Append(Tables());
 const auto ClearDepth = [&Obstacles](double X0, double X1, double Lo, double Hi)
 {
  const double Half = (Lo + Hi) / 2;
  for (const FPlanRect& R : Obstacles)
   if (R.X0 < X1 - 1e-6 && R.X1 > X0 + 1e-6 && R.Y0 < Hi - 1e-6 && R.Y1 > Lo + 1e-6) { if ((R.Y0 + R.Y1) / 2 < Half) Lo = FMath::Max(Lo, R.Y1); else Hi = FMath::Min(Hi, R.Y0); }
  return Hi - Lo;
 };
 CounterAisle = ClearDepth(Mid.X0, Mid.X1, Mid.Y1, Counter.Y0);
 FrontAisle = ClearDepth(Payphone.X1, Jukebox.X0, FMath::Max(WindowWest.Y1, WindowEast.Y1), Mid.Y0);
}

TArray<FString> S47MesaDinerV2::DressProblems()
{
 using namespace S47MesaDinerV2Local;
 TArray<FString> Bad;
 const TArray<FDress>& Ds = Dressing();
 const TArray<FPlanRect> Ws = Walls(), Ts = Tables(), Zs = Zones(), Ls = Leaves(), Lines = WalkLines(), Sw = Swings();
 const FPlanRect Inside = P(Wall, 18 - Wall, Wall, 10 - Wall, TEXT("inside"));
 const struct { FPlanRect R; double Top; } Tops[] = {{Counter, CounterTop}, {P(.20, 11.80, 9.15, 9.80, TEXT("backCounter")), KitchenTop}, {P(4.00, 7.00, 7.90, 8.60, TEXT("range")), KitchenTop}};
 TSet<FString> Ids;
 for (int32 I = 0; I < Ds.Num(); ++I)
 {
  const FDress& D = Ds[I]; const FBox3 B = Foot(D); const FString S(D.Surface ? D.Surface : TEXT(""));
  auto Fail = [&Bad, &D](const FString& Why) { Bad.Add(D.Id + TEXT(": ") + Why); };
  if (Ids.Contains(D.Id)) Fail(TEXT("the id twice"));
  Ids.Add(D.Id);
  if (D.Sx <= 0 || D.Sy <= 0 || D.Sz <= 0 || (D.Shape != DressText && !D.Mat)) Fail(TEXT("no size or no material"));
  // inside the shell and under the ceiling, or outside by D02 and D03 (the apron, the east walk, the rear landing)
  if (D.Id.StartsWith(TEXT("facade:"))) {} // on the shell's outer faces (Surface "facade" below)
  else if (D.Id.StartsWith(TEXT("out:")))
  {
   bool bOut = false;
   for (int32 Z = 4; Z <= 6; ++Z) bOut |= D.X >= Zs[Z].X0 - .3 && D.X <= Zs[Z].X1 + .3 && D.Y >= Zs[Z].Y0 - .3 && D.Y <= Zs[Z].Y1 + .3;
   if (!bOut) Fail(TEXT("outside, but not by D02, the east walk or the rear landing"));
  }
  else if (!Within(B, Inside, 0) || B.Z1 > Ceiling + 1e-3 || B.Z0 < -1e-6) Fail(TEXT("not inside the shell"));
  // on its surface
  bool bOn = false;
  const bool bTrim = D.Id.StartsWith(TEXT("trim:"));
  auto Rests = [&](const FPlanRect& R, double Top) { return bTrim ? Within(B, R, .03) && B.Z1 <= Top && Top - B.Z1 <= .01 : Within(B, R, .02) && FMath::Abs(B.Z0 - Top) <= .005; };
  if (S == TEXT("floor")) { for (int32 Z = 0; Z < 3; ++Z) bOn |= Within(B, Zs[Z], 0) && FMath::Abs(B.Z0) <= .005; }
  else if (S == TEXT("counter")) { for (const auto& T : Tops) bOn |= Rests(T.R, T.Top); }
  else if (S == TEXT("table")) { for (const FPlanRect& T : Ts) bOn |= Rests(T, TableTop); }
  else if (S == TEXT("apron")) bOn = Within(B, Zs[4], 0) && FMath::Abs(B.Z0 - WalkTop) <= .005; // on the planed walk
  else if (S == TEXT("ceiling")) { for (int32 Z = 0; Z < 3; ++Z) bOn |= Within(B, Zs[Z], 0) && FMath::Abs(B.Z1 - Ceiling) <= .005; }
  else if (S == TEXT("wall")) { for (const FPlanRect& W : Ws) bOn |= Over(B, P(W.X0 - .005, W.X1 + .005, W.Y0 - .005, W.Y1 + .005, TEXT("w"))) && Within(B, W, .32); bOn &= B.Z1 <= Ceiling + 1e-3; }
  else if (S == TEXT("facade"))
  {
   // the stripe within Proud of the wall faces, under the roof; the cornice within Proud of the fascia, between its underside and top.
   // Neither inside the faces it dresses, nor across an opening, a front window or an open leaf
   const bool bStripe = Within(B, Ring(Proud), .005) && !Over(B, Ring(0)) && B.Z0 >= WindowSill && B.Z1 <= RoofUnder;
   const bool bCornice = Within(B, Ring(Overhang + Proud), .005) && !Over(B, Ring(Overhang)) && B.Z0 >= RoofUnder - 1e-6 && B.Z1 <= Eave + 1e-6;
   bOn = bStripe || bCornice;
   for (int32 Side = 0; Side < 4; ++Side) for (const FCut& C : FacadeCuts(Sides[Side]))
   {
    const FVector2D A = OnSide(Side, -Wall, C.A0 + .05), Z = OnSide(Side, 1.0, C.A1 - .05);
    if (B.Z0 < C.Hi && B.Z1 > C.Lo && Over(B, P(FMath::Min(A.X, Z.X), FMath::Max(A.X, Z.X), FMath::Min(A.Y, Z.Y), FMath::Max(A.Y, Z.Y), TEXT("cut"))))
     Fail(FString::Printf(TEXT("across an opening on the %s wall"), Sides[Side]));
   }
   for (const FPlanRect& L : Ls) if (B.Z0 < DoorHead && Over(B, L)) Fail(TEXT("on ") + L.Id);
  }
  else if (S == TEXT("door")) { for (const FPlanRect& L : Ls) bOn |= Within(B, L, .01) && B.Z1 <= DoorHead; }
  else if (S == TEXT("shelf") || S == TEXT("stack") || S == TEXT("part"))
  {
   for (int32 J = 0; J < Ds.Num() && !bOn; ++J)
   {
    if (J == I) continue;
    const FBox3 O = Foot(Ds[J]);
    if (S == TEXT("part")) bOn = Touch(B, O, .012);
    else if (S == TEXT("stack")) bOn = FMath::Abs(B.Z0 - O.Z1) <= .005 && D.X >= O.X0 - .005 && D.X <= O.X1 + .005 && D.Y >= O.Y0 - .005 && D.Y <= O.Y1 + .005;
    else bOn = Ds[J].Id.StartsWith(TEXT("shelf:")) && FMath::Abs(B.Z0 - O.Z1) <= .005 && Within(B, P(O.X0, O.X1, O.Y0, O.Y1, TEXT("s")), .01);
   }
  }
  if (!bOn) Fail(FString::Printf(TEXT("not on its surface (%s)"), *S));
  // out of the walk lines below head height, and out of the door swings below the door head (a leaf's own window excepted)
  // the payphone and the jukebox are the plan's own fixtures (Furniture()); their pieces stand in their rectangles
  const bool bFixture = Within(B, Payphone, .01) || Within(B, Jukebox, .01);
  if (B.Z0 < 2.0 && !bFixture) for (const FPlanRect& L : Lines) if (Over(B, L)) Fail(TEXT("in the ") + L.Id);
  if (B.Z0 < DoorHead && S != TEXT("door")) for (const FPlanRect& W : Sw) if (Over(B, W)) Fail(TEXT("in the swing of ") + W.Id);
 }
 return Bad;
}

// A translated site must carry its whole surveyed kit, even without developer flags.
// Keep independent, hand-authored prop transforms valid in ordinary worlds.
bool S47MesaDinerV2::ApproveSite(const AS47Web* Web, double DeltaYcm)
{
 using namespace S47MesaDinerV2Local;
 const auto Reject = [](const FString& Reason)
 {
  UE_LOG(LogS47MesaDinerV2, Error, TEXT("S47 Mesa trial: rejected before hiding the original: %s"), *Reason);
  return false;
 };
 if (!IsValid(Web) || !Web->TownLevel || (DeltaYcm != 0. && DeltaYcm != 10.)) return Reject(TEXT("site"));
 // BuildMesaDiner runs before the road streams in. Inspect the baked pair's metadata
 // now, then test the actual loaded ground (including the collision surface) after Enter.
 bool bMissing = false;
 if (!S47GroundEdits::BakedMesaDiner(DeltaYcm, bMissing)) return Reject(bMissing ? TEXT("missing walks") : TEXT("mismatched walks"));
 const FVector Pivot = S47Three::ToUE(RootOrigin()) + FVector(0., DeltaYcm, 0.);
 const ULevel* Town = nullptr;
 double CupOffset[6] = {-1., -1., -1., -1., -1., -1.};
 TSet<FName> Keys;
 for (const FDress& D : Dressing())
 {
  const FName Key = DressKey(D);
  if (Key.IsNone()) continue;
  const UStaticMeshComponent* C = Web->TownLevel->PeekPart(Key);
  const AActor* Owner = IsValid(C) ? C->GetOwner() : nullptr;
  const FVector Site(100. * (2. - D.Y), -100. * (D.X - 9.), 100. * (D.H + D.Sz / 2.));
  if (!IsValid(Owner) || Owner->GetClass() != AStaticMeshActor::StaticClass() || Owner->GetWorld() != Web->GetWorld()
      || !Owner->GetLevel() || (Town && Town != Owner->GetLevel()) || Owner->Tags.Num() != 1 || !Owner->ActorHasTag(Key)
      || Owner->IsActorBeingDestroyed() || Owner->GetRootComponent() != C || C->GetAttachParent() || !C->IsRegistered()
      || !IsValid(C->GetStaticMesh()) || Keys.Contains(Key) || C->GetComponentTransform().ContainsNaN()
      || C->BodyInstance.GetCollisionEnabled(false) != ECollisionEnabled::NoCollision)
   return Reject(Key.ToString());
  const int32 Slot = FrontCupSlot(D.Id);
  if (Slot != INDEX_NONE)
  {
   const FVector Offset = C->GetComponentLocation() - (Pivot + Site);
   TInlineComponentArray<UStaticMeshComponent*> Pieces;
   Owner->GetComponents(Pieces);
   if (Pieces.Num() != 1 || Pieces[0] != C || D.Shape != DressCylinder
       || C->GetStaticMesh()->GetPathName() != DressMeshes[DressCylinder]
       || !C->GetComponentQuat().Equals(FQuat::Identity, 1.e-6)
       || !C->GetComponentScale().Equals(FVector(D.Sy, D.Sx, D.Sz), 1.e-6)
       || Offset.ContainsNaN() || Offset.X < 0. || Offset.X > 20.
       || FMath::Abs(Offset.Y) > 1.e-6 || FMath::Abs(Offset.Z) > 1.e-6)
    return Reject(Key.ToString());
   CupOffset[Slot] = Offset.X;
  }
  else if (!C->GetComponentLocation().Equals(Pivot + Site, .001)) return Reject(Key.ToString());
  Town = Owner->GetLevel();
  Keys.Add(Key);
 }
 for (int32 I = 0; I < 6; I += 2)
  if (CupOffset[I] < 0. || CupOffset[I+1] < 0. || FMath::Abs(CupOffset[I] - CupOffset[I+1]) > 1.e-6)
   return Reject(TEXT("incomplete or uneven front cup stack"));
 if (!IsValid(Town) || Keys.Num() != 207) return Reject(TEXT("incomplete dressing"));

 // Inspect the exact loaded level. The anchor registry is attached later in Web startup.
 const auto CheckPoint = [Town, &Pivot](FName Role, const FVector& Relative)
 {
  const AActor* Found = nullptr;
  for (const AActor* Actor : Town->Actors)
  {
   if (!IsValid(Actor) || !Actor->ActorHasTag(Role)) continue;
   if (Found || Actor->GetClass() != ATargetPoint::StaticClass() || Actor->GetLevel() != Town
       || Actor->IsActorBeingDestroyed() || !Actor->GetRootComponent() || Actor->GetRootComponent()->GetAttachParent()
       || Actor->GetActorTransform().ContainsNaN() || !Actor->GetActorLocation().Equals(Pivot + Relative, .001))
    return false;
   Found = Actor;
  }
  return Found != nullptr;
 };
 if (!CheckPoint(TEXT("S47Anchor.town.seat.diner_window"), FVector(-40., 465., -10.))
     || !CheckPoint(TEXT("S47Anchor.town.stage.diner_window"), FVector(1105., 505., 250.)))
  return Reject(TEXT("window anchor pair"));
 UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47 Mesa trial preflight Ycm=%.3f props=%d window=2 walks=2"), DeltaYcm, Keys.Num());
 return true;
}

bool S47MesaDinerV2::CheckActiveSite(AS47Web* W, const FVector& O)
{
#if WITH_EDITOR && WITH_EDITORONLY_DATA
 using namespace S47MesaDinerV2Local;
 if (!FParse::Param(FCommandLine::Get(), TEXT("S47MesaSiteTrial")) || !IsValid(W) || !IsValid(W->GetWorld()) || O.ContainsNaN()) return false;
 US47Main* Main = US47Main::Get(W);
 if (!IsValid(Main) || Main->Web.Get() != W || !Main->IsFreeform() || !Main->Freeform || !IsValid(Main->World.Get())
     || Main->World->Area != TEXT("diner") || W->AreaName() != TEXT("diner") || !W->HasWalkArea(TEXT("diner")) || !W->HasWalkArea(TEXT("road")))
 {
  UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47 MesaSite not in active Freeform diner"));
  return false;
 }
 auto* Road = Cast<UStaticMeshComponent>(W->BakedTerrainGroundForArea(TEXT("road")));
 const UStaticMesh* Mesh = IsValid(Road) ? Road->GetStaticMesh().Get() : nullptr;
 const bool bReady = S47FreeformTerrain::IsOn(W) && S47Relief::Active() && W->HasBakedTerrainRoads()
     && W->IsDetachedBakedTerrainNode(1242) && S47GroundEdits::Baked(GroundId)
     && IsValid(Mesh) && Mesh->GetPathName() == S47FreeformTerrain::RoadMeshPath()
     && IsValid(Mesh->ComplexCollisionMesh.Get())
     && Mesh->ComplexCollisionMesh->GetPathName() == TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road_Col.SM_FF_Ground_Road_Col")
     && Road->GetWorld() == W->GetWorld() && Road->IsRegistered() && Road->IsVisible() && !Road->bHiddenInGame
     && Road->IsQueryCollisionEnabled() && Road->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block
     && IsValid(Road->GetOwner()) && !Road->GetOwner()->IsHidden() && Road->GetOwner()->ActorHasTag(TEXT("S47Scope.RoadOnly"));
 UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47 MesaSite ready=%d origin_cm=%s road=%s mesh=%s"),
     int32(bReady), *S47Three::ToUE(O).ToString(), *GetPathNameSafe(Road), *GetPathNameSafe(Mesh));
 if (!bReady) return false;
 // At both thresholds the imported apron covers the walk by 3 cm. Require the live
 // floor, then the walk and finally the ground. Never change component collision.
 const auto Sample = [W, Road, &O](const TCHAR* Door, const TCHAR* Surface, double X, double Y)
 {
  const FVector Deck = S47Three::ToUE(O + S47MesaDinerV2::ThreeLocal(X, Y, WalkTop));
  const FVector Soil = Deck - FVector(0, 0, PadUnder * 100.);
  const FVector Dz(0, 0, 18);
  FHitResult FloorHit, TopHit, PadHit;
  const FVector Floor = S47Three::ToUE(O + S47MesaDinerV2::ThreeLocal(X, Y, 0.));
  FCollisionQueryParams Query(SCENE_QUERY_STAT(S47MesaSite), true);
  const bool bCap = W->GetWorld()->LineTraceSingleByChannel(FloorHit, Deck + Dz, Deck - Dz, ECC_Visibility, Query)
      && FloorHit.bBlockingHit && !FloorHit.bStartPenetrating && FloorHit.ImpactNormal.Z > 0.
      && W->TownLevel && W->TownLevel->IsActiveMesaFloor(Cast<UStaticMeshComponent>(FloorHit.GetComponent()))
      && FVector::Dist(Floor, FloorHit.ImpactPoint) <= .3;
  UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47 MesaSite %s floor=%d target=%s top=%s hit=%s"),
      Door, int32(bCap), *Floor.ToString(), *FloorHit.ImpactPoint.ToString(), *GetPathNameSafe(FloorHit.GetComponent()));
  if (!bCap) return false;
  Query.AddIgnoredComponent(FloorHit.GetComponent());
  const bool bTop = W->GetWorld()->LineTraceSingleByChannel(TopHit, Deck + Dz, Deck - Dz, ECC_Visibility, Query)
      && TopHit.bBlockingHit;
  UPrimitiveComponent* Top = TopHit.GetComponent();
  const bool bDeck = bTop && !TopHit.bStartPenetrating && TopHit.ImpactNormal.Z > 0.
      && IsValid(Top) && Top->GetOwner() == W && Top->GetFName() == FName(Surface)
      && Top->IsRegistered() && Top->IsVisible() && !Top->bHiddenInGame && !W->IsHidden()
      && FVector::Dist(Deck, TopHit.ImpactPoint) <= 1.;
  // A component-only Chaos ray builds an overlap filter. Keep the world blocking
  // trace, excluding only the exact floor and deck proven at this doorway.
  FCollisionQueryParams Below(SCENE_QUERY_STAT(S47MesaSoil), true);
  Below.AddIgnoredComponent(FloorHit.GetComponent());
  if (bDeck) Below.AddIgnoredComponent(Top);
  const bool bGround = bDeck && W->GetWorld()->LineTraceSingleByChannel(PadHit, Soil + Dz, Soil - Dz, ECC_Visibility, Below)
      && PadHit.bBlockingHit && !PadHit.bStartPenetrating && PadHit.GetComponent() == Road
      && PadHit.ImpactNormal.Z > 0. && FVector::Dist(Soil, PadHit.ImpactPoint) <= 1.;
  UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47 MesaSite %s deck=%d ground=%d target=%s top=%s hit=%s soil=%s pad=%s hit=%s"),
      Door, int32(bDeck), int32(bGround), *Deck.ToString(), *TopHit.ImpactPoint.ToString(), *GetPathNameSafe(Top),
      *Soil.ToString(), *PadHit.ImpactPoint.ToString(), *GetPathNameSafe(PadHit.GetComponent()));
  return bDeck && bGround;
 };
 // On the exit axes, 75 cm out from D02 and D03, inside each top slab.
 const bool bEast = Sample(TEXT("D02"), TEXT("MesaDinerV2_walk_east_0"), 18.75, 5.40);
 const bool bRear = Sample(TEXT("D03"), TEXT("MesaDinerV2_walk_landing_0"), 12.775, 10.75);
 // The slab centres are flat in both generations. Probe fixed points on the two
 // opposite slopes of the east walk as well. ED428 measured the source and
 // collision triangles independently. A stale pair swaps both slopes by >1 cm.
 const double Shift = O.Z - RootOrigin().Z;
 const bool bMoved = FMath::IsNearlyEqual(Shift, .10, .00001);
 if (!bMoved && !FMath::IsNearlyZero(Shift, .00001)) return false;
 const auto Edge = [W, Road, bMoved](double Z, double BaseHeight, double MovedHeight)
 {
  const FVector Expected = S47Three::ToUE(8000. - 18.2, bMoved ? MovedHeight : BaseHeight, Z);
  const FVector Vertical(0., 0., 5.);
  FHitResult Hit;
  const FCollisionQueryParams Params(SCENE_QUERY_STAT(S47MesaBank), true);
  const bool bMatched = W->GetWorld()->LineTraceSingleByChannel(Hit, Expected + Vertical, Expected - Vertical, ECC_Visibility, Params)
      && Hit.bBlockingHit && !Hit.bStartPenetrating && Hit.GetComponent() == Road && Hit.ImpactNormal.Z > 0.
      && FVector::Dist(Expected, Hit.ImpactPoint) <= .3;
  UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47 MesaSite bank moved=%d matched=%d expected=%s actual=%s hit=%s"),
      int32(bMoved), int32(bMatched), *Expected.ToString(), *Hit.ImpactPoint.ToString(), *GetPathNameSafe(Hit.GetComponent()));
  return bMatched;
 };
 const bool bLowerZBank = Edge(1986.2, 4.18834, 4.17618);
 const bool bUpperZBank = Edge(1991.8, 4.17823, 4.19042);
 return bEast && bRear && bLowerZBank && bUpperZBank;
#else
 return false;
#endif
}

bool S47MesaDinerV2::Apply(AS47Web* W, const FVector& O, const TArray<UStaticMesh*>& Meshes, bool bRequireLevel)
{
 using namespace S47MesaDinerV2Local;
 if (!W || Meshes.Num() != UE_ARRAY_COUNT(Names)) return false;
 // Keep the fallback assets alive while the dressing builder loads other packages.
 TArray<TStrongObjectPtr<UStaticMesh>> KeepMeshes;
 for (int32 I = 0; I < Meshes.Num(); ++I)
 {
  if (!Whole(Meshes[I]) || !Meshes[I]->GetPathName().Equals(PartPaths()[I], ESearchCase::CaseSensitive)) return false;
  KeepMeshes.Emplace(Meshes[I]);
 }
 if (!W->Obj(TEXT("world.diner.group"))) return false;
 if (bRequireLevel && (!W->TownLevel || !W->TownLevel->HasMesaParts())) return false;
 for (const FMove& Mv : Moves()) if (!W->Obj(FString(TEXT("world.diner.")) + Mv.Path)) return false;
 // DINER-EXTERIOR-20261119 (Tom: "imprints of windows and a door on the building itself that don't line up with the real windows and
 // doors"): the Tripo albedo (M_MesaV2_Tripo) has its own painted openings, and where the Tripo had a recess prepare.py cut the skin
 // away, so the walls' cream inner leaf showed through as a door or window. M_MesaV2_ShellClean (Tools/mesadinerv2/shell_material.py)
 // projects plain stucco, the red fascia and the roof from the shell's own frame; M_MesaV2_LeafClean keeps the leaf cream inside and
 // gives its outward faces at the outer walls the same stucco. Without them, as before.
 UMaterialInterface* Clean = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MesaDiner/Materials/M_MesaV2_ShellClean.M_MesaV2_ShellClean"), nullptr, LOAD_NoWarn | LOAD_Quiet);
 const TStrongObjectPtr<UMaterialInterface> KeepClean(Clean);
 UMaterialInterface* LeafClean = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MesaDiner/Materials/M_MesaV2_LeafClean.M_MesaV2_LeafClean"), nullptr, LOAD_NoWarn | LOAD_Quiet);
 const TStrongObjectPtr<UMaterialInterface> KeepLeafClean(LeafClean);
 int32 CleanSlots = 0, LeafSlots = 0;
 // Everything above is read-only.
 // REFACTOR-C-20261119: the frame is the diner's root (Origin, yaw 0, scale 1), where the old kit's shell stood (BuildMesaDiner held
 // it there to 0.1 mm and 1e-5 in rotation and scale); the shell itself is gone.
 const FTransform At(FQuat::Identity, S47Three::ToUE(O), FVector::OneVector);
 UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 frame (root): loc=%.6f,%.6f,%.6f quat=%.8f,%.8f,%.8f,%.8f scale=%.6f,%.6f,%.6f"),
  At.GetLocation().X, At.GetLocation().Y, At.GetLocation().Z, At.GetRotation().X, At.GetRotation().Y, At.GetRotation().Z, At.GetRotation().W, At.GetScale3D().X, At.GetScale3D().Y, At.GetScale3D().Z);
 int32 RuntimeFixed = 0, RuntimeDoors = 0;
 auto RuntimePart = [&](int32 I)
 {
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("MesaDinerV2_%s"), Names[I] + 3));
  C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
  C->SetStaticMesh(Meshes[I]); C->SetCastShadow(I != GlassPart);
  FTransform T = At;
  if (I >= 8)
  {
   // the hinge in the old kit's site frame (bx = 2 - y, by = x - 9), as Unreal centimetres in the part's frame
   const FVector2D H = Hinges[I - 8];
   T.SetLocation(At.TransformPosition(FVector(100.0 * (2.0 - H.Y), -100.0 * (H.X - 9.0), 0.0)));
  }
  C->SetWorldTransform(T);
  // Mal/1-2: grey-green steel staff and toilet doors; the leaves' wood becomes today's TealPaint, as D02's and D03's leaves already are
  if (I == StaffDoorsPart) if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MesaDiner/Materials/M_Mesa_TealPaint.M_Mesa_TealPaint"), nullptr, LOAD_NoWarn | LOAD_Quiet))
   for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) if (UMaterialInterface* M = C->GetMaterial(Slot)) if (M->GetName() == TEXT("M_Mesa_Wood")) C->SetMaterial(Slot, Paint);
  if (Clean) for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) if (UMaterialInterface* M = C->GetMaterial(Slot)) if (M->GetName() == TEXT("M_MesaV2_Tripo")) { C->SetMaterial(Slot, Clean); ++CleanSlots; }
  if (LeafClean && I == WallsPart) for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) if (UMaterialInterface* M = C->GetMaterial(Slot)) if (M->GetName() == TEXT("M_Mesa_WallCream")) { C->SetMaterial(Slot, LeafClean); ++LeafSlots; }
  if (I == GlassPart) C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  else
  {
   // floor and sight as the old kit's new pieces: the visibility channel; never the use ray (every proxy keeps its own)
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
  }
  C->RegisterComponent();
  if (C->IsRegistered()) { if (I < StaffDoorsPart || I == GlassPart) ++RuntimeFixed; else ++RuntimeDoors; }
 };
 // Keep the three door models live. Defer the fixed parts only on maps with the new placement actors.
 TArray<UStaticMesh*> Fixed;
 for (int32 I = 0; I < Meshes.Num(); ++I)
 {
  if ((I < StaffDoorsPart || I == GlassPart) && W->TownLevel && W->TownLevel->HasMesaParts()) Fixed.Add(Meshes[I]);
  else RuntimePart(I);
 }
 // today's tubes sit over V2's ceiling: their fittings again under it, on the same anchors (S47FixtureLighting puts the light there too)
 int32 Tubes = 0;
 UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
 UMaterialInterface* Housing = LoadObject<UMaterialInterface>(nullptr, TubeHousing, nullptr, LOAD_NoWarn | LOAD_Quiet);
 UMaterialInterface* Diffuser = LoadObject<UMaterialInterface>(nullptr, TubeDiffuser, nullptr, LOAD_NoWarn | LOAD_Quiet);
 if (Cube && Housing && Diffuser) for (int32 I = 0; I < UE_ARRAY_COUNT(TubeZ); ++I)
 {
  // site frame (bx, by, bz) = (tx, -tz, ty) in metres; Unreal (100 bx, -100 by, 100 bz) in the old shell's frame; the cube is 1 m
  const struct { const TCHAR* Part; double Bz, Sx, Sy, Sz; UMaterialInterface* Mat; } Pieces[] = {
   {TEXT("Housing"), Ceiling - .025, .59, 2.75, .05, Housing}, {TEXT("Diffuser"), TubeH, .34, 2.48, .03, Diffuser}};
  for (const auto& Pc : Pieces)
  {
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("MesaDinerV2_Tube%s%02d"), Pc.Part, I + 1));
   C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
   C->SetStaticMesh(Cube); C->SetMaterial(0, Pc.Mat); C->SetCastShadow(false);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   C->SetWorldTransform(FTransform(At.GetRotation(), At.TransformPosition(FVector(100.0 * -2.0, 100.0 * TubeZ[I], 100.0 * Pc.Bz)), FVector(Pc.Sx, Pc.Sy, Pc.Sz)));
   C->RegisterComponent();
  }
  ++Tubes;
 }
 if (Tubes == 0) UE_LOG(LogS47MesaDinerV2, Warning, TEXT("S47: Mesa Diner V2: today's tube materials missing; the tube light is in, its fittings are not"));
 // MESA-DINER-V2-GROUND: the land under the walk outside D02 and D03 as a pad, and the planed walk itself with its steps (concrete,
 // floor and sight as the shell: the visibility channel, never the use ray)
 int32 Slabs = 0;
 {
  const FVector RO = S47Legs::ORIGINS(TEXT("road"));
  TArray<S47GroundEdits::FPad> Pads;
  for (const FOutWalk& Wk : OutWalks)
  {
   const FS47Rect R = ToWorld(Stepped(Wk, WalkSteps), O);
   S47GroundEdits::FPad Pad; Pad.R.X = (R.MinX + R.MaxX) / 2 - RO.X; Pad.R.Z = (R.MinZ + R.MaxZ) / 2 - RO.Z;
   Pad.R.HalfX = (R.MaxX - R.MinX) / 2; Pad.R.HalfZ = (R.MaxZ - R.MinZ) / 2; Pad.Y = O.Y + WalkTop - PadUnder - RO.Y; Pad.Bank = PadBank;
   Pads.Add(Pad);
  }
  S47GroundEdits::Set(GroundId, Pads, {});
  S47FreeformTerrain::SitesChanged(W);
  UMaterialInterface* Concrete = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MesaDiner/Materials/M_Mesa_Concrete.M_Mesa_Concrete"), nullptr, LOAD_NoWarn | LOAD_Quiet);
  if (Cube && Concrete) for (const FOutWalk& Wk : OutWalks) for (int32 K = 0; K <= WalkSteps; ++K)
  {
   // nested boxes: each step a box one run wider on the open sides and one rise lower, the higher ones over it
   const FPlanRect R = Stepped(Wk, K);
   const double Top = WalkTop - K * StepRise, Bottom = WalkTop - WalkDepth;
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("MesaDinerV2_%s_%d"), *R.Id.Replace(TEXT(":"), TEXT("_")), K));
   C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
   C->SetStaticMesh(Cube); C->SetMaterial(0, Concrete); C->SetCastShadow(K == 0);
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
   const FVector Site(100.0 * (2.0 - (R.Y0 + R.Y1) / 2), -100.0 * ((R.X0 + R.X1) / 2 - 9.0), 100.0 * (Top + Bottom) / 2);
   C->SetWorldTransform(FTransform(At.GetRotation(), At.TransformPosition(Site), FVector(R.Y1 - R.Y0, R.X1 - R.X0, Top - Bottom)));
   C->RegisterComponent(); ++Slabs;
  }
  if (Slabs == 0) UE_LOG(LogS47MesaDinerV2, Warning, TEXT("S47: Mesa Diner V2: the cube or M_Mesa_Concrete is missing; the walk outside D02/D03 is only the land's pad"));
 }
 // the dressing (Dressing(): Mal/1-5 on V2's measured faces), basic shapes in today's materials, text in TextRender; no collision
 // (the walker's own boxes for the stools, the fridge and the planter come with the plan's below)
 int32 Dressed = 0, Undressed = 0;
 {
  UStaticMesh* Shapes[UE_ARRAY_COUNT(DressMeshes)] = {};
  for (int32 K = 0; K < UE_ARRAY_COUNT(DressMeshes); ++K) Shapes[K] = LoadObject<UStaticMesh>(nullptr, DressMeshes[K], nullptr, LOAD_NoWarn | LOAD_Quiet);
  TMap<FString, UMaterialInterface*> Mats;
  const bool bReportDress = !UE_BUILD_SHIPPING && FParse::Param(FCommandLine::Get(), TEXT("S47DinerDressMap"));
  const TArray<FDress>& Ds = Dressing();
  for (int32 I = 0; I < Ds.Num(); ++I)
  {
   const FDress& D = Ds[I];
   const FVector Site(100.0 * (2.0 - D.Y), -100.0 * (D.X - 9.0), 100.0 * (D.Shape == DressText ? D.H : D.H + D.Sz / 2));
   if (D.Shape == DressText)
   {
    // TextRender faces its +X, which is the old shell's +X (bx, toward the parking): the hall side of the kitchen wall
    UTextRenderComponent* T = NewObject<UTextRenderComponent>(W, MakeUniqueObjectName(W, UTextRenderComponent::StaticClass(), FName(*FString::Printf(TEXT("MesaDinerV2_DressText%03d"), I))));
    T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(W->GetRootComponent());
    T->SetText(FText::FromString(D.Text)); T->SetTextRenderColor(FColor(38, 30, 22)); T->SetWorldSize(float(100.0 * D.Sz));
    T->SetHorizontalAlignment(D.Align < 0 ? EHTA_Left : D.Align > 0 ? EHTA_Right : EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
    T->SetCollisionEnabled(ECollisionEnabled::NoCollision); T->SetCastShadow(false);
    T->SetWorldTransform(FTransform(At.GetRotation(), At.TransformPosition(Site)));
    T->RegisterComponent(); ++Dressed; continue;
   }
   UMaterialInterface*& Mat = Mats.FindOrAdd(D.Mat);
   if (!Mat) Mat = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/MesaDiner/Materials/M_Mesa_%s.M_Mesa_%s"), D.Mat, D.Mat), nullptr, LOAD_NoWarn | LOAD_Quiet);
   UStaticMesh* Shape = D.Shape < UE_ARRAY_COUNT(Shapes) ? Shapes[D.Shape] : nullptr;
   const FName Key = DressKey(D);
   if (!Key.IsNone())
   {
    auto* Bound = W->TownLevel ? W->TownLevel->Claim(Key) : nullptr;
    if (bReportDress)
    {
     if (Bound && FrontCupSlot(D.Id) != INDEX_NONE)
     {
      const FVector Actual = Bound->GetComponentLocation();
      UE_LOG(LogTemp, Display, TEXT("S47 Mesa cup key=%s actual=%.6f,%.6f,%.6f mesh=%s material=%s collision=%d"),
       *Key.ToString(), Actual.X, Actual.Y, Actual.Z, *GetPathNameSafe(Bound->GetStaticMesh()),
       *GetPathNameSafe(Bound->GetMaterial(0)), int32(Bound->BodyInstance.GetCollisionEnabled(false)));
     }
     // Join to the inventory by index once. The saved actor retains the plan id across reorderings.
     const FVector Pos = At.TransformPosition(Site);
     UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47_DINER_DRESS index=%d key=%s xyz=%.6f,%.6f,%.6f scale=%.6f,%.6f,%.6f mesh=%s material=%s claimed=%d"),
      I, *Key.ToString(), Pos.X, Pos.Y, Pos.Z, D.Sy, D.Sx, D.Sz, *GetPathNameSafe(Shape), *GetPathNameSafe(Mat), int32(Bound != nullptr));
    }
    if (Bound) { ++Dressed; continue; }
    if (bRequireLevel) return false;
   }
   if (!Mat || !Shape) { ++Undressed; continue; }
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(*FString::Printf(TEXT("MesaDinerV2_Dress%03d"), I))));
   C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
   if (!Key.IsNone()) C->ComponentTags.AddUnique(Key);
   C->SetStaticMesh(Shape); C->SetMaterial(0, Mat);
   const FString MatName(D.Mat);
   C->SetCastShadow(!(MatName == TEXT("WindowGlass") || MatName == TEXT("PendantGlow")) && D.Sz > .03);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   // the basic shapes are 1 m and centred; the old shell's local X is plan -y, its Y plan -x
   // a lying cylinder: along plan x (the shell's local Y) by a roll, along plan y (local X) by a pitch; the mesh's own axes scaled first
   const FQuat Lie = D.Axis == 1 ? FQuat(FRotator(0, 0, 90)) : D.Axis == 2 ? FQuat(FRotator(90, 0, 0)) : FQuat::Identity;
   const FVector Scale = D.Axis == 1 ? FVector(D.Sy, D.Sz, D.Sx) : D.Axis == 2 ? FVector(D.Sz, D.Sx, D.Sy) : FVector(D.Sy, D.Sx, D.Sz);
   C->SetWorldTransform(FTransform(At.GetRotation() * Lie, At.TransformPosition(Site), Scale));
   C->RegisterComponent(); ++Dressed;
  }
 }
 if (Undressed > 0) UE_LOG(LogS47MesaDinerV2, Warning, TEXT("S47: Mesa Diner V2: %d dressing pieces left out (a basic shape or a today's material missing)"), Undressed);
 // walk boxes: today's unnamed boxes inside the footprint give way to the plan's; zones for the kitchen, D02, the apron and the walks
 // The boxes to retire belong to the export, not the new frame.
 const FVector Old = RootOrigin();
 int32 Off = 0, On = 0;
 const TArray<FS47Rect> NewBoxes = Join(Join(Join(World(Walls(), O), World(Furniture(), O)), World(Leaves(), O)), World(DressColliders(), O));
 for (const TCHAR* Walk : {TEXT("road"), TEXT("diner")})
 {
  for (FS47Rect& R : W->CollidersMutable(Walk))
   if (R.bEnabled && R.Id.IsEmpty() && R.MinX >= Old.X - 8.05 && R.MaxX <= Old.X + 2.05 && R.MinZ >= Old.Z - 9.05 && R.MaxZ <= Old.Z + 9.05) { R.bEnabled = false; ++Off; }
  W->CollidersMutable(Walk).Append(NewBoxes); On += NewBoxes.Num();
  W->ZonesMutable(Walk).Append(World(Zones(), O));
 }
 for (const FMove& Mv : Moves())
 {
  FS47Obj Ob = W->Obj(FString(TEXT("world.diner.")) + Mv.Path);
  Ob.SetPosition(ThreeLocal(Mv.X, Mv.Y, Mv.H));
 }
 // MESA-DINER-V2-20261119: the player's anchors in the hall (the supper scene, chapter 5, the town's morning) on V2's floor: "stool"
 // (plan 9.00, 4.80) is in the mid booths now, so it goes to the counter aisle in front of the counter and the hatch; "phone" (0.95,
 // 1.60) was 0.15 m from the west window booth, so it steps back into the west cross, facing the payphone.
 // "arrive" and "truckPark" stay on the lot. BuildMesaDiner handles the D01 pair.
 for (const FAnchor& A : Anchors())
 {
  const FVector L = ThreeLocal(A.X, A.Y, 0); FS47Pose Po; Po.X = O.X + L.X; Po.Z = O.Z + L.Z; Po.Yaw = A.Yaw; Po.bValid = true;
  if (!W->SetPose(FString(TEXT("world.diner.anchors.")) + A.Id, Po)) UE_LOG(LogS47MesaDinerV2, Warning, TEXT("S47: Mesa Diner V2: no anchor %s to move"), A.Id);
 }
 // MESA-DINER-V2-20261119 (seen at 08:00): on the mid booth's west bench the driver faced the counter (+y), as on his old stool, sideways
 // into the bench back: a quarter turn faces him across his table (+x). BuildMesaDiner runs once per load, on the export's rotation.
 if (FS47Obj Driver = W->Obj(TEXT("world.diner.objs.driver"))) Driver.SetRotY(Driver.Rotation().Y - UE_DOUBLE_HALF_PI);
 // Commit only at the success point, after the checks, plan, dressing, walk sets and proxies.
 const bool bBound = !Fixed.IsEmpty() && W->TownLevel && W->TownLevel->ClaimMesa(Fixed, At, Clean, LeafClean, CleanSlots, LeafSlots);
 if (!bBound && !Fixed.IsEmpty())
 {
  if (bRequireLevel) return false;
  UE_LOG(LogS47MesaDinerV2, Warning, TEXT("S47: Mesa fixed set incompatible, retaining all seven runtime models"));
  for (int32 I = 0; I < Meshes.Num(); ++I) if (Fixed.Contains(Meshes[I])) RuntimePart(I);
 }
 UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47 Mesa fixed level=%d runtime=%d doors=%d"), bBound ? Fixed.Num() : 0, RuntimeFixed, RuntimeDoors);
 UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 exterior: %s"), CleanSlots > 0 ? *FString::Printf(TEXT("M_MesaV2_ShellClean on %d Tripo slot(s), M_MesaV2_LeafClean on %d wall slot(s)"), CleanSlots, LeafSlots) : (bBound ? TEXT("level-authored exterior") : TEXT("the Tripo albedo (M_MesaV2_ShellClean not in this build)")));
 UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 in: %d parts on the diner's root, %d old walk boxes off, %d new, %d zones, %d anchors moved, %d tube fittings under the ceiling, %d dressing pieces, %d walk slabs outside D02/D03"),
  Meshes.Num(), Off, On, Zones().Num() * 2, Moves().Num(), Tubes, Dressed, Slabs);
 return true;
}

bool S47MesaDinerV2::AuditData(AS47Web* W, const FVector& O, TArray<FString>& Lines)
{
 using namespace S47MesaDinerV2Local;
 bool bAll = true;
 const auto Check = [&](bool bOk, const FString& What) { Lines.Add(FString::Printf(TEXT("%s Mesa Diner V2 audit: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); bAll &= bOk; };
 if (!W) { Check(false, TEXT("no web")); return false; }
 for (const TCHAR* Walk : {TEXT("diner"), TEXT("road")})
 {
  const TArray<FS47Rect>& Cs = W->CollidersMutable(Walk);
  const TArray<FS47Rect>& Zs = W->ZonesMutable(Walk);
  FString Why;
  const struct { const TCHAR* Name; TArray<FVector2D> Pts; } Routes[] = {
   {TEXT("green D01 > front aisle > D02 > lot"), RouteGreen()}, {TEXT("green back"), Reversed(RouteGreen())},
   {TEXT("rust D01 > west cross > counter aisle > D02 > lot"), RouteRust()}, {TEXT("rust back"), Reversed(RouteRust())},
   {TEXT("staff hall > D04 > kitchen > D03 > east walk > lot"), RouteStaff()}, {TEXT("staff back"), Reversed(RouteStaff())}};
  for (const auto& R : Routes) { Why.Reset(); Check(RouteClear(Cs, Zs, R.Pts, O, Radius, Why), FString::Printf(TEXT("%s: %s %s"), Walk, R.Name, *Why)); }
  // a blocked door: from the coffee the other one still leads out
  TArray<FS47Rect> NoD01 = Cs; NoD01.Add(ToWorld(P(8.40, 9.60, -.10, .30, TEXT("blocked:D01")), O));
  TArray<FS47Rect> NoD02 = Cs; NoD02.Add(ToWorld(P(17.70, 18.30, 4.80, 6.00, TEXT("blocked:D02")), O));
  Why.Reset(); Check(RouteClear(NoD01, Zs, {{10.15, 5.7}, {15.8, 5.7}, {15.8, 5.4}, {19.6, 5.4}, {19.6, -1.5}}, O, Radius, Why), FString::Printf(TEXT("%s: D01 blocked, out by D02 %s"), Walk, *Why));
  Why.Reset(); Check(RouteClear(NoD02, Zs, {{10.15, 5.7}, {15.8, 5.7}, {15.8, 2.6}, {9.0, 2.6}, {9.0, -1.5}}, O, Radius, Why), FString::Printf(TEXT("%s: D02 blocked, out by D01 %s"), Walk, *Why));
 }
 // MESA-DINER-V2-GROUND: the walk outside D02 and D03 is the planed walk at WalkTop. Under it the land is no higher than 0.15 m over the
 // floor (it would come through) and no lower than the walk reaches; at the foot of its steps the land is within 0.15 m of the lowest
 // step (or over it, as high as 0.15 m over the floor): nowhere a step over 0.15 m from the floor to the land
 const FVector RO = S47Legs::ORIGINS(TEXT("road"));
 const auto LandAt = [&](double X, double Y) { const FVector L = ThreeLocal(X, Y, 0); return S47RoadTerrain::SurfaceY(O.X + L.X - RO.X, O.Z + L.Z - RO.Z) + RO.Y - O.Y; };
 double UnderHi = -1e9, UnderLo = 1e9, FootHi = -1e9, FootLo = 1e9; FVector2D UnderHiAt, UnderLoAt, FootHiAt, FootLoAt;
 const auto Note = [](double V, const FVector2D& Q, double& Hi, FVector2D& HiAt, double& Lo, FVector2D& LoAt) { if (V > Hi) { Hi = V; HiAt = Q; } if (V < Lo) { Lo = V; LoAt = Q; } };
 const double LowStep = WalkTop - WalkSteps * StepRise;
 for (const FOutWalk& Wk : OutWalks)
 {
  const FPlanRect In = Stepped(Wk, WalkSteps);
  for (double X = In.X0; X <= In.X1 + 1e-6; X += .25) for (double Y = In.Y0; Y <= In.Y1 + 1e-6; Y += .25) Note(LandAt(X, Y), FVector2D(X, Y), UnderHi, UnderHiAt, UnderLo, UnderLoAt);
  // the foot: 0.10 m out from the lowest step along every open side
  const FPlanRect F = Stepped(Wk, WalkSteps);
  for (double X = F.X0; X <= F.X1 + 1e-6; X += .25)
  {
   if (Wk.Open[2]) { const FVector2D Q(X, F.Y0 - .10); Note(LandAt(Q.X, Q.Y), Q, FootHi, FootHiAt, FootLo, FootLoAt); }
   if (Wk.Open[3]) { const FVector2D Q(X, F.Y1 + .10); Note(LandAt(Q.X, Q.Y), Q, FootHi, FootHiAt, FootLo, FootLoAt); }
  }
  for (double Y = F.Y0; Y <= F.Y1 + 1e-6; Y += .25)
  {
   if (Wk.Open[0]) { const FVector2D Q(F.X0 - .10, Y); Note(LandAt(Q.X, Q.Y), Q, FootHi, FootHiAt, FootLo, FootLoAt); }
   if (Wk.Open[1]) { const FVector2D Q(F.X1 + .10, Y); Note(LandAt(Q.X, Q.Y), Q, FootHi, FootHiAt, FootLo, FootLoAt); }
  }
 }
 Check(UnderHi <= .15 && UnderLo >= WalkTop - WalkDepth, FString::Printf(TEXT("the planed walk outside D02 and D03 is %+.2f m from the floor; the land under it %+.2f (plan %.2f, %.2f) to %+.2f m (plan %.2f, %.2f), within +0.15 and the walk's foot %+.2f"),
  WalkTop, UnderLo, UnderLoAt.X, UnderLoAt.Y, UnderHi, UnderHiAt.X, UnderHiAt.Y, WalkTop - WalkDepth));
 Check(FootHi <= .15 && FootLo >= LowStep - .15, FString::Printf(TEXT("the land at the foot of its %d steps of %.2f m is %+.2f (plan %.2f, %.2f) to %+.2f m (plan %.2f, %.2f) from the floor: no step over 0.15 m to the land (%+.2f..+0.15)"),
  WalkSteps, StepRise, FootLo, FootLoAt.X, FootLoAt.Y, FootHi, FootHiAt.X, FootHiAt.Y, LowStep - .15));
 return bAll;
}

// MESA-DINER-V2-20261119 (byggeplanens trinn 3): the routes walked by the game's own walker, its collision and its walk sets, not only
// sampled on the plan: both public routes both ways, D01 blocked and D02 blocked both ways, the staff route by D04 and D03 both ways,
// D05 and D06 in and out; and once with D01 blocked straight at it, which must stall (the blocks do stop the walker).
namespace S47MesaDinerV2Local
{
 struct FWalkRoute { const TCHAR* Id; const TCHAR* Name; TArray<FVector2D> Pts; TArray<FPlanRect> Blocks; bool bMustStall = false; };
 TArray<FWalkRoute> WalkRoutes()
 {
  const FPlanRect NoD01 = P(8.40, 9.60, -.10, .30, TEXT("audit:blockD01")), NoD02 = P(17.70, 18.30, 4.80, 6.00, TEXT("audit:blockD02"));
  const TArray<FVector2D> OutByD02 = {{10.15, 5.7}, {15.8, 5.7}, {15.8, 5.4}, {19.6, 5.4}, {19.6, -1.5}};
  const TArray<FVector2D> OutByD01 = {{10.15, 5.7}, {15.8, 5.7}, {15.8, 2.6}, {9.0, 2.6}, {9.0, -1.5}};
  return {
   {TEXT("green"), TEXT("green: lot > D01 > front aisle > east cross > D02 > east walk > lot"), S47MesaDinerV2::RouteGreen(), {}},
   {TEXT("green-back"), TEXT("green back: lot > D02 > front aisle > D01 > lot"), Reversed(S47MesaDinerV2::RouteGreen()), {}},
   {TEXT("rust"), TEXT("rust: lot > D01 > west cross > counter aisle > D02 > lot"), S47MesaDinerV2::RouteRust(), {}},
   {TEXT("rust-back"), TEXT("rust back: lot > D02 > counter aisle > west cross > D01 > lot"), Reversed(S47MesaDinerV2::RouteRust()), {}},
   {TEXT("d01-out"), TEXT("D01 blocked: coffee > D02 > lot"), OutByD02, {NoD01}},
   {TEXT("d01-in"), TEXT("D01 blocked: lot > D02 > coffee"), Reversed(OutByD02), {NoD01}},
   {TEXT("d02-out"), TEXT("D02 blocked: coffee > D01 > lot"), OutByD01, {NoD02}},
   {TEXT("d02-in"), TEXT("D02 blocked: lot > D01 > coffee"), Reversed(OutByD01), {NoD02}},
   {TEXT("staff"), TEXT("staff: hall > D04 > kitchen > D03 > rear landing > east walk > lot"), S47MesaDinerV2::RouteStaff(), {}},
   {TEXT("staff-back"), TEXT("staff back: lot > D03 > kitchen > D04 > hall"), Reversed(S47MesaDinerV2::RouteStaff()), {}},
   {TEXT("d05"), TEXT("D05: hall > kitchen > hall"), {{14.7, 5.9}, {14.7, 7.7}, {13.3, 7.7}, {14.7, 7.7}, {14.7, 5.9}}, {}},
   {TEXT("d06"), TEXT("D06: hall > toilet > hall"), {{16.6, 5.9}, {16.6, 8.5}, {16.6, 5.9}}, {}},
   {TEXT("stall"), TEXT("D01 blocked, straight at it from the lot (must stall)"), {{9.0, -1.5}, {9.0, 2.6}}, {NoD01}, true}};
 }
 // the hall's proxies picked by the use ray (2.4 m) from where a guest stands at them (plan x, y), the moved ones and the kept ones
 struct FPickAt { const TCHAR* Id; double X, Y; };
 const FPickAt Picks[] = {{TEXT("counter"), 9.00, 5.60}, {TEXT("coffee"), 9.00, 5.60}, {TEXT("menu"), 12.00, 5.60}, {TEXT("waitress"), 9.00, 5.60},
  {TEXT("driver"), 6.24, 2.90}, {TEXT("booth"), 5.95, 2.60}, {TEXT("clipping"), 8.00, 2.00}, {TEXT("window"), 9.60, 1.00}, {TEXT("door"), 9.00, 1.40},
  {TEXT("payphone"), .85, 2.15}, {TEXT("jukebox"), 15.80, 3.10}};
}

void S47MesaDinerV2::WalkAudit(AS47Web* W, const FVector& O, TFunction<TOptional<bool>()> Prerequisites)
{
 using namespace S47MesaDinerV2Local;
 if (!W || !W->GetWorld()) return;
 struct FState
 {
  TArray<FWalkRoute> Routes; FString Only; int32 Route = -1, Pt = 0, Passed = 0, Failed = 0, Pick = 0, PicksOk = 0;
  double T = 0, RouteAt = 0, MovedAt = 0, LastX = 0, LastZ = 0, FloorLo = 0, FloorHi = 0, Walked = 0; bool bDone = false;
 };
 const TSharedRef<FState> S = MakeShared<FState>(); S->Routes = WalkRoutes();
 const TCHAR* Cmd = FCommandLine::Get();
 FString Token;
 while (FParse::Token(Cmd, Token, false))
 {
  if (!Token.StartsWith(TEXT("-S47MesaRoute"))) continue;
  if (S->Only.IsEmpty() && Token.RemoveFromStart(TEXT("-S47MesaRoute=")) && !Token.IsEmpty())
   S->Routes.RemoveAll([&](const FWalkRoute& R) { return !Token.Equals(R.Id, ESearchCase::IgnoreCase); });
  else S->Routes.Reset();
  if (S->Routes.Num() != 1)
  {
   UE_LOG(LogS47MesaDinerV2, Error, TEXT("S47: Mesa Diner V2 partial walk FAIL: invalid or repeated -S47MesaRoute"));
   FPlatformMisc::RequestExitWithStatus(false, 1);
   return;
  }
  S->Only = S->Routes[0].Id;
  UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 PARTIAL walk selected %s"), *S->Only);
 }
 const TWeakObjectPtr<AS47Web> Self(W); FTimerHandle Timer;
 W->GetWorldTimerManager().SetTimer(Timer, [Self, S, O, Prerequisites] {
  if (S->bDone) return;
  AS47Web* Web = Self.Get(); US47Main* M = Web ? US47Main::Get(Web) : nullptr;
  if (!Web || !M || !M->Player || !M->World || S47Startup::Blocking() || M->Mode != US47Main::EMode::Play) return;
  const TOptional<bool> Initial = Prerequisites();
  if (!Initial.IsSet()) return;
  S->T += .1;
  AS47Walker* Pl = M->Player;
  const auto Plan = [&O](double X, double Z) { return FVector2D(9.0 - (Z - O.Z), 2.0 - (X - O.X)); };
  const auto Unblock = [Web] { for (const TCHAR* Walk : {TEXT("road"), TEXT("diner")}) Web->CollidersMutable(Walk).RemoveAll([](const FS47Rect& R) { return R.Id.StartsWith(TEXT("mesaDinerV2:audit:")); }); };
  const auto Next = [&](bool bPass, const FString& Why)
  {
   if (S->Route >= 0)
   {
    const FWalkRoute& R = S->Routes[S->Route];
    (bPass ? S->Passed : S->Failed) += 1;
    UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 walk %s: %s: %s (%.1f m in %.1f s, floor %+.2f..%+.2f m)"), bPass ? TEXT("PASS") : TEXT("FAIL"), R.Name, *Why,
     S->Walked, S->T - S->RouteAt, S->FloorLo, S->FloorHi);
   }
   Unblock(); Pl->TestMove.Reset();
   if (++S->Route >= S->Routes.Num())
   {
    S->bDone = true;
    const bool bAll = Initial.GetValue() && S->Failed == 0 && S->Passed == S->Routes.Num() && S->PicksOk == int32(UE_ARRAY_COUNT(Picks));
    if (!S->Only.IsEmpty())
    {
     UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 PARTIAL walk %s route=%s passed=%d picks=%d/%d prerequisites=%d"),
      bAll ? TEXT("PASS") : TEXT("FAIL"), *S->Only, S->Passed, S->PicksOk, int32(UE_ARRAY_COUNT(Picks)), int32(Initial.GetValue()));
    }
    else UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 walk audit %s: %d of %d routes, %d of %d picks"), bAll ? TEXT("PASS") : TEXT("FAIL"), S->Passed, S->Routes.Num(),
     S->PicksOk, int32(UE_ARRAY_COUNT(Picks)));
    FPlatformMisc::RequestExitWithStatus(false, bAll ? 0 : 1);
    return;
   }
   const FWalkRoute& R = S->Routes[S->Route];
   M->World->Enter(TEXT("diner"));
   for (const FPlanRect& B : R.Blocks) for (const TCHAR* Walk : {TEXT("road"), TEXT("diner")}) Web->CollidersMutable(Walk).Add(ToWorld(B, O));
   const FVector L = ThreeLocal(R.Pts[0].X, R.Pts[0].Y, 0); const FVector2D D = R.Pts[1] - R.Pts[0];
   Pl->Place(O.X + L.X, O.Z + L.Z, FMath::Atan2(D.Y, D.X)); Pl->bTestRun = false;
   S->Pt = 1; S->RouteAt = S->MovedAt = S->T; S->LastX = Pl->Pos.X; S->LastZ = Pl->Pos.Z; S->Walked = 0; S->FloorLo = S->FloorHi = Pl->FloorY - O.Y;
  };
  // first the picks: stand at the spot facing the proxy, a few frames for the eye, then the use ray
  if (S->Pick < int32(UE_ARRAY_COUNT(Picks)))
  {
   const FPickAt& K = Picks[S->Pick];
   const FS47Obj Proxy = Web->Obj(FString(TEXT("world.diner.proxies.")) + K.Id);
   if (S->RouteAt <= 0)
   {
    M->World->Enter(TEXT("diner"));
    const FVector L = ThreeLocal(K.X, K.Y, 0); const FVector T = Proxy ? Proxy.WorldPosition() : FVector::ZeroVector;
    Pl->Place(O.X + L.X, O.Z + L.Z, FMath::Atan2(-(T.X - (O.X + L.X)), -(T.Z - (O.Z + L.Z)))); Pl->TestMove.Reset();
    S->RouteAt = S->T; return;
   }
   if (S->T - S->RouteAt < .4) return;
   const FVector Eye = Pl->EyeUE();
   const FString Got = Proxy && M->Inter ? M->Inter->Pick(Eye, S47Three::ToUE(Proxy.WorldPosition()) - Eye) : FString();
   const bool bOk = Got == FString(TEXT("diner:")) + K.Id;
   S->PicksOk += bOk ? 1 : 0;
   UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 pick %s: %s from plan (%.2f, %.2f), %.2f m: '%s'"), bOk ? TEXT("PASS") : TEXT("FAIL"), K.Id, K.X, K.Y,
    FVector::Dist(Eye, S47Three::ToUE(Proxy ? Proxy.WorldPosition() : FVector::ZeroVector)) / 100.0, *Got);
   ++S->Pick; S->RouteAt = 0;
   if (S->Pick == int32(UE_ARRAY_COUNT(Picks)))
   {
    const bool bPicks = S->PicksOk == S->Pick;
    UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 picks %s: %d of %d proxies"), bPicks ? TEXT("PASS") : TEXT("FAIL"), S->PicksOk, S->Pick);
    if (!bPicks) ++S->Failed;
   }
   return;
  }
  if (S->Route < 0) { Next(true, FString()); return; }
  const FWalkRoute& R = S->Routes[S->Route];
  const FVector2D At = Plan(Pl->Pos.X, Pl->Pos.Z);
  const double Step = FVector2D(Pl->Pos.X - S->LastX, Pl->Pos.Z - S->LastZ).Size();
  if (Step > .03) { S->Walked += Step; S->MovedAt = S->T; S->LastX = Pl->Pos.X; S->LastZ = Pl->Pos.Z; }
  S->FloorLo = FMath::Min(S->FloorLo, Pl->FloorY - O.Y); S->FloorHi = FMath::Max(S->FloorHi, Pl->FloorY - O.Y);
  while (S->Pt < R.Pts.Num() && FVector2D::Distance(At, R.Pts[S->Pt]) < .15) ++S->Pt;
  if (S->Pt >= R.Pts.Num())
  {
   Next(!R.bMustStall, R.bMustStall ? TEXT("walked through a blocked door") : FString::Printf(TEXT("reached plan (%.2f, %.2f)"), At.X, At.Y));
   return;
  }
  if (S->T - S->MovedAt > 2.0)
  {
   // what holds the walker: every enabled box of the area within its radius and 10 cm, in plan terms, and the zones under it
   if (!R.bMustStall)
   {
    FString Near; int32 Count = 0;
    for (const FS47Rect& C : Web->Colliders())
    {
     if (!C.bEnabled || Count >= 10) continue;
     const double Dx = FMath::Max3(C.MinX - Pl->Pos.X, 0.0, Pl->Pos.X - C.MaxX), Dz = FMath::Max3(C.MinZ - Pl->Pos.Z, 0.0, Pl->Pos.Z - C.MaxZ);
     if (Dx * Dx + Dz * Dz > FMath::Square(Pl->Radius + .10)) continue;
     Near += FString::Printf(TEXT(" [%s plan x %.2f..%.2f y %.2f..%.2f h %.1f..%.1f]"), C.Id.IsEmpty() ? TEXT("unnamed") : *C.Id, 9.0 - (C.MaxZ - O.Z), 9.0 - (C.MinZ - O.Z),
      2.0 - (C.MaxX - O.X), 2.0 - (C.MinX - O.X), FMath::Max(C.MinY, -99.0), FMath::Min(C.MaxY, 99.0));
     ++Count;
    }
    FString Zn; for (const FS47Rect& Z : Web->Zones()) if (Z.bEnabled && Pl->Pos.X >= Z.MinX - .4 && Pl->Pos.X <= Z.MaxX + .4 && Pl->Pos.Z >= Z.MinZ - .4 && Pl->Pos.Z <= Z.MaxZ + .4) Zn += TEXT(" ") + (Z.Id.IsEmpty() ? FString(TEXT("unnamed")) : Z.Id);
    UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 walk stuck: area %s, boxes%s; zones within 0.4 m:%s"), *Web->Area(), *Near, *Zn);
   }
   // A frozen pawn, a blocked spawn or a stall elsewhere must never pass the closed-D01 test.
   bool bStoppedAtBlock = false;
   if (R.bMustStall && R.Blocks.Num() == 1 && S->Walked >= 1.0 && FMath::Abs(At.X - R.Pts[0].X) <= .04)
   {
    const FS47Rect Block = ToWorld(R.Blocks[0], O);
    const double Gap = Pl->Pos.X - Block.MaxX - Pl->Radius;
    if (Gap >= -.005 && Gap <= .04)
     for (const FS47Rect& C : Web->Colliders())
      if (C.bEnabled && C.Id == Block.Id && FMath::IsNearlyEqual(C.MaxX, Block.MaxX, .001)
          && Pl->Pos.Z >= C.MinZ && Pl->Pos.Z <= C.MaxZ) { bStoppedAtBlock = true; break; }
   }
   Next(bStoppedAtBlock, FString::Printf(TEXT("%s at plan (%.2f, %.2f), %.2f m short of point %d (%.2f, %.2f)"), R.bMustStall ? TEXT("stopped") : TEXT("stuck"), At.X, At.Y,
    FVector2D::Distance(At, R.Pts[S->Pt]), S->Pt, R.Pts[S->Pt].X, R.Pts[S->Pt].Y));
   return;
  }
  if (S->T - S->RouteAt > 90) { Next(false, TEXT("timeout")); return; }
  const FVector2D D = R.Pts[S->Pt] - At;
  Pl->Yaw = FMath::Atan2(D.Y, D.X); Pl->Pitch = -.06; Pl->TestMove = FVector2D(0, -1);
 }, .1f, true);
}

bool S47MesaDinerV2::SelfTest(TArray<FString>& Lines)
{
 using namespace S47MesaDinerV2Local;
 bool bAll = true;
 const auto Check = [&](bool bOk, const FString& What) { Lines.Add(FString::Printf(TEXT("%s Mesa Diner V2: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); bAll &= bOk; };
 const TArray<FString> Bad = PlanProblems();
 Check(Bad.IsEmpty(), TEXT("the plan's openings are 2.10 m clear or more, the aisles 1.33 m, the side walk 1.35 m, the apron to x 20.75 over y 3.90..7.00 ") + FString::Join(Bad, TEXT("; ")));
 // the walls leave every opening open and nothing else
 bool bOpen = true;
 for (const FOpening& Op : Openings())
 {
  const double Centre = (Op.A0 + Op.A1) / 2;
  const FString W(Op.Wall);
  const FVector2D At = W == TEXT("front") ? FVector2D(Centre, .1) : W == TEXT("back") ? FVector2D(Centre, 9.9) : W == TEXT("east") ? FVector2D(17.9, Centre) : FVector2D(Centre, KitchenY + .07);
  for (const FPlanRect& R : Walls()) bOpen &= !In(R, At.X, At.Y);
 }
 Check(bOpen && Walls().Num() == 12, TEXT("the walls are cut at D01-D06 and nowhere else (12 runs)"));
 // the routes on the plan alone, against today's zones round the diner and the plan's own
 const FVector O(7979.95, 4.309006389843889, 1999.95);
 const TArray<FS47Rect> Cs = Join(Join(Join(World(Walls(), O), World(Furniture(), O)), World(Leaves(), O)), World(DressColliders(), O));
 const TArray<FS47Rect> Zs = Join(World(Zones(), O), World(LotZones(), O));
 FString Why;
 for (const auto& R : {RouteGreen(), Reversed(RouteGreen()), RouteRust(), Reversed(RouteRust()), RouteStaff(), Reversed(RouteStaff())})
 { Why.Reset(); if (!RouteClear(Cs, Zs, R, O, Radius, Why)) break; }
 Check(Why.IsEmpty(), TEXT("both public routes D01 to D02 and the staff route run both ways 0.27 m clear ") + Why);
 TArray<FS47Rect> Shut = Cs; Shut.Add(ToWorld(P(17.70, 18.30, 4.80, 6.00, TEXT("shut")), O)); Why.Reset();
 Check(!RouteClear(Shut, Zs, RouteGreen(), O, Radius, Why), TEXT("a shut D02 does stop the green route (the route test can fail)"));
 // the moved anchors stand on their surfaces, out of the walk boxes but where they belong
 bool bTop = true, bFree = true;
 for (const FMove& M : Moves())
 {
  const FString Path(M.Path);
  if (Path.StartsWith(TEXT("objs.")) && M.H == 1.0) bTop &= In(Counter, M.X, M.Y);
  if (Path.Contains(TEXT("waitress"))) { for (const FS47Rect& C : Cs) { const FVector L = ThreeLocal(M.X, M.Y, 0); bFree &= !(O.X + L.X > C.MinX - .2 && O.X + L.X < C.MaxX + .2 && O.Z + L.Z > C.MinZ - .2 && O.Z + L.Z < C.MaxZ + .2); } bFree &= M.Y > KitchenY + Partition && M.X > Hatch.X0 && M.X < Hatch.X1; }
  if (Path.Contains(TEXT("driver"))) bFree &= In(Mid, M.X, M.Y);
 }
 Check(bTop && bFree && Moves().Num() == 10, TEXT("cups and the pot on the counter top, the waitress free behind the hatch, the driver on a mid booth"));
 // MESA-DINER-V2-20261119: the player's moved anchors stand in the hall, the walker's radius clear of every V2 box
 bool bAnchorsClear = Anchors().Num() == 2;
 for (const FAnchor& A : Anchors())
 {
  const FVector L = ThreeLocal(A.X, A.Y, 0); const double X = O.X + L.X, Z = O.Z + L.Z;
  for (const FS47Rect& C : Cs) { const double Dx = FMath::Max3(C.MinX - X, 0.0, X - C.MaxX), Dz = FMath::Max3(C.MinZ - Z, 0.0, Z - C.MaxZ); bAnchorsClear &= Dx * Dx + Dz * Dz >= Radius * Radius; }
  bAnchorsClear &= In(Zones()[0], A.X, A.Y);
 }
 Check(bAnchorsClear, TEXT("the player's stool and phone anchors stand in the hall, 0.27 m clear of V2's boxes"));
 // the fallback: with any part missing nothing is applied (the web export's diner); a wrong path gives no mesh
 Check(!Apply(nullptr, O, {}) && !Apply(nullptr, O, TArray<UStaticMesh*>{nullptr}) && PartPaths().Num() == 10 && FString(PartPaths()[0]).StartsWith(TEXT("/Game/Licensed/Tripo20261115/Diner/SM_MesaV2_Shell")),
  TEXT("without every part (or without the diner's root) nothing is applied: the web export's diner stays"));
 // today's light under V2's ceiling: tubes under it and over every door head, the pass's strip inside the hatch over the counter
 const FVector HL = HatchLight();
 const double HX = 9.0 - HL.Z, HY = 2.0 - HL.X;
 Check(TubeH < Ceiling && TubeH > MinHead + .5 && HX > Hatch.X0 && HX < Hatch.X1 && HY > KitchenY && HY < KitchenY + Partition && HL.Y > Hatch.Y0 && HL.Y < Hatch.Y1,
  FString::Printf(TEXT("the tubes at %.2f under the %.2f ceiling, the pass light in the hatch (plan %.2f, %.2f, h %.2f)"), TubeH, Ceiling, HX, HY, HL.Y));
 // the review's view with V2 in: in the front aisle, clear of the booths, the counter ahead (+y in the plan)
 double CX = 0, CZ = 0, CYaw = 0, CPitch = 0; ReviewCamera(CX, CZ, CYaw, CPitch);
 const double PX = 9.0 - (CZ - O.Z), PY = 2.0 - (CX - O.X);
 bool bCam = PY - WindowEast.Y1 > Radius && Mid.Y0 - PY > Radius && In(Zones()[0], PX, PY) && PX > Counter.X0 && PX < Counter.X1 && FMath::IsNearlyEqual(CYaw, UE_DOUBLE_HALF_PI) && CPitch < 0;
 for (const FPlanRect& F : Furniture()) bCam &= !In(F, PX, PY);
 Check(bCam, FString::Printf(TEXT("the review's diner view stands in the front aisle (plan %.2f, %.2f) facing the counter"), PX, PY));
 // the same anchors as plan.py's: the old kit's frame (D01 at x 8.40..9.60 is the old doorway tz -0.6..0.6)
 const FS47Rect D01 = ToWorld(P(8.40, 9.60, 0, .2, TEXT("D01")), O);
 Check(FMath::IsNearlyEqual(D01.MinZ - O.Z, -.6, 1e-6) && FMath::IsNearlyEqual(D01.MaxZ - O.Z, .6, 1e-6) && FMath::IsNearlyEqual(D01.MaxX - O.X, 2.0, 1e-6),
  TEXT("the plan's D01 is the old kit's doorway (Three tz -0.6..0.6 at tx 2.0)"));
 // MESA-DINER-V2-DRESSING: every piece inside the shell (or by D02/D03 outside), on a floor, counter, table, shelf, wall, ceiling or leaf,
 // out of the walk lines and the door swings
 const TArray<FString> DressBad = DressProblems();
 Check(DressBad.IsEmpty() && Dressing().Num() > 200, FString::Printf(TEXT("the %d dressing pieces stand in the shell, on a surface, out of the walk lines and door swings "), Dressing().Num())
  + FString::Join(TArray<FString>(DressBad.GetData(), FMath::Min(DressBad.Num(), 6)), TEXT("; ")));
 TSet<FName> DecorKeys;
 bool bUnique = true;
 for (const FDress& D : Dressing())
 {
  const FName Key = DressKey(D);
  if (Key.IsNone()) continue;
  bUnique &= !DecorKeys.Contains(Key);
  DecorKeys.Add(Key);
 }
 Check(bUnique && DecorKeys.Contains(FName(TEXT("S47TownPart.diner.trim:counterLip"))),
  FString::Printf(TEXT("%d fixed decorations have unique Town keys independent of their indices"), DecorKeys.Num()));
 // ...and by the anchors they dress: the menu proxy on the board, the brewer behind the coffee, a holder on every table and the counter,
 // the till by the regular's cup; the jukebox and the payphone (today's SM_Mesa_Fixtures, kept) on their plan places
 const auto Find = [](const TCHAR* Id) { for (const FDress& D : Dressing()) if (D.Id == Id) return &D; return static_cast<const FDress*>(nullptr); };
 const FDress* Menu = Find(TEXT("menu:frame")); const FDress* Brewer = Find(TEXT("brewer:body")); const FDress* Till = Find(TEXT("till:body"));
 const FMove* MenuMove = Moves().FindByPredicate([](const FMove& M) { return FCString::Strcmp(M.Path, TEXT("proxies.menu")) == 0; });
 const FMove* Coffee = Moves().FindByPredicate([](const FMove& M) { return FCString::Strcmp(M.Path, TEXT("proxies.coffee")) == 0; });
 const FMove* Regular = Moves().FindByPredicate([](const FMove& M) { return FCString::Strcmp(M.Path, TEXT("objs.regularCup")) == 0; });
 int32 Holders = 0; for (const FDress& D : Dressing()) Holders += D.Id.EndsWith(TEXT(":holder")) ? 1 : 0;
 const bool bAnchors = Menu && Brewer && Till && MenuMove && Coffee && Regular
  && FMath::Abs(MenuMove->X - Menu->X) < Menu->Sx / 2 && MenuMove->H > Menu->H && MenuMove->H < Menu->H + Menu->Sz
  && FVector2D::Distance(FVector2D(Coffee->X, Coffee->Y), FVector2D(Brewer->X, Brewer->Y)) < .40
  && FVector2D::Distance(FVector2D(Regular->X, Regular->Y), FVector2D(Till->X, Till->Y)) < .40
  && Holders == Tables().Num() + 2 && Tables().Num() == 9
  && In(Jukebox, 17.21, 3.10) && In(Payphone, .41, 1.60);
 // the aisles walkable with the stools and tables in place: 1.20 m clear depth or more (the walker is 0.54 m across)
 double CounterAisle = 0, FrontAisle = 0; AisleDepths(CounterAisle, FrontAisle);
 Check(CounterAisle >= 1.20 - 1e-6 && FrontAisle >= 1.20 - 1e-6, FString::Printf(TEXT("the counter aisle is %.2f m clear with the stools in, the front aisle %.2f m (1.20 or more)"), CounterAisle, FrontAisle));
 Check(bAnchors, FString::Printf(TEXT("the dressing stands by its anchors: menu proxy on the board, brewer by the coffee, till by the regular's cup, %d napkin holders on 9 tables and the counter"), Holders));
 // MESA-DINER-V2-FACADE (Mal/2): the cornice all round the fascia and the stripe all round the walls but the openings, sampled every
 // 0.10 m (DressProblems has each piece on its face and off the openings); the wall lamps on the wall over D02 and D03, above the door
 // head and within 0.5 m of the opening; the planter on the planed walk outside D02, clear of its swing and leaf
 {
  const TArray<FDress>& Ds = Dressing();
  const auto Covered = [&Ds](const TCHAR* Pre, const FVector2D& Pt, double H)
  {
   for (const FDress& D : Ds) if (D.Id.StartsWith(Pre))
   {
    const FBox3 B = Foot(D);
    if (Pt.X >= B.X0 - 1e-6 && Pt.X <= B.X1 + 1e-6 && Pt.Y >= B.Y0 - 1e-6 && Pt.Y <= B.Y1 + 1e-6 && H >= B.Z0 && H <= B.Z1) return true;
   }
   return false;
  };
  int32 Gaps = 0, Samples = 0;
  for (int32 Side = 0; Side < 4; ++Side)
  {
   const double Len = Side < 2 ? 18.0 : 10.0;
   const TArray<FCut> Cuts = FacadeCuts(Sides[Side]);
   for (double A = .05; A < Len; A += .10)
   {
    ++Samples;
    Gaps += Covered(TEXT("facade:cornice:"), OnSide(Side, Overhang + Proud / 2, A), (RoofUnder + Eave) / 2) ? 0 : 1;
    bool bCutHere = false; for (const FCut& C : Cuts) bCutHere |= A >= C.A0 - .06 && A <= C.A1 + .06;
    if (!bCutHere) { ++Samples; Gaps += Covered(TEXT("facade:stripe:"), OnSide(Side, Proud / 2, A), 1.10) ? 0 : 1; }
   }
  }
  Check(Gaps == 0 && Samples > 800, FString::Printf(TEXT("the red cornice runs round the fascia and the teal stripe round the walls at 1.10 m (%d of %d samples bare)"), Gaps, Samples));
  bool bLamps = true;
  const struct { const TCHAR* Door; const TCHAR* Arm; const TCHAR* Shade; } Lamps[] = {{TEXT("D02"), TEXT("out:lampArm"), TEXT("out:lampShade")}, {TEXT("D03"), TEXT("out:d03LampArm"), TEXT("out:d03LampShade")}};
  for (const auto& L : Lamps)
  {
   const FDress* Arm = Find(L.Arm); const FDress* Shade = Find(L.Shade);
   const FOpening* Op = Openings().FindByPredicate([&L](const FOpening& X) { return FCString::Strcmp(X.Id, L.Door) == 0; });
   if (!Arm || !Shade || !Op) { bLamps = false; continue; }
   const FBox3 Ab = Foot(*Arm), Sb = Foot(*Shade);
   const bool bEast = FCString::Strcmp(Op->Wall, TEXT("east")) == 0;
   const double Face = bEast ? Ab.X0 - 18.0 : Ab.Y0 - 10.0, Along = bEast ? Shade->Y : Shade->X;
   bLamps &= FMath::Abs(Face) < 1e-6 && Sb.Z0 >= Op->Head && Sb.Z1 <= RoofUnder && Along >= Op->A0 - .5 && Along <= Op->A1 + .5
    && FString(Shade->Mat) == TEXT("PendantGlow") && Touch(Ab, Sb, .012);
  }
  Check(bLamps, TEXT("a glowing wall lamp hangs on the outer wall over D02 and over D03, above the door head and within 0.5 m of the opening"));
  const FDress* Planter = Find(TEXT("out:planter"));
  bool bPlanter = Planter && FMath::Abs(Planter->H - WalkTop) <= .005 && Planter->X - Planter->Sx / 2 >= 18.0 && In(Apron, Planter->X, Planter->Y);
  if (Planter)
  {
   const FBox3 Pb = Foot(*Planter);
   for (const FPlanRect& Sw : Swings()) bPlanter &= !Over(Pb, Sw);
   for (const FPlanRect& Lf : Leaves()) bPlanter &= !Over(Pb, Lf);
   bPlanter &= DressColliders().ContainsByPredicate([&Pb](const FPlanRect& R) { return R.Id == TEXT("dress:planter") && Within(Pb, R, .001); });
  }
  Check(bPlanter, TEXT("the planter stands on the planed walk outside D02, clear of its swing and its open leaf, with a walker's box"));
 }
 // MESA-DINER-V2-GROUND: the walk outside D02/D03 within 0.15 m of the floor, its steps 0.15 m or less, over the apron and D03's landing
 bool bWalk = FMath::Abs(WalkTop) <= .15 && StepRise <= .15 && StepRun >= .30 && WalkDepth > WalkSteps * StepRise;
 // the steps grow out by one run each on the open sides only (the landing's open -x side lowers X0, the walks' open +y sides raise Y1)
 for (const FOutWalk& Wk : OutWalks)
 {
  const FPlanRect W0 = Stepped(Wk, 0), WK = Stepped(Wk, WalkSteps); const double Out = WalkSteps * StepRun;
  const double Grown[4] = {W0.X0 - WK.X0, WK.X1 - W0.X1, W0.Y0 - WK.Y0, WK.Y1 - W0.Y1};
  for (int32 Side = 0; Side < 4; ++Side) bWalk &= FMath::IsNearlyEqual(Grown[Side], Wk.Open[Side] ? Out : 0.0, 1e-6);
  bWalk &= Wk.Open[3];
 }
 bWalk &= In(OutWalks[0].R, Apron.X0, Apron.Y0) && In(OutWalks[0].R, Apron.X1, Apron.Y1) && In(OutWalks[1].R, 12.775, 11.11) && In(OutWalks[0].R, 19.6, -.5);
 Check(bWalk, FString::Printf(TEXT("the planed walk outside D02 and D03 is %+.2f m from the floor over the apron and D03's landing, %d steps of %.2f m down to the land"), WalkTop, WalkSteps, StepRise));
 // the counter and the coffee within the use ray's 2.4 m from the eye in the counter aisle (the audit's spot), between two stools
 const FVector2D Spot = CounterSpot(); const FPlanRect CAisle = WalkLines()[1];
 bool bReach = In(CAisle, Spot.X, Spot.Y);
 for (const double X : StoolX) bReach &= FMath::Abs(Spot.X - X) > StoolR + Radius;
 for (const FMove& Mv : Moves()) if (FCString::Strcmp(Mv.Path, TEXT("proxies.counter")) == 0 || FCString::Strcmp(Mv.Path, TEXT("proxies.coffee")) == 0)
  bReach &= FVector(Mv.X - Spot.X, Mv.Y - Spot.Y, Mv.H - 1.60).Size() < 2.0;
 Check(bReach, FString::Printf(TEXT("from the counter aisle (plan %.2f, %.2f) the counter and the coffee are within reach of the use ray"), Spot.X, Spot.Y));
 return bAll;
}
