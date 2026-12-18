#include "S47TownRemodelInternal.h"

namespace S47TownRemodel
{
using namespace Local;

const TArray<FString>& Ids()
{
 static const TArray<FString> Data = { TEXT("cinema"), TEXT("radio"), TEXT("feed"), TEXT("sheriff") };
 return Data;
}
bool SetGroupLevel(const FString& Building, const FString& Group, double Level, double FadeSeconds)
{
 FBuilt* B = FindOn(Building);
 if (!B || Group.IsEmpty()) return false;
 FGroupOv& O = B->Ov.FindOrAdd(Group);
 O.Target = FMath::Clamp(Level, 0., 1.); O.Rate = FadeSeconds > 0 ? FMath::Abs(O.Target - O.Level) / FadeSeconds : 0;
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: group %s to %.2f over %.1f s"), *B->Plan.Id, *Group, O.Target, FadeSeconds);
 return true;
}
bool SetGroupFlicker(const FString& Building, const FString& Group, const FString& Curve, double Seconds)
{
 FBuilt* B = FindOn(Building);
 if (!B || Group.IsEmpty()) return false;
 FGroupOv& O = B->Ov.FindOrAdd(Group);
 O.Curve = Curve; O.CurveUntil = FlickerClock + FMath::Max(0., Seconds);
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: group %s flickers (%s) for %.1f s"), *B->Plan.Id, *Group, *Curve, Seconds);
 return true;
}
bool CameraView(const FString& Building,const FString& Id,FVector& Eye,FVector& Target)
{
 const FBuilt* B = FindOn(Building);
 if (!B) return false;
 for (const FView& View : B->Plan.Views)
 {
  if (View.Name != Id) continue;
  Eye = PlanWorld(*B, View.At.X, View.At.Y, View.At.Z);
  Target = PlanWorld(*B, View.Look.X, View.Look.Y, View.Look.Z);
  return true;
 }
 return false;
}

void SetRadioArchiveReading(bool bReading)
{
 FBuilt* B = FindOn(TEXT("radio"));
 if (!B || B->bArchiveReading == bReading || !Main.IsValid()) return;
 B->bArchiveReading = bReading;
 ApplyLights(Main.Get(), *B);
}

bool SetShowForced(const FString& Building, bool bOn)
{
 FBuilt* B = FindOn(Building);
 if (!B) return false;
 if (B->bShowForced != bOn) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the projector %s by itself"), *B->Plan.Id, bOn ? TEXT("starts") : TEXT("stops"));
 if (B->bShowForced != bOn) LastHour = -1; // (the lights are worked out again at once)
 B->bShowForced = bOn;
 return true;
}
bool ShowForced(const FString& Building) { const FBuilt* B = FindOn(Building); return B && B->bShowForced; }
bool Blackout(const FString& Building, double Seconds)
{
 FBuilt* B = FindOn(Building);
 if (!B) return false;
 B->BlackoutUntil = FlickerClock + FMath::Max(0., Seconds);
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: blackout for %.1f s (the battery lamps stay)"), *B->Plan.Id, Seconds);
 return true;
}
bool Wanted(const FString& Id) { const FDecided* D = Decided(Id); return D && Asked().Contains(D->Id); }
bool On(const FString& Id) { return FindOn(Id) != nullptr; }
bool InitDone(const AS47Web* Web) { return Web && InitFor.Get() == Web; }

bool Held(double X, double Z, double Pad, FString* Which)
{
 for (const auto& Pair : Built)
 {
  const FBuilt& B = Pair.Value;
  const FPlan& P = B.Plan;
  if (!B.bOn) continue;
  const FVector Local = ToLocalB(B, FVector(X, PlanBaseY(B), Z));
  if (!P.Foot.Grown(3).In(Local.X, Local.Y)) continue;
  if (P.HeldAt(Local.X, Local.Y, 0, Pad, Which)) { if (Which) *Which = P.Id + TEXT("'s ") + *Which; return true; }
 }
 return false;
}

bool MainDoorAt(const FString& Building, double& X, double& Z)
{
 const FBuilt* B = FindOn(Building);
 const FDoor* Dr = B ? B->Plan.MainDoor() : nullptr;
 if (!Dr) return false;
 const FVector W = PlanWorld(*B, Dr->X, Dr->Y, Dr->Floor);
 X = W.X; Z = W.Z;
 return true;
}

namespace
{
 const FDoorRt* DoorOf(const FBuilt& B, const FString& DoorId)
 {
  for (const FDoorRt& Dr : B.Doors) if (B.Plan.Doors.IsValidIndex(Dr.Plan) && B.Plan.Doors[Dr.Plan].Id == DoorId) return &Dr;
  return nullptr;
 }
}
bool DoorOpen(const FString& Building, const FString& DoorId, bool& bOpen)
{
 const FBuilt* B = FindOn(Building);
 const FDoorRt* Dr = B ? DoorOf(*B, DoorId) : nullptr;
 if (!Dr) return false;
 bOpen = Dr->bOpen;
 return true;
}
bool DoorMiddle(const FString& Building, const FString& DoorId, FVector& OutAt)
{
 const FBuilt* B = FindOn(Building);
 const FDoorRt* Dr = B ? DoorOf(*B, DoorId) : nullptr;
 if (!Dr) return false;
 const FDoor& Pd = B->Plan.Doors[Dr->Plan];
 OutAt = PlanWorld(*B, Pd.X, Pd.Y, Pd.Floor);
 return true;
}
bool RoomSpot(const FString& Building, const FString& RoomId, FVector& OutAt)
{
 const FBuilt* B = FindOn(Building);
 const FRoom* R = B ? B->Plan.Room(RoomId) : nullptr;
 if (!R) return false;
 const FPlan& P = B->Plan;
 const double Cx = (R->R.X0 + R->R.X1) / 2, Cy = (R->R.Y0 + R->R.Y1) / 2;
 double Best = 1e9, Bx = 0, By = 0;
 for (double X = R->R.X0 + .5; X <= R->R.X1 - .5; X += .4)
  for (double Y = R->R.Y0 + .5; Y <= R->R.Y1 - .5; Y += .4)
  {
   const double D = FMath::Square(X - Cx) + FMath::Square(Y - Cy);
   if (D < Best && P.Clear(X, Y, X, Y, R->Floor, .3)) { Best = D; Bx = X; By = Y; }
  }
 if (Best > 1e8) return false;
 OutAt = PlanWorld(*B, Bx, By, R->Floor);
 return true;
}
bool SetDoor(const FString& Building, const FString& DoorId, bool bOpen)
{
 FBuilt* B = FindOn(Building);
 if (!B) return false;
 for (int32 I = 0; I < B->Doors.Num(); ++I)
 {
  FDoorRt& Dr = B->Doors[I];
  if (!B->Plan.Doors.IsValidIndex(Dr.Plan) || B->Plan.Doors[Dr.Plan].Id != DoorId) continue;
  if (I == B->Main || Dr.Leaves.IsEmpty()) return false;
  if (Dr.bOpen != bOpen) { Dr.bOpen = bOpen; SyncDoor(*B, Dr); }
  return true;
 }
 return false;
}

// LAG-STARTUP-20261126 (s47.startup.EarlyTownCheck): FPlan::Load and FPlan::Check are pure (the contract's JSON and its own rules: the
// cinema's reachability floods take some 3 s on the game thread); with the switch at 1 they run on worker threads from the map load's start
// and Init (plus BuildPreload when already ready) takes their result (waiting for it if not done). A plan asked for with other
// -S47TownRemodelForce than it was made with is made again.
static TAutoConsoleVariable<int32> CVarEarlyTownCheck(TEXT("s47.startup.EarlyTownCheck"), 1,
 TEXT("LAG-STARTUP-20261126: 0 as before (each rebuilt building's contract is read and checked on the game thread in Init); 1 (default) the same read and "
  "check run on worker threads from the map load's start (PreLoadMap), Init (and BuildPreload when ready) takes the result. The same files and rules. Read at the map load."));
namespace
{
 TMap<FString, TFuture<TSharedPtr<FEarlyPlan>>> GEarlyPlans;
 bool bEarlyForce = false;

 void WaitAndResetEarlyPlans()
 {
  for (auto& P : GEarlyPlans) if (P.Value.IsValid()) P.Value.Wait(); // LAG-STARTUP-20261126 (no worker left running at reset/shutdown)
  GEarlyPlans.Reset();
 }
 void LaunchEarlyPlans(bool bForce)
 {
  WaitAndResetEarlyPlans();
  bEarlyForce = bForce;
  for (const FString& Id : Asked())
  {
   GEarlyPlans.Add(Id, Async(EAsyncExecution::ThreadPool, [Id, bForce]
   {
    TSharedPtr<FEarlyPlan> R = MakeShared<FEarlyPlan>();
    R->bLoaded = R->Plan.Load(Id, R->Why, R->bMissing, bForce);
    if (R->bLoaded) R->Plan.Check(R->Fails);
    return R;
   }));
  }
 }
}
static TSharedPtr<FEarlyPlan> TakeEarlyPlan(const FString& Id, bool bForce)
{
 TFuture<TSharedPtr<FEarlyPlan>> F;
 if (!GEarlyPlans.RemoveAndCopyValue(Id, F) || !F.IsValid()) return nullptr;
 const double T0 = FPlatformTime::Seconds();
 TSharedPtr<FEarlyPlan> R = F.Get();
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: contract read and checked early on a worker (s47.startup.EarlyTownCheck), waited %.3f s"), *Id, FPlatformTime::Seconds() - T0);
 return R && bForce == bEarlyForce ? R : nullptr;
}
static void StartEarlyPlans()
{
 WaitAndResetEarlyPlans();
 if (CVarEarlyTownCheck.GetValueOnGameThread() == 0) return;
 LaunchEarlyPlans(FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelForce")));
}

// ---- ASYNC-TOWN-20261123: the preload (S47TownRemodel.h ArmPreload). Game thread only: the map load's PreLoadMap arms it, the map's
// world's initialisation starts it, Init waits for each building's share before it stands that building and lets it all go after.
namespace
{
 // One building's share of the list: its parts first, then what its Stand loads by name that no building before it named.
 struct FPreloadGroup { FString Id; TArray<FString> Paths; TArray<int32> Requests; int32 Asked = 0, Done = 0; bool bWaited = false; };
 struct FPreload
 {
  TArray<FPreloadGroup> Groups;
  TArray<FString> All;                    // the whole list, imported or not (what Init is held to)
  TArray<TStrongObjectPtr<UObject>> Held; // what came in, kept until Init has stood the buildings up
  double StartAt = -1, LastDone = -1, Waited = 0;
  int32 Asked = 0, Done = 0, Failed = 0, Missing = 0;
  uint32 Gen = 0;                         // a load's answer for an earlier list is let go
  bool bArmed = false, bStarted = false;
 };
 FPreload Pre;
 FDelegateHandle PreWorldInit;
 bool bPreSaidOff = false;
 // What the last Init found: its loads by name held to the list (bRan: a preload stood beside it)
 struct FPreloadVerdict { bool bRan = false; int32 Noted = 0, Missing = 0, Spare = 0; FString FirstMissing; };
 FPreloadVerdict PreVerdict;

 // Why the preload is off (nullptr: on), in this order
 const TCHAR* PreloadOff(bool bSwitchOff, int32 CVar, bool bEditor)
 {
  if (bSwitchOff) return TEXT("-S47NoAsyncTown");
  if (CVar == 0) return TEXT("s47.startup.AsyncTown 0");
  if (bEditor) return TEXT("the editor");
  return nullptr;
 }
 const TCHAR* PreloadOffNow() { return PreloadOff(FParse::Param(FCommandLine::Get(), TEXT("S47NoAsyncTown")), AsyncTownVal(), GIsEditor); }
 FString PreloadLine(int32 N, double X, double Y) { return FString::Printf(TEXT("S47: async town: %d packages preloaded in %.2f s, Init waited %.2f s"), N, X, Y); }

 // Pure: the object paths Init loads by name for the contracts that are there, in its order (Asked(), and within a building as Stand
 // comes to them), each once, imported or not. A contract that is missing or does not read stands nothing and is left out; one that
 // fails the rules is listed (Check is not run twice: its parts come in and go again).
 void BuildPreload(bool bForce, TArray<FPreloadGroup>& Groups, TArray<FString>& All)
 {
  Groups.Reset(); All.Reset();
  const bool bUseEarly = CVarEarlyTownCheck.GetValueOnGameThread() != 0 && bForce == bEarlyForce;
  for (const FString& Id : Asked())
  {
   FPlan SyncPlan;
   TSharedPtr<FEarlyPlan> Early;
   const FPlan* PlanPtr = nullptr;
   if (bUseEarly)
   {
    if (const TFuture<TSharedPtr<FEarlyPlan>>* EarlyF = GEarlyPlans.Find(Id); EarlyF && EarlyF->IsValid() && EarlyF->IsReady())
    {
     Early = EarlyF->Get();
     if (Early)
     {
      if (!Early->bLoaded) continue;
      PlanPtr = &Early->Plan;
     }
    }
   }
   if (!PlanPtr)
   {
    FString Why; bool bMissing = false;
    if (!SyncPlan.Load(Id, Why, bMissing, bForce)) continue;
    PlanPtr = &SyncPlan;
   }
   const FPlan& P = *PlanPtr;
   FPreloadGroup& G = Groups.AddDefaulted_GetRef();
   G.Id = Id;
   const auto Add = [&All, &G](const FString& Path) { if (!Path.IsEmpty() && !All.Contains(Path)) { All.Add(Path); G.Paths.Add(Path); } };
   for (const FPart& Pt : P.Parts) Add(MeshPath(P, Pt.Name));
   Add(PathCube); Add(PathLit);
   for (const FLink& L : P.Links) { Add(WornPath(P, StepMaterial(P, L, false))); Add(WornPath(P, StepMaterial(P, L, true))); }
   if (const TSharedPtr<FJsonObject> K = S47J::Obj(S47J::Obj(Look(), TEXT("front_kit")), *P.Id))
   {
    const FString Slab = S47J::Str(K, TEXT("slab"));
    Add(WornPath(P, Slab)); Add(WornPath(P, S47J::Str(K, TEXT("kerb"), Slab)));
   }
   Add(FarmPath(FarmBand)); Add(PathStain); Add(PathDisc);
   if (P.Id == TEXT("cinema")) { Add(PathPosterPlane); for (const auto& Pr : CinemaPrints) Add(PosterPath(Pr[1])); }
   Add(PathPlane); Add(PathAdd); // (a projector beam's shaft: the Plaza's today, any building's whose contract asks for one)
   Add(PathTrim); Add(FarmPath(FarmField));
  }
 }

 void ReleasePreload()
 {
  const uint32 Gen = Pre.Gen + 1;
  Pre = FPreload(); // (what was held may go at the next collection unless a building's components use it)
  Pre.Gen = Gen;
 }

 void StartPreload()
 {
  if (!IsInGameThread()) return;
  const double T0 = FPlatformTime::Seconds();
  ReleasePreload();
  Pre.bStarted = true; Pre.StartAt = T0;
  BuildPreload(FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelForce")), Pre.Groups, Pre.All);
  const uint32 Gen = Pre.Gen;
  // (the building Init stands first is asked for first)
  TAsyncLoadPriority Priority = Pre.Groups.Num();
  FString Per, FirstMissing;
  for (int32 Gi = 0; Gi < Pre.Groups.Num(); ++Gi)
  {
   FPreloadGroup& G = Pre.Groups[Gi];
   for (const FString& Path : G.Paths)
   {
    // (one that is not imported is not asked for: Init finds it missing as before, and no loader warning is printed)
    const FString Package = FPackageName::ObjectPathToPackageName(Path);
    if (!FPackageName::IsValidObjectPath(Path) || !FPackageName::DoesPackageExist(Package)) { if (!Pre.Missing++) FirstMissing = Path; continue; }
    const FString Asset = FPackageName::ObjectPathToObjectName(Path);
    const int32 Request = LoadPackageAsync(Package, FLoadPackageAsyncDelegate::CreateLambda([Gen, Gi, Asset](const FName&, UPackage* Loaded, EAsyncLoadingResult::Type Result)
    {
     if (Gen != Pre.Gen || !Pre.Groups.IsValidIndex(Gi)) return;
     ++Pre.Done; ++Pre.Groups[Gi].Done; Pre.LastDone = FPlatformTime::Seconds();
     UObject* Got = Result == EAsyncLoadingResult::Succeeded && Loaded ? StaticFindObjectFast(UObject::StaticClass(), Loaded, FName(*Asset)) : nullptr;
     if (Got) Pre.Held.Emplace(Got); else ++Pre.Failed;
    }), Priority);
    if (Request == INDEX_NONE) continue;
    G.Requests.Add(Request); ++G.Asked; ++Pre.Asked;
   }
   Per += FString::Printf(TEXT("%s%s %d"), Per.IsEmpty() ? TEXT("") : TEXT(", "), *G.Id, G.Asked);
   Priority = FMath::Max(Priority - 1, 0);
  }
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: async town: %d packages asked for at the world's start (%s), %d on the list not imported%s; %.3f s on the game thread"),
   Pre.Asked, Per.IsEmpty() ? TEXT("no contract") : *Per, Pre.Missing, FirstMissing.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" (the first: %s)"), *FirstMissing), FPlatformTime::Seconds() - T0);
 }

