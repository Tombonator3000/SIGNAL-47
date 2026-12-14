#include "S47GreyErrand.h"
#include "HAL/IConsoleManager.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FarmSite.h"
#include "S47Taken.h"
#include "S47IndoorDread.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47WeekCase.h"
#include "S47ScriptPlayer.h"
#include "S47Flow.h"
#include "Misc/FileHelper.h"
#include "S47Rhythm.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47Glimpses.h"
#include "S47Seen.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47World.h"
#include "S47Audio.h"
#include "S47UI.h"
#include "S47Script.h"
#include "S47Three.h"
#include "S47Dossier.h"
#include "S47PlasterCast.h"
#include "S47TripoCreature.h"
#include "S47RoswellMotion.h"
#include "S47RoswellAudio.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Math/RandomStream.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47GreyErrand,Log,All);

namespace S47GreyErrandLocal
{
 using namespace S47GreyErrand;
 // The lanes round SARO (scene metres, the site's frame: north is -Z, the road at x=-24, the field's fence along z=-21 with its
 // gate at x=-1). Checked against the walk colliders of the export (Content/WebData/manifest.json, walks.saro) and the buildings'
 // boxes below: no lane passes through either, and only the gate's lane crosses the fence.
 struct FNode{const TCHAR* Id;double X,Z;};
 const FNode Nodes[]={
  {TEXT("field-west"),-62,-50},{TEXT("field-east"),56,-40},{TEXT("S-02"),-16,-46.5},{TEXT("S-03"),9.5,-36.5},
  {TEXT("gate-north"),-1,-23},{TEXT("gate-south"),-1,-18.5},{TEXT("fence"),4,-19.6},{TEXT("apron"),-1,-8},
  {TEXT("window-west"),-4.5,-5.7},{TEXT("window-east"),.9,-5.7},{TEXT("landing-north"),9.4,-8.5},{TEXT("wing-north"),41,-9},
  {TEXT("wing-east"),44,8},{TEXT("garage"),35.5,7.6},{TEXT("out-east"),62,8},{TEXT("west-north"),-12,-8},
  {TEXT("west-south"),-12,12},{TEXT("yard-west"),6,13.5},{TEXT("yard"),11.6,11.6},{TEXT("pickup"),11.4,8.},{TEXT("yard-east"),33,14}};
 constexpr int32 NodeCount=UE_ARRAY_COUNT(Nodes);
 enum : int32 { FieldWest=0,FieldEast=1,NodeS02=2,NodeS03=3,GateNorth=4,FenceNode=6,WindowWestNode=8,WindowEastNode=9,GarageNode=13,OutEast=14,PickupNode=19 };
 const int32 Lanes[][2]={{0,2},{0,4},{2,4},{2,3},{3,4},{1,3},{4,5},{5,6},{5,15},{5,7},{6,7},{6,10},{7,8},{7,9},{8,9},{7,15},{7,10},
  {10,11},{11,12},{12,13},{12,14},{15,16},{16,17},{17,18},{18,19},{18,20},{20,13}};
 // Buildings and what stands parked (x0,x1,z0,z1): the control building, its west corridor and archive, the lab, the east wing,
 // the pickup, the two cars by the wing, and the two fixed antenna bases. SiteBlocked also checks the S-03 base.
 const double Boxes[][4]={{-6.1,6.1,-4.6,4.6},{-6.1,2.1,4.6,10.6},{12.6,19.3,-6.,1.},{20.4,38.8,-5.8,5.8},{7.85,9.95,5.25,10.75},
  {26,28,6.85,12.35},{29.86,32.14,6.91,12.89},{-51.03,-44.97,-69.03,-62.97},{-19.03,-12.97,-55.03,-48.97}};
 const FPoi Pois[]={
  {EPoi::AntennaS02,TEXT("antenna-s02"),-16,-46.5,FVector(-16,2.,-52),true,false,TEXT("antenna S-02")},
  {EPoi::AntennaS03,TEXT("antenna-s03"),9.5,-36.5,FVector(9.5,2.,-42),true,false,TEXT("antenna S-03")},
  {EPoi::Fence,TEXT("fence"),4,-19.6,FVector(4,1.,-21),true,false,TEXT("the field fence by the gate")},
  {EPoi::WindowWest,TEXT("window-west"),-4.5,-5.7,FVector(-4.5,1.25,-4.3),false,true,TEXT("the control room's west window")},
  {EPoi::WindowEast,TEXT("window-east"),.9,-5.7,FVector(.9,1.25,-4.3),false,true,TEXT("the control room's east window")},
  {EPoi::Car,TEXT("pickup"),11.4,8.,FVector(9.,1.,8.),true,false,TEXT("the pickup")},
  {EPoi::Garage,TEXT("garage"),35.5,7.6,FVector(35.5,1.2,5.6),true,false,TEXT("the garage door")}};
 const int32 PoiNode[]={NodeS02,NodeS03,FenceNode,WindowWestNode,WindowEastNode,PickupNode,GarageNode};
 constexpr double SiteX0=-70,SiteX1=70,SiteZ0=-60,SiteZ1=25,FenceZ=-21,GateX0=-2.5,GateX1=.5;
 constexpr double WalkMps=.85,WithdrawMps=1.3,FleeMps=3.6,Lag=1.4,Side=.55,WatchSeconds=2.4;
 constexpr uint32 SaltDraw=0x47524559u,SaltPlan=0x45524e44u;

 // The plan, place IDs and saved trace directions stay in the authored site frame.
 // Only resolve positions when placing this world's round or reconstructing its marks.
 double S03Shift(const US47Main* M)
 {
  static const FString Handle(TEXT("s47.web.s03.delta"));
  if(M&&M->Web)return M->Web->Vec(Handle).Z;
  return 0.;
 }
 FPoi SitePoi(EPoi Id,double Shift)
 {
  FPoi P=Poi(Id);
  if(P.Id==EPoi::AntennaS03){P.Z+=Shift;P.Look.Z+=Shift;}
  return P;
 }
 bool SiteBlocked(double X,double Z,double Pad,double Shift)
 {
  for(const auto& B:Boxes)
   if(X>B[0]-Pad&&X<B[1]+Pad&&Z>B[2]-Pad&&Z<B[3]+Pad)return true;
  // Keep strict open boundaries identical to the original when Shift is zero.
  return X>6.3-Pad&&X<12.7+Pad&&Z>-45.2+Shift-Pad&&Z<-38.8+Shift+Pad;
 }

 // Shortest way between two nodes along the lanes.
 TArray<int32> Way(int32 From,int32 To)
 {
  double Dist[NodeCount];int32 Prev[NodeCount];bool Done[NodeCount];
  for(int32 I=0;I<NodeCount;++I){Dist[I]=1e18;Prev[I]=-1;Done[I]=false;}
  Dist[From]=0;
  for(int32 Pass=0;Pass<NodeCount;++Pass)
  {
   int32 U=-1;for(int32 I=0;I<NodeCount;++I)if(!Done[I]&&(U<0||Dist[I]<Dist[U]))U=I;
   if(U<0||Dist[U]>=1e18)break;
   Done[U]=true;
   for(const auto& L:Lanes)
   {
    const int32 V=L[0]==U?L[1]:L[1]==U?L[0]:-1;if(V<0)continue;
    const double D=Dist[U]+FVector2D::Distance(FVector2D(Nodes[U].X,Nodes[U].Z),FVector2D(Nodes[V].X,Nodes[V].Z));
    if(D<Dist[V]){Dist[V]=D;Prev[V]=U;}
   }
  }
  TArray<int32> Out;
  for(int32 N=To;N>=0;N=Prev[N]){Out.Insert(N,0);if(N==From)break;}
  if(Out.IsEmpty()||Out[0]!=From)Out.Reset();
  return Out;
 }
 double WayLength(int32 From,int32 To)
 {
  const TArray<int32> W=Way(From,To);double L=0;
  for(int32 I=1;I<W.Num();++I)L+=FVector2D::Distance(FVector2D(Nodes[W[I-1]].X,Nodes[W[I-1]].Z),FVector2D(Nodes[W[I]].X,Nodes[W[I]].Z));
  return W.IsEmpty()?1e18:L;
 }

 // The round as walked: how far along, stopping at each place it came for.
 struct FWalk
 {
  TArray<FStop> Stops;TArray<double> Cum;
  double S=0,Total=0,Dwell=0;
  int32 Next=0,AtPoi=-1,Dir=1;
  bool bExamining=false,bHold=false;
  void Begin(const TArray<FStop>& In)
  {
   *this=FWalk();Stops=In;Cum.SetNum(Stops.Num());
   for(int32 I=0;I<Stops.Num();++I)Cum[I]=I==0?0.:Cum[I-1]+FVector2D::Distance(Stops[I-1].At,Stops[I].At);
   Total=Cum.IsEmpty()?0.:Cum.Last();
  }
  FVector2D At(double D) const
  {
   if(Stops.IsEmpty())return FVector2D::ZeroVector;
   D=FMath::Clamp(D,0.,Total);
   for(int32 I=1;I<Stops.Num();++I)if(D<=Cum[I]||I==Stops.Num()-1)
   {const double Len=FMath::Max(1e-6,Cum[I]-Cum[I-1]);return FMath::Lerp(Stops[I-1].At,Stops[I].At,FMath::Clamp((D-Cum[I-1])/Len,0.,1.));}
   return Stops[0].At;
  }
  FVector2D Heading(double D) const
  {
   const FVector2D A=At(D-.3),B=At(D+.3);const FVector2D V=B-A;
   return V.SizeSquared()>1e-8?V.GetSafeNormal():FVector2D(0,1);
  }
  // The round: walk to the next place, stop there a while. The place stopped at this step, or -1.
  int32 StepRound(double Dt,double Speed,double DwellFor)
  {
   if(bExamining){if(!bHold)Dwell-=Dt;if(Dwell<=0)bExamining=false;return -1;}
   const double Was=S;S=FMath::Min(Total,S+Speed*Dt);
   for(int32 I=Next;I<Stops.Num();++I)
   {
    if(Cum[I]>S)break;
    if(Stops[I].Poi>=0&&Cum[I]>=Was-1e-6)
    {S=Cum[I];Next=I+1;bExamining=true;Dwell=DwellFor;AtPoi=Stops[I].Poi;return AtPoi;}
    Next=I+1;
   }
   return -1;
  }
  bool StepAway(double Dt,double Speed){S=FMath::Clamp(S+Dir*Speed*Dt,0.,Total);bExamining=false;return Dir>0?S>=Total:S<=0;}
  bool Ended() const{return S>=Total&&!bExamining;}
  // Where one of them is: the first at S, the others behind it on the way, a little to either side.
  FVector2D Member(int32 I,double* OutS=nullptr) const
  {
   const double Mine=FMath::Clamp(S-Dir*Lag*I,0.,Total);if(OutS)*OutS=Mine;
   const FVector2D H=Heading(Mine);const FVector2D Perp(-H.Y,H.X);
   return At(Mine)+Perp*(I==0?0.:(I%2?Side:-Side));
  }
  // Which way is away from Who: the way that goes farther from it in the next few metres.
  void TurnAwayFrom(const FVector2D& Who){Dir=FVector2D::Distance(At(S+4),Who)>=FVector2D::Distance(At(S-4),Who)?1:-1;}
 };

 struct FBody
 {
  TWeakObjectPtr<USceneComponent> Root;
  FS47TripoCreature Body;
  FS47RoswellMotion Motion;
  FS47RoswellAudio Foley;
  FVector Pos=FVector::ZeroVector;
  double Yaw=0,Travel=0,GroundY=0,LastS=0;
  int32 Frame=0;
  bool bGround=false,bShown=false,bOccluded=false;
 };
 struct FTrace{int32 Night=0;EPoi Where=EPoi::Car;FVector Center=FVector::ZeroVector;double ClearAt=0;bool bFound=false,bShown=false;FVector2D Away=FVector2D(1,0);
  // PLASTER-CAST-20261114: the clearest print laid in the sand (not on the slab), where a cast can be poured (S47GreyErrand::CastGround)
  FVector Sand=FVector::ZeroVector;bool bSand=false;};
 enum class EShot : uint8 { Off, Wait, Set, Window, Apron, Car, Morning, Leave, Done };

