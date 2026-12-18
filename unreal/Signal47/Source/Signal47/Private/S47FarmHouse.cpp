#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47RoadTerrain.h"
#include "S47Audio.h"
#include "S47DoorLoop.h"
#include "S47Freeform.h"
#include "S47IndoorDread.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

namespace
{
 // Plan v1 is drawn with the veranda at the bottom. It stands facing the yard, so plan x and y both run backwards.
 constexpr double OriginX=104,OriginZ=216,Width=12,Depth=9,VerandaDepth=2,WallHeight=2.6;
 constexpr double DoorHead=2.05,Sill=.9,WindowHead=2.1;
 struct FOpening { double From,To; bool bDoor; };
 struct FWall { const TCHAR* Name; double X0,Y0,X1,Y1; TArray<FOpening> Openings; };
 const TArray<FWall>& Walls()
 {
  static const TArray<FWall> Data={
   {TEXT("north"),0,0,12,.3,{{1.6,3.4,false},{5.5,6.5,true},{7.4,8.6,false},{10.5,11.3,false}}},
   {TEXT("south"),0,8.7,12,9,{{1.3,3.1,false},{5.5,6.5,true},{8,9.8,false}}},
   {TEXT("west"),0,.3,.3,8.7,{{5.8,7.1,false}}},
   {TEXT("east"),11.7,.3,12,8.7,{{6.2,7.5,false}}},
   {TEXT("hallW"),5.1,.3,5.25,8.7,{{1.8,2.7,true},{6.1,7,true}}},
   {TEXT("hallE"),6.75,.3,6.9,8.7,{{1.8,2.7,true},{6.1,7,true}}},
   {TEXT("midW"),.3,4.4,5.1,4.55,{}},
   {TEXT("midE"),6.9,4.4,11.7,4.55,{}},
   {TEXT("bath"),9.8,.3,9.95,4.4,{{2.6,3.4,true}}}};
  return Data;
 }
 double ToX(double PlanX){return OriginX-PlanX;}
 double ToZ(double PlanY){return OriginZ+Depth-PlanY;}
 // A rectangle in plan metres, as a centre and size in road-local metres.
 void Add(TArray<S47FarmHouse::FPiece>& Out,const FString& Name,double X0,double Y0,double X1,double Y1,double Bottom,double Top,S47FarmHouse::EMat Mat)
 {
  const double Floor=S47FarmHouse::PadY();
  Out.Add({Name,FVector((ToX(X0)+ToX(X1))*.5,Floor+(Bottom+Top)*.5,(ToZ(Y0)+ToZ(Y1))*.5),FVector(FMath::Abs(X1-X0),Top-Bottom,FMath::Abs(Y1-Y0)),Mat});
 }
}

namespace S47FarmHouse
{
 FVector Point(double PlanX,double PlanY){return FVector(ToX(PlanX),PadY(),ToZ(PlanY));}

 bool OnPad(double X,double Z,double Margin)
 {
  return X>=OriginX-Width-Margin&&X<=OriginX+Margin&&Z>=OriginZ-VerandaDepth-Margin&&Z<=OriginZ+Depth+Margin;
 }

 bool Inside(double X,double Z)
 {
  return X>=OriginX-Width&&X<=OriginX&&Z>=OriginZ&&Z<=OriginZ+Depth;
 }

 double PadY()
 {
  // A level floor just over the highest ground under it.
  static const double Y=[]
  {
   double High=-1e9;
   for(int32 I=0;I<=6;++I)for(int32 J=0;J<=6;++J)High=FMath::Max(High,S47RoadTerrain::SurfaceY(OriginX-Width*I/6.,OriginZ-VerandaDepth+(Depth+VerandaDepth)*J/6.));
   return High+.18;
  }();
  return Y;
 }

