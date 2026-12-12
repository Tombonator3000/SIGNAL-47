// UFO-TROPES-20261203: nine film tropes as original 1986 takes, each behind its own switch, the Hive's to call (see the header).
#include "S47UfoTropes.h"
#include "S47Body.h" // N-91 (s47.body.Budget)
#include "S47Aftermath.h" // COMPASS-BACK-20261205 (N-89)
#include "S47Cryptid.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Crosstalk.h"
#include "S47DreadPrinter.h" // STUDY-20261205: a place's name as the player knows it
#include "S47HiveAuthor.h" // STUDY-20261205: where the player was on an hour (N-43's ring)
#include "S47Thoughts.h" // STUDY-20261205: the one thought at the binder
#include "S47Dread30.h"
#include "S47EventPlaces.h"
#include "S47FieldQuestions.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Hive.h"
#include "S47HiveMark.h"
#include "S47NightTally.h"
#include "S47HiveMarkWorld.h"
#include "S47Legs.h"
#include "S47NightLog.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47Geo.h"
#include "S47OpenLand.h"
#include "S47PaleBody.h"
#include "S47PaleMotion.h"
#include "S47Places.h"
#include "S47Radio.h"
#include "S47RoadTerrain.h"
#include "S47Rumble.h"
#include "S47StrangeLight.h"
#include "S47StrikeField.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47TripoCreature.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "S47World.h"
#include "SS47FieldMap.h"
#include "S47CraftBody.h" // UFO-BODIES-20261203

DEFINE_LOG_CATEGORY_STATIC(LogS47UfoTropes, Log, All);

namespace S47UfoTropesLocal
{
 using namespace S47UfoTropes;
 TAutoConsoleVariable<int32> CvPacer(TEXT("s47.ufo.Pacer"),1,TEXT("UFO-TROPES-20261203 (#3): 1 (default) on the road at night two or three lights keep pace with the truck, on the lure place's side, sliding ahead when the truck turns toward it; far in weeks 1-2, near from week 3 (night 5+, 22:00+); they drop below the ground line at the end. 0: never."));
 TAutoConsoleVariable<int32> CvRadio(TEXT("s47.ufo.RadioSweep"),1,TEXT("UFO-TROPES-20261203 (#4): 1 (default) from night 5, driving with a signal on the air, the truck radio comes on by itself, runs the dial and stops between stations on the carrier's beat, the dial's place the bearing. 0: never."));
 TAutoConsoleVariable<int32> CvDevices(TEXT("s47.ufo.DevicesPoint"),1,TEXT("UFO-TROPES-20261203 (#5): 1 (default) on a night whose act has a bearing, the woken devices point at it (the diner's cabinet, the set in OPS, the radio's dial). 0: as before."));
 TAutoConsoleVariable<int32> CvCompass(TEXT("s47.ufo.Compass"),1,TEXT("UFO-TROPES-20261203 (#7): 1 (default) the compass is a real Omen channel: the dash compass and the magnetometer's needle swing toward what is really out there. 0: as before."));
 TAutoConsoleVariable<int32> CvDogs(TEXT("s47.ufo.DogWave"),1,TEXT("UFO-TROPES-20261203 (#8): 1 (default) in Caliche or at the farms the dogs bark one yard after another in a wave going away toward tonight's act. 0: never."));
 TAutoConsoleVariable<int32> CvShadow(TEXT("s47.ufo.ShadowPass"),1,TEXT("UFO-TROPES-20261203 (#9): 1 (default) a lure caught and not followed: later that night a wide dark band passes slowly over the ground, the crickets silent under it (ground only, never the sky or the fog). 0: never."));
 TAutoConsoleVariable<int32> CvOdo(TEXT("s47.ufo.OdoMiles"),1,TEXT("UFO-TROPES-20261203 (#11): 1 (default) after a taking the odometer has miles nobody drove and a pencil line goes on the map to where the player came to. 0: as before."));
 TAutoConsoleVariable<int32> CvSleep(TEXT("s47.ufo.SleepVisit"),1,TEXT("UFO-TROPES-20261203 (#12): 1 (default) week 4, once a game, when the Hive has learned the player ignores its lures: lying down at SARO, the view will not turn, a figure in the doorway with light behind it, a hum; then morning. No taking. 0: never."));
 TAutoConsoleVariable<int32> CvRetrace(TEXT("s47.ufo.Retrace"),1,TEXT("RETRACE-20261205 (N-68): 1 (default) from night 15, the night after 20+ minutes of night driving, one low light drives yesterday's route between 21:30 and 00:30 and stands a quarter as long where the player stood longest (3 min+), always 300 m+ off; that stop is tonight's lure place. Week 3 once, week 4 every other night. 0: no route kept, no light."));
 // STUDY-20261205 (N-74, RANKING-8): one log of being studied and one gate; and the operator's file in the binder
 TAutoConsoleVariable<int32> CvOneGate(TEXT("s47.study.OneGate"),1,TEXT("STUDY-20261205 (N-74a): 1 (default) one log of the times the player was studied (the night sheet's light N-69, the route N-68, the pencil read N-67, the printed notes N-65, the stones N-70, the film N-66, the OPS bearing N-43, the light that logged the player N-58), saved, and one gate: N-65, N-66, N-67 and N-70's stones ask whether the night has had one and take it when they happen (N-68 and N-69 already did; N-43 and N-58 are logged only). 0: nothing logged, each of them as it was merged."));
 TAutoConsoleVariable<int32> CvYouFile(TEXT("s47.dossier.YouFile"),1,TEXT("STUDY-20261205 (N-74b): 1 (default) from night 15 the first return to SARO after 20 game minutes and a mile away, from 22:00, with three entries from two nights in the study log: the records binder has UNKNOWN 0, a file typed in the player's own format whose case is the player (stage by the player's own rule; never named, filed or counted); new in INDEX until read, then one thought. 0: no such file."));
 TAutoConsoleVariable<int32> CvBack(TEXT("s47.ufo.CompassBack"),1,TEXT("COMPASS-BACK-20261205 (N-89): 1 (default) the three nights after a taking, when nothing real pulls the compass, the dash compass and the magnetometer's needle lean slowly (over 25 s, .3 of the way, 54 degrees at most, 2.5 degrees of sway) toward where the player was taken from, within 3 km. A real pull always goes first. No text. 0: as before."));
 TAutoConsoleVariable<int32> CvAnswer(TEXT("s47.ufo.AnswerBearing"),1,TEXT("UFO-TROPES-20261203 (#1): 1 (default) the receiver's answer plays the player's own sounds from out on the land tonight, pencils a line toward where, and leaves marks waiting there. 0: as before."));

 IConsoleVariable* Cv(EKind K)
 {
  switch(K)
  {
  case EKind::Pacer:return CvPacer.AsVariable();
  case EKind::RadioSweep:return CvRadio.AsVariable();
  case EKind::DevicesPoint:return CvDevices.AsVariable();
  case EKind::Compass:return CvCompass.AsVariable();
  case EKind::DogWave:return CvDogs.AsVariable();
  case EKind::ShadowPass:return CvShadow.AsVariable();
  case EKind::OdoMiles:return CvOdo.AsVariable();
  case EKind::SleepVisit:return CvSleep.AsVariable();
  case EKind::AnswerBearing:return CvAnswer.AsVariable();
  default:return nullptr;
  }
 }
 uint32 Mix(uint32 V){V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);}
 double Wrap180(double D){D=FMath::Fmod(D+180.,360.);if(D<0)D+=360.;return D-180.;}
 double Wrap360(double D){D=FMath::Fmod(D,360.);return D<0?D+360.:D;}
 FVector2D WayVec(double Deg){const double R=FMath::DegreesToRadians(Deg);return FVector2D(FMath::Sin(R),-FMath::Cos(R));} // road-local: z runs south
 bool EventKind(EKind K){return K==EKind::Pacer||K==EKind::RadioSweep||K==EKind::DogWave||K==EKind::ShadowPass;}
 int32 KeyOf(EKind K,int32 Night){return Night*16+int32(K);}

 // ---- what the Hive said, and what came of it (the session's) ----
 struct FHiveBook
 {
  TMap<int32,int32> Says;TMap<int32,FVector2D> Lure;TSet<int32> ShownSet;TMap<int32,FVector2D> Wake;
  struct FAns{FVector2D At=FVector2D::ZeroVector;FString Id;};TMap<int32,FAns> Answer;
  TSet<int32> Soon; // HiveStart: not waiting for the start hour
  int32 Seed=0;
 };
 // the book is the game's: a new game (another seed, S47Hive::GameSeed) starts it clean
 FHiveBook& Book(){static FHiveBook B;const int32 Now=S47Hive::GameSeed();if(B.Seed!=Now){B=FHiveBook();B.Seed=Now;}return B;}

 // ---- the live state ----
 struct FPacer
 {
  bool bOn=false,bNear=false,bDrop=false,bLured=false;double Age=0,Len=100,DropAge=0,Stopped=0,LastNoteAt=0;int32 N=2,Side=1,Seed=0;
  FVector Lights[4];FVector Vel=FVector::ZeroVector,LastAt=FVector::ZeroVector,Fwd=FVector(0,0,-1);bool bHaveLast=false;
  TSharedPtr<FS47StrangeLights> Rig;bool bRig=false;TSharedPtr<FS47StrangeSound> Hum;
  TSharedPtr<FS47StrangeLights> Rig4;bool bRig4=false; // HIVE-MARK2-20261203: the fourth light's own rig, built only when the mark wants it
  TSharedPtr<FS47CraftBody> Body; // UFO-BODIES-20261203 (s47.craft.Bodies): one dark body under the two or three lights, made on its first frame
  double EndDeg=0,PostIn=0;FString Area;
  S47HiveMark::FMark Mk;bool bMk=false; // HIVE-MARK2-20261203 (2.4 H): the fourth light, by the week
 };
 struct FRadio{bool bOn=false,bKeyed=false;double Age=0,StopKHz=900;ES47HivePattern Pattern=ES47HivePattern::Lure;double Period=1;int32 LastStep=-1;};
 struct FShadow
 {
  bool bOn=false;double Age=0,WayDeg=0,HushIn=0;FVector2D From=FVector2D::ZeroVector;FString Leg;bool bPulsed=false;
  TWeakObjectPtr<UDecalComponent> Decal;TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
 };
 struct FSleep
 {
  bool bOn=false;double Age=0,Yaw=0,Pitch=0;FVector Feet=FVector::ZeroVector,LightAt=FVector::ZeroVector,Lay=FVector::ZeroVector;
  TSharedPtr<FS47PaleBody> Body;TWeakObjectPtr<UPointLightComponent> Light;TFunction<void()> Then;bool bShown=false,bThen=false,bHum=false;
 };
 // RETRACE-20261205 (N-68): the light on yesterday's route
 struct FRetrace
 {
  bool bOn=false,bDrop=false,bStop=false;double StartClock=0,Age=0,DropAge=0,Len=0;int32 Night=0,Seed=0;
  TArray<FRoutePt> Route;FVector2D At=FVector2D::ZeroVector;
  TSharedPtr<FS47StrangeLights> Rig;bool bRig=false;
 };
 struct FState
 {
  const void* Session=nullptr;int32 SessionSeed=0;US47Main* Main=nullptr;
  int32 Night=0,Spent=0,PrevTakenOn=-1,SleepOwed=0;bool bDone[int32(EKind::Count)]={};bool bOdoPending=false;
  double Look=0,CompassFeltAt=-1e9;double CompassK=0;
  FPacer Pacer;FRadio Radio;FShadow Shadow;FSleep Sleep;
  FRetrace Retrace;int32 RetracePlanned=0;bool bRetraceTonight=false;double LastLookClock=0; // RETRACE-20261205: the night it was looked at at dusk, and its answer
  bool bYouAway=false,bYouDev=false;double YouLeftClock=0,YouOdo=0; // STUDY-20261205 (N-74b): time away from SARO, never saved (a Continue away starts it again)
 };
 FState& S(){static FState St;return St;}

 // what the live gate reads, gathered twice a second
 struct FLive
 {
  double Clock=0;FString Area;double Px=0,Pz=0,Heading=0;bool bMe=false;
  bool bAct=false;double ActX=0,ActZ=0;ES47HivePattern Pattern=ES47HivePattern::Lure;double Period=1;double IgnoredAt=-1;
 };
}


// ---------------------------------------------------------------- switches and the Hive's say
bool S47UfoTropes::On(EKind K){using namespace S47UfoTropesLocal;const IConsoleVariable* V=Cv(K);return V&&V->GetInt()!=0;}
const TCHAR* S47UfoTropes::Name(EKind K)
{using namespace S47UfoTropesLocal;
 static const TCHAR* const N[]={TEXT("pacer"),TEXT("radio"),TEXT("devices"),TEXT("compass"),TEXT("dogs"),TEXT("shadow"),TEXT("odometer"),TEXT("sleep"),TEXT("answer")};
 return int32(K)<int32(EKind::Count)?N[int32(K)]:TEXT("none");
}
void S47UfoTropes::HiveSays(EKind K,int32 Night,int32 Say){using namespace S47UfoTropesLocal;if(Say<0)Book().Says.Remove(KeyOf(K,Night));else Book().Says.Add(KeyOf(K,Night),Say>0?1:0);}
int32 S47UfoTropes::HiveSaid(EKind K,int32 Night){using namespace S47UfoTropesLocal;const int32* V=Book().Says.Find(KeyOf(K,Night));return V?*V:-1;}
void S47UfoTropes::SetLurePlace(int32 Night,double RoadX,double RoadZ){using namespace S47UfoTropesLocal;if(FMath::IsFinite(RoadX)&&FMath::IsFinite(RoadZ))Book().Lure.Add(Night,FVector2D(RoadX,RoadZ));}
void S47UfoTropes::ClearHive(){using namespace S47UfoTropesLocal;FHiveBook& B=Book();const int32 Keep=B.Seed;B=FHiveBook();B.Seed=Keep;}
bool S47UfoTropes::Shown(EKind K,int32 Night){using namespace S47UfoTropesLocal;return Book().ShownSet.Contains(KeyOf(K,Night));}
bool S47UfoTropes::WakePlace(int32 Night,double& OutRoadX,double& OutRoadZ){using namespace S47UfoTropesLocal;const FVector2D* P=Book().Wake.Find(Night);if(!P)return false;OutRoadX=P->X;OutRoadZ=P->Y;return true;}
bool S47UfoTropes::AnswerPlace(int32 Night,double& OutRoadX,double& OutRoadZ,FString& OutPlaceId)
{using namespace S47UfoTropesLocal;
 const FHiveBook::FAns* A=Book().Answer.Find(Night);if(!A)return false;OutRoadX=A->At.X;OutRoadZ=A->At.Y;OutPlaceId=A->Id;return true;
}
void S47UfoTropes::NoteAnswerPlace(int32 Night,double RoadX,double RoadZ,const FString& PlaceId){using namespace S47UfoTropesLocal;FHiveBook::FAns A;A.At=FVector2D(RoadX,RoadZ);A.Id=PlaceId;Book().Answer.Add(Night,A);Book().ShownSet.Add(KeyOf(EKind::AnswerBearing,Night));}

// ---------------------------------------------------------------- the gates (pure)
float S47UfoTropes::Roll(int32 Seed,int32 Night,uint32 Salt){using namespace S47UfoTropesLocal;return float(Mix(uint32(Seed)*2654435761u^uint32(Night)*2246822519u^Salt)%100000u)/100000.f;}
bool S47UfoTropes::NearOk(int32 Night,double Hour){using namespace S47UfoTropesLocal;return Night>=5&&Hour>=22.;}
int32 S47UfoTropes::Budget(int32 Week){using namespace S47UfoTropesLocal;return Week<=1?1:Week==2?2:3;}
double S47UfoTropes::StartHour(EKind K,int32 Seed,int32 Night)
{using namespace S47UfoTropesLocal;
 const float R=Roll(Seed,Night,0x53544152u+uint32(K)*7919u);
 switch(K)
 {
 case EKind::Pacer:return 20.5+R*4.;        // 20:30 to 00:30
 case EKind::RadioSweep:return 21.5+R*3.5;  // 21:30 to 01:00
 case EKind::DogWave:return 21.+R*3.;       // 21:00 to 00:00
 default:return 8.;
 }
}
bool S47UfoTropes::Hard(EKind K,const FGate& G)
{using namespace S47UfoTropesLocal;
 if(G.Night<1||G.bDone)return false;
 switch(K)
 {
 case EKind::Pacer:return G.Night>=2&&G.bDriving&&G.Hour>=20.&&G.Hour<29.;
 case EKind::RadioSweep:return G.Night>=5&&G.bDriving&&G.bOnAir&&G.Hour>=21.&&G.Hour<29.;
 case EKind::DevicesPoint:return G.bBearing&&G.Hour>=20.&&G.Hour<30.;
 case EKind::Compass:return true;
 case EKind::DogWave:return G.Night>=2&&G.bNearTown&&G.Hour>=21.&&G.Hour<26.5;
 case EKind::ShadowPass:return G.Night>=5&&G.bLureIgnored&&!G.bIndoors&&G.Hour>=22.&&G.Hour<28.5;
 case EKind::OdoMiles:return G.bTakenJust;
 // SARO safer: nothing is taken, and never on the night of a taking or the night after (the dread ledger's bar)
 case EKind::SleepVisit:return G.Night>=22&&G.bAtSaro&&G.Hour>=22.&&G.Hour<31.&&G.TakenOn!=G.Night&&G.TakenOn!=G.Night-1&&IgnoresLures(G.bHive,G.EmitReact,G.EmitTrials);
 case EKind::AnswerBearing:return G.Week>=2;
 default:return false;
 }
}
float S47UfoTropes::Chance(EKind K,const FGate& G)
{using namespace S47UfoTropesLocal;
 switch(K)
 {
 case EKind::Pacer:return G.Week<=1?.3f:G.bLure?.85f:G.bBearing?.5f:.15f;
 case EKind::RadioSweep:return G.bLure?.8f:.45f;
 case EKind::DogWave:return G.bBearing?.6f:.2f;
 case EKind::ShadowPass:return .8f;
 default:return 1.f;
 }
}
bool S47UfoTropes::Want(EKind K,const FGate& G)
{using namespace S47UfoTropesLocal;
 if(!On(K)||!Hard(K,G))return false;
 if(EventKind(K)&&G.Spent>=Budget(G.Week))return false;
 if(G.HiveSay==0)return false;
 if(G.HiveSay==1)return true;
 return Roll(G.Seed,G.Night,0x57414e54u+uint32(K)*104729u)<Chance(K,G);
}
bool S47UfoTropes::IgnoresLures(bool bHive,float EmitReact,int32 EmitTrials){using namespace S47UfoTropesLocal;return bHive&&EmitTrials>=3&&EmitReact<=.35f;}

