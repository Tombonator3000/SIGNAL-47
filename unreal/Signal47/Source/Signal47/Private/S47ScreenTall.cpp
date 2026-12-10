// SCREEN-TALL-20261117: the tall one at the edge of a SARO screen's view (S47IndoorDread.h, FScreenTallIn).
#include "S47IndoorDread.h"
#include "S47CreatureClips.h"
#include "S47Freeform.h"
#include "S47HiveAuthor.h"
#include "S47LoudSlots.h"
#include "S47NightTally.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47ScriptPlayer.h"
#include "S47Seen.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47WeekCase.h"
#include "S47WeekCurve.h"
#include "S47Web.h"
#include "SS47ScreenView.h"

#include "HAL/IConsoleManager.h"

namespace S47ScreenTallLocal
{
 TAutoConsoleVariable<int32> CvRoleArc(TEXT("s47.alien.RoleArc"),1,TEXT("UFO-CLOSE-20261203 (the audit's role arc, the screen part only): the Tall One at a SARO screen from night 5 (Tom's near-contact gate), not night 2. 0: from night 2 as before."));
}

namespace
{
 // The tall one's height to its face and to its chest (FS47FarmScares looks at 2.2 m for its head).
 constexpr double TallFaceM=2.15,TallChestM=1.45,TallTopM=2.4;
 // Where in the view it stands: its chest this far across the left half (normalised device x), so it is at the edge, not in the middle.
 constexpr double EdgeFrom=-.97,EdgeTo=-.70,EdgeBest=-.86;
}

bool FS47IndoorDread::ScreenTallTonight(int32 Seed,int32 Night)
{
 // WEEK-CURVE-20261122 (s47.loop.WeekCurveScreen, 0 by default: Tom's question 3): more often each week, one in eight to 0.3
 // UFO-CLOSE-20261203 (s47.alien.RoleArc, the audit's rule break): the Tall One standing in the room is near contact in all but name: Tom's
 // gate (near contact rare before 22:00 and before night 5) holds it to night 5 on. 0: from night 2 as before.
 return Night>=(S47ScreenTallLocal::CvRoleArc.GetValueOnGameThread()>0?5:2)&&FS47NightRhythm::Roll(Seed,Night,0x5354414cu)<S47WeekCurve::ScreenShare(Night,ScreenTallShare);
}

bool FS47IndoorDread::ScreenTallMay(const FScreenTallIn& In)
{
 if(In.Night<2||In.ShownNight==In.Night)return false;
 if(!In.bAtScreen||In.AtScreenFor<ScreenTallAfter||!In.bQuiet||In.bDanger||In.bBig)return false;
 // Tom, 17 November (only after 00/02 is too limiting): from 22:00 to six; in the fourth week from dark.
 if(!S47NightTiers::Dark(In.Hour)||S47NightTiers::NightHour(In.Hour)<(S47NightTiers::Late(In.Night)?S47NightTiers::DarkFrom:ScreenTallFrom))return false;
 return ScreenTallTonight(In.Seed,In.Night);
}

bool FS47IndoorDread::AtSaroScreen() const
{
 return M&&M->Freeform&&M->Web&&M->Player&&M->Web->Area()==TEXT("saro")&&InSaroBuilding()&&M->Freeform->TerminalOnGlass()&&SS47ScreenView::AnyWorldScreenSettled();
}

TOptional<FVector> FS47IndoorDread::ScreenTallChest() const{return bScreenTall||ScreenLeadLeft>=0?TOptional<FVector>(ScreenTallFeet+FVector(0,TallChestM,0)):TOptional<FVector>();}

bool FS47IndoorDread::ScreenTallDanger() const
{
 if(!M||!M->Freeform)return true;
 const FS47FreeformSession& F=*M->Freeform;
 if(Stage!=EStage::None||(DoorVisit&&DoorVisit->Active()))return true;
 if(F.Taken&&F.Taken->Busy())return true;
 if(F.Director&&F.Director->Busy())return true;
 if(F.Happenings&&F.Happenings->EventOn())return true;
 if(FS47ScriptPlayer::Busy(M)||FS47WeekCase::Holds(M))return true;
 return M->HighwayUfo&&M->HighwayUfo->Busy();
}

