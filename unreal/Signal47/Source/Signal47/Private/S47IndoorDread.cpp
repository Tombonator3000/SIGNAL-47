#include "S47IndoorDread.h"
#include "S47AlienAgenda.h"
#include "S47EventPlaces.h"
#include "S47Rhythm.h"
#include "S47SaroMoved.h"
#include "S47TakenGlimpse.h"
#include "S47WindowWarn.h"
#include "S47NightOperator.h"
#include "S47PaleBody.h"
#include "Engine/SkeletalMesh.h"
#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47DoorVisit.h"
#include "S47FarmHouse.h"
#include "S47FarmSite.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Aftermath.h"
#include "S47FieldSamples.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Glance.h"
#include "S47HighwayUfo.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightTiers.h"
#include "S47WeekCurve.h"
#include "S47Seen.h"
#include "S47Sky.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Thoughts.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Materials/MaterialInterface.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "CoreGlobals.h"
#include "Engine/World.h"
#include "UObject/GarbageCollection.h"

namespace
{
 const TCHAR* const PeekAsset=S47KindBody::Roswell;
 constexpr double RiseSeconds=1.25,DuckSeconds=1.1,PeekMax=10;
 constexpr double PeekChance=.5,FloodChance=.4;
 constexpr int32 Bearings=36,Rings=7;
 // Crouched, the top of its head stands this high over its feet; raised, what looks over the sill.
 const double LowHead=S47Roswell::HeightM-S47Roswell::DuckM+.04,HighHead=S47Roswell::ProbeM;
 double PeekEase(double X){X=FMath::Clamp(X,0.,1.);return X*X*(3.-2.*X);}
 const FVector HouseFrame(-24,0,300); // The old house stands in the farm's part of the SARO area.
}

FS47IndoorDread::FS47IndoorDread(US47Main* Main):M(Main),DoorVisit(MakeShared<FS47DoorVisit>(Main,this)),MovedThings(MakeShared<FS47SaroMoved>(Main)),TakenGlimpse(MakeShared<FS47TakenGlimpse>(Main)),WindowWarn(MakeShared<FS47WindowWarn>(Main)),NightOperator(MakeShared<FS47NightOperator>(Main)){}

void FS47IndoorDread::ShowDoorBody(const FVector& Feet,double Yaw,bool bWalk,double Clock,ES47Clip Act)
{
 if(!BuildBody())return;
 auto* R=Root.Get();if(!R||!Body.Ready())return;
 R->SetWorldLocation(S47Three::ToUE(Feet));
 R->SetWorldRotation(FRotationMatrix::MakeFromX(S47Three::DirToUE(FVector(FMath::Sin(Yaw),0,FMath::Cos(Yaw)))).Rotator());
 // Tom's Pale One at the door if this build has it, tall enough that the lintel may hide its face.
 if(!bDoorPaleTried)
 {
  bDoorPaleTried=true;
  if(LoadObject<USkeletalMesh>(nullptr,S47KindBody::Pale,nullptr,LOAD_NoWarn|LOAD_Quiet))DoorPale.Build(M->Web.Get(),R,TEXT("S47DoorPaleBody"),S47KindBody::Pale);
 }
 if(DoorPale.Ready()&&DoorPale.Clips)
 {
  Body.Peek(false,1,0,0);
  FS47ClipPose Pose;Pose.Clock=Clock;Pose.HeadYaw=bWalk||Act<ES47Clip::Num?0.:.2*FMath::Sin(Clock*.85);Pose.Act=bWalk?ES47Clip::Num:Act;
  DoorPale.PlayClips(Pose);
  return;
 }
 if(bWalk)Body.Apply(true,0,.9,Clock*6.,Clock,false,false);
 else Body.Peek(true,1.,.2*FMath::Sin(Clock*.85),Clock);
}

void FS47IndoorDread::HideDoorBody()
{
 if(Body.Ready())Body.Peek(false,1,0,0);
 if(DoorPale.Clips){FS47ClipPose Gone;Gone.bVisible=false;DoorPale.PlayClips(Gone);}
}

bool FS47IndoorDread::DoorBodyRendered() const{return DoorPale.Clips?DoorPale.Rendered():Body.Ready()&&Body.Rendered();}

void FS47IndoorDread::Begin(const S47J::FObj& Saved)
{
 Stop();
 PeekRollDay=S47J::Int(Saved,TEXT("peekRollDay"));PeekCount=S47J::Int(Saved,TEXT("peeks"));
 InsideFor=FloodFor=0;bDevWanted=false;ProbeAt=SearchRings=EmptyRings=EmptyRun=0;bSearchStopped=false;Best=FCandidate();
 // A night's draw that has not come yet still comes after Continue, after a little while indoors.
 bPeekTonight=S47J::Bool(Saved,TEXT("peekTonight"));PeekWait=bPeekTonight?20:0;
 FloodArea.Empty();FloodTitle.Empty();FloodAt=FVector::ZeroVector;FloodClock=0;FloodWho=FloodRollDay=FloodCount=0;
 const S47J::FObj Room=S47J::Obj(Saved,TEXT("floodRoom"));
 const TArray<double> At=S47J::Nums(Room,TEXT("at"));
 if(Room.IsValid()&&At.Num()==3&&!S47J::Str(Room,TEXT("area")).IsEmpty())
 {
  FloodArea=S47J::Str(Room,TEXT("area"));FloodTitle=S47J::Str(Room,TEXT("title"));FloodAt=FVector(At[0],At[1],At[2]);
  FloodClock=S47J::Num(Room,TEXT("clock"));FloodWho=FMath::Clamp(S47J::Int(Room,TEXT("who")),0,2);
  FloodRollDay=S47J::Int(Room,TEXT("rollDay"));FloodCount=S47J::Int(Room,TEXT("count"));
 }
 if(M)Sight.Init(M);
 DoorVisit->Begin(S47J::Obj(Saved,TEXT("door")));
 MovedThings->Begin(S47J::Obj(Saved,TEXT("moved")));TakenGlimpse->Begin(S47J::Obj(Saved,TEXT("glimpse"))); // HORROR-IDEAS-20261106-11, -10
 WindowWarn->Begin(S47J::Obj(Saved,TEXT("windowWarn"))); // FELT-WEEK1-REST-20261114 (7)
 NightOperator->Begin(S47J::Obj(Saved,TEXT("nightOp"))); // FELT-0212 slice A (an older save: none)
 ScreenTallNight=S47J::Int(Saved,TEXT("screenTallNight"));bScreenTallDev=bWasAtScreen=false;ScreenSitFor=ScreenSitWait=0;
 // ROSWELL-TOWNPEEK-20261124: the night the last town peek came (a save from before it has none: 0, never yet)
 HairNight=FMath::Max(0,S47J::Int(Saved,TEXT("hairNight")));TownPeekNight=FMath::Max(0,S47J::Int(Saved,TEXT("townPeekNight")));TownWant.Empty();TownWhy.Empty();TownDevWhy.Empty();TownFails.Empty();TownAt.Reset();TownNearFor=TownRetry=TownWantLeft=TownHold=TownLook=0;TownTries=0;TownOrder.Reset();TownNext=0;TownWhyCode=255;
}

void FS47IndoorDread::Stop()
{
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed);
 DoorVisit->Stop();
 MovedThings->Stop();TakenGlimpse->Stop(); // HORROR-IDEAS-20261106-11, -10
 if(bLive&&Scene.Get()==M->Web.Get()&&Body.Ready())Body.Peek(false,1,0,0);
 if(bLive)WindowWarn->Stop(); // FELT-WEEK1-REST-20261114 (7)
 NightOperator->Stop(); // FELT-0212 slice A (puts back any light it has out)
 if(bLive)HideScreenTall(TEXT("the night stopped"));else bScreenTall=false;
 Stage=EStage::None;T=Noticed=0;Withdraw=-1;ExposureNow=0;
 bTownPeek=false;bTownInside=false;TownSpotId.Empty();TownPlace=S47TownPeek::EPlace::Num;TownWant.Empty();TownOrder.Reset();TownNext=0;TownFails.Empty();TownDevWhy.Empty();
}