// ---------------------------------------------------------------- the shapes (pure)
double S47UfoTropes::PacerDistance(bool bNear,float Roll01){using namespace S47UfoTropesLocal;return bNear?85.+45.*Roll01:300.+180.*Roll01;}
double S47UfoTropes::PacerHeight(bool bNear){using namespace S47UfoTropesLocal;return bNear?24.:48.;}
double S47UfoTropes::PacerAngle(bool bHasLure,double FacingDot){using namespace S47UfoTropesLocal;return !bHasLure?105.:FacingDot>.7?14.:FacingDot>.2?40.:68.;}
double S47UfoTropes::PacerLength(int32 Seed,int32 Night){using namespace S47UfoTropesLocal;return 75.+70.*Roll(Seed,Night,0x4c454e47u);}
double S47UfoTropes::DialFor(double BearingDeg){using namespace S47UfoTropesLocal;return DialLo+(Wrap360(BearingDeg)/360.)*(DialHi-DialLo);}
double S47UfoTropes::SweepAt(double T,double StopKHz)
{using namespace S47UfoTropesLocal;
 constexpr int32 Steps=9;
 const double Stop=FMath::Clamp(StopKHz,DialLo,DialHi);
 if(T<=0)return DialLo;
 if(T>=SweepS)return Stop;
 const double Per=SweepS/Steps;const int32 I=FMath::Min(Steps-1,int32(T/Per));const double In=(T-I*Per)/Per;
 const double A=DialLo+(Stop-DialLo)*I/Steps,B=DialLo+(Stop-DialLo)*(I+1)/Steps;
 // a quick turn of the knob, then it sits on the station a moment
 return In<.3?FMath::Lerp(A,B,FMath::SmoothStep(0.,1.,In/.3)):B;
}
double S47UfoTropes::PullOf(const FS47OmenSource& Src,const FVector& Where)
{using namespace S47UfoTropesLocal;
 if(Src.bResidual||Src.bHushOnly||FS47Omen::IsScript(Src.Id)||Src.Id.IsEmpty())return 0;
 const double Reach=FMath::Max(CompassMinReach,Src.Reach*CompassWiden);
 const double D=FVector2D(Src.At.X-Where.X,Src.At.Z-Where.Z).Size();
 if(D>=Reach)return 0;
 const double K=FMath::Clamp(Src.Severity,0.,1.)*FS47Omen::Falloff(D,Reach)*(Src.bComing?FS47Omen::ComingShare:1.);
 return FMath::Clamp(K*1.6,0.,1.);
}
bool S47UfoTropes::CompassPick(const TArray<FS47OmenSource>& In,const FVector& Where,TFunctionRef<bool(const FString&)> Missed,FVector& OutFrom,double& OutK,FString& OutId)
{using namespace S47UfoTropesLocal;
 OutK=0;bool bAny=false;
 for(const FS47OmenSource& Src:In)
 {
  const double K=PullOf(Src,Where);
  if(K<=OutK||K<=0||Missed(Src.Id))continue;
  OutK=K;OutFrom=Src.At;OutId=Src.Id;bAny=true;
 }
 return bAny;
}
bool S47UfoTropes::PlaceBackOn(){using namespace S47UfoTropesLocal;return CvBack.GetValueOnGameThread()!=0;}
double S47UfoTropes::PlacePull(bool bOn,int32 Night,int32 TakenOn,double DistM)
{using namespace S47UfoTropesLocal;
 if(!bOn||TakenOn<=0||!FMath::IsFinite(DistM)||DistM<0||DistM>PlaceReachM)return 0;
 const int32 After=Night-TakenOn;
 return After>=1&&After<=PlaceNightsAfter?PlaceK:0.;
}
int32 S47UfoTropes::PlaceBearingShown(double Deg)
{using namespace S47UfoTropesLocal;
 int32 B=int32(FMath::RoundToDouble(Wrap360(Deg)))%360;
 while(FString::Printf(TEXT("%03d"),B).Contains(TEXT("47")))B=(B+1)%360;
 return B;
}
double S47UfoTropes::CardReading(double Heading,double ThingAz){using namespace S47UfoTropesLocal;return Wrap360(Heading-ThingAz);}
void S47UfoTropes::WavePoints(const FVector2D& Player,double WayDeg,int32 Seed,TArray<FVector2D>& OutAt,TArray<double>& OutWhen)
{using namespace S47UfoTropesLocal;
 OutAt.Reset();OutWhen.Reset();
 const FVector2D W=WayVec(WayDeg),Side(-W.Y,W.X);
 const float SideSign=Roll(Seed,0,0x53494445u)<.5f?-1.f:1.f;
 double T=0;
 for(int32 I=0;I<WaveBarks;++I)
 {
  const double Along=-170.+I*62.,Off=SideSign*(34.+12.*FMath::Sin(I*1.7)+18.*Roll(Seed,I,0x4f464653u));
  OutAt.Add(Player+W*Along+Side*Off);
  OutWhen.Add(T);
  T+=1.05+.13*I+.5*Roll(Seed,I,0x47415053u);
 }
}
FVector2D S47UfoTropes::BandAt(const FVector2D& Player,double WayDeg,double T){using namespace S47UfoTropesLocal;return Player+WayVec(WayDeg)*(-BandBack+BandSpeed*FMath::Max(0.,T));}
double S47UfoTropes::BandLen(){using namespace S47UfoTropesLocal;return 2.*BandBack/BandSpeed;}
double S47UfoTropes::BandOpacity(double T)
{using namespace S47UfoTropesLocal;
 const double L=BandLen();
 if(T<=0||T>=L)return 0;
 return FMath::Min(1.,FMath::Min(T/4.,(L-T)/4.));
}
double S47UfoTropes::ShadowDelayS(int32 Seed,int32 Night){using namespace S47UfoTropesLocal;return (25.+35.*Roll(Seed,Night,0x53484144u))*60.;}
double S47UfoTropes::OdoMiles(int32 Seed,int32 Night)
{using namespace S47UfoTropesLocal;
 double Miles=FMath::RoundToDouble((9.+29.*Roll(Seed,Night,0x4f444f4du))*10.)/10.;
 // a reading of 47 anywhere belongs to the station's story, not to this: a tenth on
 while(FString::Printf(TEXT("%.1f"),Miles).Contains(TEXT("47")))Miles+=.1;
 return Miles;
}
const TCHAR* S47UfoTropes::WayWords(double Deg)
{using namespace S47UfoTropesLocal;
 static const TCHAR* const W[]={TEXT("north"),TEXT("north-east"),TEXT("east"),TEXT("south-east"),TEXT("south"),TEXT("south-west"),TEXT("west"),TEXT("north-west")};
 return W[int32(FMath::Fmod(Wrap360(Deg)+22.5,360.)/45.)%8];
}
FString S47UfoTropes::RecordKey(EKind K,int32 Night){using namespace S47UfoTropesLocal;return FString::Printf(TEXT("dread_lure_%s_d%d"),Name(K),Night);}
FString S47UfoTropes::RecordOf(EKind K,const FString& Clock,int32 A,double Deg,double X)
{using namespace S47UfoTropesLocal;
 const int32 Whole=int32(FMath::RoundToDouble(FS47Places::Whole(Wrap360(Deg))));
 switch(K)
 {
 case EKind::Pacer:
  return FString::Printf(TEXT("At %s, on the road: %s lights kept pace with the truck off to the %s, a long way out. When I slowed they slowed. Then they went down behind the ground to the %s."),
   *Clock,A>=3?TEXT("three"):TEXT("two"),X<0?TEXT("left"):TEXT("right"),WayWords(Deg));
 case EKind::RadioSweep:
  return FString::Printf(TEXT("At %s the truck radio came on by itself and ran up the dial, station to station. It stopped between two of them, at about %d, on a beat, and held there. Then it went off."),*Clock,A);
 case EKind::DogWave:
  return FString::Printf(TEXT("At %s the dogs went off one yard after another, from behind me, past me, and away to the %s. Then none of them barked."),*Clock,WayWords(Deg));
 case EKind::ShadowPass:
  return FString::Printf(TEXT("At %s the ground went dark in a wide band, and the band moved. It came from the %s, slow, over me and on. The crickets stopped under it."),*Clock,WayWords(Deg+180.));
 case EKind::OdoMiles:
  return FString::Printf(TEXT("%s. The odometer has %.1f miles on it that I did not drive. I put a pencil line on the map from the station to where I came to, bearing %03d."),*Clock,X,Whole);
 case EKind::SleepVisit:
  return FString::Printf(TEXT("%sI woke on the cot in the night and could not turn my head. Someone stood in the doorway with the light behind them, and the light came through the cracks round the door. The hum was in the floor. Then it was morning."),*Clock);
 case EKind::AnswerBearing:
  return FString::Printf(TEXT("At %s the receiver played back my own sounds from out on the land tonight. Its needle sat on %03d while it played. I pencilled the line."),*Clock,Whole);
 default:return FString();
 }
}

// ---------------------------------------------------------------- RETRACE-20261205 (N-68): yesterday's route (pure, and the book)
bool S47UfoTropes::RetraceOn(){using namespace S47UfoTropesLocal;return CvRetrace.GetValueOnGameThread()!=0;}
bool S47UfoTropes::RetraceDue(int32 Night,int32 Week,int32 LastNight,double DroveMinutes)
{
 if(Night<RetraceFrom||DroveMinutes<DroveMinMin||LastNight>=Night)return false;
 if(Week<=2)return false;
 if(Week==3)return LastNight<RetraceFrom; // once in week 3
 return Night-LastNight>=2;              // week 4: every other night
}
bool S47UfoTropes::RetraceNightOk(int32 Night,int32 TakenOn,bool bHivePacer,bool bHiveAnswer,bool bPacerShown)
{
 if(bHivePacer||bHiveAnswer||bPacerShown)return false;
 return !(TakenOn>0&&(Night==TakenOn||Night==TakenOn+1)); // not the night of a taking nor the night after
}
double S47UfoTropes::RetraceStartHour(int32 Seed,int32 Night){return 21.5+2.*Roll(Seed,Night,0x52455452u);}
namespace S47UfoTropesLocal
{
 // one leg of the replay: how long it takes (game seconds) and whether it is a stop
 double LegLen(const FRoutePt& A,const FRoutePt& B,bool& bStop)
 {
  const double D=FVector2D::Distance(FVector2D(A.X,A.Z),FVector2D(B.X,B.Z)),T=FMath::Max(0.,B.Clock-A.Clock);
  bStop=D<StopMoveM;
  if(bStop)return T*StopScale;
  // at the truck's own pace, never slower than 3 m/s nor faster than 45 (a jump in the record: it crosses quickly)
  return FMath::Clamp(T,D/45.,D/3.);
 }
}
double S47UfoTropes::RetraceLength(const TArray<FRoutePt>& Route)
{using namespace S47UfoTropesLocal;
 double L=0;bool bStop=false;
 for(int32 I=0;I+1<Route.Num();++I)L+=LegLen(Route[I],Route[I+1],bStop);
 return L;
}
bool S47UfoTropes::RetraceAt(const TArray<FRoutePt>& Route,double T,FVector2D& OutAt,bool& bOutStopped)
{using namespace S47UfoTropesLocal;
 bOutStopped=false;
 if(Route.Num()==0){OutAt=FVector2D::ZeroVector;return false;}
 OutAt=FVector2D(Route[0].X,Route[0].Z);
 if(T<0)return Route.Num()>1;
 for(int32 I=0;I+1<Route.Num();++I)
 {
  bool bStop=false;const double L=LegLen(Route[I],Route[I+1],bStop);
  if(T<=L)
  {
   const double A=L>1e-6?T/L:1.;
   OutAt=FMath::Lerp(FVector2D(Route[I].X,Route[I].Z),FVector2D(Route[I+1].X,Route[I+1].Z),A);
   bOutStopped=bStop;
   return true;
  }
  T-=L;
 }
 OutAt=FVector2D(Route.Last().X,Route.Last().Z);
 return false;
}
bool S47UfoTropes::LongestStop(const TArray<FRoutePt>& Route,FVector2D& OutAt,double& OutSeconds)
{
 OutSeconds=0;bool bAny=false;
 for(int32 I=0;I<Route.Num();)
 {
  int32 J=I;
  while(J+1<Route.Num()&&FVector2D::Distance(FVector2D(Route[I].X,Route[I].Z),FVector2D(Route[J+1].X,Route[J+1].Z))<StopRunM)++J;
  const double Dur=Route[J].Clock-Route[I].Clock;
  // (review: a stand at SARO or the station is home, not a stop out on the land: never the stop, never the lure place)
  const bool bHome=S47OpenLand::InSaroCore(Route[I].X,Route[I].Z,HomeGrowM)||S47OpenLand::InStationCore(Route[I].X,Route[I].Z,HomeGrowM);
  if(!bHome&&Dur>=StopMinS&&Dur>OutSeconds){OutSeconds=Dur;OutAt=FVector2D(Route[I].X,Route[I].Z);bAny=true;}
  I=J+1;
 }
 return bAny;
}
double S47UfoTropes::RouteKm(const TArray<FRoutePt>& Route)
{
 double M=0;
 for(int32 I=0;I+1<Route.Num();++I)M+=FVector2D::Distance(FVector2D(Route[I].X,Route[I].Z),FVector2D(Route[I+1].X,Route[I+1].Z));
 return M/1000.;
}
double S47UfoTropes::RetraceShow(double DistM){return FMath::IsFinite(DistM)?FMath::Clamp((DistM-KeepOffM)/80.,0.,1.):0.;}
void S47UfoTropes::FRouteBook::Note(bool bOn,int32 InNight,double Hour,bool bDriving,bool bHavePos,double X,double Z,double Clock,double Dt)
{
 if(!bOn||InNight<=0||!FMath::IsFinite(Clock))return;
 if(InNight!=Night)
 {
  // a new night: today's becomes yesterday's (only when it was the night before; a skipped night leaves none)
  if(Night==InNight-1){Prev=MoveTemp(Today);PrevNight=Night;PrevDrove=TodayDrove;}
  else if(PrevNight!=InNight-1){Prev.Reset();PrevNight=0;PrevDrove=0;}
  Today.Reset();TodayDrove=0;Night=InNight;
 }
 if(!bDriving||Hour<19.||Hour>=32.)return;
 if(FMath::IsFinite(Dt)&&Dt>0&&Dt<600.)TodayDrove+=Dt;
 if(!bHavePos||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return;
 if(Today.Num()>0&&Clock-Today.Last().Clock<RouteStepS)return;
 if(Today.Num()>=RouteMax)
 {
  // full: every other point goes (the shape stays, the steps are longer)
  TArray<FRoutePt> Half;Half.Reserve(RouteMax/2+1);
  for(int32 I=0;I<Today.Num();I+=2)Half.Add(Today[I]);
  Today=MoveTemp(Half);
 }
 FRoutePt P;P.X=FMath::RoundToDouble(X*10.)/10.;P.Z=FMath::RoundToDouble(Z*10.)/10.;P.Clock=FMath::RoundToDouble(Clock);
 Today.Add(P);
}
namespace S47UfoTropesLocal
{
 TArray<double> PackRoute(const TArray<FRoutePt>& R){TArray<double> O;O.Reserve(R.Num()*3);for(const FRoutePt& P:R){O.Add(P.X);O.Add(P.Z);O.Add(P.Clock);}return O;}
 TArray<FRoutePt> UnpackRoute(const TArray<double>& In)
 {
  TArray<FRoutePt> R;
  for(int32 I=0;I+2<In.Num()&&R.Num()<RouteMax;I+=3)
  {
   FRoutePt P;P.X=In[I];P.Z=In[I+1];P.Clock=In[I+2];
   if(FMath::IsFinite(P.X)&&FMath::IsFinite(P.Z)&&FMath::IsFinite(P.Clock)&&FMath::Abs(P.X)<1e6&&FMath::Abs(P.Z)<1e6&&(R.Num()==0||P.Clock>=R.Last().Clock))R.Add(P);
  }
  return R;
 }
}
S47J::FObj S47UfoTropes::FRouteBook::Save() const
{using namespace S47UfoTropesLocal;
 S47J::FObj O=S47J::New();
 S47J::Set(O,TEXT("n"),Night);
 if(Today.Num())S47J::Set(O,TEXT("today"),PackRoute(Today));
 if(TodayDrove>0)S47J::Set(O,TEXT("drove"),FMath::RoundToDouble(TodayDrove));
 if(PrevNight>0){S47J::Set(O,TEXT("pn"),PrevNight);if(Prev.Num())S47J::Set(O,TEXT("prev"),PackRoute(Prev));S47J::Set(O,TEXT("pdrove"),FMath::RoundToDouble(PrevDrove));}
 if(LastRetrace>0)S47J::Set(O,TEXT("last"),LastRetrace);
 if(Watched.Num()){TArray<double> W;for(const int32 N:Watched)W.Add(N);W.Sort();S47J::Set(O,TEXT("watched"),W);}
 // STUDY-20261205 (N-74): the study log and UNKNOWN 0 (all optional)
 if(Study.Num())
 {
  TArray<TSharedPtr<FJsonValue>> List;
  for(const S47Dossier::FStudy& One:Study)
  {
   const S47J::FObj E=S47J::New();
   S47J::Set(E,TEXT("n"),One.Night);S47J::Set(E,TEXT("c"),FMath::RoundToDouble(One.Clock));S47J::Set(E,TEXT("k"),FString(S47Dossier::StudyId(One.Kind)));
   if(One.bAt){S47J::Set(E,TEXT("x"),FMath::RoundToDouble(One.RoadX*10.)/10.);S47J::Set(E,TEXT("z"),FMath::RoundToDouble(One.RoadZ*10.)/10.);}
   if(!One.Place.IsEmpty())S47J::Set(E,TEXT("p"),One.Place);
   if(One.Num)S47J::Set(E,TEXT("v"),One.Num);
   List.Add(MakeShared<FJsonValueObject>(E));
  }
  O->SetArrayField(TEXT("study"),List);
 }
 if(YouNight>0){S47J::Set(O,TEXT("you"),YouNight);if(bYouSeen)S47J::Set(O,TEXT("youSeen"),true);if(bYouThought)S47J::Set(O,TEXT("youThought"),true);}
 if(Dark.Num()){TArray<double> W;for(const int32 N:Dark)W.Add(N);W.Sort();S47J::Set(O,TEXT("dark"),W);}
 return O;
}
void S47UfoTropes::FRouteBook::Load(const S47J::FObj& O)
{using namespace S47UfoTropesLocal;
 *this=FRouteBook();
 if(!O.IsValid())return;
 Night=FMath::Clamp(S47J::Int(O,TEXT("n")),0,36500);
 Today=UnpackRoute(S47J::Nums(O,TEXT("today")));TodayDrove=FMath::Clamp(S47J::Num(O,TEXT("drove")),0.,86400.);
 PrevNight=FMath::Clamp(S47J::Int(O,TEXT("pn")),0,36500);
 Prev=UnpackRoute(S47J::Nums(O,TEXT("prev")));PrevDrove=FMath::Clamp(S47J::Num(O,TEXT("pdrove")),0.,86400.);
 LastRetrace=FMath::Clamp(S47J::Int(O,TEXT("last")),0,36500);
 for(const double W:S47J::Nums(O,TEXT("watched")))if(W>=1&&W<=36500)Watched.Add(int32(W));
 // STUDY-20261205 (N-74): an older save has none (an empty log, no file)
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(O,TEXT("study")))
 {
  const TSharedPtr<FJsonObject>* E=nullptr;
  if(!V.IsValid()||!V->TryGetObject(E)||!E||!E->IsValid())continue;
  S47Dossier::FStudy One;
  One.Kind=S47Dossier::StudyOfId(S47J::Str(*E,TEXT("k")));One.Night=FMath::Clamp(S47J::Int(*E,TEXT("n")),0,36500);
  const double C=S47J::Num(*E,TEXT("c"));One.Clock=FMath::IsFinite(C)?C:0.;
  if(S47J::Has(*E,TEXT("x"))&&S47J::Has(*E,TEXT("z")))
  {
   const double X=S47J::Num(*E,TEXT("x")),Z=S47J::Num(*E,TEXT("z"));
   if(FMath::IsFinite(X)&&FMath::IsFinite(Z)&&FMath::Abs(X)<1e6&&FMath::Abs(Z)<1e6){One.bAt=true;One.RoadX=X;One.RoadZ=Z;}
  }
  One.Place=S47J::Str(*E,TEXT("p")).Left(60);One.Num=FMath::Clamp(S47J::Int(*E,TEXT("v")),0,36500);
  if(One.Kind!=S47Dossier::EStudy::None&&One.Night>0&&Study.Num()<S47Dossier::StudyMost)Study.Add(One);
 }
 YouNight=FMath::Clamp(S47J::Int(O,TEXT("you")),0,36500);bYouSeen=YouNight>0&&S47J::Bool(O,TEXT("youSeen"));bYouThought=YouNight>0&&S47J::Bool(O,TEXT("youThought"));
 for(const double W:S47J::Nums(O,TEXT("dark")))if(W>=1&&W<=36500)Dark.Add(int32(W));
}
S47UfoTropes::FRouteBook& S47UfoTropes::Routes(){static FRouteBook B;return B;}
S47J::FObj S47UfoTropes::SaveRetrace()
{
 const FRouteBook& B=Routes();
 if(B.Night<=0&&B.PrevNight<=0&&B.LastRetrace<=0&&B.Watched.Num()==0&&B.Study.Num()==0&&B.YouNight<=0&&B.Dark.Num()==0)return S47J::FObj(); // (STUDY-20261205: the log too; DARK-NIGHT-20261205: the dark nights)
 return B.Save();
}
void S47UfoTropes::LoadRetrace(const S47J::FObj& O){Routes().Load(O);}
bool S47UfoTropes::DarkNoted(int32 Night){return Night>0&&Routes().Dark.Contains(Night);}
void S47UfoTropes::NoteDark(int32 Night){if(Night>0)Routes().Dark.Add(Night);}
bool S47UfoTropes::Watched(int32 Night){return Night>0&&Routes().Watched.Contains(Night);}
void S47UfoTropes::NoteWatched(int32 Night,const TCHAR* What)
{
 if(Night<=0||Routes().Watched.Contains(Night))return;
 Routes().Watched.Add(Night);
 UE_LOG(LogS47UfoTropes,Display,TEXT("S47: watched: night %d is had (%s): nothing else follows or measures the player tonight"),Night,What?What:TEXT("?"));
}