 bool HasModel()
 {
  // T16-15: one house. With the model, it stands for the cubes below, on the same plan and doors (S47FarmBuildings puts it here).
  static const bool bHave=FPackageName::DoesPackageExist(TEXT("/Game/Lived/Farm/SM_Lived_FarmHouse"));
  // ALDERETE-V2-20261115: V2's meshes stand for the cubes too, on the same pivot (S47FarmHouseV2).
  return bHave||S47FarmHouseV2::Has();
 }

 static TArray<FPiece> Blocks()
 {
  TArray<FPiece> Out;
  for(const FWall& W:Walls())
  {
   const bool bAlongX=W.X1-W.X0>W.Y1-W.Y0;
   const double Start=bAlongX?W.X0:W.Y0,End=bAlongX?W.X1:W.Y1;
   auto Run=[&](const FString& Name,double From,double To,double Bottom,double Top)
   {
    if(To-From<.001||Top-Bottom<.001)return;
    if(bAlongX)Add(Out,Name,From,W.Y0,To,W.Y1,Bottom,Top,EMat::Wall);else Add(Out,Name,W.X0,From,W.X1,To,Bottom,Top,EMat::Wall);
   };
   // Proud of both faces of the wall: the turquoise frames of the concept pictures (Docs/Design/Concepts/Farmhouse), around an opening and never in a door's way.
   auto Frame=[&](const FString& Name,double From,double To,double Bottom,double Top,double Proud,EMat Mat)
   {
    if(bAlongX)Add(Out,Name,From,W.Y0-Proud,To,W.Y1+Proud,Bottom,Top,Mat);else Add(Out,Name,W.X0-Proud,From,W.X1+Proud,To,Bottom,Top,Mat);
   };
   double At=Start;int32 Index=0;
   for(const FOpening& O:W.Openings)
   {
    const FString Base=FString::Printf(TEXT("farm:oldhouse:%s:%d"),W.Name,Index++);
    Run(Base+TEXT(":run"),At,O.From,0,WallHeight);
    if(!O.bDoor)Run(Base+TEXT(":sill"),O.From,O.To,0,Sill);
    Run(Base+TEXT(":head"),O.From,O.To,O.bDoor?DoorHead:WindowHead,WallHeight);
    At=O.To;
    const double Foot=O.bDoor?0.:Sill-.07,Head=O.bDoor?DoorHead:WindowHead;
    Frame(Base+TEXT(":jambA"),O.From-.09,O.From,Foot,Head+.02,.035,EMat::Paint);
    Frame(Base+TEXT(":jambB"),O.To,O.To+.09,Foot,Head+.02,.035,EMat::Paint);
    Frame(Base+TEXT(":lintel"),O.From-.14,O.To+.14,Head,Head+.13,.07,EMat::Trim);
    if(!O.bDoor)
    {
     Frame(Base+TEXT(":ledge"),O.From-.05,O.To+.05,Sill-.07,Sill,.09,EMat::Trim);
     // The sash, its glass long gone.
     const double Mid=(O.From+O.To)*.5,Half=(Sill+WindowHead)*.5;
     if(bAlongX){Add(Out,Base+TEXT(":bar"),Mid-.02,W.Y0+.11,Mid+.02,W.Y1-.11,Sill,WindowHead,EMat::Paint);Add(Out,Base+TEXT(":rail"),O.From,W.Y0+.11,O.To,W.Y1-.11,Half-.02,Half+.02,EMat::Paint);}
     else{Add(Out,Base+TEXT(":bar"),W.X0+.11,Mid-.02,W.X1-.11,Mid+.02,Sill,WindowHead,EMat::Paint);Add(Out,Base+TEXT(":rail"),W.X0+.11,O.From,W.X1-.11,O.To,Half-.02,Half+.02,EMat::Paint);}
    }
   }
   Run(FString::Printf(TEXT("farm:oldhouse:%s:end"),W.Name),At,End,0,WallHeight);
  }
  Add(Out,TEXT("farm:oldhouse:floor"),0,0,Width,Depth,-.3,0,EMat::Floor);
  Add(Out,TEXT("farm:oldhouse:ceiling"),0,0,Width,Depth,WallHeight,WallHeight+.12,EMat::Trim);
  // Tom, 7 November: it read as a box, with a thin plate for a roof. A flat roof as this country builds them, behind a parapet with its wooden spouts and a cap, the walls carrying on up into it.
  const double RoofTop=WallHeight+.3,Parapet=WallHeight+.72;
  Add(Out,TEXT("farm:oldhouse:roof"),.2,.2,Width-.2,Depth-.2,WallHeight+.12,RoofTop,EMat::Roof);
  const auto Ring=[&](const TCHAR* What,double Out_,double Bottom,double Top,EMat Mat)
  {
   Add(Out,FString::Printf(TEXT("farm:oldhouse:%s:n"),What),-Out_,-Out_,Width+Out_,.3+Out_,Bottom,Top,Mat);
   Add(Out,FString::Printf(TEXT("farm:oldhouse:%s:s"),What),-Out_,Depth-.3-Out_,Width+Out_,Depth+Out_,Bottom,Top,Mat);
   Add(Out,FString::Printf(TEXT("farm:oldhouse:%s:w"),What),-Out_,.3+Out_,.3+Out_,Depth-.3-Out_,Bottom,Top,Mat);
   Add(Out,FString::Printf(TEXT("farm:oldhouse:%s:e"),What),Width-.3-Out_,.3+Out_,Width+Out_,Depth-.3-Out_,Bottom,Top,Mat);
  };
  Ring(TEXT("parapet"),0,WallHeight,Parapet,EMat::Wall);
  Ring(TEXT("cap"),.035,Parapet,Parapet+.07,EMat::Trim);
  for(const double X:{1.,9.6})Add(Out,FString::Printf(TEXT("farm:oldhouse:spoutN%.0f"),X*10),X-.1,-.62,X+.1,.3,RoofTop+.02,RoofTop+.16,EMat::Trim);
  for(const double Y:{2.,8.}) // (none over a window: build_house.py, FARM-LIGHTS)
  {
   Add(Out,FString::Printf(TEXT("farm:oldhouse:spoutW%.0f"),Y*10),-.62,Y-.1,.3,Y+.1,RoofTop+.02,RoofTop+.16,EMat::Trim);
   Add(Out,FString::Printf(TEXT("farm:oldhouse:spoutE%.0f"),Y*10),Width-.3,Y-.1,Width+.62,Y+.1,RoofTop+.02,RoofTop+.16,EMat::Trim);
  }
  Add(Out,TEXT("farm:oldhouse:chimney"),8.5,3.,9.25,3.7,RoofTop,RoofTop+1.3,EMat::Wall);
  Add(Out,TEXT("farm:oldhouse:chimneyCap"),8.42,2.92,9.33,3.78,RoofTop+1.3,RoofTop+1.38,EMat::Trim);
  // The veranda on thick beams, the ends of them showing over a header, as the portales here stand.
  const double BeamUnder=WallHeight-.34,Front=Depth+VerandaDepth;
  Add(Out,TEXT("farm:oldhouse:veranda"),0,Depth,Width,Front,-.3,-.04,EMat::Floor);
  Add(Out,TEXT("farm:oldhouse:verandaRoof"),-.06,Depth,Width+.06,Front+.14,WallHeight-.1,WallHeight+.04,EMat::Roof);
  Add(Out,TEXT("farm:oldhouse:verandaFascia"),-.09,Front+.14,Width+.09,Front+.2,WallHeight-.14,WallHeight+.08,EMat::Trim);
  Add(Out,TEXT("farm:oldhouse:verandaHeader"),-.02,Front-.24,Width+.02,Front-.02,BeamUnder-.2,BeamUnder,EMat::Trim);
  for(double X=.35;X<Width;X+=1.1)Add(Out,FString::Printf(TEXT("farm:oldhouse:beam%.0f"),X*100),X-.08,Depth-.02,X+.08,Front+.36,BeamUnder,WallHeight-.1,EMat::Trim);
  for(const double X:{.3,4.,8.,11.7})
  {
   Add(Out,FString::Printf(TEXT("farm:oldhouse:post%.0f"),X*10),X-.11,Front-.24,X+.11,Front-.02,-.04,BeamUnder-.34,EMat::Trim);
   Add(Out,FString::Printf(TEXT("farm:oldhouse:corbel%.0f"),X*10),X-.34,Front-.22,X+.34,Front-.04,BeamUnder-.34,BeamUnder-.2,EMat::Trim);
  }
  return Out;
 }

