#include "S47FarmHouseV2.h"
#include "S47FarmBuildings.h"
#include "S47RoadTerrain.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include <limits>

// The numbers are Tools/alderetev2/plan.py's (the Blender model is built from that file); keep the two the same.
namespace
{
 constexpr double OriginX=104,OriginZ=216,W=12,D=9,Outer=.30,Inner=.15,Floor2=2.80,DoorH=2.10,Riser=.175,Tread=.28;
 constexpr int32 Risers=16;
 constexpr double Reach=1.0; // a floor more than this over the feet is the storey above (AS47Props::FloorAt's rule)
 struct FRect { double X0,X1,Y0,Y1; bool In(double X,double Y) const{return X>=X0&&X<=X1&&Y>=Y0&&Y<=Y1;} };
 const FRect Veranda{0,12,-2,0};
 struct FStair { FRect Run,Upper,Lower; bool bLower; };
 const FStair T1{{.32,1.80,2.70,6.90},{.30,2.00,6.90,8.35},{0,0,0,0},false};
 const FStair T2{{12.13,13.55,2.10,6.30},{12.00,13.64,6.30,8.05},{12.00,13.64,.70,2.10},true};
 const FRect T1Void{.30,2.00,2.70,6.90};
 const FRect EastWalk{12.0,15.0,-2.0,9.6};
 bool bReserve=false;

 struct FDoorP { const TCHAR* Plan; const TCHAR* Id; int32 Storey; bool bAlongX; double At,A,B; bool bHingeA,bOuter; };
 const FDoorP Doors[]={
  {TEXT("D01"),TEXT("south0"),1,true,.15,5.50,6.50,true,true},
  {TEXT("D02"),TEXT("north0"),1,true,8.85,5.50,6.50,true,true},
  {TEXT("D03"),TEXT("d03"),1,false,11.85,7.25,8.35,false,true},
  {TEXT("D04"),TEXT("d04"),1,true,4.20,3.25,4.35,false,false},
  {TEXT("D05"),TEXT("d05"),1,true,4.20,8.40,9.55,false,false},
  {TEXT("D06"),TEXT("d06"),1,false,2.20,7.35,8.25,false,false},
  {TEXT("D07"),TEXT("d07"),2,false,11.85,6.65,7.75,false,true},
  {TEXT("D08"),TEXT("d08"),2,true,5.80,2.80,3.85,true,false},
  {TEXT("D09"),TEXT("d09"),2,true,5.80,8.25,9.40,true,false}};
 const FDoorP& Door(const TCHAR* Plan){for(const FDoorP& P:Doors)if(FCString::Strcmp(P.Plan,Plan)==0)return P;return Doors[0];}

 // FARM-V2-WINDOWS-20261116: plan.py WINDOWS. Wall: south (front, y 0), north (y 9), west (x 0), east (x 12); A..B along it (x or y),
 // Sill..Head in h over the floor of plan 01. Not real: a blind window, its shut blind on a solid wall.
 struct FWinP { const TCHAR* Plan; const TCHAR* Spot; int32 Storey; const TCHAR* Wall; double A,B,Sill,Head; bool bReal; };
 const FWinP Wins[]={
  {TEXT("V01"),TEXT("WindowLiving"),1,TEXT("south"),1.90,2.80,.75,1.95,true},
  {TEXT("V02"),TEXT("WindowDining"),1,TEXT("south"),9.04,9.94,.80,2.00,true},
  {TEXT("V03"),TEXT("WindowLivingWest"),1,TEXT("west"),1.53,2.43,.75,1.95,true},
  {TEXT("V04"),TEXT("WindowStairLow"),1,TEXT("west"),5.38,6.28,.85,2.00,false},
  {TEXT("V05"),TEXT("WindowBath"),1,TEXT("north"),.80,1.70,1.10,1.80,true},
  {TEXT("V06"),TEXT("WindowKitchen"),1,TEXT("north"),9.35,10.25,1.05,1.85,true},
  {TEXT("V07"),TEXT("WindowUpBarn"),2,TEXT("south"),2.15,3.05,3.65,4.85,true},
  {TEXT("V08"),TEXT("WindowUpMid"),2,TEXT("south"),5.58,6.48,3.65,4.85,false},
  {TEXT("V09"),TEXT("WindowUpYard"),2,TEXT("south"),9.18,10.08,3.65,4.85,true},
  {TEXT("V10"),TEXT("WindowUpEast"),2,TEXT("east"),2.06,2.96,3.62,4.72,true},
  {TEXT("V11"),TEXT("WindowUpWest"),2,TEXT("west"),1.62,2.52,3.65,4.85,true},
  {TEXT("V12"),TEXT("WindowStair"),2,TEXT("west"),5.23,6.13,3.45,4.55,true},
  {TEXT("V13"),TEXT("WindowLanding"),2,TEXT("north"),.82,1.72,3.30,4.30,true},
  {TEXT("V14"),TEXT("WindowUpBack"),2,TEXT("north"),5.25,6.15,3.40,4.45,true},
  {TEXT("V15"),TEXT("WindowUpHall"),2,TEXT("north"),9.35,10.25,3.40,4.45,true}};
 constexpr double GlassDepth=.108; // the glass, in from the wall's outer face (prepare.py windows())
 // The wall a window is in: along x or y, its outer face's coordinate and the sign into the house.
 struct FSide { bool bAlongX; double Face,Inward; };
 FSide Side(const FWinP& Wn)
 {
  const FString S=Wn.Wall;
  if(S==TEXT("south"))return {true,0,1};
  if(S==TEXT("north"))return {true,D,-1};
  if(S==TEXT("west"))return {false,0,1};
  return {false,W,-1};
 }
 // A plan point (u along the wall, d in from its outer face, h) as plan (x, y, h).
 FVector WinPlan(const FWinP& Wn,double U,double Dp,double H)
 {
  const FSide S=Side(Wn);const double N=S.Face+S.Inward*Dp;
  return S.bAlongX?FVector(U,N,H):FVector(N,U,H);
 }
 const FWinP* Win(const FString& SpotOrPlan){for(const FWinP& Wn:Wins)if(SpotOrPlan==Wn.Spot||SpotOrPlan==Wn.Plan)return &Wn;return nullptr;}
 // The barn's main door, in the middle of its south gable (S47FarmBuildings: barn.py DOOR, local x 1.8), 1.2 m over its floor; road.
 FVector BarnDoorRoad(){return S47FarmBuildings::BarnPoint(1.8,-5.5)+FVector(0,1.2,0);}