S47J::FObj FS47IndoorDread::Save() const
{
 const auto O=S47J::New();
 if(const auto Visit=DoorVisit->Save();Visit->Values.Num()>0)S47J::Set(O,TEXT("door"),Visit);
 if(const auto Mv=MovedThings->Save();Mv->Values.Num()>0)S47J::Set(O,TEXT("moved"),Mv); // HORROR-IDEAS-20261106-11
 if(const auto Owed=TakenGlimpse->Save();Owed->Values.Num()>0)S47J::Set(O,TEXT("glimpse"),Owed); // HORROR-IDEAS-20261106-10
 if(const auto Warned=WindowWarn->Save();Warned->Values.Num()>0)S47J::Set(O,TEXT("windowWarn"),Warned); // FELT-WEEK1-REST-20261114 (7)
 if(const auto Op=NightOperator->Save();Op->Values.Num()>0)S47J::Set(O,TEXT("nightOp"),Op); // FELT-0212 slice A
 if(PeekRollDay>0)S47J::Set(O,TEXT("peekRollDay"),PeekRollDay);
 if(PeekCount>0)S47J::Set(O,TEXT("peeks"),PeekCount);
 if(bPeekTonight)S47J::Set(O,TEXT("peekTonight"),true);
 if(ScreenTallNight>0)S47J::Set(O,TEXT("screenTallNight"),ScreenTallNight);
 if(TownPeekNight>0)S47J::Set(O,TEXT("townPeekNight"),TownPeekNight); // ROSWELL-TOWNPEEK-20261124
 if(HairNight>0)S47J::Set(O,TEXT("hairNight"),HairNight); // N-88
 if(!FloodArea.IsEmpty())
 {
  const auto R=S47J::New();
  S47J::Set(R,TEXT("area"),FloodArea);S47J::Set(R,TEXT("title"),FloodTitle);S47J::Set(R,TEXT("at"),TArray<double>{FloodAt.X,FloodAt.Y,FloodAt.Z});
  S47J::Set(R,TEXT("clock"),FloodClock);S47J::Set(R,TEXT("who"),FloodWho);S47J::Set(R,TEXT("rollDay"),FloodRollDay);S47J::Set(R,TEXT("count"),FloodCount);
  S47J::Set(O,TEXT("floodRoom"),R);
 }
 return O;
}

void FS47IndoorDread::AfterTaken()
{
 if(M&&M->Freeform&&!FloodArea.IsEmpty())FloodClock=M->Freeform->Clock();
 TakenGlimpse->Taken(); // HORROR-IDEAS-20261106-10
}

void FS47IndoorDread::SleptGlimpse(double Seconds){TakenGlimpse->Slept(Seconds);}
void FS47IndoorDread::Slept(double Seconds,bool bGlimpse)
{
 // N-91 (s47.body.Budget): the hair ranks above the glimpse in the body's budget, so it asks first (bGlimpse false: the caller asks the
 // glimpse later itself, after the thin sleep's words: SleptGlimpse)
 const bool bBudget=S47Body::BudgetOn();
 if(!bBudget)TakenGlimpse->Slept(Seconds);
 MovedThings->Slept();
 // N-88 (s47.body.HairOut): the first real sleep on night +1 or +2 after a taking, in any bed: the hair is on the pillow, once per taking
 if(M&&M->Freeform&&M->Freeform->Aftermath&&M->Freeform->RulesLive())
 {
  FS47Aftermath& Af=*M->Freeform->Aftermath;
  const int32 TakenN=Af.TakenOn(),Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
  if(S47Samples::HairWakeDue(S47Samples::HairOn(),TakenN,Night,HairNight,Seconds))
  {
   // N-91: without room in this waking or tonight, the hair waits for the next sleep within its two nights; on the last it is there
   // without the words (it can still be taken and read at the bench: S47Samples::HairFresh is by the taking's clock)
   const bool bWait=S47Body::CanWait(S47Body::EBeat::Hair,TakenN,Night);
   const bool bSay=Af.BodyTell(S47Body::EBeat::Hair,M->Freeform->Clock(),true,bWait?TEXT("waits for the next sleep"):TEXT("told without words"));
   if(bSay||!bWait)
   {
    HairNight=TakenN;
    UE_LOG(LogTemp,Display,TEXT("S47: body: hair where the head lay (taken night %d)%s"),TakenN,bSay?TEXT(""):TEXT(", unsaid"));
    if(bSay)S47Thoughts::ThinkLine(M,S47Samples::HairWakeLine(),TEXT("hair"));
    M->RequestAutosave();
   }
  }
 }
 if(bBudget&&bGlimpse)TakenGlimpse->Slept(Seconds);
} // HORROR-IDEAS-20261106-10; -11: what a visit owed, laid while the player slept (S47SaroDisturbed)

void FS47IndoorDread::SurvivedFlood(const FVector& At,const FString& Area,int32 Who,const FString& Title)
{
 if(!M||!M->Freeform)return;
 const bool bSameRoom=Area==FloodArea&&FVector::Dist(At,FloodAt)<6;
 FloodArea=Area;FloodTitle=Title;FloodAt=At;FloodWho=FMath::Clamp(Who,0,2);FloodClock=M->Freeform->Clock();FloodFor=0;
 FloodCount=bSameRoom?FloodCount+1:1;
 UE_LOG(LogTemp,Display,TEXT("S47: flood room remembered in %s at %s, %d times"),*Area,*At.ToCompactString(),FloodCount);
 if(bSameRoom&&FloodCount>=2)
 {
  FString Note=FString::Printf(TEXT("%s, the same room as before. The light came back and I got out again. I don't know why it's always this room."),*Title);
  Note[0]=FChar::ToUpper(Note[0]);
  M->Freeform->RecordEvidence(FString::Printf(TEXT("flood-room-%d-%d"),M->Freeform->Day(),FloodCount),Note);
 }
 M->RequestAutosave();
}

TOptional<FVector> FS47IndoorDread::PeekEye() const
{
 if(Stage==EStage::None)return {};
 return BasePos+Cover*(1.-ExposureNow)+FVector(0,bWindow?LowHead+(HighHead-LowHead)*ExposureNow:HighHead,0);
}

FVector FS47IndoorDread::PeekHiddenHead() const{return BasePos+Cover+FVector(0,bWindow?LowHead:HighHead,0);}
FVector FS47IndoorDread::PeekRaisedHead() const{return BasePos+FVector(0,HighHead,0);}

bool FS47IndoorDread::PlayerInPeekPlace() const
{
 if(!M||!M->Web||!M->Player||!M->Freeform||!M->Freeform->Taken)return false;
 const FString Area=M->Web->Area();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 if(!M->Freeform->Taken->Indoors())return false;
 if(Area==TEXT("road")||Area==TEXT("diner"))return true;
 if(Area!=TEXT("saro"))return false;
 // Room 6 is Story's: Freeform never opens it. The motel here is whatever of it has a roof over the player.
 return InSaroBuilding()||S47FarmHouse::OnPad(Feet.X-HouseFrame.X,Feet.Z-HouseFrame.Z)||(M->World&&M->World->AtMotel(Feet));
}

bool FS47IndoorDread::InSaroBuilding() const
{
 if(!M||!M->Web||!M->Player||M->Web->Area()!=TEXT("saro")||M->Player->OnRoof())return false; // (LADDERS-20261126: the roof is outside)
 for(const TCHAR* Room:{TEXT("room.bounds"),TEXT("annex.zone.southDoor"),TEXT("annex.zone.corridor"),TEXT("annex.zone.recordsDoor"),TEXT("annex.zone.records")})
  if(M->Web->Rect(Room).Contains(M->Player->Pos))return true;
 return false;
}

bool FS47IndoorDread::Quiet() const
{
 if(!M||!M->Freeform||!M->Freeform->Active()||M->Freeform->Dead()||M->Freeform->InTutorial()||M->Freeform->Held())return false;
 if(M->Mode!=US47Main::EMode::Play||!M->World||M->World->bDriving||!M->Player||!M->Night||!M->Night->Glimpses)return false;
 if(M->HighwayUfo&&M->HighwayUfo->Busy())return false;
 if(M->Freeform->Director&&!M->Freeform->Director->ActiveEvent().IsEmpty())return false;
 if(M->Freeform->Taken&&M->Freeform->Taken->Busy())return false;
 if(M->Freeform->FarmSite&&M->Freeform->FarmSite->VisitHushed())return false;
 if(!M->Night->Glimpses->Individuals().IsEmpty())return false;
 return M->Life&&M->Life->Sky.IsValid()&&M->Life->Sky->DaylightGame<.1;
}

bool FS47IndoorDread::BuildBody()
{
 if(!M||!IsValid(M->Web.Get())||(bBodyFailed&&Scene.Get()==M->Web.Get()))return false;
 if(Scene.Get()!=M->Web.Get()){Scene=M->Web.Get();Root.Reset();Body=FS47TripoCreature();DoorPale=FS47TripoCreature();bDoorPaleTried=false;bBodyFailed=false;Sight.Init(M);}
 if(Body.Ready())return true;
 AS47Web* W=M->Web.Get();
 auto* R=NewObject<USceneComponent>(W,TEXT("S47PeekRoot"));
 W->AddInstanceComponent(R);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(W->GetRootComponent());R->RegisterComponent();
 Root=R;
 // No model in this build: nothing looks in. The rest of the night goes on.
 if(!Body.Build(W,R,TEXT("S47PeekBody"),PeekAsset)){bBodyFailed=true;UE_LOG(LogTemp,Display,TEXT("S47: peek: no Roswell model in this build"));return false;}
 return true;
}

