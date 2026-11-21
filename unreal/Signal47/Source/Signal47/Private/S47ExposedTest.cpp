#include "S47ExposedTest.h"
#include "S47Exposed.h"
#include "S47Attention.h"
#include "S47Flashlight.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "UnrealClient.h"

// SCEN-CE5-20261121 (S47ExposedTest.h).
FS47ExposedTest::FS47ExposedTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47ExposedTest"));
 Place=TEXT("array");FParse::Value(FCommandLine::Get(),TEXT("S47ExposedPlace="),Place);
 int32 N=16;if(FParse::Value(FCommandLine::Get(),TEXT("S47ExposedNight="),N))Night=FMath::Clamp(N,FS47Ce5Lights::FirstNight,FS47Ce5Lights::LastNight);
}
bool FS47ExposedTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: exposed test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: exposed test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47ExposedTest::Shot(const FString& Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(Name+TEXT(".png")),true,false);
 Pictures.Add(Name);++Shots;
 UE_LOG(LogTemp,Display,TEXT("S47: exposed test picture %s"),*Name);
}
void FS47ExposedTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("place"),Place);S47J::Set(O,TEXT("stage"),Stage);
 S47J::Set(O,TEXT("steps"),FString::Join(Steps,TEXT(" > ")));S47J::Set(O,TEXT("pictures"),FString::Join(Pictures,TEXT(", ")));
 O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings){S47J::Set(O,TEXT("exposed"),M->Freeform->Happenings->Exposed().Save());S47J::Set(O,TEXT("ce5"),M->Freeform->Happenings->Ce5().Save());}
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night, scenario H forced at its place (DevCe5); the player placed on foot and turned by the test; the flashlight switched on and off three times by the test; the clock stepped to each step's window; pictures while each step is drawn and lit."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: placing, turning and the lamp are scripted; s47.alien.InPlay 0 for the run; the pictures are not judged by the test."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47ExposedTest::RoadOf(const FVector& W,double& X,double& Z) const
{
 return M&&M->Web&&S47OpenLand::RoadOf(M->Web->Area(),W.X,W.Z,X,Z);
}
bool FS47ExposedTest::Me(double& X,double& Z) const{return M&&M->Player&&RoadOf(M->Player->Pos,X,Z);}
bool FS47ExposedTest::StandAt(double X,double Z,double LX,double LZ,double LY)
{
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
bool FS47ExposedTest::LookAtWorld(const FVector& W,double Up)
{
 double X=0,Z=0,LX=0,LZ=0;
 if(!Me(X,Z)||!RoadOf(W,LX,LZ))return false;
 if(!StandAt(X,Z,LX,LZ,0))return false;
 AS47Walker& P=*M->Player;
 const double Dist=FVector2D::Distance(FVector2D(W.X,W.Z),FVector2D(P.Pos.X,P.Pos.Z));
 P.Pitch=FMath::Clamp(FMath::Atan2(W.Y+Up-(P.FloorY+P.Eye),FMath::Max(.5,Dist)),-1.3,1.3);
 return true;
}
bool FS47ExposedTest::ClockTo(double H)
{
 auto& F=*M->Freeform;
 const double Target=Night*86400.+(H-24.)*3600.;
 if(Target<=F.Clock())return true;
 return F.TestAdvance(Target-F.Clock());
}
void FS47ExposedTest::Lamp(bool bOn)
{
 if(M&&M->Night&&M->Night->Flashlight){FS47Flashlight& L=*M->Night->Flashlight;L.bHave=true;L.bDrains=false;L.bOn=bOn;}
}
void FS47ExposedTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("ExposedTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>720){Finish(false,TEXT("bounded exposed test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;
 const FS47Exposed& X=H.Exposed();
 // Keep the lamp's cell whole (a sabotage on the lamp is real on such a night, but not this test's subject).
 if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->bDrains=false;
 double PlX=0,PlZ=0;const bool bPlace=H.Ce5PlaceAt(PlX,PlZ);
 const double T=Now-At;
 // Each step of the ladder, as the test walks it: where to stand before its window opens, its picture, what ends it.
 const auto StepDone=[&](int32 S){return X.IsDone(S);};
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->Stop();
  if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.alien.InPlay")))V->Set(0,ECVF_SetByCode);
  if(!Check(ClockTo(22.33)&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 22:20"),Night)))return;
  H.DevCe5(Place);
  if(!Check(H.Ce5PlaceAt(PlX,PlZ),TEXT("scenario H's place is in the catalogue: ")+H.Ce5Place()))return;
  Lamp(false);
  if(F.Attention)AttentionBefore=F.Attention->Score();
  Stage=1;At=Now;return;
 }
 if(!bPlace){Finish(false,TEXT("the place went missing"));return;}
 if(Stage==1)
 {
  // On foot 28 m out from the place, away from SARO's middle, looking at the place.
  FVector2D D=FVector2D(PlX,PlZ)-FVector2D(31,-281);D=D.Size()>1?D/D.Size():FVector2D(0,-1);
  const double Sx=PlX+D.X*28,Sz=PlZ+D.Y*28;
  if(!StandAt(Sx,Sz,PlX,PlZ,1.4)){if(T>30)Finish(false,TEXT("could not stand near the place"));return;}
  Stage=2;At=Now;return;
 }
 double Fx=0,Fz=0;const bool bUp=H.Ce5Figure(Fx,Fz);
 if(Stage==2)
 {
  if(!bUp){if(T>40)Finish(false,TEXT("the one who shines did not stand within 40 s"));return;}
  double Mx=0,Mz=0;Me(Mx,Mz);
  Check(true,FString::Printf(TEXT("it stands %.0f m from the player"),FVector2D::Distance(FVector2D(Mx,Mz),FVector2D(Fx,Fz))));
  StandAt(Mx,Mz,Fx,Fz,1.5);
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  if(H.Ce5().Seen()<=0){if(T>8)Finish(false,TEXT("looked at, it was not seen (its own light?)"));return;}
  if(T<1.5)return;
  Shot(TEXT("01-ce5-stands-in-its-light"));Steps.Add(TEXT("ce5 seen"));
  Stage=4;At=Now;Flash=0;FlashAt=Now+.6;return;
 }
 if(Stage==4)
 {
  // The lamp on and off three times, .3 s each, while it is looked at.
  if(Now<FlashAt)return;
  if(Flash<6){Lamp(Flash%2==0);++Flash;FlashAt=Now+.3;return;}
  Lamp(false);Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  if(X.Night()!=Night){if(T>6)Finish(false,TEXT("three flashes at it: the night did not become exposed"));return;}
  if(T<2.6)return; // its lights blink the three back in the first seconds after the pattern ends
  Shot(TEXT("02-ce5-answered-nearer"));Steps.Add(TEXT("answered"));
  if(!Check(F.HasFinding(S47CloseEncounter::LightsKey(Night)),TEXT("the answer is the night's CE-5 record (lights_back)")))return;
  if(!Check(F.HasFinding(FString::Printf(TEXT("exposed_d%d"),Night)),TEXT("the notebook's page of the exposed night is kept")))return;
  if(!Check(!F.Attention||F.Attention->Score()>=FS47Exposed::AttentionFloor-.01,FString::Printf(TEXT("their attention %.0f -> %.0f, held at 50 or more"),AttentionBefore,F.Attention?F.Attention->Score():0.)))return;
  if(!Check(X.Pattern()==3&&H.ExposedNow(),TEXT("exposed with the pattern of three until dawn")))return;
  if(!Check(!(F.Taken&&F.Taken->Busy()),TEXT("answering took nobody")))return;
  Stage=6;At=Now;return;
 }
 FVector W=FVector::ZeroVector;const bool bShown=H.ExposedShownAt(W);
 if(Stage==6)
 {
  // 1 echo: drawn at once; stand outside 9 m from it, looking at it, the lamp off.
  if(H.ExposedShown()!=1){if(StepDone(1)){Finish(false,TEXT("step 1 was over before it could be seen"));return;}if(T>8)Finish(false,TEXT("step 1 was not drawn"));return;}
  FVector Me3=M->Player->Pos;FVector Dir=Me3-W;Dir.Y=0;Dir=Dir.SizeSquared()>1?Dir.GetSafeNormal():FVector(0,0,-1);
  double SX=0,SZ=0,LX=0,LZ=0;
  if(!RoadOf(W+Dir*9.,SX,SZ)||!RoadOf(W,LX,LZ)){Finish(false,TEXT("no ground near step 1"));return;}
  StandAt(SX,SZ,LX,LZ,0);LookAtWorld(W,0);
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  if(T<.6)return;
  if(!H.ExposedLit()){if(StepDone(1)||T>14)Finish(false,TEXT("step 1's light never lit while looked at"));return;}
  Shot(TEXT("03-step1-control-room-light"));Steps.Add(TEXT("1 echo"));
  Stage=8;At=Now;return;
 }
 if(Stage==8)
 {
  if(!StepDone(1)){if(T>20)Finish(false,TEXT("step 1 did not end"));return;}
  // Approach the pickup from the open side of the yard. The previous position was by
  // the control-room window, so using it to pick a side could put the walker back indoors.
  const FS47Truck* Truck=M->World->TruckHere();
  double TruckX=0,TruckZ=0,StandX=0,StandZ=0;
  if(!Check(Truck&&RoadOf(Truck->Position,TruckX,TruckZ),TEXT("step 2: the pickup is on the map")))return;
  bool bOutdoor=false;
  for(const auto& Offset:{FVector(13,0,0),FVector(0,0,13),FVector(10,0,10)})
  {
   if(!RoadOf(Truck->Position+Offset,StandX,StandZ)||!StandAt(StandX,StandZ,TruckX,TruckZ,.9))continue;
   if(!FS47FieldRadio::InSaroBuilding(M)&&!(F.Taken&&F.Taken->Indoors())){bOutdoor=true;break;}
  }
  if(!Check(bOutdoor,TEXT("step 2: outdoors beside the pickup, facing its lights")))return;
  Check(true,TEXT("step 1: the light blinked the pattern back and is kept"));
  Lamp(true);
  double From=0,Until=0;X.Window(2,From,Until);
  if(!Check(ClockTo(From+1./60.),TEXT("the clock to step 2's window")))return;
  Stage=9;At=Now;return;
 }
 if(Stage==9)
 {
  if(H.ExposedShown()!=2||!H.ExposedLit()||H.ExposedShownFor()<1.6){if(T>25)Finish(false,TEXT("step 2 was not drawn lit"));return;}
  Shot(TEXT("04-step2-headlights-and-cattle"));Steps.Add(TEXT("2 lights"));
  Stage=10;At=Now;return;
 }
 if(Stage==10)
 {
  if(!StepDone(2)){if(T>25)Finish(false,TEXT("step 2 did not end"));return;}
  // 3 beam: out on the open ground, the lamp on, looking level.
  double Mx=0,Mz=0;Me(Mx,Mz);
  FVector2D D=FVector2D(PlX,PlZ)-FVector2D(31,-281);D=D.Size()>1?D/D.Size():FVector2D(0,-1);
  const double Sx=PlX+D.X*20,Sz=PlZ+D.Y*20;
  StandAt(Sx,Sz,Sx+D.X*30,Sz+D.Y*30,1.4);
  double From=0,Until=0;X.Window(3,From,Until);
  if(!Check(ClockTo(From+1./60.),TEXT("the clock to step 3's window")))return;
  Stage=11;At=Now;return;
 }
 if(Stage==11||Stage==13)
 {
  if(H.ExposedShown()!=3||!bShown||!H.ExposedLit()||H.ExposedShownFor()<.8){if(T>25)Finish(false,TEXT("step 3's figure did not come"));return;}
  Shot(Stage==11?TEXT("05-step3-figure-at-beam-edge"):TEXT("06-step3-nearer"));Steps.Add(Stage==11?TEXT("3 beam"):TEXT("3 nearer"));
  Stage+=1;At=Now;return;
 }
 if(Stage==12||Stage==14)
 {
  if(T<.5)return;
  if(H.ExposedLit()&&bShown&&T<3.){LookAtWorld(W,1.4);return;} // swing the lamp onto the figure while it is there
  if(Stage==12)
  {
   if(!H.ExposedLit()&&!StepDone(3)){Stage=13;At=Now;return;}
   if(T>8)Finish(false,TEXT("step 3's first figure did not go when lit"));
   return;
  }
  if(!StepDone(3)){if(T>10)Finish(false,TEXT("step 3 did not end with the lamp on it"));return;}
  Check(true,TEXT("step 3: at the beam's edge, gone in the lamp, nearer the next time"));
  // 4 prints: standing still, the lamp on the ground ahead.
  double Mx=0,Mz=0;Me(Mx,Mz);
  FVector2D D=FVector2D(PlX,PlZ)-FVector2D(31,-281);D=D.Size()>1?D/D.Size():FVector2D(0,-1);
  StandAt(Mx,Mz,Mx+D.X*3.2,Mz+D.Y*3.2,0);
  double From=0,Until=0;X.Window(4,From,Until);
  if(!Check(ClockTo(From+1./60.),TEXT("the clock to step 4's window")))return;
  Stage=15;At=Now;return;
 }
 if(Stage==15)
 {
  if(H.ExposedShown()!=4||H.ExposedShownFor()<22*.32+.4){if(T>30)Finish(false,TEXT("step 4's prints did not come"));return;}
  Shot(TEXT("07-step4-prints-round-the-player"));Steps.Add(TEXT("4 prints"));
  Stage=16;At=Now;return;
 }
 if(Stage==16)
 {
  if(!StepDone(4)){if(T>10)Finish(false,TEXT("step 4 did not end"));return;}
  Check(X.bStood,TEXT("step 4: where the player stood is kept for the morning"));
  // 5 roof: in the yard north of the control room, the lamp off, looking up at its roof corner.
  Lamp(false);
  const FVector Roof(5.3,3.6,-3.9);
  double SX=0,SZ=0,LX=0,LZ=0;
  if(M->Web->Area()==TEXT("saro")&&RoadOf(FVector(5.3,0,-16.5),SX,SZ)&&RoadOf(Roof,LX,LZ))StandAt(SX,SZ,LX,LZ,0);
  LookAtWorld(Roof,1.);
  double From=0,Until=0;X.Window(5,From,Until);
  if(!Check(ClockTo(From+1./60.),TEXT("the clock to step 5's window")))return;
  Stage=17;At=Now;return;
 }
 if(Stage==17)
 {
  if(H.ExposedShown()!=5||!bShown||H.ExposedShownFor()<1.){if(T>25)Finish(false,TEXT("step 5's figure did not come"));return;}
  LookAtWorld(W,1.);
  if(T<.4)return;
  Shot(TEXT("08-step5-figure-on-the-roof"));Steps.Add(TEXT("5 roof"));
  Stage=18;At=Now;return;
 }
 if(Stage==18)
 {
  if(T<.6)return;
  if(T<.7){Lamp(true);LookAtWorld(W,1.);return;}
  if(!StepDone(5)){if(T>12)Finish(false,TEXT("step 5 did not go in the lamp"));return;}
  Shot(TEXT("09-step5-gone-in-the-lamp"));
  Check(true,TEXT("step 5: on the roof against the stars, gone when lit"));
  // 6 peak: out on the open ground, the lamp on, level.
  FVector2D D=FVector2D(PlX,PlZ)-FVector2D(31,-281);D=D.Size()>1?D/D.Size():FVector2D(0,-1);
  const double Sx=PlX+D.X*24,Sz=PlZ+D.Y*24;
  StandAt(Sx,Sz,Sx+D.X*30,Sz+D.Y*30,1.4);
  if(!Check(F.Director==nullptr||F.Director->DangerTonight()==0,TEXT("before the peak nothing dangerous was counted tonight")))return;
  double From=0,Until=0;X.Window(6,From,Until);
  if(!Check(ClockTo(From+1./60.),TEXT("the clock to step 6's window")))return;
  Stage=19;At=Now;return;
 }
 if(Stage==19)
 {
  if(H.ExposedShown()!=6||!bShown||H.ExposedShownFor()<4.){if(T>30)Finish(false,TEXT("step 6's peak did not come"));return;}
  Shot(TEXT("10-step6-tall-one-turned-to-you"));Steps.Add(TEXT("6 peak"));
  if(!Check(!F.Attention||F.Attention->Score()>=FS47Exposed::AttentionFloor-.01,TEXT("at the peak their attention is still held at 50 or more")))return;
  if(!Check(!F.Director||F.Director->DangerTonight()==1,TEXT("the peak is counted as tonight's one dangerous meeting")))return;
  // Get away: 55 m back the way the player came.
  double Mx=0,Mz=0;Me(Mx,Mz);
  FVector2D D=FVector2D(PlX,PlZ)-FVector2D(31,-281);D=D.Size()>1?D/D.Size():FVector2D(0,-1);
  StandAt(Mx-D.X*55,Mz-D.Y*55,Mx-D.X*80,Mz-D.Y*80,1.4);
  Stage=20;At=Now;return;
 }
 if(Stage==20)
 {
  if(!StepDone(6)){if(T>15)Finish(false,TEXT("getting away did not end the peak"));return;}
  if(!Check(X.PeakEnd==1,FString::Printf(TEXT("the player got away from the peak (end %d)"),X.PeakEnd)))return;
  if(!Check(!(F.Taken&&F.Taken->Busy()),TEXT("nobody taken at the peak (got away)")))return;
  // 7 the morning: half past six, by the ring where the player stood.
  Lamp(false);
  if(!Check(ClockTo(30.5),TEXT("the clock to 06:30")))return;
  Stage=21;At=Now;return;
 }
 if(Stage==21)
 {
  if(T<1.)return;
  if(X.bStood)
  {
   FVector2D D=FVector2D(PlX,PlZ)-FVector2D(31,-281);D=D.Size()>1?D/D.Size():FVector2D(0,-1);
   StandAt(X.StoodX-D.X*6,X.StoodZ-D.Y*6,X.StoodX,X.StoodZ,0);
  }
  Stage=22;At=Now;return;
 }
 if(Stage==22)
 {
  if(H.ExposedShown()!=7||T<1.5){if(T>15)Finish(false,TEXT("the morning's traces were not drawn"));return;}
  Shot(TEXT("11-morning-ring-and-prints"));Steps.Add(TEXT("7 morning"));
  Stage=23;At=Now;return;
 }
 if(Stage==23)
 {
  if(T<.6)return;
  if(FS47Truck* Tr=M->World->TruckHere())
  {
   double TX=0,TZ=0,Mx=0,Mz=0;RoadOf(Tr->Position,TX,TZ);Me(Mx,Mz);
   FVector2D D=FVector2D(Mx-TX,Mz-TZ);D=D.Size()>1?D/D.Size():FVector2D(0,-1);
   StandAt(TX+D.X*9,TZ+D.Y*9,TX,TZ,0);
  }
  Stage=24;At=Now;return;
 }
 if(Stage==24)
 {
  if(T<1.2)return;
  Shot(TEXT("12-morning-prints-round-the-truck"));
  Stage=25;At=Now;return;
 }
 if(Stage==25)
 {
  if(!StepDone(7)){if(T>10)Finish(false,TEXT("the morning's traces were not kept when seen"));return;}
  if(T<.8)return;
  bool bOrder=true;for(int32 S=1;S<=FS47Exposed::Steps;++S)bOrder&=X.IsDone(S);
  if(!Check(bOrder&&X.DoneCount()==7,TEXT("all seven steps came, in order, each once")))return;
  if(!Check(!F.Director||F.Director->DangerTonight()<=1,TEXT("one dangerous meeting all night")))return;
  if(!Check(!H.ExposedNow(),TEXT("after 06:00 the night is no longer exposed")))return;
  Finish(true,TEXT("scenario H answered, the night exposed, its ladder seen step by step and the night's rules intact"));
 }
}
