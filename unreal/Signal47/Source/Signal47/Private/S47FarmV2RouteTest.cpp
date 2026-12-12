// ALDERETE-V2-20261115, byggeplanens trinn 3: Alderete Farm V2's routes walked by the walker itself (S47FarmV2RouteTest.h).
#include "S47FarmV2RouteTest.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47FarmWorld.h"
#include "S47Places.h"
#include "S47RoadTerrain.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47Inter.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Json.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include <limits>

namespace
{
 const double NoH=std::numeric_limits<double>::quiet_NaN();
 // The plan's own numbers (UNREAL_BYGGEPLAN.md), not S47FarmHouseV2's: Road = (104 - x, PadY() + h, 216 + y), plan 02 at 2.80,
 // T1's run y 2.70 to 6.90 and T2's 2.10 to 6.30, both 16 x 175 mm.
 constexpr double Floor2=2.80,T1Y0=2.70,T1Y1=6.90,T2Y0=2.10,T2Y1=6.30,Risers=16,Riser=.175,FreeHead=2.10;
 constexpr double OnT1=-101,OnT2=-102; // a stop's height read off the stair's slope at the stop
 enum class EKind : uint8 { Walk, Stop, Door, Probe, Doorway, Headroom };
 struct FWp
 {
  EKind Kind=EKind::Walk;double X=0,Y=0,H=NoH;const TCHAR* Label=nullptr;const TCHAR* Door=nullptr;
  double ToX=0,ToY=0,Limit=0;bool bAlongX=false,bAbove=false;double AimX=NoH,AimY=NoH,AimH=NoH;
 };
 FWp W(double X,double Y){FWp P;P.X=X;P.Y=Y;return P;}
 FWp Stop(double X,double Y,double H,const TCHAR* Label){FWp P=W(X,Y);P.Kind=EKind::Stop;P.H=H;P.Label=Label;return P;}
 FWp Look(double X,double Y,double H,const TCHAR* Label,double Ax,double Ay,double Ah){FWp P=Stop(X,Y,H,Label);P.AimX=Ax;P.AimY=Ay;P.AimH=Ah;return P;}
 FWp Door(double X,double Y,const TCHAR* Id){FWp P=W(X,Y);P.Kind=EKind::Door;P.Door=Id;return P;}
 // From (X, Y) on towards (ToX, ToY) for a while: held if the walker's middle stays on its side of Limit (x or y, above or below).
 FWp Probe(double X,double Y,double ToX,double ToY,bool bAlongX,double Limit,bool bAbove,const TCHAR* Label)
 {FWp P=W(X,Y);P.Kind=EKind::Probe;P.ToX=ToX;P.ToY=ToY;P.bAlongX=bAlongX;P.Limit=Limit;P.bAbove=bAbove;P.Label=Label;return P;}
 FWp Doorway(double X,double Y,const TCHAR* Id){FWp P=W(X,Y);P.Kind=EKind::Doorway;P.Door=Id;P.Label=TEXT("lukk mens spilleren står i åpningen");return P;}
 FWp Headroom(double X,double Y,const TCHAR* Label){FWp P=W(X,Y);P.Kind=EKind::Headroom;P.Label=Label;return P;}

 enum class ESpecial : uint8 { None, Save, Car };
 struct FRoute { FString Name;bool bD01Shut=false,bT1Block=false,bCrouch=false;TArray<const TCHAR*> Shut;TArray<FWp> Wps;double EndH=NoH;ESpecial Special=ESpecial::None; };

