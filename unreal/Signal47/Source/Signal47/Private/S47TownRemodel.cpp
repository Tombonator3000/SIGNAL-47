// TOWN-REMODEL-20261118: the four rebuilt Caliche buildings stood up from their contracts (S47TownRemodel.h, S47TownRemodelPlan.h).
#include "S47TownRemodel.h"
#include "S47TownRemodelPlan.h"
#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47Freeform.h"
#include "S47Drive.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47RoadTerrain.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47Timeline.h"
#include "S47TownDay.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47TownRemodel, Log, All);

static TAutoConsoleVariable<FString> CVarTownRemodel(TEXT("s47.TownRemodel"), TEXT(""),
 TEXT("TOWN-REMODEL-20261118: which rebuilt Caliche buildings stand: a list of cinema,radio,feed,sheriff, or all. Read when the town is built: set it on the command line (-S47TownRemodel=) or in [ConsoleVariables] of Engine.ini. Empty (default): the old buildings."));

// A contract gives each fixture's real output (a 2x4 troffer 2600 lm, a can 700). The game's interiors are exposed for far less (the
// old lobby and studio had 650 lm between them; a room in S47CalicheAccess has one 650 lm lamp): the same share of every fixture.
static TAutoConsoleVariable<float> CVarTownRemodelLight(TEXT("s47.TownRemodelLight"), .1f,
 TEXT("TOWN-REMODEL-20261118: the share of a contract's fixture lumens that the rebuilt buildings' lights give in the game (0.1: a 2600 lm troffer is 260 lm)."));
static TAutoConsoleVariable<float> CVarTownRemodelLightRect(TEXT("s47.TownRemodelLightRect"), .06f,
 TEXT("TOWN-REMODEL-20261118: the same share for ceiling troffers and tubes (type rect, tube): they fill white rooms, which clip sooner than a spot's pool does."));
static TAutoConsoleVariable<float> CVarTownRemodelGlow(TEXT("s47.TownRemodelGlow"), 1.f,
 TEXT("TOWN-REMODEL-20261118: scales the rebuilt buildings' switched emissive slots (lamp faces, signs)."));

namespace S47TownRemodel
{
namespace
{
 using namespace S47TownRemodelPlan;

 struct FDoorRt { int32 Plan = -1; bool bOpen = true; double K = 1; int32 Node = -1; TArray<TWeakObjectPtr<UStaticMeshComponent>> Leaves; };
 struct FLightRt { int32 Plan = -1; TWeakObjectPtr<ULocalLightComponent> Light; };
 struct FGlowRt { FString Group; TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Base = FLinearColor::Black; };
 struct FFloorRt { double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0, Y0 = 0, Y1 = 0; bool bAxisZ = false; };
 struct FBuilt
 {
  FPlan Plan;
  bool bOn = false;
  FString Why;                       // why it does not stand, said once
  bool bOpenNow = true, bHoursKnown = false; // within its business hours (or on the air); whether that has been worked out yet
  int32 Main = -1;                   // the main street door, in Doors
  TArray<FDoorRt> Doors;
  TArray<FLightRt> Lights;
  TArray<FGlowRt> Glows;
  TArray<FFloorRt> Floors;           // highest first
  TArray<FS47Obstacle> Truck;        // what holds the truck: the footprint and the platforms
  TArray<TWeakObjectPtr<UPrimitiveComponent>> Hidden; // old things kept out of sight every frame
  TArray<FS47Obj> HiddenObjs;
 };
 TMap<FString, FBuilt> Built;
 TWeakObjectPtr<US47Main> Main;
 IS47DriveArea* TruckFor = nullptr;
 TWeakObjectPtr<AS47Web> InitFor; // the world Init last ran for
 float LastDark = -2.f; double LastHour = -1, LastLamp = -1; bool bLastAir = false;

 FBuilt* Find(const FString& Id)
 {
  const FDecided* D = Decided(Id);
  return D ? Built.Find(D->Id) : nullptr;
 }
 FBuilt* FindOn(const FString& Id) { FBuilt* B = Find(Id); return B && B->bOn ? B : nullptr; }

 FString MeshPath(const FPlan& P, const FString& Part) { return FString::Printf(TEXT("/Game/TownRemodel/%s%s/%s.%s"), P.bSide ? TEXT("_Forced_") : TEXT(""), P.D->Access, *Part, *Part); }

 FS47Rect WalkRect(const FPlan& P, const FBox4& R, double Z0, double Z1, const FString& Id)
 {
  FS47Rect C;
  C.MinX = P.Root.X + R.X0; C.MaxX = P.Root.X + R.X1; C.MinZ = P.Root.Z - R.Y1; C.MaxZ = P.Root.Z - R.Y0;
  C.MinY = P.Root.Y + Z0; C.MaxY = P.Root.Y + Z1; C.Id = Id;
  return C;
 }
 FS47Rect Zone(const FPlan& P, const FBox4& R, const FString& Id) { return WalkRect(P, R, -1e9 - P.Root.Y, 1e9 - P.Root.Y, Id); }
 void Park(FS47Rect& C) { C.bEnabled = false; C.MinX = C.MinZ = 1e9; C.MaxX = C.MaxZ = 1e9 + .01; }

 // The descent from a slab to the ground: which way, how wide, how far.
 struct FDescent { FBox4 R; bool bAxisX = true; bool bDown = true; double Run = 0, Top = 0, Ground = 0; int32 Steps = 0; };
 double GroundAt(AS47Web* W, const FPlan& P, double BX, double BY)
 {
  const FVector O = W->Obj(TEXT("world.town.group")).WorldPosition();
  return O.Y + S47RoadTerrain::SurfaceY(P.Root.X + BX - O.X, P.Root.Z - BY - O.Z);
 }
 FDescent DescentOf(AS47Web* W, const FPlan& P, const FLink& L)
 {
  FDescent Out;
  const FDoor* Dr = P.Door(L.Door);
  Out.Top = P.Root.Y + (Dr ? Dr->Floor : 0);
  Out.bAxisX = L.Dir.EndsWith(TEXT("x"));
  const double Sign = L.Dir.StartsWith(TEXT("-")) ? -1 : 1;
  const double Edge = Out.bAxisX ? (Sign > 0 ? L.Top.X1 : L.Top.X0) : (Sign > 0 ? L.Top.Y1 : L.Top.Y0);
  const double Mid = Out.bAxisX ? (L.Top.Y0 + L.Top.Y1) / 2 : (L.Top.X0 + L.Top.X1) / 2;
  const auto Ground = [&](double Along) { return Out.bAxisX ? GroundAt(W, P, Edge + Sign * Along, Mid) : GroundAt(W, P, Mid, Edge + Sign * Along); };
  // The ground is measured at the foot, and the foot is where the steps end: twice round settles it.
  double G = Ground(1.0), Run = 0;
  for (int32 Pass = 0; Pass < 2; ++Pass)
  {
   const double Drop = FMath::Abs(Out.Top - G);
   Out.Steps = Drop < .05 ? 0 : FMath::Clamp(FMath::CeilToInt32(Drop / .17), 1, 40);
   Run = L.bRamp ? FMath::Max(L.Run, Drop / .12) : Out.Steps * .30;
   G = Ground(Run + .3);
  }
  Out.Ground = G; Out.Run = FMath::Abs(Out.Top - G) < .05 ? 0 : Run; Out.bDown = G <= Out.Top;
  const double A = Edge, B = Edge + Sign * FMath::Max(Out.Run, .01), H = L.Width / 2;
  Out.R = Out.bAxisX ? FBox4{ FMath::Min(A, B), FMath::Max(A, B), Mid - H, Mid + H } : FBox4{ Mid - H, Mid + H, FMath::Min(A, B), FMath::Max(A, B) };
  return Out;
 }

 void AddFloor(FBuilt& B, const FBox4& R, double Za, double Zb, bool bAxisX)
 {
  const FPlan& P = B.Plan;
  FFloorRt F;
  F.MinX = P.Root.X + R.X0; F.MaxX = P.Root.X + R.X1; F.MinZ = P.Root.Z - R.Y1; F.MaxZ = P.Root.Z - R.Y0;
  // Along x the frame and the world run the same way; along y the world's z runs the other way: the low end of z is the high end of y.
  F.bAxisZ = !bAxisX;
  F.Y0 = P.Root.Y + (bAxisX ? Za : Zb); F.Y1 = P.Root.Y + (bAxisX ? Zb : Za);
  B.Floors.Add(F);
 }

 UStaticMeshComponent* Cube(AS47Web* W, USceneComponent* Parent, int32 ParentNode, UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& AtThree, const FVector& SizeThree, const FString& Name, double PitchDeg = 0, bool bAxisX = true)
 {
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
  C->SetupAttachment(Parent); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetMaterial(0, Mat);
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
  C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(AtThree));
  // (three x, y up, z) is Unreal (x, z, y): a slope along x pitches, along z rolls.
  C->SetWorldRotation(bAxisX ? FRotator(PitchDeg, 0, 0) : FRotator(0, 0, PitchDeg));
  C->SetWorldScale3D(FVector(SizeThree.X, SizeThree.Z, SizeThree.Y));
  W->AdoptNode(C, ParentNode, Name);
  return C;
 }

