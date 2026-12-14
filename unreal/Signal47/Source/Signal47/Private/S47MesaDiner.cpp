// Mesa Diner: the kept parts of the original Blender kit (door, sign, parking, truck) and Mesa Diner V2 (S47MesaDinerV2.h) on the
// same root, applied as one complete replacement after Props placement. (REFACTOR-C-20261119: the V1 shell, glass, interior,
// booths, counter, kitchen and fixtures are gone; V2 is the only diner.)
#include "S47Web.h"
#include "S47Inter.h"
#include "S47TownLevel.h"
#include "S47MesaDinerV2.h"
#include "S47Main.h"
#include "S47GroundEdits.h"
#include "Misc/App.h"
#include "Misc/MessageDialog.h"
#if WITH_EDITOR
#include "Editor.h"
#endif
#include "S47Startup.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#if WITH_EDITOR && PLATFORM_LINUX
#include "S47Flow.h"
#include "S47Freeform.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogS47MesaDiner, Log, All);

namespace
{
 const FVector ExportOrigin = S47MesaDinerV2::RootOrigin();
 // the old kit's parts V2 keeps (Tools/mesadinerv2/README «Før V1 slettes»): the D01 leaf, the neon sign, the lot, the truck
 const TCHAR* Parts[] = {TEXT("Door"),TEXT("Truck"),TEXT("Sign"),TEXT("Parking")};
 const TCHAR* Proxies[] = {TEXT("menu"),TEXT("door"),TEXT("window"),TEXT("counter"),TEXT("coffee"),TEXT("booth"),TEXT("jukebox"),TEXT("clipping"),TEXT("payphone"),TEXT("waitress"),TEXT("driver"),TEXT("sign"),TEXT("rig")};
 // Removed dressing and four old sign feet. The new sign has one actual central footing.
 // The replacement bench, walls, furniture, rig and movable player truck retain their boxes.
 const double Obsolete[][4] = {{3.04,3.46,1.22,1.68},{2.16,2.96,7.83,8.77},{3,3.6,-1.75,-1.15},
  {-6.15,-.65,10.7,12.7},{-5.997541916668,-.002458083333,-12.7711575662533,-10.4288424337467},
  {-7.5,-6.9,9.45,10.05},{-6.8,-6.2,9.5,10.1},{-8.9,-8.3,7.9,8.5},
  {12.8,13.2,-12.17,-11.77},{12.8,13.2,-8.23,-7.83},{7.33,7.73,-21.2,-20.8},{11.27,11.67,-21.2,-20.8}};
 bool ObsoleteRect(double A,double B,double C,double D)
 {
  for (const auto& Q:Obsolete) if (FMath::Abs(A-ExportOrigin.X-Q[0])<.001 && FMath::Abs(B-ExportOrigin.X-Q[1])<.001 && FMath::Abs(C-ExportOrigin.Z-Q[2])<.001 && FMath::Abs(D-ExportOrigin.Z-Q[3])<.001) return true;
  return false;
 }
}

