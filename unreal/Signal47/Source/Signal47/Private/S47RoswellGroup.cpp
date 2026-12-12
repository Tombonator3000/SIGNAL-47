#include "S47RoswellGroup.h"
#include "S47TextFix.h"
#include "S47SmallOne.h"
#include "S47Noise.h"
#include "S47RoswellWorld.h"
#include "S47AlienPath.h"
#include "S47AlienPathWorld.h"
#include "S47RoswellMotion.h"
#include "S47RoswellAudio.h"
#include "S47TripoCreature.h"
#include "S47Glimpses.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Night.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47FieldRadio.h"
#include "S47Stress.h"
#include "S47Fatigue.h"
#include "S47Freeform.h"
#include "S47Openings.h"
#include "S47Three.h"
#include "S47Weather.h"
#include "S47WorldLife.h"
#include "S47Sky.h"
#include "S47Sneak.h"
#include "S47Stare.h"
#include "S47VisitShape.h"
#include "S47Observe.h"
#include "S47AlienSense.h"
#include "S47IndoorDread.h"
#include "S47TownPeek.h"
#include "Components/PoseableMeshComponent.h"
#include "HAL/IConsoleManager.h"

namespace S47RoswellGroupLocal
{
 // PLAY-31-19 (Tom, playtest 31 October, picture 17: the figure stood stuck in the closed entrance door).
 TAutoConsoleVariable<int32> CvRoswellDoorPass2(TEXT("s47.alien.DoorPass2"), 1,
  TEXT("PLAY-31-19: (default 1, Tom 26 Nov) 1 a small one hears of a door of its place opening or shutting (its group compares the doors each frame): a route whose rest crosses a door just shut is dropped and asked again at once, not walked up to the shut leaf; one with no route that waits to ask again asks at once when a door opens. 0 as today: it learns of a shut door only when its next step is refused at it, and of an opened one when it next asks for a route."));
 TAutoConsoleVariable<int32> CvRoswellDoorPass3(TEXT("s47.alien.DoorPass3"), 1,
  TEXT("PLAY-31-19 (the door test, 0.9.221: a body stood at the open south door with no route, «native query budget by graph, shared: no grid here»): 1 while a small one is out, its group asks for the place's shared grid every frame (FS47AlienPathWorld::Use: a 3 ms slice a frame until read, then a look every 15 frames for a door opened or shut), so its routes go round by the doors; the doors' undrawn use boxes are no wall to it (the visitor entrance's, exitDoor node 601, stood in its doorway 1 m up: no small one could go through it, Tom's picture 17); and a capsule that begins a few millimetres inside a wall it stands against may still move away from it (FS47RoswellWorld::BodyClear). Before, only INVASION and the watchers asked each frame; the small ones alone asked only when a route was wanted (every 2 s at most), the grid was never read, and a route through a doorway ran the native graph out of its query budget. 0 as before."));
 TAutoConsoleVariable<int32> CvRoswellDoorUnstick(TEXT("s47.alien.DoorUnstick"), 1,
  TEXT("PLAY-31-19: 1 a small one that a door shut on, or an opened leaf swung over, jerks out of the doorway at once the nearer way (back the way it came, through when it is most of the way through), never through a shut leaf and never in one jump, and cowers a moment by the door; pressed against a doorway it cannot pass (a step refused there three times) it turns back a few metres. 0 as before: no step and no route from where it stands, so it stood in the door for good (FS47RoswellBrain::bFreeDoorways)."));
}

struct FS47RoswellGroup::FImpl
{
 struct FIndividual
 {
  int32 Id=0,Contacts=0,LoggedFreezes=0,LoggedUnsticks=0,LoggedTurnBacks=0,LoggedDoorReplans=0;
  FString StepWhy; // SARO-RAMP-20261126: why its last refused step was refused (FS47RoswellWorld::StepWhy), for the doorway line
  bool bActive=false,bRoof=false,bNatural=false;
  bool bWasSeen=false; FVector StartAt=FVector::ZeroVector; // PHOTO-SNEAK-20261130 (4): looked at while drawn; where it came out
  TWeakObjectPtr<USceneComponent> Root;
  FS47TripoCreature OwnedBody; FS47TripoCreature* Body=nullptr;
  FS47RoswellBrain Brain; FS47RoswellMotion Motion; FS47RoswellAudio Foley;
  TArray<FS47RoswellBrain::FPoint> Points;
  double Refresh=0,Life=120;
  // VISIT-SHAPE-20261117 (S47VisitShape): going now (its brain leaves), and how long it has been off the player's screen.
  S47VisitShape::FLeave Leave;
  // PLAY-31-19: its way out of a doorway that shut on it (FS47RoswellBrain::FWorld::FreeFrom), bound once when it is made and lent
  // to each tick's world, so nothing is allocated for it frame by frame.
  TFunction<TOptional<FVector>(const FVector&,double)> FreeFrom;
  // Its one heavy search this frame (a route, or its way out of a doorway) is spent: the group's budget, one a body and two a frame.
  bool bPlannedThisFrame=false;
 };
 US47Main* M=nullptr; FS47RoswellWorld World;
 TOptional<FVector> HoldLook; double HoldBack=0; bool bHoldHeard=false; int32 HoldId=INDEX_NONE;
 TArray<TUniquePtr<FIndividual>> Actors;
 FVector LastPlayer=FVector::ZeroVector;
 bool bLastPlayer=false,bDev=false,bControlled=false; FString Scene;
 // VISIT-SHAPE-20261117: a controlled visit with a shape (SetShaped, the director's SARO visits): its body leaves once it has run or
 // its time is up (S47VisitShape::ShouldLeave). Off for the field and site visits, which hunt and end on their own terms.
 bool bShaped=false;
 S47J::FObj PendingRestore;
 double Wait=120+FMath::FRand()*180;
 // PHOTO-SNEAK-20261130 (4): the second look's next natural one comes out away from these (where the seen one came out and went)
 TArray<FVector,TInlineAllocator<2>> BackAvoid;
 int32 Serial=0,PlansThisFrame=0,DecisionTurn=0;
 // PLAY-31-19 (s47.alien.DoorPass2): the doors as they stood last frame, in this scene (empty while it is off)
 TMap<FString,bool> LastDoors; FString LastDoorsArea;
 // PLAY-31-19 (s47.alien.DoorPass3): the doors' undrawn use boxes of DoorBoxArea, read once for it
 TArray<TWeakObjectPtr<UPrimitiveComponent>> DoorBoxes; FString DoorBoxArea; TWeakObjectPtr<AS47Web> DoorBoxWeb;
 void IgnoreBodies()
 {
  World.IgnoredComponents.Reset();
  for (const auto& A:Actors) if (A->Body && A->Body->Mesh.IsValid()) World.IgnoredComponents.Add(A->Body->Mesh.Get());
  // PLAY-31-19 (s47.alien.DoorPass3): the doors' undrawn use boxes are no wall (the visitor entrance's stood in its own doorway)
  const bool bPass3=S47RoswellGroupLocal::CvRoswellDoorPass3.GetValueOnGameThread()!=0;
  if (M && M->Web && bPass3)
  {
   const bool bWebLoaded=M->Web->IsLoaded();
   if (!bWebLoaded) { DoorBoxArea.Reset(); DoorBoxes.Reset(); DoorBoxWeb.Reset(); }
   else
   {
    const FString Area=M->Web->Area();
    const bool bAnyStale=DoorBoxes.ContainsByPredicate([](const TWeakObjectPtr<UPrimitiveComponent>& C){return !C.IsValid();});
    // (read once for a loaded area, refreshing if the web instance changed or any weak box went stale)
    if (FS47RoswellGroup::ShouldRefreshDoorBoxes(true,true,DoorBoxWeb.Get()==M->Web.Get(),DoorBoxArea,Area,bAnyStale))
    {
     DoorBoxWeb=M->Web; DoorBoxArea=Area; DoorBoxes.Reset();
     TArray<UPrimitiveComponent*> Boxes; M->Web->DoorPickBoxes(DoorBoxArea,Boxes);
     for (UPrimitiveComponent* C:Boxes) if (C) DoorBoxes.Add(C);
    }
    for (const TWeakObjectPtr<UPrimitiveComponent>& C:DoorBoxes) if (C.IsValid()) World.IgnoredComponents.Add(C);
   }
  }
  if (M && M->Web && M->Night && M->Night->Glimpses)
   M->Night->Glimpses->Figure().Traverse([this](FS47Obj O)
   { if (const auto* N=M->Web->Node(O.I)) if (auto* C=Cast<UPrimitiveComponent>(N->Comp.Get())) World.IgnoredComponents.Add(C); });
 }
 FIndividual* Slot()
 {
  for (auto& A:Actors) if (!A->bActive) return A.Get();
  if (Actors.Num()>=6 || !M || !M->Web) return nullptr;
  auto A=MakeUnique<FIndividual>(); Bind(*A);
  auto* Root=NewObject<USceneComponent>(M->Web.Get());
  M->Web->AddInstanceComponent(Root); Root->SetMobility(EComponentMobility::Movable);
  Root->SetupAttachment(M->Web->GetRootComponent()); Root->RegisterComponent(); A->Root=Root;
  if (!A->OwnedBody.Build(M->Web.Get(),Root,*FString::Printf(TEXT("RoswellGroupBody%d"),Actors.Num()),S47KindBody::Roswell))
  { Root->DestroyComponent(); return nullptr; }
  A->Body=&A->OwnedBody; auto* Out=A.Get(); Actors.Add(MoveTemp(A)); IgnoreBodies(); return Out;
 }
 void Hide(FIndividual& A)
 {
  A.bActive=false; A.Leave=S47VisitShape::FLeave(); A.Foley.Reset(); A.Motion.Reset(); A.Points.Reset();
  if (A.Body && A.Body->Mesh.IsValid()) A.Body->Mesh->SetVisibility(false,true);
 }
 void Bind(FIndividual& A)
 {
  // PLAY-31-19: the nearest place out of the doorway that no other body holds (FS47RoswellWorld::FreeFrom). Its search runs a route's
  // query budget, so it is a plan of the frame like a route (FS47RoswellBrain::FreeStep waits for PlanningReady): counted here, and
  // refused past the budget as FindPath is.
  A.FreeFrom=[Self=this,Ind=&A](const FVector& At,double BackYaw) -> TOptional<FVector>
  {
   if (Ind->bPlannedThisFrame || Self->PlansThisFrame>=2) return {};
   Ind->bPlannedThisFrame=true; ++Self->PlansThisFrame;
   return Self->World.FreeFrom(At,BackYaw,FS47RoswellBrain::FreeReachM,[Self,Ind](const FVector& Spot){return Self->Occupied(Spot,Ind)<1.;});
  };
 }
 double Occupied(const FVector& At,const FIndividual* Except=nullptr) const
 {
  for (const auto& A:Actors) if (A.Get()!=Except && A->bActive && FVector::DistSquared(A->Brain.Pos,At)<.8*.8) return 1.;
  return 0.;
 }
};