 void PoseDoor(const FPlan& P, FDoorRt& Dr)
 {
  const FDoor& Pd = P.Doors[Dr.Plan];
  for (int32 I = 0; I < Dr.Leaves.Num(); ++I)
   if (UStaticMeshComponent* C = Dr.Leaves[I].Get())
   {
    const FDoorLeaf& L = Pd.Leaves[I];
    C->SetWorldLocation(S47Three::ToUE(P.World(L.HX, L.HY, Pd.Floor)));
    // The contract's swing turns counter-clockwise seen from above in its frame (y north); Unreal's y runs south: the yaw is the other way.
    C->SetWorldRotation(FRotator(0, -L.Swing * Dr.K, 0));
   }
 }
 FString DoorCollider(const FBuilt& B, const FDoor& Dr) { return Dr.Use.IsEmpty() ? FString::Printf(TEXT("access:door:%s:%s"), B.Plan.D->Access, *Dr.Id) : FString(TEXT("access:door:")) + B.Plan.D->Access; }
 void SyncDoor(FBuilt& B, FDoorRt& Dr)
 {
  Dr.K = Dr.bOpen ? 1 : 0;
  PoseDoor(B.Plan, Dr);
  if (!Main.IsValid() || !Main->Web) return;
  const FString Id = DoorCollider(B, B.Plan.Doors[Dr.Plan]);
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) for (FS47Rect& C : Main->Web->CollidersMutable(Area)) if (C.Id == Id) C.bEnabled = !Dr.bOpen;
 }
 // Outside its hours a house with a closed_entry is locked from outside at every other exterior door. From inside every door opens
 // (nobody is ever locked in: the building rule), and the closed_entry door always does.
 bool Locked(const FBuilt& B, const FDoor& Dr)
 {
  const FPlan& P = B.Plan;
  if (B.bOpenNow || !B.bHoursKnown || !Dr.bExterior || Dr.Leaves.IsEmpty() || P.ClosedEntry.IsEmpty() || Dr.Id == P.ClosedEntry) return false;
  const US47Main* M = Main.Get();
  return !(M && M->Player && P.Foot.In(M->Player->Pos.X - P.Root.X, P.Root.Z - M->Player->Pos.Z));
 }
 // One of this module's own doors used (not the main one: that is S47CalicheAccess's).
 void UseOwnDoor(const FString& Building, int32 Index)
 {
  FBuilt* B = FindOn(Building);
  US47Main* M = Main.Get();
  if (!B || !M || !B->Doors.IsValidIndex(Index)) return;
  FDoorRt& Dr = B->Doors[Index];
  if (!Dr.bOpen && Locked(*B, B->Plan.Doors[Dr.Plan])) { if (M->UI) M->UI->Toast(TEXT("Locked."), 3); return; }
  // Ordinary close only: never shut the blocker round the one standing in the doorway (as S47CalicheAccess::UseDoor).
  if (Dr.bOpen && M->Player && M->World && M->Web && !M->World->bDriving)
  {
   const AS47Walker* Pl = M->Player.Get(); const double R = Pl->Radius, E = 1e-8;
   const FString Id = DoorCollider(*B, B->Plan.Doors[Dr.Plan]);
   for (const FS47Rect& C : M->Web->CollidersMutable(M->World->Area))
    if (C.Id == Id && Pl->Pos.X + R > C.MinX + E && Pl->Pos.X - R < C.MaxX - E && Pl->Pos.Z + R > C.MinZ + E && Pl->Pos.Z - R < C.MaxZ - E)
    { if (M->UI) M->UI->Toast(TEXT("Step clear of the doorway before closing it."), 3); return; }
  }
  Dr.bOpen = !Dr.bOpen; SyncDoor(*B, Dr);
  M->RequestAutosave(false);
  if (M->Audio) M->Audio->Sfx(M->Audio->Or(TEXT("door_latch"), TEXT("switch")), FS47Sound());
 }

 // The building's floors handed to the walker (AS47Props: asked first, the one not more than a metre over the feet).
 void LayFloors(const FBuilt& B)
 {
  const FString Tag = FString(TEXT("remodel:")) + B.Plan.Id;
  AS47Props::RemoveFloors(Tag);
  for (int32 I = B.Floors.Num() - 1; I >= 0; --I) { const FFloorRt& F = B.Floors[I]; AS47Props::AddFloor(F.MinX, F.MaxX, F.MinZ, F.MaxZ, F.Y0, F.Y1, F.bAxisZ ? TEXT("z") : TEXT("x"), true, Tag); }
 }
 // The old station's props out of the world (once; again only if S47Props has placed them anew).
 void RetireOld(FBuilt& B)
 {
  if (B.Plan.Id != TEXT("radio")) return;
  B.Hidden.Reset();
  for (const TCHAR* Prop : { TEXT("radioStationShell"), TEXT("radioStationInterior"), TEXT("radioStationGlass"), TEXT("radioStationDoor") })
  {
   AS47Props::RetireProp(Prop);
   if (UStaticMeshComponent* Old = AS47Props::PlacedMesh(Prop)) B.Hidden.Add(Old);
  }
 }

 // Old walk boxes of the lot: the old solid building, its stoop, whatever of the old town stood inside the new footprint.
 int32 ClearOld(AS47Web* W, const FPlan& P)
 {
  const FDecided& D = *P.D;
  const double X0 = FMath::Min(D.OldX0, P.Root.X + P.Foot.X0) - .3, X1 = FMath::Max(D.OldX1, P.Root.X + P.Foot.X1) + .3;
  const double Z0 = FMath::Min(D.OldZ0, P.Root.Z - P.Foot.Y1) - .3, Z1 = FMath::Max(D.OldZ1, P.Root.Z - P.Foot.Y0) + .3;
  // The old street door's stoop and blockers, exactly as S47CalicheAccess takes them out for the old room: across the old door's
  // middle, within 1.1 m behind and 3.5 m in front of the old front wall, no longer than the old door's own rule. Nothing else in
  // front of the facade is touched (benches, lamps, parked cars, whatever does not lie across where the old door was).
  const double OldFront = D.Front > 0 ? D.OldX1 : D.OldX0;
  int32 Gone = 0;
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") })
   for (FS47Rect& C : W->CollidersMutable(Area))
   {
    if (!C.bEnabled || C.Id == TEXT("truck") || C.Id == TEXT("personalCar") || C.Id.StartsWith(TEXT("newhomes:")) || C.Id.StartsWith(TEXT("access:")) || C.Id.StartsWith(TEXT("remodel:")) || C.Id.StartsWith(TEXT("prop:")) || C.Id.StartsWith(TEXT("door:"))) continue;
    const bool bInside = C.MinX >= X0 && C.MaxX <= X1 && C.MinZ >= Z0 && C.MaxZ <= Z1;
    const bool bStoop = D.OldDoorW > 0 && C.MinZ < D.OldDoorZ && C.MaxZ > D.OldDoorZ && C.MaxZ - C.MinZ < FMath::Max(D.OldDoorW + 1.2, 12.)
     && (D.Front > 0 ? C.MinX > OldFront - 1.1 && C.MaxX < OldFront + 3.5 : C.MaxX < OldFront + 1.1 && C.MinX > OldFront - 3.5);
    if (!bInside && !bStoop) continue;
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: old walk box %s taken out (%s, x %.2f to %.2f, z %.2f to %.2f)"), D.Id, C.Id.IsEmpty() ? TEXT("(unnamed)") : *C.Id, Area, C.MinX, C.MaxX, C.MinZ, C.MaxZ);
    Park(C); ++Gone;
   }
  return Gone;
 }

 bool Stand(US47Main* M, FBuilt& B)
 {
  AS47Web* W = M->Web;
  const FPlan& P = B.Plan;
  const int32 Parent = W->Handle(TEXT("world.town.group"));
  const FS47WebNode* PN = W->Node(Parent);
  USceneComponent* ParentComp = PN ? PN->Comp.Get() : nullptr;
  if (!ParentComp) { B.Why = TEXT("no town group in this world"); return false; }
  // Every part first: one that does not load leaves the old building standing, whole.
  TMap<FString, UStaticMesh*> Meshes;
  for (const FPart& Pt : P.Parts)
  {
   UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath(P, Pt.Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
   if (!Mesh) { B.Why = FString::Printf(TEXT("part %s is not imported (%s)"), *Pt.Name, *MeshPath(P, Pt.Name)); return false; }
   Meshes.Add(Pt.Name, Mesh);
  }
  // (a leaf that names no listed part would be a door one cannot see: the contract's rules refuse it, and so does this)
  for (const FDoor& Dr : P.Doors) for (const FDoorLeaf& L : Dr.Leaves) if (!Meshes.Contains(L.Part)) { B.Why = FString::Printf(TEXT("door %s: its leaf %s is not one of the parts"), *Dr.Id, *L.Part); return false; }
  UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
  UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));

  // ---- what was there
  RetireOld(B);
  if (P.Id == TEXT("radio"))
  {
   // The old studio's photograph stood against the old rear wall, now the middle of the equipment room.
   for (const FString& Path : W->PathsUnder(TEXT("world.town.runtime.panels.studio."))) { FS47Obj O = W->Obj(Path); if (O) { O.SetVisible(false); B.HiddenObjs.Add(O); } }
   // The buzzer's dialogue stays; it goes where the new jamb has it.
   if (const FAnchor* A = P.Anchors.FindByPredicate([](const FAnchor& K) { return K.Id == TEXT("buzzer"); }))
   {
    FS47Obj Buzzer = W->Obj(TEXT("world.town.proxies.amDoor"));
    if (Buzzer) { FVector At = Buzzer.Position(); At.X += P.World(A->At.X, A->At.Y, 0).X - Buzzer.WorldPosition().X; At.Z += P.World(A->At.X, A->At.Y, 0).Z - Buzzer.WorldPosition().Z; Buzzer.SetPosition(At); }
   }
  }
  const int32 Gone = ClearOld(W, P);

  // ---- the parts
  TMap<FString, UStaticMeshComponent*> Comps;
  for (const FPart& Pt : P.Parts)
  {
   if (Pt.Role == TEXT("door") || Pt.Role == TEXT("ground")) continue;
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
   C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes[Pt.Name]);
   const bool bGlass = Pt.Role == TEXT("glass"), bSeen = !bGlass && Pt.Role != TEXT("fixtures");
   C->SetCollisionEnabled(bSeen ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_Visibility, bSeen ? ECR_Block : ECR_Ignore); C->SetCastShadow(!bGlass);
   C->RegisterComponent(); C->SetWorldLocation(S47Three::ToUE(P.Root));
   W->AdoptNode(C, Parent, TEXT("town-remodel:") + Pt.Name);
   Comps.Add(Pt.Name, C);
  }
  for (const FGlow& G : P.Glows)
   if (UStaticMeshComponent* C = Comps.FindRef(G.Part))
   {
    const int32 Slot = C->GetMaterialIndex(FName(*G.Slot));
    UMaterialInterface* Mat = Slot != INDEX_NONE ? C->GetMaterial(Slot) : nullptr;
    FLinearColor Base = FLinearColor::Black;
    if (!Mat || !Mat->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")), Base)) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s: glow %s/%s has no EmissiveFactor; left as imported"), *P.Id, *G.Part, *G.Slot); continue; }
    if (UMaterialInstanceDynamic* Mid = C->CreateDynamicMaterialInstance(Slot)) B.Glows.Add({ G.Group, Mid, Base });
   }

  // ---- the walk: walls, furniture, doors
  const FString Tag = FString(TEXT("remodel:")) + P.Id;
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") })
  {
   TArray<FS47Rect>& Cs = W->CollidersMutable(Area);
   for (const FWall& Wl : P.Walls) Cs.Add(WalkRect(P, Wl.R, Wl.Z0, Wl.Z1, Tag + TEXT(":wall:") + Wl.Id));
   for (const FFurniture& Fu : P.Furniture) if (!Fu.bSeat) Cs.Add(WalkRect(P, Fu.R, Fu.Floor - .4, Fu.Floor + .9, Tag + TEXT(":furniture:") + Fu.Id));
   for (const FDoor& Dr : P.Doors)
    if (!Dr.Leaves.IsEmpty() || Dr.Locked())
    {
     FBox4 R = Dr.Blocker();
     (Dr.bAxisX ? R.X0 : R.Y0) += .04; (Dr.bAxisX ? R.X1 : R.Y1) -= .04;
     Cs.Add(WalkRect(P, R, Dr.Floor - .4, Dr.Floor + .9, DoorCollider(B, Dr)));
    }
   TArray<FS47Rect>& Zs = W->ZonesMutable(Area);
   Zs.Add(Zone(P, P.Foot, Tag + TEXT(":zone")));
   for (const FDoor& Dr : P.Doors) if (Dr.bExterior) Zs.Add(Zone(P, Dr.Passage(1.5).Grown(.4), Tag + TEXT(":zone:") + Dr.Id));
   for (const FPlatform& Pl : P.Platforms) Zs.Add(Zone(P, Pl.R.Grown(WalkR), Tag + TEXT(":zone:") + Pl.Id));
  }

  // ---- the floors, low to high (the highest is asked first)
  // (a room's floor reaches a hand into its walls: no sliver without a floor between a room and its door openings)
  for (const FRoom& R : P.Rooms) AddFloor(B, R.R.Grown(.2), R.Floor, R.Floor, true);
  for (const FDoor& Dr : P.Doors) AddFloor(B, Dr.Passage(), Dr.Floor, Dr.Floor, true);
  for (const FPlatform& Pl : P.Platforms) AddFloor(B, Pl.R.Grown(WalkR), Pl.Z, Pl.Z, true);
  for (const FFlight& Fl : P.Flights) AddFloor(B, Fl.R, Fl.Za, Fl.Zb, Fl.bAxisX);
  for (const FLanding& La : P.Landings) AddFloor(B, La.R, La.Z, La.Z, true);
  B.Truck.Add(FS47Obstacle::Box(P.Root.X + P.Foot.X0, P.Root.X + P.Foot.X1, P.Root.Z - P.Foot.Y1, P.Root.Z - P.Foot.Y0));
  for (const FPlatform& Pl : P.Platforms) B.Truck.Add(FS47Obstacle::Box(P.Root.X + Pl.R.X0, P.Root.X + Pl.R.X1, P.Root.Z - Pl.R.Y1, P.Root.Z - Pl.R.Y0));

  // ---- down to the ground at each link: steps or a ramp of the measured height
  UMaterialInstanceDynamic* Stone = nullptr;
  if (CubeMesh && Lit) { Stone = UMaterialInstanceDynamic::Create(Lit, W); Stone->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(0x777366)); Stone->SetScalarParameterValue(TEXT("Roughness"), .95f); }
  for (const FLink& L : P.Links)
  {
   const FDescent Ds = DescentOf(W, P, L);
   const double TopZ = Ds.Top - P.Root.Y, GroundZ = Ds.Ground - P.Root.Y;
   const bool bPlus = !L.Dir.StartsWith(TEXT("-"));
   // Out past the foot onto the land, so the walk's zone hands over to the open ground.
   FBox4 Reach = Ds.R;
   (Ds.bAxisX ? (bPlus ? Reach.X1 : Reach.X0) : (bPlus ? Reach.Y1 : Reach.Y0)) += bPlus ? 1.2 : -1.2;
   (Ds.bAxisX ? (bPlus ? Reach.X0 : Reach.X1) : (bPlus ? Reach.Y0 : Reach.Y1)) += bPlus ? -.9 : .9;
   for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) W->ZonesMutable(Area).Add(Zone(P, Reach.Grown(.1), Tag + TEXT(":zone:") + L.Id));
   AddFloor(B, L.Top.Grown(WalkR), TopZ, TopZ, true);
   if (Ds.Run <= 0) continue;
   if (!Ds.bDown) UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s: the ground at %s is %.2f m OVER the floor; the door is below the land there"), *P.Id, *L.Id, Ds.Ground - Ds.Top);
   // The slope the feet take: from the slab's height at the edge to the ground's at the foot.
   AddFloor(B, Ds.R, bPlus ? TopZ : GroundZ, bPlus ? GroundZ : TopZ, Ds.bAxisX);
   B.Truck.Add(FS47Obstacle::Box(P.Root.X + Ds.R.X0, P.Root.X + Ds.R.X1, P.Root.Z - Ds.R.Y1, P.Root.Z - Ds.R.Y0));
   if (!Stone) continue;
   const double MidX = (Ds.R.X0 + Ds.R.X1) / 2, MidY = (Ds.R.Y0 + Ds.R.Y1) / 2;
   if (L.bRamp)
   {
    const double Len = FMath::Sqrt(Ds.Run * Ds.Run + FMath::Square(TopZ - GroundZ));
    // (the slab's own yaw-free slope: its pitch is the fall along the frame's axis as Unreal sees it)
    // Unreal: a positive pitch lifts the +x end, a positive roll lowers the +y end, and the frame's +y is Unreal's -y.
    const double Fall = FMath::RadiansToDegrees(FMath::Atan2(GroundZ - TopZ, Ds.Run)) * (bPlus ? 1 : -1);
    Cube(W, ParentComp, Parent, CubeMesh, Stone, P.World(MidX, MidY, (TopZ + GroundZ) / 2 - .06), Ds.bAxisX ? FVector(Len, .12, L.Width) : FVector(L.Width, .12, Len), TEXT("town-remodel:ramp:") + P.Id + TEXT(":") + L.Id, Fall, Ds.bAxisX);
   }
   else
   {
    const double Tread = Ds.Run / Ds.Steps;
    for (int32 K = 1; K <= Ds.Steps; ++K)
    {
     const double Top = FMath::Lerp(TopZ, GroundZ, double(K) / Ds.Steps), Bottom = FMath::Min(FMath::Min(TopZ, GroundZ) - .25, Top - .2);
     const double Along = (K - .5) * Tread * (bPlus ? 1 : -1);
     const double Edge = Ds.bAxisX ? (bPlus ? Ds.R.X0 : Ds.R.X1) : (bPlus ? Ds.R.Y0 : Ds.R.Y1);
     const FVector At = Ds.bAxisX ? P.World(Edge + Along, MidY, (Top + Bottom) / 2) : P.World(MidX, Edge + Along, (Top + Bottom) / 2);
     Cube(W, ParentComp, Parent, CubeMesh, Stone, At, Ds.bAxisX ? FVector(Tread, Top - Bottom, L.Width) : FVector(L.Width, Top - Bottom, Tread), TEXT("town-remodel:step:") + P.Id + TEXT(":") + L.Id);
    }
   }
  }
  // Highest first, and before every floor a prop laid down (the old station's lobby among them).
  B.Floors.StableSort([](const FFloorRt& X, const FFloorRt& Y) { return FMath::Max(X.Y0, X.Y1) > FMath::Max(Y.Y0, Y.Y1); });
  LayFloors(B);

  // ---- what stands on the ground beside it: each seated on the land where it is, with what it holds of the walk and the truck
  for (const FGroundProp& G : P.Ground)
  {
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
   C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes.FindRef(G.Part));
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
   C->RegisterComponent();
   // (the lowest of its corners, so nothing of it hangs in the air; its own foot is modelled a hand deep)
   double Y = GroundAt(W, P, G.X, G.Y);
   if (G.bRect) for (const double CX : { G.R.X0, G.R.X1 }) for (const double CY : { G.R.Y0, G.R.Y1 }) Y = FMath::Min(Y, GroundAt(W, P, CX, CY));
   C->SetWorldLocation(S47Three::ToUE(FVector(P.Root.X + G.X, Y, P.Root.Z - G.Y))); C->SetWorldRotation(FRotator(0, -G.Yaw, 0));
   W->AdoptNode(C, Parent, TEXT("town-remodel:ground:") + P.Id + TEXT(":") + G.Id);
   if (!G.bRect) continue;
   for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) W->CollidersMutable(Area).Add(WalkRect(P, G.R, -1e9 - P.Root.Y, 1e9 - P.Root.Y, Tag + TEXT(":ground:") + G.Id));
   B.Truck.Add(FS47Obstacle::Box(P.Root.X + G.R.X0, P.Root.X + G.R.X1, P.Root.Z - G.R.Y1, P.Root.Z - G.R.Y0));
  }

  // ---- the doors
  for (int32 I = 0; I < P.Doors.Num(); ++I)
  {
   const FDoor& Pd = P.Doors[I];
   FDoorRt Dr; Dr.Plan = I; Dr.bOpen = Pd.Start == TEXT("open") || (Pd.Leaves.IsEmpty() && !Pd.Locked());
   for (const FDoorLeaf& L : Pd.Leaves)
   {
    UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
    C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes.FindRef(L.Part));
    C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
    C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
    C->RegisterComponent();
    const int32 Node = W->AdoptNode(C, Parent, TEXT("town-remodel:") + L.Part);
    if (Dr.Node < 0) Dr.Node = Node;
    Dr.Leaves.Add(C);
   }
   if (!Pd.Use.IsEmpty()) B.Main = B.Doors.Num();
   else if (Dr.Node >= 0 && !Pd.Locked() && M->Inter)
   {
    FS47Interactable It; It.Id = FString::Printf(TEXT("remodel:%s:%s"), *P.Id, *Pd.Id); It.Object = FS47Obj(W, Dr.Node); It.Range = 2.7;
    const FString Building = P.Id; const int32 Index = B.Doors.Num();
    It.Label = [Building, Index] { const FBuilt* K = FindOn(Building); if (!K || !K->Doors.IsValidIndex(Index)) return FString(); return K->Doors[Index].bOpen ? FString(TEXT("Close door")) : Locked(*K, K->Plan.Doors[K->Doors[Index].Plan]) ? FString(TEXT("Locked")) : FString(TEXT("Open door")); };
    It.Use = [Building, Index] { UseOwnDoor(Building, Index); };
    M->Inter->Add(It);
   }
   B.Doors.Add(Dr);
  }
  for (FDoorRt& Dr : B.Doors) SyncDoor(B, Dr);

  // ---- the lights
  for (int32 I = 0; I < P.Lights.Num(); ++I)
  {
   const FLight& L = P.Lights[I];
   ULocalLightComponent* C = nullptr;
   if (L.Type == TEXT("spot")) { USpotLightComponent* S = NewObject<USpotLightComponent>(W); S->SetOuterConeAngle(42); S->SetInnerConeAngle(24); C = S; }
   else if (L.Type == TEXT("rect") || L.Type == TEXT("tube")) { URectLightComponent* R = NewObject<URectLightComponent>(W); R->SetSourceWidth(L.Type == TEXT("tube") ? 120.f : 60.f); R->SetSourceHeight(L.Type == TEXT("tube") ? 10.f : 30.f); R->SetBarnDoorAngle(88); C = R; }
   else C = NewObject<UPointLightComponent>(W);
   C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetIntensityUnits(ELightUnits::Lumens);
   C->SetIntensity(0); C->SetLightColor(L.Color); C->SetAttenuationRadius(float(L.Reach * 100)); C->SetCastShadows(L.bShadow);
   C->RegisterComponent();
   // (a fixture's glowing face is the point given: the light hangs a hand under it so the fixture does not shadow its own room)
   C->SetWorldLocation(S47Three::ToUE(P.World(L.At.X, L.At.Y, L.At.Z - .08)));
   if (L.Type != TEXT("point"))
   {
    const FVector Aim = L.bAim ? P.World(L.Aim.X, L.Aim.Y, L.Aim.Z) : P.World(L.At.X, L.At.Y, L.At.Z - 1);
    C->SetWorldRotation((S47Three::ToUE(Aim) - C->GetComponentLocation()).Rotation());
   }
   B.Lights.Add({ I, C });
  }
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s ON (contract %s): %d parts, %d rooms, %d walls, %d furniture, %d doors, %d floors, %d lights, %d glows; %d old walk boxes taken out"),
   *P.Id, *P.Revision, P.Parts.Num(), P.Rooms.Num(), P.Walls.Num(), P.Furniture.Num(), P.Doors.Num(), B.Floors.Num(), B.Lights.Num(), B.Glows.Num(), Gone);
  return true;
 }

 // How lit one switch group is now: business hours, the dark, the town's power and whether anyone is in.
 // Whether Earl's show is on the air now: the town's day when it runs (S47TownDay::Present: his own plan, midnight to four), else
 // the Night Line's hours, exactly as FS47TripoNpcs seats him.
 bool OnAirNow()
 {
  const US47Main* M = Main.Get();
  bool bOn = M && M->Story && S47Timeline::EarlOnDuty(M->Story->Clock());
  if (bool bDay = false; S47TownDay::Present(TEXT("earl"), bDay)) bOn = bDay;
  return bOn;
 }
 double LevelOf(const FBuilt& B, const FString& On, bool bInside, double Hour, double Dark)
 {
  const FPlan& P = B.Plan;
  const bool bOpen = B.bOpenNow;
  double K = On == TEXT("always") ? 1 : On == TEXT("open") ? (bOpen ? 1 : 0) : On == TEXT("night") ? Dark : On == TEXT("sign") ? (bOpen || !P.bSignToClosing ? Dark : 0) : On == TEXT("show") ? (bOpen ? (bInside ? .25 : 1) : 0) : On == TEXT("onair") ? (OnAirNow() ? 1 : 0) : 0;
  // The room's lamp switch in S47CalicheAccess: the town's power (a blackout, a flicker) and, inside, whether anyone is in (NPC-DAY).
  if (bInside) K *= S47CalicheAccess::LampLevel(P.D->Access);
  return K;
 }
 void ApplyLights(US47Main* M, FBuilt& B)
 {
  const double Hour = M->Story ? FMath::Fmod(M->Story->Clock() / 3600., 24.) : 12;
  const double Dark = M->Web ? M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1) : 1;
  TMap<FString, double> RoomK;
  for (const FLightRt& L : B.Lights)
  {
   const FLight& Pl = B.Plan.Lights[L.Plan];
   const double K = LevelOf(B, Pl.On, !Pl.Room.StartsWith(TEXT("outside")), Hour, Dark);
   RoomK.FindOrAdd(Pl.Room) = FMath::Max(RoomK.FindRef(Pl.Room), K);
   if (ULocalLightComponent* C = L.Light.Get()) { C->SetIntensity(float(Pl.Lumens * K * (Pl.Type == TEXT("rect") || Pl.Type == TEXT("tube") ? CVarTownRemodelLightRect.GetValueOnGameThread() : CVarTownRemodelLight.GetValueOnGameThread()))); C->SetVisibility(K > .001); }
  }
  for (const FGlowRt& G : B.Glows)
   if (UMaterialInstanceDynamic* Mid = G.Mid.Get())
   {
    const double K = G.Group.StartsWith(TEXT("room:")) ? RoomK.FindRef(G.Group.Mid(5), 1.) : LevelOf(B, G.Group, false, Hour, Dark);
    Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), G.Base * float(K) * CVarTownRemodelGlow.GetValueOnGameThread());
   }
 }

 TSet<FString> Asked()
 {
  TSet<FString> Out;
  if (FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelOff"))) return Out;
  FString List;
  if (!FParse::Value(FCommandLine::Get(), TEXT("S47TownRemodel="), List, false)) List = CVarTownRemodel.GetValueOnAnyThread();
  TArray<FString> Names; List.ParseIntoArray(Names, TEXT(","));
  for (FString N : Names)
  {
   N = N.TrimStartAndEnd().ToLower();
   if (N == TEXT("all") || N == TEXT("1")) for (const FString& Id : Ids()) Out.Add(Id);
   else if (Ids().Contains(N)) Out.Add(N);
  }
  return Out;
 }
}