TOptional<double> FS47IndoorDread::GroundUnder(double X,double Z,double FromY,double ToY) const
{
 if(!M||!M->Web||!M->Web->GetWorld())return {};
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PeekGround),true);
 if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(X,FromY,Z),S47Three::ToUE(X,ToY,Z),ECC_Visibility,Q)&&Hit.ImpactNormal.Z>=.68)
  return S47Three::ToThree(Hit.ImpactPoint).Y;
 return {};
}

// Outside a window: open sky over it, its crouched head behind the sill from here, its raised head over it from here,
// close behind whatever hides it. The feet may stand a little above the ground, on something: they can only be seen
// from outside, by which time it has gone.
bool FS47IndoorDread::TryWindow(const FS47Cam& Cam,const FVector& At,FCandidate& Out,bool bKnownWindow,const TCHAR** Why) const
{
 // PEEK-SPOTS-20261124: the last measure that refused it, for the town peek's log (the indoor search passes none)
 const auto Say=[Why](const TCHAR* W){if(Why)*Why=W;};
 auto* World=M->Web->GetWorld();
 const double Floor=M->Player->FloorY;
 const auto Ground=GroundUnder(At.X,At.Z,Cam.Pos.Y+.6,Floor-3);
 if(!Ground.IsSet()||Ground.GetValue()>Floor+.35||Ground.GetValue()<Floor-1.6){Say(TEXT("no ground near the floor's height under it"));return false;}
 if(!bKnownWindow)
 {
  FHitResult Roof;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PeekRoof),true);
  const FVector Over(At.X,Ground.GetValue()+1.4,At.Z);
  if(World->LineTraceSingleByChannel(Roof,S47Three::ToUE(Over),S47Three::ToUE(Over+FVector(0,9,0)),ECC_Visibility,Q))return false;
 }
 for(const double Lift:{0.,.2,.4})
 {
  const FVector Feet(At.X,Ground.GetValue()+Lift,At.Z);
  const FVector Low=Feet+FVector(0,LowHead,0),High=Feet+FVector(0,HighHead,0);
  if(Sight.ClearSight(Cam.Pos,Low)){Say(TEXT("its crouched head is seen over the sill"));continue;}
  if(Sight.ClearSight(Cam.Pos,Feet+FVector(0,.1,0))){Say(TEXT("its feet are seen"));continue;}
  if(!Sight.ClearSight(Cam.Pos,High)){Say(TEXT("its raised head is not seen over the sill (a high sill, or glass that stops sight)"));continue;}
  // Whatever hides it is close in front of it, and it is not standing in that wall.
  FHitResult Sill;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PeekSill),true);
  if(!World->LineTraceSingleByChannel(Sill,S47Three::ToUE(Cam.Pos),S47Three::ToUE(Low),ECC_Visibility,Q)){Say(TEXT("nothing in front of its crouched head"));continue;}
  const double Behind=FVector::Dist(S47Three::ToThree(Sill.ImpactPoint),Low);
  if(Behind<.45||Behind>2.2){Say(TEXT("what hides it is not 0.45 to 2.2 m in front of it"));continue;}
  Out.bFound=true;Out.bIsWindow=true;Out.Feet=Feet;Out.Cover=FVector::ZeroVector;
  return true;
 }
 return false;
}

// Round the edge of a door or a wall: it stands here in plain sight of the player, a step to the side it would not be,
// and the step between is clear. It leans out from there.
bool FS47IndoorDread::TryCorner(const FS47Cam& Cam,const FVector& At,FCandidate& Out) const
{
 const double Floor=M->Player->FloorY;
 const auto Ground=GroundUnder(At.X,At.Z,Floor+1.2,Floor-1);
 if(!Ground.IsSet()||FMath::Abs(Ground.GetValue()-Floor)>.3)return false;
 const FVector Feet(At.X,Ground.GetValue(),At.Z);
 if(!Sight.ClearSight(Cam.Pos,Feet+FVector(0,HighHead,0))||!Sight.ClearSight(Cam.Pos,Feet+FVector(0,.5,0)))return false;
 const FVector Along=FVector(Feet.X-Cam.Pos.X,0,Feet.Z-Cam.Pos.Z).GetSafeNormal();
 const FVector Side(-Along.Z,0,Along.X);
 for(const double Sign:{1.,-1.})
 {
  const FVector Aside=Feet+Side*(Sign*1.1);
  const auto AsideGround=GroundUnder(Aside.X,Aside.Z,Floor+1.2,Floor-1);
  if(!AsideGround.IsSet()||FMath::Abs(AsideGround.GetValue()-Floor)>.3)continue;
  const FVector Hid(Aside.X,AsideGround.GetValue(),Aside.Z);
  if(Sight.ClearSight(Cam.Pos,Hid+FVector(0,HighHead,0))||Sight.ClearSight(Cam.Pos,Hid+FVector(0,.5,0)))continue;
  if(!Sight.ClearSight(Feet+FVector(0,.7,0),Hid+FVector(0,.7,0)))continue;
  Out.bFound=true;Out.bIsWindow=false;Out.Feet=Feet;Out.Cover=Hid-Feet;
  return true;
 }
 return false;
}

void FS47IndoorDread::ScoreOf(const FS47Cam& Cam,FCandidate& C) const
{
 const FVector Head=C.Feet+FVector(0,HighHead,0);
 const FVector N=Cam.Project(Head);
 C.bInView=N.Z<1&&FMath::Abs(N.X)<.9&&FMath::Abs(N.Y)<.9;
 // At the edge of what they are looking at, best. Dead centre is a little too much of a gift.
 const double Dot=FVector::DotProduct(Cam.Forward,(Head-Cam.Pos).GetSafeNormal());
 C.Score=(C.bInView?1.:0.)+(C.bIsWindow?.3:0.)+(Dot>.985?-.5:0.)+FMath::FRand()*.2;
}

void FS47IndoorDread::SearchStep(const FS47Cam& Cam)
{
 // Close together: a sill hides a crouched head only from just behind it.
 static const double Steps[Rings]={2.2,2.8,3.4,4.2,5.2,6.5,8.};
 // In the station its own windows first, measured by the same rules as anywhere else.
 if(ProbeAt==0&&InSaroBuilding())for(const FVector2D& Spot:FS47Glimpses::SaroWindowSpots())
 {
  FCandidate C;
  if(TryWindow(Cam,FVector(Spot.X,Cam.Pos.Y,Spot.Y),C,true))
  {
   ScoreOf(Cam,C);C.Score+=.5;
   if(C.Score>Best.Score)Best=C;
  }
 }
 // A room in town: all along the outside of its own walls, however far the walls are. The Plaza is deep, and from the middle of
 // the house no ring below reaches its front, under the marquee, where the open-sky test would refuse it anyway.
 FString RoomId;
 if(ProbeAt==0&&M->Web&&(M->Web->Area()==TEXT("road")||M->Web->Area()==TEXT("diner"))&&S47CalicheAccess::RoomAt(FVector(Cam.Pos.X,M->Player->FloorY,Cam.Pos.Z),RoomId))
  for(const FVector& Spot:S47CalicheAccess::OutsideWalls(RoomId))
  {
   FCandidate C;
   if(TryWindow(Cam,FVector(Spot.X,Cam.Pos.Y,Spot.Z),C,true))
   {
    ScoreOf(Cam,C);C.Score+=.4;
    if(C.Score>Best.Score)Best=C;
   }
  }
 for(int32 N=0;N<10&&ProbeAt<Bearings*Rings;++N)
 {
  const int32 Index=ProbeAt++;
  const double A=2*UE_DOUBLE_PI*(Index%Bearings)/Bearings+(Index/Bearings)*.11;
  const double Reach=Steps[Index/Bearings];
  const FVector At(Cam.Pos.X+FMath::Cos(A)*Reach,Cam.Pos.Y,Cam.Pos.Z+FMath::Sin(A)*Reach);
  FCandidate C;
  if(TryWindow(Cam,At,C)||(Reach>=3&&TryCorner(Cam,At,C)))
  {
   ScoreOf(Cam,C);
   if(C.Score>Best.Score)Best=C;
  }
 }
}

bool FS47IndoorDread::StillHidden(const FS47Cam& Cam,const FCandidate& C) const
{
 const FVector Start=C.Feet+C.Cover;
 return !Sight.ClearSight(Cam.Pos,Start+FVector(0,C.bIsWindow?LowHead:HighHead,0));
}

void FS47IndoorDread::StartPeek(const FS47Cam& Cam,const FCandidate& C)
{
 if(!BuildBody())return;
 Stage=EStage::Up;PeekArea=M->Web->Area();BasePos=C.Feet;Cover=C.Cover;bWindow=C.bIsWindow;bSeen=bDuckSound=bGlanced=false;
 Facing=FMath::Atan2(Cam.Pos.X-BasePos.X,Cam.Pos.Z-BasePos.Z);T=Noticed=LeftAt=0;Withdraw=-1;ExposureNow=0;++PeekCount;
 Draw();
 S47Thoughts::Think(M,TEXT("peek")); // D46-5-20261110
 UE_LOG(LogTemp,Display,TEXT("S47: peek starts in %s, %s, %.1f m from the eyes, in view %d, at clock %.0f"),*PeekArea,bWindow?TEXT("window"):TEXT("corner"),FVector::Dist(Cam.Pos,BasePos),C.bInView,M->Freeform->Clock());
 // Which place on the list it was: the SARO building, the motel, a room in town, the old house.
 if(auto* Places=M->Freeform->EventPlaces.Get())
 {
  const FS47EventPlace* P=Places->Nearest(40,ES47PlaceTrait::Indoors);
  if(P)Places->Used(P->Id,TEXT("peek"));
  FS47EventPlaces::LogPick(TEXT("peek"),P,bWindow?TEXT("at a window"):TEXT("round a door"));
 }
 M->RequestAutosave();
}

