#include "S47ReadableFar.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47Three.h"
#include "S47Legs.h"
#include "S47OpenLand.h"
#include "S47RoadTerrain.h"
#include "HAL/IConsoleManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/GarbageCollection.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47World.h"
#include "S47UI.h"
#include "S47Startup.h"
#include "Containers/Ticker.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// READABLE-FAR-20261127: see the header.
static TAutoConsoleVariable<int32> CVarReadableFar(TEXT("s47.events.ReadableFar"),1,TEXT("READABLE-FAR-20261127 (Tom 26 Nov, PLAY-1126-03/04/05): 1 the low lights over a place, the drive-out's lamps by the gate and the Plaza's flickering doors show as far glowing points from every area out to 5 km; the drive-out's lamps count as seen within 40 m, or 400 m in view; a circle never covers SARO, carries its time, and the map tells found, nothing found and missed apart; a call's circle is done when its lights are seen; a careful take rings a place only when something is there, and one pencilled circle is open at a time. 0 = as before."),ECVF_Default);
bool S47ReadableFar::On(){return CVarReadableFar.GetValueOnAnyThread()!=0;}

double S47ReadableFar::FarDiameterM(double D)
{
 // about six pixels across at 1600 wide and a 75 degree view: 0.29 degrees (the first picture's 0.19 read as a far porch light)
 return FMath::IsFinite(D)?FMath::Clamp(D*.005,1.5,20.):1.5;
}
double S47ReadableFar::FarGlow(double D)
{
 if(!FMath::IsFinite(D)||D<0||D>=FarM)return 0.;
 const double K=FMath::Clamp((D-FarM*.75)/(FarM*.25),0.,1.);
 return 1.-K*K*(3-2*K);
}
bool S47ReadableFar::FarWanted(bool bOn,bool bRealShown,double D,double From)
{
 return bOn&&!bRealShown&&FMath::IsFinite(D)&&D>=From&&D<FarM;
}
double S47ReadableFar::HandIn(double D,double From)
{
 if(From<=0)return 1.;
 return FMath::IsFinite(D)?FMath::Clamp((D-From)/HandOverM,0.,1.):0.;
}
bool S47ReadableFar::OnLeg(const US47Main* M)
{
 if(!M||!M->Web)return false;
 const FString Leg=M->Web->Area();double Rx=0,Rz=0;
 return !Leg.IsEmpty()&&S47OpenLand::RoadOf(Leg,0,0,Rx,Rz);
}
void S47ReadableFar::SeenAsk(bool bOn,double Away,double& InOutRange,double& InOutDeg)
{
 if(!bOn)return;
 if(Away<=SeenNearM){InOutRange=SeenNearM+5;InOutDeg=FMath::Max(InOutDeg,SeenNearDeg);return;}
 InOutRange=FMath::Min(InOutRange,SeenFarM);
}
void S47ReadableFar::CapRing(bool bOn,double Sx,double Sz,bool bTo,double ToX,double ToZ,double& X,double& Z,double& R)
{
 if(!bOn||!FMath::IsFinite(X)||!FMath::IsFinite(Z)||!FMath::IsFinite(R)||R<=0)return;
 const FVector2D S(Sx,Sz);
 if(FVector2D::Distance(FVector2D(X,Z),S)>=R+SaroClearM)return;
 // what it points at: its target, or its own middle
 const FVector2D T=bTo&&FMath::IsFinite(ToX)&&FMath::IsFinite(ToZ)?FVector2D(ToX,ToZ):FVector2D(X,Z);
 const double Ts=FVector2D::Distance(T,S);
 const double NewR=FMath::Min(R,FMath::Max(MinRingM,Ts-SaroClearM));
 const FVector2D Away=Ts>1?(T-S)/Ts:FVector2D(1,0);
 // the middle on the far side of the target from SARO: the target inside, the rim clear of SARO when there is room
 const FVector2D C=T+Away*NewR*.5;
 X=C.X;Z=C.Y;R=NewR;
}
S47ReadableFar::ELook S47ReadableFar::Look(bool bChecked,bool bLive,bool bVisited)
{
 if(bChecked)return ELook::Found;
 if(bLive)return ELook::Open;
 return bVisited?ELook::Empty:ELook::Missed;
}
FString S47ReadableFar::LabelTail(ELook L,const FString& Until)
{
 switch(L)
 {
 case ELook::Open:return Until.IsEmpty()?FString():TEXT(", good till ")+Until;
 case ELook::Empty:return TEXT(", nothing found");
 case ELook::Missed:return TEXT(", missed");
 default:return FString();
 }
}
bool S47ReadableFar::CallChecked(bool bOn,bool bSeen,bool bVisited){return bOn?bSeen:bVisited;}
bool S47ReadableFar::CareRingReal(bool bOn,bool bGuess,bool bRef,double RefX,double RefZ,double X,double Z,double R)
{
 if(!bOn||bGuess)return true;
 return bRef&&FMath::IsFinite(RefX)&&FMath::IsFinite(RefZ)&&FVector2D::Distance(FVector2D(RefX,RefZ),FVector2D(X,Z))<=R;
}
bool S47ReadableFar::MayPencil(bool bOn,int32 OpenCircles,bool bDaleTaskOut){return !bOn||(OpenCircles<=0&&!bDaleTaskOut);}