const TArray<FString>& Ids()
{
 static const TArray<FString> Data = { TEXT("cinema"), TEXT("radio"), TEXT("feed"), TEXT("sheriff") };
 return Data;
}
bool Wanted(const FString& Id) { const FDecided* D = Decided(Id); return D && Asked().Contains(D->Id); }
bool On(const FString& Id) { return FindOn(Id) != nullptr; }
bool InitDone(const AS47Web* Web) { return Web && InitFor.Get() == Web; }

bool Held(double X, double Z, double Pad, FString* Which)
{
 for (const auto& Pair : Built)
 {
  const FPlan& P = Pair.Value.Plan;
  if (!Pair.Value.bOn || !P.Foot.Grown(3).In(X - P.Root.X, P.Root.Z - Z)) continue;
  if (P.HeldAt(X - P.Root.X, P.Root.Z - Z, 0, Pad, Which)) { if (Which) *Which = P.Id + TEXT("'s ") + *Which; return true; }
 }
 return false;
}

bool MainDoorAt(const FString& Building, double& X, double& Z)
{
 const FBuilt* B = FindOn(Building);
 const FDoor* Dr = B ? B->Plan.MainDoor() : nullptr;
 if (!Dr) return false;
 X = B->Plan.Root.X + Dr->X; Z = B->Plan.Root.Z - Dr->Y;
 return true;
}