void FS47IndoorDread::Draw()
{
 auto* R=Root.Get();if(!R||!Body.Ready())return;
 const double E=ExposureNow;
 R->SetWorldLocation(S47Three::ToUE(BasePos+Cover*(1.-E)));
 R->SetWorldRotation(FRotationMatrix::MakeFromX(S47Three::DirToUE(FVector(FMath::Sin(Facing),0,FMath::Cos(Facing)))).Rotator());
 const double HeadTurn=.2*FMath::Sin(T*.85);
 if(Stage==EStage::Leaving)Body.Apply(true,0,.9,T*6.,T,false,false);
 else if(bWindow||Cover.IsNearlyZero()||E>.995||E<.005)Body.Peek(true,bWindow?E:1.,HeadTurn,T);
 else Body.Apply(true,HeadTurn,.65,T*5.,T,false,true);
}

void FS47IndoorDread::EndPeek()
{
 // ROSWELL-TOWNPEEK-20261124: a town peek is the town's own (its rhythm row, if the file ever has one), its line names the place
 // The rest after it, for everything else: the town's own row if the file has one; else the indoor peek's, whose rest the rhythm honours
 // (FS47Rhythm::Ended, its "other" rest). Not its Began: that would take the night's danger slot and the indoor peek's night for a glimpse.
 if(M&&M->Rhythm)M->Rhythm->Ended(bTownPeek&&M->Rhythm->Data().Find(TEXT("town_peek"))?TEXT("town_peek"):TEXT("peek"));
 if(Body.Ready())Body.Peek(false,1,0,0);
 Stage=EStage::None;ExposureNow=0;Withdraw=-1;
 UE_LOG(LogTemp,Display,TEXT("S47: peek over, seen %d, after %.1f s%s%s"),bSeen,T,bTownPeek?TEXT(", town spot "):TEXT(""),bTownPeek?*TownSpotId:TEXT(""));
 if(bTownPeek)
 {
  // (a window spot stepped into from beside it is drawn as a corner's lean, but the player was inside: the notebook says window)
  const bool bWasWindow=bWindow||bTownInside;const S47TownPeek::EPlace Was=TownPlace;
  bTownPeek=false;bTownInside=false;TownSpotId.Empty();TownPlace=S47TownPeek::EPlace::Num;
  // Nothing else of this begins for a while after it (the indoor draw too): one small thing at a time.
  TownHold=120;
  if(bSeen&&M&&M->Freeform&&Was!=S47TownPeek::EPlace::Num)
  {
   const FString Key=FString::Printf(TEXT("town-peek-%d"),M->Freeform->Day());
   if(!M->Freeform->HasFinding(Key))M->Freeform->RecordEvidence(Key,S47TownPeek::Record(Was,bWasWindow));
  }
  if(M)M->RequestAutosave();
  return;
 }
 if(bSeen&&M&&M->Freeform)
 {
  const FString Key=FString::Printf(TEXT("peek-%d"),M->Freeform->Day());
  if(!M->Freeform->HasFinding(Key))M->Freeform->RecordEvidence(Key,bWindow
   ?FString(TEXT("Something small looked in at the window, and then it ducked out of sight."))
   :FString(TEXT("Something small leaned around the edge of the doorway, and then pulled back.")));
 }
 if(M)M->RequestAutosave();
}

void FS47IndoorDread::StepPeek(double Dt)
{
 // Gone from here, in the truck or something bigger going on: it is simply not looking any more.
 if(!M||!M->Web||M->Web->Area()!=PeekArea||!M->Player||!M->Night||(M->World&&M->World->bDriving)){EndPeek();return;}
 // A menu holds it where it is, for no time at all.
 if(M->Freeform->Held())return;
 T+=Dt;
 const auto In=M->Night->GlimpseIn(true);
 const FVector Eye=BasePos+FVector(0,HighHead,0);
 const FVector N=In.Cam.Project(Eye);
 const bool bInView=N.Z<1&&FMath::Abs(N.X)<.96&&FMath::Abs(N.Y)<.96;
 const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(In.Cam.Forward,(Eye-In.Cam.Pos).GetSafeNormal()),-1.,1.)));
 const double Dist=FVector::Dist(In.Cam.Pos,Eye);
 const bool bClear=PeekSight(In.Cam.Pos,Eye); // (PEEK-SPOTS-20261124: a town peek with Fit, as the eyes see)
 if(Stage==EStage::Leaving)
 {
  // Caught still in plain sight after it ducked: off it goes, along the ground, until something is in the way.
  const FVector Away=FVector(BasePos.X-In.Cam.Pos.X,0,BasePos.Z-In.Cam.Pos.Z).GetSafeNormal();
  BasePos+=Away*(1.7*Dt);
  if(const auto Ground=GroundUnder(BasePos.X,BasePos.Z,BasePos.Y+1.2,BasePos.Y-2))BasePos.Y=FMath::FInterpTo(BasePos.Y,Ground.GetValue(),Dt,10.);
  ExposureNow=1;Draw();
  if(!bInView||!bClear||Dist>16||T-LeftAt>9)EndPeek();
  return;
 }
 // GLANCE-20261130 (TOM-1127-21, s47.cam.Glance): risen at a window or round a door's edge, in the picture but at its edge and not looked
 // at yet: the view is taken to the face once (taught the first times; later a small pulse only), and being looked at, it ducks.
 if(!bGlanced&&Withdraw<0&&T>RiseSeconds&&bInView&&bClear&&Off>=18&&Body.Rendered())
 {
  bGlanced=true;
  FS47Glance::Of(M).Request(Eye,ES47GlanceKind::Peek,bWindow?TEXT("peek at a window"):TEXT("peek round a door edge"));
 }
 const bool bGameLook=FS47Glance::Taking(); // GLANCE-20261130: while the game holds the view, its look is not the player's
 const bool bLooked=bInView&&Off<18&&bClear&&!bGameLook;
 if(T>RiseSeconds&&bLooked){Noticed+=Dt;bSeen|=Body.Rendered();}
 else Noticed=S47Glance::HoldLook(Noticed,FMath::Max(0.,Noticed-Dt*.4),bGameLook);
 if(Withdraw<0&&(Noticed>1.15||Dist<2||T>PeekMax||(In.bFlashlight&&bLooked&&T>2.5)||!Quiet()))Withdraw=T;
 ExposureNow=Withdraw>=0?1.-PeekEase((T-Withdraw)/DuckSeconds):PeekEase(T/RiseSeconds);
 Draw();
 if(Withdraw>=0&&!bDuckSound&&M->Audio)
 {
  bDuckSound=true;
  M->Audio->Sfx(TEXT("stepConcrete0"),FS47Sound{.Gain=.16f,.Rate=.8f,.At=BasePos});
 }
 if(Withdraw>=0&&T-Withdraw>=DuckSeconds)
 {
  // Down, or back round: gone if that hides it from where the player is now. Otherwise it has been watched doing it.
  const FVector Start=BasePos+Cover+FVector(0,bWindow?LowHead:HighHead,0);
  if(!bInView||!PeekSight(In.Cam.Pos,Start)){EndPeek();return;}
  if(T-Withdraw>=DuckSeconds+1.5){Stage=EStage::Leaving;LeftAt=T;BasePos+=Cover;Cover=FVector::ZeroVector;}
 }
}

