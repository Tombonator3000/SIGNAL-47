#include "S47CaseEndBeat.h"
#include "S47FarmWorld.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47GreyErrand.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Script.h"
#include "S47ShedSound.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Drive.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47CaseEndBeat,Log,All);

// TOM-1127-02: the closing beat on the site (S47CaseEndBeat.h).
namespace S47Hap
{
 bool Clean(const FString& Text);
 bool Concluding(const FString& Text);
}

static TAutoConsoleVariable<int32> CvCaseEndings2(TEXT("s47.case.Endings2"),1,TEXT("TOM-1127-02: 1 a week case's way out lies on its site by day after its morning (the prints, the tire marks, the things on the ground, the post's glass on the walk), seen once for a thought and a field record (a piece on the case board), and the week-three post leaves a record for ways out B to E as the shed does. 0: as before."));
bool FS47CaseEndBeat::On(){return CvCaseEndings2.GetValueOnAnyThread()!=0;}

namespace S47CaseEndBeatLocal
{
 using EMark=FS47CaseEndBeat::EMark;
 using FMark=FS47CaseEndBeat::FMark;
 constexpr double PrintStep=.42,Gait=.07;
 double HeadingOf(const FVector2D& D){return FMath::Atan2(D.X,D.Y);}
 // Small bare prints walking from A to B, the feet a little apart, every one pointing the way it went.
 void Trail(TArray<FMark>& Out,const FVector2D& A,const FVector2D& B,FRandomStream& R,int32 Most)
 {
  const FVector2D D=B-A;const double Len=D.Size();
  if(Len<.05)return;
  const FVector2D Dir=D/Len,Lat(Dir.Y,-Dir.X);
  const int32 N=FMath::Clamp(int32(Len/PrintStep)+1,1,Most);
  for(int32 I=0;I<N;++I)
  {
   FMark K;K.Kind=EMark::Print;
   K.At=A+Dir*(I*PrintStep)+Lat*((I%2==0?1.:-1.)*Gait+R.FRandRange(-.015f,.015f));
   K.Heading=HeadingOf(Dir)+R.FRandRange(-.12f,.12f);K.Size=R.FRandRange(.92f,1.06f);
   Out.Add(K);
  }
 }
 // Once round a point, walking (tangent), from the side nearest Start.
 void Ring(TArray<FMark>& Out,const FVector2D& C,double Radius,const FVector2D& Start,FRandomStream& R,int32 Count)
 {
  const FVector2D From=Start-C;const double A0=FMath::Atan2(From.Y,From.X);
  for(int32 I=0;I<Count;++I)
  {
   const double A=A0+I*2.*UE_DOUBLE_PI/Count;const double Rr=Radius+(I%2==0?Gait:-Gait);
   FMark K;K.Kind=EMark::Print;K.At=C+FVector2D(FMath::Cos(A),FMath::Sin(A))*Rr;
   K.Heading=HeadingOf(FVector2D(-FMath::Sin(A),FMath::Cos(A)))+R.FRandRange(-.1f,.1f);K.Size=R.FRandRange(.92f,1.06f);
   Out.Add(K);
  }
 }
 // The truck turned hard and driven off: two tire tracks along a curve from where it stood toward Home.
 void Ruts(TArray<FMark>& Out,const FVector2D& Truck,const FVector2D& Home,const FVector2D& Door)
 {
  const FVector2D Away=(Truck-Door).GetSafeNormal();
  const FVector2D P0=Truck,P1=Truck+(Away.IsNearlyZero()?Home:Away)*4.,P2=Truck+Home*11.;
  constexpr int32 N=12;
  for(int32 I=0;I<N;++I)
  {
   const double T=(I+.5)/N,U=1.-T;
   const FVector2D P=P0*(U*U)+P1*(2*U*T)+P2*(T*T);
   const FVector2D Tan=((P1-P0)*(2*U)+(P2-P1)*(2*T)).GetSafeNormal();
   const FVector2D Lat(Tan.Y,-Tan.X);
   for(const double Side:{-.8,.8}){FMark K;K.Kind=EMark::Rut;K.At=P+Lat*Side;K.Heading=HeadingOf(Tan);K.Size=1;Out.Add(K);}
  }
 }
 // The post's glass, out on the walk: thicker by the door.
 void Glass(TArray<FMark>& Out,FRandomStream& R)
 {
  for(int32 I=0;I<16;++I)
  {
   const double Y=.3+3.2*FMath::Square(R.FRand());
   FMark K;K.Kind=EMark::Shard;K.At=FVector2D(R.FRandRange(-1.3f,1.3f)*(.5+Y/3.),Y);K.Heading=R.FRandRange(0.f,6.28f);K.Size=R.FRandRange(.5f,1.3f);
   Out.Add(K);
  }
 }
 const TCHAR* const ShedPlace=TEXT("The Alderete feed shed");
 const TCHAR* const PostPlace=TEXT("The empty post in town");
 const TCHAR* const ShedDamage=TEXT("the door in pieces in the yard, the padlock still locked on its chain");
 const TCHAR* const PostDamage=TEXT("the glass of the door out on the walk, all of it");
}