bool S47ReadableFar::GroundHere(const US47Main* M,double RoadX,double RoadZ,FVector& Out)
{
 if(!M||!M->Web)return false;
 if(!OnLeg(M))return false;
 const FString Leg=M->Web->Area(); // not a leg of the land (Room 6, Roswell): nothing far is drawn
 Out=S47OpenLand::FromRoad(Leg,RoadX,RoadZ);
 double Y=S47Legs::ORIGINS(TEXT("road")).Y+S47RoadTerrain::SurfaceY(RoadX,RoadZ);
 if((Leg==TEXT("saro")||Leg==TEXT("motel"))&&S47OpenLand::InSaroCore(RoadX,RoadZ))Y=S47Legs::SaroFloorAt(Out.X,Out.Z);
 Out.Y=Y;
 return FMath::IsFinite(Out.X)&&FMath::IsFinite(Out.Y)&&FMath::IsFinite(Out.Z);
}

namespace
{
 struct FChannel
 {
  TWeakObjectPtr<AS47Web> For;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Pool;
  TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Mats;
  uint64 Frame=0;int32 Lit=0;
 };
 TMap<FString,FChannel>& Channels(){static TMap<FString,FChannel>& C=*new TMap<FString,FChannel>();return C;} // never destroyed
 bool CanTouch(const AS47Web* W)
 {
  return !IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(W)&&!W->IsActorBeingDestroyed()&&IsValid(W->GetWorld())&&!W->GetWorld()->bIsTearingDown;
 }
 void HideAll(FChannel& C)
 {
  if(C.Lit==0)return;
  for(const auto& P:C.Pool)if(UStaticMeshComponent* S=P.Get())S->SetVisibility(false);
  C.Lit=0;
 }
 UStaticMeshComponent* Make(AS47Web* W,const FString& Name,UMaterialInstanceDynamic*& OutMat)
 {
  OutMat=nullptr;
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if(!Mesh||!Base)return nullptr;
  auto* C=NewObject<UStaticMeshComponent>(W,*Name);
  C->SetupAttachment(W->GetRootComponent());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetReceivesDecals(false);
  C->SetAffectDistanceFieldLighting(false);C->SetAffectDynamicIndirectLighting(false);
  auto* Mat=UMaterialInstanceDynamic::Create(Base,W);
  Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::Black);Mat->SetScalarParameterValue(TEXT("Roughness"),1);
  Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);Mat->SetScalarParameterValue(TEXT("EmissivePower"),1);
  C->SetMaterial(0,Mat);C->RegisterComponent();C->SetVisibility(false);
  OutMat=Mat;return C;
 }
}

namespace
{
 // Review 27 Nov (note 4): the stale sweep on a ticker of its own, so that points never stay lit when every owner has stopped stepping
 // (a session ended, the Director's event over); once a second, from the first Show on.
 void SweepStale()
 {
  for(auto& Pair:Channels())
  {
   FChannel& C=Pair.Value;
   if(C.Lit<=0||GFrameCounter<=C.Frame+60)continue;
   if(CanTouch(C.For.Get()))HideAll(C);else C.Lit=0;
  }
 }
 void EnsureSweeper()
 {
  static bool bOn=false;
  if(bOn)return;
  bOn=true;
  FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float){if(!IsEngineExitRequested())SweepStale();return !IsEngineExitRequested();}),1.f);
 }
}

