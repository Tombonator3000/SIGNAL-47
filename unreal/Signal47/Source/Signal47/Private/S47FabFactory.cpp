#include "S47FabFactory.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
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
 constexpr double Ground = -.6, GenX = 4.3, GenZ = 8.4, GenScale = .73;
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
 };
 TMap<TWeakObjectPtr<US47Main>, FState> States;
 bool bSaidMissing = false;

 FVector BoundsFoot(const UStaticMesh* Mesh)
 {
  const FBox B = Mesh->GetBoundingBox();
  return FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z);
 }
 void SetSolid(UPrimitiveComponent* C, bool bOn)
 {
  if (!C) return;
  C->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
 }
 // A pack mesh stood with the middle of its foot at Foot (three.js metres), turned Yaw degrees about the vertical, adopted under Parent.
 UStaticMeshComponent* Place(AS47Web* W, FState& S, int32 Parent, const FString& Name, const TCHAR* MeshName, const FVector& Foot, double Yaw, double Scale)
 {
  const FS47WebNode* P = W->Node(Parent);
  UStaticMesh* Mesh = S47FabFactory::Mesh(MeshName);
  if (!P || !P->Comp.IsValid() || !Mesh) return nullptr;
  auto* C = NewObject<UStaticMeshComponent>(W, *Name);
  C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(P->Comp.Get()); C->SetStaticMesh(Mesh);
  const FRotator Rot(0, Yaw, 0);
  C->SetWorldScale3D(FVector(Scale)); C->SetWorldRotation(Rot);
  C->SetWorldLocation(S47Three::ToUE(Foot) - Rot.RotateVector(BoundsFoot(Mesh) * Scale));
  C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  S47FabFactory::MossOff(C);
  C->RegisterComponent();
  FPiece Piece; Piece.C = C; Piece.bSolid = true; Piece.Node = W->AdoptNode(C, Parent, Name);
  S.Pieces.Add(Piece);
  return C;
 }
 // A plain box in the web's lit material (the pad, the control box's post, the dumpster's lid and feet drawn again), Size in metres.
 UStaticMeshComponent* Block(AS47Web* W, FState& S, int32 Parent, const FString& Name, const FVector& At, const FVector& Size, uint32 Colour, double Rough, const FQuat& Turn = FQuat::Identity)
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
  S.Pieces.Add(Piece);
  return C;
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
  // The pad: wider and longer than the old (1.5 x 3.0) and a centimetre higher, so the old one is under it all round.
  Block(W, S, Saro, TEXT("FabGeneratorPad"), FVector(GenX, Ground + .065, GenZ), FVector(1.54, .13, 3.84), 0x8c877c, .92);
  const double PadTop = Ground + .13;
  // 1.27 x 4.65 x 1.85 m as modelled (a big open-skid set); at .73 it is a 0.93 x 3.4 x 1.35 m standby set, as high as the housing
  // was and on the same axis, with the Freeform control box (S47FreeformWorld GeneratorAt, x 4.9) on its east side.
  Place(W, S, Saro, TEXT("FabDieselGenerator"), TEXT("SM_DieselGenerator_01"), FVector(GenX, PadTop, GenZ), 0, GenScale);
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
   UE_LOG(LogS47FabFactory, Display, TEXT("S47: fab factory at SARO: generator %s, %d cable drums, %d garage pieces, %d pieces in all, %d old nodes to hide"),
    S.bGenerator ? TEXT("placed") : TEXT("kept old"), S.Drums, S.GaragePieces, S.Pieces.Num(), S.Hidden.Num());
  }
  const bool bOn = bActive && On();
  if (S.Applied != (bOn ? 1 : 0)) Apply(W, S, bOn);
  else if (bOn)
  {
   // Something that shows the station's batches again (an area change) must not bring the old housing back over the set.
   for (const FHidden& H : S.Hidden) if (const FS47WebNode* N = W->Node(H.Node)) if (N->bVis) { Apply(W, S, true); break; }
  }
 }

 int32 SaroShown()
 {
  int32 N = 0;
  for (const auto& KV : States) for (const FPiece& P : KV.Value.Pieces) if (const auto* C = P.C.Get()) N += C->IsVisible() ? 1 : 0;
  return N;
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
  TSet<FString> Dishes; for (const FDrum& D : Drums) { bool bDup = false; Dishes.Add(D.Dish, &bDup); if (bDup) { bOk = false; Why = FString::Printf(TEXT("two drums at %s"), D.Dish); } }
  // What stands now, when SARO has been built with the pack.
  int32 Pieces = 0, Hidden = 0; bool bBuilt = false;
  for (const auto& KV : States) if (KV.Value.Web.IsValid()) { bBuilt = true; Pieces += KV.Value.Pieces.Num(); Hidden += KV.Value.Hidden.Num(); }
  Lines.Add(FString::Printf(TEXT("%s fab factory: s47.fab.Factory %d, pack %s, %d garage pieces and %d drums in the tables%s%s%s"),
   bOk ? TEXT("PASS") : TEXT("FAIL"), CvFactory.GetValueOnGameThread(), PackPresent() ? TEXT("here") : TEXT("missing (the old props)"),
   int32(UE_ARRAY_COUNT(Garage)), int32(UE_ARRAY_COUNT(Drums)),
   bBuilt ? *FString::Printf(TEXT("; SARO built: %d pieces, %d old nodes switched, %d drawn"), Pieces, Hidden, SaroShown()) : TEXT("; SARO not built yet"),
   Why.IsEmpty() ? TEXT("") : TEXT(": "), *Why));
  return bOk;
 }
}