// ---------------------------------------------------------------- the pure rules
bool FS47CaseEndBeat::Shows(const FS47WeekCase::FState& S,int32 Night,double NightHour)
{
 if(S.Outcome==EOutcome::None||!S.bMorning||S.CaseNight<=0)return false;
 if(S.Phase!=EPhase::Out&&S.Phase!=EPhase::Done)return false;
 if(S.Phase==EPhase::Out&&!S.bSettled)return false;
 if(Night<S.CaseNight||Night>S.CaseNight+KeepNights)return false;
 return Daylight(NightHour);
}
TArray<FS47CaseEndBeat::FMark> FS47CaseEndBeat::Layout(EOutcome O,bool bInPost,int32 Seed,const FVector2D& Home,const FVector2D& Truck)
{
 using namespace S47CaseEndBeatLocal;
 TArray<FMark> Out;
 if(O==EOutcome::None)return Out;
 FRandomStream R(int32(uint32(Seed)*31u+uint32(O)*7u+(bInPost?101u:0u)));
 // review: the way home kept in front of the door, so no trail runs back through the building
 const FVector2D H=FrontOf(Home);
 // Where the truck stood: in front of the door, between five and sixteen metres off it (a point far up the road is no place to walk to).
 FVector2D T=Truck.IsNearlyZero()?FVector2D(3,6):Truck;
 T.Y=FMath::Max(T.Y,2.);
 T=T.GetSafeNormal()*FMath::Clamp(T.Size(),5.,16.);
 const FVector2D Sill(0,.6);
 if(bInPost)Glass(Out,R);
 switch(O)
 {
 case EOutcome::A:
  Trail(Out,Sill,Sill+FVector2D(R.FRandRange(-.6f,.6f),1.5),R,4);
  break;
 case EOutcome::B:
  Trail(Out,Sill,Sill+FVector2D(R.FRandRange(-.6f,.6f),1.5),R,4);
  Ruts(Out,T,H,FVector2D::ZeroVector);
  break;
 case EOutcome::C:
 {
  const FVector2D Dir=(T-Sill).GetSafeNormal();
  const FVector2D Near=T-Dir*2.6;
  Trail(Out,Sill,Near,R,36);
  Ring(Out,T,2.6,Near,R,10);
  // and off the other way from home, still out in front
  Trail(Out,Near,Near+FrontOf(FVector2D(-H.X,H.Y))*4.,R,10);
  break;
 }
 case EOutcome::D:
  if(bInPost)Trail(Out,Sill,Sill+H*14.,R,36);
  else
  {
   // at the shed: along its front first (round the shed, as the morning's record has it), then out the way home
   const FVector2D Corner(H.X>=0?3.:-3.,.8);
   Trail(Out,Sill,Corner,R,8);
   Trail(Out,Corner,Corner+H*12.,R,30);
  }
  break;
 case EOutcome::E:
 {
  const FVector2D Mid(.2,2.7);
  Trail(Out,Sill,Mid-FVector2D(0,1.6),R,3);
  Ring(Out,Mid,1.6,Mid-FVector2D(0,1.6),R,12);
  FMark Lamp;Lamp.Kind=EMark::Lamp;Lamp.At=Mid+FVector2D(.5,-.1);Lamp.Heading=.7;Out.Add(Lamp);
  FMark Page;Page.Kind=EMark::Page;Page.At=Mid+FVector2D(-.45,.25);Page.Heading=-.3;Out.Add(Page);
  break;
 }
 default:break;
 }
 if(Out.Num()>MaxMarks)Out.SetNum(MaxMarks);
 return Out;
}
FVector2D FS47CaseEndBeat::FrontOf(const FVector2D& Home)
{
 const FVector2D H=Home.IsNearlyZero()?FVector2D(0,1):Home.GetSafeNormal();
 return FVector2D(H.X,FMath::Max(FMath::Abs(H.Y),FrontMin)).GetSafeNormal();
}
FString FS47CaseEndBeat::Key(bool bInPost,int32 Night){return FString::Printf(TEXT("weekcase_%s_seen_d%d"),bInPost?TEXT("post"):TEXT("shed"),Night);}
FString FS47CaseEndBeat::Record(EOutcome O,bool bInPost)
{
 using namespace S47CaseEndBeatLocal;
 const FString Head=FString::Printf(TEXT("%s by daylight: %s"),bInPost?PostPlace:ShedPlace,bInPost?PostDamage:ShedDamage);
 switch(O)
 {
 case EOutcome::A:return Head+TEXT(". A few small bare prints out of the doorway, and then none.");
 case EOutcome::B:return Head+TEXT(", and my own tire marks where I turned the truck and drove off. A few small bare prints out of the doorway, and then none.");
 case EOutcome::C:return Head+TEXT(". Small bare prints from the doorway straight to where my truck stood that night, once round it, and away.");
 case EOutcome::D:return Head+(bInPost?TEXT(". Small bare prints through the glass and away down the walk, the way I walked home that night.")
  :TEXT(". Small bare prints from the doorway along the front of the shed, then out toward the fence the way I walked home that night."));
 case EOutcome::E:return Head+TEXT(". My things on the ground by the doorway, small bare prints all round them, none leading away.");
 default:return FString();
 }
}
const TCHAR* FS47CaseEndBeat::Thought(EOutcome O)
{
 switch(O)
 {
 case EOutcome::A:return TEXT("Nobody saw it. It happened anyway.");
 case EOutcome::B:return TEXT("My own tire marks. I drove off and left it to this.");
 case EOutcome::C:return TEXT("It went straight to where the truck stood.");
 case EOutcome::D:return TEXT("It went the way I walked home.");
 case EOutcome::E:return TEXT("My things. I don't remember putting them down.");
 default:return TEXT("");
 }
}