void S47ReadableFar::Show(US47Main* M,const TCHAR* Channel,const TArray<FPoint>& Points)
{
 EnsureSweeper();
 TMap<FString,FChannel>& All=Channels();
 FChannel& C=All.FindOrAdd(Channel);
 C.Frame=GFrameCounter;
 // a channel nobody has shown for a second (its owner stopped stepping) goes dark
 SweepStale();
 AS47Web* W=M?M->Web.Get():nullptr;
 if(!CanTouch(W)||!M->Player||Points.IsEmpty()){if(C.For.Get()==W||!C.For.IsValid())HideAll(C);else C.Lit=0;return;}
 if(C.For.Get()!=W){C.Pool.Reset();C.Mats.Reset();C.For=W;C.Lit=0;}
 const FVector Eye=S47Three::ToThree(M->Player->EyeUE());
 const int32 Want=FMath::Min(Points.Num(),12);
 while(C.Pool.Num()<Want)
 {
  UMaterialInstanceDynamic* Mat=nullptr;
  UStaticMeshComponent* S=Make(W,FString::Printf(TEXT("S47FarGlow_%s_%d"),Channel,C.Pool.Num()),Mat);
  if(!S)break;
  C.Pool.Add(S);C.Mats.Add(Mat);
 }
 int32 Lit=0;
 for(int32 I=0;I<C.Pool.Num();++I)
 {
  UStaticMeshComponent* S=C.Pool[I].Get();if(!S)continue;
  const bool bOn=I<Want&&Points[I].Glow>0.001;
  if(!bOn){S->SetVisibility(false);continue;}
  const FPoint& P=Points[I];
  const double D=FVector::Dist(P.At,Eye);
  const double Glow=FMath::Clamp(P.Glow,0.,1.)*FarGlow(D);
  if(Glow<=.001){S->SetVisibility(false);continue;}
  S->SetWorldLocation(S47Three::ToUE(P.At));S->SetWorldScale3D(FVector(FarDiameterM(D)));
  if(UMaterialInstanceDynamic* Mat=C.Mats.IsValidIndex(I)?C.Mats[I].Get():nullptr)Mat->SetVectorParameterValue(TEXT("Emissive"),P.Colour*float(120.*Glow));
  S->SetVisibility(true);++Lit;
 }
 C.Lit=Lit;
}
int32 S47ReadableFar::Shown(const TCHAR* Channel)
{
 const FChannel* C=Channels().Find(Channel);
 return C?C->Lit:0;
}

