#include "S47WeekCase.h"
#include "S47DreadHaunt.h" // DREAD-SETS-20261202 (s47.horror.SetsQuiet)
#include "S47FarmHides.h"
#include "S47CaseShot.h"
#include "S47FieldChase.h"
#include "S47VisitAttention.h"
#include "S47PaleBody.h"
#include "S47PaleMotion.h"
#include "S47TripoCreature.h"
#include "S47CreatureClips.h"
#include "S47FarmBuildings.h"
#include "S47FarmDressing.h"
#include "S47FarmWindmill.h"
#include "S47FarmWorld.h"
#include "S47CameraKit.h"
#include "S47Dossier.h"
#include "S47Drive.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Glimpses.h"
#include "S47Noise.h"
#include "S47Script.h"
#include "S47Sneak.h"
#include "S47Sky.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Audio.h"
#include "S47Walker.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "Components/SpotLightComponent.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WeekSearch,Log,All);

namespace S47Week{double Pace(const US47Main* M);}

// PLAN-CHECK-1 (TODO; UKESAKER patch 4, s47.week.Searcher): phase three's searcher in the world. Its brain is FS47FarmSearcher
// (S47FarmHides.h), stepped on the observation contract's clues only: what its eye saw (FS47FieldChase::Sees, the Tall One's temper, real
// lines of sight), what it heard (FS47FieldChase::Hears: the feet, things that fell, the flash) and a lamp held on it (FS47VisitAttention,
// as at any visit). The player's true place is read only here, by its senses, as FS47FarmSite::ChaseSees does; the brain never gets it.
// Its body is the Tall One's (S47KindBody::Tall, as a site visit draws it), its light a spot over its head going ahead of it. The case's
// cab rules read where it is through SearcherFeed. Nothing here is saved: on the ground nothing is, and a Continue redoes the night with
// the same seed (the same order of places).
namespace S47WeekSearchLocal
{
 TAutoConsoleVariable<float> CvLumens(TEXT("s47.weeksearch.Lumens"),9000.f,TEXT("PLAN-CHECK-1: the light the week case's searcher holds ahead of it, lumens."));
 TAutoConsoleVariable<float> CvCone(TEXT("s47.weeksearch.Cone"),16.f,TEXT("PLAN-CHECK-1: that light's outer cone, degrees."));
 const FLinearColor Cold(.82f,.88f,1.f);
 constexpr double EyeUp=2.3,LightUp=2.5,StuckSeconds=3.,StuckM=.6,SoundFresh=240.;
 bool LiveEnough(US47Main* M){return !IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting()&&IsValid(M);}
 double Flat(const FVector& A,const FVector& B){return FVector2D::Distance(FVector2D(A.X,A.Z),FVector2D(B.X,B.Z));}
 TOptional<FVector> InitialSoundTarget(double InSoundTime,double NowSeconds,const FVector& InSoundAt)
 {
  if(InSoundTime>0.&&FMath::IsFinite(InSoundTime)&&FMath::IsFinite(NowSeconds)&&NowSeconds-InSoundTime<SoundFresh)return InSoundAt;
  return TOptional<FVector>();
 }
 bool CanFrameFlash(bool bDrawn,const FVector& Eye,double Yaw,const FVector& BodyAt)
 {
  const FVector2D Fwd(-FMath::Sin(Yaw),-FMath::Cos(Yaw)),To(BodyAt.X-Eye.X,BodyAt.Z-Eye.Z);
  return bDrawn&&To.Size()>.5&&FVector2D::DotProduct(Fwd,To.GetSafeNormal())>FMath::Cos(FMath::DegreesToRadians(30.));
 }
 void CollectFreshNoises(FS47FieldChase::FSense& Sense)
 {
  for(const S47Noise::FNoise& Fell:S47Noise::Fresh(.4))Sense.Noises.Add({Fell.At,Fell.Loudness});
 }
}

