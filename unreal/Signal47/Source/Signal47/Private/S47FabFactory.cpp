#include "S47FabFactory.h"
#include "S47CountyMap.h"
#include "S47OneStation.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47Drive.h"
#include "S47RoadTerrain.h"
#include "S47World.h"
#include "CollisionQueryParams.h"
#include "Components/DecalComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/PackageName.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47FabFactory, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47FabFactoryLocal
{
 TAutoConsoleVariable<int32> CvFactory(TEXT("s47.fab.Factory"), 1,
  TEXT("FAB-FACTORY-20261120: props from the free FAB pack OvergrownFactoryENV (SARO's diesel generator, cable drums at the array, drums and a pallet jack in the garage, a wheelbarrow, a crate and drums at the Alderete farm). 0: the old look and props exactly. Without the pack: the old ones, one log line."));
 const TCHAR* const Root = TEXT("/Game/OvergrownFactoryENV/Meshes/Props/");
 // Grounds.ts things(): GROUND, the generator's pocket behind the control room and its housing; the dumpster by the road.
 constexpr double Ground = -.6, GenX = 4.3, GenZ0 = 8.4, GenScale = .73;
 // The export's own batches of the old generator (measured on geo_003.glb of the import, 20 November): the beige housing (12 triangles,
 // x 3.75..4.85, z 7.1..9.7), the dark batch (236: seven louvres, the exhaust, the control box, the dumpster's lid and four feet) and
 // the STANDBY GENERATOR card (2).
 struct FOld { int32 Node, Geo; const TCHAR* What; };
 const FOld OldGenerator[] = { { 648, 445, TEXT("housing") }, { 649, 446, TEXT("louvres, exhaust, control box, dumpster lid and feet") }, { 650, 447, TEXT("STANDBY GENERATOR card") } };
 // The array: which drive cabinets get a drum beside them, which drum, and which side (seen from the cabinet toward its dish).
 struct FDrum { const TCHAR* Dish; const TCHAR* Mesh; double Side, Turn; };
 const FDrum Drums[] = { { TEXT("S-01"), TEXT("SM_WoodenCableDrum_01"), 1, 0 }, { TEXT("S-02"), TEXT("SM_WoodenCableDrum_02"), -1, 20 },
  { TEXT("S-04"), TEXT("SM_WoodenCableDrum_01"), -1, -15 }, { TEXT("S-05"), TEXT("SM_WoodenCableDrum_02"), 1, 0 } };
 // The east wing garage (S47EastWing: x 31.6..38.35, z -5.25..5.25, floor 0; roll-up door x 33.2..37.6 in the south wall; partition
 // doorways at z -3..-2 and 2.9..3.9). The west wall is the working side (S47EastWingProps: mechanic bench, compressor, floor jack) and
 // the east wall has its service door, parts cart and tyres: two drums in the south-east corner beside the roll-up door, and on the
 // north wall, between the jerry cans and the chemical cabinet and north of the Jeep's bay, the pallet jack and a third drum.
 struct FGaragePiece { const TCHAR* Mesh; double X, Z, Yaw, HalfX, HalfZ; };
 const FGaragePiece Garage[] = {
  { TEXT("SM_Barrel_02"), 38.0, 4.86, 70, .34, .34 },
  { TEXT("SM_Barrel_02"), 37.98, 4.16, 200, .34, .34 },
  { TEXT("SM_Barrel_02"), 36.72, -4.88, 15, .34, .34 },
  { TEXT("SM_Wearhouse_Transpallet_01"), 34.5, -4.9, 90, .92, .3 } };

 struct FPiece { int32 Node = INDEX_NONE; TWeakObjectPtr<UStaticMeshComponent> C; bool bSolid = false; };
 struct FHidden { int32 Node = INDEX_NONE; ECollisionEnabled::Type Was = ECollisionEnabled::NoCollision; };
 struct FState
 {
  TWeakObjectPtr<AS47Web> Web;
  TArray<FPiece> Pieces;
  TArray<FHidden> Hidden;
  int32 Applied = -1; // -1 not yet, 0 the old, 1 the FAB props
  bool bGenerator = false;
  int32 Drums = 0, GaragePieces = 0;
  int32 CableRuns = 0, Panels = 0; // FAB-FACTORY2-20261120
  // GENERATOR-20261120: the set and its disconnect as placed, for the generator's smoke and pilot lamps (S47GeneratorShow.cpp)
  TWeakObjectPtr<UStaticMeshComponent> GenSet, GenDisconnect;
 };
 TMap<TWeakObjectPtr<US47Main>, FState> States;
 bool bSaidMissing = false;

 // FAB-FACTORY2-20261120: the middle of the foot of the mesh's bounds as it stands turned by Rot and scaled (a tyre laid flat), from
 // its origin, in Unreal's axes.
 FVector TurnedFoot(const UStaticMesh* Mesh, const FRotator& Rot, double Scale)
 {
  const FBox B = Mesh->GetBoundingBox();
  FBox T(ForceInit);
  for (int32 I = 0; I < 8; ++I)
   T += Rot.RotateVector(FVector(I & 1 ? B.Max.X : B.Min.X, I & 2 ? B.Max.Y : B.Min.Y, I & 4 ? B.Max.Z : B.Min.Z) * Scale);
  return FVector(T.GetCenter().X, T.GetCenter().Y, T.Min.Z);
 }
 // The walker's height of the ground at (X, Z) when the area knows it and it is within .6 m of Near; else Near.
 double GroundNear(US47Main* M, double X, double Z, double Near)
 {
  double F = std::numeric_limits<double>::quiet_NaN();
  if (M && M->Player)
  {
   if (M->Player->LandFloor) F = M->Player->LandFloor(X, Z);
   if (!FMath::IsFinite(F) && M->Player->Floor) F = M->Player->Floor(X, Z);
  }
  return FMath::IsFinite(F) && FMath::Abs(F - Near) < .6 ? F : Near;
 }
 void SetSolid(UPrimitiveComponent* C, bool bOn)
 {
  if (!C) return;
  C->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
 }
 // A pack mesh stood with the middle of its foot at Foot (three.js metres), turned Yaw degrees about the vertical, adopted under Parent.
 UStaticMeshComponent* PlaceTurned(AS47Web* W, TArray<FPiece>& Pieces, int32 Parent, const FString& Name, const TCHAR* MeshName, const FVector& Foot, const FRotator& Rot, double Scale)
 {
  const FS47WebNode* P = W->Node(Parent);
  UStaticMesh* Mesh = S47FabFactory::Mesh(MeshName);
  if (!P || !P->Comp.IsValid() || !Mesh) return nullptr;
  auto* C = NewObject<UStaticMeshComponent>(W, *Name);
  C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(P->Comp.Get()); C->SetStaticMesh(Mesh);
  C->SetWorldScale3D(FVector(Scale)); C->SetWorldRotation(Rot);
  C->SetWorldLocation(S47Three::ToUE(Foot) - TurnedFoot(Mesh, Rot, Scale));
  C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  S47FabFactory::MossOff(C);
  C->RegisterComponent();
  FPiece Piece; Piece.C = C; Piece.bSolid = true; Piece.Node = W->AdoptNode(C, Parent, Name);
  Pieces.Add(Piece);
  return C;
 }
 UStaticMeshComponent* Place(AS47Web* W, FState& S, int32 Parent, const FString& Name, const TCHAR* MeshName, const FVector& Foot, double Yaw, double Scale)
 {
  return PlaceTurned(W, S.Pieces, Parent, Name, MeshName, Foot, FRotator(0, Yaw, 0), Scale);
 }
 // A plain box in the web's lit material (the pad, the control box's post, the dumpster's lid and feet drawn again), Size in metres.
 UStaticMeshComponent* BlockIn(AS47Web* W, TArray<FPiece>& Pieces, int32 Parent, const FString& Name, const FVector& At, const FVector& Size, uint32 Colour, double Rough, const FQuat& Turn = FQuat::Identity)
 {
  const FS47WebNode* P = W->Node(Parent);
  auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
  auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if (!P || !P->Comp.IsValid() || !Cube || !Base) return nullptr;
  auto* Mat = UMaterialInstanceDynamic::Create(Base, W);
  Mat->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Colour)); Mat->SetScalarParameterValue(TEXT("Roughness"), Rough); Mat->SetScalarParameterValue(TEXT("NativeLighting"), 1);
  auto* C = NewObject<UStaticMeshComponent>(W, *Name);
  C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(P->Comp.Get()); C->SetStaticMesh(Cube); C->SetMaterial(0, Mat);
  C->SetWorldRotation(Turn); C->SetWorldLocation(S47Three::ToUE(At)); C->SetWorldScale3D(S47Three::DirToUE(Size));
  C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->RegisterComponent();
  FPiece Piece; Piece.C = C; Piece.bSolid = true; Piece.Node = W->AdoptNode(C, Parent, Name);
  Pieces.Add(Piece);
  return C;
 }
 UStaticMeshComponent* Block(AS47Web* W, FState& S, int32 Parent, const FString& Name, const FVector& At, const FVector& Size, uint32 Colour, double Rough, const FQuat& Turn = FQuat::Identity)
 {
  return BlockIn(W, S.Pieces, Parent, Name, At, Size, Colour, Rough, Turn);
 }
 // A walk box for one on foot and the truck, off until the FAB props stand (switched, never taken out: others hold slots by index).
 void Walk(AS47Web* W, const FString& Id, double X0, double X1, double Z0, double Z1)
 {
  FS47Rect R; R.MinX = X0; R.MaxX = X1; R.MinZ = Z0; R.MaxZ = Z1; R.Id = Id; R.bEnabled = false;
  W->CollidersMutable(TEXT("saro")).Add(R);
 }

 void BuildGenerator(AS47Web* W, FState& S, int32 Saro)
 {
  for (const FOld& O : OldGenerator)
  {
   const FS47WebNode* N = W->Node(O.Node);
   if (!N || N->Geo != O.Geo || !N->Comp.IsValid())
   {
    UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: node %d is not g%d (%s) in this export; the old generator stays"), O.Node, O.Geo, O.What);
    return;
   }
  }
  for (const FOld& O : OldGenerator) { FHidden H; H.Node = O.Node; if (const auto* C = Cast<UPrimitiveComponent>(W->Node(O.Node)->Comp.Get())) H.Was = C->GetCollisionEnabled(); S.Hidden.Add(H); }
  // SARO-TOILET-V2-20261126: the set's north end stood into the restroom addition's south-east corner (S47SaroToilet, walls to z 7.00
  // and x 4.45; grime to z 7.012); with s47.look.ToiletV2 1 the pad (north edge z 7.08), the set (7.30) and its walk box (7.25)
  // stand 60 cm further south, completely clear of it. 0 = where they were.
  const IConsoleVariable* GenToiletV2 = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.ToiletV2"));
  const double GenZ = (GenToiletV2 && GenToiletV2->GetInt() != 0) ? GenZ0 + .60 : GenZ0;
  // The pad: wider and longer than the old (1.5 x 3.0) and a centimetre higher, so the old one is under it all round.
  Block(W, S, Saro, TEXT("FabGeneratorPad"), FVector(GenX, Ground + .065, GenZ), FVector(1.54, .13, 3.84), 0x8c877c, .92);
  const double PadTop = Ground + .13;
  // 1.27 x 4.65 x 1.85 m as modelled (a big open-skid set); at .73 it is a 0.93 x 3.4 x 1.35 m standby set, as high as the housing
  // was and on the same axis, with the Freeform control box (S47FreeformWorld GeneratorAt, x 4.9) on its east side.
  S.GenSet = Place(W, S, Saro, TEXT("FabDieselGenerator"), TEXT("SM_DieselGenerator_01"), FVector(GenX, PadTop, GenZ), 0, GenScale);
  // The control box was on the housing's face; the set is narrower, so it stands on a post of its own.
  Block(W, S, Saro, TEXT("FabGeneratorControlPost"), FVector(4.95, (PadTop + .35) * .5, 7.6), FVector(.06, .35 - PadTop, .06), 0x2a2c2e, .6);
  // The dumpster's lid and feet were in the dark batch: drawn again where they were (Grounds.ts: lid 1.95 x .06 x 1.3 at x .4, y
  // G + 1.24, z 19.25, turned -.08 about x; feet at x .4 -+ .8, z 19.2 -+ .45).
  {
   const double T = -.08;
   // three.js rotation about x, in Unreal's axes (x, three z, three y)
   const FMatrix R(FVector(1, 0, 0), FVector(0, FMath::Cos(T), -FMath::Sin(T)), FVector(0, FMath::Sin(T), FMath::Cos(T)), FVector::ZeroVector);
   Block(W, S, Saro, TEXT("FabDumpsterLid"), FVector(.4, Ground + 1.24, 19.25), FVector(1.95, .06, 1.3), 0x2a2c2e, .6, R.ToQuat());
   int32 K = 0;
   for (const double Ox : { -.8, .8 }) for (const double Oz : { -.45, .45 })
    Block(W, S, Saro, FString::Printf(TEXT("FabDumpsterFoot%d"), K++), FVector(.4 + Ox, Ground + .05, 19.2 + Oz), FVector(.1, .1, .1), 0x2a2c2e, .6);
  }
  // The set is longer than the housing's old walk box (z 7.05..9.75): its ends hold too.
  Walk(W, TEXT("fab:generator"), GenX - .48, GenX + .48, GenZ - 1.75, GenZ + 1.75);
  S.bGenerator = true;
 }

 void BuildDrums(US47Main* M, AS47Web* W, FState& S, int32 Saro)
 {
  for (const FDrum& D : Drums)
  {
   const FS47WebItem* Cab = W->Item(FString(TEXT("field:")) + D.Dish);
   int32 Dish = INDEX_NONE;
   for (int32 I = 0; I < W->DishCount(); ++I) if (W->DishId(I) == D.Dish) Dish = I;
   if (!Cab || Dish == INDEX_NONE) { UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: no cabinet or dish %s; no drum there"), D.Dish); continue; }
   const FVector C = (Cab->Min + Cab->Max) * .5;
   const FVector2D ToDish = FVector2D(W->DishX(Dish) - C.X, W->DishZ(Dish) - C.Z).GetSafeNormal();
   const FVector2D Side(-ToDish.Y, ToDish.X);
   // Beside the cabinet, clear of its door (away from the dish), its conduit and the trench (toward the dish, .18 to one side).
   const FVector2D At = FVector2D(C.X, C.Z) + Side * (1.7 * D.Side) + ToDish * .3;
   double Y = Cab->Min.Y;
   if (M && M->Player)
   {
    double F = M->Player->LandFloor ? M->Player->LandFloor(At.X, At.Y) : std::numeric_limits<double>::quiet_NaN();
    if (!FMath::IsFinite(F) && M->Player->Floor) F = M->Player->Floor(At.X, At.Y);
    if (FMath::IsFinite(F) && FMath::Abs(F - Y) < .6) Y = F;
   }
   // The drum's axle (the mesh's y) along the line to the dish: in Unreal's axes yaw turns +y to (-sin, cos).
   const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(-ToDish.X, ToDish.Y)) + D.Turn;
   if (Place(W, S, Saro, FString::Printf(TEXT("FabCableDrum_%s"), D.Dish), D.Mesh, FVector(At.X, Y, At.Y), Yaw, 1))
   {
    Walk(W, FString::Printf(TEXT("fab:drum:%s"), D.Dish), At.X - .9, At.X + .9, At.Y - .9, At.Y + .9);
    ++S.Drums;
   }
  }
 }

 void BuildGarage(AS47Web* W, FState& S, int32 Saro)
 {
  int32 K = 0;
  for (const FGaragePiece& G : Garage)
  {
   if (Place(W, S, Saro, FString::Printf(TEXT("FabGarage%d_%s"), K, G.Mesh), G.Mesh, FVector(G.X, 0, G.Z), G.Yaw, 1))
   {
    Walk(W, FString::Printf(TEXT("fab:garage:%d"), K), G.X - G.HalfX, G.X + G.HalfX, G.Z - G.HalfZ, G.Z + G.HalfZ);
    ++S.GaragePieces;
   }
   ++K;
  }
 }


 // ---------- FAB-FACTORY2-20261120: cables, junction boxes on posts, wall panels ----------
 // Which way each wall-hung mesh's front looks, as the yaw that turns it to Unreal's +x (read off sheet D, 20 November).
 constexpr double BoxFrontToX = 0, PanelFrontToX = 90;
 // Yaw (degrees) that turns a mesh whose front is FrontToX so that it faces the three.js direction (Dx, Dz).
 double Facing(double Dx, double Dz, double FrontToX) { return FMath::RadiansToDegrees(FMath::Atan2(Dz, Dx)) + FrontToX; }
 // The cable mesh: the first of the pack's straight cables that is there, with the axis it runs along and its thickness (cm).
 struct FCableMesh { UStaticMesh* Mesh = nullptr; ESplineMeshAxis::Type Axis = ESplineMeshAxis::X; double Thick = 1; FVector2D Off = FVector2D::ZeroVector; };
 const FCableMesh& CableMesh()
 {
  static FCableMesh Got; static bool bTried = false;
  if (bTried) return Got;
  bTried = true;
  for (const TCHAR* Name : { TEXT("SM_Cable_Black_M"), TEXT("SM_ElectricWire_01") })
  {
   UStaticMesh* Mesh = S47FabFactory::Mesh(Name);
   if (!Mesh) continue;
   const FBox B = Mesh->GetBoundingBox(); const FVector Sz = B.GetSize(), Mid = B.GetCenter();
   const int32 Long = Sz.X >= Sz.Y && Sz.X >= Sz.Z ? 0 : Sz.Y >= Sz.Z ? 1 : 2;
   const int32 A = (Long + 1) % 3, Bx = (Long + 2) % 3;
   // a cable is long and thin: six times longer than thick (BP_Cable_01's own 6 x 50 cm span), or it is a coil or a heap
   if (Sz[Long] < 6 * FMath::Max(Sz[A], Sz[Bx])) { UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: %s is %.0f x %.0f x %.0f cm, not a straight cable"), Name, Sz.X, Sz.Y, Sz.Z); continue; }
   Got.Mesh = Mesh; Got.Axis = Long == 0 ? ESplineMeshAxis::X : Long == 1 ? ESplineMeshAxis::Y : ESplineMeshAxis::Z;
   Got.Thick = FMath::Max(.1, FMath::Max(Sz[A], Sz[Bx]));
   Got.Off = FVector2D(Mid[A], Mid[Bx]);
   UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: cables drawn with %s (%.1f cm thick, %.0f cm long, axis %d)"), Name, Got.Thick, Sz[Long], Long);
   break;
  }
  return Got;
 }
 // A cable through Pts (three.js metres) as spline-mesh spans, Dia metres thick, smooth through the points; nothing holds anyone.
 int32 Cable(AS47Web* W, TArray<FPiece>& Pieces, int32 Parent, const FString& Name, const TArray<FVector>& Pts, double Dia)
 {
  const FS47WebNode* P = W->Node(Parent);
  const FCableMesh& CM = CableMesh();
  if (!P || !P->Comp.IsValid() || !CM.Mesh || Pts.Num() < 2) return 0;
  const double Sc = Dia * 100 / CM.Thick;
  int32 N = 0;
  for (int32 I = 0; I + 1 < Pts.Num(); ++I)
  {
   const FVector A = S47Three::ToUE(Pts[I]), B = S47Three::ToUE(Pts[I + 1]);
   const FVector Before = S47Three::ToUE(Pts[FMath::Max(I - 1, 0)]), After = S47Three::ToUE(Pts[FMath::Min(I + 2, Pts.Num() - 1)]);
   const FVector TA = I == 0 ? B - A : (B - Before) * .5, TB = I + 2 >= Pts.Num() ? B - A : (After - A) * .5;
   auto* C = NewObject<USplineMeshComponent>(W, *FString::Printf(TEXT("%s_%d"), *Name, I));
   C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(P->Comp.Get()); C->SetStaticMesh(CM.Mesh);
   C->SetForwardAxis(CM.Axis, false);
   C->SetWorldScale3D(FVector::OneVector); C->SetWorldRotation(FRotator::ZeroRotator); C->SetWorldLocation(A);
   C->SetStartScale(FVector2D(Sc, Sc), false); C->SetEndScale(FVector2D(Sc, Sc), false);
   C->SetStartOffset(-CM.Off * Sc, false); C->SetEndOffset(-CM.Off * Sc, false);
   C->SetStartAndEnd(FVector::ZeroVector, TA, B - A, TB, false);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCastShadow(true);
   S47FabFactory::MossOff(C);
   C->RegisterComponent();
   C->UpdateMesh();
   FPiece Piece; Piece.C = C; Piece.bSolid = false; Piece.Node = W->AdoptNode(C, Parent, FString::Printf(TEXT("%s_%d"), *Name, I));
   Pieces.Add(Piece);
   ++N;
  }
  return N;
 }
 bool Inside(const FS47Rect& R, double X, double Z, double Pad) { return X + Pad > R.MinX && X - Pad < R.MaxX && Z + Pad > R.MinZ && Z - Pad < R.MaxZ; }

 // The array: from the drive cabinet a cable on the ground beside the spur, out to a junction box on a post where it comes up out of
 // the trench. The cabinet stands on its apron 2.6 m to one side of the spur's middle with its door toward the spur (arrayLayout.ts),
 // so its outer side is off the gravel: the cable runs along that line, never across the spur, the door or the conduit to the dish.
 const TCHAR* const CableDishes[] = { TEXT("S-01"), TEXT("S-02"), TEXT("S-03"), TEXT("S-04"), TEXT("S-05") };
 struct FRunPlan { bool bOk = false; FVector2D Cab, Along, Out, Post; double HalfOut = 0, HalfAlong = 0, Reach = 0; FString Why; };
 // Where a dish's run goes: Cab (the cabinet's middle), Along (from the cabinet away from the dish, the spur's way), Out (toward the
 // cabinet's outer side), Post (the post's foot). The post stands as far out as 4 m and no nearer than 1.6 m, off every walk zone
 // of the station but the cabinet's own apron (no track, spur or row: then it is outside the gravel).
 FRunPlan PlanRun(AS47Web* W, const TCHAR* Id)
 {
  FRunPlan R;
  const FS47WebItem* Cab = W->Item(FString(TEXT("field:")) + Id);
  int32 Dish = INDEX_NONE;
  for (int32 I = 0; I < W->DishCount(); ++I) if (W->DishId(I) == Id) Dish = I;
  if (!Cab || Dish == INDEX_NONE) { R.Why = TEXT("no cabinet or dish"); return R; }
  const FVector Mid = (Cab->Min + Cab->Max) * .5, Ext = (Cab->Max - Cab->Min) * .5;
  R.Cab = FVector2D(Mid.X, Mid.Z);
  const FVector2D D = R.Cab - FVector2D(W->DishX(Dish), W->DishZ(Dish));
  const bool bX = FMath::Abs(D.X) >= FMath::Abs(D.Y);
  R.Along = bX ? FVector2D(FMath::Sign(D.X), 0) : FVector2D(0, FMath::Sign(D.Y));
  R.Out = bX ? FVector2D(0, FMath::Sign(D.Y)) : FVector2D(FMath::Sign(D.X), 0);
  if (R.Out.IsNearlyZero()) R.Out = FVector2D(-R.Along.Y, R.Along.X);
  R.HalfOut = FMath::Clamp(bX ? Ext.Z : Ext.X, .15, .6); R.HalfAlong = FMath::Clamp(bX ? Ext.X : Ext.Z, .1, .6);
  const TArray<FS47Rect>& Zones = W->ZonesMutable(TEXT("saro"));
  const FVector2D Line = R.Cab + R.Out * (R.HalfOut + .12);
  for (double T = 4.0; T >= 1.6 && !R.bOk; T -= .2)
  {
   const FVector2D P = Line + R.Along * T;
   bool bFree = true;
   for (const FS47Rect& Z : Zones) if (Z.bEnabled && !Inside(Z, R.Cab.X, R.Cab.Y, 0) && Inside(Z, P.X, P.Y, .3)) { bFree = false; break; }
   if (bFree) { R.bOk = true; R.Reach = T; R.Post = P; }
  }
  if (!R.bOk) R.Why = TEXT("no ground off the tracks within 4 m of the cabinet");
  return R;
 }
 void BuildArrayCables(US47Main* M, AS47Web* W, FState& S, int32 Saro)
 {
  for (const TCHAR* Id : CableDishes)
  {
   const FRunPlan R = PlanRun(W, Id);
   if (!R.bOk) { UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: no cable run at %s (%s)"), Id, *R.Why); continue; }
   const FS47WebItem* Cab = W->Item(FString(TEXT("field:")) + Id);
   const double Base = Cab->Min.Y;
   const auto G = [&](const FVector2D& P) { return GroundNear(M, P.X, P.Y, Base); };
   const double Rad = .018;
   const FVector2D Line = R.Cab + R.Out * (R.HalfOut + .12);
   const uint32 Seed = FCrc::StrCrc32(Id);
   TArray<FVector> Pts;
   // out of the cabinet's side, low down (its gland), and onto the ground
   const FVector2D Gland = R.Cab + R.Out * (R.HalfOut + .01);
   Pts.Add(FVector(Gland.X, Base + .22, Gland.Y));
   const FVector2D Down = Line + R.Along * .05;
   Pts.Add(FVector(Down.X, G(Down) + Rad + .04, Down.Y));
   // along the ground, a little slack from side to side
   const int32 Steps = FMath::Max(2, FMath::CeilToInt((R.Reach - .4) / .7));
   for (int32 K = 1; K <= Steps; ++K)
   {
    const double T = .05 + (R.Reach - .45) * K / Steps;
    const double Slack = (K < Steps) ? FMath::Sin(K * 1.7 + (Seed % 97) * .1) * .05 : 0;
    const FVector2D P = Line + R.Along * T + R.Out * Slack;
    Pts.Add(FVector(P.X, G(P) + Rad, P.Y));
   }
   // up the post's cabinet side into the bottom of the box
   const FVector2D Foot = R.Post - R.Along * .07;
   const double PostG = G(R.Post);
   Pts.Add(FVector(Foot.X, PostG + .12, Foot.Y));
   const double BoxFoot = PostG + .86;
   Pts.Add(FVector(Foot.X, BoxFoot - .1, Foot.Y));
   const FVector2D Into = R.Post - R.Out * .09 - R.Along * .03;
   Pts.Add(FVector(Into.X, BoxFoot + .02, Into.Y));
   const FString Name = FString::Printf(TEXT("FabArrayCable_%s"), Id);
   if (Cable(W, S.Pieces, Saro, Name, Pts, Rad * 2) == 0) continue;
   // the post (galvanised pipe) and the box on its spur side, its door to the gravel
   Block(W, S, Saro, Name + TEXT("_Post"), FVector(R.Post.X, PostG + .7 - .15, R.Post.Y), FVector(.07, 1.4 + .3, .07), 0x8e9294, .55);
   const FVector2D BoxAt = R.Post - R.Out * (.035 + .05);
   Place(W, S, Saro, Name + TEXT("_Box"), TEXT("SM_ElectricBox_02"), FVector(BoxAt.X, BoxFoot, BoxAt.Y), Facing(-R.Out.X, -R.Out.Y, BoxFrontToX), 1);
   Walk(W, FString::Printf(TEXT("fab:cablepost:%s"), Id), R.Post.X - .2, R.Post.X + .2, R.Post.Y - .2, R.Post.Y + .2);
   ++S.CableRuns;
   UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: cable run at %s from the cabinet (%.2f, %.2f) %.1f m out to its post (%.2f, %.2f)"), Id, R.Cab.X, R.Cab.Y, R.Reach, R.Post.X, R.Post.Y);
  }
 }

 // Panels on SARO's walls: the generator's disconnect on the annex's east wall in the pocket, facing the set across the lane
 // (the lane's walk zone gPocket begins at the wall + the walker's 0.27 m), fed by a cable over the ground from the set; and the
 // garage's distribution panel on its east wall between the tyre stack (z -.44) and the service door (z 1.2..2.3), with its conduit
 // up to the ceiling. (Not the transfer switch: that is bought, FS47Openings "transfer", and lives in the service bay unseen.)
 void BuildPanels(US47Main* M, AS47Web* W, FState& S, int32 Saro)
 {
  (void)M;
  // The annex's east wall: a ray west across the lane at the panel's height (20 November: the walk zone's edge put the panel inside
  // the wall); without a hit, the zone's edge less the walker.
  double WallX = 2.38;
  for (const FS47Rect& Z : W->ZonesMutable(TEXT("saro"))) if (Z.Id.Contains(TEXT("gPocket"))) WallX = Z.MinX - .27;
  // SARO-TOILET-V2: the restroom addition (S47SaroToilet, x 2.30..4.45 z 4.80..7.00) now fills the pocket at z 6.3, which put the
  // disconnect inside the restroom on its west wall; with s47.look.ToiletV2 1 it goes south of the addition, on the annex's own outer
  // wall (x 2.30, z 7.0..10.8), still facing the set. 0 = where it was.
  const IConsoleVariable* ToiletV2 = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.ToiletV2"));
  const bool bSouth = ToiletV2 && ToiletV2->GetInt() != 0;
  const double PanelZ = bSouth ? 7.45 : 6.3;
  if (UWorld* World = W->GetWorld())
  {
   FCollisionQueryParams Q(TEXT("S47FabWall"), true);
   for (const FPiece& P : S.Pieces) if (P.C.IsValid()) Q.AddIgnoredComponent(P.C.Get());
   FHitResult Hit;
   if (World->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(3.4, Ground + 1.4, PanelZ)), S47Three::ToUE(FVector(1.2, Ground + 1.4, PanelZ)), ECC_Visibility, Q))
   {
    UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: the annex wall in the pocket at x %.2f by ray (the walk zone says %.2f)"), Hit.ImpactPoint.X / 100, WallX);
    WallX = Hit.ImpactPoint.X / 100;
   }
  }
  if (WallX < 1.8 || WallX > 3.3) { UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: the pocket's wall is at %.2f, not where the annex is; no disconnect there"), WallX); }
  else if (S.bGenerator)
  {
   const double Pz = PanelZ, PanelFoot = Ground + 1.0;
   if (UStaticMeshComponent* Dc = Place(W, S, Saro, TEXT("FabGeneratorDisconnect"), TEXT("SM_ElectricalPanel_01"), FVector(WallX + .1, PanelFoot, Pz), Facing(1, 0, PanelFrontToX), 1))
   {
    S.GenDisconnect = Dc;
    // out of the set's side low down, over its pad (top .13, its west edge at x GenX - .77) and down off it, across the lane
    const double Pad = Ground + .13, PadEdge = GenX - .77;
    TArray<FVector> Pts = { FVector(GenX - .42, Pad + .25, 7.05), FVector(GenX - .55, Pad + .02, 6.95), FVector(PadEdge + .03, Pad + .02, 6.85),
     FVector(PadEdge - .12, Ground + .02, 6.78), FVector((PadEdge - .12 + WallX + .16) * .5, Ground + .02, 6.55),
     FVector(WallX + .16, Ground + .02, Pz + .05), FVector(WallX + .05, Ground + .14, Pz), FVector(WallX + .05, PanelFoot + .02, Pz) };
    if (bSouth)   // (south of the addition: along the pad's west edge, never under the restroom)
     Pts = { FVector(GenX - .42, Pad + .25, 7.65), FVector(GenX - .55, Pad + .02, 7.55), FVector(PadEdge + .03, Pad + .02, 7.50),
      FVector(PadEdge - .12, Ground + .02, 7.50), FVector((PadEdge - .12 + WallX + .16) * .5, Ground + .02, Pz + .08),
      FVector(WallX + .16, Ground + .02, Pz + .05), FVector(WallX + .05, Ground + .14, Pz), FVector(WallX + .05, PanelFoot + .02, Pz) };
    Cable(W, S.Pieces, Saro, TEXT("FabGeneratorFeed"), Pts, .03);
    Walk(W, TEXT("fab:panel:generator"), WallX, WallX + .24, Pz - .3, Pz + .3);
    ++S.Panels;
   }
  }
  {
   const double Wx = 38.35, Pz = .5, PanelFoot = 1.1;
   if (Place(W, S, Saro, TEXT("FabGaragePanel"), TEXT("SM_ElectricalPanel_01"), FVector(Wx - .1, PanelFoot, Pz), Facing(-1, 0, PanelFrontToX), 1))
   {
    Cable(W, S.Pieces, Saro, TEXT("FabGarageConduit"), { FVector(Wx - .06, PanelFoot + .8, Pz + .12), FVector(Wx - .06, 3.15, Pz + .12) }, .028);
    Walk(W, TEXT("fab:panel:garage"), Wx - .24, Wx, Pz - .3, Pz + .3);
    ++S.Panels;
   }
  }
 }

 void Apply(AS47Web* W, FState& S, bool bOn)
 {
  for (const FPiece& P : S.Pieces)
  {
   if (P.Node != INDEX_NONE) W->SetVisible(P.Node, bOn);
   if (P.bSolid) SetSolid(P.C.Get(), bOn);
  }
  for (const FHidden& H : S.Hidden)
  {
   W->SetVisible(H.Node, !bOn);
   if (const FS47WebNode* N = W->Node(H.Node)) if (auto* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetCollisionEnabled(bOn ? ECollisionEnabled::NoCollision : H.Was);
  }
  for (FS47Rect& R : W->CollidersMutable(TEXT("saro"))) if (R.Id.StartsWith(TEXT("fab:"))) R.bEnabled = bOn;
  S.Applied = bOn ? 1 : 0;
 }
}

namespace S47FabFactoryLocal
{
 // ---------- FAB-FACTORY2-20261120: Caliche (three.js world metres; the gas station's origin 7983.34, 3.94, 2064.91) ----------
 // Ground: the town's terrain under the town group (as S47CalicheNewHomes); Floor: the given height (a slab); Roof: a ray down onto
 // the roof near the given height, or that height. Half X/Z: the walk box (both of the town's walk areas) and, Truck, the truck's.
 enum class EStand : uint8 { Ground, Floor, Roof };
 struct FTownPiece { const TCHAR* Id; const TCHAR* Mesh; double X, Y, Z, Yaw, Pitch, Scale; EStand Stand; double HalfX, HalfZ; bool bTruck; };
 const FTownPiece TownPieces[] = {
  // the gas station's service bay (floor 6.158; inside x 7972.95..7982.65, z 2078.0..2088.05; the roll-up door z 2081.2..2084.8 in
  // the east face, the lift's posts x 7977.2..7977.6, the bench on the west wall z 2079.0..2082.5): its south-east corner, by the shop. (The pack has no
  // bin: a drum is the trash can, as the town's own; its bottles are modern plastic and left out.)
  { TEXT("gas:tyre1"), TEXT("SM_Tyres_01"), 7981.85, 6.158, 2078.72, 10, 90, 1, EStand::Floor, .48, .48, false },
  { TEXT("gas:tyre2"), TEXT("SM_Tyres_01"), 7981.85, 6.158 + .34, 2078.72, 47, 90, 1, EStand::Floor, 0, 0, false },
  { TEXT("gas:tyre3"), TEXT("SM_Tyres_01"), 7981.82, 6.158 + .68, 2078.74, 81, 90, 1, EStand::Floor, 0, 0, false },
  { TEXT("gas:drum1"), TEXT("SM_Barrel_02"), 7980.62, 6.158, 2078.58, 35, 0, 1, EStand::Floor, .34, .34, false },
  { TEXT("gas:drum2"), TEXT("SM_Barrel_02"), 7979.88, 6.158, 2078.6, 160, 0, 1, EStand::Floor, .34, .34, false },
  // behind its west wall (x 7972.95), off the lot: a trash drum, the flattened cartons, a cone, two drums at the bay's end
  { TEXT("gas:bin"), TEXT("SM_Barrel_02"), 7971.75, 0, 2069.6, 90, 0, 1, EStand::Ground, .34, .34, true },
  { TEXT("gas:cartons"), TEXT("SM_DebrisCardBoard_01"), 7971.9, 0, 2071.05, 75, 0, 1, EStand::Ground, 0, 0, false },
  { TEXT("gas:cone"), TEXT("SM_Cone"), 7971.65, 0, 2072.3, 20, 0, 1, EStand::Ground, .2, .2, true },
  { TEXT("gas:drum3"), TEXT("SM_Barrel_02"), 7971.75, 0, 2085.55, 15, 0, 1, EStand::Ground, .34, .34, true },
  { TEXT("gas:drum4"), TEXT("SM_Barrel_02"), 7971.7, 0, 2086.32, 120, 0, 1, EStand::Ground, .34, .34, true },
  // the sheriff's back (west wall x 7968; door E2 z 2106.0..2107.2; the town's own drum z 2109.4..2110.0) and its flat roof
  { TEXT("sheriff:bin"), TEXT("SM_Barrel_02"), 7967.1, 0, 2103.3, 90, 0, 1, EStand::Ground, .34, .34, true },
  { TEXT("sheriff:cartons"), TEXT("SM_DebrisCardBoard_02"), 7967.05, 0, 2104.55, 100, 0, 1, EStand::Ground, 0, 0, false },
  { TEXT("sheriff:ac"), TEXT("SM_AC_Unit_A_01"), 7973.0, 7.19 + 3.7, 2111.0, 0, 0, 1, EStand::Roof, 0, 0, false },
  // the radio station's back (east wall x 8032; door E3 z 2030.8..2032.0) and its flat roof (3.8 over its floor 4.44)
  { TEXT("radio:bin"), TEXT("SM_Barrel_02"), 8032.9, 0, 2038.3, -90, 0, 1, EStand::Ground, .34, .34, true },
  { TEXT("radio:cartons"), TEXT("SM_DebrisCardBoard_01"), 8033.2, 0, 2039.6, 200, 0, 1, EStand::Ground, 0, 0, false },
  { TEXT("radio:ac"), TEXT("SM_AC_Unit_A_01"), 8027.0, 4.44 + 3.8, 2040.0, 90, 0, 1, EStand::Roof, 0, 0, false },
  { TEXT("radio:vent"), TEXT("SM_Air_Vents_02"), 8023.5, 4.44 + 3.8, 2033.5, 0, 0, 1, EStand::Roof, 0, 0, false },
 };
 // Decals on the bay's concrete (projected straight down, half sizes in metres): oil under the lift, and where the drums stand.
 struct FTownDecal { const TCHAR* Id; const TCHAR* Material; double X, Y, Z, Yaw, HalfW, HalfL; };
 const FTownDecal TownDecals[] = {
  { TEXT("gas:oil-lift"), TEXT("MI_OilLeak_Decal"), 7977.4, 6.158, 2083.0, 90, .55, .8 },
  { TEXT("gas:oil-drums"), TEXT("MI_OilLeak_Decal"), 7980.3, 6.158, 2079.1, 30, .4, .5 },
 };
 struct FObst { FS47Obstacle O; int32 Index = INDEX_NONE; };
 struct FTownState
 {
  TWeakObjectPtr<AS47Web> Web;
  TArray<FPiece> Pieces;
  TArray<TWeakObjectPtr<UDecalComponent>> Decals;
  TArray<FObst> Obstacles;
  IS47DriveArea* DriveFor = nullptr;
  bool bBuilt = false;
  int32 Applied = -1, Roofs = 0, RoofsHit = 0, Grounds = 0, GroundsHit = 0;
 };
 TMap<TWeakObjectPtr<US47Main>, FTownState> Towns;

 UMaterialInterface* PackMaterial(const TCHAR* Name)
 {
  const FString Path = FString::Printf(TEXT("/Game/OvergrownFactoryENV/Material/%s.%s"), Name, Name);
  if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))) return nullptr;
  UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
  const UMaterial* Base = M ? M->GetMaterial() : nullptr;
  return Base && Base->MaterialDomain == MD_DeferredDecal ? M : nullptr;
 }
 double TownGround(AS47Web* W, double X, double Z)
 {
  constexpr double RoadX = 8000;
  FVector O(RoadX, 0, 0);
  if (const FS47Obj G = W->Obj(TEXT("world.town.group"))) O = G.WorldPosition();
  return O.Y + S47RoadTerrain::SurfaceY(X + RoadX - O.X, Z - O.Z);
 }
 // A ray straight down from Up over Near to Down under it onto whatever is drawn there (not our own pieces): the roof, or the ground
 // as it is drawn where the town's terrain function is off (the lots' pads and banks); Near when nothing is hit within Within.
 double RayDown(AS47Web* W, const TArray<FPiece>& Mine, double X, double Z, double Near, double Up, double Down, double Within, bool& bHit)
 {
  bHit = false;
  UWorld* World = W->GetWorld();
  if (!World) return Near;
  FCollisionQueryParams Q(TEXT("S47FabDown"), true);
  for (const FPiece& P : Mine) if (P.C.IsValid()) Q.AddIgnoredComponent(P.C.Get());
  FHitResult Hit;
  if (!World->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(X, Near + Up, Z)), S47Three::ToUE(FVector(X, Near - Down, Z)), ECC_Visibility, Q)) return Near;
  const double Y = Hit.ImpactPoint.Z / 100;
  if (FMath::Abs(Y - Near) > Within) return Near;
  bHit = true;
  return Y;
 }
 void BuildTown(AS47Web* W, FTownState& T)
 {
  const int32 Group = W->Handle(TEXT("world.town.group"));
  if (Group < 0) { UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: no town group; nothing in Caliche")); T.bBuilt = true; return; }
  for (const FTownPiece& P : TownPieces)
  {
   double Y = P.Y;
   // ONE-STATION-20261208 (s47.look.OneStation.Rear): the five pieces that stood behind the old west wall, inside the back rooms since
   // they were built, out in the rear yard; every other piece (and the switch at 0) where the table has it
   double PX = P.X, PZ = P.Z;
   if (S47OneStation::RearSpot(P.Id, PX, PZ)) UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: %s to the rear yard at (%.2f, %.2f), out of the back rooms (s47.look.OneStation.Rear)"), P.Id, PX, PZ);
   bool bHit = false;
   // (20 November: the terrain function stood two drums 2 m over the drawn ground behind the gas station and the radio station)
   if (P.Stand == EStand::Ground) { const double Terrain = TownGround(W, PX, PZ); Y = RayDown(W, T.Pieces, PX, PZ, Terrain, 1.0, 6.0, 5.0, bHit); ++T.Grounds; T.GroundsHit += bHit ? 1 : 0;
    if (FMath::Abs(Y - Terrain) > .1) UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: %s stands on the drawn ground at %.2f, the terrain says %.2f"), P.Id, Y, Terrain); }
   else if (P.Stand == EStand::Roof) { Y = RayDown(W, T.Pieces, PX, PZ, P.Y, 2.5, 1.5, 1.2, bHit); ++T.Roofs; T.RoofsHit += bHit ? 1 : 0; }
   if (!PlaceTurned(W, T.Pieces, Group, FString::Printf(TEXT("FabTown_%s"), P.Id).Replace(TEXT(":"), TEXT("_")), P.Mesh, FVector(PX, Y, PZ), FRotator(P.Pitch, P.Yaw, 0), P.Scale)) continue;
   if (P.HalfX > 0)
   {
    FS47Rect R; R.MinX = PX - P.HalfX; R.MaxX = PX + P.HalfX; R.MinZ = PZ - P.HalfZ; R.MaxZ = PZ + P.HalfZ; R.Id = FString(TEXT("fab:town:")) + P.Id; R.bEnabled = false;
    for (const TCHAR* AreaName : { TEXT("road"), TEXT("diner") })
    {
     TArray<FS47Rect>& List = W->CollidersMutable(AreaName);
     if (FS47Rect* Existing = List.FindByPredicate([&](const FS47Rect& C) { return C.Id == R.Id; })) *Existing = R;
     else List.Add(R);
    }
   }
   if (P.bTruck) { FObst O; O.O = FS47Obstacle::Circle(PX, PZ, FMath::Max(P.HalfX, P.HalfZ) + .1); T.Obstacles.Add(O); }
  }
  const FS47WebNode* G = W->Node(Group);
  for (const FTownDecal& D : TownDecals)
  {
   UMaterialInterface* Mat = PackMaterial(D.Material);
   if (!Mat || !G || !G->Comp.IsValid()) { UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: decal %s not here (not cooked?); left out"), D.Material); continue; }
   auto* C = NewObject<UDecalComponent>(W, *FString::Printf(TEXT("FabTownDecal_%s"), D.Id).Replace(TEXT(":"), TEXT("_")));
   C->SetDecalMaterial(Mat); C->DecalSize = FVector(20., D.HalfW * 100, D.HalfL * 100); C->SetFadeScreenSize(.002f);
   C->SetupAttachment(G->Comp.Get()); C->RegisterComponent();
   C->SetWorldLocationAndRotation(S47Three::ToUE(FVector(D.X, D.Y, D.Z)), FRotator(-90, D.Yaw, 0));
   C->SetVisibility(false);
   T.Decals.Add(C);
  }
  T.bBuilt = true;
  UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory in Caliche: %d pieces, %d decals, %d truck obstacles, %d of %d roof pieces on a roof and %d of %d on the ground found by ray"),
   T.Pieces.Num(), T.Decals.Num(), T.Obstacles.Num(), T.RoofsHit, T.Roofs, T.GroundsHit, T.Grounds);
 }
 void ApplyTown(US47Main* M, AS47Web* W, FTownState& T, bool bOn)
 {
  for (const FPiece& P : T.Pieces)
  {
   if (P.Node != INDEX_NONE) W->SetVisible(P.Node, bOn);
   if (P.bSolid) SetSolid(P.C.Get(), bOn);
  }
  for (const auto& D : T.Decals) if (UDecalComponent* C = D.Get()) C->SetVisibility(bOn);
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) for (FS47Rect& R : W->CollidersMutable(Area)) if (R.Id.StartsWith(TEXT("fab:town:"))) R.bEnabled = bOn;
  // The truck: added once to the road's leg (never removed: others keep places by index), sent far away while off.
  if (M && M->World)
   if (IS47DriveArea* Area = M->World->LegArea(TEXT("road")))
   {
    if (Area != T.DriveFor) { for (FObst& O : T.Obstacles) { O.Index = Area->Obstacles.Add(O.O); } T.DriveFor = Area; }
    for (const FObst& O : T.Obstacles) if (Area->Obstacles.IsValidIndex(O.Index))
    {
     FS47Obstacle Far = O.O; Far.X = Far.Z = 1e9;
     Area->Obstacles[O.Index] = bOn ? O.O : Far;
    }
   }
  T.Applied = bOn ? 1 : 0;
 }
 void TearDownTown(US47Main* M, AS47Web* W, FTownState& T)
 {
  if (!T.bBuilt && T.Pieces.IsEmpty() && T.Decals.IsEmpty() && T.Obstacles.IsEmpty()) return;
  for (const TCHAR* AreaName : { TEXT("road"), TEXT("diner") })
   for (FS47Rect& R : W->CollidersMutable(AreaName))
    if (R.Id.StartsWith(TEXT("fab:town:"))) R.bEnabled = false;
  if (M && M->World && T.DriveFor)
   if (IS47DriveArea* DriveArea = M->World->LegArea(TEXT("road")); DriveArea && DriveArea == T.DriveFor)
    for (const FObst& O : T.Obstacles)
     if (DriveArea->Obstacles.IsValidIndex(O.Index))
     {
      FS47Obstacle Far = O.O; Far.X = Far.Z = 1e9;
      DriveArea->Obstacles[O.Index] = Far;
     }
  for (const FPiece& P : T.Pieces)
  {
   if (P.Node != INDEX_NONE) W->SetVisible(P.Node, false);
   if (UStaticMeshComponent* C = P.C.Get()) C->DestroyComponent();
  }
  for (const auto& D : T.Decals) if (UDecalComponent* C = D.Get()) C->DestroyComponent();
  T.Pieces.Reset();
  T.Decals.Reset();
  T.Obstacles.Reset();
  T.DriveFor = nullptr;
  T.bBuilt = false;
  T.Applied = -1;
  T.Roofs = T.RoofsHit = T.Grounds = T.GroundsHit = 0;
 }
}