// ---------------------------------------------------------------- STUDY-20261205 (N-74): one log of being studied, one gate, UNKNOWN 0
bool S47UfoTropes::OneGateOn(){using namespace S47UfoTropesLocal;return CvOneGate.GetValueOnGameThread()!=0;}
bool S47UfoTropes::GateFree(bool bGateOn,bool bWatched){return !(bGateOn&&bWatched);}
bool S47UfoTropes::StudyTaken(int32 Night){return !GateFree(OneGateOn(),Watched(Night));}
namespace S47UfoTropesLocal
{
 // the notebook map's nearest place within 400 m of a road-local spot, by its name as the player knows it (N-65's NotesPlaceName)
 FString StudyPlace(double X,double Z)
 {
  const US47Main* M=S().Main;
  if(!M||!M->Freeform||!M->Freeform->Places||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return FString();
  const FS47FreeformSession& F=*M->Freeform;
  const FS47Places::FDef* Best=nullptr;double BestD=400.;
  for(const FS47Places::FDef& D:FS47Places::Defs())
  {
   double Px=0,Pz=0;
   if(FS47Places::AtSaro(D.Id)||!F.Places->Spot(D.Id,Px,Pz))continue;
   const double Dd=FVector2D::Distance(FVector2D(X,Z),FVector2D(Px,Pz));
   if(Dd<BestD){BestD=Dd;Best=&D;}
  }
  if(!Best)return FString();
  const FS47EventPlace* E=F.EventPlaces?F.EventPlaces->Find(Best->Id):nullptr;
  return S47DreadPrinter::NotesPlaceName(Best->Kind,E?E->Title:FString(),Best->Title);
 }
}
void S47UfoTropes::NoteStudy(int32 Night,S47Dossier::EStudy Kind,double Clock,const FVector2D* RoadAt,int32 Num,const FString& Place,bool bTakes)
{using namespace S47UfoTropesLocal;
 if(!OneGateOn()||Night<=0||Kind<=S47Dossier::EStudy::None||Kind>=S47Dossier::EStudy::Count)return;
 // DARK-NIGHT-20261205 (N-76 with N-74): a dark night is one where they lost the player: it has taken the night already (Watched) and
 // nothing is written in the log for it (no entry, no lamp)
 if(FS47NightLog::DarkOn()&&DarkNoted(Night))return;
 FRouteBook& B=Routes();
 if(bTakes)NoteWatched(Night,S47Dossier::StudyId(Kind));
 if(B.Study.ContainsByPredicate([Night,Kind](const S47Dossier::FStudy& One){return One.Night==Night&&One.Kind==Kind;}))return; // (once a night each)
 S47Dossier::FStudy One;One.Night=Night;One.Kind=Kind;One.Clock=FMath::IsFinite(Clock)?Clock:0.;One.Num=FMath::Clamp(Num,0,36500);
 double X=0,Z=0;
 if(RoadAt&&FMath::IsFinite(RoadAt->X)&&FMath::IsFinite(RoadAt->Y)){X=RoadAt->X;Z=RoadAt->Y;One.bAt=true;}
 else if(FS47FreeformSession::NightOf(One.Clock)==Night&&S47HiveAuthor::OpsYouAt(Night,One.Clock,X,Z))One.bAt=true; // (the ring knows tonight's hours only)
 if(One.bAt){One.RoadX=X;One.RoadZ=Z;}
 One.Place=Place.Left(60);
 if(One.Place.IsEmpty()&&One.bAt)One.Place=StudyPlace(X,Z).Left(60);
 B.Study.Add(One);
 while(B.Study.Num()>S47Dossier::StudyMost)B.Study.RemoveAt(0);
 if(US47Main* M=S().Main)if(M->Freeform)M->RequestAutosave(); // (kept at once: a Continue never loses an entry)
 UE_LOG(LogS47UfoTropes,Display,TEXT("S47: study: night %d, %s in the log (%d entries from %d nights; the file %s)%s"),Night,S47Dossier::StudyId(Kind),B.Study.Num(),S47Dossier::StudyNights(B.Study),
  S47Dossier::YouStage(B.Study)==S47Dossier::EStage::NoFile?TEXT("not yet"):S47Dossier::StageWord(S47Dossier::YouStage(B.Study)),bTakes?TEXT(", the night is had"):TEXT(""));
}
const TArray<S47Dossier::FStudy>& S47UfoTropes::Studies(){return Routes().Study;}
bool S47UfoTropes::Studied(int32 Night,S47Dossier::EStudy Kind){return Night>0&&Routes().Study.ContainsByPredicate([Night,Kind](const S47Dossier::FStudy& One){return One.Night==Night&&One.Kind==Kind;});}
bool S47UfoTropes::MarkMay(bool bGateOn,bool bLastNight,bool bNightBefore){return !bGateOn||!(bLastNight||bNightBefore);}
bool S47UfoTropes::MarkSpaced(int32 Night){return MarkMay(OneGateOn(),Studied(Night-1,S47Dossier::EStudy::Mark),Studied(Night-2,S47Dossier::EStudy::Mark));}
bool S47UfoTropes::YouOn(){using namespace S47UfoTropesLocal;return CvYouFile.GetValueOnGameThread()!=0;}
bool S47UfoTropes::YouDue(bool bOn,int32 Night,double Hour,double Minutes,double Miles,const TArray<S47Dossier::FStudy>& Log,int32 YouNight)
{
 return bOn&&YouNight<=0&&Night>=YouFrom&&FMath::IsFinite(Hour)&&Hour>=YouHour&&Hour<32.&&FMath::IsFinite(Minutes)&&Minutes>=YouAwayMin&&FMath::IsFinite(Miles)&&Miles>=YouAwayMiles
  &&S47Dossier::YouStage(Log)!=S47Dossier::EStage::NoFile;
}
bool S47UfoTropes::YouShown(){return YouOn()&&Routes().YouNight>0;}
bool S47UfoTropes::YouNew(){return YouShown()&&!Routes().bYouSeen;}
void S47UfoTropes::YouRead(){if(YouShown()&&!Routes().bYouSeen){Routes().bYouSeen=true;UE_LOG(LogS47UfoTropes,Display,TEXT("S47: study: UNKNOWN 0 read at the binder (%s)"),S47Dossier::StageWord(YouStageNow()));}}
S47Dossier::EStage S47UfoTropes::YouStageNow(){return YouShown()?S47Dossier::YouStage(Routes().Study):S47Dossier::EStage::NoFile;}
namespace S47UfoTropesLocal
{
 // every look (twice a second): time away from SARO, and the return that brings the file; the thought once its page was read
 void StepYou(US47Main* M,const FGate& G,const FLive& L)
 {
  FState& St=S();FRouteBook& B=Routes();
  if(!YouOn()){St.bYouAway=false;return;}
  if(B.YouNight>0)
  {
   if(B.bYouSeen&&!B.bYouThought&&S47Thoughts::ThinkLine(M,S47Dossier::YouThought(),TEXT("study: the binder"))){B.bYouThought=true;M->RequestAutosave();}
   return;
  }
  if(!G.bAtSaro)
  {
   if(!St.bYouAway){St.bYouAway=true;St.YouLeftClock=L.Clock;St.YouOdo=M->World?M->World->Odometer():0.;}
   return;
  }
  if(!St.bYouAway)return;
  St.bYouAway=false;
  const double Minutes=(L.Clock-St.YouLeftClock)/60.,Miles=M->World?FMath::Max(0.,M->World->Odometer()-St.YouOdo):0.;
  const bool bDev=St.bYouDev;
  if(!YouDue(true,bDev?FMath::Max(G.Night,YouFrom):G.Night,bDev?FMath::Max(G.Hour,YouHour):G.Hour,Minutes,Miles,B.Study,B.YouNight))
  {
   if(bDev)UE_LOG(LogS47UfoTropes,Display,TEXT("S47: study: back at SARO after %.0f min, %.1f miles: not yet the file (20 min and a mile)"),Minutes,Miles);
   return;
  }
  St.bYouDev=false;
  B.YouNight=FMath::Max(1,G.Night);B.bYouSeen=false;B.bYouThought=false;
  UE_LOG(LogS47UfoTropes,Display,TEXT("S47: study: the operator's file in the binder (UNKNOWN 0, %s, %d entries from %d nights)%s"),S47Dossier::StageWord(S47Dossier::YouStage(B.Study)),B.Study.Num(),
   S47Dossier::StudyNights(B.Study),bDev?TEXT(" (F10)"):TEXT(""));
  M->RequestAutosave();
 }
}
bool S47UfoTropes::YouDev(US47Main* M,bool bLamp)
{using namespace S47UfoTropesLocal;
 if(!YouOn()||!M||!M->Freeform)return false;
 FRouteBook& B=Routes();
 const int32 Base=FMath::Max(3,FS47FreeformSession::NightOf(M->Freeform->Clock()));
 // five entries from three nights: out at the windmill's line (3.2 km at 254), the road north, and the yard's own bearing once
 const auto At=[](double Deg,double Km){return FVector2D(S47Geo::SARO_IN_ROAD.X+FMath::Sin(FMath::DegreesToRadians(Deg))*Km*1000.,S47Geo::SARO_IN_ROAD.Z-FMath::Cos(FMath::DegreesToRadians(Deg))*Km*1000.);};
 struct FOne{S47Dossier::EStudy K;int32 N;double Deg,Km,Hour;int32 Num;};
 const FOne Five[5]={{bLamp?S47Dossier::EStudy::Lamp:S47Dossier::EStudy::Route,Base-2,254.,3.2,25.2,11},{S47Dossier::EStudy::Mark,Base-2,254.,3.3,22.5,0},
  {S47Dossier::EStudy::Readings,Base-1,254.,3.2,23.,0},{S47Dossier::EStudy::Route,Base-1,10.,6.,24.,0},{S47Dossier::EStudy::Fix,Base,254.,3.1,22.2,0}};
 B.Study.RemoveAll([&Five](const S47Dossier::FStudy& Was){for(const FOne& F:Five)if(Was.Night==F.N&&Was.Kind==F.K)return true;return false;});
 for(const FOne& F:Five)
 {
  S47Dossier::FStudy One;One.Night=F.N;One.Kind=F.K;One.Clock=(F.N-1)*86400.+F.Hour*3600.;One.Num=F.Num;
  const FVector2D P=At(F.Deg,F.Km);One.bAt=true;One.RoadX=P.X;One.RoadZ=P.Y;One.Place=StudyPlace(P.X,P.Y).Left(60);
  B.Study.Add(One);
 }
 B.Study.Sort([](const S47Dossier::FStudy& A,const S47Dossier::FStudy& Bb){return A.Clock<Bb.Clock;});
 while(B.Study.Num()>S47Dossier::StudyMost)B.Study.RemoveAt(0);
 B.YouNight=0;B.bYouSeen=B.bYouThought=false;
 FState& St=S();St.bYouDev=true;St.bYouAway=false;
 UE_LOG(LogS47UfoTropes,Display,TEXT("S47: study: F10 log of %d entries from %d nights (the file would be %s); leave SARO 20 min and a mile"),B.Study.Num(),S47Dossier::StudyNights(B.Study),S47Dossier::StageWord(S47Dossier::YouStage(B.Study)));
 M->RequestAutosave();
 return true;
}

// ---------------------------------------------------------------- the live gate
namespace S47UfoTropesLocal
{
 bool Me(US47Main* M,FLive& L)
 {
  bool bDrive=false;
  L.bMe=S47FieldMap::Me(M,L.Px,L.Pz,L.Heading,L.Area,bDrive);
  return L.bMe;
 }
 // the place tonight's tropes lead to: the Hive's word, else the lure, else the strongest emission with a bearing (not long past)
 bool ActOf(int32 Night,double Clock,FLive& L,bool& bLure,bool& bOnAir)
 {
  bLure=false;bOnAir=false;
  if(const FVector2D* P=Book().Lure.Find(Night)){L.bAct=true;L.ActX=P->X;L.ActZ=P->Y;}
  if(!S47Hive::On())return L.bAct;
  const FS47HiveEmission* Best=nullptr;
  for(const FS47HiveEmission& E:S47Hive::TonightEmissions())
  {
   if(E.Night!=Night)continue;
   bLure|=E.bLure;
   if(Clock>=E.StartClock&&Clock<E.EndClock){bOnAir=true;L.Pattern=E.Pattern;L.Period=S47Crosstalk::BasePeriod(E.Pattern);}
   // a lure let go: ignored at the receiver, or caught and not followed by its act's time and twenty minutes more
   if(E.bLure)
   {
    if(E.Heard==ES47HiveHeard::Ignored)L.IgnoredAt=L.IgnoredAt<0?E.EndClock:FMath::Min(L.IgnoredAt,E.EndClock);
    else if(E.Heard==ES47HiveHeard::Caught&&Clock>E.ActClock+1200.)L.IgnoredAt=L.IgnoredAt<0?E.ActClock+1200.:FMath::Min(L.IgnoredAt,E.ActClock+1200.);
   }
   if(!E.bBearing||E.bAtSaro||E.bNoPlace||E.DistanceM<=0||E.ActClock<Clock-3600.)continue;
   if(!Best||(E.bLure&&!Best->bLure)||(E.bLure==Best->bLure&&E.Strength>Best->Strength))Best=&E;
  }
  if(!L.bAct&&Best){const FVector2D P=S47Crosstalk::PointAt(Best->BearingDeg,Best->DistanceM);L.bAct=true;L.ActX=P.X;L.ActZ=P.Y;}
  return L.bAct;
 }
 bool Gather(US47Main* M,FGate& G,FLive& L)
 {
  if(!M||!M->Freeform||!M->Player)return false;
  FS47FreeformSession& F=*M->Freeform;
  const S47Dread30::FIn In=S47Dread30::InFor(F);
  G.Seed=In.Seed;G.Night=In.Night;G.Week=S47Dread30::Week(In.Night);G.TakenOn=In.TakenOn;G.Hour=In.Hour;
  L.Clock=F.Clock();
  Me(M,L);
  G.bDriving=M->World&&M->World->bDriving;
  G.bAtSaro=F.AtSaroNow();
  G.bIndoors=F.Taken&&F.Taken->Indoors();
  bool bLure=false,bOnAir=false;
  G.bBearing=ActOf(G.Night,L.Clock,L,bLure,bOnAir);
  G.bLure=bLure;G.bOnAir=bOnAir;
  G.bLureIgnored=L.IgnoredAt>0&&L.Clock>=L.IgnoredAt+ShadowDelayS(G.Seed,G.Night);
  if(const S47HiveCore::FMind* Mind=S47Hive::LiveMind()){G.bHive=true;G.EmitReact=Mind->EmitReact;G.EmitTrials=Mind->EmitTrials;}
  // in Caliche or at the farms: a place of the town or a farm within a few hundred metres
  if(L.bMe&&F.EventPlaces)
   for(const FS47EventPlace& P:F.EventPlaces->All())
    if((P.Region==TEXT("caliche")||P.Region==TEXT("farm"))&&FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(L.Px,L.Pz))<650.){G.bNearTown=true;break;}
  return true;
 }
 FGate For(EKind K,const FGate& Base)
 {
  FGate G=Base;FState& St=S();
  G.bDone=St.bDone[int32(K)];G.Spent=St.Spent;G.HiveSay=HiveSaid(K,G.Night);
  return G;
 }
 // the three-space of the area the player is in, for a road-local point (Y: the player's floor)
 bool Three(US47Main* M,const FString& Area,double X,double Z,FVector& Out)
 {
  double Rx=0,Rz=0;
  if(Area.IsEmpty()||!S47OpenLand::RoadOf(Area,0,0,Rx,Rz))return false;
  Out=S47OpenLand::FromRoad(Area,X,Z);Out.Y=M&&M->Player?M->Player->FloorY:0.;
  return !Out.ContainsNaN();
 }
 bool RoadOfThree(const FString& Area,const FVector& At,double& X,double& Z){return !Area.IsEmpty()&&S47OpenLand::RoadOf(Area,At.X,At.Z,X,Z);}
 void Record(US47Main* M,EKind K,int32 Night,const FString& Text)
 {
  if(!M||!M->Freeform||Text.IsEmpty())return;
  M->Freeform->RecordEvidence(RecordKey(K,Night),Text);
  M->RequestAutosave();
 }
 bool Claim(US47Main* M,EKind K,int32 Night)
 {
  FState& St=S();
  // LOUD-SLOTS-20261203 (s47.hive.LoudSlots): an event trope or the visit at the cot needs room in the night's loud budget (May: nothing
  // spent; LoudTook spends it once it has really begun); refused, it is asked again at the next look and nothing of it is spent
  if((EventKind(K)||K==EKind::SleepVisit)&&M&&M->Freeform&&!S47LoudSlots::May(S47LoudSlots::ESys::Trope,Night,FS47Happenings::NightHour(M->Freeform->Clock()),false,Name(K)))return false;
  St.bDone[int32(K)]=true;
  // once a night, kept in the save (FS47Attention's said keys): a Continue does not run it again
  if(M&&M->Freeform&&M->Freeform->Attention&&!M->Freeform->Attention->FeltSayOnce(FString::Printf(TEXT("ufotrope:%s:n%d"),Name(K),Night)))return false;
  if(EventKind(K))++St.Spent;
  Book().ShownSet.Add(KeyOf(K,Night));
  return true;
 }
 void LoudTook(EKind K,int32 Night){if(EventKind(K)||K==EKind::SleepVisit)S47LoudSlots::Took(S47LoudSlots::ESys::Trope,Night,false,Name(K));} // LOUD-SLOTS-20261203
 bool Quiet(US47Main* M)
 {
  FS47FreeformSession& F=*M->Freeform;
  return !F.Held()&&!M->ModalOpen()&&!(F.Taken&&F.Taken->Busy());
 }
 bool Busy(){const FState& St=S();return St.Pacer.bOn||St.Radio.bOn||St.Shadow.bOn||St.Sleep.bOn||St.Retrace.bOn;} // (RETRACE-20261205: its light too)
}

// ---------------------------------------------------------------- the act's place for the devices
bool S47UfoTropes::ActPlace(US47Main* M,double& OutRoadX,double& OutRoadZ)
{using namespace S47UfoTropesLocal;
 if(!On(EKind::DevicesPoint)||!M||!M->IsFreeform()||!M->Freeform)return false;
 // asked by the sets every frame: worked out twice a second
 static const US47Main* AskedBy=nullptr;static double AskedAt=-1e9,X=0,Z=0;static bool bHad=false;
 if(AskedBy==M&&M->T>=AskedAt&&M->T-AskedAt<.5){OutRoadX=X;OutRoadZ=Z;return bHad;}
 AskedBy=M;AskedAt=M->T;bHad=false;
 FGate G;FLive L;
 if(!Gather(M,G,L))return false;
 if(!Hard(EKind::DevicesPoint,G)||HiveSaid(EKind::DevicesPoint,G.Night)==0)return false;
 X=OutRoadX=L.ActX;Z=OutRoadZ=L.ActZ;bHad=true;
 Book().ShownSet.Add(KeyOf(EKind::DevicesPoint,G.Night));
 return true;
}
bool S47UfoTropes::DevicesAzFrom(US47Main* M,double RoadX,double RoadZ,double& OutAz)
{using namespace S47UfoTropesLocal;
 double X=0,Z=0;
 if(!ActPlace(M,X,Z))return false;
 OutAz=FS47Places::AzimuthOf(RoadX,RoadZ,X,Z);
 return FMath::IsFinite(OutAz);
}
bool S47UfoTropes::DevicesPointThree(US47Main* M,FVector& OutAt)
{using namespace S47UfoTropesLocal;
 double X=0,Z=0;
 if(!M||!M->Web||!ActPlace(M,X,Z))return false;
 return Three(M,M->Web->Area(),X,Z,OutAt);
}