struct FS47WeekCase::FSearchRun
{
 FS47FarmSearcher Brain;
 TSharedPtr<FS47PaleBody> Body;               // built once, kept between runs
 TWeakObjectPtr<USpotLightComponent> Light;   // the same
 FS47VisitAttention Attn;
 TArray<FVector> Points,Looks;TArray<FString> Labels;
 FVector At=FVector::ZeroVector,Goal=FVector::ZeroVector,Look=FVector::ZeroVector;
 double Yaw=0,Clock=0,Pace=0,SweepT=0;
 bool bGone=false,bGaveUp=false,bTaken=false,bSaidIn=false,bDrawn=false,bStuckNow=false,bFlashRecorded=false;
 bool bNoHides=false;      // no hiding place drawn: the old reserve stands (no feed, no giving up of its own)
 bool bBreachDue=false,bWasDriving=false,bSaidDown=false;int32 BreachSaid=0;double UpInHide=0;
 double HoldLeft=0;        // WEEKPATCH5-20261202 (s47.week.BreachHold): seconds of play it stays in the shed before it steps out
 S47FarmHides::FFlashFreezeState FlashFreeze;
 int32 PassedSaid=0,InHide=-1;
 FVector PlayerWas=FVector::ZeroVector;bool bPlayerWas=false,bLampWas=false;
 FVector StuckFrom=FVector::ZeroVector;double StuckFor=0;
 FString LastWhy;
 bool Feed(double NearCabM,const FVector& From,double& OutDist,bool& bOutNear) const
 {
  if(!Brain.Began())return false;
  bOutNear=false;OutDist=1e4;
  if(bGone||bTaken||HoldLeft>0)return true; // (still in the shed: nothing at the truck yet)
  OutDist=S47WeekSearchLocal::Flat(From,At);bOutNear=OutDist<NearCabM;
  return true;
 }
 double TryFlashFreeze(const FVector& Eye,double InYaw,bool bFramed,bool bClear)
 {
  if(!bFramed||!bClear||FlashFreeze.bHeld)return 0.;
  const double Hold=S47CameraKit::Held(Eye,InYaw,At);
  return S47FarmHides::ActivateFlashFreeze(FlashFreeze,Hold,Eye);
 }
 void Reset(){Brain=FS47FarmSearcher();Attn.Reset();Points.Reset();Looks.Reset();Labels.Reset();At=Goal=Look=FVector::ZeroVector;Yaw=Clock=Pace=SweepT=0;
  bGone=bGaveUp=bTaken=bSaidIn=bStuckNow=bFlashRecorded=false;bNoHides=bBreachDue=bWasDriving=bSaidDown=false;BreachSaid=0;UpInHide=0;HoldLeft=0;FlashFreeze.Reset();PassedSaid=0;InHide=-1;bPlayerWas=bLampWas=false;StuckFor=0;LastWhy.Reset();}
};

bool FS47WeekCase::SearchGaveUp() const{return Search.IsValid()&&Search->bGaveUp;}

FString FS47WeekCase::SearchText() const
{
 if(!S47FarmHides::On())return TEXT("searcher off (s47.week.Searcher 0: the reserve)");
 if(!Search.IsValid()||!Search->Brain.Began())return TEXT("no searcher out");
 const FS47FarmSearcher& B=Search->Brain;
 if(Search->HoldLeft>0)return FString::Printf(TEXT("searcher still in the shed, out in %.1f s (s47.week.BreachHold)"),Search->HoldLeft);
 return FString::Printf(TEXT("searcher %s, %d of %d looks, %.0f of %.0f s%s%s%s"),FS47FarmSearcher::DoName(B.Doing()),B.Looks(),FS47FarmSearcher::MaxLooks,B.Age(),FS47FarmSearcher::GiveUpSeconds,
  Search->bDrawn?TEXT(""):TEXT(", no body drawn"),Search->bGaveUp?TEXT(", gave up"):TEXT(""),Search->LastWhy.IsEmpty()?TEXT(""):*(TEXT(" (")+Search->LastWhy+TEXT(")")));
}

// The farm's hiding places in the area's metres: each past its prop from the shed, looked at from one side; one whose point or both
// sides stand in something solid, or whose prop is not drawn, is left out (and said so in Log).
bool FS47WeekCase::BuildHides(TArray<FVector>& Points,TArray<FVector>& Looks,TArray<FString>& Labels,FString* Log) const
{
 Points.Reset();Looks.Reset();Labels.Reset();
 const FVector2D Shed=ShedRoad();
 const auto Free=[](const FVector2D& P,double R){return !S47FarmBuildings::Blocked(P.X,P.Y,R)&&!S47FarmDressing::Covers(P.X,P.Y,R);};
 const auto Area=[](const FVector2D& P){return S47FarmWorld::RoadToArea(TEXT("saro"),FVector(P.X,S47FarmWorld::FloorRoad(P.X,P.Y),P.Y));};
 for(const S47FarmHides::FHide& H:S47FarmHides::Hides(TEXT("farm")))
 {
  const FVector2D Pt=S47FarmHides::PointOf(H,Shed);
  const bool bDitch=H.Which==2||FCString::Strcmp(H.Id,TEXT("ditch"))==0;
  const bool bThere=H.Which==1?S47FarmWindmill::Available():bDitch?(S47FarmDressing::Available()&&S47FarmDressing::Covers(H.PropX,H.PropZ,.1)&&S47FarmWorld::InRoadAccess(Pt.X,Pt.Y)):S47FarmDressing::Available();
  FVector2D Lk=S47FarmHides::LookOf(H,Shed,1);
  if(!Free(Lk,.5))Lk=S47FarmHides::LookOf(H,Shed,-1);
  if(!bThere||!Free(Pt,.35)||!Free(Lk,.5))
  {
   if(Log)*Log+=FString::Printf(TEXT("%s left out (%s); "),H.Id,!bThere?TEXT("not drawn"):!Free(Pt,.35)?TEXT("its point is in something solid"):TEXT("no free side to look from"));
   continue;
  }
  Points.Add(Area(Pt));Looks.Add(Area(Lk));Labels.Add(H.Label);
 }
 return Points.Num()>0;
}

FString FS47WeekCase::HidesText() const
{
 TArray<FVector> Points,Looks;TArray<FString> Labels;FString Left;
 BuildHides(Points,Looks,Labels,&Left);
 FString Out;
 const FVector Me=M&&M->Player?M->Player->Pos:FVector::ZeroVector;
 for(int32 I=0;I<Points.Num();++I)Out+=FString::Printf(TEXT("%s%s %.0f m (looked at from %.1f m to the side)"),I?TEXT("; "):TEXT(""),*Labels[I],S47WeekSearchLocal::Flat(Me,Points[I]),S47FarmHides::LookSide);
 if(Out.IsEmpty())Out=TEXT("no hiding places drawn at the farm");
 if(!Left.IsEmpty())Out+=TEXT(". ")+Left;
 return Out+TEXT(". ")+SearchText();
}

