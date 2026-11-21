#include "S47WaterTankTest.h"
#include "S47MissionTank.h"
#include "S47MissionAlderete.h"
#include "S47FarmSite.h"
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

// SCEN-WATERTANK-20261121 (S47WaterTankTest.h).
FS47WaterTankTest::FS47WaterTankTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47WaterTankTest"));
 FParse::Value(FCommandLine::Get(),TEXT("S47WaterTankPlace="),Place);
 int32 N=16;if(FParse::Value(FCommandLine::Get(),TEXT("S47WaterTankNight="),N))Night=FMath::Clamp(N,FS47MissionTank::FirstNight,FS47MissionTank::LastNight);
}
bool FS47WaterTankTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: water tank test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: water tank test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47WaterTankTest::Shot(const TCHAR* Name,double BodyM)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 const bool bLamp=M&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
 auto O=S47J::New();S47J::Set(O,TEXT("name"),Name);S47J::Set(O,TEXT("body_m"),BodyM);S47J::Set(O,TEXT("lamp"),bLamp);Pictures.Add(MakeShared<FJsonValueObject>(O));
 UE_LOG(LogTemp,Display,TEXT("S47: water tank test picture %s (the body %.0f m off, lamp %s)"),Name,BodyM,bLamp?TEXT("on"):TEXT("off"));
}
void FS47WaterTankTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("stage"),Stage);
 const FS47MissionTank* T=M&&M->Freeform&&M->Freeform->Director&&M->Freeform->Director->Mission()?M->Freeform->Director->Mission()->Tank():nullptr;
 S47J::Set(O,TEXT("place"),T?T->PlaceId():Place);
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);O->SetArrayField(TEXT("pictures"),Pictures);
 if(T)S47J::Set(O,TEXT("state"),T->Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night, the mission opened by DevOpen and its visit forced past the near-contact refusals (the danger limit still asks); the player placed on foot and turned by the test, the lamp held on."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: placing, turning and backing off are scripted teleports; the photograph while it freezes, the field recorder and the counter are left to the self-test; the pictures are not judged by the test."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47WaterTankTest::PlayerRoad(FVector2D& Out) const
{
 if(!M||!M->Player||!M->Web)return false;double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out=FVector2D(X,Z);return true;
}
bool FS47WaterTankTest::StandAt(double X,double Z,double LX,double LZ,double LY)
{
 // (as FS47CairnTest::StandAt: on foot on the land, in the area that has that ground)
 if(!M||!M->Player||!M->Web||!M->World)return false;
 US47World& W=*M->World;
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
bool FS47WaterTankTest::FaceBody(double LowerBy)
{
 FS47FarmSite* Site=M&&M->Freeform?M->Freeform->FarmSite.Get():nullptr;
 if(!Site||!M->Player)return false;
 const TOptional<FVector> Eye=Site->VisitBodyEye();if(!Eye)return false;
 AS47Walker& P=*M->Player;
 const double DX=Eye->X-P.Pos.X,DZ=Eye->Z-P.Pos.Z,DY=Eye->Y-LowerBy-(P.FloorY+P.Eye);
 P.Yaw=FMath::Atan2(-DX,-DZ);P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);
 return true;
}
void FS47WaterTankTest::LogStates()
{
 const FS47MissionTank* T=M->Freeform->Director&&M->Freeform->Director->Mission()?M->Freeform->Director->Mission()->Tank():nullptr;
 if(!T)return;
 const FS47FarmSite* Site=M->Freeform->FarmSite.Get();
 const FString P=T->State().Phase+(T->State().Active.IsEmpty()?FString():TEXT("/")+T->State().Active);
 const FString V=!T->VisitOn()||!Site?FString(TEXT("-")):FString::Printf(TEXT("visit %d%s%s%s"),Site->VisitStage(),Site->PlannedSitting()?TEXT(" sitting"):TEXT(""),T->Rose()?TEXT(" risen"):TEXT(""),T->Froze()?TEXT(" froze"):TEXT(""));
 const double Now=FPlatformTime::Seconds();const double Clock=M->Freeform->Clock();
 if(P!=LastPhase){LastPhase=P;Phases.Add(P);UE_LOG(LogTemp,Display,TEXT("S47: water tank test phase %s at %.1f s, night %d %02d:%02d"),*P,Now-Started,FS47FreeformSession::NightOf(Clock),int32(FMath::Fmod(Clock,86400.)/3600.),int32(FMath::Fmod(Clock,3600.)/60.));}
 if(V!=LastVisit){LastVisit=V;Phases.Add(V);UE_LOG(LogTemp,Display,TEXT("S47: water tank test visit %s at %.1f s (the body %.0f m off)"),*V,Now-Started,Site?Site->VisitBodyDistance():-1.);}
}
void FS47WaterTankTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("WaterTankTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>480){Finish(false,TEXT("bounded water tank test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;
 FS47MissionTank* T=F.Director&&F.Director->Mission()?F.Director->Mission()->Tank():nullptr;
 if(!T){if(Now-Started>60)Finish(false,TEXT("no planned missions in this run"));return;}
 FS47FarmSite* Site=F.FarmSite.Get();
 LogStates();
 FVector2D Pl;const bool bPlace=T->PlaceAt(Pl);
 // A spot Off metres out from the place toward SARO (the way the player comes from).
 const auto Out=[&](double Off){FVector2D D=FVector2D(31,-281)-Pl;D=D.Size()>1?D/D.Size():FVector2D(1,0);return Pl+D*Off;};
 auto* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->TestHush(true); // Isolate the authored sequence from unrelated Director draws.
  const double Target=Night*86400.-2.5*3600.; // half past nine the evening of night N (its midnight is N*86400)
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 21:30"),Night)))return;
  T->DevOpen(Place.IsEmpty()?FString(TEXT("tank")):Place);
  if(!Check(T->PlaceAt(Pl),TEXT("the scenario's place is on the land: ")+T->PlaceId()))return;
  if(Lamp){Lamp->bHave=true;Lamp->bOn=false;}
  Stage=1;At=Now;return;
 }
 if(!bPlace){Finish(false,TEXT("the place went missing"));return;}
 if(Stage==1)
 {
  if(T->State().Phase!=TEXT("signal")){if(Now-At>10)Finish(false,TEXT("the mission did not open"));return;}
  // Near the place on foot: the fix closes on it.
  const FVector2D S=Out(150),L=Out(-10);
  if(!StandAt(S.X,S.Y,L.X,L.Y,1.6)){if(Now-At>30)Finish(false,TEXT("could not stand out on the land"));return;}
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  if(T->State().Phase==TEXT("signal")){if(Now-At>20)Finish(false,TEXT("150 m from the place the fix did not come"));return;}
  if(!Check(T->State().Phase==TEXT("place")&&F.HasFinding(TEXT("watertank-followup")),TEXT("near the place the fix closes on it (record kept)")))return;
  // At the rim, the lamp on: no prints.
  const FVector2D S=Out(8);
  StandAt(S.X,S.Y,Pl.X,Pl.Y,.4);if(Lamp)Lamp->bOn=true;
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  if(T->State().Phase==TEXT("place")){if(Now-At>15)Finish(false,TEXT("at the rim nothing was looked at"));return;}
  if(!bRimShot)
  {
   Shot(TEXT("01-rim"),-1);bRimShot=true;
   if(!Check(T->State().Phase==TEXT("wait")&&F.HasFinding(TEXT("watertank-rim")),TEXT("at the rim: no prints, the water's skin (record kept), then the wait")))return;
   At=Now;return;
  }
  // d162: the Director's rest after the session's start (real seconds, rest_after) would refuse the visit for the night; a player
  // reaches 03:05 long after it, so the fixture waits it out before it moves the clock.
  {FS47RhythmNow Rn;if(F.Director)F.Director->FillRhythm(Rn);if(Rn.RestLeft>=1){if(Now-At>240)Finish(false,TEXT("the Director's rest did not end within 240 s"));return;}}
  // After three: 03:05, 55 m off, looking away (it comes only unseen).
  const double Target=Night*86400.+3*3600.+5*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock()),TEXT("the clock moved to 03:05")))return;
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  const FVector2D S=Out(55),L=Out(110);
  if(!StandAt(S.X,S.Y,L.X,L.Y,1.6)){if(Now-At>30)Finish(false,TEXT("could not stand off the place"));return;}
  if(Lamp)Lamp->bOn=true;
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  // The forewarning (9 s), the visit's warning (6 s), and the body out at the rim, sitting.
  if(T->State().Active.IsEmpty()&&!T->VisitOn()&&Now-At>8&&!T->State().Seen.Contains(TEXT("watch"))){Finish(false,TEXT("after three, 55 m off on foot, the wait did not begin"));return;}
  if(!Site||!Site->PlannedSitting()){if(Now-At>50)Finish(false,TEXT("no body sitting at the rim within 50 s (refused by the rhythm?)"));return;}
  if(!Check(T->State().Seen.Contains(TEXT("watch")),TEXT("the forewarning came first: the pulse, the creak, the birds")))return;
  // Turn to it from 22 m, the lamp on (d162: inside the lamp's 25 m, the sitting plainly seen).
  const FVector2D S=Out(22);StandAt(S.X,S.Y,Pl.X,Pl.Y,1.);FaceBody(.7);
  Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  FaceBody(.7);
  if(Now-At<1.)return;
  const double D=Site->VisitBodyDistance();
  if(!Check(Site->PlannedSitting()&&D>=18&&D<=26,FString::Printf(TEXT("it sits at the rim %.0f m off, still"),D)))return;
  Shot(TEXT("02-sitting"),D);
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  FaceBody(.7);
  if(Now-At<1.5)return;
  if(!Check(F.HasFinding(FString::Printf(TEXT("watertank-sat_d%d"),Night)),TEXT("seen sitting: the record of it kept")))return;
  // Walk in to 13 m, the lamp on: it shifts its weight and rises.
  const FVector2D S=Out(13);StandAt(S.X,S.Y,Pl.X,Pl.Y,1.);FaceBody(1.);
  Stage=8;At=Now;return;
 }
 if(Stage==8)
 {
  FaceBody(1.);
  if(!T->Rose()){if(Now-At>25)Finish(false,TEXT("nearer than 17 m it did not rise"));return;}
  if(Now-At<1.)return;
  Shot(TEXT("03-rises"),Site->VisitBodyDistance());
  Stage=9;At=Now;return;
 }
 if(Stage==9)
 {
  // It comes on into the lamp; the lamp on it first: it freezes.
  FaceBody(1.2);
  if(F.Taken&&F.Taken->Busy()){Finish(false,TEXT("the light came before it froze (the lamp was on it)"));return;}
  if(!T->Froze()){if(Now-At>30)Finish(false,TEXT("in the lamp it did not freeze"));return;}
  const double D=Site->VisitBodyDistance();
  Shot(TEXT("04-frozen"),D);
  if(!Check(D>0&&D<=26,FString::Printf(TEXT("it freezes in the lamp %.0f m off"),D)))return;
  Stage=10;At=Now;return;
 }
 if(Stage==10)
 {
  // Then back off: 70 m from the place, the lamp kept on it.
  if(Now-At<.6){FaceBody(1.2);return;}
  const FVector2D S=Out(70);StandAt(S.X,S.Y,Pl.X,Pl.Y,1.);FaceBody(1.2);
  Stage=11;At=Now;return;
 }
 if(Stage==11)
 {
  FaceBody(1.2);
  if(!T->State().Has(TEXT("backed"))){if(Now-At>8)Finish(false,TEXT("backed off, the lesson was not kept"));return;}
  if(Now-At<1.)return;
  const double D=Site->VisitBodyDistance();
  if(D>0&&D<=60)Shot(TEXT("05-backed-off"),D);
  if(!Check(F.HasFinding(TEXT("watertank-lesson")),TEXT("Lamp on it first. It stops. Then back off. (the record kept)")))return;
  const FVector2D S=Out(160),L=Out(260);StandAt(S.X,S.Y,L.X,L.Y,1.6);
  Stage=12;At=Now;return;
 }
 if(Stage==12)
 {
  if(T->VisitOn()){if(Now-At>20)Finish(false,TEXT("gone 160 m off, the visit did not end"));return;}
  if(!Check(T->State().Phase==TEXT("report")&&!(F.Taken&&F.Taken->Busy()),TEXT("the visit is over, nobody taken; the report is to hand in")))return;
  M->World->PlaceTruck(TEXT("saro"));M->World->Enter(TEXT("saro"));
  Stage=13;At=Now;return;
 }
 if(Stage==13)
 {
  if(M->Web->Area()!=TEXT("saro")||!M->Web->IsLoaded()){if(Now-At>30)Finish(false,TEXT("could not come back to SARO"));return;}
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
  Stage=14;At=Now;return;
 }
 if(Stage==14)
 {
  if(T->State().Phase!=TEXT("done")){if(Now-At>10)Finish(false,TEXT("in the control room the report was not filed"));return;}
  if(!Check(F.HasFinding(TEXT("watertank-report"))&&T->State().ReportLevel==2,TEXT("the report filed complete at SARO (the freeze)")))return;
  const int32 Dangers=F.Director?F.Director->DangerTonight():0;
  if(!Check(Dangers<=1&&!(F.Taken&&F.Taken->Busy()),FString::Printf(TEXT("one danger tonight at the most (%d), nobody being taken"),Dangers)))return;
  if(!Check(Phases.Contains(TEXT("signal"))&&Phases.Contains(TEXT("place"))&&Phases.Contains(TEXT("wait"))&&Phases.Contains(TEXT("report"))&&Phases.Contains(TEXT("done")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  Finish(true,TEXT("the water tank's phases, its pictures, the sitting, the rise, the freeze in the lamp, backing off and the report checked"));
 }
}