// ---------------------------------------------------------------- in the world
FS47CaseEndBeat::~FS47CaseEndBeat(){Stop();}
void FS47CaseEndBeat::Stop()
{
 const bool bWorld=!IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting();
 if(bWorld)for(FPart& P:Parts)if(UStaticMeshComponent* C=P.C.Get())C->DestroyComponent();
 Parts.Reset();Marks.Reset();Placed.Reset();Mats.Reset();PrintTex.Reset();bRetryGround=bRegrounded=false;Relays=0;
 LaidFor.Empty();bShown=false;bWant=false;AskIn=0;LookFor=0;DoorAt=FVector::ZeroVector;
}
FString FS47CaseEndBeat::StateText() const
{
 return FString::Printf(TEXT("end beat %s, %d marks%s"),bShown?TEXT("shown"):bWant?TEXT("wanted"):TEXT("not shown"),Marks.Num(),LaidFor.IsEmpty()?TEXT(""):*(TEXT(", ")+LaidFor));
}

void FS47CaseEndBeat::Step(double Dt,const FS47WeekCase::FState& S,TFunctionRef<FSite()> SiteOf)
{
 if(!On()){if(!Parts.IsEmpty()||bShown)Stop();return;}
 if(!M||!M->Freeform||!IsValid(M->Web.Get())||!IsValid(M->Player.Get()))return;
 // The rule asked twice a second: the clock, the land and the distance.
 AskIn-=Dt;
 if(AskIn<=0)
 {
  AskIn=.5;
  const double Clock=M->Freeform->Clock();
  bool bNow=Shows(S,FS47FreeformSession::NightOf(Clock),FS47Happenings::NightHour(Clock));
  const FSite Site=bNow?SiteOf():FSite();
  bNow&=Site.bHere;
  if(bNow)
  {
   const FString For=FString::Printf(TEXT("%s night %d in %s"),FS47WeekCase::OutcomeName(S.Outcome),S.CaseNight,*Site.Area);
   // where the door is: as laid, or roughly before it is
   FVector Door=DoorAt;
   if(For!=LaidFor){Door=S47OpenLand::FromRoad(Site.Area,Site.Door.X,Site.Door.Y);Door.Y=S47FarmWorld::FloorRoad(Site.Door.X,Site.Door.Y);}
   const FVector P=M->Player->Pos;
   const double Dist=FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(Door.X,Door.Z));
   bNow=Dist<DrawFar;
   // laid on the first coming within reach; again if the scene took its parts, or once nearer when the ground was a guess
   const bool bLost=!Marks.IsEmpty()&&(Parts.IsEmpty()||!Parts[0].C.IsValid());
   if(bNow&&(For!=LaidFor||(bLost&&Relays<3)||(bRetryGround&&!bRegrounded&&Dist<RegroundNear)))
   {
    if(For!=LaidFor){Relays=0;bRegrounded=false;}
    else if(bLost)++Relays;
    else bRegrounded=true;
    Show(false);Lay(S,Site);LaidFor=For;
   }
  }
  bWant=bNow;
  if(bWant!=bShown)Show(bWant);
 }
 if(bShown)StepSeen(Dt,S);
}