 struct FWallP { const TCHAR* Name; int32 Storey; bool bAlongX; double At,Lo,Hi,Thick; TArray<FVector2D> Gaps; };
 const TArray<FWallP>& Walls()
 {
  static const TArray<FWallP> Data=[]
  {
   const auto Gap=[](const TCHAR* Plan){const FDoorP& P=Door(Plan);return FVector2D(P.A,P.B);};
   TArray<FWallP> Out;
   for(int32 S=1;S<=2;++S)
   {
    Out.Add({S==1?TEXT("S1_south"):TEXT("S2_south"),S,true,Outer/2,0,W,Outer,S==1?TArray<FVector2D>{Gap(TEXT("D01"))}:TArray<FVector2D>{}});
    Out.Add({S==1?TEXT("S1_north"):TEXT("S2_north"),S,true,D-Outer/2,0,W,Outer,S==1?TArray<FVector2D>{Gap(TEXT("D02"))}:TArray<FVector2D>{}});
    Out.Add({S==1?TEXT("S1_west"):TEXT("S2_west"),S,false,Outer/2,Outer,D-Outer,Outer,{}});
    Out.Add({S==1?TEXT("S1_east"):TEXT("S2_east"),S,false,W-Outer/2,Outer,D-Outer,Outer,{Gap(S==1?TEXT("D03"):TEXT("D07"))}});
   }
   const TArray<FVector2D> Free={{1.80,3.00},{5.85,6.85}}; // the free openings in the hall's walls downstairs
   Out.Add({TEXT("S1_hallW"),1,false,5.20,Outer,D-Outer,Inner,Free});
   Out.Add({TEXT("S1_hallE"),1,false,6.80,Outer,D-Outer,Inner,Free});
   Out.Add({TEXT("S1_stueBryggers"),1,true,4.20,2.00,5.20-Inner/2,Inner,{Gap(TEXT("D04"))}});
   Out.Add({TEXT("S1_spiseKjokken"),1,true,4.20,6.80+Inner/2,W-Outer,Inner,{Gap(TEXT("D05"))}});
   Out.Add({TEXT("S1_stair"),1,false,2.00,2.70,6.90,Inner,{}});
   Out.Add({TEXT("S1_bathN"),1,true,6.90,Outer,2.20+Inner/2,Inner,{}});
   Out.Add({TEXT("S1_bathE"),1,false,2.20,6.90,D-Outer,Inner,{Gap(TEXT("D06"))}});
   Out.Add({TEXT("S2_gang"),2,true,5.80,2.00-Inner/2,W-Outer,Inner,{Gap(TEXT("D08")),Gap(TEXT("D09"))}});
   Out.Add({TEXT("S2_soveromSkille"),2,false,6.10,Outer,5.80-Inner/2,Inner,{}});
   Out.Add({TEXT("S2_soverom1Vest"),2,false,2.00,Outer,5.80-Inner/2,Inner,{}});
   return Out;
  }();
  return Data;
 }
 FBox2D RoadRect(double X0,double X1,double Y0,double Y1)
 {
  return FBox2D(FVector2D(OriginX-FMath::Max(X0,X1),OriginZ+FMath::Min(Y0,Y1)),FVector2D(OriginX-FMath::Min(X0,X1),OriginZ+FMath::Max(Y0,Y1)));
 }
 double RunH(const FStair& S,double Y){return Risers*Riser*FMath::Clamp((Y-S.Run.Y0)/(S.Run.Y1-S.Run.Y0),0.,1.);}
 // Every surface over a plan point, as h over the floor of plan 01, highest first. The walk strip's ground is NaN: the land's or the pad's.
 void Floors(double X,double Y,TArray<double,TInlineAllocator<6>>& Out)
 {
  const bool bInside=X>=0&&X<=W&&Y>=0&&Y<=D;
  if(bInside&&!T1Void.In(X,Y))Out.Add(Floor2);
  if(T2.Upper.In(X,Y))Out.Add(Floor2);
  if(T1.Run.In(X,Y))Out.Add(RunH(T1,Y));
  if(T2.Run.In(X,Y))Out.Add(RunH(T2,Y));
  if(bInside||Veranda.In(X,Y)||T2.Lower.In(X,Y))Out.Add(0);
  else if(EastWalk.In(X,Y))Out.Add(TNumericLimits<double>::Lowest());
  Out.Sort([](double A,double B){return A>B;});
 }
 // The plan's own floor choice (FloorAt without the land): h, or NaN off it. Ground of the walk strip counts as 0 here.
 double PlanFloor(double X,double Y,double RefH)
 {
  TArray<double,TInlineAllocator<6>> F;Floors(X,Y,F);
  if(!F.Num())return std::numeric_limits<double>::quiet_NaN();
  for(double& H:F)if(H==TNumericLimits<double>::Lowest())H=0;
  if(FMath::IsNaN(RefH))return F.Last();
  for(const double H:F)if(H<=RefH+Reach)return H;
  return F[0];
 }
 struct FPlanBox { FString Name; double X0,X1,Y0,Y1,MinH,MaxH; };
 const TArray<FPlanBox>& PlanBoxes()
 {
  static const TArray<FPlanBox> Data=[]
  {
   TArray<FPlanBox> Out;
   for(const FWallP& Wl:Walls())
   {
    // A storey's walls hold the feet on it: plan 01 below 1.40 over its floor, plan 02 above (T1 and T2 change over halfway).
    const double MinH=Wl.Storey==1?-1.:1.4,MaxH=Wl.Storey==1?1.4:9.;
    const double T=Wl.Thick/2;double At=Wl.Lo;int32 I=0;
    TArray<FVector2D> Gaps=Wl.Gaps;Gaps.Sort([](const FVector2D& A,const FVector2D& B){return A.X<B.X;});
    const auto Put=[&](double A,double B)
    {
     if(B-A<.001)return;const FString N=FString::Printf(TEXT("%s:%d"),Wl.Name,I++);
     if(Wl.bAlongX)Out.Add({N,A,B,Wl.At-T,Wl.At+T,MinH,MaxH});else Out.Add({N,Wl.At-T,Wl.At+T,A,B,MinH,MaxH});
    };
    for(const FVector2D& G:Gaps){Put(At,G.X);At=G.Y;}
    Put(At,Wl.Hi);
   }
   // Rails and posts (plan.py rails()): along the stairwell upstairs, T2's outer side all the way, its landing only up there, and
   // nothing under T2's run where it is low. Under the upper landing it stays open between the two posts, the way to D03.
   Out.Add({TEXT("T1_void"),1.925,2.075,5.80,6.90,1.4,9});
   Out.Add({TEXT("T2_run_out"),13.55,13.64,T2.Run.Y0,T2.Run.Y1,-9,9});
   Out.Add({TEXT("T2_upper_out"),13.55,13.64,T2.Upper.Y0,T2.Upper.Y1,1.4,9});
   Out.Add({TEXT("T2_upper_back"),T2.Upper.X0,T2.Upper.X1,7.97,8.05,1.4,9});
   Out.Add({TEXT("T2_post_s"),13.55,13.64,6.30,6.39,-9,9});
   Out.Add({TEXT("T2_post_n"),13.55,13.64,7.96,8.05,-9,9});
   Out.Add({TEXT("T2_under"),T2.Run.X0,T2.Run.X1,3.50,T2.Run.Y1,-9,.6});
   return Out;
  }();
  return Data;
 }
 bool PlanBlocked(double X,double Y,double H,double R)
 {
  for(const FPlanBox& B:PlanBoxes())if(H>=B.MinH&&H<=B.MaxH&&X>B.X0-R&&X<B.X1+R&&Y>B.Y0-R&&Y<B.Y1+R)return true;
  return false;
 }
 // ALDERETE-V2-20261119: the furniture (Tools/alderetev2/furniture.py, SM_Alderete_Furnishings): what holds one on foot, by storey.
 struct FFurnRow { const TCHAR* Name; int32 Storey; double X0,X1,Y0,Y1,Tall; };
#include "S47AldereteFurnitureRows.inl"
 const TCHAR* const FurnitureObject=TEXT("/Game/AldereteV2/Furniture/SM_Alderete_Furnishings.SM_Alderete_Furnishings");
 // The walls and the furniture together, for the feet (not for sight: SightPlan looks over the furniture).
 bool WalkBlocked(double X,double Y,double H,double R)
 {
  if(PlanBlocked(X,Y,H,R))return true;
  for(const FFurnRow& F:FurnRows)
  {
   const bool bStorey=F.Storey==1?H<1.4:H>=1.4;
   if(bStorey&&X>F.X0-R&&X<F.X1+R&&Y>F.Y0-R&&Y<F.Y1+R)return true;
  }
  return false;
 }
}