FS47RoswellGroup::FS47RoswellGroup(US47Main* Main,USceneComponent* FirstRoot,FS47TripoCreature* FirstBody):P(MakeUnique<FImpl>())
{
 P->M=Main; P->World.Init(Main);
 auto A=MakeUnique<FImpl::FIndividual>(); P->Bind(*A); A->Root=FirstRoot; A->Body=FirstBody; P->Actors.Add(MoveTemp(A)); P->IgnoreBodies();
}
FS47RoswellGroup::~FS47RoswellGroup()
{
 Clear();
 for (int32 I=1;I<P->Actors.Num();++I)
 { auto& A=*P->Actors[I]; if (A.Body && A.Body->Mesh.IsValid()) A.Body->Mesh->DestroyComponent(); if (A.Root.IsValid()) A.Root->DestroyComponent(); }
}
bool FS47RoswellGroup::DoorOccupied(const FBox& DoorwayUE) const
{
 // Off-camera bodies still occupy space; WasRecentlyRendered would make a
 // door unsafe merely because the player looked away from an individual.
 if (!DoorwayUE.IsValid || !P->M || !P->M->Web || P->Scene!=P->M->Web->Area()) return false;
 for (const auto& A:P->Actors)
 {
  const auto* Mesh=A->Body?A->Body->Mesh.Get():nullptr;
  if (!A->bActive || !Mesh || !Mesh->IsRegistered() || !Mesh->IsVisible() || Mesh->bHiddenInGame) continue;
  bool bShown=true;
  for (const USceneComponent* C=Mesh->GetAttachParent();C;C=C->GetAttachParent())
   if (!C->IsVisible() || C->bHiddenInGame) { bShown=false;break; }
  if (bShown && Mesh->Bounds.GetBox().Intersect(DoorwayUE)) return true;
 }
 return false;
}
bool FS47RoswellGroup::Developer() const { return P->bDev; }
void FS47RoswellGroup::Clear()
{
 for (auto& A:P->Actors) P->Hide(*A);
 P->bDev=false; P->bControlled=false; P->bShaped=false; P->bLastPlayer=false; P->PendingRestore.Reset();
 if (P->BackAvoid.IsEmpty()) P->Wait=120+FMath::FRand()*180; // PHOTO-SNEAK-20261130 (review): a second look still waiting keeps its 30 to 90 s
 P->HoldLook.Reset(); P->HoldBack=0; P->bHoldHeard=false; P->HoldId=INDEX_NONE;
}
void FS47RoswellGroup::ForgetSecondLook() { if (!P->BackAvoid.IsEmpty()) { P->BackAvoid.Reset(); P->Wait=120+FMath::FRand()*180; } }
void FS47RoswellGroup::SetAttention(const TOptional<FVector>& Look,double Back,bool bHeard,int32 OnlyId){P->HoldLook=Look;P->HoldBack=Back;P->bHoldHeard=bHeard;P->HoldId=OnlyId;}
void FS47RoswellGroup::SetMode(FS47RoswellBrain::EMode Mode,double SearchFor,double SearchRadius)
{
 for (auto& A:P->Actors) if (A->bActive && !A->bNatural) { A->Brain.SetMode(Mode); A->Brain.SearchFor=SearchFor; A->Brain.SearchRadius=SearchRadius; }
}
int32 FS47RoswellGroup::Spawn(int32 Count,FS47RoswellBrain::EMode Mode,bool bRoof,bool bNatural,bool bControlled,const TOptional<FVector>& Near)
{
 auto* M=P->M;
 if (!M || !M->Player || !M->Web || !M->Night || !M->Night->Glimpses || !M->Night->Glimpses->HasNativeBody()) return 0;
 if (!bNatural) { Clear(); P->bDev=!bControlled; P->bControlled=bControlled; }
 P->Scene=M->Web->Area();
 return PlaceBodies(Count,Mode,bRoof,bNatural,bControlled,Near);
}
int32 FS47RoswellGroup::ExpandControlled(int32 Wanted)
{
 auto* M=P->M;
 if (Wanted<2 || Wanted>4 || !M || !M->Player || !M->Web || !M->Night || !M->Night->Glimpses ||
     M->Night->Glimpses->RoswellGroup()!=this || !M->Night->Glimpses->HasNativeBody() ||
     !P->bControlled || P->bDev || P->bShaped || P->PendingRestore || P->Scene!=M->Web->Area()) return INDEX_NONE;
 int32 Active=0;
 for (const auto& A:P->Actors) if (A->bActive)
 {
  if (A->bNatural || A->bRoof || A->Leave.bLeaving || A->Brain.Mode!=FS47RoswellBrain::EMode::Curious ||
      !A->Root.IsValid() || !A->Body || !A->Body->Ready()) return INDEX_NONE;
  ++Active;
 }
 if (!Active) return INDEX_NONE;
 // No Clear: retain the visit's identity, attention, path and memory. Occupied checks the original body too.
 if (Active<Wanted) PlaceBodies(Wanted-Active,FS47RoswellBrain::EMode::Curious,false,false,true,TOptional<FVector>());
 return Views().Num();
}
int32 FS47RoswellGroup::PlaceBodies(int32 Count,FS47RoswellBrain::EMode Mode,bool bRoof,bool bNatural,bool bControlled,const TOptional<FVector>& Near)
{
 auto* M=P->M;
 P->IgnoreBodies();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const auto Cam=M->Night->GlimpseIn(true).Cam;
 const bool bNear=bControlled&&!bRoof&&Near.IsSet();
 auto Places=P->World.Candidates(bNear?Near.GetValue():Feet,P->Scene,bRoof);
 if (bNear)
 {
  // LOOP-R10B: it comes by its way in (the service door left open): only the places by it, the nearest first
  const FVector2D Way(Near->X,Near->Z);
  Places.RemoveAll([&](const FS47RoswellWorld::FPoint& Pt){return FVector2D::Distance(FVector2D(Pt.Pos.X,Pt.Pos.Z),Way)>NearReach;});
  Places.Sort([&](const FS47RoswellWorld::FPoint& A,const FS47RoswellWorld::FPoint& B){return FVector2D::DistSquared(FVector2D(A.Pos.X,A.Pos.Z),Way)<FVector2D::DistSquared(FVector2D(B.Pos.X,B.Pos.Z),Way);});
 }
 // Dev ground placements are in front of the actual player; no wall/floor bypass.
 if (!bRoof && !bNatural && !bControlled)
 {
  Places.Reset();
  for (double D:{2.8,3.5,4.5,5.5,7.5}) for (double Turn:{0.,.3,-.3,.55,-.55,.8,-.8,1.,-1.,1.25,-1.25,1.5,-1.5})
  {
   const double Yaw=M->Player->Yaw+Turn;
   FVector At=Feet+FVector(-FMath::Sin(Yaw)*D,0,-FMath::Cos(Yaw)*D);
   const auto Floor=P->World.Floor(At); if (!Floor) continue; At.Y=*Floor;
   if (P->World.IsStandable(At) && P->World.ClearSight(Cam.Pos,At+FVector(0,1,0)))
    Places.Add({TEXT("developer"),At,false,false,false});
  }
 }
 // PHOTO-SNEAK-20261130 (4): a second look comes out at another place than the seen one's
 if (bNatural && !P->BackAvoid.IsEmpty())
  Places.RemoveAll([&](const FS47RoswellWorld::FPoint& Pt){for (const FVector& Av:P->BackAvoid) if (FS47RoswellGroup::BackTooNear(Pt.Pos,Av)) return true; return false;});
 if (bRoof) UE_LOG(LogTemp,Display,TEXT("S47: Roswell supported roof candidates=%d"),Places.Num());
 int32 Spawned=0;
 if (bControlled) UE_LOG(LogTemp,Display,TEXT("S47: Roswell controlled spawn in %s: %d places round %s"),*P->Scene,Places.Num(),*Feet.ToCompactString());
 for (const auto& Place:Places)
 {
  if (Spawned>=FMath::Clamp(Count,1,6) || P->Occupied(Place.Pos)>=1) continue;
  if (bNatural || bControlled)
  {
   const FVector To=Place.Pos+FVector(0,1.08,0)-Cam.Pos;
   if (To.Size()>26 || To.Size()<3) continue;
   // A newly arrived body must be behind actual cover or outside the player's view.
   if (FVector::DotProduct(Cam.Forward,To.GetSafeNormal())>.35 && P->World.ClearSight(Cam.Pos,Place.Pos+FVector(0,.9,0))) continue;
  }
  auto* A=P->Slot(); if (!A || !A->Body || !A->Body->Ready()) break;
  A->Id=++P->Serial; A->bActive=true; A->bRoof=bRoof; A->bNatural=bNatural;
  A->Contacts=0; A->Refresh=0; A->Life=bControlled?120:90+FMath::FRand()*90; A->Leave=S47VisitShape::FLeave(); A->LoggedUnsticks=A->LoggedTurnBacks=A->LoggedDoorReplans=0;
  A->Motion.Reset(); A->Foley.Reset(); A->bWasSeen=false; A->StartAt=Place.Pos;
  A->Brain.Start(bNatural?FS47RoswellBrain::EMode::Curious:Mode,Place.Pos,
   FMath::Atan2(Feet.X-Place.Pos.X,Feet.Z-Place.Pos.Z),A->Id*491+317);
  ++Spawned; if (bNatural) ++NightCount;
 }
 if (bNatural && Spawned>0) P->BackAvoid.Reset();
 return Spawned;
}
void FS47RoswellGroup::Update(double Dt,const FS47GlimpsesIn& Input)
{
 auto* M=P->M; if (!M || !M->Web || !M->Player) return;
 if(P->PendingRestore)
 {
  if(M->Web->Area()!=S47J::Str(P->PendingRestore,TEXT("scene")))return;
  const auto Pending=S47J::Clone(P->PendingRestore);Restore(Pending);
 }
 if (!P->Scene.IsEmpty() && M->Web->Area()!=P->Scene)
 {
  if(P->bControlled)
  {
   // A controlled Freeform visit remains at its site while another area is active.
   // Keep brain/path/memory; only its render/audio presentation is suspended.
   for(auto& A:P->Actors)if(A->bActive){A->Foley.Reset();if(A->Body&&A->Body->Mesh.IsValid())A->Body->Mesh->SetVisibility(false,true);}
   P->bLastPlayer=false;return;
  }
  Clear();
 }
 P->Scene=M->Web->Area();
 const bool bHeld=M->Mode!=US47Main::EMode::Play || M->bPausedByMenu || (M->UI && M->UI->Modal()) ||
  Input.bHeld || (!P->bDev && !Input.bOk);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 double Speed=!bHeld && P->bLastPlayer && Dt>0?FVector::Dist(Feet,P->LastPlayer)/Dt:0.;
 if (Speed>12) Speed=0; P->LastPlayer=Feet; P->bLastPlayer=true;
 int32 Active=0;
 for (const auto& A:P->Actors) Active+=A->bActive?1:0;
 const bool RoofBusy=M->Night && M->Night->Hooks.RoofStepsBusy && M->Night->Hooks.RoofStepsBusy();
 // M5 (13 November): how far they see the player tonight, by the moon on the land and the blowing sand (S47Weather::SightScale); a
 // lit lamp shows where the player is whatever the sky. Only in a live Freeform game: a developer's fixtures see as they always did.
 double SightK=1.;
 if (M->IsFreeform() && M->Freeform && M->Freeform->RulesLive() && M->Web)
 {
  const S47Weather::FLive& Wx=S47Weather::Live();
  const double Daylight=M->Life && M->Life->Sky.IsValid() ? M->Life->Sky->Daylight() : 0.;
  SightK=S47Weather::SightScale(M->Web->MoonLightNow(),Wx.bOn?Wx.Dust:0.,Daylight,Input.bFlashlight);
  SightK=FS47YardAlarm::SightWith(M,Feet,SightK); // C4A-SECURITY-LIGHTS-20261122: stood in a lit flood's throw, seen as a full moon shows
 }
 // LOOP-R10B (S47Stare): a meeting's own body (the director's watcher and yard hunt, a field visit: bControlled) in a live Freeform
 // night from night five, in the full tier's hours, freezes under a long stare instead of running. The shy ones that come by on
 // their own, a developer's group and Story keep to running.
 bool bStare=false; int32 StareNight=0;
 if (M->Freeform)
 {
  const double Clock=M->Freeform->Clock(); StareNight=FS47FreeformSession::NightOf(Clock);
  // LOOP-R13A (5): out in the county the county's full hour, as the meeting's own (asked only for a meeting's body)
  bStare=S47Stare::ForGroup(P->bControlled,M->IsFreeform(),M->Freeform->RulesLive(),Clock,StareNight,P->bControlled&&M->Freeform->AwayOutdoorsNow());
 }
 // ALIEN-GOALS-20261124 (review): a small one's Show is a glimpse: the glimpse hours where the player is, once a night at a place (at
 // the town's four places shared with the town peek, FS47IndoorDread's night; elsewhere ShowNight). Read once a frame.
 bool bMayShow=false,bTownShow=false; int32 ShowNightNow=0;
 if (M->Freeform && M->IsFreeform())
 {
  const double Clock=M->Freeform->Clock(); ShowNightNow=FS47FreeformSession::NightOf(Clock);
  FS47IndoorDread* Dread=M->Freeform->IndoorDread.Get();
  bTownShow=Dread && M->Web && S47TownPeek::NearAny(M->Web->Area(),Feet.X,Feet.Z);
  bMayShow=FS47SmallOne::MayShow(M->Freeform->RulesLive(),FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.,ShowNightNow,M->Freeform->AwayOutdoorsNow(),bTownShow?Dread->TownPeekNightOf():ShowNight);
 }
 if (!bHeld && !P->bDev && !P->bControlled && Input.bOk && !Input.Scene.IsEmpty() && Active==0 && NightCount<8 && Input.May!=TOptional<bool>(false))
 {
  P->Wait-=FMath::Min(Dt,.25)*Input.Pace.Get(1.);
  if (P->Wait<=0)
  {
   const bool Roof=!RoofBusy && P->Scene==TEXT("saro") && FMath::FRand()<.3;
   const int32 N=FMath::Min(8-NightCount,FMath::FRand()<.25?2:1);
   if (!Spawn(N,FS47RoswellBrain::EMode::Curious,Roof,true) && Roof) Spawn(N,FS47RoswellBrain::EMode::Curious,false,true);
   P->Wait=30+FMath::FRand()*40;
   for (const auto& A:P->Actors) Active+=A->bActive?1:0;
  }
 }
 P->IgnoreBodies(); P->PlansThisFrame=0;
 // PLAY-31-19 (s47.alien.DoorPass3): the place's shared grid kept read while a body is out (see the switch)
 if (Active>0 && !bHeld && S47RoswellGroupLocal::CvRoswellDoorPass3.GetValueOnGameThread()!=0 && S47AlienPath::SharedOn()) FS47AlienPathWorld::Use(M);
 // PLAY-31-19 (s47.alien.DoorPass2): which doors opened or shut since the last frame, each by its doorway (its walk zones, and East Wing lock colliders in saro)
 const bool bDoorPass2=S47RoswellGroupLocal::CvRoswellDoorPass2.GetValueOnGameThread()!=0;
 TArray<TPair<FBox2D,bool>> DoorChanges;
 if (bDoorPass2 && M->Web->IsLoaded())
 {
  // (only the doors of this scene: a door of another area has its zones in that area's coordinates, review 1)
  TMap<FString,bool> DoorsNow=M->Web->DoorStates();
  for (auto It=DoorsNow.CreateIterator(); It; ++It) if (M->Web->DoorAreaOf(It.Key())!=P->Scene) It.RemoveCurrent();
  TMap<FString,FBox2D> BoxesNow;
  if (P->Scene==TEXT("saro"))
  {
   for (const FS47Rect& R:M->Web->Colliders())
   {
    if (!R.Id.StartsWith(TEXT("eastwing:lock-"))) continue;
    const bool bOpen=!R.bEnabled;
    DoorsNow.Add(R.Id,bOpen);
    if (P->LastDoorsArea==P->Scene)
     if (const bool* Was=P->LastDoors.Find(R.Id); Was && *Was!=bOpen)
      BoxesNow.Add(R.Id,FBox2D(FVector2D(R.MinX,R.MinZ),FVector2D(R.MaxX,R.MaxZ)));
   }
  }
  if (P->LastDoorsArea==P->Scene)
   for (const TPair<FString,bool>& Door:DoorsNow)
   {
    if (BoxesNow.Contains(Door.Key)) continue;
    const bool* Was=P->LastDoors.Find(Door.Key);
    if (!Was || *Was==Door.Value) continue;
    FBox2D Box(ForceInit);
    for (const FS47Rect& R:M->Web->DoorZoneRects(Door.Key)) { Box+=FVector2D(R.MinX,R.MinZ); Box+=FVector2D(R.MaxX,R.MaxZ); }
    if (Box.bIsValid) BoxesNow.Add(Door.Key,Box);
   }
  FS47RoswellGroup::DiffDoorStates(DoorsNow,BoxesNow,P->LastDoors,P->LastDoorsArea==P->Scene,DoorChanges);
  P->LastDoors=MoveTemp(DoorsNow); P->LastDoorsArea=P->Scene;
 }
 else if (!bDoorPass2 && !P->LastDoorsArea.IsEmpty()) { P->LastDoors.Reset(); P->LastDoorsArea.Reset(); }
 // ALIEN-SENSE-20261123 (S47AlienSense.h): while its bodies step, what each small one senses is kept in the figures' one table
 const S47AlienSense::FLiveScope SenseScope;
 const int32 First=P->Actors.IsEmpty()?0:P->DecisionTurn++%P->Actors.Num();
 for (int32 Index=0;Index<P->Actors.Num();++Index)
 {
  auto& A=*P->Actors[(First+Index)%P->Actors.Num()]; if (!A.bActive || !A.Root.IsValid() || !A.Body) continue;
  const bool Held=bHeld || (A.bNatural && A.bRoof && RoofBusy);
  if (!Held) A.Refresh-=FMath::Min(Dt,.25);
  if (A.Refresh<=0)
  {
   A.Points.Reset();
   for (const auto& Point:P->World.Candidates(A.Brain.Pos,P->Scene,A.bRoof))
    A.Points.Add({Point.Id,Point.Pos,Point.bCover,Point.bRoof,Point.bWindow});
   A.Refresh=1.1+(A.Id%5)*.19;
  }
  FS47RoswellBrain::FWorld W;
  W.Points=A.Points;
  A.bPlannedThisFrame=false;
  W.PlanningReady=[this,&A]{return !A.bPlannedThisFrame && P->PlansThisFrame<2;};
  W.GroundedStep=[this,&A](const FVector& From,const FVector& Desired){const auto Got=P->World.GroundedStep(From,Desired);if(!Got.IsSet())A.StepWhy=P->World.StepWhy();return Got;};
  W.FindPath=[this,&A](const FVector& From,const FVector& To)
  {
   if (A.bPlannedThisFrame || P->PlansThisFrame>=2) return TArray<FVector>();
   A.bPlannedThisFrame=true; ++P->PlansThisFrame;
   auto Route=P->World.Path(From,To);
   // DOOR-FLOOR-20261127 (review): each plan's native queries, while the door test runs
   if (FS47RoswellWorld::DoorTestOn()) UE_LOG(LogTemp,Display,TEXT("S47: Roswell %d plan: %s by %s, %d points, %d queries (shared: %s)"),A.Id,P->World.LastPathOutcome(),P->World.LastPathMethod(),Route.Num(),P->World.LastPathQueries(),*P->World.LastPathShared());
   if (A.bRoof) UE_LOG(LogTemp,Display,TEXT("S47: Roswell roof route from=%s to=%s points=%d"),*From.ToCompactString(),*To.ToCompactString(),Route.Num());
   return Route;
  };
  W.CanStand=[this](const FVector& At){return P->World.IsStandable(At);};
  W.CanMove=[this](const FVector& From,const FVector& To){return P->World.MoveAllowed(From,To);};
  W.Sight=[this](const FVector& From,const FVector& To){return P->World.ClearSight(From,To);};
  W.Occupancy=[this,&A](const FVector& At){return P->Occupied(At,&A);};
  A.Brain.bFreeDoorways=S47RoswellGroupLocal::CvRoswellDoorUnstick.GetValueOnGameThread()!=0;
  A.Brain.bDoorPass2=bDoorPass2;
  for (const TPair<FBox2D,bool>& Change:DoorChanges) A.Brain.DoorChanged(Change.Key,Change.Value);
  if (A.Brain.DoorReplans!=A.LoggedDoorReplans)
  {
   A.LoggedDoorReplans=A.Brain.DoorReplans;
   UE_LOG(LogTemp,Display,TEXT("S47: Roswell %d doorway: a door changed on its way, it asks for its way again at %s (%s)"),A.Id,*A.Brain.Pos.ToCompactString(),FS47RoswellBrain::StateName(A.Brain.State));
  }
  A.Brain.bSteadySneak=A.Body->Clips.IsValid();
  // ROSWELL-SNEAK-20261106-09 (S47SneakFear): in Freeform a shy one on its own clips sneaks afraid (FS47RoswellBrain::Fearful).
  const bool bFear=A.Brain.bSteadySneak && M->IsFreeform() && S47SneakFear::On();
  A.Brain.bSneakFear=bFear; A.Brain.bFearStartle=bFear && S47SneakFear::Startle();
  A.Brain.SneakPace=bFear?A.Body->Clips->GaitSpeedMps(ES47Clip::Sneak)*S47SneakFear::Pace():0.;
  FS47RoswellBrain::FInput In; In.bHeld=Held; In.bCanContact=!(M->World&&M->World->bDriving); In.PlayerFeet=Feet; In.PlayerEye=Input.Cam.Pos;
  In.PlayerForward=Input.Cam.Forward; In.PlayerSpeed=Speed; In.bFlashlight=Input.bFlashlight;
  // SNEAK-20261108: a crouching player is seen and heard from less far; the walkie in their hand is a noise of its own.
  In.PlayerQuiet=M->Player->Sneak();
  TArray<FS47RoswellBrain::FNoise,TInlineAllocator<4>> Noises;
  if (M->FieldRadio && M->FieldRadio->LoudNow()) Noises.Add(FS47RoswellBrain::FNoise{Feet+FVector(0,1.,0),1.2,true});
  // STRESS-20261108: breathing that hard is heard a few metres off (the brain's reach is loudness times ten), from the mouth
  if (M->Stress && M->Stress->HeardWithin()>0) Noises.Add(FS47RoswellBrain::FNoise{Input.Cam.Pos,M->Stress->HeardWithin()/10.,true});
  // PHYSICS-20261108: a stone, a can or a crate landing (S47Noise): heard where it fell, so it goes to look there and not at the player
  // ALIEN-AI-RISK-20261120: every fresh one, not only the loudest where it was made: each brain's ears choose (FS47RoswellBrain::Offer)
  for (const S47Noise::FNoise& Fell:S47Noise::Fresh(.35)) Noises.Add(FS47RoswellBrain::FNoise{Fell.At,Fell.Loudness,Fell.bOwn});
  // FATIGUE-20261109: a winded run's hard breathing too (FS47Fatigue: tired, the run winds you)
  if (M->IsFreeform() && M->Freeform && M->Freeform->Fatigue && M->Freeform->Fatigue->HeardWithin()>0) Noises.Add(FS47RoswellBrain::FNoise{Input.Cam.Pos,M->Freeform->Fatigue->HeardWithin()/10.,true});
  A.Brain.Offer(In,Noises);
  // WEATHER-20261108: a strong wind covers steps and breath
  if (const S47Weather::FLive& Wx=S47Weather::Live(); Wx.bOn) In.HearScale=1.-.5*FMath::Clamp(Wx.Wind,0.,1.);
  In.SightScale=SightK;
  if (P->HoldId==INDEX_NONE || P->HoldId==A.Id) { In.HoldLook=P->HoldLook; In.HoldBack=P->HoldBack; In.bHoldHeard=P->bHoldHeard; }
  In.bStareFreeze=bStare;
  W.FreeFrom=MoveTemp(A.FreeFrom); // PLAY-31-19: lent for this tick (FS47RoswellBrain::FreeStep), and taken back
  // ALIEN-OWNER-20261123 (S47SmallOne.h): the small one's one decision owner, its Roswell role (the same step); s47.alien.SmallOwner 0: here
  A.Brain.bMayShow=bMayShow; A.Brain.bDrawn=A.Body && A.Body->Rendered();
  if (FS47SmallOne::On()) FS47SmallOne::Tick(A.Brain,Dt,In,W); else { A.Brain.bGoals=false; A.Brain.Tick(Dt,In,W); } // (ALIEN-GOALS-20261124: the goals are its owner's)
  A.FreeFrom=MoveTemp(W.FreeFrom);
  if (A.Brain.TakeSeenShow())
  {
   // ALIEN-GOALS-20261124 (review): it showed itself and the player saw it: tonight's glimpse at this place is spent, for the others
   // and the town peek (an unseen show spends nothing; the brain's own flag, so a reused or restored slot never fakes one)
   bMayShow=false;
   if (bTownShow && M->Freeform && M->Freeform->IndoorDread) M->Freeform->IndoorDread->NoteTownGlimpse(ShowNightNow); else ShowNight=ShowNightNow;
   UE_LOG(LogTemp,Display,TEXT("S47: Roswell %d shows itself at its cover and is seen, %.1f m from the player (night %d, %s)"),A.Id,FVector::Dist(A.Brain.Pos,Feet),ShowNightNow,bTownShow?TEXT("the town's glimpse tonight"):TEXT("its glimpse tonight"));
  }
  if (A.Brain.Freezes!=A.LoggedFreezes)
  {
   A.LoggedFreezes=A.Brain.Freezes;
   UE_LOG(LogTemp,Display,TEXT("S47: Roswell %d stare: ambush/freeze (night %d, %s, %.1f m), not flee"),A.Id,StareNight,FS47RoswellBrain::ModeName(A.Brain.Mode),FVector::Dist(A.Brain.Pos,Feet));
  }
  if (A.Brain.Unsticks!=A.LoggedUnsticks || A.Brain.TurnBacks!=A.LoggedTurnBacks)
  {
   // PLAY-31-19: the doorway, as it happened (the log is the proof the play test asks for)
   UE_LOG(LogTemp,Display,TEXT("S47: Roswell %d doorway: %s at %s (%s, %.1f m from the player)%s"),A.Id,
    A.Brain.Unsticks!=A.LoggedUnsticks?TEXT("a door shut on it, out of the doorway"):TEXT("refused three times at a doorway, it turns back"),
    *A.Brain.Pos.ToCompactString(),FS47RoswellBrain::StateName(A.Brain.State),FVector::Dist(A.Brain.Pos,Feet),
    A.StepWhy.IsEmpty()?TEXT(""):*(TEXT("; its last refused step: ")+A.StepWhy));
   A.StepWhy.Reset();
   A.LoggedUnsticks=A.Brain.Unsticks; A.LoggedTurnBacks=A.Brain.TurnBacks;
  }
  A.Root->SetWorldLocation(S47Three::ToUE(A.Brain.Pos));
  A.Root->SetWorldRotation(FRotationMatrix::MakeFromX(S47Three::DirToUE(FVector(FMath::Sin(A.Brain.Yaw),0,FMath::Cos(A.Brain.Yaw)))).Rotator());
  FS47RoswellPose Pose; Pose.bHeld=Held; Pose.SpeedMps=A.Brain.Velocity.Size();
  Pose.DistanceTravelled=A.Brain.DistanceTravelled; Pose.Crouch=A.Brain.Crouch;
  Pose.HeadYaw=-FMath::Clamp(FMath::UnwindRadians(A.Brain.HeadYaw-A.Brain.Yaw),-.65,.65);
  Pose.HeadPitch=FMath::Clamp(FMath::Atan2(A.Brain.LookTarget.Y-A.Brain.Eye().Y,
   FVector2D::Distance(FVector2D(A.Brain.LookTarget.X,A.Brain.LookTarget.Z),FVector2D(A.Brain.Pos.X,A.Brain.Pos.Z))),-.35,.35);
  using E=FS47RoswellBrain::EState;
  Pose.Mode=A.Brain.State==E::Contact?ES47RoswellMotion::Grab:
   Pose.SpeedMps>1.6?ES47RoswellMotion::Run:Pose.SpeedMps>.03?(Pose.Crouch>.2||A.Brain.State==E::Stalk||A.Brain.State==E::Search?ES47RoswellMotion::Stalk:ES47RoswellMotion::Walk):
   A.Brain.State==E::Peek?ES47RoswellMotion::Peek:A.Brain.State==E::Listen?ES47RoswellMotion::Listen:ES47RoswellMotion::Idle;
  // A lamp on it, and it stands: it cowers. Told to back away it goes back on its steps instead.
  if (In.HoldLook.IsSet() && !In.bHoldHeard && Pose.SpeedMps<=.03) Pose.Act=ES47Clip::Afraid;
  // PLAY-31-19: just out of a door that shut on it, it cowers there a moment, plainly (the player sees what the door did)
  const bool bDoorCower=A.Brain.Flinching() && Pose.SpeedMps<=.03;
  if (bDoorCower) Pose.Act=ES47Clip::Afraid;
  // ROSWELL-SNEAK-20261106-09 (S47SneakFear): afraid, the body low and drawn in, a flinch and a freeze at a fright, and its head round to
  // a fresh sound where it heard it (its own heard clue, never where the player is), wider than it looks about otherwise. Running,
  // seizing and leaving as before. The doorway comes first (PLAY-31-19): while it gets out of a door that shut on it and while it
  // cowers by it, the door's pose is shown and none of this; it is for its own going about.
  if (A.Brain.Fearful() && A.Brain.State!=E::Flee && A.Brain.State!=E::Contact && !A.Brain.Freeing() && !bDoorCower)
  {
   Pose.Fear=1.; Pose.bFreeze=A.Brain.FearHold>0;
   // the flinch with s47.alien.SneakFearStartle, the head with s47.alien.SneakFearLook, each on its own
   if (A.Brain.bFearStartle) { Pose.StartleAge=A.Brain.StartleAge; Pose.bStartleLamp=A.Brain.bStartleLamp; }
   if (S47SneakFear::Look() && !A.Brain.bStartleLamp && A.Brain.StartleAge<2.5)
   {
    const FVector Ear=A.Brain.Eye();
    const double ToSound=FMath::Atan2(A.Brain.StartleAt.X-Ear.X,A.Brain.StartleAt.Z-Ear.Z);
    Pose.HeadYaw=-FMath::Clamp(FMath::UnwindRadians(ToSound-A.Brain.Yaw),-1.,1.);
    Pose.bSnapLook=A.Brain.StartleAge<.6;
   }
  }
  const auto Contact=A.Motion.Apply(*A.Body,Pose,Dt);
  A.Contacts+=(Contact.bLeft?1:0)+(Contact.bRight?1:0);
  FS47RoswellFoley Surface; Surface.bHeld=Held; Surface.bRoof=A.bRoof; Surface.bMetal=false;
  Surface.Crouch=A.Brain.Crouch; Surface.bOccluded=!P->World.ClearSight(Input.Cam.Pos,A.Brain.Pos+FVector(0,.1,0));
  A.Foley.Step(M->Audio,Contact,Surface);
  if (P->bDev && A.Brain.bContact)
  {
   // PLAY-1127-B (6): developer text is for the log unless this is a developer run
   if (M->UI && (!S47TextFixOn() || (M->Flow && M->Flow->bDevRun))) M->UI->Toast(TEXT("Roswell test: caught you. Move away, change behaviour or clear the group in F10."),3);
   else UE_LOG(LogTemp,Display,TEXT("S47: Roswell test: caught you"));
  }
  // VISIT-SHAPE-20261117 (Tom's d98 night 3: a released watcher ran round the yard in plain sight and never went): a shy one whose
  // time is spent, and a shaped visit's body that has run from the player or outstayed VisitMax, leaves (FS47RoswellBrain::Leave),
  // and is taken away once off the player's screen, not only once out of every line of sight (an open yard has no such place).
  if (!Held)
  {
   // PHOTO-SNEAK-20261130: seen while drawn (its second look's due), and low and dark its time out here runs at half pace (s47.sneak.Stare)
   A.bWasSeen|=A.Brain.bPlayerSeesMe && A.Body && A.Body->Rendered();
   if (A.bNatural && !A.Leave.bLeaving) A.Life-=FMath::Min(Dt,.25)*LifePace(S47Sneak::StareOn() && S47Sneak::LowAndDark(M->Player->Sneak(),Input.bFlashlight));
   const bool bShapedBody=!A.bNatural && P->bControlled && P->bShaped && A.Brain.Mode==FS47RoswellBrain::EMode::Curious;
   const bool bBegin=(A.bNatural && A.Life<=0) || S47VisitShape::ShouldLeave(bShapedBody,A.Brain.State==FS47RoswellBrain::EState::Flee,A.Brain.Age);
   bool bClear=false,bOnScreen=false;
   if (A.Leave.bLeaving) { bClear=P->World.ClearSight(Input.Cam.Pos,A.Brain.Eye()); bOnScreen=S47VisitShape::OnScreen(Input.Cam.Pos,Input.Cam.Forward,A.Brain.Eye(),bClear); }
   switch (S47VisitShape::Step(A.Leave,bBegin,bOnScreen,bClear,FMath::Min(Dt,.25)))
   {
    case S47VisitShape::EStep::Began:
    {
     // ALIEN-AI-CONTRACT-20261122: away from what it knows (where it last saw, heard or was told of the player, else from what it
     // faced), not from where the player is; s47.alien.Contract 0: from the player's true feet, as before.
     const bool bContract=S47Observe::Contract();
     if (bContract) A.Brain.Leave(); else A.Brain.Leave(Feet);
     UE_LOG(LogTemp,Display,TEXT("S47: Roswell %d leaves (%s, %.0f s, %.1f m), from %s"),A.Id,A.bNatural?TEXT("its time spent"):A.Brain.Age<S47VisitShape::VisitMax?TEXT("it ran"):TEXT("the visit's time up"),A.Brain.Age,FVector::Dist(A.Brain.Pos,Feet),
      !bContract?TEXT("the player's feet (old read)"):A.Brain.bHasPlayerMemory?S47Observe::FromName(A.Brain.KnownBy):TEXT("what it faced (it knew nothing)"));
     break;
    }
    case S47VisitShape::EStep::Gone:
    {
     UE_LOG(LogTemp,Display,TEXT("S47: Roswell %d gone (%s, %.0f s leaving)"),A.Id,!bOnScreen?(bClear?TEXT("off the screen"):TEXT("behind cover")):TEXT("leaving too long"),A.Leave.Age);
     // PHOTO-SNEAK-20261130 (4, s47.photo.SecondLook): a shy one that was seen comes back once a night, soon, at another place (its
     // group's own rules for a natural one still ask: one out at a time, at most eight, the night's curve)
     const int32 BackNight=FS47FreeformSession::NightOf(Input.Clock);
     if (A.bNatural && A.bWasSeen && FS47Glimpses::SecondLookFree(BackNight) && FS47Glimpses::SecondLook() && !P->bDev && !P->bControlled)
     {
      FS47Glimpses::SpendSecondLook(BackNight); P->Wait=FS47Glimpses::WaitAfter(true,false,true,FMath::FRand(),P->Wait);
      P->BackAvoid.Reset(); P->BackAvoid.Add(A.StartAt); P->BackAvoid.Add(A.Brain.Pos);
      UE_LOG(LogTemp,Display,TEXT("S47: Roswell %d was seen: a second look in %.0f s, away from where it was"),A.Id,P->Wait);
     }
     P->Hide(A);
     break;
    }
    default:
     if (!A.Leave.bLeaving && !A.bNatural && A.Brain.bStandDone) P->Hide(A);
     break;
   }
  }
 }
 if (P->bDev && !P->Actors.ContainsByPredicate([](const auto& A){return A->bActive;})) P->bDev=false;
}
TArray<FS47RoswellGroup::FView> FS47RoswellGroup::Views() const
{
 TArray<FView> Out;
 for (const auto& A:P->Actors) if (A->bActive)
  Out.Add({A->Id,A->Brain.Mode,A->Brain.State,A->Brain.Pos,A->Brain.Eye(),A->Brain.DistanceTravelled,A->Brain.Age,
   A->Brain.Velocity.Size(),A->Brain.Crouch,A->bRoof,A->Body && A->Body->Rendered(),A->Contacts,A->Foley.Played(),
   A->Brain.LastKnownPlayer,A->Brain.bHasPlayerMemory,A->Brain.GaveUps,A->Brain.bSeesPlayer});
 return Out;
}