 TArray<FPiece> Pieces(){return HasModel()?TArray<FPiece>():Blocks();}

 TArray<FBox2D> Solids()
 {
  // ALDERETE-V2-20261115: the two storeys' walls hold one on foot by height (FS47FarmHouseDoors, the walk's colliders); the truck's list
  // gets the house and T2 whole, which US47World::OnLand lets one on foot through (S47FarmHouseV2::WalkOver).
  if(S47FarmHouseV2::Has())return TArray<FBox2D>(S47FarmHouseV2::TruckBoxes());
  TArray<FBox2D> Out;
  auto Box=[&](double X0,double Y0,double X1,double Y1)
  {
   const double A=ToX(X0),B=ToX(X1),C=ToZ(Y0),D=ToZ(Y1);
   Out.Add(FBox2D(FVector2D(FMath::Min(A,B),FMath::Min(C,D)),FVector2D(FMath::Max(A,B),FMath::Max(C,D))));
  };
  for(const FWall& W:Walls())
  {
   const bool bAlongX=W.X1-W.X0>W.Y1-W.Y0;
   double At=bAlongX?W.X0:W.Y0;const double End=bAlongX?W.X1:W.Y1;
   auto Run=[&](double From,double To){if(To-From<.001)return;if(bAlongX)Box(From,W.Y0,To,W.Y1);else Box(W.X0,From,W.X1,To);};
   for(const FOpening& O:W.Openings)if(O.bDoor){Run(At,O.From);At=O.To;}
   Run(At,End);
  }
  // What stands against the walls in the model (build_house.py), all clear of the hall and the door swings.
  if(HasModel())for(const FBox2D& F:{FBox2D(FVector2D(.5,.42),FVector2D(1.95,2.42)),FBox2D(FVector2D(2.05,.4),FVector2D(2.5,.82)),FBox2D(FVector2D(3.9,.32),FVector2D(5.08,1.35)),FBox2D(FVector2D(.5,3.84),FVector2D(1.75,4.38)),
   FBox2D(FVector2D(.32,4.57),FVector2D(1.,8.3)),FBox2D(FVector2D(1.,4.57),FVector2D(3.32,5.08)),FBox2D(FVector2D(3.72,4.58),FVector2D(4.45,5.28)),FBox2D(FVector2D(1.55,6.75),FVector2D(2.55,7.75)),
   FBox2D(FVector2D(8.,4.58),FVector2D(10.2,5.42)),FBox2D(FVector2D(8.5,6.25),FVector2D(9.6,6.85)),FBox2D(FVector2D(10.1,8.06),FVector2D(11.55,8.68)),FBox2D(FVector2D(10.78,4.65),FVector2D(11.42,5.26)),
   FBox2D(FVector2D(7.,.42),FVector2D(7.45,2.6)),FBox2D(FVector2D(9.2,.42),FVector2D(9.72,2.6)),FBox2D(FVector2D(7.55,3.6),FVector2D(8.05,4.3)),
   FBox2D(FVector2D(10.,.33),FVector2D(11.65,1.1)),FBox2D(FVector2D(11.2,3.35),FVector2D(11.68,3.75)),FBox2D(FVector2D(11.35,2.),FVector2D(11.68,2.5))})
   Box(F.Min.X,F.Min.Y,F.Max.X,F.Max.Y);
  return Out;
 }

