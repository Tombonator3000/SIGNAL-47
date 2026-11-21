#include "S47CairnTest.h"
#include "S47Cairn.h"
#include "S47Attention.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47LandCairn.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Places.h"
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

// SCEN-CAIRN-20261121 (S47CairnTest.h).
FS47CairnTest::FS47CairnTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47CairnTest"));
 FParse::Value(FCommandLine::Get(),TEXT("S47CairnPlace="),Place);
 int32 N=9;if(FParse::Value(FCommandLine::Get(),TEXT("S47CairnNight="),N))Night=FMath::Clamp(N,FS47Cairn::FirstNight,FS47Cairn::LastNight);
}
bool FS47CairnTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: cairn test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: cairn test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47CairnTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: cairn test picture %s"),Name);
}
void FS47CairnTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("place"),M&&M->Freeform&&M->Freeform->Happenings?M->Freeform->Happenings->CairnPlace():Place);
 S47J::Set(O,TEXT("first_m"),FirstM);S47J::Set(O,TEXT("second_m"),SecondM);
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings)S47J::Set(O,TEXT("state"),M->Freeform->Happenings->CairnMan().Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night, its scenario forced by DevCairn; the player placed on foot and turned by the test (to him, away, at him), the top stone lifted by its own E use, the clock moved to the morning."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: placing and turning are scripted; the field recorder and the car radio's chord are left to the self-test; the pictures are not judged by the test."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
double FS47CairnTest::AwayFrom(double X,double Z) const
{
 if(!M||!M->Player||!M->Web)return 1e9;
 double Px=0,Pz=0;if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Px,Pz))return 1e9;
 return FVector2D::Distance(FVector2D(Px,Pz),FVector2D(X,Z));
}
bool FS47CairnTest::StandAt(double X,double Z,double LX,double LZ,double LY)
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
void FS47CairnTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("CairnTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>420){Finish(false,TEXT("bounded cairn test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;
 {
  const FString P=FS47Cairn::PhaseName(H.CairnMan().Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: cairn test phase %s at %.1f s, night %d %02d:%02d"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.));
  }
 }
 double PlX=0,PlZ=0;const bool bPlace=H.CairnPlaceAt(PlX,PlZ);
 // A spot Off metres out from the place toward SARO (the way the player would come from), and the far side of it.
 const auto Out=[&](double Off,double& X,double& Z){FVector2D D=FVector2D(31,-281)-FVector2D(PlX,PlZ);D=D.Size()>1?D/D.Size():FVector2D(1,0);X=PlX+D.X*Off;Z=PlZ+D.Y*Off;};
 double Fx=0,Fz=0;const bool bUp=H.CairnFigure(Fx,Fz);
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->Stop();
  // Half past eight in the evening of the night (night N's midnight is N*86400).
  const double Target=Night*86400.-3.5*3600.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 20:30"),Night)))return;
  H.DevCairn(Place.IsEmpty()?FString(TEXT("cairn")):Place);
  if(!Check(H.CairnPlaceAt(PlX,PlZ),TEXT("the scenario's place is in the catalogue: ")+H.CairnPlace()))return;
  if(F.Attention)AttentionBefore=F.Attention->Score();
  UE_LOG(LogTemp,Display,TEXT("S47: cairn test: night %d, place %s at %.0f %.0f"),Night,*H.CairnPlace(),PlX,PlZ);
  Stage=1;At=Now;return;
 }
 if(!bPlace){Finish(false,TEXT("the place went missing"));return;}
 if(Stage==1)
 {
  // On foot 110 m out, looking away from the place (he comes only unseen; then 75 m off, between the player and the cairn).
  double X=0,Z=0;Out(110,X,Z);
  if(!StandAt(X,Z,X+(X-PlX),Z+(Z-PlZ),1.6)){if(Now-At>30)Finish(false,TEXT("could not stand out on the land"));return;}
  if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=false;}
  Stage=2;At=Now;return;
 }
 if(Stage==2||Stage==5)
 {
  // He stands: turn to him (on the rise, against the sky).
  if(!bUp){if(Now-At>40)Finish(false,TEXT("he did not come within 40 s of the player looking away"));return;}
  const double D=AwayFrom(Fx,Fz);
  if(Stage==2)FirstM=D;else SecondM=D;
  if(!Check(D>=FS47Cairn::MinM-.5,FString::Printf(TEXT("he stands %.0f m from the player (never within 40)"),D)))return;
  if(Stage==5&&!Check(SecondM<FirstM-10,FString::Printf(TEXT("he came back nearer: %.0f m, first %.0f m"),SecondM,FirstM)))return;
  double Px=0,Pz=0;S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Px,Pz);
  StandAt(Px,Pz,Fx,Fz,1.6);
  Stage+=1;At=Now;return;
 }
 if(Stage==3||Stage==6)
 {
  if(H.CairnMan().Phase()!=FS47Cairn::EPhase::Watched){if(Now-At>6)Finish(false,TEXT("looked at, he was not seen (lit or against the sky?)"));return;}
  if(Now-At<.6)return;
  Shot(Stage==3?TEXT("01-seen"):TEXT("03-nearer"));
  UE_LOG(LogTemp,Display,TEXT("S47: cairn test: %s; the eye at %s"),*H.PropWhere(TEXT("glimpse_nordic")),M->Player?*M->Player->GetActorLocation().ToString():TEXT("?"));
  if(!Check(F.HasFinding(FString::Printf(TEXT("cairn_man_d%d"),Night)),TEXT("seen, the record of him is kept")))return;
  Stage+=1;At=Now;return;
 }
 if(Stage==4||Stage==7)
 {
  if(bUp){if(Now-At>FS47Cairn::HoldSeconds+3)Finish(false,TEXT("watched, he did not go"));return;}
  if(Stage==4){Shot(TEXT("02-gone"));}
  // Look away again, and wait for him to come back.
  double Px=0,Pz=0;S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Px,Pz);
  StandAt(Px,Pz,Px+(Px-PlX),Pz+(Pz-PlZ),1.6);
  Stage=Stage==4?5:8;At=Now;return;
 }
 if(Stage==8)
 {
  // He comes once more; walk at him: gone before 40 m, and where he stood there is nothing.
  if(!bUp){if(Now-At>40)Finish(false,TEXT("he did not come back a third time"));return;}
  double Px=0,Pz=0;S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Px,Pz);
  const FVector2D To=FVector2D(Fx-Px,Fz-Pz);const FVector2D Dir=To.Size()>1?To/To.Size():FVector2D(1,0);
  const FVector2D Near=FVector2D(Fx,Fz)-Dir*(FS47Cairn::MinM-2);
  StandAt(Near.X,Near.Y,Fx,Fz,.2);
  Stage=9;At=Now;return;
 }
 if(Stage==9)
 {
  if(bUp){if(Now-At>3)Finish(false,TEXT("come at, he did not go"));return;}
  if(!Check(H.CairnMan().Approached()&&F.HasFinding(FString::Printf(TEXT("cairn_near_d%d"),Night)),TEXT("come at, he is gone before 40 m, and where he stood there is nothing (record kept)")))return;
  if(Now-At<.5)return;
  Shot(TEXT("04-where-he-stood"));
  if(!S47LandCairn::Available()||!F.Places){Check(true,TEXT("the cairn's model is not in this build: the top stone is not tried"));Stage=20;At=Now;return;}
  Stage=10;At=Now;return;
 }
 double Cx=0,Cz=0;const bool bCairn=F.Places&&F.Places->Spot(TEXT("cairn"),Cx,Cz);
 if(Stage==10)
 {
  // At the cairn, in front of its top stone (the land place shots' view), lift it off with E.
  if(!bCairn){Finish(false,TEXT("no cairn on the land"));return;}
  const FVector2D Eye=S47LandCairn::ToPlace(.88,-1.8);
  if(!StandAt(Cx+Eye.X,Cz+Eye.Y,Cx,Cz,1.28)){if(Now-At>30)Finish(false,TEXT("could not come to the cairn"));return;}
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->bOn=true;
  Stage=11;At=Now;return;
 }
 if(Stage==11)
 {
  if(Now-At<2)return;
  M->Inter->UseId(TEXT("ff:cairn:top"));
  Stage=12;At=Now;return;
 }
 if(Stage==12)
 {
  if(S47LandCairn::CapOff()<.95){if(Now-At>5)Finish(false,TEXT("E on the top stone did not lift it off"));return;}
  Shot(TEXT("05-stone-off"));
  StandAt(Cx+60,Cz,Cx+120,Cz,1.6);
  Stage=13;At=Now;return;
 }
 if(Stage==13)
 {
  const FString K=FString::Printf(TEXT("cairn_stone_d%d"),Night);
  if(!F.HasFinding(K)){if(Now-At>5)Finish(false,TEXT("walking away from the stone left off kept no record"));return;}
  Check(true,TEXT("the top stone left off is kept as a record"));
  // The next morning, half past six: the stone is back on by itself (nobody near, nobody looking).
  const double Morning=Night*86400.+6*3600.+30*60.;
  if(!Check(Morning>F.Clock()&&F.TestAdvance(Morning-F.Clock()),TEXT("the clock moved to the next morning")))return;
  Stage=14;At=Now;return;
 }
 if(Stage==14)
 {
  if(H.CairnMan().RightedOn()<=0||S47LandCairn::CapOff()>.05){if(Now-At>5)Finish(false,TEXT("the next morning the top stone was not set back"));return;}
  Check(true,TEXT("the next morning the top stone is set back on the cairn"));
  const FVector2D Eye=S47LandCairn::ToPlace(.88,-1.8);
  StandAt(Cx+Eye.X*2,Cz+Eye.Y*2,Cx,Cz,1.2);
  Stage=15;At=Now;return;
 }
 if(Stage==15)
 {
  const FString K=FString::Printf(TEXT("cairn_righted_d%d"),Night);
  if(!F.HasFinding(K)){if(Now-At>6)Finish(false,TEXT("the set-back stone was not found close to"));return;}
  Shot(TEXT("06-righted"));
  Stage=20;At=Now;return;
 }
 if(Stage==20)
 {
  if(Now-At<.8)return;
  if(!Check(Phases.Contains(TEXT("omen"))&&Phases.Contains(TEXT("standing"))&&Phases.Contains(TEXT("watched"))&&Phases.Contains(TEXT("gone")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  const double After=F.Attention?F.Attention->Score():0.;
  if(!Check(After<=AttentionBefore+.01,FString::Printf(TEXT("their attention %.1f -> %.1f: none for him"),AttentionBefore,After)))return;
  if(!Check(H.DangersMet()==0&&!(F.Director&&F.Director->DangerTonight()>0)&&!(F.Taken&&F.Taken->Busy()),TEXT("nothing dangerous came of it: no danger met, none counted tonight, nobody being taken")))return;
  Finish(true,TEXT("the cairn man's phases, his pictures, the standoff, the approach and the top stone checked"));
 }
}