void Init(US47Main* M)
{
 Main = M; Built.Reset(); TruckFor = nullptr; LastDark = -2.f; LastHour = -1; LastLamp = -1;
 InitFor = M ? M->Web.Get() : nullptr;
 for (const FString& Id : Ids()) AS47Props::RemoveFloors(TEXT("remodel:") + Id);
 if (!M || !M->Web || !M->Inter) return;
 const bool bForce = FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelForce"));
 for (const FString& Id : Asked())
 {
  FBuilt& B = Built.Add(Id);
  bool bMissing = false;
  TArray<FString> Fails;
  if (!B.Plan.Load(Id, B.Why, bMissing, bForce)) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s asked for, the old building stays: %s"), *Id, *B.Why); continue; }
  B.Plan.Check(Fails);
  for (const FString& F : Fails) UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s contract %s: %s"), *Id, *B.Plan.Revision, *F);
  if (!Fails.IsEmpty() && (!bForce || !B.Plan.MainDoor()))
  { B.Why = FString::Printf(TEXT("its contract fails %d rules (the first: %s)"), Fails.Num(), *Fails[0]); UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s asked for, the old building stays: %s"), *Id, *B.Why); continue; }
  B.bOn = Stand(M, B);
  if (!B.bOn) UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s asked for, the old building stays: %s"), *Id, *B.Why);
 }
 S47TownDay::Reseat();
}

void Update(US47Main* M)
{
 if (!M || !M->Web || Built.IsEmpty()) return;
 bool bAny = false;
 for (auto& Pair : Built)
 {
  FBuilt& B = Pair.Value;
  if (!B.bOn) continue;
  bAny = true;
  // (the old studio's photograph is shown and hidden by the town's own night: kept out each frame; a handful of nodes)
  for (FS47Obj& O : B.HiddenObjs) if (O) O.SetVisible(false);
  // S47Props placed anew after this building stood (AS47Props::Build empties its floors and places the old station again): it
  // should not happen without S47CalicheAccess::Init coming after, and if it does it is said loudly and put right.
  bool bLost = !B.Floors.IsEmpty() && AS47Props::FloorCount(FString(TEXT("remodel:")) + B.Plan.Id) == 0;
  for (const TWeakObjectPtr<UPrimitiveComponent>& Old : B.Hidden) bLost |= !Old.IsValid();
  if (bLost)
  {
   UE_LOG(LogS47TownRemodel, Error, TEXT("S47: town remodel %s: the props were built again after it stood (its floors or the old station's retirement were lost); laid down again"), *B.Plan.Id);
   LayFloors(B); RetireOld(B);
  }
 }
 if (!bAny) return;
 // The truck: the old building's box becomes the new footprint, once the road's leg is made, and again for a new one.
 if (M->World)
  if (IS47DriveArea* Area = M->World->LegArea(TEXT("road")); Area && Area != TruckFor)
  {
   for (auto& Pair : Built)
   {
    const FBuilt& B = Pair.Value;
    if (!B.bOn) continue;
    const FDecided& D = *B.Plan.D;
    for (FS47Obstacle& O : Area->Obstacles)
     if (!O.bCircle && O.MaxX - O.MinX > 4 && O.MaxZ - O.MinZ > 4 && O.MinX >= D.OldX0 - 1.5 && O.MaxX <= D.OldX1 + 1.5 && O.MinZ >= D.OldZ0 - 1.5 && O.MaxZ <= D.OldZ1 + 1.5)
     { O.MinX = O.MinZ = 1e9; O.MaxX = O.MaxZ = 1e9 + 1; }
    for (const FS47Obstacle& Mine : B.Truck)
     if (!Area->Obstacles.ContainsByPredicate([&Mine](const FS47Obstacle& O) { return !O.bCircle && FMath::IsNearlyEqual(O.MinX, Mine.MinX, 1e-6) && FMath::IsNearlyEqual(O.MaxX, Mine.MaxX, 1e-6) && FMath::IsNearlyEqual(O.MinZ, Mine.MinZ, 1e-6) && FMath::IsNearlyEqual(O.MaxZ, Mine.MaxZ, 1e-6); }))
      Area->Obstacles.Add(Mine);
   }
   TruckFor = Area;
  }
 // The hours: at closing the exterior doors are shut (not in the face of one standing in them), at opening those the contract starts
 // open are opened. The first time round only a closed house is put so (an open one keeps what the save had).
 {
  const double H = M->Story ? FMath::Fmod(M->Story->Clock() / 3600., 24.) : 12;
  const int32 WeekDay = M->Freeform ? int32(M->Freeform->Date().GetDayOfWeek()) : 0;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   const FPlan& P = B.Plan;
   const bool bHour = P.Open1 - P.Open0 >= 24 || (P.Open0 <= P.Open1 ? H >= P.Open0 && H < P.Open1 : H >= P.Open0 || H < P.Open1);
   // (1420 AM on the air at night is not open for business: its office lights stay out and E1 stays shut; it has no closed_entry, so nothing locks)
   // (-S47TownRemodelOpen: every house open whatever the day and hour: the picture tour of a house that is mostly shut, the Plaza)
   static const bool bForceOpen = FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelOpen"));
   const bool bNow = bForceOpen || (bHour && (P.OpenDays.IsEmpty() || P.OpenDays.Contains(WeekDay)));
   if (B.bHoursKnown && bNow == B.bOpenNow) continue;
   const bool bFirst = !B.bHoursKnown;
   B.bHoursKnown = true; B.bOpenNow = bNow; LastHour = -1;
   if (bFirst && bNow) continue;
   for (int32 I = 0; I < B.Doors.Num(); ++I)
   {
    FDoorRt& Dr = B.Doors[I];
    const FDoor& Pd = P.Doors[Dr.Plan];
    if (!Pd.bExterior || Dr.Leaves.IsEmpty() || Pd.Locked()) continue;
    const bool bWant = bNow && Pd.Start == TEXT("open");
    if (!bNow && M->Player && FVector2D::Distance(FVector2D(M->Player->Pos.X, M->Player->Pos.Z), FVector2D(P.Root.X + Pd.X, P.Root.Z - Pd.Y)) < 2.5) continue;
    if (bNow && !bWant) continue; // (opening time opens only what starts open)
    if (I == B.Main) { if (S47CalicheAccess::IsOpen(P.D->Access) != bWant) { S47CalicheAccess::SetOpenQuietly(P.D->Access, bWant); PoseMainDoor(P.D->Access, bWant ? 1 : 0); } }
    else if (Dr.bOpen != bWant) { Dr.bOpen = bWant; SyncDoor(B, Dr); }
   }
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s is %s now (hour %.2f, weekday %d)%s"), *P.Id, bNow ? TEXT("open") : TEXT("closed"), H, WeekDay, !bNow && !P.ClosedEntry.IsEmpty() ? *(TEXT("; locked from outside but at ") + P.ClosedEntry) : TEXT(""));
  }
 }
 // The lights: when the hour, the dark or the town's power has moved.
 const float Dark = M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1);
 const double Hour = M->Story ? FMath::Fmod(M->Story->Clock() / 3600., 24.) : 12;
 double Lamp = 0; for (const auto& Pair : Built) if (Pair.Value.bOn) Lamp += S47CalicheAccess::LampLevel(Pair.Value.Plan.D->Access);
 const bool bAir = OnAirNow();
 if (Dark == LastDark && FMath::Abs(Hour - LastHour) < 1. / 60 && Lamp == LastLamp && bAir == bLastAir) return;
 LastDark = Dark; LastHour = Hour; LastLamp = Lamp; bLastAir = bAir;
 for (auto& Pair : Built) if (Pair.Value.bOn) ApplyLights(M, Pair.Value);
}

