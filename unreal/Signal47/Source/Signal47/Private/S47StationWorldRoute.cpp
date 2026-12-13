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
#include "S47Truck.h"
#include "S47JeepHubs.h"
#include "S47Geo.h"
#include "S47Legs.h"
#include "S47Flow.h"
#include "S47UI.h"
#include "S47HUD.h"
#include "SS47Widgets.h"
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
#if WITH_EDITOR
// Two unbound trucks, no callbacks, steering or world writes. Replay only Pose
// on a straight stretch. Compare the control to the live autopilot every frame.
struct FS47StationBodyPair
{
 FS47Truck A,B;
 FS47DriveController Control{&A,nullptr}, Handling{&B,nullptr};
 double LastTime=0,StartZ=0,MaxError=0;
 int32 Steps=0;
 explicit FS47StationBodyPair(const FS47DriveController& Live)
 {
  A.bJeep2=B.bJeep2=true;
  Control.Body=Handling.Body=Live.Body;
  LastTime=Live.T;StartZ=Live.Pos.Z;
  Handling.bHandling=true;
 }
 bool Step(const FS47DriveController& Live)
 {
  const double Dt=Live.T-LastTime;
  if(Dt==0)return true;
  if(!FMath::IsFinite(Dt)||Dt<0||Dt>.25||Live.bHandling||!Live.Area||!Live.Area->HasHeight()
     ||!Live.Truck||!Live.Truck->Jeep2Cab()||Live.Truck->IsPersonalVehicle()||Live.Speed<12||Live.Speed>14
     ||FMath::Abs(Live.YawRate)>.01||FMath::Abs(Live.LatG)>.001||Live.BankSpin!=0)return false;
  LastTime=Live.T;++Steps;
  for(auto* D:{&Control,&Handling})
  {
   D->Area=Live.Area;D->Pos=Live.Pos;D->Heading=Live.Heading;D->Speed=Live.Speed;
   D->T=Live.T;D->Surface=Live.Surface;D->Accel=Live.Accel;D->YawRate=Live.YawRate;
   // Reset the knock phase at segment entry. Feed only this straight-line distance.
   if(D->bHandling)D->Odo=FMath::Abs(Live.Pos.Z-StartZ);
   D->Pose(Dt,0.);
   D->Area=nullptr;
  }
  if(!A.Position.Equals(Live.Truck->Position,.00001)||!A.Rotation.Equals(Live.Truck->Rotation,.00001)
     ||B.Position.ContainsNaN()||B.Rotation.ContainsNaN())return false;
  for(int32 I=0;I<4;++I)
  {
   const double E=FMath::Abs(A.Drops[I]-Live.Truck->Drops[I]);
   if(!FMath::IsFinite(E)||!FMath::IsFinite(B.Drops[I]))return false;
   MaxError=FMath::Max(E,MaxError);
  }
  return MaxError<.00001;
 }
 bool Read(const FS47DriveController& Live,const S47J::FObj& O) const
 {
  if(Steps<1||!Live.Area||Live.T!=LastTime||!Handling.bHandling||Control.bHandling)return false;
  S47J::Set(O,TEXT("steps"),Steps);S47J::Set(O,TEXT("startZ"),StartZ);
  S47J::Set(O,TEXT("controlErrorMM"),1000*MaxError);
  S47J::Set(O,TEXT("centre"),TArray<double>{Live.Pos.X,Live.Pos.Z});
  const TCHAR* Names[]={TEXT("FL"),TEXT("FR"),TEXT("RL"),TEXT("RR")};
  for(int32 I=0;I<4;++I)
  {
   const auto& H=S47Jeep::Hubs[I];
   const FVector P=A.LocalToWorld(FVector(H.X,A.Drops[I],H.Z));
   const FVector Q=B.LocalToWorld(FVector(H.X,B.Drops[I],H.Z));
   const double Floor=Live.Area->Height(Q.X,Q.Z);
   if(!FMath::IsFinite(Floor)||P.ContainsNaN()||Q.ContainsNaN())return false;
   S47J::Set(O,Names[I],TArray<double>{P.X,P.Y,P.Z,1000*A.Drops[I],Q.X,Q.Y,Q.Z,Floor,1000*B.Drops[I]});
  }
  return true;
 }
};
#endif
namespace
{
 struct FState
 {
  TWeakObjectPtr<AS47Web> W;int32 Stage=0,Checks=0,Changes=0,Waypoint=0;bool Done=false,Started=false,HavePosition=false,Partial=false,Hut=false;
  double Began=0,At=0,SampleAt=0,Distance=0,MaxStep=0;FVector Last=FVector::ZeroVector;
  TWeakObjectPtr<UStaticMeshComponent> Apron;
#if WITH_EDITOR
  bool CompareBodies=false;
  TUniquePtr<FS47StationBodyPair> Bodies;
  int32 BodyOut=0,BodyBack=0;
#endif
  bool HubAudit=false;
  TSet<FString> HubCoverage;
  TArray<TSharedPtr<FJsonValue>> HubSamples;
  bool Probe=false, Reverse=false, DepartureRequested=false;
  uint64 HutFrame=0;
  FString Root,LastLeg;TArray<FVector2D> Walk;TArray<TSharedPtr<FJsonValue>> Evidence,Trace;
 };
 FState State;
 void Go(int32 Stage){State.Stage=Stage;State.At=FPlatformTime::Seconds();}
 void Finish(US47Main* M,bool Good,const FString& Why)
 {
  if(State.Done)return;State.Done=true;if(M&&M->Player)M->Player->TestMove.Reset();if(M&&M->World)M->World->Autopilot.Reset();
#if WITH_EDITOR
  State.Bodies.Reset();
#endif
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
 // Observe actual mesh pivots. Wheel spin does not rotate the contact radius.
 bool MeasureHubs(US47Main* M,AS47Web* W,double Speed)
 {
  auto* World=M->World.Get();
  const bool Moving=World->bDriving;
  const FString Leg=Moving?World->Leg:World->Area;
  const auto* T=World->TruckHere();
  const auto* Body=T?W->Node(T->Body.I):nullptr;
  const auto* Parent=Body?Body->Comp.Get():nullptr;
  const auto* Surface=World->LegArea(Leg);
  if(!T||!Parent||!T->Jeep2Cab()||T->IsPersonalVehicle()||!Surface||!Surface->HasHeight()||
     (Moving?(State.Stage!=1&&State.Stage!=5):(State.Stage!=2&&State.Stage!=3))||
     (Moving?(Leg!=TEXT("saro")&&Leg!=TEXT("road")&&Leg!=TEXT("station01")):(Leg!=TEXT("station01")||World->TruckAt!=Leg)))
  {Finish(M,false,TEXT("expected active Jeep 2 and driving surface"));return false;}
  const FString Phase=Moving?(State.Stage==1?TEXT("out"):TEXT("back")):(State.Stage==2?TEXT("park"):TEXT("continue"));
  auto O=S47J::New();S47J::Set(O,TEXT("phase"),Phase);S47J::Set(O,TEXT("leg"),Leg);S47J::Set(O,TEXT("truck"),T->Path);
  S47J::Set(O,TEXT("seconds"),FPlatformTime::Seconds()-State.Began);S47J::Set(O,TEXT("speed"),Speed);
  const TCHAR* Names[]={TEXT("FL"),TEXT("FR"),TEXT("RL"),TEXT("RR")};
  for(int32 I=0;I<4;++I)
  {
   const FString Key=FString::Printf(TEXT("jeep2:wheel:%s:%d"),*T->Path,I);
   const UStaticMeshComponent* Wheel=nullptr;int32 Count=0;
   for(int32 Child:Body->Children)if(const auto* N=W->Node(Child);N&&N->Name==Key)
   {++Count;Wheel=Cast<UStaticMeshComponent>(N->Comp.Get());}
   if(Count!=1||!IsValid(Wheel)||Wheel->GetOwner()!=W||W->IsHidden()||Wheel->GetAttachParent()!=Parent||
      !Wheel->IsRegistered()||!Wheel->IsVisible()||Wheel->bHiddenInGame||!Wheel->GetStaticMesh()||
      Wheel->GetStaticMesh()->GetName()!=FString(TEXT("SM_Jeep2_Wheel"))+Names[I]||!Wheel->GetComponentScale().Equals(FVector::OneVector,.0001))
   {Finish(M,false,TEXT("invalid Jeep 2 wheel ")+Key);return false;}
   const FVector Delta=S47Three::ToThree(Wheel->GetRelativeLocation())-S47Jeep::Hubs[I];
   const FVector Hub=S47Three::ToThree(Wheel->GetComponentLocation());
   const FVector Foot=S47Three::ToThree(Wheel->GetComponentLocation()-Parent->GetUpVector()*44.5);
   if(Hub.ContainsNaN()||Foot.ContainsNaN()||Delta.ContainsNaN()||FMath::Abs(Delta.X)>.0001||FMath::Abs(Delta.Z)>.0001||
      FMath::Abs(Delta.Y)>.0901||!Hub.Equals(T->LocalToWorld(S47Jeep::Hubs[I]+Delta),.002))
   {Finish(M,false,TEXT("invalid Jeep 2 transform ")+Key);return false;}
   const double FloorY=Surface->Height(Foot.X,Foot.Z);
   if(!FMath::IsFinite(FloorY)){Finish(M,false,TEXT("invalid ground under ")+Key);return false;}
   S47J::Set(O,Names[I],TArray<double>{Hub.X,Hub.Y,Hub.Z,Foot.X,Foot.Y,Foot.Z,FloorY,1000*(Foot.Y-FloorY),1000*Delta.Y});
  }
#if WITH_EDITOR
  if(State.CompareBodies&&Moving&&Leg==TEXT("saro"))
  {
   const auto* D=World->CabDrive();
   if(!D){Finish(M,false,TEXT("missing live controller"));return false;}
   if(D->Pos.Z>=350&&D->Pos.Z<=645)
   {
    auto Pair=S47J::New();
    if(!State.Bodies||D->Truck!=T||D->Area!=Surface||!State.Bodies->Read(*D,Pair))
    {Finish(M,false,TEXT("SARO straight body pair unavailable"));return false;}
    S47J::Set(O,TEXT("bodyPair"),Pair);
    if(State.Stage==1)++State.BodyOut;else ++State.BodyBack;
   }
  }
#endif
  State.HubCoverage.Add(Phase+TEXT("/")+Leg);State.HubSamples.Add(MakeShared<FJsonValueObject>(O));return true;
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
   State.HubAudit=FParse::Param(Cmd,TEXT("S47JeepHubAudit"));
   if(State.HubAudit&&State.Partial){Finish(M,false,TEXT("Jeep 2 measurements require full StationWorld"));return;}
#if WITH_EDITOR
   State.CompareBodies=FParse::Param(Cmd,TEXT("S47JeepBodyPair"));
   if(State.CompareBodies&&!State.HubAudit){Finish(M,false,TEXT("body pair requires full Jeep hub audit"));return;}
#endif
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
   World->StartTrip(TEXT("saro"),TEXT("station01"));World->Autopilot=13.;Go(1);return;
  }
  if(Now-State.Began>420){Finish(M,false,TEXT("bounded round-trip route timed out"));return;}
  if(World->bDriving)
  {
   if(auto* D=World->CabDrive())
   {
    const FVector Canon=W->HighwayMapEye(D->Pos);
    if(State.HavePosition){const double Step=FVector2D(Canon.X-State.Last.X,Canon.Z-State.Last.Z).Size();State.Distance+=Step;State.MaxStep=FMath::Max(State.MaxStep,Step);if(Step>12){Finish(M,false,TEXT("real drive coordinate handoff jumped more than12m"));return;}}
    State.Last=Canon;State.HavePosition=true;
    // StartTrip can still show the control room on its first frame. Capture the
    // outbound cab by travelled distance before the first level handoff.
    if(State.Stage==1&&!State.DepartureRequested)
    {
     if(State.Distance>25.||State.Changes||World->Leg!=TEXT("saro"))
     {Finish(M,false,TEXT("missed the SARO departure capture window"));return;}
     const SS47Hud* Overlay=M->Hud?M->Hud->HudWidget():nullptr;
     if(State.Distance>=6.&&Now-State.Began>=2.&&!World->bBusy&&Overlay&&Overlay->IsClearForRoutePhoto()
        &&!FScreenshotRequest::IsScreenshotRequested())
     {
      Photo(TEXT("saro-out"));State.DepartureRequested=true;
      UE_LOG(LogTemp,Display,TEXT("S47 StationWorld departure saro metres=%.3f seconds=%.3f"),State.Distance,Now-State.Began);
     }
    }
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
#if WITH_EDITOR
    if(State.CompareBodies)
    {
     if(World->Leg!=TEXT("saro")||D->Pos.Z<310||D->Pos.Z>680)State.Bodies.Reset();
     else
     {
      if(!State.Bodies)State.Bodies=MakeUnique<FS47StationBodyPair>(*D);
      if(!State.Bodies->Step(*D)){Finish(M,false,TEXT("SARO straight body replay diverged"));return;}
     }
    }
#endif
    if(Now-State.SampleAt>.2)
    {
     if(State.HubAudit&&!World->bBusy&&FMath::Abs(D->Speed)>.5&&!MeasureHubs(M,W,D->Speed))return;
     auto O=S47J::New();S47J::Set(O,TEXT("seconds"),Now-State.Began);S47J::Set(O,TEXT("leg"),World->Leg);S47J::Set(O,TEXT("canonicalPosition"),TArray<double>{Canon.X,Canon.Y,Canon.Z});S47J::Set(O,TEXT("speed"),D->Speed);State.Trace.Add(MakeShared<FJsonValueObject>(O));State.SampleAt=Now;
    }
   }
  }
  if(State.Stage==1)
  {
   if(World->bBusy||World->bDriving||Now-State.At<3)return;
   if(!State.DepartureRequested||IFileManager::Get().FileSize(*(State.Root/TEXT("saro-out.png")))<=0)
   {Finish(M,false,TEXT("outbound SARO frame not written"));return;}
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
   if(State.HubAudit&&!MeasureHubs(M,W,0))return;
   auto Save=M->Flow->GameState();const FString File=State.Root/TEXT("hut-continue.json");FString Text;
   if(!Check(M,FFileHelper::SaveStringToFile(S47J::Write(Save),*File)&&FFileHelper::LoadFileToString(Text,*File),TEXT("full ordinary hut save written and freshly read")))return;
   US47Flow::FStart Start;Start.bDev=true;Start.State=S47J::Read(Text);M->Flow->StartGame(Start);State.HavePosition=false;Go(3);return;
  }
  if(State.Stage==3)
  {
   if(World->bBusy||Now-State.At<.6)return;bool Gate=false;for(const auto& Z:W->ZonesMutable(TEXT("station01")))if(Z.Id==TEXT("walkThrough"))Gate=Z.bEnabled;
   if(!Check(M,M->IsFreeform()&&World->Area==TEXT("station01")&&Gate&&M->Player->Pos.Z<8004.2,TEXT("disk/Flow continue retains hut position and reopens only the Freeform walk gate")))return;
   if(State.HubAudit&&!MeasureHubs(M,W,0))return;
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
  if(State.HubAudit&&State.Stage==6&&Now-State.At>.5)
  {
   auto R=S47J::New();
   S47J::Set(R,TEXT("method"),TEXT("Each wheel [hub XYZ m, footprint XYZ m, Height m, vertical gap mm (+air), suspension offset mm]. Leg Three frame, Y up. Footprint = actual pivot minus 445 mm along body up. Driving surface, not rendered tread or collision trace. Route PASS does not certify contact."));
#if WITH_EDITOR
   if(State.CompareBodies)
   {
    if(State.BodyOut<60||State.BodyBack<60){Finish(M,false,TEXT("missing matched SARO stretches"));return;}
    S47J::Set(R,TEXT("bodyPairMethod"),TEXT("Straight SARO Pose replay only, reset knock phase, no player steering. Control foot XYZ m/drop mm, handling foot XYZ m/Height m/drop mm."));
   }
#endif
   R->SetArrayField(TEXT("samples"),State.HubSamples);
   const FString File=State.Root/TEXT("jeep-hubs.json");
   if(State.HubCoverage.Num()!=8||IFileManager::Get().FileExists(*File)||!FFileHelper::SaveStringToFile(S47J::Write(R),*File))
   {Finish(M,false,TEXT("incomplete Jeep 2 coverage or report unavailable"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Jeep 2 measured %d four-wheel samples across eight phases; review gaps separately"),State.HubSamples.Num());
  }
  if(State.Stage==6&&Now-State.At>.5)Finish(M,true,TEXT("actual Station01 return journey, gate/hut walking and disk continue complete; route PNGs await visual review"));
 }
}