bool FS47IndoorDread::PlaceScreenTall(const FS47Cam& Cam,FVector& OutFeet) const
{
 if(!M||!M->Player)return false;
 FVector Ahead(Cam.Forward.X,0,Cam.Forward.Z);
 if(!Ahead.Normalize())return false;
 const FVector Left=FVector::CrossProduct(FVector(0,1,0),Ahead).GetSafeNormal(); // three-space: y up; (0,1,0) x forward is to the left
 const double Floor=M->Player->FloorY;
 double BestScore=1e9;bool bFound=false;
 for(double Deg=24;Deg<=50;Deg+=4)
 {
  const double A=FMath::DegreesToRadians(Deg);
  const FVector Dir=Ahead*FMath::Cos(A)+Left*FMath::Sin(A);
  for(double D:{1.8,2.4,3.0,3.8,4.8,6.0,7.5,9.5})
  {
   const FVector P=Cam.Pos+Dir*D;
   const TOptional<double> Ground=GroundUnder(P.X,P.Z,Floor+2.2,Floor-2.);
   if(!Ground||*Ground<Floor-1.6||*Ground>Floor+.35)continue;
   const FVector Feet(P.X,*Ground,P.Z);
   const FVector Face=Feet+FVector(0,TallFaceM,0),Chest=Feet+FVector(0,TallChestM,0);
   const FVector NF=Cam.Project(Face),NC=Cam.Project(Chest);
   if(NC.Z>=1||NF.Z>=1||NC.X<EdgeFrom||NC.X>EdgeTo||FMath::Abs(NF.X)>.98||FMath::Abs(NF.Y)>.9||FMath::Abs(NC.Y)>.95)continue;
   // In sight from the glass, face and chest; room for its body where it stands (nothing in its column, nothing at its sides).
   if(!Sight.ClearSight(Cam.Pos,Face)||!Sight.ClearSight(Cam.Pos,Chest))continue;
   if(!Sight.ClearSight(Feet+FVector(0,.25,0),Feet+FVector(0,TallTopM,0)))continue;
   const FVector Side=FVector::CrossProduct(FVector(0,1,0),Dir).GetSafeNormal()*.32,Back=Dir*.32,Mid=Feet+FVector(0,1.2,0);
   if(!Sight.ClearSight(Mid,Mid+Side)||!Sight.ClearSight(Mid,Mid-Side)||!Sight.ClearSight(Mid,Mid+Back))continue;
   const double Score=FMath::Abs(NC.X-EdgeBest)+.02*D;
   if(Score<BestScore){BestScore=Score;OutFeet=Feet;bFound=true;}
  }
 }
 return bFound;
}

bool FS47IndoorDread::ScreenTallMustGo() const
{
 return !M||!M->Web||!AtSaroScreen()||ScreenTallScene.Get()!=M->Web.Get()||ScreenTallDanger()||!Quiet();
}

void FS47IndoorDread::HideScreenTall(const TCHAR* Why)
{
 if(!bScreenTall)return;
 bScreenTall=false;
 S47NightTally::End(S47LoudSlots::ESys::Glimpse,TEXT("screen_tall"),Why);
 if(ScreenTallBody&&ScreenTallBody->bBuilt&&ScreenTallScene.IsValid())ScreenTallBody->Apply(false,FVector::ZeroVector,0,0,0,0,0,FS47PaleBody::EPose::Walk);
 UE_LOG(LogTemp,Display,TEXT("S47: screen tall: gone (%s)"),Why);
}