bool AccessRoom(const FString& AccessId, FAccessRoom& Out)
{
 const FBuilt* B = FindOn(AccessId);
 if (!B || !B->Doors.IsValidIndex(B->Main)) return false;
 const FPlan& P = B->Plan;
 const FDoor& Dr = P.Doors[B->Doors[B->Main].Plan];
 Out.Id = P.D->Access; Out.Use = P.D->Use; Out.Root = P.Root; Out.X0 = P.Foot.X0; Out.X1 = P.Foot.X1; Out.Y0 = P.Foot.Y0; Out.Y1 = P.Foot.Y1;
 Out.Front = P.Front; Out.DoorY = Dr.Y; Out.Width = Dr.Width; Out.Height = Dr.Height; Out.bOpen = B->Doors[B->Main].bOpen; Out.DoorNode = B->Doors[B->Main].Node;
 return true;
}
FString ExtraAccessRoom() { return On(TEXT("radio")) ? FString(TEXT("Radio")) : FString(); }

bool MainDoorLocked(const FString& AccessId)
{
 const FBuilt* B = FindOn(AccessId);
 return B && B->Doors.IsValidIndex(B->Main) && Locked(*B, B->Plan.Doors[B->Doors[B->Main].Plan]);
}

bool WorldTest(US47Main* M, TArray<FString>& Lines)
{
 int32 Checks = 0, Bad = 0;
 const auto Check = [&](bool bOk, const FString& What) { ++Checks; if (!bOk) { ++Bad; Lines.Add(TEXT("FAIL town remodel test: ") + What); } };
 if (!M || !M->Player || !M->Web || !M->World) { Lines.Add(TEXT("FAIL town remodel test: no world")); return false; }
 AS47Walker* Pl = M->Player.Get();
 Check(!Asked().IsEmpty(), TEXT("no building asked for (-S47TownRemodel=)"));
 for (const FString& Id : Asked()) { const FBuilt* B = Find(Id); Check(B && B->bOn, FString::Printf(TEXT("%s asked for and does not stand: %s"), *Id, B ? *B->Why : TEXT("not read"))); }
 // The walker put down at a point of a floor: there, and on that floor.
 const auto Stands = [&](const FPlan& P, double BX, double BY, double BZ, const FString& What)
 {
  const FVector At = P.World(BX, BY, BZ);
  Pl->FloorY = At.Y; Pl->Place(At.X, At.Z, 0);
  Check(FMath::Abs(Pl->Pos.X - At.X) < .06 && FMath::Abs(Pl->Pos.Z - At.Z) < .06, FString::Printf(TEXT("%s %s: put down at %.2f %.2f the walker was pushed to %.2f %.2f (in a wall or furniture)"), *P.Id, *What, At.X, At.Z, Pl->Pos.X, Pl->Pos.Z));
  Check(FMath::Abs(Pl->FloorY - At.Y) < .03, FString::Printf(TEXT("%s %s: the floor under the feet is %.3f, the contract's is %.3f"), *P.Id, *What, Pl->FloorY, At.Y));
  Check(Pl->Walkable(Pl->Pos.X, Pl->Pos.Z), FString::Printf(TEXT("%s %s: not in a walk zone"), *P.Id, *What));
 };
 for (auto& Pair : Built)
 {
  FBuilt& B = Pair.Value;
  if (!B.bOn) continue;
  const FPlan& P = B.Plan;
  { TArray<FString> Fails; P.Check(Fails); Check(Fails.IsEmpty(), P.Id + TEXT(": the contract's own rules (every room reached from the main door, two ways out): ") + FString::Join(Fails, TEXT("; "))); }
  for (const FRoom& R : P.Rooms)
  {
   // A free point of the room: its middle, else the first clear point of a half-metre grid.
   double X = (R.R.X0 + R.R.X1) / 2, Y = (R.R.Y0 + R.R.Y1) / 2; bool bFree = !P.HeldAt(X, Y, R.Floor, .33);
   for (double GX = R.R.X0 + .5; !bFree && GX < R.R.X1 - .4; GX += .5) for (double GY = R.R.Y0 + .5; !bFree && GY < R.R.Y1 - .4; GY += .5) if (!P.HeldAt(GX, GY, R.Floor, .33)) { X = GX; Y = GY; bFree = true; }
   Check(bFree, FString::Printf(TEXT("%s room %s has no free point"), *P.Id, *R.Id));
   if (bFree) Stands(P, X, Y, R.Floor, TEXT("room ") + R.Id);
  }
  for (const FFlight& Fl : P.Flights)
   for (const double K : { .1, .3, .5, .7, .9 })
   {
    const double X = Fl.bAxisX ? FMath::Lerp(Fl.R.X0, Fl.R.X1, K) : (Fl.R.X0 + Fl.R.X1) / 2, Y = Fl.bAxisX ? (Fl.R.Y0 + Fl.R.Y1) / 2 : FMath::Lerp(Fl.R.Y0, Fl.R.Y1, K);
    Stands(P, X, Y, FMath::Lerp(Fl.Za, Fl.Zb, K), FString::Printf(TEXT("stair %s flight at %.0f%%"), *Fl.Stair, K * 100));
   }
  for (const FLanding& La : P.Landings) Stands(P, (La.R.X0 + La.R.X1) / 2, (La.R.Y0 + La.R.Y1) / 2, La.Z, TEXT("stair ") + La.Stair + TEXT(" landing"));
  // Under an upper floor the ground storey is still the ground storey: from the ground, in the middle of each upper room's rect.
  for (const FRoom& Up : P.Rooms)
   if (Up.Floor > 2)
    for (const FRoom& Under : P.Rooms)
     if (Under.Floor < .3 && Under.R.In((Up.R.X0 + Up.R.X1) / 2, (Up.R.Y0 + Up.R.Y1) / 2) && !P.HeldAt((Up.R.X0 + Up.R.X1) / 2, (Up.R.Y0 + Up.R.Y1) / 2, Under.Floor, .33))
      Stands(P, (Up.R.X0 + Up.R.X1) / 2, (Up.R.Y0 + Up.R.Y1) / 2, Under.Floor, TEXT("room ") + Under.Id + TEXT(" under ") + Up.Id);
  for (const FSpot& S : P.Spots)
  {
   const FRoom* R = P.Room(S.Room);
   if (R && !S.bSit) Stands(P, S.X, S.Y, R->Floor, (S.bNpc ? TEXT("NPC spot ") : TEXT("use spot ")) + S.Id);
  }
  // Each door with a leaf opens and shuts, its walk box with it (the player out of every doorway first).
  if (P.bStreetView) { const FVector Out = P.World(P.StreetView.X, P.StreetView.Y, 0); Pl->Place(Out.X, Out.Z, 0); }
  const auto BoxOn = [&](const FString& ColliderId) { int32 N = 0, On = 0; for (const FS47Rect& C : M->Web->CollidersMutable(M->World->Area)) if (C.Id == ColliderId) { ++N; On += C.bEnabled ? 1 : 0; } return N == 1 ? On : -1; };
  for (int32 I = 0; I < B.Doors.Num(); ++I)
  {
   FDoorRt& Dr = B.Doors[I];
   const FDoor& Pd = P.Doors[Dr.Plan];
   if (Dr.Leaves.IsEmpty() || Pd.Locked()) continue;
   const FString Box = DoorCollider(B, Pd);
   bool bAll = true;
   for (int32 Turn = 0; Turn < 2; ++Turn)
   {
    if (I == B.Main) { const bool bTo = !S47CalicheAccess::IsOpen(P.D->Access); S47CalicheAccess::SetOpenQuietly(P.D->Access, bTo); PoseMainDoor(P.D->Access, bTo ? 1 : 0); bAll &= S47CalicheAccess::IsOpen(P.D->Access) == bTo && BoxOn(Box) == (bTo ? 0 : 1); }
    else { Dr.bOpen = !Dr.bOpen; SyncDoor(B, Dr); bAll &= BoxOn(Box) == (Dr.bOpen ? 0 : 1); }
    for (const TWeakObjectPtr<UStaticMeshComponent>& Leaf : Dr.Leaves) bAll &= Leaf.IsValid() && Leaf->GetStaticMesh() != nullptr;
   }
   Check(bAll, FString::Printf(TEXT("%s door %s: opening and shutting it does not switch exactly one walk box %s, or a leaf has no mesh"), *P.Id, *Pd.Id, *Box));
  }
  Lines.Add(FString::Printf(TEXT("town remodel test: %s (contract %s): %d rooms, %d flights, %d landings, %d spots, %d doors tried"), *P.Id, *P.Revision, P.Rooms.Num(), P.Flights.Num(), P.Landings.Num(), P.Spots.Num(), B.Doors.Num()));
 }
 Lines.Add(FString::Printf(TEXT("%s town remodel test: %d checks, %d failed"), Bad ? TEXT("FAIL") : TEXT("PASS"), Checks, Bad));
 return Bad == 0;
}