S47J::FObj FS47RoswellGroup::Save() const
{
 if(P->PendingRestore)return S47J::Clone(P->PendingRestore);
 auto O=S47J::New();S47J::Set(O,TEXT("v"),1);S47J::Set(O,TEXT("scene"),P->Scene);S47J::Set(O,TEXT("serial"),P->Serial);S47J::Set(O,TEXT("controlled"),P->bControlled);S47J::Set(O,TEXT("shaped"),P->bShaped);S47J::Set(O,TEXT("nightCount"),NightCount);if(ShowNight>0)S47J::Set(O,TEXT("showNight"),ShowNight);
 TArray<TSharedPtr<FJsonValue>> A;
 for(const auto& I:P->Actors)if(I->bActive)
 {auto R=S47J::New();S47J::Set(R,TEXT("id"),I->Id);S47J::Set(R,TEXT("roof"),I->bRoof);S47J::Set(R,TEXT("natural"),I->bNatural);S47J::Set(R,TEXT("life"),I->Life);S47J::Set(R,TEXT("brain"),I->Brain.Save());A.Add(MakeShared<FJsonValueObject>(R));}
 O->SetArrayField(TEXT("individuals"),A);return O;
}
bool FS47RoswellGroup::Restore(const S47J::FObj& Saved)
{
 Clear();if(!Saved||S47J::Num(Saved,TEXT("v"))!=1)return false;
 P->Scene=S47J::Str(Saved,TEXT("scene"));P->Serial=S47J::Int(Saved,TEXT("serial"));P->bControlled=S47J::Bool(Saved,TEXT("controlled"));P->bShaped=S47J::Bool(Saved,TEXT("shaped"));NightCount=S47J::Int(Saved,TEXT("nightCount"));ShowNight=FMath::Max(0,S47J::Int(Saved,TEXT("showNight")));
 const auto Items=S47J::Arr(Saved,TEXT("individuals"));if(Items.Num()>6)return false;
 if(P->bControlled && P->M && P->M->Web && P->M->Web->Area()!=P->Scene)
 {P->PendingRestore=S47J::Clone(Saved);return true;}
 for(const auto& Value:Items)
 {
  auto R=Value->AsObject();FS47RoswellBrain Brain;if(!Brain.Restore(S47J::Obj(R,TEXT("brain"))))continue;
  if(!P->World.IsStandable(Brain.Pos))continue;
  auto* I=P->Slot();if(!I)break;I->Id=S47J::Int(R,TEXT("id"));I->bActive=true;I->LoggedUnsticks=I->LoggedTurnBacks=I->LoggedDoorReplans=0;I->bRoof=S47J::Bool(R,TEXT("roof"));I->bNatural=S47J::Bool(R,TEXT("natural"));I->Life=FMath::Clamp(S47J::Num(R,TEXT("life")),0.,180.);I->Brain=MoveTemp(Brain);I->Refresh=0;I->Motion.Reset();I->Foley.Reset();
  if(I->Root.IsValid())I->Root->SetWorldLocation(S47Three::ToUE(I->Brain.Pos));
 }
 P->IgnoreBodies();return true;
}
void FS47RoswellGroup::SetShaped(bool bOn){P->bShaped=bOn&&P->bControlled;}
bool FS47RoswellGroup::RestorePending() const{return P->PendingRestore.IsValid();}
void FS47RoswellGroup::ReleaseControlled()
{
 P->bControlled=false; P->bShaped=false;
 for(auto& I:P->Actors)if(I->bActive){I->bNatural=true;I->Life=0;I->Brain.SetMode(FS47RoswellBrain::EMode::Curious);}
}

