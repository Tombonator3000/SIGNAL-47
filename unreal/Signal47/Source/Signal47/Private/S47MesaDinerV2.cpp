// MESA-DINER-V2: Tom's Tripo diner shell on the measured plan (S47MesaDinerV2.h, Tools/mesadinerv2).
#include "S47MesaDinerV2.h"
#include "S47Legs.h"
#include "S47Obj.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Algo/Reverse.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MesaDinerV2, Log, All);

static TAutoConsoleVariable<int32> CVarDinerV2(TEXT("s47.DinerV2"), 0,
 TEXT("Mesa Diner V2 (Tom's Tripo diner, MESA-DINER-V2-20261115): 1 puts it in at the next world load when its parts are imported; 0 (default): today's diner."));

namespace S47MesaDinerV2Local
{
 using S47MesaDinerV2::FPlanRect;
 // plan.py's numbers (Tools/mesadinerv2/plan.py; `python3 plan.py` prints its side)
 constexpr double Wall = .20, Partition = .15, Clear = 2.85, KitchenY = 7.00, ToiletX = 15.55, Radius = .27;
 constexpr double MinAisle = 1.33, MinHead = 2.10, MinSideWalk = 1.35;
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
 constexpr int32 GlassPart = 7;
 // The hinged leaves' pivots (plan): D02 and D03, parts 8 and 9; every other part is pivoted at the site origin.
 const FVector2D Hinges[] = {FVector2D(18.0, 6.00), FVector2D(12.20, 10.0)};
 // Today's three fluorescent fittings (Tools/mesadiner/diner_geometry.py: steel box 0.59 x 2.75 at bx -2, by -5/0/5) again under V2's
 // ceiling: a chrome housing on the ceiling and a diffuser under it in the old kit's own materials; Three tz of each.
 const double TubeZ[] = {-5.0, 0.0, 5.0};
 const TCHAR* const TubeHousing = TEXT("/Game/MesaDiner/Materials/M_Mesa_Chrome.M_Mesa_Chrome");
 const TCHAR* const TubeDiffuser = TEXT("/Game/MesaDiner/Materials/M_Mesa_Fluorescent.M_Mesa_Fluorescent");
 // The old kit's parts this replaces (the door, fixtures, sign, parking and truck stay).
 const TCHAR* const Replaced[] = {TEXT("prop:mesaShell"), TEXT("prop:mesaGlass"), TEXT("prop:mesaInterior"), TEXT("prop:mesaBooths"), TEXT("prop:mesaCounter"), TEXT("prop:mesaKitchen")};
 // Today's walk zones round the diner (the web export, plan terms), for the plan-only route test.
 TArray<FPlanRect> OldZones()
 {
  return {{-7.0, 25.0, -14.70, -.80, TEXT("lot")}, {-.40, 18.40, -1.70, .45, TEXT("walk")}, {8.40, 9.60, -1.30, 1.30, TEXT("door")}, {.20, 17.80, .20, 6.05, TEXT("inside")}};
 }
 bool In(const FPlanRect& R, double X, double Y) { return X >= R.X0 && X <= R.X1 && Y >= R.Y0 && Y <= R.Y1; }
 FPlanRect P(double X0, double X1, double Y0, double Y1, const TCHAR* Id) { FPlanRect R; R.X0 = X0; R.X1 = X1; R.Y0 = Y0; R.Y1 = Y1; R.Id = Id; return R; }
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

bool S47MesaDinerV2::Wanted()
{
 if (FParse::Param(FCommandLine::Get(), TEXT("S47MesaDinerV2Off"))) return false;
 return FParse::Param(FCommandLine::Get(), TEXT("S47DinerV2")) || CVarDinerV2.GetValueOnGameThread() >= 1;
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
  P(17.70, 18.10, 4.80, 6.00, TEXT("D02")), Apron, P(18.00, 20.75, -.80, 11.60, TEXT("eastWalk")), P(11.70, 20.75, 10.00, 11.60, TEXT("rearLanding")),
  P(12.20, 13.35, 9.70, 10.10, TEXT("D03"))};
}