 struct FState
 {
  TWeakObjectPtr<US47Main> Main;
  TWeakObjectPtr<AS47Web> BuiltFor;
  int32 Seed=0,ForcedNight=0,ForceFlag=0;bool bForceRead=false;
  FPlan Plan;bool bStarted=false,bRunning=false,bBodiless=false,bBodiesTried=false;
  FWalk Walk;EAct Act=EAct::Round;double ActFor=0,BeamHeld=0,SeenFor=0,StepSound=0;bool bDrewBack=false,bRan=false,bSeenInside=false;
  double LastDist=-1;int32 SeenMax=0;
  TArray<TUniquePtr<FBody>> Bodies;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Pieces;
  TWeakObjectPtr<UTexture2D> PrintTex; // GREY-PRINTS-20261114: the prints' map (held by their materials)
  FTrace Trace;bool bTraceLaid=false;
  TSet<int32> Reached;
  // -S47GreyErrandShots
  FString ShotDir;EShot Shot=EShot::Off;double ShotT=0;bool bSnapped=false;
 };
 TUniquePtr<FState>& State(){static TUniquePtr<FState> S;return S;}

 double NightHourAt(double Clock){return S47NightTiers::NightHour(FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.);}
 bool DayLight(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=6.&&H<19.5;}
 double NextNoon(double Clock){const double Day0=FMath::FloorToDouble(Clock/86400.)*86400.;return Clock<Day0+12*3600.?Day0+12*3600.:Day0+36*3600.;}
}

const S47GreyErrand::FPoi& S47GreyErrand::Poi(EPoi Id){using namespace S47GreyErrandLocal;return Pois[FMath::Clamp(int32(Id),0,int32(EPoi::Num)-1)];}

bool S47GreyErrand::InBuilding(double X,double Z,double Pad)
{
 using namespace S47GreyErrandLocal;
 return SiteBlocked(X,Z,Pad,0.);
}
bool S47GreyErrand::OnSite(double X,double Z){using namespace S47GreyErrandLocal;return X>=SiteX0&&X<=SiteX1&&Z>=SiteZ0&&Z<=SiteZ1;}

bool S47GreyErrand::DrawnOn(int32 Seed,int32 Night,TFunctionRef<float(int32)> ChanceOn)
{
 using namespace S47GreyErrandLocal;
 int32 Last=-1000;
 for(int32 N=FromDay;N<=Night;++N)
 {
  if(Last>0&&N-Last<FS47Rhythm::CoolDays(EventId,Last,CoolMin,CoolMax))continue;
  if(FS47NightRhythm::Roll(Seed,N,SaltDraw)<ChanceOn(N)){Last=N;}
 }
 return Last==Night;
}

S47GreyErrand::FPlan S47GreyErrand::PlanFor(int32 Seed,int32 Night,TFunctionRef<float(int32)> ChanceOn,int32 ForcedNight)
{
 using namespace S47GreyErrandLocal;
 FPlan P;P.Night=Night;
 P.bForced=ForcedNight>0&&Night==ForcedNight;
 P.bOn=P.bForced||(Night>=FromDay&&DrawnOn(Seed,Night,ChanceOn));
 uint32 K=0;
 const auto R=[&]{return double(FS47NightRhythm::Roll(Seed,Night,SaltPlan+(++K)*0x9e3779b9u));};
 const double C=R();P.Count=C<.45?1:C<.8?2:3;
 P.StartHour=P.bForced?StartFrom:StartFrom+(StartTo-StartFrom)*R();
 const bool bWest=R()<.5;P.Entry=bWest?FieldWest:FieldEast;
 // Three to five places, at least one antenna and one thing at the buildings; walked in the order the lanes take them from
 // where they came in.
 const int32 Want=3+FMath::Min(2,int32(R()*3.));
 TArray<EPoi> Pick;for(int32 I=0;I<int32(EPoi::Num);++I)Pick.Add(EPoi(I));
 for(int32 I=Pick.Num()-1;I>0;--I)Pick.Swap(I,FMath::Min(I,int32(R()*(I+1))));
 Pick.SetNum(Want);
 const auto Has=[&](std::initializer_list<EPoi> Any){for(const EPoi E:Any)if(Pick.Contains(E))return true;return false;};
 if(!Has({EPoi::AntennaS02,EPoi::AntennaS03}))Pick[0]=bWest?EPoi::AntennaS02:EPoi::AntennaS03;
 if(!Has({EPoi::WindowWest,EPoi::WindowEast,EPoi::Car,EPoi::Garage}))Pick[Want-1]=R()<.5?EPoi::Car:EPoi::WindowEast;
 const EPoi WestOrder[]={EPoi::AntennaS02,EPoi::AntennaS03,EPoi::Fence,EPoi::WindowWest,EPoi::WindowEast,EPoi::Car,EPoi::Garage};
 const EPoi EastOrder[]={EPoi::AntennaS03,EPoi::AntennaS02,EPoi::Fence,EPoi::WindowEast,EPoi::WindowWest,EPoi::Car,EPoi::Garage};
 for(const EPoi E:bWest?WestOrder:EastOrder)if(Pick.Contains(E))P.Pois.AddUnique(E);
 // Out the way that is nearest from the last place; from the yard out east past the wing.
 const int32 LastNode=PoiNode[int32(P.Pois.Last())];
 int32 Best=OutEast;double BestLen=WayLength(LastNode,OutEast);
 for(const int32 Out:{FieldWest,FieldEast})if(const double L=WayLength(LastNode,Out);L<BestLen){Best=Out;BestLen=L;}
 P.Exit=Best;
 // What is left behind: mostly by the pickup or on a window, where it is found; else at another place they stopped.
 TArray<EPoi> Marked;for(const EPoi E:P.Pois)if(E!=EPoi::AntennaS02&&E!=EPoi::AntennaS03)Marked.Add(E);
 if(Marked.IsEmpty())Marked=P.Pois;
 P.Trace=Marked.Contains(EPoi::Car)&&R()<.6?EPoi::Car:Marked[FMath::Min(Marked.Num()-1,int32(R()*Marked.Num()))];
 return P;
}

namespace S47GreyErrandLocal
{
TArray<FStop> SiteRoute(const FPlan& P,double Shift)
{
 TArray<FStop> Out;
 int32 At=P.Entry;
 const auto Add=[&](int32 To,int32 PoiIndex)
 {
  const TArray<int32> W=Way(At,To);
  for(int32 I=0;I<W.Num();++I)
  {
   const int32 N=W[I];
   const FVector2D Pt(Nodes[N].X,Nodes[N].Z+(N==NodeS03?Shift:0.));
   if(!Out.IsEmpty()&&Out.Last().At.Equals(Pt,1e-3)){if(I==W.Num()-1&&PoiIndex>=0)Out.Last().Poi=PoiIndex;continue;}
   FStop S;S.At=Pt;S.Poi=I==W.Num()-1?PoiIndex:-1;Out.Add(S);
  }
  At=To;
 };
 Add(P.Entry,-1);
 for(const EPoi E:P.Pois)Add(PoiNode[int32(E)],int32(E));
 Add(P.Exit,-1);
 return Out;
}

}

TArray<S47GreyErrand::FStop> S47GreyErrand::Route(const FPlan& P)
{
 return S47GreyErrandLocal::SiteRoute(P,0.);
}

S47GreyErrand::EAct S47GreyErrand::NextAct(EAct Now,const FSense& In,double WatchedFor)
{
 using namespace S47GreyErrandLocal;
 if(Now==EAct::Gone)return EAct::Gone;
 if(In.bDanger||In.bLate)return Now==EAct::Flee?EAct::Flee:EAct::Withdraw;
 if(!In.bPlayerHere)return Now==EAct::Watch?EAct::Withdraw:Now;
 const bool bSeen=In.bClear&&(In.Dist<SeeWithin||(In.bLampOn&&In.Dist<LampSeen));
 const bool bRun=(In.Dist<RunWithin&&In.bClear)||In.BeamHeld>=BeamRunSeconds||(In.Closing>2.5&&In.Dist<15&&In.bClear);
 if(bRun)return EAct::Flee;
 switch(Now)
 {
 case EAct::Round:return bSeen?EAct::Watch:EAct::Round;
 case EAct::Watch:return WatchedFor>=WatchSeconds?EAct::Withdraw:EAct::Watch;
 default:return Now;
 }
}

S47GreyErrand::EKeep S47GreyErrand::ShouldRun(bool bSession,bool bSeedChanged,int32 NightNow,int32 PlanNight,bool bDaylight)
{
 if(!bSession||bSeedChanged)return EKeep::Drop;
 if(NightNow!=PlanNight||bDaylight)return EKeep::End;
 return EKeep::Run;
}

FString S47GreyErrand::SeenRecord(const FPlan& P,const FString& Clock,int32 Seen,bool bDrewBack,bool bRan,bool bFromInside)
{
 using namespace S47GreyErrandLocal;
 const TCHAR* Many=Seen<=1?TEXT("a small grey figure"):Seen==2?TEXT("two small grey figures"):TEXT("three small grey figures");
 FString Where;
 for(int32 I=0;I<P.Pois.Num();++I)Where+=FString::Printf(TEXT("%s%s"),I==0?TEXT(""):I==P.Pois.Num()-1?TEXT(" and "):TEXT(", "),Poi(P.Pois[I]).Words);
 FString Text=FString::Printf(TEXT("At %s%s: %s out in the yard, about four feet tall, walking a round of the station: %s. At each one they stopped and looked at it, bent to it, put a hand on it, like people at a fair."),
  *Clock,bFromInside?TEXT(", through the control room window"):TEXT(""),Many,*Where);
 if(bRan)Text+=TEXT(" When they saw me they ran, faster than anything that size should, and were gone into the field.");
 else if(bDrewBack)Text+=TEXT(" When they saw me they stopped and looked at me a long moment, then went back the way they came, not hurrying.");
 else Text+=TEXT(" They never looked my way. They were not here for me.");
 return Text;
}

FString S47GreyErrand::TraceRecord(EPoi Where,const FString& Clock,bool bDay)
{
 using namespace S47GreyErrandLocal;
 const TCHAR* Light=bDay?TEXT(""):TEXT(" by the lamp");
 switch(Where)
 {
 case EPoi::WindowWest:case EPoi::WindowEast:
  return FString::Printf(TEXT("At %s%s, on the outside of %s: small smudges low on the glass, at the height of a child's face, the marks of long thin fingers spread wide, and a round one where something leaned close to look in."),*Clock,Light,Poi(Where).Words);
 case EPoi::Car:
  return FString::Printf(TEXT("At %s%s, in the dust by the pickup: small narrow prints, bare, too short for a man and too long in the toe for a child, round the hood and the driver's door and off toward the yard."),*Clock,Light);
 case EPoi::Garage:
  return FString::Printf(TEXT("At %s%s, at the garage door: small narrow prints close up to the door, as if something stood there a while with its face to the gap, then went off east."),*Clock,Light);
 case EPoi::Fence:
  return FString::Printf(TEXT("At %s%s, along the field fence by the gate: small narrow prints, up and down the wire, stopping at each post."),*Clock,Light);
 default:
  return FString::Printf(TEXT("At %s%s, round the base of %s: small narrow prints in the dust, all the way round, and a few on the concrete of the pedestal."),*Clock,Light,Poi(Where).Words);
 }
}

