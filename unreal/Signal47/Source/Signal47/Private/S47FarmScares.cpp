// FARM-HORROR-20261116: the Alderete place at night (S47FarmScares.h).
#include "S47FarmScares.h"
#include "S47MissionAlderete.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FarmWorld.h"
#include "S47FarmBuildings.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47OpenLand.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47UI.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "S47CB.h"
#include "S47Inter.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47StrangeLight.h"
#include "S47PaleBody.h"
#include "S47TripoCreature.h"
#include "S47CreatureClips.h"
#include "S47Omen.h"
#include "S47GearFlicker.h"
#include "S47Dossier.h"
#include "HAL/IConsoleManager.h"
#include "S47FeltEvents.h"
#include "S47EyeGlint.h"
#include "S47FarmLights.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47Taken.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47FarmScares,Log,All);
// TALL-READABLE2-20261204 (s47.farm.ScareReadable): the tall one's own lights, lumens (0: none)
static TAutoConsoleVariable<float> CvFarmScareRimLm(TEXT("s47.farm.ScareRimLm"),1600.f,TEXT("TALL-READABLE2-20261204: with s47.farm.ScareReadable, the cold rim behind and to one side of the tall one, lumens, on it alone (lighting channel 1). d255/d256 had 140, straight behind: unseen."));
static TAutoConsoleVariable<float> CvFarmScareKeyLm(TEXT("s47.farm.ScareKeyLm"),450.f,TEXT("TALL-READABLE2-20261204: with s47.farm.ScareReadable, the dim cold key from the player's side and above (the moon's share), lumens, on the tall one alone, so it is a grey shape at 28 m. 0: none."));

namespace S47FHor
{
 const FString Saro(TEXT("saro"));
 const FVector2D HouseRoad(98,220.5),YardRoad(98,212);
 // The house's footprint (both houses on the same pad): plan x 0 to 12, y 0 to 9, Road = (104 - x, 216 + y).
 const FBox2D HouseBox(FVector2D(92.25,216.25),FVector2D(103.75,224.75));
 constexpr double OnFarm=85,OffFarm=115;
 FVector ToArea(const FVector& Road){return S47FarmWorld::RoadToArea(Saro,Road);}
 FVector Ground(double X,double Z){return FVector(X,S47FarmWorld::FloorRoad(X,Z),Z);}
 FVector Barn(double X,double Y,double H){return S47FarmBuildings::BarnPoint(X,Y)+FVector(0,H,0);}
 FVector BarnGround(double X,double Y){const FVector P=S47FarmBuildings::BarnPoint(X,Y);return Ground(P.X,P.Z);}
 bool Ready(){return S47FarmBuildings::Available()&&S47FarmBuildings::Sites().Num()>0;}
 // Road-local to the barn's own metres (x east, y north): LocalToRoad is affine, so its inverse is read off three points.
 bool BarnLocal(const FVector2D& R,FVector2D& Out)
 {
  if(!Ready())return false;
  const S47FarmBuildings::FSite& S=S47FarmBuildings::Sites()[0];
  const FVector2D O=S47FarmBuildings::LocalToRoad(S,0,0),X=S47FarmBuildings::LocalToRoad(S,1,0)-O,Y=S47FarmBuildings::LocalToRoad(S,0,1)-O;
  const double Det=X.X*Y.Y-X.Y*Y.X;if(FMath::Abs(Det)<1e-9)return false;
  const FVector2D D=R-O;Out=FVector2D((D.X*Y.Y-D.Y*Y.X)/Det,(X.X*D.Y-X.Y*D.X)/Det);return true;
 }
 bool IsNight(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=19||H<6;}
 // The window's sweep: a cold light low over the yard, big enough to be seen across it, every one shadowed.
 const S47StrangeLook::FTune& SweepTune()
 {
  static const S47StrangeLook::FTune T=[]
  {
   S47StrangeLook::FTune X=S47StrangeLook::Tune(ES47StrangeKind::Low);
   X.CoreCm=150;X.Candela=240;X.RadiusM=22;X.Scatter=.8;X.SeeM=3000;X.LightM=900;X.MaxLights=1;X.ShadowBudget=1;X.ShadowM=200;
   X.CoreGlow=.7;X.HazeGlow=.05;X.DriftM=.2;
   return X;
  }();
  return T;
 }
 // Behind the barn's boards: dimmer than Alderete's barn light (36 cd), every one shadowed so only the gaps let it through.
 const S47StrangeLook::FTune& BoardsTune()
 {
  static const S47StrangeLook::FTune T=[]
  {
   S47StrangeLook::FTune X=S47StrangeLook::Tune(ES47StrangeKind::Low);
   X.CoreCm=80;X.Candela=20;X.RadiusM=5;X.Scatter=.5;X.SeeM=900;X.LightM=200;X.MaxLights=2;X.ShadowBudget=2;X.ShadowM=100;
   X.CoreGlow=.45;X.HazeGlow=.015;X.DriftM=.1;
   return X;
  }();
  return T;
 }
 const FLinearColor Cold(.64f,.79f,1.f);
 namespace Say
 {
  const TCHAR* Sweep=TEXT("A cold light sweeps across the yard below and is gone.");
  const TCHAR* Pale=TEXT("Something pale in the barn door. Then it is gone round the corner.");
  const TCHAR* Animals=TEXT("In the stalls something stamps and pulls at its chain.");
  const TCHAR* Boards=TEXT("Light behind the boards at the back. It swells and sinks, slow, like breathing.");
  const TCHAR* Slam=TEXT("The barn door slams shut behind you. It is not locked: it slides when you push.");
  const TCHAR* Push=TEXT("The door slides open again.");
  const TCHAR* DoorLabel=TEXT("The barn door / push it open");
  const TCHAR* StepsUp=TEXT("Steps on the floor above you. Nobody else came in.");
  const TCHAR* StepsDown=TEXT("Steps on the floor below you. Nobody else came in.");
  const TCHAR* StepsFar=TEXT("Steps at the far end of the house. Nobody else came in.");
  const TCHAR* RadioOn=TEXT("In the kitchen a radio clicks on by itself. Static, and a voice far under it.");
  const TCHAR* RadioOff=TEXT("The radio clicks off.");
  const TCHAR* Door=TEXT("That door is not the way you left it.");
  const TCHAR* RadioLine=TEXT("clear and cold tonight, winds out of the west");
 }
}
using namespace S47FHor;

// ---------------------------------------------------------------- the windows
namespace S47FarmWindows
{
 static TMap<FString,FWindow>& Registered(){static TMap<FString,FWindow> R;return R;}
 const TArray<FString>& Names()
 {
  static const TArray<FString> N={TEXT("WindowUpBarn"),TEXT("WindowUpYard"),TEXT("WindowKitchen")};
  return N;
 }
 void Set(const FString& Name,const FVector& Road,const FVector& Out)
 {
  FWindow W;W.Name=Name;W.Road=Road;W.Out=FVector(Out.X,0,Out.Z).GetSafeNormal();W.bUpper=Road.Y-S47FarmHouse::PadY()>2.;W.From=TEXT("registered");
  Registered().Add(Name,W);
 }
 bool Reserve(const FString& Name,FWindow& Out)
 {
  // The build plan (UNREAL_BYGGEPLAN.md): plan 02's floor at h 2.80, the two bedrooms on the front (y 0) over the yard, the west one
  // (x 2 to 6.1) the one that has the barn in view; the kitchen's east wall at x 12. Sills about .75 over the floor, centres .7 over.
  // A plan direction (ox, oy) is road (-ox, 0, oy).
  struct FPlan{const TCHAR* Name;double X,Y,H,OX,OY;bool bUpper;};
  static const FPlan Plan[]={{TEXT("WindowUpBarn"),4.05,0,2.8+1.45,0,-1,true},{TEXT("WindowUpYard"),9.05,0,2.8+1.45,0,-1,true},{TEXT("WindowKitchen"),12,5.6,1.45,1,0,false}};
  for(const FPlan& P:Plan)if(Name==P.Name)
  {
   Out.Name=Name;Out.Road=S47FarmHouseV2::Point(P.X,P.Y,P.H);Out.Out=FVector(-P.OX,0,P.OY);Out.bUpper=P.bUpper;Out.From=TEXT("plan");
   return true;
  }
  return false;
 }
 bool Find(US47Main* M,const FString& Name,FWindow& Out)
 {
  if(!S47FarmHouseV2::Has())return false;
  if(const FWindow* R=Registered().Find(Name)){Out=*R;return true;}
  if(!Reserve(Name,Out))return false;
  // The windows branch's own point, when its scene has one by this name: the pane's place, the plan's facing.
  if(M&&M->Web&&M->Web->Area()==Saro)
   for(const FString& Key:{Name,TEXT("farm.windows.")+Name})
   {
    const int32 H=M->Web->Handle(Key);if(H<0)continue;
    const FS47Obj O=M->Web->ObjAt(H);if(!O)continue;
    const FVector A=O.WorldPosition();double X=0,Z=0;
    if(S47OpenLand::RoadOf(Saro,A.X,A.Z,X,Z)){Out.Road=FVector(X,A.Y,Z);Out.bUpper=A.Y-S47FarmHouse::PadY()>2.;Out.From=TEXT("scene");}
    break;
   }
  return true;
 }
}