const TArray<S47MesaDinerV2::FMove>& S47MesaDinerV2::Moves()
{
 static const TArray<FMove> M = {
  {TEXT("proxies.menu"), 11.40, 6.97, 2.69, TEXT("menu board on the kitchen wall's hall face")},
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

FVector S47MesaDinerV2::ThreeLocal(double X, double Y, double H) { return FVector(2.0 - Y, H, 9.0 - X); }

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
 if (!Wanted()) return Out;
 for (const TCHAR* Path : PartPaths())
 {
  const FString Key(Path);
  UStaticMesh* Mesh = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Key)) ? LoadObject<UStaticMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
  if (!S47MesaDinerV2Local::Whole(Mesh))
  {
   if (Mesh || !Out.IsEmpty()) UE_LOG(LogS47MesaDinerV2, Warning, TEXT("S47: Mesa Diner V2: %s missing or incomplete; today's diner stays"), Path);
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
   for (const FS47Rect& Zr : WalkZones) bZone |= Zr.bEnabled && X >= Zr.MinX && X <= Zr.MaxX && Z >= Zr.MinZ && Z <= Zr.MaxZ;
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
 static const TArray<FVector2D> R = {{1.6, 5.7}, {1.8, 6.5}, {1.8, 7.6}, {12.775, 7.6}, {12.775, 10.8}, {19.6, 10.8}, {19.6, -1.5}};
 return R;
}

bool S47MesaDinerV2::Apply(AS47Web* W, const FVector& O, const TArray<UStaticMesh*>& Meshes)
{
 using namespace S47MesaDinerV2Local;
 if (!W || Meshes.Num() != UE_ARRAY_COUNT(Names)) return false;
 const FS47Obj Root = W->Obj(TEXT("world.diner.group"));
 const FS47Obj OldShell = Root ? Root.Find(TEXT("prop:mesaShell")) : FS47Obj();
 const FS47WebNode* ShellNode = OldShell ? W->Node(OldShell.I) : nullptr;
 UStaticMeshComponent* Frame = ShellNode ? Cast<UStaticMeshComponent>(ShellNode->Comp.Get()) : nullptr;
 if (!Frame) return false;
 for (const FMove& Mv : Moves()) if (!W->Obj(FString(TEXT("world.diner.")) + Mv.Path)) return false;
 // Everything above is read-only.
 const FTransform At = Frame->GetComponentTransform();
 for (int32 I = 0; I < Meshes.Num(); ++I)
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
  if (I == GlassPart) C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  else
  {
   // floor and sight as the old kit's new pieces: the visibility channel; never the use ray (every proxy keeps its own)
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
  }
  C->RegisterComponent();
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
 for (const TCHAR* Name : Replaced) if (FS47Obj Old = Root.Find(Name))
 {
  Old.SetVisible(false);
  if (const FS47WebNode* N = W->Node(Old.I)) if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 }
 // walk boxes: today's unnamed boxes inside the footprint give way to the plan's; zones for the kitchen, D02, the apron and the walks
 int32 Off = 0, On = 0;
 const TArray<FS47Rect> NewBoxes = Join(Join(World(Walls(), O), World(Furniture(), O)), World(Leaves(), O));
 for (const TCHAR* Walk : {TEXT("road"), TEXT("diner")})
 {
  for (FS47Rect& R : W->CollidersMutable(Walk))
   if (R.bEnabled && R.Id.IsEmpty() && R.MinX >= O.X - 8.05 && R.MaxX <= O.X + 2.05 && R.MinZ >= O.Z - 9.05 && R.MaxZ <= O.Z + 9.05) { R.bEnabled = false; ++Off; }
  W->CollidersMutable(Walk).Append(NewBoxes); On += NewBoxes.Num();
  W->ZonesMutable(Walk).Append(World(Zones(), O));
 }
 for (const FMove& Mv : Moves())
 {
  FS47Obj Ob = W->Obj(FString(TEXT("world.diner.")) + Mv.Path);
  Ob.SetPosition(ThreeLocal(Mv.X, Mv.Y, Mv.H));
 }
 UE_LOG(LogS47MesaDinerV2, Display, TEXT("S47: Mesa Diner V2 in: %d parts on the old kit's root, %d old walk boxes off, %d new, %d zones, %d anchors moved, %d tube fittings under the ceiling"),
  Meshes.Num(), Off, On, Zones().Num() * 2, Moves().Num(), Tubes);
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
 // the land under the apron, the east walk and the landing against the floor (the walker stands on the land outside)
 const FVector RO = S47Legs::ORIGINS(TEXT("road"));
 double Worst = 0; FVector2D WorstAt(0, 0);
 for (const FVector2D Q : {FVector2D(18.3, 4.2), FVector2D(20.5, 4.2), FVector2D(18.3, 6.8), FVector2D(20.5, 6.8), FVector2D(19.6, -.5), FVector2D(19.6, 11.0), FVector2D(12.775, 10.8)})
 {
  const FVector L = ThreeLocal(Q.X, Q.Y, 0);
  const double Land = S47RoadTerrain::SurfaceY(O.X + L.X - RO.X, O.Z + L.Z - RO.Z) + RO.Y;
  if (FMath::Abs(Land - O.Y) > FMath::Abs(Worst)) { Worst = Land - O.Y; WorstAt = Q; }
 }
 Check(FMath::Abs(Worst) <= .15, FString::Printf(TEXT("the land outside D02 and D03 is within 0.15 m of the floor (worst %+.2f m at plan %.2f, %.2f)"), Worst, WorstAt.X, WorstAt.Y));
 return bAll;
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
 const TArray<FS47Rect> Cs = Join(Join(World(Walls(), O), World(Furniture(), O)), World(Leaves(), O));
 const TArray<FS47Rect> Zs = Join(World(Zones(), O), World(OldZones(), O));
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
 // the fallback: with any part missing nothing is applied (today's diner); a wrong path gives no mesh
 Check(!Apply(nullptr, O, {}) && !Apply(nullptr, O, TArray<UStaticMesh*>{nullptr}) && PartPaths().Num() == 10 && FString(PartPaths()[0]).StartsWith(TEXT("/Game/Licensed/Tripo20261115/Diner/SM_MesaV2_Shell")),
  TEXT("without every part (or without the old kit's root) nothing is applied: today's diner stays"));
 // MESA-DINER-V2-20261115: off unless asked for, even with every part imported
 Check(Wanted() || LoadAll().IsEmpty(), FString::Printf(TEXT("V2 is off without -S47DinerV2 / s47.DinerV2 1 (now %s): today's diner"), Wanted() ? TEXT("asked for") : TEXT("off")));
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
 return bAll;
}