 TArray<FDoorPlan> DoorPlans()
 {
  if(S47FarmHouseV2::Has())return S47FarmHouseV2::DoorPlans(); // ALDERETE-V2-20261115: D01 to D09, D01 and D02 by v1's names
  TArray<FDoorPlan> Out;
  for(const FWall& W:Walls())
  {
   const bool bAlongX=W.X1-W.X0>W.Y1-W.Y0;int32 Index=0;
   for(const FOpening& O:W.Openings)if(O.bDoor)
   {
    const double Mid=bAlongX?(W.Y0+W.Y1)*.5:(W.X0+W.X1)*.5;
    Out.Add({FString::Printf(TEXT("%s%d"),W.Name,Index++),bAlongX?Point(O.From,Mid):Point(Mid,O.From),bAlongX?Point(O.To,Mid):Point(Mid,O.To)});
   }
  }
  return Out;
 }

 static bool SelfTestV1(TArray<FString>& Lines);
 bool SelfTest(TArray<FString>& Lines)
 {
  // ALDERETE-V2-20261115: v1's plan as it stands without V2's meshes, then V2's own.
  S47FarmHouseV2::ForceReserve(true);
  const bool bOld=SelfTestV1(Lines);
  S47FarmHouseV2::ForceReserve(false);
  return S47FarmHouseV2::SelfTest(Lines)&&bOld;
 }