 // Before a building stands: every share up to its own in (the earlier ones normally are already; a building that did not stand
 // leaves its share, with the shared assets it carries, to the next)
 void WaitPreload(const FString& Id)
 {
  if (!Pre.bStarted) return;
  const double T = FPlatformTime::Seconds();
  for (FPreloadGroup& G : Pre.Groups)
  {
   if (!G.bWaited) { G.bWaited = true; if (G.Done < G.Asked) FlushAsyncLoading(G.Requests); }
   if (G.Id == Id) break;
  }
  Pre.Waited += FPlatformTime::Seconds() - T;
 }

 // After the buildings stand: the line, the list held to what Init loaded by name, and all of it let go
 void FinishPreload()
 {
  bNoting = false;
  if (!Pre.bStarted) { Noted.Reset(); return; }
  const double Now = FPlatformTime::Seconds();
  const double X = Pre.Asked == 0 ? 0 : (Pre.Done >= Pre.Asked && Pre.LastDone > 0 ? Pre.LastDone : Now) - Pre.StartAt;
  UE_LOG(LogS47TownRemodel, Display, TEXT("%s"), *PreloadLine(Pre.Done - Pre.Failed, X, Pre.Waited));
  FPreloadVerdict V;
  V.bRan = true; V.Noted = Noted.Num();
  for (const FString& N : Noted) if (!Pre.All.Contains(N)) { if (!V.Missing++) V.FirstMissing = N; }
  for (const FString& A : Pre.All) V.Spare += !Noted.Contains(A);
  PreVerdict = V;
  if (V.Missing)
  {
   UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: async town: Init loaded %d assets by name, %d of them not on the preload list (the first: %s): loaded the old way; BuildPreload is behind Stand"), V.Noted, V.Missing, *V.FirstMissing);
  }
  else
  {
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47: async town: Init loaded %d assets by name, every one on the preload list (%d of %d on it not asked for by this Init: a spare, or a building that did not stand); %d failed, %d still coming"),
    V.Noted, V.Spare, Pre.All.Num(), Pre.Failed, FMath::Max(0, Pre.Asked - Pre.Done));
  }
  Noted.Reset();
  ReleasePreload();
 }
}

void ArmPreload()
{
 if (!IsInGameThread()) return;
 StartEarlyPlans(); // LAG-STARTUP-20261126 (s47.startup.EarlyTownCheck)
 ReleasePreload(); // (a new map: what an earlier world asked for and no Init took goes)
 if (const TCHAR* Off = PreloadOffNow())
 {
  if (!bPreSaidOff) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: async town off (%s): Init loads every part as it comes to it, as before"), Off);
  bPreSaidOff = true;
  return;
 }
 Pre.bArmed = true;
 if (!PreWorldInit.IsValid())
  PreWorldInit = FWorldDelegates::OnPostWorldInitialization.AddLambda([](UWorld* World, const UWorld::InitializationValues)
  {
   // (the map's own world, after LoadMap's FlushAsyncLoading: the loads go on beside its BeginPlay and AS47HUD::Start)
   if (!Pre.bArmed || !World || !World->IsGameWorld() || !IsInGameThread()) return;
   Pre.bArmed = false;
   StartPreload();
  });
}

void EndPreload()
{
 WaitAndResetEarlyPlans();
 if (PreWorldInit.IsValid()) FWorldDelegates::OnPostWorldInitialization.Remove(PreWorldInit);
 PreWorldInit.Reset();
 ReleasePreload();
}

// -S47TownLightAudit: the authored plan and actual shaped component, including unlit lamps.
// Read only. Do not export C->Intensity, Rt.Base or runtime visibility as authored lumens.
static bool AuditTownLights(const FBuilt& B, const TMap<FString,double>& Raw, TSet<FName>& Seen)
{
 const FPlan& P = B.Plan;
 bool Ok = B.bOn && B.Lights.Num() == P.Lights.Num() && !B.Lights.IsEmpty();
 for (const FLightRt& Rt : B.Lights)
 {
  const ULocalLightComponent* C = Rt.Light.Get();
  if (!C || !C->IsRegistered() || !P.Lights.IsValidIndex(Rt.Plan)) { Ok = false; continue; }
  const FLight& L = P.Lights[Rt.Plan];
  const FString Key = FString::Printf(TEXT("S47TownLight_%s_%s"), *P.Id, *L.Id);
  const FName Tag(*Key);
  if (L.Id.IsEmpty() || Seen.Contains(Tag) || !C->ComponentHasTag(Tag) || C->IntensityUnits != ELightUnits::Lumens
      || C->Mobility != EComponentMobility::Movable)
  {
   UE_LOG(LogS47TownRemodel, Error, TEXT("S47_TOWN_LIGHT_INVALID %s"), *Key);
   Ok = false; continue;
  }
  Seen.Add(Tag);
  const FVector At = C->GetComponentLocation(), Scale = C->GetComponentScale();
  const FRotator Rot = C->GetComponentRotation();
  const FLinearColor RGB = C->GetLightColor();
  const auto O = S47J::New();
  S47J::Set(O, TEXT("key"), Key); S47J::Set(O, TEXT("building"), P.Id); S47J::Set(O, TEXT("revision"), P.Revision);
  S47J::Set(O, TEXT("id"), L.Id); S47J::Set(O, TEXT("room"), L.Room); S47J::Set(O, TEXT("on"), L.On);
  S47J::Set(O, TEXT("fixture"), L.Fixture); S47J::Set(O, TEXT("flicker"), L.Flicker); S47J::Set(O, TEXT("glowSlot"), L.GlowSlot);
  S47J::Set(O, TEXT("practical"), L.bPractical); S47J::Set(O, TEXT("halo"), Rt.bExtHalo);
  S47J::Set(O, TEXT("contractType"), L.Type); S47J::Set(O, TEXT("componentClass"), C->GetClass()->GetName());
  S47J::Set(O, TEXT("atM"), TArray<double>{L.At.X,L.At.Y,L.At.Z});
  if (L.bAim) S47J::Set(O, TEXT("aimM"), TArray<double>{L.Aim.X,L.Aim.Y,L.Aim.Z});
  if (const double* Original = Raw.Find(L.Id)) S47J::Set(O, TEXT("contractLumens"), *Original);
  else S47J::SetNull(O, TEXT("contractLumens")); // added by _look.json
  S47J::Set(O, TEXT("planLumens"), L.Lumens); S47J::Set(O, TEXT("planRGB"), TArray<double>{L.Color.R,L.Color.G,L.Color.B});
  S47J::Set(O, TEXT("planReachM"), L.Reach); S47J::Set(O, TEXT("planShadow"), L.bShadow); S47J::Set(O, TEXT("shadowRank"), L.ShadowRank);
  S47J::Set(O, TEXT("xyzCm"), TArray<double>{At.X,At.Y,At.Z}); S47J::Set(O, TEXT("pyrDeg"), TArray<double>{Rot.Pitch,Rot.Yaw,Rot.Roll});
  S47J::Set(O, TEXT("scale"), TArray<double>{Scale.X,Scale.Y,Scale.Z}); S47J::Set(O, TEXT("linearRGB"), TArray<double>{RGB.R,RGB.G,RGB.B});
  S47J::Set(O, TEXT("shadowEligible"), Rt.bShadow); S47J::Set(O, TEXT("attenuationCm"), double(C->AttenuationRadius));
  S47J::Set(O, TEXT("volumetric"), double(C->VolumetricScatteringIntensity));
  S47J::Set(O, TEXT("maxDrawCm"), double(C->MaxDrawDistance)); S47J::Set(O, TEXT("fadeCm"), double(C->MaxDistanceFadeRange));
  if (const auto* R = Cast<URectLightComponent>(C))
  {
   S47J::Set(O, TEXT("rectCm"), TArray<double>{R->SourceWidth,R->SourceHeight});
   S47J::Set(O, TEXT("barnDeg"), double(R->BarnDoorAngle)); S47J::Set(O, TEXT("barnCm"), double(R->BarnDoorLength));
  }
  if (const auto* Pt = Cast<UPointLightComponent>(C))
  {
   S47J::Set(O, TEXT("radiusCm"), double(Pt->SourceRadius)); S47J::Set(O, TEXT("softRadiusCm"), double(Pt->SoftSourceRadius));
   S47J::Set(O, TEXT("lengthCm"), double(Pt->SourceLength));
  }
  if (const auto* Spot = Cast<USpotLightComponent>(C))
   S47J::Set(O, TEXT("coneDeg"), TArray<double>{Spot->InnerConeAngle,Spot->OuterConeAngle});
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47_TOWN_LIGHT %s"), *S47J::Write(O));
 }
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47_TOWN_LIGHT_GROUP %s raw=%d plan=%d components=%d"),
  *P.Id, Raw.Num(), P.Lights.Num(), B.Lights.Num());
 return Ok;
}

// Only the billboards made by SyncExtHalo belong to this driver. The lamp actor
// and any independently authored children live in the map and can outlast Web.
void ReleaseTownLights(const FS47TownLevel* Owner)
{
 if (Owner && LightOwner.Pin().Get() != Owner) return;
 for (auto& Pair : Built)
  for (FLightRt& L : Pair.Value.Lights)
  {
   if (auto* Halo = L.Halo.Get())
    if (auto* C = L.Light.Get(); C && Halo->GetOwner() == C->GetOwner() && Halo->GetAttachParent() == C)
     Halo->DestroyComponent();
   L.Halo.Reset();
   L.HaloMid.Reset();
   L.Light.Reset();
  }
 LightOwner.Reset();
}

static void RejectRadioBoard(const TCHAR* Why)
{
 UE_LOG(LogS47TownRemodel, Error, TEXT("S47: invalid 1420 AM board placement: %s"), Why);
 if (!FApp::IsUnattended() && !IsRunningCommandlet())
  FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(FString::Printf(
   TEXT("Cannot start Caliche. Check the 1420 AM board on the reception mesh. %s"), Why)));
#if WITH_EDITOR
 if (GIsEditor)
 {
  if (GEditor && GEditor->PlayWorld && GEditor->PlayWorld->WorldType == EWorldType::PIE)
   GEditor->RequestEndPlayMap();
  return;
 }
#endif
 FPlatformMisc::RequestExitWithStatus(false, 1);
}

// Keep each run's private plan authoritative for every consumer, including the
// picture, the use trace, the stand position and the separate board anchor.
static bool PlaceRadioBoard(FPlan& Plan, double X)
{
 FSpot* Spot = nullptr;
 FAnchor* AnchorPoint = nullptr;
 for (auto& S : Plan.Spots) if (S.Id == TEXT("radio_board"))
 {
  if (Spot || S.bNpc || S.Room != TEXT("reception")) return false;
  Spot = &S;
 }
 for (auto& A : Plan.Anchors) if (A.Id == TEXT("radio_board"))
 {
  if (AnchorPoint || A.Kind != TEXT("board")) return false;
  AnchorPoint = &A;
 }
 if (!Spot || !AnchorPoint || !Plan.Root.Equals(FVector(8020.,4.442167,2036.4), .00001)
     || !Spot->Look.Equals(FVector(3.6,6.67,1.5), .00001)
     || !FVector2D(Spot->X,Spot->Y).Equals(FVector2D(3.6,5.85), .00001)
     || !AnchorPoint->At.Equals(FVector(3.6,6.67,1.49), .00001)) return false;
 const double Shift = X - Spot->Look.X;
 Spot->X += Shift;
 Spot->Look.X = X;
 AnchorPoint->At.X += Shift;
 return true;
}