// ---------------------------------------------------------------- COMPASS-BACK-20261205 (N-89): the place they were taken from
namespace S47UfoTropesLocal
{
 struct FLean{double Since=-1e9,Seen=-1e9;int32 LoggedNight=0;bool bDev=false;FVector2D DevAt=FVector2D::ZeroVector;double DevUntil=0;};
 FLean& Lean(){static FLean L;return L;}
 // Nothing real pulls (the callers have checked), the switch is on and the player is at a road place within the nights and the 3 km:
 // the lean 0..PlaceK (rising over PlaceLeanInS from the moment it began; it restarts after a lapse of a second and a half), the
 // bearing to the place from Foot, and its road place.
 bool PlaceLean(US47Main* M,const FVector& Foot,double& OutK,double& OutAz,double& OutRx,double& OutRz)
 {
  FLean& L=Lean();
  if(!PlaceBackOn()||!M||!M->Freeform||!M->Web)return false;
  FS47FreeformSession& F=*M->Freeform;
  const int32 Night=S47Dread30::InFor(F).Night;
  FVector2D At=FVector2D::ZeroVector;int32 TakenOn=0;
  if(L.bDev&&M->T<L.DevUntil){At=L.DevAt;TakenOn=Night-1;}
  else
  {
   L.bDev=false;
   if(!F.Aftermath||!F.Aftermath->TakenPlace(Night,At))return false;
   TakenOn=F.Aftermath->TakenOn();
  }
  double Px=0,Pz=0;
  if(!RoadOfThree(M->Web->Area(),Foot,Px,Pz))return false;
  const double Dist=FVector2D::Distance(FVector2D(Px,Pz),At);
  const double K=PlacePull(true,Night,TakenOn,Dist);
  if(K<=0||Dist<1.)return false;
  if(!L.bDev&&!S47Body::ChannelOn(S47Body::EChannel::Compass,TakenOn,Night))return false; // N-91 (s47.body.Budget): the compass is T+2's and T+3's channel
  if(M->T-L.Seen>1.5)L.Since=M->T;
  L.Seen=M->T;
  OutK=K*FMath::Clamp((M->T-L.Since)/PlaceLeanInS,0.,1.);
  OutAz=FS47Places::AzimuthOf(Px,Pz,At.X,At.Y);OutRx=At.X;OutRz=At.Y;
  if(!FMath::IsFinite(OutAz))return false;
  if(OutK>=PlaceK&&L.LoggedNight!=Night)
  {
   L.LoggedNight=Night;
   UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo: the needle leans to where they took the player (%.1f km, %03d)"),Dist/1000.,PlaceBearingShown(OutAz));
  }
  return true;
 }
}
bool S47UfoTropes::PlaceLeanNow(US47Main* M)
{using namespace S47UfoTropesLocal;
 if(!PlaceBackOn()||!M||!M->Player||!M->Web||!M->Freeform)return false;
 double Rx=0,Rz=0;
 if(!RoadOfThree(M->Web->Area(),M->Player->Pos,Rx,Rz))return false;
 FLean& L=Lean();
 L.bDev=true;L.DevAt=FVector2D(Rx-1060.,Rz+1060.);L.DevUntil=M->T+600.;L.Since=M->T;L.Seen=M->T;
 return true;
}

// ---------------------------------------------------------------- the compass
void S47UfoTropes::DashCompass(US47Main* M,const FVector& TruckAt,double Heading,double& InOutTarget)
{using namespace S47UfoTropesLocal;
 if(!On(EKind::Compass)||!M||!M->IsFreeform()||!M->Omen||!M->Web||!FMath::IsFinite(InOutTarget))return;
 FVector From;double K=0;FString Id;
 const FS47Omen& O=*M->Omen;
 if(!CompassPick(O.Sources(),TruckAt,[&O](const FString& Src){return O.Misses(Src,ES47OmenChannel::Compass);},From,K,Id))
 {
  // COMPASS-BACK-20261205 (N-89): nothing real pulls; the card leans .2 of the way to where they took the player, slow and steady
  double Pk=0,Paz=0,Prx=0,Prz=0;
  if(PlaceLean(M,TruckAt,Pk,Paz,Prx,Prz)&&Pk>0)
  {
   // the lean is Pk of the way; the sway sits outside that factor (scaled by the ramp only), so the card is visibly restless
   InOutTarget+=Wrap180(CardReading(Heading,Paz)-InOutTarget)*Pk+PlaceSway*FMath::Sin(M->T*.45)*(Pk/PlaceK);
  }
  return;
 }
 double Tx=0,Tz=0,Sx=0,Sz=0;const FString Area=M->Web->Area();
 if(!RoadOfThree(Area,TruckAt,Tx,Tz)||!RoadOfThree(Area,From,Sx,Sz))return;
 const double Az=FS47Places::AzimuthOf(Tx,Tz,Sx,Sz);
 // the card's north leans toward it, and it will not settle: a slow swing that grows with the pull
 const double T=M->T;
 const double Read=CardReading(Heading,Az)+K*(10.*FMath::Sin(T*1.3)+5.*FMath::Sin(T*3.7));
 InOutTarget+=Wrap180(Read-InOutTarget)*FMath::Min(1.,K*1.4);
}
void S47UfoTropes::NeedleTarget(US47Main* M,S47NeedleInstrument::FTarget& T)
{using namespace S47UfoTropesLocal;
 if(!On(EKind::Compass)||!M||!M->Omen||!M->Player||!M->Web||T.bCircle)return;
 const FVector Foot=M->Player->Pos;
 FVector From;double K=0;FString Id;
 const FS47Omen& O=*M->Omen;
 const bool bReal=CompassPick(O.Sources(),Foot,[&O](const FString& Src){return O.Misses(Src,ES47OmenChannel::Compass);},From,K,Id);
 if(!bReal)
 {
  // COMPASS-BACK-20261205 (N-89): nothing real, nothing found nearer: a weak, steady pull toward the place they took the player from
  double Pk=0,Paz=0,Prx=0,Prz=0;FVector At;
  if(T.bAny||!PlaceLean(M,Foot,Pk,Paz,Prx,Prz)||Pk<.02||!Three(M,M->Web->Area(),Prx,Prz,At))return;
  T.bAny=true;T.Best=S47NeedleInstrument::Range*(1.-Pk)*.92;T.Toward=FVector(At.X,Foot.Y,At.Z);T.What=TEXT("place");T.AtX=Prx;T.AtZ=Prz;
  return;
 }
 if(K<.05)return; // a weak real pull: nothing, and no place lean either (as DashCompass)
 // shown as the needle's own pull: a strong source far off reads as a thing near
 const double Best=S47NeedleInstrument::Range*(1.-K)*.92;
 if(T.bAny&&T.Best<=Best)return;
 double Sx=0,Sz=0;
 if(!RoadOfThree(M->Web->Area(),From,Sx,Sz))return;
 T.bAny=true;T.Best=Best;T.Toward=FVector(From.X,Foot.Y,From.Z);T.What=TEXT("omen");T.AtX=Sx;T.AtZ=Sz;
}

// ---------------------------------------------------------------- the radio's dial
bool S47UfoTropes::DialOverride(double& InOutX,bool& bInOutOn)
{using namespace S47UfoTropesLocal;
 const FRadio& R=S().Radio;
 if(!R.bOn||!On(EKind::RadioSweep))return false;
 InOutX=S47Radio::DialX(SweepAt(R.Age,R.StopKHz));bInOutOn=true;
 return true;
}

// ---------------------------------------------------------------- each one, live
namespace S47UfoTropesLocal
{
 // #3 the pacer
 bool BeginPacer(US47Main* M,const FGate& G,const FLive& L)
 {
  FState& St=S();FPacer& P=St.Pacer;
  FS47Truck* Tr=M->World?M->World->CabTruck():nullptr;
  if(!Tr||!M->Web)return false;
  if(!P.Rig.IsValid())P.Rig=MakeShared<FS47StrangeLights>();
  if(!P.bRig)
  {
   static S47StrangeLook::FTune Own=[]{S47StrangeLook::FTune T=S47StrangeLook::Tune(ES47StrangeKind::Low);T.MaxLights=3;T.ShadowBudget=0;T.ReactM=0;return T;}();
   P.bRig=P.Rig->Build(M->Web.Get(),3,ES47StrangeKind::Low,TEXT("S47LurePacer"),&Own);
   if(!P.bRig)return false;
  }
  if(!P.Hum.IsValid())P.Hum=MakeShared<FS47StrangeSound>(ES47StrangeKind::Low,false,true);
  P.bOn=true;P.bDrop=false;P.Age=0;P.Area=M->Web->Area();P.DropAge=0;P.Stopped=0;P.bHaveLast=false;P.Seed=G.Seed*31+G.Night;
  P.bNear=G.Week>=3&&NearOk(G.Night,G.Hour);
  P.N=Roll(G.Seed,G.Night,0x4e4c4954u)<.45f?3:2;P.Len=PacerLength(G.Seed,G.Night);P.bLured=L.bAct;
  P.Side=Roll(G.Seed,G.Night,0x53494445u)<.5f?-1:1;
  const FVector At=Tr->Position;
  const double D=PacerDistance(P.bNear,Roll(G.Seed,G.Night,0x44495354u));
  for(int32 I=0;I<4;++I)P.Lights[I]=At+FVector(P.Side*D,PacerHeight(P.bNear),20.*I);
  // HIVE-MARK2-20261203 (s47.hive.MarkWorld, 2.4 H): the Hive's pacer by the week: week 2 (a lure) three beside the truck and the fourth
  // waiting at the lure place; week 3 the fourth comes first and the three join it; week 4 the fourth stands over the truck; 28-29 three
  P.bMk=false;P.Mk=S47HiveMark::FMark();
  if(S47HiveMark::WorldOn()&&(L.bAct||HiveSaid(EKind::Pacer,G.Night)==1))
  {
   P.Mk=S47HiveMark::For(S47HiveMark::EChannel::Lights,G.Night,G.Seed,true,G.bLure);
   if(P.Mk.bShow&&P.Mk.Stage!=S47HiveMark::EStage::Three)
   {
    P.bMk=true;P.N=3;
    if(P.Mk.Stage!=S47HiveMark::EStage::Missing&&!P.bRig4)
    {
     if(!P.Rig4.IsValid())P.Rig4=MakeShared<FS47StrangeLights>();
     static S47StrangeLook::FTune Own4=[]{S47StrangeLook::FTune T=S47StrangeLook::Tune(ES47StrangeKind::Low);T.MaxLights=1;T.ShadowBudget=0;T.ReactM=0;return T;}();
     P.bRig4=P.Rig4->Build(M->Web.Get(),1,ES47StrangeKind::Low,TEXT("S47LurePacer4"),&Own4);
    }
    if(P.Mk.Stage!=S47HiveMark::EStage::Missing&&!P.bRig4)P.Mk.Stage=S47HiveMark::EStage::Missing; // (no rig for it: three, as at the end)
    if(P.Mk.Stage!=S47HiveMark::EStage::Missing)S47HiveMark::NoteShown(S47HiveMark::EChannel::Lights,G.Night);
   }
  }
  UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo tropes: pacer, night %d, %d lights, %s, %s, %.0f s"),G.Night,P.N,P.bNear?TEXT("near"):TEXT("far"),P.bLured?TEXT("leading to the lure"):TEXT("no place to lead to"),P.Len);
  return true;
 }
 void EndPacer(US47Main* M,bool bRecord)
 {
  FPacer& P=S().Pacer;
  if(!P.bOn)return;
  P.bOn=false;
  S47NightTally::End(S47LoudSlots::ESys::Trope,S47UfoTropes::Name(S47UfoTropes::EKind::Pacer),bRecord?TEXT("pacer finished"):TEXT("pacer ended"));
  if(P.bRig&&P.Rig.IsValid())P.Rig->Hide();
  if(P.bRig4&&P.Rig4.IsValid())P.Rig4->Hide();
  if(P.Body.IsValid())P.Body->Hide(); // UFO-BODIES-20261203
  if(P.Hum.IsValid())P.Hum->Stop(.5);
  if(M&&M->Omen){FS47OmenSource Src;Src.Id=TEXT("lure:pacer");M->Omen->Post(Src,0);}
  if(bRecord&&M&&M->Freeform)
  {
   const int32 Night=S().Night;
   Record(M,EKind::Pacer,Night,RecordOf(EKind::Pacer,S47Crosstalk::ClockWords(M->Freeform->Clock()),P.N,P.EndDeg,P.Side));
  }
 }
 void StepPacer(US47Main* M,double Dt,const FString& Area)
 {
  FPacer& P=S().Pacer;
  if(!P.bOn)return;
  FS47Truck* Tr=M->World&&M->World->bDriving?M->World->CabTruck():nullptr;
  // (another leg of the land is another frame: they are gone from it)
  if(Area!=P.Area){EndPacer(M,P.Age>20.);return;}
  if(!Tr&&!P.bDrop){P.bDrop=true;P.DropAge=0;}
  Dt=FMath::Clamp(Dt,0.,.1);P.Age+=Dt;
  const FVector At=Tr?Tr->Position:P.LastAt;
  if(Tr)
  {
   if(P.bHaveLast&&Dt>0){const FVector V=(At-P.LastAt)/Dt;P.Vel=FMath::Lerp(P.Vel,V,FMath::Min(1.,Dt*3.));}
   P.LastAt=At;P.bHaveLast=true;
   const FVector Flat(P.Vel.X,0,P.Vel.Z);
   if(Flat.Size()>1.5)P.Fwd=Flat.GetSafeNormal();
   P.Stopped=Flat.Size()<.8?P.Stopped+Dt:0;
  }
  // where they want to be: on the lure's side, ahead when the nose is on it
  FVector Lure=FVector::ZeroVector;bool bLure=false;
  {
   FLive L;bool bL=false,bAir=false;
   bLure=ActOf(S().Night,M->Freeform?M->Freeform->Clock():0,L,bL,bAir)&&Three(M,Area,L.ActX,L.ActZ,Lure);
  }
  const FVector Right(-P.Fwd.Z,0,P.Fwd.X);
  double Side=P.Side,Dot=0;
  if(bLure){const FVector U=FVector(Lure.X-At.X,0,Lure.Z-At.Z).GetSafeNormal();Dot=FVector::DotProduct(U,P.Fwd);Side=FVector::DotProduct(U,Right)>=0?1:-1;if(!P.bDrop)P.Side=int32(Side);}
  const double A=FMath::DegreesToRadians(PacerAngle(bLure,Dot));
  const FVector Dir=(P.Fwd*FMath::Cos(A)+Right*(Side*FMath::Sin(A))).GetSafeNormal();
  const double D=PacerDistance(P.bNear,Roll(P.Seed,0,0x44495354u));
  // the end: they have been with the truck long enough, the truck is near the place, or it has stood a while
  const bool bThere=bLure&&FVector2D(Lure.X-At.X,Lure.Z-At.Z).Size()<420.;
  if(!P.bDrop&&(P.Age>P.Len||bThere||P.Stopped>25.)){P.bDrop=true;P.DropAge=0;}
  double Show=FMath::Clamp(P.Age/4.,0.,1.);
  if(P.bDrop)
  {
   P.DropAge+=Dt;
   Show*=FMath::Clamp(1.-(P.DropAge-3.)/2.,0.,1.);
   if(P.DropAge>5.5){double Rx=0,Rz=0;if(RoadOfThree(Area,P.Lights[0],Rx,Rz)&&M->Freeform){double Mx=0,Mz=0,H=0;FString Ar;bool bD=false;if(S47FieldMap::Me(M,Mx,Mz,H,Ar,bD))P.EndDeg=FS47Places::AzimuthOf(Mx,Mz,Rx,Rz);}EndPacer(M,true);return;}
  }
  // HIVE-MARK2-20261203: the fourth light (index 3) and when the three come (week 3: behind the fourth)
  using S47HiveMark::EStage;
  const bool bFourth=P.bMk&&P.Mk.Stage!=EStage::Missing;
  const double Lead=P.bMk?S47HiveMark::FormationLead(P.Mk.Stage):0.;
  if(bFourth)
  {
   FVector2D Off;bool bHole=false;
   S47HiveMark::FormationSlot(P.Mk.Stage,3,Off,bHole);
   FVector Goal4=At+Dir*D-P.Fwd*(16.*(1.-Off.X))+Right*(Side*6.);
   Goal4.Y=At.Y+PacerHeight(P.bNear)+16.*Off.Y+3.*FMath::Sin(P.Age*.9);
   if(P.Mk.Stage==EStage::FourthFirst){FVector2D F0;S47HiveMark::FormationSlot(EStage::FourthFirst,0,F0,bHole);Goal4=At+Dir*D+P.Fwd*(16.*(-F0.X))+Right*(Side*6.);Goal4.Y=At.Y+PacerHeight(P.bNear)+16.*F0.Y;}
   else if(P.Mk.bOnPlayer)Goal4=At+FVector(0,PacerHeight(true)*.75,0); // over the truck
   else if(bLure&&P.Mk.Stage==EStage::Fourth)Goal4=Lure+FVector(0,PacerHeight(true)*.5,0); // waiting at the lure place, low
   if(bLure&&P.Mk.Stage==EStage::Fourth)P.Lights[3]=Goal4; // (it waits there: it does not fly to it)
   else if(P.bDrop)P.Lights[3]+=FVector(0,-14.*Dt*FMath::Min(1.,P.DropAge),0);
   else{P.Lights[3]+=P.Vel*Dt;P.Lights[3]=FMath::Lerp(P.Lights[3],Goal4,FMath::Min(1.,Dt/(P.Mk.bOnPlayer?1.2:2.2)));}
  }
  for(int32 I=0;I<P.N;++I)
  {
   FVector Goal=At+Dir*D-P.Fwd*(16.*I)+Right*(Side*6.*I);
   Goal.Y=At.Y+PacerHeight(P.bNear)+3.*FMath::Sin(P.Age*.7+I*2.1);
   if(P.bDrop)
   {
    // down below the ground line, and out: behind the ridge, or on ahead to the place
    const FVector Out=bThere?FVector(Lure.X-At.X,0,Lure.Z-At.Z).GetSafeNormal():Dir;
    P.Lights[I]+=Out*(40.*Dt)+FVector(0,-(12.+4.*I)*Dt*FMath::Min(1.,P.DropAge),0);
    continue;
   }
   // they keep the truck's speed (its velocity carried), and settle on where they want to be
   P.Lights[I]+=P.Vel*Dt;
   P.Lights[I]=FMath::Lerp(P.Lights[I],Goal,FMath::Min(1.,Dt/2.2));
  }
  if(P.bRig&&P.Rig.IsValid())
  {
   TArray<FS47StrangeLights::FSlot> Slots;TArray<FVector> Ats;TArray<double> Shows;
   for(int32 I=0;I<3;++I)
   {
    FS47StrangeLights::FSlot Sl;Sl.Seed=P.Seed+I*17;
    // (HIVE-MARK2: week 3 the three wait behind the fourth; unmarked as before)
    if(I<P.N){Sl.At=P.Lights[I];Sl.Show=P.bMk&&Lead>0?Show*FMath::Clamp((P.Age-Lead)/4.,0.,1.):Show;Sl.Size=P.bNear?1.1:2.6;Sl.Role=0;}
    Slots.Add(Sl);Ats.Add(Sl.At);Shows.Add(Sl.Show);
   }
   const bool bLowFx=M->Flow&&M->Flow->Graphics.Effects==0,bCalm=M->Flow&&M->Flow->bCalmFlash;
   P.Rig->Frame(Slots,M->Player->EyeUE(),M->Player->ForwardUE(),P.Age,bLowFx,bCalm);
   // UFO-BODIES-20261203 (s47.craft.Bodies 1): the lights sit on one dark body (by the pacer's seed) at their centre, along their line
   // and as long as it; the lights, their path and the sight on them are as before. 0: no body.
   if(S47CraftBody::On()&&P.N>0)
   {
    if(!P.Body.IsValid())P.Body=MakeShared<FS47CraftBody>();
    FVector Mid=FVector::ZeroVector;for(int32 I=0;I<P.N;++I)Mid+=P.Lights[I];Mid/=P.N;
    const FVector Span=P.Lights[0]-P.Lights[P.N-1];
    FS47CraftBody::FFrame Bf;Bf.CentreUE=S47Three::ToUE(Mid);
    Bf.ForwardUE=S47Three::DirToUE(FVector(Span.X,0,Span.Z).Size()>1.?FVector(Span.X,0,Span.Z):P.Fwd);
    Bf.SizeM=FVector(Span.X,0,Span.Z).Size()+(P.bNear?7.:10.);Bf.Seconds=P.Age;Bf.Lamp=FLinearColor(1.f,.42f,.16f);
    // each light (its glow's half size) under the belly or outside the footprint, the fourth too when it flies
    for(int32 I=0;I<P.N;++I)Bf.Lights.Add(FVector4(S47Three::ToUE(P.Lights[I]),(P.bNear?1.1:2.6)*50.));
    if(bFourth)Bf.Lights.Add(FVector4(S47Three::ToUE(P.Lights[3]),(P.bNear?1.1:2.6)*40.));
    Bf.Opacity=Slots[0].Show;Bf.BankDeg=4.*FMath::Sin(P.Age*.35);
    P.Body->Show(M->Web.Get(),uint32(P.Seed),Bf);
   }
   else if(P.Body.IsValid())P.Body->Hide();
   if(bFourth&&P.bRig4&&P.Rig4.IsValid())
   {
    // the fourth: first in week 3 (no lead of its own), a little smaller; at the lure place it stays when the three drop
    const bool bStays=P.Mk.Stage==EStage::Fourth&&bLure;
    double Show4=FMath::Clamp(P.Age/4.,0.,1.);
    if(P.bDrop&&!bStays)Show4*=FMath::Clamp(1.-(P.DropAge-3.)/2.,0.,1.);
    FS47StrangeLights::FSlot Sl4;Sl4.Seed=P.Seed+3*17;Sl4.At=P.Lights[3];Sl4.Show=Show4;Sl4.Size=(P.bNear?1.1:2.6)*.8;Sl4.Role=0;
    P.Rig4->Frame({Sl4},M->Player->EyeUE(),M->Player->ForwardUE(),P.Age,bLowFx,bCalm);
    Ats.Add(Sl4.At);Shows.Add(Sl4.Show);
   }
   if(P.Hum.IsValid())P.Hum->Frame(M,Show>0,Ats,Shows,S47Three::ToThree(M->Player->EyeUE()),Dt);
  }
  // a real source for the gear and the compass (the lamp, the radio, the needle read it)
  if(M->Omen&&Show>.05&&(P.PostIn-=Dt)<=0)
  {
   P.PostIn=.3;
   FS47OmenSource Src;Src.Id=TEXT("lure:pacer");Src.At=P.Lights[0];Src.Severity=P.bNear?.5:.3;Src.Reach=P.bNear?240.:520.;
   M->Omen->Post(Src,1.);
  }
  // RUMBLE: Low .25 1.0 when the lights first match the truck's speed (S47Rumble::Low)
  if(P.Age>4.&&P.Age-Dt<=4.)S47Rumble::Pulse(M,.25f,1.f,S47Rumble::Low);
 }