void AS47Web::BuildMesaDiner()
{
#if WITH_EDITOR
 const bool bTrial=FParse::Param(FCommandLine::Get(),TEXT("S47MesaSiteTrial"));
#else
 constexpr bool bTrial=false;
#endif
 // World geometry is built before the session mode is chosen. Never place
 // proxies on the export when the level declares a different site.
 const bool bEdited=TownLevel && TownLevel->HasMesaFrameEdit();
 bool bMissingWalks=false;
 const bool bMovedWalks=S47GroundEdits::BakedMesaDiner(10.,bMissingWalks);
 const bool bRequireLevel=bTrial || bEdited || bMovedWalks;
 FVector Origin=ExportOrigin;
 bMesaDinerReady = false; bMesaDinerV2 = false;
 const FS47Obj Root = Obj(TEXT("world.diner.group"));
 TArray<int32> New;
 for (int32 I=0;I<Nodes.Num();++I) if (Nodes[I].Name.StartsWith(TEXT("prop:mesa"))) New.Add(I);
 auto Reject = [&](const TCHAR* Reason) {
  if (bRequireLevel)
  {
   bLoaded=false;
   UE_LOG(LogS47MesaDiner,Error,TEXT("S47 Mesa placement rejected: %s"),Reason);
   if (!FApp::IsUnattended() && !IsRunningCommandlet())
    FMessageDialog::Open(EAppMsgType::Ok,FText::FromString(FString::Printf(
     TEXT("Cannot load Caliche Town. Check the Mesa Diner group and both terrain meshes. Details: %s"),Reason)));
#if WITH_EDITOR
   if (GIsEditor)
   {
    if (GEditor && GetWorld() && GetWorld()->WorldType==EWorldType::PIE)
     GEditor->RequestEndPlayMap();
    return;
   }
#endif
   FPlatformMisc::RequestExitWithStatus(false,1);
   return;
  }
  for (int32 I:New) { SetVisible(I,false); if (UPrimitiveComponent* C=Cast<UPrimitiveComponent>(Nodes[I].Comp.Get())) C->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
  UE_LOG(LogS47MesaDiner,Display,TEXT("S47: Mesa Diner original retained: %s"),Reason);
  if (FParse::Param(FCommandLine::Get(),TEXT("S47MesaDinerAudit"))) UE_LOG(LogS47MesaDiner,Error,TEXT("S47: Mesa Diner audit FAIL: %s"),Reason);
 };
 if (FParse::Param(FCommandLine::Get(),TEXT("S47LegacyMesaDiner"))) { Reject(TEXT("explicit legacy mode")); return; }
 if (!Root || New.Num()!=UE_ARRAY_COUNT(Parts)) { Reject(TEXT("the kept 4-part kit (door, truck, sign, parking) absent")); return; }
 for (const TCHAR* Part:Parts)
 {
  const FS47Obj O=Root.Find(FString(TEXT("prop:mesa"))+Part);
  const FS47WebNode* N=Node(O.I); UStaticMeshComponent* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
  const FString Name=FString(TEXT("SM_Mesa_"))+Part;
  if (!C || !C->GetStaticMesh() || C->GetStaticMesh()->GetName()!=Name || C->GetNumMaterials()==0) { Reject(TEXT("missing/incorrect native part")); return; }
  for (UMaterialInterface* Material:C->GetMaterials()) if (!Material || !Material->GetName().StartsWith(TEXT("M_Mesa_"))) { Reject(TEXT("missing/incorrect native material")); return; }
  const FVector Offset=FString(Part)==TEXT("Door")?FVector(1.9,0,.58):FVector::ZeroVector;
  if (!S47Three::ToThree(C->GetComponentLocation()).Equals(Origin+Offset,.0001) || !C->GetComponentScale().Equals(FVector::OneVector,.00001) || !C->GetComponentQuat().Equals(FQuat::Identity,.00001)) { Reject(TEXT("native pivot, rotation or scale does not match the preserved diner")); return; }
 }
 for (const TCHAR* Id:Proxies) if (!Obj(FString(TEXT("world.diner.proxies."))+Id)) { Reject(TEXT("original story proxy missing")); return; }
 for (const TCHAR* Id:{TEXT("coffeePot"),TEXT("cup"),TEXT("regularCup"),TEXT("clipping"),TEXT("payphoneHandset"),TEXT("waitress"),TEXT("waitressHead"),TEXT("driver"),TEXT("driverHead")})
  if (!Obj(FString(TEXT("world.diner.objs."))+Id)) { Reject(TEXT("original dynamic object missing")); return; }
 if (!Obj(TEXT("world.diner.shell")) || !Obj(TEXT("world.diner.objs.door"))) { Reject(TEXT("original geometry hierarchy missing")); return; }
 // V2's parts are private (/Game/Licensed/Tripo20261115/Diner, never in Git): without all of them, the web export's diner stays
 const TArray<UStaticMesh*> V2=S47MesaDinerV2::LoadAll();
 if (V2.IsEmpty()) { Reject(TEXT("Mesa Diner V2 parts missing or incomplete")); return; }
 FBox Box=Root.Find(TEXT("prop:mesaDoor")).WorldBox();
 if (!Box.IsValid || Box.Min.Z-Origin.Z<.5 || Box.Max.Z-Origin.Z>1.0 || Box.Min.X-Origin.X<1.8 || Box.Max.X-Origin.X>3.2) { Reject(TEXT("door is not baked open clear of the original doorway")); return; }
 FBox SignBox=Root.Find(TEXT("prop:mesaSign")).WorldBox();
 if (!SignBox.IsValid || SignBox.GetSize().Y<3 || SignBox.GetSize().Z<1 ||
  FMath::Abs(SignBox.GetCenter().X-Origin.X-2.65)>.05 || FMath::Abs(SignBox.GetCenter().Z-Origin.Z-6.8)>.1 ||
  FMath::Abs(SignBox.Min.Y-Origin.Y)>.01) { Reject(TEXT("new physical sign is not at the locked facade anchor")); return; }
 TSet<const FJsonValue*> Selected;
 if (bTrial)
 {
#if WITH_EDITOR
  const TCHAR* Args = FCommandLine::Get();
  FString Profile;
  const FString Prefix(TEXT("/tmp/s47-mesa-"));
  if (!FParse::Param(Args,TEXT("game")) || !FParse::Param(Args,TEXT("unattended"))
      || !FParse::Param(Args,TEXT("S47DinerDressMap")) || !FParse::Param(Args,TEXT("S47OwnerAudit"))
      || !FParse::Value(Args,TEXT("UserDir="),Profile) || !Profile.StartsWith(Prefix,ESearchCase::CaseSensitive)
      || Profile.Len()!=Prefix.Len()+8)
  { Reject(TEXT("expected isolated editor game profile and ownership audits")); return; }
  for (int32 I=Prefix.Len(); I<Profile.Len(); ++I)
   if (!FChar::IsAlnum(Profile[I])) { Reject(TEXT("invalid profile suffix")); return; }
  if (!FParse::Param(Args,TEXT("S47Freeform")) || !FParse::Param(Args,TEXT("S47MesaDinerAudit")))
  { Reject(TEXT("expected Freeform site audit")); return; }
#endif
 }
 if (bRequireLevel)
 {
  double Ycm=0.;
  if (!TownLevel || TownLevel->InspectMesa(V2,Ycm)!=FS47TownLevel::EMesaFrame::Ready
      || Ycm!=(bEdited ? 10. : 0.) || bEdited!=bMovedWalks)
  { Reject(TEXT("incomplete frame or mismatched terrain")); return; }
  const FVector Delta(0,0,Ycm/100.);
  auto* Base=Nodes[Root.I].Comp.Get();
  if (!Base || !Base->IsRegistered() || Base->GetMobility()!=EComponentMobility::Movable || Nodes[Root.I].Parent!=-1
      || !Base->GetComponentTransform().Equals(FTransform(S47Three::ToUE(ExportOrigin)),.001)
      || !Root.Position().Equals(ExportOrigin,.00001)) { Reject(TEXT("unexpected group frame")); return; }
  const auto Attached=[&](int32 I) {
   const auto* N=Node(I);
   return N && N->Parent==Root.I && N->Comp.IsValid() && N->Comp->IsRegistered()
     && N->Comp->GetAttachParent()==Base && N->Comp->GetMobility()==EComponentMobility::Movable;
  };
  for (int32 I:New) if (!Attached(I)) { Reject(TEXT("kept part outside group")); return; }
  TArray<FS47WebItem*> Uses;
  for (const TCHAR* Id:Proxies)
  {
   const int32 I=Handle(FString(TEXT("world.diner.proxies."))+Id);
   const int32* Index=NodeItem.Find(I);
   if (!Attached(I) || !Index || !ItemList.IsValidIndex(*Index)) { Reject(TEXT("unbound proxy")); return; }
   auto& Use=ItemList[*Index];
   if (Use.Node!=I || Use.Id!=FString(TEXT("diner:"))+Id || !Use.bBox || Uses.Contains(&Use))
   { Reject(TEXT("unexpected proxy")); return; }
   Uses.Add(&Use);
  }
  auto* In=HandlePoses.Find(TEXT("world.diner.anchors.inside"));
  auto* Out=HandlePoses.Find(TEXT("world.diner.anchors.outside"));
  if (!In || !Out || !In->bValid || !Out->bValid || FMath::Abs(In->Z-Origin.Z)>.00001 || FMath::Abs(Out->Z-Origin.Z)>.00001)
  { Reject(TEXT("unexpected D01 anchors")); return; }
  // Keep lot, rig and parked-player slots in the export. The garden bench is attached to the building.
  TArray<FS47Rect*> Shift;
  const auto* Plan=Walks.Find(TEXT("diner"));
  if (!Plan || !Plan->Value.IsValidIndex(27)) { Reject(TEXT("missing plan")); return; }
  const auto Same=[](const FS47Rect& R,double X0,double X1,double Z0,double Z1) {
   return FMath::Abs(R.MinX-X0)<.00001 && FMath::Abs(R.MaxX-X1)<.00001 && FMath::Abs(R.MinZ-Z0)<.00001 && FMath::Abs(R.MaxZ-Z1)<.00001;
  };
  for (const TCHAR* AreaName:{TEXT("road"),TEXT("diner")})
  {
   auto* Set=Walks.Find(AreaName);
   if (!Set || !Set->Value.IsValidIndex(27) || !Same(Set->Value[27],7981.99,7982.77,2003.8,2006.1) || !Set->Value[27].bEnabled)
   { Reject(TEXT("missing bench")); return; }
   Shift.Add(&Set->Value[27]);
   for (const TCHAR* Id:{TEXT("walk"),TEXT("door"),TEXT("inside"),TEXT("phone")})
   {
    FS47Rect* Zone=nullptr;
    for (auto& R:Set->Key) if (R.Id==Id)
    {
     if (Zone || !R.bEnabled) { Reject(TEXT("duplicate or closed zone")); return; }
     Zone=&R;
    }
    if (!Zone || (Zone->Id==TEXT("door") && !Same(*Zone,7980.65,7983.25,1999.35,2000.55)))
    { Reject(TEXT("missing or misplaced zone")); return; }
    Shift.Add(Zone);
   }
  }
  for (int32 I=0;I<21;++I)
  {
   const FS47Rect& R=Plan->Value[I];
   const FS47Rect& Road=Walks.FindChecked(TEXT("road")).Value[I];
   if (!R.Id.IsEmpty() || !Road.Id.IsEmpty() || !Same(Road,R.MinX,R.MaxX,R.MinZ,R.MaxZ)
       || R.MinX<Origin.X-8.05 || R.MaxX>Origin.X+2.05 || R.MinZ<Origin.Z-9.05 || R.MaxZ>Origin.Z+9.05)
   { Reject(TEXT("unexpected export footprint")); return; }
  }
  // Record the matching drive rows before the original obsolete-row filter runs.
  const TSharedPtr<FJsonObject>* DriveLegs=nullptr;
  if (!DriveData() || !DriveData()->TryGetObjectField(TEXT("legs"),DriveLegs)) { Reject(TEXT("missing drive data")); return; }
  for (const TCHAR* Leg:{TEXT("road"),TEXT("roswell")})
  {
   const TSharedPtr<FJsonObject>* L=nullptr; const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
   if (!(*DriveLegs)->TryGetObjectField(Leg,L) || !(*L)->TryGetArrayField(TEXT("obstacles"),Rows)) { Reject(TEXT("missing drive leg")); return; }
   for (int32 I=0;I<=27;++I) if (I<21 || I==27)
   {
    int32 Matches=0;
    for (const auto& V:*Rows)
    {
     const auto& Q=V->AsArray();
     if (Q.Num()==4 && Same(Plan->Value[I],Q[0]->AsNumber(),Q[1]->AsNumber(),Q[2]->AsNumber(),Q[3]->AsNumber()))
     { Selected.Add(V.Get()); ++Matches; }
    }
    if (Matches!=1) { Reject(TEXT("drive footprint mismatch")); return; }
   }
  }
  if (Selected.Num()!=44 || !S47MesaDinerV2::ApproveSite(this,Ycm)) { Reject(TEXT("site not approved")); return; }
  Origin+=Delta;
  if (Ycm!=0.)
  {
   SetPosition(Root.I,Origin);
   for (int32 I:{Root.Find(TEXT("prop:mesaTruck")).I,Root.Find(TEXT("prop:mesaParking")).I,Handle(TEXT("world.diner.proxies.rig"))})
    SetPosition(I,Nodes[I].P-Delta);
   for (auto* Use:Uses) if (Use->Id!=TEXT("diner:rig")) { Use->Min+=Delta; Use->Max+=Delta; }
   for (auto* R:Shift) { R->MinZ+=Delta.Z; R->MaxZ+=Delta.Z; }
   In->Z+=Delta.Z; Out->Z+=Delta.Z;
   Box=Root.Find(TEXT("prop:mesaDoor")).WorldBox();
   SignBox=Root.Find(TEXT("prop:mesaSign")).WorldBox();
  }
  if (bTrial) { UE_LOG(LogS47MesaDiner,Display,TEXT("S47 MesaSiteTrial Ycm=%.6f uses=%d walk=%d drive=%d"),Ycm,Uses.Num(),Shift.Num(),Selected.Num()); }
  else { UE_LOG(LogS47MesaDiner,Display,TEXT("S47 Mesa level placement Ycm=%.6f uses=%d walk=%d drive=%d"),Ycm,Uses.Num(),Shift.Num(),Selected.Num()); }
 }
 FS47Rect SignFoot; SignFoot.Id=TEXT("mesaDiner:signFoot"); SignFoot.MinX=Origin.X+2.275; SignFoot.MaxX=Origin.X+3.025; SignFoot.MinZ=Origin.Z+6.39; SignFoot.MaxZ=Origin.Z+7.21;
 // All placement checks precede the first change to the original visible kit.
 auto Hide=[this](FS47Obj O) { O.SetVisible(false); O.Traverse([this](FS47Obj Child) { if (const FS47WebNode* N=Node(Child.I)) if (UPrimitiveComponent* C=Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetCollisionEnabled(ECollisionEnabled::NoCollision); }); };
 Hide(Obj(TEXT("world.diner.shell"))); Hide(Obj(TEXT("world.diner.objs.door")));
 for (const TCHAR* Name:{TEXT("clutter:diner:near"),TEXT("wear:near")}) if (const FS47Obj O=Root.Find(Name)) Hide(O);
 for (const TCHAR* Name:{TEXT("world.diner.models.models[0]"),TEXT("world.diner.models.models[1]")}) if (const FS47Obj O=Obj(Name)) Hide(O);
 int32 Removed=0;
 for (const TCHAR* Walk:{TEXT("road"),TEXT("diner")}) for (FS47Rect& R:CollidersMutable(Walk))
  if (ObsoleteRect(R.MinX,R.MaxX,R.MinZ,R.MaxZ)) { R.bEnabled=false; ++Removed; }
 const TSharedPtr<FJsonObject>* Legs=nullptr;
 if (DriveData().IsValid() && DriveData()->TryGetObjectField(TEXT("legs"),Legs)) for (const TCHAR* Leg:{TEXT("road"),TEXT("roswell")})
 {
  const TSharedPtr<FJsonObject>* L=nullptr; const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
  if (!(*Legs)->TryGetObjectField(Leg,L) || !(*L)->TryGetArrayField(TEXT("obstacles"),Rows)) continue;
  TArray<TSharedPtr<FJsonValue>> Keep;
  for (const auto& V:*Rows)
  {
   const auto& Q=V->AsArray();
   if (Q.Num()==4 && ObsoleteRect(Q[0]->AsNumber(),Q[1]->AsNumber(),Q[2]->AsNumber(),Q[3]->AsNumber())) continue;
   if (bRequireLevel && Origin.Z!=ExportOrigin.Z && Selected.Contains(V.Get()))
   {
    auto Row=Q;
    for (int32 J:{2,3}) Row[J]=MakeShared<FJsonValueNumber>(Q[J]->AsNumber()+(Origin.Z-ExportOrigin.Z));
    Keep.Add(MakeShared<FJsonValueArray>(MoveTemp(Row)));
   }
   else Keep.Add(V);
  }
  TArray<TSharedPtr<FJsonValue>> Foot={MakeShared<FJsonValueNumber>(SignFoot.MinX),MakeShared<FJsonValueNumber>(SignFoot.MaxX),MakeShared<FJsonValueNumber>(SignFoot.MinZ),MakeShared<FJsonValueNumber>(SignFoot.MaxZ)};
  Keep.Add(MakeShared<FJsonValueArray>(Foot));
  (*L)->SetArrayField(TEXT("obstacles"),Keep);
 }
 // The kept pieces answer
 // only the existing floor/visibility channel; every original interaction keeps its own proxy.
 for (int32 I:New) if (UPrimitiveComponent* C=Cast<UPrimitiveComponent>(Nodes[I].Comp.Get()))
 {
  C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Ignore);
 }
 // The baked-open leaf is off the doorway centreline. Its actual footprint remains physical.
 FS47Rect Leaf; Leaf.Id=TEXT("mesaDiner:openDoor"); Leaf.MinX=Box.Min.X; Leaf.MaxX=Box.Max.X; Leaf.MinZ=Box.Min.Z; Leaf.MaxZ=Box.Max.Z;
 for (const TCHAR* Walk:{TEXT("road"),TEXT("diner")}) { CollidersMutable(Walk).Add(Leaf); CollidersMutable(Walk).Add(SignFoot); }
 // Preserve the existing sign ID/action, but put its query surface over the actual new sign.
 // The old short 1.3m hit area would leave the new taller neon impossible to examine by aiming.
 FS47Obj SignProxy=Obj(TEXT("world.diner.proxies.sign"));
 SignProxy.SetPosition(FVector(SignBox.Max.X-Origin.X+.025,SignBox.GetCenter().Y-Origin.Y,SignBox.GetCenter().Z-Origin.Z));
 SignProxy.SetScale(FVector(.08/.17,SignBox.GetSize().Y/1.3,SignBox.GetSize().Z/5.9));
 // MESA-DINER-V2 (S47MesaDinerV2.h): Tom's Tripo shell on the measured plan, on the diner's root (Origin, yaw 0)
 const bool bV2=S47MesaDinerV2::Apply(this,Origin,V2,bRequireLevel);
 bMesaDinerV2=bV2;
 if (bRequireLevel && !bV2) { Reject(TEXT("V2 claim failed")); return; }
 if (!bV2) UE_LOG(LogS47MesaDiner,Error,TEXT("S47: Mesa Diner V2 could not be put in (no diner root or a moved anchor missing)"));
 bMesaDinerReady=true;
 // (METAHUMAN-OUT-20261124: no MetaHuman waitress; the Tripo figure in blue is the Mesa's waitress, FS47TripoNpcs)
 UE_LOG(LogS47MesaDiner,Display,TEXT("S47: Mesa Diner ready: 4 kept native parts and V2, 13 original proxies and 9 dynamic objects retained; %d obsolete walk boxes disabled; open door footprint %.3f %.3f %.3f %.3f"),Removed,Leaf.MinX,Leaf.MaxX,Leaf.MinZ,Leaf.MaxZ);
#if WITH_EDITOR && PLATFORM_LINUX
 const bool Stock=FParse::Param(FCommandLine::Get(),TEXT("S47MesaDiskStock"));
 const bool Moved=FParse::Param(FCommandLine::Get(),TEXT("S47MesaDiskMoved"));
 if (Stock || Moved)
 {
  // Standalone partial test. Mount the original run's two unchanged files read-only in the shifted run.
  FString Profile;
  const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("MesaDisk"));
  IFileManager& Files=IFileManager::Get();
  if (!bTrial || Stock==Moved || !bV2 || FMath::Abs(Origin.Z-(Moved?2000.05:1999.95))>.00001
      || !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Profile)
      || !Dir.Equals(Profile/TEXT("Saved/MesaDisk"),ESearchCase::CaseSensitive)
      || Files.IsSymlink(*Profile) || Files.IsSymlink(*(Profile/TEXT("Saved"))) || Files.IsSymlink(*Dir)
      || (Moved ? !Files.DirectoryExists(*Dir) : (Files.DirectoryExists(*Dir)||!Files.MakeDirectory(*Dir,true))))
  {
   UE_LOG(LogS47MesaDiner,Error,TEXT("MesaDisk FAIL: expected isolated stock writer or moved reader"));
   FPlatformMisc::RequestExitWithStatus(false,1); return;
  }
  struct FDisk { int32 Stage=0,Index=0; uint64 Frame=0; double Time=0,Floor=0,Z=0; };
  const auto D=MakeShared<FDisk>();
  FTimerHandle TickDisk;
  GetWorldTimerManager().SetTimer(TickDisk,[D,Self=TWeakObjectPtr<AS47Web>(this),Origin,Dir,Moved] {
   if (D->Stage<0) return;
   AS47Web* W=Self.Get(); US47Main* M=W?US47Main::Get(W):nullptr;
   auto End=[&](bool Ok,const TCHAR* Why) {
    if (M && M->Player) M->Player->TestMove.Reset();
    UE_LOG(LogS47MesaDiner,Display,TEXT("MesaDisk %s moved=%d case=%d stage=%d %s"),Ok?TEXT("PARTIAL"):TEXT("FAIL"),Moved,D->Index,D->Stage,Why);
    D->Stage=-1; FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
   };
   D->Time+=.1;
   if (D->Time>90) { End(false,TEXT("timeout")); return; }
   if (D->Time<2 || D->Frame==GFrameCounter || S47Startup::Blocking()) return;
   D->Frame=GFrameCounter;
   if (!M || !M->Flow || !M->World || !M->Player || M->Web.Get()!=W || M->Flow->bStarting
       || !M->IsFreeform() || !M->Freeform || !M->Freeform->Active() || M->Mode!=US47Main::EMode::Play)
   { End(false,TEXT("inactive Freeform")); return; }
   if (!D->Stage) { M->World->Enter(TEXT("diner")); D->Stage=1; return; }
   auto& A=*M->Player;
   constexpr double X=7981.72;
   auto File=[&](int32 I){return Dir/(I?TEXT("edge.json"):TEXT("centre.json"));};
   auto Free=[&](double Z) {
    for (const auto& C:W->Colliders())
     if (C.bEnabled && A.FloorY>=C.MinY && A.FloorY<=C.MaxY && X+.27>C.MinX+.000001 && X-.27<C.MaxX-.000001
         && Z+.27>C.MinZ+.000001 && Z-.27<C.MaxZ-.000001) return false;
    return true;
   };
   if (M->World->Area!=TEXT("diner") || W->Area()!=TEXT("diner") || FMath::Abs(A.Radius-.27)>.000001)
   { End(false,TEXT("wrong area or radius")); return; }
   if (D->Stage==1)
   {
    if (!S47MesaDinerV2::CheckActiveSite(W,Origin)) { End(false,TEXT("site")); return; }
    if (!Moved) for (int32 I=0;I<2;++I)
    {
     const double Z=I?1999.65:1999.95;
     A.Place(X,Z,UE_DOUBLE_HALF_PI); A.Pitch=-.11;
     if (!A.Walkable(X,Z) || !Free(Z) || !A.Pos.Equals(FVector(X,0,Z),.00001)
         || !FFileHelper::SaveStringToFile(S47J::Write(M->Flow->GameState()),*File(I),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting))
     { End(false,TEXT("original doorway or disk write")); return; }
    }
    D->Stage=2; return;
   }
   const double Old=D->Index?1999.65:1999.95;
   if (D->Stage==2)
   {
    FString Data;
    if (IFileManager::Get().IsSymlink(*File(D->Index)) || !FFileHelper::LoadFileToString(Data,*File(D->Index)))
    { End(false,TEXT("disk read")); return; }
    US47Flow::FStart S; S.bDev=true; S.State=S47J::Read(Data);
    const auto SavedPose=S47J::Obj(S.State,TEXT("pose"));
    D->Floor=S47J::Num(SavedPose,TEXT("y"),-999.);
    if (S47J::Str(S.State,TEXT("sessionMode"))!=TEXT("freeform") || S47J::Str(S.State,TEXT("area"))!=TEXT("diner")
        || !FMath::IsNearlyEqual(S47J::Num(SavedPose,TEXT("x")),X,.00001) || !FMath::IsNearlyEqual(S47J::Num(SavedPose,TEXT("z")),Old,.00001)
        || !FMath::IsNearlyEqual(S47J::Num(SavedPose,TEXT("yaw")),UE_DOUBLE_HALF_PI,.00001)
        || !FMath::IsNearlyEqual(S47J::Num(SavedPose,TEXT("pitch")),-.11,.00001) || !FMath::IsNearlyEqual(D->Floor,Origin.Y,.10)
        || FMath::Abs(A.Pos.Z-Old)<.01)
    { End(false,TEXT("wrong original state or already at target")); return; }
    UE_LOG(LogS47MesaDiner,Display,TEXT("MesaDisk before moved=%d case=%d oldWalk=%d oldFree=%d"),Moved,D->Index,A.Walkable(X,Old),Free(Old));
    M->Flow->StartGame(S);
    D->Stage=3;
   }
   if (D->Stage==3 || D->Stage==4)
   {
    const bool Edge=Moved && D->Index==1;
    const bool Ok=M->Player.Get()==&A && M->Web.Get()==W && M->IsFreeform() && M->Freeform && M->Freeform->Active()
     && W->Area()==TEXT("diner") && M->World->Area==TEXT("diner") && Free(Old)!=Edge
     && FMath::IsNearlyEqual(A.Pos.X,X,.00001) && FMath::IsNearlyEqual(A.Pos.Z,Edge?1999.722:Old,.0001)
     && FMath::IsNearlyEqual(A.FloorY,D->Floor,.01) && FMath::IsNearlyEqual(A.Yaw,UE_DOUBLE_HALF_PI,.0001)
     && FMath::IsNearlyEqual(A.Pitch,-.11,.0001) && A.Walkable(A.Pos.X,A.Pos.Z) && Free(A.Pos.Z);
    UE_LOG(LogS47MesaDiner,Display,TEXT("MesaDisk moved=%d case=%d stage=%d old=%.3f actual=%.6f,%.6f floor=%.6f oldWalk=%d oldFree=%d ok=%d"),
      Moved,D->Index,D->Stage,Old,A.Pos.X,A.Pos.Z,A.FloorY,A.Walkable(X,Old),Free(Old),Ok);
    if (!Ok) { End(false,TEXT("restore")); return; }
    if (D->Stage==3) { D->Stage=4; return; }
    D->Z=A.Pos.Z; A.bTestRun=false; A.TestMove=FVector2D(0,-1); D->Stage=5; return;
   }
   if (!FMath::IsNearlyEqual(A.Pos.Z,D->Z,.002) || !FMath::IsNearlyEqual(A.FloorY,D->Floor,.1)
       || !A.Walkable(A.Pos.X,A.Pos.Z) || A.Pos.X<X-1.4) { End(false,TEXT("displaced")); return; }
   if (A.Pos.X>X-.7) return;
   A.TestMove.Reset();
   UE_LOG(LogS47MesaDiner,Display,TEXT("MesaDisk case=%d walked=%.6f"),D->Index,X-A.Pos.X);
   if (++D->Index==2) { End(true,TEXT("two D01 disk restores and inward walks")); return; }
   D->Stage=2;
  },.1f,true);
  return;
 }