void PoseMainDoor(const FString& AccessId, double K)
{
 FBuilt* B = FindOn(AccessId);
 if (!B || !B->Doors.IsValidIndex(B->Main)) return;
 FDoorRt& Dr = B->Doors[B->Main];
 Dr.K = FMath::Clamp(K, 0., 1.); Dr.bOpen = Dr.K > .5;
 PoseDoor(B->Plan, Dr);
}

TArray<FVector> PeekSpots(const FString& AccessId)
{
 TArray<FVector> Out;
 if (const FBuilt* B = FindOn(AccessId)) for (const FWindow& W : B->Plan.Windows) if (W.bPeek) Out.Add(B->Plan.World(W.PX, W.PY, 0));
 return Out;
}

bool FloorAt(double X, double Z, double RefY, double& OutY)
{
 bool bFirst = false;
 for (const auto& Pair : Built)
 {
  if (!Pair.Value.bOn) continue;
  for (const FFloorRt& F : Pair.Value.Floors)
  {
   if (X < F.MinX || X > F.MaxX || Z < F.MinZ || Z > F.MaxZ) continue;
   const double K = F.bAxisZ ? (Z - F.MinZ) / FMath::Max(F.MaxZ - F.MinZ, 1e-6) : (X - F.MinX) / FMath::Max(F.MaxX - F.MinX, 1e-6);
   const double Y = F.Y0 + (F.Y1 - F.Y0) * K;
   if (FMath::IsNaN(RefY) || Y <= RefY + 1.0) { OutY = Y; return true; }
   if (!bFirst) { OutY = Y; bFirst = true; }
  }
 }
 return bFirst;
}

bool Point(const FString& Building, const FString& PointId, FVector& Out, FVector* OutFace)
{
 const FBuilt* B = FindOn(Building);
 if (!B) return false;
 const FPlan& P = B->Plan;
 if (const FSpot* S = P.Spots.FindByPredicate([&](const FSpot& K) { return K.Id == PointId; }))
 {
  const FRoom* R = P.Room(S->Room);
  Out = P.World(S->X, S->Y, R ? R->Floor : 0);
  if (OutFace) *OutFace = P.World(S->Look.X, S->Look.Y, (R ? R->Floor : 0) + (S->bNpc ? 1.5 : S->Look.Z - (R ? R->Floor : 0)));
  return true;
 }
 if (const FAnchor* A = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == PointId; }))
 {
  Out = P.World(A->At.X, A->At.Y, A->At.Z);
  if (OutFace) *OutFace = P.World(A->At.X + A->NX, A->At.Y + A->NY, A->At.Z);
  return true;
 }
 return false;
}