void FS47IndoorDread::StepPeekDraw(double Dt)
{
 const bool bQuietNow=Quiet();
 const bool bHour=M&&M->Freeform&&M->Freeform->TheirHoursNow(M->Freeform->Clock());
 const bool bInside=bQuietNow&&PlayerInPeekPlace();
 InsideFor=bInside?InsideFor+Dt:0;
 if(!bQuietNow)bDevWanted=false;
 if(!bQuietNow||!bInside||(!bHour&&!bDevWanted))
 {
  ProbeAt=0;Best=FCandidate();SearchRings=0;
  return;
 }
 const int32 Day=M->Freeform->Day();
 if(!bDevWanted)
 {
  // M7: the curve's chance (presence that week; none in the first nights), where the night's own rules run.
  const bool bCurve=M->Rhythm&&M->Freeform->RulesLive();
  if(PeekRollDay==Day&&!bPeekTonight)
  {
   // The night's one danger slot, open, with no door here for it and nothing at the window yet tonight: it looks in at the window.
   // The yard's presence goes first where it can (a few minutes' grace); then this is what reaches someone inside SARO.
   if(!bCurve||M->Rhythm->BeganOn(TEXT("peek"))==FS47FreeformSession::NightOf(M->Freeform->Clock())||(DoorVisit&&DoorVisit->DoorHere())||!M->Rhythm->DangerSlotOpen(.15))return;
   bPeekTonight=true;PeekWait=InsideFor+FMath::FRandRange(5.f,25.f);
   UE_LOG(LogTemp,Display,TEXT("S47: peek: the night's danger slot comes to the window, day %d, in %.0f s"),Day,PeekWait-InsideFor);
  }
  // A night's own draw, once they have been indoors a little while.
  if(PeekRollDay!=Day)
  {
   if(InsideFor<20)return;
   const float Chance=bCurve?M->Rhythm->PerNight(TEXT("peek"),float(PeekChance),Day):float(PeekChance);
   PeekRollDay=Day;bPeekTonight=FMath::FRand()<Chance;PeekWait=InsideFor+FMath::FRandRange(5.f,50.f);
   UE_LOG(LogTemp,Display,TEXT("S47: peek draw for day %d: %d (chance %.2f), in %.0f s"),Day,bPeekTonight,Chance,PeekWait-InsideFor);
   M->RequestAutosave();
   if(!bPeekTonight)return;
  }
  if(InsideFor<PeekWait)return;
  if(M->Rhythm&&!M->Rhythm->Allow(TEXT("peek")))return;
 }
 if(RingPause>0){RingPause-=Dt;return;}
 const auto In=M->Night->GlimpseIn(true);
 if(bSearchStopped)
 {
  if(FVector::Dist(In.Cam.Pos,StoppedAt)<2.5)return;
  bSearchStopped=false;EmptyRun=0;
 }
 SearchStep(In.Cam);
 if(ProbeAt<Bearings*Rings)return;
 ProbeAt=0;++SearchRings;
 // One in their sight if the room gives it soon. Otherwise any: turning round to it is its own thing.
 if(Best.bFound&&(Best.bInView||SearchRings>=8)&&StillHidden(In.Cam,Best))
 {
  const FCandidate Chosen=Best;Best=FCandidate();SearchRings=0;EmptyRun=0;
  StartPeek(In.Cam,Chosen);
  // In the common log of starts, as everything else (FS47Rhythm::Began): its Ended was there, its start was not. M7: and it may be
  // what takes the night's danger slot, once a night.
  if(!bDevWanted&&Stage!=EStage::None&&M->Rhythm)M->Rhythm->Began(TEXT("peek"));
  // The night's one, whether a body could be had for it or not.
  bPeekTonight=false;bDevWanted=false;
  return;
 }
 if(!Best.bFound)
 {
  ++EmptyRings;
  if(++EmptyRun>=6){bSearchStopped=true;StoppedAt=In.Cam.Pos;}
  if(EmptyRings==1||EmptyRings%20==0)UE_LOG(LogTemp,Display,TEXT("S47: peek: no window or edge in sight from %s, %d rounds"),*In.Cam.Pos.ToCompactString(),EmptyRings);
  if(bDevWanted){bDevWanted=false;if(M->UI)M->UI->Toast(TEXT("Developer event: no window or door edge in sight from here."),3);}
 }
 Best=FCandidate();RingPause=1.5;
}

void FS47IndoorDread::StepFloodRoom(double Dt)
{
 if(FloodArea.IsEmpty()||!M||!M->Web||!M->Player||!M->Freeform->Taken)return;
 const double Clock=M->Freeform->Clock();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const bool bHere=Quiet()&&!M->ModalOpen()&&M->Web->Area()==FloodArea&&FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(FloodAt.X,FloodAt.Z))<6&&M->Freeform->Taken->Indoors();
 FloodFor=bHere?FloodFor+Dt:0;
 if(!bHere||!M->Freeform->TheirHoursNow(Clock)||Clock<FloodClock+FloodRestSeconds)return;
 const int32 Day=M->Freeform->Day();
 if(Day<FS47DoorVisit::FirstDay||FloodRollDay==Day||FloodFor<25)return;
 if(M->Rhythm&&!M->Rhythm->Allow(TEXT("lit_room")))return;
 // A night's own draw, and at most one. The rest is long whatever it says.
 FloodRollDay=Day;
 // M7: the curve's chance, as the door's (a danger: none while the week's danger is 0).
 const float Chance=M->Rhythm&&M->Freeform->RulesLive()?M->Rhythm->PerNight(TEXT("lit_room"),float(FloodChance),Day):float(FloodChance);
 const bool bAgain=FMath::FRand()<Chance;
 UE_LOG(LogTemp,Display,TEXT("S47: flood room draw for day %d: %d (chance %.2f)"),Day,bAgain,Chance);
 M->RequestAutosave();
 if(bAgain&&M->Freeform->Taken->Begin(ES47Taker(FloodWho),FloodTitle))
 {
  // The room once escaped from, wherever it was: the list says which place that is.
  if(auto* Places=M->Freeform->EventPlaces.Get())
  {
   const FS47EventPlace* P=Places->Nearest(40,ES47PlaceTrait::Indoors);
   if(P)Places->Used(P->Id,TEXT("lit_room"));
   FS47EventPlaces::LogPick(TEXT("lit_room"),P,FloodTitle);
  }
 }
}

void FS47IndoorDread::Step(double Dt)
{
 if(!M||!M->Freeform||!M->Freeform->Active()||Dt<=0||!M->Web)return;
 // SCREEN-TALL-20261117: the tall one is gone at once when the glass is left or anything else takes the night, held or not.
 if(bScreenTall&&ScreenTallMustGo())HideScreenTall(TEXT("the screen was left, or the night is taken"));
 // FELT-0212 slice A: the failing lights never wait behind a menu (a save there keeps the switches and the beat as they were)
 if(M->Freeform->Held()&&NightOperator->LightsRunning())NightOperator->Break();
 // Nothing moves and nothing is counted behind a menu; the body stays as it was. A screen in the world is not a menu.
 if(M->Freeform->Held())return;
 // FELT-WEEK1-REST-20261114 (7): whatever else is under way, a body really behind the player may show in the control room's glass.
 {
  const TOptional<FVector> TallChest=bScreenTall?ScreenTallChest():TOptional<FVector>(),DoorEye=DoorVisit->BodyEye();
  WindowWarn->Step(Dt,TallChest.GetPtrOrNull(),DoorEye.GetPtrOrNull());
 }
 // HORROR-IDEAS-20261106-11: a room of SARO the player left, not as they left it (nothing is moved while anything here is under way)
 MovedThings->Step(Dt,[this]{return Quiet();},Stage!=EStage::None||DoorVisit->Active()||bScreenTall);
 // FELT-0212 slice A (S47NightOperator.h): the station's own records and lights disagree with the player; while its lights are out
 // nothing else of this starts.
 NightOperator->Step(Dt,AtSaroScreen(),Stage!=EStage::None||DoorVisit->Active()||bScreenTall);
 if(NightOperator->LightsRunning())return;
 // SCREEN-TALL-20261117: while the tall one stands at the screen's edge nothing else of this starts.
 StepScreenTall(Dt);
 if(bScreenTall)return;
 if(Stage!=EStage::None){StepPeek(Dt);return;}
 if(DoorVisit->Step(Dt))return;
 // ROSWELL-TOWNPEEK-20261124: for a while after a town peek the indoor draw waits too (TownHold; 0 always with s47.roswell.TownPeek 0)
 if(TownHold>0)TownHold=FMath::Max(0.,TownHold-Dt);
 if(TownHold<=0)StepPeekDraw(Dt);
 if(Stage==EStage::None)StepFloodRoom(Dt);
 if(Stage==EStage::None)StepTownPeek(Dt);
}