// ---------------------------------------------------------------- the mission as data
const FS47MissionDef& FS47FarmScares::Def()
{
 static const FS47MissionDef D=[]
 {
  FS47MissionDef Out;Out.Id=TEXT("farm");Out.Title=TEXT("The Alderete place at night");Out.FirstPhase=TEXT("on");
  Out.Phases={{TEXT("on"),FString(),FString(),FString()}};
  const auto Add=[&Out](const TCHAR* Id,const TCHAR* Anchor,double Radius,double Leave,double Seconds,bool bDramatic)->FS47MissionScene&
  {FS47MissionScene S;S.Id=Id;S.Anchor=Anchor;S.Radius=Radius;S.Leave=Leave;S.Seconds=Seconds;S.bDramatic=bDramatic;S.bOncePerNight=true;return Out.Scenes.Add_GetRef(MoveTemp(S));};
  // In this order: the first whose place and gate hold starts. The frame's "night" is the visit's number (Facts).
  Add(TEXT("barn_in"),TEXT("barnmid"),12,13,75,true).bSeenOnStart=true;
  Add(TEXT("barn_door"),TEXT("house"),9,30,30,true);
  Add(TEXT("window_up"),TEXT("house"),9,20,8,true);
  Add(TEXT("tall_again"),TEXT("farm"),80,120,90,true).Needs={TEXT("tall")};
  Add(TEXT("tall"),TEXT("farm"),80,120,90,true);
  Add(TEXT("house_steps"),TEXT("house"),9,22,7,true);
  Add(TEXT("radio"),TEXT("house"),9,22,22,true).bSeenOnStart=true;
  Add(TEXT("doors"),TEXT("farm"),70,110,2,false);
  return Out;
 }();
 return D;
}

FVector FS47FarmScares::BarnMid(){return Barn(1.8,0,0);}
FVector FS47FarmScares::BarnDoor(){return BarnGround(1.3,-6.2);}
bool FS47FarmScares::InBarn(const FVector2D& Road,double Margin)
{
 // barn.py: 16 x 11 m, x -8 to 8 (the lean-to west of -4.4), y -5.5 to 5.5; inside the walls.
 FVector2D L;if(!BarnLocal(Road,L))return false;
 return L.X>=-7.8-Margin&&L.X<=7.8+Margin&&L.Y>=-5.3-Margin&&L.Y<=5.3+Margin;
}

// ---------------------------------------------------------------- what is drawn
struct FS47FarmScares::FLook
{
 TWeakObjectPtr<AS47Web> Web;
 TSharedPtr<FS47PaleBody> Pale[3],Tall;
 FS47StrangeLights SweepRig,BoardsRig;bool bSweepRig=false,bBoardsRig=false,bBuilt=false;
 FS47StrangeSound Hum{ES47StrangeKind::Low};
 TWeakObjectPtr<UStaticMeshComponent> Leaf,Spheres[3];
 TWeakObjectPtr<UPointLightComponent> TallRim,TallKey; // NIGHT1-VISIBLE-20261204 (s47.farm.ScareReadable); TALL-READABLE2: the key
 bool bTallReadable=false;
 double Time=0;
 TSharedPtr<uint8> Life=MakeShared<uint8>(0);
};

FS47FarmScares::FS47FarmScares(US47Main* Main,FS47Missions* InOwner):Look(MakeUnique<FLook>()),M(Main),Owner(InOwner){}
FS47FarmScares::~FS47FarmScares(){}

void FS47FarmScares::Begin(const S47J::FObj& Saved)
{
 St.Load(Saved,Def());bOn=true;bOnFarm=bWasInHouse=false;InsideFor=OutsideFor=AwayFor=InBarnFor=0;SinceTall=1e9;
 Sweep=Pulse=SeenFor=LeaveFor=DoorK=TallLit=0;bFled=bTallGoing=bDoorShut=bSlammed=bRadio=bToldA=bToldB=bToldDoor=bCredited=false;StepsDone=0;FlipIndex=-1;Flipped.Empty();
}
void FS47FarmScares::Stop()
{
 bOn=false;St.Active.Empty();St.Pending.Empty();Sweep=Pulse=0;
 if(!Look||IsEngineExitRequested()||!IsValid(M))return;
 HideBodies();Radio(false);
 if(Look->bSweepRig)Look->SweepRig.Hide();if(Look->bBoardsRig)Look->BoardsRig.Hide();Look->Hum.Stop();
 bDoorShut=false;DoorK=0;if(UStaticMeshComponent* L=Look->Leaf.Get())L->SetVisibility(false);
}
S47J::FObj FS47FarmScares::Save() const{return St.Save();}
void FS47FarmScares::ResetForTest()
{
 const FString Was=St.Active;
 if(!Was.IsEmpty()){S47Mission::End(Def(),St,false,Visit());Ended(Was,false);}
 St.Reset();St.Phase=TEXT("on");St.Vars.Add(TEXT("visit"),1);bOnFarm=true;bWasInHouse=false;InsideFor=OutsideFor=AwayFor=InBarnFor=0;SinceTall=1e9;
 Door(false,false);Flipped.Empty();FlipIndex=-1;bToldDoor=false;WarnCount=0;
}