 // #4 the radio sweep
 bool BeginRadio(US47Main* M,const FGate& G,const FLive& L)
 {
  if(!M->CarRadio.IsValid()||!M->World||!M->World->CabTruck())return false;
  FRadio& R=S().Radio;
  double Az=Roll(G.Seed,G.Night,0x52414449u)*360.;
  if(L.bAct&&L.bMe)Az=FS47Places::AzimuthOf(L.Px,L.Pz,L.ActX,L.ActZ);
  R.StopKHz=DialFor(Az);R.Pattern=L.Pattern;R.Period=FMath::Max(.3,L.Period);R.Age=0;R.bKeyed=false;R.LastStep=-1;R.bOn=true;
  S47M1::WakeCarRadio(M,SweepS+KeyS+.6);
  M->CarRadio->Carrier(SweepS+KeyS+.4);
  UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo tropes: the truck radio sweeps, night %d, stops at %.0f kHz (bearing %.0f)"),G.Night,R.StopKHz,Az);
  return true;
 }
 void StepRadio(US47Main* M,double Dt)
 {
  FRadio& R=S().Radio;
  if(!R.bOn)return;
  R.Age+=FMath::Clamp(Dt,0.,.1);
  US47Audio* A=M->Audio.Get();
  const int32 Step=int32(FMath::Min(R.Age,SweepS)/(SweepS/9.));
  if(Step!=R.LastStep&&R.Age<SweepS&&A)
  {
   // each station a click of the knob and a crackle
   R.LastStep=Step;
   FS47Sound C;C.Gain=.16f;C.Rate=1.f+.05f*Step;A->Sfx(TEXT("click"),C);
   if(Step%2==1){FS47Sound K;K.Gain=.22f;A->Sfx(A->Or(TEXT("radio_crackle_short"),TEXT("click")),K);}
  }
  if(!R.bKeyed&&R.Age>=SweepS&&A)
  {
   R.bKeyed=true;
   // the carrier's own beat, through the cab's speaker
   const TSharedPtr<FS47AudioNode> Spk=A->RadioIn();
   S47Crosstalk::Marks(R.Pattern,R.Period,1.f,1e-3,KeyS,[A,Spk](const S47SignalBasis::FSound& X){A->Beep(X.Hz,X.Len,.08f,float(X.At),X.Wave,Spk);});
   if(M->Omen){FS47OmenSource Src;Src.Id=TEXT("lure:radio");Src.At=M->Player->Pos;Src.Severity=.3;Src.Reach=20;M->Omen->Post(Src,KeyS);}
   // RUMBLE: Tick .2 .1 on the stop (S47Rumble::Tick)
   S47Rumble::Pulse(M,.2f,.1f,S47Rumble::Tick);
  }
  if(R.Age>=SweepS+KeyS)
  {
   R.bOn=false;
   S47NightTally::End(S47LoudSlots::ESys::Trope,S47UfoTropes::Name(S47UfoTropes::EKind::RadioSweep),TEXT("radio sweep finished"));
   if(M->Freeform)Record(M,EKind::RadioSweep,S().Night,RecordOf(EKind::RadioSweep,S47Crosstalk::ClockWords(M->Freeform->Clock()),int32(FMath::RoundToDouble(R.StopKHz/10.)*10.)));
  }
 }

 // #8 the dogs
 bool BeginDogs(US47Main* M,const FGate& G,const FLive& L)
 {
  US47Audio* A=M->Audio.Get();
  if(!A||!A->Ctx.IsValid()||!L.bMe)return false;
  if(S47Cryptid::Quiet())return false; // CRYPTID-QUIET-20261203: no wave of dogs in a cryptid's quiet
  const double Way=L.bAct?FS47Places::AzimuthOf(L.Px,L.Pz,L.ActX,L.ActZ):Roll(G.Seed,G.Night,0x444f4757u)*360.;
  TArray<FVector2D> Ats;TArray<double> Whens;
  // HIVE-MARK2-20261203 (s47.hive.MarkWorld, 2.4 I): the Hive's wave by the week: week 1 three yards one after another and then
  // nothing; week 2 three along the bearing and a fourth too early from a yard off the line, toward the lure place; week 3 that one
  // first; week 4 the fourth is the dog nearest the player, and it does not bark: it whimpers and lies down; 28-29 three
  TArray<uint8> Whimper;TArray<float> BarkRate;
  bool bMarked=false;
  if(S47HiveMark::WorldOn()&&(L.bAct||HiveSaid(EKind::DogWave,G.Night)==1))
  {
   using S47HiveMark::EStage;
   const S47HiveMark::FMark DogMk=S47HiveMark::ForAct(S47HiveMark::EChannel::Dogs,G.Night,G.Seed,true);
   const bool bBackground=DogMk.Stage==EStage::Three&&!S47HiveMark::Refused(S47HiveMark::EChannel::Dogs,G.Night); // (the week-one three: the background, not the mark; MARK-FEWER-20261203: none when the dogs are cut, the wave barks as before)
   if(DogMk.bShow||bBackground)
   {
    S47HiveMark::FBark Barks[4];int32 NB=0;
    S47HiveMark::DogBarks(DogMk.Stage,1.35,Barks,NB);
    const FVector2D Me2(L.Px,L.Pz),W2=WayVec(Way),Sd(-W2.Y,W2.X);
    const double SideK=Roll(G.Seed,G.Night,0x53494445u)<.5f?-1.:1.;
    int32 OnLine=0;
    for(int32 I=0;I<NB;++I)
    {
     const S47HiveMark::FBark& B=Barks[I];
     FVector2D At2;
     if(B.bWhimper)At2=Me2+Sd*(SideK*14.)+W2*6.;                       // the nearest yard to the player
     else if(B.bOff)At2=Me2+W2*240.-Sd*(SideK*110.);                     // off the line, on toward the lure place
     else{At2=Me2+W2*(-90.+OnLine*85.)+Sd*(SideK*38.);++OnLine;}             // along the bearing, past the player
     Ats.Add(At2);Whens.Add(B.T);Whimper.Add(B.bWhimper?1:0);BarkRate.Add(S47HiveMark::RateOf(B.Cents));
    }
    bMarked=NB>0;
    if(bMarked&&!bBackground&&DogMk.Stage!=EStage::Missing)S47HiveMark::NoteShown(S47HiveMark::EChannel::Dogs,G.Night);
   }
  }
  if(!bMarked)WavePoints(FVector2D(L.Px,L.Pz),Way,G.Seed+G.Night*7,Ats,Whens);
  FVector Last=M->Player->Pos;
  for(int32 I=0;I<Ats.Num();++I)
  {
   FVector At;if(!Three(M,L.Area,Ats[I].X,Ats[I].Y,At))return false;
   At.Y+=.6;Last=At;
   const double Dist=FVector2D(Ats[I].X-L.Px,Ats[I].Y-L.Pz).Size();
   FS47Sound O;O.At=At;O.When=float(Whens[I]);O.Gain=float(FMath::Clamp(.75-Dist/700.,.22,.7));O.Rate=.94f+.1f*Roll(G.Seed,I,0x52415445u);O.Lp=float(FMath::Lerp(3600.,1500.,FMath::Clamp(Dist/260.,0.,1.)));
   if(bMarked&&Whimper.IsValidIndex(I)&&Whimper[I])
   {
    // a whine, high and short, twice, and then nothing more from that yard
    FS47Sound Wn=O;Wn.Rate=1.75f;Wn.Gain=O.Gain*.35f;Wn.Dur=.3f;Wn.Lp=2200.f;A->Sfx(TEXT("dog0"),Wn);
    Wn.When+=.55f;Wn.Rate=1.6f;Wn.Gain*=.7f;A->Sfx(TEXT("dog0"),Wn);
    continue;
   }
   if(bMarked&&BarkRate.IsValidIndex(I))O.Rate*=BarkRate[I]; // (the fourth a quarter tone low)
   A->Sfx(I%2?TEXT("dog1"):TEXT("dog0"),O);
   // some yards bark twice (never in the mark: one bark a yard)
   if(!bMarked&&Roll(G.Seed,I,0x54574943u)<.45f){FS47Sound O2=O;O2.When+=.38f+.2f*Roll(G.Seed,I,0x54574f32u);O2.Gain*=.8f;O2.Dur=.45f;A->Sfx(I%2?TEXT("dog0"):TEXT("dog1"),O2);}
  }
  const double End=Whens.Num()?Whens.Last()+1.2:2.;
  TWeakObjectPtr<US47Main> WM=M;const FVector EndAt=Last;
  A->Ctx->SetTimeout(End,[WM,EndAt]
  {
   if(!WM.IsValid())return;
   // then none of them bark: the night goes still a while, and the animals' reader has it with its way
   S47Felt::Hush(WM.Get(),9.);
   if(WM->Omen)WM->Omen->Felt(ES47OmenChannel::Animals,TEXT("the dogs barked one yard after another, going away"),true,EndAt,true);
  });
  const int32 Night=G.Night;const FString Text=RecordOf(EKind::DogWave,S47Crosstalk::ClockWords(L.Clock),0,Way);
  A->Ctx->SetTimeout(End+4.,[WM,Night,Text]{if(WM.IsValid())Record(WM.Get(),EKind::DogWave,Night,Text);S47NightTally::End(S47LoudSlots::ESys::Trope,S47UfoTropes::Name(S47UfoTropes::EKind::DogWave),TEXT("dog wave finished"));});
  UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo tropes: dog wave, night %d, toward %.0f (%s), %.1f s"),G.Night,Way,L.bAct?TEXT("tonight's act"):TEXT("the seed's way"),End);
  return true;
 }

 // #9 the shadow band
 UMaterialInterface* BandMaterial()
 {
  static const TCHAR* Pkg=TEXT("/Game/FarmBuildings/Materials/M_Farm_GroundBand");
  return FPackageName::DoesPackageExist(Pkg)?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FarmBuildings/Materials/M_Farm_GroundBand.M_Farm_GroundBand"),nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
 }
 bool BeginShadow(US47Main* M,const FGate& G,const FLive& L)
 {
  if(!L.bMe||!M->Web)return false;
  UMaterialInterface* Mat=BandMaterial();
  if(!Mat){UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo tropes: no ground band material in this build; no shadow"));return false;}
  FShadow& Sh=S().Shadow;
  // it comes from where the lure pointed, over the player and on
  Sh.WayDeg=L.bAct?FS47Places::AzimuthOf(L.ActX,L.ActZ,L.Px,L.Pz):Roll(G.Seed,G.Night,0x57415953u)*360.;
  Sh.From=FVector2D(L.Px,L.Pz);Sh.Leg=L.Area;Sh.Age=0;Sh.HushIn=0;Sh.bPulsed=false;
  auto* Mid=UMaterialInstanceDynamic::Create(Mat,M->Web.Get());
  Mid->SetVectorParameterValue(TEXT("Tint"),FLinearColor(0,0,0,1));Mid->SetScalarParameterValue(TEXT("Opacity"),0.f);
  auto* D=NewObject<UDecalComponent>(M->Web.Get());
  D->SetDecalMaterial(Mid);D->DecalSize=FVector(6000.,BandWide*50.,BandLong*50.);D->SetFadeScreenSize(0.f);D->SortOrder=50;
  D->SetupAttachment(M->Web->GetRootComponent());D->RegisterComponent();
  Sh.Decal=D;Sh.Mid=Mid;Sh.bOn=true;
  UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo tropes: shadow band, night %d, moving %.0f over the player (a lure let go)"),G.Night,Sh.WayDeg);
  return true;
 }
 void EndShadow(US47Main* M,bool bRecord)
 {
  FShadow& Sh=S().Shadow;
  if(!Sh.bOn)return;
  Sh.bOn=false;
  S47NightTally::End(S47LoudSlots::ESys::Trope,S47UfoTropes::Name(S47UfoTropes::EKind::ShadowPass),bRecord?TEXT("shadow finished"):TEXT("shadow ended"));
  if(UDecalComponent* D=Sh.Decal.Get())if(!IsEngineExitRequested())D->DestroyComponent();
  Sh.Decal.Reset();Sh.Mid.Reset();
  if(bRecord&&M&&M->Freeform)Record(M,EKind::ShadowPass,S().Night,RecordOf(EKind::ShadowPass,S47Crosstalk::ClockWords(M->Freeform->Clock()),0,Sh.WayDeg));
 }
 void StepShadow(US47Main* M,double Dt)
 {
  FShadow& Sh=S().Shadow;
  if(!Sh.bOn)return;
  Sh.Age+=FMath::Clamp(Dt,0.,.1);
  UDecalComponent* D=Sh.Decal.Get();
  if(!D||!M->Web||M->Web->Area()!=Sh.Leg||Sh.Age>BandLen()){EndShadow(M,Sh.Age>BandLen()*.4);return;}
  const FVector2D C=BandAt(Sh.From,Sh.WayDeg,Sh.Age);
  const FVector2D W=WayVec(Sh.WayDeg),Long(-W.Y,W.X);
  FVector Mid3,Tip3;
  if(!Three(M,Sh.Leg,C.X,C.Y,Mid3)||!Three(M,Sh.Leg,C.X+Long.X*10.,C.Y+Long.Y*10.,Tip3)){EndShadow(M,false);return;}
  const FVector A3=Tip3-Mid3;
  const double Deg=FMath::RadiansToDegrees(FMath::Atan2(A3.Z,A3.X))-90.;
  D->SetWorldLocationAndRotation(S47Three::ToUE(Mid3),FRotator(-90.,Deg,90.));
  if(UMaterialInstanceDynamic* Mi=Sh.Mid.Get())Mi->SetScalarParameterValue(TEXT("Opacity"),float(.92*BandOpacity(Sh.Age)));
  // the crickets stop under it, and only there
  double Px=0,Pz=0,H=0;FString Ar;bool bD=false;
  const bool bMe=S47FieldMap::Me(M,Px,Pz,H,Ar,bD);
  const double Off=bMe?FMath::Abs(FVector2D::DotProduct(FVector2D(Px,Pz)-C,W)):1e9;
  if(Off<BandWide*1.6&&(Sh.HushIn-=Dt)<=0){Sh.HushIn=2.;S47Felt::Hush(M,3.);}
  if(Off<BandWide*.5&&!Sh.bPulsed){Sh.bPulsed=true;S47Rumble::Pulse(M,.35f,2.5f,S47Rumble::Low);}
 }

 // #11 the miles after a taking
 void Odo(US47Main* M,const FGate& G,const FLive& L)
 {
  FS47FreeformSession& F=*M->Freeform;
  double Miles=OdoMiles(G.Seed,G.TakenOn);
  // the dash's whole reading never shows 47 just after the jump either: a tenth more until it does not
  if(M->World)
  {
   const auto Shows47=[](double V){return FString::Printf(TEXT("%.1f"),FMath::FloorToDouble(V*10.+1e-6)/10.).Contains(TEXT("47"));};
   for(int32 I=0;I<200&&(Shows47(S47_ODOMETER_OUT+M->World->Odometer()+Miles)||Shows47(Miles));++I)Miles+=.1;
   M->World->AddMiles(Miles);
  }
  double Az=0;
  if(L.bMe)
  {
   Book().Wake.Add(G.Night,FVector2D(L.Px,L.Pz));
   Az=FS47Places::AzimuthOf(S47StrikeField::SaroX,S47StrikeField::SaroZ,L.Px,L.Pz);
   if(F.Places&&FVector2D::Distance(FVector2D(L.Px,L.Pz),FVector2D(S47StrikeField::SaroX,S47StrikeField::SaroZ))>250.)
    F.Places->AddCarFix(S47StrikeField::SaroX,S47StrikeField::SaroZ,Az,MilesLine,L.Clock,F.Day());
  }
  Record(M,EKind::OdoMiles,G.Night,RecordOf(EKind::OdoMiles,S47Crosstalk::ClockWords(L.Clock),0,Az,Miles));
  if(M->Audio){FS47Sound T;T.Gain=.14f;T.Rate=.7f;M->Audio->Sfx(TEXT("click"),T);}
  UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo tropes: odometer, night %d: %.1f miles nobody drove; woke at %.0f %.0f"),G.Night,Miles,L.Px,L.Pz);
 }

 // #12 the visit while asleep at SARO
 FString HumBuffer(US47Audio* A)
 {
  static const TCHAR* Key=TEXT("ufotrope:hum");
  if(!A||!A->Ctx.IsValid())return FString();
  if(A->Buf.Contains(Key))return Key;
  const double Hz=A->Ctx->SampleRate;const int32 N=int32(Hz);
  TSharedRef<FS47AudioBuffer> B=A->Ctx->CreateBuffer(1,N,A->Ctx->SampleRate);
  float* Dd=B->GetChannelData(0);
  // a second of whole cycles: two low notes three cycles apart that beat, and a thin one an octave over
  for(int32 I=0;I<N;++I){const double T=I/double(Hz);Dd[I]=float(.42*FMath::Sin(2*UE_DOUBLE_PI*38*T)+.42*FMath::Sin(2*UE_DOUBLE_PI*41*T)+.12*FMath::Sin(2*UE_DOUBLE_PI*76*T));}
  A->Buf.Add(Key,B);
  return Key;
 }
 void EndSleep(US47Main* M)
 {
  FSleep& Sl=S().Sleep;
  if(!Sl.bOn)return;
  Sl.bOn=false;
  S47NightTally::End(S47LoudSlots::ESys::Trope,S47UfoTropes::Name(S47UfoTropes::EKind::SleepVisit),TEXT("sleep visit ended"));
  if(Sl.Body.IsValid()&&Sl.Body->bBuilt&&!IsEngineExitRequested())Sl.Body->Apply(false,Sl.Feet,0,0,0,0,0,FS47PaleBody::EPose::Listen);
  if(UPointLightComponent* Lt=Sl.Light.Get())if(!IsEngineExitRequested())Lt->DestroyComponent();
  Sl.Light.Reset();
  if(M&&M->Player&&M->Player->ViewLayerOwner==&Sl){M->Player->ViewLayer=nullptr;M->Player->ViewLayerOwner=nullptr;}
  if(M&&IsValid(M->Audio)&&Sl.bHum)M->Audio->Stop(TEXT("ufotropeHum"),.8f);
  Sl.bHum=false;
 }
 void StepSleep(US47Main* M,double Dt)
 {
  FSleep& Sl=S().Sleep;
  if(!Sl.bOn)return;
  Sl.Age+=FMath::Clamp(Dt,0.,.1);
  // off the cot: it is over, nothing spent, nothing written
  if(!M->Player||FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(Sl.Lay.X,Sl.Lay.Z))>1.){EndSleep(M);if(M->UI)M->UI->Fade(false);return;}
  // 0 the dark; 2.4 the eyes open on it; 10.5 the light floods, the dark again; 12.5 the sleep itself
  if(Sl.Age>=2.4&&!Sl.bShown)
  {
   Sl.bShown=true;
   if(M->UI)M->UI->Fade(false);
   if(US47Audio* A=M->Audio.Get()){const FString Key=HumBuffer(A);if(!Key.IsEmpty()){FS47Sound O;O.Gain=.55f;O.bLoop=true;O.Lp=300.f;A->LoopSfx(TEXT("ufotropeHum"),Key,O);Sl.bHum=true;}}
   S47Felt::Hush(M,10.);
  }
  if(Sl.bShown&&Sl.Body.IsValid()&&Sl.Body->bBuilt)
  {
   const double Toward=FMath::Atan2(M->Player->Pos.Z-Sl.Feet.Z,M->Player->Pos.X-Sl.Feet.X);
   // it stands; once, late, the head goes a little to one side
   const double Head=Toward+(Sl.Age>7.?.25*FMath::Min(1.,(Sl.Age-7.)/1.5):0.);
   Sl.Body->Apply(Sl.Age<10.8,Sl.Feet,Toward,Head,0,0,Sl.Age,FS47PaleBody::EPose::Listen);
  }
  if(UPointLightComponent* Lt=Sl.Light.Get())
  {
   const double Flood=Sl.Age>10.?FMath::Clamp((Sl.Age-10.)/.5,0.,1.):0.;
   const double Flick=.82+.18*FMath::Sin(Sl.Age*23.)*FMath::Sin(Sl.Age*5.3);
   Lt->SetIntensity(float((Sl.bShown?1.:0.)*(70.*Flick+900.*Flood)));
  }
  if(Sl.Age>=10.5&&Sl.Age-Dt<10.5)
  {
   // RUMBLE: Low .5 1.2 as the light floods (S47Rumble::Low)
   S47Rumble::Pulse(M,.5f,1.2f,S47Rumble::Low);
   if(M->UI)M->UI->Fade(true);
  }
  if(Sl.Age>=12.5&&!Sl.bThen)
  {
   Sl.bThen=true;
   TFunction<void()> Then=MoveTemp(Sl.Then);
   FState& St=S();
   EndSleep(M);
   // the sleep itself, under the dark still: spent and written down only if it is had (SleepAccepted); refused, the screen comes back
   St.SleepOwed=St.Night;
   if(Then)Then();
   if(St.SleepOwed){St.SleepOwed=0;if(M->UI)M->UI->Fade(false);}
  }
 }