void Init(US47Main* M)
{
 // Also cover Init twice on a live Web, before Built drops the only halo handles.
 ReleaseTownLights(nullptr);
 if (M && M->Web) LightOwner = M->Web->CountyRadio ? M->Web->CountyRadio : M->Web->TownLevel;
 for (auto& Pair : Built) for (FNeonRt& N : Pair.Value.Neon) N.Sign.Destroy(); // (NEON-20261119: a new world's buildings make their own)
 Main = M; Built.Reset(); TruckFor = nullptr; GroundTones.Reset(); GroundDay = -1.f; LastDark = -2.f; LastHour = -1; LastLamp = -1;
 InitFor = M ? M->Web.Get() : nullptr;
 S47Startup::Mark(TEXT("town remodel init entry")); // LAG-STARTUP-20261126 (log only)
 for (const FString& Id : Ids()) AS47Props::RemoveFloors(TEXT("remodel:") + Id);
 // CALICHE-GROUND: last world's pads go; each building that stands registers its own again (GroundPad)
 const bool bHadPads = !GroundPadsSet.IsEmpty();
 for (const FString& Site : GroundPadsSet) S47GroundEdits::Set(Site, {}, {});
 GroundPadsSet.Reset(); GroundPadsSkipped.Reset();
 if (bHadPads && M && M->Web) S47FreeformTerrain::SitesChanged(M->Web);
 S47Startup::Mark(TEXT("town remodel floors removed")); // LAG-STARTUP-20261126 (log only)
 if (!M || !M->Web || !M->Inter) return;
 const bool bForce = FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelForce"));
 // ASYNC-TOWN-20261123: switched off since the map load (s47.startup.AsyncTown 0 now): nothing is waited for, every load as before
 if (Pre.bStarted && PreloadOffNow()) ReleasePreload();
 PreVerdict = FPreloadVerdict();
 bNoting = Pre.bStarted; Noted.Reset();
 TOptional<double> BoardX;
 if (M->Web->TownLevel && !M->Web->TownLevel->ReadRadioBoard(BoardX))
 {
  RejectRadioBoard(TEXT("check S47Placement.RadioBoard on the reception mesh"));
  return;
 }
 bool bBoardApplied = false;
 const bool bCountyE = S47CountyMap::IsCountyE(M->Web->GetWorld());
 const bool bAuditLights = FParse::Param(FCommandLine::Get(), TEXT("S47TownLightAudit"));
 TSet<FName> LightKeys;
 bool bLightsOk = true;
 for (const FString& Id : Asked())
 {
  if (bCountyE && Id != TEXT("radio")) continue;
  FBuilt& B = Built.Add(Id);
  bool bMissing = false;
  TArray<FString> Fails;
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s before contract"), *Id)); // LAG-STARTUP-20261126 (log only)
  // LAG-STARTUP-20261126 (s47.startup.EarlyTownCheck 1): the same Load and Check, run on a worker since the map load began
  TSharedPtr<FEarlyPlan> Early = TakeEarlyPlan(Id, bForce);
  const bool bLoadedPlan = Early ? Early->bLoaded : B.Plan.Load(Id, B.Why, bMissing, bForce);
  if (Early) { B.Plan = MoveTemp(Early->Plan); B.Why = Early->Why; bMissing = Early->bMissing; Fails = MoveTemp(Early->Fails); }
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s contract read"), *Id)); // LAG-STARTUP-20261126 (log only)
  if (!bLoadedPlan) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s does not stand, its room is S47CalicheAccess's plain one: %s"), *Id, *B.Why); continue; }
  const bool bEditBoard = Id == TEXT("radio") && BoardX.IsSet();
  if (bEditBoard && !PlaceRadioBoard(B.Plan, BoardX.GetValue()))
  {
   RejectRadioBoard(TEXT("the reception plan does not match the board"));
   return;
  }
  // Early plans validated the original spot. Check the actual standing point too.
  if (!Early || bEditBoard) B.Plan.Check(Fails);
  if (bEditBoard && !Fails.IsEmpty())
  {
   RejectRadioBoard(*Fails[0]);
   return;
  }
  for (const FString& F : Fails) UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s contract %s: %s"), *Id, *B.Plan.Revision, *F);
  if (!Fails.IsEmpty() && (!bForce || !B.Plan.MainDoor()))
  { B.Why = FString::Printf(TEXT("its contract fails %d rules (the first: %s)"), Fails.Num(), *Fails[0]); UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s does not stand, its room is S47CalicheAccess's plain one: %s"), *Id, *B.Why); continue; }
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s contract"), *Id)); // LAG-STARTUP-20261126 (log only)
  WaitPreload(Id); // (ASYNC-TOWN-20261123: what of this building has not come in yet; nothing without the preload)
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s preload wait"), *Id)); // LAG-STARTUP-20261126 (log only)
  TMap<FString,double> RawLumens;
  if (bAuditLights) for (const FLight& L : B.Plan.Lights) RawLumens.Add(L.Id, L.Lumens);
  B.bOn = Stand(M, B);
  if (bEditBoard && B.bOn)
  {
   bBoardApplied = true;
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47: 1420 AM board attached, local X %.4f cm"), BoardX.GetValue()*100.);
  }
  if (bAuditLights) bLightsOk &= AuditTownLights(B, RawLumens, LightKeys);
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s stand"), *Id)); // LAG-STARTUP-20261126 (log only)
  if (!B.bOn) UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s does not stand, its room is S47CalicheAccess's plain one: %s"), *Id, *B.Why);
 }
 if (BoardX.IsSet() && !bBoardApplied)
 {
  if (Asked().Contains(TEXT("radio"))) { RejectRadioBoard(TEXT("reception unavailable")); return; }
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: 1420 AM board inactive with radio remodel disabled"));
 }
 if (bAuditLights)
 {
  for (const FString& Id : Ids()) bLightsOk &= Built.Contains(Id) && Built.FindChecked(Id).bOn;
  if (bLightsOk) { UE_LOG(LogS47TownRemodel, Display, TEXT("S47_TOWN_LIGHT_PASS unique=%d mode=%d"), LightKeys.Num(), LightMode()); }
  else { UE_LOG(LogS47TownRemodel, Error, TEXT("S47_TOWN_LIGHT_FAIL unique=%d mode=%d"), LightKeys.Num(), LightMode()); }
 }
 FinishPreload();
 S47TownDay::Reseat();
 S47Startup::Mark(TEXT("town remodel reseat")); // LAG-STARTUP-20261126 (log only)
 if (FS47Town* Town = M->TownLayer ? M->TownLayer->Town.Get() : nullptr) Town->RePlaceCar();
}

namespace
{
 constexpr int32 MaxInteriorShadowsPerBuilding = 4;

 // Per-light interior shadow gating: lights in the player's current room (+1 m XY margin, Floor - 0.5 .. Ceiling + 0.5 Z slab) always cast shadows;
 // cross-room spillover is gated to 3D eye-height (Bz + 1.5 m) proximity (5.5 m enable / 7.0 m hysteresis) and missing rooms fall back to 8.0 / 10.5 m.
 bool InteriorLightShouldCastShadow(const FPlan& Plan, const FLight& PL, double Bx, double By, double Bz, bool bCurrentlyActive)
 {
  const FRoom* R = Plan.Room(PL.Room);
  if (R)
  {
   const double Ceiling = R->Ceiling > R->Floor ? R->Ceiling : R->Floor + 3.0;
   if (R->R.In(Bx, By, 1.0) && Bz >= R->Floor - 0.5 && Bz <= Ceiling + 0.5) return true;
  }
  const double DistM = FMath::Sqrt(FMath::Square(Bx - PL.At.X) + FMath::Square(By - PL.At.Y) + FMath::Square((Bz + 1.5) - PL.At.Z));
  const double EffectiveM = R ? (bCurrentlyActive ? 7.0 : 5.5) : (bCurrentlyActive ? 10.5 : 8.0);
  return DistM <= EffectiveM;
 }

 // True when the player stands inside one of Plan's rooms (0.2 m interior-doorway pad, clamped inside Footprint when valid, within room Floor/Ceiling Z slab).
 bool IsPlayerInsidePlan(const FPlan& Plan, double Bx, double By, double Bz)
 {
  if (Plan.Foot.Ok() && !Plan.Foot.In(Bx, By, -0.05)) return false;
  for (const FRoom& R : Plan.Rooms)
  {
   const double Ceiling = R.Ceiling > R.Floor ? R.Ceiling : R.Floor + 3.0;
   if (R.R.In(Bx, By, 0.2) && Bz >= R.Floor - 0.5 && Bz <= Ceiling + 0.1) return true;
  }
  return false;
 }

 bool IsInStrictRoom(const FPlan& Plan, const FLight& PL, double Bx, double By, double Bz)
 {
  const FRoom* R = Plan.Room(PL.Room);
  if (!R) return false;
  const double Ceiling = R->Ceiling > R->Floor ? R->Ceiling : R->Floor + 3.0;
  return R->R.In(Bx, By, 0.15) && Bz >= R->Floor - 0.5 && Bz <= Ceiling + 0.1;
 }

 // Suppresses distant other-building outside* shadows while the player is indoors (> 16/18 m from footprint), keeping own-building and close exterior transitions intact.
 bool OutsideShadowsShouldCast(double Near, double DistFoot, bool bInOtherBuilding, bool bCurrentlyActive)
 {
  if (Near <= 0) return true;
  constexpr double OutsideShadowNearM = 80.;
  if (bInOtherBuilding)
  {
   constexpr double OtherOutsideEnableM = 16., OtherOutsideHoldM = 18.;
   return DistFoot <= (bCurrentlyActive ? OtherOutsideHoldM : OtherOutsideEnableM);
  }
  return DistFoot <= FMath::Max(Near, OutsideShadowNearM);
 }

 void SetLightShadowActive(FLightRt& L, bool bWantLight)
 {
  if (bWantLight == L.bShadowActive) return;
  if (ULocalLightComponent* C = L.Light.Get()) C->SetCastShadows(bWantLight);
  L.bShadowActive = bWantLight;
 }

 // Selects active interior shadow lights within MaxActive, prioritizing current-room lights, lower ShadowRank (0 hero before 1 before 2+; -1 -> 1),
 // and closer 3D eye distance (with 0.5 m hysteresis for already-active shadows).
 void SelectInteriorShadowLights(const FPlan& Plan, double Bx, double By, double Bz, int32 MaxActive, TArray<FLightRt>& Lights)
 {
  struct FCandidate
  {
   int32 LightIdx = 0;
   bool bSameRoom = false;
   int32 Rank = 1;
   double EffDist = 0;
  };
  TArray<FCandidate, TInlineAllocator<32>> Passing;
  for (int32 I = 0; I < Lights.Num(); ++I)
  {
   FLightRt& L = Lights[I];
   if (!L.bShadow || !Plan.Lights.IsValidIndex(L.Plan)) continue;
   const FLight& PL = Plan.Lights[L.Plan];
   if (PL.Room.StartsWith(TEXT("outside"))) continue;
   if (!InteriorLightShouldCastShadow(Plan, PL, Bx, By, Bz, L.bShadowActive))
   {
    SetLightShadowActive(L, false);
    continue;
   }
   const double DistM = FMath::Sqrt(FMath::Square(Bx - PL.At.X) + FMath::Square(By - PL.At.Y) + FMath::Square((Bz + 1.5) - PL.At.Z));
   const int32 Rank = PL.ShadowRank < 0 ? 1 : PL.ShadowRank;
   Passing.Add({ I, IsInStrictRoom(Plan, PL, Bx, By, Bz), Rank, L.bShadowActive ? DistM - 0.5 : DistM });
  }
  if (MaxActive <= 0 || Passing.Num() <= MaxActive)
  {
   for (const FCandidate& C : Passing) SetLightShadowActive(Lights[C.LightIdx], true);
   return;
  }
  Passing.StableSort([](const FCandidate& X, const FCandidate& Y)
  {
   if (X.bSameRoom != Y.bSameRoom) return X.bSameRoom;
   if (X.Rank != Y.Rank) return X.Rank < Y.Rank;
   return X.EffDist < Y.EffDist;
  });
  for (int32 K = 0; K < Passing.Num(); ++K) SetLightShadowActive(Lights[Passing[K].LightIdx], K < MaxActive);
 }

 // Convert the live UE pose to the plan's local (east, north, up) metres.
 FVector LightObserver(const FBuilt& B, const FVector& PlayerPos)
 {
  if (auto* Frame = B.CountyFrame.Get())
  {
   const FVector Local = Frame->GetComponentTransform().InverseTransformPosition(S47Three::ToUE(PlayerPos)) / 100.;
   return FVector(Local.X, -Local.Y, Local.Z);
  }
  return FVector(PlayerPos.X - B.Plan.Root.X, B.Plan.Root.Z - PlayerPos.Z, PlayerPos.Y - B.Plan.Root.Y);
 }

 void UpdateShadowGating(FBuilt& B, const FVector& PlayerPos, const FBuilt* InsideBuilding)
 {
  constexpr double Near = 4.0;
  const FBox4& Foot = B.Plan.Foot;
  const FVector Observer = LightObserver(B, PlayerPos);
  const double Bx = Observer.X, By = Observer.Y, Bz = Observer.Z;
  const double DistFoot = FMath::Sqrt(FMath::Square(FMath::Max3(Foot.X0 - Bx, 0., Bx - Foot.X1)) + FMath::Square(FMath::Max3(Foot.Y0 - By, 0., By - Foot.Y1)));
  const int32 Want = Near <= 0 || DistFoot < Near ? 1 : 0;
  if (Want == 0)
  {
   if (B.ShadowsNear != 0)
   {
    B.ShadowsNear = 0;
    for (FLightRt& L : B.Lights)
     if (L.bShadow && B.Plan.Lights.IsValidIndex(L.Plan) && !B.Plan.Lights[L.Plan].Room.StartsWith(TEXT("outside")))
      SetLightShadowActive(L, false);
   }
  }
  else
  {
   B.ShadowsNear = 1;
   SelectInteriorShadowLights(B.Plan, Bx, By, Bz, Near > 0 ? MaxInteriorShadowsPerBuilding : 0, B.Lights);
  }
  const bool bInOtherBuilding = InsideBuilding != nullptr && InsideBuilding != &B;
  const int32 WantOutside = OutsideShadowsShouldCast(Near, DistFoot, bInOtherBuilding, B.ShadowsOutsideNear == 1) ? 1 : 0;
  if (WantOutside != B.ShadowsOutsideNear)
  {
   B.ShadowsOutsideNear = WantOutside;
   const bool bWantOutside = WantOutside != 0;
   for (FLightRt& L : B.Lights)
    if (L.bShadow && B.Plan.Lights.IsValidIndex(L.Plan) && B.Plan.Lights[L.Plan].Room.StartsWith(TEXT("outside")))
     SetLightShadowActive(L, bWantOutside);
  }
 }
}

void Update(US47Main* M)
{
 if (!M || !M->Web || Built.IsEmpty()) return;
 bool bAny = false;
 const FBuilt* InsideBuilding = nullptr;
 FVector PlayerPos = FVector::ZeroVector;
 if (M->Player)
 {
  PlayerPos = FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Lift, M->Player->Pos.Z);
  for (const auto& Pair : Built)
  {
   const FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   const FVector Observer = LightObserver(B, PlayerPos);
   const double Bx = Observer.X, By = Observer.Y, Bz = Observer.Z;
   if (IsPlayerInsidePlan(B.Plan, Bx, By, Bz)) { InsideBuilding = &B; break; }
  }
 }
 for (auto& Pair : Built)
 {
  FBuilt& B = Pair.Value;
  if (!B.bOn) continue;
  bAny = true;
  // LOOK-VOLUMES-20261123: its exposure boxes drawn while their place's switch is on (a body only then; changed on the change only)
  if (!B.Exposure.IsEmpty())
  {
   const bool* Sw = PPSwitch(B.Plan.Id);
   const bool bWant = Sw && *Sw;
   for (FExposureRt& X : B.Exposure)
   {
    const int32 Alive = bWant && X.Mid.IsValid() && X.Pp.IsValid() ? 1 : 0;
    if (Alive == X.Alive) continue;
    X.Alive = Alive;
    UBoxComponent* Box = X.Box.Get();
    FS47StationLook::GiveBody(Box, Alive != 0);
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the exposure box in %s %s (%s %d): %+.2f EV, the box %s a body"), *B.Plan.Id, *X.Room,
     Alive ? TEXT("drawn") : TEXT("not drawn, as before"), LookVolumeCvar(B.Plan.Id), bWant ? 1 : 0, X.Ev, Box && Box->BodyInstance.IsValidBodyInstance() ? TEXT("has") : TEXT("has no"));
   }
  }
  // (the old studio's photograph is shown and hidden by the town's own night: kept out each frame; a handful of nodes)
  for (FS47Obj& O : B.HiddenObjs) if (O) O.SetVisible(false);
  if (!B.bLotMoved && !B.CountyFrame.IsValid()) B.bLotMoved = MoveLot(M->Web, B.Plan);
  // look2 + perf-b16a + perf-b17a + perf-b18a: outside* lights use an 80 m footprint gate (suppressed past 16/18 m on other buildings while indoors);
  // interior lights gate per 3D room (+1 m XY margin, [-0.5, +0.5] Z slab) with 5.5/7.0 m cross-room proximity and ShadowRank-prioritized cap (4) while within 4 m. Switched on state change only.
  if (M->Player) UpdateShadowGating(B, PlayerPos, InsideBuilding);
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
    if (!B.CountyFrame.IsValid())
    {
     const FDecided& D = *B.Plan.D;
     for (FS47Obstacle& O : Area->Obstacles)
      if (!O.bCircle && O.MaxX - O.MinX > 4 && O.MaxZ - O.MinZ > 4 && O.MinX >= D.OldX0 - 1.5 && O.MaxX <= D.OldX1 + 1.5 && O.MinZ >= D.OldZ0 - 1.5 && O.MaxZ <= D.OldZ1 + 1.5)
      { O.MinX = O.MinZ = 1e9; O.MaxX = O.MaxZ = 1e9 + 1; }
    }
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
    const FVector DoorW = PlanWorld(B, Pd.X, Pd.Y, Pd.Floor);
    if (!bNow && M->Player && FVector2D::Distance(FVector2D(M->Player->Pos.X, M->Player->Pos.Z), FVector2D(DoorW.X, DoorW.Z)) < 2.5) continue;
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
 double Lamp = S47CalicheAccess::TownLampLevel(); for (const auto& Pair : Built) if (Pair.Value.bOn) Lamp += S47CalicheAccess::LampLevel(Pair.Value.Plan.D->Access);
 const bool bAir = OnAirNow();
 Flicker(M);
 DriveFx(M);
 DriveFx2(M);
 ToneGround(M);
 DriveFilm(M);
 if (!(Dark == LastDark && FMath::Abs(Hour - LastHour) < 1. / 60 && Lamp == LastLamp && bAir == bLastAir))
 {
  LastDark = Dark; LastHour = Hour; LastLamp = Lamp; bLastAir = bAir;
  for (auto& Pair : Built) if (Pair.Value.bOn) ApplyLights(M, Pair.Value);
 }
 DriveNeon(M); // (NEON-20261119: after ApplyLights, so a new G.Now is never shown a frame without its tube)
}