bool FS47FarmScares::RoadPos(FVector2D& Out) const
{
 if(!M||!M->Player||!M->Web||M->Web->Area()!=Saro)return false;double X=0,Z=0;
 if(!S47OpenLand::RoadOf(Saro,M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out=FVector2D(X,Z);return true;
}
bool FS47FarmScares::Near(const FString& A,double R) const
{
 FVector2D P;if(!RoadPos(P))return false;
 const FVector2D At=A==TEXT("house")?HouseRoad:A==TEXT("barnmid")?FVector2D(BarnMid().X,BarnMid().Z):YardRoad;
 return FVector2D::Distance(P,At)<=R;
}
bool FS47FarmScares::InHouse() const{FVector2D P;return RoadPos(P)&&HouseBox.IsInside(P);}
bool FS47FarmScares::Upstairs() const{return M&&M->Player&&M->Player->FloorY-S47FarmHouse::PadY()>2.;}
namespace S47FHor
{
 FVector EyeOf(const AS47Walker* P){return FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);}
 FVector FwdOf(const AS47Walker* P){const double C=FMath::Cos(P->Pitch);return FVector(-FMath::Sin(P->Yaw)*C,FMath::Sin(P->Pitch),-FMath::Cos(P->Yaw)*C);}
}
bool FS47FarmScares::LookingAt(const FVector& Road,double CosLimit,bool bClear) const
{
 if(!M||!M->Player||!M->Web||M->Web->Area()!=Saro)return false;
 const FVector E=EyeOf(M->Player.Get()),T=ToArea(Road),D=T-E;const double Dist=D.Size();if(Dist<.1)return true;
 if(FVector::DotProduct(FwdOf(M->Player.Get()),D/Dist)<CosLimit)return false;
 if(!bClear)return true;
 UWorld* W=M->Web->GetWorld();if(!W)return false;
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FarmScareSight),true,M->Player.Get());
 for(const auto& B:Look->Pale)if(B)for(const auto& C:B->All)if(auto* P=C.Get())Q.AddIgnoredComponent(P);
 if(Look->Tall)for(const auto& C:Look->Tall->All)if(auto* P=C.Get())Q.AddIgnoredComponent(P);
 if(!W->LineTraceSingleByChannel(Hit,S47Three::ToUE(E),S47Three::ToUE(T),ECC_Visibility,Q))return true;
 return Hit.Distance>=FVector::Dist(S47Three::ToUE(E),S47Three::ToUE(T))-60;
}
bool FS47FarmScares::AtUpperWindow(S47FarmWindows::FWindow& Out) const
{
 if(!S47FarmHouseV2::Has()||!Upstairs()||!M->Player)return false;
 const FVector E=EyeOf(M->Player.Get()),F=FwdOf(M->Player.Get());
 for(const FString& N:S47FarmWindows::Names())
 {
  // The window toward the barn has the barn's doorway (barn_door); the light passes the others.
  S47FarmWindows::FWindow W;if(N==TEXT("WindowUpBarn")||!S47FarmWindows::Find(M,N,W)||!W.bUpper)continue;
  const FVector A=ToArea(W.Road);
  if(FVector2D::Distance(FVector2D(E.X,E.Z),FVector2D(A.X,A.Z))>1.9||FMath::Abs(E.Y-A.Y)>1.3)continue;
  // The look goes out through the pane: square enough to it, and the line of sight crosses its plane within a metre of its middle.
  const double Den=FVector::DotProduct(F,W.Out);if(Den<.45)continue;
  const double T=FVector::DotProduct(A-E,W.Out)/Den;if(T<0||T>3)continue;
  if(FVector::Dist(E+F*T,A)>1.1)continue;
  Out=W;return true;
 }
 return false;
}
bool FS47FarmScares::FindTall(bool bAgain,FVector& OutRoad,FString& OutWhere) const
{
 FVector2D P;if(!RoadPos(P)||!M->Web->GetWorld())return false;
 const AS47Walker* Pl=M->Player.Get();const FVector E=EyeOf(Pl),F=FwdOf(Pl);const FVector2D Fl=FVector2D(F.X,F.Z).GetSafeNormal();
 // TALL-READABLE2-20261204: why a spot does not fit (nullptr: it fits), for the yard lamp's log line
 const auto FitsWhy=[&](const FVector2D& R,double MinD,double MaxD,bool bHideFromView)->const TCHAR*
 {
  const double D=FVector2D::Distance(P,R);if(D<MinD)return TEXT("too near");if(D>MaxD)return TEXT("too far");
  if(S47FarmBuildings::OnPlot(R.X,R.Y,1.5))return TEXT("on a building's plot");
  if(S47FarmBuildings::Blocked(R.X,R.Y,.6))return TEXT("blocked");
  if(HouseBox.ExpandBy(2).IsInside(R))return TEXT("at the house");
  const FVector G=Ground(R.X,R.Y);if(FMath::Abs(G.Y-(Pl->FloorY))>6)return TEXT("ground height");
  const FVector A=ToArea(G);
  // Never popped in where the player is looking: out of the view when it comes, to be found by turning.
  if(bHideFromView&&FVector2D::DotProduct(Fl,FVector2D(A.X-E.X,A.Z-E.Z).GetSafeNormal())>.25)return TEXT("in view");
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FarmScareTall),true,M->Player.Get());
  const FVector Head=A+FVector(0,2.3,0);
  return M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(E),S47Three::ToUE(Head),ECC_Visibility,Q)?TEXT("hidden from the eye"):nullptr;
 };
 const auto Fits=[&](const FVector2D& R,double MinD,double MaxD,bool bHideFromView)->bool{return FitsWhy(R,MinD,MaxD,bHideFromView)==nullptr;};
 // TALL-READABLE2-20261204: what the yard lamp's spots said, logged with the spot that was taken instead (FindTall is asked each frame
 // until a spot fits: only the found one is logged)
 FString LampWhy=TEXT("off (s47.farm.ScareReadable 0)");
 // N-01-20261204 s47.farm.TallKeptFar: before night 5 and before 22:00 the tall one keeps the unseen distances (40 to 48 m), not the 25 to 32 m of TallSeen
 const double ClockH=M->Freeform?FMath::Fmod(FMath::Max(0.,M->Freeform->Clock()),86400.)/3600.:0.;
 const int32 NightN=M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):1; // N-40: the night, not the farm visit count (Visit())
 const bool bKept=TallKeptFarOn(NightN,ClockH);
 const bool bSeen=TallSeenOn()&&!bKept;
 // N-01: kept far, the lamp's pool counts from 36 to 48 m (a 3 m window at 39 to 42 left the lamp spot almost never used); if nothing has fitted for 20 s the dark path may stand as near as 36 m
 static double KeptWaitSince=-1,KeptLastCall=-1;
 {const double NowK=FPlatformTime::Seconds();if(!bKept||NowK-KeptLastCall>3.)KeptWaitSince=bKept?NowK:-1;KeptLastCall=NowK;}
 const bool bKeptLate=bKept&&KeptWaitSince>=0&&FPlatformTime::Seconds()-KeptWaitSince>20.;
 const double LampFar=bKept?48.:ReadableLampFar;
 const double NearN=bSeen?TallNearSeen:TallNear,FarN=bSeen?TallFarSeen:TallFar;
 const auto KeptLog=[&](double Dm)
 {
  static double LastKept=-1e9;const double NowS=FPlatformTime::Seconds();
  if(!bKept||NowS-LastKept<30.)return;LastKept=NowS;
  UE_LOG(LogS47FarmScares,Display,TEXT("S47: farm scares: tall kept far (night %d, %.0f m)"),NightN,Dm);
 };
 const auto Took=[&](const TCHAR* Where)
 {
  static double LastTook=-1e9;const double NowS=FPlatformTime::Seconds();
  if(NowS-LastTook<30.)return;LastTook=NowS; // a fit that waits on another gate is found again each frame: at most one line per 30 s
  if(ScareReadableOn())UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: the tall one not in the yard lamp's pool (%s); it stands %s"),*LampWhy,Where);
 };
 // NIGHT1-VISIBLE-20261204 s47.farm.ScareReadable: first in the yard lamp's pool while it burns (dusk to dawn), where it stands lit
 // against the dark; still never popped in where the player is looking, and never nearer than the scene's own nearest
 if(ScareReadableOn())LampWhy=!Ready()||!M->Freeform?TEXT("no farm"):!S47FarmLights::YardOn(M->Freeform->Clock()/3600.)?TEXT("the yard lamp is off at this hour")
  :FParse::Param(FCommandLine::Get(),TEXT("S47FarmLightsOff"))?TEXT("-S47FarmLightsOff"):TEXT("");
 const TOptional<FVector> Mount=ScareReadableOn()&&LampWhy.IsEmpty()?S47FarmLights::CurrentYardMount(M):TOptional<FVector>();
 if(ScareReadableOn()&&LampWhy.IsEmpty()&&!Mount)LampWhy=TEXT("yard lamp placement unavailable");
 if(ScareReadableOn()&&LampWhy.IsEmpty())
 {
  TMap<FString,int32> Why;double Least=1e9,Most=0;
  const FVector LampHead=Mount.GetValue()+S47FarmLights::YardOut()*1.2;
  const FVector2D Pool(LampHead.X,LampHead.Z),Out2=FVector2D(S47FarmLights::YardOut().X,S47FarmLights::YardOut().Z).GetSafeNormal();
  const FVector2D ToMe=(P-Pool).GetSafeNormal(),Side(-ToMe.Y,ToMe.X);
  const double NearD=bKept?35.:bAgain?16.:NearN-1;
  for(const double OutM:{2.5,4.,1.5,5.5})for(const double Lat:{0.,1.8,-1.8,3.2,-3.2})
  {
   const FVector2D R=Pool+Out2*OutM+Side*Lat;
   const TCHAR* No=FitsWhy(R,NearD,LampFar,true);
   if(!No){KeptWaitSince=-1;OutRoad=Ground(R.X,R.Y);OutWhere=TEXT("yard lamp");KeptLog(FVector2D::Distance(P,R));return true;}
   Why.FindOrAdd(No)++;const double D=FVector2D::Distance(P,R);Least=FMath::Min(Least,D);Most=FMath::Max(Most,D);
  }
  TArray<FString> Parts;for(const auto& Kv:Why)Parts.Add(FString::Printf(TEXT("%s x%d"),*Kv.Key,Kv.Value));
  LampWhy=FString::Printf(TEXT("%d spots %.0f to %.0f m off, wanted %.0f to %.0f: %s"),20,Least,Most,NearD,LampFar,*FString::Join(Parts,TEXT(", ")));
 }
 if(bAgain&&!bKept) // N-01: kept far, the second one skips the truck and the fence (3 to 22 m) and takes the dark path at 40 to 48 m
 {
  // Behind the truck, on its far side from the player; or out by the pasture fence.
  if(FS47Truck* T=M->World?M->World->TruckHere():nullptr)
  {
   double X=0,Z=0;
   if(S47OpenLand::RoadOf(Saro,T->Position.X,T->Position.Z,X,Z))
   {
    const FVector2D Tr(X,Z),Away=(Tr-P).GetSafeNormal();
    for(const double Back:{3.4,4.6})for(const double Side:{0.,1.4,-1.4})
    {
     const FVector2D R=Tr+Away*Back+FVector2D(-Away.Y,Away.X)*Side;
     if(Fits(R,16,FarN,false)){OutRoad=Ground(R.X,R.Y);OutWhere=TEXT("truck");Took(TEXT("truck"));return true;}
    }
   }
  }
  const FVector V=FS47Missions::Vantage(0);
  for(const double Rad:{8.,12.,16.,5.})for(int32 K=0;K<10;++K)
  {
   const double A=K*UE_DOUBLE_PI*2/10;const FVector2D R(V.X+FMath::Cos(A)*Rad,V.Z+FMath::Sin(A)*Rad);
   if(Fits(R,22,FarN,true)){OutRoad=Ground(R.X,R.Y);OutWhere=TEXT("fence");Took(TEXT("fence"));return true;}
  }
 }
 const double Yaw=M->Player->Yaw;
 const TArray<double> Dists=bSeen?TArray<double>{28.,30.,26.,31.}:bKept?TArray<double>{46.,43.,40.,47.5,38.,36.}:TArray<double>{46.,43.,40.,47.5};
 for(const double D:Dists)for(const double Turn:{double(UE_DOUBLE_PI),2.4,-2.4,1.9,-1.9,2.8,-2.8})
 {
  const double Y=Yaw+Turn;const FVector A=E+FVector(-FMath::Sin(Y)*D,0,-FMath::Cos(Y)*D);
  double X=0,Z=0;if(!S47OpenLand::RoadOf(Saro,A.X,A.Z,X,Z))continue;
  if(Fits(FVector2D(X,Z),bAgain&&!bKept?FMath::Min(30.,NearN-1):bKeptLate?35.:NearN-1,FarN,true)){KeptWaitSince=-1;OutRoad=Ground(X,Z);OutWhere=TEXT("dark");Took(TEXT("dark"));KeptLog(D);return true;}
 }
 return false;
}