bool FS47WeekCase::DevSearchFrom(bool bTruck,FString& Why)
{
 if(!S47FarmHides::On()){Why=TEXT("s47.week.Searcher is 0");return false;}
 if(!HoldsGround()){Why=TEXT("the case is not on the ground at the shed");return false;}
 if(bTruck)
 {
  const FS47DriveController* D=M&&M->World&&M->World->bDriving?M->World->CabDrive():nullptr;
  if(!D){Why=TEXT("not in the truck");return false;}
  SoundAt=D->Pos;SoundTime=FPlatformTime::Seconds();
 }
 else{SoundTime=0;SoundAt=FVector::ZeroVector;}
 if(S.Phase==EPhase::Phase3)StopSearch(); // a fresh search from here
 if(S.Phase!=EPhase::Phase3&&!DevPhase(EPhase::Phase3,Why))return false;
 return true;
}

void FS47WeekCase::StartSearch()
{
 using namespace S47WeekSearchLocal;
 if(!M||!M->Web||M->Web->Area()!=TEXT("saro")||!M->Player||!M->Freeform)return;
 if(!Search)Search=MakeShared<FSearchRun>();
 FSearchRun& R=*Search;
 R.Reset();
 FString Left;
 if(!BuildHides(R.Points,R.Looks,R.Labels,&Left))
 {
  // Review: no hiding place drawn (the farm's props not imported): no searcher of its own; the plain reserve and the search's cap stand.
  R.bNoHides=true;SearcherFeed=nullptr;
  UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: no hiding places drawn at the farm (%s): no searcher, the reserve stands"),*Left);
  return;
 }
 const FVector Home=ShedDoor();
 const TOptional<FVector> Sound=InitialSoundTarget(SoundTime,FPlatformTime::Seconds(),SoundAt);
 R.Brain.Begin(R.Points,R.Looks,Home,Sound,M->Freeform->Seed()^(S.CaseNight*7919));
 // Review: it comes out facing where it goes first (the sound, else its first place), never the player.
 {
  const FVector First=Sound.IsSet()?*Sound:R.Brain.OrderNow().Num()>0?R.Points[R.Brain.OrderNow()[0]]:Home+FVector(0,0,-1);
  R.At=Home;R.Yaw=FMath::Atan2(First.Z-Home.Z,First.X-Home.X);R.Clock=0;
 }
 // WEEKPATCH5-20261202 (UKESAKER patch 4, s47.week.BreachHold): on foot near the door as it bursts (the door throws her back within
 // 2.8 m, FS47FarmShedDoor::Breach), a few seconds to run before it steps out; its brain waits with it (its ninety seconds too).
 {
  const bool bDrivingNow=M->World&&M->World->bDriving;
  R.HoldLeft=S47FarmHides::HoldFor(S47FarmHides::BreachHoldOn(),Flat(M->Player->Pos,Home),bDrivingNow);
 }
 // The body: the Tall One's, as a site visit has it (FS47FarmSite::PutBody); without it the search still runs (and the cab still reads it).
 if(!R.Body){R.Body=MakeShared<FS47PaleBody>();R.Body->CreatureAsset=S47KindBody::Tall;R.Body->Style=ES47PaleStyle::Tall;}
 R.bDrawn=(R.Body->bBuilt||R.Body->Build(M->Web.Get(),TEXT("#root"),TEXT("WeekSearcher")))&&R.Body->Creature.Ready();
 // The cab's rules read it from here on (S47WeekCaseCab.cpp: ReadSearcher).
 const TWeakPtr<FSearchRun> Weak=Search;
 SearcherFeed=[this,Weak](double& OutDist,bool& bOutNear)->bool
 {
  const TSharedPtr<FSearchRun> Run=Weak.Pin();
  if(!Run)return false;
  const FS47DriveController* D=M&&M->World&&M->World->bDriving?M->World->CabDrive():nullptr;
  const FVector From=D?D->Pos:M&&M->Player?M->Player->Pos:ShedDoor();
  return Run->Feed(NearCab,From,OutDist,bOutNear);
 };
 // Where to go: said by StepSearch once the player can take it in (on foot, nothing open), and again on getting out of the truck.
 R.bBreachDue=true;
 UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: the searcher is out, %d hiding places%s, first to %s%s"),R.Points.Num(),Left.IsEmpty()?TEXT(""):*(TEXT(" (")+Left+TEXT(")")),
  Sound.IsSet()?TEXT("the last sound"):TEXT("the hiding places"),R.bDrawn?TEXT(""):TEXT(" (no body drawn)"));
 if(R.HoldLeft>0)UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: the searcher stays in the shed %.1f s (s47.week.BreachHold): time to run"),R.HoldLeft);
}