bool S47ReadableFar::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* What){OK&=B;Lines.Add(FString::Printf(TEXT("%s readable far: %s"),B?TEXT("PASS"):TEXT("FAIL"),What));};
 // 03: far points
 Check(FarDiameterM(300)>=1.5&&FarDiameterM(3000)>FarDiameterM(1000)&&FarDiameterM(1e6)<=20.&&FarDiameterM(3000)/3000.>.004,
  TEXT("a far point stays a few pixels across (0.29 degrees) from 400 m to 4 km, between 1.5 and 20 m"));
 Check(FarGlow(800)==1.&&FarGlow(3000)==1.&&FarGlow(4500)>0&&FarGlow(4500)<1&&FarGlow(FarM)==0&&FarGlow(-1)==0,TEXT("full glow out to 3.75 km, gone at 5 km"));
 Check(FarWanted(true,false,686,0)&&FarWanted(true,false,2900,FarFromM)&&!FarWanted(true,true,686,0)&&!FarWanted(false,false,686,0)&&!FarWanted(true,false,200,FarFromM)&&!FarWanted(true,false,FarM,0),
  TEXT("the lights over the farm show from the motel 686 m off while their area is not loaded (Tom 26 Nov, 04:51); not while the real ones draw; not with the switch off"));
 Check(!FarWanted(true,false,1200,FarFromM)&&FarWanted(true,false,FarFromM+1,FarFromM)&&HandIn(FarFromM,FarFromM)==0&&HandIn(FarFromM+HandOverM,FarFromM)==1&&HandIn(FarFromM+75,FarFromM)>0&&HandIn(FarFromM+75,FarFromM)<1&&HandIn(10,0)==1,
  TEXT("the gate's and the Plaza's far points start where their real lamps stop being drawn (1.5 km) and fade in over 150 m: never both at once"));
 // 04: seen
 {
  double R=900,Deg=22;SeenAsk(true,892,R,Deg);
  double R2=900,Deg2=22;SeenAsk(true,30,R2,Deg2);
  double R3=900,Deg3=22;SeenAsk(false,892,R3,Deg3);
  Check(R==SeenFarM&&Deg==22&&892>R&&R2<=SeenNearM+5&&Deg2>=SeenNearDeg&&R3==900&&Deg3==22,
   TEXT("the gate's lamps are not seen from 892 m (Tom 26 Nov 23:46): 400 m in view at most, close by within 40 m; off as before"));
 }
 // 05: circles
 {
  // Tom's farm circle (56 251 r240) and SARO at about 0 0 in these test terms: the rim kept off SARO, the target inside
  double X=56,Z=251,R=240;CapRing(true,0,0,true,90,300,X,Z,R);
  const double Rim=FVector2D::Distance(FVector2D(X,Z),FVector2D(0,0))-R;
  const bool bIn=FVector2D::Distance(FVector2D(X,Z),FVector2D(90,300))<=R;
  double X2=56,Z2=251,R2=240;CapRing(false,0,0,true,90,300,X2,Z2,R2);
  double X3=2000,Z3=0,R3=200;CapRing(true,0,0,true,2050,0,X3,Z3,R3);
  Check(Rim>=SaroClearM-.01&&bIn&&R>=MinRingM&&R<=240&&X2==56&&R2==240&&X3==2000&&R3==200,
   TEXT("a circle that covered SARO (the farm's r240, «You are inside the circle» at the farm) is shrunk off it with its target inside; one clear of it is not touched; off as before"));
  double X4=10,Z4=10,R4=200;CapRing(true,0,0,true,20,20,X4,Z4,R4);
  Check(R4==MinRingM&&FVector2D::Distance(FVector2D(X4,Z4),FVector2D(20,20))<=R4,TEXT("a target next to SARO keeps a small circle round it"));
 }
 Check(Look(true,true,true)==ELook::Found&&Look(false,true,true)==ELook::Open&&Look(false,false,true)==ELook::Empty&&Look(false,false,false)==ELook::Missed,
  TEXT("the map tells found, open, nothing found and missed apart"));
 Check(LabelTail(ELook::Open,TEXT("02:09"))==TEXT(", good till 02:09")&&LabelTail(ELook::Empty,TEXT("x"))==TEXT(", nothing found")&&LabelTail(ELook::Missed,FString())==TEXT(", missed")&&LabelTail(ELook::Found,TEXT("x")).IsEmpty()
  &&!LabelTail(ELook::Open,TEXT("02:09")).Contains(TEXT("taken")),TEXT("a live circle carries its time; the others say what came of them"));
 Check(!CallChecked(true,false,true)&&CallChecked(true,true,false)&&CallChecked(false,false,true),TEXT("a call's circle is done when its lights were seen, not by standing in it (Tom 19:42: grey with nothing seen)"));
 Check(!CareRingReal(true,false,false,0,0,0,0,300)&&CareRingReal(true,true,false,0,0,0,0,300)&&CareRingReal(true,false,true,100,0,0,0,300)&&!CareRingReal(true,false,true,900,0,0,0,300)&&CareRingReal(false,false,false,0,0,0,0,300),
  TEXT("a careful take rings a place only when something is there: a place not found yet, or tonight's thing inside the ring (Tom 19:38: the empty ring at the transformer)"));
 Check(MayPencil(true,0,false)&&!MayPencil(true,1,false)&&!MayPencil(true,0,true)&&MayPencil(false,3,true),TEXT("one pencilled circle open at a time, and none while Dale has a task out; off as before"));
 return OK;
}