FS47MissionFacts FS47FarmScares::Facts()
{
 FS47MissionFacts F;
 const double Clock=M->Freeform->Clock();F.Clock=Clock;F.Night=Visit();F.bNight=IsNight(Clock);
 F.bDriving=M->World&&M->World->bDriving;
 F.bOpen=Ready()&&!M->Freeform->InTutorial()&&F.bNight&&Visit()>0;
 F.bBusy=(M->Freeform->Director&&M->Freeform->Director->OtherDramaticHere())||(M->Freeform->Taken&&M->Freeform->Taken->Busy()); // MISSION-WAIT-PLACE-20261117
 F.Near=[this](const FString& A,double R){return Near(A,R);};
 F.Gate=[this](const FS47MissionScene& Sc)->bool
 {
  const double Dwell=bQuick?1:0;
  FVector2D P;if(!RoadPos(P))return false;
  if(Sc.Id==TEXT("barn_in"))return InBarn(P)&&InBarnFor>=1.5;
  if(InBarn(P,.5))return false;
  if(Sc.Id==TEXT("barn_door"))return InHouse()&&LookingAt(BarnDoor()+FVector(0,1.2,0),FMath::Cos(FMath::DegreesToRadians(13.)),true);
  if(Sc.Id==TEXT("window_up")){S47FarmWindows::FWindow W;return AtUpperWindow(W);}
  if(Sc.Id==TEXT("tall")||Sc.Id==TEXT("tall_again"))
  {
   const bool bAgain=Sc.Id==TEXT("tall_again");
   if(InHouse()||OutsideFor<(bQuick?1:14))return false;
   if(bAgain&&(St.Seen.FindRef(TEXT("tall"))!=Visit()||SinceTall<(bQuick?2:45)))return false;
   return FindTall(bAgain,TallFeet,TallSpot);
  }
  if(Sc.Id==TEXT("radio"))
  {
   const FVector R=FS47Missions::NotePoint();
   return InHouse()&&InsideFor>=(Dwell>0?1:22)&&(FVector2D::Distance(P,FVector2D(R.X,R.Z))>5||FMath::Abs(M->Player->FloorY-R.Y)>2);
  }
  if(Sc.Id==TEXT("house_steps"))return InHouse()&&InsideFor>=(Dwell>0?1:12);
  if(Sc.Id==TEXT("doors"))
  {
   if(!bWasInHouse||InHouse()||AwayFor<(bQuick?1:15)||FVector2D::Distance(P,HouseRoad)<18||!M->Freeform->HouseDoors)return false;
   if(LookingAt(FVector(HouseRoad.X,S47FarmHouse::PadY()+1.5,HouseRoad.Y),.5,false))return false;
   const FS47FarmHouseDoors& Ds=*M->Freeform->HouseDoors;for(int32 I=0;I<Ds.Num();++I)if(!Ds.IsOpen(I))return true;
   return false;
  }
  return true;
 };
 return F;
}
bool FS47FarmScares::HoldsSlot() const
{
 if(!bOn||!M||!M->Freeform||St.Active.IsEmpty())return false;
 FS47MissionFacts F;F.bDriving=M->World&&M->World->bDriving;F.Near=[this](const FString& A,double R){return Near(A,R);};
 return S47Mission::HoldsSlot(Def(),St,F);
}
bool FS47FarmScares::Busy() const
{
 const FS47MissionScene* Sc=Def().Scene(St.Active);
 return bOn&&Sc&&Sc->bDramatic;
}
void FS47FarmScares::EndForRest()
{
 if(St.Active.IsEmpty())return;
 const FString Was=St.Active;S47Mission::End(Def(),St,false,Visit());Ended(Was,false);
}