void FS47WeekCase::StopSearch()
{
 SearcherFeed=nullptr;
 if(!Search)return;
 FSearchRun& R=*Search;
 if(S47WeekSearchLocal::LiveEnough(M))
 {
  if(R.Body&&R.Body->bBuilt)R.Body->Apply(false,R.At,R.Yaw,R.Yaw,0,0,R.Clock,FS47PaleBody::EPose::Walk);
  if(USpotLightComponent* L=R.Light.Get()){L->SetIntensity(0.f);L->SetVisibility(false);}
 }
 const bool bWas=R.Brain.Began();
 R.Reset();
 if(bWas&&S47WeekSearchLocal::LiveEnough(M))UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: the searcher is put away"));
}

bool FS47WeekCase::FlashSeen(const FVector& Eye,double Yaw)
{
 using namespace S47WeekSearchLocal;
 if(!Search||!Search->Brain.Began()||Search->bGone||Search->bTaken||Search->HoldLeft>0||!M||!M->Web)return false;
 FSearchRun& R=*Search;
 // Loud where the player is: it hears that only as it hears anything (its own ears' rules: S47Noise, Hears, next step).
 S47Noise::Make(Eye,2.,TEXT("flash"),true);
 const FVector BodyEye=R.At+FVector(0,EyeUp,0);
 UWorld* W=M->Web->GetWorld();
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47WeekSearchFlash),true);
 if(M->Player)Q.AddIgnoredActor(M->Player);
 if(R.Body)for(const auto& Part:R.Body->All)if(auto* C=Part.Get())Q.AddIgnoredComponent(C);
 FHitResult Hit;
 const bool bClear=!W||!W->LineTraceSingleByChannel(Hit,S47Three::ToUE(BodyEye),S47Three::ToUE(Eye),ECC_Visibility,Q);
 if(!S47CameraKit::GivesAway(Eye,BodyEye,bClear))return false;
 // In the frame: the better find, once a case (the flash's price is the sound above).
 const bool bFramed=CanFrameFlash(R.bDrawn,Eye,Yaw,BodyEye);
 if(bFramed&&!R.bFlashRecorded&&M->Freeform)
 {
  R.bFlashRecorded=true;
  const FString Key=FString::Printf(TEXT("weekcase_flash_d%d"),S.CaseNight);
  if(!M->Freeform->HasFinding(Key))M->Freeform->RecordEvidence(Key,S47FarmHides::FlashRecord(S47Script::PlayerClock(M->Freeform->Clock())));
  M->Freeform->TagEvidence(Key,S47Dossier::EKind::Tall,S47Dossier::EType::Shape);
  UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: the flash caught the searcher %.0f m off: the better find"),Flat(Eye,BodyEye));
 }
 R.TryFlashFreeze(Eye,Yaw,bFramed,bClear);
 return true;
}