bool AccessRoom(const FString& AccessId, FAccessRoom& Out)
{
 const FBuilt* B = FindOn(AccessId);
 if (!B || !B->Doors.IsValidIndex(B->Main)) return false;
 const FPlan& P = B->Plan;
 const FDoor& Dr = P.Doors[B->Doors[B->Main].Plan];
 Out.Id = P.D->Access; Out.Use = P.D->Use; Out.Root = B->CountyFrame.IsValid() ? S47Three::ToThree(B->CountyFrame->GetComponentLocation()) : P.Root; Out.X0 = P.Foot.X0; Out.X1 = P.Foot.X1; Out.Y0 = P.Foot.Y0; Out.Y1 = P.Foot.Y1;
 Out.Front = P.Front; Out.DoorY = Dr.Y; Out.Width = Dr.Width; Out.Height = Dr.Height; Out.bOpen = B->Doors[B->Main].bOpen; Out.DoorNode = B->Doors[B->Main].Node;
 return true;
}
FString ExtraAccessRoom() { return On(TEXT("radio")) ? FString(TEXT("Radio")) : FString(); }

bool MainDoorLocked(const FString& AccessId)
{
 const FBuilt* B = FindOn(AccessId);
 return B && B->Doors.IsValidIndex(B->Main) && Locked(*B, B->Plan.Doors[B->Doors[B->Main].Plan]);
}

namespace { void DayCheck(const FPlan& P, TFunctionRef<void(bool, const FString&)> Check); }
bool AuditMainLeaves(const FString& Id, TArray<UStaticMeshComponent*>& Leaves, double& Swing)
{
 const FBuilt* B = FindOn(Id);
 if (!B || !B->Doors.IsValidIndex(B->Main)) return false;
 const FDoorRt& Dr = B->Doors[B->Main];
 Swing = Dr.K;
 for (const auto& Leaf : Dr.Leaves) Leaves.Add(Leaf.Get());
 return Dr.bOpen == (Swing > .5) && Leaves.Num() == 2;
}

bool WorldTest(US47Main* M, TArray<FString>& Lines)
{
 int32 Checks = 0, Bad = 0;
 const auto Check = [&](bool bOk, const FString& What) { ++Checks; if (!bOk) { ++Bad; Lines.Add(TEXT("FAIL town remodel test: ") + What); } };
 if (!M || !M->Player || !M->Web || !M->World) { Lines.Add(TEXT("FAIL town remodel test: no world")); return false; }
 AS47Walker* Pl = M->Player.Get();
 const bool bCountyE = S47CountyMap::IsCountyE(M->Web->GetWorld());
 if (!bCountyE) Check(Asked().Num() == Ids().Num(), TEXT("all four buildings asked for"));
 for (const FString& Id : Asked()) { if (bCountyE && Id != TEXT("radio")) continue; const FBuilt* B = Find(Id); Check(B && B->bOn, FString::Printf(TEXT("%s asked for and does not stand: %s"), *Id, B ? *B->Why : TEXT("not read"))); }
 // ASYNC-TOWN-20261123: with the preload on, every asset Init loaded by name was on its list (one missing from the pack is on it too:
 // the list is what Init asks for, imported or not)
 if (PreVerdict.bRan)
  Check(PreVerdict.Missing == 0, FString::Printf(TEXT("async town: Init loaded %d assets by name, %d not on the preload list (the first: %s)"), PreVerdict.Noted, PreVerdict.Missing, *PreVerdict.FirstMissing));
 // The walker put down at a point of a floor: there, and on that floor.
 const auto Stands = [&](const FBuilt& BuiltB, double BX, double BY, double BZ, const FString& What)
 {
  const FPlan& P = BuiltB.Plan;
  const FVector At = PlanWorld(BuiltB, BX, BY, BZ);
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
   if (bFree) Stands(B, X, Y, R.Floor, TEXT("room ") + R.Id);
  }
  for (const FFlight& Fl : P.Flights)
   for (const double K : { .1, .3, .5, .7, .9 })
   {
    const double X = Fl.bAxisX ? FMath::Lerp(Fl.R.X0, Fl.R.X1, K) : (Fl.R.X0 + Fl.R.X1) / 2, Y = Fl.bAxisX ? (Fl.R.Y0 + Fl.R.Y1) / 2 : FMath::Lerp(Fl.R.Y0, Fl.R.Y1, K);
    Stands(B, X, Y, FMath::Lerp(Fl.Za, Fl.Zb, K), FString::Printf(TEXT("stair %s flight at %.0f%%"), *Fl.Stair, K * 100));
   }
  for (const FLanding& La : P.Landings) Stands(B, (La.R.X0 + La.R.X1) / 2, (La.R.Y0 + La.R.Y1) / 2, La.Z, TEXT("stair ") + La.Stair + TEXT(" landing"));
  // Under an upper floor the ground storey is still the ground storey: from the ground, in the middle of each upper room's rect.
  for (const FRoom& Up : P.Rooms)
   if (Up.Floor > 2)
    for (const FRoom& Under : P.Rooms)
     if (Under.Floor < .3 && Under.R.In((Up.R.X0 + Up.R.X1) / 2, (Up.R.Y0 + Up.R.Y1) / 2) && !P.HeldAt((Up.R.X0 + Up.R.X1) / 2, (Up.R.Y0 + Up.R.Y1) / 2, Under.Floor, .33))
      Stands(B, (Up.R.X0 + Up.R.X1) / 2, (Up.R.Y0 + Up.R.Y1) / 2, Under.Floor, TEXT("room ") + Under.Id + TEXT(" under ") + Up.Id);
  for (const FSpot& S : P.Spots)
  {
   const FRoom* R = P.Room(S.Room);
   if (R && !S.bSit) Stands(B, S.X, S.Y, R->Floor, (S.bNpc ? TEXT("NPC spot ") : TEXT("use spot ")) + S.Id);
  }
  // Each door with a leaf opens and shuts, its walk box with it (the player out of every doorway first).
  if (P.bStreetView) { const FVector Out = PlanWorld(B, P.StreetView.X, P.StreetView.Y, 0); Pl->Place(Out.X, Out.Z, 0); }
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
  // The day's walk inside (S47TownDay): each NPC spot reached from its node in a straight clear line, each edge clear of walls.
  DayCheck(P, Check);
  Lines.Add(FString::Printf(TEXT("town remodel test: %s (contract %s): %d rooms, %d flights, %d landings, %d spots, %d doors tried"), *P.Id, *P.Revision, P.Rooms.Num(), P.Flights.Num(), P.Landings.Num(), P.Spots.Num(), B.Doors.Num()));
 }
 // LOOK-VOLUMES-20261123: each exposure box as its switch has it: on, a body, the engine finds its own middle in it (0 cm: the volume
 // draws there), the sky kept and no exposure bias; off, no body (as before). Its switch turned and turned back: the change follows.
 Update(M);
 for (FLookVolume V : LookVolumes(FVector::ZeroVector))
 {
  const FS47StationLook::FVolumeState Mid = [&] { FBuilt* B = Find(V.Building); FExposureRt* X = B ? B->Exposure.FindByPredicate([&V](const FExposureRt& E) { return E.Room == V.Room; }) : nullptr;
   return X ? FS47StationLook::StateOf(X->Pp.Get(), X->Box.Get(), X->Mid.Get(), V.Centre) : FS47StationLook::FVolumeState(); }();
  Check(V.bAlive == V.bWanted && (V.bAlive ? V.bBody && Mid.bEyeIn && V.SkyKeep >= 100 && !V.bBias : !V.bBody),
   FString::Printf(TEXT("%s's exposure box in %s (%s %d): drawn %d, a body %d, its middle found in it %d (%.0f cm), SkyKeep %.0f, exposure bias %d"),
    *V.Building, *V.Room, *V.Cvar, V.bWanted ? 1 : 0, V.bAlive ? 1 : 0, V.bBody ? 1 : 0, Mid.bEyeIn ? 1 : 0, Mid.Distance, V.SkyKeep, V.bBias ? 1 : 0));
  if (bool* Sw = PPSwitch(V.Building))
  {
   const int32 Was = *Sw ? 1 : 0;
   *Sw = (Was == 0); Update(M);
   const bool bTurned = LookVolumes(FVector::ZeroVector).ContainsByPredicate([&V, Was](const FLookVolume& O) { return O.Building == V.Building && O.Room == V.Room && O.bBody == (Was == 0) && O.bAlive == (Was == 0); });
   *Sw = (Was != 0); Update(M);
   const bool bBack = LookVolumes(FVector::ZeroVector).ContainsByPredicate([&V](const FLookVolume& O) { return O.Building == V.Building && O.Room == V.Room && O.bBody == V.bBody && O.bAlive == V.bAlive; });
   Check(bTurned && bBack, FString::Printf(TEXT("%s's exposure box in %s: %s turned to %d and back, its body follows (%d, %d)"), *V.Building, *V.Room, *V.Cvar, Was ? 0 : 1, bTurned ? 1 : 0, bBack ? 1 : 0));
  }
  Lines.Add(FString::Printf(TEXT("town remodel test: look volume %s %s %+.2f EV (gain %.3f, gamma %.3f): %s"), *V.Building, *V.Room, V.Ev, V.Gain, V.Gamma, V.bAlive ? TEXT("drawn") : TEXT("not drawn")));
 }
