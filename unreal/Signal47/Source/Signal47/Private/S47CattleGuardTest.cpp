#include "S47CattleGuardTest.h"
#include "S47CattleGuard.h"
#include "S47Attention.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47RoadGlimpse.h"
#include "S47RoadAnchors.h"
#include "S47OpenLand.h"
#include "S47RoadTerrain.h"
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

// SCEN-CATTLEGUARD-20261121 (S47CattleGuardTest.h).
FS47CattleGuardTest::FS47CattleGuardTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47CattleGuardTest"));
 FParse::Value(FCommandLine::Get(),TEXT("S47CattleGuardPlace="),Place);
 int32 N=3;if(FParse::Value(FCommandLine::Get(),TEXT("S47CattleGuardNight="),N))Night=FMath::Clamp(N,1,30);
}
bool FS47CattleGuardTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: cattle guard test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: cattle guard test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47CattleGuardTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: cattle guard test picture %s"),Name);
}
void FS47CattleGuardTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("place"),M&&M->Freeform&&M->Freeform->Happenings?M->Freeform->Happenings->CattleGuardPlace():Place);
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings)S47J::Set(O,TEXT("state"),M->Freeform->Happenings->CattleGuard().Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night, the scenario's rules live by DevCattleGuard; the truck put on the highway 900 m short of the place and driven by the ordinary drive input; the player placed on foot by the prints and the fence with the lamp."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: the drive, the stop and the walk are scripted; the pictures are not judged by the test."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 if(M&&M->World){M->World->TestInput=nullptr;}
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47CattleGuardTest::StandAt(double RoadX,double RoadZ,double Off)
{
 if(!M||!M->Player||!M->Web)return false;
 const FString Leg=M->Web->Area();
 const FVector T=S47OpenLand::FromRoad(Leg,RoadX,RoadZ);
 // From the road's side of it (toward the centre line), Off metres.
 const FVector From=S47OpenLand::FromRoad(Leg,RoadX-(RoadX<0?-1.:1.)*Off,RoadZ);
 M->Player->Place(From.X,From.Z,0);M->Player->SettleOnFloor();
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 const FVector D=FVector(T.X,M->Player->FloorY+.2,T.Z)-Eye;
 M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=true;}
 return true;
}
void FS47CattleGuardTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  S47RoadAnchors::TestOff(true); // ANCHOR-ROAD-20261203: the road's crossings as this test was written for (s47.anchor.Road held at 0; the run exits at Finish)
  Root=FPaths::ProjectSavedDir()/TEXT("CattleGuardTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>300){Finish(false,TEXT("bounded cattle guard test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;
 // Each phase as it comes.
 {
  const FString P=FS47CattleGuard::PhaseName(H.CattleGuard().Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: cattle guard test phase %s at %.1f s, night %d %02d:%02d"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.));
  }
 }
 const FS47EventPlace* Pl=F.EventPlaces?F.EventPlaces->Find(H.CattleGuardPlace()):nullptr;
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->Stop();
  // The night, a quarter past midnight (night N runs from 08:00 of day N; its midnight is N*86400).
  const double Target=Night*86400.+15*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 00:15"),Night)))return;
  H.DevCattleGuard(Place);
  Pl=F.EventPlaces?F.EventPlaces->Find(H.CattleGuardPlace()):nullptr;
  if(!Check(Pl!=nullptr,TEXT("the scenario's place is in the catalogue: ")+H.CattleGuardPlace()))return;
  if(F.Attention)AttentionBefore=F.Attention->Score();
  // Southbound (+z) in its own lane, 900 m short of the place, as the highway test starts its truck.
  const double X=-1.8,Z=Pl->Z-900.;
  FS47TripOpts O;O.AtPos=FVector(8000+X,S47RoadTerrain::SurfaceY(X,Z),Z);O.AtHeading=UE_DOUBLE_PI;O.Leg=TEXT("road");
  M->World->StartTrip(TEXT("road"),TEXT("diner"),O);
  M->World->TestInput=[this]{FS47DriveIn I;const FS47DriveController* D=M&&M->World?M->World->CabDrive():nullptr;if(D)I.Throttle=D->Speed<22?1:0;return I;};
  UE_LOG(LogTemp,Display,TEXT("S47: cattle guard test: night %d, place %s (z %.0f), from the %s, the truck at z %.0f"),Night,*Pl->Id,Pl->Z,FS47CattleGuard::SideFor(F.Seed())>0?TEXT("east"):TEXT("west"),Z);
  Stage=1;At=Now;return;
 }
 if(!Pl){Finish(false,TEXT("the place went missing"));return;}
 const FS47DriveController* D=M->World->CabDrive();
 if(Stage==1)
 {
  // Driving at it: the crossing comes, is pictured in the lights, and ends.
  if(!D){if(Now-At>15)Finish(false,TEXT("the road trip did not start"));return;}
  if(H.Live(TEXT("road_glimpse"))&&!bSawLive){bSawLive=true;LiveAt=Now;}
  // SCEN-READABLE-20261121: a picture on its run out at the truck's pace, and one in its stop on the crown, turned to the lights.
  {
   S47RoadGlimpse::FPlan P;P.Body=S47RoadGlimpse::EBody::Low;P.Slow=FS47CattleGuard::Slow;P.bLooks=true;
   const double Stop=S47RoadGlimpse::RunOutSeconds(P);
   if(bSawLive&&!bShotRun&&Now-LiveAt>=Stop*.6){Shot(TEXT("01a-running"));bShotRun=true;}
   if(bSawLive&&H.RoadGlimpseStanding()&&StandAt0<0)StandAt0=Now;
   if(bSawLive&&!bShotCross&&StandAt0>0&&Now-StandAt0>=.12){Shot(TEXT("01-crossing"));bShotCross=true;UE_LOG(LogTemp,Display,TEXT("S47: cattle guard test: %s"),*H.PropWhere(TEXT("glimpse_crawler")));}
  }
  if(bSawLive&&!H.Live(TEXT("road_glimpse"))&&H.CattleGuard().CrossNight()==Night)
  {
   if(!bShotCross){Shot(TEXT("01-crossing"));bShotCross=true;Check(false,TEXT("the crossing stopped on the crown, turned to the lights"));return;}
   if(!Check(Phases.Contains(TEXT("signs"))&&Phases.Contains(TEXT("omen"))&&Phases.Contains(TEXT("crossing")),TEXT("signs, the forewarning and the crossing came in order: ")+FString::Join(Phases,TEXT(" > "))))return;
   Check(true,FString::Printf(TEXT("the crossing ended %s"),H.CattleGuard().Done()==Night?TEXT("seen (road_glimpse record kept)"):TEXT("not seen from the cab (its prints are left all the same)")));
   M->World->TestInput=[this]{FS47DriveIn I;const FS47DriveController* Dc=M&&M->World?M->World->CabDrive():nullptr;I.Throttle=Dc&&Dc->Speed>.05?-1:0;return I;};
   Stage=2;At=Now;return;
  }
  if(Now-At>90)Finish(false,TEXT("no crossing within 90 s of driving at the place"));
  return;
 }
 if(Stage==2)
 {
  // Stopped with the engine running near the place: the beat swells (no attention on nights 1 to 4).
  if(!D||FMath::Abs(D->Speed)>.1){if(Now-At>20)Finish(false,TEXT("the truck did not stop"));return;}
  if(!H.CattleGuard().Idled()){if(Now-At>45)Finish(false,TEXT("the idle near the place did not swell the beat (is the truck within 110 m?)"));return;}
  Shot(TEXT("02-idle"));
  const double After=F.Attention?F.Attention->Score():0.;
  if(!Check(Night>=FS47CattleGuard::AttentionFrom||After<=AttentionBefore+.01,FString::Printf(TEXT("attention %.1f -> %.1f for the idling truck (none before night %d)"),AttentionBefore,After,FS47CattleGuard::AttentionFrom)))return;
  M->World->TestInput=nullptr;M->World->CabGetOut();
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  if(M->World->bDriving){if(Now-At>5)Finish(false,TEXT("could not get out of the truck"));return;}
  double Px=0,Pz=0;
  if(!Check(H.CattleGuardPrints(Px,Pz),TEXT("its prints are on the far shoulder (roadtracks low)")))return;
  StandAt(Px,Pz,2.);
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  const FString K=FString::Printf(TEXT("road_tracks_d%d"),Night);
  if(!F.HasFinding(K)){if(Now-At>10)Finish(false,TEXT("the prints in fours were not found by the lamp"));return;}
  Shot(TEXT("03-prints"));
  double Sx=0,Sz=0;
  if(!Check(H.CattleGuardStrand(Sx,Sz),TEXT("the strand hangs on the fence past the prints")))return;
  StandAt(Sx,Sz,2.);
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  const FString K=FString::Printf(TEXT("cattle_guard_fence_d%d"),Night);
  if(!F.HasFinding(K)){if(Now-At>10)Finish(false,TEXT("the strand on the fence was not found by the lamp: ")+H.CattleGuardStrandWhy());return;}
  Shot(TEXT("04-fence"));Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  if(Now-At<.8)return;
  const bool bSigns=F.HasFinding(FString::Printf(TEXT("cattle_guard_signs_d%d"),Night));
  const bool bCoyotes=F.HasFinding(FString::Printf(TEXT("cattle_guard_coyotes_d%d"),Night));
  const bool bBeat=F.HasFinding(FString::Printf(TEXT("cattle_guard_beat_d%d"),Night));
  Check(true,FString::Printf(TEXT("records: signs %s, coyotes %s, beat %s, idle %s, glimpse %s"),bSigns?TEXT("yes"):TEXT("no"),bCoyotes?TEXT("yes"):TEXT("no"),bBeat?TEXT("yes"):TEXT("no"),
   F.HasFinding(FString::Printf(TEXT("cattle_guard_idle_d%d"),Night))?TEXT("yes"):TEXT("no"),F.HasFinding(FString::Printf(TEXT("road_glimpse_d%d"),Night))?TEXT("yes"):TEXT("no")));
  if(!Check(bBeat,TEXT("the radio's beat was kept as a record")))return;
  if(!Check(H.DangersMet()==0&&!(F.Director&&F.Director->DangerTonight()>0)&&!(F.Taken&&F.Taken->Busy()),TEXT("nothing dangerous came of it: no danger met, none counted tonight, nobody being taken")))return;
  Finish(true,TEXT("the cattle guard's phases, its picture, its prints and the fence checked"));
 }
}