 // RETRACE-20261205 (N-68): the low light on yesterday's route
 bool RetraceThree(const FString& Area,const FVector2D& At,FVector& Out)
 {
  if(Area.IsEmpty()||Area==TEXT("roswell")||Area==TEXT("room6"))return false;
  const FVector P=S47OpenLand::FromRoad(Area,At.X,At.Y);
  // on the ground's height along the road, three metres up (a car's lamps, a little high)
  Out=FVector(P.X,S47Legs::ORIGINS(Area).Y+S47RoadTerrain::SurfaceY(At.X,At.Y)+3.,P.Z);
  return !Out.ContainsNaN();
 }
 bool BeginRetrace(US47Main* M,int32 Night,int32 Seed,const TArray<FRoutePt>& Route,bool bForced)
 {
 if(!bForced&&FS47NightLog::DarkBefore(Night))return false; // N-76: no light on yesterday's route after a dark night
  FState& St=S();FRetrace& R=St.Retrace;
  if(!M||!M->Web||!M->Freeform||Route.Num()<4)return false;
  if(!R.Rig.IsValid())R.Rig=MakeShared<FS47StrangeLights>();
  if(!R.bRig)
  {
   static S47StrangeLook::FTune Own=[]{S47StrangeLook::FTune T=S47StrangeLook::Tune(ES47StrangeKind::Low);T.MaxLights=1;T.ShadowBudget=0;T.ReactM=0;return T;}();
   R.bRig=R.Rig->Build(M->Web.Get(),1,ES47StrangeKind::Low,TEXT("S47Retrace"),&Own);
   if(!R.bRig)return false;
  }
  R.Route=Route;R.bOn=true;R.bDrop=false;R.bStop=false;R.Age=0;R.DropAge=0;R.Night=Night;R.Seed=Seed*37+Night;
  R.StartClock=M->Freeform->Clock();R.Len=RetraceLength(Route);R.At=FVector2D(Route[0].X,Route[0].Z);
  S47NightTally::Keep(S47LoudSlots::ESys::Light,Night,TEXT("retrace"),true,FMath::Max(120.,R.Len+30.));
  FVector2D Stop;double StopS=0;
  const bool bStop=LongestStop(Route,Stop,StopS);
  // (again at its start, only when no lure place is pinned tonight: a pin of the Hive's is never overwritten; F10 leaves it alone)
  if(bStop&&!bForced&&!Book().Lure.Contains(Night)&&!FS47NightLog::DarkBefore(Night))SetLurePlace(Night,Stop.X,Stop.Y);
  if(!bForced)
  {
   Routes().LastRetrace=Night;
   NoteWatched(Night,TEXT("retrace"));
   NoteStudy(Night,S47Dossier::EStudy::Route,M->Freeform->Clock(),bStop?&Stop:nullptr); // STUDY-20261205 (N-74a): in the log (it took the night above)
   M->RequestAutosave();
  }
  if(bStop){UE_LOG(LogS47UfoTropes,Display,TEXT("S47: retrace: last night's route, %.1f km, stopping %.0f s where the player stood %.0f min (night %d, lure place %.0f, %.0f)%s"),RouteKm(Route),StopS*StopScale,StopS/60.,Night,Stop.X,Stop.Y,bForced?TEXT(" (F10)"):TEXT(""));}
  else{UE_LOG(LogS47UfoTropes,Display,TEXT("S47: retrace: last night's route, %.1f km, no stop of three minutes on it (night %d)%s"),RouteKm(Route),Night,bForced?TEXT(" (F10)"):TEXT(""));}
  return true;
 }
 void EndRetrace()
 {
  FRetrace& R=S().Retrace;
  if(!R.bOn)return;
  R.bOn=false;R.Route.Reset();
  S47NightTally::End(S47LoudSlots::ESys::Light,TEXT("retrace"),TEXT("retrace ended"));
  if(R.bRig&&R.Rig.IsValid())R.Rig->Hide();
 }
 void StepRetrace(US47Main* M,double Dt,const FString& Area)
 {
  FRetrace& R=S().Retrace;
  if(!R.bOn)return;
  if(!RetraceOn()||!M->Freeform||!M->Player){EndRetrace();return;}
  Dt=FMath::Clamp(Dt,0.,.1);R.Age+=Dt;
  // on the game clock: the truck's own pace (a rest or a sleep runs it past its end)
  const double T=M->Freeform->Clock()-R.StartClock;
  FVector2D At;bool bStopped=false;
  const bool bOnRoute=RetraceAt(R.Route,T,At,bStopped)&&T<R.Len;
  // past 01:30 it goes, wherever it is
  if(!R.bDrop&&(!bOnRoute||FS47Happenings::NightHour(M->Freeform->Clock())>=25.5)){R.bDrop=true;R.DropAge=0;}
  if(!R.bDrop)R.At=At;
  if(bStopped!=R.bStop){R.bStop=bStopped;UE_LOG(LogS47UfoTropes,Verbose,TEXT("S47: retrace: %s"),bStopped?TEXT("stands"):TEXT("moves on"));}
  double Px=0,Pz=0,H=0;FString Ar;bool bD=false;
  const bool bMe=S47FieldMap::Me(M,Px,Pz,H,Ar,bD);
  const double Dist=bMe?FVector2D::Distance(R.At,FVector2D(Px,Pz)):1e9;
  // never under 300 m: nearer, it is below the ground line
  const double Near=RetraceShow(Dist);
  double Show=Near*FMath::Clamp(R.Age/4.,0.,1.);
  double Sink=(1.-Near)*8.;
  if(R.bDrop)
  {
   R.DropAge+=Dt;
   Show*=FMath::Clamp(1.-R.DropAge/3.,0.,1.);Sink+=4.*R.DropAge;
   if(R.DropAge>3.2){UE_LOG(LogS47UfoTropes,Display,TEXT("S47: retrace: the light went down at the end of the route (night %d, %.0f s)"),R.Night,T);EndRetrace();return;}
  }
  FVector Three;
  if(!R.bRig||!R.Rig.IsValid())return;
  if(!bMe){R.Rig->Hide();return;} // (review: without the player's place the 300 m rule cannot be held: not shown)
  if(!RetraceThree(Area,R.At,Three)){R.Rig->Hide();return;}
  Three.Y-=Sink;
  FS47StrangeLights::FSlot Sl;Sl.Seed=R.Seed;Sl.At=Three;Sl.Show=Show;Sl.Size=3.;Sl.Role=0;Sl.Color=FLinearColor(1.f,.86f,.62f);
  const bool bLowFx=M->Flow&&M->Flow->Graphics.Effects==0,bCalm=M->Flow&&M->Flow->bCalmFlash;
  R.Rig->Frame({Sl},M->Player->EyeUE(),M->Player->ForwardUE(),R.Age,bLowFx,bCalm);
 }
 // at dusk: is tonight the light's night? (from the saved book alone, so a Continue answers the same); then its stop is the lure place
 void PlanRetrace(const FGate& G)
 {
  FState& St=S();
  if(St.RetracePlanned==G.Night||G.Hour<19.)return;
  St.RetracePlanned=G.Night;St.bRetraceTonight=false;
  const FRouteBook& B=Routes();
  if(!RetraceOn()||B.PrevNight!=G.Night-1||B.Prev.Num()<4)return;
  if(!RetraceNightOk(G.Night,G.TakenOn,HiveSaid(EKind::Pacer,G.Night)==1,HiveSaid(EKind::AnswerBearing,G.Night)==1,Shown(EKind::Pacer,G.Night)))return;
  if(!RetraceDue(G.Night,G.Week,B.LastRetrace,B.PrevDrove/60.)&&B.LastRetrace!=G.Night)return;
  St.bRetraceTonight=true;
  FVector2D Stop;double StopS=0;
  if(LongestStop(B.Prev,Stop,StopS)&&!Book().Lure.Contains(G.Night)&&!FS47NightLog::DarkBefore(G.Night)) // (never over a lure place the Hive pinned)
  {
   SetLurePlace(G.Night,Stop.X,Stop.Y);
   UE_LOG(LogS47UfoTropes,Display,TEXT("S47: retrace: tonight's lure place is where the player stood %.0f min last night (night %d, %.0f, %.0f)"),StopS/60.,G.Night,Stop.X,Stop.Y);
  }
 }

 void Reset(US47Main* M)
 {
  FState& St=S();
  if(St.Sleep.bOn&&M&&M->UI)M->UI->Fade(false); // (a visit cut off: the screen comes back)
  EndPacer(M,false);EndShadow(M,false);EndSleep(M);
  if(St.Radio.bOn){St.Radio.bOn=false;S47NightTally::End(S47LoudSlots::ESys::Trope,S47UfoTropes::Name(S47UfoTropes::EKind::RadioSweep),TEXT("stopped"));}
  S47NightTally::End(S47LoudSlots::ESys::Trope,S47UfoTropes::Name(S47UfoTropes::EKind::DogWave),TEXT("stopped"));
  EndRetrace();
  const FPacer Keep=St.Pacer;const TSharedPtr<FS47PaleBody> KeepBody=St.Sleep.Body;const TSharedPtr<FS47StrangeLights> KeepRetrace=St.Retrace.Rig;const bool bKeepRetrace=St.Retrace.bRig;
  St=FState();
  // (the rig, its sound and the body stay built for the scene they were made in)
  St.Pacer.Rig=Keep.Rig;St.Pacer.bRig=Keep.bRig;St.Pacer.Rig4=Keep.Rig4;St.Pacer.bRig4=Keep.bRig4;St.Pacer.Hum=Keep.Hum;St.Sleep.Body=KeepBody;
  St.Retrace.Rig=KeepRetrace;St.Retrace.bRig=bKeepRetrace; // RETRACE-20261205
 }
}

// ---------------------------------------------------------------- the step
void S47UfoTropes::Step(US47Main* M,double Dt)
{using namespace S47UfoTropesLocal;
 S47HiveMarkWorld::Step(M,Dt); // HIVE-MARK2-20261203: the map's pencil in week 4 (behind s47.hive.MarkWorld)
 FState& St=S();
 if(!M||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||!M->Player||!FMath::IsFinite(Dt))
 {
  if(St.Session){Reset(M);}
  return;
 }
 FS47FreeformSession& F=*M->Freeform;
 if(St.Main!=M||St.Session!=&F||St.SessionSeed!=F.Seed())
 {
  const bool bNewMain=St.Main!=M;
  Reset(M);
  if(bNewMain){St.Pacer.Rig.Reset();St.Pacer.bRig=false;St.Pacer.Rig4.Reset();St.Pacer.bRig4=false;St.Pacer.Hum.Reset();St.Sleep.Body.Reset();St.Retrace.Rig.Reset();St.Retrace.bRig=false;}
  St.Main=M;St.Session=&F;St.SessionSeed=F.Seed();
 }
 const FString Area=M->Web?M->Web->Area():FString();
 StepPacer(M,Dt,Area);StepRadio(M,Dt);StepShadow(M,Dt);StepSleep(M,Dt);StepRetrace(M,Dt,Area);
 if((St.Look-=Dt)>0)return;
 St.Look=.5;
 FGate Base;FLive L;
 if(!Gather(M,Base,L))return;
 if(Base.Night!=St.Night)
 {
  // a new night: what was done is done; a pacer still out goes now
  if(St.Night>0){EndPacer(M,true);EndShadow(M,true);EndRetrace();}
  St.Night=Base.Night;St.Spent=0;for(bool& B:St.bDone)B=false;
 }
 // RETRACE-20261205 (N-68): the route is kept (driving at night), and at dusk the night is asked whether the light comes
 {
  FRouteBook& RB=Routes();
  const double GameDt=St.LastLookClock>0&&L.Clock>St.LastLookClock?L.Clock-St.LastLookClock:0.;
  St.LastLookClock=L.Clock;
  RB.Note(RetraceOn(),Base.Night,Base.Hour,Base.bDriving,L.bMe,L.Px,L.Pz,L.Clock,GameDt);
  PlanRetrace(Base);
 }
 StepYou(M,Base,L); // STUDY-20261205 (N-74b, s47.dossier.YouFile): the return that brings UNKNOWN 0, and its thought
 // #11: a taking has just ended (the dread ledger's night of it moved on; never the first look after a load)
 if(St.PrevTakenOn<0)St.PrevTakenOn=Base.TakenOn;
 else if(Base.TakenOn>St.PrevTakenOn){St.PrevTakenOn=Base.TakenOn;St.bOdoPending=Base.TakenOn>=Base.Night-1;}
 if(St.bOdoPending&&!(F.Taken&&F.Taken->Busy())&&!F.Held())
 {
  St.bOdoPending=false;
  FGate G=For(EKind::OdoMiles,Base);G.bTakenJust=true;
  if(Want(EKind::OdoMiles,G)&&Claim(M,EKind::OdoMiles,Base.Night))Odo(M,G,L);
 }
 // #7: the dash compass's swing, felt (the Omen's notebook keeps it with which way)
 if(On(EKind::Compass)&&M->Omen&&M->World&&M->World->bDriving)
  if(const FS47Truck* Tr=M->World->CabTruck())
  {
   FVector From;double K=0;FString Id;const FS47Omen& O=*M->Omen;
   CompassPick(O.Sources(),Tr->Position,[&O](const FString& Src){return O.Misses(Src,ES47OmenChannel::Compass);},From,K,Id);
   if(K>.35&&St.CompassK<=.35&&M->T-St.CompassFeltAt>90.){St.CompassFeltAt=M->T;M->Omen->Felt(ES47OmenChannel::Compass,TEXT("the compass on the dash swung off north"),true,From,true);}
   St.CompassK=K;
  }
 // the event tropes: one at a time, each once a night at most, within the night's budget
 if(Busy()||!Quiet(M))return;
 // RETRACE-20261205 (N-68): tonight's light, in its hours, never on a pacer's night, and only if nothing else has watched the player tonight
 if(St.bRetraceTonight&&St.RetracePlanned==Base.Night&&RetraceOn()&&Routes().LastRetrace!=Base.Night&&!St.bDone[int32(EKind::Pacer)]
  &&RetraceNightOk(Base.Night,Base.TakenOn,HiveSaid(EKind::Pacer,Base.Night)==1,HiveSaid(EKind::AnswerBearing,Base.Night)==1,Shown(EKind::Pacer,Base.Night))
  &&!Watched(Base.Night)&&Base.Hour>=RetraceStartHour(Base.Seed,Base.Night)&&Base.Hour<24.5&&!S47NightTally::Busy())
 {
  if(BeginRetrace(M,Base.Night,Base.Seed,Routes().Prev,false))return;
 }
 for(const EKind K:{EKind::Pacer,EKind::RadioSweep,EKind::DogWave,EKind::ShadowPass})
 {
  if(K==EKind::Pacer&&RetraceOn()&&St.bRetraceTonight&&St.RetracePlanned==Base.Night)continue; // RETRACE-20261205: the light's night is not the pacer's
  const FGate G=For(K,Base);
  if((G.Hour<StartHour(K,G.Seed,G.Night)&&!Book().Soon.Contains(KeyOf(K,G.Night)))||!Want(K,G))continue;
  if(!Claim(M,K,G.Night))continue;
  bool bOk=false;
  switch(K)
  {
  case EKind::Pacer:bOk=BeginPacer(M,G,L);break;
  case EKind::RadioSweep:bOk=BeginRadio(M,G,L);break;
  case EKind::DogWave:bOk=BeginDogs(M,G,L);break;
  case EKind::ShadowPass:bOk=BeginShadow(M,G,L);break;
  default:break;
  }
  if(bOk){LoudTook(K,G.Night);break;} // (LOUD-SLOTS: begun, it counts)
 }
}

bool S47UfoTropes::Start(US47Main* M,EKind K)
{using namespace S47UfoTropesLocal;
 if(!M||!M->IsFreeform()||!M->Freeform||!M->Player||!On(K)||Busy())return false;
 FGate Base;FLive L;
 if(!Gather(M,Base,L))return false;
 FGate G=For(K,Base);G.bDone=false;
 if(!Hard(K,G)){UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo tropes: %s asked to start, and its gates say not now"),Name(K));return false;}
 if(!Claim(M,K,G.Night))return false;
 bool bBegun=false;
 switch(K)
 {
 case EKind::Pacer:bBegun=BeginPacer(M,G,L);break;
 case EKind::RadioSweep:bBegun=BeginRadio(M,G,L);break;
 case EKind::DogWave:bBegun=BeginDogs(M,G,L);break;
 case EKind::ShadowPass:bBegun=BeginShadow(M,G,L);break;
 default:break;
 }
 if(bBegun)LoudTook(K,G.Night); // (LOUD-SLOTS: begun, it counts)
 return bBegun;
}

// RETRACE-20261205 (N-68)
bool S47UfoTropes::RetracePlace(int32 Night,double& OutRoadX,double& OutRoadZ)
{using namespace S47UfoTropesLocal;
 const FState& St=S();const FRouteBook& B=Routes();
 if(!RetraceOn()||!St.bRetraceTonight||St.RetracePlanned!=Night||B.PrevNight!=Night-1||FS47NightLog::DarkBefore(Night))return false;
 if(HiveSaid(EKind::Pacer,Night)==1||HiveSaid(EKind::AnswerBearing,Night)==1)return false;
 FVector2D Stop;double StopS=0;
 if(!LongestStop(B.Prev,Stop,StopS))return false;
 OutRoadX=Stop.X;OutRoadZ=Stop.Y;
 return true;
}
bool S47UfoTropes::RetraceNow(US47Main* M)
{using namespace S47UfoTropesLocal;
 if(!RetraceOn()||!M||!M->IsFreeform()||!M->Freeform||!M->Player||Busy())return false;
 FGate Base;FLive L;
 if(!Gather(M,Base,L))return false;
 const FRouteBook& B=Routes();
 // last night's route, else tonight's so far (drive, stop, drive on, then ask)
 const TArray<FRoutePt>& Route=B.PrevNight==Base.Night-1&&B.Prev.Num()>=4?B.Prev:B.Today;
 return BeginRetrace(M,Base.Night,Base.Seed,Route,true);
}

bool S47UfoTropes::SleepVisit(US47Main* M,const FVector& CotAt,TFunction<void()> Then)
{using namespace S47UfoTropesLocal;
 if(!On(EKind::SleepVisit)||!M||!M->IsFreeform()||!M->Freeform||!M->Player||!M->Web||Busy())return false;
 FGate Base;FLive L;
 if(!Gather(M,Base,L))return false;
 FGate G=For(EKind::SleepVisit,Base);
 for(int32 Nt=22;Nt<=40&&!G.bDone;++Nt)G.bDone=M->Freeform->HasFinding(RecordKey(EKind::SleepVisit,Nt)); // once a game: its note
 if(!Want(EKind::SleepVisit,G))return false;
 AS47Walker* P=M->Player.Get();
 if(P->ViewLayer&&P->ViewLayerOwner)return false; // someone else holds the view
 UWorld* W=M->Web->GetWorld();
 if(!W)return false;
 // the doorway: the longest clear line out of the room from where the player lies (the way out of a room is its door)
 const FVector Eye(P->Pos.X,P->FloorY+1.2,P->Pos.Z);
 double BestFree=0;FVector BestDir=FVector::ZeroVector;
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47UfoSleepVisit),false);Q.AddIgnoredActor(P);
 for(int32 I=0;I<16;++I)
 {
  const double A=I*UE_DOUBLE_PI/8.;const FVector Dir(FMath::Cos(A),0,FMath::Sin(A));
  FHitResult H;
  const FVector To=Eye+Dir*8.;
  const double Free=W->LineTraceSingleByChannel(H,S47Three::ToUE(Eye),S47Three::ToUE(To),ECC_Visibility,Q)?H.Distance/100.:8.;
  if(Free>BestFree){BestFree=Free;BestDir=Dir;}
 }
 if(BestFree<2.4)return false;
 if(!Claim(M,EKind::SleepVisit,G.Night))return false;
 LoudTook(EKind::SleepVisit,G.Night); // (LOUD-SLOTS: nothing below can stop it now)
 FSleep& Sl=S().Sleep;
 const double Dist=FMath::Min(BestFree-.7,4.6);
 Sl.Feet=FVector(Eye.X,P->FloorY,Eye.Z)+BestDir*Dist;
 Sl.LightAt=Sl.Feet+BestDir*1.4+FVector(0,1.5,0);
 if(!Sl.Body.IsValid())Sl.Body=MakeShared<FS47PaleBody>();
 if(!Sl.Body->bBuilt){Sl.Body->CreatureAsset=S47KindBody::Tall;Sl.Body->Style=ES47PaleStyle::Tall;Sl.Body->Build(M->Web.Get(),TEXT("#root"),TEXT("S47LureSleepVisit"));}
 if(auto* Lt=NewObject<UPointLightComponent>(M->Web.Get()))
 {
  Lt->SetupAttachment(M->Web->GetRootComponent());Lt->RegisterComponent();
  Lt->SetWorldLocation(S47Three::ToUE(Sl.LightAt));Lt->SetIntensityUnits(ELightUnits::Candelas);Lt->SetIntensity(0.f);
  Lt->SetAttenuationRadius(1100.f);Lt->SetLightColor(FLinearColor(.72f,.84f,1.f));Lt->SetCastShadows(true);
  Sl.Light=Lt;
 }
 const FVector Look=(Sl.Feet+FVector(0,1.55,0))-FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
 Sl.Yaw=FMath::Atan2(-Look.X,-Look.Z);Sl.Pitch=FMath::Atan2(Look.Y,FVector2D(Look.X,Look.Z).Size());
 Sl.Age=0;Sl.bShown=false;Sl.bThen=false;Sl.bOn=true;Sl.Then=MoveTemp(Then);Sl.Lay=P->Pos;
 // the view will not turn: held on the doorway, a tremor and no more
 P->ViewLayerOwner=&Sl;
 P->ViewLayer=[](double Dt,double& Yaw,double& Pitch,float& FovK)
 {
  const FSleep& Me=S().Sleep;
  if(!Me.bOn)return false;
  Yaw=Me.Yaw+.006*FMath::Sin(Me.Age*2.3);Pitch=Me.Pitch+.004*FMath::Sin(Me.Age*3.1);FovK=.9f;(void)Dt;
  return true;
 };
 if(M->UI){M->UI->Close(true);M->UI->Fade(true);}
 if(M->Audio){FS47Sound C;C.At=CotAt+FVector(0,.4,0);C.Gain=.3f;C.Rate=.55f;M->Audio->Sfx(TEXT("doorCreak0"),C);}
 UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo tropes: the visit at the cot, night %d (the Hive: lures followed %.2f after %d); the doorway %.1f m off"),G.Night,G.EmitReact,G.EmitTrials,Dist);
 return true;
}