FVector2D FS47CaseEndBeat::CheckOut(const FSite& Site,const FVector2D& Want,double DoorY) const
{
 const FVector2D W=Want.IsNearlyZero()?FVector2D::ZeroVector:Want.GetSafeNormal();
 TArray<FVector2D> Try;
 if(!W.IsNearlyZero())Try={W,FVector2D(-W.Y,W.X),FVector2D(W.Y,-W.X),-W};
 else Try={FVector2D(0,1),FVector2D(1,0),FVector2D(0,-1),FVector2D(-1,0)};
 for(const FVector2D& Dir:Try)
 {
  bool bFits=true;
  for(const double Far:{1.5,3.})
  {
   const FVector2D R=Site.Door+Dir*Far;
   FVector A=S47OpenLand::FromRoad(Site.Area,R.X,R.Y);A.Y=DoorY;
   bool bFound=false;const double Y=Ground(A,bFound);
   bFits&=bFound&&GroundFits(Y-DoorY,Far);
  }
  if(bFits)return Dir;
 }
 return W;
}

void FS47CaseEndBeat::Lay(const FS47WeekCase::FState& S,const FSite& Site)
{
 bRetryGround=false;
 FVector DoorGuess=S47OpenLand::FromRoad(Site.Area,Site.Door.X,Site.Door.Y);DoorGuess.Y=S47FarmWorld::FloorRoad(Site.Door.X,Site.Door.Y);
 bool bDoorFound=false;DoorGuess.Y=Ground(DoorGuess,bDoorFound);
 DoorAt=DoorGuess;
 // review: the way out checked on the ground; with no way given and none that holds, nothing is laid
 const FVector2D Out=CheckOut(Site,Site.Out,DoorAt.Y);
 if(Out.IsNearlyZero())
 {
  Marks.Reset();Placed.Reset();
  for(const FPart& P:Parts)if(UStaticMeshComponent* C=P.C.Get())C->SetVisibility(false);
  UE_LOG(LogS47CaseEndBeat,Display,TEXT("S47: case end beat: %s: no way out from the door holds on the ground, nothing laid"),bPost?TEXT("the post"):TEXT("the shed"));
  return;
 }
 const FVector2D Side(-Out.Y,Out.X);
 const auto ToFrame=[&](const FVector2D& Road){const FVector2D D=Road-Site.Door;return FVector2D(FVector2D::DotProduct(D,Side),FVector2D::DotProduct(D,Out));};
 // The way home: toward SARO, road-local.
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),0,0,SaroX,SaroZ);
 FVector2D Home=ToFrame(FVector2D(SaroX,SaroZ));Home=Home.IsNearlyZero()?FVector2D(0,1):Home.GetSafeNormal();
 const FVector2D Truck=Site.Truck.IsNearlyZero()?FVector2D::ZeroVector:ToFrame(Site.Truck);
 Marks=Layout(S.Outcome,bPost,M->Freeform->Seed()+S.CaseNight,Home,Truck);
 Placed.Init(false,Marks.Num());
 int32 Guessed=0,Left=0;
 const auto ToArea=[&](const FVector2D& Frame,bool& bFound)
 {
  const FVector2D R=Site.Door+Side*Frame.X+Out*Frame.Y;
  FVector A=S47OpenLand::FromRoad(Site.Area,R.X,R.Y);A.Y=S47FarmWorld::FloorRoad(R.X,R.Y);
  A.Y=Ground(A,bFound);
  return A;
 };
 for(int32 I=0;I<Marks.Num();++I)
 {
  const FMark& K=Marks[I];
  bool bFound=false;
  const FVector At=ToArea(K.At,bFound);
  Guessed+=bFound?0:1;
  if(!GroundFits(At.Y-DoorAt.Y,K.At.Size())){++Left;continue;}
  UStaticMeshComponent* C=Part(I,K.Kind);
  if(!C)continue;
  Placed[I]=true;
  // The way it points, in the area (the road's frame only moves, never turns, between the farm's and the road's land).
  const FVector2D Dir=Side*FMath::Sin(K.Heading)+Out*FMath::Cos(K.Heading);
  const FVector Fw=S47Three::DirToUE(FVector(Dir.X,0,Dir.Y)).GetSafeNormal2D();
  switch(K.Kind)
  {
  case EMark::Print:
   C->SetWorldLocationAndRotation(S47Three::ToUE(At+FVector(0,.012,0)),FRotationMatrix::MakeFromYZ(-Fw,FVector::UpVector).Rotator());
   C->SetWorldScale3D(FVector(S47GreyErrand::PrintCardWideM*K.Size,S47GreyErrand::PrintCardLongM*K.Size,1.));break;
  case EMark::Shard:
   C->SetWorldLocationAndRotation(S47Three::ToUE(At+FVector(0,.01,0)),FRotationMatrix::MakeFromYZ(-Fw,FVector::UpVector).Rotator());
   C->SetWorldScale3D(FVector(.06*K.Size,.09*K.Size,1.));break;
  case EMark::Rut:
  {
   // tilted to the slope: the ground at its two ends
   bool bA=false,bB=false;
   const FVector Ahead=ToArea(K.At+FVector2D(FMath::Sin(K.Heading),FMath::Cos(K.Heading))*.42,bA);
   const FVector Behind=ToArea(K.At-FVector2D(FMath::Sin(K.Heading),FMath::Cos(K.Heading))*.42,bB);
   const double Rise=bA&&bB&&FMath::Abs(Ahead.Y-Behind.Y)<.4?Ahead.Y-Behind.Y:0.;
   const FVector Along=S47Three::DirToUE(FVector(Dir.X*.84,Rise,Dir.Y*.84)).GetSafeNormal();
   C->SetWorldLocationAndRotation(S47Three::ToUE(At+FVector(0,.014,0)),FRotationMatrix::MakeFromYZ(-Along,FVector::UpVector).Rotator());
   C->SetWorldScale3D(FVector(.24,.84,1.));break;
  }
  case EMark::Lamp:
   // the engine's cylinder is a metre tall along its Z: laid on its side, pointing the way it lies
   C->SetWorldLocationAndRotation(S47Three::ToUE(At+FVector(0,.045,0)),FRotationMatrix::MakeFromZX(Fw,FVector::UpVector).Rotator());
   C->SetWorldScale3D(FVector(.09,.09,.26));break;
  case EMark::Page:
   C->SetWorldLocationAndRotation(S47Three::ToUE(At+FVector(0,.01,0)),FRotationMatrix::MakeFromYZ(-Fw,FVector::UpVector).Rotator());
   C->SetWorldScale3D(FVector(.15,.21,1.));break;
  }
 }
 for(int32 I=0;I<Parts.Num();++I)if(!Placed.IsValidIndex(I)||!Placed[I])if(UStaticMeshComponent* C=Parts[I].C.Get())C->SetVisibility(false);
 bRetryGround=Guessed>0||!bDoorFound;
 LookFor=0;
 UE_LOG(LogS47CaseEndBeat,Display,TEXT("S47: case end beat: %s laid, way out %s, night %d, %d marks (%d left out off the door's ground, %d on a guessed ground)"),bPost?TEXT("the post"):TEXT("the shed"),FS47WeekCase::OutcomeName(S.Outcome),S.CaseNight,Marks.Num(),Left,Guessed);
}