 static bool SelfTestV1(TArray<FString>& Lines)
 {
  // Straight through the hall from the front door to the back door, nothing in the way.
  bool bHall=true;const auto Solid=Solids();
  for(double Y=-1;Y<=10;Y+=.05)
  {
   const FVector P=Point(6,Y);
   for(const FBox2D& B:Solid)if(B.IsInside(FVector2D(P.X,P.Z)))bHall=false;
  }
  // Each room is reached from the hall through its door.
  bool bDoors=true;
  for(const double Y:{2.25,6.55})for(const double X:{5.17,6.82})
  {
   const FVector P=Point(X,Y);
   for(const FBox2D& B:Solid)if(B.IsInside(FVector2D(P.X,P.Z)))bDoors=false;
  }
  // Walls that are not doors stay solid, windows included.
  const auto Blocked=[&](double X,double Y){const FVector P=Point(X,Y);for(const FBox2D& B:Solid)if(B.IsInside(FVector2D(P.X,P.Z)))return true;return false;};
  const bool bClosed=Blocked(2.5,.15)&&Blocked(5.17,4)&&Blocked(.15,6.5);
  const bool bGood=bHall&&bDoors&&bClosed&&OnPad(Point(6,4).X,Point(6,4).Z)&&Inside(Point(6,4).X,Point(6,4).Z)&&OnPad(Point(6,10).X,Point(6,10).Z)&&!Inside(Point(6,10).X,Point(6,10).Z)&&Blocks().Num()>30&&DoorPlans().Num()==7;
  Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("farmhouse plan: hall runs clear front to back, rooms open off it, walls and windows are solid"));
  return bGood;
 }
}

// ---------- the doors ----------
namespace
{
 const FVector SaroFrame(-24,0,300); // The house stands in the farm's part of the SARO area.
 // ALDERETE-V2-POLISH-20261120: the leaf was 2.08 in a 2.10 opening, and the low sun came through the 2 cm over a shut D03 as an orange
 // line along the kitchen's north wall at dusk. It now ends 1 cm up in the lintel, as a leaf in its rebate.
 constexpr double SwingDegrees=100,SwingSeconds=.55,LeafHeightV2=2.11,LeafThick=.05;
 const TCHAR* const Walk=TEXT("saro");
 FString RectId(const FString& Name){return TEXT("door:oldhouse:")+Name;}
 // ALDERETE-V2-20261115: V2's walls, each storey's holding only the feet on it (FS47Rect MinY/MaxY, as SCHOOL-V2's floors).
 const TCHAR* const WallHead=TEXT("wall:alderete:");
 bool Outside(const FString& Name){return Name.StartsWith(TEXT("north"))||Name.StartsWith(TEXT("south"))||S47FarmHouseV2::IsOuter(Name);}
}

