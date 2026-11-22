#include "S47FeedStoreTest.h"
#include "S47MissionFeed.h"
#include "S47MissionAlderete.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Rhythm.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47TownRemodel.h"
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

// SCEN-FEEDSTORE-20261121 (S47FeedStoreTest.h).
FS47FeedStoreTest::FS47FeedStoreTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47FeedStoreTest"));
 FParse::Value(FCommandLine::Get(),TEXT("S47FeedStorePlace="),Place);
 int32 N=19;if(FParse::Value(FCommandLine::Get(),TEXT("S47FeedStoreNight="),N))Night=FMath::Clamp(N,FS47MissionFeed::FirstNight,FS47MissionFeed::LastNight);
}
FS47FeedStoreTest::~FS47FeedStoreTest()=default;
bool FS47FeedStoreTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: feed store test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: feed store test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47FeedStoreTest::Shot(const FString& Name,double BodyM)
{
 FScreenshotRequest::RequestScreenshot(Root/(Name+TEXT(".png")),true,false);
 const bool bLamp=M&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
 auto O=S47J::New();S47J::Set(O,TEXT("name"),Name);S47J::Set(O,TEXT("body_m"),BodyM);S47J::Set(O,TEXT("lamp"),bLamp);Pictures.Add(MakeShared<FJsonValueObject>(O));
 LastShot=FPlatformTime::Seconds();
 UE_LOG(LogTemp,Display,TEXT("S47: feed store test picture %s (the body %.1f m off, lamp %s)"),*Name,BodyM,bLamp?TEXT("on"):TEXT("off"));
}
void FS47FeedStoreTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 UE_LOG(LogTemp,Display,TEXT("S47: feed store test %s: %s (stage %d)"),Good?TEXT("PASS"):TEXT("FAIL"),*Why,Stage); // every exit says why (d166: the installed d165 exited rc 1 without a line)
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("stage"),Stage);S47J::Set(O,TEXT("close_pictures"),Close);
 const FS47MissionFeed* T=M&&M->Freeform&&M->Freeform->Director&&M->Freeform->Director->Mission()?M->Freeform->Director->Mission()->Feed():nullptr;
 S47J::Set(O,TEXT("place"),T?T->PlaceId():Place);
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);O->SetArrayField(TEXT("pictures"),Pictures);
 if(T)S47J::Set(O,TEXT("state"),T->Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night, the mission opened by DevOpen and its visit forced past the near-contact refusals (the danger limit still asks), a reach ends in a scare (DevNoTake); the player placed on foot and turned by the test, the lamp held on."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: placing, turning and leaving by the other door are scripted teleports; the photograph, the recorder and the taking itself are left to the self-test and FS47Taken; hiding is not played; the pictures are not judged by the test."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47FeedStoreTest::StandAt(double X,double Z,double LX,double LZ,double LY)
{
 // (as FS47WaterTankTest::StandAt: on foot, in the area that has that ground; the town is the "diner" area at 8000 on the road's x)
 if(!M||!M->Player||!M->Web||!M->World)return false;
 US47World& W=*M->World;
 const FString Leg=TEXT("road");
 const FString Want=TEXT("diner");
 if(W.bDriving)W.StopDriving();
 if(W.Area!=Want){W.PlaceTruck(Want);W.Enter(Want);return false;}
 if(!M->Web->IsLoaded())return false;
 AS47Walker& P=*M->Player;
 P.bHeadMotion=false;P.Place(X,Z,0);P.SettleOnFloor();
 double TY=P.FloorY;if(P.Floor){const double Fl=P.Floor(LX,LZ);if(FMath::IsFinite(Fl))TY=Fl;}
 const double DX=LX-X,DZ=LZ-Z,DY=TY+LY-(P.FloorY+P.Eye);
 P.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,FMath::Atan2(-DX,-DZ));P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);
 return true;
}
bool FS47FeedStoreTest::FaceBody(FS47MissionFeed& T,double LowerBy)
{
 FVector Eye;if(!M->Player||!T.BodyEyeNow(Eye))return false;
 AS47Walker& P=*M->Player;
 const double DX=Eye.X-P.Pos.X,DZ=Eye.Z-P.Pos.Z,DY=Eye.Y-LowerBy-(P.FloorY+P.Eye);
 P.Yaw=FMath::Atan2(-DX,-DZ);P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);
 return true;
}
void FS47FeedStoreTest::LogStates(FS47MissionFeed& T)
{
 const FString P=T.State().Phase+(T.State().Active.IsEmpty()?FString():TEXT("/")+T.State().Active);
 const FString V=!T.VisitOn()?FString(TEXT("-")):FString::Printf(TEXT("visit %s"),*T.StageName());
 const double Now=FPlatformTime::Seconds();const double Clock=M->Freeform->Clock();
 if(P!=LastPhase){LastPhase=P;Phases.Add(P);UE_LOG(LogTemp,Display,TEXT("S47: feed store test phase %s at %.1f s, night %d %02d:%02d"),*P,Now-Started,FS47FreeformSession::NightOf(Clock),int32(FMath::Fmod(Clock,86400.)/3600.),int32(FMath::Fmod(Clock,3600.)/60.));}
 if(V!=LastVisit){LastVisit=V;Phases.Add(V);UE_LOG(LogTemp,Display,TEXT("S47: feed store test visit %s at %.1f s (the body %.1f m off)"),*V,Now-Started,T.BodyMetres());}
}
void FS47FeedStoreTest::Step(double Dt)
{
 (void)Dt;
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("FeedStoreTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>720){Finish(false,TEXT("bounded feed store test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;
 FS47MissionFeed* T=F.Director&&F.Director->Mission()?F.Director->Mission()->Feed():nullptr;
 if(!T){if(Now-Started>60)Finish(false,TEXT("no planned missions in this run"));return;}
 LogStates(*T);
 FVector2D Pl;const bool bPlace=T->PlaceAt(Pl); // road-local: the street in front of the place
 auto* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->TestHush(true); // Isolate the authored sequence from unrelated Director draws.
  const double Target=Night*86400.-2.5*3600.; // half past nine the evening of night N
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 21:30"),Night)))return;
  T->DevOpen(Place.IsEmpty()?FString(TEXT("feed")):Place);
  T->DevNoTake(true);
  if(!Check(T->PlaceAt(Pl),TEXT("the scenario's place is on the land: ")+T->PlaceId()))return;
  if(Lamp){Lamp->bHave=true;Lamp->bOn=false;}
  Stage=1;At=Now;return;
 }
 if(!bPlace){Finish(false,TEXT("the place went missing"));return;}
 if(Stage==1)
 {
  if(T->State().Phase!=TEXT("signal")){if(Now-At>10)Finish(false,TEXT("the mission did not open"));return;}
  // On the street 150 m south of the place, on foot: the fix closes on it.
  if(!StandAt(Pl.X+8000,Pl.Y-150,Pl.X+8000,Pl.Y,1.6)){if(Now-At>40)Finish(false,TEXT("could not stand out on the street"));return;}
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  if(T->State().Phase==TEXT("signal")){if(Now-At>25)Finish(false,TEXT("150 m from the place the fix did not come"));return;}
  if(!Check(T->State().Phase==TEXT("place")&&F.HasFinding(TEXT("feedstore-followup")),TEXT("near the place the fix closes on it (record kept)")))return;
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  // At the loading door: three metres outside it, the dock lamp over it, looking in.
  FVector Out,In;
  if(!T->DockOutside(Out)||!T->DockPoint(In)){if(Now-At>60)Finish(false,TEXT("the building does not stand (no loading door)"));return;}
  StandAt(Out.X,Out.Z,In.X,In.Z,1.3);if(Lamp)Lamp->bOn=true;
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  if(T->State().Phase==TEXT("place")){if(Now-At>20)Finish(false,TEXT("at the loading door nothing was looked at"));return;}
  if(Now-At<1.5)return;
  Shot(TEXT("01-loading-door"),-1);
  bool bOpen=false;
  if(!Check(T->State().Phase==TEXT("wait")&&F.HasFinding(TEXT("feedstore-dock")),TEXT("at the loading door: the prints in the meal, the traps (record kept), then the wait")))return;
  if(!Check(S47TownRemodel::DoorOpen(T->PlaceId()==TEXT("sheriff")?TEXT("sheriff"):TEXT("feed"),TEXT("E2"),bOpen)&&bOpen,TEXT("the loading door stands open")))return;
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  // The Director's rest after the session's start (real seconds) would refuse the visit for the night; a player reaches 01:05 long after it.
  {FS47RhythmNow Rn;if(F.Director)F.Director->FillRhythm(Rn);if(Rn.RestLeft>=1){if(Now-At>240)Finish(false,TEXT("the Director's rest did not end within 240 s"));return;}}
  const double Target=Night*86400.+(Night>=22?0.:3600.)+95*60.; // the visit needs their hours (the rhythm), not only one o'clock
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock()),TEXT("the clock moved past the wait's hour")))return;
  Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  // Inside, the lamp on, in the main room, looking at the door the body comes toward.
  FVector Stand,Look;
  if(!T->WatchSpot(Stand,Look)){Finish(false,TEXT("no spot to watch from"));return;}
  {const FString Bld=T->PlaceId()==TEXT("sheriff")?TEXT("sheriff"):TEXT("feed");for(const TCHAR* Dr:{TEXT("D3"),TEXT("D4"),TEXT("D5")})S47TownRemodel::SetDoor(Bld,Dr,true);} // the body's way to the shop stands open, so that a player watching the door sees it come (the fixture's framing)
  StandAt(Stand.X,Stand.Z,Look.X,Look.Z,1.2);if(Lamp)Lamp->bOn=true;
  if(!T->InBuilding()){if(Now-At>20)Finish(false,TEXT("the watch spot is not inside the building"));return;}
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  // The forewarning (11 s), then the visit begins at the door.
  if(!T->VisitOn()){if(Now-At>90)Finish(false,TEXT("inside after one the visit did not begin within 90 s (refused by the rhythm?)"));return;}
  if(!Check(T->State().Seen.Contains(TEXT("watch")),TEXT("the forewarning came first: the tube light, the breath, the scorch")))return;
  Stage=8;At=Now;return;
 }
 if(Stage==8)
 {
  // The visit: a picture each time the body is drawn 3 to 20 m off in a new stage; the player stays put, lamp on, turning to it.
  if(T->VisitOn())
  {
   const double D=T->BodyMetres();
   if(T->BodyClearLine()&&D>=2.5&&D<=20.)
   {
    FaceBody(*T,.5);
    const FString StageNow=T->StageName();
    if(!ShotStages.Contains(StageNow)&&Now-LastShot>1.2&&Now-At>.4)
    {
     ShotStages.Add(StageNow);++Close;
     Shot(FString::Printf(TEXT("%02d-%s"),2+ShotStages.Num()-1,*StageNow),D);
    }
    // After it has noticed and hunted for a while: out by the other door.
    if(T->StageNow()>=int32(5)&&ShotStages.Contains(TEXT("hunt"))&&Now-LastShot>2.5){Stage=9;At=Now;return;}
   }
   if(Now-At>200){Finish(false,TEXT("the visit did not reach a hunt within 200 s"));return;}
   return;
  }
  // over by itself (it found nothing, or gave up)
  Stage=10;At=Now;return;
 }
 if(Stage==9)
 {
  // Out by the other door: two metres outside it; nothing follows outside.
  FVector Out;if(!T->BackDoor(Out)){Finish(false,TEXT("no other door"));return;}
  StandAt(Out.X,Out.Z,Out.X,Out.Z+5,1.4);
  if(T->VisitOn()){if(Now-At>40)Finish(false,TEXT("outside by the other door the visit did not end within 40 s"));return;}
  Stage=10;At=Now;return;
 }
 if(Stage==10)
 {
  if(!Check(!(F.Taken&&F.Taken->Busy())&&!T->TookPlayer(),TEXT("nobody was taken")))return;
  const int32 Dangers=F.Director?F.Director->DangerTonight():0;
  if(!Check(Dangers<=1,FString::Printf(TEXT("one danger tonight at the most (%d)"),Dangers)))return;
  if(!Check(T->SawIt()&&Close>=2,FString::Printf(TEXT("the body was seen close in %d stages (%s)"),Close,*FString::Join(ShotStages,TEXT(", ")))))return;
  if(!Check(T->State().Phase==TEXT("report"),TEXT("the visit is over; the report is to hand in")))return;
  M->World->PlaceTruck(TEXT("saro"));M->World->Enter(TEXT("saro"));
  Stage=11;At=Now;return;
 }
 if(Stage==11)
 {
  if(M->Web->Area()!=TEXT("saro")||!M->Web->IsLoaded()){if(Now-At>40)Finish(false,TEXT("could not come back to SARO"));return;}
  const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
  if(!Room.bValid){Finish(false,TEXT("no control room bounds"));return;}
  bool bPlaced=false;
  for(double K:{.5,.4,.6,.3,.7})for(double J:{.5,.4,.6,.3,.7})
  {
   if(bPlaced)break;
   const double X=FMath::Lerp(Room.MinX,Room.MaxX,K),Z=FMath::Lerp(Room.MinZ,Room.MaxZ,J);
   if(M->Player->Walkable(X,Z)){M->Player->Place(X,Z,0);M->Player->SettleOnFloor();bPlaced=true;}
  }
  if(!bPlaced){Finish(false,TEXT("no walkable spot in the control room"));return;}
  Stage=12;At=Now;return;
 }
 if(Stage==12)
 {
  if(T->State().Phase!=TEXT("done")){if(Now-At>12)Finish(false,TEXT("in the control room the report was not filed"));return;}
  if(!Check(F.HasFinding(TEXT("feedstore-report"))&&T->State().ReportLevel==2,TEXT("the report filed complete at SARO (seen, and got out)")))return;
  if(!Check(Phases.Contains(TEXT("signal"))&&Phases.Contains(TEXT("place"))&&Phases.Contains(TEXT("wait"))&&Phases.Contains(TEXT("report"))&&Phases.Contains(TEXT("done")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  Finish(true,TEXT("the feed store's phases, its forewarning, the body seen close in several stages, the way out by the other door and the report checked"));
 }
}