namespace S47GreyErrandLocal
{
 FS47FreeformSession* Session(US47Main* M){return M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;}
 bool AtSaro(US47Main* M){return M&&M->Web&&M->Web->IsLoaded()&&M->Web->Area()==TEXT("saro");}
 bool DangerNow(US47Main* M,FS47FreeformSession* F)
 {
  if(F->Taken&&F->Taken->Busy())return true;
  if(F->FarmSite&&F->FarmSite->VisitWantsGround())return true;
  if(F->IndoorDread&&(F->IndoorDread->DoorActive()||F->IndoorDread->PeekActive()))return true;
  if(FS47WeekCase::Holds(M)||FS47ScriptPlayer::Busy(M))return true;
  if(F->Happenings&&F->Happenings->BigLive())return true;
  if(F->Director&&F->Director->Busy())return true;
  if(M->HighwayUfo&&M->HighwayUfo->Busy())return true;
  return false;
 }
 double GroundAt(US47Main* M,double X,double Z,double Near)
 {
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47GreyErrandGround),true);
  if(M&&M->Web&&M->Web->GetWorld()&&M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(X,Near+1.5,Z)),S47Three::ToUE(FVector(X,Near-4.,Z)),ECC_Visibility,Q))
   return S47Three::ToThree(Hit.ImpactPoint).Y;
  return Near;
 }
 bool ClearLine(US47Main* M,const FVector& A,const FVector& B)
 {
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47GreyErrandSight),true);if(M->Player)Q.AddIgnoredActor(M->Player);
  if(!M->Web||!M->Web->GetWorld())return false;
  return !M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(A),S47Three::ToUE(B),ECC_Visibility,Q)||FVector::Dist(S47Three::ToThree(Hit.ImpactPoint),B)<.6;
 }

 void HideBodies(FState& St)
 {
  for(auto& B:St.Bodies){if(B->Body.Mesh.IsValid()){FS47RoswellPose Off;Off.bVisible=false;B->Motion.Apply(B->Body,Off,0);}B->Foley.Reset();B->bShown=false;B->bGround=false;}
 }
 // The bodies, once: the small Roswell one as the glimpses wear it. Without it the round runs without them.
 void MakeBodies(US47Main* M,FState& St)
 {
  if(St.bBodiesTried&&St.BuiltFor==M->Web)return;
  St.bBodiesTried=true;St.BuiltFor=M->Web;St.Bodies.Reset();St.Pieces.Reset();
  for(int32 I=0;I<3;++I)
  {
   auto B=MakeUnique<FBody>();
   auto* Root=NewObject<USceneComponent>(M->Web.Get(),*FString::Printf(TEXT("S47GreyErrandRoot%d"),I));
   M->Web->AddInstanceComponent(Root);Root->SetMobility(EComponentMobility::Movable);Root->SetupAttachment(M->Web->GetRootComponent());Root->RegisterComponent();
   B->Root=Root;
   if(!B->Body.Build(M->Web.Get(),Root,FString::Printf(TEXT("S47GreyErrandBody%d"),I),S47KindBody::Roswell)){Root->DestroyComponent();break;}
   St.Bodies.Add(MoveTemp(B));
  }
  if(St.Bodies.IsEmpty())UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: no Roswell body in this build; the round runs without bodies (steps, touches, the trace)"));
 }

 UStaticMeshComponent* Piece(US47Main* M,FState& St,int32 I,const FLinearColor& Color)
 {
  while(St.Pieces.Num()<=I)St.Pieces.Add(nullptr);
  if(UStaticMeshComponent* C=St.Pieces[I].Get())
  {if(auto* Mid=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))Mid->SetVectorParameterValue(TEXT("Color"),Color);return C;}
  auto* Disc=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if(!Disc||!Base||!M->Web)return nullptr;
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web.Get());Mat->SetVectorParameterValue(TEXT("Color"),Color);Mat->SetScalarParameterValue(TEXT("Roughness"),.9f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
  auto* C=NewObject<UStaticMeshComponent>(M->Web.Get(),*FString::Printf(TEXT("S47GreyErrandMark%d"),I));
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(Disc);C->SetMaterial(0,Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();
  St.Pieces[I]=C;return C;
 }

 // GREY-PRINTS-20261114 (Tom: the prints were round black ovals in a straight row, like stickers). A print is a flat card just over the
 // ground in the lit translucent web material, its shape and shading from a small map drawn here once: a narrow sole, a heel, a ball
 // and three long toes, ragged at the edge, the pressed hollow a shade darker than the ground and the sand pushed up in front of the
 // toes a shade lighter (no decal material in the project takes a mask, and the web material's normal is fixed, so the depth is in
 // the shading). The map's rgb is that shade, its alpha the print; the card's Color is the ground's tone.
 constexpr int32 PrintFirst=16; // (St.Pieces: 0..5 the window's smudges, from here the prints)
 constexpr int32 PrintW=48,PrintH=96;
 constexpr double PrintWideM=.10,PrintLongM=.20; // the card; the print itself is about 17 cm by 6
 // PLAY-1126-10 (Tom's playtest: the prints by the pickup read as blurry dark smudges on concrete in shadow): 1 = narrow, crisp, lighter
 // dust-pressed prints in one even trail that can be read in the torch; 0 = as before. The map is drawn once, so a change is seen at the next start.
 TAutoConsoleVariable<int32> CVarGreyClearPrints(TEXT("s47.grey.ClearPrints"),1,
  TEXT("PLAY-1126-10: 1 = the grey errand's footprints are crisp, lighter dust prints, evenly spaced and all facing the way they went, none skipped on concrete. 0 = as before."));
 bool ClearPrints(){return CVarGreyClearPrints.GetValueOnGameThread()!=0;}
 FColor PrintTexel(double U,double V)
 {
  // In metres across (x) and along (y), the toes toward -y.
  const double X=(U-.5)*PrintWideM,Y=(V-.5)*PrintLongM;
  struct FBlob{double Cx,Cy,Rx,Ry,Turn;};
  static const FBlob Blobs[]={{0,.052,.019,.026,0},{.004,.012,.013,.036,.08},{0,-.026,.022,.015,0},{0,-.064,.0075,.021,0},{-.019,-.054,.007,.017,-.38},{.019,-.054,.007,.017,.38}};
  double Sd=1e3;
  for(const FBlob& B:Blobs)
  {
   const double C=FMath::Cos(B.Turn),S=FMath::Sin(B.Turn),Dx=X-B.Cx,Dy=Y-B.Cy,Lx=Dx*C+Dy*S,Ly=-Dx*S+Dy*C;
   const double E=FMath::Sqrt(FMath::Square(Lx/B.Rx)+FMath::Square(Ly/B.Ry));
   const double D=(E-1.)*FMath::Min(B.Rx,B.Ry);
   // a soft union, so the toes run into the ball
   const double K=.006,H=FMath::Clamp(.5+.5*(D-Sd)/K,0.,1.);Sd=FMath::Lerp(D,Sd,H)-K*H*(1.-H);
  }
  // Grit at the edge: a cheap hash per texel, not a clean line.
  const uint32 Hh=uint32(U*7919.)*73856093u^uint32(V*6271.)*19349663u;const double Grit=(double(Hh%1000)/1000.-.5)*(ClearPrints()?.0012:.0028);
  Sd+=Grit;
  const bool bClear=ClearPrints();
  const double In=bClear?1.-FMath::SmoothStep(-.0012,.0012,Sd):1.-FMath::SmoothStep(-.003,.003,Sd);
  // Pushed up just past the toes, where the foot drove the sand forward.
  const double Rim=Y<-.06?FMath::Clamp(1.-FMath::Abs(Sd-.0055)/.0035,0.,1.)*.55:0.;
  // The hollow: darkest at its deepest (the ball and heel), its wall lit on one side and in shade on the other.
  const double Deep=FMath::Clamp(-Sd/.01,0.,1.);
  double Shade=In>0?(bClear?.86-.10*Deep+.08*FMath::Clamp(X/.02,-1.,1.):.78-.16*Deep+.06*FMath::Clamp(X/.02,-1.,1.)):1.;
  Shade=FMath::Lerp(Shade,1.,Rim*(1.-In));
  const double A=FMath::Max(In,Rim);
  const uint8 L=uint8(FMath::Clamp(Shade,0.,1.)*255.);
  return FColor(L,L,L,uint8(FMath::Clamp(A,0.,1.)*255.));
 }
 UTexture2D* PrintMap(FState& St)
 {
  if(UTexture2D* T=St.PrintTex.Get())return T;
  UTexture2D* T=UTexture2D::CreateTransient(PrintW,PrintH,PF_B8G8R8A8);
  if(!T)return nullptr;
  T->SRGB=false;T->Filter=TF_Bilinear;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;
  TArray<FColor> Px;Px.SetNumUninitialized(PrintW*PrintH);
  for(int32 Yp=0;Yp<PrintH;++Yp)for(int32 Xp=0;Xp<PrintW;++Xp)Px[Yp*PrintW+Xp]=PrintTexel((Xp+.5)/PrintW,(Yp+.5)/PrintH);
  void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
  FMemory::Memcpy(Data,Px.GetData(),Px.Num()*sizeof(FColor));
  T->GetPlatformData()->Mips[0].BulkData.Unlock();
  T->UpdateResource();
  St.PrintTex=T;return T;
 }
 UStaticMeshComponent* PrintCard(US47Main* M,FState& St,int32 I)
 {
  const int32 Slot=PrintFirst+I;
  while(St.Pieces.Num()<=Slot)St.Pieces.Add(nullptr);
  if(UStaticMeshComponent* C=St.Pieces[Slot].Get())return C;
  auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"));
  UTexture2D* Map=PrintMap(St);
  if(!Plane||!Base||!Map||!M->Web)return nullptr;
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web.Get());
  Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);Mat->SetScalarParameterValue(TEXT("Roughness"),.95f);Mat->SetScalarParameterValue(TEXT("Specular"),.2f);
  // The map is linear (its rgb a shade, not a colour); the engine plane's u runs along +X, v along +Y.
  Mat->SetScalarParameterValue(TEXT("MapIsLinear"),1);Mat->SetTextureParameterValue(TEXT("MapLinear"),Map);
  Mat->SetScalarParameterValue(TEXT("UseMap"),1);
  Mat->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
  auto* C=NewObject<UStaticMeshComponent>(M->Web.Get(),*FString::Printf(TEXT("S47GreyErrandPrint%d"),I));
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(Plane);C->SetMaterial(0,Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();
  St.Pieces[Slot]=C;return C;
 }
 /** Lays one print: At on the ground (three), Heading the way the foot pointed (three x/z), Long a length scale, Fade its strength. */
 void PutPrint(UStaticMeshComponent* C,const FVector& At,const FVector2D& Heading,double Long,double Fade,const FLinearColor& Ground)
 {
  const FVector Fw=S47Three::DirToUE(FVector(Heading.X,0,Heading.Y)).GetSafeNormal2D();
  // The card's local -Y is the toe: its +Y points back along the heading.
  C->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotationMatrix::MakeFromYZ(-Fw,FVector::UpVector).Rotator());
  C->SetWorldScale3D(FVector(PrintWideM,PrintLongM*Long,1.));
  if(auto* Mid=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))){Mid->SetVectorParameterValue(TEXT("Color"),Ground);Mid->SetScalarParameterValue(TEXT("Opacity"),float(Fade));}
  C->SetVisibility(true);
 }
 void ShowTrace(US47Main* M,FState& St,bool bShow)
 {
  if(!bShow){for(auto& P:St.Pieces)if(auto* C=P.Get())C->SetVisibility(false);St.Trace.bShown=false;return;}
  if(St.Trace.bShown)return;
  FTrace& T=St.Trace;const FPoi Where=SitePoi(T.Where,S03Shift(M));
  if(Where.bWindow)
  {
   // On the glass, a little out from where a line from the window spot meets it.
   double GlassZ=-4.3;
   FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47GreyErrandGlass),true);
   if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(Where.X,1.12,Where.Z)),S47Three::ToUE(FVector(Where.X,1.12,Where.Z+2.5)),ECC_Visibility,Q))GlassZ=S47Three::ToThree(Hit.ImpactPoint).Z;
   for(int32 I=0;I<6;++I)if(auto* C=Piece(M,St,I,FLinearColor(.30f,.29f,.27f)))
   {
    const double X=Where.X-.22+.09*I+(I%2?.02:-.02),Y=1.02+.05*((I*7)%3)+(I==5?.1:0.);
    C->SetWorldLocation(S47Three::ToUE(FVector(X,Y,GlassZ-.008)));C->SetWorldRotation(FRotator(0,0,90));
    C->SetWorldScale3D(I==5?FVector(.09,.11,.002):FVector(.025,.075,.002));C->SetVisibility(true);
   }
   T.Center=FVector(Where.X,1.1,GlassZ);
  }
  else
  {
   // GREY-PRINTS-20261114: prints, from the place off the way they went on: two of them, one behind the other and a little apart, at
   // a short uneven stride that wanders, the feet toed out and turned a little each time, some pressed clear, some half gone where a
   // foot slid or the wind has been at them. In the yard's sand (below the slab, as US47Night::SurfaceAt has it) they hold; on the
   // concrete only a few dusty ones are left, faint.
   const FVector2D From(Where.X,Where.Z),Dir0=T.Away.GetSafeNormal().IsNearlyZero()?FVector2D(1,0):T.Away.GetSafeNormal();
   FRandomStream R(int32(T.Night*7919+int32(T.Where)*131+17));
   const bool bClear=ClearPrints();
   // Clear: lighter dust tones, so a print reads against concrete in shadow instead of a dark blob.
   const FLinearColor Sand=bClear?FLinearColor(.62f,.48f,.35f):FLinearColor(.47f,.34f,.24f),Concrete=bClear?FLinearColor(.80f,.74f,.66f):FLinearColor(.56f,.50f,.43f);
   double Y=M->Player?M->Player->FloorY:0.;double CentreY=Y;
   int32 Used=0;
   const auto Trail=[&](FVector2D P,FVector2D Dir,int32 Steps,double Strength,double Start)
   {
    double Wander=0;
    for(int32 K=0;K<Steps&&Used<(bClear?28:20);++K)
    {
     const bool bLeft=K%2==0;
     Wander=bClear?FMath::Clamp(Wander+R.FRandRange(-.04f,.04f),-.08,.08):FMath::Clamp(Wander+R.FRandRange(-.18f,.18f),-.35,.35);
     const FVector2D Way=Dir.GetRotated(FMath::RadiansToDegrees(Wander));
     P+=Way*(K==0?Start:bClear?R.FRandRange(.40f,.44f):R.FRandRange(.34f,.52f));
     const FVector2D Foot=P+FVector2D(-Way.Y,Way.X)*((bLeft?1.:-1.)*(bClear?R.FRandRange(.065f,.075f):R.FRandRange(.05f,.10f)));
     Y=GroundAt(M,Foot.X,Foot.Y,Y);
     const bool bSand=Y< -.3;
     // On the slab two of three are gone, and what is left is a dusty mark, not a hollow.
     if(!bClear&&!bSand&&R.FRand()<.66f)continue;
     double Fade=bClear?Strength*(bSand?R.FRandRange(.78f,.9f):R.FRandRange(.62f,.74f)):Strength*(bSand?R.FRandRange(.55f,.85f):R.FRandRange(.16f,.26f));
     double Long=bClear?R.FRandRange(.97f,1.03f):R.FRandRange(.88f,1.06f);
     // Some half gone: a slid foot (longer, fainter) or a print half filled in.
     const float Gone=bClear?1.f:R.FRand();
     if(Gone<.22f){Fade*=.45;Long*=R.FRandRange(1.1f,1.3f);}else if(Gone<.36f){Fade*=.3;Long*=.7;}
     const FVector2D Toe=Way.GetRotated((bLeft?-1.:1.)*(bClear?R.FRandRange(9.f,11.f):R.FRandRange(6.f,16.f)));
     if(auto* C=PrintCard(M,St,Used++))PutPrint(C,FVector(Foot.X,Y+.004,Foot.Y),Toe,Long,Fade,bSand?Sand:Concrete);
     if(bSand&&Fade>.4&&!T.bSand){T.bSand=true;T.Sand=FVector(Foot.X,Y,Foot.Y);} // PLASTER-CAST-20261114
    }
   };
   T.bSand=false; // PLASTER-CAST-20261114
   Y=GroundAt(M,From.X,From.Y,Y);CentreY=Y;
   // Clear: one long even trail round the hood to the door and off toward the yard, 16 steps; the old second, wandering trail is left out.
   Trail(From-Dir0*(bClear?1.2:.7),Dir0,bClear?16:12,1.,0.);
   const FVector2D Off(-Dir0.Y,Dir0.X);
   if(!bClear)Trail(From-Dir0*.2+Off*R.FRandRange(.55f,.8f),Dir0.GetRotated(R.FRandRange(-8.f,8.f)),7,.7,R.FRandRange(.2f,.5f));
   for(int32 I=PrintFirst+Used;I<St.Pieces.Num();++I)if(auto* C=St.Pieces[I].Get())C->SetVisibility(false);
   T.Center=FVector(From.X,CentreY,From.Y);
  }
  T.bShown=true;
 }
 // GREY-TRACES-20261115: into the session's list (one a night, the newest kept), and its bFound as it changes
 void KeepTrace(FS47FreeformSession* F,const FTrace& T)
 {
  if(!F)return;
  F->GreyTraces.RemoveAll([&T](const FKeptTrace& K){return K.Night==T.Night;});
  FKeptTrace K;K.Night=T.Night;K.Where=T.Where;K.ClearAt=T.ClearAt;K.bFound=T.bFound;K.Away=T.Away;
  F->GreyTraces.Add(K);
  while(F->GreyTraces.Num()>MaxKeptTraces)F->GreyTraces.RemoveAt(0);
 }
 void LayTrace(US47Main* M,FState& St,EPoi Where,int32 Night,double Clock)
 {
  if(St.bTraceLaid&&St.Trace.Night==Night)return;
  ShowTrace(M,St,false);
  St.Trace=FTrace();St.Trace.Night=Night;St.Trace.Where=Where;St.Trace.ClearAt=NextNoon(Clock);
  // The way on from the place: toward the next stop of the round.
  const FPoi P=SitePoi(Where,S03Shift(M));St.Trace.Away=FVector2D(1,0);
  for(int32 I=0;I<St.Walk.Stops.Num();++I)if(St.Walk.Stops[I].Poi==int32(Where)&&I+1<St.Walk.Stops.Num()){St.Trace.Away=St.Walk.Stops[I+1].At-FVector2D(P.X,P.Z);break;}
  St.bTraceLaid=true;
  KeepTrace(Session(M),St.Trace);
  UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: trace left at %s (night %d), there until %s"),P.Name,Night,*S47Script::PlayerClock(St.Trace.ClearAt));
 }
 // GREY-TRACES-20261115: the session's list is what is kept over a Continue. Each frame: what is gone by the clock leaves the list;
 // a trace drawn here that the list does not have (another save loaded) is taken up; one the list has that is not drawn here (a
 // Continue, or the game started again in this run) is laid again from its row, where it was and as it was, found or not.
 bool SyncKept(US47Main* M,FState& St,FS47FreeformSession& F,double Clock)
 {
  F.GreyTraces.RemoveAll([Clock](const FKeptTrace& K){return !(Clock<K.ClearAt);});
  const FKeptTrace* Now=nullptr;
  for(const FKeptTrace& K:F.GreyTraces)if(!Now||K.Night>Now->Night)Now=&K;
  if(St.bTraceLaid&&(!Now||Now->Night!=St.Trace.Night||Now->Where!=St.Trace.Where))
  {
   ShowTrace(M,St,false);St.Trace=FTrace();St.bTraceLaid=false;
  }
  if(!St.bTraceLaid&&Now)
  {
   St.Trace=FTrace();St.Trace.Night=Now->Night;St.Trace.Where=Now->Where;St.Trace.ClearAt=Now->ClearAt;St.Trace.bFound=Now->bFound;
   St.Trace.Away=Now->Away.IsNearlyZero()?FVector2D(1,0):Now->Away;
   St.bTraceLaid=true;
   UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: trace at %s (night %d) kept from the save, there until %s"),Poi(Now->Where).Name,Now->Night,*S47Script::PlayerClock(Now->ClearAt));
   return true;
  }
  if(St.bTraceLaid&&Now&&Now->bFound)St.Trace.bFound=true;
  return false;
 }

 void Finish(US47Main* M,FState& St,const TCHAR* Why)
 {
  auto* F=Session(M);
  HideBodies(St);
  if(St.bRunning&&M->Rhythm)M->Rhythm->Ended(FName(EventId),St.SeenFor>0);
  St.bRunning=false;St.Act=EAct::Gone;
  // What the player saw of it, once: kept as a find in the notebook, in the small ones' file.
  if(F&&St.SeenFor>=1.5)
  {
   const FString Key=FString::Printf(TEXT("grey_errand_seen_d%d"),St.Plan.Night);
   if(!F->HasFinding(Key))
   {
    F->RecordEvidence(Key,SeenRecord(St.Plan,S47Script::PlayerClock(F->Clock()),FMath::Max(1,St.SeenMax),St.bDrewBack,St.bRan,St.bSeenInside));
    F->TagEvidence(Key,S47Dossier::EKind::Small,S47Dossier::EType::Shape);
   }
  }
  UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: over (%s), %d places reached, seen %.1f s, drew back %d, ran %d"),Why,St.Reached.Num(),St.SeenFor,St.bDrewBack?1:0,St.bRan?1:0);
 }

 // Put away with nothing kept: no find, no rhythm end (a Story night, the session gone, another game).
 void Drop(FState& St,const TCHAR* Why)
 {
  if(St.bRunning)UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: put away (%s)"),Why);
  HideBodies(St);
  for(auto& P:St.Pieces)if(auto* C=P.Get())C->SetVisibility(false);
  St.bRunning=false;St.bStarted=false;St.Act=EAct::Round;St.ActFor=St.BeamHeld=St.SeenFor=0;St.SeenMax=0;St.bDrewBack=St.bRan=St.bSeenInside=false;St.LastDist=-1;
  St.Plan=FPlan();St.Walk=FWalk();St.Reached.Reset();St.Trace=FTrace();St.bTraceLaid=false;
 }

 void Start(US47Main* M,FState& St,FS47FreeformSession* F)
 {
  St.bStarted=true;St.bRunning=true;St.Act=EAct::Round;St.ActFor=0;St.BeamHeld=0;St.SeenFor=0;St.bDrewBack=St.bRan=St.bSeenInside=false;St.LastDist=-1;St.SeenMax=0;St.Reached.Reset();
  St.Walk.Begin(SiteRoute(St.Plan,S03Shift(M)));
  if(M->Rhythm)M->Rhythm->Began(FName(EventId));
  MakeBodies(M,St);
  St.bBodiless=St.Bodies.IsEmpty();
  for(auto& B:St.Bodies){B->Motion.Reset();B->Foley.Reset();B->Travel=0;B->bGround=false;B->LastS=0;}
  FString Names;for(const EPoi E:St.Plan.Pois)Names+=FString(Poi(E).Name)+TEXT(" ");
  UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: begins night %d at %s%s, %d of them from %s: %s(%.0f m), trace at %s"),
   St.Plan.Night,*S47Script::PlayerClock(F->Clock()),St.Plan.bForced?TEXT(" (forced)"):TEXT(""),St.Plan.Count,Nodes[St.Plan.Entry].Id,*Names,St.Walk.Total,Poi(St.Plan.Trace).Name);
 }

 // Not here to be seen: the round goes on without anyone to see it, all at once.
 void RunUnseen(US47Main* M,FState& St,FS47FreeformSession* F)
 {
  for(const EPoi E:St.Plan.Pois)St.Reached.Add(int32(E));
  if(St.Act==EAct::Round)LayTrace(M,St,St.Plan.Trace,St.Plan.Night,F->Clock());
  Finish(M,St,TEXT("nobody at SARO to see it"));
 }

 void StepBodies(US47Main* M,FState& St,double Dt,const FVector& LookFeet,bool bFaceLook,const FS47Cam& Cam,bool bBeam)
 {
  const int32 N=FMath::Min(St.Plan.Count,St.Bodies.Num());
  const bool bRun=St.Act==EAct::Flee;
  const double Speed=St.Act==EAct::Round?WalkMps:St.Act==EAct::Withdraw?WithdrawMps:bRun?FleeMps:0.;
  for(int32 I=0;I<St.Bodies.Num();++I)
  {
   FBody& B=*St.Bodies[I];
   USceneComponent* Root=B.Root.Get();
   if(I>=N||!Root){if(B.bShown){FS47RoswellPose Off;Off.bVisible=false;B.Motion.Apply(B.Body,Off,Dt);B.bShown=false;}continue;}
   double MyS=0;const FVector2D P2=St.Walk.Member(I,&MyS);
   if(!B.bGround){B.GroundY=M->Player?M->Player->FloorY:0.;B.bGround=true;B.LastS=MyS;}
   if((B.Frame++)%3==0)B.GroundY=GroundAt(M,P2.X,P2.Y,B.GroundY);
   const double Moved=FMath::Abs(MyS-B.LastS);B.LastS=MyS;B.Travel+=Moved;
   B.Pos=FVector(P2.X,B.GroundY,P2.Y);
   const FVector2D H=St.Walk.Heading(MyS)*(St.Walk.Dir<0&&St.Act!=EAct::Round?-1.:1.);
   double Yaw=FMath::Atan2(H.X,H.Y);
   // What it looks at: the place it stopped at, the player while it watches.
   FVector Look=St.Walk.bExamining&&St.Walk.AtPoi>=0?SitePoi(EPoi(St.Walk.AtPoi),S03Shift(M)).Look:B.Pos+FVector(H.X,1.,H.Y)*3.;
   if(bFaceLook)Look=LookFeet+FVector(0,1.5,0);
   const bool bStill=Moved<1e-4;
   if(bStill){const FVector To=Look-B.Pos;if(FVector2D(To.X,To.Z).SizeSquared()>.01){const double Want=FMath::Atan2(To.X,To.Z);Yaw=B.Yaw+FMath::UnwindRadians(Want-B.Yaw)*FMath::Min(1.,Dt*3.);}else Yaw=B.Yaw;}
   B.Yaw=FMath::UnwindRadians(Yaw);
   Root->SetWorldLocation(S47Three::ToUE(B.Pos));
   Root->SetWorldRotation(FRotationMatrix::MakeFromX(S47Three::DirToUE(FVector(FMath::Sin(B.Yaw),0,FMath::Cos(B.Yaw)))).Rotator());
   FS47RoswellPose Pose;Pose.bVisible=true;Pose.SpeedMps=Dt>0?Moved/Dt:0.;Pose.DistanceTravelled=B.Travel;
   const FVector Eye=B.Pos+FVector(0,S47Roswell::HeadM,0);
   const double LookYaw=FMath::Atan2(Look.X-B.Pos.X,Look.Z-B.Pos.Z);
   Pose.HeadYaw=-FMath::Clamp(FMath::UnwindRadians(LookYaw-B.Yaw),-.65,.65);
   Pose.HeadPitch=FMath::Clamp(FMath::Atan2(Look.Y-Eye.Y,FVector2D(Look.X-Eye.X,Look.Z-Eye.Z).Size()),-.35,.35);
   const bool bExam=St.Act==EAct::Round&&St.Walk.bExamining;
   const bool bWindow=bExam&&St.Walk.AtPoi>=0&&Pois[St.Walk.AtPoi].bWindow;
   Pose.Mode=Pose.SpeedMps>1.6?ES47RoswellMotion::Run:Pose.SpeedMps>.03?ES47RoswellMotion::Walk:St.Act==EAct::Watch?ES47RoswellMotion::Listen:ES47RoswellMotion::Idle;
   // At a thing: the first bends to it and puts a hand out, the others watch it do so; at a window they stand up to it and look in.
   if(bExam){Pose.Crouch=I==0&&!bWindow?.45:0.;Pose.Act=I==0?(bWindow?ES47Clip::LookAround:ES47Clip::Observe):ES47Clip::Observe;}
   if(St.Act==EAct::Watch)Pose.Act=bBeam?ES47Clip::Afraid:ES47Clip::Observe;
   const FS47RoswellContacts Contact=B.Motion.Apply(B.Body,Pose,Dt);
   FS47RoswellFoley Surface;Surface.Crouch=Pose.Crouch;
   if(B.Frame%3==1)B.bOccluded=!ClearLine(M,Cam.Pos,B.Pos+FVector(0,.1,0));
   Surface.bOccluded=B.bOccluded;
   B.Foley.Step(M->Audio,Contact,Surface);
   B.bShown=true;
  }
 }

 // The pictures (-S47GreyErrandShots=<dir>): a fixed round held at the east window, then the pickup, then the prints by day.
 void Aim(US47Main* M,const FVector& At)
 {
  if(!M->Player)return;
  const FVector D=At-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 }
 void HoldAt(FState& St,EPoi Where)
 {
  for(int32 I=0;I<St.Walk.Stops.Num();++I)if(St.Walk.Stops[I].Poi==int32(Where))
  {St.Walk.S=St.Walk.Cum[I];St.Walk.Next=I+1;St.Walk.bExamining=true;St.Walk.bHold=true;St.Walk.Dwell=1;St.Walk.AtPoi=int32(Where);St.Reached.Add(int32(Where));return;}
 }
 void Snap(FState& St,const TCHAR* Name)
 {
  const FString Path=St.ShotDir/FString(Name)+TEXT(".png");
  FScreenshotRequest::RequestScreenshot(Path,false,false);
  UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand shots: %s"),*Path);
 }
 void StepShots(US47Main* M,FState& St,FS47FreeformSession* F,double Dt)
 {
  if(St.Shot==EShot::Off||St.Shot==EShot::Done||!M->Player||!M->World)return;
  St.ShotT+=Dt;
  const auto To=[&](EShot Next){St.Shot=Next;St.ShotT=0;St.bSnapped=false;};
  // The screenshot is read off a later frame: nothing (the view, the clock, the figures) changes until it has been, a little after.
  const auto SnapThen=[&](double At,const TCHAR* Name){if(St.ShotT>=At&&!St.bSnapped){Snap(St,Name);St.bSnapped=true;}return St.bSnapped&&St.ShotT>=At+.75;};
  switch(St.Shot)
  {
  case EShot::Wait:
   if(St.ShotT<4||!M->Web||!M->Web->IsLoaded())return;
   if(F->Day()<FromDay)F->TestAdvance((FromDay-F->Day())*86400.);
   {const double H=FMath::Fmod(F->Clock(),86400.)/3600.;if(H<21.2)F->TestAdvance((21.2-H)*3600.);}
   if(M->World->bDriving)M->World->StopDriving();
   if(M->Web->Area()!=TEXT("saro"))M->World->Enter(TEXT("saro"));
   To(EShot::Set);return;
  case EShot::Set:
   if(St.ShotT<1.5||!AtSaro(M))return;
   if(St.bRunning)Finish(M,St,TEXT("the pictures' own round"));
   St.Plan=FPlan();St.Plan.Night=FS47FreeformSession::NightOf(F->Clock());St.Plan.bOn=St.Plan.bForced=true;St.Plan.Count=3;
   St.Plan.Entry=FieldEast;St.Plan.Exit=OutEast;St.Plan.Pois={EPoi::AntennaS03,EPoi::Fence,EPoi::WindowEast,EPoi::Car};St.Plan.Trace=EPoi::Car;
   St.bTraceLaid=false;Start(M,St,F);HoldAt(St,EPoi::WindowEast);
   M->Player->Place(.9,-2.3,0);Aim(M,FVector(.9,1.1,-5.7));
   To(EShot::Window);return;
  case EShot::Window:
   M->Player->Place(.9,-2.3,0);Aim(M,FVector(.9,1.1,-5.7));
   if(SnapThen(2.5,TEXT("grey_errand_1_window_inside"))){To(EShot::Apron);M->Player->Place(-3,-15,0);Aim(M,FVector(-.5,.9,-5.7));}
   return;
  case EShot::Apron:
   M->Player->Place(-3,-15,0);Aim(M,FVector(-.5,.9,-5.7));
   if(SnapThen(2.,TEXT("grey_errand_2_windows_apron"))){HoldAt(St,EPoi::Car);LayTrace(M,St,EPoi::Car,St.Plan.Night,F->Clock());To(EShot::Car);}
   return;
  case EShot::Car:
   M->Player->Place(3,17,0);Aim(M,FVector(11.,.8,8.5));
   // (GREY-SHOTS-20261114: the night and the figures at the pickup stay until the picture is read; the morning only after.)
   if(SnapThen(2.5,TEXT("grey_errand_3_pickup_yard")))
   {
    Finish(M,St,TEXT("the pictures"));
    const double H=FMath::Fmod(F->Clock(),86400.)/3600.;F->TestAdvance(((H<9.5?9.5:33.5)-H)*3600.);
    To(EShot::Morning);
   }
   return;
  case EShot::Morning:
   M->Player->Place(13.6,10.6,0);Aim(M,St.Trace.Center);
   if(SnapThen(3.,TEXT("grey_errand_4_prints_morning"))){To(EShot::Leave);UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand shots: done (4 pictures in %s)"),*St.ShotDir);}
   return;
  case EShot::Leave:
   // The last file written (a second more), then out: a picture run is over when its pictures are.
   if(St.ShotT>=1.5){To(EShot::Done);UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand shots: exit"));FPlatformMisc::RequestExitWithStatus(false,0);}
   return;
  default:return;
  }
 }
}

// HORROR-IDEAS-20261106-11: the print's map for SARO's floors (S47SaroMoved), one drawing for both.
static_assert(S47GreyErrand::PrintMapW==S47GreyErrandLocal::PrintW&&S47GreyErrand::PrintMapH==S47GreyErrandLocal::PrintH,"one print map");
static_assert(S47GreyErrand::PrintCardWideM==S47GreyErrandLocal::PrintWideM&&S47GreyErrand::PrintCardLongM==S47GreyErrandLocal::PrintLongM,"one print card");
FColor S47GreyErrand::BarePrintTexel(double U,double V){return S47GreyErrandLocal::PrintTexel(U,V);}

void S47GreyErrand::CastGround(const US47Main* M,TArray<S47Cast::FGround>& Out)
{
 using namespace S47GreyErrandLocal;
 const TUniquePtr<FState>& S=State();
 if(!S||!M||S->Main.Get()!=M||!S->bTraceLaid||!S->Trace.bShown)return;
 const FTrace& T=S->Trace;const FPoi& Where=Poi(T.Where);
 if(Where.bWindow)return;
 S47Cast::FGround G;
 G.Ref=FString::Printf(TEXT("grey_errand_d%d"),T.Night);G.Kind=EventId;G.Place=FString::Printf(TEXT("SARO, by %s"),Where.Words);
 G.TagKey=FString::Printf(TEXT("grey_errand_trace_d%d"),T.Night);G.Who=S47Dossier::EKind::Small;G.Shape=S47Cast::EShape::Small;
 G.At=T.bSand?T.Sand:T.Center;G.Night=T.Night;G.Until=T.ClearAt;G.bHard=!T.bSand;
 Out.Add(G);
}
bool S47GreyErrand::Active(const US47Main* M)
{
 using namespace S47GreyErrandLocal;
 const auto& S=State();return S&&S->Main.Get()==M&&S->bRunning;
}

void S47GreyErrand::PhotoBodies(const US47Main* M,TArray<TPair<FVector,UPrimitiveComponent*>>& Out)
{
 using namespace S47GreyErrandLocal;
 const auto& S=State();if(!S||S->Main.Get()!=M||!S->bRunning)return;
 for(const auto& B:S->Bodies)if(B->bShown&&B->Body.Rendered())Out.Add(TPair<FVector,UPrimitiveComponent*>(B->Pos+FVector(0,S47Roswell::HeadM,0),B->Body.Mesh.Get()));
}

void S47GreyErrand::Update(US47Main* M,double Dt)
{
 using namespace S47GreyErrandLocal;
 FS47FreeformSession* F=Session(M);
 TUniquePtr<FState>& Ptr=State();
 if(Ptr&&Ptr->Main.Get()!=M)Ptr.Reset();
 // No session: nothing of a round is kept (critic 14 Nov: the next game must not inherit one).
 if(!F){if(Ptr){Drop(*Ptr,TEXT("no Freeform session"));Ptr->Seed=0;}return;}
 if(!M->Web||!M->Web->IsLoaded()){if(Ptr&&Ptr->bRunning)HideBodies(*Ptr);return;}
 if(!Ptr){Ptr=MakeUnique<FState>();Ptr->Main=M;}
 FState& St=*Ptr;
 if(!St.bForceRead)
 {
  St.bForceRead=true;
#if !UE_BUILD_SHIPPING
  FParse::Value(FCommandLine::Get(),TEXT("S47GreyErrand="),St.ForceFlag);
  if(FParse::Value(FCommandLine::Get(),TEXT("S47GreyErrandShots="),St.ShotDir)&&!St.ShotDir.IsEmpty()){St.Shot=EShot::Wait;FPaths::NormalizeDirectoryName(St.ShotDir);}
#endif
 }
 // A new game: tonight's round and what was left are its own; the old one is put away, nothing written into the new notebook.
 if(St.Seed!=F->Seed())
 {
  Drop(St,TEXT("a new game"));
  const FString Shots=St.ShotDir;const EShot Shot=St.Shot;const int32 Force=St.ForceFlag;
  Ptr=MakeUnique<FState>();Ptr->Main=M;Ptr->bForceRead=true;Ptr->ShotDir=Shots;Ptr->Shot=Shot;Ptr->ForceFlag=Force;
  Ptr->Seed=F->Seed();
  if(Force>0)
  {
   // The next evening to come at 21:00: tonight's if it is not yet nine, else tomorrow's.
   const double H=FMath::Fmod(F->Clock(),86400.)/3600.;const int32 Night=FS47FreeformSession::NightOf(F->Clock());
   Ptr->ForcedNight=H>=8.&&H<21.?Night:Night+1;
   UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: -S47GreyErrand=1, forced on night %d at 21:00"),Ptr->ForcedNight);
  }
  return;
 }
 if(M->ModalOpen()||F->Held())return;
 StepShots(M,St,F,Dt);
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const double NightHour=NightHourAt(Clock);
 const bool bHere=AtSaro(M);
 // Its night is over (a rest past the morning, or daylight): it ends.
 if(St.bRunning&&!St.Walk.bHold&&ShouldRun(true,false,Night,St.Plan.Night,DayLight(Clock))!=EKeep::Run){Finish(M,St,TEXT("its night is over"));}
 // Being taken: they are not there any more, at once.
 if(St.bRunning&&F->Taken&&F->Taken->Busy()){Finish(M,St,TEXT("being taken"));}
 // GREY-TRACES-20261115: what the save keeps (S47GreyErrand.h)
 SyncKept(M,St,*F,Clock);
 // The trace: there until noon, a find when it is looked at.
 if(St.bTraceLaid)
 {
  if(Clock>=St.Trace.ClearAt){ShowTrace(M,St,false);St.bTraceLaid=false;}
  else
  {
   ShowTrace(M,St,bHere);
   if(bHere&&!St.Trace.bFound&&M->Night&&M->Player)
   {
    const FS47Cam Cam=M->Night->GlimpseIn(true).Cam;
    const FVector To=St.Trace.Center-Cam.Pos;const double D=To.Size();
    const bool bLamp=M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
    const bool bWin=Poi(St.Trace.Where).bWindow;
    if(D<(bWin?3.2:3.6)&&D>.1&&FVector::DotProduct(Cam.Forward,To/D)>.8&&(DayLight(Clock)||bLamp||bWin))
    {
     St.Trace.bFound=true;KeepTrace(F,St.Trace); // GREY-TRACES-20261115
     const FString Key=FString::Printf(TEXT("grey_errand_trace_d%d"),St.Trace.Night);
     if(!F->HasFinding(Key))
     {
      F->RecordEvidence(Key,TraceRecord(St.Trace.Where,S47Script::PlayerClock(Clock),DayLight(Clock)));
      F->TagEvidence(Key,S47Dossier::EKind::Small,S47Dossier::EType::Ground);
      if(M->UI)M->UI->Thought(bWin?TEXT("Smudges on the glass. Low down. Small fingers, spread wide."):TEXT("Prints. Small ones, bare, and too long in the toe."),5.f);
      UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: trace found at %s"),Poi(St.Trace.Where).Name);
     }
    }
   }
  }
 }
 // Tonight's round, drawn once a night.
 if(St.Plan.Night!=Night&&!St.bRunning)
 {
  const auto ChanceOn=[M](int32 Day){return M->Rhythm?M->Rhythm->PerNight(FName(EventId),Chance,Day):Chance;};
  St.Plan=PlanFor(F->Seed(),Night,ChanceOn,St.ForcedNight);St.bStarted=false;
  if(St.Plan.bOn)UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: night %d drawn%s, %d of them from %s at %s"),Night,St.Plan.bForced?TEXT(" (forced)"):TEXT(""),St.Plan.Count,Nodes[St.Plan.Entry].Id,*S47Script::PlayerClock(FMath::Fmod(St.Plan.StartHour,24.)*3600.));
 }
 if(!St.bRunning)
 {
  if(!St.Plan.bOn||St.bStarted||NightHour<St.Plan.StartHour||NightHour>=OverBy||St.Shot!=EShot::Off)return;
  if(!St.Plan.bForced)
  {
   if(!F->RulesLive())return;
   if(F->Happenings&&F->Happenings->BigOwns(Night)){St.bStarted=true;UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: night %d is the big night's; not tonight"),Night);return;}
   if(DangerNow(M,F))return;
   if(M->Rhythm&&!M->Rhythm->Allow(FName(EventId)))return;
  }
  else if(F->Taken&&F->Taken->Busy())return;
  Start(M,St,F);
  if(!bHere){RunUnseen(M,St,F);return;}
 }
 // Under way.
 if(!bHere){if(!St.Walk.bHold)RunUnseen(M,St,F);else HideBodies(St);return;}
 FSense In;In.bPlayerHere=M->Player!=nullptr;
 const FVector Feet=M->Player?FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z):FVector::ZeroVector;
 const FS47Cam Cam=M->Night?M->Night->GlimpseIn(true).Cam:FS47Cam();
 const bool bLampOn=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
 In.bLampOn=bLampOn;In.bDanger=!St.Plan.bForced&&DangerNow(M,F);In.bLate=NightHour>=OverBy;
 bool bBeam=false,bInView=false;int32 Seen=0;
 const int32 N=FMath::Max(1,St.Bodies.IsEmpty()?1:FMath::Min(St.Plan.Count,St.Bodies.Num()));
 for(int32 I=0;I<N;++I)
 {
  const FVector2D P2=St.Walk.Member(I);
  const FVector Eye(P2.X,(I<St.Bodies.Num()&&St.Bodies[I]->bGround?St.Bodies[I]->GroundY:Feet.Y)+S47Roswell::HeadM,P2.Y);
  const double D=FVector::Dist(FVector(Eye.X,Feet.Y,Eye.Z),Feet);
  const bool bClear=D<70&&ClearLine(M,Cam.Pos,Eye);
  if(D<In.Dist){In.Dist=D;In.bClear=bClear;}else if(bClear&&D<In.Dist+3)In.bClear=true;
  const FVector ToBody=Eye-Cam.Pos;const double Reach=ToBody.Size();
  const double Dot=Reach>.1?FVector::DotProduct(Cam.Forward,ToBody/Reach):0.;
  if(bLampOn&&bClear&&Reach<BeamReach&&Dot>.9)bBeam=true;
  const bool bDrawn=St.bBodiless||(I<St.Bodies.Num()&&St.Bodies[I]->Body.Rendered());
  if(bClear&&Dot>.5&&D<70&&bDrawn&&!St.bBodiless){bInView=true;++Seen;}
 }
 In.BeamHeld=St.BeamHeld=bBeam?St.BeamHeld+Dt:FMath::Max(0.,St.BeamHeld-Dt*.5);
 In.Closing=St.LastDist>=0&&Dt>0?FMath::Clamp((St.LastDist-In.Dist)/Dt,-10.,10.):0.;St.LastDist=In.Dist;
 if(St.Walk.bHold){In.bPlayerHere=false;In.BeamHeld=0;In.Closing=0;In.bDanger=false;}
 if(bInView){St.SeenFor+=Dt;St.SeenMax=FMath::Max(St.SeenMax,Seen);if(SiteBlocked(Feet.X,Feet.Z,0.,S03Shift(M)))St.bSeenInside=true;}
 const EAct Was=St.Act;
 St.Act=NextAct(St.Act,In,St.ActFor);
 St.ActFor=St.Act==Was?St.ActFor+Dt:0.;
 if(St.Act!=Was)
 {
  if(St.Act==EAct::Withdraw||St.Act==EAct::Flee){St.Walk.TurnAwayFrom(FVector2D(Feet.X,Feet.Z));St.Walk.bHold=false;}
  St.bDrewBack|=St.Act==EAct::Withdraw&&!In.bDanger&&!In.bLate;St.bRan|=St.Act==EAct::Flee;
  UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: %s, the player %.1f m off%s%s"),St.Act==EAct::Watch?TEXT("they stop and look"):St.Act==EAct::Withdraw?TEXT("they draw back"):TEXT("they run"),In.Dist,bBeam?TEXT(", in the lamp"):TEXT(""),In.bDanger?TEXT(", something else has the night"):TEXT(""));
  // Something dangerous now, and nobody looking: they are simply not there any more.
  if((In.bDanger||In.bLate)&&!bInView){Finish(M,St,In.bDanger?TEXT("something else has the night"):TEXT("past 04:30"));return;}
 }
 bool bOver=false;
 switch(St.Act)
 {
 case EAct::Round:
  if(const int32 At=St.Walk.StepRound(Dt,WalkMps*(.8+.25*FMath::Sin(St.Walk.S*.9)),7.+6.*FS47NightRhythm::Roll(F->Seed(),Night,0x45584d00u+St.Reached.Num()));At>=0)
  {
   St.Reached.Add(At);
   const FPoi P=SitePoi(EPoi(At),S03Shift(M));
   if(M->Audio)
   {
    if(P.bMetal)M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.32f,.Rate=1.15f,.At=P.Look,.When=1.2f});
    else M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.14f,.Rate=1.3f,.At=P.Look,.When=1.4f});
   }
   if(At==int32(St.Plan.Trace))LayTrace(M,St,St.Plan.Trace,St.Plan.Night,Clock);
   UE_LOG(LogS47GreyErrand,Display,TEXT("S47: grey errand: at %s"),P.Name);
  }
  bOver=St.Walk.Ended();
  break;
 case EAct::Watch:break;
 case EAct::Withdraw:bOver=St.Walk.StepAway(Dt,WithdrawMps)||(In.Dist>45&&!bInView);break;
 case EAct::Flee:bOver=St.Walk.StepAway(Dt,FleeMps)||(In.Dist>30&&!bInView);break;
 default:bOver=true;break;
 }
 // Without bodies: their steps on the gravel, now and then, where they would be.
 if(St.bBodiless&&M->Audio&&St.Act!=EAct::Watch&&!St.Walk.bExamining)
 {
  St.StepSound-=Dt;
  if(St.StepSound<=0)
  {
   St.StepSound=St.Act==EAct::Flee?.18:.55+.2*FMath::FRand();
   const FVector2D P2=St.Walk.Member(0);
   M->Audio->Sfx(TEXT("stepGravel2"),FS47Sound{.Gain=.22f,.Rate=1.25f+.1f*FMath::FRand(),.At=FVector(P2.X,Feet.Y,P2.Y)});
  }
 }
 if(bOver){Finish(M,St,St.Act==EAct::Round?TEXT("their round done"):St.Act==EAct::Flee?TEXT("they ran"):TEXT("they drew back"));return;}
 if(!St.bBodiless)StepBodies(M,St,Dt,Feet,St.Act==EAct::Watch,Cam,bBeam);
}

