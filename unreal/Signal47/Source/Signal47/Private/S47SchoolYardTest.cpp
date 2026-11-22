#include "S47SchoolYardTest.h"
#include "S47SchoolYard.h"
#include "S47FarmSite.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47RoswellGroup.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "UnrealClient.h"

// SCEN-SCHOOLYARD-20261121 (S47SchoolYardTest.h).
FS47SchoolYardTest::FS47SchoolYardTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47SchoolYardTest"));
 FParse::Value(FCommandLine::Get(),TEXT("S47SchoolYardPlace="),Place);
 int32 N=9;if(FParse::Value(FCommandLine::Get(),TEXT("S47SchoolYardNight="),N))Night=FMath::Clamp(N,FS47SchoolYard::FirstNight,FS47SchoolYard::LastNight);
}
bool FS47SchoolYardTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: school yard test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: school yard test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47SchoolYardTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: school yard test picture %s"),Name);
}
void FS47SchoolYardTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 UE_LOG(LogTemp,Display,TEXT("S47: school yard test %s: %s (stage %d)"),Good?TEXT("PASS"):TEXT("FAIL"),*Why,Stage);
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("place"),M&&M->Freeform&&M->Freeform->Happenings?M->Freeform->Happenings->SchoolYardPlace():Place);
 S47J::Set(O,TEXT("nearest_m"),NearestM);S47J::Set(O,TEXT("far_shot_m"),FarShotM);S47J::Set(O,TEXT("near_shot_m"),NearShotM);
 if(M&&M->Player){M->Player->TestMove.Reset();M->Player->bTestRun=false;}
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings){S47J::Set(O,TEXT("state"),M->Freeform->Happenings->SchoolYard().Save());S47J::Set(O,TEXT("group"),M->Freeform->Happenings->SchoolYardGroup());}
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the day and the evening of the night, its scenario forced by DevSchoolYard (night open, visit past the near-contact refusals only); the player placed on foot by the test, the lamp turned on and off by it; every picture taken with the ordinary screenshot request."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: placing and turning are scripted; the field recorder and the 1420 caller are left to the self-test; the pictures are not judged by the test, and wind is held still."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47SchoolYardTest::StandAt(double X,double Z,double LX,double LZ,double LY)
{
 if(!M||!M->Player||!M->Web||!M->World)return false;
 US47World& W=*M->World;
 // On foot in the town: the area of the leg that has this ground (the road's land is walked as "diner").
 const FString Leg=S47OpenLand::LegFor(TEXT("road"),X,Z);
 const FString Want=Leg==TEXT("road")?FString(TEXT("diner")):Leg;
 if(W.bDriving)W.StopDriving();
 if(W.Area!=Want){if(Want==TEXT("diner"))W.PlaceTruck(Want);W.Enter(Want);return false;}
 if(!M->Web->IsLoaded())return false;
 const FVector Spot=S47OpenLand::FromRoad(Leg,X,Z),Target=S47OpenLand::FromRoad(Leg,LX,LZ);
 AS47Walker& P=*M->Player;
 P.bHeadMotion=false;P.Place(Spot.X,Spot.Z,0);P.SettleOnFloor();
 double TY=P.FloorY;if(P.Floor){const double Fl=P.Floor(Target.X,Target.Z);if(FMath::IsFinite(Fl))TY=Fl;}
 const double DX=LX-X,DZ=LZ-Z,DY=TY+LY-(P.FloorY+P.Eye);
 P.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,FMath::Atan2(-DX,-DZ));P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);
 return true;
}
void FS47SchoolYardTest::LookAt(const FVector& T)
{
 if(!M||!M->Player)return;
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 const FVector D=T-Eye;
 M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Clamp(FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size()),-1.2,1.2);
}
void FS47SchoolYardTest::Lamp(bool bOn)
{
 if(M&&M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=bOn;}
}
void FS47SchoolYardTest::Step(double Dt)
{
 (void)Dt;
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("SchoolYardTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>540){Finish(false,TEXT("bounded school yard test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;
 {
  const FString P=FS47SchoolYard::PhaseName(H.SchoolYard().Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: school yard test phase %s at %.1f s, night %d %02d:%02d"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.));
  }
 }
 FS47FarmSite* Site=F.FarmSite.Get();
 const double DayStart=(Night-1)*86400.;
 double Sx=0,Sz=0,Cx=0,Cz=0,Bx=0,Bz=0,Rx=0,Rz=0,Lx=0,Lz=0;
 const bool bSwing=H.SchoolYardPoint(0,Sx,Sz),bChalk=H.SchoolYardPoint(1,Cx,Cz),bLamp=H.SchoolYardPoint(2,Lx,Lz),bBell=H.SchoolYardPoint(3,Bx,Bz),bPrints=H.SchoolYardPoint(4,Rx,Rz);
 const FString D=FString::Printf(TEXT("_d%d"),Night);
 const bool bYard=FS47SchoolYard::HasYard(H.SchoolYardPlace());
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  if(!Check(FS47SchoolYard::Enabled(),TEXT("s47.scen.SchoolYard is on")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->TestHush(true); // the authored sequence alone
  H.DevSchoolYard(Place.IsEmpty()?FString(TEXT("school")):Place,true);
  const double Target=DayStart+10*3600.; // ten in the morning of the night's day
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to the day of night %d at 10:00"),Night)))return;
  if(!Check(H.SchoolYardPoint(1,Cx,Cz)&&H.SchoolYardPoint(4,Rx,Rz),TEXT("the scenario's place has its ground: ")+H.SchoolYardPlace()))return;
  UE_LOG(LogTemp,Display,TEXT("S47: school yard test: night %d, place %s, chalk at %.0f %.0f, prints at %.0f %.0f, swing %s"),Night,*H.SchoolYardPlace(),Cx,Cz,Rx,Rz,bSwing?TEXT("there"):TEXT("none here"));
  Stage=1;At=Now;return;
 }
 if(Stage==1)
 {
  // By day: the prints in the sand, close, looking down at them.
  if(!bPrints){Finish(false,TEXT("no place for the prints"));return;}
  // (the sight to the sand can be shut by the fence or the wall on one side: it tries another side every four seconds)
  static const double Side[6][2]={{2.2,1.6},{-2.2,-1.6},{2.2,-1.6},{-2.2,1.6},{0.,3.},{0.,-3.}};
  const int32 Try=FMath::Min(5,int32((Now-At)/4.));
  if(!StandAt(Rx+Side[Try][0],Rz+Side[Try][1],Rx,Rz,0.)){if(Now-At>30)Finish(false,TEXT("could not stand in the yard"));return;}
  Lamp(false);
  if(!F.HasFinding(FString::Printf(TEXT("school_yard_prints%s"),*D))){if(Now-At>26)Finish(false,TEXT("the prints in the sand were not found by day within 25 s (six sides tried)"));return;}
  if(Now-At<1.5)return;
  Shot(TEXT("01-prints-by-day"));
  Check(H.SchoolYard().Phase()==FS47SchoolYard::EPhase::Signs,TEXT("by day the prints stand and are found (phase signs)"));
  const double Target=DayStart+21*3600.+40*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock()),TEXT("the clock moved to 21:40")))return;
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  // The dusk: the drawings on the asphalt, in the lamp's light, seen from a few steps. Stands on the far side of the chalk from the swing
  // (about 14 m from it, 7.5 m from the chalk): inside the swing's stop radius it would be cut as it began, and the night's one cut spent.
  if(!bChalk){Finish(false,TEXT("no place for the drawings"));return;}
  static const double CSide[6][2]={{5.,-5.6},{-5.,5.6},{5.,5.6},{-5.,-5.6},{0.,7.},{7.,0.}};
  const int32 CTry=FMath::Min(5,int32((Now-At)/4.));
  if(!StandAt(Cx+CSide[CTry][0],Cz+CSide[CTry][1],Cx,Cz,0.)){if(Now-At>30)Finish(false,TEXT("could not stand by the drawings"));return;}
  // SCHOOLYARD-APRON-20261122: StandAt aims at the land (Player.floor), and under the drawings the land is the school's ground cut, 2.8 m
  // under the apron they lie on: look at them where the game draws them (as a player does), not 23 degrees under them.
  {FVector ChalkW;if(H.SchoolYardWorldAt(1,ChalkW))LookAt(ChalkW);}
  Lamp(false);
  if(!F.HasFinding(FString::Printf(TEXT("school_yard_chalk%s"),*D))){if(Now-At>26)Finish(false,TEXT("the chalk drawings were not found by 21:40 (six sides tried)"));return;}
  if(Now-At<2.5)return;
  Shot(TEXT("02-chalk-drawings"));
  Check(F.HasFinding(FString::Printf(TEXT("school_yard_chalk%s"),*D))&&H.SchoolYard().Runs()<=1,TEXT("the chalk drawings stand on the asphalt, found close (record kept), and the swing has not been cut"));
  Stage=bYard&&bSwing?3:5;At=Now;return;
 }
 if(Stage==3)
 {
  // The swing in the middle of the three, moving in no wind: from the side, 12 m off, the lamp off, the seat in the middle of the picture.
  if(!StandAt(Sx+.5,Sz+12.,Sx,Sz,1.0)){if(Now-At>30)Finish(false,TEXT("could not stand off the swing"));return;}
  Lamp(false);
  const double Late=DayStart+21*3600.+50*60.;
  if(F.Clock()<Late)F.TestAdvance(Late-F.Clock());
  if(H.SchoolYard().Runs()<1){if(Now-At>40)Finish(false,TEXT("the swing did not begin to move"));return;}
  if(!bShotSwing&&Now-At>9){Shot(TEXT("03-swing-by-itself"));bShotSwing=true;}
  if(!bShotSwing)return;
  if(!Check(F.HasFinding(FString::Printf(TEXT("school_yard_swing%s"),*D)),TEXT("the swing seen going with nobody on it is in the notebook")))return;
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  // The bell: close to the post, the clapper struck, three at a time.
  const double Late=DayStart+22*3600.+10*60.;
  if(F.Clock()<Late)F.TestAdvance(Late-F.Clock());
  if(!bBell){Finish(false,TEXT("no place for the bell"));return;}
  if(!StandAt(Bx-4.,Bz+3.,Bx,Bz,2.1)){if(Now-At>30)Finish(false,TEXT("could not stand by the bell"));return;}
  if(H.SchoolYard().Bells()<1){if(Now-At>60)Finish(false,TEXT("the bell's clapper did not strike"));return;}
  if(!bShotBell){Shot(TEXT("04-bell-clapper"));bShotBell=true;return;}
  if(H.SchoolYard().Bells()<2&&Now-At<40)return;
  if(!Check(F.HasFinding(FString::Printf(TEXT("school_yard_bell%s"),*D)),TEXT("the bell's taps heard near are in the notebook")))return;
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  // The visit: after 22:30, on foot in the yard, the lamp on, until the small ones come out of cover.
  const double Target=DayStart+22*3600.+40*60.;
  if(F.Clock()<Target&&!F.TestAdvance(Target-F.Clock())){Finish(false,TEXT("the clock would not move to 22:40"));return;}
  if(!bChalk){Finish(false,TEXT("no place to stand for the visit"));return;}
  // Twelve steps off the drawings, toward the playground, looking at the yard's middle.
  if(!StandAt(Cx-9.,Cz+5.,Cx-1.,Cz-2.,1.0)){if(Now-At>30)Finish(false,TEXT("could not stand in the yard for the visit"));return;}
  Lamp(true);
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Refill();
  Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  // The marks and the planned visit, then the small ones (two to four) out of cover.
  Lamp(true);
  if(H.SchoolYard().ArmedOn()!=Night){if(Now-At>40)Finish(false,TEXT("the marks were not laid for the visit within 40 s (not out of doors, on foot, near, the ground free?)"));return;}
  if(!Site||!Site->PlanBegun()){if(Now-At>200)Finish(false,TEXT("the planned visit did not begin within 200 s"));return;}
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  auto G=M->Night?M->Night->Glimpses:TSharedPtr<FS47Glimpses>();
  if(!G){Finish(false,TEXT("no glimpses"));return;}
  const TArray<FS47RoswellGroup::FView> Views=G->Individuals();
  const FS47RoswellGroup::FView* Nearest=nullptr;
  for(const FS47RoswellGroup::FView& V:Views)if(V.bRendered&&(!Nearest||V.Distance<Nearest->Distance))Nearest=&V;
  if(Nearest){NearestM=FMath::Min(NearestM,Nearest->Distance);LookAt(Nearest->Pos+FVector(0,.6,0));Lamp(true);}
  if(Site&&Site->PlanEnded()>0&&!Nearest){Finish(false,FString::Printf(TEXT("the visit ended (%d) and the small ones were never in view"),Site->PlanEnded()));return;}
  if(!Nearest){if(Now-At>150)Finish(false,TEXT("no small one came into view within 150 s of the visit's beginning"));return;}
  if(!bShotFar&&Nearest->Distance<=FS47SchoolYard::SmallMaxM&&Nearest->Distance>=FS47SchoolYard::SmallMinM-1.)
  {
   Shot(TEXT("05-small-ones-in-the-yard"));bShotFar=true;FarShotM=Nearest->Distance;
   Check(Nearest->bRendered&&Nearest->Distance>=FS47SchoolYard::SmallMinM-1.&&Nearest->Distance<=FS47SchoolYard::SmallMaxM&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn,FString::Printf(TEXT("the small ones are plain in the yard: %d out, nearest %.1f m rendered and under the lit lamp (%.0f to %.0f m wanted)"),Views.Num(),Nearest->Distance,FS47SchoolYard::SmallMinM,FS47SchoolYard::SmallMaxM));
  }
  if(bShotFar&&!bShotNear&&Nearest->Distance<=14.)
  {
   Shot(TEXT("06-small-one-close-lit"));bShotNear=true;NearShotM=Nearest->Distance;
  }
  if(bShotNear||(bShotFar&&Now-At>60))
  {
   Lamp(false);At=Now;Stage=8;return;
  }
  if(Now-At>150)Finish(false,TEXT("the small ones did not come within 25 m while the lamp was on them"));
  return;
 }
 if(Stage==8)
 {
  // Lamp off, standing still: they go by, or search; wait for the visit's end.
  if(!Site||Site->PlanEnded()==0){if(Now-At>120&&!(F.Taken&&F.Taken->Busy()))Finish(false,TEXT("the visit did not end within 120 s of standing still in the dark"));if(!(F.Taken&&F.Taken->Busy()))return;}
  Stage=9;At=Now;return;
 }
 if(Stage==9)
 {
  if(Now-At<1.2)return;
  if(!Check(bShotFar,TEXT("a picture with the small ones plain within 25 m was taken")))return;
  if(!Check(H.SchoolYardGroup()>=1&&H.SchoolYardGroup()<=4,FString::Printf(TEXT("a group came: %d (wanted %d)"),H.SchoolYardGroup(),FS47SchoolYard::GroupFor(F.Seed(),Night))))return;
  if(!Check(H.DangersMet()<=1,FString::Printf(TEXT("no more than the night's one danger came of it (%d met)"),H.DangersMet())))return;
  if(!Check(Phases.Contains(TEXT("signs"))&&Phases.Contains(TEXT("marks")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  Finish(true,TEXT("the schoolyard's phases, its pictures and its visit checked"));
 }
}