namespace S47FabFactoryLocal
{
 // ---------- FAB-FACTORY2-20261120: -S47FabWalkTest, walking into one of each kind (Freeform, then the game ends) ----------
 // Each walk box is walked into from the first side the walker can walk from: with the props on it must stop outside the box, with
 // s47.fab.Factory 0 it must go through (exactly the old ground). The truck's obstacles are checked as data.
 const TCHAR* const WalkSaro[] = { TEXT("fab:cablepost:S-03"), TEXT("fab:cablepost:S-02"), TEXT("fab:panel:generator"), TEXT("fab:panel:garage"), TEXT("fab:garage:0"), TEXT("fab:generator") };
 const TCHAR* const WalkTown[] = { TEXT("fab:town:gas:bin"), TEXT("fab:town:gas:tyre1"), TEXT("fab:town:gas:drum1"), TEXT("fab:town:gas:cone"), TEXT("fab:town:radio:bin"), TEXT("fab:town:sheriff:bin") };
 struct FWalkTest { int32 Stage = 0; double At = 0; int32 Pass = 0, Fail = 0, Untested = 0; };
 FWalkTest WalkT;
 bool WalkWanted() { static const bool bWant = FParse::Param(FCommandLine::Get(), TEXT("S47FabWalkTest")); return bWant; }
 // One walk at the box's middle along D from 0.9 m out: how far along D the walker got past the box's near face (metres; negative:
 // stopped short of it), and whether it walked at all (.25 m along D: else it stood somewhere it cannot walk from).
 struct FWalked { bool bWalked = false; double Past = 0; FVector2D End; };
 FWalked WalkAlong(AS47Walker* P, const FS47Rect& R, const FVector2D& D)
 {
  const FVector Was = P->Pos; const double WasFloor = P->FloorY, WasLift = P->Lift;
  const double Cx = (R.MinX + R.MaxX) * .5, Cz = (R.MinZ + R.MaxZ) * .5, Half = D.X != 0 ? (R.MaxX - R.MinX) * .5 : (R.MaxZ - R.MinZ) * .5;
  P->Pos.X = Cx - D.X * (Half + .9); P->Pos.Z = Cz - D.Y * (Half + .9); P->Lift = 0; P->SettleOnFloor();
  const FVector2D Start(P->Pos.X, P->Pos.Z);
  for (int32 K = 0; K < 60; ++K) P->MoveBy(D.X * .03, D.Y * .03);
  FWalked Out; Out.End = FVector2D(P->Pos.X, P->Pos.Z);
  const double Along = FVector2D::DotProduct(Out.End - Start, D);
  Out.bWalked = Along >= .25;
  Out.Past = Along - .9;
  P->Pos = Was; P->FloorY = WasFloor; P->Lift = WasLift;
  return Out;
 }
 // With the props on: from the first side the walker can walk from, it must stop short of the box (less than its own radius into it).
 // With them off, the same way: it must get further, or (the generator, which stands where the old housing's box still holds) be held
 // by a box that is not ours just as far.
 TMap<FString, FVector2D> WalkDirs; TMap<FString, double> WalkPast;
 void WalkSet(US47Main* M, const TCHAR* Area, const TCHAR* const* Ids, int32 Count, bool bOn)
 {
  AS47Web* W = M->Web.Get();
  for (int32 I = 0; I < Count; ++I)
  {
   const FS47Rect* Found = nullptr;
   for (const FS47Rect& R : W->CollidersMutable(Area)) if (R.Id == Ids[I]) Found = &R;
   if (!Found) { ++WalkT.Fail; UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab walk FAIL %s: no such walk box in %s"), Ids[I], Area); continue; }
   const FS47Rect R = *Found;
   const FString Key(Ids[I]);
   int32 Got = -1; FString How;
   if (bOn)
   {
    for (const FVector2D& D : { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) })
    {
     const FWalked Wk = WalkAlong(M->Player.Get(), R, D);
     if (!Wk.bWalked) continue;
     WalkDirs.Add(Key, D); WalkPast.Add(Key, Wk.Past);
     Got = Wk.Past < .05 ? 1 : 0;
     How = FString::Printf(TEXT("toward %+.0f, %+.0f: %.2f m past the box's face, at %.2f, %.2f"), D.X, D.Y, Wk.Past, Wk.End.X, Wk.End.Y);
     break;
    }
   }
   else if (const FVector2D* D = WalkDirs.Find(Key))
   {
    const FWalked Wk = WalkAlong(M->Player.Get(), R, *D);
    const double OnPast = WalkPast.FindRef(Key);
    bool bOther = false;
    for (const FS47Rect& O : W->CollidersMutable(Area)) if (O.bEnabled && !O.Id.StartsWith(TEXT("fab:")) && O.MaxX > R.MinX - .3 && O.MinX < R.MaxX + .3 && O.MaxZ > R.MinZ - .3 && O.MinZ < R.MaxZ + .3) bOther = true;
    Got = Wk.bWalked && (Wk.Past > OnPast + .2 || (bOther && Wk.Past >= OnPast - .05)) ? 1 : 0;
    How = FString::Printf(TEXT("toward %+.0f, %+.0f: %.2f m past the face (on: %.2f)%s"), D->X, D->Y, Wk.Past, OnPast, bOther ? TEXT("; an old box of the place's own holds there too") : TEXT(""));
   }
   if (Got < 0) ++WalkT.Untested; else if (Got == 1) ++WalkT.Pass; else ++WalkT.Fail;
   UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab walk %s %s with the props %s (box %s): %s"), Got < 0 ? TEXT("UNTESTED") : Got == 1 ? TEXT("PASS") : TEXT("FAIL"), Ids[I], bOn ? TEXT("on") : TEXT("off"),
    R.bEnabled ? TEXT("enabled") : TEXT("disabled"), Got < 0 ? TEXT("no side to walk from") : *How);
  }
 }
 void SetFactory(int32 V) { if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.fab.Factory"))) Cv->Set(V, ECVF_SetByConsole); }
 void WalkStep(US47Main* M)
 {
  if (!WalkWanted() || !M || !M->Player || !M->World || !M->Web || WalkT.Stage > 4) return;
  const double Now = FPlatformTime::Seconds();
  if (WalkT.At == 0) WalkT.At = Now;
  if (Now - WalkT.At < 4) return;
  const FString Area = M->Web->Area();
  switch (WalkT.Stage)
  {
  case 0:
   if (Area != TEXT("saro")) { M->World->Enter(TEXT("saro")); WalkT.At = Now; return; }
   WalkSet(M, TEXT("saro"), WalkSaro, int32(UE_ARRAY_COUNT(WalkSaro)), true); SetFactory(0); break;
  case 1:
   WalkSet(M, TEXT("saro"), WalkSaro, int32(UE_ARRAY_COUNT(WalkSaro)), false); SetFactory(1); M->World->Enter(TEXT("diner")); break;
  case 2:
  {
   if (Area != TEXT("diner")) { M->World->Enter(TEXT("diner")); WalkT.At = Now; return; }
   WalkSet(M, TEXT("diner"), WalkTown, int32(UE_ARRAY_COUNT(WalkTown)), true);
   // the truck's obstacles for the town's pieces: on the road's leg and in place
   int32 Truck = 0, TruckOn = 0;
   if (IS47DriveArea* Leg = M->World->LegArea(TEXT("road")))
    for (const auto& KV : Towns) for (const FObst& O : KV.Value.Obstacles) { ++Truck; if (Leg->Obstacles.IsValidIndex(O.Index) && FMath::IsNearlyEqual(Leg->Obstacles[O.Index].X, O.O.X)) ++TruckOn; }
   const bool bTruck = Truck > 0 && TruckOn == Truck;
   if (bTruck) ++WalkT.Pass; else ++WalkT.Fail;
   UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab walk %s truck obstacles: %d of %d on the road's leg"), bTruck ? TEXT("PASS") : TEXT("FAIL"), TruckOn, Truck);
   SetFactory(0); break;
  }
  case 3:
   WalkSet(M, TEXT("diner"), WalkTown, int32(UE_ARRAY_COUNT(WalkTown)), false); SetFactory(1); break;
  default:
   UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab walk test %s: %d PASS, %d FAIL, %d UNTESTED"), WalkT.Fail == 0 ? TEXT("OK") : TEXT("FAILED"), WalkT.Pass, WalkT.Fail, WalkT.Untested);
   FPlatformMisc::RequestExitWithStatus(false, WalkT.Fail == 0 ? 0 : 1);
   break;
  }
  ++WalkT.Stage; WalkT.At = Now;
 }
}