#if WITH_EDITOR
 // Separate from the 443 ordinary checks. Measure the existing driver in one synchronous
 // on/off/on cycle, restoring town power even if the dark sample fails.
 FString PilotCase;
 if (FParse::Value(FCommandLine::Get(), TEXT("-S47BoothPower="), PilotCase))
 {
  const auto Probe = [&]()
  {
   const TCHAR* Args = FCommandLine::Get();
   FString Profile;
   if (!FParse::Param(Args, TEXT("S47AccessAudit")) || !FParse::Param(Args, TEXT("S47TownLightAudit"))
       || !FParse::Param(Args, TEXT("unattended")) || !FParse::Param(Args, TEXT("game"))
       || !FParse::Value(Args, TEXT("UserDir="), Profile) || !Profile.StartsWith(TEXT("/tmp/s47-ed129-"))
       || Profile.Contains(TEXT("..")) || Profile.Mid(15).Contains(TEXT("/"))
       || M->World->Area != TEXT("diner") || LightMode() != 1 || S47CalicheAccess::TownLampLevel() != 1.) return false;
   const bool bMoved = PilotCase == TEXT("Moved");
   if (!bMoved && PilotCase != TEXT("Base") && PilotCase != TEXT("Edited")) return false;
   const double Nominal = PilotCase == TEXT("Base") ? 200. : 275.;
   const double Shift = bMoved ? 10. : 0.;
   const FBuilt* Cinema = FindOn(TEXT("cinema"));
   if (!Cinema || !M->Web->TownLevel.IsValid() || LightOwner.Pin() != M->Web->TownLevel) return false;
   const FLightRt* Rt = Cinema->Lights.FindByPredicate([Cinema](const FLightRt& R)
   {
    return Cinema->Plan.Lights.IsValidIndex(R.Plan) && Cinema->Plan.Lights[R.Plan].Id == TEXT("booth_pilot");
   });
   if (!Rt) return false;
   const FLight& Pilot = Cinema->Plan.Lights[Rt->Plan];
   const FName Tag(TEXT("S47TownLight_cinema_booth_pilot"));
   ULocalLightComponent* Initial = Rt->Light.Get();
   if (!Initial || Pilot.Lumens != Nominal || Pilot.On != TEXT("always") || Pilot.Room != TEXT("booth")
       || !Pilot.At.Equals(FVector(-8.2 + Shift / 100., -1.28, 3.92), .0001)) return false;
   // cinema.json 4.85 x 9.85 m, two 600 lm fixtures, _look.json booth target 1.6.
   const double Lit = Nominal * (2. * 1.6 * 4.85 * 9.85) / (1200. + Nominal);
   const auto Sample = [&](int32 Phase, bool bOn)
   {
    const ULocalLightComponent* C = Rt->Light.Get();
    if (!C || C != Initial || !C->IsRegistered() || !C->bAffectsWorld || !C->ComponentHasTag(Tag)
        || C->GetClass() != UPointLightComponent::StaticClass() || C->IntensityUnits != ELightUnits::Lumens
        || !IsValid(C->GetOwner()) || C->GetOwner()->GetRootComponent() != C || !C->GetOwner()->ActorHasTag(Tag)
        || C->GetOwner()->IsHidden() || C->bHiddenInGame || C->GetWorld() != M->Web->GetWorld()
        || !C->GetPathName().StartsWith(TEXT("/Game/Signal47/Maps/Caliche_Town.Caliche_Town:PersistentLevel."))) return false;
    const FVector At = C->GetComponentLocation();
    const double Power = S47CalicheAccess::TownLampLevel();
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47 pilot %s phase=%d power=%.3f plan=%.2f base=%.6f component=%.6f visible=%d xyz=%.4f,%.4f,%.4f object=%s"),
     *PilotCase, Phase, Power, Pilot.Lumens, Rt->Base, C->Intensity, int32(C->IsVisible()), At.X, At.Y, At.Z, *C->GetPathName());
    const double Expected = bOn ? Lit : 0.;
    return Power == (bOn ? 1. : 0.) && Rt->K == Power && C->IsVisible() == bOn
        && At.Equals(FVector(797680. + Shift, 216328., 1282.7393), .001)
        && FMath::Abs(Rt->Base - Expected) < .001 && FMath::Abs(C->Intensity - Expected) < .001;
   };
   if (!Sample(0, true)) return false;
   S47CalicheAccess::SetLampLevel(0.); Update(M);
   const bool bDark = Sample(1, false);
   S47CalicheAccess::SetLampLevel(1.); Update(M);
   return Sample(2, true) && bDark;
  };
  if (!Probe()) { Lines.Add(TEXT("FAIL booth pilot power")); return false; }
  Lines.Add(TEXT("PASS booth pilot power ") + PilotCase);
 }
#endif
 Lines.Add(FString::Printf(TEXT("%s town remodel test: %d checks, %d failed"), Bad ? TEXT("FAIL") : TEXT("PASS"), Checks, Bad));
 return Bad == 0;
}

TArray<FLightCount> LightCounts()
{
 TArray<FLightCount> Out;
 for (const auto& Pair : Built)
 {
  if (!Pair.Value.bOn) continue;
  FLightCount& N = Out.AddDefaulted_GetRef(); N.Id = Pair.Key; N.Glows = Pair.Value.Glows.Num();
  for (const FLightRt& L : Pair.Value.Lights) if (const ULocalLightComponent* C = L.Light.Get(); C && C->IsVisible() && C->Intensity > 0) { ++N.Lit; N.Shadowed += C->CastShadows ? 1 : 0; }
 }
 return Out;
}

void PoseMainDoor(const FString& AccessId, double K)
{
 FBuilt* B = FindOn(AccessId);
 if (!B || !B->Doors.IsValidIndex(B->Main)) return;
 FDoorRt& Dr = B->Doors[B->Main];
 Dr.K = FMath::Clamp(K, 0., 1.); Dr.bOpen = Dr.K > .5;
 PoseDoor(*B, Dr);
}

TArray<FVector> PeekSpots(const FString& AccessId)
{
 TArray<FVector> Out;
 if (const FBuilt* B = FindOn(AccessId)) for (const FWindow& W : B->Plan.Windows) if (W.bPeek) Out.Add(PlanWorld(*B, W.PX, W.PY, 0));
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
  Out = PlanWorld(*B, S->X, S->Y, R ? R->Floor : 0);
  if (OutFace) *OutFace = PlanWorld(*B, S->Look.X, S->Look.Y, (R ? R->Floor : 0) + (S->bNpc ? 1.5 : S->Look.Z - (R ? R->Floor : 0)));
  return true;
 }
 if (const FAnchor* A = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == PointId; }))
 {
  Out = PlanWorld(*B, A->At.X, A->At.Y, A->At.Z);
  if (OutFace) *OutFace = PlanWorld(*B, A->At.X + A->NX, A->At.Y + A->NY, A->At.Z);
  return true;
 }
 return false;
}

bool Anchor(const FString& Building, const FString& AnchorId, FVector& OutAt, FVector& OutNormal)
{
 const FBuilt* B = FindOn(Building);
 const FAnchor* A = B ? B->Plan.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == AnchorId; }) : nullptr;
 if (!A) return false;
 OutAt = PlanWorld(*B, A->At.X, A->At.Y, A->At.Z);
 OutNormal = S47Three::ToThree(PlanDirUE(*B, FVector(A->NX, A->NY, 0)).GetSafeNormal() * 100.).GetSafeNormal();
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

namespace
{
 void DayCheck(const FPlan& P, TFunctionRef<void(bool, const FString&)> Check)
 {
  const TArray<FWalkNode> Ns = WalkNodes(P);
  for (const FSpot& S : P.Spots)
  {
   if (!S.bNpc) continue;
   const FRoom* R = P.Room(S.Room);
   if (!R || FMath::Abs(R->Floor) > .3) continue;
   FDaySpot D;
   if (!DaySpot(P.Id, S.Id, D)) { Check(false, FString::Printf(TEXT("%s NPC spot %s: no node of the day's walk in its room %s"), *P.Id, *S.Id, *S.Room)); continue; }
   const FWalkNode* N = Ns.FindByPredicate([&D](const FWalkNode& K) { return K.Id == D.Via; });
   Check(N && P.Clear(N->X, N->Y, S.X, S.Y, R->Floor, 0), FString::Printf(TEXT("%s NPC spot %s: the last walk from %s is not clear (a wall or furniture across it)"), *P.Id, *S.Id, *D.Via));
  }
 }
}