bool FS47IndoorDread::TryTownCorner(const FS47Cam& Cam,const FVector& At,TConstArrayView<FVector> Covers,FCandidate& Out,bool bShoulders,const TCHAR** Why) const
{
 const auto Say=[Why](const TCHAR* W){if(Why)*Why=W;};
 // The spot's ground near the player's (the town's lots fall a little), a step's height to each cover's.
 const double Floor=M->Player->FloorY;
 const auto Ground=GroundUnder(At.X,At.Z,Floor+2.,Floor-2.5);
 if(!Ground.IsSet()){Say(TEXT("no ground under it"));return false;}
 const FVector Feet(At.X,Ground.GetValue(),At.Z);
 // Leant out, its head and its middle in plain sight of the eyes now (PEEK-SPOTS-20261124, Fit: its head and its shoulders; a deck's
 // edge, a rail or a kerb may hide its knees).
 if(!Sight.ClearSight(Cam.Pos,Feet+FVector(0,HighHead,0))||!Sight.ClearSight(Cam.Pos,Feet+FVector(0,bShoulders?HighHead-.3:.5,0)))
 {Say(bShoulders?TEXT("its head and shoulders are not in sight there"):TEXT("its head and middle are not in sight there"));return false;}
 Say(TEXT("no cover beside it"));
 for(const FVector& Along:Covers)
 {
  const FVector To=Feet+Along;
  const auto Behind=GroundUnder(To.X,To.Z,Feet.Y+1.2,Feet.Y-1.);
  if(!Behind.IsSet()||FMath::Abs(Behind.GetValue()-Feet.Y)>.3){Say(TEXT("the ground behind the wall is not level with it (a step, a deck or something standing there)"));continue;}
  const FVector Hid(To.X,Behind.GetValue(),To.Z);
  // Behind the wall from the eyes now, all of it; the step out along the wall clear.
  if(Sight.ClearSight(Cam.Pos,Hid+FVector(0,HighHead,0))||Sight.ClearSight(Cam.Pos,Hid+FVector(0,.5,0))){Say(TEXT("behind the wall it is seen too"));continue;}
  if(!Sight.ClearSight(Feet+FVector(0,.7,0),Hid+FVector(0,.7,0))){Say(TEXT("the step out along the wall is blocked"));continue;}
  Out.bFound=true;Out.bIsWindow=false;Out.Feet=Feet;Out.Cover=Hid-Feet;
  return true;
 }
 return false;
}

bool FS47IndoorDread::TryWindowSide(const FS47Cam& Cam,const FVector& At,TConstArrayView<FVector> Sides,FCandidate& Out,const TCHAR** Why) const
{
 const auto Say=[Why](const TCHAR* W){if(Why)*Why=W;};
 const double Floor=M->Player->FloorY;
 const auto Ground=GroundUnder(At.X,At.Z,Cam.Pos.Y+.6,Floor-3);
 if(!Ground.IsSet()||Ground.GetValue()>Floor+.35||Ground.GetValue()<Floor-1.6){Say(TEXT("beside it: no ground near the floor's height"));return false;}
 const FVector Feet(At.X,Ground.GetValue(),At.Z);
 // In the window (or the open door): its head and its face seen through it, as the eyes see (SeenLine: an interaction box in a doorway
 // is not a wall). What stopped it is kept for the log.
 FString By;
 if(!SeenLine(Cam.Pos,Feet+FVector(0,HighHead,0),&By)||!SeenLine(Cam.Pos,Feet+FVector(0,HighHead-.25,0),&By))
 {
  static FString Said;Said=FString::Printf(TEXT("beside it: its head would not be seen in the window (stopped by %s)"),*By);
  Say(*Said);return false;
 }
 Say(TEXT("beside it: no wall to stand behind"));
 for(const FVector& Dir:Sides)for(const double Step:{1.,1.4,1.9})
 {
  const FVector To=Feet+Dir*Step;
  const auto Behind=GroundUnder(To.X,To.Z,Feet.Y+1.2,Feet.Y-1.);
  if(!Behind.IsSet()||FMath::Abs(Behind.GetValue()-Feet.Y)>.3){Say(TEXT("beside it: the ground along the wall is not level with it"));continue;}
  const FVector Hid(To.X,Behind.GetValue(),To.Z);
  // All of it behind the wall beside the opening from the eyes now: the head, the crouched head and the middle.
  // (by both measures: what the eyes see, and the walker's; seen by either is seen)
  if(SeenLine(Cam.Pos,Hid+FVector(0,HighHead,0))||SeenLine(Cam.Pos,Hid+FVector(0,LowHead,0))||SeenLine(Cam.Pos,Hid+FVector(0,.5,0))
   ||Sight.ClearSight(Cam.Pos,Hid+FVector(0,HighHead,0))||Sight.ClearSight(Cam.Pos,Hid+FVector(0,.5,0)))
  {Say(TEXT("beside it: the place beside the window is seen too"));continue;}
  if(!Sight.ClearSight(Feet+FVector(0,.7,0),Hid+FVector(0,.7,0))){Say(TEXT("beside it: the step along the wall is blocked"));continue;}
  Out.bFound=true;Out.bIsWindow=false;Out.Feet=Feet;Out.Cover=Hid-Feet;
  return true;
 }
 return false;
}

bool FS47IndoorDread::SeenLine(const FVector& Eye,const FVector& At,FString* By) const
{
 if(By)By->Empty();
 if(!M||!M->Web||!M->Web->GetWorld()){if(By)*By=TEXT("no world");return false;}
 AS47Web* Web=M->Web.Get();
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PeekSeen),true);
 if(M->Player)Q.AddIgnoredActor(M->Player);
 for(int32 I=0;I<24;++I)
 {
  FHitResult Hit;
  if(!Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(Eye),S47Three::ToUE(At),ECC_Visibility,Q))return true;
  const UPrimitiveComponent* C=Hit.GetComponent();
  if(!C){if(By)*By=TEXT("something without a component");return false;}
  bool bSolid=C->IsVisible()&&!C->bHiddenInGame&&!Web->OutOfArea(C)&&!(Root.IsValid()&&C->IsAttachedTo(Root.Get()));
  const auto* Node=Web->Node(Web->NodeOf(C));
  if(Node&&Node->Name.StartsWith(TEXT("proxy")))bSolid=false;
  if(const UMaterialInterface* Mat=C->GetMaterial(FMath::Max<int32>(0,Hit.ElementIndex)))
  {
   float Opacity=1;Mat->GetScalarParameterValue(TEXT("Opacity"),Opacity);
   if(Mat->GetBlendMode()==BLEND_Additive||(Mat->GetBlendMode()==BLEND_Translucent&&Opacity<.5f))bSolid=false;
  }
  if(bSolid){if(By)*By=Node&&!Node->Name.IsEmpty()?Node->Name:C->GetName();return false;}
  Q.AddIgnoredComponent(C);
 }
 if(By)*By=TEXT("too many things in the line");
 return false;
}

bool FS47IndoorDread::PeekSight(const FVector& Eye,const FVector& At) const
{
 return bTownPeek&&S47TownPeek::FitOn()?SeenLine(Eye,At):Sight.ClearSight(Eye,At);
}

bool FS47IndoorDread::TownFit(const FS47Cam& Cam,const S47TownPeek::FSpot& S,FCandidate& Out,FString& Why) const
{
 const FVector At(S.X,Cam.Pos.Y,S.Z);
 const TCHAR* W=TEXT("?");
 // s47.roswell.TownPeekFit 0: the table's point, the old rules (as before PEEK-SPOTS-20261124).
 if(!S47TownPeek::FitOn())
 {
  bool bOk=S.bWindow?TryWindow(Cam,At,Out,true,&W):TryTownCorner(Cam,At,S47TownPeek::CoversOf(S),Out,false,&W);
  if(bOk&&!StillHidden(Cam,Out)){W=TEXT("the pose it starts from is seen");bOk=false;}
  Why=W;
  return bOk;
 }
 if(S.bWindow)
 {
  // Along its wall from the table's point, nearest first: over the sill where a sill hides it, else stepped into from beside it.
  const FVector Along=S47TownPeek::WallAlong(S);
  const auto Sides=S47TownPeek::SidesOf(S);
  for(const double Slide:{0.,-.5,.5,-1.,1.,-1.5,1.5})
  {
   const FVector P=At+Along*Slide;
   const TCHAR* Over=TEXT("-");const TCHAR* Side=TEXT("-");
   FCandidate C;
   if(!S.bFitOnly&&TryWindow(Cam,P,C,true,&Over)&&StillHidden(Cam,C)){Out=C;return true;}
   C=FCandidate();
   if(TryWindowSide(Cam,P,Sides,C,&Side)&&StillHidden(Cam,C)){Out=C;return true;}
   // the table point's reasons (over the sill, then beside it; a door spot has only the second)
   if(Slide==0.)Why=S.bFitOnly?FString(Side):FString::Printf(TEXT("%s; %s"),Over,Side);
  }
  return false;
 }
 // A corner: a little further out along its signs, its cover nearer or farther along each wall; its head and shoulders in sight.
 const auto Base=S47TownPeek::CoversOf(S);
 TArray<FVector,TInlineAllocator<6>> Covers;
 for(const double K:{1.,.7,1.4})for(const FVector& B:Base)Covers.Add(B*K);
 static const FVector2D Outs[]={{0.,0.},{.3,.3},{.3,0.},{0.,.3},{.6,.6}};
 for(const FVector2D& O:Outs)
 {
  const FVector P=At+FVector(S.SX*O.X,0,S.SZ*O.Y);
  FCandidate C;
  if(TryTownCorner(Cam,P,Covers,C,true,&W)&&StillHidden(Cam,C)){Out=C;return true;}
  if(O.IsZero())Why=W;
 }
 return false;
}