int32 FS47FarmHouseDoors::IndexOf(const FString& Name) const{return Doors.IndexOfByPredicate([&](const FDoor& D){return D.Name==Name;});}

bool FS47FarmHouseDoors::Build()
{
 if(bBuilt)return true;
 if(!M||!IsValid(M->Web))return false;
 const int32 Saro=M->Web->Handle(TEXT("ext.group"));if(Saro<0)return false;
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* Wood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TownBuildings/Materials/M_Town_DarkWood.M_Town_DarkWood"));if(!Cube)return false;
 // A leaf with its panels and its handle: a metre cube, scaled to each door like the plain one.
 const bool bV2=S47FarmHouseV2::Has();
 auto* Leaf=bV2?LoadObject<UStaticMesh>(nullptr,S47FarmHouseV2::LeafMesh()):S47FarmHouse::HasModel()&&FPackageName::DoesPackageExist(TEXT("/Game/Lived/Farm/SM_Lived_HouseDoor"))?LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Lived/Farm/SM_Lived_HouseDoor.SM_Lived_HouseDoor")):nullptr;
 for(const auto& Plan:S47FarmHouse::DoorPlans())
 {
  FDoor D;D.Name=Plan.Name;D.Id=TEXT("ff:olddoor:")+Plan.Name;
  D.Hinge=Plan.From+SaroFrame;const FVector Span=Plan.To-Plan.From;D.Width=Span.Size();D.Along=Span.GetSafeNormal();
  if(bV2)D.LeafH=LeafHeightV2; // V2's openings are 2.10 clear (Tools/alderetev2/plan.py)
  auto* C=NewObject<UStaticMeshComponent>(M->Web,*(TEXT("S47OldDoor")+Plan.Name));C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(Leaf?Leaf:Cube);if(Wood&&!Leaf)C->SetMaterial(0,Wood);
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);C->RegisterComponent();
  D.Leaf=C;D.Object=M->Web->ObjAt(M->Web->AdoptNode(C,Saro,D.Id));
  C->SetWorldScale3D(FVector(D.Width,LeafThick,D.LeafH));
  const FVector End=D.Hinge+Span;
  const double Half=.09;
  D.Closed=FBox2D(FVector2D(FMath::Min(D.Hinge.X,End.X)-Half,FMath::Min(D.Hinge.Z,End.Z)-Half),FVector2D(FMath::Max(D.Hinge.X,End.X)+Half,FMath::Max(D.Hinge.Z,End.Z)+Half));
  FS47Rect R;R.MinX=R.MaxX=R.MinZ=R.MaxZ=1e9;R.Id=RectId(D.Name);
  // V2: a shut door holds only the feet on its own storey (D07 is over the kitchen, D08 and D09 over the rooms below).
  if(bV2){R.MinY=D.Hinge.Y-1.4;R.MaxY=D.Hinge.Y+1.4;}
  M->Web->CollidersMutable(Walk).Add(R);
  Doors.Add(D);
 }
 if(bV2)for(const auto& B:S47FarmHouseV2::WalkBoxes())
 {
  // The walls, rails and posts of V2, both storeys: the walker's list in the SARO area, at the heights of the feet each holds.
  FS47Rect R;R.MinX=B.Road.Min.X+SaroFrame.X;R.MaxX=B.Road.Max.X+SaroFrame.X;R.MinZ=B.Road.Min.Y+SaroFrame.Z;R.MaxZ=B.Road.Max.Y+SaroFrame.Z;
  R.MinY=B.MinH<-8?-1e9:S47FarmHouse::PadY()+B.MinH;R.MaxY=B.MaxH>8?1e9:S47FarmHouse::PadY()+B.MaxH;
  R.Id=WallHead+B.Name;R.bEnabled=false;M->Web->CollidersMutable(Walk).Add(R);
 }
 bBuilt=true;return true;
}

