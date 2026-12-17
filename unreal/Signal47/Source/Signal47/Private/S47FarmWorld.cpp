#include "S47FarmWorld.h"
#include "S47FarmBuildings.h"
#include "S47FarmDressing.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47FarmLights.h"
#include "S47Geo.h"
#include "S47Main.h"
#include "S47Relief.h"
#include "S47RoadTerrain.h"
#include "S47StreetLamps.h"
#include "S47Web.h"
#include <limits>

namespace
{
 constexpr double YardFlatX=163,YardFlatZ0=140,YardFlatZ1=280;
 struct FYardSurface
 {
  TArray<FVector> Points;
  int32 Cols=0;
  TOptional<double> Sample(double X,double Z) const
  {
   if(Cols<2||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return {};
   for(int32 I=0;I+Cols+1<Points.Num();++I)
   {
    if((I+1)%Cols==0)continue;
    const FVector& A=Points[I];const FVector& D=Points[I+Cols+1];
    if(X<A.X||X>D.X||Z<A.Z||Z>D.Z||D.X>YardFlatX||A.Z<YardFlatZ0||D.Z>YardFlatZ1)continue;
    const double U=(X-A.X)/(D.X-A.X),V=(Z-A.Z)/(D.Z-A.Z),B=Points[I+Cols].Y,C=Points[I+1].Y;
    return U+V<=1?A.Y+(B-A.Y)*U+(C-A.Y)*V:D.Y+(C-D.Y)*(1-U)+(B-D.Y)*(1-V);
   }
   return {};
  }
 };
 bool OverlapsLane(const FBox& B)
 {
  if(!B.IsValid||B.Max.X<6||B.Min.X>116)return false;
  const double X0=FMath::Max(6.,B.Min.X),X1=FMath::Min(116.,B.Max.X);double Low=1e30,High=-1e30;
  for(double X=X0;X<X1+.5;X+=.5){const double Z=S47RoadTerrain::RanchZ(FMath::Min(X,X1));Low=FMath::Min(Low,Z-3.4);High=FMath::Max(High,Z+3.4);}
  return B.Max.Z>=Low&&B.Min.Z<=High;
 }
}
namespace S47FarmWorld
{
 S47StreetLamps::FGlow DressYardHead(AS47Web* W,UStaticMeshComponent* Head)
 {
  return Head?S47StreetLamps::Dress(W,Head):S47StreetLamps::FGlow();
 }
 bool Enabled(const US47Main* M){return M&&M->IsFreeform();}
 FVector HouseOffset(const US47Main* M){return Enabled(M)?FVector(-310,0,0):FVector::ZeroVector;}
 FVector HerdOffset(const US47Main* M){return Enabled(M)?FVector(92,0,-316):FVector::ZeroVector;}
 FVector RoadToArea(const FString& Area,const FVector& P)
 {
  if(Area==TEXT("saro"))return P+FVector(-24,0,300);
  if(Area==TEXT("station01")){const auto S=S47Geo::RoadToStation(P.X,P.Z);return FVector(S.X,P.Y+S47Geo::STATION_DY(),S.Z+8000);}
  return P+FVector(8000,0,0);
 }
 TOptional<double> VisibleYardZ(const AS47Web*,const FVector&){return {};}
 bool InRoadAccess(double X,double Z)
 {
  return (X>=6&&X<=116&&FMath::Abs(Z-S47RoadTerrain::RanchZ(X))<=3.1)||(X>=27&&X<=161&&Z>=150&&Z<=268);
 }
 double FloorRoad(double X,double Z){return FloorRoad(X,Z,std::numeric_limits<double>::quiet_NaN());}
 double FloorRoad(double X,double Z,double RefY)
 {
  double Y=0;if(S47FarmHouseV2::FloorAt(X,Z,RefY,Y))return Y;
  if(S47FarmBuildings::FloorAt(X,Z,Y))return Y;
  return S47FarmHouse::OnPad(X,Z)?S47FarmHouse::PadY():S47RoadTerrain::SurfaceY(X,Z);
 }
 bool BuildingsShown(const US47Main*){return false;}
 int32 WindowGlowsAtHouse(const US47Main*){return 0;}
 bool HouseVisible(const US47Main*){return false;}
 FVector HousePhotoPoint(const US47Main*){return FVector::ZeroVector;}
 int32 MovedRockCount(const US47Main*){return 0;}
 bool RoadClearance(US47Main*,TArray<FString>&){return false;}
 bool Ready(US47Main*){return false;}
 bool Audit(US47Main*,TArray<FString>&){return false;}
 bool TruckHits(const TArray<FS47Obstacle>& Obstacles,double X,double Z,double Heading,double HalfWidth,double HalfLength,double Shrink)
 {
  const double Hw=HalfWidth-Shrink,Hl=HalfLength-Shrink*2,C=FMath::Cos(Heading),Sn=FMath::Sin(Heading);
  for(const FS47Obstacle& O:Obstacles)
  {
   if(O.bCircle)
   {
    const double Dx=O.X-X,Dz=O.Z-Z;if(Dx*Dx+Dz*Dz>FMath::Square(O.R+FMath::Sqrt(Hw*Hw+Hl*Hl)))continue;
    const double Lx=Dx*C-Dz*Sn,Lz=Dx*Sn+Dz*C,Qx=Lx-FMath::Clamp(Lx,-Hw,Hw),Qz=Lz-FMath::Clamp(Lz,-Hl,Hl);
    if(Qx*Qx+Qz*Qz<O.R*O.R)return true;
    continue;
   }
   const double Bx=(O.MinX+O.MaxX)/2,Bz=(O.MinZ+O.MaxZ)/2,Hx=(O.MaxX-O.MinX)/2,Hz=(O.MaxZ-O.MinZ)/2,Ac=FMath::Abs(C),As=FMath::Abs(Sn),Dx=Bx-X,Dz=Bz-Z;
   if(FMath::Abs(Dx)>Hx+Hw*Ac+Hl*As||FMath::Abs(Dz)>Hz+Hw*As+Hl*Ac)continue;
   if(FMath::Abs(Dx*C-Dz*Sn)>Hw+Hx*Ac+Hz*As||FMath::Abs(Dx*Sn+Dz*C)>Hl+Hx*As+Hz*Ac)continue;
   return true;
  }
  return false;
 }
 bool NearestClearTruckSpot(const TArray<FS47Obstacle>& Obstacles,double X,double Z,double Heading,double HalfWidth,double HalfLength,double& OutX,double& OutZ)
 {
  OutX=X;OutZ=Z;
  if(!TruckHits(Obstacles,X,Z,Heading,HalfWidth,HalfLength,.05))return true; // a legal park stays where it is
  for(double D=.5;D<=30;D+=.5)for(int32 I=0;I<24;++I)
  {
   const double A=2*UE_DOUBLE_PI*I/24,Px=X+FMath::Cos(A)*D,Pz=Z+FMath::Sin(A)*D;
   if(TruckHits(Obstacles,Px,Pz,Heading,HalfWidth+.15,HalfLength+.15,0))continue;
   OutX=Px;OutZ=Pz;return true;
  }
  return false;
 }
 bool SelfTest(TArray<FString>& Lines)
 {
  const FBox Edge(FVector(10,0,S47RoadTerrain::RanchZ(11)+3.3),FVector(12,2,S47RoadTerrain::RanchZ(11)+6));
  const FBox Verge(FVector(10,0,S47RoadTerrain::RanchZ(11)-20),FVector(12,2,S47RoadTerrain::RanchZ(11)-10));
  S47FarmHouse::SelfTest(Lines);S47FarmBuildings::SelfTest(Lines);
  const bool Good=OverlapsLane(Edge)&&!OverlapsLane(Verge)&&InRoadAccess(21,S47RoadTerrain::RanchZ(21))&&InRoadAccess(96,196.8)&&InRoadAccess(55,240)&&!InRoadAccess(200,196)&&RoadToArea(TEXT("saro"),{21,0,196}).Equals({-3,0,496},.00001);
  Lines.Add(FString(Good?TEXT("PASS "):TEXT("FAIL "))+TEXT("Alderete road, yard, pasture and scene coordinates remain bounded"));
  // A save from before the buildings can park the truck inside a wall: it must come out on clear ground, and a truck on the road must stay.
  bool Moved=true;
  if(S47FarmBuildings::Available())
  {
   TArray<FS47Obstacle> Walls;for(const FBox2D& B:S47FarmBuildings::Obstacles())Walls.Add(FS47Obstacle::Box(B.Min.X,B.Max.X,B.Min.Y,B.Max.Y));
   const double Hw=1.05,Hl=2.75;const TArray<FBox2D>& Each=S47FarmBuildings::Obstacles();
   // Across the walls themselves: a building's middle is open floor where a truck is legal.
   for(int32 I=0;I<Each.Num();I+=FMath::Max(1,Each.Num()/12))for(const double H:{0.,.8,1.57})
   {
    const FVector2D P=Each[I].GetCenter();
    double Ox=0,Oz=0;const bool Hit=TruckHits(Walls,P.X,P.Y,H,Hw,Hl,.05);
    const bool Found=NearestClearTruckSpot(Walls,P.X,P.Y,H,Hw,Hl,Ox,Oz);
    Moved&=Hit&&Found&&!TruckHits(Walls,Ox,Oz,H,Hw,Hl,.05)&&FVector2D::Distance(P,FVector2D(Ox,Oz))<30;
   }
   double Kx=0,Kz=0;const double RoadZ=S47RoadTerrain::RanchZ(60);
   Moved&=NearestClearTruckSpot(Walls,60,RoadZ,0,Hw,Hl,Kx,Kz)&&Kx==60&&Kz==RoadZ;
  }
  Lines.Add(FString(Moved?TEXT("PASS "):TEXT("FAIL "))+TEXT("farm buildings: a truck parked in a wall by an old save is moved to the nearest clear ground, one on the road is left alone"));
  const bool Relief=S47Relief::SelfTest(Lines);
  const bool Lights=S47FarmLights::SelfTest(Lines); // FARM-LIGHTS: the bulb's swing, the hours, the flicker, where each light hangs
  const bool Gate=GateSelfTest(Lines); // FARM-GATE-20261109: the open gate stays open when the list moves under it, both ways, both frames
  const bool Dressing=S47FarmDressing::SelfTest(Lines); // FARM-AIR-20261106-13: nothing that stands about the farm reaches into what the game uses
  FYardSurface Sample;Sample.Cols=2;
  Sample.Points={{120,0,150},{120,1,160},{140,2,150},{140,6,160}};
  const auto NearSide=Sample.Sample(125,152.5),FarSide=Sample.Sample(135,157.5);
  const bool Yard=NearSide.IsSet()&&NearSide.GetValue()==.75&&FarSide.IsSet()&&FarSide.GetValue()==3.75
   &&!Sample.Sample(119,155).IsSet()&&!VisibleYardZ(nullptr,FVector::ZeroVector).IsSet();
  Sample.Points[2].X=Sample.Points[3].X=180;
  const bool YardOK=Yard&&!Sample.Sample(130,155).IsSet();
  Lines.Add(FString(YardOK?TEXT("PASS "):TEXT("FAIL "))+TEXT("farm visible yard: both triangles, no edge dive or missing owner"));
  return Good&&Moved&&Relief&&Lights&&Gate&&Dressing&&YardOK;
 }
}
