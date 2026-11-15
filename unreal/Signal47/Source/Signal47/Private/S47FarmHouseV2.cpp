#include "S47FarmHouseV2.h"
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
}

static TAutoConsoleVariable<int32> CVarFarmV2(TEXT("s47.FarmV2"),0,
 TEXT("Alderete Farm V2 (ALDERETE-V2-20261115): 1 puts it in when its meshes are imported. Read once, when the farm is first built: set it on the command line or in [ConsoleVariables] of Engine.ini. 0 (default): v1."));

namespace S47FarmHouseV2
{
 bool Wanted(){return !FParse::Param(FCommandLine::Get(),TEXT("S47AldereteV1"))&&(FParse::Param(FCommandLine::Get(),TEXT("S47FarmV2"))||CVarFarmV2.GetValueOnAnyThread()>=1);}
 const TCHAR* ShellMesh(){return TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_Shell.SM_Alderete_Shell");}
 const TArray<const TCHAR*>& PartMeshes()
 {
  static const TArray<const TCHAR*> Data={TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_Structure.SM_Alderete_Structure"),
   TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_Stairs.SM_Alderete_Stairs"),TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_Walk.SM_Alderete_Walk"),
   TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_DoorFrames.SM_Alderete_DoorFrames")};
  return Data;
 }
 const TCHAR* LeafMesh(){return TEXT("/Game/Licensed/Tripo20261115/Alderete/SM_Alderete_DoorLeaf.SM_Alderete_DoorLeaf");}

 bool Has()
 {
  static const bool bHave=[]
  {
   if(!Wanted())return false; // ALDERETE-V2-20261115: off by default, -S47FarmV2 or s47.FarmV2 1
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
  // ALDERETE-V2-20261115: off by default; with the meshes imported but no -S47FarmV2 / s47.FarmV2 1 the farm is v1.
  Line(Wanted()||!Has(),*FString::Printf(TEXT("Alderete V2: off unless asked for (-S47FarmV2 or s47.FarmV2 1; now %s, V2 %s)"),Wanted()?TEXT("asked for"):TEXT("off"),Has()?TEXT("in"):TEXT("not in")));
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
     if(PlanBlocked(X,Y,H,.27)){Why=FString::Printf(TEXT("held at %.2f %.2f, h %.2f"),X,Y,H);return false;}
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
  return bAll;
 }
}