bool DayGraph(const FString& Building, TArray<FDayNode>& Nodes, TArray<FDayEdge>& Edges, FString& MainIn)
{
 const FBuilt* B = FindOn(Building);
 if (!B) return false;
 const FPlan& P = B->Plan;
 const TArray<FWalkNode> Ns = WalkNodes(P);
 for (const FWalkNode& N : Ns) { const FVector W = PlanWorld(*B, N.X, N.Y, N.Floor); Nodes.Add({ N.Id, W.X, W.Z }); }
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
 const FVector AtW = PlanWorld(*B, S->X, S->Y, 0);
 const FVector LookW = PlanWorld(*B, S->Look.X, S->Look.Y, 0);
 const double Yaw = FMath::Atan2(LookW.X - AtW.X, LookW.Z - AtW.Z);
 // A spot outside (the stoop, by the car, on a platform): where and facing only; the day keeps the way to it that it has.
 if (!P.Room(S->Room))
 {
  if (!S->Room.StartsWith(TEXT("outside")) && !S->Room.StartsWith(TEXT("platform:"))) return false;
  Out.X = AtW.X; Out.Z = AtW.Z; Out.bSit = S->bSit; Out.Yaw = Yaw; Out.Via.Reset();
  return true;
 }
 // (a spot on an upper floor is not the day's: the day's people keep to the ground storey, where their heights are right)
 if (FMath::Abs(P.Room(S->Room)->Floor) > .3) return false;
 Out.X = AtW.X; Out.Z = AtW.Z; Out.bSit = S->bSit;
 // The day's yaw: atan2(dx, dz) in three-space (east is a quarter turn); the frame's y is the world's -z.
 Out.Yaw = Yaw;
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

// CALICHE-GROUND-20261112: the before/after pictures' views (F10 "Caliche ground (M6)"): from the street, and from the front and the
// back corner on the diagonal, each standing on the land (Feet.Y NaN), looking at the corner's foot a little over the floor.
TArray<FTourView> GroundViews(const FString& Building)
{
 TArray<FTourView> Out;
 const FBuilt* B = FindOn(Building);
 if (!B) return Out;
 const FPlan& P = B->Plan;
 const FBox4& F = P.Foot;
 const double FX = P.Front > 0 ? F.X1 : F.X0, BX = P.Front > 0 ? F.X0 : F.X1;
 const auto Add = [&](const TCHAR* Name, const FVector2D& At, const FVector& Look) { FTourView V; V.Name = P.Id + TEXT("-ground-") + Name; V.Feet = PlanWorld(*B, At.X, At.Y, 0); V.Feet.Y = std::numeric_limits<double>::quiet_NaN(); V.Look = Look; V.Hour = 11; Out.Add(V); };
 const FVector2D Street = P.bStreetView ? P.StreetView : FVector2D(FX + P.Front * 14, (F.Y0 + F.Y1) / 2);
 Add(TEXT("street"), Street, PlanWorld(*B, (F.X0 + F.X1) / 2, (F.Y0 + F.Y1) / 2, .6));
 Add(TEXT("front-corner"), FVector2D(FX + P.Front * 7, F.Y0 - 7), PlanWorld(*B, FX, F.Y0, .2));
 Add(TEXT("back-corner"), FVector2D(BX - P.Front * 7, F.Y1 + 7), PlanWorld(*B, BX, F.Y1, .2));
 return Out;
}

FString GroundReport(const FString& Building, bool& bOk)
{
 bOk = false;
 const FBuilt* B = FindOn(Building);
 US47Main* M = Main.Get();
 if (!B || !M || !M->Web) return FString::Printf(TEXT("%s does not stand"), *Building);
 const FPlan& P = B->Plan;
 const FBox4& F = P.Foot;
 // each corner of the footprint: how far the land lies under the floor (more than the skirt's 2 m: a corner in the air; under 0: the
 // land over the floor); each exterior door: the land 1 m out from it against its floor (under 0.05: the door is under the land)
 double Lo = 1e9, Hi = -1e9, DoorWorst = 1e9; FString Corners, Doors;
 const double BaseY = PlanBaseY(*B);
 for (const double X : { F.X0, F.X1 }) for (const double Y : { F.Y0, F.Y1 })
 {
  const double Under = BaseY - GroundAt(M->Web, P, X + (X > F.X0 ? .3 : -.3), Y + (Y > F.Y0 ? .3 : -.3));
  Lo = FMath::Min(Lo, Under); Hi = FMath::Max(Hi, Under); Corners += FString::Printf(TEXT(" %.2f"), Under);
 }
 for (const FDoor& Dr : P.Doors)
 {
  if (!Dr.bExterior) continue;
  const FVector2D N = Dr.bAxisX ? FVector2D(0, Dr.Y > (F.Y0 + F.Y1) / 2 ? 1 : -1) : FVector2D(Dr.X > (F.X0 + F.X1) / 2 ? 1 : -1, 0);
  // (past a platform the door opens onto: its own edge, then a metre)
  FVector2D At(Dr.X + N.X, Dr.Y + N.Y);
  for (const FPlatform& Pl : P.Platforms) if (Pl.R.In(Dr.X + N.X * .3, Dr.Y + N.Y * .3)) { At = N.X > 0 ? FVector2D(Pl.R.X1 + 1, Dr.Y) : N.X < 0 ? FVector2D(Pl.R.X0 - 1, Dr.Y) : N.Y > 0 ? FVector2D(Dr.X, Pl.R.Y1 + 1) : FVector2D(Dr.X, Pl.R.Y0 - 1); break; }
  const double Under = BaseY + Dr.Floor - GroundAt(M->Web, P, At.X, At.Y);
  DoorWorst = FMath::Min(DoorWorst, Under); Doors += FString::Printf(TEXT(" %s %.2f"), *Dr.Id, Under);
 }
 const TCHAR* Site = GroundPadSite(P.Id);
 // (SurfaceY only: the drawn mesh is what was baked, so a pad asked for and not baked, skipped or forced, is a FAIL)
 const bool bOn = Site && GroundPadsSet.Contains(Site), bSkipped = Site && GroundPadsSkipped.Contains(Site), bBaked = bOn && S47GroundEdits::Baked(Site);
 bOk = Hi <= 2.0 && Lo >= .05 && DoorWorst >= .05 && !bSkipped && (!bOn || bBaked);
 return FString::Printf(TEXT("%s: the land under the floor at the corners%s m, out from the doors%s m; pad %s"), *P.Id, *Corners, *Doors,
  bSkipped ? TEXT("asked for but not baked: skipped (FAIL)") : !bOn ? TEXT("off (s47.town.GroundFeedSheriff 0)") : bBaked ? TEXT("on, baked into the ground mesh") : TEXT("on but NOT in the ground mesh (forced; FAIL)"));
}

TArray<FTourView> TourViews()
{
 TArray<FTourView> Out;
 for (const FString& Id : Ids())
 {
  const FBuilt* B = FindOn(Id);
  if (!B) continue;
  const FPlan& P = B->Plan;
  const FVector Mid = PlanWorld(*B, (P.Foot.X0 + P.Foot.X1) / 2, (P.Foot.Y0 + P.Foot.Y1) / 2, P.Height * .4);
  const FDoor* Dr = P.MainDoor();
  TArray<FTourView> Day;
  const auto Outside = [&](const TCHAR* Name, const FVector2D& At, const FVector& Look) { FTourView V; V.Name = Id + TEXT("-") + Name; V.Feet = PlanWorld(*B, At.X, At.Y, 0); V.Feet.Y = std::numeric_limits<double>::quiet_NaN(); V.Look = Look; Day.Add(V); };
  if (P.bStreetView) Outside(TEXT("street"), P.StreetView, Mid);
  // Along the street from each side, and close at the door.
  Outside(TEXT("street-north"), FVector2D(P.Front * 9, P.Foot.Y1 + 9), Mid);
  Outside(TEXT("street-south"), FVector2D(P.Front * 9, P.Foot.Y0 - 9), Mid);
  if (Dr) Outside(TEXT("door"), FVector2D(Dr->X + P.Front * 4.5, Dr->Y + 1.2), PlanWorld(*B, Dr->X, Dr->Y, 1.4));
  if (P.bYardView) Outside(TEXT("yard"), P.YardView, Mid);
  for (const FRoom& R : P.Rooms)
  {
   // From a quarter in at one corner toward the far one, and back the other way: both ends of every room.
   const double W = R.R.X1 - R.R.X0, H = R.R.Y1 - R.R.Y0;
   for (const int32 Side : { 0, 1 })
   {
    FTourView V; V.Name = FString::Printf(TEXT("%s-room-%s-%s"), *Id, *R.Id, Side ? TEXT("b") : TEXT("a"));
    const double KX = Side ? .8 : .2, KY = Side ? .8 : .2;
    // (look2: a corner on an NPC's spot would stand inside whoever sits there (Earl at the console): a little further in)
    double FX = R.R.X0 + W * KX, FY = R.R.Y0 + H * KY;
    for (const double K2 : { .3, .38 })
     if (P.Spots.ContainsByPredicate([&](const FSpot& Sp) { return Sp.bNpc && FVector2D::Distance(FVector2D(Sp.X, Sp.Y), FVector2D(FX, FY)) < .6; }))
     { FX = R.R.X0 + W * (Side ? 1 - K2 : K2); FY = R.R.Y0 + H * (Side ? 1 - K2 : K2); }
    V.Feet = PlanWorld(*B, FX, FY, R.Floor);
    V.Look = PlanWorld(*B, R.R.X0 + W * (1 - KX), R.R.Y0 + H * (1 - KY), R.Floor + 1.3);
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
   FTourView V; V.Name = Id + TEXT("-npc-") + Sp.Id; V.Feet = PlanWorld(*B, At.X, At.Y, R->Floor); V.Look = PlanWorld(*B, Sp.X, Sp.Y, R->Floor + 1.0); Day.Add(V);
   // And from the street through the front windows, where the spot is in a front room: what a passer-by sees of who is there.
   // (look2: where the contract has a window that peeks at this spot, its peek_stand: the line to the chair goes through the glass)
   const FWindow* Peek = P.Windows.FindByPredicate([&](const FWindow& Wi) { return Wi.bPeek && Wi.PeekTarget == Sp.Id; });
   if (FMath::Abs(Sp.X) < 6 && R->Floor < .3) { FTourView S2; S2.Name = Id + TEXT("-npc-") + Sp.Id + TEXT("-fromstreet"); S2.Feet = PlanWorld(*B, P.Front * 5.5, Sp.Y + 1.2, 0);
    // (the contract's peek_stand: from the line through the window's middle the wall filled the picture, 19 Nov L3)
    if (Peek) S2.Feet = PlanWorld(*B, Peek->PX, Peek->PY, 0);
    S2.Feet.Y = std::numeric_limits<double>::quiet_NaN(); S2.Look = PlanWorld(*B, Sp.X, Sp.Y, R->Floor + 1.1); Day.Add(S2); }
  }
  for (const FView& Vw : P.Views) { FTourView V; V.Name = Id + TEXT("-view-") + Vw.Name; V.Feet = PlanWorld(*B, Vw.At.X, Vw.At.Y, FMath::Max(0., Vw.At.Z - 1.62)); if (!P.Foot.In(Vw.At.X, Vw.At.Y)) V.Feet.Y = std::numeric_limits<double>::quiet_NaN(); /* (outside: on the ground the game has there) */ V.Look = PlanWorld(*B, Vw.Look.X, Vw.Look.Y, Vw.Look.Z); Day.Add(V); }
  for (FTourView V : Day) { V.Hour = 12; V.Name += TEXT("-day"); Out.Add(V); }
 }
 // The night after every day view: the clock only goes forward.
 const int32 Days = Out.Num();
 for (int32 I = 0; I < Days; ++I) { FTourView V = Out[I]; V.Hour = 22; V.Name = V.Name.LeftChop(4) + TEXT("-night"); Out.Add(V); }
 // And at one in the morning: what only the small hours have (1420 AM on the air: the ON AIR lamps, Earl at the console).
 for (int32 I = 0; I < Days; ++I) { FTourView V = Out[I]; V.Hour = 1; V.Name = V.Name.LeftChop(4) + TEXT("-0100"); Out.Add(V); }
 return Out;
}

const TCHAR* LookVolumeCvar(const FString& Building)
{
 const bool* Sw = PPSwitch(Building);
 return Sw == &bPPCinema ? TEXT("PPCinema") : Sw == &bPPFeed ? TEXT("PPFeed") : Sw == &bPPSheriff ? TEXT("PPSheriff") : TEXT("");
}

void SetLookVolumeForTest(const FString& Building, bool bOn)
{
 if (bool* Sw = PPSwitch(Building)) *Sw = bOn;
}

TArray<FLookVolume> LookVolumes(const FVector& EyeUE)
{
 TArray<FLookVolume> Out;
 for (const auto& Pair : Built)
 {
  const FBuilt& B = Pair.Value;
  if (!B.bOn) continue;
  const bool* Sw = PPSwitch(B.Plan.Id);
  for (const FExposureRt& X : B.Exposure)
  {
   FLookVolume V;
   V.Building = B.Plan.Id; V.Room = X.Room; V.Cvar = LookVolumeCvar(B.Plan.Id); V.Ev = X.Ev;
   const FTrim T = TrimOf(X.Ev);
   V.Gain = T.Gain; V.Gamma = T.Gamma;
   V.bWanted = Sw && *Sw;
   V.bAlive = X.Alive == 1;
   UPostProcessComponent* Pp = X.Pp.Get();
   const FS47StationLook::FVolumeState St = FS47StationLook::StateOf(Pp, X.Box.Get(), X.Mid.Get(), EyeUE);
   V.bBody = St.bBody; V.bEyeIn = St.bEyeIn; V.Distance = St.Distance; V.SkyKeep = St.SkyKeep;
   V.bBias = Pp && Pp->Settings.bOverride_AutoExposureBias;
   if (const UBoxComponent* Box = X.Box.Get()) V.Centre = Box->GetComponentLocation();
   Out.Add(V);
  }
 }
 return Out;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bAll = true;
 const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("town remodel: ") + What); };
 // look2: the flicker curves stay within 0..1 and are the same for the same time; the hooks hold a group down and spare "always".
 {
  bool bCurves = true;
  for (const TCHAR* C : { TEXT("tube"), TEXT("dying"), TEXT("neon") })
   for (double T = 0; T < 120; T += .37) { const double K = FlickerAt(C, T); bCurves &= K >= 0 && K <= 1.0001 && K == FlickerAt(C, T); }
  FBuilt Fake; Fake.Ov.Add(TEXT("room:hall")).Level = .25; Fake.BlackoutUntil = 10;
  const bool bHooks = FMath::IsNearlyEqual(GroupMul(Fake, TEXT("open"), TEXT("hall"), 20, 0), .25) && GroupMul(Fake, TEXT("open"), TEXT("foyer"), 20, 0) == 1
   && GroupMul(Fake, TEXT("open"), TEXT("foyer"), 5, 0) == 0 && GroupMul(Fake, TEXT("always"), TEXT("foyer"), 5, 0) == 1;
  Check(bCurves && bHooks, TEXT("look2: flicker curves in 0..1 and deterministic; a group's level, a blackout sparing the battery lamps"));
 }
 // LOOK-VOLUMES-20261123: each exposure in _look.json drawn as its trim (through M_StationLook's own HLSL, FS47Look86::Shade): black
 // stays black, white under the top and not dimmed past 0.85 (nothing blown, nothing crushed), the mid grey moved the EV's way by about
 // its 2.2nd root; the sky kept (SkyKeep); every building with an exposure has its switch, and each switch reads 0 or 1
 {
  int32 N = 0, Bad = 0; FString Worst;
  const TSharedPtr<FJsonObject> Ex = S47J::Obj(Look(), TEXT("exposure"));
  if (Ex.IsValid())
   for (const auto& Bld : Ex->Values)
   {
    const FString BKey(Bld.Key);
    const TSharedPtr<FJsonObject> Rooms = Bld.Value.IsValid() ? Bld.Value->AsObject() : nullptr;
    if (!Rooms.IsValid()) continue;
    for (const auto& Rm : Rooms->Values)
    {
     const FString RKey(Rm.Key);
     const double Ev = Rm.Value.IsValid() ? Rm.Value->AsNumber() : 0;
     const FTrim T = TrimOf(Ev);
     FS47Look86::FParams Pr; Pr.Gain = FVector(T.Gain); Pr.Gamma = FVector(T.Gamma);
     const double Black = FS47Look86::Shade(Pr, FVector::ZeroVector).GetMax(), White = FS47Look86::Shade(Pr, FVector::OneVector).GetMin(), Mid = FS47Look86::Shade(Pr, FVector(TrimMid)).X;
     const double Want = TrimMid * FMath::Pow(2.0, FMath::Clamp(Ev, -TrimMaxEv, TrimMaxEv) / 2.2);
     const bool bOk = Black <= 1.0 / 255 && White <= 1 && White >= .85 && FMath::Abs(Mid - Want) <= .02 && PPSwitch(BKey) != nullptr;
     ++N; if (!bOk) { ++Bad; if (Worst.IsEmpty()) Worst = FString::Printf(TEXT(" (not: %s %s %+.2f EV: black %.3f white %.3f mid %.3f for %.3f, switch %s)"), *BKey, *RKey, Ev, Black, White, Mid, Want, PPSwitch(BKey) ? TEXT("yes") : TEXT("none")); }
    }
   }
  bool bSwitches = true;
  for (const bool* Sw : { &bPPCinema, &bPPFeed, &bPPSheriff }) { const int32 V = *Sw ? 1 : 0; bSwitches &= V == 0 || V == 1; }
  Check(N > 0 && Bad == 0 && bSwitches && TrimSkyKeep >= 100, FString::Printf(TEXT("look volumes: %d exposures in _look.json drawn as trims (darker by a gain, lighter by a gamma: black kept, white not blown), SkyKeep %.0f (the star sky kept); PPCinema %d, PPFeed %d, PPSheriff %d%s"),
   N, TrimSkyKeep, bPPCinema ? 1 : 0, bPPFeed ? 1 : 0, bPPSheriff ? 1 : 0, *Worst));
 }
 // ASYNC-TOWN-20261123: the preload's list, built from the contracts that are there (no world, nothing loaded, imported or not): each
 // building's parts first in its contract's order, its step and walk materials, the shared meshes and materials Stand loads by name;
 // each path once and valid, the same list twice; the switches. With no contract there is nothing to list and nothing fails.
 {
  TArray<FPreloadGroup> Groups, Again; TArray<FString> All, All2;
  BuildPreload(false, Groups, All); BuildPreload(false, Again, All2);
  int32 Contracts = 0, Sum = 0, Here = 0; FString Bad;
  for (const FString& Id : Asked())
  {
   FPlan P; FString Why; bool bMissing = false;
   if (!P.Load(Id, Why, bMissing)) continue;
   ++Contracts;
   const FPreloadGroup* G = Groups.FindByPredicate([&Id](const FPreloadGroup& K) { return K.Id == Id; });
   if (!G) { Bad = Id + TEXT(" has no share"); continue; }
   TArray<FString> Parts;
   for (const FPart& Pt : P.Parts) Parts.AddUnique(MeshPath(P, Pt.Name));
   for (int32 I = 0; I < Parts.Num() && Bad.IsEmpty(); ++I) if (!G->Paths.IsValidIndex(I) || G->Paths[I] != Parts[I]) Bad = FString::Printf(TEXT("%s's part %d is not %s"), *Id, I, *Parts[I]);
   TArray<FString> Want = { PathCube, PathLit, PathStain, PathDisc, PathPlane, PathAdd, PathTrim, FarmPath(FarmBand), FarmPath(FarmField) };
   for (const FLink& L : P.Links) for (const bool bCheek : { false, true }) Want.Add(WornPath(P, StepMaterial(P, L, bCheek)));
   if (Id == TEXT("cinema")) { Want.Add(PathPosterPlane); for (const auto& Pr : CinemaPrints) Want.Add(PosterPath(Pr[1])); }
   for (const FString& Wp : Want) if (!Wp.IsEmpty() && !All.Contains(Wp) && Bad.IsEmpty()) Bad = Id + TEXT(": ") + Wp + TEXT(" is not on the list");
  }
  TSet<FString> Seen;
  for (const FPreloadGroup& G : Groups)
   for (const FString& Pth : G.Paths)
   {
    ++Sum;
    if (!FPackageName::IsValidObjectPath(Pth) || Seen.Contains(Pth)) { if (Bad.IsEmpty()) Bad = Pth + TEXT(" is not a valid path or is there twice"); continue; }
    Seen.Add(Pth);
    Here += FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Pth));
   }
  const bool bSame = All == All2 && Groups.Num() == Again.Num() && Sum == All.Num() && Groups.Num() == Contracts;
  const TCHAR* const Both = PreloadOff(true, 0, true);
  const bool bSwitch = !PreloadOff(false, 1, false) && PreloadOff(true, 1, false) && PreloadOff(false, 0, false) && PreloadOff(false, 1, true) && Both && FCString::Strcmp(Both, TEXT("-S47NoAsyncTown")) == 0;
  const bool bLine = PreloadLine(170, 3.256, .5) == TEXT("S47: async town: 170 packages preloaded in 3.26 s, Init waited 0.50 s");
  Check(Bad.IsEmpty() && bSame && bSwitch && bLine, FString::Printf(TEXT("async town: the preload list from %d contracts holds %d assets (%d of them imported here), each building's parts first in its contract's order, its step and walk materials and the shared ones, each once, the same twice; -S47NoAsyncTown or s47.startup.AsyncTown 0 (now %d) keep the old way%s"),
   Contracts, All.Num(), Here, AsyncTownVal(), Bad.IsEmpty() ? TEXT("") : *(TEXT(": ") + Bad)));
 }
 // LAG-STARTUP-20261126 (s47.startup.EarlyTownCheck): worker Load + Check matches synchronous Load + Check, BuildPreload reuses ready
 // results without draining them before Init, and mismatched-force / empty-cache fallbacks match identically (headless-safe).
 {
  TMap<FString, TFuture<TSharedPtr<FEarlyPlan>>> SavedEarly = MoveTemp(GEarlyPlans);
  const bool bSavedForce = bEarlyForce;
  GEarlyPlans.Reset();

  LaunchEarlyPlans(false);
  for (auto& Pair : GEarlyPlans) if (Pair.Value.IsValid()) Pair.Value.Wait();

  TArray<FPreloadGroup> EarlyGroups, SyncGroups;
  TArray<FString> EarlyAll, SyncAll;
  BuildPreload(false, EarlyGroups, EarlyAll);

  bool bEarlyParity = GEarlyPlans.Num() == Asked().Num();
  FString EarlyBad;
  if (!bEarlyParity) EarlyBad = TEXT("BuildPreload drained GEarlyPlans");

  for (const FString& PlanId : Asked())
  {
   const TSharedPtr<FEarlyPlan> Early = TakeEarlyPlan(PlanId, false);
   FPlan SyncPlan; FString SyncWhy; bool bSyncMissing = false;
   const bool bSyncLoaded = SyncPlan.Load(PlanId, SyncWhy, bSyncMissing, false);
   TArray<FString> SyncFails;
   if (bSyncLoaded) SyncPlan.Check(SyncFails);

   bool bMatch = Early.IsValid()
    && Early->bLoaded == bSyncLoaded
    && Early->bMissing == bSyncMissing
    && Early->Why == SyncWhy
    && Early->Fails == SyncFails;
   if (bMatch && bSyncLoaded)
   {
    bMatch = Early->Plan.Id == SyncPlan.Id
     && Early->Plan.Revision == SyncPlan.Revision
     && Early->Plan.bSide == SyncPlan.bSide
     && Early->Plan.Root.Equals(SyncPlan.Root, 1e-9)
     && Early->Plan.Front == SyncPlan.Front
     && Early->Plan.Height == SyncPlan.Height
     && Early->Plan.Parts.Num() == SyncPlan.Parts.Num()
     && Early->Plan.Rooms.Num() == SyncPlan.Rooms.Num()
     && Early->Plan.Doors.Num() == SyncPlan.Doors.Num()
     && Early->Plan.Walls.Num() == SyncPlan.Walls.Num()
     && Early->Plan.Furniture.Num() == SyncPlan.Furniture.Num()
     && Early->Plan.Lights.Num() == SyncPlan.Lights.Num()
     && Early->Plan.Spots.Num() == SyncPlan.Spots.Num()
     && Early->Plan.Anchors.Num() == SyncPlan.Anchors.Num()
     && Early->Plan.Links.Num() == SyncPlan.Links.Num()
     && Early->Plan.Routes.Num() == SyncPlan.Routes.Num();
    for (int32 PartIdx = 0; bMatch && PartIdx < SyncPlan.Parts.Num(); ++PartIdx)
    {
     const FPart& Ep = Early->Plan.Parts[PartIdx];
     const FPart& Sp = SyncPlan.Parts[PartIdx];
     bMatch = Ep.Name == Sp.Name && Ep.Role == Sp.Role && Ep.Materials == Sp.Materials;
    }
   }
   if (!bMatch)
   {
    bEarlyParity = false;
    if (EarlyBad.IsEmpty()) EarlyBad = PlanId + TEXT(" worker plan/check parity mismatch");
   }
  }

  // Empty GEarlyPlans -> synchronous fallback in BuildPreload and TakeEarlyPlan.
  const bool bDrained = GEarlyPlans.IsEmpty();
  BuildPreload(false, SyncGroups, SyncAll);
  bool bPreloadParity = bDrained && EarlyAll == SyncAll && EarlyGroups.Num() == SyncGroups.Num();
  for (int32 GroupIdx = 0; bPreloadParity && GroupIdx < SyncGroups.Num(); ++GroupIdx)
   bPreloadParity = EarlyGroups[GroupIdx].Id == SyncGroups[GroupIdx].Id && EarlyGroups[GroupIdx].Paths == SyncGroups[GroupIdx].Paths;
  if (!bPreloadParity && EarlyBad.IsEmpty()) EarlyBad = TEXT("BuildPreload ready/fallback mismatch");

  // Mismatched bForce falls back to nullptr and cleanly waits/resets remaining worker futures.
  bool bForceFallbackOk = true;
  if (!Ids().IsEmpty())
  {
   LaunchEarlyPlans(false);
   bForceFallbackOk = !TakeEarlyPlan(Ids()[0], true).IsValid();
   WaitAndResetEarlyPlans();
  }
  if (!bForceFallbackOk && EarlyBad.IsEmpty()) EarlyBad = TEXT("mismatched bForce did not fall back");

  GEarlyPlans = MoveTemp(SavedEarly);
  bEarlyForce = bSavedForce;
  const int32 EarlySwitch = CVarEarlyTownCheck.GetValueOnGameThread();
  const bool bEarlySwitchOk = EarlySwitch == 0 || EarlySwitch == 1;
  Check(bEarlyParity && bPreloadParity && bForceFallbackOk && bEarlySwitchOk,
   FString::Printf(TEXT("early town check: worker Load+Check matches synchronous Load+Check for %d buildings, BuildPreload ready/fallback parity, bForce mismatch fallback; s47.startup.EarlyTownCheck %d%s"),
    Asked().Num(), EarlySwitch, EarlyBad.IsEmpty() ? TEXT("") : *(TEXT(": ") + EarlyBad)));
 }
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
   const FVector Probe = Dr ? PlanWorld(B, Dr->X - B.Plan.Front * .8, Dr->Y, Dr->Floor) : FVector::ZeroVector;
   const bool bFloor = Dr && FloorAt(Probe.X, Probe.Z, PlanBaseY(B), Y) && FMath::Abs(Y - Probe.Y) < .01;
   Check(bRoom && bFloor, FString::Printf(TEXT("%s stands: its room and main door answer in S47CalicheAccess as %s, its floor is under the feet inside the door"), *Pair.Key, B.Plan.D->Access));
  }
  else Lines.Add(FString::Printf(TEXT("SKIP town remodel: %s does not stand (%s)"), *Pair.Key, *B.Why));
 }
 // LOOK-VOLUMES-20261123, in this world: each exposure box given its body and the sky kept while its switch is on, none (as before) at 0
 // (Update gives it the next frame: a box not yet given is skipped)
 for (const FLookVolume& V : LookVolumes(FVector::ZeroVector))
 {
  const FBuilt* B = Find(V.Building);
  const FExposureRt* X = B ? B->Exposure.FindByPredicate([&V](const FExposureRt& E) { return E.Room == V.Room; }) : nullptr;
  if (!X || X->Alive < 0) { Lines.Add(FString::Printf(TEXT("SKIP town remodel: %s's exposure box in %s not given its body yet"), *V.Building, *V.Room)); continue; }
  Check(V.bAlive ? V.bBody && V.SkyKeep >= 100 && !V.bBias : !V.bBody, FString::Printf(TEXT("look volumes: %s's exposure box in %s %s (%s %d): %s a body, SkyKeep %.0f, %s"),
   *V.Building, *V.Room, V.bAlive ? TEXT("drawn") : TEXT("not drawn, as before"), *V.Cvar, V.bWanted ? 1 : 0, V.bBody ? TEXT("has") : TEXT("has no"), V.SkyKeep, V.bBias ? TEXT("an exposure bias") : TEXT("no exposure bias")));
 }
 // TOWN-REMODEL-20261112: front walk slab continuity, non-overlapping kerb/slab X ranges, recessed joint backing, 0 NaNs
 {
  const auto FiniteVec = [](const FVector& Vec) { return FMath::IsFinite(Vec.X) && FMath::IsFinite(Vec.Y) && FMath::IsFinite(Vec.Z); };
  const auto RadioLand = [](double SX, double SY, double& OutSurf, double& OutGrnd)
  {
   const double Base = -.22 + (SY + 7.3) * .006 + (SX + 2.7) * .004;
   const double Hump = FMath::Max(0., .06 - FMath::Abs(SY - 1.2) * .08);
   OutGrnd = Base;
   OutSurf = Base + Hump;
  };
  const FFrontWalkLayout Radio = BuildFrontWalkLayout(-2.7, 0.0, -1.0, -7.3, 7.3, 2.5, .05, .03, RadioLand);
  bool bRadioOk = Radio.bValid && Radio.Slabs.Num() == 6 && Radio.Joints.Num() == 5 && Radio.NodeTop.Num() == 7
   && FMath::IsNearlyEqual(Radio.SlabW + Radio.KerbW, 2.7, 1e-9);
  for (int32 I = 0; I < Radio.Slabs.Num(); ++I)
  {
   const FFrontWalkSlab& Sb = Radio.Slabs[I];
   bRadioOk &= FiniteVec(Sb.SlabCenter) && FiniteVec(Sb.SlabSize) && FiniteVec(Sb.KerbCenter) && FiniteVec(Sb.KerbSize) && FMath::IsFinite(Sb.RollDeg);
   const double SlabMinX = Sb.SlabCenter.X - Sb.SlabSize.X * .5;
   const double KerbMaxX = Sb.KerbCenter.X + Sb.KerbSize.X * .5;
   bRadioOk &= KerbMaxX <= SlabMinX + 1e-9;
   if (I + 1 < Radio.Slabs.Num())
   {
    bRadioOk &= FMath::IsNearlyEqual(Sb.TopB, Radio.Slabs[I + 1].TopA, 1e-9);
    bRadioOk &= FMath::IsNearlyEqual(Sb.TopB, Radio.Joints[I].Top, 1e-9);
   }
   for (const double T : { 0., .25, .5, .75, 1. })
   {
    const double SY = FMath::Lerp(Sb.Y0, Sb.Y1, T);
    double MaxS = -1e9;
    for (const double SX : { -2.7, -1.35, 0.0 }) { double Sf = 0., Gr = 0.; RadioLand(SX, SY, Sf, Gr); MaxS = FMath::Max(MaxS, Sf); }
    bRadioOk &= FMath::Lerp(Sb.TopA, Sb.TopB, T) >= MaxS + .05 - 1e-9;
   }
  }
  for (const FFrontWalkJoint& Jt : Radio.Joints)
  {
   bRadioOk &= FiniteVec(Jt.SlabCenter) && FiniteVec(Jt.SlabSize) && FiniteVec(Jt.KerbCenter) && FiniteVec(Jt.KerbSize);
   const double ActualSlabTop = Jt.SlabCenter.Z + Jt.SlabSize.Y * .5;
   const double ActualKerbTop = Jt.KerbCenter.Z + Jt.KerbSize.Y * .5;
   bRadioOk &= Jt.SlabSize.Z >= .018 && Jt.JointTop <= Jt.Top - .005 && ActualSlabTop <= Jt.Top - .005
    && ActualKerbTop <= Jt.Top + .03 - .005 && Jt.SlabSize.X < Radio.SlabW && Jt.bHasKerbStrip;
  }

  const FFrontWalkLayout Cinema = BuildFrontWalkLayout(0.0, 4.2, 1.0, -10.3, 10.3, 2.5, .05, .03,
   [](double, double SY, double& OutSurf, double& OutGrnd) { OutSurf = OutGrnd = -.30 - (SY + 10.3) * .03; });
  bool bCinemaOk = Cinema.bValid && Cinema.Slabs.Num() == 8 && Cinema.Joints.Num() == 7;
  for (int32 I = 0; I < Cinema.Slabs.Num(); ++I)
  {
   const FFrontWalkSlab& Sb = Cinema.Slabs[I];
   bCinemaOk &= FiniteVec(Sb.SlabCenter) && FiniteVec(Sb.SlabSize) && Sb.RollDeg < -1.0;
   const double SlabMaxX = Sb.SlabCenter.X + Sb.SlabSize.X * .5;
   const double KerbMinX = Sb.KerbCenter.X - Sb.KerbSize.X * .5;
   bCinemaOk &= SlabMaxX <= KerbMinX + 1e-9;
   if (I + 1 < Cinema.Slabs.Num()) bCinemaOk &= FMath::IsNearlyEqual(Sb.TopB, Cinema.Slabs[I + 1].TopA, 1e-9);
  }

  const FFrontWalkLayout Feed = BuildFrontWalkLayout(0.0, 3.6, 1.0, -12.3, 4.3, 2.5, -.03, 0.0,
   [](double, double, double& OutSurf, double& OutGrnd) { OutSurf = OutGrnd = -.34; });
  bool bFeedOk = Feed.bValid && Feed.Slabs.Num() == 7 && Feed.Joints.Num() == 6;
  for (const FFrontWalkSlab& Sb : Feed.Slabs)
  {
   bFeedOk &= FMath::Abs(Sb.RollDeg) < 1e-9 && FMath::IsNearlyEqual(Sb.TopA, -.37, 1e-9)
    && (Sb.SlabCenter.X + Sb.SlabSize.X * .5) <= (Sb.KerbCenter.X - Sb.KerbSize.X * .5) + 1e-9;
  }
  for (const FFrontWalkJoint& Jt : Feed.Joints)
  {
   const double ActualSlabTop = Jt.SlabCenter.Z + Jt.SlabSize.Y * .5;
   bFeedOk &= !Jt.bHasKerbStrip && Jt.SlabSize.Y >= .20 - 1e-9 && ActualSlabTop <= Jt.Top - .005;
  }

  const FFrontWalkLayout Single = BuildFrontWalkLayout(-1.5, 0.0, -1.0, -1.0, 1.0, 2.5, .05, .03,
   [](double, double, double& OutSurf, double& OutGrnd) { OutSurf = OutGrnd = -.2; });
  const bool bSingleOk = Single.bValid && Single.Slabs.Num() == 1 && Single.Joints.IsEmpty()
   && FMath::IsNearlyEqual(Single.Slabs[0].SlabLen, Single.Slabs[0].SlopeLen, 1e-9);

  Check(bRadioOk && bCinemaOk && bFeedOk && bSingleOk,
   TEXT("front walk slabs: continuous joint elevations across unpadded slopes (radio, cinema), non-overlapping kerb/slab X ranges, recessed joint backing strips, flat pad with zero kerb up (feed), and single-slab edge case"));
 }
 // perf-b17a + perf-b18a: per-light 3D interior shadow gating (room match + 1 m XY margin / [-0.5, +0.5] Z slab, 5.5/7.0 m 3D cross-room proximity from eye Bz + 1.5 m, 8.0/10.5 m missing-room fallback)
 {
  FPlan ShadowPlan;
  FRoom Foyer; Foyer.Id = TEXT("foyer"); Foyer.R = { 0., 2., 0., 2. };
  FRoom Hall; Hall.Id = TEXT("hall"); Hall.R = { 12., 35., 0., 16. };
  FRoom Booth; Booth.Id = TEXT("booth"); Booth.R = { -8.925, -4.075, -4.925, 4.925 }; Booth.Floor = 3.0; Booth.Ceiling = 5.7;
  FRoom StairS; StairS.Id = TEXT("stair_s"); StairS.R = { -9.875, -4.075, -9.7, -5.075 }; StairS.Floor = 0.0; StairS.Ceiling = 5.7;
  FRoom CinemaHall; CinemaHall.Id = TEXT("cinema_hall"); CinemaHall.R = { -20.875, -10.125, -7.375, 7.375 }; CinemaHall.Floor = 0.0; CinemaHall.Ceiling = 6.6;
  FRoom BadCeil; BadCeil.Id = TEXT("bad_ceil"); BadCeil.R = { 40., 50., 0., 4. }; BadCeil.Floor = 3.0; BadCeil.Ceiling = 3.0;
  ShadowPlan.Rooms = { Foyer, Hall, Booth, StairS, CinemaHall, BadCeil };

  FLight FoyerLight; FoyerLight.Id = TEXT("l_foyer"); FoyerLight.Room = TEXT("foyer"); FoyerLight.At = FVector(1., 1., 1.5); FoyerLight.Reach = 4.0;
  FLight HallLight; HallLight.Id = TEXT("l_hall"); HallLight.Room = TEXT("hall"); HallLight.At = FVector(34., 8., 1.5); HallLight.Reach = 12.0;
  FLight UnlistedLight; UnlistedLight.Id = TEXT("l_unlisted"); UnlistedLight.Room = TEXT("unlisted"); UnlistedLight.At = FVector(0., 0., 1.5); UnlistedLight.Reach = 6.0;
  FLight BoothLight; BoothLight.Id = TEXT("booth_2"); BoothLight.Room = TEXT("booth"); BoothLight.At = FVector(-6.3, 2.5, 5.5); BoothLight.Reach = 6.0;
  FLight StairUpLight; StairUpLight.Id = TEXT("stair_s_up"); StairUpLight.Room = TEXT("stair_s"); StairUpLight.At = FVector(-6.6, -7.4, 5.5); StairUpLight.Reach = 6.0;
  FLight HighHallLight; HighHallLight.Id = TEXT("hall_1_high"); HighHallLight.Room = TEXT("cinema_hall"); HighHallLight.At = FVector(-13.0, -3.7, 7.0); HighHallLight.Reach = 8.0;
  FLight BadCeilLight; BadCeilLight.Id = TEXT("l_bad_ceil"); BadCeilLight.Room = TEXT("bad_ceil"); BadCeilLight.At = FVector(49., 2., 5.5); BadCeilLight.Reach = 4.0;

  // Same room (+1.0 m XY margin, within floor/ceiling slab): stays true even far beyond 7.0 m; turns false outside margin when beyond 7.0 m.
  const bool bRoomFar = InteriorLightShouldCastShadow(ShadowPlan, HallLight, 12.5, 8.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, HallLight, 11.0, 8.0, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, HallLight, 10.9, 8.0, 0.0, true);
  // Different room (outside foyer's +1.0 m margin): enables <= 5.5 m, refuses 6.5 m when inactive, keeps 6.5 m (< 7.0 m) when active, off past 7.0 m.
  const bool bCrossRoom = InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 5.4, 1.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 5.5, 1.0, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 6.5, 1.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 6.5, 1.0, 0.0, true)
   && !InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 7.1, 1.0, 0.0, true)
   && !InteriorLightShouldCastShadow(ShadowPlan, HallLight, 34.0, 8.0 + 13.9, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, HallLight, 34.0, 8.0 + 13.9, 0.0, true);
  // Missing room (R == nullptr): enables <= 8.0 m, keeps up to 10.5 m hysteresis, turns off past 10.5 m.
  const bool bMissingRoom = InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 7.9, 0.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 8.0, 0.0, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 9.0, 0.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 9.0, 0.0, 0.0, true)
   && InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 10.5, 0.0, 0.0, true)
   && !InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 10.6, 0.0, 0.0, true);
  // Upstairs 3D room containment (booth floor 3.0..5.7): rejected downstairs at Bz=0.0 even inside XY rect; accepted upstairs at Bz=3.0 (and Ceiling<=Floor fallback).
  const bool bVerticalRoom = !InteriorLightShouldCastShadow(ShadowPlan, BoothLight, -7.960, -2.955, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, BoothLight, -7.960, -2.955, 3.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, BadCeilLight, 41.0, 2.0, 0.0, true)
   && InteriorLightShouldCastShadow(ShadowPlan, BadCeilLight, 41.0, 2.0, 3.0, false);
  // 3D diagonal distance (eye Bz + 1.5 m): stair_s_up (d2d=4.65 m, d3d=6.13 m) rejected when inactive, HighHallLight (d2d=5.10 m, d3d=7.50 m > 7.0 m) rejected even when active.
  const bool bDiagonal3D = !InteriorLightShouldCastShadow(ShadowPlan, StairUpLight, -7.960, -2.955, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, HighHallLight, -7.960, -2.955, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, HighHallLight, -7.960, -2.955, 0.0, true);

  Check(bRoomFar && bCrossRoom && bMissingRoom && bVerticalRoom && bDiagonal3D,
   TEXT("interior shadow gating: 3D room +1.0 m XY / [-0.5,+0.5] Z slab, 5.5/7.0 m 3D cross-room proximity, 8.0/10.5 m missing-room fallback, upstairs containment, and 3D diagonal rejection"));
 }
 // ShadowRank-aware per-building interior shadow budget and indoor distant-outside* suppression
 {
  const auto MakeLight = [](const TCHAR* Id, const TCHAR* Room, const FVector& At, int32 Rank)
  {
   FLight L; L.Id = Id; L.Room = Room; L.At = At; L.Reach = 8.0; L.bShadow = true; L.ShadowRank = Rank;
   return L;
  };
  const auto MakePlan = [&]()
  {
   FPlan P; P.Foot = { -24., 0., -10., 10. };
   FRoom Foyer; Foyer.Id = TEXT("foyer"); Foyer.R = { -9.875, -0.3, -4.925, 4.925 }; Foyer.Floor = 0.0; Foyer.Ceiling = 2.75;
   FRoom Hall; Hall.Id = TEXT("hall"); Hall.R = { -20.875, -10.125, -7.375, 7.375 }; Hall.Floor = 0.0; Hall.Ceiling = 6.6;
   FRoom Wc; Wc.Id = TEXT("wc"); Wc.R = { -9.875, -6.0, -9.5, -5.1 }; Wc.Floor = 0.0; Wc.Ceiling = 2.75;
   FRoom Stair; Stair.Id = TEXT("stair"); Stair.R = { -9.875, -6.0, 5.1, 9.5 }; Stair.Floor = 0.0; Stair.Ceiling = 2.75;
   P.Rooms = { Foyer, Hall, Wc, Stair };
   return P;
  };
  const FPlan P = MakePlan();
  const bool bInsideOk = IsPlayerInsidePlan(P, -5.0, 0.0, 0.0)
   && IsPlayerInsidePlan(P, -10.0, 0.0, 0.0)
   && !IsPlayerInsidePlan(P, 0.5, 0.0, 0.0)
   && !IsPlayerInsidePlan(P, -5.0, 0.0, 3.5);
  const bool bOutsideOk = OutsideShadowsShouldCast(4.0, 50.0, false, false)
   && OutsideShadowsShouldCast(4.0, 80.0, false, false)
   && !OutsideShadowsShouldCast(4.0, 81.0, false, true)
   && OutsideShadowsShouldCast(4.0, 0.0, false, false)
   && OutsideShadowsShouldCast(4.0, 15.0, true, false)
   && !OutsideShadowsShouldCast(4.0, 17.0, true, false)
   && OutsideShadowsShouldCast(4.0, 17.0, true, true)
   && !OutsideShadowsShouldCast(4.0, 33.0, true, true)
   && !OutsideShadowsShouldCast(4.0, 50.0, true, true)
   && OutsideShadowsShouldCast(0.0, 50.0, true, false);

  // Same-room ShadowRank=0 stays shadowed over closer ShadowRank=1 lights; same-room beats cross-room rank 0.
  FPlan RankPlan = MakePlan();
  RankPlan.Lights = {
   MakeLight(TEXT("foyer_1"), TEXT("foyer"), FVector(-1.9, 0.0, 2.5), 0),
   MakeLight(TEXT("foyer_2"), TEXT("foyer"), FVector(-5.0, 0.0, 2.5), 1),
   MakeLight(TEXT("foyer_3"), TEXT("foyer"), FVector(-7.0, 0.0, 2.5), 1),
   MakeLight(TEXT("foyer_4"), TEXT("foyer"), FVector(-8.0, -1.0, 2.5), 1),
   MakeLight(TEXT("wc_1"), TEXT("wc"), FVector(-8.0, -5.3, 2.5), 0),
  };
  TArray<FLightRt> Rt1;
  for (int32 I = 0; I < RankPlan.Lights.Num(); ++I) Rt1.Add({ I, nullptr, 0, 0, 0, true, false, false });
  SelectInteriorShadowLights(RankPlan, -7.5, -2.5, 0.0, 3, Rt1);
  const bool bSameRoomRank = Rt1[0].bShadowActive && !Rt1[1].bShadowActive && Rt1[2].bShadowActive && Rt1[3].bShadowActive && !Rt1[4].bShadowActive;

  // Cross-room ShadowRank=0 beats closer cross-room ShadowRank=1 when capped at 4.
  FPlan CrossPlan = MakePlan();
  CrossPlan.Lights = {
   MakeLight(TEXT("foyer_1"), TEXT("foyer"), FVector(-5.0, 0.0, 2.5), 0),
   MakeLight(TEXT("foyer_2"), TEXT("foyer"), FVector(-6.0, 0.0, 2.5), 1),
   MakeLight(TEXT("hall_1"), TEXT("hall"), FVector(-10.5, 0.0, 2.5), 1),
   MakeLight(TEXT("hall_2"), TEXT("hall"), FVector(-10.8, 0.5, 2.5), 1),
   MakeLight(TEXT("wc_1"), TEXT("wc"), FVector(-8.0, -4.5, 2.5), 0),
   MakeLight(TEXT("stair_1"), TEXT("stair"), FVector(-8.0, 4.5, 2.5), 0),
  };
  TArray<FLightRt> Rt2;
  for (int32 I = 0; I < CrossPlan.Lights.Num(); ++I) Rt2.Add({ I, nullptr, 0, 0, 0, true, false, false });
  SelectInteriorShadowLights(CrossPlan, -8.0, 0.0, 0.0, 4, Rt2);
  const bool bCrossRoomRank = Rt2[0].bShadowActive && Rt2[1].bShadowActive && !Rt2[2].bShadowActive && !Rt2[3].bShadowActive && Rt2[4].bShadowActive && Rt2[5].bShadowActive;

  // End-to-end UpdateShadowGating across two buildings 40 m apart: indoor player suppresses distant other-building outside* while keeping own outside*.
  bool bGatingE2E = true;
  {
   FBuilt BldA, BldB;
   BldA.Plan = MakePlan(); BldA.Plan.Root = FVector(0., 0., 0.);
   BldA.Plan.Lights = {
    MakeLight(TEXT("a_f1"), TEXT("foyer"), FVector(-2.0, 0.0, 2.5), 0),
    MakeLight(TEXT("a_f2"), TEXT("foyer"), FVector(-6.0, 0.0, 2.5), 1),
    MakeLight(TEXT("a_f3"), TEXT("foyer"), FVector(-7.0, 0.0, 2.5), 1),
    MakeLight(TEXT("a_f4"), TEXT("foyer"), FVector(-8.0, 1.0, 2.5), 1),
    MakeLight(TEXT("a_wc"), TEXT("wc"), FVector(-8.0, -5.2, 2.5), 0),
    MakeLight(TEXT("a_ext"), TEXT("outside:street"), FVector(0.5, 0.0, 2.5), 0),
   };
   for (int32 I = 0; I < BldA.Plan.Lights.Num(); ++I) BldA.Lights.Add({ I, nullptr, 0, 0, 0, true, true, false });

   BldB.Plan = MakePlan(); BldB.Plan.Root = FVector(0., 0., -40.);
   BldB.Plan.Lights = {
    MakeLight(TEXT("b_f1"), TEXT("foyer"), FVector(-5.0, 0.0, 2.5), 0),
    MakeLight(TEXT("b_ext"), TEXT("outside:street"), FVector(0.5, 0.0, 2.5), 0),
   };
   for (int32 I = 0; I < BldB.Plan.Lights.Num(); ++I) BldB.Lights.Add({ I, nullptr, 0, 0, 0, true, true, false });

   const FVector InA(-7.5, 0.0, 2.5); // Three-space: X=-7.5, Y=0, Z=2.5 -> BldA local (-7.5, -2.5, 0.0)
   UpdateShadowGating(BldA, InA, &BldA);
   UpdateShadowGating(BldB, InA, &BldA);
   int32 AInt = 0;
   for (int32 I = 0; I < 5; ++I) AInt += BldA.Lights[I].bShadowActive ? 1 : 0;
   bGatingE2E &= BldA.ShadowsNear == 1 && AInt == 4 && BldA.ShadowsOutsideNear == 1 && BldA.Lights[5].bShadowActive
    && BldB.ShadowsNear == 0 && !BldB.Lights[0].bShadowActive && BldB.ShadowsOutsideNear == 0 && !BldB.Lights[1].bShadowActive;

   const FVector Outdoors(5.0, 0.0, -20.0); // Outside both buildings, 20 m from each
   UpdateShadowGating(BldA, Outdoors, nullptr);
   UpdateShadowGating(BldB, Outdoors, nullptr);
   bGatingE2E &= BldA.ShadowsOutsideNear == 1 && BldA.Lights[5].bShadowActive && BldB.ShadowsOutsideNear == 1 && BldB.Lights[1].bShadowActive;
  }

  Check(bInsideOk && bOutsideOk && bSameRoomRank && bCrossRoomRank && bGatingE2E,
   TEXT("shadow rank & indoor distant-outside gating: inside room/doorway detection, 16/18 m other-building outside* suppression while indoors, same-room & ShadowRank priority within per-building cap of 4"));
 }
 return bAll;
}
}