void S47UfoTropes::SleepAccepted(US47Main* M)
{
 using namespace S47UfoTropesLocal;
 FState& St=S();
 if(!St.SleepOwed||!M||!M->Freeform)return;
 const int32 Night=St.SleepOwed;St.SleepOwed=0;
 // spent for the game now (its note is the mark: SleepVisit asks for it), and the cot's own dark and morning go on from here
 Record(M,EKind::SleepVisit,Night,RecordOf(EKind::SleepVisit,FString()));
 UE_LOG(LogS47UfoTropes,Display,TEXT("S47: ufo tropes: the visit at the cot is spent, night %d (the sleep was had)"),Night);
}

// ---------------------------------------------------------------- the Hive's adapter
bool S47UfoTropes::KindOf(const TCHAR* Kind,EKind& Out)
{
 static const TCHAR* const Names[]={TEXT("pacer_lights"),TEXT("radio_sweep"),TEXT("devices_point"),TEXT("compass_channel"),TEXT("dog_wave"),TEXT("shadow_band"),TEXT("odometer_miles"),TEXT("sleep_visit"),TEXT("answer_bearing")};
 static_assert(UE_ARRAY_COUNT(Names)==int32(EKind::Count),"a Hive name for every trope");
 if(!Kind)return false;
 for(int32 I=0;I<int32(EKind::Count);++I)if(FCString::Stricmp(Kind,Names[I])==0){Out=EKind(I);return true;}
 return false;
}
namespace S47UfoTropesLocal
{
 // tonight's lure place from the Hive's emissions, pinned when the Hive has not said one (the lure first, else the strongest with a bearing)
 void PinLure(int32 Night)
 {
  if(Book().Lure.Contains(Night)||!S47Hive::On())return;
  const FS47HiveEmission* Best=nullptr;
  for(const FS47HiveEmission& E:S47Hive::TonightEmissions())
  {
   if(E.Night!=Night||!E.bBearing||E.bAtSaro||E.bNoPlace||E.DistanceM<=0)continue;
   if(!Best||(E.bLure&&!Best->bLure)||(E.bLure==Best->bLure&&E.Strength>Best->Strength))Best=&E;
  }
  if(Best){const FVector2D P=S47Crosstalk::PointAt(Best->BearingDeg,Best->DistanceM);SetLurePlace(Night,P.X,P.Y);}
 }
}
bool S47UfoTropes::HiveWant(const TCHAR* Kind,int32 Night)
{
 using namespace S47UfoTropesLocal;
 EKind K;
 if(!KindOf(Kind,K)||!On(K))return false;
 PinLure(Night);
 HiveSays(K,Night,1);
 return true;
}
bool S47UfoTropes::HiveAnswerAt(int32 Night,double& OutRoadX,double& OutRoadZ)
{
 using namespace S47UfoTropesLocal;
 if(HiveSaid(EKind::AnswerBearing,Night)!=1)return false;
 const FVector2D* P=Book().Lure.Find(Night);
 if(!P)return false;
 OutRoadX=P->X;OutRoadZ=P->Y;
 return true;
}
bool S47UfoTropes::HiveStart(const TCHAR* Kind,int32 Night)
{
 using namespace S47UfoTropesLocal;
 EKind K;
 if(!HiveWant(Kind,Night)||!KindOf(Kind,K))return false;
 Book().Soon.Add(KeyOf(K,Night));
 return true;
}