void S47ReadableFar::StartShot(US47Main* Main)
{
 FString Dir;
 if(!FParse::Value(FCommandLine::Get(),TEXT("S47ReadableFarShot="),Dir,false)||Dir.IsEmpty()||!Main)return;
 IFileManager::Get().MakeDirectory(*Dir,true);
 struct FRun{TWeakObjectPtr<US47Main> M;FString Dir;int32 Stage=0;double At=0,Start=0;FVector Aim=FVector::ZeroVector;int32 OnCount=0,OffCount=0;};
 TSharedRef<FRun> R=MakeShared<FRun>();R->M=Main;R->Dir=Dir;R->Start=R->At=FPlatformTime::Seconds();
 const auto Done=[](const TSharedRef<FRun>& Run,bool bGood,const FString& Why)
 {
  UE_LOG(LogTemp,Display,TEXT("S47: readable far shot %s: %s (far points on %d, off %d)"),bGood?TEXT("PASS"):TEXT("FAIL"),*Why,Run->OnCount,Run->OffCount);
  if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.events.ReadableFar")))V->Set(1,ECVF_SetByConsole);
  FPlatformMisc::RequestExitWithStatus(false,bGood?0:1);
 };
 FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([R,Done](float)
 {
  US47Main* M=R->M.Get();if(!M)return false;
  const double Now=FPlatformTime::Seconds();
  if(Now-R->Start>240){Done(R,false,TEXT("timeout"));return false;}
  if(!M->Flow||M->Flow->bStarting||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->World||!M->UI||S47Startup::Blocking())return true;
  const auto Go=[&](int32 N){R->Stage=N;R->At=Now;};
  if(R->Stage==0){US47Flow::FStart S;S.bDev=true;S.bFreeform=true;S.CaseId=0;M->Flow->StartGame(S);Go(1);return true;}
  if(!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Director)return true;
  FS47FreeformSession& F=*M->Freeform;FS47FreeformDirector& D=*F.Director;
  if(R->Stage==1)
  {
   if(Now-R->At<3||M->World->bBusy)return true;
   const double Hour=FMath::Fmod(F.Clock(),86400.);
   F.TestAdvance(FMath::Fmod(22.5*3600.-Hour+86400.,86400.));
   M->UI->Close(true);
   if(!D.ForceAt(TEXT("farm_lights"),TEXT("farm"))&&!D.Force(TEXT("farm_lights"))){Done(R,false,TEXT("the farm lights would not start"));return false;}
   // the lights in road-local terms, from SARO's
   const FVector A=D.EventAnchor();double Rx=0,Rz=0;S47OpenLand::RoadOf(M->Web->Area(),A.X,A.Z,Rx,Rz);R->Aim=FVector(Rx,A.Y,Rz);
   UE_LOG(LogTemp,Display,TEXT("S47: readable far shot: farm lights at %.0f %.0f (road), area %s"),Rx,Rz,*M->Web->Area());
   M->World->Enter(TEXT("road"));Go(2);return true;
  }
  if(R->Stage==2)
  {
   if(Now-R->At<4||M->World->bBusy)return true;
   if(M->Web->Area()!=TEXT("road")){Done(R,false,TEXT("not in the road's area"));return false;}
   // out on the land 1.4 km south of the lights, as Tom was at the motel but in another area
   const FVector Stand=S47OpenLand::FromRoad(TEXT("road"),R->Aim.X-250,R->Aim.Z+1400);
   M->Player->Place(Stand.X,Stand.Z,0);Go(21);return true;
  }
  if(R->Stage==21)
  {
   if(Now-R->At<1)return true;
   FVector Ground;if(!GroundHere(M,R->Aim.X,R->Aim.Z,Ground)){Done(R,false,TEXT("no ground"));return false;}
   const FVector Target=Ground+FVector(0,28,0),Eye=S47Three::ToThree(M->Player->EyeUE()),To=Target-Eye;
   M->Player->Yaw=FMath::Atan2(-To.X,-To.Z);M->Player->Pitch=FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size());
   UE_LOG(LogTemp,Display,TEXT("S47: readable far shot: player in road at %.0f %.0f, %.0f m from the lights, event %s age %.0f"),Eye.X,Eye.Z,FVector2D(To.X,To.Z).Size(),*D.EventId(),D.EventAge());
   Go(3);return true;
  }
  if(R->Stage==3){if(Now-R->At<6)return true;R->OnCount=Shown(TEXT("lights"));FScreenshotRequest::RequestScreenshot(R->Dir/TEXT("far-on.png"),true,false);Go(4);return true;}
  if(R->Stage==4){if(Now-R->At<1.5)return true;if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.events.ReadableFar")))V->Set(0,ECVF_SetByConsole);Go(5);return true;}
  if(R->Stage==5){if(Now-R->At<3)return true;R->OffCount=Shown(TEXT("lights"));FScreenshotRequest::RequestScreenshot(R->Dir/TEXT("far-off.png"),true,false);Go(6);return true;}
  if(R->Stage==6){if(Now-R->At<2)return true;Done(R,R->OnCount>0&&R->OffCount==0,TEXT("pictures written"));return false;}
  return true;
 }),0.f);
}