void FS47IndoorDread::StepTownPeek(double Dt)
{
 // s47.roswell.TownPeek 0: none of it, nothing counted (the old behaviour).
 if(!S47TownPeek::On()||!M||!M->Freeform||!M->Web||!M->Player||!M->Night||bDevWanted)
 {TownNearFor=0;TownAt.Reset();TownOrder.Reset();TownNext=0;if(!S47TownPeek::On())TownWant.Empty();return;}
 bool bForced=!TownWant.IsEmpty();
 if(bForced&&(TownWantLeft-=Dt)<=0)
 {
  UE_LOG(LogTemp,Display,TEXT("S47: town peek (F10) at %s gave up: %s"),*TownWant,*TownWhy);
  if(M->UI)M->UI->Toast(FString::Printf(TEXT("Developer event: no town peek: %s."),*TownWhy),4);
  // PEEK-SPOTS-20261124: F10's answer is this, not what the next look's gates say (a developer's night is no live Freeform night)
  TownDevWhy=TownWhy;TownWant.Empty();bForced=false;
 }
 // A search under way tries one spot a step (each is a handful of sight lines, some through glass), while its gate held at the last look.
 if(TownNext<TownOrder.Num()){TownTrySpot(bForced);return;}
 // The rest is looked at four times a second, and the costly parts only when the cheap ones let it: where (pure boxes), the roof (one
 // line up, only at a place's boxes), the clock's gates, and last the quiet and the rhythm.
 TownLook+=Dt;
 if(TownLook<.25)return;
 const double Step=TownLook;TownLook=0;
 if(TownRetry>0)TownRetry=FMath::Max(0.,TownRetry-Step);
 const FString Area=M->Web->Area();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 TOptional<S47TownPeek::EPlace> Here;
 if(S47TownPeek::NearAny(Area,Feet.X,Feet.Z))
 {
  const bool bUnderRoof=M->Freeform->Taken&&M->Freeform->Taken->Indoors();
  Here=S47TownPeek::PlaceAt(Area,Feet.X,Feet.Z,bUnderRoof);
 }
 if(bForced){S47TownPeek::EPlace Want;if(!S47TownPeek::PlaceFromId(TownWant,Want)||Here!=TOptional<S47TownPeek::EPlace>(Want))Here.Reset();}
 // How long at this place now (the settling): a new place starts it again.
 if(!Here){TownAt.Reset();TownNearFor=0;}
 else if(TownAt!=Here){TownAt=Here;TownNearFor=0;}
 else TownNearFor+=Step;
 if(!Here&&!bForced)return;
 const double Clock=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 const bool bInside=Here&&S47TownPeek::Inside(*Here,Feet.X,Feet.Z);
 S47TownPeek::FGate G;
 G.bOn=true;G.bLive=bForced||M->Freeform->RulesLive();G.bForced=bForced;G.bAtPlace=Here.IsSet();
 G.Seed=M->Freeform->Seed();G.Night=Night;G.Hour=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;G.ShownNight=TownPeekNight;G.NearFor=TownNearFor;
 G.bAwayOutdoors=M->Freeform->AwayOutdoorsNow();
 G.bWindow=bInside;G.bTheirHours=bInside&&M->Freeform->TheirHoursNow(Clock);
 if(M->Rhythm)
 {
  // its "town_peek" row's chance if the file ever has one, worth the week's glimpse number on the curve
  const float Weight=M->Rhythm->Data().Week(Night).Glimpse;
  G.Share=M->Rhythm->PerNight(TEXT("town_peek"),S47TownPeek::TonightShare,-1)*(Weight>0.f?Weight:1.f)*S47AlienAgenda::EventWeight(TEXT("town_peek"),Night); // (ALIEN-AGENDA-20261124: the phase's peek weight; 1 when off)
 }
 S47TownPeek::EWhy Why=S47TownPeek::Gate(G,true);
 if(Why==S47TownPeek::EWhy::Go)
 {
  // The world's own, now that the clock lets it: the quiet, and the rhythm as every system reads it (what holds the ground, the rest after
  // a meeting, the spacing after the last start, a calm night).
  G.bQuiet=Quiet()&&!M->ModalOpen();
  if(M->Rhythm){const FS47RhythmNow Now=M->Rhythm->ReadNow();G.Busy=Now.Busy;G.RestLeft=Now.RestLeft;G.SinceStart=Now.SinceStart;G.StartGap=Now.StartGap;G.bCalm=Now.bQuiet;}
  Why=S47TownPeek::Gate(G);
 }
 if(Why!=S47TownPeek::EWhy::Go)
 {
  // Said (and logged) only when it changes.
  if(uint8(Why)!=TownWhyCode)
  {
   TownWhyCode=uint8(Why);TownWhy=S47TownPeek::WhyName(Why);
   if(bForced||Why!=S47TownPeek::EWhy::Settle)UE_LOG(LogTemp,Display,TEXT("S47: town peek at %s held: %s (night %d, %.2f h)"),Here?S47TownPeek::PlaceId(*Here):TEXT("-"),*TownWhy,Night,G.Hour);
  }
  return;
 }
 TownWhyCode=uint8(S47TownPeek::EWhy::Go);
 if(!bForced&&M->Rhythm&&!M->Rhythm->Allow(TEXT("town_peek"))){TownWhy=TEXT("the rhythm");return;}
 if(TownRetry>0)return;
 // Its spots, best first from where the eyes are and look now; tried one a step from the next (TownTrySpot), the first the world bears out used.
 const auto In=M->Night->GlimpseIn(true);
 S47TownPeek::FEye Eye;Eye.Pos=In.Cam.Pos;Eye.Forward=In.Cam.Forward;Eye.bIndoors=bInside;
 TownOrder=S47TownPeek::Order(*Here,Eye,G.Seed^(Night*7919)^(TownTries++));TownNext=0;TownSearchNight=Night;TownFails.Empty();
 if(TownOrder.IsEmpty())
 {
  TownWhy=FString::Printf(TEXT("no spot of %s in front of you in reach"),S47TownPeek::PlaceTitle(*Here));TownRetry=1.5;TownWhyCode=255;
  return;
 }
 TownTrySpot(bForced);
}

void FS47IndoorDread::TownTrySpot(bool bForced)
{
 const TConstArrayView<S47TownPeek::FSpot> Spots=S47TownPeek::Spots();
 if(!TownOrder.IsValidIndex(TownNext)||!M||!M->Night||!M->Player){TownOrder.Reset();TownNext=0;return;}
 const int32 Index=TownOrder[TownNext++];
 const bool bLast=TownNext>=TownOrder.Num();
 if(Spots.IsValidIndex(Index))
 {
  const S47TownPeek::FSpot& S=Spots[Index];
  const auto In=M->Night->GlimpseIn(true);
  FCandidate C;FString Refused;
  // Never where it would be seen coming: the pose it starts from is hidden from the eyes now (TownFit asks StillHidden). PEEK-SPOTS-20261124:
  // fitted round the table's point with s47.roswell.TownPeekFit 1; each refusal is kept for the log line when none bears out.
  if(TownFit(In.Cam,S,C,Refused))
  {
   TownOrder.Reset();TownNext=0;
   ScoreOf(In.Cam,C);
   // The night's one is spent before the peek's own autosave is asked for (StartPeek), so that a save made then has it.
   const int32 WasNight=TownPeekNight;
   if(!bForced)TownPeekNight=TownSearchNight;
   bTownPeek=true;TownSpotId=S.Id;TownPlace=S.Place;bTownInside=S.bWindow;TownFails.Empty();
   StartPeek(In.Cam,C);
   if(Stage==EStage::None){bTownPeek=false;bTownInside=false;TownSpotId.Empty();TownPlace=S47TownPeek::EPlace::Num;TownPeekNight=WasNight;TownWhy=TEXT("no body in this build");if(!TownWant.IsEmpty())TownDevWhy=TownWhy;TownWant.Empty();return;}
   // The rhythm's own log of starts: the town's row, if the file has one (its spacing and its counts then hold for everything else).
   if(M->Rhythm&&M->Rhythm->Data().Find(TEXT("town_peek")))M->Rhythm->Began(TEXT("town_peek"));
   TownWant.Empty();TownWhy.Empty();TownWhyCode=255;
   UE_LOG(LogTemp,Display,TEXT("S47: town peek at %s, spot %s (%s%s): %s, %.1f m from the eyes, %.2f m from the table's point, night %d%s"),S47TownPeek::PlaceId(S.Place),S.Id,
    S.bWindow?TEXT("window"):TEXT("corner"),C.bIsWindow||!S.bWindow?TEXT(""):TEXT(", stepped into from beside it"),S.Sees,FVector::Dist(In.Cam.Pos,C.Feet),
    FVector2D::Distance(FVector2D(C.Feet.X,C.Feet.Z),FVector2D(S.X,S.Z)),TownSearchNight,bForced?TEXT(", F10"):TEXT(""));
   return;
  }
  TownFails+=FString::Printf(TEXT("%s%s: %s"),TownFails.IsEmpty()?TEXT(""):TEXT("; "),S.Id,*Refused);
 }
 if(!bLast)return;
 // PEEK-SPOTS-20261124: what refused each, in the log (once per change) and for F10's toast.
 const FString Said=FString::Printf(TEXT("none of %d spots bears out from here (%s)"),TownOrder.Num(),*TownFails);
 if(Said!=TownWhy)UE_LOG(LogTemp,Display,TEXT("S47: town peek: %s"),*Said);
 TownWhy=Said;TownWhyCode=255;TownRetry=1.5;TownOrder.Reset();TownNext=0;TownFails.Empty();
}