void FS47WeekCase::StepSearch(double Dt)
{
 using namespace S47WeekSearchLocal;
 if(!S47FarmHides::On()||S.Phase!=EPhase::Phase3)
 {
  if(Search&&(Search->Brain.Began()||Search->bNoHides))StopSearch();
  return;
 }
 if(!M||!M->Player||!M->Web||M->Web->Area()!=TEXT("saro")||!M->Freeform||!M->Night)return;
 if(!Search||(!Search->Brain.Began()&&!Search->bNoHides))StartSearch();
 if(!Search||Search->bNoHides||!Search->Brain.Began())return;
 FSearchRun& R=*Search;
 if(R.bGone||R.bTaken)return;
 auto* F=M->Freeform.Get();
 const bool bHeldGame=F->Held()||M->ModalOpen();
 const double D=bHeldGame?0.:Dt*S47Week::Pace(M);
 UWorld* W=M->Web->GetWorld();
 if(!W)return;
 const bool bDriving=M->World&&M->World->bDriving;
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FS47GlimpsesIn View=M->Night->GlimpseIn(true);
 const bool bLampOn=M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
 const bool bLampUp=bLampOn&&!R.bLampWas;R.bLampWas=bLampOn;
 double PlayerPace=R.bPlayerWas&&D>0?Flat(Feet,R.PlayerWas)/D:0.;
 if(PlayerPace>12)PlayerPace=0; // put somewhere, not walking there
 R.PlayerWas=Feet;R.bPlayerWas=true;
 // In a hiding place (on foot): the player's own reading of where they are, for its senses and the thoughts, never for its brain.
 {
  TArray<FVector2D,TInlineAllocator<6>> Pts;for(const FVector& P:R.Points)Pts.Add(FVector2D(P.X,P.Z));
  R.InHide=bDriving?-1:S47FarmHides::In(Pts,Feet.X,Feet.Z);
 }
 const double Lowness=M->Player->Sneak();
 const bool bLowDark=S47Sneak::LowAndDark(Lowness,bLampOn);
 if(R.InHide>=0&&!R.bSaidIn&&bLowDark){R.bSaidIn=true;Think(S47FarmHides::ThoughtIn(),4.f);}
 // Review: in a place but standing or lit, a while: one short word how (once a search)
 R.UpInHide=R.InHide>=0&&!bLowDark?R.UpInHide+D:0.;
 if(!R.bSaidDown&&R.UpInHide>=1.){R.bSaidDown=true;Think(S47FarmHides::ThoughtGetDown(),3.f);}
 // Review: the breach's word where to go, once the player can take it in: on foot, nothing open, a moment after the breach; and again
 // on getting out of the truck (at most twice a search)
 if(R.bWasDriving&&!bDriving&&R.BreachSaid<2)R.bBreachDue=true;
 R.bWasDriving=bDriving;
 if(R.bBreachDue&&!bDriving&&!bHeldGame&&M->UI&&R.Clock>=1.&&R.Points.Num()>0)
 {
  int32 Near=0;for(int32 I=1;I<R.Points.Num();++I)if(Flat(Feet,R.Points[I])<Flat(Feet,R.Points[Near]))Near=I;
  R.bBreachDue=false;++R.BreachSaid;
  Think(*S47FarmHides::BreachThought(R.Labels[Near]),5.f);
 }
 // WEEKPATCH5-20261202 (s47.week.BreachHold): still in the shed: not drawn, no light, its brain not stepped (the word where to hide
 // above still comes a second in). Then it steps out, its light coming up as at any start.
 if(R.HoldLeft>0)
 {
  R.HoldLeft-=D;R.Clock+=D;
  if(R.Body&&R.Body->bBuilt)R.Body->Apply(false,R.At,R.Yaw,R.Yaw,0,0,R.Clock,FS47PaleBody::EPose::Walk);
  if(R.HoldLeft<=0)
  {
   R.HoldLeft=0;R.Clock=0;
   S47CaseShot::HideBreachArm();
   UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: the searcher steps out of the shed"));
  }
  return;
 }

 // ---- its senses (as FS47FarmSite::ChaseSees): real lines of sight, its ears, the night ----
 const FVector BodyEye=R.At+FVector(0,EyeUp,0);
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47WeekSearchSight),true);
 if(R.Body)for(const auto& Part:R.Body->All)if(auto* C=Part.Get())Q.AddIgnoredComponent(C);
 const auto Clear=[W,&Q,bDriving](const FVector& A,const FVector& B)
 {
  FHitResult Hit;
  if(!W->LineTraceSingleByChannel(Hit,S47Three::ToUE(A),S47Three::ToUE(B),ECC_Visibility,Q))return true;
  return bDriving&&FVector::Dist(S47Three::ToThree(Hit.ImpactPoint),B)<2.5;
 };
 FS47FieldChase::FSense Sense;
 Sense.BodyEye=BodyEye;Sense.BodyForward=FVector(FMath::Cos(R.Yaw),0,FMath::Sin(R.Yaw));
 Sense.PlayerEye=View.Cam.Pos;Sense.PlayerFeet=Feet;Sense.PlayerSpeed=PlayerPace;
 Sense.Lowness=S47FarmHides::SenseLowness(Lowness,bLampOn,R.InHide>=0);
 Sense.bLampOn=bLampOn;Sense.bLampRaised=bLampUp;Sense.bDriving=bDriving;
 const S47Weather::FLive& Wx=S47Weather::Live();
 const double Daylight=M->Life&&M->Life->Sky.IsValid()?M->Life->Sky->Daylight():0.;
 Sense.SightScale=S47Weather::SightScale(M->Web->MoonLightNow(),Wx.bOn?Wx.Dust:0.,Daylight,bLampOn);
 Sense.HearScale=Wx.bOn?1.-.5*FMath::Clamp(Wx.Wind,0.,1.):1.;
 CollectFreshNoises(Sense);
 const bool bAlert=R.Brain.Doing()==FS47FarmSearcher::EDo::Hunt||R.Brain.Doing()==FS47FarmSearcher::EDo::Look;
 const bool bSeen=D>0&&FS47FieldChase::Sees(2,Sense,Clear,bAlert);
 FS47FieldChase::EBy By=FS47FieldChase::EBy::Sound;
 const TOptional<FVector> Heard=D>0?FS47FieldChase::Hears(2,Sense,Clear,By):TOptional<FVector>();
 FS47Observed Obs=FS47FieldChase::Observe(bSeen,Feet,Heard,By); // the player's feet go in only where it sees them
 // A lamp on it holds it as at any visit, and shows it where the lamp shines from.
 {
  FS47VisitAttention::FIn A;
  A.bLampOn=bLampOn;A.Lamp=View.Cam.Pos;A.BodyDist=FVector::Dist(BodyEye,Feet);A.bCalm=true;
  const FVector ToBody=BodyEye-View.Cam.Pos;const double Reach=ToBody.Size();
  if(bLampOn&&R.bDrawn&&Reach<FS47VisitAttention::BeamReach&&Reach>.1&&FVector::DotProduct(View.Cam.Forward,ToBody/Reach)>.9)
  {
   FHitResult Block;
   A.bBeam=!W->LineTraceSingleByChannel(Block,S47Three::ToUE(View.Cam.Pos),S47Three::ToUE(BodyEye),ECC_Visibility,Q)||FVector::Dist(S47Three::ToThree(Block.ImpactPoint),BodyEye)<1.;
  }
  R.Attn.Step(D,A,FMath::FRand());
  if(R.Attn.Doing()==FS47VisitAttention::EDo::Watch)Obs.Held=S47Observe::Clue(ES47From::Lamp,R.Attn.LookAt());
 }

 // ---- its brain, on the clues ----
 S47FarmHides::StepFlashFreeze(R.FlashFreeze,D);
 FS47FarmSearcher::FIn In;
 In.Dt=D;In.Body=R.At;In.Obs=Obs;In.bHeld=R.Attn.Holding()||R.FlashFreeze.Left>0;In.HeldLook=R.Attn.Holding()?R.Attn.LookAt():R.FlashFreeze.Left>0?R.FlashFreeze.LookAt:R.Look;In.bMayTake=!bDriving&&R.bDrawn; // (never a body the player could not see: without its model it only searches)
 In.bStuck=R.bStuckNow;
 const FS47FarmSearcher::FOut O=R.Brain.Step(In);
 R.bStuckNow=false;
 if(*O.Why){R.LastWhy=O.Why;UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: searcher: %s (%s)"),O.Why,*SearchText());}
 if(O.bSign)
 {
  Think(*S47SetsQuiet::Say(S47FarmHides::ThoughtSeen()),3.5f);
  if(M->Audio){M->Audio->Beep(34.f,1.4f,.24f,0,TEXT("sine"));M->Audio->Beep(51.f,.6f,.1f,.2f,TEXT("sine"));}
 }
 // CASE-SHOT-20261204 (N-11, s47.week.CaseShot): its light sweeps over the place the player is in and finds nothing: the view onto it, 1 s
 if(O.bLooked&&O.Hide>=0&&O.Hide==R.InHide&&!bSeen)S47CaseShot::Offer(M,S47CaseShot::EKind::Light,R.At+FVector(0,1.5,0),S.CaseNight,TEXT("shed"));
 if(O.bLooked&&O.Hide>=0&&O.Hide==R.InHide&&!bSeen&&R.PassedSaid<2){++R.PassedSaid;Think(*S47SetsQuiet::Say(S47FarmHides::ThoughtPassed()),4.f,.6);}
 if(O.bGaveUp){Think(*S47SetsQuiet::Say(S47FarmHides::ThoughtGaveUp()),4.f,1.);S47SetsQuiet::AllClear(M,R.At,false,false);} // DREAD-SETS: its steps going off, the crickets back
 if(O.bTake&&F->Taken)
 {
  if(F->Taken->TakeNow(ES47Taker::Tall,TEXT("the Alderete place"))){R.bTaken=true;UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: the searcher took the player"));}
  else{R.Brain.SendBack();Think(*S47SetsQuiet::Say(S47FarmHides::ThoughtLetGo()),4.5f,.5);S47SetsQuiet::AllClear(M,R.At,false,false);UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: the searcher reached the player, the taking was refused: it goes back"));}
 }
 if(O.bHome){R.bGone=true;R.bGaveUp=true;UE_LOG(LogS47WeekSearch,Display,TEXT("S47: week case: the searcher is back in the shed"));}

 // ---- its legs and body (as FS47FarmSite::StepBody: straight on, a little round what is in the way) ----
 R.Clock+=D;R.Goal=O.Goal;R.Look=O.Look;
 double Speed=O.Pace;bool bBack=false;
 if(R.Attn.Holding()&&R.Attn.BackSpeed()>0){Speed=R.Attn.BackSpeed();bBack=true;}
 if(R.FlashFreeze.Left>0)Speed=0;
 R.Pace=Speed;
 const FVector FaceAt=Speed>0&&!bBack?R.Goal:R.Look;
 const double Face=FMath::Atan2(FaceAt.Z-R.At.Z,FaceAt.X-R.At.X);
 if(Flat(FaceAt,R.At)>.2)R.Yaw+=FMath::UnwindRadians(Face-R.Yaw)*FMath::Min(1.,D*2.5);
 if(Speed>0&&D>0)
 {
  for(const double Off:{0.,.8,-.8,1.5,-1.5})
  {
   const double Y=R.Yaw+Off;const FVector Dir=FVector(FMath::Cos(Y),0,FMath::Sin(Y))*(bBack?-1.:1.);
   FHitResult Hit;const FVector A=R.At+FVector(0,.55,0);
   if(W->LineTraceSingleByChannel(Hit,S47Three::ToUE(A),S47Three::ToUE(A+Dir*.6),ECC_Visibility,Q))continue;
   const double Adv=FMath::Min(Speed*D,FMath::Max(0.,Flat(R.At,R.Goal)));
   R.At+=Dir*(bBack?Speed*D:Adv);break;
  }
  R.StuckFor+=D;
  if(R.StuckFor>=StuckSeconds){R.bStuckNow=Flat(R.At,R.StuckFrom)<StuckM&&!bBack;R.StuckFor=0;R.StuckFrom=R.At;}
 }
 else{R.StuckFor=0;R.StuckFrom=R.At;}
 {
  FHitResult Floor;
  if(W->LineTraceSingleByChannel(Floor,S47Three::ToUE(R.At+FVector(0,1.5,0)),S47Three::ToUE(R.At-FVector(0,3,0)),ECC_Visibility,Q))
   R.At.Y=FMath::FInterpTo(R.At.Y,S47Three::ToThree(Floor.ImpactPoint).Y,D,12.);
 }
 const bool bOut=!R.bGone&&!R.bTaken;
 const bool bShow=R.bDrawn&&bOut;
 if(R.Body&&R.Body->bBuilt)
 {
  R.Body->Stand=O.Do==FS47FarmSearcher::EDo::Look?ES47Clip::LookAround:ES47Clip::Observe;
  const bool bFreeze=(R.FlashFreeze.Left>0||R.Attn.Doing()==FS47VisitAttention::EDo::Watch)&&R.Body->Creature.Clips&&R.Body->Creature.Clips->Has(ES47Clip::Freeze);
  R.Body->Act=bFreeze?ES47Clip::Freeze:ES47Clip::Num;
  R.Body->Apply(bShow,R.At,R.Yaw,Face,Speed>0?.85:0.,R.Clock*3,R.Clock,FS47PaleBody::EPose::Walk);
 }

 // ---- its light, held ahead of it: over the place it looks at, sweeping; walking, on the ground before it ----
 // (its light also without its model: the player always sees where it is looking)
 USpotLightComponent* L=R.Light.Get();
 if(!bOut)
 {
  if(L&&L->IsVisible()){L->SetIntensity(0.f);L->SetVisibility(false);}
  return;
 }
 if(!L||L->GetOwner()!=M->Web.Get())
 {
  AS47Web* Web=M->Web.Get();
  L=NewObject<USpotLightComponent>(Web,TEXT("S47WeekSearchLight"));
  L->SetupAttachment(Web->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0.f);L->SetLightColor(Cold);
  L->SetAttenuationRadius(3200.f);L->SetCastShadows(true);L->SetCastVolumetricShadow(true);L->SetVolumetricScatteringIntensity(1.6f);
  L->RegisterComponent();R.Light=L;
 }
 R.SweepT+=D;
 const FVector Fwd(FMath::Cos(R.Yaw),0,FMath::Sin(R.Yaw)),Across(-FMath::Sin(R.Yaw),0,FMath::Cos(R.Yaw));
 const FVector From=R.At+FVector(0,LightUp,0)+Fwd*.35;
 FVector Aim;
 if(O.Do==FS47FarmSearcher::EDo::Look||R.Attn.Holding())
 {
  // over the place, slowly across it and back, never quite still: plain where it is looking
  const double Side=FMath::Sin(R.SweepT*.9)*2.2+FMath::Sin(R.SweepT*2.3)*.3;
  Aim=R.Look+Across*Side+FVector(0,.4,0);
 }
 else Aim=R.At+Fwd*7.+Across*(FMath::Sin(R.SweepT*.7)*1.6)+FVector(0,.1,0);
 L->SetWorldLocation(S47Three::ToUE(From));
 L->SetWorldRotation((S47Three::ToUE(Aim)-S47Three::ToUE(From)).Rotation());
 const float Cone=CvCone.GetValueOnGameThread();
 L->SetOuterConeAngle(Cone);L->SetInnerConeAngle(Cone*.45f);
 L->SetIntensity(CvLumens.GetValueOnGameThread()*float(FMath::Clamp(R.Clock/.8,0.,1.)));
 L->SetVisibility(true);
}

bool FS47WeekCase::SearchSelfTest(TArray<FString>& Lines)
{
 using namespace S47WeekSearchLocal;
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString::Printf(TEXT("%s week search: %s"),bOk?TEXT("PASS"):TEXT("FAIL"),*What));};
 const TArray<FVector> Pts={FVector(20,0,0),FVector(0,0,25),FVector(-25,0,0),FVector(0,0,-30)};
 const TArray<FVector> Lks={FVector(20,0,3.6),FVector(3.6,0,25),FVector(-25,0,3.6),FVector(3.6,0,-30)};
 const FVector Home(0,0,0);
 // 1. Breach knockback + hold + SearcherFeed gating while held in the shed.
 {
  FSearchRun Run;
  double OutDist=0;bool bNear=true;
  const bool bBefore=!Run.Feed(NearCab,FVector(2,0,2),OutDist,bNear);
  Run.Brain.Begin(Pts,Lks,Home,TOptional<FVector>(),7);
  Run.At=Home;
  FVector2D PushDir;
  const bool bThrown=FS47FarmShedDoor::BreachPush(FVector2D(.3,1.4),PushDir);
  Run.HoldLeft=S47FarmHides::HoldFor(true,1.4,false);
  const double Shake=S47FarmHides::BreachShake(true,1.4,bThrown,false);
  const bool bHeldFeed=Run.Feed(NearCab,FVector(2,0,2),OutDist,bNear)&&!bNear&&OutDist>=1e4;
  Run.HoldLeft=0.;
  const bool bNearFeed=Run.Feed(NearCab,FVector(3,0,4),OutDist,bNear)&&bNear&&FMath::IsNearlyEqual(OutDist,5.,1e-6);
  const bool bFarFeed=Run.Feed(NearCab,FVector(30,0,0),OutDist,bNear)&&!bNear&&FMath::IsNearlyEqual(OutDist,30.,1e-6);
  Run.bGone=true;
  const bool bGoneFeed=Run.Feed(NearCab,FVector(1,0,1),OutDist,bNear)&&!bNear&&OutDist>=1e4;
  Check(bBefore&&bThrown&&PushDir.Y>0&&Shake>1.0&&bHeldFeed&&bNearFeed&&bFarFeed&&bGoneFeed,
   TEXT("breach knockback pushes outward, holds the searcher in the shed out of SearcherFeed, then tracks near/far cab distance"));
 }
 // 2. Flash-freeze wiring: framing, one-shot hold, step countdown, reset, and null safety.
 {
  FSearchRun Run;
  Run.Brain.Begin(Pts,Lks,Home,TOptional<FVector>(),7);
  Run.At=FVector(0,0,-8);
  Run.bDrawn=true;
  const FVector Eye(0,1.6,0);
  const bool bFramed=CanFrameFlash(true,Eye,0.,Run.At+FVector(0,EyeUp,0));
  const bool bOffCone=!CanFrameFlash(true,Eye,UE_DOUBLE_PI,Run.At+FVector(0,EyeUp,0));
  const bool bNotDrawn=!CanFrameFlash(false,Eye,0.,Run.At+FVector(0,EyeUp,0));
  const double Held=Run.TryFlashFreeze(Eye,0.,bFramed,true);
  const double Second=Run.TryFlashFreeze(Eye,0.,bFramed,true);
  FS47FarmSearcher::FIn In;In.Dt=.25;In.Body=Run.At;
  S47FarmHides::StepFlashFreeze(Run.FlashFreeze,In.Dt);
  In.bHeld=Run.FlashFreeze.Left>0;In.HeldLook=Run.FlashFreeze.LookAt;
  const FS47FarmSearcher::FOut Out=Run.Brain.Step(In);
  const bool bStepFrozen=Run.FlashFreeze.Left>0&&Out.Pace==0.&&Out.Look.Equals(Eye,1e-6);
  const bool bExpired=!S47FarmHides::StepFlashFreeze(Run.FlashFreeze,5.)&&Run.FlashFreeze.Left==0.;
  Run.Reset();
  Run.Brain.Begin(Pts,Lks,Home,TOptional<FVector>(),7);
  Run.At=FVector(0,0,-8);Run.bDrawn=true;
  const double AfterReset=Run.TryFlashFreeze(Eye,0.,bFramed,true);
  FS47WeekCase NullCase(nullptr);
  const bool bNullSafe=!NullCase.FlashSeen(Eye,0.)&&!NullCase.SearchGaveUp()&&NullCase.SearchText().Len()>0;
  Check(bFramed&&bOffCone&&bNotDrawn&&Held>0.&&Second==0.&&bStepFrozen&&bExpired&&AfterReset>0.&&bNullSafe,
   TEXT("flash freeze triggers once per search when framed and clear, freezes pace toward the flash eye, and resets safely"));
 }
 // 3. Sound-lure wiring: fresh initial target and S47Noise::Fresh intake without dropping the 5th loud lure.
 {
  const FVector CabSound(12,0,-6);
  const bool bFresh=InitialSoundTarget(100.,200.,CabSound).IsSet()&&InitialSoundTarget(100.,200.,CabSound)->Equals(CabSound,1e-6);
  const bool bStale=!InitialSoundTarget(100.,100.+SoundFresh,CabSound).IsSet()&&!InitialSoundTarget(0.,200.,CabSound).IsSet();
  S47Noise::Clear();
  for(int32 I=0;I<4;++I)S47Noise::Make(FVector(50.+I,0,50.),.1,TEXT("quiet step"),false);
  const FVector LureAt(-8,0,-8);
  S47Noise::Make(LureAt,1.8,TEXT("thrown stone"),false);
  FS47FieldChase::FSense Sense;
  Sense.BodyEye=FVector(0,EyeUp,0);Sense.BodyForward=FVector(1,0,0);
  CollectFreshNoises(Sense);
  S47Noise::Clear();
  FS47FieldChase::EBy By=FS47FieldChase::EBy::Sight;
  const TOptional<FVector> Heard=FS47FieldChase::Hears(2,Sense,[](const FVector&,const FVector&){return true;},By);
  FS47FarmSearcher Br;Br.Begin(Pts,Lks,Home,TOptional<FVector>(),3);
  FS47FarmSearcher::FIn In;In.Dt=.2;In.Body=Home;In.Obs=FS47FieldChase::Observe(false,FVector::ZeroVector,Heard,By);
  const FS47FarmSearcher::FOut Out=Br.Step(In);
  Check(bFresh&&bStale&&Sense.Noises.Num()==5&&Heard.IsSet()&&Heard->Equals(LureAt,1e-6)&&Out.Do==FS47FarmSearcher::EDo::ToSound&&Out.Goal.Equals(LureAt,1e-6)&&Out.Hide<0,
   TEXT("sound lures preserve initial fresh target and all fresh S47Noise cues so loud thrown lures draw the searcher"));
 }
 // 4. Null / off-area world wrappers.
 {
  FS47WeekCase NullCase(nullptr);
  TArray<FVector> P,L;TArray<FString> Lb;FString Log,Why;
  const bool bBuilt=NullCase.BuildHides(P,L,Lb,&Log);
  const bool bHidesOk=(bBuilt==(P.Num()>0))&&P.Num()==L.Num()&&P.Num()==Lb.Num()&&(bBuilt||!Log.IsEmpty());
  NullCase.StartSearch();
  NullCase.StepSearch(0.1);
  NullCase.StopSearch();
  const bool bNoDev=!NullCase.DevSearchFrom(false,Why)&&!Why.IsEmpty();
  Check(bHidesOk&&bNoDev&&!NullCase.SearchGaveUp()&&!NullCase.HidesText().IsEmpty(),TEXT("search wrappers handle null game state cleanly and keep BuildHides consistent"));
 }
 return bAll;
}