// ---------------------------------------------------------------- the step
void FS47FarmScares::StepVisit(double Dt)
{
 FVector2D P;const bool bRead=RoadPos(P);
 const bool bHere=bRead&&FVector2D::Distance(P,YardRoad)<(bOnFarm?OffFarm:OnFarm);
 if(bHere&&!bOnFarm)
 {
  St.Vars.Add(TEXT("visit"),Visit()+1);bWasInHouse=false;InsideFor=OutsideFor=AwayFor=InBarnFor=0;SinceTall=1e9;Flipped.Empty();FlipIndex=-1;bToldDoor=false;
  UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: visit %d begins"),Visit());
 }
 bOnFarm=bHere;
 if(!bOnFarm){if(bDoorShut)Door(false,false);return;}
 SinceTall+=Dt;
 if(InHouse()){InsideFor+=Dt;OutsideFor=0;AwayFor=0;bWasInHouse=true;}
 else
 {
  InsideFor=0;
  if(InBarn(P,.5))OutsideFor=0;else OutsideFor+=Dt;
  AwayFor=bWasInHouse&&FVector2D::Distance(P,HouseRoad)>=18?AwayFor+Dt:0;
 }
 InBarnFor=InBarn(P)?InBarnFor+Dt:0;
 // The door that stands otherwise: said once, when it is in view again.
 if(FlipIndex>=0&&!bToldDoor&&M->Freeform->HouseDoors&&FVector2D::Distance(P,HouseRoad)<14)
 {
  const FVector A=M->Freeform->HouseDoors->Middle(FlipIndex);double X=0,Z=0;
  if(S47OpenLand::RoadOf(Saro,A.X,A.Z,X,Z)&&LookingAt(FVector(X,A.Y+1.1,Z),.8,true)){bToldDoor=true;Toast(Say::Door,4);}
 }
 // Not locked: leaning into the shut leaf slides it open.
 ShutFor=bDoorShut?ShutFor+Dt:0;
 if(bDoorShut&&ShutFor>=1.5)
 {
  const FVector D=BarnDoor();if(FVector2D::Distance(P,FVector2D(D.X,D.Z))<1.9){Door(false,true);Toast(Say::Push,3);}
 }
}
void FS47FarmScares::Step(double Dt,bool bOtherBusy)
{
 if(!bOn||!M||!M->Freeform||!M->Freeform->Active()||!FMath::IsFinite(Dt)||Dt<0)return;
 Build();StepVisit(Dt);
 if(bHold)
 {
  if(!St.Active.IsEmpty()){const FString Was=St.Active;S47Mission::End(Def(),St,false,Visit());Ended(Was,false);}
  Draw(Dt);return;
 }
 FS47MissionFacts F=Facts();F.bBusy|=bOtherBusy;
 FString Sc;const ES47MissionStep R=S47Mission::Step(Def(),St,F,Dt,Sc);
 switch(R)
 {
 case ES47MissionStep::Started:Begun(Sc);break;
 case ES47MissionStep::Ended:Ended(Sc,true);break;
 case ES47MissionStep::Interrupted:Ended(Sc,false);break;
 default:break;
 }
 if(!St.Active.IsEmpty())Scene(Dt);
 Draw(Dt);
}
void FS47FarmScares::Warn(const FString& Sc,const FVector& Road)
{
 // The walkie first and the lamp: FS47Omen's one source for every reader, short and under the engine's cough; and the walkie's own
 // crackle, so a reader that misses it tonight does not leave the scene unannounced.
 ++WarnCount;
 if(M->Omen){FS47OmenSource Src;Src.Id=TEXT("mission:farm:")+Sc;Src.At=ToArea(Road);Src.Severity=WarnSeverity;Src.Reach=WarnReach;Src.bComing=true;M->Omen->Post(Src,WarnSeconds);}
 if(M->Audio){FS47Sound O;O.Gain=.28f;M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_short"),TEXT("click")),O);}
}
void FS47FarmScares::Begun(const FString& Sc)
{
 UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: %s starts (visit %d)"),*Sc,Visit());
 Sweep=Pulse=SeenFor=LeaveFor=TallLit=0;bFled=bTallGoing=bToldA=bToldB=bCredited=false;StepsDone=0;NextSound=.6;
 for(bool& G:bPaleGone)G=false;
 FVector2D P;RoadPos(P);const FVector Here=Ground(P.X,P.Y);
 if(Sc==TEXT("barn_door"))
 {
  Warn(Sc,BarnDoor());
  if(!BuildBodies(false)){for(bool& G:bPaleGone)G=true;return;}
  // In the doorway (x -.1 to 2.7 free), two out on the sill and one a step inside; off round the west corner, and into the dark.
  static const double Feet[3][2]={{.4,-6.0},{1.5,-6.5},{2.3,-5.2}},Goal[3][2]={{-8.9,-6.6},{-9.2,-4.2},{1.6,-1.4}};
  for(int32 I=0;I<3;++I){PaleFeet[I]=BarnGround(Feet[I][0],Feet[I][1]);PaleGoal[I]=BarnGround(Goal[I][0],Goal[I][1]);}
 }
 if(Sc==TEXT("tall")||Sc==TEXT("tall_again"))
 {
  Warn(Sc,TallFeet);
  if(!BuildBodies(true)){bTallGoing=true;return;}
  TallStart=FVector2D::Distance(P,FVector2D(TallFeet.X,TallFeet.Z));
  UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: the tall one stands %.0f m off (%s)"),TallStart,*TallSpot);
 }
 if(Sc==TEXT("window_up"))
 {
  S47FarmWindows::FWindow W;if(!AtUpperWindow(W)){S47FarmWindows::Reserve(TEXT("WindowUpYard"),W);}
  Warn(Sc,W.Road);
  const FVector Side(W.Out.Z,0,-W.Out.X);
  const FVector A=W.Road+W.Out*16-Side*16,B=W.Road+W.Out*22+Side*16;
  SweepFrom=Ground(A.X,A.Z)+FVector(0,4.5,0);SweepTo=Ground(B.X,B.Z)+FVector(0,6,0);
  UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: window %s (%s)"),*W.Name,*W.From);
 }
 if(Sc==TEXT("radio"))Warn(Sc,FS47Missions::NotePoint());
 if(Sc==TEXT("house_steps"))Warn(Sc,Here);
 if(Sc==TEXT("barn_in"))Warn(Sc,BarnMid());
 if(Sc==TEXT("doors")&&M->Freeform->HouseDoors)
 {
  // A closed door opened while nobody was looking: never one shut, never locked, so every way out stays as it was or wider.
  FS47FarmHouseDoors& Ds=*M->Freeform->HouseDoors;int32 Pick=-1;double Best=-1;
  for(int32 I=0;I<Ds.Num();++I)if(!Ds.IsOpen(I)){const FVector A=Ds.Middle(I);const double D=FVector::Dist(A,M->Player->Pos);if(D>Best){Best=D;Pick=I;}}
  if(Pick>=0){Ds.SetOpenQuietly(Pick,true);FlipIndex=Pick;Flipped=Ds.NameOf(Pick);bToldDoor=false;UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: door %s opened while away"),*Flipped);}
 }
 M->RequestAutosave();
}
void FS47FarmScares::Ended(const FString& Sc,bool bWhole)
{
 UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: %s %s (visit %d)"),*Sc,bWhole?TEXT("ends"):TEXT("interrupted"),Visit());
 if(Sc==TEXT("barn_door")||Sc==TEXT("tall")||Sc==TEXT("tall_again"))HideBodies();
 if(Sc==TEXT("tall")||Sc==TEXT("tall_again"))SinceTall=0;
 if(Sc==TEXT("radio"))Radio(false);
 Sweep=Pulse=0;bTallGoing=false;
 if(M)M->RequestAutosave();
}
void FS47FarmScares::Scene(double Dt)
{
 const double T=St.ActiveAge;const FString Sc=St.Active;
 const AS47Walker* Pl=M->Player.Get();if(!Pl)return;
 const FVector Eye=EyeOf(Pl);
 const auto EndWhole=[this](const FString& Id){S47Mission::End(Def(),St,true,Visit());Ended(Id,true);};
 const auto YawTo=[](const FVector& From,const FVector& To){return FMath::Atan2(To.Z-From.Z,To.X-From.X);};
 if(Sc==TEXT("window_up"))
 {
  const double U=T-1.2;
  Sweep=U<0?0:FMath::Clamp(FMath::Min(U/.4,(5.6-U)/1.2),0.,1.);
  if(!bToldA&&U>=.4){bToldA=true;Toast(Say::Sweep,5);}
  if(U>5.8)EndWhole(Sc);
  return;
 }
 if(Sc==TEXT("barn_door"))
 {
  bool bAll=true;
  for(int32 I=0;I<3;++I)
  {
   const TSharedPtr<FS47PaleBody>& B=Look->Pale[I];if(bPaleGone[I]||!B||!B->bBuilt){bPaleGone[I]=true;continue;}
   bAll=false;
   FVector At=PaleFeet[I];
   if(!bFled)
   {
    // Lurking: a slow lean and shift in the doorway, faces toward the house.
    const FVector Base=PaleFeet[I];At=Base+FVector(FMath::Sin(T*.55+I*2.1)*.25,0,FMath::Cos(T*.4+I)*.15);
    const FVector House=ToArea(FVector(HouseRoad.X,At.Y,HouseRoad.Y));
    const FVector A=ToArea(At);const double Y=YawTo(A,House);
    B->Act=ES47Clip::Num;B->Stand=ES47Clip::Listen;
    B->Apply(true,A,Y,Y+FMath::Sin(T*.8+I)*.3,0,0,T,FS47PaleBody::EPose::Listen);
   }
   else
   {
    const FVector D=PaleGoal[I]-PaleFeet[I];const double Len=D.Size();
    if(Len>.4)PaleFeet[I]+=D/Len*FMath::Min(Len,(3.8+.4*I)*Dt);
    PaleFeet[I].Y=S47FarmWorld::FloorRoad(PaleFeet[I].X,PaleFeet[I].Z);
    const FVector A=ToArea(PaleFeet[I]),G=ToArea(PaleGoal[I]);
    B->Act=ES47Clip::Num;B->Stand=ES47Clip::Num;
    B->Apply(true,A,YawTo(A,G),YawTo(A,G),1.4,LeaveFor*9,T,FS47PaleBody::EPose::Chase);
    if(Len<.5||(LeaveFor>.7&&!B->Rendered())||LeaveFor>3.4){bPaleGone[I]=true;B->Apply(false,A,0,0,0,0,T,FS47PaleBody::EPose::Walk);}
   }
  }
  if(!bFled)
  {
   // Seen: one of them drawn, and in the middle of the look (about 30 degrees round it).
   bool bSeen=false;
   for(int32 I=0;I<3;++I)if(!bPaleGone[I]&&Look->Pale[I]&&Look->Pale[I]->Rendered()&&LookingAt(PaleFeet[I]+FVector(0,1.2,0),FMath::Cos(FMath::DegreesToRadians(30.)),false))bSeen=true;
   SeenFor=bSeen?SeenFor+Dt:FMath::Max(0.,SeenFor-Dt*.5);
   if(SeenFor>=1.)
   {
    bFled=true;LeaveFor=0;
    for(int32 I=0;I<4;++I)Sfx(TEXT("stepGravel2"),PaleFeet[I%3],.55f,1600,1.3f,.08f+I*.17f);
    Sfx(TEXT("thudSoft"),BarnDoor(),.5f,500);
    UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: the pale ones seen %.1f s: they hurry off"),SeenFor);
   }
  }
  else LeaveFor+=Dt;
  if(bFled&&(bAll||(bPaleGone[0]&&bPaleGone[1]&&bPaleGone[2])))
  {
   if(!bToldA){bToldA=true;Toast(Say::Pale,5);}
   EndWhole(Sc);
  }
  return;
 }
 if(Sc==TEXT("tall")||Sc==TEXT("tall_again"))
 {
  const TSharedPtr<FS47PaleBody>& B=Look->Tall;
  if(!B||!B->bBuilt){EndWhole(Sc);return;}
  FVector2D P;RoadPos(P);const double Dist=FVector2D::Distance(P,FVector2D(TallFeet.X,TallFeet.Z));
  const FVector A=ToArea(TallFeet);
  if(!bTallGoing)
  {
   const FVector Me(Pl->Pos.X,A.Y,Pl->Pos.Z);const double Y=YawTo(A,Me);
   B->Act=ES47Clip::Num;B->Stand=FMath::Fmod(T,26.)<17?ES47Clip::Observe:ES47Clip::Idle;
   B->Apply(true,A,Y,Y,0,0,T,FS47PaleBody::EPose::Walk);
   Readable(true,A);
   const bool bCloser=Dist<TallStart-TallStep;
   const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn&&Dist<70&&LookingAt(TallFeet+FVector(0,2.2,0),.955,true);
   // PLAY-1126-07 (s47.farm.TallSeen): caught in the lamp it stands there TallLampHold seconds, looking back, before it goes
   TallLit=bLamp?TallLit+Dt:0;
   if(bCloser||(bLamp&&(!TallSeenOn()||TallLit>=TallLampHold)))
   {
    bTallGoing=true;LeaveFor=0;TallLit=0;
    UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: the tall one goes (%s, %.0f m)"),bLamp?TEXT("the lamp on it"):TEXT("walked toward"),Dist);
   }
  }
  else
  {
   // It turns from the player and steps out of the light; gone as soon as it is not drawn, or soon after.
   LeaveFor+=Dt;
   const FVector Me(Pl->Pos.X,A.Y,Pl->Pos.Z);const double Y=YawTo(Me,A);
   const FVector Dir(FMath::Cos(Y),0,FMath::Sin(Y));FVector Road=TallFeet;
   // (the area is the road shifted: a step in the one is the same step in the other)
   Road+=FVector(Dir.X,0,Dir.Z)*1.5*Dt;Road.Y=S47FarmWorld::FloorRoad(Road.X,Road.Z);TallFeet=Road;
   B->Act=ES47Clip::Num;B->Stand=ES47Clip::Num;
   B->Apply(true,ToArea(TallFeet),Y,Y,.85,LeaveFor*3,T,FS47PaleBody::EPose::Walk);
   Readable(true,ToArea(TallFeet));
   if((LeaveFor>.4&&!B->Rendered())||LeaveFor>2.8)EndWhole(Sc);
  }
  return;
 }
 if(Sc==TEXT("radio"))
 {
  if(!bRadio&&!bToldA&&T>=1.){bToldA=true;Radio(true);Toast(Say::RadioOn,6);}
  if(bRadio)
  {
   const FVector R=FS47Missions::NotePoint();FVector2D P;
   if(RoadPos(P)&&FVector2D::Distance(P,FVector2D(R.X,R.Z))<2.4&&FMath::Abs(Pl->FloorY-S47FarmWorld::FloorRoad(R.X,R.Z,Pl->FloorY))<1.5)
   {Radio(false);Toast(Say::RadioOff,3);EndWhole(Sc);return;}
  }
  return;
 }
 if(Sc==TEXT("house_steps"))
 {
  // On the other floor (V2), or at the far end of the house (v1, one floor): never where the player is.
  TArray<FVector> Where;const bool bV2=S47FarmHouseV2::Has();const bool bUp=Upstairs();
  if(bV2&&!bUp)Where={S47FarmHouseV2::Point(4.5,7.0,2.8),S47FarmHouseV2::Point(6.2,7.1,2.8),S47FarmHouseV2::Point(7.9,6.9,2.8),S47FarmHouseV2::Point(9.4,6.4,2.8),S47FarmHouseV2::Point(9.8,4.6,2.8)};
  else if(bV2)Where={S47FarmHouseV2::Point(9.0,6.0,0),S47FarmHouseV2::Point(8.6,4.8,0),S47FarmHouseV2::Point(7.6,3.4,0),S47FarmHouseV2::Point(6.0,2.4,0),S47FarmHouseV2::Point(6.0,1.2,0)};
  else
  {
   FVector2D P;RoadPos(P);const double Sgn=P.X<HouseRoad.X?1:-1;
   for(int32 I=0;I<5;++I)Where.Add(FVector(HouseRoad.X+Sgn*(4.6-I*.55),S47FarmHouse::PadY(),HouseRoad.Y-1.5+I*.6));
  }
  static const double At[5]={1.3,1.95,2.6,3.3,4.1};
  while(StepsDone<5&&T>=At[StepsDone])
  {
   const FVector W=Where[StepsDone];
   Sfx(*FString::Printf(TEXT("stepConcrete%d"),StepsDone%4==3?3:StepsDone%2),W,.75f,bV2?650.f:900.f,.85f);Sfx(TEXT("thudSoft"),W,.35f,380);
   if(StepsDone==0)Toast(bV2?(bUp?Say::StepsDown:Say::StepsUp):Say::StepsFar,5);
   ++StepsDone;
  }
  return;
 }
 if(Sc==TEXT("barn_in"))
 {
  // The animals first, then the light behind the boards with its hum growing, and at last the door.
  NextSound-=Dt;
  if(NextSound<=0)
  {
   NextSound=FMath::FRandRange(1.1f,2.8f);
   const int32 K=FMath::RandRange(0,3);const FVector Stall=Barn(K<2?6.6:-6.2,FMath::FRandRange(-3.5f,3.5f),.4);
   if(K==0||K==2)Sfx(TEXT("thudSoft"),Stall,.7f,420,FMath::FRandRange(.8f,1.1f));
   else if(K==1)Sfx(TEXT("metalTap"),Stall,.45f,2400,FMath::FRandRange(.7f,.9f));
   else Sfx(K%2?TEXT("doorCreak1"):TEXT("doorCreak0"),Stall,.35f,1500,.7f);
  }
  if(!bToldA&&T>=2.5){bToldA=true;Toast(Say::Animals,5);}
  const double Ramp=FMath::Clamp((T-1.5)/5.,0.,1.);
  Pulse=Ramp*(.3+.7*(.5+.5*FMath::Sin(T*UE_DOUBLE_PI*2/2.6)));
  if(!bToldB&&T>=6.5){bToldB=true;Toast(Say::Boards,6);}
  if(!bCredited&&T>=8){bCredited=true;if(Owner)Owner->BarnInside();}
  FVector2D P;
  if(!bSlammed&&T>=SlamAfter&&!bDoorShut&&RoadPos(P)&&InBarn(P)){bSlammed=true;Door(true,true);Toast(Say::Slam,6);}
  return;
 }
}

// ---------------------------------------------------------------- bodies, sounds, the door
bool FS47FarmScares::BuildBodies(bool bTall)
{
 AS47Web* W=M->Web.Get();if(!IsValid(W)||!W->IsLoaded())return false;
 if(Look->Web.Get()!=W){Look->Web=W;for(auto& P:Look->Pale)P.Reset();Look->Tall.Reset();Look->bBuilt=false;Look->bTallReadable=false;}
 // The game's own bodies: the Pale One's and the Tall One's Tripo meshes with their clips and their eyes' glint (S47EyeGlint, by the
 // body's asset), as the site visits build them (FS47FarmSite::PutBody); without those, SC02's pale parts.
 if(bTall)
 {
  if(!Look->Tall){Look->bTallReadable=false;Look->Tall=MakeShared<FS47PaleBody>();Look->Tall->CreatureAsset=S47KindBody::Tall;Look->Tall->Style=ES47PaleStyle::Tall;}
  if(Look->Tall->bBuilt)return true;
  Look->bTallReadable=false; // NIGHT1-VISIBLE (review): a body (re)built has its own channels and glints: the rim and glint set again
  return Look->Tall->Build(W,TEXT("#root"),TEXT("FarmScareTall"));
 }
 bool bAny=false;
 for(int32 I=0;I<3;++I)
 {
  if(!Look->Pale[I]){Look->Pale[I]=MakeShared<FS47PaleBody>();Look->Pale[I]->CreatureAsset=S47KindBody::Pale;}
  const FString Name=FString::Printf(TEXT("FarmScarePale%d"),I);
  bAny|=Look->Pale[I]->bBuilt||Look->Pale[I]->Build(W,TEXT("#root"),*Name);
 }
 return bAny;
}
void FS47FarmScares::HideBodies()
{
 if(!Look)return;
 for(auto& P:Look->Pale)if(P&&P->bBuilt)P->Apply(false,FVector::ZeroVector,0,0,0,0,0,FS47PaleBody::EPose::Walk);
 if(Look->Tall&&Look->Tall->bBuilt)Look->Tall->Apply(false,FVector::ZeroVector,0,0,0,0,0,FS47PaleBody::EPose::Walk);
 Readable(false,FVector::ZeroVector);
 for(bool& G:bPaleGone)G=true;
}
void FS47FarmScares::Readable(bool bShow,const FVector& FeetArea)
{
 // NIGHT1-VISIBLE-20261204 s47.farm.ScareReadable (S47FarmScares.h): as the title's Tall One at the fence (MENU-TALL2, S47Flow): a faint
 // cold light from behind and above on its own lighting channel, which only the body takes (its edge reads, its front stays dark, nothing
 // round it is lit: no light without a source), and its eyes' glint a fixed few pixels across. Read live; 0 puts the body back as it was.
 if(!Look||!Look->Tall||!Look->Tall->bBuilt)return;
 FS47PaleBody& B=*Look->Tall;
 const bool bWant=bShow&&ScareReadableOn()&&M&&M->Player&&IsValid(M->Web.Get());
 const auto Channel=[&B](bool bOwn)
 {
  if(UPoseableMeshComponent* Skin=B.Creature.Mesh.Get())if(Skin->LightingChannels.bChannel1!=bOwn)Skin->SetLightingChannels(Skin->LightingChannels.bChannel0,bOwn,Skin->LightingChannels.bChannel2);
  for(const auto& C:B.All)if(UStaticMeshComponent* P=C.Get())if(P->LightingChannels.bChannel1!=bOwn)P->SetLightingChannels(P->LightingChannels.bChannel0,bOwn,P->LightingChannels.bChannel2);
 };
 if(!bWant)
 {
  if(Look->bTallReadable)
  {
   Look->bTallReadable=false;Channel(false);
   S47EyeGlint::SetTint(B.Creature.Glints,FLinearColor::White);S47EyeGlint::SetSize(B.Creature.Glints,0);
  }
  if(UPointLightComponent* Rim=Look->TallRim.Get())if(Rim->IsVisible())Rim->SetVisibility(false);
  if(UPointLightComponent* Key=Look->TallKey.Get())if(Key->IsVisible())Key->SetVisibility(false);
  return;
 }
 AS47Web* W=M->Web.Get();
 const bool bFirst=!Look->bTallReadable;
 if(bFirst){Look->bTallReadable=true;Channel(true);}
 // TALL-READABLE2-20261204 (d256: still not seen at 28 m): the rim (140 lm straight behind lit only the back, nothing from the front) is now
 // brighter and off to one side behind it, so the edge toward the player reads; and a dim cold key from the player's side and above (the
 // moon's share) makes the body a grey shape against the dark. Both on lighting channel 1, which only the body takes.
 const auto MakeLight=[W](TWeakObjectPtr<UPointLightComponent>& Slot,const TCHAR* Name,double RadiusCm)->UPointLightComponent*
 {
  UPointLightComponent* L=Slot.Get();
  if(L&&L->GetOwner()==W)return L;
  L=NewObject<UPointLightComponent>(W,MakeUniqueObjectName(W,UPointLightComponent::StaticClass(),Name));
  L->SetupAttachment(W->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Lumens);L->SetLightColor(FLinearColor(.55f,.68f,1.f));
  L->SetAttenuationRadius(float(RadiusCm));L->SetSourceRadius(4);L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(0);
  L->SetIndirectLightingIntensity(0.f);
  L->SetLightingChannels(false,true,false);
  L->RegisterComponent();
  Slot=L;
  return L;
 };
 UPointLightComponent* Rim=MakeLight(Look->TallRim,TEXT("S47FarmScareTallRim"),600);
 UPointLightComponent* Key=MakeLight(Look->TallKey,TEXT("S47FarmScareTallKey"),900);
 const AS47Walker* Pl=M->Player.Get();
 FVector Away=FeetArea-FVector(Pl->Pos.X,FeetArea.Y,Pl->Pos.Z);Away.Y=0;Away=Away.GetSafeNormal();
 const FVector Side(-Away.Z,0,Away.X);
 Rim->SetWorldLocation(S47Three::ToUE(FeetArea+Away*1.2+Side*1.1+FVector(0,2.7,0)));
 Key->SetWorldLocation(S47Three::ToUE(FeetArea-Away*3.+Side*2.5+FVector(0,3.6,0)));
 const float RimLm=FMath::Max(0.f,CvFarmScareRimLm.GetValueOnGameThread()),KeyLm=FMath::Max(0.f,CvFarmScareKeyLm.GetValueOnGameThread());
 Rim->SetIntensity(RimLm);Key->SetIntensity(KeyLm);
 if(Rim->IsVisible()!=(RimLm>0))Rim->SetVisibility(RimLm>0);
 if(Key->IsVisible()!=(KeyLm>0))Key->SetVisibility(KeyLm>0);
 // the glint: about ReadableEyePx pixels at 1440 lines (a 59 degree tall view), however far, its strength as the title's
 const double Metres=FVector::Dist(S47Three::ToUE(FeetArea+FVector(0,2.2,0)),Pl->EyeUE())/100.;
 S47EyeGlint::SetTint(B.Creature.Glints,FLinearColor(.82f,.92f,1.f)*float(ReadableGlint));
 S47EyeGlint::SetSize(B.Creature.Glints,ReadableEyePx*.00078*Metres);
 if(bFirst)
 {
  const UPoseableMeshComponent* Skin=B.Creature.Mesh.Get();
  UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: the tall one readable at %.0f m: rim %.0f lm, key %.0f lm (channel 1 on the skin %s, %d parts), %d eye glints at %.1f cm, %.1f x"),
   Metres,RimLm,KeyLm,Skin?(Skin->LightingChannels.bChannel1?TEXT("yes"):TEXT("NO")):TEXT("none"),B.All.Num(),B.Creature.Glints.Num(),ReadableEyePx*.078*Metres,ReadableGlint);
 }
}
int32 FS47FarmScares::PalesShown() const{int32 N=0;if(St.Active==TEXT("barn_door"))for(int32 I=0;I<3;++I)N+=!bPaleGone[I]&&Look->Pale[I]&&Look->Pale[I]->bBuilt?1:0;return N;}
bool FS47FarmScares::TallShown() const{return (St.Active==TEXT("tall")||St.Active==TEXT("tall_again"))&&Look->Tall&&Look->Tall->bBuilt;}
double FS47FarmScares::TallDistance() const{FVector2D P;return TallShown()&&RoadPos(P)?FVector2D::Distance(P,FVector2D(TallFeet.X,TallFeet.Z)):-1;}
void FS47FarmScares::Toast(const FString& Text,double Secs) const{if(M&&M->UI)M->UI->Toast(Text,float(Secs));}
void FS47FarmScares::Sfx(const TCHAR* Name,const FVector& Road,float Gain,float Lp,float Rate,float When) const
{
 if(!M||!M->Audio||!M->Web||M->Web->Area()!=Saro)return;
 FS47Sound O;O.At=ToArea(Road);O.Gain=Gain;O.Lp=Lp;O.Rate=Rate;O.When=When;M->Audio->Sfx(Name,O);
}
void FS47FarmScares::Radio(bool bOnNow)
{
 static const FString Key(TEXT("s47FarmRadio"));
 if(bOnNow==bRadio||!M||!M->Audio)return;
 bRadio=bOnNow;
 const FVector R=FS47Missions::NotePoint()+FVector(.5,.1,0);
 if(!bOnNow){M->Audio->Stop(Key,.05f);Sfx(TEXT("click"),R,.6f,0);return;}
 if(M->Web->Area()!=Saro)return;
 Sfx(TEXT("click"),R,.6f,0);
 // Stand-in: the set's static from what the game has (as the predecessor's wagon radio), and a far station's voice under it (the
 // CB's recorded mumble, low-passed). No radio model on the bench.
 FS47Sound O;O.Gain=.24f;O.bLoop=true;O.At=ToArea(R);O.Lp=2600;M->Audio->LoopSfx(Key,TEXT("radio_static"),O);
 US47Audio* A=M->Audio.Get();if(!A->Ctx.IsValid())return;
 const TSharedPtr<FS47AudioNode> Spk=A->Spatial(ToArea(R),1.5f);if(!Spk.IsValid())return;
 const TSharedRef<FS47AudioContext> Ctx=A->Ctx.ToSharedRef();
 FS47AudioContext::FBatch Batch(*Ctx);
 auto F=Ctx->CreateBiquadFilter();F->SetType(TEXT("lowpass"));F->Frequency.SetValue(1700.f);F->Connect(Spk);
 S47CB::FOverSound Over=S47CB::Recorded(false);TArray<TSharedPtr<FS47BufferSourceNode>> Sources;
 S47CB::Over(Ctx,F,Over,S47CB::StaticBed(A),Over.Voice.IsEmpty()?FString(Say::RadioLine):FString(),7.,Ctx->CurrentTime()+.4,.3,Sources);
}
void FS47FarmScares::Door(bool bShut,bool bLoud)
{
 if(bShut==bDoorShut)return;
 bDoorShut=bShut;
 if(bLoud&&bShut){Sfx(TEXT("doorMetal"),BarnDoor()+FVector(0,1.5,0),1.f,0);Sfx(TEXT("thudSoft"),BarnDoor(),.9f,600);}
 else if(bLoud)Sfx(TEXT("doorCreak0"),BarnDoor()+FVector(0,1.5,0),.6f,0,.8f);
 UE_LOG(LogS47FarmScares,Display,TEXT("S47 farm scares: the barn door %s"),bShut?TEXT("slams shut"):TEXT("slides open"));
}
void FS47FarmScares::Build()
{
 if(!M||!IsValid(M->Web.Get())||!M->Web->IsLoaded()||!M->Inter||!Ready())return;
 AS47Web* W=M->Web.Get();if(Look->bBuilt&&Look->Web.Get()==W)return;
 if(Look->Web.Get()!=W){for(auto& P:Look->Pale)P.Reset();Look->Tall.Reset();Look->bTallReadable=false;}
 Look->Web=W;Look->bBuilt=true;
 const int32 Root=W->Handle(TEXT("ext.group"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 Look->bSweepRig=Look->SweepRig.Build(W,1,ES47StrangeKind::Low,TEXT("S47FarmScareSweep"),&SweepTune());
 Look->bBoardsRig=Look->BoardsRig.Build(W,2,ES47StrangeKind::Low,TEXT("S47FarmScareBoards"),&BoardsTune());
 if(!Base||!Cube||!Sphere)return;
 const auto Make=[&](const TCHAR* Name,UStaticMesh* Mesh,uint32 Color,double Emit)->UStaticMeshComponent*
 {
  auto* C=NewObject<UStaticMeshComponent>(W,Name);C->SetupAttachment(W->GetRootComponent());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCastShadow(Emit<=0);
  auto* Mat=UMaterialInstanceDynamic::Create(Base,W);Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Color));Mat->SetScalarParameterValue(TEXT("Roughness"),.9f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
  Mat->SetScalarParameterValue(TEXT("EmissivePower"),float(Emit));if(Emit>0)Mat->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(Color));C->SetMaterial(0,Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();C->SetVisibility(false);
  return C;
 };
 // Stand-in: the barn door's leaf, a slab of weathered boards over the free opening (the barn's own sliding leaves are in its mesh).
 if(UStaticMeshComponent* C=Make(TEXT("S47FarmScareBarnLeaf"),Cube,0x6b5a47,0))
 {
  Look->Leaf=C;
  if(Root>=0)
  {
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
   const FString Id(TEXT("ff:farm:barnleaf"));const TWeakPtr<uint8> Guard=Look->Life;
   const FS47Obj Obj=W->ObjAt(W->AdoptNode(C,Root,Id));
   if(Obj)
   {
    W->MarkUsable(Obj.I,Id);
    FS47Interactable It;It.Id=Id;It.Object=Obj;It.Range=2.6;
    It.Label=[this,Guard]{return Guard.IsValid()&&bDoorShut?FString(Say::DoorLabel):FString();};
    It.Use=[this,Guard]{if(Guard.IsValid()&&bDoorShut){Door(false,true);Toast(Say::Push,3);}};
    It.Examine=It.Label;M->Inter->Add(It);
   }
  }
 }
 // Without the rig (-S47FxOff): plain glowing spheres where the lights are.
 for(int32 I=0;I<3;++I)if(UStaticMeshComponent* C=Make(*FString::Printf(TEXT("S47FarmScareGlow%d"),I),Sphere,0xdfe9ff,12))Look->Spheres[I]=C;
}
// TOMTEST-20261125: the barn's two lights (barn_in) where they can be seen from its floor and its door; 0 = old (outside the back boards, on the loft)
static TAutoConsoleVariable<int32> CvFarmTallSeen(TEXT("s47.farm.TallSeen"),1,TEXT("PLAY-1126-07: 1 the tall one at the farm stands 25 to 32 m off and holds 1.3 s in the lamp before it goes. 0: 40 to 48 m, gone as the lamp touches it."));
bool FS47FarmScares::TallSeenOn(){return CvFarmTallSeen.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CvFarmTallKeptFar(TEXT("s47.farm.TallKeptFar"),1,TEXT("N-01-20261204: 1 (default) before night 5 and before 22:00 the tall one at the farm keeps 40 to 48 m (S47FeltEvents::NearContactAllowed / ObserverKeptFar), whatever s47.farm.TallSeen says. 0: as before (28 m with TallSeen). Read live."));
bool FS47FarmScares::TallKeptFarOn(int32 Night,double Hour)
{
 if(CvFarmTallKeptFar.GetValueOnAnyThread()==0)return false;
 const double H=Hour<6.?Hour+24.:Hour; // after midnight is still the same night
 return !S47FeltEvents::NearContactAllowed(Night,H)||S47FeltEvents::ObserverKeptFar(Night);
}
static TAutoConsoleVariable<int32> CvFarmScareReadable(TEXT("s47.farm.ScareReadable"),1,TEXT("NIGHT1-VISIBLE-20261204 (blind critic d255: the tall one 28 m off in the dark was never seen without a lamp): 1 (default) the tall one stands in the yard lamp's pool when it burns and a spot there fits, ")
 TEXT("and wherever it stands it has a faint cold rim from behind on its own lighting channel (only the body is lit by it) and its eyes' glint a few pixels across. 0 as before. Read live."));
bool FS47FarmScares::ScareReadableOn(){return CvFarmScareReadable.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CvFarmBarnLightLow(TEXT("s47.farm.BarnLightLow"),1,TEXT("TOMTEST-20261125: 1 the barn scare's two lights low against the back wall inside and hanging under the hay loft, seen from the floor and the door (the loft cannot be climbed); 0 = old: outside the back boards and up on the loft."),ECVF_Default);
void FS47FarmScares::Draw(double Dt)
{
 if(!Look||!M||!M->Player||!M->Web)return;
 Look->Time+=Dt;
 const bool bHere=M->Web->Area()==Saro;
 // The leaf slides (a third of a second shut, longer open).
 DoorK=FMath::Clamp(DoorK+(bDoorShut?Dt/.3:-Dt/.9),0.,1.);
 if(UStaticMeshComponent* L=Look->Leaf.Get())
 {
  const bool bShow=bHere&&DoorK>.01;L->SetVisibility(bShow);
  if(bShow)
  {
   const FVector Open=Barn(-1.15,-5.64,1.72),Shut=Barn(1.3,-5.64,1.72);const FVector At=FMath::Lerp(Open,Shut,DoorK);
   const FVector A0=ToArea(Barn(0,-5.64,0)),A1=ToArea(Barn(1,-5.64,0));
   const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(A1.Z-A0.Z,A1.X-A0.X));
   L->SetWorldLocationAndRotation(S47Three::ToUE(ToArea(At)),FRotator(0,Yaw,0));L->SetWorldScale3D(FVector(2.95,.06,3.42));
  }
 }
 // The lights.
 TArray<FS47StrangeLights::FSlot> SweepSlots,BoardSlots;TArray<FVector> HumAt;TArray<double> HumShow;
 const double U=FMath::Clamp((St.ActiveAge-1.2)/4.4,0.,1.);
 {
  FS47StrangeLights::FSlot S;S.Seed=8111;S.Show=bHere?Sweep:0;S.Size=.7;S.Color=Cold;S.At=ToArea(FMath::Lerp(SweepFrom,SweepTo,FMath::SmoothStep(0.,1.,U)));SweepSlots.Add(S);
 }
 static const double Behind[2][3]={{3.2,6.3,1.4},{1.8,3.6,3.7}}; // outside the north wall's boards, and up behind the loft's
 // TOMTEST-20261125 (Tom, 0.9.208: "the lights inside the barn were impossible to see, hidden on the loft, and you cannot climb up"):
 // barn.py's hay loft floor is 2.75 m up over the back half (y .95 to 5.4, joists to 2.57), so the second light stood on it, out of
 // sight from the floor, and the first one outside solid boards. With s47.farm.BarnLightLow 1: the first low against the back wall's
 // boards on the inside (still "behind the boards at the back", seen down the aisle from the door), the second hanging under the loft
 // floor, beside the aisle. 0: where they were.
 static const double Low[2][3]={{3.2,5.1,1.1},{2.6,3.0,2.15}};
 const bool bLowLights=CvFarmBarnLightLow.GetValueOnGameThread()!=0;
 const double (&Spots)[2][3]=bLowLights?Low:Behind;
 for(int32 I=0;I<2;++I)
 {
  FS47StrangeLights::FSlot S;S.Seed=8131+I*17;S.Show=bHere?Pulse*(I==0?1.:.7):0;S.Size=.35;S.Color=Cold;S.At=ToArea(Barn(Spots[I][0],Spots[I][1],Spots[I][2]));BoardSlots.Add(S);
  if(S.Show>0){HumAt.Add(S.At);HumShow.Add(S.Show);}
 }
 const FVector EyeUE=M->Player->EyeUE(),FwdUE=M->Player->ForwardUE();const bool bLow=M->Flow&&M->Flow->Graphics.Effects==0,bCalm=M->Flow&&M->Flow->bCalmFlash;
 if(Look->bSweepRig){if(SweepSlots[0].Show>0)Look->SweepRig.Frame(SweepSlots,EyeUE,FwdUE,Look->Time,bLow,bCalm);else Look->SweepRig.Hide();}
 if(Look->bBoardsRig){if(HumAt.Num())Look->BoardsRig.Frame(BoardSlots,EyeUE,FwdUE,Look->Time,bLow,bCalm);else Look->BoardsRig.Hide();}
 const FS47StrangeLights::FSlot* All[3]={&SweepSlots[0],&BoardSlots[0],&BoardSlots[1]};
 const bool bRigs[3]={Look->bSweepRig,Look->bBoardsRig,Look->bBoardsRig};
 for(int32 I=0;I<3;++I)if(UStaticMeshComponent* C=Look->Spheres[I].Get())
 {
  const bool bShow=!bRigs[I]&&All[I]->Show>.05;C->SetVisibility(bShow);
  if(bShow){C->SetWorldLocation(S47Three::ToUE(All[I]->At));C->SetWorldScale3D(FVector(FMath::Max(.05,All[I]->Size*All[I]->Show)));}
 }
 // The hum: the low kind's drone and near crackle, growing with the light behind the boards.
 Look->Hum.Frame(M,HumAt.Num()>0,HumAt,HumShow,S47Three::ToThree(EyeUE),Dt,TOptional<FVector>(),2.);
}

FString FS47FarmScares::Status() const
{
 TArray<FString> Seen;for(const auto& P:St.Seen)Seen.Add(FString::Printf(TEXT("%s@%d"),*P.Key,P.Value));
 return FString::Printf(TEXT("farm: visit=%d active=%s(%.1f) pending=%s pales=%d fled=%d tall=%.0f m %s door=%d radio=%d steps=%d flipped=%s seen=[%s]"),Visit(),*St.Active,St.ActiveAge,*St.Pending,
  PalesShown(),bFled?1:0,TallDistance(),*TallSpot,bDoorShut?1:0,bRadio?1:0,StepsDone,*Flipped,*FString::Join(Seen,TEXT(",")));
}

bool FS47FarmScares::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool b,const FString& What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47FarmScares: %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 const FS47MissionDef& D=Def();
 bool bLinks=D.Phase(D.FirstPhase)!=nullptr;for(const FS47MissionScene& S:D.Scenes){for(const FString& P:S.Phases)bLinks&=D.Phase(P)!=nullptr;bLinks&=S.bOncePerNight&&!S.bOnce;}
 Check(bLinks,TEXT("every scene once a visit, on the mission's own phase"));
 Check(FS47GearFlicker::CoughEvery(WarnSeverity)==0&&FS47GearFlicker::LampFlicker(WarnSeverity)>0&&FS47GearFlicker::RadioBreak(WarnSeverity)>.3,TEXT("the warning: the lamp flickers and the walkie breaks up, the engine never coughs (the truck always starts)"));
 Check(TallFar<=S47EyeGlint::GoneAt&&TallNear>=S47EyeGlint::FadeFrom&&TallStep>=4&&TallStep<=6,TEXT("the tall one stands where only its eyes' glint is seen (40 to 48 m, the glint gone at 50 m) and goes at 5 m nearer"));
 Check(TallNearSeen>=20&&TallFarSeen<=35&&TallNearSeen<TallFarSeen&&TallLampHold>=1&&TallLampHold<=1.5,TEXT("PLAY-1126-07 (s47.farm.TallSeen): the tall one stands 25 to 32 m off, inside the lamp's reach, and holds 1 to 1.5 s in its light before it goes"));
 Check(ReadableLampFar>=TallFarSeen&&ReadableLampFar<S47EyeGlint::GoneAt&&ReadableEyePx>=2&&ReadableEyePx<=5&&ReadableGlint>1,TEXT("NIGHT1-VISIBLE (s47.farm.ScareReadable): in the yard lamp's pool it may stand to 42 m, inside the glint's 50 m; its glint a few pixels across, brighter than the game's own"));
 Check(TallKeptFarOn(1,28.4)&&TallKeptFarOn(1,4.2)&&TallKeptFarOn(4,23)&&TallKeptFarOn(4,28)&&TallKeptFarOn(5,21.5)&&!TallKeptFarOn(5,22)&&!TallKeptFarOn(5,28.4)&&!TallKeptFarOn(8,23)&&!TallKeptFarOn(9,3),TEXT("N-01 (s47.farm.TallKeptFar): the tall one and the second one (tall_again: no truck or fence spot while kept far) keep 40 to 48 m on nights 1 and 4 at any hour and on night 5 before 22:00; from 22:00 on night 5 it may stand at the TallSeen distances"));
 // N-40: the keep-far rule reads the night (NightOf of the clock), never the visit count: night 2 at 23:00 is kept far however many visits, night 8 is not
 {
  const double Nt2=8*3600.+1*86400.+15*3600.;const double Nt8=8*3600.+7*86400.+15*3600.;
  Check(FS47FreeformSession::NightOf(Nt2)==2&&FS47FreeformSession::NightOf(Nt8)==8&&TallKeptFarOn(FS47FreeformSession::NightOf(Nt2),23.)&&!TallKeptFarOn(FS47FreeformSession::NightOf(Nt8),23.),TEXT("N-40: the tall one is kept far by the night (night 2 at 23:00 kept far, night 8 not), not by the farm visit count"));
 }
 // A visit on the data: each scene once a visit, waiting for another dramatic event, again on the next visit.
 {
  FS47MissionState S;FS47MissionFacts F;F.bOpen=F.bNight=true;F.Night=1;FString Want=TEXT("barn_door");
  F.Near=[](const FString&,double){return true;};F.Gate=[&Want](const FS47MissionScene& Sc){return Sc.Id==Want;};
  FString Sc;S47Mission::Step(D,S,F,.1,Sc);bool b=S.Active==TEXT("barn_door");
  S47Mission::Step(D,S,F,31,Sc);b&=S.Active.IsEmpty()&&S.Seen.FindRef(TEXT("barn_door"))==1;
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty();
  Want=TEXT("tall_again");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty(); // not before the first
  Want=TEXT("tall");F.bBusy=true;b&=S47Mission::Step(D,S,F,.1,Sc)==ES47MissionStep::Waiting&&S.Active.IsEmpty();
  F.bBusy=false;S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("tall");S47Mission::Step(D,S,F,91,Sc);
  Want=TEXT("tall_again");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("tall_again");S47Mission::Step(D,S,F,91,Sc);
  Want=TEXT("barn_in");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("barn_in");F.bDriving=true;S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty()&&S.Has(TEXT("barn_in"));F.bDriving=false;
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty();
  F.Night=2;Want=TEXT("barn_door");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("barn_door");
  FS47MissionState Back;Back.Load(S47J::Read(S47J::Write(S.Save())),D);b&=Back.Active.IsEmpty()&&Back.Seen.FindRef(TEXT("tall_again"))==1;
  Check(b,TEXT("a visit on the data: once each, the second tall one after the first, waiting while another event has the place, driving off ends it, the next visit again, the save"));
 }
 {
  bool b=true;for(const FString& N:S47FarmWindows::Names()){S47FarmWindows::FWindow W;b&=S47FarmWindows::Reserve(N,W)&&W.Out.Size()>.99;}
  Check(b,TEXT("every window name the V2 branch uses has a reserve point from the build plan"));
 }
 const TArray<FString> Words={Say::Sweep,Say::Pale,Say::Animals,Say::Boards,Say::Slam,Say::Push,Say::DoorLabel,Say::StepsUp,Say::StepsDown,Say::StepsFar,Say::RadioOn,Say::RadioOff,Say::Door,Say::RadioLine,D.Title};
 const FString Bad=S47Dossier::LintWords(Words);
 Check(Bad.IsEmpty(),Bad.IsEmpty()?FString(TEXT("every line passes S47Dossier::LintWords")):TEXT("words: ")+Bad);
 return bAll;
}
