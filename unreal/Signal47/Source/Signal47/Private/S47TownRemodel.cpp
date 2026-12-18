#include "S47TownRemodel.h"
#include "S47TownRemodelInternal.h"

DEFINE_LOG_CATEGORY(LogS47TownRemodel);

// ASYNC-TOWN-20261123 (S47TownRemodel.h ArmPreload)
static TAutoConsoleVariable<int32> CVarAsyncTown(TEXT("s47.startup.AsyncTown"), 1,
 TEXT("ASYNC-TOWN-20261123: 1 (default) every asset the four rebuilt buildings' Init loads by name (their parts, with the materials and textures they bring, the step and walk materials, the shared meshes) is asked for asynchronously when the map's world starts, and Init waits only for what has not come in yet; 0 exactly as before (Init loads each one synchronously as it comes to it). -S47NoAsyncTown: 0. Read at each map load and at Init."));

namespace S47TownRemodel
{
namespace Local
{
	bool bPPCinema = true;
	bool bPPFeed = true;
	bool bPPSheriff = true;
	int32 AsyncTownVal() { return CVarAsyncTown.GetValueOnGameThread(); }

 TMap<FString, FBuilt> Built;
 TWeakObjectPtr<US47Main> Main;
 IS47DriveArea* TruckFor = nullptr;
 TWeakPtr<FS47TownLevel> LightOwner; // the TownLevel driving this Built array
 TWeakObjectPtr<AS47Web> InitFor; // the world Init last ran for
 float LastDark = -2.f; double LastHour = -1, LastLamp = -1; bool bLastAir = false;

 FBuilt* Find(const FString& Id)
 {
  const FDecided* D = Decided(Id);
  return D ? Built.Find(D->Id) : nullptr;
 }
 FBuilt* FindOn(const FString& Id) { FBuilt* B = Find(Id); return B && B->bOn ? B : nullptr; }