void FS47FarmHouseDoors::SetCollider(const FDoor& D)
{
 // Nothing to tidy while the engine or the world is going away; the owner may already be gone.
 if(IsEngineExitRequested()||IsGarbageCollecting()||!Scene.IsValid())return;
 for(FS47Rect& R:Scene->CollidersMutable(Walk))if(R.Id==RectId(D.Name))
 {
  if(D.bOpen||!bActive)R.MinX=R.MaxX=R.MinZ=R.MaxZ=1e9;
  else{R.MinX=D.Closed.Min.X;R.MaxX=D.Closed.Max.X;R.MinZ=D.Closed.Min.Y;R.MaxZ=D.Closed.Max.Y;}
 }
}

void FS47FarmHouseDoors::Pose(FDoor& D)
{
 auto* C=D.Leaf.Get();if(!C)return;
 const double A=FMath::DegreesToRadians(SwingDegrees)*(D.Over>=0?D.Over:D.K);
 const FVector Dir(D.Along.X*FMath::Cos(A)-D.Along.Z*FMath::Sin(A),0,D.Along.X*FMath::Sin(A)+D.Along.Z*FMath::Cos(A));
 C->SetWorldLocationAndRotation(S47Three::ToUE(D.Hinge+Dir*(D.Width*.5)+FVector(0,D.LeafH*.5,0)),S47Three::DirToUE(Dir).Rotation());
}

void FS47FarmHouseDoors::Begin(const S47J::FObj& Saved)
{
 Stop();if(!M||!IsValid(M->Web))return;
 if(Scene.Get()!=M->Web){bBuilt=false;Doors.Reset();}
 Scene=M->Web;Life=MakeShared<uint8>(0);bActive=true;
 if(!Build())return;
 const TArray<FString> Open=Saved.IsValid()?S47J::Strs(Saved,TEXT("open")):TArray<FString>();
 // ALDERETE-V2-20261115: the doors the save knew. A save from before V2 knew v1's seven; a door it never had starts as a new one.
 const bool bKnownList=Saved.IsValid()&&Saved->HasField(TEXT("doors"));
 const TArray<FString> Known=bKnownList?S47J::Strs(Saved,TEXT("doors")):TArray<FString>{TEXT("north0"),TEXT("south0"),TEXT("hallW0"),TEXT("hallW1"),TEXT("hallE0"),TEXT("hallE1"),TEXT("bath0")};
 const TWeakPtr<uint8> Guard=Life;
 for(FS47Rect& R:Scene->CollidersMutable(Walk))if(R.Id.StartsWith(WallHead))R.bEnabled=true;
 for(int32 I=0;I<Doors.Num();++I)
 {
  FDoor& D=Doors[I];
  // Left as they were: an empty house's inner doors stand open, its outer doors are shut.
  D.bOpen=Saved.IsValid()&&Saved->HasField(TEXT("open"))&&Known.Contains(D.Name)?Open.Contains(D.Name):!Outside(D.Name);
  D.K=D.bOpen?1:0;D.Over=-1;
  if(auto* C=D.Leaf.Get()){C->SetVisibility(true);C->SetHiddenInGame(false);}
  Pose(D);SetCollider(D);
  if(IsValid(M->Inter))
  {
   FS47Interactable It;It.Id=D.Id;It.Object=D.Object;It.Range=2.6;
   It.Label=[this,Guard,I]
   {
    if(!Guard.IsValid()||!Doors.IsValidIndex(I))return FString();
    const FString Visit=M&&M->Freeform&&M->Freeform->IndoorDread?M->Freeform->IndoorDread->DoorLabel(Doors[I].Id):FString();
    return !Visit.IsEmpty()?Visit:FString(Doors[I].bOpen?TEXT("Close the door"):TEXT("Open the door"));
   };
   It.Use=[this,Guard,I]
   {
    if(!Guard.IsValid()||!Doors.IsValidIndex(I))return;
    // Something on the other side of this one just now: E is about that, not the door as such.
    if(M&&M->Freeform&&M->Freeform->IndoorDread&&M->Freeform->IndoorDread->DoorPressed(Doors[I].Id))return;
    // N1110 (N1110-7): an outer door while something is after the player, or the door loop's chase running: it leads back inside.
    if(M&&M->Freeform&&M->Freeform->DoorLoop&&M->Freeform->DoorLoop->Use(Doors[I].Id))return;
    Use(I);
   };
   It.Examine=It.Label;
   M->Inter->Add(It);M->Web->MarkUsable(D.Object.I,D.Id);
  }
 }
}

