#include "S47RedHillTest.h"
#include "S47RedHill.h"
#include "S47Album.h"
#include "S47Attention.h"
#include "S47FieldCamera.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "UnrealClient.h"

// SCEN-REDHILL-20261122 (S47RedHillTest.h).
FS47RedHillTest::FS47RedHillTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47RedHillTest"));
 Place=TEXT("land:far_east");FParse::Value(FCommandLine::Get(),TEXT("S47RedHillPlace="),Place);
 if(Place!=TEXT("saucer_rock")&&Place!=TEXT("cairn"))Place=TEXT("land:far_east");
 int32 N=36;if(FParse::Value(FCommandLine::Get(),TEXT("S47RedHillNight="),N))Night=FMath::Clamp(N,FS47RedHill::FirstNight,FS47RedHill::LastNight);
 Path=TEXT("faint");FParse::Value(FCommandLine::Get(),TEXT("S47RedHillPath="),Path);
 if(Path!=TEXT("take"))Path=TEXT("faint");
}
bool FS47RedHillTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: red hill test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: red hill test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47RedHillTest::Note(const FString& Text)
{
 auto O=S47J::New();S47J::Set(O,TEXT("note"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 UE_LOG(LogTemp,Display,TEXT("S47: red hill test note: %s"),*Text);
}
void FS47RedHillTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: red hill test picture %s"),Name);
}
void FS47RedHillTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 UE_LOG(LogTemp,Display,TEXT("S47: red hill test %s: %s (stage %d)"),Good?TEXT("PASS"):TEXT("FAIL"),*Why,Stage);
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);S47J::Set(O,TEXT("stage"),Stage);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("place"),Place);S47J::Set(O,TEXT("path"),Path);S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings)S47J::Set(O,TEXT("state"),M->Freeform->Happenings->RedHill().Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night's 22:02, scenario M forced at its place (DevRedHill); the player placed on foot and turned by the test (SARO's yard, the foot, the stripe, the mist, down, then the mist or its middle again), the camera raised and an exposure made, the lamp switched and the counter held up by the test; pictures by the engine's screenshot request."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: placing and turning are scripted; Dale's word needs a carried set and is a note when unheard; the pictures and the photograph's claim are not judged by the test; s47.alien.InPlay 0 for the run."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
void FS47RedHillTest::Lamp(bool bOn)
{
 if(M&&M->Night&&M->Night->Flashlight){FS47Flashlight& L=*M->Night->Flashlight;L.bHave=true;L.bDrains=false;L.bOn=bOn;}
}
bool FS47RedHillTest::Me(double& X,double& Z) const
{
 return M&&M->Player&&M->Web&&S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z);
}
bool FS47RedHillTest::StandAt(double X,double Z,double LX,double LZ,double LY)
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
bool FS47RedHillTest::StandYard()
{
 if(!M||!M->Player||!M->Web||!M->World)return false;
 US47World& W=*M->World;
 if(W.bDriving)W.StopDriving();
 if(W.Area!=TEXT("saro")){W.Enter(TEXT("saro"));return false;}
 if(!M->Web->IsLoaded())return false;
 AS47Walker& P=*M->Player;
 P.bHeadMotion=false;P.Place(7,19,0);P.SettleOnFloor();
 return true;
}
void FS47RedHillTest::LookAt(const FVector& W)
{
 if(!M||!M->Player)return;
 AS47Walker& P=*M->Player;
 const FVector D=W-FVector(P.Pos.X,P.FloorY+P.Eye,P.Pos.Z);
 P.Yaw=FMath::Atan2(-D.X,-D.Z);P.Pitch=FMath::Clamp(FMath::Atan2(D.Y,FMath::Max(.5,FVector2D(D.X,D.Z).Size())),-1.3,1.3);
}
bool FS47RedHillTest::LookAtFigure()
{
 if(!M||!M->Freeform||!M->Freeform->Happenings)return false;
 FS47Happenings& H=*M->Freeform->Happenings;
 double X=0,Z=0;FVector W;
 if(!H.RedHillFigure(X,Z)||!H.DevWorldOf(X,Z,W))return false;
 LookAt(W+FVector(0,2.2,0));
 return true;
}
void FS47RedHillTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("RedHillTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>600){Finish(false,TEXT("bounded red hill test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;const FS47RedHill& R=H.RedHill();
 const double T=Now-At;
 {
  const FString P=FS47RedHill::PhaseName(R.Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: red hill test phase %s at %.1f s, night %d %02d:%02d"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.));
  }
 }
 const auto Key=[this](const TCHAR* What){return FString::Printf(TEXT("redhill_%s_d%d"),What,Night);};
 double Tx=0,Tz=0;const bool bTop=Stage>0&&H.RedHillTopAt(Tx,Tz);
 const FVector2D Top(Tx,Tz),Dir=FS47RedHill::StripeDir(F.Seed(),Top);
 const auto Down=[&](double Metres){return Top+Dir*Metres;};
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->Stop();
  if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.alien.InPlay")))V->Set(0,ECVF_SetByCode);
  // Two minutes past ten at night (night N's midnight is N*86400 on the world clock).
  const double Target=Night*86400.-2*3600.+2*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 22:02"),Night)))return;
  H.DevRedHill(Place,true);
  if(!Check(H.RedHillTopAt(Tx,Tz),TEXT("scenario M's place is in this world: ")+H.RedHillPlace()))return;
  if(M->FieldRadio)M->FieldRadio->TestOwn();
  H.DevGeiger(true,false);
  Lamp(false);
  if(F.Attention)AttentionBefore=F.Attention->Score();
  UE_LOG(LogTemp,Display,TEXT("S47: red hill test: night %d, place %s at %.0f %.0f, path %s"),Night,*Place,Tx,Tz,*Path);
  Stage=1;At=Now;return;
 }
 if(!bTop){Finish(false,TEXT("the place went missing"));return;}
 // ---- far: the red point from SARO's yard ----
 if(Stage==1)
 {
  if(!StandYard()){if(T>40)Finish(false,TEXT("could not stand in SARO's yard"));return;}
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  FVector FarW;
  if(!H.RedHillFarAt(FarW)){if(T>25)Finish(false,TEXT("no red point drawn for the player out of doors far from the top"));return;}
  LookAt(FarW);
  if(!F.HasFinding(Key(TEXT("far"))))
  {
   // The yard's own buildings may stand in the way: 200 m out toward the top, on the land, and look again.
   // (never so far out that the meeting itself begins: it stays AppearM and more from the top)
   const FVector2D Saro(31,-281);const double OutM=FMath::Min(200.,FVector2D::Distance(Saro,Top)-FS47RedHill::AppearM-80.);
   if(T>10&&!bFarOut&&OutM>20){bFarOut=true;Note(FString::Printf(TEXT("not seen from the yard within 10 s: %.0f m out from SARO toward the top"),OutM));}
   if(bFarOut){double Mx=0,Mz=0;const FVector2D Out=Saro+(Top-Saro).GetSafeNormal()*OutM;if(!Me(Mx,Mz)||FVector2D::Distance(FVector2D(Mx,Mz),Out)>3)StandAt(Out.X,Out.Y,Top.X,Top.Y,FS47RedHill::TopUpM);}
   if(T>30)Finish(false,TEXT("the red point on the ridge was not seen (in view, by its own light, nothing between)"));
   return;
  }
  if(FS47RedHill::PulseK(R.BeatPhase())<.6){if(T>40)Finish(false,TEXT("the red point never lit on its beat"));return;}
  Check(R.Phase()==FS47RedHill::EPhase::Far&&R.FarNight()==Night,FString::Printf(TEXT("the red point on the ridge, %.0f m off on the top's bearing, seen and kept as a record"),M->Player?FVector::Dist(FarW,M->Player->Pos):0.));
  Shot(TEXT("01-far-point"));
  if(F.HasFinding(Key(TEXT("word"))))Check(true,TEXT("Dale's word on the walkie: something red on the ridge"));
  else Note(TEXT("Dale's word not heard (no carried set in this run, or he was on the air)"));
  Stage=3;At=Now;return;
 }
 // ---- foot: 90 m down the stripe's line, looking up at the top ----
 if(Stage==3)
 {
  const FVector2D S=Down(90);
  if(!StandAt(S.X,S.Y,Top.X,Top.Y,2.4)){if(T>40)Finish(false,TEXT("could not stand at the foot of the slope"));return;}
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  if(!R.Up()){if(T>12)Finish(false,TEXT("90 m from the top, it was not there"));return;}
  LookAtFigure();
  if(!F.HasFinding(Key(TEXT("seen")))){if(T>14)Finish(false,TEXT("looked at from the foot, it was not seen (its own light, nothing between, or no body in this build?)"));return;}
  double Fx=0,Fz=0,Mx=0,Mz=0;H.RedHillFigure(Fx,Fz);Me(Mx,Mz);
  Check(true,FString::Printf(TEXT("it is there, going round the top, seen from %.0f m"),FVector2D::Distance(FVector2D(Fx,Fz),FVector2D(Mx,Mz))));
  UE_LOG(LogTemp,Display,TEXT("S47: red hill test: %s"),*H.PropWhere(TEXT("glimpse_flatwoods")));
  Shot(TEXT("02-from-the-foot"));
  if(M->FieldCamera){M->FieldCamera->bHave=true;M->FieldCamera->Raise(true);}
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  LookAtFigure();
  if(!M->FieldCamera){Finish(false,TEXT("no camera in this run"));return;}
  if(!F.HasFinding(Key(TEXT("shape")))){if(T>6)Finish(false,TEXT("through the finder from the foot, no outline was kept"));return;}
  Check(true,TEXT("choice: stop at the foot and photograph: the outline through the finder (SHAPE)"));
  M->FieldCamera->Sync();
  Shot(TEXT("03-finder-outline"));
  Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  if(T<.4)return;
  const int32 Before=F.Director?F.Director->PhotoClaims().Num():0;
  M->FieldCamera->Sync();
  const FS47AlbumShot Photo=M->Night&&M->Night->Album?M->Night->Album->Expose():FS47AlbumShot();
  M->FieldCamera->Raise(false);if(M->UI)M->UI->Viewfinder(false);
  Note(FString::Printf(TEXT("the exposure: %s, claims %d -> %d"),Photo.bUnavailable?TEXT("unavailable"):*Photo.Id,Before,F.Director?F.Director->PhotoClaims().Num():0));
  Stage=7;At=Now;return;
 }
 // ---- stripe: beside its fourth segment, the lamp on ----
 if(Stage==7)
 {
  const FVector2D Mid=FS47RedHill::StripeSegAt(F.Seed(),Top,3),Side(-Dir.Y,Dir.X);
  const FVector2D S=Mid+Side*3.;
  if(!StandAt(S.X,S.Y,Mid.X,Mid.Y,0)){if(T>30)Finish(false,TEXT("could not stand beside the stripe"));return;}
  Lamp(true);
  Stage=8;At=Now;return;
 }
 if(Stage==8)
 {
  if(!F.HasFinding(Key(TEXT("stripe")))){if(T>10)Finish(false,TEXT("beside the stripe with the lamp on, it was not found"));return;}
  Check(R.StripeNight()==Night,TEXT("the stripe of dead grass and dead insects up the slope, found in the lamp (GROUND)"));
  Shot(TEXT("04-stripe-in-the-lamp"));
  Stage=9;At=Now;return;
 }
 // ---- mist: 12 m from the top, the lamp on, the counter up ----
 if(Stage==9)
 {
  const FVector2D S=Down(12);
  if(!StandAt(S.X,S.Y,Top.X,Top.Y,2.4)){if(T>30)Finish(false,TEXT("could not stand in the mist"));return;}
  Lamp(true);H.DevGeiger(true,true);MaxColour=0;bShotLook=bShotSick=bAttnChecked=false;
  if(F.Attention)AttentionBefore=F.Attention->Score();
  Stage=10;At=Now;return;
 }
 if(Stage==10)
 {
  LookAtFigure();
  if(!bAttnChecked&&T>.4&&F.Attention){bAttnChecked=true;if(!Check(F.Attention->Score()>=AttentionBefore+1.4,FString::Printf(TEXT("into the mist draws their attention: %.1f -> %.1f"),AttentionBefore,F.Attention->Score())))return;}
  if(R.FaceK()>.9)MaxColour=FMath::Max(MaxColour,R.ColourGone());
  if(!bShotLook&&R.FaceK()>.95&&R.ColourGone()>.6){bShotLook=true;Shot(TEXT("05-it-looks-the-colour-goes"));}
  if(!bShotSick&&R.Dose()>=18.){bShotSick=true;Shot(TEXT("06-sick-in-the-mist"));}
  const bool bLampK=F.HasFinding(Key(TEXT("lamp"))),bGm=F.HasFinding(Key(TEXT("geiger"))),bFog=F.HasFinding(Key(TEXT("seen")));
  if(R.Warning()){Finish(false,TEXT("the warning came before the test walked down (over 38 s in the mist)"));return;}
  if(!(bLampK&&bGm&&bShotLook&&bShotSick&&bFog))
  {
   if(R.Dose()>=33.)Finish(false,FString::Printf(TEXT("33 s in the mist and still missing: %s%s%s%s"),bLampK?TEXT(""):TEXT("the lamp's sag (LAMP) "),bGm?TEXT(""):TEXT("the counter (GEIGER) "),bShotLook?TEXT(""):TEXT("its look taking the colour "),bShotSick?TEXT(""):TEXT("the sickness")));
   return;
  }
  Check(true,TEXT("choice: go on up into the mist with the lamp: it sags, only the red light is left (LAMP)"));
  Check(true,FString::Printf(TEXT("choice: the counter held up near the top: it climbs (GEIGER, %.2f)"),H.GeigerReading()));
  Check(MaxColour>.6,FString::Printf(TEXT("it stops, turns its collar and its light to the player, and the colour goes out of the picture (%.2f)"),MaxColour));
  H.DevGeiger(true,false);
  Stage=11;At=Now;return;
 }
 // ---- down: out of the mist before the warning ----
 if(Stage==11)
 {
  const FVector2D S=Down(85),Away=Down(170);
  SickAtLeave=R.Dose();
  if(!StandAt(S.X,S.Y,Away.X,Away.Y,1.6)){if(T>30)Finish(false,TEXT("could not walk down out of the mist"));return;}
  Lamp(false);
  Stage=12;At=Now;return;
 }
 if(Stage==12)
 {
  if(R.Warning()||F.HasFinding(Key(TEXT("faint")))){Finish(false,TEXT("down out of the mist, the warning or the faint came all the same"));return;}
  if(R.Dose()>0){if(T>30)Finish(false,FString::Printf(TEXT("out of the mist the sickness did not pass (%.1f of %.1f s left)"),R.Dose(),SickAtLeave));return;}
  if(!Check(R.Up()&&R.FaintNight()==0&&SickAtLeave>15.,FString::Printf(TEXT("choice: go down: the mist does not follow, the sickness passes (%.0f s of it gone in %.0f s), nothing counted"),SickAtLeave,T)))return;
  Stage=13;At=Now;return;
 }
 if(Stage==13)
 {
  if(T<1.5)return;
  Shot(TEXT("07-down-out-of-it"));
  Stage=Path==TEXT("take")?30:20;At=Now;return;
 }
 // ---- faint: back in the mist and still ----
 if(Stage==20)
 {
  const FVector2D S=Down(12);
  if(!StandAt(S.X,S.Y,Top.X,Top.Y,2.4)){if(T>30)Finish(false,TEXT("could not stand in the mist again"));return;}
  DangerBefore=F.Director?F.Director->DangerTonight():0;
  Stage=21;At=Now;return;
 }
 if(Stage==21)
 {
  LookAtFigure();
  if(!(R.Warning()&&R.WarnKind()==1)){if(T>48)Finish(false,TEXT("48 s in the mist and no warning of the sickness"));return;}
  Check(R.Dose()>=FS47RedHill::FaintSeconds-FS47RedHill::WarnSeconds-.3,FString::Printf(TEXT("the warning 1.5 s before: the light holds, a low tone (%.1f s in the mist)"),R.Dose()));
  Shot(TEXT("08-the-warning"));
  ClockMark=F.Clock();
  Stage=22;At=Now;return;
 }
 if(Stage==22)
 {
  if(!F.HasFinding(Key(TEXT("faint")))){if(T>14)Finish(false,TEXT("after the warning they did not go down"));return;}
  const double Lost=(F.Clock()-ClockMark)/60.;
  if(!Check(Lost>=FS47RedHill::FaintMinMinutes-1.&&Lost<=FS47RedHill::FaintMaxMinutes+12.&&R.FaintNight()==Night&&R.Phase()==FS47RedHill::EPhase::Done,FString::Printf(TEXT("choice: stay up in the mist: down, %.0f minutes gone, the record kept, nothing more tonight"),Lost)))return;
  if(!Check(F.Director&&F.Director->DangerTonight()==DangerBefore+1&&!(F.Taken&&F.Taken->Busy()),TEXT("the faint is the night's dangerous meeting, counted once, nobody taken")))return;
  Stage=23;At=Now;return;
 }
 if(Stage==23)
 {
  if(T<5.5)return;
  if(!Check(!(M->UI&&M->UI->Faded()),TEXT("the picture comes back where they fell")))return;
  Shot(TEXT("09-came-round"));
  Stage=90;At=Now;return;
 }
 // ---- take: in the middle ----
 if(Stage==30)
 {
  const FVector2D S=Down(3.5),Past=Down(-20); // (inside the middle, clear of a rock or a cairn at the top itself)
  if(!StandAt(S.X,S.Y,Past.X,Past.Y,2.)){if(T>30)Finish(false,TEXT("could not stand in the middle of the mist"));return;}
  DangerBefore=F.Director?F.Director->DangerTonight():0;
  Stage=31;At=Now;return;
 }
 if(Stage==31)
 {
  LookAtFigure();
  if(!(R.Warning()&&R.WarnKind()==2)){if(T>15)Finish(false,TEXT("15 s in the middle and no warning"));return;}
  Check(T>=FS47RedHill::CoreSeconds-1.,FString::Printf(TEXT("in the middle the warning after %.1f s: it stops and faces the player, the light holds"),T));
  Shot(TEXT("08-the-middle-warning"));
  ClockMark=F.Clock();
  Stage=32;At=Now;return;
 }
 if(Stage==32)
 {
  if(!(F.Taken&&F.Taken->Busy())){if(T>6)Finish(false,TEXT("after the middle's warning nobody was taken (the gate, or the night's danger?)"));return;}
  Check(R.TakenNight()==Night,TEXT("choice: stand in the middle of the mist: taken through the shared gate (FS47Taken::TakeNow, Ridge)"));
  Stage=33;At=Now;return;
 }
 if(Stage==33)
 {
  if(F.Taken&&F.Taken->Busy()){if(T>150)Finish(false,TEXT("the taking did not end"));return;}
  const double Lost=(F.Clock()-ClockMark)/60.;
  if(!Check(Lost>=89.&&Lost<=165.,FString::Printf(TEXT("an hour and a half to two and a half gone: %.0f minutes"),Lost)))return;
  if(!Check(F.Director&&F.Director->DangerTonight()>=DangerBefore+1,TEXT("the taking is the night's dangerous meeting")))return;
  Stage=34;At=Now;return;
 }
 if(Stage==34)
 {
  if(T<2.)return;
  Shot(TEXT("09-came-round"));
  Stage=90;At=Now;return;
 }
 if(Stage==90)
 {
  if(T<.8)return;
  if(!Check(Phases.Contains(TEXT("far"))&&Phases.Contains(TEXT("up"))&&Phases.Contains(TEXT("done")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  Finish(true,FString::Printf(TEXT("scenario M: the far point, the foot and its outline, the stripe, the mist's lamp, counter and look, going down, and the %s path checked"),*Path));
 }
}