bool FS47IndoorDread::DevTownPeek(const FString& Place,FString& Why)
{
 S47TownPeek::EPlace P;
 if(!S47TownPeek::PlaceFromId(Place,P)){Why=TEXT("no such place");return false;}
 if(!S47TownPeek::On()){Why=TEXT("s47.roswell.TownPeek is 0");return false;}
 if(!M||!M->Freeform||!M->Freeform->Active()){Why=TEXT("Freeform only");return false;}
 if(Stage!=EStage::None){Why=TEXT("something is already at a window");return false;}
 TownWant=Place;TownWantLeft=14;TownRetry=0;TownLook=1;TownOrder.Reset();TownNext=0;TownWhy=TEXT("waiting");TownWhyCode=255;TownDevWhy.Empty();TownFails.Empty();
 return true;
}

bool FS47IndoorDread::DevPeek()
{
 if(!M||!M->Freeform||!M->Freeform->Active()||Stage!=EStage::None||!PlayerInPeekPlace())return false;
 bDevWanted=true;ProbeAt=0;SearchRings=7;Best=FCandidate();RingPause=0;
 return true;
}

void FS47IndoorDread::DevCancel()
{
 bDevWanted=false;TownWant.Empty();TownOrder.Reset();TownNext=0;
 if(Stage!=EStage::None)EndPeek();
 if(DoorVisit)DoorVisit->DevEnd();
}

bool FS47IndoorDread::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s indoor dread: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 FS47IndoorDread Old(nullptr);Old.Begin(nullptr);
 Check(!Old.HasFloodRoom()&&!Old.PeekActive()&&Old.Save()->Values.Num()==0,TEXT("an older case has no lit room and nothing to save"));
 {
  // N-88: the hair line is said once per taking and survives a save; an older save reads as none said
  FS47IndoorDread Hair(nullptr);Hair.Begin(nullptr);Hair.HairNight=5;
  const auto HairSaved=S47J::Read(S47J::Write(Hair.Save()));
  FS47IndoorDread Back(nullptr);Back.Begin(HairSaved);
  Check(Back.HairNightOf()==5&&Old.HairNightOf()==0&&!S47Samples::HairWakeDue(true,5,6,Back.HairNightOf(),6*3600.)&&S47Samples::HairWakeDue(true,6,7,Back.HairNightOf(),6*3600.),TEXT("N-88: the line about the hair is said once per taking and is kept in the save"));
 }
 const auto Saved=S47J::New();const auto Room=S47J::New();
 S47J::Set(Room,TEXT("area"),TEXT("diner"));S47J::Set(Room,TEXT("title"),TEXT("the church"));S47J::Set(Room,TEXT("at"),TArray<double>{1.,2.,3.});
 S47J::Set(Room,TEXT("clock"),90000.);S47J::Set(Room,TEXT("who"),2);S47J::Set(Room,TEXT("rollDay"),3);S47J::Set(Room,TEXT("count"),1);
 S47J::Set(Saved,TEXT("floodRoom"),Room);S47J::Set(Saved,TEXT("peekRollDay"),4);S47J::Set(Saved,TEXT("screenTallNight"),6);
 FS47IndoorDread Copy(nullptr);Copy.Begin(S47J::Read(S47J::Write(Saved)));
 Check(Copy.HasFloodRoom()&&Copy.FloodRoomClock()==90000&&Copy.FloodRoomAt().Equals(FVector(1,2,3))&&Copy.FloodRoomRollDay()==3&&Copy.PeekRollDayOf()==4&&Copy.ScreenTallNightOf()==6,TEXT("the lit room and the night's draws survive Continue"));
 FS47IndoorDread Again(nullptr);Again.Begin(Copy.Save());
 Check(S47J::Write(Copy.Save())==S47J::Write(Again.Save()),TEXT("saving again changes nothing"));
 // ROSWELL-TOWNPEEK-20261124: the town peek's night is kept; an older save without it loads as never yet, and writes nothing for it.
 {
  const auto Town=S47J::Read(S47J::Write(Saved));S47J::Set(Town,TEXT("townPeekNight"),9);
  FS47IndoorDread T9(nullptr);T9.Begin(Town);FS47IndoorDread T9b(nullptr);T9b.Begin(T9.Save());
  Check(T9.TownPeekNightOf()==9&&T9b.TownPeekNightOf()==9&&Copy.TownPeekNightOf()==0&&!Copy.Save()->HasField(TEXT("townPeekNight"))&&!Copy.TownPeekActive(),
   TEXT("town peek: its night survives Continue; an older save has none and saves none"));
 }
 // SCREEN-TALL-20261117: the tall one at the screen's edge, its rules alone.
 {
  FScreenTallIn In;In.Seed=47;In.Hour=1.;In.AtScreenFor=30;In.bAtScreen=true;
  int32 Tonight=0,Nights=0,FirstOpen=0;bool bNightOne=true;
  for(int32 Seed:{0,1,47,123456})for(int32 H=0;H<24;++H){FScreenTallIn N=In;N.Seed=Seed;N.Night=1;N.Hour=H+.5;bNightOne&=!ScreenTallMay(N)&&!ScreenTallTonight(Seed,1);}
  for(int32 Night=2;Night<2002;++Night){++Nights;if(ScreenTallTonight(47,Night)){++Tonight;if(!FirstOpen)FirstOpen=Night;}}
  Check(bNightOne,TEXT("screen tall: never on night 1"));
  const float Share=float(Tonight)/float(FMath::Max(1,Nights));
  // WEEK-CURVE-20261122: with s47.loop.WeekCurveScreen the share rises by the week; over these nights it is the fourth week's
  const float Want=S47WeekCurve::ScreenShare(S47NightTiers::LateFromNight,ScreenTallShare);
  Check(Want==ScreenTallShare?(Share>.09f&&Share<.16f):FMath::Abs(Share-Want)<.04f,*FString::Printf(TEXT("screen tall: about one night in eight, or the week curve's share (%.3f, want %.3f)"),Share,Want));
  In.Night=FirstOpen;
  Check(FirstOpen>0&&ScreenTallMay(In),TEXT("screen tall: on one of its nights at 01:00, 30 s at the screen, quiet: it may stand there"));
  FScreenTallIn X=In;X.ShownNight=In.Night;Check(!ScreenTallMay(X),TEXT("screen tall: at most once a night"));
  X=In;X.ShownNight=In.Night-1;Check(ScreenTallMay(X),TEXT("screen tall: last night's does not hold tonight's"));
  X=In;X.bDanger=true;bool bHeld=!ScreenTallMay(X);X=In;X.bBig=true;bHeld&=!ScreenTallMay(X);X=In;X.bQuiet=false;bHeld&=!ScreenTallMay(X);
  Check(bHeld,TEXT("screen tall: never during a danger, a scripted scene or the big night's night"));
  X=In;X.bAtScreen=false;bool bScreen=!ScreenTallMay(X);X=In;X.AtScreenFor=19.;bScreen&=!ScreenTallMay(X);
  Check(bScreen,TEXT("screen tall: only at a screen, and only after 20 s there"));
  bool bTier=true;for(double H:{12.,18.5,20.75,21.9,6.5,9.})if(In.Night<S47NightTiers::LateFromNight){X=In;X.Hour=H;bTier&=!ScreenTallMay(X);}
  for(double H:{22.,23.5,5.5}){X=In;X.Hour=H;bTier&=ScreenTallMay(X);}
  int32 LateNight=S47NightTiers::LateFromNight;while(!ScreenTallTonight(In.Seed,LateNight)&&LateNight<S47NightTiers::LateFromNight+400)++LateNight;
  X=In;X.Night=LateNight;X.Hour=19.5;bool bLate=ScreenTallTonight(In.Seed,LateNight)&&ScreenTallMay(X);
  X.Hour=18.75;bLate&=!ScreenTallMay(X);
  Check(bTier&&bLate,TEXT("screen tall: from 22:00 to six (from dark in the fourth week)"));
 }
 OK&=FS47DoorVisit::SelfTest(Lines);
 OK&=S47TownPeek::SelfTest(Lines); // ROSWELL-TOWNPEEK-20261124
 OK&=FS47SaroMoved::SelfTest(Lines);    // HORROR-IDEAS-20261106-11
 OK&=FS47TakenGlimpse::SelfTest(Lines); // HORROR-IDEAS-20261106-10
 OK&=FS47WindowWarn::SelfTest(Lines);   // FELT-WEEK1-REST-20261114 (7)
 OK&=S47NightOperator::SelfTest(Lines); // FELT-0212 slice A
 OK&=FS47VisitAttention::SelfTest(Lines);
 return OK;
}