void FS47IndoorDread::StepScreenTall(double Dt)
{
 if(!M||!M->Freeform||!M->Web||!M->Player)return;
 const bool bAtScreen=AtSaroScreen();
 if(bScreenTall)
 {
  // Gone the moment the player steps back from the glass (or the place changes under it): that is the whole of it.
  if(ScreenTallMustGo()){HideScreenTall(!bAtScreen?TEXT("the player stepped back from the screen"):TEXT("the night is taken"));return;}
  const double Clock=M->Freeform->Clock();
  ScreenTallBody->Act=ES47Clip::Num;ScreenTallBody->Stand=ES47Clip::Idle;
  ScreenTallBody->Apply(true,ScreenTallFeet,ScreenTallYaw,ScreenTallYaw,0,0,Clock-ScreenTallClock,FS47PaleBody::EPose::Walk);
  return;
 }
 // ALIEN-VOICES-20261118: the hum's lead. Its place is chosen; the hum comes from there first, and the body follows unless the
 // player has stepped back from the glass or the night has turned (then nothing stands there, and the hum goes with it).
 if(ScreenLeadLeft>=0)
 {
  if(!bAtScreen||ScreenTallMustGo()||!ScreenTallBody||!ScreenTallBody->bBuilt||ScreenTallScene.Get()!=M->Web.Get()){ScreenLeadLeft=-1;ScreenTallTries=6;UE_LOG(LogTemp,Display,TEXT("S47: screen tall: the hum came, nothing followed"));} // (not again this sitting)
  else if((ScreenLeadLeft-=Dt)<=0)
  {
   ScreenLeadLeft=-1;
   if(!bScreenTallDev&&S47NightTally::Busy()){UE_LOG(LogTemp,Display,TEXT("S47: screen tall: held by another loud act"));}
   else ShowScreenTall();
  }
  return;
 }
 if(bAtScreen!=bWasAtScreen)
 {
  bWasAtScreen=bAtScreen;ScreenSitFor=0;ScreenTallTries=0;ScreenTallRetry=0;
  // A sitting's own wait past the first 20 s, so that it is not the same moment every time.
  if(bAtScreen&&!bScreenTallDev)ScreenSitWait=ScreenTallAfter+FMath::FRandRange(0.f,40.f);
 }
 if(!bAtScreen)return;
 ScreenSitFor+=Dt;
 if(ScreenSitFor<ScreenSitWait)return;
 const double Clock=M->Freeform->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(!bScreenTallDev)
 {
  FScreenTallIn In;
  In.Seed=M->Freeform->Seed();In.Night=Night;In.ShownNight=ScreenTallNight;
  In.Hour=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;In.AtScreenFor=ScreenSitFor;In.bAtScreen=true;
  In.bQuiet=Quiet();In.bDanger=ScreenTallDanger();In.bBig=M->Freeform->Happenings&&M->Freeform->Happenings->BigOwns(Night);
  if(!ScreenTallMay(In)||!S47HiveAuthor::Opens(S47HiveAuthor::DScreenTall,Night))return; // (HIVE-AUTHOR-20261203: the hive's plan opens it)
  if(S47NightTally::Busy())return;
  // LOUD-SLOTS-20261203 (s47.hive.LoudSlots): the big glimpse needs room in the night's loud budget (spent when it stands, ShowScreenTall)
  if(!S47LoudSlots::May(S47LoudSlots::ESys::Glimpse,Night,FS47Happenings::NightHour(Clock),false,TEXT("screen_tall")))return;
 }
 if(ScreenTallTries>=6)return; // (this sitting gave it nowhere to stand)
 if(ScreenTallRetry>0){ScreenTallRetry-=Dt;return;}
 // The body: the game's tall one, its own Tripo mesh, clips and eyes' glint, as the farm's tall one is built.
 AS47Web* W=M->Web.Get();
 if(ScreenTallScene.Get()!=W){ScreenTallScene=W;ScreenTallBody.Reset();bScreenTallFailed=false;}
 if(bScreenTallFailed)return;
 if(!ScreenTallBody){ScreenTallBody=MakeShared<FS47PaleBody>();ScreenTallBody->CreatureAsset=S47KindBody::Tall;ScreenTallBody->Style=ES47PaleStyle::Tall;}
 if(!ScreenTallBody->bBuilt&&!ScreenTallBody->Build(W,TEXT("#root"),TEXT("S47ScreenTall")))
 {bScreenTallFailed=true;UE_LOG(LogTemp,Display,TEXT("S47: screen tall: no tall body in this build"));return;}
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 FVector Feet;
 if(!PlaceScreenTall(Cam,Feet))
 {
  ++ScreenTallTries;ScreenTallRetry=2;
  if(ScreenTallTries==1)UE_LOG(LogTemp,Display,TEXT("S47: screen tall: nowhere at the left of the view from %s"),*Cam.Pos.ToCompactString());
  return;
 }
 // Facing the glass, as FS47FarmScares turns its tall one to the player (three-space atan2 of z over x).
 ScreenTallFeet=Feet;ScreenTallYaw=FMath::Atan2(Cam.Pos.Z-Feet.Z,Cam.Pos.X-Feet.X);
 // ALIEN-VOICES-20261118: heard first (ScreenTallChest is the hum's place through the lead), then it stands there
 ScreenLeadLeft=ScreenTallLead;
 UE_LOG(LogTemp,Display,TEXT("S47: screen tall: its hum first, %.1f s before it stands"),ScreenTallLead);
}

void FS47IndoorDread::ShowScreenTall()
{
 const double Clock=M->Freeform->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet=ScreenTallFeet;
 ScreenTallYaw=FMath::Atan2(Cam.Pos.Z-Feet.Z,Cam.Pos.X-Feet.X);ScreenTallClock=Clock;
 bScreenTall=true;
 const bool bDev=bScreenTallDev;bScreenTallDev=false;
 if(!bDev)ScreenTallNight=Night; // (the developer's does not spend the night's own)
 if(!bDev)S47LoudSlots::Took(S47LoudSlots::ESys::Glimpse,Night,false,TEXT("screen_tall")); // LOUD-SLOTS-20261203: it stands, it counts
 ScreenTallBody->Act=ES47Clip::Num;ScreenTallBody->Stand=ES47Clip::Idle;
 ScreenTallBody->Apply(true,ScreenTallFeet,ScreenTallYaw,ScreenTallYaw,0,0,0,FS47PaleBody::EPose::Walk);
 UE_LOG(LogTemp,Display,TEXT("S47: screen tall: stands at the left of screen %d, %.1f m from the glass, night %d%s"),M->Freeform->ActiveTerminalScreen(),
  FVector::Dist(Cam.Pos,Feet+FVector(0,TallChestM,0)),Night,bDev?TEXT(" (developer)"):TEXT(""));
 if(!bDev)M->RequestAutosave();
}