 const TArray<FRoute>& Routes()
 {
  static const TArray<FRoute> Data=[]
  {
   TArray<FRoute> Out;
   const auto Add=[&Out](const TCHAR* Name,TArray<FWp> Wps,double EndH)->FRoute&{FRoute R;R.Name=Name;R.Wps=MoveTemp(Wps);R.EndH=EndH;return Out.Add_GetRef(MoveTemp(R));};
   // (1) and back
   Add(TEXT("1 tun-veranda-D01-gang-stue-bryggers-gang-D02-bakgard"),{W(6,-3),Door(6,-.9,TEXT("D01")),W(6,.9),W(6,2.4),Stop(4.2,2.4,0,TEXT("stue")),W(3.8,2.4),
    Stop(3.8,5.6,0,TEXT("bryggers")),W(3.8,6.35),W(6,6.35),Door(6,8.1,TEXT("D02")),W(6,9.6),Stop(6,10.8,NoH,TEXT("bakgard"))},NoH);
   Add(TEXT("1b bakgard-D02-gang-bryggers-stue-gang-D01-tun"),{W(6,9.6),Door(6,9.6,TEXT("D02")),W(6,8.1),W(6,6.35),W(3.8,6.35),Stop(3.8,5.6,0,TEXT("bryggers")),W(3.8,2.4),
    Stop(4.2,2.4,0,TEXT("stue")),W(6,2.4),W(6,.9),Door(6,.9,TEXT("D01")),W(6,-.9),W(6,-3),Stop(6,-5,NoH,TEXT("tun"))},NoH);
   // (2) and back
   Add(TEXT("2 gang-spise-kjokken-D03-ostgang-tun"),{W(6,-.9),W(6,.9),Stop(6,2.4,0,TEXT("gang")),Stop(8,2.4,0,TEXT("spise")),W(8.97,2.4),Stop(8.97,5.6,0,TEXT("kjokken")),
    W(10.8,7.6),Door(11.1,7.6,TEXT("D03")),W(12.6,7.6),Stop(14.3,7.6,NoH,TEXT("ostgang")),W(14.3,-3),Stop(6,-5,NoH,TEXT("tun"))},NoH);
   Add(TEXT("2b tun-ostgang-D03-kjokken-spise-gang"),{W(14.3,-3),Stop(14.3,7.6,NoH,TEXT("ostgang")),Door(12.6,7.6,TEXT("D03")),W(11.1,7.6),W(10.8,7.6),
    Stop(8.97,5.6,0,TEXT("kjokken")),W(8.97,2.4),Stop(8,2.4,0,TEXT("spise")),Stop(6,2.4,0,TEXT("gang"))},0);
   // (3) and back
   Add(TEXT("3 stue-T1-repos-soverom-D08-D09-ovre gang-D07-T2-tun"),{Stop(4.2,2.4,0,TEXT("stue")),W(3,2),W(1.06,2),W(1.06,2.75),W(1.06,6.9),Stop(1.06,7.6,Floor2,TEXT("T1 ovre repos")),
    W(3.3,7.6),W(3.3,6.6),Stop(3.3,3.2,Floor2,TEXT("soverom D08")),W(3.3,6.6),W(3.3,7.2),W(8.8,7.2),W(8.8,6.6),Stop(8.8,3.2,Floor2,TEXT("soverom D09")),W(8.8,6.6),W(8.8,7.2),
    Look(11.1,7.2,Floor2,TEXT("D07"),11.85,7.2,Floor2+1.2),Door(11.1,7.2,TEXT("D07")),W(12.84,7.2),Look(12.84,6.9,Floor2,TEXT("T2 topp"),12.84,2.5,1.2),W(12.84,6.3),W(12.84,2.1),
    W(12.84,1.4),W(14.3,1.4),W(14.3,-3),Stop(6,-5,NoH,TEXT("tun"))},NoH);
   Add(TEXT("3b tun-T2-D07-ovre gang-soverom-repos-T1-stue"),{W(14.3,-3),W(14.3,1.4),W(12.84,1.4),Look(12.84,1.6,0,TEXT("T2 fot"),12.84,6.3,Floor2+1.2),W(12.84,2.1),W(12.84,6.3),
    W(12.84,7.2),Door(12.84,7.2,TEXT("D07")),W(11.1,7.2),W(8.8,7.2),W(8.8,6.6),Stop(8.8,3.2,Floor2,TEXT("soverom D09")),W(8.8,6.6),W(8.8,7.2),W(3.3,7.2),W(3.3,6.6),
    Stop(3.3,3.2,Floor2,TEXT("soverom D08")),W(3.3,6.6),W(3.3,7.6),Stop(1.06,7.6,Floor2,TEXT("T1 ovre repos")),W(1.06,6.9),W(1.06,2.75),W(1.06,2),W(3,2),Stop(4.2,2.4,0,TEXT("stue"))},0);
   // (4) D01 shut
   {FRoute& R=Add(TEXT("4a D01 sperret: stue-gang-kjokken-D03-tun"),{W(6,2.4),W(6,1),Probe(6,1,6,-1.5,false,.24,true,TEXT("D01 innenfra")),W(6,2.4),W(6,6.35),W(8,6.35),
    Stop(8.97,6.35,0,TEXT("kjokken")),W(10.8,7.6),Door(11.1,7.6,TEXT("D03")),W(12.6,7.6),W(14.3,7.6),W(14.3,-3),W(6,-3),Probe(6,-.9,6,1.5,false,.06,false,TEXT("D01 utenfra")),
    W(6,-3),Stop(6,-5,NoH,TEXT("tun"))},NoH);R.bD01Shut=true;R.Shut={TEXT("D01"),TEXT("D03")};}
   {FRoute& R=Add(TEXT("4a-b D01 sperret: tun-ostgang-D03-kjokken-gang-D02-bakgard"),{W(14.3,-3),W(14.3,7.6),Door(12.6,7.6,TEXT("D03")),W(11.1,7.6),Stop(8.97,6.35,0,TEXT("kjokken")),
    W(8,6.35),W(6,6.35),Door(6,8.1,TEXT("D02")),W(6,9.6),Stop(6,10.8,NoH,TEXT("bakgard"))},NoH);R.bD01Shut=true;R.Shut={TEXT("D02")};}
   {FRoute& R=Add(TEXT("4a-c D01 sperret: bakgard-D02-gang-stue"),{W(6,9.6),W(6,8.1),W(6,6.35),W(6,2.4),Stop(4.2,2.4,0,TEXT("stue"))},0);R.bD01Shut=true;}
   // T1 blocked
   {FRoute& R=Add(TEXT("4b T1 sperret: stue-D01-tun-T2-D07-ovre gang-soverom"),{W(3,1.9),W(1.06,1.9),Probe(1.06,1.9,1.06,3.6,false,2.45,false,TEXT("T1 nede")),W(3,2),W(6,2.4),
    W(6,.9),Door(6,.9,TEXT("D01")),W(6,-.9),W(6,-3),W(14.3,-3),W(14.3,1.4),W(12.84,1.4),W(12.84,6.3),W(12.84,7.2),Door(12.84,7.2,TEXT("D07")),W(11.1,7.2),W(8.8,7.2),W(8.8,6.6),
    Stop(8.8,3.2,Floor2,TEXT("soverom D09")),W(8.8,6.6),W(8.8,7.2),W(3.3,7.2),W(3,7.6),Probe(3,7.6,1,7.6,true,2.05,true,TEXT("T1 oppe")),W(3.3,7.2),W(3.3,6.6),
    Stop(3.3,3.2,Floor2,TEXT("soverom D08"))},Floor2);R.bT1Block=true;R.Shut={TEXT("D07")};}
   {FRoute& R=Add(TEXT("4b-b T1 sperret: soverom-ovre gang-D07-T2-tun"),{W(3.3,6.6),W(3.3,7.2),W(11.1,7.2),W(12.84,7.2),W(12.84,6.3),W(12.84,1.4),W(14.3,1.4),W(14.3,-3),
    Stop(6,-5,NoH,TEXT("tun"))},NoH);R.bT1Block=true;}
   // both at once
   {FRoute& R=Add(TEXT("4c D01+T1 sperret: tun-T2-D07-ovre gang-soverom"),{W(6,-3),Probe(6,-.9,6,1.5,false,.06,false,TEXT("D01 utenfra")),W(6,-3),W(14.3,-3),W(14.3,1.4),
    W(12.84,1.4),W(12.84,7.2),Door(12.84,7.2,TEXT("D07")),W(11.1,7.2),W(3.3,7.2),W(3,7.6),Probe(3,7.6,1,7.6,true,2.05,true,TEXT("T1 oppe")),W(3.3,7.2),W(3.3,6.6),
    Stop(3.3,3.2,Floor2,TEXT("soverom D08"))},Floor2);R.bD01Shut=R.bT1Block=true;R.Shut={TEXT("D01"),TEXT("D07")};}
   {FRoute& R=Add(TEXT("4c-b D01+T1 sperret: soverom-D07-T2-ostgang-D03-kjokken-gang-D02-bakgard"),{W(3.3,6.6),W(3.3,7.2),W(11.1,7.2),W(12.84,7.2),W(12.84,1.4),W(14.3,1.4),
    W(14.3,7.6),Door(12.6,7.6,TEXT("D03")),W(11.1,7.6),W(10.8,7.6),W(8.97,6.35),W(8,6.35),W(6,6.35),W(6,2.4),W(4.2,2.4),W(1.06,1.9),
    Probe(1.06,1.9,1.06,3.6,false,2.45,false,TEXT("T1 nede")),W(3,2),W(6,2.4),W(6,1),Probe(6,1,6,-1.5,false,.24,true,TEXT("D01 innenfra")),W(6,2.4),W(6,6.35),
    Door(6,8.1,TEXT("D02")),W(6,9.6),Stop(6,10.8,NoH,TEXT("bakgard"))},NoH);R.bD01Shut=R.bT1Block=true;R.Shut={TEXT("D02"),TEXT("D03")};}
   {FRoute& R=Add(TEXT("4c-c D01+T1 sperret: bakgard-D02-gang-kjokken-D03-ostgang-tun"),{W(6,9.6),W(6,8.1),W(6,6.35),W(8,6.35),W(10.8,7.6),W(11.1,7.6),W(12.6,7.6),
    W(14.3,7.6),W(14.3,-3),Stop(6,-5,NoH,TEXT("tun"))},NoH);R.bD01Shut=R.bT1Block=true;}
   // (5) crouched
   {FRoute& R=Add(TEXT("5 huket: ostgang-under T2-repos-D03-kjokken og tilbake"),{W(14.3,-3),W(14.3,7.6),Headroom(12.8,7.6,TEXT("under T2-repos")),W(12.4,7.6),
    Doorway(11.85,7.6,TEXT("D03")),Stop(10.8,7.6,0,TEXT("kjokken huket")),W(11.85,7.6),Headroom(12.8,7.6,TEXT("under T2-repos tilbake")),W(14.3,7.6),W(14.3,-3),
    Stop(6,-5,NoH,TEXT("tun huket"))},NoH);R.bCrouch=true;}
   // (6) halfway up T1 and T2, both ways: tread 8's top (8 x 175 mm = 1.40) at y 4.80 on T1 and 4.20 on T2
   Add(TEXT("6 stopp midt i T1 og T2"),{W(6,-3),Door(6,-.9,TEXT("D01")),W(6,.9),W(6,2.4),W(3,2),W(1.06,2),W(1.06,2.75),Stop(1.06,4.8,OnT1,TEXT("midt i T1 opp")),W(1.06,7.6),
    Stop(1.06,4.8,OnT1,TEXT("midt i T1 ned")),W(1.06,2),W(3,2),W(6,2.4),W(6,.9),W(6,-.9),W(6,-3),W(14.3,-3),W(14.3,1.4),W(12.84,1.4),Stop(12.84,4.2,OnT2,TEXT("midt i T2 opp")),
    W(12.84,7),Stop(12.84,4.2,OnT2,TEXT("midt i T2 ned")),W(12.84,1.4),W(14.3,1.4),W(14.3,-3),Stop(6,-5,NoH,TEXT("tun"))},NoH);
   // (7) up to plan 02 and saved there; (8) back to the car from it, east of the dog house (S47FarmDressing, plan 13, -6.2, d124)
   Add(TEXT("7 tun-T2-D07-plan 02, lagre og last"),{W(14.3,-3),W(14.3,1.4),W(12.84,1.4),W(12.84,7.2),W(11.1,7.2),Stop(8.8,7.2,Floor2,TEXT("plan 02 lagres"))},Floor2).Special=ESpecial::Save;
   Add(TEXT("8 plan 02-D07-T2-tun-retur til bilen"),{W(11.1,7.2),W(12.84,7.2),W(12.84,1.4),W(14.3,1.4),W(14.3,-3),W(14.3,-7.5),W(10.4,-12),Stop(10.4,-17.5,NoH,TEXT("ved bilen"))},NoH).Special=ESpecial::Car;
   return Out;
  }();
  return Data;
 }