UPrimitiveComponent* FS47RoswellGroup::PhotoBody(int32 Id)const
{
 for(const auto& A:P->Actors)if(A->bActive&&A->Id==Id&&A->Body&&A->Body->Rendered())return A->Body->Mesh.Get();
 return nullptr;
}

FS47RoswellGroup::FDoorProbe FS47RoswellGroup::TestProbe(int32 Id) const
{
 FDoorProbe Out;
 for(const auto& A:P->Actors)if(A->bActive&&A->Id==Id)
 {
  const FS47RoswellBrain& B=A->Brain;
  Out.bFound=true;Out.Pos=B.Pos;Out.bFreeing=B.Freeing();Out.bFlinching=B.Flinching();Out.bAtGoal=B.bAtGoal;
  Out.bStandable=P->World.IsStandable(B.Pos);
  Out.Unsticks=B.Unsticks;Out.TurnBacks=B.TurnBacks;Out.ErrandPlans=B.ErrandPlans;Out.DoorReplans=B.DoorReplans;Out.RouteLeft=B.RouteLeft();Out.StepWhy=A->StepWhy;
  break;
 }
 return Out;
}
bool FS47RoswellGroup::TestErrand(int32 Id,const TOptional<FVector>& To,double Speed)
{
 for(auto& A:P->Actors)if(A->bActive&&A->Id==Id)
 {
  A->Brain.Errand=To;A->Brain.ErrandSpeed=FMath::Clamp(Speed,.2,2.8);
  return true;
 }
 return false;
}
TOptional<FVector> FS47RoswellGroup::TestPlace(const FVector& Near) const
{
 const TOptional<double> Y=P->World.Floor(Near);
 if(!Y.IsSet())return {};
 const FVector At(Near.X,Y.GetValue(),Near.Z);
 if(!P->World.IsStandable(At))return {};
 return At;
}
FString FS47RoswellGroup::TestWhy(int32 Id,const FVector& To) const
{
 const FImpl::FIndividual* Found=nullptr;
 for(const auto& A:P->Actors)if(A->bActive&&A->Id==Id)Found=A.Get();
 if(!Found)return TEXT("no such body");
 const FVector From=Found->Brain.Pos;
 const TCHAR* FromWhy=P->World.StandWhy(From);const TCHAR* ToWhy=P->World.StandWhy(To);
 FString Out=FString::Printf(TEXT("from %s (%s) to %s (%s)"),*From.ToCompactString(),FromWhy?FromWhy:TEXT("may stand"),*To.ToCompactString(),ToWhy?ToWhy:TEXT("may stand"));
 const TArray<FVector> Route=P->World.Path(From,To);
 Out+=FString::Printf(TEXT("; path %s by %s, %d points, shared: %s"),P->World.LastPathOutcome(),P->World.LastPathMethod(),Route.Num(),*P->World.LastPathShared());
 if(Route.IsEmpty())return Out;
 if(FVector::Dist(Route.Last(),To)>.15)Out+=FString::Printf(TEXT("; ends %.2f m from the goal"),FVector::Dist(Route.Last(),To));
 FVector Leg=From;
 for(int32 I=0;I<Route.Num();++I)
 {
  const FVector& Q=Route[I];
  if(const TCHAR* Why=P->World.StandWhy(Q)){Out+=FString::Printf(TEXT("; point %d at %s refused: %s"),I,*Q.ToCompactString(),Why);return Out;}
  if(!P->World.MoveAllowed(Leg,Q)){Out+=FString::Printf(TEXT("; leg %d %s to %s refused by MoveAllowed (%s)"),I,*Leg.ToCompactString(),*Q.ToCompactString(),*P->World.MoveWhy());return Out;}
  Leg=Q;
 }
 return Out+TEXT("; every leg proved (Plan would take it)");
}
bool FS47RoswellGroup::TestWalk(const FVector& From,const FVector& To) const
{
 return P->World.MoveAllowed(From,To);
}
FString FS47RoswellGroup::TestWalkWhy(const FVector& From,const FVector& To) const
{
 if(P->World.MoveAllowed(From,To))return TEXT("a straight walk it may take");
 const FString Move=P->World.MoveWhy(); // (SARO-RAMP-20261126: MoveAllowed's own refusal, before StandWhy's queries)
 const TCHAR* A=P->World.StandWhy(From);const TCHAR* B=P->World.StandWhy(To);
 return FString::Printf(TEXT("refused (%s; from: %s; to: %s; last hit: %s)"),*Move,A?A:TEXT("may stand"),B?B:TEXT("may stand"),*P->World.StandHit());
}
void FS47RoswellGroup::TestIgnoreNow() { P->IgnoreBodies(); }
FString FS47RoswellGroup::TestFloorScan(const FVector2D& Centre,const FVector2D& Axis,double HalfAlong,double HalfAcross,double Y) const { return P->World.FloorScan(Centre,Axis,HalfAlong,HalfAcross,Y); }

