#include "S47PumpTest.h"
#include "S47Pump.h"
#include "S47Attention.h"
#include "S47EventPlaces.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Seen.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47Tripo5.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "UnrealClient.h"

// SCEN-PUMP-20261122 (S47PumpTest.h).
FS47PumpTest::FS47PumpTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47PumpTest"));
 int32 N=34;if(FParse::Value(FCommandLine::Get(),TEXT("S47PumpNight="),N))Night=FMath::Clamp(N,FS47Pump::FirstNight,FS47Pump::LastNight);
 Path=TEXT("give");FParse::Value(FCommandLine::Get(),TEXT("S47PumpPath="),Path);
 if(Path!=TEXT("run")&&Path!=TEXT("taken"))Path=TEXT("give");
 FParse::Value(FCommandLine::Get(),TEXT("S47PumpPlace="),Place);
 if(Place!=TEXT("tank"))Place=TEXT("trough");
}
bool FS47PumpTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: pump test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: pump test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47PumpTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 double FigM=-1;FVector F3;
 if(FigureWorld(F3)&&M&&M->Player)FigM=FVector2D::Distance(FVector2D(F3.X,F3.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
 const bool bLamp=M&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
 auto O=S47J::New();S47J::Set(O,TEXT("name"),Name);S47J::Set(O,TEXT("figure_m"),FigM);S47J::Set(O,TEXT("lamp"),bLamp);Pictures.Add(MakeShared<FJsonValueObject>(O));
 UE_LOG(LogTemp,Display,TEXT("S47: pump test picture %s (the figure %.1f m off, lamp %s)"),Name,FigM,bLamp?TEXT("on"):TEXT("off"));
}
void FS47PumpTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 UE_LOG(LogTemp,Display,TEXT("S47: pump test %s: %s (stage %d)"),Good?TEXT("PASS"):TEXT("FAIL"),*Why,Stage);
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);S47J::Set(O,TEXT("stage"),Stage);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("path"),Path);S47J::Set(O,TEXT("place"),Place);
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);O->SetArrayField(TEXT("pictures"),Pictures);
 if(M&&M->Freeform&&M->Freeform->Happenings)S47J::Set(O,TEXT("state"),M->Freeform->Happenings->PumpScene().Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night's 23:20, the scenario forced by DevPump at its place, the Director hushed; the truck parked by the water with its can of radiator water; the player placed on foot and turned by the test, the lamp switched by it, the run stepped at 4 m/s; the morning by moving the clock to 10:00; the pictures by the engine's screenshot request."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: placing, turning, the lamp and running are scripted teleports; the field recorder's tape and the tally book are left to the self-test; the pictures are not judged by the test."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47PumpTest::PlayerRoad(FVector2D& Out2) const
{
 if(!M||!M->Player||!M->Web)return false;double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out2=FVector2D(X,Z);return true;
}
bool FS47PumpTest::StandAt(double X,double Z,double LX,double LZ,double LY)
{
 // (as FS47WaterTankTest::StandAt: on foot on the land, in the area that has that ground)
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
void FS47PumpTest::FaceWorld(const FVector& P3)
{
 if(!M||!M->Player)return;
 AS47Walker& P=*M->Player;
 const double DX=P3.X-P.Pos.X,DZ=P3.Z-P.Pos.Z,DY=P3.Y-(P.FloorY+P.Eye);
 P.Yaw=FMath::Atan2(-DX,-DZ);P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);
}
bool FS47PumpTest::FigureWorld(FVector& Out3) const
{
 if(!M||!M->Freeform||!M->Freeform->Happenings)return false;
 double X=0,Z=0;
 return M->Freeform->Happenings->PumpFigure(X,Z)&&M->Freeform->Happenings->DevWorldOf(X,Z,Out3);
}
void FS47PumpTest::Lamp(bool bOn)
{
 if(M&&M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=bOn;}
}

void FS47PumpTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("PumpTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>480){Finish(false,TEXT("bounded pump test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;const FS47Pump& S=H.PumpScene();
 {
  const FString P=FS47Pump::PhaseName(S.Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: pump test phase %s at %.1f s, night %d %02d:%02d"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.));
  }
 }
 FVector Fig3=FVector::ZeroVector;const bool bFig=FigureWorld(Fig3);
 const auto FaceIt=[&]{if(bFig)FaceWorld(Fig3+FVector(0,.9,0));};
 const auto Danger=[&F]{return F.Director?F.Director->DangerTonight():0;};
 const double Edge=Place==TEXT("tank")?7.5:4.5;
 // Where the player stands (Me, on SARO's side of the water) and the truck (TruckRoad), from where the water is.
 const auto SetWater=[&](const FVector2D& Wt)
 {
  Water=Wt;
  const FVector2D D=FVector2D(31,-281)-Water;Out=D.Size()>1?D/D.Size():FVector2D(0,1);Side=FVector2D(-Out.Y,Out.X);
  Me=Water+Out*Edge;
  // The truck: off to the side for the can (not in its way), straight behind the player for the run.
  TruckRoad=Path==TEXT("give")?Water+Out*10.+Side*12.:Water+Out*(Edge+9.5)+Side*3.;
 };
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->TestHush(true); // the authored meeting by itself, without the Director's own draws
  const double Target=Night*86400.-40*60.; // 23:20 the evening of night N (its midnight is N*86400)
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 23:20"),Night)))return;
  {
   const S47Tripo5::FModel* Fig=S47Tripo5::Find(TEXT("pascagoula"));
   if(!Check(Fig&&FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Fig->Path))),TEXT("Tom's private Tripo5 figure (pascagoula) is in this build: the meeting is drawn with it")))return;
  }
  H.DevClear(false);
  H.DevPump(Place);
  double Wx=0,Wz=0;
  if(!Check(H.PumpWater(Wx,Wz),TEXT("the water is on the land: ")+Place))return;
  SetWater(FVector2D(Wx,Wz));
  if(F.InventoryCount(TEXT("water"))<1)F.AddItem(TEXT("water"),1);
  WaterBefore=F.InventoryCount(TEXT("water"));
  Lamp(false);
  DangerBefore=Danger();
  UE_LOG(LogTemp,Display,TEXT("S47: pump test: night %d, path %s, at %s (%.0f %.0f), the can %d in the kit, %d dangers tonight before"),Night,*Path,*Place,Water.X,Water.Y,WaterBefore,DangerBefore);
  Stage=1;At=Now;return;
 }
 if(Stage==1)
 {
  if(!StandAt(Me.X,Me.Y,Water.X,Water.Y,.6)){if(Now-At>40)Finish(false,TEXT("could not stand at the water"));return;}
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  // The trough drifts with the days (FS47Places::Drifts): moving the clock to night N moves it the next frame, after stage 0 read it (d173:
  // "place trough has shifted 3.4 m" one frame later; the player stood 3.3 m from the real water on its corner, not on SARO's side). Read
  // again here, in its area, and stand by where it is.
  {
   double Wx=0,Wz=0;
   if(H.PumpWater(Wx,Wz)&&FVector2D::Distance(FVector2D(Wx,Wz),Water)>.1&&Restands<3)
   {
    ++Restands;
    UE_LOG(LogTemp,Display,TEXT("S47: pump test: the water is at %.1f %.1f now, %.1f m from where it was read (the place drifts): standing by it again"),Wx,Wz,FVector2D::Distance(FVector2D(Wx,Wz),Water));
    SetWater(FVector2D(Wx,Wz));Stage=1;At=Now;return;
   }
  }
  if(!Check(M->Web->Area()==TEXT("diner"),TEXT("the water is on the road's open land (the truck can stand there)")))return;
  FVector T3;
  if(!Check(H.DevWorldOf(TruckRoad.X,TruckRoad.Y,T3),TEXT("ground for the truck by the water")))return;
  auto Pose=S47J::New();S47J::Set(Pose,TEXT("at"),TEXT("diner"));S47J::Set(Pose,TEXT("x"),T3.X);S47J::Set(Pose,TEXT("y"),T3.Y);S47J::Set(Pose,TEXT("z"),T3.Z);S47J::Set(Pose,TEXT("h"),FMath::Atan2(Side.X,Side.Y));
  M->World->PlaceTruck(TEXT("diner"),Pose);
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  if(!StandAt(Me.X,Me.Y,Water.X,Water.Y,.62)){if(Now-At>30)Finish(false,TEXT("could not stand at the water again"));return;}
  FS47Truck* T=M->World->TruckHere();double Tx=0,Tz=0;
  const bool bParked=T&&S47OpenLand::RoadOf(M->Web->Area(),T->Position.X,T->Position.Z,Tx,Tz)&&FVector2D::Distance(FVector2D(Tx,Tz),TruckRoad)<6;
  if(!Check(bParked,FString::Printf(TEXT("the truck parked by the water (%.0f m from the spot)"),T?FVector2D::Distance(FVector2D(Tx,Tz),TruckRoad):-1.)))return;
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  // The hum: the rings on the water (or the tank knocking), the dogs cut off.
  if(S.Phase()!=FS47Pump::EPhase::Hum&&!S.Up()){if(Now-At>10)Finish(false,TEXT("at the water in its hours the hum did not begin"));return;}
  if(!bShotA){if(Now-At<1.6&&!S.Up())return;bShotA=true;Shot(TEXT("01-the-hum-at-the-water"));if(!Check(F.HasFinding(K(TEXT("hum"),Night)),TEXT("the hum: its record kept")))return;}
  if(!S.Up()){if(Now-At>FS47Pump::HumSeconds+8)Finish(false,TEXT("the hum ran on and nothing stood across the water"));return;}
  bShotA=false;Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  FaceIt();
  if(Now-At<1.2)return;
  double Fx=0,Fz=0;H.PumpFigure(Fx,Fz);
  const double Away=FVector2D::Distance(Me,FVector2D(Fx,Fz));
  // (turned to it, the game asks ten times a second; it stares StareSeconds before it turns: up to 3 s for the record)
  if(!F.HasFinding(K(TEXT("seen"),Night)))
  {
   if(Now-At<3.&&S.Phase()==FS47Pump::EPhase::Stare)return;
   const FS47Cam Cam=FS47Cam::Of(M->Player);
   const FVector To=Fig3+FVector(0,.9,0)-Cam.Pos;
   const double Off=bFig?FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),To.GetSafeNormal()),-1.,1.))):-1.;
   Check(false,FString::Printf(TEXT("it stands across the water and is seen: the record kept (it %.1f m off, %.0f degrees off the view's middle, the eye %.2f m over its ground; the game's log says what stopped the line)"),
    bFig?To.Size():-1.,Off,bFig?Cam.Pos.Y-Fig3.Y:-1.));
   return;
  }
  if(!Check(true,TEXT("it stands across the water and is seen: the record kept")))return;
  if(!Check(Away>=3&&Away<=16&&FVector2D::Distance(Water,FVector2D(Fx,Fz))<FVector2D::Distance(Me,FVector2D(Fx,Fz)),FString::Printf(TEXT("across the water from the player, %.1f m off"),Away)))return;
  if(!Check(F.HasFinding(K(TEXT("dogs"),Night))&&S.Has(FS47Pump::EBox::Animals)&&S.Has(FS47Pump::EBox::Shape),TEXT("the far dogs cut off (ANIMALS) and the shape seen (SHAPE) in its own file")))return;
  Shot(TEXT("02-across-the-water"));
  if(F.Attention)F.Attention->TestSet(10.); // (a known level, under the first warning, so that the lamp's rise is measured and starts nothing else)
  AttentionBefore=F.Attention?F.Attention->Score():0.;
  Lamp(true);
  Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  // The lamp on it: it rears, the claws up, their attention up.
  FaceIt();
  if(S.Phase()!=FS47Pump::EPhase::Lit&&!S.Came()){if(Now-At>4)Finish(false,TEXT("the lamp held on it, it did not stop and rear"));return;}
  if(LitAt==0)LitAt=Now;
  if(Now-LitAt<.6)return;
  const double Rose=(F.Attention?F.Attention->Score():0.)-AttentionBefore;
  if(!Check(F.HasFinding(K(TEXT("claws"),Night))&&Rose>=2.5,FString::Printf(TEXT("the lamp on it: the claws up (the record kept), their attention up by %.1f"),Rose)))return;
  Shot(TEXT("03-claws-in-the-lamp"));
  Stage=Path==TEXT("give")?10:Path==TEXT("run")?20:30;At=Now;return;
 }
 // ---- give: the lamp off in time, and it is left to take the can ----
 if(Stage==10)
 {
  Lamp(false);FaceIt();
  if(S.Phase()!=FS47Pump::EPhase::Wants){if(Now-At>3.5||S.Came())Finish(false,TEXT("the lamp off it, it did not turn back to the truck"));return;}
  if(Now-At<1.)return;
  if(!Check(S.FacesTruck()&&S.CameNight()!=Night,TEXT("the lamp off in time: it turns back to the truck, and does not come")))return;
  Shot(TEXT("04-turned-to-the-truck"));
  Stage=11;At=Now;return;
 }
 if(Stage==11)
 {
  FaceIt();
  const bool bAtTruck=S.Up()&&FVector2D::Distance(S.Pos(),TruckRoad)<3.5;
  if(!bAtTruck){if(S.Phase()==FS47Pump::EPhase::Done||Now-At>8)Finish(false,TEXT("left alone, it was never at the truck's side"));return;}
  if(Now-At<.3)return;
  Shot(TEXT("05-at-the-truck"));
  Stage=12;At=Now;return;
 }
 if(Stage==12)
 {
  if(S.Phase()!=FS47Pump::EPhase::Done){if(Now-At>8)Finish(false,TEXT("at the truck, it did not go with the can"));return;}
  if(!Check(F.HasFinding(K(TEXT("took"),Night))&&S.TookNight()==Night&&F.InventoryCount(TEXT("water"))==WaterBefore-1,FString::Printf(TEXT("gone with the can: the record kept, the truck's kit %d (was %d)"),F.InventoryCount(TEXT("water")),WaterBefore)))return;
  if(!Check(S.CameNight()!=Night&&S.Lifts()==0&&!(F.Taken&&F.Taken->Busy())&&!F.HasFinding(K(TEXT("taken"),Night)),TEXT("letting it have the can: it never came, nobody lifted or taken (its danger not counted)")))return;
  Stage=13;At=Now;return;
 }
 if(Stage==13)
 {
  // The morning: 10:00, where it stood.
  const double Target=Night*86400.+10*3600.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night+1,TEXT("the clock moved to the morning after, 10:00")))return;
  Stage=14;At=Now;return;
 }
 if(Stage==14)
 {
  const FVector2D St=S.Stood();FVector2D Dir=St-Water;Dir=Dir.Size()>.1?Dir/Dir.Size():Out;
  const FVector2D Spot=St+Dir*2.4;
  if(!StandAt(Spot.X,Spot.Y,St.X,St.Y,0.)){if(Now-At>30)Finish(false,TEXT("could not stand where it stood"));return;}
  Stage=15;At=Now;return;
 }
 if(Stage==15)
 {
  if(!F.HasFinding(K(TEXT("mud"),Night)))
  {
   if(Now-At<=6)return;
   // (d173: this said nothing of where the eye was; the game's log names what stopped the line, once)
   const FS47Cam Cam=FS47Cam::Of(M->Player);
   const FVector2D St=S.Stood();FVector St3;const bool bSt=H.DevWorldOf(St.X,St.Y,St3);
   const FVector To=St3-Cam.Pos;
   const double Off=bSt?FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),To.GetSafeNormal()),-1.,1.))):-1.;
   FVector2D Here=FVector2D::ZeroVector;const double Away=PlayerRoad(Here)?FVector2D::Distance(Here,St):-1.;
   Finish(false,FString::Printf(TEXT("by day where it stood, no prints were found in the mud (the player %.1f m from where it stood, %.0f degrees off the view's middle, the eye %.2f m over its ground; the game's log says what stopped the line)"),
    Away,Off,bSt?Cam.Pos.Y-St3.Y:-1.));
   return;
  }
  if(Now-At<.8)return;
  if(!Check(S.Has(FS47Pump::EBox::Ground),TEXT("by day where it stood: the hand prints and the claw grooves in the mud (GROUND)")))return;
  Shot(TEXT("06-the-mud-by-day"));
  Stage=16;At=Now;return;
 }
 if(Stage==16)
 {
  double Cx=0,Cz=0;const FS47EventPlace* G=F.EventPlaces?F.EventPlaces->Find(FS47Pump::Home):nullptr;
  if(!Check(H.PumpCanSpot(Cx,Cz)&&G,TEXT("the gas station's bay is on the map")))return;
  FVector2D Og(G->X-G->EntryX,G->Z-G->EntryZ);Og=Og.Size()>.1?Og/Og.Size():FVector2D(1,0);
  const FVector2D Spot=FVector2D(Cx,Cz)+Og*1.8;
  if(!StandAt(Spot.X,Spot.Y,Cx,Cz,.25)){if(Now-At>40)Finish(false,TEXT("could not stand by the gas station's bay door"));return;}
  Stage=17;At=Now;return;
 }
 if(Stage==17)
 {
  if(!F.HasFinding(K(TEXT("can"),Night))){if(Now-At>8)Finish(false,TEXT("by the bay door the can was not found"));return;}
  if(Now-At<.6)return;
  if(!Check(F.InventoryCount(TEXT("water"))==WaterBefore&&S.CanFound()>=Night,TEXT("the can by the gas station's bay door, found and back in the truck's kit")))return;
  Shot(TEXT("07-the-can-at-the-bay"));
  M->World->PlaceTruck(TEXT("saro"));M->World->Enter(TEXT("saro"));
  Stage=18;At=Now;return;
 }
 if(Stage==18)
 {
  if(M->Web->Area()!=TEXT("saro")||!M->Web->IsLoaded()){if(Now-At>30)Finish(false,TEXT("could not come back to SARO"));return;}
  const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
  if(!Room.bValid){Finish(false,TEXT("no control room bounds"));return;}
  bool bPlaced=false;
  for(double Kx:{.5,.4,.6,.3,.7})for(double Kz:{.5,.4,.6,.3,.7})
  {
   if(bPlaced)break;
   const double X=FMath::Lerp(Room.MinX,Room.MaxX,Kx),Z=FMath::Lerp(Room.MinZ,Room.MaxZ,Kz);
   if(M->Player->Walkable(X,Z)){M->Player->Place(X,Z,0);M->Player->SettleOnFloor();bPlaced=true;}
  }
  if(!bPlaced){Finish(false,TEXT("no walkable spot in the control room"));return;}
  Stage=19;At=Now;return;
 }
 if(Stage==19)
 {
  if(!F.HasFinding(K(TEXT("report"),Night))){if(Now-At>8)Finish(false,TEXT("in the control room the night's field note was not filed"));return;}
  if(!Check(Phases.Contains(TEXT("hum"))&&Phases.Contains(TEXT("stare"))&&Phases.Contains(TEXT("lit"))&&Phases.Contains(TEXT("wants"))&&Phases.Contains(TEXT("done")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  Finish(true,FString::Printf(TEXT("the pump at %s: the hum, the figure across the water, the lamp (claws, attention), letting it have the can, the morning's mud and the can at the bay, the field note (%s)"),*Place,FS47Pump::StageName(S.Stage())));
  return;
 }
 // ---- run: the lamp held on it, it comes; running for the truck, the lift; at the truck's door it is over ----
 if(Stage==20)
 {
  Lamp(true);FaceIt();
  if(S.Phase()!=FS47Pump::EPhase::Coming){if(Now-At>FS47Pump::ClawSeconds+3)Finish(false,TEXT("the lamp held on it, it did not come"));return;}
  if(!Check(Danger()>=DangerBefore+1&&S.CameNight()==Night&&F.HasFinding(K(TEXT("came"),Night)),TEXT("held in the lamp it comes: counted as the night's dangerous meeting")))return;
  Shot(TEXT("04-it-comes"));
  Me=FVector2D::ZeroVector;PlayerRoad(Me);
  Stage=21;At=Now;return;
 }
 if(Stage==21)
 {
  if(F.Taken&&F.Taken->Busy()){Finish(false,TEXT("caught while running for the truck"));return;}
  if(S.Phase()==FS47Pump::EPhase::Done){Stage=22;At=Now;return;}
  if(Now-At>25){Finish(false,TEXT("running for the truck, it never ended"));return;}
  // Held in the lift: no step; a picture a second into it.
  if(S.LiftOn()||M->Player->bCameraHeld)
  {
   if(!bShotB&&S.LiftAge()>=1.){bShotB=true;Shot(TEXT("05-lifted"));Check(M->Player->bCameraHeld,TEXT("running for the truck: lifted, the view held"));}
   return;
  }
  FVector2D Dir=TruckRoad-Me;const double D=Dir.Size();
  if(D>.3){Dir/=D;Me+=Dir*FMath::Min(D,4.*FMath::Clamp(Dt,0.,.1));}
  StandAt(Me.X,Me.Y,Me.X+Dir.X*10,Me.Y+Dir.Y*10,1.5);
  return;
 }
 if(Stage==22)
 {
  if(Now-At<.6)return;
  if(!Check(S.Lifts()>=1&&bShotB&&F.HasFinding(K(TEXT("lift"),Night)),FString::Printf(TEXT("the player was lifted %d time(s) on the way, the record kept"),S.Lifts())))return;
  if(!Check(!(F.Taken&&F.Taken->Busy())&&!F.HasFinding(K(TEXT("taken"),Night))&&!M->Player->bCameraHeld,TEXT("at the truck's door it is over: nobody taken, the view let go")))return;
  Shot(TEXT("06-at-the-truck"));
  Finish(true,FString::Printf(TEXT("the pump at %s: the hum, the figure, the lamp (claws, attention), it comes, the run and the lift, over at the truck"),*Place));
  return;
 }
 // ---- taken: the lamp held on it, it comes; standing still, it catches up; through the gate the time goes ----
 if(Stage==30)
 {
  Lamp(true);FaceIt();
  if(S.Phase()!=FS47Pump::EPhase::Coming){if(Now-At>FS47Pump::ClawSeconds+3)Finish(false,TEXT("the lamp held on it, it did not come"));return;}
  if(!Check(Danger()>=DangerBefore+1&&S.CameNight()==Night,TEXT("held in the lamp it comes: counted as the night's dangerous meeting")))return;
  Stage=31;At=Now;return;
 }
 if(Stage==31)
 {
  FaceIt();
  if(!(F.Taken&&F.Taken->Busy())){if(S.Phase()==FS47Pump::EPhase::Done||Now-At>25)Finish(false,TEXT("standing still, it did not catch up and take the player (the gate?)"));return;}
  Clock0=F.Clock();
  Stage=32;At=Now;return;
 }
 if(Stage==32)
 {
  if(F.Taken&&F.Taken->Busy()){if(Now-At>120)Finish(false,TEXT("the lost time did not end"));return;}
  if(!bShotA){bShotA=true;At=Now;return;}
  if(Now-At<1.5)return;
  const double Lost=(F.Clock()-Clock0)/60.;
  FVector2D P2;const double FromWater=PlayerRoad(P2)?FVector2D::Distance(P2,Water):1e9;
  if(!Check(Lost>=FS47Pump::MinutesMin-1&&Lost<=FS47Pump::MinutesMax+15&&F.HasFinding(K(TEXT("taken"),Night)),FString::Printf(TEXT("caught: the time went, %.0f minutes on the clock (90 to 180), the record kept"),Lost)))return;
  if(!Check(FromWater<=Edge+2&&!F.Taken->NextTerms.IsSet(),FString::Printf(TEXT("they came to at the water's edge (%.1f m from it), its terms let go"),FromWater)))return;
  Shot(TEXT("05-came-to-at-the-water"));
  Finish(true,FString::Printf(TEXT("the pump at %s: the hum, the figure, the lamp (claws, attention), it comes, caught through the gate, the lost time and waking at the water"),*Place));
  return;
 }
}
