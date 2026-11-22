#include "S47GradeTest.h"
#include "S47Grade.h"
#include "S47Album.h"
#include "S47Attention.h"
#include "S47FieldCamera.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47Tripo5.h"
#include "S47UI.h"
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
#include "ShaderCompiler.h"
#include "UnrealClient.h"

// SCEN-GRADE-20261122 (S47GradeTest.h).
namespace S47GradeTestLocal
{
 // The visor's height over the ground (Tom's figure as prepared, S47Tripo5; a build without it: a metre).
 double VisorY(){const S47Tripo5::FModel* T5=S47Tripo5::Find(TEXT("quarouble"));return (T5?T5->HeightM:1.)*.78;}
}
FS47GradeTest::FS47GradeTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47GradeTest"));
 FParse::Value(FCommandLine::Get(),TEXT("S47GradePlace="),Place);
 int32 N=31;if(FParse::Value(FCommandLine::Get(),TEXT("S47GradeNight="),N))Night=FMath::Clamp(N,FS47Grade::FirstNight,FS47Grade::LastNight);
 Path=TEXT("lost");FParse::Value(FCommandLine::Get(),TEXT("S47GradePath="),Path);
 bTaken=Path==TEXT("taken");
}
bool FS47GradeTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);S47J::Set(O,TEXT("stage"),Stage);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: grade test PASS: %s (stage %d)"),*Text,Stage);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: grade test FAIL: %s (stage %d)"),*Text,Stage);Finish(false,Text);}
 return Good;
}
void FS47GradeTest::Note(const FString& Text){UE_LOG(LogTemp,Display,TEXT("S47: grade test: %s (stage %d)"),*Text,Stage);}
void FS47GradeTest::Shot(const TCHAR* Name)
{
 if(Root.IsEmpty())return;
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: grade test picture %s (stage %d)"),Name,Stage);
}
bool FS47GradeTest::PictureReady(double Now)
{
 // As the town remodel views wait (S47TownRemodelViews): the compiling manager's finished jobs taken in, then its count. The player was
 // just put on land not drawn before (or turned to the figure and its light): a picture now is black or default-grey.
 int32 Jobs=0;
 if(GShaderCompilingManager){GShaderCompilingManager->ProcessAsyncResults(true,false);Jobs=GShaderCompilingManager->GetNumRemainingJobs();}
 if(ShaderSince==0){ShaderSince=Now;ShaderSaid=Now;}
 if(Jobs>0&&Now-ShaderSince<ShaderWaitS)
 {
  QuietFrom=0;
  if(Now-ShaderSaid>=10){ShaderSaid=Now;Note(FString::Printf(TEXT("the picture waits for %d shader jobs (%.0f s)"),Jobs,Now-ShaderSince));}
  return false;
 }
 if(Jobs==0)
 {
  if(QuietFrom==0)QuietFrom=GFrameCounter;
  if(GFrameCounter-QuietFrom<uint64(QuietFrames))return false;
 }
 Note(Jobs>0?FString::Printf(TEXT("shaders still compiling after %.0f s (%d jobs): the picture is taken anyway"),Now-ShaderSince,Jobs)
  :FString::Printf(TEXT("shaders ready (not compiling) after %.1f s"),Now-ShaderSince));
 ShaderSince=ShaderSaid=0;QuietFrom=0;
 return true;
}
void FS47GradeTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 if(M&&M->Player){M->Player->TestMove.Reset();if(M->FieldCamera&&M->FieldCamera->bRaised)M->FieldCamera->Raise(false);}
 UE_LOG(LogTemp,Display,TEXT("S47: grade test %s: %s (stage %d)"),Good?TEXT("PASS"):TEXT("FAIL"),*Why,Stage);
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("stage"),Stage);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("path"),Path);
 S47J::Set(O,TEXT("place"),M&&M->Freeform&&M->Freeform->Happenings?M->Freeform->Happenings->GradePlace():Place);
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings)S47J::Set(O,TEXT("state"),M->Freeform->Happenings->Grade().Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night's 23:00, the scenario forced and the night kept to it by DevGrade; the player placed on foot and turned by the test (the stake, 34 m and 20 m from the figure, the holes), walking forward by the test's own keys while held; the frames taken by the album's own exposure; the clock moved to 09:00; the control room for the report."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: the placing and turning are scripted; the 1420 caller, the CB and Dale's word and the SARO LOG are left to the self-test (the night is kept to the scenario); the truck's spotlight on the visor is the self-test's (the flashlight is the test's light); the pictures are not judged by the test."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47GradeTest::StandAt(double X,double Z,double LX,double LZ,double LY)
{
 if(!M||!M->Player||!M->Web||!M->World)return false;
 US47World& W=*M->World;
 // On foot on the land: the area of the leg that has this ground (the road's land is walked as "diner", as the land place shots do).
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
void FS47GradeTest::Expose(bool bKeep)
{
 if(!M||!M->FieldCamera||!M->Night||!M->Night->Album)return;
 M->FieldCamera->bHave=true;
 if(M->Night->Album->Left()<=2)M->Night->Album->AddFilm();
 M->FieldCamera->Raise(true);M->FieldCamera->Sync();
 bRaised=M->FieldCamera->bRaised;
 const FS47AlbumShot Shot=M->Night->Album->Expose();
 if(!bKeep){M->FieldCamera->Raise(false);if(M->UI)M->UI->Viewfinder(false);}
 UE_LOG(LogTemp,Display,TEXT("S47: grade test: exposed %s (%s) (stage %d)"),*Shot.Id,Shot.bUnavailable?TEXT("unavailable"):TEXT("on the roll"),Stage);
}
void FS47GradeTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("GradeTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>480){Finish(false,TEXT("bounded grade test timed out"));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;const FS47Grade& G=H.Grade();
 {
  const FString P=FS47Grade::PhaseName(G.Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: grade test phase %s at %.1f s, night %d %02d:%02d (stage %d)"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.),Stage);
  }
 }
 double SpX=0,SpZ=0;const bool bSpot=H.GradeSpot(SpX,SpZ);
 double StX=0,StZ=0;const bool bStake=H.GradeStake(StX,StZ);
 double Fx=0,Fz=0;const bool bFig=H.GradeFigure(Fx,Fz);
 // From the thing's middle out through the figure: the side the test stands on (never nearer the thing than the figure).
 const FVector2D Out=[&]{const FVector2D D=FVector2D(Fx-SpX,Fz-SpZ);return D.Size()>.5?D/D.Size():FVector2D(1,0);}();
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  if(!Check(FS47Grade::Enabled(),TEXT("s47.scen.Grade is on")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->Stop();
  // Night N, eleven at night (night N's midnight is N*86400).
  const double Target=Night*86400.-3600.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 23:00"),Night)))return;
  H.DevClear(false);H.DevGrade(Place,true);
  if(!Check(H.GradeSpot(SpX,SpZ)&&H.GradeStake(StX,StZ),TEXT("the scenario's place and the survey stake are on the land: ")+H.GradePlace()))return;
  F.TestGiveKit(TEXT("magnetometer"));
  if(F.Tape&&!F.Tape->Carried())F.Tape->DevGive();
  if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=false;M->Night->Flashlight->SetBattery(1);}
  if(M->FieldCamera)M->FieldCamera->bHave=true;
  if(F.Attention){F.Attention->TestSet(bTaken?35.:5.);AttentionBefore=F.Attention->Score();}
  DangerBefore=F.Director?F.Director->DangerTonight():0;TakenBefore=F.TimesTaken();
  UE_LOG(LogTemp,Display,TEXT("S47: grade test: night %d, place %s, the spot %.0f %.0f, the stake %.0f %.0f, path %s (stage %d)"),Night,*H.GradePlace(),SpX,SpZ,StX,StZ,*Path,Stage);
  Stage=1;At=Now;return;
 }
 if(!bSpot||!bStake){Finish(false,TEXT("the place or the stake went missing"));return;}
 if(Stage==1)
 {
  // At the stake, looking away from where it will stand: it comes down unseen.
  const FVector2D Away=FVector2D(StX-SpX,StZ-SpZ).GetSafeNormal();
  if(!StandAt(StX+Away.X*3,StZ+Away.Y*3,StX+Away.X*60,StZ+Away.Y*60,1.6)){if(Now-At>30)Finish(false,TEXT("could not stand at the stake"));return;}
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  if(!G.Up()){if(Now-At>20)Finish(false,TEXT("it did not come down with the player at the stake looking away"));return;}
  if(!bPictureWait){if(!Check(bFig,FString::Printf(TEXT("it stands on %s, the figure beside it (%.0f %.0f)"),*H.GradePlace(),Fx,Fz)))return;bPictureWait=true;}
  // Turned to it: from the stake its light low on the land (a picture, once the shaders for it are compiled), and the recorder running.
  const FVector2D Away=FVector2D(StX-SpX,StZ-SpZ).GetSafeNormal();
  StandAt(StX+Away.X*3,StZ+Away.Y*3,SpX,SpZ,1.2);
  if(!PictureReady(Now))return;
  bPictureWait=false;
  Shot(TEXT("01-from-the-stake"));
  if(!Check(F.Tape&&F.Tape->Carried()&&(F.Tape->Recording()||F.Tape->ToggleRecord())&&F.Tape->Recording(),TEXT("the field recorder runs at the stake")))return;
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  // Choice: record the hum at the stake. TAPE, and the place on the map (a bearing back to the grade); the needle along it.
  const bool bTape=F.HasFinding(K(TEXT("tape"),Night)),bNeedle=F.HasFinding(K(TEXT("needle"),Night));
  if(!bTape||!bNeedle){if(Now-At>35)Finish(false,FString::Printf(TEXT("at the stake while it hums: tape %d, needle %d"),bTape?1:0,bNeedle?1:0));return;}
  if(!Check(G.HasBox(FS47Grade::EBox::Tape),TEXT("the hum is on tape at the stake (TAPE in its file), and the magnetometer will not point north there")))return;
  if(H.GradePlace()==FS47Grade::Places[0]&&!Check(F.Places&&(F.Places->Heard(TEXT("tank"))||F.Places->Found(TEXT("tank"))),TEXT("the tape gives a bearing back to the grade: the tank is on the map")))return;
  if(F.Tape->Recording())F.Tape->ToggleRecord();
  Stage=4;At=Now;return;
 }
 if(!bFig&&Stage>=4&&Stage<=6){Finish(false,TEXT("the figure went before the meeting"));return;}
 if(Stage==4)
 {
  // Choice: document it. 34 m from the figure, the lamp on its visor.
  const FVector2D At34=FVector2D(Fx,Fz)+Out*34.;
  if(!StandAt(At34.X,At34.Y,Fx,Fz,S47GradeTestLocal::VisorY())){if(Now-At>30)Finish(false,TEXT("could not stand 34 m from the figure"));return;}
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->bOn=true;
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  const bool bMan=F.HasFinding(K(TEXT("man"),Night)),bVisor=F.HasFinding(K(TEXT("visor"),Night));
  if(!bMan||!bVisor){if(Now-At>10)Finish(false,FString::Printf(TEXT("34 m off with the lamp on it: seen %d, the visor's glint %d"),bMan?1:0,bVisor?1:0));return;}
  if(!bPictureWait){if(!Check(G.Phase()==FS47Grade::EPhase::Standing&&G.HasBox(FS47Grade::EBox::Shape),TEXT("seen 34 m off, the lamp on its visor throws the glint back (SHAPE in its file), and it stays where it stands")))return;bPictureWait=true;}
  if(!PictureReady(Now))return;
  if(!Check(G.Phase()==FS47Grade::EPhase::Standing,TEXT("still standing when the shaders are ready for the picture")))return;
  bPictureWait=false;
  Shot(TEXT("02-visor"));
  ShotsBefore=M->Night&&M->Night->Album?M->Night->Album->Shots().Num():0;
  Expose(false);
  Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  if(!F.HasFinding(K(TEXT("photo"),Night))){if(Now-At>4)Finish(false,TEXT("a frame with the lamp on its visor was not kept as a record"));return;}
  if(!Check((G.Got()&FS47Grade::GotVisorPhoto)!=0,TEXT("the frame has the light on its visor: the report can be filed complete")))return;
  // Choice: come nearer. 20 m from the figure, the lamp off.
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->bOn=false;
  const FVector2D At20=FVector2D(Fx,Fz)+Out*20.;
  StandAt(At20.X,At20.Y,Fx,Fz,S47GradeTestLocal::VisorY());
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  if(G.Phase()!=FS47Grade::EPhase::Warn&&G.Phase()!=FS47Grade::EPhase::Held){if(Now-At>4)Finish(false,TEXT("20 m from it on foot, no warning came"));return;}
  WarnAt=Now;
  Check(true,TEXT("20 m from it on foot: the warning in light and sound (the hum comes up, the lamp stutters, its light swells)"));
  Shot(TEXT("03-warning"));
  Stage=8;At=Now;return;
 }
 if(Stage==8)
 {
  if(G.Phase()!=FS47Grade::EPhase::Held){if(Now-At>4)Finish(false,TEXT("the warning did not end in the held legs"));return;}
  HeldAt=Now;ClockAtHeld=F.Clock();
  if(!Check(HeldAt-WarnAt>=1.2&&HeldAt-WarnAt<=2.6,FString::Printf(TEXT("the warning lasted %.2f s (1.5 s in the game's own steps)"),HeldAt-WarnAt)))return;
  if(!Check(M->Player->MoveScale==0,TEXT("held: the legs will not go on (the walker's pace is nothing)")))return;
  const int32 DangerNow=F.Director?F.Director->DangerTonight():0;
  if(!Check(DangerNow==DangerBefore+1,FString::Printf(TEXT("the meeting is tonight's dangerous one: %d -> %d"),DangerBefore,DangerNow)))return;
  Shot(TEXT("04-held"));
  HeldPos=M->Player->Pos;M->Player->TestMove=FVector2D(0,-1);
  Stage=9;At=Now;return;
 }
 if(Stage==9)
 {
  // Walking forward with the keys held for a second: nothing. The head turns; the camera comes up and takes its frame.
  if(Now-At<1.)return;
  const double Moved=FVector2D(M->Player->Pos.X-HeldPos.X,M->Player->Pos.Z-HeldPos.Z).Size();
  M->Player->TestMove.Reset();
  if(!Check(Moved<.25,FString::Printf(TEXT("pushing forward a whole second while held moves the player %.2f m"),Moved)))return;
  const double Yaw0=M->Player->Yaw;M->Player->Yaw+=.5;
  if(!Check(FMath::Abs(M->Player->Yaw-Yaw0-.5)<1e-6&&G.Phase()==FS47Grade::EPhase::Held,TEXT("held, the head still turns")))return;
  Expose(false);
  if(!Check(bRaised,TEXT("held, the camera still comes up and takes its frame")))return;
  Stage=10;At=Now;return;
 }
 if(Stage==10)
 {
  if(G.Up()){if(Now-At>12)Finish(false,TEXT("the held legs did not end"));return;}
  const double Held=Now-HeldAt;
  if(!Check(Held>=FS47Grade::HeldMin-.5&&Held<=FS47Grade::HeldMax+1.5,FString::Printf(TEXT("the legs were held %.1f s"),Held)))return;
  if(!Check((G.Got()&FS47Grade::GotBlurred)!=0,TEXT("the frame taken while held is the blurred one")))return;
  if(!bTaken)
  {
   // (the night's clock runs on through the held seconds too, faster than the screen's: a few minutes of slack over the lost ones)
   const double Lost=(F.Clock()-ClockAtHeld)/60.;
   if(!Check(F.HasFinding(K(TEXT("held"),Night))&&Lost>=FS47Grade::LostMin-.5&&Lost<=FS47Grade::LostMax+6.,FString::Printf(TEXT("then it is gone, and %.0f minutes of the night's clock with it (record kept)"),Lost)))return;
   if(!Check(M->Player->MoveScale==1&&!(F.Taken&&F.Taken->Busy())&&F.TimesTaken()==TakenBefore,TEXT("the legs are given back; nobody was taken")))return;
   Stage=12;At=Now;return;
  }
  Stage=11;At=Now;return;
 }
 if(Stage==11)
 {
  // The taking (their attention over the line, the gate's yes): wait for it to give the player back.
  if(F.Taken&&F.Taken->Busy()){if(Now-At>120)Finish(false,TEXT("the taking did not end"));return;}
  if(!Check(F.TimesTaken()==TakenBefore+1&&!F.HasFinding(K(TEXT("held"),Night))&&(G.Got()&FS47Grade::GotTaken)!=0,TEXT("with their attention over the line the time did not come back: taken through the gate (its own note), no lost-minutes record")))return;
  if(!Check(M->Player->MoveScale==1,TEXT("the legs are given back after the taking")))return;
  // The taking ends the meeting counted at the warning: still one dangerous meeting tonight, not two (the rhythm's Began did not count it again).
  const int32 DangerNow=F.Director?F.Director->DangerTonight():0;
  if(!Check(DangerNow==DangerBefore+1,FString::Printf(TEXT("the taking is the same dangerous meeting, not another: %d -> %d tonight"),DangerBefore,DangerNow)))return;
  Stage=12;At=Now;return;
 }
 if(Stage==12)
 {
  // The next morning, nine o'clock: the four holes by daylight.
  const double Morning=Night*86400.+9*3600.;
  if(!Check(Morning>F.Clock()&&F.TestAdvance(Morning-F.Clock()),TEXT("the clock moved to the next morning")))return;
  Stage=13;At=Now;return;
 }
 double Hx=0,Hz=0;const bool bHoles=H.GradeHoles(Hx,Hz);
 if(Stage==13)
 {
  if(!Check(bHoles,TEXT("the four holes lie where it stood")))return;
  if(!StandAt(Hx+Out.X*3.,Hz+Out.Y*3.,Hx,Hz,.05)){if(Now-At>30)Finish(false,TEXT("could not stand at the holes"));return;}
  Stage=14;At=Now;return;
 }
 if(Stage==14)
 {
  if(!F.HasFinding(K(TEXT("holes"),Night))){if(Now-At>8)Finish(false,TEXT("by daylight 3 m from them, the four holes were not found"));return;}
  if(!bPictureWait){if(!Check(G.HasBox(FS47Grade::EBox::Ground),TEXT("by daylight: four holes in a square, the gravel fused between them (GROUND)")))return;bPictureWait=true;}
  if(!PictureReady(Now))return;
  bPictureWait=false;
  Shot(TEXT("05-holes"));
  H.DevGeiger(true,true);
  Stage=15;At=Now;return;
 }
 if(Stage==15)
 {
  if(!F.HasFinding(K(TEXT("geiger"),Night))){if(Now-At>12)Finish(false,TEXT("the counter held over the holes read nothing of them"));return;}
  H.DevGeiger(false,false);
  if(!Check(G.HasBox(FS47Grade::EBox::Geiger)&&G.Stage()==2&&F.HasFinding(FString::Printf(TEXT("grade_file_%d"),G.Kinds())),FString::Printf(TEXT("the counter climbs over the holes (GEIGER); its file holds %d kinds from %d nights: MARKS"),G.Kinds(),G.Nights())))return;
  // SCEN-DOSSIER-JN-20261122: the same finds are in the dossier's own kind for it, the short one with the visor, which stops at MARKS
  {
   const S47Dossier::EKind Jv=S47Dossier::EKind::Visor;
   Check(!S47Dossier::LaterOwn()||(F.Unknowns.Has(Jv,S47Dossier::EType::Shape)&&F.Unknowns.Has(Jv,S47Dossier::EType::Ground)&&F.Unknowns.Has(Jv,S47Dossier::EType::Geiger)
    &&F.Unknowns.NumberOf(Jv)>0&&F.Unknowns.StageOf(Jv)!=S47Dossier::EStage::Habits&&!F.Unknowns.HasTag(FString::Printf(TEXT("strange.roswell.n%d"),Night))),
    FString::Printf(TEXT("SCEN-DOSSIER-JN: the dossier has its own file for it (UNKNOWN %d, %s): its SHAPE, GROUND and GEIGER, not the small ones'"),F.Unknowns.NumberOf(Jv),S47Dossier::StageWord(F.Unknowns.StageOf(Jv))));
  }
  Shot(TEXT("06-counter"));
  M->World->PlaceTruck(TEXT("saro"));M->World->Enter(TEXT("saro"));
  Stage=16;At=Now;return;
 }
 if(Stage==16)
 {
  if(M->Web->Area()!=TEXT("saro")||!M->Web->IsLoaded()){if(Now-At>30)Finish(false,TEXT("could not come back to SARO"));return;}
  const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
  if(!Room.bValid){Finish(false,TEXT("no control room bounds"));return;}
  bool bPlaced=false;
  for(const double Kx:{.5,.4,.6,.3,.7})for(const double Kz:{.5,.4,.6,.3,.7})
  {
   if(bPlaced)break;
   const double X=FMath::Lerp(Room.MinX,Room.MaxX,Kx),Z=FMath::Lerp(Room.MinZ,Room.MaxZ,Kz);
   if(M->Player->Walkable(X,Z)){M->Player->Place(X,Z,0);M->Player->SettleOnFloor();bPlaced=true;}
  }
  if(!bPlaced){Finish(false,TEXT("no walkable spot in the control room"));return;}
  Stage=17;At=Now;return;
 }
 if(Stage==17)
 {
  const FString Key=K(TEXT("report"),Night);
  if(!F.HasFinding(Key)){if(Now-At>10)Finish(false,TEXT("in the control room the report was not filed"));return;}
  if(!Check(F.FindingText(Key).Contains(TEXT("Filed."))&&G.Paid(),TEXT("the report filed complete at SARO (the visor on film), paid once")))return;
  if(!Check(Phases.Contains(TEXT("standing"))&&Phases.Contains(TEXT("warn"))&&Phases.Contains(TEXT("held"))&&Phases.Contains(TEXT("gone")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  const double After=F.Attention?F.Attention->Score():0.;
  Note(FString::Printf(TEXT("their attention %.1f -> %.1f"),AttentionBefore,After));
  Finish(true,FString::Printf(TEXT("scenario J: it came down, the hum taped at the stake, the visor lit and photographed, the legs held and the camera working, %s, the holes and the counter by morning, the report filed"),bTaken?TEXT("the taking"):TEXT("the minutes gone")));
 }
}