// ---------------------------------------------------------------- self test
bool S47UfoTropes::SelfTest(TArray<FString>& Lines)
{using namespace S47UfoTropesLocal;
 bool bOk=true;
 auto Check=[&](bool bCond,const FString& What){Lines.Add(FString::Printf(TEXT("%s ufo tropes: %s"),bCond?TEXT("ok"):TEXT("FAIL"),*What));bOk&=bCond;};
 // the switches: each 0 is the old game
 {
  bool bAllOff=true,bAllOn=true;
  for(int32 I=0;I<int32(EKind::Count);++I)
  {
   IConsoleVariable* V=Cv(EKind(I));if(!V){bAllOff=false;continue;}
   const int32 Was=V->GetInt();const EConsoleVariableFlags Pri=EConsoleVariableFlags(V->GetFlags()&ECVF_SetByMask);
   V->Set(0,Pri);
   FGate G;G.Night=25;G.Week=4;G.Hour=24;G.bDriving=G.bOnAir=G.bBearing=G.bNearTown=G.bLureIgnored=G.bAtSaro=G.bTakenJust=G.bHive=true;G.EmitTrials=6;G.EmitReact=.1f;G.HiveSay=1;
   bAllOff&=!Want(EKind(I),G);
   V->Set(1,Pri);
   bAllOn&=Want(EKind(I),G);
   V->Set(Was,Pri);
  }
  Check(bAllOff&&bAllOn,TEXT("every trope off with its switch at 0; with the Hive's yes and its gates met, on with it at 1"));
 }
 // Tom's gates
 {
  FGate G;G.Night=4;G.Week=1;G.Hour=23;G.bDriving=G.bOnAir=true;
  Check(!Hard(EKind::RadioSweep,G),TEXT("the radio sweep never before night 5"));
  Check(!NearOk(4,23)&&!NearOk(9,21.5)&&NearOk(5,22),TEXT("near only from night 5 and from 22:00"));
  FGate V;V.Night=21;V.Week=3;V.Hour=25;V.bAtSaro=V.bHive=true;V.EmitTrials=5;V.EmitReact=.2f;
  Check(!Hard(EKind::SleepVisit,V),TEXT("the sleep visit only in week 4"));
  V.Night=24;V.Week=4;
  Check(Hard(EKind::SleepVisit,V),TEXT("week 4, at SARO, late, a Hive that has learned the player stays put: it may come"));
  FGate T1=V;T1.TakenOn=23;FGate T2=V;T2.EmitReact=.7f;FGate T3=V;T3.EmitTrials=2;FGate T4=V;T4.bHive=false;FGate T5=V;T5.bAtSaro=false;FGate T6=V;T6.bDone=true;
  Check(!Hard(EKind::SleepVisit,T1)&&!Hard(EKind::SleepVisit,T2)&&!Hard(EKind::SleepVisit,T3)&&!Hard(EKind::SleepVisit,T4)&&!Hard(EKind::SleepVisit,T5)&&!Hard(EKind::SleepVisit,T6),
   TEXT("not after a taking, not for a player who follows the lures, not without the Hive's learning, not away from SARO, once a game"));
  FGate H=V;H.HiveSay=0;
  Check(!Want(EKind::SleepVisit,H),TEXT("the Hive's no holds it back"));
  FGate Sh;Sh.Night=9;Sh.Week=2;Sh.Hour=25;Sh.bLureIgnored=true;
  FGate Sh2=Sh;Sh2.bIndoors=true;FGate Sh3=Sh;Sh3.bLureIgnored=false;FGate Sh4=Sh;Sh4.Hour=21;FGate Sh5=Sh;Sh5.Night=4;
  Check(Hard(EKind::ShadowPass,Sh)&&!Hard(EKind::ShadowPass,Sh2)&&!Hard(EKind::ShadowPass,Sh3)&&!Hard(EKind::ShadowPass,Sh4)&&!Hard(EKind::ShadowPass,Sh5),TEXT("the shadow only for a lure let go, outdoors, after 22:00, from night 5"));
  FGate B;B.Night=3;B.Week=1;B.Hour=23;B.bDriving=true;B.HiveSay=1;B.Spent=1;
  FGate B2=B;B2.Spent=0;
  Check(!Want(EKind::Pacer,B)&&Want(EKind::Pacer,B2)&&Budget(1)==1&&Budget(2)==2&&Budget(4)==3,TEXT("a night's budget of the event tropes: one in week 1, two in week 2, three after"));
  int32 N=0;for(int32 Seed=0;Seed<400;++Seed){FGate P;P.Seed=Seed;P.Night=3;P.Week=1;P.Hour=23;P.bDriving=true;N+=Want(EKind::Pacer,P)?1:0;}
  Check(N>60&&N<190,FString::Printf(TEXT("the pacer on its own: about one week-1 night in three (%d of 400)"),N));
  bool bStart=true;for(int32 Seed=0;Seed<50;++Seed){const double Hp=StartHour(EKind::Pacer,Seed,7);bStart&=Hp>=20.5&&Hp<=24.5;}
  Check(bStart,TEXT("the pacer starts between 20:30 and 00:30"));
 }
 // the pacer's shapes
 {
  bool bFar=true,bNear=true;
  for(float R=0;R<=1.f;R+=.1f){bFar&=PacerDistance(false,R)>=300&&PacerDistance(false,R)<=480;bNear&=PacerDistance(true,R)>=85&&PacerDistance(true,R)<=130;}
  Check(bFar&&bNear&&PacerHeight(false)>PacerHeight(true),TEXT("far: a few hundred metres off and higher; near: under 130 m"));
  Check(PacerAngle(true,.9)<PacerAngle(true,.4)&&PacerAngle(true,.4)<PacerAngle(true,-.5)&&PacerAngle(false,.9)>90,TEXT("they slide ahead as the nose comes onto the lure; with no place, beside and behind"));
  bool bLen=true;for(int32 Nt=1;Nt<40;++Nt){const double Ln=PacerLength(5,Nt);bLen&=Ln>=75&&Ln<=145;}
  Check(bLen,TEXT("with the truck one and a quarter to two and a half minutes"));
 }
 // the radio
 {
  bool bMono=true;double Was=0;const double Stop=DialFor(214);
  for(double T=0;T<=SweepS+.5;T+=.05){const double K=SweepAt(T,Stop);bMono&=K>=Was-1e-9&&K<=Stop+1e-9;Was=K;}
  Check(bMono&&FMath::IsNearlyEqual(SweepAt(SweepS,Stop),Stop)&&FMath::IsNearlyEqual(SweepAt(0,Stop),DialLo),TEXT("the dial runs up station to station and stops on the carrier, never past it"));
  Check(FMath::IsNearlyEqual(DialFor(0),DialLo)&&DialFor(90)<DialFor(180)&&DialFor(359)<DialHi&&FMath::IsNearlyEqual(DialFor(360),DialLo),TEXT("where it stops is the bearing: 540 north, round the dial clockwise"));
  bool bX=true;for(double K=DialLo;K<=DialHi;K+=20)bX&=S47Radio::DialX(K)>=88&&S47Radio::DialX(K)<=310;
  Check(bX,TEXT("the stop is always on the painted dial"));
 }
 // the compass
 {
  FS47OmenSource Craft;Craft.Id=TEXT("highway");Craft.At=FVector(300,20,0);Craft.Severity=.8;Craft.Reach=240;
  FS47OmenSource Near;Near.Id=TEXT("night:landing");Near.At=FVector(0,0,-90);Near.Severity=.3;Near.Reach=60;
  FS47OmenSource Res=Craft;Res.Id=TEXT("marks");Res.bResidual=true;Res.At=FVector(5,0,0);
  FS47OmenSource Hush=Craft;Hush.Id=TEXT("script:felt_hush");Hush.bHushOnly=true;Hush.At=FVector(2,0,0);
  const FVector Here=FVector::ZeroVector;
  Check(PullOf(Craft,Here)>0&&PullOf(Craft,FVector(2000,0,0))==0&&PullOf(Res,Here)==0&&PullOf(Hush,Here)==0,TEXT("a real source pulls within its widened reach; marks, a hush and the far ones do not"));
  TArray<FS47OmenSource> In={Near,Res,Hush,Craft};FVector From;double K=0;FString Id;
  const bool bPick=CompassPick(In,Here,[](const FString&){return false;},From,K,Id);
  Check(bPick&&(Id==TEXT("highway")||Id==TEXT("night:landing"))&&K>0&&K<=1,TEXT("the strongest real source is the one the needle points at"));
  FString Id2;double K2=0;
  const bool bMiss=CompassPick(In,Here,[&Id](const FString& Src){return Src==Id;},From,K2,Id2);
  Check(!bMiss||Id2!=Id,TEXT("a source the compass misses tonight is not read"));
  Check(FMath::IsNearlyEqual(CardReading(90,90),0.)&&FMath::IsNearlyEqual(CardReading(0,0),0.)&&FMath::IsNearlyEqual(CardReading(45,0),45.)&&FMath::IsNearlyEqual(CardReading(10,100),270.),
   TEXT("pulled full, the card's north lies on the thing: the lubber line reads the heading less its bearing"));
 // COMPASS-BACK-20261205 (N-89): the place's lean
 {
  const double P1=PlacePull(true,11,10,2400),P3=PlacePull(true,13,10,2999),P4=PlacePull(true,14,10,100),P0=PlacePull(true,10,10,100);
  Check(FMath::IsNearlyEqual(P1,PlaceK)&&FMath::IsNearlyEqual(P3,PlaceK),TEXT("compass back part 1: the lean is PlaceK (.3) on nights +1 to +3 within 3 km"));
  Check(PlacePull(true,11,10,3001)==0&&P4==0&&P0==0&&PlacePull(true,11,0,100)==0&&PlacePull(true,11,10,-1)==0,TEXT("compass back part 2: none beyond 3 km, on night +4, on the night itself, or with no taking"));
  Check(PlacePull(false,11,10,100)==0,TEXT("compass back part 3: with s47.ufo.CompassBack 0 there is no lean"));
  // a real pull goes first: a source in CompassPick is what the callers take, and its K is far above the place's
  FS47OmenSource Real;Real.Id=TEXT("highway");Real.At=FVector(100,0,0);Real.Severity=.8;Real.Reach=240;
  TArray<FS47OmenSource> RIn={Real};FVector RFrom;double RK=0;FString RId;
  Check(CompassPick(RIn,FVector::ZeroVector,[](const FString&){return false;},RFrom,RK,RId)&&RK>PlaceK,TEXT("compass back part 4: a real source is picked first (the lean is only the fallback), and pulls harder than the lean"));
  FS47OmenSource Self=Real;Self.Id=TEXT("script:self");
  TArray<FS47OmenSource> InSelf={Self};
  Check(!CompassPick(InSelf,FVector::ZeroVector,[](const FString&){return false;},RFrom,RK,RId),TEXT("compass back part 5: the player's own source (script:self) is never what the needle points at"));
  bool bNo47=true;for(int32 D=0;D<360;++D)bNo47&=!FString::Printf(TEXT("%03d"),PlaceBearingShown(D)).Contains(TEXT("47"));
  Check(bNo47&&PlaceBearingShown(47)==48&&PlaceBearingShown(231)==231&&PlaceBearingShown(-10)==350,TEXT("compass back part 6: the bearing readout is never 047 (nor 147, 247, 347)"));
  Check(PlaceK*180.>=50.&&PlaceLeanInS>=10.&&PlaceSway>=2.&&PlaceSway<=3.5,TEXT("compass back part 7: it is felt (up to 54 degrees at .3, about 27 at 90 degrees off, over 25 s) and visibly restless (sway 2.5 degrees outside the lean)"));
 }
 }
 // the dogs
 {
  TArray<FVector2D> At;TArray<double> When;
  const FVector2D P(100,200);WavePoints(P,90,7,At,When);
  bool bWay=At.Num()==WaveBarks&&When.Num()==WaveBarks,bTime=true;
  for(int32 I=1;I<At.Num();++I){bWay&=At[I].X>At[I-1].X;bTime&=When[I]>When[I-1]+1.;}
  const double First=FVector2D::Distance(At[0],P),Closest=[&]{double C=1e9;for(const FVector2D& A:At)C=FMath::Min(C,FVector2D::Distance(A,P));return C;}();
  Check(bWay&&bTime&&At[0].X<P.X&&At.Last().X>P.X+200&&Closest<80&&First>150,TEXT("the barks run from behind, past the player within a yard or two, and away along the bearing, a second or two apart"));
 }
 // the shadow
 {
  const FVector2D P(0,0);
  const FVector2D A0=BandAt(P,0,0),Mid=BandAt(P,0,BandLen()/2),End=BandAt(P,0,BandLen());
  Check(FMath::IsNearlyEqual(A0.Y,BandBack)&&Mid.Size()<1e-6&&FMath::IsNearlyEqual(End.Y,-BandBack),TEXT("the band comes from behind, passes over the player at half its time, and goes as far on"));
  Check(BandOpacity(0)==0&&BandOpacity(BandLen())==0&&FMath::IsNearlyEqual(BandOpacity(BandLen()/2),1.)&&BandLen()>40&&BandLen()<60,TEXT("it fades in and out, dark in the middle, under a minute over all"));
  bool bDelay=true;for(int32 Nt=1;Nt<31;++Nt){const double Dl=ShadowDelayS(3,Nt);bDelay&=Dl>=25*60&&Dl<=60*60;}
  Check(bDelay,TEXT("it comes 25 to 60 minutes after the lure was let go"));
 }
 // the miles
 {
  bool bMiles=true;for(int32 Seed=0;Seed<200;++Seed)for(int32 Nt=1;Nt<31;++Nt){const double Mi=OdoMiles(Seed,Nt);bMiles&=Mi>=9&&Mi<=38.5&&!FString::Printf(TEXT("%.1f"),Mi).Contains(TEXT("47"));}
  Check(bMiles,TEXT("the miles nobody drove: 9 to 38, never reading 47"));
 }
 // the Hive's say and its places
 {
  const FHiveBook Was=Book();
  ClearHive();
  HiveSays(EKind::DogWave,12,1);SetLurePlace(12,400,-900);NoteAnswerPlace(12,10,20,TEXT("land:wash"));
  double X=0,Z=0;FString Id;
  Check(HiveSaid(EKind::DogWave,12)==1&&HiveSaid(EKind::DogWave,13)==-1&&HiveSaid(EKind::Pacer,12)==-1&&AnswerPlace(12,X,Z,Id)&&Id==TEXT("land:wash")&&!WakePlace(12,X,Z),
   TEXT("the Hive's say is per kind and per night; the answer's place is kept for it"));
  HiveSays(EKind::DogWave,12,-1);
  Check(HiveSaid(EKind::DogWave,12)==-1,TEXT("say -1 gives the night back to the trope's own gate"));
  EKind Kd=EKind::Count;
  const bool bNames=KindOf(TEXT("pacer_lights"),Kd)&&Kd==EKind::Pacer&&KindOf(TEXT("shadow_band"),Kd)&&Kd==EKind::ShadowPass&&KindOf(TEXT("answer_bearing"),Kd)&&Kd==EKind::AnswerBearing&&!KindOf(TEXT("nothing"),Kd)&&!KindOf(nullptr,Kd);
  Check(bNames&&HiveStart(TEXT("radio_sweep"),14)&&HiveSaid(EKind::RadioSweep,14)==1&&Book().Soon.Contains(KeyOf(EKind::RadioSweep,14))&&!HiveWant(TEXT("bogus"),14),
   TEXT("the Hive's adapter: its nine names, a want is the Hive's yes, a start does not wait for the hour"));
  Book()=Was;
 }
 // the words
 {
  bool bClean=true;FString Bad;
  static const TCHAR* const Never[]={TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("cable"),TEXT("thermos"),TEXT("the event")};
  for(int32 I=0;I<int32(EKind::Count);++I)for(const double Dg:{0.,123.,270.})
  {
   const FString T=RecordOf(EKind(I),TEXT("23:41"),3,Dg,-1).ToLower();
   for(const TCHAR* W:Never)if(T.Contains(W)){bClean=false;Bad=T;}
   if(EKind(I)!=EKind::DevicesPoint&&EKind(I)!=EKind::Compass&&T.IsEmpty()){bClean=false;Bad=Name(EKind(I));}
  }
  Check(bClean,TEXT("every notebook line is dry and says none of the words the lint forbids ")+Bad);
  Check(!RecordKey(EKind::Pacer,9).Contains(TEXT("ufo"))&&RecordKey(EKind::Pacer,9).StartsWith(TEXT("dread_")),TEXT("the traces are kept quietly, as the dread's are"));
  Check(FString(WayWords(0))==TEXT("north")&&FString(WayWords(225))==TEXT("south-west")&&FString(WayWords(359))==TEXT("north"),TEXT("eight points of the compass"));
 }
 // RETRACE-20261205 (N-68): yesterday's route, in named parts
 {
  // a drive: 2 km east at 10 m/s (a point a 15 s), five minutes stood at the end, 1 km back north
  // (placed where its stop is clear of SARO's and the station's cores: the stand at home is never the stop)
  FVector2D O(0,0);
  for(const FVector2D Try:{FVector2D(0,0),FVector2D(6000,6000),FVector2D(-6000,6000),FVector2D(6000,-6000),FVector2D(-9000,-9000)})
   if(!S47OpenLand::InSaroCore(Try.X+1950,Try.Y,HomeGrowM)&&!S47OpenLand::InStationCore(Try.X+1950,Try.Y,HomeGrowM)){O=Try;break;}
  TArray<FRoutePt> R;double C=80000;
  for(int32 I=0;I<=13;++I){FRoutePt P;P.X=O.X+I*150.;P.Z=O.Y;P.Clock=C+I*15.;R.Add(P);}
  C=R.Last().Clock+300.;{FRoutePt P=R.Last();P.Clock=C;R.Add(P);}
  for(int32 I=1;I<=6;++I){FRoutePt P;P.X=O.X+1950;P.Z=O.Y-I*150.;P.Clock=C+I*15.;R.Add(P);}
  FVector2D At;bool bStopped=false;
  const bool bA=RetraceAt(R,0,At,bStopped)&&At.Equals(O,1e-6)&&!bStopped;
  const bool bB=RetraceAt(R,15*6.5,At,bStopped)&&At.Equals(O+FVector2D(975,0),1e-3)&&!bStopped;
  // the stop: 300 s stood is 75 s on the replay, on the spot
  const bool bC=RetraceAt(R,13*15.+40.,At,bStopped)&&bStopped&&At.Equals(O+FVector2D(1950,0),1e-3);
  const bool bD=RetraceAt(R,13*15.+75.+15.,At,bStopped)&&!bStopped&&At.Equals(O+FVector2D(1950,-150),1e-3);
  const bool bE=FMath::IsNearlyEqual(RetraceLength(R),13*15.+75.+6*15.,1e-6)&&!RetraceAt(R,RetraceLength(R)+1.,At,bStopped);
  Check(bA&&bB&&bC&&bD&&bE,FString::Printf(TEXT("retrace part 1: the light runs the route the same way at its pace, the stop a quarter as long (%d%d%d%d%d)"),bA,bB,bC,bD,bE));
  FVector2D Stop;double StopS=0;
  const bool bLong=LongestStop(R,Stop,StopS)&&Stop.Equals(O+FVector2D(1950,0),1e-6)&&FMath::IsNearlyEqual(StopS,300.);
  TArray<FRoutePt> Short=R;Short[14].Clock=Short[13].Clock+170.;for(int32 I=15;I<Short.Num();++I)Short[I].Clock=Short[14].Clock+(I-14)*15.;
  FVector2D S2;double SS2=0;
  Check(bLong&&!LongestStop(Short,S2,SS2)&&FMath::IsNearlyEqual(RouteKm(R),2.85,1e-6),TEXT("retrace part 2: the longest stop of three minutes or more is found, one under three is none"));
  // a drive whose only long stand is in SARO's yard (and one at the station): no stop, so no lure place
  TArray<FRoutePt> Home;
  {
   const FVector2D Yard(S47Geo::SARO_IN_ROAD.X,S47Geo::SARO_IN_ROAD.Z);const S47Geo::FXZ St=S47Geo::StationToRoad(0,0);
   for(int32 I=0;I<6;++I){FRoutePt P;P.X=Yard.X+I*150.;P.Z=Yard.Y;P.Clock=90000.+I*15.;Home.Add(P);}
   FRoutePt A;A.X=Yard.X+30;A.Z=Yard.Y;A.Clock=Home.Last().Clock+20.;Home.Add(A);
   FRoutePt B=A;B.Clock+=900.;Home.Add(B); // fifteen minutes stood 30 m from the yard's middle (inside its core)
   FRoutePt Sa;Sa.X=St.X;Sa.Z=St.Z;Sa.Clock=B.Clock+600.;Home.Add(Sa);FRoutePt Sb=Sa;Sb.Clock+=900.;Home.Add(Sb); // and fifteen at the station
  }
  FVector2D S3;double SS3=0;
  Check(S47OpenLand::InSaroCore(S47Geo::SARO_IN_ROAD.X+30,S47Geo::SARO_IN_ROAD.Z)&&!LongestStop(Home,S3,SS3),TEXT("retrace part 7: a stand at SARO or the station is never the stop (no lure place from home)"));
  // when: from night 15, 20 minutes at the wheel, week 3 once, week 4 every other night
  const bool bW3=RetraceDue(15,3,0,25)&&!RetraceDue(14,2,0,60)&&!RetraceDue(16,3,0,19)&&!RetraceDue(17,3,15,40)&&RetraceDue(16,3,9,40);
  const bool bW4=RetraceDue(22,4,15,30)&&RetraceDue(24,4,22,30)&&!RetraceDue(23,4,22,30)&&!RetraceDue(22,4,22,30);
  bool bHours=true;for(int32 Nt=15;Nt<31;++Nt){const double Hs=RetraceStartHour(4,Nt);bHours&=Hs>=21.5&&Hs<=23.5;}
  const bool bGate=RetraceNightOk(17,0,false,false,false)&&!RetraceNightOk(17,0,true,false,false)&&!RetraceNightOk(17,0,false,true,false)&&!RetraceNightOk(17,0,false,false,true)
   &&!RetraceNightOk(17,17,false,false,false)&&!RetraceNightOk(18,17,false,false,false)&&RetraceNightOk(19,17,false,false,false);
  Check(bGate,TEXT("retrace part 8: not when the Hive wants the pacer or the answer's bearing, not after the pacer, not the night of a taking nor the night after"));
  Check(bW3&&bW4&&bHours,FString::Printf(TEXT("retrace part 3: never before night 15 or under 20 minutes driven; once in week 3, every other night in week 4; it starts 21:30-23:30 (%d%d%d)"),bW3,bW4,bHours));
  bool bFar=true;for(double D=0;D<=KeepOffM;D+=10)bFar&=RetraceShow(D)==0;
  Check(bFar&&RetraceShow(KeepOffM+80)==1&&RetraceShow(2000)==1&&RetraceShow(KeepOffM+40)>0&&RetraceShow(KeepOffM+40)<1,TEXT("retrace part 4: never under 300 m from the player: nearer, it is below the ground line"));
  // the book: a point a 15 s at the wheel from 19:00, yesterday's and today's only, saved and loaded whole
  FRouteBook Bk;
  for(int32 I=0;I<120;++I)Bk.Note(true,16,22.,true,true,I*20.,5.,80000.+I*7.5,7.5);
  const bool bStep=Bk.Today.Num()==60&&Bk.Night==16&&FMath::IsNearlyEqual(Bk.TodayDrove,900.);
  Bk.Note(true,16,18.,true,true,9999,0,90000,7.5);
  const int32 Was=Bk.Today.Num();
  Bk.Note(true,17,20.,false,true,0,0,166400,0);
  const bool bRoll=Was==60&&Bk.PrevNight==16&&Bk.Prev.Num()==60&&Bk.Today.Num()==0&&FMath::IsNearlyEqual(Bk.PrevDrove,900.);
  Bk.Watched.Add(17);Bk.LastRetrace=15;
  FRouteBook Back;Back.Load(Bk.Save());
  const bool bSave=Back.PrevNight==16&&Back.Prev.Num()==60&&Back.Prev[7].X==Bk.Prev[7].X&&Back.Prev[7].Clock==Bk.Prev[7].Clock&&Back.Night==17&&Back.LastRetrace==15&&Back.Watched.Contains(17)&&FMath::IsNearlyEqual(Back.PrevDrove,900.);
  FRouteBook Full;for(int32 I=0;I<RouteMax+1;++I)Full.Note(true,20,23.,true,true,I,0,90000.+I*15.,15.);
  FRouteBook Skip=Bk;Skip.Note(true,19,22.,true,true,0,0,333000,1);
  FRouteBook Old;Old.Load(S47J::FObj());
  Check(bStep&&bRoll&&bSave&&Full.Today.Num()<=RouteMax&&Full.Today.Num()>RouteMax/2&&Skip.PrevNight==0&&Skip.Prev.Num()==0&&Old.Prev.Num()==0&&Old.Night==0,
   FString::Printf(TEXT("retrace part 5: the route book keeps a point a 15 s at night, rolls to yesterday, thins when full, forgets a skipped night, survives a Continue; an older save has none (%d%d%d)"),bStep,bRoll,bSave));
  // the switch: 0 keeps no route (and so no light)
  FRouteBook Off;for(int32 I=0;I<40;++I)Off.Note(false,16,22.,true,true,I*20.,0,80000.+I*15.,15.);
  IConsoleVariable* V=CvRetrace.AsVariable();const int32 WasOn=V->GetInt();const EConsoleVariableFlags Pri=EConsoleVariableFlags(V->GetFlags()&ECVF_SetByMask);
  V->Set(0,Pri);const bool bOff=!RetraceOn();V->Set(1,Pri);const bool bOn=RetraceOn();V->Set(WasOn,Pri);
  Check(Off.Today.Num()==0&&Off.Night==0&&bOff&&bOn,TEXT("retrace part 6: with s47.ufo.Retrace 0 no route is kept and no light comes"));
 }
 // STUDY-20261205 (N-74): the log, the gate and UNKNOWN 0, in named parts (the game's book is kept aside and put back)
 {
  using S47Dossier::EStudy;
  const FRouteBook Keep=Routes();
  IConsoleVariable* G=CvOneGate.AsVariable();IConsoleVariable* Y=CvYouFile.AsVariable();
  const int32 WasG=G->GetInt(),WasY=Y->GetInt();
  const EConsoleVariableFlags PriG=EConsoleVariableFlags(G->GetFlags()&ECVF_SetByMask),PriY=EConsoleVariableFlags(Y->GetFlags()&ECVF_SetByMask);
  G->Set(1,PriG);Y->Set(1,PriY);
  Routes()=FRouteBook();
  const FVector2D Wm(1000.,-1200.);
  NoteStudy(17,EStudy::Mark,16*86400.+22*3600.,&Wm,0,TEXT("the windmill"),true);
  NoteStudy(17,EStudy::Stood,16*86400.+23*3600.,&Wm,12,FString(),true);
  NoteStudy(17,EStudy::Stood,16*86400.+23.5*3600.,&Wm,12,FString(),true);
  const bool bOneNight=Watched(17)&&Routes().Watched.Num()==1&&Routes().Study.Num()==2&&StudyTaken(17)&&!StudyTaken(18);
  Check(bOneNight,FString::Printf(TEXT("study part 1: two entries the same night give one watched night; a kind once a night (%d entries)"),Routes().Study.Num()));
  // the asking items' gate: N-65, N-66, N-67 (and N-70's ThemeFree) are not due on a night already had, only with the gate on
  Check(!GateFree(true,true)&&GateFree(true,false)&&GateFree(false,true)&&GateFree(false,false),TEXT("study part 2: the gate holds an asking item off a night already had, and only with s47.study.OneGate 1"));
  // logged only: N-43 and N-58 take no night
  NoteStudy(18,EStudy::Fix,17*86400.+23*3600.);NoteStudy(10,EStudy::Report,9*86400.+22*3600.);
  Check(!Watched(18)&&!Watched(10)&&Routes().Study.Num()==4,TEXT("study part 3: the OPS bearing (N-43) and the light's report (N-58) are logged and take no night"));
  // N-76 with N-74: a dark night is skipped by the log (nothing written for it), and it has had the night
  if(FS47NightLog::DarkOn())
  {
   NoteDark(22);NoteWatched(22,TEXT("self-test: dark"));NoteStudy(22,EStudy::Fix,21*86400.+23*3600.);NoteStudy(22,EStudy::Stood,21*86400.+23.5*3600.,nullptr,12,FString(),true);
   Check(Routes().Study.Num()==4&&!Studied(22,EStudy::Fix)&&!Studied(22,EStudy::Stood)&&StudyTaken(22),TEXT("study part 3b: a dark night (N-76) writes nothing in the log of being studied and its night is had"));
   Routes().Dark.Remove(22);Routes().Watched.Remove(22);
  }
  // saved with the route book; an older save has an empty log and no file
  Routes().YouNight=19;Routes().bYouSeen=true;
  FRouteBook Back;Back.Load(Routes().Save());
  FRouteBook Old;Old.Load(S47J::Read(TEXT("{\"n\":17,\"watched\":[17]}")));
  const bool bSaved=Back.Study.Num()==4&&Back.Study[0].Kind==EStudy::Mark&&Back.Study[0].bAt&&FMath::IsNearlyEqual(Back.Study[0].RoadX,1000.)&&Back.Study[0].Place==TEXT("the windmill")
   &&Back.Study[1].Num==12&&Back.YouNight==19&&Back.bYouSeen&&!Back.bYouThought&&Old.Study.Num()==0&&Old.YouNight==0&&Old.Watched.Contains(17);
  Check(bSaved,TEXT("study part 4: the log and UNKNOWN 0 survive a Continue (\"study\", \"you\"); an older save reads as an empty log"));
  // UNKNOWN 0 comes from night 15, from 22:00, after 20 minutes and a mile away, with the log at a stage; once
  const TArray<S47Dossier::FStudy>& Log=Routes().Study; // three nights, three kinds: MARKS
  const bool bDue=YouDue(true,15,22.,20.,1.,Log,0)&&YouDue(true,20,25.5,40.,3.,Log,0)&&!YouDue(true,14,23.,40.,3.,Log,0)&&!YouDue(true,16,21.9,40.,3.,Log,0)
   &&!YouDue(true,16,23.,19.,3.,Log,0)&&!YouDue(true,16,23.,40.,.9,Log,0)&&!YouDue(true,16,23.,40.,3.,Log,15)&&!YouDue(false,16,23.,40.,3.,Log,0)
   &&!YouDue(true,16,23.,40.,3.,TArray<S47Dossier::FStudy>{Log[0],Log[1]},0);
  Check(bDue&&S47Dossier::YouStage(Log)==S47Dossier::EStage::Marks,TEXT("study part 5: UNKNOWN 0 from night 15, from 22:00, back after 20 min and a mile, with three entries from two nights; once; never with s47.dossier.YouFile 0"));
  Check(YouShown()&&YouStageNow()==S47Dossier::EStage::Marks&&!YouNew(),TEXT("study part 6: the file is in the binder at its stage, read once its page is turned to"));
  // the switches at 0: nothing logged, no file; the branches as merged (the gate free on every night)
  G->Set(0,PriG);Y->Set(0,PriY);
  NoteStudy(21,EStudy::Notes,20*86400.+23*3600.,nullptr,0,FString(),true);
  const bool bOff=Routes().Study.Num()==4&&!Watched(21)&&!StudyTaken(17)&&!YouShown()&&YouStageNow()==S47Dossier::EStage::NoFile&&!YouDue(YouOn(),16,23.,40.,3.,Log,0);
  Check(bOff,TEXT("study part 7: with s47.study.OneGate 0 nothing is logged and no night is asked or taken; with s47.dossier.YouFile 0 no file"));
  // a month with the gate: the asking items each still come (their own rules; what the player does rolled, eight months), with the
  // pencil read at its act's clock (after the route light and the printer, before the night sheet's 06:00), at most every third night;
  // marks on a third of the nights, and on every night (review: a mark a night must not crowd out the rest)
  for(const int32 MarkPct:{35,100})
  {
   int32 Sum[6]={},Most=0;bool bOnePerNight=true;
   for(uint32 Salt=1;Salt<=8;++Salt)
   {
    uint32 X=Salt;const auto Roll=[&X]{X=(X*1103515245u+12345u)&0x7fffffffu;return int32((X>>8)%100u);};
    int32 Last=0,NotesWeek=0,StoodWeek=0,StoodN=0;TSet<int32> Had,Marks;
    for(int32 N=1;N<=30;++N)
    {
     const int32 Week=FMath::Min(4,(N-1)/7+1);int32 Tonight=0;
     const auto Try=[&](int32 Which,bool bOk2){if(!bOk2||!GateFree(true,Had.Contains(N)))return false;Had.Add(N);++Sum[Which];++Tonight;return true;};
     const bool bMark=Roll()<MarkPct,bDrove=Roll()<80,bPhoto=Roll()<40,bRecord=Roll()<60,bStones=Roll()<15,bStand=Roll()<50;
     if(Try(1,bDrove&&RetraceDue(N,Week,Last,25.)))Last=N;                    // N-68, from 21:30
     if(Try(3,S47DreadPrinter::NotesSheetDue(true,N,NotesWeek,bRecord)))NotesWeek=S47DreadPrinter::NotesWeekOf(N); // N-65, from 22:00
     if(bPhoto&&N>=8&&Week>=2&&!(StoodWeek==Week&&StoodN>=(Week>=4?2:1))&&Try(2,true)){StoodN=StoodWeek==Week?StoodN+1:1;StoodWeek=Week;} // N-66 (StoodPick's week rule)
     if(Try(0,N>=15&&bMark&&MarkMay(true,Marks.Contains(N-1),Marks.Contains(N-2))))Marks.Add(N); // N-67, at its act's clock
     Try(4,bStones&&N>=8);                                                     // N-70, when the stones are seen
     Try(5,bStand&&N>=15&&(N>21||(N&1)==0));                                  // N-69 at 06:00 (OutsideDue's rule, seed 0)
     bOnePerNight&=Tonight<=1;Most=FMath::Max(Most,Tonight);
    }
   }
   const int32 Need=MarkPct>=100?4:8;
   bool bEach=true;for(const int32 C:Sum)bEach&=C>=Need;
   Check(bEach&&bOnePerNight,FString::Printf(TEXT("study part 8 (marks on %d%% of nights): eight months with one gate: one a night at most, and each still comes %d times or more (pencil %d, route %d, film %d, printer %d, stones %d, night sheet %d)"),
    MarkPct,Need,Sum[0],Sum[1],Sum[2],Sum[3],Sum[4],Sum[5]));
  }
  Check(MarkMay(true,false,false)&&!MarkMay(true,true,false)&&!MarkMay(true,false,true)&&MarkMay(false,true,true),TEXT("study part 9: the pencil read with the gate at most every third night (a Mark entry on either of the last two nights holds it), and as merged with the gate off"));
  G->Set(WasG,PriG);Y->Set(WasY,PriY);
  Routes()=Keep;
 }
 return bOk;
}