// FARM-V2-WINDOWS-20261116: the windows in the plan, for the spots and the self-test (check_plan.py does the same).
namespace
{
 double Floor(int32 Storey){return Storey==1?0:Floor2;}
 int32 NormalAxis(const FWinP& Wn){return Side(Wn).bAlongX?1:0;}
 // The eye inside: .6 m in from the inner face, 1.6 m over the floor; with a target (plan x, y, h) on the line from it through the middle.
 FVector EyePlan(const FWinP& Wn,const FVector* Target)
 {
  const double Um=(Wn.A+Wn.B)/2,Hm=(Wn.Sill+Wn.Head)/2,Depth=Outer+.6;
  if(!Target)return WinPlan(Wn,Um,Depth,Floor(Wn.Storey)+1.6);
  const FVector C=WinPlan(Wn,Um,Outer/2,Hm),Dir=C-*Target;const int32 K=NormalAxis(Wn);const FSide S=Side(Wn);
  return C+Dir*((S.Face+S.Inward*Depth-C[K])/Dir[K]);
 }
 FVector PlanToRoad(const FVector& P){return S47FarmHouseV2::Point(P.X,P.Y,P.Z);}
 FVector RoadToPlan(const FVector& R){return FVector(OriginX-R.X,R.Z-OriginZ,R.Y-S47FarmHouse::PadY());}
 FVector SweepPlan(double K)
 {
  const FWinP& Wn=*Win(TEXT("WindowKitchen"));
  return WinPlan(Wn,(Wn.A+Wn.B)/2+2.8-5.6*FMath::Clamp(K,0.,1.),-1.6,(Wn.Sill+Wn.Head)/2);
 }
 // A line of sight from an eye in the window's room (plan) to a point outside: through the glass (inside the frame) at both faces of
 // the wall, past no other wall of the storey, between its floor and ceiling, and over the veranda's roof (2.95) in front of the house.
 bool SightPlan(const FWinP& Wn,const FVector& E,const FVector& T,FString& Why)
 {
  const FSide S=Side(Wn);const int32 K=NormalAxis(Wn);const double F=Floor(Wn.Storey),Ceil=Wn.Storey==1?Floor2-.25:5.25;
  const int32 N=FMath::CeilToInt(FVector::Dist(E,T)/.02);
  bool bThrough=false;
  for(int32 I=0;I<=N;++I)
  {
   const FVector P=FMath::Lerp(E,T,double(I)/N);const double Dp=(P[K]-S.Face)*S.Inward,U=P[1-K];
   if(Dp>=0&&Dp<=Outer)
   {
    if(U<Wn.A+.06||U>Wn.B-.06||P.Z<Wn.Sill+.07||P.Z>Wn.Head-.06){Why=FString::Printf(TEXT("the wall at %.2f %.2f h %.2f"),P.X,P.Y,P.Z);return false;}
    bThrough=true;
   }
   else if(Dp>Outer&&P.X>0&&P.X<W&&P.Y>0&&P.Y<D)
   {
    if(P.Z<F||P.Z>Ceil||PlanBlocked(P.X,P.Y,F,0)){Why=FString::Printf(TEXT("held inside at %.2f %.2f h %.2f"),P.X,P.Y,P.Z);return false;}
   }
   else if(Dp<0&&Veranda.In(P.X,P.Y)&&P.Z<2.95&&P.Z>-.5){Why=FString::Printf(TEXT("the veranda's roof at %.2f %.2f h %.2f"),P.X,P.Y,P.Z);return false;}
  }
  if(!bThrough)Why=TEXT("not through the window");
  return bThrough;
 }
}

