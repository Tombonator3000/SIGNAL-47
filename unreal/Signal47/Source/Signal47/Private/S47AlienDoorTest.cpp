#include "S47AlienDoorTest.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47RoswellGroup.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// PLAY-31-19 (S47AlienDoorTest.h).
namespace S47AlienDoorTestLocal
{
 constexpr double ReachM=.2, CaughtLimit=3., WatchAfter=8.;
 double DoorFlat(const FVector& A,const FVector& B) { return FVector2D::Distance(FVector2D(A.X,A.Z),FVector2D(B.X,B.Z)); }
 int32 CvarInt(const TCHAR* Name) { const IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(Name); return V?V->GetInt():-1; }
}

FS47AlienDoorTest::FS47AlienDoorTest(US47Main* Main):M(Main)
{
 FString Dir;
 if(FParse::Value(FCommandLine::Get(),TEXT("S47AlienDoorTest="),Dir)&&!Dir.IsEmpty()){bEnabled=true;Root=Dir;}
 else if(FParse::Param(FCommandLine::Get(),TEXT("S47AlienDoorTest"))){bEnabled=true;Root=FPaths::ProjectSavedDir()/TEXT("AlienDoorTest");}
 FString Door;
 if(FParse::Value(FCommandLine::Get(),TEXT("S47AlienDoorTestDoor="),Door)&&!Door.IsEmpty())
 {
  if(Door.Equals(TEXT("all"),ESearchCase::IgnoreCase))
  {
   bMultiDoor=true;
   DoorQueue={TEXT("exit"),TEXT("south"),TEXT("east"),TEXT("lab"),TEXT("records")};
  }
  else
  {
   DoorQueue={Door};
  }
 }
 else
 {
  DoorQueue={TEXT("exit")};
 }
 DoorId=DoorQueue[0];
 // PLAY-31-19 (s47.alien.RampFoot): shut-ahead from this far side (A or B as logged at setup); the exit's far A is the ramp's foot
 FString Far;
 if(FParse::Value(FCommandLine::Get(),TEXT("S47AlienDoorTestFar="),Far))FarSide=Far.Equals(TEXT("A"),ESearchCase::IgnoreCase)?-1:Far.Equals(TEXT("B"),ESearchCase::IgnoreCase)?1:0;
}

FS47RoswellGroup* FS47AlienDoorTest::Group() const
{
 return M&&M->Night&&M->Night->Glimpses?M->Night->Glimpses->RoswellGroup():nullptr;
}