 // ASYNC-TOWN-20261123: every load by name on Init's way goes through LoadNamed, and is noted while Init runs (with
 // s47.startup.AsyncTown 1), so the preload's list can be held to what Init really asked for. The same LoadObject as before.
 bool bNoting = false;
 TArray<FString> Noted;
 void NoteLoad(const FString& ObjectPath) { if (bNoting) Noted.AddUnique(ObjectPath); }
 FString FarmPath(const TCHAR* Name) { return FString::Printf(TEXT("/Game/FarmBuildings/Materials/%s.%s"), Name, Name); }
 FString PosterPath(const TCHAR* Name) { return FString::Printf(TEXT("/Game/Signal47/Art/CinemaPosters/%s.%s"), Name, Name); }
 FTrim TrimOf(double Ev)
 {
  FTrim T;
  const double K = FMath::Pow(2.0, FMath::Clamp(FMath::IsFinite(Ev) ? Ev : 0.0, -TrimMaxEv, TrimMaxEv) / 2.2);
  if (K < 1) T.Gain = K;
  else if (K > 1) T.Gamma = FMath::Loge(TrimMid) / FMath::Loge(FMath::Min(TrimMid * K, .9));
  return T;
 }
  UMaterialInterface* TrimMaterial()
 {
  const FString Path(PathTrim);
  NoteLoad(Path);
  if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))) return nullptr;
  UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
  float Keep = 0.f;
  return Mat && Mat->GetScalarParameterValue(FName(TEXT("SkyKeep")), Keep) ? Mat : nullptr;
 }
  bool* PPSwitch(const FString& Id)
 {
  return Id == TEXT("cinema") ? &bPPCinema : Id == TEXT("feed") ? &bPPFeed : Id == TEXT("sheriff") ? &bPPSheriff : nullptr;
 }

 FString MeshPath(const FPlan& P, const FString& Part) { return FString::Printf(TEXT("/Game/TownRemodel/%s%s/%s.%s"), P.bSide ? TEXT("_Forced_") : TEXT(""), P.D->Access, *Part, *Part); }

 FVector PlanWorld(const FBuilt& B, double BX, double BY, double BZ)
 {
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
   return S47Three::ToThree(Frame->GetComponentTransform().TransformPosition(FVector(BX * 100., -BY * 100., BZ * 100.)));
  return B.Plan.World(BX, BY, BZ);
 }
 FVector PlanDirUE(const FBuilt& B, const FVector& LocalB)
 {
  const FVector LocalUE(LocalB.X, -LocalB.Y, LocalB.Z);
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
   return Frame->GetComponentTransform().TransformVectorNoScale(LocalUE);
  return LocalUE;
 }
 FVector ToLocalB(const FBuilt& B, const FVector& WorldThree)
 {
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
  {
   const FVector Local = Frame->GetComponentTransform().InverseTransformPosition(S47Three::ToUE(WorldThree)) / 100.;
   return FVector(Local.X, -Local.Y, Local.Z);
  }
  return FVector(WorldThree.X - B.Plan.Root.X, B.Plan.Root.Z - WorldThree.Z, WorldThree.Y - B.Plan.Root.Y);
 }
 double PlanBaseY(const FBuilt& B)
 {
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
   return Frame->GetComponentLocation().Z / 100.;
  return B.Plan.Root.Y;
 }
 void PlanBounds(const FBuilt& B, const FBox4& R, double& OutMinX, double& OutMaxX, double& OutMinZ, double& OutMaxZ)
 {
  if (!B.CountyFrame.IsValid())
  {
   OutMinX = B.Plan.Root.X + R.X0; OutMaxX = B.Plan.Root.X + R.X1;
   OutMinZ = B.Plan.Root.Z - R.Y1; OutMaxZ = B.Plan.Root.Z - R.Y0;
   return;
  }
  OutMinX = OutMinZ = 1e12;
  OutMaxX = OutMaxZ = -1e12;
  for (const double BX : { R.X0, R.X1 })
   for (const double BY : { R.Y0, R.Y1 })
   {
    const FVector W = PlanWorld(B, BX, BY, 0.);
    OutMinX = FMath::Min(OutMinX, W.X); OutMaxX = FMath::Max(OutMaxX, W.X);
    OutMinZ = FMath::Min(OutMinZ, W.Z); OutMaxZ = FMath::Max(OutMaxZ, W.Z);
   }
 }
 FS47Rect WalkRect(const FBuilt& B, const FBox4& R, double Z0, double Z1, const FString& Id)
 {
  FS47Rect C;
  PlanBounds(B, R, C.MinX, C.MaxX, C.MinZ, C.MaxZ);
  const double BaseY = PlanBaseY(B);
  C.MinY = BaseY + Z0; C.MaxY = BaseY + Z1; C.Id = Id;
  return C;
 }
 void AddWalkRects(TArray<FS47Rect>& Out, const FBuilt& B, const FBox4& R, double Z0, double Z1, const FString& Id)
 {
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
  {
   const FVector Ex = Frame->GetComponentTransform().GetUnitAxis(EAxis::X);
   const bool bRotated = FMath::Abs(Ex.X) > .02 && FMath::Abs(Ex.Y) > .02;
   const double SpanX = R.X1 - R.X0, SpanY = R.Y1 - R.Y0;
   if (bRotated && FMath::Max(SpanX, SpanY) > .6)
   {
    const bool bLongX = SpanX >= SpanY;
    const int32 Slices = FMath::Clamp(FMath::CeilToInt32((bLongX ? SpanX : SpanY) / .35), 1, 64);
    for (int32 K = 0; K < Slices; ++K)
    {
     const double T0 = double(K) / Slices, T1 = double(K + 1) / Slices;
     const FBox4 Sub = bLongX
      ? FBox4{ FMath::Lerp(R.X0, R.X1, T0), FMath::Lerp(R.X0, R.X1, T1), R.Y0, R.Y1 }
      : FBox4{ R.X0, R.X1, FMath::Lerp(R.Y0, R.Y1, T0), FMath::Lerp(R.Y0, R.Y1, T1) };
     Out.Add(WalkRect(B, Sub, Z0, Z1, Id));
    }
    return;
   }
  }
  Out.Add(WalkRect(B, R, Z0, Z1, Id));
 }
 FS47Rect Zone(const FBuilt& B, const FBox4& R, const FString& Id)
 {
  const double BaseY = PlanBaseY(B);
  return WalkRect(B, R, -1e9 - BaseY, 1e9 - BaseY, Id);
 }
 void Park(FS47Rect& C) { C.bEnabled = false; C.MinX = C.MinZ = 1e9; C.MaxX = C.MaxZ = 1e9 + .01; }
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
   // (risers of at most 18 cm, as a builder sets them out: 1.3 m is eight of 16 cm, not a stair of 17 cm and a sliver)
   Out.Steps = Drop < .05 ? 0 : FMath::Clamp(FMath::CeilToInt32(Drop / .18), 1, 40);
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
  FFloorRt F;
  PlanBounds(B, R, F.MinX, F.MaxX, F.MinZ, F.MaxZ);
  const double BaseY = PlanBaseY(B);
  if (FMath::IsNearlyEqual(Za, Zb, 1e-6))
  {
   F.bAxisZ = false;
   F.Y0 = F.Y1 = BaseY + Za;
  }
  else
  {
   const FVector Dir = PlanDirUE(B, bAxisX ? FVector(1, 0, 0) : FVector(0, 1, 0));
   if (FMath::Abs(Dir.X) >= FMath::Abs(Dir.Y))
   {
    F.bAxisZ = false;
    F.Y0 = BaseY + (Dir.X >= 0 ? Za : Zb);
    F.Y1 = BaseY + (Dir.X >= 0 ? Zb : Za);
   }
   else
   {
    F.bAxisZ = true;
    F.Y0 = BaseY + (Dir.Y >= 0 ? Za : Zb);
    F.Y1 = BaseY + (Dir.Y >= 0 ? Zb : Za);
   }
  }
  B.Floors.Add(F);
 }

 UStaticMeshComponent* Cube(AS47Web* W, USceneComponent* Parent, int32 ParentNode, UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& AtThree, const FVector& SizeThree, const FString& Name, double PitchDeg, bool bAxisX)
 {
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
  C->SetupAttachment(Parent); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetMaterial(0, Mat);
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
  C->SetReceivesDecals(false); // (look2: the ground's strips and lots are projected down; they paint the land, not the steps)
  C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(AtThree));
  // (three x, y up, z) is Unreal (x, z, y): a slope along x pitches, along z rolls.
  C->SetWorldRotation(bAxisX ? FRotator(PitchDeg, 0, 0) : FRotator(0, 0, PitchDeg));
  C->SetWorldScale3D(FVector(SizeThree.X, SizeThree.Z, SizeThree.Y));
  W->AdoptNode(C, ParentNode, Name);
  return C;
 }
  FString WornPath(const FPlan& P, const FString& Name)
 {
  if (Name.IsEmpty() || P.bSide) return FString();
  // (look6: "<Folder>/<Material>" takes another rebuilt building's material, as the feed's front walk takes the sheriff's concrete)
  FString Folder = P.D->Access, Leaf = Name;
  if (FString F2, L2; Name.Split(TEXT("/"), &F2, &L2) && !F2.IsEmpty() && !L2.IsEmpty()) { Folder = F2; Leaf = L2; }
  return FString::Printf(TEXT("/Game/TownRemodel/%s/Materials/%s.%s"), *Folder, *Leaf, *Leaf);
 }
 UMaterialInterface* Worn(AS47Web* W, const FPlan& P, const FString& Name, double Metres, UMaterialInterface* Fallback)
 {
  const FString Path = WornPath(P, Name);
  if (Path.IsEmpty()) return Fallback;
  UMaterialInterface* Base = LoadNamed<UMaterialInterface>(Path, LOAD_NoWarn | LOAD_Quiet);
  if (!Base) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s: step material %s is not imported; plain stone"), *P.Id, *Name); return Fallback; }
  float Uv = 1, Macro = 1.f / 7.3f, Macro2 = 1.f / 3.1f;
  Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("UVScale")), Uv);
  Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("MacroScale")), Macro);
  Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("MacroScale2")), Macro2);
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
  const float K = float(FMath::Max(.05, Metres));
  Mid->SetScalarParameterValue(TEXT("UVScale"), Uv * K); Mid->SetScalarParameterValue(TEXT("MacroScale"), Macro * K); Mid->SetScalarParameterValue(TEXT("MacroScale2"), Macro2 * K);
  return Mid;
 }
 FString StepMaterial(const FPlan& P, const FLink& L, bool bCheek)
 {
  const TArray<TSharedPtr<FJsonValue>>* Row = nullptr;
  const TSharedPtr<FJsonObject> Steps = S47J::Obj(Look(), TEXT("steps"));
  FString Tread, Cheek;
  if (Steps && Steps->TryGetArrayField(P.Id, Row) && Row && Row->Num() >= 2) { Tread = (*Row)[0]->AsString(); Cheek = (*Row)[1]->AsString(); }
  if (!L.Material.IsEmpty()) Tread = L.Material;
  return bCheek ? (Cheek.IsEmpty() ? Tread : Cheek) : Tread;
 }

 void PoseDoor(const FBuilt& B, FDoorRt& Dr)
 {
  const FDoor& Pd = B.Plan.Doors[Dr.Plan];
  const UStaticMeshComponent* Frame = B.CountyFrame.Get();
  const FQuat FrameQuat = Frame ? Frame->GetComponentQuat() : FQuat::Identity;
  for (int32 I = 0; I < Dr.Leaves.Num(); ++I)
   if (UStaticMeshComponent* C = Dr.Leaves[I].Get())
   {
    const FDoorLeaf& L = Pd.Leaves[I];
    C->SetWorldLocation(S47Three::ToUE(PlanWorld(B, L.HX, L.HY, Pd.Floor)));
    // The contract's swing turns counter-clockwise seen from above in its frame (y north); Unreal's y runs south: the yaw is the other way.
    C->SetWorldRotation((FrameQuat * FQuat(FRotator(0, -L.Swing * Dr.K, 0))).Rotator());
   }
 }
 FString DoorCollider(const FBuilt& B, const FDoor& Dr) { return Dr.Use.IsEmpty() ? FString::Printf(TEXT("access:door:%s:%s"), B.Plan.D->Access, *Dr.Id) : FString(TEXT("access:door:")) + B.Plan.D->Access; }
 void SyncDoor(FBuilt& B, FDoorRt& Dr)
 {
  Dr.K = Dr.bOpen ? 1 : 0;
  PoseDoor(B, Dr);
  if (!Main.IsValid() || !Main->Web) return;
  const FString Id = DoorCollider(B, B.Plan.Doors[Dr.Plan]);
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) for (FS47Rect& C : Main->Web->CollidersMutable(Area)) if (C.Id == Id) C.bEnabled = !Dr.bOpen;
 }
   bool Locked(const FBuilt& B, const FDoor& Dr)
 {
  const FPlan& P = B.Plan;
  if (B.bOpenNow || !B.bHoursKnown || !Dr.bExterior || Dr.Leaves.IsEmpty() || P.ClosedEntry.IsEmpty() || Dr.Id == P.ClosedEntry) return false;
  const US47Main* M = Main.Get();
  if (!M || !M->Player) return true;
  const FVector Local = ToLocalB(B, FVector(M->Player->Pos.X, 0., M->Player->Pos.Z));
  return !P.Foot.In(Local.X, Local.Y);
 }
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

  void LayFloors(const FBuilt& B)
 {
  const FString Tag = FString(TEXT("remodel:")) + B.Plan.Id;
  AS47Props::RemoveFloors(Tag);
  for (int32 I = B.Floors.Num() - 1; I >= 0; --I) { const FFloorRt& F = B.Floors[I]; AS47Props::AddFloor(F.MinX, F.MaxX, F.MinZ, F.MaxZ, F.Y0, F.Y1, F.bAxisZ ? TEXT("z") : TEXT("x"), true, Tag); }
 }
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

  int32 LightMode()
 {
  static int32 FromLine = [] { int32 V = -1; FParse::Value(FCommandLine::Get(), TEXT("S47TownRemodelLightMode="), V); return V; }();
  return FromLine >= 0 ? FromLine : 1;
 }
 const TSharedPtr<FJsonObject>& Look()
 {
  static TSharedPtr<FJsonObject> J = []
  {
   TSharedPtr<FJsonObject> Out; FString Text;
   if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectConfigDir() / TEXT("TownRemodel/_look.json")))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Out);
   if (!Out) Out = MakeShared<FJsonObject>();
   return Out;
  }();
  return J;
 }
 double LookNum(const TCHAR* Key, double Default) { return S47J::Num(Look(), Key, Default); }

      void ReadLookLight(const TSharedPtr<FJsonObject>& O, FLight& L)
 {
  const auto V3 = [&](const TCHAR* K, FVector& Out) { const TArray<double> A = S47J::Nums(O, K); if (A.Num() != 3) return false; Out = FVector(A[0], A[1], A[2]); return true; };
  if (S47J::Has(O, TEXT("id"))) L.Id = S47J::Str(O, TEXT("id"));
  if (S47J::Has(O, TEXT("room"))) L.Room = S47J::Str(O, TEXT("room"));
  if (S47J::Has(O, TEXT("type"))) L.Type = S47J::Str(O, TEXT("type"));
  if (S47J::Has(O, TEXT("on"))) L.On = S47J::Str(O, TEXT("on"));
  if (S47J::Has(O, TEXT("fixture"))) L.Fixture = S47J::Str(O, TEXT("fixture"));
  V3(TEXT("at"), L.At);
  if (V3(TEXT("aim"), L.Aim)) L.bAim = true;
  if (const TArray<double> C = S47J::Nums(O, TEXT("color")); C.Num() == 3) L.Color = FLinearColor(float(C[0]), float(C[1]), float(C[2]));
  L.Lumens = S47J::Num(O, TEXT("lumens"), L.Lumens); L.Reach = S47J::Num(O, TEXT("reach"), L.Reach); L.Radius = S47J::Num(O, TEXT("radius"), L.Radius);
  if (const TArray<double> Cn = S47J::Nums(O, TEXT("cone")); Cn.Num() == 2) { L.ConeIn = Cn[0]; L.ConeOut = Cn[1]; }
  if (S47J::Has(O, TEXT("flicker"))) L.Flicker = S47J::Str(O, TEXT("flicker"));
 }
 void ApplyLookLights(FPlan& P)
 {
  int32 Over = 0, Own = 0, Added = 0;
  if (const TSharedPtr<FJsonObject> Ov = S47J::Obj(S47J::Obj(Look(), TEXT("light_overrides")), *P.Id))
   for (const auto& Pair : Ov->Values)
   {
    const FString Id(Pair.Key);
    if (FLight* L = P.Lights.FindByPredicate([&](const FLight& K) { return K.Id == Id; }); L && Pair.Value->Type == EJson::Object) { ReadLookLight(Pair.Value->AsObject(), *L); ++Over; }
   }
  const TSharedPtr<FJsonObject> Pr = S47J::Obj(S47J::Obj(Look(), TEXT("practicals")), *P.Id);
  for (const FString& Id : S47J::Strs(Pr, TEXT("own")))
   if (FLight* L = P.Lights.FindByPredicate([&](const FLight& K) { return K.Id == Id; })) { L->bPractical = true; L->bShadow = false; ++Own; }
  for (const TSharedPtr<FJsonValue>& V : S47J::Arr(Pr, TEXT("add")))
  {
   const TSharedPtr<FJsonObject> O = V->Type == EJson::Object ? V->AsObject() : nullptr;
   if (!O || P.Lights.ContainsByPredicate([&](const FLight& K) { return K.Id == S47J::Str(O, TEXT("id")); })) continue;
   FLight L; L.Type = TEXT("point"); L.On = TEXT("night"); L.Lumens = 200; L.Reach = 4;
   ReadLookLight(O, L);
   if (L.Id.IsEmpty() || !P.Room(L.Room)) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s: practical %s names no room of the contract (%s); left out"), *P.Id, *L.Id, *L.Room); continue; }
   L.bPractical = true; L.bShadow = false;
   P.Lights.Add(L); ++Added;
  }
  if (Over + Own + Added) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: look4 lights: %d overridden, %d of its own made practicals, %d practicals added"), *P.Id, Over, Own, Added);
 }
  double LookLux(const FString& Building, const FRoom& R)
 {
  const TSharedPtr<FJsonObject> ByB = S47J::Obj(S47J::Obj(Look(), TEXT("lux")), *Building);
  double V = S47J::Num(ByB, *R.Id, -1); if (V >= 0) return V;
  V = S47J::Num(ByB, TEXT("*"), -1); if (V >= 0) return V;
  return S47J::Num(S47J::Obj(Look(), TEXT("lux_by_kind")), *R.Kind, R.Kind == TEXT("public") || R.Kind == TEXT("staff") ? 3.5 : 2.0);
 }
   TSet<int32> ShadowPick(const FPlan& P)
 {
  TMap<FString, TArray<int32>> ByRoom;
  for (int32 I = 0; I < P.Lights.Num(); ++I) if (P.Lights[I].bShadow) ByRoom.FindOrAdd(P.Lights[I].Room).Add(I);
  TSet<int32> Out;
  for (auto& Pair : ByRoom)
  {
   const FRoom* R = P.Room(Pair.Key);
   const double CX = R ? (R->R.X0 + R->R.X1) / 2 : 0, CY = R ? (R->R.Y0 + R->R.Y1) / 2 : 0;
   TArray<int32>& L = Pair.Value;
   L.StableSort([&](int32 A, int32 B)
   {
    const FLight& X = P.Lights[A]; const FLight& Y = P.Lights[B];
    const int32 RX = X.ShadowRank < 0 ? 1 : X.ShadowRank, RY = Y.ShadowRank < 0 ? 1 : Y.ShadowRank;
    if (RX != RY) return RX < RY;
    return FMath::Square(X.At.X - CX) + FMath::Square(X.At.Y - CY) < FMath::Square(Y.At.X - CX) + FMath::Square(Y.At.Y - CY);
   });
   int32 Rects = 0, Points = 0, All = 0;
   const int32 Cap = R ? 6 : 1;
   for (const int32 I : L)
   {
    const FLight& X = P.Lights[I];
    const bool bRect = X.Type == TEXT("rect") || X.Type == TEXT("tube");
    if (X.Type == TEXT("tube") || (bRect && Rects >= 1) || (!bRect && X.Type == TEXT("point") && Points >= 3) || All >= Cap) continue;
    Out.Add(I); ++All; Rects += bRect; Points += X.Type == TEXT("point");
   }
  }
  return Out;
 }
  ULocalLightComponent* Shaped(AS47Web* W, const FPlan& P, const FLight& L, bool bShadow)
 {
  const FRoom* R = P.Room(L.Room);
  const FString Fx = L.Fixture.ToLower();
  const bool bDesk = Fx == TEXT("desk") && L.Type == TEXT("point");
  ULocalLightComponent* C = nullptr;
  if (L.Type == TEXT("spot") || bDesk)
  {
   USpotLightComponent* S = NewObject<USpotLightComponent>(W);
   const float Outer = float(L.ConeOut > 0 ? L.ConeOut : bDesk ? 60 : 38), Inner = float(L.ConeIn >= 0 ? L.ConeIn : bDesk ? 40 : 22);
   S->SetOuterConeAngle(Outer); S->SetInnerConeAngle(FMath::Min(Inner, Outer - 1)); S->SetSourceRadius(float(L.Radius >= 0 ? L.Radius * 100 : bDesk ? 5 : 4));
   C = S;
  }
  else if (L.Type == TEXT("rect") || L.Type == TEXT("tube"))
  {
   URectLightComponent* Rc = NewObject<URectLightComponent>(W);
   const bool bTube = L.Type == TEXT("tube");
   Rc->SetSourceWidth(float(L.SourceW > 0 ? L.SourceW * 100 : 120)); Rc->SetSourceHeight(float(L.SourceH > 0 ? L.SourceH * 100 : bTube ? 10 : 60)); Rc->SetBarnDoorAngle(88);
   C = Rc;
  }
  else
  {
   UPointLightComponent* Pt = NewObject<UPointLightComponent>(W);
   Pt->SetSourceRadius(float(L.Radius >= 0 ? L.Radius * 100 : Fx == TEXT("globe") ? 12 : Fx == TEXT("canopy") || Fx == TEXT("bulkhead") ? 6 : 3)); Pt->SetSoftSourceRadius(6);
   C = Pt;
  }
  C->SetLightColor(L.Color);
  // (kelvin is read but not applied: the contract colours already carry it, and Unreal's temperature on top of them turned the
  // 4100 K troffers orange in the first pictures)
  const double Reach = R ? FMath::Min(L.Reach, 3 * FMath::Sqrt(FMath::Max(1., (R->R.X1 - R->R.X0) * (R->R.Y1 - R->R.Y0)))) : L.Reach;
  C->SetAttenuationRadius(float(Reach * 100)); C->SetCastShadows(bShadow);
  C->SetVolumetricScatteringIntensity(R ? .3f : .6f);
  // (a building across town costs nothing: interior lights end at 120 m, fading over the last 20)
  if (R) { C->MaxDrawDistance = 12000.f; C->MaxDistanceFadeRange = 2000.f; }
  return C;
 }
   void NaniteGuard(UStaticMeshComponent* C, const FString& Building, const FString& Part)
 {
  const UStaticMesh* Mesh = C ? C->GetStaticMesh() : nullptr;
  if (!Mesh || !Mesh->HasValidNaniteData()) return;
  for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
   if (const UMaterial* Base = Slot.MaterialInterface ? Slot.MaterialInterface->GetMaterial() : nullptr; Base && !Base->GetUsageByFlag(MATUSAGE_Nanite))
   {
    C->SetForceDisableNanite(true);
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s %s: drawn without Nanite (%s is not marked for it)"), *Building, *Part, *Base->GetPathName());
    return;
   }
 }

 void GroundDecal(AS47Web* W, const FPlan& P, USceneComponent* Parent, UMaterialInterface* Mat, const FVector2D& A, const FVector2D& Bp, double HalfAcross, int32 Sort, const FString& Name)
 {
  const FVector TA = P.World(A.X, A.Y, 0), TB = P.World(Bp.X, Bp.Y, 0);
  const double Cx = (TA.X + TB.X) / 2, Cz = (TA.Z + TB.Z) / 2, Dx = TB.X - TA.X, Dz = TB.Z - TA.Z, Len = FMath::Max(.01, FMath::Sqrt(Dx * Dx + Dz * Dz));
  const double Cy = GroundAt(W, P, (A.X + Bp.X) / 2, (A.Y + Bp.Y) / 2);
  double Reach = 0;
  for (int32 I = -2; I <= 2; ++I) for (int32 J = -1; J <= 1; ++J) Reach = FMath::Max(Reach, FMath::Abs(GroundAt(W, P, FMath::Lerp(A.X, Bp.X, .5 + I / 4.) + J * HalfAcross * (Bp.Y - A.Y) / Len, FMath::Lerp(A.Y, Bp.Y, .5 + I / 4.) - J * HalfAcross * (Bp.X - A.X) / Len) - Cy));
  const FVector At = S47Three::ToUE(FVector(Cx, Cy, Cz));
  const FRotator Rotation(-90, FMath::RadiansToDegrees(FMath::Atan2(Dz, Dx)) - 90, 90);
  const FVector Size((Reach + .5) * 100, HalfAcross * 100, Len * 50);
  const FName Key(*(TEXT("S47TownDecal.") + Name));
  UDecalComponent* D = W->TownLevel ? W->TownLevel->ClaimDecal(Key, Cast<UMaterialInstanceDynamic>(Mat)) : nullptr;
  const bool bBound = D != nullptr;
  auto* Mid = Cast<UMaterialInstanceDynamic>(Mat);
  if (!D)
  {
   D = NewObject<UDecalComponent>(W, *Name);
   D->SetupAttachment(Parent);
   D->SetDecalMaterial(Mat);
   D->SetFadeScreenSize(0.f);
   D->SortOrder = Sort;
   D->DecalSize = Size;
   D->RegisterComponent();
   D->SetWorldLocationAndRotation(At, Rotation);
  }
  static const bool bAudit = FParse::Param(FCommandLine::Get(), TEXT("S47TownDecalAudit"));
  if (bAudit)
  {
   const FRotator R = D->GetComponentRotation();
   const FVector Position = D->GetComponentLocation(), ActualSize = D->DecalSize;
   const bool bReady = D->IsRegistered() && D->IsVisible() && !D->bHiddenInGame && D->GetComponentScale().Equals(FVector::OneVector, .0001);
   auto* Actual = D->GetDecalMaterial();
   auto* Dynamic = Cast<UMaterialInstanceDynamic>(Actual);
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47 TownDecal key=%s xyz=%.7f,%.7f,%.7f rot=%.7f,%.7f,%.7f size=%.7f,%.7f,%.7f sort=%d fade=%.7f material=%s bound=%d mid=%d ready=%d hidden=%d"),
    *Key.ToString(), Position.X, Position.Y, Position.Z, R.Pitch, R.Yaw, R.Roll, ActualSize.X, ActualSize.Y, ActualSize.Z, D->SortOrder, D->FadeScreenSize,
    *GetPathNameSafe(Dynamic ? Dynamic->Parent.Get() : Actual), int32(bBound), int32(Mid && Mid == Actual), int32(bReady), int32(D->GetOwner()->IsHidden()));
  }
 }
 TArray<FGroundTone> GroundTones; float GroundDay = -1.f;
 int32 GroundStrips(AS47Web* W, const FPlan& P, USceneComponent* Parent)
 {
  const auto Load = [](const TCHAR* Name) -> UMaterialInterface*
  {
   const FString Package = FString::Printf(TEXT("/Game/FarmBuildings/Materials/%s"), Name);
   NoteLoad(FarmPath(Name));
   return FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, Name)) : nullptr;
  };
  UMaterialInterface* BandAsset = Load(FarmBand), * FieldAsset = Load(FarmField);
  if (!BandAsset || !FieldAsset || !Parent) return 0;
  const TSharedPtr<FJsonObject> G = S47J::Obj(Look(), TEXT("ground"));
  const auto Tone = [&](UMaterialInterface* Asset, const FLinearColor& Tint, double Opacity)
  {
   UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Asset, W);
   Mid->SetVectorParameterValue(TEXT("Tint"), Tint); Mid->SetScalarParameterValue(TEXT("Opacity"), float(Opacity));
   Mid->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
   GroundTones.Add({ Mid, Tint }); GroundDay = -1.f;
   return Mid;
  };
  UMaterialInterface* Band = Tone(BandAsset, FLinearColor(.6f, .62f, .66f), S47J::Num(G, TEXT("band_opacity"), .7));
  UMaterialInterface* Corner = Tone(FieldAsset, FLinearColor(.5f, .46f, .44f), S47J::Num(G, TEXT("corner_opacity"), .9));
  UMaterialInterface* DoorMat = Tone(FieldAsset, FLinearColor(.8f, .74f, .68f), S47J::Num(G, TEXT("door_opacity"), .6));
  bool bFront = false;
  if (const TArray<TSharedPtr<FJsonValue>>* Fr = nullptr; G && G->TryGetArrayField(TEXT("front"), Fr)) for (const TSharedPtr<FJsonValue>& V : *Fr) bFront |= V->AsString() == P.Id;
  int32 N = 0;
  // From A to B (B frame, metres) along the decal's U, HalfAcross across: as S47FarmWorld's Piece, on the land under it.
  const auto Piece = [&](UMaterialInterface* Mat, const FVector2D& A, const FVector2D& Bp, double HalfAcross)
  {
   GroundDecal(W, P, Parent, Mat, A, Bp, HalfAcross, Mat == Band ? 2 : 1,
    FString::Printf(TEXT("TownRemodelFooting_%s_%03d"), *P.Id, N++));
  };
  const FBox4& F = P.Foot;
  const FVector2D C[4] = { { F.X0, F.Y0 }, { F.X1, F.Y0 }, { F.X1, F.Y1 }, { F.X0, F.Y1 } };
  for (int32 K = 0; K < 4; ++K)
  {
   const FVector2D A = C[K], Bp = C[(K + 1) % 4];
   const bool bFrontSide = (A.X == Bp.X) && FMath::IsNearlyEqual(A.X, P.Front > 0 ? F.X1 : F.X0);
   // (the band's middle 0.3 m out from the wall: the part under the building is not seen)
   const FVector2D Mid = (A + Bp) / 2, Out = FVector2D(Mid.X - (F.X0 + F.X1) / 2, Mid.Y - (F.Y0 + F.Y1) / 2).GetSafeNormal() * .3;
   const FVector2D Axis = (Bp - A).GetSafeNormal();
   const FVector2D Off = FMath::Abs(Axis.X) > .5 ? FVector2D(0, FMath::Sign(Out.Y) * .3) : FVector2D(FMath::Sign(Out.X) * .3, 0);
   if (!bFrontSide || bFront)
   {
    const int32 Count = FMath::Max(1, FMath::RoundToInt(FVector2D::Distance(A, Bp) / 4));
    for (int32 I = 0; I < Count; ++I) Piece(Band, FMath::Lerp(A, Bp, double(I) / Count) + Off, FMath::Lerp(A, Bp, double(I + 1) / Count) + Off, .9);
   }
   Piece(Corner, A - Axis * 1.1, A + Axis * 1.1, 1.1);
  }
  // Along the open edges of the platforms (the feed's veranda and dock): their skirts meet the land there, not the walls.
  for (const FPlatform& Pl : P.Platforms)
  {
   const FBox4& R = Pl.R;
   const FVector2D Pc[4] = { { R.X0, R.Y0 }, { R.X1, R.Y0 }, { R.X1, R.Y1 }, { R.X0, R.Y1 } };
   for (int32 K = 0; K < 4; ++K)
   {
    const FVector2D A = Pc[K], Bp = Pc[(K + 1) % 4], Mid = (A + Bp) / 2;
    const FVector2D Axis = (Bp - A).GetSafeNormal();
    FVector2D Out = FMath::Abs(Axis.X) > .5 ? FVector2D(0, Mid.Y > (R.Y0 + R.Y1) / 2 ? 1 : -1) : FVector2D(Mid.X > (R.X0 + R.X1) / 2 ? 1 : -1, 0);
    if (F.In(Mid.X + Out.X * .2, Mid.Y + Out.Y * .2)) continue; // (against the building)
    const int32 Count = FMath::Max(1, FMath::RoundToInt(FVector2D::Distance(A, Bp) / 4));
    for (int32 I = 0; I < Count; ++I) Piece(Band, FMath::Lerp(A, Bp, double(I) / Count) + Out * .3, FMath::Lerp(A, Bp, double(I + 1) / Count) + Out * .3, .9);
   }
  }
  // Before each exterior door, a worn patch out from it (not on the asphalt fronts' main doors: the steps and the lot are there).
  for (const FDoor& Dr : P.Doors)
  {
   if (!Dr.bExterior) continue;
   const bool bOnFront = !Dr.bAxisX && FMath::Abs(Dr.X - (P.Front > 0 ? F.X1 : F.X0)) < .6;
   if (bOnFront && !bFront) continue;
   FVector2D N2 = Dr.bAxisX ? FVector2D(0, Dr.Y > (F.Y0 + F.Y1) / 2 ? 1 : -1) : FVector2D(Dr.X > (F.X0 + F.X1) / 2 ? 1 : -1, 0);
   const FVector2D At(Dr.X, Dr.Y);
   Piece(DoorMat, At + N2 * .2, At + N2 * 3.2, FMath::Max(1., Dr.Width));
  }
  return N;
 }
  void ToneGround(US47Main* M)
 {
  if (GroundTones.IsEmpty()) return;
  const double Hour = M->Freeform ? FMath::Fmod(M->Freeform->Clock(), 86400.) / 3600. : 12.;
  const float Day = float(FMath::Clamp(FMath::Min((Hour - 4.72) / 1.25, (19.25 - Hour) / 1.25), 0., 1.));
  if (FMath::Abs(Day - GroundDay) < .01f) return;
  GroundDay = Day;
  const FLinearColor ByDay(.781f, .785f, .765f, 1.f), Night(4.17f, 3.28f, 2.96f, 1.f);
  for (const FGroundTone& Row : GroundTones) if (UMaterialInstanceDynamic* Mid = Row.Mid.Get()) Mid->SetVectorParameterValue(TEXT("Tint"), Row.Tint * ByDay * FMath::Lerp(Night, FLinearColor::White, Day));
 }
   double RoadEdgeX(const FPlan& P) { return 8000 - P.Front * S47RoadTerrain::HWY.Shoulder; }
   bool MoveLot(AS47Web* W, const FPlan& P)
 {
  UDecalComponent* D = FindObject<UDecalComponent>(W, *FString::Printf(TEXT("LivedLot_%s"), P.D->Access));
  if (!D) return false;
  const double FX = P.Root.X + (P.Front > 0 ? P.Foot.X1 : P.Foot.X0), Edge = RoadEdgeX(P), Out = (Edge - FX) * P.Front;
  if (Out < 1 || Out > 40) return true;
  const double XM = FX + P.Front * Out * .5, ZM = P.Root.Z - (P.Foot.Y0 + P.Foot.Y1) / 2, Half = (P.Foot.Y1 - P.Foot.Y0) / 2;
  const FVector Was = D->GetComponentLocation();
  // TOWN-LOOK5-20261119 (critic, look4 tour 001/028: «hard-edged flat grey asphalt rectangles» in front of the cinema and the sheriff):
  // they were the two square patches of newer blacktop drawn into S47Lived's old asphalt (ArtSource/Lived/town/town_tex.py). Under a
  // rebuilt front the same asphalt with those patches cut as real repairs (feathered, seamed, sanded over); the laundry's lot keeps its own.
  static const TCHAR* const OldAsphalt = TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphalt.M_Lived_LotAsphalt");
  static const TCHAR* const Repairs = TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphaltWorn.M_Lived_LotAsphaltWorn");
  if (const UMaterialInterface* Had = D->GetDecalMaterial(); Had && Had->GetPathName() == OldAsphalt && FPackageName::DoesPackageExist(TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphaltWorn")))
   if (UMaterialInterface* Repaired = LoadObject<UMaterialInterface>(nullptr, Repairs, nullptr, LOAD_NoWarn | LOAD_Quiet)) D->SetDecalMaterial(Repaired);
  D->DecalSize = FVector(250.f, float(Half * 100 + 60), float(Out * 50 + 40));
  D->SetWorldLocation(FVector(XM * 100, ZM * 100, Was.Z));
  D->MarkRenderStateDirty();
  // FAB-WORLD-20261119: an asphalt lot on the scan (S47Lived) has its patches and oil laid again for its new size and place.
  S47Fab1116::DressLot(W, D);
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the street lot moved under the new front (%.1f m out, %.1f m across; was at %.1f %.1f; %s)"), *P.Id, Out, Half * 2, Was.X / 100, Was.Y / 100, D->GetDecalMaterial() ? *D->GetDecalMaterial()->GetName() : TEXT("no material"));
  return true;
 }

 // TOWN-LOOK4-20261119 (critic, look3 tour 001/006/017/028: «hard-edged flat asphalt rectangles, blown-out sand, no curb or
 // apron»): a modest kit where each front meets the land (_look.json front_kit.<building>), local only: no terrain, no town-wide
 // ground colour. A concrete walk along the front from the facade (or the platform standing on it) out apron_m, in slabs seated on
 // the land with a kerb at its edge; a landing slab at the foot of each front flight that ends past the walk, and a worn dirt path
 // on from every flight's foot; soil bands over the side edges of the street lot (S47Lived's) so its edge is not a ruled line;
 // oil stains where the cars stand (front_kit.<building>.oil: [x, y, length, half width, yaw deg] in frame B metres).
 // The surface the eye sees there: the land, or a street lot's own slab lying on it (S47Lived's lots are meshes a hand over the land in
 // places: a sheet laid on the land was under it, look4 N3). A trace down from 1.5 m over the land, taken only within 15 cm over it
 // (a step's tread or a car is not the ground). LotLift: the highest lift found, for the log.
 double LotLift = 0;
 double SurfaceAt(AS47Web* W, const FPlan& P, double BX, double BY, const TArray<const UPrimitiveComponent*>* Ignore)
 {
  const double G = GroundAt(W, P, BX, BY);
  UWorld* World = W ? W->GetWorld() : nullptr;
  if (!World) return G;
  const FVector T = P.World(BX, BY, 0);
  FHitResult Hit; FCollisionQueryParams Q(TEXT("S47TownRemodelSurface"), false);
  if (Ignore) for (const UPrimitiveComponent* Ic : *Ignore) if (Ic) Q.AddIgnoredComponent(Ic);
  if (!World->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(T.X, G + 1.5, T.Z)), S47Three::ToUE(FVector(T.X, G - .3, T.Z)), ECC_Visibility, Q)) return G;
  const double Y = Hit.ImpactPoint.Z / 100.;
  static const bool bSurfaceAudit = FParse::Param(FCommandLine::Get(), TEXT("S47FrontSurfaceAudit"));
  if (bSurfaceAudit && Ignore && Y > G && Y <= G + .15)
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontSurface %s x=%.3f y=%.3f lift=%.5f source=%s mesh=%s"),
    *P.Id, BX, BY, Y - G, *GetPathNameSafe(Hit.GetComponent()), *GetPathNameSafe(Cast<UStaticMeshComponent>(Hit.GetComponent()) ? CastChecked<UStaticMeshComponent>(Hit.GetComponent())->GetStaticMesh().Get() : nullptr));
  if (Y < G - .1 || Y > G + .15) return G;
  LotLift = FMath::Max(LotLift, Y - G);
  return FMath::Max(G, Y);
 }
 UMaterialInterface* FarmGround(const TCHAR* Name)
 {
  const FString Package = FString::Printf(TEXT("/Game/FarmBuildings/Materials/%s"), Name);
  NoteLoad(FarmPath(Name));
  return FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, Name)) : nullptr;
 }
 UMaterialInstanceDynamic* GroundMid(AS47Web* W, UMaterialInterface* Asset, const FLinearColor& Tint, double Opacity)
 {
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Asset, W);
  Mid->SetVectorParameterValue(TEXT("Tint"), Tint); Mid->SetScalarParameterValue(TEXT("Opacity"), float(Opacity));
  Mid->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
  GroundTones.Add({ Mid, Tint }); GroundDay = -1.f;
  return Mid;
 }
     UMaterialInstanceDynamic* StainMid(AS47Web* W, const FLinearColor& Tint, double Strength)
 {
  UMaterialInterface* Base = LoadNamed<UMaterialInterface>(PathStain, LOAD_NoWarn | LOAD_Quiet);
  if (!Base) return nullptr;
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
  Mid->SetScalarParameterValue(TEXT("UseMap"), 0.f);
  Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(Tint.R, Tint.G, Tint.B, 1)); Mid->SetScalarParameterValue(TEXT("Roughness"), .35f);
  Mid->SetScalarParameterValue(TEXT("Metallic"), 0.f); Mid->SetScalarParameterValue(TEXT("NativeLighting"), 1.f);
  Mid->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black); Mid->SetScalarParameterValue(TEXT("Opacity"), float(Strength));
  return Mid;
 }
 void MeshStain(AS47Web* W, const FPlan& P, USceneComponent* ParentComp, int32 Parent, UMaterialInterface* Mat, const FVector2D& A, const FVector2D& Bp, double HalfAcross, const FString& Name, const TArray<const UPrimitiveComponent*>* Ignore)
 {
  NoteLoad(PathDisc);
  UStaticMesh* const Disc = LoadObject<UStaticMesh>(nullptr, PathDisc);
  if (!Disc || !Mat) return;
  const FVector TA = P.World(A.X, A.Y, 0), TB = P.World(Bp.X, Bp.Y, 0);
  const double Dx = TB.X - TA.X, Dz = TB.Z - TA.Z, Len = FMath::Max(.05, FMath::Sqrt(Dx * Dx + Dz * Dz));
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
  C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Disc); C->SetMaterial(0, Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetReceivesDecals(false);
  C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(FVector((TA.X + TB.X) / 2, SurfaceAt(W, P, (A.X + Bp.X) / 2, (A.Y + Bp.Y) / 2, Ignore) + .035, (TA.Z + TB.Z) / 2)));
  C->SetWorldRotation(FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(Dz, Dx)), 0));
  C->SetWorldScale3D(FVector(Len, HalfAcross * 2, .0005));
  W->AdoptNode(C, Parent, Name);
 }
 FFrontWalkLayout BuildFrontWalkLayout(double X0, double X1, double FrontSign, double Y0, double Y1, double SlabTargetM, double ProudM, double KerbUpM,
  TFunctionRef<void(double X, double Y, double& OutSurfaceZ, double& OutGroundZ)> SampleFn)
 {
  FFrontWalkLayout Out;
  const double WalkW = X1 - X0, SpanY = Y1 - Y0;
  if (!(WalkW > .02) || !(SpanY > .05) || !FMath::IsFinite(SlabTargetM) || SlabTargetM <= .05 || !FMath::IsFinite(ProudM) || !FMath::IsFinite(KerbUpM) || KerbUpM < 0.)
   return Out;
  const double S = FrontSign >= 0. ? 1. : -1.;
  const double KerbW = FMath::Min(.18, WalkW * .5);
  const double SlabW = WalkW - KerbW;
  if (SlabW <= .01 || KerbW <= .01) return Out;
  const int32 Segs = FMath::Max(1, FMath::RoundToInt(SpanY / SlabTargetM));
  const double Seg = SpanY / Segs;
  const double Edge = S > 0. ? X1 : X0;
  const double SlabCX = (X0 + X1) * .5 - S * KerbW * .5;
  const double KerbCX = Edge - S * KerbW * .5;
  Out.SlabW = SlabW; Out.KerbW = KerbW; Out.Seg = Seg;

  const auto SampleSlice = [&](double SliceY, double& OutHi, double& OutLo)
  {
   OutHi = -1e9; OutLo = 1e9;
   for (const double SX : { X0, (X0 + X1) * .5, X1 })
   {
    double Surf = 0., Grnd = 0.;
    SampleFn(SX, SliceY, Surf, Grnd);
    if (!FMath::IsFinite(Grnd)) Grnd = 0.;
    if (!FMath::IsFinite(Surf)) Surf = Grnd;
    OutHi = FMath::Max(OutHi, Surf);
    OutLo = FMath::Min(OutLo, Grnd);
   }
  };

  Out.NodeTop.SetNum(Segs + 1);
  TArray<double> NodeLo; NodeLo.SetNum(Segs + 1);
  for (int32 I = 0; I <= Segs; ++I)
  {
   double Hi = 0., Lo = 0.;
   SampleSlice(Y0 + I * Seg, Hi, Lo);
   Out.NodeTop[I] = Hi + ProudM;
   NodeLo[I] = Lo;
  }

  TArray<double> SegLo; SegLo.SetNum(Segs);
  for (int32 I = 0; I < Segs; ++I)
  {
   const double A = Y0 + I * Seg;
   SegLo[I] = FMath::Min(NodeLo[I], NodeLo[I + 1]);
   for (const double T : { .25, .5, .75 })
   {
    double Hi = 0., Lo = 0.;
    SampleSlice(A + T * Seg, Hi, Lo);
    SegLo[I] = FMath::Min(SegLo[I], Lo);
    const double Req = Hi + ProudM;
    const double Chord = FMath::Lerp(Out.NodeTop[I], Out.NodeTop[I + 1], T);
    if (Req > Chord)
    {
     const double Deficit = Req - Chord;
     Out.NodeTop[I] += Deficit;
     Out.NodeTop[I + 1] += Deficit;
    }
   }
  }

  constexpr double HalfGap = .006;
  constexpr double JointWidth = .020; // overlaps 4 mm into each adjacent 6 mm-inset slab so sloped ends never leak
  constexpr double JointHalf = JointWidth * .5;
  Out.Slabs.Reserve(Segs);
  for (int32 I = 0; I < Segs; ++I)
  {
   FFrontWalkSlab Sb;
   Sb.Y0 = Y0 + I * Seg;
   Sb.Y1 = Sb.Y0 + Seg;
   Sb.TopA = Out.NodeTop[I];
   Sb.TopB = Out.NodeTop[I + 1];
   Sb.Bottom = SegLo[I] - .2;
   const double DY = Sb.TopB - Sb.TopA;
   Sb.SlopeLen = FMath::Sqrt(Seg * Seg + DY * DY);
   const double CosT = Seg / Sb.SlopeLen, SinT = DY / Sb.SlopeLen;
   Sb.RollDeg = FMath::RadiansToDegrees(FMath::Atan2(DY, Seg));
   const double InsetA = I > 0 ? HalfGap : 0.;
   const double InsetB = (I + 1 < Segs) ? HalfGap : 0.;
   Sb.SlabLen = FMath::Max(.05, Sb.SlopeLen - InsetA - InsetB);
   const double MidShift = (InsetA - InsetB) * .5;
   const double TopMidY = (Sb.Y0 + Sb.Y1) * .5 + MidShift * CosT;
   const double TopMidZ = (Sb.TopA + Sb.TopB) * .5 + MidShift * SinT;
   const double SlabH = FMath::Max(.25, FMath::Max(Sb.TopA, Sb.TopB) - Sb.Bottom);
   const double KerbH = FMath::Max(.25, FMath::Max(Sb.TopA, Sb.TopB) + KerbUpM - Sb.Bottom);
   Sb.SlabCenter = FVector(SlabCX, TopMidY + SinT * (SlabH * .5), TopMidZ - CosT * (SlabH * .5));
   Sb.SlabSize = FVector(SlabW, SlabH, Sb.SlabLen);
   Sb.KerbCenter = FVector(KerbCX, TopMidY + SinT * (KerbH * .5), TopMidZ + KerbUpM - CosT * (KerbH * .5));
   Sb.KerbSize = FVector(KerbW, KerbH, Sb.SlabLen);
   Out.Slabs.Add(Sb);
  }

  Out.Joints.Reserve(FMath::Max(0, Segs - 1));
  for (int32 I = 1; I < Segs; ++I)
  {
   FFrontWalkJoint Jt;
   Jt.Y = Y0 + I * Seg;
   Jt.Top = Out.NodeTop[I];
   const double PrevSlope = (Out.NodeTop[I] - Out.NodeTop[I - 1]) / Seg;
   const double NextSlope = (Out.NodeTop[I + 1] - Out.NodeTop[I]) / Seg;
   const double MinNeighbourTop = FMath::Min(Jt.Top - JointHalf * PrevSlope, Jt.Top + JointHalf * NextSlope);
   Jt.JointTop = FMath::Min(Jt.Top - .006, MinNeighbourTop - .002);
   Jt.Bottom = FMath::Min(FMath::Min(SegLo[I - 1], SegLo[I]) - .2, Jt.JointTop - .20);
   const double StripH = Jt.JointTop - Jt.Bottom;
   if (KerbUpM > .001)
   {
    Jt.SlabCenter = FVector(SlabCX, Jt.Y, Jt.JointTop - StripH * .5);
    Jt.SlabSize = FVector(FMath::Max(.01, SlabW - .002), StripH, JointWidth);
    Jt.bHasKerbStrip = true;
    const double KerbJointTop = Jt.JointTop + KerbUpM;
    const double KerbStripH = KerbJointTop - Jt.Bottom;
    Jt.KerbCenter = FVector(KerbCX, Jt.Y, KerbJointTop - KerbStripH * .5);
    Jt.KerbSize = FVector(FMath::Max(.01, KerbW - .002), KerbStripH, JointWidth);
   }
   else
   {
    Jt.SlabCenter = FVector((X0 + X1) * .5, Jt.Y, Jt.JointTop - StripH * .5);
    Jt.SlabSize = FVector(FMath::Max(.01, WalkW - .002), StripH, JointWidth);
   }
   Out.Joints.Add(Jt);
  }

  Out.bValid = true;
  return Out;
 }

 int32 FrontKit(AS47Web* W, const FPlan& P, USceneComponent* ParentComp, int32 Parent, UStaticMesh* CubeMesh, UMaterialInterface* Fallback, int32& Decals, const TArray<const UPrimitiveComponent*>* Ignore)
 {
  const TSharedPtr<FJsonObject> K = S47J::Obj(S47J::Obj(Look(), TEXT("front_kit")), *P.Id);
  if (!K || !CubeMesh || !ParentComp || P.bSide) return 0;
  const FBox4& F = P.Foot;
  const double S = P.Front > 0 ? 1 : -1, FX = S > 0 ? F.X1 : F.X0;
  // the front line: the facade, or a platform standing against it (the cinema's apron, the feed's veranda)
  double Line = FX;
  for (const FPlatform& Pl : P.Platforms)
   if (FMath::Abs((S > 0 ? Pl.R.X0 : Pl.R.X1) - FX) < .15) Line = S > 0 ? FMath::Max(Line, Pl.R.X1) : FMath::Min(Line, Pl.R.X0);
  const double Edge = Line + S * S47J::Num(K, TEXT("apron_m"), 1.2), X0 = FMath::Min(FX, Edge), X1 = FMath::Max(FX, Edge);
  const double Y0 = F.Y0 - S47J::Num(K, TEXT("side_m"), .3), Y1 = F.Y1 + S47J::Num(K, TEXT("side_m"), .3);
  const double SlabTarget = S47J::Num(K, TEXT("slab_m"), 2.5);
  const double Proud = S47J::Num(K, TEXT("proud_m"), .05), KerbUp = FMath::Max(0., S47J::Num(K, TEXT("kerb_up_m"), .03));
  const FFrontWalkLayout Walk = BuildFrontWalkLayout(X0, X1, S, Y0, Y1, SlabTarget, Proud, KerbUp,
   [&](double BX, double BY, double& OutSurf, double& OutGrnd)
   {
    OutSurf = SurfaceAt(W, P, BX, BY, Ignore) - P.Root.Y;
    OutGrnd = GroundAt(W, P, BX, BY) - P.Root.Y;
   });
  const double Seg = Walk.bValid ? Walk.Seg : (Y1 - Y0), Kerb = Walk.bValid ? Walk.KerbW : .18;
  const double SlabW = Walk.bValid ? Walk.SlabW : FMath::Max(.05, (X1 - X0) - Kerb);
  const FString SlabName = S47J::Str(K, TEXT("slab"));
  UMaterialInterface* SlabMat = Worn(W, P, SlabName, FMath::Sqrt(Seg * SlabW), Fallback);
  UMaterialInterface* KerbMat = Worn(W, P, S47J::Str(K, TEXT("kerb"), SlabName), FMath::Sqrt(Seg * Kerb), Fallback);
  // TOWN-LOOK6-20261119 (Tom 19 Nov: «the Feed & Seed front walk reads a bit dark and hard»): the walk is the engine cube, which has
  // no Dirt colour layer, so a look instance with VertexDirt on (the feed's Foundation, whose parts export the layer) read the cube's
  // plain white vertex colour as full ground dirt, wear and sun fade (measured: the feed walk's top 118 -> 138 levels without it; the
  // rest of its dark read was its plinth-stone material and its shaded front faces, see proud_m). The kit's slabs take no vertex dirt
  // (front_kit.<building>.vertex_dirt, default 0), only the instance's own texture and macro.
  for (UMaterialInterface* Mi : { SlabMat, KerbMat })
   if (UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Mi)) Mid->SetScalarParameterValue(TEXT("VertexDirt"), float(S47J::Num(K, TEXT("vertex_dirt"), 0)));
  UMaterialInterface* JointMat = Fallback;
  if (UMaterialInterface* JointBase = Fallback ? Fallback->GetMaterial() : nullptr)
  {
   UMaterialInstanceDynamic* JMid = UMaterialInstanceDynamic::Create(JointBase, W);
   JMid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(0x3a3732));
   JMid->SetScalarParameterValue(TEXT("Roughness"), .95f);
   JointMat = JMid;
  }
  const auto Land = [&](double Xa, double Xb, double Ya, double Yb, double& Hi, double& Lo)
  {
   Hi = -1e9; Lo = 1e9;
   for (const double X : { Xa, (Xa + Xb) / 2, Xb }) for (const double Y : { Ya, (Ya + Yb) / 2, Yb }) { const double G = SurfaceAt(W, P, X, Y, Ignore) - P.Root.Y, G0 = GroundAt(W, P, X, Y) - P.Root.Y; Hi = FMath::Max(Hi, G); Lo = FMath::Min(Lo, G0); }
  };
  // All walk probes have finished. Keep the original order: subsequent landings and oil
  // see the walk on ECC_Visibility, including when the town is not yet drawn.
  int32 N = 0, Bound = 0, SlabIndex = 0, JointIndex = 0;
  // Without the TownBuildings trim, the deck heights and slopes are sampled on a different
  // lot. Keep the whole continuous run on that plan. Load already masked its map parts.
  const bool bBareLot = FParse::Param(FCommandLine::Get(), TEXT("S47PropsOff"))
   || FParse::Param(FCommandLine::Get(), TEXT("S47TownBuildingsOff"));
  if (bBareLot) UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontWalk %s: runtime on bare lot (original ground mesh)"), *P.Id);
  const auto WalkPiece = [&](const TCHAR* Kind, int32 Index, UMaterialInterface* Material, const FVector& Center, const FVector& Size, double Roll, const TCHAR* NodeKind)
  {
   const FName Key = FS47TownLevel::RemodelKey(P.Id, FString::Printf(TEXT("Front_%s_%02d"), Kind, Index));
   const FString Node = FString(TEXT("town-remodel:front:")) + NodeKind + TEXT(":") + P.Id;
   const FVector At = P.World(Center.X, Center.Y, Center.Z);
   const FTransform Plan(FRotator(0, 0, Roll), S47Three::ToUE(At), FVector(Size.X, Size.Z, Size.Y));
   UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Material);
   UMaterialInterface* Base = Mid ? Mid->Parent.Get() : Material;
   UStaticMeshComponent* Baked = W->TownLevel && !bBareLot ? W->TownLevel->Claim(Key, &Plan, CubeMesh, FS47TownLevel::EProp::FrontWalk) : nullptr;
   static const bool bAudit = FParse::Param(FCommandLine::Get(), TEXT("S47FrontKitAudit"));
   if (bAudit)
   {
    const FVector Pos = Plan.GetLocation(), Scale = Plan.GetScale3D();
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontWalk key=%s xyz=%.7f,%.7f,%.7f scale=%.7f,%.7f,%.7f roll=%.7f material=%s bound=%d"),
     *Key.ToString(), Pos.X, Pos.Y, Pos.Z, Scale.X, Scale.Y, Scale.Z, Roll, *GetPathNameSafe(Base), int32(Baked != nullptr));
   }
   UStaticMeshComponent* Piece = Baked;
   if (Baked)
   {
    // Restore UV/macro scaling, vertex dirt and joint tint only for the authored base.
    if (Mid && Baked->GetMaterial(0) == Base) W->TownLevel->UseMid(Baked, 0, Mid);
    W->AdoptNode(Baked, Parent, Node);
    ++Bound;
   }
   else Piece = Cube(W, ParentComp, Parent, CubeMesh, Material, At, Size, Node, Roll, false);
   const bool bJoint = FCString::Strcmp(NodeKind, TEXT("joint")) == 0;
   if (Piece && bJoint) Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   if (bAudit)
   {
    const bool bMatches = IsValid(Piece) && Piece->IsRegistered() && Piece->GetStaticMesh() == CubeMesh
     && (Baked || (Piece->GetComponentTransform().Equals(Plan, .0001) && Piece->GetMaterial(0) == Material))
     && Piece->GetCollisionEnabled() == (bJoint ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly)
     && (bJoint || Piece->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block) && W->NodeOf(Piece) != INDEX_NONE;
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontAudit key=%s bound=%d joint=%d matches=%d"),
     *Key.ToString(), int32(Baked != nullptr), int32(bJoint), int32(bMatches));
   }
  };
  for (const FFrontWalkSlab& Sb : Walk.Slabs)
  {
   WalkPiece(TEXT("Slab"), SlabIndex, SlabMat, Sb.SlabCenter, Sb.SlabSize, Sb.RollDeg, TEXT("slab")); ++N;
   WalkPiece(TEXT("Kerb"), SlabIndex, KerbMat, Sb.KerbCenter, Sb.KerbSize, Sb.RollDeg, TEXT("kerb")); ++N;
   ++SlabIndex;
  }
  for (const FFrontWalkJoint& Jt : Walk.Joints)
  {
   WalkPiece(TEXT("SlabJoint"), JointIndex, JointMat, Jt.SlabCenter, Jt.SlabSize, 0., TEXT("joint"));
   ++N;
   if (Jt.bHasKerbStrip)
   {
    WalkPiece(TEXT("KerbJoint"), JointIndex, JointMat, Jt.KerbCenter, Jt.KerbSize, 0., TEXT("joint"));
    ++N;
   }
   ++JointIndex;
  }
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontWalk %s: %d/%d bound"), *P.Id, Bound, N);
  // Each flight's foot: on past the walk a landing slab; from the foot (or the walk's edge) a worn path out.
  UMaterialInterface* BandAsset = FarmGround(TEXT("M_Farm_GroundBand"));
  // (a worn path as a flat oval read as a pale hard-edged plate on the lots in the look4 N6 pictures: off unless path_opacity > 0)
  const double PathOpacity = S47J::Num(K, TEXT("path_opacity"), 0);
  UMaterialInterface* Path = PathOpacity > 0 ? StainMid(W, FLinearColor(.26f, .2f, .15f), PathOpacity) : nullptr;
  const FString PathName = TEXT("town-remodel:front:path:") + P.Id;
  for (const FLink& L : P.Links)
  {
   const FDescent Ds = DescentOf(W, P, L);
   if (Ds.Run <= 0 || !Ds.bAxisX) { if (Path && Ds.Run > 0) { const double Sg = L.Dir.StartsWith(TEXT("-")) ? -1 : 1, Ft = Sg > 0 ? Ds.R.Y1 : Ds.R.Y0, Mx = (Ds.R.X0 + Ds.R.X1) / 2; MeshStain(W, P, ParentComp, Parent, Path, FVector2D(Mx, Ft - Sg * .2), FVector2D(Mx, Ft + Sg * 3.), FMath::Max(.7, L.Width / 2 + .15), PathName, Ignore); ++N; } continue; }
   const double Sg = L.Dir.StartsWith(TEXT("-")) ? -1 : 1, Foot = Sg > 0 ? Ds.R.X1 : Ds.R.X0, My = (Ds.R.Y0 + Ds.R.Y1) / 2;
   double From = Foot;
   if (Sg == S && (Foot - Edge) * S > .05)
   {
    const double La = Foot - Sg * .1, Lb = Foot + Sg * 1.1, Ya = My - L.Width / 2 - .2, Yb = My + L.Width / 2 + .2;
    double Hi, Lo; Land(FMath::Min(La, Lb), FMath::Max(La, Lb), Ya, Yb, Hi, Lo);
    Cube(W, ParentComp, Parent, CubeMesh, SlabMat, P.World((La + Lb) / 2, My, (Hi + .04 + Lo - .2) / 2), FVector(FMath::Abs(Lb - La), Hi + .04 - (Lo - .2), Yb - Ya), TEXT("town-remodel:front:landing:") + P.Id + TEXT(":") + L.Id); ++N;
    From = Lb;
   }
   else if (Sg == S) From = Edge;
   if (Path) { MeshStain(W, P, ParentComp, Parent, Path, FVector2D(From - Sg * .15, My), FVector2D(From + Sg * S47J::Num(K, TEXT("path_m"), 3.5), My), FMath::Max(.7, L.Width / 2 + .15), PathName, Ignore); ++N; }
  }
  // The street lot's side edges (S47Lived lays it from the facade to the highway's shoulder, as MoveLot puts it): soil over the edge.
  const double WorldFX = P.Root.X + FX, RoadEdge = RoadEdgeX(P), Out = (RoadEdge - WorldFX) * P.Front;
  if (BandAsset && Out > 1 && Out < 40)
  {
   UMaterialInterface* Band = GroundMid(W, BandAsset, FLinearColor(.6f, .62f, .66f), S47J::Num(K, TEXT("lot_edge_opacity"), .75));
   const double XA = FX, XB = RoadEdge - P.Root.X;
   const int32 Count = FMath::Max(1, FMath::RoundToInt(FMath::Abs(XB - XA) / 4));
   for (const double Y : { F.Y0 - .6, F.Y1 + .6 })
    for (int32 I = 0; I < Count; ++I) GroundDecal(W, P, ParentComp, Band, FVector2D(FMath::Lerp(XA, XB, double(I) / Count), Y), FVector2D(FMath::Lerp(XA, XB, double(I + 1) / Count), Y), .8, 2,
     FString::Printf(TEXT("TownRemodelFront_%s_%03d"), *P.Id, Decals++));
  }
  // Oil where the cars stand (mesh stains: the lot is asphalt).
  UMaterialInterface* Oil = nullptr;
  for (const TSharedPtr<FJsonValue>& V : S47J::Arr(K, TEXT("oil")))
  {
   TArray<double> R; for (const TSharedPtr<FJsonValue>& X : V->AsArray()) R.Add(X->AsNumber());
   if (R.Num() < 5) continue;
   if (!Oil) Oil = StainMid(W, FLinearColor(.02f, .019f, .018f), S47J::Num(K, TEXT("oil_opacity"), .45));
   const FVector2D C(R[0], R[1]), Dir(FMath::Cos(FMath::DegreesToRadians(R[4])), FMath::Sin(FMath::DegreesToRadians(R[4])));
   MeshStain(W, P, ParentComp, Parent, Oil, C - Dir * R[2] / 2, C + Dir * R[2] / 2, R[3], TEXT("town-remodel:front:oil:") + P.Id, Ignore); ++N;
  }
  return N;
 }

          const TCHAR* GroundPadSite(const FString& Id) { return Id == TEXT("feed") ? TEXT("townremodel-feed") : Id == TEXT("sheriff") ? TEXT("townremodel-sheriff") : nullptr; }
 TSet<FString> GroundPadsSet;
 TSet<FString> GroundPadsSkipped;    FGroundPadPlan PlanGroundPad(AS47Web* W, const FPlan& P)
 {
  FGroundPadPlan Out;
  if (!W) return Out;
  const TSharedPtr<FJsonObject> K = S47J::Obj(S47J::Obj(Look(), TEXT("ground_pad")), *P.Id);
  const double Proud = S47J::Num(K, TEXT("proud_m"), .34), Margin = S47J::Num(K, TEXT("margin_m"), 1.0), Slope = FMath::Max(.05, S47J::Num(K, TEXT("slope"), .2));
  const double BankMin = S47J::Num(K, TEXT("bank_min_m"), 3.0), BankMax = FMath::Max(BankMin, S47J::Num(K, TEXT("bank_max_m"), 10.0));
  // what stands on the ground: the footprint, its platforms (the feed's veranda and dock, the sheriff's stoops), each link's top and
  // the run its steps or ramp take out from it, the ground props, and the front walk out to its kerb
  FBox4 R = P.Foot;
  const auto Add = [&R](const FBox4& B) { if (B.Ok()) { R.X0 = FMath::Min(R.X0, B.X0); R.X1 = FMath::Max(R.X1, B.X1); R.Y0 = FMath::Min(R.Y0, B.Y0); R.Y1 = FMath::Max(R.Y1, B.Y1); } };
  double Floor = 0;
  for (const FPlatform& Pl : P.Platforms) { Add(Pl.R); Floor = FMath::Min(Floor, Pl.Z); }
  for (const FDoor& Dr : P.Doors) if (Dr.bExterior) Floor = FMath::Min(Floor, Dr.Floor);
  for (const FLink& L : P.Links)
  {
   FBox4 T = L.Top;
   const double Sg = L.Dir.StartsWith(TEXT("-")) ? -1 : 1, Run = (L.bRamp ? FMath::Max(L.Run, Proud / .12) : 2 * .30) + .3;
   if (L.Dir.EndsWith(TEXT("x"))) (Sg > 0 ? T.X1 : T.X0) += Sg * Run; else (Sg > 0 ? T.Y1 : T.Y0) += Sg * Run;
   Add(T);
  }
  for (const FGroundProp& G : P.Ground) Add(G.bRect ? G.R : FBox4{ G.X - .5, G.X + .5, G.Y - .5, G.Y + .5 });
  {
   const TSharedPtr<FJsonObject> FK = S47J::Obj(S47J::Obj(Look(), TEXT("front_kit")), *P.Id);
   const double S = P.Front > 0 ? 1 : -1, FX = S > 0 ? P.Foot.X1 : P.Foot.X0;
   double Line = FX;
   for (const FPlatform& Pl : P.Platforms) if (FMath::Abs((S > 0 ? Pl.R.X0 : Pl.R.X1) - FX) < .15) Line = S > 0 ? FMath::Max(Line, Pl.R.X1) : FMath::Min(Line, Pl.R.X0);
   const double Edge = Line + S * (S47J::Num(FK, TEXT("apron_m"), 1.2) + .3);
   Add(FBox4{ FMath::Min(FX, Edge), FMath::Max(FX, Edge), P.Foot.Y0, P.Foot.Y1 });
  }
  R = R.Grown(Margin);
  Out.R = R;
  const FVector O = W->Obj(TEXT("world.town.group")).WorldPosition();
  Out.Y = P.Root.Y + Floor - Proud - O.Y;   // SurfaceY's terms
  const auto Natural = [&](double BX, double BY) { return S47RoadTerrain::NaturalY(P.Root.X + BX - O.X, P.Root.Z - BY - O.Z); };
  // the highway: the pad and its bank stop 0.5 m short of the shoulder on the front side (RoadEdgeX, as the street lot and the front
  // kit's lot edges); the bank is narrowed to the room there, and where not even 1 m is left the pad's front edge is pulled back
  {
   const double FrontEdge = P.Root.X + (P.Front > 0 ? R.X1 : R.X0);
   Out.Room = (RoadEdgeX(P) - FrontEdge) * P.Front - .5;
   if (Out.Room < 1)
   {
    const double Pull = 1 - Out.Room;
    (P.Front > 0 ? R.X1 : R.X0) -= P.Front * Pull;
    Out.Room = 1; Out.bPulled = true;
    Out.R = R;
   }
  }
  // the bank: the narrowest (bank_min_m up, by half metres, to bank_max_m or the room before the highway) whose steepest grade over the
  // whole bank, the land as S47GroundEdits::Apply makes it, measured out from the pad's edge every half metre along rays from every 2 m of
  // the edge, is within slope; none: the gentlest of them
  const auto Edited = [&](double BX, double BY, double Bank)
  {
   const double Dx = FMath::Max3(R.X0 - BX, 0., BX - R.X1), Dy = FMath::Max3(R.Y0 - BY, 0., BY - R.Y1), D = FMath::Sqrt(Dx * Dx + Dy * Dy);
   const double N = Natural(BX, BY);
   if (D >= Bank) return N;
   const double T = FMath::Clamp(D / Bank, 0., 1.), Wt = 1 - T * T * (3 - 2 * T);
   return N + (Out.Y - N) * Wt;
  };
  const auto Steepest = [&](double Bank)
  {
   double G = 0;
   const int32 NX = FMath::Max(2, FMath::CeilToInt32((R.X1 - R.X0) / 2)), NY = FMath::Max(2, FMath::CeilToInt32((R.Y1 - R.Y0) / 2));
   const auto Ray = [&](double BX, double BY, double UX, double UY)
   {
    double Was = Edited(BX, BY, Bank);
    for (double D = .5; D <= Bank + .51; D += .5) { const double Y = Edited(BX + UX * D, BY + UY * D, Bank); G = FMath::Max(G, FMath::Abs(Y - Was) / .5); Was = Y; }
   };
   for (int32 I = 0; I <= NX; ++I) { const double BX = FMath::Lerp(R.X0, R.X1, double(I) / NX); Ray(BX, R.Y0, 0, -1); Ray(BX, R.Y1, 0, 1); }
   for (int32 J = 0; J <= NY; ++J) { const double BY = FMath::Lerp(R.Y0, R.Y1, double(J) / NY); Ray(R.X0, BY, -1, 0); Ray(R.X1, BY, 1, 0); }
   for (const double CX : { -1., 1. }) for (const double CY : { -1., 1. }) Ray(CX < 0 ? R.X0 : R.X1, CY < 0 ? R.Y0 : R.Y1, CX * UE_INV_SQRT_2, CY * UE_INV_SQRT_2);
   return G;
  };
  {
   double Wst = 0;
   for (const double X : { R.X0, (R.X0 + R.X1) / 2, R.X1 }) for (const double Y : { R.Y0, (R.Y0 + R.Y1) / 2, R.Y1 }) if (X == R.X0 || X == R.X1 || Y == R.Y0 || Y == R.Y1) Wst = FMath::Max(Wst, FMath::Abs(Natural(X, Y) - Out.Y));
   Out.Worst = Wst;
  }
  const double Top = FMath::Min(BankMax, Out.Room);
  Out.bCapped = Top < BankMax;
  double Lo = FMath::Min(BankMin, Top), Best = 1e9;
  Out.Bank = Lo;
  for (double Bank = Lo; Bank <= Top + .01; Bank += .5)
  {
   const double G = Steepest(Bank);
   if (G < Best) { Best = G; Out.Bank = Bank; }
   if (G <= Slope) break;
  }
  Out.Grade = Best;
  Out.R = R;
  Out.bOk = true;
  return Out;
 }
 void GroundPad(AS47Web* W, const FPlan& P)
 {
  const TCHAR* Site = GroundPadSite(P.Id);
  if (!Site || !W) return;
  const bool bWant = !P.bSide;
  if (!bWant)
  {
   if (GroundPadsSet.Remove(Site)) { S47GroundEdits::Set(Site, {}, {}); S47FreeformTerrain::SitesChanged(W); }
   return;
  }
  const FGroundPadPlan G = PlanGroundPad(W, P);
  if (!G.bOk) return;
  const FVector O = W->Obj(TEXT("world.town.group")).WorldPosition();
  S47GroundEdits::FPad Pad;
  Pad.R.X = P.Root.X - O.X + (G.R.X0 + G.R.X1) * .5; Pad.R.Z = P.Root.Z - O.Z - (G.R.Y0 + G.R.Y1) * .5;
  Pad.R.HalfX = (G.R.X1 - G.R.X0) * .5; Pad.R.HalfZ = (G.R.Y1 - G.R.Y0) * .5;
  Pad.Y = G.Y; Pad.Bank = G.Bank;
  // Only what the drawn ground mesh and its collision hold is played on: an unbaked pad would put the walker and SurfaceY off the land
  // that is drawn. -S47GroundEditsDump (to make the bake's list) or -S47GroundPadUnbaked (a dev look at the walker's side) register it anyway.
  S47GroundEdits::Set(Site, { Pad }, {});
  const bool bBaked = S47GroundEdits::BakedMatch(Site);
  static const bool bForce = FParse::Param(FCommandLine::Get(), TEXT("S47GroundEditsDump")) || FParse::Param(FCommandLine::Get(), TEXT("S47GroundPadUnbaked"));
  const bool bKeep = bBaked || bForce;
  GroundPadsSkipped.Remove(Site);
  if (bKeep) GroundPadsSet.Add(Site);
  else { S47GroundEdits::Set(Site, {}, {}); GroundPadsSet.Remove(Site); GroundPadsSkipped.Add(Site); }
  S47FreeformTerrain::SitesChanged(W);
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: ground pad (s47.town.GroundFeedSheriff 1) frame B x %.1f..%.1f y %.1f..%.1f at the floor %+.2f m, bank %.1f m (the land up to %.2f m off the pad at its edge, the bank's steepest %.0f %% over its whole width; %.1f m left before the highway's shoulder%s%s); %s"),
   *P.Id, G.R.X0, G.R.X1, G.R.Y0, G.R.Y1, G.Y + O.Y - P.Root.Y, G.Bank, G.Worst, G.Grade * 100, G.Room, G.bCapped ? TEXT(", the bank narrowed to it") : TEXT(""), G.bPulled ? TEXT(", the pad's front edge pulled back") : TEXT(""),
   bBaked ? TEXT("baked into the ground mesh") : bForce ? TEXT("NOT in the ground mesh: registered only for the dump or the dev look (-S47GroundEditsDump / -S47GroundPadUnbaked)") : TEXT("not baked; pad skipped (bake: -S47GroundEditsDump, then Tools/freeformterrain/site_ground.py and run_import.py --only Road)"));
 }

 bool Stand(US47Main* M, FBuilt& B)
 {
  AS47Web* W = M->Web;
  const FPlan& P = B.Plan;
  const int32 Parent = W->Handle(TEXT("world.town.group"));
  const FS47WebNode* PN = W->Node(Parent);
  USceneComponent* ParentComp = PN ? PN->Comp.Get() : nullptr;
  if (!ParentComp) { B.Why = TEXT("no town group in this world"); return false; }
  // Every part first: one that does not load leaves the room to S47CalicheAccess, whole.
  TMap<FString, UStaticMesh*> Meshes;
  for (const FPart& Pt : P.Parts)
  {
   UStaticMesh* Mesh = LoadNamed<UStaticMesh>(MeshPath(P, Pt.Name), LOAD_NoWarn | LOAD_Quiet);
   if (!Mesh) { B.Why = FString::Printf(TEXT("part %s is not imported (%s)"), *Pt.Name, *MeshPath(P, Pt.Name)); return false; }
   Meshes.Add(Pt.Name, Mesh);
  }
  // (a leaf that names no listed part would be a door one cannot see: the contract's rules refuse it, and so does this)
  for (const FDoor& Dr : P.Doors) for (const FDoorLeaf& L : Dr.Leaves) if (!Meshes.Contains(L.Part)) { B.Why = FString::Printf(TEXT("door %s: its leaf %s is not one of the parts"), *Dr.Id, *L.Part); return false; }
  UStaticMesh* CubeMesh = LoadNamed<UStaticMesh>(PathCube);
  UMaterialInterface* Lit = LoadNamed<UMaterialInterface>(PathLit);
  const bool bCountyRadio = W->CountyRadio && P.Id == TEXT("radio");
  if (bCountyRadio)
  {
   B.CountyFrame = W->CountyRadio->RadioFrame();
   if (!B.CountyFrame.IsValid())
   {
    B.Why = TEXT("County AM1420 requires its live studio glass frame");
    UE_LOG(LogS47TownRemodel, Error, TEXT("%s"), *B.Why);
    return false;
   }
  }
  ULevel* const RadioLevel = bCountyRadio ? S47CountyMap::FindLayer(W->GetWorld(), S47CountyMap::Radio) : nullptr;
  TMap<FName, UStaticMeshComponent*> CountyParts;
  if (RadioLevel)
  {
   for (AActor* RadioActor : RadioLevel->Actors)
   {
    if (!IsValid(RadioActor)) continue;
    for (const FName ActorTag : RadioActor->Tags)
    {
     if (!ActorTag.ToString().StartsWith(TEXT("S47TownPart.radio."))) continue;
     UStaticMeshComponent* RadioComp = Cast<UStaticMeshComponent>(RadioActor->GetRootComponent());
     if (!RadioComp) RadioComp = RadioActor->FindComponentByClass<UStaticMeshComponent>();
     if (RadioComp && !CountyParts.Contains(ActorTag)) CountyParts.Add(ActorTag, RadioComp);
    }
   }
  }
  // CALICHE-GROUND: the land set to the building before anything of it measures the land (s47.town.GroundFeedSheriff)
  if (!bCountyRadio) GroundPad(W, P);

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
    if (Buzzer) { const FVector NewAt = PlanWorld(B, A->At.X, A->At.Y, 0); FVector At = Buzzer.Position(); At.X += NewAt.X - Buzzer.WorldPosition().X; At.Z += NewAt.Z - Buzzer.WorldPosition().Z; Buzzer.SetPosition(At); }
   }
  }
  const int32 Gone = bCountyRadio ? 0 : ClearOld(W, P);

  // ---- the parts
  TMap<FString, UStaticMeshComponent*> Comps;
  TArray<const UPrimitiveComponent*> FrontIgnore;
  for (const FPart& Pt : P.Parts)
  {
   if (Pt.Role == TEXT("door") || Pt.Role == TEXT("ground")) continue;
   const FName PartKey = FS47TownLevel::RemodelKey(P.Id, Pt.Name);
   if (bCountyRadio)
   {
    if (UStaticMeshComponent* Existing = CountyParts.FindRef(PartKey))
    {
     NaniteGuard(Existing, P.Id, Pt.Name);
     Comps.Add(Pt.Name, Existing);
     FrontIgnore.Add(Existing);
    }
    else
    {
     UE_LOG(LogS47TownRemodel, Warning, TEXT("S47 County AM1420: missing part %s in level"), *PartKey.ToString());
    }
    continue;
   }
   if (W->TownLevel)
   {
    if (auto* Baked = W->TownLevel->Claim(PartKey))
    {
     NaniteGuard(Baked, P.Id, Pt.Name);
     Comps.Add(Pt.Name, Baked);
     FrontIgnore.Add(Baked);
     continue;
    }
   }
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
   C->ComponentTags.AddUnique(PartKey);
   C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes[Pt.Name]);
   NaniteGuard(C, P.Id, Pt.Name);
   // (role dirt, look lift: a decal sheet over the walls, neither seen by traces nor casting a shadow)
   const bool bGlass = Pt.Role == TEXT("glass"), bDirt = Pt.Role == TEXT("dirt"), bSeen = !bGlass && !bDirt && Pt.Role != TEXT("fixtures");
   C->SetCollisionEnabled(bSeen ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_Visibility, bSeen ? ECR_Block : ECR_Ignore); C->SetCastShadow(!bGlass && !bDirt);
   C->SetReceivesDecals(false); // (look2: the ground's strips and the old lot are projected down; a wall they reach is not painted)
   C->RegisterComponent(); C->SetWorldLocation(S47Three::ToUE(P.Root));
   W->AdoptNode(C, Parent, TEXT("town-remodel:") + Pt.Name);
   Comps.Add(Pt.Name, C);
   FrontIgnore.Add(C);
  }
  for (const FGlow& G : P.Glows)
   if (UStaticMeshComponent* C = Comps.FindRef(G.Part))
   {
    const int32 Slot = C->GetMaterialIndex(FName(*G.Slot));
    UMaterialInterface* Mat = Slot != INDEX_NONE ? C->GetMaterial(Slot) : nullptr;
    FLinearColor Base = FLinearColor::Black;
    if (!Mat || !Mat->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")), Base)) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s: glow %s/%s has no EmissiveFactor; left as imported"), *P.Id, *G.Part, *G.Slot); continue; }
    FS47TownLevel* MidOwner = bCountyRadio ? W->CountyRadio.Get() : W->TownLevel.Get();
    if (UMaterialInstanceDynamic* Mid = MidOwner ? MidOwner->UseMid(C, Slot) : C->CreateDynamicMaterialInstance(Slot))
    {
     FGlowRt& R = B.Glows.Add_GetRef({ G.Group, Mid, Base, G.Slot, Base });
     R.Part = G.Part;
     // (NEON-20261119: which slots are neon, by name; each its own seed so no two tubes stutter together)
     R.bNeon = S47Neon::SlotKind(G.Slot, R.Tube);
     R.Seed = GetTypeHash(G.Part + G.Slot);
     float CoreWas = 0;
     if (R.bNeon && Mat->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Core")), CoreWas)) R.Core = CoreWas;
    }
   }
  // NEON-20261119: each neon sign's halo and spill, at its anchor (the Plaza's blade and marquee, 1420 AM's ON AIR in the studio
  // window). Size: the halo card past the anchor's own (metres each side); share: the halo's brightness; lm: the spill.
  {
   struct FNeonSpec { const TCHAR* Building; const TCHAR* Anchor; const TCHAR* Part; const TCHAR* SlotHas; double PadW, PadH, Share, Lumens, Out, Reach; bool bTwoSided; };
   static const FNeonSpec Specs[] = {
    { TEXT("cinema"), TEXT("sign_plaza"), TEXT("SM_TR_Cinema_Signs_Blade"), TEXT("Neon"), .7, .8, 1.0, 70, 2.2, 900, true },
    { TEXT("cinema"), TEXT("marquee"), TEXT("SM_TR_Cinema_Signs"), TEXT("Neon"), .6, .5, .35, 90, 1.2, 650, false },
    { TEXT("radio"), TEXT("onair_window"), TEXT("SM_TR_Radio_Fixtures"), TEXT("OnAir"), .8, .6, 1.0, 0, .3, 300, false },
   };
   for (const FNeonSpec& S : Specs)
   {
    if (P.Id != S.Building) continue;
    const FAnchor* A = P.Anchors.FindByPredicate([&S](const FAnchor& K) { return K.Id == S.Anchor; });
    if (!A) continue;
    FNeonRt R;
    for (int32 I = 0; I < B.Glows.Num(); ++I) if (B.Glows[I].bNeon && B.Glows[I].Part == S.Part && B.Glows[I].Slot.Contains(S.SlotHas)) R.Glows.Add(I);
    if (R.Glows.IsEmpty()) continue;
    R.Part = Comps.FindRef(S.Part);
    if (const UStaticMeshComponent* Pc = Comps.FindRef(S.Part); Pc && Pc->GetStaticMesh() && Pc->GetStaticMesh()->GetRenderData())
     for (int32 L = 0; L < Pc->GetStaticMesh()->GetRenderData()->LODResources.Num(); ++L)
     {
      FString Secs;
      for (const FStaticMeshSection& Sec : Pc->GetStaticMesh()->GetRenderData()->LODResources[L].Sections)
       Secs += FString::Printf(TEXT(" %s(%d)"), (Pc->GetStaticMesh()->GetStaticMaterials().IsValidIndex(Sec.MaterialIndex) ? *Pc->GetStaticMesh()->GetStaticMaterials()[Sec.MaterialIndex].MaterialSlotName.ToString() : TEXT("?")), Sec.NumTriangles);
      UE_LOG(LogS47TownRemodel, Display, TEXT("S47: neon %s LOD%d sections:%s"), S.Part, L, *Secs);
     }
    // (the hue: the strongest of its tubes, as their peak is 1)
    FLinearColor Hue = FLinearColor::Black;
    for (const int32 I : R.Glows) { const FLinearColor& Bc = B.Glows[I].Base; const float Pk = FMath::Max3(Bc.R, Bc.G, Bc.B); if (Pk > 1e-4f) Hue += Bc / Pk; }
    { const float Pk = FMath::Max3(Hue.R, Hue.G, Hue.B); Hue = Pk > 1e-4f ? Hue / Pk : FLinearColor::Red; Hue.A = 1; }
    const FVector N3(A->NX, 0, -A->NY);
    R.Sign.Name = FString(S.Building) + TEXT("_") + S.Anchor;
    R.Sign.Centre = S47Three::ToUE(PlanWorld(B, A->At.X, A->At.Y, A->At.Z)); R.Sign.Normal = PlanDirUE(B, FVector(A->NX, A->NY, 0)).GetSafeNormal();
    R.Sign.Size = FVector2D((A->W + S.PadW) * 100, (A->H + S.PadH) * 100);
    R.Sign.Colour = Hue; R.Sign.HaloShare = S.Share; R.Sign.SpillLumens = S.Lumens; R.Sign.SpillOut = S.Out * 100; R.Sign.Reach = S.Reach; R.Sign.bTwoSided = S.bTwoSided; R.Sign.bBillboard = S.bTwoSided;
    if (R.Sign.Make(W)) B.Neon.Add(MoveTemp(R));
   }
  }

  // ---- the walk: walls, furniture, doors
  const FString Tag = FString(TEXT("remodel:")) + P.Id;
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") })
  {
   TArray<FS47Rect>& Cs = W->CollidersMutable(Area);
   for (const FWall& Wl : P.Walls) AddWalkRects(Cs, B, Wl.R, Wl.Z0, Wl.Z1, Tag + TEXT(":wall:") + Wl.Id);
   for (const FFurniture& Fu : P.Furniture) if (!Fu.bSeat) AddWalkRects(Cs, B, Fu.R, Fu.Floor - .4, Fu.Floor + .9, Tag + TEXT(":furniture:") + Fu.Id);
   for (const FDoor& Dr : P.Doors)
    if (!Dr.Leaves.IsEmpty() || Dr.Locked())
    {
     FBox4 R = Dr.Blocker();
     (Dr.bAxisX ? R.X0 : R.Y0) += .04; (Dr.bAxisX ? R.X1 : R.Y1) -= .04;
     AddWalkRects(Cs, B, R, Dr.Floor - .4, Dr.Floor + .9, DoorCollider(B, Dr));
    }
   TArray<FS47Rect>& Zs = W->ZonesMutable(Area);
   Zs.Add(Zone(B, P.Foot, Tag + TEXT(":zone")));
   for (const FDoor& Dr : P.Doors) if (Dr.bExterior) Zs.Add(Zone(B, Dr.Passage(1.5).Grown(.4), Tag + TEXT(":zone:") + Dr.Id));
   for (const FPlatform& Pl : P.Platforms) Zs.Add(Zone(B, Pl.R.Grown(WalkR), Tag + TEXT(":zone:") + Pl.Id));
  }

  // ---- the floors, low to high (the highest is asked first)
  // (a room's floor reaches a hand into its walls: no sliver without a floor between a room and its door openings)
  for (const FRoom& R : P.Rooms) AddFloor(B, R.R.Grown(.2), R.Floor, R.Floor, true);
  for (const FDoor& Dr : P.Doors) AddFloor(B, Dr.Passage(), Dr.Floor, Dr.Floor, true);
  for (const FPlatform& Pl : P.Platforms) AddFloor(B, Pl.R.Grown(WalkR), Pl.Z, Pl.Z, true);
  for (const FFlight& Fl : P.Flights) AddFloor(B, Fl.R, Fl.Za, Fl.Zb, Fl.bAxisX);
  for (const FLanding& La : P.Landings) AddFloor(B, La.R, La.Z, La.Z, true);
  {
   double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0;
   PlanBounds(B, P.Foot, MinX, MaxX, MinZ, MaxZ);
   B.Truck.Add(FS47Obstacle::Box(MinX, MaxX, MinZ, MaxZ));
   for (const FPlatform& Pl : P.Platforms)
   {
    PlanBounds(B, Pl.R, MinX, MaxX, MinZ, MaxZ);
    B.Truck.Add(FS47Obstacle::Box(MinX, MaxX, MinZ, MaxZ));
   }
  }

  // ---- down to the ground at each link: steps or a ramp of the measured height
  UMaterialInstanceDynamic* Stone = nullptr;
  if (!bCountyRadio && CubeMesh && Lit) { Stone = UMaterialInstanceDynamic::Create(Lit, W); Stone->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(0x777366)); Stone->SetScalarParameterValue(TEXT("Roughness"), .95f); }
  if (!bCountyRadio) for (const FLink& L : P.Links)
  {
   const FDescent Ds = DescentOf(W, P, L);
   const double TopZ = Ds.Top - P.Root.Y, GroundZ = Ds.Ground - P.Root.Y;
   const bool bPlus = !L.Dir.StartsWith(TEXT("-"));
   // Out past the foot onto the land, so the walk's zone hands over to the open ground.
   FBox4 Reach = Ds.R;
   (Ds.bAxisX ? (bPlus ? Reach.X1 : Reach.X0) : (bPlus ? Reach.Y1 : Reach.Y0)) += bPlus ? 1.2 : -1.2;
   (Ds.bAxisX ? (bPlus ? Reach.X0 : Reach.X1) : (bPlus ? Reach.Y0 : Reach.Y1)) += bPlus ? -.9 : .9;
   for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) W->ZonesMutable(Area).Add(Zone(B, Reach.Grown(.1), Tag + TEXT(":zone:") + L.Id));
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
    FrontIgnore.Add(Cube(W, ParentComp, Parent, CubeMesh, Worn(W, P, StepMaterial(P, L, false), FMath::Sqrt(Len * L.Width), Stone), P.World(MidX, MidY, (TopZ + GroundZ) / 2 - .06), Ds.bAxisX ? FVector(Len, .12, L.Width) : FVector(L.Width, .12, Len), TEXT("town-remodel:ramp:") + P.Id + TEXT(":") + L.Id, Fall, Ds.bAxisX));
   }
   else
   {
    const double Tread = Ds.Run / Ds.Steps;
    UMaterialInterface* TreadMat = Worn(W, P, StepMaterial(P, L, false), FMath::Sqrt(L.Width * Tread), Stone);
    for (int32 K = 1; K <= Ds.Steps; ++K)
    {
     const double Top = FMath::Lerp(TopZ, GroundZ, double(K) / Ds.Steps), Bottom = FMath::Min(FMath::Min(TopZ, GroundZ) - .25, Top - .2);
     const double Along = (K - .5) * Tread * (bPlus ? 1 : -1);
     const double Edge = Ds.bAxisX ? (bPlus ? Ds.R.X0 : Ds.R.X1) : (bPlus ? Ds.R.Y0 : Ds.R.Y1);
     const FVector At = Ds.bAxisX ? P.World(Edge + Along, MidY, (Top + Bottom) / 2) : P.World(MidX, Edge + Along, (Top + Bottom) / 2);
     FrontIgnore.Add(Cube(W, ParentComp, Parent, CubeMesh, TreadMat, At, Ds.bAxisX ? FVector(Tread, Top - Bottom, L.Width) : FVector(L.Width, Top - Bottom, Tread), TEXT("town-remodel:step:") + P.Id + TEXT(":") + L.Id));
         }
         // Cheek walls (look lift, defect 3): a flight of more than two risers gets a 20 cm concrete cheek on each open side, its top
         // 25 cm over the nosing line, down into the ground; it holds the walk and the truck like a wall.
         if (Ds.Steps > 2)
         {
     const double Len = FMath::Sqrt(Ds.Run * Ds.Run + FMath::Square(TopZ - GroundZ)), Fall = FMath::RadiansToDegrees(FMath::Atan2(GroundZ - TopZ, Ds.Run)) * (bPlus ? 1 : -1);
     const double Deep = .25 + .55;
     UMaterialInterface* CheekMat = Worn(W, P, StepMaterial(P, L, true), FMath::Sqrt(Len * Deep), Stone);
     for (const double Side : { -1., 1. })
     {
      const double Off = Side * (L.Width / 2 + .1);
      const FVector At = Ds.bAxisX ? P.World(MidX, MidY + Off, (TopZ + GroundZ) / 2 + .25 - Deep / 2) : P.World(MidX + Off, MidY, (TopZ + GroundZ) / 2 + .25 - Deep / 2);
      FrontIgnore.Add(Cube(W, ParentComp, Parent, CubeMesh, CheekMat, At, Ds.bAxisX ? FVector(Len, Deep, .2) : FVector(.2, Deep, Len), TEXT("town-remodel:cheek:") + P.Id + TEXT(":") + L.Id, Fall, Ds.bAxisX));
      // the top step's end is level: a short block there so the cheek meets the slab without a gap
      FBox4 Cheek = Ds.bAxisX ? FBox4{ Ds.R.X0, Ds.R.X1, MidY + Off - .1, MidY + Off + .1 } : FBox4{ MidX + Off - .1, MidX + Off + .1, Ds.R.Y0, Ds.R.Y1 };
      for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) AddWalkRects(W->CollidersMutable(Area), B, Cheek, FMath::Min(TopZ, GroundZ) - .4, FMath::Max(TopZ, GroundZ) + .9, Tag + TEXT(":cheek:") + L.Id);
     }
         }
   }
  }
  // Highest first, and before every floor a prop laid down (the old station's lobby among them).
  B.Floors.StableSort([](const FFloorRt& X, const FFloorRt& Y) { return FMath::Max(X.Y0, X.Y1) > FMath::Max(Y.Y0, Y.Y1); });
  LayFloors(B);

  // ---- what stands on the ground beside it: each seated on the land where it is, with what it holds of the walk and the truck
  if (!bCountyRadio) for (const FGroundProp& G : P.Ground)
  {
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
   C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes.FindRef(G.Part));
   NaniteGuard(C, P.Id, G.Part);
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
   C->SetReceivesDecals(false);
   C->RegisterComponent();
   // (the lowest of its corners, so nothing of it hangs in the air; its own foot is modelled a hand deep)
   double Y = GroundAt(W, P, G.X, G.Y);
   if (G.bRect) for (const double CX : { G.R.X0, G.R.X1 }) for (const double CY : { G.R.Y0, G.R.Y1 }) Y = FMath::Min(Y, GroundAt(W, P, CX, CY));
   C->SetWorldLocation(S47Three::ToUE(FVector(P.Root.X + G.X, Y, P.Root.Z - G.Y))); C->SetWorldRotation(FRotator(0, -G.Yaw, 0));
   W->AdoptNode(C, Parent, TEXT("town-remodel:ground:") + P.Id + TEXT(":") + G.Id);
   FrontIgnore.Add(C);
   if (!G.bRect) continue;
   for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) AddWalkRects(W->CollidersMutable(Area), B, G.R, -1e9 - P.Root.Y, 1e9 - P.Root.Y, Tag + TEXT(":ground:") + G.Id);
   B.Truck.Add(FS47Obstacle::Box(P.Root.X + G.R.X0, P.Root.X + G.R.X1, P.Root.Z - G.R.Y1, P.Root.Z - G.R.Y0));
  }

  // ---- look4: the front's walk, kerb, landings, paths, lot edges and oil
  if (!bCountyRadio && Stone)
  {
   int32 Decals = 0; LotLift = 0;
   const int32 Pieces = FrontKit(W, P, ParentComp, Parent, CubeMesh, Stone, Decals, &FrontIgnore);
   if (Pieces + Decals) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: front kit: %d slabs, kerbs and stain sheets, %d ground decals; lot surface up to %.2f m over the land"), *P.Id, Pieces, Decals, LotLift);
  }
  // (look6: -S47TownRemodelGroundLog: what the eye sees on the ground before the front, every 2 m out to 24 m: the component and its
  // first material, to find a tone step's owner)
  if (FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelGroundLog")) && W->GetWorld() && !P.bSide)
  {
   const double FX = P.Front > 0 ? P.Foot.X1 : P.Foot.X0;
   for (double Out = 2; Out <= 24; Out += 2) for (double Y = -12; Y <= 12; Y += 3)
   {
    const double G = GroundAt(W, P, FX + P.Front * Out, Y);
    const FVector T = P.World(FX + P.Front * Out, Y, 0);
    FHitResult Hit; FCollisionQueryParams Q(TEXT("S47TownRemodelGroundLog"), true);
    const bool bHit = W->GetWorld()->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(T.X, G + 3, T.Z)), S47Three::ToUE(FVector(T.X, G - 1, T.Z)), ECC_Visibility, Q);
    const UPrimitiveComponent* Hc = bHit ? Hit.GetComponent() : nullptr;
    const UMaterialInterface* Hm = Hc ? Hc->GetMaterial(0) : nullptr;
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s ground out %.0f across %.0f: land %.2f hit %s %.2f %s %s"), *P.Id, Out, Y, G, bHit ? TEXT("yes") : TEXT("no"), bHit ? Hit.ImpactPoint.Z / 100. : 0., Hc ? *Hc->GetName() : TEXT("-"), Hm ? *Hm->GetPathName() : TEXT("-"));
   }
  }

  // ---- the doors
  for (int32 I = 0; I < P.Doors.Num(); ++I)
  {
   const FDoor& Pd = P.Doors[I];
   FDoorRt Dr; Dr.Plan = I; Dr.bOpen = Pd.Start == TEXT("open") || (Pd.Leaves.IsEmpty() && !Pd.Locked());
   for (const FDoorLeaf& L : Pd.Leaves)
   {
    UStaticMeshComponent* C = bCountyRadio ? CountyParts.FindRef(FS47TownLevel::RemodelKey(P.Id, L.Part)) : nullptr;
    if (C)
    {
     C->SetMobility(EComponentMobility::Movable);
     C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
     C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
    }
    else
    {
     C = NewObject<UStaticMeshComponent>(W);
     C->SetupAttachment(bCountyRadio ? W->GetRootComponent() : ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes.FindRef(L.Part));
     C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
     C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
     C->SetReceivesDecals(false);
     C->RegisterComponent();
    }
    const int32 Node = W->AdoptNode(C, bCountyRadio ? INDEX_NONE : Parent, TEXT("town-remodel:") + L.Part);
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

  // ---- the Plaza's two poster prints (defect 1 of the look lift): the old FS47CinemaPosters' plane and materials
  // (/Game/Signal47/Art/CinemaPosters) hang in the new cases on the contract's anchors.
  if (P.Id == TEXT("cinema"))
  {
   UStaticMesh* Plane = LoadNamed<UStaticMesh>(PathPosterPlane, LOAD_NoWarn | LOAD_Quiet);
   for (const auto& Pr : CinemaPrints)
   {
    const FAnchor* A = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == Pr[0]; });
    UMaterialInterface* Mat = LoadNamed<UMaterialInterface>(PosterPath(Pr[1]), LOAD_NoWarn | LOAD_Quiet);
    if (!A || !Plane || !Mat) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel cinema: poster %s not hung (anchor %d, plane %d, material %d)"), Pr[0], A != nullptr, Plane != nullptr, Mat != nullptr); continue; }
    // (the frame's normal (nx, ny) is three (nx, 0, -ny), Unreal (nx, -ny, 0); the plane's x is its width, y its height downward, z its face)
    const FVector N = FVector(A->NX, -A->NY, 0).GetSafeNormal(), Down(0, 0, -1);
    UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
    C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Plane); C->SetMaterial(0, Mat);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
    C->RegisterComponent();
    C->SetWorldLocation(S47Three::ToUE(P.World(A->At.X + A->NX * .004, A->At.Y + A->NY * .004, A->At.Z)));
    C->SetWorldRotation(FRotationMatrix::MakeFromXY(FVector::CrossProduct(Down, N), Down).Rotator());
    // (the prints are 2:3, 1.61 m high as the old posters had them; never wider than the case)
    const double H = FMath::Min(1.61, A->H), Wd = FMath::Min(H * 2. / 3., A->W);
    C->SetWorldScale3D(FVector(Wd, H, 1));
    W->AdoptNode(C, Parent, FString(TEXT("town-remodel:poster:")) + Pr[0]);
   }
  }

  // ---- the film (look lift): _look.json film.pack names the frame pack; without it, or without the staged pack, the screen stays white
  if (const FAnchor* Sc = P.Anchors.FindByPredicate([](const FAnchor& K) { return K.Kind == TEXT("screen"); }))
  {
   const FString Pack = S47J::Str(S47J::Obj(Look(), TEXT("film")), TEXT("pack"));
   TSharedPtr<FFilm> F = MakeShared<FFilm>(); F->Tv.Pack = Pack;
   const FGlowRt* G = Pack.IsEmpty() ? nullptr : B.Glows.FindByPredicate([](const FGlowRt& K) { return K.Group == TEXT("show"); });
   if (G && G->Mid.IsValid() && F->Tv.Available())
   {
    F->Mid = G->Mid; F->At = P.World(Sc->At.X, Sc->At.Y, Sc->At.Z); F->Aspect = Sc->H > 0 ? Sc->W / Sc->H : 2.37;
    const FString HallId = S47J::Str(S47J::Obj(Look(), TEXT("film")), TEXT("room"), TEXT("hall"));
    if (const FRoom* Hall = P.Room(HallId)) F->Hall = Hall->R;
    B.Film = F;
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the film %s on the screen (%.1f x %.1f m) while the house is open"), *P.Id, *Pack, Sc->W, Sc->H);
   }
   else if (!Pack.IsEmpty()) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: no film (pack %s %s, show glow %d)"), *P.Id, *Pack, F->Tv.Available() ? TEXT("staged") : TEXT("not staged"), G != nullptr);
  }

  // ---- the lights (look4: _look.json's overrides and practicals first, once per plan)
  if (!B.bLookLights) { ApplyLookLights(B.Plan); B.bLookLights = true; }
  const bool bShaped = LightMode() == 1;
  const TSet<int32> Shadowed = bShaped ? ShadowPick(P) : TSet<int32>();
  int32 BoundLights = 0;
  for (int32 I = 0; I < P.Lights.Num(); ++I)
  {
   FLight& L = B.Plan.Lights[I];
   const FName Key(*FString::Printf(TEXT("S47TownLight_%s_%s"), *P.Id, *L.Id));
   ULocalLightComponent* C = nullptr;
   auto* Source = bCountyRadio ? W->CountyRadio.Get() : W->TownLevel.Get();
   if ((bShaped || bCountyRadio) && !P.bSide && Source)
   {
    const bool bDesk = L.Type == TEXT("point") && L.Fixture.Equals(TEXT("desk"), ESearchCase::IgnoreCase);
    const UClass* Expected = L.Type == TEXT("spot") || bDesk ? USpotLightComponent::StaticClass()
       : L.Type == TEXT("rect") || L.Type == TEXT("tube") ? URectLightComponent::StaticClass() : UPointLightComponent::StaticClass();
    C = Source->ClaimLight(Key, Expected, P.Room(L.Room) != nullptr, L.Lumens);
   }
   if (C)
   {
    // Feed the same live plan: room calibration, halo colour, shadow proximity and attached FX.
    // The authored component is already placed 8 cm below the plan's fixture.
    // E's live lamp and halo use their component transform. P.Root is
    // the legacy building, not a County E coordinate frame.
    if (auto* Frame = B.CountyFrame.Get())
    {
     const FVector At = Frame->GetComponentTransform().InverseTransformPosition(C->GetComponentLocation()) / 100.;
     L.At = FVector(At.X, -At.Y, At.Z + .08);
    }
    else if (!bCountyRadio)
    {
     const FVector Local = S47Three::ToThree(C->GetComponentLocation()) - P.Root;
     const FVector Fixture(Local.X, -Local.Z, Local.Y + .08);
     if (!Fixture.Equals(L.At, .00001)) L.At = Fixture;
    }
    if (C->LightColor != L.Color.ToFColor(true)) L.Color = C->GetLightColor();
    if (!Shadowed.Contains(I) && C->CastShadows) C->SetCastShadows(false);
    ++BoundLights;
   }
   else
   {
    if (bCountyRadio)
    {
     UE_LOG(LogS47TownRemodel, Error, TEXT("S47 County missing radio fixture %s, no legacy fallback"), *Key.ToString());
     continue;
    }
    if (bShaped) C = Shaped(W, P, L, Shadowed.Contains(I));
    else
    {
     if (L.Type == TEXT("spot")) { USpotLightComponent* S = NewObject<USpotLightComponent>(W); S->SetOuterConeAngle(42); S->SetInnerConeAngle(24); C = S; }
     else if (L.Type == TEXT("rect") || L.Type == TEXT("tube")) { URectLightComponent* R = NewObject<URectLightComponent>(W); R->SetSourceWidth(L.Type == TEXT("tube") ? 120.f : 60.f); R->SetSourceHeight(L.Type == TEXT("tube") ? 10.f : 30.f); R->SetBarnDoorAngle(88); C = R; }
     else C = NewObject<UPointLightComponent>(W);
     C->SetLightColor(L.Color); C->SetAttenuationRadius(float(L.Reach * 100)); C->SetCastShadows(L.bShadow);
    }
    C->ComponentTags.Add(Key); // ATMOS2: named for the night haze's beam list
    C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetIntensityUnits(ELightUnits::Lumens);
    C->SetIntensity(0);
    C->RegisterComponent();
    // (a fixture's glowing face is the point given: the light hangs a hand under it so the fixture does not shadow its own room)
    C->SetWorldLocation(S47Three::ToUE(PlanWorld(B, L.At.X, L.At.Y, L.At.Z - .08)));
    if (!C->IsA<UPointLightComponent>() || C->IsA<USpotLightComponent>())
    {
     const FVector Aim = L.bAim ? PlanWorld(B, L.Aim.X, L.Aim.Y, L.Aim.Z) : PlanWorld(B, L.At.X, L.At.Y, L.At.Z - 1);
     C->SetWorldRotation((S47Three::ToUE(Aim) - C->GetComponentLocation()).Rotation());
    }
   }
   const bool bExtHalo = L.Room.StartsWith(TEXT("outside")) && L.Type == TEXT("point") && L.On == TEXT("night") && !L.bPractical;
   const bool bCastShadows = C->CastShadows != 0;
   B.Lights.Add({ I, C, 0, double(GetTypeHash(L.Id) % 1000) * .0137, 0, bCastShadows, bCastShadows, bExtHalo });
  }
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47 Town lights: %s bound %d/%d mode=%d"), *P.Id, BoundLights, B.Lights.Num(), LightMode());
  // ---- the contract's effects (look lift): tonight the moths at the door lamps; every other kind is read and left for later
  for (const FFx& X : P.Fx)
   {
    if (X.Kind != TEXT("moths")) continue;
    const int32 Li = P.Lights.IndexOfByPredicate([&](const FLight& L) { return L.Id == X.Light; });
    if (Li < 0 || !P.Lights[Li].Room.StartsWith(TEXT("outside"))) continue;
    const FLight& L = P.Lights[Li];
    const FVector Ext = S47Moths::LampExtent(false);
    UNiagaraComponent* C = S47Moths::Attach(W, ParentComp, S47Three::ToUE(PlanWorld(B, L.At.X, L.At.Y, L.At.Z)) + FVector(0, 0, Ext.Z * .45 - 25), Ext, *FString::Printf(TEXT("TownRemodelMoths_%s_%s"), *P.Id, *X.Id));
    if (!C) break; // (S47Fx::Make has said why: -S47FxOff or no system)
    const int32 Rt = B.Lights.IndexOfByPredicate([Li](const FLightRt& R) { return R.Plan == Li; });
    B.Fx.Add({ Rt, C, false });
   }
  // ---- look2: the rest of the contract's effects (NIAGARA.md 3, the project's own systems): the projector's beam, haze, steam, motes.
  // Made deactivated; DriveFx2 lights the nearest few that are wanted.
  for (const FFx& X : P.Fx)
   {
    FFx2Rt R; R.Id = X.Id; R.Kind = X.Kind; R.Room = X.Room;
    const auto AnchorAt = [&](const FString& Id, FVector& Out) { const FAnchor* A = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == Id; }); if (A) Out = S47Three::ToUE(PlanWorld(B, A->At.X, A->At.Y, A->At.Z)); return A != nullptr; };
    if (X.bAt) R.At = S47Three::ToUE(PlanWorld(B, X.At.X, X.At.Y, X.At.Z));
    if (X.Extent.X > 0) R.Ext = FVector(X.Extent.X, X.Extent.Y, X.Extent.Z) * 100;
    const TCHAR* Sys = nullptr;
    if (X.Kind == TEXT("projector_beam")) { if (!AnchorAt(X.From, R.At) || !AnchorAt(X.To, R.To)) continue; Sys = S47FxPass::BeamDust; }
    else if (X.Kind == TEXT("haze") || X.Kind == TEXT("steam")) { if (!X.bAt) continue; Sys = S47FxPass::Smoke; }
    else if (X.Kind == TEXT("motes"))
    {
     if (!X.bAt && !X.Light.IsEmpty())
     {
      const int32 Li = P.Lights.IndexOfByPredicate([&](const FLight& L) { return L.Id == X.Light; });
      if (Li < 0) continue;
      R.Light = B.Lights.IndexOfByPredicate([Li](const FLightRt& K) { return K.Plan == Li; });
      R.At = S47Three::ToUE(PlanWorld(B, P.Lights[Li].At.X, P.Lights[Li].At.Y, P.Lights[Li].At.Z - .9)); R.Ext = FVector(90, 90, 80);
     }
     else if (!X.bAt) continue;
    }
    else continue;
    UNiagaraComponent* C = X.Kind == TEXT("motes") ? S47Moths::Attach(W, ParentComp, R.At, R.Ext, *FString::Printf(TEXT("TownRemodelMotes_%s_%s"), *P.Id, *X.Id))
     : S47FxPass::Make(W, ParentComp, Sys, *FString::Printf(TEXT("TownRemodelFx_%s_%s"), *P.Id, *X.Id));
    if (!C) continue;
    if (X.Kind != TEXT("motes")) C->SetWorldLocation(R.At);
    if (X.Kind == TEXT("projector_beam")) C->SetWorldRotation((R.To - R.At).Rotation());
    C->Deactivate();
    // look3: the motes alone never showed in a picture. A faint shaft you can see: soft planes (a raised cosine both ways, so the plane's
    // UV direction does not matter) crossed flat and upright, overlapping by half along the beam so they sum to an even light; each as wide
    // as the beam is there (port to the screen's picture), brighter where it is narrow; the last plane stops short of the screen, so no
    // lit box hangs round the picture (look3 M1). Unlit, additive,
    // two-sided (the web's M_Web_Unlit_Add_2S); level in Color from DriveFx2, the shape's brightness in the instances' colour.
    if (X.Kind == TEXT("projector_beam"))
    {
     const FAnchor* A0 = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == X.From; });
     const FAnchor* A1 = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == X.To; });
     UStaticMesh* PlaneMesh = LoadNamed<UStaticMesh>(PathPlane);
     UMaterialInterface* AddBase = LoadNamed<UMaterialInterface>(PathAdd);
     if (A0 && A1 && PlaneMesh && AddBase)
     {
      constexpr int32 TexN = 64;
      TArray<FColor> Px; Px.SetNumUninitialized(TexN * TexN);
      for (int32 Y = 0; Y < TexN; ++Y) for (int32 X2 = 0; X2 < TexN; ++X2)
      {
       const double U = (X2 + .5) / TexN, V = (Y + .5) / TexN;
       const double Val = (.5 - .5 * FMath::Cos(2 * PI * U)) * (.5 - .5 * FMath::Cos(2 * PI * V));
       const uint8 G = uint8(FMath::RoundToInt(255 * FMath::Pow(Val, 1 / 2.2)));      // sRGB: decodes to the raised cosine
       Px[Y * TexN + X2] = FColor(G, G, G, 255);
      }
      R.ShaftTex.Reset(S47Image::FromPixels(Px, TexN, TexN));
      UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(AddBase, W);
      D->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black);
      D->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0)); D->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, 1, 0, 0));
      D->SetScalarParameterValue(TEXT("UseMap"), 1.f); D->SetTextureParameterValue(TEXT("Map"), R.ShaftTex.Get());
      D->SetScalarParameterValue(TEXT("UseInstanceColor"), 1.f);
      UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(W, *FString::Printf(TEXT("TownRemodelBeamShaft_%s_%s"), *P.Id, *X.Id));
      I->SetStaticMesh(PlaneMesh); I->SetMobility(EComponentMobility::Movable); I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
      I->SetCastShadow(false); I->SetMaterial(0, D); I->NumCustomDataFloats = 3;
      I->SetupAttachment(ParentComp); I->RegisterComponent();
      const FVector Dir = (R.To - R.At).GetSafeNormal(); const double Len = FVector::Dist(R.At, R.To);
      const FQuat Q(Dir.Rotation());
      constexpr int32 N = 8;
      const double W0 = FMath::Max(A0->W, A0->H) * 100, Wide = A1->W * 100, High = A1->H * 100;
      for (int32 Flat = 0; Flat < 2; ++Flat)
       for (int32 K = 1; K < N; ++K)       // (none centred on the port, half of it would hang back in the booth; none on the screen)
       {
        const double T = double(K) / N, Wd = FMath::Lerp(W0, Flat ? Wide : High, T), Mid = FMath::Lerp(W0, Flat ? Wide : High, .5);
        const FQuat Qi = Q * FQuat(FVector::XAxisVector, Flat ? 0. : PI / 2);
        const int32 Ix = I->AddInstance(FTransform(Qi, R.At + Dir * Len * T, FVector(2 * Len / N / 100, Wd / 100, 1)), true);
        const float Br = float(FMath::Min(2.5, FMath::Pow(Mid / Wd, .8)));
        I->SetCustomDataValue(Ix, 0, Br * .9f); I->SetCustomDataValue(Ix, 1, Br * .95f); I->SetCustomDataValue(Ix, 2, Br);
       }
      I->SetVisibility(false);
      R.Shaft = I; R.ShaftMid = D;
     }
    }
    R.C = C; B.Fx2.Add(R);
   }
  // ---- look2: the night's ground haze (LUMEN.md 11, outside): one local fog volume round the footing, low and thin; the star sky is
  // above it. Driven by the dark and the player's distance (DriveFx2).
  {
   ULocalFogVolumeComponent* F = NewObject<ULocalFogVolumeComponent>(W, *FString::Printf(TEXT("TownRemodelHaze_%s"), *P.Id));
   F->SetupAttachment(ParentComp); F->RegisterComponent();
   const double CX = (P.Foot.X0 + P.Foot.X1) / 2, CY = (P.Foot.Y0 + P.Foot.Y1) / 2, R = .5 * FMath::Sqrt(FMath::Square(P.Foot.X1 - P.Foot.X0) + FMath::Square(P.Foot.Y1 - P.Foot.Y0)) + 9;
   const FVector HazeAt = bCountyRadio ? PlanWorld(B, CX, CY, .3) : FVector(P.Root.X + CX, GroundAt(W, P, CX, CY) + .3, P.Root.Z - CY);
   F->SetWorldLocation(S47Three::ToUE(HazeAt));
   F->SetWorldScale3D(FVector(R / 5, R / 5, .7));
   F->SetFogPhaseG(.6f); F->SetHeightFogFalloff(400.f); F->SetFogAlbedo(FLinearColor(.62f, .64f, .72f));
   F->SetRadialFogExtinction(0.f); F->SetHeightFogExtinction(0.f); F->SetVisibility(false);
   B.Haze = F;
  }
  // ---- look2: interior exposure (LUMEN.md 3, exposure only: no grade, grain or vignette): _look.json exposure.<building>.<room or *>
  // in EV over the game's own bias, a box per room (or the footprint inset 0.3 m) with a 0.7 m blend. s47.TownRemodelExposure 0: none.
  // LOOK-VOLUMES-20261123: never drawn until now (the box had no body); with M_StationLook here, the EV is a trim after the tone pass
  // with the sky kept instead of the bias (no exposure trim: still no grade, grain or vignette), drawn while its place's switch is on
  // (s47.look.PPCinema, PPFeed, PPSheriff; Update gives the box its body). Without the material the box keeps the bias and stays dead.
  B.Exposure.Reset();
   if (const TSharedPtr<FJsonObject> Ex = S47J::Obj(S47J::Obj(Look(), TEXT("exposure")), *P.Id))
   {
    const FPostProcessSettings* G = W->GetGraphicsPostProcess();
    const float Global = G && G->bOverride_AutoExposureBias ? G->AutoExposureBias : 0.f;
    for (const auto& Pair : Ex->Values)
    {
     const double Ev = Pair.Value->AsNumber();
     const FString Key(Pair.Key);
     const FRoom* Rm = Key == TEXT("*") ? nullptr : P.Room(Key);
     if (Key != TEXT("*") && !Rm) continue;
     const FBox4 Bx = Rm ? Rm->R : P.Foot.Grown(-.3);
     const double Z0 = Rm ? Rm->Floor - .2 : -1, Z1 = Rm ? Rm->Ceiling + .2 : P.Height;
     UBoxComponent* Box = NewObject<UBoxComponent>(W, *FString::Printf(TEXT("TownRemodelExposureBox_%s_%s"), *P.Id, *Key));
     Box->SetupAttachment(ParentComp); Box->SetMobility(EComponentMobility::Movable); Box->SetCollisionEnabled(ECollisionEnabled::NoCollision); Box->SetGenerateOverlapEvents(false);
     Box->SetBoxExtent(FVector((Bx.X1 - Bx.X0) * 50, (Bx.Y1 - Bx.Y0) * 50, (Z1 - Z0) * 50)); Box->RegisterComponent();
     Box->SetWorldLocation(S47Three::ToUE(PlanWorld(B, (Bx.X0 + Bx.X1) / 2, (Bx.Y0 + Bx.Y1) / 2, (Z0 + Z1) / 2)));
     if (const UStaticMeshComponent* Frame = B.CountyFrame.Get()) Box->SetWorldRotation(Frame->GetComponentQuat());
     UPostProcessComponent* Pp = NewObject<UPostProcessComponent>(W, *FString::Printf(TEXT("TownRemodelExposure_%s_%s"), *P.Id, *Key));
     Pp->SetupAttachment(Box); Pp->bUnbound = false; Pp->bEnabled = true; Pp->Priority = Rm ? 11.f : 10.f; Pp->BlendRadius = 70.f; Pp->BlendWeight = 1.f;
     Pp->Settings.bOverride_AutoExposureBias = true; Pp->Settings.AutoExposureBias = Global + float(Ev);
     FExposureRt& X = B.Exposure.AddDefaulted_GetRef();
     X.Room = Key; X.Ev = Ev; X.Box = Box; X.Pp = Pp;
     const FTrim T = TrimOf(Ev);
     if (UMaterialInterface* Mat = PPSwitch(P.Id) ? TrimMaterial() : nullptr)
     {
      UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Mat, W);
      Mid->SetVectorParameterValue(TEXT("Gain"), FLinearColor(float(T.Gain), float(T.Gain), float(T.Gain)));
      Mid->SetVectorParameterValue(TEXT("Gamma"), FLinearColor(float(T.Gamma), float(T.Gamma), float(T.Gamma)));
      Mid->SetScalarParameterValue(TEXT("SkyKeep"), float(TrimSkyKeep));
      Pp->Settings.bOverride_AutoExposureBias = false;
      Pp->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Mid));
      X.Mid = Mid;
     }
     Pp->RegisterComponent();
     UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: exposure %+.2f EV in %s (over the game's %.2f)%s"), *P.Id, Ev, *Key, Global,
      X.Mid.IsValid() ? *FString::Printf(TEXT("; drawn as a trim after the tone pass (gain %.3f, gamma %.3f, SkyKeep %.0f) while %s is 1"), T.Gain, T.Gamma, TrimSkyKeep, LookVolumeCvar(P.Id))
       : PPSwitch(P.Id) ? TEXT("; M_StationLook with SkyKeep is not here: never drawn, as before") : TEXT("; no switch for this building: never drawn, as before"));
    }
   }
  const int32 Strips = !bCountyRadio ? GroundStrips(W, P, ParentComp) : 0;
  if (Strips) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: %d ground decals at the footing (soil band, corners, doors)"), *P.Id, Strips);
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s ON (contract %s): %d parts, %d rooms, %d walls, %d furniture, %d doors, %d floors, %d lights, %d glows; %d old walk boxes taken out"),
   *P.Id, *P.Revision, P.Parts.Num(), P.Rooms.Num(), P.Walls.Num(), P.Furniture.Num(), P.Doors.Num(), B.Floors.Num(), B.Lights.Num(), B.Glows.Num(), Gone);
  return true;
 }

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
  double K = On == TEXT("always") ? 1 : On == TEXT("open") ? (bOpen ? 1 : 0) : On == TEXT("night") ? Dark : On == TEXT("sign") ? (bOpen || B.bShowForced || !P.bSignToClosing ? Dark : 0) : On == TEXT("show") ? (bOpen || B.bShowForced ? (bInside ? .25 : 1) : 0) : On == TEXT("onair") ? (OnAirNow() ? 1 : 0) : 0;
  // The room's lamp switch in S47CalicheAccess: the town's power (a blackout, a flicker) and, inside, whether anyone is in (NPC-DAY).
  // (look lift: a house's business-hours lights burn while it is open, whoever is in; the town's power still holds them. Before, the
  // substation's whole interior went dark at noon whenever the deputy was out on the road.)
  if (bInside) K *= On == TEXT("open") && LightMode() == 1 ? S47CalicheAccess::TownLampLevel() : S47CalicheAccess::LampLevel(P.D->Access);
  else if (On != TEXT("always")) K *= FMath::Clamp(S47CalicheAccess::TownLampLevel(), 0., 1.5);
  return K;
 }
  void SyncExtHalo(FLightRt& Rt, const FLight& Pl, double LevelK, double DarkK)
 {
  if (!Rt.bExtHalo) return;
  ULocalLightComponent* LightComp = Rt.Light.Get();
  if (!LightComp) return;
  const float GlowLevel = DarkK > 0.01 ? float(FMath::Clamp(LevelK, 0., 1.5)) : 0.f;
  const bool bShow = GlowLevel > 0.002f;
  if (bShow && !Rt.Halo.IsValid())
  {
   static TWeakObjectPtr<UMaterialInterface> GlowBase;
   static bool bGlowTried = false;
   if (!GlowBase.IsValid() && !bGlowTried)
   {
    bGlowTried = true;
    GlowBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
   }
   if (UMaterialInterface* BaseMat = GlowBase.Get())
   {
    UMaterialBillboardComponent* Hb = NewObject<UMaterialBillboardComponent>(LightComp->GetOwner());
    Hb->SetupAttachment(LightComp);
    Hb->SetMobility(EComponentMobility::Movable);
    Hb->SetRelativeLocation(FVector(0.f, 0.f, 5.f)); // 5 cm above light component = 3 cm below L.At (on the bulb/lens face)
    UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMat, LightComp->GetOwner());
    Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black);
    Mid->SetScalarParameterValue(TEXT("Brightness"), 1.f);
    Hb->AddElement(Mid, nullptr, false, 16.f, 16.f, nullptr);
    Hb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Hb->SetCastShadow(false);
    Hb->bVisibleInRayTracing = false;
    Hb->bVisibleInReflectionCaptures = false;
    Hb->bVisibleInRealTimeSkyCaptures = false;
    Hb->SetVisibility(false);
    Hb->RegisterComponent();
    Rt.Halo = Hb;
    Rt.HaloMid = Mid;
   }
  }
  if (UMaterialInstanceDynamic* Mid = Rt.HaloMid.Get(); Mid && bShow)
  {
   const FLinearColor Want(Pl.Color.R * (0.20f * GlowLevel), Pl.Color.G * (0.20f * GlowLevel), Pl.Color.B * (0.20f * GlowLevel), 1.f);
   if (!Mid->K2_GetVectorParameterValue(TEXT("Color")).Equals(Want, 0.0005f)) Mid->SetVectorParameterValue(TEXT("Color"), Want);
  }
  if (UMaterialBillboardComponent* Hb = Rt.Halo.Get(); Hb && Hb->GetVisibleFlag() != bShow) Hb->SetVisibility(bShow);
 }
   double PracticalLevel(const FBuilt& B, const FString& On, double Dark)
 {
  const double K = On == TEXT("onair") ? (OnAirNow() ? 1 : 0) : On == TEXT("closed") ? (B.bOpenNow ? 0 : Dark) : On == TEXT("night") ? Dark : On == TEXT("always") ? 1 : 0;
  return K * S47CalicheAccess::TownLampLevel();
 }
 void ApplyLights(US47Main* M, FBuilt& B)
 {
  const double Hour = M->Story ? FMath::Fmod(M->Story->Clock() / 3600., 24.) : 12;
  const double Dark = M->Web ? M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1) : 1;
  TMap<FString, double> RoomK;
  const bool bShaped = LightMode() == 1;
  // Mode 1: the lumens on in each room (weighted by how lit), against all the room has, give the room's factor (LUMEN.md 2).
  TMap<FString, double> On, All;
  TArray<double> Ks; Ks.SetNum(B.Lights.Num());
  for (int32 I = 0; I < B.Lights.Num(); ++I)
  {
   const FLight& Pl = B.Plan.Lights[B.Lights[I].Plan];
   if (Pl.bPractical) { Ks[I] = PracticalLevel(B, Pl.On, Dark); continue; } // (look4: not in its room's sums)
   Ks[I] = B.bArchiveReading && Pl.Room == TEXT("archive") ? 1. : LevelOf(B, Pl.On, !Pl.Room.StartsWith(TEXT("outside")), Hour, Dark);
   On.FindOrAdd(Pl.Room) += Pl.Lumens * Ks[I]; All.FindOrAdd(Pl.Room) += Pl.Lumens;
  }
  TMap<FString, double> Factor;
  if (bShaped)
   for (const auto& Pair : On)
   {
    const FRoom* R = B.Plan.Room(Pair.Key);
    if (!R) { Factor.Add(Pair.Key, LookNum(TEXT("exterior_share"), .12)); continue; }
    // The room is calibrated once, with every lamp of it on: then it reaches its level, and a lamp left on alone at night gives its
    // own share of that (its corner lit, the rest dark), as a real room does. A contract's night_lux overrides that for a room whose
    // night lamp should light it to a level of its own.
    const bool bNight = Pair.Value < .5 * All.FindRef(Pair.Key);
    // (look2: a night lux may also come from _look.json night_lux.<building>.<room>: the feed's store and bay bulbs that should light)
    const double LookNight = S47J::Num(S47J::Obj(S47J::Obj(Look(), TEXT("night_lux")), *B.Plan.Id), *R->Id, -1);
    const double NightLux = R->NightLux >= 0 ? R->NightLux : LookNight;
    const double Lux = B.bArchiveReading && R->Id == TEXT("archive") ? 3.5 : bNight && NightLux >= 0 ? NightLux : R->Lux >= 0 ? R->Lux : LookLux(B.Plan.Id, *R);
    const double Area = FMath::Max(1., (R->R.X1 - R->R.X0) * (R->R.Y1 - R->R.Y0));
    const double Over = bNight && NightLux >= 0 ? Pair.Value : All.FindRef(Pair.Key);
    const double F = Pair.Value > 1 && Over > 1 ? FMath::Clamp(Lux * Area / (.5 * Over), .01, 1.) : 0;
    Factor.Add(Pair.Key, F);
    // (one line per room on initial log, zero crossing, night state flip, or meaningful factor step >= 0.05)
    double& Was = B.LastFactor.FindOrAdd(Pair.Key, -1);
    bool& WasNight = B.LastNight.FindOrAdd(Pair.Key, bNight);
    if (Was < 0 || (Was <= 0) != (F <= 0) || WasNight != bNight || FMath::Abs(Was - F) >= 0.05)
    {
     Was = F;
     WasNight = bNight;
     UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s room %s: %.1f m2, %.0f lm on of %.0f, lux %.2f%s, factor %.3f"), *B.Plan.Id, *Pair.Key, Area, Pair.Value, All.FindRef(Pair.Key), Lux, bNight ? TEXT(" (night)") : TEXT(""), F);
    }
   }
  for (int32 I = 0; I < B.Lights.Num(); ++I)
  {
   FLightRt& L = B.Lights[I];
   const FLight& Pl = B.Plan.Lights[L.Plan];
   const double K = Ks[I];
   if (!Pl.bPractical) // (look4: a lamp left burning does not light the room's ceiling fixtures)
   {
    RoomK.FindOrAdd(Pl.Room) = FMath::Max(RoomK.FindRef(Pl.Room), K);
    B.RoomLevel.FindOrAdd(Pl.Room) = RoomK[Pl.Room];
   }
   // (outside, a spot on a sign stands half a metre from it: its share is the exterior_spot_share, else the goosenecks burn white
   // discs into the lettering)
   const double Room = Pl.bPractical ? LookNum(TEXT("practical_share"), .12) : bShaped && Pl.Room.StartsWith(TEXT("outside")) && Pl.Type == TEXT("spot") ? LookNum(TEXT("exterior_spot_share"), .05) : Factor.FindRef(Pl.Room);
   const double Share = bShaped ? Room : Pl.Type == TEXT("rect") || Pl.Type == TEXT("tube") ? .06 : .1;
   L.Base = Pl.Lumens * K * Share; L.K = K;
   if (ULocalLightComponent* C = L.Light.Get()) { C->SetIntensity(float(L.Base)); C->SetVisibility(K > .001); }
   SyncExtHalo(L, Pl, K, Dark);
   // (look6: -S47TownRemodelLightLog writes every lit light at each change, to find what burns when)
   if (K > .001 && FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelLightLog")))
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s light %s (%s, %s%s) K %.3f base %.1f hour %.2f dark %.3f"), *B.Plan.Id, *Pl.Id, *Pl.Room, *Pl.On, Pl.bPractical ? TEXT(", practical") : TEXT(""), K, L.Base, Hour, Dark);
  }
  for (const FGlowRt& G : B.Glows)
   if (UMaterialInstanceDynamic* Mid = G.Mid.Get())
   {
    const double K = G.Group.StartsWith(TEXT("room:")) ? RoomK.FindRef(G.Group.Mid(5), 1.) : LevelOf(B, G.Group, false, Hour, Dark);
    const_cast<FGlowRt&>(G).Now = G.Base * float(K);
    if (!G.bNeon) Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), G.Now); // (NEON-20261119: a neon glow is set by DriveNeon, each frame)
       }
     }

  double FlickerAt(const FString& Name, double T)
 {
  const auto Hash = [](double X) { return FMath::Frac(FMath::Sin(X * 12.9898) * 43758.5453); };
  if (Name == TEXT("tube")) return AS47Props::TubeAt(T);
  if (Name == TEXT("dying"))
  {
   // holds at 0.55, surges to full for a tenth of a second, then cuts out for 0.3 to 2 s; a new cycle every seven seconds
   const double Cycle = FMath::FloorToDouble(T / 7), Pc = T - Cycle * 7, Cut = .3 + 1.7 * Hash(Cycle);
   return Pc < .1 ? 1. : Pc < .1 + Cut ? 0. : .55;
  }
  if (Name == TEXT("neon"))
  {
   const double Cycle = FMath::FloorToDouble(T / 45), Pc = T - Cycle * 45;
   if (Pc > 20 + 20 * Hash(Cycle) && Pc < 20.25 + 20 * Hash(Cycle)) return .3;
   return 1 - .06 * Hash(FMath::FloorToDouble(T * 40));
  }
  return 1;
 }
 double FlickerClock = 0;
   void DriveFilm(US47Main* M)
 {
  const double Dt = M->bPausedByMenu ? 0 : FApp::GetDeltaTime();
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn || !B.Film) continue;
   FFilm& F = *B.Film;
   UMaterialInstanceDynamic* Mid = F.Mid.Get();
   const FGlowRt* G = B.Glows.FindByPredicate([&](const FGlowRt& K) { return K.Mid == F.Mid; });
   const bool bShow = Mid && G && G->Now.GetMax() > .001f && !B.bShowForced; // (SCEN-SHADOWMAN-20261121: run by itself, the screen is a blank white frame: no film)
   if (bShow != F.bShowing)
   {
    F.bShowing = bShow;
    if (Mid) Mid->SetScalarParameterValue(TEXT("TextureAmount"), bShow && F.Tex ? 1.f : 0.f);
    if (!bShow) F.Tv.Silence();
   }
   if (!bShow) continue;
   FVector Me = M->Player
    ? (M->Player->bCameraHeld ? S47Three::ToThree(M->Player->EyeUE()) : FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z))
    : FVector::ZeroVector;
   if (UWorld* W = M->Web ? M->Web->GetWorld() : nullptr)
   {
    if (APlayerController* PC = W->GetFirstPlayerController())
    {
     if (PC->GetViewTarget() && PC->GetViewTarget() != M->Player.Get())
     {
      FVector EyeUE; FRotator ViewRot;
      PC->GetPlayerViewPoint(EyeUE, ViewRot);
      Me = S47Three::ToThree(EyeUE);
     }
    }
   }
   const FVector MeB = ToLocalB(B, Me);
   const bool bIn = M->Player && F.Hall.In(MeB.X, MeB.Y);
   const double Level = FVector::Dist(Me, F.At) < 30 ? S47J::Num(S47J::Obj(Look(), TEXT("film")), TEXT("level"), .5) : 0;
   F.Tv.Update(Dt, M->Audio.Get(), F.At, Level, !bIn);
   // Gate CPU frame decode and GPU texture upload to Caliche within 65 m once the initial texture exists (TOWN-MEASURE L32).
   const FString Area = M->Web ? M->Web->Area() : FString();
   const bool bNear = !M->Player || ((Area == TEXT("road") || Area == TEXT("diner")) && FVector::DistSquared(Me, F.At) <= 65.0 * 65.0);
   if (!bNear && F.Tex) continue;
   const int32 Index = F.Tv.FrameIndex();
   if (Index == F.Painted) continue;
   constexpr int32 TW = 1136, TH = 480; // (look2: the 640x480 pack at about one to one, pillarboxed in the 2.37 screen)
   TArray<FColor> Px;
   if (!F.Tv.Frame(Px, TW, TH, F.Aspect) || Px.Num() != TW * TH) continue;
   F.Painted = Index;
   if (!F.Tex)
   {
    F.Tex.Reset(S47Image::FromPixels(Px, TW, TH));
    if (F.Tex) { Mid->SetTextureParameterValue(TEXT("FaceTex"), F.Tex.Get()); Mid->SetScalarParameterValue(TEXT("TextureAmount"), 1.f); }
    continue;
   }
   FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, TW, TH);
   uint8* Data = static_cast<uint8*>(FMemory::Malloc(Px.Num() * sizeof(FColor)));
   FMemory::Memcpy(Data, Px.GetData(), Px.Num() * sizeof(FColor));
   F.Tex->UpdateTextureRegions(0, 1, Region, TW * sizeof(FColor), sizeof(FColor), Data, [](uint8* Src, const FUpdateTextureRegion2D* R) { FMemory::Free(Src); delete R; });
  }
 }
   void DriveFx(US47Main* M)
 {
  const FVector Eye = M->Player ? FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z) : FVector::ZeroVector;
  TArray<TPair<double, FFxRt*>> Near;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   for (FFxRt& X : B.Fx)
   {
    const FLightRt* L = B.Lights.IsValidIndex(X.Light) ? &B.Lights[X.Light] : nullptr;
    const UNiagaraComponent* C = X.C.Get();
    if (!L || !C) continue;
    const double D = FVector::Dist(S47Three::ToThree(C->GetComponentLocation()), Eye);
    if (L->K > .02 && D < 60) Near.Emplace(D, &X);
   }
  }
  Near.Sort([](const TPair<double, FFxRt*>& A, const TPair<double, FFxRt*>& B) { return A.Key < B.Key; });
  TSet<FFxRt*> Want; for (int32 I = 0; I < Near.Num() && I < 8; ++I) Want.Add(Near[I].Value);
  const S47Weather::FLive& Live = S47Weather::Live();
  const bool bLow = M->Flow && M->Flow->Graphics.Effects == 0;
  for (auto& Pair : Built)
   for (FFxRt& X : Pair.Value.Fx)
   {
    UNiagaraComponent* C = X.C.Get();
    if (!C) continue;
    FS47StationInsects::FIn In;
    In.Lit = Pair.Value.Lights.IsValidIndex(X.Light) ? Pair.Value.Lights[X.Light].K : 0; In.bLow = bLow;
    if (Live.bOn) { In.Wind = Live.Wind; In.Rain = Live.Rain; In.Dust = Live.Dust; }
    const bool bNow = Want.Contains(&X) && FS47StationInsects::InsectRate(In) > 0;
    if (bNow != X.bOn) { X.bOn = bNow; if (bNow) C->Activate(true); else C->Deactivate(); }
    if (bNow) S47Moths::Drive(C, In, S47Moths::LampShare(false));
   }
 }
   double GroupMul(const FBuilt& B, const FString& On, const FString& Room, double Now, double Phase)
 {
  if ((Now < B.BlackoutUntil || B.bWaveDark) && On != TEXT("always")) return 0;
  double K = 1;
  for (const FString& Key : { On, Room.IsEmpty() ? FString() : TEXT("room:") + Room, FString(TEXT("*")) })
   if (const FGroupOv* O = Key.IsEmpty() ? nullptr : B.Ov.Find(Key))
   {
    K *= O->Level;
    if (!O->Curve.IsEmpty() && Now < O->CurveUntil) K *= FlickerAt(O->Curve, Now + Phase);
   }
  return K;
 }
 void Flicker(US47Main* M)
 {
  const double Dt = M->bPausedByMenu ? 0 : FApp::GetDeltaTime();
  FlickerClock += Dt;
  const bool bCurves = LightMode() == 1;
  // (the street's lamp wave: the lamp nearest each front goes at WaveStart + k * WAVE_STEP and is out WAVE_HOLD seconds)
  const FS47Town* Town = M->TownLayer ? M->TownLayer->Town.Get() : nullptr;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   bool bWave = false;
   if (Town)
   {
    if (B.WaveLamp < 0)
    {
     const TArray<FVector> Order = Town->WaveOrder();
     const FVector Mid = PlanWorld(B, (B.Plan.Foot.X0 + B.Plan.Foot.X1) / 2, (B.Plan.Foot.Y0 + B.Plan.Foot.Y1) / 2, 0);
     double Best = 1e9;
     for (int32 I = 0; I < Order.Num(); ++I) { const double D = FMath::Abs(Order[I].Z - Mid.Z); if (D < Best) { Best = D; B.WaveLamp = I; } }
    }
    const double W = M->T - Town->WaveStart() - B.WaveLamp * FS47Town::WAVE_STEP - .4;
    bWave = B.WaveLamp >= 0 && W >= 0 && W < FS47Town::WAVE_HOLD - .8;
   }
   if (bWave != B.bWaveDark) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the lamp wave %s"), *B.Plan.Id, bWave ? TEXT("puts it out") : TEXT("passes; lit again"));
   B.bWaveDark = bWave;
   // the fades
   for (auto It = B.Ov.CreateIterator(); It; ++It)
   {
    FGroupOv& O = It.Value();
    O.Level = O.Rate > 0 ? FMath::FInterpConstantTo(O.Level, O.Target, Dt, O.Rate) : O.Target;
    if (O.Level == 1 && O.Target == 1 && (O.Curve.IsEmpty() || FlickerClock >= O.CurveUntil)) It.RemoveCurrent();
   }
   const bool bHooks = !B.Ov.IsEmpty() || FlickerClock < B.BlackoutUntil || B.bWaveDark;
   const bool bAll = bHooks || B.bOvWas; // (one pass more when they end: every light back to its own)
   B.bOvWas = bHooks;
   const double Dark = M->Web ? M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1) : 1.;
   for (FLightRt& L : B.Lights)
   {
    const FLight& Pl = B.Plan.Lights[L.Plan];
    const bool bCurve = bCurves && !Pl.Flicker.IsEmpty() && Pl.Flicker != TEXT("hum") && L.Base > 0;
    if (!bCurve && !bAll) continue;
    const double K = (bCurve ? FlickerAt(Pl.Flicker, FlickerClock + L.Phase) : 1.) * GroupMul(B, Pl.On, Pl.Room, FlickerClock, L.Phase);
    if (ULocalLightComponent* C = L.Light.Get()) C->SetIntensity(float(L.Base * K));
    SyncExtHalo(L, Pl, L.K * K, Dark);
    if (bCurve && !Pl.GlowSlot.IsEmpty()) for (const FGlowRt& G : B.Glows) if (G.Slot == Pl.GlowSlot && !G.bNeon) if (UMaterialInstanceDynamic* Mid = G.Mid.Get()) Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), G.Now * float(K));
   }
   if (bAll)
    for (const FGlowRt& G : B.Glows)
     if (UMaterialInstanceDynamic* Mid = G.Mid.Get(); Mid && !G.bNeon)
     {
      const bool bRoom = G.Group.StartsWith(TEXT("room:"));
      Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), G.Now * float(GroupMul(B, bRoom ? FString() : G.Group, bRoom ? G.Group.Mid(5) : FString(), FlickerClock, 0)));
     }
  }
 }
    void DriveNeon(US47Main* M)
 {
  const bool bOn = S47Neon::On();
  const double Dark = M->Web ? M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1) : 1;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   for (FGlowRt& G : B.Glows)
   {
    if (!G.bNeon) continue;
    UMaterialInstanceDynamic* Mid = G.Mid.Get();
    if (!Mid) continue;
    const double Hook = GroupMul(B, G.Group, FString(), FlickerClock, 0);
    const double Tube = S47Neon::TubeAt(G.Tube, FlickerClock, G.Seed);
    Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), (bOn ? S47Neon::Tone(G.Now) : G.Now) * float(Hook * Tube));
    if (G.Core >= 0) { const float C = S47Neon::Core(G.Core); if (C != G.CoreSet) { G.CoreSet = C; Mid->SetScalarParameterValue(TEXT("Core"), C); } }
   }
   for (FNeonRt& N : B.Neon)
   {
    double Sum = 0;
    for (const int32 I : N.Glows)
    {
     const FGlowRt& G = B.Glows[I];
     const float Pb = FMath::Max3(G.Base.R, G.Base.G, G.Base.B), Pn = FMath::Max3(G.Now.R, G.Now.G, G.Now.B);
     Sum += (Pb > 1e-4f ? Pn / Pb : 0) * GroupMul(B, G.Group, FString(), FlickerClock, 0) * S47Neon::TubeAt(G.Tube, FlickerClock, G.Seed);
    }
    N.Sign.Drive(N.Glows.IsEmpty() ? 0 : Sum / N.Glows.Num(), Dark);
    // (the sign's part at its full detail while the neon is on: its LOD2 has no tube sections at all, so from across the street the
    // letters were bare cream enamel; the blade is 913 triangles, the marquee 13k; s47.neon 0 gives the imported LODs back)
    if (UStaticMeshComponent* Pc = N.Part.Get(); Pc && Pc->ForcedLodModel != (bOn ? 1 : 0)) Pc->SetForcedLodModel(bOn ? 1 : 0);
   }
  }
 }
  void DriveFx2(US47Main* M)
 {
  const FVector Eye = M->Player ? S47Three::ToUE(FVector(M->Player->Pos.X, M->Player->FloorY + 1.6, M->Player->Pos.Z)) : FVector::ZeroVector;
  const double Dark = M->Web ? M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1) : 1;
  const S47FxPass::ETier Tier = S47FxPass::Tier(M);
  const double Share = S47FxPass::Share(Tier);
  TArray<TPair<double, FFx2Rt*>> Near; TMap<FFx2Rt*, double> Want;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   if (ULocalFogVolumeComponent* F = B.Haze.Get())
   {
    const double D = FVector::Dist(F->GetComponentLocation(), Eye) / 100;
    // (outside only: the haze is the street's, and a volume round the eye inside a room fills the room and costs the whole screen)
    const FVector PlayerB = M->Player ? ToLocalB(B, M->Player->Pos) : FVector::ZeroVector;
    const bool bIn = M->Player && B.Plan.Foot.Grown(1).In(PlayerB.X, PlayerB.Y);
    const double K = bIn ? 0 : Dark * FMath::Clamp((160 - D) / 60, 0., 1.);
    F->SetVisibility(K > .01);
    if (K > .01)
    {
     // FOG-MORE5 (s47.fog.PocketMask): .03 * .1 of the two coverages was a haze of a few thousandths; the radial mode is now an even mask, the height fog's .1 sets it
     F->SetRadialFogExtinction(S47Atmos::PocketRadialMask(float(.03 * K), TEXT("town remodel haze"))); F->SetHeightFogExtinction(float(.1 * K * S47Atmos::PocketMaskGain())); // (Gain: s47.fog.PocketMask.Gain, 1 when the mask is off)
     // FOG-TUNE2-20261204 (d261: the gas station's milky haze went only with s47.TownRemodelHaze 0): the engine draws the volume as a
     // sphere of its LARGEST axis (the .7 Z scale meant to keep it 3.5 m low is ignored), and falloff 400 left a third of it ~R/4 up
     // (5 m and more round a building). Masked, it lies low as designed: a third left 1 m over its floor (falloff 100 * radius / 1 m).
     const float HazeFall = S47Atmos::PocketMaskOn() ? FMath::Clamp(100.f * float(F->GetComponentScale().GetMax()) * 5.f, 1.f, 20000.f) : 400.f;
     if (!FMath::IsNearlyEqual(F->HeightFogFalloff, HazeFall, 1.f)) F->SetHeightFogFalloff(HazeFall);
    }
   }
   for (FFx2Rt& X : B.Fx2)
   {
    UNiagaraComponent* C = X.C.Get();
    if (!C) continue;
    double K = 0;
    const double Room = X.Room.IsEmpty() ? 0 : B.RoomLevel.FindRef(X.Room);
    if (X.Kind == TEXT("projector_beam")) { const FGlowRt* G = B.Glows.FindByPredicate([](const FGlowRt& K2) { return K2.Group == TEXT("show"); }); K = G && G->Now.GetMax() > .001f ? GroupMul(B, TEXT("show"), FString(), FlickerClock, 0) : 0; }
    else if (X.Kind == TEXT("haze")) K = Room * GroupMul(B, TEXT("open"), X.Room, FlickerClock, 0);
    else if (X.Kind == TEXT("steam")) K = B.bOpenNow ? Room : 0;
    else if (X.Kind == TEXT("motes")) K = X.Light >= 0 ? (B.Lights.IsValidIndex(X.Light) ? B.Lights[X.Light].K * Dark : 0) : 1 - Dark;
    const double D = FVector::Dist(X.At, Eye) / 100;
    if (K > .02 && D < 45) { Near.Emplace(D, &X); Want.Add(&X, K); }
   }
  }
  Near.Sort([](const TPair<double, FFx2Rt*>& A, const TPair<double, FFx2Rt*>& B2) { return A.Key < B2.Key; });
  TSet<FFx2Rt*> On; for (int32 I = 0; I < Near.Num() && I < 6; ++I) On.Add(Near[I].Value);
  for (auto& Pair : Built)
   for (FFx2Rt& X : Pair.Value.Fx2)
   {
    UNiagaraComponent* C = X.C.Get();
    if (!C) continue;
    const bool bNow = On.Contains(&X);
    const double K = Want.FindRef(&X);
    if (bNow)
    {
     if (X.Kind == TEXT("projector_beam"))
     {
      const double Len = FVector::Dist(X.At, X.To);
      S47FxPass::Apply(C, S47FxPass::BeamFrame(Len, 110, K, 0, FVector(3, 0, 1), Tier, FLinearColor(.9f, .95f, 1.f)));
     }
     else if (X.Kind == TEXT("haze") || X.Kind == TEXT("steam"))
     {
      S47FxPass::FSmoke Sm;
      if (X.Kind == TEXT("haze")) { Sm.Rate = float(1.2 * Share); Sm.Velocity = FVector(0, 0, 6); Sm.Rise = 4; Sm.Spread = 25; Sm.Size = 35; Sm.Grow = 110; Sm.Life = 9; Sm.Color = FLinearColor(.75f, .75f, .78f, float(.06 * K)); }
      else { Sm.Rate = float(3 * Share); Sm.Velocity = FVector(0, 0, 18); Sm.Rise = 10; Sm.Spread = 3; Sm.Size = 2; Sm.Grow = 12; Sm.Life = 1.4f; Sm.Color = FLinearColor(1, 1, 1, float(.1 * K)); }
      S47FxPass::Apply(C, S47FxPass::SmokeFrame(Sm));
     }
     else
     {
      C->SetVariableFloat(TEXT("User.Count"), 0.f); C->SetVariableFloat(TEXT("User.Motes"), float(3 * Share * K));
      C->SetVariableVec3(TEXT("User.Wind"), FVector(2, 1, 0)); C->SetVariableLinearColor(TEXT("User.Tint"), FLinearColor(1.f, .9f, .74f, 1.f) * float(.6 * K));
     }
    }
    if (bNow != X.bOn) { X.bOn = bNow; if (bNow) C->Activate(true); else C->Deactivate(); }
    // look3: the beam's shaft with the motes (s47.TownRemodelBeam times the show's level; faint: the screen itself is 2 nits)
    if (UInstancedStaticMeshComponent* Sh = X.Shaft.Get())
    {
     const double SK = bNow ? K : 0;
     if (FMath::Abs(SK - X.ShaftK) > .005)
     {
      X.ShaftK = SK; Sh->SetVisibility(SK > .01);
      if (UMaterialInstanceDynamic* Dm = X.ShaftMid.Get()) Dm->SetVectorParameterValue(TEXT("Color"), FLinearColor(1, 1, 1) * float(.03 * SK));
     }
    }
   }
 }

    TSet<FString> Asked()
 {
  TSet<FString> Out;
  for (const FString& Id : Ids()) Out.Add(Id);
  return Out;
 }
}
}