// ALDERETE-V2-20261119: V2 is the default (walked by -S47FarmV2RouteTest); -S47FarmV2Off, -S47AldereteV1 or s47.FarmV2 0 give the old
// one-storey house until it is removed.
static TAutoConsoleVariable<int32> CVarFarmV2(TEXT("s47.FarmV2"),1,
 TEXT("Alderete Farm V2 (ALDERETE-V2-20261115): 1 (default) puts it in when its meshes are imported; 0 gives the old one-storey house. Read once, when the farm is first built: set it on the command line or in [ConsoleVariables] of Engine.ini."));

namespace S47FarmHouseV2
{
 bool Off(){return FParse::Param(FCommandLine::Get(),TEXT("S47FarmV2Off"))||FParse::Param(FCommandLine::Get(),TEXT("S47AldereteV1"));}
 bool Wanted(){return !Off()&&CVarFarmV2.GetValueOnAnyThread()>=1;}
 const TCHAR* ShellMesh(){return TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_Shell.SM_Alderete_Shell");}
 const TArray<const TCHAR*>& PartMeshes()
 {
  static const TArray<const TCHAR*> Data={TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_Structure.SM_Alderete_Structure"),
   TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_Stairs.SM_Alderete_Stairs"),TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_Walk.SM_Alderete_Walk"),
   TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_DoorFrames.SM_Alderete_DoorFrames"),
   TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_Windows.SM_Alderete_Windows")}; // FARM-V2-WINDOWS-20261116
  return Data;
 }
 const TCHAR* LeafMesh(){return TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_DoorLeaf.SM_Alderete_DoorLeaf");}
 const TCHAR* FurnitureMesh(){return FurnitureObject;}
 const TCHAR* LitPanesMesh(){return TEXT("/Game/AldereteV2/Furniture/SM_Alderete_LitPanes.SM_Alderete_LitPanes");}
 bool FurnitureHere(){static const bool bHere=FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(FurnitureObject)));return bHere;}
 FVector KitchenTable(){return Point(10.7,5.0,0);}