 // The car the route returns to: parked in the yard (road 96, 196.8, plan x 8, y -19.2), heading 0, as S47FarmWorldTest parks it.
 const FVector2D CarRoad(96,196.8);

 struct FRun
 {
  bool Started=false,Done=false,RouteBad=false,HaveLast=false,bCrossed=false,bAdvance=false,bReset=false;
  int32 Stage=0,Route=0,Wp=0,Phase=0,Passed=0,Ran=0,Total=0,Shots=0;
  double Began=0,At=0,PhaseAt=0,Best=1e9,BestAt=0,Hold=0,LastFloor=0,LastRaw=0,Walked=0;
  FVector Last=FVector::ZeroVector,ProbeFrom=FVector::ZeroVector,SavedAt=FVector::ZeroVector,ResetTo=FVector::ZeroVector;
  bool bQuick=false;
  FString Root;double ShotAt=0,ResetH=0;TArray<FString> Pending;
  TArray<FString> Shot,Results;
  TArray<TSharedPtr<FJsonValue>> Evidence;
 } S;

 double Pad(){return S47FarmHouse::PadY();}
 const FString Saro(TEXT("saro"));
 // The plan's point in the SARO area (three-space), by the plan's formula.
 FVector At(double X,double Y,double H=0){return S47FarmWorld::RoadToArea(Saro,FVector(104-X,Pad()+H,216+Y));}
 // And back: plan x, y and h of the walker's feet.
 FVector Plan(const AS47Walker* P)
 {
  const FVector O=S47FarmWorld::RoadToArea(Saro,FVector::ZeroVector);
  return FVector(104-(P->Pos.X-O.X),P->Pos.Z-O.Z-216,P->FloorY-Pad());
 }
 FString Where(const AS47Walker* P){const FVector Q=Plan(P);return FString::Printf(TEXT("(%.2f, %.2f, %.2f)"),Q.X,Q.Y,Q.Z);}
 FString DoorName(const TCHAR* Id)
 {
  if(FCString::Strcmp(Id,TEXT("D01"))==0)return TEXT("south0");
  if(FCString::Strcmp(Id,TEXT("D02"))==0)return TEXT("north0");
  return FString(Id).ToLower();
 }
 FS47FarmHouseDoors* Doors(US47Main* M){return M&&M->Freeform?M->Freeform->HouseDoors.Get():nullptr;}

 // What holds the walker now: the colliders its width (and a little) touches at the height of its feet, or the walk's own edge.
 FString HitWhat(US47Main* M)
 {
  const AS47Walker* P=M->Player.Get();const double R=P->Radius+.08;TArray<FString> Ids;
  for(const FS47Rect& C:M->Web->Colliders())
  {
   if(!C.bEnabled||P->FloorY<C.MinY||P->FloorY>C.MaxY)continue;
   if(P->Pos.X+R>C.MinX&&P->Pos.X-R<C.MaxX&&P->Pos.Z+R>C.MinZ&&P->Pos.Z-R<C.MaxZ)Ids.AddUnique(C.Id.IsEmpty()?FString(TEXT("(collider uten id)")):C.Id);
  }
  if(Ids.Num())return FString::Join(Ids,TEXT(", "));
  const double Fx=P->Pos.X-FMath::Sin(P->Yaw)*.12,Fz=P->Pos.Z-FMath::Cos(P->Yaw)*.12;
  if(!P->Walkable(Fx,Fz))return TEXT("kanten av gangbart område (sone, land eller hindring i US47World)");
  return TEXT("ingen collider");
 }

 // The test's own T1 blockers: across the foot (plan 01) and across the way from the upper hall onto the landing (plan 02).
 const TCHAR* const BlockHead=TEXT("test:farmv2:T1:");
 void PutBlocks(US47Main* M)
 {
  TArray<FS47Rect>& List=M->Web->CollidersMutable(Saro);
  for(const FS47Rect& C:List)if(C.Id.StartsWith(BlockHead))return;
  const auto Box=[&](const TCHAR* Name,double X0,double X1,double Y0,double Y1,double H0,double H1)
  {
   const FVector A=At(X0,Y0),B=At(X1,Y1);FS47Rect R;R.MinX=FMath::Min(A.X,B.X);R.MaxX=FMath::Max(A.X,B.X);R.MinZ=FMath::Min(A.Z,B.Z);R.MaxZ=FMath::Max(A.Z,B.Z);
   R.MinY=Pad()+H0;R.MaxY=Pad()+H1;R.Id=FString(BlockHead)+Name;R.bEnabled=false;List.Add(R);
  };
  Box(TEXT("foot"),.30,2.00,2.45,2.65,-1,1.4);
  Box(TEXT("top"),1.95,2.05,5.80,8.70,1.4,9);
 }
 void Blocks(US47Main* M,bool bOn){for(FS47Rect& C:M->Web->CollidersMutable(Saro))if(C.Id.StartsWith(BlockHead))C.bEnabled=bOn;}

 void Photo(const FString& Name)
 {
  FString Clean;for(const TCHAR C:Name)Clean.AppendChar(FChar::IsAlnum(C)?C:TEXT('-'));
  if(S.Pending.IsEmpty())S.ShotAt=FPlatformTime::Seconds();
  S.Pending.Add(FString::Printf(TEXT("%02d-%s"),++S.Shots,*Clean));
 }
 void Aim(US47Main* M,const FVector& Target)
 {
  const FVector D=Target-S47Three::ToThree(M->Player->EyeUE());M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 }
 void Note(const FString& Route,const FString& What,bool bGood,const FString& Line)
 {
  auto O=S47J::New();S47J::Set(O,TEXT("route"),Route);S47J::Set(O,TEXT("what"),What);S47J::Set(O,TEXT("pass"),bGood);S47J::Set(O,TEXT("line"),Line);
  S.Evidence.Add(MakeShared<FJsonValueObject>(O));
 }