void FS47AlienDoorTest::Line(bool bGood,const FString& Case,const FString& Text)
{
 bOk&=bGood;
 bDoorOk&=bGood;
 auto O=S47J::New();
 if(bMultiDoor)S47J::Set(O,TEXT("door"),DoorId);
 S47J::Set(O,TEXT("passed"),bGood);S47J::Set(O,TEXT("case"),Case);S47J::Set(O,TEXT("check"),Text);
 Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(bMultiDoor)
 {
  auto DO=S47J::New();S47J::Set(DO,TEXT("passed"),bGood);S47J::Set(DO,TEXT("case"),Case);S47J::Set(DO,TEXT("check"),Text);
  DoorEvidence.Add(MakeShared<FJsonValueObject>(DO));
 }
 if(bGood){UE_LOG(LogTemp,Display,TEXT("S47: alien door test PASS [%s] %s: %s"),*DoorId,*Case,*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: alien door test FAIL [%s] %s: %s"),*DoorId,*Case,*Text);}
}

void FS47AlienDoorTest::Shot(const TCHAR* Name)
{
 const FString Tag=bMultiDoor?FString::Printf(TEXT("%s_%s"),*DoorId,Name):FString(Name);
 const FString File=Root/(Tag+TEXT(".png"));
 FScreenshotRequest::RequestScreenshot(File,false,false);
 UE_LOG(LogTemp,Display,TEXT("S47: alien door test picture %s"),*File);
}

void FS47AlienDoorTest::FloorScan(const TCHAR* When)
{
 FS47RoswellGroup* G=Group();
 if(!G||HalfDepth<=0)return;
 UE_LOG(LogTemp,Display,TEXT("S47: alien door test: floor scan %s (door %s, centre %.2f %.2f, along %.0f %.0f, y %.2f): %s"),When,*DoorId,Centre.X,Centre.Y,Axis.X,Axis.Y,
  .5*(SideA.Y+SideB.Y),*G->TestFloorScan(Centre,Axis,HalfDepth+.6,HalfWidth,.5*(SideA.Y+SideB.Y)));
}

void FS47AlienDoorTest::CompleteDoor(const FString& Why)
{
 if(!bDoorOk)FloorScan(TEXT("at the failure"));
 if(FS47RoswellGroup* G=Group();G&&Id>0)G->TestErrand(Id,TOptional<FVector>());
 if(M&&M->Night&&M->Night->Glimpses)M->Night->Glimpses->DevClear();
 if(bMultiDoor)
 {
  auto D=S47J::New();
  S47J::Set(D,TEXT("door"),DoorId);
  S47J::Set(D,TEXT("status"),bDoorOk?TEXT("PASS"):TEXT("FAIL"));
  S47J::Set(D,TEXT("reason"),Why);
  D->SetArrayField(TEXT("evidence"),DoorEvidence);
  DoorResults.Add(MakeShared<FJsonValueObject>(D));
  UE_LOG(LogTemp,Display,TEXT("S47: alien door test door %s %s: %s"),*DoorId,bDoorOk?TEXT("PASS"):TEXT("FAIL"),*Why);
 }
 if(DoorIndex+1<DoorQueue.Num())
 {
  ++DoorIndex;
  DoorId=DoorQueue[DoorIndex];
  bDoorOk=true;
  DoorEvidence.Reset();
  DoorStarted=FPlatformTime::Seconds();
  Id=0;
  Centre=FVector2D::ZeroVector;Axis=FVector2D(1,0);Across=FVector2D(0,1);
  HalfDepth=0;HalfWidth=0;
  SideA=SideB=FarA=FarB=Target=LastPos=FVector::ZeroVector;
  bHaveLast=bInDoorway=bShot1=bShot2=bActed=false;
  bFarA=bFarB=bSwapped=false;
  CaughtFor=ActedAt=S0=0;FirstRouteAfter=-1;MinGap=1e9;
  Teleports=Crossings=LateCrossings=LastSide=UnsticksAt=ReplansAt=PlansAt=0;
  PlayerSpots.Reset();SpotTry=0;
  Stage=EStage::Setup;
  return;
 }
 Finish(bMultiDoor?(bOk?TEXT("all doors passed"):TEXT("one or more doors failed")):Why);
}

void FS47AlienDoorTest::Finish(const FString& Why)
{
 if(bDone)return;bDone=true;
 if(!bOk&&!bMultiDoor)FloorScan(TEXT("at the failure"));
 if(FS47RoswellGroup* G=Group();G&&Id>0)G->TestErrand(Id,TOptional<FVector>());
 if(M&&M->Night&&M->Night->Glimpses)M->Night->Glimpses->DevClear();
 // the doors as they were before the test
 if(M&&M->Web)for(const TPair<FString,bool>& D:DoorsBefore)M->Web->SetDoorById(D.Key,D.Value,true);
 const FString DoorSummary=bMultiDoor?TEXT("all"):DoorId;
 UE_LOG(LogTemp,Display,TEXT("S47: alien door test %s: %s (door %s, s47.alien.DoorPass2 %d, s47.alien.DoorUnstick %d, s47.alien.RampFoot %d, far side %d)"),bOk?TEXT("PASS"):TEXT("FAIL"),*Why,*DoorSummary,
  S47AlienDoorTestLocal::CvarInt(TEXT("s47.alien.DoorPass2")),S47AlienDoorTestLocal::CvarInt(TEXT("s47.alien.DoorUnstick")),S47AlienDoorTestLocal::CvarInt(TEXT("s47.alien.RampFoot")),FarSide);
 auto O=S47J::New();
 S47J::Set(O,TEXT("status"),bOk?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("door"),DoorSummary);
 S47J::Set(O,TEXT("doorPass2"),S47AlienDoorTestLocal::CvarInt(TEXT("s47.alien.DoorPass2")));
 S47J::Set(O,TEXT("doorUnstick"),S47AlienDoorTestLocal::CvarInt(TEXT("s47.alien.DoorUnstick")));
 S47J::Set(O,TEXT("rampFoot"),S47AlienDoorTestLocal::CvarInt(TEXT("s47.alien.RampFoot")));S47J::Set(O,TEXT("farSide"),FarSide);
 if(bMultiDoor)O->SetArrayField(TEXT("doors"),DoorResults);
 O->SetArrayField(TEXT("evidence"),Evidence);
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile at SARO; every other web door shut, this one opened; one small body (the developer's spawn, its Tripo skin) walked by a test errand that uses only its own routes, steps and doorway rules; the doors opened and shut by the web's own calls (the player's toggle once, then a swinging scripted close)."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: the body's errand replaces its own choices; the player stands still and only looks; the pictures are not judged by the test."));
 IFileManager::Get().MakeDirectory(*Root,true);
 FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,bOk?0:1);
}

void FS47AlienDoorTest::LookAt(const FVector& T)
{
 if(!M||!M->Player)return;
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 const FVector D=T-Eye;
 M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Clamp(FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size()),-1.2,1.2);
}

double FS47AlienDoorTest::AlongOf(const FVector& P) const { return FVector2D::DotProduct(FVector2D(P.X,P.Z)-Centre,Axis); }
double FS47AlienDoorTest::AcrossOf(const FVector& P) const { return FVector2D::DotProduct(FVector2D(P.X,P.Z)-Centre,Across); }
double FS47AlienDoorTest::GapToDoorway(const FVector& P) const
{
 const double Dx=FMath::Max(0.,FMath::Abs(AlongOf(P))-HalfDepth);
 const double Dy=FMath::Max(0.,FMath::Abs(AcrossOf(P))-HalfWidth);
 return FMath::Sqrt(Dx*Dx+Dy*Dy);
}
bool FS47AlienDoorTest::InDoorway(const FVector& P,double Grow) const
{
 return FMath::Abs(AlongOf(P))<=HalfDepth+Grow&&FMath::Abs(AcrossOf(P))<=HalfWidth+Grow;
}
int32 FS47AlienDoorTest::SideOf(const FVector& P,int32 Was) const
{
 const double S=AlongOf(P);
 return S>.08?1:S<-.08?-1:Was;
}

void FS47AlienDoorTest::BeginCase(const FVector& To)
{
 FloorScan(*FString::Printf(TEXT("at a case's start (stage %d)"),int32(Stage)));
 FS47RoswellGroup* G=Group();
 const FS47RoswellGroup::FDoorProbe Pr=G?G->TestProbe(Id):FS47RoswellGroup::FDoorProbe();
 Target=To;bHaveLast=false;bInDoorway=false;bShot1=bShot2=false;bActed=false;
 CaughtFor=0;ActedAt=0;S0=0;FirstRouteAfter=-1;MinGap=1e9;Crossings=LateCrossings=0;
 LastSide=SideOf(Pr.Pos,AlongOf(Pr.Pos)>=0?1:-1);
 UnsticksAt=Pr.Unsticks;ReplansAt=Pr.DoorReplans;PlansAt=Pr.ErrandPlans;At=Clock;
 if(G)G->TestErrand(Id,To,1.2);
}

bool FS47AlienDoorTest::Watch(double Dt,const TCHAR* Case)
{
 FS47RoswellGroup* G=Group();
 const FS47RoswellGroup::FDoorProbe Pr=G?G->TestProbe(Id):FS47RoswellGroup::FDoorProbe();
 if(!Pr.bFound){Line(false,Case,TEXT("the body is gone"));return false;}
 if(bHaveLast&&Dt>0)
 {
  // a run (2.8 m/s) over the frame's capped step, and a little for the planted height. D220 run (south door: «a jump of 0.26 m in one
  // frame (0.019 s)», 0.26 m along its route to side A as the grid was read): the step read here was made in the group's update of the
  // frame before (FS47DevEvents::Step runs after this test in US47Main::Tick), with that frame's Dt, not this one's: the longer of the two.
  const double StepDt=FMath::Max(Dt,PrevDt);
  const double Moved=FVector::Dist(Pr.Pos,LastPos),Most=3.2*FMath::Min(StepDt,.25)+.12;
  if(Moved>Most){++Teleports;Line(false,Case,FString::Printf(TEXT("a jump of %.2f m in one frame (%.3f s, at most %.2f) from %s to %s"),Moved,StepDt,Most,*LastPos.ToCompactString(),*Pr.Pos.ToCompactString()));}
 }
 LastPos=Pr.Pos;bHaveLast=true;
 CaughtFor=(Pr.bFreeing||!Pr.bStandable)?CaughtFor+Dt:0.;
 if(CaughtFor>S47AlienDoorTestLocal::CaughtLimit)
 {
  Line(false,Case,FString::Printf(TEXT("caught for %.1f s at %s (freeing %d, may stand %d, along %.2f across %.2f)"),CaughtFor,*Pr.Pos.ToCompactString(),int32(Pr.bFreeing),int32(Pr.bStandable),AlongOf(Pr.Pos),AcrossOf(Pr.Pos)));
  return false;
 }
 const int32 Side=SideOf(Pr.Pos,LastSide);
 if(Side!=LastSide&&FMath::Abs(AcrossOf(Pr.Pos))<=HalfWidth+.4)
 {
  ++Crossings;
  if(bActed&&Clock-ActedAt>2.5)++LateCrossings;
  UE_LOG(LogTemp,Display,TEXT("S47: alien door test: %s crossed the doorway to side %d at %s (%.1f s into the case, door open %d)"),Case,Side,*Pr.Pos.ToCompactString(),Clock-At,
   int32(M->Web->IsDoorOpen(M->Web->DoorItemOf(DoorId))));
 }
 LastSide=Side;
 if(InDoorway(Pr.Pos))bInDoorway=true;
 return Teleports==0;
}

void FS47AlienDoorTest::StandAt(const FVector2D& Spot)
{
 AS47Walker& P=*M->Player;
 P.bHeadMotion=false;P.Place(Spot.X,Spot.Y,0);P.SettleOnFloor();
 const FVector EyeUE=S47Three::ToUE(Spot.X,P.FloorY+P.Eye,Spot.Y);
 FVector Aim(Centre.X,SideA.Y+1.,Centre.Y);
 if(UWorld* W=M&&M->Web?M->Web->GetWorld():nullptr)
 {
  const FCollisionQueryParams Q(SCENE_QUERY_STAT(S47AlienDoorTest),true);
  auto Blocked=[&](const FVector& TargetThree)->bool
  {
   FHitResult Hit;
   return W->LineTraceSingleByChannel(Hit,EyeUE,S47Three::ToUE(TargetThree.X,TargetThree.Y+.6,TargetThree.Z),ECC_Visibility,Q);
  };
  if(Blocked(FVector(Centre.X,SideA.Y,Centre.Y)))
  {
   const FVector Near=FVector2D::DistSquared(Spot,FVector2D(SideA.X,SideA.Z))<=FVector2D::DistSquared(Spot,FVector2D(SideB.X,SideB.Z))?SideA:SideB;
   const FVector Far=Near.Equals(SideA)?SideB:SideA;
   if(!Blocked(Near))Aim=FVector(Near.X,Near.Y+1.,Near.Z);
   else if(!Blocked(Far))Aim=FVector(Far.X,Far.Y+1.,Far.Z);
  }
 }
 LookAt(Aim);
}

void FS47AlienDoorTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 PrevDt=LastStepDt;LastStepDt=FMath::Max(0.,Dt);
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=DoorStarted=Now;IFileManager::Get().MakeDirectory(*Root,true);
  FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-DoorStarted>540){Line(false,TEXT("test"),FString::Printf(TEXT("timed out at stage %d"),int32(Stage)));CompleteDoor(TEXT("timed out"));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->World||M->Flow->bStarting||S47Startup::Blocking()||M->Mode!=US47Main::EMode::Play)return;
 Clock+=FMath::Max(0.,Dt);
 FS47RoswellGroup* G=Group();
 const FString Item=M->Web->DoorItemOf(DoorId);
 switch(Stage)
 {
 case EStage::Wait:
 {
  if(M->World->bDriving)M->World->StopDriving();
  if(M->Web->Area()!=TEXT("saro")){M->World->Enter(TEXT("saro"));At=Clock;return;}
  if(M->Freeform->Director)M->Freeform->Director->TestHush(true); // the test's own doings alone
  if(Clock-At<3)return;
  DoorStarted=Now;
  Stage=EStage::Setup;return;
 }
 case EStage::Setup:
 {
  if(!G||!M->Night->Glimpses->HasNativeBody()){Line(false,TEXT("setup"),TEXT("no native small body (FS47Glimpses::HasNativeBody)"));CompleteDoor(TEXT("no body"));return;}
  const TArray<FS47Rect> Zones=M->Web->DoorZoneRects(DoorId);
  if(Zones.IsEmpty()||Item.IsEmpty()){Line(false,TEXT("setup"),FString::Printf(TEXT("no door '%s' with a walk zone"),*DoorId));CompleteDoor(TEXT("no door"));return;}
  FBox2D Box(ForceInit);
  for(const FS47Rect& R:Zones){Box+=FVector2D(R.MinX,R.MinZ);Box+=FVector2D(R.MaxX,R.MaxZ);}
  // the way through a door's walk is its long side (FS47DevWaves' doors read so)
  const FVector2D Size=Box.GetSize();const bool bAlongX=Size.X>=Size.Y;
  Axis=bAlongX?FVector2D(1,0):FVector2D(0,1);Across=bAlongX?FVector2D(0,1):FVector2D(1,0);
  HalfDepth=.5*(bAlongX?Size.X:Size.Y);HalfWidth=.5*(bAlongX?Size.Y:Size.X);Centre=Box.GetCenter();
  if(!bHaveDoorsBefore){DoorsBefore=M->Web->DoorStates();bHaveDoorsBefore=true;}
  M->Web->CloseAllDoors();M->Web->SetDoorById(DoorId,true,true);
  AS47Walker& P=*M->Player;
  G->TestIgnoreNow(); // (the doors' use boxes looked past, s47.alien.DoorPass3, as the body's own queries will)
  // D221 run (south door: side B 1.9 m past the doorway, behind the corridor's far wall, so no way there): each point on a straight
  // walk a body may take from the one before it (the doorway's middle, then the near point), the nearest first.
  auto PlaceAt=[&](const FVector2D& Q)->TOptional<FVector>
  {
   TArray<double,TInlineAllocator<4>> Ys;
   if(P.Floor){const double Fl=P.Floor(Q.X,Q.Y);if(FMath::IsFinite(Fl))Ys.Add(Fl);}
   Ys.Add(P.FloorY);Ys.Add(P.FloorY+.5);Ys.Add(P.FloorY-.5);
   for(const double Y:Ys)if(const TOptional<FVector> Got=G->TestPlace(FVector(Q.X,Y,Q.Y)))return Got;
   return TOptional<FVector>();
  };
  // the doorway's middle, or the nearest place along its way through where a body may stand (the exit's middle is by its leaf)
  TOptional<FVector> Mid;
  for(const double K:{0.,.2,-.2,.4,-.4,.6,-.6,.8,-.8})if(!Mid)Mid=PlaceAt(Centre+Axis*K);
  auto Place=[&](int32 Side,std::initializer_list<double> Ds,const TOptional<FVector>& From)->TOptional<FVector>
  {
   if(!From)return TOptional<FVector>();
   for(const double D:Ds)
    if(const TOptional<FVector> Got=PlaceAt(Centre+Axis*double(Side)*(HalfDepth+D));Got&&G->TestWalk(*From,*Got))return Got;
   return TOptional<FVector>();
  };
  auto PlaceOff=[&](const TOptional<FVector>& From,std::initializer_list<double> Offs)->TOptional<FVector>
  {
   if(!From)return TOptional<FVector>();
   const FVector2D Base(From->X,From->Z);
   for(const double Off:Offs)
    if(const TOptional<FVector> Got=PlaceAt(Base+Across*Off);Got&&G->TestWalk(*From,*Got))return Got;
   return TOptional<FVector>();
  };
  static constexpr double CorridorMouthDs[]={0.10,-0.05,-0.15,-0.25,-0.35,-0.45,-0.55,-0.65,-0.75,-0.85};
  static constexpr double CorridorOffs[]={0.85,-0.85,1.2,-1.2,1.6,-1.6,2.2,-2.2,2.8,-2.8};
  auto FindMouth=[&](const FVector2D& Mouth2D,const FVector& From)->TOptional<FVector>
  {
   TOptional<FVector> FirstStandable;
   for(const double K:{0.,0.15,-0.15})
   {
    if(K!=0.&&FMath::Abs(K)>FMath::Max(0.,HalfWidth-0.25))continue;
    if(const TOptional<FVector> Cand=PlaceAt(Mouth2D+Across*K))
    {
     if(!FirstStandable)FirstStandable=Cand;
     if(G->TestWalk(From,*Cand))return Cand;
    }
   }
   return FirstStandable;
  };
  auto PlaceCorridorSide=[&](int32 Side,const TOptional<FVector>& From)->TOptional<FVector>
  {
   if(!From)return TOptional<FVector>();
   TArray<FVector> ReachableMouths,ValidSpots;
   for(const double MouthD:CorridorMouthDs)
   {
    const FVector2D Mouth2D=Centre+Axis*double(Side)*(HalfDepth+MouthD);
    const TOptional<FVector> MouthPt=FindMouth(Mouth2D,*From);
    const bool bFromMouth=MouthPt&&G->TestWalk(*From,*MouthPt);
    if(bFromMouth)ReachableMouths.Add(*MouthPt);
    for(const double Off:CorridorOffs)
    {
     if(FMath::Abs(Off)<HalfWidth+0.55)continue;
     const TOptional<FVector> Got=PlaceAt(Mouth2D+Across*Off);
     if(!Got||SideOf(*Got,0)!=Side||InDoorway(*Got))continue;
     if(G->TestWalk(*From,*Got)||(bFromMouth&&G->TestWalk(*MouthPt,*Got)))return Got;
     ValidSpots.Add(*Got);
    }
   }
   for(const FVector& Mouth:ReachableMouths)for(const FVector& Spot:ValidSpots)if(G->TestWalk(Mouth,Spot))return Spot;
   return TOptional<FVector>();
  };
  // Tight interiors (e.g. records work table) can block .35+ past HalfDepth; keep .20/.12 as last resort.
  // T-junction doors (e.g. recordsDoor opening into the E-W corridor across from the hall dresser)
  // may have no straight-ahead spot past the opposite wall/furniture; fall back laterally along the corridor.
  TOptional<FVector> A=Place(-1,{.35,.5,.7,.9,1.2,1.5,.20,.12},Mid),B=Place(1,{.35,.5,.7,.9,1.2,1.5,.20,.12},Mid);
  if(!A)A=PlaceCorridorSide(-1,Mid);
  if(!B)B=PlaceCorridorSide(1,Mid);
  TOptional<FVector> FA=Place(-1,{3.5,3.,4.2,2.6,5.,6.},A),FB=Place(1,{3.5,3.,4.2,2.6,5.,6.},B);
  if(!FA)FA=PlaceOff(A,{3.5,-3.5,3.,-3.,4.2,-4.2,2.6,-2.6});
  if(!FB)FB=PlaceOff(B,{3.5,-3.5,3.,-3.,4.2,-4.2,2.6,-2.6});
  bFarA=FA.IsSet();bFarB=FB.IsSet();
  if(!Mid)UE_LOG(LogTemp,Display,TEXT("S47: alien door test: the doorway's middle is no place a body may stand"));
  UE_LOG(LogTemp,Display,TEXT("S47: alien door test: door %s (%s), doorway centre %.2f %.2f, through along %s, %.2f deep, %.2f wide; side A %s, side B %s, far A %s, far B %s"),
   *DoorId,*Item,Centre.X,Centre.Y,bAlongX?TEXT("X"):TEXT("Z"),2*HalfDepth,2*HalfWidth,A?*A->ToCompactString():TEXT("none"),B?*B->ToCompactString():TEXT("none"),
   FA?*FA->ToCompactString():TEXT("none"),FB?*FB->ToCompactString():TEXT("none"));
  if(!A||!B)
  {
   // why not: straight-ahead and T-junction corridor standable candidates and TestWalkWhy from the middle
   for(const int32 Side:{-1,1})if(!(Side<0?A:B)&&Mid)
   {
    bool bAnyStraight=false;
    for(const double D:{.35,.5,.7,.9,1.2,1.5,.20,.12})
     if(const TOptional<FVector> Q=PlaceAt(Centre+Axis*double(Side)*(HalfDepth+D)))
     {
      UE_LOG(LogTemp,Display,TEXT("S47: alien door test: side %d straight at %s from middle %s: %s"),Side,*Q->ToCompactString(),*Mid->ToCompactString(),*G->TestWalkWhy(*Mid,*Q));
      bAnyStraight=true;break;
     }
    if(!bAnyStraight)UE_LOG(LogTemp,Display,TEXT("S47: alien door test: side %d straight: no standable candidate"),Side);
    TOptional<FVector> DiagMouth;
    int32 MouthLogs=0,CorridorLogs=0;
    for(const double MouthD:CorridorMouthDs)
    {
     const FVector2D Mouth2D=Centre+Axis*double(Side)*(HalfDepth+MouthD);
     const TOptional<FVector> MouthPt=FindMouth(Mouth2D,*Mid);
     if(MouthPt)
     {
      const bool bReach=G->TestWalk(*Mid,*MouthPt);
      if(!DiagMouth||(bReach&&!G->TestWalk(*Mid,*DiagMouth)))DiagMouth=MouthPt;
      if(MouthLogs++<4)
       UE_LOG(LogTemp,Display,TEXT("S47: alien door test: side %d corridor mouth (d=%.2f) %s from middle %s: %s"),
        Side,MouthD,*MouthPt->ToCompactString(),*Mid->ToCompactString(),*G->TestWalkWhy(*Mid,*MouthPt));
     }
     for(const double Off:CorridorOffs)
     {
      if(CorridorLogs>=6||FMath::Abs(Off)<HalfWidth+0.55)continue;
      const TOptional<FVector> Got=PlaceAt(Mouth2D+Across*Off);
      if(!Got||SideOf(*Got,0)!=Side||InDoorway(*Got))continue;
      const TOptional<FVector>& RefMouth=MouthPt?MouthPt:DiagMouth;
      const FString ViaMouth=RefMouth?G->TestWalkWhy(*RefMouth,*Got):TEXT("no standable mouth");
      UE_LOG(LogTemp,Display,TEXT("S47: alien door test: side %d corridor lateral (d=%.2f off=%.2f) %s: from middle=%s; from mouth=%s"),
       Side,MouthD,Off,*Got->ToCompactString(),*G->TestWalkWhy(*Mid,*Got),*ViaMouth);
      ++CorridorLogs;
     }
    }
    if(MouthLogs==0&&CorridorLogs==0)
     UE_LOG(LogTemp,Display,TEXT("S47: alien door test: side %d corridor: no standable mouth or lateral candidate"),Side);
   }
  }
  if(!A||!B){Line(false,TEXT("setup"),TEXT("no place a body may stand on one side of the doorway"));CompleteDoor(TEXT("no sides"));return;}
  SideA=*A;SideB=*B;FarA=FA?*FA:SideA;FarB=FB?*FB:SideB;
  FloorScan(TEXT("at setup"));
  // the player a few metres off the doorway, to one side of the way through, looking at it: side A first, then side B
  // Include lateral corridor spots (for T-junction doors like records where straight spots land behind sealed doors/walls)
  // and prioritise spots that actually have line of sight to SideA or SideB.
  PlayerSpots.Reset();SpotTry=0;
  TArray<FVector2D> ClearSpots,OtherSpots;
  auto HasSight=[&](const FVector2D& FromXZ,const FVector& TargetThree)->bool
  {
   UWorld* W=M->Web->GetWorld();
   if(!W)return true;
   const double FromY=(P.Floor&&FMath::IsFinite(P.Floor(FromXZ.X,FromXZ.Y)))?P.Floor(FromXZ.X,FromXZ.Y):SideA.Y;
   FHitResult Hit;
   const FCollisionQueryParams SightQ(SCENE_QUERY_STAT(S47AlienDoorTest),true);
   return !W->LineTraceSingleByChannel(Hit,S47Three::ToUE(FromXZ.X,FromY+1.4,FromXZ.Y),S47Three::ToUE(TargetThree.X,TargetThree.Y+.6,TargetThree.Z),ECC_Visibility,SightQ);
  };
  auto TrySpot=[&](const FVector2D& Q)
  {
   if(!P.Walkable(Q.X,Q.Y))return;
   if(HasSight(Q,SideA)||HasSight(Q,SideB))ClearSpots.Add(Q);
   else OtherSpots.Add(Q);
  };
  for(const int32 Side:{-1,1})for(const double D:{4.5,3.5,5.5})for(const double Off:{1.8,-1.8,2.6,-2.6,0.})
   TrySpot(Centre+Axis*double(Side)*(HalfDepth+D)+Across*Off);
  for(const int32 Side:{-1,1})for(const double D:{.2,.4,.8})for(const double Off:{4.5,-4.5,3.5,-3.5,2.5,-2.5})
   TrySpot(Centre+Axis*double(Side)*(HalfDepth+D)+Across*Off);
  PlayerSpots=MoveTemp(ClearSpots);
  PlayerSpots.Append(MoveTemp(OtherSpots));
  if(PlayerSpots.IsEmpty()){Line(false,TEXT("setup"),TEXT("nowhere for the player to stand by the door"));CompleteDoor(TEXT("no player place"));return;}
  // D220 run (exit door: «no small one could be made»): the spawn was asked in the same frame the player was placed, so its view and
  // sight test came from the camera where the player stood before (inside SARO). Placed now, the spawn asked a second later (Spawn).
  StandAt(PlayerSpots[0]);M->Night->Glimpses->DevClear();
  Stage=EStage::Spawn;At=Clock;return;
 }
 case EStage::Spawn:
 {
  if(Clock-At<1.)return;
  if(M->Night->Glimpses->DevSpawn(1,FS47RoswellBrain::EMode::Stand)<1)
  {
   const FVector2D Tried=PlayerSpots[SpotTry];
   UE_LOG(LogTemp,Display,TEXT("S47: alien door test: no small one could be made from %.2f %.2f (spot %d of %d)"),Tried.X,Tried.Y,SpotTry+1,PlayerSpots.Num());
   if(++SpotTry>=FMath::Min(PlayerSpots.Num(),10)){Line(false,TEXT("setup"),FString::Printf(TEXT("no small one could be made by the door from %d places of the player, a second after each"),SpotTry));CompleteDoor(TEXT("no spawn"));return;}
   StandAt(PlayerSpots[SpotTry]);At=Clock;return;
  }
  const TArray<FS47RoswellGroup::FView> Views=M->Night->Glimpses->Individuals();
  if(Views.IsEmpty()){Line(false,TEXT("setup"),TEXT("the made body is not listed"));CompleteDoor(TEXT("no spawn"));return;}
  Id=Views[0].Id;
  Line(true,TEXT("setup"),FString::Printf(TEXT("one body (%d) made at %s; every other door shut, %s open"),Id,*Views[0].Pos.ToCompactString(),*DoorId));
  Shot(TEXT("00-setup"));
  BeginCase(SideA);Stage=EStage::ToStart;return;
 }
 case EStage::ToStart:
 {
  if(!Watch(Dt,TEXT("to-start"))){CompleteDoor(TEXT("to-start"));return;}
  const FS47RoswellGroup::FDoorProbe Pr=G->TestProbe(Id);
  LookAt(Pr.Pos+FVector(0,.6,0));
  if(S47AlienDoorTestLocal::DoorFlat(Pr.Pos,Target)<S47AlienDoorTestLocal::ReachM){BeginCase(SideB);Stage=EStage::PassAB;return;}
  // D221+ exit run: from the yard where it was made no route to side A was ever taken (a leg on the slope by the ramp refused): the
  // other side is its start instead (the sides swapped), so that the cases are still about the door. Said, not hidden.
  if(Clock-At>12&&Pr.ErrandPlans==PlansAt&&!bSwapped)
  {
   UE_LOG(LogTemp,Display,TEXT("S47: alien door test: no route to side A in 12 s (the way: %s); side B is the start instead"),*G->TestWhy(Id,Target));
   Swap(SideA,SideB);Swap(FarA,FarB);Swap(bFarA,bFarB);Axis=-Axis;Across=-Across;bSwapped=true;
   BeginCase(SideA);return;
  }
  if(Clock-At>45){UE_LOG(LogTemp,Display,TEXT("S47: alien door test: the way: %s"),*G->TestWhy(Id,Target));Line(false,TEXT("to-start"),FString::Printf(TEXT("did not reach side A in 45 s: at %s, %d route points left, %d routes asked"),*Pr.Pos.ToCompactString(),Pr.RouteLeft,Pr.ErrandPlans));CompleteDoor(TEXT("to-start"));}
  return;
 }
 case EStage::PassAB:
 case EStage::PassBA:
 {
  const bool bAB=Stage==EStage::PassAB;
  const TCHAR* Case=bAB?TEXT("pass-ab"):TEXT("pass-ba");
  if(!Watch(Dt,Case)){CompleteDoor(Case);return;}
  const FS47RoswellGroup::FDoorProbe Pr=G->TestProbe(Id);
  LookAt(Pr.Pos+FVector(0,.6,0));
  if(bInDoorway&&!bShot1){Shot(bAB?TEXT("01-pass-ab"):TEXT("02-pass-ba"));bShot1=true;}
  if(S47AlienDoorTestLocal::DoorFlat(Pr.Pos,Target)<S47AlienDoorTestLocal::ReachM)
  {
   Line(bInDoorway&&Pr.Unsticks==UnsticksAt&&Crossings>=1,Case,FString::Printf(TEXT("through the open doorway %s in %.1f s (in the doorway %d, crossed %d, freed from it %d times, %d routes asked)"),
    bAB?TEXT("from side A to B"):TEXT("from side B to A"),Clock-At,int32(bInDoorway),Crossings,Pr.Unsticks-UnsticksAt,Pr.ErrandPlans-PlansAt));
   if(bAB){BeginCase(SideA);Stage=EStage::PassBA;}
   else{BeginCase(SideB);Stage=EStage::ShutOnIt;}
   return;
  }
  if(Clock-At>30){UE_LOG(LogTemp,Display,TEXT("S47: alien door test: the way: %s"),*G->TestWhy(Id,Target));Line(false,Case,FString::Printf(TEXT("not through in 30 s: at %s (along %.2f), %d route points left, %d routes asked, freed %d, last refused step: %s"),*Pr.Pos.ToCompactString(),AlongOf(Pr.Pos),Pr.RouteLeft,Pr.ErrandPlans-PlansAt,Pr.Unsticks-UnsticksAt,Pr.StepWhy.IsEmpty()?TEXT("none"):*Pr.StepWhy));CompleteDoor(Case);}
  return;
 }
 case EStage::ShutOnIt:
 {
  if(!Watch(Dt,TEXT("shut-on-it"))){CompleteDoor(TEXT("shut-on-it"));return;}
  const FS47RoswellGroup::FDoorProbe Pr=G->TestProbe(Id);
  LookAt(Pr.Pos+FVector(0,.6,0));
  if(!bActed)
  {
   // (D221+ south run: acted at along -0.64, short of the leaf, and the player's close went through, rightly: the threshold box the
   // close is refused by, FS47RoswellGroup::DoorOccupied, is the door's own item box. Acted with the body's feet over it.)
   bool bOverLeaf=false;
   for(const FBox& T:M->Web->DoorwayBoxes(M->Web->Area()))
   {
    const FVector2D C2(T.GetCenter().X,T.GetCenter().Z);
    if(!InDoorway(FVector(C2.X,0,C2.Y),.3))continue;
    bOverLeaf|=Pr.Pos.X>=T.Min.X-.10&&Pr.Pos.X<=T.Max.X+.10&&Pr.Pos.Z>=T.Min.Z-.10&&Pr.Pos.Z<=T.Max.Z+.10;
   }
   if(InDoorway(Pr.Pos,-.05)&&bOverLeaf)
   {
    bActed=true;ActedAt=Clock;S0=AlongOf(Pr.Pos);
    // the player's own close first (as a player does it from where they stand): refused while a body stands in the doorway
    const bool bToggled=M->Web->ToggleDoor(Item);
    const bool bRefused=!bToggled&&M->Web->IsDoorOpen(Item);
    Line(bRefused,TEXT("shut-on-it"),FString::Printf(TEXT("the player's close is %s while the body stands in the doorway at along %.2f (FS47RoswellGroup::DoorOccupied)"),bRefused?TEXT("refused"):TEXT("NOT refused"),S0));
    // then a scripted close (a happening, the door loop): no such guard; the leaf swings shut on it
    if(M->Web->IsDoorOpen(Item))M->Web->SetDoorOpen(DoorId,false,false);
    UE_LOG(LogTemp,Display,TEXT("S47: alien door test: the door %s shut on the body at %s (along %.2f, side %d)"),*DoorId,*Pr.Pos.ToCompactString(),S0,LastSide);
   }
   else if(Clock-At>30){Line(false,TEXT("shut-on-it"),TEXT("the body never stood in the doorway within 30 s"));CompleteDoor(TEXT("shut-on-it"));}
   return;
  }
  const double Since=Clock-ActedAt;
  if(Since>.5&&!bShot1){Shot(TEXT("03-shut-on-it"));bShot1=true;}
  if(Since>3.&&!bShot2){Shot(TEXT("04-out-of-door"));bShot2=true;}
  if(Since<S47AlienDoorTestLocal::WatchAfter)return;
  // free: it may stand where it stands (the shut leaf and the doorway's shut walk refuse a body in them), and is not being freed.
  // D221 south run: the door's walk zone overlaps the rooms' at its ends, so a body freed into the room can still lie within its box.
  const bool bFree=Pr.bStandable&&!Pr.bFreeing;
  const int32 End=SideOf(Pr.Pos,0);
  Line(bFree&&LateCrossings==0&&Crossings<=1&&!M->Web->IsDoorOpen(Item),TEXT("shut-on-it"),FString::Printf(TEXT("out of the doorway and free %.0f s after the door shut on it (may stand %d, freeing %d, in the doorway %d), freed %d times, turned back %d, crossed %d (%d after 2.5 s), shut at along %.2f, now along %.2f (side %d), door shut %d"),
   S47AlienDoorTestLocal::WatchAfter,int32(Pr.bStandable),int32(Pr.bFreeing),int32(InDoorway(Pr.Pos,-.02)),Pr.Unsticks-UnsticksAt,Pr.TurnBacks,Crossings,LateCrossings,S0,AlongOf(Pr.Pos),End,int32(!M->Web->IsDoorOpen(Item))));
  // on to the other side of the shut door: no way there (every door shut); then the door opens
  BeginCase(End>=0?SideA:SideB);Stage=EStage::OpenReplan;return;
 }
 case EStage::OpenReplan:
 {
  if(!Watch(Dt,TEXT("open-replan"))){CompleteDoor(TEXT("open-replan"));return;}
  const FS47RoswellGroup::FDoorProbe Pr=G->TestProbe(Id);
  LookAt(Pr.Pos+FVector(0,.6,0));
  if(!bActed)
  {
   if(Clock-At<4.)return;
   Line(Crossings==0,TEXT("open-replan"),FString::Printf(TEXT("the door shut, asked to the other side: it stays (crossed %d, %d routes asked in 4 s, %d route points held, at along %.2f)"),Crossings,Pr.ErrandPlans-PlansAt,Pr.RouteLeft,AlongOf(Pr.Pos)));
   bActed=true;ActedAt=Clock;Crossings=0;PlansAt=Pr.ErrandPlans;ReplansAt=Pr.DoorReplans;
   M->Web->SetDoorOpen(DoorId,true,false);
   return;
  }
  if(FirstRouteAfter<0&&Pr.ErrandPlans>PlansAt)FirstRouteAfter=Clock-ActedAt;
  if(bInDoorway&&!bShot1){Shot(TEXT("05-through-after-open"));bShot1=true;}
  if(S47AlienDoorTestLocal::DoorFlat(Pr.Pos,Target)<S47AlienDoorTestLocal::ReachM)
  {
   Line(bInDoorway&&Crossings>=1,TEXT("open-replan"),FString::Printf(TEXT("the door opened: a way asked %.2f s after, through it in %.1f s (in the doorway %d, door replans %d)"),
    FirstRouteAfter,Clock-ActedAt,int32(bInDoorway),Pr.DoorReplans-ReplansAt));
   // a few metres off the door on a side that has room for it (the body's own first), then at the door from there
   if(!bFarA&&!bFarB){Line(false,TEXT("shut-ahead"),TEXT("no place a few metres off the doorway on a reachable walk on either side"));CompleteDoor(TEXT("shut-ahead"));return;}
   // (-S47AlienDoorTestFar=A|B: that side's far point when it has one, A and B as logged at setup, before any swap of the sides)
   const int32 WantFar=bSwapped?-FarSide:FarSide;
   if(WantFar<0&&bFarA){UE_LOG(LogTemp,Display,TEXT("S47: alien door test: shut-ahead from far A %s"),*FarA.ToCompactString());BeginCase(FarA);Stage=EStage::ShutAheadGo;return;}
   if(WantFar>0&&bFarB){UE_LOG(LogTemp,Display,TEXT("S47: alien door test: shut-ahead from far B %s"),*FarB.ToCompactString());BeginCase(FarB);Stage=EStage::ShutAheadGo;return;}
   BeginCase((SideOf(Pr.Pos,0)>=0&&bFarB)||!bFarA?FarB:FarA);Stage=EStage::ShutAheadGo;return;
  }
  if(Clock-ActedAt>30){UE_LOG(LogTemp,Display,TEXT("S47: alien door test: the way: %s"),*G->TestWhy(Id,Target));Line(false,TEXT("open-replan"),FString::Printf(TEXT("not through 30 s after the door opened: at %s (along %.2f), first way asked after %.2f s, %d route points left, %d routes asked, freeing %d, last refused step: %s"),*Pr.Pos.ToCompactString(),AlongOf(Pr.Pos),FirstRouteAfter,Pr.RouteLeft,Pr.ErrandPlans-PlansAt,int32(Pr.bFreeing),Pr.StepWhy.IsEmpty()?TEXT("none"):*Pr.StepWhy));CompleteDoor(TEXT("open-replan"));}
  return;
 }
 case EStage::ShutAheadGo:
 {
  if(!Watch(Dt,TEXT("shut-ahead"))){CompleteDoor(TEXT("shut-ahead"));return;}
  const FS47RoswellGroup::FDoorProbe Pr=G->TestProbe(Id);
  LookAt(Pr.Pos+FVector(0,.6,0));
  // Wait until the outgoing route is actually consumed. Changing the errand
  // while it still has a point can leave the body walking away from the door.
  if(Pr.RouteLeft==0&&S47AlienDoorTestLocal::DoorFlat(Pr.Pos,Target)<S47AlienDoorTestLocal::ReachM){BeginCase(SideOf(Pr.Pos,0)>=0?SideA:SideB);Stage=EStage::ShutAhead;return;}
  if(Clock-At>30){UE_LOG(LogTemp,Display,TEXT("S47: alien door test: the way: %s"),*G->TestWhy(Id,Target));Line(false,TEXT("shut-ahead"),FString::Printf(TEXT("did not reach a few metres off the door in 30 s: at %s, %d route points left, %d routes asked, freeing %d, last refused step: %s"),*Pr.Pos.ToCompactString(),Pr.RouteLeft,Pr.ErrandPlans-PlansAt,int32(Pr.bFreeing),Pr.StepWhy.IsEmpty()?TEXT("none"):*Pr.StepWhy));CompleteDoor(TEXT("shut-ahead"));}
  return;
 }
 case EStage::ShutAhead:
 {
  const double PreviousGap=bHaveLast?GapToDoorway(LastPos):-1.;
  if(!Watch(Dt,TEXT("shut-ahead"))){CompleteDoor(TEXT("shut-ahead"));return;}
  const FS47RoswellGroup::FDoorProbe Pr=G->TestProbe(Id);
  LookAt(FVector(Centre.X,Pr.Pos.Y+.8,Centre.Y));
  const double Gap=GapToDoorway(Pr.Pos);
  if(!bActed)
  {
   if(Gap>.8&&Gap<2.5&&Pr.RouteLeft>0&&Pr.ErrandPlans>PlansAt&&Gap<PreviousGap&&M->Web->IsDoorOpen(Item))
   {
    bActed=true;ActedAt=Clock;S0=AlongOf(Pr.Pos);ReplansAt=Pr.DoorReplans;PlansAt=Pr.ErrandPlans;Crossings=0;
    M->Web->SetDoorOpen(DoorId,false,false);
    UE_LOG(LogTemp,Display,TEXT("S47: alien door test: the door %s shut %.2f m ahead of the body walking at it (%d route points left), returning %.5f -> %.5f m"),*DoorId,Gap,Pr.RouteLeft,PreviousGap,Gap);
    Shot(TEXT("06-shut-ahead"));
   }
   else if(Clock-At>20){Line(false,TEXT("shut-ahead"),FString::Printf(TEXT("never walked at the door within 20 s (at %.2f m from the doorway, %d route points)"),Gap,Pr.RouteLeft));CompleteDoor(TEXT("shut-ahead"));}
   return;
  }
  if(M->Web->IsDoorOpen(Item)){Line(false,TEXT("shut-ahead"),TEXT("the door did not stay closed ahead of the body"));CompleteDoor(TEXT("shut-ahead"));return;}
  MinGap=FMath::Min(MinGap,Gap);
  const double Since=Clock-ActedAt;
  if(Since>4.&&!bShot1){Shot(TEXT("07-before-shut-door"));bShot1=true;}
  if(Since<S47AlienDoorTestLocal::WatchAfter)return;
  Line(Crossings==0&&Pr.bStandable&&!Pr.bFreeing,TEXT("shut-ahead"),FString::Printf(TEXT("never through the door shut ahead of it (crossed %d), free after %.0f s (may stand %d, freeing %d), came within %.2f m of the doorway after it shut, door replans %d, routes asked %d, turned back %d, freed %d"),
   Crossings,S47AlienDoorTestLocal::WatchAfter,int32(Pr.bStandable),int32(Pr.bFreeing),MinGap,Pr.DoorReplans-ReplansAt,Pr.ErrandPlans-PlansAt,Pr.TurnBacks,Pr.Unsticks-UnsticksAt));
  Stage=EStage::Done;CompleteDoor(TEXT("all cases run"));return;
 }
 case EStage::Done:
 default:
  return;
 }
}