 bool Has()
 {
  static const bool bHave=[]
  {
   if(!Wanted())return false; // ALDERETE-V2-20261119: on by default; -S47FarmV2Off, -S47AldereteV1 or s47.FarmV2 0 turn it off
   TArray<const TCHAR*> All=PartMeshes();All.Add(ShellMesh());All.Add(LeafMesh());
   for(const TCHAR* Path:All)if(!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path))))return false;
   return true;
  }();
  return bHave&&!bReserve;
 }
 void ForceReserve(bool bOn){bReserve=bOn;}

 FVector Point(double X,double Y,double H){return FVector(OriginX-X,S47FarmHouse::PadY()+H,OriginZ+Y);}

 bool FloorAt(double RoadX,double RoadZ,double RefY,double& OutY)
 {
  if(!Has())return false;
  const double X=OriginX-RoadX,Y=RoadZ-OriginZ;
  TArray<double,TInlineAllocator<6>> F;Floors(X,Y,F);
  if(!F.Num())return false;
  const double Pad=S47FarmHouse::PadY();
  // The walk strip lies on the land; where the land is under the pad it is levelled to it (the plan: a broad strip, not a moved house).
  for(double& H:F)if(H==TNumericLimits<double>::Lowest())H=FMath::Max(0.,S47RoadTerrain::SurfaceY(RoadX,RoadZ)-Pad);
  F.Sort([](double A,double B){return A>B;});
  // Feet far off the house's heights (put down here from elsewhere, a test's Place): the ground floor, not the storey above.
  double H=F.Last();
  if(!FMath::IsNaN(RefY)&&RefY>Pad-1.5&&RefY<Pad+Floor2+.6){H=F[0];for(const double C:F)if(C<=RefY-Pad+Reach){H=C;break;}}
  OutY=Pad+H;return true;
 }

 const TArray<FWalk>& WalkBoxes()
 {
  static const TArray<FWalk> Data=[]
  {
   TArray<FWalk> Out;
   for(const FPlanBox& B:PlanBoxes())Out.Add({B.Name,RoadRect(B.X0,B.X1,B.Y0,B.Y1),B.MinH,B.MaxH});
   // ALDERETE-V2-20261119: the furniture holds the feet only where it is drawn (its mesh is in the build).
   if(FurnitureHere())for(const FFurnRow& F:FurnRows)Out.Add({FString(TEXT("furn:"))+F.Name,RoadRect(F.X0,F.X1,F.Y0,F.Y1),F.Storey==1?-1.:1.4,F.Storey==1?1.4:9.});
   return Out;
  }();
  return Data;
 }

 const TArray<FBox2D>& TruckBoxes()
 {
  static const TArray<FBox2D> Data={RoadRect(0,W,0,D),RoadRect(T2.Lower.X0,T2.Upper.X1,T2.Lower.Y0,T2.Upper.Y1)};
  return Data;
 }

 bool WalkOver(double MinX,double MaxX,double MinZ,double MaxZ)
 {
  if(!Has())return false;
  for(const FBox2D& B:TruckBoxes())if(FMath::Abs(B.Min.X-MinX)<.01&&FMath::Abs(B.Max.X-MaxX)<.01&&FMath::Abs(B.Min.Y-MinZ)<.01&&FMath::Abs(B.Max.Y-MaxZ)<.01)return true;
  return false;
 }

 TArray<S47FarmHouse::FDoorPlan> DoorPlans()
 {
  TArray<S47FarmHouse::FDoorPlan> Out;
  for(const FDoorP& P:Doors)
  {
   // The leaf hangs at From and shuts across to To; it swings to the side the plan says (FS47FarmHouseDoors::Pose turns Along by +100 degrees).
   const double H=P.Storey==1?0:Floor2,From=P.bHingeA?P.A:P.B,To=P.bHingeA?P.B:P.A;
   Out.Add({P.Id,P.bAlongX?Point(From,P.At,H):Point(P.At,From,H),P.bAlongX?Point(To,P.At,H):Point(P.At,To,H)});
  }
  return Out;
 }

 bool IsOuter(const FString& Name){for(const FDoorP& P:Doors)if(P.bOuter&&Name==P.Id)return true;return false;}

 const TArray<FString>& WindowNames()
 {
  static const TArray<FString> Data=[]{TArray<FString> Out;for(const FWinP& Wn:Wins)Out.Add(Wn.Spot);return Out;}();
  return Data;
 }

 bool WindowSpot(const FString& Name,FWindowSpot& Out)
 {
  const FWinP* Wn=Win(Name);
  if(!Wn)return false;
  const FSide S=Side(*Wn);
  const double Um=(Wn->A+Wn->B)/2,Hm=(Wn->Sill+Wn->Head)/2;
  // Plan directions to road: plan +x is road -X, plan +y road +Z, h road +Y.
  const FVector OutPlan=S.bAlongX?FVector(0,-S.Inward,0):FVector(-S.Inward,0,0),AlongPlan=S.bAlongX?FVector(1,0,0):FVector(0,1,0);
  const auto Dir=[](const FVector& P){return FVector(-P.X,P.Z,P.Y);};
  FVector Barn;const FVector* Target=nullptr;
  if(FCString::Strcmp(Wn->Spot,TEXT("WindowUpBarn"))==0){Barn=RoadToPlan(BarnDoorRoad());Target=&Barn;}
  Out.Name=Wn->Spot;Out.Plan=Wn->Plan;Out.Storey=Wn->Storey;Out.bReal=Wn->bReal;
  Out.Glass=PlanToRoad(WinPlan(*Wn,Um,Wn->bReal?GlassDepth:-.03,Hm));
  Out.Outward=Dir(OutPlan);Out.Along=Dir(AlongPlan);
  Out.Inside=PlanToRoad(EyePlan(*Wn,Target));
  Out.Outside=PlanToRoad(WinPlan(*Wn,Um,-1.5,Hm));
  Out.Width=Wn->B-Wn->A;Out.Height=Wn->Head-Wn->Sill;
  return true;
 }

 FVector KitchenSweep(double K){return PlanToRoad(SweepPlan(K));}
 FVector KitchenSweepOver(){const FWinP& Wn=*Win(TEXT("WindowKitchen"));return PlanToRoad(WinPlan(Wn,(Wn.A+Wn.B)/2-1.5,-1.6,7.75));}

 bool SelfTest(TArray<FString>& Lines)
 {
  bool bAll=true;
  const auto Line=[&](bool bGood,const TCHAR* What){Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+What);bAll&=bGood;};
  // The reserve: without the meshes the house is v1's, its seven doors, its walls as the truck's and the walker's obstacles, one floor.
  {
   const bool bWas=bReserve;ForceReserve(true);
   double Y=0;const FVector In=S47FarmHouse::Point(6,4);
   const bool bOld=!Has()&&S47FarmHouse::DoorPlans().Num()==7&&S47FarmHouse::Solids().Num()>20&&!FloorAt(In.X,In.Z,S47FarmHouse::PadY()+2.8,Y)&&!WalkOver(TruckBoxes()[0].Min.X,TruckBoxes()[0].Max.X,TruckBoxes()[0].Min.Y,TruckBoxes()[0].Max.Y);
   ForceReserve(bWas);
   Line(bOld,TEXT("Alderete V2: without its meshes the farm keeps the v1 house, its seven doors, walls and one floor"));
  }
  // ALDERETE-V2-20261119: on by default; only -S47FarmV2Off, -S47AldereteV1 or s47.FarmV2 0 give the old house.
  Line(CVarFarmV2.AsVariable()->GetDefaultValue()==TEXT("1")&&Wanted()==(!Off()&&CVarFarmV2.GetValueOnAnyThread()>=1),
   *FString::Printf(TEXT("Alderete V2: the default, off only with -S47FarmV2Off, -S47AldereteV1 or s47.FarmV2 0 (now %s, V2 %s)"),Wanted()?TEXT("on"):TEXT("off"),Has()?TEXT("in"):TEXT("not in")));
  // The plan's measures: D07 2.10 m clear and wide enough, 16 risers of 175 mm to plan 02 on both stairs, landings at least 1.40 m deep.
  const FDoorP& D7=Door(TEXT("D07"));
  const bool bD7=DoorH>=2.10&&D7.B-D7.A>=.90&&!PlanBlocked(11.85,(D7.A+D7.B)/2,Floor2,0)&&PlanBlocked(11.85,(D7.A+D7.B)/2-.3,.0,0)&&PlanBlocked(11.85,D7.A-.05,Floor2,0);
  Line(bD7,TEXT("Alderete V2: D07 is an opening 2.10 m high and 1.10 m wide in the east wall upstairs, solid wall under it downstairs"));
  bool bRisers=FMath::IsNearlyEqual(Risers*Riser,Floor2,1e-9);
  for(const FStair* S:{&T1,&T2})
  {
   bRisers&=FMath::IsNearlyEqual(S->Run.Y1-S->Run.Y0,(Risers-1)*Tread,1e-6);
   double Last=0;
   for(int32 K=0;K<Risers-1;++K){const double Mid=S->Run.Y0+(K+.5)*Tread,Step=(K+1)*Riser;bRisers&=FMath::Abs(RunH(*S,Mid)-Step)<Riser*.6;bRisers&=FMath::IsNearlyEqual(Step-Last,Riser,1e-9);Last=Step;}
   bRisers&=FMath::IsNearlyEqual(Floor2-Last,Riser,1e-9);
  }
  Line(bRisers,TEXT("Alderete V2: T1 and T2 rise 16 x 175 mm over 15 x 280 mm to 2.80, the walked slope within half a riser of each tread"));
  const bool bLandings=T2.Upper.Y1-T2.Upper.Y0>=1.40&&T2.Upper.X1-T2.Upper.X0>=1.40&&T2.Lower.Y1-T2.Lower.Y0>=1.40-1e-9&&T1.Upper.Y1-T1.Upper.Y0>=1.40
   &&T2.Run.X1-T2.Run.X0-.16>=1.20&&FMath::IsNearlyEqual(T2.Upper.X0,W,1e-9)&&T2.Upper.Y0<=D7.A&&T2.Upper.Y1>=D7.B;
  Line(bLandings,TEXT("Alderete V2: T2's new upper landing 1.64 x 1.75 m in front of D07, both other landings 1.40 m or more, the flight 1.26 m clear"));
  // Floors: over the sitting room plan 02 at 2.80 from above, plan 01 from below; off the house nothing.
  const double S2=PlanFloor(3,2,Floor2),S1=PlanFloor(3,2,0),Low=PlanFloor(3,2,std::numeric_limits<double>::quiet_NaN());
  Line(FMath::IsNearlyEqual(S2,Floor2)&&S1==0&&Low==0&&FMath::IsNaN(PlanFloor(20,4,0))&&PlanFloor(12.8,7.2,0)==0&&PlanFloor(12.8,7.2,2.7)==Floor2,
   TEXT("Alderete V2: over the sitting room the floor is 2.80 for one upstairs and 0 for one below; under T2's landing the ground, on it 2.80"));
  // The routes on foot, the floor followed step by step and the walls of the storey the feet are on: up T2 and in at D07, along the
  // landing and down T1, out of the sitting room by the hall and D01; and from the yard under the landing in at D03. Walker radius .27.
  struct FLeg { double X0,Y0,X1,Y1; };
  const auto Walk=[&](std::initializer_list<FLeg> Legs,double H,double& Out,FString& Why)
  {
   for(const FLeg& L:Legs)
   {
    const int32 N=FMath::CeilToInt(FVector2D(L.X1-L.X0,L.Y1-L.Y0).Size()/.05);
    for(int32 I=0;I<=N;++I)
    {
     const double X=FMath::Lerp(L.X0,L.X1,double(I)/N),Y=FMath::Lerp(L.Y0,L.Y1,double(I)/N),F=PlanFloor(X,Y,H);
     if(FMath::IsNaN(F)){Why=FString::Printf(TEXT("no floor at %.2f %.2f"),X,Y);return false;}
     if(FMath::Abs(F-H)>Riser+.01){Why=FString::Printf(TEXT("a step of %.2f at %.2f %.2f"),F-H,X,Y);return false;}
     H=F;
     if(WalkBlocked(X,Y,H,.27)){Why=FString::Printf(TEXT("held at %.2f %.2f, h %.2f"),X,Y,H);return false;}
    }
   }
   Out=H;return true;
  };
  double End=0;FString Why;
  const bool bUp=Walk({{14.3,1.4,12.84,1.4},{12.84,1.4,12.84,7.2},{12.84,7.2,10.,7.2},{10.,7.2,3.,7.6},{3.,7.6,1.06,7.6}},0,End,Why)&&FMath::IsNearlyEqual(End,Floor2);
  const FString UpWhy=Why;
  const bool bDown=bUp&&Walk({{1.06,7.6,1.06,2.0},{1.06,2.0,4.6,2.4},{4.6,2.4,6.,2.4},{6.,2.4,6.,-1.}},Floor2,End,Why)&&End==0;
  Line(bUp&&bDown,*FString::Printf(TEXT("Alderete V2: up T2, in at D07, down T1 and out at D01 on foot, the floor followed and the walls of its storey%s"),*(bUp?(bDown?FString():TEXT(": ")+Why):TEXT(": ")+UpWhy)));
  Why.Reset();
  const bool bD3=Walk({{14.3,-1.,14.3,7.6},{14.3,7.6,10.8,7.6},{10.8,7.6,9.,5.},{9.,5.,8.97,3.8}},0,End,Why)&&End==0;
  Line(bD3,*FString::Printf(TEXT("Alderete V2: from the yard along the east wall, under T2's landing, in at D03 and through D05 to the dining room%s"),*(bD3?FString():TEXT(": ")+Why)));
  // Upstairs both bedrooms reach the hall by their doors, and nothing else does.
  Why.Reset();double Up=Floor2;
  const bool bBeds=Walk({{3.3,3.,3.3,7.}},Floor2,Up,Why)&&Walk({{8.8,3.,8.8,7.}},Floor2,Up,Why)&&PlanBlocked(5.,5.8,Floor2,.27)&&PlanBlocked(6.1,3.,Floor2,.27);
  Line(bBeds,*FString::Printf(TEXT("Alderete V2: each bedroom opens to the upstairs hall by its own door (D08, D09)%s"),*(bBeds?FString():TEXT(": ")+Why)));
  Line(DoorPlans().Num()==9&&IsOuter(TEXT("d03"))&&IsOuter(TEXT("d07"))&&IsOuter(TEXT("south0"))&&!IsOuter(TEXT("d04"))&&DoorPlans()[0].Name==TEXT("south0")&&DoorPlans()[0].From.Equals(S47FarmHouse::Point(5.5,8.85),1e-6),
   TEXT("Alderete V2: nine doors, D01 and D02 v1's own (south0, north0) at the same hinge, D03 and D07 new doors to the outside"));
  // FARM-V2-WINDOWS-20261116: the windows. Thirteen real (five down, eight up) and two blind; each in its own outer wall between the
  // storey's floor and ceiling, clear of every door in that wall and of the inner walls meeting it, and the walker held at it (glass).
  {
   int32 Real[3]={0,0,0},Blind=0;bool bPlace=true;FString Bad;
   for(const FWinP& Wn:Wins)
   {
    const FSide S=Side(Wn);const double F=Floor(Wn.Storey),Ceil=Wn.Storey==1?Floor2-.25:5.25;
    Wn.bReal?++Real[Wn.Storey]:++Blind;
    bool bOk=Wn.Sill>F+.3&&Wn.Head<Ceil-.05&&Wn.A>=Outer&&Wn.B<=(S.bAlongX?W:D)-Outer&&Wn.B-Wn.A>=.85&&Wn.Head-Wn.Sill>=.65;
    for(const FDoorP& P:Doors)if(P.Storey==Wn.Storey&&P.bAlongX==S.bAlongX&&FMath::Abs(P.At-(S.Face+S.Inward*Outer/2))<.01&&P.A<Wn.B+.15&&P.B>Wn.A-.15)bOk=false;
    // An inner wall that runs into this outer wall must not end in the opening (it would stand in the glass).
    for(const FWallP& Wl:Walls())if(Wn.bReal&&Wl.Storey==Wn.Storey&&Wl.bAlongX!=S.bAlongX&&Wl.Thick<Outer&&(S.Inward>0?Wl.Lo<=Outer+.01:Wl.Hi>=S.Face-Outer-.01)
     &&Wl.At+Wl.Thick/2>Wn.A&&Wl.At-Wl.Thick/2<Wn.B)bOk=false;
    const FVector Mid=WinPlan(Wn,(Wn.A+Wn.B)/2,Outer/2,F);
    bOk&=PlanBlocked(Mid.X,Mid.Y,F,.27);
    if(!bOk){bPlace=false;Bad+=FString(TEXT(" "))+Wn.Plan;}
   }
   Line(bPlace&&Real[1]==5&&Real[2]==8&&Blind==2,*FString::Printf(TEXT("Alderete V2: %d windows down and %d up are real, %d blind, each in its outer wall clear of doors and inner walls, the walker held at the glass%s"),Real[1],Real[2],Blind,*Bad));
   bool bNames=WindowNames().Num()==UE_ARRAY_COUNT(Wins);FWindowSpot Sp;
   for(const TCHAR* Name:{TEXT("WindowUpBarn"),TEXT("WindowUpYard"),TEXT("WindowKitchen"),TEXT("WindowUpEast"),TEXT("WindowStair")})bNames&=WindowSpot(Name,Sp)&&Sp.bReal;
   bNames&=WindowSpot(TEXT("WindowUpYard"),Sp)&&Sp.Storey==2&&Sp.Outward.Equals(FVector(0,0,-1),1e-9)&&FVector::Dist(Sp.Inside,Sp.Outside)>2;
   Line(bNames,TEXT("Alderete V2: the window spots other scenes use are there (WindowUpBarn, WindowUpYard, WindowKitchen, WindowUpEast, WindowStair)"));
   // Upstairs toward the barn: from bedroom 1 out through WindowUpBarn to the barn's main door, over the veranda's roof.
   FString WhyW;const FWinP& UpW=*Win(TEXT("WindowUpBarn"));const FVector Barn=RoadToPlan(BarnDoorRoad());
   const bool bBarn=SightPlan(UpW,EyePlan(UpW,&Barn),Barn,WhyW);
   Line(bBarn,*FString::Printf(TEXT("Alderete V2: from bedroom 1 the barn's door is in sight through WindowUpBarn (plan %.1f %.1f)%s"),Barn.X,Barn.Y,*(bBarn?FString():TEXT(": ")+WhyW)));
   // Over the yard: WindowUpYard's eye sees the yard 16 m out in front (road 98, 200; nearer, the veranda's roof is in the way).
   WhyW.Reset();const FWinP& Yd=*Win(TEXT("WindowUpYard"));const FVector Yard(OriginX-98,200-OriginZ,0);
   const bool bYard=SightPlan(Yd,EyePlan(Yd,&Yard),Yard,WhyW);
   Line(bYard,*FString::Printf(TEXT("Alderete V2: from bedroom 2 the yard is in sight through WindowUpYard%s"),*(bYard?FString():TEXT(": ")+WhyW)));
   // The mission's light: past the kitchen window outside, seen from the bench with the time note through the glass for part of it.
   const FWinP& Kn=*Win(TEXT("WindowKitchen"));const FVector Reader(9.6,7.85,1.6);int32 Seen=0;bool bOver=false;
   for(int32 I=0;I<=40;++I)
   {
    const FVector P=SweepPlan(I/40.);FString W2;Seen+=SightPlan(Kn,Reader,P,W2);
    bOver|=P.X>Kn.A&&P.X<Kn.B&&P.Z>Kn.Sill&&P.Z<Kn.Head;
   }
   const FVector Over=RoadToPlan(KitchenSweepOver());
   Line(Seen>=6&&bOver&&Over.Z>6.55+1,*FString::Printf(TEXT("Alderete V2: the window light sweeps past WindowKitchen outside, seen through it from the time note %d of 41 steps, then over the roof"),Seen));
  }
  // ALDERETE-V2-20261119: the furniture (as Mesa Diner V2's DressProblems): every piece inside the house on its storey's floor, out
  // of the walls and rails, out of every door's swing (1.15 m either side of the door line), and the routes above walked with it in.
  {
   FString Bad;int32 Count=0;
   for(const FFurnRow& F:FurnRows)
   {
    ++Count;const double H=F.Storey==1?0:Floor2;bool bOk=F.X0>=Outer-1e-6&&F.X1<=W-Outer+1e-6&&F.Y0>=Outer-1e-6&&F.Y1<=D-Outer+1e-6;
    for(const double X:{F.X0+.01,(F.X0+F.X1)/2,F.X1-.01})for(const double Y:{F.Y0+.01,(F.Y0+F.Y1)/2,F.Y1-.01})
    {const double Fl=PlanFloor(X,Y,H);bOk&=!FMath::IsNaN(Fl)&&FMath::IsNearlyEqual(Fl,H,1e-6)&&!PlanBlocked(X,Y,H,0);}
    for(const FDoorP& P:Doors)if(P.Storey==F.Storey)
    {
     const bool bIn=P.bAlongX?(F.X0<P.B+.05&&F.X1>P.A-.05&&F.Y0<P.At+1.15&&F.Y1>P.At-1.15):(F.Y0<P.B+.05&&F.Y1>P.A-.05&&F.X0<P.At+1.15&&F.X1>P.At-1.15);
     bOk&=!bIn;
    }
    if(!bOk)Bad+=FString(TEXT(" "))+F.Name;
   }
   Line(Bad.IsEmpty()&&Count>=25,*FString::Printf(TEXT("Alderete V2: the %d pieces of furniture stand in the house on their floors, out of the walls and the door swings%s"),Count,*Bad));
   // The tally book's table (S47Places' kitchen in V2) and the bench with the time note are there.
   bool bTable=false,bBench=false;
   for(const FFurnRow& F:FurnRows){bTable|=FString(F.Name)==TEXT("kitchen_table")&&F.X0<10.7&&F.X1>10.9&&F.Y0<5.0&&F.Y1>5.25;bBench|=FString(F.Name)==TEXT("kitchen_counter")&&F.X0<9.6&&F.X1>9.6&&F.Y0<8.45&&F.Y1>8.45;}
   Line(bTable&&bBench,TEXT("Alderete V2: the kitchen table under the tally book and the counter under the time note (h .90 under .92)"));
  }
  return bAll;
 }
}