 // ALDERETE-V2-20261119 (the walk audit's data part, as Mesa Diner V2's AuditData): the step between the walked floor and the land
 // round the house, by the game's own lookup (S47FarmWorld::FloorRoad with the feet on the pad) on each edge one walks over: the
 // veranda's front and west side, the walk strip's outer side and both ends, the back door D02 and the foot of T2. Each edge's largest
 // step down (+) or up (-) and where; FAIL over 0.30 m (the walker's own floor-jump guard in Watch). Thresholds over 35 mm are named.
 void GroundAudit()
 {
  struct FEdge { const TCHAR* Name; double X0,Y0,X1,Y1,Dx,Dy; };
  const FEdge Edges[]={{TEXT("verandaens front"),.1,-1.95,11.9,-1.95,0,-.3},{TEXT("verandaens vestside"),.05,-1.9,.05,-.1,-.3,0},
   {TEXT("gangstripas ytterside"),14.95,-1.9,14.95,9.5,.3,0},{TEXT("gangstripas sørende"),12.1,-1.95,14.9,-1.95,0,-.3},
   {TEXT("gangstripas nordende"),12.1,9.55,14.9,9.55,0,.3},{TEXT("D02 bakdør"),5.55,8.95,6.45,8.95,0,.3},{TEXT("T2-foten (nedre repos)"),12.1,.75,13.6,.75,0,-.3}};
  const double P=Pad();
  for(const FEdge& E:Edges)
  {
   double Worst=0,WX=E.X0,WY=E.Y0;int32 N=0;
   for(int32 I=0;I<=20;++I)
   {
    const double X=FMath::Lerp(E.X0,E.X1,I/20.),Y=FMath::Lerp(E.Y0,E.Y1,I/20.);
    const double In=S47FarmWorld::FloorRoad(104-X,216+Y,P),Out=S47FarmWorld::FloorRoad(104-X-E.Dx,216+Y+E.Dy,P);
    if(!FMath::IsFinite(In)||!FMath::IsFinite(Out))continue;
    ++N;const double Step=In-Out;if(FMath::Abs(Step)>FMath::Abs(Worst)){Worst=Step;WX=X;WY=Y;}
   }
   const bool bGood=N>0&&FMath::Abs(Worst)<=.30;
   const FString Line=FString::Printf(TEXT("S47 FarmV2 ground %s: %s, største trinn %+.3f m ved plan (%.2f, %.2f)%s"),bGood?TEXT("PASS"):TEXT("FAIL"),E.Name,Worst,WX,WY,
    FMath::Abs(Worst)>.035?TEXT(" (over 35 mm: terskel/trinn trengs)"):TEXT(""));
   UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);Note(TEXT("ground"),E.Name,bGood,Line);++S.Total;if(bGood)++S.Passed;
  }
  // The game's anchors in the house (S47Places, the land's own X and Z, unchanged from v1): the tally book and the back room's chair
  // stand on plan 01's floor, inside a room, and a walker can stand within the use ray's 2.6 m of each, clear of V2's walls.
  for(const TCHAR* Id:{TEXT("kitchen"),TEXT("backroom")})
  {
   const FS47Places::FDef* D=FS47Places::Def(Id);if(!D)continue;
   // (in V2 the tally book lies on the kitchen table, S47Places)
   const FVector At=FString(Id)==TEXT("kitchen")&&S47FarmHouseV2::FurnitureHere()?S47FarmHouseV2::KitchenTable():FVector(D->X,0,D->Z);
   const double X=104-At.X,Y=At.Z-216;double Floor=0;
   const bool bFloor=S47FarmHouseV2::FloorAt(At.X,At.Z,P,Floor)&&FMath::Abs(Floor-P)<.01&&X>.3&&X<11.7&&Y>.3&&Y<8.7;
   double Best=1e9;FVector2D BestAt(0,0);
   for(double A=0;A<UE_TWO_PI;A+=UE_TWO_PI/24)for(const double R:{.8,1.2,1.6,2.0})
   {
    const FVector2D Q(X+R*FMath::Cos(A),Y+R*FMath::Sin(A));bool bFree=Q.X>.6&&Q.X<11.4&&Q.Y>.6&&Q.Y<8.4;
    for(const S47FarmHouseV2::FWalk& B:S47FarmHouseV2::WalkBoxes())if(B.MinH<.1&&B.MaxH>.1)
    {const double Rx=104-Q.X,Rz=216+Q.Y;if(Rx>B.Road.Min.X-.27&&Rx<B.Road.Max.X+.27&&Rz>B.Road.Min.Y-.27&&Rz<B.Road.Max.Y+.27)bFree=false;}
    if(bFree&&R<Best){Best=R;BestAt=Q;}
   }
   const bool bGood=bFloor&&Best<2.0;
   const FString Line=FString::Printf(TEXT("S47 FarmV2 anchor %s: %s (%s) ved plan (%.2f, %.2f) på plan 01 %s, nærmeste frie ståsted %.1f m unna ved (%.2f, %.2f)"),bGood?TEXT("PASS"):TEXT("FAIL"),Id,D->Kind,X,Y,
    bFloor?TEXT("ja"):TEXT("nei"),Best,BestAt.X,BestAt.Y);
   UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);Note(TEXT("anchor"),Id,bGood,Line);++S.Total;if(bGood)++S.Passed;
  }
 }

 void Finish(US47Main* M,const FString& Why)
 {
  if(S.Done)return;S.Done=true;
  if(M&&M->Player){M->Player->TestMove.Reset();M->Player->SetCrouch(false);}
  if(M&&M->Web)Blocks(M,false);
  const bool bAll=S.Total>0&&S.Passed==S.Total&&Why.IsEmpty();
  auto O=S47J::New();S47J::Set(O,TEXT("status"),bAll?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("passed"),S.Passed);S47J::Set(O,TEXT("total"),S.Total);
  S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("seconds"),FPlatformTime::Seconds()-S.Began);S47J::Set(O,TEXT("walkedMetres"),S.Walked);
  S47J::Set(O,TEXT("results"),S.Results);S47J::Set(O,TEXT("shots"),S.Shot);O->SetArrayField(TEXT("evidence"),S.Evidence);
  if(S.bQuick)
  {
   S47J::Set(O,TEXT("quickOnly"),TEXT("blocked"));
   S47J::Set(O,TEXT("method"),TEXT("Walker TestMove from the yard through 4c, 4c-b and 4c-c with D01 and T1 blocked. Ground and anchor checks included."));
   S47J::Set(O,TEXT("limits"),TEXT("API-driven partial route. No save/load, vehicle or AI test. Screenshots require visual review."));
  }
  else
  {
   S47J::Set(O,TEXT("method"),TEXT("Walker TestMove through AS47Walker::MoveBy/Resolve and its own floor lookup (US47World::LandY, S47FarmHouseV2::FloorAt); doors by the eye ray (US47Inter::Pick) and UseId; T1 blocked by two test colliders; save by US47Flow::GameState to disk and StartGame from it. Place only at the start, after a failed route and for the load."));
   S47J::Set(O,TEXT("limits"),TEXT("API-driven input, not a human playtest; no AI in the house; screenshots need a look."));
  }
  if(!S.Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(S.Root/TEXT("result.json")));
  if(!Why.IsEmpty())UE_LOG(LogTemp,Display,TEXT("S47 FarmV2 routes: %s"),*Why);
  if(S.bQuick){UE_LOG(LogTemp,Display,TEXT("S47 FarmV2 quick blocked %s %d/%d (bevis %s)"),bAll?TEXT("PASS"):TEXT("FAIL"),S.Passed,S.Total,*S.Root);}
  else UE_LOG(LogTemp,Display,TEXT("S47 FarmV2 routes %s %d/%d (bevis %s)"),bAll?TEXT("PASS"):TEXT("FAIL"),S.Passed,S.Total,*S.Root);
  FPlatformMisc::RequestExitWithStatus(false,bAll?0:1);
 }

 void BeginRoute(US47Main* M)
 {
  const FRoute& R=Routes()[S.Route];
  if(FS47FarmHouseDoors* D=Doors(M))for(const TCHAR* Id:R.Shut){const int32 I=D->IndexOf(DoorName(Id));if(I>=0)D->SetOpenQuietly(I,false);}
  if(R.bD01Shut)if(FS47FarmHouseDoors* D=Doors(M)){const int32 I=D->IndexOf(DoorName(TEXT("D01")));if(I>=0&&D->IsOpen(I))D->SetOpenQuietly(I,false);}
  Blocks(M,R.bT1Block);M->Player->SetCrouch(R.bCrouch);
  if(S.bQuick)
  {
   bool Foot=false,Top=false;
   for(const FS47Rect& C:M->Web->CollidersMutable(Saro))if(C.bEnabled)
   {
    Foot|=C.Id==TEXT("test:farmv2:T1:foot");
    Top|=C.Id==TEXT("test:farmv2:T1:top");
   }
   const FS47FarmHouseDoors* D=Doors(M);
   const int32 I=D?D->IndexOf(DoorName(TEXT("D01"))):INDEX_NONE;
   if(!R.bD01Shut||!R.bT1Block||!Foot||!Top||I==INDEX_NONE||D->IsOpen(I)){Finish(M,TEXT("D01 eller T1 er ikke sperret"));return;}
  }
  S.Wp=0;S.Phase=0;S.RouteBad=false;S.HaveLast=false;S.Best=1e9;S.BestAt=FPlatformTime::Seconds();
  UE_LOG(LogTemp,Display,TEXT("S47 FarmV2 route %s START at %s (D01 %s, T1 %s%s)"),*R.Name,*Where(M->Player.Get()),R.bD01Shut?TEXT("sperret"):TEXT("fri"),R.bT1Block?TEXT("sperret"):TEXT("fri"),R.bCrouch?TEXT(", huket"):TEXT(""));
 }
 void NextRoute(US47Main* M)
 {
  if(S.bQuick&&S.Ran==3){Finish(M,FString());return;}
  ++S.Route;
  if(S.Route>=Routes().Num()){Finish(M,FString());return;}
  BeginRoute(M);
 }
 // The route is over: counted, and on to the next one (or the save, or the car).
 void EndRoute(US47Main* M,bool bGood,const FString& Why)
 {
  const FRoute& R=Routes()[S.Route];AS47Walker* P=M->Player.Get();P->TestMove.Reset();
  const FString Line=bGood?FString::Printf(TEXT("S47 FarmV2 route %s PASS stopp %s, gikk %.1f m"),*R.Name,*Where(P),S.Walked)
   :FString::Printf(TEXT("S47 FarmV2 route %s FAIL stoppet ved %s, traff %s: %s"),*R.Name,*Where(P),*HitWhat(M),*Why);
  UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);Note(R.Name,TEXT("route"),bGood,Line);
  ++S.Ran;if(bGood)++S.Passed;
  if(!bGood)
  {
   Photo(FString::Printf(TEXT("FAIL-%s"),*R.Name));
   // After a failure (only then, once its picture is taken) the walker is put at the route's planned end, the feet on the planned
   // storey, so the next route starts where it should.
   const FWp& End=R.Wps.Last();S.ResetH=FMath::IsNaN(R.EndH)?0:R.EndH;S.ResetTo=At(End.X,End.Y,S.ResetH);S.bReset=true;
  }
  S.bAdvance=true;
 }
 void Advance(US47Main* M)
 {
  S.bAdvance=false;const FRoute& R=Routes()[S.Route];
  if(S.bReset)
  {
   AS47Walker* P=M->Player.Get();S.bReset=false;P->FloorY=Pad()+S.ResetH;P->Place(S.ResetTo.X,S.ResetTo.Z,P->Yaw);S.HaveLast=false;
   UE_LOG(LogTemp,Display,TEXT("S47 FarmV2 route %s: satt ved planlagt slutt %s for neste rute"),*R.Name,*Where(P));
  }
  if(R.Special==ESpecial::Save){S.Stage=3;S.At=FPlatformTime::Seconds();return;}
  if(R.Special==ESpecial::Car){S.Stage=5;S.At=FPlatformTime::Seconds();return;}
  NextRoute(M);
 }
 void Fail(US47Main* M,const FString& Why){S.RouteBad=true;EndRoute(M,false,Why);}

 // Every frame while the walker walks: no jump in position, none in the floor it stands on or in the floor lookup under it.
 bool Watch(US47Main* M)
 {
  AS47Walker* P=M->Player.Get();const FVector O=S47FarmWorld::RoadToArea(Saro,FVector::ZeroVector);
  const double Raw=S47FarmWorld::FloorRoad(P->Pos.X-O.X,P->Pos.Z-O.Z,P->FloorY-O.Y);
  if(S.HaveLast)
  {
   const double Step=FVector2D(P->Pos.X-S.Last.X,P->Pos.Z-S.Last.Z).Size();
   if(Step>.65){Fail(M,FString::Printf(TEXT("posisjonen hoppet %.2f m på ett bilde"),Step));return false;}
   S.Walked+=Step;
   if(FMath::Abs(P->FloorY-S.LastFloor)>.30){Fail(M,FString::Printf(TEXT("gulvet under walkeren hoppet %.2f m (FloorY)"),P->FloorY-S.LastFloor));return false;}
   if(FMath::IsFinite(Raw)&&FMath::IsFinite(S.LastRaw)&&FMath::Abs(Raw-S.LastRaw)>.36){Fail(M,FString::Printf(TEXT("gulvoppslaget hoppet %.2f m (FloorRoad %.2f til %.2f)"),Raw-S.LastRaw,S.LastRaw-Pad(),Raw-Pad()));return false;}
  }
  S.Last=P->Pos;S.LastFloor=P->FloorY;S.LastRaw=Raw;S.HaveLast=true;
  return true;
 }
 // Towards a plan point at the walker's own pace; true when there.
 bool WalkTo(US47Main* M,double X,double Y,double Now)
 {
  AS47Walker* P=M->Player.Get();const FVector T=At(X,Y);const FVector V=T-P->Pos;const double D=FVector2D(V.X,V.Z).Size();
  if(D<.05){P->TestMove.Reset();return true;}
  if(D<S.Best-.05){S.Best=D;S.BestAt=Now;}
  if(Now-S.BestAt>4){Fail(M,FString::Printf(TEXT("kom ikke videre mot (%.2f, %.2f), %.2f m igjen"),X,Y,D));return false;}
  P->Yaw=FMath::Atan2(-V.X,-V.Z);P->Pitch=-.08;P->TestMove=FVector2D(0,-FMath::Min(1.,D/.4));P->bTestRun=false;return false;
 }
 double Expected(const FWp& Wp,const FVector& Q)
 {
  if(Wp.H==OnT1)return Risers*Riser*FMath::Clamp((Q.Y-T1Y0)/(T1Y1-T1Y0),0.,1.);
  if(Wp.H==OnT2)return Risers*Riser*FMath::Clamp((Q.Y-T2Y0)/(T2Y1-T2Y0),0.,1.);
  return Wp.H;
 }
 // A ray down (or up) through the walker from the feet: the first real collision, metres from the feet, or NaN.
 double Ray(US47Main* M,double From,double To)
 {
  const AS47Walker* P=M->Player.Get();FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FarmV2Route),true,P);
  if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(P->Pos.X,P->FloorY+From,P->Pos.Z),S47Three::ToUE(P->Pos.X,P->FloorY+To,P->Pos.Z),ECC_Visibility,Q))return NoH;
  return S47Three::ToThree(Hit.ImpactPoint).Y-P->FloorY;
 }

 void Step(US47Main* M,double Now)
 {
  const FRoute& R=Routes()[S.Route];AS47Walker* P=M->Player.Get();
  if(S.Wp>=R.Wps.Num()){EndRoute(M,!S.RouteBad,FString());return;}
  const FWp& Wp=R.Wps[S.Wp];
  const auto Next=[&]{++S.Wp;S.Phase=0;S.Best=1e9;S.BestAt=Now;};
  if(S.Phase==0)
  {
   if(!Watch(M))return;
   if(!WalkTo(M,Wp.X,Wp.Y,Now))return;
   S.Phase=1;S.PhaseAt=Now;return;
  }
  const double Since=Now-S.PhaseAt;
  switch(Wp.Kind)
  {
  case EKind::Walk:Next();return;
  case EKind::Stop:
  {
   if(S.Phase==1){if(!FMath::IsNaN(Wp.AimX))Aim(M,At(Wp.AimX,Wp.AimY,Wp.AimH));else P->Pitch=-.08;S.Phase=2;S.PhaseAt=Now;return;}
   if(Since<.7)return; // the floor eases onto where the feet are (FloorY, Dt*14)
   const FVector Q=Plan(P);const double Want=Expected(Wp,Q);
   bool bGood=FMath::IsNaN(Want)||FMath::Abs(Q.Z-Want)<.03;
   FString Extra;
   if(Wp.H==OnT1||Wp.H==OnT2)
   {
    // The tread under the feet, as built: k-th tread at k x 175 mm; the walked slope within half a riser of it.
    const double Y0=Wp.H==OnT1?T1Y0:T2Y0,K=FMath::Clamp(FMath::FloorToDouble((Q.Y-Y0)/.28)+1,1.,15.),Tread=K*Riser,Down=Ray(M,.5,-.6);
    bGood&=FMath::Abs(Q.Z-Tread)<Riser*.6;
    Extra=FString::Printf(TEXT(", trinn %d på %.3f, trapp-mesh %s"),int32(K),Tread,FMath::IsNaN(Down)?TEXT("ingen treff"):*FString::Printf(TEXT("%.3f m under føttene"),-Down));
   }
   const FString Line=FString::Printf(TEXT("S47 FarmV2 route %s stopp %s %s ved %s, ventet h %s%s"),*R.Name,Wp.Label,bGood?TEXT("PASS"):TEXT("FAIL"),*Where(P),
    FMath::IsNaN(Want)?TEXT("bakken"):*FString::Printf(TEXT("%.3f"),Want),*Extra);
   UE_LOG(LogTemp,Display,TEXT("%s"),*Line);Note(R.Name,Wp.Label,bGood,Line);
   Photo(FString::Printf(TEXT("%s-%s"),*R.Name.Left(4),Wp.Label));
   if(!bGood){Fail(M,FString::Printf(TEXT("høyden ved %s er %.3f, ventet %.3f"),Wp.Label,Q.Z,Want));return;}
   Next();return;
  }
  case EKind::Door:
  {
   FS47FarmHouseDoors* D=Doors(M);const int32 I=D?D->IndexOf(DoorName(Wp.Door)):-1;
   if(I<0){Fail(M,FString::Printf(TEXT("dør %s finnes ikke"),Wp.Door));return;}
   if(S.bQuick&&S.Phase==1&&D->IsOpen(I)){Fail(M,FString::Printf(TEXT("%s var allerede åpen før Use"),Wp.Door));return;}
   if(S.Phase==1){if(D->IsOpen(I)){Next();return;}Aim(M,D->Middle(I)+FVector(0,1.05,0));S.Phase=2;S.PhaseAt=Now;return;}
   if(S.Phase==2)
   {
    if(Since<.3)return;
    const FString Id=TEXT("ff:olddoor:")+DoorName(Wp.Door);const FVector Eye=P->EyeUE();
    const FString Hit=M->Inter->Pick(Eye,S47Three::ToUE(D->Middle(I)+FVector(0,1.05,0))-Eye,3.);
    if(Hit!=Id){Fail(M,FString::Printf(TEXT("øyestrålen mot %s traff '%s'"),Wp.Door,*Hit));return;}
    M->Inter->UseId(Id);S.Phase=3;S.PhaseAt=Now;return;
   }
   if(Since<.75)return;
   if(!D->IsOpen(I)){Fail(M,FString::Printf(TEXT("%s åpnet seg ikke med Use"),Wp.Door));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 FarmV2 route %s: %s åpnet med øyestråle og Use ved %s"),*R.Name,Wp.Door,*Where(P));
   Next();return;
  }
  case EKind::Probe:
  {
   const FVector From=Plan(P);
   if(S.Phase==1){S.ProbeFrom=From;S.bCrossed=false;S.Phase=2;S.PhaseAt=Now;return;}
   if(S.Phase==2)
   {
    const FVector T=At(Wp.ToX,Wp.ToY);const FVector V=T-P->Pos;
    P->Yaw=FMath::Atan2(-V.X,-V.Z);P->Pitch=-.08;P->TestMove=FVector2D(0,-1);
    const double C=Wp.bAlongX?From.X:From.Y;if(Wp.bAbove?C<=Wp.Limit:C>=Wp.Limit)S.bCrossed=true;
    if(Since<1.8)return;
    P->TestMove.Reset();
    const double Pushed=FVector2D(From.X-S.ProbeFrom.X,From.Y-S.ProbeFrom.Y).Size();
    const bool bGood=!S.bCrossed&&Pushed>.1;
    const FString Line=FString::Printf(TEXT("S47 FarmV2 route %s sperring %s %s: stoppet ved %s, traff %s (presset %.2f m)"),*R.Name,Wp.Label,bGood?TEXT("PASS"):TEXT("FAIL"),*Where(P),*HitWhat(M),Pushed);
    UE_LOG(LogTemp,Display,TEXT("%s"),*Line);Note(R.Name,Wp.Label,bGood,Line);Photo(FString::Printf(TEXT("%s-sperring-%s"),*R.Name.Left(4),Wp.Label));
    if(!bGood){Fail(M,FString::Printf(TEXT("sperringen %s holdt ikke%s"),Wp.Label,S.bCrossed?TEXT(" (gikk forbi)"):TEXT(" (kom ikke inntil)")));return;}
    S.Phase=3;S.PhaseAt=Now;S.HaveLast=false;S.Best=1e9;S.BestAt=Now;return;
   }
   // back to where the probe began, on foot
   if(!Watch(M))return;
   if(!WalkTo(M,Wp.X,Wp.Y,Now))return;
   Next();return;
  }
  case EKind::Doorway:
  {
   FS47FarmHouseDoors* D=Doors(M);const int32 I=D?D->IndexOf(DoorName(Wp.Door)):-1;
   if(I<0||!D->IsOpen(I)){Fail(M,FString::Printf(TEXT("%s er ikke åpen i åpningen"),Wp.Door));return;}
   if(S.Phase==1){M->Inter->UseId(TEXT("ff:olddoor:")+DoorName(Wp.Door));S.Phase=2;S.PhaseAt=Now;return;}
   if(Since<.4)return;
   const bool bGood=D->IsOpen(I);
   const FString Line=FString::Printf(TEXT("S47 FarmV2 route %s %s %s ved %s (døra %s)"),*R.Name,Wp.Label,bGood?TEXT("PASS"):TEXT("FAIL"),*Where(P),bGood?TEXT("blir stående åpen"):TEXT("lukket seg over spilleren"));
   UE_LOG(LogTemp,Display,TEXT("%s"),*Line);Note(R.Name,Wp.Label,bGood,Line);
   if(!bGood){D->SetOpenQuietly(I,true);Fail(M,TEXT("døra lukket seg mens spilleren sto i åpningen"));return;}
   Next();return;
  }
  case EKind::Headroom:
  {
   if(S.Phase==1){P->Pitch=.5;S.Phase=2;S.PhaseAt=Now;return;}
   if(Since<.6)return;
   const double Up=Ray(M,.05,3.2);const FVector Q=Plan(P);
   const double Upper=Floor2-Q.Z; // the landing's floor over the ground, by the plan
   const bool bLow=!R.bCrouch||P->CrouchK>.9;
   const bool bGood=(FMath::IsNaN(Up)||Up>=FreeHead)&&Upper>=FreeHead&&bLow;
   const FString Line=FString::Printf(TEXT("S47 FarmV2 route %s %s %s ved %s: fri høyde %s (plan %.2f m), %s"),*R.Name,Wp.Label,bGood?TEXT("PASS"):TEXT("FAIL"),*Where(P),
    FMath::IsNaN(Up)?TEXT("ingen treff over"):*FString::Printf(TEXT("%.2f m"),Up),Upper,R.bCrouch?*FString::Printf(TEXT("huket %.2f"),P->CrouchK):TEXT("stående"));
   UE_LOG(LogTemp,Display,TEXT("%s"),*Line);Note(R.Name,Wp.Label,bGood,Line);Photo(FString::Printf(TEXT("%s-%s"),*R.Name.Left(4),Wp.Label));
   P->Pitch=-.08;
   if(!bGood){Fail(M,FString::Printf(TEXT("for lav fri høyde eller ikke huket ved %s"),Wp.Label));return;}
   Next();return;
  }
  }
 }
}