bool FS47RoswellGroup::ShouldRefreshDoorBoxes(bool bPass3On,bool bWebLoaded,bool bSameWeb,const FString& CachedArea,const FString& CurrentArea,bool bAnyStaleBox)
{
 if (!bPass3On || !bWebLoaded || CurrentArea.IsEmpty()) return false;
 return !bSameWeb || CachedArea!=CurrentArea || bAnyStaleBox;
}

void FS47RoswellGroup::DiffDoorStates(const TMap<FString,bool>& DoorsNow,const TMap<FString,FBox2D>& BoxesNow,const TMap<FString,bool>& LastDoors,bool bSameScene,TArray<TPair<FBox2D,bool>>& OutChanges)
{
 OutChanges.Reset();
 if (!bSameScene) return;
 for (const TPair<FString,bool>& Door:DoorsNow)
 {
  const bool* Was=LastDoors.Find(Door.Key);
  if (!Was || *Was==Door.Value) continue;
  if (const FBox2D* Box=BoxesNow.Find(Door.Key); Box && Box->bIsValid) OutChanges.Add(TPair<FBox2D,bool>(*Box,Door.Value));
 }
}

bool FS47RoswellGroup::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool bGood,const FString& What)
 {
  bOk&=bGood;
  Lines.Add(FString::Printf(TEXT("%s roswellGroup: %s"),bGood?TEXT("ok"):TEXT("FAIL"),*What));
 };
 // PLAY-31-19 (DoorPass3): DoorBoxArea must never latch before Web is loaded or on an empty area, must refresh on area/web change or stale boxes, and stay cached otherwise.
 {
  const FString Empty, Saro(TEXT("saro")), Town(TEXT("town"));
  Check(!ShouldRefreshDoorBoxes(true,false,true,Empty,Saro,false)
   && !ShouldRefreshDoorBoxes(true,true,true,Empty,Empty,false)
   && !ShouldRefreshDoorBoxes(false,true,true,Empty,Saro,false)
   && ShouldRefreshDoorBoxes(true,true,true,Empty,Saro,false)
   && !ShouldRefreshDoorBoxes(true,true,true,Saro,Saro,false)
   && ShouldRefreshDoorBoxes(true,true,false,Saro,Saro,false)
   && ShouldRefreshDoorBoxes(true,true,true,Saro,Town,false)
   && ShouldRefreshDoorBoxes(true,true,true,Saro,Saro,true),
   TEXT("PLAY-31-19: DoorBoxArea waits for a loaded area, caches once per web/area, and refreshes on area/web change or stale pick boxes"));
 }
 // PLAY-31-19 & ALIEN-AI-20261120 (DoorPass2): diffing tracks both web doors and East Wing lock colliders, drops active crossing routes on close, and wakes waiting bodies on open.
 {
  TMap<FString,FBox2D> Boxes;
  Boxes.Add(TEXT("south"),FBox2D(FVector2D(-2.9,3.5),FVector2D(-1.9,5.5)));
  Boxes.Add(TEXT("eastwing:lock-personnel"),FBox2D(FVector2D(21.3,5.25),FVector2D(22.4,5.5)));
  Boxes.Add(TEXT("eastwing:lock-service"),FBox2D(FVector2D(38.35,1.2),FVector2D(38.6,2.3)));
  TMap<FString,bool> Frame0; Frame0.Add(TEXT("south"),true); Frame0.Add(TEXT("eastwing:lock-personnel"),true); Frame0.Add(TEXT("eastwing:lock-service"),true);
  TMap<FString,bool> Last;
  TArray<TPair<FBox2D,bool>> Changes;
  DiffDoorStates(Frame0,Boxes,Last,false,Changes);
  Check(Changes.IsEmpty(),TEXT("DoorPass2: scene entry records baseline without spurious door changes"));
  Last=Frame0;
  TMap<FString,bool> Frame1=Frame0; Frame1[TEXT("eastwing:lock-personnel")]=false;
  DiffDoorStates(Frame1,Boxes,Last,true,Changes);
  Check(Changes.Num()==1 && !Changes[0].Value && Changes[0].Key.Equals(Boxes[TEXT("eastwing:lock-personnel")]),
   TEXT("ALIEN-AI-20261120: closing East Wing personnel door emits its doorway box as shut"));
  FS47RoswellBrain Outbound; Outbound.Start(FS47RoswellBrain::EMode::Curious,FVector(21.85,0,2.0),0,91);
  Outbound.bDoorPass2=true; Outbound.bFreeDoorways=true; Outbound.Errand=FVector(21.85,0,8.0); Outbound.bAtGoal=false;
  FS47RoswellBrain::FWorld W;
  W.CanStand=[](const FVector&){return true;};
  W.CanMove=[](const FVector&,const FVector&){return true;};
  W.GroundedStep=[](const FVector&,const FVector& To)->TOptional<FVector>{return To;};
  W.FindPath=[](const FVector&,const FVector& To){return TArray<FVector>{FVector(21.85,0,5.375),To};};
  W.Sight=[](const FVector&,const FVector&){return false;};
  FS47RoswellBrain::FInput Nobody; Nobody.bPlayerValid=false;
  Outbound.Tick(.05,Nobody,W);
  const bool bHadRoute=Outbound.RouteLeft()==2;
  for (const TPair<FBox2D,bool>& Ch:Changes) Outbound.DoorChanged(Ch.Key,Ch.Value);
  const bool bDroppedOnClose=bHadRoute && Outbound.RouteLeft()==0 && Outbound.DoorReplans==1;
  // Re-opening wakes a waiting body whose RepathAt was deferred.
  Last=Frame1;
  TMap<FString,bool> Frame2=Frame1; Frame2[TEXT("eastwing:lock-personnel")]=true;
  DiffDoorStates(Frame2,Boxes,Last,true,Changes);
  FS47RoswellBrain Waiting; Waiting.Start(FS47RoswellBrain::EMode::Curious,FVector(21.85,0,8.0),0,92);
  Waiting.bDoorPass2=true; Waiting.bAtGoal=false;
  W.FindPath=[](const FVector&,const FVector&){return TArray<FVector>();};
  Waiting.Errand=FVector(21.85,0,2.0);
  Waiting.Tick(.05,Nobody,W);
  for (const TPair<FBox2D,bool>& Ch:Changes) Waiting.DoorChanged(Ch.Key,Ch.Value);
  Check(bDroppedOnClose && Changes.Num()==1 && Changes[0].Value && Waiting.DoorReplans==1,
   TEXT("PLAY-31-19 & ALIEN-AI-20261120: East Wing door close drops crossing route immediately and reopen wakes waiting body"));
 }
 return bOk;
}