#endif
 if (!FParse::Param(FCommandLine::Get(),TEXT("S47MesaDinerAudit"))) return;
 const auto AuditAt=[Origin](AS47Web* Web) {
  TArray<FString> Lines; const bool bData=S47MesaDinerV2::AuditData(Web,Origin,Lines);
  for (const FString& L:Lines) { if (L.StartsWith(TEXT("FAIL"))) { UE_LOG(LogS47MesaDiner,Error,TEXT("S47: %s"),*L); } else { UE_LOG(LogS47MesaDiner,Display,TEXT("S47: %s"),*L); } }
  UE_LOG(LogS47MesaDiner,Display,TEXT("S47: Mesa Diner V2 audit data %s (%d checks)"),bData?TEXT("PASS"):TEXT("FAIL"),Lines.Num());
  return bData;
 };
 // The walk in: to V2's front aisle before the mid booths (3.7 m, plan y 2.6).
 const double WalkIn=3.7, AisleMin=-.85, AisleMax=-.35;
 // The walker takes at most 0.1 s of a frame (S47Walker MoveDt), the looping timer catches up on every hitch: so the walks are judged by
 // the distance walked or by the walker standing still over frames, not by timer seconds alone (startup hitches of 0.3 s fell 0.3 m short)
 struct FProbe { int32 Stage=0; double T=0,At=0,X0=0,LastX=0,LastZ=0; uint64 Frame=0; int32 Still=0; bool Done=false, Passed=false, bDataOk=false; };
 const TSharedRef<FProbe> P=MakeShared<FProbe>(); FTimerHandle Timer; TWeakObjectPtr<AS47Web> Self=this;
 if (!bTrial && bV2) P->bDataOk=AuditAt(this);
 GetWorldTimerManager().SetTimer(Timer,[Self,P,Leaf,WalkIn,AisleMin,AisleMax,Origin,bTrial,AuditAt] {
  if (P->Done) return;
  AS47Web* W=Self.Get(); US47Main* M=W?US47Main::Get(W):nullptr;
  if (!W || !M || !M->Player || !M->World || !M->Inter || S47Startup::Blocking()) return;
  P->T+=.1;
  // The timer owns this capture. Clearing that timer while executing destroys P's only
  // owning reference underneath the callback. A done guard leaves it inert until world teardown.
  // start a timed walk from where the walker stands now
  auto Walk=[&](int32 Stage) { P->At=P->T; P->Stage=Stage; P->X0=P->LastX=M->Player->Pos.X; P->LastZ=M->Player->Pos.Z; P->Frame=GFrameCounter; P->Still=0; };
  auto Finish=[&](bool Pass,const TCHAR* Why) { P->Done=true; P->Passed=Pass; M->Player->TestMove.Reset(); UE_LOG(LogS47MesaDiner,Display,TEXT("S47: Mesa Diner audit %s: %s"),Pass?TEXT("PASS"):TEXT("FAIL"),Why); };
  if (P->T>20) { Finish(false,TEXT("walking or initialization timeout")); return; }
  if (P->Stage==0) {
   if (P->T<2 || M->Mode!=US47Main::EMode::Play) return;
   if (bTrial && (!M->IsFreeform() || !M->Freeform || M->Web.Get()!=W)) { Finish(false,TEXT("not the active Freeform Web")); return; }
   P->Frame=GFrameCounter;
   M->World->Enter(TEXT("diner")); M->Player->Place(Origin.X+3.1,Origin.Z,UE_DOUBLE_PI/2); M->Player->Pitch=-.06; M->Player->bTestRun=false; P->At=P->T; P->Stage=1; return;
  }
  if (P->Stage==1) {
   // Place sets the walker's position immediately. The camera follows in Tick.
   // Several timer callbacks can run in the placement frame after a hitch.
   if (P->T-P->At<.2 || GFrameCounter<=P->Frame) return;
   if (bTrial)
   {
    if (!M->IsFreeform() || !M->Freeform || M->Web.Get()!=W || W->Area()!=TEXT("diner")
        || !S47MesaDinerV2::CheckActiveSite(W,Origin))
    { Finish(false,TEXT("active site failed")); return; }
    P->bDataOk=AuditAt(W);
    if (!P->bDataOk) { Finish(false,TEXT("active walk data failed")); return; }
   }
   const FS47Obj Door=W->Obj(TEXT("world.diner.proxies.door"));
   if (!Door) { Finish(false,TEXT("missing outside door proxy")); return; }
   const FVector Target=S47Three::ToUE(Door.WorldPosition());
   const FVector Eye=M->Player->EyeUE();
   const FString Picked=M->Inter->Pick(Eye,Target-Eye);
   if (Picked!=TEXT("diner:door")) {
    TArray<FHitResult> Hits;
    W->GetWorld()->LineTraceMultiByChannel(Hits,Eye,Eye+(Target-Eye).GetSafeNormal()*600.,ECC_GameTraceChannel1,FCollisionQueryParams(SCENE_QUERY_STAT(S47DinerEntry),true));
    UE_LOG(LogTemp,Display,TEXT("S47 D01 placement=%llu frame=%llu pos=%s floor=%.4f eye=%s target=%s proxy=%s pick='%s' hits=%d"),
     P->Frame,GFrameCounter,*M->Player->Pos.ToString(),M->Player->FloorY,*Eye.ToString(),*Target.ToString(),*W->WorldUE(Door.I).ToString(),*Picked,Hits.Num());
    for (const FHitResult& H:Hits) {
     UE_LOG(LogTemp,Display,TEXT("S47 D01 hit=%s use='%s' at=%s distance=%.3f"),*GetPathNameSafe(H.GetComponent()),*W->UsableAt(H.GetComponent()),*H.ImpactPoint.ToString(),H.Distance);
    }
    Finish(false,TEXT("normal outside eye cannot pick original door proxy")); return;
   }
   M->Player->TestMove=FVector2D(0,-1); Walk(2); return;
  }
  // MESA-DINER-V2: the mid booths stand between the front aisle and the counter (4.1 m, past the use ray's reach): the counter and the
  // coffee are picked from the counter aisle, where a guest stands at them, then the walk goes on out from the front aisle
  if (P->Stage==5) {
   if (P->T-P->At<.2 || GFrameCounter<=P->Frame) return;
   for (const TCHAR* Id:{TEXT("counter"),TEXT("coffee")}) {
    const FVector Target=W->Obj(FString(TEXT("world.diner.proxies."))+Id).WorldPosition(); const FVector Eye=M->Player->EyeUE();
    const FString Got=M->Inter->Pick(Eye,S47Three::ToUE(Target)-Eye);
    if (Got!=FString(TEXT("diner:"))+Id) { UE_LOG(LogS47MesaDiner,Display,TEXT("S47: Mesa Diner audit: from the counter aisle the ray at %s gives '%s'"),Id,*Got); Finish(false,TEXT("normal inside eye in the counter aisle cannot pick retained counter/coffee")); return; }
   }
   const FVector L=S47MesaDinerV2::ThreeLocal(9.0,2.6,0);
   M->Player->Place(Origin.X+L.X,Origin.Z+L.Z,UE_DOUBLE_PI/2); M->Player->TestMove=FVector2D(0,1); Walk(3); return;
  }
  if (P->Stage==2 || P->Stage==3 || P->Stage==4) {
   FHitResult Hit; const FVector V=M->Player->Pos;
   FCollisionQueryParams Query(SCENE_QUERY_STAT(S47MesaDinerFloor),true,M->Player);
   Query.bReturnFaceIndex=true;
   const bool FloorHit=W->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(V.X,M->Player->FloorY+.25,V.Z)),S47Three::ToUE(FVector(V.X,M->Player->FloorY-4,V.Z)),ECC_Visibility,Query);
   const double HitY=FloorHit?S47Three::ToThree(Hit.ImpactPoint).Y:-9999;
   if (!FloorHit || FMath::Abs(HitY-M->Player->FloorY)>.1) {
    UPrimitiveComponent* C=Hit.GetComponent(); int32 Section=INDEX_NONE;
    UMaterialInterface* Material=C?C->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex,Section):nullptr;
    UStaticMeshComponent* Static=Cast<UStaticMeshComponent>(C);
    const int32 NodeIndex=W->NodeOf(C); const FS47WebNode* N=W->Node(NodeIndex);
    FString Tags; if (C) for (FName Tag:C->ComponentTags) Tags+=Tag.ToString()+TEXT("|");
    UE_LOG(LogS47MesaDiner,Error,TEXT("S47: Mesa Diner floor detail stage=%d t=%.3f posXZ=%.6f,%.6f localXZ=%.6f,%.6f floorY=%.6f callbackFloorY=%.6f hit=%d hitY=%.6f delta=%.6f actor=%s component=%s node=%s mesh=%s face=%d section=%d material=%s tags=%s traceComplex=1"),
     P->Stage,P->T,V.X,V.Z,V.X-Origin.X,V.Z-Origin.Z,M->Player->FloorY,M->Player->Floor?M->Player->Floor(V.X,V.Z):-9999,FloorHit,HitY,HitY-M->Player->FloorY,
     *GetNameSafe(Hit.GetActor()),*GetNameSafe(C),N?*N->Name:TEXT("none"),Static?*GetNameSafe(Static->GetStaticMesh()):TEXT("none"),Hit.FaceIndex,Section,*GetNameSafe(Material),*Tags);
    Finish(false,TEXT("normal walking lost its actual visible floor")); return;
   }
   if (GFrameCounter!=P->Frame) { P->Still=FMath::Abs(V.X-P->LastX)+FMath::Abs(V.Z-P->LastZ)>1e-4?0:P->Still+1; P->Frame=GFrameCounter; P->LastX=V.X; P->LastZ=V.Z; }
   const bool bStill=P->Still>=4;
   if (P->Stage==4) {
    if (P->T-P->At<.8 || (!bStill && V.Z<=Leaf.MinZ-M->Player->Radius+.04)) return;
    if (FMath::Abs(V.Z-(Leaf.MinZ-M->Player->Radius))>.04) { Finish(false,TEXT("normal walking passed through the physical open door leaf")); return; }
    M->Player->Place(Origin.X+3.1,Origin.Z,UE_DOUBLE_PI/2);
    Finish(true,TEXT("4 kept native meshes and V2, preserved proxies/dynamics, actual door+counter+coffee picks, visible floor, normal walk in/out and actual open-leaf stop")); return;
   }
   if (M->Player->Speed<=0) { Finish(false,TEXT("walker has no normal walking speed")); return; }
   if (FMath::Abs(V.X-P->X0)<WalkIn && !(bStill && P->T-P->At>=WalkIn/M->Player->Speed)) return;
   if (FMath::Abs(V.Z-Origin.Z)>.04) { Finish(false,TEXT("door crossing deflected from the clear opening")); return; }
   if (P->Stage==2) {
    if (V.X<Origin.X+AisleMin || V.X>Origin.X+AisleMax) { Finish(false,TEXT("normal walking could not enter the customer aisle")); return; }
    const FVector2D Spot=S47MesaDinerV2::CounterSpot(); const FVector L=S47MesaDinerV2::ThreeLocal(Spot.X,Spot.Y,0);
    M->Player->TestMove.Reset(); M->Player->Place(Origin.X+L.X,Origin.Z+L.Z,UE_DOUBLE_PI/2); P->At=P->T; P->Frame=GFrameCounter; P->Stage=5; return;
   }
   if (V.X<Origin.X+2.8 || V.X>Origin.X+3.5) { Finish(false,TEXT("normal walking could not leave through the same doorway")); return; }
   M->Player->Place(Origin.X+2.7,Origin.Z,0); M->Player->TestMove=FVector2D(0,1); Walk(4); return;
  }
 },.1f,true);
 // MESA-DINER-V2-20261119: then the routes through D02 and the other doors, both ways and with D01 or D02 blocked, by the walker itself
 if (bV2) S47MesaDinerV2::WalkAudit(this,Origin,[P]() -> TOptional<bool> {
  if (!P->Done) return {};
  return P->bDataOk && P->Passed;
 });
 else FPlatformMisc::RequestExitWithStatus(false,1);
}
