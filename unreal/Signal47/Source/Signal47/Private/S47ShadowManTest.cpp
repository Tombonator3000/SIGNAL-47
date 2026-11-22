#include "S47ShadowManTest.h"
#include "S47ShadowMan.h"
#include "S47Attention.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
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

// SCEN-SHADOWMAN-20261121 (S47ShadowManTest.h).
FS47ShadowManTest::FS47ShadowManTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47ShadowManTest"));
 int32 N=23;if(FParse::Value(FCommandLine::Get(),TEXT("S47ShadowManNight="),N))Night=FMath::Clamp(N,FS47ShadowMan::FirstNight,FS47ShadowMan::LastNight);
 Path=TEXT("light");FParse::Value(FCommandLine::Get(),TEXT("S47ShadowManPath="),Path);
 if(Path!=TEXT("watch")&&Path!=TEXT("run"))Path=TEXT("light");
}
bool FS47ShadowManTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: shadow man test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: shadow man test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47ShadowManTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: shadow man test picture %s"),Name);
}
void FS47ShadowManTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 UE_LOG(LogTemp,Display,TEXT("S47: shadow man test %s: %s (stage %d)"),Good?TEXT("PASS"):TEXT("FAIL"),*Why,Stage);
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("path"),Path);S47J::Set(O,TEXT("first_m"),FirstM);S47J::Set(O,TEXT("second_m"),SecondM);
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings)S47J::Set(O,TEXT("state"),M->Freeform->Happenings->ShadowMan().Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night's 00:55, the scenario forced by DevShadowMan; the player placed and turned by the test in the Plaza's own frame (street, then the auditorium's back), the lamp switched on for the light path, stepped along the aisle for the run path; the pictures taken by the engine's screenshot request."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: placing, turning and running are scripted; a door is walked through without its leaf; the pictures are not judged by the test."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47ShadowManTest::StandLocal(double Bx,double By,double Lx,double Ly,double LyUp)
{
 if(!M||!M->Player||!M->Web||!M->World||!M->Freeform||!M->Freeform->Happenings)return false;
 US47World& W=*M->World;
 if(W.bDriving)W.StopDriving();
 if(W.Area!=TEXT("diner")){W.PlaceTruck(TEXT("diner"));W.Enter(TEXT("diner"));return false;}
 if(!M->Web->IsLoaded())return false;
 FS47Happenings& H=*M->Freeform->Happenings;FVector Rt;
 if(!H.ShadowRoot(Rt))return false;
 const FVector Spot=H.ShadowWorld(Rt,FVector2D(Bx,By)),Look=H.ShadowWorld(Rt,FVector2D(Lx,Ly));
 AS47Walker& P=*M->Player;
 P.bHeadMotion=false;P.FloorY=Spot.Y;P.Place(Spot.X,Spot.Z,0);
 const double Dx=Look.X-P.Pos.X,Dz=Look.Z-P.Pos.Z,Dy=Spot.Y+LyUp-(P.FloorY+P.Eye);
 P.Yaw=FMath::Atan2(-Dx,-Dz);P.Pitch=FMath::Clamp(FMath::Atan2(Dy,FMath::Sqrt(Dx*Dx+Dz*Dz)),-1.2,1.2);
 return true;
}
void FS47ShadowManTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("ShadowManTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>420){Finish(false,TEXT("bounded shadow man test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;const FS47ShadowMan& S=H.ShadowMan();
 {
  const FString P=FS47ShadowMan::PhaseName(S.Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: shadow man test phase %s at %.1f s, night %d %02d:%02d"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.));
  }
 }
 FVector2D Fig=S.Pos();
 const auto Lamp=[&](bool bOn){if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=bOn;}};
 const double Floorish=1.7; // the eye over the floor
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->Stop();
  // Five to one in the morning of the night (night N's midnight is N*86400 on the world clock).
  const double Target=Night*86400.+59*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 00:59"),Night)))return;
  H.DevShadowMan();
  Clock0=F.Clock();if(F.Attention)AttentionBefore=F.Attention->Score();
  UE_LOG(LogTemp,Display,TEXT("S47: shadow man test: night %d, path %s"),Night,*Path);
  Stage=1;At=Now;return;
 }
 if(Stage==1)
 {
  // In the street, looking up at the marquee: the forewarning from outside.
  if(!StandLocal(9,0,3.06,0,3.7)){if(Now-At>40)Finish(false,TEXT("could not stand in the street before the Plaza (is the cinema standing?)"));return;}
  Lamp(false);
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  if(S.Phase()!=FS47ShadowMan::EPhase::Omen){if(Now-At>40)Finish(false,TEXT("the forewarning did not start near the Plaza at 01:00"));return;}
  if(Now-At<3.2)return;
  if(!Check(S47TownRemodel::ShowForced(TEXT("cinema")),TEXT("the projector runs by itself in the shut house")))return;
  Shot(TEXT("01-marquee"));
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  // In the auditorium, at its back (the run path further in, with a runway), looking down the aisle at the screen.
  const double Sx=Path==TEXT("run")?-15.:-10.6;
  if(!StandLocal(Sx,0,-20.5,0,Floorish)){if(Now-At>40)Finish(false,TEXT("could not stand in the auditorium"));return;}
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  if(!S.Up()){if(Now-At>50)Finish(false,TEXT("he did not stand within 50 s of the player in the hall"));return;}
  if(S.Phase()!=FS47ShadowMan::EPhase::Watched){if(Now-At>60)Finish(false,TEXT("he stood but was not seen (the view's line to him?)"));return;}
  if(Now-At<0.5)return;
  // (the beam's cut over his coming: a moment's wait for the picture)
  Stage=5;At=Now;Pos0=Fig;
  double Px=M->Player->Pos.X,Pz=M->Player->Pos.Z;FVector R;H.ShadowRoot(R);
  FirstM=FVector2D::Distance(FVector2D(Px-R.X,R.Z-Pz),Fig);
  Check(FirstM>=3.5&&FirstM<=25.,FString::Printf(TEXT("he stands %.1f m from the player (3.5 to 25)"),FirstM));
  return;
 }
 if(Stage==5)
 {
  if(Now-At<2.2)return;
  Shot(TEXT("02-seen-far"));
  UE_LOG(LogTemp,Display,TEXT("S47: shadow man test: %s"),*H.PropWhere(TEXT("shade")));
  if(Stage==5&&!Check(S.Pos()==Pos0&&S.StepNow()==0,TEXT("looked at, he did not move")))return;
  if(!Check(F.HasFinding(FString::Printf(TEXT("shadow_man_d%d"),Night)),TEXT("seen, the record of him is kept")))return;
  Stage=Path==TEXT("run")?20:6;At=Now;return;
 }
 if(Stage==6)
 {
  // Look away from him (at the back wall) and wait for a row.
  const double Px=M->Player->Pos.X;FVector R;H.ShadowRoot(R);
  StandLocal(Px-R.X,0,-2,0,Floorish);
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  if(S.StepNow()<1){if(Now-At>8)Finish(false,TEXT("looked away from, he did not come a row nearer"));return;}
  Check(true,TEXT("looked away from for a moment, he is a row nearer"));
  Stage=8;At=Now;return;
 }
 if(Stage==8)
 {
  // Back to him: seen again, nearer.
  FVector R;H.ShadowRoot(R);const double Px=M->Player->Pos.X-R.X;
  StandLocal(Px,0,Fig.X,Fig.Y,1.3);
  Stage=9;At=Now;return;
 }
 if(Stage==9)
 {
  if(S.Phase()!=FS47ShadowMan::EPhase::Watched){if(Now-At>6)Finish(false,TEXT("turned back, he was not seen"));return;}
  if(Now-At<1.5)return;
  FVector R;H.ShadowRoot(R);
  SecondM=FVector2D::Distance(FVector2D(M->Player->Pos.X-R.X,R.Z-M->Player->Pos.Z),Fig);
  if(!Check(SecondM<FirstM-.5,FString::Printf(TEXT("nearer: %.1f m, first %.1f m"),SecondM,FirstM)))return;
  Shot(TEXT("03-nearer"));
  Stage=Path==TEXT("watch")?30:10;At=Now;return;
 }
 // ---- light ----
 if(Stage==10)
 {
  Lamp(true);
  FVector R;H.ShadowRoot(R);const double Px=M->Player->Pos.X-R.X;
  StandLocal(Px,0,Fig.X,Fig.Y,1.2);
  Stage=11;At=Now;return;
 }
 if(Stage==11)
 {
  if(S.Phase()==FS47ShadowMan::EPhase::Done){Stage=12;At=Now;return;}
  if(S.Phase()!=FS47ShadowMan::EPhase::Back){if(Now-At>8)Finish(false,TEXT("the lamp held on him did not make him step back"));return;}
  // Back: a moment in, then the picture of him going along the screen.
  if(!bShotRagged){bShotRagged=true;At=Now;return;}
  if(Now-At<1.0)return;
  Shot(TEXT("04-lamp-back"));
  Stage=12;At=Now;return;
 }
 if(Stage==12)
 {
  if(S.Phase()!=FS47ShadowMan::EPhase::Done){if(Now-At>20)Finish(false,TEXT("stepping back, he did not go"));return;}
  if(!Check(S.LightNight()==Night&&F.HasFinding(FString::Printf(TEXT("shadow_light_d%d"),Night)),TEXT("the lamp on him: kept as the night's record, and he is gone")))return;
  Stage=13;At=Now;return;
 }
 if(Stage==13)
 {
  if(Now-At<1.0)return;
  Shot(TEXT("05-empty"));
  Stage=90;At=Now;return;
 }
 // ---- watch ----
 if(Stage==30)
 {
  // Still and looking: the beam goes ragged, then the time goes.
  if(S.WatchedFor()>=FS47ShadowMan::WatchSeconds*.6&&!bShotRagged){bShotRagged=true;Shot(TEXT("04-ragged"));}
  if(F.Taken&&F.Taken->Busy()){Stage=31;At=Now;return;}
  if(Now-At>40)Finish(false,TEXT("watched and still, the time did not go within 40 s"));
  return;
 }
 if(Stage==31)
 {
  if(F.Taken&&F.Taken->Busy()){if(Now-At>90)Finish(false,TEXT("the taking did not end"));return;}
  const double LostMin=(F.Clock()-Clock0)/60.;
  if(!Check(LostMin>=44.&&S.LostNight()==Night&&F.HasFinding(FString::Printf(TEXT("shadow_lost_d%d"),Night)),FString::Printf(TEXT("the time went: %.0f minutes on the clock, the record kept"),LostMin)))return;
  if(!Check(F.Director&&F.Director->DangerTonight()==1,TEXT("the night's one danger is counted once")))return;
  Stage=32;At=Now;return;
 }
 if(Stage==32)
 {
  if(Now-At<2.0)return;
  Shot(TEXT("05-woke"));
  Stage=90;At=Now;return;
 }
 // ---- run ----
 if(Stage==20)
 {
  // Turned away and running along the aisle to the door at 4 m/s (stepped each frame): he follows only while unseen.
  FVector R;H.ShadowRoot(R);RunX=M->Player->Pos.X-R.X;Stage=21;At=Now;return;
 }
 if(Stage==21)
 {
  RunX+=4.*Dt;
  StandLocal(RunX,0,RunX+8,0,Floorish);
  if(S.Phase()==FS47ShadowMan::EPhase::Chase){Check(true,TEXT("running away from him, the chase begins"));Stage=22;At=Now;return;} // (the player stands, back to him, and he closes)
  if(RunX>-7.){Finish(false,TEXT("ran to the door and no chase began"));return;}
  return;
 }
 if(Stage==22)
 {
  // A second with the back to him (he closes unseen), then turn on him: he stops where he is.
  if(Now-At<.9)return;
  FVector R;H.ShadowRoot(R);const double Px=M->Player->Pos.X-R.X;
  StandLocal(Px,0,Fig.X,Fig.Y,1.3);Stage=23;At=Now;Pos0=Fig;return;
 }
 if(Stage==23)
 {
  if(Now-At<1.4)return;
  if(!Check(S.Phase()==FS47ShadowMan::EPhase::Chase&&(S.Pos()-Pos0).Size()<.2,TEXT("looked at in the middle of a chase, he stops where he is")))return;
  Shot(TEXT("04-chase-close"));
  FVector R;H.ShadowRoot(R);RunX=M->Player->Pos.X-R.X;Stage=24;At=Now;return;
 }
 if(Stage==24)
 {
  RunX+=4.*Dt;
  StandLocal(RunX,0,RunX+8,0,Floorish);
  if(S.Phase()==FS47ShadowMan::EPhase::Done){Stage=25;At=Now;return;}
  if(Now-At>12)Finish(false,TEXT("out of the door, the chase did not end"));
  return;
 }
 if(Stage==25)
 {
  if(Now-At<1.0)return;
  if(!Check(S.ChaseNight()==Night&&F.Director&&F.Director->DangerTonight()==1&&!(F.Taken&&F.Taken->Busy())&&F.HasFinding(FString::Printf(TEXT("shadow_chase_d%d"),Night)),TEXT("the chase is counted as the night's danger once, nobody taken, the record kept")))return;
  Shot(TEXT("05-out"));
  Stage=90;At=Now;return;
 }
 if(Stage==90)
 {
  if(Now-At<.8)return;
  if(!Check(Phases.Contains(TEXT("omen"))&&Phases.Contains(TEXT("standing"))&&Phases.Contains(TEXT("watched")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  if(Path==TEXT("light"))
  {
   const double After=F.Attention?F.Attention->Score():0.;
   if(!Check(H.DangersMet()==0&&!(F.Director&&F.Director->DangerTonight()>0)&&!(F.Taken&&F.Taken->Busy())&&After<=AttentionBefore+.5,TEXT("the lamp path counted nothing dangerous: no danger met, none counted tonight, nobody taken")))return;
  }
  Finish(true,FString::Printf(TEXT("the Shadow Man's forewarning, figure, row-by-row approach and the %s path checked"),*Path));
 }
}