bool Anchor(const FString& Building, const FString& AnchorId, FVector& OutAt, FVector& OutNormal)
{
 const FBuilt* B = FindOn(Building);
 const FAnchor* A = B ? B->Plan.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == AnchorId; }) : nullptr;
 if (!A) return false;
 OutAt = B->Plan.World(A->At.X, A->At.Y, A->At.Z);
 OutNormal = FVector(A->NX, 0, -A->NY).GetSafeNormal();
 return true;
}

namespace
{
 // The day's nodes of one building, in its frame: each side of each door, and the middle of each room where it is free.
 struct FWalkNode { FString Id, Room; double X = 0, Y = 0, Floor = 0; };
 TArray<FWalkNode> WalkNodes(const FPlan& P)
 {
  TArray<FWalkNode> Out;
  for (const FDoor& Dr : P.Doors)
  {
   // The day is walked on the ground storey only: nobody is sent up a stair (their heights come from the ground storey's floor).
   if (Dr.Locked() || FMath::Abs(Dr.Floor) > .3) continue;
   FWalkNode Two[2]; bool bInA[2];
   const FRoom* A = P.Room(Dr.RoomA); const FRoom* Bm = P.Room(Dr.RoomB);
   for (int32 S = 0; S < 2; ++S)
   {
    FWalkNode& N = Two[S]; const double Side = S ? 1. : -1.; N.Floor = Dr.Floor;
    N.X = Dr.X + (Dr.bAxisX ? 0 : Side * .75); N.Y = Dr.Y + (Dr.bAxisX ? Side * .75 : 0);
    bInA[S] = A && A->R.In(N.X, N.Y, .2);
    N.Room = bInA[S] ? Dr.RoomA : Bm && Bm->R.In(N.X, N.Y, .2) ? Dr.RoomB : Dr.bExterior && !P.Foot.In(N.X, N.Y) ? Dr.RoomB : FString();
   }
   // "a" is the side in the door's first room (the inside of an exterior door); when the rooms' rects do not say, the side inside
   // the footprint, else the first: never the same name twice.
   const int32 SideA = bInA[0] != bInA[1] ? (bInA[0] ? 0 : 1) : Dr.bExterior && P.Foot.In(Two[1].X, Two[1].Y) && !P.Foot.In(Two[0].X, Two[0].Y) ? 1 : 0;
   for (int32 S = 0; S < 2; ++S) { Two[S].Id = FString::Printf(TEXT("%s:%s:%s"), *P.Id, *Dr.Id, S == SideA ? TEXT("a") : TEXT("b")); Out.Add(Two[S]); }
  }
  for (const FRoom& R : P.Rooms)
  {
   if (FMath::Abs(R.Floor) > .3) continue;
   FWalkNode N; N.Room = R.Id; N.Floor = R.Floor; N.X = (R.R.X0 + R.R.X1) / 2; N.Y = (R.R.Y0 + R.R.Y1) / 2; N.Id = FString::Printf(TEXT("%s:%s:mid"), *P.Id, *R.Id);
   if (P.Clear(N.X, N.Y, N.X, N.Y, N.Floor, .3)) Out.Add(N);
  }
  return Out;
 }
}

bool DayGraph(const FString& Building, TArray<FDayNode>& Nodes, TArray<FDayEdge>& Edges, FString& MainIn)
{
 const FBuilt* B = FindOn(Building);
 if (!B) return false;
 const FPlan& P = B->Plan;
 const TArray<FWalkNode> Ns = WalkNodes(P);
 for (const FWalkNode& N : Ns) Nodes.Add({ N.Id, P.Root.X + N.X, P.Root.Z - N.Y });
 // Through each door, and across each room where the straight walk is clear.
 for (const FDoor& Dr : P.Doors) if (!Dr.Locked()) Edges.Add({ FString::Printf(TEXT("%s:%s:a"), *P.Id, *Dr.Id), FString::Printf(TEXT("%s:%s:b"), *P.Id, *Dr.Id) });
 for (int32 I = 0; I < Ns.Num(); ++I)
  for (int32 J = I + 1; J < Ns.Num(); ++J)
   if (!Ns[I].Room.IsEmpty() && Ns[I].Room == Ns[J].Room && P.Room(Ns[I].Room) && P.Clear(Ns[I].X, Ns[I].Y, Ns[J].X, Ns[J].Y, Ns[I].Floor)) Edges.Add({ Ns[I].Id, Ns[J].Id });
 if (const FDoor* Dr = P.MainDoor()) MainIn = FString::Printf(TEXT("%s:%s:a"), *P.Id, *Dr->Id);
 return true;
}

bool DaySpot(const FString& Building, const FString& NpcSpot, FDaySpot& Out)
{
 const FBuilt* B = FindOn(Building);
 if (!B) return false;
 const FPlan& P = B->Plan;
 const FSpot* S = P.Spots.FindByPredicate([&](const FSpot& K) { return K.bNpc && K.Id == NpcSpot; });
 if (!S) return false;
 // A spot outside (the stoop, by the car, on a platform): where and facing only; the day keeps the way to it that it has.
 if (!P.Room(S->Room))
 {
  if (!S->Room.StartsWith(TEXT("outside")) && !S->Room.StartsWith(TEXT("platform:"))) return false;
  Out.X = P.Root.X + S->X; Out.Z = P.Root.Z - S->Y; Out.bSit = S->bSit; Out.Yaw = FMath::Atan2(S->Look.X - S->X, -(S->Look.Y - S->Y)); Out.Via.Reset();
  return true;
 }
 // (a spot on an upper floor is not the day's: the day's people keep to the ground storey, where their heights are right)
 if (FMath::Abs(P.Room(S->Room)->Floor) > .3) return false;
 Out.X = P.Root.X + S->X; Out.Z = P.Root.Z - S->Y; Out.bSit = S->bSit;
 // The day's yaw: atan2(dx, dz) in three-space (east is a quarter turn); the frame's y is the world's -z.
 Out.Yaw = FMath::Atan2(S->Look.X - S->X, -(S->Look.Y - S->Y));
 const FRoom* R = P.Room(S->Room);
 double Best = 1e9, BestAny = 1e9; FString Any;
 for (const FWalkNode& N : WalkNodes(P))
 {
  if (N.Room != S->Room) continue;
  const double Dist = FMath::Sqrt(FMath::Square(N.X - S->X) + FMath::Square(N.Y - S->Y));
  if (Dist < BestAny) { BestAny = Dist; Any = N.Id; }
  // (a seated one ends in its chair: its last step is not held to the furniture's margin)
  if (Dist < Best && P.Clear(N.X, N.Y, S->X, S->Y, R ? R->Floor : 0, S->bSit ? 0 : .12)) { Best = Dist; Out.Via = N.Id; }
 }
 if (Out.Via.IsEmpty()) Out.Via = Any;
 return !Out.Via.IsEmpty();
}

void Save(const S47J::FObj& State)
{
 if (!State) return;
 S47J::FObj Doors = S47J::New();
 for (const auto& Pair : Built)
 {
  if (!Pair.Value.bOn) continue;
  for (int32 I = 0; I < Pair.Value.Doors.Num(); ++I)
   if (I != Pair.Value.Main && !Pair.Value.Doors[I].Leaves.IsEmpty()) S47J::Set(Doors, *(Pair.Key + TEXT(":") + Pair.Value.Plan.Doors[Pair.Value.Doors[I].Plan].Id), Pair.Value.Doors[I].bOpen);
 }
 S47J::Set(State, TEXT("townRemodelDoors"), Doors);
}

void Restore(const S47J::FObj& State)
{
 const S47J::FObj Doors = S47J::Obj(State, TEXT("townRemodelDoors"));
 for (auto& Pair : Built)
 {
  if (!Pair.Value.bOn) continue;
  for (int32 I = 0; I < Pair.Value.Doors.Num(); ++I)
  {
   FDoorRt& Dr = Pair.Value.Doors[I];
   const FDoor& Pd = Pair.Value.Plan.Doors[Dr.Plan];
   if (I == Pair.Value.Main || Dr.Leaves.IsEmpty() || Pd.Locked()) continue;
   // (an old save, or one made with the old building: as the contract starts it)
   Dr.bOpen = S47J::Bool(Doors, *(Pair.Key + TEXT(":") + Pd.Id), Pd.Start == TEXT("open"));
   SyncDoor(Pair.Value, Dr);
  }
  // (the hours again after a save is laid on: a closed house's exterior doors are shut whatever the save or the contract's start said)
  Pair.Value.bHoursKnown = false;
 }
}