// ---- CIRCLE-FEEDBACK-20261127: see the header ----
static TAutoConsoleVariable<int32> CVarCircleFeedback(TEXT("s47.events.CircleFeedback"),1,TEXT("CIRCLE-FEEDBACK-20261127 (Tom 27 Nov, TOM-1127-12): 1 inside a live red circle the needle aims at what it points at, the entry toast says what to look for, Dale says one recorded line on the walkie, and the trip's end says whether anything came of it. 0 = as before."),ECVF_Default);
bool S47CircleFeedback::On(){return CVarCircleFeedback.GetValueOnAnyThread()!=0;}
FString S47CircleFeedback::LookFor(const FString& Why,bool bPlace,bool bFound)
{
 if(Why==TEXT("call"))return TEXT("two lights by a gate");
 if(Why==TEXT("care"))return TEXT("what changed at a place you know");
 if(Why==TEXT("file"))return TEXT("what April's last line points at");
 if(Why==TEXT("side"))return TEXT("whatever is putting out that faint return");
 if(Why==TEXT("crosstalk"))return TEXT("what the carrier pointed at");
 if(bPlace)return bFound?TEXT("what changed since you were here"):TEXT("a place nobody has logged");
 return TEXT("anything that does not belong");
}
FString S47CircleFeedback::EntryToast(const FString& Why,bool bPlace,bool bFound,bool bSpotlight)
{
 return FString::Printf(TEXT("CIRCLE / %s Look for: %s."),bSpotlight?TEXT("The spotlight reaches into it."):TEXT("You are inside it."),*LookFor(Why,bPlace,bFound));
}
const TCHAR* S47CircleFeedback::DaleLine()
{
 // a take the dale bank has (unreal/Narrative/DaleVoice/manifest.json, FF_WALKIE_place_place_1, status voice): no new voice
 return TEXT("DALE: That place? It is only a place. Look, photograph, write, drive back. Out.");
}
FString S47CircleFeedback::TripToast(bool bFound)
{
 return bFound?TEXT("CIRCLE / Logged. Circle closed."):TEXT("CIRCLE / Nothing out there.");
}
bool S47CircleFeedback::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* What){OK&=B;Lines.Add(FString::Printf(TEXT("%s circle feedback: %s"),B?TEXT("PASS"):TEXT("FAIL"),What));};
 const FString Call=EntryToast(TEXT("call"),false,false,false);
 Check(Call==TEXT("CIRCLE / You are inside it. Look for: two lights by a gate."),TEXT("entering the drive-out's circle says what to look for: two lights by a gate"));
 bool bShort=true,bClean=true;
 for(const TCHAR* Why:{TEXT(""),TEXT("call"),TEXT("care"),TEXT("file"),TEXT("side"),TEXT("crosstalk")})for(int32 K=0;K<8;++K)
 {
  const FString T=EntryToast(Why,(K&1)!=0,(K&2)!=0,(K&4)!=0);
  bShort&=T.Len()<=100;bClean&=!T.ToLower().Contains(TEXT("taken"))&&T.StartsWith(TEXT("CIRCLE / "));
 }
 Check(bShort&&bClean,TEXT("every entry toast is short, under the circle's head, and never says taken"));
 Check(LookFor(FString(),true,false)!=LookFor(FString(),true,true)&&LookFor(FString(),false,false)==TEXT("anything that does not belong"),TEXT("a slip's circle says whether its place is new or known"));
 Check(TripToast(true)==TEXT("CIRCLE / Logged. Circle closed.")&&TripToast(false)==TEXT("CIRCLE / Nothing out there."),TEXT("the trip's end says whether anything came of it"));
 Check(FString(DaleLine()).StartsWith(TEXT("DALE: "))&&FString(DaleLine()).EndsWith(TEXT(" Out.")),TEXT("Dale's line on entering is one of his recorded walkie lines"));
 return OK;
}