void FS47CaseEndBeat::Show(bool bOn)
{
 for(int32 I=0;I<Parts.Num();++I)if(UStaticMeshComponent* C=Parts[I].C.Get())C->SetVisibility(bOn&&Placed.IsValidIndex(I)&&Placed[I]);
 if(bOn!=bShown)UE_LOG(LogS47CaseEndBeat,Display,TEXT("S47: case end beat: %s %s"),bPost?TEXT("the post"):TEXT("the shed"),bOn?TEXT("shown"):TEXT("put away"));
 bShown=bOn;LookFor=0;
}

// Seen: near the door and looking at it a moment (on foot, or slowly at the wheel): the thought, a faint clink, and the record.
void FS47CaseEndBeat::StepSeen(double Dt,const FS47WeekCase::FState& S)
{
 FS47FreeformSession* F=M->Freeform.Get();
 const FString Id=Key(bPost,S.CaseNight);
 if(F->HasFinding(Id)||F->Held()||M->ModalOpen())return;
 const FS47DriveController* D=M->World&&M->World->bDriving?M->World->CabDrive():nullptr;
 const FVector P=D?D->Pos:M->Player->Pos;
 const FVector2D To=FVector2D(DoorAt.X-P.X,DoorAt.Z-P.Z);
 const double Dist=To.Size();
 // review: a real look, on foot or at the wheel (the view itself), and never driving past at speed
 bool bLook=Dist<SeenNear&&(!D||FMath::Abs(D->Speed)<SeenDriveSpeed);
 if(bLook&&Dist>1.5)
 {
  FVector2D View(-FMath::Sin(M->Player->Yaw),-FMath::Cos(M->Player->Yaw));
  const APlayerController* PC=M->Web->GetWorld()?M->Web->GetWorld()->GetFirstPlayerController():nullptr;
  if(PC&&PC->PlayerCameraManager){const FVector V=PC->PlayerCameraManager->GetCameraRotation().Vector();if(!FVector2D(V.X,V.Y).IsNearlyZero())View=FVector2D(V.X,V.Y).GetSafeNormal();}
  bLook=FVector2D::DotProduct(View,To/Dist)>SeenLook;
 }
 LookFor=bLook?LookFor+Dt:0;
 if(LookFor<SeenSecs)return;
 if(M->UI)M->UI->Thought(Thought(S.Outcome),5.f);
 S47ShedSound::Play(M,S47ShedSound::EKind::Chain,DoorAt+FVector(0,1.,0),.3f,bPost?1.6f:1.f,S.CaseNight%4);
 F->RecordEvidence(Id,Record(S.Outcome,bPost));
 UE_LOG(LogS47CaseEndBeat,Display,TEXT("S47: case end beat: %s seen by daylight, way out %s: kept %s"),bPost?TEXT("the post"):TEXT("the shed"),FS47WeekCase::OutcomeName(S.Outcome),*Id);
 M->RequestAutosave();
}