TArray<FTourView> TourViews()
{
 TArray<FTourView> Out;
 for (const FString& Id : Ids())
 {
  const FBuilt* B = FindOn(Id);
  if (!B) continue;
  const FPlan& P = B->Plan;
  const FVector Mid = P.World((P.Foot.X0 + P.Foot.X1) / 2, (P.Foot.Y0 + P.Foot.Y1) / 2, P.Height * .4);
  const FDoor* Dr = P.MainDoor();
  TArray<FTourView> Day;
  const auto Outside = [&](const TCHAR* Name, const FVector2D& At, const FVector& Look) { FTourView V; V.Name = Id + TEXT("-") + Name; V.Feet = P.World(At.X, At.Y, 0); V.Feet.Y = std::numeric_limits<double>::quiet_NaN(); V.Look = Look; Day.Add(V); };
  if (P.bStreetView) Outside(TEXT("street"), P.StreetView, Mid);
  // Along the street from each side, and close at the door.
  Outside(TEXT("street-north"), FVector2D(P.Front * 9, P.Foot.Y1 + 9), Mid);
  Outside(TEXT("street-south"), FVector2D(P.Front * 9, P.Foot.Y0 - 9), Mid);
  if (Dr) Outside(TEXT("door"), FVector2D(Dr->X + P.Front * 4.5, Dr->Y + 1.2), P.World(Dr->X, Dr->Y, 1.4));
  if (P.bYardView) Outside(TEXT("yard"), P.YardView, Mid);
  for (const FRoom& R : P.Rooms)
  {
   // From a quarter in at one corner toward the far one, and back the other way: both ends of every room.
   const double W = R.R.X1 - R.R.X0, H = R.R.Y1 - R.R.Y0;
   for (const int32 Side : { 0, 1 })
   {
    FTourView V; V.Name = FString::Printf(TEXT("%s-room-%s-%s"), *Id, *R.Id, Side ? TEXT("b") : TEXT("a"));
    const double KX = Side ? .8 : .2, KY = Side ? .8 : .2;
    V.Feet = P.World(R.R.X0 + W * KX, R.R.Y0 + H * KY, R.Floor);
    V.Look = P.World(R.R.X0 + W * (1 - KX), R.R.Y0 + H * (1 - KY), R.Floor + 1.3);
    Day.Add(V);
   }
  }
  // Each NPC spot from two metres in front of it (the way it faces), or from behind where that is in a wall: who sits or stands there.
  for (const FSpot& Sp : P.Spots)
  {
   const FRoom* R = Sp.bNpc ? P.Room(Sp.Room) : nullptr;
   if (!R) continue;
   FVector2D Dir(Sp.Look.X - Sp.X, Sp.Look.Y - Sp.Y); if (!Dir.Normalize()) Dir = FVector2D(1, 0);
   FVector2D At(Sp.X, Sp.Y);
   for (const FVector2D& Try : { Dir * 2., Dir * 1.4, FVector2D(-Dir.Y, Dir.X) * 1.6, FVector2D(Dir.Y, -Dir.X) * 1.6, Dir * -1.6 })
    if (R->R.In(Sp.X + Try.X, Sp.Y + Try.Y, -.3) && !P.HeldAt(Sp.X + Try.X, Sp.Y + Try.Y, R->Floor, .3)) { At += Try; break; }
   if (At.Equals(FVector2D(Sp.X, Sp.Y))) continue;
   FTourView V; V.Name = Id + TEXT("-npc-") + Sp.Id; V.Feet = P.World(At.X, At.Y, R->Floor); V.Look = P.World(Sp.X, Sp.Y, R->Floor + 1.0); Day.Add(V);
   // And from the street through the front windows, where the spot is in a front room: what a passer-by sees of who is there.
   if (FMath::Abs(Sp.X) < 6 && R->Floor < .3) { FTourView S2; S2.Name = Id + TEXT("-npc-") + Sp.Id + TEXT("-fromstreet"); S2.Feet = P.World(P.Front * 5.5, Sp.Y + 1.2, 0); S2.Feet.Y = std::numeric_limits<double>::quiet_NaN(); S2.Look = P.World(Sp.X, Sp.Y, R->Floor + 1.1); Day.Add(S2); }
  }
  for (const FView& Vw : P.Views) { FTourView V; V.Name = Id + TEXT("-view-") + Vw.Name; V.Feet = P.World(Vw.At.X, Vw.At.Y, FMath::Max(0., Vw.At.Z - 1.62)); if (!P.Foot.In(Vw.At.X, Vw.At.Y)) V.Feet.Y = std::numeric_limits<double>::quiet_NaN(); /* (outside: on the ground the game has there) */ V.Look = P.World(Vw.Look.X, Vw.Look.Y, Vw.Look.Z); Day.Add(V); }
  for (FTourView V : Day) { V.Hour = 12; V.Name += TEXT("-day"); Out.Add(V); }
 }
 // The night after every day view: the clock only goes forward.
 const int32 Days = Out.Num();
 for (int32 I = 0; I < Days; ++I) { FTourView V = Out[I]; V.Hour = 22; V.Name = V.Name.LeftChop(4) + TEXT("-night"); Out.Add(V); }
 // And at one in the morning: what only the small hours have (1420 AM on the air: the ON AIR lamps, Earl at the console).
 for (int32 I = 0; I < Days; ++I) { FTourView V = Out[I]; V.Hour = 1; V.Name = V.Name.LeftChop(4) + TEXT("-0100"); Out.Add(V); }
 return Out;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bAll = true;
 const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("town remodel: ") + What); };
 // The decided frames agree with what the old town has there: each new facade on the old front wall's line.
 for (const FString& Id : Ids())
 {
  const FDecided* D = Decided(Id);
  if (!D) { Check(false, Id + TEXT(": not in the decided table")); continue; }
  const double Facade = D->Root.X, OldFront = D->Front > 0 ? D->OldX1 : D->OldX0;
  Check(FMath::Abs(Facade - OldFront) < .01 && D->Foot.Ok() && (D->Front > 0 ? D->Foot.X1 == 0 : D->Foot.X0 == 0),
   FString::Printf(TEXT("%s: the facade stays on the old front wall's line (x %.2f), the footprint behind it"), *Id, Facade));
  // Inside the town's fence (road x -42 to 48, z 2018 to 2300: S47CalicheNewHomes) with two metres to walk round the back.
  const double X0 = D->Root.X + D->Foot.X0 - 8000, X1 = D->Root.X + D->Foot.X1 - 8000, Z0 = D->Root.Z - D->Foot.Y1, Z1 = D->Root.Z - D->Foot.Y0;
  Check(X0 >= -42 + 2 && X1 <= 48 - 2 && Z0 >= 2018 + 2 && Z1 <= 2300 - 2, FString::Printf(TEXT("%s: inside the town's fence with two metres round it (road x %.1f to %.1f, z %.1f to %.1f)"), *Id, X0, X1, Z0, Z1));
 }
 // Each contract that is there, through the rules. None yet is no failure.
 for (const FString& Id : Ids())
 {
  FPlan P; FString Why; bool bMissing = false;
  if (!P.Load(Id, Why, bMissing))
  {
   if (bMissing) Lines.Add(FString::Printf(TEXT("SKIP town remodel: %s has no contract yet (Config/TownRemodel/%s.json)"), *Id, *Id));
   else Check(false, Id + TEXT(": ") + Why);
   continue;
  }
  TArray<FString> Fails; P.Check(Fails);
  Check(Fails.IsEmpty(), FString::Printf(TEXT("%s contract %s: %d rooms, %d doors, %d walls, %d furniture; every room reached, two ways out, main door and each inner door blocked in turn%s"),
   *Id, *P.Revision, P.Rooms.Num(), P.Doors.Num(), P.Walls.Num(), P.Furniture.Num(), Fails.IsEmpty() ? TEXT("") : *(TEXT(": ") + FString::Join(Fails, TEXT("; ")))));
  // The day's paths inside it: every NPC spot has a clear last step from a node of its room.
  if (Fails.IsEmpty())
  {
   const TArray<FWalkNode> Ns = WalkNodes(P);
   int32 Lost = 0; FString First;
   for (const FSpot& S : P.Spots)
   {
    // (the day's people keep to the ground storey: a spot upstairs, the Plaza's projectionist, is not walked to by the day)
    if (!S.bNpc || !P.Room(S.Room) || FMath::Abs(P.Room(S.Room)->Floor) > .3) continue;
    bool bWay = false;
    for (const FWalkNode& N : Ns) bWay |= N.Room == S.Room && P.Clear(N.X, N.Y, S.X, S.Y, P.Room(S.Room)->Floor, S.bSit ? 0 : .12);
    if (!bWay) { ++Lost; if (First.IsEmpty()) First = S.Id; }
   }
   Check(Lost == 0, FString::Printf(TEXT("%s: every NPC spot has a straight last step from a door of its room or its middle%s"), *Id, Lost ? *(TEXT(" (not: ") + First + TEXT(")")) : TEXT("")));
  }
 }
 // In this world: what was asked for against what stands.
 for (const auto& Pair : Built)
 {
  const FBuilt& B = Pair.Value;
  if (B.bOn)
  {
   FAccessRoom R; FVector Mid, Normal;
   const bool bRoom = AccessRoom(Pair.Key, R) && S47CalicheAccess::HasDoor(R.Id) && S47CalicheAccess::DoorAt(R.Id, Mid, Normal);
   double Y = 0;
   const FDoor* Dr = B.Plan.MainDoor();
   const bool bFloor = Dr && FloorAt(B.Plan.Root.X + Dr->X - B.Plan.Front * .8, B.Plan.Root.Z - Dr->Y, B.Plan.Root.Y, Y) && FMath::Abs(Y - (B.Plan.Root.Y + Dr->Floor)) < .01;
   Check(bRoom && bFloor, FString::Printf(TEXT("%s stands: its room and main door answer in S47CalicheAccess as %s, its floor is under the feet inside the door"), *Pair.Key, B.Plan.D->Access));
  }
  else Lines.Add(FString::Printf(TEXT("SKIP town remodel: %s asked for, the old building stands (%s)"), *Pair.Key, *B.Why));
 }
 return bAll;
}
}