S47J::FObj S47GreyErrand::SaveTraces(const TArray<FKeptTrace>& In)
{
 if(In.IsEmpty())return nullptr;
 const S47J::FObj O=S47J::New();
 TArray<TSharedPtr<FJsonValue>> Rows;
 for(const FKeptTrace& K:In)
 {
  const S47J::FObj R=S47J::New();
  S47J::Set(R,TEXT("night"),K.Night);S47J::Set(R,TEXT("where"),Poi(K.Where).Name);
  S47J::Set(R,TEXT("kind"),K.Kind()==ETraceKind::Smudges?TEXT("smudges"):TEXT("prints"));
  S47J::Set(R,TEXT("until"),K.ClearAt);
  if(K.bFound)S47J::Set(R,TEXT("found"),true);
  S47J::Set(R,TEXT("ax"),K.Away.X);S47J::Set(R,TEXT("az"),K.Away.Y);
  Rows.Add(MakeShared<FJsonValueObject>(R));
 }
 O->SetArrayField(TEXT("list"),Rows);
 return O;
}
TArray<S47GreyErrand::FKeptTrace> S47GreyErrand::LoadTraces(const S47J::FObj& Saved)
{
 TArray<FKeptTrace> Out;
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("list")))
 {
  const TSharedPtr<FJsonObject>* RowPtr=nullptr;
  if(!V.IsValid()||!V->TryGetObject(RowPtr)||!RowPtr)continue;
  const S47J::FObj& R=*RowPtr;
  const FString Where=S47J::Str(R,TEXT("where")),Kind=S47J::Str(R,TEXT("kind"));
  int32 Found=-1;
  for(int32 I=0;I<int32(EPoi::Num);++I)if(Where==Poi(EPoi(I)).Name){Found=I;break;}
  if(Found<0)continue;
  FKeptTrace K;K.Where=EPoi(Found);
  if(Kind!=(K.Kind()==ETraceKind::Smudges?TEXT("smudges"):TEXT("prints")))continue;
  K.Night=S47J::Int(R,TEXT("night"));K.ClearAt=S47J::Num(R,TEXT("until"));K.bFound=S47J::Bool(R,TEXT("found"));
  K.Away=FVector2D(S47J::Num(R,TEXT("ax"),1),S47J::Num(R,TEXT("az"),0));
  if(K.Night<1||!FMath::IsFinite(K.ClearAt)||K.ClearAt<=0||!FMath::IsFinite(K.Away.X)||!FMath::IsFinite(K.Away.Y))continue;
  if(K.Away.IsNearlyZero())K.Away=FVector2D(1,0);
  Out.Add(K);
  if(Out.Num()>=MaxKeptTraces)break;
 }
 return Out;
}