double FS47CaseEndBeat::Ground(const FVector& At,bool& bFound) const
{
 bFound=false;
 // Where the player is, the area's own floor is the truth (as FS47EventPlaces::AtNow); otherwise a short look down from a metre over
 // the expected ground, under any porch roof or awning.
 if(M->Player->Floor){const double F=M->Player->Floor(At.X,At.Z);if(FMath::IsFinite(F)&&FMath::Abs(F-At.Y)<1.){bFound=true;return F;}}
 UWorld* W=M->Web->GetWorld();
 if(!W)return At.Y;
 FHitResult Hit;FCollisionQueryParams Query(TEXT("S47CaseEndBeatGround"),true);Query.AddIgnoredActor(M->Player.Get());
 if(W->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(At.X,At.Y+1.,At.Z)),S47Three::ToUE(FVector(At.X,At.Y-3.,At.Z)),ECC_Visibility,Query)){bFound=true;return S47Three::ToThree(Hit.ImpactPoint).Y;}
 return At.Y;
}

UTexture2D* FS47CaseEndBeat::PrintMap()
{
 if(UTexture2D* T=PrintTex.Get())return T;
 using namespace S47GreyErrand;
 UTexture2D* T=UTexture2D::CreateTransient(PrintMapW,PrintMapH,PF_B8G8R8A8);
 if(!T)return nullptr;
 T->SRGB=false;T->Filter=TF_Bilinear;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;
 TArray<FColor> Px;Px.SetNumUninitialized(PrintMapW*PrintMapH);
 for(int32 Y=0;Y<PrintMapH;++Y)for(int32 X=0;X<PrintMapW;++X)Px[Y*PrintMapW+X]=BarePrintTexel((X+.5)/PrintMapW,(Y+.5)/PrintMapH);
 void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
 FMemory::Memcpy(Data,Px.GetData(),Px.Num()*sizeof(FColor));
 T->GetPlatformData()->Mips[0].BulkData.Unlock();
 T->UpdateResource();
 PrintTex=T;return T;
}

// One material a kind, shared by its cards: the prints in the ground's own tone, the glass bright and glossy, the tire marks dark.
UMaterialInstanceDynamic* FS47CaseEndBeat::Mat(EMark Kind)
{
 if(const TWeakObjectPtr<UMaterialInstanceDynamic>* Have=Mats.Find(uint8(Kind)))if(UMaterialInstanceDynamic* X=Have->Get())return X;
 AS47Web* W=M->Web.Get();
 const bool bOpaque=Kind==EMark::Lamp||Kind==EMark::Page;
 auto* Base=LoadObject<UMaterialInterface>(nullptr,bOpaque?TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"):TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"));
 if(!Base)return nullptr;
 UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Base,W);
 Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);
 switch(Kind)
 {
 case EMark::Print:
 {
  UTexture2D* Map=PrintMap();if(!Map)return nullptr;
  Mid->SetScalarParameterValue(TEXT("Roughness"),.95f);Mid->SetScalarParameterValue(TEXT("Specular"),.2f);
  Mid->SetScalarParameterValue(TEXT("MapIsLinear"),1);Mid->SetTextureParameterValue(TEXT("MapLinear"),Map);Mid->SetScalarParameterValue(TEXT("UseMap"),1);
  Mid->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mid->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
  Mid->SetVectorParameterValue(TEXT("Color"),bPost?FLinearColor(.52,.48,.42):FLinearColor(.40,.32,.23));Mid->SetScalarParameterValue(TEXT("Opacity"),.95f);
  break;
 }
 case EMark::Shard:
  Mid->SetScalarParameterValue(TEXT("UseMap"),0);Mid->SetScalarParameterValue(TEXT("Roughness"),.05f);Mid->SetScalarParameterValue(TEXT("Specular"),1.f);
  Mid->SetVectorParameterValue(TEXT("Color"),FLinearColor(.78,.84,.88));Mid->SetScalarParameterValue(TEXT("Opacity"),.55f);
  break;
 case EMark::Rut:
  Mid->SetScalarParameterValue(TEXT("UseMap"),0);Mid->SetScalarParameterValue(TEXT("Roughness"),.95f);Mid->SetScalarParameterValue(TEXT("Specular"),.1f);
  Mid->SetVectorParameterValue(TEXT("Color"),bPost?FLinearColor(.04,.04,.04):FLinearColor(.16,.12,.09));Mid->SetScalarParameterValue(TEXT("Opacity"),bPost?.45f:.35f);
  break;
 case EMark::Lamp:
  Mid->SetVectorParameterValue(TEXT("Color"),FLinearColor(.05,.05,.055));Mid->SetScalarParameterValue(TEXT("Roughness"),.4f);
  break;
 case EMark::Page:
  Mid->SetVectorParameterValue(TEXT("Color"),FLinearColor(.80,.78,.70));Mid->SetScalarParameterValue(TEXT("Roughness"),.9f);
  break;
 }
 Mats.Add(uint8(Kind),Mid);
 return Mid;
}