namespace S47FabFactory
{
 using namespace S47FabFactoryLocal;

 bool PackPresent()
 {
  static const bool bHere = FPackageName::DoesPackageExist(TEXT("/Game/OvergrownFactoryENV/Meshes/Props/SM_DieselGenerator_01"));
  return bHere;
 }

 bool On()
 {
  if (CvFactory.GetValueOnGameThread() == 0) return false;
  if (PackPresent()) return true;
  if (!bSaidMissing) { bSaidMissing = true; UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory: /Game/OvergrownFactoryENV is not here; the old props stand")); }
  return false;
 }

 bool Toggle()
 {
  if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.fab.Factory"))) Cv->Set(CvFactory.GetValueOnGameThread() == 0 ? 1 : 0, ECVF_SetByConsole);
  return On();
 }

 UStaticMesh* Mesh(const TCHAR* Name)
 {
  if (!PackPresent()) return nullptr;
  return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s%s.%s"), Root, Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
 }

 void MossOff(UStaticMeshComponent* C)
 {
  if (!C) return;
  static const FName Moss(TEXT("Moss_Opacity"));
  for (int32 I = 0; I < C->GetNumMaterials(); ++I)
  {
   UMaterialInterface* Mat = C->GetMaterial(I);
   float Was = 0;
   if (!Mat || !Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(Moss), Was)) continue;
   if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(I, Mat)) D->SetScalarParameterValue(Moss, 0.f);
  }
 }

 void ReconcileSaro(US47Main* M, bool bActive)
 {
  if (!M || !M->Web || !M->Web->IsLoaded()) return;
  AS47Web* W = M->Web.Get();
  FState& S = States.FindOrAdd(M);
  if (S.Web != W)
  {
   S = FState(); S.Web = W;
   if (!PackPresent()) { On(); return; }
   const int32 Saro = W->Handle(TEXT("ext.group"));
   if (Saro < 0) return;
   BuildGenerator(W, S, Saro);
   BuildDrums(M, W, S, Saro);
   BuildGarage(W, S, Saro);
   BuildArrayCables(M, W, S, Saro); // FAB-FACTORY2-20261120
   BuildPanels(M, W, S, Saro);
   UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory at SARO: generator %s, %d cable drums, %d garage pieces, %d cable runs, %d wall panels, %d pieces in all, %d old nodes to hide"),
    S.bGenerator ? TEXT("placed") : TEXT("kept old"), S.Drums, S.GaragePieces, S.CableRuns, S.Panels, S.Pieces.Num(), S.Hidden.Num());
  }
  const bool bOn = bActive && On();
  if (S.Applied != (bOn ? 1 : 0)) Apply(W, S, bOn);
  else if (bOn)
  {
   // Something that shows the station's batches again (an area change) must not bring the old housing back over the set.
   for (const FHidden& H : S.Hidden) if (const FS47WebNode* N = W->Node(H.Node)) if (N->bVis) { Apply(W, S, true); break; }
  }
 }

 void ReconcileTown(US47Main* M, bool bActive)
 {
  if (!M || !M->Web || !M->Web->IsLoaded()) return;
  AS47Web* W = M->Web.Get();
  FTownState& T = Towns.FindOrAdd(M);
  if (T.Web != W) { T = FTownState(); T.Web = W; }
  if (!S47CountyMap::IsFuelOrigin(W->GetWorld()))
  {
   TearDownTown(M, W, T);
   return;
  }
  if (!PackPresent()) return;
  // Built where the town is drawn (its roofs hold a ray only then); until then nothing of it stands.
  const FString Area = W->Area();
  if (!T.bBuilt && (Area == TEXT("road") || Area == TEXT("diner"))) BuildTown(W, T);
  if (!T.bBuilt) return;
  const bool bOn = bActive && On();
  IS47DriveArea* Leg = M->World ? M->World->LegArea(TEXT("road")) : nullptr;
  if (T.Applied != (bOn ? 1 : 0) || (Leg && Leg != T.DriveFor)) ApplyTown(M, W, T, bOn);
 }

 void Step(US47Main* M, bool bActive)
 {
  ReconcileSaro(M, bActive);
  ReconcileTown(M, bActive);
  WalkStep(M);
 }

 int32 TownShown()
 {
  int32 N = 0;
  for (const auto& KV : Towns) for (const FPiece& P : KV.Value.Pieces) if (const auto* C = P.C.Get()) N += C->IsVisible() ? 1 : 0;
  return N;
 }

 int32 SaroShown()
 {
  int32 N = 0;
  for (const auto& KV : States) for (const FPiece& P : KV.Value.Pieces) if (const auto* C = P.C.Get()) N += C->IsVisible() ? 1 : 0;
  return N;
 }

 bool GeneratorPoints(US47Main* M, FVector& Exhaust, FVector& DisconnectLamp, bool& bDisconnect)
 {
  bDisconnect = false;
  const FState* S = States.Find(M);
  if (!S || S->Applied != 1) return false;
  const UStaticMeshComponent* Set = S->GenSet.Get();
  if (!Set || !Set->IsVisible()) return false;
  // Unreal's axes are three.js x, z, y (S47Three::ToUE): the set's top over its north end, where the old housing had its stack
  const FBoxSphereBounds B = Set->Bounds;
  Exhaust = FVector(B.Origin.X / 100., (B.Origin.Z + B.BoxExtent.Z) / 100. + .05, (B.Origin.Y - B.BoxExtent.Y * .55) / 100.);
  if (const UStaticMeshComponent* D = S->GenDisconnect.Get(); D && D->IsVisible())
  {
   // the panel faces east (+x) across the lane: the lamp a centimetre proud of its door, in its upper part
   const FBoxSphereBounds P = D->Bounds;
   DisconnectLamp = FVector((P.Origin.X + P.BoxExtent.X) / 100. + .012, (P.Origin.Z + P.BoxExtent.Z * .55) / 100., P.Origin.Y / 100.);
   bDisconnect = true;
  }
  return true;
 }

 // ONE-STATION-20261208 (S47OneStation's self-test): the walk boxes as BuildTown makes them
 void ForEachTownBlock(TFunctionRef<void(const TCHAR* Id, double MinX, double MaxX, double MinZ, double MaxZ)> Visit)
 {
  for (const S47FabFactoryLocal::FTownPiece& P : S47FabFactoryLocal::TownPieces)
  {
   if (P.HalfX <= 0) continue;
   double PX = P.X, PZ = P.Z;
   S47OneStation::RearSpot(P.Id, PX, PZ);
   Visit(P.Id, PX - P.HalfX, PX + P.HalfX, PZ - P.HalfZ, PZ + P.HalfZ);
  }
 }
 bool SelfTest(TArray<FString>& Lines)
 {
  // The tables: every garage piece inside the garage, off the roll-up door's opening and the partition's doorways; drums on distinct dishes.
  bool bOk = true; FString Why;
  for (const FGaragePiece& G : Garage)
  {
   const double X0 = G.X - G.HalfX, X1 = G.X + G.HalfX, Z0 = G.Z - G.HalfZ, Z1 = G.Z + G.HalfZ;
   if (X0 < 31.68 || X1 > 38.35 || Z0 < -5.25 || Z1 > 5.25) { bOk = false; Why = FString::Printf(TEXT("%s at %.2f, %.2f is not inside the garage"), G.Mesh, G.X, G.Z); }
   if (X1 > 33.2 && X0 < 37.6 && Z1 > 4.0) { bOk = false; Why = FString::Printf(TEXT("%s at %.2f, %.2f stands in the roll-up door's way"), G.Mesh, G.X, G.Z); }
   if (X0 < 32.4 && ((Z1 > -3.4 && Z0 < -1.6) || (Z1 > 2.5 && Z0 < 4.3))) { bOk = false; Why = FString::Printf(TEXT("%s at %.2f, %.2f blocks a partition doorway"), G.Mesh, G.X, G.Z); }
  }
  // FAB-FACTORY2-20261120: Caliche's table: the bay's pieces inside the bay, off the roll-up door's way in and the lift's bay; nothing
  // in the back doors' swing (a walker's width each side); every piece with a mesh name and a place.
  for (const FTownPiece& P : TownPieces)
  {
   const FString Id(P.Id);
   const double X0 = P.X - P.HalfX, X1 = P.X + P.HalfX, Z0 = P.Z - P.HalfZ, Z1 = P.Z + P.HalfZ;
   if (Id.StartsWith(TEXT("gas:")) && P.Stand == EStand::Floor)
   {
    if (X0 < 7973.1 || X1 > 7982.5 || Z0 < 2078.15 || Z1 > 2087.9) { bOk = false; Why = FString::Printf(TEXT("%s is not inside the gas station's bay"), P.Id); }
    if (X1 > 7979.5 && Z1 > 2080.9 && Z0 < 2085.1) { bOk = false; Why = FString::Printf(TEXT("%s stands in the bay door's way"), P.Id); }
    if (X1 > 7976.2 && X0 < 7978.6 && Z1 > 2080.2 && Z0 < 2085.8) { bOk = false; Why = FString::Printf(TEXT("%s stands in the lift's bay"), P.Id); }
   }
   if (Id.StartsWith(TEXT("sheriff:")) && P.Stand == EStand::Ground && P.X < 7968 && P.Z + FMath::Max(P.HalfZ, .1) > 2105.5 && P.Z - FMath::Max(P.HalfZ, .1) < 2107.7) { bOk = false; Why = FString::Printf(TEXT("%s is at the sheriff's back door"), P.Id); }
   if (Id.StartsWith(TEXT("sheriff:")) && P.Stand == EStand::Ground && P.Z + FMath::Max(P.HalfZ, .1) > 2109.3 && P.Z - FMath::Max(P.HalfZ, .1) < 2110.1 && P.X > 7966.5) { bOk = false; Why = FString::Printf(TEXT("%s is on the sheriff's own drum"), P.Id); }
   if (Id.StartsWith(TEXT("radio:")) && P.Stand == EStand::Ground && P.X > 8032 && P.Z + FMath::Max(P.HalfZ, .1) > 2030.3 && P.Z - FMath::Max(P.HalfZ, .1) < 2032.5) { bOk = false; Why = FString::Printf(TEXT("%s is at the radio station's back door"), P.Id); }
   if (!P.Mesh || !*P.Mesh) { bOk = false; Why = FString::Printf(TEXT("%s has no mesh"), P.Id); }
  }
  TSet<FString> Dishes; for (const FDrum& D : Drums) { bool bDup = false; Dishes.Add(D.Dish, &bDup); if (bDup) { bOk = false; Why = FString::Printf(TEXT("two drums at %s"), D.Dish); } }
  // What stands now, when SARO has been built with the pack.
  int32 Pieces = 0, Hidden = 0, Runs = 0, Panels = 0; bool bBuilt = false;
  for (const auto& KV : States) if (KV.Value.Web.IsValid()) { bBuilt = true; Pieces += KV.Value.Pieces.Num(); Hidden += KV.Value.Hidden.Num(); Runs += KV.Value.CableRuns; Panels += KV.Value.Panels; }
  int32 TownBuilt = 0; for (const auto& KV : Towns) if (KV.Value.bBuilt) TownBuilt += KV.Value.Pieces.Num();
  Lines.Add(FString::Printf(TEXT("%s fab factory: s47.fab.Factory %d, pack %s, %d garage pieces and %d drums in the tables%s%s%s"),
   bOk ? TEXT("PASS") : TEXT("FAIL"), CvFactory.GetValueOnGameThread(), PackPresent() ? TEXT("here") : TEXT("missing (the old props)"),
   int32(UE_ARRAY_COUNT(Garage)), int32(UE_ARRAY_COUNT(Drums)),
   bBuilt ? *FString::Printf(TEXT("; SARO built: %d pieces (%d cable runs, %d wall panels), %d old nodes switched, %d drawn; Caliche: %d of %d table pieces built"), Pieces, Runs, Panels, Hidden, SaroShown(), TownBuilt, int32(UE_ARRAY_COUNT(TownPieces))) : TEXT("; SARO not built yet"),
   Why.IsEmpty() ? TEXT("") : TEXT(": "), *Why));
  return bOk;
 }
}