void FS47FarmHouseDoors::Stop()
{
 bActive=false;Life.Reset();
 for(FDoor& D:Doors){D.Over=-1;SetCollider(D);if(auto* C=D.Leaf.Get()){C->SetVisibility(false);C->SetHiddenInGame(true);}}
 if(!IsEngineExitRequested()&&!IsGarbageCollecting()&&Scene.IsValid())for(FS47Rect& R:Scene->CollidersMutable(Walk))if(R.Id.StartsWith(WallHead))R.bEnabled=false;
}

S47J::FObj FS47FarmHouseDoors::Save() const
{
 const auto O=S47J::New();TArray<FString> Open,All;for(const FDoor& D:Doors){All.Add(D.Name);if(D.bOpen)Open.Add(D.Name);}
 S47J::Set(O,TEXT("open"),Open);S47J::Set(O,TEXT("doors"),All);return O;
}

bool FS47FarmHouseDoors::PlayerIn(const FDoor& D) const
{
 if(!M||!M->Player)return false;const double R=M->Player->Radius;
 return M->Player->Pos.X+R>D.Closed.Min.X&&M->Player->Pos.X-R<D.Closed.Max.X&&M->Player->Pos.Z+R>D.Closed.Min.Y&&M->Player->Pos.Z-R<D.Closed.Max.Y;
}

FVector FS47FarmHouseDoors::Middle(int32 Index) const
{
 return Doors.IsValidIndex(Index)?Doors[Index].Hinge+Doors[Index].Along*(Doors[Index].Width*.5):FVector::ZeroVector;
}

FVector FS47FarmHouseDoors::Normal(int32 Index) const
{
 return Doors.IsValidIndex(Index)?FVector(-Doors[Index].Along.Z,0,Doors[Index].Along.X):FVector::ForwardVector;
}

void FS47FarmHouseDoors::PoseOver(int32 Index,double K)
{
 if(!Doors.IsValidIndex(Index))return;
 FDoor& D=Doors[Index];
 if(K<0){if(D.Over>=0){D.K=D.Over;D.Over=-1;}Pose(D);return;}
 D.Over=K;Pose(D);
}

void FS47FarmHouseDoors::SetOpenQuietly(int32 Index,bool bOpen)
{
 if(!bActive||!Doors.IsValidIndex(Index))return;
 Doors[Index].bOpen=bOpen;SetCollider(Doors[Index]);
 if(M)M->RequestAutosave();
}

bool FS47FarmHouseDoors::Use(int32 Index)
{
 if(!bActive||!Doors.IsValidIndex(Index))return false;
 FDoor& D=Doors[Index];
 if(D.bOpen&&PlayerIn(D)){if(M&&M->UI)M->UI->Toast(TEXT("You are in the doorway."),2);return false;}
 D.bOpen=!D.bOpen;SetCollider(D);
 if(M&&M->Audio){FS47Sound S;S.At=D.Hinge+FVector(0,1,0);S.Gain=.7f;S.Rate=FMath::FRandRange(.85f,1.05f);M->Audio->Sfx(D.bOpen?TEXT("doorCreak0"):TEXT("doorClose"),S);}
 if(M)M->RequestAutosave();
 return true;
}

void FS47FarmHouseDoors::Step(double Dt)
{
 if(!bActive)return;
 for(FDoor& D:Doors)
 {
  const double Want=D.bOpen?1:0;if(D.Over>=0||D.K==Want)continue;
  D.K=FMath::Clamp(D.K+(Want>D.K?1:-1)*Dt/SwingSeconds,FMath::Min(D.K,Want),FMath::Max(D.K,Want));
  Pose(D);
 }
}