bool S47GreyErrand::SelfTest(TArray<FString>& Lines)
{
 using namespace S47GreyErrandLocal;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s grey errand: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 const auto Flat=[](int32){return Chance;};
 // The file's own row: an observation on the night system, from day 2, 21:00 to 04:30, about one night in five, a pause of two to
 // four nights; never a danger, so it never takes the night's one dangerous meeting (FS47Rhythm::Began takes it from presence up).
 {
  FS47Rhythm R(nullptr);R.UseEmbedded();
  const FS47RhythmEvent* E=R.Data().Find(FName(EventId));
  Check(E&&E->System==TEXT("night")&&E->Level==ES47RhythmLevel::Observation&&E->FromDay==FromDay&&E->Hours==ES47RhythmHours::Window&&FMath::IsNearlyEqual(E->From,21.)&&FMath::IsNearlyEqual(E->To,4.5)
   &&FMath::IsNearlyEqual(E->PerNight,double(Chance),1e-6)&&E->CoolMin==CoolMin&&E->CoolMax==CoolMax&&!E->bEarly&&E->bGround,
   TEXT("director.json: grey_errand an observation from day 2, 21:00 to 04:30, 0.2 a night, a pause of 2 to 4 nights, not a danger"));
 }
 // The draw: never the first night; about one night in five or six with the pauses; never two within the pause; the seed's.
 {
  int32 On=0,All=0;bool bFirst=true,bPause=true,bSame=true;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   int32 Last=-100;
   bFirst&=!DrawnOn(Seed,1,Flat)&&!PlanFor(Seed,1,Flat).bOn;
   for(int32 Night=2;Night<=30;++Night)
   {
    const bool bOn=DrawnOn(Seed,Night,Flat);++All;
    if(bOn){++On;if(Last>0)bPause&=Night-Last>=CoolMin&&Night-Last>=FS47Rhythm::CoolDays(EventId,Last,CoolMin,CoolMax);Last=Night;}
    bSame&=bOn==DrawnOn(Seed,Night,Flat);
   }
  }
  const double Share=double(On)/All;
  Check(bFirst&&Share>.1&&Share<.22,FString::Printf(TEXT("from the second night, %.0f%% of nights (0.2 a night less the pauses)"),Share*100));
  Check(bPause&&bSame,TEXT("two to four nights' pause after a round, and the same nights for the same seed"));
  const auto None=[](int32){return 0.f;};
  bool bNone=true;for(int32 Night=1;Night<=30;++Night)bNone&=!DrawnOn(9,Night,None);
  Check(bNone,TEXT("a chance of nothing (the curve's first week at zero) brings none"));
 }
 // The hours: from 21:00 to 03:30, over by 04:30; -S47GreyErrand=1 at 21:00 that night, whatever the dice and the day.
 {
  bool bHours=true,bForced=true;
  for(int32 Seed=1;Seed<=40;++Seed)for(int32 Night=2;Night<=30;++Night)
  {
   const FPlan P=PlanFor(Seed,Night,Flat);bHours&=P.StartHour>=StartFrom&&P.StartHour<=StartTo&&P.StartHour+1.<=OverBy;
   const FPlan Fo=PlanFor(Seed,Night,[](int32){return 0.f;},Night);bForced&=Fo.bOn&&Fo.bForced&&Fo.StartHour==StartFrom;
  }
  bForced&=PlanFor(3,1,Flat,1).bOn&&!PlanFor(3,5,[](int32){return 0.f;},6).bOn;
  Check(bHours,TEXT("it starts between 21:00 and 03:30 and is over by 04:30"));
  Check(bForced,TEXT("-S47GreyErrand=1 brings it at 21:00 on its night, and only then"));
 }
 // The way: on SARO's ground, never through a building, a parked car or an antenna's base, across the field's fence only at the
 // gate; three to five places with an antenna and something at the buildings; one to three of them; the trace at a place reached.
 {
  bool bSite=true,bClear=true,bGate=true,bPlaces=true,bCount=true,bTrace=true,bEnds=true;FString Bad;
  int32 Seen[int32(EPoi::Num)]={0};
  for(int32 Seed=1;Seed<=60;++Seed)for(int32 Night=2;Night<=30;++Night)
  {
   const FPlan P=PlanFor(Seed,Night,Flat,Night);
   const TArray<FStop> R=Route(P);
   bCount&=P.Count>=1&&P.Count<=3;
   bPlaces&=P.Pois.Num()>=3&&P.Pois.Num()<=5&&(P.Pois.Contains(EPoi::AntennaS02)||P.Pois.Contains(EPoi::AntennaS03))
    &&(P.Pois.Contains(EPoi::WindowWest)||P.Pois.Contains(EPoi::WindowEast)||P.Pois.Contains(EPoi::Car)||P.Pois.Contains(EPoi::Garage));
   bTrace&=P.Pois.Contains(P.Trace);
   for(const EPoi E:P.Pois)++Seen[int32(E)];
   int32 Stopped=0;for(const FStop& S:R)Stopped+=S.Poi>=0;
   bPlaces&=Stopped==P.Pois.Num();
   bEnds&=R.Num()>=2&&(R[0].At.X<-50||R[0].At.X>50)&&(R.Last().At.X<-50||R.Last().At.X>50);
   for(int32 I=0;I<R.Num();++I)
   {
    bSite&=OnSite(R[I].At.X,R[I].At.Y);
    if(I==0)continue;
    const FVector2D A=R[I-1].At,B=R[I].At;
    for(int32 K=0;K<=200;++K){const FVector2D Q=FMath::Lerp(A,B,K/200.);if(InBuilding(Q.X,Q.Y,.3)){bClear=false;Bad=FString::Printf(TEXT(" (%.1f,%.1f)"),Q.X,Q.Y);break;}}
    if((A.Y-FenceZ)*(B.Y-FenceZ)<0){const double X=A.X+(B.X-A.X)*(FenceZ-A.Y)/(B.Y-A.Y);bGate&=X>GateX0&&X<GateX1;}
   }
  }
  bool bEach=true;for(const int32 C:Seen)bEach&=C>0;
  Check(bSite&&bEnds,TEXT("the round comes in off the field and goes out again, all on SARO's ground"));
  Check(bClear,TEXT("no lane goes through a building, a parked car or an antenna's base")+Bad);
  const FPoi Shifted=SitePoi(EPoi::AntennaS03,.1);
  FPlan Visit;Visit.Entry=FieldEast;Visit.Exit=OutEast;Visit.Pois={EPoi::AntennaS03,EPoi::Fence};
  const TArray<FStop> ShiftRoute=SiteRoute(Visit,.1);
  bool Found=false,Clear=true;
  for(int32 I=1;I<ShiftRoute.Num();++I)
  {
   const FStop& At=ShiftRoute[I];
   if(At.Poi==int32(EPoi::AntennaS03))Found=At.At.Equals(FVector2D(9.5,-36.4),.0001);
   for(int32 K=0;K<=200;++K)
   {
    const FVector2D Q=FMath::Lerp(ShiftRoute[I-1].At,At.At,K/200.);
    if(SiteBlocked(Q.X,Q.Y,.3,.1))Clear=false;
   }
  }
  Check(Found&&Clear&&!SiteBlocked(12.7,-42.,0.,0.)&&!SiteBlocked(9.5,-38.8,0.,0.)
    &&FMath::Abs(Shifted.Z+36.4)<.0001&&Shifted.Look.Equals(FVector(9.5,2.,-41.9),.0001)
    &&SiteBlocked(9.5,-45.15,0.,0.)&&!SiteBlocked(9.5,-45.15,0.,.1)
    &&!SiteBlocked(9.5,-38.75,0.,0.)&&SiteBlocked(9.5,-38.75,0.,.1)
    &&SitePoi(EPoi::AntennaS02,.1).Look.Equals(FVector(-16,2.,-52),.0001),
    TEXT("S-03 offset moves route stop, look target and open box edges without moving S-02"));
  Check(bGate,TEXT("the field's fence is crossed only at the gate"));
  Check(bPlaces&&bCount&&bEach,TEXT("three to five places (an antenna and something at the buildings), each place in some round, one to three of them"));
  Check(bTrace,TEXT("what is left behind is at a place in the round"));
  bool bOutside=true;for(const FPoi& P:Pois)bOutside&=!InBuilding(P.X,P.Z,.3)&&OnSite(P.X,P.Z);
  Check(bOutside,TEXT("every place they stand at is outside, on SARO's ground"));
 }
 // The walk: it stops at each place in turn and comes to its end, with nobody watching and no body to draw.
 {
  bool bAll=true,bTime=true;
  for(int32 Seed=1;Seed<=30;++Seed)
  {
   const FPlan P=PlanFor(Seed,5,Flat,5);FWalk W;W.Begin(Route(P));
   TArray<int32> Got;double T=0;
   while(!W.Ended()&&T<3600){const int32 At=W.StepRound(.1,WalkMps,9.);if(At>=0)Got.Add(At);T+=.1;}
   TArray<int32> Want;for(const EPoi E:P.Pois)Want.Add(int32(E));
   bAll&=Got==Want;bTime&=T<900;
  }
  Check(bAll&&bTime,TEXT("the round stops at each place in order and is done in under a quarter of an hour of play"));
 }
 // The player: seen in a lamp or nearer than 12 m they stop and look, then draw back; a lamp held on them, the player running at
 // them or within 5 m, and they run; never anything else (no contact, no taking: there is no such act).
 {
  FSense Far;Far.bPlayerHere=true;Far.Dist=40;Far.bClear=true;
  FSense Near=Far;Near.Dist=10;
  FSense Lamp=Far;Lamp.Dist=24;Lamp.bLampOn=true;
  FSense Held=Lamp;Held.BeamHeld=4.5;
  FSense Chase=Far;Chase.Dist=13;Chase.Closing=4;
  FSense Close=Far;Close.Dist=3;
  FSense Wall=Near;Wall.bClear=false;
  FSense Danger=Far;Danger.bDanger=true;
  Check(NextAct(EAct::Round,Far,0)==EAct::Round&&NextAct(EAct::Round,Wall,0)==EAct::Round,TEXT("40 m off, or behind a wall, they go on with their round"));
  Check(NextAct(EAct::Round,Near,0)==EAct::Watch&&NextAct(EAct::Round,Lamp,0)==EAct::Watch&&NextAct(EAct::Watch,Near,1)==EAct::Watch&&NextAct(EAct::Watch,Near,2.5)==EAct::Withdraw,
   TEXT("seen within 12 m or in a lamp, they stop and look, then draw back"));
  Check(NextAct(EAct::Round,Held,0)==EAct::Flee&&NextAct(EAct::Withdraw,Chase,0)==EAct::Flee&&NextAct(EAct::Round,Close,0)==EAct::Flee,TEXT("a lamp held on them, the player running at them or within 5 m: they run"));
  Check(NextAct(EAct::Round,Danger,0)==EAct::Withdraw&&NextAct(EAct::Flee,Danger,0)==EAct::Flee,TEXT("anything dangerous begins and they go"));
  bool bOnly=true;
  for(const EAct A:{EAct::Round,EAct::Watch,EAct::Withdraw,EAct::Flee})for(const FSense& S:{Far,Near,Lamp,Held,Chase,Close,Wall,Danger})for(const double T:{0.,1.,3.,10.})
  {const EAct Nx=NextAct(A,S,T);bOnly&=Nx==EAct::Round||Nx==EAct::Watch||Nx==EAct::Withdraw||Nx==EAct::Flee||Nx==EAct::Gone;bOnly&=!(A!=EAct::Round&&Nx==EAct::Round);}
  Check(bOnly,TEXT("once they have drawn back or run they never come back on, and nothing they do is a meeting"));
 }
 // Critic 14 Nov: no round without a session or into another game (put away, nothing kept); its night over by
 // the clock or by daylight (a rest from the small hours to noon), it ends; tonight, in the dark, it runs.
 Check(ShouldRun(false,false,5,5,false)==EKeep::Drop&&ShouldRun(true,true,5,5,false)==EKeep::Drop
  &&ShouldRun(true,false,6,5,false)==EKeep::End&&ShouldRun(true,false,5,5,true)==EKeep::End&&ShouldRun(true,false,5,5,false)==EKeep::Run,
  TEXT("no session or a new game puts it away; another night or daylight ends it; only its own dark night runs it"));
 {
  FSense Inside;Inside.bPlayerHere=true;Inside.Dist=3;Inside.bClear=false;
  Check(NextAct(EAct::Round,Inside,0)==EAct::Round,TEXT("3 m off behind the control room's wall and glass, they do not run"));
 }
 // The row in Content/Director/director.json is the embedded one (S47RhythmDefaults.inl), field for field.
 {
  FS47Rhythm Emb(nullptr);Emb.UseEmbedded();
  FString Text;FS47RhythmData D;FString Why;
  // (as big night and the week case do: compared only when the file is beside this build; one that is there and does not parse fails)
  const bool bThere=FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Director/director.json")));
  const bool bFile=bThere&&FS47Rhythm::Parse(Text,D,Why);
  const FS47RhythmEvent* A=Emb.Data().Find(FName(EventId));const FS47RhythmEvent* B=bFile?D.Find(FName(EventId)):nullptr;
  if(!bThere)Check(A!=nullptr,TEXT("no director.json beside this build to read: the embedded rhythm has grey_errand"));
  else Check(A&&B&&A->System==B->System&&A->Level==B->Level&&A->Tier==B->Tier&&A->FromDay==B->FromDay&&A->From==B->From&&A->To==B->To&&A->PerNight==B->PerNight
   &&A->DrawFrom==B->DrawFrom&&A->DrawTo==B->DrawTo&&A->CoolMin==B->CoolMin&&A->CoolMax==B->CoolMax&&A->bEnforce==B->bEnforce&&A->bGround==B->bGround,
   TEXT("director.json's grey_errand is the embedded one"));
 }
 // Drawing back goes away from the player along the way they came or the way on.
 {
  FPlan P=PlanFor(7,4,Flat,4);FWalk W;W.Begin(Route(P));W.S=W.Total*.5;
  const FVector2D Here=W.At(W.S);const FVector2D Player=W.At(W.S+6);
  W.TurnAwayFrom(Player);const double Before=FVector2D::Distance(Here,Player);
  for(int32 I=0;I<30;++I)W.StepAway(.1,WithdrawMps);
  Check(W.Dir<0&&FVector2D::Distance(W.At(W.S),Player)>Before,TEXT("drawing back, they go the other way from the player"));
 }
 // Without the model: no bodies, the round runs on (Update: steps and touches by sound, the trace); a body that cannot be built
 // without a world says so instead of failing.
 {
  FS47TripoCreature Body;
  Check(!Body.Build(nullptr,nullptr,TEXT("S47GreyErrandTest"),S47KindBody::Roswell)&&!Body.Ready(),TEXT("without a world or the model no body is made, and nothing is drawn"));
 }
 {
  const FPlan P=PlanFor(11,6,Flat,6);
  const FString A=SeenRecord(P,TEXT("11:40 PM"),2,true,false,true),B=TraceRecord(EPoi::Car,TEXT("9:10 AM"),true),C=TraceRecord(EPoi::WindowEast,TEXT("1:15 AM"),false);
  Check(A.Contains(TEXT("two small grey"))&&A.Contains(TEXT("control room window"))&&A.Contains(TEXT("back the way"))&&B.Contains(TEXT("pickup"))&&C.Contains(TEXT("by the lamp"))&&C.Contains(TEXT("glass")),
   TEXT("the records say what was seen, from where, and what they left"));
 }
 // GREY-PRINTS-20261114: the print's map is a narrow three-toed foot, ragged and shaded, not a dark oval.
 {
  const auto At=[](double X,double Y){return PrintTexel(X/PrintWideM+.5,Y/PrintLongM+.5);}; // metres across and along, toes at -y
  const FColor Heel=At(0,.052),Mid=At(0,-.064),LeftToe=At(-.021,-.058),Between=At(-.010,-.075),Off=At(.042,.0);
  FColor Ahead(0,0,0,0);for(int32 K=0;K<15;++K){const FColor C=At(0,-.085-K*.001);if(C.A>Ahead.A)Ahead=C;}
  const FColor Ball=At(0,-.026);
  Check(Heel.A>200&&Mid.A>200&&LeftToe.A>200&&Between.A<120&&Off.A<10&&Heel.R<230&&Heel.R>120&&Ball.R<=Heel.R+40,
   FString::Printf(TEXT("a print: heel %d, toes %d and %d, none between them (%d) or off the side (%d), a hollow a shade dark (%d), not black"),Heel.A,Mid.A,LeftToe.A,Between.A,Off.A,Heel.R));
  Check(Ahead.A>20&&Ahead.R>Heel.R,FString::Printf(TEXT("sand pushed up ahead of the toes, lighter than the hollow (alpha %d, shade %d)"),Ahead.A,Ahead.R));
 }
 // GREY-TRACES-20261115: what they left survives a Continue (the session's save), an older save has none, and it is laid again
 {
  const double Night3=2*86400.;
  FS47FreeformSession S(nullptr);S.Begin(nullptr);
  FKeptTrace A;A.Night=3;A.Where=EPoi::Car;A.ClearAt=Night3+86400.+12*3600.;A.bFound=true;A.Away=FVector2D(.6,-.8);
  FKeptTrace B;B.Night=2;B.Where=EPoi::WindowEast;B.ClearAt=Night3+12*3600.;
  S.GreyTraces={B,A};
  const FString Text=S47J::Write(S.Save());
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(Text));
  FS47FreeformSession Fresh(nullptr);Fresh.Begin(nullptr);
  const bool bBack=Back.GreyTraces.Num()==2&&Back.GreyTraces[1].Where==EPoi::Car&&Back.GreyTraces[1].Night==3&&Back.GreyTraces[1].bFound
   &&FMath::IsNearlyEqual(Back.GreyTraces[1].ClearAt,A.ClearAt)&&Back.GreyTraces[1].Away.Equals(A.Away,1e-6)
   &&Back.GreyTraces[0].Kind()==ETraceKind::Smudges&&!Back.GreyTraces[0].bFound&&Text.Contains(TEXT("\"smudges\""))&&Text.Contains(TEXT("\"prints\""));
  const bool bOld=Fresh.GreyTraces.IsEmpty()&&!Fresh.Save()->HasField(TEXT("greyTraces"));
  // an older save with no key reads as before (none), and a row that says smudges by the pickup is not read
  S47J::FObj Old=S47J::Read(Text);Old->RemoveField(TEXT("greyTraces"));
  FS47FreeformSession FromOld(nullptr);FromOld.Begin(Old);
  const S47J::FObj Bad=SaveTraces({A});
  TSharedPtr<FJsonObject> BadRow=Bad->GetArrayField(TEXT("list"))[0]->AsObject();BadRow->SetStringField(TEXT("kind"),TEXT("smudges"));
  Check(bBack&&bOld&&FromOld.GreyTraces.IsEmpty()&&LoadTraces(Bad).IsEmpty()&&LoadTraces(nullptr).IsEmpty()&&SaveTraces({})==nullptr,
   TEXT("the traces left (place, night, until when, found, the way on, prints or smudges) survive a Continue; an older save without them reads as before"));
  // Laid again after the Continue: the newest that is not gone yet, as it was; at noon it goes from the list; another save's trace is put away
  FState St;St.Seed=1;
  const double Morning=Night3+86400.+9*3600.;
  const bool bLaid=SyncKept(nullptr,St,Back,Morning)&&St.bTraceLaid&&St.Trace.Where==EPoi::Car&&St.Trace.Night==3&&St.Trace.bFound&&St.Trace.Away.Equals(A.Away,1e-6)
   &&Back.GreyTraces.Num()==1&&!SyncKept(nullptr,St,Back,Morning)&&St.bTraceLaid;
  const bool bNoon=!SyncKept(nullptr,St,Back,A.ClearAt)&&Back.GreyTraces.IsEmpty()&&!St.bTraceLaid;
  FState St2;St2.bTraceLaid=true;St2.Trace.Night=5;St2.Trace.Where=EPoi::Garage;
  const bool bOther=!SyncKept(nullptr,St2,Fresh,Night3)&&!St2.bTraceLaid;
  Check(bLaid&&bNoon&&bOther,TEXT("after a Continue the trace is laid again where it was (found or not) until noon, and another save's is put away"));
  S.Stop();Back.Stop();Fresh.Stop();FromOld.Stop();
 }
 return OK;
}