UStaticMeshComponent* FS47CaseEndBeat::Part(int32 I,EMark Kind)
{
 while(Parts.Num()<=I)Parts.Add(FPart());
 if(UStaticMeshComponent* Have=Parts[I].C.Get())
 {
  if(Parts[I].Kind==Kind)return Have;
  Have->DestroyComponent();Parts[I].C.Reset();
 }
 AS47Web* W=M->Web.Get();
 auto* Mesh=LoadObject<UStaticMesh>(nullptr,Kind==EMark::Lamp?TEXT("/Engine/BasicShapes/Cylinder.Cylinder"):TEXT("/Engine/BasicShapes/Plane.Plane"));
 UMaterialInstanceDynamic* Mid=Mat(Kind);
 if(!Mesh||!Mid)return nullptr;
 auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(TEXT("S47CaseEndBeat"))));
 C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Mesh);C->SetMaterial(0,Mid);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(Kind==EMark::Lamp);C->SetVisibility(false);C->RegisterComponent();
 Parts[I].C=C;Parts[I].Kind=Kind;
 return C;
}

// ---------------------------------------------------------------- self-test
bool FS47CaseEndBeat::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s case end beat: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 using FState=FS47WeekCase::FState;
 // When: after the morning of a way out, within its nights, by day and dusk; never on the ground, before the morning or at night.
 {
  FState S;S.Phase=EPhase::Done;S.Outcome=EOutcome::C;S.CaseNight=5;S.bMorning=true;
  const bool bDay=Shows(S,6,11.)&&Shows(S,5,31.)&&Shows(S,5+KeepNights,19.)&&Shows(S,8,20.4);
  const bool bNight=!Shows(S,6,21.)&&!Shows(S,6,26.)&&!Shows(S,6,30.);
  const bool bAfter=!Shows(S,6+KeepNights,11.)&&!Shows(S,4,11.);
  FState NoMorning=S;NoMorning.bMorning=false;
  FState NoWay=S;NoWay.Outcome=EOutcome::None;
  FState OnGround=S;OnGround.Phase=EPhase::Phase3;
  FState Unsettled=S;Unsettled.Phase=EPhase::Out;Unsettled.bSettled=false;
  FState Settled=Unsettled;Settled.bSettled=true;
  Check(bDay&&bNight&&bAfter,TEXT("it lies there by day and dusk from the case's morning for the door's nights, never at night and never after"));
  Check(!Shows(NoMorning,6,11.)&&!Shows(NoWay,6,11.)&&!Shows(OnGround,6,11.)&&!Shows(Unsettled,6,11.)&&Shows(Settled,6,11.),TEXT("not before its morning, not without a way out, not while the case holds the ground or is unsettled"));
  // Saved as the case is (phase, outcome, morning): a save and a load show the same; a new game shows nothing.
  const FState L=FS47WeekCase::LoadState(FS47WeekCase::SaveState(S));
  Check(Shows(L,6,11.)&&!Shows(FState(),6,11.)&&!Shows(FS47WeekCase::LoadState(nullptr),6,11.),TEXT("Continue finds it as it was (the case's own save), a new game has none"));
 }
 // What: each way out lays its own marks, within the cap, the same for a seed; the post adds its glass.
 {
  const FVector2D Home(0,1),Truck(4,8);
  bool bEach=true,bCap=true,bSame=true,bAStops=true;
  for(const bool bInPost:{false,true})for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
  {
   const TArray<FMark> L=Layout(O,bInPost,7,Home,Truck);
   int32 Pr=0,Sh=0,Ru=0,La=0,Pa=0;
   for(const FMark& K:L){Pr+=K.Kind==EMark::Print;Sh+=K.Kind==EMark::Shard;Ru+=K.Kind==EMark::Rut;La+=K.Kind==EMark::Lamp;Pa+=K.Kind==EMark::Page;}
   bEach&=Pr>0&&(bInPost?Sh>0:Sh==0)&&((O==EOutcome::B)==(Ru>0))&&((O==EOutcome::E)==(La==1&&Pa==1));
   bCap&=L.Num()<=MaxMarks;
   const TArray<FMark> Again=Layout(O,bInPost,7,Home,Truck);
   bSame&=Again.Num()==L.Num()&&(L.IsEmpty()||Again.Last().At.Equals(L.Last().At));
   if(O==EOutcome::A)for(const FMark& K:L)bAStops&=K.Kind!=EMark::Print||K.At.Size()<2.6;
  }
  Check(bEach&&bAStops,TEXT("every way out has its own marks (A a few prints that stop; B the tire marks; E the lamp and a page), the post its glass on the walk"));
  Check(bCap&&bSame&&Layout(EOutcome::None,false,7,Home,Truck).IsEmpty(),TEXT("within the cap, the same for a seed, none without a way out"));
  // D walks home, C goes to the truck: the far print lies that way.
  const TArray<FMark> D=Layout(EOutcome::D,false,3,FVector2D(1,0),Truck);
  double Far=0;FVector2D FarAt=FVector2D::ZeroVector;for(const FMark& K:D)if(K.At.Size()>Far){Far=K.At.Size();FarAt=K.At;}
  Check(Far>10&&FarAt.X>8,TEXT("D: the prints go out the way the player walked home"));
  const TArray<FMark> C=Layout(EOutcome::C,false,3,FVector2D(0,1),FVector2D(-6,6));
  bool bRound=false;for(const FMark& K:C)bRound|=FVector2D::Distance(K.At,FVector2D(-6,6))<3.;
  Check(bRound,TEXT("C: the prints go round where the truck stood"));
  // review: with home (and the truck) behind the door, nothing is laid back through the building: every mark stays out in front
  bool bFront=FrontOf(FVector2D(0,-1)).Y>=FrontMin-1e-6&&FrontOf(FVector2D(.3,-.95)).X>0&&FMath::IsNearlyEqual(FrontOf(FVector2D(0,-1)).Size(),1.,1e-6);
  for(const bool bInPost:{false,true})for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
   for(const FMark& K:Layout(O,bInPost,5,FVector2D(0,-1),FVector2D(2,-5)))bFront&=K.At.Y>=.2;
  Check(bFront,TEXT("home or the truck behind the door: every way out's marks stay in front of it, none through the building"));
  Check(GroundFits(.3,0)&&!GroundFits(.7,0)&&GroundFits(.7,10)&&!GroundFits(-1.5,10),TEXT("a mark on ground well off the door's (a step, a porch, a roof) is left out; a gentle slope out from it is not"));
 }
 // The record: a lead on the land (a piece on the case board), not a night record Ward counts, one key a case and night.
 {
  const FString K=Key(false,5);
  Check(FS47FreeformCases::LineForFinding(K)==FS47FreeformCases::LandLine&&FS47FreeformCases::LineForFinding(Key(true,18))==FS47FreeformCases::LandLine&&!FS47Happenings::IsNightFinding(K)&&K!=Key(true,5)&&K!=Key(false,6),
   TEXT("seen, it is kept as a lead on the land (a piece on the case board), never a night record"));
  FString Bad;TSet<FString> Seen;
  for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
  {
   for(const bool bInPost:{false,true}){const FString R=Record(O,bInPost);Seen.Add(R);
    if(R.IsEmpty()||!S47Hap::Clean(R)||!S47Script::LintText(R).IsEmpty()||R.Contains(TEXT("47"))||S47Hap::Concluding(R)||R.Contains(TEXT("—")))Bad+=R.Left(48)+TEXT(" / ");}
   const FString T=Thought(O);
   if(T.IsEmpty()||!S47Hap::Clean(T)||!S47Script::LintText(T).IsEmpty()||T.Contains(TEXT("47")))Bad+=T.Left(48)+TEXT(" / ");
  }
  Check(Seen.Num()==10&&Record(EOutcome::None,false).IsEmpty(),TEXT("a record of its own for every way out at the shed and the post"));
  Check(Bad.IsEmpty(),TEXT("the words pass the happenings' list and the lint ")+Bad);
 }
 return OK;
}