namespace S47FarmV2RouteTest
{
 void Update(AS47Web* Web)
 {
  if(!FParse::Param(FCommandLine::Get(),TEXT("S47FarmV2RouteTest"))||S.Done)return;
  US47Main* M=Web?US47Main::Get(Web):nullptr;if(!M)return;
  const double Now=FPlatformTime::Seconds();
  if(S.Started&&Now-S.Began>1500){Finish(M,TEXT("tidsgrense 1500 s"));return;}
  if(!M->Flow||!M->World||!M->Player||!M->Inter||!M->Web||M->Flow->bStarting||S47Startup::Blocking()||M->World->bBusy)return;
  if(!S.Started)
  {
   FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
   FString Only;
   S.bQuick=FParse::Param(FCommandLine::Get(),TEXT("S47FarmV2Only"))||FParse::Value(FCommandLine::Get(),TEXT("S47FarmV2Only="),Only,false);
   S.Started=true;S.Began=Now;S.Root=FPaths::ProjectSavedDir()/(S.bQuick?TEXT("FarmV2Quick"):TEXT("FarmV2RouteTest"))/FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));IFileManager::Get().MakeDirectory(*S.Root,true);
   if(S.bQuick)
   {
    if(Only!=TEXT("blocked")){Finish(M,TEXT("ukjent eller tom -S47FarmV2Only, ventet blocked"));return;}
    S.Route=Routes().IndexOfByPredicate([](const FRoute& R){return R.Name.StartsWith(TEXT("4c "));});
    if(S.Route==INDEX_NONE||!Routes().IsValidIndex(S.Route+2)||!Routes()[S.Route+1].Name.StartsWith(TEXT("4c-b "))||!Routes()[S.Route+2].Name.StartsWith(TEXT("4c-c ")))
    {Finish(M,TEXT("mangler sammenhengende delruter 4c, 4c-b og 4c-c"));return;}
    S.Total=3; // GroundAudit adds its own checks to both modes.
   }
   else S.Total=Routes().Num()+1; // and the load in plan 02
   if(FParse::Param(FCommandLine::Get(),TEXT("S47FarmWorldTest"))){Finish(M,TEXT("ikke sammen med -S47FarmWorldTest"));return;}
   if(!User.StartsWith(TEXT("/tmp/"))||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),FPaths::ConvertRelativePathToFull(User))||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||!M->Flow->bDevRun||M->Flow->CaseId!=0)
   {Finish(M,TEXT("krever -S47Freeform, utviklerkjøring case 0 og en UserDir under /tmp"));return;}
   if(!S47FarmHouseV2::Has()){Finish(M,TEXT("Alderete V2 er ikke inne (-S47FarmV2 og importerte meshes)"));return;}
   // The plan's formula against the code's: the same point.
   const FVector Code=S47FarmWorld::RoadToArea(Saro,S47FarmHouseV2::Point(6,2.4,Floor2));
   if(!Code.Equals(At(6,2.4,Floor2),1e-6)){Finish(M,TEXT("S47FarmHouseV2::Point følger ikke byggeplanens Road=(104-x, PadY+h, 216+y)"));return;}
   S.Stage=0;S.At=Now;return;
  }
  if(!S.Pending.IsEmpty())
  {
   // the settled camera before anything moves on, one picture at a time
   if(M->Player)M->Player->TestMove.Reset();
   if(Now-S.ShotAt<.5)return;
   FScreenshotRequest::RequestScreenshot(S.Root/(S.Pending[0]+TEXT(".png")),true,false);S.Shot.Add(S.Pending[0]);S.Pending.RemoveAt(0);S.ShotAt=Now;S.Hold=Now+.3;return;
  }
  if(Now<S.Hold)return;
  if(S.bAdvance){Advance(M);return;}
  if(S.Stage==0)
  {
   if(!S47FarmWorld::Ready(M)){if(Now-S.At>30)Finish(M,TEXT("gården ble ikke klar"));return;}
   GroundAudit();
   if(S.bQuick&&S.Total!=12){Finish(M,TEXT("mangler bakke- eller ankerkontroller"));return;}
   if(M->UI)M->UI->Close(true);if(M->Freeform->Director)M->Freeform->Director->Stop();
   // The fixture: the service truck parked in the yard, the player in the yard in front of the veranda.
   auto Save=M->Flow->GameState();
   const FVector Car=S47FarmWorld::RoadToArea(Saro,FVector(CarRoad.X,S47RoadTerrain::SurfaceY(CarRoad.X,CarRoad.Y),CarRoad.Y));
   auto T=S47J::New();S47J::Set(T,TEXT("at"),Saro);S47J::Set(T,TEXT("x"),Car.X);S47J::Set(T,TEXT("y"),Car.Y);S47J::Set(T,TEXT("z"),Car.Z);S47J::Set(T,TEXT("h"),0.);S47J::Set(T,TEXT("p"),0.);S47J::Set(T,TEXT("r"),0.);
   S47J::Set(Save,TEXT("truck"),Saro);S47J::Set(Save,TEXT("truckPose"),T);S47J::Set(Save,TEXT("area"),Saro);
   const FVector Tun=At(6,-5);auto Pose=S47J::New();S47J::Set(Pose,TEXT("x"),Tun.X);S47J::Set(Pose,TEXT("z"),Tun.Z);S47J::Set(Pose,TEXT("yaw"),0.);S47J::Set(Save,TEXT("pose"),Pose);
   FFileHelper::SaveStringToFile(S47J::Write(Save,true),*(S.Root/TEXT("fixture-tun-og-bil.json")));
   US47Flow::FStart Start;Start.bDev=true;Start.State=Save;M->Flow->StartGame(Start);S.Stage=1;S.At=Now;return;
  }
  if(S.Stage==1)
  {
   if(M->Mode!=US47Main::EMode::Play||Now-S.At<2)return;
   if(M->UI)M->UI->Close(true);if(M->Freeform&&M->Freeform->Director)M->Freeform->Director->Stop();
   if(M->World->Area!=Saro||M->World->bDriving||!Doors(M)||Doors(M)->Num()!=9){Finish(M,TEXT("startoppsettet står ikke til fots i SARO med V2s ni dører"));return;}
   const FVector Q=Plan(M->Player.Get());
   if(FVector2D::Distance(FVector2D(Q.X,Q.Y),FVector2D(6,-5))>.3){Finish(M,FString::Printf(TEXT("spilleren står ikke på tunet etter oppsettet, men ved %s"),*Where(M->Player.Get())));return;}
   if(S.bQuick)
   {
    // A fresh yard fixture has closed exterior doors. D08 must already be open for the bedroom.
    const FS47FarmHouseDoors* D=Doors(M);
    for(const TCHAR* Id:{TEXT("D01"),TEXT("D02"),TEXT("D03"),TEXT("D04"),TEXT("D05"),TEXT("D06"),TEXT("D07"),TEXT("D08"),TEXT("D09")})
    {
     const FString Name=DoorName(Id);
     const int32 I=D->IndexOf(Name);
     if(I<0||D->IsOpen(I)==S47FarmHouseV2::IsOuter(Name)){Finish(M,FString::Printf(TEXT("mangler %s eller feil startstilling"),Id));return;}
    }
    UE_LOG(LogTemp,Display,TEXT("S47 FarmV2 quick START blocked"));
   }
   PutBlocks(M);S.Stage=2;BeginRoute(M);return;
  }
  if(M->Mode!=US47Main::EMode::Play)return;
  if(M->UI&&M->UI->Modal())M->UI->Close(true);
  if(S.Stage==2){Step(M,Now);return;}
  if(S.Stage==3)
  {
   // (7) the save, written to disk and read back; then the walker downstairs in the yard (a fresh session's feet), and the load.
   AS47Walker* P=M->Player.Get();
   const auto State=M->Flow->GameState();const FString File=S.Root/TEXT("plan02.json");FString Text;
   const bool bDisk=FFileHelper::SaveStringToFile(S47J::Write(State,true),*File)&&FFileHelper::LoadFileToString(Text,*File);
   const auto Loaded=bDisk?S47J::Read(Text):S47J::FObj();
   if(!Loaded.IsValid()||!S47J::Has(S47J::Obj(Loaded,TEXT("pose")),TEXT("y"))){S.Results.Add(TEXT("S47 FarmV2 route 7-last FAIL: lagringen kunne ikke skrives og leses, eller mangler føttenes høyde (pose.y)"));++S.Ran;S.Stage=2;NextRoute(M);return;}
   S.SavedAt=P->Pos;
   const FVector Tun=At(6,-5);P->FloorY=Pad();P->Place(Tun.X,Tun.Z,0);
   US47Flow::FStart Start;Start.bDev=true;Start.State=Loaded;M->Flow->StartGame(Start);S.Stage=4;S.At=Now;return;
  }
  if(S.Stage==4)
  {
   if(Now-S.At<2)return;
   if(M->UI)M->UI->Close(true);if(M->Freeform&&M->Freeform->Director)M->Freeform->Director->Stop();
   AS47Walker* P=M->Player.Get();const FVector Q=Plan(P);
   const double Off=FVector2D(P->Pos.X-S.SavedAt.X,P->Pos.Z-S.SavedAt.Z).Size();
   FS47FarmHouseDoors* D=Doors(M);const int32 I7=D?D->IndexOf(TEXT("d07")):-1;
   const bool bGood=M->IsFreeform()&&M->World->Area==Saro&&Off<.05&&FMath::Abs(Q.Z-Floor2)<.05&&I7>=0&&D->IsOpen(I7);
   const FString Line=FString::Printf(TEXT("S47 FarmV2 route 7-last %s: spilleren står ved %s etter lasting (%.3f m fra lagret punkt, ventet h %.2f; D07 %s)"),bGood?TEXT("PASS"):TEXT("FAIL"),*Where(P),Off,Floor2,I7>=0&&D->IsOpen(I7)?TEXT("åpen som lagret"):TEXT("ikke åpen"));
   UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);Note(TEXT("7-last"),TEXT("load"),bGood,Line);++S.Ran;if(bGood)++S.Passed;
   Photo(TEXT("7-plan02-etter-lasting"));
   if(!bGood){P->FloorY=Pad()+Floor2;P->Place(S.SavedAt.X,S.SavedAt.Z,P->Yaw);if(I7>=0&&!D->IsOpen(I7))D->SetOpenQuietly(I7,true);}
   PutBlocks(M);S.Stage=2;NextRoute(M);return;
  }
  if(S.Stage==5)
  {
   // (8) at the car: within reach of the parked truck, and in it by the ordinary way in.
   const FVector Car=M->World->ServicePosition();AS47Walker* P=M->Player.Get();const double Reach=FVector2D(Car.X-P->Pos.X,Car.Z-P->Pos.Z).Size();
   if(Reach>3.2){S.Results.Add(FString::Printf(TEXT("S47 FarmV2 route 8-bil FAIL: %.2f m fra bilen ved %s"),Reach,*Where(P)));Finish(M,TEXT("bilen er ikke innen rekkevidde"));return;}
   M->World->Roam(Saro);S.Stage=6;S.At=Now;return;
  }
  if(S.Stage==6)
  {
   if(!M->World->bDriving){if(Now-S.At>12){Finish(M,TEXT("kom ikke inn i bilen (Roam)"));}return;}
   const FString Line=TEXT("S47 FarmV2 route 8-bil PASS: inne i den parkerte bilen");UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);
   Finish(M,FString());return;
  }
 }
}
