// Isolated Freeform route: ordinary autopilot physics through both real handoffs.
#include "S47StationWorldRoute.h"
#include "S47HighwayLandscape.h"
#include "S47StationPhone.h"
#include "S47StationSeam.h"
#include "S47Web.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47Drive.h"
#include "S47Geo.h"
#include "S47Legs.h"
#include "S47Flow.h"
#include "S47UI.h"
#include "S47Startup.h"
#include "S47Json.h"
#include "S47Three.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Level.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "UnrealClient.h"
namespace
{
 struct FState
 {
  TWeakObjectPtr<AS47Web> W;int32 Stage=0,Checks=0,Changes=0,Waypoint=0;bool Done=false,Started=false,HavePosition=false,Partial=false,Hut=false;
  double Began=0,At=0,SampleAt=0,Distance=0,MaxStep=0;FVector Last=FVector::ZeroVector;
  TWeakObjectPtr<UStaticMeshComponent> Apron;
  bool Probe=false, Reverse=false;
  uint64 HutFrame=0;
  FString Root,LastLeg;TArray<FVector2D> Walk;TArray<TSharedPtr<FJsonValue>> Evidence,Trace;
 };
 FState State;
 void Go(int32 Stage){State.Stage=Stage;State.At=FPlatformTime::Seconds();}
 void Finish(US47Main* M,bool Good,const FString& Why)
 {
  if(State.Done)return;State.Done=true;if(M&&M->Player)M->Player->TestMove.Reset();if(M&&M->World)M->World->Autopilot.Reset();
  if(auto* A=State.Apron.Get())
  {
   A->SetReverseCulling(State.Reverse);
   A->SetHiddenInGame(false);
   State.Apron.Reset();
  }
  auto R=S47J::New();S47J::Set(R,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(R,TEXT("reason"),Why);S47J::Set(R,TEXT("checks"),State.Checks);S47J::Set(R,TEXT("areaTransitions"),State.Changes);S47J::Set(R,TEXT("actualDrivenMetres"),State.Distance);S47J::Set(R,TEXT("maximumCanonicalDriveStep"),State.MaxStep);
  S47J::Set(R,TEXT("partial"),State.Partial);
  if(State.Partial)
   S47J::Set(R,TEXT("method"),State.Hut ? TEXT("PARTIAL hut: disk restore of a previous StationWorld hut save, walking out through the real door and gate. No driving or outbound walk.") : TEXT("PARTIAL preflight: no physical route."));
  else S47J::Set(R,TEXT("method"),TEXT("Fresh isolated Freeform developer case0. Ordinary production StartTrip/autopilot/Frame/Drive physics from SARO to Station01 and back, through the actual turn and 330/322m area handoffs. Ordinary Walker input through the walk gate and hut doorway, full JSON/Flow restore, then retraced walk and return drive. No Enter/Place handoff or destination fixture."));
  S47J::Set(R,TEXT("limits"),TEXT("Autopilot/Walker input driver, not human route finding. Continuous route photos require visual review for the reported black surfaces; the test does not declare unknown legacy geometry fixed."));R->SetArrayField(TEXT("evidence"),State.Evidence);R->SetArrayField(TEXT("routeTrace"),State.Trace);
  if(!State.Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(R,true),*(State.Root/TEXT("result.json")));
  if(State.Partial) { UE_LOG(LogTemp,Display,TEXT("S47 StationWorld PARTIAL %s: %s"),Good?TEXT("PASS"):TEXT("FAIL"),*Why); }
  else { UE_LOG(LogTemp,Display,TEXT("S47 StationWorld %s: %s"),Good?TEXT("PASS"):TEXT("FAIL"),*Why); }
  FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
 }
 bool Check(US47Main* M,bool Good,const FString& Text)
 {
  ++State.Checks;auto O=S47J::New();S47J::Set(O,TEXT("check"),Text);S47J::Set(O,TEXT("pass"),Good);S47J::Set(O,TEXT("stage"),State.Stage);State.Evidence.Add(MakeShared<FJsonValueObject>(O));
  if(State.Partial) { UE_LOG(LogTemp,Display,TEXT("S47 StationWorld PARTIAL %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),*Text); }
  else { UE_LOG(LogTemp,Display,TEXT("S47 StationWorld %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),*Text); }
  if(!Good)Finish(M,false,Text);return Good;
 }
 void Photo(const TCHAR* Name){FScreenshotRequest::RequestScreenshot(State.Root/(FString(Name)+TEXT(".png")),true,false);}
 bool Landscape(US47Main* M,AS47Web* W)
 {
  TArray<FString> Lines;const bool Good=W->AuditHighwayLandscape(Lines);auto O=S47J::New();S47J::Set(O,TEXT("area"),W->Area());S47J::Set(O,TEXT("landscapeAudit"),Good);S47J::Set(O,TEXT("lines"),FString::Join(Lines,TEXT("\n")));State.Evidence.Add(MakeShared<FJsonValueObject>(O));return Check(M,Good,TEXT("actual shared landscape has the correct transform and visibility in ")+W->Area());
 }
 bool StationFlora(US47Main* M,AS47Web* W)
 {
  int32 Draws=0,Instances=0;bool Visible=true;
  for(int32 I=0;;++I)
  {
   const auto* G=W->Node(I);if(!G)break;if(G->Name!=TEXT("flora:station01"))continue;
   for(int32 Ch:G->Children)if(const auto* N=W->Node(Ch);N&&N->Name.StartsWith(TEXT("flora-")))
   {
    const auto* C=Cast<UInstancedStaticMeshComponent>(N->Comp.Get());++Draws;
    Visible&=N->bVis&&C&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame;
    for(const USceneComponent* P=C?C->GetAttachParent():nullptr;P;P=P->GetAttachParent())Visible&=P->IsVisible()&&!P->bHiddenInGame;
    Instances+=C?C->GetInstanceCount():0;
    UE_LOG(LogTemp,Display,TEXT("S47 StationWorld flora node%d %s enabled=%d instances=%d bounds=%s"),Ch,*N->Name,N->bVis,C?C->GetInstanceCount():0,C?*C->Bounds.GetBox().ToString():TEXT("missing"));
   }
  }
  return Check(M,Draws==5&&Visible&&Instances>0,TEXT("all five Station01 runtime ground-cover draws are enabled, visible and populated together"));
 }
 bool Walk(US47Main* M)
 {
  if(State.Waypoint>=State.Walk.Num()){M->Player->TestMove.Reset();return true;}
  const FVector2D P(M->Player->Pos.X,M->Player->Pos.Z);const FVector2D D=State.Walk[State.Waypoint]-P;
  if(D.Size()<.18){++State.Waypoint;M->Player->TestMove.Reset();return false;}
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Y);M->Player->Pitch=-.06;M->Player->TestMove=FVector2D(0,-1);return false;
 }
 void Path(TArray<FVector2D> Points){State.Walk=MoveTemp(Points);State.Waypoint=0;}
}
namespace S47StationWorldRoute
{
 void Update(AS47Web* W)
 {
  if(!FParse::Param(FCommandLine::Get(),TEXT("S47StationWorldRoute"))||State.Done)return;
  US47Main* M=W?US47Main::Get(W):nullptr;if(!M||!M->World||!M->Player||!M->Flow||!M->Freeform||!M->Freeform->Active()||M->Mode!=US47Main::EMode::Play||M->Flow->bStarting||S47Startup::Blocking())return;
  auto* World=M->World.Get();const double Now=FPlatformTime::Seconds();
  if(!State.Started)
  {
   FString Only;
   const auto* Cmd=FCommandLine::Get();
   const bool Assets=FParse::Param(Cmd,TEXT("S47StationWorldAssetsOnly"));
   const bool Selected=FParse::Value(Cmd,TEXT("S47StationWorldOnly="),Only,false)
    || FParse::Param(Cmd,TEXT("S47StationWorldOnly")) || FCString::Strifind(Cmd,TEXT("-S47StationWorldOnly="));
   State.Probe=FParse::Param(Cmd,TEXT("S47StationSeamProbe"));
   State.Partial=Assets||Selected||State.Probe;
   State.Hut=Selected&&!Assets&&Only==TEXT("hut");
   if((Selected||State.Probe)&&!State.Hut){Finish(M,false,TEXT("expected only -S47StationWorldOnly=hut without AssetsOnly"));return;}
   FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
   if(!User.StartsWith(TEXT("/tmp/"))||!M->Flow->bDevRun||M->Flow->CaseId!=0||!M->IsFreeform()){Finish(M,false,TEXT("temporary Freeform developer case0 required"));return;}
   if(World->bBusy)return;State.Started=true;State.W=W;State.Began=Now;State.Root=FPaths::ProjectSavedDir()/TEXT("StationWorldRoute");IFileManager::Get().MakeDirectory(*State.Root,true);
   M->UI->Close(true);if(M->Freeform->Director)M->Freeform->Director->Stop();
   if(!Check(M,World->Area==TEXT("saro"),TEXT("ordinary fresh SARO starting area"))||!Check(M,S47StationPhone::Ready(W)&&S47StationPhone::RemovedTriangles(W)>=20,TEXT("actual reused payphone installed and only its legacy triangles retired")))return;
   if(!Landscape(M,W))return;
   if(State.Hut)
   {
    // Supply a copy of the full route's hut-continue.json under a fresh temporary UserDir.
    FString Text;
    if(!FFileHelper::LoadFileToString(Text,*(State.Root/TEXT("hut-fixture.json"))))
    {Finish(M,false,TEXT("missing Saved/StationWorldRoute/hut-fixture.json"));return;}
    auto Save=S47J::Read(Text);
    if(!Save.IsValid()||S47J::Str(Save,TEXT("sessionMode"))!=TEXT("freeform")||
       S47J::Str(Save,TEXT("area"))!=TEXT("station01")||S47J::Str(Save,TEXT("truck"))!=TEXT("station01")||
       !S47J::Obj(Save,TEXT("freeform")).IsValid()||!S47J::Obj(Save,TEXT("pose")).IsValid())
    {Finish(M,false,TEXT("expected a Freeform hut fixture from the full route"));return;}
    US47Flow::FStart Start;Start.bDev=true;Start.State=Save;M->Flow->StartGame(Start);Go(3);return;
   }
   if(Assets){Finish(M,true,TEXT("cooked model and exact phone remainder ready; separate source run covers physical route"));return;}
   Photo(TEXT("saro-out"));World->StartTrip(TEXT("saro"),TEXT("station01"));World->Autopilot=13.;Go(1);return;
  }
  if(Now-State.Began>420){Finish(M,false,TEXT("bounded round-trip route timed out"));return;}
  if(World->bDriving)
  {
   if(auto* D=World->CabDrive())
   {
    const FVector Canon=W->HighwayMapEye(D->Pos);
    if(State.HavePosition){const double Step=FVector2D(Canon.X-State.Last.X,Canon.Z-State.Last.Z).Size();State.Distance+=Step;State.MaxStep=FMath::Max(State.MaxStep,Step);if(Step>12){Finish(M,false,TEXT("real drive coordinate handoff jumped more than12m"));return;}}
    State.Last=Canon;State.HavePosition=true;
    if(World->Leg!=State.LastLeg)
    {
     if(!State.LastLeg.IsEmpty())
     {
      ++State.Changes;if(!Landscape(M,W))return;
      if(World->Leg==TEXT("saro"))Photo(TEXT("saro-return-after"));
      else if(World->Leg==TEXT("station01"))Photo(TEXT("station-out-after"));
      else Photo(State.Stage>=5?TEXT("road-return-after"):TEXT("road-out-after"));
     }
     State.LastLeg=World->Leg;
    }
    if(Now-State.SampleAt>.2)
    {
     auto O=S47J::New();S47J::Set(O,TEXT("seconds"),Now-State.Began);S47J::Set(O,TEXT("leg"),World->Leg);S47J::Set(O,TEXT("canonicalPosition"),TArray<double>{Canon.X,Canon.Y,Canon.Z});S47J::Set(O,TEXT("speed"),D->Speed);State.Trace.Add(MakeShared<FJsonValueObject>(O));State.SampleAt=Now;
    }
   }
  }
  if(State.Stage==1)
  {
   if(World->bBusy||World->bDriving||Now-State.At<3)return;
   if(!Check(M,World->Area==TEXT("station01")&&State.Changes>=2,TEXT("actual outward route turns off highway and crosses both area handoffs")))return;
   // Count the same five meshes across live and streamed owners, including
   // the moving door. Reject duplicate visible copies and missing parts.
   int32 Parts=0;TSet<FName> Names;
   auto CountPart=[&](UStaticMeshComponent* C)
   {
    if(!C||!C->GetStaticMesh()||C->GetStaticMesh()->GetNumLODs()!=3||!C->IsVisible()||C->bHiddenInGame||C->GetOwner()->IsHidden())return;
    if(!C->GetStaticMesh()->GetName().StartsWith(TEXT("SM_FieldStation_Hut_")))return;
    ++Parts;Names.Add(C->GetStaticMesh()->GetFName());
   };
   for(int32 I=0;;++I){const auto* N=W->Node(I);if(!N)break;if(N->Name.StartsWith(TEXT("SM_FieldStation_Hut_")))CountPart(Cast<UStaticMeshComponent>(N->Comp.Get()));}
   TArray<ULevel*> Loaded;W->CollectLoadedOutpostsLevels(Loaded,true);
   for(ULevel* L:Loaded)for(AActor* A:L->Actors)
    if(IsValid(A)&&A->ActorHasTag(TEXT("S47Scope.Station01")))CountPart(A->FindComponentByClass<UStaticMeshComponent>());
   bool Gate=false;for(const auto& Z:W->ZonesMutable(TEXT("station01")))if(Z.Id==TEXT("walkThrough"))Gate=Z.bEnabled;
   if(!Check(M,Parts==5&&Names.Num()==5&&Gate,TEXT("all five actual native hut parts and Freeform walk-through gate are available")))return;
   if(!StationFlora(M,W))return;
   // WORLD-01: 2-4 m east of the gate pad, across the track, the ground is the seam apron, not the trench 0.7 m under it (S47StationSeam)
   {double Seam=0;const bool Covered=S47StationSeam::FloorAt(-25.,8042.,Seam)&&Seam>S47Legs::StationGroundAt(-25.,8042.)+.3;
    if(!Check(M,Covered,TEXT("the ground east of the gate pad is whole, not the open trench round the road's piece: ")+S47StationSeam::Describe()))return;}
   Photo(TEXT("station-yard"));Path({{-22.315,8029.},{-22.315,8023.4},{-22.315,8019.},{-10.05,8006.},{-10.05,8003.8}});Go(2);return;
  }
  if(State.Stage==2)
  {
   if(!Walk(M))return;Photo(TEXT("hut-inside"));
   if(!Check(M,M->Player->Pos.Z<8004.2,TEXT("ordinary Walker input crosses Freeform gate and actual hut doorway")))return;
   auto Save=M->Flow->GameState();const FString File=State.Root/TEXT("hut-continue.json");FString Text;
   if(!Check(M,FFileHelper::SaveStringToFile(S47J::Write(Save),*File)&&FFileHelper::LoadFileToString(Text,*File),TEXT("full ordinary hut save written and freshly read")))return;
   US47Flow::FStart Start;Start.bDev=true;Start.State=S47J::Read(Text);M->Flow->StartGame(Start);State.HavePosition=false;Go(3);return;
  }
  if(State.Stage==3)
  {
   if(World->bBusy||Now-State.At<.6)return;bool Gate=false;for(const auto& Z:W->ZonesMutable(TEXT("station01")))if(Z.Id==TEXT("walkThrough"))Gate=Z.bEnabled;
   if(!Check(M,M->IsFreeform()&&World->Area==TEXT("station01")&&Gate&&M->Player->Pos.Z<8004.2,TEXT("disk/Flow continue retains hut position and reopens only the Freeform walk gate")))return;
   if(!StationFlora(M,W))return;
   if(State.Hut)
   {
    const FVector2D Here(M->Player->Pos.X,M->Player->Pos.Z);
    if(!Check(M,(Here-FVector2D(-10.05,8003.8)).Size()<.25&&World->TruckAt==TEXT("station01")&&!World->bDriving,
      TEXT("restored inside the hut with the service vehicle at Station01"))||!Landscape(M,W))return;
    // A direct load can reach this point on the first rendered frame (materials still compiling).
    // Keep that evidence alongside a second shot at the same position after the renderer has ticked.
    Photo(TEXT("hut-first-frame"));
    if(M->Freeform->Director)M->Freeform->Director->Stop();
    State.HutFrame=GFrameCounter;Go(30);return;
   }
  }
  if(State.Stage==30)
  {
   if(World->bBusy||GFrameCounter-State.HutFrame<90||Now-State.At<3.)return;
   if(!M->IsFreeform()||World->Area!=TEXT("station01")||World->bDriving||
      (FVector2D(M->Player->Pos.X,M->Player->Pos.Z)-FVector2D(-10.05,8003.8)).Size()>=.25)
   {Finish(M,false,TEXT("hut changed during render warmup"));return;}
   Photo(TEXT("hut-inside"));
  }
  if(State.Stage==3||State.Stage==30)
  {
   if(M->Freeform->Director)M->Freeform->Director->Stop();Path({{-10.05,8006.},{-22.315,8019.},{-22.315,8023.4},{-22.315,8029.},{-19.25,8031.4}});Go(4);return;
  }
  if(State.Stage==4)
  {
   if(!Walk(M))return;
   Photo(TEXT("station-return-before"));
   if(State.Probe)
   {
    UStaticMeshComponent* Apron=nullptr;
    int32 Matches=0;
    if(ULevel* Level=W->BakedOutpostsMainLevel())
     for(AActor* A:Level->Actors)
     {
      if(!IsValid(A)||!A->ActorHasTag(TEXT("S47Scope.Station01")))continue;
      auto* C=A->FindComponentByClass<UStaticMeshComponent>();
      if(!C||!C->GetStaticMesh())continue;
      const FName Mesh=C->GetStaticMesh()->GetFName();
      const bool Seam=A->ActorHasTag(TEXT("S47Site.StationSeam"))||Mesh==TEXT("SM_Baked_Caliche_Outposts_e088f29f");
      if(Seam){++Matches;Apron=C;}
      if(Seam||Mesh==TEXT("g773")||Mesh==TEXT("g783"))
      {
       auto* Mat=C->GetMaterial(0);
       UE_LOG(LogTemp,Display,TEXT("S47 seam probe mesh=%s mat=%s visible=%d reverse=%d twoSided=%d"),
        *Mesh.ToString(),*GetPathNameSafe(Mat),int32(!A->IsHidden()&&C->IsVisible()&&!C->bHiddenInGame),
        int32(C->IsReverseCulling()),int32(Mat&&Mat->IsTwoSided()));
      }
     }
    if(!Check(M,Matches==1&&Apron&&Apron->IsRegistered()&&Apron->IsVisible()&&!Apron->bHiddenInGame&&
       !Apron->GetOwner()->IsHidden()&&Apron->GetCollisionEnabled()==ECollisionEnabled::NoCollision,
       TEXT("one visible noncolliding seam apron available for visual comparison")))return;
    State.Apron=Apron;State.Reverse=Apron->IsReverseCulling();Go(8);return;
   }
   if(State.Hut){Go(7);return;}
   World->StartTrip(TEXT("station01"),TEXT("saro"));World->Autopilot=13.;State.HavePosition=false;Go(5);return;
  }
  if(State.Stage==5)
  {
   if(World->bBusy||World->bDriving||Now-State.At<3)return;
   if(!Check(M,World->Area==TEXT("saro")&&State.Changes>=4&&State.Distance>1800,TEXT("ordinary physical return drive crosses Station01/road/SARO with continuous canonical coordinates")))return;
   if(!Landscape(M,W))return;Photo(TEXT("saro-return"));Go(6);return;
  }
  // Only in the isolated hut fixture. Keep the same camera, ordinary material and gameplay floor.
  if(State.Stage>=8&&Now-State.At>.8)
  {
   auto* A=State.Apron.Get();
   if(!A||World->Area!=TEXT("station01")){Finish(M,false,TEXT("lost probe subject"));return;}
   switch(State.Stage)
   {
    case 8: Photo(TEXT("seam-baseline"));Go(9);break;
    case 9: A->SetReverseCulling(!State.Reverse);Go(10);break;
    case 10:
     if(!Check(M,!A->bHiddenInGame&&A->IsReverseCulling()!=State.Reverse,TEXT("reversal applied before capture")))return;
     Photo(TEXT("seam-reversed"));Go(11);break;
    case 11: A->SetReverseCulling(State.Reverse);A->SetHiddenInGame(true);Go(12);break;
    case 12:
     if(!Check(M,A->bHiddenInGame&&A->IsReverseCulling()==State.Reverse,TEXT("only apron hidden before capture")))return;
     Photo(TEXT("seam-hidden"));Go(13);break;
    case 13: A->SetHiddenInGame(false);Go(14);break;
    case 14:
     if(!Check(M,!A->bHiddenInGame&&A->IsReverseCulling()==State.Reverse,TEXT("restored seam flags after probe")))return;
     Photo(TEXT("seam-restored"));Go(7);break;
   }
   return;
  }
  if(State.Stage==7&&Now-State.At>.5)
  {
   const FVector2D Here(M->Player->Pos.X,M->Player->Pos.Z);
   if(!Check(M,World->Area==TEXT("station01")&&!World->bDriving&&(Here-FVector2D(-19.25,8031.4)).Size()<.25,
     TEXT("Walker exits hut and gate to the service vehicle")))return;
   Finish(M,true,TEXT("hut restore and exit walk only. PNGs await review"));return;
  }
  if(State.Stage==6&&Now-State.At>.5)Finish(M,true,TEXT("actual Station01 return journey, gate/hut walking and disk continue complete; route PNGs await visual review"));
 }
}
